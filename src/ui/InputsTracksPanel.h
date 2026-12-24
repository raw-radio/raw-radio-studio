// raw-radio-studio — Inputs / Tracks panels (Epic 9, stage R2b-1).
//
// Two independent lists, both driven by `Session::getInputTrackModel()`:
//
//   INPUTS — every ENABLED device channel: number, role, meter (from the shared
//            per-channel `InputLevels`), arm, enable toggle, and (R4b / S1) the
//            routing lists of FR-RTM-10 on a second line: `Rec` (IN -> REC), the
//            read-only physical `IN NN` and `Mon` + level (IN -> MON). The input/
//            track link is chosen on the TRACK row (`Input ▾`) — one relation, one
//            selector.
//   TRACKS — every model track: name, input selector (None + EVERY physical device
//            channel, occupied ones marked), volume, pan, arm.
//
// R2b-2: the model drives the engine. `Record` applies it (`Session::record`),
// starts at the CURSOR into a NEW uniquely named take, and the panel offers
// "New track from this input" plus the monitor mode / monitor gate. Meter drawing
// is shared with the mixer (`peekTrackMeter` for tracks, `peekInputMeter` for
// inputs) — no separate metering path.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

#include "studio/InputTrackLayout.h"
#include "studio/InputTrackModel.h"
#include "studio/RoutingModel.h"
#include "ui/UiText.h"

namespace rrs
{
    class Session;

