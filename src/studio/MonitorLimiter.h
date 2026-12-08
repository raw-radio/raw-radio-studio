// raw-radio-studio — MONITOR-ONLY master limiter (R4-3).
//
// Library DSP only (`juce::dsp::Limiter`: two compressors + a 0 dB hard clipper).
// It lives at the very end of the monitor output (the device callback), NEVER in
// the edit's master chain, so `WavExport` is unaffected (FR-MST-2: render levels
// are set by normalisation).
//
// RT-safety: the limiter is prepared in `audioDeviceAboutToStart`; `process()` only
// touches preallocated state and atomics (no locks, no allocation, no I/O).

#pragma once

#include <juce_dsp/juce_dsp.h>

#include <atomic>

namespace rrs
{
    class MonitorLimiter
    {
    public:
        static constexpr float minCeilingDb = -6.0f;
        static constexpr float maxCeilingDb = 0.0f;
        static constexpr float defaultCeilingDb = -1.0f;

        void prepare (double sampleRate, int blockSize, int numChannels) noexcept;
        void reset() noexcept;

        void setEnabled (bool shouldEnable) noexcept        { enabled.store (shouldEnable); }
        bool isEnabled() const noexcept                     { return enabled.load(); }
        bool isPrepared() const noexcept                    { return prepared; }

        /** Ceiling in dBTP, clamped to [-6, 0]. */
        void setCeilingDb (float db) noexcept
        {
            const auto clamped = juce::jlimit (minCeilingDb, maxCeilingDb, db);
            ceilingDb.store (clamped);

            if (prepared)
                limiter.setThreshold (clamped);
        }

        float getCeilingDb() const noexcept                 { return ceilingDb.load(); }

        /** Processes the monitor output in place. `channels` holds `numChannels`
            writable pointers of `numSamples` each. */
        void process (float* const* channels, int numChannels, int numSamples) noexcept;

        /** Peak gain reduction since the last read (dB, >= 0), max-hold. */
        float getAndClearGainReductionDb() noexcept         { return grMax.exchange (0.0f); }

    private:
        juce::dsp::Limiter<float> limiter;
        bool prepared = false;
        std::atomic<bool> enabled { true };
        std::atomic<float> ceilingDb { defaultCeilingDb };
        std::atomic<float> grMax { 0.0f };
        int preparedChannels = 0;
    };
}
