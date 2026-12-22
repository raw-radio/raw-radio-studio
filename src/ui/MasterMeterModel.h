// raw-radio-studio — master meter read-out formatting (P3-2, FR-MM-9 / FR-MST-1 / FR-LIM-3).
//
// Pure formatting for the master strip's loudness / true-peak / limiter GR
// read-outs: a reading that has not seen enough audio yet (or an unloaded
// meter) shows the dash placeholder instead of a misleading number, and a
// silent / -inf true peak shows "-inf". No DSP, no engine, no GUI — unit-tested.

#pragma once

#include <juce_core/juce_core.h>

#include <cmath>

#include "ui/UiText.h"

namespace rrs::mastermeter
{
    inline constexpr float silenceFloorDb = -99.0f;

    inline bool isUsable (float value, bool valid) noexcept
    {
        return valid && std::isfinite (value) && value > silenceFloorDb;
    }

    /** LUFS values (integrated / short-term / momentary / LRA): one decimal, or
        the dash placeholder before the meter has a valid window. */
    inline juce::String formatLufs (float value, bool valid)
    {
        if (! isUsable (value, valid))
            return tr (TextKey::Master_MeterUnavailable);

        return juce::String (value, 1);
    }

    /** Momentary (400 ms) loudness — FR-MST-1 / P4-1. Same validity rule as the
        other LUFS read-outs: an invalid / not-enough-audio window shows `--.-`. */
    inline juce::String formatMomentaryLufs (float value, bool valid)
    {
        return formatLufs (value, valid);
    }

    /** True peak in dBTP: "-inf" for digital silence, dash while not valid. */
    inline juce::String formatTruePeak (float valueDb, bool valid)
    {
        if (! valid || ! std::isfinite (valueDb))
            return tr (TextKey::Master_MeterUnavailable);

        if (valueDb <= silenceFloorDb)
            return tr (TextKey::Master_MeterMinusInf);

        return juce::String (valueDb, 1);
    }

    /** True when the true-peak reading is meaningful for the UI: the meter is
        loaded AND has seen at least one block (any loudness window valid) or a
        real peak above the silence floor. Before that the read-out is `--.-`
        (never a misleading `-inf`). */
    inline bool truePeakReadingValid (bool available, bool anyLoudnessValid,
                                      float truePeakDb) noexcept
    {
        return available && (anyLoudnessValid || std::isfinite (truePeakDb)
                             && truePeakDb > silenceFloorDb);
    }

    /** Limiter gain reduction in dB (>= 0): one decimal, never negative. */
    inline juce::String formatGainReduction (float grDb)
    {
        const auto clamped = std::isfinite (grDb) ? juce::jmax (0.0f, grDb) : 0.0f;
        return juce::String (clamped, 1);
    }

    inline juce::String line (TextKey caption, const juce::String& value)
    {
        return tr (caption) + " " + value;
    }
}
