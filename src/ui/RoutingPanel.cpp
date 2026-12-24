// raw-radio-studio — routing + software cue mixes panel (Epic 3).

#include "RoutingPanel.h"

#include "ui/BrandColours.h"
#include "ui/BrandFonts.h"
#include "ui/BusModel.h"
#include "ui/EngineStatusText.h"
#include "ui/UiText.h"

namespace rrs
{
    namespace te = tracktion;

    namespace
    {
        // Output combo: id 1 = default output, ids 2.. = wave output devices.
        constexpr int defaultOutputItemId = 1;
    }

    RoutingPanel::RoutingPanel (Session& sessionRef)
        : session (sessionRef)
    {
        for (auto* c : { &trackBox, &outputBox, &submixBox, &cueBox, &cueOutputBox })
            addAndMakeVisible (*c);

        for (auto* b : { &addSubmixButton, &assignSubmixButton, &unassignSubmixButton,
                         &addCueButton, &removeCueButton, &closeButton })
            addAndMakeVisible (*b);

        addAndMakeVisible (sendToggle);
        addAndMakeVisible (sendSlider);
        addAndMakeVisible (sendLabel);
        addAndMakeVisible (listenButton);
        addAndMakeVisible (returnFxButton);
        addAndMakeVisible (returnGainSlider);
        addAndMakeVisible (returnGainLabel);
        addAndMakeVisible (statusLabel);

        trackBox.setTooltip (tr (TextKey::Routing_TrackBoxTip));
        outputBox.setTooltip (tr (TextKey::Routing_OutputBoxTip));
        submixBox.setTooltip (tr (TextKey::Routing_SubmixBoxTip));
        cueBox.setTooltip (tr (TextKey::Routing_CueBoxTip));
        cueOutputBox.setTooltip (tr (TextKey::Routing_CueOutputBoxTip));

        sendToggle.setTooltip (tr (TextKey::Routing_SendToggleTip));
        sendSlider.setRange (-100.0, 12.0, 0.5);
        sendSlider.setTextValueSuffix (" dB");
        sendSlider.setTooltip (tr (TextKey::Routing_SendSliderTip));
        sendSlider.setColour (juce::Slider::textBoxTextColourId, brand::textPrimary);
        sendSlider.setColour (juce::Slider::textBoxOutlineColourId, brand::border);

        sendLabel.setFont (brand::uiRegular (12.0f));
        sendLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        sendLabel.setJustificationType (juce::Justification::centredRight);
        sendLabel.setText (tr (TextKey::Routing_SendLabel), juce::dontSendNotification);

        listenButton.setTooltip (tr (TextKey::Bus_ListenTip));
        returnFxButton.setTooltip (tr (TextKey::Bus_ReturnFxTip));

        returnGainSlider.setRange (busmodel::minSendDb, busmodel::maxSendDb, 0.5);
        returnGainSlider.setTextValueSuffix (" dB");
        returnGainSlider.setTooltip (tr (TextKey::Bus_ReturnGainLabel));
        returnGainSlider.setColour (juce::Slider::textBoxTextColourId, brand::textPrimary);
        returnGainSlider.setColour (juce::Slider::textBoxOutlineColourId, brand::border);

        returnGainLabel.setFont (brand::uiRegular (12.0f));
        returnGainLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        returnGainLabel.setJustificationType (juce::Justification::centredRight);
        returnGainLabel.setText (tr (TextKey::Bus_ReturnGainLabel), juce::dontSendNotification);

        statusLabel.setFont (brand::uiRegular (12.0f));
        statusLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        statusLabel.setJustificationType (juce::Justification::centredLeft);

        trackBox.onChange = [this] { refreshControlsFromSelection(); updateStatus(); };
        outputBox.onChange = [this] { applyTrackOutput(); };
        cueBox.onChange = [this] { refreshControlsFromSelection(); updateStatus(); };
        cueOutputBox.onChange = [this] { applyCueOutput(); };
        sendToggle.onClick = [this] { applySend(); };
        sendSlider.onDragEnd = [this] { applySend(); };
        listenButton.onClick = [this] { toggleBusListen(); };
        returnGainSlider.onValueChange = [this] { applyReturnGain(); };
        returnGainSlider.onDragEnd = [this]
        {
            if (selectedCueIndex() >= 0)
            {
                session.save();
                updateStatus();
            }
        };

        returnFxButton.onClick = [this]
        {
            const auto cue = selectedCueIndex();

            if (cue >= 0 && onOpenFx != nullptr)
            {
                const auto info = session.getCueMix (cue);

                if (info.returnTrackIndex >= 0)
                    onOpenFx (info.returnTrackIndex);
            }
        };

        addSubmixButton.onClick = [this]
        {
            session.createSubmixFolder ({});
            rebuildSubmixList();
            updateStatus();
        };
        assignSubmixButton.onClick = [this]
        {
            const auto track = selectedTrackIndex();
            const auto folder = submixBox.getSelectedId() - 1;

            if (track >= 0 && folder >= 0)
                session.addTrackToSubmix (track, folder);

            updateStatus();
        };
        unassignSubmixButton.onClick = [this]
        {
            const auto track = selectedTrackIndex();

            if (track >= 0)
                session.removeTrackFromSubmix (track);

            rebuildSubmixList();
            updateStatus();
        };
        addCueButton.onClick = [this]
        {
            const auto result = session.createCueMix (
                busmodel::defaultBusName (session.getNumCueMixes() + 1));

            if (result < 0)
            {
                statusLabel.setText (tr (TextKey::Bus_CreateFailed), juce::dontSendNotification);
                return;
            }

            rebuildCueList();

            if (session.getNumCueMixes() > 0)
                cueBox.setSelectedId (session.getNumCueMixes(), juce::dontSendNotification);

            refreshControlsFromSelection();
            updateStatus();
        };
        removeCueButton.onClick = [this]
        {
            const auto cue = selectedCueIndex();

            if (cue >= 0 && ! session.removeCueMix (cue))
            {
                statusLabel.setText (tr (TextKey::Bus_RemoveFailed), juce::dontSendNotification);
                return;
            }

            rebuildCueList();
            refreshControlsFromSelection();
            updateStatus();
        };
        closeButton.onClick = [this] { if (onClose) onClose(); };

        rebuildTrackList();
        rebuildSubmixList();
        rebuildCueList();
        refreshControlsFromSelection();
        updateStatus();

        startTimerHz (4);
    }

