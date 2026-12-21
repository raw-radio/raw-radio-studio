// raw-radio-studio — plugin parameter automation units and validation (P2-2a; FR-AUT-8).
//
// The studio talks NORMALISED 0..1 values to callers for plugin parameters; the
// engine's `AutomatableParameter::valueRange` (`juce::NormalisableRange<float>`)
// maps them to the parameter's NATIVE units (min/max/skew — the range is the
// engine's own, never duplicated here). The engine's `AutomationCurve` stores the
// NATIVE value, so Session converts on write/read through this ONE pure helper
// (the unit-test binary covers the mapping and the validation without Tracktion).
//
// Plugin parameters differ from the track volume/pan converter in AutomationMap.h:
// there the two parameter families have fixed domains; here every plugin parameter
// carries its own `NormalisableRange<float>` (including skew/symmetric skew and
// optional custom lambdas), so this module takes the range as an argument.
//
// Validation mirrors `automation::validatePoints` wording (finite, time >= 0,
// non-decreasing time, curve -1..+1) plus the normalised value range 0..1 and the
// per-curve point limit. An EMPTY list is valid and means "clear the curve"
// (`Session::setPluginParameterAutomation` clears; point edits may delete the last
// point). Duplicate times are allowed (legacy engine behaviour).

#pragma once

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace rrs::pluginparam
{
    /** One plugin automation point in NORMALISED units: `value` is 0..1 (the
        parameter's normalised position), `curve` is Tracktion's segment shape
        (-1..+1, 0 = linear). */
    struct Point
    {
        double timeSeconds = 0.0;
        float value = 0.0f;
        float curve = 0.0f;
    };

    /** Maximum number of points on one plugin parameter curve (P2-2a). */
    inline constexpr int maxPoints = 10000;

    inline constexpr float minNormalised = 0.0f;
    inline constexpr float maxNormalised = 1.0f;
    inline constexpr float minCurve = -1.0f;
    inline constexpr float maxCurve = 1.0f;

    /** Clamps a normalised value to 0..1; NaN -> 0 (matching AutomationMap). */
    inline float clampNormalised (float value) noexcept
    {
        if (std::isnan (value))
            return 0.0f;

        return std::clamp (value, minNormalised, maxNormalised);
    }

    inline float clampCurve (float curve) noexcept
    {
        if (std::isnan (curve))
            return 0.0f;

        return std::clamp (curve, minCurve, maxCurve);
    }

    /** Normalised 0..1 -> the parameter's NATIVE value, through the parameter's
        own `NormalisableRange` (min/max/skew and any custom remap). NaN maps to
        the range start; +/-Inf saturate to the matching end; a degenerate range
        (end <= start) returns its start. */
    inline float normalisedToNative (const juce::NormalisableRange<float>& range,
                                     float normalised) noexcept
    {
        const auto span = range.getRange();

        if (span.getLength() <= 0.0f)
            return span.getStart();

        if (std::isnan (normalised))
            return range.convertFrom0to1 (minNormalised);

        return range.convertFrom0to1 (std::clamp (normalised, minNormalised, maxNormalised));
    }

    /** Native value -> normalised 0..1 (inverse of `normalisedToNative`). NaN maps
        to 0; out-of-range and +/-Inf saturate (the NormalisableRange clamps to
        0..1); a degenerate range returns 0. */
    inline float nativeToNormalised (const juce::NormalisableRange<float>& range,
                                     float native) noexcept
    {
        const auto span = range.getRange();

        if (span.getLength() <= 0.0f)
            return minNormalised;

        if (std::isnan (native))
            return minNormalised;

        return range.convertTo0to1 (native);
    }

    /** Validates a whole curve BEFORE anything is mutated. Returns an empty string
        when valid, otherwise the exact user-facing reason. An empty list is valid
        (it means "clear the curve"). The wording matches `automation::validatePoints`
        for the shared checks. */
    inline juce::String validatePoints (const std::vector<Point>& points)
    {
        if ((int) points.size() > maxPoints)
            return "too many points: " + juce::String ((int) points.size())
                   + " (at most " + juce::String (maxPoints)
                   + " per plugin parameter curve)";

        double previousTime = 0.0;

        for (int i = 0; i < (int) points.size(); ++i)
        {
            const auto& point = points[(size_t) i];
            const auto where = "points[" + juce::String (i) + "]";

            if (! std::isfinite (point.timeSeconds) || ! std::isfinite (point.value)
                || ! std::isfinite (point.curve))
                return where + ": not a finite number";

            if (point.timeSeconds < 0.0)
                return where + ": time must be >= 0";

            if (i > 0 && point.timeSeconds < previousTime)
                return where + ": time must not go backwards";

            if (point.value < minNormalised || point.value > maxNormalised)
                return where + ": value " + juce::String (point.value, 3)
                       + " is outside 0 .. 1";

            if (point.curve < minCurve || point.curve > maxCurve)
                return where + ": curve " + juce::String (point.curve, 3)
                       + " is outside -1 .. 1";

            previousTime = point.timeSeconds;
        }

        return {};
    }
}
