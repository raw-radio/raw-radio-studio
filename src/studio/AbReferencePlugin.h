// raw-radio-studio — reference A/B monitor as a protected Edit master plugin
// (FR-AB-1..5).
//
// The plugin sits in the master chain AFTER the live loudness meter and BEFORE
// the master volume node (so the master fader/mute still applies to both
// sources), like the monitor limiter and the loudness meter. It streams the
// frozen reference WAV read-only from a background loader thread through a
// bounded lock-free SPSC ring buffer, sample-synchronised to the transport via
// `PluginRenderContext::editTime` (t -> t). Switching between the mix and the
// reference is a short equal-gain crossfade (~10 ms) driven by an atomic target;
// a jump (seek/loop/transport) fades out, resyncs the stream and fades back in,
// so no switch or resync clicks. Loudness matching is attenuation-only
// (`mixGainDb <= 0`, `referenceGainDb <= 0`).
//
// RT-safety: `applyToBuffer` only reads/writes atomics, preallocated ring
// storage and the plugin's own scalars - no allocation, locks, I/O or logging.
// The loader thread is the only code that touches `AudioFormatReader`/files and
// is joined in the destructor/clearReference (never detached).
//
// The reference is monitoring-only: the plugin bypasses in offline renders
// (`rc.isRendering || edit.isRendering()`) so it can never leak into a
// deliverable, and its ValueTree carries no path/mode/measurements (A/B state is
// transient, never persisted as mix data, FR-AB-4).

#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <cstdint>
#include <memory>

#include "AbReference.h"

namespace rrs
{
    class AbReferencePlugin final : public tracktion::Plugin
    {
    public:
        /** Implementation block (defined in the .cpp): ring buffer, atomics,
            loader thread. Public only so the .cpp's loader/helper functions can
            name it; not part of the plugin API. */
        struct Impl;

        static constexpr const char* xmlTypeName = "rrsAbReference";

        explicit AbReferencePlugin (tracktion::PluginCreationInfo);
        ~AbReferencePlugin() override;

        /** Neutral, empty ValueTree (type only): nothing of the A/B state is
            persisted in the Edit (FR-AB-4). */
        static juce::ValueTree create();

        juce::String getName() const override               { return "A/B Reference"; }
        juce::String getPluginType() override               { return xmlTypeName; }
        juce::String getShortName (int) override            { return "A/B"; }
        juce::String getSelectableDescription() override    { return getName(); }

        void initialise (const tracktion::PluginInitialisationInfo&) override;
        void deinitialise() override;
        void applyToBuffer (const tracktion::PluginRenderContext&) override;
        tracktion::Plugin::BusLayout getBusses() const override;
        int getNumOutputChannelsGivenInputs (int numInputs) override;

        bool canBeAddedToMaster() override                  { return true; }
        bool canBeAddedToClip() override                    { return false; }
        bool canBeAddedToRack() override                    { return false; }
        bool canBeDisabled() override                       { return false; }

        // --- reference loading (message thread only) ---------------------------
        /** Opens `file` read-only (never copies/writes it) and starts the
            background loader. Returns false with `error` when the file cannot be
            opened as a non-empty WAV. Replaces any previous reference. */
        bool loadReference (const juce::File& file, juce::String& error);

        /** Stops the loader, drops the stream and returns to plain mix passthrough. */
        void clearReference();

        bool hasReference() const noexcept;

        /** True when the background loader could not open the reference after the
            initial read-only probe (e.g. the file was removed/corrupted between
            the probe and the loader opening it). `hasReference()` is then false;
            Session surfaces this through `getAbReferenceInfo().error`. */
        bool hasReferenceLoadError() const noexcept;

        // --- transient monitoring controls (audio-thread atomics) --------------
        void setMonitorMode (ab_reference::AbMonitorMode mode) noexcept;
        ab_reference::AbMonitorMode getMonitorMode() const noexcept;

        /** Loudness-match attenuation (FR-AB-3): both gains are clamped to
            `<= 0 dB` (attenuation-only; a boost is never applied). */
        void setLoudnessMatchDb (double mixGainDb, double referenceGainDb) noexcept;
        double getMixMatchGainDb() const noexcept;
        double getReferenceMatchGainDb() const noexcept;

        /** Master mute (Session `syncMasterMuteToPlugin`): silences BOTH the mix and
            the reference while keeping the stream position advancing. */
        void setMasterMuted (bool shouldMute) noexcept;

        /** Render safety (Session `stopAbForRender`): while suspended the plugin
            passes the mix through unchanged and does not stream the reference. */
        void setSuspendedForRender (bool shouldSuspend) noexcept;
        bool isSuspendedForRender() const noexcept;

        // --- diagnostics / tests ----------------------------------------------
        /** Waits (bounded) until the loader has published buffered data for the
            current sync request. Test/UI helper; never call from the audio thread. */
        bool waitForReferenceReadyForTests (int timeoutMs) const;

        std::uint64_t getConsumedReferenceSamples() const noexcept;
        std::uint64_t getUnderrunCount() const noexcept;
        std::uint64_t getResyncCount() const noexcept;

       #if RRS_STUDIO_TEST_HOOKS
        /** Test hooks: delay the loader's file open (to remove/corrupt the file
            between the probe and the loader) and clear the delay. */
        static void setLoaderOpenDelayMsForTests (int delayMs);
        static void clearLoaderTestHooksForTests();
       #endif

    private:
        std::unique_ptr<Impl> impl;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AbReferencePlugin)
    };
}
