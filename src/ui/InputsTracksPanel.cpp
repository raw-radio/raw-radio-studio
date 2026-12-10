// raw-radio-studio - Inputs / Tracks panels (Epic 9, stage R2b-1).

#include "InputsTracksPanel.h"

#include "BrandColours.h"
#include "BrandFonts.h"
#include "MeterBallistics.h"

#include "studio/Session.h"
#include "studio/GainStageHints.h"

#include <algorithm>

namespace rrs
{
    namespace
    {
        constexpr int rowHeight = 30;
        constexpr int trackRowHeight = 50;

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

            // R2b-3: digital trim BEFORE the record tap (same value feeds the
            // monitor bus), so the meter shows what is actually written.
            trim.setSliderStyle (juce::Slider::LinearHorizontal);
            trim.setRange (-24.0, 6.0, 0.5);
            trim.setTextBoxStyle (juce::Slider::TextBoxRight, true, 52, 18);
            trim.setTooltip ("Input trim (dB): applied BEFORE recording and monitoring");
            trim.onValueChange = [this] { panel.onInputTrim (hw, (float) trim.getValue(),
                                                             ! trim.isMouseButtonDown()); };
            trim.onDragEnd = [this] { panel.onInputTrim (hw, (float) trim.getValue(), true); };
            addAndMakeVisible (trim);

            clip.setFont (brand::monoRegular (10.0f));
            clip.setColour (juce::Label::textColourId, juce::Colour (0xffe06c6c));
            clip.setText ("CLIP", juce::dontSendNotification);
            clip.setTooltip ("The trimmed input is hitting 0 dBFS: lower the trim");
            clip.setVisible (false);
            addAndMakeVisible (clip);

            remove.setButtonText ("x");
            remove.setTooltip ("Remove this input from the session list "
                               "(its tracks become None)");
            remove.onClick = [this] { panel.onInputRemove (hw); };
            addAndMakeVisible (remove);
        }

        void update (const InputSource& source)
        {
            armedState = source.enabled && source.armed;
            number.setText (juce::String (source.hardwareInput).paddedLeft ('0', 2),
                            juce::dontSendNotification);
            enabled.setToggleState (source.enabled, juce::dontSendNotification);
            armed.setToggleState (source.armed, juce::dontSendNotification);
            armed.setEnabled (source.enabled);

            // Do not fight the user while the field has focus.
            if (! role.hasKeyboardFocus (true) && role.getText() != source.role)
                role.setText (source.role, false);

            if (! trim.isMouseButtonDown()
                && std::abs ((float) trim.getValue() - source.trimDb) > 0.01f)
                trim.setValue (source.trimDb, juce::dontSendNotification);

            role.setEnabled (source.enabled);
            repaint();
        }

        void setMeter (float db)
        {
            if (! isShowing())
                return;

            const bool clipping = db > -0.1f;

            if (clipping != clip.isVisible())
                clip.setVisible (clipping);

            // R4: low-input hint (armed input below -40 dBFS for >3 s). Never
            // changes gain — the analog gain is on the console.
            const bool low = lowTimer.update (armedState && db < rrs::gainstage::lowInputDb,
                                              50.0);

            if (low && ! lowReported)
            {
                lowReported = true;
                panel.report ("Low input ch " + juce::String (hw)
                                  + ": raise gain on the console.", false);
            }
            else if (! low)
            {
                lowReported = false;
            }

            // The panel timer already runs at 20 Hz; repaint only the meter column
            // on a meaningful level change so the bar is LIVE.
            if (clipping || std::abs (db - meterDb) > 0.25f)
            {
                meterDb = db;
                repaint (meterBounds.isEmpty() ? getLocalBounds() : meterBounds);
            }
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (brand::bgElevated.withAlpha (0.12f));

            if (meterBounds.isEmpty())
                return;

            auto meter = meterBounds;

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
            // Explicit columns incl. a RIGHTMOST 90 px meter (after Arm). The row is
            // always given at least `requiredWidth` by the panel (horizontal scroll),
            // so the meter can never collapse to 0 px.
            const auto columns = rrs::inputpanel::layoutInputRow (getLocalBounds(), roleWidth);

            const auto fit = [] (juce::Rectangle<int> r) { return r.reduced (0, 5); };

            number.setBounds (fit (columns.number));
            enabled.setBounds (fit (columns.enabled));
            role.setBounds (fit (columns.role));
            trim.setBounds (fit (columns.trim));
            clip.setBounds (fit (columns.clip));
            armed.setBounds (fit (columns.arm));
            meterBounds = columns.meter.reduced (0, 6);
            remove.setBounds (fit (columns.remove));
        }

