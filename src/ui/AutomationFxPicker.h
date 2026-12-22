// raw-radio-studio — automation-lane FX parameter picker (P2-2d; UX_AUTOMATION §2.6).
//
// Custom overlay child (not a juce::PopupMenu: group headers, a check mark, a
// scrollbar and an empty state are required). The host (MainComponent) builds the
// groups from the Session catalogue, positions this component under the lane's
// `FX v` chip and consumes clicks/keys outside it. Purely visual + local
// interaction state; no Session access, no paint-time model reads.
//
// UI-only; never touches the audio thread.

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <optional>
#include <vector>

#include "BrandColours.h"
#include "BrandFonts.h"
#include "studio/PluginAutomationTarget.h"
#include "ui/UiText.h"

namespace rrs
{
    class AutomationFxPicker final : public juce::Component,
                                     public juce::TooltipClient
    {
    public:
        juce::String getTooltip() override
        {
            if (hoverRow >= 0 && hoverRow < (int) rowsByIndex.size())
                return rowsByIndex[(size_t) hoverRow].row.paramId;

            return {};
        }
        struct Row
        {
            juce::String label;
            juce::String paramId;
            pluginparam::Target target;
            bool selected = false;
        };

        struct Group
        {
            juce::String label;
            std::vector<Row> rows;
        };

        static constexpr int preferredWidth = 280;
        static constexpr int minWidth = 220;
        static constexpr int maxWidth = 320;
        static constexpr int maxHeight = 320;
        static constexpr int padding = 6;
        static constexpr int titleHeight = 22;
        static constexpr int groupHeight = 20;
        static constexpr int rowHeight = 24;
        static constexpr int scrollbarWidth = 8;

        AutomationFxPicker()
        {
            setWantsKeyboardFocus (true);
            setInterceptsMouseClicks (true, false);
        }

        std::function<void (const pluginparam::Target&)> onChoose;
        std::function<void()> onClose;

        /** Rebuilds the list; the first selected row (or the first row) gets the
            initial keyboard highlight and is scrolled into view. */
        void setContent (std::vector<Group> newGroups)
        {
            groups = std::move (newGroups);
            rowsByIndex.clear();
            indexByRow.clear();
            highlighted = -1;
            hoverRow = -1;
            pressedRow = -1;
            scrollOffset = 0;

            int rowCounter = 0;

            for (int g = 0; g < (int) groups.size(); ++g)
            {
                const auto& group = groups[(size_t) g];

                for (const auto& row : group.rows)
                {
                    rowsByIndex.push_back ({ g, row });
                    indexByRow.push_back (rowCounter);

                    if (highlighted < 0 && row.selected)
                        highlighted = rowCounter;

                    ++rowCounter;
                }
            }

            if (highlighted < 0 && ! rowsByIndex.empty())
                highlighted = 0;

            ensureHighlightVisible (false);
            repaint();
        }

        bool hasRows() const noexcept { return ! rowsByIndex.empty(); }

        // Test/diagnostic accessors (pure local state; no Session).
        int rowCountForTest() const noexcept { return (int) rowsByIndex.size(); }
        int highlightedIndexForTest() const noexcept { return highlighted; }
        int scrollOffsetForTest() const noexcept { return scrollOffset; }

        int contentListHeight() const noexcept
        {
            int h = 0;

            for (const auto& group : groups)
                h += groupHeight + (int) group.rows.size() * rowHeight;

            return h;
        }

        int viewportHeight() const noexcept
        {
            return juce::jlimit (48, maxHeight - 2 * padding - titleHeight, contentListHeight());
        }

        int preferredHeight() const noexcept
        {
            if (rowsByIndex.empty())
                return 2 * padding + titleHeight + 48;

            return 2 * padding + titleHeight + viewportHeight();
        }

        void resized() override
        {
            clampScroll();
        }

        void paint (juce::Graphics& g) override
        {
            const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
            g.setColour (brand::bgPanel);
            g.fillRoundedRectangle (bounds, 3.0f);
            g.setColour (brand::border);
            g.drawRoundedRectangle (bounds, 3.0f, 1.0f);

            auto inner = getLocalBounds().reduced (padding);

            g.setColour (brand::textSecondary);
            g.setFont (brand::uiSemiBold (10.0f));
            g.drawText (tr (TextKey::Auto_FxPickerTitle), inner.removeFromTop (titleHeight)
                                                              .withTrimmedLeft (2),
                        juce::Justification::centredLeft, true);

            if (rowsByIndex.empty())
            {
                g.setColour (brand::textTertiary);
                g.setFont (brand::uiRegular (11.0f));
                g.drawFittedText (tr (TextKey::Auto_FxPickerEmpty), inner.reduced (6, 2),
                                  juce::Justification::centred, 3);
                return;
            }

            const auto listArea = inner;
            g.saveState();
            g.reduceClipRegion (listArea);

            int y = listArea.getY() - scrollOffset;
            int rowCounter = 0;

            for (const auto& group : groups)
            {
                juce::Rectangle<int> headerRect (listArea.getX(), y, listArea.getWidth(),
                                                 groupHeight);
                g.setColour (brand::textSecondary);
                g.setFont (brand::uiSemiBold (10.0f));
                g.drawText (group.label, headerRect.withTrimmedLeft (2),
                            juce::Justification::centredLeft, true);
                y += groupHeight;

                if (&group != &groups.back())
                {
                    g.setColour (brand::border.withAlpha (0.5f));
                    g.fillRect (headerRect.getX(), y - 1, headerRect.getWidth(), 1);
                }
                else
                {
                    g.setColour (brand::border.withAlpha (0.5f));
                    g.fillRect (headerRect.getX(), headerRect.getY(),
                                headerRect.getWidth(), 1);
                }

                for (const auto& row : group.rows)
                {
                    const juce::Rectangle<int> rowRect (listArea.getX(), y, listArea.getWidth(),
                                                        rowHeight);
                    const bool hovered = rowCounter == hoverRow;
                    const bool highlightedRow = rowCounter == highlighted;

                    if (hovered || highlightedRow)
                    {
                        g.setColour (brand::bgElevated);
                        g.fillRect (rowRect);
                    }

                    if (row.selected)
                    {
                        // Vector check mark (~10 px, accent) on the left.
                        const float cx = (float) rowRect.getX() + 7.0f;
                        const float cy = (float) rowRect.getCentreY();
                        juce::Path check;
                        check.startNewSubPath (cx - 4.0f, cy);
                        check.lineTo (cx - 1.0f, cy + 3.0f);
                        check.lineTo (cx + 4.5f, cy - 3.5f);
                        g.setColour (brand::accent);
                        g.strokePath (check, juce::PathStrokeType (1.6f));
                    }

                    g.setColour (brand::textPrimary);
                    g.setFont (brand::uiRegular (12.0f));
                    g.drawText (row.label, rowRect.withTrimmedLeft (16).withTrimmedRight (8),
                                juce::Justification::centredLeft, true);
                    y += rowHeight;
                    ++rowCounter;
                }
            }

            g.restoreState();

            // Scrollbar (8 px) when the content is taller than the viewport.
            const int viewport = listArea.getHeight();
            const int content = contentListHeight();

            if (content > viewport && viewport > 0)
            {
                const auto track = juce::Rectangle<int> (listArea.getRight() - scrollbarWidth,
                                                         listArea.getY(), scrollbarWidth,
                                                         viewport);
                g.setColour (brand::bgTertiary);
                g.fillRect (track);
                g.setColour (brand::border);
                g.drawRect (track, 1);

                const int thumbHeight = juce::jmax (16, viewport * viewport / content);
                const int maxScroll = juce::jmax (1, content - viewport);
                const int thumbY = track.getY()
                                   + (int) ((juce::int64) scrollOffset * (viewport - thumbHeight)
                                            / maxScroll);
                g.setColour (brand::textTertiary);
                g.fillRect (track.getX() + 1, thumbY, scrollbarWidth - 2, thumbHeight);
            }
        }

        void mouseMove (const juce::MouseEvent& e) override
        {
            const int row = rowAt (e.getPosition());

            if (row != hoverRow)
            {
                hoverRow = row;
                repaint();
            }
        }

        void mouseExit (const juce::MouseEvent&) override
        {
            if (hoverRow >= 0)
            {
                hoverRow = -1;
                repaint();
            }
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            pressedRow = rowAt (e.getPosition());

            if (pressedRow >= 0)
            {
                highlighted = pressedRow;
                repaint();
            }
        }

        void mouseUp (const juce::MouseEvent& e) override
        {
            const int row = rowAt (e.getPosition());

            if (pressedRow >= 0 && row == pressedRow)
                chooseRow (row);

            pressedRow = -1;
        }

        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override
        {
            const int viewport = viewportHeight();

            if (contentListHeight() <= viewport)
                return;

            const int delta = (int) std::lround ((double) -wheel.deltaY
                                                 * (double) juce::jmax (1, rowHeight * 2));
            setScrollOffset (scrollOffset + delta);
        }

        bool keyPressed (const juce::KeyPress& key) override
        {
            return handleKey (key);
        }

        bool handleKey (const juce::KeyPress& key)
        {
            const int code = key.getKeyCode();

            if (code == juce::KeyPress::escapeKey)
            {
                if (onClose != nullptr)
                    onClose();

                return true;
            }

            if (code == juce::KeyPress::returnKey)
            {
                if (highlighted >= 0)
                    chooseRow (highlighted);

                return true;
            }

            if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)
            {
                if (rowsByIndex.empty())
                    return true;

                const int step = code == juce::KeyPress::downKey ? 1 : -1;
                highlighted = juce::jlimit (0, (int) rowsByIndex.size() - 1,
                                            (highlighted < 0 ? 0 : highlighted) + step);
                ensureHighlightVisible (true);
                repaint();
                return true;
            }

            return false;
        }

