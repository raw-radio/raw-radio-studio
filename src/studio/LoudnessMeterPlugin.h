// raw-radio-studio — live master LUFS meter as a pass-through Edit master plugin.
//
// FR-MM-9 / FR-MST-1: the master loudness meter is the engine's `te::LoudnessMeter`
// (EBU R128 / BS.1770-4), never our own analyser. This plugin sits in the master
// chain (after the monitor limiter), feeds the meter from the audio thread (the
// engine meter is allocation- and lock-free) and exposes a lock-free `getReadings()`
// snapshot for the message-thread UI. It compensates the master volume gain so the
// read-out matches the final monitored output and is bypassed in offline renders
// (FR-LIM-5: renders are untouched and their loudness is set by the mastering
// stage). Never persisted as mix data: excluded from recipes/scenes and protected
// from remove/bypass like the limiter and level meter.

#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <vector>

namespace rrs
{
    class LoudnessMeterPlugin final : public tracktion::Plugin
    {
    public:
        static constexpr const char* xmlTypeName = "rrsLoudnessMeter";

        explicit LoudnessMeterPlugin (tracktion::PluginCreationInfo);

        static juce::ValueTree create();

        juce::String getName() const override               { return "Loudness Meter"; }
        juce::String getPluginType() override               { return xmlTypeName; }
        juce::String getShortName (int) override            { return "LUFS"; }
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

        tracktion::LoudnessMeter::Readings getReadings() const noexcept;
        void requestReset() noexcept;

    private:
        tracktion::LoudnessMeter meter;
        bool prepared = false;
        int scratchSamples = 0;
        std::vector<float> scratch[2];

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LoudnessMeterPlugin)
    };
}
