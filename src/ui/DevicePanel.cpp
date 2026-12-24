// raw-radio-studio — audio device panel (Epic 1).

#include "DevicePanel.h"

#include "BrandColours.h"
#include "BrandFonts.h"
#include "DevicePanelLayout.h"
#include "ui/EngineStatusText.h"
#include "ui/UiText.h"

namespace rrs
{
    namespace
    {
        /** Fills `box` with `names`, preferring (in order) the caller's previous
            selection, then the device the engine actually has open, then the
            first entry. Empty lists clear the box. Used for both the input and
            the output selector so a hot-plug removal falls back gracefully. */
        void populateDeviceBox (juce::ComboBox& box,
                                const juce::StringArray& names,
                                const juce::String& previousSelection,
                                const juce::String& currentDevice)
        {
            box.clear (juce::dontSendNotification);
            box.addItemList (names, 1);

            if (previousSelection.isNotEmpty() && names.contains (previousSelection))
                box.setText (previousSelection, juce::dontSendNotification);
            else if (currentDevice.isNotEmpty() && names.contains (currentDevice))
                box.setText (currentDevice, juce::dontSendNotification);
            else if (! names.isEmpty())
                box.setSelectedItemIndex (0, juce::dontSendNotification);
            else
                box.setText ({}, juce::dontSendNotification);
        }
    }

    DevicePanel::DevicePanel (AudioEngine& engine)
        : audio (engine)
    {
        for (auto* label : { &typeLabel, &inputLabel, &outputLabel, &rateLabel, &bufferLabel })
        {
            label->setJustificationType (juce::Justification::centredLeft);
            label->setFont (brand::uiRegular (13.0f));
            label->setColour (juce::Label::textColourId, brand::textSecondary);
            addAndMakeVisible (*label);
        }

        typeLabel.setText (tr (TextKey::Device_Backend), juce::dontSendNotification);
        inputLabel.setText (tr (TextKey::Device_Input), juce::dontSendNotification);
        outputLabel.setText (tr (TextKey::Device_Output), juce::dontSendNotification);
        rateLabel.setText (tr (TextKey::Device_SampleRate), juce::dontSendNotification);
        bufferLabel.setText (tr (TextKey::Device_Buffer), juce::dontSendNotification);

        addAndMakeVisible (typeBox);
        addAndMakeVisible (inputBox);
        addAndMakeVisible (outputBox);
        addAndMakeVisible (rateBox);
        addAndMakeVisible (bufferBox);
        addAndMakeVisible (applyButton);
        addAndMakeVisible (rescanButton);

        inputBox.setTooltip (tr (TextKey::Device_InputTip));
        outputBox.setTooltip (tr (TextKey::Device_OutputTip));

        statusLabel.setJustificationType (juce::Justification::centredLeft);
        statusLabel.setFont (brand::uiRegular (12.0f));
        statusLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        addAndMakeVisible (statusLabel);

        errorLabel.setJustificationType (juce::Justification::topLeft);
        errorLabel.setFont (brand::uiRegular (12.0f));
        errorLabel.setColour (juce::Label::textColourId, brand::errorText);
        errorLabel.setMinimumHorizontalScale (1.0f);
        addAndMakeVisible (errorLabel);

        typeBox.onChange = [this] { refreshDevices(); };
        applyButton.onClick = [this] { applySelection(); };
        rescanButton.onClick = [this] { refreshAll(); };

        rescanButton.setIconName ("arrows-clockwise");
        applyButton.setTooltip (tr (TextKey::Device_ApplyTip));
        rescanButton.setTooltip (tr (TextKey::Device_RescanTip));

        audio.deviceManager().deviceManager.addChangeListener (this);
        refreshAll();
    }

    DevicePanel::~DevicePanel()
    {
        audio.deviceManager().deviceManager.removeChangeListener (this);
    }

    //==============================================================================
    void DevicePanel::refreshAll()
    {
        const juce::ScopedValueSetter<bool> guard (updating, true);

        auto types = audio.getDeviceTypeNames();
        typeBox.clear (juce::dontSendNotification);
        typeBox.addItemList (types, 1);
        typeBox.setText (audio.getCurrentDeviceTypeName(), juce::dontSendNotification);

        refreshDevices();
        updateStatus();
    }

    void DevicePanel::refreshDevices()
    {
        const juce::ScopedValueSetter<bool> guard (updating, true);

        // Keep the user's current choice if it still exists; otherwise follow the
        // device the engine actually has open, then the first entry. This makes
        // a hot-plug removal of the selected device fall back gracefully instead
        // of leaving a dead name in the box.
        populateDeviceBox (inputBox,
                           audio.getInputDeviceNames(),
                           inputBox.getText(),
                           audio.getCurrentInputDeviceName());

        populateDeviceBox (outputBox,
                           audio.getOutputDeviceNames(),
                           outputBox.getText(),
                           audio.getCurrentOutputDeviceName());

        refreshRatesAndBuffers();
    }

