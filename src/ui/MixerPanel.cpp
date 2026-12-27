// raw-radio-studio — multitrack mixer UI (see MixerPanel.h).

#include "MixerPanel.h"

#include "BrandColours.h"
#include "BrandFonts.h"
#include "FaderTaper.h"
#include "InputMenu.h"
#include "MixerLayout.h"
#include "MixerMeterModel.h"
#include "MixerStripMeter.h"
#include "SessionStatusText.h"
#include "ui/AutomationLaneModel.h"
#include "ui/EngineStatusText.h"
#include "ui/MasterMeterModel.h"
#include "ui/UiText.h"

namespace rrs
{
    namespace
    {
        // Meter scale only (dBFS -> 0..1 for the level bars): the shared
        // -60..0 dBFS display scale from MeterBallistics (half = -30 dBFS). The
        // faders have their own, documented taper in FaderTaper.h — keep them
        // independent so changing the fader law never silently rescales the
        // meters.
        constexpr float meterFloorDb = MeterBallistics::meterFloorDb;
        constexpr float meterCeilDb  = MeterBallistics::meterCeilDb;

        /** FR-MX-9: wheel-burst debounce — one save / undo gesture per burst. */
        constexpr juce::int64 wheelFlushDelayMs = 400;

        /** Small chevron for the mixer header collapse toggle. `pointingUp` is
            drawn when the mixer is collapsed (click to expand); the down chevron
            when it is expanded (click to collapse). */
        void drawHeaderChevron (juce::Graphics& g, juce::Rectangle<int> area, bool pointingUp,
                                juce::Colour colour)
        {
            auto r = area.toFloat().reduced (5.0f, 6.0f);
            juce::Path p;

            if (pointingUp)
            {
                p.startNewSubPath (r.getX(), r.getBottom());
                p.lineTo (r.getCentreX(), r.getY());
                p.lineTo (r.getRight(), r.getBottom());
            }
            else
            {
                p.startNewSubPath (r.getX(), r.getY());
                p.lineTo (r.getCentreX(), r.getBottom());
                p.lineTo (r.getRight(), r.getY());
            }

            g.setColour (colour);
            g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        }
    }

    MixerPanel::MixerPanel (Session& sessionRef)
        : session (sessionRef)
    {
        session.addChangeListener (this);
        rebuildStrips();
        lastMeterMs = juce::Time::getMillisecondCounterHiRes();
        startTimerHz (30);
    }

    MixerPanel::~MixerPanel()
    {
        // A wheel burst cut short still persists its single write / closes its
        // automation gesture, and a drag cut short closes its Session gesture.
        flushPendingWheel();

        if (wheelCurveGesture)
        {
            session.endTrackVolumeAutomationGesture();
            wheelCurveGesture = false;
        }

        if (wheelPairGesture)
        {
            session.endPairAutomationOffsetGesture();
            wheelPairGesture = false;
        }

        if (wheelOffsetGesture)
        {
            session.endAutomationOffsetGesture();
            wheelOffsetGesture = false;
        }

        if (wheelWriteGesture)
        {
            juce::String error;
            session.endAutomationWrite (wheelWriteScope, wheelWriteTrack,
                                        Session::AutomationParameter::Volume, error);
            wheelWriteGesture = false;
        }

        if (faderDragTrimsCurve)
        {
            if (faderDragPairGroup >= 0)
                session.endPairAutomationOffsetGesture();
            else
                session.endTrackVolumeAutomationGesture();

            faderDragTrimsCurve = false;
            faderDragPairGroup = -1;
        }

        endAutomationDragGesture (false);

        stopTimer();
        session.removeChangeListener (this);
    }

    //==============================================================================
    // P2-1b: automation helpers (modes/write-on-move/read offset gesture).
    void MixerPanel::reportStatus (const juce::String& message, bool isError)
    {
        if (onStatus != nullptr)
            onStatus (localizeEngineMessage (message), isError);
    }

    void MixerPanel::reportAutomationWriteFailed()
    {
        if (onStatus != nullptr)
            reportStatus (tr (TextKey::Auto_WriteFailed), true);
    }

    void MixerPanel::reportNotPlayingHint()
    {
        if (onStatus == nullptr)
            return;

        const auto now = juce::Time::currentTimeMillis();

        if (now - lastNotPlayingHintMs < 2000)
            return;

        lastNotPlayingHintMs = now;
        reportStatus (tr (TextKey::Auto_NotPlayingHint), false);
    }

    void MixerPanel::reportPassRecorded()
    {
        if (onStatus == nullptr)
            return;

        const auto now = juce::Time::currentTimeMillis();

        if (! mixer_layout::shouldReportPassRecorded (lastPassRecordedStatusMs, now))
            return;

        lastPassRecordedStatusMs = now;
        reportStatus (tr (TextKey::Auto_PassRecorded), false);
    }

    bool MixerPanel::hasStripAutomationCurve (const StripControls& strip,
                                              Session::AutomationParameter param) const
    {
        if (strip.isMaster)
            return ! session.getMasterAutomation (param).empty();

        // FR-MX-4: a linked-pair member's volume/pan curve IS the pair curve.
        const int pairGroup = session.getLinkGroupIndexForTrack (strip.trackIndex);

        if (pairGroup >= 0)
            return ! session.getPairAutomation (pairGroup, param).empty();

        return ! session.getTrackAutomation (strip.trackIndex, param).empty();
    }

    Session::AutomationMode MixerPanel::stripAutomationMode (const StripControls& strip) const
    {
        return strip.isMaster ? session.getMasterAutomationMode()
                              : session.getAutomationMode (strip.trackIndex);
    }

    float MixerPanel::panValueAtX (const StripControls& strip, int x) const
    {
        const auto left = (float) strip.pan.getX() + 6.0f;
        const auto right = (float) strip.pan.getRight() - 6.0f;
        const auto t = juce::jlimit (0.0f, 1.0f,
                                     ((float) x - left) / juce::jmax (1.0f, right - left));
        return -1.0f + 2.0f * t;
    }

    void MixerPanel::endAutomationDragGesture (bool successStatus)
    {
        if (automationDragMode == AutomationDragMode::none)
            return;

        const auto mode = automationDragMode;
        const auto scope = automationDragScope;
        const auto track = automationDragTrack;
        const auto param = automationDragParam;
        automationDragMode = AutomationDragMode::none;

        if (mode == AutomationDragMode::write)
        {
            // A transport stop (e.g. latch closed by Stop while dragging, or the
            // transport stopped during the drag) already sealed the pass: the drag is
            // over, not an error — never show the red "Could not record" status.
            if (! session.isAutomationWriteActive())
                return;

            juce::String error;

            if (! session.endAutomationWrite (scope, track, param, error))
            {
                if (session.isAutomationWriteActive())
                    reportAutomationWriteFailed();

                return;
            }

            if (successStatus && ! session.isAutomationWriteActive())
                reportPassRecorded();
        }
        else if (mode == AutomationDragMode::offset)
        {
            if (automationDragIsPair)
                session.endPairAutomationOffsetGesture();
            else
                session.endAutomationOffsetGesture();
        }

        automationDragIsPair = false;
        automationDragPairGroup = -1;
    }

    void MixerPanel::performSingleAutomationWrite (Session::AutomationScope scope, int trackIndex,
                                                   Session::AutomationParameter parameter,
                                                   float value)
    {
        juce::String error;

        if (! session.beginAutomationWrite (scope, trackIndex, parameter, error))
        {
            reportAutomationWriteFailed();
            return;
        }

        const bool updated = session.updateAutomationWrite (scope, trackIndex, parameter,
                                                            value, error);

        if (session.isAutomationWriteActive()
            && ! session.endAutomationWrite (scope, trackIndex, parameter, error)
            && session.isAutomationWriteActive())
            reportAutomationWriteFailed();

        if (! updated)
            reportAutomationWriteFailed();
        else if (! session.isAutomationWriteActive())
            reportPassRecorded();
    }

