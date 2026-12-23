// raw-radio-studio — mastering settings dialog (P4-4, docs/UX_MASTERING_SETTINGS.md).
//
// Modal dialog (440x330, launched through `DialogWindow::LaunchOptions`) with the
// per-session mastering targets: Normalise by LUFS + target, Limit true peak +
// ceiling, a static "Dither: off (24-bit)" line (no toggle, R6-9), the hold-back
// caveat and the CLI scope note, Reset / Cancel / OK. `OK` validates strictly
// (`,` accepted as `.`, no silent clamping) and hands the result to the caller
// through `onAccept`; `false` keeps the dialog open with `Mst_SaveFailed{error}`.
//
// The pure geometry/formatting/validation lives in `ui/MasteringSettingsModel.h`;
// this component only lays out widgets and forwards one gesture to the Session.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

#include "studio/MasteringTargets.h"
#include "ui/MasteringSettingsModel.h"
#include "ui/BrandButton.h"
#include "ui/UiText.h"

namespace rrs
{
    class MasteringSettingsDialog final : public juce::Component
    {
    public:
        using AcceptCallback = std::function<bool (const WavExportMastering&, juce::String& error)>;

        enum class MessageKind
        {
            none,
            plainHint,
            invalidTarget,
            invalidCeiling,
            saveFailed
        };

        enum class FocusTarget
        {
            none,
            root,
            targetEditor,
            ceilingEditor
        };

        MasteringSettingsDialog (const WavExportMastering& initial, AcceptCallback onAccept);

        /** Launches the modal dialog centred on `owner`. Headless (no peer) is a
            no-op: tests construct the component directly or call Session API. */
        static void launch (juce::Component* owner, const WavExportMastering& initial,
                            AcceptCallback onAccept);

        void paint (juce::Graphics&) override;
        void resized() override;
        void visibilityChanged() override;
        bool keyPressed (const juce::KeyPress&) override;

        // --- headless test accessors (message thread only) -------------------
        bool isNormaliseOn() const { return normaliseToggle.getToggleState(); }
        bool isLimitTruePeakOn() const { return ceilingToggle.getToggleState(); }
        juce::String getTargetText() const { return targetEditor.getText(); }
        juce::String getCeilingText() const { return ceilingEditor.getText(); }
        bool isTargetEditorEnabled() const { return targetEditor.isEnabled(); }
        bool isCeilingToggleEnabled() const { return ceilingToggle.isEnabled(); }
        bool isCeilingEditorEnabled() const { return ceilingEditor.isEnabled(); }
        bool isResetButtonEnabled() const { return resetButton.isEnabled(); }
        bool isOkButtonEnabled() const { return okButton.isEnabled(); }
        bool isCancelButtonEnabled() const { return cancelButton.isEnabled(); }
        MessageKind getMessageKind() const noexcept { return messageKind; }
        bool isFocusOrderSpecifiedForTests() const;
        juce::String getMessageText() const { return messageLabel.getText(); }
        bool isMessageError() const noexcept { return messageIsError; }
        masteringui::DialogPhase getPhase() const;
        bool isClosed() const noexcept { return closed; }
        FocusTarget getFocusTarget() const noexcept { return focusTarget; }
        const WavExportMastering& getStoredTargets() const noexcept { return stored; }
        juce::String getDitherText() const { return ditherLabel.getText(); }
        int getToggleControlCountForTests() const;

        void setNormaliseToggleState (bool on);
        void setLimitTruePeakToggleState (bool on);
        void setTargetText (const juce::String& text);
        void setCeilingText (const juce::String& text);
        void pressReset();
        void pressCancel();
        bool pressOk();
        bool simulateReturnKey();

        /** Result of `accept()` in a headless test: true when the dialog closed
            (accepted or no-change), false when it stayed open. */
        bool isInitialFocusTakenForTests() const noexcept { return initialFocusDone; }

    private:
        class DialogToggle final : public juce::ToggleButton
        {
        public:
            void paintButton (juce::Graphics&, bool highlighted, bool down) override;
        };

        void onToggleChanged();
        void onTextEdited();
        WavExportMastering collectTargets (bool& ok, TextKey& errorKey) const;
        void accept();
        void dismiss (int result);
        void refreshUi();
        void clearError();
        void requestFocus (FocusTarget target, juce::Component& component);

        WavExportMastering stored;
        AcceptCallback onAccept;

        juce::Label introLabel;
        DialogToggle normaliseToggle;
        juce::Label targetLabel;
        juce::TextEditor targetEditor;
        juce::Label targetHintLabel;
        DialogToggle ceilingToggle;
        juce::Label ceilingLabel;
        juce::TextEditor ceilingEditor;
        juce::Label ceilingHintLabel;
        juce::Label ditherLabel;
        juce::Label caveatLabel;
        juce::Label scopeLabel;
        juce::Label messageLabel;
        BrandButton resetButton { tr (TextKey::Mst_ResetDefaults) };
        BrandButton cancelButton { tr (TextKey::Common_Cancel) };
        BrandButton okButton { tr (TextKey::Common_Ok), BrandButton::Style::Primary };

        MessageKind errorKind = MessageKind::none;
        MessageKind messageKind = MessageKind::none;
        juce::String saveError;
        bool messageIsError = false;
        bool closed = false;
        bool initialFocusDone = false;
        FocusTarget focusTarget = FocusTarget::none;
        masteringui::DialogLayout layout;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MasteringSettingsDialog)
    };
}
