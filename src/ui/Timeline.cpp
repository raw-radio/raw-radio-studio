// raw-radio-studio — basic clickable timeline + playhead (see Timeline.h).

#include "Timeline.h"

#include "TimelineMapping.h"

#include "BrandColours.h"
#include "BrandFonts.h"
#include "ui/UiText.h"

#include <cmath>

namespace rrs
{
    Timeline::Timeline (Session& sessionRef)
        : session (sessionRef)
    {
        setTooltip (tr (TextKey::Timeline_Tooltip));
        // Esc must reach the ruler while a marker drag is open (it cancels the
        // gesture); every key the ruler does not use still bubbles to the
        // arrangement, so Space/F/Home keep working while the ruler has focus.
        setWantsKeyboardFocus (true);
    }

    namespace
    {
        TextKey snapChipKey (bool enabled, double seconds) noexcept
        {
            if (! enabled)
                return TextKey::Timeline_SnapChipOff;

            if (std::abs (seconds - 0.1) <= 1.0e-9)
                return TextKey::Timeline_SnapChipTenth;
            if (std::abs (seconds - 1.0) <= 1.0e-9)
                return TextKey::Timeline_SnapChipSecond;

            return TextKey::Timeline_SnapChipQuarter;
        }
    }

    void Timeline::setControls (ControlsState state)
    {
        controls = state;
    }

    juce::String Timeline::controlTooltip (ruler_controls::Part part) const
    {
        switch (part)
        {
            case ruler_controls::Part::zoomOut: return tr (TextKey::Timeline_ZoomOutTip);
            case ruler_controls::Part::fit:     return tr (TextKey::Timeline_ZoomFitTip);
            case ruler_controls::Part::zoomIn:  return tr (TextKey::Timeline_ZoomInTip);
            case ruler_controls::Part::snap:    return tr (TextKey::Timeline_SnapTooltip);
            case ruler_controls::Part::none:
            default:                            return tr (TextKey::Timeline_Tooltip);
        }
    }

    //==============================================================================
    int Timeline::xForTime (double seconds, rrs::timeline_view::Window window,
                            juce::Rectangle<int> area) noexcept
    {
        return timeline_view::xForTime (seconds, window, area);
    }

    double Timeline::timeForX (int x, rrs::timeline_view::Window window,
                               juce::Rectangle<int> area) noexcept
    {
        return timeline_view::timeForX (x, window, area);
    }

    void Timeline::setWindow (rrs::timeline_view::Window newWindow)
    {
        window = newWindow;
    }

    void Timeline::setMarkers (std::vector<rrs::markers::MarkerSpan> markersToDraw)
    {
        markers = std::move (markersToDraw);
    }

    //==============================================================================
    void Timeline::seekFromX (int x)
    {
        if (! isEnabled() || session.getEdit() == nullptr)
            return;

        session.setPositionSeconds (timeForX (x, window, getLocalBounds()));
        repaint();
    }

    //==============================================================================
    // Marker gestures on the ruler (owner decision 2026-12-14): a point marker's flag
    // drags it, a region's edge resizes it and a region's body moves it. Lanes keep
    // their clip gestures; a click that never moves still seeks.
    void Timeline::startMarkerPress (const rrs::markers::Hit& hit, const juce::MouseEvent& e)
    {
        if (! isEnabled() || ! juce::isPositiveAndBelow (hit.index, (int) markers.size()))
            return;

        const auto& span = markers[(size_t) hit.index];

        // No engine ID means nothing to author: behave like a click on empty ruler.
        if (span.markerId <= 0)
            return;

        // Which edge the pointer grabbed: the flag/a region's start track the start,
        // an end edge tracks the end, a region body tracks the start (it moves).
        const auto edgeSeconds = hit.kind == rrs::markers::Hit::Kind::regionEnd
                                     ? span.endSeconds
                                     : span.startSeconds;

        markerPress = MarkerPress {};
        markerPress.hit = hit;
        markerPress.markerId = span.markerId;
        markerPress.originalStart = span.startSeconds;
        markerPress.originalEnd = span.endSeconds;
        markerPress.downX = e.getPosition().x;

        // The grab zone is 5 px wide, so the press is almost never exactly on the
        // flag/edge: keep that distance, or the first update would teleport the
        // marker under the cursor by up to 5 px.
        markerPress.grabOffsetSeconds = rrs::markers::grabOffsetSeconds (
            edgeSeconds, window, getLocalBounds(), markerPress.downX);
    }