    //==============================================================================
    void MixerPanel::rebuildStrips()
    {
        strips.clear();

        const int numTracks = session.getNumAudioTracks();

        // Collapsed to the header: no strips to lay out (paint() draws the header
        // only). Keep stripCount in step so the meter timer does not rebuild on
        // every tick.
        if (collapsed)
        {
            meters.clear();
            stripCount = numTracks;
            return;
        }

        if (numTracks <= 0 && session.getEdit() == nullptr)
        {
            stripCount = 0;
            meters.clear();
            return;
        }

        auto area = getLocalBounds().reduced (10);
        area.removeFromTop (headerHeight); // header strip (Epic 8 phase 1a)

        const int totalStrips = numTracks + 1; // + master
        const int gap = 6;
        const int masterWidth = juce::jlimit (56, 84, area.getWidth() / 8);
        const int trackSpace = area.getWidth() - masterWidth - gap * totalStrips;
        const int trackWidth = juce::jlimit (46, 88, trackSpace / juce::jmax (1, numTracks));

        int x = area.getX();

        // Only record/input tracks expose arm + input-mapping controls; imported
        // backing tracks are playback-only (BUG-2).
        const auto inputIndices = session.getInputTrackIndices();

        // A3: cue buses — return track indices (in cue order) and per-cue sends.
        const int numCues = session.getNumCueMixes();
        std::vector<int> cueReturnTracks;
        cueReturnTracks.reserve ((size_t) juce::jmax (0, numCues));

        for (int cue = 0; cue < numCues; ++cue)
            cueReturnTracks.push_back (session.getCueMix (cue).returnTrackIndex);

        auto makeStrip = [&] (bool isMaster, int trackIndex, int width)
        {
            StripControls c;
            c.isMaster = isMaster;
            c.trackIndex = trackIndex;
            c.isInput = ! isMaster && inputIndices.contains (trackIndex);

            // FR-MET-1: a mono input strip paints ONE meter column. Ask the resolved
            // mapping (Auto resolved to the device layout) how many channels the source
            // really has — an unassigned track stays stereo (playback output).
            if (c.isInput)
            {
                const auto mapping = session.getTrackInputMapping (trackIndex);
                const auto deviceChannels = session.getNumInputChannels();
                const auto resolvedLayout = resolveInputLayout (mapping.layout, deviceChannels);
                const int mappedChannels =
                    (int) mappedChannelsFor (mapping, deviceChannels).size();
                c.meterMono = mixer_meter::meterIsMono (false, true, resolvedLayout, mappedChannels);
            }

            if (! isMaster)
                for (int cue = 0; cue < numCues; ++cue)
                    if (cueReturnTracks[(size_t) cue] == trackIndex)
                    {
                        c.isReturn = true;
                        c.cueIndex = cue;
                        break;
                    }
            c.strip = juce::Rectangle<int> (x, area.getY(), width, area.getHeight());
            x += width + gap;

            auto inner = c.strip.reduced (4, 4);
            c.name = inner.removeFromTop (16);

            if (! isMaster)
            {
                // Always reserve the arm row so every strip's fader/meter stays
                // vertically aligned; only input tracks get the controls.
                auto armRow = inner.removeFromTop (18);

                if (c.isInput)
                {
                    c.arm = armRow.removeFromLeft (armRow.getWidth() / 2).reduced (1, 1);
                    armRow.removeFromLeft (2);
                    c.input = armRow.reduced (1, 1);
                }

                // Record trim row (FR-REC-4): reserved on every track strip so
                // faders stay aligned; only input tracks draw/accept it.
                auto trimRow = inner.removeFromTop (14);

                if (c.isInput)
                    c.trim = trimRow.reduced (1, 1);

                // FX chip row: reserved on every track strip so the faders stay
                // aligned; FX opens the per-track FX panel, the compact B chip is
                // the transient monitor bypass of every effect on the track.
                // On a cue RETURN track the B slot becomes the "listen" chip.
                auto fxRow = inner.removeFromTop (14);

                if (c.isReturn)
                {
                    const int listenWidth = juce::jlimit (12, 22, fxRow.getWidth() / 3);
                    c.listen = fxRow.removeFromLeft (juce::jmin (listenWidth,
                                                                 juce::jmax (0, fxRow.getWidth() - 14)))
                                   .reduced (1, 1);
                    fxRow.removeFromLeft (2);
                    c.fx = fxRow.reduced (1, 1);
                }
                else
                {
                    // P2-1d (M2): AUTO/WR badge left of B and FX; pure layout helper
                    // reserves B >= 12 px + FX >= 14 px and hides the badge on strips
                    // too narrow for a usable (>= 16 px) badge.
                    const auto fxLayout = mixer_layout::layoutTrackFxRow (fxRow);
                    c.autoBadge = fxLayout.autoBadge;
                    c.bypass = fxLayout.bypass;
                    c.fx = fxLayout.fx;
                }

                // A3: send rows (one per cue bus, up to the space that keeps a
                // usable fader). Layout is shared with `ui/BusModel.h` (unit-tested).
                if (! c.isReturn && numCues > 0)
                {
                    constexpr int bottomReserve = 20 + 18 + 4 + 14 + 24;
                    const int freeHeight = juce::jmax (0, inner.getHeight() - bottomReserve);
                    const int fitRows = freeHeight / (busmodel::sendRowHeight + busmodel::sendRowGap);
                    const int rowsToShow = juce::jlimit (0, juce::jmin (busmodel::maxSendRows, numCues),
                                                         fitRows);

                    if (rowsToShow > 0)
                    {
                        auto sendArea = inner.removeFromTop (
                            rowsToShow * (busmodel::sendRowHeight + busmodel::sendRowGap));
                        c.sends = busmodel::layoutSendRows (sendArea, rowsToShow);
                    }
                }
            }

            // P4-1: five-row master loudness read-out (LUFS-I / LUFS-S / LUFS-M
            // / TP / LRA) — height shared with the painter (MixerLayout.h).
            if (isMaster)
                c.masterMeterText = inner.removeFromTop (mixer_layout::masterMeterBlockHeight);

            c.meter = inner.removeFromRight (12);
            inner.removeFromRight (4);

            // Buttons row: the master bus has mute only (FR-MIX-1: no sibling to
            // isolate, so solo is not applicable at the master); tracks get
            // mute + solo.
            auto buttons = inner.removeFromBottom (20);

            if (isMaster)
            {
                c.mute = buttons.removeFromLeft (buttons.getWidth() / 2).reduced (1);
                buttons.removeFromLeft (2);
                c.limiterToggle = buttons.reduced (1);
            }
            else
            {
                c.mute = buttons.removeFromLeft (buttons.getWidth() / 2).reduced (1);
                buttons.removeFromLeft (2);
                c.solo = buttons.reduced (1);
            }

            if (isMaster)
                c.limiterCeiling = inner.removeFromBottom (14).reduced (1, 1);

            auto panRow = inner.removeFromBottom (18);
            inner.removeFromBottom (4);
            c.pan = panRow;

            // P2-1d: master automation badge row (14 px) ABOVE the pan row.
            if (isMaster)
                c.autoBadge = inner.removeFromBottom (14).reduced (1, 1);

            // BUG A: reserve a dedicated readout row above the fader travel so
            // the thumb can never cover the level text at the top of its throw.
            mixer_layout::splitLevelAndFader (inner, c.level, c.fader);

            return c;
        };

        for (int i = 0; i < numTracks; ++i)
            strips.push_back (makeStrip (false, i, trackWidth));

        x += gap; // visual separation before the master strip
        strips.push_back (makeStrip (true, -1, juce::jmax (56, masterWidth - gap)));

        // Preserve the meter envelopes across a rebuild when the strip count is
        // unchanged. Rebuilds are triggered by every Session change message —
        // including each fader move — so resetting them here made the meters
        // jump/flicker exactly while the engineer was riding a fader.
        if (meters.size() != strips.size())
            meters.assign (strips.size(), MeterVisual {});

        stripCount = numTracks;
    }

    //==============================================================================
    float MixerPanel::meterNormalised (float db) noexcept
    {
        return juce::jlimit (0.0f, 1.0f, (db - meterFloorDb) / (meterCeilDb - meterFloorDb));
    }

    void MixerPanel::updateMeters()
    {
        if ((int) meters.size() != (int) strips.size())
            meters.assign (strips.size(), MeterVisual {});

        // dt-based ballistics: smooth and frame-rate independent, so the meter
        // falls at a fixed dB/s instead of jumping with each UI block.
        const auto now = juce::Time::getMillisecondCounterHiRes();
        const auto dt  = lastMeterMs > 0.0 ? (float) ((now - lastMeterMs) / 1000.0)
                                           : 1.0f / 30.0f;
        lastMeterMs = now;

        for (size_t i = 0; i < strips.size(); ++i)
        {
            const auto& strip = strips[i];

            // The engine meter is read-and-clear; MainComponent owns the pump
            // (independent of the mixer's visibility) and publishes per-track /
            // master readings. The mixer only peeks them, so collapsing or
            // hiding the mixer can never freeze the meters.
            //
            // A play-back strip shows the TRACK OUTPUT (the strip IS that track, so
            // folding the fader/mute in is what the engineer hears). Only an INPUT
            // strip that is armed AND has a mapped, on-device channel shows the live
            // signal coming into the channel instead (trim included) — an unarmed,
            // unmapped or off-device input can only be heard through playback, so it
            // shows the output as well (the old always-live read made silent inputs
            // look dead and hid a muted track's silence).
            const auto reading = mixer_meter::readStrip (session, strip.trackIndex, strip.isInput);
            auto& visual = meters[i];

            // R4: real stereo metering (the strip used to collapse to max(L,R)).
            // FR-MET-1: a mono strip reads the single (max) channel into the one column.
            if (strip.meterMono)
                visual.left.update (juce::jmax (reading.peakDb[0], reading.peakDb[1]), dt);
            else
            {
                visual.left.update (reading.peakDb[0], dt);
                visual.right.update (reading.peakDb[1], dt);
            }

            if (reading.clipped)
                visual.clipHold = 60;

            visual.clipped = visual.clipHold > 0;

            if (visual.clipHold > 0)
                --visual.clipHold;
        }
    }

    void MixerPanel::timerCallback()
    {
        if (session.getNumAudioTracks() != stripCount)
            rebuildStrips();

        if (pendingWheel != PendingWheel::none
            && juce::Time::currentTimeMillis() >= pendingWheelDeadlineMs)
            flushPendingWheel();

        const auto nowMs = juce::Time::getMillisecondCounterHiRes();

        if (nowMs - lastLoudnessPollMs >= 100.0)
        {
            lastLoudnessPollMs = nowMs;
            masterLoudness = session.getMasterLoudness();
        }

        updateMeters();
        repaint();
    }

    void MixerPanel::changeListenerCallback (juce::ChangeBroadcaster*)
    {
        rebuildStrips();
        repaint();
    }

    //==============================================================================
    juce::Rectangle<int> MixerPanel::headerBounds() const
    {
        return getLocalBounds().removeFromTop (headerHeight);
    }

    void MixerPanel::setCollapsed (bool shouldBeCollapsed)
    {
        if (collapsed == shouldBeCollapsed)
            return;

        collapsed = shouldBeCollapsed;
        rebuildStrips();
        repaint();
    }

    void MixerPanel::setAutomationLaneState (int trackIndex, bool trackLaneOpen,
                                             bool masterLaneOpen)
    {
        if (automationLaneTrackIndex == trackIndex && automationLaneOpen == trackLaneOpen
            && automationMasterLaneOpen == masterLaneOpen)
            return;

        automationLaneTrackIndex = trackIndex;
        automationLaneOpen = trackLaneOpen;
        automationMasterLaneOpen = masterLaneOpen;
        repaint();
    }

    //==============================================================================
    juce::Rectangle<int> MixerPanel::headerBypassBounds() const
    {
        auto area = headerBounds().reduced (12, 0);
        area.removeFromRight (18);   // collapse chevron
        area.removeFromRight (6);
        const auto label = tr (TextKey::Mixer_FxBypassChip);
        const auto width = juce::jmax (56,
                                       juce::GlyphArrangement::getStringWidthInt (
                                           brand::uiSemiBold (10.0f), label)
                                           + 14);
        return area.removeFromRight (juce::jmin (width, juce::jmax (0, area.getWidth() - 12)))
            .reduced (1, 3);
    }

    juce::Rectangle<int> MixerPanel::headerBusesBounds() const
    {
        auto area = headerBounds().reduced (12, 0);
        area.removeFromRight (18);   // collapse chevron
        area.removeFromRight (6);

        const auto bypass = headerBypassBounds();

        if (bypass.getX() > area.getX())
            area.setRight (bypass.getX() - 6);

        const auto label = tr (TextKey::Bus_PanelTitle);
        const auto width = juce::jmax (44,
                                       juce::GlyphArrangement::getStringWidthInt (
                                           brand::uiSemiBold (10.0f), label)
                                           + 14);
        return area.removeFromRight (juce::jmin (width, juce::jmax (0, area.getWidth() - 12)))
            .reduced (1, 3);
    }

    juce::Rectangle<int> MixerPanel::headerMasterFxBounds() const
    {
        auto area = headerBounds().reduced (12, 0);
        area.removeFromRight (18);   // collapse chevron
        area.removeFromRight (6);

        const auto bypass = headerBypassBounds();
        const auto buses = headerBusesBounds();

        if (buses.getX() > area.getX())
            area.setRight (buses.getX() - 6);
        else if (bypass.getX() > area.getX())
            area.setRight (bypass.getX() - 6);

        const auto label = tr (TextKey::Master_FxChip);
        const auto width = juce::jmax (56,
                                       juce::GlyphArrangement::getStringWidthInt (
                                           brand::uiSemiBold (10.0f), label)
                                           + 14);
        return area.removeFromRight (juce::jmin (width, juce::jmax (0, area.getWidth() - 12)))
            .reduced (1, 3);
    }

    juce::String MixerPanel::getTooltip()
    {
        if (session.getNumAudioTracks() > 0
            && headerBypassBounds().contains (getMouseXYRelative()))
            return tr (TextKey::Mixer_MonitorBypassTip);

        if (session.getNumAudioTracks() > 0
            && headerBusesBounds().contains (getMouseXYRelative()))
            return tr (TextKey::Bus_PanelTip);

        if (session.getNumAudioTracks() > 0
            && headerMasterFxBounds().contains (getMouseXYRelative()))
            return tr (TextKey::Master_FxTip);

        for (auto& strip : strips)
            if (strip.isMaster && ! strip.masterMeterText.isEmpty()
                && strip.masterMeterText.contains (getMouseXYRelative()))
                return tr (TextKey::Master_ResetTip);

        for (auto& strip : strips)
        {
            if (! strip.autoBadge.isEmpty()
                && strip.autoBadge.contains (getMouseXYRelative()))
            {
                const auto mode = strip.isMaster
                                      ? session.getMasterAutomationMode()
                                      : session.getAutomationMode (strip.trackIndex);
                return tr (TextKey::Auto_BadgeTip,
                           { { "mode", tr (autolane::modeTextKey (mode)) } });
            }

            if (! strip.bypass.isEmpty()
                && strip.bypass.contains (getMouseXYRelative()))
                return tr (TextKey::Mixer_TrackBypassTip);

            if (strip.isReturn && ! strip.listen.isEmpty()
                && strip.listen.contains (getMouseXYRelative()))
                return tr (TextKey::Bus_ListenTip);

            for (int si = 0; si < (int) strip.sends.size(); ++si)
                if (strip.sends[(size_t) si].row.contains (getMouseXYRelative()))
                {
                    const auto busName = session.getCueMix (si).name;
                    return busmodel::sendTooltip (session.getTrackName (strip.trackIndex), busName);
                }
        }

        return {};
    }

