// raw-radio-studio — timeline loop-band geometry and gesture priority
// (Epic 8 phase 5b, E8-5b).
//
// Pure, header-only (`juce_graphics` only) so the 6 px loop strip can be
// unit-tested without a Session, an Edit or an audio device. The ruler
// (`Timeline.cpp`) draws and hit-tests the band through these helpers, and the
// model (`Session`, via `LoopRangeMath.h`) receives the resulting range — so the
// painting, the gesture priority and the stored range can never disagree.
//
// Layout (UX §7.1–§7.3):
//   * the band lives ONLY in the top 6 px strip of the 28 px ruler, 2 px below
//     the top edge (rows `[2, 8)`), horizontally inside the mapping inset;
//   * the loop handles are 8x8 down-triangles centred on the range edges; the
//     visual triangles may spill 1 px above/below the strip, but a gesture is
//     claimed ONLY when the pointer is inside the 6 px strip rows;
//   * the handle hit zone is the 8 px visual handle plus `handleHitSlopPx` px
//     horizontally (still restricted vertically to the 6 px strip); the nearer
//     edge wins when the zones overlap.
//
// Gesture priority (`resolveGesture`), highest first:
//   1. the ruler's right-cluster controls (`[-][Fit][+]` + snap chip) — they
//      overlap the strip vertically, so they must win (a disabled button still
//      consumes the press, exactly like before);
//   2. `Shift` keeps the export-region selection everywhere (including the
//      strip) — the pre-existing ruler gesture is not broken;
//   3. loop-band handle zones (resize start/end; `Alt` moves the whole range):
//      the 8 px visual triangles get the hit rows y 1..8 (they spill 1 px
//      above/below the 6 px strip) and ±`handleHitSlopPx` horizontally. For a
//      short range (band width < 2 * handle hit half-width) the combined zone
//      is split at its midpoint: left half = resize start, right half = resize
//      end, no toggle;
//   4. a marker hit (flag/edge/body) — the marker flag wins over the band
//      BODY/create/toggle (the band is painted below the markers);
//   5. the loop band BODY inside the 6 px strip: inside range -> `Alt` moves,
//      click toggles; empty strip -> create a new range;
//   6. plain ruler scrub/seek.
//
// All values are in ruler-local pixels; `timeForX`/`xForTime` use the same
// shared `timeline_view` mapping as the clips, markers and playhead.

#pragma once

#include <juce_graphics/juce_graphics.h>

#include <algorithm>
#include <cmath>

#include "studio/LoopRangeMath.h"
#include "ui/TimelineMapping.h"
#include "ui/TimelineRulerControls.h"

namespace rrs::loopband
{
    /** Band geometry (UX §7.3): 6 px tall, 2 px inset from the ruler's top. */
    inline constexpr int bandInsetTop = 2;
    inline constexpr int bandHeight = 6;

    /** Loop handle (down-triangle) visual size: 8x8 px. */
    inline constexpr int handleSize = 8;

    /** Extra horizontal grab width on each side of the 8 px handle. */
    inline constexpr int handleHitSlopPx = 4;

    /** Solid accent bar at the bottom of the band while loop playback is on
        ("Loop активен" state, UX §7.4). */
    inline constexpr int activeBarHeight = 2;

    /** Same drag threshold the ruler uses for marker drags: a press that never
        travels this far is a click (toggle), never a range write. */
    inline constexpr int dragThresholdPx = 3;

    /** Band fill opacity: idle vs loop playback active. */
    inline constexpr float fillAlpha = 0.18f;
    inline constexpr float activeFillAlpha = 0.30f;

    /** The painted geometry of the band and its two handles. */
    struct Geometry
    {
        bool visible = false;
        juce::Rectangle<int> band;         ///< 6 px tall strip (clipped to the window)
        juce::Rectangle<int> startHandle;  ///< 8x8 visual triangle rect
        juce::Rectangle<int> endHandle;    ///< 8x8 visual triangle rect
        int startX = 0;                    ///< range start x (clamped to the strip)
        int endX = 0;                      ///< range end x (clamped to the strip)
    };

    /** Horizontal mapping interior of the ruler (the same inset `xForTime` uses). */
    inline juce::Rectangle<int> innerArea (juce::Rectangle<int> bounds) noexcept
    {
        auto inner = bounds;
        inner.setX (bounds.getX() + timeline_view::hInset);
        inner.setWidth (juce::jmax (0, bounds.getWidth() - 2 * timeline_view::hInset));
        return inner;
    }

    /** The full-width 6 px row the loop band gestures own. Empty when the ruler
        is too short for the strip. */
    inline juce::Rectangle<int> bandRow (juce::Rectangle<int> bounds) noexcept
    {
        if (bounds.getHeight() < bandInsetTop + bandHeight)
            return {};

        const auto inner = innerArea (bounds);
        return { inner.getX(), bounds.getY() + bandInsetTop, inner.getWidth(), bandHeight };
    }

