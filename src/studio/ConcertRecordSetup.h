// raw-radio-studio — concert recording setup model (Epic 9, R2-A3).
//
// Pure, GUI-free state for the "Record a concert session" dialog:
//
//   * one row per DEVICE INPUT (`№ входа | [x] писать | роль | NN_<role>.wav`),
//     so a sparse selection (inputs 1,2,9,10) keeps the hardware mapping while
//     the session channels are numbered 1..N (cm requires `fileName` to start
//     with the 2-digit CHANNEL index — that is the only valid mapping),
//   * optional stereo pairs (two ADJACENT selected inputs edited/played as one
//     strip, while still recorded as two mono files),
//   * the sanitised file-name preview, duplicate/empty/limit validation with the
//     offending row,
//   * the disk preflight (needed vs free) and the remaining-time formatting,
//   * (de)serialisation for persisting the last choice in the app settings.
//
// The dialog is only a view over this model, so the whole flow is unit-testable
// without a display.

#pragma once

#include <juce_core/juce_core.h>

#include <vector>

#include "ConcertRecording.h"

namespace rrs
{
    class ConcertRecordSetup
    {
    public:
        struct ChannelRow
        {
            int hardwareInput = 0;      ///< 1-based device input.
            bool enabled = false;       ///< Selected for this session.
            juce::String role;          ///< Editable, sanitised on preview/request.
            bool paired = false;        ///< Pair with the NEXT row (adjacent input).

            bool operator== (const ChannelRow& o) const noexcept
            {
                return hardwareInput == o.hardwareInput && enabled == o.enabled
                    && role == o.role && paired == o.paired;
            }
        };

        juce::String concert = "Concert";
        juce::String slug;                 ///< Empty -> derived from `concert`.
        double durationMinutes = 0.0;      ///< 0 = no limit (15 min reservation).
        juce::String presetId = "custom";
        std::vector<ChannelRow> rows;      ///< One per device input, in input order.

        //==========================================================================
        static juce::StringArray presetIds();
        static juce::StringArray presetRoles (const juce::String& presetId);
        static juce::StringArray defaultRolesForChannelCount (int channels);

        /** Fills `rows` for a device with `inputs` inputs (all selected); roles
            come from the preset when its size matches, else `mic_1..mic_N`. */
        void configureForDevice (int inputs);

        /** Applies a preset: names the first `preset.size()` rows, selects exactly
            them, and auto-pairs adjacent `*_l`/`*_r` neighbours. `custom` only
            switches the id. */
        void applyPreset (const juce::String& id);

        /** Selects all / none / inverts the selection (pairs are dropped when a
            member stops being selected). */
        void selectAll (bool shouldSelect);
        void invertSelection();

        int getSelectedCount() const;
        /** Selected rows in session order (channel index = position + 1). */
        std::vector<const ChannelRow*> selectedRows() const;

        /** Pair helpers: `rows[index].paired` is only meaningful when the next row
            exists and both are selected. */
        bool setPaired (int rowIndex, bool shouldPair);
        bool isPaired (int rowIndex) const;
        /** Drops pairs whose member disappeared / was deselected. */
        void prunePairs();

        //==========================================================================
        struct Preview
        {
            juce::StringArray fileNames;       ///< `NN_<role>.wav` per session channel.
            juce::StringArray normalisedRoles;
            juce::StringArray warnings;
            juce::String error;                ///< Fatal (empty/duplicate/too many).
            int errorRow = -1;                 ///< Row (index into `rows`) to highlight.
            std::vector<bool> duplicateRows;   ///< Per row: duplicate-role highlight.

            bool isValid() const noexcept { return error.isEmpty() && ! fileNames.isEmpty(); }
        };

        Preview preview() const;

        struct SpaceInfo
        {
            juce::int64 freeBytes = 0;
            juce::int64 neededBytes = 0;
            juce::int64 reserveBytes = 0;
            bool fits = false;
            juce::String message;
        };

        SpaceInfo space (juce::int64 freeBytes) const;

        ConcertSessionRequest makeRequest (const juce::File& parentDirectory,
                                           bool synchronousHashes) const;

        static juce::String formatRemaining (double limitMinutes, double elapsedSeconds);

        //==========================================================================
        /** Settings round-trip (`{"concert":…,"rows":[…]}`). */
        juce::var toVar() const;
        static bool fromVar (const juce::var&, ConcertRecordSetup&, juce::String& error);

    private:
        struct Parsed
        {
            std::vector<ConcertChannel> channels;
            juce::StringArray warnings;
            juce::String error;
            int errorRow = -1;
            std::vector<bool> duplicateRows;
        };

        Parsed parseRoles() const;
    };
}
