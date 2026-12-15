// raw-radio-studio — per-track FX panel (see FxPanel.h).

#include "FxPanel.h"

#include "BrandColours.h"
#include "BrandFonts.h"
#include "studio/BuiltinEffects.h"
#include "ui/EffectGuidance.h"

namespace rrs
{
    namespace
    {
        /** Slider that reports press/release so a drag maps onto ONE Session
            parameter gesture (begin on press, live updates while dragging, one
            save/undo step on release). */
        class GuidanceSlider final : public juce::Slider
        {
        public:
            std::function<void()> onPress;
            std::function<void()> onRelease;

            void mouseDown (const juce::MouseEvent& e) override
            {
                if (onPress != nullptr)
                    onPress();

                juce::Slider::mouseDown (e);
            }

            void mouseUp (const juce::MouseEvent& e) override
            {
                juce::Slider::mouseUp (e);

                if (onRelease != nullptr)
                    onRelease();
            }
        };

        float rawFromGuidance (const fxguide::ParamGuidance& guidance, float displayValue,
                               float minValue, float maxValue) noexcept
        {
            return juce::jlimit (minValue, maxValue, guidance.fromDisplay (displayValue));
        }
    }

    //==============================================================================
    /** One parameter row: human label, guidance slider, Reset button and the
        guidance bar (typical window, outside zone, neutral/default tick). */
    class ParamRow final : public juce::Component,
                           public juce::SettableTooltipClient
    {
    public:
        static constexpr int rowHeight = 54;

        ParamRow (const Session::BuiltinParameterInfo& parameter,
                  const fxguide::ParamGuidance& guidanceToUse)
            : info (parameter), guidance (guidanceToUse)
        {
            neutralRaw = fxguide::neutralFor (guidance, info.defaultValue);
            displayLabel = guidance.label.isNotEmpty() ? guidance.label : info.name;

            displayMin = guidance.toDisplay (info.minValue);
            displayMax = guidance.toDisplay (info.maxValue);

            if (guidance.scale == fxguide::Scale::InverseRatio)
            {
                // Ratio: raw runs 1/ratio (larger = gentler), display runs N:1
                // (larger = stronger). Map the slider from the gentlest ratio to
                // the strongest; when raw reaches 0 (INF) cap the slider at 20:1.
                const auto ratioMin = info.maxValue > 0.001f ? 1.0f / info.maxValue : 1.0f;
                const auto ratioMax = info.minValue > 0.001f ? 1.0f / info.minValue : 20.0f;
                displayMin = ratioMin;
                displayMax = ratioMax;
            }

            if (displayMax <= displayMin)
                displayMax = displayMin + 1.0f;

            slider.setSliderStyle (juce::Slider::LinearHorizontal);
            slider.setTextBoxStyle (juce::Slider::TextBoxRight, true, 88, 20);
            slider.setRange ((double) displayMin, (double) displayMax, 0.0);
            slider.setColour (juce::Slider::textBoxTextColourId, brand::textPrimary);
            slider.setColour (juce::Slider::textBoxOutlineColourId, brand::border);
            slider.setColour (juce::Slider::thumbColourId, brand::accent);
            slider.setColour (juce::Slider::trackColourId, brand::accent);
            slider.setColour (juce::Slider::backgroundColourId, brand::meterTrough);
            slider.textFromValueFunction = [this] (double displayValue)
            {
                return guidance.format (guidance.fromDisplay ((float) displayValue));
            };
            slider.valueFromTextFunction = [this] (const juce::String& text)
            {
                return (double) guidance.toDisplay (text.getFloatValue());
            };
            slider.setDoubleClickReturnValue (true, (double) guidance.toDisplay (neutralRaw));

            const auto tip = buildTooltip();
            setTooltip (tip);
            slider.setTooltip (tip);

            resetButton.setTooltip (tip + "\nReset to " + guidance.format (neutralRaw));
            resetButton.onClick = [this]
            {
                slider.setValue ((double) guidance.toDisplay (neutralRaw),
                                 juce::sendNotificationSync);
            };

            slider.onPress = [this]
            {
                if (dragging)
                    return;

                dragging = true;

                if (onGestureStart != nullptr)
                    onGestureStart();
            };
            slider.onRelease = [this]
            {
                if (! dragging)
                    return;

                dragging = false;

                if (onGestureEnd != nullptr)
                    onGestureEnd();
            };
            slider.onValueChange = [this]
            {
                if (updating)
                    return;

                const auto raw = rawFromGuidance (guidance, (float) slider.getValue(),
                                                  info.minValue, info.maxValue);

                if (dragging)
                {
                    if (onLiveValue != nullptr)
                        onLiveValue (raw);
                }
                else if (onCommitValue != nullptr)
                {
                    onCommitValue (raw);
                }
            };

            addAndMakeVisible (slider);
            addAndMakeVisible (resetButton);
        }

        const juce::String& getParamID() const noexcept { return info.paramID; }

        /** Updates the slider without firing the change callback (refresh). */
        void setRawValue (float raw)
        {
            const juce::ScopedValueSetter<bool> guard (updating, true);
            slider.setValue ((double) guidance.toDisplay (raw), juce::dontSendNotification);
        }

        float getRawValue() const noexcept
        {
            return rawFromGuidance (guidance, (float) slider.getValue(),
                                    info.minValue, info.maxValue);
        }

        float getDefaultRaw() const noexcept { return neutralRaw; }

        std::function<void (float raw)> onLiveValue;
        std::function<void (float raw)> onCommitValue;
        std::function<void()> onGestureStart;
        std::function<void()> onGestureEnd;

        void paint (juce::Graphics& g) override
        {
            g.setColour (brand::textPrimary);
            g.setFont (brand::uiRegular (12.0f));
            g.drawText (displayLabel, labelBounds, juce::Justification::centredLeft, true);

            // Guidance bar under the slider: red outside the typical window,
            // green inside it, a white tick at the neutral/default value.
            const auto bar = barBounds.toFloat();

            if (bar.getWidth() > 1.0f)
            {
                g.setColour (brand::record.withAlpha (0.22f));
                g.fillRoundedRectangle (bar, 3.0f);

                const auto xForDisplay = [this, bar] (float displayValue)
                {
                    const auto t = juce::jlimit (0.0f, 1.0f,
                                                 (displayValue - displayMin)
                                                     / juce::jmax (0.0001f, displayMax - displayMin));
                    return bar.getX() + t * bar.getWidth();
                };

                if (guidance.hasTypical)
                {
                    const auto a = guidance.toDisplay (guidance.typicalLow);
                    const auto b = guidance.toDisplay (guidance.typicalHigh);
                    const auto x1 = xForDisplay (juce::jmin (a, b));
                    const auto x2 = xForDisplay (juce::jmax (a, b));

                    g.setColour (brand::success.withAlpha (0.45f));
                    g.fillRoundedRectangle (juce::Rectangle<float> (x1, bar.getY(),
                                                                    juce::jmax (1.0f, x2 - x1),
                                                                    bar.getHeight()),
                                            3.0f);
                }

                const auto neutralX = xForDisplay (guidance.toDisplay (neutralRaw));
                g.setColour (brand::textPrimary);
                g.fillRect (juce::Rectangle<float> (neutralX - 1.0f, bar.getY() - 1.0f,
                                                    2.0f, bar.getHeight() + 2.0f));

                g.setColour (brand::border);
                g.drawRoundedRectangle (bar.reduced (0.5f), 3.0f, 1.0f);
            }
        }

        void resized() override
        {
            auto area = getLocalBounds();
            labelBounds = area.removeFromLeft (150);
            resetButton.setBounds (area.removeFromRight (52).withSizeKeepingCentre (52, 22));
            area.removeFromRight (6);

            auto top = area.removeFromTop (28);
            slider.setBounds (top);

            auto bottom = area.removeFromTop (barHeight);
            barBounds = bottom.withSizeKeepingCentre (bottom.getWidth(), 8).translated (0, 2);
        }

    private:
        static constexpr int barHeight = 14;

        juce::String buildTooltip() const
        {
            juce::String tip = displayLabel;

            if (guidance.hint.isNotEmpty())
                tip << "\n" << guidance.hint;

            if (guidance.hasTypical)
                tip << "\nTypical: " << fxguide::formatTypical (guidance);
            else
                tip << "\nTypical: full range";

            tip << "\nDefault: " << guidance.format (neutralRaw);
            tip << "\nRange: " << fxguide::formatRange (guidance, info.minValue, info.maxValue);
            return tip;
        }

        Session::BuiltinParameterInfo info;
        fxguide::ParamGuidance guidance;
        juce::String displayLabel;
        float displayMin = 0.0f;
        float displayMax = 1.0f;
        float neutralRaw = 0.0f;
        bool updating = false;
        bool dragging = false;

        juce::Rectangle<int> labelBounds;
        juce::Rectangle<int> barBounds;

        GuidanceSlider slider;
        BrandButton resetButton { "Reset" };
    };

