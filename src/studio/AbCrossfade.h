// raw-radio-studio — pure equal-gain A/B crossfade math (FR-AB-2).
//
// Header-only, engine-free helper for the reference A/B monitor plugin: keeps the
// per-sample crossfade weight (0 = mix only, 1 = reference only) and the linear
// equal-gain blend. Kept free of JUCE/Tracktion so the unit binary covers the
// boundary/continuity contract without an Edit or audio device.

#pragma once

#include <algorithm>
#include <cmath>

namespace rrs::ab_crossfade
{
    /** Short equal-gain crossfade applied when switching between the mix and the
        reference (FR-AB-2: a gesture, not a re-render, and no click). */
    inline constexpr double defaultSeconds = 0.01;

    /** Number of samples in the crossfade for `sampleRate`; 0 when the inputs are
        not usable (a caller then switches instantly). */
    inline int fadeSamplesFor (double sampleRate,
                               double seconds = defaultSeconds) noexcept
    {
        if (! (sampleRate > 0.0) || ! (seconds > 0.0))
            return 0;

        const double samples = std::round (sampleRate * seconds);

        if (! std::isfinite (samples) || samples <= 0.0)
            return 0;

        return (int) std::min (samples, 1.0e7);
    }

    /** One per-sample step of the crossfade weight toward `target` (0 or 1).
        Monotonic between the start and `target`, never overshoots, and lands on
        the EXACT `target` value once the step reaches it. A non-positive
        `stepSize` switches instantly. */
    inline float step (float weight, float target, float stepSize) noexcept
    {
        const float clampedTarget = std::clamp (target, 0.0f, 1.0f);
        const float current = std::clamp (weight, 0.0f, 1.0f);

        if (! (stepSize > 0.0f) || ! std::isfinite (stepSize))
            return clampedTarget;

        if (current < clampedTarget)
            return std::min (clampedTarget, current + stepSize);

        if (current > clampedTarget)
            return std::max (clampedTarget, current - stepSize);

        return clampedTarget;
    }

    /** Equal-gain mix-side weight: `1 - w`. */
    inline float mixWeight (float weight) noexcept
    {
        return 1.0f - std::clamp (weight, 0.0f, 1.0f);
    }

    /** Equal-gain reference-side weight: `w`. */
    inline float referenceWeight (float weight) noexcept
    {
        return std::clamp (weight, 0.0f, 1.0f);
    }

    /** Equal-gain crossfade of one sample: `mix * (1 - w) + reference * w`. */
    inline float blend (float mixSample, float referenceSample, float weight) noexcept
    {
        const float w = std::clamp (weight, 0.0f, 1.0f);
        return mixSample * (1.0f - w) + referenceSample * w;
    }

    /** Linear fade-in gain for sample `index` in [0, fadeSamples): reaches
        exactly 1.0 on the last sample; `fadeSamples <= 0` means no fade. */
    inline float fadeInGain (int index, int fadeSamples) noexcept
    {
        if (fadeSamples <= 0)
            return 1.0f;

        return std::clamp ((float) (index + 1) / (float) fadeSamples, 0.0f, 1.0f);
    }
}