        void setColumnWidths (int rolePx)
        {
            roleWidth = rolePx;
        }

    private:
        InputsTracksPanel& panel;
        const int hw;
        int roleWidth = 110;
        float meterDb = -100.0f;
        juce::Rectangle<int> meterBounds;
        bool armedState = false;
        bool lowReported = false;
        rrs::gainstage::SustainedCondition lowTimer { rrs::gainstage::lowInputWindowMs };
        juce::Label number;
        juce::ToggleButton enabled;
        juce::TextEditor role;
        juce::Slider trim;
        juce::Label clip;
        juce::ToggleButton armed;
        juce::TextButton remove { "x" };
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

            // R2b-2: the owner's "second take of the same input" flow, right on the
            // track row (arm stays off on the new track).
            newFromInput.setButtonText ("New");
            newFromInput.setTooltip ("New track from this input (inserted after this track)");
            newFromInput.onClick = [this] { panel.onNewTrackFromInput (index); };
            addAndMakeVisible (newFromInput);

            // R4 gain staging: post-FX makeup + pre/post/fader readout.
            makeup.setSliderStyle (juce::Slider::LinearHorizontal);
            makeup.setRange (-12.0, 24.0, 0.5);
            makeup.setTextBoxStyle (juce::Slider::TextBoxRight, true, 46, 16);
            makeup.setTooltip ("Post-FX makeup (before the fader; it renders)");
            makeup.onValueChange = [this] { panel.onTrackMakeup (index, (float) makeup.getValue()); };
            addAndMakeVisible (makeup);

            gains.setFont (brand::monoRegular (9.0f));
            gains.setColour (juce::Label::textColourId, brand::textSecondary);
            gains.setTooltip ("pre-FX / post-FX / post-fader (peak dBFS)");
            addAndMakeVisible (gains);

            applySuggest.setVisible (false);
            applySuggest.setTooltip ("Apply the suggested makeup");
            applySuggest.onClick = [this]
            {
                if (lastSuggest > 0.0f)
                    panel.onTrackMakeup (index, lastSuggest);
            };
            addAndMakeVisible (applySuggest);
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

            juce::String takesTip ("Takes: ");

            if (track.takes.empty())
                takesTip << "none yet";
            else
            {
                takesTip << (int) track.takes.size() << " (";

                for (size_t i = 0; i < track.takes.size(); ++i)
                    takesTip << (i > 0 ? ", " : "") << track.takes[i].fileName;

                takesTip << ")";
            }

            name.setTooltip (takesTip);
            newFromInput.setEnabled (track.inputHardware > 0);

            const bool isDupe = track.armed && model.isDuplicateArmedInput (track.inputHardware);
            dupe.setText (isDupe ? "dupe" : juce::String(), juce::dontSendNotification);
            dupe.setVisible (isDupe);
            armedState = track.armed;

            const auto engineIndex = panel.engineIndexForModel (index);
            const auto gs = engineIndex >= 0 ? panel.session.getGainStageMeters (engineIndex)
                                             : Session::GainStageMeters {};

            // R4 gain staging readout (pure hint, never auto-applied).
            if (! makeup.isMouseButtonDown())
            {
                const auto current = engineIndex >= 0 ? panel.session.getTrackMakeupDb (engineIndex)
                                                      : 0.0f;

                if (std::abs ((float) makeup.getValue() - current) > 0.01f)
                    makeup.setValue (current, juce::dontSendNotification);
            }

            makeup.setEnabled (gs.postFxAvailable);

            const auto fmt = [] (bool ok, float db)
            {
                return ok ? juce::String (db, 1) : juce::String ("--");
            };

            gains.setText ("P " + fmt (gs.preFxAvailable, gs.preFxPeakDb)
                               + "  FX " + fmt (gs.postFxAvailable, gs.postFxPeakDb)
                               + "  F " + fmt (gs.postFaderAvailable, gs.postFaderPeakDb),
                           juce::dontSendNotification);

            const bool loss = gs.preFxAvailable && gs.postFxAvailable
                           && gs.postFxPeakDb < gs.preFxPeakDb - 3.0f;

            if (lossTimer.update (loss, 50.0))
            {
                lastSuggest = rrs::gainstage::suggestMakeupDb (gs.preFxPeakDb, gs.postFxPeakDb);

                if (lastSuggest > 0.0f)
                {
                    applySuggest.setButtonText ("Apply +" + juce::String (lastSuggest, 1));
                    applySuggest.setVisible (true);
                }
                else
                {
                    applySuggest.setVisible (false);
                }
            }
            else
            {
                applySuggest.setVisible (false);
            }

