// raw-radio-studio — plugin parameter automation target types and the persisted
// target-string codec (P2-2a / P2-2d; FR-AUT-8 phase 2, UX_AUTOMATION §2.6).
//
// Pure (juce_core only, no engine, no GUI) so the unit-test binary can cover the
// normalized target struct, the strict persist round-trip (`builtin:<typeId>:<index>:
// <paramId>` / `external:<vendor>:<name>:<ordinal>:<paramId>`, percent-coded UTF-8)
// and the generic curve-target value type without Tracktion.
//
// `Session` keeps the historical nested names as aliases:
//   Session::PluginParameterTarget  == pluginparam::Target
//   Session::AutomationCurveTarget  == automation::CurveTarget
//   Session::AutomationTargetKind   == automation::CurveTargetKind

#pragma once

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <optional>

#include "studio/AutomationMap.h"

namespace rrs::pluginparam
{
    /** Address of one plugin parameter (normalised 0..1 at the Session API boundary).
        For builtins `pluginIndex` is the index among the chain's builtins; for
        externals it is the 0-based ordinal among the chain's external plugins. */
    struct Target
    {
        bool master = false;      ///< true = master chain (`trackIndex` ignored)
        int trackIndex = -1;      ///< 0-based engine track (incl. return/bus tracks)
        bool builtin = true;      ///< true = BuiltinEffects catalogue; false = hosted external
        juce::String typeId;      ///< builtin: identity check (catalogue id)
        juce::String vendor;      ///< external: identity check (vendor)
        juce::String name;        ///< external: identity check (plugin name)
        int pluginIndex = 0;      ///< builtin index among builtins OR external ordinal
        juce::String paramID;     ///< `AutomatableParameter::paramID`
        int clipIndex = -1;       ///< v1: clip plugins are out of scope; >= 0 is refused
    };

    /** The persisted target string components (UX_AUTOMATION §2.6). For a builtin
        `occurrence` is the 0-based occurrence among plugins with the same `typeId`;
        for an external it is the 0-based ordinal among the externals. */
    struct PersistedTarget
    {
        bool builtin = true;
        juce::String typeId;
        juce::String vendor;
        juce::String name;
        int occurrence = 0;
        juce::String paramId;
    };

    /** Percent-encoding of one component in UTF-8: outside `[A-Za-z0-9._-]` every
        byte becomes `%XX` (uppercase hex); `%` itself is encoded. */
    inline juce::String percentEncodeComponent (const juce::String& text)
    {
        const auto utf8 = text.toRawUTF8();
        const auto numBytes = (int) text.getNumBytesAsUTF8();
        juce::String out;
        out.preallocateBytes ((size_t) numBytes * 3);

        for (int i = 0; i < numBytes; ++i)
        {
            const auto byte = (unsigned char) utf8[i];
            const bool allowed = (byte >= 'A' && byte <= 'Z') || (byte >= 'a' && byte <= 'z')
                                 || (byte >= '0' && byte <= '9') || byte == '.' || byte == '_'
                                 || byte == '-';

            if (allowed)
            {
                out << (juce::juce_wchar) byte;
            }
            else
            {
                const char* hex = "0123456789ABCDEF";
                out << '%' << hex[(byte >> 4) & 0xF] << hex[byte & 0xF];
            }
        }

        return out;
    }

    /** Strict inverse of `percentEncodeComponent`: only `[A-Za-z0-9._-]` and `%XX`
        are accepted; anything else (a stray `%`, invalid hex, other characters) ->
        nullopt. Empty input is a valid empty component. */
    inline std::optional<juce::String> percentDecodeComponent (const juce::String& text)
    {
        const auto utf8 = text.toRawUTF8();
        const auto numBytes = (int) text.getNumBytesAsUTF8();
        juce::MemoryBlock bytes;

        auto hexValue = [] (char c) -> int
        {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        };

        for (int i = 0; i < numBytes; ++i)
        {
            const auto c = utf8[i];

            if (c == '%')
            {
                if (i + 2 >= numBytes)
                    return std::nullopt;

                const int hi = hexValue (utf8[i + 1]);
                const int lo = hexValue (utf8[i + 2]);

                if (hi < 0 || lo < 0)
                    return std::nullopt;

                const auto byte = (char) ((hi << 4) | lo);
                bytes.append (&byte, 1);
                i += 2;
                continue;
            }

            const bool allowed = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')
                                 || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-';

            if (! allowed)
                return std::nullopt;

            bytes.append (&c, 1);
        }

        if (bytes.getSize() == 0)
            return juce::String();

        const auto* raw = (const char*) bytes.getData();
        const auto size = (int) bytes.getSize();

        // Reject NUL bytes (%00) and invalid UTF-8 sequences.
        for (int i = 0; i < size; ++i)
            if (raw[i] == 0)
                return std::nullopt;

        if (! juce::CharPointer_UTF8::isValidString (
                (const juce::CharPointer_UTF8::CharType*) raw, size))
            return std::nullopt;

        return juce::String::fromUTF8 (raw, size);
    }

