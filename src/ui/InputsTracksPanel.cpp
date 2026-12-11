// raw-radio-studio - Inputs / Tracks panels (Epic 9, stage R2b-1).

#include "InputsTracksPanel.h"

#include "BrandColours.h"
#include "BrandFonts.h"
#include "MeterBallistics.h"

#include "studio/Session.h"
#include "studio/GainStageHints.h"

#include "RenameModel.h"
#include "RoutingListModel.h"

#include <algorithm>

namespace rrs
{
    namespace
    {
        // R4b / S1: an input row is TWO lines — identity/capture on top, the routing
        // lists (`Rec` / `-> Track` / `Mon` + level) below.
        constexpr int rowHeight = rrs::inputpanel::inputRowLineHeight * 2;
        constexpr int trackRowHeight = 50;

        juce::Colour meterColourFor (float db)
        {
            if (db > -1.0f)
                return juce::Colour (0xffe06c6c);

            return db > -18.0f ? juce::Colour (0xff6cc28a) : juce::Colour (0xff4a8f5f);
        }

        /** A label that reports a click (JUCE's `Label` has no click callback). */
        struct ClickLabel final : juce::Label
        {
            std::function<void()> onClick;

            void mouseUp (const juce::MouseEvent& event) override
            {
                juce::Label::mouseUp (event);

                if (event.mouseWasClicked() && onClick != nullptr)
                    onClick();
            }
        };

        /** A one-shot inline editor: Enter COMMITS, Esc and losing focus CANCEL (a click
            elsewhere must never rename something behind the operator's back). */
        class InlineEditor final : public juce::TextEditor
        {
        public:
            InlineEditor()
            {
                setFont (brand::monoRegular (12.0f));
                setSelectAllWhenFocused (true);
                setIndents (2, 0);
                setInputRestrictions (64);
                setVisible (false);

                onReturnKey = [this] { finish (false); };
                onEscapeKey = [this] { finish (true); };
                onFocusLost = [this] { finish (true); };
            }

            std::function<void (const juce::String&)> onCommit;

            void begin (const juce::String& text, juce::Rectangle<int> bounds)
            {
                finishing = false;
                setText (text, juce::dontSendNotification);
                setBounds (bounds);
                setVisible (true);
                toFront (true);
                grabKeyboardFocus();
                selectAll();
            }

            void cancel()
            {
                finishing = true;
                setVisible (false);
            }

        private:
            void finish (bool cancelled)
            {
                if (finishing)
                    return;

                finishing = true;
                const auto text = getText();
                setVisible (false);

                if (! cancelled && onCommit != nullptr)
                    onCommit (text);
            }

            bool finishing = false;
        };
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

            // The role renames INLINE: click the label, Enter commits, Esc / focus loss
            // cancels (see `InlineEditor`). A concert session's roles come from the plan,
            // so the panel refuses the edit (and says so).
            roleLabel.setFont (brand::monoRegular (12.0f));
            roleLabel.setColour (juce::Label::textColourId, brand::textPrimary);
            roleLabel.setTooltip ("Click to rename the role (a-z, 0-9, underscore). "
                                  "Enter saves, Esc cancels.");
            roleLabel.onClick = [this] { beginRoleEdit(); };
            addAndMakeVisible (roleLabel);

            roleEditor.onCommit = [this] (const juce::String& text)
            { panel.commitInputRole (hw, text); };
            addChildComponent (roleEditor);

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

            // --- R4b / S1: the routing lists (FR-RTM-10) --------------------------
            rec.setButtonText ("Rec");
            rec.setTooltip ("Assigns the record channel of this input (IN -> REC, "
                            "post-trim). Until REC feeds the take writer, recording "
                            "follows the arm (IN -> track).");
            rec.onClick = [this] { panel.onInputRec (hw, rec.getToggleState()); };
            addAndMakeVisible (rec);