    RoutingPanel::~RoutingPanel()
    {
        stopTimer();
    }

    void RoutingPanel::refresh()
    {
        rebuildTrackList();
        rebuildSubmixList();
        rebuildCueList();
        refreshControlsFromSelection();
        updateStatus();
    }

    void RoutingPanel::timerCallback()
    {
        if (isShowing())
            updateStatus();
    }

    //==============================================================================
    void RoutingPanel::paint (juce::Graphics& g)
    {
        g.fillAll (brand::bgPanel);
        g.setColour (brand::border);
        g.drawRect (getLocalBounds(), 1);

        g.setColour (brand::textPrimary);
        g.setFont (brand::uiSemiBold (16.0f));
        g.drawText (tr (TextKey::Routing_Title), getLocalBounds().removeFromTop (34).reduced (14, 0),
                    juce::Justification::centredLeft);

        g.setColour (brand::textSecondary);
        g.setFont (brand::uiSemiBold (12.0f));
        const auto submixHeader = juce::Rectangle<int> (14, 34 + 34 + 10 - 2, 200, 14);
        g.drawText (tr (TextKey::Routing_SubmixHeader), submixHeader, juce::Justification::centredLeft);
    }

    void RoutingPanel::resized()
    {
        auto area = getLocalBounds().reduced (14);
        area.removeFromTop (34); // title

        auto trackRow = area.removeFromTop (30);
        trackBox.setBounds (trackRow.removeFromLeft (240));
        trackRow.removeFromLeft (10);
        sendLabel.setBounds (trackRow.removeFromLeft (44));
        sendToggle.setBounds (trackRow.removeFromLeft (80));
        trackRow.removeFromLeft (10);
        outputBox.setBounds (trackRow);

        area.removeFromTop (10);

        auto submixRow = area.removeFromTop (30);
        submixBox.setBounds (submixRow.removeFromLeft (240));
        submixRow.removeFromLeft (8);
        addSubmixButton.setBounds (submixRow.removeFromLeft (90));
        submixRow.removeFromLeft (6);
        assignSubmixButton.setBounds (submixRow.removeFromLeft (90));
        submixRow.removeFromLeft (6);
        unassignSubmixButton.setBounds (submixRow.removeFromLeft (100));

        area.removeFromTop (12);

        // Cue section.
        auto cueRow = area.removeFromTop (30);
        cueBox.setBounds (cueRow.removeFromLeft (200));
        cueRow.removeFromLeft (8);
        addCueButton.setBounds (cueRow.removeFromLeft (120));
        cueRow.removeFromLeft (6);
        removeCueButton.setBounds (cueRow.removeFromLeft (120));
        cueRow.removeFromLeft (8);
        cueOutputBox.setBounds (cueRow);

        area.removeFromTop (8);

        auto sendRow = area.removeFromTop (30);
        sendSlider.setBounds (sendRow.removeFromLeft (juce::jmin (320, sendRow.getWidth())));

        area.removeFromTop (8);

        // A3 bus return row: listen (monitor only), return gain, bus FX chain.
        auto returnRow = area.removeFromTop (30);
        listenButton.setBounds (returnRow.removeFromLeft (110));
        returnRow.removeFromLeft (8);
        returnGainLabel.setBounds (returnRow.removeFromLeft (72));
        returnGainSlider.setBounds (returnRow.removeFromLeft (juce::jmin (240, returnRow.getWidth())));
        returnRow.removeFromLeft (8);
        returnFxButton.setBounds (returnRow.removeFromLeft (72));

        // Footer: status + close.
        auto footer = getLocalBounds().reduced (14).removeFromBottom (30);
        closeButton.setBounds (footer.removeFromRight (90));
        footer.removeFromRight (10);
        statusLabel.setBounds (footer);
    }

