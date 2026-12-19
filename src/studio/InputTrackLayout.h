// raw-radio-studio — Inputs/Tracks panel layout maths (Epic 9, R2b-fix).
//
// Pure, GUI-free: how the two lists split the available width and when the lists
// need a HORIZONTAL scrollbar instead of squeezing their rows below a readable
// minimum. Unit-tested without a display.

#pragma once

#include <juce_core/juce_core.h>

namespace rrs::inputpanel
{
    /** Minimum usable width of one list (the owner's "84..96 px per strip" rule,
        applied to the whole list so every row keeps its controls readable). */
    inline constexpr int minColumnWidth = 300;
    inline constexpr int columnGap = 6;

    struct Columns
    {
        int leftWidth = minColumnWidth;
        int rightWidth = minColumnWidth;
        int gap = columnGap;
        /** True when the two minimum columns do not fit: each keeps its minimum
            and the panel scrolls horizontally instead of compressing the rows. */
        bool horizontalScroll = false;
    };

    inline Columns layoutColumns (int availableWidth) noexcept
    {
        Columns columns;
        const auto width = juce::jmax (0, availableWidth);
        const auto needed = minColumnWidth * 2 + columnGap;

        if (width < needed)
        {
            columns.horizontalScroll = true;
            return columns;
        }

        const auto half = (width - columnGap) / 2;
        columns.leftWidth = juce::jmax (minColumnWidth, half);
        columns.rightWidth = juce::jmax (minColumnWidth, width - columnGap - columns.leftWidth);
        columns.horizontalScroll = false;
        return columns;
    }

    /** Content width of one list: never below its minimum, never narrower than the
        viewport (so the horizontal scrollbar only appears when it must). */
    inline int contentWidth (int viewportWidth, int minimumWidth) noexcept
    {
        return juce::jmax (minimumWidth, juce::jmax (0, viewportWidth));
    }

    //==========================================================================
    // Bottom-panel height for the Inputs/Tracks panel.
    //
    // Expanded: the old fixed-height rule — concert: `min(preferred, max(80, bottom/2))`
    // (keeps the arrangement usable), studio: `min(preferred, max(80, bottom-120))`
    // (keeps the arrangement's 120 px floor). Collapsed: only the header strip, so
    // the arrangement gets the rest of the bottom area back.

    /** Height of the collapsed panel (its compact header row + padding). */
    inline constexpr int collapsedPanelHeight = 30;

    inline int inputsPanelHeight (bool collapsed, int preferredHeight, int bottomHeight,
                                  bool concert) noexcept
    {
        if (collapsed)
            return collapsedPanelHeight;

        const auto floorHeight = juce::jmax (80, concert ? bottomHeight / 2 : bottomHeight - 120);
        return juce::jmin (preferredHeight, floorHeight);
    }

    //==========================================================================
    // Input-row control columns (InputsTracksPanel::InputRow).
    //
    // BUG fixed here: the row's meter used to be the LEFTOVER after every control,
    // so on a narrow list it collapsed to ~0 px and looked "dead" even with a live
    // signal. The meter is now an EXPLICIT column (rightmost, after Arm) and the
    // row's minimum width includes it — the list scrolls horizontally when narrow.

    /** Wide enough for the explicit `IN 02` identity (mono 12: 5 glyphs + padding). */
    inline constexpr int rowNumberWidth = 54;
    inline constexpr int rowEnabledWidth = 48;
    inline constexpr int rowTrimWidth = 96;
    inline constexpr int rowClipWidth = 34;
    inline constexpr int rowArmWidth = 52;
    inline constexpr int rowMeterWidth = 90;
    inline constexpr int rowRemoveWidth = 22;
    inline constexpr int rowGap = 4;
    inline constexpr int rowHorizontalPadding = 12;

    // R4b / S1: the SECOND line of an input row carries the routing lists of
    // FR-RTM-10 — `Rec` (IN -> REC), the READ-ONLY physical channel (`IN 02`) and
    // `Mon` + level (IN -> MON). The old `-> Track` combo is gone: the input/track
    // link is chosen ON THE TRACK row (`Input ▾`), so the same relation no longer has
    // two competing selectors (owner 2026-12-12). Fixed widths, and the row's minimum
    // width covers both lines, so a narrow list scrolls instead of clipping a control
    // away. Two 20 px lines keep the row at 40 px (a two-line row must not cost three
    // single-line rows of scrolling: at the panel's 280 px ≈5 rows are visible).
    inline constexpr int inputRowLineHeight = 20;
    inline constexpr int rowRecWidth = 48;
    inline constexpr int rowHardwareWidth = 92;
    inline constexpr int rowMonWidth = 52;
    inline constexpr int rowMonLevelWidth = 170;
    inline constexpr int rowBadgeWidth = 64;

