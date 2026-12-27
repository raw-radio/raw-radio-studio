// raw-radio-studio — export settings dialog (MP3 companion + ID3 tags).
//
// Modal dialog (440x384, launched through `DialogWindow::LaunchOptions`) with
// the per-session export settings: the "Also write MP3 (320 kbps) with mix
// exports" toggle (default ON) and the ID3 tag fields (title, artist, album
// artist, album, genre, year, comment), Reset / Cancel / OK. `OK` validates
// strictly (control chars, <=255, year 4 digits) and hands the result to the
// caller through `onAccept`; false keeps the dialog open with a save error.
// Headless-testable (construct the component directly, same as
// MasteringSettingsDialog).

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

#include "studio/ExportSettings.h"
#include "ui/BrandButton.h"
#include "ui/UiText.h"

namespace rrs
{
    class ExportSettingsDialog final : public juce::Component
    {
    public:
        using AcceptCallback = std::function<bool (const ExportSettings&, juce::String& error)>;

        enum class MessageKind
        {
            none,
            invalidTags,
            saveFailed
        };

        ExportSettingsDialog (const ExportSettings& initial, AcceptCallback onAccept);

        /** Launches the modal dialog centred on `owner`. Headless (no peer) is a
            no-op: tests construct the component directly or call Session API. */
        static void launch (juce::Component* owner, const ExportSettings& initial,
                            AcceptCallback onAccept);

        void paint (juce::Graphics&) override;
        void resized() override;
        bool keyPressed (const juce::KeyPress&) override;

        // --- headless test accessors (message thread only) -------------------
        bool isMp3On() const { return mp3Toggle.getToggleState(); }
        juce::String getTitleText() const { return titleEditor.getText(); }
        juce::String getArtistText() const { return artistEditor.getText(); }
        juce::String getAlbumArtistText() const { return albumArtistEditor.getText(); }
        juce::String getAlbumText() const { return albumEditor.getText(); }
        juce::String getGenreText() const { return genreEditor.getText(); }
        juce::String getYearText() const { return yearEditor.getText(); }
        juce::String getCommentText() const { return commentEditor.getText(); }
        bool isTitleEditorEnabled() const { return titleEditor.isEnabled(); }
        MessageKind getMessageKind() const noexcept { return messageKind; }
        juce::String getMessageText() const { return messageLabel.getText(); }
        bool isMessageError() const noexcept { return messageIsError; }
        bool isClosed() const noexcept { return closed; }
        const ExportSettings& getStoredSettings() const noexcept { return stored; }

        void setMp3ToggleState (bool on);
        void setTitleText (const juce::String& text) { titleEditor.setText (text, juce::dontSendNotification); onTextEdited(); }
        void setArtistText (const juce::String& text) { artistEditor.setText (text, juce::dontSendNotification); onTextEdited(); }
        void setAlbumArtistText (const juce::String& text) { albumArtistEditor.setText (text, juce::dontSendNotification); onTextEdited(); }
        void setAlbumText (const juce::String& text) { albumEditor.setText (text, juce::dontSendNotification); onTextEdited(); }
        void setGenreText (const juce::String& text) { genreEditor.setText (text, juce::dontSendNotification); onTextEdited(); }
        void setYearText (const juce::String& text) { yearEditor.setText (text, juce::dontSendNotification); onTextEdited(); }
        void setCommentText (const juce::String& text) { commentEditor.setText (text, juce::dontSendNotification); onTextEdited(); }
        void pressReset();
        void pressCancel();
        bool pressOk();

    private:
        class DialogToggle final : public juce::ToggleButton
        {
        public:
            void paintButton (juce::Graphics&, bool highlighted, bool down) override;
        };

        void onToggleChanged();
        void onTextEdited();
        void refreshUi();
        ExportSettings collectSettings() const;
        void accept();
        void dismiss (int result);
        void setupEditor (juce::TextEditor& editor, const juce::String& fieldLabel,
                          const juce::String& tip, int focusOrder);

        ExportSettings stored;
        AcceptCallback onAccept;

        juce::Label introLabel;
        DialogToggle mp3Toggle;
        juce::Label titleLabel;
        juce::TextEditor titleEditor;
        juce::Label artistLabel;
        juce::TextEditor artistEditor;
        juce::Label albumArtistLabel;
        juce::TextEditor albumArtistEditor;
        juce::Label albumLabel;
        juce::TextEditor albumEditor;
        juce::Label genreLabel;
        juce::TextEditor genreEditor;
        juce::Label yearLabel;
        juce::TextEditor yearEditor;
        juce::Label commentLabel;
        juce::TextEditor commentEditor;
        juce::Label scopeLabel;
        juce::Label messageLabel;
        BrandButton resetButton { tr (TextKey::Exp_ResetDefaults) };
        BrandButton cancelButton { tr (TextKey::Common_Cancel) };
        BrandButton okButton { tr (TextKey::Common_Ok), BrandButton::Style::Primary };

        MessageKind messageKind = MessageKind::none;
        juce::String errorText;
        bool messageIsError = false;
        bool closed = false;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ExportSettingsDialog)
    };
}
