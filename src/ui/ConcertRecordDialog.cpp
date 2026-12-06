// raw-radio-studio — "Record a concert session" dialog (Epic 9, R2-A3).

#include "ConcertRecordDialog.h"

#include "BrandColours.h"
#include "BrandFonts.h"

namespace rrs
{
    namespace
    {
        constexpr int rowHeight = 26;
        constexpr int gap = 6;
    }

    ConcertRecordDialog::ConcertRecordDialog (ConcertRecordSetup initialSetup,
                                              juce::File parentDirectory,
                                              std::function<void (const ConcertRecordSetup&)> onAccept)
        : setup (std::move (initialSetup))
        , parent (std::move (parentDirectory))
        , accepted (std::move (onAccept))
    {
        setSize (620, 560);
        setLookAndFeel (nullptr);

        title.setText ("Record a concert session", juce::dontSendNotification);
        title.setFont (brand::uiSemiBold (18.0f));
        title.setColour (juce::Label::textColourId, brand::textPrimary);
        addAndMakeVisible (title);

        destinationLabel.setText ("Destination: " + parent.getFullPathName()
                                      + " / <session folder>",
                                  juce::dontSendNotification);
        destinationLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        destinationLabel.setFont (brand::monoRegular (12.0f));
        addAndMakeVisible (destinationLabel);

        for (auto* label : { &concertLabel, &slugLabel, &durationLabel, &presetLabel, &rolesLabel })
        {
            label->setColour (juce::Label::textColourId, brand::textSecondary);
            label->setFont (brand::monoRegular (12.0f));
            addAndMakeVisible (*label);
        }

        concertEditor.setText (setup.concert);
        concertEditor.onTextChange = [this] { refresh(); };
        addAndMakeVisible (concertEditor);

        slugEditor.setText (setup.slug);
        slugEditor.setTextToShowWhenEmpty ("from the concert name", brand::textSecondary);
        slugEditor.onTextChange = [this] { refresh(); };
        addAndMakeVisible (slugEditor);

        durationEditor.setText (setup.durationMinutes > 0.0
                                    ? juce::String (juce::roundToInt (setup.durationMinutes))
                                    : juce::String());
        durationEditor.setInputRestrictions (5, "0123456789");
        durationEditor.setTextToShowWhenEmpty ("no limit", brand::textSecondary);
        durationEditor.onTextChange = [this] { refresh(); };
        addAndMakeVisible (durationEditor);

        presetBox.addItem ("Custom roles", 1);

        {
            int itemId = 2;

            for (auto& id : ConcertRecordSetup::presetIds())
                presetBox.addItem (id, itemId++);
        }

        {
            const auto ids = ConcertRecordSetup::presetIds();
            const auto index = ids.indexOf (setup.presetId);
            presetBox.setSelectedId (index >= 0 ? index + 2 : 1, juce::dontSendNotification);
        }

        presetBox.onChange = [this]
        {
            const auto ids = ConcertRecordSetup::presetIds();
            const auto selected = presetBox.getSelectedId();

            if (selected >= 2 && selected - 2 < ids.size())
            {
                setup.applyPreset (ids[selected - 2]);
                rolesEditor.setText (setup.roles.joinIntoString (","), false);
            }
            else
            {
                setup.presetId = "custom";
            }

            refresh();
        };

        addAndMakeVisible (presetBox);

        rolesEditor.setMultiLine (true, true);
        rolesEditor.setText (setup.roles.joinIntoString (","));
        rolesEditor.onTextChange = [this] { refresh(); };
        addAndMakeVisible (rolesEditor);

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

        recordButton.onClick = [this]
        {
            applyEditorsToSetup();

            if (! setup.preview().isValid() || ! setup.space (parent.getBytesFreeOnVolume()).fits)
                return;

            if (accepted != nullptr)
                accepted (setup);

            if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
                window->exitModalState (1);
        };

        cancelButton.onClick = [this]
        {
            if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
                window->exitModalState (0);
        };

        addAndMakeVisible (recordButton);
        addAndMakeVisible (cancelButton);

        refresh();
    }

    void ConcertRecordDialog::launch (juce::Component* owner,
                                      ConcertRecordSetup setup,
                                      juce::File parentDirectory,
                                      std::function<void (const ConcertRecordSetup&)> onAccept)
    {
        juce::DialogWindow::LaunchOptions options;
        options.dialogTitle = "Record a concert session";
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

        juce::StringArray roles;
        roles.addTokens (rolesEditor.getText(), ",;\n", "");
        roles.trim();
        roles.removeEmptyStrings();
        setup.roles = roles;
    }

    void ConcertRecordDialog::refresh()
    {
        applyEditorsToSetup();

        const auto result = setup.preview();

        juce::StringArray lines;

        for (int i = 0; i < result.fileNames.size(); ++i)
            lines.add ("  audiofiles/" + result.fileNames[i]);

        preview.setText (lines.isEmpty() ? juce::String ("  (no channels)")
                                         : lines.joinIntoString ("\n"),
                         juce::dontSendNotification);

        const auto space = setup.space (parent.getBytesFreeOnVolume());
        const auto toGb = [] (juce::int64 bytes)
        {
            return juce::String (bytes / (1024.0 * 1024.0 * 1024.0), 1) + " GB";
        };

        juce::String spaceText;
        spaceText << "Free: " << toGb (space.freeBytes)
                  << "   required: " << toGb (space.neededBytes)
                  << " + " << toGb (space.reserveBytes) << " head-room";

        if (setup.durationMinutes > 0.0)
            spaceText << "   (" << juce::String (juce::roundToInt (setup.durationMinutes))
                      << " min limit)";

        spaceLabel.setText (spaceText, juce::dontSendNotification);
        spaceLabel.setColour (juce::Label::textColourId,
                              space.fits ? brand::textSecondary : juce::Colour (0xffe06c6c));

        juce::StringArray problems;

        if (result.error.isNotEmpty())
            problems.add (result.error);

        if (result.error.isEmpty() && ! space.fits)
            problems.add (space.message);

        errorLabel.setText (problems.joinIntoString ("\n"), juce::dontSendNotification);

        recordButton.setEnabled (result.isValid() && space.fits);
        resized();
    }

    void ConcertRecordDialog::paint (juce::Graphics& g)
    {
        g.fillAll (brand::bgWindow);
    }

    void ConcertRecordDialog::resized()
    {
        auto area = getLocalBounds().reduced (16);

        title.setBounds (area.removeFromTop (24));
        area.removeFromTop (2);
        destinationLabel.setBounds (area.removeFromTop (16));
        area.removeFromTop (8);

        auto row = [&area] (juce::Label& label, juce::Component& field)
        {
            auto line = area.removeFromTop (rowHeight);
            label.setBounds (line.removeFromLeft (200));
            field.setBounds (line);
            area.removeFromTop (gap);
        };

        row (concertLabel, concertEditor);
        row (slugLabel, slugEditor);
        row (durationLabel, durationEditor);
        row (presetLabel, presetBox);

        rolesLabel.setBounds (area.removeFromTop (16));
        rolesEditor.setBounds (area.removeFromTop (72));
        area.removeFromTop (gap);

        previewTitle.setBounds (area.removeFromTop (16));
        preview.setBounds (area.removeFromTop (86));
        area.removeFromTop (gap);

        spaceLabel.setBounds (area.removeFromTop (32));
        errorLabel.setBounds (area.removeFromTop (32));

        auto buttons = area.removeFromBottom (32);
        cancelButton.setBounds (buttons.removeFromRight (110));
        buttons.removeFromRight (8);
        recordButton.setBounds (buttons.removeFromRight (130));
    }
}
