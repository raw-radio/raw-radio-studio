// raw-radio-studio — "Record a concert session" dialog (Epic 9, R2-A3).
//
// A thin view over `ConcertRecordSetup`: destination folder (chosen by the
// caller), concert name/slug, optional duration limit, role preset, and a
// CHECKBOX LIST with one row per device input (`№ входа | [x] писать | роль |
// NN_<role>.wav | пара`), plus all/none/invert, duplicate highlighting, the disk
// preflight and the remaining-time preview. Nothing is recorded until `onAccept`.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>
#include <vector>

#include "studio/ConcertRecordSetup.h"

namespace rrs
{
    class ConcertRecordDialog final : public juce::Component
    {
    public:
        ConcertRecordDialog (ConcertRecordSetup initialSetup,
                             juce::File parentDirectory,
                             std::function<void (const ConcertRecordSetup&)> onAccept);

        static void launch (juce::Component* owner,
                            ConcertRecordSetup setup,
                            juce::File parentDirectory,
                            std::function<void (const ConcertRecordSetup&)> onAccept);

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        class RoleRow;
        friend class RoleRow;

        void applyEditorsToSetup();
        void rebuildRows();
        void refresh ();
        void onRowEdited (int rowIndex);
        void onRowPaired (int rowIndex, bool shouldPair);

        ConcertRecordSetup setup;
        const juce::File parent;
        std::function<void (const ConcertRecordSetup&)> accepted;

        juce::Label title, destinationLabel;
        juce::Label concertLabel { {}, "Concert name" };
        juce::Label slugLabel { {}, "Session folder (a-z, 0-9, -)" };
        juce::Label durationLabel { {}, "Duration limit, min (empty = no limit)" };
        juce::Label presetLabel { {}, "Channel preset" };
        juce::Label inputsLabel { {}, "Inputs to record" };
        juce::Label previewTitle { {}, "Files" };
        juce::Label preview, spaceLabel, errorLabel;

        juce::TextEditor concertEditor, slugEditor, durationEditor, rolesHelp;
        juce::ComboBox presetBox;
        juce::TextButton allButton { "All" }, noneButton { "None" }, invertButton { "Invert" };
        juce::TextButton recordButton { "Record" }, cancelButton { "Cancel" };
        juce::Viewport rowsViewport;
        juce::Component rowsContent;
        std::vector<std::unique_ptr<RoleRow>> rowComponents;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConcertRecordDialog)
    };
}
