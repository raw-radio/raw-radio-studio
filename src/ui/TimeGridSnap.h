// raw-radio-studio — seconds-grid snap for clip edits (Epic 8 phase 4, E8-4.2).
//
// Pure, header-only, JUCE-free maths for the timeline snap grid:
//
//   * the grid steps are the owner-agreed 0.1 / 0.25 / 1 s (default 0.25), OFF
//     by default (`ui.timeSnapEnabled=false`, `ui.timeSnapSeconds=0.25`);
//   * `nearestGrid()` is O(1) (`floor(t/step + 0.5) * step`, measured from 0) —
//     the old clip snap built a vector of every whole second in the session
//     (O(length) per drag event);
//   * edge snapping (clip boundaries, session start, playhead) is ALWAYS on and
//     wins when it is closer than the grid (ties resolve to the edge — the
//     existing deterministic edge tie-break to the smaller time still applies);
//   * the hairline grid is only drawn when the step is readable on screen
//     (`hairlinesReadable`: at least `minHairlineSpacingPx` between lines);
//   * Alt (the caller's `bypass`) skips BOTH the grid and the edges — the
//     setting is untouched for the next gesture.
//
// The tie-break of `nearestGrid` is fixed: an exact half-way candidate rounds
// UP (to the later grid line), so the result never depends on floating-point
// shape or collection order.

#pragma once

#include <juce_core/juce_core.h>

#include <cmath>
#include <string>
#include <vector>

#include "ui/ClipSnap.h"

namespace rrs::timesnap
{
    /** App defaults (one place: the settings reader uses them on a missing key). */
    inline constexpr bool defaultEnabled = false;
    inline constexpr double defaultSeconds = 0.25;

    /** The three step choices (seconds), sorted. */
    inline constexpr double steps[] = { 0.1, 0.25, 1.0 };

    inline bool isValidStep (double seconds) noexcept
    {
        for (const double step : steps)
            if (std::abs (seconds - step) <= 1.0e-9)
                return true;

        return false;
    }

    /** Returns `seconds` when it is one of 0.1 / 0.25 / 1, else `fallback`. */
    inline double validStepOr (double seconds, double fallback = defaultSeconds) noexcept
    {
        return isValidStep (seconds) ? seconds : fallback;
    }

    /** The effective grid step from the two persisted settings: 0 when off (or
        an invalid step), otherwise the validated step. */
    inline double stepForSetting (bool enabled, double seconds) noexcept
    {
        return enabled ? validStepOr (seconds) : 0.0;
    }

    /** Persisted text for `ui.timeSnapSeconds`: `0.1` / `0.25` / `1`. */
    inline const char* stepSettingName (double seconds) noexcept
    {
        if (std::abs (seconds - 0.1) <= 1.0e-9)
            return "0.1";
        if (std::abs (seconds - 1.0) <= 1.0e-9)
            return "1";

        return "0.25";
    }

    /** Strict parser for `ui.timeSnapSeconds`. Accepts only 0.1 / 0.25 / 1;
        a missing, empty, "off" or garbled value falls back to the default 0.25
        (`ui.timeSnapEnabled` is the off switch, so "off" is never a valid step). */
    inline double stepFromSetting (const std::string& text,
                                   double fallback = defaultSeconds) noexcept
    {
        if (text == "0.1")
            return 0.1;
        if (text == "0.25")
            return 0.25;
        if (text == "1")
            return 1.0;

        return validStepOr (fallback, defaultSeconds);
    }

    /** Nearest grid line to `candidateSeconds` (measured from 0) — O(1).
        Deterministic tie-break: exactly half-way rounds UP (the later grid line).
        A non-positive or non-finite step, or a non-finite candidate, returns the
        candidate unchanged. */
    inline double nearestGrid (double candidateSeconds, double stepSeconds) noexcept
    {
        if (! (stepSeconds > 0.0) || ! std::isfinite (stepSeconds)
            || ! std::isfinite (candidateSeconds))
            return candidateSeconds;

        // `+ 0.5` gives nearest; the tiny epsilon makes a decimal half-way
        // (0.05 / 0.1, 0.125 / 0.25) land on the UPPER line despite binary
        // representation error, so the tie rule is deterministic.
        const auto index = std::floor (candidateSeconds / stepSeconds + 0.5 + 1.0e-9);
        return index * stepSeconds;
    }

    /** Minimum on-screen distance between grid hairlines (px). Below this the
        grid is not drawn — a solid wall of lines is noise, not a grid. */
    inline constexpr double minHairlineSpacingPx = 6.0;

    /** True when a grid of `stepSeconds` is readable at `pixelsPerSecond`. */
    inline bool hairlinesReadable (double pixelsPerSecond, double stepSeconds,
                                   double minSpacingPx = minHairlineSpacingPx) noexcept
    {
        if (! (pixelsPerSecond > 0.0) || ! (stepSeconds > 0.0)
            || ! std::isfinite (pixelsPerSecond) || ! std::isfinite (stepSeconds))
            return false;

        return stepSeconds * pixelsPerSecond >= minSpacingPx - 1.0e-9;
    }

    /** Result of a combined grid + edge snap. */
    struct SnapResult
    {
        double time = 0.0;    ///< Snapped time (or the candidate when nothing snapped).
        bool snapped = false; ///< True when the grid or an edge pulled the time.
        bool edge = false;    ///< True when an EDGE won (false = grid snap).
    };

    /** Combined snap: the grid (when `gridStepSeconds > 0`) always quantises to
        the nearest line; an edge within `edgeThresholdSeconds` wins when it is
        closer than the grid line (or equally close — deterministic, matching the
        edge tie-break). With the grid off this is exactly the historic edge snap.
        Non-finite candidates are returned unchanged. */
    inline SnapResult snapTime (double candidateSeconds, double gridStepSeconds,
                                const std::vector<double>& edges,
                                double edgeThresholdSeconds) noexcept
    {
        SnapResult result { candidateSeconds, false, false };

        if (! std::isfinite (candidateSeconds))
            return result;

        const bool gridOn = gridStepSeconds > 0.0 && std::isfinite (gridStepSeconds);
        const auto gridTime = gridOn ? nearestGrid (candidateSeconds, gridStepSeconds)
                                     : candidateSeconds;
        const auto gridDelta = gridOn ? std::abs (gridTime - candidateSeconds) : 0.0;

        const auto edge = clipsnap::snapTimeToEdges (candidateSeconds, edges,
                                                     edgeThresholdSeconds);
        const auto edgeDelta = edge.snapped ? std::abs (edge.time - candidateSeconds) : 0.0;

        constexpr double tieEpsilon = 1.0e-12;

        if (edge.snapped && (! gridOn || edgeDelta <= gridDelta + tieEpsilon))
        {
            result.time = juce::jmax (0.0, edge.time);
            result.snapped = true;
            result.edge = true;
            return result;
        }

        if (gridOn)
        {
            result.time = juce::jmax (0.0, gridTime);
            result.snapped = true;
            result.edge = false;
            return result;
        }

        return result;
    }
}
