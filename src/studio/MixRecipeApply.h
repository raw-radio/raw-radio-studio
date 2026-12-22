// raw-radio-studio — apply a parsed JSON mix recipe through the Session (engine side).
//
// Owner request 2026-12-14: the mix must be repeatable headlessly, so this is the ONE
// place that turns a `mixrecipe::Recipe` into Session calls. It adds no engine: every
// step uses an existing API (fader/pan/mute/solo, master gain, cue mixes and their
// sends, `insertPlugin`) and the plugin identity list (`Session::getTrackPlugins`).
//
// Idempotency (a recipe is re-applied after every tweak, so it must converge):
//   * a bus is a cue mix found BY NAME — an existing one is reused, never duplicated;
//   * the return track is always routed back to the MASTER mix (`createCueMix`
//     prefers a free hardware pair for monitoring, which is not part of a mix);
//   * an external plugin is matched by (ordinal, vendor, name), then by identity at
//     another ordinal, and inserted positionally at its requested ordinal when absent
//     (JSON order is irrelevant); a conflict (same plugin already at another ordinal)
//     warns and NEVER inserts a duplicate, so repeating a recipe converges without
//     growing the chain or writing again when only external entries are involved;
//   * a CLIP plugin (`clipPlugins[]`, v2) is addressed by (trackIndex, clipId) and
//     follows the same rules per clip: a missing clip is optional (warning + skip) /
//     required (error before any mutation), built-ins are matched by type id and
//     updated in place, externals match/insert by ordinal inside the clip's own list.
//     Phase 1 simulates the exact inserts against the ACTUAL clip plugin-list size:
//     required inserts that do not fit `maxPluginsOnClip` (5) fail before any
//     mutation; optional inserts over the limit are skipped with a warning (required
//     entries win slots first), so a captured scene on a full/replaced clip still
//     applies its faders/states for what IS there.
//
// Failures are collected (one `error: …` line each). Every PLUGIN is resolved in a
// read-only pass BEFORE the first mutation, so a required plugin that is not installed
// aborts the run with NOTHING written (a partially applied mix on disk is the bug this
// ordering exists to prevent). A failure that still happens after a STRUCTURAL step
// (creating a bus, routing a return, inserting a plugin — those Session calls save the
// project themselves) honestly reports `warning: the project was saved before the
// failure`; the recipe's own final save (faders/pans/sends) does not run then. On
// success the caller's one `save()` + audit copy is done here.
//
// `pluginsExact: true` (v3, P1-3): the recipe is a COMPLETE plugin-chain snapshot.
// Every non-return audio track, the return track of every listed bus, the master and
// every clip named in `clipPlugins[]` is reconciled exactly: extra plugins are removed,
// missing ones inserted, params/state/`enabled` applied. The monitor limiter and the
// level meter are never removed. Bus creation remains sparse. Both paths run their
// structural mutations under `Session::ScopedWriteSuppression` when `persist = false`
// (and the exact path always does, so a persisted exact apply writes the project ONCE
// at the end).
//
// Version 4 (P2-1c; FR-AUT-1/7): `panAutomation[]`, `masterAutomation` and
// `pairAutomation[]` are validated BEFORE the first mutation (ranges, duplicates, pair
// ids against `Session::getLinkGroups()` — an unknown pair is a warning + skip with
// `optional: true`, else an error; a linked-pair member's `panAutomation[]` is always
// refused and an `automation[]` volume entry for a member whose pair has a
// `pairAutomation[].volume` curve is a conflict: one curve per pair, FR-AUT-1). They
// are applied AFTER the volume automation block through `setTrackAutomation(.., Pan)`
// / `setMasterAutomation` / `setPairAutomation` (and the matching `clear*` for an empty
// `points` list), always with `persist = false` so `apply` owns the single save; an
// exact (`pluginsExact`) apply whose curve already matches is a no-op. Sparse recipes
// naming any v4 field are form fields (one save on success, never "external only").
//
// Version 5 (P2-2c; FR-AUT-8/7): `pluginAutomation[]` curves are validated and their
// targets resolved BEFORE the first mutation against the chain the recipe itself
// produces (planned sparse inserts and, for `pluginsExact`, the exact snapshot plus a
// keep-set of every plugin named by `pluginAutomation[]` that is reachable and has a
// valid parameter — such a plugin is never removed by the exact reconciliation, while
// a skipped optional entry never holds a plugin alive). A missing plugin / parameter
// is a warning + skip when `optional`, otherwise a phase-1 error; protected nodes,
// instruments and clip plugins are refused. **Exception (structurally unavoidable):**
// the parameter list of an EXTERNAL plugin planned by `plugins[]` / `buses[].plugins`
// / `masterPlugins` does not exist until that plugin is inserted, so its `paramId` is
// checked in phase 2 IMMEDIATELY after the plugin-insertion block (before the later
// plugin-enabled / clip-edit / automation / v4-v5 curve blocks). A required miss
// there fails after earlier phase-2 form fields (master gain, track faders, buses,
// sends) and the insertion/state of plugins have already mutated the in-memory Edit;
// structural writes are suppressed for such a recipe until success, so a failure
// leaves the project file unchanged (one save on success, no save/audit on failure).
// Phase 2 applies the curves AFTER the v4 automation blocks through
// `set/clearPluginParameterAutomation(.., persist = false)` (one save owned by
// `apply`). An exact (`pluginsExact`) repeat whose curve already matches is a no-op;
// a SPARSE repeat applies the identical curve again and writes as a form recipe.
// A sparse recipe naming any v5 field is a form recipe: it saves once on success even
// when every entry was an optional skip.
//
// Message thread only. Nothing here touches the audio thread or the cm `raw/`.

