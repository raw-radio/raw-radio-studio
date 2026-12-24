// raw-radio-studio — audio engine + device selection (Epic 1).

#include "AudioEngine.h"

#include "DeviceError.h"
#include "DeviceSelection.h"
#include "AbReferencePlugin.h"
#include "InputChannelPlan.h"
#include "LoudnessMeterPlugin.h"
#include "MonitorLimiterPlugin.h"
#include "TrackGainStagePlugin.h"
#include "ui/BrandColours.h"

#include <cmath>
#include <iostream>

namespace rrs
{
    namespace te = tracktion;

    namespace
    {
        /** A PropertyStorage that keeps a headless test Engine away from the
            developer's real user settings.

            Tracktion persists global preferences (notably `countInMode`) in the
            shared per-user `Settings.xml`, and `Edit::getCountInMode()` reads
            them back for every new edit. A stale GUI value would therefore
            silently change a headless integration test's outcome: a record test
            that pumps less audio than the saved count-in length captures nothing
            and sees zero recorded clips. Tracktion's tests are supposed to be
            hermetic (`AudioEngine(false)` already suppresses device
            auto-initialisation), so give each test engine its own throwaway
            prefs folder and remove it on teardown. The production path
            (`useAudioDevices == true`) still uses the real user settings. */
        class IsolatedPropertyStorage final : public te::PropertyStorage
        {
        public:
            IsolatedPropertyStorage()
                : te::PropertyStorage ("raw-radio-studio-headless")
            {
                folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                             .getChildFile ("raw-radio-studio-headless-"
                                            + juce::Uuid().toDashedString());
            }

            ~IsolatedPropertyStorage() override
            {
                folder.deleteRecursively();
            }

            juce::File getAppPrefsFolder() override
            {
                folder.createDirectory();
                return folder;
            }

        private:
            juce::File folder;

            JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (IsolatedPropertyStorage)
        };

        /** Headless stand-in for `PluginEditorWindow` (tests/headless engine).

            Same owned-editor lifetime as the real window — `pluginToHost.createEditor()`
            is called on creation and the editor is destroyed with this component —
            but it is a plain off-screen Component: no desktop peer, no X/Quartz
            display connection. The engine still stores it in `PluginWindowState::pluginWindow`
            and closes it through `closeWindowExplicitly()` / `hideWindowForShutdown()`. */
        class HeadlessPluginWindow final : public juce::Component
        {
        public:
            HeadlessPluginWindow (te::Plugin& pluginToHost, te::PluginWindowState&)
            {
                editor = pluginToHost.createEditor();

                if (editor != nullptr)
                {
                    addAndMakeVisible (*editor);
                    setSize (juce::jmax (8, editor->getWidth()),
                             juce::jmax (8, editor->getHeight()));
                }
                else
                {
                    setSize (260, 120);
                }
            }

            void resized() override
            {
                if (editor != nullptr)
                    editor->setBounds (getLocalBounds());
            }

        private:
            std::unique_ptr<te::Plugin::EditorComponent> editor;

            JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeadlessPluginWindow)
        };

        /** Top-level window that hosts a plugin's own editor (Epic 3).

            The engine creates it from `PluginWindowState::showWindow`; the state
            owns the window via its `pluginWindow` member, so closing simply asks
            the state to drop it. Sized to the editor, positioned near the focused
            window, and remembered on the state so it reopens where it was. */
        class PluginEditorWindow final : public juce::DocumentWindow
        {
        public:
            PluginEditorWindow (te::Plugin& pluginToHost, te::PluginWindowState& stateToUse)
                : juce::DocumentWindow (pluginToHost.getName(),
                                        brand::bgPanel,
                                        juce::DocumentWindow::closeButton),
                  state (stateToUse)
            {
                setUsingNativeTitleBar (true);

                auto editor = pluginToHost.createEditor();

                if (editor != nullptr)
                {
                    auto* editorPtr = editor.get();
                    setContentOwned (editor.release(), false);
                    setResizable (editorPtr->allowWindowResizing(), false);

                    if (auto* boundsConstrainer = editorPtr->getBoundsConstrainer())
                        setConstrainer (boundsConstrainer);

                    setSize (juce::jmax (40, editorPtr->getWidth()),
                             juce::jmax (40, editorPtr->getHeight()));
                }
                else
                {
                    setSize (260, 120);
                }

                setTopLeftPosition (state.choosePositionForPluginWindow());
                setVisible (true);
            }

