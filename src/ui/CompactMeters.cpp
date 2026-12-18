// raw-radio-studio — COMPACT top-bar meters (Audacity-style).

#include "CompactMeters.h"

#include "BrandColours.h"
#include "BrandFonts.h"
#include "MixerStripMeter.h"
#include "ui/UiText.h"

#include "studio/Session.h"

#include <algorithm>
#include <vector>

namespace rrs
{
    namespace
    {
        float normForDb (float db) noexcept
        {
            constexpr float floor = -54.0f;
            return juce::jlimit (0.0f, 1.0f, (db - floor) / (0.0f - floor));
        }
    }

    CompactMeters::CompactMeters (Session& s) : session (s)
    {
        setInterceptsMouseClicks (true, false);
        startTimerHz (30);
    }

    void CompactMeters::setSelectedTrackProvider (std::function<int()> provider)
    {
        selectedTrack = std::move (provider);
    }

    meterpanel::InputSourceInfo CompactMeters::getInputSourceForTest() const
    {
        std::vector<meterpanel::TrackInputInfo> tracks;

        const auto inputIndices = session.getInputTrackIndices();
        const auto maxChannels = 32;   // decision only; the meter read is safe for any slot

        for (int i = 0; i < session.getNumAudioTracks(); ++i)
        {
            meterpanel::TrackInputInfo info;
            info.isInput = inputIndices.contains (i);
            info.armed = session.isTrackArmed (i);

            if (info.isInput)
            {
                const auto mapping = session.getTrackInputMapping (i);
                info.layout = mapping.layout;
                info.numChannels = mapping.numChannels;
                info.firstChannel = mapping.layout == InputLayout::None ? -1
                                                                       : mapping.firstChannel;
            }

            tracks.push_back (info);
        }

        const auto selected = selectedTrack != nullptr ? selectedTrack() : -1;
        return meterpanel::resolveInputSource (tracks, selected, maxChannels);
    }

    void CompactMeters::timerCallback()
    {
        if (! isShowing())
            return;

        const auto now = juce::Time::getMillisecondCounterHiRes();
        const auto dt = lastUpdateMs > 0.0 ? juce::jlimit (0.0, 0.2, (now - lastUpdateMs) / 1000.0)
                                          : 1.0 / 30.0;
        lastUpdateMs = now;

        updateSource();

        auto decay = [dt] (Bar& bar)
        {
            bar.hold = juce::jmax (bar.db, bar.hold - 24.0f * (float) dt);
        };

        if (inputSource.available)
        {
            for (int i = 0; i < inputSource.barCount; ++i)
            {
                const auto slot = inputSource.firstChannel + i;
                const auto db = juce::Decibels::gainToDecibels (
                    session.peekInputMeter (slot).peak, floorDb);
                inputBars[i].db = juce::jmax (floorDb, db);
                inputBars[i].hold = juce::jmax (inputBars[i].hold, inputBars[i].db);
                inputBars[i].clipped = inputBars[i].db >= -0.1f;
                decay (inputBars[i]);
            }
        }
        else
        {
            for (auto& bar : inputBars)
            {
                bar.db = floorDb;
                bar.hold = floorDb;
                bar.clipped = false;
            }
        }

        // OUT L/R follow the master fader: the engine meter is pre-volume (see
        // MixerStripMeter.h), so the helper applies the current master gain. Both
        // channels come from the same reading, so a stereo master keeps OUT R live.
        const auto master = mixer_meter::masterReading (session);

        for (int ch = 0; ch < 2; ++ch)
        {
            outBars[ch].db = juce::jmax (floorDb, master.peakDb[ch]);
            outBars[ch].hold = juce::jmax (outBars[ch].hold, outBars[ch].db);
            outBars[ch].clipped = outBars[ch].db >= -0.1f;
            decay (outBars[ch]);
        }

        grDb = session.peekMonitorLimiterGainReductionDb();
        repaint();
    }

    void CompactMeters::updateSource()
    {
        inputSource = getInputSourceForTest();
    }

