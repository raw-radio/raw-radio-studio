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
//   * `wheelPanSeconds()` / `panByWheel()` turn a Shift+wheel gesture (either axis,
//     platform-dependent delta scale) into a pan and take the view off the head,
//   * `wheelIntent()` decides, purely, what one wheel/trackpad gesture means (zoom,
//     time pan — including a plain horizontal swipe — vertical lane scroll, or
//     nothing at all), so the mouse handler stays a switch,
//   * `followPlayhead()` pans only when the head leaves the visible window,
//   * `shouldFollowTransport()` / `followPlayheadIfRolling()` gate that follow to a
//     ROLLING transport (playing or recording): a stopped seek never pans (E8-4.1),
//   * `canZoomIn()` / `canZoomOut()` / `isFitView()` drive the ruler `[-][Fit][+]`
//     buttons (E8-4.3),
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

    /** The span of the explicit "Fit" view (the historic whole-session fit). */
    inline double fitSpanSeconds (double sessionLengthSeconds) noexcept
    {
        return juce::jlimit (minViewSpanSeconds, maxViewSpanSeconds,
                             std::max (sessionLengthSeconds, 10.0));
    }

    /** Whole-session view, with the historical 10 s floor (see Session). */
    inline ViewState fitAll (double sessionLengthSeconds, bool follow = false) noexcept
    {
        ViewState view;
        view.originSeconds = 0.0;
        view.spanSeconds = fitSpanSeconds (sessionLengthSeconds);
        view.followPlayhead = follow;
        return view;
    }

    /** Ruler zoom buttons zoom by 1.25x per click (UX §7.2; the keyboard +/- keeps
        its historic 1.5x step). */
    inline constexpr double zoomButtonStep = 1.25;

    /** The widest span `clamp` allows: the session + the end padding, capped at the
        6 h hardware ceiling. */
    inline double maxSpanSeconds (double sessionLengthSeconds) noexcept
    {
        const auto contentEnd = std::max (sessionLengthSeconds, 10.0) * (1.0 + endPaddingFraction);
        return juce::jmin (maxViewSpanSeconds, contentEnd);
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

    /** Smallest span difference that counts as a real zoom change. */
    inline constexpr double viewLimitEpsilon = 1.0e-9;

    /** Ruler `[+]` enabled: the view can still get narrower. */
    inline bool canZoomIn (const ViewState& view, double sessionLengthSeconds) noexcept
    {
        return clamp (view, sessionLengthSeconds).spanSeconds
               > minViewSpanSeconds + viewLimitEpsilon;
    }

    /** Ruler `[-]` enabled: the view can still get wider (up to `maxSpanSeconds`). */
    inline bool canZoomOut (const ViewState& view, double sessionLengthSeconds) noexcept
    {
        return clamp (view, sessionLengthSeconds).spanSeconds
               < maxSpanSeconds (sessionLengthSeconds) - viewLimitEpsilon;
    }

    /** True when the view is the explicit whole-session fit (origin 0, fit span). */
    inline bool isFitView (const ViewState& view, double sessionLengthSeconds) noexcept
    {
        const auto clamped = clamp (view, sessionLengthSeconds);
        return std::abs (clamped.originSeconds) <= 1.0e-6
            && std::abs (clamped.spanSeconds - fitSpanSeconds (sessionLengthSeconds)) <= 1.0e-6;
    }

    /** Screen pixels per second for a drawn width (ruler usable width). */
    inline double pixelsPerSecond (double spanSeconds, int widthPx) noexcept
    {
        if (! (spanSeconds > 0.0) || widthPx <= 0)
            return 0.0;

        return (double) widthPx / spanSeconds;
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

    /** Shift+wheel pan step (seconds) for one wheel/trackpad event.

        `deltaX`/`deltaY` are JUCE's `MouseWheelDetails` deltas. The HORIZONTAL axis
        is honoured on purpose: macOS delivers a Shift+wheel gesture on `deltaX`
        (the system turns the notch into a horizontal scroll), so a vertical-only
        reader saw `deltaY == 0` and panned by exactly ZERO — the view never moved
        at any zoom (owner report 2026-12-12: "at strong zoom I cannot scroll").

        The raw delta is NOT a fraction of the viewport: one notch is ~0.039 on
        macOS but ~0.23 on Windows/Linux, and the old `deltaY * 0.2` moved a 1 s
        view by 8 ms (= 8 px) per notch, so even a pan that DID arrive looked dead
        at deep zoom. A notched click is therefore normalised to a visible slice of
        the view (6..15 %); a trackpad's fine, smooth deltas stay proportional
        (a flick delivers hundreds of them). No single event pans more than half
        the view.

        Direction matches the previous behaviour for the vertical axis (wheel down
        = earlier); horizontally `dx > 0` (scroll right) shows LATER material. */
    inline double wheelPanSeconds (double spanSeconds, float deltaX, float deltaY,
                                   bool isSmooth) noexcept
    {
        if (! (spanSeconds > 0.0))
            return 0.0;

        const auto dx = (double) deltaX;
        const auto dy = (double) deltaY;
        const bool horizontal = std::abs (dx) > std::abs (dy);
        const auto amount = horizontal ? dx : dy;

        if (amount == 0.0)
            return 0.0;

        const auto magnitude = std::abs (amount);
        const auto fraction = std::min (isSmooth ? magnitude * 0.5
                                                 : juce::jlimit (0.06, 0.15, magnitude * 0.6),
                                        0.5);

        const auto signedFraction = horizontal ? (dx > 0.0 ? fraction : -fraction)
                                               : (dy > 0.0 ? -fraction : fraction);
        return spanSeconds * signedFraction;
    }

    /** A manual (wheel) pan of the time axis: applies `wheelPanSeconds` and turns
        the follow OFF. With follow still ON `followPlayhead()` pulled the window
        straight back to the head on the very next frame, so the pan "did nothing"
        (owner report 2026-12-12) — the same rule zoom/`F` already follow. */
    inline ViewState panByWheel (ViewState view, float deltaX, float deltaY, bool isSmooth,
                                 double sessionLengthSeconds) noexcept
    {
        view = clamp (view, sessionLengthSeconds);
        view.followPlayhead = false;
        return scrollBy (view, wheelPanSeconds (view.spanSeconds, deltaX, deltaY, isSmooth),
                         sessionLengthSeconds);
    }

    // --- What a wheel/trackpad gesture MEANS (pure; the handler is a switch) --------

    /** Smallest delta that counts as a gesture. A trackpad emits sub-pixel drift (and
        momentum tails) that must neither pan the time axis nor scroll the lanes. */
    inline constexpr double minWheelDelta = 1.0e-4;

    /** One gesture, one intent:
          * `zoom`       — Cmd/Ctrl+wheel over the time axis (unchanged);
          * `pan`        — Shift+wheel on EITHER axis over the time axis (unchanged),
                           and the plain two-finger HORIZONTAL swipe there (owner
                           request 2026-12-14: the trackpad's `deltaX` used to do
                           nothing without a modifier);
          * `laneScroll`— a VERTICAL gesture over the track lanes (unchanged);
          * `ignore`    — everything else. Outside the time axis/lanes (mixer,
                           panels, the scrollbar) the child component keeps the event,
                           and a vertical gesture over the RULER is not a lane scroll.

        The dominant axis wins by ABSOLUTE VALUE and a TIE counts as VERTICAL (the
        old behaviour), so an ambiguous gesture keeps scrolling lanes instead of
        panning time by accident. A plain horizontal swipe must clear
        `minWheelDelta`; a sub-threshold `deltaX` is drift, not a pan. */
    enum class WheelIntent
    {
        ignore,
        zoom,
        pan,
        laneScroll
    };

    inline WheelIntent wheelIntent (float deltaX, float deltaY, bool cmdMod, bool shiftMod,
                                    bool overTimeAxis, bool overLanes) noexcept
    {
        const auto dx = std::abs ((double) deltaX);
        const auto dy = std::abs ((double) deltaY);
        const bool horizontal = dx > dy;   // a tie is vertical, as before
        const bool hasHorizontal = dx >= minWheelDelta;
        const bool hasVertical = dy >= minWheelDelta;

        if (cmdMod || shiftMod)
        {
            // The modifier gestures belong to the time axis only (they always did);
            // over the lanes they fall through to the vertical lane scroll below.
            if (overTimeAxis)
                return cmdMod ? WheelIntent::zoom : WheelIntent::pan;
        }
        else if (overTimeAxis && horizontal && hasHorizontal)
        {
            // NEW: a plain horizontal swipe pans time — no modifier, no lane scroll.
            return WheelIntent::pan;
        }

        if (overLanes && ! horizontal && hasVertical)
            return WheelIntent::laneScroll;

        return WheelIntent::ignore;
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

    /** Epic 8 phase 4 (E8-4.1): follow is an AUTO-SCROLL for a rolling transport.
        The window follows the playhead only while the transport plays or records; a
        stopped seek, or dragging the playhead with the transport stopped, must leave
        the view where the operator put it. `followFlag` is the user's `F` toggle. */
    inline bool shouldFollowTransport (bool isPlaying, bool isRecording,
                                       bool followFlag) noexcept
    {
        return followFlag && (isPlaying || isRecording);
    }

    /** Applies `followPlayhead` only while the transport rolls (`shouldFollowTransport`).
        While a take records the caller's take tracker still owns the continuous pan;
        this gate only stops the STOPPED view from chasing a seek. */
    inline ViewState followPlayheadIfRolling (ViewState view, bool isPlaying,
                                              bool isRecording, double playheadSeconds,
                                              double sessionLengthSeconds,
                                              double marginFraction = 0.15) noexcept
    {
        if (! shouldFollowTransport (isPlaying, isRecording, view.followPlayhead))
            return view;

        return followPlayhead (view, playheadSeconds, sessionLengthSeconds, marginFraction);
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
