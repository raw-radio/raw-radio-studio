// raw-radio-studio — automation-lane time snap (P2-1d; FR-AUT-6).
//
// Pure (juce_core only, no engine, no GUI) so the unit-test binary can cover the
// grid steps, the "multiples from 0" rule and the temporary Alt bypass without a
// component. The setting is an APP preference (`ui.automationSnap`), never part of
// the project: editing the grid never dirties the Edit.
//
// The grid is always a multiple of the step measured from 0 (`round (t / step) *
// step`), deterministic and independent of the playhead (UX_AUTOMATION §7 п. 4).
// Holding Alt during a drag disables the snap for that gesture without changing
// the saved setting (same rule as clip edge snapping). Snap applies to TIME only;
// point values are never snapped.

#pragma once

#include <juce_core/juce_core.h>

#include <cmath>

namespace rrs::autosnap
{
    /** App-setting key (`juce::PropertiesFile` of MainComponent). */
    inline constexpr const char* settingKey = "ui.automationSnap";

    /** The four snap steps offered by the lane header combo (UX §2.2). */
    enum class Grid
    {
        off,
        tenth,     ///< 0.1 s
        quarter,   ///< 0.25 s
        second     ///< 1 s
    };

    inline constexpr double stepSeconds (Grid grid) noexcept
    {
        switch (grid)
        {
            case Grid::off:     return 0.0;
            case Grid::tenth:   return 0.1;
            case Grid::quarter: return 0.25;
            case Grid::second:  return 1.0;
        }

        return 0.0;
    }

    /** True when `grid` is one of the four persisted values. */
    inline bool isValidGrid (Grid grid) noexcept
    {
        return grid == Grid::off || grid == Grid::tenth || grid == Grid::quarter
               || grid == Grid::second;
    }

    /** Persisted text: `off` / `0.1` / `0.25` / `1` (UX §1.4). */
    inline const char* gridSettingName (Grid grid) noexcept
    {
        switch (grid)
        {
            case Grid::off:     return "off";
            case Grid::tenth:   return "0.1";
            case Grid::quarter: return "0.25";
            case Grid::second:  return "1";
        }

        return "off";
    }

    /** Strict parser of the persisted text; missing/garbage -> `off` (clamped). */
    inline Grid gridFromSetting (const juce::String& text) noexcept
    {
        if (text == "0.1")  return Grid::tenth;
        if (text == "0.25") return Grid::quarter;
        if (text == "1")    return Grid::second;

        return Grid::off;
    }

    /** Snaps a raw time (seconds) to the grid measured from 0. `bypass` is the
        modifier hold (Alt) — snap is skipped for the gesture, the setting stays.
        The result is never negative and non-finite input becomes 0. */
    inline double snapTime (double rawSeconds, Grid grid, bool bypass = false) noexcept
    {
        if (! std::isfinite (rawSeconds))
            return 0.0;

        const auto step = stepSeconds (grid);

        if (bypass || step <= 0.0)
            return juce::jmax (0.0, rawSeconds);

        const auto snapped = std::round (rawSeconds / step) * step;
        return juce::jmax (0.0, snapped);
    }
}
