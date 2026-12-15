// raw-radio-studio — export the MARKED regions (Epic 9 markup → deliverable).
//
// Owner request 2026-12-14: a region that is already marked up must not have to be
// re-selected by hand before it can be rendered. This is the ONE export path both
// consumers share:
//
//   * headless `--export-regions [<dir>]` (how the agent renders the eight mixes
//     and the measurements), and
//   * the `Markup` panel's per-row export button.
//
// It renders each region through the EXISTING `rrs::WavExport` (24-bit WAV at the
// session rate, `RenderRange` = the region, metronome suppressed) — no second
// renderer — and waits synchronously while pumping the message loop, exactly like
// `--selftest-midi` does. Names come from `RegionExportNaming.h`, so both paths
// agree by construction.
//
// The render reads the Edit on the message thread and tears the live playback
// context down (Tracktion's `ScopedRenderStatus`), so the caller-visible state is
// captured/restored here (once per batch, not per region) and the session's
// solo bypass is applied for the render — an export must contain every track.
//
// Nothing here writes outside the caller's output directory: a cm project's
// `raw/` (record.json, journal.jsonl, audiofiles/) is never touched.

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <vector>

#include "studio/RegionExportNaming.h"
#include "studio/WavExport.h"

namespace rrs
{
    class Session;

    namespace regionexport
    {
        /** One file to write: the region, its one-based index and the destination. */
        struct PlannedRegion
        {
            int index = 0;
            RegionSpan region;
            juce::File destination;
        };

        /** One region that rendered successfully. */
        struct CompletedRegion
        {
            PlannedRegion plan;
            double seconds = 0.0;
        };

        /** Batch result: what was written and one `error: ...` line per failure. A
            failed region does NOT stop the batch. */
        struct Outcome
        {
            std::vector<CompletedRegion> written;
            juce::StringArray errors;
        };

        /** The marked REGIONS of `session` in timeline order (points excluded), as the
            exporter sees them. A degenerate span (`end <= start`, a corrupted
            `edits.markers` entry) is SKIPPED — it would otherwise be read by
            `WavExportRange` as "the whole session" — and reported through `warnings`
            (optional) as `warning: skipped (empty region) ...`. */
        std::vector<RegionSpan> regionsFromSession (const Session& session,
                                                    juce::StringArray* warnings = nullptr);

        /** `<root>/studio/Renders` — the concert/recording studio directory when the
            session has one, else the `<session dir>/studio/Renders` sibling used by the
            other sidecars. Not created here. */
        juce::File defaultOutDirectory (const Session& session);

        /** Builds one plan (creates `outDir`). `index` is the region's one-based
            position; the name follows `RegionExportNaming.h`. */
        PlannedRegion planOne (const RegionSpan& region, int index, const juce::File& outDir);

        /** Plans every region in order (`index` 1..N), one shared name pool across the
            batch. Creates `outDir` only when there is something to write. */
        std::vector<PlannedRegion> planAll (const std::vector<RegionSpan>& regions,
                                            const juce::File& outDir);

        using Progress = std::function<void (const CompletedRegion&)>;

        /** Renders `plans` one by one, synchronously (the message loop is pumped, so
            the UI keeps painting and the renderer's completion arrives). `onWritten`
            runs once per file. A refusal (no session, a take recording) lands in
            `errors` and writes nothing.

            `timeoutMs` < 0 uses the per-region default (generous, duration-based); a
            value >= 0 overrides it (0 renders nothing and reports the timeout, which
            is how the timeout path is tested).

            `mastering` is passed through to `WavExport` (default: a PLAIN render, the
            behaviour every earlier caller was written against); `defaultMastering()`
            is the spec's -13.5 LUFS / -1.0 dBTP pass. */
        Outcome exportPlanned (Session& session, const std::vector<PlannedRegion>& plans,
                               const Progress& onWritten = {}, int timeoutMs = -1,
                               WavExportMastering mastering = {});

        /** The headless shape of the same call: every marked region of the session
            into `outDir`. Zero regions is NOT an error (nothing is created). */
        Outcome exportMarkedRegions (Session& session, const juce::File& outDir,
                                     const Progress& onWritten = {}, int timeoutMs = -1,
                                     WavExportMastering mastering = {});
    }
}
