// raw-radio-studio — pure geometry for the in-window overlay panels (P0-2).
//
// Shared by the FX window and the Markup window: position+size state, the
// overlay clamp (the window always stays wholly inside the main window's
// overlay area), header drag / edge-resize hit testing and movement, and the
// app-settings key naming (`<prefix>X`, `<prefix>Y`, `<prefix>Width`,
// `<prefix>Height` — the FX keys existed before the position was stored).
//
// Pure: no engine, no GUI widgets, no settings I/O. Unit-tested in
// tests/test_studio.cpp.

#pragma once

#include <juce_graphics/juce_graphics.h>

#include <algorithm>
#include <cmath>

namespace rrs::overlaywin
{
    /** Edge/corner grab zones (same constants as FxWindowModel.h). */
    constexpr int resizeBorder = 6;
    constexpr int resizeCorner = 12;

    /** Pointer travel before a header press becomes a window drag. */
    constexpr int dragThreshold = 3;

    /** Saved values outside these bounds are garbage (not a real window). */
    constexpr int maxPlausibleDimension = 100000;
    constexpr int maxPlausiblePosition = 100000;

    enum EdgeBits
    {
        edgeLeft = 1,
        edgeRight = 2,
        edgeTop = 4,
        edgeBottom = 8
    };

    enum class Field
    {
        x,
        y,
        width,
        height
    };

    /** App-settings key prefixes for persisted overlay windows. */
    inline constexpr const char* fxWindowKeyPrefix = "ui.fxWindow";
    inline constexpr const char* markupWindowKeyPrefix = "ui.markupWindow";

    /** `<prefix>X` / `<prefix>Y` / `<prefix>Width` / `<prefix>Height`: matches
        the existing `ui.fxWindowWidth` / `ui.fxWindowHeight` keys. */
    inline juce::String settingKey (const char* prefix, Field field)
    {
        const auto p = juce::String (prefix);

        switch (field)
        {
            case Field::x:      return p + "X";
            case Field::y:      return p + "Y";
            case Field::width:  return p + "Width";
            case Field::height: return p + "Height";
        }

        return {};
    }

    struct Geometry
    {
        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;
    };

    inline juce::Rectangle<int> boundsOf (const Geometry& g) noexcept
    {
        return { g.x, g.y, g.width, g.height };
    }

    inline bool isPlausibleSavedDimension (int value) noexcept
    {
        return value > 0 && value <= maxPlausibleDimension;
    }

    inline bool isPlausibleSavedPosition (int value) noexcept
    {
        return value >= 0 && value <= maxPlausiblePosition;
    }

    /** Centres a preferred size inside `area`; the area wins when it is smaller. */
    inline Geometry defaultCentred (juce::Rectangle<int> area, int preferredWidth,
                                    int preferredHeight) noexcept
    {
        const int maxW = std::max (0, area.getWidth());
        const int maxH = std::max (0, area.getHeight());
        const int w = std::clamp (preferredWidth, 0, maxW);
        const int h = std::clamp (preferredHeight, 0, maxH);

        return { area.getX() + (area.getWidth() - w) / 2,
                 area.getY() + (area.getHeight() - h) / 2,
                 w,
                 h };
    }

    /** Keeps the whole window inside `area`: size is clamped to
        [min(minSize, area) ... area], then the origin is clamped so no part
        hangs outside (the minimum yields to the available area). */
    inline Geometry clampToOverlay (Geometry g, juce::Rectangle<int> area, int minWidth,
                                    int minHeight) noexcept
    {
        const int maxW = std::max (0, area.getWidth());
        const int maxH = std::max (0, area.getHeight());
        const int floorW = std::min (std::max (0, minWidth), maxW);
        const int floorH = std::min (std::max (0, minHeight), maxH);

        g.width = std::clamp (g.width, floorW, maxW);
        g.height = std::clamp (g.height, floorH, maxH);

        const int maxX = std::max (area.getX(), area.getRight() - g.width);
        const int maxY = std::max (area.getY(), area.getBottom() - g.height);
        g.x = std::clamp (g.x, area.getX(), maxX);
        g.y = std::clamp (g.y, area.getY(), maxY);

        return g;
    }