    void MixerPanel::paint (juce::Graphics& g)
    {
        auto full = getLocalBounds();
        g.setColour (brand::bgPanel);
        g.fillRoundedRectangle (full.toFloat(), 8.0f);

        // Header strip: always visible, the whole strip is the collapse toggle.
        // Round the top corners to follow the panel contour, then square off the
        // bottom edge so it meets the body flush (a plain fillRect left square
        // top corners over the rounded panel — low-6).
        auto header = full.removeFromTop (headerHeight);
        g.setColour (brand::bgTertiary);
        g.fillRoundedRectangle (header.toFloat(), 8.0f);
        g.fillRect (header.withTop (header.getBottom() - 8).toFloat());

        const int numTracks = session.getNumAudioTracks();
        const bool hasChannels = numTracks > 0;

        const auto title = hasChannels
                               ? (numTracks == 1
                                      ? tr (TextKey::Mixer_TitleOneChannel, { { "n", juce::String (numTracks) } })
                                      : tr (TextKey::Mixer_TitleManyChannels, { { "n", juce::String (numTracks) } }))
                               : tr (TextKey::Mixer_TitleNoChannels);

        auto titleArea = header.reduced (12, 0);
        auto toggleArea = titleArea.removeFromRight (18);

        const auto bypassChipBounds = headerBypassBounds();
        const auto busesChipBounds = headerBusesBounds();
        const auto masterChipBounds = headerMasterFxBounds();

        if (hasChannels && ! masterChipBounds.isEmpty())
            titleArea.removeFromRight (juce::jmin (
                titleArea.getWidth(),
                juce::jmax (0, titleArea.getRight() - (masterChipBounds.getX() - 6))));

        if (hasChannels && ! busesChipBounds.isEmpty())
            titleArea.removeFromRight (juce::jmin (
                titleArea.getWidth(),
                juce::jmax (0, titleArea.getRight() - (busesChipBounds.getX() - 6))));

        if (hasChannels && ! bypassChipBounds.isEmpty())
            titleArea.removeFromRight (juce::jmin (
                titleArea.getWidth(),
                juce::jmax (0, titleArea.getRight() - (bypassChipBounds.getX() - 6))));

        juce::Rectangle<int> bypassBannerBounds;

        if (hasChannels && session.isMonitoringBypassActive())
        {
            const auto banner = tr (TextKey::Mixer_MonitorBypassBanner);
            const auto bannerWidth = juce::GlyphArrangement::getStringWidthInt (
                                         brand::uiSemiBold (10.0f), banner)
                                     + 8;
            const auto width = juce::jmin (bannerWidth, titleArea.getWidth());

            if (width >= 28)
                bypassBannerBounds = titleArea.removeFromRight (width).reduced (1, 3);
        }

        g.setColour (hasChannels ? brand::textSecondary : brand::textDisabled);
        g.setFont (brand::uiMedium (12.0f));
        g.drawText (title, titleArea, juce::Justification::centredLeft);

        if (! bypassBannerBounds.isEmpty())
        {
            g.setColour (brand::warning.withAlpha (0.18f));
            g.fillRoundedRectangle (bypassBannerBounds.toFloat(), 4.0f);
            g.setColour (brand::warning);
            g.setFont (brand::uiSemiBold (10.0f));
            g.drawText (tr (TextKey::Mixer_MonitorBypassBanner), bypassBannerBounds,
                        juce::Justification::centred, true);
        }

        drawHeaderChevron (g, toggleArea, collapsed,
                           hasChannels ? brand::textSecondary : brand::textDisabled);

        // Global monitoring A/B chip (never part of a render).
        if (hasChannels && ! headerBypassBounds().isEmpty())
        {
            const auto chip = headerBypassBounds();
            const bool active = session.isMonitoringBypassActive()
                                && session.getMonitoringBypassScope()
                                       == Session::MonitoringBypassScope::allFx;
            g.setColour (active ? brand::warning.withAlpha (0.22f) : brand::bgPanel);
            g.fillRoundedRectangle (chip.toFloat(), 4.0f);
            g.setColour (active ? brand::warning : brand::border);
            g.drawRoundedRectangle (chip.toFloat().reduced (0.5f), 4.0f, 1.0f);
            g.setColour (active ? brand::warning : brand::textSecondary);
            g.setFont (brand::uiSemiBold (10.0f));
            g.drawText (tr (TextKey::Mixer_FxBypassChip), chip,
                        juce::Justification::centred, true);
        }

        // A3: buses panel chip (enabled whenever there are channels; the panel
        // creates the first bus).
        if (hasChannels && ! headerBusesBounds().isEmpty())
        {
            const auto chip = headerBusesBounds();
            const bool active = session.getListeningCueMixIndex() >= 0;
            g.setColour (active ? brand::accentMuted : brand::bgPanel);
            g.fillRoundedRectangle (chip.toFloat(), 4.0f);
            g.setColour (active ? brand::accent : brand::border);
            g.drawRoundedRectangle (chip.toFloat().reduced (0.5f), 4.0f, 1.0f);
            g.setColour (active ? brand::textPrimary : brand::textSecondary);
            g.setFont (brand::uiSemiBold (10.0f));
            g.drawText (tr (TextKey::Bus_PanelTitle), chip,
                        juce::Justification::centred, true);
        }

        // P3-2: master chain chip.
        if (hasChannels && ! headerMasterFxBounds().isEmpty())
        {
            const auto chip = headerMasterFxBounds();
            g.setColour (brand::bgPanel);
            g.fillRoundedRectangle (chip.toFloat(), 4.0f);
            g.setColour (brand::border);
            g.drawRoundedRectangle (chip.toFloat().reduced (0.5f), 4.0f, 1.0f);
            g.setColour (brand::textSecondary);
            g.setFont (brand::uiSemiBold (10.0f));
            g.drawText (tr (TextKey::Master_FxChip), chip,
                        juce::Justification::centred, true);
        }

        if (collapsed)
            return;

        if (strips.empty())
        {
            g.setColour (brand::textTertiary);
            g.setFont (brand::uiRegular (12.0f));
            g.drawText (tr (TextKey::Mixer_NoTracks), full.reduced (12), juce::Justification::centred);
            return;
        }

        for (size_t i = 0; i < strips.size(); ++i)
        {
            const auto& strip = strips[i];
            const auto gainDb = strip.isMaster ? session.getMasterGainDb()
                                               : session.getTrackGainDb (strip.trackIndex);
            const auto pan = strip.isMaster ? session.getMasterPan()
                                            : session.getTrackPan (strip.trackIndex);
            const auto muted = strip.isMaster ? session.isMasterMuted()
                                              : session.isTrackMuted (strip.trackIndex);
            const auto soloed = ! strip.isMaster && session.isTrackSolo (strip.trackIndex);
            const auto armed = ! strip.isMaster && session.isTrackArmed (strip.trackIndex);

            drawStrip (g, strip, meters[i], gainDb, pan, muted, soloed, armed);
        }
    }