            trackLabel.setText ("Track", juce::dontSendNotification);
            trackLabel.setFont (brand::monoRegular (11.0f));
            trackLabel.setColour (juce::Label::textColourId, brand::textSecondary);
            trackLabel.setJustificationType (juce::Justification::centredLeft);
            addAndMakeVisible (trackLabel);

            assignTo.setTooltip ("Track that records this input (None = not assigned). "
                                 "One input may feed two tracks (duplicate take).");
            // The popup row height (20 px) comes from the GLOBAL `BrandLookAndFeel`
            // override: a component-local LookAndFeel would short-circuit `findColour`
            // and paint this combo (and its menu) outside the brand palette.
            assignTo.onChange = [this]
            {
                const auto id = assignTo.getSelectedId();
                panel.onInputTrack (hw, id > 0 ? id - 1 : 0);   // 0 = None
            };
            addAndMakeVisible (assignTo);

            mon.setButtonText ("Mon");
            mon.setTooltip ("Put this input in the monitor bus (headphones). It does NOT "
                            "turn monitoring on - the Monitor button does.");
            mon.onClick = [this] { panel.onInputMon (hw, mon.getToggleState()); };
            addAndMakeVisible (mon);

            monLevel.setSliderStyle (juce::Slider::LinearHorizontal);
            monLevel.setRange (-60.0, 6.0, 0.5);
            // 64 px for "-60.0 dB" (8 glyphs + padding); the 8 px came off `-> Track`.
            monLevel.setTextBoxStyle (juce::Slider::TextBoxRight, true, 64, 16);
            monLevel.setTextValueSuffix (" dB");
            monLevel.setTooltip ("Monitor level for this input (-60...+6 dB, 0.5 dB steps)");
            monLevel.onValueChange = [this]
            {
                // A drag edits the LIVE model only; the SESSION is written once, on
                // mouse-up. Keyboard/arrow steps are discrete, so they persist at once.
                levelDirty = true;

                if (! monLevel.isMouseButtonDown())
                    persistLevel();
            };
            monLevel.onDragEnd = [this] { persistLevel(); };
            addAndMakeVisible (monLevel);

            routingBadge.setFont (brand::monoRegular (10.0f));
            routingBadge.setColour (juce::Label::textColourId, juce::Colour (0xffd1a24a));
            routingBadge.setJustificationType (juce::Justification::centredLeft);
            addAndMakeVisible (routingBadge);
        }