    //==============================================================================
    FxPanel::FxPanel (Session& sessionRef)
        : session (sessionRef)
    {
        chainList.setRowHeight (22);
        chainList.setColour (juce::ListBox::backgroundColourId, brand::bgTertiary);
        chainList.setColour (juce::ListBox::outlineColourId, brand::border);
        chainList.setOutlineThickness (1);
        chainList.setColour (juce::ListBox::textColourId, brand::textPrimary);

        for (int i = 0; i < (int) rrs::builtin::effects().size(); ++i)
            builtinBox.addItem (rrs::builtin::effects()[(size_t) i].displayName, i + 1);

        if (builtinBox.getNumItems() > 0)
            builtinBox.setSelectedId (1, juce::dontSendNotification);

        builtinBox.setTooltip ("Built-in effect type to insert on the selected track");
        addBuiltinButton.setTooltip ("Insert the selected built-in effect at the end of the FX chain");
        removeButton.setTooltip ("Remove the selected effect from the track");
        editButton.setTooltip ("Open the selected external plugin's own editor window");

        addBuiltinButton.onClick = [this] { addBuiltin(); };
        removeButton.onClick = [this] { removeSelected(); };
        editButton.onClick = [this] { editSelected(); };
        closeButton.onClick = [this] { if (onClose != nullptr) onClose(); };

        statusLabel.setFont (brand::uiRegular (12.0f));
        statusLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        statusLabel.setJustificationType (juce::Justification::centredLeft);
        statusLabel.setInterceptsMouseClicks (false, false);

        paramsHint.setFont (brand::uiRegular (12.0f));
        paramsHint.setColour (juce::Label::textColourId, brand::textTertiary);
        paramsHint.setJustificationType (juce::Justification::centredTop);
        paramsHint.setInterceptsMouseClicks (false, false);
        paramContent.addAndMakeVisible (paramsHint);

        paramViewport.setViewedComponent (&paramContent, false);
        paramViewport.setScrollBarsShown (true, false);

        addAndMakeVisible (chainList);
        addAndMakeVisible (builtinBox);
        addAndMakeVisible (addBuiltinButton);
        addAndMakeVisible (removeButton);
        addAndMakeVisible (editButton);
        addAndMakeVisible (closeButton);
        addAndMakeVisible (statusLabel);
        addAndMakeVisible (paramViewport);

        session.addChangeListener (this);

        refresh();
    }