            repaint();
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (6, 4);

            // Top line: name / input / new / arm / dupe / pan / volume.
            auto top = area.removeFromTop (20);

            name.setBounds (top.removeFromLeft (110));
            top.removeFromLeft (4);
            input.setBounds (top.removeFromLeft (150));
            top.removeFromLeft (4);
            newFromInput.setBounds (top.removeFromLeft (46));
            top.removeFromLeft (4);
            armed.setBounds (top.removeFromRight (52));
            top.removeFromRight (4);
            dupe.setBounds (top.removeFromRight (38));
            top.removeFromRight (2);
            pan.setBounds (top.removeFromRight (34));
            top.removeFromRight (4);
            volume.setBounds (top);

            // Bottom line: makeup slider + three-point readout + Apply suggestion.
            auto bottom = area.reduced (0, 2);
            makeup.setBounds (bottom.removeFromLeft (150));
            bottom.removeFromLeft (6);
            applySuggest.setBounds (bottom.removeFromRight (78));
            bottom.removeFromRight (4);
            gains.setBounds (bottom);
        }

    private:
        InputsTracksPanel& panel;
        const int index;
        juce::Label name;
        juce::ComboBox input;
        juce::Slider volume, pan;
        juce::ToggleButton armed;
        juce::TextButton newFromInput;
        juce::Label dupe;
        juce::Slider makeup;
        juce::Label gains;
        juce::TextButton applySuggest { "Apply" };
        rrs::gainstage::SustainedCondition lossTimer { rrs::gainstage::lossWindowMs };
        float lastSuggest = 0.0f;
        bool armedState = false;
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

        removeUnusedButton.setTooltip ("Remove every input that is not bound to a track "
                                       "and not armed (leftovers from experiments)");
        removeUnusedButton.onClick = [this] { onRemoveUnusedInputs(); };
        addAndMakeVisible (removeUnusedButton);

        inputsViewport.setViewedComponent (&inputsContent, false);
        inputsViewport.setScrollBarsShown (true, false);
        addAndMakeVisible (inputsViewport);

        tracksViewport.setViewedComponent (&tracksContent, false);
        tracksViewport.setScrollBarsShown (true, false);
        addAndMakeVisible (tracksViewport);

        // R2b-2: where the performer is heard (console = the desk only, studio =
        // the studio's soft monitor) and the owner's monitor gate.
        monitorLabel.setFont (brand::monoRegular (11.0f));
        monitorLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        monitorLabel.setText ("Monitor", juce::dontSendNotification);
        addAndMakeVisible (monitorLabel);

        monitorMode.addItem ("Console", 1);
        monitorMode.addItem ("Studio", 2);
        monitorMode.setTooltip ("Console: heard through the desk only. Studio: the "
                                "studio's soft monitor is on.");
        monitorMode.onChange = [this] { onMonitorModeChanged (monitorMode.getSelectedId()); };
        addAndMakeVisible (monitorMode);

        monitorGate.setTooltip ("While a take rolls, keep the armed inputs out of the "
                                "studio monitor (no double monitoring)");
        monitorGate.onClick = [this] { onMonitorGateChanged (monitorGate.getToggleState()); };
        addAndMakeVisible (monitorGate);

        // R3-6: recover a concert project from record.json + audiofiles (the
        // deleted-channel incident). Confirmation + automatic backup.
        rebuildButton.setTooltip ("Rebuild the concert project from record.json and "
                                  "audiofiles (backs the session up first)");
        rebuildButton.onClick = [this]
        {
            juce::Component::SafePointer<InputsTracksPanel> safeThis (this);
            juce::AlertWindow::showOkCancelBox (
                juce::MessageBoxIconType::WarningIcon,
                "Rebuild project from record.json",
                "This rebuilds tracks and clips from record.json + audiofiles. "
                "The current session is backed up next to the edit first.\n\nContinue?",
                "Rebuild", "Cancel", nullptr,
                juce::ModalCallbackFunction::create ([safeThis] (int result)
                {
                    if (safeThis == nullptr || result != 1)
                        return;

                    if (safeThis->session.rebuildFromRecordingJson())
                        safeThis->report ("Project rebuilt from record.json.", false);
                    else
                        safeThis->report ("Rebuild failed: " + safeThis->session.getLastError(), true);

                    safeThis->refreshStructure();
                }));
        };
        addAndMakeVisible (rebuildButton);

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

        // Item 5: a deferred/refused apply (mid-take) must be visible, not swallowed.
        if (! session.applyInputTrackModelToEngine())
            if (session.getLastError().isNotEmpty())
                report (session.getLastError(), true);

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

    void InputsTracksPanel::onInputTrim (int hardwareInput, float db, bool persist)
    {
        if (db > 0.01f)
        {
            // SAFETY (P0): a positive trim lifts the monitor level as well.
            juce::Component::SafePointer<InputsTracksPanel> safeThis (this);
            juce::AlertWindow::showOkCancelBox (
                juce::MessageBoxIconType::WarningIcon,
                "Input trim above 0 dB",
                "Boosting the input also raises the monitor level and can feed back "
                "acoustically. Use HEADPHONES, never speakers.\n\nContinue?",
                "Boost", "Cancel", nullptr,
                juce::ModalCallbackFunction::create ([safeThis, hardwareInput, db] (int result)
                {
                    if (safeThis == nullptr)
                        return;

                    if (result == 1)
                        safeThis->session.setInputTrimDb (hardwareInput, db, true);

                    safeThis->refreshStructure();
                }));
            refreshStructure();
            return;
        }

        if (! session.setInputTrimDb (hardwareInput, db, false, persist))
        {
            report ("Could not set the input trim.", true);
            return;
        }

        report ("Input " + juce::String (hardwareInput).paddedLeft ('0', 2)
                    + " trim " + juce::String (db, 1) + " dB (recorded and monitored).",
                false);
    }

    void InputsTracksPanel::onInputArmed (int hardwareInput, bool shouldArm)
    {
        auto model = session.getInputTrackModel();
        model.setInputArmed (hardwareInput, shouldArm);
        applyModel (model);
    }

    void InputsTracksPanel::onInputRemove (int hardwareInput)
    {
        if (! session.removeInput (hardwareInput))
        {
            report ("Could not remove input " + juce::String (hardwareInput) + ".", true);
            return;
        }

        refreshStructure();
        report ("Input " + juce::String (hardwareInput) + " removed (its tracks are now None).",
                false);
    }

    void InputsTracksPanel::onRemoveUnusedInputs()
    {
        const auto removed = session.removeUnusedInputs();

        if (removed <= 0)
        {
            report ("No unused inputs to remove.", false);
            return;
        }

        refreshStructure();
        report (juce::String (removed) + " unused input(s) removed.", false);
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

    void InputsTracksPanel::onTrackMakeup (int trackIndex, float db)
    {
        const auto engineIndex = engineIndexForModel (trackIndex);

        if (engineIndex >= 0)
            session.setTrackMakeupDb (engineIndex, db);

        // No refreshStructure(): the row's 20 Hz update renders the new readout;
        // rebuilding on every slider step aborted the drag (review #2).
    }

    int InputsTracksPanel::engineIndexForModel (int modelIndex)
    {
        const auto& tracks = session.getInputTrackModel().getTracks();
        const auto engineCount = session.getNumAudioTracks();

        if ((int) modelToEngineCache.size() != (int) tracks.size()
            || modelToEngineCount != engineCount)
        {
            modelToEngineCache.assign (tracks.size(), -1);

            for (size_t i = 0; i < tracks.size(); ++i)
                modelToEngineCache[i] = session.engineIndexForModelTrack (tracks[i].index);

            modelToEngineCount = engineCount;
        }

        if (modelIndex < 1 || modelIndex > (int) modelToEngineCache.size())
            return -1;

        return modelToEngineCache[(size_t) modelIndex - 1];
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

    void InputsTracksPanel::onNewTrackFromInput (int trackIndex)
    {
        const auto* binding = session.getInputTrackModel().findTrack (trackIndex);

        if (binding == nullptr || binding->inputHardware <= 0)
        {
            report ("This track has no input to copy.", true);
            return;
        }

        // Capture the input BEFORE the call: inserting the new model track
        // invalidates the binding pointer.
        const auto hardwareInput = binding->inputHardware;
        const auto created = session.createTrackFromInput (trackIndex, hardwareInput);

        if (created < 0)
        {
            report (session.getLastError().isNotEmpty() ? session.getLastError()
                                                        : juce::String ("Could not add the track."),
                    true);
            return;
        }

        refreshStructure();
        report ("Track " + juce::String (created) + " created from input "
                    + juce::String (hardwareInput).paddedLeft ('0', 2)
                    + " (arm is off).",
                false);
    }

    void InputsTracksPanel::onMonitorModeChanged (int modeIndex)
    {
        session.setMonitoringMode (modeIndex == 2 ? Session::MonitoringMode::studio
                                                  : Session::MonitoringMode::console);

        if (modeIndex == 2 && session.isMonitorFeedbackRisk())
            report ("Monitoring ON: input and output are the SAME device - use "
                    "HEADPHONES only, speakers will feed back.",
                    true);
        else
            report (modeIndex == 2 ? "Monitoring: studio soft monitor (use headphones)."
                                   : "Monitoring: desk only (studio output silent).",
                    false);

        refreshStructure();
    }

    void InputsTracksPanel::onMonitorGateChanged (bool shouldEnable)
    {
        session.setMonitorGateEnabled (shouldEnable);
        report (shouldEnable ? "Monitor gate on: armed inputs are kept out of the studio monitor."
                             : "Monitor gate off: the studio keeps monitoring during a take.",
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

        const auto modeId = session.isMonitoringModeStudio() ? 2 : 1;

        if (monitorMode.getSelectedId() != modeId)
            monitorMode.setSelectedId (modeId, juce::dontSendNotification);

        if (monitorGate.getToggleState() != session.isMonitorGateEnabled())
            monitorGate.setToggleState (session.isMonitorGateEnabled(), juce::dontSendNotification);
    }

    void InputsTracksPanel::timerCallback()
    {
        static const bool guiDebug =
            juce::SystemStats::getEnvironmentVariable ("RRS_DEBUG_GUI", "0") == "1";
        static double lastPanelLogMs = 0.0;

        if (guiDebug)
        {
            const auto nowMs = juce::Time::getMillisecondCounterHiRes();

            if (nowMs - lastPanelLogMs >= 1000.0)
            {
                lastPanelLogMs = nowMs;
                juce::String reads;

                for (auto& source : session.getInputTrackModel().getInputs())
                    reads << (reads.isEmpty() ? "" : ",")
                          << source.hardwareInput << ":"
                          << juce::String (session.peekInputMeter (source.hardwareInput - 1).peak, 2);

                std::cerr << "[dbg] meters: panelReads=[" << reads.toStdString() << "]"
                          << std::endl;
            }
        }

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

        auto headerRow = area.removeFromTop (22);
        monitorGate.setBounds (headerRow.removeFromRight (54));
        headerRow.removeFromRight (4);
        rebuildButton.setVisible (session.getConcertSessionRoot() != juce::File());
        rebuildButton.setBounds (headerRow.removeFromRight (72));
        headerRow.removeFromRight (4);
        removeUnusedButton.setBounds (headerRow.removeFromRight (120));
        headerRow.removeFromRight (4);
        monitorMode.setBounds (headerRow.removeFromRight (88));
        headerRow.removeFromRight (4);
        monitorLabel.setBounds (headerRow.removeFromRight (56));
        headerRow.removeFromRight (8);
        header.setBounds (headerRow);

        area.removeFromTop (2);

        const auto columns = rrs::inputpanel::layoutColumns (area.getWidth());

        auto inputsArea = area.removeFromLeft (columns.leftWidth);
        area.removeFromLeft (columns.gap);
        auto tracksArea = area;

        inputsTitle.setBounds (inputsArea.removeFromTop (16));
        tracksTitle.setBounds (tracksArea.removeFromTop (16));

        inputsViewport.setBounds (inputsArea);
        tracksViewport.setBounds (tracksArea);

        // The input row has an EXPLICIT 90 px meter column (rightmost, after Arm).
        // A list narrower than the sum of controls + meter must scroll horizontally
        // instead of squeezing the meter to ~0 px (the owner's "dead meters").
        const int roleWidth = juce::jmax (90, juce::jmin (180, inputsViewport.getWidth() / 4));
        const int rowMinWidth = rrs::inputpanel::inputRowMinWidth (roleWidth);
        const int inputsWidth = juce::jmax (rowMinWidth, inputsViewport.getWidth() - 14);
        const int tracksWidth = rrs::inputpanel::contentWidth (tracksViewport.getWidth() - 14,
                                                               rrs::inputpanel::minColumnWidth);

        inputsViewport.setScrollBarsShown (true, true);
        tracksViewport.setScrollBarsShown (true, columns.horizontalScroll);

        int y = 0;

        for (auto& row : inputRows)
        {
            row->setColumnWidths (roleWidth);
            row->setBounds (0, y, inputsWidth, rowHeight);
            y += rowHeight;
        }

        addInputButton.setBounds (0, y, inputsWidth, rowHeight);
        y += rowHeight;
        inputsContent.setSize (inputsWidth, juce::jmax (y, 1));

        y = 0;

        for (auto& row : trackRows)
        {
            row->setBounds (0, y, tracksWidth, trackRowHeight);
            y += trackRowHeight;
        }

        addTrackButton.setBounds (0, y, tracksWidth, trackRowHeight);
        y += trackRowHeight;
        tracksContent.setSize (tracksWidth, juce::jmax (y, 1));
    }
}
