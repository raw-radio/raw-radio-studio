// raw-radio-studio — session model (Epic 1 walking skeleton + Epic 2 multitrack).
//
// Owns the Tracktion `Edit` (the session), the audio tracks, transport state,
// per-track input assignment/monitoring, the basic mixer (gain/pan/mute/solo +
// master), autosave, and crash recovery. All heavy audio-thread work goes
// through the engine; the only audio-thread function we own is the RT-safe
// raw audio-device tap (`InputTap`) level accumulator.

#pragma once

#include <JuceHeader.h>

#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "AudioEngine.h"
#include "AutomationMap.h"
#include "AutomationModes.h"
#include "PluginParameterMap.h"
#include "PluginAutomationTarget.h"
#include "ConcertRecording.h"
#include "InputLevels.h"
#include "InputTrackModel.h"
#include "LoopRangeMath.h"
#include "RoutingModel.h"
#include "AbReference.h"
#include "ExportSettings.h"
#include "MasteringTargets.h"
#include "MonitorLimiter.h"
#include "InputGrouping.h"
#include "InputMapping.h"
#include "MeterCache.h"
#include "PluginPresets.h"
#include "StudioProject.h"

namespace rrs
{
    class CueSendLevelUndoAction;
    struct AbMeasurementState;

    /** The per-channel input level accumulator lives in its own engine-free
        header (`InputLevels.h`) so the audio-thread maths can be unit-tested
        without Tracktion; Session adds the choc-buffer adapters below. */

    /** Options for `Session::captureMixStateAsRecipeJson`. `fullChains = true` (P1-2):
        a COMPLETE v3 snapshot for scenes — `pluginsExact: true`, full plugin chains
        (built-in + external + clip plugins) with `enabled: false` where bypassed,
        and `clipEdits[]` for clips whose gain/pan/offset/pitch differ from default.
        The default (false) keeps the legacy sparse capture byte-identical for the
        old fields (v1/v2); the v4 automation curves (`pairAutomation[]`,
        `panAutomation[]`, `masterAutomation`) and the v5 plugin parameter curves
        (`pluginAutomation[]`, P2-2c) are captured in BOTH modes when non-empty. */
    struct CaptureOptions
    {
        bool fullChains = false;
    };

    namespace mixrecipe
    {
        struct Recipe;
    }

    namespace plugintransfer
    {
        struct PluginSelector;
        struct ScopeAddress;
        struct PluginSettings;
        struct TransferReport;
    }

