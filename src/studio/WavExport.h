// raw-radio-studio — WAV export (Epic 1, FR-EXP-1).
//
// Renders the session to a **24-bit WAV at the session sample rate** using the
// Tracktion `EditRenderer` (asynchronous, faster than real time). When no audio
// device is open at export time, the Epic 1 default session rate (48 kHz,
// NFR-A-4) is used instead of Tracktion's 44.1 kHz no-device placeholder.

#pragma once

#include <JuceHeader.h>

#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "studio/AbReference.h"
#include "studio/Id3Tags.h"
#include "studio/MasteringTargets.h"
#include "studio/WavRenderStage.h"

namespace rrs
{
    /** The time span to render. Defaults to the whole session.

        FR-EXP-2: a positive `endSeconds` selects a region, so the same offline
        render path serves both full-session and selected-region export. Values
        are clamped by the renderer; an inverted or empty range never renders
        more than the caller asked for.

        Declared at namespace scope (rather than nested in WavExport) so the
        class can use it as a defaulted parameter — a nested type's default
        member initializers are not visible in the enclosing class's default
        arguments. `WavExport::RenderRange` remains a usable alias. */
    struct WavExportRange
    {
        double startSeconds = 0.0;
        /** Region end in seconds; <= start means "to the session end" (the
            full-session default). */
        double endSeconds = -1.0;

        /** Optional: the marked region's label, used ONLY for the render report
            (FR-MST-6). Empty for a session export or an unnamed selection. */
        juce::String label;

        /** Optional: the region mix scene applied for this render, reported in the
            `.report.json` as `scene: { id, label }` (nothing written when absent). */
        bool hasScene = false;
        int sceneMarkerId = 0;
        juce::String sceneLabel;

        /** FR-MST-3 render scope (`--tracks` / a future selection): 0-based
            engine audio-track indices to render. EMPTY = every track (the full
            mix, the pre-P4-2 behaviour). The caller includes the cue-return
            tracks so sends from the selected tracks still reach their returns
            (built into `Renderer::Parameters::tracksToDo` in WavExport.cpp). Master
            plugins stay on. */
        std::vector<int> trackIndices;

        /** 1-based track numbers as the caller selected them, for the report's
            `selection: { kind: "tracks", trackNumbers: [...] }`. Empty = no
            `selection` object (full mix). Return tracks added to `trackIndices`
            by the caller are NOT listed here. */
        std::vector<int> selectionTrackNumbers;

        /** Optional A/B report snapshot (FR-MST-6 / FR-AB-3): written as the
            report's `ab` object ONLY when explicitly provided and valid; an
            invalid/default snapshot writes no `ab` field. Never read from a
            global mutable state — the caller passes the matching comparison. */
        ab_reference::AbReportSnapshot abReport;

        bool isFullSession() const noexcept  { return endSeconds <= startSeconds; }
    };

    /** MP3 companion output of a mix render (owner decision: MP3 is always
        written next to the WAV unless disabled; WAV stays the canon).

        `enabled` defaults to TRUE so every mix render (GUI and CLI) produces
        `<name>.mp3` beside `<name>.wav` unless the session setting or
        `--no-mp3` turns it off. `tags` is written as ID3v2.3; the caller fills
        title/track for its scope (region label + NN/total, whole-session title
        or file stem + 1/1). */
    struct Mp3ExportOptions
    {
        bool enabled = true;
        id3::Id3Tags tags;
    };

    /** What the engine's own meter (`te::LoudnessMeter`, EBU R128/BS.1770) reported for
        a rendered file (FR-MST-1). */
    struct WavFileMeasurements
    {
        bool valid = false;
        double durationSeconds = 0.0;
        double sampleRate = 0.0;
        int bitDepth = 0;
        int numChannels = 0;
        float integratedLufs = 0.0f;
        float truePeakDb = 0.0f;
        float samplePeakDb = 0.0f;
        float loudnessRangeLu = 0.0f;
        /** FR-MM-17 (P5-3.1, docs/MONO_CHECK.md): the engine meter run on the
            folded mono signal `0.5*(L+R)` (mono file: the signal itself; >2
            channels: the first two as L/R), duplicated to L/R for the 2-channel
            BS.1770 meter. Additive fields. */
        float monoSumIntegratedLufs = 0.0f;
        float monoSumTruePeakDb = 0.0f;
        /** `monoSumIntegratedLufs - integratedLufs` in LU; 0.0 for a mono file
            or when either reading is non-finite. Informational — no gate. */
        float deltaStereoMonoLu = 0.0f;
        juce::String error;
    };