    /** Formats the persisted target string (ASCII, no spaces). Empty components are
        allowed for external vendor/name. */
    inline juce::String formatPersistedPluginTarget (const PersistedTarget& target)
    {
        if (target.builtin)
            return "builtin:" + percentEncodeComponent (target.typeId) + ":"
                   + juce::String (target.occurrence) + ":"
                   + percentEncodeComponent (target.paramId);

        return "external:" + percentEncodeComponent (target.vendor) + ":"
               + percentEncodeComponent (target.name) + ":" + juce::String (target.occurrence)
               + ":" + percentEncodeComponent (target.paramId);
    }

    inline std::optional<int> parseNonNegativeInt (const juce::String& text)
    {
        if (text.isEmpty())
            return std::nullopt;

        juce::int64 value = 0;

        for (auto c : text)
        {
            if (c < '0' || c > '9')
                return std::nullopt;

            value = value * 10 + (c - '0');

            if (value > 1000000000LL)
                return std::nullopt;
        }

        return (int) value;
    }

    /** Strict parser of the persisted string; any garbage, wrong part count, bad
        kind, negative/non-integer index or empty typeId/paramId -> nullopt (the UI
        then treats the target as absent and never rewrites the raw key). */
    inline std::optional<PersistedTarget> parsePersistedPluginTarget (const juce::String& text)
    {
        if (text.isEmpty())
            return std::nullopt;

        // Split manually (NOT `addTokens(..., "")`): an empty external vendor/name
        // component (two consecutive ':') must be preserved.
        juce::StringArray parts;
        int start = 0;

        for (int i = 0; i <= text.length(); ++i)
        {
            if (i < text.length() && text[i] != ':')
                continue;

            parts.add (text.substring (start, i));
            start = i + 1;
        }

        if (parts.isEmpty())
            return std::nullopt;

        PersistedTarget out;

        if (parts[0] == "builtin")
        {
            if (parts.size() != 4)
                return std::nullopt;

            const auto typeId = percentDecodeComponent (parts[1]);
            const auto occurrence = parseNonNegativeInt (parts[2]);
            const auto paramId = percentDecodeComponent (parts[3]);

            if (! typeId.has_value() || typeId->isEmpty() || ! occurrence.has_value()
                || ! paramId.has_value() || paramId->isEmpty())
                return std::nullopt;

            out.builtin = true;
            out.typeId = *typeId;
            out.occurrence = *occurrence;
            out.paramId = *paramId;
            return out;
        }

        if (parts[0] == "external")
        {
            if (parts.size() != 5)
                return std::nullopt;

            const auto vendor = percentDecodeComponent (parts[1]);
            const auto name = percentDecodeComponent (parts[2]);
            const auto ordinal = parseNonNegativeInt (parts[3]);
            const auto paramId = percentDecodeComponent (parts[4]);

            if (! vendor.has_value() || ! name.has_value() || ! ordinal.has_value()
                || ! paramId.has_value() || paramId->isEmpty())
                return std::nullopt;

            out.builtin = false;
            out.vendor = *vendor;
            out.name = *name;
            out.occurrence = *ordinal;
            out.paramId = *paramId;
            return out;
        }

        return std::nullopt;
    }

    /** Builds the persisted components for a resolved target. For a builtin the
        caller supplies the 0-based occurrence among plugins with the same `typeId`
        (`pluginIndex` is the index among ALL builtins, not the occurrence); for an
        external `pluginIndex` already IS the ordinal among externals. */
    inline PersistedTarget persistedTargetFor (const Target& target, int builtinOccurrence)
    {
        PersistedTarget out;
        out.builtin = target.builtin;
        out.typeId = target.typeId;
        out.vendor = target.vendor;
        out.name = target.name;
        out.occurrence = target.builtin ? juce::jmax (0, builtinOccurrence)
                                        : juce::jmax (0, target.pluginIndex);
        out.paramId = target.paramID;
        return out;
    }

