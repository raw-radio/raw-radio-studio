// raw-radio-studio — concert recording setup model (Epic 9, R2-A3).
//
// Pure, GUI-free state for the "Record a concert session" dialog: the preset /
// manual roles, the sanitised `NN_<role>.wav` preview, the validation the dialog
// shows inline and the disk preflight (needed vs free). Keeping it out of the
// JUCE component makes the whole flow unit-testable without a display — the
// dialog is only a thin view over this model.

#pragma once

#include <juce_core/juce_core.h>

#include "ConcertRecording.h"

namespace rrs
{
    class ConcertRecordSetup
    {
    public:
        juce::String concert = "Concert";
        juce::String slug;                 ///< Empty -> derived from `concert`.
        double durationMinutes = 0.0;      ///< 0 = no limit (15 min reservation).
        juce::String presetId = "band-18";
        juce::StringArray roles;           ///< One per channel (raw, may need sanitising).

        /** Built-in preset ids, in menu order (`custom` is added by the dialog). */
        static juce::StringArray presetIds();
        /** Roles of a preset (empty for unknown / `custom`). */
        static juce::StringArray presetRoles (const juce::String& presetId);
        /** Roles that fit the open interface (exact preset, else mic_1..mic_N). */
        static juce::StringArray defaultRolesForChannelCount (int channels);

        /** Fills `roles` from `presetId` (no-op for `custom`). */
        void applyPreset (const juce::String& presetId);

        //==========================================================================
        /** What the dialog shows under the role editor. */
        struct Preview
        {
            juce::StringArray fileNames;       ///< `NN_<role>.wav` per channel.
            juce::StringArray normalisedRoles; ///< Sanitised role per channel.
            juce::StringArray warnings;        ///< Non-fatal (role was sanitised).
            juce::String error;                ///< Fatal (empty/duplicate/too many).

            bool isValid() const noexcept { return error.isEmpty() && ! fileNames.isEmpty(); }
        };

        Preview preview() const;

        /** Free-space verdict for the current roles/duration. */
        struct SpaceInfo
        {
            juce::int64 freeBytes = 0;
            juce::int64 neededBytes = 0;
            juce::int64 reserveBytes = 0;
            bool fits = false;
            juce::String message;   ///< Ready to show (Russian/English neutral numbers).
        };

        SpaceInfo space (juce::int64 freeBytes) const;

        /** The request `Session::beginConcertRecording` takes. */
        ConcertSessionRequest makeRequest (const juce::File& parentDirectory,
                                           bool synchronousHashes) const;

        /** `mm:ss` remaining for a take with a limit, or empty when unlimited. */
        static juce::String formatRemaining (double limitMinutes, double elapsedSeconds);

    private:
        struct Parsed
        {
            std::vector<ConcertChannel> channels;
            juce::StringArray warnings;
            juce::String error;
        };

        Parsed parseRoles() const;
    };
}