    /** Lifecycle of one export handle (P4-1; enum + pure cancel policy in
        `WavRenderStage.h`). */

    class WavExport
    {
    public:
        using RenderRange = WavExportRange;
        using Mastering = WavExportMastering;
        using Measurements = WavFileMeasurements;
        using RenderStage = WavRenderStage;

        /** Export bit depth fixed by the spec (FR-EXP-1 / NFR-A-1). */
        static constexpr int bitDepth = 24;

        using CompletionCallback = std::function<void (bool success, juce::File file, juce::String error)>;

        /** Handle to an in-flight (or just-finished) export (P4-1).

            Owns the Tracktion renderer handle, a worker thread that measures the
            rendered temp WAV and writes the FR-MST-6 report OFF the message thread,
            and a liveness token shared with any deferred completion work. The
            token is cleared only when the Handle is DESTROYED (not on cancel): a
            metronome restore queued on the message thread becomes a no-op once the
            owning component has been torn down, so a deferred restore can never
            re-disable the click *after* the component had already restored it
            (close-during-export). A mere cancel() while the Handle is alive still
            delivers the completion and restores the click (FR-EXP-1). */
        class Handle
        {
        public:
            ~Handle();

            /** Signals cancellation of the render and the background measurement;
                does NOT join threads and does NOT block. Temp cleanup: the worker
                deletes the temp WAV/report promptly if it is in the measuring
                phase; during the engine render phase the temp WAV is removed by
                `cancelAndWait()` / the destructor after the renderer has joined
                (the renderer may still hold the writer). The Handle stays alive,
                so a queued completion still restores the metronome. */
            void cancel() noexcept;

            /** Cancels, joins the renderer + measurement worker threads, removes
                every temporary file (`*.part-*`, `*.bak-*` backups are handled by
                the install transaction). Safe to call repeatedly and from the
                message thread (the renderer teardown runs there). The previous
                destination/report files are never touched. */
            void cancelAndWait();

            /** Render progress in [0, 1] (the engine renderer's progress). */
            float getProgress() const;

            /** Lifecycle: rendering -> measuring -> done/failed/cancelled. */
            RenderStage getStage() const noexcept;

            /** Background measurement progress in [0, 1]: 0 before measuring,
                measured fraction while measuring, 1.0 after a successful
                measurement+install; on failure/cancel the last measured value is
                left as-is (0 if the measurement never started). */
            float getReportProgress() const noexcept;

            /** True while the background worker is encoding the MP3 companion
                (after the WAV measurement, before the atomic install). */
            bool isEncodingMp3() const noexcept;

            /** Internal shared control block (defined in WavExport.cpp). */
            struct State;

        private:
            friend class WavExport;

            Handle (std::shared_ptr<tracktion::EditRenderer::Handle> rendererHandle,
                    std::shared_ptr<State> sharedState,
                    std::shared_ptr<juce::File> tempWavFile,
                    std::shared_ptr<juce::File> tempReportFile,
                    std::shared_ptr<juce::File> tempMp3File,
                    std::function<void()> workerBody);

            void joinWorker();
            void cleanupTemps();

            std::shared_ptr<tracktion::EditRenderer::Handle> renderer;
            std::shared_ptr<State> state;
            std::shared_ptr<juce::File> tempWav;
            std::shared_ptr<juce::File> tempReport;
            std::shared_ptr<juce::File> tempMp3;
            std::thread worker;
            std::once_flag workerJoinOnce;

            JUCE_DECLARE_NON_COPYABLE (Handle)
        };

