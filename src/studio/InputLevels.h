// raw-radio-studio — per-channel input level accumulator (Epic 9, R2-A3).
//
// Engine-free on purpose (no choc/Tracktion types here): the audio-thread-safe
// storage and the peak/RMS maths live in their own translation unit so both the
// JUCE/Tracktion input callback and the unit tests can use them.
//
// Up to 32 channels, one peak + one RMS slot each. Written on the audio thread
// with plain atomic stores (no allocation, no locks, no branching beyond bounds
// checks); read by the UI timer through `peekPeak`/`peekRms`.

#pragma once

#include <juce_core/juce_core.h>

#include <atomic>

namespace rrs
{
    struct InputLevels
    {
        static constexpr int maxChannels = 32;

        std::atomic<float> peak[maxChannels] {};
        std::atomic<float> rms[maxChannels] {};

        InputLevels() noexcept = default;

        void reset() noexcept;

        /** Measures `numChannels` channels (each `strides[ch]` samples apart) of
            `numFrames` frames and stores the result in slot `channel`. A mono or
            stereo device buffer is collapsed to one slot: peak = loudest sample,
            RMS over all samples of all its channels. Out-of-range slots are
            ignored (never a crash, never UB on the audio thread). */
        void push (int channel, const float* const* data, const int* strides,
                   int numChannelsToUse, int numFrames) noexcept;

        /** Stride-1 convenience form. */
        void push (int channel, const float* const* data, int numChannelsToUse,
                   int numFrames) noexcept;

        /** Measures a mono block with a linear gain applied (trim). No temp
            buffer: peak and RMS are scaled analytically. */
        void pushScaled (int channel, const float* data, int stride, int numFrames,
                         float gain) noexcept;

        /** Stores an already-measured level (linear gain) in `channel`. Used by the
            per-DEVICE level-measurer clients (message thread), which keep metering
            alive across playback-context rebuilds and are independent of the
            monitor mode. */
        void pushValue (int channel, float level) noexcept;

        float peekPeak (int channel) const noexcept;
        float peekRms (int channel) const noexcept;
    };
}
