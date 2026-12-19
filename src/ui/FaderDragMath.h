// raw-radio-studio — fine fader interaction maths (FR-MX-9).
//
// Pure, JUCE-GUI-free helpers shared by the mixer faders (track gain, master
// gain, record trim) and the Inputs/Tracks volume slider:
//
//   * WHEEL: one wheel notch = 0.1 dB. A notched wheel (`isSmooth == false`)
//     delivers a platform-dependent raw delta per detent (macOS ~0.039, Windows
//     ~0.23, Linux ~0.20), so each event counts as exactly ONE notch. A
//     trackpad (`isSmooth == true`) delivers many tiny deltas; they accumulate
//     in `WheelAccumulator` until a whole step is reached — small motions are
//     never lost (the remainder carries over), and the caller only sees whole
//     0.1 dB steps.
//   * DRAG: relative to the press point (anchor dB + deltaPixels * sensitivity),
//     0.1 dB per pixel and quantized to 0.1 dB, clamped to the taper's range.
//   * QUANTIZE: every value snaps to 0.1 dB; -infinity (the mute detent of the
//     level taper) survives untouched.
//
// The fader law itself (FR-MX-1) still lives in FaderTaper.h; nothing here
// changes the ranges or the S-curve of the record trim.

#pragma once

#include "FaderTaper.h"

#include <algorithm>
#include <cmath>

namespace rrs::faderdrag
{
    /** Wheel / quantization step: 0.1 dB. */
    inline constexpr float stepDb = 0.1f;

    /** Relative drag sensitivity: 0.1 dB per pixel (finer than the old ~0.4–0.6 dB/px). */
    inline constexpr float dragDbPerPixel = 0.1f;

    /** Smooth (trackpad) delta scaling: raw smooth delta * scale is accumulated
        against a 1.0 threshold. Calibrated so a normal swipe moves visibly while
        a slow drag still accumulates to the next 0.1 dB step. */
    inline constexpr float smoothWheelScale = 8.0f;

    /** True for the level taper's mute detent (-infinity dB). */
    inline bool isMuteDb (float db) noexcept
    {
        return std::isinf (db) && db < 0.0f;
    }

    /** Rounds to 0.1 dB; non-finite values (the mute detent) stay unchanged. */
    inline float quantizeDb (float db) noexcept
    {
        if (! std::isfinite (db))
            return db;

        return std::round (db * 10.0f) / 10.0f;
    }

    /** Clamps to the taper range and quantizes to 0.1 dB; the mute detent is kept. */
    inline float clampAndQuantize (const fader::Taper& taper, float db) noexcept
    {
        if (isMuteDb (db))
            return db;

        const auto clamped = std::clamp (db, taper.floorDb, taper.maxDb);
        return std::clamp (quantizeDb (clamped), taper.floorDb, taper.maxDb);
    }

    /** Rough equality on the 0.1 dB grid (also treats two mute detents as equal). */
    inline bool dbEqual (float a, float b) noexcept
    {
        if (isMuteDb (a) || isMuteDb (b))
            return isMuteDb (a) && isMuteDb (b);

        return std::abs (a - b) < 1.0e-4f;
    }

    /** Accumulates wheel events and returns whole 0.1 dB steps.
        Positive deltaY = wheel up / louder. A notched wheel event is always one
        step (±1); a smooth (trackpad) delta is scaled and accumulated, and the
        sub-step remainder is kept for the next event. */
    struct WheelAccumulator
    {
        float accumulated = 0.0f;
        /** -1 none yet, 0 notched wheel, 1 smooth trackpad. Switching the input
            device drops the sub-step remainder so the first notch of a real wheel
            is never swallowed by a trackpad remainder (and vice versa). */
        int lastSmooth = -1;

        int takeSteps (float deltaY, bool isSmooth) noexcept
        {
            if (! (deltaY > 0.0f || deltaY < 0.0f))
                return 0;

            const int mode = isSmooth ? 1 : 0;

            if (lastSmooth >= 0 && mode != lastSmooth)
                accumulated = 0.0f;

            lastSmooth = mode;

            const auto normalised = isSmooth
                                        ? deltaY * smoothWheelScale
                                        : (deltaY > 0.0f ? 1.0f : -1.0f);

            accumulated += normalised;
            const int steps = (int) std::trunc (accumulated);
            accumulated -= (float) steps;
            return steps;
        }

        void reset() noexcept
        {
            accumulated = 0.0f;
            lastSmooth = -1;
        }
    };

    /** Applies `steps` of 0.1 dB to `currentDb`, clamped to the taper.
        Scrolling up from the mute detent (-inf) lands on the bottom of the travel
        + one step; scrolling down from it stays muted. */
    inline float applyWheelDb (const fader::Taper& taper, float currentDb, int steps) noexcept
    {
        if (steps == 0)
            return currentDb;

        if (isMuteDb (currentDb))
        {
            if (steps < 0)
                return currentDb;

            return clampAndQuantize (taper, taper.floorDb + (float) steps * stepDb);
        }

        return clampAndQuantize (taper, currentDb + (float) steps * stepDb);
    }

    /** Relative drag: `anchorDb + deltaPixels * 0.1 dB/px`, quantized and clamped.
        `deltaPixels` is positive for "louder" (up on a vertical fader, right on the
        trim bar / volume slider). */
    inline float applyDragDb (const fader::Taper& taper, float anchorDb, float deltaPixels) noexcept
    {
        if (isMuteDb (anchorDb) && deltaPixels <= 0.0f)
            return anchorDb;

        const auto base = isMuteDb (anchorDb) ? taper.floorDb : anchorDb;
        return clampAndQuantize (taper, base + deltaPixels * dragDbPerPixel);
    }
}
