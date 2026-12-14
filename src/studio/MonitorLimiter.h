// raw-radio-studio — MONITOR-ONLY master limiter (R4-3).
//
// A simple, sample-accurate MONITOR limiter: it computes the block peak and, when
// it exceeds the ceiling, applies a gain that brings the peak down to it (instant
// attack, slow release). Below the ceiling the signal passes at UNITY — the old
// juce::dsp::Limiter applied a fixed makeup gain (~+3.75 dB) that raised quiet
// takes (M8). The +12 overload test and the “-30 dBFS stays put” test both hold.
//
// It is the DSP used by `MonitorLimiterPlugin`, which lives IN the Edit's master
// plugin chain (never in a device callback: an `AudioIODeviceCallback` that is not
// first in JUCE's list only receives a SHARED temp buffer — uncleared, summed into
// the real output after the engine rendered — so it cannot limit the engine output).
// The plugin bypasses in offline render, so `WavExport`/stems are unaffected
// (FR-MST-2).
//
// RT-safety: `process()` only reads/writes scalars and preallocated atomics; no
// allocation, locks or I/O. The ceiling/enabled are atomics set on the message
// thread and read here (M5: no DSP mutation from two threads).

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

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

        /** Ceiling in dBTP. The public UI ceiling is clamped to [-6, 0], but the
            internal processor ceiling may be wider: the limiter sits BEFORE the
            master volume in the graph, so it compensates that gain (a +12 dB master
            => an internal threshold of ceiling-12). */
        void setCeilingDb (float db) noexcept
        {
            ceilingDb.store (juce::jlimit (-60.0f, 60.0f, db));
        }

        float getCeilingDb() const noexcept                 { return ceilingDb.load(); }

        /** Next ceiling in the UI cycle (-6 -> -3 -> -1 -> 0 -> -6). Pure/tested. */
        static float nextCeilingDb (float current) noexcept
        {
            constexpr float ceilings[] = { -6.0f, -3.0f, -1.0f, 0.0f };
            int index = 0;

            for (int i = 0; i < 4; ++i)
                if (std::abs (ceilings[i] - current) < 0.25f)
                    index = i;

            return ceilings[(index + 1) % 4];
        }

        /** Processes the monitor output in place. NULL channel pointers (an
            unopened/silent device channel) are skipped, never dereferenced (B1). */
        void process (float* const* channels, int numChannels, int numSamples) noexcept;

        /** Peak gain reduction since the last read (dB, >= 0), max-hold. Kept for
            tests/back-compat; the UI uses the non-destructive `peekGainReductionDb`. */
        float getAndClearGainReductionDb() noexcept         { return grMax.exchange (0.0f); }

        /** Non-destructive GR read (the meter panels use this so a hidden panel
            cannot "eat" the value the visible one needs). Decays in `process()`. */
        float peekGainReductionDb() const noexcept          { return grMax.load (std::memory_order_relaxed); }

    private:
        bool prepared = false;
        std::atomic<bool> enabled { true };
        std::atomic<float> ceilingDb { defaultCeilingDb };
        std::atomic<float> grMax { 0.0f };
        float smoothedGain = 1.0f;   // audio-thread only
        int preparedChannels = 0;
        double sampleRate = 0.0;
    };
}
