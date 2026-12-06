// raw-radio-studio — concert channel strips panel (Epic 9, R2-A3).

#include "ConcertTracksPanel.h"

#include "BrandColours.h"
#include "BrandFonts.h"
#include "MeterBallistics.h"

#include "studio/Session.h"

#include <algorithm>

namespace rrs
{
    namespace
    {
        constexpr int meterWidth = 120;

        juce::Colour meterColourFor (float db)
        {
            if (db > -1.0f)
                return juce::Colour (0xffe06c6c);

            return db > -18.0f ? juce::Colour (0xff6cc28a) : juce::Colour (0xff4a8f5f);
        }
    }

    //==============================================================================
    ConcertChannelStrip::ConcertChannelStrip (Session& s, int index)
        : session (s), trackIndex (index)
    {
        indexLabel.setText (juce::String (index + 1).paddedLeft ('0', 2), juce::dontSendNotification);
        indexLabel.setFont (brand::monoRegular (12.0f));
        indexLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        addAndMakeVisible (indexLabel);

        roleLabel.setText (session.getTrackName (index), juce::dontSendNotification);
        roleLabel.setFont (brand::uiSemiBold (13.0f));
        roleLabel.setColour (juce::Label::textColourId, brand::textPrimary);
        addAndMakeVisible (roleLabel);

        inputLabel.setFont (brand::monoRegular (11.0f));
        inputLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        addAndMakeVisible (inputLabel);

        stateLabel.setFont (brand::monoRegular (11.0f));
        stateLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        addAndMakeVisible (stateLabel);

        armButton.setClickingTogglesState (true);
        armButton.setToggleState (session.isTrackArmed (index), juce::dontSendNotification);
        armButton.setTooltip ("Record this channel");
        armButton.onClick = [this]
        {
            session.setTrackArmed (trackIndex, armButton.getToggleState());
            refresh();
        };
        addAndMakeVisible (armButton);

        muteButton.setClickingTogglesState (true);
        muteButton.setToggleState (session.isTrackMuted (index), juce::dontSendNotification);
        muteButton.setTooltip ("Mute monitoring for this channel");
        muteButton.onClick = [this] { session.setTrackMute (trackIndex, muteButton.getToggleState()); };
        addAndMakeVisible (muteButton);

        refresh();
    }

    void ConcertChannelStrip::refresh()
    {
        const auto reading = session.peekTrackMeter (trackIndex);
        const auto db = juce::jmax (reading.peakDb[0], reading.peakDb[1]);

        meterDb = db;
        peakHoldDb = juce::jmax (peakHoldDb - 1.0f, db);
        hasSignal = db > -60.0f;
        recording = session.isTrackRecording (trackIndex);

        armButton.setToggleState (session.isTrackArmed (trackIndex), juce::dontSendNotification);
        muteButton.setToggleState (session.isTrackMuted (trackIndex), juce::dontSendNotification);

        const auto mapping = session.getTrackInputMapping (trackIndex);
        inputLabel.setText ("in " + juce::String (mapping.firstChannel + 1),
                            juce::dontSendNotification);

        juce::String state;

        if (recording)
            state << "REC";
        else if (! hasSignal)
            state << "no signal";

        stateLabel.setText (state, juce::dontSendNotification);
        stateLabel.setColour (juce::Label::textColourId,
                              recording ? juce::Colour (0xffe06c6c)
                                        : (hasSignal ? brand::textSecondary
                                                     : juce::Colour (0xffb08a4a)));

        repaint();
    }

    void ConcertChannelStrip::paint (juce::Graphics& g)
    {
        g.fillAll (brand::bgElevated.withAlpha (recording ? 0.25f : 0.12f));

        auto area = getLocalBounds().reduced (6, 4);
        area.removeFromLeft (indexLabel.getWidth() + 6);
        area.removeFromLeft (roleLabel.getWidth() + 8);

        auto meter = area.removeFromLeft (meterWidth).reduced (0, 6);

        g.setColour (brand::bgWindow);
        g.fillRoundedRectangle (meter.toFloat(), 2.0f);

        const auto normalised = MeterBallistics::normaliseMeterDb (meterDb);
        const auto hold = MeterBallistics::normaliseMeterDb (peakHoldDb);

        if (normalised > 0.0f)
        {
            g.setColour (meterColourFor (meterDb));
            g.fillRoundedRectangle (meter.toFloat().withWidth (meter.getWidth() * normalised), 2.0f);
        }

        if (hold > 0.0f)
        {
            const auto x = (float) meter.getX() + (float) meter.getWidth() * hold;
            g.setColour (brand::textPrimary.withAlpha (0.8f));
            g.fillRect (juce::Rectangle<float> (x, (float) meter.getY(), 1.5f, (float) meter.getHeight()));
        }
    }

