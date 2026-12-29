// raw-radio-studio — basic clickable timeline + playhead (owner request).
//
// A thin ruler strip above the arrangement lanes. It draws the current
// transport position as a playhead line and seeks when the engineer clicks or
// drags anywhere on it (`TransportControl::setPosition`). This is deliberately
// minimal — no clip editing yet (that is Epic 4); it only positions the
// playhead.
//
// The x<->time mapping is shared with MainComponent (which draws the playhead
// down through the track lanes) via the static helpers, so the ruler and the
// lanes can never disagree about where a given time sits.
//
// UI-only: reads the position/length from the Session and seeks on the message
// thread. Never touches the audio thread.
//
// The ruler no longer runs its own timer: MainComponent drives a single ~30 Hz
// repaint that covers the ruler and the lanes together, so the two playhead
// lines can never drift apart (they used to repaint at 30 Hz and 10 Hz).

#pragma once

#include <JuceHeader.h>

#include "studio/Session.h"
#include "ui/MarkerLayout.h"
#include "ui/TimelineLoopBand.h"
#include "ui/TimelineMapping.h"
#include "ui/TimelineRulerControls.h"
#include "ui/TrackLaneLayout.h"

#include <functional>

namespace rrs
{
    class Timeline final : public juce::Component,
                           public juce::SettableTooltipClient
    {
    public:
        /** Fixed strip height so MainComponent can reserve the space. */
        static constexpr int preferredHeight = 28;

        /** Horizontal inset so the 0 s and end-of-session markers are not
            clipped against the strip edges. Bound to the lane inset so a clip at
            0 s starts exactly on the gutter's right edge (track_lane::laneContentX). */
        static constexpr int hInset = rrs::track_lane::laneInset;

        explicit Timeline (Session&);

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        bool keyPressed (const juce::KeyPress&) override;

        /** Epic 8 phase 4: what the painted right-cluster controls show. Pushed by
            MainComponent from the ONE view state (`TimelineViewState`), so the
            buttons, the disabled states and the snap chip can never disagree with
            the arrangement. */
        struct ControlsState
        {
            bool canZoomIn = false;
            bool canZoomOut = false;
            bool fitActive = false;
            bool snapEnabled = false;
            double snapSeconds = 0.25;
        };

        void setControls (ControlsState state);

        /** Button callbacks: MainComponent owns the view state and persists it. */
        std::function<void()> onZoomIn;
        std::function<void()> onZoomOut;
        std::function<void()> onZoomFit;
        /** Snap chip: `showMenu` = right click, otherwise cycle the step. */
        std::function<void (bool showMenu, juce::Point<int> screenPosition)> onSnapClicked;
        /** Loop band outcome: errors carry the canonical/engine text (MainComponent
            localises it), successes carry an already-translated status text. */
        std::function<void (const juce::String& message, bool isError)> onLoopStatus;

        /** X at which `seconds` sits for `window` — the arrangement's window, which is
            frozen while a take records (JIT). Shared with MainComponent, so the lane
            clips, the playhead and the ruler can never disagree. */
        static int xForTime (double seconds, rrs::timeline_view::Window window,
                             juce::Rectangle<int> area) noexcept;

        /** Inverse of xForTime: the time under an x position. */
        static double timeForX (int x, rrs::timeline_view::Window window,
                                juce::Rectangle<int> area) noexcept;

        /** The window to draw and hit-test with. MainComponent pushes the ONE value it
            computed for this frame (`refreshTimelineWindow()`), so the ruler and the
            lanes cannot disagree even across a page flip. The snapshot is also what
            the ruler's own mouse events use — i.e. exactly what the user saw. */
        void setWindow (rrs::timeline_view::Window window);

        /** The markers/regions to draw (cm import). MainComponent rebuilds this only
            when the session changes (never per frame) — the marker spans are cached
            here; the ruler paints them together with the live session state
            (position, selection, loop range) read on the message thread. */
        void setMarkers (std::vector<rrs::markers::MarkerSpan> markersToDraw);

    private:
        void seekFromX (int x);

        /** How far the pointer must travel before a press on a marker becomes a drag
            (owner rule: a click that stays put is still a seek). The loop band uses
            the same threshold (`loopband::dragThresholdPx`). */

        /** The marker gesture in flight. `hit` is the pure `markers::hitTest` result,
            remembered with the geometry the press STARTED from (the session moves the
            live geometry, so re-reading it per event would feed back the drag). */
        struct MarkerPress
        {
            rrs::markers::Hit hit;
            int markerId = 0;
            double originalStart = 0.0;
            double originalEnd = 0.0;
            /** Distance (seconds) from the pointer to the grabbed edge at the press:
                the 5 px grab zone is wider than a pixel, so without it the first
                update would move the marker to wherever the pointer is. */
            double grabOffsetSeconds = 0.0;
            int downX = 0;
            bool dragging = false;

            bool active() const noexcept { return hit.isMarker(); }
        };

        MarkerPress markerPress;

        /** Epic 8 phase 5b: the loop-band gesture in flight. */
        struct LoopPress
        {
            rrs::loopband::Owner owner = rrs::loopband::Owner::none;
            int downX = 0;
            double downSeconds = 0.0;
            double originalStart = 0.0;
            double originalEnd = 0.0;
            /** Pointer-to-edge distance at the press (resize handles stay under
                the pointer without jumping). */
            double grabOffsetSeconds = 0.0;
            bool moved = false;

            bool active() const noexcept { return rrs::loopband::isBandOwner (owner); }
        };

        LoopPress loopPress;

        void startLoopPress (rrs::loopband::Owner owner, const juce::MouseEvent&);
        void dragLoopTo (int x);
        void showLoopBandMenu (juce::Point<int> screenPosition);
        void reportLoopError (const juce::String& error);
        void reportLoopStatus (const juce::String& message);
        /** Cursor/tooltip for a hovered band/handle position (false when the
            pointer is not claimed by the loop band). `markerHit` mirrors the
            gesture priority: a marker wins over the band body/create/toggle. */
        bool updateLoopBandHover (juce::Point<int> position, bool markerHit,
                                  bool altDown = false);

        /** Remembers `hit` for the press (only a marker with a real engine ID is
            draggable, so a stale/anonymous span still behaves like empty ruler). */
        void startMarkerPress (const rrs::markers::Hit& hit, const juce::MouseEvent&);

        /** Pushes the drag to the session for `x` (one live update, no write). */
        void dragMarkerTo (int x);

        /** Ends the gesture: a real drag commits/cancels through the session, a
            click that never moved seeks (exactly like the old marker click). */
        void finishMarkerPress (bool commit);

        /** A "nice" ruler tick spacing (seconds) that keeps labels legible for
            the available width. */
        static double chooseTickStep (double length, int widthPx) noexcept;

        static juce::String formatRulerTime (double seconds);

        /** Tooltip for a hovered ruler-control part (empty for `none`). */
        juce::String controlTooltip (ruler_controls::Part) const;

        /** The painted right-cluster controls (zoom + snap chip). */
        ControlsState controls;
        ruler_controls::Part hoverPart = ruler_controls::Part::none;

        Session& session;
        rrs::timeline_view::Window window { 0.0, 1.0 };
        std::vector<rrs::markers::MarkerSpan> markers;
        /** Placement scratch, capacity kept across frames (the paint path allocates
            nothing after the first frames — the window moves during a take's pan). */
        std::vector<rrs::markers::Placement> markerPlacements;
        bool scrubbing = false;

        /** Shift-drag region selection (FR-EXP-2): the anchor is the time under
            the initial mouse-down; the drag moves the free edge. */
        bool selecting = false;
        double selectAnchorSeconds = 0.0;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Timeline)
    };
}