        void update (const InputSource& source, const routing::RoutingModel& routing,
                     const InputTrackModel& model)
        {
            armedState = source.enabled && source.armed;
            number.setText (juce::String (source.hardwareInput).paddedLeft ('0', 2),
                            juce::dontSendNotification);
            enabled.setToggleState (source.enabled, juce::dontSendNotification);
            armed.setToggleState (source.armed, juce::dontSendNotification);
            armed.setEnabled (source.enabled);

            currentRole = source.role;

            // Never fight an open inline editor: the label underneath is hidden and its
            // text is refreshed when the editor closes (a rebuilt row starts clean).
            if (! roleEditor.isVisible())
            {
                roleLabel.setVisible (true);

                if (roleLabel.getText() != source.role)
                    roleLabel.setText (source.role, juce::dontSendNotification);
            }

            if (! trim.isMouseButtonDown()
                && std::abs ((float) trim.getValue() - source.trimDb) > 0.01f)
                trim.setValue (source.trimDb, juce::dontSendNotification);

            roleLabel.setEnabled (source.enabled);

            // --- R4b routing lists -------------------------------------------------
            const auto record = routinglist::recordStateFor (routing, source.hardwareInput);
            rec.setToggleState (record.assigned, juce::dontSendNotification);
            rec.setEnabled (source.enabled);

            const auto assignment = routinglist::trackForInput (model, source.hardwareInput);
            refreshTrackItems (model);
            assignTo.setSelectedId (assignment.trackIndex > 0 ? assignment.trackIndex + 1 : 1,
                                    juce::dontSendNotification);
            assignTo.setEnabled (! model.getTracks().empty());

            const auto* monitor = routing.findSend (routing::Receiver::MON,
                                                    { routing::SourceKind::Input,
                                                      source.hardwareInput });
            mon.setToggleState (monitor != nullptr && monitor->enabled,
                                juce::dontSendNotification);
            mon.setEnabled (source.enabled);

            if (! monLevel.isMouseButtonDown() && monitor != nullptr
                && std::abs ((float) monLevel.getValue() - monitor->gainDb) > 0.01f)
                monLevel.setValue (monitor->gainDb, juce::dontSendNotification);

            monLevel.setEnabled (monitor != nullptr && source.enabled);

            const auto badge = routinglist::duplicateRecordBadge (routing, model,
                                                                  source.hardwareInput);

            if (routingBadge.getText() != badge)
                routingBadge.setText (badge, juce::dontSendNotification);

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
            // Explicit columns incl. a RIGHTMOST 90 px meter (after Arm) on line 1, and
            // the routing lists (Rec / -> Track / Mon / level / badge) on line 2. The
            // row is always given at least `requiredWidth` by the panel (horizontal
            // scroll), so neither line can collapse.
            const auto columns = rrs::inputpanel::layoutInputRow (getLocalBounds(), roleWidth);

            const auto fit = [] (juce::Rectangle<int> r) { return r.reduced (0, 1); };

            number.setBounds (fit (columns.number));
            enabled.setBounds (fit (columns.enabled));
            roleLabel.setBounds (fit (columns.role));
            roleEditor.setBounds (fit (columns.role));
            trim.setBounds (fit (columns.trim));
            clip.setBounds (fit (columns.clip));
            armed.setBounds (fit (columns.arm));
            meterBounds = columns.meter.reduced (0, 4);
            remove.setBounds (fit (columns.remove));

            const auto controls = [] (juce::Rectangle<int> r) { return r.reduced (0, 2); };

            rec.setBounds (controls (columns.rec));
            trackLabel.setBounds (controls (columns.trackLabel));
            assignTo.setBounds (controls (columns.toTrack));
            mon.setBounds (controls (columns.mon));
            monLevel.setBounds (controls (columns.monLevel));
            routingBadge.setBounds (controls (columns.badge));
        }

        void setColumnWidths (int rolePx)
        {
            roleWidth = rolePx;
        }

    private:
        void beginRoleEdit()
        {
            if (roleEditor.isVisible())
                return;

            if (! panel.isInputRoleEditable())
            {
                panel.reportRoleLocked();
                return;
            }

            roleLabel.setVisible (false);
            roleEditor.begin (currentRole, roleLabel.getBounds());
        }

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
        ClickLabel roleLabel;
        InlineEditor roleEditor;
        juce::String currentRole;
        juce::Slider trim;
        juce::Label clip;
        juce::ToggleButton armed;
        juce::TextButton remove { "x" };

        // R4b / S1 routing lists (FR-RTM-10).
        juce::ToggleButton rec;
        juce::Label trackLabel;       ///< ASCII `Track` label in front of the combo
        juce::ComboBox assignTo;      ///< None + one item per MODEL track (`index + 1`)
        juce::ToggleButton mon;
        juce::Slider monLevel;        ///< -60…+6 dB, 0.5 dB steps
        juce::Label routingBadge;
        std::vector<std::pair<int, juce::String>> offeredTracks;   ///< what the combo shows
        /** A monitor-level change sits in the live model but is not persisted yet.
            `onValueChange` fires per drag step AND once more around the release, so the
            flag keeps exactly ONE session write per drag (measured: a 30-step drag
            persists once, on mouse-up). */
        bool levelDirty = false;

        void persistLevel()
        {
            if (! levelDirty)
                return;

            levelDirty = false;
            panel.onInputMonitorDragEnd (hw, (float) monLevel.getValue());
        }