    /** True when `position` lies inside the loop band's 6 px strip rows (the ONLY
        place loop gestures are claimed). */
    inline bool inBandRow (juce::Rectangle<int> bounds, juce::Point<int> position) noexcept
    {
        const auto row = bandRow (bounds);
        return ! row.isEmpty() && row.contains (position);
    }

    /** Compute the painted band/handles for `range` in `window`. A range that is
        not usable (`isUsable`) or lies entirely outside the visible window is not
        drawn; a partly visible range is clamped to the mapping strip. */
    inline Geometry layout (looprange::LoopRange range, timeline_view::Window window,
                            juce::Rectangle<int> bounds) noexcept
    {
        Geometry result;

        if (! looprange::isUsable (range))
            return result;

        const auto inner = innerArea (bounds);

        if (inner.getWidth() <= 0 || bounds.getHeight() < bandInsetTop + bandHeight)
            return result;

        if (! (window.spanSeconds > 0.0))
            return result;

        const auto windowEnd = window.originSeconds + window.spanSeconds;

        // Entirely outside the visible window: nothing to draw (never pin a loop
        // band to the edge as if it were a point range).
        if (range.end < window.originSeconds - 1.0e-9
            || range.start > windowEnd + 1.0e-9)
            return result;

        const auto x1 = timeline_view::xForTime (range.start, window, bounds);
        const auto x2 = timeline_view::xForTime (range.end, window, bounds);
        const auto left = juce::jmin (x1, x2);
        const auto right = juce::jmax (x1, x2);

        result.startX = left;
        result.endX = right;
        result.band = { left, bounds.getY() + bandInsetTop,
                        juce::jmax (1, right - left), bandHeight };

        // 8x8 triangles centred on the edge: 1 px above/below the 6 px strip.
        const auto handleY = bounds.getY() + bandInsetTop + (bandHeight - handleSize) / 2;
        auto clampHandleX = [inner] (int x)
        {
            const auto maxX = juce::jmax (inner.getX(), inner.getRight() - handleSize);
            return juce::jlimit (inner.getX(), maxX, x);
        };

        result.startHandle = { clampHandleX (left - handleSize / 2), handleY, handleSize, handleSize };
        result.endHandle = { clampHandleX (right - handleSize / 2), handleY, handleSize, handleSize };
        result.visible = true;
        return result;
    }

    /** Half-width (px) of the horizontal handle grab zone. */
    inline constexpr int handleHitHalfWidth = handleSize / 2 + handleHitSlopPx;

    /** True when `position.y` lies in the handle triangles' visual rows
        (`handleSize` rows starting 1 px above the 6 px strip: y 1..8 for the
        28 px ruler). Handle hits use these rows; band body gestures still use
        only the 6 px strip rows (`inBandRow`). */
    inline bool inHandleRows (const Geometry& geometry, juce::Point<int> position) noexcept
    {
        return geometry.visible
            && position.y >= geometry.startHandle.getY()
            && position.y < geometry.startHandle.getBottom();
    }

    /** Down-triangle path filling `handle` (8x8 visual `▼`). */
    inline juce::Path handleTriangle (juce::Rectangle<int> handle)
    {
        juce::Path path;
        const auto x = (float) handle.getX();
        const auto y = (float) handle.getY();
        const auto w = (float) handle.getWidth();
        const auto h = (float) handle.getHeight();
        path.addTriangle (x, y, x + w, y, x + w * 0.5f, y + h);
        return path;
    }

    /** Which owner a press at `position` belongs to. `none` means the ruler is
        disabled / has no edit (nothing to own). */
    enum class Owner
    {
        none,
        zoomControls,     ///< `[-][Fit][+]` cluster (incl. a disabled button)
        snapChip,         ///< snap step chip (click/right-click menu)
        selection,        ///< Shift+drag export-region selection
        marker,           ///< marker flag/edge/body drag
        bandCreate,       ///< drag in the empty band -> new range [down, drag]
        bandResizeStart,  ///< drag the start handle -> resizeStart
        bandResizeEnd,    ///< drag the end handle -> resizeEnd
        bandMove,         ///< Alt+drag the band/handle -> move the whole range
        bandToggle,       ///< click inside the band -> toggle loop playback
        scrub             ///< plain ruler click/drag -> seek playhead
    };

    inline bool isBandOwner (Owner owner) noexcept
    {
        return owner == Owner::bandCreate || owner == Owner::bandResizeStart
            || owner == Owner::bandResizeEnd || owner == Owner::bandMove
            || owner == Owner::bandToggle;
    }

    /** What the band's right-click menu offers for the current state:
        hidden when neither a range nor loop playback nor armed punch exists
        (nothing to act on), otherwise the loop toggle and clear items are
        available. Epic 8 phase 5c (E8-5c): the punch item is enabled when a
        punch can be armed (a usable window at least `minWindowSeconds` long)
        or when punch is already armed (so it can always be disarmed); while
        punch is armed the loop toggle is disabled (the two are mutually
        exclusive — the Session refuses loop playback under armed punch). */
    struct LoopMenuState
    {
        bool visible = false;
        bool toggleEnabled = false;
        bool clearEnabled = false;
        bool punchArmed = false;        ///< true -> "Disarm punch in/out", else "Arm ..."
        bool punchToggleEnabled = false;
    };

