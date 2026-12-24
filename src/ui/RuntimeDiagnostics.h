// raw-radio-studio — runtime diagnostics model (Epic 8 phase 3a, pure).
//
// The status line (UX spec §6, 28 px) carries a triad:
//
//   LAT 12.3 ms | XRUN 0 | CPU 23%
//
// Everything that DECIDES what the triad says lives here, header-only and
// juce_core only (no GUI, no Tracktion Engine), so it can be unit-tested
// without a device or a timer:
//
//   * latency: the round-trip latency from the audio engine, or "--" when no
//     device is open (offline — never a fake 0 ms);
//   * CPU:    the Tracktion device-manager load (`getCpuUsage()`, a 0..1
//     fraction) scaled to percent; ok < 70, warn 70..90, overload > 90;
//   * XRUN:   the stream-gap counter. The model ACCEPTS an external total
//     (`xrunTotal` + `xrunAvailable`) and keeps a 2 s activity window: the
//     counter increments while gaps keep arriving and expires to ok after 2 s
//     without one (spec §6.2: "после 2 с без xrun — снова success").
//     When the engine does not expose a gap counter (`xrunAvailable=false`)
//     the value is "--" (unavailable), NEVER a fake 0.
//
// The tracktion::DeviceManager does not wrap `juce::AudioIODevice::getXRunCount()`
// and the owner decision (EPIC8_GAPS.md, 2026-12-24) is "no Tracktion patch":
// the app reports XRUN as unavailable today; the model already carries the
// total + availability so a future source is a one-line feed.
//
// The status-strip geometry (zone widths, the 28 px row, the compact input
// meter cell layout) is pure arithmetic here too — the MainComponent paint
// only turns the ints into juce::Rectangle boxes.

#pragma once

#include <juce_core/juce_core.h>

#include "ui/UiText.h"

#include <cmath>

namespace rrs::diagnostics
{
    //==========================================================================
    // Thresholds (UX spec §6.2).
    inline constexpr float cpuWarnPercent = 70.0f;
    inline constexpr float cpuOverloadPercent = 90.0f;
    /** The XRUN activity window: after 2 s without a new gap the indicator
        returns to ok (spec §6.2: "после 2 с без xrun — снова success"). */
    inline constexpr juce::int64 xrunWindowMs = 2000;
    /** >= 10 gaps in the window is an overload (error + blinking text). */
    inline constexpr int xrunOverloadCount = 10;
    /** Display cap so a huge counter delta can never overflow the format. */
    inline constexpr int xrunCountCap = 9999;

    enum class Level
    {
        ok,
        warn,
        overload,
        offline,      ///< no audio device is open
        unavailable   ///< the metric has no source on this platform
    };

    /** Raw reading of one audio engine (read on the message thread only). */
    struct Snapshot
    {
        bool deviceOpen = false;
        double latencyMs = 0.0;
        float cpuPercent = 0.0f;
        int xrunTotal = 0;
        bool xrunAvailable = false;
    };

    /** The state the status line shows. */
    struct State
    {
        bool deviceOpen = false;
        double latencyMs = 0.0;
        float cpuPercent = 0.0f;
        int xrunCount = 0;            ///< gaps in the active 2 s window
        bool xrunAvailable = false;
    };

    /** Tracktion's `getCpuUsage()` is a 0..1 proportion; the status line shows
        percent. Negative / non-finite values become 0 (never an overload). */
    inline float cpuPercentFromFraction (double fraction) noexcept
    {
        if (! std::isfinite (fraction) || fraction <= 0.0)
            return 0.0f;

        return (float) (fraction * 100.0);
    }

    inline float sanitiseCpuPercent (float percent) noexcept
    {
        if (! std::isfinite (percent) || percent < 0.0f)
            return 0.0f;

        return percent;
    }

    inline Level cpuLevel (bool deviceOpen, float cpuPercent) noexcept
    {
        if (! deviceOpen)
            return Level::offline;

        const auto pct = sanitiseCpuPercent (cpuPercent);

        if (pct > cpuOverloadPercent)
            return Level::overload;

        if (pct >= cpuWarnPercent)
            return Level::warn;

        return Level::ok;
    }

    inline Level xrunLevel (bool deviceOpen, bool xrunAvailable, int count) noexcept
    {
        if (! deviceOpen)
            return Level::offline;

        if (! xrunAvailable)
            return Level::unavailable;

        if (count >= xrunOverloadCount)
            return Level::overload;

        if (count > 0)
            return Level::warn;

        return Level::ok;
    }

    inline Level cpuLevel (const State& state) noexcept
    {
        return cpuLevel (state.deviceOpen, state.cpuPercent);
    }

    inline Level xrunLevel (const State& state) noexcept
    {
        return xrunLevel (state.deviceOpen, state.xrunAvailable, state.xrunCount);
    }

