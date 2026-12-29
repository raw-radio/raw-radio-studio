// raw-radio-studio — WAV export (Epic 1 + P4-1 background render report).

#include "WavExport.h"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <limits>
#include <mutex>
#include <thread>

#include "AbReferencePlugin.h"
#include "AudioEngine.h"
#include "BuiltinEffects.h"
#include "LoudnessMeterPlugin.h"
#include "MonoSum.h"
#include "Mp3Export.h"
#include "RenderReport.h"
#include "UnicodeNfc.h"

#ifndef RAW_RADIO_STUDIO_VERSION
 #define RAW_RADIO_STUDIO_VERSION "0.1.8-dev"
#endif

namespace rrs
{
    namespace te = tracktion;

    namespace
    {
       #if RRS_STUDIO_TEST_HOOKS
        namespace test_hooks
        {
            std::mutex& mutex()
            {
                static std::mutex m;
                return m;
            }

            int& delayMs()
            {
                static int value = 0;
                return value;
            }

            juce::String& failure()
            {
                static juce::String value;
                return value;
            }

            double& mp3CeilingOverrideDb()
            {
                static double value = std::numeric_limits<double>::quiet_NaN();
                return value;
            }

            int getDelayMs()
            {
                const std::lock_guard<std::mutex> lock (mutex());
                return delayMs();
            }

            juce::String getFailure()
            {
                const std::lock_guard<std::mutex> lock (mutex());
                return failure();
            }

            double getMp3CeilingOverrideDb()
            {
                const std::lock_guard<std::mutex> lock (mutex());
                return mp3CeilingOverrideDb();
            }
        }
       #endif

        struct MeasureOutcome
        {
            WavExport::Measurements measurements;
            bool cancelled = false;
        };

