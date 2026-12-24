// raw-radio-studio — "Record a concert session" dialog (Epic 9, R2-A3).

#include "ConcertRecordDialog.h"

#include "BrandColours.h"
#include "BrandFonts.h"
#include "ui/EngineStatusText.h"
#include "ui/UiText.h"

namespace rrs
{
    namespace
    {
        constexpr int rowHeight = 28;
        constexpr int gap = 6;
    }

    //==============================================================================
    class ConcertRecordDialog::RoleRow final : public juce::Component
    {
    public:
        RoleRow (ConcertRecordDialog& ownerDialog, int rowIndex)
            : dialog (ownerDialog), index (rowIndex)
        {
            inputLabel.setFont (brand::monoRegular (12.0f));
            inputLabel.setColour (juce::Label::textColourId, brand::textSecondary);
            addAndMakeVisible (inputLabel);

            enabledBox.setButtonText ({});
            enabledBox.setTooltip (tr (TextKey::Concert_RecordThisInput));
            enabledBox.onClick = [this] { dialog.onRowEdited (index); };
            addAndMakeVisible (enabledBox);

            roleEditor.setFont (brand::monoRegular (12.0f));
            roleEditor.setSelectAllWhenFocused (true);
            roleEditor.onTextChange = [this] { dialog.onRowEdited (index); };
            addAndMakeVisible (roleEditor);

            pairBox.setButtonText (tr (TextKey::Concert_Pair));
            pairBox.setTooltip (tr (TextKey::Concert_PairTip));
            pairBox.onClick = [this] { dialog.onRowPaired (index, pairBox.getToggleState()); };
            addAndMakeVisible (pairBox);

            preview.setFont (brand::monoRegular (11.0f));
            preview.setColour (juce::Label::textColourId, brand::textSecondary);
            addAndMakeVisible (preview);
        }

        void update (const ConcertRecordSetup::ChannelRow& row, int channelNumber,
                     bool isDuplicate, bool canPair)
        {
            inputLabel.setText (juce::String (row.hardwareInput).paddedLeft ('0', 2),
                                juce::dontSendNotification);
            enabledBox.setToggleState (row.enabled, juce::dontSendNotification);
            roleEditor.setText (row.role, false);
            roleEditor.setColour (juce::TextEditor::textColourId,
                                  isDuplicate ? juce::Colour (0xffe06c6c) : brand::textPrimary);
            pairBox.setToggleState (row.paired, juce::dontSendNotification);
            pairBox.setEnabled (canPair && row.enabled);

            if (row.enabled)
                preview.setText ("> " + juce::String (channelNumber).paddedLeft ('0', 2) + "_"
                                     + ConcertSessionPlan::sanitizeRole (row.role) + ".wav",
                                 juce::dontSendNotification);
            else
                preview.setText (tr (TextKey::Concert_NotRecorded), juce::dontSendNotification);

            preview.setColour (juce::Label::textColourId,
                               row.enabled ? brand::textSecondary : juce::Colour (0xff6b6b6b));
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (2, 2);

            inputLabel.setBounds (area.removeFromLeft (28));
            enabledBox.setBounds (area.removeFromLeft (26));
            pairBox.setBounds (area.removeFromRight (74));
            area.removeFromRight (6);
            preview.setBounds (area.removeFromRight (150));
            roleEditor.setBounds (area);
        }

        int getIndex() const noexcept { return index; }
        juce::String getRole() const { return roleEditor.getText().trim(); }
        bool isEnabledRow() const { return enabledBox.getToggleState(); }

        void paintDuplicate()
        {
            roleEditor.setColour (juce::TextEditor::textColourId, juce::Colour (0xffe06c6c));
            repaint();
        }

        void clearDuplicate()
        {
            roleEditor.setColour (juce::TextEditor::textColourId, brand::textPrimary);
            repaint();
        }

    private:
        ConcertRecordDialog& dialog;
        const int index;
        juce::Label inputLabel, preview;
        juce::ToggleButton enabledBox, pairBox;
        juce::TextEditor roleEditor;
    };

    //==============================================================================
    ConcertRecordDialog::~ConcertRecordDialog() = default;

