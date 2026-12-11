// raw-radio-studio — user time zoom/scroll state (R3).
//
// Pure, GUI-free maths for the arrangement's horizontal view:
//
//   * `ViewState` is the user's window (`originSeconds`, `spanSeconds`) plus the
//     "follow the playhead" flag,
//   * `fitAll()` is the historic "whole session in frame" view,
//   * `zoomAt()` keeps the time under the mouse/keyboard anchor stationary,
//   * `zoomToRange()` is zoom-to-selection / region,
//   * `scrollBy()` pans without changing the zoom, clamped to the session,
//   * `followPlayhead()` pans only when the head leaves the visible window,
//   * `clamp()` enforces sane bounds (min span, no negative origin, a little
//     empty space past the end so the last clip is not glued to the edge).
//
// The rendering path must stay allocation-free: nothing here allocates.

#pragma once

#include <juce_core/juce_core.h>

#include <cmath>

namespace rrs::timeline_view
{
    /** Deepest zoom-in: one second across the viewport. */
    inline constexpr double minViewSpanSeconds = 1.0;
    /** Longest view: six hours (a 56-minute concert still fits with room). */
    inline constexpr double maxViewSpanSeconds = 6.0 * 60.0 * 60.0;
    /** Empty space kept past the end of the session when scrolling. */
    inline constexpr double endPaddingFraction = 0.05;

    struct ViewState
    {
        double originSeconds = 0.0;
        double spanSeconds = maxViewSpanSeconds;
        bool followPlayhead = false;

        bool operator== (const ViewState& other) const noexcept
        {
            return originSeconds == other.originSeconds && spanSeconds == other.spanSeconds
                && followPlayhead == other.followPlayhead;
        }
    };

    /** Whole-session view, with the historical 10 s floor (see Session). */
    inline ViewState fitAll (double sessionLengthSeconds, bool follow = false) noexcept
    {
        ViewState view;
        view.originSeconds = 0.0;
        view.spanSeconds = juce::jlimit (minViewSpanSeconds, maxViewSpanSeconds,
                                         std::max (sessionLengthSeconds, 10.0));
        view.followPlayhead = follow;
        return view;
    }

    /** Keeps the window inside `[0, contentEnd]` with a little padding.

        The SPAN is capped at `contentEnd` as well: "fit the whole session" is the
        widest useful view, so a span carried over from a LONGER session can never
        leave the current one a sub-pixel sliver. The settings key is GLOBAL (not per
        session), so without this cap the 5 h 15 min span fitted in a concert session
        stayed in effect after opening a 38 s session — 498x too wide, where `+`/`-`
        and Cmd+wheel changed nothing on screen (owner report 2026-12-12: "zoom no
        longer does anything"). */
    inline ViewState clamp (ViewState view, double sessionLengthSeconds) noexcept
    {
        const auto contentEnd = std::max (sessionLengthSeconds, 10.0) * (1.0 + endPaddingFraction);
        const auto span = juce::jlimit (minViewSpanSeconds,
                                        juce::jmin (maxViewSpanSeconds, contentEnd),
                                        view.spanSeconds > 0.0 ? view.spanSeconds
                                                               : maxViewSpanSeconds);
        view.spanSeconds = span;
        view.originSeconds = juce::jlimit (0.0, juce::jmax (0.0, contentEnd - span),
                                           view.originSeconds);
        return view;
    }

    /** Zooms by `factor` (> 1 zooms in) keeping `anchorSeconds` under the same x. */
    inline ViewState zoomAt (ViewState view, double factor, double anchorSeconds,
                             double sessionLengthSeconds) noexcept
    {
        if (! (factor > 0.0))
            return view;

        view = clamp (view, sessionLengthSeconds);

        const auto fraction = view.spanSeconds > 0.0
                                  ? juce::jlimit (0.0, 1.0,
                                                  (anchorSeconds - view.originSeconds)
                                                      / view.spanSeconds)
                                  : 0.5;
        const auto newSpan = juce::jlimit (minViewSpanSeconds, maxViewSpanSeconds,
                                           view.spanSeconds / factor);
        view.spanSeconds = newSpan;
        view.originSeconds = anchorSeconds - fraction * newSpan;
        return clamp (view, sessionLengthSeconds);
    }

    /** Fits `[startSeconds, endSeconds]` into the view (zoom to region/selection). */
    inline ViewState zoomToRange (ViewState view, double startSeconds, double endSeconds,
                                  double sessionLengthSeconds) noexcept
    {
        auto start = std::min (startSeconds, endSeconds);
        auto end = std::max (startSeconds, endSeconds);

        if (end - start < minViewSpanSeconds)
            end = start + minViewSpanSeconds;

        // A ten-percent margin on both sides so the region is not glued to edges.
        const auto margin = (end - start) * 0.1;
        view.originSeconds = start - margin;
        view.spanSeconds = (end - start) + 2.0 * margin;
        return clamp (view, sessionLengthSeconds);
    }

    /** Pans by `deltaSeconds` (positive moves the view later). */
    inline ViewState scrollBy (ViewState view, double deltaSeconds,
                               double sessionLengthSeconds) noexcept
    {
        view = clamp (view, sessionLengthSeconds);
        view.originSeconds += deltaSeconds;
        return clamp (view, sessionLengthSeconds);
    }

    /** Follow: pans only when the playhead leaves the visible window. */
    inline ViewState followPlayhead (ViewState view, double playheadSeconds,
                                     double sessionLengthSeconds,
                                     double marginFraction = 0.15) noexcept
    {
        if (! view.followPlayhead)
            return view;

        view = clamp (view, sessionLengthSeconds);

        const auto margin = view.spanSeconds * juce::jlimit (0.0, 0.45, marginFraction);

        if (playheadSeconds < view.originSeconds + margin)
            view.originSeconds = playheadSeconds - margin;
        else if (playheadSeconds > view.originSeconds + view.spanSeconds - margin)
            view.originSeconds = playheadSeconds - view.spanSeconds + margin;

        return clamp (view, sessionLengthSeconds);
    }

    /** Per-frame update used by the arrangement: the first frame fits once, every
        later frame keeps the user's span and only follows the playhead. */
    inline ViewState updateFrame (ViewState view, bool initialised, double sessionLengthSeconds,
                                  double playheadSeconds) noexcept
    {
        if (! initialised)
            return followPlayhead (clamp (fitAll (sessionLengthSeconds, true), sessionLengthSeconds),
                                   playheadSeconds, sessionLengthSeconds);

        return followPlayhead (clamp (view, sessionLengthSeconds), playheadSeconds,
                               sessionLengthSeconds);
    }

    /** Serialisation for the settings file (`rrsTimelineView`). */
    inline juce::var toVar (const ViewState& view)
    {
        auto* object = new juce::DynamicObject();
        object->setProperty ("origin", view.originSeconds);
        object->setProperty ("span", view.spanSeconds);
        object->setProperty ("follow", view.followPlayhead);
        return juce::var (object);
    }

    inline ViewState fromVar (const juce::var& value, ViewState fallback) noexcept
    {
        auto* object = value.getDynamicObject();

        if (object == nullptr)
            return fallback;

        ViewState view;
        view.originSeconds = (double) object->getProperty (juce::Identifier ("origin"));
        view.spanSeconds = (double) object->getProperty (juce::Identifier ("span"));
        view.followPlayhead = (bool) object->getProperty (juce::Identifier ("follow"));

        if (! (view.spanSeconds > 0.0))
            return fallback;

        return view;
    }
}
