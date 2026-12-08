// raw-radio-studio — Inputs / Tracks panels (Epic 9, stage R2b-1).

#include "InputsTracksPanel.h"

#include "BrandColours.h"
#include "BrandFonts.h"
#include "MeterBallistics.h"

#include "studio/Session.h"

#include <algorithm>

namespace rrs
{
    namespace
    {
        constexpr int rowHeight = 30;
        constexpr int inputMeterWidth = 90;

        juce::Colour meterColourFor (float db)
        {
            if (db > -1.0f)
                return juce::Colour (0xffe06c6c);

            return db > -18.0f ? juce::Colour (0xff6cc28a) : juce::Colour (0xff4a8f5f);
        }
    }

    //==============================================================================
    class InputsTracksPanel::InputRow final : public juce::Component
    {
    public:
        InputRow (InputsTracksPanel& ownerPanel, int hardwareInput)
            : panel (ownerPanel), hw (hardwareInput)
        {
            number.setFont (brand::monoRegular (12.0f));
            number.setColour (juce::Label::textColourId, brand::textSecondary);
            addAndMakeVisible (number);

            enabled.setButtonText ("On");
            enabled.setTooltip ("Include this device input in the session (off = its tracks are disarmed)");
            enabled.onClick = [this] { panel.onInputEnabled (hw, enabled.getToggleState()); };
            addAndMakeVisible (enabled);

            role.setFont (brand::monoRegular (12.0f));
            role.setSelectAllWhenFocused (true);
            role.onTextChange = [this] { panel.onInputRole (hw, role.getText()); };
            addAndMakeVisible (role);

            armed.setButtonText ("Arm");
            armed.onClick = [this] { panel.onInputArmed (hw, armed.getToggleState()); };
            addAndMakeVisible (armed);
        }

        void update (const InputSource& source)
        {
            number.setText (juce::String (source.hardwareInput).paddedLeft ('0', 2),
                            juce::dontSendNotification);
            enabled.setToggleState (source.enabled, juce::dontSendNotification);
            armed.setToggleState (source.armed, juce::dontSendNotification);
            armed.setEnabled (source.enabled);

            // Do not fight the user while the field has focus.
            if (! role.hasKeyboardFocus (true) && role.getText() != source.role)
                role.setText (source.role, false);

            role.setEnabled (source.enabled);
            repaint();
        }

        void setMeter (float db) { meterDb = db; repaint(); }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (brand::bgElevated.withAlpha (0.12f));

            auto area = getLocalBounds().reduced (6, 5);
            area.removeFromLeft (numberWidth + 4 + 48 + 4 + roleWidth + 4 + 52 + 6);

            auto meter = area.removeFromLeft (inputMeterWidth).reduced (0, 6);

            g.setColour (brand::bgWindow);
            g.fillRoundedRectangle (meter.toFloat(), 2.0f);

            const auto normalised = MeterBallistics::normaliseMeterDb (meterDb);

            if (normalised > 0.0f)
            {
                g.setColour (meterColourFor (meterDb));
                g.fillRoundedRectangle (meter.toFloat().withWidth (meter.getWidth() * normalised),
                                        2.0f);
            }
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (6, 5);

            number.setBounds (area.removeFromLeft (numberWidth));
            area.removeFromLeft (4);
            enabled.setBounds (area.removeFromLeft (48));
            area.removeFromLeft (4);
            role.setBounds (area.removeFromLeft (roleWidth));
            area.removeFromLeft (4);
            armed.setBounds (area.removeFromLeft (52));
        }

        void setColumnWidths (int numberPx, int rolePx)
        {
            numberWidth = numberPx;
            roleWidth = rolePx;
        }

