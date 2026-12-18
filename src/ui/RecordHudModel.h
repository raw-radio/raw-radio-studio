// raw-radio-studio — the LIVE recording HUD model (Epic 9, R2-A safety).
//
// A concert take runs for up to an hour with the engineer looking at the window, so
// the take's health must be visible at a glance: how long it has been rolling, how
// many channels it is writing, whether the stream has gaps (xrun) and how much disk
// is left. Until now `ConcertRecorder` tracked all of it (`getXrunCount()`,
// `wasDeviceLost()`, `wasInterrupted()`, `getFirstFrameTimeMs()`) and the UI showed
// nothing.
//
// Everything here is PURE (juce_core only, no GUI): the formatting of the status
// line, the "is there room for N more minutes" decision and the "show the device-lost
// alert exactly once" rule are unit-tested; the panel only reads the recorder on the
// message thread and paints the string.

#pragma once

#include <juce_core/juce_core.h>

#include "ui/UiText.h"

namespace rrs::recordhud
{
    /** The cm recording contract: 24-bit mono WAV per channel at 48 kHz (DATA-06). */
    inline constexpr int recordBytesPerSample = 3;
    inline constexpr int recordSampleRate = 48000;

    /** Snapshot of one take, read from `Session::getConcertRecorder()` on the message
        thread (never from the audio callback). */
    struct State
    {
        /** The recorder is still writing. */
        bool active = false;
        /** The audio device disappeared; the take was finalized `degraded`. */
        bool deviceLost = false;
        /** The engine unlinked a take file mid-take (audio kept through the twin). */
        bool interrupted = false;
        /** Wall-clock time since the first recorded frame (0 = nothing recorded yet). */
        juce::int64 elapsedMs = 0;
        /** Channels in the session plan (the recorder refuses a shortfall). */
        int channels = 0;
        /** Stream gaps the recorder reported (`ConcertRecorder::getXrunCount()`). */
        int xruns = 0;
        /** Free space on the session volume; -1 when unknown (not probed yet). */
        juce::int64 freeBytes = -1;
    };

    /** `MM:SS`, or `H:MM:SS` past an hour. Negative/zero renders as `0:00`. */
    inline juce::String formatElapsed (juce::int64 ms) noexcept
    {
        const auto total = juce::jmax ((juce::int64) 0, ms) / 1000;
        const auto hours = total / 3600;
        const auto minutes = (total % 3600) / 60;
        const auto seconds = total % 60;

        auto two = [] (juce::int64 value) { return juce::String (value).paddedLeft ('0', 2); };

        if (hours > 0)
            return juce::String (hours) + ":" + two (minutes) + ":" + two (seconds);

        return juce::String (minutes) + ":" + two (seconds);
    }

    /** `42.1 GB` / `512 MB` / `?` when unknown. Binary units (GiB shown as GB, the way
        the disk panels of the OS report free space). */
    inline juce::String formatBytes (juce::int64 bytes) noexcept
    {
        if (bytes < 0)
            return "?";

        constexpr double gb = 1024.0 * 1024.0 * 1024.0;
        constexpr double mb = 1024.0 * 1024.0;

        if ((double) bytes >= gb)
            return juce::String ((double) bytes / gb, 1) + " GB";

        if ((double) bytes >= mb)
            return juce::String ((double) bytes / mb, 0) + " MB";

        return "<1 MB";
    }

    /** Bytes one minute of the take needs (all session channels, 24-bit / 48 kHz). */
    inline juce::int64 recordBytesPerMinute (int channels) noexcept
    {
        const auto count = juce::jmax (0, channels);
        return (juce::int64) count * recordSampleRate * recordBytesPerSample * 60;
    }

    /** Free space ESTIMATED from the bytes written since the last real probe (Major-2: a
        running take must not call `statvfs` from the message thread — on a network share it
        stalls the UI and used to feed the recorder's wall-clock xrun heuristic).

        `freeAtProbe` is the last measured value, `framesAtProbe` the recorder's take frames
        at that moment (`ConcertRecorder::getTakeFrames()`, an RT-safe counter), `framesNow`
        the current value. One frame per channel is 3 bytes (24-bit). Unknown (-1) stays
        unknown; the estimate never goes negative. */
    inline juce::int64 estimateFreeBytes (juce::int64 freeAtProbe, juce::int64 framesAtProbe,
                                          juce::int64 framesNow, int channels) noexcept
    {
        if (freeAtProbe < 0)
            return -1;

        const auto bytesPerFrame = (juce::int64) juce::jmax (0, channels) * recordBytesPerSample;
        const auto written = juce::jmax ((juce::int64) 0, framesNow - juce::jmax ((juce::int64) 0, framesAtProbe))
                           * bytesPerFrame;

        return juce::jmax ((juce::int64) 0, freeAtProbe - written);
    }

    /** True when `freeBytes` covers `minutes` more of this take with 10 % head-room.
        UNKNOWN free space (-1) returns true: the HUD warns about a real shortage, never
        about a value it could not read (a share that refuses `getBytesFreeOnVolume`). */
    inline bool hasRoomForMinutes (juce::int64 freeBytes, int channels, double minutes) noexcept
    {
        if (freeBytes < 0)
            return true;

        if (channels <= 0 || minutes <= 0.0)
            return true;

        const auto needed = (double) recordBytesPerMinute (channels) * minutes * 1.1;
        return (double) freeBytes >= needed;
    }

    /** ONE ASCII status line, e.g.
        `REC 00:12:34 | 18 ch | xrun 0 | free 42.1 GB`
        or, after a loss, `REC DEVICE LOST 00:12:34 | 18 ch | xrun 0 | free 42.1 GB`.
        A take with less than five minutes of disk gets ` | LOW DISK`. */
    inline juce::String formatHud (const State& state)
    {
        juce::String head (tr (TextKey::RecordHud_Active));

        if (! state.active)
            head = state.deviceLost ? tr (TextKey::RecordHud_DeviceLostHead)
                                    : (state.interrupted ? tr (TextKey::RecordHud_InterruptedHead)
                                                         : tr (TextKey::RecordHud_DoneHead));

        auto line = tr (TextKey::RecordHud_Line,
                        { { "head", head },
                          { "time", formatElapsed (state.elapsedMs) },
                          { "ch", juce::String (juce::jmax (0, state.channels)) },
                          { "xruns", juce::String (juce::jmax (0, state.xruns)) },
                          { "free", formatBytes (state.freeBytes) } });

        if (! hasRoomForMinutes (state.freeBytes, state.channels, 5.0))
            line << tr (TextKey::RecordHud_LowDiskSuffix);

        if (state.active && state.interrupted)
            line << tr (TextKey::RecordHud_InterruptedSuffix);

        return line;
    }

    /** The device-lost alert is shown ONCE per take (a lost device keeps reporting
        itself, and a modal dialog per second would be unusable). */
    inline bool shouldShowDeviceLostAlert (bool deviceLost, bool alertAlreadyShown) noexcept
    {
        return deviceLost && ! alertAlreadyShown;
    }

    /** The alert body: what happened, that nothing was silently discarded, what to do. */
    inline juce::String deviceLostAlertText (const State& state)
    {
        auto text = tr (TextKey::RecordHud_LostBodyHead);

        if (state.elapsedMs > 0)
            text << tr (TextKey::RecordHud_LostElapsed,
                        { { "time", formatElapsed (state.elapsedMs) },
                          { "channels", juce::String (juce::jmax (0, state.channels)) } });

        text << tr (TextKey::RecordHud_LostBodyTail);
        return text;
    }
}
