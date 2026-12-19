// raw-radio-studio — Markup panel: the marker/region list (Epic 9 markup).
//
// See MarkerListPanel.h for the P1–P6 contract. This file is GUI only: it never
// reads the session in `paint` (rows are rebuilt in `rebuildRows`), never touches
// the audio thread, and every state change goes through `Session`'s authoring
// calls, so each action is one undo step there.

#include "MarkerListPanel.h"

#include <algorithm>
#include <iterator>

#include "ui/BrandColours.h"
#include "ui/BrandFonts.h"
#include "ui/OverlayWindowGeometry.h"
#include "ui/PluginTransferDialogs.h"
#include "ui/PluginTransferUiModel.h"
#include "ui/SceneBadgeModel.h"
#include "ui/UiText.h"

#include "studio/MultitrackExport.h"
#include "studio/RegionExport.h"
#include "studio/RegionMixScene.h"
#include "studio/Session.h"

namespace rrs
{
    namespace
    {
        constexpr int rowHeight = 30;
        constexpr int timeWidth = 120;
        constexpr int lengthWidth = 110;
        constexpr int deleteWidth = 28;
        constexpr int exportWidth = 26;
constexpr int sceneWidth = 46;

        /** Maps a key press to the GUI-free P5 enum (see `markers::shouldTakeDelete`). */
        rrs::markers::DeleteKeyKind deleteKindFor (const juce::KeyPress& key)
        {
            const auto code = key.getKeyCode();

            if (code == juce::KeyPress::deleteKey)
                return rrs::markers::DeleteKeyKind::deleteForward;

            if (code == juce::KeyPress::backspaceKey)
                return rrs::markers::DeleteKeyKind::backspace;

            return rrs::markers::DeleteKeyKind::none;
        }

        /** A label that reports a click (JUCE's `Label` has no click callback). */
        struct ClickLabel final : juce::Label
        {
            std::function<void()> onClick;

            void mouseUp (const juce::MouseEvent& event) override
            {
                juce::Label::mouseUp (event);

                // A disabled panel (an offline render owns the Edit) must not act: the
                // parent's setEnabled() does not swallow events a child handles itself.
                if (! isEnabled())
                    return;

                if (event.mouseWasClicked() && onClick != nullptr)
                    onClick();
            }
        };

        /** A one-shot inline editor: Enter COMMITS, Esc and losing focus CANCEL (a
            click elsewhere must never move or rename a marker behind the operator's
            back). Same convention as the Inputs/Tracks rows. */
        class InlineEditor final : public juce::TextEditor
        {
        public:
            explicit InlineEditor (const juce::Font& editorFont)
            {
                setFont (editorFont);
                setSelectAllWhenFocused (true);
                setIndents (2, 0);
                setInputRestrictions (96);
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

            bool isEditing() const noexcept { return isVisible(); }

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
    class MarkerListPanel::Row final : public juce::Component
    {
    public:
        Row (MarkerListPanel& ownerPanel, int marker)
            : panel (ownerPanel), markerId (marker)
        {
            timeLabel.setFont (brand::monoRegular (12.0f));
            timeLabel.setColour (juce::Label::textColourId, brand::textSecondary);
            timeLabel.setJustificationType (juce::Justification::centredLeft);
            timeLabel.setTooltip (tr (TextKey::Marker_TimeTooltip));
            timeLabel.onClick = [this]
            {
                grabKeyboardFocus();
                // P6 first (the click landed on this row), then P4.
                panel.onRowClicked (markerId);
                beginTimeEdit();
            };
            addAndMakeVisible (timeLabel);

            nameLabel.setFont (brand::uiRegular (12.0f));
            nameLabel.setColour (juce::Label::textColourId, brand::textPrimary);
            nameLabel.setJustificationType (juce::Justification::centredLeft);
            nameLabel.setTooltip (tr (TextKey::Marker_NameTooltip));
            nameLabel.onClick = [this]
            {
                grabKeyboardFocus();
                panel.onRowClicked (markerId);
                beginNameEdit();
            };
            addAndMakeVisible (nameLabel);

            lengthLabel.setFont (brand::monoRegular (11.0f));
            lengthLabel.setColour (juce::Label::textColourId, brand::textTertiary);
            lengthLabel.setJustificationType (juce::Justification::centredLeft);
            lengthLabel.setTooltip (tr (TextKey::Marker_LengthTooltip));
            lengthLabel.onClick = [this]
            {
                grabKeyboardFocus();
                panel.onRowClicked (markerId);
            };
            addAndMakeVisible (lengthLabel);

            deleteButton.setButtonText ("x");
            deleteButton.setTooltip (tr (TextKey::Marker_DeleteTooltip));
            deleteButton.setColour (juce::TextButton::textColourOffId, brand::textSecondary);
            deleteButton.onClick = [this] { panel.deleteRow (markerId); };
            addAndMakeVisible (deleteButton);

            // Owner request 2026-12-14: a marked REGION exports straight from its row
            // (one click, no dialog, no re-selecting the span). Point markers have no
            // range to render, so the button is hidden for them.
            exportButton.setIconName ("download-simple");
            exportButton.setIconSize (14);
            exportButton.setIconOnly (true, 22);
            exportButton.setTooltip (tr (TextKey::Marker_ExportTooltip));
            exportButton.onClick = [this] { panel.showExportMenu (markerId, &exportButton); };
            exportButton.setVisible (false);
            addAndMakeVisible (exportButton);

            nameEditor = std::make_unique<InlineEditor> (brand::uiRegular (12.0f));
            nameEditor->onCommit = [this] (const juce::String& text) { panel.commitName (markerId, text); };
            addChildComponent (*nameEditor);

            timeEditor = std::make_unique<InlineEditor> (brand::monoRegular (12.0f));
            timeEditor->onCommit = [this] (const juce::String& text) { panel.commitTime (markerId, text); };
            addChildComponent (*timeEditor);

            // P5: Delete is only taken from the clip shortcuts while this panel owns
            // the keyboard focus, so a row must be able to take it (a click on the row
            // or on one of its cells gives it the focus).
            setWantsKeyboardFocus (true);
        }

        /** P6: a click anywhere on the row (including its margins) selects it and
            moves the playhead. */
        void mouseDown (const juce::MouseEvent&) override
        {
            // Same rule as the labels: disabled means inert (a render owns the Edit).
            if (! isEnabled())
                return;

            grabKeyboardFocus();
            panel.onRowClicked (markerId);
        }

        /** Copies one model row into the widgets (called on every rebuild). */
        void setData (const rrs::markers::Row& data, bool shouldBeSelected,
                      bool regionHasScene)
        {
            startSeconds = data.startSeconds;
            name = data.name;
            isRegion = data.isRegion;
            hasScene = regionHasScene;

            timeLabel.setText (data.timeText, juce::dontSendNotification);
            nameLabel.setText (data.name, juce::dontSendNotification);
            lengthLabel.setText (data.lengthText, juce::dontSendNotification);

            // Only a region has a span to render.
            exportButton.setVisible (isRegion);
            exportButton.setEnabled (isRegion);
            exportButton.setTooltip (hasScene
                                         ? tr (TextKey::Marker_ExportWithSceneTooltip)
                                         : tr (TextKey::Marker_ExportTooltip));

            setSelected (shouldBeSelected);
            resized();
            repaint();
        }

        /** Renders are serialised: every export button is disabled while one runs. */
        void setExportEnabled (bool enabled)
        {
            exportButton.setEnabled (isRegion && enabled);
        }

        void setSelected (bool shouldBeSelected)
        {
            if (selected == shouldBeSelected)
                return;

            selected = shouldBeSelected;
            repaint();
        }

        /** The live-scene ACTIVE region (mode ON): an accent bar on the left edge. */
        void setActiveRegion (bool shouldBeActive)
        {
            if (activeRegion == shouldBeActive)
                return;

            activeRegion = shouldBeActive;
            repaint();
        }

        bool isEditing() const noexcept
        {
            return (nameEditor != nullptr && nameEditor->isEditing())
                   || (timeEditor != nullptr && timeEditor->isEditing());
        }

        void beginNameEdit()
        {
            if (nameEditor != nullptr)
                nameEditor->begin (name, nameLabel.getBounds());
        }

        void beginTimeEdit()
        {
            if (timeEditor != nullptr)
                timeEditor->begin (rrs::markers::format (startSeconds), timeLabel.getBounds());
        }

        void paint (juce::Graphics& g) override
        {
            if (selected)
            {
                g.setColour (brand::bgElevated);
                g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 4.0f);
            }

            if (activeRegion)
            {
                // The region whose scene is live right now ("Scenes follow regions").
                g.setColour (brand::accent);
                g.fillRect (0, 2, 2, getHeight() - 4);
            }

            if (hasScene && ! sceneBounds.isEmpty())
            {
                g.setColour (brand::accent.withAlpha (0.22f));
                g.fillRoundedRectangle (sceneBounds.toFloat(), 3.0f);
                g.setColour (brand::accent);
                g.setFont (brand::uiSemiBold (10.0f));
                g.drawText (tr (TextKey::Marker_SceneBadge), sceneBounds, juce::Justification::centred, false);
            }

            g.setColour (brand::border.withAlpha (0.6f));
            g.fillRect (0, getHeight() - 1, getWidth(), 1);
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (4, 2);
            deleteButton.setBounds (area.removeFromRight (deleteWidth));
            exportButton.setBounds (area.removeFromRight (exportWidth).reduced (2, 0));
            sceneBounds = area.removeFromRight (sceneWidth).reduced (2, 4);
            lengthLabel.setBounds (area.removeFromRight (lengthWidth));
            timeLabel.setBounds (area.removeFromLeft (timeWidth));
            nameLabel.setBounds (area);

            if (nameEditor != nullptr && ! nameEditor->isEditing())
                nameEditor->setBounds (nameLabel.getBounds());

            if (timeEditor != nullptr && ! timeEditor->isEditing())
                timeEditor->setBounds (timeLabel.getBounds());
        }

    private:
        MarkerListPanel& panel;
        const int markerId;

        bool selected = false;
        double startSeconds = 0.0;
        juce::String name;
        bool isRegion = false;
        bool hasScene = false;
        bool activeRegion = false;
        juce::Rectangle<int> sceneBounds;

        ClickLabel timeLabel, nameLabel, lengthLabel;
        BrandButton exportButton { {}, BrandButton::Style::Chip };
        juce::TextButton deleteButton;
        std::unique_ptr<InlineEditor> nameEditor;
        std::unique_ptr<InlineEditor> timeEditor;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Row)
    };