    void MixerPanel::drawStrip (juce::Graphics& g, const StripControls& strip, const MeterVisual& meter,
                                float gainDb, float pan, bool muted, bool soloed, bool armed)
    {
        // Card background.
        g.setColour (strip.isMaster ? brand::bgElevated : brand::bgTertiary);
        g.fillRoundedRectangle (strip.strip.toFloat().reduced (1.0f), 6.0f);

        // Name. P2-1d (M-5): the AUTO/WR automation badge lives in the fxRow below
        // (UX §2.4(D) has ONE badge per strip — the old P2-1b name-row WR badge is
        // gone so WR is not shown twice).
        g.setColour (brand::textPrimary);
        g.setFont (brand::uiMedium (11.0f));
        auto stripName = strip.isMaster ? tr (TextKey::Mixer_Master)
                                        : session.getTrackName (strip.trackIndex);
        auto stripNameArea = strip.name;

        // P3-2 / P4-1: live master loudness block (LUFS-I / LUFS-S / LUFS-M / TP / LRA).
        if (strip.isMaster && ! strip.masterMeterText.isEmpty())
        {
            const auto& r = masterLoudness;
            auto area = strip.masterMeterText;
            const auto lineH = mixer_layout::masterMeterLineHeight (area.getHeight());
            g.setFont (brand::monoRegular (8.0f));

            auto drawMeterLine = [&] (const juce::String& text)
            {
                if (area.getHeight() <= 0)
                    return;

                auto row = area.removeFromTop (juce::jmin (lineH, area.getHeight()));
                g.setColour (brand::textSecondary);
                g.drawFittedText (text, row, juce::Justification::centredLeft, 1);
            };

            drawMeterLine (mastermeter::line (TextKey::Master_MeterIntegrated,
                                              mastermeter::formatLufs (r.integratedLufs,
                                                                       r.integratedValid)));
            drawMeterLine (mastermeter::line (TextKey::Master_MeterShort,
                                              mastermeter::formatLufs (r.shortTermLufs,
                                                                       r.shortTermValid)));
            drawMeterLine (mastermeter::line (TextKey::Master_MeterMomentary,
                                              mastermeter::formatMomentaryLufs (
                                                  r.momentaryLufs, r.momentaryValid)));
            drawMeterLine (mastermeter::line (
                TextKey::Master_MeterTruePeak,
                mastermeter::formatTruePeak (
                    r.truePeakDb,
                    mastermeter::truePeakReadingValid (r.available,
                                                       r.integratedValid || r.shortTermValid
                                                           || r.momentaryValid,
                                                       r.truePeakDb))));
            drawMeterLine (mastermeter::line (TextKey::Master_MeterRange,
                                              mastermeter::formatLufs (r.loudnessRangeLu,
                                                                       r.loudnessRangeValid)));
        }

        if (strip.isReturn)
            stripName = tr (TextKey::Bus_ReturnPrefix) + " " + stripName;

        g.drawText (stripName, stripNameArea, juce::Justification::centred, true);

        // A3: per-cue send rows in a track strip (chip = enabled, bar = level).
        for (int si = 0; si < (int) strip.sends.size(); ++si)
        {
            const auto& layout = strip.sends[(size_t) si];
            const bool enabled = session.isCueSendEnabled (strip.trackIndex, si);
            const float levelDb = session.getCueSendLevelDb (strip.trackIndex, si);

            g.setColour (enabled ? brand::accentMuted : brand::bgPanel);
            g.fillRoundedRectangle (layout.chip.toFloat(), 3.0f);
            g.setColour (enabled ? brand::accent : brand::border);
            g.drawRoundedRectangle (layout.chip.toFloat().reduced (0.5f), 3.0f, 1.0f);
            g.setColour (enabled ? brand::textPrimary : brand::textTertiary);
            g.setFont (brand::uiSemiBold (8.0f));
            g.drawText (busmodel::sendChipText (si + 1), layout.chip,
                        juce::Justification::centred, true);

            const auto bar = layout.bar.toFloat();
            g.setColour (brand::meterTrough);
            g.fillRoundedRectangle (bar, 2.0f);
            const auto pos = busmodel::sendDbToPos (levelDb);

            if (pos > 0.0f)
            {
                g.setColour (enabled ? brand::accent : brand::textDisabled);
                g.fillRoundedRectangle (bar.withWidth (juce::jmax (2.0f, bar.getWidth() * pos)), 2.0f);
            }

            g.setColour (brand::textTertiary);
            g.setFont (brand::monoRegular (8.5f));
            g.drawText (busmodel::sendDbText (levelDb), layout.value,
                        juce::Justification::centredRight, false);
        }

        // RT-4: unassigned / off-device input tracks are not armable; their chip
        // shows "No input" (valid) or a dimmed dash (invalid) instead of a fake code.
        const auto inputMapping = strip.isInput ? session.getTrackInputMapping (strip.trackIndex)
                                                : InputMapping {};
        const bool inputAssigned = strip.isInput && inputMapping.layout != InputLayout::None;
        const bool inputAvailable = strip.isInput
                                    && session.getTrackInputProblem (strip.trackIndex).isEmpty();

        // Record-arm chip (FR-REC-2). Only input tracks with a usable input are
        // armable (RT-4): unassigned / off-device tracks show a disabled arm.
        if (strip.isInput && ! strip.arm.isEmpty())
        {
            const bool armable = inputAssigned && inputAvailable;
            const auto a = strip.arm;
            g.setColour (armed ? brand::accentMuted : brand::bgPanel);
            g.fillRoundedRectangle (a.toFloat(), 4.0f);
            g.setColour (! armable ? brand::textDisabled : (armed ? brand::accent : brand::border));
            g.drawRoundedRectangle (a.toFloat().reduced (0.5f), 4.0f, 1.0f);
            g.setColour (! armable ? brand::textDisabled : (armed ? brand::accent : brand::textSecondary));
            g.setFont (brand::uiSemiBold (11.0f));
            g.drawText ("R", a, juce::Justification::centred);
        }

        // Input-assignment chip (FR-REC-3): layout code + 1-based hardware
        // channel, e.g. "M1", "S2", "A1", "N1". Click to open the mapping menu.
        // Input tracks only — imported/backing tracks are playback-only (BUG-2).
        if (strip.isInput && ! strip.input.isEmpty())
        {
            const auto i = strip.input;
            g.setColour (brand::bgPanel);
            g.fillRoundedRectangle (i.toFloat(), 4.0f);
            g.setColour (brand::border);
            g.drawRoundedRectangle (i.toFloat().reduced (0.5f), 4.0f, 1.0f);
            g.setFont (brand::uiMedium (10.0f));

            if (! inputAssigned)
            {
                // Unassigned (RT-4): a valid state, not a fake "1".
                g.setColour (brand::textTertiary);
                g.setFont (brand::uiMedium (9.0f));
                g.drawText (tr (TextKey::Mixer_NoInput), i, juce::Justification::centred);
            }
            else if (inputAvailable)
            {
                juce::String code;
                switch (inputMapping.layout)
                {
                    case InputLayout::Mono:         code = "M"; break;
                    case InputLayout::Stereo:       code = "S"; break;
                    case InputLayout::MultiChannel: code = "N"; break;
                    case InputLayout::None:         code = ""; break; // unreachable here
                    case InputLayout::Auto:
                    default:                        code = "A"; break;
                }

                g.setColour (brand::textSecondary);
                g.drawText (code + juce::String (inputMapping.firstChannel + 1), i,
                            juce::Justification::centred);
            }
            else
            {
                // Off the device: concrete degradation, not a raw channel code.
                g.setColour (brand::textDisabled);
                g.drawText ("-", i, juce::Justification::centred);
            }
        }

        // Record trim (FR-REC-4): a small horizontal bar, 0 dB centred, that
        // scales the input before it is monitored and recorded. Input tracks only.
        if (strip.isInput && ! strip.trim.isEmpty())
        {
            const auto trimDb = session.getTrackInputGainDb (strip.trackIndex);

            auto trimArea = strip.trim;
            auto valueArea = trimArea.removeFromLeft (26);
            auto barArea = trimArea;

            const auto left = (float) barArea.getX() + 3.0f;
            const auto right = (float) barArea.getRight() - 3.0f;
            const auto cy = (float) barArea.getCentreY();

            g.setColour (brand::meterTrough);
            g.fillRoundedRectangle (juce::Rectangle<float> (left, cy - 1.5f, juce::jmax (1.0f, right - left), 3.0f), 1.5f);

            // 0 dB centre tick: where the trim law is at unity (0.5; the
            // S-curve is symmetric about it).
            const auto centreX = left + fader::inputTrim.unityPos() * (right - left);
            g.setColour (brand::border);
            g.fillRect (juce::Rectangle<float> (centreX - 0.5f, cy - 3.5f, 1.0f, 7.0f));

            const auto thumbX = left + fader::inputTrim.dbToPos (trimDb) * (right - left);

            g.setColour (std::abs (trimDb) > 0.05f ? brand::accent : brand::textPrimary);
            g.fillEllipse (thumbX - 3.0f, cy - 3.0f, 6.0f, 6.0f);

            g.setColour (brand::textTertiary);
            g.setFont (brand::monoRegular (9.0f));
            g.drawText (juce::String (trimDb, 1), valueArea, juce::Justification::centred);
        }

        drawMeter (g, strip.meter, meter, strip.meterMono);

        // Fader.
        const auto& f = strip.fader;
        const auto cx = (float) f.getCentreX();
        float top = 0.0f, bottom = 0.0f;
        mixer_layout::faderTravelExtents (f, top, bottom);
        // Fader law is linear in dB (FaderTaper.h): the thumb sits at the taper
        // position for the stored dB, and bottoms out to a mute detent. The
        // gain label shows "-inf" once the taper is at/below its floor.
        const auto t = fader::level.dbToPos (gainDb);
        const auto thumbY = mixer_layout::faderThumbY (f, t);

        g.setColour (brand::meterTrough);
        g.fillRoundedRectangle (juce::Rectangle<float> (cx - 2.0f, top, 4.0f, bottom - top), 2.0f);

        g.setColour (muted ? brand::textDisabled : brand::accent);
        g.fillRoundedRectangle (juce::Rectangle<float> (cx - 2.0f, thumbY, 4.0f, bottom - thumbY), 2.0f);

        g.setColour (brand::textPrimary);
        g.fillRoundedRectangle (juce::Rectangle<float> (cx - 9.0f, thumbY - 3.0f, 18.0f, 6.0f), 3.0f);

        // Level readout, drawn in its own reserved row above the fader travel so
        // the thumb can never overlap it (BUG A).
        g.setColour (brand::textTertiary);
        g.setFont (brand::monoRegular (10.0f));
        g.drawText (fader::level.isSilentDb (gainDb) ? juce::String ("-inf")
                                                     : juce::String (gainDb, 1),
                    strip.level, juce::Justification::centred);

        // Pan (per track and master, FR-MIX-1).
        const auto& p = strip.pan;
        const auto pcx = (float) p.getCentreY();
        g.setColour (brand::meterTrough);
        g.fillRoundedRectangle (juce::Rectangle<float> ((float) p.getX() + 6.0f, pcx - 1.5f,
                                                        (float) p.getWidth() - 12.0f, 3.0f), 1.5f);
        const auto panX = (float) juce::jmap (juce::jlimit (-1.0f, 1.0f, pan), -1.0f, 1.0f,
                                              (float) p.getX() + 6.0f, (float) p.getRight() - 6.0f);
        g.setColour (brand::textPrimary);
        g.fillEllipse (panX - 3.5f, pcx - 3.5f, 7.0f, 7.0f);

        // Mute (per track and master) / Solo (tracks only — the master bus has no
        // sibling to isolate, so master solo is not applicable).
        auto drawChip = [&] (juce::Rectangle<int> area, const juce::String& label, bool on,
                             juce::Colour onColour)
        {
            const auto colour = on ? onColour : brand::textSecondary;
            g.setColour (on ? onColour.withAlpha (0.22f) : brand::bgPanel);
            g.fillRoundedRectangle (area.toFloat(), 4.0f);
            g.setColour (on ? onColour : brand::border);
            g.drawRoundedRectangle (area.toFloat().reduced (0.5f), 4.0f, 1.0f);
            g.setColour (colour);
            g.setFont (brand::uiSemiBold (11.0f));
            g.drawText (label, area, juce::Justification::centred);
        };

        drawChip (strip.mute, "M", muted, brand::record);

        if (! strip.isMaster)
        {
            drawChip (strip.solo, "S", soloed, brand::warning);
            drawChip (strip.fx, "FX", false, brand::accent);

            if (strip.isReturn && ! strip.listen.isEmpty())
            {
                const bool listening = session.isCueMixListening (strip.cueIndex);
                drawChip (strip.listen, "L", listening, brand::accent);
            }
            else if (! strip.bypass.isEmpty())
            {
                const bool bypassed = session.isMonitoringBypassActive()
                                      && session.getMonitoringBypassScope()
                                             == Session::MonitoringBypassScope::trackFx
                                      && session.getMonitoringBypassTrackIndex()
                                             == strip.trackIndex;
                drawChip (strip.bypass, "B", bypassed, brand::warning);
            }
        }
        else
        {
            // R4-3: monitor limiter lives in the master strip (not in the render).
            drawChip (strip.limiterToggle, "LIM", session.isMonitorLimiterEnabled(),
                      brand::success);
            g.setColour (brand::textSecondary);
            g.setFont (brand::monoRegular (8.0f));
            g.drawFittedText (
                juce::String (session.getMonitorLimiterCeilingDb(), 1) + juce::String (" dB")
                    + "  " + tr (TextKey::Master_MeterGr) + " "
                    + mastermeter::formatGainReduction (
                          session.peekMonitorLimiterGainReductionDb()),
                strip.limiterCeiling, juce::Justification::centred, 1);
        }

        // P2-1d: compact AUTO / WR automation badge (UX §2.3):
        //   idle   = bgPanel + border + textSecondary,
        //   armed  = accentMuted + accent border/text (lane open for this target or
        //            the target's mode != Read),
        //   writing = brand::record @22% + record text/border (WR wins over armed),
        //   busy   = textDisabled (offline render owns the Edit).
        if (! strip.autoBadge.isEmpty())
        {
            const auto badgeBusy = ! isEnabled();
            const auto autoMode = strip.isMaster ? session.getMasterAutomationMode()
                                                 : session.getAutomationMode (strip.trackIndex);
            const bool writing = strip.isMaster
                                     ? session.isMasterAutomationRecording()
                                     : (session.isAutomationRecording (strip.trackIndex)
                                        || session.isAnyTrackPluginParameterRecording (
                                            strip.trackIndex));
            const bool laneOpen = strip.isMaster
                                      ? automationMasterLaneOpen
                                      : (automationLaneOpen
                                         && automationLaneTrackIndex == strip.trackIndex);
            const bool pluginCurve = strip.isMaster
                                         ? session.hasMasterPluginAutomationCurve()
                                         : session.hasTrackPluginAutomationCurve (strip.trackIndex);
            const bool armed = writing || laneOpen || pluginCurve
                               || autoMode != Session::AutomationMode::read;
            const auto badgeRect = strip.autoBadge.toFloat().reduced (0.5f);

            if (writing)
            {
                g.setColour (brand::record.withAlpha (0.22f));
                g.fillRoundedRectangle (badgeRect, 3.0f);
                g.setColour (brand::record);
                g.drawRoundedRectangle (badgeRect, 3.0f, 1.0f);
            }
            else if (armed)
            {
                g.setColour (brand::accentMuted);
                g.fillRoundedRectangle (badgeRect, 3.0f);
                g.setColour (badgeBusy ? brand::border : brand::accent);
                g.drawRoundedRectangle (badgeRect, 3.0f, 1.0f);
            }
            else
            {
                g.setColour (brand::bgPanel);
                g.fillRoundedRectangle (badgeRect, 3.0f);
                g.setColour (brand::border);
                g.drawRoundedRectangle (badgeRect, 3.0f, 1.0f);
            }

            g.setColour (badgeBusy ? brand::textDisabled
                                   : (writing ? brand::record
                                              : (armed ? brand::accent : brand::textSecondary)));
            g.setFont (brand::uiSemiBold (8.0f));
            g.drawText (tr (writing ? TextKey::Auto_BadgeWrite : TextKey::Auto_Badge),
                        strip.autoBadge, juce::Justification::centred, true);
        }
    }