    FxPanel::~FxPanel()
    {
        session.removeChangeListener (this);
    }

    void FxPanel::setTrack (int newTrackIndex)
    {
        if (trackIndex == newTrackIndex)
            return;

        trackIndex = newTrackIndex;
        selectedRow = -1;
        clearParameterRows();
    }

    void FxPanel::changeListenerCallback (juce::ChangeBroadcaster*)
    {
        if (updating || ! isVisible())
            return;

        refresh();
    }

    //==============================================================================
    const FxPanel::ChainEntry* FxPanel::selectedEntry() const
    {
        if (selectedRow < 0 || selectedRow >= (int) entries.size())
            return nullptr;

        return &entries[(size_t) selectedRow];
    }

    bool FxPanel::selectedIsBuiltin() const
    {
        const auto* entry = selectedEntry();
        return entry != nullptr && entry->builtin;
    }

    bool FxPanel::selectedIsExternal() const
    {
        const auto* entry = selectedEntry();
        return entry != nullptr && ! entry->builtin;
    }

    int FxPanel::getNumRows()
    {
        return (int) entries.size();
    }

    void FxPanel::paintListBoxItem (int row, juce::Graphics& g, int width, int height,
                                    bool rowIsSelected)
    {
        if (row < 0 || row >= (int) entries.size())
            return;

        const auto& entry = entries[(size_t) row];

        g.fillAll (rowIsSelected ? brand::accentMuted : brand::bgTertiary);
        g.setColour (rowIsSelected ? brand::textPrimary
                                   : (entry.builtin ? brand::textSecondary : brand::textPrimary));
        g.setFont (brand::uiRegular (12.0f));
        g.drawText (entry.label, 8, 0, juce::jmax (0, width - 12), height,
                    juce::Justification::centredLeft, true);
    }

    void FxPanel::selectedRowsChanged (int lastRowSelected)
    {
        if (updating)
            return;

        selectedRow = lastRowSelected;
        refresh();
    }

