// raw-radio-studio — source-aware meter panel (Epic 9, R2-A3).

#include "MeterPanel.h"

#include "BrandColours.h"
#include "BrandFonts.h"
#include "InputMeterPairs.h"
#include "MeterBallistics.h"
#include "MixerStripMeter.h"
#include "ui/UiText.h"

#include "studio/Session.h"

#include <algorithm>

namespace rrs
{
    namespace
    {
        float clampDb (float db)
        {
            return juce::jmax (db, MeterBallistics::meterFloorDb);
        }

        constexpr float silentDb = -100.0f;
        constexpr float silentGain = 1.0e-4f;

        /** Left column holding the hardware pair numbers ("15/16" / "14"). */
        constexpr int pairColumnWidth = 34;
        constexpr int stereoBarLabelWidth = 16;
        constexpr int monoBarLabelWidth = 40;
    }

    MeterPanel::MeterPanel (Session& s) : session (s)
    {
        collapseButton.setTooltip (tr (TextKey::Meter_CollapseTooltip));
        collapseButton.onClick = [this]
        {
            setCollapsed (! collapsed, /*notify=*/true);
        };
        addAndMakeVisible (collapseButton);

        startTimerHz (30);
    }

    void MeterPanel::setCollapsed (bool shouldCollapse, bool notify)
    {
        if (collapsed == shouldCollapse)
            return;

        collapsed = shouldCollapse;
        collapseButton.setButtonText (collapsed ? ">" : "<");
        resized();
        repaint();

        if (notify && onCollapsedChanged != nullptr)
            onCollapsedChanged (collapsed);
    }

    MeterPanel::~MeterPanel()
    {
        stopTimer();
    }

    void MeterPanel::setCollapsedChangedCallback (std::function<void (bool)> callback)
    {
        onCollapsedChanged = std::move (callback);
    }

    int MeterPanel::getPreferredWidth() const noexcept
    {
        return meterpanel::widthFor (collapsed);
    }