    void MixerPanel::drawMeter (juce::Graphics& g, juce::Rectangle<int> area,
                                const MeterVisual& meter, bool mono)
    {
        auto bar = area.reduced (2, 0).toFloat();
        g.setColour (brand::meterTrough);
        g.fillRoundedRectangle (bar, 2.0f);

        const auto gap = 2.0f;
        const auto channelWidth = mono ? bar.getWidth() : (bar.getWidth() - gap) * 0.5f;

        auto drawChannel = [&] (float x, const MeterBallistics& ballistics)
        {
            const auto level = meterNormalised (ballistics.getDb());
            const auto hold  = meterNormalised (ballistics.getHoldDb());
            const auto fill = bar.getHeight() * level;
            const juce::Rectangle<float> channel (x, bar.getY(), channelWidth, bar.getHeight());

            g.setColour (brand::vuGreen);
            g.fillRoundedRectangle (channel.withTrimmedTop (bar.getHeight() - fill), 2.0f);

            const auto holdY = bar.getY() + bar.getHeight() * (1.0f - hold);

            if (hold > 0.0f)
            {
                g.setColour (brand::vuYellow);
                g.fillRect (juce::Rectangle<float> (x, holdY - 1.0f, channelWidth, 2.0f));
            }
        };

        if (mono)
        {
            // FR-MET-1: a mono source gets ONE full-width column (no duplicated L/R).
            drawChannel (bar.getX(), meter.left);
        }
        else
        {
            drawChannel (bar.getX(), meter.left);
            drawChannel (bar.getX() + channelWidth + gap, meter.right);
        }

        if (meter.clipped)
        {
            g.setColour (brand::vuRed);
            g.fillRoundedRectangle (bar.withHeight (3.0f), 1.5f);
        }
    }

    //==============================================================================
    void MixerPanel::resized()
    {
        rebuildStrips();
    }

    //==============================================================================
    // FR-MX-9: wheel over a fader / trim = 0.1 dB per notch (trackpad deltas
    // accumulate); a burst writes once after a short debounce.
    void MixerPanel::mouseWheelMove (const juce::MouseEvent& e,
                                     const juce::MouseWheelDetails& wheel)
    {
        if (! collapsed && session.getEdit() != nullptr)
        {
            const auto pos = e.getPosition();

            for (size_t i = 0; i < strips.size(); ++i)
            {
                const auto& strip = strips[i];

                if (strip.fader.contains (pos))
                {
                    handleWheelFader (strip, (int) i, wheel);
                    return;
                }

                if (strip.isInput && strip.trim.contains (pos))
                {
                    handleWheelTrim (strip, (int) i, wheel);
                    return;
                }
            }
        }

        // Not over a fader/trim: let the parent keep its scroll gesture.
        juce::Component::mouseWheelMove (e, wheel);
    }

    void MixerPanel::handleWheelFader (const StripControls& strip, int stripIndex,
                                       const juce::MouseWheelDetails& wheel)
    {
        if (wheelTargetPart != 1 || wheelTargetStrip != stripIndex)
        {
            flushPendingWheel();
            wheelAccumulator.reset();
            wheelTargetPart = 1;
            wheelTargetStrip = stripIndex;
        }

        const int steps = wheelAccumulator.takeSteps (wheel.deltaY, wheel.isSmooth);

        if (steps == 0)
            return;

        const auto scope = strip.isMaster ? Session::AutomationScope::master
                                          : Session::AutomationScope::track;
        const int trackIndex = strip.isMaster ? -1 : strip.trackIndex;
        const int pairGroup = strip.isMaster ? -1
                                             : session.getLinkGroupIndexForTrack (strip.trackIndex);
        const auto mode = stripAutomationMode (strip);
        const bool playing = session.isPlaying();
        const bool recording = session.isRecording();
        const bool hasCurve = hasStripAutomationCurve (strip, Session::AutomationParameter::Volume);

        // P2-1b: playing + writing mode -> write-on-move burst (one gesture per wheel
        // burst; the debounce closes it and saves once, like the trim gesture).
        if (automation::writesOnValueChange (playing, mode, recording))
        {
            juce::String error;
            const bool continuing = wheelWriteGesture && wheelWriteScope == scope
                                    && wheelWriteTrack == trackIndex;

            if (! continuing)
            {
                flushPendingWheel();

                if (! session.beginAutomationWrite (scope, trackIndex,
                                                    Session::AutomationParameter::Volume, error))
                {
                    reportAutomationWriteFailed();
                    return;
                }

                wheelWriteGesture = true;
                wheelWriteScope = scope;
                wheelWriteTrack = trackIndex;
                pendingWheel = PendingWheel::writeGesture;
                pendingWheelDeadlineMs = juce::Time::currentTimeMillis() + wheelFlushDelayMs;
            }

            const auto currentDb = session.getAutomationValue (scope, trackIndex,
                                                               Session::AutomationParameter::Volume);
            const auto targetDb = faderdrag::applyWheelDb (fader::level, currentDb, steps);

            if (! faderdrag::dbEqual (currentDb, targetDb))
            {
                const float valueForWrite = faderdrag::isMuteDb (targetDb) ? -100.0f : targetDb;

                if (session.updateAutomationWrite (scope, trackIndex,
                                                   Session::AutomationParameter::Volume,
                                                   valueForWrite, error))
                {
                    pendingWheelDeadlineMs = juce::Time::currentTimeMillis() + wheelFlushDelayMs;
                    repaint();
                }
                else if (! session.isAutomationWriteActive())
                {
                    // The pass was closed by a transport stop (or never existed):
                    // nothing to record, no red status.
                    wheelWriteGesture = false;

                    if (pendingWheel == PendingWheel::writeGesture)
                        pendingWheel = PendingWheel::none;
                }
                else
                {
                    reportAutomationWriteFailed();
                }
            }

            return;
        }

        // Read + playing + curve: trim/offset the curve (track volume keeps the
        // legacy gesture path; master volume uses the generalized offset gesture).
        if (playing && ! recording && mode == Session::AutomationMode::read && hasCurve)
        {
            juce::String error;

            if (! strip.isMaster)
            {
                // FR-MX-4: a linked-pair member trims the PAIR curve (one gesture
                // for both members; the pair API keeps the pair together).
                if (pairGroup >= 0)
                {
                    if (pendingWheel != PendingWheel::curveGesture && ! wheelPairGesture)
                    {
                        flushPendingWheel();
                        wheelPairGroup = pairGroup;
                        wheelPairGesture = session.beginPairAutomationOffsetGesture (
                            pairGroup, Session::AutomationParameter::Volume, error);

                        if (! wheelPairGesture && onStatus != nullptr && error.isNotEmpty())
                            reportStatus (error, true);
                    }

                    if (wheelPairGesture)
                    {
                        const auto deltaDb = (float) steps * faderdrag::stepDb;

                        if (session.offsetPairAutomation (wheelPairGroup,
                                                          Session::AutomationParameter::Volume,
                                                          deltaDb, error, /*persist*/ false))
                        {
                            pendingWheel = PendingWheel::curveGesture;
                            pendingWheelDeadlineMs = juce::Time::currentTimeMillis()
                                                     + wheelFlushDelayMs;
                            repaint();
                        }
                        else
                        {
                            wheelPairGesture = false;
                            session.endPairAutomationOffsetGesture();

                            if (onStatus != nullptr && error.isNotEmpty())
                                reportStatus (error, true);
                        }

                        return;
                    }
                }
                else
                {
                    if (pendingWheel != PendingWheel::curveGesture && ! wheelCurveGesture)
                    {
                        flushPendingWheel();
                        // Legacy single-track volume trim gesture.
                        wheelCurveGesture = session.beginAutomationOffsetGesture (
                            Session::AutomationScope::track, strip.trackIndex,
                            Session::AutomationParameter::Volume, error);

                        if (! wheelCurveGesture && onStatus != nullptr && error.isNotEmpty())
                            reportStatus (error, true);
                    }

                    if (wheelCurveGesture)
                    {
                        const auto deltaDb = (float) steps * faderdrag::stepDb;

                        if (session.offsetTrackVolumeAutomation (strip.trackIndex, deltaDb, error,
                                                                 /*persist*/ false))
                        {
                            pendingWheel = PendingWheel::curveGesture;
                            pendingWheelDeadlineMs = juce::Time::currentTimeMillis()
                                                     + wheelFlushDelayMs;
                            repaint();
                        }
                        else
                        {
                            wheelCurveGesture = false;
                            session.endTrackVolumeAutomationGesture();

                            if (onStatus != nullptr && error.isNotEmpty())
                                reportStatus (error, true);
                        }

                        return;
                    }
                }
                // Gesture could not start: fall through to the plain fader path.
            }
            else
            {
                if (! wheelOffsetGesture)
                {
                    flushPendingWheel();

                    if (session.beginAutomationOffsetGesture (scope, -1,
                                                              Session::AutomationParameter::Volume,
                                                              error))
                    {
                        wheelOffsetGesture = true;
                        wheelOffsetScope = scope;
                        wheelOffsetTrack = -1;
                    }
                    else if (onStatus != nullptr && error.isNotEmpty())
                    {
                        reportStatus (error, true);
                    }
                }

                if (wheelOffsetGesture)
                {
                    const auto deltaDb = (float) steps * faderdrag::stepDb;

                    if (session.offsetAutomation (wheelOffsetScope, wheelOffsetTrack,
                                                  Session::AutomationParameter::Volume,
                                                  deltaDb, error, /*persist*/ false))
                    {
                        pendingWheel = PendingWheel::curveGesture;
                        pendingWheelDeadlineMs = juce::Time::currentTimeMillis() + wheelFlushDelayMs;
                        repaint();
                    }
                    else
                    {
                        wheelOffsetGesture = false;
                        session.endAutomationOffsetGesture();

                        if (onStatus != nullptr && error.isNotEmpty())
                            reportStatus (error, true);
                    }

                    return;
                }
            }
        }

        // Stopped (or Read without a curve): static fader value as before; in a
        // writing mode the hint explains why nothing is recorded.
        if (! playing && ! recording && mode != Session::AutomationMode::read)
            reportNotPlayingHint();

        const float current = strip.isMaster ? session.getMasterGainDb()
                                             : session.getTrackGainDb (strip.trackIndex);
        const float target = faderdrag::applyWheelDb (fader::level, current, steps);

        if (faderdrag::dbEqual (current, target))
            return;

        if (strip.isMaster)
            session.setMasterGainDb (target);
        else
            session.setTrackGainDb (strip.trackIndex, target);

        if (pendingWheel != PendingWheel::curveGesture)
        {
            pendingWheel = PendingWheel::gainSave;
            pendingWheelDeadlineMs = juce::Time::currentTimeMillis() + wheelFlushDelayMs;
        }

        repaint();
    }