        /** Shared measurement loop (engine `te::LoudnessMeter`, EBU R128/BS.1770)
            with progress + cooperative cancel. The engine's meter is the ONLY
            analyser (NG9 / FR-MST-1). */
        MeasureOutcome measureFileControlled (const juce::File& file, bool asMp3,
                                              const std::function<void (float)>& onProgress,
                                              const std::function<bool()>& shouldCancel)
        {
            MeasureOutcome outcome;
            auto& result = outcome.measurements;

            if (! file.existsAsFile())
            {
                result.error = "File does not exist: " + file.getFullPathName();
                return outcome;
            }

            juce::WavAudioFormat wav;
            juce::MP3AudioFormat mp3;
            std::unique_ptr<juce::AudioFormatReader> reader (
                asMp3 ? mp3.createReaderFor (new juce::FileInputStream (file), true)
                      : wav.createReaderFor (new juce::FileInputStream (file), true));

            if (reader == nullptr || reader->lengthInSamples <= 0 || reader->sampleRate <= 0.0)
            {
                result.error = (asMp3 ? juce::String ("Could not read the MP3 file: ")
                                      : juce::String ("Could not read the WAV file: "))
                               + file.getFullPathName();
                return outcome;
            }

            result.sampleRate = reader->sampleRate;
            result.bitDepth = (int) reader->bitsPerSample;
            result.numChannels = (int) reader->numChannels;
            result.durationSeconds = (double) reader->lengthInSamples / reader->sampleRate;

            // The ENGINE's meter (EBU R128 / BS.1770: integrated loudness + 4x-oversampled
            // true peak), streamed in blocks exactly like the engine's own renderer measures
            // a rendered file. NG9: no analyser of our own.
            constexpr int blockSize = 16384;
            const auto channels = juce::jmax (1, (int) reader->numChannels);
            // FR-MM-17: a real mono file needs no fold-down (the mono sum IS the
            // signal); otherwise the first two channels are folded 0.5*(L+R) into
            // a second engine meter (same reading loop, no second pass).
            const bool isMonoFile = channels == 1;

            te::LoudnessMeter meter;
            meter.prepare (reader->sampleRate, channels, blockSize);

            te::LoudnessMeter monoMeter;
            // The folded mono is fed DUPLICATED into a 2-channel meter (mono
            // sample in L and R), so the BS.1770 channel sum matches the stereo
            // file's meter: correlated stereo (L=R) folds to the same reading
            // (delta ~ 0), uncorrelated loses ~3 LU, anti-phase collapses.
            juce::AudioBuffer<float> monoBuffer (2, blockSize);

            if (! isMonoFile)
                monoMeter.prepare (reader->sampleRate, 2, blockSize);

            juce::AudioBuffer<float> buffer (channels, blockSize);

            int totalDelayMs = 0;
           #if RRS_STUDIO_TEST_HOOKS
            totalDelayMs = test_hooks::getDelayMs();
           #endif
            const auto numBlocks = (reader->lengthInSamples + blockSize - 1) / blockSize;
            const int perBlockDelayMs =
                totalDelayMs > 0 && numBlocks > 0
                    ? juce::jmax (1, (int) (totalDelayMs / juce::jmax ((juce::int64) 1, numBlocks)))
                    : 0;

            for (juce::int64 position = 0; position < reader->lengthInSamples;)
            {
                if (shouldCancel && shouldCancel())
                {
                    outcome.cancelled = true;
                    return outcome;
                }

                if (perBlockDelayMs > 0)
                {
                    // Spread the test delay over the blocks in small slices so a
                    // cancel is noticed promptly (never a long uninterruptible sleep).
                    int remaining = perBlockDelayMs;

                    while (remaining > 0)
                    {
                        if (shouldCancel && shouldCancel())
                        {
                            outcome.cancelled = true;
                            return outcome;
                        }

                        const int slice = juce::jmin (5, remaining);
                        std::this_thread::sleep_for (std::chrono::milliseconds (slice));
                        remaining -= slice;
                    }
                }

                const auto samples = (int) juce::jmin ((juce::int64) blockSize,
                                                       reader->lengthInSamples - position);
                reader->read (&buffer, 0, samples, position, true, channels > 1);
                meter.process (buffer.getArrayOfReadPointers(), channels, samples);

                if (! isMonoFile)
                {
                    auto* mono = monoBuffer.getWritePointer (0);
                    mono_sum::foldStereoToMono (buffer.getReadPointer (0),
                                                buffer.getReadPointer (1), mono, samples);
                    monoBuffer.copyFrom (1, 0, mono, samples);
                    monoMeter.process (monoBuffer.getArrayOfReadPointers(), 2, samples);
                }

                position += samples;

                if (onProgress && reader->lengthInSamples > 0)
                    onProgress ((float) ((double) position / (double) reader->lengthInSamples));
            }

            if (shouldCancel && shouldCancel())
            {
                outcome.cancelled = true;
                return outcome;
            }

            meter.flush();

            if (! isMonoFile)
                monoMeter.flush();

            const auto readings = meter.getReadings();

            result.integratedLufs = readings.integratedLufs;
            result.truePeakDb = readings.truePeakDb;
            result.samplePeakDb = readings.samplePeakDb;
            result.loudnessRangeLu = readings.loudnessRangeLu;

            if (isMonoFile)
            {
                // MonoSample contract (docs/MONO_CHECK.md §3): exact copies, not
                // a second (possibly rounding-divergent) measurement.
                result.monoSumIntegratedLufs = result.integratedLufs;
                result.monoSumTruePeakDb = result.truePeakDb;
                result.deltaStereoMonoLu = 0.0f;
            }
            else
            {
                const auto monoReadings = monoMeter.getReadings();
                result.monoSumIntegratedLufs = monoReadings.integratedLufs;
                result.monoSumTruePeakDb = monoReadings.truePeakDb;
                result.deltaStereoMonoLu = mono_sum::computeDeltaStereoMonoLu (
                    result.monoSumIntegratedLufs, result.integratedLufs);
            }

            result.valid = true;
            return outcome;
        }
    }

    //==============================================================================
    WavExport::Measurements WavExport::measureFile (const juce::File& file)
    {
        return measureFileControlled (file, false, {}, {}).measurements;
    }

    WavExport::Measurements WavExport::measureMp3File (const juce::File& file)
    {
        return measureFileControlled (file, true, {}, {}).measurements;
    }

    //==============================================================================
    // Handle — owns the renderer handle, the background measurement worker and the
    // temp-file lifecycle. `State` is shared with the renderer callback and the
    // worker so neither ever dereferences the Handle itself.
    struct WavExport::Handle::State
    {
        std::mutex mutex;
        std::condition_variable cv;
        bool renderFinished = false;
        bool renderSuccess = false;
        juce::String renderError;
        std::atomic<RenderStage> stage { RenderStage::rendering };
        std::atomic<float> reportProgress { 0.0f };
        std::atomic<bool> cancelRequested { false };
        std::atomic<bool> encodingMp3 { false };
        /** Handle still alive (cleared in ~Handle only — NOT by cancel()). */
        std::atomic<bool> alive { true };
    };

