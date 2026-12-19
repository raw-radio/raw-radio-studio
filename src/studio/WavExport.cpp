// raw-radio-studio — WAV export (Epic 1).

#include "WavExport.h"

#include <cstdio>

#include "AudioEngine.h"
#include "BuiltinEffects.h"
#include "LoudnessMeterPlugin.h"

#ifndef RAW_RADIO_STUDIO_VERSION
 #define RAW_RADIO_STUDIO_VERSION "0.1.3-dev"
#endif

namespace rrs
{
    namespace te = tracktion;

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

    WavExport::Measurements WavExport::measureFile (const juce::File& file)
    {
        Measurements result;

        if (! file.existsAsFile())
        {
            result.error = "File does not exist: " + file.getFullPathName();
            return result;
        }

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (file), true));

        if (reader == nullptr || reader->lengthInSamples <= 0 || reader->sampleRate <= 0.0)
        {
            result.error = "Could not read the WAV file: " + file.getFullPathName();
            return result;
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

        te::LoudnessMeter meter;
        meter.prepare (reader->sampleRate, channels, blockSize);

        juce::AudioBuffer<float> buffer (channels, blockSize);

        for (juce::int64 position = 0; position < reader->lengthInSamples;)
        {
            const auto samples = (int) juce::jmin ((juce::int64) blockSize,
                                                   reader->lengthInSamples - position);
            reader->read (&buffer, 0, samples, position, true, channels > 1);
            meter.process (buffer.getArrayOfReadPointers(), channels, samples);
            position += samples;
        }

        meter.flush();

        const auto readings = meter.getReadings();

        result.integratedLufs = readings.integratedLufs;
        result.truePeakDb = readings.truePeakDb;
        result.samplePeakDb = readings.samplePeakDb;
        result.loudnessRangeLu = readings.loudnessRangeLu;
        result.valid = true;
        return result;
    }

    namespace
    {
        /** Atomically replaces `destination` with the finished render temp file
            (same directory -> POSIX rename is atomic; the old destination is never
            appended to or truncated in place). */
        bool replaceFileAtomically (const juce::File& source, const juce::File& destination)
        {
            if (! source.existsAsFile())
                return false;

           #if JUCE_MAC || JUCE_LINUX || JUCE_ANDROID
            return std::rename (source.getFullPathName().toRawUTF8(),
                                destination.getFullPathName().toRawUTF8())
                   == 0;
           #else
            if (destination.existsAsFile() && ! destination.deleteFile())
                return false;

            return source.moveFileTo (destination);
           #endif
        }

        /** FR-MST-6: the render report next to the WAV. Pure bookkeeping - the numbers
            are the ENGINE's readings; the chain is what was in the master list. */
        void writeRenderReport (const juce::File& wavFile, const WavExportRange& range,
                                const WavExportMastering& mastering,
                                const juce::Array<juce::var>& masterChain)
        {
            const auto measurements = WavExport::measureFile (wavFile);

            if (! measurements.valid)
                return;

            juce::DynamicObject::Ptr root (new juce::DynamicObject());
            root->setProperty ("file", wavFile.getFullPathName());
            root->setProperty ("scope", range.isFullSession() ? "session" : "region");

            if (! range.isFullSession())
            {
                juce::DynamicObject::Ptr region (new juce::DynamicObject());
                region->setProperty ("label", range.label);
                region->setProperty ("start", range.startSeconds);
                region->setProperty ("end", range.endSeconds);
                root->setProperty ("region", juce::var (region.get()));
            }

            if (range.hasScene)
            {
                juce::DynamicObject::Ptr scene (new juce::DynamicObject());
                scene->setProperty ("id", range.sceneMarkerId);
                scene->setProperty ("label", range.sceneLabel);
                root->setProperty ("scene", juce::var (scene.get()));
            }

            root->setProperty ("sampleRate", measurements.sampleRate);
            root->setProperty ("bitDepth", measurements.bitDepth);
            root->setProperty ("durationSeconds", measurements.durationSeconds);

            juce::DynamicObject::Ptr measured (new juce::DynamicObject());
            measured->setProperty ("integratedLufs", measurements.integratedLufs);
            measured->setProperty ("truePeakDb", measurements.truePeakDb);
            measured->setProperty ("samplePeakDb", measurements.samplePeakDb);
            root->setProperty ("measured", juce::var (measured.get()));

            juce::DynamicObject::Ptr targets (new juce::DynamicObject());
            targets->setProperty ("normaliseByLUFS", mastering.normaliseByLUFS);
            targets->setProperty ("normaliseToLevelDb", mastering.normaliseToLevelDb);
            targets->setProperty ("limitTruePeak", mastering.limitTruePeak);
            targets->setProperty ("truePeakCeilingDb", mastering.truePeakCeilingDb);
            targets->setProperty ("dither", mastering.dither);
            root->setProperty ("targets", juce::var (targets.get()));

            root->setProperty ("masterChain", juce::var (masterChain));
            root->setProperty ("studioVersion", RAW_RADIO_STUDIO_VERSION);

            // Real UTC ("...Z"): `toISO8601` would format LOCAL time with a UTC label.
            const auto now = juce::Time::getCurrentTime();
            const juce::Time shifted (now.toMilliseconds()
                                      - juce::int64 (now.getUTCOffsetSeconds()) * 1000);
            root->setProperty ("utcDate", shifted.formatted ("%Y-%m-%dT%H:%M:%SZ"));

            WavExport::reportFileFor (wavFile)
                .replaceWithText (juce::JSON::toString (juce::var (root.get()), true));
        }
    }

    std::shared_ptr<WavExport::Handle>
        WavExport::start (te::Edit& edit, const juce::File& destination, CompletionCallback callback,
                          bool suppressMetronome, RenderRange range, Mastering mastering)
    {
        // Liveness token shared with every deferred completion path. The returned
        // Handle owns it; cancelling the handle (explicitly or from its destructor)
        // clears it, so a queued metronome restore can never fire after the owning
        // component has been torn down and re-enable/disable the click out of turn.
        auto alive = std::make_shared<std::atomic<bool>> (true);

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

        const auto restoreMetronome = [clickState, metronomeWasEnabled, suppressMetronome, alive]
        {
            // Skip once the export handle is gone: a later teardown pass owns the
            // click state from that point on and must not be overwritten by this
            // stale deferred restore.
            if (suppressMetronome && alive != nullptr && alive->load (std::memory_order_acquire))
                clickState->setProperty (te::IDs::active, metronomeWasEnabled, nullptr);
        };

        // P1-1: render into a sibling `.part-<uuid>` file and atomically replace the
        // destination on success. JUCE's FileOutputStream opens an existing file
        // O_RDWR at EOF (no O_TRUNC), so rendering directly into a non-empty WAV used
        // to append a SECOND RIFF header. A failed/cancelled render deletes the temp
        // and leaves the previous destination untouched.
        const juce::File tempDestination =
            destination.getSiblingFile (destination.getFileName() + ".part-"
                                        + juce::Uuid().toString());
        auto tempFile = std::make_shared<juce::File> (tempDestination);

        const auto fail = [callback, destination, restoreMetronome, alive, tempFile]
                          (const juce::String& message)
        {
            if (tempFile->existsAsFile())
                tempFile->deleteFile();

            juce::MessageManager::callAsync ([callback, destination, message, restoreMetronome]
                                             {
                                                 restoreMetronome();

                                                 if (callback)
                                                     callback (false, destination, message);
                                             });

            // Still hand back a Handle so the caller can invalidate the queued
            // restore by destroying/cancelling it during teardown.
            return std::make_shared<Handle> (nullptr, alive, tempFile);
        };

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

        // FR-MST-1/2/4/5: the innovations engine's mastering pass, nothing of our own
        // (NG9). The values are recorded verbatim in the render report, so a file can
        // always say what it was asked for.
        params.shouldNormaliseByLUFS = mastering.normaliseByLUFS;
        params.normaliseToLevelDb    = mastering.normaliseToLevelDb;
        params.limitTruePeak         = mastering.limitTruePeak;
        params.truePeakCeilingDb     = mastering.truePeakCeilingDb;
        params.ditheringEnabled      = mastering.dither;

        // The master chain as it stands NOW (a deferred completion must not touch the
        // Edit): the monitor-only limiter and the level meter do not shape audio and
        // are left out of the report's chain.
        juce::Array<juce::var> masterChain;

        for (auto* plugin : edit.getMasterPluginList().getPlugins())
        {
            if (plugin == nullptr)
                continue;

            const auto type = plugin->getPluginType();

            if (type == "rrsMonitorLimiter" || type == rrs::LoudnessMeterPlugin::xmlTypeName
                || type == te::LevelMeterPlugin::xmlTypeName)
                continue;

            juce::DynamicObject::Ptr entry (new juce::DynamicObject());
            entry->setProperty ("name", plugin->getName());

            juce::String vendor;

            if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin))
                vendor = external->desc.manufacturerName;

            entry->setProperty ("vendor", vendor);

            if (rrs::builtin::findByXmlTypeName (type) != nullptr)
                entry->setProperty ("builtin", true);

            masterChain.add (juce::var (entry.get()));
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

        const auto rendererHandle = te::EditRenderer::render (
            params,
            [callback, destination, tempDestination, restoreMetronome, range, mastering,
             masterChain]
            (tl::expected<juce::File, std::string> result)
            {
                bool success = result.has_value();
                juce::String error;

                if (success)
                {
                    if (! tempDestination.existsAsFile())
                    {
                        success = false;
                        error = "The render produced no file.";
                    }
                    else if (! replaceFileAtomically (tempDestination, destination))
                    {
                        success = false;
                        error = "Could not replace the destination file:\n"
                                + destination.getFullPathName();
                    }
                }
                else
                {
                    error = juce::String (result.error());
                }

                if (! success && tempDestination.existsAsFile())
                    tempDestination.deleteFile();

                juce::MessageManager::callAsync ([callback, success, destination, error,
                                                  restoreMetronome, range, mastering,
                                                  masterChain]
                                                 {
                                                     // Restore before the caller's callback so the
                                                     // Session/UI sees the click back in its original
                                                     // state by the time it reacts to the export.
                                                     restoreMetronome();

                                                     // FR-MST-6: the report belongs to a SUCCESSFUL
                                                     // render (a failed one has no audio to measure).
                                                     if (success)
                                                         writeRenderReport (destination, range,
                                                                            mastering, masterChain);

                                                     if (callback)
                                                         callback (success, destination, error);
                                                 });
            });

        if (rendererHandle == nullptr)
            return fail ("Could not start the render. The session may be empty.");

        return std::make_shared<Handle> (rendererHandle, alive, tempFile);
    }
}
