// raw-radio-studio — MONITOR-ONLY master limiter (R4-3).

#include "MonitorLimiter.h"

namespace rrs
{
    void MonitorLimiter::prepare (double newSampleRate, int blockSize, int numChannels) noexcept
    {
        if (newSampleRate <= 0.0 || blockSize <= 0 || numChannels <= 0)
            return;

        sampleRate = newSampleRate;
        preparedChannels = numChannels;
        prepared = true;
        reset();
    }

    void MonitorLimiter::reset() noexcept
    {
        smoothedGain = 1.0f;
        grMax.store (0.0f);
    }

    void MonitorLimiter::process (float* const* channels, int numChannels, int numSamples) noexcept
    {
        if (! prepared || channels == nullptr || numSamples <= 0)
            return;

        if (! enabled.load())
        {
            if (sampleRate > 0.0)
                grMax.store (grMax.load (std::memory_order_relaxed)
                                 * (float) std::exp (-(double) numSamples / (0.5 * sampleRate)),
                             std::memory_order_relaxed);
            return;
        }

        // Decay the max-hold so a non-destructive peek eventually returns to 0.
        if (sampleRate > 0.0)
            grMax.store (grMax.load (std::memory_order_relaxed)
                             * (float) std::exp (-(double) numSamples / (0.5 * sampleRate)),
                         std::memory_order_relaxed);

        // Collect the non-null channels (B1: JUCE hands NULL for a channel that is
        // not open — never build an AudioBlock over it).
        float* pointers[32] {};
        int count = 0;

        for (int ch = 0; ch < juce::jmin (numChannels, juce::jmin (preparedChannels, 32)); ++ch)
            if (channels[ch] != nullptr)
                pointers[count++] = channels[ch];

        if (count <= 0)
            return;

        float peak = 0.0f;

        for (int ch = 0; ch < count; ++ch)
            for (int i = 0; i < numSamples; ++i)
                peak = juce::jmax (peak, std::abs (pointers[ch][i]));

        const auto ceilingLinear = juce::Decibels::decibelsToGain (
            juce::jlimit (minCeilingDb, maxCeilingDb, ceilingDb.load()));

        const auto target = peak > ceilingLinear && peak > 0.0f
                                ? ceilingLinear / peak
                                : 1.0f;

        // Instant attack (never let a peak through), slow release (~120 ms).
        if (target < smoothedGain)
            smoothedGain = target;
        else
        {
            // Release is per BLOCK, so the coefficient must use the block length
            // (numSamples / (0.12 s)) — the old per-SAMPLE coefficient applied once
            // per block made the release ~55 s instead of ~120 ms (M8).
            const auto releaseStep = sampleRate > 0.0
                                         ? (float) (1.0 - std::exp (-(double) numSamples
                                                                    / (0.12 * sampleRate)))
                                         : 0.001f;
            smoothedGain = juce::jmin (target, smoothedGain + releaseStep);
        }

        if (smoothedGain < 0.999999f)
        {
            for (int ch = 0; ch < count; ++ch)
                juce::FloatVectorOperations::multiply (pointers[ch], smoothedGain, numSamples);

            const auto gr = -juce::Decibels::gainToDecibels (smoothedGain, -100.0f);
            auto current = grMax.load (std::memory_order_relaxed);

            while (gr > current
                   && ! grMax.compare_exchange_weak (current, gr, std::memory_order_relaxed))
            {
            }
        }
    }
}
