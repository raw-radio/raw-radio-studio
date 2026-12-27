// raw-radio-studio — export settings dialog (see header).

#include "ExportSettingsDialog.h"

#include "BrandColours.h"
#include "BrandFonts.h"
#include "ui/EngineStatusText.h"

namespace rrs
{
    namespace
    {
        constexpr int dialogWidth = 440;
        constexpr int dialogHeight = 384;
        constexpr int pad = 14;
        constexpr int rowHeight = 26;
        constexpr float toggleTickSize = 14.0f;
        constexpr float toggleTextGap = 6.0f;
    }

    //==============================================================================
    void ExportSettingsDialog::DialogToggle::paintButton (juce::Graphics& g,
                                                          bool shouldDrawButtonAsHighlighted,
                                                          bool shouldDrawButtonAsDown)
    {
        if (auto* v4 = dynamic_cast<juce::LookAndFeel_V4*> (&getLookAndFeel()))
        {
            const auto y = ((float) getHeight() - toggleTickSize) * 0.5f;
            v4->drawTickBox (g, *this, 1.0f, y, toggleTickSize, toggleTickSize,
                             getToggleState(), isEnabled(),
                             shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
        }
        else
        {
            g.setColour (findColour (ToggleButton::textColourId));
            g.drawRect (juce::Rectangle<float> (1.0f, ((float) getHeight() - toggleTickSize) * 0.5f,
                                                toggleTickSize, toggleTickSize),
                        1.0f);
        }

        if (hasKeyboardFocus (true))
        {
            g.setColour (brand::accent);
            g.drawRect (getLocalBounds(), 1);
        }

        g.setColour (findColour (ToggleButton::textColourId));
        g.setFont (brand::uiRegular (12.0f));

        auto textArea = getLocalBounds().withTrimmedLeft (
            juce::roundToInt (toggleTickSize + 1.0f + toggleTextGap)).withTrimmedRight (2);
        g.drawFittedText (getButtonText(), textArea, juce::Justification::centredLeft, 1);
    }

    //==============================================================================
    void ExportSettingsDialog::setupEditor (juce::TextEditor& editor,
                                            const juce::String& fieldLabel,
                                            const juce::String& tip, int focusOrder)
    {
        editor.setMultiLine (false, false);
        editor.setReturnKeyStartsNewLine (false);
        editor.setJustification (juce::Justification::centredLeft);
        editor.setFont (brand::uiRegular (12.0f));
        editor.setSelectAllWhenFocused (true);
        editor.setIndents (4, 0);
        editor.setColour (juce::TextEditor::backgroundColourId, brand::bgTertiary);
        editor.setColour (juce::TextEditor::textColourId, brand::textPrimary);
        editor.setColour (juce::TextEditor::outlineColourId, brand::border);
        editor.setColour (juce::TextEditor::focusedOutlineColourId, brand::accent);
        editor.setColour (juce::TextEditor::highlightColourId, brand::accentMuted);
        editor.setColour (juce::TextEditor::highlightedTextColourId, brand::textPrimary);
        editor.setTooltip (tip);
        editor.setTitle (fieldLabel);
        editor.setDescription (tip);
        editor.onTextChange = [this] { onTextEdited(); };
        editor.onReturnKey = [this] { accept(); };
        editor.setExplicitFocusOrder (focusOrder);
        addAndMakeVisible (editor);
    }

    ExportSettingsDialog::ExportSettingsDialog (const ExportSettings& initial,
                                                AcceptCallback callback)
        : stored (initial)
        , onAccept (std::move (callback))
    {
        setSize (dialogWidth, dialogHeight);
        setWantsKeyboardFocus (true);
        setTitle (tr (TextKey::Exp_DialogTitle));

        introLabel.setText (tr (TextKey::Exp_Intro), juce::dontSendNotification);
        introLabel.setFont (brand::uiRegular (12.0f));
        introLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        introLabel.setJustificationType (juce::Justification::centredLeft);
        introLabel.setMinimumHorizontalScale (1.0f);
        introLabel.setWantsKeyboardFocus (false);
        addAndMakeVisible (introLabel);

        mp3Toggle.setButtonText (tr (TextKey::Exp_Mp3Toggle));
        mp3Toggle.setToggleState (stored.mp3Enabled, juce::dontSendNotification);
        mp3Toggle.setTooltip (tr (TextKey::Exp_Mp3Tip));
        mp3Toggle.setTitle (tr (TextKey::Exp_Mp3Toggle));
        mp3Toggle.setColour (juce::ToggleButton::textColourId, brand::textPrimary);
        mp3Toggle.setColour (juce::ToggleButton::tickColourId, brand::accent);
        mp3Toggle.setColour (juce::ToggleButton::tickDisabledColourId, brand::border);
        mp3Toggle.onClick = [this] { onToggleChanged(); };
        mp3Toggle.setExplicitFocusOrder (1);
        addAndMakeVisible (mp3Toggle);

        auto addField = [this] (juce::Label& label, const juce::TextEditor& editorRef,
                                TextKey labelKey)
        {
            label.setText (tr (labelKey), juce::dontSendNotification);
            label.setFont (brand::uiRegular (12.0f));
            label.setColour (juce::Label::textColourId, brand::textSecondary);
            label.setJustificationType (juce::Justification::centredRight);
            label.setMinimumHorizontalScale (1.0f);
            label.setWantsKeyboardFocus (false);
            addAndMakeVisible (label);
            juce::ignoreUnused (editorRef);
        };

        addField (titleLabel, titleEditor, TextKey::Exp_TitleField);
        setupEditor (titleEditor, tr (TextKey::Exp_TitleField), tr (TextKey::Exp_TitleTip), 2);
        titleEditor.setText (stored.tags.title, juce::dontSendNotification);

        addField (artistLabel, artistEditor, TextKey::Exp_ArtistField);
        setupEditor (artistEditor, tr (TextKey::Exp_ArtistField), tr (TextKey::Exp_ArtistField), 3);
        artistEditor.setText (stored.tags.artist, juce::dontSendNotification);

        addField (albumArtistLabel, albumArtistEditor, TextKey::Exp_AlbumArtistField);
        setupEditor (albumArtistEditor, tr (TextKey::Exp_AlbumArtistField),
                     tr (TextKey::Exp_AlbumArtistField), 4);
        albumArtistEditor.setText (stored.tags.albumArtist, juce::dontSendNotification);

        addField (albumLabel, albumEditor, TextKey::Exp_AlbumField);
        setupEditor (albumEditor, tr (TextKey::Exp_AlbumField), tr (TextKey::Exp_AlbumField), 5);
        albumEditor.setText (stored.tags.album, juce::dontSendNotification);

        addField (genreLabel, genreEditor, TextKey::Exp_GenreField);
        setupEditor (genreEditor, tr (TextKey::Exp_GenreField), tr (TextKey::Exp_GenreField), 6);
        genreEditor.setText (stored.tags.genre, juce::dontSendNotification);

        addField (yearLabel, yearEditor, TextKey::Exp_YearField);
        setupEditor (yearEditor, tr (TextKey::Exp_YearField), tr (TextKey::Exp_YearTip), 7);
        yearEditor.setText (stored.tags.year, juce::dontSendNotification);

        addField (commentLabel, commentEditor, TextKey::Exp_CommentField);
        setupEditor (commentEditor, tr (TextKey::Exp_CommentField),
                     tr (TextKey::Exp_CommentField), 8);
        commentEditor.setText (stored.tags.comment, juce::dontSendNotification);

        scopeLabel.setText (tr (TextKey::Exp_ScopeNote), juce::dontSendNotification);
        scopeLabel.setFont (brand::uiRegular (11.0f));
        scopeLabel.setColour (juce::Label::textColourId, brand::textTertiary);
        scopeLabel.setJustificationType (juce::Justification::topLeft);
        scopeLabel.setMinimumHorizontalScale (0.5f);
        scopeLabel.setInterceptsMouseClicks (false, false);
        scopeLabel.setWantsKeyboardFocus (false);
        addAndMakeVisible (scopeLabel);

        messageLabel.setText (juce::String(), juce::dontSendNotification);
        messageLabel.setFont (brand::uiRegular (11.0f));
        messageLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        messageLabel.setJustificationType (juce::Justification::centredLeft);
        messageLabel.setMinimumHorizontalScale (0.5f);
        messageLabel.setInterceptsMouseClicks (false, false);
        messageLabel.setWantsKeyboardFocus (false);
        addAndMakeVisible (messageLabel);

        resetButton.setTooltip (tr (TextKey::Exp_ResetTip));
        resetButton.onClick = [this] { pressReset(); };
        resetButton.setExplicitFocusOrder (9);
        addAndMakeVisible (resetButton);

        cancelButton.onClick = [this] { pressCancel(); };
        cancelButton.setExplicitFocusOrder (10);
        addAndMakeVisible (cancelButton);

        okButton.onClick = [this] { accept(); };
        okButton.setExplicitFocusOrder (11);
        addAndMakeVisible (okButton);

        refreshUi();
    }

    //==============================================================================
    void ExportSettingsDialog::launch (juce::Component* owner, const ExportSettings& initial,
                                       AcceptCallback onAccept)
    {
        if (owner == nullptr || owner->getPeer() == nullptr)
            return;

        juce::DialogWindow::LaunchOptions options;
        options.dialogTitle = tr (TextKey::Exp_DialogTitle);
        options.dialogBackgroundColour = brand::bgPanel;
        options.componentToCentreAround = owner;
        options.useNativeTitleBar = true;
        options.resizable = false;
        options.escapeKeyTriggersCloseButton = true;
        options.content.setOwned (new ExportSettingsDialog (initial, std::move (onAccept)));
        options.launchAsync();
    }

    void ExportSettingsDialog::paint (juce::Graphics& g)
    {
        g.fillAll (brand::bgPanel);
    }

    void ExportSettingsDialog::resized()
    {
        auto area = getLocalBounds().reduced (pad, 10);

        introLabel.setBounds (area.removeFromTop (16));
        area.removeFromTop (6);

        mp3Toggle.setBounds (area.removeFromTop (22));
        area.removeFromTop (8);

        auto layoutRow = [&area] (juce::Label& label, juce::TextEditor& editor)
        {
            auto row = area.removeFromTop (rowHeight);
            label.setBounds (row.removeFromLeft (120).reduced (0, 2));
            editor.setBounds (row.reduced (0, 2));
        };

        layoutRow (titleLabel, titleEditor);
        layoutRow (artistLabel, artistEditor);
        layoutRow (albumArtistLabel, albumArtistEditor);
        layoutRow (albumLabel, albumEditor);
        layoutRow (genreLabel, genreEditor);
        layoutRow (yearLabel, yearEditor);
        layoutRow (commentLabel, commentEditor);

        area.removeFromTop (4);
        scopeLabel.setBounds (area.removeFromTop (26));
        messageLabel.setBounds (area.removeFromTop (20));

        auto buttons = area.removeFromBottom (30);
        resetButton.setBounds (buttons.removeFromLeft (150));
        okButton.setBounds (buttons.removeFromRight (80));
        buttons.removeFromRight (8);
        cancelButton.setBounds (buttons.removeFromRight (80));
    }

    bool ExportSettingsDialog::keyPressed (const juce::KeyPress& key)
    {
        if (key == juce::KeyPress (juce::KeyPress::returnKey))
        {
            accept();
            return true;
        }

        return false;
    }

    void ExportSettingsDialog::onToggleChanged()
    {
        refreshUi();
    }

    void ExportSettingsDialog::onTextEdited()
    {
        messageKind = MessageKind::none;
        errorText.clear();
        refreshUi();
    }

    void ExportSettingsDialog::refreshUi()
    {
        const bool editing = mp3Toggle.getToggleState();
        titleEditor.setEnabled (editing);
        artistEditor.setEnabled (editing);
        albumArtistEditor.setEnabled (editing);
        albumEditor.setEnabled (editing);
        genreEditor.setEnabled (editing);
        yearEditor.setEnabled (editing);
        commentEditor.setEnabled (editing);

        juce::String message;
        bool error = false;

        if (messageKind == MessageKind::invalidTags)
        {
            message = tr (TextKey::Exp_InvalidTags, { { "error", errorText } });
            error = true;
        }
        else if (messageKind == MessageKind::saveFailed)
        {
            message = tr (TextKey::Exp_SaveFailed,
                          { { "error", localizeEngineMessage (errorText) } });
            error = true;
        }

        messageIsError = error;
        messageLabel.setColour (juce::Label::textColourId,
                                error ? brand::errorText : brand::textSecondary);
        messageLabel.setText (message, juce::dontSendNotification);
        repaint();
    }

    ExportSettings ExportSettingsDialog::collectSettings() const
    {
        ExportSettings out;
        out.mp3Enabled = mp3Toggle.getToggleState();
        out.tags.title = titleEditor.getText();
        out.tags.artist = artistEditor.getText();
        out.tags.albumArtist = albumArtistEditor.getText();
        out.tags.album = albumEditor.getText();
        out.tags.genre = genreEditor.getText();
        out.tags.year = yearEditor.getText();
        out.tags.comment = commentEditor.getText();
        return out;
    }

    void ExportSettingsDialog::accept()
    {
        if (closed)
            return;

        auto settings = collectSettings();
        juce::String error;

        // With MP3 OFF the tag fields are disabled and no tags are written:
        // the dialog must still be able to save/close even if the stored tag
        // text is invalid. Validation applies only when MP3 is ON.
        if (settings.mp3Enabled && ! exportsettings::validate (settings, error))
        {
            messageKind = MessageKind::invalidTags;
            errorText = error;
            refreshUi();
            return;
        }

        if (exportsettings::sameSettings (stored, settings))
        {
            dismiss (0);
            return;
        }

        if (onAccept != nullptr && ! onAccept (settings, error))
        {
            messageKind = MessageKind::saveFailed;
            errorText = error;
            refreshUi();
            return;
        }

        dismiss (1);
    }

    void ExportSettingsDialog::dismiss (int result)
    {
        if (closed)
            return;

        closed = true;

        if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
            window->exitModalState (result);
    }

    bool ExportSettingsDialog::pressOk()
    {
        accept();
        return closed;
    }

    void ExportSettingsDialog::pressCancel()
    {
        dismiss (0);
    }

    void ExportSettingsDialog::pressReset()
    {
        const auto defaults = exportsettings::defaultSettings();
        mp3Toggle.setToggleState (defaults.mp3Enabled, juce::dontSendNotification);
        titleEditor.setText (defaults.tags.title, juce::dontSendNotification);
        artistEditor.setText (defaults.tags.artist, juce::dontSendNotification);
        albumArtistEditor.setText (defaults.tags.albumArtist, juce::dontSendNotification);
        albumEditor.setText (defaults.tags.album, juce::dontSendNotification);
        genreEditor.setText (defaults.tags.genre, juce::dontSendNotification);
        yearEditor.setText (defaults.tags.year, juce::dontSendNotification);
        commentEditor.setText (defaults.tags.comment, juce::dontSendNotification);
        messageKind = MessageKind::none;
        errorText.clear();
        refreshUi();
    }

    void ExportSettingsDialog::setMp3ToggleState (bool on)
    {
        mp3Toggle.setToggleState (on, juce::dontSendNotification);
        onToggleChanged();
    }
}
