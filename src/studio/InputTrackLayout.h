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
    // Input-row control columns (InputsTracksPanel::InputRow).
    //
    // BUG fixed here: the row's meter used to be the LEFTOVER after every control,
    // so on a narrow list it collapsed to ~0 px and looked "dead" even with a live
    // signal. The meter is now an EXPLICIT column (rightmost, after Arm) and the
    // row's minimum width includes it — the list scrolls horizontally when narrow.

    inline constexpr int rowNumberWidth = 26;
    inline constexpr int rowEnabledWidth = 48;
    inline constexpr int rowTrimWidth = 96;
    inline constexpr int rowClipWidth = 34;
    inline constexpr int rowArmWidth = 52;
    inline constexpr int rowMeterWidth = 90;
    inline constexpr int rowRemoveWidth = 22;
    inline constexpr int rowGap = 4;
    inline constexpr int rowHorizontalPadding = 12;

    struct InputRowColumns
    {
        juce::Rectangle<int> number, enabled, role, trim, clip, arm, meter, remove;
        int requiredWidth = 0;
        /** True when the supplied row is narrower than `requiredWidth`: the caller
            must give the row at least `requiredWidth` (horizontal scroll), else the
            meter is clipped. */
        bool needsScroll = false;
    };

    /** Minimum width of one input row including the meter and remove columns. */
    inline int inputRowMinWidth (int roleWidth) noexcept
    {
        return rowHorizontalPadding + rowNumberWidth + rowEnabledWidth + roleWidth
             + rowTrimWidth + rowClipWidth + rowArmWidth + rowMeterWidth + rowRemoveWidth
             + rowGap * 7;
    }

    /** Lays out one input row: number | × | On | role | trim | clip | Arm | METER.
        The Remove (×) sits near the LEFT so it is always visible (the old trailing
        × scrolled off-screen and the owner could not remove old inputs); the meter
        never overlaps Arm (explicit 90 px column). */
    inline InputRowColumns layoutInputRow (juce::Rectangle<int> row, int roleWidth) noexcept
    {
        InputRowColumns columns;
        columns.requiredWidth = inputRowMinWidth (roleWidth);
        columns.needsScroll = row.getWidth() < columns.requiredWidth;

        auto area = row.reduced (rowHorizontalPadding / 2, 0);

        columns.number  = area.removeFromLeft (rowNumberWidth);  area.removeFromLeft (rowGap);
        columns.remove  = area.removeFromLeft (rowRemoveWidth);   area.removeFromLeft (rowGap);
        columns.enabled = area.removeFromLeft (rowEnabledWidth); area.removeFromLeft (rowGap);
        columns.role    = area.removeFromLeft (roleWidth);       area.removeFromLeft (rowGap);
        columns.trim    = area.removeFromLeft (rowTrimWidth);    area.removeFromLeft (rowGap);
        columns.clip    = area.removeFromLeft (rowClipWidth);    area.removeFromLeft (rowGap);
        columns.arm     = area.removeFromLeft (rowArmWidth);     area.removeFromLeft (rowGap);
        columns.meter   = area.removeFromLeft (rowMeterWidth);

        return columns;
    }
}