    //==============================================================================
    MarkerListPanel::MarkerListPanel (Session& sessionRef)
        : session (sessionRef)
    {
        statusLabel.setFont (brand::uiRegular (12.0f));
        statusLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        statusLabel.setJustificationType (juce::Justification::centredLeft);

        scenesToggle.setTooltip (tr (TextKey::Marker_SwitchScenesTooltip));
        scenesToggle.setColour (juce::ToggleButton::textColourId, brand::textSecondary);
        scenesToggle.setColour (juce::ToggleButton::tickColourId, brand::accent);
        scenesToggle.setColour (juce::ToggleButton::tickDisabledColourId, brand::border);
        scenesToggle.onClick = [this]
        {
            if (onSceneModeToggled != nullptr)
                onSceneModeToggled (scenesToggle.getToggleState());
        };
        addAndMakeVisible (scenesToggle);

        addMarkerButton.setTooltip (tr (TextKey::Marker_AddMarkerTooltip));
        makeRegionButton.setTooltip (tr (TextKey::Marker_MakeRegionTooltip));
        closeButton.setTooltip (tr (TextKey::Marker_CloseTooltip));

        addMarkerButton.onClick = [this] { addMarkerAtPlayhead(); };
        makeRegionButton.onClick = [this] { addRegionFromSelection(); };
        closeButton.onClick = [this] { if (onClose) onClose(); };

        for (auto* button : { &addMarkerButton, &makeRegionButton, &closeButton })
            addAndMakeVisible (*button);

        addAndMakeVisible (statusLabel);

        viewport.setViewedComponent (&content, false);
        viewport.setScrollBarsShown (true, false);
        addAndMakeVisible (viewport);

        // The rows REPLACE the mouse/keyboard path of this panel; the component itself
        // only takes the focus when nothing else does (Delete is gated on it).
        setWantsKeyboardFocus (true);

        session.addChangeListener (this);

        rebuildRows();
    }

    MarkerListPanel::~MarkerListPanel()
    {
        stopTimer();
        session.removeChangeListener (this);
    }

    void MarkerListPanel::visibilityChanged()
    {
        // The tick only drives the P3 gate, so a hidden panel costs nothing: no
        // session reads, no widgets to keep in step.
        if (isVisible())
        {
            updateRegionButton();
            startTimerHz (15);
        }
        else
        {
            cancelWindowGesture();
            stopTimer();
        }
    }

    void MarkerListPanel::setNoticeCallback (std::function<void (const juce::String&, bool)> callback)
    {
        onNotice = std::move (callback);
    }

    void MarkerListPanel::refresh()
    {
        rebuildRows();
    }

    void MarkerListPanel::clear()
    {
        rows.clear();
        rowComponents.clear();
        content.removeAllChildren();
        selectedId = 0;
        pendingSelectionIndex = -1;
        markersWithScene.clear();
        cachedSerial = session.getSessionSerial();
        cachedRevision = session.getMarkerRevision();

        layoutRows();
        updateRegionButton();
        repaint();
    }

    void MarkerListPanel::timerCallback()
    {
        if (stemsHandle != nullptr)
            stemsProgressValue = (double) stemsHandle->getProgress();

        // P3: the selection can appear/disappear without any session change message
        // (Shift+drag on the ruler), so the gate is re-evaluated on a cheap tick.
        if (isShowing())
        {
            updateRegionButton();
            syncSceneUi();
        }
    }

    void MarkerListPanel::syncSceneUi()
    {
        const auto mode = sceneModeProvider != nullptr && sceneModeProvider();
        const auto active = mode && activeRegionProvider != nullptr ? activeRegionProvider()
                                                                     : 0;
        const auto restored = sceneRestoredProvider != nullptr && sceneRestoredProvider();

        if (mode != showedSceneMode)
        {
            showedSceneMode = mode;
            scenesToggle.setToggleState (mode, juce::dontSendNotification);
            repaint();
        }

        if (restored != showedSceneRestored)
        {
            showedSceneRestored = restored;
            repaint();
        }

        if (active != showedActiveRegion)
        {
            showedActiveRegion = active;

            for (int i = 0; i < (int) rowComponents.size() && i < (int) rows.size(); ++i)
                if (rowComponents[(size_t) i] != nullptr)
                    rowComponents[(size_t) i]->setActiveRegion (rows[(size_t) i].markerId
                                                                == active);
        }
    }

    void MarkerListPanel::changeListenerCallback (juce::ChangeBroadcaster*)
    {
        // A hidden panel does no work at all: `refresh()` rebuilds it when it is shown
        // (and `markupButton` calls it on every show).
        if (! isVisible())
            return;

        // Same two keys as the timeline's cache: the session identity and the marker
        // revision (authoring, undo/redo — and close, which bumps the revision).
        if (session.getSessionSerial() == cachedSerial
            && session.getMarkerRevision() == cachedRevision)
            return;

        rebuildRows();
    }

    //==============================================================================
    void MarkerListPanel::paint (juce::Graphics& g)
    {
        g.fillAll (brand::bgPanel);
        g.setColour (brand::border);
        g.drawRect (getLocalBounds(), 1);

        auto title = getLocalBounds().reduced (14).removeFromTop (30);
        const auto modeActive = sceneModeProvider != nullptr && sceneModeProvider();

        if (modeActive)
        {
            const auto restored = sceneRestoredProvider != nullptr
                                  && sceneRestoredProvider();
            const auto chip = scenebadge::sceneModeChip (restored);
            const auto chipFont = brand::uiMedium (10.0f);
            const auto chipWidth = juce::jlimit (80, juce::jmax (80, title.getWidth() / 2),
                                                 juce::GlyphArrangement::getStringWidthInt (
                                                     chipFont, chip)
                                                     + 14);
            const auto chipRect = title.removeFromRight (chipWidth)
                                      .withSizeKeepingCentre (chipWidth, 16);
            g.setColour (brand::accent.withAlpha (0.18f));
            g.fillRoundedRectangle (chipRect.toFloat(), 3.0f);
            g.setColour (restored ? brand::accent : brand::textSecondary);
            g.setFont (chipFont);
            g.drawFittedText (chip, chipRect, juce::Justification::centred, 1);
            title.removeFromRight (8);
        }

        g.setColour (brand::textPrimary);
        g.setFont (brand::uiSemiBold (16.0f));
        g.drawText (tr (TextKey::Marker_Title), title, juce::Justification::centredLeft);

        // Column captions, aligned with the row columns.
        auto header = headerRow.reduced (4, 0);
        header.removeFromRight (deleteWidth);
        header.removeFromRight (exportWidth);
        header.removeFromRight (sceneWidth);
        const auto lengthArea = header.removeFromRight (lengthWidth);
        const auto timeArea = header.removeFromLeft (timeWidth);
        const auto nameArea = header;

        g.setColour (brand::textSecondary);
        g.setFont (brand::uiSemiBold (11.0f));
        g.drawText (tr (TextKey::Marker_ColTime), timeArea, juce::Justification::centredLeft, false);
        g.drawText (tr (TextKey::Marker_ColName), nameArea, juce::Justification::centredLeft, false);
        g.drawText (tr (TextKey::Marker_ColLength), lengthArea, juce::Justification::centredLeft, false);

        if (rows.empty())
        {
            g.setColour (brand::textTertiary);
            g.setFont (brand::uiRegular (12.0f));
            g.drawFittedText (tr (TextKey::Marker_EmptyList),
                              viewport.getBounds().reduced (6), juce::Justification::centredTop, 3);
        }
    }

