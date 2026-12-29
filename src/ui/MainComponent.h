// raw-radio-studio — main window content (Epic 1).
//
// Minimal tracking-first UI per STUDIO_SPEC §6.4:
//   * audio-device / input panel,
//   * transport bar (arm, record, play, stop),
//   * input level meter (peak + RMS),
//   * single stereo track lane,
//   * session (new/open/save/save-as), WAV export, settings, About.

#pragma once

#include <JuceHeader.h>

#include <array>
#include <functional>
#include <map>
#include <memory>

#include "studio/AudioEngine.h"
#include "studio/LastDirectoryStore.h"
#include "studio/PluginHost.h"
#include "studio/Session.h"
#include "studio/StemsExport.h"
#include "studio/WavExport.h"

#include "ui/RuntimeDiagnostics.h"
#include "ui/StatusLinePolicy.h"
#include "ui/UiText.h"
#include "ui/BrandButton.h"
#include "ui/ClipWaveform.h"
#include "ui/DevicePanel.h"
#include "ui/InputMeter.h"
#include "ui/LiveTakeThumbnails.h"
#include "ui/MeterBallistics.h"
#include "ui/MixerPanel.h"
#include "ui/ReferenceAbPanel.h"
#include "ui/PianoRollPanel.h"
#include "ui/InputsTracksPanel.h"
#include "ui/EditActionLock.h"
#include "studio/RegionSceneController.h"
#include "ui/FxPanel.h"
#include "ui/FxWindowModel.h"
#include "ui/MarkerLayout.h"
#include "ui/MarkerListPanel.h"
#include "ui/OverlayWindowGeometry.h"
#include "ui/MeterPanel.h"
#include "ui/CompactMeters.h"
#include "ui/PluginBrowser.h"
#include "ui/RoutingPanel.h"
#include "ui/SidebarPanel.h"
#include "ui/TimeGridSnap.h"
#include "ui/Timeline.h"
#include "ui/AutomationFxPicker.h"
#include "ui/AutomationLaneLayout.h"
#include "ui/AutomationLaneModel.h"
#include "ui/AutomationSnap.h"
#include "ui/TimelineViewState.h"
#include "ui/TimelineWindowTracker.h"
#include "ui/TrackLaneLayout.h"

#include <vector>

