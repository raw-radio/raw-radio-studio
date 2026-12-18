// raw-radio-studio — parameter guidance ("norms") for the built-in effects (pure).
//
// The engine's own effects (studio/BuiltinEffects.h) expose raw parameters with
// engine ranges/defaults read live from the plugin (`Session::
// getBuiltinPluginParameters` / `getBuiltinEffectParameters`). Those ranges are
// NEVER duplicated here. This catalogue only adds what the engine does not ship:
//   * a human label and display unit,
//   * the conversion raw -> human (linear gain -> dB, 1/ratio -> "N:1",
//     proportion -> percent),
//   * a typical ("normal") window and a neutral/default starting point (raw units),
//   * a one or two line hint.
//
// Parameters without an explicit entry fall back to: label = live name, identity
// conversion, typical = the full live range, neutral = the live default, no hint.
//
// Pure: no engine, no GUI. Unit-tested (conversions round-trip, typical within
// the declared window).

#pragma once

#include <juce_core/juce_core.h>

#include "ui/UiText.h"

#include <cmath>
#include <vector>

namespace rrs::fxguide
{
    /** Conversion between the engine's raw parameter value and the human scale. */
    enum class Scale
    {
        Linear,        ///< raw is already the human value (Hz, dB, ms, Q, semitones, 0..1)
        GainToDb,      ///< linear gain -> dB (compressor threshold)
        InverseRatio,  ///< raw = 1/ratio -> "N:1" (compressor ratio)
        Percent        ///< 0..1 -> 0..100 %
    };

    inline float gainToDb (float gain) noexcept
    {
        return gain > 0.0f ? 20.0f * std::log10 (gain) : -144.0f;
    }

    inline float dbToGain (float db) noexcept
    {
        return std::pow (10.0f, db / 20.0f);
    }

    /** Guidance for one parameter. `key` is matched case-insensitively against the
        live parameter's `paramID` and its displayed name. All values are in RAW
        engine units so they map straight onto the slider range. */
    struct ParamGuidance
    {
        juce::String key;
        juce::String label;
        juce::String unit;
        Scale scale = Scale::Linear;
        int decimals = 2;
        bool hasTypical = false;
        float typicalLow = 0.0f;   ///< raw units, typicalLow <= typicalHigh
        float typicalHigh = 0.0f;
        bool hasNeutral = false;
        float neutral = 0.0f;      ///< raw units
        juce::String hint;

        float toDisplay (float raw) const noexcept
        {
            switch (scale)
            {
                case Scale::GainToDb:
                    return gainToDb (raw);

                case Scale::InverseRatio:
                    return raw > 0.001f ? 1.0f / raw : 0.0f;

                case Scale::Percent:
                    return raw * 100.0f;

                case Scale::Linear:
                default:
                    return raw;
            }
        }

        float fromDisplay (float display) const noexcept
        {
            switch (scale)
            {
                case Scale::GainToDb:
                    return display <= -144.0f ? 0.0f : dbToGain (display);

                case Scale::InverseRatio:
                    return display > 0.001f ? 1.0f / display : 0.0f;

                case Scale::Percent:
                    return display * 0.01f;

                case Scale::Linear:
                default:
                    return display;
            }
        }

        juce::String format (float raw) const
        {
            if (scale == Scale::InverseRatio)
            {
                if (raw <= 0.001f)
                    return "INF:1";

                return juce::String (1.0f / raw, 1) + ":1";
            }

            if (scale == Scale::Percent)
                return juce::String (juce::roundToInt (raw * 100.0f)) + "%";

            if (scale == Scale::GainToDb)
            {
                if (raw <= 0.00001f)
                    return "-inf dB";

                return juce::String (gainToDb (raw), decimals) + " dB";
            }

            const auto text = juce::String (raw, decimals);
            return unit.isEmpty() ? text : text + " " + unit;
        }
    };

    struct EffectGuidance
    {
        juce::String typeId;                  ///< BuiltinEffects id: "reverb", "eq", ...
        std::vector<ParamGuidance> parameters;
    };