            void closeButtonPressed() override
            {
                state.closeWindowExplicitly();
            }

            void moved() override
            {
                state.lastWindowBounds = getBounds();
            }

            void resized() override
            {
                state.lastWindowBounds = getBounds();
            }

        private:
            te::PluginWindowState& state;

            JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditorWindow)
        };
    }

    //==============================================================================
    std::unique_ptr<juce::Component>
        StudioUIBehaviour::createPluginWindow (te::PluginWindowState& state)
    {
        if (auto* pluginState = dynamic_cast<te::Plugin::WindowState*> (&state))
        {
            if (useHeadlessWindow)
                return std::make_unique<HeadlessPluginWindow> (pluginState->plugin, state);

            return std::make_unique<PluginEditorWindow> (pluginState->plugin, state);
        }

        return {};
    }

    //==============================================================================
    void StudioEngineBehaviour::setRecordingsDirectory (juce::File newDirectory)
    {
        recordingsDirectory = std::move (newDirectory);
    }

    void StudioEngineBehaviour::setRecordingNamer (RecordingNamer namer)
    {
        recordingNamer = std::move (namer);
    }

    juce::File StudioEngineBehaviour::getFileForNewAudioRecording (te::Track& track,
                                                                   const juce::String& fileExtension)
    {
        // A concert session (Epic 9, R2-A1) installs its own namer: the cm
        // contract fixes the take files to `audiofiles/NN_<role>.wav`. An empty
        // result means "not mine" and falls through to the ordinary path below.
        if (recordingNamer != nullptr)
            if (const auto file = recordingNamer (track, fileExtension); file != juce::File())
                return file;

        // Returning an empty file lets the engine fall back to its default
        // pattern; we always provide one so takes land in the session's
        // Recordings/ folder, which is what the crash-recovery scan looks at.
        if (recordingsDirectory == juce::File())
            return {};

        if (! recordingsDirectory.createDirectory())
            return {};

        auto sessionName = track.edit.getName();
        if (sessionName.isEmpty())
            sessionName = "Session";

        auto trackName = track.getName().isEmpty() ? juce::String ("Track") : track.getName();

        for (int take = 1;; ++take)
        {
            const auto name = sessionName + "_" + trackName + "_Take_" + juce::String (take) + fileExtension;
            const auto file = recordingsDirectory.getChildFile (juce::File::createLegalFileName (name));

            if (! file.exists())
                return file;
        }
    }

    //==============================================================================
    AudioEngine::AudioEngine (bool useAudioDevices)
        : useAudioDevices (useAudioDevices)
    {
        // A custom EngineBehaviour directs recordings into the session folder;
        // the default UIBehaviour (nullptr -> default) shows JUCE alert windows
        // for engine-level warnings. When `useAudioDevices` is false (tests) the
        // behaviour also suppresses device auto-initialisation.
        auto behaviour = std::make_unique<StudioEngineBehaviour> (useAudioDevices);
        auto uiBehaviour = std::make_unique<StudioUIBehaviour> (! useAudioDevices);

        if (useAudioDevices)
        {
            enginePtr = std::make_unique<te::Engine> ("raw-radio-studio", std::move (uiBehaviour), std::move (behaviour));
        }
        else
        {
            // Tests: isolate the global property storage (see
            // IsolatedPropertyStorage) so a developer's real GUI settings — e.g.
            // a saved count-in mode — can never change a test's outcome.
            enginePtr = std::make_unique<te::Engine> (std::make_unique<IsolatedPropertyStorage>(),
                                                      std::move (uiBehaviour), std::move (behaviour));
        }

        enforceDirectAlsaOnStartup();

        // Only a real device manager can open devices: the headless test engine
        // must never touch the (inert) device manager.
        if (useAudioDevices)
            applyPersistedDeviceSetup();

        ensureDefaultSampleRateOnFirstRun();

        std::cout << "Audio device: in=\""
                  << (getCurrentInputDeviceName().isNotEmpty() ? getCurrentInputDeviceName() : juce::String ("none"))
                  << "\" out=\""
                  << (getCurrentOutputDeviceName().isNotEmpty() ? getCurrentOutputDeviceName() : juce::String ("none"))
                  << "\"  " << (int) getCurrentSampleRate() << " Hz / " << getCurrentBufferSize() << " samples"
                  << " / ~" << juce::String (getEstimatedRoundTripLatencyMs(), 1) << " ms round-trip"
                  << std::endl;
    }

    AudioEngine::~AudioEngine() = default;

    StudioEngineBehaviour& AudioEngine::behaviour() noexcept
    {
        return static_cast<StudioEngineBehaviour&> (enginePtr->getEngineBehaviour());
    }

    te::Plugin::Ptr StudioEngineBehaviour::createCustomPlugin (te::PluginCreationInfo info)
    {
        const auto type = info.state[te::IDs::type].toString();

        if (type == MonitorLimiterPlugin::xmlTypeName)
            return new MonitorLimiterPlugin (info);

        if (type == TrackGainStagePlugin::xmlTypeName)
            return new TrackGainStagePlugin (info);

        if (type == LoudnessMeterPlugin::xmlTypeName)
            return new LoudnessMeterPlugin (info);

        if (type == AbReferencePlugin::xmlTypeName)
            return new AbReferencePlugin (info);

        return {};
    }

    //==============================================================================
    juce::StringArray AudioEngine::getDeviceTypeNames() const
    {
        juce::StringArray names;
        auto& dm = enginePtr->getDeviceManager().deviceManager;

        for (auto* type : dm.getAvailableDeviceTypes())
            if (type != nullptr)
                names.add (type->getTypeName());

        return names;
    }

    juce::String AudioEngine::getCurrentDeviceTypeName() const
    {
        return enginePtr->getDeviceManager().deviceManager.getCurrentAudioDeviceType();
    }

    juce::String AudioEngine::setDeviceType (const juce::String& typeName)
    {
        auto& dm = enginePtr->getDeviceManager().deviceManager;
        dm.setCurrentAudioDeviceType (typeName, true);

        if (dm.getCurrentAudioDeviceType() != typeName)
        {
            lastError = "Could not switch to the \"" + typeName + "\" audio backend.";
            return lastError;
        }

        lastError.clear();
        return {};
    }

    //==============================================================================
    juce::StringArray AudioEngine::getInputDeviceNames() const
    {
        juce::StringArray names;
        auto& dm = enginePtr->getDeviceManager().deviceManager;

        if (auto* type = dm.getCurrentDeviceTypeObject())
        {
            type->scanForDevices();

            for (auto& name : type->getDeviceNames (true))
                if (isAcceptableInputDeviceName (name))
                    names.add (name);
        }

        return names;
    }

    juce::StringArray AudioEngine::getOutputDeviceNames() const
    {
        juce::StringArray names;
        auto& dm = enginePtr->getDeviceManager().deviceManager;

        if (auto* type = dm.getCurrentDeviceTypeObject())
        {
            type->scanForDevices();

            for (auto& name : type->getDeviceNames (false))
                if (isAcceptableOutputDeviceName (name))
                    names.add (name);
        }

        return names;
    }

    juce::String AudioEngine::getCurrentInputDeviceName() const
    {
        return enginePtr->getDeviceManager().deviceManager.getAudioDeviceSetup().inputDeviceName;
    }

    juce::String AudioEngine::getCurrentOutputDeviceName() const
    {
        return enginePtr->getDeviceManager().deviceManager.getAudioDeviceSetup().outputDeviceName;
    }

    juce::String AudioEngine::getCurrentDeviceName() const
    {
        auto& dm = enginePtr->getDeviceManager().deviceManager;

        if (auto* device = dm.getCurrentAudioDevice())
            return device->getName();

        return {};
    }

    int AudioEngine::getNumActiveInputChannels() const
    {
        auto& dm = enginePtr->getDeviceManager().deviceManager;

        if (auto* device = dm.getCurrentAudioDevice())
            return device->getActiveInputChannels().countNumberOfSetBits();

        return 0;
    }

    juce::Array<double> AudioEngine::getAvailableSampleRates() const
    {
        juce::Array<double> rates;
        auto& dm = enginePtr->getDeviceManager().deviceManager;

        if (auto* device = dm.getCurrentAudioDevice())
            rates = device->getAvailableSampleRates();

        if (rates.isEmpty())
            rates.add (defaultSampleRate);

        return rates;
    }

    juce::Array<int> AudioEngine::getAvailableBufferSizes() const
    {
        juce::Array<int> sizes;
        auto& dm = enginePtr->getDeviceManager().deviceManager;

        if (auto* device = dm.getCurrentAudioDevice())
            sizes = device->getAvailableBufferSizes();

        if (sizes.isEmpty())
            sizes.add (512);

        return sizes;
    }

    double AudioEngine::getCurrentSampleRate() const
    {
        auto& dm = enginePtr->getDeviceManager().deviceManager;

        if (auto* device = dm.getCurrentAudioDevice())
            return device->getCurrentSampleRate();

        return 0.0;
    }

    int AudioEngine::getCurrentBufferSize() const
    {
        auto& dm = enginePtr->getDeviceManager().deviceManager;

        if (auto* device = dm.getCurrentAudioDevice())
            return device->getCurrentBufferSizeSamples();

        return 0;
    }

    //==============================================================================
    juce::String AudioEngine::applyDeviceSetup (const juce::String& inputDeviceName,
                                                const juce::String& outputDeviceName,
                                                double sampleRate,
                                                int bufferSize)
    {
        auto& dm = enginePtr->getDeviceManager().deviceManager;

        const auto current = dm.getAudioDeviceSetup();

        // Input and output are independent: an empty request keeps the current
        // device on that side, and the input name is never copied into the
        // output (the original input-only-mic bug).
        const auto selection = resolveDeviceNames (inputDeviceName, outputDeviceName,
                                                   current.inputDeviceName, current.outputDeviceName);

        // Validate BOTH effective names against the enumerated lists *before*
        // calling JUCE. `setAudioDeviceSetup` deletes the current device before
        // it validates names, so a stale/mismatched name would otherwise tear
        // down the working device and stop playback. Returning here leaves the
        // current device running (FR-MON-5).
        if (selection.input.isNotEmpty() && ! getInputDeviceNames().contains (selection.input))
        {
            lastError = classifyDeviceError ("No such device: " + selection.input).userMessage;
            return lastError;
        }

        if (selection.output.isNotEmpty() && ! getOutputDeviceNames().contains (selection.output))
        {
            lastError = classifyDeviceError ("No such device: " + selection.output).userMessage;
            return lastError;
        }

        auto setup = current;
        setup.inputDeviceName  = selection.input;
        setup.outputDeviceName = selection.output;
        setup.useDefaultInputChannels  = true;
        setup.useDefaultOutputChannels = true;

        if (sampleRate > 0.0)
            setup.sampleRate = sampleRate;

        if (bufferSize > 0)
            setup.bufferSize = bufferSize;

        const auto hadWorkingDevice = dm.getCurrentAudioDevice() != nullptr;
        const auto error = dm.setAudioDeviceSetup (setup, true);

        if (error.isNotEmpty())
        {
            lastError = classifyDeviceError (error).userMessage;

            // A genuine open failure (e.g. the device became busy) still made
            // JUCE delete the current device. Restore the previously-working
            // setup so playback continues instead of going silent.
            if (hadWorkingDevice
                && (current.inputDeviceName.isNotEmpty() || current.outputDeviceName.isNotEmpty()))
            {
                auto restore = current;
                restore.useDefaultInputChannels  = true;
                restore.useDefaultOutputChannels = true;
                dm.setAudioDeviceSetup (restore, false);
            }

            return lastError;
        }

        lastError.clear();
        return {};
    }

    juce::String AudioEngine::applyInputDeviceSetup (const juce::String& deviceName)
    {
        // Keep the current output device: pure input hardware (a USB mic) has no
        // output channels, so forcing outputDeviceName to it would fail to open.
        return applyDeviceSetup (deviceName, {}, 0.0, 0);
    }

    int AudioEngine::getAvailableInputChannels() const
    {
        auto& dm = enginePtr->getDeviceManager().deviceManager;

        if (auto* device = dm.getCurrentAudioDevice())
            return device->getInputChannelNames().size();

        return 0;
    }

    juce::String AudioEngine::openInputChannels (int requestedChannels)
    {
        if (! useAudioDevices)
            return {};

        auto& dm = enginePtr->getDeviceManager().deviceManager;
        auto* device = dm.getCurrentAudioDevice();

        if (device == nullptr)
            return {};

        const auto available = device->getInputChannelNames().size();

        if (available <= 0)
            return {};

        auto setup = dm.getAudioDeviceSetup();

        // No input side selected: nothing to widen (the device is output-only).
        if (setup.inputDeviceName.isEmpty())
            return {};

        const auto target = juce::jlimit (0, available, requestedChannels);

        if (target <= 0)
            return {};

        const auto mask = input_device::inputChannelMask (target);

        // Already exactly this explicit set: do not re-open (avoids a device
        // stop/start storm every timer tick).
        if (! setup.useDefaultInputChannels && setup.inputChannels == mask)
            return {};

        const auto previous = setup;
        setup.useDefaultInputChannels = false;
        setup.inputChannels = mask;

        const auto error = dm.setAudioDeviceSetup (setup, true);

        if (error.isNotEmpty())
        {
            lastError = classifyDeviceError (error).userMessage;

            // An explicit wider set can fail on hardware that cannot open that many
            // channels. JUCE deleted the current device before validating, so put
            // the working setup back instead of leaving the app silent.
            if (dm.getCurrentAudioDevice() == nullptr)
                dm.setAudioDeviceSetup (previous, false);

            std::cerr << "[device] could not open " << target << " input channels: "
                      << lastError.toStdString() << std::endl;
            return lastError;
        }

        std::cerr << "[device] active input channels: " << getNumActiveInputChannels()
                  << " of " << available << " (requested " << target << ")" << std::endl;

        lastError.clear();
        return {};
    }

    bool AudioEngine::hasActiveDevice() const
    {
        auto& dm = enginePtr->getDeviceManager().deviceManager;

        if (auto* device = dm.getCurrentAudioDevice())
            return device->isOpen();

        return false;
    }

    bool AudioEngine::isBuiltInSpeakersOutput() const
    {
        return rrs::device_setup::looksLikeBuiltInSpeakers (getCurrentOutputDeviceName());
    }

    double AudioEngine::getEstimatedRoundTripLatencyMs() const
    {
        auto& dm = enginePtr->getDeviceManager().deviceManager;

        if (auto* device = dm.getCurrentAudioDevice())
        {
            const auto sr = device->getCurrentSampleRate();

            if (sr > 0.0)
                return (device->getInputLatencyInSamples() + device->getOutputLatencyInSamples())
                           / sr * 1000.0;
        }

        return 0.0;
    }

    float AudioEngine::getCpuUsagePercent() const
    {
        // Tracktion's DeviceManager reads the JUCE load measurer's 0..1
        // proportion (tracktion_DeviceManager.cpp: currentCpuUsage =
        // deviceManager.getCpuUsage()); the status line shows percent.
        const auto proportion = enginePtr->getDeviceManager().getCpuUsage();

        if (! std::isfinite (proportion) || proportion <= 0.0)
            return 0.0f;

        return (float) juce::jlimit (0.0, 100.0, proportion * 100.0);
    }

    int AudioEngine::getXRunCount() const
    {
        // `enginePtr->getDeviceManager().deviceManager` is the
        // TracktionEngineAudioDeviceManager (a juce::AudioDeviceManager), the
        // same member `hasActiveDevice()` / `getNumActiveInputChannels()` read.
        // `getXRunCount()` is public on juce::AudioIODevice; backends that do
        // not expose a counter return a negative value -> -1 (unavailable).
        auto* device = enginePtr->getDeviceManager().deviceManager.getCurrentAudioDevice();

        if (device == nullptr || ! device->isOpen())
            return -1;

        const int count = device->getXRunCount();
        return count >= 0 ? count : -1;
    }

    //==============================================================================
    void AudioEngine::applyPersistedDeviceSetup()
    {
        const auto persisted = rrs::device_setup::parse (
            enginePtr->getPropertyStorage().getXmlProperty (te::SettingID::audio_device_setup).get());

        if (! persisted.valid)
            return;

        std::cerr << "[device] persisted: " << rrs::device_setup::describe (persisted).toStdString()
                  << " (" << persisted.typeName.toStdString() << ")" << std::endl;

        const auto currentInput = getCurrentInputDeviceName();
        const auto currentOutput = getCurrentOutputDeviceName();

        if (! rrs::device_setup::needsReopen (persisted, currentInput, currentOutput))
        {
            std::cerr << "[device] opened: " << currentInput.toStdString() << "/"
                      << currentOutput.toStdString() << " (matches persisted)" << std::endl;
            return;
        }

        // Validate BEFORE calling setAudioDeviceSetup: JUCE deletes the current
        // device while validating, so a stale name would otherwise kill the only
        // working device and leave the app silent.
        const auto inputs = getInputDeviceNames();
        const auto outputs = getOutputDeviceNames();

        const bool inputOk = persisted.inputName.isEmpty() || inputs.contains (persisted.inputName);
        const bool outputOk = persisted.outputName.isEmpty() || outputs.contains (persisted.outputName);

        if (! inputOk || ! outputOk)
        {
            const auto missing = ! inputOk ? persisted.inputName : persisted.outputName;
            lastError = "Saved audio device \"" + missing
                      + "\" is not available. Choose a device in the Device panel.";
            std::cerr << "[device] fallback: keeping " << currentInput.toStdString() << "/"
                      << currentOutput.toStdString() << " - " << lastError.toStdString()
                      << std::endl;
            return;
        }

        if (restorePersistedDeviceIfNeeded())
            std::cerr << "[device] opened: " << getCurrentInputDeviceName().toStdString() << "/"
                      << getCurrentOutputDeviceName().toStdString() << " @"
                      << (int) getCurrentSampleRate() << std::endl;
        else
            std::cerr << "[device] fallback: keeping " << currentInput.toStdString() << "/"
                      << currentOutput.toStdString() << " (" << lastError.toStdString() << ")"
                      << std::endl;
    }

    bool AudioEngine::restorePersistedDeviceIfNeeded()
    {
        const auto persisted = rrs::device_setup::parse (
            enginePtr->getPropertyStorage().getXmlProperty (te::SettingID::audio_device_setup).get());

        if (! persisted.valid)
            return false;

        if (! rrs::device_setup::needsReopen (persisted, getCurrentInputDeviceName(),
                                              getCurrentOutputDeviceName()))
            return false;

        const auto error = applyDeviceSetup (persisted.inputName, persisted.outputName,
                                             persisted.sampleRate > 0.0 ? persisted.sampleRate
                                                                        : defaultSampleRate,
                                             persisted.bufferSize);

        if (error.isNotEmpty())
        {
            lastError = "Saved audio device is unavailable: " + error;
            return false;
        }

        return true;
    }

    void AudioEngine::ensureDefaultSampleRateOnFirstRun()
    {
        // The spec default is 48 kHz (NFR-A-4). Only enforce it before the user
        // has chosen a device setup — once Tracktion has persisted one, respect it.
        if (enginePtr->getPropertyStorage().getXmlProperty (te::SettingID::audio_device_setup) != nullptr)
            return;

        auto& dm = enginePtr->getDeviceManager().deviceManager;
        auto* device = dm.getCurrentAudioDevice();

        if (device == nullptr)
            return;

        if (juce::approximatelyEqual (device->getCurrentSampleRate(), defaultSampleRate))
            return;

        if (! device->getAvailableSampleRates().contains (defaultSampleRate))
            return;

        // Keep the current device/name setup; only change the rate so we never
        // mismatch input vs output device names on CoreAudio.
        auto setup = dm.getAudioDeviceSetup();
        setup.sampleRate = defaultSampleRate;

        // Non-fatal: if it cannot be set, keep the system default and let the
        // user choose from the device panel.
        if (dm.setAudioDeviceSetup (setup, true).isNotEmpty())
            lastError.clear();
    }

    void AudioEngine::enforceDirectAlsaOnStartup()
    {
       #if JUCE_LINUX
        auto& dm = enginePtr->getDeviceManager().deviceManager;

        // `getInputDeviceNames()` already excludes plugin/routed PCMs
        // (PipeWire/PulseAudio/JACK, dmix/dsnoop), so a name accepted here is a
        // confirmed direct-hardware PCM.
        const auto currentName = getCurrentDeviceName();
        const auto alreadyDirect = currentName.isNotEmpty()
                                && isAcceptableInputDeviceName (currentName);

        if (alreadyDirect)
            return;

        const auto names = getInputDeviceNames();

        if (names.isEmpty())
        {
            // Fail loudly: never fall back to the plugin/PipeWire path.
            dm.closeAudioDevice();
            lastError = "No direct ALSA hardware audio device was found. raw-radio-studio "
                        "opens ALSA hardware directly; PipeWire/PulseAudio/JACK and "
                        "dmix/dsnoop PCM devices are excluded by design (no fallback).";
            return;
        }

        // `names[0]` is the first confirmed direct-hardware device. If it cannot
        // be opened, close the device rather than silently keeping a plugin one.
        //
        // Unlike the user-facing panel, the Linux auto-selection deliberately
        // opens the same direct-hardware PCM for capture and playback (the
        // original behaviour): a `hw:`/analog PCM is normally full-duplex, and
        // keeping a PipeWire/Pulse output would be the plugin fallback the spec
        // forbids. If it is not usable as an output the apply fails and we close
        // the device — loudly, never half-open.
        if (applyDeviceSetup (names[0], names[0], defaultSampleRate, 0).isNotEmpty())
            dm.closeAudioDevice();
       #endif
    }
}