    //==============================================================================
    void FxPanel::rebuildChain()
    {
        entries.clear();

        if (session.getEdit() == nullptr || trackIndex < 0
            || trackIndex >= session.getNumAudioTracks())
            return;

        for (auto& builtin : session.getTrackBuiltinPlugins (trackIndex))
        {
            const auto* type = rrs::builtin::find (builtin.typeId);
            const auto label = type != nullptr ? type->displayName : builtin.typeId;
            entries.push_back ({ true, builtin.pluginIndex, builtin.typeId, label });
        }

        const auto identities = session.getTrackPlugins (trackIndex);

        for (int i = 0; i < (int) identities.size(); ++i)
        {
            const auto& identity = identities[(size_t) i];
            juce::String label = identity.vendor.isNotEmpty()
                                     ? identity.vendor + " / " + identity.name
                                     : identity.name;
            entries.push_back ({ false, i, {}, label });
        }
    }

    void FxPanel::clearParameterRows()
    {
        for (auto& row : paramRows)
        {
            if (row != nullptr)
                paramContent.removeChildComponent (row.get());

            row.reset();
        }

        paramRows.clear();
        paramTrackIndex = -1;
        paramBuiltinIndex = -1;
        paramTypeId.clear();
    }

    void FxPanel::rebuildParameters()
    {
        clearParameterRows();

        const auto* entry = selectedEntry();

        if (entry == nullptr || ! entry->builtin)
            return;

        paramTrackIndex = trackIndex;
        paramBuiltinIndex = entry->index;
        paramTypeId = entry->typeId;

        const auto parameters = session.getBuiltinPluginParameters (trackIndex, entry->index);

        if (parameters.empty())
        {
            paramsHint.setText ("No adjustable parameters.", juce::dontSendNotification);
            paramsHint.setVisible (true);
            setStatus ("", false);
            return;
        }

        paramsHint.setVisible (false);

        for (auto& info : parameters)
        {
            const auto guidance = fxguide::resolve (entry->typeId, info.paramID, info.name);
            auto row = std::make_unique<ParamRow> (info, guidance);

            const auto paramId = info.paramID.isNotEmpty() ? info.paramID : info.name;

            row->onGestureStart = [this] { beginParameterGesture(); };
            row->onGestureEnd = [this] { endParameterGesture(); };
            row->onLiveValue = [this, paramId] (float raw) { applyParameterLive (paramId, raw); };
            row->onCommitValue = [this, paramId] (float raw) { applyParameterCommit (paramId, raw); };

            paramContent.addAndMakeVisible (*row);
            paramRows.push_back (std::move (row));
        }

        setStatus ("", false);
    }

    void FxPanel::updateParameterValues()
    {
        if (paramRows.empty())
            return;

        const auto parameters = session.getBuiltinPluginParameters (trackIndex, paramBuiltinIndex);

        for (size_t i = 0; i < paramRows.size() && i < parameters.size(); ++i)
        {
            if (paramRows[i] == nullptr)
                continue;

            // Match by paramID where possible (the catalogue order is stable too).
            const auto& wanted = paramRows[i]->getParamID();

            for (auto& fresh : parameters)
                if (fresh.paramID.equalsIgnoreCase (wanted))
                {
                    paramRows[i]->setRawValue (fresh.currentValue);
                    break;
                }
        }
    }

    void FxPanel::updateControls()
    {
        const bool hasTrack = session.getEdit() != nullptr && trackIndex >= 0
                              && trackIndex < session.getNumAudioTracks();

        chainList.setEnabled (hasTrack);
        builtinBox.setEnabled (hasTrack);
        addBuiltinButton.setEnabled (hasTrack && builtinBox.getNumItems() > 0);
        removeButton.setEnabled (hasTrack && selectedEntry() != nullptr);
        editButton.setEnabled (hasTrack && selectedIsExternal());
    }

    void FxPanel::setStatus (const juce::String& text, bool isError)
    {
        statusText = text;
        statusIsError = isError;
        statusLabel.setText (text, juce::dontSendNotification);
        statusLabel.setColour (juce::Label::textColourId,
                               isError ? brand::errorText : brand::textSecondary);
    }