#pragma once

#include <JuceHeader.h>

#include "studio/MixRecipe.h"

namespace rrs
{
    class PluginHost;
    class Session;

    namespace mixrecipe
    {
        /** What one application did. `ok` == no errors. */
        struct Outcome
        {
            bool ok = false;
            int tracks = 0;    ///< `tracks[]` entries applied.
            int buses = 0;     ///< `buses[]` entries created OR reused.
            int sends = 0;     ///< `sends[]` entries applied.
            int plugins = 0;   ///< plugins actually inserted (skipped ones are not counted).
            int pluginsRemoved = 0; ///< exact chains: extra plugins removed (P1-3).
            int clipEdits = 0; ///< v3 clipEdits applied (P1-1).
            int externalStates = 0; ///< external plugin state blobs applied.
            int automation = 0;///< track volume `automation[]` curves applied.
            int panAutomation = 0;    ///< v4 `panAutomation[]` curves applied.
            int masterAutomation = 0; ///< v4 `masterAutomation` sub-curves applied.
            int pairAutomation = 0;   ///< v4 `pairAutomation[]` sub-curves applied.
            int pluginAutomation = 0; ///< v5 `pluginAutomation[]` curves applied.
            juce::StringArray warnings;
            juce::StringArray errors;
        };

        /** How the pre-apply plugin scan went. */
        enum class ScanResult
        {
            notNeeded,   ///< the recipe names no plugin: NOTHING was started.
            completed,   ///< a scan ran to the end (it may legitimately find nothing).
            timedOut     ///< the budget ran out (or there was none): lookups may miss.
        };

        struct ScanOutcome
        {
            ScanResult result = ScanResult::notNeeded;
            int found = 0;        ///< known plugins after the attempt (0 when unknown).
            int timeoutMs = 0;    ///< the budget this attempt used.
            juce::StringArray warnings;   ///< e.g. a cancellation that did not settle.
        };

        /** Guarantees the plugin list is populated before a recipe is resolved.

            A fresh headless engine has an EMPTY known-plugin list (only the GUI fills
            it by scanning), so without this every name lookup misses and an
            `optional` plugin is silently skipped. Scans ONLY when `needed` (see
            `mixrecipe::needsPluginScan`), waits by pumping the message loop (the
            scanner reports through it) for at most `timeoutMs`, and cancels a scan it
            could not wait for. `timeoutMs <= 0` reports `timedOut` WITHOUT starting a
            scan: a budget that cannot cover the wait must not leave a probe thread
            behind (and keeps the timeout path deterministic in tests). Never fails the
            run by itself — a miss is the caller's `optional`/required decision.

            P1-5/CLI guard: when a scan ALREADY completed in this process (e.g. the
            headless-reopen pre-scan), no second scan is started; returns `completed`
            with the current count immediately. A merely non-empty list after a
            partial/timed-out scan does not count. */
        ScanOutcome ensurePluginsScanned (PluginHost& host, bool needed,
                                          int timeoutMs = 30000);

        /** Options for `apply`. `persist = false` is the transient path used by
            region-render snapshots: it skips the final save + audit copy (the
            caller restores/reverts the mix and must not rewrite notes.json). */
        struct ApplyOptions
        {
            bool persist = true;
        };

        /** Applies `recipe` to `session`, looking plugins up in `host`'s scanned list.
            Persists once (save + audit copy) on success only unless `options.persist`
            is false. `recipe.scenes` is ignored here (document-level scenes are saved
            by the caller). */
        Outcome apply (Session& session, const Recipe& recipe, PluginHost& host,
                       ApplyOptions options = {});
    }
}
