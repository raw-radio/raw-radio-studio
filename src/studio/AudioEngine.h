// raw-radio-studio — audio engine + device selection (Epic 1).
//
// Owns the Tracktion `Engine` and centralises everything to do with the audio
// device: enumeration, selection, sample rate / buffer size, and — critically —
// error surfacing with NO silent fallback (FR-MON-5, NFR-IO-4).
//
// The device panel drives this class; nothing else touches the JUCE
// AudioDeviceManager directly.

#pragma once

#include <JuceHeader.h>

#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <memory>

namespace rrs
{
    /** EngineBehaviour subclass that routes recorded takes into the session's
        `Recordings/` folder (crash-safe incremental WAVs live there). */
    class StudioEngineBehaviour final : public tracktion::EngineBehaviour
    {
    public:
        /** @param useAudioDevices  false keeps the device manager inert (used by
            headless tests so no real hardware is opened). */
        explicit StudioEngineBehaviour (bool useAudioDevices = true)
            : audioDevicesEnabled (useAudioDevices) {}

        void setRecordingsDirectory (juce::File newDirectory);

        /** Concert-session recording (Epic 9, R2-A1): when set, this namer decides
            the take file for every recording track, replacing the ordinary
            `Recordings/<session>_<track>_Take_<n>.wav` naming. An empty result
            falls back to the default naming, so the ordinary path is unchanged
            when no concert session is active. Called on the message thread from
            `WaveInputDevice::prepareToRecordTarget`. */
        using RecordingNamer = std::function<juce::File (tracktion::Track&, const juce::String& fileExtension)>;
        void setRecordingNamer (RecordingNamer namer);

        juce::File getFileForNewAudioRecording (tracktion::Track&, const juce::String& fileExtension) override;

        bool shouldOpenAudioInputByDefault() override     { return audioDevicesEnabled; }
        bool autoInitialiseDeviceManager() override       { return audioDevicesEnabled; }

        /** Epic 3 / FR-MIX-7: opt in to out-of-process plugin scanning. With
            this true, PluginManager::usesSeparateProcessForScanning() defaults
            to true and each VST3/LADSPA probe is run in a child process, so a
            crashing plugin cannot take the host down. */
        bool canScanPluginsOutOfProcess() override        { return true; }

        /** Engine hook: instantiate OUR internal plugins (the monitor limiter) from
            their saved ValueTree, so the master-chain plugin round-trips with the
            session without patching the engine. */
        tracktion::Plugin::Ptr createCustomPlugin (tracktion::PluginCreationInfo) override;

        /** The engine default allows only 4 master plugins; two of those slots are
            our protected system inserts (the monitor limiter and the master level
            meter) plus the live loudness meter, leaving one user slot. Raise the
            master-chain budget so a mastering chain (built-in + external) fits
            (P3-2 / FR-MM-8). */
        tracktion::EditLimits getEditLimits() override
        {
            auto limits = tracktion::EditLimits{};
            limits.maxNumMasterPlugins = 16;
            return limits;
        }

    private:
        bool audioDevicesEnabled = true;
        juce::File recordingsDirectory;
        RecordingNamer recordingNamer;
    };

    /** UIBehaviour that gives hosted plugins a real editor window (Epic 3).
        The engine asks for the window from `PluginWindowState::showWindow`
        (`Plugin::showWindowExplicitly`), so without this override an external
        plugin's editor would never appear. */
    class StudioUIBehaviour final : public tracktion::UIBehaviour
    {
    public:
        /** @param headlessWindow  tests/headless engines (`AudioEngine(false)`)
            create an off-screen in-process window Component instead of a real
            top-level DocumentWindow, so plugin-editor window tests never need a
            display server (Linux CI / SSH) while ownership and close semantics
            stay the real Tracktion `PluginWindowState` path. */
        explicit StudioUIBehaviour (bool headlessWindow = false)
            : useHeadlessWindow (headlessWindow) {}

        std::unique_ptr<juce::Component> createPluginWindow (tracktion::PluginWindowState&) override;

    private:
        bool useHeadlessWindow = false;
    };

    /** Wraps the Tracktion Engine and the audio device lifecycle. */
    class AudioEngine
    {
    public:
        /** @param useAudioDevices  when false the device manager is not
            auto-initialised: the engine is created but no hardware is opened.
            The application always uses the default (true); tests pass false to
            stay hermetic. */
        explicit AudioEngine (bool useAudioDevices = true);
        ~AudioEngine();

        tracktion::Engine& engine() noexcept                     { return *enginePtr; }
        tracktion::DeviceManager& deviceManager() noexcept      { return enginePtr->getDeviceManager(); }
        StudioEngineBehaviour& behaviour() noexcept;

        //==============================================================================
        // Device type enumeration (CoreAudio on macOS, ALSA on Linux).
        juce::StringArray getDeviceTypeNames() const;
        juce::String getCurrentDeviceTypeName() const;

        /** Switches device type. Returns "" on success or a classified user message. */
        juce::String setDeviceType (const juce::String& typeName);

        //==============================================================================
        // Devices of the current type.
        //
        // Input and output devices are enumerated (and selected) independently:
        // on CoreAudio a microphone and the speakers are different physical
        // devices, and an input-only USB mic has no matching output at all.
        juce::StringArray getInputDeviceNames() const;
        juce::StringArray getOutputDeviceNames() const;