        /** Ensures the row's list slot is inside the scrolled viewport. */
        void ensureHighlightVisible (bool repaintNow)
        {
            const int viewport = viewportHeight();
            const int content = contentListHeight();

            if (viewport <= 0 || content <= viewport || highlighted < 0)
            {
                if (repaintNow)
                    repaint();

                return;
            }

            int local = highlighted;
            int offsetY = 0;

            for (const auto& group : groups)
            {
                if (local < (int) group.rows.size())
                {
                    const int rowTop = offsetY + groupHeight + local * rowHeight;
                    const int rowBottom = rowTop + rowHeight;

                    if (rowTop < scrollOffset)
                        scrollOffset = rowTop;
                    else if (rowBottom > scrollOffset + viewport)
                        scrollOffset = rowBottom - viewport;

                    break;
                }

                local -= (int) group.rows.size();
                offsetY += groupHeight + (int) group.rows.size() * rowHeight;
            }

            setScrollOffset (scrollOffset);

            if (repaintNow)
                repaint();
        }

    private:
        struct RowRef
        {
            int groupIndex = 0;
            Row row;
        };

        juce::Rectangle<int> listAreaBounds() const
        {
            return getLocalBounds().reduced (padding).withTrimmedTop (titleHeight);
        }

        int rowAt (juce::Point<int> p) const
        {
            const auto list = listAreaBounds();

            if (! list.contains (p))
                return -1;

            int y = list.getY() - scrollOffset;
            int rowCounter = 0;

            for (const auto& group : groups)
            {
                y += groupHeight;

                for (int i = 0; i < (int) group.rows.size(); ++i)
                {
                    const juce::Rectangle<int> rowRect (list.getX(), y,
                                                        list.getWidth() - scrollbarWidth,
                                                        rowHeight);

                    if (rowRect.contains (p))
                        return rowCounter;

                    y += rowHeight;
                    ++rowCounter;
                }
            }

            return -1;
        }

        void chooseRow (int rowIndex)
        {
            if (rowIndex < 0 || rowIndex >= (int) rowsByIndex.size())
                return;

            const auto target = rowsByIndex[(size_t) rowIndex].row.target;

            if (onChoose != nullptr)
                onChoose (target);
        }

        void setScrollOffset (int newOffset)
        {
            const int viewport = viewportHeight();
            const int maxOffset = juce::jmax (0, contentListHeight() - viewport);
            const int clamped = juce::jlimit (0, maxOffset, newOffset);

            if (clamped != scrollOffset)
            {
                scrollOffset = clamped;
                repaint();
            }
        }

        void clampScroll()
        {
            setScrollOffset (scrollOffset);
        }

        std::vector<Group> groups;
        std::vector<RowRef> rowsByIndex;
        std::vector<int> indexByRow;
        int highlighted = -1;
        int hoverRow = -1;
        int pressedRow = -1;
        int scrollOffset = 0;
    };
}