    void Timeline::dragMarkerTo (int x)
    {
        if (! isEnabled())
            return;

        const auto bounds = getLocalBounds();
        const auto time = rrs::markers::draggedSeconds (x, window, bounds,
                                                        markerPress.grabOffsetSeconds);

        switch (markerPress.hit.kind)
        {
            case rrs::markers::Hit::Kind::pointFlag:
                // A point is one sample long: the session ignores the end.
                session.updateMarkerDrag (time, time);
                break;

            case rrs::markers::Hit::Kind::regionStart:
                // Resize the start edge: the end stays exactly where the press found it.
                session.updateMarkerDrag (time, markerPress.originalEnd);
                break;

            case rrs::markers::Hit::Kind::regionEnd:
                session.updateMarkerDrag (markerPress.originalStart, time);
                break;

            case rrs::markers::Hit::Kind::regionBody:
            {
                // Move: the length the press found is preserved.
                const auto length = markerPress.originalEnd - markerPress.originalStart;

                session.updateMarkerDrag (time, time + length);
                break;
            }

            case rrs::markers::Hit::Kind::none:
                break;
        }

        repaint();
    }

    void Timeline::finishMarkerPress (bool commit)
    {
        if (! markerPress.active())
        {
            markerPress = MarkerPress {};
            return;
        }

        const auto press = markerPress;
        markerPress = MarkerPress {};

        if (press.dragging)
        {
            // One save + one audit entry for the whole drag (or the rollback of its
            // one transaction when the gesture was cancelled). A ruler that went
            // disabled mid-gesture cancels instead of persisting the drag.
            session.endMarkerDrag (commit && isEnabled());
            repaint();
            return;
        }

        if (! commit)
        {
            repaint();
            return;
        }

        // A click without movement: seek to the grabbed marker edge, exactly like
        // the click-to-seek the ruler always had. A region BODY click is a plain
        // seek at the pointer (nothing was grabbed that could be jumped to).
        switch (press.hit.kind)
        {
            case rrs::markers::Hit::Kind::pointFlag:
            case rrs::markers::Hit::Kind::regionStart:
                session.setPositionSeconds (press.originalStart);
                break;

            case rrs::markers::Hit::Kind::regionEnd:
                session.setPositionSeconds (press.originalEnd);
                break;

            default:
                seekFromX (press.downX);
                break;
        }

        repaint();
    }

