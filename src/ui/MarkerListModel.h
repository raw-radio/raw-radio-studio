// raw-radio-studio — pure model of the Markup panel's marker/region list.
//
// The panel itself (list rows, inline editing, Delete) is a GUI component; this
// header is the part that can be unit-tested without JUCE GUI or a Tracktion
// session: it turns `Session::getMarkers()` into display rows and it owns the
// time format/parse and the name/time validation the rows edit with.
//
// It deliberately does NOT include `Session.h` (that header pulls the whole
// engine into every test that only wants to check a string round-trip). The
// input is `rrs::markers::Entry`, whose fields are exactly the ones a
// `Session::MarkerInfo` carries — the caller copies them across field by field,
// one line per field — so there is no cycle and no engine dependency here.
//
// Conventions this file fixes (P1/P4):
//   * rows are sorted by start time and, for equal starts, by marker ID — a total
//     order, so rows do not shuffle between rebuilds;
//   * a point marker shows no duration at all; a region shows its length;
//   * the time format is the playhead's (`MM:SS.mmm`, `HH:MM:SS.mmm` from an
//     hour up) — one format for the row, the editor and the typed value, so a
//     value read from a row can be typed back unchanged (round-trip).

#pragma once

#include <juce_core/juce_core.h>

#include "ui/UiText.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace rrs::markers
{
    /** Longest accepted marker/region name. Long enough for a song title with a
        guest, short enough to stay readable on the ruler's flag. */
    inline constexpr int maxNameLength = 64;

    /** One marker/region as the model receives it. Field-for-field the same as
        `Session::MarkerInfo` (callers copy across; see the note above). */
    struct Entry
    {
        int markerId = 0;
        juce::String name;
        bool isRegion = false;
        double startSeconds = 0.0;
        double endSeconds = 0.0;
    };

    /** One display row of the panel's list. */
    struct Row
    {
        /** Stable identity: the engine marker ID, not the row index (the list is
            re-sorted as soon as a time is edited). */
        int markerId = 0;
        juce::String name;
        bool isRegion = false;
        double startSeconds = 0.0;
        /** Region end; for a point this equals `startSeconds` (its one sample is
            not a length the operator cares about). */
        double endSeconds = 0.0;
        /** Region length in seconds; 0 for a point. */
        double lengthSeconds = 0.0;
        /** `format (startSeconds)` — what the time column shows. */
        juce::String timeText;
        /** `format (lengthSeconds)` for a region, empty for a point (P1: a marker
            has no duration to show). */
        juce::String lengthText;
    };

    //==============================================================================
    /** `MM:SS.mmm`, or `HH:MM:SS.mmm` from an hour up. Same millisecond precision
        as the playhead label (`MainComponent::formatTime`); negatives clamp to 0. */
    inline juce::String format (double seconds)
    {
        const auto totalMs = (juce::int64) std::llround (juce::jmax (0.0, seconds) * 1000.0);
        const auto ms = (int) (totalMs % 1000);
        const auto totalSeconds = totalMs / 1000;
        const auto secs = (int) (totalSeconds % 60);
        const auto totalMinutes = totalSeconds / 60;
        const auto mins = (int) (totalMinutes % 60);
        const auto hours = (int) (totalMinutes / 60);

        auto two = [] (int value) { return juce::String (value).paddedLeft ('0', 2); };

        const auto tail = two (secs) + "." + juce::String (ms).paddedLeft ('0', 3);

        if (hours > 0)
            return juce::String (hours) + ":" + two (mins) + ":" + tail;

        return two (mins) + ":" + tail;
    }

    /** Parses a typed time. Accepts `MM:SS[.mmm]`, `HH:MM:SS[.mmm]` and bare
        seconds (`125`, `125.4`). Anything else, a negative value and an
        out-of-range field (`MM:SS` with `SS >= 60`) is an error — the panel shows
        `error` and keeps the old value, so a typo can never move a marker to an
        arbitrary place. */
    struct TimeResult
    {
        bool ok = false;
        double seconds = 0.0;
        juce::String error;
    };

    inline TimeResult parseTime (const juce::String& text)
    {
        TimeResult result;

        const auto trimmed = text.trim();

        if (trimmed.isEmpty())
        {
            result.error = tr (TextKey::Marker_EnterTime);
            return result;
        }

        juce::StringArray parts;
        parts.addTokens (trimmed, ":", "");

        if (parts.size() > 3)
        {
            result.error = tr (TextKey::Marker_UseTimeFormat);
            return result;
        }

        // Every component must be a non-negative decimal number; the last one may
        // carry the fraction (`.mmm`), the others must be whole (`getDoubleValue()`
        // alone would turn garbage into 0, so the characters are checked first).
        auto isDecimal = [] (const juce::String& part)
        {
            if (part.isEmpty() || ! part.containsOnly ("0123456789.")
                || part.startsWithChar ('.') || part.endsWithChar ('.'))
                return false;

            return part.indexOfChar ('.') == part.lastIndexOfChar ('.');
        };

        auto isWhole = [] (const juce::String& part)
        {
            return part.isNotEmpty() && part.containsOnly ("0123456789");
        };

        juce::Array<double> values;

        for (int i = 0; i < parts.size(); ++i)
        {
            const auto part = parts[i].trim();
            const bool isLast = i == parts.size() - 1;

            if (! (isLast ? isDecimal (part) : isWhole (part)))
            {
                result.error = tr (TextKey::Marker_NotATime);
                return result;
            }

            const auto value = part.getDoubleValue();

            if (! isLast && value >= 60.0)
            {
                result.error = tr (TextKey::Marker_MinSecBelow60);
                return result;
            }

            if (isLast && parts.size() > 1 && value >= 60.0)
            {
                result.error = tr (TextKey::Marker_SecBelow60);
                return result;
            }

            values.add (value);
        }

        if (values.size() == 1)
        {
            result.seconds = values[0];
        }
        else if (values.size() == 2)
        {
            result.seconds = values[0] * 60.0 + values[1];
        }
        else
        {
            result.seconds = values[0] * 3600.0 + values[1] * 60.0 + values[2];
        }

        result.ok = true;
        return result;
    }

    //==============================================================================
    /** The name to store, or the reason the typed one was refused. Trimmed; empty
        and over-long names are errors rather than silent rewrites, so the operator
        always sees what was stored. */
    struct NameResult
    {
        bool ok = false;
        juce::String value;
        juce::String error;
    };

    inline NameResult checkName (const juce::String& raw, const juce::String& originalName = {})
    {
        NameResult result;

        const auto trimmed = raw.trim();

        if (trimmed.isEmpty())
        {
            result.error = tr (TextKey::Marker_NameRequired);
            return result;
        }

        // An UNCHANGED name always passes: a cm-imported label may be longer than the
        // panel's own limit, and re-saving the row must not refuse to keep the name it
        // already had (the operator would be unable to edit a time without renaming).
        if (originalName.isNotEmpty() && trimmed == originalName.trim())
        {
            result.ok = true;
            result.value = trimmed;
            return result;
        }

        if (trimmed.length() > maxNameLength)
        {
            result.error = tr (TextKey::Marker_NameTooLong, { { "n", juce::String (maxNameLength) } });
            return result;
        }

        result.ok = true;
        result.value = trimmed;
        return result;
    }

    /** A region needs a span of at least one sample — the SAME gate `Session::addRegion`
        applies (both round `|end - start| * sampleRate` to whole samples and require
        >= 1), so the panel can grey "Make region" out on exactly what the session would
        refuse. */
    inline bool isUsableRegionSpan (double startSeconds, double endSeconds, double sampleRate)
    {
        if (sampleRate <= 0.0)
            return false;

        return std::llround (std::abs (endSeconds - startSeconds) * sampleRate) >= 1;
    }

    //==============================================================================
    /** The "delete" keys the Markup panel's P5 gate accepts. A GUI-free enum on
        purpose: the panel maps `juce::KeyPress` to it, so the gate stays unit-testable
        without linking the gui module (whose delete-key code is platform specific). */
    enum class DeleteKeyKind
    {
        none,
        deleteForward,
        backspace
    };

    /** P5 gate, pure and in the SAME order the panel applies it: a modified key is
        never taken (Cmd/Ctrl+Delete is "remove track"), a non-delete key is not ours,
        and the key is consumed only while the panel OWNS the focus, no inline editor is
        open and a row is selected. Otherwise the key must reach the clip shortcuts
        unchanged. */
    inline bool shouldTakeDelete (DeleteKeyKind key, bool hasFocus, bool hasSelection,
                                  bool inlineEditActive, bool anyModifierDown) noexcept
    {
        if (anyModifierDown)
            return false;

        if (key == DeleteKeyKind::none)
            return false;

        if (! hasFocus)
            return false;

        if (inlineEditActive)
            return false;

        return hasSelection;
    }

    //==============================================================================
    /** The panel's rows: sorted by start time and, for equal starts, by marker ID
        (`getMarkers()` only orders by position, so a stable sort over it would still be
        input-order dependent — the ID is the engine's own identity and makes the order
        total and reproducible). Each row carries its formatted columns. */
    inline std::vector<Row> buildRows (const std::vector<Entry>& markers)
    {
        std::vector<Row> rows;
        rows.reserve (markers.size());

        for (auto& marker : markers)
        {
            Row row;
            row.markerId = marker.markerId;
            row.name = marker.name;
            row.isRegion = marker.isRegion;
            row.startSeconds = juce::jmax (0.0, marker.startSeconds);
            // A point's end is start + one sample in the engine; the list reports the
            // start instead and shows no duration (P1).
            row.endSeconds = marker.isRegion ? juce::jmax (row.startSeconds, marker.endSeconds)
                                             : row.startSeconds;
            row.lengthSeconds = marker.isRegion ? row.endSeconds - row.startSeconds : 0.0;
            row.timeText = format (row.startSeconds);
            row.lengthText = marker.isRegion ? format (row.lengthSeconds) : juce::String();
            rows.push_back (std::move (row));
        }

        std::sort (rows.begin(), rows.end(),
                   [] (const Row& a, const Row& b)
                   {
                       if (a.startSeconds != b.startSeconds)
                           return a.startSeconds < b.startSeconds;

                       return a.markerId < b.markerId;
                   });

        return rows;
    }
}
