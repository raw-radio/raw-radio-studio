// raw-radio-studio — multitrack mixer UI (Epic 2, FR-MIX-1/3).
//
// A compact, brand-styled channel-strip mixer: per-track record-arm + fader +
// pan + mute + solo and a peak/clip meter, plus a master fader/pan/mute/meter.
// Drawn from scratch (like the arrangement lanes) so it stays on the RAW Radio
// design tokens and does not depend on LookAndFeel slider internals.
//
// UI-only: it reads meter values and mixer state from the Session and writes
// changes back. Never touches the audio thread.

#pragma once

#include <JuceHeader.h>

#include <vector>

#include "FaderDragMath.h"
#include "MeterBallistics.h"
#include "ui/BusModel.h"
#include "studio/Session.h"

namespace rrs
{
    class MixerPanel final : public juce::Component,
                             public juce::TooltipClient,
                             private juce::ChangeListener,
                             private juce::Timer
    {
    public:
        /** Fixed panel height so MainComponent can reserve the space. */
        static constexpr int preferredHeight = 220;

        /** Height of the always-visible mixer header. Collapsed manually, the
            mixer keeps this 22 px strip so it is never more than one click away
            (Epic 8 phase 1a — distinct from the auto-hide-by-height fallback). */
        static constexpr int headerHeight = 22;

        explicit MixerPanel (Session&);
        ~MixerPanel() override;

        void paint (juce::Graphics&) override;
        void resized() override;

        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

        /** Tooltip for the global monitoring FX-bypass chip in the header. */
        juce::String getTooltip() override;

        /** True while the mixer is manually collapsed to its header strip. */
        bool isCollapsed() const noexcept { return collapsed; }

        /** Manual collapse/expand; repaints and notifies onCollapsedChanged so the
            host can re-layout (22 px header vs. the full 220 px panel) and persist
            the state. */
        void setCollapsed (bool shouldBeCollapsed);

        /** Fired when the mixer is collapsed/expanded from the UI (header click). */
        std::function<void()> onCollapsedChanged;

        /** Route a short message to the host's status line (e.g. why a track
            cannot be armed — RT-4 M2). */
        std::function<void (const juce::String& message, bool isError)> onStatus;

        /** Per-track FX panel: fired by the "FX" chip on a track strip. */
        std::function<void (int trackIndex)> onOpenFx;

        /** Opens the buses panel (sends / returns / bus FX). */
        std::function<void()> onOpenBuses;

        /** Opens the FX window on the MASTER chain (P3-2). */
        std::function<void()> onOpenMasterFx;

        /** P2-1d: the AUTO badge on a track strip toggles the automation lane under
            that track (selecting it); the master badge toggles the master lane. */
        std::function<void (int trackIndex)> onToggleTrackAutomationLane;
        std::function<void()> onToggleMasterAutomationLane;

        /** P2-1d: which lane is currently open (painted into the AUTO badge armed
            state + tooltip). Does not re-layout the strips (the badge slot is always
            reserved), only repaints. */
        void setAutomationLaneState (int trackIndex, bool trackLaneOpen, bool masterLaneOpen);

    private:
        void changeListenerCallback (juce::ChangeBroadcaster*) override;
        void timerCallback() override;

        struct StripControls
        {
            juce::Rectangle<int> strip;
            juce::Rectangle<int> name;
            juce::Rectangle<int> arm;   ///< Track: record-arm chip (FR-REC-2). Unused on master.
            juce::Rectangle<int> input; ///< Track: input-mapping chip (FR-REC-3). Unused on master.
            juce::Rectangle<int> trim;  ///< Track: record trim (FR-REC-4). Input tracks only.
            juce::Rectangle<int> fx;    ///< Track: FX panel chip. Unused on master.
            juce::Rectangle<int> autoBadge; ///< P2-1d: compact AUTO / WR automation badge (track + master).
            juce::Rectangle<int> bypass; ///< Track: transient monitor bypass of all track FX.
            juce::Rectangle<int> meter;
            juce::Rectangle<int> level; ///< Dedicated gain readout row ABOVE the fader (BUG A).
            juce::Rectangle<int> fader;
            juce::Rectangle<int> pan;
            juce::Rectangle<int> mute;
            juce::Rectangle<int> solo;
            juce::Rectangle<int> limiterToggle;   ///< Master: monitor limiter on/off.
            juce::Rectangle<int> limiterCeiling;  ///< Master: ceiling readout (click cycles).
            juce::Rectangle<int> listen;          ///< Return track: "listen to bus" chip.
            juce::Rectangle<int> masterMeterText; ///< Master: LUFS/TP/LRA read-out block.
            bool isMaster = false;
            bool isInput = false; ///< Track: record/input track (arm + input chips shown).
            bool meterMono = false; ///< FR-MET-1: one meter column (mono input/concert channel).
            bool isReturn = false; ///< Track is a cue bus return (A3).
            int cueIndex = -1;     ///< Cue index for a return track / -1.
            int trackIndex = -1;
            std::vector<busmodel::SendRowLayout> sends; ///< Per-cue send rows (track strips).
        };

        struct MeterVisual
        {
            MeterBallistics left;      ///< smoothed dBFS L + peak hold.
            MeterBallistics right;     ///< smoothed dBFS R + peak hold.
            bool clipped = false;
            int clipHold = 0;
        };

        void rebuildStrips();
        void updateMeters();
        void reportStatus (const juce::String& message, bool isError);
        void drawStrip (juce::Graphics&, const StripControls&, const MeterVisual&, float gainDb,
                        float pan, bool muted, bool soloed, bool armed);
        void drawMeter (juce::Graphics&, juce::Rectangle<int>, const MeterVisual&, bool mono);

        /** FR-MX-9: wheel / relative-drag helpers. */
        void handleWheelFader (const StripControls&, int stripIndex,
                               const juce::MouseWheelDetails&);
        void handleWheelTrim (const StripControls&, int stripIndex,
                              const juce::MouseWheelDetails&);
        void flushPendingWheel();

        /** P2-1b: automation helpers shared by the fader/pan drag and the wheel. */
        void reportAutomationWriteFailed();
        void reportNotPlayingHint();
        void reportPassRecorded();
        bool hasStripAutomationCurve (const StripControls&, Session::AutomationParameter) const;
        Session::AutomationMode stripAutomationMode (const StripControls&) const;
        float panValueAtX (const StripControls&, int x) const;
        void endAutomationDragGesture (bool successStatus);
        void performSingleAutomationWrite (Session::AutomationScope, int trackIndex,
                                           Session::AutomationParameter, float value);

        /** The full-width header strip at the top of the panel (always the same
            rectangle whether collapsed or expanded; clicking it toggles). */
        juce::Rectangle<int> headerBounds() const;

        /** Global "FX BYP" monitoring A/B chip in the mixer header. */
        juce::Rectangle<int> headerBypassBounds() const;

        /** "Buses" chip in the mixer header (opens the buses panel). */
        juce::Rectangle<int> headerBusesBounds() const;

        /** "Master FX" chip in the mixer header (opens the FX window on Master). */
        juce::Rectangle<int> headerMasterFxBounds() const;

        /** Opens the per-track input-assignment popup (channel + layout, FR-REC-3). */
        void showInputMenu (int trackIndex);

        /** dBFS -> 0..1 for the level bars only. Faders use the documented
            taper in `FaderTaper.h` (linear-in-dB for gain, an S-curve for the
            record trim), not this meter scale. */
        static float meterNormalised (float db) noexcept;

        Session& session;
        std::vector<StripControls> strips;
        std::vector<MeterVisual> meters;
        int stripCount = -1;

        enum class DragTarget { None, Fader, Pan, Trim, Send };
        DragTarget dragTarget = DragTarget::None;
        int dragIndex = -1;
        int dragSendCue = -1;
        bool sendDragDirty = false;

        /** True when a trim drag applied a live gain change that has not yet been
            persisted. The session file is written once on mouse-up instead of on
            every mouse-move. */
        bool trimDragDirty = false;

        /** FADER drag on a track that has a volume automation curve while the transport
            is PLAYING: the engine reads the curve and would override a plain
            `setTrackGainDb` on the next block (the fader "snapped back"), so the drag
            TRIMS the curve by the pointer's delta instead (Session::
            offsetTrackVolumeAutomation, incremental from the value the drag started
            at). The whole drag is ONE Session gesture: begin on mouse-down, the moves
            join its single undo transaction (no save, no change message, no graph
            rebuild per event), ONE save + notify on mouse-up. */
        bool faderDragTrimsCurve = false;
        int faderDragPairGroup = -1;           ///< >=0: pair curve trim (linked pair)
        float faderDragBaseDb = 0.0f;          ///< fader value when the drag started
        float faderDragAppliedDeltaDb = 0.0f;  ///< curve offset already applied this drag
        bool faderDragErrorReported = false;   ///< an offset failure was shown this drag
        juce::Point<int> faderDragAnchor;      ///< press point (jump-to-click anchor)
        float faderDragAnchorDb = 0.0f;        ///< value applied at the press point
        bool faderDragDirty = false;           ///< a plain fader drag changed the value

        /** P2-1b: automation gesture owned by the current fader/pan drag
            (write-on-move or the generalized Read offset gesture). The legacy
            track-volume trim still uses `faderDragTrimsCurve` above. */
        enum class AutomationDragMode { none, write, offset };
        AutomationDragMode automationDragMode = AutomationDragMode::none;
        Session::AutomationScope automationDragScope = Session::AutomationScope::track;
        int automationDragTrack = -1;
        bool automationDragIsPair = false;     ///< offset gesture targets the pair curve
        int automationDragPairGroup = -1;
        Session::AutomationParameter automationDragParam = Session::AutomationParameter::Volume;
        float automationDragAnchorDb = 0.0f;       ///< fader write: click dB anchor
        juce::Point<int> automationDragAnchor;     ///< press point (offset delta / pan)
        float automationDragAppliedDelta = 0.0f;   ///< offset delta already applied
        bool automationDragErrorReported = false;

        /** FR-MX-9: relative trim drag anchor (0.1 dB/px from the press point). */
        juce::Point<int> trimDragAnchor;
        float trimDragAnchorDb = 0.0f;

        /** FR-MX-9: wheel accumulation + debounced save (one write per burst). */
        faderdrag::WheelAccumulator wheelAccumulator;
        int wheelTargetStrip = -1;
        int wheelTargetPart = 0;               ///< 0 none, 1 fader, 2 trim
        enum class PendingWheel { none, gainSave, trimSave, curveGesture, writeGesture };
        PendingWheel pendingWheel = PendingWheel::none;
        juce::int64 pendingWheelDeadlineMs = 0;
        bool wheelCurveGesture = false;        ///< legacy track-volume Read trim burst
        bool wheelPairGesture = false;         ///< FR-MX-4 linked-pair curve trim burst
        int wheelPairGroup = -1;
        bool wheelWriteGesture = false;        ///< P2-1b write-on-move wheel burst
        Session::AutomationScope wheelWriteScope = Session::AutomationScope::track;
        int wheelWriteTrack = -1;
        bool wheelOffsetGesture = false;       ///< P2-1b generalized Read offset burst
        Session::AutomationScope wheelOffsetScope = Session::AutomationScope::track;
        int wheelOffsetTrack = -1;
        juce::int64 lastNotPlayingHintMs = 0;
        /** P2-2d: throttles `Auto_PassRecorded` so a pass end is shown once (a
            transport-stop-during-drag + mouseUp/undo can never double-toast). */
        juce::int64 lastPassRecordedStatusMs = 0;

        /** P2-1d: open automation lane state for the AUTO badge. */
        int automationLaneTrackIndex = -1;
        bool automationLaneOpen = false;
        bool automationMasterLaneOpen = false;

        /** Timestamp of the previous meter update, for dt-based ballistics. */
        double lastMeterMs = 0.0;

        /** P3-2: live master loudness snapshot (polled ~10 Hz on the message thread). */
        Session::MasterLoudnessReading masterLoudness;
        double lastLoudnessPollMs = 0.0;

        /** Manually collapsed to the header strip (Epic 8 phase 1a). */
        bool collapsed = false;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MixerPanel)
    };
}