    class InputsTracksPanel final : public juce::Component,
                                    private juce::Timer
    {
    public:
        explicit InputsTracksPanel (Session&);
        ~InputsTracksPanel() override;

        /** Rebuilds both lists from the session model (call on session changes). */
        void refreshStructure();

        /** Manual collapse (the header chevron): collapsed shows only the compact
            header strip (`collapsedHeight`) and gives the arrangement the space back. */
        void setCollapsed (bool shouldBeCollapsed);
        bool isCollapsed() const noexcept { return collapsed; }

        /** Fired when the user toggles the collapse from the header chevron. */
        std::function<void (bool collapsed)> onCollapsedChanged;

        /** Surfaces a model validation problem or an informational notice
            (MainComponent -> status line). `isError` picks the colour. */
        void setNoticeCallback (std::function<void (const juce::String&, bool isError)> callback);

        // Row callbacks (the nested row classes are members of this class).
        void onInputEnabled (int hardwareInput, bool shouldEnable);
        void onInputArmed (int hardwareInput, bool shouldArm);
        void onInputTrim (int hardwareInput, float db, bool persist = true);
        /** Inline renaming (click the role label / the track name): the editor commits on
            Enter, cancels on Esc and on focus loss. Roles are cm data, so they are
            sanitised and de-duplicated like the record dialog; a concert session's roles
            come from the plan and are read-only. */
        bool isInputRoleEditable() const;
        void reportRoleLocked();
        void commitInputRole (int hardwareInput, const juce::String& raw);
        /** Renames a MODEL track (the UI label + future take file names only). */
        void commitTrackName (int trackIndex, const juce::String& raw);

        /** R4b / S1 lists (FR-RTM-10): `Rec` — assign this input its record channel
            (IN -> REC, post-trim). Off DISABLES the cell (it keeps its place and level),
            so switching it back on is not a duplicate. */
        void onInputRec (int hardwareInput, bool shouldRecord);
        /** The input row shows its PHYSICAL channel read-only. The input/track link is
            chosen on the TRACK row (`Input ▾`) — the old `-> Track` combo here was the
            same relation with a second selector (owner 2026-12-12). */
        /** `Mon`: put/remove this input in the MON bus. Never turns monitoring ON
            (FR-RTM-13) — that stays the Monitor button. */
        void onInputMon (int hardwareInput, bool shouldMonitor);
        /** MON level for this input. `persist` only on mouse-up / a final action: a
            drag edits the live model and writes the session ONCE at the end. */
        void onInputMonitorLevel (int hardwareInput, float db, bool persist);
        /** The mouse-up of a level drag: the row's single session write. */
        void onInputMonitorDragEnd (int hardwareInput, float db);
        /** Remove an input from the list entirely (old experiments otherwise keep
            inputs 1/2/13 enabled forever). Bound tracks become None. */
        void onInputRemove (int hardwareInput);
        /** Removes every input that is not bound to a track and not armed. */
        void onRemoveUnusedInputs();
        void onTrackInput (int trackIndex, int hardwareInput);
        void onTrackVolume (int trackIndex, float db);
        void onTrackPan (int trackIndex, float pan);
        /** The mouse-up / discrete end of a volume or pan edit: the SINGLE session
            write for a drag (`setInputTrackModel` no longer saves per step). */
        void onTrackModelEditEnd();
        /** R4 gain staging: post-FX makeup (pre-fader) and "Apply suggested". */
        void onTrackMakeup (int trackIndex, float db);
        void onTrackArmed (int trackIndex, bool shouldArm);
        /** R2b-2 "New track from this input": same input, inserted right after. */
        void onNewTrackFromInput (int trackIndex);
        void onMonitorModeChanged (int modeIndex);
        void onMonitorGateChanged (bool shouldEnable);

        void paint (juce::Graphics&) override;
        void resized() override;

        /** "+ Track" / "+ Input": a popup of EVERY physical device channel
            (`IN 01 … IN N`, N = `Session::getNumInputChannels()`), each marked when a
            track already uses it (`used by TRK 2`). Picking a channel creates the
            track / enables the input; dismiss does nothing. A concert session's
            channels are fixed by the plan, so its menu offers only the planned ones.
            Both edit only the model (R2b-1). */
        int addTrackForInput (int hardwareInput);
        bool enableInputChannel (int hardwareInput);
        /** The channels the "+"/`Input ▾` menus offer NOW: the whole device, or the
            planned rows in a concert session. */
        std::vector<int> channelChoices() const;
        /** `Input ▾` list for one track: None + the offered channels. */
        std::vector<int> selectableInputsForTrack (int trackIndex) const;

#if RRS_STUDIO_TEST_HOOKS
        /** Test-only: the `Input ▾` items the panel builds for `trackIndex` (the
            same vector `channelChoices` feeds the menu). */
        std::vector<int> trackInputChoicesForTest (int trackIndex) const
        {
            return selectableInputsForTrack (trackIndex);
        }
        /** Test-only: the physical channels "+ Track" / "+ Input" list NOW. */
        std::vector<int> channelChoicesForTest() const { return channelChoices(); }
        /** Test-only: run the 20 Hz pass once (the meter path is otherwise driven
            only by the plugin-free `juce::Timer`). */
        void tickForTest() { timerCallback(); }
        int inputRowCountForTest() const { return (int) inputRows.size(); }
        /** The hardware channel row `index` renders NOW (-1 when out of range). */
        int inputRowHardwareForTest (int index) const;
        /** Peak dB the row's meter currently holds (-100 = never updated). */
        float inputRowMeterDbForTest (int index) const;
        /** How many 20 Hz passes REACHED the row's `setMeter` (i.e. passed the
            viewport filter and the model match). */
        int inputRowMeterCallsForTest (int index) const;
        /** How many of those passed the `isShowing()` gate (0 in a headless test —
            the gate is what makes a hidden panel cost nothing). */
        int inputRowMeterShownCallsForTest (int index) const;
        /** Test-only: let `setMeter` run for a panel that is not on the desktop, so
            a snapshot test can prove the bar is DRAWN at the level it holds. */
        void setMetersForcedForTest (bool shouldForce) { metersForcedForTest = shouldForce; }
        /** Test-only: are the two list viewports currently visible (collapsed hides them)? */
        juce::String headerTextForTest() const { return header.getText(); }

        bool contentVisibleForTest() const
        {
            return inputsViewport.isVisible() && tracksViewport.isVisible();
        }
        /** Test-only: the header chevron's click action. */
        void toggleCollapsedForTest() { toggleCollapsed(); }
#endif

        static constexpr int preferredHeight = 280;
        static constexpr int collapsedHeight = rrs::inputpanel::collapsedPanelHeight;

    private:
        class InputRow;
        class TrackRow;
        class CollapseButton;

        void timerCallback() override;      // 20 Hz: meters + row state
        /** Map a 1-based MODEL track index to the 0-based ENGINE track index via
            Session identity mapping; cached (rebuilt when the model/engine track
            counts change, and on refreshStructure). -1 when out of range. */
        int engineIndexForModel (int modelIndex);
        std::vector<int> modelToEngineCache;
        int modelToEngineCount = -1;
        bool applyModel (const InputTrackModel&);   // persists through the session; false when the apply was refused
        /** `IN 09  kick  — used by TRK 2` (menu) / `IN 09 kick · TRK 2` (combo). */
        static juce::String inputChoiceLabel (const InputTrackModel& model, int hardwareInput,
                                              bool forMenu);
        void showAddTrackMenu();
        void showAddInputMenu();
        void rebuildRows();
        void updateHeader();
        void updateCollapseButton();
        void applyCollapsedVisibility();
        void toggleCollapsed();
        void report (const juce::String& message, bool isError = false);

        Session& session;
        bool collapsed = false;
        juce::Label header;
        juce::Label inputsTitle, tracksTitle;
        juce::TextButton addInputButton { tr (TextKey::Inputs_PlusInput) };
        juce::TextButton addTrackButton { tr (TextKey::Inputs_PlusTrack) };
        juce::TextButton removeUnusedButton { tr (TextKey::Inputs_RemoveUnusedButton) };
        juce::Label monitorLabel;
        juce::ComboBox monitorMode;
        juce::ToggleButton monitorGate { tr (TextKey::Inputs_GateToggle) };
        juce::TextButton rebuildButton { tr (TextKey::Inputs_RebuildButton) };
        std::unique_ptr<CollapseButton> collapseButton;
        juce::Viewport inputsViewport, tracksViewport;
        juce::Component inputsContent, tracksContent;
        std::vector<std::unique_ptr<InputRow>> inputRows;
        std::vector<std::unique_ptr<TrackRow>> trackRows;

        bool rebuilding = false;
        std::function<void (const juce::String&, bool isError)> onNotice;

#if RRS_STUDIO_TEST_HOOKS
        /** See `setMetersForcedForTest`: makes `InputRow::setMeter` skip its
            `isShowing()` guard (a headless panel is never on the desktop). */
        bool metersForcedForTest = false;
#endif

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InputsTracksPanel)
    };
}
