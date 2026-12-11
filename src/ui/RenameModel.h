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

    /** MODEL track name: trimmed, control characters and doubled spaces removed, length
        bounded (`maxTrackNameLength`), non-empty, unique among the other tracks. */
    inline Result checkTrackName (const juce::String& raw, const juce::StringArray& otherNames)
    {
        Result result;

        auto name = raw.removeCharacters ("\r\n\t");
        name = name.replace ("  ", " ").trim();

        // Collapse any remaining runs of spaces (the loop above only handles pairs once).
        while (name.contains ("  "))
            name = name.replace ("  ", " ");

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
