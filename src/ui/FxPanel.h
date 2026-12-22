// raw-radio-studio — unified FX window (C3, docs/UX_FX_WINDOW.md).
//
// A themed in-window overlay (shown by MainComponent) for one track OR one audio
// clip's FX chain:
//   * header title (`FX - TRK n name`) + Track | Clip source chips, clip combo
//     and the `N/5` clip counter,
//   * left column (260 px): the chain in engine order (built-ins first, then
//     hosted plugins), badges (Built-in / VST / AU / LV2 / Missing),
//   * right zone: the selected item's scene — built-in sliders + guidance (as
//     before), the native plugin editor embedded via the Session editor slot
//     (frame + scroll/constrainer), the "separate window" card with Embed, the
//     no-editor / creation-error / missing-plugin cards, or the empty hints,
//   * bottom: built-in type combo, Add built-in, Add plugin... (an embedded
//     modal picker), Remove, Close, status line; the `fx` panel lock is kept
//     while an offline render owns the Edit (scrim + blocker).
//
// The Session editor slot owns the embedded editor; this panel only parents the
// returned Component and removes it before releasing (destroy-before-create on
// the message thread). All edits go through the Session.
//
// UI-only; never touches the audio thread.

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>
#include <vector>

#include "studio/PluginHost.h"
#include "studio/Session.h"
#include "ui/BrandButton.h"
#include "ui/FxWindowModel.h"
#include "ui/SceneBadgeModel.h"
#include "ui/UiText.h"

namespace rrs
{
    class ParamRow;
    class ExternalParamRow;
    class FxPluginPicker;

    /// ComboBox whose items can be individually disabled (MIDI clips in the clip
    /// list); the standard ComboBox has no per-item enabled flag.
    class FxClipComboBox final : public juce::ComboBox
    {
    public:
        void clearItems();
        /** Adds an item; returns its 1-based id. */
        int addClipItem (const juce::String& text, bool enabled);
        bool isItemEnabled (int itemId) const;

        void showPopup() override;

    private:
        juce::Array<bool> enabledById;
    };

    /// The chain list: arrows move the selection, but Home/End are not swallowed
    /// (Home stays the transport's fit-all shortcut in the FX window chrome).
    class FxChainListBox final : public juce::ListBox
    {
    public:
        FxChainListBox (const juce::String& name, juce::ListBoxModel* model)
            : juce::ListBox (name, model) {}

        bool keyPressed (const juce::KeyPress& key) override
        {
            if (key.getKeyCode() == juce::KeyPress::homeKey
                || key.getKeyCode() == juce::KeyPress::endKey)
                return false;

            return juce::ListBox::keyPressed (key);
        }
    };

    /// The editor viewport's viewed component: paints the window background and
    /// the 1 px frame around the (foreign) editor bounds.
    class FxEditorHostComponent final : public juce::Component
    {
    public:
        void setEditorFrame (juce::Rectangle<int> frame);

        void paint (juce::Graphics&) override;

    private:
        juce::Rectangle<int> editorFrame;
    };

