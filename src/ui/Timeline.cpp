// raw-radio-studio — basic clickable timeline + playhead (see Timeline.h).

#include "Timeline.h"

#include "TimelineMapping.h"

#include "BrandColours.h"
#include "BrandFonts.h"
#include "studio/PunchPlan.h"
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
        /** The armed-punch caption inside the band (all-caps technical token,
            not localised — like `REC`). */
        constexpr char punchBadgeText[] = "PUNCH";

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
    // Epic 8 phase 5b: loop-band gestures (only in the ruler's top 6 px strip).
    void Timeline::reportLoopError (const juce::String& error)
    {
        const auto message = error.isNotEmpty() ? error : session.getLastError();

        if (onLoopStatus != nullptr && message.isNotEmpty())
            onLoopStatus (message, true);
    }

    void Timeline::reportLoopStatus (const juce::String& message)
    {
        if (onLoopStatus != nullptr)
            onLoopStatus (message, false);
    }

    void Timeline::startLoopPress (rrs::loopband::Owner owner, const juce::MouseEvent& e)
    {
        loopPress = LoopPress {};
        loopPress.owner = owner;
        loopPress.downX = e.getPosition().x;
        loopPress.downSeconds = timeForX (e.getPosition().x, window, getLocalBounds());

        const auto range = session.getLoopRange();
        loopPress.originalStart = range.start;
        loopPress.originalEnd = range.end;

        if (owner == rrs::loopband::Owner::bandResizeStart)
            loopPress.grabOffsetSeconds = loopPress.downSeconds - range.start;
        else if (owner == rrs::loopband::Owner::bandResizeEnd)
            loopPress.grabOffsetSeconds = loopPress.downSeconds - range.end;
    }

    void Timeline::dragLoopTo (int x)
    {
        if (! loopPress.active() || ! isEnabled())
            return;

        const auto maxEnd = session.getTimelineLengthSeconds();
        const auto original = rrs::looprange::LoopRange { loopPress.originalStart,
                                                          loopPress.originalEnd };
        const auto pointerSeconds = timeForX (x, window, getLocalBounds());
        rrs::looprange::LoopRange next;

        switch (loopPress.owner)
        {
            case rrs::loopband::Owner::bandCreate:
                next = rrs::looprange::clampToTimeline (loopPress.downSeconds,
                                                        pointerSeconds, maxEnd);
                break;

            case rrs::loopband::Owner::bandResizeStart:
                next = rrs::looprange::resizeStart (
                    original, pointerSeconds - loopPress.grabOffsetSeconds, maxEnd);
                break;

            case rrs::loopband::Owner::bandResizeEnd:
                next = rrs::looprange::resizeEnd (
                    original, pointerSeconds - loopPress.grabOffsetSeconds, maxEnd);
                break;

            case rrs::loopband::Owner::bandMove:
                next = rrs::looprange::move (original,
                                             pointerSeconds - loopPress.downSeconds,
                                             maxEnd);
                break;

            case rrs::loopband::Owner::bandToggle:
            case rrs::loopband::Owner::none:
            default:
                return;
        }

        if (! rrs::looprange::isValid (next, maxEnd))
            return;

        const auto current = session.getLoopRange();

        if (std::abs (current.start - next.start) <= 1.0e-9
            && std::abs (current.end - next.end) <= 1.0e-9)
            return;

        juce::String error;

        if (! session.setLoopRange (next.start, next.end, error))
        {
            reportLoopError (error);
            loopPress = LoopPress {};
        }

        repaint();
    }

    void Timeline::showLoopBandMenu (juce::Point<int> screenPosition)
    {
        if (session.getEdit() == nullptr)
            return;

        const bool looping = session.isLoopEnabled();
        const bool hasRange = session.hasLoopRange();
        const bool punchArmed = session.isPunchInOutEnabled();
        const bool punchUsable = rrs::punch::punchWindowUsable (session.getLoopRange(),
                                                                rrs::punch::minWindowSeconds);
        const auto menuState = rrs::loopband::loopMenuState (hasRange, looping, punchArmed,
                                                              punchUsable);

        // Nothing to toggle or clear: do not show an empty menu.
        if (! menuState.visible)
            return;

        juce::PopupMenu menu;
        menu.addSectionHeader (tr (TextKey::Timeline_LoopMenuHeader));
        menu.addItem (1, tr (looping ? TextKey::Timeline_LoopMenuDisable
                                     : TextKey::Timeline_LoopMenuEnable),
                      menuState.toggleEnabled);
        menu.addItem (3, tr (menuState.punchArmed ? TextKey::Timeline_LoopMenuPunchDisable
                                                  : TextKey::Timeline_LoopMenuPunchEnable),
                      menuState.punchToggleEnabled);
        menu.addSeparator();
        menu.addItem (2, tr (TextKey::Timeline_LoopMenuClear), menuState.clearEnabled);

        juce::Component::SafePointer<Timeline> safe (this);

        menu.showMenuAsync (
            juce::PopupMenu::Options().withTargetScreenArea (
                juce::Rectangle<int> (screenPosition.x, screenPosition.y, 1, 1)),
            [safe] (int result)
            {
                auto* self = safe.getComponent();

                if (self == nullptr || result == 0)
                    return;

                if (self->session.getEdit() == nullptr)
                    return;

                juce::String error;

                if (result == 1)
                {
                    const bool enable = ! self->session.isLoopEnabled();

                    if (self->session.setLoopEnabled (enable, error))
                        self->reportLoopStatus (tr (enable ? TextKey::Timeline_LoopStatusOn
                                                           : TextKey::Timeline_LoopStatusOff));
                    else
                        self->reportLoopError (error);

                    self->repaint();
                }
                else if (result == 3)
                {
                    const bool enable = ! self->session.isPunchInOutEnabled();

                    if (self->session.setPunchInOutEnabled (enable, error))
                        self->reportLoopStatus (tr (enable ? TextKey::Timeline_LoopStatusPunchOn
                                                           : TextKey::Timeline_LoopStatusPunchOff));
                    else
                        self->reportLoopError (error);

                    self->repaint();
                }
                else if (result == 2)
                {
                    if (self->session.clearLoopRange (error))
                        self->reportLoopStatus (tr (TextKey::Timeline_LoopStatusCleared));
                    else
                        self->reportLoopError (error);

                    self->repaint();
                }
            });
    }

    bool Timeline::updateLoopBandHover (juce::Point<int> position, bool markerHit,
                                        bool altDown)
    {
        if (! isEnabled() || session.getEdit() == nullptr)
            return false;

        const auto bounds = getLocalBounds();

        rrs::loopband::GestureContext context;
        context.position = position;
        context.bounds = bounds;
        context.window = window;
        context.range = session.getLoopRange();
        context.enabled = isEnabled();
        context.hasEdit = session.getEdit() != nullptr;
        context.hasLoopRange = session.hasLoopRange();
        context.altDown = altDown;   // Alt over a handle = move (same as mouseDown)
        context.markerHit = markerHit;

        const auto owner = rrs::loopband::resolveGesture (context);

        if (! rrs::loopband::isBandOwner (owner))
            return false;

        setTooltip (tr (session.isPunchInOutEnabled() ? TextKey::Timeline_LoopBandPunchTooltip
                                                      : TextKey::Timeline_LoopBandTooltip));

        switch (owner)
        {
            case rrs::loopband::Owner::bandResizeStart:
            case rrs::loopband::Owner::bandResizeEnd:
                setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
                break;

            case rrs::loopband::Owner::bandMove:
                setMouseCursor (juce::MouseCursor::DraggingHandCursor);
                break;

            case rrs::loopband::Owner::bandToggle:
                setMouseCursor (juce::MouseCursor::PointingHandCursor);
                break;

            case rrs::loopband::Owner::bandCreate:
            default:
                setMouseCursor (juce::MouseCursor::CrosshairCursor);
                break;
        }

        return true;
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

        loopPress = LoopPress {};

        // Resolve the gesture owner through the pure priority helper: controls,
        // Shift selection, the 6 px loop band, markers, then plain scrub.
        rrs::markers::Hit markerHit {};

        if (isEnabled() && ! e.mods.isShiftDown() && session.getEdit() != nullptr)
            markerHit = rrs::markers::hitTest (markers, window, getLocalBounds(),
                                               e.getPosition().x);

        const bool markerDraggable = markerHit.isMarker()
                                     && juce::isPositiveAndBelow (markerHit.index, (int) markers.size())
                                     && markers[(size_t) markerHit.index].markerId > 0;

        rrs::loopband::GestureContext context;
        context.position = e.getPosition();
        context.bounds = getLocalBounds();
        context.window = window;
        context.range = session.getLoopRange();
        context.enabled = isEnabled();
        context.hasEdit = session.getEdit() != nullptr;
        context.hasLoopRange = session.hasLoopRange();
        context.shiftDown = e.mods.isShiftDown();
        context.altDown = e.mods.isAltDown();
        context.markerHit = markerDraggable;

        const auto owner = rrs::loopband::resolveGesture (context);

        switch (owner)
        {
            case rrs::loopband::Owner::zoomControls:
            case rrs::loopband::Owner::snapChip:
            {
                // Epic 8 phase 4: the painted right-cluster controls (`[-][Fit][+]`
                // and the snap chip) own their rects. A click on them never
                // seeks/scrubs, and a disabled zoom button consumes the click
                // instead of starting a seek.
                scrubbing = false;
                selecting = false;

                const auto controlsLayout = ruler_controls::layout (getLocalBounds());
                const auto part = ruler_controls::hitTest (controlsLayout, e.getPosition());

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

            case rrs::loopband::Owner::selection:
            {
                // Shift-drag creates an export region (FR-EXP-2).
                selecting = true;
                scrubbing = false;
                selectAnchorSeconds = timeForX (e.getPosition().x, window, getLocalBounds());
                session.setSelectionSeconds (selectAnchorSeconds, selectAnchorSeconds);
                repaint();
                return;
            }

            case rrs::loopband::Owner::bandCreate:
            case rrs::loopband::Owner::bandResizeStart:
            case rrs::loopband::Owner::bandResizeEnd:
            case rrs::loopband::Owner::bandMove:
            case rrs::loopband::Owner::bandToggle:
            {
                if (e.mods.isPopupMenu())
                {
                    showLoopBandMenu (localPointToGlobal (e.getPosition()));
                    return;
                }

                scrubbing = false;
                selecting = false;
                startLoopPress (owner, e);
                return;
            }

            case rrs::loopband::Owner::marker:
            {
                if (markerDraggable)
                {
                    startMarkerPress (markerHit, e);

                    if (markerPress.active())
                    {
                        scrubbing = false;
                        selecting = false;
                        return;
                    }
                }
                break;
            }

            case rrs::loopband::Owner::scrub:
            case rrs::loopband::Owner::none:
            default:
                break;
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
        if (loopPress.active())
        {
            // A ruler disabled under the gesture stops editing (the session API
            // applies each drag step; nothing is left open to roll back).
            if (! isEnabled())
            {
                loopPress = LoopPress {};
                return;
            }

            if (loopPress.owner == rrs::loopband::Owner::bandToggle)
            {
                if (std::abs (e.getPosition().x - loopPress.downX)
                    >= rrs::loopband::dragThresholdPx)
                    loopPress.moved = true;

                return; // no range write, no scrub/seek/selection
            }

            if (! loopPress.moved)
            {
                if (std::abs (e.getPosition().x - loopPress.downX)
                    < rrs::loopband::dragThresholdPx)
                    return;   // still a click: nothing was written

                loopPress.moved = true;
            }

            dragLoopTo (e.getPosition().x);
            return;
        }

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
                if (std::abs (e.getPosition().x - markerPress.downX)
                    < rrs::loopband::dragThresholdPx)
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
        if (loopPress.active())
        {
            const auto press = loopPress;
            loopPress = LoopPress {};
            scrubbing = false;
            selecting = false;

            // A click (never moved past the drag threshold) inside the range body
            // toggles loop playback through the Session API.
            if (press.owner == rrs::loopband::Owner::bandToggle && ! press.moved
                && isEnabled() && session.getEdit() != nullptr)
            {
                const bool enable = ! session.isLoopEnabled();
                juce::String error;

                if (session.setLoopEnabled (enable, error))
                    reportLoopStatus (tr (enable ? TextKey::Timeline_LoopStatusOn
                                                 : TextKey::Timeline_LoopStatusOff));
                else
                    reportLoopError (error);
            }

            repaint();
            return;
        }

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

        // Compute the marker hit first so hover follows the same priority as
        // mouseDown (loop handle > marker > band body/create/toggle > scrub).
        rrs::markers::Hit markerHit {};

        if (isEnabled() && session.getEdit() != nullptr)
            markerHit = rrs::markers::hitTest (markers, window, getLocalBounds(),
                                               e.getPosition().x);

        const bool markerDraggable = markerHit.isMarker()
                                     && juce::isPositiveAndBelow (markerHit.index, (int) markers.size())
                                     && markers[(size_t) markerHit.index].markerId > 0;

        // Epic 8 phase 5b: the loop band owns its own cursor/tooltip (handles
        // win over markers; a marker wins over the band body/toggle/create).
        // Alt over a band handle reports the MOVE cursor (same resolveGesture as
        // mouseDown, so hover and press never disagree).
        if (updateLoopBandHover (e.getPosition(), markerDraggable, e.mods.isAltDown()))
            return;

        setTooltip (tr (TextKey::Timeline_Tooltip));

        // Disabled timeline: `markerDraggable` was never set (markerHit.kind is
        // none), so marker zones keep the Normal cursor — deliberate (no marker
        // edits while disabled). A marker drawn exactly on a loop-band edge is
        // painted over the handle (markers paint after the band; documented in
        // the paint order below) — the handle hover still wins by geometry.
        const auto kind = markerHit.kind;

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

        // Esc also cancels a pending band toggle / abandon-live drag.
        if (key == juce::KeyPress::escapeKey && loopPress.active())
        {
            loopPress = LoopPress {};
            repaint();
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

        // Epic 8 phase 5b: the loop band in the ruler's top 6 px strip (2 px
        // inset). Drawn only when the session has a usable range; painted BEFORE
        // the markers so marker flags/lines stay visible on top of the band.
        // Note: a marker exactly on the band edge is therefore drawn over the
        // handle (cosmetic, documented in the loop-band spec; hit priority still
        // gives handles the press).
        // The active loop-playback indicator is the stronger fill plus the
        // solid accent bar along the bottom of the band (UX §7.4).
        if (session.hasLoopRange())
        {
            const auto geometry = rrs::loopband::layout (session.getLoopRange(), window, bounds);

            if (geometry.visible)
            {
                const bool active = session.isLoopEnabled();
                const bool punchArmed = session.isPunchInOutEnabled();

                g.setColour (brand::accent.withAlpha ((active || punchArmed)
                                                          ? rrs::loopband::activeFillAlpha
                                                          : rrs::loopband::fillAlpha));
                g.fillRect (geometry.band);

                if (punchArmed)
                {
                    // Epic 8 phase 5c: armed punch — the active-strength fill plus
                    // a 1 px error frame around the band and solid end posts (no
                    // new colour tokens); a `PUNCH` caption when the band is wide
                    // enough to read it.
                    g.setColour (brand::error);
                    g.drawRect (geometry.band, 1);
                    g.fillRect (geometry.band.getX(), geometry.band.getY(), 1,
                                geometry.band.getHeight());
                    g.fillRect (geometry.band.getRight() - 1, geometry.band.getY(), 1,
                                geometry.band.getHeight());

                    const auto labelRect = rrs::loopband::punchLabelRect (geometry);

                    if (! labelRect.isEmpty())
                    {
                        // 7 px fits the 6 px strip best; the glyphs are clipped by
                        // the band rect on purpose (the caption is a secondary cue —
                        // the error frame carries the state).
                        g.setColour (brand::error);
                        g.setFont (brand::monoRegular (7.0f));
                        g.drawText (juce::String (punchBadgeText), labelRect,
                                    juce::Justification::centredLeft, false);
                    }
                }
                else if (active)
                {
                    g.setColour (brand::accent);
                    g.fillRect (juce::Rectangle<int> (
                        geometry.band.getX(),
                        geometry.band.getBottom() - rrs::loopband::activeBarHeight,
                        geometry.band.getWidth(), rrs::loopband::activeBarHeight));
                }

                g.setColour (brand::accent);
                g.fillPath (rrs::loopband::handleTriangle (geometry.startHandle));
                g.fillPath (rrs::loopband::handleTriangle (geometry.endHandle));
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
                        juce::Rectangle<int> ((int) tx - 26, bounds.getY() + 9, 52, 12),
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

            const juce::Rectangle<int> labelRect (placement.labelX, bounds.getY() + 9,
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
