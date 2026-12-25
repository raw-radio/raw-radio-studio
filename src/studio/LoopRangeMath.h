// raw-radio-studio — pure loop-range maths (Epic 8 phase 5a, E8-5.1 model side).
//
// Header-only, JUCE-`juce_core`-only, so the unit tests can pin the behaviour
// without Tracktion, an Edit or an audio device. `Session` uses these functions
// to validate/normalise a loop range before handing it to
// `TransportControl::setLoopRange`; the timeline's 6 px loop band (phase 5b)
// uses the same clamp/move/resize rules, so the model and the band can never
// disagree about the resulting range.
//
// Rules:
//   * a range is ORDERED: `start <= end` (reversed input is swapped);
//   * both ends are clamped into `[0, maxEnd]`;
//   * the minimum duration is `minDurationSeconds` (0.1 s). This is a UX floor,
//     NOT the engine's recording limit: Tracktion refuses to *record* in loop
//     mode with a loop shorter than 2 s (and warns below 0.01 s for playback) —
//     those are engine checks and are reported separately;
//   * a range that lies entirely outside the timeline (or non-finite input) is
//     refused (`clampToTimeline` returns an empty range, `isValid` is false);
//   * resizing never inverts the range (an edge stops `minDurationSeconds`
//     short of the other edge) and moving keeps the length while keeping the
//     range inside `[0, maxEnd]`.

#pragma once

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>

namespace rrs::looprange
{
    /** Shortest loop range the studio accepts (seconds). Deliberately far above
        the engine's 0.01 s playback warning and independent of the engine's 2 s
        loop-RECORD limit (recording is refused by the engine, not by this
        range). */
    inline constexpr double minDurationSeconds = 0.1;

    /** Loop range `[start, end]` in seconds. Default = empty (enable refused
        until a real range is set). */
    struct LoopRange
    {
        double start = 0.0;
        double end = 0.0;
    };

    inline bool isFinite (double t) noexcept { return std::isfinite (t); }

    inline double length (LoopRange r) noexcept { return r.end - r.start; }

    /** True when `r` is a usable loop range on its own (finite, non-negative,
        at least `minDurationSeconds` long). Does not compare against a timeline
        end — a persisted range may legitimately sit past a shortened edit. */
    inline bool isUsable (LoopRange r) noexcept
    {
        return isFinite (r.start) && isFinite (r.end) && r.start >= 0.0
            && length (r) >= minDurationSeconds - 1.0e-9;
    }

    /** True when `r` is usable AND inside `[0, maxEnd]`. */
    inline bool isValid (LoopRange r, double maxEnd) noexcept
    {
        return isUsable (r) && isFinite (maxEnd) && r.end <= maxEnd + 1.0e-9;
    }

    /** Orders the two times (smaller first) without clamping. Non-finite input
        yields the empty range. */
    inline LoopRange ordered (double a, double b) noexcept
    {
        if (! isFinite (a) || ! isFinite (b))
            return {};

        return { std::min (a, b), std::max (a, b) };
    }

    /** Normalises a user/band request into a valid range inside `[0, maxEnd]`:
        orders the ends, clamps them to the timeline, then enforces the minimum
        duration (growing right when it fits, otherwise left at the end).

        Returns the empty range (`{0, 0}`, `isValid` false) when the input is
        non-finite, `maxEnd` cannot hold the minimum duration, or the request
        lies strictly outside `[0, maxEnd]` (e.g. `[maxEnd + 5, maxEnd + 10]`) —
        a request that misses the timeline must not silently collapse into a
        tiny loop at its edge. A point exactly ON an edge is clamped and grown
        inwards (at `maxEnd`: `[maxEnd - 0.1, maxEnd]`; at 0: `[0, 0.1]`). */
    inline LoopRange clampToTimeline (double a, double b, double maxEnd) noexcept
    {
        if (! isFinite (a) || ! isFinite (b) || ! isFinite (maxEnd) || maxEnd <= 0.0)
            return {};

        auto lo = std::min (a, b);
        auto hi = std::max (a, b);

        // Strictly outside the timeline: refuse rather than collapse.
        if (lo > maxEnd || hi < 0.0)
            return {};

        lo = juce::jlimit (0.0, maxEnd, lo);
        hi = juce::jlimit (0.0, maxEnd, hi);

        if (maxEnd < minDurationSeconds - 1.0e-9)
            return {};

        if (hi - lo < minDurationSeconds)
        {
            if (lo + minDurationSeconds <= maxEnd + 1.0e-9)
                hi = lo + minDurationSeconds;
            else
            {
                hi = maxEnd;
                lo = juce::jmax (0.0, hi - minDurationSeconds);
            }
        }

        return { lo, hi };
    }