    ConcertRecordDialog::ConcertRecordDialog (ConcertRecordSetup initialSetup,
                                              juce::File parentDirectory,
                                              std::function<void (const ConcertRecordSetup&, ConcertDialogAction)> onAccept)
        : setup (std::move (initialSetup))
        , parent (std::move (parentDirectory))
        , accepted (std::move (onAccept))
    {
        setSize (720, 620);

        title.setText (tr (TextKey::Concert_DialogTitle), juce::dontSendNotification);
        title.setFont (brand::uiSemiBold (18.0f));
        title.setColour (juce::Label::textColourId, brand::textPrimary);
        addAndMakeVisible (title);

        destinationLabel.setText (tr (TextKey::Concert_Destination,
                                      { { "path", parent.getFullPathName() } }),
                                  juce::dontSendNotification);
        destinationLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        destinationLabel.setFont (brand::monoRegular (12.0f));
        addAndMakeVisible (destinationLabel);

        for (auto* label : { &concertLabel, &slugLabel, &durationLabel, &presetLabel, &inputsLabel })
        {
            label->setColour (juce::Label::textColourId, brand::textSecondary);
            label->setFont (brand::monoRegular (12.0f));
            addAndMakeVisible (*label);
        }

        concertEditor.setText (setup.concert);
        concertEditor.onTextChange = [this] { refresh(); };
        addAndMakeVisible (concertEditor);

        slugEditor.setText (setup.slug);
        slugEditor.setTextToShowWhenEmpty (tr (TextKey::Concert_SlugHint), brand::textSecondary);
        slugEditor.onTextChange = [this] { refresh(); };
        addAndMakeVisible (slugEditor);

        durationEditor.setText (setup.durationMinutes > 0.0
                                    ? juce::String (juce::roundToInt (setup.durationMinutes))
                                    : juce::String());
        durationEditor.setInputRestrictions (5, "0123456789");
        durationEditor.setTextToShowWhenEmpty (tr (TextKey::Concert_DurationHint), brand::textSecondary);
        durationEditor.onTextChange = [this] { refresh(); };
        addAndMakeVisible (durationEditor);

        presetBox.addItem (tr (TextKey::Concert_CustomRoles), 1);

        {
            int itemId = 2;

            for (auto& id : ConcertRecordSetup::presetIds())
                presetBox.addItem (id, itemId++);
        }

        presetBox.onChange = [this]
        {
            const auto ids = ConcertRecordSetup::presetIds();
            const auto selected = presetBox.getSelectedId();

            if (selected >= 2 && selected - 2 < ids.size())
                setup.applyPreset (ids[selected - 2]);
            else
                setup.presetId = "custom";

            rebuildRows();
        };

        addAndMakeVisible (presetBox);

        allButton.onClick = [this] { setup.selectAll (true); rebuildRows(); };
        noneButton.onClick = [this] { setup.selectAll (false); rebuildRows(); };
        invertButton.onClick = [this] { setup.invertSelection(); rebuildRows(); };
        addAndMakeVisible (allButton);
        addAndMakeVisible (noneButton);
        addAndMakeVisible (invertButton);

        rowsViewport.setViewedComponent (&rowsContent, false);
        rowsViewport.setScrollBarsShown (true, false);
        addAndMakeVisible (rowsViewport);

        previewTitle.setFont (brand::uiSemiBold (13.0f));
        previewTitle.setColour (juce::Label::textColourId, brand::textPrimary);
        addAndMakeVisible (previewTitle);

        preview.setFont (brand::monoRegular (12.0f));
        preview.setColour (juce::Label::textColourId, brand::textSecondary);
        preview.setJustificationType (juce::Justification::topLeft);
        addAndMakeVisible (preview);

        spaceLabel.setFont (brand::monoRegular (12.0f));
        spaceLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        spaceLabel.setJustificationType (juce::Justification::topLeft);
        addAndMakeVisible (spaceLabel);

        errorLabel.setFont (brand::monoRegular (12.0f));
        errorLabel.setColour (juce::Label::textColourId, juce::Colour (0xffe06c6c));
        errorLabel.setJustificationType (juce::Justification::topLeft);
        addAndMakeVisible (errorLabel);

        openButton.setTooltip (tr (TextKey::Concert_OpenTip));
        openButton.onClick = [this] { accept (ConcertDialogAction::openOnly); };
        recordButton.onClick = [this] { accept (ConcertDialogAction::recordNow); };

        cancelButton.onClick = [this]
        {
            if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
                window->exitModalState (0);
        };

        addAndMakeVisible (openButton);
        addAndMakeVisible (recordButton);
        addAndMakeVisible (cancelButton);

        rebuildRows();
    }

