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

        bool isFullSession() const noexcept  { return endSeconds <= startSeconds; }
    };

    /** Mastering-render options (FR-MST-1/2/4/5), mapped 1:1 onto the engine's
        `Renderer::Parameters` - no DSP of our own (NG9):
        `shouldNormaliseByLUFS`, `normaliseToLevelDb`, `limitTruePeak`,
        `truePeakCeilingDb`, `ditheringEnabled`.

        Defaults are the PLAIN render (normalisation off): the old behaviour every
        existing caller and test was written against. `limitTruePeak` only acts in LUFS
        mode and means what the engine means by it - the gain is HELD BACK so the true
        peak stays under the ceiling even when that lands the result quieter than the
        loudness target (the spec's intent: the ceiling wins over the target). */
    struct WavExportMastering
    {
        bool normaliseByLUFS = false;
        float normaliseToLevelDb = -13.5f;
        bool limitTruePeak = true;
        float truePeakCeilingDb = -1.0f;
        bool dither = false;

        bool isMastering() const noexcept { return normaliseByLUFS; }
    };

    /** The mastering defaults of the spec (FR-MST-2): normalise to -13.5 LUFS with a
        -1.0 dBTP ceiling, no dither. What the export buttons and the headless CLI use
        unless the operator overrides it (or asks for `--plain-render`). */
    inline constexpr WavExportMastering defaultMastering() noexcept
    {
        WavExportMastering options;
        options.normaliseByLUFS = true;
        return options;
    }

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
        juce::String error;
    };

    class WavExport
    {
    public:
        using RenderRange = WavExportRange;
        using Mastering = WavExportMastering;
        using Measurements = WavFileMeasurements;

        /** Export bit depth fixed by the spec (FR-EXP-1 / NFR-A-1). */
        static constexpr int bitDepth = 24;

        using CompletionCallback = std::function<void (bool success, juce::File file, juce::String error)>;

        /** Handle to an in-flight (or just-finished) export.

            Owns the Tracktion renderer handle and a liveness token shared with
            any deferred completion work. Cancelling the handle — including
            implicitly, from its destructor — invalidates that token, so a
            metronome restore queued on the message thread becomes a no-op once
            the owning component has been torn down. Without it, a deferred
            restore could re-disable the click *after* the component had already
            restored it (close-during-export). */
        class Handle
        {
        public:
            Handle (std::shared_ptr<tracktion::EditRenderer::Handle> rendererHandle,
                    std::shared_ptr<std::atomic<bool>> livenessToken,
                    std::shared_ptr<juce::File> tempFileToClean = nullptr)
                : renderer (std::move (rendererHandle)),
                  alive (std::move (livenessToken)),
                  tempFile (std::move (tempFileToClean))
            {
            }

            ~Handle()
            {
                cancel();

                // Join the render thread FIRST (dropping the renderer handle) so the
                // renderer can never still be writing/closing the temp file when it is
                // deleted below (POSIX unlink race / Windows delete of an open file).
                renderer.reset();

                // An aborted/cancelled render must not leave its `.part-<uuid>` sibling
                // behind; a successful render already renamed it away (so it no longer
                // exists and this is a no-op).
                if (tempFile != nullptr && tempFile->existsAsFile())
                    tempFile->deleteFile();
            }

            /** Cancels the render and invalidates any pending deferred work. */
            void cancel() noexcept
            {
                if (alive != nullptr)
                    alive->store (false, std::memory_order_release);

                if (renderer != nullptr)
                    renderer->cancel();
            }

            /** Render progress in [0, 1]. */
            float getProgress() const
            {
                return renderer != nullptr ? renderer->getProgress() : 0.0f;
            }

        private:
            std::shared_ptr<tracktion::EditRenderer::Handle> renderer;
            std::shared_ptr<std::atomic<bool>> alive;
            std::shared_ptr<juce::File> tempFile;

            JUCE_DECLARE_NON_COPYABLE (Handle)
        };

        /** Starts an asynchronous export. The callback is always invoked on the
            message thread. Returns a handle that must be kept alive for the
            duration of the render; cancelling or destroying it invalidates any
            pending deferred completion work and cancels the render (the callback
            may then be skipped).

            FR-EXP-1: the built-in metronome/click is a real node in the render
            graph, so an enabled click would be baked into the exported WAV. When
            `suppressMetronome` is true (the default) the click is forced off for
            the duration of the render and its previous state is restored in every
            completion path (success, failure, or render-start failure). Pass
            false only to render the click on purpose (used by tests).

            FR-EXP-2: `range` selects the span to render — the full session by
            default, or a caller-chosen region (exclusive of material outside it).
            The region is applied via `Renderer::Parameters::time`, so the render
            still runs offline/faster-than-realtime and honours the full mixer. */
        static std::shared_ptr<Handle>
            start (tracktion::Edit& edit, const juce::File& destination, CompletionCallback,
                   bool suppressMetronome = true, RenderRange range = {},
                   Mastering mastering = {});

        /** Suggested default export path for a session file. */
        static juce::File defaultDestinationFor (const juce::File& editFile);

        /** `<name>.report.json` next to `wavFile` (FR-MST-6). */
        static juce::File reportFileFor (const juce::File& wavFile);

        /** Streams a WAV through the engine's `te::LoudnessMeter` (the same loop the
            engine's own renderer uses) and returns its readings. Reads the file: call
            it off the audio callback. WAV only. */
        static Measurements measureFile (const juce::File& file);
    };
}
