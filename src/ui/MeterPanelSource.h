// raw-radio-studio — which bus the right-hand meter panel shows (Epic 9, R2-A3).
//
// Pure decision, no GUI: recording/monitoring means the live inputs, playback
// means the master bus, and with neither the panel collapses instead of drawing
// fake levels. Unit-tested without a display.

#pragma once

#include <algorithm>

namespace rrs::meterpanel
{
    enum class Source
    {
        collapsed,  ///< Idle and silent: a narrow strip, no bars.
        input,      ///< Live inputs (record / monitor).
        master      ///< Playback: the master bus (L/R).
    };

    /** @param recording   the transport is recording
        @param monitoring  the input monitor is enabled
        @param playing     the transport is playing
        @param inputPeak   loudest live input (linear, 0 = silent)
        @param masterPeak  loudest master sample (linear, 0 = silent) */
    inline Source decide (bool recording, bool monitoring, bool playing,
                          float inputPeak, float masterPeak) noexcept
    {
        if (recording || monitoring)
            return Source::input;

        if (playing)
            return Source::master;

        // Nothing is running: only show a bus that is actually producing signal
        // (e.g. monitoring was switched off while audio still flows).
        constexpr float silent = 1.0e-4f;

        if (inputPeak > silent || masterPeak > silent)
            return inputPeak >= masterPeak ? Source::input : Source::master;

        return Source::collapsed;
    }

    inline bool isCollapsed (Source source) noexcept { return source == Source::collapsed; }

    inline const char* labelFor (Source source) noexcept
    {
        switch (source)
        {
            case Source::input:  return "IN";
            case Source::master: return "MASTER";
            case Source::collapsed:
            default:             return "";
        }
    }
}