    WavExport::Handle::Handle (std::shared_ptr<te::EditRenderer::Handle> rendererHandle,
                               std::shared_ptr<State> sharedState,
                               std::shared_ptr<juce::File> tempWavFile,
                               std::shared_ptr<juce::File> tempReportFile,
                               std::shared_ptr<juce::File> tempMp3File,
                               std::function<void()> workerBody)
        : renderer (std::move (rendererHandle)),
          state (std::move (sharedState)),
          tempWav (std::move (tempWavFile)),
          tempReport (std::move (tempReportFile)),
          tempMp3 (std::move (tempMp3File))
    {
        if (workerBody != nullptr && state != nullptr)
            worker = std::thread (std::move (workerBody));
    }

    WavExport::Handle::~Handle()
    {
        // Liveness token = "the owning handle is gone", SEPARATE from cancel:
        // only destruction invalidates the deferred metronome restore (a caller
        // that merely cancels the export still gets its click state restored).
        if (state != nullptr)
            state->alive.store (false, std::memory_order_release);

        cancelAndWait();
    }

    void WavExport::Handle::cancel() noexcept
    {
        if (state != nullptr)
            state->cancelRequested.store (true, std::memory_order_release);

        if (renderer != nullptr)
            renderer->cancel();

        if (state != nullptr)
            state->cv.notify_all();
    }

    void WavExport::Handle::cancelAndWait()
    {
        cancel();

        // Join the render thread FIRST (dropping the renderer handle) so the renderer
        // can never still be writing/closing a temp file when the worker/cleanup
        // touches it (POSIX unlink race / Windows delete of an open file).
        renderer.reset();
        joinWorker();

        if (state != nullptr)
        {
            const auto current = state->stage.load();
            if (current == RenderStage::rendering || current == RenderStage::measuring)
                state->stage.store (RenderStage::cancelled);
        }

        cleanupTemps();
    }

    void WavExport::Handle::joinWorker()
    {
        std::call_once (workerJoinOnce, [this]
        {
            if (worker.joinable())
                worker.join();
        });
    }

    void WavExport::Handle::cleanupTemps()
    {
        // An aborted/cancelled render/measurement must not leave its `.part-<uuid>`
        // siblings behind; a successful render already renamed the WAV and report
        // away (so they no longer exist and this is a no-op).
        if (tempWav != nullptr && tempWav->existsAsFile())
            tempWav->deleteFile();

        if (tempReport != nullptr && tempReport->existsAsFile())
            tempReport->deleteFile();

        if (tempMp3 != nullptr && tempMp3->existsAsFile())
            tempMp3->deleteFile();
    }

    bool WavExport::Handle::isEncodingMp3() const noexcept
    {
        return state != nullptr && state->encodingMp3.load (std::memory_order_acquire);
    }

    float WavExport::Handle::getProgress() const
    {
        return renderer != nullptr ? renderer->getProgress() : 0.0f;
    }

    WavRenderStage WavExport::Handle::getStage() const noexcept
    {
        return state != nullptr ? state->stage.load (std::memory_order_acquire)
                                : RenderStage::failed;
    }

    float WavExport::Handle::getReportProgress() const noexcept
    {
        return state != nullptr ? state->reportProgress.load (std::memory_order_acquire)
                                : 0.0f;
    }

   #if RRS_STUDIO_TEST_HOOKS
    void WavExport::setMeasureTestDelayMsForTests (int totalDelayMs)
    {
        const std::lock_guard<std::mutex> lock (test_hooks::mutex());
        test_hooks::delayMs() = juce::jmax (0, totalDelayMs);
    }

    void WavExport::setMeasureTestFailureForTests (const juce::String& error)
    {
        const std::lock_guard<std::mutex> lock (test_hooks::mutex());
        test_hooks::failure() = error;
    }

    void WavExport::setMp3TruePeakCeilingOverrideForTests (double ceilingDb)
    {
        const std::lock_guard<std::mutex> lock (test_hooks::mutex());
        test_hooks::mp3CeilingOverrideDb() = ceilingDb;
    }

    void WavExport::clearMeasureTestHooksForTests()
    {
        const std::lock_guard<std::mutex> lock (test_hooks::mutex());
        test_hooks::delayMs() = 0;
        test_hooks::failure().clear();
        test_hooks::mp3CeilingOverrideDb() = std::numeric_limits<double>::quiet_NaN();
    }
   #endif

