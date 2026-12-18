// raw-radio-studio — which bus the right-hand meter panel shows (Epic 9, R2-A3).
//
// Pure decision, no GUI: recording/monitoring means the live inputs, playback
// means the master bus, and with neither the panel collapses instead of drawing
// fake levels. Unit-tested without a display.

#pragma once

#include <algorithm>
#include <vector>

#include "studio/InputMapping.h"
#include "ui/UiText.h"

namespace rrs::meterpanel
{
    enum class Source
    {
        input,      ///< Live inputs (record / monitor).
        master      ///< Playback: the master bus (L/R).
    };

    /** Panel width for a manual collapse state. The width NEVER depends on the
        transport: only the user's toggle changes it (the layout must not jump). */
    inline int widthFor (bool collapsed) noexcept
    {
        return collapsed ? 22 : 180;
    }

    /** @param recording   the transport is recording
        @param monitoring  the input monitor is enabled
        @param playing     the transport is playing
        @param inputPeak   loudest live input (linear, 0 = silent)
        @param masterPeak  loudest master sample (linear, 0 = silent)

        The panel is never hidden automatically: when nothing runs it keeps
        showing the idle (zero) meters of a sensible bus. */
    inline Source decide (bool recording, bool monitoring, bool playing,
                          float inputPeak, float masterPeak) noexcept
    {
        if (recording || monitoring)
            return Source::input;

        if (playing)
            return Source::master;

        // Idle: pick the bus that still carries signal (fade-out tails), otherwise
        // the inputs — the default, and what the owner expects to sit at zero.
        constexpr float silent = 1.0e-4f;

        if (masterPeak > silent && masterPeak > inputPeak)
            return Source::master;

        return Source::input;
    }

    inline juce::String labelFor (Source source)
    {
        return source == Source::master ? tr (TextKey::Meter_LabelMaster) : juce::String ("IN");
    }

    /** 0-based device slots for a list of 1-based hardware inputs, dropping any
        out of range. This is what makes the IN meters read slot `hardwareInput-1`
        (inputs 14/15/16 -> 13/14/15) instead of hard-coded 0/1. Pure/unit-tested. */
    inline std::vector<int> inputSlotsForHardware (const std::vector<int>& hardwareInputs,
                                                   int maxChannels)
    {
        std::vector<int> slots;
        slots.reserve (hardwareInputs.size());

        for (int hardware : hardwareInputs)
            if (hardware > 0 && hardware <= maxChannels)
                slots.push_back (hardware - 1);

        return slots;
    }

    //==========================================================================
    // Compact top-bar INPUT meter: which track's input to show.
    //
    // Rule (owner): the ARMED track; if none is armed, the SELECTED track; if
    // neither yields a live input, "no input". Mono -> 1 bar, Stereo/Multi -> 2.

    inline constexpr int compactMeterWidth = 236;
    inline constexpr int compactMeterHeight = 30;

    struct TrackInputInfo
    {
        bool isInput = false;
        bool armed = false;
        int firstChannel = -1;   ///< 0-based, -1 = no channel
        int numChannels = 0;
        InputLayout layout = InputLayout::None;
    };

    struct InputSourceInfo
    {
        bool available = false;
        int trackIndex = -1;
        int firstChannel = -1;   ///< 0-based
        int barCount = 0;        ///< 1 (mono) or 2 (stereo/multi)
        bool stereo = false;
    };

    inline InputSourceInfo resolveInputSource (const std::vector<TrackInputInfo>& tracks,
                                               int selectedTrack, int maxChannels)
    {
        InputSourceInfo info;
        const int count = (int) tracks.size();

        auto usable = [&] (int index)
        {
            return index >= 0 && index < count && tracks[(size_t) index].isInput
                && tracks[(size_t) index].firstChannel >= 0
                && tracks[(size_t) index].firstChannel < juce::jmax (1, maxChannels);
        };

        int chosen = -1;

        // 1) the SELECTED track if it is armed and usable;
        if (usable (selectedTrack) && tracks[(size_t) selectedTrack].armed)
            chosen = selectedTrack;

        // 2) otherwise the first armed usable input track;
        if (chosen < 0)
            for (int i = 0; i < count; ++i)
                if (usable (i) && tracks[(size_t) i].armed)
                {
                    chosen = i;
                    break;
                }

        // 3) otherwise the selected track if it is a usable input track.
        if (chosen < 0 && usable (selectedTrack))
            chosen = selectedTrack;

        if (chosen < 0)
            return info;

        const auto& t = tracks[(size_t) chosen];
        info.available = true;
        info.trackIndex = chosen;
        info.firstChannel = t.firstChannel;
        info.stereo = t.layout != InputLayout::Mono && t.numChannels > 1;
        info.barCount = info.stereo ? 2 : 1;
        return info;
    }

    /** Compact caption, ASCII only: "IN 14 mono", "IN 15/16 stereo", or "IN -".

        The app's mono font has no U+00B7 / U+2014 glyphs, so the old separator and
        dash rendered as a garbage box in the top-bar meter. Unicode ESCAPES also
        hid from tools/check_ui_ascii.py (it only looked at raw bytes), which is why
        the guard stayed green — that hole is closed now too. Keep this ASCII. */
    inline juce::String inputSourceCaption (const InputSourceInfo& info)
    {
        if (! info.available || info.firstChannel < 0)
            return juce::String ("IN -");

        const auto first = info.firstChannel + 1;

        if (info.barCount > 1)
            return tr (TextKey::Meter_CaptionStereo,
                       { { "a", juce::String (first) }, { "b", juce::String (first + 1) } });

        return tr (TextKey::Meter_CaptionMono, { { "n", juce::String (first) } });
    }
}