        /** Rebinds the `-> Track` combo when the list CHANGED — by index AND by name, so
            a renamed track does not keep its stale label (a rebuild every 20 Hz tick
            would close an open popup, so it is diffed). `None` is always present, even
            when the model has no tracks yet. */
        void refreshTrackItems (const InputTrackModel& model)
        {
            std::vector<std::pair<int, juce::String>> wanted;
            wanted.reserve (model.getTracks().size());

            for (auto& track : model.getTracks())
                wanted.emplace_back (track.index,
                                     track.name.isNotEmpty()
                                         ? track.name
                                         : juce::String ("Track ") + juce::String (track.index));

            if (wanted == offeredTracks)
                return;

            offeredTracks = wanted;
            assignTo.clear (juce::dontSendNotification);
            assignTo.addItem ("None", 1);

            for (auto& entry : wanted)
                assignTo.addItem (juce::String ("-> ") + juce::String (entry.first) + " "
                                      + entry.second,
                                  entry.first + 1);
        }
    };

    //==============================================================================
    class InputsTracksPanel::TrackRow final : public juce::Component
    {
    public:
        TrackRow (InputsTracksPanel& ownerPanel, int trackIndex)
            : panel (ownerPanel), index (trackIndex)
        {
            // The track name renames inline (click it): Enter commits, Esc / focus loss
            // cancels. It only affects the label and FUTURE take names.
            nameLabel.setFont (brand::monoRegular (12.0f));
            nameLabel.setColour (juce::Label::textColourId, brand::textPrimary);
            nameLabel.setTooltip ("Click to rename the track (future take names only; "
                                  "recorded files keep theirs).");
            nameLabel.onClick = [this]
            {
                if (nameEditor.isVisible())
                    return;

                nameLabel.setVisible (false);
                nameEditor.begin (currentName, nameLabel.getBounds());
            };
            addAndMakeVisible (nameLabel);

            nameEditor.onCommit = [this] (const juce::String& text)
            { panel.commitTrackName (index, text); };
            addChildComponent (nameEditor);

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
            currentName = track.name.isNotEmpty() ? track.name
                                                  : juce::String ("Track ") + juce::String (track.index);

            if (! nameEditor.isVisible())
            {
                nameLabel.setVisible (true);

                if (nameLabel.getText() != currentName)
                    nameLabel.setText (currentName, juce::dontSendNotification);
            }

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

            nameLabel.setTooltip (takesTip);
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

            nameLabel.setBounds (top.removeFromLeft (110));
            nameEditor.setBounds (nameLabel.getBounds());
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
        ClickLabel nameLabel;
        InlineEditor nameEditor;
        juce::String currentName;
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

    bool InputsTracksPanel::isInputRoleEditable() const
    {
        // A concert session (live or imported) takes its roles from the cm plan: renaming
        // one would break that session's `audiofiles/NN_<role>.wav` contract.
        return rename::canEditInputRole (session.isConcertSession()
                                         || session.isConcertRecordingSession());
    }

    void InputsTracksPanel::reportRoleLocked()
    {
        report (rename::roleLockedMessage(), false);
    }

    void InputsTracksPanel::commitInputRole (int hardwareInput, const juce::String& raw)
    {
        if (! isInputRoleEditable())
        {
            reportRoleLocked();
            refreshStructure();
            return;
        }

        // Same rules as the record dialog: sanitise, refuse `unknown`, refuse a duplicate.
        juce::StringArray otherRoles;

        for (auto& input : session.getInputTrackModel().getInputs())
            if (input.hardwareInput != hardwareInput)
                otherRoles.add (ConcertSessionPlan::sanitizeRole (input.role));

        const auto checked = rename::checkInputRole (raw, otherRoles);

        if (! checked.ok)
        {
            report (checked.error, true);
            refreshStructure();     // put the old label back
            return;
        }

        auto model = session.getInputTrackModel();

        if (! model.setInputRole (hardwareInput, checked.value))
        {
            report ("The role of input " + juce::String (hardwareInput)
                        + " could not be set.", true);
            refreshStructure();
            return;
        }

        // Persists, applies to the engine and rebuilds the rows (the label shows the
        // stored value); future `audiofiles/NN_<role>.wav` names follow it.
        applyModel (model);

        report ("Input " + juce::String (hardwareInput).paddedLeft ('0', 2) + " role: "
                    + checked.value
                    + (checked.sanitised ? " (normalised to a-z, 0-9, underscore)."
                                         : juce::String (".")),
                false);
    }

    void InputsTracksPanel::commitTrackName (int trackIndex, const juce::String& raw)
    {
        juce::StringArray otherNames;

        for (auto& track : session.getInputTrackModel().getTracks())
            if (track.index != trackIndex)
                otherNames.add (track.name);

        const auto checked = rename::checkTrackName (raw, otherNames);

        if (! checked.ok)
        {
            report (checked.error, true);
            refreshStructure();     // put the old label back
            return;
        }

        // D1: a narrow rename — the generic model setter re-derives track identity and
        // would drop the channel's MON cells (a concert rail has no engineItemID).
        if (! session.renameInputTrack (trackIndex, checked.value))
        {
            report (session.getLastError().isNotEmpty()
                        ? session.getLastError()
                        : "The name of track " + juce::String (trackIndex) + " could not be set.",
                    true);
            refreshStructure();     // put the old label back
            return;
        }

        // D7: ONE honest message. Mid-take the name is STORED and the engine label follows
        // after the pass; the panel no longer prints "renamed" next to the generic
        // "cannot change inputs/arm while a take is recording" notice.
        report ("Track " + juce::String (trackIndex) + " name: " + checked.value
                    + (session.isRecording()
                           ? " (saved; applies after the take stops)."
                           : " (future takes only; recorded files keep their names)."),
                false);

        refreshStructure();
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

    //==============================================================================
    // R4b / S1: the routing lists of one input row (FR-RTM-10). Every handler edits the
    // LIVE model through the thin `Session` API and NEVER calls `refreshStructure()`:
    // the 20 Hz row update re-reads both models, and a rebuild in the middle of an
    // interaction (a slider drag, an open combo popup) would abort it.

    void InputsTracksPanel::onInputRec (int hardwareInput, bool shouldRecord)
    {
        const routing::Source source { routing::SourceKind::Input, hardwareInput };
        const auto label = "Input " + juce::String (hardwareInput).paddedLeft ('0', 2);
        const auto before = routinglist::recordStateFor (session.getRoutingModel(), hardwareInput);

        // m3: never announce an action that did not happen. A stale toggle (the cell is
        // already in the requested state) says so and writes nothing at all.
        if (! shouldRecord && ! before.assigned)
        {
            report (label + " already has no record channel.", false);
            return;
        }

        if (shouldRecord && before.assigned)
        {
            report (label + " already holds record channel "
                        + juce::String (before.recordChannel) + ".",
                    false);
            return;
        }

        routing::Send send;
        send.receiver = routing::Receiver::REC;
        send.source = source;
        send.tap = routing::Tap::PostTrim;   // FR-RTM-3: the record tap is post-trim
        send.enabled = shouldRecord;

        // OFF is a DISABLED cell (its place and level survive; `updateRoutingSend`
        // switches it back on instead of re-adding it as a duplicate).
        if (! session.updateRoutingSend (send, /*persist*/ true))
        {
            report (label + (shouldRecord ? " cannot take a record channel: "
                                          : " cannot clear its record channel: ")
                        + session.getLastError(),
                    true);
            return;
        }

        if (! shouldRecord)
        {
            report (label + " no longer holds a record channel.", false);
            return;
        }

        const auto state = routinglist::recordStateFor (session.getRoutingModel(), hardwareInput);
        report (label + " assigns record channel " + juce::String (state.recordChannel)
                    + " (recording still follows the arm).",
                false);
    }

    void InputsTracksPanel::onInputTrack (int hardwareInput, int trackIndex)
    {
        auto model = session.getInputTrackModel();

        if (trackIndex <= 0)
        {
            // "None": unbind the FIRST track that points at this input (the one the row
            // shows). Other tracks, if any, keep their duplicate-take assignment.
            const auto assignment = routinglist::trackForInput (model, hardwareInput);

            if (assignment.trackIndex <= 0)
                return;

            model.setTrackInput (assignment.trackIndex, 0);
        }
        else if (! model.setTrackInput (trackIndex, hardwareInput))
        {
            report ("Track " + juce::String (trackIndex) + " cannot take input "
                        + juce::String (hardwareInput) + ".", true);
            return;
        }

        session.setInputTrackModel (model);

        if (! session.applyInputTrackModelToEngine())
            if (session.getLastError().isNotEmpty())
                report (session.getLastError(), true);

        const auto assignment = routinglist::trackForInput (session.getInputTrackModel(),
                                                           hardwareInput);

        if (assignment.trackIndex <= 0)
        {
            report ("Input " + juce::String (hardwareInput).paddedLeft ('0', 2)
                        + " is no longer assigned to a track.",
                    false);
            return;
        }

        // FR-RTM-6: one input on two tracks is legal (a duplicate take) — say so
        // instead of leaving the engineer wondering why two meters move.
        report ("Input " + juce::String (hardwareInput).paddedLeft ('0', 2)
                    + " now records into track " + juce::String (trackIndex)
                    + (assignment.boundCount > 1
                           ? " (" + juce::String (assignment.boundCount) + " tracks share it)."
                           : juce::String (".")),
                false);
    }

    void InputsTracksPanel::onInputMon (int hardwareInput, bool shouldMonitor)
    {
        const routing::Source source { routing::SourceKind::Input, hardwareInput };
        const auto label = "Input " + juce::String (hardwareInput).paddedLeft ('0', 2);

        const auto* existing = session.getRoutingModel().findSend (routing::Receiver::MON,
                                                                  source);
        const bool monitors = existing != nullptr && existing->enabled;

        // m3: a stale toggle writes nothing and says the truth instead of claiming it
        // "left the monitor bus" when it was never in it.
        if (shouldMonitor == monitors)
        {
            report (label + (shouldMonitor ? " is already in the monitor bus."
                                           : " is not in the monitor bus."),
                    false);
            return;
        }

        const auto send = routinglist::monitorToggleSend (session.getRoutingModel(), source,
                                                          shouldMonitor);

        if (! session.updateRoutingSend (send, /*persist*/ true))
        {
            report (label + ": the monitor bus cannot be changed: " + session.getLastError(),
                    true);
            return;
        }

        // Deliberate (FR-RTM-13): a MON cell NEVER turns monitoring on. Only the
        // Monitor button does, so the message says where the sound comes from.
        report (shouldMonitor
                    ? label + " is in the monitor bus. Monitoring itself stays the Monitor button."
                    : label + " left the monitor bus.",
                false);
    }

    void InputsTracksPanel::onInputMonitorLevel (int hardwareInput, float db, bool persist)
    {
        const routing::Source source { routing::SourceKind::Input, hardwareInput };

        if (session.updateMonitorLevel (source, db, persist))
            return;

        // A refusal during a drag must not spam the status line; on the final action it
        // is a real error (the row disables the slider when there is no MON cell).
        if (persist)
            report ("Monitor level not applied: " + session.getLastError(), true);
    }

    void InputsTracksPanel::onInputMonitorDragEnd (int hardwareInput, float db)
    {
        // The mouse-up of a level drag: exactly ONE session write, whatever the number
        // of value steps that arrived while the button was down.
        onInputMonitorLevel (hardwareInput, db, /*persist*/ true);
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
            row->update (source, session.getRoutingModel(), model);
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
                inputRows[(size_t) row]->update (source, session.getRoutingModel(), model);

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
