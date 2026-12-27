// raw-radio-studio — Markup panel: the marker/region LIST (Epic 9 markup, P1–P6).
//
// A non-modal in-window overlay (shown by MainComponent next to PluginBrowser /
// RoutingPanel), NOT ruler gestures: the ruler keeps its own contract — click /
// drag = seek/scrub, Shift+drag = FR-EXP-2 selection, a click within 5 px of a
// flag moves the playhead (ui/MarkerLayout.h stays "RENDERING ONLY"). Everything
// here authors markers through `Session::addMarker` / `addRegion` /
// `setMarkerName` / `setMarkerTime` / `removeMarker`, so it behaves exactly like
// the clip edits: one `UndoManager` step per action, persisted by the session.
//
// P1 rows: time / name / length (a point marker has no length to show).
// P2 "Add marker" places a point marker at the playhead and selects its row.
// P3 "Make region" turns the current selection into a region; the button is
//    disabled on exactly what `Session::addRegion` would refuse (same sample-rate
//    gate, `markers::isUsableRegionSpan`, using `Session::getMarkerSampleRate()` —
//    never the live device rate).
// P4 a row edits its name and its time inline: Enter applies, Esc and focus loss
//    cancel (the input-panel convention), and an invalid value is reported and
//    changes nothing.
// P5 a row's x button (or Delete, only while this panel owns the keyboard focus
//    and a row is selected) removes it; elsewhere Delete is NOT consumed, so the
//    clip shortcuts stay exactly as they are.
// P6 a click on a row moves the playhead to its start (a region seeks to its
//    start) and selects the row.
//
// Message thread only; the panel reads the session in `rebuildRows()` (never in
// `paint`). The pure part (rows, time format/parse, name/region validation) is
// `ui/MarkerListModel.h` and is unit-tested without a GUI.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <map>
#include <memory>
#include <vector>

#include "studio/PluginSettingsTransfer.h"
#include "studio/StemsExport.h"
#include "ui/BrandButton.h"
#include "ui/MarkerListModel.h"
#include "ui/TrackSelectDialog.h"
#include "ui/UiText.h"

namespace rrs
{
    class Session;