    //==============================================================================
    juce::File WavExport::defaultDestinationFor (const juce::File& editFile)
    {
        const auto base = editFile != juce::File() ? editFile.getFileNameWithoutExtension()
                                                    : juce::String ("Session");
        const auto directory = editFile != juce::File() ? editFile.getParentDirectory()
                                                         : juce::File::getSpecialLocation (
                                                               juce::File::userDocumentsDirectory);
        return directory.getChildFile (base + " mix.wav");
    }

    juce::File WavExport::reportFileFor (const juce::File& wavFile)
    {
        return wavFile.getSiblingFile (wavFile.getFileNameWithoutExtension() + ".report.json");
    }

    juce::File WavExport::mp3FileFor (const juce::File& wavFile)
    {
        if (wavFile.hasFileExtension ("mp3"))
            return wavFile.getSiblingFile (wavFile.getFileName() + ".mp3");

        return wavFile.withFileExtension (".mp3");
    }

    std::shared_ptr<WavExport::Handle>
        WavExport::start (te::Edit& edit, const juce::File& destination, CompletionCallback callback,
                          bool suppressMetronome, RenderRange range, Mastering mastering,
                          Mp3ExportOptions mp3Options)
    {
        // Shared control block + liveness token. The returned Handle owns it;
        // DESTROYING the handle clears the token, so a queued metronome restore
        // can never fire after the owning component has been torn down and
        // re-enable/disable the click out of turn. Cancelling alone keeps the
        // token: the completion still restores the click (FR-EXP-1: restoration
        // happens on success, failure AND cancel while the handle is alive).
        auto state = std::make_shared<Handle::State>();

        // FR-EXP-1: `edit.clickTrackEnabled` is read live by the ClickNode while
        // the render graph plays, so clearing it here (on the message thread,
        // before the render is built) guarantees an enabled metronome is never
        // baked into the exported WAV. The previous state is restored in every
        // completion path below, on the message thread.
        //
        // The click state is captured as its (ref-counted) ValueTree rather than
        // a raw `Edit*`: the completion callback is dispatched asynchronously and
        // must not dereference an Edit that may have been torn down in the
        // meantime. The ValueTree copy stays valid on its own.
        auto clickState = std::make_shared<juce::ValueTree> (
            edit.state.getOrCreateChildWithName (te::IDs::CLICKTRACK, nullptr));
        const bool metronomeWasEnabled = (bool) clickState->getProperty (te::IDs::active, false);

        if (suppressMetronome)
            clickState->setProperty (te::IDs::active, false, nullptr);

        const auto restoreMetronome = [clickState, metronomeWasEnabled, suppressMetronome, state]
        {
            // Skip once the export handle is gone: a later teardown pass owns the
            // click state from that point on and must not be overwritten by this
            // stale deferred restore.
            if (suppressMetronome && state != nullptr
                && state->alive.load (std::memory_order_acquire))
                clickState->setProperty (te::IDs::active, metronomeWasEnabled, nullptr);
        };

        // P1-1: render into a sibling `.part-<uuid>` file and atomically replace the
        // destination on success. JUCE's FileOutputStream opens an existing file
        // O_RDWR at EOF (no O_TRUNC), so rendering directly into a non-empty WAV used
        // to append a SECOND RIFF header. A failed/cancelled render deletes the temp
        // and leaves the previous destination untouched.
        const juce::File tempDestination = render_report::tempSiblingFor (destination);
        auto tempFile = std::make_shared<juce::File> (tempDestination);
        const juce::File reportFile = reportFileFor (destination);
        auto tempReportFile = std::make_shared<juce::File> (
            render_report::tempSiblingFor (reportFile));
        const juce::File mp3File = mp3FileFor (destination);
        auto tempMp3File = std::make_shared<juce::File> (
            render_report::tempSiblingFor (mp3File));

        const auto fail = [callback, destination, restoreMetronome, state, tempFile, tempReportFile,
                           tempMp3File]
                          (const juce::String& message)
        {
            if (tempFile->existsAsFile())
                tempFile->deleteFile();

            if (tempReportFile->existsAsFile())
                tempReportFile->deleteFile();

            if (tempMp3File->existsAsFile())
                tempMp3File->deleteFile();

            state->stage.store (RenderStage::failed);

            juce::MessageManager::callAsync ([callback, destination, message, restoreMetronome]
                                             {
                                                 restoreMetronome();

                                                 if (callback)
                                                     callback (false, destination, message);
                                             });

            // Still hand back a Handle so the caller can invalidate the queued
            // restore by destroying/cancelling it during teardown.
            return std::shared_ptr<Handle> (new Handle (nullptr, state, tempFile,
                                                        tempReportFile, tempMp3File, nullptr));
        };

        // P4-2 / FR-MST-3: resolve the selected-track render scope BEFORE any
        // directory is created. Empty = the full mix (Tracktion treats an empty
        // `tracksToDo` as "all tracks"). The caller supplied 0-based AUDIO-track
        // indices and added the cue-return tracks; `toBitSet` maps the selected
        // AudioTrack pointers to the engine's all-tracks bit order (which also
        // contains the fixed marker/tempo/master tracks), so a raw audio index
        // must never be used as a bit position. A non-empty selection that
        // resolves to NO track is a stale/invalid request: fail explicitly (and
        // create nothing) instead of silently rendering the full mix.
        juce::BigInteger selectedTracksToDo;

        if (! range.trackIndices.empty())
        {
            const auto audioTracks = te::getAudioTracks (edit);
            juce::Array<te::Track*> selectedTracks;

            for (auto index : range.trackIndices)
                if (index >= 0 && index < audioTracks.size())
                    selectedTracks.addIfNotAlreadyThere (audioTracks[index]);

            if (selectedTracks.isEmpty())
                return fail ("The selected tracks do not exist in this session.");

            selectedTracksToDo = te::toBitSet (selectedTracks);
        }

        if (! destination.getParentDirectory().createDirectory())
            return fail ("Could not create the export directory:\n"
                         + destination.getParentDirectory().getFullPathName());

        te::Renderer::Parameters params (edit);
        params.destFile           = tempDestination;
        params.audioFormat        = edit.engine.getAudioFileFormatManager().getWavFormat();
        params.bitDepth           = bitDepth;

        // FR-EXP-1 / FR-MIX-1: the exported WAV must match what the engineer
        // hears in playback, i.e. the *full* mixer state. Track plugins
        // (per-track fader/pan/mute) are on by default, but the master plugin
        // chain — the master volume plugin (fader/pan/mute) and its master-bus
        // plugins — is OFF by default in Renderer::Parameters
        // (`useMasterPlugins = false`). Without this the offline render ignored
        // the master fader/mute entirely, so a mix balanced against a loud
        // backing track exported at full level and buried the voice.
        params.usePlugins         = true;
        params.useMasterPlugins   = true;

        // The master plugins stay on, so the mastering chain still applies to a
        // selected-track render.
        if (! selectedTracksToDo.isZero())
            params.tracksToDo = selectedTracksToDo;

        // FR-MST-1/2/4/5: the innovations engine's mastering pass, nothing of our own
        // (NG9). The values are recorded verbatim in the render report, so a file can
        // always say what it was asked for.
        params.shouldNormaliseByLUFS = mastering.normaliseByLUFS;
        params.normaliseToLevelDb    = mastering.normaliseToLevelDb;
        params.limitTruePeak         = mastering.limitTruePeak;
        params.truePeakCeilingDb     = mastering.truePeakCeilingDb;
        params.ditheringEnabled      = mastering.dither;

        // The master chain as it stands NOW (the deferred worker must not touch the
        // Edit): the monitor-only limiter, loudness meter and level meter do not shape
        // audio and are left out of the report's chain. FR-MST-6 / P4-1: every entry
        // carries a version (external plugin `desc.version` or the studio version for
        // built-ins; "unknown" when a plugin reports none — never empty).
        std::vector<render_report::MasterChainEntry> masterChain;

        for (auto* plugin : edit.getMasterPluginList().getPlugins())
        {
            if (plugin == nullptr)
                continue;

            const auto type = plugin->getPluginType();

            if (type == "rrsMonitorLimiter" || type == LoudnessMeterPlugin::xmlTypeName
                || type == AbReferencePlugin::xmlTypeName
                || type == te::LevelMeterPlugin::xmlTypeName)
                continue;

            render_report::MasterChainEntry entry;
            entry.name = plugin->getName();

            if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin))
            {
                entry.vendor = external->desc.manufacturerName;
                entry.version = external->desc.version;
            }

