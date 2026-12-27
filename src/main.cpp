// raw-radio-studio - Epic 1 application entry point.
//
// Opens the tracking-first session window (device panel, transport, input meter,
// single stereo track, WAV export). `raw-radio-studio --version` prints the
// banner and exits without creating a window (used by the CI smoke test).

#include <JuceHeader.h>

#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <atomic>
#include <iostream>
#include <map>
#include <memory>
#include <utility>
#include <vector>

#include "studio/AudioEngine.h"
#include "studio/MixRecipe.h"
#include "studio/MixRecipeApply.h"
#include "studio/ExportCli.h"
#include "studio/ExportSelection.h"
#include "studio/ExportSettings.h"
#include "studio/UnicodeNfc.h"
#include "studio/MentorContext.h"
#include "studio/MentorContextExport.h"
#include "studio/MultitrackExport.h"
#include "studio/PluginHost.h"
#include "studio/TimeStretch.h"
#include "studio/RegionExport.h"
#include "studio/StemsExport.h"
#include "studio/Session.h"
#include "ui/TimelineViewState.h"
#include "studio/WavExport.h"
#include "ui/BrandFonts.h"
#include "ui/BrandLookAndFeel.h"
#include "ui/MainComponent.h"

#ifndef RAW_RADIO_STUDIO_VERSION
 #define RAW_RADIO_STUDIO_VERSION "0.1.7-dev"
#endif

#ifndef RAW_RADIO_STUDIO_TRACKTION_VERSION
 #define RAW_RADIO_STUDIO_TRACKTION_VERSION "unknown"
#endif

namespace
{
    // Version banner. The Tracktion version comes from the pinned module's
    // VERSION.md (set in CMake) because upstream's runtime
    // Engine::getVersion() string is stale.
    juce::String versionBanner()
    {
        juce::String banner;
        banner << "raw-radio-studio " << RAW_RADIO_STUDIO_VERSION
               << "  (JUCE " << JUCE_MAJOR_VERSION << '.' << JUCE_MINOR_VERSION
               << '.' << JUCE_BUILDNUMBER
               << ", Tracktion Engine " << RAW_RADIO_STUDIO_TRACKTION_VERSION << ')';
        return banner;
    }

    // =========================================================================
    // DIAGNOSTIC HOOKS - headless hardware self-test (NOT a user-facing feature)
    //
    // These paths exist purely to exercise the real capture pipeline on a
    // developer/QA machine:
    //   * `--list-devices`                    enumerate the audio backends and
    //                                         their input/output device names,
    //                                         plus the MIDI input/output devices;
    //   * `--selftest-record <s> <out.wav>`   capture <s> seconds from the
    //                                         selected input and write a WAV;
    //   * `--selftest-multitrack <s> <out>`   same, plus one mono WAV per input
    //                                         channel + per-channel stats (the
    //                                         4-in Epic 2 hardware acceptance);
    //   * `--selftest-time-stretch <s>`       synthesise a sine and time-stretch
    //                                         it to <s> seconds (Epic 4 FR-ED-5).
    //   * `--selftest-midi [<out.wav>]`        inject MIDI notes into a clip,
    //                                         render it through a built-in
    //                                         stand-in instrument and report the
    //                                         measured level (Epic 5 FR-MIDI-3).
    //   * `--selftest-concert-session <dir>`   write a complete cm-compatible
    //                                         recording session (record.json v3,
    //                                         journal.jsonl, audiofiles/NN_role.wav)
    //                                         from synthetic audio - no hardware
    //                                         (Epic 9 R2-A1 format acceptance).
    //   * `--record-session <dir>`             record a cm-compatible session with
    //                                         the real input device and stop after
    //                                         `--seconds` (Epic 9 R2-A1 hardware
    //                                         acceptance).
    //   * `--open-project <dir> [--verify] [--add-marker <s>]... [--add-region <a:b>]...`
    //                                         open a cm session/recording headlessly;
    //                                         `--verify` is read-only and prints a
    //                                         JSON report (exit 0/1), while the
    //                                         authoring flags add markers/regions
    //                                         through the Session API (C3; never with
    //                                         `--verify`, that is exit 2).
    //     `--list-plugins`                    scan and print the plugin identity list
    //                                         (`<vendor> | <name> | <format>`, sorted)
    //                                         so a mix recipe can be authored by hand;
    //                                         no session is needed.
    //     `--measure <file.wav>`              stream a WAV through the engine's loudness
    //                                         meter and print the readings as JSON
    //                                         (includes the additive mono-fold fields
    //                                         monoSumIntegratedLufs / monoSumTruePeakDb /
    //                                         deltaStereoMonoLu, FR-MM-17).
    //     `--apply-mix <file.json>`           with `--open-project`: apply a v1..v5
    //                                         mix recipe (faders, pans, mute/solo, cue
    //                                         buses + sends, plugin inserts, master
    //                                         gain, automation, plugin automation) through the Session API; prints
    //                                         `mix applied: N tracks, M buses, ...`
    //                                         (exit 1 on a refusal, 2 on a bad JSON).
    //     `--export-session <file.wav> [--normalise-lufs <x>] [--true-peak <x>] [--plain-render]`
    //                                         with `--open-project`: render the whole
    //                                         session (mastering defaults -13.5 LUFS /
    //                                         -1.0 dBTP; `--plain-render` = old render);
    //                                         the same options apply to `--export-regions`.
    //     `--export-regions [<dir>]`          with `--open-project`: render every
    //                                         MARKED region to a 24-bit WAV in <dir>
    //                                         (default `<root>/studio/Renders`), one
    //                                         `exported: n/N <path> <s>s` line each,
    //                                         then `regions exported: N` (exit 1 if a
    //                                         region failed; never with `--verify`).
    //     `--export-context [<file>]`         with `--open-project`: export the read-only
    //                                         mentor context JSON (R7-1, FR-MM-16) to
    //                                         <file> (default `<root>/studio/mentor/context.json`,
    //                                         refused inside `raw/`/`audiofiles/`/`record.json`);
    //                                         standalone (refused with --verify/--apply-mix/
    //                                         authoring/render/early headless flags), never
    //                                         mutates the session or `raw/`.
    //
    // They deliberately reuse `rrs::AudioEngine` (the same Tracktion
    // Engine + DeviceManager path the GUI uses), so a green self-test means the
    // real capture path works. They are handled in `main()` before JUCE's
    // single-instance gate, mirroring `--version`.
    // =========================================================================

    // Audio-thread capture sink for `--selftest-record` / `--selftest-multitrack`.
    // All storage is pre-allocated before the callback is registered, so the
    // callback itself performs no allocation/locking/I/O.
    constexpr int maxCaptureChannels = 32;

    class CaptureCallback final : public juce::AudioIODeviceCallback
    {
    public:
        void audioDeviceAboutToStart (juce::AudioIODevice* device) override
        {
            const auto channels = juce::jmax (1, device->getActiveInputChannels().countNumberOfSetBits());
            numChannels = channels;

            // Normally already sized by the caller; only (re)allocate if needed.
            if (captureBuffer.getNumChannels() != channels
                || captureBuffer.getNumSamples() < totalFrames)
            {
                captureBuffer.setSize (channels, totalFrames, false, true, false);
            }

            captureBuffer.clear();
        }

        void audioDeviceStopped() override {}

        void audioDeviceIOCallbackWithContext (const float* const* inputChannelData,
                                               int numInputChannels,
                                               float* const* /*outputChannelData*/,
                                               int /*numOutputChannels*/,
                                               int numSamples,
                                               const juce::AudioIODeviceCallbackContext& /*context*/) override
        {
            if (finished.load())
                return;

            const auto remaining = totalFrames - written;

            if (remaining <= 0)
            {
                finished.store (true);
                return;
            }

            const auto n = juce::jmin (numSamples, remaining);

            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* dst = captureBuffer.getWritePointer (ch) + written;
                const auto* src = ch < numInputChannels ? inputChannelData[ch] : nullptr;
                const auto statChannel = juce::jmin (ch, maxCaptureChannels - 1);

                for (int i = 0; i < n; ++i)
                {
                    const auto sample = src != nullptr ? src[i] : 0.0f;
                    dst[i] = sample;

                    const auto magnitude = std::abs (sample);
                    peak = juce::jmax (peak, magnitude);
                    sumOfSquares += static_cast<double> (sample) * static_cast<double> (sample);
                    ++sampleCount;

                    channelPeak[statChannel] = juce::jmax (channelPeak[statChannel], magnitude);
                    channelSumSquares[statChannel] += static_cast<double> (sample) * static_cast<double> (sample);
                    ++channelSamples[statChannel];
                }
            }

            written += n;

            if (written >= totalFrames)
                finished.store (true);
        }

        juce::AudioBuffer<float> captureBuffer;

        int numChannels = 0;
        int totalFrames = 0;

        // Written on the audio thread, read only after the callback is removed.
        int written = 0;
        float peak = 0.0f;
        double sumOfSquares = 0.0;
        juce::int64 sampleCount = 0;

        // Per-channel stats, so a multichannel interface can be verified input by
        // input (the 4-in Epic 2 acceptance). Fixed storage - no allocation in
        // the callback.
        float channelPeak[maxCaptureChannels] {};
        double channelSumSquares[maxCaptureChannels] {};
        juce::int64 channelSamples[maxCaptureChannels] {};