    inline LoopMenuState loopMenuState (bool hasLoopRange, bool looping,
                                        bool punchArmed = false,
                                        bool punchUsable = false) noexcept
    {
        const bool available = hasLoopRange || looping || punchArmed;
        return { available,
                 available && ! punchArmed,
                 available,
                 punchArmed,
                 available && (punchArmed || punchUsable) };
    }

    /** Minimum band width (px) that fits the `PUNCH` caption inside the 6 px
        strip; narrower bands show the error frame only. */
    inline constexpr int punchLabelMinWidth = 32;

    /** The `PUNCH` caption rect inside the band when it is wide enough (empty
        when the band is hidden or too narrow). Pure so the caption placement is
        unit-tested together with the geometry. */
    inline juce::Rectangle<int> punchLabelRect (const Geometry& geometry) noexcept
    {
        if (! geometry.visible || geometry.band.getWidth() < punchLabelMinWidth)
            return {};

        return geometry.band.reduced (2, 0);
    }

    struct GestureContext
    {
        juce::Point<int> position;
        juce::Rectangle<int> bounds;
        timeline_view::Window window { 0.0, 1.0 };
        looprange::LoopRange range {};
        bool enabled = true;
        bool hasEdit = true;
        bool hasLoopRange = false;
        bool shiftDown = false;
        bool altDown = false;
        bool markerHit = false;   ///< a draggable marker is under `position.x`
    };

    /** Pure gesture priority (see the file header rules). */
    inline Owner resolveGesture (const GestureContext& context) noexcept
    {
        if (! context.enabled || ! context.hasEdit)
            return Owner::none;

        // 1. Right-cluster controls own their rects (even when a zoom button is
        //    disabled: it consumes the press instead of starting a band/seek).
        const auto controlsLayout = ruler_controls::layout (context.bounds);
        const auto part = ruler_controls::hitTest (controlsLayout, context.position);

        if (part == ruler_controls::Part::snap)
            return Owner::snapChip;
        if (part != ruler_controls::Part::none)
            return Owner::zoomControls;

        // 2. Shift always keeps the export-region selection (never broken by
        //    the loop band).
        if (context.shiftDown)
            return Owner::selection;

        const auto hasRange = context.hasLoopRange;
        const auto geometry = hasRange ? layout (context.range, context.window, context.bounds)
                                       : Geometry {};

        // 3. Loop-band handle zones win over markers (resize stays reachable
        //    even when a marker flag sits on the edge). Handle rows are the
        //    triangles' own 8 px rows (y 1..8), not only the 6 px strip.
        if (geometry.visible)
        {
            const auto x = context.position.x;
            const auto width = geometry.endX - geometry.startX;
            const bool yHandleRows = inHandleRows (geometry, context.position);
            const bool yBandRow = inBandRow (context.bounds, context.position);

            if (width < 2 * handleHitHalfWidth)
            {
                // Short range: the handle zones overlap the whole body. Split
                // the combined zone at its midpoint (left = resize start,
                // right = resize end) and offer no toggle.
                const auto mid = (geometry.startX + geometry.endX) / 2;
                const bool inSplitZone = x >= geometry.startX - handleHitHalfWidth
                                      && x <= geometry.endX + handleHitHalfWidth;

                if ((yHandleRows || yBandRow) && inSplitZone)
                {
                    if (context.altDown)
                        return Owner::bandMove;

                    return x <= mid ? Owner::bandResizeStart : Owner::bandResizeEnd;
                }
            }
            else if (yHandleRows)
            {
                const auto dxStart = std::abs (x - geometry.startX);
                const auto dxEnd = std::abs (x - geometry.endX);

                if (dxStart <= handleHitHalfWidth || dxEnd <= handleHitHalfWidth)
                {
                    if (context.altDown)
                        return Owner::bandMove;

                    const bool startWins = dxStart <= dxEnd;
                    return startWins ? Owner::bandResizeStart : Owner::bandResizeEnd;
                }
            }
        }

        // 4. A marker flag/edge/body wins over the band BODY/create/toggle (the
        //    band is painted below the markers so the flag stays visible).
        if (context.markerHit)
            return Owner::marker;

        // 5. Loop-band BODY gestures ONLY inside the 6 px strip rows.
        if (inBandRow (context.bounds, context.position))
        {
            if (! hasRange || ! geometry.visible)
                return Owner::bandCreate;

            const auto x = context.position.x;

            if (x > geometry.startX && x < geometry.endX)
            {
                if (context.altDown)
                    return Owner::bandMove;

                return Owner::bandToggle;
            }

            return Owner::bandCreate;
        }

        // 6. Plain ruler seek/scrub.
        return Owner::scrub;
    }
}
