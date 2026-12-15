// raw-radio-studio — region mix scene helpers (pure, header-only).
//
// A region mix scene is a (partial or full) MixRecipe document attached to a
// marked region. The Edit is the source of truth (property `rrsMixScenes` on the
// Edit state tree, D33); a human-readable copy lives at
// `<studio>/mix/regions/<markerId>.json`. `notes.json` is not involved.
//
// Region labels often carry a human "group" prefix — songs recorded in one take
// are labelled like `Song A - Intro`, `Song A - Verse`, `Song A - Solo`. The
// group key used by "Paste scene to same group" is the trimmed prefix before the
// FIRST `" - "` or `" — "` separator. A label with no separator has NO group
// key (an empty string) so regions without a group convention are never lumped
// together by accident.

#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace rrs::mixscene
{
    /** Group prefix of a region label: the trimmed text before the first
        `" - "` or `" — "` separator, or an empty string when there is no
        separator (or the prefix is empty). Pure and unit-tested. */
    inline juce::String regionGroupKey (const juce::String& label)
    {
        const auto trimmed = label.trim();
        const auto emDash = juce::String::charToString ((juce::juce_wchar) 0x2014);
        const auto emDashSeparator = juce::String (" ") + emDash + " ";

        int cut = trimmed.indexOf (" - ");
        const auto emDashIndex = trimmed.indexOf (emDashSeparator);

        if (emDashIndex >= 0 && (cut < 0 || emDashIndex < cut))
            cut = emDashIndex;

        if (cut < 0)
            return {};

        return trimmed.substring (0, cut).trim();
    }
}

namespace rrs::mixscene
{
    /** One marked region as the playhead lookup sees it. */
    struct RegionWindow
    {
        int markerId = 0;
        double startSeconds = 0.0;
        double endSeconds = 0.0;
    };

    /** The region that COVERS `timeSeconds` (`start <= t < end`), or 0 when the
        playhead sits in a gap / outside every region. Half-open on purpose: two
        touching regions switch at the boundary (the later one wins), and a point
        exactly on a region's end belongs to whatever starts there. Pure. */
    inline int regionAt (const std::vector<RegionWindow>& regions, double timeSeconds)
    {
        for (auto& region : regions)
            if (timeSeconds >= region.startSeconds && timeSeconds < region.endSeconds)
                return region.markerId;

        return 0;
    }
}