    void ConcertRecordDialog::accept (ConcertDialogAction action)
    {
        applyEditorsToSetup();

        if (! setup.preview().isValid() || ! setup.space (parent.getBytesFreeOnVolume()).fits)
            return;

        if (accepted != nullptr)
            accepted (setup, action);

        if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
            window->exitModalState (1);
    }

    bool ConcertRecordDialog::keyPressed (const juce::KeyPress& key)
    {
        if (key == juce::KeyPress (juce::KeyPress::returnKey))
        {
            accept (ConcertDialogAction::recordNow);
            return true;
        }

        if (key == juce::KeyPress (juce::KeyPress::escapeKey))
        {
            if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
                window->exitModalState (0);

            return true;
        }

        return false;
    }

    void ConcertRecordDialog::launch (juce::Component* owner,
                                      ConcertRecordSetup setup,
                                      juce::File parentDirectory,
                                      std::function<void (const ConcertRecordSetup&, ConcertDialogAction)> onAccept)
    {
        juce::DialogWindow::LaunchOptions options;
        options.dialogTitle = tr (TextKey::Concert_DialogTitle);
        options.dialogBackgroundColour = brand::bgWindow;
        options.escapeKeyTriggersCloseButton = true;
        options.useNativeTitleBar = true;
        options.resizable = false;
        options.content.setOwned (new ConcertRecordDialog (std::move (setup),
                                                           std::move (parentDirectory),
                                                           std::move (onAccept)));

        if (owner != nullptr)
            options.componentToCentreAround = owner;

        options.launchAsync();
    }

    void ConcertRecordDialog::applyEditorsToSetup()
    {
        setup.concert = concertEditor.getText().trim();
        setup.slug = slugEditor.getText().trim();
        setup.durationMinutes = juce::jmax (0.0, durationEditor.getText().getDoubleValue());

        const auto ids = ConcertRecordSetup::presetIds();
        const auto selected = presetBox.getSelectedId();
        setup.presetId = selected >= 2 && selected - 2 < ids.size() ? ids[selected - 2] : "custom";

        for (auto& row : rowComponents)
            if (row != nullptr && row->getIndex() < (int) setup.rows.size())
            {
                auto& target = setup.rows[(size_t) row->getIndex()];
                target.enabled = row->isEnabledRow();
                target.role = row->getRole();
            }

        setup.prunePairs();
    }

    void ConcertRecordDialog::onRowEdited (int)
    {
        applyEditorsToSetup();
        refresh();
    }

    void ConcertRecordDialog::onRowPaired (int rowIndex, bool shouldPair)
    {
        applyEditorsToSetup();
        setup.setPaired (rowIndex, shouldPair);
        rebuildRows();
    }

    void ConcertRecordDialog::rebuildRows()
    {
        rowComponents.clear();
        rowsContent.removeAllChildren();

        const auto previewResult = setup.preview();
        int channelNumber = 0;

        for (int i = 0; i < (int) setup.rows.size(); ++i)
        {
            const auto& row = setup.rows[(size_t) i];

            if (row.enabled)
                ++channelNumber;

            auto component = std::make_unique<RoleRow> (*this, i);
            const bool duplicate = i < (int) previewResult.duplicateRows.size()
                                 && previewResult.duplicateRows[(size_t) i];
            const bool canPair = i + 1 < (int) setup.rows.size();

            component->update (row, channelNumber, duplicate, canPair);
            rowsContent.addAndMakeVisible (*component);
            rowComponents.push_back (std::move (component));
        }

        resized();
        refresh();
    }