            if (rrs::builtin::findByXmlTypeName (type) != nullptr)
            {
                entry.builtin = true;
                entry.version = RAW_RADIO_STUDIO_VERSION;
            }

            entry.version = render_report::versionOrUnknown (entry.version);
            masterChain.push_back (entry);
        }

        // When no audio device is open (export can be triggered headless or after
        // the device was closed) Tracktion's DeviceManager::getSampleRate() does
        // NOT return 0 — it returns a 44100 Hz placeholder — so a `<= 0` test
        // alone let the render silently run at 44.1 kHz. Detect the no-device
        // case explicitly and use the Epic 1 default (48 kHz, NFR-A-4). When a
        // device IS open, keep its session sample rate.
        auto& deviceManager = edit.engine.getDeviceManager();
        auto sampleRate = deviceManager.getSampleRate();

        if (deviceManager.deviceManager.getCurrentAudioDevice() == nullptr
            || sampleRate <= 0.0)
            sampleRate = AudioEngine::defaultSampleRate;

        params.sampleRateForAudio = sampleRate;
        params.blockSizeForAudio  = 512;

        // FR-EXP-2: render the requested span. The full-session default spans
        // [0, edit length); a region export spans the caller's selection. The
        // range is clamped so an inverted/negative range can never render past
        // the session or produce a negative duration.
        const auto sessionLength = edit.getLength().inSeconds();
        const auto rangeStart = juce::jmax (0.0, range.startSeconds);
        const auto rangeEnd   = range.isFullSession() ? sessionLength : range.endSeconds;
        params.time = { te::TimePosition::fromSeconds (rangeStart),
                        te::TimePosition::fromSeconds (juce::jmax (rangeStart, rangeEnd)) };

        // P4-1: the renderer callback (render thread) only records the render
        // outcome and wakes the worker — NO measurement / report / message work on
        // the render thread or the message thread.
        const auto rendererHandle = te::EditRenderer::render (
            params,
            [state] (tl::expected<juce::File, std::string> result)
            {
                juce::String error;

                if (! result.has_value())
                    error = juce::String (result.error());

                {
                    const std::lock_guard<std::mutex> lock (state->mutex);
                    state->renderSuccess = result.has_value();
                    state->renderError = error;
                    state->renderFinished = true;
                }

                state->cv.notify_all();
            });

        if (rendererHandle == nullptr)
            return fail ("Could not start the render. The session may be empty.");

        const auto destinationCopy = destination;
        const auto reportFileCopy = reportFile;
        const auto mp3FileCopy = mp3File;

        // Background worker: measures the temp WAV off the message thread, encodes
        // the MP3 companion from the SAME mastered temp WAV, builds and writes the
        // report atomically, then installs the WAV + report (+ MP3) transactionally.
        // The completion is delivered via callAsync.
        auto workerBody = [state, destinationCopy, reportFileCopy, mp3FileCopy, tempFile,
                           tempReportFile, tempMp3File, range, mastering, mp3Options,
                           masterChain, callback, restoreMetronome]()
        {
            const auto finishOnMessageThread = [destinationCopy, callback, restoreMetronome]
                                               (bool success, const juce::String& message)
            {
                juce::MessageManager::callAsync (
                    [destinationCopy, callback, restoreMetronome, success, message]
                    {
                        // Restore before the caller's callback so the Session/UI sees
                        // the click back in its original state by the time it reacts
                        // to the export.
                        restoreMetronome();

                        if (callback)
                            callback (success, destinationCopy, message);
                    });
            };

            auto deleteTempsNow = [&tempFile, &tempReportFile, &tempMp3File]
            {
                if (tempFile->existsAsFile())
                    tempFile->deleteFile();

                if (tempReportFile->existsAsFile())
                    tempReportFile->deleteFile();

                if (tempMp3File->existsAsFile())
                    tempMp3File->deleteFile();
            };

            // Wait for the engine render to finish (the renderer ALWAYS invokes its
            // finished callback, including after a cancel).
            bool renderSuccess = false;
            juce::String renderError;

            {
                std::unique_lock<std::mutex> lock (state->mutex);
                state->cv.wait (lock, [&state] { return state->renderFinished; });
                renderSuccess = state->renderSuccess;
                renderError = state->renderError;
            }

            if (! renderSuccess)
            {
                const bool wasCancelled =
                    state->cancelRequested.load (std::memory_order_acquire)
                    || renderError == "Cancelled";

                state->stage.store (wasCancelled ? RenderStage::cancelled
                                                 : RenderStage::failed);

                // On a cancelled render the engine still holds the writer inside
                // the renderer handle; cleanup runs after `renderer.reset()` in
                // cancelAndWait()/~Handle (safe on platforms that refuse deleting an
                // open file). A normal failure has already closed its writer.
                if (! wasCancelled)
                    deleteTempsNow();

                finishOnMessageThread (false, renderError.isNotEmpty()
                                                   ? renderError
                                                   : juce::String ("The offline render failed."));
                return;
            }

            if (state->cancelRequested.load (std::memory_order_acquire))
            {
                state->stage.store (RenderStage::cancelled);
                deleteTempsNow();
                finishOnMessageThread (false, "Cancelled");
                return;
            }

            state->stage.store (RenderStage::measuring);
            state->reportProgress.store (0.0f);

            if (! tempFile->existsAsFile())
            {
                state->stage.store (RenderStage::failed);
                deleteTempsNow();
                finishOnMessageThread (false, "The render produced no file.");
                return;
            }

            Measurements measurements;

           #if RRS_STUDIO_TEST_HOOKS
            const auto forcedFailure = test_hooks::getFailure();

            if (forcedFailure.isNotEmpty())
                measurements.error = forcedFailure;
            else
           #endif
            {
                const auto outcome = measureFileControlled (
                    *tempFile, false,
                    [state] (float progress)
                    {
                        state->reportProgress.store (juce::jlimit (0.0f, 1.0f, progress));
                    },
                    [state]
                    {
                        return state->cancelRequested.load (std::memory_order_acquire);
                    });

                if (outcome.cancelled)
                {
                    state->stage.store (RenderStage::cancelled);
                    deleteTempsNow();
                    finishOnMessageThread (false, "Cancelled");
                    return;
                }

                measurements = outcome.measurements;
            }

            if (state->cancelRequested.load (std::memory_order_acquire))
            {
                state->stage.store (RenderStage::cancelled);
                deleteTempsNow();
                finishOnMessageThread (false, "Cancelled");
                return;
            }

            // MP3 companion: encoded from the SAME mastered temp WAV, after the WAV
            // measurement and BEFORE the report/install. A codec/verify failure
            // installs NOTHING (the WAV/report stay as they were).
            render_report::Mp3ReportFields mp3Report;

            if (mp3Options.enabled)
            {
                state->encodingMp3.store (true, std::memory_order_release);

                Mp3ExportResult mp3Result;
                juce::String mp3Error;

                if (! encodeFromWav (*tempFile, *tempMp3File, mp3Options.tags, mp3Result,
                                     mp3Error))
                {
                    state->encodingMp3.store (false, std::memory_order_release);
                    state->stage.store (RenderStage::failed);
                    deleteTempsNow();
                    finishOnMessageThread (false,
                                           "MP3 export failed: "
                                               + (mp3Error.isNotEmpty()
                                                      ? mp3Error
                                                      : juce::String ("unknown error")));
                    return;
                }

                state->encodingMp3.store (false, std::memory_order_release);

                if (state->cancelRequested.load (std::memory_order_acquire))
                {
                    state->stage.store (RenderStage::cancelled);
                    deleteTempsNow();
                    finishOnMessageThread (false, "Cancelled");
                    return;
                }

                mp3Report.present = true;
                mp3Report.file = mp3FileCopy.getFullPathName();
                mp3Report.bitrateKbps = mp3Result.bitrateKbps;
                mp3Report.cbr = mp3Result.cbr;
                mp3Report.sampleRate = mp3Result.sampleRate;
                mp3Report.channels = mp3Result.channels;
                mp3Report.tagVersion = mp3Result.tagVersion;
                mp3Report.sizeBytes = mp3Result.sizeBytes;
                mp3Report.durationSeconds = mp3Result.durationSeconds;
                mp3Report.measuredValid = mp3Result.measuredValid;
                mp3Report.integratedLufs = mp3Result.integratedLufs;
                mp3Report.truePeakDb = mp3Result.truePeakDb;
                mp3Report.samplePeakDb = mp3Result.samplePeakDb;
                mp3Report.measureError = mp3Result.measureError;

                // WAV is the canon: a lossy-codec true-peak overshoot is a WARNING,
                // never an error, and only when a true-peak ceiling was actually
                // active (normaliseByLUFS && limitTruePeak); a plain render or
                // ceiling-off has nothing to exceed.
                const bool ceilingActive =
                    mastering.normaliseByLUFS && mastering.limitTruePeak;
                double ceilingForEvaluation = (double) mastering.truePeakCeilingDb;
               #if RRS_STUDIO_TEST_HOOKS
                // Test-only override of the EVALUATED ceiling (the render still
                // used the real `mastering` values) for a deterministic warning.
                const auto overrideCeiling = test_hooks::getMp3CeilingOverrideDb();

                if (std::isfinite (overrideCeiling))
                    ceilingForEvaluation = overrideCeiling;
               #endif
                const auto peakStatus = evaluateMp3TruePeak (
                    (double) mp3Result.truePeakDb, ceilingForEvaluation, ceilingActive);
                mp3Report.truePeakOverCeilingDb = peakStatus.truePeakOverCeilingDb;
                mp3Report.warning = peakStatus.warning;
            }

            // FR-MST-6 report (built and written off the message thread). A failed
            // measurement still writes a complete report with ok:false,
            // measured:null and measureError — never a silently skipped report.
            render_report::ReportFields fields;
            fields.file = destinationCopy.getFullPathName();
            fields.isRegion = ! range.isFullSession();

            if (fields.isRegion)
            {
                // FR-MST-3: the report's region label is NFC, matching the file name.
                fields.regionLabel = nfc::normalize (range.label);
                fields.regionStart = range.startSeconds;
                fields.regionEnd = range.endSeconds;
            }

            fields.hasScene = range.hasScene;

            if (range.hasScene)
            {
                fields.sceneId = range.sceneMarkerId;
                fields.sceneLabel = nfc::normalize (range.sceneLabel);
            }

            fields.selectionTrackNumbers = range.selectionTrackNumbers;

            fields.measuredValid = measurements.valid;
            fields.sampleRate = measurements.sampleRate;
            fields.bitDepth = measurements.bitDepth;
            fields.durationSeconds = measurements.durationSeconds;
            fields.integratedLufs = measurements.integratedLufs;
            fields.truePeakDb = measurements.truePeakDb;
            fields.samplePeakDb = measurements.samplePeakDb;
            fields.monoSumIntegratedLufs = measurements.monoSumIntegratedLufs;
            fields.monoSumTruePeakDb = measurements.monoSumTruePeakDb;
            fields.deltaStereoMonoLu = measurements.deltaStereoMonoLu;
            fields.measureError = measurements.error;
            fields.normaliseByLUFS = mastering.normaliseByLUFS;
            fields.normaliseToLevelDb = mastering.normaliseToLevelDb;
            fields.limitTruePeak = mastering.limitTruePeak;
            fields.truePeakCeilingDb = mastering.truePeakCeilingDb;
            fields.dither = mastering.dither;
            fields.masterChain = masterChain;

            // FR-AB-3/FR-MST-6: the `ab` object only when an explicit valid
            // snapshot was passed with the range (never from global state).
            if (range.abReport.valid)
                fields.abReport = range.abReport.toReportVar();
            fields.studioVersion = RAW_RADIO_STUDIO_VERSION;
            fields.utcDate = render_report::currentUtcDate();
            fields.mp3 = mp3Report;

            const auto reportText =
                juce::JSON::toString (render_report::buildRenderReport (fields), true);

            juce::String ioError;

            // Write the report to its temp sibling FIRST (the previous destination
            // and report are still untouched if anything fails here).
            if (! render_report::writeTextToTempFile (*tempReportFile, reportText, ioError))
            {
                state->stage.store (RenderStage::failed);
                deleteTempsNow();
                finishOnMessageThread (false, ioError);
                return;
            }

            if (state->cancelRequested.load (std::memory_order_acquire))
            {
                state->stage.store (RenderStage::cancelled);
                deleteTempsNow();
                finishOnMessageThread (false, "Cancelled");
                return;
            }

            // Install the WAV + report (+ MP3) as ONE transaction: every old file
            // is backed up first, then installed; any failure rolls ALL of them
            // back (old files restored, newly installed files removed) — never a
            // new WAV paired with a stale report or an orphan MP3.
            std::vector<render_report::InstallEntry> installEntries {
                { *tempFile, destinationCopy },
                { *tempReportFile, reportFileCopy },
            };

            if (mp3Report.present)
                installEntries.push_back ({ *tempMp3File, mp3FileCopy });

            if (! render_report::installFilesAtomically (installEntries, ioError))
            {
                state->stage.store (RenderStage::failed);
                deleteTempsNow();
                finishOnMessageThread (false, ioError);
                return;
            }

            if (measurements.valid)
            {
                state->stage.store (RenderStage::done);
                state->reportProgress.store (1.0f);
                finishOnMessageThread (true, {});
            }
            else
            {
                // Explicit measurement-failure contract: the valid WAV and a report
                // with ok:false / measured:null / measureError are installed, and the
                // completion reports the failure instead of silently skipping it.
                state->stage.store (RenderStage::failed);
                finishOnMessageThread (
                    false, measurements.error.isNotEmpty()
                               ? measurements.error
                               : juce::String ("Could not measure the rendered file."));
            }
        };

        return std::shared_ptr<Handle> (
            new Handle (rendererHandle, state, tempFile, tempReportFile, tempMp3File,
                        std::move (workerBody)));
    }
}
