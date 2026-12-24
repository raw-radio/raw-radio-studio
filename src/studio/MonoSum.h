// raw-radio-studio — mono-fold arithmetic and mono-check delta (FR-MM-17,
// P5-3.1; contract in docs/MONO_CHECK.md §2/§3).
//
// Pure header-only helpers (no engine, no DSP): the mono fold-down is the
// canonical arithmetic `mono = 0.5 * (L + R)`; loudness / true-peak of the
// folded signal come from the engine's own `te::LoudnessMeter` in WavExport
// (NG9 — no analyser of our own here).

#pragma once

#include <cmath>

namespace rrs::mono_sum
{
    /** Canonical fold-down gain ("−3 dB compensation for L+R"). */
    inline constexpr float foldGain = 0.5f;

    /** One folded mono sample: `0.5 * (L + R)` (docs/MONO_CHECK.md §2). */
    inline float foldSample (float left, float right) noexcept
    {
        return foldGain * (left + right);
    }

    /** Folds `numSamples` stereo frames from the L/R channels into `destination`
        (non-aliasing with the inputs). Only the first two channels take part. */
    inline void foldStereoToMono (const float* left, const float* right,
                                  float* destination, int numSamples) noexcept
    {
        for (int i = 0; i < numSamples; ++i)
            destination[i] = foldSample (left[i], right[i]);
    }

    /** `deltaStereoMonoLu = monoSumIntegratedLufs - integratedLufs` (LU). Any
        non-finite operand (e.g. the meter's reading of silence) yields `0.0f`
        — the v1 contract; the raw readings are still reported untouched. */
    inline float computeDeltaStereoMonoLu (float monoSumIntegratedLufs,
                                           float stereoIntegratedLufs) noexcept
    {
        if (! std::isfinite (monoSumIntegratedLufs)
            || ! std::isfinite (stereoIntegratedLufs))
            return 0.0f;

        return monoSumIntegratedLufs - stereoIntegratedLufs;
    }
}