    void MixerPanel::handleWheelTrim (const StripControls& strip, int stripIndex,
                                      const juce::MouseWheelDetails& wheel)
    {
        if (wheelTargetPart != 2 || wheelTargetStrip != stripIndex)
        {
            flushPendingWheel();
            wheelAccumulator.reset();
            wheelTargetPart = 2;
            wheelTargetStrip = stripIndex;
        }

        const int steps = wheelAccumulator.takeSteps (wheel.deltaY, wheel.isSmooth);

        if (steps == 0)
            return;

        const float current = session.getTrackInputGainDb (strip.trackIndex);
        const float target = faderdrag::applyWheelDb (fader::inputTrim, current, steps);

        if (faderdrag::dbEqual (current, target))
            return;

        session.setTrackInputGainDb (strip.trackIndex, target, /*persist*/ false);
        pendingWheel = PendingWheel::trimSave;
        pendingWheelDeadlineMs = juce::Time::currentTimeMillis() + wheelFlushDelayMs;
        repaint();
    }

    void MixerPanel::flushPendingWheel()
    {
        if (pendingWheel == PendingWheel::none)
            return;

        const auto action = pendingWheel;
        pendingWheel = PendingWheel::none;

        if (action == PendingWheel::curveGesture)
        {
            if (wheelCurveGesture)
            {
                session.endTrackVolumeAutomationGesture();
                wheelCurveGesture = false;
            }

            if (wheelPairGesture)
            {
                session.endPairAutomationOffsetGesture();
                wheelPairGesture = false;
                wheelPairGroup = -1;
            }

            if (wheelOffsetGesture)
            {
                session.endAutomationOffsetGesture();
                wheelOffsetGesture = false;
            }
        }
        if (action == PendingWheel::writeGesture)
        {
            if (wheelWriteGesture)
            {
                const bool wasActive = session.isAutomationWriteActive();
                bool ok = true;

                if (wasActive)
                {
                    juce::String error;
                    ok = session.endAutomationWrite (wheelWriteScope, wheelWriteTrack,
                                                     Session::AutomationParameter::Volume,
                                                     error);
                }

                wheelWriteGesture = false;

                // A pass already closed by a transport stop is not an error.
                if (wasActive && ! ok)
                {
                    if (session.isAutomationWriteActive())
                        reportAutomationWriteFailed();
                }
                else if (wasActive && ok && ! session.isAutomationWriteActive())
                {
                    reportPassRecorded();
                }
            }
        }
        else if (action == PendingWheel::trimSave || action == PendingWheel::gainSave)
        {
            session.save();
        }
    }

    //==============================================================================
    void MixerPanel::mouseDown (const juce::MouseEvent& e)
    {
        // A click closes any wheel burst (one save / gesture per interaction).
        flushPendingWheel();

        dragTarget = DragTarget::None;
        dragIndex = -1;

        // Header strip: the FX BYP chip toggles the global monitoring bypass; the
        // rest of the strip toggles the manual collapse. Disabled when there are no
        // channels to show (spec: "Mixer · no channels").
        if (session.getNumAudioTracks() > 0 && headerMasterFxBounds().contains (e.getPosition()))
        {
            if (onOpenMasterFx != nullptr)
                onOpenMasterFx();

            return;
        }

        if (session.getNumAudioTracks() > 0 && headerBusesBounds().contains (e.getPosition()))
        {
            if (onOpenBuses != nullptr)
                onOpenBuses();

            return;
        }

        if (session.getNumAudioTracks() > 0 && headerBypassBounds().contains (e.getPosition()))
        {
            const bool activeAll = session.isMonitoringBypassActive()
                                   && session.getMonitoringBypassScope()
                                          == Session::MonitoringBypassScope::allFx;

            if (activeAll)
                session.clearMonitoringBypass();
            else
                session.setMonitoringBypass (Session::MonitoringBypassScope::allFx);

            repaint();
            return;
        }

        if (headerBounds().contains (e.getPosition()))
        {
            if (session.getNumAudioTracks() > 0)
            {
                setCollapsed (! collapsed);

                if (onCollapsedChanged != nullptr)
                    onCollapsedChanged();
            }

            return;
        }

        if (collapsed)
            return;

        for (size_t i = 0; i < strips.size(); ++i)
        {
            const auto& strip = strips[i];

            if (strip.isInput && strip.arm.contains (e.getPosition()))
            {
                const bool assigned = session.getTrackInputMapping (strip.trackIndex).layout
                                      != InputLayout::None;
                const bool ready = assigned
                                   && session.getTrackInputProblem (strip.trackIndex).isEmpty();

                if (! ready)
                {
                    // Never a silent refusal (RT-4 M2): explain the concrete reason.
                    const auto problem = session.getTrackInputProblem (strip.trackIndex);

                    if (onStatus)
                        reportStatus (problem.isNotEmpty()
                                      ? problem
                                      : tr (TextKey::Mixer_NoInputAssigned),
                                  true);

                    return;
                }

                if (! session.setTrackArmed (strip.trackIndex,
                                             ! session.isTrackArmed (strip.trackIndex)))
                {
                    if (onStatus != nullptr)
                        reportStatus (sessionRefusalText (session), true);
                }

                rebuildStrips();
                repaint();
                return;
            }

            if (strip.isInput && strip.input.contains (e.getPosition()))
            {
                showInputMenu (strip.trackIndex);
                return;
            }

            if (strip.isInput && strip.trim.contains (e.getPosition()))
            {
                dragTarget = DragTarget::Trim;
                dragIndex = (int) i;

                // Jump-to-click on press (FR-CAP-25 law kept), then RELATIVE fine drag
                // (FR-MX-9, 0.1 dB/px, quantized to 0.1 dB).
                auto bar = strip.trim;
                bar.removeFromLeft (26);
                const auto left = (float) bar.getX() + 3.0f;
                const auto right = (float) bar.getRight() - 3.0f;
                const auto t = juce::jlimit (0.0f, 1.0f,
                                             ((float) e.getPosition().x - left)
                                                 / juce::jmax (1.0f, right - left));
                const auto clickDb = faderdrag::clampAndQuantize (
                    fader::inputTrim, fader::inputTrim.posToDb (t));
                trimDragAnchor = e.getPosition();
                trimDragAnchorDb = clickDb;
                session.setTrackInputGainDb (strip.trackIndex, clickDb, false);
                trimDragDirty = true;
                repaint();
                return;
            }

            if (strip.isReturn && ! strip.listen.isEmpty()
                && strip.listen.contains (e.getPosition()))
            {
                if (session.isCueMixListening (strip.cueIndex))
                {
                    session.clearCueMixListening();
                }
                else if (! session.setCueMixListening (strip.cueIndex, true))
                {
                    if (onStatus != nullptr)
                        reportStatus (session.getLastError().isNotEmpty()
                                      ? session.getLastError()
                                      : tr (TextKey::Bus_ListenFailed),
                                  true);
                }

                repaint();
                return;
            }

            for (int si = 0; si < (int) strip.sends.size(); ++si)
            {
                const auto& send = strip.sends[(size_t) si];

                if (! send.row.contains (e.getPosition()))
                    continue;

                if (send.chip.contains (e.getPosition()))
                {
                    const bool enabled = session.isCueSendEnabled (strip.trackIndex, si);
                    session.setCueSendEnabled (strip.trackIndex, si, ! enabled);
                    repaint();
                    return;
                }

                dragTarget = DragTarget::Send;
                dragIndex = (int) i;
                dragSendCue = si;
                sendDragDirty = false;
                session.beginCueSendGesture();

                if (send.bar.contains (e.getPosition()))
                    mouseDrag (e);

                return;
            }

            if (! strip.autoBadge.isEmpty() && strip.autoBadge.contains (e.getPosition()))
            {
                if (! isEnabled())
                    return;

                if (strip.isMaster)
                {
                    if (onToggleMasterAutomationLane != nullptr)
                        onToggleMasterAutomationLane();
                }
                else if (onToggleTrackAutomationLane != nullptr)
                {
                    onToggleTrackAutomationLane (strip.trackIndex);
                }

                return;
            }

            if (! strip.isMaster && ! strip.bypass.isEmpty()
                && strip.bypass.contains (e.getPosition()))
            {
                const bool activeTrack = session.isMonitoringBypassActive()
                                         && session.getMonitoringBypassScope()
                                                == Session::MonitoringBypassScope::trackFx
                                         && session.getMonitoringBypassTrackIndex()
                                                == strip.trackIndex;

                if (activeTrack)
                    session.clearMonitoringBypass();
                else
                    session.setMonitoringBypass (Session::MonitoringBypassScope::trackFx,
                                                 strip.trackIndex);

                repaint();
                return;
            }

            if (! strip.isMaster && strip.fx.contains (e.getPosition()))
            {
                if (onOpenFx != nullptr)
                    onOpenFx (strip.trackIndex);

                return;
            }

            if (strip.isMaster && ! strip.masterMeterText.isEmpty()
                && strip.masterMeterText.contains (e.getPosition()))
            {
                session.resetMasterLoudness();
                masterLoudness = {};
                repaint();
                return;
            }

            if (strip.mute.contains (e.getPosition()))
            {
                if (strip.isMaster)
                    session.setMasterMute (! session.isMasterMuted());
                else
                    session.setTrackMute (strip.trackIndex, ! session.isTrackMuted (strip.trackIndex));

                return;
            }

            if (strip.isMaster && strip.limiterToggle.contains (e.getPosition()))
            {
                session.setMonitorLimiterEnabled (! session.isMonitorLimiterEnabled());
                repaint();
                return;
            }

            if (strip.isMaster && strip.limiterCeiling.contains (e.getPosition()))
            {
                // Explicit cycle over the supported ceilings (the old comparison
                // loop turned -1 into -3 and then stuck at -3, so 0 and -6 were
                // unreachable).
                session.setMonitorLimiterCeilingDb (
                    rrs::MonitorLimiter::nextCeilingDb (session.getMonitorLimiterCeilingDb()));
                repaint();
                return;
            }

            if (strip.solo.contains (e.getPosition()))
            {
                if (! strip.isMaster)
                    session.setTrackSolo (strip.trackIndex, ! session.isTrackSolo (strip.trackIndex));

                return;
            }

            if (strip.fader.contains (e.getPosition()))
            {
                dragTarget = DragTarget::Fader;
                dragIndex = (int) i;

                automationDragMode = AutomationDragMode::none;
                automationDragIsPair = false;
                automationDragPairGroup = -1;
                automationDragErrorReported = false;
                faderDragTrimsCurve = false;
                faderDragPairGroup = -1;
                faderDragAppliedDeltaDb = 0.0f;
                faderDragErrorReported = false;
                faderDragDirty = false;

                const auto scope = strip.isMaster ? Session::AutomationScope::master
                                                  : Session::AutomationScope::track;
                const int trackIndex = strip.isMaster ? -1 : strip.trackIndex;
                const int pairGroup = strip.isMaster
                                          ? -1
                                          : session.getLinkGroupIndexForTrack (strip.trackIndex);
                const auto mode = stripAutomationMode (strip);
                const bool playing = session.isPlaying();
                const bool recording = session.isRecording();
                const bool hasCurve = hasStripAutomationCurve (strip,
                                                               Session::AutomationParameter::Volume);
                const float currentDb = strip.isMaster ? session.getMasterGainDb()
                                                       : session.getTrackGainDb (strip.trackIndex);

                // Jump-to-click on press (kept from the absolute drag), quantized to
                // 0.1 dB. The drag after the press is RELATIVE from this anchor:
                // anchor dB + deltaPx * 0.1 dB/px (FR-MX-9).
                const auto clickT = mixer_layout::faderPosAtY (strip.fader,
                                                               (float) e.getPosition().y);
                const auto clickRawDb = fader::level.posToDb (clickT);
                const auto clickDb = faderdrag::isMuteDb (clickRawDb)
                                         ? clickRawDb
                                         : faderdrag::clampAndQuantize (fader::level,
                                                                        clickRawDb);
                faderDragAnchor = e.getPosition();
                faderDragAnchorDb = clickDb;

                // P2-1b: playing + writing mode -> write-on-move gesture (engine
                // records the points into the pass transaction; no static setter).
                if (automation::writesOnValueChange (playing, mode, recording))
                {
                    juce::String error;

                    if (session.beginAutomationWrite (scope, trackIndex,
                                                      Session::AutomationParameter::Volume, error))
                    {
                        automationDragMode = AutomationDragMode::write;
                        automationDragScope = scope;
                        automationDragTrack = trackIndex;
                        automationDragParam = Session::AutomationParameter::Volume;
                        automationDragAnchor = e.getPosition();
                        automationDragAnchorDb = clickDb;

                        const float valueForWrite = faderdrag::isMuteDb (clickDb) ? -100.0f
                                                                                    : clickDb;

                        if (! session.updateAutomationWrite (scope, trackIndex,
                                                             Session::AutomationParameter::Volume,
                                                             valueForWrite, error))
                            reportAutomationWriteFailed();
                    }
                    else
                    {
                        reportAutomationWriteFailed();
                    }

                    faderDragBaseDb = currentDb;
                    repaint();
                    return;
                }

                // Read + playing + curve: master volume uses the generalized offset
                // gesture (relative pointer delta); a track keeps the legacy trim path.
                if (playing && ! recording && mode == Session::AutomationMode::read && hasCurve)
                {
                    if (strip.isMaster)
                    {
                        juce::String error;

                        if (session.beginAutomationOffsetGesture (scope, -1,
                                                                  Session::AutomationParameter::Volume,
                                                                  error))
                        {
                            automationDragMode = AutomationDragMode::offset;
                            automationDragScope = scope;
                            automationDragTrack = -1;
                            automationDragParam = Session::AutomationParameter::Volume;
                            automationDragAnchor = e.getPosition();
                            automationDragAppliedDelta = 0.0f;
                        }
                        else if (onStatus != nullptr && error.isNotEmpty())
                        {
                            reportStatus (error, true);
                        }

                        repaint();
                        return;
                    }

                    faderDragBaseDb = currentDb;
                    juce::String gestureError;

                    // FR-MX-4: a linked-pair member trims the PAIR curve (both
                    // members together, one gesture/undo); a single track keeps
                    // the legacy trim path.
                    if (pairGroup >= 0)
                        faderDragTrimsCurve = session.beginPairAutomationOffsetGesture (
                            pairGroup, Session::AutomationParameter::Volume, gestureError);
                    else
                        faderDragTrimsCurve = session.beginAutomationOffsetGesture (
                            Session::AutomationScope::track, strip.trackIndex,
                            Session::AutomationParameter::Volume, gestureError);

                    if (! faderDragTrimsCurve)
                    {
                        // No gesture -> no trim: fall back to the plain fader path and
                        // say why (never a silent no-op).
                        if (onStatus != nullptr && gestureError.isNotEmpty())
                            reportStatus (gestureError, true);
                    }
                    else
                    {
                        faderDragPairGroup = pairGroup;
                    }

                    if (faderDragTrimsCurve)
                    {
                        const auto targetForCurve = faderdrag::isMuteDb (clickDb)
                                                        ? fader::level.floorDb
                                                        : clickDb;
                        const auto step = targetForCurve - faderDragBaseDb;

                        if (std::abs (step) > 0.001f)
                        {
                            juce::String error;
                            const bool ok = faderDragPairGroup >= 0
                                                ? session.offsetPairAutomation (
                                                      faderDragPairGroup,
                                                      Session::AutomationParameter::Volume, step,
                                                      error, /*persist*/ false)
                                                : session.offsetTrackVolumeAutomation (
                                                      strip.trackIndex, step, error,
                                                      /*persist*/ false);

                            if (ok)
                                faderDragAppliedDeltaDb += step;
                            else if (! faderDragErrorReported)
                            {
                                faderDragErrorReported = true;

                                if (onStatus != nullptr && error.isNotEmpty())
                                    reportStatus (error, true);
                            }
                        }

                        repaint();
                        return;
                    }

                    // Gesture could not start: plain static path below.
                    if (! faderdrag::dbEqual (currentDb, clickDb))
                    {
                        session.setTrackGainDb (strip.trackIndex, clickDb);
                        faderDragDirty = true;
                    }

                    repaint();
                    return;
                }

                // Stopped: static setter (with the 1a curve guard) + the not-playing
                // hint in a writing mode.
                if (! playing && ! recording && mode != Session::AutomationMode::read)
                    reportNotPlayingHint();

                faderDragBaseDb = currentDb;

                if (! faderdrag::dbEqual (currentDb, clickDb))
                {
                    if (strip.isMaster)
                        session.setMasterGainDb (clickDb);
                    else
                        session.setTrackGainDb (strip.trackIndex, clickDb);

                    faderDragDirty = true;
                }

                repaint();
                return;
            }

            if (strip.pan.contains (e.getPosition()))
            {
                dragTarget = DragTarget::Pan;
                dragIndex = (int) i;

                automationDragMode = AutomationDragMode::none;
                automationDragIsPair = false;
                automationDragPairGroup = -1;
                automationDragErrorReported = false;

                const auto scope = strip.isMaster ? Session::AutomationScope::master
                                                  : Session::AutomationScope::track;
                const int trackIndex = strip.isMaster ? -1 : strip.trackIndex;
                const int pairGroup = strip.isMaster
                                          ? -1
                                          : session.getLinkGroupIndexForTrack (strip.trackIndex);
                const auto mode = stripAutomationMode (strip);
                const bool playing = session.isPlaying();
                const bool recording = session.isRecording();
                const bool hasCurve = hasStripAutomationCurve (strip,
                                                               Session::AutomationParameter::Pan);

                if (automation::writesOnValueChange (playing, mode, recording))
                {
                    juce::String error;

                    if (session.beginAutomationWrite (scope, trackIndex,
                                                      Session::AutomationParameter::Pan, error))
                    {
                        automationDragMode = AutomationDragMode::write;
                        automationDragScope = scope;
                        automationDragTrack = trackIndex;
                        automationDragParam = Session::AutomationParameter::Pan;
                        automationDragAnchor = e.getPosition();

                        const float pan = panValueAtX (strip, e.getPosition().x);

                        if (! session.updateAutomationWrite (scope, trackIndex,
                                                             Session::AutomationParameter::Pan,
                                                             pan, error))
                            reportAutomationWriteFailed();
                    }
                    else
                    {
                        reportAutomationWriteFailed();
                    }

                    repaint();
                    return;
                }

                // Read + playing + curve: generalized offset gesture (relative delta).
                // FR-MX-4: a linked-pair member shifts the PAIR pan curve.
                if (playing && ! recording && mode == Session::AutomationMode::read && hasCurve)
                {
                    juce::String error;
                    const bool started = pairGroup >= 0
                                             ? session.beginPairAutomationOffsetGesture (
                                                   pairGroup, Session::AutomationParameter::Pan,
                                                   error)
                                             : session.beginAutomationOffsetGesture (
                                                   scope, trackIndex,
                                                   Session::AutomationParameter::Pan, error);

                    if (started)
                    {
                        automationDragMode = AutomationDragMode::offset;
                        automationDragScope = scope;
                        automationDragTrack = trackIndex;
                        automationDragIsPair = pairGroup >= 0;
                        automationDragPairGroup = pairGroup;
                        automationDragParam = Session::AutomationParameter::Pan;
                        automationDragAnchor = e.getPosition();
                        automationDragAppliedDelta = 0.0f;
                    }
                    else if (onStatus != nullptr && error.isNotEmpty())
                    {
                        reportStatus (error, true);
                    }

                    repaint();
                    return;
                }

                if (! playing && ! recording && mode != Session::AutomationMode::read)
                    reportNotPlayingHint();

                mouseDrag (e);
                return;
            }
        }
    }