    /** Overload text blinks at 1 Hz, 50 % duty (spec §6.2). Pure so the paint
        path never reads a timer for it. */
    inline bool blinkVisible (juce::int64 nowMs) noexcept
    {
        const auto phase = ((nowMs % 1000) + 1000) % 1000;
        return phase < 500;
    }

    /** Tracks the XRUN total over time (message-thread only, explicit clock —
        no real timers, so the 2 s window is unit-tested deterministically).

        Rules:
          * not open / no source -> offline/unavailable, window cleared;
          * the FIRST reading after a source appears (or re-appears) is the
            baseline and never counts as a gap;
          * a decreasing total (device restart) resets the baseline only;
          * each increase adds its delta to the active window and stamps the
            event; once `nowMs - lastEventMs >= xrunWindowMs` with no new gap
            the window count returns to 0 (ok). */
    class Tracker
    {
    public:
        void reset() noexcept
        {
            current = {};
            haveBaseline = false;
            lastTotal = 0;
            lastEventMs = -1;
        }

        void update (juce::int64 nowMs, const Snapshot& snapshot) noexcept
        {
            current.deviceOpen = snapshot.deviceOpen;
            current.latencyMs = snapshot.deviceOpen ? juce::jmax (0.0, snapshot.latencyMs) : 0.0;
            current.cpuPercent = snapshot.deviceOpen ? sanitiseCpuPercent (snapshot.cpuPercent) : 0.0f;
            current.xrunAvailable = snapshot.deviceOpen && snapshot.xrunAvailable;

            if (! current.xrunAvailable)
            {
                current.xrunCount = 0;
                haveBaseline = false;
                lastTotal = 0;
                lastEventMs = -1;
                return;
            }

            if (current.xrunCount > 0 && lastEventMs >= 0
                && nowMs - lastEventMs >= xrunWindowMs)
                current.xrunCount = 0;

            const int total = juce::jmax (0, snapshot.xrunTotal);

            if (! haveBaseline)
            {
                haveBaseline = true;
                lastTotal = total;
                return;
            }

            if (total < lastTotal)
            {
                // Counter reset (device rebuild): start a new baseline.
                lastTotal = total;
                return;
            }

            if (total > lastTotal)
            {
                const int delta = total - lastTotal;
                lastTotal = total;
                current.xrunCount = juce::jmin (xrunCountCap, current.xrunCount + delta);
                lastEventMs = nowMs;
            }
        }

        const State& state() const noexcept { return current; }

    private:
        State current;
        bool haveBaseline = false;
        int lastTotal = 0;
        juce::int64 lastEventMs = -1;
    };

    //==========================================================================
    // Formatting (catalog keys: Diag_Latency / Diag_Xrun / Diag_Cpu /
    // Diag_Separator / Diag_ValueUnavailable).

    inline juce::String unavailableValue()
    {
        return tr (TextKey::Diag_ValueUnavailable);
    }

    inline juce::String formatLatencyValue (const State& state)
    {
        if (! state.deviceOpen)
            return unavailableValue();

        return juce::String (juce::jmax (0.0, state.latencyMs), 1) + " ms";
    }

    inline juce::String formatCpuValue (const State& state)
    {
        if (! state.deviceOpen)
            return unavailableValue();

        return juce::String (juce::roundToInt (sanitiseCpuPercent (state.cpuPercent))) + "%";
    }

    inline juce::String formatXrunValue (const State& state)
    {
        if (! state.deviceOpen || ! state.xrunAvailable)
            return unavailableValue();

        return juce::String (juce::jmax (0, state.xrunCount));
    }

    inline juce::String latencySegment (const State& state)
    {
        return tr (TextKey::Diag_Latency, { { "value", formatLatencyValue (state) } });
    }

    inline juce::String xrunSegment (const State& state)
    {
        return tr (TextKey::Diag_Xrun, { { "value", formatXrunValue (state) } });
    }

    inline juce::String cpuSegment (const State& state)
    {
        return tr (TextKey::Diag_Cpu, { { "value", formatCpuValue (state) } });
    }

    inline juce::String triadSeparator()
    {
        return tr (TextKey::Diag_Separator);
    }

    inline juce::String formatTriad (const State& state)
    {
        return latencySegment (state) + triadSeparator() + xrunSegment (state)
               + triadSeparator() + cpuSegment (state);
    }

    /** The widest plausible value set, used to reserve the triad zone ONCE so
        the status strip never re-flows when a digit changes. */
    inline State worstCaseState() noexcept
    {
        State state;
        state.deviceOpen = true;
        state.latencyMs = 999.9;
        state.cpuPercent = 100.0f;
        state.xrunCount = 999;
        state.xrunAvailable = true;
        return state;
    }
}

namespace rrs::status_strip
{
    //==========================================================================
    // Status-strip geometry (UX spec §6.5).
    inline constexpr int height = 28;