    private:
        InputsTracksPanel& panel;
        const int hw;
        int numberWidth = 26;
        int roleWidth = 110;
        float meterDb = -100.0f;
        juce::Label number;
        juce::ToggleButton enabled;
        juce::TextEditor role;
        juce::ToggleButton armed;
    };

    //==============================================================================
    class InputsTracksPanel::TrackRow final : public juce::Component
    {
    public:
        TrackRow (InputsTracksPanel& ownerPanel, int trackIndex)
            : panel (ownerPanel), index (trackIndex)
        {
            name.setFont (brand::monoRegular (12.0f));
            name.setColour (juce::Label::textColourId, brand::textPrimary);
            addAndMakeVisible (name);

            input.onChange = [this] { panel.onTrackInput (index, input.getSelectedId() - 1); };
            addAndMakeVisible (input);

            volume.setSliderStyle (juce::Slider::LinearHorizontal);
            volume.setRange (-60.0, 12.0, 0.1);
            volume.setTextBoxStyle (juce::Slider::TextBoxRight, true, 44, 18);
            volume.setTooltip ("Track volume (dB)");
            volume.onValueChange = [this] { panel.onTrackVolume (index, (float) volume.getValue()); };
            addAndMakeVisible (volume);

            pan.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            pan.setRange (-1.0, 1.0, 0.01);
            pan.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
            pan.setTooltip ("Pan");
            pan.onValueChange = [this] { panel.onTrackPan (index, (float) pan.getValue()); };
            addAndMakeVisible (pan);

            armed.setButtonText ("Arm");
            armed.onClick = [this] { panel.onTrackArmed (index, armed.getToggleState()); };
            addAndMakeVisible (armed);

            dupe.setFont (brand::monoRegular (10.0f));
            dupe.setColour (juce::Label::textColourId, juce::Colour (0xffd1a24a));
            dupe.setTooltip ("Another armed track records the same input (an independent "
                             "duplicate take; each track gets its own file)");
            dupe.setVisible (false);
            addAndMakeVisible (dupe);
        }

        int getIndex() const noexcept { return index; }

        void update (const TrackBinding& track, const std::vector<int>& selectable,
                     const InputTrackModel& model)
        {
            name.setText (track.name.isNotEmpty() ? track.name
                                                  : juce::String ("Track ") + juce::String (track.index),
                          juce::dontSendNotification);

            const int wanted = track.inputHardware + 1;

            if (selectable != offeredInputs)
            {
                offeredInputs = selectable;
                input.clear (juce::dontSendNotification);

                for (auto hardwareInput : selectable)
                {
                    const auto* source = model.findInput (hardwareInput);
                    const auto text = hardwareInput == 0 ? juce::String ("None")
                                                         : juce::String (hardwareInput).paddedLeft ('0', 2)
                                                               + " " + (source != nullptr ? source->role
                                                                                          : juce::String());
                    input.addItem (text, hardwareInput + 1);
                }
            }

            input.setSelectedId (wanted, juce::dontSendNotification);

            if (! volume.isMouseButtonDown())
                volume.setValue (track.volumeDb, juce::dontSendNotification);

            if (! pan.isMouseButtonDown())
                pan.setValue (track.pan, juce::dontSendNotification);

            armed.setToggleState (track.armed, juce::dontSendNotification);

            const bool isDupe = track.armed && model.isDuplicateArmedInput (track.inputHardware);
            dupe.setText (isDupe ? "dupe" : juce::String(), juce::dontSendNotification);
            dupe.setVisible (isDupe);
            repaint();
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (6, 4);

            name.setBounds (area.removeFromLeft (110));
            area.removeFromLeft (4);
            input.setBounds (area.removeFromLeft (150));
            area.removeFromLeft (6);
            armed.setBounds (area.removeFromRight (52));
            area.removeFromRight (4);
            dupe.setBounds (area.removeFromRight (38));
            area.removeFromRight (2);
            pan.setBounds (area.removeFromRight (34));
            area.removeFromRight (4);
            volume.setBounds (area);
        }

    private:
        InputsTracksPanel& panel;
        const int index;
        juce::Label name;
        juce::ComboBox input;
        juce::Slider volume, pan;
        juce::ToggleButton armed;
        juce::Label dupe;
        std::vector<int> offeredInputs;
    };

    //==============================================================================
    InputsTracksPanel::InputsTracksPanel (Session& s) : session (s)
    {
        header.setFont (brand::uiSemiBold (12.0f));
        header.setColour (juce::Label::textColourId, brand::textSecondary);
        addAndMakeVisible (header);

        for (auto* title : { &inputsTitle, &tracksTitle })
        {
            title->setFont (brand::uiSemiBold (12.0f));
            title->setColour (juce::Label::textColourId, brand::textPrimary);
            addAndMakeVisible (*title);
        }

        inputsTitle.setText ("Inputs (what we record)", juce::dontSendNotification);
        tracksTitle.setText ("Tracks (where we record)", juce::dontSendNotification);

        // The add buttons live at the END of each list (the owner could not find
        // them in the header), as a normal row of the list.
        addInputButton.setTooltip ("Enable the next device input in this session");
        addInputButton.onClick = [this] { addNextDisabledInput(); };
        inputsContent.addAndMakeVisible (addInputButton);

        addTrackButton.setTooltip ("Create a track that records from the first enabled input");
        addTrackButton.onClick = [this] { addTrackFromFirstEnabledInput(); };
        tracksContent.addAndMakeVisible (addTrackButton);

        inputsViewport.setViewedComponent (&inputsContent, false);
        inputsViewport.setScrollBarsShown (true, false);
        addAndMakeVisible (inputsViewport);

        tracksViewport.setViewedComponent (&tracksContent, false);
        tracksViewport.setScrollBarsShown (true, false);
        addAndMakeVisible (tracksViewport);

        refreshStructure();
        startTimerHz (20);
    }

    InputsTracksPanel::~InputsTracksPanel()
    {
        stopTimer();
    }

    void InputsTracksPanel::setNoticeCallback (std::function<void (const juce::String&, bool)> callback)
    {
        onNotice = std::move (callback);
    }

    void InputsTracksPanel::report (const juce::String& message, bool isError)
    {
        if (onNotice != nullptr)
            onNotice (message, isError);
    }

    //==============================================================================
    void InputsTracksPanel::applyModel (const InputTrackModel& model)
    {
        if (rebuilding)
            return;

        session.setInputTrackModel (model);
        refreshStructure();
    }

    void InputsTracksPanel::onInputEnabled (int hardwareInput, bool shouldEnable)
    {
        auto model = session.getInputTrackModel();

        int disarmed = 0;

        if (! shouldEnable)
            for (auto& track : model.getTracks())
                if (track.armed && track.inputHardware == hardwareInput)
                    ++disarmed;

        model.setInputEnabled (hardwareInput, shouldEnable);
        applyModel (model);

        report ("Input " + juce::String (hardwareInput).paddedLeft ('0', 2)
                    + (shouldEnable ? " enabled." : " disabled."),
                false);

        if (! shouldEnable && disarmed > 0)
            report ("Input " + juce::String (hardwareInput).paddedLeft ('0', 2)
                        + " disabled: " + juce::String (disarmed)
                        + " track(s) were disarmed.", false);
    }

    void InputsTracksPanel::onInputRole (int hardwareInput, const juce::String& role)
    {
        if (role.trim().isEmpty())
            return;

        auto model = session.getInputTrackModel();
        model.setInputRole (hardwareInput, role);
        applyModel (model);
    }

    void InputsTracksPanel::onInputArmed (int hardwareInput, bool shouldArm)
    {
        auto model = session.getInputTrackModel();
        model.setInputArmed (hardwareInput, shouldArm);
        applyModel (model);
    }

    void InputsTracksPanel::onTrackInput (int trackIndex, int hardwareInput)
    {
        auto model = session.getInputTrackModel();
        model.setTrackInput (trackIndex, juce::jmax (0, hardwareInput));
        applyModel (model);
    }

    void InputsTracksPanel::onTrackVolume (int trackIndex, float db)
    {
        auto model = session.getInputTrackModel();
        model.setTrackVolumeDb (trackIndex, db);
        session.setInputTrackModel (model);
    }

    void InputsTracksPanel::onTrackPan (int trackIndex, float pan)
    {
        auto model = session.getInputTrackModel();
        model.setTrackPan (trackIndex, pan);
        session.setInputTrackModel (model);
    }

    void InputsTracksPanel::onTrackArmed (int trackIndex, bool shouldArm)
    {
        auto model = session.getInputTrackModel();

        if (shouldArm && ! model.setTrackArmed (trackIndex, true))
        {
            report ("A track can only be armed when it points at an enabled input.", true);
            refreshStructure();
            return;
        }

        model.setTrackArmed (trackIndex, shouldArm);

        const auto* armedTrack = model.findTrack (trackIndex);
        const int hardwareInput = armedTrack != nullptr ? armedTrack->inputHardware : 0;

        applyModel (model);

        if (shouldArm && model.isDuplicateArmedInput (hardwareInput))
            report ("Track " + juce::String (trackIndex)
                        + " records the same input as another armed track (duplicate take).",
                    false);
    }

    void InputsTracksPanel::addNextDisabledInput()
    {
        auto model = session.getInputTrackModel();

        for (int hw = 1; hw <= 32; ++hw)
        {
            auto* source = model.findInput (hw);

            if (source != nullptr && source->enabled)
                continue;

            if (source != nullptr)
            {
                model.setInputEnabled (hw, true);
            }
            else
            {
                auto inputs = model.getInputs();

                InputSource added;
                added.hardwareInput = hw;
                added.enabled = true;
                added.role = "mic_" + juce::String (hw);
                inputs.push_back (added);

                model.setInputs (inputs);
            }

            applyModel (model);
            report ("Input " + juce::String (hw).paddedLeft ('0', 2) + " enabled.", false);
            return;
        }

        report ("Every device input is already enabled.", false);
    }

    int InputsTracksPanel::addTrackFromFirstEnabledInput()
    {
        auto model = session.getInputTrackModel();
        const auto enabled = model.enabledInputs();
        const int hw = enabled.empty() ? 0 : enabled.front()->hardwareInput;
        const int index = model.addTrack (hw);

        if (index > 0)
        {
            applyModel (model);
            report ("Track " + juce::String (index) + " created"
                        + (hw > 0 ? " from input " + juce::String (hw).paddedLeft ('0', 2) : ""),
                    false);
        }
        else
        {
            report ("Enable an input first.", true);
        }

        return index;
    }

    //==============================================================================
    void InputsTracksPanel::refreshStructure()
    {
        rebuildRows();
        updateHeader();
    }

    void InputsTracksPanel::rebuildRows()
    {
        rebuilding = true;

        const auto& model = session.getInputTrackModel();

        inputRows.clear();
        inputsContent.removeAllChildren();
        trackRows.clear();
        tracksContent.removeAllChildren();

        for (auto& source : model.getInputs())
        {
            auto row = std::make_unique<InputRow> (*this, source.hardwareInput);
            row->update (source);
            inputsContent.addAndMakeVisible (*row);
            inputRows.push_back (std::move (row));
        }

        for (auto& track : model.getTracks())
        {
            auto row = std::make_unique<TrackRow> (*this, track.index);
            row->update (track, model.selectableInputsForTrack (track.index), model);
            tracksContent.addAndMakeVisible (*row);
            trackRows.push_back (std::move (row));
        }

        // The add buttons are children of the SAME content components, so they
        // must come back after `removeAllChildren()`.
        inputsContent.addAndMakeVisible (addInputButton);
        tracksContent.addAndMakeVisible (addTrackButton);

        rebuilding = false;
        resized();
    }

    void InputsTracksPanel::updateHeader()
    {
        const auto& model = session.getInputTrackModel();
        const auto validation = model.validate();

        juce::String text ("Inputs / Tracks");

        if (session.isConcertRecordingSession())
            text << "  |  concert";

        text << "  |  inputs " << (int) model.enabledInputs().size() << "/"
             << (int) model.getInputs().size();
        text << "  |  tracks " << (int) model.getTracks().size();

        if (! validation.ok)
            text << "  |  " << validation.error;

        if (header.getText() != text)
            header.setText (text, juce::dontSendNotification);
    }

    void InputsTracksPanel::timerCallback()
    {
        const auto& model = session.getInputTrackModel();
        int row = 0;

        for (auto& source : model.getInputs())
        {
            if (row < (int) inputRows.size())
            {
                inputRows[(size_t) row]->update (source);

                const auto reading = session.peekInputMeter (source.hardwareInput - 1);
                const auto db = juce::Decibels::gainToDecibels (reading.peak, -100.0f);
                inputRows[(size_t) row]->setMeter (db);
            }

            ++row;
        }

        int trackRow = 0;

        for (auto& track : model.getTracks())
        {
            if (trackRow < (int) trackRows.size())
                trackRows[(size_t) trackRow]->update (track,
                                                      model.selectableInputsForTrack (track.index),
                                                      model);

            ++trackRow;
        }

        updateHeader();
    }

    void InputsTracksPanel::paint (juce::Graphics& g)
    {
        g.setColour (brand::bgWindow);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 4.0f);
    }

    void InputsTracksPanel::resized()
    {
        auto area = getLocalBounds().reduced (8, 4);

        header.setBounds (area.removeFromTop (22));

        area.removeFromTop (2);

        const auto columns = rrs::inputpanel::layoutColumns (area.getWidth());

        auto inputsArea = area.removeFromLeft (columns.leftWidth);
        area.removeFromLeft (columns.gap);
        auto tracksArea = area;

        inputsTitle.setBounds (inputsArea.removeFromTop (16));
        tracksTitle.setBounds (tracksArea.removeFromTop (16));

        inputsViewport.setScrollBarsShown (true, columns.horizontalScroll);
        tracksViewport.setScrollBarsShown (true, columns.horizontalScroll);

        inputsViewport.setBounds (inputsArea);
        tracksViewport.setBounds (tracksArea);

        const int inputsWidth = rrs::inputpanel::contentWidth (inputsViewport.getWidth() - 14,
                                                               rrs::inputpanel::minColumnWidth);
        const int tracksWidth = rrs::inputpanel::contentWidth (tracksViewport.getWidth() - 14,
                                                               rrs::inputpanel::minColumnWidth);

        int y = 0;

        for (auto& row : inputRows)
        {
            row->setColumnWidths (26, juce::jmax (70, inputsWidth / 4));
            row->setBounds (0, y, inputsWidth, rowHeight);
            y += rowHeight;
        }

        addInputButton.setBounds (0, y, inputsWidth, rowHeight);
        y += rowHeight;
        inputsContent.setSize (inputsWidth, juce::jmax (y, 1));

        y = 0;

        for (auto& row : trackRows)
        {
            row->setBounds (0, y, tracksWidth, rowHeight);
            y += rowHeight;
        }

        addTrackButton.setBounds (0, y, tracksWidth, rowHeight);
        y += rowHeight;
        tracksContent.setSize (tracksWidth, juce::jmax (y, 1));
    }
}
