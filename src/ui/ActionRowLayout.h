// raw-radio-studio — action-row wrapping layout (pure, testable).
//
// Extracted from `MainComponent::layoutActionRow` so the toolbar regression at
// the minimum window 1100x820 is unit-testable: a new icon-only button must not
// add a row. Normal spacing is 8 px; when the only alternative to a second row
// would be a wrap, a 6 px "tight" spacing is tried first (button sizes stay
// untouched). If even that wraps, the normal 8 px wrapped layout is returned.

#pragma once

#include <vector>

namespace rrs::actionrow
{
    inline constexpr int gap = 8;
    inline constexpr int tightGap = 6;
    inline constexpr int rowHeight = 32;
    inline constexpr int dividerWidth = 1;
    inline constexpr int dividerInsetY = 6;

    struct Entry
    {
        int width = 0;
        bool divider = false;
    };

    struct Placement
    {
        int index = 0;      ///< index into the caller's entries list
        int x = 0;
        int y = 0;          ///< divider placements already inset by `dividerInsetY`
        int width = 0;
        bool divider = false;
    };

    struct Result
    {
        std::vector<Placement> placements;
        int height = 0;
        int rows = 0;
        int gapUsed = gap;
    };

    inline Result layoutWithGap (int left, int right, int bottom,
                                 const std::vector<Entry>& entries, int spacing)
    {
        Result result;
        result.gapUsed = spacing;

        int row = 0;
        int x = left;

        for (int index = 0; index < (int) entries.size(); ++index)
        {
            const auto& item = entries[(size_t) index];
            const int advance = item.divider ? item.width + 2 * spacing
                                             : item.width + spacing;

            if (x > left && x + advance > right)
            {
                ++row;
                x = left;

                if (item.divider)
                    continue;   // drop a divider that would land at a row start
            }

            const int rowTop = bottom - (row + 1) * rowHeight - row * spacing;

            Placement placement;
            placement.index = index;
            placement.divider = item.divider;
            placement.width = item.width;
            placement.x = item.divider ? x + spacing : x;
            placement.y = item.divider ? rowTop + dividerInsetY : rowTop;
            result.placements.push_back (placement);

            x += advance;
        }

        result.rows = row + 1;
        result.height = (row + 1) * rowHeight + row * spacing;
        return result;
    }

    inline Result layout (int left, int right, int bottom,
                          const std::vector<Entry>& entries)
    {
        auto normal = layoutWithGap (left, right, bottom, entries, gap);

        if (normal.rows > 1)
        {
            auto tight = layoutWithGap (left, right, bottom, entries, tightGap);

            if (tight.rows == 1)
                return tight;
        }

        return normal;
    }
}