        /** Starts an asynchronous export. The callback is always invoked on the
            message thread. The returned Handle owns the render: keep it alive
            for the duration of the render. Destroying the Handle clears the
            liveness token (a deferred metronome restore queued for the message
            thread becomes a no-op) and joins the render/measurement threads;
            cancelling while the Handle is ALIVE (`cancel()` / `cancelAndWait()`)
            does NOT invalidate the liveness token — the completion is still
            delivered and the metronome is restored, on every exit path.

            P4-1: the render completes into a sibling `.part-<uuid>` WAV, then a
            worker thread measures it with the engine meter and writes the report
            atomically; only after a successful measurement/report is the temp WAV
            atomically moved onto `destination` (a cancel during rendering or
            measuring leaves the previous destination/report untouched and removes
            every temp file). A failed measurement still installs the valid WAV
            and a report with `ok:false`, `measured:null`, `measureError` and
            reports the failure through the completion callback.

            Outcomes (`success=false` in each failure case): render success,
            render failure, measurement failure (valid WAV + `ok:false` report),
            report-write/install failure, and cancellation (`error == "Cancelled"`;
            cancelled renders/measurements install nothing).

            P4-2 / FR-MST-3: `range.trackIndices` (0-based engine audio-track
            indices; empty = all tracks) becomes `Renderer::Parameters::tracksToDo`
            so a full session or region render can contain only the selected
            tracks (plus cue returns supplied by the caller). The master plugin
            chain (`useMasterPlugins = true`) and the mastering targets still
            apply. `range.selectionTrackNumbers` is reported as
            `selection: { kind: "tracks", trackNumbers: [...] }`.

            FR-EXP-1: the built-in metronome/click is a real node in the render
            graph, so an enabled click would be baked into the exported WAV. When
            `suppressMetronome` is true (the default) the click is forced off for
            the duration of the render and its previous state is restored in every
            completion path (success, failure, cancel, or render-start failure).
            Pass false only to render the click on purpose (used by tests).

            FR-EXP-2: `range` selects the span to render — the full session by
            default, or a caller-chosen region (exclusive of material outside it).
            The region is applied via `Renderer::Parameters::time`, so the render
            still runs offline/faster-than-realtime and honours the full mixer. */
        static std::shared_ptr<Handle>
            start (tracktion::Edit& edit, const juce::File& destination, CompletionCallback,
                   bool suppressMetronome = true, RenderRange range = {},
                   Mastering mastering = {}, Mp3ExportOptions mp3 = {});

        /** Suggested default export path for a session file. */
        static juce::File defaultDestinationFor (const juce::File& editFile);

        /** `<name>.report.json` next to `wavFile` (FR-MST-6). */
        static juce::File reportFileFor (const juce::File& wavFile);

        /** `<name>.mp3` next to `wavFile` (MP3 companion). When `wavFile` itself
            already ends in `.mp3`, `.mp3` is appended to the file name so the
            MP3 companion can never collide with the WAV destination. */
        static juce::File mp3FileFor (const juce::File& wavFile);

        /** Streams a WAV through the engine's `te::LoudnessMeter` (the same loop the
            engine's own renderer uses) and returns its readings. Reads the file: call
            it off the audio callback. WAV only. */
        static Measurements measureFile (const juce::File& file);

        /** Same engine meter pass on a decoded MP3 (`juce::MP3AudioFormat`): the
            verification measurement for the exported MP3 companion. */
        static Measurements measureMp3File (const juce::File& file);

       #if RRS_STUDIO_TEST_HOOKS
        /** Test hooks (integration tests only; not compiled into the app):
            artificially slow the background measurement (spread over the WAV
            blocks, cancel-responsive) or force its failure with `error` while the
            rendered WAV stays valid. */
        static void setMeasureTestDelayMsForTests (int totalDelayMs);
        static void setMeasureTestFailureForTests (const juce::String& error);
        /** Override ONLY the ceiling used by the MP3 true-peak warning evaluation
            (the render still masters with the real `mastering` struct) so the
            warning report branch is deterministic in integration tests. NaN = off. */
        static void setMp3TruePeakCeilingOverrideForTests (double ceilingDb);
        static void clearMeasureTestHooksForTests();
       #endif
    };
}
