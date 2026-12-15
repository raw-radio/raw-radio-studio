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

    /** The whole catalogue, in BuiltinEffects order. Chorus and Phaser expose no
        automatable parameters (empty list); the entry still exists so a test can
        assert every built-in type is accounted for. */
    inline const std::vector<EffectGuidance>& catalogue()
    {
        static const std::vector<EffectGuidance> entries
        {
            { "reverb",
              {
                  { "room size", "Room size", "", Scale::Linear, 2, true, 0.5f, 0.8f, true, 0.6f,
                    "Size of the room: 0.5-0.8 is a natural hall without turning into a wash." },
                  { "damping", "Damping", "", Scale::Linear, 2, true, 0.3f, 0.6f, true, 0.45f,
                    "High-frequency decay: 0.3-0.6 keeps the tail smooth; higher sounds darker." },
                  { "wet level", "Wet level", "", Scale::Linear, 2, true, 0.8f, 1.0f, true, 0.85f,
                    "Wet amount: 0.8-1.0 when used inline; on a send bus set dry to 0." },
                  { "dry level", "Dry level", "", Scale::Linear, 2, true, 0.0f, 0.5f, true, 0.5f,
                    "0 on a send bus; 0.5-1.0 when the reverb sits inline on a track." },
                  { "width", "Width", "", Scale::Linear, 2, true, 0.8f, 1.0f, true, 1.0f,
                    "Stereo spread of the tail: 0.8-1.0 wide, lower to keep it centred." },
                  { "mode", "Freeze", "", Scale::Linear, 0, true, 0.0f, 0.49f, true, 0.0f,
                    "Freeze sustains the tail: 0 = off, 0.5 and above = frozen." },
              } },
            { "delay",
              {
                  { "feedback", "Feedback", "dB", Scale::Linear, 1, true, -12.0f, -3.0f, true, -6.0f,
                    "Echo decay in dB: -12 to -3 dB gives a few audible repeats; keep below -3 dB." },
                  { "mix proportion", "Mix", "", Scale::Percent, 0, true, 0.0f, 0.5f, true, 0.3f,
                    "Wet mix: 10-30% for a slapback, up to 50% for an obvious throw." },
              } },
            { "chorus", {} },
            { "phaser", {} },
            { "eq",
              {
                  { "Low-shelf freq", "Low shelf freq", "Hz", Scale::Linear, 0, true, 30.0f, 120.0f,
                    true, 80.0f,
                    "Low shelf corner: 30-120 Hz for kick/bass, 80-120 Hz for voice/guitar." },
                  { "Low-shelf gain", "Low shelf gain", "dB", Scale::Linear, 1, true, -4.0f, 4.0f,
                    true, 0.0f,
                    "Low shelf gain: +/-2-4 dB is musical; cut 250-500 Hz to remove mud." },
                  { "Low-shelf Q", "Low shelf Q", "", Scale::Linear, 2, true, 0.7f, 1.4f, true, 0.7f,
                    "Shelf slope: 0.7-1.4 is broad and musical; higher = steeper." },
                  { "Mid freq 1", "Mid freq 1", "Hz", Scale::Linear, 0, true, 250.0f, 500.0f,
                    true, 400.0f,
                    "Mud zone: 250-500 Hz, cut a few dB when the mix sounds boxy." },
                  { "Mid gain 1", "Mid gain 1", "dB", Scale::Linear, 1, true, -4.0f, 4.0f, true, 0.0f,
                    "Mid band gain: small cuts are safer; +/-2-4 dB typical." },
                  { "Mid Q 1", "Mid Q 1", "", Scale::Linear, 2, true, 0.7f, 1.4f, true, 0.7f,
                    "Bandwidth: 0.7-1.4 broad; raise for a surgical narrow cut." },
                  { "Mid freq 2", "Mid freq 2", "Hz", Scale::Linear, 0, true, 2000.0f, 5000.0f,
                    true, 3000.0f,
                    "Presence zone: 2-5 kHz adds clarity to voice and guitar." },
                  { "Mid gain 2", "Mid gain 2", "dB", Scale::Linear, 1, true, -4.0f, 4.0f, true, 0.0f,
                    "Mid band gain: small cuts are safer; +/-2-4 dB typical." },
                  { "Mid Q 2", "Mid Q 2", "", Scale::Linear, 2, true, 0.7f, 1.4f, true, 0.7f,
                    "Bandwidth: 0.7-1.4 broad; raise for a surgical narrow cut." },
                  { "High-shelf freq", "High shelf freq", "Hz", Scale::Linear, 0, true, 2000.0f,
                    6000.0f, true, 4000.0f,
                    "High shelf corner: 2-6 kHz adds air without harshness." },
                  { "High-shelf gain", "High shelf gain", "dB", Scale::Linear, 1, true, -4.0f, 4.0f,
                    true, 0.0f,
                    "High shelf gain: +/-2-4 dB typical; lift 2-4 dB for presence/air." },
                  { "High-shelf Q", "High shelf Q", "", Scale::Linear, 2, true, 0.7f, 1.4f, true, 0.7f,
                    "Shelf slope: 0.7-1.4 is broad and musical; higher = steeper." },
              } },
            { "compressor",
              {
                  { "threshold", "Threshold", "dB", Scale::GainToDb, 1, true, dbToGain (-24.0f),
                    dbToGain (-12.0f), true, dbToGain (-18.0f),
                    "Level where compression starts: -24 to -12 dB; -18 to -14 dB for vocals." },
                  { "ratio", "Ratio", ":1", Scale::InverseRatio, 1, true, 0.25f, 0.5f, true, 0.5f,
                    "Ratio: 2:1-4:1 for gentle control; above 6:1 starts to act like a limiter." },
                  { "attack", "Attack", "ms", Scale::Linear, 1, true, 10.0f, 30.0f, true, 15.0f,
                    "Attack: 10-30 ms lets transients through (vocals/guitar); slower = softer." },
                  { "release", "Release", "ms", Scale::Linear, 1, true, 80.0f, 200.0f, true, 120.0f,
                    "Release: 80-200 ms recovers between syllables without pumping." },
                  { "output gain", "Output gain", "dB", Scale::Linear, 1, true, 0.0f, 3.0f, true, 0.0f,
                    "Makeup gain: add back what threshold took; 0 to +3 dB typical." },
                  { "input gain", "Sidechain gain", "dB", Scale::Linear, 1, true, -6.0f, 6.0f, true, 0.0f,
                    "Sidechain input trim: leave at 0 dB unless the key signal is quiet." },
              } },
            { "lowpass",
              {
                  { "frequency", "Frequency", "Hz", Scale::Linear, 0, true, 2000.0f, 8000.0f, true, 4000.0f,
                    "Tone control: 2-8 kHz darkens without muffling; 200-1000 Hz for sweeps." },
              } },
            { "pitchshift",
              {
                  { "semitones up", "Semitones", "st", Scale::Linear, 1, true, -12.0f, 12.0f, true, 0.0f,
                    "Pitch shift in semitones: 0 keeps the original pitch; +/-12 is one octave." },
              } },
        };

        return entries;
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
