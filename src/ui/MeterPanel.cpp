// raw-radio-studio — source-aware meter panel (Epic 9, R2-A3).

#include "MeterPanel.h"

#include "BrandColours.h"
#include "BrandFonts.h"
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

        // IN mode shows the ENABLED model inputs (XR18: all of them), each read by
        // its own hardware slot (`hardwareInput - 1`). The old code derived 1-2 bars
        // from track 0's layout and read slots 0/1 only, so a signal on 14/15/16
        // never appeared — the owner's "input meters dead without Monitor".
        std::vector<int> inputChannels;   // 0-based device slots

        {
            // Show only inputs that are actually in use (bound to a track or armed),
            // so strips for removed/unbound channels do not linger. When nothing is
            // assigned yet, fall back to every enabled input (setup metering).
            auto inUse = session.getInputTrackModel().inputsInUse();

            if (inUse.empty())
                for (auto* input : session.getInputTrackModel().enabledInputs())
                    if (input != nullptr)
                        inUse.push_back (input->hardwareInput);

            inputChannels = meterpanel::inputSlotsForHardware (inUse,
                                                               InputLevels::maxChannels);
        }

        // No model input list (playback-only session): keep the previous 1-2 bar
        // fallback so the panel is never empty.
        if (inputChannels.empty())
        {
            const bool concert = session.isConcertRecordingSession();
            auto count = 2;

            if (! concert && session.getNumAudioTracks() > 0)
                count = session.getTrackInputMapping (0).layout == InputLayout::Mono ? 1 : 2;
            else if (concert)
                count = juce::jmax (1, juce::jmin (session.getNumAudioTracks(),
                                                   InputLevels::maxChannels));

            for (int i = 0; i < count; ++i)
                inputChannels.push_back (i);
        }

        float inputPeak = 0.0f;
        std::vector<float> inputPeaks;
        inputPeaks.reserve (inputChannels.size());

        for (int slot : inputChannels)
        {
            const auto reading = session.peekInputMeter (slot);
            inputPeaks.push_back (reading.peak);
            inputPeak = juce::jmax (inputPeak, reading.peak);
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

        bars.clear();

        if (source == meterpanel::Source::input)
        {
            for (size_t i = 0; i < inputChannels.size(); ++i)
            {
                Bar bar;
                bar.caption = juce::String (inputChannels[i] + 1);   // hardware number
                const auto db = juce::Decibels::gainToDecibels (inputPeaks[i], silentDb);
                bar.peak = clampDb (db);
                bar.hold = clampDb (juce::jmax (db, bar.peak - 1.0f));
                bars.push_back (bar);
            }
        }
        else if (source == meterpanel::Source::master)
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                Bar bar;
                bar.caption = ch == 0 ? "L" : "R";
                bar.peak = clampDb (master.peakDb[ch]);
                bar.hold = bar.peak;
                bars.push_back (bar);
            }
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

        if (bars.empty())
            return;

        const auto rowHeight = juce::jmax (3, bounds.getHeight() / (int) bars.size());

        auto summaryRow = bounds.getHeight() > rowHeight * (int) bars.size() + 14
                              ? bounds.removeFromBottom (12)
                              : juce::Rectangle<int>();

        for (auto& bar : bars)
        {
            auto row = bounds.removeFromTop (rowHeight);
            drawBar (g, row.reduced (0, 1), bar.caption, bar.peak, bar.hold);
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
                              const juce::String& caption, float peakDb, float holdDb) const
    {
        auto label = area.removeFromLeft (28);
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