    class FxPanel final : public juce::Component,
                          public juce::SettableTooltipClient,
                          private juce::ListBoxModel,
                          private juce::ChangeListener,
                          private juce::Timer,
                          private juce::ComponentListener
    {
    public:
        static constexpr int preferredWidth = fxwin::preferredWidth;
        static constexpr int preferredHeight = fxwin::preferredHeight;
        static constexpr int minWidth = fxwin::minWidth;
        static constexpr int minHeight = fxwin::minHeight;

        FxPanel (Session&, PluginHost&);
        ~FxPanel() override;

        std::function<void()> onClose;

        /** Routes refusals/errors to the host status line too. */
        std::function<void (const juce::String& message, bool isError)> onNotice;

        /** Called when the user resizes the window by an edge/corner: the panel
            passes the FULL geometry (left/top edges keep the opposite edge
            anchored); the host clamps to the overlay area; `isFinal` (mouse-up)
            writes the geometry to the app settings. A cancelled gesture restores
            the gesture-start geometry with `isFinal == false`. */
        std::function<void (int x, int y, int width, int height, bool isFinal,
                            bool cancelled)>
            onResizeRequest;

        /** Header drag (empty title area): the host moves the window from its
            gesture-start geometry and persists on `onMoveEnd`. */
        std::function<void()> onMoveBegin;
        std::function<void (int deltaX, int deltaY)> onMoveDrag;
        std::function<void (bool cancelled)> onMoveEnd;

        /** Supplies the arrangement's selected audio clip id (or empty). Used when
            entering Clip mode / following a track change so the arrangement
            selection wins over the first audio clip. */
        std::function<juce::String()> selectedClipIdProvider;

        /** Points the panel at a track (engine index). Source is preserved; the
            clip selection is re-resolved on the next refresh. Opening a track from
            Master mode switches back to the Track source. */
        void setTrack (int trackIndex);
        int getTrackIndex() const noexcept { return trackIndex; }

        /** P2-2d: the AUTO badge of a plugin parameter row asks the host to open the
            automation lane on that exact target. `automationLaneOpenProvider` tells
            the rows whether the lane is already open on this target (armed state). */
        std::function<void (const pluginparam::Target&)> onOpenAutomationLane;
        std::function<bool (const pluginparam::Target&)> automationLaneOpenProvider;

        /** P3-2: points the panel at the MASTER plugin chain. */
        void openMaster();
        bool isMasterSource() const noexcept { return source == fxwin::Source::Master; }

        /** Resets the panel for a fresh open: source always Track, no clip/selection,
            picker closed, status cleared (owner decision — never remembered). */
        void resetForOpen();

        /** Re-reads the chain, clip list and selected effect from the Session. */
        void refresh();

        /** P3-3: in-process plugin settings / chain clipboard actions. A copy captures
            the current mix as a v3 recipe snapshot (never persisted, never undo); a
            paste applies that snapshot to a live target track (one undo + save). The
            UI opens a target-track picker for the picker actions. */
        bool copySelectedSettings();
        bool copyCurrentChain();
        /** Paste into the CURRENT scope of this window (Track / Clip / Master /
            bus return track). Cross-track is only the "To track..." picker. */
        bool pasteSettingsToCurrentScope();
        bool pasteChainToCurrentScope();
        /** Cross-track picker target helpers (explicit target track index). */
        bool pasteSettingsToTrack (int targetTrackIndex);
        bool pasteChainToTrack (int targetTrackIndex);
        bool applySelectedSettingsToTrack (int targetTrackIndex);
        bool applyCurrentChainToTrack (int targetTrackIndex);

        /** P3-4 scene context providers (owned by MainComponent -> RegionSceneController). */
        std::function<bool()> sceneModeProvider;
        std::function<int()> activeRegionProvider;
        std::function<juce::String()> baseRecipeProvider;
        std::function<bool()> sceneRestoredProvider;
        std::function<bool()> sceneDirtyProvider;

        /** Busy lock while an offline render owns the Edit: scrim + blocker over
            the editor viewport; the editor is NOT destroyed. */
        void setLocked (bool shouldBeLocked);
        bool isLocked() const noexcept { return locked; }

        /** True while the plugin picker is open (modal child). */
        bool isPickerOpen() const;

        /** True when the keyboard focus is inside the embedded native editor
            (MainComponent then leaves the keys to the plugin). */
        bool ownsEmbeddedEditorFocus() const;

        void paint (juce::Graphics&) override;
        void paintOverChildren (juce::Graphics&) override;
        void resized() override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        bool keyPressed (const juce::KeyPress&) override;

#if RRS_STUDIO_TEST_HOOKS
        struct ParamDisplayInfo
        {
            juce::String paramID;
            float rawValue = 0.0f;
            float defaultRaw = 0.0f;
        };
        /** What the built-in sliders CURRENTLY display (read-only; test only). */
        std::vector<ParamDisplayInfo> getDisplayedParametersForTest() const;
        /** P2-2d: automation row state (builtin ParamRow or external Automation row). */
        struct AutomationRowInfo
        {
            juce::String paramID;
            juce::String name;
            bool external = false;
            bool hasBadge = false;
            bool armed = false;
            bool writing = false;
            bool masterNoWrite = false;
            float normalisedValue = 0.0f;
            juce::String readout;
        };
        std::vector<AutomationRowInfo> getAutomationRowsForTest() const;
        /** P2-2d: triggers the same action as clicking a row's AUTO badge. */
        bool triggerAutomationBadgeForTest (const juce::String& paramID);
        /** P2-2d B1: drives the same row-gesture callbacks as the slider drag
            (builtin value is native raw; external value is normalised). */
        bool beginRowGestureForTest (const juce::String& paramID);
        void updateRowGestureForTest (const juce::String& paramID, float value);
        void endRowGestureForTest (const juce::String& paramID);
        void selectChainRowForTest (int row);
        bool hasExternalViewChipsForTest() const;
        bool isExternalAutomationViewForTest() const { return showingExternalAutomation(); }
        void setExternalAutomationViewForTest (bool automation);
        const pluginparam::Target& getLastOpenedAutomationTargetForTest() const
        {
            return lastOpenedAutomationTarget;
        }
        bool hasOpenedAutomationTargetForTest() const { return openedAutomationTargetValid; }
        /** Scene badge kind for every chain row (0 none, 1 added, 2 other, 3 missing). */
        std::vector<int> getSceneBadgeKindsForTest() const;
        juce::String getStatusTextForTest() const { return statusText; }
        juce::String getStatusTooltipForTest() { return statusLabel.getTooltip(); }
        bool getStatusIsErrorForTest() const noexcept { return statusIsError; }
        /** Test-only source selection + current clip id for Clip-scope tests. */
        void selectSourceForTest (fxwin::Source newSource) { switchSource (newSource); }
        juce::String getClipIdForTest() const { return clipId; }
#endif

    private:
        //==============================================================================
        // Chain list model
        int getNumRows() override;
        void paintListBoxItem (int row, juce::Graphics&, int width, int height,
                               bool rowIsSelected) override;
        void selectedRowsChanged (int lastRowSelected) override;

        void changeListenerCallback (juce::ChangeBroadcaster*) override;
        void timerCallback() override;
        void componentMovedOrResized (juce::Component&, bool wasMoved,
                                      bool wasResized) override;
        void visibilityChanged() override;

        //==============================================================================
        void rebuildChain();
        void rebuildClipChoices();
        void chooseInitialClip();
        void switchSource (fxwin::Source newSource);
        void onClipBoxChanged();

        void clearParameterRows();
        void rebuildParameters();
        void updateParameterValues();
        void syncParametersForSelection();
        void beginParameterGesture (const juce::String& paramId);
        void endParameterGesture (const juce::String& paramId);
        void applyParameterLive (const juce::String& paramId, float raw);
        void applyParameterCommit (const juce::String& paramId, float raw);

        // P2-2d: external Automation view + rows + shared badge/write helpers.
        void clearExternalParameterRows();
        void rebuildExternalParameters();
        void syncExternalParametersForSelection();
        void updateExternalParameterValues();
        void refreshAutomationRowStates();
        void applyExternalParameterLive (const juce::String& paramId, float normalised);
        void applyExternalParameterCommit (const juce::String& paramId, float normalised);
        enum class RowGestureStart { write, staticPath, refused };
        RowGestureStart beginRowGestureFor (const juce::String& paramId, bool external,
                                            const pluginparam::Target& target);
        void endRowGestureFor (const juce::String& paramId);
        void openLaneForAutomationTarget (const pluginparam::Target& target);
        bool builtinAutomationTargetForParam (const juce::String& paramId,
                                              pluginparam::Target& out) const;
        bool externalAutomationTargetForParam (const juce::String& paramId,
                                               pluginparam::Target& out) const;
        bool selectedExternalSupportsAutomation() const;
        bool showingExternalAutomation() const;
        void resetExternalViewForKey (const fxwin::EditorKey& key);
        void setExternalAutomationView (bool automation);
        bool selectedParamIsMasterPlugin() const;
        void reportNotPlayingHint();
        void reportMasterPluginNoWriteHint();

        fxwin::PanelInputs collectPanelInputs() const;
        fxwin::PanelState currentPanelState() const;
        fxwin::EditorKey selectedEditorKey() const;
        bool isSelectedExternal() const;
        bool isSelectedBuiltin() const;
        bool selectedIsMissing() const;
        bool isSelectedWindowOpen() const;
        fxwin::ChainEntry* selectedEntry();
        const fxwin::ChainEntry* selectedEntry() const;
        bool isClipResolved() const noexcept;
        juce::String selectedClipName() const;

        void updateControls();
        void updateSelectionUi();
        void syncEditorForSelection();
        void releaseEditorNow();
        void detachEmbeddedEditor();
        void layoutEditorHost();
        void layoutContent();
        void updateTooltips();

        void addBuiltin();
        void removeSelected();
        void moveSelected (int delta);
        void toggleSelectedBypass();
        void openInWindowSelected();
        void bringToFrontSelected();
        void embedSelected();
        void retryEditor();
        void selectRowAndRefresh (int row);

        void openPicker();
        void closePicker();
        juce::String insertPluginFromPicker (const juce::PluginDescription&);

        void setStatus (const juce::String& text, bool isError);
        void layoutPicker();

        // P3-3/P3-4 helpers.
        bool captureCurrentRecipe (juce::String& outJson, juce::String& error,
                                   juce::StringArray* warnings) const;
        bool makeSelectedSelector (plugintransfer::PluginSelector& selector) const;
        plugintransfer::ScopeAddress currentScopeAddress() const;
        juce::String currentScopeDisplayLabel() const;
        void showTrackTransferMenu();
        void chooseTargetTrack (const juce::String& title,
                                std::function<void (int trackIndex)> onPicked);
        void rebuildSceneBadges();
        scenebadge::Kind selectedSceneBadgeKind() const;
        void setStatusWithWarnings (const juce::String& base,
                                    const juce::StringArray& warnings, bool notifyHost);
        void setErrorStatus (const juce::String& message, bool notifyHost = true);

        bool pollNeedsRefresh();

        int edgesAt (juce::Point<int> position) const noexcept;
        static juce::MouseCursor cursorForEdges (int edges) noexcept;
        bool isTitleDragPoint (juce::Point<int> position) const noexcept;
        void cancelWindowGesture();

        //==============================================================================
        Session& session;
        PluginHost& pluginHost;

        fxwin::Source source = fxwin::Source::Track;
        int trackIndex = -1;
        juce::String clipId;
        int clipIndex = -1;

        std::vector<fxwin::ChainEntry> entries;
        int selectedRow = -1;
        int forcedSelectionRow = -2;   ///< -2 = none; else clamp into the rebuilt chain
        int chainCount = 0;            ///< caption/counter engine count (clip = engine list size)

        bool updating = false;
        bool locked = false;
        bool clipResolved = false;
        bool haveAudioClips = false;

        juce::String titleText { "FX" };
        juce::String statusText;
        bool statusIsError = false;

        // Built-in parameter rows (track or clip scope, selected built-in only).
        bool paramClipScope = false;
        bool paramMasterScope = false;
        int paramTrackIndex = -1;
        int paramClipIndex = -1;
        int paramBuiltinIndex = -1;
        juce::String paramTypeId;

        // Embedded editor slot state (the editor itself is owned by Session).
        juce::Component::SafePointer<juce::Component> embeddedEditor;
        fxwin::EditorKey editorKey;
        bool editorAttempted = false;
        bool editorFailed = false;
        bool editorHadComponent = false;
        juce::String editorErrorText;
        bool editorHostFits = true;
        int editorNativeWidth = 0;
        int editorNativeHeight = 0;
        bool windowOpenLast = false;
        bool layingOutEditor = false;

        // Window resize gesture (edge/corner) and header move gesture (P0-2).
        bool resizing = false;
        int resizeEdges = 0;   ///< overlaywin::EdgeBits
        int resizeStartX = 0;
        int resizeStartY = 0;
        int resizeStartWidth = 0;
        int resizeStartHeight = 0;
        juce::Point<int> resizeStartScreenPos;
        bool titleDragPending = false;
        bool titleDragActive = false;
        juce::Point<int> titleDragStartScreenPos;

        //==============================================================================
        FxChainListBox chainList { "fx-chain", this };
        juce::ComboBox builtinBox;
        FxClipComboBox clipBox;
        BrandButton trackChip { tr (TextKey::Common_Track), BrandButton::Style::Chip };
        BrandButton clipChip { tr (TextKey::Common_Clip), BrandButton::Style::Chip };
        BrandButton masterChip { tr (TextKey::Mixer_Master), BrandButton::Style::Chip };

        BrandButton addBuiltinButton { tr (TextKey::Fx_AddBuiltinButton), BrandButton::Style::Primary };
        BrandButton addPluginButton { tr (TextKey::Fx_AddPluginButton), BrandButton::Style::Secondary };
        BrandButton bypassButton { tr (TextKey::Fx_BypassButton), BrandButton::Style::Secondary };
        BrandButton moveUpButton { tr (TextKey::Fx_MoveUpButton), BrandButton::Style::Secondary };
        BrandButton moveDownButton { tr (TextKey::Fx_MoveDownButton), BrandButton::Style::Secondary };
        BrandButton removeButton { tr (TextKey::Common_Remove), BrandButton::Style::Secondary };
        BrandButton closeButton { tr (TextKey::Common_Close), BrandButton::Style::Secondary };

        BrandButton copySettingsButton { tr (TextKey::Fx_CopySettings), BrandButton::Style::Secondary };
        BrandButton pasteSettingsButton { tr (TextKey::Fx_PasteSettings), BrandButton::Style::Secondary };
        BrandButton copyChainButton { tr (TextKey::Fx_CopyChain), BrandButton::Style::Secondary };
        BrandButton pasteChainButton { tr (TextKey::Fx_PasteChain), BrandButton::Style::Secondary };
        BrandButton trackTransferButton { tr (TextKey::Fx_TrackTransferMenu), BrandButton::Style::Secondary };

        BrandButton openInWindowButton { tr (TextKey::Common_OpenInWindow), BrandButton::Style::Secondary };
        BrandButton bringToFrontButton { tr (TextKey::Fx_BringToFrontButton), BrandButton::Style::Secondary };
        BrandButton embedButton { tr (TextKey::Fx_EmbedButton), BrandButton::Style::Secondary };
        BrandButton retryButton { tr (TextKey::Fx_RetryButton), BrandButton::Style::Secondary };

        juce::Label statusLabel;

        // Built-in parameters.
        juce::Viewport paramViewport;
        juce::Component paramContent;
        juce::Label paramsHint;
        std::vector<std::unique_ptr<ParamRow>> paramRows;

        // P2-2d: external Automation-view rows (same viewport/content) + view state.
        std::vector<std::unique_ptr<ExternalParamRow>> externalParamRows;
        bool externalAutomationView = false;
        bool externalViewUserChoice = false;
        fxwin::EditorKey externalViewKey;
        juce::String externalViewIdentity;
        juce::String externalParamKey;
        bool externalParamMasterScope = false;
        int externalParamTrackIndex = -1;
        int externalParamPluginIndex = -1;

        // P2-2d: cached automatable catalogue for the selected builtin/external and
        // the active row write-on-move gesture.
        std::vector<Session::PluginParameterInfo> builtinAutomatable;
        pluginparam::Target rowGestureTarget;
        juce::String rowGestureParamId;
        RowGestureStart rowGestureStart = RowGestureStart::staticPath;
        bool rowGestureActive = false;
        bool rowGestureExternal = false;
        bool rowGestureWrite = false;
        bool rowGestureRefused = false;
        bool rowGestureStaticOpen = false;
        juce::int64 lastFxNotPlayingHintMs = 0;
        pluginparam::Target lastOpenedAutomationTarget;
        bool openedAutomationTargetValid = false;
        juce::Rectangle<int> viewEditorChipBounds;
        juce::Rectangle<int> viewAutomationChipBounds;

        // Editor host.
        juce::Viewport editorViewport;
        FxEditorHostComponent editorContainer;
        juce::Component editorBlocker;

        // Clip list id -> stable clip id (1-based item id -> index - 1).
        juce::StringArray clipBoxIds;

        // Target captured when the picker opens (Insert never retargets it).
        fxwin::PickerTarget pickerTarget;

        std::unique_ptr<FxPluginPicker> picker;

        // P3-4 scene badge cache (rebuilt only when the active scene / revision moves).
        struct SceneBadgeCache
        {
            bool built = false;
            int sessionSerial = -1;
            int markerRevision = -1;
            bool mode = false;
            int regionId = 0;
            bool hasActive = false;
            mixrecipe::Recipe active;
            bool hasBase = false;
            mixrecipe::Recipe base;
            juce::String baseJsonKey;
            std::vector<mixrecipe::Recipe> others;
        };

        SceneBadgeCache sceneBadgeCache;
        std::vector<scenebadge::Kind> sceneBadgeKinds;
        bool lastSceneModeForChip = false;
        bool lastSceneRestoredForChip = false;

        // Cached layout rectangles (painted chrome).
        juce::Rectangle<int> titleBounds;
        juce::Rectangle<int> titleTextBounds;
        juce::Rectangle<int> sourceHintBounds;
        juce::Rectangle<int> chainCaptionBounds;
        juce::Rectangle<int> chainListBounds;
        juce::Rectangle<int> rightBounds;
        juce::Rectangle<int> rightHeaderBounds;
        juce::Rectangle<int> rightContentBounds;
        juce::Rectangle<int> rightFooterBounds;
        juce::Rectangle<int> contentWholeBounds;
        juce::Rectangle<int> statusBounds;
        juce::Rectangle<int> sceneChipBounds;
        juce::Rectangle<int> rightSceneBadgeBounds;
        juce::Rectangle<int> counterBounds;
        juce::Rectangle<int> cardBounds;
        juce::Rectangle<int> bringToFrontBounds;
        juce::Rectangle<int> embedBounds;
        juce::Rectangle<int> retryBounds;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FxPanel)
    };
} // namespace rrs
