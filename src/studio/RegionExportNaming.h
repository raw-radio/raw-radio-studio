// raw-radio-studio — file names for exported marked regions (pure, header-only).
//
// Owner request 2026-12-14: a MARKED region is exported directly — from the
// `Markup` panel's row action and from the headless `--export-regions` flag — and
// both paths must produce the SAME name for the same region, so the rule lives in
// this one header (no GUI, no engine, no I/O) and is unit-tested on its own:
//
//   `NN_<label>.wav`
//
//   * `NN` is the region's one-based position in TIMELINE order, padded to two
//     digits (01, 02, ...; wider when there are more than 99 regions);
//   * `label` is NFC-normalised first (FR-MST-3), then the marker's name with
//     every character a file name cannot carry replaced by a single `_`:
//     spaces/tabs, `/ \ : * ? " < > |` and control codes. Runs of the separator
//     collapse and it is trimmed off both ends, so "Song A / B" becomes
//     "Song_A_B". Unicode is otherwise PRESERVED (a Cyrillic name stays readable);
//   * an empty result falls back to "region"; the label is capped at
//     `maxLabelLength` characters (a runaway cm title must not eat the folder);
//   * a name already used inside one export run gets `-2`, `-3`, ... before the
//     extension.
//
// The naming part is deliberately separate from the renderer (`RegionExport.h`,
// which needs Tracktion) so the unit-test binary can cover it without the engine.

#pragma once

#include <juce_core/juce_core.h>

#include "UnicodeNfc.h"

namespace rrs::regionexport
{
    /** One marked region as the exporter sees it: bounds in seconds, the marker
        label (used only for the file name) and the engine marker id (so the GUI
        can map a row back to its position in the list). */
    struct RegionSpan
    {
        double startSeconds = 0.0;
        double endSeconds = 0.0;
        juce::String label;
        int markerId = 0;
    };

    /** Longest label kept in a file name. */
    inline constexpr int maxLabelLength = 64;

    /** True when the region has a real span. `WavExportRange` reads `end <= start` as
        "the WHOLE session", so a corrupted marker (`edits.markers` with end <= start)
        must never reach the renderer - that would render hours into one file. */
    inline bool isExportableRegion (const RegionSpan& region) noexcept
    {
        return region.endSeconds > region.startSeconds + 1.0e-9;
    }

    /** The line a SKIPPED (degenerate) region reports. One definition, so the CLI and
        the Markup panel say exactly the same thing - with the label really in it. */
    inline juce::String emptyRegionWarning (const juce::String& label)
    {
        return juce::String ("warning: skipped (empty region) \"") + label + "\"";
    }

    /** Name used when the marker has nothing usable to say. */
    inline constexpr char fallbackRegionLabel[] = "region";

    /** The marker name as a safe, readable file-name label (see the header note).
        The label is NFC-normalised FIRST (FR-MST-3: a name typed on macOS in
        NFD and the same name in NFC must produce the same file name and the
        same report label). Never returns an empty string. */
    inline juce::String sanitizeLabel (const juce::String& rawLabel)
    {
        static const juce::String forbidden = "/\\:*?\"<>|";

        juce::String out;

        for (auto character : nfc::normalize (rawLabel).trim())
        {
            const auto code = (juce::juce_wchar) character;

            if (code < 32 || code == 127 || forbidden.containsChar (code)
                || juce::CharacterFunctions::isWhitespace (code))
            {
                // ONE separator for a space, an illegal character or a control code:
                // a run never survives as "__".
                if (out.isNotEmpty() && ! out.endsWithChar ('_'))
                    out += '_';

                continue;
            }

            out += juce::String::charToString (code);
        }

        out = out.trimCharactersAtStart ("_").trimCharactersAtEnd ("_");

        if (out.length() > maxLabelLength)
            out = out.substring (0, maxLabelLength).trimCharactersAtEnd ("_");

        return out.isEmpty() ? juce::String (fallbackRegionLabel) : out;
    }

    /** `NN_<label>` (no extension): `index` is the region's one-based position.
        Both parts are NFC (the label is expected to come from `sanitizeLabel`). */
    inline juce::String baseFileName (int index, const juce::String& sanitizedLabel)
    {
        return juce::String (juce::jmax (0, index)).paddedLeft ('0', 2) + "_"
               + nfc::normalize (sanitizedLabel);
    }

    /** Collision-free file name for one export run: `base.wav`, then `base-2.wav`,
        `base-3.wav`, ... The chosen name is registered in `usedNames`. Names are
        compared in NFC, so NFD and NFC spellings of the same label collide (and
        get `-2`) instead of producing two visually identical files. */
    inline juce::String uniqueFileName (const juce::String& base, juce::StringArray& usedNames)
    {
        const auto normalizedBase = nfc::normalize (base);
        auto candidate = normalizedBase;
        int suffix = 1;

        auto isUsed = [&usedNames] (const juce::String& name)
        {
            for (const auto& used : usedNames)
                if (nfc::normalize (used).equalsIgnoreCase (name))
                    return true;

            return false;
        };

        while (isUsed (candidate))
            candidate = normalizedBase + "-" + juce::String (++suffix);

        usedNames.add (candidate);
        return candidate + ".wav";
    }
}
