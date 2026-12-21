// raw-radio-studio — automation parameter converter (P2-1a; FR-AUT-1/2).
//
// ONE converter between parameter units and the value an engine `AutomationCurve`
// stores (FR-AUT-2). Pure: juce_core only (no engine, no GUI), so the unit-test
// binary can cover the extremes and round-trips without Tracktion.
//
// The studio automates exactly two parameters on every track and on the master
// (FR-AUT-1/8):
//
//   * Volume — parameter units are dB in [-60, +12] (the legacy recipe range).
//     `VolumeAndPanPlugin::volParam` / `Edit::getMasterSliderPosParameter()` have a
//     value range of 0..1 and store the FADER POSITION, so dB <-> curve value goes
//     through the engine's own fader law (`decibelsToVolumeFaderPosition` /
//     `volumeFaderPositionToDB` in tracktion_AudioUtilities.cpp):
//         pos = exp ((dB - 6) * (1 / 20))   (for dB > -100), 0 otherwise
//         dB  = 20 * log (pos) + 6          (for pos > 0),  -100 otherwise
//     The formula is reproduced here bit-for-bit so the single converter can live
//     on this side of the engine boundary; the integration tests cross-check the
//     curve values against the engine conversion.
//
//   * Pan — parameter units are -1..+1. The `panParam` value range is -1..+1
//     (VolumeAndPanPlugin ctor, both track and master), so the curve stores the
//     NATIVE pan value; the normalised 0..1 form ((pan + 1) / 2) is only the
//     UI/lane representation.
//
// Linked-pair pan (FR-AUT-1 / FR-MX-4): the pair has ONE shift/balance curve and
// each member's curve is `clamp(base_i + shift)` with the same base rule as
// `Session::setLinkGroupPan`: base -1 for the first member, +1 for the rest, 0
// for a one-member group. A single clamped member loses the excess, so the
// collapse reads the member that is NOT saturated at its edge; the shift
// therefore round-trips for every s in -1..+1 (see collapsePairPan).

