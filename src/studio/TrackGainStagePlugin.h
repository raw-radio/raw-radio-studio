// raw-radio-studio — per-track gain staging (R4).
//
// A real `te::Plugin` inserted into a TRACK's plugin chain:
//   * `tap` mode: sits FIRST, measures the pre-FX level;
//   * `gain` mode: sits just BEFORE the fader, applies our post-FX makeup gain and
//     measures the post-FX level (input = pre-makeup, output = after makeup).
// The track's own output meter (post-fader) is unchanged.
//
// Makeup is part of the MIX (it renders), unlike the master limiter. Recording is
// pre-FX/pre-fader, so makeup never changes the recorded file.
//
// RT-safe: `applyToBuffer` only reads/writes scalars and atomics.

#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <atomic>

namespace rrs
{
    class TrackGainStagePlugin final : public tracktion::Plugin
    {
    public:
        static constexpr const char* xmlTypeName = "rrsTrackGainStage";

        /** stage: 0 = pre-FX tap, 1 = post-FX makeup+measure, 2 = post-fader tap. */
        static juce::ValueTree create (int stage, float makeupDb = 0.0f);

        explicit TrackGainStagePlugin (tracktion::PluginCreationInfo);

        juce::String getName() const override
        {
            const auto s = stage.get();
            return s == 0 ? "Gain Tap (pre)" : (s == 2 ? "Gain Tap (fader)" : "Gain Stage");
        }
        juce::String getPluginType() override               { return xmlTypeName; }
        juce::String getShortName (int) override            { return "Gain"; }
        juce::String getSelectableDescription() override    { return getName(); }

        void initialise (const tracktion::PluginInitialisationInfo&) override;
        void deinitialise() override;
        void applyToBuffer (const tracktion::PluginRenderContext&) override;
        tracktion::Plugin::BusLayout getBusses() const override;

        int getStage() const                                { return stage.get(); }
        bool isTapOnly() const                              { return stage.get() != 1; }
        void setMakeupDb (float db);
        float getMakeupDb() const                           { return (float) (double) makeupDb.get(); }

        float peekInputPeakDb() const noexcept;
        float peekInputRmsDb() const noexcept;
        float peekOutputPeakDb() const noexcept;
        float peekOutputRmsDb() const noexcept;

    private:
        void publish (std::atomic<float>& peak, std::atomic<float>& rms,
                      float peakLin, float rmsLin, float decay) noexcept;

        juce::CachedValue<double> makeupDb;
        juce::CachedValue<int> stage;
        double sampleRate = 48000.0;

        std::atomic<float> inPeak { 0.0f };
        std::atomic<float> inRms { 0.0f };
        std::atomic<float> outPeak { 0.0f };
        std::atomic<float> outRms { 0.0f };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TrackGainStagePlugin)
    };
}