    void MarkerListPanel::resized()
    {
        auto bounds = getLocalBounds().reduced (14);

        titleBounds = bounds.removeFromTop (30); // title (painted)

        auto actionRow = bounds.removeFromTop (30);
        addMarkerButton.setBounds (actionRow.removeFromLeft (120));
        actionRow.removeFromLeft (8);
        makeRegionButton.setBounds (actionRow.removeFromLeft (130));
        actionRow.removeFromLeft (12);
        scenesToggle.setBounds (actionRow.removeFromLeft (juce::jmin (210, actionRow.getWidth())));

        bounds.removeFromTop (8);
        headerRow = bounds.removeFromTop (16);
        bounds.removeFromTop (2);

        auto footer = bounds.removeFromBottom (30);
        bounds.removeFromBottom (6);
        closeButton.setBounds (footer.removeFromRight (90));
        footer.removeFromRight (10);
        statusLabel.setBounds (footer);

        viewport.setBounds (bounds);
        layoutRows();
    }

    bool MarkerListPanel::keyPressed (const juce::KeyPress& key)
    {
        if (key.getKeyCode() == juce::KeyPress::escapeKey
            && (titleDragActive || titleDragPending || resizing))
        {
            cancelWindowGesture();
            return true;
        }

        // P5: the decision is the pure `markers::shouldTakeDelete` (unit-tested): a
        // modified Delete (Cmd/Ctrl+Delete = remove track) is never taken, and with no
        // focus here or no selected row the key must reach the clip shortcuts unchanged.
        if (! rrs::markers::shouldTakeDelete (deleteKindFor (key),
                                              hasKeyboardFocus (true),
                                              selectedId != 0,
                                              inlineEditActive(),
                                              key.getModifiers().isAnyModifierKeyDown()))
            return false;

        removeMarkerById (selectedId);
        return true;
    }

    bool MarkerListPanel::isTitleDragPoint (juce::Point<int> position) const noexcept
    {
        // Empty title band and the column caption row: rows/buttons are children and
        // keep their own clicks.
        return overlaywin::hitTitle (titleBounds, position)
               || overlaywin::hitTitle (headerRow, position);
    }

    int MarkerListPanel::edgesAt (juce::Point<int> position) const noexcept
    {
        return overlaywin::hitEdges (getLocalBounds(), position);
    }

    juce::MouseCursor MarkerListPanel::cursorForEdges (int edges) noexcept
    {
        const bool left = (edges & overlaywin::edgeLeft) != 0;
        const bool right = (edges & overlaywin::edgeRight) != 0;
        const bool top = (edges & overlaywin::edgeTop) != 0;
        const bool bottom = (edges & overlaywin::edgeBottom) != 0;

        if ((left && top) || (right && bottom))
            return juce::MouseCursor::TopLeftCornerResizeCursor;

        if ((right && top) || (left && bottom))
            return juce::MouseCursor::TopRightCornerResizeCursor;

        if (left || right)
            return juce::MouseCursor::LeftRightResizeCursor;

        if (top || bottom)
            return juce::MouseCursor::UpDownResizeCursor;

        return juce::MouseCursor::NormalCursor;
    }

    void MarkerListPanel::cancelWindowGesture()
    {
        bool cancelledSomething = false;

        if (resizing)
        {
            resizing = false;
            cancelledSomething = true;

            if (onResizeRequest != nullptr)
                onResizeRequest (resizeStartX, resizeStartY, resizeStartWidth,
                                 resizeStartHeight, false, true);
        }

        titleDragPending = false;

        if (titleDragActive)
        {
            titleDragActive = false;
            cancelledSomething = true;

            if (onMoveEnd != nullptr)
                onMoveEnd (true);
        }

        if (cancelledSomething)
            setMouseCursor (juce::MouseCursor::NormalCursor);
    }

    void MarkerListPanel::mouseMove (const juce::MouseEvent& e)
    {
        if (! isEnabled())
        {
            setMouseCursor (juce::MouseCursor::NormalCursor);
            return;
        }

        if (titleDragActive)
        {
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);
            return;
        }

        const int edges = edgesAt (e.getPosition());

        if (edges != 0)
            setMouseCursor (cursorForEdges (edges));
        else if (isTitleDragPoint (e.getPosition()))
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        else
            setMouseCursor (juce::MouseCursor::NormalCursor);
    }

    void MarkerListPanel::mouseExit (const juce::MouseEvent&)
    {
        if (! resizing && ! titleDragActive)
            setMouseCursor (juce::MouseCursor::NormalCursor);
    }

    void MarkerListPanel::mouseDown (const juce::MouseEvent& e)
    {
        if (! isEnabled() || resizing || titleDragActive)
            return;

        const int edges = edgesAt (e.getPosition());

        if (edges != 0)
        {
            resizing = true;
            resizeEdges = edges;
            resizeStartX = getX();
            resizeStartY = getY();
            resizeStartWidth = getWidth();
            resizeStartHeight = getHeight();
            resizeStartScreenPos = e.getScreenPosition();
            setMouseCursor (cursorForEdges (resizeEdges));
            grabKeyboardFocus();
            return;
        }

        if (isTitleDragPoint (e.getPosition()))
        {
            titleDragPending = true;
            titleDragActive = false;
            titleDragStartScreenPos = e.getScreenPosition();
            grabKeyboardFocus();
        }
    }

    void MarkerListPanel::mouseDrag (const juce::MouseEvent& e)
    {
        if (resizing)
        {
            const auto screen = e.getScreenPosition();
            const int dx = screen.x - resizeStartScreenPos.x;
            const int dy = screen.y - resizeStartScreenPos.y;

            const auto resized = overlaywin::resizeBy (
                { resizeStartX, resizeStartY, resizeStartWidth, resizeStartHeight },
                resizeEdges, dx, dy, minWidth, minHeight);

            if (onResizeRequest != nullptr)
                onResizeRequest (resized.x, resized.y, resized.width, resized.height, false,
                                 false);

            return;
        }

        if (! titleDragPending && ! titleDragActive)
            return;

        const auto screen = e.getScreenPosition();

        if (! titleDragActive)
        {
            if (std::abs (screen.x - titleDragStartScreenPos.x) < overlaywin::dragThreshold
                && std::abs (screen.y - titleDragStartScreenPos.y) < overlaywin::dragThreshold)
                return;

            titleDragActive = true;
            titleDragPending = false;
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);

            if (onMoveBegin != nullptr)
                onMoveBegin();
        }