    /** A stored range with non-finite ends is treated as 0 (the caller's input may
        come from a corrupt edit or a bad drag); keeps the arithmetic below free of
        NaN propagation. */
    inline double sanitisedTime (double t) noexcept
    {
        return isFinite (t) ? t : 0.0;
    }

    /** Drags the START edge to `newStart`, keeping the end. Never inverts: the
        start stops `minDurationSeconds` short of the end and is clamped to
        `[0, end - minDuration]`. Non-finite `r.start`/`r.end` are sanitised
        (non-finite end -> 0, so the result never carries NaN); a non-finite
        `newStart` leaves the (sanitised) start where it was. A `maxEnd` that is
        non-finite or <= 0 yields the empty range. When `maxEnd` is shorter than
        the minimum duration the range is simply kept inside `[0, maxEnd]` (length
        above 0 — the minimum does not apply to a timeline that cannot hold it). */
    inline LoopRange resizeStart (LoopRange r, double newStart, double maxEnd) noexcept
    {
        if (! isFinite (maxEnd) || maxEnd <= 0.0)
            return {};

        const auto minLen = std::min (minDurationSeconds, maxEnd);
        const auto end = juce::jlimit (0.0, maxEnd, sanitisedTime (r.end));
        const auto low = 0.0;
        const auto high = juce::jmax (low, end - minLen);

        if (! isFinite (newStart))
            return { juce::jlimit (low, high, sanitisedTime (r.start)), end };

        return { juce::jlimit (low, high, newStart), end };
    }

    /** Drags the END edge to `newEnd`, keeping the start. Never inverts: the
        end stops `minDurationSeconds` past the start and is clamped to
        `[start + minDuration, maxEnd]`. Non-finite `r.start`/`r.end` are
        sanitised (they never propagate NaN); a non-finite `newEnd` keeps the
        sanitised end. `maxEnd` non-finite or <= 0 -> empty range; a timeline
        shorter than the minimum keeps the range inside `[0, maxEnd]`. */
    inline LoopRange resizeEnd (LoopRange r, double newEnd, double maxEnd) noexcept
    {
        if (! isFinite (maxEnd) || maxEnd <= 0.0)
            return {};

        const auto minLen = std::min (minDurationSeconds, maxEnd);
        const auto start = juce::jlimit (0.0, maxEnd, sanitisedTime (r.start));

        if (! isFinite (newEnd))
        {
            const auto current = juce::jlimit (start, maxEnd, sanitisedTime (r.end));
            return { start, current };
        }

        const auto low = juce::jmin (maxEnd, start + minLen);
        const auto end = juce::jlimit (low, maxEnd, newEnd);
        return { start, end };
    }

    /** Moves the whole range by `deltaSeconds`, keeping its length and keeping
        it inside `[0, maxEnd]`. A range longer than the timeline is clamped to
        the timeline first. Non-finite `r.start`/`r.end` are sanitised, a
        non-finite `deltaSeconds` moves nothing (the sanitised range is returned),
        and a non-finite/ non-positive `maxEnd` yields the empty range. */
    inline LoopRange move (LoopRange r, double deltaSeconds, double maxEnd) noexcept
    {
        if (! isFinite (maxEnd) || maxEnd <= 0.0)
            return {};

        auto start = juce::jlimit (0.0, maxEnd, sanitisedTime (r.start));
        auto end = juce::jlimit (start, maxEnd, sanitisedTime (r.end));

        if (! isFinite (deltaSeconds))
            return { start, end };

        auto len = juce::jlimit (std::min (minDurationSeconds, maxEnd), maxEnd, end - start);
        const auto newStart = juce::jlimit (0.0, juce::jmax (0.0, maxEnd - len), start + deltaSeconds);
        return { newStart, newStart + len };
    }

    /** What a hit inside the loop band grabbed (phase 5b gestures; pure so the
        band and the model share the decision). */
    enum class Handle
    {
        none,
        start,
        end,
        move
    };

    /** Hit-test `timeSeconds` against `range`. The nearer edge wins within
        `toleranceSeconds`; otherwise a point strictly inside the range grabs
        `move`; outside is `none`. A non-positive tolerance disables the edge
        grab (inside still moves). */
    inline Handle hitTest (LoopRange r, double timeSeconds, double toleranceSeconds) noexcept
    {
        if (! isFinite (timeSeconds))
            return Handle::none;

        const auto tol = isFinite (toleranceSeconds) ? std::max (0.0, toleranceSeconds) : 0.0;
        const auto toStart = std::abs (timeSeconds - r.start);
        const auto toEnd = std::abs (timeSeconds - r.end);

        if (tol > 0.0 && (toStart <= tol || toEnd <= tol))
            return toStart <= toEnd ? Handle::start : Handle::end;

        if (timeSeconds > r.start && timeSeconds < r.end)
            return Handle::move;

        return Handle::none;
    }
}
