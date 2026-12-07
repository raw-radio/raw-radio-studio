// raw-radio-studio — deterministic clip-edge snapping (Epic 4 UX).
//
// During a clip move/trim the dragged edge is pulled onto nearby clip
// boundaries (and the playhead / whole-second grid) so takes line up. This
// header holds the pure, side-effect-free core of that so it can be unit-tested
// without a window, an Edit or a mouse: given a candidate time, a list of edge
// times and a threshold, return the snapped time.
//
// The behaviour is intentionally simple and reproducible:
//   * an edge snaps when |edge - candidate| <= threshold (threshold is passed
//     in seconds, converted from pixels by the caller so the pull distance is
//     constant on screen regardless of zoom);
//   * the nearest edge wins;
//   * exact ties resolve to the smaller time, so the result never depends on
//     the order the edges happened to be collected in.
//
// Header-only, no JUCE dependency: safe to include from the UI and from tests.

#pragma once

#include <cmath>
#include <vector>

namespace rrs::clipsnap
{
    /** Result of a whole-clip move: the start/end to DRAW/PREVIEW. */
    struct MoveRange
    {
        double start = 0.0;
        double end = 0.0;

        double length() const noexcept { return end - start; }
    };

    /** Whole-clip move: the length is preserved EXACTLY and the clip cannot start
        before 0. Moving it PAST the current session end is allowed — the DAW
        behaviour: the timeline grows to the clip's new end (see
        `timelineLengthAfterMove`). The old right clamp made a full-length clip
        immovable.

        @param originalStart  clip start before the drag
        @param clipLength     clip length (end - start) before the drag
        @param deltaSeconds   mouse movement in seconds */
    inline MoveRange moveRange (double originalStart, double clipLength,
                                double deltaSeconds) noexcept
    {
        const auto length = juce::jmax (0.0, clipLength);
        const auto start = juce::jmax (0.0, originalStart + deltaSeconds);
        return { start, start + length };
    }

    /** The timeline length after a move: never shorter than before, and always
        covering the clip's new end (so the moved clip is not "lost" past the old
        end). */
    inline double timelineLengthAfterMove (double previousLengthSeconds,
                                           double clipEndSeconds) noexcept
    {
        return juce::jmax (juce::jmax (0.0, previousLengthSeconds),
                           juce::jmax (0.0, clipEndSeconds));
    }

    struct SnapResult
    {
        double time = 0.0;   ///< Snapped time, or `candidateSeconds` if not snapped.
        bool snapped = false;///< True when an edge was within the threshold.
    };

    /** Pure snap: returns the edge nearest to `candidateSeconds` when it lies
        within `thresholdSeconds`, otherwise the candidate unchanged. A
        non-positive threshold disables snapping. Ties resolve to the smaller
        edge time (deterministic). */
    inline SnapResult snapTimeToEdges (double candidateSeconds,
                                       const std::vector<double>& edges,
                                       double thresholdSeconds) noexcept
    {
        SnapResult result { candidateSeconds, false };

        if (! (thresholdSeconds > 0.0))
            return result;

        bool found = false;
        double bestDelta = 0.0;

        for (const double edge : edges)
        {
            const double delta = std::abs (edge - candidateSeconds);

            if (delta > thresholdSeconds)
                continue;

            // Strictly closer wins; on a tie the smaller edge wins so the outcome
            // is independent of collection order. The epsilon avoids a raw
            // floating-point `==` (and treats sub-picosecond differences as a tie).
            constexpr double tieEpsilon = 1.0e-12;

            if (! found || delta < bestDelta - tieEpsilon
                || (std::abs (delta - bestDelta) <= tieEpsilon && edge < result.time))
            {
                found = true;
                bestDelta = delta;
                result.time = edge;
            }
        }

        result.snapped = found;
        return result;
    }
}