        if (onMoveDrag != nullptr)
            onMoveDrag (screen.x - titleDragStartScreenPos.x,
                        screen.y - titleDragStartScreenPos.y);
    }

    void MarkerListPanel::mouseUp (const juce::MouseEvent& e)
    {
        if (resizing)
        {
            resizing = false;

            if (onResizeRequest != nullptr)
                onResizeRequest (getX(), getY(), getWidth(), getHeight(), true, false);

            setMouseCursor (edgesAt (e.getPosition()) != 0
                                ? cursorForEdges (edgesAt (e.getPosition()))
                                : juce::MouseCursor::NormalCursor);
            return;
        }

        if (titleDragActive)
        {
            titleDragActive = false;
            titleDragPending = false;

            if (onMoveEnd != nullptr)
                onMoveEnd (false);
        }
        else
        {
            titleDragPending = false;
        }
    }

    //==============================================================================
    int MarkerListPanel::indexOfRow (int markerId) const
    {
        for (int i = 0; i < (int) rows.size(); ++i)
            if (rows[(size_t) i].markerId == markerId)
                return i;

        return -1;
    }

    bool MarkerListPanel::inlineEditActive() const
    {
        for (auto& row : rowComponents)
            if (row != nullptr && row->isEditing())
                return true;

        return false;
    }

    void MarkerListPanel::rebuildRows()
    {
        cachedSerial = session.getSessionSerial();
        cachedRevision = session.getMarkerRevision();

        std::vector<rrs::markers::Entry> entries;

        for (auto& marker : session.getMarkers())
        {
            rrs::markers::Entry entry;
            entry.markerId = marker.markerId;
            entry.name = marker.name;
            entry.isRegion = marker.isRegion;
            entry.startSeconds = marker.startSeconds;
            entry.endSeconds = marker.endSeconds;
            entries.push_back (std::move (entry));
        }

        rows = rrs::markers::buildRows (entries);

        // getMixScenes() is read here only (not in paint / menu checks).
        markersWithScene.clear();

        for (auto& info : session.getMixScenes())
            markersWithScene[info.markerId] = info.hasScene;

        // Selection survives a rebuild by ID; after a delete the marker that took the
        // removed row's place (or the new last row) is selected instead.
        if (pendingSelectionIndex >= 0)
        {
            if (! rows.empty())
            {
                const auto index = juce::jlimit (0, (int) rows.size() - 1, pendingSelectionIndex);
                selectedId = rows[(size_t) index].markerId;
            }
        }

        pendingSelectionIndex = -1;

        if (selectedId != 0 && indexOfRow (selectedId) < 0)
            selectedId = 0;

        for (auto& row : rowComponents)
            content.removeChildComponent (row.get());

        rowComponents.clear();
        const auto activeNow = (sceneModeProvider != nullptr && sceneModeProvider()
                                && activeRegionProvider != nullptr)
                                   ? activeRegionProvider()
                                   : 0;
        showedActiveRegion = activeNow;
        showedSceneMode = sceneModeProvider != nullptr && sceneModeProvider();
        showedSceneRestored = sceneRestoredProvider != nullptr && sceneRestoredProvider();
        scenesToggle.setToggleState (showedSceneMode, juce::dontSendNotification);

        for (auto& row : rows)
        {
            auto component = std::make_unique<Row> (*this, row.markerId);
            component->setData (row, isRowSelected (row.markerId),
                                row.isRegion && markerHasScene (row.markerId));
            component->setActiveRegion (row.markerId == activeNow);
            component->setExportEnabled (! renderingRegion);
            content.addAndMakeVisible (*component);
            rowComponents.push_back (std::move (component));
        }

        layoutRows();
        updateRegionButton();
        repaint();
    }

    void MarkerListPanel::layoutRows()
    {
        const int width = juce::jmax (200, viewport.getMaximumVisibleWidth());
        content.setSize (width, juce::jmax (1, (int) rowComponents.size() * rowHeight));

        auto area = content.getLocalBounds();

        for (auto& row : rowComponents)
            if (row != nullptr)
                row->setBounds (area.removeFromTop (rowHeight));
    }

    void MarkerListPanel::updateRegionButton()
    {
        const auto hasEdit = session.getEdit() != nullptr;
        const auto idle = ! renderingRegion;

        addMarkerButton.setEnabled (idle && hasEdit);
        makeRegionButton.setEnabled (idle && hasEdit
                                     && session.hasSelection()
                                     && rrs::markers::isUsableRegionSpan (
                                            session.getSelectionStartSeconds(),
                                            session.getSelectionEndSeconds(),
                                            session.getMarkerSampleRate()));
    }

    void MarkerListPanel::setRenderBusy (bool busy)
    {
        renderingRegion = busy;

        for (auto& row : rowComponents)
            if (row != nullptr)
                row->setExportEnabled (! busy);

        updateRegionButton();

        // The render reads the Edit on the message thread; the owner locks the session
        // around it (New/Open and the other export paths must not free it underneath).
        if (onRenderBusy != nullptr)
            onRenderBusy (busy);
    }

    void MarkerListPanel::exportRegion (int markerId)
    {
        if (renderingRegion)
            return;

        // Ask the owner BEFORE anything is planned (planning creates the folder): a
        // running export owns the Edit and its plugins.
        if (canStartRender != nullptr && ! canStartRender())
        {
            report (tr (TextKey::Marker_AnotherExportRunning), true);
            return;
        }

        if (session.getEdit() == nullptr)
        {
            report (tr (TextKey::Marker_OpenSessionBeforeExport), true);
            return;
        }

        // The exporter SKIPS a degenerate region (end <= start); the panel must say so
        // instead of claiming the row is a point marker, and the number it shows is the
        // position among the EXPORTABLE regions - exactly the `NN` in the file name.
        juce::StringArray warnings;
        const auto regions = rrs::regionexport::regionsFromSession (session, &warnings);
        int index = 0;

        for (int i = 0; i < (int) regions.size(); ++i)
            if (regions[(size_t) i].markerId == markerId)
                index = i + 1;

        if (index == 0)
        {
            bool isRegionRow = false;

            for (auto& marker : session.getMarkers())
                if (marker.markerId == markerId && marker.isRegion)
                    isRegionRow = true;

            if (isRegionRow)
            {
                // It exists as a region but has no span: report the exporter's own
                // warning when one was produced, else the plain reason.
                if (! warnings.isEmpty())
                    report (warnings[0], true);
                else
                    report (tr (TextKey::Marker_RegionEmptyCannotExport), true);
            }
            else
            {
                report (tr (TextKey::Marker_OnlyRegionExportable), true);
            }

            return;
        }

        // Same naming rule and same renderer as `--export-regions`: one code path.
        const auto outDir = rrs::regionexport::defaultOutDirectory (session);
        const auto plan = rrs::regionexport::planOne (regions[(size_t) (index - 1)], index,
                                                      outDir);

        setRenderBusy (true);
        report (tr (TextKey::Marker_ExportingRegion,
                    { { "n", juce::String (index) },
                      { "file", plan.destination.getFileName() } }));

        // Same mastering defaults as the main Export buttons (FR-MST-2) and the CLI.
        const auto outcome = rrs::regionexport::exportPlanned (session, { plan }, {}, -1,
                                                               rrs::defaultMastering());

        setRenderBusy (false);

        if (! outcome.errors.isEmpty())
        {
            report (outcome.errors[0], true);
            return;
        }

        if (! outcome.written.empty())
            report (tr (TextKey::Marker_ExportedWav,
                        { { "path", outcome.written.front().plan.destination.getFullPathName() } }));
    }

    //==============================================================================
    // Region export menu: mix (above) / raw multitrack / processed stems.
    void MarkerListPanel::showExportMenu (int markerId, juce::Component* anchor)
    {
        const bool hasScene = markerHasScene (markerId);
        const bool hasCopied = copiedSceneJson.isNotEmpty();

        juce::PopupMenu menu;
        menu.addItem (1, tr (TextKey::Marker_MenuExportMix));
        menu.addItem (2, tr (TextKey::Marker_MenuExportMultitrack));
        menu.addItem (3, tr (TextKey::Marker_MenuExportStems));
        menu.addSeparator();
        menu.addItem (10, tr (TextKey::Marker_MenuStoreScene));
        menu.addItem (11, tr (TextKey::Marker_MenuApplyScene), hasScene);
        menu.addItem (12, tr (TextKey::Marker_MenuClearScene), hasScene);
        menu.addSeparator();
        menu.addItem (13, tr (TextKey::Marker_MenuCopyScene), hasScene);
        menu.addItem (14, tr (TextKey::Marker_MenuPasteHere), hasCopied);
        menu.addItem (15, tr (TextKey::Marker_MenuPasteGroup), hasCopied);

        const bool isRegion = markerIsRegion (markerId);

        if (isRegion)
        {
            menu.addSeparator();
            menu.addItem (16, tr (TextKey::Marker_ApplySettingsToGroup), true);
            menu.addItem (17, tr (TextKey::Marker_ApplyChainToRegions), true);
            menu.addSeparator();
            menu.addItem (18, tr (TextKey::Fx_ApplySettingsTrack), true);
            menu.addItem (19, tr (TextKey::Fx_ApplyChainTrack), true);
        }

        juce::Component::SafePointer<MarkerListPanel> safe (this);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (anchor),
                            [safe, markerId] (int result)
                            {
                                if (safe == nullptr || result == 0)
                                    return;

                                if (result == 1)
                                    safe->exportRegion (markerId);
                                else if (result == 2)
                                    safe->exportMultitrackRegion (markerId);
                                else if (result == 3)
                                    safe->exportStemsRegion (markerId);
                                else if (result == 10)
                                    safe->storeCurrentMixAsScene (markerId);
                                else if (result == 11)
                                    safe->applySceneToRegion (markerId);
                                else if (result == 12)
                                    safe->clearSceneFromRegion (markerId);
                                else if (result == 13)
                                    safe->copySceneFromRegion (markerId);
                                else if (result == 14)
                                    safe->pasteSceneToRegion (markerId);
                                else if (result == 15)
                                    safe->pasteSceneToGroup (markerId);
                                else if (result == 16)
                                    safe->applyPluginSettingsToSameGroupFromRegion (markerId);
                                else if (result == 17)
                                    safe->applyChainToSelectedRegionsFromRegion (markerId);
                                else if (result == 18)
                                    safe->applySettingsToTrackFromRegion (markerId);
                                else if (result == 19)
                                    safe->applyChainToTrackFromRegion (markerId);
                            });
    }

    bool MarkerListPanel::regionSpan (int markerId, double& startSeconds, double& endSeconds) const
    {
        for (auto& marker : session.getMarkers())
            if (marker.markerId == markerId && marker.isRegion)
            {
                startSeconds = marker.startSeconds;
                endSeconds = marker.endSeconds;
                return endSeconds > startSeconds;
            }

        return false;
    }

    bool MarkerListPanel::exportsAllowed()
    {
        if (renderingRegion)
            return false;

        if (canStartRender != nullptr && ! canStartRender())
        {
            report (tr (TextKey::Marker_AnotherExportRunning), true);
            return false;
        }

        if (session.getEdit() == nullptr)
        {
            report (tr (TextKey::Marker_OpenSessionBeforeExport), true);
            return false;
        }

        return true;
    }

    bool MarkerListPanel::scenesAllowed()
    {
        if (renderingRegion || ! isEnabled())
        {
            report (tr (TextKey::Marker_RegionRenderInProgress), true);
            return false;
        }

        if (session.getEdit() == nullptr)
        {
            report (tr (TextKey::Marker_OpenSessionFirst), true);
            return false;
        }

        return true;
    }

    bool MarkerListPanel::markerHasScene (int markerId) const
    {
        const auto it = markersWithScene.find (markerId);
        return it != markersWithScene.end() && it->second;
    }

    juce::String MarkerListPanel::markerLabel (int markerId) const
    {
        for (auto& row : rows)
            if (row.markerId == markerId)
                return row.name;

        for (auto& marker : session.getMarkers())
            if (marker.markerId == markerId)
                return marker.name;

        return {};
    }

    void MarkerListPanel::storeCurrentMixAsScene (int markerId)
    {
        if (! scenesAllowed())
            return;

        juce::String json;
        juce::String error;
        juce::StringArray warnings;
        rrs::CaptureOptions captureOptions;
        captureOptions.fullChains = true;   // v3 exact scene snapshot (P1-2/P1-3)

        if (! session.captureMixStateAsRecipeJson (json, error, &warnings, captureOptions))
        {
            report (error.isNotEmpty() ? error : tr (TextKey::Marker_CaptureMixFailed),
                    true);
            return;
        }

        if (! session.setMixScene (markerId, json, error))
        {
            report (error, true);
            return;
        }

        rebuildRows();
        juce::String message = tr (TextKey::Marker_SceneStored, { { "name", markerLabel (markerId) } });

        if (! warnings.isEmpty())
            message << " " << warnings.joinIntoString (" ");

        report (message);

        if (onSceneActionDone != nullptr)
            onSceneActionDone();
    }

    void MarkerListPanel::applySceneToRegion (int markerId)
    {
        if (! scenesAllowed())
            return;

        juce::String error;
        juce::StringArray warnings;

        if (! session.applyMixSceneToSession (markerId, error, /*persist*/ true, &warnings))
        {
            report (error, true);
            return;
        }

        rebuildRows();
        juce::String message = tr (TextKey::Marker_SceneApplied, { { "name", markerLabel (markerId) } });

        if (! warnings.isEmpty())
            message << " " << warnings.joinIntoString (" ");

        report (message);

        if (onSceneActionDone != nullptr)
            onSceneActionDone();
    }

    void MarkerListPanel::clearSceneFromRegion (int markerId)
    {
        if (! scenesAllowed())
            return;

        juce::String error;

        if (! session.clearMixScene (markerId, error))
        {
            report (error, true);
            return;
        }

        rebuildRows();
        report (tr (TextKey::Marker_SceneCleared, { { "name", markerLabel (markerId) } }));

        if (onSceneActionDone != nullptr)
            onSceneActionDone();
    }

    void MarkerListPanel::copySceneFromRegion (int markerId)
    {
        if (! scenesAllowed())
            return;

        const auto json = session.getMixSceneRecipeJson (markerId);

        if (json.isEmpty())
        {
            report (tr (TextKey::Marker_NoSceneToCopy), true);
            return;
        }

        copiedSceneJson = json;
        copiedSceneMarkerId = markerId;
        copiedSceneLabel = markerLabel (markerId);
        report (tr (TextKey::Marker_SceneCopied, { { "name", copiedSceneLabel } }));
    }

    void MarkerListPanel::pasteSceneToRegion (int markerId)
    {
        if (! scenesAllowed())
            return;

        if (copiedSceneJson.isEmpty())
        {
            report (tr (TextKey::Marker_CopySceneFirst), true);
            return;
        }

        juce::String error;

        if (! session.setMixScene (markerId, copiedSceneJson, error))
        {
            report (error, true);
            return;
        }

        rebuildRows();
        report (tr (TextKey::Marker_ScenePasted, { { "name", markerLabel (markerId) } }));

        if (onSceneActionDone != nullptr)
            onSceneActionDone();
    }

    void MarkerListPanel::pasteSceneToGroup (int markerId)
    {
        if (! scenesAllowed())
            return;

        if (copiedSceneJson.isEmpty())
        {
            report (tr (TextKey::Marker_CopySceneFirst), true);
            return;
        }

        const auto groupKey = rrs::mixscene::regionGroupKey (markerLabel (markerId));

        if (groupKey.isEmpty())
        {
            report (tr (TextKey::Marker_NoGroupKey), true);
            return;
        }

        int pasted = 0;
        juce::String lastError;

        for (auto& row : rows)
        {
            if (! row.isRegion)
                continue;

            if (rrs::mixscene::regionGroupKey (row.name) != groupKey)
                continue;

            juce::String error;

            if (! session.setMixScene (row.markerId, copiedSceneJson, error))
            {
                lastError = error;
                continue;
            }

            ++pasted;
        }

        rebuildRows();

        if (lastError.isNotEmpty())
        {
            report (lastError, true);
            return;
        }

        report (tr (TextKey::Marker_PastedToRegions, { { "n", juce::String (pasted) } }));
    }

    //==============================================================================
    // P3-3: apply plugin settings / chain to scenes and to live tracks
    bool MarkerListPanel::markerIsRegion (int markerId) const
    {
        for (auto& row : rows)
            if (row.markerId == markerId)
                return row.isRegion;

        for (auto& marker : session.getMarkers())
            if (marker.markerId == markerId)
                return marker.isRegion;

        return false;
    }

    void MarkerListPanel::buildTrackPickList (juce::StringArray& labels,
                                              std::vector<int>& engineIndices,
                                              int& initialIndex) const
    {
        labels.clear();
        engineIndices.clear();
        initialIndex = -1;

        for (int i = 0; i < session.getNumAudioTracks(); ++i)
        {
            if (session.isMidiTrack (i))
                continue;

            auto name = session.getTrackName (i);

            if (name.isEmpty())
                name = tr (TextKey::Common_Track);

            labels.add (juce::String (i + 1) + ". " + name);
            engineIndices.push_back (i);
        }

        if (! engineIndices.empty())
            initialIndex = 0;
    }

    void MarkerListPanel::applyPluginSettingsToRegions (
        int sourceMarkerId, const plugintransfer::PluginSelector& selector,
        const std::vector<int>& targetMarkerIds)
    {
        if (! scenesAllowed())
            return;

        juce::String error;
        juce::StringArray warnings;
        plugintransfer::TransferReport transferReport;
        const bool ok = session.applyPluginSettingsToScenes (sourceMarkerId, targetMarkerIds,
                                                              selector, error, &warnings,
                                                              &transferReport);

        transferui::SceneApplyResult result;
        result.chain = false;
        result.ok = ok;
        result.applied = transferReport.applied;
        result.skipped = transferReport.skipped;
        result.incompatible = transferReport.incompatible;
        result.warnings = warnings;
        result.error = error;

        const auto message = transferui::sceneApplyStatus (result);

        if (! ok)
        {
            report (message, true);
            return;
        }

        rebuildRows();
        report (message, false);

        if (onSceneActionDone != nullptr)
            onSceneActionDone();
    }

    void MarkerListPanel::applyChainToRegions (int sourceMarkerId,
                                               const plugintransfer::ScopeAddress& scope,
                                               const std::vector<int>& targetMarkerIds)
    {
        if (! scenesAllowed())
            return;

        juce::String error;
        juce::StringArray warnings;
        plugintransfer::TransferReport transferReport;
        const bool ok = session.applyChainToScenes (sourceMarkerId, targetMarkerIds, scope,
                                                    error, &warnings, &transferReport);

        transferui::SceneApplyResult result;
        result.chain = true;
        result.ok = ok;
        result.applied = transferReport.applied;
        result.skipped = transferReport.skipped;
        result.incompatible = transferReport.incompatible;
        result.warnings = warnings;
        result.error = error;

        const auto message = transferui::sceneApplyStatus (result);

        if (! ok)
        {
            report (message, true);
            return;
        }

        rebuildRows();
        report (message, false);

        if (onSceneActionDone != nullptr)
            onSceneActionDone();
    }

    void MarkerListPanel::applyPluginSettingsToSameGroupFromRegion (int sourceMarkerId)
    {
        if (! scenesAllowed())
            return;

        std::vector<transferui::SceneRegionInfo> regions;
        juce::String sourceLabel;

        for (auto& info : session.getMixScenes())
        {
            regions.push_back ({ info.markerId, info.label, info.hasScene });

            if (info.markerId == sourceMarkerId)
                sourceLabel = info.label;
        }

        const auto targets = transferui::sameGroupTargets (regions, sourceMarkerId);

        if (targets.empty())
        {
            report (transferui::dialogEmpty(), true);
            return;
        }

        std::vector<transferui::SettingsChoice> choices;
        juce::String captureError;
        const auto numTracks = session.getNumAudioTracks();

        auto appendChoices = [&] (const juce::String& recipeJson, int originMarkerId,
                                  const juce::String& originLabel)
        {
            if (recipeJson.isEmpty())
                return true;

            mixrecipe::Recipe recipe;
            juce::String parseError;

            if (! mixrecipe::parseScene (recipeJson, numTracks, recipe, parseError))
            {
                if (captureError.isEmpty())
                    captureError = parseError;

                return false;
            }

            auto collected = transferui::collectSettingsChoices (recipe, originMarkerId,
                                                                 originLabel);
            choices.insert (choices.end(), std::make_move_iterator (collected.begin()),
                            std::make_move_iterator (collected.end()));
            return true;
        };

        appendChoices (session.getMixSceneRecipeJson (sourceMarkerId), sourceMarkerId,
                       transferui::originSceneLabel (sourceLabel));

        juce::String mixJson;
        CaptureOptions captureOptions;
        captureOptions.fullChains = true;

        if (session.captureMixStateAsRecipeJson (mixJson, captureError, nullptr, captureOptions))
            appendChoices (mixJson, 0, transferui::originCurrentMixLabel());

        if (choices.empty())
        {
            transferui::SceneApplyResult result;
            result.ok = false;
            result.error = captureError.isNotEmpty()
                               ? captureError
                               : juce::String (transferui::dialogEmpty());
            report (transferui::sceneApplyStatus (result), true);
            return;
        }

        juce::StringArray sourceLabels;
        juce::StringArray targetLabels;

        for (auto& choice : choices)
            sourceLabels.add (choice.label);

        for (auto& target : targets)
            targetLabels.add (target.label);

        auto dialog = std::make_unique<RegionApplyDialog> (
            transferui::dialogTitle(), transferui::dialogHint(), sourceLabels, targetLabels);
        juce::Component::SafePointer<MarkerListPanel> safe (this);

        dialog->onAccept = [safe, choices, targets] (int sourceIndex,
                                                     const std::vector<int>& targetIndices)
        {
            if (safe == nullptr || ! juce::isPositiveAndBelow (sourceIndex, (int) choices.size()))
                return;

            std::vector<int> markerIds;

            for (int index : targetIndices)
                if (juce::isPositiveAndBelow (index, (int) targets.size()))
                    markerIds.push_back (targets[(size_t) index].markerId);

            if (markerIds.empty())
                return;

            safe->applyPluginSettingsToRegions (choices[(size_t) sourceIndex].sourceMarkerId,
                                                choices[(size_t) sourceIndex].selector,
                                                markerIds);
        };

        juce::DialogWindow::LaunchOptions options;
        options.content.setOwned (dialog.release());
        options.dialogTitle = transferui::dialogTitle();
        options.dialogBackgroundColour = brand::bgPanel;
        options.componentToCentreAround = this;
        options.useNativeTitleBar = true;
        options.resizable = false;
        options.escapeKeyTriggersCloseButton = true;
        options.launchAsync();
    }

    void MarkerListPanel::applyChainToSelectedRegionsFromRegion (int sourceMarkerId)
    {
        if (! scenesAllowed())
            return;

        std::vector<transferui::SceneRegionInfo> regions;
        juce::String sourceLabel;

        for (auto& info : session.getMixScenes())
        {
            regions.push_back ({ info.markerId, info.label, info.hasScene });

            if (info.markerId == sourceMarkerId)
                sourceLabel = info.label;
        }

        const auto targets = transferui::otherSceneRegions (regions, sourceMarkerId);

        if (targets.empty())
        {
            report (transferui::dialogEmpty(), true);
            return;
        }

        std::vector<transferui::ChainChoice> choices;
        juce::String captureError;
        const auto numTracks = session.getNumAudioTracks();

        auto appendChoices = [&] (const juce::String& recipeJson, int originMarkerId,
                                  const juce::String& originLabel)
        {
            if (recipeJson.isEmpty())
                return true;

            mixrecipe::Recipe recipe;
            juce::String parseError;

            if (! mixrecipe::parseScene (recipeJson, numTracks, recipe, parseError))
            {
                if (captureError.isEmpty())
                    captureError = parseError;

                return false;
            }

            auto collected = transferui::collectChainChoices (recipe, originMarkerId,
                                                              originLabel);
            choices.insert (choices.end(), std::make_move_iterator (collected.begin()),
                            std::make_move_iterator (collected.end()));
            return true;
        };

        appendChoices (session.getMixSceneRecipeJson (sourceMarkerId), sourceMarkerId,
                       transferui::originSceneLabel (sourceLabel));

        juce::String mixJson;
        CaptureOptions captureOptions;
        captureOptions.fullChains = true;

        if (session.captureMixStateAsRecipeJson (mixJson, captureError, nullptr, captureOptions))
            appendChoices (mixJson, 0, transferui::originCurrentMixLabel());

        if (choices.empty())
        {
            transferui::SceneApplyResult result;
            result.ok = false;
            result.error = captureError.isNotEmpty()
                               ? captureError
                               : juce::String (transferui::dialogEmpty());
            report (transferui::sceneApplyStatus (result), true);
            return;
        }

        juce::StringArray sourceLabels;
        juce::StringArray targetLabels;

        for (auto& choice : choices)
            sourceLabels.add (choice.label);

        for (auto& target : targets)
            targetLabels.add (target.label);

        auto dialog = std::make_unique<RegionApplyDialog> (
            transferui::dialogTitle(), transferui::dialogHint(), sourceLabels, targetLabels);
        juce::Component::SafePointer<MarkerListPanel> safe (this);

        dialog->onAccept = [safe, choices, targets] (int sourceIndex,
                                                     const std::vector<int>& targetIndices)
        {
            if (safe == nullptr || ! juce::isPositiveAndBelow (sourceIndex, (int) choices.size()))
                return;

            std::vector<int> markerIds;

            for (int index : targetIndices)
                if (juce::isPositiveAndBelow (index, (int) targets.size()))
                    markerIds.push_back (targets[(size_t) index].markerId);

            if (markerIds.empty())
                return;

            safe->applyChainToRegions (choices[(size_t) sourceIndex].sourceMarkerId,
                                       choices[(size_t) sourceIndex].scope, markerIds);
        };

        juce::DialogWindow::LaunchOptions options;
        options.content.setOwned (dialog.release());
        options.dialogTitle = transferui::dialogTitle();
        options.dialogBackgroundColour = brand::bgPanel;
        options.componentToCentreAround = this;
        options.useNativeTitleBar = true;
        options.resizable = false;
        options.escapeKeyTriggersCloseButton = true;
        options.launchAsync();
    }

    void MarkerListPanel::applySettingsToTrackFromRegion (int sourceMarkerId)
    {
        if (! scenesAllowed())
            return;

        std::vector<transferui::SettingsChoice> choices;
        std::vector<juce::String> recipeJsons;
        juce::String captureError;
        const auto numTracks = session.getNumAudioTracks();
        juce::String sourceLabel;

        for (auto& info : session.getMixScenes())
            if (info.markerId == sourceMarkerId)
            {
                sourceLabel = info.label;
                break;
            }

        auto appendChoices = [&] (const juce::String& recipeJson, int originMarkerId,
                                  const juce::String& originLabel)
        {
            if (recipeJson.isEmpty())
                return true;

            mixrecipe::Recipe recipe;
            juce::String parseError;

            if (! mixrecipe::parseScene (recipeJson, numTracks, recipe, parseError))
            {
                if (captureError.isEmpty())
                    captureError = parseError;

                return false;
            }

            auto collected = transferui::collectSettingsChoices (recipe, originMarkerId,
                                                                 originLabel);

            for (auto& choice : collected)
            {
                choices.push_back (choice);
                recipeJsons.push_back (recipeJson);
            }

            return true;
        };

        appendChoices (session.getMixSceneRecipeJson (sourceMarkerId), sourceMarkerId,
                       transferui::originSceneLabel (sourceLabel));

        juce::String mixJson;
        CaptureOptions captureOptions;
        captureOptions.fullChains = true;

        if (session.captureMixStateAsRecipeJson (mixJson, captureError, nullptr, captureOptions))
            appendChoices (mixJson, 0, transferui::originCurrentMixLabel());

        if (choices.empty())
        {
            auto errorText = captureError;
            if (errorText.isEmpty()) errorText = "No source plugins.";
            report (transferui::pasteFailedStatus (errorText), true);
            return;
        }

        juce::StringArray sourceLabels;
        juce::StringArray trackLabels;
        std::vector<int> engineIndices;
        int initialTrack = -1;

        for (auto& choice : choices)
            sourceLabels.add (choice.label);

        buildTrackPickList (trackLabels, engineIndices, initialTrack);

        if (engineIndices.empty())
        {
            auto errorText = "No target track.";
            report (transferui::pasteFailedStatus (errorText), true);
            return;
        }

        auto dialog = std::make_unique<SourceTrackPickDialog> (
            tr (TextKey::Marker_ApplySettingsPickTrack), tr (TextKey::Transfer_PickTrackHint),
            sourceLabels, trackLabels, initialTrack);
        juce::Component::SafePointer<MarkerListPanel> safe (this);

        dialog->onAccept = [safe, choices, recipeJsons, engineIndices] (int sourceIndex,
                                                                        int trackIndex)
        {
            if (safe == nullptr || ! juce::isPositiveAndBelow (sourceIndex, (int) choices.size())
                || ! juce::isPositiveAndBelow (trackIndex, (int) engineIndices.size()))
                return;

            juce::String error;
            juce::StringArray warnings;
            const bool ok = safe->session.applyPluginSettingsRecipeToTrack (
                recipeJsons[(size_t) sourceIndex], choices[(size_t) sourceIndex].selector,
                engineIndices[(size_t) trackIndex], error, &warnings, true);

            if (! ok)
            {
                const auto message = transferui::pasteFailedStatus (
                    error.isNotEmpty() ? error : safe->session.getLastError());
                safe->report (message, true);
                return;
            }

            safe->report (transferui::appendWarnings (
                              transferui::pastedSettingsStatus (
                                  choices[(size_t) sourceIndex].label),
                              warnings),
                          ! warnings.isEmpty());
        };

        juce::DialogWindow::LaunchOptions options;
        options.content.setOwned (dialog.release());
        options.dialogTitle = tr (TextKey::Marker_ApplySettingsPickTrack);
        options.dialogBackgroundColour = brand::bgPanel;
        options.componentToCentreAround = this;
        options.useNativeTitleBar = true;
        options.resizable = false;
        options.escapeKeyTriggersCloseButton = true;
        options.launchAsync();
    }

    void MarkerListPanel::applyChainToTrackFromRegion (int sourceMarkerId)
    {
        if (! scenesAllowed())
            return;

        std::vector<transferui::ChainChoice> choices;
        std::vector<juce::String> recipeJsons;
        juce::String captureError;
        const auto numTracks = session.getNumAudioTracks();
        juce::String sourceLabel;

        for (auto& info : session.getMixScenes())
            if (info.markerId == sourceMarkerId)
            {
                sourceLabel = info.label;
                break;
            }

        auto appendChoices = [&] (const juce::String& recipeJson, int originMarkerId,
                                  const juce::String& originLabel)
        {
            if (recipeJson.isEmpty())
                return true;

            mixrecipe::Recipe recipe;
            juce::String parseError;

            if (! mixrecipe::parseScene (recipeJson, numTracks, recipe, parseError))
            {
                if (captureError.isEmpty())
                    captureError = parseError;

                return false;
            }

            auto collected = transferui::collectChainChoices (recipe, originMarkerId,
                                                              originLabel);

            for (auto& choice : collected)
            {
                choices.push_back (choice);
                recipeJsons.push_back (recipeJson);
            }

            return true;
        };

        appendChoices (session.getMixSceneRecipeJson (sourceMarkerId), sourceMarkerId,
                       transferui::originSceneLabel (sourceLabel));

        juce::String mixJson;
        CaptureOptions captureOptions;
        captureOptions.fullChains = true;

        if (session.captureMixStateAsRecipeJson (mixJson, captureError, nullptr, captureOptions))
            appendChoices (mixJson, 0, transferui::originCurrentMixLabel());

        if (choices.empty())
        {
            auto errorText = captureError;
            if (errorText.isEmpty()) errorText = "No source plugins.";
            report (transferui::pasteFailedStatus (errorText), true);
            return;
        }

        juce::StringArray sourceLabels;
        juce::StringArray trackLabels;
        std::vector<int> engineIndices;
        int initialTrack = -1;

        for (auto& choice : choices)
            sourceLabels.add (choice.label);

        buildTrackPickList (trackLabels, engineIndices, initialTrack);

        if (engineIndices.empty())
        {
            auto errorText = "No target track.";
            report (transferui::pasteFailedStatus (errorText), true);
            return;
        }

        auto dialog = std::make_unique<SourceTrackPickDialog> (
            tr (TextKey::Marker_ApplyChainPickTrack), tr (TextKey::Transfer_PickTrackHint),
            sourceLabels, trackLabels, initialTrack);
        juce::Component::SafePointer<MarkerListPanel> safe (this);

        dialog->onAccept = [safe, choices, recipeJsons, engineIndices] (int sourceIndex,
                                                                        int trackIndex)
        {
            if (safe == nullptr || ! juce::isPositiveAndBelow (sourceIndex, (int) choices.size())
                || ! juce::isPositiveAndBelow (trackIndex, (int) engineIndices.size()))
                return;

            juce::String error;
            juce::StringArray warnings;
            const bool ok = safe->session.applyChainRecipeToTrack (
                recipeJsons[(size_t) sourceIndex], choices[(size_t) sourceIndex].scope,
                engineIndices[(size_t) trackIndex], error, &warnings, true);

            if (! ok)
            {
                const auto message = transferui::pasteFailedStatus (
                    error.isNotEmpty() ? error : safe->session.getLastError());
                safe->report (message, true);
                return;
            }

            safe->report (transferui::appendWarnings (
                              transferui::pastedChainStatus (
                                  choices[(size_t) sourceIndex].label),
                              warnings),
                          ! warnings.isEmpty());
        };

        juce::DialogWindow::LaunchOptions options;
        options.content.setOwned (dialog.release());
        options.dialogTitle = tr (TextKey::Marker_ApplyChainPickTrack);
        options.dialogBackgroundColour = brand::bgPanel;
        options.componentToCentreAround = this;
        options.useNativeTitleBar = true;
        options.resizable = false;
        options.escapeKeyTriggersCloseButton = true;
        options.launchAsync();
    }

    void MarkerListPanel::exportMultitrackRegion (int markerId)
    {
        if (! exportsAllowed())
            return;

        double start = 0.0;
        double end = 0.0;

        if (! regionSpan (markerId, start, end))
        {
            report (tr (TextKey::Marker_RegionEmptyCannotExport), true);
            return;
        }

        if (chooseDirectory == nullptr)
        {
            report (tr (TextKey::Marker_ChooseFolderFirst), true);
            return;
        }

        juce::Component::SafePointer<MarkerListPanel> safe (this);

        chooseDirectory (tr (TextKey::Marker_ExportMultitrackFolder),
                         [safe, markerId] (const juce::File& directory)
                         {
                             if (safe != nullptr && directory != juce::File())
                                 safe->askTracksAndExport (markerId, directory, /*stems*/ false);
                         });
    }

    void MarkerListPanel::exportStemsRegion (int markerId)
    {
        if (! exportsAllowed())
            return;

        double start = 0.0;
        double end = 0.0;

        if (! regionSpan (markerId, start, end))
        {
            report (tr (TextKey::Marker_RegionEmptyCannotExport), true);
            return;
        }

        if (chooseDirectory == nullptr)
        {
            report (tr (TextKey::Marker_ChooseFolderFirst), true);
            return;
        }

        juce::Component::SafePointer<MarkerListPanel> safe (this);

        chooseDirectory (tr (TextKey::Marker_ExportStemsFolder),
                         [safe, markerId] (const juce::File& directory)
                         {
                             if (safe != nullptr && directory != juce::File())
                                 safe->askTracksAndExport (markerId, directory, /*stems*/ true);
                         });
    }

    void MarkerListPanel::askTracksAndExport (int markerId, const juce::File& directory, bool stems)
    {
        double start = 0.0;
        double end = 0.0;

        if (! regionSpan (markerId, start, end))
            return;

        juce::StringArray names;
        std::vector<bool> initial;
        std::vector<int> engineIndices;

        for (int i = 0; i < session.getNumAudioTracks(); ++i)
        {
            if (session.isMidiTrack (i) || session.isCueReturnTrack (i))
                continue;

            bool hasAudio = false;

            for (auto& clip : session.getClips (i))
                if (clip.isWave && clip.startSeconds < end
                    && clip.startSeconds + clip.lengthSeconds > start)
                {
                    hasAudio = true;
                    break;
                }

            const auto name = session.getTrackName (i);
            names.add (juce::String (i + 1) + ". " + (name.isNotEmpty() ? name : tr (TextKey::Common_Track)));
            initial.push_back (hasAudio);
            engineIndices.push_back (i);
        }

        if (names.isEmpty())
        {
            report (tr (TextKey::Marker_NoAudioTracksToExport), true);
            return;
        }

        auto dialog = std::make_unique<TrackSelectDialog> (names, initial);
        juce::Component::SafePointer<MarkerListPanel> safe (this);

        dialog->onAccept = [safe, engineIndices, markerId, directory, stems]
                           (const std::vector<int>& chosen)
        {
            if (safe == nullptr)
                return;

            std::vector<int> tracks;

            for (auto index : chosen)
                if (juce::isPositiveAndBelow (index, (int) engineIndices.size()))
                    tracks.push_back (engineIndices[(size_t) index]);

            if (tracks.empty())
            {
                safe->report (tr (TextKey::Marker_NoTracksSelected), true);
                return;
            }

            if (! safe->exportsAllowed())
                return;

            if (stems)
                safe->runStems (markerId, directory, tracks);
            else
                safe->runMultitrack (markerId, directory, tracks);
        };

        juce::DialogWindow::LaunchOptions options;
        options.content.setOwned (dialog.release());
        options.dialogTitle = stems ? tr (TextKey::Marker_DialogExportStems)
                                    : tr (TextKey::Marker_DialogExportMultitrack);
        options.dialogBackgroundColour = brand::bgPanel;
        options.componentToCentreAround = this;
        options.useNativeTitleBar = true;
        options.resizable = false;
        options.escapeKeyTriggersCloseButton = true;
        options.launchAsync();
    }

    void MarkerListPanel::runMultitrack (int markerId, const juce::File& directory,
                                         const std::vector<int>& tracks)
    {
        double start = 0.0;
        double end = 0.0;

        if (! regionSpan (markerId, start, end))
            return;

        setRenderBusy (true);
        report (tr (TextKey::Marker_ExportingMultitrack,
                    { { "n", juce::String ((int) tracks.size()) } }));

        session.clearMonitoringBypass();
        const auto outcome = rrs::multitrack::exportRange (session, directory, start, end,
                                                           tracks);

        setRenderBusy (false);

        if (! outcome.errors.isEmpty())
        {
            report (outcome.errors[0], true);
            return;
        }

        report (tr (TextKey::Marker_ExportedTracks,
                    { { "n", juce::String ((int) outcome.written.size()) },
                      { "path", directory.getFullPathName() } }));
    }

    void MarkerListPanel::runStems (int markerId, const juce::File& directory,
                                    const std::vector<int>& tracks)
    {
        double start = 0.0;
        double end = 0.0;

        if (! regionSpan (markerId, start, end) || session.getEdit() == nullptr)
            return;

        setRenderBusy (true);
        stemsProgressValue = 0.0;
        report (tr (TextKey::Marker_ExportingStems,
                    { { "n", juce::String ((int) tracks.size()) } }));

        rrs::StemsExport::Range range;
        range.startSeconds = start;
        range.endSeconds = end;

        // Apply the region's mix scene for the stems batch; the shared guard restores
        // the base mix on completion/cancel (and if the panel dies mid-render).
        auto sceneGuard = std::make_shared<rrs::regionexport::RegionSceneGuard> (session);
        juce::String sceneError;

        if (! sceneGuard->prepare (markerId, sceneError, /*applyScenes*/ true, /*persist*/ false))
        {
            setRenderBusy (false);
            report (sceneError, true);
            return;
        }

        juce::Component::SafePointer<MarkerListPanel> safe (this);

        session.clearMonitoringBypass();
        stemsHandle = rrs::StemsExport::start (
            *session.getEdit(), directory,
            [safe, sceneGuard] (bool ok, juce::File resultDirectory, int files,
                                juce::String error)
            {
                auto* self = safe.getComponent();

                if (self != nullptr)
                {
                    self->stemsHandle.reset();

                    if (self->stemsProgressWindow != nullptr)
                    {
                        self->stemsProgressWindow->exitModalState (0);
                        self->stemsProgressWindow.reset();
                    }
                }

                juce::String restoreError;
                const bool restored = sceneGuard->restore (restoreError);

                if (self == nullptr)
                    return;

                self->setRenderBusy (false);

                if (! restored)
                    self->report (restoreError, true);
                else if (ok)
                    self->report (tr (TextKey::Marker_ExportedStems,
                                      { { "n", juce::String (files) },
                                        { "path", resultDirectory.getFullPathName() } }));
                else
                    self->report (tr (TextKey::Marker_StemsFailed, { { "error", error } }), true);
            },
            /*includeMaster*/ false, tracks, range);

        if (stemsHandle != nullptr)
        {
            auto* progress = new juce::AlertWindow (tr (TextKey::Marker_DialogExportStems),
                                                    tr (TextKey::Marker_WritingStems),
                                                    juce::MessageBoxIconType::NoIcon);
            progress->addCustomComponent (new juce::ProgressBar (stemsProgressValue));
            progress->addButton (tr (TextKey::Common_Cancel), 0);

            juce::Component::SafePointer<MarkerListPanel> safeProgress (this);
            progress->enterModalState (true,
                juce::ModalCallbackFunction::create (
                    [safeProgress] (int)
                    {
                        if (safeProgress != nullptr && safeProgress->stemsHandle != nullptr)
                            safeProgress->stemsHandle->cancel();
                    }),
                false);

            stemsProgressWindow.reset (progress);
        }
    }

    void MarkerListPanel::report (const juce::String& message, bool isError)
    {
        statusLabel.setColour (juce::Label::textColourId,
                               isError ? brand::errorText : brand::textSecondary);
        statusLabel.setText (message, juce::dontSendNotification);

        if (onNotice != nullptr)
            onNotice (message, isError);
    }

    void MarkerListPanel::selectRow (int markerId)
    {
        if (selectedId == markerId)
            return;

        selectedId = markerId;

        for (int i = 0; i < (int) rowComponents.size() && i < (int) rows.size(); ++i)
            if (rowComponents[(size_t) i] != nullptr)
                rowComponents[(size_t) i]->setSelected (rows[(size_t) i].markerId == selectedId);
    }

    void MarkerListPanel::onRowClicked (int markerId)
    {
        const auto index = indexOfRow (markerId);

        if (index < 0)
            return;

        selectRow (markerId);

        // P6: the row moves the playhead (for a region, to its start).
        session.setPositionSeconds (rows[(size_t) index].startSeconds);

        // Live region scenes: a REGION row is an explicit switch target (the owner
        // switches only when the "Scenes follow regions" mode is ON).
        if (rows[(size_t) index].isRegion && onRegionRowSelected != nullptr)
            onRegionRowSelected (markerId);
    }

    //==============================================================================
    void MarkerListPanel::commitName (int markerId, const juce::String& raw)
    {
        const auto index = indexOfRow (markerId);

        if (index < 0)
            return;

        // P4: an unchanged long name (a cm label) is always accepted, so editing the
        // time of that row does not force a rename.
        const auto checked = rrs::markers::checkName (raw, rows[(size_t) index].name);

        if (! checked.ok)
        {
            report (checked.error, true);
            return; // nothing changed: the row keeps showing the stored name
        }

        if (! session.setMarkerName (markerId, checked.value))
            report (session.getLastError(), true);
    }

    void MarkerListPanel::commitTime (int markerId, const juce::String& raw)
    {
        if (indexOfRow (markerId) < 0)
            return;

        const auto parsed = rrs::markers::parseTime (raw);

        if (! parsed.ok)
        {
            report (parsed.error, true);
            return; // nothing changed: the stored time stays
        }

        if (! session.setMarkerTime (markerId, parsed.seconds))
            report (session.getLastError(), true);
    }

    void MarkerListPanel::deleteRow (int markerId)
    {
        removeMarkerById (markerId);
    }

    void MarkerListPanel::removeMarkerById (int markerId)
    {
        const auto index = indexOfRow (markerId);

        if (! session.removeMarker (markerId))
        {
            report (session.getLastError(), true);
            return;
        }

        pendingSelectionIndex = index;
        // Safe from a row's own button: `Button::mouseUp` keeps a deletion watcher, so
        // rebuilding (and destroying) the row inside its onClick is supported.
        rebuildRows();

        // The neighbour that took the removed row's place is selected; keep it in view
        // (only if the rebuilt list pushed it outside the window).
        if (selectedId != 0)
            ensureRowVisible (indexOfRow (selectedId));
    }

    void MarkerListPanel::ensureRowVisible (int rowIndex)
    {
        if (rowIndex < 0 || rowIndex >= (int) rowComponents.size())
            return;

        const auto rowTop = rowIndex * rowHeight;
        const auto rowBottom = rowTop + rowHeight;
        const auto viewTop = viewport.getViewPositionY();
        const auto viewHeight = viewport.getViewHeight();

        // F2: only when the row is OUTSIDE the window — otherwise every rebuild (a
        // rename, a time edit, a delete elsewhere) would scroll the list under the
        // operator.
        if (rowTop >= viewTop && rowBottom <= viewTop + viewHeight)
            return;

        const auto maxY = juce::jmax (0, content.getHeight() - viewHeight);
        viewport.setViewPosition (0, juce::jlimit (0, maxY, rowTop));
    }

    int MarkerListPanel::newestMarkerSince (const std::vector<int>& before) const
    {
        for (auto& row : rows)
            if (std::find (before.begin(), before.end(), row.markerId) == before.end())
                return row.markerId;

        return 0;
    }

    void MarkerListPanel::addMarkerAtPlayhead()
    {
        if (session.getEdit() == nullptr)
        {
            report (tr (TextKey::Common_NoOpenSession), true);
            return;
        }

        std::vector<int> before;

        for (auto& row : rows)
            before.push_back (row.markerId);

        // P2: a point marker at the playhead, clamped by the session.
        if (! session.addMarker (session.getPositionSeconds()))
        {
            report (session.getLastError(), true);
            return;
        }

        rebuildRows();

        if (const auto newId = newestMarkerSince (before); newId != 0)
        {
            selectRow (newId); // the new row is selected (P2)
            // F2: on a 3:30 concert the new marker is usually below the fold — scroll
            // it in, without moving the list when it is already visible.
            ensureRowVisible (indexOfRow (newId));
        }
    }

    void MarkerListPanel::addRegionFromSelection()
    {
        if (session.getEdit() == nullptr)
        {
            report (tr (TextKey::Common_NoOpenSession), true);
            return;
        }

        std::vector<int> before;

        for (auto& row : rows)
            before.push_back (row.markerId);

        // P3: exactly the selection the operator made (Shift+drag on the ruler).
        if (! session.addRegion (session.getSelectionStartSeconds(),
                                 session.getSelectionEndSeconds()))
        {
            report (session.getLastError(), true);
            return;
        }

        rebuildRows();

        if (const auto newId = newestMarkerSince (before); newId != 0)
        {
            selectRow (newId); // the new row is selected (P3)
            ensureRowVisible (indexOfRow (newId)); // F2: see addMarkerAtPlayhead
        }
    }
}