    void ConcertChannelStrip::resized()
    {
        auto area = getLocalBounds().reduced (6, 4);

        indexLabel.setBounds (area.removeFromLeft (24));
        roleLabel.setBounds (area.removeFromLeft (juce::jmin (150, juce::jmax (60, area.getWidth() / 4))));
        area.removeFromLeft (meterWidth + 8);
        inputLabel.setBounds (area.removeFromLeft (48));
        stateLabel.setBounds (area.removeFromLeft (70));

        muteButton.setBounds (area.removeFromRight (28).reduced (0, 3));
        area.removeFromRight (4);
        armButton.setBounds (area.removeFromRight (52).reduced (0, 3));
    }

    //==============================================================================
    ConcertTracksPanel::ConcertTracksPanel (Session& s) : session (s)
    {
        header.setFont (brand::uiSemiBold (12.0f));
        header.setColour (juce::Label::textColourId, brand::textSecondary);
        addAndMakeVisible (header);

        viewport.setViewedComponent (&content, false);
        viewport.setScrollBarsShown (true, false);
        addAndMakeVisible (viewport);

        startTimerHz (20);
    }

    ConcertTracksPanel::~ConcertTracksPanel()
    {
        stopTimer();
    }

    void ConcertTracksPanel::setRemainingProvider (std::function<juce::String()> provider)
    {
        remainingProvider = std::move (provider);
    }

    void ConcertTracksPanel::refreshStructure()
    {
        const int tracks = juce::jmin (session.getNumAudioTracks(), InputLevels::maxChannels);

        if ((int) strips.size() == tracks)
        {
            for (auto& strip : strips)
                strip->refresh();

            updateHeader();
            return;
        }

        strips.clear();

        for (int i = 0; i < tracks; ++i)
        {
            auto strip = std::make_unique<ConcertChannelStrip> (session, i);
            content.addAndMakeVisible (*strip);
            strips.push_back (std::move (strip));
        }

        updateHeader();
        resized();
    }

    void ConcertTracksPanel::timerCallback()
    {
        for (auto& strip : strips)
            strip->refresh();

        updateHeader();
    }

    void ConcertTracksPanel::updateHeader()
    {
        juce::String text ("Concert session");

        if (auto* project = session.getStudioProject())
            if (project->getConcert().isNotEmpty())
                text = project->getConcert();

        text << "  ·  " << juce::String ((int) strips.size()) << " channels";

        const int armed = (int) std::count_if (strips.begin(), strips.end(),
                                               [] (auto& strip)
                                               { return strip->isVisible(); });

        juce::ignoreUnused (armed);

        if (session.isRecording())
            text << "  ·  REC";

        if (remainingProvider != nullptr)
        {
            const auto remaining = remainingProvider();

            if (remaining.isNotEmpty())
                text << "  ·  left " << remaining;
        }

        if (header.getText() != text)
            header.setText (text, juce::dontSendNotification);
    }

    void ConcertTracksPanel::paint (juce::Graphics& g)
    {
        g.setColour (brand::bgWindow);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 4.0f);
        g.setColour (brand::bgElevated.withAlpha (0.6f));
        g.drawHorizontalLine (headerHeight, 0.0f, (float) getWidth());
    }

    void ConcertTracksPanel::resized()
    {
        auto area = getLocalBounds().reduced (8, 4);

        header.setBounds (area.removeFromTop (headerHeight - 4));

        viewport.setBounds (area);

        const int width = juce::jmax (200, viewport.getWidth() - 16);
        int y = 0;

        for (auto& strip : strips)
        {
            strip->setBounds (0, y, width, ConcertChannelStrip::preferredHeight);
            y += ConcertChannelStrip::preferredHeight;
        }

        content.setSize (width, juce::jmax (y, 1));
    }
}
