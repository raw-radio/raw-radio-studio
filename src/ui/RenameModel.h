// raw-radio-studio — inline renaming of an input role and of a MODEL track name.
//
// The Inputs rows rename in place: a click on the role (left column of an input row) or
// on a track's name opens a `TextEditor` over the label, Enter commits, Esc cancels and
// losing focus CANCELS (a click elsewhere must not silently rename something). Nothing
// on disk is renamed — only the label in the session model, and (for a role) the FUTURE
// `audiofiles/NN_<role>.wav` / take names; files already written stay exactly as they
// are.
//
// The rules are pure and unit-tested here:
//   * a role is sanitised exactly like the record dialog
//     (`ConcertSessionPlan::sanitizeRole`: `[a-z0-9_]`, empty -> `unknown`), must not
//     become `unknown` and must not duplicate another input's role — the same checks the
//     dialog makes, because the role is part of the cm file-name contract;
//   * a track name is trimmed, control characters are dropped, it must not be empty and
//     must not duplicate another track's name.

#pragma once

#include <juce_core/juce_core.h>

#include "studio/ConcertRecording.h"

namespace rrs::rename
{
    struct Result
    {
        bool ok = false;
        /** The value to store (sanitised role / trimmed name). */
        juce::String value;
        /** User-facing reason when `ok` is false. */
        juce::String error;
        /** The typed text had to be changed to be acceptable (tell the operator). */
        bool sanitised = false;
    };

    inline constexpr int maxTrackNameLength = 48;

    /** Role of one input. `otherRoles` are the roles of the OTHER inputs of the session
        (already sanitised): a duplicate would make two channels claim the same name. */
    inline Result checkInputRole (const juce::String& raw, const juce::StringArray& otherRoles)
    {
        Result result;
        const auto trimmed = raw.trim();

        if (trimmed.isEmpty())
        {
            result.error = "A role cannot be empty.";
            return result;
        }

        const auto role = ConcertSessionPlan::sanitizeRole (trimmed);

        if (role.isEmpty() || role == "unknown")
        {
            result.error = "That role has no usable characters (a-z, 0-9).";
            return result;
        }

        for (auto& other : otherRoles)
            if (other.equalsIgnoreCase (role))
            {
                result.error = "Another input already uses \"" + role + "\".";
                return result;
            }

        result.ok = true;
        result.value = role;
        result.sanitised = role != trimmed;
        return result;
    }

    /** Characters `juce::File::createLegalFileName` would rewrite: refusing them keeps the
        take file name mapping back to its track (`_<track>_Take_`, used by recovery). */
    inline juce::String forbiddenTrackNameChars()
    {
        return "\\/:*?\"<>|";
    }

    /** MODEL track name: fully trimmed, ALL control characters removed (not just CR/LF/TAB),
        length bounded (`maxTrackNameLength`), non-empty, unique among the other tracks, and
        free of the characters JUCE would rewrite into `_`. */
    inline Result checkTrackName (const juce::String& raw, const juce::StringArray& otherNames)
    {
        Result result;

        juce::String name;

        for (auto character : raw)
            if (character >= 32 && character != 127)
                name += juce::String::charToString (character);

        // Collapse runs of spaces left behind by the filtering.
        while (name.contains ("  "))
            name = name.replace ("  ", " ");

        name = name.trim();

        // D8: `createLegalFileName` turns these into '_', which breaks the
        // `_<track>_Take_` match used by the orphan-take recovery — refuse, don't rewrite.
        for (auto character : name)
            if (forbiddenTrackNameChars().containsChar (character))
            {
                result.error = "A track name cannot contain \\ / : * ? \" < > |.";
                return result;
            }

        if (name.isEmpty())
        {
            result.error = "A track name cannot be empty.";
            return result;
        }

        if (name.length() > maxTrackNameLength)
            name = name.substring (0, maxTrackNameLength).trim();

        for (auto& other : otherNames)
            if (other.equalsIgnoreCase (name))
            {
                result.error = "Another track already uses \"" + name + "\".";
                return result;
            }

        result.ok = true;
        result.value = name;
        result.sanitised = name != raw;
        return result;
    }

    /** A concert session (live or imported) takes its roles from the cm plan: renaming
        them would break the `audiofiles/NN_<role>.wav` contract of that session. */
    inline bool canEditInputRole (bool concertSession) noexcept
    {
        return ! concertSession;
    }

    inline juce::String roleLockedMessage()
    {
        return "Role is fixed by the concert plan; change it in the record dialog.";
    }
}
