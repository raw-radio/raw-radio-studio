// raw-radio-studio — mastering settings dialog (P4-4).

#include "MasteringSettingsDialog.h"

#include "BrandColours.h"
#include "BrandFonts.h"
#include "ui/EngineStatusText.h"

namespace rrs
{
    namespace
    {
        constexpr float toggleTickSize = 14.0f;
        constexpr float toggleTextGap = 6.0f;
    }

    //==============================================================================
    void MasteringSettingsDialog::DialogToggle::paintButton (juce::Graphics& g,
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
    MasteringSettingsDialog::MasteringSettingsDialog (const WavExportMastering& initial,
                                                      AcceptCallback callback)
        : stored (masteringtargets::canonicalize (initial))
        , onAccept (std::move (callback))
    {
        setSize (masteringui::dialogWidth, masteringui::dialogHeight);
        setWantsKeyboardFocus (true);
        setTitle (tr (TextKey::Mst_DialogTitle));

        introLabel.setText (tr (TextKey::Mst_Intro), juce::dontSendNotification);
        introLabel.setFont (brand::uiRegular (12.0f));
        introLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        introLabel.setJustificationType (juce::Justification::centredLeft);
        introLabel.setMinimumHorizontalScale (1.0f);
        introLabel.setWantsKeyboardFocus (false);
        addAndMakeVisible (introLabel);

        normaliseToggle.setButtonText (tr (TextKey::Mst_NormaliseLabel));
        normaliseToggle.setToggleState (stored.normaliseByLUFS, juce::dontSendNotification);
        normaliseToggle.setTooltip (tr (TextKey::Mst_NormaliseTip));
        normaliseToggle.setTitle (tr (TextKey::Mst_NormaliseLabel));
        normaliseToggle.setColour (juce::ToggleButton::textColourId, brand::textPrimary);
        normaliseToggle.setColour (juce::ToggleButton::tickColourId, brand::accent);
        normaliseToggle.setColour (juce::ToggleButton::tickDisabledColourId, brand::border);
        normaliseToggle.onClick = [this] { onToggleChanged(); };
        normaliseToggle.setExplicitFocusOrder (1);
        addAndMakeVisible (normaliseToggle);

        targetLabel.setText (tr (TextKey::Mst_TargetField), juce::dontSendNotification);
        targetLabel.setFont (brand::uiRegular (12.0f));
        targetLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        targetLabel.setJustificationType (juce::Justification::centredRight);
        targetLabel.setMinimumHorizontalScale (1.0f);
        targetLabel.setWantsKeyboardFocus (false);
        addAndMakeVisible (targetLabel);

        targetEditor.setMultiLine (false, false);
        targetEditor.setReturnKeyStartsNewLine (false);
        targetEditor.setJustification (juce::Justification::centred);
        targetEditor.setFont (brand::monoRegular (12.0f));
        targetEditor.setSelectAllWhenFocused (true);
        targetEditor.setIndents (2, 0);
        targetEditor.setColour (juce::TextEditor::backgroundColourId, brand::bgTertiary);
        targetEditor.setColour (juce::TextEditor::textColourId, brand::textPrimary);
        targetEditor.setColour (juce::TextEditor::outlineColourId, brand::border);
        targetEditor.setColour (juce::TextEditor::focusedOutlineColourId, brand::accent);
        targetEditor.setColour (juce::TextEditor::highlightColourId, brand::accentMuted);
        targetEditor.setColour (juce::TextEditor::highlightedTextColourId, brand::textPrimary);
        targetEditor.setTooltip (tr (TextKey::Mst_TargetTip));
        targetEditor.setTitle (tr (TextKey::Mst_TargetField));
        targetEditor.setDescription (tr (TextKey::Mst_TargetTip));
        targetEditor.setText (masteringui::formatMasteringValue (stored.normaliseToLevelDb),
                              juce::dontSendNotification);
        targetEditor.onTextChange = [this] { onTextEdited(); };
        targetEditor.onReturnKey = [this] { accept(); };
        targetEditor.setExplicitFocusOrder (2);
        addAndMakeVisible (targetEditor);

        targetHintLabel.setText (tr (TextKey::Mst_TargetRange), juce::dontSendNotification);
        targetHintLabel.setFont (brand::monoRegular (10.0f));
        targetHintLabel.setColour (juce::Label::textColourId, brand::textTertiary);
        targetHintLabel.setJustificationType (juce::Justification::centredRight);
        targetHintLabel.setWantsKeyboardFocus (false);
        addAndMakeVisible (targetHintLabel);

        ceilingToggle.setButtonText (tr (TextKey::Mst_CeilingLabel));
        ceilingToggle.setToggleState (stored.limitTruePeak, juce::dontSendNotification);
        ceilingToggle.setTooltip (tr (TextKey::Mst_CeilingTip));
        ceilingToggle.setTitle (tr (TextKey::Mst_CeilingLabel));
        ceilingToggle.setColour (juce::ToggleButton::textColourId, brand::textPrimary);
        ceilingToggle.setColour (juce::ToggleButton::tickColourId, brand::accent);
        ceilingToggle.setColour (juce::ToggleButton::tickDisabledColourId, brand::border);
        ceilingToggle.onClick = [this] { onToggleChanged(); };
        ceilingToggle.setExplicitFocusOrder (3);
        addAndMakeVisible (ceilingToggle);

        ceilingLabel.setText (tr (TextKey::Mst_CeilingField), juce::dontSendNotification);
        ceilingLabel.setFont (brand::uiRegular (12.0f));
        ceilingLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        ceilingLabel.setJustificationType (juce::Justification::centredRight);
        ceilingLabel.setMinimumHorizontalScale (1.0f);
        ceilingLabel.setWantsKeyboardFocus (false);
        addAndMakeVisible (ceilingLabel);

        ceilingEditor.setMultiLine (false, false);
        ceilingEditor.setReturnKeyStartsNewLine (false);
        ceilingEditor.setJustification (juce::Justification::centred);
        ceilingEditor.setFont (brand::monoRegular (12.0f));
        ceilingEditor.setSelectAllWhenFocused (true);
        ceilingEditor.setIndents (2, 0);
        ceilingEditor.setColour (juce::TextEditor::backgroundColourId, brand::bgTertiary);
        ceilingEditor.setColour (juce::TextEditor::textColourId, brand::textPrimary);
        ceilingEditor.setColour (juce::TextEditor::outlineColourId, brand::border);
        ceilingEditor.setColour (juce::TextEditor::focusedOutlineColourId, brand::accent);
        ceilingEditor.setColour (juce::TextEditor::highlightColourId, brand::accentMuted);
        ceilingEditor.setColour (juce::TextEditor::highlightedTextColourId, brand::textPrimary);
        ceilingEditor.setTooltip (tr (TextKey::Mst_CeilingFieldTip));
        ceilingEditor.setTitle (tr (TextKey::Mst_CeilingField));
        ceilingEditor.setDescription (tr (TextKey::Mst_CeilingFieldTip));
        ceilingEditor.setText (masteringui::formatMasteringValue (stored.truePeakCeilingDb),
                               juce::dontSendNotification);
        ceilingEditor.onTextChange = [this] { onTextEdited(); };
        ceilingEditor.onReturnKey = [this] { accept(); };
        ceilingEditor.setExplicitFocusOrder (4);
        addAndMakeVisible (ceilingEditor);

        ceilingHintLabel.setText (tr (TextKey::Mst_CeilingRange), juce::dontSendNotification);
        ceilingHintLabel.setFont (brand::monoRegular (10.0f));
        ceilingHintLabel.setColour (juce::Label::textColourId, brand::textTertiary);
        ceilingHintLabel.setJustificationType (juce::Justification::centredRight);
        ceilingHintLabel.setWantsKeyboardFocus (false);
        addAndMakeVisible (ceilingHintLabel);

        ditherLabel.setText (tr (TextKey::Mst_DitherFixed), juce::dontSendNotification);
        ditherLabel.setFont (brand::uiRegular (12.0f));
        ditherLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        ditherLabel.setJustificationType (juce::Justification::centredLeft);
        ditherLabel.setTooltip (tr (TextKey::Mst_DitherTip));
        ditherLabel.setMinimumHorizontalScale (1.0f);
        ditherLabel.setWantsKeyboardFocus (false);
        addAndMakeVisible (ditherLabel);

        caveatLabel.setText (tr (TextKey::Mst_HoldBackCaveat), juce::dontSendNotification);
        caveatLabel.setFont (brand::uiRegular (11.0f));
        caveatLabel.setColour (juce::Label::textColourId, brand::textTertiary);
        caveatLabel.setJustificationType (juce::Justification::topLeft);
        caveatLabel.setMinimumHorizontalScale (0.5f);
        caveatLabel.setInterceptsMouseClicks (false, false);
        caveatLabel.setWantsKeyboardFocus (false);
        addAndMakeVisible (caveatLabel);

        scopeLabel.setText (tr (TextKey::Mst_CliScopeNote), juce::dontSendNotification);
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
        messageLabel.setJustificationType (juce::Justification::topLeft);
        messageLabel.setMinimumHorizontalScale (0.5f);
        messageLabel.setInterceptsMouseClicks (false, false);
        messageLabel.setWantsKeyboardFocus (false);
        addAndMakeVisible (messageLabel);

        resetButton.setTooltip (tr (TextKey::Mst_ResetTip));
        resetButton.onClick = [this] { pressReset(); };
        resetButton.setExplicitFocusOrder (5);
        addAndMakeVisible (resetButton);

        cancelButton.onClick = [this] { pressCancel(); };
        cancelButton.setExplicitFocusOrder (6);
        addAndMakeVisible (cancelButton);

        okButton.onClick = [this] { accept(); };
        okButton.setExplicitFocusOrder (7);
        addAndMakeVisible (okButton);

        refreshUi();
    }

    //==============================================================================
    void MasteringSettingsDialog::launch (juce::Component* owner,
                                          const WavExportMastering& initial,
                                          AcceptCallback onAccept)
    {
        if (owner == nullptr || owner->getPeer() == nullptr)
            return;

        juce::DialogWindow::LaunchOptions options;
        options.dialogTitle = tr (TextKey::Mst_DialogTitle);
        options.dialogBackgroundColour = brand::bgPanel;
        options.componentToCentreAround = owner;
        options.useNativeTitleBar = true;
        options.resizable = false;
        options.escapeKeyTriggersCloseButton = true;
        options.content.setOwned (new MasteringSettingsDialog (initial, std::move (onAccept)));
        options.launchAsync();
    }

    void MasteringSettingsDialog::paint (juce::Graphics& g)
    {
        g.fillAll (brand::bgPanel);
        g.setColour (brand::border);
        g.fillRect (layout.separator);
    }

    void MasteringSettingsDialog::resized()
    {
        layout = masteringui::layoutDialog (getLocalBounds(),
                                            resetButton.getPreferredWidth());

        introLabel.setBounds (layout.intro);

        normaliseToggle.setBounds (layout.normaliseToggle);
        targetLabel.setBounds (layout.targetLabel);
        targetEditor.setBounds (layout.targetEditor);
        targetHintLabel.setBounds (layout.targetHint);

        ceilingToggle.setBounds (layout.ceilingToggle);
        ceilingLabel.setBounds (layout.ceilingLabel);
        ceilingEditor.setBounds (layout.ceilingEditor);
        ceilingHintLabel.setBounds (layout.ceilingHint);

        ditherLabel.setBounds (layout.dither);

        auto caveatArea = layout.caveat;
        caveatLabel.setBounds (caveatArea.removeFromTop (caveatArea.getHeight() / 2));
        scopeLabel.setBounds (caveatArea);

        messageLabel.setBounds (layout.message);
        resetButton.setBounds (layout.resetButton);
        cancelButton.setBounds (layout.cancelButton);
        okButton.setBounds (layout.okButton);
    }

    void MasteringSettingsDialog::visibilityChanged()
    {
        if (isShowing() && ! initialFocusDone)
        {
            initialFocusDone = true;
            requestFocus (FocusTarget::root, *this);
        }
    }

    bool MasteringSettingsDialog::keyPressed (const juce::KeyPress& key)
    {
        if (key == juce::KeyPress (juce::KeyPress::returnKey))
        {
            accept();
            return true;
        }

        return false;   // Esc is handled by the native DialogWindow (Cancel)
    }

    //==============================================================================
    void MasteringSettingsDialog::onToggleChanged()
    {
        clearError();
        refreshUi();
    }

    void MasteringSettingsDialog::onTextEdited()
    {
        clearError();
        refreshUi();
    }

    void MasteringSettingsDialog::clearError()
    {
        if (errorKind != MessageKind::none)
        {
            errorKind = MessageKind::none;
            saveError.clear();
        }
    }

    void MasteringSettingsDialog::refreshUi()
    {
        const bool normalise = normaliseToggle.getToggleState();
        const bool limit = ceilingToggle.getToggleState();

        targetEditor.setEnabled (normalise);
        ceilingToggle.setEnabled (normalise);
        ceilingEditor.setEnabled (normalise && limit);

        normaliseToggle.setColour (juce::ToggleButton::textColourId,
                                   normalise ? brand::textPrimary : brand::textDisabled);
        ceilingToggle.setColour (juce::ToggleButton::textColourId,
                                 normalise ? brand::textPrimary : brand::textDisabled);

        targetLabel.setColour (juce::Label::textColourId,
                               normalise ? brand::textSecondary : brand::textDisabled);
        targetEditor.setColour (juce::TextEditor::textColourId,
                                normalise ? brand::textPrimary : brand::textDisabled);
        targetEditor.setColour (juce::TextEditor::focusedOutlineColourId,
                                normalise ? brand::accent : brand::border);
        targetHintLabel.setColour (juce::Label::textColourId,
                                   normalise ? brand::textTertiary : brand::textDisabled);

        const bool ceilingEditable = normalise && limit;
        ceilingLabel.setColour (juce::Label::textColourId,
                                ceilingEditable ? brand::textSecondary : brand::textDisabled);
        ceilingEditor.setColour (juce::TextEditor::textColourId,
                                 ceilingEditable ? brand::textPrimary : brand::textDisabled);
        ceilingEditor.setColour (juce::TextEditor::focusedOutlineColourId,
                                 ceilingEditable ? brand::accent : brand::border);
        ceilingHintLabel.setColour (juce::Label::textColourId,
                                    ceilingEditable ? brand::textTertiary : brand::textDisabled);

        juce::String message;
        bool error = false;

        if (errorKind != MessageKind::none)
        {
            messageKind = errorKind;

            switch (errorKind)
            {
                case MessageKind::invalidTarget:
                    message = tr (TextKey::Mst_InvalidTarget);
                    error = true;
                    break;
                case MessageKind::invalidCeiling:
                    message = tr (TextKey::Mst_InvalidCeiling);
                    error = true;
                    break;
                case MessageKind::saveFailed:
                    message = tr (TextKey::Mst_SaveFailed,
                                  { { "error", localizeEngineMessage (saveError) } });
                    error = true;
                    break;
                case MessageKind::plainHint:
                case MessageKind::none:
                default:
                    break;
            }
        }
        else if (! normalise)
        {
            messageKind = MessageKind::plainHint;
            message = tr (TextKey::Mst_PlainRenderHint);
        }
        else
        {
            messageKind = MessageKind::none;
        }

        messageIsError = error;
        messageLabel.setColour (juce::Label::textColourId,
                                error ? brand::errorText : brand::textSecondary);
        messageLabel.setText (message, juce::dontSendNotification);
        repaint();
    }

    void MasteringSettingsDialog::requestFocus (FocusTarget target, juce::Component& component)
    {
        focusTarget = target;
        component.grabKeyboardFocus();
    }

    WavExportMastering MasteringSettingsDialog::collectTargets (bool& ok, TextKey& errorKey) const
    {
        ok = true;
        errorKey = TextKey::Mst_InvalidTarget;

        WavExportMastering out = stored;
        out.normaliseByLUFS = normaliseToggle.getToggleState();
        out.limitTruePeak = ceilingToggle.getToggleState();
        out.dither = false;

        if (! out.normaliseByLUFS)
            return out;   // plain: disabled fields keep the stored numbers

        float target = stored.normaliseToLevelDb;

        if (! masteringui::parseMasteringValue (targetEditor.getText(), false, target, errorKey))
        {
            ok = false;
            return out;
        }

        out.normaliseToLevelDb = target;

        if (out.limitTruePeak)
        {
            float ceiling = stored.truePeakCeilingDb;

            if (! masteringui::parseMasteringValue (ceilingEditor.getText(), true,
                                                    ceiling, errorKey))
            {
                ok = false;
                return out;
            }

            out.truePeakCeilingDb = ceiling;
        }

        // Match the stored/JSON canonical grid (0.1 dB) so the status text and
        // the Session save agree with what the dialog displays.
        return masteringtargets::canonicalize (out);
    }

    void MasteringSettingsDialog::accept()
    {
        if (closed)
            return;

        bool ok = true;
        TextKey errorKey = TextKey::Mst_InvalidTarget;
        const auto targets = collectTargets (ok, errorKey);

        if (! ok)
        {
            errorKind = errorKey == TextKey::Mst_InvalidCeiling ? MessageKind::invalidCeiling
                                                                : MessageKind::invalidTarget;
            refreshUi();
            requestFocus (errorKind == MessageKind::invalidCeiling ? FocusTarget::ceilingEditor
                                                                   : FocusTarget::targetEditor,
                          errorKind == MessageKind::invalidCeiling
                              ? static_cast<juce::Component&> (ceilingEditor)
                              : static_cast<juce::Component&> (targetEditor));
            return;
        }

        if (masteringui::masteringTargetsEqual (stored, targets))
        {
            dismiss (0);   // no-change: close without transaction/status
            return;
        }

        juce::String error;

        if (onAccept != nullptr && ! onAccept (targets, error))
        {
            errorKind = MessageKind::saveFailed;
            saveError = error;
            refreshUi();
            return;
        }

        dismiss (1);
    }

    void MasteringSettingsDialog::dismiss (int result)
    {
        if (closed)
            return;

        closed = true;

        if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
            window->exitModalState (result);
    }

    bool MasteringSettingsDialog::pressOk()
    {
        accept();
        return closed;
    }

    void MasteringSettingsDialog::pressCancel()
    {
        dismiss (0);
    }

    void MasteringSettingsDialog::pressReset()
    {
        const auto defaults = defaultMastering();
        normaliseToggle.setToggleState (defaults.normaliseByLUFS, juce::dontSendNotification);
        ceilingToggle.setToggleState (defaults.limitTruePeak, juce::dontSendNotification);
        targetEditor.setText (masteringui::formatMasteringValue (defaults.normaliseToLevelDb),
                              juce::dontSendNotification);
        ceilingEditor.setText (masteringui::formatMasteringValue (defaults.truePeakCeilingDb),
                               juce::dontSendNotification);
        errorKind = MessageKind::none;
        saveError.clear();
        refreshUi();
    }

    int MasteringSettingsDialog::getToggleControlCountForTests() const
    {
        int count = 0;

        for (int i = 0; i < getNumChildComponents(); ++i)
            if (dynamic_cast<const juce::ToggleButton*> (getChildComponent (i)) != nullptr)
                ++count;

        return count;
    }

    bool MasteringSettingsDialog::simulateReturnKey()
    {
        return keyPressed (juce::KeyPress (juce::KeyPress::returnKey));
    }

    void MasteringSettingsDialog::setNormaliseToggleState (bool on)
    {
        normaliseToggle.setToggleState (on, juce::dontSendNotification);
        onToggleChanged();
    }

    void MasteringSettingsDialog::setLimitTruePeakToggleState (bool on)
    {
        ceilingToggle.setToggleState (on, juce::dontSendNotification);
        onToggleChanged();
    }

    void MasteringSettingsDialog::setTargetText (const juce::String& text)
    {
        targetEditor.setText (text, juce::dontSendNotification);
        onTextEdited();
    }

    void MasteringSettingsDialog::setCeilingText (const juce::String& text)
    {
        ceilingEditor.setText (text, juce::dontSendNotification);
        onTextEdited();
    }

    masteringui::DialogPhase MasteringSettingsDialog::getPhase() const
    {
        if (! normaliseToggle.getToggleState())
            return masteringui::DialogPhase::plain;

        WavExportMastering current = stored;
        current.normaliseByLUFS = true;
        current.limitTruePeak = ceilingToggle.getToggleState();
        current.dither = false;

        bool ok = true;
        TextKey errorKey = TextKey::Mst_InvalidTarget;
        float target = stored.normaliseToLevelDb;

        if (! masteringui::parseMasteringValue (targetEditor.getText(), false, target, errorKey))
            ok = false;
        else
            current.normaliseToLevelDb = target;

        if (current.limitTruePeak)
        {
            float ceiling = stored.truePeakCeilingDb;

            if (! masteringui::parseMasteringValue (ceilingEditor.getText(), true,
                                                    ceiling, errorKey))
                ok = false;
            else
                current.truePeakCeilingDb = ceiling;
        }

        if (! ok)
            return masteringui::DialogPhase::dirty;

        return masteringui::masteringTargetsEqual (
                   stored, masteringtargets::canonicalize (current))
                   ? masteringui::DialogPhase::defaults
                   : masteringui::DialogPhase::dirty;
    }

    bool MasteringSettingsDialog::isFocusOrderSpecifiedForTests() const
    {
        return normaliseToggle.getExplicitFocusOrder() == 1
               && targetEditor.getExplicitFocusOrder() == 2
               && ceilingToggle.getExplicitFocusOrder() == 3
               && ceilingEditor.getExplicitFocusOrder() == 4
               && resetButton.getExplicitFocusOrder() == 5
               && cancelButton.getExplicitFocusOrder() == 6
               && okButton.getExplicitFocusOrder() == 7;
    }
}
