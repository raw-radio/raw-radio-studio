// raw-radio-studio - main window content (Epic 1).

#include "MainComponent.h"

#include "studio/AppPaths.h"
#include "studio/BuiltinEffects.h"
#include "studio/MixRecipeApply.h"
#include "ui/MixFileModel.h"
#include "ui/MasteringSettingsDialog.h"
#include "ui/ExportSettingsDialog.h"
#include "studio/UnicodeNfc.h"
#include "ui/ActionRowLayout.h"
#include "ui/SessionStatusText.h"
#include "ui/PluginTransferUiModel.h"
#include "studio/ConcertRecordSetup.h"
#include "ui/ConcertRecordDialog.h"
#include "ui/RecordHudModel.h"
#include "ui/StatusLinePolicy.h"
#include "studio/AudioImport.h"
#include "ui/BrandColours.h"
#include "ui/BrandFonts.h"
#include "ui/ClipSnap.h"
#include "ui/TimeGridSnap.h"
#include "ui/ClipWaveformDraw.h"
#include "ui/DevicePanelLayout.h"
#include "ui/HotkeyGate.h"
#include "ui/InputMenu.h"
#include "ui/StemSelection.h"
#include "ui/TrackLaneLayout.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>

#ifndef RAW_RADIO_STUDIO_VERSION
 #define RAW_RADIO_STUDIO_VERSION "0.1.9-dev"
#endif

#ifndef RAW_RADIO_STUDIO_TRACKTION_VERSION
 #define RAW_RADIO_STUDIO_TRACKTION_VERSION "unknown"
#endif

namespace rrs
{
    namespace te = tracktion;

    namespace
    {
        /** Role list for a device with `channels` inputs: the cm preset that
            matches exactly (`band-18`, `band-8`, `board-2`), otherwise generic
            `mic_1..mic_N` roles. */
        juce::StringArray defaultConcertRoles (int channels)
        {
            for (auto& presetId : ConcertSessionPlan::presetIds())
            {
                const auto roles = ConcertSessionPlan::presetRoles (presetId);

                if (roles.size() == channels)
                    return roles;
            }

            juce::StringArray roles;

            for (int i = 1; i <= juce::jmax (1, channels); ++i)
                roles.add (ConcertSessionPlan::defaultRole (i));

            return roles;
        }
    }

    namespace
    {
        /** P0.5: resolve `ui.language` before ANY UI member is constructed (the
            delegating argument runs first). The OS locale is read only here and in
            loadSettings(); library/tests keep the En default. */
        LanguageSetting loadStartupLanguageSetting()
        {
            juce::PropertiesFile::Options options;
            options.applicationName    = "raw-radio-studio";
            options.filenameSuffix     = "settings";
            options.folderName         = "raw-radio-studio";
            options.osxLibrarySubFolder = "Application Support";

            juce::PropertiesFile file (options);
            const auto setting = parseLanguageSetting (file.getValue (languageSettingKey));
            setCurrentLanguage (resolveLanguage (setting, juce::SystemStats::getUserLanguage()));
            return setting;
        }
    }

    MainComponent::MainComponent()
        : MainComponent (loadStartupLanguageSetting())
    {
    }

    MainComponent::MainComponent (LanguageSetting startupLanguage)
        : languageSetting (startupLanguage)
    {
        loadSettings();

        titleLabel.setFont (brand::uiSemiBold (18.0f));
        titleLabel.setColour (juce::Label::textColourId, brand::textPrimary);
        transportLabel.setFont (brand::monoRegular (13.0f));
        transportLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        transportLabel.setJustificationType (juce::Justification::centredLeft);
        // OWNER: errors are copied out of the status line into bug reports, so it is a
        // read-only TextEditor (mouse/keyboard selection + Cmd/Ctrl+C + right-click
        // Copy) styled to look EXACTLY like the old Label: transparent background, no
        // outline or shadow, the same font, 22 px row, text painted by colour only.
        statusLabel.setMultiLine (false);
        statusLabel.setReturnKeyStartsNewLine (false);
        statusLabel.setReadOnly (true);
        statusLabel.setPopupMenuEnabled (true);
        statusLabel.setScrollbarsShown (false);
        statusLabel.setCaretVisible (true);
        statusLabel.setJustification (juce::Justification::centredLeft);
        statusLabel.setFont (brand::uiRegular (13.0f));
        // Epic 8 phase 3a: the status row grows to 28 px (message + triad +
        // compact meter), so the single-line text gets a ~5 px top inset.
        statusLabel.setIndents (0, 5);
        statusLabel.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
        statusLabel.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        statusLabel.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
        statusLabel.setColour (juce::TextEditor::shadowColourId, juce::Colours::transparentBlack);
        statusLabel.setColour (juce::TextEditor::highlightColourId, brand::accentMuted);
        statusLabel.setColour (juce::TextEditor::highlightedTextColourId, brand::textPrimary);
        setStatusLineColour (brand::textSecondary);

        // Epic 8 phase 3a: reserve the triad zone ONCE from the widest plausible
        // value set (the strip zones never re-flow when a digit changes) and
        // seed the cached segments for the initial offline state.
        diagReservedTriadWidth = juce::GlyphArrangement::getStringWidthInt (
            brand::monoRegular (11.0f), diagnostics::formatTriad (diagnostics::worstCaseState()));
        refreshDiagnosticsStrings();

        // M1: the live take HUD has its OWN line. When it shared the status label, its
        // once-a-second repaint erased warnings before the operator could read them
        // ("engine rebuilt the audio context", "take could not be restarted", ...).
        recordHudLabel.setFont (brand::monoRegular (12.0f));
        recordHudLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        recordHudLabel.setJustificationType (juce::Justification::centredLeft);
        recordHudLabel.setTooltip (tr (TextKey::Main_RecordHudTooltip));
        addAndMakeVisible (recordHudLabel);

        selectionLabel.setFont (brand::monoRegular (11.0f));
        selectionLabel.setColour (juce::Label::textColourId, brand::textTertiary);
        selectionLabel.setJustificationType (juce::Justification::centredLeft);
        selectionLabel.setText (tr (TextKey::Main_NoRegionSelected), juce::dontSendNotification);

        addAndMakeVisible (titleLabel);
        addAndMakeVisible (meterPanel);
        addAndMakeVisible (compactMeters);
        compactMeters.setSelectedTrackProvider ([this] { return selectedTrackIndex; });
        meterPanel.setCollapsedChangedCallback ([this] (bool collapsed)
        {
            if (settings != nullptr)
            {
                settings->setValue ("meterPanelCollapsed", collapsed);
                settings->saveIfNeeded();
            }

            resized();
        });
        addAndMakeVisible (mixerPanel);
        addAndMakeVisible (referencePanel);
        referencePanel.setVisible (false);
        referencePanel.onStatus = [this] (const juce::String& message, bool isError)
        {
            showStatus (message, isError);
        };
        referencePanel.onLoadDefault = [this] { loadDefaultAbReference(); };
        referencePanel.onChooseFile = [this] { chooseAbReference(); };
        addChildComponent (inputsTracksPanel);
        inputsTracksPanel.setNoticeCallback ([this] (const juce::String& message, bool isError)
        {
            showStatus (message, isError);
        });

        // Manual collapse of the Inputs/Tracks panel (header chevron): re-lay out the
        // bottom area and persist the choice, like the mixer's collapse.
        inputsTracksPanel.onCollapsedChanged = [this] (bool)
        {
            persistUiState();
            resized();
            repaint();
        };

        // Bottom-panel tabs (studio): Mixer | Inputs. The Inputs/Tracks panel used
        // to exist ONLY in a concert session, so the owner could never reach the
        // input roles / arm / meters / Remove buttons in an ordinary project.
        for (auto* tab : { &mixerTabButton, &inputsTabButton })
        {
            tab->setClickingTogglesState (false);
            tab->setColour (juce::TextButton::buttonOnColourId, brand::accent);
            // OWNER: the ON background is the orange accent, and the LookAndFeel paints
            // the ON text in the SAME accent — orange on orange, unreadable. White on the
            // accent pill (a palette token, not a literal).
            tab->setColour (juce::TextButton::textColourOnId, brand::textPrimary);
            addAndMakeVisible (*tab);
        }

        mixerTabButton.onClick = [this] { setBottomPanel (false); };
        inputsTabButton.onClick = [this] { setBottomPanel (true); };
        addAndMakeVisible (timeline);
        // Epic 8 phase 4: the ruler's right-cluster controls drive the ONE view
        // state (`timelineView`) / snap state through the same helpers as the
        // keyboard, so buttons and hotkeys can never disagree.
        timeline.onZoomIn = [this] { timelineZoomIn(); };
        timeline.onZoomOut = [this] { timelineZoomOut(); };
        timeline.onZoomFit = [this] { timelineFit(); };
        timeline.onSnapClicked = [this] (bool showMenu, juce::Point<int> screenPosition)
        {
            if (showMenu)
                showTimeSnapMenu (screenPosition);
            else
                cycleTimeSnap();
        };
        // Epic 8 phase 5b: loop-band errors/successes surface through the existing
        // status line (errors are canonical engine text and get localised there).
        timeline.onLoopStatus = [this] (const juce::String& message, bool isError)
        {
            showStatus (message, isError);
        };
        addAndMakeVisible (transportLabel);
        addAndMakeVisible (statusLabel);
        addAndMakeVisible (selectionLabel);

        for (auto* button : { &newButton, &openButton, &concertButton, &closeButton, &saveButton,
                              &saveAsButton,
                              &importButton, &normaliseButton, &exportButton,
                              &exportRegionButton, &clearRegionButton,
                              &stemsButton, &masteringButton, &pluginsButton, &mixFileButton, &routingButton, &markupButton,
                              &fxButton,
                              &addTrackButton, &removeTrackButton,
                              &midiTrackButton, &pianoRollButton,
                              &settingsButton, &aboutButton,
                              &armButton, &recordButton, &playButton, &stopButton, &goToStartButton,
                              &monitorButton, &metronomeButton,
                              &undoButton, &redoButton, &splitClipButton, &deleteClipButton,
                              &duplicateClipButton, &loopClipButton, &crossfadeButton,
                              &stretchClipButton })
            addAndMakeVisible (*button);

        // Epic 4: the arrangement accepts keyboard editing (Delete/Split/undo...).
        setWantsKeyboardFocus (true);

        // Epic 3 overlays (hidden until their action button is pressed).
        addChildComponent (pluginBrowser);
        addChildComponent (routingPanel);
        addChildComponent (markerListPanel);
        pluginBrowser.onClose = [this] { pluginBrowser.setVisible (false); };

        // The plugin browser's Track combo follows the timeline selection (never
        // silently defaults to track 0 / the mic input), and an instrument insert
        // onto an input track spawns a separate MIDI track - select it and report
        // clearly, so the engineer knows the input path is untouched.
        pluginBrowser.selectedTrackProvider = [this] { return selectedTrackIndex; };
        pluginBrowser.onInstrumentTrackCreated = [this] (int trackIndex)
        {
            selectTrack (trackIndex);
            pluginBrowser.setTargetTrack (trackIndex);
            showStatus (tr (TextKey::Main_CreatedMidiTrackStatus,
                            { { "name", session.getTrackName (trackIndex) } }));
        };
        routingPanel.onClose = [this] { routingPanel.setVisible (false); };
        routingPanel.onOpenFx = [this] (int trackIndex) { openFxPanel (trackIndex); };

        addChildComponent (fxPanel);
        fxPanel.onClose = [this] { fxPanel.setVisible (false); };
        fxPanel.onNotice = [this] (const juce::String& message, bool isError)
        {
            showStatus (message, isError);
        };
        fxPanel.onResizeRequest = [this] (int x, int y, int width, int height, bool isFinal,
                                          bool cancelled)
        {
            fxPanelResizeRequested (x, y, width, height, isFinal, cancelled);
        };
        fxPanel.onMoveBegin = [this] { fxWindowDragStartGeometry = fxWindowGeometry; };
        fxPanel.onMoveDrag = [this] (int deltaX, int deltaY)
        {
            const auto overlay = getLocalBounds().reduced (20);
            auto moved = overlaywin::moveBy (fxWindowDragStartGeometry, deltaX, deltaY);
            const auto clamped = overlaywin::clampToOverlay (moved, overlay,
                                                             fxwin::minWidth, fxwin::minHeight);
            // Keep the user's preferred size; only the origin is clamped by the move.
            moved.x = clamped.x;
            moved.y = clamped.y;
            fxWindowGeometry = moved;
            fxPanel.setBounds (overlaywin::boundsOf (
                overlaywin::clampToOverlay (fxWindowGeometry, overlay, fxwin::minWidth,
                                            fxwin::minHeight)));
        };
        fxPanel.onMoveEnd = [this] (bool cancelled)
        {
            if (cancelled)
            {
                fxWindowGeometry = fxWindowDragStartGeometry;
                layoutFxPanel();
                return;
            }

            fxWindowPreferredSize = { fxWindowGeometry.width, fxWindowGeometry.height };
            persistFxWindowGeometry();
        };
        fxPanel.selectedClipIdProvider = [this]() -> juce::String
        {
            if (selectedTrackIndex < 0 || selectedClipIndex < 0
                || ! session.isAudioClip (selectedTrackIndex, selectedClipIndex))
                return {};

            return session.getClipId (selectedTrackIndex, selectedClipIndex);
        };
        fxPanel.onOpenAutomationLane = [this] (const pluginparam::Target& target)
        {
            openAutomationLaneForPluginParameter (target.master, target.trackIndex, target);
        };
        fxPanel.automationLaneOpenProvider = [this] (const pluginparam::Target& target)
        {
            return isAutomationLaneOpenForPluginParameter (target);
        };

        // P2-2d: FX parameter picker overlay (child of the arrangement; positioned
        // under the lane's `FX v` chip). Its buttons/rows call back into the lane.
        addChildComponent (automationFxPicker);
        automationFxPicker.onChoose = [this] (const pluginparam::Target& target)
        {
            chooseFxPickerTarget (target);
        };
        automationFxPicker.onClose = [this] { closeFxPicker(); };

        // Epic 9 markup: the overlay authors markers/regions; refusals and invalid
        // inline edits go to the status line (the same channel the Inputs panel uses).
        markerListPanel.onClose = [this] { markerListPanel.setVisible (false); };
        markerListPanel.onOpenMasteringSettings = [this] { openMasteringSettings(); };
        markerListPanel.onOpenExportSettings = [this] { openExportSettings(); };
        markerListPanel.setNoticeCallback ([this] (const juce::String& message, bool isError)
                                          { showStatus (message, isError); });
        markerListPanel.onMoveBegin = [this]
        {
            markupWindowDragStartGeometry = markupWindowGeometry;
        };
        markerListPanel.onMoveDrag = [this] (int deltaX, int deltaY)
        {
            const auto overlay = getLocalBounds().reduced (20);
            auto moved = overlaywin::moveBy (markupWindowDragStartGeometry, deltaX, deltaY);
            const auto clamped = overlaywin::clampToOverlay (
                moved, overlay, MarkerListPanel::minWidth, MarkerListPanel::minHeight);
            moved.x = clamped.x;
            moved.y = clamped.y;
            markupWindowGeometry = moved;
            markerListPanel.setBounds (overlaywin::boundsOf (
                overlaywin::clampToOverlay (markupWindowGeometry, overlay,
                                            MarkerListPanel::minWidth,
                                            MarkerListPanel::minHeight)));
        };
        markerListPanel.onMoveEnd = [this] (bool cancelled)
        {
            if (cancelled)
            {
                markupWindowGeometry = markupWindowDragStartGeometry;
                layoutMarkupPanel();
                return;
            }

            persistMarkupWindowGeometry();
        };
        markerListPanel.onResizeRequest = [this] (int x, int y, int width, int height,
                                                  bool isFinal, bool cancelled)
        {
            markupWindowResizeRequested (x, y, width, height, isFinal, cancelled);
        };

        // Owner request 2026-12-14: the Markup row can render its region. Two
        // `EditRenderer`s on one Edit share the in-process plugins, so every render is
        // SERIALISED through `anyExportBusy()`: the panel asks before it starts, and it
        // owns only its own flag (it can never clear somebody else's render).
        markerListPanel.canStartRender = [this]
        {
            if (anyExportBusy())
                return false;

            // A transient bus-listen routes outputs away from the main mix; lift it
            // before any render reads the Edit.
            session.clearCueMixListening();
            return true;
        };
        markerListPanel.onRenderBusy = [this] (bool busy)
        {
            // The active region's pending scene edits are written BEFORE the render
            // takes the Edit (the controller is paused while any render is busy).
            if (busy)
                flushRegionScenes();

            regionExportInProgress = busy;
            refreshTransportUi();
            repaint();
        };

        // The Markup row's "Export multitrack…"/"Export stems…" pick a folder first; the
        // remembered directory lives with the other export dialogs (LastDirectoryStore).
        markerListPanel.chooseDirectory = [this] (const juce::String& title,
                                                  std::function<void (const juce::File&)> onChosen)
        {
            auto startDir = lastDirectories != nullptr
                                ? lastDirectories->getDirectory (
                                      LastDirectoryStore::Kind::exportStems,
                                      juce::File::getSpecialLocation (
                                          juce::File::userDocumentsDirectory))
                                : juce::File::getSpecialLocation (
                                      juce::File::userDocumentsDirectory);

            auto chooser = std::make_shared<juce::FileChooser> (title, startDir, juce::String());

            chooser->launchAsync (juce::FileBrowserComponent::openMode
                                      | juce::FileBrowserComponent::canSelectDirectories,
                                  [this, chooser, onChosen] (const juce::FileChooser& fc)
                                  {
                                      const auto result = fc.getResult();

                                      if (result == juce::File())
                                          return;

                                      if (lastDirectories != nullptr)
                                          lastDirectories->rememberDirectory (
                                              LastDirectoryStore::Kind::exportStems, result);

                                      if (onChosen != nullptr)
                                          onChosen (result);
                                  });
        };

        // Live region scenes (R7): the controller owns the mode, the active region and
        // the auto-save; the panel only shows the toggle/badge and forwards the clicks.
        // Nothing mutates the Edit while a render owns it (`anyExportBusy`).
        sceneController.onNotice = [this] (const juce::String& message, bool isError)
        {
            showStatus (message, isError);
        };
        sceneController.isBusy = [this] { return anyExportBusy(); };

        markerListPanel.sceneModeProvider = [this] { return sceneController.isSceneModeEnabled(); };
        markerListPanel.activeRegionProvider = [this] { return sceneController.getActiveRegionId(); };
        markerListPanel.sceneRestoredProvider = [this] { return scenesFollowRegionsRestored; };

        fxPanel.sceneModeProvider = [this] { return sceneController.isSceneModeEnabled(); };
        fxPanel.activeRegionProvider = [this] { return sceneController.getActiveRegionId(); };
        fxPanel.baseRecipeProvider = [this] { return sceneController.getBaseRecipeJson(); };
        fxPanel.sceneRestoredProvider = [this] { return scenesFollowRegionsRestored; };
        fxPanel.sceneDirtyProvider = [this] { return sceneController.hasUnsavedSceneEdits(); };

        markerListPanel.onSceneModeToggled = [this] (bool shouldEnable)
        {
            juce::String error;
            const bool ok = sceneController.setSceneModeEnabled (shouldEnable, error);
            automationCacheDirty = true;   // P2-2d: a scene mode change (or restore) invalidates lane curve caches
            if (ok)
                scenesFollowRegionsRestored = false;

            if (! ok && error.isNotEmpty())
                showStatus (error, true);

            // P0-3: persist only an actually applied toggle; a failed capture keeps the
            // previous preference/checkbox state and surfaces the notice.
            if (ok)
            {
                scenesFollowRegionsPreference = sceneController.isSceneModeEnabled();

                if (settings != nullptr)
                {
                    settings->setValue (
                        regionscenes::followRegionsSettingKey,
                        regionscenes::serializeFollowRegionsSetting (
                            scenesFollowRegionsPreference));
                    settings->saveIfNeeded();
                }
            }

            refreshTransportUi();
            fxPanel.repaint();
            markerListPanel.repaint();
            repaint();
        };

        markerListPanel.onRegionRowSelected = [this] (int markerId)
        {
            juce::String error;

            if (! sceneController.switchToRegion (markerId, error) && error.isNotEmpty())
                showStatus (error, true);

            // P2-2d: a scene switch applies with persist=false (no change message), so
            // the open automation lanes must be invalidated explicitly.
            automationCacheDirty = true;
            clearAutomationSelection();
            refreshAutomationLaneCaches();
            repaint();
        };

        markerListPanel.onSceneActionDone = [this]
        {
            sceneController.noteExternalStateChange();
            automationCacheDirty = true;
            refreshAutomationLaneCaches();
            repaint();
        };

        // Epic 5 piano-roll editor overlay.
        addChildComponent (pianoRoll);
        pianoRoll.onClose = [this] { pianoRoll.setVisible (false); };

        addAndMakeVisible (countInBox);
        addAndMakeVisible (midiInputLabel);
        addAndMakeVisible (midiInputBox);

        midiInputLabel.setText (tr (TextKey::Main_MidiInLabel), juce::dontSendNotification);
        midiInputLabel.setFont (brand::uiRegular (12.0f));
        midiInputLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        midiInputLabel.setJustificationType (juce::Justification::centredRight);
        midiInputBox.setTooltip (tr (TextKey::Main_MidiInTooltip));
        midiInputBox.onChange = [this]
        {
            session.setSelectedMidiInput (midiInputBox.getText());
            refreshTransportUi();
        };

        // Transport-left "Count-in" caption so the combo next to the Click
        // button is unambiguous (the owner found the bare combo unclear). The
        // label is themed like the other transport chrome.
        countInLabel.setText (tr (TextKey::Main_CountInLabel), juce::dontSendNotification);
        countInLabel.setFont (brand::uiRegular (12.0f));
        countInLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        countInLabel.setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (countInLabel);

        buildTransportUi();

        // Arm, Monitor and Click are toggle chips with distinct on-states so each
        // reads as exactly one state (BUG B): arm uses the brand accent, monitor
        // the success tint, click the warning tint. Without on-colours a Chip
        // toggle looked identical on and off.
        armButton.setOnColours (brand::accentMuted, brand::accent, brand::accent);
        monitorButton.setOnColours (brand::success.withAlpha (0.25f), brand::success, brand::success);
        metronomeButton.setOnColours (brand::warning.withAlpha (0.25f), brand::warning, brand::warning);

        // Icon-only action buttons (owner request): no text labels, each with a
        // hover tooltip describing the action. 32x32 squares in the action row.
        newButton.setIconName ("file-plus");
        newButton.setIconOnly (true);
        newButton.setTooltip (tr (TextKey::Main_NewSessionTip));
        openButton.setIconName ("folder-open");
        openButton.setIconOnly (true);
        openButton.setTooltip (tr (TextKey::Main_OpenSessionTip));
        // Epic 9: concert-master import (read-only). Kept as its own action so a
        // cm project is never confused with a `.tracktionedit` session.
        concertButton.setIconName ("waveform");
        concertButton.setIconOnly (true);
        concertButton.setTooltip (tr (TextKey::Main_ConcertSessionTip));
        saveButton.setIconName ("floppy-disk");
        saveButton.setIconOnly (true);
        saveButton.setTooltip (tr (TextKey::Main_SaveSessionTip));
        saveAsButton.setIconName ("floppy-disk-back");
        saveAsButton.setIconOnly (true);
        saveAsButton.setTooltip (tr (TextKey::Main_SaveSessionAsTip));
        closeButton.setIconName ("x");
        closeButton.setIconOnly (true);
        closeButton.setTooltip (tr (TextKey::Main_CloseSessionTip));
        importButton.setIconName ("upload-simple");
        importButton.setIconOnly (true);
        importButton.setTooltip (tr (TextKey::Main_ImportTip));
        // Export keeps its primary (accent) styling, now icon-only.
        exportButton.setIconName ("download-simple");
        exportButton.setIconOnly (true);
        exportButton.setTooltip (tr (TextKey::Main_ExportTip));

        // FR-EXP-2: export just the selected region; Clear drops the selection.
        exportRegionButton.setIconName ("download-simple");
        exportRegionButton.setIconOnly (true);
        exportRegionButton.setTooltip (tr (TextKey::Main_ExportRegionTip));
        clearRegionButton.setIconName ("x");
        clearRegionButton.setIconOnly (true);
        clearRegionButton.setTooltip (tr (TextKey::Main_ClearRegionTip));

        // Epic 3: plugin browser, routing/cue mixes, stems export. Export stems is
        // the one action whose function is not obvious from an icon, so it keeps a
        // visible text label (owner could not find it as an icon-only button).
        pluginsButton.setIconName ("waveform");
        pluginsButton.setIconOnly (true);
        pluginsButton.setTooltip (tr (TextKey::Main_PluginsTip));
        mixFileButton.setIconName ("copy");
        mixFileButton.setIconOnly (true);
        mixFileButton.setTooltip (tr (TextKey::MixFile_MenuTip));
        routingButton.setIconName ("headphones");
        routingButton.setIconOnly (true);
        routingButton.setTooltip (tr (TextKey::Main_RoutingTip));
        fxButton.setIconName ("arrows-horizontal");
        fxButton.setIconOnly (true);
        fxButton.setTooltip (tr (TextKey::Main_FxTip));
        // Epic 9 markup: the marker/region list. The ruler keeps seek/scrub and
        // Shift+drag selection; this is where markup is authored and edited.
        markupButton.setIconName ("bookmark-simple");
        markupButton.setIconOnly (true);
        markupButton.setTooltip (tr (TextKey::Main_MarkupTip));
        stemsButton.setIconName ("download-simple");
        stemsButton.setTooltip (tr (TextKey::Main_StemsTip));
        masteringButton.setIconName ("sliders-horizontal");
        masteringButton.setIconOnly (true);
        masteringButton.setTooltip (tr (TextKey::Main_MasteringTip));

        // Utility buttons are icon-only too (owner request): the action row no
        // longer overflows once Normalize / Add track / Remove track drop their
        // text, and the row matches the icon-only session buttons.
        normaliseButton.setIconName ("waveform");
        normaliseButton.setIconOnly (true);
        normaliseButton.setTooltip (tr (TextKey::Main_NormaliseTip));
        addTrackButton.setIconName ("plus");
        addTrackButton.setIconOnly (true);
        addTrackButton.setTooltip (tr (TextKey::Main_AddTrackTip));
        removeTrackButton.setIconName ("trash");
        removeTrackButton.setIconOnly (true);
        removeTrackButton.setTooltip (tr (TextKey::Main_RemoveTrackTip));

        // Epic 5: add an instrument (MIDI) track and open the piano-roll editor.
        midiTrackButton.setIconName ("waveform");
        midiTrackButton.setIconOnly (true);
        midiTrackButton.setTooltip (tr (TextKey::Main_MidiTrackTip));
        pianoRollButton.setIconName ("metronome");
        pianoRollButton.setIconOnly (true);
        pianoRollButton.setTooltip (tr (TextKey::Main_PianoRollTip));

        settingsButton.setIconName ("gear-six");
        settingsButton.setIconOnly (true);
        settingsButton.setTooltip (tr (TextKey::Common_Settings));
        aboutButton.setIconName ("info");
        aboutButton.setIconOnly (true);
        aboutButton.setTooltip (tr (TextKey::Main_AboutTitle));

        // Icon-only transport: square, each with a hover tooltip. Record is a
        // little larger to keep its emphasis; the rest are 36x36 (>= 32x32).
        armButton.setIconName ("record");
        armButton.setIconOnly (true, 36);
        armButton.setTooltip (tr (TextKey::Main_ArmTip));
        recordButton.setIconName ("record");
        recordButton.setIconOnly (true, 40);
        recordButton.setTooltip (tr (TextKey::Main_RecordTip));
        playButton.setIconName ("play");
        playButton.setIconOnly (true, 36);
        playButton.setTooltip (tr (TextKey::Main_PlayTip));
        stopButton.setIconName ("stop");
        stopButton.setIconOnly (true, 36);
        stopButton.setTooltip (tr (TextKey::Main_StopTip));
        goToStartButton.setIconName ("skip-back");
        goToStartButton.setIconOnly (true, 36);
        goToStartButton.setTooltip (tr (TextKey::Main_StartTip));
        monitorButton.setIconName ("headphones");
        monitorButton.setIconOnly (true, 36);
        monitorButton.setTooltip (tr (TextKey::Main_MonitorTip));

        metronomeButton.setIconName ("metronome");
        metronomeButton.setIconOnly (true, 36);
        metronomeButton.setTooltip (tr (TextKey::Main_MetronomeTip));
        countInBox.setTooltip (tr (TextKey::Main_CountInBoxTip));
        countInLabel.setTooltip (tr (TextKey::Main_CountInLabelTip));

        // --- Epic 8 phase 1a: sidebar, lane scrollbar, lane-height preset --------
        // The device panel now lives inside the sidebar's «Device» section; the
        // section re-lays out when the panel's error state changes its height.
        devicePanel.onLayoutChanged = [this] { resized(); repaint(); };

        sidebarPanel.channelsSummaryProvider = [this] { return channelsSummaryText(); };
        sidebarPanel.statusTextProvider     = [this] { return statusText(); };
        // Live drag frames: re-layout + repaint only. Committing to disk happens
        // on mouse-up / on a toggle via onStateChanged (spec §1.7).
        sidebarPanel.onLayoutChanged        = [this] { resized(); repaint(); };
        sidebarPanel.onStateChanged         = [this] { persistUiState(); resized(); repaint(); };
        addAndMakeVisible (sidebarPanel);

        // The mixer's manual collapse (header click) re-lays out the bottom row
        // and persists the state; the auto-hide-by-height fallback in resized()
        // still takes priority when the window is too short.
        mixerPanel.onCollapsedChanged = [this] { persistUiState(); resized(); repaint(); };
        // The mixer routes e.g. "why can't I arm this?" to the status line (RT-4 M2).
        mixerPanel.onStatus = [this] (const juce::String& message, bool isError) { showStatus (message, isError); };
        mixerPanel.onOpenFx = [this] (int trackIndex) { openFxPanel (trackIndex); };
        mixerPanel.onOpenMasterFx = [this] { openMasterFxPanel(); };
        mixerPanel.onToggleTrackAutomationLane = [this] (int trackIndex)
        {
            toggleAutomationLaneForTrack (trackIndex);
        };
        mixerPanel.onToggleMasterAutomationLane = [this] { toggleMasterAutomationLane(); };
        mixerPanel.onOpenBuses = [this]
        {
            if (session.getEdit() == nullptr)
                return;

            routingPanel.refresh();
            toggleOverlay (routingPanel);
        };

        // Owner decision R-B: the lane-height switcher is a compact icon-dropdown
        // at the right edge of the edit row (not inside the sidebar).
        heightPresetButton.setIconName ("arrows-horizontal");
        heightPresetButton.setIconOnly (true, 32);
        heightPresetButton.setTooltip (tr (TextKey::Main_HeightTip));
        heightPresetButton.onClick = [this] { showHeightPresetMenu(); };
        addAndMakeVisible (heightPresetButton);

        // WV-2: the clip-waveform view switcher sits next to the height switcher
        // (same compact icon-dropdown pattern, owner R-B). Drawing only.
        waveformButton.setIconName ("waveform");
        waveformButton.setIconOnly (true, 32);
        waveformButton.setTooltip (tr (TextKey::Main_WaveformTip));
        waveformButton.onClick = [this] { showWaveformMenu(); };
        addAndMakeVisible (waveformButton);

        // One vertical scrollbar for the track lanes (replaces the old
        // compress-to-1-px behaviour when many tracks share a short window).
        laneScrollBar = std::make_unique<juce::ScrollBar> (true);
        laneScrollBar->setAutoHide (false);
        laneScrollBar->setColour (juce::ScrollBar::thumbColourId, brand::bgElevated);
        laneScrollBar->setColour (juce::ScrollBar::trackColourId, brand::bgWindow);
        laneScrollBar->setColour (juce::ScrollBar::backgroundColourId, brand::bgWindow);
        laneScrollBar->addListener (this);
        addAndMakeVisible (*laneScrollBar);
        laneScrollBar->setVisible (false);

        // Shorter labels (the "Count-in: " prefix was redundant with the
        // tooltip and made the combo wider than the transport row could spare
        // at the minimum window size).
        countInBox.addItem (tr (TextKey::Main_CountInOff),     (int) te::Edit::CountIn::none + 1);
        countInBox.addItem (tr (TextKey::Main_CountIn1Beat),  (int) te::Edit::CountIn::oneBeat + 1);
        countInBox.addItem (tr (TextKey::Main_CountIn2Beats), (int) te::Edit::CountIn::twoBeat + 1);
        countInBox.addItem (tr (TextKey::Main_CountIn1Bar),   (int) te::Edit::CountIn::oneBar + 1);
        countInBox.addItem (tr (TextKey::Main_CountIn2Bars),  (int) te::Edit::CountIn::twoBar + 1);

        newButton.onClick       = [this] { newSession(); };
        openButton.onClick      = [this] { openSession(); };
        concertButton.onClick   = [this] { showConcertMenu(); };
        closeButton.onClick     = [this] { closeSession(); };
        saveButton.onClick      = [this] { saveSession(); };
        saveAsButton.onClick    = [this] { saveSessionAs(); };
        importButton.onClick    = [this] { importAudioFile(); };
        normaliseButton.onClick = [this]
        {
            if (anyExportBusy() || session.getEdit() == nullptr)
                return;

            Session::NormaliseResult result;

            if (session.normaliseLatestTake (-1.0f, &result))
            {
                if (result.clamped)
                    showStatus (tr (TextKey::Main_NormalisedClamped,
                                    { { "gain", juce::String (result.appliedGainDb, 1) },
                                      { "peak", juce::String (result.achievedPeakDb, 1) } }));
                else
                    showStatus (tr (TextKey::Main_NormalisedToMinus1));
            }
            else
            {
                showStatus (session.getLastError(), true);
            }

            refreshTransportUi();
        };
        exportButton.onClick    = [this] { exportSession(); };
        exportRegionButton.onClick = [this] { exportRegion(); };
        clearRegionButton.onClick = [this]
        {
            session.clearSelection();
            refreshTransportUi();
        };
        stemsButton.onClick     = [this] { exportStems(); };
        masteringButton.onClick = [this] { openMasteringSettings(); };
        mixFileButton.onClick   = [this] { showMixFileMenu(); };
        pluginsButton.onClick   = [this]
        {
            if (session.getEdit() == nullptr)
                return;

            if (! pluginBrowser.isVisible())
                pluginBrowser.refresh();

            toggleOverlay (pluginBrowser);
        };
        routingButton.onClick   = [this]
        {
            if (session.getEdit() == nullptr)
                return;

            if (! routingPanel.isVisible())
                routingPanel.refresh();

            toggleOverlay (routingPanel);
        };
        fxButton.onClick = [this]
        {
            openFxPanel (selectedTrackIndex >= 0 ? selectedTrackIndex : 0);
        };
        markupButton.onClick = [this]
        {
            if (session.getEdit() == nullptr)
                return;

            if (! markerListPanel.isVisible())
                markerListPanel.refresh();

            toggleOverlay (markerListPanel);
        };
        addTrackButton.onClick  = [this]
        {
            if (anyExportBusy())
                return;

            const auto index = session.addAudioTrack();

            if (index < 0)
            {
                showStatus (sessionRefusalText (session), true);
            }
            else
            {
                const auto name = session.getTrackName (index);

                // RT-2b D1: do not paper over a missing input with a plain success
                // message - surface the concrete reason on the status line.
                const auto problem = session.getTrackInputProblem (index);

                if (problem.isNotEmpty())
                    showStatus (tr (TextKey::Main_AddedTrackProblem,
                                    { { "n", juce::String (index + 1) }, { "name", name },
                                      { "problem", localizeEngineMessage (problem) } }),
                                true);
                else
                    showStatus (tr (TextKey::Main_AddedTrackOk,
                                    { { "n", juce::String (index + 1) }, { "name", name },
                                      { "tracks", juce::String (session.getNumAudioTracks()) } }));

                // OWNER: the new track must appear in the Inputs/Tracks panel at once.
                // `addAudioTrack` now syncs the model (a re-pointed row alone would not
                // add one), and the panel rebuilds its rows from that model here.
                inputsTracksPanel.refreshStructure();
            }

            refreshTransportUi();
        };
        removeTrackButton.onClick = [this]
        {
            if (anyExportBusy())
                return;

            // Remove the *selected* track (any track, not just the last): a track
            // is selected by clicking its lane header even when it has no clips.
            // With no selection, fall back to the last track. The same helper backs
            // the right-click menu and the Cmd/Ctrl+Delete hotkey (RT-9).
            const auto numTracks = session.getNumAudioTracks();
            const int target = (selectedTrackIndex >= 0 && selectedTrackIndex < numTracks)
                                   ? selectedTrackIndex
                                   : numTracks - 1;
            deleteTrackAt (target);
        };
        settingsButton.onClick  = [this] { showSettings(); };
        aboutButton.onClick     = [this] { showAbout(); };

        // Epic 5: add a MIDI/instrument track.
        midiTrackButton.onClick = [this]
        {
            if (anyExportBusy() || session.getEdit() == nullptr)
                return;

            const auto index = session.addMidiTrack();

            if (index < 0)
            {
                showStatus (session.getLastError(), true);
            }
            else
            {
                selectTrack (index);
                showStatus (tr (TextKey::Main_AddedMidiTrack,
                                { { "name", session.getTrackName (index) } }));
            }

            refreshMidiInputs();
            refreshTransportUi();
        };

        pianoRollButton.onClick = [this] { openPianoRoll(); };

        devicePanel.onDeviceChanged = [this]
        {
            // The panel is disabled during export; guard the callback too so an
            // unsolicited device-manager change cannot race the render thread.
            if (anyExportBusy())
                return;

            session.reconfigureInputs();
            refreshTransportUi();
        };

        session.addChangeListener (this);

        setSize (1200, 900);
        // Single clock for the whole arrangement (see timerCallback): the ruler
        // and the lanes are both repainted from this timer, so their playhead
        // lines move in lockstep.
        startTimerHz (30);

        refreshTransportUi();
        runStartupRecovery();
    }

    MainComponent::~MainComponent()
    {
        rrs::transferui::clearClipboard();
        stopTimer();
        session.removeChangeListener (this);

        if (laneScrollBar != nullptr)
            laneScrollBar->removeListener (this);

        // A render holds a raw `Edit*` on a background thread. Cancel and join it
        // before `session` (a member declared before `exportHandle`) is destroyed,
        // otherwise the render thread can touch a freed Edit.
        ++wavExportRequestId;

        if (wavExportProgressWindow != nullptr)
        {
            wavExportProgressWindow->exitModalState (1);
            wavExportProgressWindow.reset();
        }

        if (exportHandle != nullptr)
        {
            exportHandle->cancel();
            exportHandle.reset();
        }

        if (stemsHandle != nullptr)
        {
            stemsHandle->cancel();
            stemsHandle.reset();
        }

        // Cancelling skips the export completion callback, and it also invalidates
        // WavExport's own deferred metronome restore (shared liveness token), so
        // restore the click here (FR-EXP-1) rather than leaving it silently off.
        if (exportMetronomeWasEnabled)
            session.setMetronomeEnabled (true);

        // D7: a debounced view write must not be lost when the app closes.
        if (timelinePersistPending)
            persistTimelineView();

        saveSettings();
    }

    //==============================================================================
    void MainComponent::buildTransportUi()
    {
        armButton.setClickingTogglesState (true);
        monitorButton.setClickingTogglesState (true);
        metronomeButton.setClickingTogglesState (true);

        armButton.onClick = [this]
        {
            if (anyExportBusy())
                return;

            // Arm the selected lane when one is selected (input or MIDI); fall
            // back to the first armable track otherwise so Arm does not error
            // when a playback-only backing track is selected (Epic 1 single-track
            // flow).
            const int target = armTargetTrack();

            if (! session.setTrackArmed (target, armButton.getToggleState()))
                showStatus (sessionRefusalText (session), true);

            // Re-derive the chip from the session immediately: if the session
            // rejected the change, the button must not keep a stale on-state.
            refreshTransportUi();
        };

        monitorButton.onClick = [this]
        {
            if (anyExportBusy())
                return;

            const bool wantOn = monitorButton.getToggleState();

            // SAFETY (P0): monitoring live mics into the computer's built-in
            // speakers is the feedback recipe (owner: "generated signal in the left
            // speaker"). Require an explicit confirmation first.
            if (wantOn && audio.isBuiltInSpeakersOutput())
            {
                juce::Component::SafePointer<MainComponent> safeThis (this);

                juce::AlertWindow::showOkCancelBox (
                    juce::MessageBoxIconType::WarningIcon,
                    tr (TextKey::Main_SpeakersDialogTitle),
                    tr (TextKey::Main_SpeakersDialogText),
                    tr (TextKey::Main_Continue), tr (TextKey::Common_Cancel), nullptr,
                    juce::ModalCallbackFunction::create ([safeThis] (int result)
                    {
                        if (safeThis == nullptr)
                            return;

                        const bool ok = result == 1
                            && safeThis->session.setMonitoringEnabled (true,
                                                                       /*confirmSpeakers=*/true);
                        safeThis->monitorButton.setToggleState (
                            safeThis->session.isMonitoringEnabled(), juce::dontSendNotification);

                        if (result == 1 && ! ok)
                            safeThis->showStatus (safeThis->session.getLastError(), true);

                        safeThis->refreshTransportUi();
                    }));

                monitorButton.setToggleState (session.isMonitoringEnabled(),
                                              juce::dontSendNotification);
                return;
            }

            if (! session.setMonitoringEnabled (wantOn))
            {
                monitorButton.setToggleState (session.isMonitoringEnabled(),
                                              juce::dontSendNotification);

                // Never a silent no-op: say why (playback-only session / no input).
                showStatus (session.getLastError().isNotEmpty()
                                ? session.getLastError()
                                : tr (TextKey::Main_MonitoringUnavailable),
                            true);
            }

            // SAFETY (P0): monitor ON + one device for in and out = feedback loop.
            if (session.isMonitoringEnabled() && session.isMonitorFeedbackRisk())
                showStatus (tr (TextKey::Main_MonitoringSameDevice), true);

            // Single source of truth is the session, never the local toggle.
            refreshTransportUi();
        };

        metronomeButton.onClick = [this]
        {
            if (anyExportBusy())
                return;

            session.setMetronomeEnabled (metronomeButton.getToggleState());
        };

        countInBox.onChange = [this]
        {
            if (anyExportBusy())
                return;

            const auto mode = (te::Edit::CountIn) juce::jmax (0, countInBox.getSelectedId() - 1);
            session.setCountInMode (mode);

            // Immediate feedback so the control's effect is obvious even before
            // the next record pass: count-in is a *record* feature.
            if (mode == te::Edit::CountIn::none)
                showStatus (tr (TextKey::Main_CountInOffStatus));
            else
                showStatus (tr (TextKey::Main_CountInStatus,
                                { { "n", juce::String (session.getCountInBeats()) } }));

            refreshTransportUi();
        };

        recordButton.onClick = [this]
        {
            requestRecord();
        };

        playButton.onClick = [this]
        {
            if (anyExportBusy())
                return;

            // Never a silent Play: without an open audio device nothing can sound
            // and no meter can move, so say it instead of leaving the user guessing.
            if (! session.isPlaying() && ! audio.hasActiveDevice())
            {
                showStatus (tr (TextKey::Main_AudioNotRunning)
                            + localizeEngineMessage (audio.getLastError()),
                        true);
                return;
            }

            if (session.isPlaying())
                session.pause(); // pause in place; Stop holds too, Start returns to 0
            else
                session.play();

            refreshTransportUi();
        };

        stopButton.onClick = [this]
        {
            if (anyExportBusy())
                return;

            session.stop();
            refreshTransportUi();
        };

        goToStartButton.onClick = [this]
        {
            if (anyExportBusy())
                return;

            session.goToStart();
            refreshTransportUi();
        };

        // Epic 4 arrangement edit actions. Icon-only now (owner request: the edit
        // row matches the icon-only action/transport rows). Each button keeps the
        // same tooltip as before so the action stays discoverable on hover; the
        // underlying text label is retained only as the button's accessible name
        // (`paintButton` draws the glyph alone when `iconOnly` is set).
        undoButton.setIconName ("arrow-counter-clockwise");
        undoButton.setIconOnly (true);
        undoButton.setTooltip (tr (TextKey::Main_UndoTip));
        redoButton.setIconName ("arrow-clockwise");
        redoButton.setIconOnly (true);
        redoButton.setTooltip (tr (TextKey::Main_RedoTip));
        splitClipButton.setIconName ("scissors");
        splitClipButton.setIconOnly (true);
        splitClipButton.setTooltip (tr (TextKey::Main_SplitTip));
        deleteClipButton.setIconName ("trash");
        deleteClipButton.setIconOnly (true);
        deleteClipButton.setTooltip (tr (TextKey::Main_DeleteClipTip));
        duplicateClipButton.setIconName ("copy");
        duplicateClipButton.setIconOnly (true);
        duplicateClipButton.setTooltip (tr (TextKey::Main_DuplicateTip));
        loopClipButton.setIconName ("repeat");
        loopClipButton.setIconOnly (true);
        loopClipButton.setTooltip (tr (TextKey::Main_LoopTip));
        crossfadeButton.setIconName ("arrows-left-right");
        crossfadeButton.setIconOnly (true);
        crossfadeButton.setTooltip (tr (TextKey::Main_CrossfadeTip));
        stretchClipButton.setIconName ("arrows-horizontal");
        stretchClipButton.setIconOnly (true);
        stretchClipButton.setTooltip (tr (TextKey::Main_StretchTip));

        undoButton.onClick = [this] { undoEdit(); };
        redoButton.onClick = [this] { redoEdit(); };
        splitClipButton.onClick = [this] { splitSelectedAtPlayhead(); };
        deleteClipButton.onClick = [this] { deleteSelectedClip(); };
        duplicateClipButton.onClick = [this] { duplicateSelectedClip(); };
        loopClipButton.onClick = [this] { loopSelectedClip(); };
        crossfadeButton.onClick = [this] { crossfadeSelectedClip(); };
        stretchClipButton.onClick = [this] { stretchSelectedClip(); };

        refreshEditButtons();
    }

    void MainComponent::refreshTransportUi()
    {
        const bool hasEdit = session.getEdit() != nullptr;

        // While a render holds the `Edit*`, nothing may replace or mutate it:
        // New/Open would reset the Edit (use-after-free on the render thread)
        // and the transport/Save would race it. Disable them all for the duration.
        const bool busy = anyExportBusy();

        // While a render holds the `Edit*`, the device panel must be inert:
        // applying a device change runs session.reconfigureInputs(), which
        // mutates the Edit concurrently with the render thread. Disabling the
        // panel (children included) also blocks Rescan/Apply/combo changes.
        devicePanel.setEnabled (! busy);

        for (auto* button : { &saveButton, &saveAsButton, &importButton, &normaliseButton, &exportButton,
                              &exportRegionButton, &clearRegionButton,
                              &stemsButton, &masteringButton, &pluginsButton, &mixFileButton, &routingButton, &markupButton,
                              &fxButton,
                              &armButton, &recordButton, &playButton, &stopButton, &goToStartButton,
                              &monitorButton, &metronomeButton })
            button->setEnabled (hasEdit && ! busy);

        fxButton.setEnabled (hasEdit && ! busy && session.getNumAudioTracks() > 0);

        // FR-EXP-2: region actions require a live selection.
        exportRegionButton.setEnabled (hasEdit && ! busy && session.hasSelection());
        clearRegionButton.setEnabled (hasEdit && ! busy && session.hasSelection());

        // The overlays must not linger over a session they no longer describe.
        if (! hasEdit)
        {
            pluginBrowser.setVisible (false);
            routingPanel.setVisible (false);
            fxPanel.setVisible (false);
            pianoRoll.setVisible (false);
            markerListPanel.setVisible (false);
        }

        // Epic 5: MIDI track + piano-roll actions and the MIDI input selector.
        midiTrackButton.setEnabled (hasEdit && ! busy);
        pianoRollButton.setEnabled (hasEdit && ! busy && session.getNumMidiTracks() > 0);
        refreshMidiInputs();
        midiInputLabel.setEnabled (hasEdit && ! busy);
        midiInputBox.setEnabled (hasEdit && ! busy);

        countInBox.setEnabled (hasEdit && ! busy);
        countInLabel.setEnabled (hasEdit && ! busy);
        countInBox.setSelectedId ((int) session.getCountInMode() + 1, juce::dontSendNotification);

        // Visual confirmation that a count-in is armed: the selected value is
        // tinted with the accent colour (off stays neutral).
        const bool countInActive = session.getCountInMode() != te::Edit::CountIn::none;
        countInBox.setColour (juce::ComboBox::textColourId,
                              (hasEdit && countInActive) ? brand::accent : brand::textPrimary);
        countInBox.setColour (juce::ComboBox::outlineColourId,
                              (hasEdit && countInActive) ? brand::accent : brand::border);

        metronomeButton.setToggleState (session.isMetronomeEnabled(), juce::dontSendNotification);

        // FR-EXP-2: reflect the region selection (start/end + duration).
        if (session.hasSelection())
        {
            const auto start = session.getSelectionStartSeconds();
            const auto end = session.getSelectionEndSeconds();
            selectionLabel.setColour (juce::Label::textColourId, brand::accent);
            selectionLabel.setText (tr (TextKey::Main_RegionSelection,
                                        { { "start", formatTime (start) },
                                          { "end", formatTime (end) },
                                          { "dur", juce::String (end - start, 3) } }),
                                    juce::dontSendNotification);
        }
        else
        {
            selectionLabel.setColour (juce::Label::textColourId, brand::textTertiary);
            selectionLabel.setText (tr (TextKey::Main_NoRegionSelection),
                                    juce::dontSendNotification);
        }

        addTrackButton.setEnabled (hasEdit && ! busy);
        removeTrackButton.setEnabled (hasEdit && ! busy && session.getNumAudioTracks() > 1);
        mixerPanel.setEnabled (! busy);
        timeline.setEnabled (hasEdit && ! busy);

        // P4-3c: the reference A/B bar is NOT disabled as a whole while its OWN
        // measurement runs (`isEditLockedByAbMeasurement()` is already inside
        // `anyExportBusy()` above): it owns that lock and keeps Cancel active.
        // Foreign offline renders (session/stems/region) make it inert.
        referencePanel.setExportBusy (exportInProgress || stemsInProgress
                                      || regionExportInProgress);
        referencePanel.syncFromSession();

        const bool abBarWanted = hasEdit && ! session.isConcertRecordingSession()
                                 && (session.getNumAudioTracks() > 0
                                     || session.hasAbReference());

        if (abBarWanted != referencePanel.isVisible()
            && (abBarHasRoom || referencePanel.isVisible()))
            resized();

        // The panels that write to the Edit THEMSELVES (each one calls Session
        // authoring/save paths) are disabled as a WHOLE: they keep painting and
        // reading their models, but no click reaches a mutation while a render reads
        // the same Edit. `editlock::lockedPanels` is the same list, unit-tested.
        inputsTracksPanel.setEnabled (! busy);
        markerListPanel.setEnabled (! busy);
        pianoRoll.setEnabled (! busy);
        routingPanel.setEnabled (! busy);
        fxPanel.setLocked (busy);
        fxPanel.setEnabled (! busy);
        pluginBrowser.setEnabled (! busy);

        // Epic 4: keep the arrangement edit actions in step with undo state and
        // the selected clip.
        refreshEditButtons();

        newButton.setEnabled (! busy);
        openButton.setEnabled (! busy);
        concertButton.setEnabled (! busy);
        closeButton.setEnabled (hasEdit && ! busy);

        recordButton.setButtonText (session.isRecording() ? tr (TextKey::Main_StopRecButton)
                                                          : tr (TextKey::Main_BtnRecord));
        playButton.setButtonText (session.isPlaying() ? tr (TextKey::Main_PauseButton)
                                                      : tr (TextKey::Main_BtnPlay));
        playButton.setIconName (session.isPlaying() ? "pause" : "play");
        recordButton.setToggleState (session.isRecording(), juce::dontSendNotification);
        playButton.setToggleState (session.isPlaying(), juce::dontSendNotification);
        armButton.setToggleState (session.isTrackArmed (armTargetTrack()),
                                  juce::dontSendNotification);
        monitorButton.setToggleState (session.isMonitoringEnabled(), juce::dontSendNotification);

        // A playback-only import (R1 concert / recorded root) has no live inputs:
        // the monitor button is disabled with an explicit reason instead of
        // silently refusing to latch.
        {
            const bool playbackOnly = session.isPlaybackOnlySession();
            const bool hasInputs = audio.getNumActiveInputChannels() > 0;

            monitorButton.setEnabled (hasEdit && ! busy && (! playbackOnly) && hasInputs);
            monitorButton.setTooltip (playbackOnly
                                          ? tr (TextKey::Main_MonitorPlaybackOnly)
                                          : (hasInputs ? tr (TextKey::Main_MonitorTip)
                                                       : tr (TextKey::Main_NoAudioInputOpen)));
        }

        double position = 0.0;

        if (auto* edit = session.getEdit())
            position = edit->getTransport().getPosition().inSeconds();

        juce::String state = tr (TextKey::Main_StateStopped);

        if (session.isRecording())
            state = tr (TextKey::Main_StateRecording);
        else if (session.isPlaying())
            state = tr (TextKey::Main_StatePlaying);

        transportLabel.setText (state + "   " + formatTime (position),
                                juce::dontSendNotification);

        // Epic 8 phase 1a/1b: the lane scrollbar / hit-rect cache / input-track
        // cache must follow the track set (this runs on every Session change and
        // at ~10 Hz), not just a window resize - otherwise adding/opening tracks
        // would leave the lanes scrolled-but-unscrollable, the scrollbar hidden,
        // or the lane controls using a stale input-track list.
        inputTrackIndexCache = session.getInputTrackIndices();
        updateLaneScrollBar();
        rebuildTrackLaneRects();

        repaint();
    }

    void MainComponent::refreshMidiInputs()
    {
        const auto names = session.getMidiInputDeviceNames();
        const auto selected = session.getSelectedMidiInputName();

        // Rebuild only when the device set changed, so an open combo popup is not
        // disturbed by the 10 Hz refresh.
        bool changed = names.size() != midiInputBox.getNumItems();

        if (! changed)
            for (int i = 0; i < names.size(); ++i)
                if (midiInputBox.getItemText (i) != names[i])
                {
                    changed = true;
                    break;
                }

        if (changed)
        {
            midiInputBox.clear (juce::dontSendNotification);

            for (int i = 0; i < names.size(); ++i)
                midiInputBox.addItem (names[i], i + 1);
        }

        if (names.isEmpty())
            midiInputBox.setText (tr (TextKey::Main_NoMidiInputs), juce::dontSendNotification);
        else if (selected.isNotEmpty() && names.contains (selected))
            midiInputBox.setText (selected, juce::dontSendNotification);
        else
            midiInputBox.setText (names[0], juce::dontSendNotification);
    }

    int MainComponent::armTargetTrack() const
    {
        // Prefer the selected track when it can actually be armed (input or MIDI).
        if (selectedTrackIndex >= 0
            && (session.getInputTrackIndices().contains (selectedTrackIndex)
                || session.isMidiTrack (selectedTrackIndex)))
            return selectedTrackIndex;

        // Otherwise fall back to the first armable track: an input track first
        // (Epic 1 single-track flow), then a MIDI track, finally track 0.
        const auto inputs = session.getInputTrackIndices();

        if (! inputs.isEmpty())
            return inputs[0];

        for (int i = 0; i < session.getNumAudioTracks(); ++i)
            if (session.isMidiTrack (i))
                return i;

        return 0;
    }

    void MainComponent::openPianoRoll()
    {
        if (anyExportBusy() || session.getEdit() == nullptr)
            return;

        int track = -1;
        int clip = -1;

        // Prefer the selected clip when it is on a MIDI track.
        if (selectedTrackIndex >= 0 && session.isMidiTrack (selectedTrackIndex)
            && selectedClipIndex >= 0)
        {
            Session::MidiClipInfo info;

            if (session.getMidiClipInfo (selectedTrackIndex, selectedClipIndex, info))
            {
                track = selectedTrackIndex;
                clip = selectedClipIndex;
            }
        }

        if (clip < 0)
        {
            int midiTrack = -1;

            if (selectedTrackIndex >= 0 && session.isMidiTrack (selectedTrackIndex))
            {
                midiTrack = selectedTrackIndex;
            }
            else
            {
                for (int i = 0; i < session.getNumAudioTracks(); ++i)
                    if (session.isMidiTrack (i))
                    {
                        midiTrack = i;
                        break;
                    }
            }

            if (midiTrack < 0)
            {
                showStatus (tr (TextKey::Main_AddMidiFirst), true);
                return;
            }

            const auto clips = session.getMidiClips (midiTrack);

            if (clips.empty())
            {
                const auto created = session.createMidiClip (midiTrack, 0.0, 4.0);

                if (created < 0)
                {
                    showStatus (session.getLastError(), true);
                    return;
                }

                track = midiTrack;
                clip = created;
            }
            else
            {
                track = midiTrack;
                clip = clips.front().clipIndex;
            }
        }

        pianoRoll.open (track, clip);
        pluginBrowser.setVisible (false);
        routingPanel.setVisible (false);
        fxPanel.setVisible (false);
        markerListPanel.setVisible (false);
        pianoRoll.toFront (false);
        resized();
        showStatus (tr (TextKey::Main_PianoRollOpenStatus));
    }

    void MainComponent::showStatus (const juce::String& message, bool isError)
    {
        applyStatus (message, isError ? statusline::Kind::Error : statusline::Kind::Progress);
    }

    void MainComponent::showWarning (const juce::String& message)
    {
        applyStatus (message, statusline::Kind::Warning);
    }

    void MainComponent::setStatusLineColour (juce::Colour colour)
    {
        statusLabel.setColour (juce::TextEditor::textColourId, colour);
    }

    void MainComponent::applyStatus (const juce::String& message, statusline::Kind kind)
    {
        const auto now = juce::Time::currentTimeMillis();

        if (stickyStatusUntilMs > 0 && now >= stickyStatusUntilMs)
            clearStickyStatus();

        const auto decision = statusline::decide (kind, stickyStatusUntilMs > 0);

        if (! decision.show)
            return;   // progress while a sticky failure holds the line

        transientStatusUntilMs = decision.armTransient ? now + transientStatusHoldMs : 0;

        // P0.5b: engine messages stay canonical English; the display boundary
        // localises known `Engine_*` messages (EN is a no-op, unknown text stays
        // verbatim).
        const auto localized = localizeEngineMessage (message);

        statusMessage = localized;
        statusIsError = kind == statusline::Kind::Error;

        setStatusLineColour (kind == statusline::Kind::Error ? brand::errorText
                             : (kind == statusline::Kind::Warning ? brand::warning
                                                                  : brand::textSecondary));

        // Programmatic only: never notify and never steal focus from the transport.
        statusLabel.setText (localized, juce::dontSendNotification);
    }

    void MainComponent::showStickyStatus (const juce::String& message, int holdMs)
    {
        const auto localized = localizeEngineMessage (message);

        stickyStatusText = localized;
        stickyStatusUntilMs = juce::Time::currentTimeMillis() + juce::jmax (1000, holdMs);
        transientStatusUntilMs = 0;

        statusMessage = localized;
        statusIsError = true;
        setStatusLineColour (brand::errorText);
        statusLabel.setText (localized, juce::dontSendNotification);
    }

    void MainComponent::clearStickyStatus()
    {
        stickyStatusText.clear();
        stickyStatusUntilMs = 0;
        transientStatusUntilMs = 0;
    }

    void MainComponent::refreshStickyStatus()
    {
        if (stickyStatusUntilMs <= 0)
            return;

        const auto now = juce::Time::currentTimeMillis();

        if (now >= stickyStatusUntilMs)
        {
            // The hold is over: the sticky is no longer re-asserted and the last message
            // stays on the line until something else is reported.
            clearStickyStatus();
            return;
        }

        // An error/warning took the line for a few seconds — bring the sticky back, it is
        // still an unresolved failure (Major-1: nothing is lost silently).
        if (transientStatusUntilMs > 0 && now >= transientStatusUntilMs)
        {
            transientStatusUntilMs = 0;
            statusMessage = stickyStatusText;
            statusIsError = true;
            setStatusLineColour (brand::errorText);
            statusLabel.setText (stickyStatusText, juce::dontSendNotification);
        }
    }

    //==============================================================================
    // Epic 8 phase 3a: runtime diagnostics (LAT / XRUN / CPU) and the compact
    // status-line input meter. Everything below runs on the MESSAGE THREAD only
    // (the 30 Hz timer and paint); the audio callback is never touched.
    //==============================================================================
    void MainComponent::refreshRuntimeDiagnostics (juce::int64 nowMs)
    {
        diagnostics::Snapshot snapshot;
        snapshot.deviceOpen = audio.hasActiveDevice();

        if (snapshot.deviceOpen)
        {
            snapshot.latencyMs = audio.getEstimatedRoundTripLatencyMs();
            snapshot.cpuPercent = audio.getCpuUsagePercent();

            // XRUN: `juce::AudioIODevice::getXRunCount()` is public JUCE (CoreAudio
            // and ALSA implement it) and `AudioEngine::getXRunCount()` reads it from
            // the open device; -1 means no device / no counter on this backend ->
            // unavailable ("--"), never a fake 0. The Tracker re-baselines when the
            // device closes/reopens or the counter resets.
            const auto xrun = diagnostics::xrunReading (true, audio.getXRunCount());
            snapshot.xrunTotal = xrun.total;
            snapshot.xrunAvailable = xrun.available;
        }

        diagTracker.update (nowMs, snapshot);

        const auto& next = diagTracker.state();
        const int activeChannels = next.deviceOpen
                                       ? juce::jlimit (0, 2, audio.getNumActiveInputChannels())
                                       : 0;

        // M1: sync the state on EVERY tick; only the string rebuild/repaint is
        // gated. The CPU percent is already the quantised integer the Tracker
        // shows, and latency is compared in its displayed 0.1 ms resolution (no
        // per-tick juce::String allocations).
        const bool changed = next.deviceOpen != diagState.deviceOpen
                             || next.xrunAvailable != diagState.xrunAvailable
                             || next.xrunCount != diagState.xrunCount
                             || juce::roundToInt (next.latencyMs * 10.0)
                                    != juce::roundToInt (diagState.latencyMs * 10.0)
                             || next.cpuPercent != diagState.cpuPercent
                             || activeChannels != diagActiveInputChannels;

        diagState = next;
        diagActiveInputChannels = activeChannels;

        if (! changed)
            return;

        refreshDiagnosticsStrings();
        repaint();
    }

    void MainComponent::refreshDiagnosticsStrings()
    {
        diagLatencyText = diagnostics::latencySegment (diagState);
        diagXrunText = diagnostics::xrunSegment (diagState);
        diagCpuText = diagnostics::cpuSegment (diagState);
        diagSeparatorText = diagnostics::triadSeparator();
        diagMonoLabel = tr (TextKey::InputMeter_Mono);
        diagUnavailableLabel = diagnostics::unavailableValue();

        const auto font = brand::monoRegular (11.0f);
        diagLatencyWidth = juce::GlyphArrangement::getStringWidthInt (font, diagLatencyText);
        diagXrunWidth = juce::GlyphArrangement::getStringWidthInt (font, diagXrunText);
        diagCpuWidth = juce::GlyphArrangement::getStringWidthInt (font, diagCpuText);
        diagSeparatorWidth = juce::GlyphArrangement::getStringWidthInt (font, diagSeparatorText);
    }

    void MainComponent::paintStatusStrip (juce::Graphics& g)
    {
        if (statusStripRow.isEmpty())
            return;

        // Divider zones (spec §6.5: 1 px border, 8 px vertical inset).
        g.setColour (brand::border);

        if (statusStripShowTriad)
            g.fillRect (statusStripDivider1);

        if (statusStripShowMeter)
            g.fillRect (statusStripDivider2);

        // Export in progress dims the metrics to 60 % (spec §6.6).
        const bool dimmed = exportInProgress || stemsInProgress || regionExportInProgress;
        const float opacity = dimmed ? 0.6f : 1.0f;

        auto levelColour = [] (diagnostics::Level level) -> juce::Colour
        {
            switch (level)
            {
                case diagnostics::Level::ok:          return brand::success;
                case diagnostics::Level::warn:        return brand::warning;
                case diagnostics::Level::overload:    return brand::error;
                case diagnostics::Level::offline:
                case diagnostics::Level::unavailable:
                default:                              return brand::offline;
            }
        };

        if (statusStripShowTriad)
        {
            const auto font = brand::monoRegular (11.0f);
            g.setFont (font);

            const int total = diagLatencyWidth + diagSeparatorWidth + diagXrunWidth
                              + diagSeparatorWidth + diagCpuWidth;
            int x = juce::jmax (statusStripTriad.getX(),
                                statusStripTriad.getRight() - total);
            const bool blinkOn = diagnostics::blinkVisible (diagnostics::monotonicNowMs());

            auto drawSegment = [&] (const juce::String& text, int width, juce::Colour colour,
                                    diagnostics::Level level, bool metric)
            {
                const auto cell = juce::Rectangle<int> (x, statusStripTriad.getY(), width,
                                                        statusStripTriad.getHeight());
                x += width;

                if (metric && level == diagnostics::Level::overload && ! blinkOn)
                    return;   // 1 Hz 50 % duty blink of the overloaded metric

                g.setColour (colour.withMultipliedAlpha (opacity));
                g.drawText (text, cell, juce::Justification::centredLeft, false);
            };

            const auto xrunState = diagnostics::xrunLevel (diagState);
            const auto cpuState = diagnostics::cpuLevel (diagState);

            drawSegment (diagLatencyText, diagLatencyWidth, brand::textSecondary,
                         diagnostics::Level::ok, false);
            drawSegment (diagSeparatorText, diagSeparatorWidth, brand::textTertiary,
                         diagnostics::Level::ok, false);
            drawSegment (diagXrunText, diagXrunWidth, levelColour (xrunState), xrunState, true);
            drawSegment (diagSeparatorText, diagSeparatorWidth, brand::textTertiary,
                         diagnostics::Level::ok, false);
            drawSegment (diagCpuText, diagCpuWidth, levelColour (cpuState), cpuState, true);
        }

        if (statusStripShowMeter)
        {
            const auto layout = status_strip::compact::layout (
                statusStripMeter.getX(), statusStripMeter.getY(),
                statusStripMeter.getWidth(), statusStripMeter.getHeight(),
                diagState.deviceOpen, diagActiveInputChannels);

            for (int i = 0; i < layout.count; ++i)
            {
                const auto& labelBox = layout.labels[i];
                const auto& barBox = layout.bars[i];

                juce::String label;

                if (layout.mode == status_strip::compact::Mode::offline)
                    label = diagUnavailableLabel;
                else if (layout.mode == status_strip::compact::Mode::mono)
                    label = diagMonoLabel;
                else
                    label = i == 0 ? "L" : "R";

                g.setColour (brand::textTertiary.withMultipliedAlpha (opacity));
                g.setFont (brand::monoRegular (9.0f));
                g.drawText (label,
                            juce::Rectangle<int> (labelBox.x, labelBox.y, labelBox.w, labelBox.h),
                            juce::Justification::centred, false);

                const auto bar = juce::Rectangle<int> (barBox.x, barBox.y, barBox.w, barBox.h);
                g.setColour (brand::meterTrough.withMultipliedAlpha (opacity));
                g.fillRoundedRectangle (bar.toFloat(), 2.0f);

                if (layout.mode == status_strip::compact::Mode::offline
                    || i >= diagActiveInputChannels)
                    continue;

                const auto rms = MeterBallistics::normaliseMeterDb (statusMeterRms[(size_t) i].getDb());
                const auto peak = MeterBallistics::normaliseMeterDb (statusMeterPeak[(size_t) i].getDb());
                const float barH = (float) bar.getHeight();

                if (rms > 0.0f)
                {
                    g.setColour (brand::vuGreen.withMultipliedAlpha (opacity));
                    g.fillRoundedRectangle (bar.toFloat().withTrimmedTop (barH * (1.0f - rms)), 2.0f);
                }

                if (peak > 0.0f)
                {
                    const float peakY = (float) bar.getY() + barH * (1.0f - peak);
                    g.setColour (brand::vuYellow.withMultipliedAlpha (opacity));
                    g.fillRect (juce::Rectangle<float> ((float) bar.getX(), peakY - 1.0f,
                                                        (float) bar.getWidth(), 1.5f));
                }

                if (statusMeterPeak[(size_t) i].getDb() >= -0.1f)
                {
                    g.setColour (brand::vuRed.withMultipliedAlpha (opacity));
                    g.fillRoundedRectangle (bar.toFloat().withHeight (2.0f), 1.0f);
                }
            }
        }
    }

    //==============================================================================
    void MainComponent::confirmUnsavedChanges (const juce::String& title, std::function<void()> onProceed,
                                               std::function<void()> onCancel)
    {
        if (session.getEdit() == nullptr || ! session.hasUnsavedChanges())
        {
            onProceed();
            return;
        }

        juce::Component::SafePointer<MainComponent> safe (this);

        juce::NativeMessageBox::showAsync (
            juce::MessageBoxOptions()
                .withIconType (juce::MessageBoxIconType::WarningIcon)
                .withTitle (title)
                .withMessage (tr (TextKey::Main_UnsavedText))
                .withButton (tr (TextKey::Main_BtnSave))
                .withButton (tr (TextKey::Main_Discard))
                .withButton (tr (TextKey::Common_Cancel)),
            [safe, onProceed, onCancel] (int result)
            {
                auto* self = safe.getComponent();

                if (self == nullptr)
                    return;

                if (result == 0) // Save
                {
                    if (! self->session.save())
                    {
                        self->showStatus (self->session.getLastError(), true);

                        // The operation is aborted: let the caller release any
                        // re-entrancy guard it took before showing the prompt.
                        if (onCancel)
                            onCancel();

                        return; // save failed: keep the session
                    }

                    onProceed();
                }
                else if (result == 1) // Discard
                {
                    // Note: `Session::close()` still captures+saves an in-progress
                    // take (N1/N2 data-priority decision); Discard skips the unsaved
                    // project prompt, not the recorded take.
                    onProceed();
                }
                else // Cancel
                {
                    if (onCancel)
                        onCancel();
                }
            });
    }

    void MainComponent::requestQuit()
    {
        // A quit already awaiting the user's decision: ignore repeat events so a
        // second Cmd+Q (or a window close racing the dialog) cannot stack prompts.
        if (quitConfirmPending)
            return;

        if (session.getEdit() == nullptr || ! session.hasUnsavedChanges())
        {
            juce::JUCEApplicationBase::getInstance()->quit();
            return;
        }

        quitConfirmPending = true;

        confirmUnsavedChanges (
            tr (TextKey::Main_QuitTitle),
            [this]
            {
                quitConfirmPending = false;
                juce::JUCEApplicationBase::getInstance()->quit();
            },
            [this] { quitConfirmPending = false; });
    }

    void MainComponent::flushRegionScenes()
    {
        juce::String error;

        if (! sceneController.flush (error) && error.isNotEmpty())
            showStatus (error, true);
    }

    void MainComponent::newSession()
    {
        flushRegionScenes();

        if (anyExportBusy())
            return;

        confirmUnsavedChanges (tr (TextKey::Main_NewSession), [this]
        {
            auto startDir = lastDirectories != nullptr
                                ? lastDirectories->getDirectory (LastDirectoryStore::Kind::projects,
                                                                 paths::projectsDirectory())
                                : paths::projectsDirectory();

            auto chooser = std::make_shared<juce::FileChooser> (tr (TextKey::Main_NewSession), startDir, "*.tracktionedit");

            chooser->launchAsync (juce::FileBrowserComponent::saveMode
                                      | juce::FileBrowserComponent::canSelectFiles
                                      | juce::FileBrowserComponent::warnAboutOverwriting,
                                  [this, chooser] (const juce::FileChooser& fc)
                                  {
                                      auto file = fc.getResult();

                                      if (file == juce::File())
                                          return;

                                      if (! file.hasFileExtension ("tracktionedit"))
                                          file = file.withFileExtension ("tracktionedit");

                                      if (lastDirectories != nullptr)
                                          lastDirectories->rememberFile (LastDirectoryStore::Kind::projects, file);

                                      if (session.createNew (file))
                                          onSessionOpened();
                                      else
                                          showStatus (session.getLastError(), true);
                                  });
        });
    }

    void MainComponent::openSession()
    {
        flushRegionScenes();
        if (anyExportBusy())
            return;

        confirmUnsavedChanges (tr (TextKey::Main_OpenSession), [this]
        {
            auto startDir = lastDirectories != nullptr
                                ? lastDirectories->getDirectory (LastDirectoryStore::Kind::projects,
                                                                 paths::projectsDirectory())
                                : paths::projectsDirectory();

            auto chooser = std::make_shared<juce::FileChooser> (tr (TextKey::Main_OpenSession), startDir, "*.tracktionedit");

            chooser->launchAsync (juce::FileBrowserComponent::openMode
                                      | juce::FileBrowserComponent::canSelectFiles,
                                  [this, chooser] (const juce::FileChooser& fc)
                                  {
                                      auto file = fc.getResult();

                                      if (file == juce::File())
                                          return;

                                      if (lastDirectories != nullptr)
                                          lastDirectories->rememberFile (LastDirectoryStore::Kind::projects, file);

                                      if (session.open (file))
                                          onSessionOpened();
                                      else
                                          showStatus (session.getLastError(), true);
                                  });
        });
    }

    void MainComponent::showConcertMenu()
    {
        if (anyExportBusy())
            return;

        juce::PopupMenu menu;
        menu.addItem (1, tr (TextKey::Main_OpenConcertMenuItem));
        menu.addItem (2, tr (TextKey::Main_RecordConcertMenuItem));

        auto safeThis = juce::Component::SafePointer<MainComponent> (this);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&concertButton),
                            [safeThis] (int result)
                            {
                                if (safeThis == nullptr)
                                    return;

                                if (result == 1)
                                    safeThis->openConcertSession();
                                else if (result == 2)
                                    safeThis->recordConcertSession();
                            });
    }

    void MainComponent::openConcertSession()
    {
        if (anyExportBusy())
            return;

        confirmUnsavedChanges (tr (TextKey::Main_OpenConcertSession), [this]
        {
            auto startDir = lastDirectories != nullptr
                                ? lastDirectories->getDirectory (LastDirectoryStore::Kind::concertSession,
                                                                 paths::projectsDirectory())
                                : paths::projectsDirectory();

            auto chooser = std::make_shared<juce::FileChooser> (tr (TextKey::Main_OpenConcertSession), startDir);

            chooser->launchAsync (juce::FileBrowserComponent::openMode
                                      | juce::FileBrowserComponent::canSelectDirectories,
                                  [this, chooser] (const juce::FileChooser& fc)
                                  {
                                      const auto directory = fc.getResult();

                                      if (directory == juce::File())
                                          return;

                                      if (lastDirectories != nullptr)
                                          lastDirectories->rememberDirectory (LastDirectoryStore::Kind::concertSession,
                                                                              directory);

                                      const auto loaded = StudioProject::load (directory);

                                      if (! loaded.success)
                                      {
                                          showStatus (loaded.error, true);
                                          return;
                                      }

                                      if (! session.openConcertSession (*loaded.project))
                                      {
                                          showStatus (session.getLastError(), true);
                                          return;
                                      }

                                      // FR-CM-7: `onSessionOpened()` reads the
                                      // provenance from the opened session.
                                      onSessionOpened();

                                      const auto provenance = loaded.project->getProvenanceText();
                                      const auto summary = tr (TextKey::Main_ConcertSummary,
                                                               { { "tracks", juce::String ((int) loaded.project->getChannels().size()) },
                                                                 { "markers", juce::String ((int) session.getMarkers().size()) } });

                                      // A bare recording root has no cm project (the
                                      // studio writes its state next to the
                                      // recording), and skipped markers are metadata
                                      // notes - warnings, not errors.
                                      juce::StringArray messages;

                                      for (auto& warning : loaded.project->getWarnings())
                                          messages.addIfNotAlreadyThere (
                                              localizeEngineMessage (warning));

                                      for (auto& warning : session.getStudioWarnings())
                                          messages.addIfNotAlreadyThere (
                                              localizeEngineMessage (warning));

                                      if (! messages.isEmpty())
                                      {
                                          messages.add (provenance + "  -  " + summary);
                                          showWarning (messages.joinIntoString ("  "));

                                          // D1: shown here, so the change listener must not
                                          // repeat the same entries.
                                          lastShownWarningSeq = session.getNewestStudioWarningSeq();
                                          shownWarningSessionSerial = session.getSessionSerial();
                                      }
                                      else
                                      {
                                          showStatus (provenance + "  -  " + summary);
                                      }
                                  });
        });
    }

    void MainComponent::recordConcertSession()
    {
        if (anyExportBusy() || session.isRecording())
            return;

        confirmUnsavedChanges (tr (TextKey::Main_RecordConcertSession), [this]
        {
            auto startDir = lastDirectories != nullptr
                                ? lastDirectories->getDirectory (LastDirectoryStore::Kind::concertSession,
                                                                 paths::projectsDirectory())
                                : paths::projectsDirectory();

            auto chooser = std::make_shared<juce::FileChooser> (
                tr (TextKey::Main_DestinationFolder), startDir);

            chooser->launchAsync (juce::FileBrowserComponent::openMode
                                      | juce::FileBrowserComponent::canSelectDirectories,
                                  [this, chooser] (const juce::FileChooser& fc)
                                  {
                                      const auto parent = fc.getResult();

                                      if (parent == juce::File())
                                          return;

                                      if (lastDirectories != nullptr)
                                          lastDirectories->rememberDirectory (LastDirectoryStore::Kind::concertSession,
                                                                              parent);

                                      // Epic 9 (R2-A3): the dialog owns the setup
                                      // (roles/preset, preview, duration limit,
                                      // preflight); nothing is recorded until the
                                      // user confirms a valid setup.
                                      ConcertRecordSetup setup;
                                      setup.concert = tr (TextKey::Main_ConcertNameDefault,
                                                          { { "date", juce::Time::getCurrentTime().formatted ("%Y-%m-%d") } });

                                      const int deviceChannels = juce::jmax (1, audio.getNumActiveInputChannels());
                                      bool restored = false;

                                      // Last choice (roles/checkboxes/pairs/limit), like
                                      // the other dialogs. Rows are keyed by the device
                                      // input, so a different interface still maps
                                      // sensibly (missing inputs fall back to defaults).
                                      if (settings != nullptr && settings->containsKey ("concertRecordSetup"))
                                      {
                                          ConcertRecordSetup saved;
                                          juce::String ignored;

                                          if (ConcertRecordSetup::fromVar (
                                                  juce::JSON::parse (settings->getValue ("concertRecordSetup")),
                                                  saved, ignored)
                                              && ! saved.rows.empty())
                                          {
                                              setup = saved;
                                              restored = true;

                                              for (int i = 1; i <= deviceChannels; ++i)
                                              {
                                                  const auto found = std::find_if (
                                                      setup.rows.begin(), setup.rows.end(),
                                                      [i] (const auto& row) { return row.hardwareInput == i; });

                                                  if (found == setup.rows.end())
                                                      setup.rows.push_back ({ i, false,
                                                                              ConcertSessionPlan::defaultRole (i), false });
                                              }

                                              std::sort (setup.rows.begin(), setup.rows.end(),
                                                         [] (const auto& a, const auto& b)
                                                         { return a.hardwareInput < b.hardwareInput; });
                                              setup.prunePairs();
                                          }
                                      }

                                      if (! restored)
                                      {
                                          setup.configureForDevice (deviceChannels);

                                          for (auto& id : ConcertRecordSetup::presetIds())
                                              if (ConcertRecordSetup::presetRoles (id).size() == deviceChannels)
                                              {
                                                  setup.presetId = id;
                                                  setup.applyPreset (id);
                                                  break;
                                              }
                                      }

                                      ConcertRecordDialog::launch (this, setup, parent,
                                          [this, parent] (const ConcertRecordSetup& accepted,
                                                          ConcertDialogAction action)
                                          {
                                              if (settings != nullptr)
                                              {
                                                  settings->setValue ("concertRecordSetup",
                                                                      juce::JSON::toString (accepted.toVar()));
                                                  settings->saveIfNeeded();
                                              }

                                              const auto request = accepted.makeRequest (parent,
                                                                                         /*synchronousHashes=*/false);

                                              if (! session.beginConcertRecording (request))
                                              {
                                                  juce::AlertWindow::showMessageBoxAsync (
                                                      juce::MessageBoxIconType::WarningIcon,
                                                      tr (TextKey::Main_ConcertSessionTitle),
                                                      localizeEngineMessage (session.getLastError()));
                                                  return;
                                              }

                                              concertLimitMinutes = accepted.durationMinutes;
                                              concertTakeStartedMs = 0;

                                              onSessionOpened();
                                              inputsTracksPanel.refreshStructure();
                                              resized();

                                              // Wait for the engine to settle (the
                                              // same readiness gate as R2-A1), then
                                              // roll; the take is never started
                                              // inside the device-list rebuild.
                                              startConcertTakeWhenReady (action
                                                                         == ConcertDialogAction::openOnly);
                                          });
                                  });
        });
    }

    void MainComponent::startConcertTakeWhenReady (bool openOnly)
    {
        // Wait for the engine to settle (the same readiness gate as R2-A1), then
        // roll; the take is never started inside the device-list rebuild. Shared by
        // Record/Open-from-dialog (FR-CAP-28) and the concert retake.
        auto attemptsLeft = std::make_shared<int> (150);
        auto tick = std::make_shared<std::function<void()>>();
        juce::Component::SafePointer<MainComponent> safe (this);

        *tick = [safe, attemptsLeft, tick, openOnly]
        {
            if (safe == nullptr)
                return;

            if (! safe->session.isConcertRecordingReady())
            {
                if (--(*attemptsLeft) > 0)
                {
                    juce::Timer::callAfterDelay (200, *tick);
                    return;
                }

                safe->showStatus (tr (TextKey::Main_TakeNotStarted)
                                      + localizeEngineMessage (safe->session.getLastError()),
                                  true);
                return;
            }

            if (openOnly)
            {
                // FR-CAP-28: prepared, NOT rolling. The transport Record button starts
                // the take in this same session.
                safe->concertTakeStartedMs = 0;
                safe->showStatus (
                    tr (TextKey::Main_ConcertSessionOpened,
                        { { "n", juce::String (safe->session.getNumAudioTracks()) } }));
                safe->refreshTransportUi();
                return;
            }

            if (! safe->session.record())
            {
                safe->showStatus (safe->session.getLastError(), true);
                return;
            }

            safe->concertTakeStartedMs = juce::Time::currentTimeMillis();
            safe->showStatus (tr (TextKey::Main_RecordingConcert,
                                  { { "n", juce::String (safe->session.getNumAudioTracks()) } }));
            safe->inputsTracksPanel.refreshStructure();
            safe->resized();
            safe->refreshTransportUi();
        };

        juce::Timer::callAfterDelay (200, *tick);
    }

    void MainComponent::retakeConcertTake()
    {
        if (anyExportBusy() || session.isRecording())
            return;

        juce::String error;

        if (! session.retakeConcertRecording (error))
        {
            showStatus (error.isNotEmpty() ? error : session.getLastError(), true);
            return;
        }

        concertTakeStartedMs = 0;

        // The Edit was rebuilt (empty, no clips, cursor at 0): refresh the window and
        // the channel rails exactly like a freshly opened concert session, then wait
        // for the device to settle and roll like Record after Open.
        onSessionOpened();
        inputsTracksPanel.refreshStructure();
        resized();
        startConcertTakeWhenReady (/*openOnly=*/false);
    }

    void MainComponent::requestRecord()
    {
        if (anyExportBusy())
            return;

        if (session.isRecording())
        {
            session.stop();
            refreshTransportUi();
            return;
        }

        // A concert session records exactly one take; asking again must not silently
        // destroy the finished recording (Session::record() refuses too). Confirm,
        // then rebuild the session and roll a fresh take.
        if (session.isConcertRecordingSession() && session.hasConcertTake())
        {
            juce::Component::SafePointer<MainComponent> safe (this);

            juce::AlertWindow::showOkCancelBox (
                juce::MessageBoxIconType::QuestionIcon,
                tr (TextKey::Concert_RetakeTitle),
                tr (TextKey::Concert_RetakeBody),
                tr (TextKey::Common_Ok), tr (TextKey::Common_Cancel), nullptr,
                juce::ModalCallbackFunction::create ([safe] (int result)
                {
                    if (safe == nullptr || result != 1)
                        return;

                    safe->retakeConcertTake();
                }));

            refreshTransportUi();
            return;
        }

        const bool concertSession = session.isConcertRecordingSession();

        if (! session.record())
        {
            showStatus (session.getLastError(), true);
        }
        else if (concertSession)
        {
            // FR-CAP-28: Record after Open prepares the take in the SAME session and
            // behaves exactly like Record from the dialog.
            concertTakeStartedMs = juce::Time::currentTimeMillis();
            showStatus (tr (TextKey::Main_RecordingConcert,
                            { { "n", juce::String (session.getNumAudioTracks()) } }));
        }

        refreshTransportUi();
    }

    void MainComponent::closeSession()
    {
        flushRegionScenes();
        if (anyExportBusy() || session.getEdit() == nullptr)
            return;

        juce::Component::SafePointer<MainComponent> safe (this);

        // Performs the actual close: resets the session to an empty state and
        // forgets it so a subsequent launch does not silently reopen it.
        auto performClose = [safe]
        {
            auto* self = safe.getComponent();

            if (self == nullptr)
                return;

            rrs::transferui::clearClipboard();
            self->session.close();
            self->sessionProvenanceTitle.clear();
            self->titleLabel.setText (tr (TextKey::Main_TitleNoSession), juce::dontSendNotification);

            if (self->settings != nullptr)
            {
                self->settings->removeValue ("lastSession");
                self->settings->saveIfNeeded();
            }

            self->inputsTracksPanel.setVisible (false);

            // The markup panel describes the session that is now gone: hide it and drop
            // its rows (the ruler's cache is invalidated by the revision bump in
            // `Session::close()`).
            self->markerListPanel.setVisible (false);
            self->markerListPanel.clear();
            self->fxPanel.setVisible (false);

            // The closed session's rows must not survive into the next one (they would
            // be stale shells until the next open rebuild) — review P0 #1.
            self->inputsTracksPanel.refreshStructure();

            self->concertLimitMinutes = 0.0;
            self->concertTakeStartedMs = 0;
            self->resized();

            // D1/D3: a deferred save that failed while closing is reported through the
            // sticky `pendingSaveError`, and this is its ONE consumer (the change listener
            // never sees it, so the line cannot appear twice). The Edit is already
            // destroyed, so this is the last chance to say the edit was lost.
            const auto closeReason = self->session.consumePendingSaveError();

            if (closeReason.isNotEmpty())
                self->showStickyStatus (tr (TextKey::Main_SessionClosedBut,
                                            { { "reason", localizeEngineMessage (closeReason) } }));
            else if (self->session.getLastError().isNotEmpty())
                self->showStickyStatus (tr (TextKey::Main_SessionClosedBut,
                                            { { "reason",
                                                localizeEngineMessage (self->session.getLastError()) } }));
            else
                self->showStatus (tr (TextKey::Main_SessionClosed));

            self->lastShownWarningSeq = self->session.getNewestStudioWarningSeq();

            self->refreshTransportUi();
        };

        // Same Save/Discard/Cancel guard as New/Open (Close used to be the only
        // path that prompted).
        confirmUnsavedChanges (tr (TextKey::Main_CloseSessionTip), performClose);
    }

    void MainComponent::saveSession()
    {
        flushRegionScenes();
        if (anyExportBusy() || session.getEdit() == nullptr)
            return;

        if (session.save())
            showStatus (tr (TextKey::Main_Saved, { { "path", session.getEditFile().getFullPathName() } }));
        else
            showStatus (session.getLastError(), true);
    }

    void MainComponent::saveSessionAs()
    {
        flushRegionScenes();
        if (anyExportBusy() || session.getEdit() == nullptr)
            return;

        const auto currentFile = session.getEditFile();
        const auto fallbackDir = currentFile != juce::File() ? currentFile.getParentDirectory()
                                                             : paths::projectsDirectory();
        auto startDir = lastDirectories != nullptr
                            ? lastDirectories->getDirectory (LastDirectoryStore::Kind::projects, fallbackDir)
                            : fallbackDir;

        auto suggestedName = currentFile != juce::File() ? currentFile.getFileName()
                                                         : juce::String ("Untitled Session.tracktionedit");

        auto chooser = std::make_shared<juce::FileChooser> (tr (TextKey::Main_SaveAsTitle),
                                                            startDir.getChildFile (suggestedName),
                                                            "*.tracktionedit");

        chooser->launchAsync (juce::FileBrowserComponent::saveMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this, chooser] (const juce::FileChooser& fc)
                              {
                                  auto file = fc.getResult();

                                  if (file == juce::File())
                                      return;

                                  if (! file.hasFileExtension ("tracktionedit"))
                                      file = file.withFileExtension ("tracktionedit");

                                  if (lastDirectories != nullptr)
                                      lastDirectories->rememberFile (LastDirectoryStore::Kind::projects, file);

                                  if (session.saveAs (file))
                                  {
                                      onSessionOpened();
                                      showStatus (tr (TextKey::Main_Saved, { { "path", file.getFullPathName() } }));
                                  }
                                  else
                                  {
                                      showStatus (session.getLastError(), true);
                                  }
                              });
    }

    void MainComponent::importAudioFile()
    {
        if (anyExportBusy())
            return;

        if (session.getEdit() == nullptr)
        {
            showStatus (tr (TextKey::Main_OpenBeforeImport), true);
            return;
        }

        auto fallbackDir = session.getEditFile() != juce::File()
                               ? session.getEditFile().getParentDirectory()
                               : paths::projectsDirectory();

        auto startDir = lastDirectories != nullptr
                            ? lastDirectories->getDirectory (LastDirectoryStore::Kind::importAudio, fallbackDir)
                            : fallbackDir;

        auto chooser = std::make_shared<juce::FileChooser> (tr (TextKey::Main_ImportTitle), startDir,
                                                            AudioImport::fileWildcard);

        chooser->launchAsync (juce::FileBrowserComponent::openMode
                                  | juce::FileBrowserComponent::canSelectFiles,
                              [this, chooser] (const juce::FileChooser& fc)
                              {
                                  auto file = fc.getResult();

                                  if (file == juce::File())
                                      return;

                                  if (lastDirectories != nullptr)
                                      lastDirectories->rememberFile (LastDirectoryStore::Kind::importAudio, file);

                                  if (session.importAudioFile (file))
                                  {
                                      showStatus (tr (TextKey::Main_Imported,
                                                      { { "file", file.getFileName() },
                                                        { "n", juce::String (session.getNumAudioTracks()) } }));
                                  }
                                  else
                                  {
                                      showStatus (session.getLastError(), true);
                                  }

                                  refreshTransportUi();
                              });
    }

    void MainComponent::showMixFileMenu()
    {
        if (session.getEdit() == nullptr)
        {
            showStatus (tr (TextKey::MixFile_OpenFirst), true);
            return;
        }

        juce::PopupMenu menu;
        menu.addItem (1, mixfile::saveItem());
        menu.addItem (2, mixfile::loadItem());

        juce::Component::SafePointer<MainComponent> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&mixFileButton),
                            [safe] (int result)
                            {
                                if (safe == nullptr)
                                    return;

                                if (result == 1)
                                    safe->saveMixFile();
                                else if (result == 2)
                                    safe->loadMixFile();
                            });
    }

    void MainComponent::saveMixFile()
    {
        if (session.getEdit() == nullptr)
        {
            showStatus (tr (TextKey::MixFile_OpenFirst), true);
            return;
        }

        juce::String json;
        juce::String error;
        juce::StringArray warnings;
        rrs::CaptureOptions options;
        options.fullChains = true;

        if (! session.captureMixStateAsRecipeJson (json, error, &warnings, options))
        {
            showStatus (mixfile::saveFailedStatus (error.isNotEmpty() ? error
                                                                     : session.getLastError()),
                        true);
            return;
        }

        auto fallbackDir = session.getEditFile() != juce::File()
                               ? session.getEditFile().getParentDirectory()
                               : paths::projectsDirectory();
        auto startDir = lastDirectories != nullptr
                            ? lastDirectories->getDirectory (LastDirectoryStore::Kind::mixFile,
                                                             fallbackDir)
                            : fallbackDir;

        auto chooser = std::make_shared<juce::FileChooser> (
            mixfile::saveTitle(), startDir.getChildFile (mixfile::defaultFileName), "*.json");

        chooser->launchAsync (juce::FileBrowserComponent::saveMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this, chooser, json, warnings] (const juce::FileChooser& fc)
                              {
                                  auto file = fc.getResult();

                                  if (file == juce::File())
                                      return;

                                  file = mixfile::withJsonExtension (file);

                                  if (lastDirectories != nullptr)
                                      lastDirectories->rememberFile (LastDirectoryStore::Kind::mixFile,
                                                                     file);

                                  if (! file.replaceWithText (json))
                                  {
                                      showStatus (mixfile::saveFailedStatus (file.getFullPathName()),
                                                  true);
                                      return;
                                  }

                                  showStatus (mixfile::savedStatus (file.getFullPathName()));

                                  if (! warnings.isEmpty())
                                      showWarning (mixfile::joinMessages (warnings));
                              });
    }

    void MainComponent::loadMixFile()
    {
        if (session.getEdit() == nullptr)
        {
            showStatus (tr (TextKey::MixFile_OpenFirst), true);
            return;
        }

        if (anyExportBusy())
            return;

        auto fallbackDir = session.getEditFile() != juce::File()
                               ? session.getEditFile().getParentDirectory()
                               : paths::projectsDirectory();
        auto startDir = lastDirectories != nullptr
                            ? lastDirectories->getDirectory (LastDirectoryStore::Kind::mixFile,
                                                             fallbackDir)
                            : fallbackDir;

        auto chooser = std::make_shared<juce::FileChooser> (
            mixfile::openTitle(), startDir.getChildFile (mixfile::defaultFileName), "*.json");

        chooser->launchAsync (juce::FileBrowserComponent::openMode
                                  | juce::FileBrowserComponent::canSelectFiles,
                              [this, chooser] (const juce::FileChooser& fc)
                              {
                                  auto file = fc.getResult();

                                  if (file == juce::File())
                                      return;

                                  if (lastDirectories != nullptr)
                                      lastDirectories->rememberFile (LastDirectoryStore::Kind::mixFile,
                                                                     file);

                                  if (session.getEdit() == nullptr || anyExportBusy())
                                      return;

                                  const auto mixJson = file.loadFileAsString();
                                  std::vector<rrs::mixrecipe::SceneRegion> regions;

                                  for (auto& marker : session.getMarkers())
                                      if (marker.isRegion)
                                          regions.push_back ({ marker.markerId, marker.name });

                                  rrs::mixrecipe::Recipe recipe;
                                  juce::String error;

                                  // Parse/validate FIRST: a bad file touches nothing
                                  // (same strict parser and "<field>: <what>" error
                                  // as the CLI --apply-mix).
                                  if (! rrs::mixfile::parseMixJson (mixJson,
                                                                    session.getNumAudioTracks(),
                                                                    regions, recipe, error))
                                  {
                                      showStatus (rrs::mixfile::parseErrorStatus (file.getFileName(),
                                                                                  error),
                                                  true);
                                      return;
                                  }

                                  juce::Component::SafePointer<MainComponent> safe (this);
                                  const auto fileName = file.getFileName();
                                  const int sessionSerialBefore = session.getSessionSerial();

                                  juce::NativeMessageBox::showAsync (
                                      juce::MessageBoxOptions()
                                          .withIconType (juce::MessageBoxIconType::QuestionIcon)
                                          .withTitle (rrs::mixfile::confirmTitle())
                                          .withMessage (rrs::mixfile::confirmBody (fileName))
                                          .withButton (rrs::mixfile::applyButton())
                                          .withButton (tr (TextKey::Common_Cancel)),
                                      [safe, recipe, fileName, mixJson, sessionSerialBefore] (int result)
                                      {
                                          auto* self = safe.getComponent();

                                          if (self == nullptr || result != 0)
                                              return;

                                          if (self->session.getEdit() == nullptr
                                              || self->anyExportBusy())
                                              return;

                                          // Listening-only monitor state is lifted
                                          // before any mix mutation.
                                          self->session.clearCueMixListening();

                                          // The scan may pump the message loop for a
                                          // few seconds: it must not leave a stale
                                          // MainComponent/Edit pointer behind.
                                          const auto scan = rrs::mixrecipe::ensurePluginsScanned (
                                              self->pluginHost,
                                              rrs::mixrecipe::needsPluginScan (recipe));

                                          self = safe.getComponent();

                                          if (self == nullptr || self->session.getEdit() == nullptr
                                              || self->anyExportBusy())
                                              return;

                                          rrs::mixrecipe::Recipe effectiveRecipe = recipe;

                                          if (self->session.getSessionSerial() != sessionSerialBefore)
                                          {
                                              // Session changed under the scan: re-validate
                                              // against the CURRENT Edit before touching it.
                                              std::vector<rrs::mixrecipe::SceneRegion> currentRegions;

                                              for (auto& marker : self->session.getMarkers())
                                                  if (marker.isRegion)
                                                      currentRegions.push_back (
                                                          { marker.markerId, marker.name });

                                              rrs::mixrecipe::Recipe reparsed;
                                              juce::String reparseError;

                                              if (! rrs::mixfile::parseMixJson (
                                                      mixJson,
                                                      self->session.getNumAudioTracks(),
                                                      currentRegions, reparsed, reparseError))
                                              {
                                                  self->showStatus (
                                                      rrs::mixfile::parseErrorStatus (fileName,
                                                                                      reparseError),
                                                      true);
                                                  return;
                                              }

                                              effectiveRecipe = std::move (reparsed);
                                          }

                                          for (auto& warning : scan.warnings)
                                              self->showWarning (warning);

                                          if (scan.result == rrs::mixrecipe::ScanResult::timedOut)
                                              self->showWarning (
                                                  tr (TextKey::MixFile_ScanTimeout));

                                          // Persist pending active-region scene edits only
                                          // now, after a valid file + confirmation + scan.
                                          self->flushRegionScenes();

                                          auto& session = self->session;
                                          const auto outcome = rrs::mixrecipe::apply (
                                              session, effectiveRecipe, self->pluginHost);

                                          if (! outcome.ok)
                                          {
                                              const auto reason = outcome.errors.isEmpty()
                                                                      ? juce::String ("apply failed")
                                                                      : outcome.errors[0];

                                              self->showStatus (
                                                  rrs::mixfile::applyFailedStatus (reason), true);
                                              self->refreshTransportUi();
                                              return;
                                          }

                                          if (! effectiveRecipe.scenes.empty())
                                          {
                                              std::map<int, juce::String> scenes;

                                              for (auto& scene : effectiveRecipe.scenes)
                                                  scenes[scene.markerId] = scene.sceneJson;

                                              juce::String sceneError;

                                              if (! session.setMixScenes (scenes, sceneError)
                                                  && sceneError.isNotEmpty())
                                                  self->showWarning (sceneError);
                                          }

                                          self->sceneController.noteExternalStateChange();
                                          self->routingPanel.refresh();
                                          self->refreshTransportUi();
                                          self->showStatus (rrs::mixfile::appliedStatus (
                                              outcome.tracks, outcome.buses, outcome.sends,
                                              outcome.plugins));

                                          if (! outcome.warnings.isEmpty())
                                              self->showWarning (
                                                  rrs::mixfile::joinMessages (outcome.warnings));

                                          if (self->settings != nullptr)
                                              self->settings->saveIfNeeded();
                                      });
                              });
    }

    void MainComponent::loadDefaultAbReference()
    {
        // P4-3c: the panel resolves `<cm-project>/master/*.wav` (fallback
        // `mix/*.wav`) read-only and calls loadAbReference; MainComponent only
        // routes the host callbacks. Non-concert sessions have the chip disabled
        // with `Ab_NoProjectTip`.
        referencePanel.loadDefaultReference();
    }

    void MainComponent::chooseAbReference()
    {
        // P4-3c: `WAV...` / `Choose WAV...` chooser, `*.wav` only, starting at
        // `lastDir.reference` (fallback: the session folder, else home).
        const auto editFile = session.getEditFile();
        const auto fallback = editFile != juce::File()
                                  ? editFile.getParentDirectory()
                                  : juce::File::getSpecialLocation (
                                        juce::File::userHomeDirectory);
        auto startDir = lastDirectories != nullptr
                            ? lastDirectories->getDirectory (LastDirectoryStore::Kind::reference,
                                                             fallback)
                            : fallback;

        auto chooser = std::make_shared<juce::FileChooser> (tr (TextKey::Ab_ChooseTitle),
                                                            startDir, "*.wav");

        // M3: the chooser is asynchronous — the window/session may be gone by
        // the time the callback runs. Hold a SafePointer and re-check that the
        // session is still the same and the panel still allows a load.
        juce::Component::SafePointer<MainComponent> safeThis (this);
        const int serialAtOpen = session.getSessionSerial();

        chooser->launchAsync (juce::FileBrowserComponent::openMode
                                  | juce::FileBrowserComponent::canSelectFiles,
                              [safeThis, chooser, serialAtOpen] (const juce::FileChooser& fc)
                              {
                                  if (safeThis == nullptr)
                                      return;

                                  const auto file = fc.getResult();

                                  if (file == juce::File())
                                      return;

                                  if (safeThis->session.getSessionSerial() != serialAtOpen)
                                      return;

                                  safeThis->referencePanel.syncFromSession();

                                  if (! safeThis->referencePanel.isActionEnabled (
                                          abrefui::AbPanelAction::chooseFile))
                                      return;

                                  if (safeThis->lastDirectories != nullptr)
                                      safeThis->lastDirectories->rememberFile (
                                          LastDirectoryStore::Kind::reference, file);

                                  safeThis->referencePanel.loadReferenceFile (
                                      file, ab_reference::AbSource::userFile);
                              });
    }

    void MainComponent::openMasteringSettings()
    {
        if (anyExportBusy() || session.getEdit() == nullptr)
            return;

        juce::Component::SafePointer<MainComponent> safe (this);
        const int serialAtOpen = session.getSessionSerial();

        MasteringSettingsDialog::launch (
            this, masteringForSession (session),
            [safe, serialAtOpen] (const WavExportMastering& targets, juce::String& error) -> bool
            {
                auto* self = safe.getComponent();

                if (self == nullptr)
                    return false;

                // The modal dialog is tied to the session it was opened for: if
                // the session was replaced/closed while it was open, drop the edit
                // quietly (never apply targets to another session, never leave the
                // dialog hanging with a "no session" error).
                if (self->session.getSessionSerial() != serialAtOpen)
                    return true;

                if (self->session.getEdit() == nullptr)
                {
                    error = tr (TextKey::Common_NoOpenSession);
                    return false;
                }

                if (! self->session.setMasteringSettings (targets, error))
                {
                    if (error.isNotEmpty())
                        self->showStatus (error, true);

                    return false;
                }

                self->showStatus (masteringui::savedStatusText (targets));
                return true;
            });
    }

    namespace
    {
        /** MP3 companion options for one GUI mix export: the session's export
            settings (MP3 on by default), whole-session metadata (title from the
            template or the WAV stem, track 1/1). */
        struct GuiMp3Choice
        {
            Mp3ExportOptions options;
            juce::String warning;
        };

        GuiMp3Choice mp3OptionsForExport (const Session& session,
                                          const juce::File& destination)
        {
            const auto settings = session.getExportSettings();
            GuiMp3Choice choice;

            auto& options = choice.options;
            options.enabled = settings.mp3Enabled;
            options.tags.title = nfc::normalize (settings.tags.title.trim());
            options.tags.artist = settings.tags.artist;
            options.tags.albumArtist = settings.tags.albumArtist;
            options.tags.album = settings.tags.album;
            options.tags.genre = settings.tags.genre;
            options.tags.year = settings.tags.year;
            options.tags.comment = settings.tags.comment;
            options.tags.track = 1;
            options.tags.trackTotal = 1;

            if (options.tags.title.isEmpty())
                options.tags.title = destination.getFileNameWithoutExtension();

            juce::String error;

            if (options.enabled && ! id3::validate (options.tags, error))
            {
                options.tags.title = destination.getFileNameWithoutExtension();

                if (! id3::validate (options.tags, error))
                {
                    // Never silently drop the MP3 companion: the WAV still
                    // exports and the operator is told what was wrong.
                    options.enabled = false;
                    choice.warning = "MP3 skipped: invalid export tags: " + error;
                }
            }

            return choice;
        }
    }

    void MainComponent::openExportSettings()
    {
        if (anyExportBusy() || session.getEdit() == nullptr)
            return;

        juce::Component::SafePointer<MainComponent> safe (this);
        const int serialAtOpen = session.getSessionSerial();

        ExportSettingsDialog::launch (
            this, session.getExportSettings(),
            [safe, serialAtOpen] (const ExportSettings& settings, juce::String& error) -> bool
            {
                auto* self = safe.getComponent();

                if (self == nullptr)
                    return false;

                if (self->session.getSessionSerial() != serialAtOpen)
                    return true;

                if (self->session.getEdit() == nullptr)
                {
                    error = tr (TextKey::Common_NoOpenSession);
                    return false;
                }

                if (! self->session.setExportSettings (settings, error))
                {
                    if (error.isNotEmpty())
                        self->showStatus (error, true);

                    return false;
                }

                self->showStatus (tr (TextKey::Exp_SavedStatus));
                return true;
            });
    }

    void MainComponent::exportSession()
    {
        flushRegionScenes();
        // Defense-in-depth: never start a WAV export while a stems batch (or
        // another WAV export) is already consuming the Edit.
        if (anyExportBusy())
            return;

        if (session.getEdit() == nullptr)
        {
            showStatus (tr (TextKey::Main_OpenBeforeExport), true);
            return;
        }

        const auto defaultDestination = WavExport::defaultDestinationFor (session.getEditFile());

        auto startDir = lastDirectories != nullptr
                            ? lastDirectories->getDirectory (LastDirectoryStore::Kind::exportFile,
                                                             defaultDestination.getParentDirectory())
                            : defaultDestination.getParentDirectory();

        auto chooser = std::make_shared<juce::FileChooser> (tr (TextKey::Main_ExportWavTitle),
                                                            startDir.getChildFile (defaultDestination.getFileName()),
                                                            "*.wav");

        chooser->launchAsync (juce::FileBrowserComponent::saveMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this, chooser] (const juce::FileChooser& fc)
                              {
                                  auto file = fc.getResult();

                                  if (file == juce::File())
                                      return;

                                  if (! file.hasFileExtension ("wav"))
                                      file = file.withFileExtension ("wav");

                                  if (lastDirectories != nullptr)
                                      lastDirectories->rememberFile (LastDirectoryStore::Kind::exportFile, file);

                                  const auto mp3Choice = mp3OptionsForExport (session, file);
                                  // E: beginWavExport re-checks `anyExportBusy()` and
                                  // shows the MP3 warning itself only once the render
                                  // actually started (no stale overwrite / race).
                                  beginWavExport (file, {},
                                                  tr (TextKey::Main_Exporting24Bit),
                                                  masteringForSession (session),
                                                  mp3Choice.options, mp3Choice.warning);
                              });
    }

    void MainComponent::exportRegion()
    {
        flushRegionScenes();
        // DD: never start a WAV render while a stems batch (or another render)
        // is already consuming the Edit.
        if (anyExportBusy())
            return;

        if (session.getEdit() == nullptr)
        {
            showStatus (tr (TextKey::Main_OpenBeforeExport), true);
            return;
        }

        if (! session.hasSelection())
        {
            showStatus (tr (TextKey::Main_SelectRegionFirst), true);
            return;
        }

        // FR-EXP-2: clamp the region to the arrangement so the file length
        // matches what the engineer sees, and reject an empty result.
        const auto start = session.getSelectionStartSeconds();
        const auto end = juce::jmin (session.getSelectionEndSeconds(), session.getTimelineLengthSeconds());

        if (end <= start)
        {
            showStatus (tr (TextKey::Main_SelectedRegionEmpty), true);
            return;
        }

        auto destination = WavExport::defaultDestinationFor (session.getEditFile());
        destination = destination.getSiblingFile (destination.getFileNameWithoutExtension()
                                                  + " region" + destination.getFileExtension());

        auto startDir = lastDirectories != nullptr
                            ? lastDirectories->getDirectory (LastDirectoryStore::Kind::exportFile,
                                                             destination.getParentDirectory())
                            : destination.getParentDirectory();

        auto chooser = std::make_shared<juce::FileChooser> (tr (TextKey::Main_ExportRegionWavTitle),
                                                            startDir.getChildFile (destination.getFileName()),
                                                            "*.wav");

        chooser->launchAsync (juce::FileBrowserComponent::saveMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this, chooser, start, end] (const juce::FileChooser& fc)
                              {
                                  auto file = fc.getResult();

                                  if (file == juce::File())
                                      return;

                                  if (! file.hasFileExtension ("wav"))
                                      file = file.withFileExtension ("wav");

                                  if (lastDirectories != nullptr)
                                      lastDirectories->rememberFile (LastDirectoryStore::Kind::exportFile, file);

                                  const auto mp3Choice = mp3OptionsForExport (session, file);
                                  beginWavExport (file, { start, end },
                                                  tr (TextKey::Main_ExportingSelectedRegion),
                                                  masteringForSession (session),
                                                  mp3Choice.options, mp3Choice.warning);
                              });
    }

    void MainComponent::beginWavExport (const juce::File& file, WavExport::RenderRange range,
                                        const juce::String& statusText,
                                        WavExport::Mastering mastering,
                                        Mp3ExportOptions mp3,
                                        const juce::String& warningText)
    {
        if (anyExportBusy() || session.getEdit() == nullptr)
            return;

        // Lock the session for the duration of the render: New/Open would reset
        // the Edit the render thread is reading (use-after-free).
        exportInProgress = true;

        // The offline renderer frees the live playback context (and with it input
        // monitoring) and never rebuilds it. Capture the transport state now, on
        // the message thread, and restore it in the completion callback below.
        wavExportTransportState = session.captureTransportForOfflineRender();

        // FR-EXP-1: save and disable the metronome for the render, and restore
        // it once the render ends (the completion callback below runs on success,
        // failure and cancel alike). WavExport::start also enforces this at the
        // render choke point; doing it here keeps the Session/UI state honest
        // while the click is off.
        exportMetronomeWasEnabled = session.isMetronomeEnabled();

        if (exportMetronomeWasEnabled)
            session.setMetronomeEnabled (false);

        refreshTransportUi();
        showStatus (statusText);

        juce::Component::SafePointer<MainComponent> safe (this);
        const int requestId = ++wavExportRequestId;

        // SOLO BYPASS: solo mutes the non-solo tracks for LISTENING only; the
        // export must contain every track (and the bypass is always lifted after).
        // A monitoring FX bypass is also listening-only: lift it before the render.
        session.clearCueMixListening();
        session.clearMonitoringBypass();
        session.stopAbForRender();
        session.setSoloBypassForRender (true);

        exportHandle = WavExport::start (
            *session.getEdit(), file,
            [safe, requestId] (bool success, juce::File result, juce::String error)
            {
                auto* self = safe.getComponent();

                if (self == nullptr)
                    return;

                // P4-2: the user-visible cancel delivered by WavExport is a
                // friendly "cancelled" status, not a failure toast.
                self->finishWavExport (requestId, ! success && error == "Cancelled",
                                       success, result, error);
            },
            true, range, mastering, mp3);

        if (exportHandle == nullptr)
        {
            finishWavExport (requestId, false, false, file,
                             "Could not start the offline render.");
            return;
        }

        // E: the MP3-tag warning belongs to THIS started export; showing it
        // after a successful start keeps `statusText` from being overwritten
        // before/without a render (chooser callback may race `anyExportBusy()`).
        if (warningText.isNotEmpty())
            showStatus (warningText, true);

        // P4-2 (FR-MST-4): modal progress dialog — the message thread keeps
        // pumping (async modal state), the timer below drives the bar from
        // `getProgress()` / `getReportProgress()` and updates the stage text.
        // Cancel calls `cancelAndWait()` then the SAME cleanup as completion.
        // Guarded by getPeer(): no dialog without a desktop window (headless).
        wavExportProgressValue = 0.0;
        wavExportStageMessage = tr (TextKey::Main_ExportRendering);

        if (getPeer() != nullptr)
        {
            auto* progress = new juce::AlertWindow (tr (TextKey::Main_ExportWavTitle),
                                                    wavExportStageMessage,
                                                    juce::MessageBoxIconType::NoIcon);
            progress->addProgressBarComponent (wavExportProgressValue);
            progress->addButton (tr (TextKey::Common_Cancel), 0);

            juce::Component::SafePointer<MainComponent> safeProgress (this);
            const auto destination = file;
            progress->enterModalState (true,
                juce::ModalCallbackFunction::create (
                    [safeProgress, requestId, destination] (int result)
                    {
                        if (safeProgress == nullptr || result != 0)
                            return;

                        auto* self = safeProgress.getComponent();

                        if (self == nullptr || self->wavExportRequestId != requestId
                            || self->exportHandle == nullptr)
                            return;

                        const auto stageBefore = self->exportHandle->getStage();
                        const auto decisionBefore = rrs::wavCancelDecisionFor (stageBefore);

                        // Already failed: the queued completion carries the real
                        // error — let it deliver that rather than masking the
                        // failure as "cancelled".
                        if (decisionBefore == rrs::WavCancelDecision::waitForCompletion)
                            return;

                        // Cancel takes effect promptly: join the renderer/worker
                        // (removes temps, keeps the old destination/report).
                        self->exportHandle->cancelAndWait();

                        // RE-READ the stage after the join: the render/measurement
                        // may have FAILED or COMPLETED between the pre-cancel read
                        // and the join. `failed` wins (queued completion delivers
                        // the real error, never masked as "cancelled"), `done`
                        // finishes as SUCCESS (files installed — never show
                        // "cancelled" for a file on disk), else cancel + cleanup.
                        const auto decisionAfter = rrs::wavCancelDecisionAfterJoin (
                            stageBefore, self->exportHandle->getStage());

                        if (decisionAfter == rrs::WavCancelDecision::waitForCompletion)
                            return;

                        if (decisionAfter == rrs::WavCancelDecision::finishAsSuccess)
                        {
                            self->finishWavExport (requestId, false, true, destination, {});
                            return;
                        }

                        self->finishWavExport (requestId, true, false, {}, {});
                    }),
                /*deleteWhenDismissed*/ false);

            wavExportProgressWindow.reset (progress);
        }
    }

    void MainComponent::finishWavExport (int requestId, bool cancelled, bool success,
                                         const juce::File& result, const juce::String& error)
    {
        if (requestId != wavExportRequestId || ! exportInProgress)
            return;

        // Invalidate any queued completion/modal callback before closing the UI.
        ++wavExportRequestId;

        if (wavExportProgressWindow != nullptr)
        {
            wavExportProgressWindow->exitModalState (1);
            wavExportProgressWindow.reset();
        }

        session.setSoloBypassForRender (false);
        session.clearAbForRender();

        if (exportMetronomeWasEnabled)
            session.setMetronomeEnabled (true);

        exportMetronomeWasEnabled = false;
        exportHandle.reset();
        exportInProgress = false;

        // Rebuild the live playback context and restore the transport that
        // the offline render tore down, so monitoring/playback resume
        // immediately instead of staying dead until a restart.
        session.restoreTransportAfterOfflineRender (wavExportTransportState);
        refreshTransportUi();

        if (cancelled)
            showStatus (tr (TextKey::Main_ExportCancelled));
        else if (success)
            showStatus (tr (TextKey::Main_ExportedWav,
                            { { "path", result.getFullPathName() } }));
        else
            showStatus (tr (TextKey::Main_ExportFailed,
                            { { "error", localizeEngineMessage (error) } }),
                        true);
    }

    namespace
    {
        /** R4-4: checkbox list for the stem-export dialog. JUCE 9's AlertWindow
            has no toggle buttons, so the list is a custom component. */
        class StemTrackSelector final : public juce::Component
        {
        public:
            explicit StemTrackSelector (const juce::StringArray& names)
            {
                for (auto& name : names)
                {
                    auto* toggle = new juce::ToggleButton (name);
                    toggle->setToggleState (true, juce::dontSendNotification);
                    addAndMakeVisible (toggle);
                    toggles.add (toggle);
                }

                addAll.onClick = [this] { setAll (true); };
                addNone.onClick = [this] { setAll (false); };
                addAndMakeVisible (addAll);
                addAndMakeVisible (addNone);

                setSize (420, 30 + juce::jmax (1, names.size()) * 22);
            }

            int getPreferredHeight() const { return 34 + toggles.size() * 22; }

            std::vector<bool> getToggles() const
            {
                std::vector<bool> values;

                for (auto* toggle : toggles)
                    values.push_back (toggle != nullptr && toggle->getToggleState());

                return values;
            }

            void resized() override
            {
                auto area = getLocalBounds().reduced (4);
                auto top = area.removeFromTop (24);
                addAll.setBounds (top.removeFromLeft (64));
                top.removeFromLeft (4);
                addNone.setBounds (top.removeFromLeft (64));

                for (auto* toggle : toggles)
                    toggle->setBounds (area.removeFromTop (22));
            }

        private:
            void setAll (bool on)
            {
                for (auto* toggle : toggles)
                    toggle->setToggleState (on, juce::dontSendNotification);
            }

            juce::OwnedArray<juce::ToggleButton> toggles;
            juce::TextButton addAll { tr (TextKey::Common_All) }, addNone { tr (TextKey::Common_None) };
        };
    }

    void MainComponent::exportStems()
    {
        flushRegionScenes();
        session.clearCueMixListening();

        if (anyExportBusy() || session.getEdit() == nullptr)
        {
            if (session.getEdit() == nullptr)
                showStatus (tr (TextKey::Main_OpenBeforeExport), true);

            return;
        }

        juce::StringArray names;

        for (int i = 0; i < session.getNumAudioTracks(); ++i)
        {
            const auto name = session.getTrackName (i);
            names.add (name.isNotEmpty() ? name
                                          : tr (TextKey::Plugin_TrackFallback,
                                                { { "n", juce::String (i + 1) } }));
        }

        if (names.isEmpty())
        {
            showStatus (tr (TextKey::Main_ThereIsNothing), true);
            return;
        }

        auto* window = new juce::AlertWindow (tr (TextKey::Main_ExportSelectedTracksTitle),
                                             tr (TextKey::Main_ExportSelectTracksPrompt),
                                             juce::MessageBoxIconType::NoIcon);
        window->addCustomComponent (new StemTrackSelector (names));
        window->addButton (tr (TextKey::Main_ExportButton), 1);
        window->addButton (tr (TextKey::Common_Cancel), 0);

        juce::Component::SafePointer<MainComponent> safeSelf (this);

        window->enterModalState (true, juce::ModalCallbackFunction::create (
            [safeSelf, window, names] (int result)
            {
                if (safeSelf == nullptr || result != 1)
                    return;

                auto* selector = dynamic_cast<StemTrackSelector*> (window->getCustomComponent (0));

                if (selector == nullptr)
                    return;

                const auto selected = rrs::stem_select::selectedIndices (selector->getToggles());

                if (selected.empty())
                {
                    safeSelf->showStatus (tr (TextKey::Main_NoTracksSelected), true);
                    return;
                }

                safeSelf->exportStemsTo (selected);
            }), true);
    }

    void MainComponent::exportStemsTo (const std::vector<int>& selectedTracks)
    {
        const auto defaultDir = StemsExport::defaultDirectoryFor (session.getEditFile());

        auto startDir = lastDirectories != nullptr
                            ? lastDirectories->getDirectory (LastDirectoryStore::Kind::exportStems, defaultDir)
                            : defaultDir;

        auto chooser = std::make_shared<juce::FileChooser> (
            tr (TextKey::Main_ExportStemsFolderTitle),
            startDir, juce::String());

        chooser->launchAsync (juce::FileBrowserComponent::openMode
                                  | juce::FileBrowserComponent::canSelectDirectories,
                              [this, chooser, selectedTracks] (const juce::FileChooser& fc)
                              {
                                  auto directory = fc.getResult();

                                  if (directory == juce::File())
                                      return;

                                  if (lastDirectories != nullptr)
                                      lastDirectories->rememberDirectory (LastDirectoryStore::Kind::exportStems,
                                                                          directory);

                                  stemsInProgress = true;

                                  // Same playback-context teardown as the WAV path
                                  // (RenderQueue also uses EditRenderer): snapshot
                                  // before the first job frees the context.
                                  stemsExportTransportState = session.captureTransportForOfflineRender();

                                  refreshTransportUi();
                                  showStatus (tr (TextKey::Main_ExportingStemsStatus));

                                  juce::Component::SafePointer<MainComponent> safe (this);

                                  session.clearMonitoringBypass();
                                  session.stopAbForRender();
                                  session.setSoloBypassForRender (true);

                                  stemsHandle = StemsExport::start (
                                      *session.getEdit(), directory,
                                      [safe] (bool success, juce::File resultDirectory,
                                              int numFiles, juce::String error)
                                      {
                                          auto* self = safe.getComponent();

                                          if (self == nullptr)
                                              return;

                                          self->stemsHandle.reset();
                                          self->stemsInProgress = false;
                                          self->session.setSoloBypassForRender (false);
                                          self->session.clearAbForRender();

                                          if (self->stemsProgressWindow != nullptr)
                                          {
                                              self->stemsProgressWindow->exitModalState (0);
                                              self->stemsProgressWindow.reset();
                                          }

                                          // Restore the playback context/transport
                                          // the stems batch tore down (see WAV path).
                                          self->session.restoreTransportAfterOfflineRender (
                                              self->stemsExportTransportState);
                                          self->refreshTransportUi();

                                          if (success)
                                              self->showStatus (tr (TextKey::Main_ExportedStems,
                                                                    { { "n", juce::String (numFiles) },
                                                                      { "path", resultDirectory.getFullPathName() } }));
                                          else
                                              self->showStatus (tr (TextKey::Main_StemsFailed,
                                                                    { { "error",
                                                                        localizeEngineMessage (error) } }),
                                                                true);
                                      },
                                      /*includeMaster*/ true,
                                      selectedTracks);

                                  if (stemsHandle != nullptr)
                                  {
                                      auto* progress = new juce::AlertWindow (tr (TextKey::Main_ExportingStemsTitle),
                                                                             tr (TextKey::Marker_WritingStems),
                                                                             juce::MessageBoxIconType::NoIcon);
                                      progress->addCustomComponent (new juce::ProgressBar (stemsProgressValue));
                                      progress->addButton (tr (TextKey::Common_Cancel), 0);

                                      juce::Component::SafePointer<MainComponent> safeProgress (this);
                                      progress->enterModalState (true,
                                          juce::ModalCallbackFunction::create (
                                              [safeProgress] (int)
                                              {
                                                  if (safeProgress != nullptr
                                                      && safeProgress->stemsHandle != nullptr)
                                                      safeProgress->stemsHandle->cancel();
                                              }),
                                          false);

                                      stemsProgressWindow.reset (progress);
                                  }
                              });
    }

    void MainComponent::toggleOverlay (juce::Component& panel)
    {
        if (panel.isVisible())
        {
            panel.setVisible (false);
            return;
        }

        pluginBrowser.setVisible (false);
        routingPanel.setVisible (false);
        fxPanel.setVisible (false);
        pianoRoll.setVisible (false);
        markerListPanel.setVisible (false);

        panel.setVisible (true);
        panel.toFront (false);

        // Re-apply the export lock on show: a panel opened (or carried) through a
        // render must not come back clickable mid-render. `refreshTransportUi` clears
        // it again the moment the render ends (the timer plus every export completion
        // calls it).
        panel.setEnabled (! anyExportBusy());

        resized();
    }

    //==============================================================================
    void MainComponent::showAbout()
    {
        const auto juceVersion = juce::String (JUCE_MAJOR_VERSION) + "."
                                 + juce::String (JUCE_MINOR_VERSION) + "."
                                 + juce::String (JUCE_BUILDNUMBER);
        const auto message = tr (TextKey::Main_AboutText,
                                 { { "version", juce::String (RAW_RADIO_STUDIO_VERSION) },
                                   { "juce", juceVersion },
                                   { "tracktion", juce::String (RAW_RADIO_STUDIO_TRACKTION_VERSION) },
                                   { "projects", paths::projectsDirectory().getFullPathName() } });

        juce::NativeMessageBox::showAsync (juce::MessageBoxOptions()
                                               .withIconType (juce::MessageBoxIconType::InfoIcon)
                                               .withTitle (tr (TextKey::Main_AboutTitle))
                                               .withMessage (message)
                                               .withButton (tr (TextKey::Common_Close)),
                                           nullptr);
    }

    void MainComponent::showSettings()
    {
        juce::AlertWindow window (tr (TextKey::Common_Settings),
                                  tr (TextKey::Main_SettingsAutosaveText,
                                      { { "path", paths::projectsDirectory().getFullPathName() } }),
                                  juce::MessageBoxIconType::NoIcon);
        window.addTextEditor ("autosave", juce::String (session.getAutosaveIntervalSeconds()));

        // P0.5: Language selector — System (localised) / English / Русский. The
        // choice is written to the app PropertiesFile only and takes effect after
        // a restart (live retranslate is out of scope).
        const juce::StringArray languageItems { tr (TextKey::Main_LanguageSystem),
                                                tr (TextKey::Main_LanguageEnglish),
                                                tr (TextKey::Main_LanguageRussian) };
        window.addComboBox ("language", languageItems, tr (TextKey::Main_LanguageLabel));

        if (auto* box = window.getComboBoxComponent ("language"))
        {
            const int current = languageSetting == LanguageSetting::En ? 1
                              : (languageSetting == LanguageSetting::Ru ? 2 : 0);
            box->setSelectedItemIndex (current, juce::dontSendNotification);
        }

        window.addButton (tr (TextKey::Common_Ok), 1);
        window.addButton (tr (TextKey::Common_Cancel), 0);

        if (window.runModalLoop() == 1)
        {
            const auto seconds = juce::jmax (0, window.getTextEditorContents ("autosave").getIntValue());
            session.setAutosaveIntervalSeconds (seconds);

            LanguageSetting selectedSetting = languageSetting;

            if (auto* box = window.getComboBoxComponent ("language"))
            {
                switch (box->getSelectedItemIndex())
                {
                    case 1:  selectedSetting = LanguageSetting::En; break;
                    case 2:  selectedSetting = LanguageSetting::Ru; break;
                    default: selectedSetting = LanguageSetting::System; break;
                }
            }

            const bool languageChanged = selectedSetting != languageSetting;
            languageSetting = selectedSetting;

            if (settings != nullptr)
            {
                settings->setValue ("autosaveSeconds", seconds);
                settings->setValue (languageSettingKey, languageSettingToString (languageSetting));
                settings->saveIfNeeded();
            }

            showStatus (tr (TextKey::Main_AutosaveIntervalStatus,
                            { { "n", juce::String (seconds) } }));

            if (languageChanged)
                juce::NativeMessageBox::showAsync (
                    juce::MessageBoxOptions()
                        .withIconType (juce::MessageBoxIconType::InfoIcon)
                        .withTitle (tr (TextKey::Main_LanguageLabel))
                        .withMessage (tr (TextKey::Main_LanguageRestartPrompt))
                        .withButton (tr (TextKey::Common_Ok)),
                    nullptr);

            refreshTransportUi();
        }
    }

    //==============================================================================
    void MainComponent::loadSettings()
    {
        juce::PropertiesFile::Options options;
        options.applicationName    = "raw-radio-studio";
        options.filenameSuffix     = "settings";
        options.folderName         = "raw-radio-studio";
        options.osxLibrarySubFolder = "Application Support";

        settings = std::make_unique<juce::PropertiesFile> (options);

        // P0.5: `ui.language` (app file only) — explicit En/Ru wins, System reads
        // the OS locale. Resolved before the UI is built (the delegating ctor
        // already did this before member construction; re-reading here keeps
        // loadSettings the single documented owner of the setting).
        languageSetting = parseLanguageSetting (settings->getValue (languageSettingKey));
        setCurrentLanguage (resolveLanguage (languageSetting, juce::SystemStats::getUserLanguage()));

        settingsStorage = std::make_unique<SettingsStorage> (*settings);
        lastDirectories = std::make_unique<LastDirectoryStore> (*settingsStorage);

        // Epic 8 phase 1a: restore the sidebar / mixer / lane-height UI state.
        applyLoadedUiState();
    }

    void MainComponent::persistTimelineView()
    {
        if (settings != nullptr)
        {
            settings->setValue ("ui.timelineView",
                                juce::JSON::toString (timeline_view::toVar (timelineView)));
            settings->saveIfNeeded();
        }

        timelinePersistPending = false;
    }

    void MainComponent::persistTimelineViewSoon()
    {
        // D7: coalesce a wheel gesture into ONE settings write (see the header).
        timelinePersistPending = true;
        timelinePersistDueMs = juce::Time::getMillisecondCounterHiRes()
                               + timelinePersistDelayMs;
    }

    //==============================================================================
    // Epic 8 phase 4: ruler controls, time snap (E8-4.2/E8-4.3)
    void MainComponent::persistTimeSnap()
    {
        if (settings == nullptr)
            return;

        settings->setValue ("ui.timeSnapEnabled", timeSnapEnabled);
        settings->setValue ("ui.timeSnapSeconds",
                           timesnap::stepSettingName (timeSnapSeconds));
        settings->saveIfNeeded();
    }

    void MainComponent::setTimeSnap (bool enabled, double seconds)
    {
        const double valid = timesnap::validStepOr (seconds);

        if (enabled == timeSnapEnabled
            && std::abs (valid - timeSnapSeconds) <= 1.0e-9)
            return;

        timeSnapEnabled = enabled;
        timeSnapSeconds = valid;
        persistTimeSnap();
        pushTimelineControls();
        timeline.repaint();
        repaint();

        if (timeSnapEnabled)
            showStatus (tr (TextKey::Timeline_SnapStatusOn,
                            { { "s", juce::String (timesnap::stepSettingName (timeSnapSeconds)) } }));
        else
            showStatus (tr (TextKey::Timeline_SnapStatusOff));
    }

    void MainComponent::cycleTimeSnap()
    {
        if (! timeSnapEnabled)
            setTimeSnap (true, 0.1);
        else if (std::abs (timeSnapSeconds - 0.1) <= 1.0e-9)
            setTimeSnap (true, 0.25);
        else if (std::abs (timeSnapSeconds - 0.25) <= 1.0e-9)
            setTimeSnap (true, 1.0);
        else
            setTimeSnap (false, timeSnapSeconds);
    }

    void MainComponent::showTimeSnapMenu (juce::Point<int> screenPosition)
    {
        juce::PopupMenu menu;
        menu.addSectionHeader (tr (TextKey::Timeline_SnapMenuHeader));
        menu.addItem (1, tr (TextKey::Timeline_SnapOptionOff), true, ! timeSnapEnabled);
        menu.addSeparator();
        menu.addItem (2, tr (TextKey::Timeline_SnapOptionTenth), true,
                      timeSnapEnabled && std::abs (timeSnapSeconds - 0.1) <= 1.0e-9);
        menu.addItem (3, tr (TextKey::Timeline_SnapOptionQuarter), true,
                      timeSnapEnabled && std::abs (timeSnapSeconds - 0.25) <= 1.0e-9);
        menu.addItem (4, tr (TextKey::Timeline_SnapOptionSecond), true,
                      timeSnapEnabled && std::abs (timeSnapSeconds - 1.0) <= 1.0e-9);

        juce::Component::SafePointer<MainComponent> safe (this);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (
                                juce::Rectangle<int> (screenPosition.x, screenPosition.y, 1, 1)),
                            [safe] (int result)
                            {
                                auto* self = safe.getComponent();

                                if (self == nullptr || result == 0)
                                    return;

                                if (result == 1)
                                    self->setTimeSnap (false, self->timeSnapSeconds);
                                else if (result == 2)
                                    self->setTimeSnap (true, 0.1);
                                else if (result == 3)
                                    self->setTimeSnap (true, 0.25);
                                else if (result == 4)
                                    self->setTimeSnap (true, 1.0);
                            });
    }

    void MainComponent::pushTimelineControls()
    {
        const auto length = session.getTimelineLengthSeconds();
        const auto view = timeline_view::clamp (timelineView, length);

        timeline.setControls ({ timeline_view::canZoomIn (view, length),
                                timeline_view::canZoomOut (view, length),
                                timeline_view::isFitView (view, length),
                                timeSnapEnabled, timeSnapSeconds });
    }

    double MainComponent::timelineButtonAnchor() const
    {
        const auto length = session.getTimelineLengthSeconds();
        const auto view = timeline_view::clamp (timelineView, length);
        const auto head = session.getPositionSeconds();

        if (head >= view.originSeconds && head <= view.originSeconds + view.spanSeconds)
            return head;

        return view.originSeconds + view.spanSeconds * 0.5;
    }

    void MainComponent::zoomTimelineBy (double factor, double anchorSeconds)
    {
        if (session.getEdit() == nullptr || ! (factor > 0.0))
            return;

        timelineView = timeline_view::zoomAt (timelineView, factor, anchorSeconds,
                                              session.getTimelineLengthSeconds());
        timelineViewInitialised = true;
        noteUserTimelineViewChange();
        pushTimelineControls();
        repaint();
    }

    void MainComponent::timelineZoomIn()
    {
        zoomTimelineBy (timeline_view::zoomButtonStep, timelineButtonAnchor());
    }

    void MainComponent::timelineZoomOut()
    {
        zoomTimelineBy (1.0 / timeline_view::zoomButtonStep, timelineButtonAnchor());
    }

    void MainComponent::timelineFit()
    {
        timelineView = timeline_view::fitAll (session.getTimelineLengthSeconds(),
                                              timelineView.followPlayhead);
        timelineViewInitialised = true;
        noteUserTimelineViewChange();
        pushTimelineControls();
        repaint();
        showStatus (tr (TextKey::Main_TimelineFit));
    }

    void MainComponent::saveSettings()
    {
        if (settings != nullptr && session.getEditFile() != juce::File())
        {
            settings->setValue ("lastSession", session.getEditFile().getFullPathName());
            settings->saveIfNeeded();
        }
    }

    //==============================================================================
    void MainComponent::runStartupRecovery()
    {
        auto lastSession = paths::defaultEditFile();

        if (settings != nullptr)
        {
            const auto stored = settings->getValue ("lastSession");

            if (stored.isNotEmpty())
                lastSession = juce::File (stored);
        }

        const auto info = Session::detectRecovery (lastSession);

        // Only a clean previous exit (no startup sentinel, no unsaved temp
        // version) may auto-open the last session. Any interruption ALWAYS shows
        // the dialog below - the user must explicitly Restore or Discard.
        if (! info.interrupted())
        {
            if (lastSession.existsAsFile())
                session.open (lastSession);
            else
                session.createNew (lastSession);

            onSessionOpened();
            return;
        }

        juce::String message;

        // Only claim an unclean close when the startup sentinel was actually
        // present. A leftover temp version can also survive a *clean* exit (it
        // is written by autosave and only consumed by the next save), so use
        // neutral wording in that case rather than accusing the app of crashing.
        message << tr (info.uncleanShutdown ? TextKey::Recovery_UncleanClose
                                            : TextKey::Recovery_UnsavedFound);

        if (info.hasTempEdit)
            message << tr (TextKey::Recovery_AutosaveAvailable);

        if (! info.candidateRecordings.isEmpty())
            message << tr (TextKey::Recovery_Recordings,
                           { { "n", juce::String (info.candidateRecordings.size()) } });

        message << tr (TextKey::RecoveryPrompt);

        juce::Component::SafePointer<MainComponent> safe (this);

        juce::NativeMessageBox::showAsync (
            juce::MessageBoxOptions()
                .withIconType (juce::MessageBoxIconType::WarningIcon)
                .withTitle (tr (TextKey::Recovery_Title))
                .withMessage (message)
                .withButton (tr (TextKey::Recovery_Restore))
                .withButton (tr (TextKey::Main_Discard)),
            [safe, info, lastSession] (int result)
            {
                auto* self = safe.getComponent();

                if (self == nullptr)
                    return;

                if (result == 0) // Restore
                {
                    bool restoreFailed = false;

                    if (info.hasTempEdit)
                        restoreFailed = ! self->session.applyTempEditRecovery (info);

                    if (lastSession.existsAsFile())
                        self->session.open (lastSession);
                    else
                        self->session.createNew (lastSession);

                    self->onSessionOpened();

                    // Never silently open the stale file: if the temp version
                    // could not be applied, say so (the last saved session is
                    // what was opened above).
                    if (restoreFailed)
                        self->showStatus (tr (TextKey::Recovery_RestoreFailed), true);

                    const auto recovered = self->session.importOrphanedRecordings();
                    const auto report = self->session.getLastRecordingRecovery();

                    // Never a silent recovery: always report what was imported
                    // and, when a file had to be skipped, why (an empty take can
                    // simply mean a crash before any audio reached disk).
                    if (report.imported > 0 || ! report.skippedFiles.isEmpty())
                    {
                        auto recoveryMessage = tr (TextKey::Recovery_Summary,
                                                   { { "summary", report.summary() } });

                        if (! report.skippedFiles.isEmpty())
                            recoveryMessage << tr (TextKey::Recovery_SkippedPrefix)
                                            << report.skippedFiles.joinIntoString ("; ");

                        std::cout << "[recovery] " << recoveryMessage << std::endl;
                        self->showStatus (recoveryMessage, ! report.skippedFiles.isEmpty());
                    }

                    juce::ignoreUnused (recovered);
                }
                else // Discard: drop the recovered changes, start from the last saved state
                {
                    if (info.hasTempEdit)
                        info.tempEditFile.deleteFile();

                    if (lastSession.existsAsFile())
                        self->session.open (lastSession);
                    else
                        self->session.createNew (lastSession);

                    self->onSessionOpened();
                }
            });
    }

    void MainComponent::onSessionOpened()
    {
        // P3-3: the in-process FX clipboard is cleared on New / Open / session close.
        rrs::transferui::clearClipboard();

        // A new/opened session has different tracks: drop any stale selection so
        // Remove track can never target a track index from the previous edit.
        selectClip (-1, -1);
        clearAutomationSelection();
        cancelAutomationDrag();
        automationCacheDirty = true;
        lastSceneRegionForLaneCache = 0;
        closeFxPicker();

        // C3: the FX window describes the previous session's tracks/plugins.
        fxPanel.setVisible (false);

        // P0-3: restore the persisted "Scenes follow regions" preference now that the
        // new Edit exists (never before a session). With the mode ON the restore
        // applies the active region's scene (or BASE) through the controller with
        // persist=false; a playhead in a gap keeps BASE and switches on the next tick.
        {
            juce::String sceneModeError;

            if (scenesFollowRegionsPreference)
            {
                if (sceneController.isSceneModeEnabled())
                    sceneController.tick(); // syncSession applies the new Edit's active scene
                else if (! sceneController.setSceneModeEnabled (true, sceneModeError,
                                                                /*applyActiveRegionScene*/ true)
                         && sceneModeError.isNotEmpty())
                    showStatus (sceneModeError, true);
            }
            else if (sceneController.isSceneModeEnabled())
            {
                sceneController.setSceneModeEnabled (false, sceneModeError);
            }

            scenesFollowRegionsRestored = sceneController.isSceneModeEnabled()
                                          && scenesFollowRegionsPreference;

            // P0-3: the stored preference follows the ACTUAL controller mode after the
            // restore attempt — a failed restore turns it OFF instead of leaving the
            // checkbox OFF while the file still says ON (and silently retrying later).
            const bool storedBefore = scenesFollowRegionsPreference;
            scenesFollowRegionsPreference = regionscenes::syncFollowRegionsPreference (
                scenesFollowRegionsPreference, sceneController.isSceneModeEnabled());

            if (scenesFollowRegionsPreference != storedBefore && settings != nullptr)
            {
                settings->setValue (
                    regionscenes::followRegionsSettingKey,
                    regionscenes::serializeFollowRegionsSetting (scenesFollowRegionsPreference));
                settings->saveIfNeeded();
            }
        }

        // Concert provenance belongs to the concert-master import only. Set it on
        // every open (startup restore and the ordinary Open chooser take this
        // path too), never only in the "Open concert session" handler.
        sessionProvenanceTitle.clear();

        if (session.isConcertSession())
            if (auto* project = session.getStudioProject())
                sessionProvenanceTitle = project->getConcert().isNotEmpty() ? project->getConcert()
                                                                           : project->getSlug();

        // Epic 8 phase 2: build the clip-thumbnail cache for the new session's
        // clips now (off the paint path). LW-2: the live-take thumbnails belong to
        // the previous session's takes - drop them with it.
        liveThumbnails.clear();
        preloadClipThumbnails();

        titleLabel.setText (tr (TextKey::Main_TitleWithName,
                                { { "name", sessionProvenanceTitle.isNotEmpty()
                                                    ? sessionProvenanceTitle
                                                    : session.getSessionName() } }),
                            juce::dontSendNotification);

        if (settings != nullptr)
        {
            settings->setValue ("lastSession", session.getEditFile().getFullPathName());
            session.setAutosaveIntervalSeconds (settings->getIntValue ("autosaveSeconds", 30));
            settings->saveIfNeeded();
        }

        dragWindowFrozen = false;
        dragWindowSpan = 0.0;

        // R2-A3d: one diagnostic line per open - clip resolution + audio device —
        // so a silent session can be explained from the log alone.
        {
            const auto resolution = session.inspectConcertClips();
            const auto device = audio.hasActiveDevice()
                                    ? audio.getCurrentDeviceName() + " @ "
                                          + juce::String (audio.getCurrentSampleRate(), 0) + " Hz"
                                    : juce::String ("none");

            std::cerr << "[session] clips: " << resolution.resolved << "/" << resolution.total
                      << ", missing=" << resolution.missing.size()
                      << ", editLength="
                      << (session.getEdit() != nullptr
                              ? session.getEdit()->getLength().inSeconds()
                              : 0.0)
                      << ", device=" << device.toStdString() << std::endl;

            // D1/D3: a deferred save of the session we just REPLACED is reported here,
            // once, from its sticky slot (`lastError` cannot carry it — the open path
            // clears that).
            const auto replacedSaveError = session.consumePendingSaveError();
            lastShownWarningSeq = session.getNewestStudioWarningSeq();
            shownWarningSessionSerial = session.getSessionSerial();
            const int ignoredOrphanCurves = session.getIgnoredOrphanAutomationCount();

            if (replacedSaveError.isNotEmpty())
                showStickyStatus (tr (TextKey::Main_SessionOpenedButPrevious,
                                      { { "reason",
                                          localizeEngineMessage (replacedSaveError) } }));
            else if (! resolution.missing.isEmpty())
                showStatus (tr (TextKey::Main_ClipsMissingAudio,
                                { { "n", juce::String (resolution.missing.size()) },
                                  { "e", resolution.missing[0] } }),
                            true);
            else if (session.getLastError().isNotEmpty())
                showStatus (session.getLastError(), true);
            else if (ignoredOrphanCurves > 0)
                showWarning (tr (TextKey::Auto_OrphanIgnored,
                                 { { "n", juce::String (ignoredOrphanCurves) } }));
            else
                showStatus (tr (TextKey::Main_SessionOpened,
                                { { "path", session.getEditFile().getFullPathName() } }));
        }

        // The Inputs/Tracks panel reads the NEW session's model: rebuild it on every
        // open (the old code did it only for a concert recording, so a studio session
        // kept the previous session's rows — review P0 #1).
        inputsTracksPanel.refreshStructure();

        // Epic 9 (R2-A3): the concert strips exist only for a recording session
        // (an imported R1 concert stays on the normal layout).
        if (session.isConcertRecordingSession())
        {
            resized();
        }
        else
        {
            concertLimitMinutes = 0.0;
            concertTakeStartedMs = 0;
        }

        refreshTransportUi();
        timeline.repaint();
    }

    //==============================================================================
    void MainComponent::updateRecordHud()
    {
        const auto* recorder = session.getConcertRecorder();

        if (recorder == nullptr)
        {
            if (recordHudLabel.getText().isNotEmpty())
            {
                recordHudLabel.setText ({}, juce::dontSendNotification);
                recordHudTakeId.clear();
                lastRecordHudText.clear();
            }

            return;
        }

        const auto takeId = recorder->getPlan().getSessionId();
        const auto nowMs = juce::Time::currentTimeMillis();

        // M6: the take identity is the plan's session id, NOT the recorder pointer (a new
        // take can reuse the same address, and the device-lost alert must still fire again).
        if (takeId != recordHudTakeId)
        {
            recordHudTakeId = takeId;
            recordHudAlertShown = false;
            recordHudLastProbeMs = 0;
            lastRecordHudText.clear();
        }

        // M3 + Major-2: `getBytesFreeOnVolume()` is a synchronous `statvfs` and never runs
        // while the take rolls. The START value comes from the disk guard
        // (`Session::getConcertFreeBytesAtStart()`); afterwards — and only once the recorder
        // stopped — it is re-measured at most every 15 s. In between, the HUD ESTIMATES the
        // headroom from the recorder's RT-safe frame counter, so `LOW DISK` really fires
        // during a long take (32 ch x 24/48 is ~16.6 GB/h).
        if (recordHudLastProbeMs == 0)
        {
            recordHudFreeBytes = session.getConcertFreeBytesAtStart();
            recordHudProbeFrames = recorder->getTakeFrames();
            recordHudLastProbeMs = juce::jmax ((juce::int64) 1, nowMs);
        }
        else if (! recorder->isActive() && nowMs - recordHudLastProbeMs >= 15000)
        {
            const auto root = session.getConcertSessionRoot();
            const auto measured = root != juce::File() ? root.getBytesFreeOnVolume() : -1;

            if (measured >= 0)
            {
                recordHudFreeBytes = measured;
                recordHudProbeFrames = recorder->getTakeFrames();
            }

            recordHudLastProbeMs = juce::jmax ((juce::int64) 1, nowMs);
        }

        recordhud::State state;
        state.active = recorder->isActive();
        state.deviceLost = recorder->wasDeviceLost();
        state.interrupted = recorder->wasInterrupted();
        state.channels = (int) recorder->getPlan().getChannels().size();
        state.xruns = recorder->getXrunCount();

        // Major-2: the live headroom is `freeAtProbe - bytes written since the probe`.
        // Cheap arithmetic on a counter the recorder already keeps — no filesystem call.
        state.freeBytes = recordhud::estimateFreeBytes (recordHudFreeBytes, recordHudProbeFrames,
                                                       recorder->getTakeFrames(), state.channels);

        const auto firstFrameMs = recorder->getFirstFrameTimeMs();
        state.elapsedMs = firstFrameMs > 0 ? nowMs - firstFrameMs : 0;

        const auto text = recordhud::formatHud (state);

        if (text != lastRecordHudText)
        {
            lastRecordHudText = text;

            // M1: the HUD owns its OWN line, so a warning in the status line survives it.
            recordHudLabel.setText (text, juce::dontSendNotification);
            recordHudLabel.setColour (juce::Label::textColourId,
                                      state.deviceLost ? brand::errorText : brand::textSecondary);
        }

        if (recordhud::shouldShowDeviceLostAlert (state.deviceLost, recordHudAlertShown))
        {
            recordHudAlertShown = true;

            juce::NativeMessageBox::showAsync (
                juce::MessageBoxOptions()
                    .withIconType (juce::MessageBoxIconType::WarningIcon)
                    .withTitle (tr (TextKey::Main_RecordingLostTitle))
                    .withMessage (recordhud::deviceLostAlertText (state))
                    .withButton (tr (TextKey::Common_Ok)),
                nullptr);
        }
    }

    //==============================================================================
    void MainComponent::changeListenerCallback (juce::ChangeBroadcaster*)
    {
        // M-3: any session change (edit, undo/redo, mode, recipe/scene...) invalidates
        // the automation-lane cache; the 10 Hz refresh then rebuilds once and goes
        // back to a near no-op while idle.
        automationCacheDirty = true;

        // Live region scenes: an operator edit (a fader, a send, ...) schedules the
        // debounced auto-save into the active region's scene. Ignored while our own
        // scene apply / a render is in flight.
        sceneController.notifySessionChanged();

        // The track/clip set changed (Epic 8 phase 2): forget the live takes when
        // recording stopped, create the thumbnails we need OFF the paint path, and
        // drop the stale ones. (LW-2/M1: `liveThumbnails` is cleared in
        // `timerCallback`, which is guaranteed to run even if no change message
        // arrives on the last frame.)
        if (! session.isRecording() && liveThumbnails.size() > 0)
            liveThumbnails.clear();

        preloadClipThumbnails();
        pruneClipThumbnails();

        // D1/D2: warnings are shown ONCE, by sequence. The session identity resets the
        // bookkeeping (a new/open bumps the serial and clears the list, so anything left
        // from the previous session is dropped), and `collectStudioWarningsSince` returns
        // only entries the status bar has not shown yet — the flush failure is not in this
        // channel at all (it has its own sticky consumer), so nothing is printed twice.
        if (session.getSessionSerial() != shownWarningSessionSerial)
        {
            shownWarningSessionSerial = session.getSessionSerial();
            lastShownWarningSeq = 0;
        }

        juce::StringArray newWarnings;
        lastShownWarningSeq = session.collectStudioWarningsSince (lastShownWarningSeq,
                                                                 newWarnings);

        if (! newWarnings.isEmpty())
            showStatus (newWarnings[newWarnings.size() - 1], true);

        // The device-lost finalize arrives as a change message; pick it up here too.
        updateRecordHud();

        refreshTransportUi();
    }

    //==============================================================================
    // Epic 8 phase 1a - sidebar / lane scroll / height preset state.
    //==============================================================================
    autolane::StackParams MainComponent::automationStackParams() const
    {
        autolane::StackParams params;
        params.numTracks = session.getEdit() != nullptr ? session.getNumAudioTracks() : 0;
        params.selectedTrackIndex = selectedTrackIndex;
        params.scrollOffsetY = laneScrollOffsetY;
        params.preset = trackHeightPreset;
        params.trackLaneOpen = automationLaneOpen;
        params.masterLaneOpen = automationMasterLaneOpen;
        return params;
    }

    void MainComponent::scrollBarMoved (juce::ScrollBar*, double newRangeStart)
    {
        if (updatingLaneScrollBar)
            return;

        laneScrollOffsetY = autolane::clampScrollOffset ((int) std::lround (newRangeStart),
                                                         trackLaneArea, automationStackParams());
        rebuildTrackLaneRects();
        repaint();
    }

    void MainComponent::updateLaneScrollBar()
    {
        if (laneScrollBar == nullptr)
            return;

        const auto params = automationStackParams();
        const int numTracks = params.numTracks;
        const int laneHeight = track_lane::uniformLaneHeight (trackLaneArea.getHeight(), numTracks,
                                                              trackHeightPreset);
        const int maxOffset = autolane::maxScrollOffset (trackLaneArea, params);

        laneScrollOffsetY = juce::jlimit (0, maxOffset, laneScrollOffsetY);

        const bool scroll = maxOffset > 0;
        laneScrollBar->setVisible (scroll);

        const juce::ScopedValueSetter<bool> guard (updatingLaneScrollBar, true);

        if (scroll)
        {
            laneScrollBar->setRangeLimits (0.0, (double) (maxOffset + juce::jmax (0, trackLaneArea.getHeight())));
            laneScrollBar->setCurrentRange ((double) laneScrollOffsetY,
                                            (double) juce::jmax (1, trackLaneArea.getHeight()));
            laneScrollBar->setSingleStepSize (juce::jmax (8, laneHeight / 2));
        }
        else
        {
            laneScrollBar->setRangeLimits (0.0, 1.0);
            laneScrollBar->setCurrentRange (0.0, 1.0);
        }
    }

    void MainComponent::setTrackHeightPreset (int preset)
    {
        const int clamped = juce::jlimit (0, 2, preset);

        if (clamped == trackHeightPreset)
            return;

        trackHeightPreset = clamped;
        laneScrollOffsetY = 0;

        updateLaneScrollBar();
        rebuildTrackLaneRects();
        persistUiState();
        resized(); // the Channels summary text and the lane geometry both change
        repaint();
    }

    void MainComponent::showHeightPresetMenu()
    {
        juce::PopupMenu menu;
        menu.addSectionHeader (tr (TextKey::Main_TrackHeightHeader));
        menu.addItem (1, tr (TextKey::Main_HeightCompact), true, trackHeightPreset == 0);
        menu.addItem (2, tr (TextKey::Main_HeightNormal), true, trackHeightPreset == 1);
        menu.addItem (3, tr (TextKey::Main_HeightLarge), true, trackHeightPreset == 2);
        menu.addSeparator();
        menu.addSectionHeader (tr (TextKey::Main_LayoutHeader));
        menu.addItem (4, tr (TextKey::Main_ShowMeterPanel), true, showMeterPanel);

        juce::Component::SafePointer<MainComponent> safe (this);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&heightPresetButton),
                            [safe] (int result)
                            {
                                auto* self = safe.getComponent();

                                if (self == nullptr)
                                    return;

                                if (result >= 1 && result <= 3)
                                {
                                    self->setTrackHeightPreset (result - 1);
                                }
                                else if (result == 4)
                                {
                                    self->showMeterPanel = ! self->showMeterPanel;

                                    if (self->settings != nullptr)
                                    {
                                        self->settings->setValue ("ui.showMeterPanel",
                                                                  self->showMeterPanel);
                                        self->settings->saveIfNeeded();
                                    }

                                    self->resized();
                                }
                            });
    }

    void MainComponent::showWaveformMenu()
    {
        juce::PopupMenu menu;
        menu.addSectionHeader (tr (TextKey::Main_WaveformHeader));
        menu.addItem (1, tr (TextKey::Main_ScaleLinear), true, waveformScale == clipwave::WaveformScale::linear);
        menu.addItem (2, tr (TextKey::Main_ScaleDb), true, waveformScale == clipwave::WaveformScale::decibel);
        menu.addSeparator();
        menu.addItem (3, tr (TextKey::Main_NormalisePeaks), true, waveformNormalise);

        juce::Component::SafePointer<MainComponent> safe (this);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&waveformButton),
                            [safe] (int result)
                            {
                                auto* self = safe.getComponent();

                                if (self == nullptr || result == 0)
                                    return;

                                if (result == 1)
                                    self->setWaveformScale (clipwave::WaveformScale::linear);
                                else if (result == 2)
                                    self->setWaveformScale (clipwave::WaveformScale::decibel);
                                else if (result == 3)
                                    self->setWaveformNormalise (! self->waveformNormalise);
                            });
    }

    void MainComponent::setWaveformScale (clipwave::WaveformScale scale)
    {
        if (scale == waveformScale)
            return;

        waveformScale = scale;
        persistUiState();
        repaint();
    }

    void MainComponent::setWaveformNormalise (bool on)
    {
        if (on == waveformNormalise)
            return;

        waveformNormalise = on;
        persistUiState();
        repaint();
    }

    juce::String MainComponent::channelsSummaryText() const
    {
        const int numTracks = session.getNumAudioTracks();
        const int laneHeight = track_lane::uniformLaneHeight (trackLaneArea.getHeight(), numTracks,
                                                              trackHeightPreset);

        // Show the *effective* lane height (what the lanes actually get), not just
        // the preset - with the 56 px floor + scroll they can differ.
        auto text = numTracks == 1
                        ? tr (TextKey::Main_ChannelsSummaryOne,
                              { { "h", juce::String (laneHeight) },
                                { "n", juce::String (numTracks) } })
                        : tr (TextKey::Main_ChannelsSummaryMany,
                              { { "h", juce::String (laneHeight) },
                                { "n", juce::String (numTracks) } });

        if (autolane::needsScroll (trackLaneArea, automationStackParams()))
            text << tr (TextKey::Main_ScrollSuffix);

        return text;
    }

    juce::String MainComponent::statusText() const
    {
        return tr (TextKey::Main_StatusText,
                   { { "tracks", juce::String (session.getNumAudioTracks()) },
                     { "inputs", juce::String (audio.getNumActiveInputChannels()) },
                     { "buffer", juce::String (audio.getCurrentBufferSize()) },
                     { "rate", juce::String ((int) audio.getCurrentSampleRate()) },
                     { "lat", juce::String (audio.getEstimatedRoundTripLatencyMs(), 1) } });
    }

    void MainComponent::persistUiState()
    {
        if (settings == nullptr)
            return;

        settings->setValue ("ui.sidebarWidth", sidebarPanel.getWidthValue());
        settings->setValue ("ui.sidebarCollapsed", sidebarPanel.isCollapsed());
        settings->setValue ("ui.sidebarSections", sidebar::encodeSections (sidebarPanel.getSections()));
        settings->setValue ("ui.trackHeightPreset", trackHeightPreset);
        settings->setValue ("ui.mixerCollapsed", mixerPanel.isCollapsed());
        settings->setValue ("ui.inputsCollapsed", inputsTracksPanel.isCollapsed());
        settings->setValue (languageSettingKey, languageSettingToString (languageSetting));
        settings->setValue ("ui.waveformScale", clipwave::waveformScaleToString (waveformScale));
        settings->setValue ("ui.waveformNormalise",
                           clipwave::waveformNormaliseToString (waveformNormalise));
        settings->setValue ("ui.timeSnapEnabled", timeSnapEnabled);
        settings->setValue ("ui.timeSnapSeconds",
                           timesnap::stepSettingName (timeSnapSeconds));
        settings->setValue (autolane::laneOpenSettingKey, automationLaneOpen);
        settings->setValue (autolane::masterLaneOpenSettingKey, automationMasterLaneOpen);
        settings->setValue (autolane::paramSettingKey,
                            autolane::paramSettingValue (automationParam));
        settings->setValue (autolane::masterParamSettingKey,
                            autolane::paramSettingValue (automationMasterParam));
        settings->setValue (autolane::fxTargetSettingKey, automationFxTarget);
        settings->setValue (autolane::masterFxTargetSettingKey, automationMasterFxTarget);
        settings->setValue (autosnap::settingKey, autosnap::gridSettingName (automationSnap));
        settings->setValue (regionscenes::followRegionsSettingKey,
                            regionscenes::serializeFollowRegionsSetting (
                                scenesFollowRegionsPreference));

        // P0-2: geometry is written on the end of a drag/resize gesture (never per
        // pixel). Before the window was laid out for the first time only the old
        // size keys are written, preserving the old on-disk shape.
        if (fxWindowGeometryInitialised)
        {
            settings->setValue (fxwin::windowXKey, fxWindowGeometry.x);
            settings->setValue (fxwin::windowYKey, fxWindowGeometry.y);
            settings->setValue (fxwin::windowWidthKey, fxWindowGeometry.width);
            settings->setValue (fxwin::windowHeightKey, fxWindowGeometry.height);
        }
        else
        {
            settings->setValue (fxwin::windowWidthKey, fxWindowPreferredSize.width);
            settings->setValue (fxwin::windowHeightKey, fxWindowPreferredSize.height);
        }

        if (markupWindowGeometryInitialised)
        {
            settings->setValue (overlaywin::settingKey (overlaywin::markupWindowKeyPrefix,
                                                        overlaywin::Field::x),
                                markupWindowGeometry.x);
            settings->setValue (overlaywin::settingKey (overlaywin::markupWindowKeyPrefix,
                                                        overlaywin::Field::y),
                                markupWindowGeometry.y);
            settings->setValue (overlaywin::settingKey (overlaywin::markupWindowKeyPrefix,
                                                        overlaywin::Field::width),
                                markupWindowGeometry.width);
            settings->setValue (overlaywin::settingKey (overlaywin::markupWindowKeyPrefix,
                                                        overlaywin::Field::height),
                                markupWindowGeometry.height);
        }

        settings->saveIfNeeded();
    }

    void MainComponent::applyLoadedUiState()
    {
        if (settings == nullptr)
            return;

        sidebarPanel.setWidthValue (settings->getIntValue ("ui.sidebarWidth", sidebar::defaultWidth));
        sidebarPanel.setCollapsed (settings->getBoolValue ("ui.sidebarCollapsed", false));
        sidebarPanel.setSections (sidebar::decodeSections (settings->getValue ("ui.sidebarSections")));
        trackHeightPreset = juce::jlimit (0, 2, settings->getIntValue ("ui.trackHeightPreset", 1));
        mixerPanel.setCollapsed (settings->getBoolValue ("ui.mixerCollapsed", false));
        inputsTracksPanel.setCollapsed (settings->getBoolValue ("ui.inputsCollapsed", false));

        // WV-2: the view is stored as TEXT and parsed with the clipwave helpers, so
        // a MISSING key and an UNREADABLE one both land on the same default
        // (`clipwave::defaultWaveform*`, defined in one place in ClipWaveform.h).
        timelineView = timeline_view::fromVar (juce::JSON::parse (settings->getValue ("ui.timelineView")),
                                               timeline_view::fitAll (10.0));
        timelineViewInitialised = false;

        waveformScale = clipwave::waveformScaleFromString (settings->getValue ("ui.waveformScale"));
        waveformNormalise = clipwave::waveformNormaliseFromString (
            settings->getValue ("ui.waveformNormalise"));

        // Epic 8 phase 4 (E8-4.2b): time snap is OFF by default; the step is
        // validated on read (0.1 / 0.25 / 1 s; anything else -> default 0.25).
        timeSnapEnabled = settings->getBoolValue ("ui.timeSnapEnabled",
                                                  timesnap::defaultEnabled);
        timeSnapSeconds = timesnap::stepFromSetting (
            settings->getValue ("ui.timeSnapSeconds").toStdString());

        // C3/P0-2: the FX window remembers its geometry (ui.fxWindowX/Y/Width/Height);
        // old files without x/y centre the saved size; garbage falls back to
        // defaults and is clamped on layout.
        savedFxWindowX = settings->getIntValue (fxwin::windowXKey, -1);
        savedFxWindowY = settings->getIntValue (fxwin::windowYKey, -1);
        fxWindowPreferredSize = fxwin::readSavedWindowSize (
            settings->getIntValue (fxwin::windowWidthKey, 0),
            settings->getIntValue (fxwin::windowHeightKey, 0));
        fxWindowGeometry = { 0, 0, fxWindowPreferredSize.width, fxWindowPreferredSize.height };
        fxWindowGeometryInitialised = false;

        // P0-2b: the Markup window geometry (missing/garbage keys -> centred default).
        savedMarkupWindowX = settings->getIntValue (
            overlaywin::settingKey (overlaywin::markupWindowKeyPrefix, overlaywin::Field::x), -1);
        savedMarkupWindowY = settings->getIntValue (
            overlaywin::settingKey (overlaywin::markupWindowKeyPrefix, overlaywin::Field::y), -1);
        savedMarkupWindowWidth = settings->getIntValue (
            overlaywin::settingKey (overlaywin::markupWindowKeyPrefix, overlaywin::Field::width), 0);
        savedMarkupWindowHeight = settings->getIntValue (
            overlaywin::settingKey (overlaywin::markupWindowKeyPrefix, overlaywin::Field::height), 0);
        markupWindowGeometry = { 0, 0, MarkerListPanel::preferredWidth,
                                 MarkerListPanel::preferredHeight };
        markupWindowGeometryInitialised = false;

        // P0-3: "Scenes follow regions" preference (default off). The controller is
        // restored only after a session/Edit exists (see `onSessionOpened`).
        scenesFollowRegionsPreference = regionscenes::parseFollowRegionsSetting (
            settings->getValue (regionscenes::followRegionsSettingKey));

        // R2-A3: the meter panel's collapse is a USER choice (the width never
        // follows the transport, so the layout must not jump).
        meterPanel.setCollapsed (settings->getBoolValue ("meterPanelCollapsed", false));

        // Studio bottom-panel tab: Mixer (default) or Inputs/Tracks.
        bottomShowsInputs = settings->getBoolValue ("ui.bottomShowsInputs", false);

        // The big right-hand meter panel is opt-in (default off: timeline full width).
        showMeterPanel = settings->getBoolValue ("ui.showMeterPanel", false);

        // P2-1d/P2-2d: automation lane view state (app settings, never the project).
        automationLaneOpen = settings->getBoolValue (autolane::laneOpenSettingKey, false);
        automationMasterLaneOpen = settings->getBoolValue (autolane::masterLaneOpenSettingKey, false);
        automationParam = autolane::laneParamFromSetting (settings->getValue (autolane::paramSettingKey));
        automationMasterParam = autolane::laneParamFromSetting (
            settings->getValue (autolane::masterParamSettingKey));
        automationFxTarget = settings->getValue (autolane::fxTargetSettingKey);
        automationMasterFxTarget = settings->getValue (autolane::masterFxTargetSettingKey);
        ++automationFxTargetRev;
        ++automationMasterFxTargetRev;
        automationSnap = autosnap::gridFromSetting (settings->getValue (autosnap::settingKey));
    }

    void MainComponent::setBottomPanel (bool showInputs)
    {
        if (bottomShowsInputs == showInputs)
            return;

        bottomShowsInputs = showInputs;

        if (settings != nullptr)
        {
            settings->setValue ("ui.bottomShowsInputs", bottomShowsInputs);
            settings->saveIfNeeded();
        }

        // Opening the Inputs/Tracks tab reads the CURRENT model (a session swap, an
        // external `+`, a MIDI conversion may have moved it while the tab was hidden).
        if (bottomShowsInputs)
            inputsTracksPanel.refreshStructure();

        resized();
    }

    //==============================================================================
    void MainComponent::timerCallback()
    {
        if (exportHandle != nullptr)
        {
            const auto stage = exportHandle->getStage();
            const bool measuring = stage == rrs::WavRenderStage::measuring;
            const bool encodingMp3 = exportHandle->isEncodingMp3();

            wavExportProgressValue = (double) (measuring
                                                   ? exportHandle->getReportProgress()
                                                   : exportHandle->getProgress());

            if (wavExportProgressWindow != nullptr)
            {
                const auto message = tr (encodingMp3 ? TextKey::Main_ExportEncodingMp3
                                                     : (measuring ? TextKey::Main_ExportMeasuring
                                                                  : TextKey::Main_ExportRendering));

                if (message != wavExportStageMessage)
                {
                    wavExportStageMessage = message;
                    wavExportProgressWindow->setMessage (message);
                }
            }
        }

        if (stemsHandle != nullptr)
            stemsProgressValue = (double) stemsHandle->getProgress();

        // Live region scenes: follow the playhead into another region and run the
        // debounced auto-save (cheap no-op when the mode is off / a render is busy).
        sceneController.tick();
        {
            const int activeRegionNow = sceneController.getActiveRegionId();

            if (autolane::sceneChangeInvalidatesLaneCache (lastSceneRegionForLaneCache,
                                                           activeRegionNow))
            {
                lastSceneRegionForLaneCache = activeRegionNow;
                automationCacheDirty = true;
                clearAutomationSelection();
            }
        }

        // LW-2/M1: once nothing is recording the cached live-take thumbnails are
        // dead - drop them here (guaranteed to run, so a take's Ptr can never linger
        // and the cache can never grow across takes).
        if (liveThumbnails.size() > 0 && ! session.isRecording())
            liveThumbnails.clear();

        // One clock for the ruler and the lanes (Epic 4 playhead fix). The ruler
        // used to repaint on its own 30 Hz timer and the lanes on this 10 Hz one,
        // so the ruler playhead visibly lagged the lane playhead. Both are now
        // repainted from this single ~30 Hz tick. The transport/status chrome is
        // heavier, so it is refreshed only every third tick (still ~10 Hz for the
        // time readout); the playhead still repaints on every tick.
        // Epic 8 phase 1b/1a follow-up: the metering PUMP runs every tick
        // (~30 Hz), independent of the mixer's visibility. It owns the engine's
        // read-and-clear meters and feeds both the lane mini-meters and the mixer.
        const auto now = juce::Time::getMillisecondCounterHiRes();
        const double dt = lastLaneMeterMs > 0.0 ? (now - lastLaneMeterMs) / 1000.0 : 1.0 / 30.0;
        lastLaneMeterMs = now;
        // Epic 8 phase 3a: poll the engine's latency / CPU / device state and the
        // device xrun counter on the message thread at 30 Hz (the XRUN window and
        // blink phase use the MONOTONIC clock, so an NTP jump cannot stall them).
        refreshRuntimeDiagnostics (diagnostics::monotonicNowMs());
        pumpMeters (dt);

        // D7: the debounced timeline-view write lands here (at most one per gesture).
        if (timelinePersistPending && now >= timelinePersistDueMs)
            persistTimelineView();

        // R2-A safety: a live concert take shows its health (elapsed / channels / xrun /
        // free disk) and raises the device-lost alert once (see `updateRecordHud`).
        updateRecordHud();

        // Major-1: an error/warning that took the status line hands it back to the sticky
        // failure after a few seconds (see `refreshStickyStatus`).
        refreshStickyStatus();

        // P2-1d: 30 Hz live poll of the open automation lanes while the transport
        // plays / a write pass records (paint reads only the cached state).
        refreshAutomationLiveState();

        if (++uiRefreshTicks >= 3)
        {
            uiRefreshTicks = 0;
            refreshTransportUi(); // repaints the lanes as a side effect
            // The sidebar Status section reads live device values (rate/buffer/
            // latency), so refresh its own paint at the same ~10 Hz cadence.
            sidebarPanel.repaint();
        }
        else
        {
            repaint();
        }

        timeline.repaint();
    }

    //==============================================================================
    juce::String MainComponent::formatTime (double seconds)
    {
        const auto totalMs = (juce::int64) std::llround (juce::jmax (0.0, seconds) * 1000.0);
        return juce::String::formatted ("%02d:%02d.%03d",
                                        (int) (totalMs / 60000),
                                        (int) ((totalMs / 1000) % 60),
                                        (int) (totalMs % 1000));
    }

    //==============================================================================
    //==============================================================================
    // P2-1d: automation lane paint. Reads ONLY the cached view state (rect, points,
    // mode/recording/playhead) — no Session calls; geometry/curve maths is the pure
    // ui/AutomationLaneLayout.h.
    //==============================================================================
    void MainComponent::paintAutomationLane (juce::Graphics& g, const AutomationLaneCache& lane,
                                             const rrs::timeline_view::Window& window)
    {
        if (lane.rect.isEmpty() || lane.curveBand.isEmpty())
            return;

        const auto& state = lane.state;
        const auto parameter = state.parameter;
        const auto axis = autolane::laneValueAxis (state);
        const bool fxLane = lane.fxActive;
        const auto rect = lane.rect;
        const auto band = lane.curveBand;
        const bool hoverHere = automationHoverActive
                               && automationHoverMaster == state.isMaster;
        const bool dragHere = automationDragKind != AutomationDragKind::none
                              && automationDragMaster == state.isMaster;
        const bool selectedHere = automationSelectionLane
                                      == (state.isMaster ? AutomationSelectionLane::master
                                                         : AutomationSelectionLane::track)
                                  && automationSelectedPoint >= 0;
        const int pointCount = (int) lane.points.size();
        const bool dragOnPoint = dragHere && automationDragPoint >= 0
                                 && automationDragPoint < pointCount;

        // Effective point accessor (one preview point while dragging this lane —
        // the curve is never copied during paint).
        const auto pointAt = [&] (int index) -> Session::AutomationPoint
        {
            auto point = lane.points[(size_t) index];

            if (dragOnPoint && index == automationDragPoint)
            {
                if (automationDragKind == AutomationDragKind::point)
                {
                    point.timeSeconds = automationDragPreviewTime;
                    point.value = automationDragPreviewValue;
                }
                else if (automationDragKind == AutomationDragKind::shape)
                {
                    // C8: pure preview-substitution helper (unit-tested).
                    point = autolane::shapeDragPreviewPoint (point, index,
                                                             automationDragPoint,
                                                             automationDragPreviewCurve);
                }
            }

            return point;
        };

        const auto header = autolane::laneHeader (rect);
        const auto layout = automationHeaderLayout (lane);

        // The lane row background (laneAlt) with 1 px top/bottom separators.
        g.setColour (brand::laneAlt);
        g.fillRect (rect);
        g.setColour (brand::border);
        g.fillRect (rect.getX(), rect.getY(), rect.getWidth(), 1);
        g.fillRect (rect.getX(), rect.getBottom() - 1, rect.getWidth(), 1);

        // --- Header gutter label: `AUTO TRK n` / `AUTO Master` / `AUTO Pair` (or WR) --
        {
            const auto badge = tr (state.recording ? TextKey::Auto_BadgeWrite : TextKey::Auto_Badge);
            juce::String target;

            if (state.isMaster)
                target = tr (TextKey::Mixer_Master);
            else if (state.isPair)
                target = tr (TextKey::Auto_CaptionPair);
            else
                target = juce::String ("TRK ") + juce::String (state.trackIndex + 1);

            juce::Rectangle<int> gutterHeader (rect.getX(), header.getY(),
                                               track_lane::gutterWidth, header.getHeight());
            gutterHeader = gutterHeader.withWidth (juce::jmin (gutterHeader.getWidth(),
                                                               rect.getWidth()))
                             .reduced (3, 0);
            g.setColour (state.recording ? brand::record : brand::textSecondary);
            g.setFont (brand::uiSemiBold (10.0f));

            if (fxLane)
            {
                // P2-2d: two lines in the same 22 px (line 1 label, line 2 `FX <param>`).
                auto line1 = gutterHeader.withTrimmedBottom (gutterHeader.getHeight() - 11);
                auto line2 = gutterHeader.withTrimmedTop (11);
                g.drawText (badge + " " + target, line1, juce::Justification::centredLeft,
                            true);
                g.setColour (state.recording ? brand::record : brand::textSecondary);
                g.setFont (brand::uiMedium (9.0f));
                g.drawText (state.fxGutterLabel, line2, juce::Justification::centredLeft,
                            true);
            }
            else
            {
                g.drawText (badge + " " + target, gutterHeader,
                            juce::Justification::centredLeft, true);
            }
        }

        // --- Header controls (parameter chips / mode / snap / close) ------------------
        {
            const bool paramEnabled = autolane::laneParameterEnabled (state);
            const bool modeEnabled = autolane::laneModeEnabled (state);
            const bool snapEnabled = autolane::laneSnapEnabled (state);
            const bool closeEnabled = autolane::laneCloseEnabled (state);

            // Parameter chips: [Vol][Pan] / [Master Vol][Master Pan] / [Pair Vol][Pair Pan].
            for (int i = 0; i < layout.paramCount; ++i)
            {
                const auto chip = layout.paramChip[i];

                if (chip.isEmpty())
                    continue;

                const auto chipParameter = i == 0 ? Session::AutomationParameter::Volume
                                                  : Session::AutomationParameter::Pan;
                const bool on = ! fxLane && parameter == chipParameter;
                const bool hovered = hoverHere && paramEnabled
                                     && automationHoverHeader
                                            == (i == 0 ? autolane::HeaderPart::param0
                                                       : autolane::HeaderPart::param1);
                const auto chipText = tr (autolane::paramChipTextKey (
                    state.isMaster, state.isPair, chipParameter));

                g.setColour (on ? brand::accentMuted : brand::bgTertiary);
                g.fillRoundedRectangle (chip.toFloat(), 3.0f);
                g.setColour (! paramEnabled ? brand::border
                                            : (on ? brand::borderFocus
                                                  : (hovered ? brand::borderHover
                                                             : brand::border)));
                g.drawRoundedRectangle (chip.toFloat().reduced (0.5f), 3.0f, 1.0f);
                g.setColour (! paramEnabled ? brand::textDisabled
                                            : (on ? brand::textPrimary : brand::textSecondary));
                g.setFont (brand::uiMedium (11.0f));
                g.drawText (chipText, chip, juce::Justification::centred, true);
            }

            // P2-2d: `FX v` chip (track/master lanes; text + 16 + 10 chevron).
            if (! layout.fxChip.isEmpty())
            {
                const auto chip = layout.fxChip;
                const bool on = fxLane;
                const bool hovered = hoverHere && paramEnabled
                                     && automationHoverHeader == autolane::HeaderPart::fxChip;
                g.setColour (on ? brand::accentMuted : brand::bgTertiary);
                g.fillRoundedRectangle (chip.toFloat(), 3.0f);
                g.setColour (! paramEnabled ? brand::border
                                            : (on ? brand::borderFocus
                                                  : (hovered ? brand::borderHover
                                                             : brand::border)));
                g.drawRoundedRectangle (chip.toFloat().reduced (0.5f), 3.0f, 1.0f);
                g.setColour (! paramEnabled ? brand::textDisabled
                                            : (on ? brand::textPrimary : brand::textSecondary));
                g.setFont (brand::uiMedium (11.0f));
                g.drawText (tr (TextKey::Auto_ParamFx), chip.withTrimmedRight (14),
                            juce::Justification::centred, true);

                const auto cx = (float) chip.getRight() - 9.0f;
                const auto cy = (float) chip.getCentreY();
                g.setColour (! paramEnabled ? brand::textDisabled : brand::textSecondary);
                g.drawLine (cx - 4.0f, cy - 2.0f, cx, cy + 2.0f, 1.2f);
                g.drawLine (cx, cy + 2.0f, cx + 4.0f, cy - 2.0f, 1.2f);
            }

            auto drawCombo = [&] (juce::Rectangle<int> combo, const juce::String& text,
                                  bool enabled, bool hovered)
            {
                if (combo.isEmpty())
                    return;

                g.setColour (brand::bgTertiary);
                g.fillRoundedRectangle (combo.toFloat(), 3.0f);
                g.setColour (! enabled ? brand::border
                                       : (hovered ? brand::borderHover : brand::border));
                g.drawRoundedRectangle (combo.toFloat().reduced (0.5f), 3.0f, 1.0f);
                g.setColour (enabled ? brand::textPrimary : brand::textDisabled);
                g.setFont (brand::uiRegular (11.0f));
                g.drawText (text, combo.withTrimmedLeft (4).withTrimmedRight (14),
                            juce::Justification::centredLeft, true);

                const auto cx = (float) combo.getRight() - 9.0f;
                const auto cy = (float) combo.getCentreY();
                g.setColour (enabled ? brand::textSecondary : brand::textDisabled);
                g.drawLine (cx - 3.0f, cy - 1.5f, cx, cy + 1.5f, 1.2f);
                g.drawLine (cx, cy + 1.5f, cx + 3.0f, cy - 1.5f, 1.2f);
            };

            drawCombo (layout.modeCombo, tr (autolane::modeTextKey (state.mode)), modeEnabled,
                       hoverHere && modeEnabled && automationHoverHeader == autolane::HeaderPart::mode);
            drawCombo (layout.snapCombo, tr (autolane::snapTextKey (automationSnap)), snapEnabled,
                       hoverHere && snapEnabled && automationHoverHeader == autolane::HeaderPart::snap);

            // Close `x` (two 8 px strokes; hover = bgElevated + textPrimary).
            if (! layout.closeButton.isEmpty())
            {
                const auto xr = layout.closeButton;
                const bool hovered = hoverHere && closeEnabled
                                     && automationHoverHeader == autolane::HeaderPart::close;

                if (hovered)
                {
                    g.setColour (brand::bgElevated);
                    g.fillRoundedRectangle (xr.toFloat(), 3.0f);
                }

                const auto cx = (float) xr.getCentreX();
                const auto cy = (float) xr.getCentreY();
                g.setColour (! closeEnabled ? brand::textDisabled
                                            : (hovered ? brand::textPrimary : brand::textSecondary));
                g.drawLine (cx - 4.0f, cy - 4.0f, cx + 4.0f, cy + 4.0f, 1.5f);
                g.drawLine (cx + 4.0f, cy - 4.0f, cx - 4.0f, cy + 4.0f, 1.5f);
            }
        }

        // --- Curve band ----------------------------------------------------------------
        g.saveState();
        g.reduceClipRegion (band);

        // Value grid lines inside the curve band (the axis labels are drawn in the
        // gutter AFTER the band clip is restored).
        const auto drawGridAt = [&] (float value)
        {
            const auto y = autolane::yForValue (axis, value, band);
            g.setColour (brand::border.withAlpha (0.5f));
            g.fillRect (juce::Rectangle<float> ((float) band.getX(), y, (float) band.getWidth(), 1.0f));
        };

        if (fxLane)
        {
            // P2-2d: normalized 0..1 axis — three lines (0 / 0.5 / 1), no labels.
            drawGridAt (0.0f);
            drawGridAt (0.5f);
            drawGridAt (1.0f);
        }
        else if (parameter == Session::AutomationParameter::Volume)
        {
            drawGridAt (6.0f);
            drawGridAt (0.0f);
            drawGridAt (-12.0f);
            drawGridAt (-24.0f);
            drawGridAt (-40.0f);
        }
        else
        {
            drawGridAt (1.0f);
            drawGridAt (0.0f);
            drawGridAt (-1.0f);

            const float dashes[2] { 3.0f, 3.0f };

            for (const float v : { 0.5f, -0.5f })
            {
                const auto y = autolane::yForValue (parameter, v, band);
                g.setColour (brand::border.withAlpha (0.5f));
                g.drawDashedLine (juce::Line<float> ((float) band.getX(), y,
                                                     (float) band.getRight(), y),
                                  dashes, 2, 1.0f);
            }
        }

        // Vertical snap grid (multiples of the step from 0) when snap != off.
        if (automationSnap != autosnap::Grid::off)
        {
            const auto step = autosnap::stepSeconds (automationSnap);

            if (step > 0.0)
            {
                const auto tLeft = autolane::timeForX (band.getX(), window, trackLaneArea);
                const auto tRight = autolane::timeForX (band.getRight(), window, trackLaneArea);
                const int spanPx = juce::jmax (1, band.getWidth());
                const int pxPerStep = (int) std::lround ((double) spanPx * step / juce::jmax (1.0e-6, window.spanSeconds));

                if (pxPerStep >= 3)
                {
                    const auto first = std::ceil (tLeft / step) * step;
                    g.setColour (brand::border.withAlpha (0.35f));

                    for (int i = 0; i < 400; ++i)
                    {
                        const auto t = first + (double) i * step;

                        if (t > tRight)
                            break;

                        if (t < 0.0)
                            continue;

                        const auto x = autolane::xForTime (t, window, trackLaneArea);
                        g.fillRect (juce::Rectangle<float> ((float) x, (float) band.getY(), 1.0f,
                                                            (float) band.getHeight()));
                    }
                }
            }
        }

        // P2-1d UX fix (owner bug report): an empty editable lane shows the
        // current/static parameter level (track fader / pan / master / plugin
        // value) as a dashed horizontal baseline + its readout, so the target
        // level (e.g. `-5.0 dB` shown on the fader) is visible and reachable.
        const bool showBaseLine = pointCount == 0 && autolane::laneCurveEditable (state)
                                  && lane.hasBaseValue;

        if (showBaseLine)
        {
            const auto baseY = autolane::yForValue (axis, lane.baseValue, band);
            const float baseDashes[2] { 4.0f, 3.0f };
            g.setColour (brand::textPrimary.withAlpha (0.55f));
            g.drawDashedLine (juce::Line<float> ((float) band.getX(), baseY,
                                                 (float) band.getRight(), baseY),
                              baseDashes, 2, 1.0f);

            if (lane.baseReadoutWidth > 0 && lane.baseReadout.isNotEmpty())
            {
                const int w = lane.baseReadoutWidth;
                const int pillY = juce::jlimit (band.getY() + 2, band.getBottom() - 18,
                                                (int) std::lround (baseY) - 8);
                const juce::Rectangle<int> pill (band.getRight() - w - 4, pillY, w, 16);
                g.setColour (brand::bgPanel.withAlpha (0.9f));
                g.fillRoundedRectangle (pill.toFloat(), 3.0f);
                g.setColour (brand::border);
                g.drawRoundedRectangle (pill.toFloat().reduced (0.5f), 3.0f, 1.0f);
                g.setColour (brand::textSecondary);
                g.setFont (brand::uiMedium (9.5f));
                g.drawText (lane.baseReadout, pill, juce::Justification::centred, false);
            }
        }

        // Live pass area (record @18%) from the pass start to the playhead.
        const bool livePass = state.recording && state.passStartSeconds >= 0.0
                              && state.playheadSeconds >= state.passStartSeconds;
        float passX1 = 0.0f;
        float passX2 = 0.0f;

        if (livePass)
        {
            passX1 = (float) autolane::xForTime (state.passStartSeconds, window, trackLaneArea);
            passX2 = (float) autolane::xForTime (state.playheadSeconds, window, trackLaneArea);
            const auto left = juce::jmax ((float) band.getX(), juce::jmin (passX1, passX2));
            const auto right = juce::jmin ((float) band.getRight(), juce::jmax (passX1, passX2));

            if (right > left)
            {
                g.setColour (brand::record.withAlpha (0.18f));
                g.fillRect (juce::Rectangle<float> (left, (float) band.getY(), right - left,
                                                    (float) band.getHeight()));
            }
        }

        // Curve path (engine-compatible evaluation; flat before first / after last).
        if (pointCount > 0)
        {
            const auto yAt = [&] (double seconds)
            {
                const auto value = autolane::valueAtAxisCore (pointCount, axis, seconds,
                                                              pointAt (0).value, pointAt);
                return autolane::yForValue (axis, value, band);
            };

            juce::Path path;
            bool started = false;

            const auto lineTo = [&] (float x, float y)
            {
                if (! started)
                {
                    path.startNewSubPath (x, y);
                    started = true;
                }
                else
                {
                    path.lineTo (x, y);
                }
            };

            const auto tLeft = autolane::timeForX (band.getX(), window, trackLaneArea);
            const auto tRight = autolane::timeForX (band.getRight(), window, trackLaneArea);
            const auto firstPoint = pointAt (0);
            const auto lastPoint = pointAt (pointCount - 1);
            const auto yFirst = autolane::yForValue (axis, firstPoint.value, band);
            const auto yLast = autolane::yForValue (axis, lastPoint.value, band);
            const auto xFirst = (float) autolane::xForTime (firstPoint.timeSeconds, window,
                                                           trackLaneArea);
            const auto xLast = (float) autolane::xForTime (lastPoint.timeSeconds, window,
                                                          trackLaneArea);

            if (pointCount == 1)
            {
                lineTo ((float) band.getX(), yFirst);
                lineTo ((float) band.getRight(), yFirst);
            }
            else if (firstPoint.timeSeconds > tRight)
            {
                // All points are right of the window: the engine returns the first
                // value before the first point -> one flat line across the band.
                lineTo ((float) band.getX(), yFirst);
                lineTo ((float) band.getRight(), yFirst);
            }
            else if (lastPoint.timeSeconds < tLeft)
            {
                // All points are left of the window: flat line at the last value.
                lineTo ((float) band.getX(), yLast);
                lineTo ((float) band.getRight(), yLast);
            }
            else
            {
                if (firstPoint.timeSeconds >= tLeft)
                {
                    lineTo ((float) band.getX(), yFirst);

                    if (xFirst <= (float) band.getRight())
                        lineTo (xFirst, yFirst);
                }
                else
                {
                    lineTo ((float) band.getX(), yAt (tLeft));
                }

                for (int i = 0; i + 1 < pointCount; ++i)
                {
                    const auto t0 = pointAt (i).timeSeconds;
                    const auto t1 = pointAt (i + 1).timeSeconds;

                    if (t1 < tLeft || t0 > tRight)
                        continue;

                    const auto a = juce::jmax (t0, tLeft);
                    const auto b = juce::jmin (t1, tRight);

                    if (! (b > a))
                        continue;

                    const int px = std::abs (autolane::xForTime (b, window, trackLaneArea)
                                             - autolane::xForTime (a, window, trackLaneArea));
                    const int samples = juce::jlimit (1, 24, (px + 3) / 4);

                    for (int sample = 0; sample <= samples; ++sample)
                    {
                        const auto t = a + (b - a) * (double) sample / (double) samples;
                        lineTo ((float) autolane::xForTime (t, window, trackLaneArea),
                                yAt (t));
                    }
                }

                if (lastPoint.timeSeconds <= tRight)
                {
                    lineTo (xLast, yLast);
                    lineTo ((float) band.getRight(), yLast);
                }
                else
                {
                    lineTo ((float) band.getRight(), yAt (tRight));
                }
            }

            if (started)
            {
                g.setColour (brand::accent);
                g.strokePath (path, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved,
                                                          juce::PathStrokeType::rounded));

                if (livePass && passX2 > passX1)
                {
                    g.saveState();
                    g.reduceClipRegion (juce::Rectangle<float> (passX1, (float) band.getY(),
                                                                passX2 - passX1,
                                                                (float) band.getHeight())
                                            .getSmallestIntegerContainer());
                    g.setColour (brand::record);
                    g.strokePath (path, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                              juce::PathStrokeType::rounded));
                    g.restoreState();
                }
            }
        }

        // Points.
        for (int i = 0; i < pointCount; ++i)
        {
            const auto point = pointAt (i);
            const auto px = autolane::pointPixel (point, axis, window, trackLaneArea, band);
            const bool selected = selectedHere && automationSelectedPoint == i;
            const bool hovered = hoverHere && automationHoverPoint == i
                                 && automationDragKind == AutomationDragKind::none;
            const float radius = selected ? (float) autolane::selectedPointRadius
                                          : (hovered ? autolane::pointHoverRadius
                                                     : (float) autolane::pointMarkerRadius);
            const bool inPass = livePass && point.timeSeconds >= state.passStartSeconds;
            const auto fill = inPass ? brand::record : brand::accent;

            g.setColour (fill);
            g.fillEllipse (px.x - radius, px.y - radius, radius * 2.0f, radius * 2.0f);
            g.setColour (brand::bgWindow);
            g.drawEllipse (px.x - radius, px.y - radius, radius * 2.0f, radius * 2.0f, 1.0f);

            if (selected)
            {
                g.setColour (brand::textPrimary);
                g.drawEllipse (px.x - 6.0f, px.y - 6.0f, 12.0f, 12.0f, 1.5f);
            }
        }

        // Shape handles: the selected point shows an in-handle (edits the PREVIOUS
        // point's curve, segment i-1 -> i) and an out-handle (edits its own curve,
        // segment i -> i+1) whenever the neighbour exists. Engine model: one scalar
        // `curve` per segment, so both segment ends map to the same value.
        if (selectedHere && automationSelectedPoint >= 0)
        {
            for (const auto side : { autolane::ShapeHandleSide::incoming,
                                     autolane::ShapeHandleSide::outgoing })
            {
                const int curveIndex = autolane::shapeHandleCurvePointIndex (
                    automationSelectedPoint, pointCount, side);

                if (curveIndex < 0)
                    continue;

                const auto p1 = pointAt (curveIndex);
                const auto p2 = pointAt (curveIndex + 1);
                const auto handle = autolane::shapeHandleForAxis (axis, p1.timeSeconds, p1.value,
                                                                  p2.timeSeconds, p2.value,
                                                                  p1.curve);

                if (! handle.valid)
                    continue;

                const auto hx = (float) autolane::xForTime (handle.timeSeconds, window,
                                                            trackLaneArea);
                const auto hy = autolane::yForValue (axis, handle.value, band);
                const bool hovered = hoverHere
                                     && automationHoverShapeCurvePoint == curveIndex
                                     && automationHoverShapeSelectedPoint == automationSelectedPoint
                                     && automationHoverShapeSide == side
                                     && automationDragKind == AutomationDragKind::none;
                const bool dragging = dragHere && automationDragKind == AutomationDragKind::shape
                                      && automationDragPoint == curveIndex
                                      && automationDragHandleSide == side;

                juce::Path diamond;
                diamond.startNewSubPath (hx, hy - (float) autolane::shapeHandleHalfSize);
                diamond.lineTo (hx + (float) autolane::shapeHandleHalfSize, hy);
                diamond.lineTo (hx, hy + (float) autolane::shapeHandleHalfSize);
                diamond.lineTo (hx - (float) autolane::shapeHandleHalfSize, hy);
                diamond.closeSubPath();
                g.setColour ((hovered || dragging) ? brand::accent : brand::textSecondary);
                g.fillPath (diamond);
            }
        }

        // Marker of the current value at the playhead (while playing).
        if (state.playing && pointCount > 0)
        {
            const auto x = (float) autolane::xForTime (state.playheadSeconds, window,
                                                       trackLaneArea);

            if (x >= (float) band.getX() && x <= (float) band.getRight())
            {
                const auto y = autolane::yForValue (
                    axis,
                    autolane::valueAtAxisCore (pointCount, axis, state.playheadSeconds,
                                               pointAt (0).value, pointAt),
                    band);
                g.setColour (brand::textPrimary.withAlpha (0.6f));
                g.drawEllipse (x - 2.5f, y - 2.5f, 5.0f, 5.0f, 1.0f);
            }
        }

        // P2-1d UX fix: cached hover readout (value/time under the cursor in the
        // curve band; formatted off the paint path in updateAutomationHover).
        if (automationHoverReadout && automationHoverReadoutText.isNotEmpty()
            && automationHoverMaster == state.isMaster
            && automationDragKind == AutomationDragKind::none
            && ! automationHoverReadoutRect.isEmpty())
        {
            const auto tip = automationHoverReadoutRect;
            g.setColour (brand::bgWindow.withAlpha (0.95f));
            g.fillRoundedRectangle (tip.toFloat(), 3.0f);
            g.setColour (brand::borderHover);
            g.drawRoundedRectangle (tip.toFloat().reduced (0.5f), 3.0f, 1.0f);
            g.setColour (brand::textPrimary);
            g.setFont (brand::uiMedium (10.0f));
            g.drawText (automationHoverReadoutText, tip, juce::Justification::centred, true);
        }

        g.restoreState();

        // Axis labels in the shared left gutter (same y map as the grid lines).
        // P2-2d: the normalized plugin axis has no numeric labels (units depend on
        // the plugin; the readout uses the plugin's own valueToString).
        if (! fxLane)
        {
            const auto drawAxisLabel = [&] (float value, const juce::String& label)
            {
                if (label.isEmpty())
                    return;

                const auto y = autolane::yForValue (parameter, value, band);
                g.setColour (brand::textTertiary);
                g.setFont (brand::uiRegular (7.5f));
                juce::Rectangle<int> labelArea (rect.getX(), (int) std::lround (y) - 5,
                                                track_lane::gutterWidth - 4, 10);
                g.drawText (label, labelArea, juce::Justification::centredRight, false);
            };

            if (parameter == Session::AutomationParameter::Volume)
            {
                drawAxisLabel (0.0f, juce::String ("0"));
                drawAxisLabel (-12.0f, juce::String ("-12"));
                drawAxisLabel (-24.0f, juce::String ("-24"));
                drawAxisLabel (-40.0f, juce::String ("-40"));
            }
            else
            {
                drawAxisLabel (1.0f, juce::String ("R"));
                drawAxisLabel (0.0f, juce::String ("C"));
                drawAxisLabel (-1.0f, juce::String ("L"));
            }
        }

        // Band messages (not clipped: centred in the curve band).
        if (! state.parameterAvailable)
        {
            g.setColour (brand::warning);
            g.setFont (brand::uiRegular (11.0f));
            g.drawText (tr (TextKey::Auto_OrphanLane), band, juce::Justification::centred, true);
        }
        else if (state.busy)
        {
            g.setColour (brand::bgWindow.withAlpha (0.6f));
            g.fillRect (band);
            g.setColour (brand::textSecondary);
            g.setFont (brand::uiRegular (11.0f));
            g.drawText (tr (TextKey::Fx_BusyText), band, juce::Justification::centred, true);
        }
        else if (pointCount == 0)
        {
            g.setColour (brand::textTertiary);
            g.setFont (brand::uiRegular (11.0f));
            g.drawText (tr (TextKey::Auto_EmptyLane), band, juce::Justification::centred, true);
        }
    }

    void MainComponent::paint (juce::Graphics& g)
    {
        g.fillAll (brand::bgWindow);

        // JIT: ONE window for the whole arrangement this frame - frozen while a take
        // records, so the already-recorded wave cannot move (see
        // `ui/TimelineWindowTracker.h`). The ruler gets the same snapshot pushed, and
        // the mouse handlers refresh it again per event, so painting and hit-testing
        // can never disagree.
        refreshMarkerCache();
        refreshTimelineWindow();
        timeline.setWindow (timelineWindow);
        const auto& window = timelineWindow;

        // 1 px dividers between the action-row groups.
        g.setColour (brand::border);

        for (const auto& divider : actionDividers)
            g.fillRect (divider);

        // Track lanes: the armed record track first, then any imported backing
        // tracks. Each import adds its own lane so it is visible after import.
        if (! trackLaneArea.isEmpty())
        {
            g.setColour (brand::bgPanel);
            g.fillRoundedRectangle (trackLaneArea.toFloat(), 8.0f);

            // Epic 8 phase 1a: with vertical scrolling, a lane (or a clip that
            // spills past a scrolled lane) must never be drawn over the ruler
            // above or the mixer below - clip every lane/clip draw to the
            // arrangement area.
            g.saveState();
            g.reduceClipRegion (trackLaneArea);

            auto lanes = trackLaneArea.reduced (8, 6);

            if (auto* edit = session.getEdit())
            {
                const auto tracks = te::getAudioTracks (*edit);

                if (tracks.isEmpty())
                {
                    g.setColour (brand::textSecondary);
                    g.setFont (brand::uiRegular (13.0f));
                    g.drawText (tr (TextKey::Main_NoSessionLoaded), lanes, juce::Justification::centred);
                }

                // Lane rects are kept up to date by rebuildTrackLaneRects() on
                // every path that can change the geometry (resized, session
                // change / refreshTransportUi, wheel, scrollbar, preset change) —
                // NOT here, so paint() does no per-frame allocation.
                const auto& inputTracks = inputTrackIndexCache;
                const bool recording = session.isRecording();

                bool anySolo = false;

                for (int i = 0; i < (int) trackLaneRects.size(); ++i)
                    if (session.isTrackSolo (i))
                        anySolo = true;

                int index = 0;

                for (auto* track : tracks)
                {
                    if (index >= (int) trackLaneRects.size())
                        break;

                    auto lane = trackLaneRects[(size_t) index];
                    const auto armed = session.isTrackArmed (index);
                    const auto isInput = inputTracks.contains (index);
                    // Compute the input problem ONCE per lane per frame (RT-2b #6):
                    // reused for the arm control, the chip and the mini-meter.
                    const auto inputProblem = session.getTrackInputProblem (index);
                    // RT-4: an unassigned (None) input track is valid but not
                    // armable until an input is assigned.
                    const auto inputAssigned = isInput
                                               && session.getTrackInputMapping (index).layout != InputLayout::None;
                    const auto inputReady = inputAssigned && inputProblem.isEmpty();
                    const auto armEnabled = inputReady || session.isMidiTrack (index);
                    const auto muted = session.isTrackMuted (index);
                    const auto soloed = session.isTrackSolo (index);

                    // Solo elsewhere dims this whole lane (spec §4.5).
                    const bool dim = anySolo && ! soloed;

                    if (dim)
                        g.setOpacity (0.45f);

                    // Neutral zebra: never encode "armed" as a blue tint. Armed
                    // lanes use laneArmed plus a 3 px left accent stripe.
                    const auto laneFill = armed ? brand::laneArmed
                                                : (index % 2 == 0 ? brand::lane : brand::laneAlt);

                    auto laneRect = lane.toFloat().reduced (0.0f, 2.0f);
                    g.setColour (laneFill);
                    g.fillRoundedRectangle (laneRect, 5.0f);

                    if (armed)
                    {
                        // 3 px accent stripe flush with the rounded lane's left edge.
                        g.setColour (brand::accent);
                        g.fillRoundedRectangle (laneRect.withWidth (3.0f), 1.5f);
                    }

                    // Control band (gutter): the left `gutterWidth` px of the lane.
                    const auto controls = track_lane::computeLaneControlRects (lane);
                    g.setColour (brand::bgPanel);
                    g.fillRoundedRectangle (controls.band.toFloat(), 5.0f);

                    // The clip fills the lane; the track name is an overlay drawn
                    // over it (below, after the clips) so an input clip and an
                    // imported clip are exactly the same height. Shared geometry
                    // with clipRectFor() so a drawn clip and its hit rect match.
                    juce::Rectangle<int> nameArea, clipBand;
                    track_lane::splitLane (lane, nameArea, clipBand);

                    // The name overlay lives in the CLIP zone, to the right of the
                    // gutter, so it never covers the controls.
                    nameArea = nameArea.withTrimmedLeft (track_lane::gutterWidth);

                    // Epic 8 phase 2: skip lanes fully outside the visible area
                    // so their clips cost nothing (no bins, no thumbnail reads).
                    const bool laneOnScreen = lane.getBottom() >= trackLaneArea.getY()
                                              && lane.getY() <= trackLaneArea.getBottom();

                    if (laneOnScreen)
                    {
                        // Epic 4: draw the track's clips on the timeline. Each clip's
                        // rectangle comes from the same x<->time map as the ruler and
                        // the playhead (its left edge is the gutter's right edge).
                        // The track's clips are fetched ONCE per lane per frame (the
                        // live-take de-duplication below needs the same list).
                        const auto trackClips = session.getClips (index);

                        // LW-1: the take being WRITTEN right now, if any. This also
                        // supplies the "which clip is live" file below, so the input
                        // device scan happens ONCE per lane per frame - exactly as
                        // often as before this feature. No new container is built and
                        // no per-pixel allocation happens; the one File copy the
                        // previous code already made per recording track per frame
                        // (`getActiveRecordingFileForTrack`) is now the take's own
                        // `sourceFile`.
                        const auto liveTake = recording ? session.getLiveRecordingClip (index)
                                                        : std::nullopt;

                        // Clip-level live detection: only the take being written
                        // right now (its file == the track's active recording file),
                        // never a pre-existing clip on an armed track.
                        const auto activeRecordingFile = liveTake.has_value() ? liveTake->sourceFile
                                                                             : juce::File();

                        for (const auto& clip : trackClips)
                        {
                            auto startSeconds = clip.startSeconds;
                            auto endSeconds = clip.endSeconds;
                            auto fadeIn = clip.fadeInSeconds;
                            auto fadeOut = clip.fadeOutSeconds;

                            const bool isDraggedClip = clipDragActive
                                                        && dragTrackIndex == index
                                                        && dragClipIndex == clip.clipIndex;

                            if (isDraggedClip)
                            {
                                startSeconds = dragPreviewStart;
                                endSeconds = dragPreviewEnd;
                                fadeIn = dragPreviewFadeIn;
                                fadeOut = dragPreviewFadeOut;
                            }

                            // The dragged clip keeps its true geometry even when it
                            // leaves the window: `xForTime` clamps (right for clips
                            // that merely sit off-screen), the drag preview must not
                            // be clamped or it would look like it shrinks.
                            const auto x1 = isDraggedClip
                                                ? timeline_view::xForTimeUnclamped (startSeconds, window,
                                                                                    trackTimelineArea)
                                                : Timeline::xForTime (startSeconds, window, trackTimelineArea);
                            const auto x2 = isDraggedClip
                                                ? timeline_view::xForTimeUnclamped (endSeconds, window,
                                                                                    trackTimelineArea)
                                                : Timeline::xForTime (endSeconds, window, trackTimelineArea);
                            auto r = juce::Rectangle<int> (x1, clipBand.getY(),
                                                           juce::jmax (3, x2 - x1),
                                                           clipBand.getHeight());

                            // Horizontal cull: a clip fully outside the visible
                            // timeline costs nothing.
                            if (r.getRight() < trackTimelineArea.getX()
                                || r.getX() > trackTimelineArea.getRight())
                                continue;

                            // ... and a clip that ends BEFORE the window's origin is
                            // not visible at all: the clamp would otherwise pin it to
                            // the left edge as a 3 px sliver (a frozen window that has
                            // paged past it).
                            if (endSeconds <= window.originSeconds)
                                continue;

                            const bool selected = (index == selectedTrackIndex
                                                   && clip.clipIndex == selectedClipIndex);
                            const bool live = clipwave::isLiveTake (recording, clip.isWave,
                                                                    clip.sourceFile, activeRecordingFile);

                            // Epic 8 phase 2: dimmed background + waveform (replaces
                            // the old solid accent fill). Same bounds as `r`, so the
                            // wave follows a drag preview.
                            drawClip (g, r, clip, startSeconds, endSeconds, selected, live, window);

                            // Fade ramps: a darkening triangle over each attenuated edge.
                            g.setColour (brand::bgWindow.withAlpha (0.6f));

                            if (fadeIn > 0.0)
                            {
                                const auto px = juce::jmax (0, Timeline::xForTime (startSeconds + fadeIn,
                                                                                   window, trackTimelineArea) - x1);
                                juce::Path p;
                                p.addTriangle ((float) x1, (float) r.getY(),
                                               (float) (x1 + px), (float) r.getY(),
                                               (float) x1, (float) r.getBottom());
                                g.fillPath (p);
                            }

                            if (fadeOut > 0.0)
                            {
                                const auto px = juce::jmax (0, x2 - Timeline::xForTime (endSeconds - fadeOut,
                                                                                        window, trackTimelineArea));
                                juce::Path p;
                                p.addTriangle ((float) x2, (float) r.getY(),
                                               (float) (x2 - px), (float) r.getY(),
                                               (float) x2, (float) r.getBottom());
                                g.fillPath (p);
                            }

                            // Border: selection wins, then a live take's record
                            // border. Idle clips get NO border (spec §5.4; a border
                            // is only for the top clip in an overlap, §5.5, which we
                            // do not detect yet).
                            if (selected)
                            {
                                g.setColour (brand::accent);
                                g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 3.0f, 2.0f);
                            }
                            else if (live)
                            {
                                g.setColour (brand::record);
                                g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 3.0f, 1.5f);
                            }

                            // The clip's own name only where the clip is roomy enough
                            // to read it without colliding with the track-name
                            // overlay (which now sits on top of the clip).
                            if (r.getWidth() > 40 && r.getHeight() >= 40)
                            {
                                g.setColour (brand::textPrimary);
                                g.setFont (brand::uiRegular (10.0f));
                                g.drawText ((clip.isLooping ? tr (TextKey::Main_LoopPrefix) : juce::String())
                                                + clip.name,
                                            r.reduced (6, 0), juce::Justification::centredLeft);
                            }
                        }

                        // LW-1/LW-2: the take being written right now has NO clip in
                        // the Edit yet (the engine inserts it only at stop), so the
                        // growing take is drawn from the Session's live state - through
                        // the SAME path as a real clip, so the WV scale /
                        // normalisation / band layout apply to it unchanged.
                        //
                        // HIT-TEST: the synthetic take is deliberately NOT reachable —
                        // `hitTestClip` walks `session.getClips()` only, and there is no
                        // `clipIndex` to name it (`clipIndex == -1`). A click inside a
                        // live take therefore hits the lane; `mouseDown` swallows it
                        // (selects the track only, never toggling arm) so a click can
                        // not abort the take - see `clipwave::liveTakeRect`.
                        if (liveTake.has_value())
                        {
                            // DE-DUPLICATION (defensive): the engine drops the recording
                            // context BEFORE it inserts the clip (`applyLastRecording`),
                            // so today a frame never sees both - this branch guards the
                            // invariant that a file is drawn once even if that ever
                            // changes (and it is what makes the paint path safe to
                            // reorder).
                            const bool realClipDrawn = std::any_of (
                                trackClips.begin(), trackClips.end(),
                                [&liveTake] (const Session::ClipInfo& c)
                                { return c.isWave && c.sourceFile == liveTake->sourceFile; });

                            if (! realClipDrawn)
                            {
                                const auto liveRect = clipwave::liveTakeRect (
                                    Timeline::xForTime (liveTake->startSeconds, window, trackTimelineArea),
                                    Timeline::xForTime (liveTake->endSeconds, window, trackTimelineArea),
                                    clipBand);

                                // Same horizontal cull as a real clip (shared helper ...
                                // plus the window's left edge, so a paged window never
                                // pins the take to the left edge).
                                if (liveTake->endSeconds > window.originSeconds
                                    && clipwave::liveTakeVisible (liveRect, trackTimelineArea))
                                {
                                    // `live = true`: the engine's growing recording
                                    // thumbnail (its cached Ptr is reused by drawClip —
                                    // never a fresh getThumbnailFor per frame) plus the
                                    // pulsing "growing edge" inside drawClip.
                                    drawClip (g, liveRect, *liveTake, liveTake->startSeconds,
                                              liveTake->endSeconds, false, true, window);

                                    // The live border (a real clip gets it after its
                                    // fade ramps; a fresh take has none yet).
                                    g.setColour (brand::record);
                                    g.drawRoundedRectangle (liveRect.toFloat().reduced (0.5f), 3.0f, 1.5f);
                                }
                            }
                        }
                    }

                    // Track-name overlay: drawn after the clips so it stays
                    // legible on top of the clip that now fills the lane. A faint
                    // backdrop keeps it readable over a bright clip.
                    {
                        const auto nameText = track->getName()
                              + (armed ? tr (TextKey::Main_ArmedSuffix) : juce::String());
                        g.setFont (brand::uiMedium (13.0f));

                        const auto nameWidth = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(),
                                                                                          nameText);
                        const auto textW = juce::jmin (nameArea.getWidth(), nameWidth + 12);

                        if (textW > 0 && nameArea.getHeight() > 0)
                        {
                            g.setColour (brand::bgWindow.withAlpha (0.55f));
                            g.fillRoundedRectangle (nameArea.withWidth (textW).toFloat(), 3.0f);
                        }

                        g.setColour (brand::textPrimary);
                        g.drawText (nameText, nameArea, juce::Justification::centredLeft);
                    }

                    // Epic 8 phase 1b: arm / mute / solo / input / mini-meter.
                    drawLaneControls (g, lane, isInput, inputReady, armEnabled, armed, recording,
                                      muted, soloed, index);

                    if (dim)
                        g.setOpacity (1.0f);

                    ++index;
                }
            }
            else
            {
                g.setColour (brand::textSecondary);
                g.setFont (brand::uiRegular (13.0f));
                g.drawText (tr (TextKey::Main_NoSessionLoaded), lanes, juce::Justification::centred);
            }

            // Epic 8 phase 4 (E8-4.2b): seconds-grid hairlines. O(1) step from
            // TimeGridSnap, drawn only when the step is readable at this zoom and
            // hidden while an Alt drag bypasses snapping (UX §7.4). Bounded by the
            // readability threshold (~one line per >= 6 px), allocation-free.
            if (session.getEdit() != nullptr && timeSnapEnabled
                && trackTimelineArea.getWidth() > 0
                && ! (clipDragActive && clipDragSnapBypassed))
            {
                const auto usablePx = juce::jmax (1, trackTimelineArea.getWidth()
                                                         - 2 * Timeline::hInset);
                const auto pxPerSec = window.spanSeconds > 0.0
                                          ? (double) usablePx / window.spanSeconds
                                          : 0.0;

                if (timesnap::hairlinesReadable (pxPerSec, timeSnapSeconds))
                {
                    const auto step = timeSnapSeconds;
                    const auto end = window.originSeconds + window.spanSeconds;
                    const auto firstIndex = (long long) std::ceil (
                        juce::jmax (0.0, window.originSeconds) / step - 1.0e-9);
                    const auto lastIndex = (long long) std::floor (end / step + 1.0e-9);
                    const auto gridTop = (float) trackLaneArea.getY() + 2.0f;
                    const auto gridBottom = (float) trackLaneArea.getBottom() - 2.0f;

                    g.setColour (brand::border.withAlpha (0.55f));

                    for (long long i = firstIndex; i <= lastIndex; ++i)
                    {
                        const auto t = (double) i * step;

                        if (t < window.originSeconds - 1.0e-9)
                            continue;

                        const auto x = (float) Timeline::xForTime (t, window,
                                                                   trackTimelineArea);
                        g.fillRect (juce::Rectangle<float> (x, gridTop, 1.0f,
                                                            gridBottom - gridTop));
                    }
                }
            }

            // P2-1d: automation lanes (cached state only; the 64 px row under the
            // selected track and the master lane as the last row of the stack).
            if (! trackLaneCache.rect.isEmpty())
                paintAutomationLane (g, trackLaneCache, window);

            if (! masterLaneCache.rect.isEmpty())
                paintAutomationLane (g, masterLaneCache, window);

            // cm markers/regions: a translucent band for a region plus a full-height
            // line for every marker, in the SAME window/x map as the clips (so the
            // ruler flag and the lane line are the same x). Drawn over the clips,
            // under the selection band and the playhead.
            for (auto& marker : markerSpans)
            {
                if (! rrs::markers::inWindow (marker, window))
                    continue;

                const auto x = (float) markers::xForMarker (marker.startSeconds, window,
                                                           trackTimelineArea);

                if (marker.isRange())
                {
                    const auto x2 = (float) markers::xForMarker (marker.endSeconds, window,
                                                                 trackTimelineArea);
                    const auto width = juce::jmax (1.0f, x2 - x);

                    g.setColour (brand::remote.withAlpha (0.07f));
                    g.fillRect (juce::Rectangle<float> (x, (float) trackLaneArea.getY() + 2.0f,
                                                        width,
                                                        (float) trackLaneArea.getHeight() - 4.0f));

                    g.setColour (brand::remote.withAlpha (0.45f));
                    g.fillRect (juce::Rectangle<float> (x, (float) trackLaneArea.getY() + 2.0f,
                                                        1.0f,
                                                        (float) trackLaneArea.getHeight() - 4.0f));
                    g.fillRect (juce::Rectangle<float> (x2 - 1.0f,
                                                        (float) trackLaneArea.getY() + 2.0f,
                                                        1.0f,
                                                        (float) trackLaneArea.getHeight() - 4.0f));

                    // Region name once, at the top of the band, cut to its width.
                    const auto budget = (int) width - 6;

                    if (budget >= 60)
                    {
                        g.setFont (brand::monoRegular (10.0f));
                        g.setColour (brand::remote);
                        g.drawText (markers::fitLabel (markers::labelFor (marker), budget,
                                                       markers::approxCharWidthPx),
                                    juce::Rectangle<int> ((int) x + 3,
                                                          trackLaneArea.getY() + 4, budget, 12),
                                    juce::Justification::centredLeft, true);
                    }
                }
                else
                {
                    g.setColour (brand::remote.withAlpha (0.6f));
                    g.fillRect (juce::Rectangle<float> (x, (float) trackLaneArea.getY() + 2.0f,
                                                        1.0f,
                                                        (float) trackLaneArea.getHeight() - 4.0f));
                }
            }

            // FR-EXP-2: shade the selected region across the arrangement so the
            // export span is unmistakable (drawn under the playhead).
            if (session.getEdit() != nullptr && session.hasSelection()
                && session.getSelectionEndSeconds() > window.originSeconds)
            {
                const auto sx = (float) Timeline::xForTime (session.getSelectionStartSeconds(),
                                                            window, trackTimelineArea);
                const auto ex = (float) Timeline::xForTime (session.getSelectionEndSeconds(),
                                                            window, trackTimelineArea);
                g.setColour (brand::accent.withAlpha (0.14f));
                g.fillRect (juce::Rectangle<float> (sx, (float) trackLaneArea.getY() + 2.0f,
                                                    juce::jmax (1.0f, ex - sx),
                                                    (float) trackLaneArea.getHeight() - 4.0f));
            }

            // Playhead running down the arrangement, using the same x<->time map
            // as the ruler so the two lines up exactly. Not drawn when it lies before
            // the (frozen, paged) window - pinning it to the left edge would lie.
            if (session.getEdit() != nullptr && session.getPositionSeconds() >= window.originSeconds)
            {
                const auto x = (float) Timeline::xForTime (session.getPositionSeconds(),
                                                           window, trackTimelineArea);
                g.setColour (brand::accent.withAlpha (0.85f));
                g.fillRect (juce::Rectangle<float> (x - 1.0f, (float) trackLaneArea.getY() + 2.0f,
                                                    2.0f, (float) trackLaneArea.getHeight() - 4.0f));
            }

            // Snap indicator: a subtle warning-tinted line at the boundary the
            // dragged edge is being pulled onto, distinct from the accent
            // playhead.
            if (clipDragActive && snapActive && snapTime >= window.originSeconds)
            {
                const auto x = (float) Timeline::xForTime (snapTime, window, trackTimelineArea);
                g.setColour (brand::warning.withAlpha (0.9f));
                g.fillRect (juce::Rectangle<float> (x - 1.0f, (float) trackLaneArea.getY() + 2.0f,
                                                    2.0f, (float) trackLaneArea.getHeight() - 4.0f));
            }

            g.restoreState();
        }

        // Epic 8 phase 3a: status-line triad + compact input meter (the message
        // zone is the read-only `statusLabel` child, painted after this).
        paintStatusStrip (g);
    }

    void MainComponent::resized()
    {
        // Spacing scale: 4 / 8 / 12 / 16 / 24 / 32.
        auto area = getLocalBounds().reduced (12);

        // Title spans the full window width.
        titleLabel.setBounds (area.removeFromTop (26));
        area.removeFromTop (4);

        // The status line and the action row are bottom-anchored full-width, so
        // the sidebar column (Epic 8 phase 1a) can run down to the action row.
        // Epic 8 phase 3a: the status row is 28 px and splits into three zones
        // (message | LAT/XRUN/CPU triad | compact input meter); the RecordHud row
        // above it and the action row below it keep their geometry (pure
        // `status_strip` maths).
        auto outer = area;
        recordHudLabel.setBounds (outer.removeFromBottom (status_strip::recordHudHeight));
        outer.removeFromBottom (status_strip::recordHudGap);
        statusStripRow = outer.removeFromBottom (status_strip::height);
        outer.removeFromBottom (status_strip::statusToActionGap);

        {
            const auto metrics = status_strip::layout (statusStripRow.getWidth(),
                                                       diagReservedTriadWidth,
                                                       status_strip::compact::reservedWidth());
            statusStripShowTriad = metrics.showTriad;
            statusStripShowMeter = metrics.showMeter;
            statusStripTriad = {};
            statusStripMeter = {};
            statusStripDivider1 = {};
            statusStripDivider2 = {};

            auto row = statusStripRow;

            if (statusStripShowMeter)
            {
                statusStripMeter = row.removeFromRight (metrics.meterWidth);
                row.removeFromRight (status_strip::zoneGap);
                statusStripDivider2 = row.removeFromRight (status_strip::dividerWidth)
                                          .withTrimmedTop (status_strip::dividerInsetY)
                                          .withTrimmedBottom (status_strip::dividerInsetY);
                row.removeFromRight (status_strip::zoneGap);
            }

            if (statusStripShowTriad)
            {
                statusStripTriad = row.removeFromRight (metrics.triadWidth);
                row.removeFromRight (status_strip::zoneGap);
                statusStripDivider1 = row.removeFromRight (status_strip::dividerWidth)
                                          .withTrimmedTop (status_strip::dividerInsetY)
                                          .withTrimmedBottom (status_strip::dividerInsetY);
                row.removeFromRight (status_strip::zoneGap);
            }

            statusStripMessage = row.withWidth (juce::jmax (0, row.getWidth()));
        }

        statusLabel.setBounds (statusStripMessage);

        const auto actionHeight = layoutActionRow (outer);
        outer.removeFromBottom (actionHeight);
        outer.removeFromBottom (8);

        // Left sidebar column + right work column. Cap the sidebar so the fixed
        // transport row (icons + count-in/MIDI + timecode) is never clipped at the
        // minimum window width (owner R: effectiveMax = f(window width)).
        auto mainRow = outer;
        sidebarPanel.setMaxWidthForWindow (sidebar::effectiveMaxWidth (getWidth()));
        sidebarPanel.setBounds (mainRow.removeFromLeft (sidebarPanel.getTotalWidth()));
        mainRow.removeFromLeft (8);

        auto right = mainRow;

        // Transport row: icon-only squares (>= 32x32) with consistent 8 px gaps.
        // Record is 40x40 to keep its emphasis; the rest are 36x36, vertically
        // centred in the 40 px row. The Click button is icon-only (metronome),
        // followed by a "Count-in" caption + compact combo, so the row never
        // overflows at the minimum window size.
        auto transportRow = right.removeFromTop (40);
        const auto transportRowWidth = transportRow.getWidth();

        auto placeTransport = [&transportRow] (BrandButton& b, int size)
        {
            const auto w = juce::jmax (b.getPreferredWidth(), size);
            b.setBounds (transportRow.removeFromLeft (w).withSizeKeepingCentre (w, size));
        };

        placeTransport (armButton,       36);
        transportRow.removeFromLeft (8);
        placeTransport (recordButton,    40);
        transportRow.removeFromLeft (8);
        placeTransport (playButton,      36);
        transportRow.removeFromLeft (8);
        placeTransport (stopButton,      36);
        transportRow.removeFromLeft (8);
        placeTransport (goToStartButton, 36);
        transportRow.removeFromLeft (16);
        placeTransport (monitorButton,   36);
        transportRow.removeFromLeft (8);
        placeTransport (metronomeButton, 36);
        transportRow.removeFromLeft (8);
        countInLabel.setBounds (transportRow.removeFromLeft (54).withSizeKeepingCentre (54, 20));
        transportRow.removeFromLeft (6);
        countInBox.setBounds (transportRow.removeFromLeft (110).withSizeKeepingCentre (110, 28));
        transportRow.removeFromLeft (8);

        // Epic 5: MIDI input selector, then the transport readout takes the rest.
        midiInputLabel.setBounds (transportRow.removeFromLeft (48).withSizeKeepingCentre (48, 20));
        transportRow.removeFromLeft (6);
        midiInputBox.setBounds (transportRow.removeFromLeft (140).withSizeKeepingCentre (140, 28));
        transportRow.removeFromLeft (8);

        // Clamp so a very narrow row can never hand a label a negative width
        // (the fixed controls above already fit at the 1100 px minimum window).
        // Compact IN/OUT meters at the RIGHT end of the top bar (Audacity-style).
        // Only when the row can hold them; otherwise hide them so they never overlap
        // the MIDI/count-in/timecode controls (small windows 1200/1280 px).
        const bool showCompact = sidebar::showCompactMeters (transportRowWidth);
        compactMeters.setVisible (showCompact);

        if (showCompact)
        {
            auto meterArea = transportRow.removeFromRight (compactMeters.getPreferredWidth());
            transportRow.removeFromRight (8);
            compactMeters.setBounds (meterArea.withSizeKeepingCentre (
                compactMeters.getPreferredWidth(),
                juce::jmin (compactMeters.getPreferredHeight(), meterArea.getHeight())));
        }

        transportLabel.setBounds (transportRow.withWidth (juce::jmax (0, transportRow.getWidth())));

        right.removeFromTop (8);

        // Epic 4: arrangement edit row (Undo/Redo + clip operations). Icon-only
        // 32x32 squares with the same 4 px grouping as before; `iconOnly` makes
        // `getPreferredWidth()` return the square size, so the old text-width
        // clamp (jmax ..., 68) is gone.
        auto editRow = right.removeFromTop (32);

        for (auto* b : { &undoButton, &redoButton, &splitClipButton, &deleteClipButton,
                         &duplicateClipButton, &loopClipButton, &crossfadeButton,
                         &stretchClipButton })
        {
            b->setBounds (editRow.removeFromLeft (32).withSizeKeepingCentre (32, 32));
            editRow.removeFromLeft (4);
        }

        // Epic 8 phase 1a (owner R-B): compact lane-height dropdown at the right
        // edge of the edit row. WV-2 adds the clip-waveform view switcher just to
        // its left (same compact pattern, no extra row).
        heightPresetButton.setBounds (editRow.removeFromRight (32).withSizeKeepingCentre (32, 32));
        waveformButton.setBounds (editRow.removeFromRight (32).withSizeKeepingCentre (32, 32));

        right.removeFromTop (8);

        auto bottom = right;

        const bool concertMode = session.isConcertRecordingSession();

        // Studio: a two-tab switch (Mixer | Inputs) at the top of the bottom area.
        // A concert session always shows the Inputs/Tracks strips (its channel rails).
        const bool showInputs = concertMode || bottomShowsInputs;

        if (! concertMode)
        {
            auto tabRow = bottom.removeFromTop (26);
            mixerTabButton.setBounds (tabRow.removeFromLeft (72).reduced (0, 2));
            tabRow.removeFromLeft (4);
            inputsTabButton.setBounds (tabRow.removeFromLeft (80).reduced (0, 2));
            bottom.removeFromTop (2);
        }

        mixerTabButton.setVisible (! concertMode);
        inputsTabButton.setVisible (! concertMode);
        mixerTabButton.setToggleState (! showInputs, juce::dontSendNotification);
        inputsTabButton.setToggleState (showInputs, juce::dontSendNotification);

        inputsTracksPanel.setVisible (showInputs);
        mixerPanel.setVisible (false);

        if (showInputs)
        {
            // Inputs/Tracks uses a FIXED height (like the mixer), never the whole
            // bottom area: the arrangement keeps >=120 px so the ruler/lanes stay
            // usable (the owner saw the arrangement vanish when the tab was chosen).
            // Manually collapsed, only the compact header strip stays and the
            // arrangement gets the rest back.
            const bool inputsCollapsed = inputsTracksPanel.isCollapsed();
            const int panelHeight = rrs::inputpanel::inputsPanelHeight (
                inputsCollapsed, InputsTracksPanel::preferredHeight, bottom.getHeight(),
                concertMode);

            inputsTracksPanel.setBounds (bottom.removeFromBottom (panelHeight));

            if (! inputsCollapsed)
                bottom.removeFromBottom (8);
        }
        else
        {
            const int mixerHeight = mixerPanel.isCollapsed() ? MixerPanel::headerHeight
                                                             : MixerPanel::preferredHeight;

            if (bottom.getHeight() > MixerPanel::preferredHeight + 80)
            {
                mixerPanel.setVisible (true);
                mixerPanel.setBounds (bottom.removeFromBottom (mixerHeight));
                bottom.removeFromBottom (8);
            }
        }

        // P4-3c: Reference A/B bar (56 px) above the bottom panel, below the
        // arrangement. It is NOT part of MixerPanel and NEVER joins
        // `editlock::lockedPanels`: the panel owns the measurement lock (Cancel
        // stays clickable) and is made inert for foreign renders via setExportBusy.
        abBarHasRoom = bottom.getHeight() >= abrefui::visibleMinHeight;
        const bool abBarVisible = abrefui::panelShouldBeVisible (
            { session.getEdit() != nullptr, session.getNumAudioTracks() > 0,
              session.hasAbReference(), concertMode, bottom.getHeight() });
        referencePanel.setVisible (abBarVisible);

        if (abBarVisible)
        {
            bottom.removeFromBottom (abrefui::panelGap);
            referencePanel.setBounds (bottom.removeFromBottom (abrefui::panelHeight));
        }

        // Epic 3 overlays: centred panels over the arrangement.
        if (pluginBrowser.isVisible() || routingPanel.isVisible())
        {
            auto overlay = getLocalBounds().reduced (20);
            const auto w = juce::jmin (780, overlay.getWidth());
            const auto h = juce::jmin (520, overlay.getHeight());
            auto r = juce::Rectangle<int> (w, h).withCentre (overlay.getCentre());
            pluginBrowser.setBounds (r);
            routingPanel.setBounds (r);
        }

        // P0-2b: the Markup window keeps its own persisted/moved geometry, clamped
        // to the overlay area of the main window.
        if (markerListPanel.isVisible())
            layoutMarkupPanel();

        // C3/P0-2: the unified FX window keeps its user-chosen (persisted) geometry,
        // clamped to the overlay area of the main window.
        if (fxPanel.isVisible())
            layoutFxPanel();

        // Epic 5: the piano roll uses almost the whole window (it needs room for
        // four octaves of pitch rows and the beat grid).
        if (pianoRoll.isVisible())
        {
            auto r = getLocalBounds().reduced (24);
            r.removeFromTop (36);
            pianoRoll.setBounds (r);
        }

        auto middle = bottom;

        // The big right-hand meter panel is OPT-IN (Layout -> Show meter panel);
        // by default the arrangement gets the full width. The compact top meters
        // always show IN/OUT.
        meterPanel.setVisible (showMeterPanel);

        if (showMeterPanel)
        {
            meterPanel.setBounds (middle.removeFromRight (meterPanel.getPreferredWidth()).reduced (2));
            middle.removeFromRight (6);
        }

        // Lane scrollbar gutter on the right edge of the lanes, left of the meter
        // (Epic 8 phase 1a). It is hidden unless the lane stack overflows. The
        // ruler and the lanes share the reduced width so their x<->time map
        // still lines up.
        auto scrollGutter = middle.removeFromRight (8);

        // Ruler directly above the arrangement lanes. Epic 8 phase 1b: trim its
        // left by the control gutter so the ticks line up with the clip zone
        // (the map's left edge is the gutter's right edge).
        auto rulerRow = middle.removeFromTop (Timeline::preferredHeight);
        timeline.setBounds (track_lane::timelineAreaFor (rulerRow));
        middle.removeFromTop (2);

        // FR-EXP-2: selection start/end readout just under the ruler.
        selectionLabel.setBounds (middle.removeFromTop (16));

        middle.removeFromTop (2);
        trackLaneArea = middle;

        // The clip/playhead/ruler share this map: left edge = gutter's right (see
        // track_lane::timelineAreaFor / laneContentX for the explicit invariant).
        trackTimelineArea = track_lane::timelineAreaFor (trackLaneArea);

        // The scrollbar sits in the gutter beside the lanes (not beside the ruler).
        if (laneScrollBar != nullptr)
            laneScrollBar->setBounds (scrollGutter.withY (trackLaneArea.getY())
                                                  .withHeight (trackLaneArea.getHeight())
                                                  .reduced (0, 2));

        updateLaneScrollBar();
        rebuildTrackLaneRects();
    }

    void MainComponent::rebuildTrackLaneRects()
    {
        trackLaneRects.clear();
        automationLaneRect = {};
        masterLaneRect = {};
        automationStackRows.clear();

        if (! trackLaneArea.isEmpty() && session.getEdit() != nullptr)
        {
            // One *uniform* height for every lane (owner bug fix): the input track and
            // every imported "minus" lane used to differ, which made the shorter
            // clips' fades/trim handles hard to hit. See ui/TrackLaneLayout.h.
            // Epic 8 phase 1a: the lane height preset and the vertical scroll offset
            // are baked in here, so paint() and every hit-test share one mapping.
            // P2-1d: the same stack inserts the 64 px automation lane under the
            // selected track and the master lane last (ui/AutomationLaneLayout.h);
            // with both lanes closed the track rectangles are bit-identical to
            // track_lane::computeLaneRects (unit-tested regression).
            automationStackRows = autolane::rows (trackLaneArea, automationStackParams());

            for (const auto& row : automationStackRows)
            {
                if (row.kind == autolane::RowKind::track)
                    trackLaneRects.push_back (row.rect);
                else if (row.kind == autolane::RowKind::automation)
                    automationLaneRect = row.rect;
                else if (row.kind == autolane::RowKind::master)
                    masterLaneRect = row.rect;
            }
        }

        refreshAutomationLaneCaches();
        syncMixerAutomationLaneState();
    }

    //==============================================================================
    // P2-1d: automation lane (FR-AUT-6). The lane lives in the existing arrangement:
    // geometry/curve maths is pure (ui/AutomationLaneLayout.h), point edits are pure
    // (ui/AutomationLaneModel.h) and every committed action is ONE Session call.
    //==============================================================================
    Session::AutomationCurveTarget MainComponent::automationTargetFor (
        const AutomationLaneCache& lane) const
    {
        return autolane::curveTargetForLane (lane.state);
    }

    MainComponent::AutomationLaneCache& MainComponent::automationLaneForMouse (bool master)
    {
        return master ? masterLaneCache : trackLaneCache;
    }

    const MainComponent::AutomationLaneCache& MainComponent::automationLaneForMouse (
        bool master) const
    {
        return master ? masterLaneCache : trackLaneCache;
    }

    void MainComponent::refreshAutomationLaneCaches()
    {
        // (P2-2d) helper: resolve the saved plugin target + its labels off the paint
        // path. Labels: parameter name (fallback paramID); when another plugin of the
        // same chain exposes a parameter with the same name -> `<plugin> - <param>`.
        const auto fxLabelFor = [this] (bool master, int trackIndex,
                                        const pluginparam::Target& target) -> juce::String
        {
            std::vector<autolane::FxLabelPlugin> plugins;

            if (target.builtin)
            {
                const auto builtins = master ? session.getMasterBuiltinPlugins()
                                             : session.getTrackBuiltinPlugins (trackIndex);

                for (const auto& info : builtins)
                {
                    const auto* type = rrs::builtin::find (info.typeId);
                    autolane::FxLabelPlugin plugin;
                    plugin.pluginLabel = type != nullptr ? type->displayName : info.typeId;
                    plugin.isTarget = info.pluginIndex == target.pluginIndex
                                      && (target.typeId.isEmpty()
                                          || pluginparam::sameBuiltinIdentity (info.typeId,
                                                                               target.typeId));
                    const auto params = master
                                            ? session.getMasterPluginAutomatableParameters (
                                                  true, info.pluginIndex)
                                            : session.getTrackPluginAutomatableParameters (
                                                  trackIndex, true, info.pluginIndex);

                    for (const auto& p : params)
                        plugin.parameters.emplace_back (p.paramID, p.name);

                    plugins.push_back (std::move (plugin));
                }
            }
            else
            {
                const auto externals = master ? session.getMasterPlugins()
                                              : session.getTrackPlugins (trackIndex);

                for (const auto& id : externals)
                {
                    autolane::FxLabelPlugin plugin;
                    plugin.pluginLabel = fxwin::externalLabel (id.vendor, id.name);
                    plugin.isTarget = id.index == target.pluginIndex
                                      && pluginparam::sameExternalIdentity (id.vendor, id.name,
                                                                            target.vendor,
                                                                            target.name);
                    const auto params = master
                                            ? session.getMasterPluginAutomatableParameters (
                                                  false, id.index)
                                            : session.getTrackPluginAutomatableParameters (
                                                  trackIndex, false, id.index);

                    for (const auto& p : params)
                        plugin.parameters.emplace_back (p.paramID, p.name);

                    plugins.push_back (std::move (plugin));
                }
            }

            return autolane::fxPluginParamLabel (plugins, target.paramID);
        };

        const auto params = automationStackParams();
        const int numTracks = params.numTracks;
        const bool trackVisible = showsTrackLane (params) && selectedTrackIndex >= 0
                                  && selectedTrackIndex < numTracks
                                  && ! automationLaneRect.isEmpty();
        const bool masterVisible = automationMasterLaneOpen && ! masterLaneRect.isEmpty();

        if (! trackVisible && ! masterVisible)
        {
            if (! trackLaneCache.rect.isEmpty() || ! masterLaneCache.rect.isEmpty()
                || ! trackLaneCache.points.empty() || ! masterLaneCache.points.empty()
                || automationSelectionLane != AutomationSelectionLane::none)
            {
                trackLaneCache = AutomationLaneCache {};
                masterLaneCache = AutomationLaneCache {};
                clearAutomationSelection();
            }

            automationCacheKey = AutomationCacheKey {};
            automationCacheKey.sessionSerial = session.getSessionSerial();
            automationCacheKey.numTracks = numTracks;
            automationCacheKey.selectedTrack = selectedTrackIndex;
            automationCacheKey.param = (int) automationParam;
            automationCacheKey.masterParam = (int) automationMasterParam;
            automationCacheKey.fxTargetRev = automationFxTargetRev;
            automationCacheKey.masterFxTargetRev = automationMasterFxTargetRev;
            automationCacheKey.trackLaneOpen = automationLaneOpen;
            automationCacheKey.masterLaneOpen = automationMasterLaneOpen;
            automationCacheDirty = false;
            return;
        }

        const bool busy = anyExportBusy();
        const bool playing = session.isPlaying();
        const bool writeActive = session.isAutomationWriteActive();
        const int serial = session.getSessionSerial();

        AutomationCacheKey key;
        key.sessionSerial = serial;
        key.numTracks = numTracks;
        key.selectedTrack = selectedTrackIndex;
        key.param = (int) automationParam;
        key.masterParam = (int) automationMasterParam;
        key.fxTargetRev = automationFxTargetRev;
        key.masterFxTargetRev = automationMasterFxTargetRev;
        key.trackLaneOpen = automationLaneOpen;
        key.masterLaneOpen = automationMasterLaneOpen;
        key.busy = busy;
        key.playing = playing;
        key.writeActive = writeActive;
        key.trackVisible = trackVisible;
        key.masterVisible = masterVisible;

        const bool sameKey = key.sessionSerial == automationCacheKey.sessionSerial
                             && key.numTracks == automationCacheKey.numTracks
                             && key.selectedTrack == automationCacheKey.selectedTrack
                             && key.param == automationCacheKey.param
                             && key.masterParam == automationCacheKey.masterParam
                             && key.fxTargetRev == automationCacheKey.fxTargetRev
                             && key.masterFxTargetRev == automationCacheKey.masterFxTargetRev
                             && key.trackLaneOpen == automationCacheKey.trackLaneOpen
                             && key.masterLaneOpen == automationCacheKey.masterLaneOpen
                             && key.busy == automationCacheKey.busy
                             && key.playing == automationCacheKey.playing
                             && key.writeActive == automationCacheKey.writeActive
                             && key.trackVisible == automationCacheKey.trackVisible
                             && key.masterVisible == automationCacheKey.masterVisible;

        // Geometry-only update (scroll / resize): no Session reads at all.
        const auto applyGeometry = [&] (AutomationLaneCache& cache, bool visible,
                                        const juce::Rectangle<int>& rect)
        {
            if (! visible || rect.isEmpty())
                return;

            cache.rect = rect;
            cache.curveBand = autolane::curveBandFor (rect);
        };

        if (sameKey && ! automationCacheDirty)
        {
            // Idle 10 Hz tick: nothing changed — skip getLinkGroups, point copies
            // and font measurements completely.
            applyGeometry (trackLaneCache, trackVisible, automationLaneRect);
            applyGeometry (masterLaneCache, masterVisible, masterLaneRect);
            return;
        }

        const double playhead = session.getPositionSeconds();
        const double passStart = session.getAutomationPassStartSeconds();

        const auto findLinkGroup = [this] (int trackIndex)
        {
            if (trackIndex < 0)
                return -1;

            const auto groups = session.getLinkGroups();

            for (int i = 0; i < (int) groups.size(); ++i)
                if (groups[(size_t) i].trackIndices.contains (trackIndex))
                    return i;

            return -1;
        };

        auto fill = [&] (AutomationLaneCache& cache, bool isMaster, bool visible,
                         const juce::Rectangle<int>& rect)
        {
            cache.state = autolane::LaneState {};
            cache.rect = {};
            cache.curveBand = {};
            cache.headerMetrics = autolane::HeaderMetrics {};
            cache.points.clear();
            cache.fxTarget = pluginparam::Target {};
            cache.fxActive = false;
            cache.fxConfigured = false;
            cache.fxMasterPlugin = false;
            cache.baseValue = 0.0f;
            cache.hasBaseValue = false;
            cache.baseReadout = {};
            cache.baseReadoutWidth = 0;

            cache.state.isMaster = isMaster;
            cache.state.busy = busy;
            cache.state.playing = playing;
            cache.state.playheadSeconds = playhead;
            cache.state.writeActive = writeActive;
            cache.state.passStartSeconds = passStart;

            if (! visible || rect.isEmpty())
                return;

            cache.rect = rect;
            cache.curveBand = autolane::curveBandFor (rect);

            const auto configured = isMaster ? automationMasterParam : automationParam;
            cache.fxConfigured = configured == autolane::LaneParam::fx;

            auto resolveFx = [&] () -> bool
            {
                if (! cache.fxConfigured)
                    return false;

                const auto& raw = isMaster ? automationMasterFxTarget : automationFxTarget;

                if (raw.isEmpty())
                    return false;

                pluginparam::Target resolved;

                if (! session.resolvePersistedPluginParameterTarget (
                        isMaster, isMaster ? -1 : selectedTrackIndex, raw, resolved))
                    return false;

                cache.fxTarget = resolved;
                cache.fxActive = true;
                cache.fxMasterPlugin = isMaster;
                return true;
            };

            if (isMaster)
            {
                resolveFx();
                const auto effective = autolane::effectiveLaneParam (
                    configured, cache.fxActive);
                cache.state.parameter = autolane::toParameter (effective);
                cache.state.mode = session.getMasterAutomationMode();
                // P2-2d: master-plugin lane — mode selector always disabled and no
                // live recording (`WR` never shown, P2-2b master write refusal).
                cache.state.modeEditable = ! cache.fxMasterPlugin;
                cache.state.recording = laneRecordingNow (cache, true);
            }
            else
            {
                cache.state.trackIndex = selectedTrackIndex;
                const int group = findLinkGroup (selectedTrackIndex);

                if (group >= 0)
                {
                    // UX §2.1/§2.2: a linked-pair member's lane shows the PAIR curve.
                    // The pair has no separate engine mode / write-on-move yet
                    // (FR-MX-4 follow-up): mode selector disabled (M-6), no live
                    // recording. The user's track mode is NOT shown as the pair mode.
                    // P2-2d: the pair lane has no FX chip (pair API covers volume/pan).
                    cache.state.isPair = true;
                    cache.state.groupIndex = group;
                    cache.state.parameter = autolane::toParameter (
                        configured == autolane::LaneParam::fx ? autolane::LaneParam::volume
                                                              : configured);
                    cache.state.mode = Session::AutomationMode::read;
                    cache.state.modeEditable = false;
                    cache.state.recording = laneRecordingNow (cache, false);
                }
                else
                {
                    resolveFx();
                    const auto effective = autolane::effectiveLaneParam (
                        configured, cache.fxActive);
                    cache.state.parameter = autolane::toParameter (effective);
                    cache.state.mode = session.getAutomationMode (selectedTrackIndex);
                    cache.state.modeEditable = true;
                    cache.state.recording = laneRecordingNow (cache, false);
                }
            }

            cache.state.fxActive = cache.fxActive;
            cache.state.pluginTarget = cache.fxTarget;

            if (cache.fxActive)
            {
                cache.state.fxParamLabel = fxLabelFor (isMaster,
                                                       isMaster ? -1 : selectedTrackIndex,
                                                       cache.fxTarget);
                cache.state.fxGutterLabel = tr (TextKey::Auto_ParamFx) + " "
                                            + cache.state.fxParamLabel;
            }

            const auto target = automationTargetFor (cache);
            cache.state.parameterAvailable = session.hasAutomationTarget (target);

            if (cache.state.parameterAvailable)
            {
                cache.points = session.getAutomationPoints (target);
                cache.state.hasPoints = ! cache.points.empty();

                // P2-1d UX fix: current/static level for the empty-lane baseline
                // and the value magnet (never read from paint). Only computed when
                // the target actually exists and no offline render owns the Edit
                // (a missing track/master/plugin must not silently read as "0 dB";
                // plugin formatting is skipped while busy).
                float base = 0.0f;
                bool haveBase = false;

                if (! busy)
                {
                    if (cache.fxActive)
                    {
                        base = session.getPluginParameterAutomationValue (cache.fxTarget);
                        haveBase = std::isfinite (base);
                    }
                    else if (isMaster)
                    {
                        if (session.getEdit() != nullptr)
                        {
                            base = cache.state.parameter == automation::Parameter::Volume
                                       ? session.getMasterGainDb()
                                       : session.getMasterPan();
                            haveBase = true;
                        }
                    }
                    else if (cache.state.isPair)
                    {
                        if (cache.state.groupIndex >= 0)
                        {
                            base = cache.state.parameter == automation::Parameter::Volume
                                       ? session.getLinkGroupGainDb (cache.state.groupIndex)
                                       : session.getLinkGroupPan (cache.state.groupIndex);
                            haveBase = true;
                        }
                    }
                    else if (juce::isPositiveAndBelow (cache.state.trackIndex, numTracks))
                    {
                        base = cache.state.parameter == automation::Parameter::Volume
                                   ? session.getTrackGainDb (cache.state.trackIndex)
                                   : session.getTrackPan (cache.state.trackIndex);
                        haveBase = true;
                    }
                }

                if (haveBase && cache.fxActive)
                {
                    base = juce::jlimit (0.0f, 1.0f, std::isfinite (base) ? base : 0.0f);
                    cache.baseReadout = session.formatPluginParameterValue (cache.fxTarget,
                                                                            base);
                }
                else if (haveBase)
                {
                    base = autolane::clampEditValue (autolane::laneValueAxis (cache.state),
                                                     base);
                    cache.baseReadout = autolane::formatPointValue (cache.state.parameter,
                                                                    base);
                }

                cache.baseValue = base;
                cache.hasBaseValue = haveBase;
                cache.baseReadoutWidth = cache.baseReadout.isNotEmpty()
                                             ? juce::GlyphArrangement::getStringWidthInt (
                                                   brand::uiMedium (9.5f), cache.baseReadout)
                                                   + 10
                                             : 0;
            }

            // Chip widths are measured off the paint path (paint only lays out the
            // cached metrics).
            cache.headerMetrics = automationHeaderMetrics (cache);
        };

        fill (trackLaneCache, false, trackVisible, automationLaneRect);
        fill (masterLaneCache, true, masterVisible, masterLaneRect);

        // Drop a selection that no longer points at a live point (session change,
        // parameter switch, undo/redo, track removed...).
        const auto selectionValid = [&] (const AutomationLaneCache& cache,
                                         AutomationSelectionLane laneKind)
        {
            return cache.state.parameterAvailable
                   && automationSelectionLane == laneKind
                   && automationSelectedPoint >= 0
                   && automationSelectedPoint < (int) cache.points.size();
        };

        if (automationSelectionLane == AutomationSelectionLane::track
            && ! selectionValid (trackLaneCache, AutomationSelectionLane::track))
            clearAutomationSelection();

        if (automationSelectionLane == AutomationSelectionLane::master
            && ! selectionValid (masterLaneCache, AutomationSelectionLane::master))
            clearAutomationSelection();

        // Drop the FX parameter picker when it no longer has a live anchor/lane or
        // while an offline render owns the Edit (UX §2.6).
        if (automationFxPickerOpen)
        {
            const auto& pickerLane = automationFxPickerMaster ? masterLaneCache : trackLaneCache;

            if (busy || pickerLane.rect.isEmpty() || pickerLane.state.recording
                || pickerLane.state.writeActive)
                closeFxPicker();
        }

        automationCacheKey = key;
        automationCacheDirty = false;
    }

    bool MainComponent::laneRecordingNow (const AutomationLaneCache& cache, bool master) const
    {
        if (master)
            return cache.fxActive ? false
                                  : session.isMasterAutomationRecording (
                                        cache.state.parameter);

        if (cache.state.isPair)
            return false;

        if (cache.fxActive)
            return session.isPluginParameterAutomationRecording (cache.fxTarget);

        return session.isAutomationRecording (cache.state.trackIndex, cache.state.parameter);
    }

    void MainComponent::refreshAutomationLiveState()
    {
        if (anyExportBusy() || (trackLaneCache.rect.isEmpty() && masterLaneCache.rect.isEmpty()))
            return;

        const bool playing = session.isPlaying();
        const bool writeActive = session.isAutomationWriteActive();
        const bool sessionRecording = session.isRecording();
        const bool cachedRecording = trackLaneCache.state.recording
                                     || masterLaneCache.state.recording;

        if (! playing && ! writeActive && ! sessionRecording && ! cachedRecording)
        {
            automationLivePollerActive = false;
            return;
        }

        const double playhead = session.getPositionSeconds();
        const double passStart = session.getAutomationPassStartSeconds();
        bool anyLaneRecording = false;

        auto update = [&] (AutomationLaneCache& cache, bool isMaster)
        {
            if (cache.rect.isEmpty())
                return;

            cache.state.playing = playing;
            cache.state.playheadSeconds = playhead;
            cache.state.writeActive = writeActive;
            cache.state.passStartSeconds = passStart;

            if (! cache.state.parameterAvailable)
                return;

            // Points change only while the engine records them (open pass / recording
            // parameter, 10 Hz flush). In Read playback the curve is static: update
            // the playhead only — never copy points/mode every tick (M-3).
            if (! writeActive && ! cache.state.recording)
                return;

            if (isMaster)
                cache.state.mode = session.getMasterAutomationMode();
            else if (! cache.state.isPair)
                cache.state.mode = session.getAutomationMode (cache.state.trackIndex);

            cache.state.recording = laneRecordingNow (cache, isMaster);

            if (cache.state.recording)
                anyLaneRecording = true;

            if (writeActive || cache.state.recording)
            {
                cache.points = session.getAutomationPoints (automationTargetFor (cache));
                cache.state.hasPoints = ! cache.points.empty();
            }
        };

        update (trackLaneCache, false);
        update (masterLaneCache, true);

        const bool liveNow = writeActive || anyLaneRecording;

        if (automationLivePollerActive && ! liveNow)
            automationCacheDirty = true;   // one final refresh after the pass ends

        automationLivePollerActive = liveNow;

        if (automationFxPickerOpen && liveNow)
            closeFxPicker();

        if (automationSelectionLane == AutomationSelectionLane::track
            && automationSelectedPoint >= (int) trackLaneCache.points.size())
            clearAutomationSelection();
        else if (automationSelectionLane == AutomationSelectionLane::master
                 && automationSelectedPoint >= (int) masterLaneCache.points.size())
            clearAutomationSelection();
    }

    void MainComponent::clearAutomationSelection()
    {
        automationSelectionLane = AutomationSelectionLane::none;
        automationSelectedPoint = -1;
    }

    // M-1: undo/redo clear the clip selection, but an open automation lane must keep
    // its selected track (validated: undoing a removed track can leave the cached
    // index out of range -> clamp to the last surviving track, or drop the selection
    // when the session has no tracks at all). pluginBrowser/fxPanel follow exactly as
    // selectClip does.
    void MainComponent::preserveTrackSelectionForAutomationLaneAfterUndo()
    {
        if (! automationLaneOpen)
        {
            selectClip (-1, -1);
            return;
        }

        const int trackCount = session.getNumAudioTracks();
        int track = selectedTrackIndex;

        if (track >= trackCount)
            track = trackCount - 1;

        if (track < 0 || track >= trackCount)
        {
            selectClip (-1, -1);
            return;
        }

        selectedTrackIndex = track;
        selectedClipIndex = -1;
        pluginBrowser.setTargetTrack (selectedTrackIndex);

        if (fxPanel.isVisible() && session.getEdit() != nullptr
            && selectedTrackIndex != fxPanel.getTrackIndex())
        {
            fxPanel.setTrack (selectedTrackIndex);
            fxPanel.refresh();
        }

        clearAutomationSelection();
        cancelAutomationDrag();
    }

    void MainComponent::updateAutomationHover (juce::Point<int> position, bool altDown,
                                                bool shiftDown)
    {
        if (trackLaneCache.rect.isEmpty() && masterLaneCache.rect.isEmpty()
            && ! automationHoverActive)
            return;

        // N-2: no refreshTimelineWindow() per mouse-move — hit-tests use the window
        // refreshed by paint / the 30 Hz timer / mouseDown.
        bool newActive = false;
        bool newMaster = false;
        autolane::HeaderPart newHeader = autolane::HeaderPart::none;
        int newPoint = -1;
        int newShapeCurvePoint = -1;
        int newShapeSelectedPoint = -1;
        autolane::ShapeHandleSide newShapeSide = autolane::ShapeHandleSide::outgoing;
        bool master = false;
        bool newReadout = false;
        bool newReadoutHasKey = false;
        double newReadoutTime = 0.0;
        float newReadoutValue = 0.0f;
        juce::String newReadoutText;
        int newReadoutWidth = 0;
        juce::Rectangle<int> newReadoutRect;

        if (automationLaneHitTest (position, master) && ! anyExportBusy())
        {
            const auto& lane = automationLaneForMouse (master);

            if (! lane.rect.isEmpty())
            {
                newActive = true;
                newMaster = master;
                const auto layout = automationHeaderLayout (lane);
                newHeader = autolane::headerPartAt (layout, position);

                if (newHeader == autolane::HeaderPart::none
                    && lane.curveBand.contains (position)
                    && autolane::laneCurveEditable (lane.state))
                {
                    const auto window = currentTimelineWindow();
                    const auto axis = autolane::laneValueAxis (lane.state);
                    const auto bandHit = automationCurveHitAt (lane, master, position);
                    newPoint = bandHit.pointIndex;
                    newShapeCurvePoint = bandHit.shapeHandle;
                    newShapeSelectedPoint = bandHit.shapeSelectedPoint;
                    newShapeSide = bandHit.shapeSide;

                    // P2-1d UX fix: readout of the point / target value under the
                    // cursor (same snapping as the click that would add/move it).
                    // The formatted string/width is reused while (time, value) are
                    // unchanged; only anchor moves repaint the small tooltip rects.
                    if (newPoint >= 0 && newPoint < (int) lane.points.size())
                    {
                        const auto& point = lane.points[(size_t) newPoint];
                        newReadoutHasKey = true;
                        newReadoutTime = point.timeSeconds;
                        newReadoutValue = point.value;
                    }
                    else if (newShapeCurvePoint < 0)
                    {
                        const auto rawTime = autolane::timeForX (position.x, window,
                                                                 trackLaneArea);
                        newReadoutHasKey = true;
                        newReadoutTime = autosnap::snapTime (rawTime, automationSnap, altDown);
                        newReadoutValue = autolane::resolveLaneValue (
                            axis, autolane::valueForY (axis, (float) position.y, lane.curveBand),
                            lane.baseValue, lane.hasBaseValue, altDown, shiftDown,
                            lane.curveBand);
                    }

                    if (newReadoutHasKey)
                    {
                        const bool reuse = automationHoverReadout
                                           && automationHoverMaster == master
                                           && automationHoverReadoutHasKey
                                           && automationHoverReadoutTime == newReadoutTime
                                           && automationHoverReadoutValue == newReadoutValue;

                        if (reuse)
                        {
                            newReadoutText = automationHoverReadoutText;
                            newReadoutWidth = automationHoverReadoutWidth;
                        }
                        else
                        {
                            newReadoutText = tr (
                                TextKey::Auto_PointReadout,
                                { { "time", autolane::formatPointTime (newReadoutTime) },
                                  { "value", formatAutomationReadout (master,
                                                                      newReadoutValue) } });
                            newReadoutWidth = juce::GlyphArrangement::getStringWidthInt (
                                                  brand::uiMedium (10.0f), newReadoutText)
                                              + 12;
                        }

                        newReadout = newReadoutText.isNotEmpty();

                        if (newReadout)
                            newReadoutRect = autolane::tooltipRectInBand (lane.curveBand,
                                                                          position,
                                                                          newReadoutWidth, 16);
                    }
                }
            }
        }

        const bool laneChanged = newActive != automationHoverActive
                                 || newMaster != automationHoverMaster
                                 || newHeader != automationHoverHeader
                                 || newPoint != automationHoverPoint
                                 || newShapeCurvePoint != automationHoverShapeCurvePoint
                                 || newShapeSelectedPoint != automationHoverShapeSelectedPoint
                                 || newShapeSide != automationHoverShapeSide;
        const bool readoutChanged = newReadout != automationHoverReadout
                                    || newReadoutText != automationHoverReadoutText
                                    || newReadoutRect != automationHoverReadoutRect;

        if (! laneChanged && ! readoutChanged)
            return;

        const auto oldLaneRect = automationHoverActive
                                     ? automationLaneForMouse (automationHoverMaster).rect
                                     : juce::Rectangle<int> {};
        const auto oldReadoutRect = automationHoverReadout ? automationHoverReadoutRect
                                                           : juce::Rectangle<int> {};

        automationHoverActive = newActive;
        automationHoverMaster = newMaster;
        automationHoverHeader = newHeader;
        automationHoverPoint = newPoint;
        automationHoverShapeCurvePoint = newShapeCurvePoint;
        automationHoverShapeSelectedPoint = newShapeSelectedPoint;
        automationHoverShapeSide = newShapeSide;
        automationHoverReadout = newReadout;
        automationHoverReadoutText = newReadoutText;
        automationHoverReadoutWidth = newReadoutWidth;
        automationHoverReadoutRect = newReadoutRect;
        automationHoverReadoutHasKey = newReadoutHasKey;
        automationHoverReadoutTime = newReadoutTime;
        automationHoverReadoutValue = newReadoutValue;

        if (laneChanged)
        {
            if (! oldLaneRect.isEmpty())
                repaint (oldLaneRect);

            if (automationHoverActive)
                repaint (automationLaneForMouse (automationHoverMaster).rect);
        }
        else
        {
            if (! oldReadoutRect.isEmpty())
                repaint (oldReadoutRect.expanded (2));

            if (automationHoverReadout && ! automationHoverReadoutRect.isEmpty())
                repaint (automationHoverReadoutRect.expanded (2));
        }
    }

    void MainComponent::syncMixerAutomationLaneState()
    {
        mixerPanel.setAutomationLaneState (selectedTrackIndex, automationLaneOpen,
                                           automationMasterLaneOpen);
    }

    void MainComponent::revealAutomationLaneRow (bool master)
    {
        const auto& rect = master ? masterLaneCache.rect : trackLaneCache.rect;

        if (rect.isEmpty() || trackLaneArea.isEmpty())
            return;

        int offset = laneScrollOffsetY;

        if (rect.getBottom() > trackLaneArea.getBottom())
            offset += rect.getBottom() - trackLaneArea.getBottom();
        else if (rect.getY() < trackLaneArea.getY())
            offset += rect.getY() - trackLaneArea.getY();

        const int clamped = autolane::clampScrollOffset (offset, trackLaneArea,
                                                         automationStackParams());

        if (clamped != laneScrollOffsetY)
        {
            laneScrollOffsetY = clamped;
            updateLaneScrollBar();
            rebuildTrackLaneRects();
        }
    }

    void MainComponent::showAutomationLane (bool master, int selectTrackIndex,
                                            bool refreshCaches)
    {
        closeFxPicker();

        if (master)
            automationMasterLaneOpen = true;
        else
            automationLaneOpen = true;

        clearAutomationSelection();
        cancelAutomationDrag();

        if (! master && selectTrackIndex >= 0)
            selectTrack (selectTrackIndex);   // selects the track and clears the clip selection

        if (refreshCaches)
        {
            automationCacheDirty = true;
            refreshAutomationLaneCaches();
        }

        updateLaneScrollBar();
        rebuildTrackLaneRects();
        revealAutomationLaneRow (master);
        syncMixerAutomationLaneState();
        persistUiState();
        repaint();
    }

    void MainComponent::toggleAutomationLaneForTrack (int trackIndex)
    {
        if (anyExportBusy() || session.getEdit() == nullptr
            || ! juce::isPositiveAndBelow (trackIndex, session.getNumAudioTracks()))
            return;

        if (automationLaneOpen && selectedTrackIndex == trackIndex)
        {
            closeAutomationLane (false);
            return;
        }

        showAutomationLane (false, trackIndex);
    }

    void MainComponent::toggleMasterAutomationLane()
    {
        if (anyExportBusy() || session.getEdit() == nullptr)
            return;

        if (automationMasterLaneOpen)
        {
            closeAutomationLane (true);
            return;
        }

        showAutomationLane (true);
    }

    void MainComponent::closeAutomationLane (bool master)
    {
        if (anyExportBusy())
            return;

        if (master ? ! automationMasterLaneOpen : ! automationLaneOpen)
            return;

        closeFxPicker();

        if (master)
            automationMasterLaneOpen = false;
        else
            automationLaneOpen = false;

        clearAutomationSelection();
        cancelAutomationDrag();

        updateLaneScrollBar();       // clamps the viewport, never jumps the view
        rebuildTrackLaneRects();
        syncMixerAutomationLaneState();
        persistUiState();
        repaint();
    }

    bool MainComponent::automationFxTargetEquals (const pluginparam::Target& a,
                                                  const pluginparam::Target& b) const
    {
        if (a.master != b.master || a.builtin != b.builtin || a.pluginIndex != b.pluginIndex)
            return false;

        if (! a.paramID.equalsIgnoreCase (b.paramID))
            return false;

        return pluginparam::sameIdentity (a, b);
    }

    void MainComponent::setAutomationParameter (bool master, autolane::LaneParam parameter)
    {
        auto& lane = automationLaneForMouse (master);

        if (! autolane::laneParameterEnabled (lane.state))
            return;

        if (parameter == autolane::LaneParam::fx)
        {
            openFxPicker (master);
            return;
        }

        if (master)
            automationMasterParam = parameter;
        else
            automationParam = parameter;

        closeFxPicker();
        cancelAutomationDrag();
        clearAutomationSelection();
        // C2: the hover-readout cache key does not include the lane parameter —
        // invalidate it whenever the lane identity changes.
        automationHoverReadoutHasKey = false;
        persistUiState();
        automationCacheDirty = true;
        refreshAutomationLaneCaches();
        repaint();
    }

    void MainComponent::setAutomationFxTarget (bool master, const pluginparam::Target& target)
    {
        auto scopeTarget = target;
        scopeTarget.master = master;
        scopeTarget.trackIndex = master ? -1 : target.trackIndex;

        const auto serialized = session.serializePluginParameterTarget (scopeTarget);

        if (serialized.isEmpty())
            return;

        if (master)
        {
            automationMasterFxTarget = serialized;
            automationMasterParam = autolane::LaneParam::fx;
            ++automationMasterFxTargetRev;
        }
        else
        {
            automationFxTarget = serialized;
            automationParam = autolane::LaneParam::fx;
            ++automationFxTargetRev;
        }

        // C2: fx target/plugin identity is not part of the hover-readout key.
        automationHoverReadoutHasKey = false;
    }

    void MainComponent::openAutomationLaneForPluginParameter (bool master, int trackIndex,
                                                              const pluginparam::Target& target)
    {
        if (anyExportBusy() || session.getEdit() == nullptr)
            return;

        if (master)
        {
            setAutomationFxTarget (true, target);
            showAutomationLane (true);
            return;
        }

        if (! juce::isPositiveAndBelow (trackIndex, session.getNumAudioTracks()))
            return;

        setAutomationFxTarget (false, target);
        showAutomationLane (false, trackIndex);
    }

    bool MainComponent::isAutomationLaneOpenForPluginParameter (
        const pluginparam::Target& target) const
    {
        if (target.master)
            return automationMasterLaneOpen && ! masterLaneCache.rect.isEmpty()
                   && masterLaneCache.fxActive
                   && automationFxTargetEquals (masterLaneCache.fxTarget, target);

        return automationLaneOpen && ! trackLaneCache.rect.isEmpty()
               && trackLaneCache.fxActive && selectedTrackIndex == target.trackIndex
               && automationFxTargetEquals (trackLaneCache.fxTarget, target);
    }

    void MainComponent::rebuildFxPickerContent (bool master, const pluginparam::Target* selected)
    {
        std::vector<AutomationFxPicker::Group> groups;
        std::vector<juce::String> baseLabels;

        const auto makeRow = [&] (const juce::String& label, const juce::String& name,
                                  const juce::String& paramId,
                                  const pluginparam::Target& target)
        {
            AutomationFxPicker::Row row;
            row.label = name.isNotEmpty() ? name : paramId;
            row.paramId = paramId;
            row.target = target;
            row.selected = selected != nullptr && automationFxTargetEquals (target, *selected);
            return row;
        };

        if (master)
        {
            for (const auto& info : session.getMasterBuiltinPlugins())
            {
                if (! info.enabled)
                    continue;

                const auto params = session.getMasterPluginAutomatableParameters (true,
                                                                                  info.pluginIndex);

                if (params.empty())
                    continue;

                const auto* type = rrs::builtin::find (info.typeId);
                AutomationFxPicker::Group group;
                group.label = type != nullptr ? type->displayName : info.typeId;
                baseLabels.push_back (group.label);

                for (const auto& p : params)
                {
                    pluginparam::Target t;
                    t.master = true;
                    t.trackIndex = -1;
                    t.builtin = true;
                    t.typeId = info.typeId;
                    t.pluginIndex = info.pluginIndex;
                    t.paramID = p.paramID;
                    group.rows.push_back (makeRow (group.label, p.name, p.paramID, t));
                }

                groups.push_back (std::move (group));
            }

            for (const auto& id : session.getMasterPlugins())
            {
                if (! id.enabled || id.missing || id.isInstrument)
                    continue;

                const auto params = session.getMasterPluginAutomatableParameters (false,
                                                                                  id.index);

                if (params.empty())
                    continue;

                AutomationFxPicker::Group group;
                group.label = fxwin::externalLabel (id.vendor, id.name);
                baseLabels.push_back (group.label);

                for (const auto& p : params)
                {
                    pluginparam::Target t;
                    t.master = true;
                    t.trackIndex = -1;
                    t.builtin = false;
                    t.vendor = id.vendor;
                    t.name = id.name;
                    t.pluginIndex = id.index;
                    t.paramID = p.paramID;
                    group.rows.push_back (makeRow (group.label, p.name, p.paramID, t));
                }

                groups.push_back (std::move (group));
            }
        }
        else
        {
            for (const auto& info : session.getTrackBuiltinPlugins (selectedTrackIndex))
            {
                if (! info.enabled)
                    continue;

                const auto params = session.getTrackPluginAutomatableParameters (
                    selectedTrackIndex, true, info.pluginIndex);

                if (params.empty())
                    continue;

                const auto* type = rrs::builtin::find (info.typeId);
                AutomationFxPicker::Group group;
                group.label = type != nullptr ? type->displayName : info.typeId;
                baseLabels.push_back (group.label);

                for (const auto& p : params)
                {
                    pluginparam::Target t;
                    t.master = false;
                    t.trackIndex = selectedTrackIndex;
                    t.builtin = true;
                    t.typeId = info.typeId;
                    t.pluginIndex = info.pluginIndex;
                    t.paramID = p.paramID;
                    group.rows.push_back (makeRow (group.label, p.name, p.paramID, t));
                }

                groups.push_back (std::move (group));
            }

            for (const auto& id : session.getTrackPlugins (selectedTrackIndex))
            {
                if (! id.enabled || id.missing || id.isInstrument)
                    continue;

                const auto params = session.getTrackPluginAutomatableParameters (
                    selectedTrackIndex, false, id.index);

                if (params.empty())
                    continue;

                AutomationFxPicker::Group group;
                group.label = fxwin::externalLabel (id.vendor, id.name);
                baseLabels.push_back (group.label);

                for (const auto& p : params)
                {
                    pluginparam::Target t;
                    t.master = false;
                    t.trackIndex = selectedTrackIndex;
                    t.builtin = false;
                    t.vendor = id.vendor;
                    t.name = id.name;
                    t.pluginIndex = id.index;
                    t.paramID = p.paramID;
                    group.rows.push_back (makeRow (group.label, p.name, p.paramID, t));
                }

                groups.push_back (std::move (group));
            }
        }

        const auto labels = autolane::disambiguatePluginLabels (baseLabels);

        for (size_t i = 0; i < groups.size() && i < labels.size(); ++i)
            groups[i].label = labels[i];

        automationFxPicker.setContent (std::move (groups));
    }

    void MainComponent::layoutFxPicker()
    {
        if (! automationFxPickerOpen)
            return;

        const auto& lane = automationFxPickerMaster ? masterLaneCache : trackLaneCache;
        const auto layout = automationHeaderLayout (lane);
        auto anchor = layout.fxChip;

        if (anchor.isEmpty())
            anchor = lane.rect;

        const int w = juce::jlimit (AutomationFxPicker::minWidth, AutomationFxPicker::maxWidth,
                                    juce::jmin (AutomationFxPicker::preferredWidth,
                                                juce::jmax (AutomationFxPicker::minWidth,
                                                            getWidth() - 8)));
        const int h = automationFxPicker.preferredHeight();
        int x = anchor.getX();
        int y = anchor.getBottom() + 2;

        if (y + h > getHeight() - 4)
            y = anchor.getY() - h - 2;

        x = juce::jlimit (4, juce::jmax (4, getWidth() - w - 4), x);
        y = juce::jlimit (4, juce::jmax (4, getHeight() - h - 4), y);
        automationFxPicker.setBounds (x, y, w, h);
    }

    void MainComponent::openFxPicker (bool master)
    {
        if (anyExportBusy() || session.getEdit() == nullptr)
            return;

        auto& lane = automationLaneForMouse (master);

        if (lane.rect.isEmpty() || ! autolane::laneParameterEnabled (lane.state))
            return;

        if (automationFxPickerOpen && automationFxPickerMaster == master)
        {
            closeFxPicker();
            return;
        }

        // P2-2d: the pair lane has no FX chip / no plugin picker.
        if (! master && lane.state.isPair)
            return;

        automationFxPickerMaster = master;
        const pluginparam::Target* selected = lane.fxActive ? &lane.fxTarget : nullptr;
        pluginparam::Target savedTarget;

        if (selected == nullptr)
        {
            const auto& raw = master ? automationMasterFxTarget : automationFxTarget;

            if (raw.isNotEmpty()
                && session.resolvePersistedPluginParameterTarget (master,
                                                                  master ? -1 : selectedTrackIndex,
                                                                  raw, savedTarget))
                selected = &savedTarget;
        }

        rebuildFxPickerContent (master, selected);
        automationFxPickerOpen = true;
        automationFxPicker.setVisible (true);
        layoutFxPicker();
        automationFxPicker.toFront (false);
        automationFxPicker.grabKeyboardFocus();
        repaint();
    }

    void MainComponent::closeFxPicker()
    {
        if (! automationFxPickerOpen && ! automationFxPicker.isVisible())
            return;

        automationFxPickerOpen = false;
        automationFxPicker.setVisible (false);
        repaint();
    }

    void MainComponent::chooseFxPickerTarget (const pluginparam::Target& target)
    {
        const bool master = automationFxPickerMaster;
        setAutomationFxTarget (master, target);
        showAutomationLane (master, -1, /*refreshCaches*/ true);
    }

    juce::String MainComponent::formatAutomationReadout (bool master, float value)
    {
        const auto& lane = automationLaneForMouse (master);

        if (! lane.fxActive)
            return autolane::formatPointValue (lane.state.parameter, value);

        const int quantised = pluginparam::quantiseNormalised (value);
        const int rev = master ? automationMasterFxTargetRev : automationFxTargetRev;

        if (automationReadoutCache.master == master
            && automationReadoutCache.sessionSerial == session.getSessionSerial()
            && automationReadoutCache.pointCount == (int) lane.points.size()
            && automationReadoutCache.targetRev == rev
            && automationReadoutCache.valueQuantised == quantised
            && automationFxTargetEquals (automationReadoutCache.target, lane.fxTarget))
            return automationReadoutCache.text;

        auto text = session.formatPluginParameterValue (lane.fxTarget, value);
        automationReadoutCache.master = master;
        automationReadoutCache.sessionSerial = session.getSessionSerial();
        automationReadoutCache.pointCount = (int) lane.points.size();
        automationReadoutCache.targetRev = rev;
        automationReadoutCache.target = lane.fxTarget;
        automationReadoutCache.valueQuantised = quantised;
        automationReadoutCache.text = text;
        return text;
    }

    void MainComponent::setAutomationSnapGrid (autosnap::Grid grid)
    {
        automationSnap = grid;
        persistUiState();
        repaint();
    }

    void MainComponent::showAutomationModeMenu (bool master)
    {
        auto& lane = automationLaneForMouse (master);

        if (! autolane::laneModeEnabled (lane.state))
            return;

        juce::PopupMenu menu;
        const auto current = (int) lane.state.mode;
        const autolane::HeaderLayout layout = automationHeaderLayout (lane);

        for (int i = 0; i < 4; ++i)
        {
            const auto mode = (Session::AutomationMode) i;
            menu.addItem (i + 1, tr (autolane::modeTextKey (mode)), true, i == current);
        }

        const auto anchor = layout.modeCombo.isEmpty()
                                ? lane.rect
                                : localAreaToGlobal (layout.modeCombo);
        juce::Component::SafePointer<MainComponent> safe (this);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (anchor),
                            [safe, master] (int result)
                            {
                                auto* self = safe.getComponent();

                                if (self == nullptr || result < 1 || result > 4)
                                    return;

                                auto& targetLane = self->automationLaneForMouse (master);

                                if (targetLane.rect.isEmpty()
                                    || ! autolane::laneModeEnabled (targetLane.state))
                                    return;

                                const auto mode = (Session::AutomationMode) (result - 1);
                                juce::String error;
                                const bool ok = master
                                                    ? self->session.setMasterAutomationMode (
                                                          mode, error)
                                                    : self->session.setAutomationMode (
                                                          targetLane.state.trackIndex, mode,
                                                          error);

                                if (! ok)
                                {
                                    self->showStatus (error, true);
                                    return;
                                }

                                self->showStatus (tr (TextKey::Auto_ModeStatus,
                                                      { { "mode",
                                                          tr (autolane::modeTextKey (mode)) } }));
                                self->automationCacheDirty = true;
                                self->refreshAutomationLaneCaches();
                                self->syncMixerAutomationLaneState();
                                self->refreshEditButtons();
                                self->repaint();
                            });
    }

    void MainComponent::showAutomationSnapMenu()
    {
        juce::PopupMenu menu;
        const auto current = (int) automationSnap;

        for (int i = 0; i < 4; ++i)
        {
            const auto grid = (autosnap::Grid) i;
            menu.addItem (i + 1, tr (autolane::snapTextKey (grid)), true, i == current);
        }

        juce::Rectangle<int> anchor = localAreaToGlobal (
            getLocalBounds().withSizeKeepingCentre (1, 1));

        if (! trackLaneCache.rect.isEmpty())
            anchor = localAreaToGlobal (automationHeaderLayout (trackLaneCache).snapCombo);
        else if (! masterLaneCache.rect.isEmpty())
            anchor = localAreaToGlobal (automationHeaderLayout (masterLaneCache).snapCombo);

        juce::Component::SafePointer<MainComponent> safe (this);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (anchor),
                            [safe] (int result)
                            {
                                auto* self = safe.getComponent();

                                if (self == nullptr || result < 1 || result > 4)
                                    return;

                                self->setAutomationSnapGrid ((autosnap::Grid) (result - 1));
                            });
    }

    void MainComponent::showAutomationContextMenu (bool master, juce::Point<int> position,
                                                   int pointIndex, double clickTimeSeconds,
                                                   float clickValue)
    {
        auto& lane = automationLaneForMouse (master);

        if (lane.rect.isEmpty())
            return;

        const bool editable = autolane::laneCurveEditable (lane.state);
        const bool hasPoints = ! lane.points.empty();
        const bool hasRightNeighbour = pointIndex >= 0
                                       && pointIndex + 1 < (int) lane.points.size();
        const bool canAddHere = editable && pointIndex < 0;
        const bool canClear = editable && hasPoints;

        juce::PopupMenu menu;

        if (pointIndex < 0)
        {
            menu.addItem (1, tr (TextKey::Auto_AddPointHere), canAddHere);
            menu.addSeparator();
            menu.addItem (4, tr (TextKey::Auto_ClearCurve), canClear);
        }
        else
        {
            menu.addItem (2, tr (TextKey::Auto_DeletePoint), editable);
            menu.addItem (3, tr (TextKey::Auto_LinearShape), editable && hasRightNeighbour);
            menu.addSeparator();
            menu.addItem (4, tr (TextKey::Auto_ClearCurve), canClear);
        }

        const auto anchor = localAreaToGlobal (juce::Rectangle<int> (position.x, position.y, 1, 1));
        juce::Component::SafePointer<MainComponent> safe (this);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (anchor),
                            [safe, master, pointIndex, clickTimeSeconds, clickValue] (int result)
                            {
                                auto* self = safe.getComponent();

                                if (self == nullptr || result == 0)
                                    return;

                                auto& targetLane = self->automationLaneForMouse (master);

                                if (targetLane.rect.isEmpty())
                                    return;

                                if (result == 1)
                                {
                                    self->addAutomationPointAt (master, clickTimeSeconds,
                                                                clickValue);
                                }
                                else if (result == 2)
                                {
                                    if (! autolane::laneCurveEditable (targetLane.state))
                                        return;

                                    if (pointIndex < 0
                                        || pointIndex >= (int) targetLane.points.size())
                                        return;

                                    const auto target = self->automationTargetFor (targetLane);
                                    juce::String error;

                                    if (self->session.deleteAutomationPoint (target, pointIndex,
                                                                             error, true))
                                    {
                                        if (self->automationSelectionLane
                                                == (master ? AutomationSelectionLane::master
                                                           : AutomationSelectionLane::track)
                                            && self->automationSelectedPoint == pointIndex)
                                            self->clearAutomationSelection();

                                        self->showStatus (tr (TextKey::Auto_PointDeleted));
                                        self->automationCacheDirty = true;
                                        self->refreshAutomationLaneCaches();
                                        self->refreshEditButtons();
                                        self->repaint();
                                    }
                                    else
                                    {
                                        self->showStatus (error, true);
                                    }
                                }
                                else if (result == 3)
                                {
                                    self->setAutomationPointCurveLinear (master, pointIndex);
                                }
                                else if (result == 4)
                                {
                                    self->clearAutomationCurveFor (master);
                                }
                            });
    }

    autolane::HeaderMetrics MainComponent::automationHeaderMetrics (
        const AutomationLaneCache& lane) const
    {
        autolane::HeaderMetrics metrics;
        const auto font = brand::uiMedium (11.0f);
        const auto chipWidth = [&font] (TextKey key)
        {
            return juce::GlyphArrangement::getStringWidthInt (font, tr (key))
                   + 2 * autolane::chipPaddingX;
        };

        metrics.paramCount = 2;
        metrics.paramChipWidth[0] = chipWidth (autolane::paramChipTextKey (
            lane.state.isMaster, lane.state.isPair, Session::AutomationParameter::Volume));
        metrics.paramChipWidth[1] = chipWidth (autolane::paramChipTextKey (
            lane.state.isMaster, lane.state.isPair, Session::AutomationParameter::Pan));

        // P2-2d: `FX v` chip on track/master lanes only (never the pair lane).
        if (autolane::laneSupportsPluginParameter (lane.state.isMaster, lane.state.isPair))
        {
            const auto textW = juce::GlyphArrangement::getStringWidthInt (
                font, tr (TextKey::Auto_ParamFx));
            metrics.fxChipWidth = textW + 2 * autolane::chipPaddingX
                                  + autolane::fxChipChevronWidth;
            metrics.fxChipMinWidth = textW + 8;
        }

        return metrics;
    }

    autolane::HeaderLayout MainComponent::automationHeaderLayout (
        const AutomationLaneCache& lane) const
    {
        return autolane::layoutHeader (lane.rect, lane.headerMetrics);
    }

    bool MainComponent::automationLaneHitTest (juce::Point<int> p, bool& master) const
    {
        if (! trackLaneArea.contains (p))
            return false;

        if (! trackLaneCache.rect.isEmpty() && trackLaneCache.rect.contains (p))
        {
            master = false;
            return true;
        }

        if (! masterLaneCache.rect.isEmpty() && masterLaneCache.rect.contains (p))
        {
            master = true;
            return true;
        }

        return false;
    }

    int MainComponent::automationSelectedPointForLane (bool master) const noexcept
    {
        if (automationSelectionLane
            != (master ? AutomationSelectionLane::master : AutomationSelectionLane::track))
            return -1;

        return automationSelectedPoint;
    }

    autolane::CurveBandHit MainComponent::automationCurveHitAt (const AutomationLaneCache& lane,
                                                                bool master,
                                                                juce::Point<int> position) const
    {
        return autolane::hitTestCurveBand (lane.points, autolane::laneValueAxis (lane.state),
                                           automationSelectedPointForLane (master), position,
                                           currentTimelineWindow(), trackLaneArea,
                                           lane.curveBand);
    }

    void MainComponent::showAutomationRecordingLockStatus()
    {
        const auto now = juce::Time::currentTimeMillis();

        if (now - lastAutomationRecordingLockMs < 2000)
            return;

        lastAutomationRecordingLockMs = now;
        showStatus (tr (TextKey::Auto_RecordingLock));
    }

    void MainComponent::cancelAutomationDrag()
    {
        if (automationDragKind == AutomationDragKind::none)
            return;

        automationDragKind = AutomationDragKind::none;
        automationDragMoved = false;
        automationDragPoint = -1;
        automationDragHandleSide = autolane::ShapeHandleSide::outgoing;
        repaint();
    }

    void MainComponent::handleAutomationLaneMouseDown (bool master, const juce::MouseEvent& e)
    {
        auto& lane = automationLaneForMouse (master);

        if (lane.rect.isEmpty())
            return;

        const auto position = e.getPosition();

        // Clicking a lane never leaves a clip selected (UX §2.5): Delete then deletes
        // the selected POINT, not the clip. The lane's track is already the selected
        // track; calling selectTrack() for it would clear the point selection and
        // cancel the handle drag (owner bug: hover worked, grabbing the Bézier
        // handle did nothing). Only a real track change goes through selectTrack().
        if (! master)
        {
            if (selectedTrackIndex != lane.state.trackIndex)
                selectTrack (lane.state.trackIndex);
            else
            {
                selectedClipIndex = -1;
                refreshEditButtons();   // Split/Delete enablement follows the clip selection
            }
        }
        else
        {
            selectedClipIndex = -1;
            refreshEditButtons();
        }

        // P2-1d fix (owner bug: the Bézier handle hovered but could not be
        // grabbed): the selection is tested BEFORE any click clears it — a
        // mouse-down on the handle used to clear the selection first, so
        // `shapeHit` was always false and the drag never started.
        const auto layout = automationHeaderLayout (lane);
        const auto part = autolane::headerPartAt (layout, position);

        if (part != autolane::HeaderPart::none)
        {
            clearAutomationSelection();
            if (part == autolane::HeaderPart::close)
            {
                if (autolane::laneCloseEnabled (lane.state))
                    closeAutomationLane (master);

                return;
            }

            if (part == autolane::HeaderPart::fxChip)
            {
                if (autolane::laneParameterEnabled (lane.state)
                    && autolane::laneSupportsPluginParameter (lane.state.isMaster,
                                                              lane.state.isPair))
                    openFxPicker (master);

                return;
            }

            if (part == autolane::HeaderPart::param0 || part == autolane::HeaderPart::param1)
            {
                if (! autolane::laneParameterEnabled (lane.state))
                    return;

                setAutomationParameter (
                    master, part == autolane::HeaderPart::param0
                                ? autolane::LaneParam::volume
                                : autolane::LaneParam::pan);
                return;
            }

            if (part == autolane::HeaderPart::mode)
            {
                if (autolane::laneModeEnabled (lane.state))
                    showAutomationModeMenu (master);

                return;
            }

            if (part == autolane::HeaderPart::snap)
            {
                if (autolane::laneSnapEnabled (lane.state))
                    showAutomationSnapMenu();

                return;
            }

            return;   // gutter / inert header background
        }

        if (! lane.curveBand.contains (position))
            return;

        const auto window = currentTimelineWindow();
        const auto axis = autolane::laneValueAxis (lane.state);
        // Priority: point -> Bézier handle -> empty band (shared with hover).
        const auto bandHit = automationCurveHitAt (lane, master, position);
        const int hitIndex = bandHit.pointIndex;
        const bool shapeHit = bandHit.shapeHandle >= 0;

        if (e.mods.isPopupMenu())
        {
            if (hitIndex >= 0)
            {
                automationSelectionLane = master ? AutomationSelectionLane::master
                                                 : AutomationSelectionLane::track;
                automationSelectedPoint = hitIndex;
            }
            else if (! shapeHit)
            {
                clearAutomationSelection();
            }

            showAutomationContextMenu (master, position, hitIndex,
                                       autolane::timeForX (position.x, window, trackLaneArea),
                                       autolane::valueForY (axis, (float) position.y,
                                                            lane.curveBand));
            repaint (lane.rect);
            return;
        }

        if (! autolane::laneCurveEditable (lane.state))
        {
            if (lane.state.recording || lane.state.writeActive)
                showAutomationRecordingLockStatus();

            return;
        }

        // C3: reuse the single hit-test above (popup and drag decision share one
        // `CurveBandHit` per click).
        const auto action = autolane::decideCurveBandMouseDown (bandHit);

        if (action.action == autolane::CurveBandMouseDownAction::dragPoint)
        {
            // Selection happens on press; a drag moves the point, a plain click
            // leaves it selected (no undo for a click without movement).
            const int pointIndex = action.pointIndex;
            automationSelectionLane = master ? AutomationSelectionLane::master
                                             : AutomationSelectionLane::track;
            automationSelectedPoint = pointIndex;
            automationStatusBeforeDrag = statusMessage;
            automationStatusErrorBeforeDrag = statusIsError;
            automationDragKind = AutomationDragKind::point;
            automationDragMaster = master;
            automationDragPoint = pointIndex;
            automationDragMoved = false;
            automationDragStart = position;
            automationDragStartTime = lane.points[(size_t) pointIndex].timeSeconds;
            automationDragStartValue = lane.points[(size_t) pointIndex].value;
            automationDragPreviewTime = automationDragStartTime;
            automationDragPreviewValue = automationDragStartValue;
            repaint (lane.rect);
            return;
        }

        if (action.action == autolane::CurveBandMouseDownAction::dragHandle)
        {
            // action.pointIndex is the point whose `curve` the handle edits (the
            // segment's left point): the selected point's out-handle edits itself,
            // its in-handle edits the previous point.
            const int curveOwner = action.pointIndex;
            if (curveOwner < 0 || curveOwner >= (int) lane.points.size())
            {
                cancelAutomationDrag();
                return;
            }
            automationDragKind = AutomationDragKind::shape;
            automationDragMaster = master;
            automationDragPoint = curveOwner;
            automationDragHandleSide = action.handleSide;
            automationDragMoved = false;
            automationDragStart = position;
            automationDragStartCurve = lane.points[(size_t) curveOwner].curve;
            automationDragPreviewCurve = automationDragStartCurve;
            repaint (lane.rect);
            return;
        }

        clearAutomationSelection();
        repaint (lane.rect);   // empty band click: clear the selection
    }

    void MainComponent::handleAutomationLaneMouseDrag (const juce::MouseEvent& e)
    {
        if (automationDragKind == AutomationDragKind::none)
            return;

        auto& lane = automationLaneForMouse (automationDragMaster);

        if (lane.rect.isEmpty() || automationDragPoint < 0
            || automationDragPoint >= (int) lane.points.size())
        {
            cancelAutomationDrag();
            return;
        }

        const auto window = currentTimelineWindow();
        const auto axis = autolane::laneValueAxis (lane.state);

        if (automationDragKind == AutomationDragKind::point)
        {
            if (! automationDragMoved)
            {
                const auto dx = std::abs (e.getPosition().x - automationDragStart.x);
                const auto dy = std::abs (e.getPosition().y - automationDragStart.y);

                if (dx + dy <= 3)
                    return;     // click jitter, still a plain selection click

                automationDragMoved = true;
            }

            const double maxTime = session.getEdit() != nullptr
                                       ? session.getEdit()->getLength().inSeconds()
                                       : session.getTimelineLengthSeconds();
            const double minGap = autolane::minGapSeconds (window, trackLaneArea);
            double time = autolane::timeForX (e.getPosition().x, window, trackLaneArea);
            time = autosnap::snapTime (time, automationSnap, e.mods.isAltDown());

            // A purely horizontal drag (same y as the press) keeps the point's
            // EXACT value — snapping/magnet only applies when y really changed
            // (an off-grid point must not jump on a time-only move).
            float value = automationDragStartValue;

            if (e.getPosition().y != automationDragStart.y)
            {
                value = autolane::valueForY (axis, (float) e.getPosition().y,
                                             lane.curveBand);

                // Shift = fine value: 0.1 of the pointer travel + 0.1 dB grid (the
                // spacing of pixels is ~1.2 dB, so this is the fine control). The
                // value then snaps to the grid / base-level magnet (Alt bypasses).
                if (e.mods.isShiftDown())
                    value = automationDragStartValue
                            + (value - automationDragStartValue) * 0.1f;

                value = autolane::resolveLaneValue (axis, value, lane.baseValue,
                                                    lane.hasBaseValue, e.mods.isAltDown(),
                                                    e.mods.isShiftDown(), lane.curveBand);
            }

            std::vector<Session::AutomationPoint> preview = lane.points;

            if (! autolane::movePoint (axis, preview, automationDragPoint, time,
                                       value, maxTime, minGap))
                return;

            automationDragPreviewTime = preview[(size_t) automationDragPoint].timeSeconds;
            automationDragPreviewValue = preview[(size_t) automationDragPoint].value;

            showStatus (tr (TextKey::Auto_PointReadout,
                            { { "time", autolane::formatPointTime (automationDragPreviewTime) },
                              { "value", formatAutomationReadout (
                                             automationDragMaster,
                                             automationDragPreviewValue) } }),
                        false);
            repaint (lane.rect);
        }
        else if (automationDragKind == AutomationDragKind::shape)
        {
            const double dragUp = (double) automationDragStart.y - (double) e.getPosition().y;
            // C8: pure mapping (in => curve owner + 1, out => owner), unit-tested.
            const int selectedPoint = autolane::shapeHandleDragSelectedPoint (
                automationDragPoint, automationDragHandleSide);
            const float curve = autolane::curveForShapeHandleDrag (
                axis, lane.points, selectedPoint, automationDragHandleSide,
                automationDragStartCurve, dragUp, lane.curveBand);

            if (std::abs (curve - automationDragPreviewCurve) > 1.0e-7f)
            {
                automationDragPreviewCurve = curve;
                automationDragMoved = true;
                repaint (lane.rect);
            }
        }
    }

    bool MainComponent::commitAutomationPointMove()
    {
        auto& lane = automationLaneForMouse (automationDragMaster);
        const auto target = automationTargetFor (lane);
        juce::String error;

        if (session.moveAutomationPoint (target, automationDragPoint, automationDragPreviewTime,
                                         automationDragPreviewValue, error))
        {
            automationCacheDirty = true;
            refreshAutomationLaneCaches();
            refreshEditButtons();
            repaint();
            return true;
        }

        showStatus (error, true);
        return false;
    }

    bool MainComponent::commitAutomationShapeDrag()
    {
        auto& lane = automationLaneForMouse (automationDragMaster);
        const auto target = automationTargetFor (lane);
        juce::String error;

        if (session.setAutomationPointCurve (target, automationDragPoint,
                                             automationDragPreviewCurve, error))
        {
            automationCacheDirty = true;
            refreshAutomationLaneCaches();
            refreshEditButtons();
            repaint();
            return true;
        }

        showStatus (error, true);
        return false;
    }

    void MainComponent::handleAutomationLaneMouseUp()
    {
        if (automationDragKind == AutomationDragKind::none)
            return;

        const auto kind = automationDragKind;
        bool moved = automationDragMoved;
        automationDragKind = AutomationDragKind::none;
        automationDragMoved = false;

        if (moved && kind == AutomationDragKind::point)
            moved = std::abs (automationDragPreviewTime - automationDragStartTime) > 1.0e-9
                    || std::abs (automationDragPreviewValue - automationDragStartValue) > 1.0e-6f;
        else if (moved && kind == AutomationDragKind::shape)
            moved = std::abs (automationDragPreviewCurve - automationDragStartCurve) > 1.0e-6f;

        if (moved)
        {
            if (kind == AutomationDragKind::point)
            {
                if (commitAutomationPointMove())
                    // M-7: the drag readout is not sticky — restore the status line.
                    showStatus (automationStatusBeforeDrag, automationStatusErrorBeforeDrag);
            }
            else if (kind == AutomationDragKind::shape)
            {
                commitAutomationShapeDrag();
            }
        }

        automationDragPoint = -1;
        automationDragHandleSide = autolane::ShapeHandleSide::outgoing;
        repaint();
    }

    void MainComponent::handleAutomationLaneDoubleClick (const juce::MouseEvent& e)
    {
        bool master = false;

        if (! automationLaneHitTest (e.getPosition(), master))
            return;

        auto& lane = automationLaneForMouse (master);

        if (lane.rect.isEmpty())
            return;

        const auto window = currentTimelineWindow();
        const auto position = e.getPosition();

        if (autolane::headerPartAt (automationHeaderLayout (lane), position)
            != autolane::HeaderPart::none)
            return;

        if (! lane.curveBand.contains (position))
            return;

        if (! autolane::laneCurveEditable (lane.state))
        {
            if (lane.state.recording || lane.state.writeActive)
                showAutomationRecordingLockStatus();

            return;
        }

        const auto axis = autolane::laneValueAxis (lane.state);
        const auto bandHit = automationCurveHitAt (lane, master, position);

        // Double-click on the shape handle = linear segment (curve 0; already 0 is a
        // no-op without an undo step, UX §3.4). Same shared hit-test as hover and
        // mouse-down (point wins over the handle).
        if (bandHit.shapeHandle >= 0)
        {
            setAutomationPointCurveLinear (master, bandHit.shapeHandle);
            return;
        }

        if (bandHit.pointIndex >= 0)
            return;     // double-click on a point is not an add gesture

        addAutomationPointAt (master, autolane::timeForX (position.x, window, trackLaneArea),
                              autolane::valueForY (axis, (float) position.y,
                                                   lane.curveBand),
                              e.mods.isAltDown(), e.mods.isShiftDown());
    }

    void MainComponent::addAutomationPointAt (bool master, double rawTimeSeconds, float value,
                                              bool snapBypass, bool fine)
    {
        auto& lane = automationLaneForMouse (master);

        if (lane.rect.isEmpty())
            return;

        if (! autolane::laneCurveEditable (lane.state))
        {
            if (lane.state.recording || lane.state.writeActive)
                showAutomationRecordingLockStatus();

            return;
        }

        const auto window = currentTimelineWindow();
        const double maxTime = session.getEdit() != nullptr
                                   ? session.getEdit()->getLength().inSeconds()
                                   : session.getTimelineLengthSeconds();
        const double minGap = autolane::minGapSeconds (window, trackLaneArea);
        double time = autosnap::snapTime (rawTimeSeconds, automationSnap, snapBypass);
        time = juce::jlimit (0.0, juce::jmax (0.0, maxTime), time);

        const auto axis = autolane::laneValueAxis (lane.state);
        const auto snappedValue = autolane::resolveLaneValue (axis, value, lane.baseValue,
                                                              lane.hasBaseValue, snapBypass,
                                                              fine, lane.curveBand);

        std::vector<Session::AutomationPoint> preview = lane.points;
        const auto result = autolane::addPoint (axis, preview, time, snappedValue, maxTime,
                                                minGap);

        if (! result.added)
        {
            // An existing point sits within minGap: select it, add nothing.
            automationSelectionLane = master ? AutomationSelectionLane::master
                                             : AutomationSelectionLane::track;
            automationSelectedPoint = result.index;
            repaint (lane.rect);
            return;
        }

        const auto target = automationTargetFor (lane);
        const auto point = preview[(size_t) result.index];
        juce::String error;
        int newIndex = -1;

        if (! session.addAutomationPoint (target, point.timeSeconds, point.value, 0.0f,
                                          newIndex, error))
        {
            showStatus (error, true);
            return;
        }

        automationSelectionLane = master ? AutomationSelectionLane::master
                                         : AutomationSelectionLane::track;
        automationSelectedPoint = newIndex;
        showStatus (tr (TextKey::Auto_PointAdded));
        automationCacheDirty = true;
        refreshAutomationLaneCaches();
        refreshEditButtons();
        repaint();
    }

    void MainComponent::clearAutomationCurveFor (bool master)
    {
        auto& lane = automationLaneForMouse (master);

        if (lane.rect.isEmpty() || lane.points.empty())
            return;

        if (! autolane::laneCurveEditable (lane.state))
        {
            if (lane.state.recording || lane.state.writeActive)
                showAutomationRecordingLockStatus();

            return;
        }

        const auto target = automationTargetFor (lane);
        juce::String error;

        if (session.clearAutomationCurve (target, error, true))
        {
            clearAutomationSelection();
            showStatus (tr (TextKey::Auto_CurveCleared));
            automationCacheDirty = true;
            refreshAutomationLaneCaches();
            refreshEditButtons();
            repaint();
        }
        else
        {
            showStatus (error, true);
        }
    }

    void MainComponent::setAutomationPointCurveLinear (bool master, int pointIndex)
    {
        auto& lane = automationLaneForMouse (master);

        if (lane.rect.isEmpty() || pointIndex < 0
            || pointIndex + 1 >= (int) lane.points.size())
            return;

        if (! autolane::laneCurveEditable (lane.state))
        {
            if (lane.state.recording || lane.state.writeActive)
                showAutomationRecordingLockStatus();

            return;
        }

        if (std::abs (lane.points[(size_t) pointIndex].curve) <= 1.0e-7f)
            return;     // already linear: no-op without a transaction

        const auto target = automationTargetFor (lane);
        juce::String error;

        if (session.setAutomationPointCurve (target, pointIndex, 0.0f, error, true))
        {
            automationCacheDirty = true;
            refreshAutomationLaneCaches();
            refreshEditButtons();
            repaint();
        }
        else
        {
            showStatus (error, true);
        }
    }

    bool MainComponent::deleteSelectedAutomationPoint()
    {
        if (automationSelectionLane == AutomationSelectionLane::none
            || automationSelectedPoint < 0)
            return false;

        const bool master = automationSelectionLane == AutomationSelectionLane::master;
        auto& lane = automationLaneForMouse (master);

        if (lane.rect.isEmpty())
        {
            clearAutomationSelection();
            return false;
        }

        if (! autolane::laneCurveEditable (lane.state))
        {
            if (lane.state.recording || lane.state.writeActive)
                showAutomationRecordingLockStatus();

            return true;   // consumed: never falls through to "delete clip"
        }

        if (automationSelectedPoint >= (int) lane.points.size())
        {
            clearAutomationSelection();
            return false;
        }

        const int index = automationSelectedPoint;
        const auto target = automationTargetFor (lane);
        juce::String error;

        if (session.deleteAutomationPoint (target, index, error, true))
        {
            clearAutomationSelection();
            showStatus (tr (TextKey::Auto_PointDeleted));
            automationCacheDirty = true;
            refreshAutomationLaneCaches();
            refreshEditButtons();
            repaint();
            return true;
        }

        showStatus (error, true);
        return true;
    }

    void MainComponent::noteUserTimelineViewChange()
    {
        timelineViewUserEdited = true;

        // A manual view change also RELEASES the clip-drag window pin. A move-drag
        // freezes the window (`dragWindowFrozen`) so it can pan without re-fitting;
        // it is released on mouse-up too, but a zoom/pan the operator makes must
        // never be fought by `panToKeepVisible()` even if a drag ended abnormally
        // (a lost mouse-up still left the arrangement pinned to the clip's end and
        // made Shift+wheel look dead — owner report 2026-12-12).
        dragWindowFrozen = false;
        dragWindowSpan = 0.0;

        // OUTSIDE a take the operator is now looking where they chose, so the explicit
        // follow flag goes OFF (otherwise `followPlayhead` drags the window back to the
        // head every frame and a zoom-in looks like it "does nothing" — owner report
        // 2026-12-12). `F` turns it back on. During a take this is a no-op: the
        // fingerprint tracker follows the head regardless of the flag (the take must not
        // stop panning just because the engineer zoomed).
        if (! session.isRecording() && timelineView.followPlayhead)
        {
            timelineView.followPlayhead = false;
            showStatus (tr (TextKey::Main_TimelineFollowOffF));
        }

        // Persist ONCE per discrete action: this is the single place every manual view
        // action goes through, so callers must NOT persist again (the old pairs did a
        // second full settings write on every zoom/fit — review M3). D7: the write is
        // DEBOUNCED — a wheel gesture is dozens of events and used to do a synchronous
        // settings save per event (the zoom stuttered).
        persistTimelineViewSoon();
    }

    void MainComponent::refreshMarkerCache()
    {
        // Two independent reasons to rebuild, never a frame: a different SESSION
        // (open/close, `sessionSerial`) and a MARKER EDIT (`markerRevision` —
        // authoring, undo/redo). Keying on the revision alone would show the previous
        // session's markers after an open, and keying on the serial alone is what used
        // to make a marker edit look like a new session (and reset the warning
        // bookkeeping) — so both are keyed.
        const auto serial = session.getSessionSerial();
        const auto revision = session.getMarkerRevision();

        if (serial == markerCacheSerial && revision == markerCacheRevision)
            return;

        markerCacheSerial = serial;
        markerCacheRevision = revision;
        markerSpans.clear();

        for (auto& marker : session.getMarkers())
            markerSpans.push_back ({ marker.startSeconds, marker.endSeconds,
                                     marker.isRegion, marker.name, marker.markerId });

        // The ruler keeps its own copy so its paint path does no session I/O (and no
        // per-frame allocation). Pushed only when the session or the marker set changes.
        timeline.setMarkers (markerSpans);
    }

    void MainComponent::refreshTimelineWindow()
    {
        const auto length = session.getTimelineLengthSeconds();

        // R3 (owner): the span is a USER setting. Growing the session (recording,
        // a clip dragged past the end, a new clip on the right) must NEVER re-fit
        // it — that re-fit is what visibly squeezed every clip while recording.
        // Fit-all only runs on an explicit command or on the first project open.
        if (! timelineViewInitialised)
        {
            timelineView = timeline_view::fitAll (length, true);
            timelineViewInitialised = true;
        }

        timelineView = timeline_view::clamp (timelineView, length);

        // A zoom/pan the OPERATOR made reproduces exactly the view they asked for: on
        // that frame the follow must not shift it, and the tracker below must not drag
        // it back (it adopts it and keeps panning). Consumed once per event.
        const bool userEditedView = timelineViewUserEdited;
        timelineViewUserEdited = false;

        // E8-4.1: follow is AUTO-SCROLL for a rolling transport. A stopped seek / a
        // drag of the playhead with the transport stopped leaves the view where the
        // operator put it; the take tracker below keeps its own continuous pan.
        if (! userEditedView)
            timelineView = timeline_view::followPlayheadIfRolling (
                timelineView, session.isPlaying(), session.isRecording(),
                session.getPositionSeconds(), length);

        // JIT (owner: "waves tremble / the content squeezes while recording"): the
        // span is a USER setting (R3), and growing the session while a take rolls
        // must not re-fit it. Freeze the user's current window for the whole take —
        // the tracker only advances in WHOLE PAGES and releases on stop. This is the
        // path that actually draws the recorded take (paint() calls this every
        // frame), so the freeze is applied to what is on screen.
        const auto take = session.getActiveTakeView();

        timelineWindow = timelineWindowTracker.updateWithWindow (
            session.isRecording(), take.active, take.id,
            take.startSeconds, take.endSeconds,
            { timelineView.originSeconds, timelineView.spanSeconds },
            userEditedView);

        // D3 (owner): the tracker panned the window with the take, but `timelineView`
        // stayed where the operator left it — on release the arrangement snapped back
        // to the pre-take view. Adopt the tracker's last window as the user's view for
        // the release frame and onwards (persisted like any other view change).
        if (timelineWindowTracker.justReleased())
        {
            timelineView.originSeconds = timelineWindow.originSeconds;
            timelineView.spanSeconds = timelineWindow.spanSeconds;
            timelineView = timeline_view::clamp (timelineView, length);
            timelineWindow = { timelineView.originSeconds, timelineView.spanSeconds };
            timelineViewInitialised = true;
            persistTimelineViewSoon();
        }

        static const bool guiDebug =
            juce::SystemStats::getEnvironmentVariable ("RRS_DEBUG_GUI", "0") == "1";
        static double lastTimelineLogMs = 0.0;

        if (guiDebug && (session.isRecording() || timelineWindowTracker.isFrozen()))
        {
            const auto nowMs = juce::Time::getMillisecondCounterHiRes();

            if (nowMs - lastTimelineLogMs >= 1000.0)
            {
                lastTimelineLogMs = nowMs;
                std::cerr << "[dbg] timeline: span=" << timelineWindow.spanSeconds
                          << " origin=" << timelineWindow.originSeconds
                          << " displayLength=" << length
                          << " frozen=" << (timelineWindowTracker.isFrozen() ? 1 : 0)
                          << " take=[" << take.startSeconds << "," << take.endSeconds << "]"
                          << std::endl;
            }
        }

        if (dragWindowFrozen && dragWindowSpan > 0.0)
        {
            const auto margin = juce::jmax (0.5, dragWindowSpan * 0.02);
            timelineWindow = timeline_view::panToKeepVisible (timelineWindow, dragWindowSpan,
                                                              dragPreviewEnd, margin);
        }

        // The ruler's `[-][Fit][+]` / snap chip mirror the same view state.
        pushTimelineControls();
    }

    juce::Rectangle<int> MainComponent::clipRectFor (int trackIndex, const Session::ClipInfo& info) const
    {
        if (trackIndex < 0 || trackIndex >= (int) trackLaneRects.size())
            return {};

        // Same split as paint(): name row on top, clip strip below. The x<->time
        // map is the gutter-trimmed timeline area (Epic 8 phase 1b).
        juce::Rectangle<int> nameRow, band;
        track_lane::splitLane (trackLaneRects[(size_t) trackIndex], nameRow, band);

        const auto& window = currentTimelineWindow();
        const auto x1 = Timeline::xForTime (info.startSeconds, window, trackTimelineArea);
        const auto x2 = Timeline::xForTime (info.endSeconds, window, trackTimelineArea);
        return { x1, band.getY(), juce::jmax (3, x2 - x1), band.getHeight() };
    }

    int MainComponent::hitTestClip (int trackIndex, juce::Point<int> position) const
    {
        const auto clips = session.getClips (trackIndex);

        // Topmost first: the last drawn (highest start / highest index) wins.
        for (auto it = clips.rbegin(); it != clips.rend(); ++it)
            if (clipRectFor (trackIndex, *it).contains (position))
                return it->clipIndex;

        return -1;
    }

    MainComponent::ClipDragMode MainComponent::zoneForPoint (int trackIndex,
                                                             const Session::ClipInfo& info,
                                                             juce::Point<int> position) const
    {
        const auto rect = clipRectFor (trackIndex, info);
        const auto edge = juce::jlimit (4, 10, rect.getWidth() / 4);
        const auto x = position.x;
        const bool nearTop = position.y <= rect.getY() + 8;

        // Fade corners first: they sit inside the top 8 px of the clip and win
        // over the trim edges, exactly as before (so a click and the cursor
        // agree).
        if (nearTop && x <= rect.getX() + 16)
            return ClipDragMode::fadeIn;

        if (nearTop && x >= rect.getRight() - 16)
            return ClipDragMode::fadeOut;

        if (x <= rect.getX() + edge)
            return ClipDragMode::trimStart;

        if (x >= rect.getRight() - edge)
            return ClipDragMode::trimEnd;

        return ClipDragMode::move;
    }

    juce::MouseCursor MainComponent::cursorForMode (ClipDragMode mode) noexcept
    {
        switch (mode)
        {
            case ClipDragMode::trimStart: return juce::MouseCursor::LeftEdgeResizeCursor;
            case ClipDragMode::trimEnd:   return juce::MouseCursor::RightEdgeResizeCursor;
            // Fade handles are the clip's top corners: corner-resize cursors read
            // as "grab this corner".
            case ClipDragMode::fadeIn:    return juce::MouseCursor::TopLeftCornerResizeCursor;
            case ClipDragMode::fadeOut:   return juce::MouseCursor::TopRightCornerResizeCursor;
            case ClipDragMode::move:
            case ClipDragMode::none:
            default:                      return juce::MouseCursor::NormalCursor;
        }
    }

    juce::MouseCursor MainComponent::getMouseCursor()
    {
        // P2-1d: automation lane drag owns the cursor while a point / shape handle is
        // being dragged (hit-test does not change until mouseUp/Esc).
        if (automationDragKind != AutomationDragKind::none)
            return juce::MouseCursor::DraggingHandCursor;

        // While a drag is in flight the zone it started with wins, so the cursor
        // does not flicker when the pointer strays off the clip.
        if (clipDragActive && clipDragMode != ClipDragMode::none)
            return cursorForMode (clipDragMode);

        if (! isEnabled())
            return juce::MouseCursor::NormalCursor;

        const auto position = getMouseXYRelative();

        // P2-1d: automation lane cursors (9 px point / 8 px handle hit zones in
        // screen px, crosshair on the empty curve band, normal on gutter/header).
        {
            bool laneMaster = false;

            if (automationLaneHitTest (position, laneMaster) && ! anyExportBusy())
            {
                const auto& lane = automationLaneForMouse (laneMaster);

                if (! lane.rect.isEmpty())
                {
                    const auto layout = automationHeaderLayout (lane);
                    const auto part = autolane::headerPartAt (layout, position);

                    if (part != autolane::HeaderPart::none)
                    {
                        if (part == autolane::HeaderPart::close)
                            return autolane::laneCloseEnabled (lane.state)
                                       ? juce::MouseCursor::PointingHandCursor
                                       : juce::MouseCursor::NormalCursor;

                        if (part == autolane::HeaderPart::param0
                            || part == autolane::HeaderPart::param1)
                            return autolane::laneParameterEnabled (lane.state)
                                       ? juce::MouseCursor::PointingHandCursor
                                       : juce::MouseCursor::NormalCursor;

                        if (part == autolane::HeaderPart::fxChip)
                            return autolane::laneParameterEnabled (lane.state)
                                           && autolane::laneSupportsPluginParameter (
                                               lane.state.isMaster, lane.state.isPair)
                                       ? juce::MouseCursor::PointingHandCursor
                                       : juce::MouseCursor::NormalCursor;

                        if (part == autolane::HeaderPart::mode)
                            return autolane::laneModeEnabled (lane.state)
                                       ? juce::MouseCursor::PointingHandCursor
                                       : juce::MouseCursor::NormalCursor;

                        if (part == autolane::HeaderPart::snap)
                            return autolane::laneSnapEnabled (lane.state)
                                       ? juce::MouseCursor::PointingHandCursor
                                       : juce::MouseCursor::NormalCursor;

                        return juce::MouseCursor::NormalCursor;
                    }

                    if (lane.curveBand.contains (position))
                    {
                        if (! autolane::laneCurveEditable (lane.state)
                            || ! autolane::laneControlsEnabled (lane.state))
                            return juce::MouseCursor::NormalCursor;

                        const auto bandHit = automationCurveHitAt (lane, laneMaster,
                                                                   position);

                        if (bandHit.pointIndex >= 0 || bandHit.shapeHandle >= 0)
                            return juce::MouseCursor::PointingHandCursor;

                        return juce::MouseCursor::CrosshairCursor;
                    }
                }
            }
        }

        // With vertical scrolling a lane rect can extend past the arrangement
        // area (into the selection-label strip / before the mixer); only a point
        // actually inside `trackLaneArea` may match a lane.
        if (! trackLaneArea.contains (position))
            return juce::MouseCursor::NormalCursor;

        for (size_t i = 0; i < trackLaneRects.size(); ++i)
        {
            if (! trackLaneRects[i].contains (position))
                continue;

            const auto trackIndex = (int) i;

            // Epic 8 phase 1b: over a clickable gutter control show a hand cursor;
            // the empty band stays normal.
            const auto control = laneControlAt (trackIndex, position);

            if (control == track_lane::LaneControl::arm
                || control == track_lane::LaneControl::mute
                || control == track_lane::LaneControl::solo
                || control == track_lane::LaneControl::input)
                return juce::MouseCursor::PointingHandCursor;

            if (control != track_lane::LaneControl::none)
                return juce::MouseCursor::NormalCursor;

            const auto clipIndex = hitTestClip (trackIndex, position);

            if (clipIndex < 0)
                break; // empty lane area: no clip cursor

            return cursorForMode (zoneForPoint (trackIndex, clipInfoFor (trackIndex, clipIndex),
                                                position));
        }

        return juce::MouseCursor::NormalCursor;
    }

    juce::String MainComponent::getTooltip()
    {
        const auto position = getMouseXYRelative();

        // Epic 8 phase 3a: status-line tooltips (triad explains offline /
        // unavailable XRUN; the compact meter explains the active-channel pair).
        // Checked BEFORE the export lock so the metrics stay explainable while a
        // render runs (the strip is dimmed, not gone).
        if (statusStripShowMeter && statusStripMeter.contains (position))
            return tr (TextKey::Diag_MeterTooltip);

        if (statusStripShowTriad && statusStripTriad.contains (position))
        {
            if (! diagState.deviceOpen)
                return tr (TextKey::Diag_OfflineTooltip);

            if (! diagState.xrunAvailable)
                return tr (TextKey::Diag_Tooltip) + " - " + tr (TextKey::Diag_XrunUnavailableTooltip);

            return tr (TextKey::Diag_Tooltip);
        }

        if (! isEnabled() || anyExportBusy())
            return {};


        bool laneMaster = false;

        if (! automationLaneHitTest (position, laneMaster))
            return {};

        const auto& lane = automationLaneForMouse (laneMaster);

        if (lane.rect.isEmpty())
            return {};

        const auto layout = automationHeaderLayout (lane);
        const auto part = autolane::headerPartAt (layout, position);

        // N-2: no tooltips on disabled / orphan controls (the master-plugin mode
        // selector is the documented exception: its disabled state explains why).
        if (part == autolane::HeaderPart::close)
            return autolane::laneCloseEnabled (lane.state) ? tr (TextKey::Auto_LaneCloseTip)
                                                           : juce::String();

        if (part == autolane::HeaderPart::mode)
        {
            if (autolane::isMasterPluginLane (lane.state))
                return tr (TextKey::Auto_MasterPluginNoWrite);

            return autolane::laneModeEnabled (lane.state) ? tr (TextKey::Auto_ModeTip)
                                                          : juce::String();
        }

        if (part == autolane::HeaderPart::fxChip)
            return autolane::laneParameterEnabled (lane.state)
                           && autolane::laneSupportsPluginParameter (lane.state.isMaster,
                                                                     lane.state.isPair)
                       ? tr (TextKey::Auto_FxChipTip)
                       : juce::String();

        if (part == autolane::HeaderPart::snap)
            return autolane::laneSnapEnabled (lane.state) ? tr (TextKey::Auto_SnapTip)
                                                          : juce::String();

        if (part != autolane::HeaderPart::none || ! lane.curveBand.contains (position))
            return {};

        if (! autolane::laneCurveEditable (lane.state))
            return {};

        const auto bandHit = automationCurveHitAt (lane, laneMaster, position);
        const bool shapeHover = bandHit.shapeHandle >= 0
                                || automationHoverShapeCurvePoint >= 0;

        return shapeHover ? tr (TextKey::Auto_ShapeHandleTip) : tr (TextKey::Auto_LaneHint);
    }

    Session::ClipInfo MainComponent::clipInfoFor (int trackIndex, int clipIndex) const
    {
        Session::ClipInfo info;
        session.getClipInfo (trackIndex, clipIndex, info);
        return info;
    }

    bool MainComponent::selectedClipExists() const
    {
        Session::ClipInfo info;
        return selectedTrackIndex >= 0 && selectedClipIndex >= 0
               && session.getClipInfo (selectedTrackIndex, selectedClipIndex, info);
    }

    Session::ClipInfo MainComponent::selectedClipInfo() const
    {
        return clipInfoFor (selectedTrackIndex, selectedClipIndex);
    }

    void MainComponent::selectClip (int trackIndex, int clipIndex)
    {
        selectedTrackIndex = clipIndex >= 0 ? trackIndex : -1;
        selectedClipIndex = clipIndex >= 0 ? clipIndex : -1;
        pluginBrowser.setTargetTrack (selectedTrackIndex);

        // P2-1d: a clip/track selection clears the lane point selection (Delete must
        // fall back to "delete clip") and moves the open track lane under the new
        // selected track.
        closeFxPicker();
        clearAutomationSelection();
        cancelAutomationDrag();

        // C3: an open FX window follows the selected track (source preserved).
        if (fxPanel.isVisible() && session.getEdit() != nullptr && selectedTrackIndex >= 0
            && selectedTrackIndex != fxPanel.getTrackIndex())
        {
            fxPanel.setTrack (selectedTrackIndex);
            fxPanel.refresh();
        }

        if (automationLaneOpen)
        {
            updateLaneScrollBar();
            rebuildTrackLaneRects();
            syncMixerAutomationLaneState();
        }

        refreshEditButtons();
        repaint();
    }

    void MainComponent::selectTrack (int trackIndex)
    {
        selectedTrackIndex = (trackIndex >= 0 && trackIndex < session.getNumAudioTracks())
                                 ? trackIndex
                                 : -1;
        selectedClipIndex = -1;
        pluginBrowser.setTargetTrack (selectedTrackIndex);

        closeFxPicker();
        clearAutomationSelection();
        cancelAutomationDrag();
        // C2: the lane identity (track) changed — drop the cached readout key.
        automationHoverReadoutHasKey = false;

        // C3: an open FX window follows the selected track (source preserved;
        // a Clip source re-picks the arrangement's selected audio clip or the first
        // audio clip of the new track).
        if (fxPanel.isVisible() && session.getEdit() != nullptr && selectedTrackIndex >= 0
            && selectedTrackIndex != fxPanel.getTrackIndex())
        {
            fxPanel.setTrack (selectedTrackIndex);
            fxPanel.refresh();
        }

        if (automationLaneOpen)
        {
            updateLaneScrollBar();
            rebuildTrackLaneRects();
            syncMixerAutomationLaneState();
        }

        refreshEditButtons();
        repaint();
    }

    void MainComponent::openFxPanel (int trackIndex)
    {
        if (session.getEdit() == nullptr || anyExportBusy())
            return;

        const auto numTracks = session.getNumAudioTracks();

        if (numTracks <= 0)
        {
            showStatus (tr (TextKey::Main_AddTrackBeforeFx), true);
            return;
        }

        const auto target = juce::jlimit (0, numTracks - 1, trackIndex);

        if (fxPanel.isVisible() && fxPanel.getTrackIndex() == target)
        {
            fxPanel.setVisible (false);
            return;
        }

        const bool wasVisible = fxPanel.isVisible();

        if (! wasVisible)
            fxPanel.resetForOpen();     // owner decision: every open starts on Track

        fxPanel.setTrack (target);
        fxPanel.refresh();

        if (wasVisible)
        {
            // A different track while the overlay is open: switch and stay up.
            fxPanel.toFront (false);
            resized();
            return;
        }

        toggleOverlay (fxPanel);
    }

    void MainComponent::openMasterFxPanel()
    {
        if (session.getEdit() == nullptr || anyExportBusy())
            return;

        if (fxPanel.isVisible() && fxPanel.isMasterSource())
        {
            fxPanel.setVisible (false);
            return;
        }

        const bool wasVisible = fxPanel.isVisible();

        if (! wasVisible)
            fxPanel.resetForOpen();

        if (fxPanel.getTrackIndex() < 0 && session.getNumAudioTracks() > 0)
            fxPanel.setTrack (juce::jlimit (0, session.getNumAudioTracks() - 1,
                                            selectedTrackIndex >= 0 ? selectedTrackIndex : 0));

        fxPanel.openMaster();

        if (wasVisible)
        {
            fxPanel.toFront (false);
            resized();
            return;
        }

        toggleOverlay (fxPanel);
    }

    void MainComponent::layoutFxPanel()
    {
        const auto overlay = getLocalBounds().reduced (20);

        if (! fxWindowGeometryInitialised)
        {
            fxWindowGeometry = overlaywin::readSavedGeometry (
                savedFxWindowX, savedFxWindowY, fxWindowPreferredSize.width,
                fxWindowPreferredSize.height, overlay, fxwin::preferredWidth,
                fxwin::preferredHeight, fxwin::minWidth, fxwin::minHeight);
            fxWindowGeometryInitialised = true;
        }

        // Clamp ONLY the displayed bounds: a temporarily shrunken main window must
        // not permanently eat the user's saved overlay size/position.
        const auto shown = overlaywin::clampToOverlay (fxWindowGeometry, overlay,
                                                       fxwin::minWidth, fxwin::minHeight);
        fxPanel.setBounds (overlaywin::boundsOf (shown));
    }

    void MainComponent::fxPanelResizeRequested (int x, int y, int width, int height,
                                                bool isFinal, bool cancelled)
    {
        if (! fxWindowGeometryInitialised)
            layoutFxPanel();

        if (cancelled)
        {
            if (fxWindowResizeActive)
            {
                fxWindowGeometry = fxWindowResizeStartGeometry;
                fxWindowResizeActive = false;
                layoutFxPanel();
            }

            return;
        }

        if (! fxWindowResizeActive)
        {
            fxWindowResizeStartGeometry = fxWindowGeometry;
            fxWindowResizeActive = true;
        }

        const auto overlay = getLocalBounds().reduced (20);
        fxWindowGeometry = overlaywin::clampToOverlay ({ x, y, width, height }, overlay,
                                                       fxwin::minWidth, fxwin::minHeight);
        fxWindowPreferredSize = { fxWindowGeometry.width, fxWindowGeometry.height };
        fxPanel.setBounds (overlaywin::boundsOf (fxWindowGeometry));

        if (isFinal)
        {
            fxWindowResizeActive = false;

            if (settings != nullptr)
                persistFxWindowGeometry();
        }
    }

    void MainComponent::persistFxWindowGeometry()
    {
        if (settings == nullptr)
            return;

        settings->setValue (fxwin::windowXKey, fxWindowGeometry.x);
        settings->setValue (fxwin::windowYKey, fxWindowGeometry.y);
        settings->setValue (fxwin::windowWidthKey, fxWindowGeometry.width);
        settings->setValue (fxwin::windowHeightKey, fxWindowGeometry.height);
        settings->saveIfNeeded();
    }

    void MainComponent::layoutMarkupPanel()
    {
        const auto overlay = getLocalBounds().reduced (20);

        if (! markupWindowGeometryInitialised)
        {
            markupWindowGeometry = overlaywin::readSavedGeometry (
                savedMarkupWindowX, savedMarkupWindowY, savedMarkupWindowWidth,
                savedMarkupWindowHeight, overlay, MarkerListPanel::preferredWidth,
                MarkerListPanel::preferredHeight, MarkerListPanel::minWidth,
                MarkerListPanel::minHeight);
            markupWindowGeometryInitialised = true;
        }

        // Clamp only the displayed bounds (the saved geometry is not shrunk by a
        // temporarily small main window).
        const auto shown = overlaywin::clampToOverlay (
            markupWindowGeometry, overlay, MarkerListPanel::minWidth,
            MarkerListPanel::minHeight);
        markerListPanel.setBounds (overlaywin::boundsOf (shown));
    }

    void MainComponent::markupWindowResizeRequested (int x, int y, int width, int height,
                                                     bool isFinal, bool cancelled)
    {
        if (! markupWindowGeometryInitialised)
            layoutMarkupPanel();

        if (cancelled)
        {
            if (markupWindowResizeActive)
            {
                markupWindowGeometry = markupWindowResizeStartGeometry;
                markupWindowResizeActive = false;
                layoutMarkupPanel();
            }

            return;
        }

        if (! markupWindowResizeActive)
        {
            markupWindowResizeStartGeometry = markupWindowGeometry;
            markupWindowResizeActive = true;
        }

        const auto overlay = getLocalBounds().reduced (20);
        markupWindowGeometry = overlaywin::clampToOverlay (
            { x, y, width, height }, overlay, MarkerListPanel::minWidth,
            MarkerListPanel::minHeight);
        markerListPanel.setBounds (overlaywin::boundsOf (markupWindowGeometry));

        if (isFinal)
        {
            markupWindowResizeActive = false;

            if (settings != nullptr)
                persistMarkupWindowGeometry();
        }
    }

    void MainComponent::persistMarkupWindowGeometry()
    {
        if (settings == nullptr)
            return;

        settings->setValue (overlaywin::settingKey (overlaywin::markupWindowKeyPrefix,
                                                   overlaywin::Field::x),
                            markupWindowGeometry.x);
        settings->setValue (overlaywin::settingKey (overlaywin::markupWindowKeyPrefix,
                                                   overlaywin::Field::y),
                            markupWindowGeometry.y);
        settings->setValue (overlaywin::settingKey (overlaywin::markupWindowKeyPrefix,
                                                   overlaywin::Field::width),
                            markupWindowGeometry.width);
        settings->setValue (overlaywin::settingKey (overlaywin::markupWindowKeyPrefix,
                                                   overlaywin::Field::height),
                            markupWindowGeometry.height);
        settings->saveIfNeeded();
    }

    void MainComponent::commitClipDrag()
    {
        if (! clipDragActive)
            return;

        clipDragActive = false;
        snapActive = false;
        clipDragSnapBypassed = false;
        const auto mode = clipDragMode;
        clipDragMode = ClipDragMode::none;

        // Release the move-drag window freeze. It used to stay set for the rest of
        // the session, and `refreshTimelineWindow()` then re-pinned origin AND span
        // to the last dragged clip's end on every frame — so after moving a clip
        // Shift+wheel could not leave the clip and the zoom was reverted
        // (owner report 2026-12-12: "at strong zoom I cannot scroll").
        dragWindowFrozen = false;
        dragWindowSpan = 0.0;

        constexpr double eps = 1.0e-4;
        bool changed = false;

        // Clear any stale error so a failed drag reports the *current* failure
        // (below), not a message left over from an earlier operation.
        session.clearLastError();

        switch (mode)
        {
            case ClipDragMode::move:
                if (std::abs (dragPreviewStart - dragOriginalStart) > eps)
                    changed = session.moveClip (dragTrackIndex, dragClipIndex, dragPreviewStart);
                break;

            case ClipDragMode::trimStart:
                if (std::abs (dragPreviewStart - dragOriginalStart) > eps)
                    changed = session.trimClipStart (dragTrackIndex, dragClipIndex, dragPreviewStart);
                break;

            case ClipDragMode::trimEnd:
                if (std::abs (dragPreviewEnd - dragOriginalEnd) > eps)
                    changed = session.trimClipEnd (dragTrackIndex, dragClipIndex, dragPreviewEnd);
                break;

            case ClipDragMode::fadeIn:
                // A click on the fade corner with no movement must not create an
                // empty undo transaction.
                if (std::abs (dragPreviewFadeIn - dragOriginalFadeIn) > eps)
                    changed = session.setClipFadeIn (dragTrackIndex, dragClipIndex, dragPreviewFadeIn);
                break;

            case ClipDragMode::fadeOut:
                if (std::abs (dragPreviewFadeOut - dragOriginalFadeOut) > eps)
                    changed = session.setClipFadeOut (dragTrackIndex, dragClipIndex, dragPreviewFadeOut);
                break;

            case ClipDragMode::none:
            default:
                break;
        }

        if (changed)
            showStatus (tr (TextKey::Main_ClipEdited));
        else if (mode != ClipDragMode::none && ! session.getLastError().isEmpty())
            showStatus (session.getLastError(), true);

        refreshEditButtons();
        repaint();
    }

    std::vector<double> MainComponent::snapEdgesFor (int excludeTrack, int excludeClip) const
    {
        std::vector<double> edges;

        if (session.getEdit() == nullptr)
            return edges;

        // Every other clip's boundaries, across all tracks: takes on different
        // lanes usually want to line up too.
        for (int track = 0; track < session.getNumAudioTracks(); ++track)
            for (const auto& clip : session.getClips (track))
                if (! (track == excludeTrack && clip.clipIndex == excludeClip))
                {
                    edges.push_back (clip.startSeconds);
                    edges.push_back (clip.endSeconds);
                }

        // Session start and the playhead are snap anchors too. The seconds GRID is
        // no longer an edge list: TimeGridSnap.h snaps to the nearest grid line in
        // O(1) (the old whole-second loop was O(length) on every drag event).
        edges.push_back (0.0);
        edges.push_back (session.getPositionSeconds());

        return edges;
    }

    double MainComponent::snapThresholdSeconds() const
    {
        // JIT: the radius is a duration, so it must come from the window's SPAN - using
        // the (growing) timeline length inflated it in pixels for the whole take.
        const auto windowSpan = currentTimelineWindow().spanSeconds;

        if (windowSpan <= 0.0)
            return 0.0;

        const auto span = juce::jmax (1, trackTimelineArea.getWidth() - 2 * Timeline::hInset);
        return windowSpan * (double) snapThresholdPx / (double) span;
    }

    void MainComponent::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
    {
        // P2-1d: during an active point / shape-handle drag the wheel over the lane
        // is ignored (the window must not jump under the pointer).
        if (automationDragKind != AutomationDragKind::none
            && trackLaneArea.contains (e.getPosition()))
            return;

        // R3: Cmd/Ctrl + wheel = time zoom at the pointer, Shift + wheel = time pan,
        // and (owner request 2026-12-14) a PLAIN horizontal trackpad swipe = time pan
        // too: `deltaX` used to be ignored without a modifier. The plain VERTICAL
        // wheel keeps the lane scroll below. The decision itself is pure
        // (`timeline_view::wheelIntent`), so this handler only applies it.
        const bool zoomMod = e.mods.isCommandDown() || e.mods.isCtrlDown();
        const bool panMod = e.mods.isShiftDown();

        // D5 (owner): the RULER is part of the time axis, so a zoom/pan gesture there
        // must work too — the gate used to be the lanes only and the ruler forwarded
        // the wheel to a handler that ignored it.
        const auto overTimeAxis = trackTimelineArea.contains (e.getPosition())
                                  || timeline.getBounds().contains (e.getPosition());
        const auto overLanes = trackLaneArea.contains (e.getPosition());

        const auto intent = timeline_view::wheelIntent (wheel.deltaX, wheel.deltaY,
                                                        zoomMod, panMod, overTimeAxis,
                                                        overLanes);

        if ((intent == timeline_view::WheelIntent::zoom
             || intent == timeline_view::WheelIntent::pan)
            && session.getEdit() != nullptr)
        {
            const auto length = session.getTimelineLengthSeconds();
            const auto anchor = timeline_view::timeForX (e.x, timelineWindow, trackTimelineArea);
            const bool wasFollowing = timelineView.followPlayhead;

            if (intent == timeline_view::WheelIntent::zoom)
            {
                const auto factor = std::pow (1.3, (double) wheel.deltaY * 4.0);
                timelineView = timeline_view::zoomAt (timelineView, factor, anchor, length);
            }
            else
            {
                // R3/pan (owner report 2026-12-12: "at strong zoom I cannot
                // scroll"): `panByWheel` reads BOTH axes (macOS puts Shift+wheel
                // on `deltaX`, where a `deltaY`-only step is exactly zero),
                // normalises a notch to a visible slice of the view (the old
                // `deltaY * span * 0.2` was 8 px/clicks at deep zoom) and turns
                // follow OFF — otherwise `followPlayhead()` dragged the window
                // back to the head every frame and the pan was swallowed.
                timelineView = timeline_view::panByWheel (timelineView, wheel.deltaX,
                                                          wheel.deltaY, wheel.isSmooth, length);
            }

            timelineViewInitialised = true;
            noteUserTimelineViewChange();

            // `panByWheel` cleared the flag already, so `noteUserTimelineViewChange`
            // could not report it: say it here, once, or the operator keeps panning
            // (Shift+wheel or a plain horizontal swipe) against a view that is
            // (legitimately) following the head.
            if (intent == timeline_view::WheelIntent::pan && wasFollowing
                && ! session.isRecording())
                showStatus (tr (TextKey::Main_TimelineFollowOffPan));

            repaint();
            return;
        }

        // Epic 8 phase 1a: a VERTICAL gesture scrolls the track lanes. The
        // ruler / header never scroll (only the pointer over the lanes scrolls, and
        // `wheelIntent` already rejected a horizontal swipe there, so it cannot
        // drift-scroll on a trackpad's sub-pixel `deltaY`); other locations fall
        // through so child components (mixer, scrollbar, sidebar) keep their own
        // handling.
        if (intent == timeline_view::WheelIntent::laneScroll
            && laneScrollBar != nullptr && laneScrollBar->isVisible())
        {
            const int laneHeight = track_lane::uniformLaneHeight (
                trackLaneArea.getHeight(), automationStackParams().numTracks, trackHeightPreset);
            const int step = juce::jmax (1, (int) std::round ((double) laneHeight * 2.0));

            int delta = (int) std::round (-wheel.deltaY * (float) step);

            // `deltaY != 0` would flag -Wfloat-equal; use strict ordering instead.
            if (delta == 0 && (wheel.deltaY > 0.0f || wheel.deltaY < 0.0f))
                delta = wheel.deltaY > 0.0f ? -step : step;

            if (delta != 0)
            {
                laneScrollOffsetY = autolane::clampScrollOffset (laneScrollOffsetY + delta,
                                                                 trackLaneArea,
                                                                 automationStackParams());

                {
                    const juce::ScopedValueSetter<bool> guard (updatingLaneScrollBar, true);
                    laneScrollBar->setCurrentRange ((double) laneScrollOffsetY,
                                                    (double) juce::jmax (1, trackLaneArea.getHeight()));
                }

                rebuildTrackLaneRects();
                repaint();
            }

            return;
        }

        juce::Component::mouseWheelMove (e, wheel);
    }

    void MainComponent::mouseMagnify (const juce::MouseEvent& e, float scaleFactor)
    {
        // D6 (owner): trackpad pinch on the time axis. Same anchor rule as Cmd+wheel —
        // the time under the pointer stays under the pointer — and the same
        // user-action bookkeeping (follow off + debounced persist). The ruler forwards
        // `mouseMagnify` up like the wheel, so a pinch there works too.
        const auto overTimeAxis = trackTimelineArea.contains (e.getPosition())
                                  || timeline.getBounds().contains (e.getPosition());

        if (! overTimeAxis || session.getEdit() == nullptr || ! (scaleFactor > 0.0f))
        {
            juce::Component::mouseMagnify (e, scaleFactor);
            return;
        }

        const auto anchor = timeline_view::timeForX (e.x, timelineWindow, trackTimelineArea);
        timelineView = timeline_view::zoomAt (timelineView, (double) scaleFactor, anchor,
                                              session.getTimelineLengthSeconds());
        timelineViewInitialised = true;
        noteUserTimelineViewChange();
        repaint();
    }

    void MainComponent::mouseDown (const juce::MouseEvent& e)
    {
        // JIT: this event's window - the same value the last frame drew with (the
        // tracker only changes at take boundaries / page flips).
        refreshTimelineWindow();
        const auto& window = currentTimelineWindow();

        if (anyExportBusy())
            return;

        grabKeyboardFocus();

        // P2-2d: a click outside the FX parameter picker closes it (and is consumed
        // so it never edits a clip/lane underneath).
        if (automationFxPickerOpen)
        {
            closeFxPicker();
            return;
        }

        // A scrolled lane rect can stick out past `trackLaneArea` (gaps by the
        // selection label / above the mixer); only clicks inside the arrangement
        // area may hit a lane. Outside it, drop the clip selection as before.
        if (! trackLaneArea.contains (e.getPosition()))
        {
            selectClip (-1, -1);
            return;
        }

        // P2-1d: a click inside an automation lane is handled by the lane (never
        // falls through to a track lane / clip drag).
        {
            bool laneMaster = false;

            if (automationLaneHitTest (e.getPosition(), laneMaster))
            {
                handleAutomationLaneMouseDown (laneMaster, e);
                return;
            }
        }

        for (size_t i = 0; i < trackLaneRects.size(); ++i)
        {
            if (! trackLaneRects[i].contains (e.getPosition()))
                continue;

            const auto index = (int) i;

            // RT-9: right-click anywhere on the lane (gutter or clip area) opens
            // the track context menu (Remove track + input assignment). It must
            // not arm the track or start a clip drag.
            if (e.mods.isPopupMenu())
            {
                showTrackContextMenu (index);
                return;
            }

            // Epic 8 phase 1b: the gutter (the lane's left control band) handles
            // its own controls. A click there never starts a clip drag or a
            // timeline edit.
            const auto control = laneControlAt (index, e.getPosition());

            if (control != track_lane::LaneControl::none)
            {
                handleLaneControl (index, control);
                return;
            }

            const auto clipIndex = hitTestClip (index, e.getPosition());

            // Clicking a clip selects it and starts a move/trim/fade drag.
            if (clipIndex >= 0)
            {
                selectClip (index, clipIndex);

                // Discoverability hint (owner: "how do I delete the backing
                // track?"): name both delete paths while a clip is selected.
                showStatus (tr (TextKey::Main_ClipSelected));

                const auto info = clipInfoFor (index, clipIndex);
                const auto mouseSeconds = Timeline::timeForX (e.getPosition().x,
                                                              currentTimelineWindow(),
                                                              trackTimelineArea);

                dragTrackIndex = index;
                dragClipIndex = clipIndex;
                dragOriginalStart = info.startSeconds;
                dragOriginalEnd = info.endSeconds;
                dragOriginalFadeIn = info.fadeInSeconds;
                dragOriginalFadeOut = info.fadeOutSeconds;
                dragMouseDownSeconds = mouseSeconds;
                dragPreviewStart = info.startSeconds;
                dragPreviewEnd = info.endSeconds;
                dragAutoScrollSeconds = 0.0;
                dragWindowFrozen = false;
                dragWindowSpan = 0.0;
                dragPreviewFadeIn = info.fadeInSeconds;
                dragPreviewFadeOut = info.fadeOutSeconds;
                clipDragActive = true;
                snapActive = false;
                clipDragSnapBypassed = false;
                clipDragMode = zoneForPoint (index, info, e.getPosition());

                return;
            }

            // Empty lane click selects the track (owner bug fix: a track with no
            // clips - e.g. after its imported clip was deleted - must still be
            // targetable by Remove track). Input tracks keep their Epic 1/2
            // click-to-arm behaviour as well.
            selectTrack (index);

            // LW-2 (UX guard): the take being written has no clip in the Edit yet, so
            // `hitTestClip` cannot see it and a click inside the growing rectangle
            // would fall through to the arm toggle below - DISARMING the track and
            // ABORTING the take the user just clicked on. Swallow it: select the track
            // and say what happened. Same shared geometry as paint(), so the rect the
            // user sees is the rect that swallows the click.
            if (const auto liveTake = session.isRecording() ? session.getLiveRecordingClip (index)
                                                            : std::nullopt)
            {
                juce::Rectangle<int> nameRow, liveBand;
                track_lane::splitLane (trackLaneRects[(size_t) index], nameRow, liveBand);

                const auto liveRect = clipwave::liveTakeRect (
                    Timeline::xForTime (liveTake->startSeconds, window, trackTimelineArea),
                    Timeline::xForTime (liveTake->endSeconds, window, trackTimelineArea),
                    liveBand);

                if (liveRect.contains (e.getPosition()))
                {
                    showStatus (tr (TextKey::Main_TakeKeepsRunning,
                                    { { "name", session.getTrackName (index) } }));
                    return;
                }
            }

            // MIDI tracks arm exactly like input tracks (via their MIDI input);
            // only imported/backing tracks are playback-only.
            if (! inputTrackIndexCache.contains (index) && ! session.isMidiTrack (index))
            {
                showStatus (tr (TextKey::Main_BackingTrackSelected,
                                { { "name", session.getTrackName (index) } }));
                return;
            }

            const auto nowArmed = ! session.isTrackArmed (index);

            if (session.setTrackArmed (index, nowArmed))
                showStatus (tr (nowArmed ? TextKey::Main_ArmedStatus : TextKey::Main_DisarmedStatus,
                                { { "name", session.getTrackName (index) } }));
            else
                showStatus (sessionRefusalText (session), true);

            refreshTransportUi();
            return;
        }

        // Clicked outside every lane: drop the clip selection.
        selectClip (-1, -1);
    }

    void MainComponent::mouseDrag (const juce::MouseEvent& e)
    {
        if (automationDragKind != AutomationDragKind::none)
        {
            refreshTimelineWindow();
            handleAutomationLaneMouseDrag (e);
            return;
        }

        if (! clipDragActive)
            return;

        refreshTimelineWindow();

        const auto mouseSeconds = Timeline::timeForX (e.getPosition().x,
                                                      currentTimelineWindow(),
                                                      trackTimelineArea);
        // Auto-scroll: while a MOVE drag holds the pointer near the timeline's
        // right edge, pan the window by a small step per event (the span/zoom is
        // unchanged, so nothing on screen scales). `refreshTimelineWindow()`
        // applies the offset, which in turn makes `timeForX` at the edge map to a
        // later time - the clip keeps travelling right.
        if (clipDragMode == ClipDragMode::move && ! session.isRecording())
        {
            // Freeze the zoom for the whole drag: the window may PAN, never re-fit.
            if (! dragWindowFrozen)
            {
                dragWindowFrozen = true;
                dragWindowSpan = timelineWindow.spanSeconds;
            }

            const auto rightEdge = trackTimelineArea.getRight() - 40;

            if (e.getPosition().x > rightEdge)
                dragAutoScrollSeconds += juce::jmax (0.05, timelineWindow.spanSeconds * 0.01);
        }

        const auto delta = mouseSeconds - dragMouseDownSeconds
                         + (clipDragMode == ClipDragMode::move ? dragAutoScrollSeconds : 0.0);
        constexpr double minLen = 0.01;

        // Edge snap is always on and the seconds grid (E8-4.2, off by default) is
        // quantised in O(1) by `timesnap::snapTime`; an edge closer than the grid
        // wins. Holding Alt bypasses BOTH for one drag (documented in USAGE*.md).
        const bool snapping = ! e.mods.isAltDown();
        clipDragSnapBypassed = ! snapping;
        const auto threshold = snapping ? snapThresholdSeconds() : 0.0;
        const auto gridStep = snapping ? timeSnapStepSeconds() : 0.0;
        const auto edges = snapping ? snapEdgesFor (dragTrackIndex, dragClipIndex)
                                    : std::vector<double> {};

        snapActive = false;

        switch (clipDragMode)
        {
            case ClipDragMode::move:
            {
                const auto clipLength = dragOriginalEnd - dragOriginalStart;

                // The clip moves as a whole and keeps its exact length; it MAY go
                // past the current session end (the timeline grows to it, DAW
                // style). Holding the drag at the right edge pans the window
                // (`dragAutoScrollSeconds`), so a full-length clip is movable.
                const auto move = clipsnap::moveRange (dragOriginalStart, clipLength, delta);
                dragPreviewStart = move.start;
                dragPreviewEnd = move.end;

                if (snapping)
                {
                    const auto startSnap = timesnap::snapTime (dragPreviewStart, gridStep,
                                                               edges, threshold);

                    // The trailing edge is a snap candidate too; an end-snap that
                    // would push the start before 0 is rejected.
                    const auto endSnap = timesnap::snapTime (dragPreviewEnd, gridStep,
                                                             edges, threshold);
                    const bool endUsable = endSnap.snapped && endSnap.time - clipLength >= 0.0;

                    const auto startCorrection = startSnap.snapped
                                                     ? std::abs (startSnap.time - dragPreviewStart)
                                                     : threshold + 1.0;
                    const auto endCorrection = endUsable
                                                   ? std::abs (endSnap.time - dragPreviewEnd)
                                                   : threshold + 1.0;

                    // Start wins ties so the result is deterministic.
                    if (startSnap.snapped && startCorrection <= endCorrection)
                    {
                        dragPreviewStart = startSnap.time;
                        dragPreviewEnd = dragPreviewStart + clipLength;
                        snapActive = true;
                        snapTime = startSnap.time;
                    }
                    else if (endUsable)
                    {
                        dragPreviewEnd = endSnap.time;
                        dragPreviewStart = dragPreviewEnd - clipLength;
                        snapActive = true;
                        snapTime = endSnap.time;
                    }
                }
                break;
            }

            case ClipDragMode::trimStart:
            {
                dragPreviewStart = juce::jlimit (0.0, dragOriginalEnd - minLen,
                                                 dragOriginalStart + delta);
                dragPreviewEnd = dragOriginalEnd;

                if (snapping)
                {
                    const auto snap = timesnap::snapTime (dragPreviewStart, gridStep,
                                                           edges, threshold);

                    // Never let a snap collapse the clip past the minimum length.
                    if (snap.snapped && snap.time <= dragOriginalEnd - minLen)
                    {
                        dragPreviewStart = snap.time;
                        snapActive = true;
                        snapTime = snap.time;
                    }
                }
                break;
            }

            case ClipDragMode::trimEnd:
            {
                dragPreviewEnd = juce::jmax (dragOriginalStart + minLen, dragOriginalEnd + delta);
                dragPreviewStart = dragOriginalStart;

                if (snapping)
                {
                    const auto snap = timesnap::snapTime (dragPreviewEnd, gridStep,
                                                           edges, threshold);

                    if (snap.snapped && snap.time >= dragOriginalStart + minLen)
                    {
                        dragPreviewEnd = snap.time;
                        snapActive = true;
                        snapTime = snap.time;
                    }
                }
                break;
            }

            case ClipDragMode::fadeIn:
                dragPreviewFadeIn = juce::jlimit (0.0, dragPreviewEnd - dragPreviewStart,
                                                  dragOriginalFadeIn + delta);
                break;

            case ClipDragMode::fadeOut:
                dragPreviewFadeOut = juce::jlimit (0.0, dragPreviewEnd - dragPreviewStart,
                                                   dragOriginalFadeOut + delta);
                break;

            case ClipDragMode::none:
            default:
                break;
        }

        repaint();
    }

    void MainComponent::mouseUp (const juce::MouseEvent&)
    {
        if (automationDragKind != AutomationDragKind::none)
        {
            handleAutomationLaneMouseUp();
            return;
        }

        commitClipDrag();
    }

    void MainComponent::mouseDoubleClick (const juce::MouseEvent& e)
    {
        if (anyExportBusy())
            return;

        if (! trackLaneArea.contains (e.getPosition()))
            return;

        handleAutomationLaneDoubleClick (e);
    }

    void MainComponent::mouseMove (const juce::MouseEvent& e)
    {
        // P2-1d: hover state of the painted automation-lane controls / points /
        // shape handle (checked before the track-lane gutter hover below).
        automationHoverLastPosition = e.getPosition();
        automationHoverHasLastPosition = true;
        updateAutomationHover (e.getPosition(), e.mods.isAltDown(), e.mods.isShiftDown());

        // JUCE sends no mouseEnter for painted sub-rectangles, so the hover state
        // for the lane controls is tracked here (spec §9.2).
        int newTrack = -1;
        auto newControl = track_lane::LaneControl::none;

        if (trackLaneArea.contains (e.getPosition()))
            for (size_t i = 0; i < trackLaneRects.size(); ++i)
                if (trackLaneRects[i].contains (e.getPosition()))
                {
                    newTrack = (int) i;
                    newControl = laneControlAt (newTrack, e.getPosition());
                    break;
                }

        if (newTrack != hoverTrackIndex || newControl != hoverControl)
        {
            const int oldTrack = hoverTrackIndex;

            hoverTrackIndex = newTrack;
            hoverControl = newControl;

            // Repaint only the two affected lanes' control bands, not the whole
            // arrangement (the hover state is per-lane).
            auto repaintLaneControls = [this] (int trackIndex)
            {
                if (juce::isPositiveAndBelow (trackIndex, (int) trackLaneRects.size()))
                    repaint (track_lane::computeLaneControlRects (trackLaneRects[(size_t) trackIndex])
                                 .band.expanded (2));
            };

            repaintLaneControls (oldTrack);
            repaintLaneControls (newTrack);
        }
    }

    void MainComponent::mouseExit (const juce::MouseEvent&)
    {
        automationHoverHasLastPosition = false;

        if (automationHoverActive)
        {
            const auto oldRect = automationLaneForMouse (automationHoverMaster).rect;
            automationHoverActive = false;
            automationHoverHeader = autolane::HeaderPart::none;
            automationHoverPoint = -1;
            automationHoverShapeCurvePoint = -1;
            automationHoverShapeSelectedPoint = -1;
            automationHoverShapeSide = autolane::ShapeHandleSide::outgoing;
            automationHoverReadout = false;
            automationHoverReadoutText = {};
            automationHoverReadoutWidth = 0;
            automationHoverReadoutRect = {};
            automationHoverReadoutHasKey = false;

            if (! oldRect.isEmpty())
                repaint (oldRect);
        }

        if (hoverTrackIndex == -1 && hoverControl == track_lane::LaneControl::none)
            return;

        hoverTrackIndex = -1;
        hoverControl = track_lane::LaneControl::none;
        repaint();
    }

    bool MainComponent::keyPressed (const juce::KeyPress& key)
    {
        const auto mods = key.getModifiers();
        const auto code = key.getKeyCode();

        // Hotkey gates - the rule itself lives in ui/HotkeyGate.h (unit-tested).
        //
        // Transport/arm/record/time-zoom (Space, R, A, Home, +/-, plain Z) act under ANY
        // focused control EXCEPT a WRITABLE text field: the arrangement, a transport
        // Button, a combo, the Inputs/Tracks rows and the read-only status line. The
        // owner pressed Home/Fit right after clicking a toolbar button and nothing
        // happened, which reads exactly like "the timeline zoom is broken"; the same
        // happened on the status line once it became a selectable TextEditor (Space/R/
        // Home went dead there). A writable `TextEditor` keeps its keys for itself
        // (typing 'd' in a rename field must not duplicate a clip) and JUCE hands us only
        // the keys it did not consume - and a READ-ONLY editor (the status line) passes
        // everything except Cmd+C/Cmd+A, so it must NOT count as a text field here.
        //
        // Clip edits (S/D/L/F) belong to the arrangement: ONLY `this` may own the focus.
        // The status line passes S/D/L/F straight through, so the old "arrangement OR
        // status line" gate really did split/duplicate/loop/crossfade a clip while the
        // engineer was selecting an error to copy.
        //
        // Both gates close while the MIDI piano-roll overlay is open (Space/R would
        // otherwise start the transport/record mid-edit).
        const auto* focusedComponent = juce::Component::getCurrentlyFocusedComponent();
        const bool statusLineHasFocus = focusedComponent == &statusLabel;

        // C3: while the keyboard focus is inside a plugin's native editor (embedded
        // in the FX window), the keys belong to the plugin - the host does not
        // hijack Space/R/A/Home/Z or Esc.
        if (fxPanel.ownsEmbeddedEditorFocus())
            return false;

        auto focusKind = hotkeys::Focus::OtherControl;

        if (focusedComponent == this)
            focusKind = hotkeys::Focus::Arrangement;
        else if (statusLineHasFocus)
            focusKind = hotkeys::Focus::StatusLine;
        else if (dynamic_cast<const juce::TextEditor*> (focusedComponent) != nullptr)
            focusKind = hotkeys::Focus::TextField;

        const auto hotkeyGates = hotkeys::gates (focusKind, pianoRoll.isVisible());
        const bool transportHotkeysAllowed = hotkeyGates.transport;
        const bool clipEditHotkeysAllowed  = hotkeyGates.clipEdit;

        // Review B1 (blocker): while ANY offline render owns the Edit, NO shortcut may
        // touch it. This is deliberately the FIRST thing after the focus bookkeeping and
        // it consumes nothing (`false` = "not handled", so the key cannot fall through to
        // another handler either): Undo/Redo, Cmd+Delete (remove track), R (record),
        // A (arm) and the clip edits all mutate the Edit or the transport, and the render
        // thread reads both. Transport and zoom are already gated per handler, so nothing
        // the engineer legitimately needs during a render is lost — a render is a
        // modal-ish operation on the session, and Space/R would be refused a few lines
        // below anyway.
        if (anyExportBusy())
            return false;

        // P2-2d: the FX parameter picker owns the keyboard while open (Up/Down,
        // Enter, Esc); other arrangement hotkeys wait until it closes.
        if (automationFxPickerOpen)
        {
            automationFxPicker.handleKey (key);
            return true;
        }

        // P2-1d: Esc cancels an active automation point / shape-handle drag without
        // writing to the undo stack (like a marker drag cancel).
        if (code == juce::KeyPress::escapeKey
            && automationDragKind != AutomationDragKind::none)
        {
            const bool wasPointDrag = automationDragKind == AutomationDragKind::point;
            cancelAutomationDrag();

            if (wasPointDrag)
                showStatus (automationStatusBeforeDrag, automationStatusErrorBeforeDrag);

            return true;
        }

        // Auto-repeat guard: JUCE has no repeat flag, so a hotkey that is still
        // held is ignored until keyStateChanged() sees it released.
        auto isRepeat = [this] (int keyCode)
        {
            if (heldHotkeyCodes.contains (keyCode))
                return true;

            heldHotkeyCodes.addIfNotAlreadyThere (keyCode);
            return false;
        };

        // P4-3c: T toggles MIX <-> REF (FR-AB-2). Only with a loaded reference,
        // without modifiers and under the transport gate; without a reference the
        // key is NOT consumed. The early `anyExportBusy()` guard above already
        // blocks T during a measurement or any foreign offline render.
        if (code == 't' || code == 'T')
        {
            // m1/m2: Ctrl (macOS) is a modifier too — the pure helper covers
            // Shift/Ctrl/Alt/Cmd so Ctrl+T never toggles MIX/REF.
            const bool anyModifier = ! abrefui::abHotkeyModifiersClear (
                mods.isShiftDown(), mods.isCtrlDown(), mods.isAltDown(),
                mods.isCommandDown());

            if (abrefui::decideAbHotkey (code, session.hasAbReference(), anyModifier,
                                         transportHotkeysAllowed, anyExportBusy(), false)
                == abrefui::AbHotkeyAction::toggle)
            {
                if (isRepeat (code))
                    return true;

                if (session.toggleAbReference())
                {
                    referencePanel.syncFromSession();
                    refreshTransportUi();
                }

                return true;
            }

            return false;
        }

        // R3: time zoom / fit. Plain +/- and Home (no modifier), never while the
        // piano roll or an export is active.
        if (! transportHotkeysAllowed || mods.isCommandDown() || mods.isAltDown())
        {
            // fall through to the other shortcuts below
        }
        else if (code == '+' || code == '=' || code == juce::KeyPress::numberPadAdd)
        {
            if (isRepeat (code))
                return true;

            zoomTimelineBy (1.5, session.getPositionSeconds());
            return true;
        }
        else if (code == '-' || code == '_' || code == juce::KeyPress::numberPadSubtract)
        {
            if (isRepeat (code))
                return true;

            zoomTimelineBy (1.0 / 1.5, session.getPositionSeconds());
            return true;
        }
        else if (code == juce::KeyPress::homeKey
                 || (code == 'f' && ! mods.isShiftDown()))
        {
            if (isRepeat (code))
                return true;

            timelineFit();
            return true;
        }
        else if (code == 'Z')
        {
            if (isRepeat (code))
                return true;

            if (! session.hasSelection())
            {
                showStatus (tr (TextKey::Main_ZoomSelectFirst), true);
                return true;
            }

            timelineView = timeline_view::zoomToRange (timelineView,
                                                       session.getSelectionStartSeconds(),
                                                       session.getSelectionEndSeconds(),
                                                       session.getTimelineLengthSeconds());
            timelineViewInitialised = true;
            noteUserTimelineViewChange();
            repaint();
            showStatus (tr (TextKey::Main_TimelineZoomed));
            return true;
        }
        else if (code == 'F')
        {
            if (isRepeat (code))
                return true;

            timelineView.followPlayhead = ! timelineView.followPlayhead;
            persistTimelineView();
            repaint();
            showStatus (timelineView.followPlayhead ? tr (TextKey::Main_TimelineFollowOn)
                                                    : tr (TextKey::Main_TimelineFollowOff));
            return true;
        }

        if (mods.isCommandDown() && (code == 'z' || code == 'Z'))
        {
            if (mods.isShiftDown())
                redoEdit();
            else
                undoEdit();

            return true;
        }

        // RT-9: Cmd/Ctrl+Delete (or Cmd/Ctrl+Backspace) removes the HOVERED track,
        // else the selected one. Plain Delete stays "delete clip" - the modifier
        // keeps the two actions distinct (Mac ⌘⌫, Win/Linux Ctrl+Del). No clash:
        // the only other modified delete-ish shortcut is Cmd+Z (handled above).
        if (mods.isCommandDown()
            && (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey))
        {
            // M2: never act while the MIDI piano-roll overlay is open (the piano
            // roll only consumes the BARE Delete, so Cmd+Delete would otherwise
            // bubble up here and delete a track mid-edit), and only behind the
            // transport gate - i.e. under any focus except a writable text field
            // (see HotkeyGate.h; RT-9 in deleteTrackAt() refuses a rolling take).
            if (! transportHotkeysAllowed)
                return true;

            // M1: auto-repeat guard, like every other destructive hotkey - holding
            // the key must not delete several tracks in a row.
            if (isRepeat (code))
                return true;

            if (! anyExportBusy())
            {
                const int target = juce::isPositiveAndBelow (hoverTrackIndex, session.getNumAudioTracks())
                                       ? hoverTrackIndex
                                       : selectedTrackIndex;
                deleteTrackAt (target);
            }

            return true;
        }

        if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey)
        {
            if (statusLineHasFocus)
                return false;      // selecting text in the status line, not editing clips

            // P2-1d: a selected automation point has priority; only when there is
            // none does Delete remove the selected clip (UX §2.5).
            if (deleteSelectedAutomationPoint())
                return true;

            deleteSelectedClip();
            return true;
        }

        // Epic 8 phase 1a: backslash toggles the left sidebar (Reaper-style).
        if (code == '\\' && ! mods.isCommandDown())
        {
            sidebarPanel.toggleCollapsed();
            return true;
        }

        // Epic 8 phase 1b hotkeys (no clash with Cmd+Z, Delete, \, S/D/L/F).
        // Space = play/stop.
        if (code == juce::KeyPress::spaceKey && ! mods.isCommandDown() && ! mods.isAltDown())
        {
            if (! transportHotkeysAllowed)
                return false;

            if (isRepeat (code))
                return true;

            if (anyExportBusy())
                return true;

            if (session.isPlaying())
                session.stop();
            else
                session.play();

            refreshTransportUi();
            return true;
        }

        if (! mods.isCommandDown() && ! mods.isAltDown())
        {
            if (clipEditHotkeysAllowed)   // see above: text selection, not clip edits
            {
                if (code == 's' || code == 'S') { splitSelectedAtPlayhead(); return true; }
                if (code == 'd' || code == 'D') { duplicateSelectedClip(); return true; }
                if (code == 'l' || code == 'L') { loopSelectedClip(); return true; }
                if (code == 'f' || code == 'F') { crossfadeSelectedClip(); return true; }
            }

            // R = toggle record (same as the Record button).
            if (code == 'r' || code == 'R')
            {
                if (! transportHotkeysAllowed)
                    return false;

                if (isRepeat (code))
                    return true;

                if (! anyExportBusy())
                    requestRecord();

                return true;
            }

            // A = arm/disarm the track under the cursor (no track-selection
            // concept exists yet, so a hover target is deterministic).
            if (code == 'a' || code == 'A')
            {
                if (! transportHotkeysAllowed)
                    return false;

                if (isRepeat (code))
                    return true;

                if (! anyExportBusy())
                    toggleHoveredTrackArm();

                return true;
            }
        }

        return false;
    }

    void MainComponent::modifierKeysChanged (const juce::ModifierKeys& modifiers)
    {
        // P2-1d UX fix: Shift/Alt change the readout snap without moving the mouse
        // (the curve-band tooltip must recalculate from the same pointer position).
        if (automationHoverHasLastPosition)
            updateAutomationHover (automationHoverLastPosition, modifiers.isAltDown(),
                                   modifiers.isShiftDown());

        juce::Component::modifierKeysChanged (modifiers);
    }

    bool MainComponent::keyStateChanged (bool)
    {
        // Prune released hotkeys so the next press is treated as a fresh press
        // (auto-repeat guard for Space/R/A).
        for (int i = heldHotkeyCodes.size(); --i >= 0;)
            if (! juce::KeyPress::isKeyCurrentlyDown (heldHotkeyCodes[i]))
                heldHotkeyCodes.remove (i);

        return false;
    }

    void MainComponent::toggleHoveredTrackArm()
    {
        const int index = hoverTrackIndex;

        if (! juce::isPositiveAndBelow (index, session.getNumAudioTracks()))
        {
            showStatus (tr (TextKey::Main_PointAtLaneArm));
            return;
        }

        if (! inputTrackIndexCache.contains (index) && ! session.isMidiTrack (index))
        {
            showStatus (tr (TextKey::Main_PlaybackOnlyCannotArm,
                            { { "name", session.getTrackName (index) } }));
            return;
        }

        const auto nowArmed = ! session.isTrackArmed (index);

        if (session.setTrackArmed (index, nowArmed))
            showStatus (tr (nowArmed ? TextKey::Main_ArmedStatus : TextKey::Main_DisarmedStatus,
                            { { "name", session.getTrackName (index) } }));
        else
            showStatus (sessionRefusalText (session), true);

        refreshTransportUi();
    }

    //==============================================================================
    // Epic 8 phase 1b - in-lane controls (gutter).
    //==============================================================================
    track_lane::LaneControl MainComponent::laneControlAt (int trackIndex, juce::Point<int> p) const
    {
        if (! juce::isPositiveAndBelow (trackIndex, (int) trackLaneRects.size()))
            return track_lane::LaneControl::none;

        const bool isInput = inputTrackIndexCache.contains (trackIndex);
        return track_lane::controlAt (trackLaneRects[(size_t) trackIndex], isInput, p);
    }

    void MainComponent::handleLaneControl (int trackIndex, track_lane::LaneControl control)
    {
        if (anyExportBusy() || ! juce::isPositiveAndBelow (trackIndex, session.getNumAudioTracks()))
            return;

        const bool isInput = inputTrackIndexCache.contains (trackIndex);
        const bool inputAssigned = isInput
                                   && session.getTrackInputMapping (trackIndex).layout != InputLayout::None;
        const bool inputReady = inputAssigned && session.getTrackInputProblem (trackIndex).isEmpty();
        const bool armEnabled = inputReady || session.isMidiTrack (trackIndex);

        switch (control)
        {
            case track_lane::LaneControl::arm:
                if (! armEnabled)
                {
                    // Explain WHY an input track is not armable: unassigned
                    // ("No input") or a concrete channel problem - never a silent
                    // no-op (RT-2b D1/D2, RT-4).
                    const auto problem = session.getTrackInputProblem (trackIndex);

                    if (problem.isNotEmpty())
                        showStatus (problem, true);
                    else if (isInput && ! inputAssigned)
                        showStatus (tr (TextKey::Main_NoInputAssignedStatus), true);
                    else
                        selectTrack (trackIndex);

                    return;
                }

                if (session.setTrackArmed (trackIndex, ! session.isTrackArmed (trackIndex)))
                    showStatus (tr (session.isTrackArmed (trackIndex) ? TextKey::Main_ArmedStatus
                                                                      : TextKey::Main_DisarmedStatus,
                                    { { "name", session.getTrackName (trackIndex) } }));
                else
                    showStatus (sessionRefusalText (session), true);

                refreshTransportUi();
                return;

            case track_lane::LaneControl::mute:
                session.setTrackMute (trackIndex, ! session.isTrackMuted (trackIndex));
                refreshTransportUi();
                return;

            case track_lane::LaneControl::solo:
                session.setTrackSolo (trackIndex, ! session.isTrackSolo (trackIndex));
                refreshTransportUi();
                return;

            case track_lane::LaneControl::input:
                if (isInput)
                    showLaneInputMenu (trackIndex);
                else
                    selectTrack (trackIndex);
                return;

            case track_lane::LaneControl::meter:
            case track_lane::LaneControl::band:
            case track_lane::LaneControl::none:
            default:
                selectTrack (trackIndex);
                return;
        }
    }

    // RT-6: which layouts may be selected for `trackIndex` right now. A layout
    // whose span would overlap another track's channel is reported unavailable, so
    // the menu greys it out instead of failing silently on selection. Probed
    // against the shared occupancy (`Session::canSetTrackInputMapping`).
    static rrs::input_menu::LayoutAvailability layoutAvailabilityFor (Session& session, int trackIndex)
    {
        auto availability = rrs::input_menu::probeLayoutAvailability (
            session.getTrackInputMapping (trackIndex),
            juce::jmax (1, session.getNumInputChannels()),
            [&session, trackIndex] (const InputMapping& probe)
            { return session.canSetTrackInputMapping (trackIndex, probe); });

        // R2b fix: a concert session records ONE MONO file per channel (cm
        // contract), so stereo/multi-channel layouts are never offered there —
        // "multi" used to swallow the remaining inputs and block other tracks.
        if (session.isConcertRecordingSession())
        {
            availability.stereo = false;
            availability.multi = false;
        }

        return availability;
    }

    void MainComponent::applyInputMenuResult (int trackIndex, int result)
    {
        // ONE decoder + ONE apply (InputMenu.h): a "Layout" id can never be read as
        // a channel (B1), and both popups share the same mapping update.
        const int numChannels = juce::jmax (1, session.getNumInputChannels());
        auto m = session.getTrackInputMapping (trackIndex);

        if (! rrs::input_menu::applySelection (rrs::input_menu::decodeResult (result), m, numChannels))
            return;

        if (session.setTrackInputMapping (trackIndex, m))
        {
            refreshTransportUi();
            repaint();
        }
        else
        {
            // RT-6: a refusal (channel/pair taken by another track) must be visible.
            showStatus (sessionRefusalText (session), true);
        }
    }

    void MainComponent::showLaneInputMenu (int trackIndex)
    {
        // Same menu as MixerPanel::showInputMenu, built from ONE occupancy source
        // (Session::getInputChannelMenu) via the shared InputMenu builder (RT-8).
        const auto mapping = session.getTrackInputMapping (trackIndex);
        const auto items = session.getInputChannelMenu (trackIndex);

        juce::PopupMenu menu;
        menu.addSectionHeader (tr (TextKey::Mixer_InputMenuSection,
                                   { { "n", juce::String (trackIndex + 1) },
                                     { "name", session.getTrackName (trackIndex) } }));
        menu.addSubMenu (tr (TextKey::InputMenu_Channel), rrs::input_menu::buildChannelMenu (
                                       items, mapping.firstChannel,
                                       mapping.layout != InputLayout::None,
                                       [this] (int index) { return session.getTrackName (index); }));
        menu.addSubMenu (tr (TextKey::InputMenu_Layout), rrs::input_menu::buildLayoutMenu (
                                      mapping.layout, layoutAvailabilityFor (session, trackIndex),
                                      tr (TextKey::InputMenu_TakenByAnother)));

        juce::Component::SafePointer<MainComponent> safe (this);

        menu.showMenuAsync (juce::PopupMenu::Options().withMousePosition(),
                            [safe, trackIndex] (int result)
                            {
                                if (auto* self = safe.getComponent(); self != nullptr && result != 0)
                                    self->applyInputMenuResult (trackIndex, result);
                            });
    }

    void MainComponent::deleteTrackAt (int index)
    {
        if (anyExportBusy() || ! juce::isPositiveAndBelow (index, session.getNumAudioTracks()))
            return;

        // RT-9: a track whose take is rolling must not be dropped mid-record.
        if (session.isTrackRecording (index))
        {
            showStatus (tr (TextKey::Main_CannotRemoveRecording,
                            { { "name", session.getTrackName (index) } }),
                        true);
            return;
        }

        const auto name = session.getTrackName (index);

        if (! session.removeAudioTrack (index))
        {
            showStatus (sessionRefusalText (session), true);
            return;
        }

        selectClip (-1, -1); // the removed track's selection is gone
        showStatus (tr (TextKey::Main_RemovedTrack,
                        { { "n", juce::String (index + 1) }, { "name", name } }));

        // The model shrank with the engine track (Session reconciles it); the panel
        // rebuilds from that model, so a removed track cannot linger as a phantom row.
        inputsTracksPanel.refreshStructure();

        refreshTransportUi();
        repaint();
    }

    void MainComponent::showTrackContextMenu (int trackIndex)
    {
        if (anyExportBusy() || ! juce::isPositiveAndBelow (trackIndex, session.getNumAudioTracks()))
            return;

        selectTrack (trackIndex);

        const bool isInput = inputTrackIndexCache.contains (trackIndex);
        const auto mapping = session.getTrackInputMapping (trackIndex);
        const auto items = session.getInputChannelMenu (trackIndex);

        juce::PopupMenu menu;
        menu.addSectionHeader (session.getTrackName (trackIndex));

        // Remove is the primary action (I7/RT-9). It is disabled for the last track
        // and while this track's take is rolling; the reason is spelled out in the
        // label rather than hidden.
        {
            const bool lastTrack = session.getNumAudioTracks() <= 1;
            const bool recording = session.isTrackRecording (trackIndex);
            const bool canRemove = ! lastTrack && ! recording;

            auto label = tr (TextKey::Main_RemoveTrackMenu);

            if (lastTrack)
                label += tr (TextKey::Main_RemoveTrackLastSuffix);
            else if (recording)
                label += tr (TextKey::Main_RemoveTrackRecordingSuffix);

            menu.addItem (1, label, canRemove);
        }

        // Input assignment for input tracks (greyed out/marked by RT-8's model).
        if (isInput)
        {
            menu.addSeparator();
            menu.addSubMenu (tr (TextKey::Main_AssignInput), rrs::input_menu::buildChannelMenu (
                                                 items, mapping.firstChannel,
                                                 mapping.layout != InputLayout::None,
                                                 [this] (int index) { return session.getTrackName (index); }));
            menu.addSubMenu (tr (TextKey::InputMenu_Layout), rrs::input_menu::buildLayoutMenu (
                                           mapping.layout, layoutAvailabilityFor (session, trackIndex),
                                           tr (TextKey::InputMenu_TakenByAnother)));
        }

        juce::Component::SafePointer<MainComponent> safe (this);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this)
                                                     .withMousePosition(),
                            [safe, trackIndex] (int result)
                            {
                                auto* self = safe.getComponent();

                                if (self == nullptr || result == 0)
                                    return;

                                if (result == 1)
                                    self->deleteTrackAt (trackIndex);
                                else
                                    self->applyInputMenuResult (trackIndex, result);
                            });
    }

    void MainComponent::pumpMeters (double dtSeconds)
    {
        const int numTracks = session.getEdit() != nullptr ? session.getNumAudioTracks() : 0;

        if ((int) laneMeters.size() != numTracks)
        {
            laneMeters.assign ((size_t) juce::jmax (0, numTracks), MeterBallistics {});
            laneMeterClipHold.assign ((size_t) juce::jmax (0, numTracks), 0);
        }

        // OWNER of the engine's read-and-clear meters. This runs on the 30 Hz
        // tick that always runs, so metering works whether the mixer is expanded,
        // manually collapsed, auto-hidden, or was collapsed at startup. The mixer
        // strips and the lane mini-meters read these cached values (peek).
        for (int i = 0; i < numTracks; ++i)
        {
            const auto reading = session.readTrackMeter (i);
            const auto peak = juce::jmax (reading.peakDb[0], reading.peakDb[1]);

            laneMeters[(size_t) i].update (peak, dtSeconds);

            if (reading.clipped)
                laneMeterClipHold[(size_t) i] = 60;
            else if (laneMeterClipHold[(size_t) i] > 0)
                --laneMeterClipHold[(size_t) i];
        }

        // Epic 8 phase 3a: compact status-line input meter ballistics. Reads the
        // SAME per-channel accumulator as `InputMeter`/`MeterPanel`
        // (`Session::peekInputMeter` — atomic peeks, no engine read-and-clear), only
        // for the ACTIVE channels: mono -> one bar, stereo/multi -> the L/R pair.
        // Offline channels decay to the floor (quiet bars, no flicker).
        {
            const bool deviceOpen = audio.hasActiveDevice();
            const int activeChannels = deviceOpen
                                           ? juce::jlimit (0, 2, audio.getNumActiveInputChannels())
                                           : 0;

            for (int ch = 0; ch < 2; ++ch)
            {
                float peakDb = MeterBallistics::floorDb;
                float rmsDb = MeterBallistics::floorDb;

                if (ch < activeChannels)
                {
                    const auto reading = session.peekInputMeter (ch);
                    peakDb = juce::Decibels::gainToDecibels (
                        juce::jmax (reading.peak, 1.0e-6f), MeterBallistics::floorDb);
                    rmsDb = juce::Decibels::gainToDecibels (
                        juce::jmax (reading.rms, 1.0e-6f), MeterBallistics::floorDb);
                }

                statusMeterPeak[(size_t) ch].update (peakDb, dtSeconds);
                statusMeterRms[(size_t) ch].update (rmsDb, dtSeconds);
            }
        }

        // The master reading is published by Session::timerCallback (the single
        // read-and-clear owner), so the mixer's master strip and the compact top
        // meters peek it without a second clear. Do NOT read it here: two consumers
        // would split the peak between them.

        // Diagnostic hook (silent unless RRS_METER_PUMP_DEBUG is set): proves the
        // metering pump runs regardless of the mixer's collapsed/visible state.
        if (std::getenv ("RRS_METER_PUMP_DEBUG") != nullptr)
        {
            static int dbgCounter = 0;

            if (++dbgCounter % 30 == 0)
                std::cerr << "[meter-pump] tracks=" << numTracks
                          << " mixerCollapsed=" << (mixerPanel.isCollapsed() ? 1 : 0)
                          << " mixerVisible=" << (mixerPanel.isVisible() ? 1 : 0)
                          << std::endl;
        }
    }

    void MainComponent::drawMiniMeter (juce::Graphics& g, juce::Rectangle<int> area, int meterIndex)
    {
        auto bar = area.toFloat();

        g.setColour (brand::meterTrough);
        g.fillRoundedRectangle (bar, 2.0f);

        if (! juce::isPositiveAndBelow (meterIndex, (int) laneMeters.size()))
            return;

        // Invariant: the clip-hold vector is resized together with laneMeters,
        // but guard it anyway so a mid-tick track-count change can never index OOB.
        const bool hasClipHold = juce::isPositiveAndBelow (meterIndex, (int) laneMeterClipHold.size());

        const auto& meter = laneMeters[(size_t) meterIndex];
        const auto level = MeterBallistics::normaliseMeterDb (meter.getDb());
        const auto hold  = MeterBallistics::normaliseMeterDb (meter.getHoldDb());

        const auto fill = bar.getHeight() * level;
        g.setColour (brand::vuGreen);
        g.fillRoundedRectangle (bar.withTrimmedTop (bar.getHeight() - fill), 2.0f);

        if (hold > 0.0f)
        {
            const auto holdY = bar.getY() + bar.getHeight() * (1.0f - hold);
            g.setColour (brand::vuYellow);
            g.fillRect (juce::Rectangle<float> (bar.getX(), holdY - 1.0f, bar.getWidth(), 2.0f));
        }

        if (hasClipHold && laneMeterClipHold[(size_t) meterIndex] > 0)
        {
            g.setColour (brand::vuRed);
            g.fillRoundedRectangle (bar.withHeight (3.0f), 1.5f);
        }
    }

    void MainComponent::drawLaneControls (juce::Graphics& g, juce::Rectangle<int> lane,
                                          bool isInput, bool inputAvailable, bool armEnabled,
                                          bool armed, bool recording,
                                          bool muted, bool soloed, int meterIndex)
    {
        const auto r = track_lane::computeLaneControlRects (lane);

        const bool hover = (hoverTrackIndex == meterIndex);
        const bool hArm   = hover && hoverControl == track_lane::LaneControl::arm;
        const bool hMute  = hover && hoverControl == track_lane::LaneControl::mute;
        const bool hSolo  = hover && hoverControl == track_lane::LaneControl::solo;
        const bool hInput = hover && hoverControl == track_lane::LaneControl::input;

        // ARM: a filled circle when armed; a pulsing red glow while recording.
        {
            const auto a = r.arm.toFloat();
            const bool activeRec = armed && recording;

            if (activeRec)
            {
                const double t = juce::Time::getMillisecondCounterHiRes() * 0.001;
                const float pulse = 0.5f + 0.5f * (float) std::sin (t * juce::MathConstants<double>::twoPi * 2.0);
                g.setColour (brand::record.withAlpha (0.10f + 0.30f * pulse));
                g.fillEllipse (a.expanded (3.0f));
            }

            g.setColour (armed ? brand::record : brand::bgPanel);
            g.fillEllipse (a);

            const auto ring = ! armEnabled ? brand::textDisabled
                                           : (armed ? brand::record : (hArm ? brand::recordHover : brand::border));
            g.setColour (ring);
            g.drawEllipse (a.reduced (0.5f), 1.5f);

            if (! armEnabled)
            {
                g.setColour (brand::textDisabled);
                g.fillRoundedRectangle (juce::Rectangle<float> (a.getCentreX() - 3.0f,
                                                                a.getCentreY() - 0.75f, 6.0f, 1.5f), 0.75f);
            }
        }

        auto drawSquare = [&] (juce::Rectangle<int> area, const juce::String& label, bool on,
                               bool hovered, juce::Colour onColour)
        {
            g.setColour (on ? onColour.withAlpha (0.22f) : brand::bgPanel);
            g.fillRoundedRectangle (area.toFloat(), 4.0f);
            g.setColour (on ? onColour : (hovered ? brand::borderHover : brand::border));
            g.drawRoundedRectangle (area.toFloat().reduced (0.5f), 4.0f, 1.0f);
            g.setColour (on ? onColour : brand::textSecondary);
            g.setFont (brand::uiSemiBold (juce::jmax (9.0f, area.getHeight() * 0.62f)));
            g.drawText (label, area, juce::Justification::centred);
        };

        drawSquare (r.mute, "M", muted, hMute, brand::record);
        drawSquare (r.solo, "S", soloed, hSolo, brand::warning);

        // INPUT chip / mini meter: live only on audio-input tracks that actually
        // HAVE a usable input (RT-2b D2), and only while the chip fits (spec §4.6
        // degradation: hidden below 44 px). The empty slot is still drawn so clips
        // on every lane line up (spec §4.1). `inputAvailable` is computed once in
        // paint() (#6).
        const bool showInput = isInput && track_lane::controlMetrics (lane.getHeight()).inputVisible;
        const bool chipUsable = showInput && inputAvailable;

        // RT-4: an unassigned track shows "No input" (valid, not an error) and can
        // be assigned later from this chip's menu.
        const bool unassigned = showInput
                                && session.getTrackInputMapping (meterIndex).layout == InputLayout::None;

        if (showInput)
        {
            g.setColour (brand::bgPanel);
            g.fillRoundedRectangle (r.input.toFloat(), 4.0f);
            g.setColour ((chipUsable || unassigned) && hInput ? brand::borderHover : brand::border);
            g.drawRoundedRectangle (r.input.toFloat().reduced (0.5f), 4.0f, 1.0f);
            g.setFont (brand::uiMedium (10.0f));

            if (chipUsable)
            {
                g.setColour (brand::textSecondary);

                const auto mapping = session.getTrackInputMapping (meterIndex);
                juce::String code;

                switch (mapping.layout)
                {
                    case InputLayout::Mono:         code = "M"; break;
                    case InputLayout::Stereo:       code = "S"; break;
                    case InputLayout::MultiChannel: code = "N"; break;
                    case InputLayout::None:         code = ""; break; // unreachable here
                    case InputLayout::Auto:
                    default:                        code = "A"; break;
                }

                g.drawText (code + juce::String (mapping.firstChannel + 1), r.input,
                            juce::Justification::centred);
            }
            else if (unassigned)
            {
                // Valid unassigned state: suggest assignment (not an error).
                g.setColour (brand::textTertiary);
                g.setFont (brand::uiMedium (9.0f));
                g.drawText (tr (TextKey::Mixer_NoInput), r.input, juce::Justification::centred);
            }
            else
            {
                // Dimmed em-dash: channel off the device (invalid).
                g.setColour (brand::textDisabled);
                g.drawText ("-", r.input, juce::Justification::centred);
            }
        }
        else
        {
            g.setColour (brand::bgPanel);
            g.fillRoundedRectangle (r.input.toFloat(), 4.0f);
        }

        if (chipUsable)
            drawMiniMeter (g, r.meter, meterIndex);
    }

    //==============================================================================
    // Epic 8 phase 2 - clip waveforms.
    //==============================================================================
    te::SmartThumbnail* MainComponent::ensureClipThumbnail (const juce::File& file)
    {
        if (file == juce::File())
            return nullptr;

        auto it = clipThumbnails.find (file);

        if (it == clipThumbnails.end())
        {
            auto& engine = audio.engine();
            ThumbEntry entry;
            entry.thumb = std::make_unique<te::SmartThumbnail> (engine,
                                                                te::AudioFile (engine, file),
                                                                *this,
                                                                session.getEdit());
            entry.lastUsed = ++thumbnailClock;
            it = clipThumbnails.emplace (file, std::move (entry)).first;
        }

        return it->second.thumb.get();
    }

    te::SmartThumbnail* MainComponent::findClipThumbnail (const juce::File& file)
    {
        auto it = clipThumbnails.find (file);

        if (it == clipThumbnails.end())
            return nullptr;

        it->second.lastUsed = ++thumbnailClock;
        return it->second.thumb.get();
    }

    void MainComponent::preloadClipThumbnails()
    {
        // Create the thumbnails for every clip now, so paint() only ever looks
        // them up (no SmartThumbnail construction inside a frame - it is
        // message-thread-only and can read files).
        for (int t = 0; t < session.getNumAudioTracks(); ++t)
            for (const auto& clip : session.getClips (t))
                if (clip.isWave && clip.sourceFile != juce::File())
                    ensureClipThumbnail (clip.sourceFile);
    }

    void MainComponent::pruneClipThumbnails()
    {
        if (clipThumbnails.empty())
            return;

        // A change message can arrive often; a full scan + eviction a couple of
        // times a second is plenty (and keeps clip iteration off the hot path).
        const auto now = juce::Time::getMillisecondCounterHiRes();

        if (now - lastClipPruneMs < 2000.0)
            return;

        lastClipPruneMs = now;

        juce::Array<juce::File> inUse;

        for (int t = 0; t < session.getNumAudioTracks(); ++t)
            for (const auto& clip : session.getClips (t))
                if (clip.isWave && clip.sourceFile != juce::File())
                    inUse.addIfNotAlreadyThere (clip.sourceFile);

        // 1) Drop files no longer referenced by any clip.
        for (auto it = clipThumbnails.begin(); it != clipThumbnails.end();)
        {
            if (inUse.contains (it->first))
                ++it;
            else
                it = clipThumbnails.erase (it);
        }

        // 2) Evict least-recently-used entries while over the cap - never clear
        //    the whole map (that would re-read every file on the next frame).
        constexpr int cap = 128;

        while ((int) clipThumbnails.size() > cap)
        {
            auto victim = clipThumbnails.begin();

            for (auto it = clipThumbnails.begin(); it != clipThumbnails.end(); ++it)
                if (it->second.lastUsed < victim->second.lastUsed)
                    victim = it;

            clipThumbnails.erase (victim);
        }
    }

    void MainComponent::drawClip (juce::Graphics& g, juce::Rectangle<int> r,
                                  const Session::ClipInfo& clip, double startSeconds, double endSeconds,
                                  bool selected, bool live,
                                  const rrs::timeline_view::Window& window)
    {
        // Dimmed background instead of the old solid accent fill (spec §5.3).
        g.setColour (selected ? brand::clipSelected : brand::clip);
        g.fillRoundedRectangle (r.toFloat(), 3.0f);

        if (live)
        {
            g.setColour (brand::record.withAlpha (0.12f));
            g.fillRoundedRectangle (r.toFloat(), 3.0f);
        }

        const auto inner = r.reduced (0, clipwave::wavePadY);
        const auto centreY = (float) inner.getCentreY();
        const auto halfH = (float) inner.getHeight() * 0.5f;

        // Centre line (§5.2: 1 px, textTertiary @30%).
        g.setColour (brand::textTertiary.withAlpha (0.3f));
        g.fillRect (juce::Rectangle<float> ((float) r.getX(), centreY - 0.5f,
                                            (float) r.getWidth(), 1.0f));

        // Thumbnail: the engine's live recording thumbnail for the take being
        // written, otherwise a cached SmartThumbnail (looked up only - created off
        // the paint path in preloadClipThumbnails()).
        juce::AudioThumbnailBase* thumb = nullptr;
        double fileLength = 0.0;

        if (clip.isWave)
        {
            if (live)
            {
                // LW-2/M1: `liveThumbnails` holds one Ptr PER TAKE FILE, so drawing
                // several recording tracks in the same frame re-runs `getThumbnailFor`
                // at most once per file per take - never once per frame (see
                // ui/LiveTakeThumbnails.h). Insertions only happen when a NEW take
                // file appears; the cache is cleared when recording stops.
                if (auto* liveThumb = liveThumbnails.get (audio.engine(), clip.sourceFile))
                    thumb = liveThumb->thumb.get();
            }
            else
            {
                thumb = findClipThumbnail (clip.sourceFile);
            }

            if (thumb != nullptr)
                fileLength = thumb->getTotalLength();
        }

        // Live takes use the full accent; selected uses full accent; loops 80%.
        const auto waveColour = (live || selected) ? brand::accent
                                                   : (clip.isLooping ? brand::accent.withAlpha (0.8f)
                                                                     : brand::waveformIdle);

        const int numChannels = (thumb != nullptr) ? thumb->getNumChannels() : 0;

        if (thumb != nullptr && fileLength > 0.0 && numChannels > 0 && halfH >= 1.0f)
        {
            // WV-1..WV-3: the pixel work lives in the shared, allocation-free
            // `clipwave::drawClipWaveform` (same code the screenshot fixture draws).
            clipwave::BandDrawParams params;
            params.clipRect = r;
            params.thumb = thumb;
            params.numChannels = numChannels;
            params.offsetSeconds = clip.offsetSeconds;
            params.fileLength = fileLength;
            params.looping = clip.isLooping;
            params.startSeconds = startSeconds;
            params.endSeconds = endSeconds;
            params.colour = waveColour;
            params.scale = waveformScale;
            params.normalise = waveformNormalise;
            params.lineColour = brand::textTertiary.withAlpha (clipwave::centreLineAlpha);

            // The bin grid belongs to the WINDOW, for EVERY clip (the live take was
            // the only one anchored; the rest spread their own [start, end] over the
            // clamped rect, so a clip wider than the window drew as one strip-wide
            // block and the wave never changed with the zoom — the owner bug). The
            // anchor is the time under the rect's left edge, the step one pixel of
            // the mapped window span.
            clipwave::anchorBinsToTimeline (params, window, trackTimelineArea);

            if (live)
            {
                // Owner: "the wave trembles / the content squeezes while recording".
                // The span is frozen, so the only instability left in the paint path
                // is view-normalisation re-deriving its gain as louder samples
                // arrive. Freeze it for the take, so only NEW columns are added and
                // nothing already drawn moves.
                if (waveformNormalise)
                {
                    auto frozen = liveThumbnails.getFrozenViewGain (clip.sourceFile);

                    // Re-derive only during the first half-second (the take has too
                    // little audio to judge); freeze it thereafter.
                    if (fileLength < 0.5 || frozen <= 0.0f)
                    {
                        float peak = 0.0f;

                        for (int ch = 0; ch < numChannels; ++ch)
                        {
                            float mn = 0.0f, mx = 0.0f;
                            thumb->getApproximateMinMax (0.0, fileLength, ch, mn, mx);
                            peak = juce::jmax (peak, clipwave::peakFromMinMax (mn, mx));
                        }

                        frozen = clipwave::viewGain (peak, true);
                        liveThumbnails.setFrozenViewGain (clip.sourceFile, frozen);
                    }

                    params.fixedViewGain = frozen;
                }
            }

            clipwave::drawClipWaveform (g, params);
        }

        // Loop iteration hairlines (spec §5.1) - drawn whenever the iteration
        // length is known, independent of the wave block above.
        if (clip.isLooping && thumb != nullptr && fileLength > clip.offsetSeconds + 1.0e-6)
        {
            const auto iteration = fileLength - clip.offsetSeconds;

            g.setColour (brand::textTertiary.withAlpha (0.4f));

            for (double t = startSeconds + iteration; t < endSeconds - 1.0e-6; t += iteration)
            {
                const auto x = (float) Timeline::xForTime (t, window, trackTimelineArea);
                g.fillRect (juce::Rectangle<float> (x, (float) r.getY(), 1.0f, (float) r.getHeight()));
            }
        }

        // Live take: a pulsing accent "growing edge" at the clip's right end.
        if (live)
        {
            const double seconds = juce::Time::getMillisecondCounterHiRes() * 0.001;
            const auto pulse = 0.5f + 0.5f * (float) std::sin (seconds * juce::MathConstants<double>::twoPi * 2.0);
            g.setColour (brand::accent.withAlpha (0.5f + 0.5f * pulse));
            g.fillRect (juce::Rectangle<float> ((float) r.getRight() - 2.0f, (float) r.getY(),
                                                2.0f, (float) r.getHeight()));
        }
    }

    void MainComponent::splitSelectedAtPlayhead()
    {
        // Review B1: an offline render owns the Edit (and its in-process plugins).
        // Every edit action refuses while it does - buttons, shortcuts and menus all
        // funnel through here, so one guard per action closes the whole class.
        if (anyExportBusy())
            return;

        if (! selectedClipExists())
            return;

        const auto info = selectedClipInfo();
        const auto rawPlayhead = session.getPositionSeconds();
        auto playhead = rawPlayhead;

        // E8-4.2b: a split respects the seconds grid when it is on (Alt bypasses,
        // like the drag snap). The snapped time must stay strictly inside the clip;
        // otherwise the raw playhead is used (a split at the edge is refused by the
        // session anyway).
        const bool bypass = juce::ModifierKeys::getCurrentModifiersRealtime().isAltDown();

        if (! bypass && timeSnapEnabled)
        {
            const auto snapped = timesnap::nearestGrid (rawPlayhead, timeSnapSeconds);

            if (snapped > info.startSeconds + 1.0e-6 && snapped < info.endSeconds - 1.0e-6)
                playhead = snapped;
        }

        if (! session.splitClip (selectedTrackIndex, selectedClipIndex, playhead))
            showStatus (session.getLastError().isNotEmpty()
                            ? session.getLastError()
                            : tr (TextKey::Main_MovePlayheadToSplit),
                        session.getLastError().isNotEmpty());
        else
            showStatus (tr (TextKey::Main_SplitClipAt, { { "time", formatTime (playhead) } }));

        selectClip (-1, -1);
        refreshTransportUi();
    }

    bool MainComponent::deleteSelectedClip()
    {
        // Review B1: an offline render owns the Edit (and its in-process plugins).
        // Every edit action refuses while it does - buttons, shortcuts and menus all
        // funnel through here, so one guard per action closes the whole class.
        if (anyExportBusy())
            return false;

        if (! selectedClipExists())
            return false;

        const auto track = selectedTrackIndex;

        if (session.deleteClip (selectedTrackIndex, selectedClipIndex))
        {
            // Keep the track selected so a now-empty imported track can be
            // removed with one click of Remove track (owner bug fix). The track
            // is intentionally NOT auto-deleted: it may be an input track, and
            // its mixer/routing state should not vanish as a side effect of a
            // clip delete. The user removes it explicitly when ready.
            selectedClipIndex = -1;
            selectedTrackIndex = track;
            showStatus (tr (TextKey::Main_DeletedClip));
        }
        else
        {
            showStatus (session.getLastError(), true);
        }

        refreshTransportUi();
        return true;
    }

    void MainComponent::duplicateSelectedClip()
    {
        // Review B1: an offline render owns the Edit (and its in-process plugins).
        // Every edit action refuses while it does - buttons, shortcuts and menus all
        // funnel through here, so one guard per action closes the whole class.
        if (anyExportBusy())
            return;

        if (! selectedClipExists())
            return;

        const int newIndex = session.duplicateClip (selectedTrackIndex, selectedClipIndex);

        if (newIndex >= 0)
        {
            selectClip (selectedTrackIndex, newIndex);
            showStatus (tr (TextKey::Main_DuplicatedClip));
        }
        else
        {
            showStatus (session.getLastError(), true);
        }

        refreshTransportUi();
    }

    void MainComponent::loopSelectedClip()
    {
        // Review B1: an offline render owns the Edit (and its in-process plugins).
        // Every edit action refuses while it does - buttons, shortcuts and menus all
        // funnel through here, so one guard per action closes the whole class.
        if (anyExportBusy())
            return;

        if (! selectedClipExists())
            return;

        const auto info = selectedClipInfo();
        const int loops = info.isLooping ? 0 : 2; // toggle between off and x2

        if (session.setClipLoop (selectedTrackIndex, selectedClipIndex, loops))
            showStatus (loops > 1 ? tr (TextKey::Main_LoopedClip) : tr (TextKey::Main_LoopDisabled));
        else
            showStatus (session.getLastError(), true);

        refreshTransportUi();
    }

    void MainComponent::crossfadeSelectedClip()
    {
        // Review B1: an offline render owns the Edit (and its in-process plugins).
        // Every edit action refuses while it does - buttons, shortcuts and menus all
        // funnel through here, so one guard per action closes the whole class.
        if (anyExportBusy())
            return;

        if (! selectedClipExists())
            return;

        if (session.crossfadeClipWithNext (selectedTrackIndex, selectedClipIndex, 0.05))
            showStatus (tr (TextKey::Main_CrossfadedClip));
        else
            showStatus (session.getLastError().isNotEmpty()
                            ? session.getLastError()
                            : tr (TextKey::Main_NoAdjacentClip),
                        true);

        refreshTransportUi();
    }

    void MainComponent::stretchSelectedClip()
    {
        // Review B1: an offline render owns the Edit (and its in-process plugins).
        // Every edit action refuses while it does - buttons, shortcuts and menus all
        // funnel through here, so one guard per action closes the whole class.
        if (anyExportBusy())
            return;

        if (! selectedClipExists())
            return;

        if (! session.hasSelection())
        {
            showStatus (tr (TextKey::Main_SelectRegionForStretch), true);
            return;
        }

        const auto target = session.getSelectionEndSeconds() - session.getSelectionStartSeconds();

        if (session.stretchClipToDuration (selectedTrackIndex, selectedClipIndex, target))
            showStatus (tr (TextKey::Main_TimeStretched, { { "s", juce::String (target, 3) } }));
        else
            showStatus (session.getLastError(), true);

        selectClip (-1, -1);
        refreshTransportUi();
    }

    bool MainComponent::undoEdit()
    {
        // Review B1: an offline render owns the Edit (and its in-process plugins).
        // Every edit action refuses while it does - buttons, shortcuts and menus all
        // funnel through here, so one guard per action closes the whole class.
        if (anyExportBusy())
            return false;

        if (! session.undo())
        {
            if (isConcertChannelLockRefusal (session))
                showStatus (sessionRefusalText (session), true);

            return false;
        }

        showStatus (tr (TextKey::Main_UndoDone));

        automationCacheDirty = true;
        preserveTrackSelectionForAutomationLaneAfterUndo();
        refreshTransportUi();
        return true;
    }

    bool MainComponent::redoEdit()
    {
        // Review B1: an offline render owns the Edit (and its in-process plugins).
        // Every edit action refuses while it does - buttons, shortcuts and menus all
        // funnel through here, so one guard per action closes the whole class.
        if (anyExportBusy())
            return false;

        if (! session.redo())
        {
            if (isConcertChannelLockRefusal (session))
                showStatus (sessionRefusalText (session), true);

            return false;
        }

        showStatus (tr (TextKey::Main_RedoDone));

        automationCacheDirty = true;
        preserveTrackSelectionForAutomationLaneAfterUndo();
        refreshTransportUi();
        return true;
    }

    void MainComponent::refreshEditButtons()
    {
        const bool hasEdit = session.getEdit() != nullptr && ! anyExportBusy();
        const bool hasSelection = hasEdit && selectedClipExists();

        undoButton.setEnabled (hasEdit && session.canUndo());
        redoButton.setEnabled (hasEdit && session.canRedo());
        splitClipButton.setEnabled (hasSelection);
        deleteClipButton.setEnabled (hasSelection);
        duplicateClipButton.setEnabled (hasSelection);
        loopClipButton.setEnabled (hasSelection);
        crossfadeButton.setEnabled (hasSelection);
        stretchClipButton.setEnabled (hasSelection && session.hasSelection());
    }

    int MainComponent::layoutActionRow (juce::Rectangle<int> area)
    {
        actionDividers.clear();

        // Groups: [New][Open][Concert][Save][Save As] · [Close][Import][Normalize]
        // [Export][Export region][Clear region][Stems][Mastering][Plugins][Routing][Markup]
        // [Add track][Remove track][MIDI track][Piano roll] · [Settings][About]
        // - all icon-only now (Stems keeps its label). ONE array carries the group
        // of each button: two parallel arrays previously drifted (20 buttons vs 19
        // groups) and read past the end of `groups` on every layout.
        // The wrapping maths is the pure `actionrow::layout` (unit-tested at 1100 px).
        struct GroupedButton
        {
            BrandButton* button;
            int group;
        };

        GroupedButton const entries[] = {
            { &newButton, 0 }, { &openButton, 0 }, { &concertButton, 0 },
            { &saveButton, 0 }, { &saveAsButton, 0 },
            { &closeButton, 1 }, { &importButton, 1 }, { &normaliseButton, 1 },
            { &exportButton, 1 }, { &exportRegionButton, 1 }, { &clearRegionButton, 1 },
            { &stemsButton, 1 }, { &masteringButton, 1 }, { &pluginsButton, 1 }, { &mixFileButton, 1 },
            { &routingButton, 1 }, { &fxButton, 1 }, { &markupButton, 1 },
            { &addTrackButton, 1 }, { &removeTrackButton, 1 },
            { &midiTrackButton, 1 }, { &pianoRollButton, 1 },
            { &settingsButton, 2 }, { &aboutButton, 2 } };

        constexpr int numButtons = (int) std::size (entries);

        std::vector<actionrow::Entry> specs;
        std::vector<BrandButton*> owners;
        specs.reserve ((size_t) numButtons + 2);
        owners.reserve ((size_t) numButtons + 2);
        int lastGroup = -1;

        for (int i = 0; i < numButtons; ++i)
        {
            if (entries[i].group != lastGroup)
            {
                if (lastGroup >= 0)
                {
                    specs.push_back ({ actionrow::dividerWidth, true });
                    owners.push_back (nullptr);
                }

                lastGroup = entries[i].group;
            }

            specs.push_back ({ entries[i].button->getPreferredWidth(), false });
            owners.push_back (entries[i].button);
        }

        const auto result = actionrow::layout (area.getX(), area.getRight(),
                                               area.getBottom(), specs);

        for (const auto& placement : result.placements)
        {
            if (placement.index < 0 || placement.index >= (int) specs.size())
                continue;

            if (placement.divider)
            {
                actionDividers.push_back ({ placement.x, placement.y, placement.width,
                                            actionrow::rowHeight - 2 * actionrow::dividerInsetY });
                continue;
            }

            if (auto* button = owners[(size_t) placement.index])
                button->setBounds (placement.x, placement.y, placement.width,
                                   actionrow::rowHeight);
        }

        return result.height;
    }
}