    /** The application session: one `Edit` with 1..N audio tracks. */
    class Session final : public juce::ChangeBroadcaster,
                          private juce::Timer,
                          private juce::ChangeListener
    {
    public:
        explicit Session (AudioEngine&);
        ~Session() override;

        friend class CueSendLevelUndoAction;

        //==============================================================================
        // Session lifecycle
        bool createNew (const juce::File& editFile = {});
        bool open (const juce::File& editFile);
        bool save();
        bool saveAs (const juce::File&);

        /** Closes the current session, returning the app to an empty state.
            Turns hardware input monitoring OFF (it is a device-level setting, so
            it would otherwise outlive the Edit and leave the mic live in "No
            session"), deletes any autosave temp version and clears the startup
            sentinel so a deliberately-closed project leaves no stale recovery
            state. The caller is responsible for warning about unsaved changes
            first. Also bumps `getMarkerRevision()`: the closed marker set is gone,
            so a cache keyed by the revision must rebuild (and draw nothing). */
        void close();

        /** True when the current edit has edits not yet written to the session
            file (drives the Close/Save unsaved-changes guard). */
        bool hasUnsavedChanges() const;

        juce::File getEditFile() const noexcept                 { return editFile; }
        juce::String getSessionName() const;
        tracktion::Edit* getEdit() const noexcept               { return edit.get(); }

        //==============================================================================
        // Tracks (Epic 1: one stereo track; Epic 2: 1..N)
        /** Track 0 (Epic 1 convenience; the first *input* track). */
        tracktion::AudioTrack* getTrack() const;
        /** Track at `index` in engine order. */
        tracktion::AudioTrack* getTrack (int index) const;
        int getNumAudioTracks() const;
        juce::String getTrackName (int index) const;
        bool setTrackName (int index, const juce::String&);

        /** Adds a new input/record track mapped to the next free hardware input.
            Returns the new track index, or -1 on failure. */
        int addAudioTrack (const juce::String& name = {});
        /** Removes a track (and its clips). Returns false for the last track. */
        bool removeAudioTrack (int index);

        //==============================================================================
        // MIDI / instrument tracks (Epic 5 — FR-MIDI-3/FR-MIDI-4)
        //
        // A MIDI track is an ordinary engine audio track that carries the
        // `rrsMidiTrack` marker: it has no hardware-input mapping, it may host an
        // instrument plugin (the instrument slot), and it records MIDI from a
        // selected MIDI input device. MIDI and audio tracks coexist in one Edit
        // and both render through the normal export path.
        /** True when `trackIndex` is a MIDI/instrument track. */
        bool isMidiTrack (int trackIndex) const;        int getNumMidiTracks() const;

        /** Adds a new MIDI/instrument track at the end of the track list. Returns
            the new track index, or -1 on failure. The track starts empty; insert
            an instrument into its instrument slot to make it audible. */
        int addMidiTrack (const juce::String& name = {});

        //==============================================================================
        // Per-track device-agnostic input mapping (FR-REC-3, Epic 2)
        bool setTrackInputMapping (int trackIndex, const InputMapping&);
        InputMapping getTrackInputMapping (int trackIndex) const;

        //==============================================================================
        // Per-input-track record gain / trim (FR-REC-4, Epic 2 GUI retest)
        /** Sets the record trim in dB (applied to the input buffer before it is
            both monitored and written to disk). RT-safe: the gain is a plain
            value applied by the engine on the audio thread; no allocation. The
            value is stored on the track's state so it survives save/open.

            When `persist` is false the gain is applied live and stored on the
            track state but the session file is not rewritten. The mixer passes
            false for every drag update and saves once on mouse-up, so a trim
            drag does not write a full `.tracktionedit` per mouse move. */
        bool setTrackInputGainDb (int trackIndex, float db, bool persist = true);
        float getTrackInputGainDb (int trackIndex) const;

        //==============================================================================
        // Take normalisation (Epic 2 GUI retest)
        /** Outcome of a take normalisation. `appliedGainDb` is the clip gain
            actually written (Tracktion clamps clip gain to [-100, +24] dB), and
            `achievedPeakDb` is the resulting peak (source peak + applied gain).
            `clamped` is true when the requested gain hit that limit, so the take
            did not reach the requested target and the UI must report the
            achieved value, not the target. */
        struct NormaliseResult
        {
            float appliedGainDb = 0.0f;
            float achievedPeakDb = -100.0f;
            bool clamped = false;
        };

        /** Peak-normalises the most recent wave clip on `trackIndex` (chosen by
            timeline position, not clip-list order, so the choice is
            deterministic) so its peak lands at `targetPeakDb` (default
            -1 dBFS). Non-destructive (clip gain). Returns false when the track
            has no readable wave clip. When `result` is non-null it is filled
            with the gain written and the achieved peak.

            KNOWN LIMITATION: the source peak is scanned synchronously on the
            calling (message) thread, so normalising a long take briefly blocks
            the UI. Moving the scan to a background thread with a
            progress/locked state is a follow-up. */
        bool normaliseTake (int trackIndex, float targetPeakDb = -1.0f,
                            NormaliseResult* result = nullptr);

        /** Peak-normalises the most recent take in the session (input tracks
            first, then any track with a wave clip). Returns false when there is
            nothing to normalise. `result` behaves as in `normaliseTake`. */
        bool normaliseLatestTake (float targetPeakDb = -1.0f,
                                  NormaliseResult* result = nullptr);

        /** Number of currently active hardware input channels on the open device
            (0 when no device is open). Used by the UI to offer valid input
            assignments (FR-REC-3). */
        int getNumInputChannels() const;

        //==============================================================================
        // Audio import (Epic 1 backing-track playback)
        /** Imports an audio file as a referenced clip on a new audio track
            (WAV/AIFF/FLAC/MP3/OGG), laid down at time 0. Coexists with the armed
            record track: the imported track plays back while recording. The source
            file is referenced, never copied or modified. Returns false on failure
            with getLastError() set. */
        bool importAudioFile (const juce::File& sourceFile);

        //==============================================================================
        // Concert-master session import (Epic 9 / stage R1; FR-CM-1…7)
        //
        // A concert session is imported **read-only** from a `StudioProject`:
        // one playback-only mono track per `channels[]` entry (track name = role,
        // clip spans the whole `raw/tracks` file from timeline 0 — the cm timeline
        // is already flattened), named regions/markers from `edits.markers`, and
        // explicit link groups for stereo role pairs. No input mapping, no arming,
        // no `edits.clips` re-application, and nothing is ever written into the
        // cm project outside `<project>/studio/`.
        //
        // Re-opening the same session opens the existing
        // `<project>/studio/session.tracktionedit` (FR-CM-4) instead of
        // re-importing. Message-thread only.
        //
        // `persist == false` is the read-only diagnostic path (`--verify`): the
        // Edit is built in memory and NOTHING is written — no `studio/` creation,
        // no `.tracktionedit`, no `notes.json`, no session lock.
        bool openConcertSession (const StudioProject&, bool persist = true);

        /** Non-fatal problems hit while importing the concert session (a marker
            the engine refused, a zero-length region, …). Mirrored into
            `notes.json` and shown in the status line. */
        juce::StringArray getStudioWarnings() const           { return studioWarnings; }

        /** FR-AUT-7: number of orphan automation curves ignored at the last open
            (the lane/session status shows `Auto_OrphanIgnored` once). */
        int getIgnoredOrphanAutomationCount() const noexcept
        {
            return ignoredOrphanAutomationCurveCount;
        }

        // --- ONE consumer per warning (the status line) ---------------------------
        //
        // Every entry carries a MONOTONIC sequence number that never resets (not even
        // when the list is cleared), so the UI stores the newest seq it has displayed and
        // asks only for the rest. That is what keeps one entry from being printed twice
        // (once by an explicit close/open handler and once by the change listener).

        /** Sequence of the newest warning (0 when the list is empty). */
        int getNewestStudioWarningSeq() const noexcept
        {
            return studioWarningSeqs.isEmpty() ? 0 : studioWarningSeqs.getLast();
        }

        /** Copies the warnings added AFTER `lastSeq`; returns the newest seq seen (pass it
            back on the next call, even when nothing was added). */
        int collectStudioWarningsSince (int lastSeq, juce::StringArray& out) const;

        /** A sticky "a deferred save of the replaced session could not be written" reason.
            Separate from `lastError` on purpose: the open path clears `lastError`
            (`createNew`→`save()`, `configureTracks()`, ...), so the user would never see a
            lost edit after a New/Open. `consume…` returns it once and clears it. */
        juce::String consumePendingSaveError();
        juce::String peekPendingSaveError() const noexcept { return pendingSaveError; }

        /** Identity of the open session: bumps on every create/open, so the UI can reset
            its "already displayed" bookkeeping. Marker authoring does NOT move it (see
            `getMarkerRevision()`). */
        int getSessionSerial() const noexcept { return sessionSerial; }

        /** Revision of the marker/region set: bumps on every marker authoring call, on
            undo/redo (an undone edit can add, move or remove a marker) and on close (the
            closed session's set is gone). Monotonic and never reset — an open does not
            rewind it, so a cache keyed by it can never believe stale markers are current.
            The timeline rebuilds its marker cache off this, NOT off the session identity. */
        int getMarkerRevision() const noexcept { return markerRevision; }

        /** True when the current session came from a concert-master session. */
        bool isConcertSession() const noexcept              { return studioProject != nullptr; }

        /** The imported source description (nullptr for ordinary sessions). */
        const StudioProject* getStudioProject() const noexcept { return studioProject.get(); }

        /** Directory the studio project is persisted in (`<root>/studio`), or an
            empty file when the session is not a concert session. */
        juce::File getStudioDirectory() const;

        /** An explicit link group (linked mono pair). Indices are engine track
            indices; `leadTrackIndex` owns the single control set. */
        struct LinkedTrackGroup
        {
            juce::String id;
            juce::String kind;                  ///< "stereo_pair" today.
            juce::StringArray roles;            ///< Member roles, in channel order.
            juce::Array<int> trackIndices;      ///< Member engine track indices.
            int leadTrackIndex = -1;
        };

        /** Link groups of the open concert session (empty otherwise). */
        std::vector<LinkedTrackGroup> getLinkGroups() const;

        /** Index into `getLinkGroups()` of the group that contains `trackIndex`,
            or -1 when the track is not a linked-pair member. */
        int getLinkGroupIndexForTrack (int trackIndex) const;

        /** Applies one fader value to every member of the group (dB). The caller
            persists (`save()`), mirroring the per-track mixer setters. */
        bool setLinkGroupGainDb (int groupIndex, float db);
        float getLinkGroupGainDb (int groupIndex) const;

        /** The pair's single pan/balance control: 0 keeps the import default
            (left member hard left, right member hard right); negative/positive
            shifts both members together, clamped at the extremes. */
        bool setLinkGroupPan (int groupIndex, float pan);
        float getLinkGroupPan (int groupIndex) const;

        /** A marker/region as the engine currently holds it. Regions carry an
            end time; points have `endSeconds == startSeconds` (within one sample). */
        struct MarkerInfo
        {
            int markerId = 0;
            juce::String name;
            bool isRegion = false;
            double startSeconds = 0.0;
            double endSeconds = 0.0;
        };

        /** All engine markers on the open edit, ordered by position. */
        std::vector<MarkerInfo> getMarkers() const;

        /** The sample rate markers/regions are authored and classified at: the cm
            project's rate, else 48000; never the device rate. Exposed because the
            panel's "Make region" gate (`markers::isUsableRegionSpan`) must use the
            SAME rate the authoring call does — gating on the live device would grey
            the button out on exactly what `addRegion` would accept (and vice versa). */
        double getMarkerSampleRate() const;

        //==============================================================================
        // Marker & region authoring (Epic 9 markup — the panel's P2–P5)
        //
        // Message-thread only: every operation mutates the Edit's ValueTree and
        // persists the session. Each call is exactly ONE `UndoManager` transaction
        // (one undo step, like the clip edits above) followed by one `save()`, so
        // undo/redo treats marker authoring exactly like any other edit.
        //
        // A point marker is a marker whose length is exactly one sample: the engine
        // substitutes a whole bar for a zero-length marker, which would turn it into
        // a region. A region additionally carries the `rrsStudioRegion` property, so
        // a region authored here and a region imported from a cm session are the same
        // kind (see `getMarkers()`).
        //
        // Failures return false with `getLastError()` set and change nothing; the
        // name/time validation the panel shows lives in `ui/MarkerListModel.h`
        // (trim/empty here as a backstop — this layer stays engine-only).
        //
        // A call that has nothing to do — the same name, the same time — returns true
        // as a NO-OP: it opens no transaction, does not `save()` and does not move the
        // marker revision, so it cannot push an empty undo step or a redundant write.

        /** Adds a point marker at `atSeconds` (clamped to >= 0), named
            "Marker N" from the engine's unique marker ID. */
        bool addMarker (double atSeconds);

        /** Turns the current selection into a region: the bounds are
            order-independent and clamped to >= 0. A degenerate span (shorter than
            one sample) is refused with `getLastError()` and no transaction. */
        bool addRegion (double startSeconds, double endSeconds);

        /** Renames a marker/region (trimmed; an empty name is refused). */
        bool setMarkerName (int markerId, const juce::String& name);

        /** Moves a marker/region so it starts at `startSeconds` (clamped to >= 0).
            P4: editing the time of a REGION shifts the whole region — the start
            follows and the length is unchanged (`setStart(preserveSync, keepLength)`
            moves both edges). A point keeps its one-sample length. */
        bool setMarkerTime (int markerId, double startSeconds);

        /** Removes the marker/region `markerId` in one undo step ("Delete marker").
            A marker that is not on the open edit is refused with `getLastError()`.
            Undo brings the marker back with its name, kind and bounds. */
        bool removeMarker (int markerId);

        // --- Dragging a marker/region on the ruler (owner decision 2026-12-14) ----
        //
        // One drag = ONE undo step and ONE write, like a clip edit:
        //   begin  — opens a single `UndoManager` transaction ("Move marker" /
        //            "Resize region") and remembers the geometry the drag started
        //            from. A second `begin` before `end` is refused (no nested drags,
        //            no second transaction);
        //   update — moves the geometry live (`++markerRevision` ONLY) and writes
        //            NOTHING: no `save()`, no audit copy, no change message. A change
        //            message makes every listener rebuild wholesale (the mixer
        //            re-creates its strips) — it is sent once, in `end`, instead. The
        //            ruler repaints off the revision: `MainComponent::paint` refreshes
        //            its marker cache keyed on it. The markup panel may therefore show
        //            the old time until the mouse is released (accepted: the ruler
        //            wins over the re-read on every mouse-move);
        //   end    — `commit` persists once (`save()` + one audit-copy refresh + one
        //            change message), `!commit` (Esc) rolls exactly the drag's one
        //            transaction back.
        // A drag that never moved anything records no undo step and writes no file,
        // so a plain click stays a click.
        //
        // Kinds and clamps: a POINT keeps its one-sample length (its `endSeconds`
        // argument is ignored); a drag begun on a region's END edge resizes that edge
        // only; otherwise a region RESIZES its start when `endSeconds` still matches
        // the original end (edge drag) and MOVES — original length preserved — when it
        // does not. Everything is clamped to >= 0 and to at least one sample of span.
        //
        // Message-thread only. `close()`, `open()` (any session replacement), `undo()`
        // and `redo()` drop an unfinished drag, so a marker removed under it can never
        // leave a dangling pointer (the state holds the ID, never the clip).
        bool beginMarkerDrag (int markerId, bool fromEnd);
        bool updateMarkerDrag (double startSeconds, double endSeconds);
        bool endMarkerDrag (bool commit);

        /** True while a ruler drag is open (diagnostic / test hook). */
        bool isMarkerDragActive() const noexcept { return markerDrag.active; }

        /** Writes/refreshes the cm audit copy (`<root>/studio/notes.json`) from the
            current session: `markers` is the EDIT's set, `importMarkers` the import
            snapshot, `markersWrittenAt` a UTC stamp. Concert/recording sessions only
            (a no-op otherwise — an ordinary session's sidecar belongs to another
            writer). The authoring calls refresh it themselves; the headless
            `--add-marker`/`--add-region` path calls it once after its flags. */
        void writeMarkerAuditCopy();

        //==============================================================================
        // Per-region mix scenes (owner request: sparse mix overrides per song)
        //
        // A region's scene is a (partial or full) MixRecipe JSON document attached to
        // a marked REGION by its marker id. The EDIT is the source of truth: the scenes
        // live in one root state property `rrsMixScenes` (JSON array of
        // `{ markerId, recipe }`), written through the Edit's UndoManager (one
        // transaction per operation). A human-readable audit copy is written to
        // `<studio>/mix/regions/<markerId>.json`; `notes.json` is NOT touched.
        // On open the property is read from the Edit; the audit copy is never read
        // back (D33).
        struct MixSceneInfo
        {
            int markerId = 0;
            juce::String label;
            bool hasScene = false;
        };

        /** Every marked region in timeline order with whether it carries a scene. */
        std::vector<MixSceneInfo> getMixScenes() const;

        /** Validates `recipeJson` with the strict MixRecipe parser BEFORE mutating,
            then stores it on `markerId` (one undo transaction + save + atomic audit
            file write). A point marker / unknown marker is refused. Re-storing the
            exact same JSON is a no-op that still refreshes the audit copy. */
        bool setMixScene (int markerId, const juce::String& recipeJson, juce::String& error);

        /** P1-5: batch scene storage — validates EVERY marker + scene body first
            (nothing written on a bad entry), then writes all scenes in ONE undo
            transaction + one save and syncs the audit copies. An empty recipe string
            clears that marker's scene. */
        bool setMixScenes (const std::map<int, juce::String>& scenes, juce::String& error);

        /** P1-5: copies one plugin's settings (builtin params / external state +
            enabled) from `sourceMarkerId`'s scene (or the CURRENT mix when
            `sourceMarkerId < 0`) into every target region's scene. Targets without a
            scene are skipped with a warning (never created implicitly); a missing/
            incompatible plugin warns without mutating. All changed scenes are written
            in ONE batch/undo transaction. */
        bool applyPluginSettingsToScenes (int sourceMarkerId,
                                          const std::vector<int>& targetMarkerIds,
                                          const plugintransfer::PluginSelector& selector,
                                          juce::String& error,
                                          juce::StringArray* warnings = nullptr,
                                          plugintransfer::TransferReport* report = nullptr);

        /** P1-5: copies the selected scope's whole chain (builtin + external) from
            `sourceMarkerId`'s scene (or the CURRENT mix when < 0) into the target
            regions' scenes as an exact v3 chain (`pluginsExact: true`), batch/undo. */
        bool applyChainToScenes (int sourceMarkerId,
                                 const std::vector<int>& targetMarkerIds,
                                 const plugintransfer::ScopeAddress& scope,
                                 juce::String& error,
                                 juce::StringArray* warnings = nullptr,
                                 plugintransfer::TransferReport* report = nullptr);

        /** P1-5: applies extracted plugin settings to a LIVE target track (cross-track
            copy): matching builtin type / external vendor+name on `targetTrackIndex`,
            params/state/`enabled` via the existing Session setters with `persist=false`
            and ONE write at the end when `persist` is true. Missing/incompatible target
            plugin is a warning + no mutation. `sourceMarkerId <= 0` reads the current
            mix. */
        bool applyPluginSettingsToTrack (int sourceMarkerId,
                                         const plugintransfer::PluginSelector& selector,
                                         int targetTrackIndex, juce::String& error,
                                         juce::StringArray* warnings = nullptr,
                                         bool persist = true);

        /** P1-5: replaces the live target track's whole chain with the source scope's
            chain (source must be a complete exact snapshot: `pluginsExact == true`).
            All mutations run under one write-suppression scope (`persist=false`) and
            the caller's one `save()` happens at the end when `persist` is true. */
        bool applyChainToTrack (int sourceMarkerId,
                                const plugintransfer::ScopeAddress& sourceScope,
                                int targetTrackIndex, juce::String& error,
                                juce::StringArray* warnings = nullptr,
                                bool persist = true);

        /** P3-3: the same live track applies from a previously captured recipe
            snapshot (in-process clipboard). The source snapshot is parsed with the
            strict parser and never re-read from the live mix. */
        bool applyPluginSettingsRecipeToTrack (const juce::String& sourceRecipeJson,
                                               const plugintransfer::PluginSelector& selector,
                                               int targetTrackIndex, juce::String& error,
                                               juce::StringArray* warnings = nullptr,
                                               bool persist = true);

        /** P3-3: replaces the live target track's chain from a captured recipe
            snapshot and source scope (exact v3 chains). */
        bool applyChainRecipeToTrack (const juce::String& sourceRecipeJson,
                                      const plugintransfer::ScopeAddress& sourceScope,
                                      int targetTrackIndex, juce::String& error,
                                      juce::StringArray* warnings = nullptr,
                                      bool persist = true);

        /** P3-3: applies plugin settings from a captured recipe snapshot to the
            matching plugin of the live TARGET SCOPE (track / clip / master / bus
            return track). One undo transaction + one save when `persist` is true;
            `optional` on the target is preserved; mismatch/error leaves the target
            untouched. */
        bool applyPluginSettingsRecipeToScope (const juce::String& sourceRecipeJson,
                                               const plugintransfer::PluginSelector& selector,
                                               const plugintransfer::ScopeAddress& targetScope,
                                               juce::String& error,
                                               juce::StringArray* warnings = nullptr,
                                               bool persist = true);

        /** P3-3: replaces the live target scope's chain with the source scope's exact
            chain from a captured recipe snapshot (clip limit 5, master limit 16 and
            protected system inserts are respected; bus targets its return track). */
        bool applyChainRecipeToScope (const juce::String& sourceRecipeJson,
                                      const plugintransfer::ScopeAddress& sourceScope,
                                      const plugintransfer::ScopeAddress& targetScope,
                                      juce::String& error,
                                      juce::StringArray* warnings = nullptr,
                                      bool persist = true);

        /** All stored region scene recipe JSONs, keyed by marker id (one map read). */
        std::map<int, juce::String> getMixSceneRecipes() const;

        //==============================================================================
        // Per-session mastering targets (P4-4, FR-MM-10, FR-MST-2/5/7, R6-9)
        //
        // Four values + fixed `dither=false` stored in one root state property
        // `rrsMasteringTargets` (JSON, five keys). The Edit is the source of truth:
        // the values survive save/open, a new session reads defaultMastering(), and
        // they are NOT part of the mix recipe, region scenes, notes.json or the
        // application settings. CLI flags override them for one render and are
        // never written back.
        /** Stored targets, or `defaultMastering()` when unset/unreadable (per-field
            fallback for a partial/corrupt JSON; `dither` is always false). */
        WavExportMastering getMasteringSettings() const;

        /** Validates first (range/finite), then stores the targets in ONE undo
            transaction ("Mastering settings") + one save. Equal values are a no-op
            (no transaction, no save); an invalid value / A/B measurement lock / no
            open session is refused with `error` and changes nothing. `dither` is
            always stored false (24-bit policy, R6-9). */
        bool setMasteringSettings (const WavExportMastering& settings, juce::String& error);

        /** Spec-named aliases (`docs/UX_MASTERING_SETTINGS.md` §3.6/§6). */
        WavExportMastering getMasteringTargets() const { return getMasteringSettings(); }
        bool setMasteringTargets (const WavExportMastering& settings, juce::String& error)
        {
            return setMasteringSettings (settings, error);
        }

        //==============================================================================
        // Per-session export settings (MP3 companion + ID3 tags)
        //
        // Stored in one root state property `rrsExportSettings` (JSON:
        // `{ mp3Enabled, tags: { title, artist, albumArtist, album, genre, year,
        // comment } }`). The Edit is the source of truth: values survive
        // save/open; a session WITHOUT the property reads `mp3Enabled=true` with
        // empty tags (MP3 is on by default). Never part of recipes/scenes/notes.
        ExportSettings getExportSettings() const;

        /** Validates first (control chars, <=255, year 4 digits), then stores
            the settings in ONE undo transaction ("Export settings") + one save.
            Equal values are a no-op (no transaction, no save). */
        bool setExportSettings (const ExportSettings& settings, juce::String& error);

        /** Removes the region's scene (one undo transaction) and deletes its audit
            file. Clearing a region that has no scene succeeds as a no-op. */
        bool clearMixScene (int markerId, juce::String& error);

        /** The stored MixRecipe JSON for `markerId`, or empty when none exists. */
        juce::String getMixSceneRecipeJson (int markerId) const;

        /** Captures the CURRENT mix as a MixRecipe JSON document: master gain, every
            non-return track's gain/pan/mute/solo, cue buses (return gain + built-in
            and external plugins), sends, track built-in/external plugins (external
            carry ordinal + base64 state; always `optional`), master built-in/external
            plugins with parameters/state, clip plugins on AUDIO clips (`clipPlugins[]`:
            built-in effects with live params and external plugins with ordinal + base64
            state, ALL `optional` — a vanished/moved/recreated clip is a warning in
            apply, never a dead recipe), track volume automation (`automation[]`) and
            the v4 curves (P2-1c): per-track pan (`panAutomation[]`, never for a linked
            pair member), master volume/pan (`masterAutomation`) and linked-pair curves
            (`pairAutomation[]` by `LinkedTrackGroup::id`, `optional: true`). A pair's
            volume curve is captured ONLY in `pairAutomation[].volume` (members are not
            duplicated in `automation[]`); a member's legacy per-member volume curve is
            kept in `automation[]` when its pair has no volume curve. The v5 curves
            (P2-2c) are the non-empty plugin parameter automations
            (`pluginAutomation[]`, normalized 0..1 values, `optional: true`) on tracks,
            cue-mix returns (`scope: "bus"`) and the master (`scope: "master"`).
            A capture without external state/ordinal > 0 and without clip plugins stays
            a v1 document; clip plugins and external state/ordinal > 0 are version 2;
            clipEdits/`enabled`/`pluginsExact` are version 3; any v4 curve makes it
            version 4; any v5 pluginAutomation entry makes it version 5. An
            external state over
            the 2 MiB recipe cap is omitted with a warning, and an external plugin with
            an empty vendor or name is skipped with a warning, so a capture always
            parses through the strict parser. Known limit: some plugins produce
            non-deterministic state bytes, so captures may differ run to run. Scenes
            carry this JSON in the Edit and the audit copy, and a plugin state may be
            up to 2 MiB, so a scene with many external plugins is large. */
        /** `warnings` (optional, may be null): non-fatal capture notes (an oversized
            state omitted, an external plugin with empty vendor/name skipped, state
            read error). `error` stays EMPTY on success — callers that want the notes
            must pass a warnings sink. */
        bool captureMixStateAsRecipeJson (juce::String& outJson, juce::String& error,
                                          juce::StringArray* warnings = nullptr,
                                          const CaptureOptions& options = {}) const;

        /** P1-3: RAII write suppression for structural applies. While active
            `save()` is a no-op and structural Session calls neither write the project
            nor emit per-step change messages; an explicit `save()` after the scope is
            the ONE write. Message thread only. */
        void beginWriteSuppression();
        void endWriteSuppression();
        bool isWriteSuppressed() const noexcept { return writeSuppressionDepth > 0; }

        class ScopedWriteSuppression
        {
        public:
            explicit ScopedWriteSuppression (Session& target) : session (target)
            {
                session.beginWriteSuppression();
            }

            ~ScopedWriteSuppression() { session.endWriteSuppression(); }

            ScopedWriteSuppression (const ScopedWriteSuppression&) = delete;
            ScopedWriteSuppression& operator= (const ScopedWriteSuppression&) = delete;

        private:
            Session& session;
        };

        /** Applies the region's stored scene through the existing `MixRecipeApply`.
            No scene -> false with `error` set. `persist = false` is used by the
            transient region-render path (no final save/audit copy). `warnings`
            (optional) receives the non-fatal apply notes. */
        bool applyMixSceneToSession (int markerId, juce::String& error, bool persist = true,
                                     juce::StringArray* warnings = nullptr);

        /** Parses `recipeJson` (a scene body: nested `scenes` refused) and applies it
            through `MixRecipeApply`. Used by the render snapshot restore and by
            `applyMixSceneToSession`. */
        bool applyMixRecipeJsonToSession (const juce::String& recipeJson, juce::String& error,
                                          bool persist = true,
                                          juce::StringArray* warnings = nullptr);

        //==============================================================================
        // Recording / monitoring (per-track, Epic 2; track 0 singular forms keep
        // the Epic 1 API)
        bool setTrackArmed (int trackIndex, bool shouldBeArmed);
        bool isTrackArmed (int trackIndex) const;
        bool setTrackArmed (bool shouldBeArmed)          { return setTrackArmed (0, shouldBeArmed); }
        bool isTrackArmed() const                        { return isTrackArmed (0); }

        /** Enables/disables the soft input monitor.

            SAFETY: enabling into the computer's BUILT-IN SPEAKERS is blocked unless
            `confirmSpeakers` is true (the UI shows a confirmation in that case) —
            live mics through the internal speakers are the feedback recipe. Enabling
            with a >0 dB input trim is blocked unconditionally. */
        bool setMonitoringEnabled (bool, bool confirmSpeakers = false);
        bool isMonitoringEnabled() const;

        void play();
        /** Pause: stops the transport in place, keeping the playhead where it is
            (Play/Pause toggle semantics — unchanged). */
        void pause();
        /** Stop: stops the transport (and recording) in place, leaving the
            playhead where it stopped — Stop does NOT rewind. Returning to the
            session start (0) is the job of `goToStart()` (the "Start" button).
            Owner request: Stop must not move the playhead to 0. */
        void stop();
        /** Moves the playhead to the session start (0) without changing the
            transport state ("Go to start" / skip-back). */
        void goToStart();

        //==============================================================================
        // Concert-master recording session (Epic 9, stage R2-A1)
        //
        // Creates a *new* Edit under `<parent>/<slug>/studio/`, one MONO input
        // track per requested role (hardware input N -> channel N, armed), and an
        // active `ConcertRecorder` that makes the engine write
        // `audiofiles/NN_<role>.wav` instead of `Recordings/…`, keeping
        // `record.json` + `journal.jsonl` in step. The take is finalized when the
        // transport stops (or the session is closed): `files[]`, `clips[]`,
        // `summary`, `stop` event.
        //
        // `request` supplies the user's choices (destination, concert name,
        // slug, roles); the device fields are filled from the live engine. The
        // caller is responsible for the unsaved-changes prompt: the current Edit
        // is replaced. The ordinary (non-concert) recording path is unaffected.
        bool beginConcertRecording (const ConcertSessionRequest& request);

        /** Retake of a FINALIZED concert take in the same session/folder: runs every
            preflight (device/channels, disk guard, write access) BEFORE touching the
            old take, then removes only the take's own artifacts (`record.json`,
            `journal.jsonl`, the planned `audiofiles/NN_<role>.wav` files and
            `audiofiles/.take/`), rebuilds the session through
            `beginConcertRecording(storedRequest)` (empty Edit, cursor 0, armed) and
            returns true. On any failure `error` is filled, `lastError` is set and
            the old take/files stay untouched. The caller starts the new take with
            `record()` once `isConcertRecordingReady()`. */
        bool retakeConcertRecording (juce::String& error);

        /** Epic 9 (R2-A3d): re-points the concert tracks' clips at the CANONICAL
            `audiofiles/NN_<role>.wav` files (the take segments are deleted at
            finalize, and an older edit may reference `Recordings/*`). One
            full-length clip per channel, exactly like the cm import. Saves the
            edit when something changed. */
        bool remapConcertClipsToCanonical (const std::vector<StudioProject::Channel>& channels,
                                           bool* sourcesRepointed = nullptr,
                                           int* geometryRepaired = nullptr,
                                           int* misplacedRemoved = nullptr);

        /** Diagnostic: how many clips resolve on disk, and which files are missing. */
        struct ClipResolution
        {
            int total = 0;
            int resolved = 0;
            /** Engine-resolved files that do not exist (what playback would read). */
            juce::StringArray missing;
            /** Stored source strings that are still relative (legacy TE convention). */
            juce::StringArray relativeSources;
        };

        ClipResolution inspectConcertClips() const;

        /** P1-1 structural check used by `--verify`: multi-clip aware (each non-return
            channel track has >= 1 clip), return tracks are not channels, and every
            clip source must resolve on disk. Relative stored source strings (legacy
            Tracktion / fresh recording-root convention) are reported in
            `noRelativeSources`/`clips.relativeSources` as INFORMATIONAL data only —
            the engine resolves them, so they never fail `ok` (missing still fails).
            Markers/link groups are checked separately. */
        struct ConcertStructureCheck
        {
            int nonReturnTracks = 0;
            int returnTracks = 0;
            int totalClips = 0;
            bool tracksMatch = false;
            bool everyChannelHasClips = false;
            bool nothingArmed = true;
            /** Informational: false when any stored source is relative (still resolves). */
            bool noRelativeSources = true;
            ClipResolution clips;
            bool ok = false;
        };

        ConcertStructureCheck checkConcertStructure (int expectedChannels) const;

        /** True when the transport owns a live playback context (the graph that
            feeds the device). Diagnostic: a playing transport with no context
            moves the playhead but cannot make a sound. */
        bool isPlaybackContextAllocated() const noexcept
        {
            return edit != nullptr && edit->getTransport().isPlayContextActive();
        }

        //==============================================================================
        // Inputs/Tracks model (Epic 9, R2b-1)
        //
        // The owner's model: enabled device INPUTS (name/role, arm, meter) and
        // unbounded TRACKS that each point at one enabled input (or None). The
        // model is stored in the Edit state (`rrsInputTrackModel`) and mirrored
        // into `studio/notes.json`; the recording step (R2b-2) will refuse
        // `validate()` failures (one input into two armed tracks).
        InputTrackModel& getInputTrackModel() noexcept                  { return inputTrackModel; }
        const InputTrackModel& getInputTrackModel() const noexcept      { return inputTrackModel; }
        /** Replaces the model. Returns false and leaves the model untouched when
            it would stop or remap a channel during an active concert recording
            (FR-CAP-31); `getLastError()` carries `concertChannelLockedMessage()`. */
        bool setInputTrackModel (const InputTrackModel&);

        //==============================================================================
        // R4b routing matrix (spec §3.15). The Edit is the source of truth.
        const routing::RoutingModel& getRoutingModel() const noexcept   { return routingModel; }
        /** Installs a routing. The MODEL validates it (FR-RTM-6): a duplicate
            `(receiver, source)`, an illegal tap/source or an off-grid MON level is
            refused as a whole (`false` + `getLastError()`), nothing is changed. */
        bool setRoutingModel (const routing::RoutingModel&, const juce::String& presetName = {});
        /** Applies a built-in preset by name; returns false + error otherwise. */
        bool applyRoutingPreset (const juce::String& name, juce::String& error);
        juce::StringArray getUserRoutingPresets() const;
        void saveRoutingPreset (const juce::String& name);
        void deleteRoutingPreset (const juce::String& name);

        // --- R4b lists UI (FR-RTM-10): ONE cell at a time -------------------------
        //
        // `setRoutingModel` is the whole-map path (presets, headless): it validates,
        // stores the Edit state, rewrites the audit copy AND `save()`s — far too heavy
        // to run on every slider tick. The three calls below edit a SINGLE cell in the
        // live model, refresh the monitor bus and broadcast a change; only `persist`
        // (mouse-up / a discrete action, never an interpolation step) touches the Edit,
        // `notes.json` and the disk.

        /** Adds, updates or (re)enables ONE cell.

            MON goes through `upsertMonitorSend` (one cell per source, level/tap
            normalised). REC/MAIN: a cell that already EXISTS is never re-added — an
            enabled one is a `duplicate-send`, a DISABLED one is switched back on with
            its stored level/place (the lists UI keeps a cell when its control goes
            off). On refusal `false` and `getLastError()` carries the model code
            (`duplicate-send`, `bad-level`, `bad-tap`, `bad-source`). */
        bool updateRoutingSend (const routing::Send& send, bool persist);

        /** Level-only edit of an existing MON cell: snapped to the 0.5 dB grid and
            clamped to -60…+6. `false` + `getLastError()` (`bad-source`) when the source
            has no MON cell — a level without a cell would be a hidden cell. */
        bool updateMonitorLevel (routing::Source source, float gainDb, bool persist);

        /** The durable tail of a routing change: Edit state + audit copy + `save()`.
            Message thread; call it on mouse-up / a final action, never per tick. A
            running pass defers only the `save()` (`applyPendingRoutingSave`), so a
            routing edit never disturbs a take (FR-RTM-13). */
        void persistRoutingState();

        /** Applies a routing `save()` that was deferred because a pass was rolling. */
        void applyPendingRoutingSave();

        /** Writes a deferred routing `save()` before the Edit is destroyed (close/session
            switch) and REPORTS a failed write through the sticky `pendingSaveError`
            instead of losing the edit silently. Returns false when the write failed. */
        bool flushPendingRoutingSave();

        /** Test hooks: force/enable the MON audio mix independently of Tracktion's
            own device monitor path (isolates the tap's mix in hosted-device tests).
            Not part of the shipping API — compiled only with `RRS_STUDIO_TEST_HOOKS`
            (set on the test targets in CMakeLists.txt). */
#if RRS_STUDIO_TEST_HOOKS
        void setMonitorMixEnabledForTest (bool);
        bool isMonitorMixActiveForTest() const;
        float monitorSendGainForTest (int hardwareInput) const;
        /** Drives the REAL `InputTap` with one synthetic block (same code path as
            the audio callback, including the alias guard and the atomics), so a test
            can assert what actually lands in the output buffer. */
        void renderMonitorBlockForTest (float* const* dst, int numDst,
                                       const float* const* src, int numSrc, int numSamples);
        /** Monitor mode of the input device read INSIDE the last `configureTracks()`
            pass (0 = off, 1 = on; -1 = never). Proves a re-apply with Monitor ON
            never live-plays the input through the device monitor. */
        int monitorModeDuringApplyForTest() const noexcept { return monitorModeDuringApply; }
        /** A routing `save()` is waiting for the transport to go idle. */
        bool isRoutingSavePendingForTest() const noexcept { return routingSavePending; }
        /** Runs the real autosave temp-version path (lift/restore transient states). */
        bool runAutosaveForTest();
        /** P4-3c B1: whether a track/master meter client is currently attached. */
        bool hasTrackMeterClientForTests (int trackIndex) const noexcept;
        bool hasMasterMeterClientForTests() const noexcept;
        /** P4-3c B1: force buildConcertEdit to fail after the first inserted track. */
        static void setConcertBuildFailForTests (bool shouldFail);
        static void clearConcertBuildFailForTests();
        /** Runs the real `pollModelRecording()` teardown immediately (no message
            loop / 10 Hz tick): capture + punch restore are deterministic in tests. */
        void pollModelRecordingForTest();
        /** Force `insertClipCopy` inside the punch prep/restore to fail (M5/N6 tests). */
        static void setPunchClipInsertFailForTests (bool shouldFail);
#endif

        /** Renames a MODEL track (inline editor). Narrow on purpose: only the name
            changes — NO model-set identity diff, NO `remapTrackSources`, NO routing
            rewrite. The generic `setInputTrackModel` derives track identity from
            `engineItemID` (else name+input), and a concert rail has no itemID, so a rename
            through it looks like "track removed + inserted" and the channel's MON cells
            are dropped (review D1). `storeInputTrackModelInEdit` + the engine track name
            follow; mid-take the engine label is deferred to after the pass
            (`applyPendingTrackRenames`), the model is stored at once. */
        bool renameInputTrack (int modelTrackIndex, const juce::String& name);

        /** Removes a device input from the model (UI "×"/Remove). Tracks bound to
            it become None; the engine follows immediately and the edit is saved. */
        bool removeInput (int hardwareInput);

        /** Removes every input not bound to a track and not armed (header "Remove
            unused"). Returns the number removed; applies to the engine and saves. */
        int removeUnusedInputs();

        /** Builds the concert preset (all inputs enabled 1:1, one track each) from
            the recorder plan's channels. Used by `beginConcertRecording` and as
            the migration for an existing concert session with no model yet.
            Identity numbering (device channels 1..`channels`). */
        void adoptConcertInputModel (int channels, const juce::StringArray& roles);

        /** Same, but with the REAL 1-based device channels of the session
            (`hardwareInput` from `record.json`, one entry per session channel, in
            session order). A cm session feeding `1..10, 14` keeps input 14 — the
            channel plan then opens 14 channels on a device that has them instead of
            stopping at 11, and the track bound to 14 records channel 14. The track
            mapping stays 0-based (`InputLayout::Mono` `firstChannel = hw - 1`). */
        void adoptConcertInputModel (const std::vector<int>& hardwareInputs,
                                     const juce::StringArray& roles);

        /** Replaces a stale/mismatched concert model with the manifest preset while
            KEEPING the saved model's extra (non-channel) rows that belong to the
            user's surviving input tracks (a track added in a concert session, even
            with its default `Track N` name): each surviving input track gets a row
            with its engineItemID, display name and hardware mapping preserved.
            Returns the number of preserved extra rows (also in `preservedOut`). */
        int replaceConcertInputModelPreservingUsers (const std::vector<int>& hardwareInputs,
                                                     const juce::StringArray& roles);

        //==============================================================================
        // Recording by the Inputs/Tracks model (Epic 9, stage R2b-2)

        /** Where the performer hears the record input: through the mixing desk only
            (`console` — the studio outputs nothing, concert default) or through the
            studio's soft monitor (`studio` — overdub default). */
        enum class MonitoringMode { console, studio };

        void setMonitoringMode (MonitoringMode mode);
        MonitoringMode getMonitoringMode() const noexcept                { return monitoringMode; }
        bool isMonitoringModeStudio() const noexcept
        {
            return monitoringMode == MonitoringMode::studio;
        }

        /** The monitor GATE (owner request): while a take rolls the armed inputs
            are not soft-monitored by the studio, so nothing is heard twice (desk +
            studio) and the recorded file is untouched. On by default (overdub);
            off keeps the studio monitor live during the take. */
        void setMonitorGateEnabled (bool shouldEnable);
        bool isMonitorGateEnabled() const noexcept                      { return monitorGateEnabled; }
        bool isMonitorGateActive() const noexcept                       { return monitorGateActive; }

        /** Brings the ENGINE in line with the model: creates a missing input track
            per model track, maps each track to its mono hardware channel (or None),
            applies the name and the arm state. Never deletes tracks or clips. */
        bool applyInputTrackModelToEngine();

        /** R4-3: MONITOR-ONLY master limiter (never in the render). */
        void setMonitorLimiterEnabled (bool);
        bool isMonitorLimiterEnabled() const noexcept;
        void setMonitorLimiterCeilingDb (float db);
        float getMonitorLimiterCeilingDb() const noexcept;
        /** Peak gain reduction since the last call (dB), max-hold. */
        float peekMonitorLimiterGainReductionDb() const;
        /** Test hook. */
        bool hasMasterLimiterPluginForTest() const noexcept     { return masterLimiterPlugin != nullptr; }
        void storeMonitorLimiterState();
        void loadMonitorLimiterState();

        /** Sets the digital trim (dB) of a MODEL input: applied to every track
            bound to that input through Tracktion's input gain (which is BEFORE the
            record tap and the monitor bus, so it changes the recorded file and what
            is heard) and to the input meters. Persists in the model. */
        bool setInputTrimDb (int hardwareInput, float db, bool confirmPositive = false,
                             bool persist = true);

        /** True when the input and the output are the SAME device: soft monitoring
            then feeds the speakers straight back into the microphones. */
        bool isMonitorFeedbackRisk() const;

        /** R2b-2 "New track from this input": appends (or inserts after
            `afterTrackIndex`) a model track on the same input, arm OFF, plus its
            engine track. Returns the new 1-based model index, or -1. */
        int createTrackFromInput (int afterTrackIndex, int hardwareInput);

        /** R3-6: rebuilds the open concert project from `<root>/record.json` and
            `audiofiles/` (the incident: a channel file/track was deleted from the
            edit). Backs the current edit up as `<edit>.bak-<UTC timestamp>` first.
            Returns false with `lastError` when there is no record.json or the
            rebuild cannot be opened. */
        bool rebuildFromRecordingJson();

        /** Rebuilds `<root>/studio` from `record.json` + `audiofiles` even when the
            current Edit is unreadable/not open: backs both files up (`.bak-<UTC>`,
            unique), then lets `openConcertSession` rebuild the first-import path.
            On failure the backed-up edit/notes are restored. */
        bool rebuildFromRecordingJson (const juce::File& concertRoot);

        /** Diagnostic snapshot for `--selftest-inputs`: what the input-meter path
            currently sees (devices, clients, enabled flags, first 8 level slots). */
        struct InputMeterDiagnostics
        {
            int waveInDevices = 0;
            int meterClients = 0;
            int meterCountSnapshot = 0;
            bool monitoringEnabled = false;
            juce::Array<bool> deviceEnabled;
            juce::Array<juce::String> deviceNames;
            juce::Array<float> slots;           ///< Per-slot combined peaks (linear, all 32).
            juce::Array<float> tapSlots;        ///< Per-slot raw-tap peaks.
            juce::Array<float> deviceSlots;     ///< Per-slot device-measurer peaks.
            /** Device-measurer plumbing: one `LevelMeasurer` client per
                `WaveInputDevice` (whatever its channel count) and the TOTAL number
                of channels those clients meter. `deviceClients < waveInDevices` or
                `deviceChannels < active input channels` means the second meter
                source does not cover every physical input. */
            int deviceClients = 0;
            int deviceChannels = 0;
        };

        InputMeterDiagnostics getInputMeterDiagnostics() const;

        /** Can a model-driven take start? Real errors only: no armed track, an
            armed track without an (enabled/existing) input, no armed input track
            in the engine, no open device. Duplicate takes are fine. */
        bool canStartModelRecording (juce::String& reason) const;

        /** Directory the studio takes are written to (`<session>/Recordings`). */
        juce::File getTakeDirectory() const;

        /** True once the Inputs/Tracks model drives recording in this session (a
            model track is armed; otherwise the legacy engine-level path is used). */
        bool isModelDrivenSession() const noexcept
        {
            if (isConcertRecordingSession())
                return false;

            for (auto& track : inputTrackModel.getTracks())
                if (track.armed)
                    return true;

            return false;
        }

        /** Epic 9 (R2-A3d): makes sure an audio device is OPEN and the playback
            context is allocated. A playback-only concert session must be audible
            (master meter + transport) even though nothing is armed; a device the
            engine closed must be reopened here. Returns false and fills
            `lastError` when no device could be opened. */
        bool ensureAudioDeviceOpen();

        /** True when the open edit is a playback-only import (a concert project or
            a recording root): it has playback tracks and no input tracks, so the
            Monitor button and arming have nothing to act on. */
        bool isPlaybackOnlySession() const noexcept { return hasPlaybackOnlyTracks(); }

        /** True while a concert recording session owns the current Edit (from
            `beginConcertRecording` until the session is closed/another opens). */
        bool isConcertRecordingSession() const noexcept   { return concertSessionRoot != juce::File(); }

        /** FR-CAP-31: true while the concert recorder is active (from
            `beginConcertRecording`/Open until the take is finalized or the session
            closes). During this window any edit that would stop or remap a
            channel's recording is refused: every channel writes to Stop, because
            `finalize()` equalises all channels to the shortest one and a stopped
            channel would silently trim the active ones. */
        bool isConcertChannelLocked() const noexcept;

        /** Canonical English message of the concert channel-lock refusal (the UI
            maps it to the localised `Concert_ChannelLockedStatus` key). */
        static const char* concertChannelLockedMessage() noexcept;

        /** True while the concert tracks still need arming (the engine had not
            bound its input devices yet at `beginConcertRecording`). */
        bool needsConcertArming() const noexcept          { return concertArmPending; }

        /** True when a concert take can safely start: the input layout is applied,
            every track is armed and the device reports a sample rate. Recording
            before that lands inside the engine's asynchronous device-list rebuild,
            which rebuilds the playback graph and DISCARDS the take (Tracktion
            `EditPlaybackContext::clearNodes()` deletes the recorded file). */
        bool isConcertRecordingReady() const noexcept;

        /** True once the concert session's single take has been finalized (a
            second Record press is refused: cm appends takes to one file, the
            studio records one pass per session). */
        bool hasConcertTake() const noexcept              { return concertTakeFinalized; }

        /** `<parent>/<slug>` of the concert session (empty for ordinary
            sessions). */
        juce::File getConcertSessionRoot() const noexcept { return concertSessionRoot; }

        /** Free space on the session volume measured by the disk guard at take start
            (-1 when unknown / no take): the HUD's seed, so it never calls `statvfs` on the
            message thread while a take rolls. */
        juce::int64 getConcertFreeBytesAtStart() const noexcept { return concertFreeBytesAtStart; }

        /** The active recorder (null for ordinary sessions / after finalize).
            Exposed for the UI/headless status lines and for the tests. */
        const ConcertRecorder* getConcertRecorder() const noexcept { return concertRecorder.get(); }

        /** Stereo pairs of a concert session, as TRACK index pairs (a pair is
            edited/monitored as one strip; the take stays two mono files). */
        const std::vector<std::pair<int, int>>& getConcertPairs() const noexcept { return concertPairs; }

        /** Partner track of `trackIndex` in a stereo pair, or -1. */
        int getConcertPairPartner (int trackIndex) const noexcept;

        /** True when `trackIndex` starts a pair (the strip that draws both meters). */
        bool isConcertPairLeader (int trackIndex) const noexcept;

        /** Current transport position in seconds (0 when there is no session). */
        double getPositionSeconds() const;

        /** Seeks the transport to `seconds` (clamped to >= 0) via
            `TransportControl::setPosition`. Used by the clickable timeline; a
            plain control change on the message thread, never the audio thread. */
        void setPositionSeconds (double seconds);

        /** Arrangement length in seconds for the timeline ruler, floored to a
            small minimum so the strip is always clickable and never divided by
            zero. */
        double getTimelineLengthSeconds() const;

        //==============================================================================
        // Loop range and loop playback (Epic 8 phase 5a, E8-5.1)
        //
        // The range lives in the Edit's TRANSPORT state (Tracktion's
        // `loopPoint1`/`loopPoint2`, not undoable) and persists with the session;
        // `looping` is the playback flag. Message-thread only. A studio session
        // may play in a loop; a concert RECORDING session refuses loop state
        // changes (the channel plan owns the transport), and nothing here is
        // allowed while a take rolls (`isRecording()` / a record pass).
        //
        // `setLoopRange` normalises (orders the ends, clamps to
        // `[0, getTimelineLengthSeconds()]`, minimum duration 0.1 s — see
        // `looprange::clampToTimeline`), refuses non-finite input and a range
        // that lies entirely outside the timeline. On success `getLoopRange()`
        // returns the range the engine actually stored.
        bool setLoopRange (double startSeconds, double endSeconds, juce::String& error);

        /** Clears the loop points and switches loop playback off. Refused under
            the same guards as `setLoopRange`. Idempotent. */
        bool clearLoopRange (juce::String& error);

        /** Current loop points in seconds (ordered). `{}` when no session. */
        looprange::LoopRange getLoopRange() const;

        /** True when the loop points form a usable range (`looprange::isUsable`). */
        bool hasLoopRange() const;

        /** Enables/disables loop playback (`TransportControl::looping`). Enabling
            without a usable range is refused with "Set a loop range first."; the
            guards (recording/pass/concert recording/A/B measurement) are the same
            as for `setLoopRange`. Disabling is always allowed outside those guards. */
        bool setLoopEnabled (bool enabled, juce::String& error);
        bool isLoopEnabled() const;

        //==============================================================================
        // Punch in/out (Epic 8 phase 5c, E8-5c)
        //
        // Punch is Tracktion's `Edit::recordingPunchInOut` flag plus the EXISTING
        // loop range as the window [in, out] — the engine has no separate punch
        // range API (see the E8-5c.0 probe facts in `PunchPlan.h`). The flag
        // lives in the Edit's TRANSPORT state (persists with the session, not
        // undoable); `createOrOpenEdit` resets it on open (loop POINTS survive,
        // the armed intent does not).
        //
        // Rules:
        //   * mutual exclusion with loop playback: arming punch turns `looping`
        //     off; `setLoopEnabled(true)` under armed punch is refused
        //     ("Disarm punch in/out before turning loop playback on.");
        //     `clearLoopRange` disarms punch too; `setLoopRange` may re-target
        //     the window while punch is armed (outside a recording);
        //   * the window must be a usable loop range at least
        //     `punch::minWindowSeconds` (1.0 s) long to arm punch and to record;
        //   * guards (arming/disarming): no session, recording / record pass,
        //     A/B measurement, concert RECORDING session — same policy as loop;
        //   * `record()` with punch armed refuses a missing/short window, the
        //     cursor dead zone (`[loopEnd - 0.5, loopEnd + 0.1)`), a concert
        //     recording session and the legacy/MIDI path — all BEFORE any
        //     pass-state change; rewinds a cursor at/past `loopEnd + 0.1` to
        //     `loopStart - 1.0`; pre-splits the armed tracks' existing clips at
        //     the window edges and mutes the window piece in ONE undo step
        //     "Punch in/out" WITHOUT transient pass mutes (the outer parts stay
        //     audible); auto-stops the take once the transport reaches the
        //     window end (R5, message-thread timer).
        bool setPunchInOutEnabled (bool enabled, juce::String& error);
        bool isPunchInOutEnabled() const;

        /** Diagnostically classifies an engine-side record refusal in the current
            state (the same canonical EN strings the engine emits: loop shorter
            than 2 s, loop+punch conflict, otherwise the generic refusal). Shown
            locally through the `Engine_Record*` keys. */
        juce::String describeEngineRecordRefusal() const;

        /** True while the record-pass clip mutes are held (`beginRecordPassMutes`
            until `endRecordPassMutes`). Diagnostic: the self-stop teardown relies
            on the pass never outliving the engine's recording state. */
        bool isRecordPassActive() const noexcept { return recordPassActive; }

        //==============================================================================
        // Offline-render transport preservation (FR-EXP-1/2/3).
        //
        // Tracktion's offline renderer builds an `Edit::ScopedRenderStatus` with
        // `shouldReallocateOnDestruction = false`, so it frees the live playback
        // context and never rebuilds it. Freeing the context also tears down the
        // input-device instances, which silences monitoring and playback until the
        // app is restarted. The app captures this snapshot on the message thread
        // *before* an export and restores it from the export completion callback.
        struct OfflineRenderTransportState
        {
            const tracktion::Edit* edit = nullptr; ///< Guards against a replaced Edit.
            bool contextWasAllocated = false;
            bool wasPlaying = false;
            bool wasRecording = false;
            double positionSeconds = 0.0;
        };

        /** Snapshots the live transport/playback-context state before an offline
            render. Safe on the message thread; never touches the audio thread. */
        OfflineRenderTransportState captureTransportForOfflineRender() const;

        /** Rebuilds the live playback context (restoring monitoring + the playback
            graph) and restores the captured transport position/play state. No-op
            when the snapshot belongs to a different Edit than the current one.
            Message-thread only. */
        void restoreTransportAfterOfflineRender (const OfflineRenderTransportState&);

        //==============================================================================
        // Region selection (FR-EXP-2)
        /** Sets the export region [start, end] in seconds. The bounds are
            order-independent (swapped if reversed) and clamped to >= 0; a
            zero- or negative-length span clears the selection. This is
            transient UI state and is not serialised with the project. */
        void setSelectionSeconds (double startSeconds, double endSeconds);
        void clearSelection();
        bool hasSelection() const noexcept          { return selectionEndSeconds > selectionStartSeconds; }
        double getSelectionStartSeconds() const noexcept { return selectionStartSeconds; }
        double getSelectionEndSeconds() const noexcept   { return selectionEndSeconds; }

        //==============================================================================
        // Arrangement clip editing (Epic 4 — FR-ED-1/2/3/6)
        //
        // Message-thread only: every operation touches the Edit's ValueTree and
        // iterator state and persists the session, and each one is wrapped in a
        // single UndoManager transaction so it is one undo step. Never call these
        // from the audio thread.
        //
        // `trackIndex` is an engine audio-track index; `clipIndex` addresses the
        // clip at that index in `track->getClips()` (the order Tracktion stores).
        // `getClips()` returns them sorted by timeline position for the UI, with
        // each info carrying its real `clipIndex`.
        struct ClipInfo
        {
            int trackIndex = -1;
            int clipIndex = -1;
            juce::String name;
            double startSeconds = 0.0;
            double endSeconds = 0.0;
            double lengthSeconds = 0.0;
            double offsetSeconds = 0.0;
            double fadeInSeconds = 0.0;
            double fadeOutSeconds = 0.0;
            bool isWave = false;
            bool isLooping = false;
            bool isMuted = false;
            /** P1-1 clip edits (v3 `clipEdits[]`): live clip gain/pan/pitch. */
            float gainDb = 0.0f;
            float pan = 0.0f;
            float pitchSemitones = 0.0f;
            /** The clip's source audio file (Epic 8 phase 2 waveform): the file
                the engine reads / writes for this clip. Empty for non-wave clips. */
            juce::File sourceFile;
        };

        /** All clips on a track, sorted by timeline start. Each info records its
            real `clipIndex`, which the mutation methods below expect. */
        std::vector<ClipInfo> getClips (int trackIndex) const;
        bool getClipInfo (int trackIndex, int clipIndex, ClipInfo&) const;

        // (The former `getActiveRecordingFileForTrack` was REMOVED with LW-1: the
        // live take is now described by `getLiveRecordingClip` below, which returns
        // the same recording file PLUS the take's geometry, and is the single source
        // the UI reads. Kept as a note so the removal is not mistaken for a loss.)

        /** JIT: the take being recorded RIGHT NOW — the earliest start and the latest
            head over every input that is recording (`active == false` when nothing is,
            or when the recording file is not assigned yet, so a window freeze can never
            start a frame early), plus the take's IDENTITY: the file the engine is
            writing.

            The UI freezes its timeline window on this (see
            `ui/TimelineWindowTracker.h`): the timeline length grows with the transport,
            so re-fitting it every frame re-scales every x on screen and the
            already-recorded wave slides left. The identity is what lets a NEW take
            rebuild that freeze even when it starts at the same time as the previous one
            — otherwise the frozen window could hide it completely.

            Message thread only (it reads the transport position and the input device
            instances). */
        struct ActiveTake
        {
            bool active = false;        ///< false when nothing is recording
            juce::File file;            ///< identity: the engine's recording file
            double startSeconds = 0.0;  ///< earliest start (the punch-in time)
            double endSeconds = 0.0;    ///< latest head (clamped to >= the start)
        };

        ActiveTake getActiveTake() const;

        /** LW-1: the take being written on `trackIndex` RIGHT NOW, or `nullopt` when
            the track is not recording.

            The engine only inserts a clip into the Edit when the recording STOPS
            (`WaveInputDevice::applyLastRecording` → `insertWaveClip`), so during a
            take `getClips()` is empty and the arrangement used to have nothing to
            draw — while the engine is already maintaining a growing recording
            thumbnail. This returns the missing clip GEOMETRY so the UI can draw the
            growing take:

              * `startSeconds`  = the device's punch-in time for the target — the very
                                  value the real clip is stamped with at stop.
                                  (`InputDeviceInstance::getPunchInTime` falls back to
                                  the transport start when there is no punch range;
                                  that fallback is an engine-side safety net that a
                                  live take — which by definition has a recording
                                  context — does not hit.),
              * `endSeconds`    = the CURRENT transport position (never before
                                  `startSeconds`),
              * `lengthSeconds` = `endSeconds - startSeconds`, `offsetSeconds` = 0
                                  (a fresh take starts at the file's beginning),
              * `sourceFile`    = the file the device is writing — the same file the
                                  real clip will reference, so the live thumbnail and
                                  the post-stop de-duplication both line up,
              * `clipIndex`     = -1 (no clip exists in the Edit yet),
              * `isWave`        = true.

            Message thread only (the same thread that owns the transport); nothing
            here runs on the audio thread. */
        std::optional<ClipInfo> getLiveRecordingClip (int trackIndex) const;

        /** Moves a clip's start to `newStartSeconds`, keeping its length and the
            source content under the clip (offset) unchanged. */
        bool moveClip (int trackIndex, int clipIndex, double newStartSeconds);

        /** Trims the clip's start edge to `newStartSeconds`, keeping the source
            content stationary (the visible audio does not slide). */
        bool trimClipStart (int trackIndex, int clipIndex, double newStartSeconds);

        /** Trims the clip's end edge to `newEndSeconds`, keeping the source
            content stationary. */
        bool trimClipEnd (int trackIndex, int clipIndex, double newEndSeconds);

        /** Splits the clip at `timeSeconds` (strictly inside the clip) into two
            adjacent clips that reference the same source content. The clip's own
            plugin list is copied to the new clip (`ClipCopy`/ValueTree copy with
            remapped EditItemIDs): the original keeps its `clipId`, the copy gets a
            new one. Returns false when the split point is not inside the clip. */
        bool splitClip (int trackIndex, int clipIndex, double timeSeconds);

        /** Duplicates the clip, placing the copy immediately after the original.
            The clip's own plugin list is copied; the original keeps its `clipId`, the
            copy gets a new one. Returns the new clip's index in `track->getClips()`,
            or -1 on failure. */
        int duplicateClip (int trackIndex, int clipIndex);

        bool deleteClip (int trackIndex, int clipIndex);

        /** Loops a clip `numLoops` total passes (`numLoops` <= 1 disables).
            Uses the engine's native looping when the source carries loop info,
            otherwise repeats the clip butt-joined on the timeline. */
        bool setClipLoop (int trackIndex, int clipIndex, int numLoops);

        bool setClipMuted (int trackIndex, int clipIndex, bool shouldMute);

        // --- P1-1 clip edits (v3 `clipEdits[]`) -----------------------------------
        // Per-AUDIO-clip gain/pan/source offset/pitch. Message-thread only: one
        // UndoManager transaction per change, equal value is a no-op, `persist = false`
        // skips save/change (the transient scene path). Values are clamped to the v3
        // schema ranges: gain -60..+12 dB, pan -1..+1, offset >= 0 s, pitch -24..+24.
        float getClipGainDb (int trackIndex, int clipIndex) const;
        bool setClipGainDb (int trackIndex, int clipIndex, float db, bool persist = true);
        float getClipPan (int trackIndex, int clipIndex) const;
        bool setClipPan (int trackIndex, int clipIndex, float panValue, bool persist = true);
        double getClipOffsetSeconds (int trackIndex, int clipIndex) const;
        bool setClipOffsetSeconds (int trackIndex, int clipIndex, double seconds,
                                   bool persist = true);
        float getClipPitchSemitones (int trackIndex, int clipIndex) const;
        bool setClipPitchSemitones (int trackIndex, int clipIndex, float semitones,
                                    bool persist = true);

        // --- Fades + crossfades (FR-ED-3) ---
        /** Sets the fade-in / fade-out length in seconds (clamped to the clip
            length by the engine). */
        bool setClipFadeIn (int trackIndex, int clipIndex, double seconds);
        bool setClipFadeOut (int trackIndex, int clipIndex, double seconds);
        double getClipFadeIn (int trackIndex, int clipIndex) const;
        double getClipFadeOut (int trackIndex, int clipIndex) const;

        /** Equal-power crossfade between `clipIndex` and the nearest clip to its
            right on the same track: the left clip is extended to overlap the
            right by `seconds` and complementary convex fades are applied. Returns
            false when there is no right neighbour or either clip is not audio. */
        bool crossfadeClipWithNext (int trackIndex, int clipIndex, double seconds);

        // --- Comping (FR-ED-4) ---
        /** Non-destructively assembles a master take ("comp") on a **new track**
            from `takeClipIndices` on `sourceTrackIndex`. The comp is split into
            `chosenTakes.size()` butt-joined regions by `boundariesSeconds`
            (ascending internal split points, `size()` == `chosenTakes.size() - 1`);
            region `i` plays take `chosenTakes[i]`. Each segment is a trimmed copy
            that references the take's original file — the takes and their files
            are never modified. Returns the comp track index, or -1 on failure. */
        int compTakes (int sourceTrackIndex,
                       const juce::Array<int>& takeClipIndices,
                       const juce::Array<double>& boundariesSeconds,
                       const juce::Array<int>& chosenTakes);

        /** Number of takes stored on a clip (native engine takes; 0 when none). */
        int getClipTakeCount (int trackIndex, int clipIndex) const;
        /** Human-readable take descriptions, or empty when the clip has none. */
        juce::StringArray getClipTakeDescriptions (int trackIndex, int clipIndex) const;

        // --- Time-stretch (FR-ED-5) ---
        /** Offline time-stretches the clip's visible region to `targetSeconds`
            using the pinned free library, writes the result as a new 24-bit WAV
            next to the session and replaces the clip with one referencing it (the
            original source file is preserved). `semitones` adds an independent
            pitch shift (0 = none). Message-thread only; the render blocks the
            caller (like `normaliseTake`). Returns false with getLastError() set
            on failure. */
        bool stretchClipToDuration (int trackIndex, int clipIndex, double targetSeconds,
                                    double semitones = 0.0);

        // --- Undo / redo (FR-ED-6) ---
        bool undo();
        bool redo();
        bool canUndo() const;
        bool canRedo() const;
        juce::String getUndoDescription() const;
        juce::String getRedoDescription() const;

        /** Starts recording on the armed tracks. Refused while any guard holds
            (A/B measurement, finalized concert take, loop playback active —
            loop recording is deferred, decision A). */
        bool record();
        bool isAnyTrackArmed() const;

        bool isPlaying() const;
        bool isRecording() const;

        /** The take currently rolling (for the timeline's frozen window), across
            every recording track: earliest start, latest head. `active` is false
            outside a take; `id` is the pass serial (0 when none) so a new take at
            the same position still rebuilds the frozen window. */
        struct ActiveTakeView
        {
            bool active = false;
            juce::int64 id = 0;
            double startSeconds = 0.0;
            double endSeconds = 0.0;
        };
        ActiveTakeView getActiveTakeView() const;

        /** True while a take started through the Inputs/Tracks MODEL path is
            rolling (false for a legacy engine-path take). Diagnostic / test hook
            for the `record()` path decision. */
        bool isModelTakeActive() const noexcept                 { return modelTakeActive; }

        /** Test/diagnostic: number of `save()` invocations (M2 asserts a trim drag
            with persist=false does not write the edit). */
        int getSaveInvocationCountForTest() const noexcept      { return saveInvocationCount; }

        /** Test/diagnostic: current record-pass serial (incremented only when a
            take actually rolls) and whether pending take names are non-empty —
            used by the E8-5b engine-refusal rollback tests. */
        juce::int64 getRecordSerialForTest() const noexcept     { return recordSerial; }
        bool hasPendingTakeFilesForTest() const noexcept        { return ! pendingTakeFiles.isEmpty(); }

        /** True when the current audio device actually carries the track's mapped
            input channel. RT-2: false means "channel not on the device" — no
            device is silently substituted for it. NOTE (RT-4): an unassigned
            (`InputLayout::None`) track has no problem, so this is **true**, yet the
            track is not armable — check the mapping layout too (the UI shows
            "No input" and keeps arm disabled). */
        bool isTrackInputChannelAvailable (int trackIndex) const;

        /** A stable, user-facing reason why this input track's mapped channel
            cannot be used right now (e.g. the channel is beyond the device's
            input count), or an empty string when it is fine. Computed from the
            live device's channel count (not the transiently-rebuilt wave-device
            list), so it does not flicker — the UI shows it for a track whose
            input is missing (RT-2b D1/D2). */
        juce::String getTrackInputProblem (int trackIndex) const;

        /** The wave-device index the given input track owns in the last applied
            layout, or -1 when it has no input (RT-3). Read-only diagnostic. */
        int getAppliedInputDeviceIndex (int trackIndex) const;

        /** RT-7 (read-only diagnostic): how many times a full input apply has
            COMPLETED since the session was constructed. It counts every successful
            pass — a device change noticed by the timer AND the direct mutations that
            re-plan eagerly (`setTrackInputMapping`, `addAudioTrack`,
            `removeAudioTrack`, `reconfigureInputs`, session open/create) — so a
            steady device state leaves it flat, while a device change adds to it.
            It never grows for a pass that FAILS (no device / every track `None`). */
        int getInputApplyCount() const noexcept                 { return inputApplyCount; }

        /** RT-7 (read-only diagnostic): true once a successful apply has recorded an
            input-device signature. False before the first apply and after
            `close()` (both signatures are the `-1` "unknown" sentinel, so the next
            timer tick sees a change and re-applies). */
        bool hasAppliedInputSignature() const noexcept
        {
            return appliedWaveDeviceCount >= 0 && appliedInputChannelCount >= 0;
        }

        /** RT-6: would assigning `mapping` to `trackIndex` be refused because a
            STEREO pair's span would take a channel owned by a DIFFERENT span? (An
            identical span may be shared — RT-4; a mono span overlapping an owned
            channel is left to the planner so it surfaces as a per-track problem.)
            When `reason` is non-null it is filled with the user-facing explanation
            (naming the owning track).

            `setTrackInputMapping` calls this before writing: a refusal leaves the
            mapping untouched (no silent overwrite) and sets `getLastError()`. */
        bool canSetTrackInputMapping (int trackIndex, const InputMapping& mapping,
                                      juce::String* reason = nullptr) const;

        /** RT-8: the Channel-menu rows for `trackIndex` (one per real device
            channel), each marked free / shared / used / off-device, with the owning
            track for the occupied ones. The gutter popup and the mixer popup both
            build their menu from this one occupancy source.

            Occupancy follows the tracks' **saved (intended)** mappings — not only
            the layouts the planner actually applied — so two tracks can never
            silently fight over one channel; a track the planner could not place
            still owns the channel it intends to use. The decision itself is the
            planner's own `checkSpanOccupancy` (so the mark can never disagree with
            the per-track problem the mixer chips read via `getTrackInputProblem`). */
        std::vector<rrs::ChannelMenuItem> getInputChannelMenu (int trackIndex) const;

        /** RT-9: true while this exact track is being written to disk (the
            transport is recording AND the track is armed). Removing it would drop
            the take, so the UI refuses. */
        bool isTrackRecording (int trackIndex) const;

        /** Re-resolves the input device and re-assigns it to the track. Call after
            the audio device changes (wave devices are rebuilt). */
        void reconfigureInputs();

        /** True once every input track has been bound to a live input device. */
        bool isInputConfigured() const noexcept                 { return inputsConfigured; }

        /** Engine-order indices of the record/input tracks. */
        juce::Array<int> getInputTrackIndices() const           { return inputTrackIndices(); }

        //==============================================================================
        // Basic mixer (FR-MIX-1/3, Epic 2). P2-1a: when the target parameter has an
        // automation curve (`hasAutomationPoints`), these static setters keep the
        // curve untouched and refresh the parameter to follow it at the playhead —
        // they never write the explicit value (which would move a single-point
        // curve's point through the engine). Trim an existing curve with
        // `offsetTrackAutomation` / `offsetMasterAutomation` instead.
        bool setTrackGainDb (int trackIndex, float db);
        float getTrackGainDb (int trackIndex) const;
        bool setTrackPan (int trackIndex, float pan);      ///< -1 (L) .. 0 (centre) .. 1 (R)
        float getTrackPan (int trackIndex) const;
        bool setTrackMute (int trackIndex, bool shouldMute);
        bool isTrackMuted (int trackIndex) const;
        bool hasSoloedTrack() const;
        bool soloBypassForRender = false;
        double lastGuiDebugMs = 0.0;
        int lastLoggedInputChannels = -1;
        /** Last explicit input-channel count an open attempt failed for, so a
            device that cannot open that many is not retried every tick. */
        int failedInputChannelsTarget = -1;
        /** Throttles the output-only `applyInputDeviceSetup` retry (M7): one attempt
            per 2 s, and the failure is logged once per changed device name. */
        double lastInputOpenAttemptMs = 0.0;
        juce::String failedInputOpenDevice;
        double lastMetersDebugMs = 0.0;
        /** Solo flags lifted for the duration of a render (restored after). */
        std::vector<int> soloLiftedForRender;
        /** App-level solo: when any track is soloed, every NON-solo track is
            muted for LISTENING (Tracktion's `setSolo` alone does not silence the
            others in our graph). The derived mute never reaches a render: call
            `setSoloBypassForRender(true)` around an export. */
        bool setTrackSolo (int trackIndex, bool shouldSolo);

        /** Lifts/re-applies the solo-derived mutes. Used around offline renders so
            exports contain every track regardless of the solo state. */
        void setSoloBypassForRender (bool bypass);
        bool isTrackSolo (int trackIndex) const;


        // --- Automation (P2-1a; FR-AUT-1/2/5/7) ------------------------------------
        //
        // Curves are the engine's `AutomationCurve`s on the AutomatableParameters
        // (FR-AUT-2): a track's `VolumeAndPanPlugin::volParam` / `panParam` and the
        // master's `Edit::getMasterSliderPosParameter()` / `getMasterPanParameter()`.
        // Parameter units <-> curve value go through the ONE converter in
        // AutomationMap.h (Volume: dB <-> fader position 0..1; Pan: -1..+1 stored
        // natively by the engine parameter). `value` in a point is in PARAMETER
        // units: dB for Volume (-60..+12), pan -1..+1 for Pan; `curve` is -1..+1.
        //
        // Every set/clear/offset is ONE undo transaction and (when `persist`) ONE
        // save + change message; `persist=false` writes no file. Validation runs
        // BEFORE any mutation. No write-on-move / modes / lane UI in P2-1a (FR-AUT-3/4/6).
        using AutomationParameter = automation::Parameter;
        using AutomationPoint = automation::Point;

        /** Replaces ONE track parameter's curve (`Track volume automation` /
            `Track pan automation`). FR-AUT-1: a track that belongs to a linked
            pair (`getLinkGroups()`) is REFUSED here (error
            "Track belongs to a linked pair; use the pair automation API.") — its
            curve is written through the pair API only, so the members cannot drift
            apart. The legacy track-volume wrappers below bypass that refusal for
            backward compatibility with existing recipes/`automation[]` (the
            per-member recipe conflict is closed by recipe v4, P2-1c). */
        bool setTrackAutomation (int trackIndex, AutomationParameter parameter,
                                 const std::vector<AutomationPoint>& points,
                                 juce::String& error, bool persist = true);
        bool clearTrackAutomation (int trackIndex, AutomationParameter parameter,
                                   juce::String& error, bool persist = true);
        bool offsetTrackAutomation (int trackIndex, AutomationParameter parameter, float delta,
                                    juce::String& error, bool persist = true);
        std::vector<AutomationPoint> getTrackAutomation (int trackIndex,
                                                         AutomationParameter parameter) const;

        /** Master volume / pan curves (`Master volume automation` / `Master pan
            automation`). MASTER MUTE WINS: the mute node in the master chain
            (`MonitorLimiterPlugin`) zeroes the output before the master volume
            plugin, so `isMasterMuted()` always yields silence even with an active
            volume curve (in monitoring and offline render); unmuting restores the
            curve untouched. */
        bool setMasterAutomation (AutomationParameter parameter,
                                  const std::vector<AutomationPoint>& points,
                                  juce::String& error, bool persist = true);
        bool clearMasterAutomation (AutomationParameter parameter, juce::String& error,
                                    bool persist = true);
        bool offsetMasterAutomation (AutomationParameter parameter, float delta,
                                     juce::String& error, bool persist = true);
        std::vector<AutomationPoint> getMasterAutomation (AutomationParameter parameter) const;

        /** Linked pair (`getLinkGroups()[groupIndex]`, FR-AUT-1 / FR-MX-4): ONE curve
            applied to every member in ONE undo transaction. Volume: the same dB
            curve on each member. Pan: the curve is the pair's shift/balance
            (-1..+1) and expands per member with the same rule as `setLinkGroupPan`
            (`clamp(base_i + shift)`; base -1 first member, +1 the rest, 0 for a
            one-member group). Expansion clamps each member at +/-1; the collapse
            reads a NON-saturated member, so reading the pair back round-trips the
            shift for every s in -1..+1 (at s = 0 both members sit on their edges
            and the fallback shift is 0). `getPairAutomation` returns the canonical
            curve (points/timing/curve from the lead member
            `LinkedTrackGroup::leadTrackIndex`, first member when unset; pan values
            collapsed across all members). */
        bool setPairAutomation (int groupIndex, AutomationParameter parameter,
                                const std::vector<AutomationPoint>& points,
                                juce::String& error, bool persist = true);
        bool clearPairAutomation (int groupIndex, AutomationParameter parameter,
                                  juce::String& error, bool persist = true);
        bool offsetPairAutomation (int groupIndex, AutomationParameter parameter, float delta,
                                   juce::String& error, bool persist = true);

        /** FR-MX-4 / FR-AUT-4: linked-pair Read offset gesture (fader/pan drag of a
            member while its pair has a curve). `begin` opens the ONE undo
            transaction "Offset pair <parameter> automation" (refuses no edit, an
            active write pass, recording a take, an offline render, a bad group or a
            pair without a curve); `offsetPairAutomation` inside it joins the
            gesture (in-place point value changes from the gesture's base curve,
            no restart/save/notify per move); `end` seals it (one save + change
            message; an empty drag writes nothing). The pair curve is still touched
            only through the pair API. Note: these recording/render guards are on
            the new pair API only; the legacy track/master offset paths stay as
            they were. */
        bool beginPairAutomationOffsetGesture (int groupIndex, AutomationParameter parameter,
                                               juce::String& error);
        bool endPairAutomationOffsetGesture();

        std::vector<AutomationPoint> getPairAutomation (int groupIndex,
                                                        AutomationParameter parameter) const;

        // --- P2-2a: plugin parameter automation (FR-AUT-8 phase 2; P2-2) -----------
        //
        // Scope v1: built-in catalogue effects (`BuiltinEffects.h`) and hosted
        // VST3/AU/LV2 EFFECTS on audio tracks (including return/bus tracks) and on the
        // master chain. Clip plugins and instruments/MIDI are NOT automatable (a target
        // with `clipIndex >= 0` or an instrument plugin is refused with a
        // "... not supported ..." error; clip plugins are never listed). Protected
        // engine nodes (`VolumeAndPanPlugin`, `LevelMeterPlugin`, `rrsMonitorLimiter`,
        // `rrsLoudnessMeter`) are never listed and never addressable. Only the
        // engine's `Plugin::getAutomatableParameters()` are used (inactive parameters
        // skipped, duplicate `paramID` keeps the first); no own DSP/state parsing.
        //
        // Units: every point/value accepted and returned by this API is NORMALISED
        // 0..1 (the parameter's own `NormalisableRange<float>`:
        // `convertTo0to1`/`convertFrom0to1`, skew included; pure helper in
        // `src/studio/PluginParameterMap.h`). The engine's AutomationCurve stores the
        // NATIVE value and Session converts on write/read; native values appear only
        // in `PluginParameterInfo` (and future value-to-string formatters).
        //
        // Modes (FR-AUT-3 fact): a track plugin parameter shares the track's
        // `Track::automationMode` with its volume/pan (the engine stores the mode per
        // track and `te::getAutomationMode(parameter)` resolves it via the owner
        // track); there is no per-plugin mode. Master-chain plugin parameters support
        // reading/writing curves here, but master plugin write-on-move is refused
        // (`Master plugin parameters do not support write-on-move.`, P2-2b): a master
        // plugin curve is read/rendered/recipe-only and never changes the master
        // track's mode. Write-on-move for track plugins is in the P2-2b block below.
        //
        // Limits: at most `pluginparam::maxPoints` (10 000) points per curve. An
        // empty list in `setPluginParameterAutomation` clears the curve.
        // P2-2d: the target/kind structs live in the pure header
        // `studio/PluginAutomationTarget.h` (unit-testable codec); the nested
        // names stay as aliases so existing call sites keep working.
        using PluginParameterTarget = pluginparam::Target;
        using AutomationTargetKind = automation::CurveTargetKind;
        using AutomationCurveTarget = automation::CurveTarget;

        /** One automatable parameter of a track/master plugin (native values plus
            the normalised live value). */
        struct PluginParameterInfo
        {
            juce::String paramID;           ///< `AutomatableParameter::paramID`
            juce::String name;              ///< `getParameterName()`
            float minValue = 0.0f;          ///< native range start
            float maxValue = 0.0f;          ///< native range end
            float defaultValue = 0.0f;      ///< native default (falls back to current)
            float currentValue = 0.0f;      ///< native live value
            float normalizedValue = 0.0f;   ///< currentValue mapped to 0..1
            bool hasCurve = false;          ///< parameter has automation points
            bool active = true;             ///< parameter is active
        };

        // --- P2-1d: point-level curve editing (automation lane; FR-AUT-5/6) ---------
        //
        // The lane edits ONE point per gesture through these methods (instead of
        // replacing the vector by hand): each call is ONE undo transaction named per
        // the UX spec ("Add automation point", "Move automation point", "Curve shape",
        // "Delete automation point", "Clear automation curve"), one save when
        // `persist` is true, and validates BEFORE any mutation. A `track` target that
        // belongs to a linked pair is refused (use `pair`, FR-AUT-1); the canonical
        // pair curve is read/written through the pair target. Every point edit is
        // refused while an automation write pass is open.
        // (The kind enum and target struct are aliases of the pure header types —
        // see the P2-2d note above.)

        /** True when the target's parameter exists (false = the lane orphan state:
            the curve is ignored and the lane controls are disabled). */
        bool hasAutomationTarget (const AutomationCurveTarget& target) const;

        /** Current curve points of any target (canonical pair curve for `pair`; for
            a `plugin` target the point `value` is NORMALISED 0..1). */
        std::vector<AutomationPoint> getAutomationPoints (
            const AutomationCurveTarget& target) const;

        /** Inserts a point sorted by time (after any equal time); `newIndex` receives
            its index. Bounds are the AutomationMap parameter ranges (plugin target:
            normalised 0..1). */
        bool addAutomationPoint (const AutomationCurveTarget& target, double timeSeconds,
                                 float value, float curve, int& newIndex, juce::String& error,
                                 bool persist = true);

        /** Moves a point to a new time/value (the vector must stay in time order: a
            move across a neighbour is refused by validation, the lane clamps). */
        bool moveAutomationPoint (const AutomationCurveTarget& target, int pointIndex,
                                  double timeSeconds, float value, juce::String& error,
                                  bool persist = true);

        /** Sets the Bézier shape (`-1..+1`) of the segment to the right of the point. */
        bool setAutomationPointCurve (const AutomationCurveTarget& target, int pointIndex,
                                      float curve, juce::String& error, bool persist = true);

        /** Removes one point; removing the last point leaves an empty curve. */
        bool deleteAutomationPoint (const AutomationCurveTarget& target, int pointIndex,
                                    juce::String& error, bool persist = true);

        /** Removes the whole curve (`Clear automation curve`); an already empty curve
            is a no-op (no undo step, no save). */
        bool clearAutomationCurve (const AutomationCurveTarget& target, juce::String& error,
                                   bool persist = true);

        /** Effect parameters of the built-in (`builtin = true`, `pluginIndex` among
            the track's built-ins) or hosted external (`builtin = false`, external
            ordinal) plugin at `pluginIndex` on `trackIndex`. Empty when the track or
            plugin is missing, an instrument, a protected node, or has no active
            parameters. */
        std::vector<PluginParameterInfo> getTrackPluginAutomatableParameters (
            int trackIndex, bool builtin, int pluginIndex) const;

        /** Same catalogue for the master chain plugin (index among master built-ins
            or the master external ordinal). */
        std::vector<PluginParameterInfo> getMasterPluginAutomatableParameters (
            bool builtin, int pluginIndex) const;

        /** True when `target` resolves to an automatable plugin parameter in v1
            scope (track/master effect, builtin/external, parameter exists/active). */
        bool hasPluginParameterTarget (const PluginParameterTarget& target) const;

        /** Current curve points of a plugin parameter in NORMALISED 0..1 units. */
        using PluginAutomationPoint = pluginparam::Point;
        std::vector<PluginAutomationPoint> getPluginParameterAutomation (
            const PluginParameterTarget& target) const;

        /** Replaces a plugin parameter's curve from NORMALISED 0..1 points (empty
            list clears it) as ONE undo transaction `Plugin parameter automation`:
            validation before any mutation, normalised -> native through the
            parameter's `valueRange`, `curve.bypass = false`,
            `updateToFollowCurve(playhead)`, `restartPlayback`, one `save()` +
            `notifyChanged` when `persist` (`persist=false` writes nothing). */
        bool setPluginParameterAutomation (const PluginParameterTarget& target,
                                           const std::vector<PluginAutomationPoint>& points,
                                           juce::String& error, bool persist = true);

        /** Clears a plugin parameter's curve as ONE undo transaction `Clear plugin
            parameter automation`; `updateToFollowCurve(playhead)`, `restartPlayback`,
            one `save()` + `notifyChanged` when `persist`. */
        bool clearPluginParameterAutomation (const PluginParameterTarget& target,
                                             juce::String& error, bool persist = true);

        /** Static setter for a plugin parameter by NORMALISED 0..1 value (clamped;
            NaN/Inf refused). Curve guard (same contract as the mixer and built-in
            static setters): when the parameter has automation points the curve is
            never overwritten and the parameter follows the curve at the playhead
            (no undo/save); without a curve it is ONE undo transaction
            (`Set built-in effect parameter` / `Set master built-in effect parameter`
            for built-ins, `Set plugin parameter` for external), one save when
            `persist`. Equal value is a no-op. */
        bool setPluginParameterValue (const PluginParameterTarget& target,
                                      float normalisedValue, juce::String& error,
                                      bool persist = true);

        // --- P2-2d: UI readout / persist helpers / mixer badges -------------------
        //
        // `formatPluginParameterValue`: the plugin's own `valueToString(native)`
        // text (native via the parameter's NormalisableRange); empty text, a
        // non-resolving target or a non-finite value falls back to the normalised
        // 0..1 with 2 decimals (`0.37`, clamp). Never throws.
        juce::String formatPluginParameterValue (const PluginParameterTarget& target,
                                                 float normalisedValue) const;

        /** Native <-> normalised through the parameter's real NormalisableRange
            (skew/custom lambdas included). Returns false when the target does not
            resolve. Public UI/FX-panel contract (used by ParamRow/ExternalParamRow
            gestures). */
        bool nativeToNormalisedPluginParameter (const PluginParameterTarget& target,
                                                float nativeValue, float& normalisedOut) const;
        bool normalisedToNativePluginParameter (const PluginParameterTarget& target,
                                                float normalisedValue, float& nativeOut) const;

        /** Serializes a resolved target to the stable persisting string
            (UX_AUTOMATION §2.6): builtin uses the 0-based occurrence among plugins
            of the same `typeId`, external uses the external ordinal. Empty when the
            target does not resolve or lacks its paramID. */
        juce::String serializePluginParameterTarget (const PluginParameterTarget& target) const;

        /** Parses + resolves the persisted target string on the given track/master
            against the CURRENT chain (builtin: typeId + occurrence among same
            typeId; external: trimmed case-insensitive vendor + name + ordinal; then
            the parameter must exist in the automatable catalogue). Returns false on
            any garbage/unresolved target (no exception, no errors thrown). */
        bool resolvePersistedPluginParameterTarget (bool master, int trackIndex,
                                                    const juce::String& persisted,
                                                    PluginParameterTarget& out) const;

        /** P2-2d mixer badges: true when ANY automatable plugin parameter of the
            track/master has automation points (curve). */
        bool hasTrackPluginAutomationCurve (int trackIndex) const;
        bool hasMasterPluginAutomationCurve() const;
        /** True while ANY automatable plugin parameter of the track is recording
            automation (open write pass on a plugin parameter). */
        bool isAnyTrackPluginParameterRecording (int trackIndex) const;

        // --- Automation modes + write-on-move (P2-1b; FR-AUT-3/4/5) ----------------
        //
        // The mode is PER TARGET (decision 2026-12-21): `Track::automationMode`
        // (volume and pan share it) and `Edit::getMasterTrack()->automationMode` for
        // the master; default `read`; persisted in the Edit when `persist` is true
        // (`persist=false` writes no file); changing the mode never deletes points.
        // A linked pair has no separate engine mode/strip (FR-MX-4): its members keep
        // their track modes; pair write-on-move and the pair offset gesture are NOT
        // available yet (FR-MX-4 follow-up) — the mixer refuses a pair member for
        // write/offset gestures, while the pair curves / pair automation API and the
        // legacy direct `offsetTrackVolumeAutomation` stay untouched.
        //
        // On open/create the Session forces the engine's automation read AND write
        // flags to true (`AutomationRecordManager::setReadingAutomation(true)` /
        // `setWritingAutomation(true)`) — they are not user toggles in the studio, and
        // a foreign Edit saved with `automationRead=false` must not silence curves.
        //
        // Write-on-move (message thread only) delegates the point recording to the
        // engine's `AutomationRecordManager` (10 Hz message-thread flush; the audio
        // callback only publishes parameter values). `beginAutomationWrite` opens ONE
        // undo transaction ("Automation pass") covering the whole pass (gesture or
        // Write-mode play-start punch-in) — never one per point; `updateAutomationWrite`
        // is just `AutomatableParameter::setParameter` (message thread; no save, no
        // playback restart, no curve refresh per mouse-move); `endAutomationWrite`
        // ends the engine gesture and, for touch/write (or when no parameter records
        // any more), seals the pass with ONE save at `persist=true`. Latch keeps
        // writing until the transport stops (Session's 10 Hz timer / stop()/pause()
        // close the pass then: one save). An empty pass (no recorded points / no
        // changes) leaves no undo step and no save. After a pass the Session refreshes
        // the parameters like after undo/redo. Write `->` latch at gesture/take end is
        // the engine's punch-out for a TRACK; the master parameter has no owner track
        // in the engine, so the Session mirrors the latch switch for the master ONLY
        // when the master actually recorded in this pass. While `isRecording()` (a
        // take rolls) automation is never written: `begin/updateAutomationWrite`
        // refuse and the engine's write flag is suspended for the take.
        using AutomationMode = automation::Mode;

        enum class AutomationScope
        {
            track,
            master
        };

        /** Target mode (default `read`; an unknown track -> `read`). */
        AutomationMode getAutomationMode (int trackIndex) const;
        AutomationMode getMasterAutomationMode() const;

        /** Sets the target mode as ONE undo step ("Automation mode"); equal mode is a
            no-op; refused while an automation write pass is active; `persist=false`
            skips save + change message; `persist=true` writes and notifies. Never
            touches the curve points. */
        bool setAutomationMode (int trackIndex, AutomationMode mode, juce::String& error,
                                bool persist = true);
        bool setMasterAutomationMode (AutomationMode mode, juce::String& error,
                                      bool persist = true);

        /** True while the engine reports the parameter/target as recording automation. */
        bool isAutomationRecording (int trackIndex, AutomationParameter parameter) const;
        bool isAutomationRecording (int trackIndex) const;
        bool isMasterAutomationRecording (AutomationParameter parameter) const;
        bool isMasterAutomationRecording() const;

        /** Current value of the target parameter in parameter units (dB for Volume,
            -1..+1 for Pan) as the engine sees it (curve-driven while automation reads). */
        float getAutomationValue (AutomationScope scope, int trackIndex,
                                  AutomationParameter parameter) const;

        /** Starts a write-on-move gesture for one parameter (FR-AUT-4). Refused when:
            no session/track/parameter, linked-pair member, `Read` mode, transport not
            playing, or a take is recording; a pass for another gesture target is
            refused while its gesture is open. Opens the pass transaction (no action
            until the engine records) and calls the parameter's gesture begin. */
        bool beginAutomationWrite (AutomationScope scope, int trackIndex,
                                   AutomationParameter parameter, juce::String& error,
                                   bool persist = true);

        /** Sends a value in parameter units during the open gesture (Volume: dB,
            `-100` records the mute detent; Pan: -1..+1). Message thread only; the
            engine records into the pass transaction; no save/restart/refresh here. */
        bool updateAutomationWrite (AutomationScope scope, int trackIndex,
                                    AutomationParameter parameter, float value,
                                    juce::String& error);

        /** Ends the engine gesture; touch/write punch out and the pass is sealed
            (one save when `persist` and something was recorded); latch keeps the pass
            open until the transport stops. */
        bool endAutomationWrite (AutomationScope scope, int trackIndex,
                                 AutomationParameter parameter, juce::String& error);

        // --- P2-2b: plugin parameter write-on-move (FR-AUT-8 phase 2) -------------
        //
        // Track effects (built-in or hosted external, including return/bus tracks)
        // write through the same ONE "Automation pass" transaction as volume/pan:
        // `beginPluginAutomationWrite` opens/joins the pass, `updatePluginAutomationWrite`
        // sends NORMALISED 0..1 values through the engine's AutomatableParameter
        // (`parameterChangeGestureBegin/End` + `setParameter(native)` via
        // `pluginparam::normalisedToNative`; the engine's AutomationRecordManager
        // flushes the points at 10 Hz), `endPluginAutomationWrite` ends the gesture
        // and seals touch/write passes (latch keeps the pass open until transport
        // stop). Track plugin parameters share `Track::automationMode` with the
        // track's volume/pan; `read` and non-playing transports refuse. A linked-pair
        // member's plugin parameters are ALLOWED (the pair API covers only
        // volume/pan). Master plugin parameters refuse write-on-move with
        // `Master plugin parameters do not support write-on-move.`; clip plugins,
        // instruments and protected nodes refuse with the P2-2a resolution errors.
        // Empty passes leave no undo step and no save; `persist=false` records live
        // (one undo step) but never saves. While `isRecording()` (a take rolls) or
        // during an offline render the write API is refused.

        /** Starts (or joins an open auto-punch-in pass for) a write-on-move gesture
            for `target`'s plugin parameter. Refused when: no session, master target,
            unresolved parameter (clip/instrument/protected/missing), a take is
            recording, transport not playing, offline rendering, `Read` mode, or an
            open pass/gesture belongs to another target. Opens the ONE transaction
            "Automation pass" and calls `parameterChangeGestureBegin`. */
        bool beginPluginAutomationWrite (const PluginParameterTarget& target,
                                         juce::String& error, bool persist = true);

        /** Sends a NORMALISED 0..1 value for the open plugin gesture (finite and
            0..1 checked; outside range is refused). Message thread only; records into
            the open "Automation pass" (no save/restart/refresh here). */
        bool updatePluginAutomationWrite (const PluginParameterTarget& target,
                                          float normalisedValue, juce::String& error);

        /** Ends the open plugin gesture; touch/write punch out and the pass is sealed
            (one save when `persist` and something was recorded); latch (or another
            parameter still auto-punching) keeps the pass open until transport stop. */
        bool endPluginAutomationWrite (const PluginParameterTarget& target,
                                       juce::String& error);

        /** True while the engine reports this plugin parameter as recording
            automation (write pass in progress). */
        bool isPluginParameterAutomationRecording (const PluginParameterTarget& target) const;

        /** Current live value of the plugin parameter as NORMALISED 0..1 (0 when the
            target does not resolve). Public UI/test contract. */
        float getPluginParameterAutomationValue (const PluginParameterTarget& target) const;

        /** True while a write pass (gesture or Write play-start punch-in) is open. */
        bool isAutomationWriteActive() const noexcept { return automationPass.active; }

        /** Start time (seconds) of the open write pass, or < 0 when no pass is open.
            The lane paints the pass area from this x to the playhead. */
        double getAutomationPassStartSeconds() const noexcept
        {
            return automationPass.active ? automationPass.startSeconds : -1.0;
        }

        /** Generalized Read-mode offset gesture (FR-AUT-4 UX §4.4): the existing
            track-volume fader trim (`begin/offset/endTrackVolumeAutomationGesture`)
            is the legacy wrapper for `scope=track, parameter=Volume`. Each drag is ONE
            transaction (`Offset <scope> <param> automation`), one save at the end,
            empty drag writes nothing. `offsetAutomation` outside a gesture applies a
            one-shot offset (the existing `offsetTrackAutomation` /
            `offsetMasterAutomation` behaviour). Track pan / master volume / master pan
            are the new targets; the pair offset gesture stays with the pair API. */
        bool beginAutomationOffsetGesture (AutomationScope scope, int trackIndex,
                                           AutomationParameter parameter, juce::String& error);
        bool offsetAutomation (AutomationScope scope, int trackIndex,
                               AutomationParameter parameter, float delta,
                               juce::String& error, bool persist = true);
        bool endAutomationOffsetGesture();

        // --- Track volume automation (legacy wrappers over the generic API above) ---
        //
        // The curve drives the track's Volume & Pan plugin (`volParam`, paramID
        // "volume"). Its VALUE is the FADER POSITION 0..1 - neither linear gain nor dB -
        // so this API talks dB and converts with the engine's own
        // `decibelsToVolumeFaderPosition` / `volumeFaderPositionToDB`, the same pair
        // `setTrackGainDb` / `getTrackGainDb` already use. `curve` is Tracktion's
        // segment shape (-1..+1, 0 = linear).
        struct VolumeAutomationPoint
        {
            double timeSeconds = 0.0;
            float gainDb = 0.0f;   ///< -60 .. +12 dB
            float curve = 0.0f;    ///< -1 .. +1
        };

        /** Replaces the track's volume automation with `points` (timeline order). Every
            point is validated BEFORE anything changes: a bad point, an empty list or an
            unknown track is refused with `error` (and `lastError`) and the curve is left
            untouched. ONE undo step ("Track volume automation"), then save +
            restartPlayback + change message. Re-applying the same curve REPLACES it
            (clear + add), so it never duplicates points. */
        /** `persist = false` (the transient path used by `MixRecipeApply` on a render
            snapshot or a live scenario switch) skips BOTH the save and the change
            message; the caller decides when the edit reaches the disk. */
        bool setTrackVolumeAutomation (int trackIndex,
                                       const std::vector<VolumeAutomationPoint>& points,
                                       juce::String& error, bool persist = true);

        /** Removes the track's volume automation curve (one undo step). */
        bool clearTrackVolumeAutomation (int trackIndex, juce::String& error,
                                         bool persist = true);

        /** TRIMS the track's whole volume automation curve by `deltaDb`: every point
            moves by the same dB (in fader-position space, clamped to -60..+12 dB) and
            keeps its time and shape. This is what the mixer FADER does during playback:
            the engine reads the curve and would otherwise override a plain
            `setTrackGainDb` on the next block, so the fader "snapped back". ONE undo
            transaction ("Offset track volume automation"); `persist` (default true)
            saves the edit - a drag passes false and saves once on release. No curve
            (0 points), an unknown track or a non-finite delta is refused with `error`
            (and `lastError`) and changes nothing. */
        bool offsetTrackVolumeAutomation (int trackIndex, float deltaDb, juce::String& error,
                                          bool persist = true);

        // --- a FADER DRAG over an automation curve is ONE gesture --------------------
        //
        // `begin` opens the single undo transaction "Offset track volume automation";
        // every `offsetTrackVolumeAutomation` on that track joins it and only re-shapes
        // the curve - NO save, NO change message and NO `restartPlayback()` (a full
        // graph rebuild per mouse-move clicked and dropped). The value follows the
        // curve via `updateToFollowCurve` and the engine picks the new points up from
        // the curve itself. `end` closes the gesture and writes ONCE (save + change
        // message) - an empty gesture writes nothing. Message thread only;
        // `close()`/`open()`/`undo()`/`redo()` drop an unfinished gesture.
        bool beginTrackVolumeAutomationGesture (int trackIndex, juce::String& error);
        bool endTrackVolumeAutomationGesture();

        /** The curve as points in seconds with dB back from the fader position. Empty
            when the track has no automation. Read-only. */
        std::vector<VolumeAutomationPoint> getTrackVolumeAutomation (int trackIndex) const;

        bool setMasterGainDb (float db);
        float getMasterGainDb() const;

        /** Live EBU R128 master loudness (FR-MM-9 / FR-MST-1), measured by the
            engine's `te::LoudnessMeter` inside a pass-through master plugin. The
            plugin is inserted lazily (never in the recipe/scene data; protected
            from remove/bypass). `getMasterLoudness()` is a lock-free snapshot safe
            to call on the message thread at UI rate; `resetMasterLoudness()` calls
            the meter's own `requestReset()` (applied on the next audio block). */
        struct MasterLoudnessReading
        {
            float integratedLufs = -100.0f;
            float shortTermLufs = -100.0f;
            float momentaryLufs = -100.0f;
            float truePeakDb = -100.0f;
            float loudnessRangeLu = 0.0f;
            bool integratedValid = false;
            bool shortTermValid = false;
            bool momentaryValid = false;
            bool loudnessRangeValid = false;
            bool available = false;   ///< the meter plugin exists and is loaded
        };

        MasterLoudnessReading getMasterLoudness();
        void resetMasterLoudness();

        //==============================================================================
        // Reference A/B monitoring (FR-AB-1..5, Epic 9 R6-6; P4-3).
        //
        // The reference is the frozen `cm` master (or a user-picked WAV), opened
        // READ-ONLY (never copied into the session/cm project). Playback/switching
        // runs in a protected master plugin (`AbReferencePlugin`) inserted after the
        // loudness meter and before the master volume; the reference is never a
        // track, never part of the mix data (recipes/scenes) and bypassed in every
        // offline render. A/B state (reference path, monitor mode, measurements) is
        // TRANSIENT monitoring state: never written to the Edit, notes or recipe, and
        // a reopened session starts with A/B off. Matching is attenuation-only.
        bool loadAbReference (const juce::File& file, juce::String& error,
                              ab_reference::AbSource source
                                  = ab_reference::AbSource::userFile);
        void clearAbReference();
        bool hasAbReference() const noexcept;
        ab_reference::AbReferenceInfo getAbReferenceInfo() const;

        /** Mix (false) / Reference (true) monitor side. Selecting the reference
            without a loaded reference is refused (false, mode unchanged). */
        bool setAbMonitorMode (ab_reference::AbMonitorMode mode);
        ab_reference::AbMonitorMode getAbMonitorMode() const noexcept;
        bool toggleAbReference();

        /** Last completed comparison (invalid until a measurement succeeds). */
        ab_reference::AbComparison getAbComparison() const;

        /** Background A/B measurement over [startSeconds, endSeconds] (FR-AB-3).
            The mix is rendered offline to an OS TEMP file (never `studio/Renders`,
            never a deliverable; monitor limiter bypassed, plain render) and both
            sides are measured with the engine's `te::LoudnessMeter`; the reference
            is streamed read-only over the same span (t -> t, shorter = silence).
            Returns false + `error` when it cannot start (no reference, no session,
            empty/invalid range, already measuring). `done` runs on the message
            thread (`MessageManager::callAsync`): `ok=false` with a reason on
            failure/cancel; temporary files are removed. Cancel takes effect
            promptly; `startAbMeasurement` may be followed by `cancelAbMeasurement`
            at any time. The result is stored as the last comparison and applied as
            attenuation-only loudness matching on the monitor plugin. */
        bool startAbMeasurement (double startSeconds, double endSeconds, juce::String& error,
                                 std::function<void (bool ok, const juce::String& err)> done);
        void cancelAbMeasurement();
        bool isAbMeasuring() const noexcept;
        /** True while a measurement owns the Edit for its offline mix render
            (from start until the completion/cancel callback ran). Mutating
            Session calls and `save()`/`saveAs()` are refused while true; the UI
            lock (`MainComponent::anyExportBusy`) includes this state. After
            completion or a cancelled completion it is false again. */
        bool isEditLockedByAbMeasurement() const noexcept;
        float getAbMeasurementProgress() const noexcept;

        /** Report snapshot for `range` (FR-MST-6/FR-AB-3): valid only when a
            reference is loaded and a valid comparison was made over the same span
            (start/end match within 1 ms; a non-empty `range.label` is copied into
            `evaluated.label`). An empty range (end <= start) accepts the last
            comparison as-is. Otherwise returns an invalid snapshot. */
        ab_reference::AbReportSnapshot getAbReportSnapshot (
            const ab_reference::AbEvaluationRange& range) const;

        /** Export/render safety (FR-AB-4; analogous to `clearMonitoringBypass`):
            `stopAbForRender` switches the monitor to Mix and suspends reference
            processing (the plugin also bypasses in any offline render);
            `clearAbForRender` lifts the suspension so A/B can be used again. */
        void stopAbForRender();
        void clearAbForRender();

       #if RRS_STUDIO_TEST_HOOKS
        /** Test hook: slows the background reference measurement (cancel-aware). */
        static void setAbMeasurementTestDelayMsForTests (int totalDelayMs);
        static void clearAbMeasurementTestHooksForTests();
       #endif

        bool setMasterPan (float pan);                     ///< -1 (L) .. 0 (centre) .. 1 (R)
        float getMasterPan() const;
        bool setMasterMute (bool shouldMute);
        bool isMasterMuted() const;

        //==============================================================================
        // Plugin hosting (FR-MIX-4/6, Epic 3)
        //
        // Only *hosted* (external) plugins are exposed to the UI: the default
        // volume/pan and level-meter plugins the engine adds to every track stay
        // out of the list so they can neither be removed nor shown as "plugins".
        // Plugin state serialises with the project because each plugin lives in
        // the Edit's ValueTree.
        struct PluginInfo
        {
            juce::String name;
            juce::String format;      ///< e.g. "VST3", "AudioUnit", "LV2".
            bool missing = false;     ///< Plugin file uninstalled / failed to load.
        };

        /** Number of hosted (external) plugins on a track. */
        int getNumPlugins (int trackIndex) const;
        PluginInfo getPluginInfo (int trackIndex, int pluginIndex) const;

        /** Vendor + name of every hosted (external) plugin on a track, in chain
            order. Read-only identity list: a JSON mix recipe uses it to stay
            IDEMPOTENT (a plugin already in the chain is recognised and never
            inserted twice), and it carries the vendor, which `PluginInfo` does not. */
        struct PluginIdentity
        {
            juce::String vendor;
            juce::String name;

            /** 0-based index among the scope's external plugins (chain order). */
            int index = 0;
            /** File uninstalled / plugin failed to load. */
            bool missing = false;
            /** Hosted format name (`PluginDescription::pluginFormatName`), for the
                FX chain badge (`VST`/`AU`/`LV2`). Empty when unknown. */
            juce::String format;
            /** v3 (P1-4): engine `Plugin::isEnabled()` — false = bypassed. */
            bool enabled = true;
            /** True for instrument/synth plugins (never matched by effect-settings transfer). */
            bool isInstrument = false;
        };

        std::vector<PluginIdentity> getTrackPlugins (int trackIndex) const;

        /** External (hosted) plugins on the MASTER chain, in chain order; the
            monitoring limiter (`rrsMonitorLimiter`) and the engine's level meter are
            excluded (they are not mix plugins). `index` is the 0-based external
            ordinal, matching the recipe's `ordinal` field. */
        std::vector<PluginIdentity> getMasterPlugins() const;

        /** Reads an external plugin's current state (message thread only). Uses the
            live instance when loaded; falls back to the Edit's ValueTree snapshot when
            the plugin is missing / has no instance. */
        bool getExternalPluginState (int trackIndex, int pluginIndex,
                                     juce::MemoryBlock& out, juce::String& error) const;

        /** Applies `state` to an external plugin on a track: setStateInformation +
            flushPluginStateToValueTree inside ONE undo action (undo/redo restore
            the state). Equal bytes are a no-op (no undo step, no save). `persist =
            false` skips the save and change notification (transient recipe/scene
            path). Message thread only. */
        bool setExternalPluginState (int trackIndex, int pluginIndex,
                                     const juce::MemoryBlock& state, juce::String& error,
                                     bool persist = true);

        /** Inserts an external plugin into the MASTER chain BEFORE the monitoring
            limiter (or before the `externalOrdinal`-th external plugin when >= 0),
            as ONE undo step + save. Effects only; returns false with `error` when it
            cannot be created or added. */
        bool insertMasterPlugin (const juce::PluginDescription&, juce::String& error,
                                 int externalOrdinal = -1);

        /** Removes the hosted plugin at `masterPluginIndex` (index AMONG the master's
            external plugins; the monitor limiter and level meter are never addressable)
            as ONE undo step, then commits (suppressed under `ScopedWriteSuppression`). */
        bool removeMasterPlugin (int pluginIndex, juce::String& error);

        /** Removes the built-in master effect at `builtinIndex` (index AMONG the
            master's built-ins, same numbering as `getMasterBuiltinPlugins`) as ONE undo
            step. Never removes the monitor limiter or level meter. */
        bool removeMasterBuiltinPlugin (int builtinIndex, juce::String& error);

        /** Reorders the master chain (P3-2, FR-MM-8/FR-MX-5): moves the built-in
            / external plugin at `fromIndex` to `toIndex` (indices in the same
            numbering as `getMasterBuiltinPlugins` / `getMasterPlugins`). ONE undo
            step + save. The monitor limiter, level meter and loudness meter are
            never addressable and keep their place. */
        bool moveMasterBuiltinPlugin (int fromBuiltinIndex, int toBuiltinIndex,
                                      juce::String& error);
        bool moveMasterPlugin (int fromPluginIndex, int toPluginIndex,
                               juce::String& error);

        /** P1-1 headless reopen: after a plugin scan, re-initialise every external
            plugin that opened as missing once its plugin is now in the engine's known
            list (`ExternalPlugin::forceFullReinitialise`). Returns how many loaded. */
        int reinitialiseMissingExternalPlugins();

        /** Master external siblings of the track state API (same contracts). */
        bool getMasterPluginState (int pluginIndex, juce::MemoryBlock& out,
                                   juce::String& error) const;
        bool setMasterPluginState (int pluginIndex, const juce::MemoryBlock& state,
                                   juce::String& error, bool persist = true);

        // --- Built-in (Tracktion) effects ----------------------------------------
        //
        // The engine's own effects need no binaries, so a mix can be built on a machine
        // with nothing installed (and a recipe stays reproducible). The catalogue
        // (stable ids + names) is `studio/BuiltinEffects.h`; the PARAMETERS are read
        // from the live plugin, so they always match the pinned engine.
        //
        // `pluginIndex` in this block is the index AMONG the track's built-in effects
        // (0-based, chain order) - NOT the external-plugin index of `getPluginInfo`.
        struct BuiltinPluginInfo
        {
            juce::String typeId;      ///< "reverb", "eq", ...
            juce::String xmlTypeName; ///< the engine's plugin type name
            int pluginIndex = -1;     ///< index among this track's built-ins
            /** v3 (P1-4): engine `Plugin::isEnabled()` — false = bypassed. */
            bool enabled = true;
        };

        std::vector<BuiltinPluginInfo> getTrackBuiltinPlugins (int trackIndex) const;

        /** Inserts a built-in effect into the track's FX zone as ONE undo step, then
            saves and notifies. An unknown `typeId` is refused with `error` (which
            lists what is available) and changes nothing. */
        bool insertBuiltinPlugin (int trackIndex, const juce::String& typeId,
                                  juce::String& error);

        /** Removes the built-in effect at `builtinIndex` (index AMONG the track's
            built-ins, chain order) as ONE undo step, then saves and notifies. The
            other built-ins keep their relative order. */
        bool removeBuiltinPlugin (int trackIndex, int builtinIndex, juce::String& error);

        /** One parameter of a built-in effect, in the parameter's OWN units. */
        struct BuiltinParameterInfo
        {
            juce::String paramID;   ///< `AutomatableParameter::paramID`
            juce::String name;      ///< human name (`getParameterName`)
            float minValue = 0.0f;
            float maxValue = 0.0f;
            float defaultValue = 0.0f;
            float currentValue = 0.0f;  ///< the live value (a scratch instance: default)
        };

        /** The parameter catalogue of the built-in at `pluginIndex` on `trackIndex`. */
        std::vector<BuiltinParameterInfo> getBuiltinPluginParameters (int trackIndex,
                                                                     int pluginIndex) const;

        /** The same catalogue for a TYPE, from a scratch instance that is never
            inserted: this is how a mix recipe validates `params` BEFORE it mutates
            anything. Empty when the type is unknown or cannot be created. */
        std::vector<BuiltinParameterInfo> getBuiltinEffectParameters (const juce::String& typeId) const;

        /** Sets one parameter by id or by name (case-insensitive), clamped to the
            parameter's own range. False + `error` when it does not exist. One
            undo step ("Set built-in effect parameter") per call, except when
            joining an open drag gesture (see beginBuiltinParameterGesture).
            `persist = false` skips BOTH the save and the change notification (the
            transient recipe/scene path; the caller saves once at the end). */
        bool setBuiltinPluginParameter (int trackIndex, int pluginIndex,
                                        const juce::String& nameOrId, float value,
                                        juce::String& error, bool joinGesture = false,
                                        bool persist = true);

        /** Opens one undo transaction for a slider drag: subsequent
            setBuiltinPluginParameter(..., joinGesture = true) calls record into
            it without saving, and endBuiltinParameterGesture() writes once. */
        void beginBuiltinParameterGesture (const juce::String& transactionName
                                           = "Set built-in effect parameter");
        void endBuiltinParameterGesture();

        // --- Master-bus built-in effects (FR-MM-8) --------------------------------
        //
        // The same catalogue as the track inserts, on the Edit's MASTER plugin list:
        // a compressor or an EQ on the master shapes the offline render too
        // (`Renderer::Parameters::useMasterPlugins`), which is what a mastering chain
        // needs. `pluginIndex` is the index AMONG the master's built-ins.
        std::vector<BuiltinPluginInfo> getMasterBuiltinPlugins() const;

        /** Parameter catalogue + live values of one master built-in (index AMONG
            master built-ins, same numbering as `getMasterBuiltinPlugins`). */
        std::vector<BuiltinParameterInfo> getMasterBuiltinPluginParameters (int pluginIndex) const;

        /** Inserts a built-in effect into the master chain BEFORE the monitor limiter
            (which stays last), as ONE undo step, then saves and notifies. An unknown
            `typeId` is refused with `error` (listing what is available). */
        bool insertMasterBuiltinPlugin (const juce::String& typeId, juce::String& error);

        /** Sets one parameter of a master built-in by id or by name (case-insensitive),
            clamped to its range. False + `error` when it does not exist.
            `persist = false` skips both the save and the change notification. */
        bool setMasterBuiltinPluginParameter (int pluginIndex, const juce::String& nameOrId,
                                              float value, juce::String& error,
                                              bool joinGesture = false, bool persist = true);

        /** Inserts a hosted plugin onto a track's plugin chain. Appends when
            `pluginIndex` < 0. Persists the session. Returns false with
            getLastError() set when the plugin cannot be created. */
        bool insertPlugin (int trackIndex, const juce::PluginDescription&, int pluginIndex = -1);

        /** Inserts a hosted plugin at `externalOrdinal` among the track's EXTERNAL
            plugins (clamped to the end when past the chain), so a recipe scene can
            keep its ordinal positions. One undo step + save, same placement rules
            as `insertPlugin`. */
        bool insertPluginAtExternalOrdinal (int trackIndex,
                                            const juce::PluginDescription&,
                                            int externalOrdinal);

        /** Removes the hosted plugin at `pluginIndex` (its editor window closes
            with it). Persists the session. */
        bool removePlugin (int trackIndex, int pluginIndex);

        /** Shows (or brings to front) a hosted plugin's editor window. Message
            thread only; the window is created by StudioUIBehaviour. Releases the
            slot's in-window editor of the same plugin first (one editor per
            instance). Returns false when no window is showing afterwards. */
        bool showPluginEditor (int trackIndex, int pluginIndex);

        //==============================================================================
        // C3 — editor slot for the unified FX window (docs/UX_FX_WINDOW.md §3.7).
        //
        // One in-window editor at a time, owned by this slot (a `unique_ptr` on the
        // message thread); callers only parent the returned Component. A separate
        // window is owned by the engine's `PluginWindowState` (`pluginWindow`).
        // The slot never creates an editor while the plugin's separate window is
        // showing and never leaves a second editor on the same instance.
        //
        // acquire*: returns the slot's editor (parents it in the FX window).
        //   nullptr + empty error  = the plugin provides no in-window editor.
        //   nullptr + error        = refused/failed (missing plugin, window open,
        //                            plugin threw from createEditor).
        // release*: destroys the slot's embedded editor of that source (destroy
        //   before creating the next one / before removing the plugin / on close).
        // is*PluginEditorWindowOpen: the plugin's separate window exists/shows.
        // close*PluginEditorWindow: closes/drops the separate window (Embed step 1);
        //   returns true when no window remains.
        juce::Component* acquireTrackPluginEditor (int trackIndex, int pluginIndex,
                                                   juce::String& error);
        juce::Component* acquireClipPluginEditor (int trackIndex, int clipIndex,
                                                  int pluginIndex, juce::String& error);
        void releaseTrackPluginEditor();
        void releaseClipPluginEditor();
        bool isTrackPluginEditorWindowOpen (int trackIndex, int pluginIndex) const;
        bool isClipPluginEditorWindowOpen (int trackIndex, int clipIndex,
                                           int pluginIndex) const;
        bool closeTrackPluginEditorWindow (int trackIndex, int pluginIndex);
        bool closeClipPluginEditorWindow (int trackIndex, int clipIndex, int pluginIndex);

        /** Master-chain siblings of the editor slot (P3-2): the same one-editor
            slot, addressed by the 0-based index AMONG the master's external plugins
            (`getMasterPlugins`). Separate window API mirrors the track one. */
        juce::Component* acquireMasterPluginEditor (int pluginIndex, juce::String& error);
        void releaseMasterPluginEditor();
        bool isMasterPluginEditorWindowOpen (int pluginIndex) const;
        bool closeMasterPluginEditorWindow (int pluginIndex);
        bool bringMasterPluginEditorWindowToFront (int pluginIndex);
        bool showMasterPluginEditor (int pluginIndex);

        /** Brings the plugin's separate editor window to the front (restores it
            if minimised, then `toFront(true)`); does not create a new window.
            Returns false when no window is open. */
        bool bringTrackPluginEditorWindowToFront (int trackIndex, int pluginIndex);
        bool bringClipPluginEditorWindowToFront (int trackIndex, int clipIndex,
                                                 int pluginIndex);

        /** True when the slot currently owns an in-window editor (diagnostic). */
        bool hasEmbeddedPluginEditor() const noexcept   { return embeddedEditor != nullptr; }

        //==============================================================================
        // Clip plugin instances (C2): plugins hosted on an AUDIO clip's own
        // `pluginList` (Tracktion stores them as `<PLUGIN>` children of `<AUDIOCLIP>`).
        // Only `AudioClipBase` clips can host them (wave/audio; a MIDI clip has no
        // plugin list). Message-thread only; every structural change is ONE undo step,
        // saves and notifies. The clip is addressed by `(trackIndex, clipIndex)` like the
        // other clip APIs, and durably by its `EditItemID` string (survives save/reopen,
        // move, trim; split/duplicate/recreate changes it).
        //
        // The engine caps a clip at `maxPluginsOnClip` (5) plugins TOTAL (built-in +
        // external). `pluginIndex` in the external API is the index AMONG the clip's
        // external plugins (chain order); `builtinIndex` is the index AMONG the clip's
        // built-in studio effects (same convention as the track built-in API).

        /** Stable id of the clip at `(trackIndex, clipIndex)` (`itemID.toString()`),
            or empty when there is no such clip. */
        juce::String getClipId (int trackIndex, int clipIndex) const;

        /** Index of the clip with `clipId` in `track->getClips()`, or -1. */
        int findClipIndexById (int trackIndex, const juce::String& clipId) const;

        /** External (hosted) plugins on the clip, in chain order (`index` is the
            0-based ordinal among the clip's external plugins). */
        std::vector<PluginIdentity> getClipPlugins (int trackIndex, int clipIndex) const;

        /** Total number of plugins in the clip's own plugin list — ALL kinds,
            including engine nodes that are neither studio built-ins nor hosted
            plugins (the true capacity count for the engine's `maxPluginsOnClip`). */
        int getClipPluginListSize (int trackIndex, int clipIndex) const;

        /** Inserts an external effect at the end of the clip's plugin list. Rejects
            instruments/non-effects and incompatible layouts, and refuses when the clip
            is at the engine limit (5 plugins total). ONE undo step + save. */
        bool insertClipPlugin (int trackIndex, int clipIndex,
                               const juce::PluginDescription&, juce::String& error);

        /** Inserts an external effect at `externalOrdinal` among the clip's external
            plugins (clamped to the end), same rules as `insertClipPlugin`. */
        bool insertClipPluginAtExternalOrdinal (int trackIndex, int clipIndex,
                                                const juce::PluginDescription&,
                                                int externalOrdinal, juce::String& error);

        /** Removes the clip's external plugin at `pluginIndex` (ONE undo step + save). */
        bool removeClipPlugin (int trackIndex, int clipIndex, int pluginIndex,
                               juce::String& error);

        /** Reads an external clip plugin's state (live instance, ValueTree fallback). */
        bool getClipPluginState (int trackIndex, int clipIndex, int pluginIndex,
                                 juce::MemoryBlock& out, juce::String& error) const;

        /** Applies `state` to an external clip plugin: ONE undo transaction addressed
            by clip + plugin `EditItemID` (undo/redo restore the state), equal bytes are
            a no-op; `persist = false` skips save + change notification. */
        bool setClipPluginState (int trackIndex, int clipIndex, int pluginIndex,
                                 const juce::MemoryBlock& state, juce::String& error,
                                 bool persist = true);

        /** Shows a hosted clip plugin's editor window (separate window). Releases
            the slot's in-window editor of the same plugin first. */
        bool showClipPluginEditor (int trackIndex, int clipIndex, int pluginIndex);

        /** True when the clip at (trackIndex, clipIndex) is an `AudioClipBase`
            (only audio clips can host plugins; MIDI clips cannot). */
        bool isAudioClip (int trackIndex, int clipIndex) const;

        /** Built-in studio effects on the clip (`pluginIndex` = index among the
            clip's built-ins). */
        std::vector<BuiltinPluginInfo> getClipBuiltinPlugins (int trackIndex,
                                                              int clipIndex) const;

        /** Inserts a built-in effect at the end of the clip's plugin list (unknown
            type refused with the list; engine clip limit refused). ONE undo step + save. */
        bool insertClipBuiltinPlugin (int trackIndex, int clipIndex,
                                      const juce::String& typeId, juce::String& error);

        /** Removes the clip's built-in at `builtinIndex` (ONE undo step + save). */
        bool removeClipBuiltinPlugin (int trackIndex, int clipIndex, int builtinIndex,
                                      juce::String& error);

        /** Parameter catalogue + live values of the clip's built-in at `builtinIndex`. */
        std::vector<BuiltinParameterInfo> getClipBuiltinPluginParameters (int trackIndex,
                                                                          int clipIndex,
                                                                          int builtinIndex) const;

        /** Sets one parameter of the clip's built-in by id or exact name (case-
            insensitive), clamped to its range. One undo step (addressed by clip +
            plugin `EditItemID`, never by index) unless joining an open drag gesture.
            Equal values are a no-op; `persist = false` skips save + change. */
        bool setClipBuiltinPluginParameter (int trackIndex, int clipIndex, int builtinIndex,
                                            const juce::String& nameOrId, float value,
                                            juce::String& error, bool joinGesture = false,
                                            bool persist = true);

        //==============================================================================
        // P1-4: per-plugin bypass (`enabled`) + transient monitoring bypass (A/B).
        //
        // Per-plugin: `te::Plugin::setEnabled` (engine flag, undo-able, persisted in
        // the Edit + captured as `enabled` in v3 scenes/recipes). Equal value is a
        // no-op; `persist = false` skips save + change message; a plugin that cannot
        // be disabled (`canBeDisabled() == false`) is refused with `error`.
        bool setPluginEnabled (int trackIndex, int pluginIndex, bool shouldBeEnabled,
                               juce::String& error, bool persist = true);
        bool setBuiltinPluginEnabled (int trackIndex, int builtinIndex, bool shouldBeEnabled,
                                      juce::String& error, bool persist = true);
        bool setMasterPluginEnabled (int pluginIndex, bool shouldBeEnabled,
                                     juce::String& error, bool persist = true);
        bool setMasterBuiltinPluginEnabled (int builtinIndex, bool shouldBeEnabled,
                                            juce::String& error, bool persist = true);
        bool setClipPluginEnabled (int trackIndex, int clipIndex, int pluginIndex,
                                   bool shouldBeEnabled, juce::String& error,
                                   bool persist = true);
        bool setClipBuiltinPluginEnabled (int trackIndex, int clipIndex, int builtinIndex,
                                          bool shouldBeEnabled, juce::String& error,
                                          bool persist = true);

        enum class MonitoringBypassScope
        {
            none,
            trackFx,          ///< the track's effect chain + its audio clips' plugins
            trackInstrument,  ///< the MIDI track's instrument
            masterFx,         ///< the master chain (never the monitor limiter or meter)
            allFx             ///< every track's FX/instrument/clips + master FX
        };

        /** Transient A/B bypass: disables the plugins in `scope` WITHOUT undo, save,
            project/scene data or touching `rrsMonitorLimiter` / `LevelMeterPlugin`.
            Calling it again replaces the previous bypass; `clearMonitoringBypass()`
            restores every plugin it disabled. Never written to the Edit: `save()`,
            render/export and `close()` lift the bypass first. */
        bool setMonitoringBypass (MonitoringBypassScope scope, int trackIndex = -1);
        void clearMonitoringBypass();
        bool isMonitoringBypassActive() const noexcept { return monitoringBypassActive; }
        MonitoringBypassScope getMonitoringBypassScope() const noexcept
        {
            return monitoringBypassScope;
        }
        int getMonitoringBypassTrackIndex() const noexcept
        {
            return monitoringBypassTrackIndex;
        }

        /** Opens one undo transaction for a slider drag on a clip built-in: subsequent
            `setClipBuiltinPluginParameter(..., joinGesture = true)` calls record into it
            without saving, and `endClipBuiltinPluginParameterGesture()` writes once. */
        void beginClipBuiltinPluginParameterGesture (
            const juce::String& transactionName = "Set clip built-in effect parameter");
        void endClipBuiltinPluginParameterGesture();

        //==============================================================================
        // Instrument hosting + MIDI input + MIDI clips (Epic 5 — FR-MIDI-1..4)
        //
        // Virtual instruments live in a dedicated *instrument slot* on a MIDI
        // track, separate from the effect insert chain (see studio/PluginSelection.h).
        // MIDI input devices are the engine's `MidiInputDevice`s; the selected
        // device is routed to an armed MIDI track. MIDI recording uses the
        // engine transport exactly like audio: arm a MIDI track, select a MIDI
        // input, and record; Tracktion captures the incoming messages into a MIDI
        // clip. Note edits are addressed by `clipIndex` in `track->getClips()`
        // and note positions in *clip beats* (the piano-roll coordinate space).

        /** Inserts an instrument plugin into a track's instrument slot and marks
            the track as a MIDI/instrument track. Instruments belong on MIDI
            tracks, never in the effect insert chain. Persists. Returns false with
            getLastError() set when the plugin is not an instrument, when the
            destination track already hosts an instrument (instrument-first chain:
            one instrument per track), or when it cannot be created.

            Target resolution: when `trackIndex` is a hardware *input* track the
            instrument is *not* hosted there — a separate MIDI track is created
            and the instrument goes on it, leaving the input track's marker,
            device and monitoring completely untouched (an insert must never kill
            the mic). `getLastInstrumentInsertTrack()` returns where it landed and
            `lastInstrumentInsertCreatedTrack()` reports whether a new track was
            auto-created. Any other track hosts the instrument directly. */
        bool insertInstrumentPlugin (int trackIndex, const juce::PluginDescription&);

        /** Inserts one of Tracktion's built-in instruments by xml type name
            (e.g. "4osc", "sampler"). Used by the headless self-test/tests as a
            deterministic stand-in when no VST3 instrument is installed. Marks the
            destination track as a MIDI track (an input-track target auto-creates a
            separate MIDI track exactly as `insertInstrumentPlugin` does) and
            rejects a second instrument on the same track. Persists. */
        bool insertBuiltInInstrument (int trackIndex, const juce::String& xmlTypeName);

        /** True when the track already hosts an instrument in its slot. */
        bool trackHasInstrument (int trackIndex) const;

        /** Engine track index the last successful instrument insert landed on,
            or -1. When the requested target was an input track this is the
            auto-created MIDI track, not the input track. */
        int getLastInstrumentInsertTrack() const { return lastInstrumentInsertTrack; }

        /** True when the last instrument insert auto-created a MIDI track (the
            requested target was an input track). Drives the UI status message. */
        bool lastInstrumentInsertCreatedTrack() const { return lastInstrumentInsertCreatedTrackFlag; }

        /** Removes the track's hosted instrument (built-in or external) and, when
            the track was converted from an input track, restores its input state
            (marker, mapping, trim, monitoring). Persists. */
        bool removeInstrument (int trackIndex);

        /** Explicitly converts an input track to a MIDI track, remembering how to
            restore it. Returns false for a non-input track. Removing the hosted
            instrument afterwards returns the track to its input state. */
        bool convertTrackToMidi (int trackIndex);

        /** True when the track was converted from an input track and carries the
            restore marker (so removing its instrument restores the input). */
        bool trackWasConvertedFromInput (int trackIndex) const;

        /** Names of the MIDI input devices the engine currently knows about
            (empty when none). Message thread only. */
        juce::StringArray getMidiInputDeviceNames() const;
        int getNumMidiInputDevices() const;

        /** Enables/disables the MIDI input device at `index`. Enabling makes its
            messages available to targeted tracks. Persists the selection. */
        bool setMidiInputDeviceEnabled (int index, bool enabled);

        /** The MIDI input device name currently selected for routing, or empty.
            Persisted on the Edit state tree. */
        juce::String getSelectedMidiInputName() const;

        /** Selects the MIDI input device by name (also enables it). An empty name
            clears the selection. Switching away from a previously selected
            device removes that device's track targets and record-enables, so an
            armed MIDI track cannot keep listening to the old controller. */
        bool setSelectedMidiInput (const juce::String& name);

        /** Arms/disarms a MIDI track: routes the selected MIDI input to the track
            and toggles its record-enable. Returns false with getLastError() set
            when the track is not a MIDI track or no MIDI input is selected. The
            playback graph is rebuilt and pending device updates are flushed
            *before* the input instances are enumerated, so a just-enabled
            controller's instance exists and routing does not spuriously fail
            (it is retried once if it still is not found). */
        bool armMidiTrack (int trackIndex, bool shouldArm);
        bool isMidiTrackArmed (int trackIndex) const;

        // --- MIDI clips + piano-roll note editing (FR-MIDI-2) ---
        struct MidiClipInfo
        {
            int trackIndex = -1;
            int clipIndex = -1;
            juce::String name;
            double startSeconds = 0.0;
            double lengthSeconds = 0.0;
            bool isMuted = false;
            int numNotes = 0;
        };

        struct MidiNoteInfo
        {
            int noteNumber = 60;        ///< MIDI pitch (0..127).
            int velocity = 100;         ///< 1..127.
            double startBeats = 0.0;    ///< Start, in beats, from the clip start.
            double lengthBeats = 0.25;  ///< Duration, in beats.
        };

        /** All MIDI clips on a track, sorted by timeline start. */
        std::vector<MidiClipInfo> getMidiClips (int trackIndex) const;
        bool getMidiClipInfo (int trackIndex, int clipIndex, MidiClipInfo&) const;

        /** The notes in a MIDI clip, in clip-beat order (the piano-roll view). */
        std::vector<MidiNoteInfo> getMidiNotes (int trackIndex, int clipIndex) const;

        /** Inserts an empty MIDI clip of `lengthSeconds` at `startSeconds`.
            Returns the new clip's index in `track->getClips()`, or -1. */
        int createMidiClip (int trackIndex, double startSeconds, double lengthSeconds);

        /** Piano-roll edits, each one undoable transaction. Positions are in clip
            beats. `addMidiNote` returns the new note's index, or -1. */
        int addMidiNote (int trackIndex, int clipIndex, int noteNumber,
                         double startBeats, double lengthBeats, int velocity = 100);
        bool moveMidiNote (int trackIndex, int clipIndex, int noteIndex,
                           int newNoteNumber, double newStartBeats);
        bool resizeMidiNote (int trackIndex, int clipIndex, int noteIndex, double newLengthBeats);
        bool removeMidiNote (int trackIndex, int clipIndex, int noteIndex);

        /** Sets a MIDI clip's timeline length (seconds). Persists. */
        bool setMidiClipLength (int trackIndex, int clipIndex, double lengthSeconds);

        //==============================================================================
        // Plugin preset management (FR-MIX-6)
        //
        // User presets store the hosted plugin's raw JUCE state
        // (`getStateInformation`/`setStateInformation`) under the app preset
        // folder, one subfolder per plugin. Message-thread only; no audio-thread
        // work.

        /** Stable key for the plugin's user-preset folder, or empty when the
            plugin does not exist. */
        juce::String getPluginPresetKey (int trackIndex, int pluginIndex) const;

        /** Saves the plugin's current state as a named user preset. */
        bool savePluginPreset (int trackIndex, int pluginIndex, const juce::String& name);

        /** Names of the user presets stored for the plugin (sorted). */
        juce::StringArray listPluginPresets (int trackIndex, int pluginIndex) const;

        /** Loads a named user preset into the plugin: applies the JUCE state,
            flushes it into the Edit so save/reopen keeps it, and persists. */
        bool loadPluginPreset (int trackIndex, int pluginIndex, const juce::String& name);

        /** Overrides the preset root directory (tests / future Settings UI). */
        void setPresetDirectory (const juce::File& rootDirectory);
        juce::File getPresetDirectory() const;

        //==============================================================================
        // Routing: output assignment + submix folders + aux sends (FR-MIX-2, Epic 3)
        //
        // `trackIndex` is an engine audio-track index (as returned by
        // `getNumAudioTracks()`); cue-return tracks are audio tracks too and are
        // included in that ordering.

        // --- Per-track output assignment (FR-MIX-4 substrate for cue mixes) ---
        /** Hardware output device IDs available on the open device (empty when
            no device is open). Used to route a track/return to a specific pair. */
        juce::StringArray getAvailableOutputDeviceIDs() const;
        /** Human-readable labels for the IDs above, in the same order. */
        juce::StringArray getAvailableOutputDeviceNames() const;

        bool setTrackOutputToDevice (int trackIndex, const juce::String& deviceID);
        /** Clears the track's output back to the default audio out. */
        bool setTrackOutputToDefault (int trackIndex);
        juce::String getTrackOutputDevice (int trackIndex) const;
        /** True when the track (or the submix it belongs to) plays to a real
            hardware device rather than the default output. */
        bool trackHasDedicatedOutput (int trackIndex) const;

        // --- Submix folders (track -> bus/group -> master, FR-MIX-2) ---
        /** Creates a submix folder at the end of the track list. Returns its
            index among submix folders, or -1 on failure. */
        int createSubmixFolder (const juce::String& name);
        int getNumSubmixFolders() const;
        juce::String getSubmixFolderName (int folderIndex) const;
        /** Moves an audio track into the given submix folder. */
        bool addTrackToSubmix (int trackIndex, int folderIndex);
        /** Moves a track out of its submix folder (back to the top level). */
        bool removeTrackFromSubmix (int trackIndex);
        /** Index of the submix folder containing `trackIndex`, or -1. */
        int getTrackSubmixFolder (int trackIndex) const;

        // --- Software cue mixes (FR-MON-3 / FR-MON-4 [hard], Epic 3) ---
        struct CueMixInfo
        {
            int index = -1;                 ///< Positional cue index (0-based).
            juce::String name;
            int busNumber = -1;             ///< Stable aux bus id.
            int returnTrackIndex = -1;      ///< Engine audio-track index of the return.
            juce::String outputDeviceID;    ///< Assigned hardware output device.
            bool hasDedicatedOutput = false;///< Routed to a device other than the main out.
        };

        int getNumCueMixes() const;
        /** Creates a cue: an aux-return bus track fed by per-track sends. The
            return is routed to the next free hardware output pair when one is
            available (otherwise it falls back to the main output — flagged in
            the returned info). Returns the cue index, or -1 on failure. */
        int createCueMix (const juce::String& name);
        bool removeCueMix (int cueIndex);
        CueMixInfo getCueMix (int cueIndex) const;
        bool setCueMixName (int cueIndex, const juce::String& name);
        bool setCueMixOutputDevice (int cueIndex, const juce::String& deviceID);

        /** True when `trackIndex` is a software cue's return/bus track. */
        bool isCueReturnTrack (int trackIndex) const;

        /** The cue send from `trackIndex` to `cueIndex`. Enabling creates the
            aux-send point on first use. */
        bool isCueSendEnabled (int trackIndex, int cueIndex) const;
        bool setCueSendEnabled (int trackIndex, int cueIndex, bool shouldEnable,
                                bool persist = true);
        /** Send level in dB (-100 = effectively off). Returns -100 when unset.
            `enableIfDisabled = false` keeps a disabled send disabled (mixer drag). */
        float getCueSendLevelDb (int trackIndex, int cueIndex) const;
        bool setCueSendLevelDb (int trackIndex, int cueIndex, float db,
                                bool persist = true, bool enableIfDisabled = true);

        /** ONE undo gesture for a mixer send drag: `begin` opens a single undo
            transaction; `setCueSendLevelDb(..., persist=false, ...)` calls join it
            (no per-move undo/save); `end` saves once and seals the transaction. */
        void beginCueSendGesture();
        void endCueSendGesture();
        /** Apply a send level directly (used by the undoable action; no undo). */
        void applyCueSendLevelDirect (const tracktion::EditItemID& trackId, int busNumber,
                                      float db);

        /** Transient "listen to bus" monitor mode (A3): routes the selected cue
            return track to the MAIN output and sets every other track's output to
            NONE (so it still processes its aux sends into the return but is not
            heard directly). Never touches mix mute flags and never persists:
            `save()`/`saveAs()`/`close()`/`clearCueMixListening()` restore every
            output device, and only ONE cue can be listened to at a time. Message
            thread only. */
        bool setCueMixListening (int cueIndex, bool shouldListen);
        bool isCueMixListening (int cueIndex) const;
        int getListeningCueMixIndex() const noexcept { return listeningCueMixIndex; }
        void clearCueMixListening();

        //==============================================================================
        // Metering
        InputLevels& getInputLevels() noexcept                  { return inputLevels; }
        const InputLevels& getInputLevels() const noexcept      { return inputLevels; }

        /** Peak/RMS (linear gain) of one input channel from the per-channel
            accumulator (0-based, capped at 32). Raw hardware level, independent
            of the mixer — what a concert strip shows. */
        struct InputMeterReading
        {
            float peak = 0.0f;   ///< Linear gain (0 = silence).
            float rms = 0.0f;
        };

        InputMeterReading peekInputMeter (int channel) const noexcept;

        /** Pushes one captured input block into the SAME accumulator the raw device
            tap (`InputTap`) writes, applying each channel's model TRIM exactly like
            the tap (RT-safe: atomics only, no allocation). NOT a production path —
            the live feed is `InputTap` — but it lets the meter path's
            allocation-free guarantee and the peak/RMS maths be exercised without
            hardware, and it is how the meters are driven in a hosted-device test. */
        void acceptInputBuffer (choc::buffer::ChannelArrayView<float>);

        /** Peak level (dBFS, one value per channel) + clip/overload flag for a
            track or the master bus. Reads and clears the engine's RT-safe level
            meters; call from the UI timer only (never the audio thread). */
        struct MeterReading
        {
            float peakDb[2] { -100.0f, -100.0f };
            bool clipped = false;
        };

        MeterReading readTrackMeter (int trackIndex);
        MeterReading readMasterMeter();

        /** The most recent track-meter reading WITHOUT clearing the engine meter
            (Epic 8 phase 1b). The engine's level meter is read-and-clear, so only
            one consumer may call `readTrackMeter` (MainComponent pumps it at
            ~30 Hz, independent of the mixer's visibility); the mixer strips and
            the lane mini-meters read this cache. Returns silence before the first
            `readTrackMeter`. */
        MeterReading peekTrackMeter (int trackIndex) const;

        /** Master-bus counterpart of `peekTrackMeter` (no clear). */
        MeterReading peekMasterMeter() const;

#if RRS_STUDIO_TEST_HOOKS
        /** Test hooks: how many track meter clients are attached to the engine and
            whether the master meter client exists. The pump must never publish a
            stale level when one of them is missing (see readTrackMeter). */
        bool masterMeterAttachedForTest() const noexcept  { return masterMeter != nullptr; }
        int attachedTrackMeterCountForTest() const noexcept { return (int) trackMeters.size(); }

        /** Channels the master meter client is opened with (0 = no client). The
            engine rewrites this with the channel count of the master buffer it
            actually processed, so 1 means a MONO master bus (readMasterMeter
            mirrors channel 0 into OUT R in that case). */
        int masterMeterChannelsForTest() const noexcept
        {
            return masterMeter != nullptr ? masterMeter->client.getNumChannelsUsed() : 0;
        }
#endif

        //==============================================================================
        // Gain staging (R4): pre-FX / post-FX / post-fader + track makeup.
        struct GainStageMeters
        {
            bool preFxAvailable = false;
            bool postFxAvailable = false;
            bool postFaderAvailable = false;
            float preFxPeakDb = -100.0f, preFxRmsDb = -100.0f;
            float postFxPeakDb = -100.0f, postFxRmsDb = -100.0f;
            float postFaderPeakDb = -100.0f, postFaderRmsDb = -100.0f;
            float makeupDb = 0.0f;
        };

        GainStageMeters getGainStageMeters (int trackIndex) const;
        float getTrackMakeupDb (int trackIndex) const;
        void setTrackMakeupDb (int trackIndex, float db);

        /** Maps a 1-based MODEL track index to the 0-based ENGINE track index by
            IDENTITY (`binding.engineItemID` -> track itemID), not by position: a
            model insert ("New track from this input") appends in the engine while
            inserting in the model, and an input track turned MIDI drops out of
            `inputTrackIndices()`. Positional fallback only for a binding without an
            engineItemID (before the first apply). -1 when there is no track. */
        int engineIndexForModelTrack (int modelIndex) const;

        //==============================================================================
        // Count-in / metronome (FR-REC-10, target)
        void setMetronomeEnabled (bool);
        bool isMetronomeEnabled() const;
        /** When true the click is only audible while recording (typical overdub). */
        void setMetronomeRecordingOnly (bool);
        bool isMetronomeRecordingOnly() const;

        /** Sets the count-in used for the next recording pass.

            Tracktion keeps the count-in in the user-global `Settings.xml`
            (`SettingID::countInMode`), NOT on the `Edit`, so by itself it would
            leak across sessions and is never saved with the project. To make it
            a genuine per-session setting, Session stores the value on the Edit's
            state tree (`rrsCountInMode`), re-applies it to the engine whenever it
            changes and again in `record()` right before the transport rolls, and
            restores it in `createOrOpenEdit()`. The count-in is therefore
            honoured on record start regardless of the user-global value. */
        void setCountInMode (tracktion::Edit::CountIn);
        tracktion::Edit::CountIn getCountInMode() const;
        int getCountInBeats() const;
        void setMetronomeVolume (float gain);
        float getMetronomeVolume() const;

        //==============================================================================
        // Settings (FR-PRJ-2)
        void setAutosaveIntervalSeconds (int seconds);
        int getAutosaveIntervalSeconds() const noexcept         { return autosaveIntervalSeconds; }

        //==============================================================================
        // Crash recovery (FR-REC-8 / FR-PRJ-3)
        struct RecoveryInfo
        {
            juce::File editFile;
            juce::File tempEditFile;                     ///< `.tmp_<name>` from autosave.
            bool hasTempEdit = false;
            bool uncleanShutdown = false;                ///< Startup sentinel was present.
            juce::Array<juce::File> candidateRecordings; ///< Unreferenced WAV candidates.

            bool interrupted() const noexcept
            {
                return uncleanShutdown || hasTempEdit;
            }

            bool hasRecoverables() const noexcept
            {
                return hasTempEdit || ! candidateRecordings.isEmpty();
            }
        };

        /** Outcome of the last `importOrphanedRecordings()` call, so recovery is
            never a silent no-op: it records what was imported, what WAV headers
            had to be rebuilt, and what was deliberately skipped (and why). */
        struct RecordingRecoveryReport
        {
            int imported = 0;              ///< Orphan takes successfully placed.
            int repaired = 0;              ///< Zero-sample headers rebuilt in place.
            juce::StringArray importedFiles;
            juce::StringArray skippedFiles; ///< "name (reason)" for each skip.

            bool isEmpty() const noexcept
            {
                return imported == 0 && repaired == 0 && skippedFiles.isEmpty();
            }

            /** One-line human summary for a status bar / log. */
            juce::String summary() const;
        };

        /** Inspects disk for a session file before it is opened. */
        static RecoveryInfo detectRecovery (const juce::File& editFile);

        /** Restores an autosaved temp edit over the session file (keeps a backup). */
        bool applyTempEditRecovery (const RecoveryInfo&);

        /** Imports unreferenced recordings from the session's Recordings folder
            into the current edit as clips. Returns the number imported.
            A take whose header still declares 0 samples (a crash before the first
            Tracktion flush — FR-REC-8) is repaired in place first, so it is
            restored instead of silently dropped. The full outcome is available
            from `getLastRecordingRecovery()`. */
        int importOrphanedRecordings();

        /** The report from the most recent `importOrphanedRecordings()`. */
        RecordingRecoveryReport getLastRecordingRecovery() const { return lastRecordingRecovery; }

        /** Message-thread maintenance during a record pass: finalises the header
            of the take currently being written so it is a valid WAV at any point
            (shrinking the ~6 s Tracktion flush window to the timer period). No
            audio-thread work; a no-op when not recording or not a local session.
            Safe to call directly (tests exercise it). */
        void finaliseInProgressRecordingHeaders();

        //==============================================================================
        juce::String getLastError() const                       { return lastError; }
        void clearLastError()                                   { lastError.clear(); }

    private:
        //==============================================================================
        void timerCallback() override;
        /** Device-manager change: Tracktion re-creates input devices monitoring ON,
            so the "device monitor is never our path" rule is re-asserted as soon as
            the device list changes (message thread, asynchronous). */
        void changeListenerCallback (juce::ChangeBroadcaster*) override;
        bool createOrOpenEdit (const juce::File&, bool loadIfExists);

        /** Ensures at least one input track exists, then resolves and binds the
            input device(s) for every input track (Epic 1: the single stereo track).
            Returns false while the engine has not yet built its wave-device list
            (retried from timerCallback). */
        bool configureTracks();

        /** Reads/writes the per-track input mapping stored on the track's state. */
        InputMapping readTrackMapping (int trackIndex) const;
        void writeTrackMapping (tracktion::AudioTrack&, const InputMapping&);

        /** True when the track is a record/input track (marked at creation). */
        bool isInputTrack (const tracktion::AudioTrack&) const;

        /** Points the edit's relative-media resolution at `sessionFile`'s
            directory (Tracktion's default only resolves via the ProjectManager,
            which this app does not use). */
        void applyRelativePathResolver (const juce::File& sessionFile);

        //==========================================================================
        // Concert-session import internals (Epic 9)
        /** True when the track is an imported playback-only track (a concert
            channel or an imported backing track marked at creation). Such a track
            never owns a hardware input, so it is never armable / input-mapped. */
        static bool isPlaybackOnlyTrack (const tracktion::AudioTrack&);

        /** True when the edit carries at least one playback-only track. The Epic 1
            "track 0 is the record track" fallback (and the input bootstrap in
            `configureTracks`) must not fire for such a session. */
        bool hasPlaybackOnlyTracks() const;

        /** Applies one built-in parameter value directly (no transaction, no
            save) - used by the parameter undo action's perform/undo/redo. */
        bool applyBuiltinParameterDirect (int trackIndex, int pluginIndex, bool master,
                                          const juce::String& nameOrId, float value);
        friend struct BuiltinParameterUndoAction;

        /** P2-2a: resolves the plugin addressed by a plugin parameter target
            (track/master, builtin/external), validating identity and the v1 scope
            (clip/instrument/protected nodes refused with a "... not supported ..."
            error). `error` is empty on success. */
        tracktion::Plugin* resolvePluginForAutomation (const PluginParameterTarget& target,
                                                       juce::String& error) const;

        /** P2-2a: resolves the active parameter `paramID` on that plugin (first
            match; duplicates keep the first). */
        tracktion::AutomatableParameter* resolvePluginParameterTarget (
            const PluginParameterTarget& target, juce::String& error) const;

        /** Shared automatable parameter listing for a resolved target (used by the
            track and master wrappers). */
        std::vector<PluginParameterInfo> getPluginAutomatableParameters (
            const PluginParameterTarget& target) const;

        /** P2-2a: applies one external plugin parameter's native value directly
            (no transaction, no save) - used by the external parameter undo action's
            perform/undo/redo; keeps the curve guard. */
        bool applyExternalPluginParameterDirect (const PluginParameterTarget& target,
                                                 float nativeValue);
        friend struct ExternalPluginParameterUndoAction;

        /** Applies an external plugin state directly (no transaction, no save) -
            used by the external state undo action's perform/undo/redo. */
        bool applyExternalPluginStateDirect (int trackIndex, bool master,
                                             tracktion::EditItemID trackId,
                                             tracktion::EditItemID pluginId,
                                             const juce::MemoryBlock& state);
        friend struct ExternalPluginStateUndoAction;

        /** Applies a clip external plugin state directly (undo/redo path). */
        bool applyClipPluginStateDirect (tracktion::EditItemID clipId,
                                         tracktion::EditItemID pluginId,
                                         const juce::MemoryBlock& state);
        friend struct ClipPluginStateUndoAction;

        /** Applies a clip built-in parameter value directly (undo/redo path). */
        bool applyClipBuiltinParameterDirect (tracktion::EditItemID clipId,
                                              tracktion::EditItemID pluginId,
                                              const juce::String& paramId, float value);
        friend struct ClipBuiltinParameterUndoAction;

        /** Builds the concert Edit body: clears the default track, adds one
            playback track per channel with a whole-file clip, imports markers and
            regions, and applies the link-group pan defaults. */
        bool buildConcertEdit (const StudioProject&);

        /** Reconciles a saved concert/recording studio Edit with the manifest's
            channel list: converts legacy recording input rails (`rrsInputTrack` +
            `rrsInputFirstChannel`) into playback-only rails, stamps missing
            `rrsStudioChannel` identities, removes ONLY stale input-only tracks
            that belong to the replaced model (`itemID`/hardware/name row or a
            seed name `mic_N`/`Track N`/`Input N` — a user's own input track is
            kept), and inserts playback tracks for channels that have none (in
            channel order). Before any deletion/insertion: backs the edit up to
            `.bak-<UTC>` (unique) and reports the removed/inserted tracks via
            `addStudioWarning`. Returns the number of repairs (0 = consistent);
            `insertFailed` is set when a channel track could not be created; never
            saves. */
        int reconcileConcertTracks (const StudioProject&, bool persist, bool* insertFailed = nullptr);

        /** Which manifest channel (by `channels[].index`) owns a clip source, or 0
            when no channel matches. Exact canonical file name beats a stem match,
            which beats a role token, so `13_efir_mic.wav` is `efir_mic` and never
            the shorter `mic` role. */
        static int channelIndexOwningClipSource (const juce::String& stored,
                                                 const juce::File& resolved,
                                                 const std::vector<StudioProject::Channel>& channels);

        /** Engine track index whose name equals `role`, or -1. Name matching is a
            LEGACY fallback only: cm roles are not unique, so identity comes from
            the per-track `rrsStudioChannel` index. */
        int findTrackIndexByRole (const juce::String& role) const;

        /** Engine track index whose `rrsStudioChannel` equals `channelIndex`, or
            -1. This is the concert-session track identity (roles may repeat). */
        int findTrackIndexByChannel (int channelIndex) const;

        /** Plain `.tracktionedit` open (no concert-session detection).
            `markInterruption == false` is the read-only diagnostic path: it does
            not touch the app-data session lock. */
        bool openEditFile (const juce::File& file, bool markInterruption = true);

        /** True when `sessionFile` is a concert studio edit
            (`<root>/studio/session.tracktionedit` with a session manifest next to
            it); `rootOut` receives `<root>`. */
        static bool isConcertStudioEdit (const juce::File& sessionFile, juce::File& rootOut);

        /** Restores link groups from `notes.json` (falling back to the import
            defaults when the sidecar is absent or refers to stale tracks). */
        void restoreLinkGroups (const StudioProject&);

        /** Writes `<studio>/notes.json` (provenance, role→track map, markers,
            link groups). Best-effort: a failure sets the status error, it never
            aborts an otherwise valid open. `markers` is the marker set of the EDIT
            (the source of truth, D33) and `importMarkers` the import snapshot. */
        bool writeStudioNotes();

        /** The marker set of the edit as the audit copy stores it:
            `{ id, kind, label, startFrame, endFrame, startSeconds, endSeconds,
            source: "editor" }` at `getMarkerSampleRate()`. A point's `endFrame` is
            one frame after its start (the engine's one-sample length). */
        juce::Array<juce::var> markerAuditVar() const;


        /** True when the track is a MIDI/instrument track (Epic 5 marker). */
        bool isMidiTrack (const tracktion::AudioTrack&) const;

        /** The clip at `clipIndex` in `track->getClips()`, cast to MidiClip, or
            nullptr when it is not a MIDI clip. */
        tracktion::MidiClip* midiClipAt (int trackIndex, int clipIndex) const;

        /** The enabled/known MIDI input device with the given name, or nullptr. */
        tracktion::MidiInputDevice* findMidiInputByName (const juce::String& name) const;

        /** Engine-order indices of the record/input tracks (Epic 1 back-compat:
            a session with no markers treats track 0 as the input track). */
        juce::Array<int> inputTrackIndices() const;

        /** The spans (start + length + track) of the ASSIGNED input tracks, skipping
            `excludeTrack`. The single occupancy source for the RT-6 conflict check
            and the RT-8 Channel menu. Derived from the tracks' SAVED mappings (see
            `getInputChannelMenu`): a track the planner could not place still owns
            the channel it intends to use, so ownership follows intent. Off-device
            saveds spans are dropped by `buildSpanOccupancy` (they own nothing a
            menu could offer). */
        std::vector<rrs::SpanOwner> inputSpans (int excludeTrack) const;

        /** Resolves the wave input device that carries `channel`, or the best
            available fallback. */
        tracktion::WaveInputDevice* resolveInputDeviceFor (const InputMapping&) const;

        /** Human-readable reason a planned-but-unplaced input track has no input
            (RT-2b/RT-3 B2/M2). Empty for a placed track / the "no device open"
            transient. */
        juce::String describeInputProblem (const rrs::TrackLayoutResult&) const;

        /** Converts an input track into a MIDI track: stops the hardware input
            from targeting it, snapshots the input mapping into the restore
            marker, and clears the input-track marker + mapping, so the two track
            kinds can never overlap. No-op for a non-input track. */
        void detachTrackFromHardwareInput (int trackIndex);

        /** Resolves where an instrument insert should land: `trackIndex` itself,
            or a freshly-created MIDI track when it is an input track (so the
            input/monitoring path is preserved). It never converts the input
            track in place — if the new MIDI track cannot be created the insert
            fails (-1) rather than killing the mic. `createdNew` is set when a
            new MIDI track was created. Returns the destination index, or -1. */
        int resolveInstrumentInsertTarget (int trackIndex, bool& createdNew);

        /** Deletes the MIDI track `resolveInstrumentInsertTarget` just created
            (when `createdNew`), used when a later step of the insert fails so a
            failed insert never leaves an empty auto-created track behind. No-op
            when `createdNew` is false. */
        void discardNewInstrumentTrack (int trackIndex, bool createdNew);

        /** Creates a MIDI track at the end of the track list, marked as a MIDI
            track, without persisting (callers add the instrument first and save
            once). Returns its engine track index, or -1. */
        int createMidiTrackInternal (const juce::String& name);

        /** Restores a converted track to its input state (marker, channel
            mapping, trim and monitoring) from the restore marker, and reconciles the
            Inputs/Tracks model so its (pruned) row comes back within the same
            action. Returns false when the track is not a converted input track. */
        bool restoreInputStateFromMarker (int trackIndex);

        /** Length of a MIDI clip in beats at its timeline position (used to clamp
            piano-roll edits to the clip bounds). 0 when the clip is invalid. */
        double midiClipLengthInBeats (const tracktion::MidiClip&) const;

        /** Forces the Tracktion DEVICE monitor OFF on every wave input device. It is
            never our monitoring path (the routing MON bus is) and there is deliberately
            no "on" counterpart, so B2 cannot come back by accident. Idempotent
            (`setMonitorMode` early-returns when unchanged), but a real change restarts
            the transports — use `enforceDeviceMonitorOff()` on paths that may run
            during a take. */
        void forceDeviceMonitorOff();

        void writeInterruptionMarker();
        void clearInterruptionMarker();
        juce::Array<juce::File> findReferencedRecordings() const;

        // --- Concert recording session (Epic 9, R2-A1) ---
        /** Installs/removes the engine namer that maps a recording track to
            `audiofiles/NN_<role>.wav`. */
        void installConcertRecordingNamer();
        void removeConcertRecordingNamer();

        /** Forces every wave input device to 24-bit for the take, remembering the
            previous depth so the user's ordinary sessions are not changed. */
        void applyConcertRecordingFormat();
        void restoreConcertRecordingFormat();

        /** Timer work: journal `frames`, and finalizes the take once the transport
            stopped and the engine closed the files (sizes settled). */
        void pollConcertRecording();

        /** Finalizes (as degraded) and forgets the active concert session. Safe to
            call always; part of `createOrOpenEdit`/`close`/the destructor so a
            session folder is never left claiming "recording". */
        void endConcertRecording();

        /** Arms every concert track; false when at least one has no input device
            yet (the engine builds its wave-device list asynchronously, so this is
            retried from the timer and again in `record()`). */
        bool armConcertTracks();

        /** Wave/MIDI device-list + format signature; a change means the engine is
            still re-initialising (and a take started now would be discarded). */
        juce::String deviceSignature() const;

        /** Restarts the take into the next segment after the engine discarded the
            running recording (graph/device-list rebuild). Returns false when the
            take cannot continue (no audio device / arming failed). */
        bool restartConcertTake();

        /** One line on every device/format change during a concert take
            (`[record] context rebuild: …`) so the trigger is visible in the log. */
        void logConcertDeviceChange (const juce::String& previous, const juce::String& current) const;

        /** Resolves the engine track a recovered take belongs to from its file
            name (`<session>_<track>_Take_<n>.wav`, as produced by
            `StudioEngineBehaviour::getFileForNewAudioRecording`). Falls back to
            track 0 when no track name matches. Returns nullptr if none exists. */
        tracktion::AudioTrack* trackForRecoveredTake (const juce::String& fileNameWithoutExtension) const;

        // --- Clip-editing helpers (Epic 4) ---
        /** The clip at `clipIndex` in `track->getClips()`, or nullptr. */
        tracktion::Clip* clipAt (int trackIndex, int clipIndex) const;
        /** The same, cast to AudioClipBase (fades/loops), or nullptr. */
        tracktion::AudioClipBase* audioClipAt (int trackIndex, int clipIndex) const;
        /** Fills `info` (minus index fields) from a live clip. */
        bool fillClipInfo (tracktion::Clip&, ClipInfo&) const;
        /** Rebuilds the playback graph and persists the edit after a mutation. */
        void afterClipEdit();

        // Record-pass clip muting (owner request): a new take must not play the
        // previous take back on the same track, so the armed record tracks'
        // existing clips are muted for the duration of the pass and restored on
        // stop/pause/close. Other (backing/minus) tracks are untouched.
        void beginRecordPassMutes();
        void endRecordPassMutes();

        /** Runs `write` (a persist) with any transient record-pass clip mutes
            lifted, then reinstates them. This guarantees a pass mute is never
            serialised into the edit or the autosave `.tmp_` file: a crash
            mid-pass would otherwise recover an edit whose takes are silently
            muted, and there is no clip-unmute UI to fix it. Every persist that
            can run during a pass (save, saveAs, autosave saveTempVersion) goes
            through this. */
        template <typename WriteFn>
        void withRecordPassMutesLifted (WriteFn&& write)
        {
            const auto resumeMutes = recordPassActive;

            if (resumeMutes)
                endRecordPassMutes();

            write();

            // Reinstate ONLY while the pass is still rolling in the engine: an
            // engine-side stop (seek, `looping` toggle, `stopIfRecording`) can land
            // during the write and insert the new take clip into the Edit, and a
            // blind re-mute would capture that new clip into `recordPassClips` —
            // muting the fresh take for the rest of its life. When the engine
            // stopped, `pollModelRecording()` finishes the teardown instead.
            if (resumeMutes && isRecording())
                beginRecordPassMutes();
        }

        // Per-track and master level metering (FR-MIX-3).
        void attachMeters();
        void detachMeters();
        void refreshMetersIfNeeded();
        bool metersMatchCurrentTracks() const;

        /** Finds (or inserts) the master LevelMeterPlugin and keeps the pointer
            valid against the LIVE master list. Returns false when the plugin could
            not be created (a rejected insert), never a dangling pointer. */
        bool ensureMasterMeterPlugin();

        /** Creates the master meter client on the current master plugin if it is
            missing. Cheap when it already exists; called from attachMeters() and
            from the session tick, so a failed insert self-heals instead of leaving
            OUT L/R dead for the rest of the session. */
        bool ensureMasterMeterClient();

        struct MeterClient
        {
            tracktion::LevelMeasurer::Client client;
            tracktion::LevelMeasurer* measurer = nullptr;
        };

        std::vector<std::unique_ptr<MeterClient>> trackMeters;
        std::unique_ptr<MeterClient> masterMeter;
        tracktion::LevelMeterPlugin* masterMeterPlugin = nullptr;
        int metersTrackCount = -1;

        /** Earliest time a FAILED master-meter creation may be retried (ms; the
            session tick calls ensureMasterMeterClient() at 10 Hz — without this a
            permanent failure would churn the master chain ten times a second). */
        double masterMeterRetryAtMs = 0.0;

        /** One-shot flag so a broken master meter is reported once, not 10x/s. */
        bool masterMeterFailureReported = false;

        /** Cache of the last read-and-clear track-meter reading, so the lane
            mini-meters and the mixer strips can peek the same level (see
            peekTrackMeter). Cleared when the track set changes. */
        MeterCache<MeterReading> trackMeterCache;

        /** Cache of the last read-and-clear master-meter reading (peekMasterMeter). */
        MeterCache<MeterReading> masterMeterCache;

        AudioEngine& audio;
        std::unique_ptr<tracktion::Edit> edit;
        juce::File editFile;

        /** Imported concert-master session (Epic 9), null for ordinary sessions. */
        std::unique_ptr<StudioProject> studioProject;

        /** Explicit link groups of the imported concert session. */
        std::vector<LinkedTrackGroup> linkGroups;

        /** Non-fatal import problems (see getStudioWarnings). */
        juce::StringArray studioWarnings;
        /** Parallel to `studioWarnings`: each entry's monotonic sequence (the counter is
            never reset, so a cleared list yields newer seqs than anything shown before). */
        juce::Array<int> studioWarningSeqs;
        int studioWarningSeqCounter = 0;
        /** FR-AUT-7: orphan automation curves ignored by the last open (P2-1d). */
        int ignoredOrphanAutomationCurveCount = 0;
        /** Appends `message` (deduplicated) and stamps it with the next sequence. */
        void addStudioWarning (const juce::String& message);
        /** Drops the entries but NOT the sequence counter (see getNewestStudioWarningSeq). */
        void clearStudioWarnings();
        /** FR-AUT-7: scans the loaded Edit for AUTOMATIONCURVE nodes whose parameter
            no longer exists and reports each as a studio warning (never fatal; the
            curve is ignored and playback falls back to the static value). */
        void warnAboutOrphanAutomationCurves();
        /** True when `trackIndex` is a member of any `getLinkGroups()` pair. */
        bool isTrackInLinkGroup (int trackIndex) const;
        /** Generic track automation core. `allowLinkedPairMember` is false for the
            public API (FR-AUT-1 refusal) and true only for the legacy track-volume
            recipe wrappers (backward compatibility; recipe v4 closes the conflict). */
        bool setTrackAutomationInternal (int trackIndex, AutomationParameter parameter,
                                         const std::vector<AutomationPoint>& points,
                                         juce::String& error, bool persist,
                                         bool allowLinkedPairMember);
        bool clearTrackAutomationInternal (int trackIndex, AutomationParameter parameter,
                                           juce::String& error, bool persist,
                                           bool allowLinkedPairMember);
        bool offsetTrackAutomationInternal (int trackIndex, AutomationParameter parameter,
                                            float delta, juce::String& error, bool persist,
                                            bool allowLinkedPairMember);
        /** P2-1d: validates and writes one curve target inside a single undo
            transaction `transactionName` (empty vector clears the curve). */
        bool writeAutomationTargetCurve (const AutomationCurveTarget& target,
                                         const std::vector<AutomationPoint>& points,
                                         const juce::String& transactionName,
                                         juce::String& error, bool persist);
        /** P2-1d: reads a target's current points for a point edit and validates the
            target (track exists, not a linked-pair member, parameter present). */
        bool readAutomationTargetPoints (const AutomationCurveTarget& target,
                                         std::vector<AutomationPoint>& points,
                                         juce::String& error);
        /** P2-1a: makes every automatable parameter follow its (restored) curve at
            the playhead after undo/redo, so the following flush records no stray
            explicit-value undo step (see the definition). */
        void refreshAutomationAfterUndoRedo();

        /** Sticky reason of a deferred save that failed while a session was replaced. */
        juce::String pendingSaveError;

        /** Shared per-plugin enabled setter (undo transaction name, no-op equal,
            persist flag, `canBeDisabled()` refusal). */
        bool setPluginEnabledInternal (tracktion::Plugin* plugin, bool shouldBeEnabled,
                                       const juce::String& transactionName, bool persist,
                                       juce::String& error);

        /** The plugin's DATA enabled state: while a transient monitoring bypass holds
            the plugin disabled its original enabled (true) is reported, so captures/
            scenes/UI never see the temporary bypass as real mix data. */
        bool isPluginEnabledForData (const tracktion::Plugin& plugin) const;

        bool monitoringBypassActive = false;
        MonitoringBypassScope monitoringBypassScope = MonitoringBypassScope::none;
        int monitoringBypassTrackIndex = -1;
        std::vector<tracktion::EditItemID> monitoringBypassIds;

        // Transient "listen to bus" state (A3): original output device strings
        // per track index, restored on clear/save/close.
        struct CueListenSavedOutput
        {
            tracktion::EditItemID trackId;
            juce::String deviceName;
        };

        int listeningCueMixIndex = -1;
        std::vector<CueListenSavedOutput> cueListenSavedOutputs;
        void clearCueMixListeningInternal (bool notify, bool restartPlayback);
        void resetCueListenStateForEditReplacement();
        bool writeTrackOutputNameTransient (tracktion::AudioTrack&, const juce::String& name);

        template <typename WriteFn>
        void withCueMixListenLifted (WriteFn&& write)
        {
            const int savedIndex = listeningCueMixIndex;

            if (savedIndex >= 0)
                clearCueMixListeningInternal (/*notify*/ false, /*restartPlayback*/ false);

            write();

            if (savedIndex >= 0 && edit != nullptr)
                setCueMixListening (savedIndex, true);
        }

        bool writeAutosaveTempVersion();

        // A3 send drag gesture: one undo transaction for all persist=false steps.
        bool cueSendGestureActive = false;
        bool cueSendGestureDirty = false;

        void clearMonitoringBypassInternal (bool notify, bool restartPlayback = true);
        void restoreMonitoringBypassState (const std::vector<tracktion::EditItemID>& ids,
                                           MonitoringBypassScope scope, int trackIndex,
                                           bool restartPlayback = true);

        /** Starts ONE UndoManager transaction unless a composite Session operation
            (e.g. `applyChainToTrack`) already opened an overriding transaction. */
        void beginUndoTransaction (const juce::String& transactionName);
        int undoTransactionOverrideDepth = 0;

        /** Runs a project/temp write with any transient monitoring bypass lifted, then
            reinstates the bypass (the same pattern as `withRecordPassMutesLifted`):
            the recovered `.tmp_` Edit must never contain bypass-disabled plugins.
            NOTE: PluginNode reads `Plugin::isEnabled()` every audio block, so the
            brief `enabled=true` window is only safe when no transport playback is
            running; the autosave caller skips this while a monitoring bypass is active
            during playback. No playback-graph restart is done here. */
        template <typename WriteFn>
        void withMonitoringBypassLifted (WriteFn&& write)
        {
            const bool wasActive = monitoringBypassActive;
            const auto savedIds = monitoringBypassIds;
            const auto savedScope = monitoringBypassScope;
            const int savedTrack = monitoringBypassTrackIndex;

            // Do NOT restart the playback graph (twice). NOTE: PluginNode reads
            // `Plugin::isEnabled()` on every block, so the caller must ensure no
            // transport playback is running while the state tree is briefly lifted
            // (the autosave path skips this tick during playback + active bypass).
            if (wasActive)
                clearMonitoringBypassInternal (/*notify*/ false,
                                               /*restartPlayback*/ false);

            write();

            if (wasActive)
            {
                restoreMonitoringBypassState (savedIds, savedScope, savedTrack,
                                              /*restartPlayback*/ false);
                notifyChanged();
            }
        }

        /** Commits a structural change: restart playback + save + change message when
            writes are not suppressed; under `ScopedWriteSuppression` it only records
            the pending notification and the outmost scope end emits it once. */
        void notifyChanged();
        void commitStructural();

        int writeSuppressionDepth = 0;
        bool suppressedChangePending = false;
        bool suppressedRestartPending = false;

        /** The engine marker with this ID on the open edit, or nullptr. BORROWED: it is
            owned by the Edit's marker track and dies at `removeFromParent()`, at an
            undo/redo that deletes it, or when the Edit is replaced — never keep it
            across any of those. */
        tracktion::MarkerClip* findMarkerClip (int markerId) const;

        /** The open ruler drag. Holds the ID (never the clip) plus the geometry the
            drag started from, so an undo/close under it only has to forget the drag.
            `changed` is what tells a plain click (no transaction was even created)
            apart from a real move, so `endMarkerDrag` neither saves nor undoes for a
            click that moved nothing. */
        struct MarkerDrag
        {
            bool active = false;
            int markerId = 0;
            bool fromEnd = false;
            bool isRegion = false;
            bool changed = false;
            double originalStart = 0.0;
            double originalEnd = 0.0;
        };

        MarkerDrag markerDrag;

        /** P2-1b: the ONE open automation offset gesture (Read + curve trim): the
            target it belongs to, the parameter and whether any point actually moved
            (an empty gesture writes nothing). `beginTrackVolumeAutomationGesture` is
            the legacy view of `scope=track, parameter=Volume`. Dropped on
            close/open/undo/redo. */
        struct AutomationOffsetGesture
        {
            bool active = false;
            bool isPair = false;
            AutomationScope scope = AutomationScope::track;
            int trackIndex = -1;
            int pairGroupIndex = -1;
            AutomationParameter parameter = AutomationParameter::Volume;
            bool changed = false;
            /** Pair gesture base (M1): canonical pair curve at begin and the total
                requested delta (sum of incremental moves). Every move computes the
                point values from this base so clamping at the edges never drifts. */
            std::vector<AutomationPoint> pairBasePoints;
            float pairRequestedDelta = 0.0f;
        };

        AutomationOffsetGesture offsetGesture;

        bool isOffsetGestureActiveFor (AutomationScope scope, int trackIndex,
                                       AutomationParameter parameter) const noexcept;
        bool isPairOffsetGestureActiveFor (int groupIndex,
                                           AutomationParameter parameter) const noexcept;

        /** P2-1b/P2-2b: the open automation write pass (FR-AUT-4/5). One pass = one
            undo transaction ("Automation pass"); `autoPunchIn` = opened at play start
            for Write-mode targets that already have curves (engine `punchInWriteParams`
            for tracks and their effect plugins; master parameters have no owner track
            in the engine, so the Session opens their gesture right after play starts).
            A plugin pass sets `plugin = true` and identifies its target in
            `pluginTarget`; `scope`/`parameter` stay volume/pan-only there. */
        struct AutomationWritePass
        {
            bool active = false;
            bool autoPunchIn = false;
            bool plugin = false;          ///< P2-2b: a plugin-parameter pass (track effect)
            PluginParameterTarget pluginTarget; ///< valid when `plugin`
            AutomationScope scope = AutomationScope::track;
            int trackIndex = -1;
            AutomationParameter parameter = AutomationParameter::Volume;
            bool gestureOpen = false;      ///< a parameterChangeGestureBegin is balanced by an End
            bool persist = true;
            bool dirty = false;            ///< a value update landed
            bool sawRecording = false;     ///< the engine reported a recording parameter
            bool masterWriteLatch = false; ///< master was in Write at pass start (-> Latch on punch-out)
            bool masterPunchedIn = false;  ///< the master actually recorded in this pass
            bool pendingMasterAutoGestures = false;
            bool masterAutoPunchInPending[2] { false, false }; ///< [Volume, Pan] curves to punch in
            bool masterAutoGestureOpen[2] { false, false };    ///< gestureBegin called, End owed
            double startSeconds = -1.0;    ///< transport time when the pass opened (lane pass area)
        };

        bool beginAutomationOffsetGestureInternal (AutomationScope scope, int trackIndex,
                                                   AutomationParameter parameter,
                                                   juce::String& error,
                                                   bool allowLinkedPairMember);
        AutomationWritePass automationPass;
        bool automationWriteSuspendedForRecording = false;

        tracktion::AutomatableParameter* resolveAutomationParameter (
            AutomationScope scope, int trackIndex, AutomationParameter parameter) const;
        AutomationMode automationModeFor (AutomationScope scope, int trackIndex) const;
        void forceAutomationReadWriteFlags();
        void beginAutomationPassForPlayStart();
        void armPendingMasterAutoWriteGestures();
        void endAutomationPassEngineGestures();
        void recordAutomationPassActivity();
        bool finishAutomationPass (bool saveIfDirty);
        void finishAutomationPassAfterTransportStop (bool saveIfDirty);
        void abortAutomationPassForEditReplacement();
        void abortAutomationPassForUndoRedo();
        void suspendAutomationWriteForRecording();
        void restoreAutomationWriteAfterRecording();

        /** Forgets an unfinished drag WITHOUT touching the Edit: the caller owns the
            undo decision (`endMarkerDrag` cancels) and the session-replacement paths
            (`close`/`open`/`undo`/`redo`) just drop it. */
        void cancelMarkerDrag() noexcept;

        /** Shared tail of every marker authoring call: bump the marker revision (the
            timeline rebuilds its marker cache off it — `MainComponent::refreshMarkerCache`),
            persist, notify. NOT `afterClipEdit()`: a marker is not part of the audio
            graph, so rebuilding the playback context (`restartPlayback()`) would stop
            and click the output for nothing. */
        void afterMarkerEdit();

        /** Identity of the open session — create/open only (the UI's "already
            displayed" bookkeeping and every per-session cache reset key off this). */
        int sessionSerial = 0;

        /** Bumps on every marker authoring call and on undo/redo (see
            `getMarkerRevision()`). Separate from `sessionSerial` on purpose: marker
            edits must not look like a new session. */
        int markerRevision = 0;

        /** Identity of the marker set the audit copy was last written for
            (`id:kind:startFrame:endFrame:name`, one line per marker). `undo`/`redo`
            bump `markerRevision` for ANY edit, so the revision cannot say whether the
            marker SET changed — this signature can, and it keeps a clip undo from
            rewriting `<studio>/notes.json`. */
        juce::String lastMarkerAuditSignature;
        juce::String markerAuditSignature() const;

        /** Mix scenes storage helpers (see the public per-region mix scenes block). */
        bool applyPluginSettingsFromRecipe (const mixrecipe::Recipe& sourceRecipe,
                                            const plugintransfer::PluginSelector& selector,
                                            int targetTrackIndex, juce::String& error,
                                            juce::StringArray* warnings, bool persist);
        bool applyChainFromRecipe (const mixrecipe::Recipe& sourceRecipe,
                                   const plugintransfer::ScopeAddress& sourceScope,
                                   int targetTrackIndex, juce::String& error,
                                   juce::StringArray* warnings, bool persist);
        bool applyPluginSettingsToTrackCore (const plugintransfer::PluginSettings& settings,
                                             const plugintransfer::PluginSelector& selector,
                                             int targetTrackIndex, juce::String& error,
                                             juce::StringArray* warnings, bool persist);
        bool applyPluginSettingsToClip (const mixrecipe::Recipe& sourceRecipe,
                                        const plugintransfer::PluginSelector& selector,
                                        int targetTrackIndex, const juce::String& targetClipId,
                                        juce::String& error, juce::StringArray* warnings,
                                        bool persist);
        bool applyPluginSettingsToMaster (const mixrecipe::Recipe& sourceRecipe,
                                          const plugintransfer::PluginSelector& selector,
                                          juce::String& error, juce::StringArray* warnings,
                                          bool persist);
        bool applyChainToClip (const mixrecipe::Recipe& sourceRecipe,
                               const plugintransfer::ScopeAddress& sourceScope,
                               int targetTrackIndex, const juce::String& targetClipId,
                               juce::String& error, juce::StringArray* warnings, bool persist);
        bool applyChainToMaster (const mixrecipe::Recipe& sourceRecipe,
                                 const plugintransfer::ScopeAddress& sourceScope,
                                 juce::String& error, juce::StringArray* warnings, bool persist);
        bool resolveBusReturnTrack (const juce::String& busName, int& returnTrackIndex,
                                    juce::String& error) const;
        std::map<int, juce::String> readMixScenesMap() const;
        void storeMixScenesMap (const std::map<int, juce::String>&, const juce::String& transactionName,
                                bool beginTransaction = true);
        juce::File mixScenesDirectory() const;
        bool writeMixSceneAuditFile (int markerId, const juce::String& recipeJson,
                                     juce::String& error) const;
        bool removeMixSceneAuditFile (int markerId, juce::String& error) const;
        void syncMixSceneAuditFiles() const;
        bool isRegionMarker (int markerId) const;

        /** `save()` without Tracktion's own failure alert: the routing paths report
            through `pendingSaveError`/`studioWarnings` and must not raise a second (modal,
            and in headless runs parentless) dialog. */
        bool saveInternal (bool warnOfFailure);

        /** Quiet save for authoring calls that persist themselves: lifts the
            transient monitoring bypass / bus-listen before serialising (same
            contract as `save()`), writes without Tracktion's modal alert and
            reports false when the write did not land (the Edit is still dirty
            after `saveInternal`). */
        bool saveInternalQuietLiftingTransients();

        /** Silent save that VERIFIES the write landed: `save()` only reports that the file
            exists, and Tracktion renames a temp file (a failed rename is invisible to it).
            Success = the timestamp moved, or the Edit was clean and the folder accepts a
            real write probe. On failure `lastError` says which. */
        bool saveVerified();

        /** User plugin presets (FR-MIX-6); root overridable for tests. */
        PluginPresets presets;

        InputLevels inputLevels;
        int autosaveIntervalSeconds = 30;
        double lastAutosaveMs = 0.0;

        /** Throttle for the in-progress recording header finaliser (runs at
            ~1 Hz, not on every 10 Hz timer tick). */
        double lastHeaderFinaliseMs = 0.0;

        /** Per-session count-in (FR-REC-10). Source of truth for the UI and for
            `record()`; mirrored onto the engine at apply time (see
            `setCountInMode`). */
        tracktion::Edit::CountIn countInMode = tracktion::Edit::CountIn::none;

        /** Region-selection bounds (FR-EXP-2), in seconds. Empty when
            `selectionEndSeconds <= selectionStartSeconds`. Transient UI state. */
        double selectionStartSeconds = 0.0;
        double selectionEndSeconds = 0.0;

        /** Master fader value (dB) and app-level mute. Tracktion has no dedicated
            master mute node: `MonitorLimiterPlugin` in the master chain zeroes the
            master bus before the master volume plugin renders (monitoring AND offline
            render), so neither the fader nor an active master volume automation curve
            can override the mute; the master volume plugin keeps the real fader gain
            (FR-MIX-1). `setMasterMute(true)` fails closed when that node cannot be
            created, and a reopen whose mute node is missing resets the mute with a
            warning (`loadMonitorLimiterState`).

            Both are persisted *independently* on the Edit's state tree as
            `idMasterGain` / `idMasterMuted` — the source of truth restored on open
            (older sessions that baked -100 dB into the plugin while muted still
            restore the real fader value). */
        float masterGainDb = 0.0f;
        bool masterMuted = false;
        void applyMasterGain();
        /** Mirrors `masterMuted` into the master-chain mute node (RRS limiter). */
        void syncMasterMuteToPlugin();
        void storeMasterState();
        /** R2b-1 Inputs/Tracks model (see `getInputTrackModel`). */
        InputTrackModel inputTrackModel;
        /** R4b: routing sends (Edit is source of truth; notes.json is audit copy). */
        routing::RoutingModel routingModel;
        std::vector<routing::Preset> routingPresets;
        /** The preset that produced the current routing + when it was last applied
            (audit copy only, FR-RTM-14). Empty for a hand-edited/default routing. */
        juce::String lastRoutingPresetName;
        juce::String lastRoutingChangedAt;
        /** A cell edit invalidates the preset provenance and refreshes the audit
            timestamp (`preset` becomes `manual`). */
        void markRoutingEdited();
        /** A routing `save()` was deferred because a pass was rolling. */
        bool routingSavePending = false;
        /** Track renames whose ENGINE label waits for the transport to stop. */
        struct PendingTrackRename
        {
            int modelIndex = 0;
            juce::String name;
        };
        std::vector<PendingTrackRename> pendingTrackRenames;
        void applyPendingTrackRenames();
        void loadRoutingFromEdit();
        void storeRoutingInEdit();
        void refreshMonitorMix();
        /** Drops routing sends for inputs/tracks that no longer exist. */
        void pruneRoutingToModel();
        /** The `routing` audit block (`sends` + `preset` + `changedAt`), never read. */
        juce::var routingAuditVar() const;
        /** Rewrites `<…>/studio/notes.json` with the current routing: the FULL notes
            writer for a concert/recording session, the take sidecar otherwise. */
        void writeRoutingAuditCopy();
        /** True while `applyInputTrackModelToEngine()` drives the engine: guards the
            engine->model reconciliation inside `setTrackInputMapping` (which would
            mutate the model while that function iterates it). */
        bool applyingInputModelToEngine = false;
        void loadInputTrackModelFromEdit();
        /** True when the edit carried a stored `rrsInputTrackModel` (even if it
            failed to parse). A VALID stored model — empty included — is authoritative
            and must never be overwritten by the studio-default seed; `stored` below
            tells "remembered empty" apart from "nothing was ever written". */
        bool hadStoredInputTrackModel = false;
        /** The stored model was present but unreadable: the seed MUST run even though
            `hadStoredInputTrackModel` is true (the review's "default blocked" bug). */
        bool storedInputModelUnreadable = false;
        void storeInputTrackModelInEdit();

        // --- R2b-2 model-driven recording ---
        MonitoringMode monitoringMode = MonitoringMode::studio;
        bool monitorGateEnabled = true;
        /** True between `beginMonitorGate()` and `endMonitorGate()`: the routing MON
            bus is forced silent for the pass (the performer hears himself through
            the desk) and restored from `monitoringEnabled` afterwards — the gate
            never turns monitoring ON itself. */
        bool monitorGateActive = false;
        /** A Monitor change requested WHILE a take rolls: forcing the (never used)
            Tracktion device monitor off calls `setMonitorMode`, whose
            `restartAllTransports`/`stopIfRecording` would stop the recording. The
            MON-bus half applies immediately; this safety net is deferred. */
        bool monitorApplyPending = false;

        /** True between `record()` and the pass being captured (auto-stop too). */
        bool modelTakeActive = false;
#if RRS_STUDIO_TEST_HOOKS
        /** Test hook: see `monitorModeDuringApplyForTest()`. */
        int monitorModeDuringApply = -1;
#endif
        /** File names the take namer handed out during this pass (used to tell the
            NEW clips from the previous takes when the pass is captured). */
        juce::StringArray pendingTakeFiles;

        // --- Epic 8 phase 5c: punch prep state (B2 auto-restore) ---
        /** Clips the LAST `preparePunchTracks()` muted (only clips that were
            audible before the prep — user mutes are never tracked). When the
            pass ends WITHOUT a take fully covering the prep window (early stop
            before audio, engine refusal after prep, manual/engine stop inside
            the window) these mutes are restored — for a PARTIAL take only the
            uncovered piece(s) are un-muted (the covered piece stays muted so
            the take never duplicates the old audio). Ref-counted so the entries
            stay valid across an undo. */
        std::vector<tracktion::Clip::Ptr> punchPrepMutedClips;
        /** Captured take spans of the current punch pass, per engine track (R1/N3:
            coverage is evaluated per TRACK — a full take on one armed track must
            not keep another track's prep window muted; a partial take restores
            the uncovered tail/prefix on its own track). */
        struct PunchTakeSpan
        {
            double start = 0.0;
            double end = 0.0;
            juce::String trackItemID;
        };

        std::vector<PunchTakeSpan> punchPrepTakeSpans;
        /** Effective muted window of the last prep (for the take-coverage check). */
        looprange::LoopRange punchPrepWindow {};
        bool punchPrepActive = false;

        void storeMonitoringStateInEdit();
        void loadMonitoringStateFromEdit();
        /** M6: older sessions have Tracktion's mute with no `rrsExplicitMute`.
            Copy it into the explicit flag so solo-bypass/render cannot erase it. */
        void migrateLegacyMutes();
        /** Forced-off safety net for the Tracktion DEVICE monitor: it is never our
            monitoring path (the routing MON bus is), but Tracktion re-creates input
            devices monitoring ON, so every device (re)build re-asserts OFF. Skipped
            during a take (a real mode change restarts the transports). */
        void enforceDeviceMonitorOff();
        void beginMonitorGate();
        void endMonitorGate();
        /** Epic 8 phase 5a: shared guard for loop-range/loop-playback mutations —
            refuses when there is no edit, a take is rolling/record pass is open, the
            session is a concert RECORDING session, or an A/B measurement is running.
            Sets `error` + `lastError` and returns true when the mutation is refused.
            `action` is the A/B refusal action ("change the loop range" / "change loop
            playback"). */
        bool rejectLoopStateMutation (const juce::String& action, juce::String& error);
        /** Epic 8 phase 5c: shared guard for punch-flag mutations — refuses when
            there is no edit, a take is rolling / a record pass is open, the
            session is a concert RECORDING session, or an A/B measurement runs.
            Sets `error` + `lastError` and returns true when refused. */
        bool rejectPunchStateMutation (const juce::String& action, juce::String& error);
        /** Epic 8 phase 5c: pre-roll clip preparation for a punch roll — splits
            the armed model tracks' clips (ALL clips containing a split time, B3)
            at the effective window edges and mutes the window piece in one undo
            transaction "Punch in/out" (one save, strictly before the roll).
            Only unmuted clips are touched; a no-op plan opens no transaction and
            saves nothing. `window` is the effective window
            (`punch::effectivePunchWindow`, B1). */
        void preparePunchTracks (looprange::LoopRange window);
        /** Epic 8 phase 5c (B2/R1/N3): ends the punch prep after the pass.
            Restores ONLY the mutes the prep placed, PER TRACK — whole clips when
            no take on that track overlaps, or the uncovered piece(s) when a
            partial take overlaps (the clip is split at the take edges; the
            covered piece stays muted). A take fully covering the window leaves
            the clip muted (changed=false, no transaction/save). Runs in an
            explicit "Punch in/out" undo transaction and saves once when anything
            changed. */
        void finishPunchPrep();
        /** Timer hook (10 Hz, message thread): stops the transport when a punch
            roll reaches the window end (R5). Idempotent. */
        void pollPunchRecording();
        /** Epic 8 phase 5c: clamps a live-take geometry to the punch window
            (`[max(punchIn, loopStart), min(head, loopEnd)]`) — shared by
            `getActiveTake()` and `getLiveRecordingClip()`. */
        void clampLiveTakeToPunchWindow (double& startSeconds, double& endSeconds) const;
        /** Installs the STUDIO take namer (`<session>_<track>_take<N>.wav`). The
            concert namer overrides it while a concert session is active and it is
            restored when the concert session ends. */
        void installStudioTakeNamer();
        /** Called from `record()` for a model-driven session (not concert). */
        bool startModelTake();
        /** Re-applies a model change that was deferred while a take was recording. */
        void applyPendingModelChanges();
        bool pendingModelApply = false;
        /** True while `openConcertSession` drives the Edit load/build: an ordinary
            session seeds `studioDefault(2)` on open and reconciles a model against
            the engine, but a concert/recording session must take its model from the
            manifest (record.json channels) and its rails from the channel list — the
            studio-default seed / model-to-engine recovery must not run there. */
        bool openingConcertSession = false;
        /** Timer hook: captures the finished pass into the model + `notes.json`. */
        void pollModelRecording();
        void captureModelTakes();
        juce::String takeSessionToken() const;
        /** Writes the audit sidecar `<session>/studio/notes.json` for an ordinary
            session (concert projects have their own full notes writer). */
        bool writeStudioTakeNotes();

        /** Serial of the current/last record pass. Incremented on every roll so
            the timeline's take-freeze can tell a NEW take from the previous one
            even when it starts at the same time (`ui/TimelineWindowTracker.h`). */
        juce::int64 recordSerial = 0;
        int saveInvocationCount = 0;

        /** Raw audio-device tap for the INPUT METERS and the MON bus.
            It reads the hardware input buffers straight from the device callback,
            so capture metering is completely independent of Tracktion's input
            instances, its playback-context rebuilds, `WaveInputDevice::enabled`
            and the monitor mode (owner bug: pressing Monitor killed the meters
            until the app was restarted). RT-safe: atomics only, no allocation,
            no locks, no I/O.
            The MON write is DETERMINISTIC (owner decision 2026-12-10: the routing
            MON bus is the ONLY monitoring path): every block overwrites every
            output channel — mix on 0..1 when on, zeros otherwise — because JUCE
            hands a non-first callback an uncleared shared temp buffer and sums it
            into the real output. */
        struct InputTap final : public juce::AudioIODeviceCallback
        {
            InputTap (InputLevels& l, std::atomic<float>* trim) : levels (l), trimGain (trim) {}

            /** Number of input buffers the device handed to the callback on the
                last block (0 before the device started). Diagnostic: proves the
                data reaches the tap at all — a channel beyond the OPENED count is
                simply not in this list. */
            std::atomic<int> deviceInputBuffers { 0 };
            /** R4b monitor: per-input send gain (linear; 0 = off) + the master on/off.
                Written on the message thread, read in the callback. */
            std::atomic<float> monitorSendGain[InputLevels::maxChannels] {};
            std::atomic<bool> monitorOn { false };

            void audioDeviceIOCallbackWithContext (const float* const* inputChannelData,
                                                   int numInputChannels,
                                                   float* const* outputChannelData,
                                                   int numOutputChannels, int numSamples,
                                                   const juce::AudioIODeviceCallbackContext&) override;

            void audioDeviceAboutToStart (juce::AudioIODevice*) override {}
            void audioDeviceStopped() override {}

            InputLevels& levels;
            /** Linear gain per hardware channel (the model's trim), applied to the
                tapped level so the meters show what is actually recorded. */
            std::atomic<float>* trimGain = nullptr;
        };

        std::unique_ptr<InputTap> inputTap;

        /** Monitor limiter as a REAL Edit master plugin (limits the actual output;
            the old device-callback limiter could not). Last in the master chain,
            bypassed while `Edit::isRendering()`. */
        tracktion::Plugin::Ptr masterLimiterPlugin;
        void ensureMasterLimiterPlugin();

        /** Live loudness meter plugin (engine `te::LoudnessMeter` pass-through,
            kept in the master chain; protected like the limiter/meter). */
        tracktion::Plugin::Ptr masterLoudnessPlugin;
        void ensureMasterLoudnessPlugin();
        /** Reference A/B monitor plugin (protected system insert after the
            loudness meter; never mix data, bypassed in renders). */
        tracktion::Plugin::Ptr masterAbPlugin;
        void ensureMasterAbPlugin();
        bool abInstallWarningIssued = false;
        std::optional<ab_reference::AbReferenceInfo> abReference;
        ab_reference::AbMonitorMode abMonitorMode = ab_reference::AbMonitorMode::mix;
        std::optional<ab_reference::AbComparison> abLastComparison;
        std::uint64_t abReferenceSerial = 0;
        std::shared_ptr<AbMeasurementState> abMeasurement;
        void shutdownAbMeasurement();
        void resetAbSessionStateForEditReplacement();
        bool rejectAbMeasurementMutation (const juce::String& action,
                                          juce::String* errorOut = nullptr);
        void restoreAbMeasurementRenderState (AbMeasurementState&);
        /** Inserts the pre-FX tap, the post-FX makeup and the post-fader tap into
            every audio track (idempotent; keeps them at their stage positions). */
        void ensureTrackGainStagePlugins();
        bool ensuringGainStage = false;
        tracktion::Plugin* findGainStagePlugin (int trackIndex, int stage) const;
        std::atomic<float> inputTrimGain[InputLevels::maxChannels] {};
        void refreshInputTrimGains();
        /** Model binding that owns the ENGINE track at `trackIndex` (by itemID,
            then by ordinal among input tracks). Nullptr when the track is not in
            the model (e.g. an imported backing track). */
        TrackBinding* modelBindingForEngineTrack (int trackIndex);

        /** Re-applies the MODEL's arm state to the engine after a re-target /
            device rebuild (Tracktion creates destinations unarmed, which is what
            silently disarmed the other tracks when one input changed). */
        void syncModelArmsToEngine();

        /** SAFETY/USABILITY: keeps the physical INPUT channels open while the
            session has enabled model inputs (meters must work without Monitor). */
        void ensureInputChannelsOpen();

        /** R2b-3: brings an armed engine input track the model does not know (e.g.
            a legacy session loaded from disk, or a track added through the engine
            API) into the model, so `record()` takes the MODEL path instead of
            falling back to legacy (owner: `modelArmed=1` but `path=legacy`). Binds
            by identity first, then by an unbound model track on the same hardware
            channel, then appends. Returns the still-unmatched engine tracks. */
        juce::Array<int> syncModelWithEngineInputTracks();

        /** Deletes the model rows that no longer describe a LIVE engine input track
            (after a delete / a MIDI conversion). A row naming a vanished `engineItemID`
            is an orphan; so is an UNBOUND row once the caller's sync has adopted every
            row it could onto a live track — EXCEPT while a take is recording or a model
            apply is pending, where a model-only row is the operator's pending track.
            Works from a SNAPSHOT taken after the sync (the sync may adopt rows and
            renumber them), removes from the highest index down (one
            `shiftAfterTrackRemoval` per row, so every surviving row keeps its sends)
            and returns how many rows were dropped. Studio sessions only: a concert
            model's rails carry no engine ids, so pruning them would empty the plan. */
        int prunePhantomModelTracks();

        /** Applies `db` to EVERY WaveInputDevice that carries the channel(s). A
            stereo-pair device and a split mono device can both carry a channel and
            only one of them is the recorder, so resolving a single device (the old
            behaviour) could miss the take. Logs `[dbg] trim: applied …` under
            RRS_DEBUG_GUI. RT-safe: `WaveInputDevice::setInputGainDb` is a gain the
            audio thread multiplies per block; no context rebuild. */
        void applyInputTrimToChannel (int firstChannel, int numChannels, float db);

        /** Applies the record trim from BOTH sources before a take: each input
            track's own gain (legacy path) and the model's per-input trim (wins for
            the channels it lists). Called from `record()` so legacy takes are
            trimmed too. */
        void applyRecordTrimToDevices();

        /** Re-asserts the model's trim on the LIVE WaveInputDevices. Tracktion's
            track devices share one property key, so any device reload can reset
            the gain; this is called immediately before the take rolls. */
        void applyInputTrimToDevices();

        /** SECOND, independent input-meter source: the per-DEVICE `LevelMeasurer`
            of every `WaveInputDevice`. Tracktion recreates those devices on a
            device-list rebuild, so the clients are re-attached whenever the device
            pointer set OR the channel map changes (see `syncDeviceMeters`). Combined
            with the raw tap via `max` in `peekInputMeter`, a dead source can never
            blank the meter.

            ONE client per device, metering EVERY channel the device carries: a
            `WaveInputDevice` is not necessarily mono. Tracktion's default device
            layout is stereo pairs (`In 3 + 4`, `In 5 + 6`, …), and the per-channel
            split is only requested when the session needs more devices than the
            card exposes — so a multi-channel device is a NORMAL state, not an edge
            case. The old client only read channel 0 (`setNumChannelsUsed (1)`), so
            every second physical input of such a pair stayed at −100 dB.
            `channels[i]` is the hardware (`indexInDevice`) slot channel `i` of the
            measurer's buffer feeds — the measurer indexes by the DEVICE's channel
            set, the UI (`peekInputMeter`) by the hardware channel. */
        struct DeviceMeterClient
        {
            tracktion::LevelMeasurer::Client client;
            /** WEAK: Tracktion destroys its WaveInputDevices on every device-list
                rebuild, so a raw pointer would be used after free on detach. */
            juce::WeakReference<tracktion::LevelMeasurer> measurer;
            /** measurer channel -> hardware channel (`indexInDevice`). */
            std::vector<int> channels;
        };

        std::vector<std::unique_ptr<DeviceMeterClient>> deviceMeters;
        /** Device pointers AND their channel MAP (`indexInDevice` per measurer
            channel): a rebuild can keep the pointer and change the layout (18 mono ->
            9 stereo), and a REMAP with the SAME channel count must re-attach too —
            the old `(ptr, numChannels)` signature missed it (review M7), leaving
            `DeviceMeterClient::channels` pointing at the old hardware slots. */
        std::vector<std::pair<tracktion::WaveInputDevice*, std::vector<int>>> deviceMeterSignature;
        InputLevels deviceInputLevels;

        void syncDeviceMeters();
        void refreshDeviceMeters();
        void detachDeviceMeters();
        void applyPendingMonitorChange();
        bool inputsConfigured = false;

        /** Layout applied by the last successful `configureTracks()` (RT-3/RT-4):
            the wave-device index each input track owns (several tracks may share
            one span's device), the device allocated per input span, a
            representative track per span (to rebuild a shared device's config),
            and the per-track problem reason. Read by `getTrackInputProblem()`
            (fast, message thread) and by the timer's drift-correction, which must
            never re-resolve a device by channel-contains (that could pick another
            track's device — RT-3 B1). */
        std::map<int, int> appliedTrackDevice;      ///< track index -> device index
        std::map<std::pair<int, int>, int> appliedSpanDevice;    ///< span -> device index
        std::map<std::pair<int, int>, int> appliedSpanRepTrack;  ///< span -> representative track
        std::map<int, juce::String> inputTrackProblems; ///< track index -> reason (absent = ok)
        int appliedWaveDeviceCount = -1;
        /** RT-7: the ACTIVE INPUT CHANNEL COUNT of the last successful apply — the
            second half of the change signature. Switching cards can keep the same
            number of WaveInputDevices while the channel count changes (2 -> 8 -> 2),
            and only the channel count drives off-device / "No input" resolution. */
        int appliedInputChannelCount = -1;
        /** RT-7 diagnostic: how many times a full input apply has COMPLETED (the
            successful end of `configureTracks`). Used by the no-storm test — it must
            not grow while the input signature is unchanged. Cumulative, never reset
            by a reconfigure. */
        int inputApplyCount = 0;
        /** Bounded retries for the one-per-channel device split request. */
        int splitRequestAttempts = 0;
        /** User's monitoring preference. Unlike the live device state, this
            survives reconfiguring the input tracks (reconfigure/add-track), so
            `configureTracks()` never silently re-enables monitoring the user
            turned off. Defaults to on (Epic 1 auto-monitor). */
        bool monitoringEnabled = false;

        bool lastPlaying = false, lastRecording = false, lastArmed = false;

        /** Destination and auto-create flag of the last successful instrument
            insert (see `getLastInstrumentInsertTrack()`), so the UI can select
            the new track and show a clear status message. */
        int lastInstrumentInsertTrack = -1;
        bool lastInstrumentInsertCreatedTrackFlag = false;

        /** Clips on the armed record tracks that this pass muted. Only clips
            that were *unmuted* when the pass began are collected, so ending the
            pass simply unmutes them again. The ref-counted pointer keeps the
            clip alive until the pass ends. */
        struct RecordPassClip
        {
            tracktion::Clip::Ptr clip;
        };

        std::vector<RecordPassClip> recordPassClips;
        bool recordPassActive = false;

        /** Outcome of the last `importOrphanedRecordings()` (see the public
            `RecordingRecoveryReport`). */
        RecordingRecoveryReport lastRecordingRecovery;

        // --- Concert recording session (Epic 9, R2-A1) ---
        /** Active session writer (null for ordinary sessions and after the take
            is finalized). */
        std::unique_ptr<ConcertRecorder> concertRecorder;
        /** `<parent>/<slug>` of the concert session; empty for ordinary ones. */
        juce::File concertSessionRoot;
        /** Normalised request of the live concert session (device fields filled by
            `beginConcertRecording`), kept for `retakeConcertRecording()`. */
        ConcertSessionRequest concertRequest;
        bool hasConcertRequest = false;
        /** A take has been recorded and finalized in this session. */
        bool concertTakeFinalized = false;
        /** The transport has actually rolled for this take (guards the settle
            check against the count-in window right after `record()`). */
        bool concertTakeRolled = false;
        /** Waiting for the engine to close the take files (size-settled). */
        bool concertSettling = false;
        /** `getBytesFreeOnVolume()` measured by the disk guard at take start (-1 = none). */
        juce::int64 concertFreeBytesAtStart = -1;
        /** Concert stereo pairs (track index pairs) and the submix folders that
            carry their insert chain. */
        std::vector<std::pair<int, int>> concertPairs;
        /** Applies `concertPairs`: moves each pair into one submix folder (so an
            insert on the pair is not duplicated). */
        bool applyConcertPairFolders();
        /** The FULL `studio/notes.json` writer for a live concert-recording session:
            provenance + channel map + pairs + `inputTrackModel` + the `routing` audit
            block (FR-RTM-14). MERGES into an existing file (blocks another writer owns
            are preserved — markers, an imported track map). Returns false when the edit
            is not a recording-session layout. */
        bool writeConcertRecordingNotes();
        /** Keeps a timestamped copy (`notes.json.bak.<UTC>`, newest 5) before an
            incompatible audit sidecar is rewritten. No-op when the file does not exist. */
        void backupAuditSidecar (const juce::File&);
        /** Arming is retried until the engine has bound the input devices. */
        bool concertArmPending = false;
        /** True only while `beginConcertRecording` installs the concert model and
            pair routing (internal setup is allowed under the FR-CAP-31 lock). */
        bool concertChannelSetupInProgress = false;
        /** Device/MIDI-list signature of the last timer tick and when it last
            changed. A concert take only starts after the signature stayed stable
            for a while: Tracktion's async MIDI scan re-inits the device list (and
            `reloadAllContextDevices()` DISCARDS a running take). */
        juce::String lastDeviceSignature;
        juce::int64 deviceStableSinceMs = 0;
        /** True once the user pressed Stop/Pause for the concert take (an engine
            discard, by contrast, is restarted automatically). */
        bool concertUserStopped = false;
        /** A restart is in progress (the device may need a tick to come back). */
        bool concertRestartPending = false;
        juce::int64 concertRestartDeadlineMs = 0;
        /** When the input path first looked gone (device-loss grace period). */
        juce::int64 deviceGoneSinceMs = 0;
        juce::int64 concertSettleSinceMs = 0;
        juce::int64 concertSettleBytes = -1;
        juce::int64 concertSettleBytesAtMs = 0;
        /** Bit depth each wave device had before the take (device index, depth). */
        std::vector<std::pair<int, int>> concertDeviceBitDepths;

        juce::String lastError;

        /** True while a UI slider drag owns one built-in-parameter undo step. */
        bool builtinGestureActive = false;
        bool builtinGestureDirty = false;
        /** Same drag-gesture state for clip built-in parameters (separate scope). */
        bool clipBuiltinGestureActive = false;
        bool clipBuiltinGestureDirty = false;

        // --- C3 editor slot (see the public acquire/release API) ----------------
        std::unique_ptr<tracktion::Plugin::EditorComponent> embeddedEditor;
        tracktion::EditItemID embeddedPluginId;
        tracktion::EditItemID embeddedClipId;
        bool embeddedIsClip = false;
        bool embeddedIsMaster = false;

        /** Destroys the slot's in-window editor (message thread). */
        void releaseEmbeddedEditor();
        /** Destroys it only when it belongs to `plugin` (before removing it). */
        void releaseEmbeddedEditorIfOwnedBy (const tracktion::ExternalPlugin& plugin);
        /** Destroys the in-window editor when it belongs to a clip plugin of `clip`. */
        void releaseEmbeddedEditorIfOwnedByClip (tracktion::EditItemID clipId);
        /** Shared acquire path: `external` validated by the caller. */
        juce::Component* acquirePluginEditorFor (tracktion::ExternalPlugin& external,
                                                 bool isClip, tracktion::EditItemID clipId,
                                                 juce::String& error, bool isMaster = false);
        /** Closes/drops the plugin's separate window (returns true when none remains). */
        static bool closePluginEditorWindow (tracktion::ExternalPlugin& external);
        static bool isPluginEditorWindowOpen (const tracktion::ExternalPlugin& external);
        static bool bringPluginWindowToFront (tracktion::ExternalPlugin& external);

        /** Shared implementation for insertPlugin / insertPluginAtExternalOrdinal:
            one undo transaction ("Insert plugin") wrapping lazy gain-stage taps
            and the insert itself. `externalOrdinal >= 0` addresses an external
            plugin slot (computed after the gain-stage taps exist). */
        bool insertPluginInternal (int trackIndex, const juce::PluginDescription&,
                                   int pluginIndex, int externalOrdinal);

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Session)
    };

    /** P4-4 helper shared by every GUI/CLI export path: the mastering targets of
        the open session (`defaultMastering()` without a session). Never a hidden
        fallback to the defaults for an open session. */
    inline WavExportMastering masteringForSession (const Session& session)
    {
        return session.getMasteringSettings();
    }
}