    void CompactMeters::mouseDown (const juce::MouseEvent&)
    {
        for (auto& bar : inputBars)
            bar.hold = bar.db;

        for (auto& bar : outBars)
            bar.hold = bar.db;

        repaint();
    }

    void CompactMeters::paint (juce::Graphics& g)
    {
        auto bounds = getLocalBounds().reduced (2);

        g.setColour (brand::bgWindow.withAlpha (0.5f));
        g.fillRoundedRectangle (bounds.toFloat(), 3.0f);

        if (bounds.getHeight() < 12)
            return;

        const auto rowH = juce::jmax (8, bounds.getHeight() / 3);
        const int labelW = 46;

        auto drawBar = [&] (juce::Rectangle<int> area, const Bar& bar, juce::Colour colour)
        {
            if (area.getWidth() <= 2 || area.getHeight() <= 0)
                return;

            g.setColour (brand::bgPanel);
            g.fillRect (area);

            // Audacity-style scale ticks (-54 ... 0).
            g.setColour (brand::textTertiary.withAlpha (0.35f));

            for (float db : { -54.0f, -36.0f, -18.0f, 0.0f })
            {
                const auto x = area.getX() + (int) std::lround (normForDb (db) * (float) area.getWidth());
                g.fillRect (x, area.getY(), 1, area.getHeight());
            }

            const auto fillX = area.getX() + (int) std::lround (normForDb (bar.db) * (float) area.getWidth());

            if (fillX > area.getX())
            {
                g.setColour (bar.clipped ? juce::Colour (0xffe06c6c) : colour);
                g.fillRect (area.getX(), area.getY(), fillX - area.getX(), area.getHeight());
            }

            if (bar.hold > floorDb)
            {
                const auto hx = area.getX() + (int) std::lround (normForDb (bar.hold) * (float) area.getWidth());
                g.setColour (brand::textPrimary.withAlpha (0.8f));
                g.fillRect (hx - 1, area.getY(), 2, area.getHeight());
            }
        };

        // --- IN row -----------------------------------------------------------
        auto inRow = bounds.removeFromTop (rowH);
        g.setColour (brand::textSecondary);
        g.setFont (brand::monoRegular (9.0f));
        g.drawText (meterpanel::inputSourceCaption (inputSource),
                    inRow.removeFromLeft (labelW), juce::Justification::centredLeft);

        if (inputSource.available)
        {
            auto inBarArea = inRow.removeFromLeft (juce::jmax (20, inRow.getWidth() - 96));

            if (inputSource.barCount <= 1)
            {
                drawBar (inBarArea, inputBars[0], brand::success);
            }
            else
            {
                const int half = inBarArea.getHeight() / 2;
                drawBar (inBarArea.withHeight (half), inputBars[0], brand::success);
                drawBar (inBarArea.withTrimmedTop (half), inputBars[1], brand::success);
            }
        }
        else
        {
            // No input: an explicit dash, never a fake zero-width bar.
            inRow.removeFromLeft (juce::jmax (20, inRow.getWidth() - 96));
        }

        g.setColour (brand::textTertiary);
        g.setFont (brand::monoRegular (9.0f));
        g.drawText (tr (TextKey::CompactMeters_Limiter)
                        + juce::String (session.getMonitorLimiterCeilingDb(), 1)
                        + tr (TextKey::CompactMeters_Gr) + juce::String (grDb, 1),
                    inRow, juce::Justification::centredRight);

        // LUFS reserve (R6): the right area keeps its slot; nothing drawn yet.

        // --- OUT L / R rows ---------------------------------------------------
        for (int ch = 0; ch < 2; ++ch)
        {
            auto row = bounds.removeFromTop (rowH);
            g.setColour (brand::textSecondary);
            g.setFont (brand::monoRegular (9.0f));
            g.drawText (ch == 0 ? tr (TextKey::CompactMeters_OutL) : tr (TextKey::CompactMeters_OutR),
                        row.removeFromLeft (labelW),
                        juce::Justification::centredLeft);

            auto barArea = row.removeFromLeft (juce::jmax (20, row.getWidth() - 96));
            drawBar (barArea, outBars[ch], brand::accent);
        }
    }
}