    //==============================================================================
    void Timeline::mouseDown (const juce::MouseEvent& e)
    {
        // Esc must reach the ruler while a drag is open. A component that is not on
        // screen yet (headless tests) has no focus to take.
        if (isShowing())
            grabKeyboardFocus();

        // A stale gesture (no mouse-up, e.g. the window lost the pointer) is closed
        // before a new one starts, so the session can never be left mid-transaction.
        // ONLY a started drag owns a session transaction — a press that never moved
        // must not call `endMarkerDrag`, or it raises a phantom "no marker drag is in
        // progress" into the status line for nothing.
        if (markerPress.active())
        {
            if (markerPress.dragging)
                session.endMarkerDrag (true);

            markerPress = MarkerPress {};
        }

        // Epic 8 phase 4: the painted right-cluster controls (`[-][Fit][+]` and the
        // snap chip) own their rects. A click on them never seeks/scrubs, and a
        // disabled zoom button consumes the click instead of starting a seek.
        if (isEnabled() && session.getEdit() != nullptr)
        {
            const auto controlsLayout = ruler_controls::layout (getLocalBounds());
            const auto part = ruler_controls::hitTest (controlsLayout, e.getPosition());

            if (part != ruler_controls::Part::none)
            {
                scrubbing = false;
                selecting = false;

                if (part == ruler_controls::Part::snap)
                {
                    if (onSnapClicked)
                        onSnapClicked (e.mods.isPopupMenu(),
                                       localPointToGlobal (e.getPosition()));
                }
                else if (! e.mods.isPopupMenu())
                {
                    if (part == ruler_controls::Part::zoomOut && controls.canZoomOut
                        && onZoomOut)
                        onZoomOut();
                    else if (part == ruler_controls::Part::fit && onZoomFit)
                        onZoomFit();
                    else if (part == ruler_controls::Part::zoomIn && controls.canZoomIn
                             && onZoomIn)
                        onZoomIn();
                }

                return;
            }
        }

        // A plain press ON a marker remembers it: it becomes a seek on mouse-up and a
        // move/resize as soon as the pointer travels past the drag threshold. Shift is
        // checked FIRST so the export selection (FR-EXP-2) always works, marker under
        // the pointer or not.
        if (isEnabled() && ! e.mods.isShiftDown() && session.getEdit() != nullptr)
        {
            const auto hit = rrs::markers::hitTest (markers, window, getLocalBounds(),
                                                   e.getPosition().x);

            if (hit.isMarker())
            {
                startMarkerPress (hit, e);

                if (markerPress.active())
                {
                    scrubbing = false;
                    selecting = false;
                    return;
                }
            }
        }

        // Shift-drag creates an export region (FR-EXP-2); a plain click keeps
        // the existing scrub/seek behaviour and clears any stale selection.
        if (e.mods.isShiftDown())
        {
            selecting = true;
            selectAnchorSeconds = timeForX (e.getPosition().x, window, getLocalBounds());
            session.setSelectionSeconds (selectAnchorSeconds, selectAnchorSeconds);
        }
        else
        {
            selecting = false;
            session.clearSelection();
            scrubbing = true;
            seekFromX (e.getPosition().x);
        }

        repaint();
    }

    void Timeline::mouseDrag (const juce::MouseEvent& e)
    {
        if (markerPress.active())
        {
            // Defensive, like `seekFromX`: a ruler that was disabled under the gesture
            // must not keep editing — close its transaction by CANCELING it.
            if (! isEnabled())
            {
                if (markerPress.dragging)
                    session.endMarkerDrag (false);

                markerPress = MarkerPress {};
                return;
            }

            if (! markerPress.dragging)
            {
                if (std::abs (e.getPosition().x - markerPress.downX) < dragThresholdPx)
                    return;   // still a click: nothing was written, nothing moved

                // One transaction for the gesture; a refusal (the marker vanished
                // under the press) leaves this as a plain click.
                if (! session.beginMarkerDrag (markerPress.markerId,
                                               markerPress.hit.kind
                                                   == rrs::markers::Hit::Kind::regionEnd))
                {
                    markerPress = MarkerPress {};
                    return;
                }

                markerPress.dragging = true;
            }

            dragMarkerTo (e.getPosition().x);
            return;
        }

        if (selecting)
        {
            session.setSelectionSeconds (selectAnchorSeconds,
                                         timeForX (e.getPosition().x, window, getLocalBounds()));
            repaint();
            return;
        }

        if (scrubbing)
            seekFromX (e.getPosition().x);
    }

    void Timeline::mouseUp (const juce::MouseEvent&)
    {
        if (markerPress.active())
        {
            finishMarkerPress (true);
            scrubbing = false;
            selecting = false;
            return;
        }

        scrubbing = false;
        selecting = false;
    }

