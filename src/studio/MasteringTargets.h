// raw-radio-studio — per-session mastering targets (FR-MM-10, FR-MST-2/5/7, R6-9).
//
// The pure, engine-free half of the mastering settings feature (P4-4):
//   * `WavExportMastering` (the struct the renderer consumes) and `defaultMastering()`
//     live here so the unit binary can test the session model without linking the
//     Tracktion Engine (WavExport.h includes this header and keeps the old names);
//   * range constants shared by the UI validation, Session validation and the CLI
//     parser (one source of truth: target -70..0 LUFS, ceiling -30..0 dBTP);
//   * strict numeric parsing (`,` accepted as `.`, no silent clamping);
//   * `rrsMasteringTargets` JSON round-trip (five keys, `dither` always false);
//   * CLI override precedence (`applyCliOverrides`).
//
// Dither is fixed off at 24-bit (R6-9): it is always written/read as `false`.

#pragma once

#include <juce_core/juce_core.h>

#include <cmath>
#include <cstdio>

namespace rrs
{
    /** Mastering-render options (FR-MST-1/2/4/5), mapped 1:1 onto the engine's
        `Renderer::Parameters` - no DSP of our own (NG9):
        `shouldNormaliseByLUFS`, `normaliseToLevelDb`, `limitTruePeak`,
        `truePeakCeilingDb`, `ditheringEnabled`.

        Defaults are the PLAIN render (normalisation off): the old behaviour every
        existing caller and test was written against. `limitTruePeak` only acts in LUFS
        mode and means what the engine means by it - the gain is HELD BACK so the true
        peak stays under the ceiling even when that lands the result quieter than the
        loudness target (the spec's intent: the ceiling wins over the target). */
    struct WavExportMastering
    {
        bool normaliseByLUFS = false;
        float normaliseToLevelDb = -13.5f;
        bool limitTruePeak = true;
        float truePeakCeilingDb = -1.0f;
        bool dither = false;

        bool isMastering() const noexcept { return normaliseByLUFS; }
    };

    /** Per-session mastering settings alias (P4-4 terminology). */
    using MasteringSettings = WavExportMastering;

    /** The mastering defaults of the spec (FR-MST-2): normalise to -13.5 LUFS with a
        -1.0 dBTP ceiling, no dither. What a new session reads (and the headless CLI
        uses unless the session or the command line overrides it). */
    inline constexpr WavExportMastering defaultMastering() noexcept
    {
        WavExportMastering options;
        options.normaliseByLUFS = true;
        return options;
    }

    namespace masteringtargets
    {
        // Shared range limits (UI validation, Session validation, CLI parser).
        inline constexpr float minTargetLufs = -70.0f;
        inline constexpr float maxTargetLufs = 0.0f;
        inline constexpr float minCeilingDb = -30.0f;
        inline constexpr float maxCeilingDb = 0.0f;

        inline constexpr const char* jsonKeyNormaliseByLUFS = "normaliseByLUFS";
        inline constexpr const char* jsonKeyNormaliseToLevelDb = "normaliseToLevelDb";
        inline constexpr const char* jsonKeyLimitTruePeak = "limitTruePeak";
        inline constexpr const char* jsonKeyTruePeakCeilingDb = "truePeakCeilingDb";
        inline constexpr const char* jsonKeyDither = "dither";

        /** Session validation (EN messages; used by `Session::setMasteringSettings`,
            the dialog's backstop and the CLI base). Non-finite values are refused
            with the same range message; dither is forced off at 24-bit (R6-9). */
        inline bool validate (const WavExportMastering& settings, juce::String& error)
        {
            if (! std::isfinite (settings.normaliseToLevelDb)
                || settings.normaliseToLevelDb < minTargetLufs
                || settings.normaliseToLevelDb > maxTargetLufs)
            {
                error = "The mastering target must be between -70 and 0 LUFS.";
                return false;
            }

            if (! std::isfinite (settings.truePeakCeilingDb)
                || settings.truePeakCeilingDb < minCeilingDb
                || settings.truePeakCeilingDb > maxCeilingDb)
            {
                error = "The true-peak ceiling must be between -30 and 0 dBTP.";
                return false;
            }

            error.clear();
            return true;
        }