    void MixerPanel::mouseDrag (const juce::MouseEvent& e)
    {
        if (dragTarget == DragTarget::None || ! juce::isPositiveAndBelow (dragIndex, (int) strips.size()))
            return;

        const auto& strip = strips[(size_t) dragIndex];
        const auto pos = e.getPosition();

        if (dragTarget == DragTarget::Fader)
        {
            if (automationDragMode == AutomationDragMode::write)
            {
                // P2-1b: write-on-move fader — relative from the click anchor;
                // the engine records the points into the pass transaction.
                const auto deltaPx = (float) (automationDragAnchor.y - pos.y);
                const auto db = faderdrag::applyDragDb (fader::level, automationDragAnchorDb,
                                                       deltaPx);
                const float valueForWrite = faderdrag::isMuteDb (db) ? -100.0f : db;
                juce::String error;

                if (! session.updateAutomationWrite (automationDragScope,
                                                     automationDragTrack,
                                                     automationDragParam, valueForWrite, error))
                {
                    if (! session.isAutomationWriteActive())
                        automationDragMode = AutomationDragMode::none; // closed by Stop
                    else if (! automationDragErrorReported)
                    {
                        automationDragErrorReported = true;
                        reportAutomationWriteFailed();
                    }
                }
            }
            else if (automationDragMode == AutomationDragMode::offset)
            {
                // Generalized Read offset gesture (master volume): pointer delta in
                // dB, applied incrementally to the whole curve.
                const auto wanted = (float) (automationDragAnchor.y - pos.y)
                                    * faderdrag::dragDbPerPixel;
                const auto step = wanted - automationDragAppliedDelta;

                if (std::abs (step) > 0.0001f)
                {
                    juce::String error;
                    const bool ok = automationDragIsPair
                                        ? session.offsetPairAutomation (
                                              automationDragPairGroup, automationDragParam, step,
                                              error, /*persist*/ false)
                                        : session.offsetAutomation (automationDragScope,
                                                                    automationDragTrack,
                                                                    automationDragParam, step,
                                                                    error, /*persist*/ false);

                    if (ok)
                    {
                        automationDragAppliedDelta = wanted;
                    }
                    else if (! automationDragErrorReported)
                    {
                        automationDragErrorReported = true;

                        if (onStatus != nullptr && error.isNotEmpty())
                            reportStatus (error, true);
                    }
                }
            }
            else
            {
                // FR-MX-9: RELATIVE fine drag from the press point: 0.1 dB/px, quantized
                // to 0.1 dB, clamped by the shared level taper.
                const auto deltaPx = (float) (faderDragAnchor.y - pos.y);
                const auto db = faderdrag::applyDragDb (fader::level, faderDragAnchorDb, deltaPx);

                if (faderDragTrimsCurve)
                {
                    const auto targetForCurve = faderdrag::isMuteDb (db)
                                                    ? fader::level.floorDb
                                                    : db;
                    // INCREMENTAL: the desired total offset is (pointer dB - value at drag
                    // start); only the part not applied yet is sent, so the curve is never
                    // shifted twice.
                    const auto wanted = targetForCurve - faderDragBaseDb;
                    const auto step = wanted - faderDragAppliedDeltaDb;

                    if (std::abs (step) > 0.001f)
                    {
                        juce::String error;
                        const bool ok = faderDragPairGroup >= 0
                                            ? session.offsetPairAutomation (
                                                  faderDragPairGroup,
                                                  Session::AutomationParameter::Volume, step,
                                                  error, /*persist*/ false)
                                            : session.offsetTrackVolumeAutomation (
                                                  strip.trackIndex, step, error,
                                                  /*persist*/ false);

                        if (ok)
                        {
                            faderDragAppliedDeltaDb += step;
                        }
                        else if (! faderDragErrorReported)
                        {
                            // One message per drag (every mouse-move would spam the line).
                            faderDragErrorReported = true;

                            if (onStatus != nullptr && error.isNotEmpty())
                                reportStatus (error, true);
                        }
                    }
                }
                else if (strip.isMaster)
                {
                    if (! faderdrag::dbEqual (session.getMasterGainDb(), db))
                    {
                        session.setMasterGainDb (db);
                        faderDragDirty = true;
                    }
                }
                else
                {
                    if (! faderdrag::dbEqual (session.getTrackGainDb (strip.trackIndex), db))
                    {
                        session.setTrackGainDb (strip.trackIndex, db);
                        faderDragDirty = true;
                    }
                }
            }
        }
        else if (dragTarget == DragTarget::Pan)
        {
            if (automationDragMode == AutomationDragMode::write)
            {
                const float pan = panValueAtX (strip, pos.x);
                juce::String error;

                if (! session.updateAutomationWrite (automationDragScope,
                                                     automationDragTrack,
                                                     automationDragParam, pan, error))
                {
                    if (! session.isAutomationWriteActive())
                        automationDragMode = AutomationDragMode::none; // closed by Stop
                    else if (! automationDragErrorReported)
                    {
                        automationDragErrorReported = true;
                        reportAutomationWriteFailed();
                    }
                }
            }
            else if (automationDragMode == AutomationDragMode::offset)
            {
                const auto left = (float) strip.pan.getX() + 6.0f;
                const auto right = (float) strip.pan.getRight() - 6.0f;
                const auto wanted = (float) (pos.x - automationDragAnchor.x)
                                    * (2.0f / juce::jmax (1.0f, right - left));
                const auto step = wanted - automationDragAppliedDelta;

                if (std::abs (step) > 1.0e-6f)
                {
                    juce::String error;
                    const bool ok = automationDragIsPair
                                        ? session.offsetPairAutomation (
                                              automationDragPairGroup, automationDragParam, step,
                                              error, /*persist*/ false)
                                        : session.offsetAutomation (automationDragScope,
                                                                    automationDragTrack,
                                                                    automationDragParam, step,
                                                                    error, /*persist*/ false);

                    if (ok)
                    {
                        automationDragAppliedDelta = wanted;
                    }
                    else if (! automationDragErrorReported)
                    {
                        automationDragErrorReported = true;

                        if (onStatus != nullptr && error.isNotEmpty())
                            reportStatus (error, true);
                    }
                }
            }
            else
            {
                const float pan = panValueAtX (strip, pos.x);

                if (strip.isMaster)
                    session.setMasterPan (pan);
                else
                    session.setTrackPan (strip.trackIndex, pan);
            }
        }
        else if (dragTarget == DragTarget::Send && ! strip.isReturn
                 && juce::isPositiveAndBelow (dragSendCue, (int) strip.sends.size()))
        {
            const auto& send = strip.sends[(size_t) dragSendCue];
            const auto left = (float) send.bar.getX();
            const auto right = (float) send.bar.getRight();
            const auto t = juce::jlimit (0.0f, 1.0f,
                                         ((float) pos.x - left) / juce::jmax (1.0f, right - left));
            session.setCueSendLevelDb (strip.trackIndex, dragSendCue,
                                       busmodel::sendPosToDb (t), /*persist*/ false,
                                       /*enableIfDisabled*/ false);
            sendDragDirty = true;
        }
        else if (dragTarget == DragTarget::Trim && strip.isInput)
        {
            // FR-MX-9: relative fine drag from the press anchor (0.1 dB/px, quantized).
            const auto deltaPx = (float) (pos.x - trimDragAnchor.x);
            const auto trimDb = faderdrag::applyDragDb (fader::inputTrim, trimDragAnchorDb,
                                                        deltaPx);

            // Apply the gain live but defer persisting: writing the session file
            // on every mouse-move made the drag lag. `mouseUp` saves once.
            session.setTrackInputGainDb (strip.trackIndex, trimDb, false);
            trimDragDirty = true;
        }

        repaint();
    }