    void MeterPanel::timerCallback()
    {
        if (! isShowing())
            return;

        // Epic 8 phase 3b: IN mode shows ONLY the active input channels, grouped
        // into stable hardware L/R pairs (a pair with one active channel is mono;
        // inactive channels are hidden). Active = enabled model inputs in use
        // (bound to a track or armed), filtered to the channels the open device
        // exposes; with nothing assigned yet the enabled inputs are shown (setup
        // metering). `activeChannelCount == 0` (offline / output-only) -> no pairs.
        const auto& model = session.getInputTrackModel();
        const int activeChannelCount = juce::jmax (0, session.getNumInputChannels());
        auto pairs = input_meters::buildInputMeterPairs (model, activeChannelCount);

        // No model input list at all (legacy/playback-only session): keep the
        // previous 1-2 bar fallback (clamped to the device's active channels), so
        // such a session still meters instead of showing an empty panel.
        if (pairs.empty() && activeChannelCount > 0 && model.enabledInputs().empty())
        {
            const bool concert = session.isConcertRecordingSession();
            int count = 2;

            if (! concert && session.getNumAudioTracks() > 0)
                count = session.getTrackInputMapping (0).layout == InputLayout::Mono ? 1 : 2;
            else if (concert)
                count = juce::jmax (1, juce::jmin (session.getNumAudioTracks(),
                                                   InputLevels::maxChannels));

            std::vector<int> hardware;

            for (int i = 1; i <= juce::jmin (count, activeChannelCount); ++i)
                hardware.push_back (i);

            pairs = input_meters::pairsForHardwareInputs (model, hardware);
        }

        struct PairReadout
        {
            input_meters::Pair pair;
            float leftPeak = 0.0f;
            float rightPeak = 0.0f;
        };

        std::vector<PairReadout> readouts;
        readouts.reserve (pairs.size());

        float inputPeak = 0.0f;

        for (const auto& pair : pairs)
        {
            PairReadout readout;
            readout.pair = pair;

            if (pair.left.slot >= 0)
            {
                readout.leftPeak = session.peekInputMeter (pair.left.slot).peak;
                inputPeak = juce::jmax (inputPeak, readout.leftPeak);
            }

            if (pair.stereo && pair.right.slot >= 0)
            {
                readout.rightPeak = session.peekInputMeter (pair.right.slot).peak;
                inputPeak = juce::jmax (inputPeak, readout.rightPeak);
            }

            readouts.push_back (std::move (readout));
        }

        limiterGrDb = session.peekMonitorLimiterGainReductionDb();
        // Pre-fader engine peak + the master fader applied (see MixerStripMeter.h):
        // the MASTER bars must follow the master fader, not a raw pre-volume level.
        const auto master = mixer_meter::masterReading (session);
        const auto masterPeak = juce::Decibels::decibelsToGain (master.peakDb[0], silentDb);
        const auto masterPeakR = juce::Decibels::decibelsToGain (master.peakDb[1], silentDb);

        const auto decided = meterpanel::decide (session.isRecording(),
                                                 session.isMonitoringEnabled(),
                                                 session.isPlaying(),
                                                 inputPeak,
                                                 juce::jmax (masterPeak, masterPeakR));

        // The source may switch (IN <-> MASTER) but the panel WIDTH never does:
        // only the user's collapse button changes the layout.
        source = decided;

        groups.clear();

        if (source == meterpanel::Source::input)
        {
            if (readouts.empty())
            {
                // Offline / output-only device (or no active channel): one quiet
                // '--' bar, never a fake zero (UX spec §6.4).
                Group group;
                Bar bar;
                bar.caption = tr (TextKey::Diag_ValueUnavailable);
                bar.peak = clampDb (MeterBallistics::meterFloorDb);
                bar.hold = bar.peak;
                group.bars.push_back (bar);
                groups.push_back (std::move (group));
            }
            else
            {
                const auto monoLabel = tr (TextKey::InputMeter_Mono);

                for (const auto& readout : readouts)
                {
                    Group group;
                    group.caption = input_meters::pairCaption (readout.pair);

                    auto addBar = [&group] (const juce::String& caption, float peak,
                                            int labelWidth)
                    {
                        Bar bar;
                        bar.caption = caption;
                        const auto db = juce::Decibels::gainToDecibels (peak, silentDb);
                        bar.peak = clampDb (db);
                        bar.hold = clampDb (juce::jmax (db, bar.peak - 1.0f));
                        bar.labelWidth = labelWidth;
                        group.bars.push_back (std::move (bar));
                    };

                    if (readout.pair.stereo)
                    {
                        addBar ("L", readout.leftPeak, stereoBarLabelWidth);
                        addBar ("R", readout.rightPeak, stereoBarLabelWidth);
                    }
                    else
                    {
                        addBar (monoLabel, readout.leftPeak, monoBarLabelWidth);
                    }

                    groups.push_back (std::move (group));
                }
            }
        }
        else if (source == meterpanel::Source::master)
        {
            Group group;

            for (int ch = 0; ch < 2; ++ch)
            {
                Bar bar;
                bar.caption = ch == 0 ? "L" : "R";
                bar.peak = clampDb (master.peakDb[ch]);
                bar.hold = bar.peak;
                group.bars.push_back (std::move (bar));
            }

            groups.push_back (std::move (group));
        }

        repaint();
    }