    /** Restores a persisted geometry. Missing/garbage size -> default size;
        missing/garbage position (old settings without x/y) -> centred; a
        plausible saved position is clamped to the overlay area. */
    inline Geometry readSavedGeometry (int savedX, int savedY, int savedWidth, int savedHeight,
                                       juce::Rectangle<int> overlayArea, int defaultWidth,
                                       int defaultHeight, int minWidth,
                                       int minHeight) noexcept
    {
        const bool sizeOk = isPlausibleSavedDimension (savedWidth)
                            && isPlausibleSavedDimension (savedHeight);
        const int width = sizeOk ? savedWidth : defaultWidth;
        const int height = sizeOk ? savedHeight : defaultHeight;

        if (! isPlausibleSavedPosition (savedX) || ! isPlausibleSavedPosition (savedY))
            return clampToOverlay (defaultCentred (overlayArea, width, height), overlayArea,
                                   minWidth, minHeight);

        return clampToOverlay ({ savedX, savedY, width, height }, overlayArea, minWidth,
                               minHeight);
    }

    /** Edge/corner bits at `position` (in the same coordinate space as `bounds`). */
    inline int hitEdges (juce::Rectangle<int> bounds, juce::Point<int> position,
                         int border = resizeBorder, int corner = resizeCorner) noexcept
    {
        const int w = bounds.getWidth();
        const int h = bounds.getHeight();

        if (w <= 0 || h <= 0 || ! bounds.contains (position))
            return 0;

        const int x = position.x - bounds.getX();
        const int y = position.y - bounds.getY();

        const bool nearLeft = x <= border;
        const bool nearRight = x >= w - border;
        const bool nearTop = y <= border;
        const bool nearBottom = y >= h - border;

        const bool cornerTL = x <= corner && y <= corner;
        const bool cornerTR = x >= w - corner && y <= corner;
        const bool cornerBL = x <= corner && y >= h - corner;
        const bool cornerBR = x >= w - corner && y >= h - corner;

        int edges = 0;

        if (nearLeft || cornerTL || cornerBL)
            edges |= edgeLeft;

        if (nearRight || cornerTR || cornerBR)
            edges |= edgeRight;

        if (nearTop || cornerTL || cornerTR)
            edges |= edgeTop;

        if (nearBottom || cornerBL || cornerBR)
            edges |= edgeBottom;

        return edges;
    }

    /** True when `position` is in the exposed (empty) title strip — the drag
        handle. Callers pass the title rectangle with controls excluded. */
    inline bool hitTitle (juce::Rectangle<int> titleArea, juce::Point<int> position) noexcept
    {
        return titleArea.contains (position);
    }

    inline Geometry moveBy (Geometry g, int dx, int dy) noexcept
    {
        g.x += dx;
        g.y += dy;
        return g;
    }

    /** Edge/corner resize with minimum sizes. Left/top edges keep the opposite
        edge anchored; each dimension respects its minimum. */
    inline Geometry resizeBy (Geometry g, int edges, int dx, int dy, int minWidth,
                              int minHeight) noexcept
    {
        const int minW = std::max (1, minWidth);
        const int minH = std::max (1, minHeight);

        if ((edges & edgeLeft) != 0)
        {
            const int right = g.x + g.width;
            g.width = std::max (minW, g.width - dx);
            g.x = right - g.width;
        }
        else if ((edges & edgeRight) != 0)
        {
            g.width = std::max (minW, g.width + dx);
        }

        if ((edges & edgeTop) != 0)
        {
            const int bottom = g.y + g.height;
            g.height = std::max (minH, g.height - dy);
            g.y = bottom - g.height;
        }
        else if ((edges & edgeBottom) != 0)
        {
            g.height = std::max (minH, g.height + dy);
        }

        return g;
    }
} // namespace rrs::overlaywin
