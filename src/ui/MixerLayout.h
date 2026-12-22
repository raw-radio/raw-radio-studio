// raw-radio-studio — pure mixer-strip geometry (owner request / BUG A).
//
// The channel-strip vertical layout is split out here (like FaderTaper.h and
// MeterBallistics.h) so it is unit-testable without a Session or an engine.
//
// BUG A: the level readout was drawn at the top of the fader travel, so the
// thumb covered it when the fader was raised to the top. The strip now reserves
// a *dedicated* readout row ABOVE the travel: `splitLevelAndFader()` hands the
// readout its own band and the travel starts strictly below it, so the thumb —
// even at position 1.0 — can never reach the text.
//
// JUCE-GUI-free apart from `juce::Rectangle`/`jlimit`; never touched from the
// audio callback.

#pragma once

#include <juce_graphics/juce_graphics.h>

namespace rrs::mixer_layout
{
    /** Height of the level-readout row reserved above every strip's fader
        travel. Enough for the 10 pt mono readout plus vertical padding. */
    inline constexpr int levelReadoutHeight = 14;

    /** Vertical end inset (px) at the top and bottom of a fader's travel, so a
        full-travel thumb stays inside the strip. The single source of truth for
        drawing, hit-testing and dragging. */
    inline constexpr float faderEndInset = 4.0f;

    /** Splits the strip column left between the control rows (bottom) and the
        top of the strip into the level-readout row (top) and the fader travel
        (the rest, strictly below the readout).

        `inner` is passed by value; `levelRow` and `faderTravel` are outputs.
        The readout is intentionally reserved first so the travel can never
        extend up into it (BUG A). */
    inline void splitLevelAndFader (juce::Rectangle<int> inner,
                                    juce::Rectangle<int>& levelRow,
                                    juce::Rectangle<int>& faderTravel) noexcept
    {
        levelRow = inner.removeFromTop (levelReadoutHeight);
        faderTravel = inner;
    }

    /** P4-1: the master loudness read-out block (FR-MST-1) has five compact
        rows — LUFS-I, LUFS-S, LUFS-M, TP, LRA — at the 8 pt mono read-out.
        45 px = 5 × 9 px; the master fader travel still keeps its usable height
        at the 220 px mixer panel (`preferredHeight`). */
    inline constexpr int masterMeterRowCount = 5;
    inline constexpr int masterMeterRowHeight = 9;
    inline constexpr int masterMeterBlockHeight = masterMeterRowCount * masterMeterRowHeight;

    /** Row height inside `blockHeight`: 9 px for the 45 px block, never below
        the 8 px legibility floor. Shared by the master strip painter and tests. */
    inline int masterMeterLineHeight (int blockHeight) noexcept
    {
        return juce::jmax (8, blockHeight / masterMeterRowCount);
    }

    /** Top and bottom Y of a fader's *travel* (the thumb centre's limits). */
    inline void faderTravelExtents (juce::Rectangle<int> fader,
                                    float& top, float& bottom) noexcept
    {
        top    = (float) fader.getY() + faderEndInset;
        bottom = (float) fader.getBottom() - faderEndInset;
    }

    /** Thumb centre Y for a taper position `t` (0 = bottom of travel, 1 = top)
        inside a fader area, using the strip's end inset. Shared by drawing and
        hit-testing so the two can never disagree. */
    inline float faderThumbY (juce::Rectangle<int> fader, float t) noexcept
    {
        float top = 0.0f, bottom = 0.0f;
        faderTravelExtents (fader, top, bottom);
        t = juce::jlimit (0.0f, 1.0f, t);
        return bottom - t * (bottom - top);
    }

    /** Inverse of `faderThumbY()`: the taper position (0..1) for a pointer at
        `y` in a fader area. Used by dragging so it can never diverge from the
        drawn thumb. */
    inline float faderPosAtY (juce::Rectangle<int> fader, float y) noexcept
    {
        float top = 0.0f, bottom = 0.0f;
        faderTravelExtents (fader, top, bottom);
        return juce::jlimit (0.0f, 1.0f, (bottom - y) / juce::jmax (1.0f, bottom - top));
    }