    //==============================================================================
    void FxPanel::refresh()
    {
        if (updating)
            return;

        const juce::ScopedValueSetter<bool> guard (updating, true);

        const bool hasTrack = session.getEdit() != nullptr && trackIndex >= 0
                              && trackIndex < session.getNumAudioTracks();

        if (! hasTrack)
        {
            titleText = "FX";
            entries.clear();
            selectedRow = -1;
            chainList.updateContent();
            chainList.repaint();
            clearParameterRows();
            chainCaption = "Chain";
            paramsCaption = "Parameters";
            paramsHint.setText (session.getEdit() == nullptr ? "No open session."
                                                             : "No track selected.",
                                juce::dontSendNotification);
            paramsHint.setVisible (true);
            setStatus ("", false);
            updateControls();
            resized();
            repaint();
            return;
        }

        titleText = "FX - " + session.getTrackName (trackIndex);

        // Preserve the selection across rebuilds by identity (kind + index + type).
        bool hadSelection = false;
        bool oldBuiltin = false;
        int oldIndex = -1;
        juce::String oldTypeId;

        if (const auto* old = selectedEntry())
        {
            hadSelection = true;
            oldBuiltin = old->builtin;
            oldIndex = old->index;
            oldTypeId = old->typeId;
        }

        rebuildChain();

        selectedRow = -1;

        if (hadSelection)
        {
            for (int i = 0; i < (int) entries.size(); ++i)
            {
                const auto& entry = entries[(size_t) i];

                if (entry.builtin == oldBuiltin && entry.index == oldIndex
                    && (entry.builtin ? entry.typeId == oldTypeId : true))
                {
                    selectedRow = i;
                    break;
                }
            }
        }

        if (selectedRow < 0 && ! entries.empty())
            selectedRow = 0;

        chainList.updateContent();

        if (selectedRow >= 0)
            chainList.selectRow (selectedRow, true, true);
        else
            chainList.deselectAllRows();

        chainCaption = "Chain (" + juce::String ((int) entries.size()) + ")";

        const auto* selected = selectedEntry();
        paramsCaption = selected != nullptr ? "Parameters - " + selected->label : "Parameters";

        if (selected != nullptr && selected->builtin)
        {
            if (paramTrackIndex != trackIndex || paramBuiltinIndex != selected->index
                || paramTypeId != selected->typeId)
                rebuildParameters();
            else
                updateParameterValues();
        }
        else
        {
            clearParameterRows();
            paramsHint.setText (selected != nullptr
                                    ? "External plugin: use Edit to open its own window."
                                    : "No effects on this track. Add a built-in effect below.",
                                juce::dontSendNotification);
            paramsHint.setVisible (true);
            setStatus ("", false);
        }

        updateControls();
        resized();
        repaint();
    }

    //==============================================================================
    void FxPanel::applyParameterLive (const juce::String& paramId, float raw)
    {
        if (! selectedIsBuiltin())
            return;

        juce::String error;

        if (! session.setBuiltinPluginParameter (trackIndex, paramBuiltinIndex, paramId, raw,
                                                 error, true))
        {
            setStatus (error, true);

            if (onNotice != nullptr)
                onNotice (error, true);
        }
    }

    void FxPanel::applyParameterCommit (const juce::String& paramId, float raw)
    {
        if (! selectedIsBuiltin())
            return;

        juce::String error;

        if (! session.setBuiltinPluginParameter (trackIndex, paramBuiltinIndex, paramId, raw,
                                                 error, false))
        {
            setStatus (error, true);

            if (onNotice != nullptr)
                onNotice (error, true);
        }
        else
        {
            setStatus ("", false);
        }
    }

    void FxPanel::beginParameterGesture()
    {
        session.beginBuiltinParameterGesture();
    }

    void FxPanel::endParameterGesture()
    {
        session.endBuiltinParameterGesture();
    }

    //==============================================================================
    void FxPanel::addBuiltin()
    {
        if (session.getEdit() == nullptr || trackIndex < 0
            || trackIndex >= session.getNumAudioTracks())
            return;

        const auto& types = rrs::builtin::effects();
        const auto row = builtinBox.getSelectedId() - 1;

        if (row < 0 || row >= (int) types.size())
            return;

        const auto& type = types[(size_t) row];
        juce::String error;

        if (! session.insertBuiltinPlugin (trackIndex, type.typeId, error))
        {
            setStatus (error, true);

            if (onNotice != nullptr)
                onNotice (error, true);
            return;
        }

        // Select the newly inserted built-in (the last one in the track's list).
        int newIndex = -1;

        for (auto& builtin : session.getTrackBuiltinPlugins (trackIndex))
            if (builtin.typeId == type.typeId)
                newIndex = builtin.pluginIndex;

        refresh();

        for (int i = 0; i < (int) entries.size(); ++i)
            if (entries[(size_t) i].builtin && entries[(size_t) i].index == newIndex
                && entries[(size_t) i].typeId == type.typeId)
            {
                selectedRow = i;
                break;
            }

        if (selectedRow >= 0)
        {
            chainList.selectRow (selectedRow, true, true);
            refresh();
        }

        setStatus ("Added " + type.displayName + ".", false);
    }

