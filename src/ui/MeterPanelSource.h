// raw-radio-studio — which bus the right-hand meter panel shows (Epic 9, R2-A3).
//
// Pure decision, no GUI: recording/monitoring means the live inputs, playback
// means the master bus, and with neither the panel collapses instead of drawing
// fake levels. Unit-tested without a display.

#pragma once

#include <algorithm>
#include <vector>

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

    inline const char* labelFor (Source source) noexcept
    {
        return source == Source::master ? "MASTER" : "IN";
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
}
