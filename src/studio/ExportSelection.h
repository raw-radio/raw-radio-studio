// raw-radio-studio — CLI selection parsing for the export flags (pure, header-only).
//
// `--range <start:end>`, `--tracks 1,2,7` and `--region <index|label>` are shared by
// `--export-multitrack`, `--export-stems` and `--export-regions`-style runs. The text
// rules live here so they are unit-tested without a session or a GUI:
//
//   * `--range a:b`   seconds, both >= 0, strictly `b > a` (no swap: a typo must fail);
//   * `--tracks a,b`  1-based positive integers, no duplicates, no garbage;
//   * `--region X`    `X` is a 1-based position among the session's REGIONS in time
//                     order, or an exact region label (trimmed). Returns the 0-based
//                     index into the caller's region list, or -1 (not found).

#pragma once

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace rrs::exportsel
{
    inline bool parseSeconds (const juce::String& text, double& out)
    {
        const auto trimmed = text.trim().toStdString();

        if (trimmed.empty())
            return false;

        char* end = nullptr;
        errno = 0;
        const double value = std::strtod (trimmed.c_str(), &end);

        if (end == trimmed.c_str() || *end != '\0' || errno == ERANGE
            || ! std::isfinite (value) || value < 0.0)
            return false;

        out = value;
        return true;
    }

    /** `<start>:<end>` in seconds; `end` must be strictly greater than `start`. */
    inline bool parseRange (const juce::String& text, double& startSeconds, double& endSeconds)
    {
        const auto trimmed = text.trim();

        if (trimmed.isEmpty())
            return false;

        const auto colon = trimmed.indexOfChar (':');

        if (colon <= 0 || colon >= trimmed.length() - 1)
            return false;

        double start = 0.0;
        double end = 0.0;

        if (! parseSeconds (trimmed.substring (0, colon), start)
            || ! parseSeconds (trimmed.substring (colon + 1), end))
            return false;

        if (! (end > start))
            return false;

        startSeconds = start;
        endSeconds = end;
        return true;
    }

    /** `1,2,7` -> the 1-based track numbers in the order written (duplicates dropped). */
    inline bool parseTrackList (const juce::String& text, std::vector<int>& out)
    {
        out.clear();

        const auto trimmed = text.trim();

        if (trimmed.isEmpty())
            return false;

        juce::StringArray tokens;
        tokens.addTokens (trimmed, ",", "");
        tokens.trim();

        if (tokens.isEmpty())
            return false;

        for (auto& token : tokens)
        {
            if (token.isEmpty() || ! token.containsOnly ("0123456789"))
                return false;

            const auto number = token.getIntValue();

            if (number <= 0)
                return false;

            if (std::find (out.begin(), out.end(), number) == out.end())
                out.push_back (number);
        }

        return ! out.empty();
    }

    /** Maps 1-based `--tracks` numbers to 0-based engine audio-track indices
        (FR-MST-3). The cue-mix RETURN tracks are always added so a send from a
        selected track still reaches its return (the unselected source tracks are
        not rendered). Order: the selected tracks in CLI order, then the extra
        return tracks; duplicates collapsed. A number outside `1..numAudioTracks`
        is a usage error (`error` carries `track N does not exist (1..M)`), and no
        indices are returned. Empty `trackNumbers` is "no selection" (false, no
        error). Pure: no Edit, no engine. */
    inline bool mapTrackSelection (const std::vector<int>& trackNumbers, int numAudioTracks,
                                   const std::vector<int>& returnTrackIndices,
                                   std::vector<int>& engineIndices, juce::String& error)
    {
        engineIndices.clear();
        error.clear();

        if (trackNumbers.empty())
            return false;

        const auto trackCount = juce::jmax (0, numAudioTracks);

        for (auto number : trackNumbers)
        {
            if (number <= 0 || number > trackCount)
            {
                error = "track " + juce::String (number) + " does not exist (1.."
                        + juce::String (trackCount) + ")";
                engineIndices.clear();
                return false;
            }

            const auto index = number - 1;

            if (std::find (engineIndices.begin(), engineIndices.end(), index)
                == engineIndices.end())
                engineIndices.push_back (index);
        }

        for (auto returnIndex : returnTrackIndices)
        {
            if (returnIndex < 0 || returnIndex >= trackCount)
                continue;

            if (std::find (engineIndices.begin(), engineIndices.end(), returnIndex)
                == engineIndices.end())
                engineIndices.push_back (returnIndex);
        }

        return ! engineIndices.empty();
    }

    /** One region as the selector sees it. */
    struct RegionRef
    {
        juce::String label;
        double startSeconds = 0.0;
        double endSeconds = -1.0;
    };

    /** 0-based index of the region `selector` names, or -1. A pure integer selects by
     *  1-based position (in time order); anything else is matched against the label
     *  (trimmed, exact). An out-of-range number is NOT a label match. */
    inline int resolveRegion (const std::vector<RegionRef>& regions, const juce::String& selector)
    {
        const auto wanted = selector.trim();

        if (wanted.isEmpty())
            return -1;

        if (wanted.containsOnly ("0123456789"))
        {
            const auto index = wanted.getIntValue();

            return index >= 1 && index <= (int) regions.size() ? index - 1 : -1;
        }

        for (int i = 0; i < (int) regions.size(); ++i)
            if (regions[(size_t) i].label.trim() == wanted)
                return i;

        return -1;
    }
}