    /** The whole catalogue, in BuiltinEffects order, built for one language.
        Chorus and Phaser expose no automatable parameters (empty list); the entry
        still exists so a test can assert every built-in type is accounted for. */
    inline std::vector<EffectGuidance> buildCatalogue (UiLanguage language)
    {
        auto label = [language] (TextKey key) { return uiText (key, language); };

        std::vector<EffectGuidance> entries
        {
            { "reverb",
              {
                  { "room size", label (TextKey::Guide_Reverb_RoomSize), "", Scale::Linear, 2, true, 0.5f, 0.8f, true, 0.6f,
                    label (TextKey::Guide_Reverb_RoomSize_Hint) },
                  { "damping", label (TextKey::Guide_Reverb_Damping), "", Scale::Linear, 2, true, 0.3f, 0.6f, true, 0.45f,
                    label (TextKey::Guide_Reverb_Damping_Hint) },
                  { "wet level", label (TextKey::Guide_Reverb_Wet), "", Scale::Linear, 2, true, 0.8f, 1.0f, true, 0.85f,
                    label (TextKey::Guide_Reverb_Wet_Hint) },
                  { "dry level", label (TextKey::Guide_Reverb_Dry), "", Scale::Linear, 2, true, 0.0f, 0.5f, true, 0.5f,
                    label (TextKey::Guide_Reverb_Dry_Hint) },
                  { "width", label (TextKey::Guide_Reverb_Width), "", Scale::Linear, 2, true, 0.8f, 1.0f, true, 1.0f,
                    label (TextKey::Guide_Reverb_Width_Hint) },
                  { "mode", label (TextKey::Guide_Reverb_Mode), "", Scale::Linear, 0, true, 0.0f, 0.49f, true, 0.0f,
                    label (TextKey::Guide_Reverb_Mode_Hint) },
              } },
            { "delay",
              {
                  { "feedback", label (TextKey::Guide_Delay_Feedback), "dB", Scale::Linear, 1, true, -12.0f, -3.0f, true, -6.0f,
                    label (TextKey::Guide_Delay_Feedback_Hint) },
                  { "mix proportion", label (TextKey::Guide_Delay_Mix), "", Scale::Percent, 0, true, 0.0f, 0.5f, true, 0.3f,
                    label (TextKey::Guide_Delay_Mix_Hint) },
              } },
            { "chorus", {} },
            { "phaser", {} },
            { "eq",
              {
                  { "Low-shelf freq", label (TextKey::Guide_Eq_LowFreq), "Hz", Scale::Linear, 0, true, 30.0f, 120.0f,
                    true, 80.0f,
                    label (TextKey::Guide_Eq_LowFreq_Hint) },
                  { "Low-shelf gain", label (TextKey::Guide_Eq_LowGain), "dB", Scale::Linear, 1, true, -4.0f, 4.0f,
                    true, 0.0f,
                    label (TextKey::Guide_Eq_LowGain_Hint) },
                  { "Low-shelf Q", label (TextKey::Guide_Eq_LowQ), "", Scale::Linear, 2, true, 0.7f, 1.4f, true, 0.7f,
                    label (TextKey::Guide_Eq_LowQ_Hint) },
                  { "Mid freq 1", label (TextKey::Guide_Eq_MidFreq1), "Hz", Scale::Linear, 0, true, 250.0f, 500.0f,
                    true, 400.0f,
                    label (TextKey::Guide_Eq_MidFreq1_Hint) },
                  { "Mid gain 1", label (TextKey::Guide_Eq_MidGain1), "dB", Scale::Linear, 1, true, -4.0f, 4.0f, true, 0.0f,
                    label (TextKey::Guide_Eq_MidGain1_Hint) },
                  { "Mid Q 1", label (TextKey::Guide_Eq_MidQ1), "", Scale::Linear, 2, true, 0.7f, 1.4f, true, 0.7f,
                    label (TextKey::Guide_Eq_MidQ1_Hint) },
                  { "Mid freq 2", label (TextKey::Guide_Eq_MidFreq2), "Hz", Scale::Linear, 0, true, 2000.0f, 5000.0f,
                    true, 3000.0f,
                    label (TextKey::Guide_Eq_MidFreq2_Hint) },
                  { "Mid gain 2", label (TextKey::Guide_Eq_MidGain2), "dB", Scale::Linear, 1, true, -4.0f, 4.0f, true, 0.0f,
                    label (TextKey::Guide_Eq_MidGain2_Hint) },
                  { "Mid Q 2", label (TextKey::Guide_Eq_MidQ2), "", Scale::Linear, 2, true, 0.7f, 1.4f, true, 0.7f,
                    label (TextKey::Guide_Eq_MidQ2_Hint) },
                  { "High-shelf freq", label (TextKey::Guide_Eq_HighFreq), "Hz", Scale::Linear, 0, true, 2000.0f,
                    6000.0f, true, 4000.0f,
                    label (TextKey::Guide_Eq_HighFreq_Hint) },
                  { "High-shelf gain", label (TextKey::Guide_Eq_HighGain), "dB", Scale::Linear, 1, true, -4.0f, 4.0f,
                    true, 0.0f,
                    label (TextKey::Guide_Eq_HighGain_Hint) },
                  { "High-shelf Q", label (TextKey::Guide_Eq_HighQ), "", Scale::Linear, 2, true, 0.7f, 1.4f, true, 0.7f,
                    label (TextKey::Guide_Eq_HighQ_Hint) },
              } },
            { "compressor",
              {
                  { "threshold", label (TextKey::Guide_Comp_Threshold), "dB", Scale::GainToDb, 1, true, dbToGain (-24.0f),
                    dbToGain (-12.0f), true, dbToGain (-18.0f),
                    label (TextKey::Guide_Comp_Threshold_Hint) },
                  { "ratio", label (TextKey::Guide_Comp_Ratio), ":1", Scale::InverseRatio, 1, true, 0.25f, 0.5f, true, 0.5f,
                    label (TextKey::Guide_Comp_Ratio_Hint) },
                  { "attack", label (TextKey::Guide_Comp_Attack), "ms", Scale::Linear, 1, true, 10.0f, 30.0f, true, 15.0f,
                    label (TextKey::Guide_Comp_Attack_Hint) },
                  { "release", label (TextKey::Guide_Comp_Release), "ms", Scale::Linear, 1, true, 80.0f, 200.0f, true, 120.0f,
                    label (TextKey::Guide_Comp_Release_Hint) },
                  { "output gain", label (TextKey::Guide_Comp_OutputGain), "dB", Scale::Linear, 1, true, 0.0f, 3.0f, true, 0.0f,
                    label (TextKey::Guide_Comp_OutputGain_Hint) },
                  { "input gain", label (TextKey::Guide_Comp_InputGain), "dB", Scale::Linear, 1, true, -6.0f, 6.0f, true, 0.0f,
                    label (TextKey::Guide_Comp_InputGain_Hint) },
              } },
            { "lowpass",
              {
                  { "frequency", label (TextKey::Guide_Lowpass_Frequency), "Hz", Scale::Linear, 0, true, 2000.0f, 8000.0f, true, 4000.0f,
                    label (TextKey::Guide_Lowpass_Frequency_Hint) },
              } },
            { "pitchshift",
              {
                  { "semitones up", label (TextKey::Guide_Pitch_Semitones), "st", Scale::Linear, 1, true, -12.0f, 12.0f, true, 0.0f,
                    label (TextKey::Guide_Pitch_Semitones_Hint) },
              } },
        };

        return entries;
    }