    class MarkerListPanel final : public juce::Component,
                                  private juce::Timer,
                                  private juce::ChangeListener
    {
    public:
        explicit MarkerListPanel (Session&);
        ~MarkerListPanel() override;

        std::function<void()> onClose;
        /** P4-4: opens the session mastering settings dialog (owned by MainComponent).
            The Markup region-export menu carries the `Mastering settings...` item. */
        std::function<void()> onOpenMasteringSettings;
        /** Opens the per-session export settings dialog (MP3 toggle + ID3 tags). */
        std::function<void()> onOpenExportSettings;

        /** Surfaces a refusal or an informational note (MainComponent -> status line).
            `isError` picks the colour. */
        void setNoticeCallback (std::function<void (const juce::String&, bool isError)> callback);

        /** Re-reads the marker set from the session (call when the panel is shown). */
        void refresh();

        /** Session went away: drop every row so nothing stale is left on screen. */
        void clear();

        void paint (juce::Graphics&) override;
        void resized() override;
        void visibilityChanged() override;
        bool keyPressed (const juce::KeyPress&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

        // Row callbacks (the nested row class is a member of this class).
        /** P6: select the row and move the playhead to its start. */
        void onRowClicked (int markerId);
        /** P4: the row's inline name editor committed (Enter). Invalid input is
            reported and the stored name is left untouched. */
        void commitName (int markerId, const juce::String& raw);
        /** P4: the row's inline time editor committed (Enter). */
        void commitTime (int markerId, const juce::String& raw);
        /** P5: remove the marker (the row's x button). */
        void deleteRow (int markerId);
        bool isRowSelected (int markerId) const noexcept { return markerId != 0 && markerId == selectedId; }

        /** Owner request 2026-12-14: render THIS region to a 24-bit WAV in
            `<root>/studio/Renders` (same code path and names as `--export-regions`).
            One click, no dialog. Point markers are refused. */
        void exportRegion (int markerId);

        /** The region row's export MENU: mix (stereo WAV, mastering defaults),
            multitrack (raw slice of the sources) or stems (processed, pre-master),
            plus the region mix scene actions. */
        void showExportMenu (int markerId, juce::Component* anchor);
        void exportMultitrackRegion (int markerId);
        void exportStemsRegion (int markerId);

        /** Region mix scene actions (message thread, refused while a render is
            busy). Exposed for the row menu and headless UI tests. */
        void storeCurrentMixAsScene (int markerId);
        void applySceneToRegion (int markerId);
        void clearSceneFromRegion (int markerId);
        void copySceneFromRegion (int markerId);
        void pasteSceneToRegion (int markerId);
        void pasteSceneToGroup (int markerId);

        /** P3-3: apply plugin settings / a chain to the target regions' scenes (one
            undo transaction; targets without a scene are skipped with a warning, no
            scene is created implicitly). Exposed for dialogs and headless tests. */
        void applyPluginSettingsToRegions (int sourceMarkerId,
                                           const plugintransfer::PluginSelector& selector,
                                           const std::vector<int>& targetMarkerIds,
                                           const juce::StringArray* captureWarnings = nullptr);
        void applyChainToRegions (int sourceMarkerId,
                                  const plugintransfer::ScopeAddress& scope,
                                  const std::vector<int>& targetMarkerIds,
                                  const juce::StringArray* captureWarnings = nullptr);

        /** Asks the OWNER whether a render may start: another export (a full session
            export, a stems batch) may already own the Edit, and two `EditRenderer`s on
            one Edit would share the in-process plugins. The panel never guesses - it
            asks and obeys, and a refusal is reported, never silent. */
        std::function<bool()> canStartRender;

        /** Render busy flag: while a region is rendering the panel disables its export
            buttons and Add/Make, and the owner locks the session for the duration
            (New/Open and the other export paths must not tear down the Edit the
            renderer is reading). The panel owns only ITS flag. */
        std::function<void (bool busy)> onRenderBusy;

        /** The owner supplies the folder chooser (with its remembered directory and
            the platform's native dialog). `onChosen` gets the directory, or an invalid
            File when the operator cancelled. */
        std::function<void (const juce::String& title,
                            std::function<void (const juce::File&)> onChosen)> chooseDirectory;

        /** Live region scenes ("Scenes follow regions", owner request R7). The panel
            only DISPLAYS the toggle and the active-region badge; the controller (owned
            by MainComponent) answers and acts. */
        std::function<bool()> sceneModeProvider;
        std::function<bool()> sceneRestoredProvider;
        std::function<void (bool)> onSceneModeToggled;
        std::function<int()> activeRegionProvider;
        /** A REGION row was clicked: the owner switches the live scene when enabled. */
        std::function<void (int markerId)> onRegionRowSelected;
        /** A manual scene action changed the mix: the controller adopts the state. */
        std::function<void()> onSceneActionDone;

        /** Header drag / edge resize / geometry persistence (P0-2b): the host
            owns the overlay geometry and the app settings. */
        std::function<void()> onMoveBegin;
        std::function<void (int deltaX, int deltaY)> onMoveDrag;
        std::function<void (bool cancelled)> onMoveEnd;
        std::function<void (int x, int y, int width, int height, bool isFinal,
                            bool cancelled)>
            onResizeRequest;

        /** Overlay size requested by the panel; `MainComponent::resized()` reads these
            (narrower/shorter than the plugin/routing overlays, so less of the
            arrangement is covered). */
        static constexpr int preferredWidth = 560;
        static constexpr int preferredHeight = 420;
        static constexpr int minWidth = 420;
        static constexpr int minHeight = 280;
    private:
        class Row;

        void timerCallback() override;
        void changeListenerCallback (juce::ChangeBroadcaster*) override;

        void rebuildRows();
        void layoutRows();
        void updateRegionButton();
        void addMarkerAtPlayhead();
        void addRegionFromSelection();
        void removeMarkerById (int markerId);
        void report (const juce::String&, bool isError = false);
        void selectRow (int markerId);

        /** A region row's span by marker id (false when it is gone/empty). */
        bool regionSpan (int markerId, double& startSeconds, double& endSeconds) const;
        /** Busy + edit checks shared by the three exports. */
        bool exportsAllowed();
        /** Busy + edit checks shared by the scene mutations. */
        bool scenesAllowed();
        bool markerHasScene (int markerId) const;
        juce::String markerLabel (int markerId) const;
        /** The track list dialog (tracks with audio in the region pre-ticked). */
        void askTracksAndExport (int markerId, const juce::File& directory, bool stems);
        void runMultitrack (int markerId, const juce::File& directory,
                            const std::vector<int>& tracks);
        void runStems (int markerId, const juce::File& directory,
                       const std::vector<int>& tracks);
        /** Enters/leaves the "a region is rendering" state: the export buttons and
            Add/Make are disabled and the session lock is published. */
        void setRenderBusy (bool busy);

        /** Pulls the toggle + active-row highlight from the providers (cheap; called
            on the panel's timer tick and after a rebuild). */
        void syncSceneUi();
        /** P3-3 region-menu dialog actions (message thread). */
        void applyPluginSettingsToSameGroupFromRegion (int sourceMarkerId);
        void applyChainToSelectedRegionsFromRegion (int sourceMarkerId);
        bool markerIsRegion (int markerId) const;
        void reportWithWarnings (const juce::String& message,
                                 const juce::StringArray& warnings);
        /** True while a row's inline editor has the keyboard focus. */
        bool inlineEditActive() const;
        int indexOfRow (int markerId) const;
        /** F2 (review C2): scrolls the row into view, but ONLY when it is outside the
            visible window (an edit elsewhere must not make the list jump). Clamped so
            the view never goes negative or past the content. */
        void ensureRowVisible (int rowIndex);
        /** The marker ID the last authoring action added (0 when none is new). */
        int newestMarkerSince (const std::vector<int>& before) const;
        bool isTitleDragPoint (juce::Point<int> position) const noexcept;
        int edgesAt (juce::Point<int> position) const noexcept;
        static juce::MouseCursor cursorForEdges (int edges) noexcept;
        void cancelWindowGesture();

        Session& session;

        std::vector<rrs::markers::Row> rows;
        std::vector<std::unique_ptr<Row>> rowComponents;
        /** Stable identity of the selected row (engine marker ID, 0 = none). */
        int selectedId = 0;
        /** After a delete: the row index to select once the list is rebuilt (the
            marker under the removed one, or the last row). -1 = nothing pending. */
        int pendingSelectionIndex = -1;

        juce::Label statusLabel;
        juce::ToggleButton scenesToggle { tr (TextKey::Marker_ScenesToggle) };
        bool showedSceneMode = false;
        bool showedSceneRestored = false;
        int showedActiveRegion = 0;
        BrandButton addMarkerButton { tr (TextKey::Marker_AddMarkerButton), BrandButton::Style::Primary };
        BrandButton makeRegionButton { tr (TextKey::Marker_MakeRegionButton) };
        BrandButton closeButton { tr (TextKey::Common_Close) };

        juce::Viewport viewport;
        juce::Component content;
        /** Column captions area (set in `resized`, painted in `paint`). */
        juce::Rectangle<int> headerRow;
        /** Painted title band (drag handle, together with `headerRow`). */
        juce::Rectangle<int> titleBounds;

        // Window gestures (P0-2b): header drag + edge/corner resize.
        bool titleDragPending = false;
        bool titleDragActive = false;
        juce::Point<int> titleDragStartScreenPos;
        bool resizing = false;
        int resizeEdges = 0;
        int resizeStartX = 0;
        int resizeStartY = 0;
        int resizeStartWidth = 0;
        int resizeStartHeight = 0;
        juce::Point<int> resizeStartScreenPos;

        /** Session state the rows were last built from (see `refreshMarkerCache`
            in MainComponent): the identity plus the marker revision. */
        int cachedSerial = -1;
        int cachedRevision = -1;

        std::function<void (const juce::String&, bool isError)> onNotice;

        /** True while a region render is in flight (export/Add/Make stay disabled). */
        bool renderingRegion = false;

        /** Snapshot of `Session::getMixScenes()` taken ONLY in rebuildRows (never
            in paint): marker id -> hasScene, for the row badge and menu gates. */
        std::map<int, bool> markersWithScene;

        /** In-panel clipboard for Copy/Paste scene. */
        juce::String copiedSceneJson;
        int copiedSceneMarkerId = 0;
        juce::String copiedSceneLabel;

        /** Async stems batch of a region export: handle (for Cancel + progress) and the
            value the progress bar polls from the panel's timer. */
        std::shared_ptr<StemsExport::Handle> stemsHandle;
        std::unique_ptr<juce::AlertWindow> stemsProgressWindow;
        double stemsProgressValue = 0.0;

        /** P4-2 (FR-MST-4): synchronous single-region export progress dialog.
            `regionExportCancelRequested` is set from the modal Cancel button and
            polled by `ExportControl::shouldCancel`; the value backs the bar. */
        std::unique_ptr<juce::AlertWindow> regionExportProgressWindow;
        double regionExportProgressValue = 0.0;
        bool regionExportCancelRequested = false;
        juce::String regionExportStageMessage;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MarkerListPanel)
    };
}
