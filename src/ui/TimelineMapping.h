// raw-radio-studio — the arrangement's time <-> x mapping (pure, header-only).
//
// Extracted from `Timeline` so the mapping is unit-testable without a component
// (and without Tracktion) and so `MainComponent` (clips, playhead, hit-tests) and
// the ruler can share ONE definition — they must never disagree about where a time
// sits on screen.
//
// The window is `[originSeconds, originSeconds + spanSeconds]`: the normal case is
// `origin = 0` and `span = the timeline length` (the whole session fitted across the
// viewport). JIT (the live take) additionally freezes that window while a take is
// recording — see `Session::getTimelineWindow()` — because the timeline length grows
// with the transport, and re-fitting it every frame re-scales every x on screen
// (the already-recorded wave visibly drifts).

#pragma once

#include <juce_graphics/juce_graphics.h>

#include <cmath>

#include "ui/TrackLaneLayout.h"

namespace rrs::timeline_view
{
    /** Smallest span the mapping will use. One constant, so the mapping and every
        caller agree (the Session additionally floors the *timeline length* at 10 s —
        that is a deliberate UX floor for an empty session, not a divide-by-zero
        guard). */
    inline constexpr double minSpanSeconds = 1.0e-6;

    /** Horizontal inset of the mapping: the 0 s and end markers are not clipped
        against the strip edges, and a clip at 0 s starts exactly on the gutter's
        right edge (`track_lane::laneContentX`). Bound to the lane inset. */
    inline constexpr int hInset = track_lane::laneInset;

    /** The drawn time window: `originSeconds` sits at the left edge, `spanSeconds`
        spans the mapped width. */
    struct Window
    {
        double originSeconds = 0.0;
        double spanSeconds = 1.0;
    };

    /** X at which `seconds` sits inside `area` for `window`. Clamped to the strip,
        so material outside the window pins to the edge instead of painting over the
        neighbours. */
    inline int xForTime (double seconds, Window window, juce::Rectangle<int> area) noexcept
    {
        const auto left = area.getX() + hInset;
        const auto right = area.getRight() - hInset;
        const auto spanPx = juce::jmax (1, right - left);
        const auto frac = window.spanSeconds > 0.0
                              ? (seconds - window.originSeconds) / window.spanSeconds
                              : 0.0;

        return left + (int) std::lround (juce::jlimit (0.0, 1.0, frac) * (double) spanPx);
    }

    /** Same map as `xForTime`, but WITHOUT the strip clamp: material outside the
        window keeps its true x (negative or past the right edge). The dragged clip
        uses this so moving it out of view never looks like it is shrinking — the
        component clips the drawing, the geometry stays honest. */
    inline int xForTimeUnclamped (double seconds, Window window, juce::Rectangle<int> area) noexcept
    {
        const auto left = area.getX() + hInset;
        const auto right = area.getRight() - hInset;
        const auto spanPx = juce::jmax (1, right - left);
        const auto frac = window.spanSeconds > 0.0
                              ? (seconds - window.originSeconds) / window.spanSeconds
                              : 0.0;

        return left + (int) std::lround (frac * (double) spanPx);
    }

    /** Inverse of `xForTime`: the time under an x position. */
    inline double timeForX (int x, Window window, juce::Rectangle<int> area) noexcept
    {
        const auto left = area.getX() + hInset;
        const auto right = area.getRight() - hInset;
        const auto spanPx = (double) juce::jmax (1, right - left);
        const auto frac = juce::jlimit (0.0, 1.0, ((double) x - (double) left) / spanPx);

        return window.originSeconds + frac * juce::jmax (0.0, window.spanSeconds);
    }

    /** Pans `window` so `rightSeconds` (+ margin) is visible, WITHOUT changing its
        span (the zoom). Used while dragging a clip past the edge: the view follows
        the clip instead of re-fitting the whole session (which would re-scale
        everything on screen). */
    inline Window panToKeepVisible (Window window, double spanSeconds,
                                    double rightSeconds, double marginSeconds) noexcept
    {
        Window out = window;
        out.spanSeconds = juce::jmax (minSpanSeconds, spanSeconds);

        const auto needed = rightSeconds + juce::jmax (0.0, marginSeconds);

        if (needed > out.originSeconds + out.spanSeconds)
            out.originSeconds = juce::jmax (0.0, needed - out.spanSeconds);

        return out;
    }

    /** The window that spans `lengthSeconds` from the left edge — the classic
        "whole timeline fitted" view, and the span base the take freeze starts from. */
    inline Window fromLength (double lengthSeconds) noexcept
    {
        return { 0.0, juce::jmax (minSpanSeconds, lengthSeconds) };
    }
}