    void Timeline::mouseMove (const juce::MouseEvent& e)
    {
        // Epic 8 phase 4: hover feedback + tooltip for the ruler controls.
        const auto controlsLayout = ruler_controls::layout (getLocalBounds());
        const auto part = (isEnabled() && session.getEdit() != nullptr)
                              ? ruler_controls::hitTest (controlsLayout, e.getPosition())
                              : ruler_controls::Part::none;

        if (part != hoverPart)
        {
            hoverPart = part;
            repaint();
        }

        if (part != ruler_controls::Part::none)
        {
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
            setTooltip (controlTooltip (part));
            return;
        }

        setTooltip (tr (TextKey::Timeline_Tooltip));

        auto kind = rrs::markers::Hit::Kind::none;

        if (session.getEdit() != nullptr)
            kind = rrs::markers::hitTest (markers, window, getLocalBounds(),
                                          e.getPosition().x).kind;

        switch (kind)
        {
            case rrs::markers::Hit::Kind::regionStart:
            case rrs::markers::Hit::Kind::regionEnd:
                setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
                break;

            case rrs::markers::Hit::Kind::pointFlag:
            case rrs::markers::Hit::Kind::regionBody:
                setMouseCursor (juce::MouseCursor::DraggingHandCursor);
                break;

            case rrs::markers::Hit::Kind::none:
                setMouseCursor (juce::MouseCursor::NormalCursor);
                break;
        }
    }

    void Timeline::mouseExit (const juce::MouseEvent&)
    {
        if (hoverPart != ruler_controls::Part::none)
        {
            hoverPart = ruler_controls::Part::none;
            repaint();
        }

        setMouseCursor (juce::MouseCursor::NormalCursor);
        setTooltip (tr (TextKey::Timeline_Tooltip));
    }

    bool Timeline::keyPressed (const juce::KeyPress& key)
    {
        // Esc cancels an open drag: the session rolls its one transaction back and
        // the marker returns to where the press found it (no undo step, no write).
        if (key == juce::KeyPress::escapeKey && markerPress.active())
        {
            finishMarkerPress (false);
            return true;
        }

        return false;
    }

    //==============================================================================
    double Timeline::chooseTickStep (double length, int widthPx) noexcept
    {
        static constexpr double steps[] = { 1.0, 2.0, 5.0, 10.0, 15.0, 30.0,
                                            60.0, 120.0, 300.0, 600.0, 900.0, 1800.0, 3600.0 };
        constexpr int numSteps = (int) (sizeof (steps) / sizeof (steps[0]));
        const auto maxTicks = juce::jmax (2, widthPx / 70);

        for (int i = 0; i < numSteps; ++i)
            if (length / steps[i] <= (double) maxTicks)
                return steps[i];

        return steps[numSteps - 1];
    }

    juce::String Timeline::formatRulerTime (double seconds)
    {
        const auto total = (int) std::lround (juce::jmax (0.0, seconds));
        return juce::String::formatted ("%d:%02d", total / 60, total % 60);
    }

    //==============================================================================
    void Timeline::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds();
        const auto enabled = isEnabled();

        g.setColour (brand::bgPanel);
        g.fillRoundedRectangle (bounds.toFloat(), 6.0f);

        if (session.getEdit() == nullptr)
        {
            g.setColour (brand::textTertiary);
            g.setFont (brand::uiRegular (11.0f));
            g.drawText (tr (TextKey::Timeline_Title), bounds.reduced (10, 0), juce::Justification::centredLeft);
            return;
        }

        const auto length   = juce::jmax (timeline_view::minSpanSeconds, window.spanSeconds);
        const auto position = session.getPositionSeconds();