    /** The whole catalogue in the CURRENT UI language (built once per language;
        message thread only — never called from the audio callback). */
    inline const std::vector<EffectGuidance>& catalogue()
    {
        static const std::vector<EffectGuidance> english = buildCatalogue (UiLanguage::En);
        static const std::vector<EffectGuidance> russian = buildCatalogue (UiLanguage::Ru);
        return currentLanguage() == UiLanguage::Ru ? russian : english;
    }

    /** The explicit entries for a built-in type (empty when the type is unknown). */
    inline const std::vector<ParamGuidance>* guidanceFor (const juce::String& typeId)
    {
        for (auto& entry : catalogue())
            if (entry.typeId.equalsIgnoreCase (typeId.trim()))
                return &entry.parameters;

        return nullptr;
    }

    /** Resolves one live parameter against the catalogue. Falls back to the live
        name with no typical window/neutral override (the UI then uses the full
        range and the live default). */
    inline ParamGuidance resolve (const juce::String& typeId, const juce::String& paramID,
                                  const juce::String& paramName)
    {
        if (const auto* list = guidanceFor (typeId))
        {
            for (auto& entry : *list)
            {
                if (entry.key.equalsIgnoreCase (paramID.trim())
                    || entry.key.equalsIgnoreCase (paramName.trim()))
                    return entry;
            }
        }

        ParamGuidance fallback;
        fallback.key = paramName.isNotEmpty() ? paramName : paramID;
        fallback.label = fallback.key;
        return fallback;
    }

    /** Raw value the reset/double-click returns to. */
    inline float neutralFor (const ParamGuidance& guidance, float liveDefault) noexcept
    {
        return guidance.hasNeutral ? guidance.neutral : liveDefault;
    }

    /** Human text for two raw values ordered by their display values (so the
        compressor ratio reads "2.0:1 - 4.0:1" even though raw runs backwards). */
    inline juce::String formatRange (const ParamGuidance& guidance, float rawA, float rawB)
    {
        const auto a = guidance.toDisplay (rawA);
        const auto b = guidance.toDisplay (rawB);

        if (a <= b)
            return guidance.format (rawA) + " - " + guidance.format (rawB);

        return guidance.format (rawB) + " - " + guidance.format (rawA);
    }

    /** Human text for the typical window (empty when there is no explicit one). */
    inline juce::String formatTypical (const ParamGuidance& guidance)
    {
        if (! guidance.hasTypical)
            return {};

        return formatRange (guidance, guidance.typicalLow, guidance.typicalHigh);
    }
}