    void MeterPanel::paint (juce::Graphics& g)
    {
        auto bounds = getLocalBounds().reduced (4);

        if (collapsed)
        {
            g.setColour (brand::bgElevated.withAlpha (0.35f));
            g.fillRoundedRectangle (bounds.toFloat(), 3.0f);
            return;
        }

        auto titleRow = bounds.removeFromTop (16);
        g.setColour (brand::textSecondary);
        g.setFont (brand::uiMedium (12.0f));
        g.drawText (meterpanel::labelFor (source), titleRow, juce::Justification::centredLeft);

        int totalRows = 0;

        for (const auto& group : groups)
            totalRows += (int) group.bars.size();

        if (totalRows == 0)
            return;

        const auto rowHeight = juce::jmax (3, bounds.getHeight() / totalRows);

        auto summaryRow = bounds.getHeight() > rowHeight * totalRows + 14
                              ? bounds.removeFromBottom (12)
                              : juce::Rectangle<int>();

        for (const auto& group : groups)
        {
            const int groupHeight = juce::jmin ((int) group.bars.size() * rowHeight,
                                                bounds.getHeight());

            if (groupHeight <= 0)
                break;

            auto groupArea = bounds.removeFromTop (groupHeight);
            auto barsArea = groupArea;

            if (group.caption.isNotEmpty())
            {
                auto captionArea = groupArea.removeFromLeft (juce::jmin (pairColumnWidth,
                                                                         groupArea.getWidth()));
                barsArea = groupArea;
                g.setColour (brand::textSecondary);
                g.setFont (brand::monoRegular (9.0f));
                g.drawFittedText (group.caption, captionArea, juce::Justification::centredLeft,
                                  1, 0.7f);
            }

            for (const auto& bar : group.bars)
            {
                auto row = barsArea.removeFromTop (juce::jmin (rowHeight, barsArea.getHeight()));

                if (row.isEmpty())
                    break;

                drawBar (g, row.reduced (0, 1), bar.caption, bar.peak, bar.hold,
                         bar.labelWidth);
            }
        }

        if (! summaryRow.isEmpty() && source == meterpanel::Source::master)
        {
            g.setColour (brand::textSecondary);
            g.setFont (brand::monoRegular (10.0f));
            g.drawText (tr (TextKey::CompactMeters_Limiter)
                            + juce::String (session.getMonitorLimiterCeilingDb(), 1)
                            + " dB" + tr (TextKey::CompactMeters_Gr)
                            + juce::String (limiterGrDb, 1),
                        summaryRow, juce::Justification::centredLeft);
        }
    }

    void MeterPanel::resized()
    {
        auto area = getLocalBounds().reduced (4);

        if (collapsed)
        {
            collapseButton.setBounds (area.removeFromTop (18));
            return;
        }

        auto titleRow = area.removeFromTop (16);
        collapseButton.setBounds (titleRow.removeFromRight (20));
    }

    void MeterPanel::drawBar (juce::Graphics& g, juce::Rectangle<int> area,
                              const juce::String& caption, float peakDb, float holdDb,
                              int labelWidth) const
    {
        auto label = area.removeFromLeft (juce::jmin (labelWidth, area.getWidth()));
        g.setColour (brand::textSecondary);
        g.setFont (brand::monoRegular (10.0f));
        g.drawText (caption, label, juce::Justification::centredLeft);

        auto bar = area.reduced (0, 2);

        g.setColour (brand::bgWindow);
        g.fillRoundedRectangle (bar.toFloat(), 1.5f);

        const auto normalised = MeterBallistics::normaliseMeterDb (peakDb);

        if (normalised > 0.0f)
        {
            g.setColour (peakDb > -1.0f ? juce::Colour (0xffe06c6c)
                                        : (peakDb > -18.0f ? juce::Colour (0xff6cc28a)
                                                           : juce::Colour (0xff4a8f5f)));
            g.fillRoundedRectangle (bar.toFloat().withWidth (bar.getWidth() * normalised), 1.5f);
        }

        const auto hold = MeterBallistics::normaliseMeterDb (holdDb);

        if (hold > 0.0f)
        {
            const auto x = (float) bar.getX() + (float) bar.getWidth() * hold;
            g.setColour (brand::textPrimary.withAlpha (0.8f));
            g.fillRect (juce::Rectangle<float> (x, (float) bar.getY(), 1.5f, (float) bar.getHeight()));
        }
    }
}
