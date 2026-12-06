// raw-radio-studio — "Record a concert session" dialog (Epic 9, R2-A3).
//
// A thin view over `ConcertRecordSetup`: destination folder (chosen by the
// caller), concert name/slug, optional duration limit, role preset or a manual
// role list, the `NN_<role>.wav` preview, validation and the disk preflight. The
// dialog never starts anything itself — `onAccept` receives the validated setup
// and MainComponent runs `Session::beginConcertRecording`.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "studio/ConcertRecordSetup.h"

namespace rrs
{
    class ConcertRecordDialog final : public juce::Component
    {
    public:
        ConcertRecordDialog (ConcertRecordSetup initialSetup,
                             juce::File parentDirectory,
                             std::function<void (const ConcertRecordSetup&)> onAccept);

        /** Shows the dialog modally over `owner`; `onAccept` runs only when the
            setup is valid and the disk preflight passes. */
        static void launch (juce::Component* owner,
                            ConcertRecordSetup setup,
                            juce::File parentDirectory,
                            std::function<void (const ConcertRecordSetup&)> onAccept);

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        void applyEditorsToSetup();
        void refresh ();

        ConcertRecordSetup setup;
        const juce::File parent;
        std::function<void (const ConcertRecordSetup&)> accepted;

        juce::Label title;
        juce::Label destinationLabel;
        juce::Label concertLabel { {}, "Concert name" };
        juce::Label slugLabel { {}, "Session folder (a-z, 0-9, -)" };
        juce::Label durationLabel { {}, "Duration limit, min (empty = no limit)" };
        juce::Label presetLabel { {}, "Channel preset" };
        juce::Label rolesLabel { {}, "Roles (comma separated, one per channel)" };
        juce::Label previewTitle { {}, "Files" };
        juce::Label preview;
        juce::Label spaceLabel;
        juce::Label errorLabel;

        juce::TextEditor concertEditor;
        juce::TextEditor slugEditor;
        juce::TextEditor durationEditor;
        juce::ComboBox presetBox;
        juce::TextEditor rolesEditor;
        juce::TextButton recordButton { "Record" };
        juce::TextButton cancelButton { "Cancel" };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConcertRecordDialog)
    };
}
