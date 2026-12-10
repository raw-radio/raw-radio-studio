// raw-radio-studio — per-track gain staging plugin.

#include "TrackGainStagePlugin.h"

#include <cmath>

namespace rrs
{
    namespace te = tracktion;

    TrackGainStagePlugin::TrackGainStagePlugin (te::PluginCreationInfo info)
        : te::Plugin (info)
    {
        makeupDb.referTo (state, juce::Identifier ("rrsMakeupDb"), nullptr);
        stage.referTo (state, juce::Identifier ("rrsGainStage"), nullptr);
    }

    juce::ValueTree TrackGainStagePlugin::create (int stageIndex, float db)
    {
        juce::ValueTree v (te::IDs::PLUGIN);
        v.setProperty (te::IDs::type, xmlTypeName, nullptr);
        v.setProperty ("rrsGainStage", stageIndex, nullptr);
        v.setProperty ("rrsMakeupDb", (double) db, nullptr);
        return v;
    }

    void TrackGainStagePlugin::initialise (const te::PluginInitialisationInfo&) {}

    void TrackGainStagePlugin::deinitialise() {}

    void TrackGainStagePlugin::setMakeupDb (float db)
    {
        makeupDb = (double) juce::jlimit (-12.0f, 24.0f, db);
    }

    void TrackGainStagePlugin::publish (std::atomic<float>& peak, std::atomic<float>& rms,
                                        float peakLin, float rmsLin) noexcept
    {
        peak.store (peakLin, std::memory_order_relaxed);
        rms.store (rmsLin, std::memory_order_relaxed);
    }

    float TrackGainStagePlugin::peekInputPeakDb() const noexcept
    {
        return juce::Decibels::gainToDecibels (inPeak.load (std::memory_order_relaxed), -100.0f);
    }

    float TrackGainStagePlugin::peekInputRmsDb() const noexcept
    {
        return juce::Decibels::gainToDecibels (inRms.load (std::memory_order_relaxed), -100.0f);
    }

    float TrackGainStagePlugin::peekOutputPeakDb() const noexcept
    {
        return juce::Decibels::gainToDecibels (outPeak.load (std::memory_order_relaxed), -100.0f);
    }

    float TrackGainStagePlugin::peekOutputRmsDb() const noexcept
    {
        return juce::Decibels::gainToDecibels (outRms.load (std::memory_order_relaxed), -100.0f);
    }

    void TrackGainStagePlugin::applyToBuffer (const te::PluginRenderContext& rc)
    {
        if (! isEnabled() || rc.destBuffer == nullptr || rc.bufferNumSamples <= 0)
            return;

        const auto start = juce::jmax (0, rc.bufferStartSample);
        const auto n = juce::jmin (rc.bufferNumSamples, rc.destBuffer->getNumSamples() - start);

        if (n <= 0)
            return;

        const auto channels = juce::jmin (rc.destBuffer->getNumChannels(), 32);

        double sumSq = 0.0;
        float peak = 0.0f;

        for (int ch = 0; ch < channels; ++ch)
        {
            if (auto* data = rc.destBuffer->getWritePointer (ch) + start)
            {
                for (int i = 0; i < n; ++i)
                {
                    const auto v = data[i];
                    peak = juce::jmax (peak, std::abs (v));
                    sumSq += (double) v * v;
                }
            }
        }

        const auto rms = channels > 0 && n > 0
                             ? (float) std::sqrt (sumSq / ((double) channels * n))
                             : 0.0f;

        publish (inPeak, inRms, peak, rms);

        if (isTapOnly())
        {
            publish (outPeak, outRms, peak, rms);
            return;
        }

        const auto gain = juce::Decibels::decibelsToGain ((float) (double) makeupDb.get());

        if (std::abs (gain - 1.0f) > 1.0e-6f)
            for (int ch = 0; ch < channels; ++ch)
                if (auto* data = rc.destBuffer->getWritePointer (ch) + start)
                    juce::FloatVectorOperations::multiply (data, gain, n);

        publish (outPeak, outRms, peak * gain, rms * gain);
    }

    te::Plugin::BusLayout TrackGainStagePlugin::getBusses() const
    {
        return te::Plugin::BusLayout::singleStereoInOut();
    }
}