    void DevicePanel::refreshRatesAndBuffers()
    {
        const juce::ScopedValueSetter<bool> guard (updating, true);

        const auto currentRate = audio.getCurrentSampleRate();
        auto rates = audio.getAvailableSampleRates();
        rateBox.clear (juce::dontSendNotification);

        for (int i = 0; i < rates.size(); ++i)
            rateBox.addItem (juce::String ((int) rates[i]) + " Hz", i + 1);

        bool rateSelected = false;
        for (int i = 0; i < rates.size(); ++i)
            if (juce::approximatelyEqual (rates[i], currentRate))
            {
                rateBox.setSelectedItemIndex (i, juce::dontSendNotification);
                rateSelected = true;
            }

        if (! rateSelected && ! rates.isEmpty())
            for (int i = 0; i < rates.size(); ++i)
                if (juce::approximatelyEqual (rates[i], AudioEngine::defaultSampleRate))
                    rateBox.setSelectedItemIndex (i, juce::dontSendNotification);

        const auto currentBuffer = audio.getCurrentBufferSize();
        auto sizes = audio.getAvailableBufferSizes();
        bufferBox.clear (juce::dontSendNotification);

        for (int i = 0; i < sizes.size(); ++i)
            bufferBox.addItem (juce::String (sizes[i]) + tr (TextKey::Device_SamplesSuffix), i + 1);

        bool bufferSelected = false;
        for (int i = 0; i < sizes.size(); ++i)
            if (sizes[i] == currentBuffer)
            {
                bufferBox.setSelectedItemIndex (i, juce::dontSendNotification);
                bufferSelected = true;
            }

        if (! bufferSelected && ! sizes.isEmpty())
            for (int i = 0; i < sizes.size(); ++i)
                if (sizes[i] == 512)
                    bufferBox.setSelectedItemIndex (i, juce::dontSendNotification);
    }

    void DevicePanel::updateStatus()
    {
        if (audio.hasActiveDevice())
        {
            const auto in  = audio.getCurrentInputDeviceName();
            const auto out = audio.getCurrentOutputDeviceName();

            statusLabel.setText (tr (TextKey::Device_StatusLine,
                                     { { "in", in.isNotEmpty() ? in : tr (TextKey::Device_None) },
                                       { "out", out.isNotEmpty() ? out : tr (TextKey::Device_None) },
                                       { "rate", juce::String ((int) audio.getCurrentSampleRate()) },
                                       { "buf", juce::String (audio.getCurrentBufferSize()) },
                                       { "lat", juce::String (audio.getEstimatedRoundTripLatencyMs(), 1) } }),
                                 juce::dontSendNotification);
        }
        else
        {
            statusLabel.setText (tr (TextKey::Device_NoDeviceOpen), juce::dontSendNotification);
        }

        if (audio.getLastError().isNotEmpty())
            setError (audio.getLastError());
        else
            setError ({});
    }

    int DevicePanel::getPreferredHeight() const
    {
        return devicePanelHeightFor (hasError());
    }

    bool DevicePanel::hasError() const
    {
        return errorLabel.getText().isNotEmpty();
    }

    void DevicePanel::setError (const juce::String& message)
    {
        const bool wasError = hasError();
        // P0.5b-3: engine/device errors are canonical EN; localise at the
        // display boundary (already-localised UI text and empty strings stay
        // unchanged).
        errorLabel.setText (localizeEngineMessage (message), juce::dontSendNotification);

        if (wasError != hasError() && onLayoutChanged != nullptr)
            onLayoutChanged();
    }

    void DevicePanel::applySelection()
    {
        setError ({});

        if (typeBox.getText() != audio.getCurrentDeviceTypeName())
        {
            if (auto error = audio.setDeviceType (typeBox.getText()); error.isNotEmpty())
            {
                setError (error);
                return;
            }

            refreshDevices();
        }

        const auto inputName  = inputBox.getText();
        const auto outputName = outputBox.getText();

        if (inputName.isEmpty() && outputName.isEmpty())
        {
            setError (tr (TextKey::Device_SelectFirst));
            return;
        }

        const auto sampleRate = rateBox.getText().getDoubleValue();
        const auto bufferSize = bufferBox.getText().getIntValue();

        {
            const juce::ScopedValueSetter<bool> guard (updating, true);

            if (auto error = audio.applyDeviceSetup (inputName, outputName, sampleRate, bufferSize);
                error.isNotEmpty())
            {
                setError (error);

                // The failed selection did not take effect: reflect the device
                // that is still open (an input-only mic keeps the output, and a
                // failed apply never tore the working device down).
                refreshDevices();
                updateStatus();
                return;
            }
        }

        updateStatus();

        if (onDeviceChanged)
            onDeviceChanged();
    }

    void DevicePanel::changeListenerCallback (juce::ChangeBroadcaster*)
    {
        if (updating)
            return;

        refreshAll();

        if (onDeviceChanged)
            onDeviceChanged();
    }

    //==============================================================================
    void DevicePanel::paint (juce::Graphics& g)
    {
        g.setColour (brand::bgPanel);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);

        g.setColour (brand::textPrimary);
        g.setFont (brand::uiSemiBold (14.0f));
        g.drawText (tr (TextKey::Device_Title), getLocalBounds().reduced (12).removeFromTop (18),
                    juce::Justification::centredLeft);
    }

    void DevicePanel::resized()
    {
        const auto layout = computeDevicePanelLayout (getLocalBounds(), hasError());

        typeLabel.setBounds (layout.typeLabel);
        typeBox.setBounds (layout.typeBox);
        inputLabel.setBounds (layout.inputLabel);
        inputBox.setBounds (layout.inputBox);
        outputLabel.setBounds (layout.outputLabel);
        outputBox.setBounds (layout.outputBox);
        rateLabel.setBounds (layout.rateLabel);
        rateBox.setBounds (layout.rateBox);
        bufferLabel.setBounds (layout.bufferLabel);
        bufferBox.setBounds (layout.bufferBox);
        applyButton.setBounds (layout.applyButton);
        rescanButton.setBounds (layout.rescanButton);
        statusLabel.setBounds (layout.statusLabel);
        errorLabel.setBounds (layout.errorLabel);
    }
}