    void FxPanel::removeSelected()
    {
        const auto* entry = selectedEntry();

        if (entry == nullptr)
            return;

        const auto removedBuiltin = entry->builtin;
        const auto removedIndex = entry->index;

        juce::String error;

        if (removedBuiltin)
        {
            if (! session.removeBuiltinPlugin (trackIndex, removedIndex, error))
            {
                setStatus (error, true);

                if (onNotice != nullptr)
                    onNotice (error, true);
                return;
            }
        }
        else
        {
            if (! session.removePlugin (trackIndex, removedIndex))
            {
                const auto message = session.getLastError();
                setStatus (message, true);

                if (onNotice != nullptr)
                    onNotice (message, true);
                return;
            }
        }

        // Force a re-read of the chain; the removed entry can no longer be kept.
        selectedRow = -1;
        clearParameterRows();
        refresh();
        setStatus ("Removed.", false);
    }

    void FxPanel::editSelected()
    {
        const auto* entry = selectedEntry();

        if (entry == nullptr || entry->builtin)
            return;

        if (! session.showPluginEditor (trackIndex, entry->index))
            setStatus ("Could not open the plugin editor.", true);
    }

    //==============================================================================
    void FxPanel::paint (juce::Graphics& g)
    {
        g.fillAll (brand::bgPanel);
        g.setColour (brand::border);
        g.drawRect (getLocalBounds(), 1);

        auto titleArea = getLocalBounds().removeFromTop (34).reduced (14, 0);
        g.setColour (brand::textPrimary);
        g.setFont (brand::uiSemiBold (16.0f));
        g.drawText (titleText, titleArea, juce::Justification::centredLeft, true);

        g.setColour (brand::textSecondary);
        g.setFont (brand::uiRegular (11.0f));
        g.drawText (chainCaption, chainCaptionBounds, juce::Justification::centredLeft, true);
        g.drawText (paramsCaption, paramsCaptionBounds, juce::Justification::centredLeft, true);

    }

    void FxPanel::resized()
    {
        auto area = getLocalBounds().reduced (14);
        area.removeFromTop (34); // painted title

        auto bottom = area.removeFromBottom (84);
        area.removeFromBottom (8);

        auto addRow = bottom.removeFromTop (28);
        builtinBox.setBounds (addRow.removeFromLeft (juce::jmin (240, addRow.getWidth() / 2)));
        addRow.removeFromLeft (8);
        addRow.removeFromLeft (juce::jmax (0, addRow.getWidth() - 110));
        addBuiltinButton.setBounds (addRow);

        bottom.removeFromTop (6);

        auto actionRow = bottom.removeFromTop (28);
        removeButton.setBounds (actionRow.removeFromLeft (92));
        actionRow.removeFromLeft (8);
        editButton.setBounds (actionRow.removeFromLeft (72));
        closeButton.setBounds (actionRow.removeFromRight (84));

        bottom.removeFromTop (6);
        statusLabel.setBounds (bottom);

        auto captions = area.removeFromTop (18);
        auto main = area;
        auto left = main.removeFromLeft (220);
        main.removeFromLeft (10);
        chainCaptionBounds = captions.removeFromLeft (220);
        captions.removeFromLeft (10);
        paramsCaptionBounds = captions;

        chainList.setBounds (left);
        paramViewport.setBounds (main);

        const int contentWidth = juce::jmax (120, paramViewport.getMaximumVisibleWidth());
        const int contentHeight = paramRows.empty()
                                      ? juce::jmax (40, paramViewport.getHeight() - 2)
                                      : (int) paramRows.size() * ParamRow::rowHeight;
        paramContent.setSize (contentWidth, contentHeight);
        paramsHint.setBounds (0, 8, contentWidth, juce::jmin (60, contentHeight));

        for (int i = 0; i < (int) paramRows.size(); ++i)
            if (paramRows[(size_t) i] != nullptr)
                paramRows[(size_t) i]->setBounds (0, i * ParamRow::rowHeight, contentWidth,
                                                  ParamRow::rowHeight);
    }
}