    //==============================================================================
    int RoutingPanel::selectedTrackIndex() const       { return trackBox.getSelectedId() - 1; }
    int RoutingPanel::selectedCueIndex() const          { return cueBox.getSelectedId() - 1; }

    void RoutingPanel::rebuildTrackList()
    {
        const juce::ScopedValueSetter<bool> guard (updating, true);
        trackBox.clear (juce::dontSendNotification);

        for (int i = 0; i < session.getNumAudioTracks(); ++i)
        {
            auto name = session.getTrackName (i);

            if (name.isEmpty())
                name = tr (TextKey::Plugin_TrackFallback, { { "n", juce::String (i + 1) } });

            if (session.isCueReturnTrack (i))
                name << tr (TextKey::Routing_CueSuffix);

            trackBox.addItem (name, i + 1);
        }

        if (session.getNumAudioTracks() > 0 && trackBox.getSelectedId() == 0)
            trackBox.setSelectedId (1, juce::dontSendNotification);
    }

    void RoutingPanel::rebuildOutputList (juce::ComboBox& box, const juce::String& currentID)
    {
        box.clear (juce::dontSendNotification);
        box.addItem (tr (TextKey::Routing_DefaultOutput), defaultOutputItemId);

        const auto ids = session.getAvailableOutputDeviceIDs();
        const auto names = session.getAvailableOutputDeviceNames();

        int selected = defaultOutputItemId;

        for (int i = 0; i < ids.size(); ++i)
        {
            box.addItem (names[i], defaultOutputItemId + 1 + i);

            if (ids[i] == currentID)
                selected = defaultOutputItemId + 1 + i;
        }

        box.setSelectedId (selected, juce::dontSendNotification);
    }

    void RoutingPanel::rebuildSubmixList()
    {
        const juce::ScopedValueSetter<bool> guard (updating, true);
        submixBox.clear (juce::dontSendNotification);

        for (int i = 0; i < session.getNumSubmixFolders(); ++i)
            submixBox.addItem (session.getSubmixFolderName (i), i + 1);

        if (session.getNumSubmixFolders() > 0 && submixBox.getSelectedId() == 0)
            submixBox.setSelectedId (1, juce::dontSendNotification);
    }

    void RoutingPanel::rebuildCueList()
    {
        const juce::ScopedValueSetter<bool> guard (updating, true);
        const auto previous = cueBox.getSelectedId();
        cueBox.clear (juce::dontSendNotification);

        for (int i = 0; i < session.getNumCueMixes(); ++i)
            cueBox.addItem (session.getCueMix (i).name, i + 1);

        if (cueBox.getNumItems() > 0)
            cueBox.setSelectedId (juce::jlimit (1, cueBox.getNumItems(), previous > 0 ? previous : 1),
                                  juce::dontSendNotification);
    }

