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
#include "ui/UiText.h"

namespace rrs
{
    /** What the dialog asks the host to do with an accepted setup:
        `openOnly` prepares the session/channels/files without rolling the take
        (FR-CAP-28), `recordNow` prepares and immediately starts recording. */
    enum class ConcertDialogAction
    {
        openOnly,
        recordNow
    };

    class ConcertRecordDialog final : public juce::Component
    {
    public:
        ConcertRecordDialog (ConcertRecordSetup initialSetup,
                             juce::File parentDirectory,
                             std::function<void (const ConcertRecordSetup&, ConcertDialogAction)> onAccept);
        ~ConcertRecordDialog() override;

        static void launch (juce::Component* owner,
                            ConcertRecordSetup setup,
                            juce::File parentDirectory,
                            std::function<void (const ConcertRecordSetup&, ConcertDialogAction)> onAccept);

        void paint (juce::Graphics&) override;
        void resized() override;
        bool keyPressed (const juce::KeyPress&) override;

        /** Test seam (P0.5b-3): the localised problems line. */
        juce::String getErrorTextForTest() const { return errorLabel.getText(); }

    private:
        class RoleRow;
        friend class RoleRow;

        void accept (ConcertDialogAction action);
        void applyEditorsToSetup();
        void rebuildRows();
        void refresh ();
        void onRowEdited (int rowIndex);
        void onRowPaired (int rowIndex, bool shouldPair);

        ConcertRecordSetup setup;
        const juce::File parent;
        std::function<void (const ConcertRecordSetup&, ConcertDialogAction)> accepted;

        juce::Label title, destinationLabel;
        juce::Label concertLabel { {}, tr (TextKey::Concert_NameLabel) };
        juce::Label slugLabel { {}, tr (TextKey::Concert_SlugLabel) };
        juce::Label durationLabel { {}, tr (TextKey::Concert_DurationLabel) };
        juce::Label presetLabel { {}, tr (TextKey::Concert_PresetLabel) };
        juce::Label inputsLabel { {}, tr (TextKey::Concert_InputsLabel) };
        juce::Label previewTitle { {}, tr (TextKey::Concert_FilesLabel) };
        juce::Label preview, spaceLabel, errorLabel;

        juce::TextEditor concertEditor, slugEditor, durationEditor, rolesHelp;
        juce::ComboBox presetBox;
        juce::TextButton allButton { tr (TextKey::Concert_All) }, noneButton { tr (TextKey::Concert_None) }, invertButton { tr (TextKey::Concert_Invert) };
        juce::TextButton openButton { tr (TextKey::Concert_OpenButton) };
        juce::TextButton recordButton { tr (TextKey::Concert_RecordButton) }, cancelButton { tr (TextKey::Common_Cancel) };
        juce::Viewport rowsViewport;
        juce::Component rowsContent;
        std::vector<std::unique_ptr<RoleRow>> rowComponents;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConcertRecordDialog)
    };
}