        // Region selection (FR-EXP-2): a translucent accent band with solid
        // edge lines, drawn under the ticks so the ruler stays legible.
        if (session.hasSelection())
        {
            const auto sx = (float) xForTime (session.getSelectionStartSeconds(), window, bounds);
            const auto ex = (float) xForTime (session.getSelectionEndSeconds(), window, bounds);
            const auto selRect = juce::Rectangle<float> (sx, (float) bounds.getY(),
                                                         juce::jmax (1.0f, ex - sx),
                                                         (float) bounds.getHeight());

            g.setColour (brand::accent.withAlpha (0.22f));
            g.fillRect (selRect);

            g.setColour (brand::accent.withAlpha (0.9f));
            g.fillRect (juce::Rectangle<float> (sx, (float) bounds.getY(), 1.5f,
                                                (float) bounds.getHeight()));
            g.fillRect (juce::Rectangle<float> (ex - 1.5f, (float) bounds.getY(), 1.5f,
                                                (float) bounds.getHeight()));

            // Show the region duration when the band is wide enough to read.
            if (selRect.getWidth() > 64.0f)
            {
                g.setColour (brand::textPrimary);
                g.setFont (brand::monoRegular (9.0f));
                g.drawText (formatRulerTime (session.getSelectionEndSeconds()
                                             - session.getSelectionStartSeconds()),
                            selRect.toNearestInt().reduced (4, 0),
                            juce::Justification::centred);
            }
        }

        // Markers / regions (cm import). Regions paint a translucent band with their
        // name, point markers get a small flag; both use the SAME window and x map as
        // the clips. Labels are pre-cut to their slot (`placeMarkers`), so they never
        // overlap a neighbour; the playhead is drawn last and stays on top.
        {
            rrs::markers::fillPlacements (markers, window, bounds, markerPlacements);

            g.setFont (brand::monoRegular (9.0f));

            for (auto& placement : markerPlacements)
                if (placement.region)
                {
                    const auto x1 = (float) placement.x;
                    const auto x2 = (float) juce::jmax (placement.x + 1, placement.endX);

                    g.setColour (brand::remote.withAlpha (0.16f));
                    g.fillRect (juce::Rectangle<float> (x1, (float) bounds.getY(),
                                                        x2 - x1, (float) bounds.getHeight()));

                    g.setColour (brand::remote.withAlpha (0.6f));
                    g.fillRect (juce::Rectangle<float> (x1, (float) bounds.getY(), 1.0f,
                                                        (float) bounds.getHeight()));
                    g.fillRect (juce::Rectangle<float> (x2 - 1.0f, (float) bounds.getY(), 1.0f,
                                                        (float) bounds.getHeight()));
                }

            for (auto& placement : markerPlacements)
            {
                if (placement.region)
                    continue;

                const auto x = (float) placement.x;

                g.setColour (brand::remote);
                g.fillRect (juce::Rectangle<float> (x, (float) bounds.getY(), 1.0f,
                                                    (float) bounds.getHeight()));

                // Flag: a small pennant hanging from the top edge.
                juce::Path flag;
                flag.addTriangle (x, (float) bounds.getY(), x + 5.0f, (float) bounds.getY(),
                                  x, (float) bounds.getY() + 6.0f);
                g.fillPath (flag);
            }

        }

        // Ticks + labels.
        const auto step = chooseTickStep (length, bounds.getWidth());
        const auto tickY = (float) bounds.getBottom() - 7.0f;

        g.setFont (brand::monoRegular (9.0f));

        // Ticks run across the WINDOW (which is frozen during a take), so they line up
        // with the clips the lanes draw for the same times.
        for (double t = window.originSeconds; t <= window.originSeconds + length + 1.0e-6; t += step)
        {
            const auto tx = (float) xForTime (t, window, bounds);

            g.setColour (enabled ? brand::border : brand::border.withAlpha (0.4f));
            g.fillRect (juce::Rectangle<float> (tx, tickY, 1.0f, 4.0f));

            g.setColour (enabled ? brand::textTertiary : brand::textDisabled);
            g.drawText (formatRulerTime (t),
                        juce::Rectangle<int> ((int) tx - 26, bounds.getY() + 2, 52, 12),
                        juce::Justification::centred);
        }