        /** The input/output device names currently in use (from the open setup).
            May be empty when that side is not open. */
        juce::String getCurrentInputDeviceName() const;
        juce::String getCurrentOutputDeviceName() const;

        /** The name of the currently-open JUCE device (kept for logging/self-test). */
        juce::String getCurrentDeviceName() const;

        /** Number of active (opened) input channels on the current device; 0 when
            no device is open. Used by the input meter to label mono vs stereo. */
        int getNumActiveInputChannels() const;

        juce::Array<double> getAvailableSampleRates() const;
        juce::Array<int> getAvailableBufferSizes() const;

        double getCurrentSampleRate() const;
        int getCurrentBufferSize() const;

        /** Applies the persisted `audio_device_setup` from Settings.xml when the
            engine opened a different device (measured: the built-in mic/speakers
            instead of the saved XR18). Never swaps silently: an unavailable
            persisted device is reported in `getLastError()` and in the log. */
        void applyPersistedDeviceSetup();
        /** Re-applies the persisted setup if the CURRENT device differs from it.
            Used by `Session::ensureAudioDeviceOpen()`. Returns true when it
            re-opened the persisted device. */
        bool restorePersistedDeviceIfNeeded();

        /** The spec default for Epic 1 (NFR-A-4). */
        static constexpr double defaultSampleRate = 48000.0;

        /** Applies the input and output devices + rate + buffer. Returns "" on
            success, else an actionable message.

            The two device names are independent: an empty name keeps the current
            device for that side, and the input name is never copied into the
            output (so an input-only mic keeps the existing output). Both names
            are validated against the enumerated device lists *before* JUCE's
            `setAudioDeviceSetup` is called, so a stale/mismatched name can never
            make JUCE tear down the currently-working device. If an open still
            fails, the previously-working setup is restored and the error is
            reported. The error is also stored in getLastError(). */
        juce::String applyDeviceSetup (const juce::String& inputDeviceName,
                                       const juce::String& outputDeviceName,
                                       double sampleRate,
                                       int bufferSize);

        /** Applies only an *input* device, keeping the current output untouched.
            Returns "" on success, else an actionable message (also stored in
            getLastError()). Used by the headless self-test, where the input device
            may be pure capture hardware with no output channels (e.g. a USB mic),
            so forcing outputDeviceName to it would fail. */
        juce::String applyInputDeviceSetup (const juce::String& deviceName);

        /** Number of physical input channels the current device exposes, or 0
            when no device is open. This is the count JUCE can open, NOT the
            currently-active count (see getNumActiveInputChannels). */
        int getAvailableInputChannels() const;

        /** Opens exactly `requestedChannels` input channels of the CURRENT input
            device (clamped to what the device exposes), so channels beyond JUCE's
            default (2 on CoreAudio) actually reach the audio callback. This is
            what makes inputs 14/15/16 meter and record (owner bug).

            A no-op returning "" when the requested set is already open, when the
            input side is closed, or in the headless engine. Returns a classified
            user message (also stored in getLastError()) on failure; the previous
            setup is left as-is by JUCE on failure. Logs
            `[device] active input channels: N of M` on every change. */
        juce::String openInputChannels (int requestedChannels);

        bool hasActiveDevice() const;

        /** True when the CURRENT output device looks like the computer's built-in
            speakers (macOS "MacBook ... Speakers"/"Built-in Output", Windows
            "Speakers", Linux "Built-in"). Monitoring live microphones into these is
            the feedback recipe, so the caller warns/blocks. Heuristic by name: an
            external interface or headphones returns false. */
        bool isBuiltInSpeakersOutput() const;

        /** False for the headless/test engine (`AudioEngine(false)`), which never
            opens a real device (hosted test devices are driven directly). */
        bool isUsingAudioDevices() const noexcept               { return useAudioDevices; }
        double getEstimatedRoundTripLatencyMs() const;

        /** Audio-engine CPU load in percent (Epic 8 phase 3a: the status-line
            CPU read-out). Reads `te::DeviceManager::getCpuUsage()` — Tracktion
            caches the JUCE device manager's processing-time load measurer there
            (a 0..1 proportion, clamped while the engine's mute-limit logic runs)
            — and scales it to 0..100. Message thread only (the status line's
            30 Hz timer); it is NOT safe to call from the audio callback. Returns
            0 when no device is open / the engine has not measured a block yet. */
        float getCpuUsagePercent() const;

        /** Raw audio-device stream-gap counter (`juce::AudioIODevice::getXRunCount()`,
            public JUCE and implemented on CoreAudio and ALSA), or **-1** when no
            device is open or the backend does not expose a counter (the status
            line then shows "--", never a fake 0). The counter is cumulative per
            device; the UI tracks its deltas over a 2 s activity window. Message
            thread only. */
        int getXRunCount() const;

        //==============================================================================
        juce::String getLastError() const                { return lastError; }
        void clearLastError()                             { lastError.clear(); }

    private:
        void enforceDirectAlsaOnStartup();
        void ensureDefaultSampleRateOnFirstRun();


        std::unique_ptr<tracktion::Engine> enginePtr;
        bool useAudioDevices = true;
        juce::String lastError;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioEngine)
    };
}