    /** Vertically adjacent rows of the bottom stack (unchanged RecordHud row). */
    inline constexpr int recordHudHeight = 18;
    inline constexpr int recordHudGap = 2;
    inline constexpr int statusToActionGap = 4;

    /** Zone separators: 1 px border, inset vertically by 8, 8 px on both sides. */
    inline constexpr int zoneGap = 8;
    inline constexpr int dividerWidth = 1;
    inline constexpr int dividerInsetY = 8;

    /** The message always keeps at least this much width; a zone that does not
        fit is dropped from the right (meter first, then the triad). */
    inline constexpr int minMessageWidth = 140;

    struct Metrics
    {
        int messageWidth = 0;
        int triadWidth = 0;
        int meterWidth = 0;
        bool showTriad = false;
        bool showMeter = false;
    };

    /** Pure strip layout: takes the row width and the desired zone widths;
        reserves the meter from the right, then the triad, each preceded by a
        divider block (gap + 1 px + gap). The message takes the remainder. */
    inline Metrics layout (int rowWidth, int wantedTriadWidth, int wantedMeterWidth) noexcept
    {
        Metrics metrics;
        int remaining = juce::jmax (0, rowWidth);
        constexpr int dividerBlock = zoneGap + dividerWidth + zoneGap;

        const auto canFit = [&] (int wanted)
        {
            return wanted > 0 && remaining - dividerBlock - wanted >= minMessageWidth;
        };

        if (canFit (wantedMeterWidth))
        {
            metrics.showMeter = true;
            metrics.meterWidth = wantedMeterWidth;
            remaining -= dividerBlock + wantedMeterWidth;
        }

        if (canFit (wantedTriadWidth))
        {
            metrics.showTriad = true;
            metrics.triadWidth = wantedTriadWidth;
            remaining -= dividerBlock + wantedTriadWidth;
        }

        metrics.messageWidth = remaining;
        return metrics;
    }

    //==========================================================================
    // Compact input meter in the status line (UX spec §6.3): only the ACTIVE
    // channels — one L/R pair (two 6x16 bars), one Mono bar, or one quiet bar
    // labelled "--" with no device open.
    namespace compact
    {
        inline constexpr int barWidth = 6;
        inline constexpr int barHeight = 16;
        inline constexpr int labelGap = 2;
        inline constexpr int channelLabelWidth = 10;
        inline constexpr int pairGap = 8;
        inline constexpr int monoLabelWidth = 24;
        inline constexpr int offlineLabelWidth = 16;

        enum class Mode
        {
            offline,
            mono,
            stereo
        };

        inline Mode modeFor (bool deviceOpen, int activeChannels) noexcept
        {
            if (! deviceOpen)
                return Mode::offline;

            return activeChannels <= 1 ? Mode::mono : Mode::stereo;
        }

        inline int widthFor (Mode mode) noexcept
        {
            switch (mode)
            {
                case Mode::stereo:  return 2 * (channelLabelWidth + labelGap + barWidth) + pairGap;
                case Mode::mono:    return monoLabelWidth + labelGap + barWidth;
                case Mode::offline:
                default:            return offlineLabelWidth + labelGap + barWidth;
            }
        }

        /** The width reserved in the strip (the widest mode), so the zones do
            not jump when the device opens or the channel count changes. */
        inline int reservedWidth() noexcept
        {
            return widthFor (Mode::stereo);
        }

        struct Box
        {
            int x = 0;
            int y = 0;
            int w = 0;
            int h = 0;
        };

        struct Layout
        {
            Mode mode = Mode::offline;
            int count = 1;
            int totalWidth = 0;
            Box labels[2];
            Box bars[2];
        };

        inline Layout layout (int x, int y, int width, int heightPx,
                              bool deviceOpen, int activeChannels) noexcept
        {
            Layout result;
            result.mode = modeFor (deviceOpen, activeChannels);
            result.count = result.mode == Mode::stereo ? 2 : 1;
            result.totalWidth = widthFor (result.mode);

            const int barH = juce::jmin (barHeight, juce::jmax (1, heightPx));
            const int barY = y + (heightPx - barH) / 2;
            const int startX = x + juce::jmax (0, (width - result.totalWidth) / 2);

            auto place = [&] (int index, int labelWidth, int cursor)
            {
                result.labels[index] = { cursor, y, labelWidth, heightPx };
                result.bars[index] = { cursor + labelWidth + labelGap, barY, barWidth, barH };
                return result.bars[index].x + barWidth;
            };

            if (result.mode == Mode::stereo)
            {
                const int afterFirst = place (0, channelLabelWidth, startX);
                place (1, channelLabelWidth, afterFirst + pairGap);
            }
            else if (result.mode == Mode::mono)
            {
                place (0, monoLabelWidth, startX);
            }
            else
            {
                place (0, offlineLabelWidth, startX);
            }

            return result;
        }
    }
}
