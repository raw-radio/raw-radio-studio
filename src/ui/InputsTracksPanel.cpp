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

            // READ-ONLY physical channel: the input row no longer chooses a track
            // (`-> Track` is gone — the input/track link lives on the TRACK row, so one
            // relation has one selector). This cell just says which hardware input this
            // row IS, in the same `IN NN` form the statuses use.
            hwLabel.setFont (brand::monoRegular (11.0f));
            hwLabel.setColour (juce::Label::textColourId, brand::textSecondary);
            hwLabel.setJustificationType (juce::Justification::centredLeft);
            hwLabel.setTooltip ("Physical device input channel. The track that records "
                                "it is chosen on the TRACK row.");
            addAndMakeVisible (hwLabel);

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
            // Follow the CURRENT model row (review M4): every callback below reads `hw`,
            // so it must name the channel this row renders NOW, not the one the row was
            // constructed with.
            hw = source.hardwareInput;

            const auto record = routinglist::recordStateFor (routing, source.hardwareInput);
            const auto* monitor = routing.findSend (routing::Receiver::MON,
                                                    { routing::SourceKind::Input,
                                                      source.hardwareInput });
            const bool monitors = monitor != nullptr && monitor->enabled;
            const auto badge = routinglist::duplicateRecordBadge (routing, model,
                                                                  source.hardwareInput);

            // Repaint ONLY when something visible changed (review P0 #5): this runs at
            // 20 Hz and an unconditional `repaint()` kept the whole row dirty every
            // tick. The meter repaints separately in `setMeter`.
            const auto signature = juce::String (source.hardwareInput)
                                       + "|" + juce::String ((int) source.enabled)
                                       + "|" + juce::String ((int) source.armed)
                                       + "|" + source.role
                                       + "|" + juce::String (source.trimDb, 2)
                                       + "|" + juce::String ((int) record.assigned)
                                       + "|" + juce::String ((int) monitors)
                                       + "|" + juce::String (monitor != nullptr ? monitor->gainDb
                                                                                : -60.0f, 1)
                                       + "|" + badge;

            const bool changed = signature != lastSignature;
            lastSignature = signature;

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
            rec.setToggleState (record.assigned, juce::dontSendNotification);
            rec.setEnabled (source.enabled);

            hwLabel.setText ("IN " + juce::String (source.hardwareInput).paddedLeft ('0', 2),
                             juce::dontSendNotification);

            mon.setToggleState (monitors, juce::dontSendNotification);
            mon.setEnabled (source.enabled);

            if (! monLevel.isMouseButtonDown() && monitor != nullptr
                && std::abs ((float) monLevel.getValue() - monitor->gainDb) > 0.01f)
                monLevel.setValue (monitor->gainDb, juce::dontSendNotification);

            monLevel.setEnabled (monitor != nullptr && source.enabled);

            if (routingBadge.getText() != badge)
                routingBadge.setText (badge, juce::dontSendNotification);

            if (changed)
                repaint();
        }

        void setMeter (float db)
        {
#if RRS_STUDIO_TEST_HOOKS
            // Test hooks: count how many 20 Hz passes REACHED this row (before the
            // visibility gate) and how many passed it, so a headless test can tell
            // "the filter skipped the row" apart from "the panel is hidden".
            ++meterCalls;

            if (! panel.metersForcedForTest && ! isShowing())
                return;

            ++meterShownCalls;
#else
            if (! isShowing())
                return;
#endif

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
                panel.report ("Low IN " + juce::String (hw).paddedLeft ('0', 2)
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
            hwLabel.setBounds (controls (columns.hardware));
            mon.setBounds (controls (columns.mon));
            monLevel.setBounds (controls (columns.monLevel));
            routingBadge.setBounds (controls (columns.badge));
        }

        void setColumnWidths (int rolePx)
        {
            roleWidth = rolePx;
        }

        /** The channel this row renders NOW (review M4: the 20 Hz guard compares it
            against the model, so a list change with the same row COUNT is detected). */
        int getHardwareInput() const noexcept { return hw; }

#if RRS_STUDIO_TEST_HOOKS
        float getMeterDbForTest() const noexcept { return meterDb; }
        int getMeterCallsForTest() const noexcept { return meterCalls; }
        int getMeterShownCallsForTest() const noexcept { return meterShownCalls; }
#endif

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
        /** The row's hardware channel. MUTABLE and refreshed from the model in
            `update()`: the row callbacks (`onInputEnabled`, `onInputRemove`, …) read
            THIS member, so a row that survived a model change with the same ROW COUNT
            would otherwise act on the channel it was built with (review M4). The
            20 Hz guard rebuilds on a list-signature change, so this is the second
            line of defence, not the only one. */
        int hw;
        int roleWidth = 110;
        float meterDb = -100.0f;
        juce::Rectangle<int> meterBounds;
        bool armedState = false;
        bool lowReported = false;
        /** Last rendered state (see `update`): `repaint()` only when it changed. */
        juce::String lastSignature;
#if RRS_STUDIO_TEST_HOOKS
        int meterCalls = 0;          ///< 20 Hz passes that reached `setMeter`
        int meterShownCalls = 0;     ///< ... and passed the `isShowing()` gate
#endif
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
        juce::Label hwLabel;          ///< read-only `IN NN` (physical input)
        juce::ToggleButton mon;
        juce::Slider monLevel;        ///< -60…+6 dB, 0.5 dB steps
        juce::Label routingBadge;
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

    };

    //==============================================================================
    class InputsTracksPanel::TrackRow final : public juce::Component
    {
    public:
        TrackRow (InputsTracksPanel& ownerPanel, int trackIndex)
            : panel (ownerPanel), index (trackIndex)
        {
            // Explicit track identity next to the editable name: `TRK 2` (the INPUT
            // rows say `IN 02` — an ordinal and a hardware channel must never read the
            // same). The name itself stays the rename target.
            indexLabel.setFont (brand::monoRegular (11.0f));
            indexLabel.setColour (juce::Label::textColourId, brand::textSecondary);
            indexLabel.setJustificationType (juce::Justification::centredLeft);
            indexLabel.setText ("TRK " + juce::String (index), juce::dontSendNotification);
            indexLabel.setTooltip ("Track number (the input row says IN NN for the "
                                   "physical channel)");
            addAndMakeVisible (indexLabel);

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

            input.setTooltip ("Physical input this track records from (IN NN)");
            input.onChange = [this] { panel.onTrackInput (index, input.getSelectedId() - 1); };
            addAndMakeVisible (input);

            volume.setSliderStyle (juce::Slider::LinearHorizontal);
            volume.setRange (-60.0, 12.0, 0.1);
            volume.setTextBoxStyle (juce::Slider::TextBoxRight, true, 44, 18);
            volume.setTooltip ("Track volume (dB)");
            volume.onValueChange = [this]
            {
                panel.onTrackVolume (index, (float) volume.getValue());

                // Discrete (keyboard/arrow) changes persist at once; a drag persists
                // ONCE on mouse-up (`onDragEnd`), never per step (review P0 #5).
                if (! volume.isMouseButtonDown())
                    panel.onTrackModelEditEnd();
            };
            volume.onDragEnd = [this] { panel.onTrackModelEditEnd(); };
            addAndMakeVisible (volume);

            pan.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            pan.setRange (-1.0, 1.0, 0.01);
            pan.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
            pan.setTooltip ("Pan");
            pan.onValueChange = [this]
            {
                panel.onTrackPan (index, (float) pan.getValue());

                if (! pan.isMouseButtonDown())
                    panel.onTrackModelEditEnd();
            };
            pan.onDragEnd = [this] { panel.onTrackModelEditEnd(); };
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
            // The row follows its CURRENT model index: a rebuild is not always in front
            // of a model reorder (the 20 Hz tick re-reads), and a row frozen on the index
            // it was constructed with would act on the wrong track (review P0 #1).
            index = track.index;

            if (indexLabel.getText() != "TRK " + juce::String (index))
                indexLabel.setText ("TRK " + juce::String (index), juce::dontSendNotification);

            currentName = track.name.isNotEmpty() ? track.name
                                                  : juce::String ("Track ") + juce::String (track.index);

            if (! nameEditor.isVisible())
            {
                nameLabel.setVisible (true);

                if (nameLabel.getText() != currentName)
                    nameLabel.setText (currentName, juce::dontSendNotification);
            }

            const int wanted = track.inputHardware + 1;

            // The item TEXT carries the role and who already uses the channel, so the
            // list is rebuilt when either changes — not only when the channel set does
            // (a second track sharing an input must show up as `· TRK 3`).
            juce::String choiceSignature;

            for (auto hardwareInput : selectable)
                choiceSignature << hardwareInput << ':'
                                << InputsTracksPanel::inputChoiceLabel (model, hardwareInput, false)
                                << '|';

            if (selectable != offeredInputs || choiceSignature != offeredSignature)
            {
                offeredInputs = selectable;
                offeredSignature = choiceSignature;
                input.clear (juce::dontSendNotification);

                for (auto hardwareInput : selectable)
                    input.addItem (hardwareInput == 0
                                       ? juce::String ("None")
                                       : InputsTracksPanel::inputChoiceLabel (model, hardwareInput,
                                                                              false),
                                   hardwareInput + 1);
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

            // 20 Hz reader: paint only when a VISIBLE value changed (review P0 #5).
            const auto signature = currentName + "|" + juce::String (track.inputHardware)
                                       + "|" + juce::String (track.volumeDb, 2)
                                       + "|" + juce::String (track.pan, 2)
                                       + "|" + juce::String ((int) track.armed)
                                       + "|" + juce::String ((int) isDupe)
                                       + "|" + gains.getText()
                                       + "|" + juce::String (lastSuggest, 1)
                                       + "|" + juce::String ((int) applySuggest.isVisible());

            if (signature != lastSignature)
            {
                lastSignature = signature;
                repaint();
            }
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (6, 4);

            // Top line: name / input / new / arm / dupe / pan / volume.
            auto top = area.removeFromTop (20);

            indexLabel.setBounds (top.removeFromLeft (44));
            top.removeFromLeft (4);
            nameLabel.setBounds (top.removeFromLeft (110));
            nameEditor.setBounds (nameLabel.getBounds());
            top.removeFromLeft (4);
            input.setBounds (top.removeFromLeft (172));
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
        int index = 0;                ///< CURRENT model track index (refreshed in update)
        juce::Label indexLabel;       ///< `TRK N`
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
        juce::String offeredSignature;
        /** Last rendered state (see `update`): `repaint()` only when it changed. */
        juce::String lastSignature;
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
        addInputButton.setTooltip ("Enable a device input in this session (pick the channel)");
        addInputButton.onClick = [this] { showAddInputMenu(); };
        inputsContent.addAndMakeVisible (addInputButton);

        addTrackButton.setTooltip ("Create a track for a picked device input");
        addTrackButton.onClick = [this] { showAddTrackMenu(); };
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
    bool InputsTracksPanel::applyModel (const InputTrackModel& model)
    {
        if (rebuilding)
            return true;

        session.setInputTrackModel (model);

        // Item 5: a deferred/refused apply (mid-take) must be visible, not swallowed.
        bool applied = session.applyInputTrackModelToEngine();

        if (! applied && session.getLastError().isNotEmpty())
            report (session.getLastError(), true);

        // Discrete action end: exactly ONE session write here (the model setter itself
        // no longer saves — `setInputTrackModel` runs per slider step).
        session.save();
        refreshStructure();
        return applied;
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

        report ("IN " + juce::String (hardwareInput).paddedLeft ('0', 2)
                    + (shouldEnable ? " enabled." : " disabled."),
                false);

        if (! shouldEnable && disarmed > 0)
            report ("IN " + juce::String (hardwareInput).paddedLeft ('0', 2)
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
            report ("The role of IN " + juce::String (hardwareInput).paddedLeft ('0', 2)
                        + " could not be set.", true);
            refreshStructure();
            return;
        }

        // Persists, applies to the engine and rebuilds the rows (the label shows the
        // stored value); future `audiofiles/NN_<role>.wav` names follow it.
        applyModel (model);

        report ("IN " + juce::String (hardwareInput).paddedLeft ('0', 2) + " role: "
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
                        : "The name of TRK " + juce::String (trackIndex) + " could not be set.",
                    true);
            refreshStructure();     // put the old label back
            return;
        }

        // D7: ONE honest message. Mid-take the name is STORED and the engine label follows
        // after the pass; the panel no longer prints "renamed" next to the generic
        // "cannot change inputs/arm while a take is recording" notice.
        report ("TRK " + juce::String (trackIndex) + " name: " + checked.value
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

        report ("IN " + juce::String (hardwareInput).paddedLeft ('0', 2)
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
        const auto label = "IN " + juce::String (hardwareInput).paddedLeft ('0', 2);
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

    void InputsTracksPanel::onInputMon (int hardwareInput, bool shouldMonitor)
    {
        const routing::Source source { routing::SourceKind::Input, hardwareInput };
        const auto label = "IN " + juce::String (hardwareInput).paddedLeft ('0', 2);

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
            report ("Could not remove IN " + juce::String (hardwareInput).paddedLeft ('0', 2) + ".", true);
            return;
        }

        refreshStructure();
        report ("IN " + juce::String (hardwareInput).paddedLeft ('0', 2) + " removed (its tracks are now None).",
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
        hardwareInput = juce::jmax (0, hardwareInput);

        auto model = session.getInputTrackModel();

        // `Input ▾` lists every device channel, so a pick may name an input this
        // session has never had: enable it as part of the same edit BEFORE binding
        // the track (otherwise `setTrackInput` refuses a missing/disabled row).
        if (hardwareInput > 0 && model.ensureInputEnabled (hardwareInput) == nullptr)
        {
            report ("IN " + juce::String (hardwareInput).paddedLeft ('0', 2)
                        + " is not on this device.",
                    true);
            return;
        }

        model.setTrackInput (trackIndex, hardwareInput);
        applyModel (model);
    }

    void InputsTracksPanel::onTrackVolume (int trackIndex, float db)
    {
        // Live model only — no disk write per drag step (review P0 #5): the row saves
        // once on mouse-up through `onTrackModelEditEnd`.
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

    void InputsTracksPanel::onTrackModelEditEnd()
    {
        // The mouse-up of a volume/pan drag: exactly ONE session write for the whole
        // drag (the model was already updated live by the value-change callbacks).
        session.save();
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

        // A REFUSED arm (the channel is outside the current device, or no input
        // device is open yet) is rolled back by the session and explained in
        // `lastError`: `applyModel` reports it and rebuilds the rows, so the chip
        // shows the state that really records instead of the click (bug B). Stop
        // here — the duplicate check below reads the model we just handed over.
        if (! applyModel (model))
            return;

        if (shouldArm && model.isDuplicateArmedInput (hardwareInput))
            report ("TRK " + juce::String (trackIndex)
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
        report ("TRK " + juce::String (created) + " created from IN "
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

    std::vector<int> InputsTracksPanel::channelChoices() const
    {
        const auto& model = session.getInputTrackModel();

        // A concert session's inputs come from the plan (cm channel rails) and are
        // read-only: offer exactly the planned rows, never a channel the plan does
        // not carry (R2-A1..A3e stays bit-identical).
        if (session.isConcertRecordingSession())
        {
            std::vector<int> planned;

            for (auto& source : model.getInputs())
                planned.push_back (source.hardwareInput);

            return planned;
        }

        // The owner's rule: the chooser lists the DEVICE's physical inputs (XR18: 18),
        // not just the ones this session happened to enable. No device open (a stale
        // or headless setup) falls back to the channels the model already knows.
        int channels = session.getNumInputChannels();

        if (channels <= 0)
            for (auto& source : model.getInputs())
                channels = juce::jmax (channels, source.hardwareInput);

        std::vector<int> choices;

        for (int hardwareInput = 1; hardwareInput <= juce::jlimit (0, 32, channels); ++hardwareInput)
            choices.push_back (hardwareInput);

        return choices;
    }

    std::vector<int> InputsTracksPanel::selectableInputsForTrack (int trackIndex) const
    {
        const auto& model = session.getInputTrackModel();

        if (session.isConcertRecordingSession())
        {
            std::vector<int> selectable { 0 };

            for (auto& source : model.getInputs())
                selectable.push_back (source.hardwareInput);

            return selectable;
        }

        return model.selectableInputsForTrack (trackIndex, session.getNumInputChannels());
    }

    juce::String InputsTracksPanel::inputChoiceLabel (const InputTrackModel& model,
                                                    int hardwareInput, bool forMenu)
    {
        juce::String text ("IN " + juce::String (hardwareInput).paddedLeft ('0', 2));

        if (const auto* source = model.findInput (hardwareInput))
        {
            if (source->role.isNotEmpty())
                text << "  " << source->role;

            if (! source->enabled)
                text << " (off)";
        }
        else
        {
            text << "  (new)";
        }

        const auto usedBy = model.tracksUsingInputLabel (hardwareInput);

        if (usedBy.isNotEmpty())
            text << (forMenu ? "  - used by " : "  - ") << usedBy;

        return text;
    }

    void InputsTracksPanel::showAddTrackMenu()
    {
        auto model = session.getInputTrackModel();
        const auto choices = channelChoices();

        juce::PopupMenu menu;
        // A playback/dead track is still a valid state (the pre-picker "+" created one
        // when nothing was enabled) — keep it reachable without a device.
        menu.addItem (1, "None (no input)");

        if (! choices.empty())
            menu.addSeparator();

        for (auto hardwareInput : choices)
        {
            const auto* source = model.findInput (hardwareInput);
            const bool inSession = source != nullptr && source->enabled;

            // Occupied inputs stay SELECTABLE on purpose: duplicate takes (two tracks
            // on one input) are a supported owner flow — the label just says who is
            // already there.
            menu.addItem (hardwareInput + 1,
                          inputChoiceLabel (model, hardwareInput, true),
                          true, inSession);
        }

        juce::Component::SafePointer<InputsTracksPanel> safe (this);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&addTrackButton),
                            [safe] (int result)
                            {
                                if (auto* self = safe.getComponent();
                                    self != nullptr && result > 0)
                                    self->addTrackForInput (result - 1);
                            });
    }

    void InputsTracksPanel::showAddInputMenu()
    {
        auto model = session.getInputTrackModel();
        const auto choices = channelChoices();

        if (choices.empty())
        {
            report ("No device inputs: connect the interface first.", true);
            return;
        }

        juce::PopupMenu menu;

        for (auto hardwareInput : choices)
        {
            const auto* source = model.findInput (hardwareInput);
            const bool inSession = source != nullptr && source->enabled;

            // Already enabled rows stay listed (ticked) and are not re-added; the
            // click just reports the state.
            menu.addItem (hardwareInput,
                          inputChoiceLabel (model, hardwareInput, true),
                          true, inSession);
        }

        juce::Component::SafePointer<InputsTracksPanel> safe (this);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&addInputButton),
                            [safe] (int result)
                            {
                                if (auto* self = safe.getComponent();
                                    self != nullptr && result > 0)
                                    self->enableInputChannel (result);
                            });
    }

    bool InputsTracksPanel::enableInputChannel (int hardwareInput)
    {
        if (hardwareInput <= 0)
            return false;

        auto model = session.getInputTrackModel();

        if (const auto* existing = model.findInput (hardwareInput);
            existing != nullptr && existing->enabled)
        {
            report ("IN " + juce::String (hardwareInput).paddedLeft ('0', 2)
                        + " is already enabled.",
                    false);
            return true;
        }

        if (model.ensureInputEnabled (hardwareInput) == nullptr)
            return false;

        applyModel (model);
        report ("IN " + juce::String (hardwareInput).paddedLeft ('0', 2) + " enabled.", false);
        return true;
    }

    int InputsTracksPanel::addTrackForInput (int hardwareInput)
    {
        hardwareInput = juce::jmax (0, hardwareInput);

        auto model = session.getInputTrackModel();

        // Picking a channel the session never touched enables its input in the SAME
        // model edit, so the track is bound to exactly the picked channel (`None`
        // tracks excepted: 0 needs no input row).
        if (hardwareInput > 0 && model.ensureInputEnabled (hardwareInput) == nullptr)
        {
            report ("IN " + juce::String (hardwareInput).paddedLeft ('0', 2)
                        + " is not on this device.",
                    true);
            return -1;
        }

        const int index = model.addTrack (hardwareInput);

        if (index <= 0)
        {
            report ("That input does not exist.", true);
            return -1;
        }

        applyModel (model);
        report ("TRK " + juce::String (index) + " created"
                    + (hardwareInput > 0
                           ? " from IN " + juce::String (hardwareInput).paddedLeft ('0', 2)
                           : " (no input)"),
                false);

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
            row->update (track, selectableInputsForTrack (track.index), model);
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

        juce::String text ("IN / TRK");

        if (session.isConcertRecordingSession())
            text << "  |  concert";

        // Explicit identity: `IN` counts the physical device channels, `TRK` the model
        // tracks (the old "inputs/tracks" wording read like two kinds of the same list).
        text << "  |  IN " << (int) model.enabledInputs().size() << "/"
             << (int) model.getInputs().size();
        text << "  |  TRK " << (int) model.getTracks().size();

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

        // A structural change that did NOT go through the panel (session opened/closed,
        // an external model setter) must not leave empty shells: the old loop just
        // skipped rows past the model, keeping stale row components on screen
        // (review P0 #1). Rebuild once — the rows then carry the current indices.
        //
        // Compare the hardware LIST, not just its size (review M4): a model change that
        // swaps the channel set but keeps the row count would otherwise keep rows whose
        // clicks target the OLD `hw`.
        bool structureChanged = inputRows.size() != model.getInputs().size()
                                || trackRows.size() != model.getTracks().size();

        if (! structureChanged)
            for (size_t i = 0; i < inputRows.size(); ++i)
                if (inputRows[i]->getHardwareInput() != model.getInputs()[i].hardwareInput)
                {
                    structureChanged = true;
                    break;
                }

        if (! rebuilding && structureChanged)
        {
            refreshStructure();
            return;
        }

        // Only rows inside a viewport's visible area are REFRESHED (review P0 #5):
        // a 20 Hz widget-state sync over off-screen rows is wasted work. The METER is
        // fed for EVERY row (see below) — skipping it made the meter of a row that
        // happened to sit below the fold dead (owner report 2026-12-12: "the VU does
        // not work while the signal is in the channel"), and left a stale bar behind
        // when a row scrolled out. One atomic peek per row is cheap; the repaint of an
        // off-screen meter is clipped away anyway.
        const auto inputsViewArea = inputsViewport.getViewArea();
        const auto tracksViewArea = tracksViewport.getViewArea();

        const auto rowIsVisible = [] (const juce::Rectangle<int>& viewArea,
                                      const juce::Component& row)
        {
            return viewArea.isEmpty() || row.getBounds().intersects (viewArea);
        };

        int row = 0;

        for (auto& source : model.getInputs())
        {
            if (row < (int) inputRows.size())
            {
                auto& inputRow = *inputRows[(size_t) row];

                if (rowIsVisible (inputsViewArea, inputRow))
                    inputRow.update (source, session.getRoutingModel(), model);

                // The level is read for EVERY row, visible or not: the meter must be
                // correct the instant the row is scrolled into view (and a row that is
                // hidden right now must not keep a frozen bar).
                const auto reading = session.peekInputMeter (source.hardwareInput - 1);
                const auto db = juce::Decibels::gainToDecibels (reading.peak, -100.0f);
                inputRow.setMeter (db);
            }

            ++row;
        }

        int trackRow = 0;

        for (auto& track : model.getTracks())
        {
            if (trackRow < (int) trackRows.size())
            {
                auto& rowComponent = *trackRows[(size_t) trackRow];

                if (rowIsVisible (tracksViewArea, rowComponent))
                    rowComponent.update (track, selectableInputsForTrack (track.index), model);
            }

            ++trackRow;
        }

        updateHeader();
    }

    void InputsTracksPanel::paint (juce::Graphics& g)
    {
        g.setColour (brand::bgWindow);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 4.0f);
    }

#if RRS_STUDIO_TEST_HOOKS
    int InputsTracksPanel::inputRowHardwareForTest (int index) const
    {
        if (! juce::isPositiveAndBelow (index, (int) inputRows.size()))
            return -1;

        return inputRows[(size_t) index]->getHardwareInput();
    }

    float InputsTracksPanel::inputRowMeterDbForTest (int index) const
    {
        if (! juce::isPositiveAndBelow (index, (int) inputRows.size()))
            return -100.0f;

        return inputRows[(size_t) index]->getMeterDbForTest();
    }

    int InputsTracksPanel::inputRowMeterCallsForTest (int index) const
    {
        if (! juce::isPositiveAndBelow (index, (int) inputRows.size()))
            return 0;

        return inputRows[(size_t) index]->getMeterCallsForTest();
    }

    int InputsTracksPanel::inputRowMeterShownCallsForTest (int index) const
    {
        if (! juce::isPositiveAndBelow (index, (int) inputRows.size()))
            return 0;

        return inputRows[(size_t) index]->getMeterShownCallsForTest();
    }
#endif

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