        /** Strict ASCII decimal parser used by the dialog editors: trims, accepts
            `,` as the decimal separator, requires at least one digit before/after
            a decimal point, rejects exponent/`nan`/`inf`/trailing garbage.
            Locale-independent: parses digits by hand (never `strtod`/the global
            locale decimal point). Returns the parsed finite value WITHOUT range
            clamping (the caller validates the range so out-of-range input is an
            explicit error); a value that overflows a double is rejected. */
        inline bool parseNumeric (const juce::String& text, double& out)
        {
            const auto trimmed = text.trim();
            const auto length = (size_t) trimmed.length();

            if (length == 0)
                return false;

            size_t index = 0;
            bool negative = false;

            if (index < length && (trimmed[(int) index] == '+' || trimmed[(int) index] == '-'))
            {
                negative = trimmed[(int) index] == '-';
                ++index;
            }

            const auto isAsciiDigit = [] (juce::juce_wchar c)
            {
                return c >= '0' && c <= '9';
            };

            bool sawIntDigit = false;
            double value = 0.0;

            while (index < length && isAsciiDigit (trimmed[(int) index]))
            {
                sawIntDigit = true;
                value = value * 10.0 + (double) ((int) trimmed[(int) index] - '0');

                if (! std::isfinite (value))
                    return false;

                ++index;
            }

            if (! sawIntDigit)
                return false;

            if (index < length && (trimmed[(int) index] == '.' || trimmed[(int) index] == ','))
            {
                ++index;
                bool sawFracDigit = false;
                double place = 0.1;

                while (index < length && isAsciiDigit (trimmed[(int) index]))
                {
                    sawFracDigit = true;
                    value += (double) ((int) trimmed[(int) index] - '0') * place;
                    place *= 0.1;
                    ++index;
                }

                if (! sawFracDigit)
                    return false;
            }

            if (index != length || ! std::isfinite (value))
                return false;

            out = negative ? -value : value;
            return true;
        }

        /** Rounds a stored target to the dialog/JSON display precision (0.1 dB). */
        inline float quantizeValue (float value) noexcept
        {
            return (float) (std::round ((double) value * 10.0) / 10.0);
        }

        /** Canonical stored form: the two numbers on the 0.1 dB grid (what the
            dialog displays and what `rrsMasteringTargets` writes), dither false.
            CLI overrides are NOT passed through this (a CLI render uses the exact
            value the operator gave and the report records that exact value). */
        inline WavExportMastering canonicalize (WavExportMastering settings) noexcept
        {
            settings.normaliseToLevelDb = quantizeValue (settings.normaliseToLevelDb);
            settings.truePeakCeilingDb = quantizeValue (settings.truePeakCeilingDb);
            settings.dither = false;
            return settings;
        }

        /** Canonical JSON string for the `rrsMasteringTargets` root property:
            exactly five keys, values on the 0.1 dB grid, `dither` always false
            (R6-9). */
        inline juce::String toJson (const WavExportMastering& settingsIn)
        {
            const auto settings = canonicalize (settingsIn);
            juce::DynamicObject::Ptr object (new juce::DynamicObject());
            object->setProperty (jsonKeyNormaliseByLUFS, settings.normaliseByLUFS);
            object->setProperty (jsonKeyNormaliseToLevelDb,
                                 (double) settings.normaliseToLevelDb);
            object->setProperty (jsonKeyLimitTruePeak, settings.limitTruePeak);
            object->setProperty (jsonKeyTruePeakCeilingDb,
                                 (double) settings.truePeakCeilingDb);
            object->setProperty (jsonKeyDither, false);
            return juce::JSON::toString (juce::var (object.get()), false);
        }