    void ConcertRecordDialog::refresh ()
    {
        const auto result = setup.preview();

        {
            const auto ids = ConcertRecordSetup::presetIds();
            const auto index = ids.indexOf (setup.presetId);
            presetBox.setSelectedId (index >= 0 ? index + 2 : 1, juce::dontSendNotification);
        }

        juce::StringArray lines;

        for (int i = 0; i < result.fileNames.size(); ++i)
            lines.add ("  audiofiles/" + result.fileNames[i]);

        preview.setText (lines.isEmpty() ? tr (TextKey::Concert_NoChannelsSelected)
                                         : lines.joinIntoString ("\n"),
                         juce::dontSendNotification);

        const auto space = setup.space (parent.getBytesFreeOnVolume());
        const auto toGb = [] (juce::int64 bytes)
        {
            return juce::String (bytes / (1024.0 * 1024.0 * 1024.0), 1) + " GB";
        };

        auto spaceText = tr (TextKey::Concert_SpaceLine,
                             { { "free", toGb (space.freeBytes) },
                               { "needed", toGb (space.neededBytes) },
                               { "reserve", toGb (space.reserveBytes) } });

        if (setup.durationMinutes > 0.0)
            spaceText << tr (TextKey::Concert_MinLimitSuffix,
                             { { "n", juce::String (juce::roundToInt (setup.durationMinutes)) } });

        spaceLabel.setText (spaceText, juce::dontSendNotification);
        spaceLabel.setColour (juce::Label::textColourId,
                              space.fits ? brand::textSecondary : juce::Colour (0xffe06c6c));

        juce::StringArray problems;

        if (result.error.isNotEmpty())
            problems.add (localizeEngineMessage (result.error));

        if (result.error.isEmpty() && ! space.fits)
            problems.add (localizeEngineMessage (space.message));

        errorLabel.setText (problems.joinIntoString ("\n"), juce::dontSendNotification);

        const bool ready = result.isValid() && space.fits;
        openButton.setEnabled (ready);
        recordButton.setEnabled (ready);

        for (auto& row : rowComponents)
        {
            if (row == nullptr || row->getIndex() >= (int) result.duplicateRows.size())
                continue;

            // Re-apply the duplicate highlight (the preview is the source of truth).
            const bool duplicate = result.duplicateRows[(size_t) row->getIndex()];

            if (duplicate)
                row->paintDuplicate();
            else
                row->clearDuplicate();
        }
    }

    void ConcertRecordDialog::paint (juce::Graphics& g)
    {
        g.fillAll (brand::bgWindow);
    }

    void ConcertRecordDialog::resized()
    {
        auto area = getLocalBounds().reduced (16);

        title.setBounds (area.removeFromTop (24));
        destinationLabel.setBounds (area.removeFromTop (16));
        area.removeFromTop (6);

        auto row = [&area] (juce::Label& label, juce::Component& field, int labelWidth = 180)
        {
            auto line = area.removeFromTop (rowHeight);
            label.setBounds (line.removeFromLeft (labelWidth));
            field.setBounds (line);
            area.removeFromTop (gap);
        };

        row (concertLabel, concertEditor);
        row (slugLabel, slugEditor);
        row (durationLabel, durationEditor);
        row (presetLabel, presetBox);

        auto inputsHeader = area.removeFromTop (rowHeight);
        inputsLabel.setBounds (inputsHeader.removeFromLeft (120));
        invertButton.setBounds (inputsHeader.removeFromRight (90));
        inputsHeader.removeFromRight (4);
        noneButton.setBounds (inputsHeader.removeFromRight (90));
        inputsHeader.removeFromRight (4);
        allButton.setBounds (inputsHeader.removeFromRight (90));
        area.removeFromTop (gap);

        rowsViewport.setBounds (area.removeFromTop (juce::jmin (240, juce::jmax (120, area.getHeight() - 220))));
        area.removeFromTop (gap);

        int y = 0;

        for (auto& rowComponent : rowComponents)
        {
            rowComponent->setBounds (0, y, juce::jmax (200, rowsViewport.getWidth() - 16), rowHeight);
            y += rowHeight;
        }

        rowsContent.setSize (juce::jmax (200, rowsViewport.getWidth() - 16), juce::jmax (y, 1));

        previewTitle.setBounds (area.removeFromTop (16));
        preview.setBounds (area.removeFromTop (juce::jmin (86, juce::jmax (30, area.getHeight() - 100))));
        area.removeFromTop (gap);

        spaceLabel.setBounds (area.removeFromTop (30));
        errorLabel.setBounds (area.removeFromTop (30));

        auto buttons = area.removeFromBottom (32);
        cancelButton.setBounds (buttons.removeFromRight (110));
        buttons.removeFromRight (8);
        recordButton.setBounds (buttons.removeFromRight (130));
        buttons.removeFromRight (8);
        openButton.setBounds (buttons.removeFromRight (110));
    }
}
