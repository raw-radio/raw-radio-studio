// raw-radio-studio — gain-staging hints (Epic 9, R4).
//
// Pure, engine-free logic: "FX loss −N dB -> suggest makeup +N", and "low input".
// Nothing here applies a change: the UI shows a suggestion + an Apply button; the
// analog input gain is always raised on the console by the engineer.

#pragma once

#include <algorithm>
#include <cmath>

namespace rrs::gainstage
{
    /** Minimum sustained drop before suggesting makeup. */
    inline constexpr float lossThresholdDb = 3.0f;
    /** Window a drop must hold before it is not a transient. */
    inline constexpr double lossWindowMs = 2000.0;
    /** Makeup slider range (post-FX, before the fader). */
    inline constexpr float minMakeupDb = -12.0f;
    inline constexpr float maxMakeupDb = 24.0f;
    inline constexpr float makeupStepDb = 0.5f;
    /** Low-input hint. */
    inline constexpr float lowInputDb = -40.0f;
    inline constexpr double lowInputWindowMs = 3000.0;

    /** Suggested makeup for a sustained footprint. Returns 0 when post-FX is not
        at least `lossThresholdDb` below pre-FX (no suggestion). Clamped to the
        makeup range ceiling, rounded to the slider step. */
    inline float suggestMakeupDb (float preFxDb, float postFxDb) noexcept
    {
        if (! (preFxDb > postFxDb + lossThresholdDb))
            return 0.0f;

        const auto loss = preFxDb - postFxDb;
        const auto clamped = std::min (maxMakeupDb, loss);
        return std::round (clamped / makeupStepDb) * makeupStepDb;
    }

    /** A leaky "condition held for N ms" accumulator. Feed `update(condition, dtMs)`
        once per UI tick; returns true once the condition has held continuously for
        `requiredMs`. A transient resets the clock. */
    class SustainedCondition
    {
    public:
        explicit SustainedCondition (double requiredMsIn) : requiredMs (requiredMsIn) {}

        bool update (bool condition, double dtMs) noexcept
        {
            if (condition)
                heldMs += std::max (0.0, dtMs);
            else
                heldMs = 0.0;

            return heldMs >= requiredMs;
        }

        void reset() noexcept { heldMs = 0.0; }
        double held() const noexcept { return heldMs; }

    private:
        double requiredMs = 0.0;
        double heldMs = 0.0;
    };

    /** Low input: peak below `-40 dBFS` for `lowInputWindowMs`. */
    inline bool isLowInput (float peakDb, double heldMs) noexcept
    {
        return peakDb < lowInputDb && heldMs >= lowInputWindowMs;
    }

    /** Clamp a requested FX slot to the FX zone [lower, upper]: a negative request
        means "just before `upper`"; anything outside lands at the zone edge. If the
        bounds are inverted (taps missing) it returns `lower` and the caller decides
        whether clamping is meaningful at all. */
    inline int fxInsertIndex (int lower, int upper, int requested) noexcept
    {
        if (upper < lower)
            return lower;

        if (requested < lower || requested > upper)
            return upper;

        return requested;
    }
}
