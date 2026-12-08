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
}
