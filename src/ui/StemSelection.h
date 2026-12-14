// raw-radio-studio — pure stem-track selection logic (R4-4).
//
// The export dialog is a custom component (JUCE 9's AlertWindow has no toggle
// buttons); this header holds the LOGIC only, so "which indices go to
// StemsExport::start()" is unit-tested without a display.

#pragma once

#include <vector>

namespace rrs::stem_select
{
    /** Indices (mixer strip order) whose toggle is ON. */
    inline std::vector<int> selectedIndices (const std::vector<bool>& toggles)
    {
        std::vector<int> result;
        result.reserve (toggles.size());

        for (int i = 0; i < (int) toggles.size(); ++i)
            if (toggles[(size_t) i])
                result.push_back (i);

        return result;
    }

    /** "All" / "None" helpers for the dialog's two buttons. */
    inline void setAll (std::vector<bool>& toggles, bool on)
    {
        for (auto&& value : toggles)
            value = on;
    }
}