    /** Copies the identity fields of a persisted target into `out`. The persisted
        component is a 0-based OCCURRENCE among same-typeId builtins (or the external
        ordinal); it is NOT the chain index (`Target.pluginIndex` is the builtin's
        index among all builtins). `out.pluginIndex` is left at -1 (unresolved) —
        callers resolve it against the current chain (`Session::
        resolvePersistedPluginParameterTarget`). */
    inline void fillTargetFromPersisted (const PersistedTarget& persisted, Target& out)
    {
        out.builtin = persisted.builtin;
        out.typeId = persisted.builtin ? persisted.typeId : juce::String();
        out.vendor = persisted.builtin ? juce::String() : persisted.vendor;
        out.name = persisted.builtin ? juce::String() : persisted.name;
        out.pluginIndex = -1;
        out.paramID = persisted.paramId;
        out.clipIndex = -1;
    }

    /** Identity helpers (P2-2 review D3): trimmed, case-insensitive by default
        (capture/parse/apply/UI). Recipes pass `caseSensitive = true` explicitly
        (strict recipe identity — see MixRecipeApply). */
    inline bool identityFieldMatches (const juce::String& a, const juce::String& b,
                                      bool caseSensitive = false) noexcept
    {
        const auto lhs = a.trim();
        const auto rhs = b.trim();
        return caseSensitive ? lhs == rhs : lhs.equalsIgnoreCase (rhs);
    }

    inline bool sameBuiltinIdentity (const juce::String& typeIdA, const juce::String& typeIdB,
                                     bool caseSensitive = false) noexcept
    {
        return identityFieldMatches (typeIdA, typeIdB, caseSensitive);
    }

    inline bool sameExternalIdentity (const juce::String& vendorA, const juce::String& nameA,
                                      const juce::String& vendorB, const juce::String& nameB,
                                      bool caseSensitive = false) noexcept
    {
        return identityFieldMatches (vendorA, vendorB, caseSensitive)
               && identityFieldMatches (nameA, nameB, caseSensitive);
    }

    inline bool sameIdentity (bool builtinA, const juce::String& typeIdA,
                              const juce::String& vendorA, const juce::String& nameA,
                              bool builtinB, const juce::String& typeIdB,
                              const juce::String& vendorB, const juce::String& nameB,
                              bool caseSensitive = false) noexcept
    {
        if (builtinA != builtinB)
            return false;

        if (builtinA)
            return sameBuiltinIdentity (typeIdA, typeIdB, caseSensitive);

        return sameExternalIdentity (vendorA, nameA, vendorB, nameB, caseSensitive);
    }

    inline bool sameIdentity (const Target& a, const Target& b,
                              bool caseSensitive = false) noexcept
    {
        return sameIdentity (a.builtin, a.typeId, a.vendor, a.name, b.builtin, b.typeId,
                             b.vendor, b.name, caseSensitive);
    }

    /** P2-2 review D9: one readout cache quantum (1e-4 normalised) shared by the
        automation lane readout cache and the FX parameter row live-drag cache. */
    inline constexpr double readoutQuantum = 1.0e-4;

    inline int quantiseNormalised (float normalised) noexcept
    {
        return (int) std::lround ((double) normalised * (1.0 / readoutQuantum));
    }

    /** Epsilon comparison for native plugin parameter values (static setter no-op).
        NaN and infinities are never "close" to anything (including themselves). */
    inline bool valuesClose (float a, float b) noexcept
    {
        if (! std::isfinite (a) || ! std::isfinite (b))
            return false;

        if (a == b)
            return true;

        const auto scale = juce::jmax (1.0f, juce::jmax (std::abs (a), std::abs (b)));
        return std::abs (a - b) <= 1.0e-6f * scale;
    }

    /** Readout fallback when the engine/plugin has no value-to-string text: the
        normalised value with 2 decimals, dot separator, clamped to 0..1. */
    inline juce::String formatNormalizedFallback (float normalised)
    {
        auto v = std::isfinite (normalised) ? juce::jlimit (0.0f, 1.0f, normalised) : 0.0f;
        return juce::String (v, 2);
    }
}

namespace rrs::automation
{
    /** Curve target kind (was nested in Session before P2-2d). */
    enum class CurveTargetKind
    {
        track,
        master,
        pair,
        plugin   ///< P2-2a: points are NORMALISED 0..1
    };

    struct CurveTarget
    {
        CurveTargetKind kind = CurveTargetKind::track;
        int index = -1;   ///< track index for `track`, link-group index for `pair`; ignored for `master`/`plugin`
        Parameter parameter = Parameter::Volume;
        /** Used when `kind == plugin`; `value` in the points is NORMALISED 0..1. */
        pluginparam::Target plugin;
    };
}