    /** P2-2d: throttles the `Auto_PassRecorded` status so one pass end never shows
        it twice (drag release + transport stop / wheel flush within the window). */
    inline constexpr juce::int64 passRecordedStatusIntervalMs = 300;

    inline bool shouldReportPassRecorded (juce::int64 lastShownMs,
                                          juce::int64 nowMs) noexcept
    {
        return lastShownMs <= 0 || nowMs - lastShownMs >= passRecordedStatusIntervalMs;
    }

    // --- P2-1d: track FX row with the AUTO/WR automation badge -------------------
    //
    // The badge sits LEFT of the existing `B` (bypass) and `FX` chips in the 14 px
    // fxRow. P2-2d: the smallest usable badge is 24 px (16-23 px half-badges are
    // never drawn); the badge is hidden on strips narrower than 54 px (24 + 2 + 12 +
    // 2 + 14). B >= 12 / FX >= 14 keep their minimums. Compact strip: empty rect =
    // not drawn/clicked. The caller applies `.reduced(1,1)` to the returned
    // rectangles for both paint and hit-testing, so the click zones match what is
    // drawn.
    inline constexpr int fxRowHeight = 14;
    inline constexpr int fxRowGap = 2;
    inline constexpr int autoBadgeMinWidth = 24;
    inline constexpr int autoBadgePreferredMinWidth = 24;
    inline constexpr int autoBadgeMaxWidth = 34;
    inline constexpr int bypassMinWidth = 12;
    inline constexpr int fxMinWidth = 14;
    // The AUTOMATION badge reserves 24 badge + 2 gap + B-min 12 + 2 gap + FX-min 14
    // = 54 px; strips narrower than that hide the badge (B/FX keep their minimums).
    inline constexpr int autoBadgeMinStripWidth = autoBadgeMinWidth + fxRowGap + bypassMinWidth
                                                  + fxRowGap + fxMinWidth;

    struct TrackFxRowLayout
    {
        juce::Rectangle<int> autoBadge;   ///< empty when the strip is too narrow
        juce::Rectangle<int> bypass;
        juce::Rectangle<int> fx;
        int autoWidth = 0;      ///< allocated width before the 1 px inset (0 = hidden)
        int bypassWidth = 0;
        int fxWidth = 0;
    };

    inline TrackFxRowLayout layoutTrackFxRow (juce::Rectangle<int> row) noexcept
    {
        TrackFxRowLayout out;
        auto remaining = row;

        int autoWidth = 0;

        if (remaining.getWidth() >= autoBadgeMinStripWidth)
        {
            autoWidth = juce::jlimit (autoBadgePreferredMinWidth, autoBadgeMaxWidth,
                                      remaining.getWidth() / 3);
            const int reserve = fxRowGap + bypassMinWidth + fxRowGap + fxMinWidth;
            autoWidth = juce::jmin (autoWidth, remaining.getWidth() - reserve);
        }

        if (autoWidth >= autoBadgeMinWidth)
        {
            out.autoWidth = autoWidth;
            out.autoBadge = remaining.removeFromLeft (autoWidth).reduced (1, 1);
            remaining.removeFromLeft (fxRowGap);
        }
        else
        {
            autoWidth = 0;
        }

        const int bypassDesired = juce::jlimit (bypassMinWidth, 18, remaining.getWidth() / 3);
        const int bypassWidth = juce::jmin (
            bypassDesired, juce::jmax (0, remaining.getWidth() - fxRowGap - fxMinWidth));
        out.bypassWidth = bypassWidth;
        out.bypass = remaining.removeFromRight (bypassWidth).reduced (1, 1);
        remaining.removeFromRight (fxRowGap);
        out.fxWidth = remaining.getWidth();
        out.fx = remaining.reduced (1, 1);
        return out;
    }
}