    struct InputRowColumns
    {
        // Line 1: identity + capture (number, remove, On, role, trim, clip, Arm, meter).
        juce::Rectangle<int> number, enabled, role, trim, clip, arm, meter, remove;
        // Line 2: the routing lists (Rec, read-only `IN NN`, Mon, level, badge).
        juce::Rectangle<int> rec, hardware, mon, monLevel, badge;
        int requiredWidth = 0;
        /** Height the row needs for BOTH lines (`inputRowLineHeight * 2`). */
        int requiredHeight = 0;
        /** True when the supplied row is narrower than `requiredWidth`: the caller
            must give the row at least `requiredWidth` (horizontal scroll), else the
            meter is clipped. */
        bool needsScroll = false;
    };

    /** Minimum width of one input row: the wider of its two lines. */
    inline int inputRowMinWidth (int roleWidth) noexcept
    {
        const auto line1 = rowHorizontalPadding + rowNumberWidth + rowEnabledWidth + roleWidth
                         + rowTrimWidth + rowClipWidth + rowArmWidth + rowMeterWidth
                         + rowRemoveWidth + rowGap * 7;
        const auto line2 = rowHorizontalPadding + rowRecWidth + rowHardwareWidth
                         + rowMonWidth + rowMonLevelWidth + rowBadgeWidth + rowGap * 4;

        return juce::jmax (line1, line2);
    }

    /** Lays out one input row over two lines:
        line 1 — number | × | On | role | trim | clip | Arm | METER,
        line 2 — Rec | IN NN (read-only) | Mon | level | badge.
        The Remove (×) sits near the LEFT so it is always visible (the old trailing
        × scrolled off-screen and the owner could not remove old inputs); the meter
        never overlaps Arm (explicit 90 px column). A row given only one line of
        height still gets line-1 columns (line 2 collapses to an empty rect), so old
        callers cannot crash. */
    inline InputRowColumns layoutInputRow (juce::Rectangle<int> row, int roleWidth) noexcept
    {
        InputRowColumns columns;
        columns.requiredWidth = inputRowMinWidth (roleWidth);
        columns.requiredHeight = inputRowLineHeight * 2;
        columns.needsScroll = row.getWidth() < columns.requiredWidth;

        auto lines = row;
        auto line1 = lines.removeFromTop (juce::jmin (juce::jmax (0, row.getHeight()),
                                                     inputRowLineHeight));
        auto line2 = lines;

        auto area = line1.reduced (rowHorizontalPadding / 2, 0);

        columns.number  = area.removeFromLeft (rowNumberWidth);  area.removeFromLeft (rowGap);
        columns.remove  = area.removeFromLeft (rowRemoveWidth);   area.removeFromLeft (rowGap);
        columns.enabled = area.removeFromLeft (rowEnabledWidth); area.removeFromLeft (rowGap);
        columns.role    = area.removeFromLeft (roleWidth);       area.removeFromLeft (rowGap);
        columns.trim    = area.removeFromLeft (rowTrimWidth);    area.removeFromLeft (rowGap);
        columns.clip    = area.removeFromLeft (rowClipWidth);    area.removeFromLeft (rowGap);
        columns.arm     = area.removeFromLeft (rowArmWidth);     area.removeFromLeft (rowGap);
        columns.meter   = area.removeFromLeft (rowMeterWidth);

        auto controls = line2.reduced (rowHorizontalPadding / 2, 0);

        columns.rec       = controls.removeFromLeft (rowRecWidth);
        controls.removeFromLeft (rowGap);
        columns.hardware  = controls.removeFromLeft (rowHardwareWidth);
        controls.removeFromLeft (rowGap);
        columns.mon        = controls.removeFromLeft (rowMonWidth);
        controls.removeFromLeft (rowGap);
        columns.monLevel   = controls.removeFromLeft (rowMonLevelWidth);
        controls.removeFromLeft (rowGap);
        columns.badge      = controls.removeFromLeft (rowBadgeWidth);

        return columns;
    }
}
