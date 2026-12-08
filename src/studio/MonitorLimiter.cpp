// raw-radio-studio — MONITOR-ONLY master limiter (R4-3).

#include "MonitorLimiter.h"

namespace rrs
{
    void MonitorLimiter::prepare (double sampleRate, int blockSize, int numChannels) noexcept
    {
        if (sampleRate <= 0.0 || blockSize <= 0 || numChannels <= 0)
            return;

        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sampleRate;
        spec.maximumBlockSize = (juce::uint32) blockSize;
        spec.numChannels = (juce::uint32) numChannels;

        limiter.prepare (spec);
        limiter.setThreshold (ceilingDb.load());
        limiter.setRelease (60.0f);
        limiter.reset();
        preparedChannels = numChannels;
        prepared = true;
    }

    void MonitorLimiter::reset() noexcept
    {
        limiter.reset();
        grMax.store (0.0f);
    }

    void MonitorLimiter::process (float* const* channels, int numChannels, int numSamples) noexcept
    {
        if (! prepared || ! enabled.load() || channels == nullptr || numSamples <= 0)
            return;

        const auto channelsToUse = juce::jmin (numChannels, preparedChannels);

        if (channelsToUse <= 0)
            return;

        float* pointers[32] {};

        for (int ch = 0; ch < channelsToUse; ++ch)
            pointers[ch] = channels[ch];

        juce::dsp::AudioBlock<float> block (pointers, (size_t) channelsToUse, (size_t) numSamples);
        auto magnitude = [&] ()
        {
            float peak = 0.0f;

            for (int ch = 0; ch < channelsToUse; ++ch)
                if (pointers[ch] != nullptr)
                    for (int i = 0; i < numSamples; ++i)
                        peak = juce::jmax (peak, std::abs (pointers[ch][i]));

            return peak;
        };

        const auto before = magnitude();

        juce::dsp::ProcessContextReplacing<float> context (block);
        limiter.process (context);

        // The library limiter clamps at 0 dBFS internally; scale by the ceiling so
        // the MONITOR output is held at the requested dBTP (default -1 dBFS).
        block.multiplyBy (juce::Decibels::decibelsToGain (ceilingDb.load()));

        const auto after = magnitude();

        if (before > 0.000001f && after > 0.000001f && after < before)
        {
            const auto reduction = juce::Decibels::gainToDecibels (before / after, 0.0f);
            auto current = grMax.load (std::memory_order_relaxed);

            while (reduction > current
                   && ! grMax.compare_exchange_weak (current, reduction, std::memory_order_relaxed))
            {
            }
        }
    }
}
