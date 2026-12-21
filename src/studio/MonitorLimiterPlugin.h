// raw-radio-studio — MONITOR limiter as a real Edit master plugin.
//
// The old limiter lived in an `AudioIODeviceCallback`. JUCE only hands the REAL
// output buffer to callbacks[0] (Tracktion's DeviceManager); later callbacks get a
// zeroed temp buffer whose output is SUMMED, so it could never limit the engine
// output (measured: +12 dB master with LIM off -> peak 1.80). This plugin lives in
// the Edit's master plugin chain, so it is IN the graph and really limits.
//
// It bypasses when `PluginRenderContext::isRendering` is true: offline renders
// (WavExport / stems) must not be limited — their level is set by normalisation.
//
// RT-safe: `applyToBuffer` only multiplies preallocated scalars; no allocation,
// locks or I/O. State is a `CachedValue` in the plugin's ValueTree (edit state).

#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include "MonitorLimiter.h"

namespace rrs
{
    class MonitorLimiterPlugin final : public tracktion::Plugin
    {
    public:
        static constexpr const char* xmlTypeName = "rrsMonitorLimiter";

        explicit MonitorLimiterPlugin (tracktion::PluginCreationInfo);

        /** The ValueTree a new limiter is created from (type + default state). */
        static juce::ValueTree create (bool enabled = true, float ceilingDb = -1.0f);

        juce::String getName() const override               { return "Monitor Limiter"; }
        juce::String getPluginType() override               { return xmlTypeName; }
        juce::String getShortName (int) override            { return "MonLim"; }
        juce::String getSelectableDescription() override    { return getName(); }

        void initialise (const tracktion::PluginInitialisationInfo&) override;
        void deinitialise() override;
        void applyToBuffer (const tracktion::PluginRenderContext&) override;
        tracktion::Plugin::BusLayout getBusses() const override;

        void setLimiterEnabled (bool shouldEnable);
        bool isLimiterEnabled() const;
        void setCeilingDb (float db);
        float getCeilingDb() const;

        /** P2-1a master mute: zeroes the master bus in BOTH monitoring and offline
            rendering, INDEPENDENT of the master volume plugin (which runs after this
            plugin, so its fader/automation curve cannot override the mute). Stored
            in the plugin state (`rrsMasterMuted`); the Session keeps its own
            `rrsMasterMuted` property as the source of truth and syncs this flag. */
        void setMasterMuted (bool shouldMute);
        bool isMasterMuted() const;

        /** Non-destructive GR (dB, >= 0) from the monitor limiter. */
        float peekGainReductionDb() const                   { return limiter.peekGainReductionDb(); }

    private:
        MonitorLimiter limiter;
        juce::CachedValue<bool> limiterEnabled;
        juce::CachedValue<double> limiterCeilingDb;
        juce::CachedValue<bool> masterMuted;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MonitorLimiterPlugin)
    };
}