        // Marker/region labels LAST (after the tick labels), each on its own small
        // backdrop: an imported marker's name stays readable and two labels can never
        // run into each other (their slots were cut by `placeMarkers`).
        g.setFont (brand::monoRegular (9.0f));

        for (auto& placement : markerPlacements)
        {
            if (! placement.labelVisible)
                continue;

            const auto textWidth = (int) std::ceil ((float) placement.label.length()
                                                    * rrs::markers::approxCharWidthPx);
            const auto width = juce::jlimit (1, juce::jmax (1, placement.labelBudgetPx),
                                             textWidth + 4);

            const juce::Rectangle<int> labelRect (placement.labelX, bounds.getY() + 1,
                                                  width, 12);

            g.setColour (brand::bgWindow.withAlpha (0.88f));
            g.fillRoundedRectangle (labelRect.toFloat(), 2.0f);

            g.setColour (brand::remote);
            g.drawText (placement.label, labelRect.reduced (2, 0),
                        juce::Justification::centredLeft, true);
        }

        // Playhead: a full-height line with a small triangular head so it reads
        // as a transport marker, not a tick.
        // Same rule as the lanes: a playhead left of the (frozen) window is not drawn
        // rather than pinned to the left edge.
        if (position >= window.originSeconds)
        {
            const auto px = (float) xForTime (position, window, bounds);
            const auto head = (float) bounds.getY();

            g.setColour (enabled ? brand::accent : brand::textDisabled);
            g.fillRect (juce::Rectangle<float> (px - 1.0f, (float) bounds.getY(), 2.0f,
                                                (float) bounds.getHeight()));

            juce::Path marker;
            marker.addTriangle (px - 5.0f, head, px + 5.0f, head, px, head + 6.0f);
            g.fillPath (marker);
        }

        // Epic 8 phase 4: right-cluster controls — `[-][Fit][+]` (zoom, R3
        // `TimelineViewState`) and the compact snap chip. Painted last so they stay
        // on top of ticks/labels/markers; their geometry is the pure
        // `ruler_controls::layout` (same hit-test as mouseDown).
        const auto controlsLayout = ruler_controls::layout (bounds);

        if (controlsLayout.valid)
        {
            const auto cluster = ruler_controls::clusterBounds (controlsLayout);
            g.setColour (brand::bgPanel);
            g.fillRoundedRectangle (cluster.expanded (2).toFloat(), 5.0f);

            auto drawButton = [&g] (juce::Rectangle<int> r, bool buttonEnabled,
                                    bool active, bool hovered, const juce::String& label,
                                    float fontSize)
            {
                g.setColour (brand::bgTertiary);
                g.fillRoundedRectangle (r.toFloat(), 4.0f);

                g.setColour (active ? brand::accent
                                    : (hovered && buttonEnabled ? brand::borderHover
                                                                : brand::border));
                g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 4.0f, 1.0f);

                g.setColour (! buttonEnabled
                                 ? brand::textDisabled
                                 : (active ? brand::accent
                                           : (hovered ? brand::textPrimary
                                                       : brand::textSecondary)));
                g.setFont (brand::uiMedium (fontSize));
                g.drawText (label, r, juce::Justification::centred, false);
            };

            drawButton (controlsLayout.zoomOut, controls.canZoomOut, false,
                        hoverPart == ruler_controls::Part::zoomOut, "-", 14.0f);
            drawButton (controlsLayout.fit, true, controls.fitActive,
                        hoverPart == ruler_controls::Part::fit,
                        tr (TextKey::Timeline_FitButton), 10.0f);
            drawButton (controlsLayout.zoomIn, controls.canZoomIn, false,
                        hoverPart == ruler_controls::Part::zoomIn, "+", 14.0f);

            if (! controlsLayout.snap.isEmpty())
                drawButton (controlsLayout.snap, true, controls.snapEnabled,
                            hoverPart == ruler_controls::Part::snap,
                            tr (snapChipKey (controls.snapEnabled, controls.snapSeconds)),
                            10.0f);
        }
    }
}
