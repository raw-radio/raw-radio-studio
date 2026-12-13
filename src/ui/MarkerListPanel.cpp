// raw-radio-studio — Markup panel: the marker/region list (Epic 9 markup).
//
// See MarkerListPanel.h for the P1–P6 contract. This file is GUI only: it never
// reads the session in `paint` (rows are rebuilt in `rebuildRows`), never touches
// the audio thread, and every state change goes through `Session`'s authoring
// calls, so each action is one undo step there.

#include "MarkerListPanel.h"

#include <algorithm>

#include "ui/BrandColours.h"
#include "ui/BrandFonts.h"

#include "studio/Session.h"

namespace rrs
{
    namespace
    {
        constexpr int rowHeight = 30;
        constexpr int timeWidth = 120;
        constexpr int lengthWidth = 110;
        constexpr int deleteWidth = 28;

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
            timeLabel.setTooltip ("Click to edit the time (MM:SS.mmm). Enter applies, Esc cancels.");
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
            nameLabel.setTooltip ("Click to rename (a new name is at most 64 characters; "
                                  "an unchanged longer cm label is kept as-is). "
                                  "Enter applies, Esc cancels.");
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
            lengthLabel.setTooltip ("Region length (a point marker has none)");
            lengthLabel.onClick = [this]
            {
                grabKeyboardFocus();
                panel.onRowClicked (markerId);
            };
            addAndMakeVisible (lengthLabel);

            deleteButton.setButtonText ("x");
            deleteButton.setTooltip ("Delete this marker/region (one undo step)");
            deleteButton.setColour (juce::TextButton::textColourOffId, brand::textSecondary);
            deleteButton.onClick = [this] { panel.deleteRow (markerId); };
            addAndMakeVisible (deleteButton);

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
            grabKeyboardFocus();
            panel.onRowClicked (markerId);
        }

        /** Copies one model row into the widgets (called on every rebuild). */
        void setData (const rrs::markers::Row& data, bool shouldBeSelected)
        {
            startSeconds = data.startSeconds;
            name = data.name;

            timeLabel.setText (data.timeText, juce::dontSendNotification);
            nameLabel.setText (data.name, juce::dontSendNotification);
            lengthLabel.setText (data.lengthText, juce::dontSendNotification);

            setSelected (shouldBeSelected);
        }

        void setSelected (bool shouldBeSelected)
        {
            if (selected == shouldBeSelected)
                return;

            selected = shouldBeSelected;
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

            g.setColour (brand::border.withAlpha (0.6f));
            g.fillRect (0, getHeight() - 1, getWidth(), 1);
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (4, 2);
            deleteButton.setBounds (area.removeFromRight (deleteWidth));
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

        ClickLabel timeLabel, nameLabel, lengthLabel;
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

        addMarkerButton.setTooltip ("Add a point marker at the playhead");
        makeRegionButton.setTooltip ("Make a region from the current selection "
                                     "(Shift-drag on the ruler to select)");
        closeButton.setTooltip ("Close the markup panel");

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
        cachedSerial = session.getSessionSerial();
        cachedRevision = session.getMarkerRevision();

        layoutRows();
        updateRegionButton();
        repaint();
    }

    void MarkerListPanel::timerCallback()
    {
        // P3: the selection can appear/disappear without any session change message
        // (Shift+drag on the ruler), so the gate is re-evaluated on a cheap tick.
        if (isShowing())
            updateRegionButton();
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

        g.setColour (brand::textPrimary);
        g.setFont (brand::uiSemiBold (16.0f));
        const auto title = getLocalBounds().reduced (14).removeFromTop (30);
        g.drawText ("Markers & regions", title, juce::Justification::centredLeft);

        // Column captions, aligned with the row columns.
        auto header = headerRow.reduced (4, 0);
        header.removeFromRight (deleteWidth);
        const auto lengthArea = header.removeFromRight (lengthWidth);
        const auto timeArea = header.removeFromLeft (timeWidth);
        const auto nameArea = header;

        g.setColour (brand::textSecondary);
        g.setFont (brand::uiSemiBold (11.0f));
        g.drawText ("Time", timeArea, juce::Justification::centredLeft, false);
        g.drawText ("Name", nameArea, juce::Justification::centredLeft, false);
        g.drawText ("Length", lengthArea, juce::Justification::centredLeft, false);

        if (rows.empty())
        {
            g.setColour (brand::textTertiary);
            g.setFont (brand::uiRegular (12.0f));
            g.drawFittedText ("No markers yet. \"Add marker\" places one at the playhead; "
                              "\"Make region\" turns the current selection into a region.",
                              viewport.getBounds().reduced (6), juce::Justification::centredTop, 3);
        }
    }

    void MarkerListPanel::resized()
    {
        auto bounds = getLocalBounds().reduced (14);

        bounds.removeFromTop (30); // title (painted)

        auto actionRow = bounds.removeFromTop (30);
        addMarkerButton.setBounds (actionRow.removeFromLeft (120));
        actionRow.removeFromLeft (8);
        makeRegionButton.setBounds (actionRow.removeFromLeft (130));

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
        for (auto& row : rows)
        {
            auto component = std::make_unique<Row> (*this, row.markerId);
            component->setData (row, isRowSelected (row.markerId));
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

        addMarkerButton.setEnabled (hasEdit);
        makeRegionButton.setEnabled (hasEdit
                                     && session.hasSelection()
                                     && rrs::markers::isUsableRegionSpan (
                                            session.getSelectionStartSeconds(),
                                            session.getSelectionEndSeconds(),
                                            session.getMarkerSampleRate()));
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
            report ("No open session.", true);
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
            report ("No open session.", true);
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