#pragma once

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace rrs::automation
{
    /** The automated parameter family (volume or pan — FR-AUT-1/8). */
    enum class Parameter
    {
        Volume,
        Pan
    };

    /** One automation point: time in seconds, `value` in PARAMETER units (dB for
        Volume, -1..+1 for Pan), `curve` is Tracktion's segment shape (-1..+1,
        0 = linear). */
    struct Point
    {
        double timeSeconds = 0.0;
        float value = 0.0f;
        float curve = 0.0f;
    };

    inline constexpr float minVolumeDb = -60.0f;
    inline constexpr float maxVolumeDb = 12.0f;
    inline constexpr float minPan = -1.0f;
    inline constexpr float maxPan = 1.0f;
    inline constexpr float minCurve = -1.0f;
    inline constexpr float maxCurve = 1.0f;

    /** The engine's fader law (see the header comment). */
    inline float decibelsToFaderPosition (float db) noexcept
    {
        return (db > -100.0f) ? std::exp ((db - 6.0f) * (1.0f / 20.0f)) : 0.0f;
    }

    inline float faderPositionToDecibels (float position) noexcept
    {
        return (position > 0.0f) ? (20.0f * std::log (position)) + 6.0f : -100.0f;
    }

    inline constexpr const char* parameterName (Parameter parameter) noexcept
    {
        return parameter == Parameter::Volume ? "volume" : "pan";
    }

    inline constexpr float minValue (Parameter parameter) noexcept
    {
        return parameter == Parameter::Volume ? minVolumeDb : minPan;
    }

    inline constexpr float maxValue (Parameter parameter) noexcept
    {
        return parameter == Parameter::Volume ? maxVolumeDb : maxPan;
    }

    /** Clamps a parameter-unit value to its valid range. NaN becomes 0; infinities
        saturate to the matching end. */
    inline float clampValue (Parameter parameter, float value) noexcept
    {
        if (std::isnan (value))
            return 0.0f;

        return std::clamp (value, minValue (parameter), maxValue (parameter));
    }

    inline float clampCurve (float curve) noexcept
    {
        if (std::isnan (curve))
            return 0.0f;

        return std::clamp (curve, minCurve, maxCurve);
    }

    /** Parameter units -> the value stored in the engine curve. Volume: clamped dB
        to a fader position 0..1. Pan: the native pan -1..+1 (clamped). */
    inline float valueToCurveValue (Parameter parameter, float value) noexcept
    {
        const auto clamped = clampValue (parameter, value);

        if (parameter == Parameter::Volume)
            return decibelsToFaderPosition (clamped);

        return clamped;
    }

    /** The engine curve value -> parameter units. Volume: fader position to dB
        (-100 for position 0, the engine law; the legacy range goes to +12 dB, i.e.
        a fader position above 1 that the engine parameter itself clips to its
        0..1 range, so the round-trip of the legacy range stays exact). Pan: native
        pan -1..+1. */
    inline float curveValueToValue (Parameter parameter, float curveValue) noexcept
    {
        if (parameter == Parameter::Volume)
            return faderPositionToDecibels (curveValue);

        return clampValue (Parameter::Pan, curveValue);
    }

    /** Parameter units -> normalised form (the UI/lane representation). Volume
        already is the fader position (0..1 for the +6 dB fader travel; above 1
        for the legacy dB range up to +12); pan maps -1..+1 to 0..1. */
    inline float valueToNormalised (Parameter parameter, float value) noexcept
    {
        if (parameter == Parameter::Volume)
            return valueToCurveValue (Parameter::Volume, value);

        return (clampValue (Parameter::Pan, value) + 1.0f) * 0.5f;
    }

    /** Normalised form -> parameter units (inverse of valueToNormalised). The pan
        normalised value is clamped to 0..1; the volume fader position is clamped
        only below 0 (above +6 dB the legacy range keeps its position > 1). */
    inline float normalisedToValue (Parameter parameter, float normalised) noexcept
    {
        if (std::isnan (normalised))
            return 0.0f;

        if (parameter == Parameter::Volume)
            return faderPositionToDecibels (std::max (0.0f, normalised));

        return std::clamp (normalised, 0.0f, 1.0f) * 2.0f - 1.0f;
    }

    /** Validates a whole curve BEFORE anything is mutated. Returns an empty string
        when valid, otherwise the exact user-facing reason (non-finite, negative or
        backwards time, value outside the parameter range, curve outside -1..+1).
        The wording matches the legacy track volume automation errors. */
    inline juce::String validatePoints (Parameter parameter, const std::vector<Point>& points)
    {
        if (points.empty())
            return juce::String ("A ") + parameterName (parameter)
                   + " automation curve needs at least one point.";

        const auto field = juce::String (parameter == Parameter::Volume ? "gainDb" : "pan");
        const auto minV = minValue (parameter);
        const auto maxV = maxValue (parameter);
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

            if (point.value < minV || point.value > maxV)
                return where + ": " + field + " " + juce::String (point.value, 3)
                       + " is outside " + juce::String (minV, 1) + " .. "
                       + juce::String (maxV, 1);

            if (point.curve < minCurve || point.curve > maxCurve)
                return where + ": curve " + juce::String (point.curve, 3)
                       + " is outside -1 .. 1";

            previousTime = point.timeSeconds;
        }

        return {};
    }

    /** Base pan offset of a linked-pair member (same rule as setLinkGroupPan). */
    inline constexpr float pairPanBase (int memberIndex, int memberCount) noexcept
    {
        if (memberCount <= 1)
            return 0.0f;

        return memberIndex == 0 ? -1.0f : 1.0f;
    }

    /** Pair shift/balance -> a member's native pan: clamp(base + shift). Clamp edges
        lose the excess (documented). */
    inline float expandPairPan (float shift, int memberIndex, int memberCount) noexcept
    {
        return std::clamp (pairPanBase (memberIndex, memberCount)
                               + std::clamp (shift, minPan, maxPan),
                           minPan, maxPan);
    }

    /** Collapses a whole pair's member pan values (in group member order) back to
        the pair shift/balance. `expandPairPan` clamps each member at +/-1, so a
        single clamped member loses the excess; the collapse therefore looks for a
        member whose value is strictly INSIDE its clamp edge and inverts
        `value_i - base_i` there. At s = 0 both members sit on their edges
        (base -1 -> -1, base +1 -> +1), where the fallback 0 is the exact shift.
        A single-member group has base 0 and is the value itself. The result is
        always clamped to -1..+1, and for every s in -1..+1
        `expandPairPan (collapsePairPan (expand (s))) == expand (s)`. */
    inline float collapsePairPan (const float* memberValues, int memberCount) noexcept
    {
        if (memberValues == nullptr || memberCount <= 0)
            return 0.0f;

        if (memberCount == 1)
            return std::clamp (memberValues[0], minPan, maxPan);

        for (int i = 0; i < memberCount; ++i)
        {
            const auto base = pairPanBase (i, memberCount);
            const auto value = std::clamp (memberValues[i], minPan, maxPan);

            if (base < 0.0f)
            {
                if (value > minPan)
                    return std::clamp (value - base, minPan, maxPan);
            }
            else if (base > 0.0f)
            {
                if (value < maxPan)
                    return std::clamp (value - base, minPan, maxPan);
            }
            else
            {
                return std::clamp (value - base, minPan, maxPan);
            }
        }

        return 0.0f;
    }
}