    void MixerPanel::mouseUp (const juce::MouseEvent&)
    {
        // Persist a trim drag exactly once, after the pointer is released.
        if (dragTarget == DragTarget::Trim && trimDragDirty)
        {
            session.save();
            trimDragDirty = false;
        }

        if (dragTarget == DragTarget::Send)
        {
            session.endCueSendGesture();
            sendDragDirty = false;
        }

        // A fader/pan drag that owned an automation gesture closes it here: ONE save
        // + change message for the whole drag (an empty drag writes nothing — the
        // gesture knows). The legacy track-volume trim keeps its own path.
        if ((dragTarget == DragTarget::Fader || dragTarget == DragTarget::Pan)
            && automationDragMode != AutomationDragMode::none)
            endAutomationDragGesture (true);
        else if (dragTarget == DragTarget::Fader && faderDragTrimsCurve)
        {
            if (faderDragPairGroup >= 0)
                session.endPairAutomationOffsetGesture();
            else
                session.endTrackVolumeAutomationGesture();
        }
        else if (dragTarget == DragTarget::Fader && faderDragDirty)
            session.save(); // one write per drag (FR-MX-9)

        faderDragDirty = false;
        faderDragTrimsCurve = false;
        faderDragPairGroup = -1;
        automationDragMode = AutomationDragMode::none;
        automationDragIsPair = false;
        automationDragPairGroup = -1;
        automationDragErrorReported = false;
        dragTarget = DragTarget::None;
        dragIndex = -1;
        dragSendCue = -1;
        sendDragDirty = false;
    }

    //==============================================================================
    void MixerPanel::showInputMenu (int trackIndex)
    {
        // Same menu as MainComponent::showLaneInputMenu, built from ONE occupancy
        // source (Session::getInputChannelMenu) via the shared InputMenu builder
        // (RT-8) — neither popup re-implements the marking rule.
        const auto mapping = session.getTrackInputMapping (trackIndex);
        const auto items = session.getInputChannelMenu (trackIndex);

        auto availability = rrs::input_menu::probeLayoutAvailability (
            mapping, juce::jmax (1, session.getNumInputChannels()),
            [this, trackIndex] (const InputMapping& probe)
            { return session.canSetTrackInputMapping (trackIndex, probe); });

        // R2b fix: concert sessions are mono-per-channel; never offer stereo/multi.
        if (session.isConcertRecordingSession())
        {
            availability.stereo = false;
            availability.multi = false;
        }

        juce::PopupMenu menu;
        menu.addSectionHeader (tr (TextKey::Mixer_InputMenuSection,
                                   { { "n", juce::String (trackIndex + 1) },
                                     { "name", session.getTrackName (trackIndex) } }));
        menu.addSubMenu (tr (TextKey::InputMenu_Channel), rrs::input_menu::buildChannelMenu (
                                       items, mapping.firstChannel,
                                       mapping.layout != InputLayout::None,
                                       [this] (int index) { return session.getTrackName (index); }));
        menu.addSubMenu (tr (TextKey::InputMenu_Layout), rrs::input_menu::buildLayoutMenu (
                                      mapping.layout, availability,
                                      tr (TextKey::InputMenu_TakenByAnother)));

        juce::Component::SafePointer<MixerPanel> safe (this);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                            [safe, trackIndex] (int result)
                            {
                                auto* self = safe.getComponent();

                                if (self == nullptr || result == 0)
                                    return;

                                const int numChannels = juce::jmax (1, self->session.getNumInputChannels());
                                auto m = self->session.getTrackInputMapping (trackIndex);

                                // ONE decoder + ONE apply (InputMenu.h) — the mixer
                                // popup can no longer read a Layout id as a channel (B1).
                                if (! rrs::input_menu::applySelection (rrs::input_menu::decodeResult (result),
                                                                       m, numChannels))
                                    return;

                                if (! self->session.setTrackInputMapping (trackIndex, m))
                                {
                                    // RT-6: surface the refusal (a channel taken by
                                    // another track) on the shared status line.
                                    if (self->onStatus)
                                        self->reportStatus (sessionRefusalText (self->session), true);

                                    self->rebuildStrips();
                                    self->repaint();
                                    return;
                                }

                                self->rebuildStrips();
                                self->repaint();
                            });
    }

    void MixerPanel::mouseDoubleClick (const juce::MouseEvent& e)
    {
        for (const auto& strip : strips)
        {
            if (strip.isInput && strip.trim.contains (e.getPosition()))
            {
                session.setTrackInputGainDb (strip.trackIndex, 0.0f);
                return;
            }

            if (strip.isMaster && strip.name.contains (e.getPosition()))
            {
                if (onOpenMasterFx != nullptr)
                    onOpenMasterFx();

                return;
            }

            if (strip.fader.contains (e.getPosition()))
            {
                const auto scope = strip.isMaster ? Session::AutomationScope::master
                                                  : Session::AutomationScope::track;
                const int trackIndex = strip.isMaster ? -1 : strip.trackIndex;

                if (automation::writesOnValueChange (session.isPlaying(),
                                                     stripAutomationMode (strip),
                                                     session.isRecording()))
                {
                    performSingleAutomationWrite (scope, trackIndex,
                                                  Session::AutomationParameter::Volume, 0.0f);
                    repaint();
                    return;
                }

                if (! session.isPlaying() && ! session.isRecording()
                    && stripAutomationMode (strip) != Session::AutomationMode::read)
                    reportNotPlayingHint();

                if (strip.isMaster)
                    session.setMasterGainDb (0.0f);
                else
                    session.setTrackGainDb (strip.trackIndex, 0.0f);

                return;
            }

            if (strip.pan.contains (e.getPosition()))
            {
                const auto scope = strip.isMaster ? Session::AutomationScope::master
                                                  : Session::AutomationScope::track;
                const int trackIndex = strip.isMaster ? -1 : strip.trackIndex;

                if (automation::writesOnValueChange (session.isPlaying(),
                                                     stripAutomationMode (strip),
                                                     session.isRecording()))
                {
                    performSingleAutomationWrite (scope, trackIndex,
                                                  Session::AutomationParameter::Pan, 0.0f);
                    repaint();
                    return;
                }

                if (! session.isPlaying() && ! session.isRecording()
                    && stripAutomationMode (strip) != Session::AutomationMode::read)
                    reportNotPlayingHint();

                if (strip.isMaster)
                    session.setMasterPan (0.0f);
                else
                    session.setTrackPan (strip.trackIndex, 0.0f);

                return;
            }

            for (int si = 0; si < (int) strip.sends.size(); ++si)
                if (strip.sends[(size_t) si].bar.contains (e.getPosition()))
                {
                    session.setCueSendLevelDb (strip.trackIndex, si, 0.0f, /*persist*/ true,
                                              /*enableIfDisabled*/ false);
                    return;
                }
        }
    }
}
