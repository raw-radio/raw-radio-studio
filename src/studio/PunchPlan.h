// raw-radio-studio — pure punch-in/out plan and predicates (Epic 8 phase 5c, E8-5c).
//
// Header-only, JUCE-`juce_core`-only (same shape as `LoopRangeMath.h`), so the
// unit tests can pin the behaviour without Tracktion, an Edit or an audio
// device. `Session` uses these helpers for the punch flags/guards and for the
// pre-roll clip preparation; the timeline's loop band uses them for the menu
// state — the model and the UI can never disagree.
//
// Engine facts this header is built on (Tracktion Engine 3.5.0, measured by the
// `punch probe:*` integration cases — `tests/test_integration.cpp`):
//   * punch = `Edit::recordingPunchInOut` (a flag) + the loop range as the
//     window [in, out]; the engine itself has no punch in/out range API;
//   * the engine applies the punch-out only when `playStart < loopEnd - 0.5 s`
//     — closer than that the punch-out is IGNORED (records until manual stop)
//     and the clip end still comes from `jlimit(punchStart + 0.5, loopEnd, …)`;
//   * a playhead at/past `loopEnd + 0.1 s` rewinds to `loopStart - 1.0 s`; a
//     playhead in `(loopEnd, loopEnd + 0.1)` inserts a ZERO-LENGTH clip;
//   * `mergeMode` default 0 (overlay) keeps the old clip; the model take stack
//     then mutes the old clip WHOLE — so the old clip must be pre-split at the
//     window edges and the window piece muted before the roll;
//   * there is no engine auto-stop on punch-out: the studio stops the transport
//     itself once the playhead reaches the window end.
//
// Studio rules (E8-5c decisions):
//   * minimum punch window = `minWindowSeconds` (1.0 s) — the engine's own
//     punch-out threshold is 0.5 s, so 1.0 s leaves a 0.5 s safety margin on
//     top of the 0.1 s loop floor of `LoopRangeMath.h`;
//   * the cursor dead zone is `[loopEnd - 0.5, loopEnd + 0.1)`: recording is
//     refused there (`Engine_PunchBeforePunchOut`);
//   * the cursor at/past `loopEnd + 0.1` resolves to `loopStart - 1.0` (the
//     engine's own rewind, done deterministically by the Session before the
//     roll); before the dead zone the cursor is kept as-is (a pre-roll before
//     `in` or a partial punch from inside the window are both allowed);
//   * auto-stop fires once the transport position has reached the window end.

#pragma once

#include <juce_core/juce_core.h>