        /** Lenient per-field read: missing / unreadable / non-finite / out-of-range
            fields fall back to `defaultMastering()`; unknown keys are ignored and
            `dither` is always returned false (even when the file says true). */
        inline WavExportMastering fromJson (const juce::String& json)
        {
            auto result = defaultMastering();
            result.dither = false;

            if (json.trim().isEmpty())
                return result;

            const auto parsed = juce::JSON::parse (json);
            auto* object = parsed.getDynamicObject();

            if (object == nullptr)
                return result;

            const auto readBool = [&] (const char* key, bool fallback)
            {
                const auto value = object->getProperty (key);
                return value.isBool() ? (bool) value : fallback;
            };

            const auto readNumber = [&] (const char* key, double minValue,
                                         double maxValue, float fallback)
            {
                const auto value = object->getProperty (key);

                if (! value.isDouble() && ! value.isInt() && ! value.isInt64())
                    return fallback;

                const auto number = (double) value;

                if (! std::isfinite (number) || number < minValue || number > maxValue)
                    return fallback;

                return (float) number;
            };

            result.normaliseByLUFS = readBool (jsonKeyNormaliseByLUFS,
                                               result.normaliseByLUFS);
            result.normaliseToLevelDb = readNumber (jsonKeyNormaliseToLevelDb,
                                                    minTargetLufs, maxTargetLufs,
                                                    result.normaliseToLevelDb);
            result.limitTruePeak = readBool (jsonKeyLimitTruePeak, result.limitTruePeak);
            result.truePeakCeilingDb = readNumber (jsonKeyTruePeakCeilingDb,
                                                   minCeilingDb, maxCeilingDb,
                                                   result.truePeakCeilingDb);
            return canonicalize (result);
        }

        /** Bit-tolerant equality of the stored fields (`dither` is never compared:
            it is always false). Floats compare with `juce::approximatelyEqual`. */
        inline bool sameSettings (const WavExportMastering& a,
                                  const WavExportMastering& b) noexcept
        {
            return a.normaliseByLUFS == b.normaliseByLUFS
                   && juce::approximatelyEqual (a.normaliseToLevelDb, b.normaliseToLevelDb)
                   && a.limitTruePeak == b.limitTruePeak
                   && juce::approximatelyEqual (a.truePeakCeilingDb, b.truePeakCeilingDb);
        }

        /** Adapter: the renderer struct with dither forced off (24-bit policy). */
        inline WavExportMastering toWavExportMastering (const WavExportMastering& settings) noexcept
        {
            auto out = settings;
            out.dither = false;
            return out;
        }

        /** CLI overrides for one render (P4-4, UX §7.4/§10.1): each flag overrides
            only its own fields; `--plain-render` clears both modes. Both
            `--normalise-lufs` and `--true-peak` enable LUFS mode (the ceiling is
            inert without normalisation, so `--true-peak` on a plain session must
            not silently do nothing). Nothing is written back into the session. */
        struct CliOverrides
        {
            bool plainRender = false;
            bool hasNormalise = false;
            float normaliseTarget = -13.5f;
            bool hasTruePeak = false;
            float truePeakCeiling = -1.0f;

            bool isEmpty() const noexcept
            {
                return ! plainRender && ! hasNormalise && ! hasTruePeak;
            }
        };

        inline WavExportMastering applyCliOverrides (WavExportMastering base,
                                                     const CliOverrides& cli) noexcept
        {
            if (cli.plainRender)
            {
                base.normaliseByLUFS = false;
                base.limitTruePeak = false;
            }

            if (cli.hasNormalise)
            {
                base.normaliseByLUFS = true;
                base.normaliseToLevelDb = cli.normaliseTarget;
            }

            if (cli.hasTruePeak)
            {
                // Canon (UX §10.1): the ceiling only acts in LUFS mode, so
                // --true-peak also turns normalisation on (the target stays the
                // session/default one).
                base.normaliseByLUFS = true;
                base.limitTruePeak = true;
                base.truePeakCeilingDb = cli.truePeakCeiling;
            }

            base.dither = false;
            return base;
        }
    }
}