    void RoutingPanel::refreshControlsFromSelection()
    {
        const juce::ScopedValueSetter<bool> guard (updating, true);
        const auto track = selectedTrackIndex();
        const auto cue = selectedCueIndex();

        if (track >= 0)
            rebuildOutputList (outputBox, session.getTrackOutputDevice (track));
        else
            rebuildOutputList (outputBox, {});

        if (cue >= 0)
        {
            const auto info = session.getCueMix (cue);
            rebuildOutputList (cueOutputBox, info.outputDeviceID);

            if (track >= 0)
            {
                const auto db = session.getCueSendLevelDb (track, cue);
                sendSlider.setValue (db, juce::dontSendNotification);
                sendToggle.setToggleState (session.isCueSendEnabled (track, cue),
                                           juce::dontSendNotification);
                sendToggle.setEnabled (true);
                sendSlider.setEnabled (true);
            }
            else
            {
                sendToggle.setEnabled (false);
                sendSlider.setEnabled (false);
            }

            const bool listening = session.isCueMixListening (cue);
            listenButton.setEnabled (true);
            listenButton.setToggleState (listening, juce::dontSendNotification);
            listenButton.setButtonText (busmodel::listenButtonText (listening));
            returnFxButton.setEnabled (info.returnTrackIndex >= 0);
            returnGainSlider.setEnabled (info.returnTrackIndex >= 0);

            if (info.returnTrackIndex >= 0)
                returnGainSlider.setValue (session.getTrackGainDb (info.returnTrackIndex),
                                           juce::dontSendNotification);
        }
        else
        {
            rebuildOutputList (cueOutputBox, {});
            sendToggle.setEnabled (false);
            sendSlider.setEnabled (false);
            listenButton.setEnabled (false);
            listenButton.setToggleState (false, juce::dontSendNotification);
            listenButton.setButtonText (busmodel::listenButtonText (false));
            returnFxButton.setEnabled (false);
            returnGainSlider.setEnabled (false);
        }

        repaint();
    }

    void RoutingPanel::updateStatus()
    {
        auto text = tr (TextKey::Routing_StatusCounts,
                        { { "tracks", juce::String (session.getNumAudioTracks()) },
                          { "buses", juce::String (session.getNumSubmixFolders()) },
                          { "cues", juce::String (session.getNumCueMixes()) },
                          { "outputs", juce::String (session.getAvailableOutputDeviceIDs().size()) } });

        if (session.getListeningCueMixIndex() >= 0)
        {
            const auto listening = session.getCueMix (session.getListeningCueMixIndex());
            text << "   -   " << busmodel::listenStatusText (listening.name, true);
        }

        if (session.getLastError().isNotEmpty())
            text << "   -   " << localizeEngineMessage (session.getLastError());

        statusLabel.setText (text, juce::dontSendNotification);
    }

    //==============================================================================
    void RoutingPanel::applyTrackOutput()
    {
        if (updating)
            return;

        const auto track = selectedTrackIndex();
        const auto id = outputBox.getSelectedId();

        if (track < 0 || id <= 0)
            return;

        if (id == defaultOutputItemId)
        {
            session.setTrackOutputToDefault (track);
        }
        else
        {
            const auto ids = session.getAvailableOutputDeviceIDs();
            const auto deviceIndex = id - defaultOutputItemId - 1;

            if (juce::isPositiveAndBelow (deviceIndex, ids.size()))
                session.setTrackOutputToDevice (track, ids[deviceIndex]);
        }

        updateStatus();
    }

    void RoutingPanel::applyCueOutput()
    {
        if (updating)
            return;

        const auto cue = selectedCueIndex();
        const auto id = cueOutputBox.getSelectedId();

        if (cue < 0 || id <= 0)
            return;

        if (id == defaultOutputItemId)
        {
            session.setCueMixOutputDevice (cue, {});
        }
        else
        {
            const auto ids = session.getAvailableOutputDeviceIDs();
            const auto deviceIndex = id - defaultOutputItemId - 1;

            if (juce::isPositiveAndBelow (deviceIndex, ids.size()))
                session.setCueMixOutputDevice (cue, ids[deviceIndex]);
        }

        updateStatus();
    }

    void RoutingPanel::applySend()
    {
        if (updating)
            return;

        const auto track = selectedTrackIndex();
        const auto cue = selectedCueIndex();

        if (track < 0 || cue < 0)
            return;

        session.setCueSendLevelDb (track, cue, (float) sendSlider.getValue());
        session.setCueSendEnabled (track, cue, sendToggle.getToggleState());

        refreshControlsFromSelection();
        updateStatus();
    }

    void RoutingPanel::applyReturnGain()
    {
        if (updating)
            return;

        const auto cue = selectedCueIndex();

        if (cue < 0)
            return;

        const auto info = session.getCueMix (cue);

        if (info.returnTrackIndex >= 0)
            session.setTrackGainDb (info.returnTrackIndex, (float) returnGainSlider.getValue());

        updateStatus();
    }

    void RoutingPanel::toggleBusListen()
    {
        if (updating)
            return;

        const auto cue = selectedCueIndex();

        if (cue < 0)
            return;

        const bool wasListening = session.isCueMixListening (cue);

        if (wasListening)
            session.clearCueMixListening();
        else if (! session.setCueMixListening (cue, true))
            statusLabel.setText (session.getLastError().isNotEmpty()
                                     ? localizeEngineMessage (session.getLastError())
                                     : tr (TextKey::Bus_ListenFailed),
                                 juce::dontSendNotification);

        refreshControlsFromSelection();
        updateStatus();
    }
}