#include "studio/LoopRangeMath.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace rrs::punch
{
    /** Shortest punch window the studio accepts (seconds, R3). Above the
        engine's own 0.5 s punch-out threshold (`engineDeadZoneSeconds`). */
    inline constexpr double minWindowSeconds = 1.0;

    /** Engine's punch-out threshold: the punch-out applies only while
        `playStart < loopEnd - 0.5 s`. */
    inline constexpr double engineDeadZoneSeconds = 0.5;

    /** Engine's rewind distance for a cursor at/past the window end:
        `startTime = loopStart - 1.0 s`. */
    inline constexpr double engineRewindSeconds = 1.0;

    /** Engine's rewind trigger: only when `loopEnd + 0.1 s <= startTime`. */
    inline constexpr double engineRewindThresholdSeconds = 0.1;

    /** Auto-stop tolerance (seconds): absorbs float rounding when comparing the
        transport position with the window end. Kept tiny so a stop never lands
        audibly before the window end (the engine clamps any overshoot). */
    inline constexpr double autoStopEpsilonSeconds = 1.0e-6;

    /** Clip geometry on one track, as the pure planner sees it (`clipIndex` is
        the engine clip-array index the Session's clip API expects). */
    struct ClipSpan
    {
        int clipIndex = -1;
        double start = 0.0;
        double end = 0.0;
    };

    /** One split point the prep must apply (per input clip, E8-5c review B3:
        overlapping clips on the same track each get their own entry). */
    struct SplitPoint
    {
        int clipIndex = -1;   ///< input clip (engine clip-array index)
        double time = 0.0;    ///< split time inside that clip (seconds)
    };

    /** Pre-roll plan for a punch window on one track (pure):
        * `splitPoints` — per-clip split entries (sorted by time, then clip
          index); every overlapping clip that spans a window edge gets its own;
        * `splitTimes` — sorted, unique times (track-wide; the Session splits
          EVERY clip containing a time, not just the first one);
        * `muteClipIndices` — the input `clipIndex` values of clips that overlap
          the window; after splitting, the piece(s) overlapping the window are
          muted. Clips that merely touch a boundary are NOT listed. */
    struct Plan
    {
        std::vector<SplitPoint> splitPoints;
        std::vector<double> splitTimes;
        std::vector<int> muteClipIndices;
    };

    inline bool isFiniteWindow (looprange::LoopRange window) noexcept
    {
        return std::isfinite (window.start) && std::isfinite (window.end)
            && window.end > window.start;
    }

    /** True when `clip` overlaps the OPEN window `(start, end)` — a clip that
        only touches a boundary is not an overlap (the engine's capture mute uses
        the same strict comparison, so pre-split pieces are left alone). */
    inline bool clipOverlapsWindow (const ClipSpan& clip, looprange::LoopRange window,
                                    double epsilonSeconds = 1.0e-6) noexcept
    {
        return clip.end > window.start + epsilonSeconds
            && clip.start < window.end - epsilonSeconds;
    }

    /** True when `range` can serve as a punch window: a usable loop range
        (`looprange::isUsable`) at least `minSeconds` long (default 1.0 s). */
    inline bool punchWindowUsable (looprange::LoopRange range,
                                   double minSeconds = minWindowSeconds) noexcept
    {
        return looprange::isUsable (range) && looprange::length (range) >= minSeconds - 1.0e-9;
    }

    /** Plans the split+mute preparation over one track's clips. Non-finite input
        is sanitised; an unusable window yields an empty plan. `minClipSeconds`
        is the Session's minimum clip length — a split that would leave a piece
        shorter than that is skipped (the overlapping clip is muted whole
        instead). */
    inline Plan planPunchWindow (const std::vector<ClipSpan>& clips,
                                 looprange::LoopRange window,
                                 double minClipSeconds) noexcept
    {
        Plan plan;

        const auto ordered = looprange::ordered (window.start, window.end);

        if (! isFiniteWindow (ordered) || ! looprange::isUsable (ordered))
            return plan;

        const auto margin = std::isfinite (minClipSeconds) ? std::max (0.0, minClipSeconds) : 0.0;

        for (const auto& clip : clips)
        {
            if (! std::isfinite (clip.start) || ! std::isfinite (clip.end)
                || clip.end <= clip.start)
                continue;

            if (! clipOverlapsWindow (clip, ordered))
                continue;

            plan.muteClipIndices.push_back (clip.clipIndex);

            for (const double t : { ordered.start, ordered.end })
            {
                if (! (t > clip.start + margin && t < clip.end - margin))
                    continue;

                plan.splitPoints.push_back ({ clip.clipIndex, t });

                const bool alreadyAdded = std::any_of (plan.splitTimes.begin(), plan.splitTimes.end(),
                                                       [t] (double existing)
                                                       { return std::abs (existing - t) <= 1.0e-6; });

                if (! alreadyAdded)
                    plan.splitTimes.push_back (t);
            }
        }

        std::sort (plan.splitTimes.begin(), plan.splitTimes.end());
        std::sort (plan.splitPoints.begin(), plan.splitPoints.end(),
                   [] (const SplitPoint& a, const SplitPoint& b)
                   {
                       if (std::abs (a.time - b.time) > 1.0e-6)
                           return a.time < b.time;

                       return a.clipIndex < b.clipIndex;
                   });
        return plan;
    }

    /** Where the cursor sits relative to a punch window (R4). */
    enum class CursorZone
    {
        beforeWindow,   ///< < loopEnd - 0.5: record as-is (pre-roll / partial punch)
        deadZone,       ///< [loopEnd - 0.5, loopEnd + 0.1): refused (punch-out ignored / zero clip)
        rewind          ///< >= loopEnd + 0.1: resolve to loopStart - 1.0 s (engine rewind)
    };

    inline CursorZone punchCursorZone (double cursor, looprange::LoopRange range) noexcept
    {
        const auto t = looprange::sanitisedTime (cursor);

        if (t >= range.end + engineRewindThresholdSeconds - 1.0e-9)
            return CursorZone::rewind;

        if (t >= range.end - engineDeadZoneSeconds - 1.0e-9)
            return CursorZone::deadZone;

        return CursorZone::beforeWindow;
    }

    /** True when the cursor sits in the engine's punch dead zone (punch-out
        ignored / zero-length clip hazard). */
    inline bool punchDeadZone (double cursor, looprange::LoopRange range) noexcept
    {
        return punchCursorZone (cursor, range) == CursorZone::deadZone;
    }

    /** The resolved transport start for a punch roll: `loopStart - 1.0` when
        the cursor is at/past `loopEnd + 0.1` (or `forceRewind`), otherwise the
        cursor itself. Never below `0` (a negative pre-roll is clamped to the
        timeline start). */
    inline double punchResolvedStart (double cursor, looprange::LoopRange range,
                                      bool forceRewind = false) noexcept
    {
        if (forceRewind || punchCursorZone (cursor, range) == CursorZone::rewind)
            return std::max (0.0, range.start - engineRewindSeconds);

        return std::max (0.0, looprange::sanitisedTime (cursor));
    }

    /** The EFFECTIVE muted window for a roll started at `cursor` (B1): the
        engine records only `[cursor, loopEnd]` when the cursor sits inside the
        window, so the prep must not mute from `window.start` (a silent hole
        `[in, cursor)` would stay). `punchResolvedStart` already maps a cursor
        at/past `loopEnd + 0.1` to `loopStart - 1.0` (which clamps back to
        `window.start`); a pre-roll before `in` likewise clamps to
        `window.start`. A dead-zone cursor is refused by the Session before this
        is used; the formula still keeps `in` inside `[window.start, window.end]`
        (never past the window end). */
    inline looprange::LoopRange effectivePunchWindow (double cursor,
                                                      looprange::LoopRange window) noexcept
    {
        const auto resolved = punchResolvedStart (cursor, window);
        const auto in = std::min (window.end, std::max (window.start, resolved));
        return { in, window.end };
    }

    /** R5 auto-stop predicate: true once an armed punch roll that is recording
        has reached the window end. Never fires during rendering, when not
        recording, or with an unusable window. */
    inline bool shouldAutoStopPunchRecording (bool punchArmed, bool recording, bool rendering,
                                              double positionSeconds, looprange::LoopRange range,
                                              double epsilonSeconds = autoStopEpsilonSeconds) noexcept
    {
        if (! punchArmed || ! recording || rendering)
            return false;

        if (! looprange::isUsable (range))
            return false;

        const auto tolerance = std::isfinite (epsilonSeconds) ? std::max (0.0, epsilonSeconds) : 0.0;
        const auto position = looprange::sanitisedTime (positionSeconds);
        return position >= range.end - tolerance;
    }
}
