// raw-radio-studio — ruler controls geometry (Epic 8 phase 4, E8-4.3 / E8-4.2).
//
// Pure hit-test geometry for the painted controls at the right end of the ruler:
// `[-] [Fit] [+]` (zoom) plus the compact snap chip (`Snap 0.25` / `Snap off`).
// Extracted so the button rects, ordering and the narrow-width degradation are
// unit-testable without a JUCE component (UX §7.1–7.3):
//
//   * button sizes: step 24x20, Fit 32x20, snap chip 76x20, radius 4;
//   * gaps: 4 inside the zoom cluster, 8 before the snap chip, 8 inset from the
//     right edge; vertically centred in the 28 px ruler;
//   * when the ruler is too narrow for the chip, the chip is omitted (the zoom
//     cluster stays usable) — never the other way round.

#pragma once

#include <juce_graphics/juce_graphics.h>

namespace rrs::ruler_controls
{
    inline constexpr int zoomButtonWidth = 24;
    inline constexpr int fitButtonWidth = 32;
    inline constexpr int buttonHeight = 20;
    inline constexpr int gap = 4;
    inline constexpr int clusterGap = 8;
    inline constexpr int rightInset = 8;
    inline constexpr int snapChipWidth = 76;

    enum class Part
    {
        none,
        zoomOut,
        fit,
        zoomIn,
        snap
    };

    struct Layout
    {
        juce::Rectangle<int> zoomOut;
        juce::Rectangle<int> fit;
        juce::Rectangle<int> zoomIn;
        juce::Rectangle<int> snap;   ///< empty when the ruler is too narrow
        bool valid = false;          ///< false = not even the zoom cluster fits
    };

    inline Layout layout (juce::Rectangle<int> bounds) noexcept
    {
        Layout result;

        if (bounds.getWidth() <= 0 || bounds.getHeight() <= 0)
            return result;

        const int y = bounds.getCentreY() - buttonHeight / 2;
        const int leftLimit = bounds.getX() + rightInset;
        int right = bounds.getRight() - rightInset;

        if (right - leftLimit < zoomButtonWidth + gap + fitButtonWidth + gap + zoomButtonWidth)
            return result;

        result.zoomIn = { right - zoomButtonWidth, y, zoomButtonWidth, buttonHeight };
        right = result.zoomIn.getX() - gap;

        result.fit = { right - fitButtonWidth, y, fitButtonWidth, buttonHeight };
        right = result.fit.getX() - gap;

        result.zoomOut = { right - zoomButtonWidth, y, zoomButtonWidth, buttonHeight };
        right = result.zoomOut.getX() - clusterGap;

        if (right - snapChipWidth >= leftLimit)
            result.snap = { right - snapChipWidth, y, snapChipWidth, buttonHeight };

        result.valid = true;
        return result;
    }

    inline Part hitTest (const Layout& layout, juce::Point<int> position) noexcept
    {
        if (! layout.valid)
            return Part::none;

        if (! layout.snap.isEmpty() && layout.snap.contains (position))
            return Part::snap;
        if (layout.zoomOut.contains (position))
            return Part::zoomOut;
        if (layout.fit.contains (position))
            return Part::fit;
        if (layout.zoomIn.contains (position))
            return Part::zoomIn;

        return Part::none;
    }

    /** Bounding rectangle of the painted cluster (for the opaque ruler backdrop
        that keeps tick labels from showing through the gaps). */
    inline juce::Rectangle<int> clusterBounds (const Layout& layout) noexcept
    {
        if (! layout.valid)
            return {};

        auto bounds = layout.zoomOut.getUnion (layout.fit).getUnion (layout.zoomIn);

        if (! layout.snap.isEmpty())
            bounds = bounds.getUnion (layout.snap);

        return bounds;
    }
}
