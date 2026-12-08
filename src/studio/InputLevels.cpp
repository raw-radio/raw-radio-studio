// raw-radio-studio — per-channel input level accumulator (Epic 9, R2-A3).

#include "InputLevels.h"

#include <cmath>

namespace rrs
{
    void InputLevels::reset() noexcept
    {
        for (int ch = 0; ch < maxChannels; ++ch)
        {
            peak[ch].store (0.0f, std::memory_order_relaxed);
            rms[ch].store (0.0f, std::memory_order_relaxed);
        }
    }

    void InputLevels::push (int channel, const float* const* data, const int* strides,
                            int numChannelsToUse, int numFrames) noexcept
    {
        if (channel < 0 || channel >= maxChannels || data == nullptr || numFrames <= 0)
            return;

        float peakValue = 0.0f;
        double sumSquares = 0.0;
        int samples = 0;

        for (int ch = 0; ch < numChannelsToUse; ++ch)
        {
            const float* source = data[ch];

            if (source == nullptr)
                continue;

            const auto stride = strides != nullptr ? juce::jmax (1, strides[ch]) : 1;

            for (int i = 0; i < numFrames; ++i)
            {
                const float s = source[(size_t) i * (size_t) stride];
                const float a = std::abs (s);

                if (a > peakValue)
                    peakValue = a;

                sumSquares += (double) s * (double) s;
                ++samples;
            }
        }

        peak[channel].store (peakValue, std::memory_order_relaxed);
        rms[channel].store ((float) std::sqrt (sumSquares / juce::jmax (1, samples)),
                            std::memory_order_relaxed);
    }

    void InputLevels::push (int channel, const float* const* data, int numChannelsToUse,
                            int numFrames) noexcept
    {
        push (channel, data, nullptr, numChannelsToUse, numFrames);
    }

    void InputLevels::pushScaled (int channel, const float* data, int stride, int numFrames,
                                  float gain) noexcept
    {
        if (channel < 0 || channel >= maxChannels || data == nullptr || numFrames <= 0)
            return;

        const auto step = juce::jmax (1, stride);
        float peakValue = 0.0f;
        double sumSquares = 0.0;

        for (int i = 0; i < numFrames; ++i)
        {
            const auto s = data[(size_t) i * (size_t) step] * gain;
            const auto a = std::abs (s);

            if (a > peakValue)
                peakValue = a;

            sumSquares += (double) s * (double) s;
        }

        peak[channel].store (peakValue, std::memory_order_relaxed);
        rms[channel].store ((float) std::sqrt (sumSquares / (double) numFrames),
                            std::memory_order_relaxed);
    }

    void InputLevels::pushValue (int channel, float level) noexcept
    {
        if (channel < 0 || channel >= maxChannels)
            return;

        const auto value = juce::jlimit (0.0f, 8.0f, level);
        peak[channel].store (value, std::memory_order_relaxed);
        rms[channel].store (value, std::memory_order_relaxed);
    }

    float InputLevels::peekPeak (int channel) const noexcept
    {
        return channel >= 0 && channel < maxChannels
                   ? peak[channel].load (std::memory_order_relaxed)
                   : 0.0f;
    }

    float InputLevels::peekRms (int channel) const noexcept
    {
        return channel >= 0 && channel < maxChannels
                   ? rms[channel].load (std::memory_order_relaxed)
                   : 0.0f;
    }
}