        std::atomic<bool> finished { false };
    };

    void printAvailableInputDevices (const rrs::AudioEngine& audio)
    {
        const auto names = audio.getInputDeviceNames();

        if (names.isEmpty())
        {
            std::cout << "  (no input devices found)" << std::endl;
            return;
        }

        for (auto& name : names)
            std::cout << "    - \"" << name << "\"" << std::endl;
    }

    // `--list-devices`: print every audio backend and its input/output names.
    int runListDevices()
    {
        const juce::ScopedJuceInitialiser_GUI juceInit;
        rrs::AudioEngine audio;

        auto& dm = audio.deviceManager().deviceManager;

        std::cout << "raw-radio-studio device enumeration\n";
        std::cout << "Current backend: " << audio.getCurrentDeviceTypeName() << "\n";
        std::cout << "Current input:  \""
                  << (audio.getCurrentInputDeviceName().isNotEmpty() ? audio.getCurrentInputDeviceName()
                                                                     : juce::String ("none"))
                  << "\"\n";
        std::cout << "Current output: \""
                  << (audio.getCurrentOutputDeviceName().isNotEmpty() ? audio.getCurrentOutputDeviceName()
                                                                      : juce::String ("none"))
                  << "\"\n";

        for (auto* type : dm.getAvailableDeviceTypes())
        {
            if (type == nullptr)
                continue;

            type->scanForDevices();

            const bool current = type->getTypeName() == audio.getCurrentDeviceTypeName();
            std::cout << (current ? "* " : "  ")
                      << "[" << type->getTypeName() << "]\n";

            const auto inputs = type->getDeviceNames (true);
            const auto outputs = type->getDeviceNames (false);

            std::cout << "    inputs:\n";

            if (inputs.isEmpty())
                std::cout << "      (none)\n";

            for (auto& name : inputs)
                std::cout << "      - \"" << name << "\"\n";

            std::cout << "    outputs:\n";

            if (outputs.isEmpty())
                std::cout << "      (none)\n";

            for (auto& name : outputs)
                std::cout << "      - \"" << name << "\"\n";
        }

        // MIDI devices (Epic 5). Enumerated from the engine's DeviceManager, the
        // same source the "MIDI in" selector and the MIDI routing use, so the
        // list matches what the app can actually route.
        auto& tracktionDm = audio.deviceManager();

        std::cout << "MIDI inputs:\n";

        const auto midiIns = tracktionDm.getMidiInDevices();

        if (midiIns.empty())
            std::cout << "  (none)\n";

        for (auto& device : midiIns)
            if (device != nullptr)
                std::cout << "  - \"" << device->getName() << "\"\n";

        std::cout << "MIDI outputs:\n";

        const auto numMidiOuts = tracktionDm.getNumMidiOutDevices();

        if (numMidiOuts == 0)
            std::cout << "  (none)\n";

        for (int i = 0; i < numMidiOuts; ++i)
            if (auto* device = tracktionDm.getMidiOutDevice (i))
                std::cout << "  - \"" << device->getName() << "\"\n";

        return 0;
    }

    float linearToDb (float linear)
    {
        return linear > 0.0f ? juce::Decibels::gainToDecibels (linear) : -1000.0f;
    }

    // `--selftest-record <seconds> <out.wav> [--device "<name substring>"]`:
    // open the input, capture synchronously, write a 24-bit WAV, print stats.
    // `--selftest-multitrack` reuses the same capture and additionally writes one
    // mono 24-bit WAV per active input channel (`<out>_chN.wav`) and prints
    // per-channel peak/RMS, so a multichannel interface can be verified input by
    // input (the 4-in Epic 2 acceptance).
    int runSelfTestRecord (const juce::String& secondsText,
                           const juce::String& outputPath,
                           const juce::String& deviceSubstring,
                           bool multitrack)
    {
        const auto seconds = secondsText.getDoubleValue();

        if (seconds <= 0.0 || seconds > 3600.0 || outputPath.isEmpty())
        {
            std::cerr << "error: usage: --selftest-record <seconds> <out.wav> "
                         "[--device \"<name substring>\"]\n";
            return 2;
        }

        const auto outputFile = juce::File::getCurrentWorkingDirectory().getChildFile (outputPath);

        const juce::ScopedJuceInitialiser_GUI juceInit;
        rrs::AudioEngine audio;
        auto& dm = audio.deviceManager().deviceManager;

        // --- Select the input device (no silent fallback) --------------------
        juce::String deviceName;

        if (deviceSubstring.isNotEmpty())
        {
            for (auto& name : audio.getInputDeviceNames())
                if (name.containsIgnoreCase (deviceSubstring))
                {
                    deviceName = name;
                    break;
                }

            if (deviceName.isEmpty())
            {
                std::cerr << "error: no input device matching \"" << deviceSubstring << "\".\n"
                          << "Available input devices:\n";
                printAvailableInputDevices (audio);
                return 3;
            }
        }
        else
        {
            // Default to the *input* device currently in use - never the opened
            // device's name, which on CoreAudio is the output device and would
            // fail to open as an input.
            deviceName = audio.getCurrentInputDeviceName();

            if (deviceName.isEmpty())
            {
                std::cerr << "error: no default input device is available.\n"
                          << "Available input devices:\n";
                printAvailableInputDevices (audio);
                return 3;
            }
        }

        if (auto error = audio.applyInputDeviceSetup (deviceName); error.isNotEmpty())
        {
            std::cerr << "error: could not open input device \"" << deviceName << "\":\n"
                      << error << std::endl;
            return 4;
        }

        auto* device = dm.getCurrentAudioDevice();

        if (device == nullptr || ! device->isOpen())
        {
            // Last resort: ask JUCE to (re)open a default input+output pair.
            const auto initError = dm.initialiseWithDefaultDevices (2, 0);
            device = dm.getCurrentAudioDevice();

            if (device == nullptr || ! device->isOpen())
            {
                std::cerr << "error: could not open an input device"
                          << (initError.isNotEmpty() ? (": " + initError) : juce::String())
                          << std::endl;
                return 4;
            }
        }

        const auto sampleRate = device->getCurrentSampleRate();
        const auto bufferSize = device->getCurrentBufferSizeSamples();

        if (sampleRate <= 0.0)
        {
            std::cerr << "error: the open device reports an invalid sample rate ("
                      << sampleRate << ")." << std::endl;
            return 4;
        }

        const auto channels = juce::jmax (1, device->getActiveInputChannels().countNumberOfSetBits());
        const auto totalFrames = (int) std::llround (seconds * sampleRate);

        CaptureCallback capture;
        capture.numChannels = channels;
        capture.totalFrames = totalFrames;
        capture.captureBuffer.setSize (channels, totalFrames, false, true, false);
        capture.captureBuffer.clear();

        std::cout << "Recording " << seconds << " s from input \""
                  << (audio.getCurrentInputDeviceName().isNotEmpty() ? audio.getCurrentInputDeviceName()
                                                                     : device->getName())
                  << "\" (output \""
                  << (audio.getCurrentOutputDeviceName().isNotEmpty() ? audio.getCurrentOutputDeviceName()
                                                                      : juce::String ("none"))
                  << "\", " << (int) sampleRate << " Hz, " << channels << " ch, buffer "
                  << bufferSize << ")..." << std::endl;

        dm.addAudioCallback (&capture);

        // Real-time wait with a bounded grace period so a stalled device cannot
        // hang the CLI forever.
        const auto deadlineMs = juce::Time::getMillisecondCounterHiRes() + (seconds + 5.0) * 1000.0;

        while (! capture.finished.load()
               && juce::Time::getMillisecondCounterHiRes() < deadlineMs)
            juce::Thread::sleep (20);

        dm.removeAudioCallback (&capture);

        const auto capturedFrames = capture.written;

        if (capturedFrames <= 0)
        {
            std::cerr << "error: the device delivered no audio frames. On macOS this is "
                         "usually a microphone (TCC) permission denial - grant mic access "
                         "to raw-radio-studio in System Settings > Privacy & Security > "
                         "Microphone, or run from a terminal that has permission."
                      << std::endl;
            return 5;
        }

        // --- Write the 24-bit WAV --------------------------------------------
        outputFile.getParentDirectory().createDirectory();
        outputFile.deleteFile();

        auto fileStream = outputFile.createOutputStream();

        if (fileStream == nullptr || fileStream->failedToOpen())
        {
            std::cerr << "error: could not create the output file: "
                      << outputFile.getFullPathName() << std::endl;
            return 6;
        }

        juce::WavAudioFormat wavFormat;
        std::unique_ptr<juce::OutputStream> stream = std::move (fileStream);

        // The writer takes ownership of `stream` on success (it is left null).
        auto writer = wavFormat.createWriterFor (
            stream,
            juce::AudioFormatWriterOptions{}
                .withSampleRate (sampleRate)
                .withNumChannels (channels)
                .withBitsPerSample (24));

        if (writer == nullptr)
        {
            std::cerr << "error: could not create a 24-bit WAV writer for "
                      << outputFile.getFullPathName() << std::endl;
            return 6;
        }

        writer->writeFromAudioSampleBuffer (capture.captureBuffer, 0, capturedFrames);
        writer->flush();
        writer.reset(); // finalises the file

        const auto rms = capture.sampleCount > 0
                             ? std::sqrt (capture.sumOfSquares / (double) capture.sampleCount)
                             : 0.0;

        std::cout << "Self-test recording complete\n"
                  << "  input:            " << (audio.getCurrentInputDeviceName().isNotEmpty() ? audio.getCurrentInputDeviceName() : device->getName()) << "\n"
                  << "  output:           " << (audio.getCurrentOutputDeviceName().isNotEmpty() ? audio.getCurrentOutputDeviceName() : juce::String ("none")) << "\n"
                  << "  sample rate:      " << (int) sampleRate << " Hz\n"
                  << "  buffer size:      " << bufferSize << " samples\n"
                  << "  channels:         " << channels << "\n"
                  << "  recorded frames:  " << capturedFrames
                  << " (" << juce::String (capturedFrames / sampleRate, 3) << " s)\n"
                  << "  peak:             " << juce::String (linearToDb (capture.peak), 2)
                  << " dBFS (linear " << juce::String (capture.peak, 6) << ")\n"
                  << "  RMS:              " << juce::String (linearToDb ((float) rms), 2)
                  << " dBFS (linear " << juce::String (rms, 6) << ")\n"
                  << "  output file:      " << outputFile.getFullPathName() << std::endl;

        if (multitrack)
        {
            std::cout << "Per-input channels (one mono 24-bit WAV each):\n";

            const auto base = outputFile.getFileNameWithoutExtension();
            const auto dir = outputFile.getParentDirectory();

            for (int ch = 0; ch < channels && ch < maxCaptureChannels; ++ch)
            {
                const auto channelRms = capture.channelSamples[ch] > 0
                                            ? std::sqrt (capture.channelSumSquares[ch]
                                                         / (double) capture.channelSamples[ch])
                                            : 0.0;

                const auto channelFile = dir.getChildFile (base + "_ch" + juce::String (ch + 1) + ".wav");
                channelFile.deleteFile();

                juce::AudioBuffer<float> mono (1, capturedFrames);
                mono.copyFrom (0, 0, capture.captureBuffer, ch, 0, capturedFrames);

                auto channelStream = channelFile.createOutputStream();
                std::unique_ptr<juce::OutputStream> outStream = std::move (channelStream);

                auto channelWriter = wavFormat.createWriterFor (
                    outStream,
                    juce::AudioFormatWriterOptions{}
                        .withSampleRate (sampleRate)
                        .withNumChannels (1)
                        .withBitsPerSample (24));

                if (channelWriter != nullptr)
                {
                    channelWriter->writeFromAudioSampleBuffer (mono, 0, capturedFrames);
                    channelWriter->flush();
                    channelWriter.reset();
                }

                std::cout << "  ch " << (ch + 1) << ": peak "
                          << juce::String (linearToDb (capture.channelPeak[ch]), 2) << " dBFS, RMS "
                          << juce::String (linearToDb ((float) channelRms), 2) << " dBFS -> "
                          << channelFile.getFileName() << std::endl;
            }

            if (channels > 1)
                std::cout << "  (verify each input separately; the 4-in Epic 2 acceptance "
                             "expects four non-silent channels)\n";
        }

        return 0;
    }

    // `--selftest-plugin-scan [--rescan]`: run a real out-of-process plugin scan
    // and print the hosted formats + number of plugins found. This is the
    // headless diagnostic for Epic 3 plugin hosting (FR-MIX-4/7); it opens no
    // window and needs no audio device.
    int runSelfTestPluginScan (bool rescan)
    {
        const juce::ScopedJuceInitialiser_GUI juceInit;
        rrs::AudioEngine audio (false);
        rrs::PluginHost host (audio.engine());

        std::cout << "raw-radio-studio plugin scan self-test\n"
                  << "  hosted formats:            "
                  << host.getHostedFormatNames().joinIntoString (", ") << "\n"
                  << "  out-of-process scanning:   "
                  << (host.usesOutOfProcessScanning() ? "yes" : "no") << "\n"
                  << "  known before scan:         " << host.getNumKnownPlugins() << "\n"
                  << "  scanning" << (rescan ? " (rescan all)" : "") << "...\n";

        std::atomic<bool> done { false };
        int found = 0;

        host.startScan (rescan, [&done, &found] (int numFound, juce::String)
                        {
                            found = numFound;
                            done.store (true);
                        });

        const auto deadline = juce::Time::getMillisecondCounterHiRes() + 120000.0;

        while (! done.load() && juce::Time::getMillisecondCounterHiRes() < deadline)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

        std::cout << "  newly found:               " << found << "\n"
                  << "  known after scan:          " << host.getNumKnownPlugins() << std::endl;

        return 0;
    }

    // `--selftest-time-stretch <seconds>`: synthesise a 1 s / 440 Hz stereo sine,
    // stretch it to the requested duration with the pinned MIT library and print
    // the measured result. Headless, no device, no window - the FR-ED-5 smoke path.
    int runSelfTestTimeStretch (const juce::String& targetText)
    {
        const auto targetSeconds = targetText.getDoubleValue();

        if (targetSeconds <= 0.0)
        {
            std::cerr << "error: usage: --selftest-time-stretch <seconds>\n";
            return 2;
        }

        constexpr double sampleRate = 48000.0;
        constexpr double frequency = 440.0;
        const auto inputLength = (int) sampleRate; // 1 s source

        juce::AudioBuffer<float> input (2, inputLength);

        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < inputLength; ++i)
                input.setSample (ch, i,
                                 0.5f * (float) std::sin (2.0 * juce::MathConstants<double>::pi
                                                          * frequency * (double) i / sampleRate));

        const auto result = rrs::TimeStretch::stretchToDuration (input, sampleRate, targetSeconds);

        if (! result.ok)
        {
            std::cerr << "error: time-stretch failed: " << result.error << std::endl;
            return 1;
        }

        std::cout << "raw-radio-studio time-stretch self-test\n"
                  << "  source:           1.000 s @ " << sampleRate << " Hz, 440 Hz sine\n"
                  << "  requested:        " << juce::String (targetSeconds, 3) << " s\n"
                  << "  rendered samples: " << result.audio.getNumSamples() << "\n"
                  << "  rendered:         " << juce::String (result.getDurationSeconds(), 3) << " s\n"
                  << "  RMS:              "
                  << juce::String (result.audio.getRMSLevel (0, 0, result.audio.getNumSamples()), 4)
                  << std::endl;

        return 0;
    }

    // `--selftest-midi [<out.wav>]`: Epic 5 headless smoke path. Builds a MIDI
    // clip (notes injected through the piano-roll/Session API), hosts Tracktion's
    // built-in `4osc` synth as the deterministic stand-in instrument (no VST3
    // required), renders the session offline and reports the measured peak/RMS.
    // A silent render fails. Enumerates MIDI inputs too. No window, no device.
    int runSelfTestMidi (const juce::String& outputPath)
    {
        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                             .getChildFile ("raw-radio-studio-selftest-midi");
        dir.createDirectory();

        const auto dest = outputPath.isEmpty()
                              ? dir.getChildFile ("selftest-midi.wav")
                              : juce::File::getCurrentWorkingDirectory().getChildFile (outputPath);

        const juce::ScopedJuceInitialiser_GUI juceInit;
        rrs::AudioEngine audio (false);
        rrs::Session session (audio);

        if (! session.createNew (dir.getChildFile ("selftest-midi.tracktionedit")))
        {
            std::cerr << "error: could not create a session: " << session.getLastError() << std::endl;
            return 1;
        }

        const auto midiTrack = session.addMidiTrack ("Self-test Synth");

        if (midiTrack < 0 || ! session.insertBuiltInInstrument (midiTrack, "4osc"))
        {
            std::cerr << "error: could not host the stand-in instrument: "
                      << session.getLastError() << std::endl;
            return 1;
        }

        const auto clipIndex = session.createMidiClip (midiTrack, 0.0, 1.5);
        session.addMidiNote (midiTrack, clipIndex, 60, 0.0, 0.5, 127);  // C4
        session.addMidiNote (midiTrack, clipIndex, 64, 0.5, 0.5, 127);  // E4
        session.addMidiNote (midiTrack, clipIndex, 67, 1.0, 0.5, 127);  // G4

        const auto notes = session.getMidiNotes (midiTrack, clipIndex);

        std::cout << "raw-radio-studio MIDI self-test\n"
                  << "  MIDI track index:   " << midiTrack << "\n"
                  << "  instrument:         4osc (built-in stand-in)\n"
                  << "  MIDI clip notes:    " << (int) notes.size() << "\n"
                  << "  MIDI inputs:        " << session.getNumMidiInputDevices()
                  << " [" << session.getMidiInputDeviceNames().joinIntoString (", ") << "]\n";

        std::atomic<bool> finished { false };
        bool succeeded = false;
        juce::String error;

        // Diagnostic self-test: WAV only (no MP3 companion beside the probe file).
        auto handle = rrs::WavExport::start (*session.getEdit(), dest,
                                             [&] (bool success, juce::File, juce::String message)
                                             {
                                                 succeeded = success;
                                                 error = message;
                                                 finished.store (true);
                                             },
                                             true, {}, rrs::WavExportMastering {},
                                             rrs::Mp3ExportOptions { false, {} });

        if (handle == nullptr)
        {
            std::cerr << "error: could not start the offline render." << std::endl;
            return 1;
        }

        const auto deadline = juce::Time::getMillisecondCounterHiRes() + 60000.0;

        while (! finished.load() && juce::Time::getMillisecondCounterHiRes() < deadline)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

        handle.reset();

        if (! finished.load() || ! succeeded)
        {
            std::cerr << "error: render failed: " << error << std::endl;
            return 1;
        }

        // Measure the rendered WAV (peak + RMS across channels).
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (dest), true));

        if (reader == nullptr || reader->lengthInSamples <= 0)
        {
            std::cerr << "error: could not read the rendered file: "
                      << dest.getFullPathName() << std::endl;
            return 1;
        }

        juce::AudioBuffer<float> buffer ((int) reader->numChannels, (int) reader->lengthInSamples);
        reader->read (&buffer, 0, (int) reader->lengthInSamples, 0, true, true);

        const auto peak = buffer.getMagnitude (0, buffer.getNumSamples());
        const auto rms = buffer.getRMSLevel (0, 0, buffer.getNumSamples());

        std::cout << "  rendered:           " << buffer.getNumSamples() << " samples, "
                  << (int) reader->numChannels << " ch @ " << (int) reader->sampleRate << " Hz\n"
                  << "  peak:               " << juce::String (juce::Decibels::gainToDecibels (peak, -100.0f), 2)
                  << " dBFS (linear " << juce::String (peak, 5) << ")\n"
                  << "  RMS:                " << juce::String (juce::Decibels::gainToDecibels (rms, -100.0f), 2)
                  << " dBFS\n"
                  << "  output file:        " << dest.getFullPathName() << std::endl;

        if (peak <= 0.001f)
        {
            std::cerr << "error: the MIDI render is silent (the instrument did not sound)." << std::endl;
            return 1;
        }

        std::cout << "  MIDI self-test:     PASS (instrument rendered non-silent)" << std::endl;
        return 0;
    }

    /** Strict `<seconds>` for the headless authoring flags: digits with at most one
        decimal point, no sign and no exponent, the WHOLE string consumed. `getDoubleValue`
        alone accepts "1:2" (-> 1), "1.2.3" (-> 1.2), "+" (-> 0) and empty text, i.e. a
        typo would silently author a marker at an unexpected time. `markers::parseTime`
        (the panel's grammar) also accepts `MM:SS`, so it is deliberately not the CLI
        grammar: `--add-marker` is documented as seconds. */
    bool parseNonNegativeSeconds (const juce::String& text, double& out)
    {
        const auto trimmed = text.trim();

        if (trimmed.isEmpty() || trimmed.startsWithChar ('.') || trimmed.endsWithChar ('.'))
            return false;

        bool seenDot = false;

        for (auto character : trimmed)
        {
            if (character == '.')
            {
                if (seenDot)
                    return false;

                seenDot = true;
            }
            else if (character < '0' || character > '9')
            {
                return false;
            }
        }

        out = trimmed.getDoubleValue();
        return std::isfinite (out) && out >= 0.0;
    }

    // Epic 9 (stage R1) headless acceptance hook: open a concert-master session
    // (or a bare recording root) exactly as "Open concert session" does, print
    // what was imported, and (with `--verify`) fail on a structural mismatch.
    // No window, no audio device (`AudioEngine (false)`).
    /** Headless concert-session diagnostic.
        * `--verify`: build the session **in memory only** (nothing is written: no
          `studio/`, no lock, no sidecar), print one JSON object and exit 0/1 on a
          structural mismatch. Tracktion's own engine diagnostics (settings/device
          lines) may precede it on stdout; the JSON object is the final output.
          Marker check (C3): every IMPORT marker must be represented in the engine
          by the same kind and a start within one frame; the label is not compared
          (renaming an imported marker is legitimate authoring), and authored extra
          markers are fine — so a marked-up session still verifies.
        * without `--verify`: open for real (persisting `<root>/studio/`), apply the
          `--add-marker <seconds>` / `--add-region <start:end>` flags (each one
          authoring operation through the Session API), then print a human summary -
          the same path the UI action takes. */
    // Headless full-session render (FR-MST-3): the same `WavExport` the GUI uses, with
    // the mastering options, waiting by pumping the message loop (the completion is a
    // deferred message; the state it fills is SHARED so a late callback cannot write
    // into a dead stack frame).
    int renderSessionHeadless (rrs::Session& session, const juce::File& destination,
                               const rrs::WavExportMastering& mastering,
                               const rrs::WavExportRange& range = {},
                               const rrs::Mp3ExportOptions& mp3 = {})
    {
        if (session.getEdit() == nullptr)
        {
            std::cerr << "error: no open session" << std::endl;
            return 1;
        }

        session.clearMonitoringBypass();

        struct State
        {
            std::atomic<bool> finished { false };
            bool succeeded = false;
            juce::String message;
        };

        const auto state = std::make_shared<State>();

        auto handle = rrs::WavExport::start (
            *session.getEdit(), destination,
            [state] (bool ok, juce::File, juce::String text)
            {
                state->succeeded = ok;
                state->message = text;
                state->finished.store (true);
            },
            /*suppressMetronome*/ true, range, mastering, mp3);

        if (handle == nullptr)
        {
            std::cerr << "error: could not start the offline render" << std::endl;
            return 1;
        }

        const auto duration = juce::jmax (0.0, session.getTimelineLengthSeconds());
        const auto deadline = juce::Time::getMillisecondCounterHiRes() + 30000.0 + duration * 3000.0;
        bool quitting = false;

        while (! state->finished.load() && juce::Time::getMillisecondCounterHiRes() < deadline)
            if (! juce::MessageManager::getInstance()->runDispatchLoopUntil (20))
            {
                quitting = true;
                break;
            }

        handle.reset();

        if (quitting || ! state->finished.load() || ! state->succeeded)
        {
            std::cerr << "error: " << (quitting ? juce::String ("the app is quitting")
                                                : (state->message.isNotEmpty()
                                                       ? state->message
                                                       : juce::String ("the render timed out")))
                      << std::endl;
            return 1;
        }

        // The file's OWN duration (a session can hold silence past its last clip, and
        // the timeline length has a 10 s floor) - the same number the report carries.
        const auto written = rrs::WavExport::measureFile (destination);

        std::cout << "exported: session " << destination.getFullPathName() << " "
                  << juce::String (written.valid ? written.durationSeconds : duration, 3)
                  << "s" << std::endl;

        if (mp3.enabled)
        {
            const auto mp3File = rrs::WavExport::mp3FileFor (destination);

            if (mp3File.existsAsFile())
                std::cout << "exported: mp3 " << mp3File.getFullPathName() << std::endl;
        }

        return 0;
    }

    /** True when a stored scene body names an external (hosted) plugin that is not
        already hosted in the target scope: the export then needs the pre-scan
        exactly like `--apply-mix` (a headless engine's known-plugin list is empty). */
    bool sceneJsonNeedsPluginScan (rrs::Session& session, const juce::String& sceneJson)
    {
        if (sceneJson.isEmpty())
            return false;

        rrs::mixrecipe::Recipe recipe;
        juce::String parseError;

        if (! rrs::mixrecipe::parseScene (sceneJson, session.getNumAudioTracks(), recipe,
                                          parseError))
            return false;

        if (! rrs::mixrecipe::needsPluginScan (recipe))
            return false;

        // A scan is needed when the recipe would INSERT a plugin: an external entry
        // with no identity in the chain, or a second instance at the next ordinal
        // (shared predicate with MixRecipeApply — studio/MixRecipe.h).
        std::map<int, std::vector<const rrs::mixrecipe::PluginRef*>> byTrack;

        for (auto& entry : recipe.plugins)
            if (! entry.plugin.isBuiltin())
                byTrack[entry.trackIndex].push_back (&entry.plugin);

        for (auto& [trackNumber, refs] : byTrack)
        {
            const auto trackIndex = trackNumber - 1;

            if (trackIndex < 0 || trackIndex >= session.getNumAudioTracks())
                continue;

            if (rrs::mixrecipe::externalScopeNeedsInsert (refs,
                                                           session.getTrackPlugins (trackIndex)))
                return true;
        }

        std::map<juce::String, std::vector<const rrs::mixrecipe::PluginRef*>> byBus;

        for (auto& bus : recipe.buses)
            for (auto& reference : bus.plugins)
                if (! reference.isBuiltin())
                    byBus[bus.name].push_back (&reference);

        for (auto& [busName, refs] : byBus)
        {
            int cueIndex = -1;

            for (int c = 0; c < session.getNumCueMixes(); ++c)
                if (session.getCueMix (c).name == busName)
                {
                    cueIndex = c;
                    break;
                }

            if (cueIndex < 0)
                return true;

            const auto returnTrack = session.getCueMix (cueIndex).returnTrackIndex;

            if (returnTrack < 0
                || rrs::mixrecipe::externalScopeNeedsInsert (refs,
                                                              session.getTrackPlugins (returnTrack)))
                return true;
        }

        std::vector<const rrs::mixrecipe::PluginRef*> masterRefs;

        for (auto& reference : recipe.masterPlugins)
            if (! reference.isBuiltin())
                masterRefs.push_back (&reference);

        if (rrs::mixrecipe::externalScopeNeedsInsert (masterRefs,
                                                       session.getMasterPlugins()))
            return true;

        // Clip external plugins: grouped per (track, clipId); a missing clip is
        // skipped by apply (never inserted), so it needs no scan either.
        std::map<std::pair<int, juce::String>, std::vector<const rrs::mixrecipe::PluginRef*>>
            byClip;

        for (auto& entry : recipe.clipPlugins)
            if (! entry.plugin.isBuiltin())
                byClip[{ entry.trackIndex, entry.clipId }].push_back (&entry.plugin);

        for (auto& [clipKey, refs] : byClip)
        {
            const auto trackIndex = clipKey.first - 1;

            if (trackIndex < 0 || trackIndex >= session.getNumAudioTracks())
                continue;

            const auto clipIndex = session.findClipIndexById (trackIndex, clipKey.second);

            if (clipIndex < 0)
                continue;

            rrs::Session::ClipInfo info;

            if (! session.getClipInfo (trackIndex, clipIndex, info) || ! info.isWave)
                continue;

            if (rrs::mixrecipe::externalScopeNeedsInsert (
                    refs, session.getClipPlugins (trackIndex, clipIndex)))
                return true;
        }

        return false;
    }

    /** Everything the `--open-project` run was asked to export after opening. */
    struct CliExportRequest
    {
        bool exportRegions = false;
        juce::File regionsDir;
        juce::String applyMixPath;
        juce::File exportSessionFile;
        // P4-4: CLI mastering flags override the session targets for THIS render
        // only (the base comes from `session.getMasteringSettings()` once opened).
        rrs::masteringtargets::CliOverrides masteringOverrides;

        // `--export-multitrack <dir>` (raw slices) / `--export-stems <dir>` (processed).
        juce::File multitrackDir;
        juce::File stemsDir;
        bool includeMaster = false;

        // Shared selection: `--region <index|label>` OR `--range <a:b>` (empty = whole).
        juce::String regionSelector;
        bool hasRange = false;
        double rangeStart = 0.0;
        double rangeEnd = -1.0;

        // `--tracks 1,2,7` (1-based audio tracks; empty = every track with audio).
        std::vector<int> trackNumbers;

        // `--no-scenes`: do not apply region mix scenes during region/stems export.
        bool applyScenes = true;

        // `--export-context [<file>]` (R7-1): standalone read-only mentor context export.
        bool exportContext = false;
        juce::File contextFile;

        // MP3 companion / tags override (`--mp3`, `--no-mp3`, `--mp3-tags`).
        rrs::ExportSettingsOverride exportOverride;
    };

    int runOpenConcertProject (const juce::String& path, bool verify,
                               const std::vector<double>& addMarkers,
                               const std::vector<std::pair<double, double>>& addRegions,
                               const CliExportRequest& request)
    {
        const juce::ScopedJuceInitialiser_GUI juceInit;

        const auto loaded = rrs::StudioProject::load (juce::File (path));

        if (! loaded.success)
        {
            std::cerr << "error: " << loaded.error << std::endl;
            return 1;
        }

        const auto& project = *loaded.project;

        rrs::AudioEngine audio (false);
        rrs::Session session (audio);

        // `--export-context` is a read-only export like `--verify`: the session is
        // opened with `persist = false` (no studio edit/notes write, no `raw/` writes);
        // its only output is the context JSON file.
        const bool readOnlyRun = verify || request.exportContext;

        if (! session.openConcertSession (project, /*persist=*/! readOnlyRun))
        {
            std::cerr << "error: " << session.getLastError() << std::endl;
            return 1;
        }

        if (request.exportContext)
        {
            const auto destination = request.contextFile != juce::File()
                                         ? request.contextFile
                                         : rrs::mentor::defaultContextFile (project);

            // m7: the context is an output, never a write into the read-only source.
            if (rrs::mentor::isSessionSourcePath (project.getRoot(), destination))
            {
                std::cerr << "error: --export-context must not write into the read-only "
                             "session source (raw/, audiofiles/, record.json, journal.jsonl, "
                             "report/): " << destination.getFullPathName() << std::endl;
                return 2;
            }

            juce::String contextError;

            if (! rrs::mentor::exportContext (session, project, destination, contextError))
            {
                std::cerr << "error: " << contextError << std::endl;
                return 1;
            }

            for (const auto& warning : project.getWarnings())
                std::cout << "  warning: " << warning << std::endl;

            for (const auto& warning : session.getStudioWarnings())
                std::cout << "  warning: " << warning << std::endl;

            std::cout << "context exported: " << destination.getFullPathName() << std::endl;
            return 0;
        }

        // A region scene naming an external plugin needs the scanned list, exactly
        // like `--apply-mix` (a headless engine's known-plugin list is empty). The
        // scan only runs when a scene actually names one (built-in-only scenes never
        // pay for it; `--no-scenes` never scans).
        auto runPluginScan = [&audio] ()
        {
            rrs::PluginHost pluginHost (audio.engine());
            const auto scan = rrs::mixrecipe::ensurePluginsScanned (pluginHost, true);

            for (auto& warning : scan.warnings)
                std::cout << "  " << warning << std::endl;

            if (scan.result != rrs::mixrecipe::ScanResult::notNeeded)
                std::cout << "plugins scanned: " << scan.found << std::endl;

            if (scan.result == rrs::mixrecipe::ScanResult::timedOut)
                std::cout << "  warning: the plugin scan did not finish within "
                          << scan.timeoutMs << " ms; plugin lookups may miss" << std::endl;
        };

        auto ensureScenePluginsScanned = [&] (rrs::Session& targetSession,
                                              const juce::String& sceneJson)
        {
            if (sceneJsonNeedsPluginScan (targetSession, sceneJson))
                runPluginScan();
        };

        // P1-1 headless reopen: an Edit saved with external plugins opens with an
        // EMPTY engine known-plugin list (only the GUI scans by default), so those
        // plugins showed as "missing" and rendered bypassed. When the open session
        // carries any missing external plugin, scan once and re-initialise them.
        if (! verify)
        {
            auto hasMissingExternal = [&session] ()
            {
                for (int t = 0; t < session.getNumAudioTracks(); ++t)
                {
                    for (auto& identity : session.getTrackPlugins (t))
                        if (identity.missing)
                            return true;

                    for (auto& clipInfo : session.getClips (t))
                        if (clipInfo.isWave)
                            for (auto& identity : session.getClipPlugins (t, clipInfo.clipIndex))
                                if (identity.missing)
                                    return true;
                }

                for (auto& identity : session.getMasterPlugins())
                    if (identity.missing)
                        return true;

                return false;
            };

            if (hasMissingExternal())
            {
                runPluginScan();
                const auto recovered = session.reinitialiseMissingExternalPlugins();

                if (recovered > 0)
                    std::cout << "external plugins re-initialised: " << recovered << std::endl;
            }
        }

        // C3 (layer H): headless authoring. Applied AFTER the open, one Session API
        // call per flag (each is one undo step and persists itself). The values were
        // validated BEFORE anything was opened or written (see `main()`), so a typo
        // can neither open nor modify a project. `--verify` never reaches here: the
        // argument parser refuses that combination, so verification stays read-only.
        int addedMarkers = 0;
        int addedRegions = 0;

        if (! verify && (! addMarkers.empty() || ! addRegions.empty()))
        {
            for (auto seconds : addMarkers)
            {
                if (! session.addMarker (seconds))
                {
                    std::cerr << "error: " << session.getLastError() << std::endl;
                    return 1;
                }

                ++addedMarkers;
            }

            for (auto& span : addRegions)
            {
                if (! session.addRegion (span.first, span.second))
                {
                    std::cerr << "error: " << session.getLastError() << std::endl;
                    return 1;
                }

                ++addedRegions;
            }

            // Each authoring call already saved the edit and refreshed the audit copy;
            // one explicit pass keeps the flag contract ("save + notes") literal.
            session.save();
            session.writeMarkerAuditCopy();
        }

        // Owner request 2026-12-14: apply a v1/v2 JSON mix recipe through the Session API
        // so a mix is reproducible headlessly. Read/validate FIRST (a bad recipe is
        // exit 2 and touches nothing); applying continues on `optional` plugin misses
        // as warnings and returns 1 on a real refusal. Order: mix, then export.
        rrs::mixrecipe::Recipe mixRecipe;
        bool applyMix = request.applyMixPath.isNotEmpty();
        const auto markers = session.getMarkers();
        int regions = 0;

        if (applyMix)
        {
            const auto mixFile = juce::File::getCurrentWorkingDirectory()
                                     .getChildFile (request.applyMixPath);

            if (! mixFile.existsAsFile())
            {
                std::cerr << "error: mix recipe not found: " << mixFile.getFullPathName()
                          << std::endl;
                return 2;
            }

            std::vector<rrs::mixrecipe::SceneRegion> sceneRegions;

            for (auto& marker : markers)
                if (marker.isRegion)
                    sceneRegions.push_back ({ marker.markerId, marker.name });

            juce::String parseError;

            if (! rrs::mixrecipe::parse (mixFile.loadFileAsString(),
                                         session.getNumAudioTracks(), mixRecipe, parseError,
                                         sceneRegions))
            {
                std::cerr << "error: " << mixFile.getFileName() << ": " << parseError
                          << std::endl;
                return 2;
            }
        }

        // R2-A3d diagnostics: does every clip resolve on disk, is the engine's
        // audio device open (headless here), how long is the edit, what is muted?
        const auto resolution = session.inspectConcertClips();
        juce::StringArray mutedTracks;

        for (int i = 0; i < session.getNumAudioTracks(); ++i)
            if (session.isTrackMuted (i))
                mutedTracks.add (session.getTrackName (i));

        const auto editLength = session.getEdit() != nullptr
                                    ? session.getEdit()->getLength().inSeconds()
                                    : 0.0;
        const auto deviceOpen = audio.hasActiveDevice();
        const auto deviceName = audio.getCurrentDeviceName();
        const auto deviceRate = audio.getCurrentSampleRate();
        const auto deviceBuffer = audio.getCurrentBufferSize();

        for (auto& marker : markers)
            if (marker.isRegion)
                ++regions;

        const auto groups = session.getLinkGroups();

        if (! verify && applyMix)
        {
            rrs::PluginHost pluginHost (audio.engine());

            // A fresh headless engine has an EMPTY known-plugin list (only the GUI
            // fills it by scanning), so a recipe that names plugins would resolve
            // nothing and an `optional` plugin would silently vanish. Scan FIRST, and
            // only when the recipe actually names one: a mix without plugins must not
            // pay for (or wait on) a scan. `--verify` never reaches here.
            const auto scan = rrs::mixrecipe::ensurePluginsScanned (
                pluginHost, rrs::mixrecipe::needsPluginScan (mixRecipe));

            for (auto& warning : scan.warnings)
                std::cout << "  " << warning << std::endl;

            if (scan.result != rrs::mixrecipe::ScanResult::notNeeded)
                std::cout << "plugins scanned: " << scan.found << std::endl;

            if (scan.result == rrs::mixrecipe::ScanResult::timedOut)
                std::cout << "  warning: the plugin scan did not finish within "
                          << scan.timeoutMs << " ms; plugin lookups may miss" << std::endl;

            const auto mixOutcome = rrs::mixrecipe::apply (session, mixRecipe, pluginHost);

            for (auto& warning : mixOutcome.warnings)
                std::cout << "  " << warning << std::endl;

            if (! mixOutcome.ok)
            {
                for (auto& error : mixOutcome.errors)
                    std::cerr << error << std::endl;

                return 1;
            }

            std::cout << "mix applied: " << mixOutcome.tracks << " tracks, "
                      << mixOutcome.buses << " buses, " << mixOutcome.sends << " sends, "
                      << mixOutcome.plugins << " plugins" << std::endl;

            // Document-level `scenes[]`: saved as region mix scenes (Edit + audit),
            // NEVER applied to the session here - the base mix stays exactly what the
            // recipe's own fields say.
            int savedScenes = 0;

            for (auto& scene : mixRecipe.scenes)
            {
                juce::String sceneError;

                if (! session.setMixScene (scene.markerId, scene.sceneJson, sceneError))
                {
                    std::cerr << "error: scenes[" << savedScenes << "]: " << sceneError
                              << std::endl;
                    return 1;
                }

                ++savedScenes;
            }

            if (savedScenes > 0)
                std::cout << "mix scenes saved: " << savedScenes << std::endl;
        }

        if (! verify)
        {
            std::cout << "raw-radio-studio concert session\n"
                      << "  source:        " << (project.isRecordingSession() ? "recording root"
                                                                              : "concert-master project")
                      << "\n  root:          " << project.getRoot().getFullPathName()
                      << "\n  manifest:      " << project.getRecordingJson().getRelativePathFrom (project.getRoot())
                      << "\n  provenance:    " << project.getProvenanceText()
                      << "\n  tracks:        " << session.getNumAudioTracks()
                      << "\n  markers:       " << (int) markers.size() - regions
                      << "\n  regions:       " << regions
                      << "\n  link groups:   " << (int) groups.size()
                      << "\n  studio dir:    " << session.getStudioDirectory().getFullPathName()
                      << "\n  edit:          " << session.getEditFile().getFullPathName()
                      << std::endl;

            if (addedMarkers > 0 || addedRegions > 0)
                std::cout << "  authored:      " << addedMarkers << " marker(s), "
                          << addedRegions << " region(s)" << std::endl;

            for (int i = 0; i < session.getNumAudioTracks(); ++i)
            {
                const auto clips = session.getClips (i);
                std::cout << "    [" << i << "] " << session.getTrackName (i)
                          << "  clips=" << (int) clips.size()
                          << (clips.empty() ? juce::String()
                                            : "  length=" + juce::String (clips.front().lengthSeconds, 3) + " s")
                          << "  armed=" << (session.isTrackArmed (i) ? "yes" : "no")
                          << std::endl;
            }

            for (auto& group : groups)
                std::cout << "    link " << group.id << " (" << group.kind << "): "
                          << group.roles.joinIntoString (" + ")
                          << "  lead=" << session.getTrackName (group.leadTrackIndex)
                          << std::endl;

            for (auto& warning : project.getWarnings())
                std::cout << "  warning: " << warning << std::endl;

            for (auto& warning : session.getStudioWarnings())
                std::cout << "  warning: " << warning << std::endl;

            // Owner request 2026-12-14: render every MARKED region straight from the
            // open session (`--export-regions`). Same code as the Markup panel's row
            // action, so the names and the render agree by construction. A region's
            // failure is reported and the batch continues; the exit code still says
            // something went wrong.
            // Full-session render first, then the marked regions (both may be asked
            // for in one run; the session export runs with the same mastering options).
            // A transient monitoring bypass is listening-only: never in a render.
            session.clearMonitoringBypass();

            // P4-4 (FR-MST-2): CLI base = the open session's stored targets (defaults
            // when none/unreadable); explicit flags override only their own fields for
            // this render and are never written back into the session.
            const auto mastering = rrs::masteringtargets::applyCliOverrides (
                session.getEdit() != nullptr ? session.getMasteringSettings()
                                             : rrs::defaultMastering(),
                request.masteringOverrides);

            // P4-2 (FR-MST-3): `--tracks 1,2,7` (1-based) is validated BEFORE any
            // render and applies to `--export-session` / `--export-regions` too.
            // A selected-track render of a session/region also includes every cue
            // return track so sends from the selected tracks still reach their
            // returns (the unselected source tracks are not rendered).
            std::vector<int> selectedTracks;              // stems/multitrack (no returns)
            std::vector<int> selectedWithReturns;         // session/regions

            if (! request.trackNumbers.empty())
            {
                juce::String selectionError;

                if (! rrs::exportsel::mapTrackSelection (request.trackNumbers,
                                                         session.getNumAudioTracks(), {},
                                                         selectedTracks, selectionError))
                {
                    std::cerr << "error: --tracks: " << selectionError << std::endl;
                    return 2;
                }

                std::vector<int> returnTracks;

                for (int cue = 0; cue < session.getNumCueMixes(); ++cue)
                    if (const auto info = session.getCueMix (cue); info.returnTrackIndex >= 0)
                        returnTracks.push_back (info.returnTrackIndex);

                if (! rrs::exportsel::mapTrackSelection (request.trackNumbers,
                                                         session.getNumAudioTracks(),
                                                         returnTracks, selectedWithReturns,
                                                         selectionError))
                {
                    std::cerr << "error: --tracks: " << selectionError << std::endl;
                    return 2;
                }
            }

            // MP3 companion settings for this render: CLI override beats the
            // open session's `rrsExportSettings`, which beats the default (on).
            rrs::ExportSettings effectiveExport;
            juce::String exportSettingsError;

            if ((request.exportSessionFile != juce::File() || request.exportRegions)
                && ! rrs::exportsettings::resolveSettings (session.getExportSettings(),
                                                           request.exportOverride,
                                                           effectiveExport,
                                                           exportSettingsError))
            {
                std::cerr << "error: " << exportSettingsError << std::endl;
                return 2;
            }

            if (request.exportSessionFile != juce::File())
            {
                rrs::WavExportRange sessionRange;

                if (! request.trackNumbers.empty())
                {
                    sessionRange.trackIndices = selectedWithReturns;
                    sessionRange.selectionTrackNumbers = request.trackNumbers;
                }

                // Whole-session metadata: title from the tag template (NFC) or
                // the WAV stem; track is 1/1.
                rrs::Mp3ExportOptions mp3Options;
                mp3Options.enabled = effectiveExport.mp3Enabled;
                mp3Options.tags.title = effectiveExport.tags.title.trim();
                mp3Options.tags.artist = effectiveExport.tags.artist;
                mp3Options.tags.albumArtist = effectiveExport.tags.albumArtist;
                mp3Options.tags.album = effectiveExport.tags.album;
                mp3Options.tags.genre = effectiveExport.tags.genre;
                mp3Options.tags.year = effectiveExport.tags.year;
                mp3Options.tags.comment = effectiveExport.tags.comment;
                mp3Options.tags.track = 1;
                mp3Options.tags.trackTotal = 1;

                if (mp3Options.tags.title.isNotEmpty())
                    mp3Options.tags.title = rrs::nfc::normalize (mp3Options.tags.title);
                else
                    mp3Options.tags.title =
                        request.exportSessionFile.getFileNameWithoutExtension();

                juce::String tagError;

                if (mp3Options.enabled && ! rrs::id3::validate (mp3Options.tags, tagError))
                {
                    std::cerr << "error: " << tagError << std::endl;
                    return 2;
                }

                const auto sessionResult = renderSessionHeadless (session, request.exportSessionFile,
                                                                  mastering,
                                                                  sessionRange, mp3Options);

                if (sessionResult != 0)
                    return sessionResult;
            }

            // --- selection shared by --export-multitrack / --export-stems -----------
            double selectionStart = 0.0;
            double selectionEnd = -1.0;

            int selectedRegionMarkerId = 0;
            juce::String selectedRegionLabel;

            if (request.regionSelector.isNotEmpty())
            {
                const auto regions = rrs::multitrack::regionsForSelection (session);
                std::vector<int> regionMarkerIds;
                std::vector<juce::String> regionLabels;

                for (auto& marker : markers)
                    if (marker.isRegion)
                    {
                        regionMarkerIds.push_back (marker.markerId);
                        regionLabels.push_back (marker.name);
                    }

                const auto regionIndex = rrs::exportsel::resolveRegion (regions,
                                                                        request.regionSelector);

                if (regionIndex < 0)
                {
                    std::cerr << "error: unknown region \"" << request.regionSelector
                              << "\" (a 1-based number or the exact label; the session has "
                              << (int) regions.size() << " region(s))" << std::endl;
                    return 2;
                }

                selectionStart = regions[(size_t) regionIndex].startSeconds;
                selectionEnd = regions[(size_t) regionIndex].endSeconds;

                if (regionIndex < (int) regionMarkerIds.size())
                {
                    selectedRegionMarkerId = regionMarkerIds[(size_t) regionIndex];
                    selectedRegionLabel = regionLabels[(size_t) regionIndex];
                }
            }
            else if (request.hasRange)
            {
                selectionStart = request.rangeStart;
                selectionEnd = request.rangeEnd;
            }

            // Raw multitrack: a bit-exact slice of the source clips per track (no
            // render, no processing). Non-audio / empty tracks are reported by the
            // exporter and skipped (exit 1 at the end).
            if (request.multitrackDir != juce::File())
            {
                const auto outcome = rrs::multitrack::exportRange (session,
                                                                   request.multitrackDir,
                                                                   selectionStart,
                                                                   selectionEnd,
                                                                   selectedTracks);
                const auto total = (int) outcome.written.size();
                int done = 0;

                for (auto& exported : outcome.written)
                    std::cout << "exported: " << ++done << "/" << total << " "
                              << exported.file.getFullPathName() << " "
                              << juce::String (exported.seconds, 3) << "s" << std::endl;

                for (auto& error : outcome.errors)
                    std::cerr << error << std::endl;

                std::cout << "tracks exported: " << total << std::endl;

                if (! outcome.errors.isEmpty())
                    return 1;
            }

            // Processed stems (pre-master by default): the engine's own render queue,
            // waited synchronously by pumping the message loop.
            if (request.stemsDir != juce::File())
            {
                struct State
                {
                    std::atomic<bool> finished { false };
                    bool ok = false;
                    int files = 0;
                    juce::String message;
                };

                const auto state = std::make_shared<State>();

                rrs::regionexport::RegionSceneGuard sceneGuard (session);
                juce::String sceneError;
                juce::StringArray sceneWarnings;

                if (request.applyScenes && selectedRegionMarkerId != 0)
                    ensureScenePluginsScanned (session,
                                               session.getMixSceneRecipeJson (
                                                   selectedRegionMarkerId));

                if (! sceneGuard.prepare (selectedRegionMarkerId, sceneError, request.applyScenes,
                                          /*persist*/ false, &sceneWarnings))
                {
                    std::cerr << "error: " << sceneError << std::endl;
                    return 1;
                }

                for (auto& warning : sceneWarnings)
                    std::cout << "  " << warning << std::endl;

                rrs::StemsExport::Range stemsRange;
                stemsRange.startSeconds = selectionStart;
                stemsRange.endSeconds = selectionEnd;

                auto handle = rrs::StemsExport::start (
                    *session.getEdit(), request.stemsDir,
                    [state] (bool ok, juce::File, int files, juce::String text)
                    {
                        state->ok = ok;
                        state->files = files;
                        state->message = text;
                        state->finished.store (true);
                    },
                    request.includeMaster, selectedTracks, stemsRange);

                if (handle == nullptr)
                {
                    std::cerr << "error: could not start the stems render" << std::endl;
                    return 1;
                }

                const auto deadline = juce::Time::getMillisecondCounterHiRes() + 300000.0
                                      + session.getTimelineLengthSeconds() * 3000.0;
                bool quitting = false;

                while (! state->finished.load()
                       && juce::Time::getMillisecondCounterHiRes() < deadline)
                {
                    if (! juce::MessageManager::getInstance()->runDispatchLoopUntil (20))
                    {
                        quitting = true;
                        break;
                    }

                    std::cout << "exporting stems: "
                              << juce::roundToInt (handle->getProgress() * 100.0f) << "%\r"
                              << std::flush;
                }

                std::cout << "\n" << std::flush;
                handle.reset();

                if (quitting || ! state->finished.load() || ! state->ok)
                {
                    std::cerr << "error: stems export failed: "
                              << (quitting ? juce::String ("the app is quitting")
                                           : state->message) << std::endl;
                    return 1;
                }

                juce::String restoreError;

                if (! sceneGuard.restore (restoreError))
                {
                    std::cerr << "error: " << restoreError << std::endl;
                    return 1;
                }

                std::cout << "exported: stems " << request.stemsDir.getFullPathName() << " ("
                          << state->files << " files)" << std::endl;
                std::cout << "stems exported: " << state->files << std::endl;

                if (sceneGuard.hasScene())
                    std::cout << "scene: " << selectedRegionMarkerId << " \""
                              << selectedRegionLabel << "\"" << std::endl;
            }

            if (request.exportRegions)
            {
                // A corrupted marker is skipped (and said so), never rendered: the span
                // would otherwise be read as "the whole session".
                juce::StringArray regionWarnings;
                const auto regions = rrs::regionexport::regionsFromSession (session,
                                                                            &regionWarnings);
                const auto total = (int) regions.size();
                const auto outDir = request.regionsDir != juce::File()
                                        ? request.regionsDir
                                        : rrs::regionexport::defaultOutDirectory (session);

                for (auto& warning : regionWarnings)
                    std::cout << "  " << warning << std::endl;

                if (request.applyScenes)
                {
                    for (auto& sceneInfo : session.getMixScenes())
                    {
                        if (! sceneInfo.hasScene)
                            continue;

                        const auto sceneJson = session.getMixSceneRecipeJson (sceneInfo.markerId);

                        if (sceneJsonNeedsPluginScan (session, sceneJson))
                        {
                            runPluginScan();   // one scan covers the whole batch
                            break;
                        }
                    }
                }

                const auto outcome = rrs::regionexport::exportMarkedRegions (
                    session, outDir,
                    [total] (const rrs::regionexport::CompletedRegion& done)
                    {
                        std::cout << "exported: " << done.plan.index << "/" << total << " "
                                  << done.plan.destination.getFullPathName() << " "
                                  << juce::String (done.seconds, 3) << "s";

                        if (done.hasScene)
                            std::cout << "  scene: " << done.sceneId << " \""
                                      << done.sceneLabel << "\"";

                        std::cout << std::endl;

                        if (done.mp3Destination != juce::File()
                            && done.mp3Destination.existsAsFile())
                            std::cout << "  mp3: " << done.mp3Destination.getFullPathName()
                                      << std::endl;
                    },
                    /*timeoutMs*/ -1, mastering, request.applyScenes, {},
                    request.trackNumbers.empty() ? std::vector<int>{}
                                                 : selectedWithReturns,
                    request.trackNumbers, request.exportOverride);

                for (auto& warning : outcome.warnings)
                    std::cout << "  " << warning << std::endl;

                for (auto& error : outcome.errors)
                    std::cerr << error << std::endl;

                std::cout << "regions exported: " << (int) outcome.written.size() << std::endl;

                return outcome.errors.isEmpty() ? 0 : 1;
            }

            return 0;
        }

        // Structural verification (no writes). P1-1: multi-clip aware and
        // return-track aware — a cue-return track is not a channel; every channel
        // (non-return) track must carry at least one clip and all sources must
        // resolve. Relative stored source paths are reported (`relativeSources` /
        // `checks.noRelativeSources`) but are INFORMATIONAL only: the Edit resolves
        // them, so they do not fail verify (a fresh recording-root Edit has them).
        const auto structure = session.checkConcertStructure ((int) project.getChannels().size());
        const int nonReturnTracks = structure.nonReturnTracks;
        const int returnTrackCount = structure.returnTracks;
        const int totalClips = structure.totalClips;
        const bool everyChannelHasClips = structure.everyChannelHasClips;
        const bool tracksMatch = structure.tracksMatch;
        const bool nothingArmed = structure.nothingArmed;

        // C3: every IMPORT marker must be represented in the engine by the same KIND
        // and the same BOUNDS within one frame (the 48 kHz authoring grid): a region's
        // end is compared too, so a corrupted `endFrame` cannot pass. The label is NOT
        // compared (renaming an imported marker is legitimate authoring), and extra
        // authored markers are fine — so a marked-up session verifies instead of
        // failing on "counts differ".
        bool markersMatch = true;
        const auto markerRate = session.getMarkerSampleRate();

        for (auto& source : project.getMarkers())
        {
            bool found = false;

            for (auto& engineMarker : markers)
            {
                if (engineMarker.isRegion != source.isRegion())
                    continue;

                const auto engineFrame = (juce::int64) std::llround (engineMarker.startSeconds
                                                                     * markerRate);

                if (std::llabs (engineFrame - source.startFrame) > 1)
                    continue;

                if (source.isRegion())
                {
                    const auto engineEnd = (juce::int64) std::llround (engineMarker.endSeconds
                                                                       * markerRate);

                    if (std::llabs (engineEnd - source.endFrame) > 1)
                        continue;
                }

                found = true;
                break;
            }

            if (! found)
                markersMatch = false;
        }
        bool linkGroupsValid = true;

        for (auto& group : groups)
            if (group.trackIndices.size() != group.roles.size())
                linkGroupsValid = false;

        const bool ok = structure.ok && nothingArmed
                        && markersMatch && linkGroupsValid
                        && editLength > 0.0;

        auto* root = new juce::DynamicObject();
        root->setProperty ("tool", "raw-radio-studio");
        root->setProperty ("command", "open-project");
        root->setProperty ("verify", true);
        root->setProperty ("ok", ok);
        root->setProperty ("source", project.isRecordingSession() ? "recording-root" : "concert-project");
        root->setProperty ("root", project.getRoot().getFullPathName());
        root->setProperty ("slug", project.getSlug());
        root->setProperty ("concert", project.getConcert());
        root->setProperty ("sampleRate", project.getSampleRate());
        root->setProperty ("channels", (int) project.getChannels().size());
        root->setProperty ("tracks", session.getNumAudioTracks());
        root->setProperty ("markers", (int) markers.size() - regions);
        root->setProperty ("regions", regions);
        root->setProperty ("importedMarkers", (int) project.getMarkers().size());
        root->setProperty ("linkGroups", (int) groups.size());
        root->setProperty ("studioDir", session.getStudioDirectory().getFullPathName());
        root->setProperty ("editFile", session.getEditFile().getFullPathName());
        root->setProperty ("editLengthSeconds", editLength);

        auto* clips = new juce::DynamicObject();
        clips->setProperty ("total", resolution.total);
        clips->setProperty ("resolved", resolution.resolved);
        clips->setProperty ("allResolved", resolution.missing.isEmpty() && resolution.total > 0);

        juce::Array<juce::var> missing;

        for (auto& path : resolution.missing)
            missing.add (path);

        clips->setProperty ("missing", juce::var (missing));

        // Per-clip detail: the stored source string and what the ENGINE resolves it
        // to. This is the field that would have caught the `../../audiofiles/...`
        // ambiguity (a stored path that only "exists" through a lexical accident).
        juce::Array<juce::var> perClip;

        if (auto* edit = session.getEdit())
            for (auto* track : tracktion::getAudioTracks (*edit))
                for (auto* clip : track->getClips())
                    if (auto* audioClip = dynamic_cast<tracktion::AudioClipBase*> (clip))
                    {
                        auto* entry = new juce::DynamicObject();
                        entry->setProperty ("stored", audioClip->getSourceFileReference().source.get());
                        entry->setProperty ("resolved", audioClip->getOriginalFile().getFullPathName());
                        entry->setProperty ("exists", audioClip->getOriginalFile().existsAsFile());
                        perClip.add (juce::var (entry));
                    }

        clips->setProperty ("clips", juce::var (perClip));

        juce::Array<juce::var> relative;

        for (auto& stored : resolution.relativeSources)
            relative.add (stored);

        clips->setProperty ("relativeSources", juce::var (relative));
        root->setProperty ("clips", juce::var (clips));

        auto* device = new juce::DynamicObject();
        device->setProperty ("headless", true);          // --verify disables devices
        device->setProperty ("opened", deviceOpen);
        device->setProperty ("name", deviceName);
        device->setProperty ("sampleRate", deviceRate);
        device->setProperty ("bufferSize", deviceBuffer);
        root->setProperty ("audioDevice", juce::var (device));

        juce::Array<juce::var> muted;

        for (auto& name : mutedTracks)
            muted.add (name);

        root->setProperty ("mutedTracks", juce::var (muted));

        juce::Array<juce::var> warnings;

        for (auto& warning : project.getWarnings())
            warnings.add (warning);

        for (auto& warning : session.getStudioWarnings())
            warnings.addIfNotAlreadyThere (warning);

        root->setProperty ("warnings", warnings);

        auto* checks = new juce::DynamicObject();
        checks->setProperty ("tracksMatch", tracksMatch);
        checks->setProperty ("oneClipPerTrack", everyChannelHasClips);   // >= 1 clip per channel
        checks->setProperty ("everyChannelHasClips", everyChannelHasClips);
        checks->setProperty ("nonReturnTracks", nonReturnTracks);
        checks->setProperty ("returnTracks", returnTrackCount);
        checks->setProperty ("totalClips", totalClips);
        checks->setProperty ("nothingArmed", nothingArmed);
        checks->setProperty ("markersMatch", markersMatch);
        checks->setProperty ("linkGroupsValid", linkGroupsValid);
        checks->setProperty ("noRelativeSources", structure.noRelativeSources);
        root->setProperty ("checks", juce::var (checks));

        std::cout << juce::JSON::toString (juce::var (root), true) << std::endl;
        return ok ? 0 : 1;
    }

    // Epic 9 (stage R2-A1) headless acceptance hook: record a concert-master
    // compatible session with the real capture path and stop after `seconds`.
    //   raw-radio-studio --record-session <dest> [--roles a,b,c] [--concert "Name"]
    //                    [--slug folder] [--preset band-18] [--seconds 10]
    // Prints a summary and exits 0 only when the session was finalized.
    // Epic 9 (stage R2-A1) headless acceptance hook: write a complete concert
    // session with synthetic take audio (no audio device, no engine), so the
    // writer and the `--open-project` loader can be checked in one CI run and the
    // result can be fed to `cm import --recording` / `cm-record verify`.
    //   raw-radio-studio --selftest-concert-session <dest> [--roles a,b,c]
    int runSelfTestConcertSession (const juce::String& destination, const juce::StringArray& rolesIn)
    {
        rrs::ConcertSessionRequest request;
        request.parentDirectory = juce::File (destination);
        request.concert = "Studio self-test";
        request.roles = ! rolesIn.isEmpty() ? rolesIn
                                            : juce::StringArray { "kick", "snare", "room_l", "room_r" };
        request.deviceKind = "synthetic";
        request.deviceName = "Synthetic (selftest)";
        request.deviceBackend = "none";
        request.synchronousHashes = true;

        rrs::ConcertSessionPlan plan;
        juce::String error;
        juce::StringArray warnings;

        if (! rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings))
        {
            std::cerr << "error: " << error << std::endl;
            return 1;
        }

        rrs::ConcertRecorder recorder (plan);

        if (! recorder.begin (error))
        {
            std::cerr << "error: " << error << std::endl;
            return 1;
        }

        const auto frames = (juce::int64) (48000 * 0.15);
        juce::WavAudioFormat wav;

        for (auto& channel : plan.getChannels())
        {
            const auto file = recorder.segmentFileFor (channel.index, 1);
            file.getParentDirectory().createDirectory();
            file.deleteFile();

            juce::AudioBuffer<float> buffer (1, (int) frames);
            buffer.clear();

            for (int i = 0; i < buffer.getNumSamples(); ++i)
                buffer.setSample (0, i, 0.05f * std::sin ((float) i * 0.01f * (float) channel.index));

            {
                std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (file);
                auto writer = wav.createWriterFor (stream,
                                                   juce::AudioFormatWriterOptions{}
                                                       .withSampleRate (48000.0)
                                                       .withNumChannels (1)
                                                       .withBitsPerSample (24));

                if (writer == nullptr || ! writer->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples()))
                {
                    std::cerr << "error: could not write " << file.getFullPathName() << std::endl;
                    return 1;
                }
            }

            recorder.noteTakeFile (channel.index, file);
        }

        recorder.tick();

        if (! recorder.finalize (/*synchronousHashes=*/true))
        {
            std::cerr << "error: " << recorder.getLastError() << std::endl;
            return 1;
        }

        auto* report = new juce::DynamicObject();
        report->setProperty ("tool", "raw-radio-studio");
        report->setProperty ("command", "selftest-concert-session");
        report->setProperty ("ok", plan.getRecordFile().existsAsFile());
        report->setProperty ("root", plan.getRoot().getFullPathName());
        report->setProperty ("recordJson", plan.getRecordFile().getFullPathName());
        report->setProperty ("channels", (int) plan.getChannels().size());
        report->setProperty ("frames", recorder.getTakeFrames());

        std::cout << juce::JSON::toString (juce::var (report), true) << std::endl;
        return plan.getRecordFile().existsAsFile() ? 0 : 1;
    }

    // Epic 9 (R2-A3d) headless playback self-test: open a concert session (or a
    // WAV) with the REAL audio device, roll the transport and report what the
    // graph actually did. This is the instrument for "device is open but nothing
    // sounds": transport, playback context, device callback count and master level.
    int runSelfTestPlayback (const juce::String& path, double seconds)
    {
        const juce::ScopedJuceInitialiser_GUI juceInit;

        rrs::AudioEngine audio (true);
        rrs::Session session (audio);

        const juce::File target (path);
        bool opened = false;

        if (target.isDirectory())
        {
            const auto loaded = rrs::StudioProject::load (target);

            if (! loaded.success)
            {
                std::cerr << "error: " << loaded.error << std::endl;
                return 1;
            }

            opened = session.openConcertSession (*loaded.project);
        }
        else if (target.existsAsFile())
        {
            auto editFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                .getChildFile ("rrs-playback-selftest")
                                .getChildFile ("session.tracktionedit");
            editFile.getParentDirectory().createDirectory();

            opened = session.createNew (editFile) && session.importAudioFile (target);
        }
        else
        {
            std::cerr << "error: not a session directory or WAV: " << path << std::endl;
            return 2;
        }

        if (! opened)
        {
            std::cerr << "error: " << session.getLastError() << std::endl;
            return 1;
        }

        // Count real device callbacks: a playing transport with 0 callbacks means
        // the audio thread is dead (the graph is not being pulled).
        struct CallbackCounter final : public juce::AudioIODeviceCallback
        {
            std::atomic<int> blocks { 0 };

            void audioDeviceIOCallbackWithContext (const float* const*, int, float* const*, int,
                                                   int, const juce::AudioIODeviceCallbackContext&) override
            {
                blocks.fetch_add (1, std::memory_order_relaxed);
            }

            void audioDeviceAboutToStart (juce::AudioIODevice*) override {}
            void audioDeviceStopped() override {}
        } counter;

        audio.deviceManager().deviceManager.addAudioCallback (&counter);

        // Let the engine settle (context allocation, meter plugins, first blocks).
        for (int i = 0; i < 50; ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

        const auto callbacksBeforePlay = counter.blocks.load();

        session.play();

        const int ticks = juce::jmax (1, (int) (juce::jmax (0.5, seconds) * 20));
        float masterPeakDb = -100.0f;
        float masterRmsDb = -100.0f;
        float peekPeakDb = -100.0f;

        for (int i = 0; i < ticks; ++i)
        {
            juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

            const auto reading = session.readMasterMeter();
            masterPeakDb = juce::jmax (masterPeakDb, reading.peakDb[0], reading.peakDb[1]);
            masterRmsDb = juce::jmax (masterRmsDb, reading.peakDb[0], reading.peakDb[1]);

            const auto peek = session.peekMasterMeter();
            peekPeakDb = juce::jmax (peekPeakDb, peek.peakDb[0], peek.peakDb[1]);
        }

        const auto transportPlaying = session.isPlaying();
        const auto contextAllocated = session.isPlaybackContextAllocated();

        session.stop();

        audio.deviceManager().deviceManager.removeAudioCallback (&counter);

        const auto resolution = session.inspectConcertClips();
        const auto deviceOpen = audio.hasActiveDevice();

        auto* report = new juce::DynamicObject();
        report->setProperty ("tool", "raw-radio-studio");
        report->setProperty ("command", "selftest-playback");
        report->setProperty ("path", path);
        report->setProperty ("headless", ! deviceOpen);
        report->setProperty ("deviceOpened", deviceOpen);
        report->setProperty ("deviceName", audio.getCurrentDeviceName());
        report->setProperty ("sampleRate", audio.getCurrentSampleRate());
        report->setProperty ("transportPlaying", transportPlaying);
        report->setProperty ("playbackContextAllocated", contextAllocated);
        report->setProperty ("deviceCallbackCount", counter.blocks.load() - callbacksBeforePlay);
        report->setProperty ("deviceCallbackCountTotal", counter.blocks.load());
        report->setProperty ("masterPeakDb", (double) masterPeakDb);
        report->setProperty ("masterRmsDb", (double) masterRmsDb);
        report->setProperty ("peekMasterPeakDb", (double) peekPeakDb);
        report->setProperty ("editLengthSeconds",
                             session.getEdit() != nullptr ? session.getEdit()->getLength().inSeconds() : 0.0);
        report->setProperty ("clipsTotal", resolution.total);
        report->setProperty ("clipsResolved", resolution.resolved);

        std::cout << juce::JSON::toString (juce::var (report), true) << std::endl;
        std::cout.flush();

        // One-shot diagnostic: the artefacts are already on disk (or none), and the
        // engine can deadlock in its teardown on some cards after a rebuild.
        std::_Exit (0);
    }

    // `--selftest-inputs <session|tracktionedit> [--seconds N]`: the instrument for
    // "the input meters die when Monitor is pressed". Opens the session with the
    // REAL device, samples the per-channel input levels for N seconds, turns soft
    // monitoring OFF, samples again, turns it back ON, samples again, and prints a
    // JSON report (per channel peaks + device/meter diagnostics).
    // `--bench-project <session|edit> [--seconds N]`: R3 SLA instrument. Opens the
    // project, measures the open time and (with a device) the time to first sound,
    // then simulates timeline scroll/zoom and reports whether the span stayed fixed
    // while the session grew.
    // `--rebuild-from-record <concert-root>`: headless verification of the R3-6
    // recovery path (record.json + audiofiles -> tracks/clips, with a backup).
    int runRebuildFromRecord (const juce::String& rootPath)
    {
        const juce::ScopedJuceInitialiser_GUI juceInit;

        rrs::AudioEngine audio (false);
        rrs::Session session (audio);

        const juce::File root (rootPath);
        const auto loaded = rrs::StudioProject::load (root);

        if (! loaded.success)
        {
            std::cerr << "error: " << loaded.error << std::endl;
            return 1;
        }

        // Rebuild BEFORE opening: the normal `openConcertSession` runs mutating
        // repairs and cannot open an unreadable Edit at all — this path must be able
        // to recover exactly such a session. `tracksBefore` is counted read-only
        // from the old Edit (0 when it cannot be loaded).
        const auto studioDir = loaded.project->getStudioDirectory();
        const auto editFile = studioDir.getChildFile ("session.tracktionedit");

        int tracksBefore = 0;

        if (editFile.existsAsFile())
        {
            if (auto oldEdit = tracktion::loadEditFromFile (audio.engine(), editFile))
                tracksBefore = tracktion::getAudioTracks (*oldEdit).size();
        }

        const bool ok = session.rebuildFromRecordingJson (loaded.project->getRoot());
        const auto tracksAfter = session.getNumAudioTracks();
        const auto error = session.getLastError();

        juce::StringArray backups;

        if (editFile != juce::File())
        {
            const auto prefix = editFile.getFileName() + ".bak-";

            for (auto& child : editFile.getParentDirectory().findChildFiles (juce::File::findFiles,
                                                                             false,
                                                                             editFile.getFileName() + ".bak-*"))
                backups.add (child.getFileName());
        }

        auto* report = new juce::DynamicObject();
        report->setProperty ("tool", "raw-radio-studio");
        report->setProperty ("command", "rebuild-from-record");
        report->setProperty ("root", root.getFullPathName());
        report->setProperty ("editFile", editFile.getFullPathName());
        report->setProperty ("ok", ok);
        report->setProperty ("error", error);
        report->setProperty ("tracksBefore", tracksBefore);
        report->setProperty ("tracksAfter", tracksAfter);

        juce::Array<juce::var> list;

        for (auto& name : backups)
            list.add (name);

        report->setProperty ("backups", juce::var (list));

        std::cout << juce::JSON::toString (juce::var (report), true) << std::endl;
        std::cout.flush();
        std::_Exit (ok ? 0 : 1);
    }

    int runBenchProject (const juce::String& path, double seconds)
    {
        const juce::ScopedJuceInitialiser_GUI juceInit;

        rrs::AudioEngine audio (true);
        rrs::Session session (audio);

        const juce::File target (path);
        const auto started = juce::Time::getMillisecondCounterHiRes();
        bool opened = false;

        if (target.isDirectory())
        {
            const auto loaded = rrs::StudioProject::load (target);

            if (loaded.success)
                opened = session.openConcertSession (*loaded.project);
        }
        else if (target.existsAsFile())
        {
            opened = session.open (target);
        }
        else
        {
            target.getParentDirectory().createDirectory();
            opened = session.createNew (target);
        }

        const auto openMs = juce::Time::getMillisecondCounterHiRes() - started;

        if (! opened)
        {
            std::cerr << "error: " << session.getLastError() << std::endl;
            return 1;
        }

        for (int i = 0; i < 50; ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

        // First sound (only measurable with a device).
        double firstSoundMs = -1.0;

        if (audio.hasActiveDevice())
        {
            const auto playStart = juce::Time::getMillisecondCounterHiRes();
            session.play();

            for (int i = 0; i < 150; ++i)
            {
                juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
                const auto reading = session.readMasterMeter();

                if (reading.peakDb[0] > -60.0f || reading.peakDb[1] > -60.0f)
                {
                    firstSoundMs = juce::Time::getMillisecondCounterHiRes() - playStart;
                    break;
                }
            }

            session.stop();
        }

        // Simulated scroll over a GROWING session: the span must not change.
        using namespace rrs::timeline_view;
        auto view = fitAll (60.0, true);
        const auto span0 = view.spanSeconds;
        bool spanStable = true;

        const auto scrollStart = juce::Time::getMillisecondCounterHiRes();

        for (int frame = 0; frame < 600; ++frame)
        {
            const auto length = 60.0 + (double) frame;          // session grows
            view = clamp (view, length);
            view = followPlayhead (view, 55.0 + (double) frame * 0.05, length);

            if (std::abs (view.spanSeconds - span0) > 1.0e-9)
                spanStable = false;
        }

        const auto scrollMs = juce::Time::getMillisecondCounterHiRes() - scrollStart;

        // Simulated zoom churn.
        const auto zoomStart = juce::Time::getMillisecondCounterHiRes();

        for (int i = 0; i < 1000; ++i)
            view = zoomAt (view, (i % 2) == 0 ? 1.03 : 1.0 / 1.03, 10.0, 600.0);

        const auto zoomMs = juce::Time::getMillisecondCounterHiRes() - zoomStart;

        auto* report = new juce::DynamicObject();
        report->setProperty ("tool", "raw-radio-studio");
        report->setProperty ("command", "bench-project");
        report->setProperty ("path", path);
        report->setProperty ("seconds", seconds);
        report->setProperty ("opened", opened);
        report->setProperty ("deviceOpened", audio.hasActiveDevice());
        report->setProperty ("tracks", session.getNumAudioTracks());
        report->setProperty ("editLengthSeconds",
                             session.getEdit() != nullptr ? session.getEdit()->getLength().inSeconds() : 0.0);
        report->setProperty ("openMs", openMs);
        report->setProperty ("firstSoundMs", firstSoundMs);
        report->setProperty ("spanSeconds", span0);
        report->setProperty ("spanStableWhileGrowing", spanStable);
        report->setProperty ("scrollFrames", 600);
        report->setProperty ("scrollMathMs", scrollMs);
        report->setProperty ("scrollFps", scrollMs > 0.0 ? 600.0 / (scrollMs / 1000.0) : 0.0);
        report->setProperty ("zoomOps", 1000);
        report->setProperty ("zoomMathMs", zoomMs);
        report->setProperty ("zoomOpsPerSec", zoomMs > 0.0 ? 1000.0 / (zoomMs / 1000.0) : 0.0);

        std::cout << juce::JSON::toString (juce::var (report), true) << std::endl;
        std::cout.flush();
        std::_Exit (0);
    }

    int runSelfTestInputs (const juce::String& path, double seconds,
                           const juce::String& deviceSubstring = {},
                           bool allowMonitor = false)
    {
        const juce::ScopedJuceInitialiser_GUI juceInit;

        rrs::AudioEngine audio (true);
        rrs::Session session (audio);

        const juce::File target (path);
        bool opened = false;

        if (target.isDirectory())
        {
            const auto loaded = rrs::StudioProject::load (target);

            if (! loaded.success)
            {
                std::cerr << "error: " << loaded.error << std::endl;
                return 1;
            }

            opened = session.openConcertSession (*loaded.project);
        }
        else if (target.existsAsFile())
        {
            opened = session.open (target);
        }
        else
        {
            target.getParentDirectory().createDirectory();
            opened = session.createNew (target);
        }

        if (! opened)
        {
            std::cerr << "error: " << session.getLastError() << std::endl;
            return 1;
        }

        if (deviceSubstring.isNotEmpty())
        {
            juce::String matched;

            for (auto& name : audio.getInputDeviceNames())
                if (name.containsIgnoreCase (deviceSubstring))
                {
                    matched = name;
                    break;
                }

            if (matched.isEmpty())
            {
                std::cerr << "error: no input device matching \"" << deviceSubstring
                          << "\"\n";
                printAvailableInputDevices (audio);
                return 3;
            }

            if (auto error = audio.applyInputDeviceSetup (matched); error.isNotEmpty())
            {
                std::cerr << "error: could not open input device \"" << matched
                          << "\": " << error << std::endl;
                return 1;
            }
        }
        else if (! session.ensureAudioDeviceOpen())
        {
            // An explicit `--device` was opened above; `ensureAudioDeviceOpen`
            // would re-open the PERSISTED device and silently undo it.
            std::cerr << "[selftest-inputs] no audio device: "
                      << session.getLastError().toStdString() << std::endl;
        }

        // SAFETY (P0): NEVER enable soft monitoring unless explicitly allowed. With
        // a live XR18 and speakers this is an acoustic feedback loop.
        session.setMonitoringEnabled (false);

        const auto settle = []
        {
            for (int i = 0; i < 100; ++i)
                juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
        };

        settle();

        // ALL input slots, not the old first 8: an 18-channel card (XR18) keeps its
        // live inputs on channels the 8-slot snapshot could never show.
        constexpr int maxChannels = rrs::InputLevels::maxChannels;

        auto samplePhase = [&] (double secondsToSample, juce::Array<float>& peaks)
        {
            peaks.resize (maxChannels);
            peaks.fill (0.0f);

            const int ticks = juce::jmax (1, (int) (juce::jmax (0.25, secondsToSample) * 10.0));

            for (int i = 0; i < ticks; ++i)
            {
                juce::MessageManager::getInstance()->runDispatchLoopUntil (100);

                for (int ch = 0; ch < maxChannels; ++ch)
                    peaks.setUnchecked (ch, juce::jmax (peaks[ch], session.peekInputMeter (ch).peak));
            }
        };

        // Each phase is snapshotted RIGHT AFTER its sampling window: reading the
        // diagnostics at the end would only ever report the final state.
        auto takeSnapshot = [&] ()
        {
            const auto diag = session.getInputMeterDiagnostics();

            auto* object = new juce::DynamicObject();
            object->setProperty ("waveInDevices", diag.waveInDevices);
            object->setProperty ("inputDeviceMeters", diag.meterClients);
            object->setProperty ("inputDeviceMeterCount", diag.meterCountSnapshot);
            object->setProperty ("monitoringEnabled", diag.monitoringEnabled);

            juce::Array<juce::var> enabled;

            for (auto value : diag.deviceEnabled)
                enabled.add (value ? 1 : 0);

            object->setProperty ("deviceEnabled", juce::var (enabled));

            juce::Array<juce::var> names;

            for (auto& name : diag.deviceNames)
                names.add (name);

            object->setProperty ("deviceNames", juce::var (names));

            juce::Array<juce::var> slots;

            for (auto value : diag.slots)
                slots.add ((double) value);

            object->setProperty ("slots", juce::var (slots));

            // The SECOND meter source on its own (`deviceSlots` = per-device
            // LevelMeasurer only) plus its plumbing: `deviceChannels` must equal the
            // number of open hardware inputs, otherwise a device's channels are not
            // all metered (the old one-client-channel-0 bug).
            juce::Array<juce::var> deviceSlots;

            for (auto value : diag.deviceSlots)
                deviceSlots.add ((double) value);

            object->setProperty ("deviceSlots", juce::var (deviceSlots));
            object->setProperty ("deviceClients", diag.deviceClients);
            object->setProperty ("deviceChannels", diag.deviceChannels);

            return juce::var (object);
        };

        juce::Array<float> before, afterOff, afterOn;
        juce::var beforeSnapshot, afterOffSnapshot, afterOnSnapshot, afterRepeatSnapshot;
        juce::String sessionsDeviceNamesBefore;

        // Meter phases. Monitoring is OFF by default (P0 safety); the OFF/ON
        // phases only run with `--allow-monitor` (HEADPHONES ONLY).
        juce::Array<float> afterRepeat;
        const auto deviceNames = [] (rrs::AudioEngine& a)
        {
            juce::StringArray names;
            for (int i = 0; i < a.deviceManager().getNumWaveInDevices(); ++i)
                if (auto* d = a.deviceManager().getWaveInDevice (i))
                    names.add (d->getName() + "@" + juce::String (d->getChannels().getNumChannels()));
            return names.joinIntoString ("|");
        };

        sessionsDeviceNamesBefore = deviceNames (audio);

        if (allowMonitor)
        {
            session.setMonitoringEnabled (true);
            settle();
            samplePhase (seconds, before);
            beforeSnapshot = takeSnapshot();

            session.setMonitoringEnabled (false);
            settle();
            samplePhase (seconds, afterOff);
            afterOffSnapshot = takeSnapshot();

            session.setMonitoringEnabled (true);
            settle();
            samplePhase (seconds, afterOn);
            afterOnSnapshot = takeSnapshot();

            for (int i = 0; i < 5; ++i)
            {
                session.setMonitoringEnabled (false);
                juce::MessageManager::getInstance()->runDispatchLoopUntil (120);
                session.setMonitoringEnabled (true);
                juce::MessageManager::getInstance()->runDispatchLoopUntil (120);
            }

            settle();
            samplePhase (seconds, afterRepeat);
            afterRepeatSnapshot = takeSnapshot();
        }
        else
        {
            // Meters must be live with monitoring OFF and must not need any
            // device rebuild: sample once, then re-sample after a while.
            samplePhase (seconds, before);
            beforeSnapshot = takeSnapshot();

            settle();
            samplePhase (seconds, afterOff);
            afterOffSnapshot = takeSnapshot();
        }

        // ---- Recording phases (owner bug: Monitor mid-take stopped the take; and
        // the input trim must change the recorded file) --------------------------
        auto armAllModelTracks = [&]
        {
            // Arm ONLY the first model track: with several armed tracks the same
            // input could be recorded via a duplicate copy, which would hide the
            // trim under test.
            auto model = session.getInputTrackModel();

            for (auto& track : model.getTracks())
                model.setTrackArmed (track.index, track.index == 1);

            session.setInputTrackModel (model);
            session.applyInputTrackModelToEngine();
            settle();
        };

        auto readLatestTake = [&] (int& takeCountOut) -> double
        {
            takeCountOut = 0;

            for (auto& track : session.getInputTrackModel().getTracks())
            {
                if (track.takes.empty())
                    continue;

                const auto file = session.getTakeDirectory().getChildFile (track.takes.back().fileName);

                if (! file.existsAsFile())
                    continue;

                juce::WavAudioFormat wav;
                std::unique_ptr<juce::AudioFormatReader> reader (
                    wav.createReaderFor (new juce::FileInputStream (file), true));

                if (reader == nullptr || reader->lengthInSamples <= 0)
                    continue;

                const auto total = (juce::int64) reader->lengthInSamples;
                double peak = 0.0;

                for (juce::int64 start = 0; start < total; start += 4096)
                {
                    const auto num = (int) juce::jmin ((juce::int64) 4096, total - start);
                    juce::AudioBuffer<float> buffer ((int) reader->numChannels, num);

                    if (! reader->read (&buffer, 0, num, start, true, true))
                        break;

                    peak = juce::jmax (peak, (double) buffer.getMagnitude (0, num));
                }

                takeCountOut = (int) track.takes.size();
                return peak;
            }

            return 0.0;
        };

        struct RecordPhase
        {
            bool started = false;
            bool stillRecordingAfterToggle = false;
            bool toggled = false;
            double seconds = 0.0;
            double peak = 0.0;
            int takeCount = 0;
            juce::Array<float> peaks;
        };

        auto runRecordPhase = [&] (double trimDb, bool toggleMonitor) -> RecordPhase
        {
            RecordPhase phase;

            armAllModelTracks();
            session.setInputTrimDb (1, (float) trimDb);
            settle();
            session.setPositionSeconds (0.0);

            const auto baselineTakes = session.getInputTrackModel().getTracks().empty()
                                           ? 0
                                           : (int) session.getInputTrackModel().getTracks()[0].takes.size();

            phase.started = session.record();

            if (! phase.started)
                return phase;

            phase.peaks.resize (maxChannels);
            phase.peaks.fill (0.0f);

            const auto startMs = juce::Time::currentTimeMillis();
            const auto ticks = juce::jmax (1, (int) (juce::jmax (1.0, seconds) * 10.0));
            bool toggledThisPhase = false;

            for (int i = 0; i < ticks; ++i)
            {
                juce::MessageManager::getInstance()->runDispatchLoopUntil (100);

                for (int ch = 0; ch < maxChannels; ++ch)
                    phase.peaks.setUnchecked (ch, juce::jmax (phase.peaks[ch],
                                                              session.peekInputMeter (ch).peak));

                if (toggleMonitor && ! toggledThisPhase && i + 1 >= ticks / 2)
                {
                    session.setMonitoringEnabled (false);
                    phase.stillRecordingAfterToggle = session.isRecording();
                    session.setMonitoringEnabled (true);
                    phase.toggled = true;
                    toggledThisPhase = true;
                }
            }

            phase.seconds = (juce::Time::currentTimeMillis() - startMs) / 1000.0;
            phase.stillRecordingAfterToggle = phase.stillRecordingAfterToggle || ! toggleMonitor;
            session.stop();

            for (int i = 0; i < 300; ++i)
            {
                session.getEdit()->dispatchPendingUpdatesSynchronously();
                juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

                if (! session.getInputTrackModel().getTracks().empty()
                    && (int) session.getInputTrackModel().getTracks()[0].takes.size() > baselineTakes)
                    break;
            }

            phase.peak = readLatestTake (phase.takeCount);
            return phase;
        };

        const auto neutralTake = runRecordPhase (0.0, allowMonitor);
        const auto trimmedTake = runRecordPhase (-12.0, false);
        session.setInputTrimDb (1, 0.0f);

        auto* recording = new juce::DynamicObject();
        recording->setProperty ("started", neutralTake.started);
        recording->setProperty ("toggledMonitor", neutralTake.toggled);
        recording->setProperty ("stillRecordingAfterToggle", neutralTake.stillRecordingAfterToggle);
        recording->setProperty ("seconds", neutralTake.seconds);
        recording->setProperty ("takePeak", neutralTake.peak);
        recording->setProperty ("takePeakDb", (double) juce::Decibels::gainToDecibels ((float) neutralTake.peak, -100.0f));
        recording->setProperty ("takeCount", neutralTake.takeCount);

        juce::Array<juce::var> duringPeaks;

        for (auto v : neutralTake.peaks)
            duringPeaks.add ((double) v);

        recording->setProperty ("peaksDuringRecord", juce::var (duringPeaks));

        auto* trim = new juce::DynamicObject();
        trim->setProperty ("trimDb", -12.0);
        trim->setProperty ("peakAtZeroDb", (double) neutralTake.peak);
        trim->setProperty ("peakAtTrimDb", (double) trimmedTake.peak);
        trim->setProperty ("deltaDb",
                           (double) juce::Decibels::gainToDecibels ((float) (trimmedTake.peak / juce::jmax (1.0e-9, neutralTake.peak)), -100.0f));
        trim->setProperty ("takeCount", trimmedTake.takeCount);
        trim->setProperty ("started", trimmedTake.started);
        trim->setProperty ("seconds", trimmedTake.seconds);

        auto* report = new juce::DynamicObject();
        report->setProperty ("tool", "raw-radio-studio");
        report->setProperty ("command", "selftest-inputs");
        report->setProperty ("recording", juce::var (recording));
        report->setProperty ("trim", juce::var (trim));
        report->setProperty ("path", path);
        report->setProperty ("seconds", seconds);
        report->setProperty ("deviceRequested", deviceSubstring);
        report->setProperty ("allowMonitor", allowMonitor);
        report->setProperty ("monitorSkipped", ! allowMonitor);
        report->setProperty ("softMonitorEverEnabled", false);
        report->setProperty ("devicesRecreated",
                             sessionsDeviceNamesBefore != deviceNames (audio));
        report->setProperty ("deviceOpened", audio.hasActiveDevice());
        report->setProperty ("deviceName", audio.getCurrentDeviceName());
        report->setProperty ("sampleRate", audio.getCurrentSampleRate());

        auto addPeaks = [&] (const juce::String& prefix, const juce::Array<float>& peaks)
        {
            juce::Array<juce::var> channels;

            for (int ch = 0; ch < peaks.size(); ++ch)
            {
                auto* entry = new juce::DynamicObject();
                entry->setProperty ("input", ch + 1);
                entry->setProperty ("peak", (double) peaks[ch]);
                entry->setProperty ("peakDb", (double) juce::Decibels::gainToDecibels (peaks[ch], -100.0f));
                channels.add (juce::var (entry));
            }

            report->setProperty (prefix, juce::var (channels));
        };

        addPeaks ("peaksBefore", before);
        addPeaks ("peaksAfterOff", afterOff);
        addPeaks ("peaksAfterOn", afterOn);
        addPeaks ("peaksAfterRepeat", afterRepeat);

        report->setProperty ("before", beforeSnapshot);
        report->setProperty ("afterOff", afterOffSnapshot);
        report->setProperty ("afterOn", allowMonitor ? afterOnSnapshot : juce::var());
        report->setProperty ("afterRepeat", allowMonitor ? afterRepeatSnapshot : juce::var());

        std::cout << juce::JSON::toString (juce::var (report), true) << std::endl;
        std::cout.flush();

        std::_Exit (0);
    }

    int runRecordConcertSession (const juce::String& destination,
                                 const juce::StringArray& roles,
                                 const juce::String& concert,
                                 const juce::String& slug,
                                 const juce::String& preset,
                                 double seconds,
                                 double churnAfterSeconds = 0.0,
                                 double durationLimitSeconds = 0.0,
                                 double deviceLossAfterSeconds = 0.0)
    {
        const juce::ScopedJuceInitialiser_GUI juceInit;

        rrs::AudioEngine audio (true);
        rrs::Session session (audio);

        if (! audio.hasActiveDevice() || audio.getNumActiveInputChannels() <= 0)
        {
            std::cerr << "error: no audio input device is open ("
                      << audio.getLastError() << ")\n";
            return 1;
        }

        const int deviceChannels = audio.getNumActiveInputChannels();

        rrs::ConcertSessionRequest request;
        request.parentDirectory = juce::File (destination);
        request.concert = concert;
        request.slug = slug;
        request.presetId = preset;
        request.roles = roles;
        request.synchronousHashes = true;   // the CLI exits right after finalize
        request.durationLimitSeconds = durationLimitSeconds;

        if (request.roles.isEmpty())
        {
            auto presetRoles = rrs::ConcertSessionPlan::presetRoles (preset);

            if (presetRoles.size() == deviceChannels)
                request.roles = presetRoles;
            else
                for (int i = 1; i <= deviceChannels; ++i)
                    request.roles.add (rrs::ConcertSessionPlan::defaultRole (i));
        }

        if (! session.beginConcertRecording (request))
        {
            std::cerr << "error: " << session.getLastError() << std::endl;
            return 1;
        }

        const auto root = session.getConcertSessionRoot();

        std::cout << "record-session: " << root.getFullPathName()
                  << " (" << request.roles.size() << " ch, 48 kHz, 24-bit mono)" << std::endl;

        // Wait for the engine to settle (wave-device list built, tracks armed,
        // sample rate known): starting a concert take inside the asynchronous
        // device-list rebuild makes Tracktion rebuild the playback graph and
        // discard the recording (it deletes the take file). Device init can take
        // seconds on a cold start, hence the generous bound.
        for (int i = 0; i < 600 && ! session.isConcertRecordingReady(); ++i)
        {
            if (i == 0)
                std::cout << "record-session: waiting for the audio device to settle..." << std::endl;

            juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
        }

        if (! session.isConcertRecordingReady())
        {
            std::cerr << "error: the audio device did not settle: " << session.getLastError() << std::endl;
            return 1;
        }

        if (! session.record())
        {
            std::cerr << "error: " << session.getLastError() << std::endl;
            return 1;
        }

        // `--seconds` counts RECORDED time, not wall-clock time since the call:
        // the first frame is what matters (the engine may still be flushing the
        // device/graph). Wait for the first frame, then start the window.
        for (int i = 0; i < 300; ++i)
        {
            const auto* live = session.getConcertRecorder();

            if (live != nullptr && live->getTakeFrames() > 0)
                break;

            juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
        }

        const auto* startedRecorder = session.getConcertRecorder();
        const auto startedAt = (startedRecorder != nullptr && startedRecorder->getTakeFrames() > 0)
                                   ? juce::Time::getMillisecondCounterHiRes()
                                   : 0.0;

        if (startedAt <= 0.0)
            std::cerr << "warning: no audio frames reached the disk; finalizing an empty take"
                      << std::endl;

        const auto deadline = (startedAt > 0.0 ? startedAt
                                               : juce::Time::getMillisecondCounterHiRes())
                            + juce::jmax (0.5, seconds) * 1000.0;

        // Diagnostic (`--churn-after <s>`): force the engine's own mid-take context
        // rebuild, which is what discards a running recording on real hardware
        // (`DeviceManager::reloadAllContextDevices()`); the recorder must restart
        // the take into a new segment and keep every sample.
        double churnAt = 0.0;

        if (churnAfterSeconds > 0.0 && startedAt > 0.0)
        {
            churnAt = startedAt + churnAfterSeconds * 1000.0;
            std::cout << "record-session: simulating a context rebuild after "
                      << churnAfterSeconds << " s" << std::endl;
        }

        bool churnDone = false;

        // Diagnostic (`--simulate-device-loss-after <s>`): close the audio device
        // mid-take, the way an unplug/driver drop looks to the app.
        double lossAt = 0.0;

        if (deviceLossAfterSeconds > 0.0 && startedAt > 0.0)
        {
            lossAt = startedAt + deviceLossAfterSeconds * 1000.0;
            std::cout << "record-session: simulating a device loss after "
                      << deviceLossAfterSeconds << " s" << std::endl;
        }

        bool lossDone = false;

        // Stop at the end of the window, or as soon as the session is finalized
        // (the engine can end a take on its own when it reloads the device list).
        while (! session.hasConcertTake() && juce::Time::getMillisecondCounterHiRes() < deadline)
        {
            if (lossAt > 0.0 && ! lossDone && juce::Time::getMillisecondCounterHiRes() >= lossAt)
            {
                lossDone = true;
                audio.deviceManager().closeDevices();
                std::cout << "record-session: audio device closed" << std::endl;
            }

            if (churnAt > 0.0 && ! churnDone && juce::Time::getMillisecondCounterHiRes() >= churnAt)
            {
                churnDone = true;

                // `setDefaultMidiInDevice` -> rescanMidiDeviceList() +
                // reloadAllContextDevices(): exactly the engine path that discards
                // a running recording (`EditPlaybackContext::releaseDeviceList`).
                // A MIDI toggle is used instead of an audio-device switch so the
                // audio device itself stays healthy on a loopback card.
                auto& dm = audio.deviceManager();
                bool injected = false;

                const auto currentMidi = dm.getDefaultMidiInDeviceID();

                for (int i = 0; i < dm.getNumMidiInDevices() && ! injected; ++i)
                    if (auto device = dm.getMidiInDevice (i))
                        if (device->isEnabled() && device->getDeviceID() != currentMidi)
                        {
                            dm.setDefaultMidiInDevice (device->getDeviceID());
                            injected = true;
                        }

                if (! injected)
                {
                    const auto current = dm.getDefaultWaveInDeviceID();
                    juce::String other;

                    for (int i = 0; i < dm.getNumWaveInDevices() && other.isEmpty(); ++i)
                        if (auto* device = dm.getWaveInDevice (i))
                            if (device->isEnabled() && device->getDeviceID() != current)
                                other = device->getDeviceID();

                    if (other.isNotEmpty())
                        dm.setDefaultWaveInDevice (other);
                }

                std::cout << "record-session: context rebuild injected" << std::endl;
            }

            juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
        }

        session.stop();

        for (int i = 0; i < 100 && ! session.hasConcertTake(); ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (100);

        // Snapshot the take BEFORE closing: `close()` drops the recorder.
        const auto* recorder = session.getConcertRecorder();
        const bool finalized = session.hasConcertTake();
        const auto takeFrames = recorder != nullptr ? recorder->getTakeFrames() : (juce::int64) 0;
        const int xruns = recorder != nullptr ? recorder->getXrunCount() : 0;
        const bool interrupted = recorder != nullptr && recorder->wasInterrupted();
        const int restarts = recorder != nullptr ? recorder->getRestartCount() : 0;
        const int segments = recorder != nullptr ? recorder->getSegmentIndex() : 0;
        const juce::int64 gapsTotal = recorder != nullptr ? recorder->getGapsTotalFrames() : 0;
        const juce::int64 trimmed = recorder != nullptr ? recorder->getTrimmedFrames() : 0;
        const juce::int64 preallocated = recorder != nullptr ? recorder->getPreallocatedBytes() : 0;
        const bool deviceLost = recorder != nullptr && recorder->wasDeviceLost();

        juce::Array<juce::var> gaps;

        if (recorder != nullptr)
            for (auto& gap : recorder->getGaps())
            {
                auto* entry = new juce::DynamicObject();
                entry->setProperty ("startFrame", gap.startFrame);
                entry->setProperty ("frames", gap.frames);
                entry->setProperty ("seconds", (double) gap.frames / 48000.0);
                gaps.add (juce::var (entry));
            }

        auto* report = new juce::DynamicObject();
        report->setProperty ("tool", "raw-radio-studio");
        report->setProperty ("command", "record-session");
        report->setProperty ("ok", finalized);
        report->setProperty ("root", root.getFullPathName());
        report->setProperty ("recordJson", root.getChildFile ("record.json").getFullPathName());
        report->setProperty ("journal", root.getChildFile ("journal.jsonl").getFullPathName());
        report->setProperty ("channels", (int) request.roles.size());
        report->setProperty ("frames", takeFrames);
        report->setProperty ("seconds", (double) takeFrames / 48000.0);
        report->setProperty ("xruns", xruns);
        report->setProperty ("xrunsTotal", xruns);
        report->setProperty ("gapsTotalFrames", gapsTotal);
        report->setProperty ("trimmedFrames", trimmed);
        report->setProperty ("preallocatedBytes", preallocated);
        report->setProperty ("deviceLost", deviceLost);
        report->setProperty ("interrupted", interrupted);
        report->setProperty ("restarts", restarts);
        // The STUDIO-side cause (`record.json`'s enum is closed by the cm schema):
        // `device-lost` only for a real loss, otherwise `interrupted`/`gap`/
        // `take-restart`/`channel-error`, empty for a clean take. `xruns` are NOT a cause
        // (review M2: they are telemetry — a stalled message thread also produces them).
        report->setProperty ("degradedCause",
                             recorder != nullptr ? recorder->getDegradedCause() : juce::String());

        // The startup restart is not a degradation, but its cost is stated: frames lost to
        // a gap that ended inside the recorder's startup window (`record.json` cannot carry
        // this — its `summary` is closed by the cm schema).
        const auto startGapFrames = recorder != nullptr ? recorder->getStartGapFrames() : 0;
        report->setProperty ("startGapFrames", startGapFrames);
        report->setProperty ("startGapSeconds", (double) startGapFrames / 48000.0);
        report->setProperty ("segments", segments);
        report->setProperty ("gaps", juce::var (gaps));
        report->setProperty ("finalized", finalized);

        std::cout << juce::JSON::toString (juce::var (report), true) << std::endl;

        // Headless diagnostic: every artefact (segments assembled, record.json
        // written atomically, journal flushed) is already on disk, so skip the
        // engine teardown. After a mid-take device-list rebuild the pinned engine
        // can deadlock while destroying its playback context on some ALSA cards,
        // which would hang this one-shot command.
        std::cout.flush();
        std::fflush (nullptr);
        std::_Exit (finalized ? 0 : 1);
    }
}

class RawRadioStudioApplication final : public juce::JUCEApplication
{
public:
    RawRadioStudioApplication() = default;

    const juce::String getApplicationName() override    { return "raw-radio-studio"; }
    const juce::String getApplicationVersion() override { return RAW_RADIO_STUDIO_VERSION; }

    // Single instance: the session lock (AppPaths::lockFile) and the recordings
    // folder are app-global, so a second instance would clobber the first's
    // crash-recovery sentinel. A second launch forwards to the running instance
    // (see anotherInstanceStarted) and exits.
    bool moreThanOneInstanceAllowed() override          { return false; }

    void initialise (const juce::String& commandLine) override
    {
        // Keep the Tracktion Engine module genuinely linked (Epic 0 compatibility).
        juce::ignoreUnused (tracktion::Engine::getVersion());

        std::cout << versionBanner() << std::endl;

        // Headless smoke path: print and exit without creating a window.
        const auto args = juce::StringArray::fromTokens (commandLine, true);

        if (args.contains ("--version"))
        {
            quit();
            return;
        }

        // Brand theme: register the vendored Inter / JetBrains Mono typefaces and
        // install the RAW Radio LookAndFeel before any window (and therefore
        // before any child component) is created.
        rrs::brand::initialiseFonts();

        brandLookAndFeel = std::make_unique<rrs::BrandLookAndFeel>();
        brandLookAndFeel->setDefaultSansSerifTypeface (
            rrs::brand::getTypeface (rrs::brand::FontFamily::Inter, rrs::brand::FontWeight::Regular));
        juce::LookAndFeel::setDefaultLookAndFeel (brandLookAndFeel.get());

        mainWindow = std::make_unique<MainWindow>();
    }

    void shutdown() override
    {
        // Destroy the window (and its components) before the LookAndFeel it
        // resolves colours from.
        mainWindow.reset();
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
        brandLookAndFeel.reset();
    }

    void systemRequestedQuit() override
    {
        // Route every quit source (Cmd+Q, the app menu, or the window's close
        // button, which funnels through here) through the same unsaved-changes
        // guard New/Open/Close use, so quitting can no longer silently discard
        // unsaved work. The guard is async (a native Save/Discard/Cancel prompt),
        // so `quit()` runs from its callback, not synchronously here.
        if (mainWindow != nullptr)
            mainWindow->requestQuit();
        else
            quit();
    }

    void anotherInstanceStarted (const juce::String&) override {}

private:
    class MainWindow final : public juce::DocumentWindow
    {
    public:
        MainWindow()
            : juce::DocumentWindow ("raw-radio-studio",
                                    juce::Desktop::getInstance().getDefaultLookAndFeel()
                                        .findColour (juce::ResizableWindow::backgroundColourId),
                                    juce::DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);
            content = new rrs::MainComponent();
            setContentOwned (content, true);
            setResizable (true, false);
            // Taller minimum so the arrangement lanes AND the mixer strip both
            // fit below the device panel (Epic 2).
            setResizeLimits (1100, 820, 10000, 10000);
            centreWithSize (1240, 900);
            setVisible (true);
        }

        void closeButtonPressed() override
        {
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
        }

        /** Asks the content component to run its unsaved-changes guard and quit
            (falls back to a plain quit if the content is unavailable). */
        void requestQuit()
        {
            if (content != nullptr)
                content->requestQuit();
            else if (auto* app = juce::JUCEApplication::getInstance())
                app->quit();
        }

    private:
        /** Owned by `setContentOwned`; used only to route a quit request. */
        rrs::MainComponent* content = nullptr;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
    };

    std::unique_ptr<MainWindow> mainWindow;
    std::unique_ptr<rrs::BrandLookAndFeel> brandLookAndFeel;
};

// Custom entry point (macOS/Linux use a plain `main`; Windows is not a target).
//
// We must handle `--version` BEFORE JUCE's single-instance gate: with
// moreThanOneInstanceAllowed()==false, `initialiseApp()` forwards the command
// line to an already-running instance and returns false without ever calling
// initialise(), so the launching process would print nothing. The CI smoke
// contract requires `raw-radio-studio --version` to print the banner and exit 0
// unconditionally - even when another instance is running.
#if ! (JUCE_WINDOWS && ! defined (_CONSOLE))
JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wmissing-prototypes")

juce::JUCEApplicationBase* juce_CreateApplication() { return new RawRadioStudioApplication(); }

int main (int argc, char* argv[])
{
    juce::StringArray args;

    for (int i = 1; i < argc; ++i)
        args.add (juce::String (argv[i]));

    // Plugin-scan child process (FR-MIX-7): Tracktion launches this executable
    // with a "--PluginScan:<pipe>" argument and expects it to connect back. This
    // must happen before JUCE's single-instance gate, which would otherwise
    // forward the command line to the running instance and silently defeat the
    // out-of-process scan. The worker owns its own lifetime and exits the
    // process when the coordinator disconnects.
    {
        juce::String commandLine;

        for (int i = 1; i < argc; ++i)
            commandLine << (i > 1 ? " " : "") << juce::String (argv[i]);

        if (commandLine.trim().startsWith ("--PluginScan:"))
        {
            const juce::ScopedJuceInitialiser_GUI juceInit;

            // If we cannot connect back to the coordinator this is a broken child
            // scan, not a normal launch. Exit non-zero rather than falling through
            // to the single-instance gate and spawning a full GUI instance.
            if (! tracktion::PluginManager::startChildProcessPluginScan (commandLine))
                return 1;

            for (;;)
                juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
        }
    }

    // P4-2 (FR-MST-2/7): a mastering flag is only meaningful for a render. Without
    // `--export-session` or `--export-regions` it is a usage error (exit 2) BEFORE
    // `--version` and every early headless mode (`--measure`, `--list-plugins`,
    // selftests) — never silently swallowed by one of them, and never a surprise
    // GUI launch for `raw-radio-studio --normalise-lufs -14`.
    {
        const auto validation = rrs::exportcli::validateRenderFlagsFromArgs (args);

        if (! validation.ok)
        {
            std::cerr << "error: " << validation.error << std::endl;
            return 2;
        }
    }

    // R7-1: `--export-context` is a standalone read-only export of the open
    // project; without `--open-project` (or mixed with another mode) it is a
    // usage error (exit 2) BEFORE `--version` and every early headless mode.
    {
        const auto validation = rrs::exportcli::validateExportContextFromArgs (args);

        if (! validation.ok)
        {
            std::cerr << "error: " << validation.error << std::endl;
            return 2;
        }
    }

    // `--version` is handled first and unconditionally (see note above).
    if (args.contains ("--version"))
    {
        std::cout << versionBanner() << std::endl;
        return 0;
    }

    // Diagnostic hooks - handled before the single-instance gate, like --version,
    // so they run headless without a window and without forwarding to a running
    // instance. Clearly marked diagnostics, not user-facing features.
    if (args.contains ("--list-devices"))
        return runListDevices();

    if (args.contains ("--selftest-plugin-scan"))
        return runSelfTestPluginScan (args.contains ("--rescan"));

    if (args.contains ("--selftest-time-stretch"))
    {
        const auto index = args.indexOf ("--selftest-time-stretch");

        if (index + 1 >= args.size())
        {
            std::cerr << "error: usage: --selftest-time-stretch <seconds>\n";
            return 2;
        }

        return runSelfTestTimeStretch (args[index + 1]);
    }

    if (args.contains ("--selftest-midi"))
    {
        const auto index = args.indexOf ("--selftest-midi");
        juce::String outputPath;

        if (index + 1 < args.size() && ! args[index + 1].startsWith ("--"))
            outputPath = args[index + 1];

        return runSelfTestMidi (outputPath);
    }

    const bool multitrack = args.contains ("--selftest-multitrack");
    const auto selfTestFlag = multitrack ? juce::String ("--selftest-multitrack")
                                         : juce::String ("--selftest-record");

    if (args.contains ("--selftest-record") || multitrack)
    {
        const auto index = args.indexOf (selfTestFlag);

        if (index + 2 >= args.size())
        {
            std::cerr << "error: usage: " << selfTestFlag << " <seconds> <out.wav> "
                         "[--device \"<name substring>\"]\n";
            return 2;
        }

        const auto secondsText = args[index + 1];
        const auto outputPath  = args[index + 2];

        juce::String deviceSubstring;
        const auto deviceIndex = args.indexOf ("--device");

        if (deviceIndex >= 0 && deviceIndex + 1 < args.size())
            deviceSubstring = args[deviceIndex + 1];

        return runSelfTestRecord (secondsText, outputPath, deviceSubstring, multitrack);
    }

    // `--export-regions` renders the marked regions of an OPENED session, so without
    // `--open-project` there is nothing to export: a usage error, not a silent no-op.
    if (args.contains ("--export-regions") && ! args.contains ("--open-project"))
    {
        std::cerr << "error: --export-regions needs --open-project <project-or-recording-dir>\n";
        return 2;
    }

    // Same rule for the mix recipe: it is applied TO an open session.
    if (args.contains ("--apply-mix") && ! args.contains ("--open-project"))
    {
        std::cerr << "error: --apply-mix needs --open-project <project-or-recording-dir>\n";
        return 2;
    }

    // Coordinator helper (owner request): the identity list a mix recipe is written
    // against. No session and no project - the (out-of-process) scan is the whole job.
    if (args.contains ("--list-plugins"))
    {
        const juce::ScopedJuceInitialiser_GUI juceInit;
        rrs::AudioEngine audio (false);
        rrs::PluginHost host (audio.engine());

        const auto scan = rrs::mixrecipe::ensurePluginsScanned (host, /*needed*/ true);

        for (auto& warning : scan.warnings)
            std::cerr << warning << std::endl;

        if (scan.result == rrs::mixrecipe::ScanResult::timedOut)
            std::cerr << "warning: the plugin scan did not finish within " << scan.timeoutMs
                      << " ms; the list may be incomplete" << std::endl;

        auto plugins = host.getKnownPlugins ({}, rrs::PluginHost::PluginFilter::all);

        std::sort (plugins.begin(), plugins.end(),
                   [] (const juce::PluginDescription& a, const juce::PluginDescription& b)
                   {
                       const auto keyA = a.manufacturerName + " | " + a.name + " | "
                                         + a.pluginFormatName;
                       const auto keyB = b.manufacturerName + " | " + b.name + " | "
                                         + b.pluginFormatName;

                       return keyA.compareIgnoreCase (keyB) < 0;
                   });

        for (auto& plugin : plugins)
            std::cout << plugin.manufacturerName << " | " << plugin.name << " | "
                      << plugin.pluginFormatName << std::endl;

        std::cout << "plugins listed: " << plugins.size() << std::endl;
        return 0;
    }

    // FR-MST-1 measure helper: stream a WAV through the ENGINE's loudness meter and
    // print its readings as JSON. No session, no device: the file is the whole input.
    if (args.contains ("--measure"))
    {
        const auto index = args.indexOf ("--measure");

        if (index + 1 >= args.size() || args[index + 1].startsWith ("--"))
        {
            std::cerr << "error: usage: --measure <file.wav>" << std::endl;
            return 2;
        }

        const auto file = juce::File::getCurrentWorkingDirectory().getChildFile (args[index + 1]);
        const auto measured = rrs::WavExport::measureFile (file);

        if (! measured.valid)
        {
            std::cerr << "error: " << measured.error << std::endl;
            return 1;
        }

        juce::DynamicObject::Ptr root (new juce::DynamicObject());
        root->setProperty ("integratedLufs", measured.integratedLufs);
        root->setProperty ("loudnessRangeLu", measured.loudnessRangeLu);
        root->setProperty ("truePeakDb", measured.truePeakDb);
        root->setProperty ("samplePeakDb", measured.samplePeakDb);
        root->setProperty ("durationSeconds", measured.durationSeconds);
        // FR-MM-17 (docs/MONO_CHECK.md §5): additive mono-fold readings.
        root->setProperty ("monoSumIntegratedLufs", measured.monoSumIntegratedLufs);
        root->setProperty ("monoSumTruePeakDb", measured.monoSumTruePeakDb);
        root->setProperty ("deltaStereoMonoLu", measured.deltaStereoMonoLu);
        std::cout << juce::JSON::toString (juce::var (root.get()), true) << std::endl;
        return 0;
    }

    // `--export-session` renders the whole opened session: it is a session flag.
    if (args.contains ("--export-session") && ! args.contains ("--open-project"))
    {
        std::cerr << "error: --export-session needs --open-project <project-or-recording-dir>"
                  << std::endl;
        return 2;
    }

    if ((args.contains ("--export-multitrack") || args.contains ("--export-stems"))
        && ! args.contains ("--open-project"))
    {
        std::cerr << "error: --export-multitrack/--export-stems need "
                     "--open-project <project-or-recording-dir>" << std::endl;
        return 2;
    }

    if (args.contains ("--open-project"))
    {
        const auto index = args.indexOf ("--open-project");

        const juce::String usage =
            "error: usage: --open-project <project-or-recording-dir> [--verify]\n"
            "                [--add-marker <seconds>]... [--add-region <start:end>]... \n"
            "                [--apply-mix <file.json>] [--export-regions [<dir>]]\n"
            "                [--export-session <file.wav>] [--normalise-lufs <x>]\n"
            "                [--true-peak <x>] [--plain-render] [--mp3 | --no-mp3]\n"
            "                [--mp3-tags <json>]\n"
            "                [--export-multitrack <dir>] [--export-stems <dir> [--include-master]]\n"
            "                [--region <n|label> | --range <a:b>] [--tracks 1,2,7] [--no-scenes]\n"
            "                [--export-context [<file>]]\n"
            "  --verify:                    read-only, prints a JSON report and exits 0/1\n"
            "  --add-marker/--add-region:   author markers after opening (not with --verify),\n"
            "                               seconds only (e.g. 12.5 or 0.5:3.25)\n"
            "  --apply-mix <file.json>:     apply a v1..v5 mix recipe (faders, pans,\n"
            "                               mute/solo, buses+sends, plugins, master gain,\n"
            "                               automation, plugin automation) after opening\n"
            "  --export-regions [<dir>]:    render every marked region to a 24-bit WAV\n"
            "                               plus a 320 kbps MP3 (default) in <dir>\n"
            "                               (default <root>/studio/Renders; needs --open-project)\n"
            "  --export-session <file.wav>: render the WHOLE session to one 24-bit WAV\n"
            "                               plus <file.mp3> (320 kbps CBR, default on)\n"
            "  --mp3 / --no-mp3:            force the MP3 companion on / off for this render\n"
            "                               (default: the session setting, on; WAV is canon)\n"
            "  --mp3-tags <json>:           override ID3 tags for this render:\n"
            "                               {\"title\",\"artist\",\"albumArtist\",\"album\",\n"
            "                               \"genre\",\"year\",\"comment\"}; needs\n"
            "                               --export-session or --export-regions (not --verify);\n"
            "                               title is only valid with --export-session\n"
            "                               (regions use the region label)\n"
            "  --normalise-lufs <x>:        integrated LUFS target (default -13.5);\n"
            "                               needs --export-session or --export-regions\n"
            "  --true-peak <x>:             true-peak ceiling in dBTP (default -1.0);\n"
            "                               needs --export-session or --export-regions\n"
            "  --plain-render:              no normalisation / true-peak limiting (render flag)\n"
            "  --export-multitrack <dir>:   raw slice of the tracks' source clips (per track)\n"
            "  --export-stems <dir>:        processed stems (pre-master; --include-master adds\n"
            "                               the master mix)\n"
            "  --region <n|label> | --range <a:b>: the span for --export-multitrack/--stems\n"
            "                               (needs --open-project); --tracks 1,2,7 picks tracks\n"
            "                               for --export-multitrack/--stems/--export-session/\n"
            "                               --export-regions (cue returns are always kept)\n"
            "  --no-scenes:                 do not apply region mix scenes during export\n"
            "  --export-context [<file>]:   read-only mentor context JSON export (standalone;\n"
            "                               default <root>/studio/mentor/context.json; not\n"
            "                               inside raw/, audiofiles/ or record.json)\n";

        // The path must be a value, not the next flag (`--open-project --verify` used to
        // be treated as the path "--verify" and failed deeper with exit 1).
        if (index + 1 >= args.size() || args[index + 1].startsWith ("--"))
        {
            std::cerr << usage;
            return 2;
        }

        juce::StringArray markerTexts;
        juce::StringArray regionTexts;

        for (int i = 0; i < args.size(); ++i)
        {
            const bool isMarker = args[i] == "--add-marker";
            const bool isRegion = args[i] == "--add-region";

            if (! isMarker && ! isRegion)
                continue;

            if (i + 1 >= args.size())
            {
                std::cerr << usage;
                return 2;
            }

            (isMarker ? markerTexts : regionTexts).add (args[i + 1]);
            ++i; // the value does not parse as a flag
        }

        const auto verify = args.contains ("--verify");

        // Owner request 2026-12-14: `--export-regions [<dir>]` renders every marked
        // region of the opened session. It WRITES, so `--verify` (strictly read-only)
        // refuses it with a usage error before anything is opened.
        const bool exportRegions = args.contains ("--export-regions");
        juce::File exportRegionsDir;
        juce::String applyMixPath;

        // FR-MST-2/3: mastering render options (`--export-regions` and
        // `--export-session`). The defaults are the SPEC's mastering pass (-13.5 LUFS
        // with a -1.0 dBTP ceiling); `--plain-render` restores the old plain render.
        const bool exportSession = args.contains ("--export-session");
        juce::File exportSessionFile;
        const bool plainRender = args.contains ("--plain-render");
        const bool hasNormalise = args.contains ("--normalise-lufs");
        const bool hasTruePeak = args.contains ("--true-peak");
        const bool forceMp3 = args.contains ("--mp3");
        const bool noMp3 = args.contains ("--no-mp3");
        const bool hasMp3Tags = args.contains ("--mp3-tags");
        double normaliseValue = -13.5;
        double truePeakValue = -1.0;

        // Locale-independent parse (shared strict ASCII decimal parser; the
        // global locale must never decide whether `--normalise-lufs` parses).
        auto parseFiniteNumber = [] (const juce::String& text, double& out)
        {
            return rrs::masteringtargets::parseNumeric (text, out);
        };

        // Both flags take an OPTIONAL-OR-REQUIRED value with the SAME rule: the value
        // is the token IMMEDIATELY after the flag and only when it is not another flag.
        // Anything else is the default (regions) / a usage error (mix needs a file) -
        // never a token borrowed from a later flag.
        auto valueAfter = [&args] (const juce::String& flag) -> juce::String
        {
            const auto index = args.indexOf (flag);

            if (index < 0 || index + 1 >= args.size())
                return {};

            const auto next = args[index + 1];
            return next.startsWith ("--") ? juce::String() : next;
        };

        if (args.contains ("--apply-mix"))
        {
            if (verify)
            {
                std::cerr << "error: --verify cannot be combined with --apply-mix\n"
                          << usage;
                return 2;
            }

            applyMixPath = valueAfter ("--apply-mix");

            if (applyMixPath.isEmpty())
            {
                std::cerr << "error: --apply-mix needs a JSON file\n" << usage;
                return 2;
            }
        }

        if (exportRegions)
        {
            if (verify)
            {
                std::cerr << "error: --verify cannot be combined with --export-regions\n"
                          << usage;
                return 2;
            }

            const auto dir = valueAfter ("--export-regions");

            if (dir.isNotEmpty())
                exportRegionsDir = juce::File::getCurrentWorkingDirectory().getChildFile (dir);
        }

        const bool exportContext = args.contains ("--export-context");
        juce::File contextFile;

        if (exportContext)
        {
            // Conflicts with --verify/--apply-mix/authoring/render flags are
            // refused by `validateExportContextFromArgs` before this point.
            const auto path = valueAfter ("--export-context");

            if (path.isNotEmpty())
                contextFile = juce::File::getCurrentWorkingDirectory().getChildFile (path);
        }

        if (forceMp3 && noMp3)
        {
            std::cerr << "error: --mp3 cannot be combined with --no-mp3\n" << usage;
            return 2;
        }

        if (verify && (exportSession || plainRender || hasNormalise || hasTruePeak
                       || forceMp3 || noMp3 || hasMp3Tags))
        {
            std::cerr << "error: --verify cannot be combined with a render/mastering flag "
                         "(--export-session/--normalise-lufs/--true-peak/--plain-render/"
                         "--mp3/--no-mp3/--mp3-tags)\n"
                      << usage;
            return 2;
        }

        rrs::ExportSettingsOverride exportOverride;

        if (forceMp3)
            exportOverride.mp3Mode = rrs::ExportSettingsOverride::Mp3Mode::forceOn;
        else if (noMp3)
            exportOverride.mp3Mode = rrs::ExportSettingsOverride::Mp3Mode::forceOff;

        if (hasMp3Tags)
        {
            const auto tagsJson = valueAfter ("--mp3-tags");

            if (tagsJson.isEmpty())
            {
                std::cerr << "error: --mp3-tags needs a JSON object\n" << usage;
                return 2;
            }

            if (! exportSession && ! exportRegions)
            {
                std::cerr << "error: --mp3-tags needs --export-session or --export-regions\n"
                          << usage;
                return 2;
            }

            juce::String parseError;

            if (! rrs::exportsettings::parseTagsJson (tagsJson, exportOverride.tagsPatch,
                                                      parseError))
            {
                std::cerr << "error: --mp3-tags: " << parseError << std::endl;
                return 2;
            }

            if (exportRegions && exportOverride.tagsPatch.hasTitle)
            {
                std::cerr << "error: --mp3-tags: title is not allowed with --export-regions "
                             "(regions use the region label)" << std::endl;
                return 2;
            }

            exportOverride.hasTags = true;
        }

        if (plainRender && (hasNormalise || hasTruePeak))
        {
            std::cerr << "error: --plain-render cannot be combined with "
                         "--normalise-lufs/--true-peak\n" << usage;
            return 2;
        }

        if (exportSession)
        {
            const auto path = valueAfter ("--export-session");

            if (path.isEmpty())
            {
                std::cerr << "error: --export-session needs a .wav file\n" << usage;
                return 2;
            }

            exportSessionFile = juce::File::getCurrentWorkingDirectory().getChildFile (path);

            if (! exportSessionFile.hasFileExtension ("wav"))
                exportSessionFile = exportSessionFile.withFileExtension ("wav");
        }

        if (hasNormalise
            && (! parseFiniteNumber (valueAfter ("--normalise-lufs"), normaliseValue)
                || normaliseValue > (double) rrs::masteringtargets::maxTargetLufs
                || normaliseValue < (double) rrs::masteringtargets::minTargetLufs))
        {
            std::cerr << "error: --normalise-lufs needs a target in -70 .. 0 LUFS\n" << usage;
            return 2;
        }

        if (hasTruePeak
            && (! parseFiniteNumber (valueAfter ("--true-peak"), truePeakValue)
                || truePeakValue > (double) rrs::masteringtargets::maxCeilingDb
                || truePeakValue < (double) rrs::masteringtargets::minCeilingDb))
        {
            std::cerr << "error: --true-peak needs a ceiling in -30 .. 0 dBTP\n" << usage;
            return 2;
        }

        rrs::masteringtargets::CliOverrides masteringOverrides;
        masteringOverrides.plainRender = plainRender;

        if (hasNormalise)
        {
            masteringOverrides.hasNormalise = true;
            masteringOverrides.normaliseTarget = (float) normaliseValue;
        }

        if (hasTruePeak)
        {
            masteringOverrides.hasTruePeak = true;
            masteringOverrides.truePeakCeiling = (float) truePeakValue;
        }

        CliExportRequest request;
        request.exportRegions = exportRegions;
        request.regionsDir = exportRegionsDir;
        request.applyMixPath = applyMixPath;
        request.exportSessionFile = exportSessionFile;
        request.masteringOverrides = masteringOverrides;
        request.exportContext = exportContext;
        request.contextFile = contextFile;
        request.exportOverride = exportOverride;

        const bool exportMultitrack = args.contains ("--export-multitrack");
        const bool exportStems = args.contains ("--export-stems");
        const bool includeMaster = args.contains ("--include-master");
        const bool hasRegionFlag = args.contains ("--region");
        const bool hasRangeFlag = args.contains ("--range");
        const bool hasTracksFlag = args.contains ("--tracks");
        const bool noScenes = args.contains ("--no-scenes");

        if (verify && (exportMultitrack || exportStems || includeMaster || hasRegionFlag
                       || hasRangeFlag || hasTracksFlag || noScenes))
        {
            std::cerr << "error: --verify cannot be combined with an export flag "
                         "(--export-multitrack/--export-stems/--region/--range/--tracks/"
                         "--include-master/--no-scenes)\n" << usage;
            return 2;
        }

        if (exportMultitrack && exportStems)
        {
            std::cerr << "error: --export-multitrack and --export-stems are separate runs\n"
                      << usage;
            return 2;
        }

        if (includeMaster && ! exportStems)
        {
            std::cerr << "error: --include-master only applies to --export-stems\n" << usage;
            return 2;
        }

        if ((hasRegionFlag || hasRangeFlag) && ! exportMultitrack && ! exportStems)
        {
            std::cerr << "error: --region/--range only apply to --export-multitrack "
                         "or --export-stems\n" << usage;
            return 2;
        }

        if (hasTracksFlag && ! exportMultitrack && ! exportStems && ! exportSession
            && ! exportRegions)
        {
            std::cerr << "error: --tracks only applies to "
                         "--export-multitrack/--export-stems/--export-session/"
                         "--export-regions\n" << usage;
            return 2;
        }

        if (exportMultitrack)
        {
            const auto dir = valueAfter ("--export-multitrack");

            if (dir.isEmpty())
            {
                std::cerr << "error: --export-multitrack needs a directory\n" << usage;
                return 2;
            }

            request.multitrackDir = juce::File::getCurrentWorkingDirectory().getChildFile (dir);
        }

        if (exportStems)
        {
            const auto dir = valueAfter ("--export-stems");

            if (dir.isEmpty())
            {
                std::cerr << "error: --export-stems needs a directory\n" << usage;
                return 2;
            }

            request.stemsDir = juce::File::getCurrentWorkingDirectory().getChildFile (dir);
        }

        request.includeMaster = includeMaster;
        request.applyScenes = ! noScenes;

        if (hasRegionFlag && hasRangeFlag)
        {
            std::cerr << "error: --region and --range are mutually exclusive\n" << usage;
            return 2;
        }

        if (hasRegionFlag)
        {
            request.regionSelector = valueAfter ("--region");

            if (request.regionSelector.isEmpty())
            {
                std::cerr << "error: --region needs a 1-based region number or a label\n"
                          << usage;
                return 2;
            }
        }

        if (hasRangeFlag)
        {
            if (! rrs::exportsel::parseRange (valueAfter ("--range"), request.rangeStart,
                                              request.rangeEnd))
            {
                std::cerr << "error: --range needs <start:end> in seconds with end > start\n"
                          << usage;
                return 2;
            }

            request.hasRange = true;
        }

        if (hasTracksFlag
            && ! rrs::exportsel::parseTrackList (valueAfter ("--tracks"), request.trackNumbers))
        {
            std::cerr << "error: --tracks needs 1-based track numbers, e.g. 1,2,7\n" << usage;
            return 2;
        }

        // C3: authoring flags WRITE into the project; `--verify` is strictly
        // read-only, so the combination is a usage error (exit 2), not a write.
        if (verify && (! markerTexts.isEmpty() || ! regionTexts.isEmpty()))
        {
            std::cerr << "error: --verify cannot be combined with --add-marker/--add-region\n"
                      << usage;
            return 2;
        }

        // M1: STRICT validation BEFORE any open/write. A typo is exit 2 and the project
        // is not touched at all (the old `getDoubleValue` path silently accepted "e",
        // "1:2", "1.2.3", "+" and "-" and wrote a marker anyway).
        std::vector<double> markerTimes;
        std::vector<std::pair<double, double>> regions;

        for (auto& text : markerTexts)
        {
            double seconds = 0.0;

            if (! parseNonNegativeSeconds (text, seconds))
            {
                std::cerr << "error: --add-marker needs a time in seconds, got \"" << text
                          << "\"\n" << usage;
                return 2;
            }

            markerTimes.push_back (seconds);
        }

        for (auto& text : regionTexts)
        {
            juce::StringArray bounds;
            bounds.addTokens (text, ":", "");
            double start = 0.0;
            double end = 0.0;

            if (bounds.size() != 2 || ! parseNonNegativeSeconds (bounds[0], start)
                || ! parseNonNegativeSeconds (bounds[1], end))
            {
                std::cerr << "error: --add-region needs <start:end> in seconds, got \""
                          << text << "\"\n" << usage;
                return 2;
            }

            regions.emplace_back (start, end);
        }

        return runOpenConcertProject (args[index + 1], verify, markerTimes, regions, request);
    }

    if (args.contains ("--selftest-concert-session"))
    {
        const auto index = args.indexOf ("--selftest-concert-session");

        if (index + 1 >= args.size())
        {
            std::cerr << "error: usage: --selftest-concert-session <dest-folder> [--roles a,b,c]\n";
            return 2;
        }

        juce::StringArray roles;
        const auto rolesIndex = args.indexOf ("--roles");

        if (rolesIndex >= 0 && rolesIndex + 1 < args.size())
        {
            roles.addTokens (args[rolesIndex + 1], ",;", "");
            roles.trim();
            roles.removeEmptyStrings();
        }

        return runSelfTestConcertSession (args[index + 1], roles);
    }

    if (args.contains ("--rebuild-from-record"))
    {
        const auto index = args.indexOf ("--rebuild-from-record");

        if (index + 1 >= args.size())
        {
            std::cerr << "error: usage: --rebuild-from-record <concert-root>\n";
            return 2;
        }

        return runRebuildFromRecord (args[index + 1]);
    }

    if (args.contains ("--bench-project"))
    {
        const auto index = args.indexOf ("--bench-project");

        if (index + 1 >= args.size())
        {
            std::cerr << "error: usage: --bench-project <session-dir|file.tracktionedit> "
                         "[--seconds 3]\n";
            return 2;
        }

        double seconds = 3.0;
        const auto secondsIndex = args.indexOf ("--seconds");

        if (secondsIndex >= 0 && secondsIndex + 1 < args.size())
            seconds = args[secondsIndex + 1].getDoubleValue();

        return runBenchProject (args[index + 1], seconds);
    }

    if (args.contains ("--selftest-inputs"))
    {
        const auto index = args.indexOf ("--selftest-inputs");

        if (index + 1 >= args.size())
        {
            std::cerr << "error: usage: --selftest-inputs <session-dir|file.tracktionedit> "
                         "[--seconds 3] [--device \"<substr>\"] [--allow-monitor] "
                         "(monitor phases are HEADPHONES ONLY)\n";
            return 2;
        }

        double seconds = 3.0;
        const auto secondsIndex = args.indexOf ("--seconds");

        if (secondsIndex >= 0 && secondsIndex + 1 < args.size())
            seconds = args[secondsIndex + 1].getDoubleValue();

        juce::String deviceSubstring;
        const auto deviceIndex = args.indexOf ("--device");

        if (deviceIndex >= 0 && deviceIndex + 1 < args.size())
            deviceSubstring = args[deviceIndex + 1];

        return runSelfTestInputs (args[index + 1], seconds, deviceSubstring,
                                  args.contains ("--allow-monitor"));
    }

    if (args.contains ("--selftest-playback"))
    {
        const auto index = args.indexOf ("--selftest-playback");

        if (index + 1 >= args.size())
        {
            std::cerr << "error: usage: --selftest-playback <session-dir|file.wav> [--seconds 3]\n";
            return 2;
        }

        double seconds = 3.0;
        const auto secondsIndex = args.indexOf ("--seconds");

        if (secondsIndex >= 0 && secondsIndex + 1 < args.size())
            seconds = args[secondsIndex + 1].getDoubleValue();

        return runSelfTestPlayback (args[index + 1], seconds);
    }

    if (args.contains ("--record-session"))
    {
        const auto index = args.indexOf ("--record-session");

        if (index + 1 >= args.size())
        {
            std::cerr << "error: usage: --record-session <dest-folder> [--roles a,b,c] "
                         "[--concert \"Name\"] [--slug folder] [--preset band-18] [--seconds 10] "
                         "[--churn-after <s>]\n";
            return 2;
        }

        const auto destination = args[index + 1];

        auto valueAfter = [&args] (const juce::String& flag)
        {
            const auto flagIndex = args.indexOf (flag);

            if (flagIndex < 0 || flagIndex + 1 >= args.size())
                return juce::String();

            return args[flagIndex + 1];
        };

        juce::StringArray roles;
        const auto rolesText = valueAfter ("--roles");

        if (rolesText.isNotEmpty())
        {
            roles.addTokens (rolesText, ",;", "");
            roles.trim();
            roles.removeEmptyStrings();
        }

        const auto concert = valueAfter ("--concert");
        const auto secondsText = valueAfter ("--seconds");
        const double seconds = secondsText.isNotEmpty() ? secondsText.getDoubleValue() : 10.0;

        const auto churnText = valueAfter ("--churn-after");
        const double churnAfter = churnText.isNotEmpty() ? churnText.getDoubleValue() : 0.0;

        const auto limitText = valueAfter ("--duration-limit");
        const double durationLimit = limitText.isNotEmpty() ? limitText.getDoubleValue() : 0.0;

        const auto lossText = valueAfter ("--simulate-device-loss-after");
        const double lossAfter = lossText.isNotEmpty() ? lossText.getDoubleValue() : 0.0;

        return runRecordConcertSession (destination, roles,
                                        concert.isNotEmpty() ? concert : juce::String ("Concert"),
                                        valueAfter ("--slug"),
                                        valueAfter ("--preset"),
                                        seconds,
                                        churnAfter,
                                        durationLimit,
                                        lossAfter);
    }

    juce::JUCEApplicationBase::createInstance = &juce_CreateApplication;
    return juce::JUCEApplicationBase::main (argc, (const char**) argv);
}

JUCE_END_IGNORE_WARNINGS_GCC_LIKE
#else
START_JUCE_APPLICATION (RawRadioStudioApplication)
#endif