namespace rrs
{
    class MainComponent final : public juce::Component,
                                public juce::TooltipClient,
                                private juce::ChangeListener,
                                private juce::ScrollBar::Listener,
                                private juce::Timer
    {
    public:
        MainComponent();
        ~MainComponent() override;

        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        /** P2-1d: tooltip for the painted automation-lane controls/curve band. */
        juce::String getTooltip() override;
        /** D6: trackpad pinch zooms the time axis at the pointer, same `zoomAt` as
            Cmd+wheel (works over the lanes AND the ruler). */
        void mouseMagnify (const juce::MouseEvent&, float scaleFactor) override;
        bool keyPressed (const juce::KeyPress&) override;
        bool keyStateChanged (bool isKeyDown) override;
        void modifierKeysChanged (const juce::ModifierKeys& modifiers) override;

        /** Hover cursor feedback over the arrangement: resize cursors on a clip's
            trim edges and corner-resize cursors on its fade handles, so the
            editable zones are discoverable before the click. */
        juce::MouseCursor getMouseCursor() override;

        /** Quit request from the window close button or Cmd+Q. Runs the same
            unsaved-changes guard as New/Open/Close: nothing to lose quits
            immediately, otherwise a Save/Discard/Cancel prompt is shown and the
            app quits only on Save (after a successful write) or Discard. Re-entrant
            calls while the prompt is open are ignored (no double prompts). */
        void requestQuit();

    private:
        void changeListenerCallback (juce::ChangeBroadcaster*) override;
        void scrollBarMoved (juce::ScrollBar*, double newRangeStart) override;
        void timerCallback() override;

        void buildTransportUi();
        void refreshTransportUi();
        void showStatus (const juce::String&, bool isError = false);
        /** Status line in the warning colour (e.g. read-only concert import
            notes: "studio state is written next to the recording"). Not an
            error. */
        void showWarning (const juce::String&);

        void newSession();
        void openSession();
        /** Epic 9 (FR-CM-1…4): opens a concert-master project / recording session
            read-only and builds the studio session from it. Writes only into
            `<session>/studio/`. */
        void openConcertSession();
        /** Epic 9 (R2-A1/A3): records a new concert-master recording session — one
            mono 24-bit/48 kHz WAV per channel named `NN_<role>.wav`, plus
            `record.json` + `journal.jsonl` next to it, so the result opens in
            `cm-record`/`cm import` without conversion. The dialog (destination,
            name/slug, roles/preset, optional duration limit, `NN_<role>.wav`
            preview, disk preflight) runs first; nothing starts until the user
            confirms. */
        void recordConcertSession();
        /** Transport Record (button + R hotkey): start/stop the take, or ask before
            replacing a finalized concert take (retake). */
        void requestRecord();
        /** Starts (or prepares, for `openOnly`) a concert take once the device has
            settled — the shared polling path used after Record/Open and after a
            retake. */
        void startConcertTakeWhenReady (bool openOnly);
        /** Retake confirmed: rebuild the finalized concert session in the same folder
            and roll a fresh take through `startConcertTakeWhenReady`. */
        void retakeConcertTake();
        /** The "Concert" button dropdown: open an existing session or record a
            new one. */
        void showConcertMenu();
        void closeSession();
        void saveSession();
        void saveSessionAs();
        void importAudioFile();
        void exportSession();
        /** P3-3 (A5): mix.json Save/Load through MixRecipe v3 + MixRecipeApply. */
        void showMixFileMenu();
        void saveMixFile();
        void loadMixFile();
        void exportRegion();
        void exportStems();
        void exportStemsTo (const std::vector<int>& selectedTracks);
        /** P4-4 (FR-MM-10 / FR-MST-2): opens the modal per-session mastering
            settings dialog (disabled while an export/A-B measurement owns the Edit). */
        void openMasteringSettings();
        /** Opens the modal per-session export settings dialog (MP3 companion
            toggle + ID3 tags). */
        void openExportSettings();
        /** R4-4: progress dialog for the running stems batch (Cancel -> handle). */
        std::unique_ptr<juce::AlertWindow> stemsProgressWindow;
        double stemsProgressValue = 0.0;
        double lastTimelineDebugMs = 0.0;
        double lastTimelineDebugLength = -1.0;
        void showAbout();
        void showSettings();

        // --- Epic 5 (MIDI) ---
        /** Opens the piano roll on the selected MIDI clip, or the first MIDI clip
            of the selected/first MIDI track; creates a clip (and a MIDI track if
            needed) when there is none. */
        void openPianoRoll();
        /** Re-populates the MIDI input device combo from the Session. */
        void refreshMidiInputs();
        /** Track the Arm button operates on: the selected track when it is an
            input or MIDI track, otherwise the first input track (Epic 1
            single-track flow), then the first MIDI track, finally track 0. This
            keeps Arm from erroring when a playback-only backing track is
            selected. */
        int armTargetTrack() const;

        /** Starts an offline WAV render of `range` to `file` and manages the
            busy/metronome state shared by full-session and region export
            (FR-EXP-1/2). Caller must have checked the edit exists and is not
            already rendering. */
        /** Writes the active region's pending edits into its mix scene ("Scenes follow
            regions" mode). Called before every save/close/export so a render never
            starts (and a project never closes) with an unsaved scene edit. */
        void flushRegionScenes();

        void beginWavExport (const juce::File& file, WavExport::RenderRange range,
                             const juce::String& statusText,
                             WavExport::Mastering mastering,
                             Mp3ExportOptions mp3 = {},
                             const juce::String& warningText = {});

        /** P4-2 (FR-MST-4): shared completion/cancel cleanup for one WAV export.
            `requestId` guards against a late queued completion after a cancel
            already finished the export (no double restore, no error toast after
            a cancel). `cancelled` shows the friendly "Export cancelled" status
            instead of success/failure. */
        void finishWavExport (int requestId, bool cancelled, bool success,
                              const juce::File& result, const juce::String& error);

        /** Shows `panel` centred (hiding the other overlay first) or hides it
            when already visible. */
        void toggleOverlay (juce::Component& panel);

        /** Shared unsaved-changes guard for New/Open/Close/Quit. Runs `onProceed`
            immediately when there is nothing to lose, otherwise shows a
            Save/Discard/Cancel prompt. A failed Save keeps the session (and does
            not run `onProceed`); Discard and a successful Save proceed; Cancel
            does nothing. `onCancel` (optional) runs whenever the operation is
            aborted — the Cancel button *or* a failed Save — so a caller such as
            the quit path can release a re-entrancy guard. */
        void confirmUnsavedChanges (const juce::String& title, std::function<void()> onProceed,
                                    std::function<void()> onCancel = {});

        explicit MainComponent (LanguageSetting startupLanguage);
        void loadSettings();
        void saveSettings();

        /** Reads the persisted arrangement-UX UI state from the settings file and
            applies it to the sidebar, the mixer and the lane-height preset
            (Epic 8 phase 1a). */
        void applyLoadedUiState();
        /** Writes the current sidebar/mixer/preset UI state to the settings file. */
        void persistUiState();

        /** Clamps/hides the lane scrollbar to the current content and viewport. */
        void updateLaneScrollBar();
        /** Sets the global lane-height preset (0 compact / 1 normal / 2 large),
            resets the scroll, re-lays the lanes and persists the choice. */
        void setTrackHeightPreset (int preset);
        /** Opens the compact lane-height dropdown from the edit row (owner R-B). */
        /** JIT: recomputes the arrangement's timeline window (see
            `ui/TimelineWindowTracker.h`) and stores it as THIS frame's/event's snapshot —
            painting, the ruler and every hit-test use `timelineWindow`. */
        void refreshTimelineWindow();

        /** The timeline window for the current frame/event (see `refreshTimelineWindow`). */
        const rrs::timeline_view::Window& currentTimelineWindow() const noexcept
        {
            return timelineWindow;
        }

        void showHeightPresetMenu();

        /** WV-2: the clip-waveform view menu (scale linear/dB, normalise on/off). */
        void showWaveformMenu();
        void setWaveformScale (clipwave::WaveformScale);
        void setWaveformNormalise (bool);
        /** Summary line for the sidebar «Channels» section. */
        juce::String channelsSummaryText() const;
        /** Multi-line body for the sidebar «Status» section. */
        juce::String statusText() const;

        // --- Epic 8 phase 2 (clip waveforms) ---
        /** Draws a clip's dimmed background, centre line and waveform (plus the
            live-recording border/edge), replacing the old solid accent fill.
            `startSeconds`/`endSeconds` are the SAME bounds used for the on-screen
            rectangle (so the wave follows a drag preview). */
        void drawClip (juce::Graphics&, juce::Rectangle<int> clipRect,
                       const Session::ClipInfo&, double startSeconds, double endSeconds,
                       bool selected, bool live, const rrs::timeline_view::Window& window);
        /** The SmartThumbnail for an ordinary clip file, created once and cached
            (message thread only — SmartThumbnail is not thread-safe). Called OFF
            the paint path (session change); paint() only looks the thumbnail up. */
        tracktion::SmartThumbnail* ensureClipThumbnail (const juce::File&);
        /** Look-up-only (no creation) used by paint(): returns the cached
            thumbnail and marks it as recently used, or nullptr. */
        tracktion::SmartThumbnail* findClipThumbnail (const juce::File&);
        /** Pre-creates thumbnails for every clip in the session (off the paint
            path), so paint() only ever looks them up. */
        void preloadClipThumbnails();
        /** Drops cached thumbnails for files no longer referenced by any clip and
            evicts the least-recently-used entries over the cap (throttled). */
        void pruneClipThumbnails();

        // --- Epic 8 phase 1b (in-lane controls) ---
        /** The metering pump: OWNER of the engine's read-and-clear level meters.
            Runs every ~30 Hz tick (independent of the mixer's visibility /
            collapsed state) and publishes per-track + master readings for the
            mixer strips and the lane mini-meters (which peek them). */
        void pumpMeters (double dtSeconds);
        /** Draws one lane's control band (arm / mute / solo / input / meter). */
        void drawLaneControls (juce::Graphics&, juce::Rectangle<int> lane, bool isInput,
                               bool inputAvailable, bool armEnabled, bool armed, bool recording,
                               bool muted, bool soloed, int meterIndex);
        void drawMiniMeter (juce::Graphics&, juce::Rectangle<int>, int meterIndex);
        /** The control under `p` for lane `trackIndex` (none when `p` is in the
            clip zone / outside the gutter). */
        track_lane::LaneControl laneControlAt (int trackIndex, juce::Point<int> p) const;
        /** Opens the per-track input-assignment popup (same menu as MixerPanel). */
        void showLaneInputMenu (int trackIndex);
        /** RT-9: opens the track context menu (Remove track + input assignment) for
            a right-click on the lane/gutter. */
        void showTrackContextMenu (int trackIndex);
        /** RT-9: removes `trackIndex` (any track, not just the last) with a guard
            against removing the track whose take is recording. Shared by the action
            button, the context menu and the Cmd/Ctrl+Delete hotkey. */
        void deleteTrackAt (int trackIndex);
        /** Applies a decoded Input-menu result (channel or layout) to `trackIndex`,
            surfacing an RT-6 refusal on the status line. */
        void applyInputMenuResult (int trackIndex, int result);
        /** Handles a gutter click (arm/mute/solo/input, or select-track on the
            empty band). */
        void handleLaneControl (int trackIndex, track_lane::LaneControl);
        /** Arms/disarms the track under the cursor (hotkey `A`). */
        void toggleHoveredTrackArm();

        void runStartupRecovery();
        void onSessionOpened();

        /** Lays out the action row for `area` (top-left anchor), wrapping to a
            second line when the window is too narrow. Records the group-divider
            rectangles for paint() and returns the total height consumed. */
        int layoutActionRow (juce::Rectangle<int> area);

        /** Recomputes the per-track lane rectangles inside `trackLaneArea`.
            One rect per engine audio track (up to the available height), in
            engine order, so lane clicks map straight onto track indices. */
        void rebuildTrackLaneRects();

        //==========================================================================
        // P2-1d: automation lane (FR-AUT-6) — cached state, pure geometry from
        // ui/AutomationLaneLayout.h, pure edits from ui/AutomationLaneModel.h.
        struct AutomationLaneCache
        {
            autolane::LaneState state;
            juce::Rectangle<int> rect;
            juce::Rectangle<int> curveBand;
            autolane::HeaderMetrics headerMetrics;   ///< measured off the paint path
            std::vector<Session::AutomationPoint> points;
            /** P2-2d: resolved plugin parameter target when the lane shows `fx`
                (empty/`fxActive=false` on the effective `Vol` fallback). */
            pluginparam::Target fxTarget;
            bool fxActive = false;
            bool fxConfigured = false;    ///< raw setting is fx (even on fallback)
            bool fxMasterPlugin = false;  ///< master + fxActive (mode disabled/WR none)
            /** P2-1d UX fix: current/static parameter level shown as the baseline
                of an EMPTY lane (the fader level / pan / plugin value) and used as
                the value magnet. Cached off the paint path. */
            float baseValue = 0.0f;
            bool hasBaseValue = false;
            juce::String baseReadout;
            int baseReadoutWidth = 0;
        };

        autolane::StackParams automationStackParams() const;
        /** Rebuilt from `rebuildTrackLaneRects`: caches rects/targets/points/modes
            from the Session (never called from paint). */
        void refreshAutomationLaneCaches();
        /** 30 Hz timer pump: refreshes points/recording/playhead of the open lanes
            while the transport plays / a write pass is active (paint reads the cache
            only — no Session reads or point-vector allocations in paint). */
        void refreshAutomationLiveState();
        void toggleAutomationLaneForTrack (int trackIndex);
        void toggleMasterAutomationLane();
        /** P2-2 review D7: the shared open-lane sequence (flag, selection/drag reset,
            FX picker close, optional track select, geometry/layout sync, persist,
            repaint). `refreshCaches` additionally marks/refreshes the lane caches
            before the sync (FX picker choose). */
        void showAutomationLane (bool master, int selectTrackIndex = -1,
                                 bool refreshCaches = false);
        /** P2-2 review D7: live recording state for one lane/cache pair. */
        bool laneRecordingNow (const AutomationLaneCache& cache, bool master) const;
        void closeAutomationLane (bool master);
        void revealAutomationLaneRow (bool master);
        void setAutomationParameter (bool master, autolane::LaneParam parameter);
        void setAutomationFxTarget (bool master, const pluginparam::Target& target);
        void openAutomationLaneForPluginParameter (bool master, int trackIndex,
                                                   const pluginparam::Target& target);
        bool isAutomationLaneOpenForPluginParameter (const pluginparam::Target& target) const;
        bool automationFxTargetEquals (const pluginparam::Target& a,
                                       const pluginparam::Target& b) const;
        void openFxPicker (bool master);
        void closeFxPicker();
        void layoutFxPicker();
        void rebuildFxPickerContent (bool master, const pluginparam::Target* selected);
        void chooseFxPickerTarget (const pluginparam::Target& target);
        juce::String formatAutomationReadout (bool master, float value);
        void setAutomationSnapGrid (autosnap::Grid grid);
        void showAutomationModeMenu (bool master);
        void showAutomationSnapMenu();
        void showAutomationContextMenu (bool master, juce::Point<int> position, int pointIndex,
                                        double clickTimeSeconds, float clickValue);
        Session::AutomationCurveTarget automationTargetFor (const AutomationLaneCache& lane) const;
        autolane::HeaderMetrics automationHeaderMetrics (const AutomationLaneCache& lane) const;
        autolane::HeaderLayout automationHeaderLayout (const AutomationLaneCache& lane) const;
        bool automationLaneHitTest (juce::Point<int> p, bool& master) const;
        /** Selected point index for the given lane, or -1. */
        int automationSelectedPointForLane (bool master) const noexcept;
        /** Shared curve-band hit-test (point -> Bezier handle -> empty) for the
            lane at `position` (hover, mouse-down, double-click, cursor, tooltip). */
        autolane::CurveBandHit automationCurveHitAt (const AutomationLaneCache& lane,
                                                     bool master,
                                                     juce::Point<int> position) const;
        AutomationLaneCache& automationLaneForMouse (bool master);
        const AutomationLaneCache& automationLaneForMouse (bool master) const;
        void handleAutomationLaneMouseDown (bool master, const juce::MouseEvent&);
        void handleAutomationLaneMouseDrag (const juce::MouseEvent&);
        void handleAutomationLaneMouseUp();
        void handleAutomationLaneDoubleClick (const juce::MouseEvent&);
        void cancelAutomationDrag();
        bool commitAutomationPointMove();
        bool commitAutomationShapeDrag();
        bool deleteSelectedAutomationPoint();
        void addAutomationPointAt (bool master, double rawTimeSeconds, float value,
                                   bool snapBypass = false, bool fine = false);
        void clearAutomationCurveFor (bool master);
        void setAutomationPointCurveLinear (bool master, int pointIndex);
        void showAutomationRecordingLockStatus();
        void clearAutomationSelection();
        void preserveTrackSelectionForAutomationLaneAfterUndo();
        void updateAutomationHover (juce::Point<int> position, bool altDown, bool shiftDown);
        void syncMixerAutomationLaneState();
        void paintAutomationLane (juce::Graphics&, const AutomationLaneCache&,
                                  const rrs::timeline_view::Window& window);

        //==========================================================================
        // Arrangement clip editing (Epic 4 — FR-ED-1/2/3/4/5/6)
        //
        // The arrangement draws clips as rectangles inside the lanes and turns
        // mouse drags into edit operations. A drag only previews (repaint); the
        // edit is committed on mouse-up as a single undoable Session call.
        enum class ClipDragMode { none, move, trimStart, trimEnd, fadeIn, fadeOut };

        /** Snap pull distance, in pixels, converted to seconds at the current
            zoom so the feel is constant on screen. Snap is bypassed by holding
            Alt during a drag (see mouseDrag). */
        static constexpr int snapThresholdPx = 6;

        void selectClip (int trackIndex, int clipIndex);
        /** Selects a track via its lane header, clearing any clip selection, so
            Remove track can target a track that currently has no clips (owner
            bug fix). `trackIndex` out of range clears the selection. */
        void selectTrack (int trackIndex);
        void openFxPanel (int trackIndex);
        void openMasterFxPanel();
        Session::ClipInfo clipInfoFor (int trackIndex, int clipIndex) const;
        juce::Rectangle<int> clipRectFor (int trackIndex, const Session::ClipInfo&) const;
        /** Returns the topmost clip at `position` in `lane`, or -1. */
        int hitTestClip (int trackIndex, juce::Point<int> position) const;
        /** Which edit zone `position` falls in inside `info`'s clip rectangle
            (trim edges, fade corners or the body). Shared by mouseDown and the
            hover cursor so a click and the cursor can never disagree. */
        ClipDragMode zoneForPoint (int trackIndex, const Session::ClipInfo&,
                                   juce::Point<int> position) const;
        /** Mouse cursor for a drag zone (normal for the move/none zones). */
        static juce::MouseCursor cursorForMode (ClipDragMode) noexcept;
        bool selectedClipExists() const;
        Session::ClipInfo selectedClipInfo() const;
        void commitClipDrag();
        void refreshEditButtons();

        /** Edge times a dragged clip can snap to: every other clip's start/end
            (across all tracks), the session start and the playhead. Excludes the
            clip being dragged so it cannot snap to itself. The seconds GRID is
            O(1) (`timesnap::snapTime`) and is NOT an edge list any more. */
        std::vector<double> snapEdgesFor (int excludeTrack, int excludeClip) const;
        /** Snap pull distance in seconds for the current arrangement width. */
        double snapThresholdSeconds() const;

        // --- Epic 8 phase 4: time snap + ruler zoom controls ---
        /** The effective snap grid in seconds (0 when off / invalid). */
        double timeSnapStepSeconds() const noexcept
        {
            return timesnap::stepForSetting (timeSnapEnabled, timeSnapSeconds);
        }
        /** Writes `ui.timeSnapEnabled` / `ui.timeSnapSeconds` and saves. */
        void persistTimeSnap();
        /** Sets the snap state (validated), persists, updates the chip/status. */
        void setTimeSnap (bool enabled, double seconds);
        /** Snap chip left click: off -> 0.1 -> 0.25 -> 1 -> off. */
        void cycleTimeSnap();
        /** Snap chip right click: pick one of the four modes. */
        void showTimeSnapMenu (juce::Point<int> screenPosition);
        /** Pushes the current view/snap state to the ruler controls. */
        void pushTimelineControls();
        /** Shared zoom/fit helpers (keyboard +/-/Home/F and ruler buttons). */
        void zoomTimelineBy (double factor, double anchorSeconds);
        void timelineZoomIn();
        void timelineZoomOut();
        void timelineFit();
        double timelineButtonAnchor() const;

        void splitSelectedAtPlayhead();
        bool deleteSelectedClip();
        void duplicateSelectedClip();
        void loopSelectedClip();
        void crossfadeSelectedClip();
        void stretchSelectedClip();
        bool undoEdit();
        bool redoEdit();

        static juce::String formatTime (double seconds);

        //==============================================================================
        AudioEngine audio;
        Session session { audio };
        DevicePanel devicePanel { audio };
        /** Epic 9 (R2-A3): source-aware right-hand meter. Live inputs while
            recording/monitoring, master during playback, collapsed when idle. */
        MeterPanel meterPanel { session };
        MixerPanel mixerPanel { session };
        /** P4-3c: compact reference A/B bar (56 px) above the bottom panel.
            Deliberately NOT part of MixerPanel (220 px budget untouched) and NOT
            in `editlock::lockedPanels` — it owns the measurement lock and keeps
            Cancel active; foreign exports reach it via `setExportBusy`. */
        ReferenceAbPanel referencePanel { session };
        bool abBarHasRoom = false;

        /** Compact Audacity-style IN/OUT meters in the transport row (always on);
            the big right-hand MeterPanel is opt-in via the Layout menu. */
        CompactMeters compactMeters { session };
        bool showMeterPanel = false;

        /** Bottom-panel switch (studio): the Mixer by default, or the Inputs/Tracks
            panel (input roles, arm, meters, Remove). The choice is persisted; a
            concert session always shows Inputs. */
        juce::TextButton mixerTabButton { tr (TextKey::Main_TabMixer) };
        juce::TextButton inputsTabButton { tr (TextKey::Main_TabInputs) };
        bool bottomShowsInputs = false;
        void setBottomPanel (bool showInputs);

        /** Epic 8 phase 1a: the device panel moves from a full-width top region
            into a left collapsible sidebar with Device / Channels / Status
            accordion sections. Owns (and lays out) the DevicePanel. */
        SidebarPanel sidebarPanel { devicePanel };

        /** Epic 3: plugin hosting + routing/cue-mix overlays. */
        PluginHost pluginHost { audio.engine() };
        PluginBrowser pluginBrowser { pluginHost, session };
        RoutingPanel routingPanel { session };

        /** Per-track/clip FX overlay (unified FX window). */
        FxPanel fxPanel { session, pluginHost };

        /** C3/P0-2: the FX window geometry (size + position, persisted as
            ui.fxWindowX/Y/Width/Height; old files without x/y centre on load). */
        fxwin::WindowSize fxWindowPreferredSize = fxwin::defaultWindowSize();
        overlaywin::Geometry fxWindowGeometry { 0, 0, fxwin::preferredWidth,
                                                 fxwin::preferredHeight };
        overlaywin::Geometry fxWindowDragStartGeometry;
        overlaywin::Geometry fxWindowResizeStartGeometry;
        bool fxWindowResizeActive = false;
        int savedFxWindowX = -1;
        int savedFxWindowY = -1;
        bool fxWindowGeometryInitialised = false;
        void layoutFxPanel();
        /** P4-3c: reference A/B panel actions (file dialog + default load). */
        void loadDefaultAbReference();
        void chooseAbReference();
        void fxPanelResizeRequested (int x, int y, int width, int height, bool isFinal,
                                     bool cancelled);
        void persistFxWindowGeometry();

        /** Epic 9 markup: the marker/region list. It AUTHORS through the Session;
            the ruler only keeps drawing them (gestures unchanged). */
        MarkerListPanel markerListPanel { session };

        /** P0-2b: the Markup window geometry (persisted as
            ui.markupWindowX/Y/Width/Height; old files without keys centre). */
        overlaywin::Geometry markupWindowGeometry { 0, 0, MarkerListPanel::preferredWidth,
                                                     MarkerListPanel::preferredHeight };
        overlaywin::Geometry markupWindowDragStartGeometry;
        overlaywin::Geometry markupWindowResizeStartGeometry;
        bool markupWindowResizeActive = false;
        int savedMarkupWindowX = -1;
        int savedMarkupWindowY = -1;
        int savedMarkupWindowWidth = 0;
        int savedMarkupWindowHeight = 0;
        bool markupWindowGeometryInitialised = false;
        void layoutMarkupPanel();
        void markupWindowResizeRequested (int x, int y, int width, int height, bool isFinal,
                                          bool cancelled);
        void persistMarkupWindowGeometry();

        /** Epic 5: piano-roll MIDI editor overlay. */
        PianoRollPanel pianoRoll { session };

        /** Epic 9 (R2b-1): the Inputs / Tracks panels (enabled inputs with meters
            and arm; tracks with an input selector, volume, pan and arm). Shown
            instead of the mixer strip for a concert recording session. */
        InputsTracksPanel inputsTracksPanel { session };

        /** Clickable ruler + playhead above the arrangement lanes (owner request:
            position anywhere in the track). */
        Timeline timeline { session };

        /** Epic 9 (R2-A3): concert take UI state — optional duration limit (for the
            remaining-time readout) and when the take actually started. */
        double concertLimitMinutes = 0.0;
        juce::int64 concertTakeStartedMs = 0;

        BrandButton newButton { tr (TextKey::Main_BtnNew) },
                    openButton { tr (TextKey::Main_BtnOpen) };
        BrandButton concertButton { tr (TextKey::Main_BtnConcert) };
        BrandButton closeButton { tr (TextKey::Common_Close) };
        BrandButton saveButton { tr (TextKey::Main_BtnSave) },
                    saveAsButton { tr (TextKey::Main_BtnSaveAs) };
        BrandButton importButton { tr (TextKey::Main_BtnImport) };
        BrandButton normaliseButton { tr (TextKey::Main_BtnNormalize) };
        BrandButton exportButton { tr (TextKey::Main_BtnExportWav), BrandButton::Style::Primary };
        BrandButton exportRegionButton { tr (TextKey::Main_BtnExportRegion) };
        BrandButton clearRegionButton { tr (TextKey::Main_BtnClearRegion) };
        BrandButton stemsButton { tr (TextKey::Main_BtnExportStems) };
        BrandButton masteringButton { tr (TextKey::Main_BtnMastering), BrandButton::Style::Secondary };
        BrandButton pluginsButton { tr (TextKey::Main_BtnPlugins) };
        BrandButton mixFileButton { tr (TextKey::Main_BtnMixFile), BrandButton::Style::Secondary };
        BrandButton routingButton { tr (TextKey::Main_BtnRouting) };
        BrandButton fxButton { "FX" };
        BrandButton markupButton { tr (TextKey::Main_BtnMarkup) };
        BrandButton addTrackButton { tr (TextKey::Main_BtnAddTrack) },
                    removeTrackButton { tr (TextKey::Main_BtnRemoveTrack) };
        BrandButton midiTrackButton { tr (TextKey::Main_BtnMidiTrack) };
        BrandButton pianoRollButton { tr (TextKey::Main_BtnPianoRoll) };
        BrandButton settingsButton { tr (TextKey::Common_Settings) },
                    aboutButton { tr (TextKey::Main_BtnAbout) };

        /** Epic 4 arrangement edit actions (second action row). */
        BrandButton undoButton { tr (TextKey::Main_BtnUndo) },
                    redoButton { tr (TextKey::Main_BtnRedo) };
        BrandButton splitClipButton { tr (TextKey::Main_BtnSplit) },
                    deleteClipButton { tr (TextKey::Main_BtnDelete) };
        BrandButton duplicateClipButton { tr (TextKey::Main_BtnDuplicate) },
                    loopClipButton { tr (TextKey::Main_BtnLoop) };
        BrandButton crossfadeButton { tr (TextKey::Main_BtnCrossfade) },
                    stretchClipButton { tr (TextKey::Main_BtnStretch) };

        /** Epic 8 phase 1a (owner R-B): compact lane-height switcher at the right
            edge of the edit row — an icon-only button opening a 56/72/96 dropdown. */
        BrandButton heightPresetButton { tr (TextKey::Main_BtnTrackHeight), BrandButton::Style::Secondary };

        /** WV-2: the clip-waveform view switcher (amplitude scale + peak
            normalisation), an icon-only button next to the height switcher. View
            only — it never touches audio. Persisted as `ui.waveform*`. */
        BrandButton waveformButton { tr (TextKey::Main_BtnClipWaveform), BrandButton::Style::Secondary };

        BrandButton armButton { tr (TextKey::Inputs_ArmToggle), BrandButton::Style::Chip };
        BrandButton recordButton { tr (TextKey::Main_BtnRecord), BrandButton::Style::Record };
        BrandButton playButton { tr (TextKey::Main_BtnPlay), BrandButton::Style::Transport };
        BrandButton stopButton { tr (TextKey::Main_BtnStop), BrandButton::Style::Transport };
        BrandButton goToStartButton { tr (TextKey::Main_BtnStart), BrandButton::Style::Transport };
        BrandButton monitorButton { tr (TextKey::Main_BtnMonitor), BrandButton::Style::Chip };
        BrandButton metronomeButton { tr (TextKey::Main_BtnClick), BrandButton::Style::Chip };
        juce::Label countInLabel;
        juce::ComboBox countInBox;

        /** Epic 5: MIDI input device selection routed to the armed MIDI track. */
        juce::Label midiInputLabel;
        juce::ComboBox midiInputBox;

        juce::Label titleLabel, transportLabel;
        /** OWNER: the status line must be copyable (errors are pasted into bug
            reports), so it is a READ-ONLY one-line `TextEditor` styled to look like
            the old label (transparent background, no outline, same font/colour).
            `applyStatus` writes into it programmatically (`dontSendNotification`). */
        juce::TextEditor statusLabel;

        /** Concert-master provenance shown in the title while a concert session is
            open (FR-CM-7); empty for ordinary sessions. Read-only: the UI has no
            editor for it. */
        juce::String sessionProvenanceTitle;

        /** Shows the current region-selection start/end (FR-EXP-2). */
        juce::Label selectionLabel;
        juce::TooltipWindow tooltipWindow { this, 700 };

        std::vector<juce::Rectangle<int>> actionDividers;

        std::unique_ptr<juce::PropertiesFile> settings;
        /** P0.5: `ui.language` app setting (System/En/Ru); applied at startup
            before any UI member is constructed, written only to the app file. */
        LanguageSetting languageSetting = LanguageSetting::System;

        /** Adapter exposing the app settings file to the last-directory store. */
        struct SettingsStorage final : LastDirectoryStore::Storage
        {
            explicit SettingsStorage (juce::PropertiesFile& fileToUse) : file (fileToUse) {}

            juce::String getValue (const juce::String& key) const override { return file.getValue (key); }
            void setValue (const juce::String& key, const juce::String& value) override
            {
                file.setValue (key, value);
            }
            void save() override { file.saveIfNeeded(); }

            juce::PropertiesFile& file;
        };

        /** Remembers the last directory the user chose for each file-dialog
            operation kind (see studio/LastDirectoryStore.h). Created alongside
            `settings` in loadSettings(). */
        std::unique_ptr<SettingsStorage> settingsStorage;
        std::unique_ptr<LastDirectoryStore> lastDirectories;

        std::shared_ptr<WavExport::Handle> exportHandle;
        bool exportInProgress = false;
        /** P4-2: modal progress dialog for the single WAV export (session or
            region) with a Cancel button, and the value its ProgressBar polls. */
        std::unique_ptr<juce::AlertWindow> wavExportProgressWindow;
        double wavExportProgressValue = 0.0;
        /** Monotonic id of the current WAV export: a queued completion from an
            already-cancelled export is ignored (no double cleanup). */
        int wavExportRequestId = 0;
        /** Last stage message shown in the dialog (avoids re-layout every tick). */
        juce::String wavExportStageMessage;
        std::shared_ptr<StemsExport::Handle> stemsHandle;
        bool stemsInProgress = false;

        /** True while the Markup panel renders ONE region. Kept SEPARATE from
            `exportInProgress` on purpose: the panel only ever owns its own flag, so it
            can never clear (or be fooled by) somebody else's render. */
        bool regionExportInProgress = false;

        /** True while ANY offline render owns the Edit (a full/session export, a stems
            batch or the Markup panel's region render). Two `EditRenderer`s on one Edit
            share the in-process plugins: serialising them is not optional.

            The decision itself is the pure `editlock::editActionsLocked` (unit-tested).
            Gating on it: MainComponent's buttons, menu items, shortcuts and transport,
            plus - through `setEnabled` in `refreshTransportUi` - the three child panels
            that write to the Edit themselves (`editlock::lockedPanels`: Inputs/Tracks,
            Markup, piano-roll). Anything new that can write must join both lists. */
        bool anyExportBusy() const noexcept
        {
            return editlock::editActionsLocked (exportInProgress, stemsInProgress,
                                                regionExportInProgress,
                                                session.isEditLockedByAbMeasurement());
        }

        /** True while the quit confirmation dialog is open, so a second Cmd+Q /
            window-close event cannot stack a second prompt. */
        bool quitConfirmPending = false;
        /** Metronome state saved when an export starts, restored when it ends so
            the click can never leak into the rendered WAV (FR-EXP-1). */
        bool exportMetronomeWasEnabled = false;

        /** Live transport/monitoring state saved before an offline render and
            restored when it ends. The offline renderer frees the playback context
            and never rebuilds it, which silences monitoring/playback until restart
            (see Session::captureTransportForOfflineRender). Separate snapshots so a
            WAV export and a stems batch can never clobber each other's state. */
        Session::OfflineRenderTransportState wavExportTransportState;
        Session::OfflineRenderTransportState stemsExportTransportState;

        juce::String statusMessage;
        bool statusIsError = false;

        /** Counts 30 Hz timer ticks so the heavier transport/status chrome is
            refreshed ~10 Hz while the playhead is repainted every tick. */
        int uiRefreshTicks = 0;

        juce::Rectangle<int> trackLaneArea;

        /** Epic 8 phase 1b: the x<->time map for clips / playhead / region /
            ruler starts at `trackLaneArea.getX() + gutterWidth` — the gutter
            (control column) occupies the left of every lane. */
        juce::Rectangle<int> trackTimelineArea;

        /** Hover state for the drawn lane controls (JUCE sends no mouseEnter for
            sub-rectangles, so MainComponent tracks them in mouseMove). */
        int hoverTrackIndex = -1;
        track_lane::LaneControl hoverControl = track_lane::LaneControl::none;

        /** Per-lane mini-meter ballistics + clip-hold counters (message thread). */
        std::vector<MeterBallistics> laneMeters;
        std::vector<int> laneMeterClipHold;
        double lastLaneMeterMs = 0.0;

        /** Cached `Session::getInputTrackIndices()` (refreshed in
            refreshTransportUi) so hover/lane hit-tests don't allocate an Array on
            every mouse move. */
        juce::Array<int> inputTrackIndexCache;

        /** Key codes currently held, so an auto-repeat cannot flip a transport /
            arm hotkey repeatedly. Pruned in keyStateChanged(). */
        juce::Array<int> heldHotkeyCodes;

        /** Epic 8 phase 2: one SmartThumbnail per clip source file (message
            thread; created off the paint path, LRU-evicted, pruned on session
            change). `lastUsed` drives the LRU eviction. */
        struct ThumbEntry
        {
            std::unique_ptr<tracktion::SmartThumbnail> thumb;
            juce::uint32 lastUsed = 0;
        };
        std::map<juce::File, ThumbEntry> clipThumbnails;
        juce::uint32 thumbnailClock = 0;
        double lastClipPruneMs = 0.0;

        /** LW-2/M1: one cached live-recording thumbnail per TAKE FILE (see
            `ui/LiveTakeThumbnails.h` — the cache owns the churn/lookup rules), so
            painting several recording tracks in one frame never re-fetches a file we
            already hold. Cleared when recording stops / the session changes. */
        LiveTakeThumbnails liveThumbnails;
        /** D1/D2: the newest warning SEQUENCE the status bar has already shown, plus the
            session identity it belongs to. The status bar is the ONE consumer — a warning is
            displayed exactly once, and a new/open session resets the bookkeeping. */
        int lastShownWarningSeq = 0;
        int shownWarningSessionSerial = -1;

        /** LIVE concert-take HUD (R2-A safety): elapsed / channels / xrun / free disk,
            read from the recorder on the message thread and painted into its OWN label
            (M1 — sharing the status line erased warnings once a second). `recordHudTakeId`
            is the plan's session id, not the recorder pointer (M6); `recordHudAlertShown`
            makes the device-lost alert fire ONCE per take. */
        void updateRecordHud();
        juce::Label recordHudLabel;
        juce::String lastRecordHudText;
        juce::String recordHudTakeId;
        juce::int64 recordHudFreeBytes = -1;
        /** `getTakeFrames()` at the last real probe: the estimate subtracts the bytes
            written since (Major-2 — no `statvfs` on the message thread during a take). */
        juce::int64 recordHudProbeFrames = 0;
        juce::int64 recordHudLastProbeMs = 0;
        bool recordHudAlertShown = false;

        /** M4: a failure that must stay visible (a deferred save that did not land). It
            owns the status line until `holdMs` expires; PROGRESS messages cannot overwrite
            it, while errors and warnings always show (Major-1) and hand the line back after
            `transientStatusHoldMs` (`refreshStickyStatus`). */
        void showStickyStatus (const juce::String&, int holdMs = 120000);
        void clearStickyStatus();
        /** Timer hook: expires the sticky hold and re-asserts its text after an
            error/warning took the line. */
        void refreshStickyStatus();
        /** One place that talks to `statusLabel` (colour + the sticky/transient policy). */
        void applyStatus (const juce::String&, statusline::Kind);
        /** Styles `statusLabel` as the old label and paints its text in `colour`. */
        void setStatusLineColour (juce::Colour colour);

        // --- Epic 8 phase 3a: runtime diagnostics triad + compact input meter ---
        /** Message-thread poll (30 Hz timer, monotonic clock): reads device open
            / latency / CPU / the device xrun counter from `AudioEngine` into the
            pure `diagnostics::Tracker`. `diagState` is synced on EVERY tick; the
            cached strings/repaint are rebuilt only when the displayed values or
            levels changed. */
        void refreshRuntimeDiagnostics (juce::int64 nowMs);
        /** Rebuilds the cached triad segments (catalog text + measured widths). */
        void refreshDiagnosticsStrings();
        /** Paints the triad and the compact input meter in the status row (the
            message zone is the read-only `statusLabel` child). */
        void paintStatusStrip (juce::Graphics&);

        diagnostics::Tracker diagTracker;
        diagnostics::State diagState;
        int diagActiveInputChannels = 0;
        int diagReservedTriadWidth = 0;
        juce::String diagLatencyText, diagXrunText, diagCpuText, diagSeparatorText;
        /** Cached compact-meter labels (never call tr() from the 30 Hz paint). */
        juce::String diagMonoLabel, diagUnavailableLabel;
        int diagLatencyWidth = 0, diagXrunWidth = 0, diagCpuWidth = 0, diagSeparatorWidth = 0;
        /** Status-strip row/zones (computed in resized(), read by paint and
            getTooltip). */
        juce::Rectangle<int> statusStripRow, statusStripMessage, statusStripTriad,
                            statusStripMeter, statusStripDivider1, statusStripDivider2;
        bool statusStripShowTriad = false;
        bool statusStripShowMeter = false;
        /** Ballistics for the compact status-line input meter (30 Hz pump, peeked
            by paint — never read from the audio callback). */
        std::array<MeterBallistics, 2> statusMeterRms;
        std::array<MeterBallistics, 2> statusMeterPeak;

        juce::String stickyStatusText;
        juce::int64 stickyStatusUntilMs = 0;
        /** While set, an error/warning owns the line and the sticky returns after it. */
        juce::int64 transientStatusUntilMs = 0;
        static constexpr int transientStatusHoldMs = 6000;

        /** Lane rectangles in `trackLaneArea`, engine-track order (FR-REC-2:
            click a lane to arm/disarm it). Computed with `laneScrollOffsetY` and
            `trackHeightPreset` so paint() and every hit-test share one mapping. */
        std::vector<juce::Rectangle<int>> trackLaneRects;

        /** Epic 8 phase 1a — vertical lane scrolling. `scrollOffsetY` shifts the
            lane stack up (see ui/TrackLaneLayout.h); a single ScrollBar on the
            right edge of the arrangement drives it. */
        std::unique_ptr<juce::ScrollBar> laneScrollBar;
        int laneScrollOffsetY = 0;
        /** Re-entrancy guard while updateLaneScrollBar() moves the scrollbar. */
        bool updatingLaneScrollBar = false;

        // --- P2-1d/P2-2d: automation lane (app settings + cached view state) ---
        bool automationLaneOpen = false;
        bool automationMasterLaneOpen = false;
        autolane::LaneParam automationParam = autolane::LaneParam::volume;
        autolane::LaneParam automationMasterParam = autolane::LaneParam::volume;
        /** P2-2d: raw persisted plugin targets (`ui.automation*FxTarget`); never
            rewritten on fallback, only by an explicit picker selection. */
        juce::String automationFxTarget;
        juce::String automationMasterFxTarget;
        int automationFxTargetRev = 1;
        int automationMasterFxTargetRev = 1;
        autosnap::Grid automationSnap = autosnap::Grid::off;

        AutomationFxPicker automationFxPicker;
        bool automationFxPickerOpen = false;
        bool automationFxPickerMaster = false;
        int lastSceneRegionForLaneCache = 0;

        /** P2-2d: readout cache for plugin-parameter drags — (target, edit/session
            revision, point count, quantised value) -> formatted text. Never filled
            from paint(). */
        struct AutomationReadoutCache
        {
            bool master = false;
            int sessionSerial = -1;
            int pointCount = -1;
            int targetRev = -1;
            pluginparam::Target target;
            int valueQuantised = -1;
            juce::String text;
        };

        AutomationReadoutCache automationReadoutCache;

        AutomationLaneCache trackLaneCache;
        AutomationLaneCache masterLaneCache;
        juce::Rectangle<int> automationLaneRect;
        juce::Rectangle<int> masterLaneRect;
        std::vector<autolane::Row> automationStackRows;

        /** M-3: cheap cache key for the 10 Hz refresh (idle = near no-op: no
            getLinkGroups / point copies / font measurements when nothing changed). */
        struct AutomationCacheKey
        {
            int sessionSerial = -1;
            int numTracks = -1;
            int selectedTrack = -2;
            int param = -1;
            int masterParam = -1;
            int fxTargetRev = -1;
            int masterFxTargetRev = -1;
            bool trackLaneOpen = false;
            bool masterLaneOpen = false;
            bool busy = false;
            bool playing = false;
            bool writeActive = false;
            bool trackVisible = false;
            bool masterVisible = false;
        };

        AutomationCacheKey automationCacheKey;
        bool automationCacheDirty = true;
        bool automationLivePollerActive = false;

        enum class AutomationSelectionLane { none, track, master };
        AutomationSelectionLane automationSelectionLane = AutomationSelectionLane::none;
        int automationSelectedPoint = -1;

        enum class AutomationDragKind { none, point, shape };
        AutomationDragKind automationDragKind = AutomationDragKind::none;
        bool automationDragMaster = false;
        int automationDragPoint = -1;
        bool automationDragMoved = false;
        juce::Point<int> automationDragStart;
        double automationDragStartTime = 0.0;
        float automationDragStartValue = 0.0f;
        float automationDragStartCurve = 0.0f;
        autolane::ShapeHandleSide automationDragHandleSide =
            autolane::ShapeHandleSide::outgoing;
        double automationDragPreviewTime = 0.0;
        float automationDragPreviewValue = 0.0f;
        float automationDragPreviewCurve = 0.0f;
        juce::int64 lastAutomationRecordingLockMs = 0;
        juce::String automationStatusBeforeDrag;
        bool automationStatusErrorBeforeDrag = false;

        bool automationHoverActive = false;
        bool automationHoverMaster = false;
        autolane::HeaderPart automationHoverHeader = autolane::HeaderPart::none;
        int automationHoverPoint = -1;
        int automationHoverShapeCurvePoint = -1;
        int automationHoverShapeSelectedPoint = -1;
        autolane::ShapeHandleSide automationHoverShapeSide =
            autolane::ShapeHandleSide::outgoing;
        /** P2-1d UX fix: cached value/time readout under the cursor in the curve
            band (formatted on the message thread, painted as cached text). */
        bool automationHoverReadout = false;
        juce::String automationHoverReadoutText;
        int automationHoverReadoutWidth = 0;
        juce::Rectangle<int> automationHoverReadoutRect;
        bool automationHoverReadoutHasKey = false;
        double automationHoverReadoutTime = 0.0;
        float automationHoverReadoutValue = 0.0f;
        juce::Point<int> automationHoverLastPosition;
        bool automationHoverHasLastPosition = false;

        /** JIT: the take-frozen timeline window (see `ui/TimelineWindowTracker.h`) and
            the ONE value this frame draws and hits with. */
        rrs::timeline_view::TakeFrozenWindow timelineWindowTracker;
        rrs::timeline_view::Window timelineWindow { 0.0, 1.0 };

        /** cm markers/regions, cached from the session (rebuilt only when the session
            or the marker revision changes — never per frame) and mirrored to the ruler.
            Each span carries its engine `markerId`, so the ruler's drag hit-test can
            hand the grabbed marker straight back to the Session's drag API. A live
            drag repaints through the same marker revision, so there is no per-frame
            session I/O. */
        std::vector<rrs::markers::MarkerSpan> markerSpans;

        /** Live region scenes: owns the "Scenes follow regions" mode, the active
            region and the auto-save (no GUI code in the controller). */
        rrs::RegionSceneController sceneController { session };
        /** P0-3: the persisted app preference `ui.scenesFollowRegions` (default
            off). Restored into the controller when a session opens (after the Edit
            exists), never before a session. */
        bool scenesFollowRegionsPreference = false;
        /** P3-4: the mode was restored from the persisted preference on session open
            (shown as a visible chip in the FX / Markup overlays until the user toggles
            the mode). */
        bool scenesFollowRegionsRestored = false;
        int markerCacheSerial = -1;
        int markerCacheRevision = -1;
        void refreshMarkerCache();

        /** True when a zoom/pan came from the user: during a take the frozen window
            adopts their span/origin ONCE (and keeps following); outside a take the
            action also switches `followPlayhead` off, because the operator is now
            looking where they chose. */
        bool timelineViewUserEdited = false;
        /** Single place every manual view action goes through (see above). */
        void noteUserTimelineViewChange();

        /** R3: the user's time zoom / pan (fit-all replaced the old implicit fit). */
        rrs::timeline_view::ViewState timelineView;
        bool timelineViewInitialised = false;
        void persistTimelineView();
        /** D7: written at most once per ~400 ms burst. A Cmd+wheel gesture fires a
            wheel event per tick, and each one used to do a synchronous settings write
            (`saveIfNeeded`) on the message thread — the zoom stuttered. The pending
            write is flushed from `timerCallback` and on destruction (see `~MainComponent`). */
        void persistTimelineViewSoon();
        bool timelinePersistPending = false;
        double timelinePersistDueMs = 0.0;
        static constexpr double timelinePersistDelayMs = 400.0;

        /** Global lane-height preset: 0 compact (56) / 1 normal (72) / 2 large (96). */
        int trackHeightPreset = 1;

        /** WV-2: how the clip wave is scaled, and whether the DRAWING is peak
            normalised (view only — the audio is never touched). The defaults live in
            ONE place (`clipwave::defaultWaveform*` in `ui/ClipWaveform.h`), so
            switching what a fresh session shows is a one-line change there; the
            current values address the owner report (a soft microphone was a flat
            strip on the historic linear curve). Both are one click away and persisted
            (`ui.waveform*`). */
        clipwave::WaveformScale waveformScale = clipwave::defaultWaveformScale;
        bool waveformNormalise = clipwave::defaultWaveformNormalise;

        //--- Epic 4 clip-edit selection + drag state ---
        int selectedTrackIndex = -1;
        int selectedClipIndex = -1;

        ClipDragMode clipDragMode = ClipDragMode::none;
        int dragTrackIndex = -1;
        int dragClipIndex = -1;
        double dragMouseDownSeconds = 0.0;
        double dragOriginalStart = 0.0, dragOriginalEnd = 0.0;
        double dragOriginalFadeIn = 0.0, dragOriginalFadeOut = 0.0;
        double dragPreviewStart = 0.0, dragPreviewEnd = 0.0;
        /** Seconds the window has panned while a move drag holds the right edge. */
        double dragAutoScrollSeconds = 0.0;
        /** The zoom is frozen while a clip is dragged (and kept after mouseUp):
            the window pans instead of re-fitting the session. */
        bool dragWindowFrozen = false;
        double dragWindowSpan = 0.0;
        double dragPreviewFadeIn = 0.0, dragPreviewFadeOut = 0.0;
        bool clipDragActive = false;

        /** Live snap state for the current drag: where the dragged edge will
            land (seconds) and whether the indicator should be drawn. */
        bool snapActive = false;
        double snapTime = 0.0;
        /** True while the current clip drag holds Alt (snap bypassed: no grid
            hairlines, no edge pull — UX §7.4). */
        bool clipDragSnapBypassed = false;

        /** Epic 8 phase 4 (E8-4.2): seconds-grid snap settings (app preferences,
            never part of the project). Defaults: OFF, 0.25 s step. */
        bool timeSnapEnabled = timesnap::defaultEnabled;
        double timeSnapSeconds = timesnap::defaultSeconds;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
    };
}
