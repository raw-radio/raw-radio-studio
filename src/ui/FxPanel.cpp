// raw-radio-studio — unified FX window (see FxPanel.h).

#include "FxPanel.h"

#include "BrandColours.h"
#include "BrandFonts.h"
#include "studio/BuiltinEffects.h"
#include "ui/EffectGuidance.h"
#include "ui/OverlayWindowGeometry.h"
#include "ui/PluginTransferDialogs.h"
#include "ui/PluginTransferUiModel.h"
#include "ui/UiText.h"

#include <algorithm>
#include <cmath>

namespace rrs
{
    namespace te = tracktion;

    namespace
    {
        constexpr int openInWindowWidth = 124;
        constexpr int editorButtonGap = 8;

        juce::String undoShortcutKey()
        {
           #if JUCE_MAC
            return "Cmd+Z";
           #else
            return "Ctrl+Z";
           #endif
        }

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

            // Owner bug (0.1.3): the slider has to start at the LIVE plugin value
            // (currentValue), never at Slider's own zero/default — otherwise opening
            // the plugin shows defaults until the first drag triggers a refresh.
            paramKey = info.paramID.isNotEmpty() ? info.paramID : info.name;
            setRawValue (info.currentValue);

            const auto tip = buildTooltip();
            baseTooltip = tip;
            setTooltip (tip);
            slider.setTooltip (tip);
            setWantsKeyboardFocus (false);

            resetButton.setTooltip (tip + tr (TextKey::Fx_ResetToSuffix)
                                        + guidance.format (neutralRaw));
            resetButton.setWantsKeyboardFocus (false);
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

        /** Stable lookup key: paramID, or the displayed name when the plugin leaves
            its paramID empty (same fallback the commit callbacks use). */
        const juce::String& getParamKey() const noexcept { return paramKey; }

        bool matchesKey (const Session::BuiltinParameterInfo& parameter) const noexcept
        {
            const auto key = parameter.paramID.isNotEmpty() ? parameter.paramID
                                                            : parameter.name;
            return key.equalsIgnoreCase (paramKey);
        }

        /** Updates the slider without firing the change callback (refresh). */
        void setRawValue (float raw)
        {
            info.currentValue = raw;
            const juce::ScopedValueSetter<bool> guard (updating, true);
            slider.setValue ((double) guidance.toDisplay (raw), juce::dontSendNotification);
        }

        float getRawValue() const noexcept
        {
            return rawFromGuidance (guidance, (float) slider.getValue(),
                                    info.minValue, info.maxValue);
        }

        float getDefaultRaw() const noexcept { return neutralRaw; }
        bool isDragging() const noexcept { return dragging; }

        /** True when the slider still shows the live value (within display
            round-trip tolerance). */
        bool showsRawValue (float raw) const noexcept
        {
            const auto range = juce::jmax (1.0e-4f, info.maxValue - info.minValue);
            return std::abs (getRawValue() - raw) <= 1.0e-4f * range;
        }

        std::function<void (float raw)> onLiveValue;
        std::function<void (float raw)> onCommitValue;
        std::function<void()> onGestureStart;
        std::function<void()> onGestureEnd;

        // P2-2d: AUTO/WR badge (UX_AUTOMATION §4.7.1/§4.7.2). The row height stays
        // 54 px; the badge sits under the label in the 150 px label column.
        std::function<void()> onAutoClick;

        void setAutomationState (bool hasBadgeToUse, bool armedToUse, bool writingToUse,
                                 bool busyToUse, bool masterNoWriteToUse)
        {
            if (hasBadge == hasBadgeToUse && armed == armedToUse && writing == writingToUse
                && badgeBusy == busyToUse && masterNoWrite == masterNoWriteToUse)
                return;

            hasBadge = hasBadgeToUse;
            armed = armedToUse;
            writing = writingToUse;
            badgeBusy = busyToUse;
            masterNoWrite = masterNoWriteToUse;

            // P2-2d m7: the slider tooltip carries the master-plugin note too.
            const auto tip = masterNoWrite
                                 ? baseTooltip + "\n" + tr (TextKey::Auto_MasterPluginNoWrite)
                                 : baseTooltip;
            slider.setTooltip (tip);
            repaint();
        }

        bool hasAutomationBadge() const noexcept { return hasBadge; }
        bool isAutomationArmed() const noexcept { return armed; }
        bool isAutomationWriting() const noexcept { return writing; }
        bool isMasterNoWrite() const noexcept { return masterNoWrite; }

        juce::Rectangle<int> autoBadgeRect() const
        {
            if (! hasBadge)
                return {};

            const auto text = tr (writing ? TextKey::Auto_BadgeWrite : TextKey::Auto_Badge);
            const int width = juce::jlimit (
                24, 34,
                juce::GlyphArrangement::getStringWidthInt (brand::uiSemiBold (8.0f), text) + 8);
            return { labelBounds.getX(), 28, width, 14 };
        }

        juce::String getTooltip() override
        {
            if (hasBadge && autoBadgeRect().contains (getMouseXYRelative()))
                return tr (writing ? TextKey::Auto_FxRowWriteTip : TextKey::Auto_FxRowAutoTip);

            if (masterNoWrite)
                return baseTooltip + "\n" + tr (TextKey::Auto_MasterPluginNoWrite);

            return baseTooltip;
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (hasBadge && ! badgeBusy && autoBadgeRect().contains (e.getPosition())
                && onAutoClick != nullptr)
                onAutoClick();
        }

        void mouseMove (const juce::MouseEvent& e) override
        {
            const bool hover = hasBadge && ! badgeBusy && autoBadgeRect().contains (e.getPosition());

            if (hover != badgeHover)
            {
                badgeHover = hover;
                repaint();
            }
        }

        void mouseExit (const juce::MouseEvent&) override
        {
            if (badgeHover)
            {
                badgeHover = false;
                repaint();
            }
        }

        void paint (juce::Graphics& g) override
        {
            g.setColour (brand::textPrimary);
            g.setFont (brand::uiRegular (12.0f));
            g.drawText (displayLabel, labelBounds, juce::Justification::centredLeft, true);

            if (hasBadge)
            {
                const auto badgeRect = autoBadgeRect().toFloat().reduced (0.5f);
                const auto text = tr (writing ? TextKey::Auto_BadgeWrite : TextKey::Auto_Badge);

                if (writing)
                {
                    g.setColour (brand::record.withAlpha (0.22f));
                    g.fillRoundedRectangle (badgeRect, 3.0f);
                    g.setColour (badgeHover && ! badgeBusy ? brand::borderHover : brand::record);
                    g.drawRoundedRectangle (badgeRect, 3.0f, 1.0f);
                }
                else if (armed)
                {
                    g.setColour (brand::accentMuted);
                    g.fillRoundedRectangle (badgeRect, 3.0f);
                    g.setColour (badgeBusy ? brand::border
                                           : (badgeHover ? brand::borderHover : brand::accent));
                    g.drawRoundedRectangle (badgeRect, 3.0f, 1.0f);
                }
                else
                {
                    g.setColour (brand::bgPanel);
                    g.fillRoundedRectangle (badgeRect, 3.0f);
                    g.setColour (badgeBusy ? brand::border
                                           : (badgeHover ? brand::borderHover : brand::border));
                    g.drawRoundedRectangle (badgeRect, 3.0f, 1.0f);
                }

                g.setColour (badgeBusy ? brand::textDisabled
                                       : (writing ? brand::record
                                                  : (armed ? brand::accent : brand::textSecondary)));
                g.setFont (brand::uiSemiBold (8.0f));
                g.drawText (text, autoBadgeRect(), juce::Justification::centred, true);
            }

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
            auto leftColumn = area.removeFromLeft (150);
            labelBounds = leftColumn.withTrimmedTop (4).withTrimmedBottom (30);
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
                tip << tr (TextKey::Fx_TypicalSuffix) << fxguide::formatTypical (guidance);
            else
                tip << tr (TextKey::Fx_TypicalFullRange);

            tip << tr (TextKey::Fx_DefaultSuffix) << guidance.format (neutralRaw);
            tip << tr (TextKey::Fx_RangeSuffix)
                << fxguide::formatRange (guidance, info.minValue, info.maxValue);
            return tip;
        }

        Session::BuiltinParameterInfo info;
        fxguide::ParamGuidance guidance;
        juce::String paramKey;
        juce::String displayLabel;
        juce::String baseTooltip;
        float displayMin = 0.0f;
        float displayMax = 1.0f;
        float neutralRaw = 0.0f;
        bool updating = false;
        bool dragging = false;
        bool hasBadge = false;
        bool armed = false;
        bool writing = false;
        bool badgeBusy = false;
        bool badgeHover = false;
        bool masterNoWrite = false;

        juce::Rectangle<int> labelBounds;
        juce::Rectangle<int> barBounds;

        GuidanceSlider slider;
        BrandButton resetButton { tr (TextKey::Common_Reset) };
    };

    //==============================================================================
    /** P2-2d: one normalized plugin parameter row in the external effect's
        `Automation` view (UX_AUTOMATION §4.7.3): 28 px, [AUTO/WR] + label 150 +
        normalized 0..1 slider + 88 px readout. Values are normalized; the readout is
        the cached `Session::formatPluginParameterValue` text (filled off paint). */
    class ExternalParamRow final : public juce::Component,
                                   public juce::SettableTooltipClient
    {
    public:
        static constexpr int rowHeight = 28;

        ExternalParamRow (Session::PluginParameterInfo infoToUse,
                          pluginparam::Target targetToUse)
            : info (std::move (infoToUse)), target (std::move (targetToUse))
        {
            displayLabel = info.name.isNotEmpty() ? info.name : info.paramID;

            slider.setSliderStyle (juce::Slider::LinearHorizontal);
            slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            slider.setRange (0.0, 1.0, 0.0);
            slider.setColour (juce::Slider::thumbColourId, brand::accent);
            slider.setColour (juce::Slider::trackColourId, brand::accent);
            slider.setColour (juce::Slider::backgroundColourId, brand::meterTrough);
            slider.setTooltip (info.paramID);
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

                const auto value = (float) slider.getValue();

                if (dragging)
                {
                    if (onLiveValue != nullptr)
                        onLiveValue (value);
                }
                else if (onCommitValue != nullptr)
                {
                    onCommitValue (value);
                }
            };

            setWantsKeyboardFocus (false);
            slider.setWantsKeyboardFocus (false);
            addAndMakeVisible (slider);
        }

        const juce::String& getParamId() const noexcept { return info.paramID; }
        const juce::String& getDisplayLabel() const noexcept { return displayLabel; }
        const pluginparam::Target& getTarget() const noexcept { return target; }
        bool isDragging() const noexcept { return dragging; }

        void setDisplayedValue (float normalised)
        {
            const juce::ScopedValueSetter<bool> guard (updating, true);
            slider.setValue ((double) juce::jlimit (0.0f, 1.0f, normalised),
                             juce::dontSendNotification);
        }

        float getDisplayedValue() const noexcept
        {
            return (float) slider.getValue();
        }

        void setDefaultNormalised (float value)
        {
            defaultNormalised = juce::jlimit (0.0f, 1.0f, value);
            slider.setDoubleClickReturnValue (true, (double) defaultNormalised);
        }

        void setReadout (const juce::String& text)
        {
            if (readout == text)
                return;

            readout = text;
            repaint (readoutBounds);
        }

        /** P2-2d m8: live-drag readout formatting cache (quantised 1e-4). Returns
            true when the row should format a new readout string. */
        bool prepareLiveReadout (float normalised)
        {
            const int quantised = (int) std::lround ((double) normalised * 10000.0);

            if (quantised == lastLiveReadoutQuantised)
                return false;

            lastLiveReadoutQuantised = quantised;
            return true;
        }

        void resetLiveReadoutCache() noexcept { lastLiveReadoutQuantised = -1; }

        const juce::String& getReadout() const noexcept { return readout; }

        void setAutomationState (bool hasBadgeToUse, bool armedToUse, bool writingToUse,
                                 bool busyToUse, bool masterNoWriteToUse)
        {
            if (hasBadge == hasBadgeToUse && armed == armedToUse && writing == writingToUse
                && badgeBusy == busyToUse && masterNoWrite == masterNoWriteToUse)
                return;

            hasBadge = hasBadgeToUse;
            armed = armedToUse;
            writing = writingToUse;
            badgeBusy = busyToUse;
            masterNoWrite = masterNoWriteToUse;

            // P2-2d m7: slider tooltip carries the master-plugin note too.
            juce::String tip = info.paramID;

            if (masterNoWrite)
                tip << "\n" << tr (TextKey::Auto_MasterPluginNoWrite);

            slider.setTooltip (tip);
            repaint();
        }

        bool hasAutomationBadge() const noexcept { return hasBadge; }
        bool isAutomationArmed() const noexcept { return armed; }
        bool isAutomationWriting() const noexcept { return writing; }

        std::function<void()> onAutoClick;
        std::function<void (float normalised)> onLiveValue;
        std::function<void (float normalised)> onCommitValue;
        std::function<void()> onGestureStart;
        std::function<void()> onGestureEnd;

        juce::Rectangle<int> autoBadgeRect() const
        {
            if (! hasBadge)
                return {};

            const auto text = tr (writing ? TextKey::Auto_BadgeWrite : TextKey::Auto_Badge);
            const int width = juce::jlimit (
                24, 34,
                juce::GlyphArrangement::getStringWidthInt (brand::uiSemiBold (8.0f), text) + 8);
            return { 0, (rowHeight - 14) / 2, width, 14 };
        }

        juce::String getTooltip() override
        {
            if (hasBadge && autoBadgeRect().contains (getMouseXYRelative()))
                return tr (writing ? TextKey::Auto_FxRowWriteTip : TextKey::Auto_FxRowAutoTip);

            juce::String tip = info.paramID;

            if (masterNoWrite)
                tip << "\n" << tr (TextKey::Auto_MasterPluginNoWrite);

            return tip;
        }

        void paint (juce::Graphics& g) override
        {
            if (hasBadge)
            {
                const auto badgeRect = autoBadgeRect().toFloat().reduced (0.5f);
                const auto text = tr (writing ? TextKey::Auto_BadgeWrite : TextKey::Auto_Badge);

                if (writing)
                {
                    g.setColour (brand::record.withAlpha (0.22f));
                    g.fillRoundedRectangle (badgeRect, 3.0f);
                    g.setColour (badgeHover && ! badgeBusy ? brand::borderHover : brand::record);
                    g.drawRoundedRectangle (badgeRect, 3.0f, 1.0f);
                }
                else if (armed)
                {
                    g.setColour (brand::accentMuted);
                    g.fillRoundedRectangle (badgeRect, 3.0f);
                    g.setColour (badgeBusy ? brand::border
                                           : (badgeHover ? brand::borderHover : brand::accent));
                    g.drawRoundedRectangle (badgeRect, 3.0f, 1.0f);
                }
                else
                {
                    g.setColour (brand::bgPanel);
                    g.fillRoundedRectangle (badgeRect, 3.0f);
                    g.setColour (badgeBusy ? brand::border
                                           : (badgeHover ? brand::borderHover : brand::border));
                    g.drawRoundedRectangle (badgeRect, 3.0f, 1.0f);
                }

                g.setColour (badgeBusy ? brand::textDisabled
                                       : (writing ? brand::record
                                                  : (armed ? brand::accent : brand::textSecondary)));
                g.setFont (brand::uiSemiBold (8.0f));
                g.drawText (text, autoBadgeRect(), juce::Justification::centred, true);
            }

            g.setColour (brand::textPrimary);
            g.setFont (brand::uiRegular (12.0f));
            g.drawText (displayLabel, labelBounds, juce::Justification::centredLeft, true);

            g.setColour (brand::textSecondary);
            g.setFont (brand::uiRegular (11.0f));
            g.drawText (readout, readoutBounds, juce::Justification::centredRight, true);
        }

        void resized() override
        {
            auto area = getLocalBounds();
            area.removeFromLeft (34);
            area.removeFromLeft (6);
            labelBounds = area.removeFromLeft (150);
            area.removeFromLeft (4);
            readoutBounds = area.removeFromRight (88);
            area.removeFromRight (8);
            slider.setBounds (area.withSizeKeepingCentre (area.getWidth(), 18));
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (hasBadge && ! badgeBusy && autoBadgeRect().contains (e.getPosition())
                && onAutoClick != nullptr)
                onAutoClick();
        }

        void mouseMove (const juce::MouseEvent& e) override
        {
            const bool hover = hasBadge && ! badgeBusy && autoBadgeRect().contains (e.getPosition());

            if (hover != badgeHover)
            {
                badgeHover = hover;
                repaint();
            }
        }

        void mouseExit (const juce::MouseEvent&) override
        {
            if (badgeHover)
            {
                badgeHover = false;
                repaint();
            }
        }

    private:
        Session::PluginParameterInfo info;
        pluginparam::Target target;
        juce::String displayLabel;
        juce::String readout;
        float defaultNormalised = 0.0f;
        bool updating = false;
        bool dragging = false;
        bool hasBadge = false;
        bool armed = false;
        bool writing = false;
        bool badgeBusy = false;
        bool badgeHover = false;
        bool masterNoWrite = false;
        int lastLiveReadoutQuantised = -1;
        juce::Rectangle<int> labelBounds;
        juce::Rectangle<int> readoutBounds;
        GuidanceSlider slider;
    };

    //==============================================================================
    // Picklist combo with disabled items (MIDI clips)
    void FxClipComboBox::clearItems()
    {
        clear (juce::dontSendNotification);
        enabledById.clear();
    }

    int FxClipComboBox::addClipItem (const juce::String& text, bool enabled)
    {
        const int id = getNumItems() + 1;
        enabledById.add (enabled);
        addItem (text, id);
        return id;
    }

    bool FxClipComboBox::isItemEnabled (int itemId) const
    {
        return juce::isPositiveAndBelow (itemId - 1, enabledById.size())
               && enabledById[itemId - 1];
    }

    void FxClipComboBox::showPopup()
    {
        juce::PopupMenu menu;

        for (int i = 0; i < getNumItems(); ++i)
            menu.addItem (i + 1, getItemText (i), isItemEnabled (i + 1), false);

        juce::Component::SafePointer<FxClipComboBox> safe (this);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                            [safe] (int result)
                            {
                                if (auto* self = safe.getComponent())
                                    if (result > 0 && self->isItemEnabled (result))
                                        self->setSelectedId (result, juce::sendNotificationSync);
                            });
    }

    void FxEditorHostComponent::setEditorFrame (juce::Rectangle<int> frame)
    {
        if (editorFrame == frame)
            return;

        editorFrame = frame;
        repaint();
    }

    void FxEditorHostComponent::paint (juce::Graphics& g)
    {
        g.fillAll (brand::bgWindow);

        if (! editorFrame.isEmpty())
        {
            g.setColour (brand::border);
            g.drawRect (editorFrame.expanded (1), 1);
        }
    }

    //==============================================================================
    /** The embedded modal plugin picker (docs/UX_FX_WINDOW.md §3.5). It sits over
        the whole FX window as a scrim + centred card. */
    class FxPluginPicker final : public juce::Component,
                                 private juce::ListBoxModel,
                                 private juce::Timer
    {
    public:
        FxPluginPicker (PluginHost& hostToUse,
                        std::function<juce::String (const juce::PluginDescription&)> insertFn,
                        std::function<void()> cancelFn)
            : host (hostToUse), onInsert (std::move (insertFn)), onCancel (std::move (cancelFn))
        {
            setVisible (false);

            search.setFont (brand::uiRegular (14.0f));
            search.setTextToShowWhenEmpty (tr (TextKey::Fx_SearchPlugins), brand::textTertiary);
            search.setColour (juce::TextEditor::backgroundColourId, brand::bgTertiary);
            search.setColour (juce::TextEditor::outlineColourId, brand::border);
            search.setColour (juce::TextEditor::focusedOutlineColourId, brand::borderFocus);
            search.setColour (juce::TextEditor::textColourId, brand::textPrimary);
            search.onTextChange = [this] { refreshKnown(); };
            search.onReturnKey = [this] { tryInsertSelected(); };
            search.onEscapeKey = [this] { cancel(); };

            knownList.setRowHeight (24);
            knownList.setColour (juce::ListBox::backgroundColourId, brand::bgTertiary);
            knownList.setColour (juce::ListBox::outlineColourId, brand::border);
            knownList.setOutlineThickness (1);
            knownList.setColour (juce::ListBox::textColourId, brand::textPrimary);

            scanButton.setTooltip (tr (TextKey::Fx_ScanFoldersTip));
            insertButton.setTooltip (tr (TextKey::Fx_InsertPluginTip));
            cancelButton.setTooltip (tr (TextKey::Fx_PickerCancelTip));
            for (auto* b : { &scanButton, &insertButton, &cancelButton })
                b->setWantsKeyboardFocus (false);

            scanButton.onClick = [this] { startScan(); };
            insertButton.onClick = [this] { tryInsertSelected(); };
            cancelButton.onClick = [this] { cancel(); };

            addAndMakeVisible (search);
            addAndMakeVisible (knownList);
            addAndMakeVisible (scanButton);
            addAndMakeVisible (insertButton);
            addAndMakeVisible (cancelButton);
        }

        ~FxPluginPicker() override
        {
            stopTimer();
        }

        void open (const juce::String& titleText)
        {
            title = titleText;
            errorText.clear();
            search.clear();
            knownList.deselectAllRows();
            refreshKnown();
            lastKnownCount = host.getNumKnownPlugins();
            scanning = host.isScanning();
            updateButtons();
            setVisible (true);
            startTimerHz (5);
            search.grabKeyboardFocus();
            repaint();
        }

        void close()
        {
            stopTimer();
            scanning = false;
            setVisible (false);
        }

        void cancel()
        {
            if (onCancel != nullptr)
                onCancel();
        }

        void tryInsertSelected()
        {
            if (scanning)
                return;

            const int row = knownList.getSelectedRow();

            if (row < 0 || row >= known.size())
                return;

            if (onInsert == nullptr)
                return;

            errorText = onInsert (known.getReference (row));

            if (errorText.isNotEmpty())
                repaint();
        }

        bool handleKey (const juce::KeyPress& key)
        {
            const auto code = key.getKeyCode();

            if (code == juce::KeyPress::escapeKey)
            {
                cancel();
                return true;
            }

            if (code == juce::KeyPress::returnKey)
            {
                tryInsertSelected();
                return true;
            }

            return false;
        }

        bool keyPressed (const juce::KeyPress& key) override
        {
            return handleKey (key);
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (! cardBounds.contains (e.getPosition()))
                cancel();
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (brand::bgWindow.withAlpha (0.60f));

            const auto card = cardBounds.toFloat();
            g.setColour (brand::bgPanel);
            g.fillRoundedRectangle (card, 6.0f);
            g.setColour (brand::border);
            g.drawRoundedRectangle (card.reduced (0.5f), 6.0f, 1.0f);

            g.setColour (brand::textPrimary);
            g.setFont (brand::uiSemiBold (16.0f));
            g.drawText (title, titleBounds, juce::Justification::centredLeft, true);

            const auto hint = [this]() -> juce::String
            {
                if (errorText.isNotEmpty())
                    return errorText;

                if (scanning)
                    return fxwin::scanningText (host.getNumKnownPlugins());

                if (known.isEmpty())
                    return fxwin::pickerEmptyText();

                return fxwin::pickerHint();
            }();

            g.setColour (errorText.isNotEmpty() ? brand::errorText : brand::textTertiary);
            g.setFont (brand::uiRegular (11.0f));
            g.drawText (hint, hintBounds, juce::Justification::centredLeft, true);
        }

        void resized() override
        {
            const int w = juce::jmax (200, juce::jmin (520, getWidth() - 24));
            const int h = juce::jmax (160, juce::jmin (420, getHeight() - 24));
            cardBounds = juce::Rectangle<int> (w, h).withCentre (getLocalBounds().getCentre());

            auto inner = cardBounds.reduced (16);
            titleBounds = inner.removeFromTop (28);
            inner.removeFromTop (6);

            auto searchRow = inner.removeFromTop (28);
            scanButton.setBounds (searchRow.removeFromRight (90).withSizeKeepingCentre (90, 28));
            searchRow.removeFromRight (8);
            search.setBounds (searchRow);

            inner.removeFromTop (8);

            auto buttonRow = inner.removeFromBottom (28);
            cancelButton.setBounds (buttonRow.removeFromRight (84).withSizeKeepingCentre (84, 28));
            buttonRow.removeFromRight (8);
            insertButton.setBounds (buttonRow.removeFromRight (92).withSizeKeepingCentre (92, 28));
            inner.removeFromBottom (6);

            hintBounds = inner.removeFromBottom (18);
            inner.removeFromBottom (4);

            knownList.setBounds (inner);
        }

    private:
        int getNumRows() override                    { return known.size(); }

        void paintListBoxItem (int row, juce::Graphics& g, int width, int height,
                               bool rowIsSelected) override
        {
            if (row < 0 || row >= known.size())
                return;

            const auto& d = known.getReference (row);
            g.fillAll (rowIsSelected ? brand::accentMuted : brand::bgTertiary);
            g.setColour (rowIsSelected ? brand::textPrimary : brand::textSecondary);
            g.setFont (brand::uiRegular (12.0f));
            g.drawText (fxwin::pickerItemLabel (d.manufacturerName, d.name, d.pluginFormatName),
                        8, 0, juce::jmax (0, width - 12), height,
                        juce::Justification::centredLeft, true);
        }

        void selectedRowsChanged (int) override
        {
            updateButtons();
        }

        void listBoxItemDoubleClicked (int, const juce::MouseEvent&) override
        {
            tryInsertSelected();
        }

        void returnKeyPressed (int) override
        {
            tryInsertSelected();
        }

        juce::Array<juce::PluginDescription> known;
        juce::String title;
        juce::String errorText;

        void refreshKnown()
        {
            known = host.getKnownPlugins (search.getText(), PluginHost::PluginFilter::effectsOnly);
            knownList.updateContent();
            knownList.deselectAllRows();
            updateButtons();
            repaint();
        }

        void updateButtons()
        {
            const bool hasSelection = juce::isPositiveAndBelow (knownList.getSelectedRow(), known.size());
            insertButton.setEnabled (hasSelection && ! scanning);
            scanButton.setEnabled (! scanning);
            scanButton.setButtonText (scanning ? tr (TextKey::Fx_Scanning) : tr (TextKey::Common_Scan));
        }

        void startScan()
        {
            if (host.isScanning())
                return;

            scanning = true;
            errorText.clear();
            updateButtons();
            repaint();

            juce::Component::SafePointer<FxPluginPicker> safe (this);
            host.startScan (false, [safe] (int, juce::String)
                                   {
                                       if (auto* self = safe.getComponent())
                                       {
                                           self->scanning = false;
                                           self->refreshKnown();
                                       }
                                   });
        }

        void timerCallback() override
        {
            if (! isVisible())
                return;

            if (scanning && ! host.isScanning())
            {
                scanning = false;
                refreshKnown();
            }
            else if (host.getNumKnownPlugins() != lastKnownCount)
            {
                lastKnownCount = host.getNumKnownPlugins();
                refreshKnown();
            }
            else
            {
                updateButtons();
                repaint();
            }
        }

        PluginHost& host;
        std::function<juce::String (const juce::PluginDescription&)> onInsert;
        std::function<void()> onCancel;

        juce::TextEditor search;
        juce::ListBox knownList { "fx-picker-known", this };
        BrandButton scanButton { tr (TextKey::Common_Scan), BrandButton::Style::Secondary };
        BrandButton insertButton { tr (TextKey::Common_Insert), BrandButton::Style::Secondary };
        BrandButton cancelButton { tr (TextKey::Common_Cancel), BrandButton::Style::Secondary };

        juce::Rectangle<int> cardBounds;
        juce::Rectangle<int> titleBounds;
        juce::Rectangle<int> hintBounds;
        bool scanning = false;
        int lastKnownCount = 0;
    };

    //==============================================================================
    FxPanel::FxPanel (Session& sessionRef, PluginHost& hostRef)
        : session (sessionRef), pluginHost (hostRef)
    {
        chainList.setRowHeight (fxwin::chainRowHeight);
        chainList.setColour (juce::ListBox::backgroundColourId, brand::bgTertiary);
        chainList.setColour (juce::ListBox::outlineColourId, brand::border);
        chainList.setOutlineThickness (1);
        chainList.setColour (juce::ListBox::textColourId, brand::textPrimary);
        setWantsKeyboardFocus (true);

        for (int i = 0; i < (int) rrs::builtin::effects().size(); ++i)
            builtinBox.addItem (rrs::builtin::effects()[(size_t) i].displayName, i + 1);

        if (builtinBox.getNumItems() > 0)
            builtinBox.setSelectedId (1, juce::dontSendNotification);

        builtinBox.setWantsKeyboardFocus (false);
        clipBox.setWantsKeyboardFocus (false);
        clipBox.onChange = [this] { onClipBoxChanged(); };

        trackChip.setToggleState (true, juce::dontSendNotification);
        trackChip.setClickingTogglesState (false);
        clipChip.setClickingTogglesState (false);
        masterChip.setClickingTogglesState (false);
        trackChip.setOnColours (brand::accentMuted, brand::borderFocus, brand::textPrimary);
        clipChip.setOnColours (brand::accentMuted, brand::borderFocus, brand::textPrimary);
        masterChip.setOnColours (brand::accentMuted, brand::borderFocus, brand::textPrimary);
        trackChip.onClick = [this] { switchSource (fxwin::Source::Track); };
        clipChip.onClick = [this] { switchSource (fxwin::Source::Clip); };
        masterChip.onClick = [this] { switchSource (fxwin::Source::Master); };

        for (auto* b : { &trackChip, &clipChip, &masterChip, &addBuiltinButton, &addPluginButton,
                         &bypassButton, &moveUpButton, &moveDownButton, &removeButton, &closeButton,
                         &copySettingsButton, &pasteSettingsButton, &copyChainButton,
                         &pasteChainButton, &trackTransferButton,
                         &openInWindowButton, &bringToFrontButton, &embedButton, &retryButton })
            b->setWantsKeyboardFocus (false);

        addBuiltinButton.onClick = [this] { addBuiltin(); };
        addPluginButton.onClick = [this] { openPicker(); };
        bypassButton.onClick = [this] { toggleSelectedBypass(); };
        moveUpButton.onClick = [this] { moveSelected (-1); };
        moveDownButton.onClick = [this] { moveSelected (1); };
        removeButton.onClick = [this] { removeSelected(); };
        closeButton.onClick = [this] { if (onClose != nullptr) onClose(); };
        openInWindowButton.onClick = [this] { openInWindowSelected(); };
        bringToFrontButton.onClick = [this] { bringToFrontSelected(); };
        embedButton.onClick = [this] { embedSelected(); };
        retryButton.onClick = [this] { retryEditor(); };
        copySettingsButton.onClick = [this] { copySelectedSettings(); };
        pasteSettingsButton.onClick = [this] { pasteSettingsToCurrentScope(); };
        copyChainButton.onClick = [this] { copyCurrentChain(); };
        pasteChainButton.onClick = [this] { pasteChainToCurrentScope(); };
        trackTransferButton.onClick = [this] { showTrackTransferMenu(); };

        for (auto* b : { &copySettingsButton, &pasteSettingsButton, &copyChainButton,
                         &pasteChainButton, &trackTransferButton })
            b->setLabelFont (brand::uiMedium (12.0f));

        copySettingsButton.setTooltip (tr (TextKey::Fx_CopySettings));
        pasteSettingsButton.setTooltip (tr (TextKey::Fx_PasteSettings));
        copyChainButton.setTooltip (tr (TextKey::Fx_CopyChain));
        pasteChainButton.setTooltip (tr (TextKey::Fx_PasteChain));
        trackTransferButton.setTooltip (tr (TextKey::Fx_TrackTransferMenu));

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

        editorViewport.setViewedComponent (&editorContainer, false);
        editorViewport.setScrollBarsShown (true, true);

        editorBlocker.setInterceptsMouseClicks (true, true);
        editorBlocker.setWantsKeyboardFocus (true);

        addAndMakeVisible (chainList);
        addAndMakeVisible (builtinBox);
        addAndMakeVisible (trackChip);
        addAndMakeVisible (clipChip);
        addAndMakeVisible (masterChip);
        addChildComponent (clipBox);
        addAndMakeVisible (addBuiltinButton);
        addAndMakeVisible (addPluginButton);
        addAndMakeVisible (bypassButton);
        addChildComponent (moveUpButton);
        addChildComponent (moveDownButton);
        addAndMakeVisible (removeButton);
        addAndMakeVisible (closeButton);
        addAndMakeVisible (copySettingsButton);
        addAndMakeVisible (pasteSettingsButton);
        addAndMakeVisible (copyChainButton);
        addAndMakeVisible (pasteChainButton);
        addAndMakeVisible (trackTransferButton);
        addAndMakeVisible (statusLabel);
        addChildComponent (openInWindowButton);
        addChildComponent (bringToFrontButton);
        addChildComponent (embedButton);
        addChildComponent (retryButton);
        addChildComponent (paramViewport);
        addChildComponent (editorViewport);
        addChildComponent (editorBlocker);

        picker = std::make_unique<FxPluginPicker> (
            pluginHost,
            [this] (const juce::PluginDescription& d) -> juce::String
            {
                return insertPluginFromPicker (d);
            },
            [this] { closePicker(); });
        addChildComponent (*picker);

        session.addChangeListener (this);
        startTimerHz (5);

        updateSelectionUi();
    }

    FxPanel::~FxPanel()
    {
        stopTimer();
        session.removeChangeListener (this);
        releaseEditorNow();
        picker.reset();
    }

    //==============================================================================
    void FxPanel::setTrack (int newTrackIndex)
    {
        const bool leavingMaster = source == fxwin::Source::Master;

        if (trackIndex == newTrackIndex && ! leavingMaster)
            return;

        if (picker != nullptr && picker->isVisible())
            closePicker();

        if (leavingMaster)
        {
            source = fxwin::Source::Track;
            setStatus (juce::String(), false);
        }

        trackIndex = newTrackIndex;
        selectedRow = -1;
        forcedSelectionRow = -2;
        clipId.clear();
        clipIndex = -1;
        clipResolved = false;
        releaseEditorNow();
        clearParameterRows();
        clearExternalParameterRows();
        externalViewUserChoice = false;
        externalAutomationView = false;
        externalViewKey = {};
    }

    void FxPanel::openMaster()
    {
        if (picker != nullptr && picker->isVisible())
            closePicker();

        source = fxwin::Source::Master;
        clipId.clear();
        clipIndex = -1;
        clipResolved = false;
        selectedRow = -1;
        forcedSelectionRow = -2;
        releaseEditorNow();
        clearParameterRows();
        clearExternalParameterRows();
        externalViewUserChoice = false;
        externalAutomationView = false;
        externalViewKey = {};
        setStatus (juce::String(), false);
        refresh();
    }

    void FxPanel::resetForOpen()
    {
        source = fxwin::Source::Track;
        clipId.clear();
        clipIndex = -1;
        clipResolved = false;
        selectedRow = -1;
        forcedSelectionRow = -2;
        releaseEditorNow();
        clearParameterRows();
        clearExternalParameterRows();
        externalViewUserChoice = false;
        externalAutomationView = false;
        externalViewKey = {};
        closePicker();
        pickerTarget = {};
        setStatus (juce::String(), false);
    }

    void FxPanel::changeListenerCallback (juce::ChangeBroadcaster*)
    {
        if (updating || locked || ! isVisible())
            return;

        refresh();
    }

    void FxPanel::visibilityChanged()
    {
        if (! isVisible())
        {
            if (picker != nullptr && picker->isVisible())
                closePicker();

            cancelWindowGesture();
            releaseEditorNow();
        }
    }

    void FxPanel::timerCallback()
    {
        if (! isVisible() || locked)
            return;

        if (picker != nullptr && picker->isVisible())
            return;

        if (pollNeedsRefresh())
            refresh();

        refreshAutomationRowStates();
    }

    bool FxPanel::pollNeedsRefresh()
    {
        const bool hasEdit = session.getEdit() != nullptr;
        const bool hasTrack = hasEdit && trackIndex >= 0
                              && trackIndex < session.getNumAudioTracks();
        const bool hasSource = hasEdit
                               && (source == fxwin::Source::Master || hasTrack);

        if (hasSource && sceneModeProvider != nullptr)
        {
            const bool modeNow = sceneModeProvider();
            const int activeNow = modeNow && activeRegionProvider != nullptr
                                      ? activeRegionProvider()
                                      : 0;

            if (! sceneBadgeCache.built || sceneBadgeCache.mode != modeNow
                || sceneBadgeCache.regionId != activeNow || lastSceneModeForChip != modeNow)
                return true;

            if (sceneRestoredProvider != nullptr
                && sceneRestoredProvider() != lastSceneRestoredForChip)
                return true;
        }

        if (source == fxwin::Source::Clip && trackIndex >= 0)
        {
            if (clipId.isNotEmpty())
            {
                const int idx = session.findClipIndexById (trackIndex, clipId);

                if (idx != clipIndex || idx < 0 || ! session.isAudioClip (trackIndex, idx))
                    return true;
            }
            else if (haveAudioClips)
            {
                return true;
            }
        }

        const auto* entry = selectedEntry();

        if (entry != nullptr && ! entry->builtin)
        {
            if (isSelectedWindowOpen() != windowOpenLast)
                return true;

            if (editorHadComponent && embeddedEditor == nullptr)
                return true;
        }
        else if (windowOpenLast)
        {
            return true;
        }

        // Built-in selected: the live parameter values must reach the sliders even
        // when the change did not broadcast a session change message (a live region
        // scene switch applies with persist=false). Compare against the catalogue —
        // an active drag owns its slider and is skipped.
        if (entry != nullptr && entry->builtin && ! paramRows.empty()
            && ! (paramClipScope ? (clipIndex < 0 || paramClipIndex < 0)
                                 : paramBuiltinIndex < 0))
        {
            const auto parameters = paramMasterScope
                                        ? session.getMasterBuiltinPluginParameters (paramBuiltinIndex)
                                        : (paramClipScope
                                               ? session.getClipBuiltinPluginParameters (
                                                     trackIndex, paramClipIndex,
                                                     paramBuiltinIndex)
                                               : session.getBuiltinPluginParameters (
                                                     trackIndex, paramBuiltinIndex));

            if (parameters.size() != paramRows.size())
                return true;

            for (size_t i = 0; i < paramRows.size(); ++i)
            {
                if (paramRows[i] == nullptr || paramRows[i]->isDragging())
                    continue;

                bool found = false;

                for (auto& fresh : parameters)
                    if (paramRows[i]->matchesKey (fresh))
                    {
                        found = true;

                        if (! paramRows[i]->showsRawValue (fresh.currentValue))
                            return true;

                        break;
                    }

                if (! found)
                    return true;
            }
        }

        // P2-2d: external Automation view — the live normalised values and the
        // catalogue must reach the rows even without a change notification.
        if (entry != nullptr && ! entry->builtin && selectedExternalSupportsAutomation())
        {
            if (showingExternalAutomation())
            {
                const auto parameters = source == fxwin::Source::Master
                                            ? session.getMasterPluginAutomatableParameters (
                                                  false, entry->index)
                                            : session.getTrackPluginAutomatableParameters (
                                                  trackIndex, false, entry->index);

                if (parameters.size() != externalParamRows.size())
                    return true;

                for (size_t i = 0; i < externalParamRows.size(); ++i)
                {
                    if (externalParamRows[i] == nullptr
                        || externalParamRows[i]->isDragging())
                        continue;

                    bool found = false;

                    for (const auto& fresh : parameters)
                        if (fresh.paramID == externalParamRows[i]->getParamId())
                        {
                            found = true;

                            if (std::abs (externalParamRows[i]->getDisplayedValue()
                                          - fresh.normalizedValue)
                                > 1.0e-4f)
                                return true;

                            break;
                        }

                    if (! found)
                        return true;
                }
            }
        }

        return false;
    }

    void FxPanel::componentMovedOrResized (juce::Component& component, bool wasMoved,
                                           bool wasResized)
    {
        if (embeddedEditor == nullptr || &component != embeddedEditor.getComponent())
            return;

        if (layingOutEditor || (! wasMoved && ! wasResized))
            return;

        auto* ec = dynamic_cast<te::Plugin::EditorComponent*> (embeddedEditor.getComponent());

        if (ec != nullptr && ec->isEditorResizable() && ec->getBoundsConstrainer() != nullptr)
        {
            // The editor resized itself inside its constrainer: NEVER fight it by
            // re-forcing a size, but re-check that the new bounds still fit the
            // viewport (fit-or-hide): a resizable plugin that grew too large must
            // not draw its native view outside the FX right zone.
            const int viewportWidth = juce::jmax (0, editorViewport.getMaximumVisibleWidth());
            const int viewportHeight = juce::jmax (0, editorViewport.getMaximumVisibleHeight());
            const auto bounds = component.getBounds();
            const bool fits = fxwin::editorBoundsFitViewport (bounds, viewportWidth,
                                                              viewportHeight,
                                                              fxwin::editorInset);

            const juce::ScopedValueSetter<bool> guard (layingOutEditor, true);
            component.setVisible (false);
            editorViewport.setVisible (false);

            editorNativeWidth = bounds.getWidth();
            editorNativeHeight = bounds.getHeight();
            editorHostFits = fits;
            editorContainer.setEditorFrame (fits ? bounds : juce::Rectangle<int>());

            if (fits && ! showingExternalAutomation())
            {
                component.setVisible (true);
                editorViewport.setVisible (true);
            }

            editorContainer.repaint();
            repaint();
            return;
        }

        layoutEditorHost();
    }

    //==============================================================================
    // Chain model helpers
    fxwin::ChainEntry* FxPanel::selectedEntry()
    {
        if (selectedRow < 0 || selectedRow >= (int) entries.size())
            return nullptr;

        return &entries[(size_t) selectedRow];
    }

    const fxwin::ChainEntry* FxPanel::selectedEntry() const
    {
        if (selectedRow < 0 || selectedRow >= (int) entries.size())
            return nullptr;

        return &entries[(size_t) selectedRow];
    }

    bool FxPanel::isSelectedExternal() const
    {
        const auto* entry = selectedEntry();
        return entry != nullptr && ! entry->builtin;
    }

    bool FxPanel::isSelectedBuiltin() const
    {
        const auto* entry = selectedEntry();
        return entry != nullptr && entry->builtin;
    }

    bool FxPanel::selectedIsMissing() const
    {
        const auto* entry = selectedEntry();
        return entry != nullptr && ! entry->builtin && entry->missing;
    }

    bool FxPanel::isClipResolved() const noexcept
    {
        return source == fxwin::Source::Clip && clipResolved && clipIndex >= 0;
    }

    bool FxPanel::isSelectedWindowOpen() const
    {
        const auto* entry = selectedEntry();

        if (entry == nullptr || entry->builtin)
            return false;

        if (source == fxwin::Source::Master)
            return session.isMasterPluginEditorWindowOpen (entry->index);

        if (source == fxwin::Source::Track)
            return session.isTrackPluginEditorWindowOpen (trackIndex, entry->index);

        if (isClipResolved())
            return session.isClipPluginEditorWindowOpen (trackIndex, clipIndex, entry->index);

        return false;
    }

    juce::String FxPanel::selectedClipName() const
    {
        if (! isClipResolved())
            return {};

        Session::ClipInfo info;

        if (session.getClipInfo (trackIndex, clipIndex, info) && info.name.isNotEmpty())
            return info.name;

        return tr (TextKey::Fx_ClipFallback);
    }

    fxwin::EditorKey FxPanel::selectedEditorKey() const
    {
        fxwin::EditorKey key;
        key.source = source;
        key.trackIndex = source == fxwin::Source::Master ? 0 : trackIndex;
        key.clipId = source == fxwin::Source::Clip ? clipId : juce::String();

        if (const auto* entry = selectedEntry())
        {
            key.builtin = entry->builtin;
            key.index = entry->index;
            key.typeId = entry->typeId;
        }

        return key;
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

        const auto badgeFont = brand::uiMedium (10.0f);
        const auto badgeWidth = juce::GlyphArrangement::getStringWidthInt (badgeFont, entry.badge)
                                + 20;
        const auto badgeHeight = 16;
        const auto badgeRect = juce::Rectangle<int> (juce::jmax (0, width - 8 - badgeWidth),
                                                     (height - badgeHeight) / 2, badgeWidth,
                                                     badgeHeight);

        // P1-4: a bypassed plugin is dimmed and carries a small "BYP" chip.
        const auto bypassLabel = tr (TextKey::Fx_BypassedBadge);
        const auto bypassWidth = juce::GlyphArrangement::getStringWidthInt (badgeFont,
                                                                            bypassLabel)
                                 + 12;
        const auto bypassRect = entry.enabled
                                    ? juce::Rectangle<int>()
                                    : juce::Rectangle<int> (
                                          juce::jmax (0, badgeRect.getX() - 6 - bypassWidth),
                                          (height - 14) / 2, bypassWidth, 14);

        const auto sceneKind = row < (int) sceneBadgeKinds.size()
                                   ? sceneBadgeKinds[(size_t) row]
                                   : scenebadge::Kind::none;
        const auto sceneLabel = scenebadge::label (sceneKind);
        auto rightEdge = entry.enabled ? badgeRect.getX() : bypassRect.getX();
        juce::Rectangle<int> sceneRect;

        if (sceneLabel.isNotEmpty())
        {
            const auto sceneWidth = juce::GlyphArrangement::getStringWidthInt (badgeFont,
                                                                               sceneLabel) + 12;
            sceneRect = juce::Rectangle<int> (juce::jmax (0, rightEdge - 6 - sceneWidth),
                                              (height - 14) / 2, sceneWidth, 14);
            rightEdge = sceneRect.getX();
        }

        g.setFont (brand::uiMedium (10.0f));
        g.setColour (entry.missing ? brand::warning : brand::textTertiary);
        g.drawText (juce::String (row + 1), 8, 0, 16, height, juce::Justification::centredLeft,
                    false);

        const auto labelX = 26;
        const auto labelWidth = juce::jmax (0, rightEdge - 6 - labelX);
        g.setColour (entry.missing ? brand::warning
                                   : (! entry.enabled
                                          ? brand::textTertiary
                                          : (rowIsSelected ? brand::textPrimary
                                                           : brand::textSecondary)));
        g.setFont (brand::uiRegular (12.0f));
        g.drawText (entry.label, labelX, 0, labelWidth, height,
                    juce::Justification::centredLeft, true);

        if (! entry.enabled)
        {
            g.setColour (brand::warning.withAlpha (0.20f));
            g.fillRoundedRectangle (bypassRect.toFloat(), 3.0f);
            g.setColour (brand::warning);
            g.setFont (badgeFont);
            g.drawText (bypassLabel, bypassRect, juce::Justification::centred, true);
        }

        g.setColour (entry.missing ? brand::warning.withAlpha (0.22f) : brand::bgElevated);
        g.fillRoundedRectangle (badgeRect.toFloat(), 3.0f);
        g.setColour (entry.missing ? brand::warning : brand::textSecondary);
        g.setFont (badgeFont);
        g.drawText (entry.badge, badgeRect, juce::Justification::centred, true);

        if (sceneLabel.isNotEmpty())
        {
            juce::Colour background = brand::bgElevated;
            juce::Colour sceneColour = brand::textSecondary;

            if (sceneKind == scenebadge::Kind::missingInScene)
            {
                background = brand::warning.withAlpha (0.22f);
                sceneColour = brand::warning;
            }
            else if (sceneKind == scenebadge::Kind::addedByThisScene)
            {
                background = brand::accentMuted;
                sceneColour = rowIsSelected ? brand::textPrimary : brand::accent;
            }

            g.setColour (background);
            g.fillRoundedRectangle (sceneRect.toFloat(), 3.0f);
            g.setColour (sceneColour);
            g.setFont (badgeFont);
            g.drawFittedText (sceneLabel, sceneRect, juce::Justification::centred, 1);
        }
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
        chainCount = 0;

        if (session.getEdit() == nullptr)
            return;

        if (source != fxwin::Source::Master
            && (trackIndex < 0 || trackIndex >= session.getNumAudioTracks()))
            return;

        std::vector<fxwin::BuiltinRef> builtins;
        std::vector<fxwin::ExternalRef> externals;

        if (source == fxwin::Source::Master)
        {
            for (auto& info : session.getMasterBuiltinPlugins())
            {
                const auto* type = rrs::builtin::find (info.typeId);
                builtins.push_back ({ info.typeId,
                                      type != nullptr ? type->displayName : info.typeId,
                                      info.enabled });
            }

            for (auto& id : session.getMasterPlugins())
                externals.push_back ({ id.vendor, id.name, id.format, id.missing, id.enabled,
                                       id.isInstrument });

            entries = fxwin::buildChain (builtins, externals);
            chainCount = (int) entries.size();
            return;
        }

        if (source == fxwin::Source::Track)
        {
            for (auto& info : session.getTrackBuiltinPlugins (trackIndex))
            {
                const auto* type = rrs::builtin::find (info.typeId);
                builtins.push_back ({ info.typeId,
                                      type != nullptr ? type->displayName : info.typeId,
                                      info.enabled });
            }

            for (auto& id : session.getTrackPlugins (trackIndex))
                externals.push_back ({ id.vendor, id.name, id.format, id.missing,
                                       id.enabled, id.isInstrument });

            entries = fxwin::buildChain (builtins, externals);
            chainCount = (int) entries.size();
            return;
        }

        if (! isClipResolved())
            return;

        for (auto& info : session.getClipBuiltinPlugins (trackIndex, clipIndex))
        {
            const auto* type = rrs::builtin::find (info.typeId);
            builtins.push_back ({ info.typeId,
                                  type != nullptr ? type->displayName : info.typeId,
                                  info.enabled });
        }

        for (auto& id : session.getClipPlugins (trackIndex, clipIndex))
            externals.push_back ({ id.vendor, id.name, id.format, id.missing, id.enabled,
                                   id.isInstrument });

        entries = fxwin::buildChain (builtins, externals);
        chainCount = session.getClipPluginListSize (trackIndex, clipIndex);
    }

    void FxPanel::chooseInitialClip()
    {
        clipId.clear();
        clipIndex = -1;
        clipResolved = false;

        if (session.getEdit() == nullptr || trackIndex < 0
            || trackIndex >= session.getNumAudioTracks())
            return;

        if (selectedClipIdProvider != nullptr)
        {
            const auto preferred = selectedClipIdProvider();

            if (preferred.isNotEmpty())
            {
                const int preferredIndex = session.findClipIndexById (trackIndex, preferred);

                if (preferredIndex >= 0 && session.isAudioClip (trackIndex, preferredIndex))
                {
                    clipId = preferred;
                    clipIndex = preferredIndex;
                    clipResolved = true;
                    return;
                }
            }
        }

        for (auto& clipInfo : session.getClips (trackIndex))
        {
            if (! session.isAudioClip (trackIndex, clipInfo.clipIndex))
                continue;

            clipId = session.getClipId (trackIndex, clipInfo.clipIndex);
            clipIndex = clipInfo.clipIndex;
            clipResolved = clipId.isNotEmpty();
            return;
        }
    }

    void FxPanel::rebuildClipChoices()
    {
        const juce::ScopedValueSetter<bool> guard (updating, true);
        clipBox.clearItems();
        clipBoxIds.clear();
        haveAudioClips = false;

        if (session.getEdit() == nullptr || trackIndex < 0
            || trackIndex >= session.getNumAudioTracks())
        {
            clipBox.addClipItem (tr (TextKey::Fx_NoAudioClipsCombo), false);
            clipBox.setSelectedId (1, juce::dontSendNotification);
            return;
        }

        const auto clips = session.getClips (trackIndex);

        for (auto& clipInfo : clips)
            if (session.isAudioClip (trackIndex, clipInfo.clipIndex))
            {
                haveAudioClips = true;
                break;
            }

        if (! haveAudioClips)
        {
            clipBox.addClipItem (tr (TextKey::Fx_NoAudioClipsCombo), false);
            clipBox.setSelectedId (1, juce::dontSendNotification);
            return;
        }

        int selectedId = 1;

        for (auto& clipInfo : clips)
        {
            const bool audio = session.isAudioClip (trackIndex, clipInfo.clipIndex);
            const auto id = session.getClipId (trackIndex, clipInfo.clipIndex);

            auto name = clipInfo.name;

            if (name.isEmpty())
                name = tr (TextKey::Fx_ClipFallbackName,
                           { { "n", juce::String (clipInfo.clipIndex + 1) } });

            const auto label = fxwin::clipItemLabel (name, clipInfo.startSeconds,
                                                     clipInfo.endSeconds, ! audio);
            const int itemId = clipBox.addClipItem (label, audio);
            clipBoxIds.add (id);

            if (audio && id == clipId)
                selectedId = itemId;
        }

        clipBox.setSelectedId (selectedId, juce::dontSendNotification);
    }

    void FxPanel::onClipBoxChanged()
    {
        if (updating)
            return;

        const int itemId = clipBox.getSelectedId();

        if (itemId <= 0)
            return;

        if (! clipBox.isItemEnabled (itemId))
        {
            // MIDI clip rows are disabled; restore the current audio selection.
            int restoreId = 0;

            for (int i = 0; i < clipBoxIds.size(); ++i)
                if (clipBoxIds[i] == clipId)
                    restoreId = i + 1;

            clipBox.setSelectedId (restoreId, juce::dontSendNotification);
            return;
        }

        if (! juce::isPositiveAndBelow (itemId - 1, clipBoxIds.size()))
            return;

        const auto newClipId = clipBoxIds[itemId - 1];

        if (newClipId == clipId)
            return;

        if (picker != nullptr && picker->isVisible())
            closePicker();

        clipId = newClipId;
        clipIndex = session.findClipIndexById (trackIndex, clipId);
        selectedRow = -1;
        forcedSelectionRow = -2;
        releaseEditorNow();
        clearParameterRows();
        clearExternalParameterRows();
        externalViewUserChoice = false;
        externalAutomationView = false;
        externalViewKey = {};
        setStatus (juce::String(), false);
        refresh();
    }

    void FxPanel::switchSource (fxwin::Source newSource)
    {
        if (newSource == source)
            return;

        if (picker != nullptr && picker->isVisible())
            closePicker();

        source = newSource;
        selectedRow = -1;
        forcedSelectionRow = -2;
        releaseEditorNow();
        clearParameterRows();
        clearExternalParameterRows();
        externalViewUserChoice = false;
        externalAutomationView = false;
        externalViewKey = {};
        setStatus (juce::String(), false);

        if (source == fxwin::Source::Clip)
            chooseInitialClip();

        refresh();
    }

    //==============================================================================
    void FxPanel::clearParameterRows()
    {
        for (auto& row : paramRows)
        {
            if (row != nullptr)
                paramContent.removeChildComponent (row.get());

            row.reset();
        }

        paramRows.clear();
        paramClipScope = false;
        paramMasterScope = false;
        paramTrackIndex = -1;
        paramClipIndex = -1;
        paramBuiltinIndex = -1;
        paramTypeId.clear();
        builtinAutomatable.clear();
    }

    void FxPanel::clearExternalParameterRows()
    {
        for (auto& row : externalParamRows)
        {
            if (row != nullptr)
                paramContent.removeChildComponent (row.get());

            row.reset();
        }

        externalParamRows.clear();
        externalParamKey.clear();
        externalParamMasterScope = false;
        externalParamTrackIndex = -1;
        externalParamPluginIndex = -1;
    }

    bool FxPanel::builtinAutomationTargetForParam (const juce::String& paramId,
                                                   pluginparam::Target& out) const
    {
        if (paramClipScope || paramBuiltinIndex < 0 || paramId.isEmpty())
            return false;

        if (paramTypeId.isNotEmpty())
        {
            // The cached catalogue is keyed by the builtin index; the target needs
            // the catalogue type id.
            out = {};
            out.master = paramMasterScope;
            out.trackIndex = paramMasterScope ? -1 : paramTrackIndex;
            out.builtin = true;
            out.typeId = paramTypeId;
            out.pluginIndex = paramBuiltinIndex;
            out.paramID = paramId;
            out.clipIndex = -1;
            return true;
        }

        return false;
    }

    bool FxPanel::externalAutomationTargetForParam (const juce::String& paramId,
                                                    pluginparam::Target& out) const
    {
        const auto* entry = selectedEntry();

        if (entry == nullptr || entry->builtin || entry->missing || entry->isInstrument
            || source == fxwin::Source::Clip || paramId.isEmpty())
            return false;

        out = {};
        out.master = source == fxwin::Source::Master;
        out.trackIndex = out.master ? -1 : trackIndex;
        out.builtin = false;
        out.vendor = entry->vendor;
        out.name = entry->name;
        out.pluginIndex = entry->index;
        out.paramID = paramId;
        out.clipIndex = -1;
        return true;
    }

    void FxPanel::openLaneForAutomationTarget (const pluginparam::Target& target)
    {
        lastOpenedAutomationTarget = target;
        openedAutomationTargetValid = true;

        if (onOpenAutomationLane != nullptr)
            onOpenAutomationLane (target);
    }

    void FxPanel::rebuildParameters()
    {
        clearParameterRows();

        auto* entry = selectedEntry();

        if (entry == nullptr || ! entry->builtin)
            return;

        paramClipScope = source == fxwin::Source::Clip;
        paramMasterScope = source == fxwin::Source::Master;
        paramTrackIndex = trackIndex;
        paramClipIndex = paramClipScope ? clipIndex : -1;
        paramBuiltinIndex = entry->index;
        paramTypeId = entry->typeId;

        const auto parameters = paramMasterScope
                                    ? session.getMasterBuiltinPluginParameters (entry->index)
                                    : (paramClipScope
                                           ? session.getClipBuiltinPluginParameters (trackIndex,
                                                                                     clipIndex,
                                                                                     entry->index)
                                           : session.getBuiltinPluginParameters (trackIndex,
                                                                                 entry->index));

        if (parameters.empty())
        {
            paramsHint.setText (tr (TextKey::Fx_NoAdjustableParameters), juce::dontSendNotification);
            paramsHint.setVisible (true);
            return;
        }

        paramsHint.setVisible (false);

        // P2-2d: only parameters present in the automatable catalogue of a Track /
        // Master effect get an AUTO/WR badge; clip scope / bypassed -> none.
        if (! paramClipScope)
            builtinAutomatable = paramMasterScope
                                     ? session.getMasterPluginAutomatableParameters (
                                           true, paramBuiltinIndex)
                                     : session.getTrackPluginAutomatableParameters (
                                           trackIndex, true, paramBuiltinIndex);

        for (auto& info : parameters)
        {
            const auto guidance = fxguide::resolve (entry->typeId, info.paramID, info.name);
            auto row = std::make_unique<ParamRow> (info, guidance);

            const auto paramId = row->getParamKey();

            row->onGestureStart = [this, paramId] { beginParameterGesture (paramId); };
            row->onGestureEnd = [this, paramId] { endParameterGesture (paramId); };
            row->onLiveValue = [this, paramId] (float raw) { applyParameterLive (paramId, raw); };
            row->onCommitValue = [this, paramId] (float raw)
            {
                applyParameterCommit (paramId, raw);
            };
            row->onAutoClick = [this, paramId]
            {
                pluginparam::Target target;

                if (builtinAutomationTargetForParam (paramId, target))
                    openLaneForAutomationTarget (target);
            };

            paramContent.addAndMakeVisible (*row);
            paramRows.push_back (std::move (row));
        }

        refreshAutomationRowStates();
    }

    void FxPanel::syncParametersForSelection()
    {
        auto* entry = selectedEntry();

        if (entry == nullptr || ! entry->builtin)
        {
            clearParameterRows();
            return;
        }

        const bool clipScope = source == fxwin::Source::Clip;
        const bool masterScope = source == fxwin::Source::Master;
        const int scopeClip = clipScope ? clipIndex : -1;
        const bool same = paramTypeId.isNotEmpty()
                          && paramMasterScope == masterScope
                          && (masterScope || paramTrackIndex == trackIndex)
                          && paramClipScope == clipScope && paramClipIndex == scopeClip
                          && paramBuiltinIndex == entry->index
                          && paramTypeId == entry->typeId;

        if (same)
            updateParameterValues();
        else
            rebuildParameters();
    }

    void FxPanel::updateParameterValues()
    {
        if (paramRows.empty())
            return;

        const auto parameters = paramMasterScope
                                    ? session.getMasterBuiltinPluginParameters (paramBuiltinIndex)
                                    : (paramClipScope
                                           ? session.getClipBuiltinPluginParameters (
                                                 trackIndex, paramClipIndex, paramBuiltinIndex)
                                           : session.getBuiltinPluginParameters (trackIndex,
                                                                                 paramBuiltinIndex));

        for (size_t i = 0; i < paramRows.size() && i < parameters.size(); ++i)
        {
            if (paramRows[i] == nullptr)
                continue;

            for (auto& fresh : parameters)
                if (paramRows[i]->matchesKey (fresh))
                {
                    paramRows[i]->setRawValue (fresh.currentValue);
                    break;
                }
        }
    }

    void FxPanel::reportNotPlayingHint()
    {
        const auto now = juce::Time::currentTimeMillis();

        if (now - lastFxNotPlayingHintMs < 2000)
            return;

        lastFxNotPlayingHintMs = now;
        setStatus (tr (TextKey::Auto_NotPlayingHint), false);
    }

    void FxPanel::reportMasterPluginNoWriteHint()
    {
        const auto now = juce::Time::currentTimeMillis();

        if (now - lastFxNotPlayingHintMs < 2000)
            return;

        lastFxNotPlayingHintMs = now;
        setStatus (tr (TextKey::Auto_MasterPluginNoWrite), false);
    }

    FxPanel::RowGestureStart FxPanel::beginRowGestureFor (const juce::String& paramId,
                                                          bool external,
                                                          const pluginparam::Target& target)
    {
        rowGestureActive = false;
        rowGestureExternal = false;
        rowGestureTarget = target;
        rowGestureParamId = paramId;
        rowGestureWrite = false;
        rowGestureRefused = false;
        rowGestureStaticOpen = false;

        if (locked)
        {
            // Refused (render lock): never fall back to the static path.
            rowGestureRefused = true;
            rowGestureStart = RowGestureStart::refused;
            return rowGestureStart;
        }

        if (target.master)
        {
            if (session.isPlaying() && ! session.isRecording()
                && session.getMasterAutomationMode() != Session::AutomationMode::read)
                reportMasterPluginNoWriteHint();

            rowGestureActive = true;
            rowGestureExternal = external;
            rowGestureStart = RowGestureStart::staticPath;
            return rowGestureStart;
        }

        if (source == fxwin::Source::Clip)
        {
            rowGestureActive = true;
            rowGestureExternal = external;
            rowGestureStart = RowGestureStart::staticPath;
            return rowGestureStart;
        }

        if (automation::writesOnValueChange (session.isPlaying(),
                                             session.getAutomationMode (trackIndex),
                                             session.isRecording()))
        {
            juce::String error;

            if (session.beginPluginAutomationWrite (target, error))
            {
                rowGestureActive = true;
                rowGestureExternal = external;
                rowGestureWrite = true;
                rowGestureStart = RowGestureStart::write;
                return rowGestureStart;
            }

            // P2-2d review B1: a refused write gesture (another pass open, resolve
            // error, ...) MUST NOT fall through to the static setter/transaction —
            // that would change the value and seal the other target's pass.
            setErrorStatus (error.isNotEmpty() ? error : tr (TextKey::Auto_WriteFailed), true);
            rowGestureRefused = true;
            rowGestureStart = RowGestureStart::refused;
            return rowGestureStart;
        }

        if (! session.isPlaying() && ! session.isRecording()
            && session.getAutomationMode (trackIndex) != Session::AutomationMode::read)
            reportNotPlayingHint();

        rowGestureActive = true;
        rowGestureExternal = external;
        rowGestureStart = RowGestureStart::staticPath;
        return rowGestureStart;
    }

    void FxPanel::beginParameterGesture (const juce::String& paramId)
    {
        rowGestureActive = false;
        rowGestureExternal = false;
        rowGestureWrite = false;
        rowGestureRefused = false;
        rowGestureStaticOpen = false;
        rowGestureParamId = paramId;
        rowGestureStart = RowGestureStart::staticPath;

        pluginparam::Target target;

        if (builtinAutomationTargetForParam (paramId, target))
        {
            const auto start = beginRowGestureFor (paramId, false, target);

            if (start == RowGestureStart::write)
                return;   // write-on-move pass owns the gesture (no static transaction)

            if (start == RowGestureStart::refused)
                return;   // refused: no static gesture/value change either
        }

        if (paramClipScope)
            session.beginClipBuiltinPluginParameterGesture();
        else
            session.beginBuiltinParameterGesture();

        rowGestureStaticOpen = true;
        rowGestureActive = true;
    }

    void FxPanel::endParameterGesture (const juce::String& paramId)
    {
        if (rowGestureRefused && paramId == rowGestureParamId)
        {
            // Refused gesture end: nothing was changed — just drop the flags and
            // snap the row back to the live Session value.
            rowGestureRefused = false;
            rowGestureActive = false;
            rowGestureWrite = false;
            rowGestureExternal = false;
            rowGestureStaticOpen = false;
            rowGestureStart = RowGestureStart::staticPath;

            if (isSelectedBuiltin())
                updateParameterValues();
            else
                updateExternalParameterValues();

            refreshAutomationRowStates();
            return;
        }

        if (rowGestureWrite && rowGestureActive && paramId == rowGestureParamId)
        {
            juce::String error;
            const bool ok = session.endPluginAutomationWrite (rowGestureTarget, error);
            rowGestureWrite = false;
            rowGestureActive = false;
            rowGestureExternal = false;
            rowGestureStart = RowGestureStart::staticPath;

            if (! ok)
                setErrorStatus (error.isNotEmpty() ? error : tr (TextKey::Auto_WriteFailed),
                                true);
            else if (! session.isAutomationWriteActive())
                setStatus (tr (TextKey::Auto_PassRecorded), false);

            updateParameterValues();
            updateExternalParameterValues();
            refreshAutomationRowStates();
            return;
        }

        if (rowGestureExternal)
        {
            if (! rowGestureActive || paramId != rowGestureParamId)
            {
                rowGestureExternal = false;
                return;
            }

            rowGestureActive = false;
            rowGestureExternal = false;
            rowGestureStart = RowGestureStart::staticPath;

            // Static external gesture: ONE setPluginParameterValue (one undo /
            // save) for the whole drag, applied on release.
            float value = 0.0f;

            for (auto& row : externalParamRows)
                if (row != nullptr && row->getParamId() == paramId)
                {
                    value = row->getDisplayedValue();
                    break;
                }

            juce::String error;

            if (! session.setPluginParameterValue (rowGestureTarget, value, error, true))
                setErrorStatus (error.isNotEmpty() ? error : tr (TextKey::Auto_WriteFailed),
                                true);
            else
                setStatus (juce::String(), false);

            updateExternalParameterValues();
            refreshAutomationRowStates();
            return;
        }

        if (rowGestureStaticOpen && paramId == rowGestureParamId)
        {
            rowGestureStaticOpen = false;
            rowGestureActive = false;
            rowGestureStart = RowGestureStart::staticPath;

            if (paramClipScope)
                session.endClipBuiltinPluginParameterGesture();
            else
                session.endBuiltinParameterGesture();

            refreshAutomationRowStates();
            return;
        }

        rowGestureActive = false;
    }

    void FxPanel::applyParameterLive (const juce::String& paramId, float raw)
    {
        if (rowGestureRefused && paramId == rowGestureParamId)
            return;

        if (rowGestureWrite && rowGestureActive && paramId == rowGestureParamId)
        {
            float normalised = 0.0f;

            if (! session.nativeToNormalisedPluginParameter (rowGestureTarget, raw, normalised))
                return;

            juce::String error;

            if (! session.updatePluginAutomationWrite (rowGestureTarget, normalised, error))
                setErrorStatus (error.isNotEmpty() ? error : tr (TextKey::Auto_WriteFailed),
                                true);

            return;
        }

        if (! isSelectedBuiltin())
            return;

        juce::String error;
        const bool ok = paramMasterScope
                            ? session.setMasterBuiltinPluginParameter (
                                  paramBuiltinIndex, paramId, raw, error, /*joinGesture*/ true,
                                  /*persist*/ true)
                            : (paramClipScope
                                   ? session.setClipBuiltinPluginParameter (
                                         trackIndex, paramClipIndex, paramBuiltinIndex, paramId,
                                         raw, error, true, true)
                                   : session.setBuiltinPluginParameter (
                                         trackIndex, paramBuiltinIndex, paramId, raw, error,
                                         true, true));

        if (! ok)
        {
            setStatus (error, true);

            if (onNotice != nullptr)
                onNotice (error, true);
        }
    }

    void FxPanel::applyParameterCommit (const juce::String& paramId, float raw)
    {
        if (rowGestureRefused && paramId == rowGestureParamId)
        {
            updateParameterValues();
            return;
        }

        if (rowGestureWrite && rowGestureActive && paramId == rowGestureParamId)
            return;

        if (! isSelectedBuiltin())
            return;

        juce::String error;
        const bool ok = paramMasterScope
                            ? session.setMasterBuiltinPluginParameter (
                                  paramBuiltinIndex, paramId, raw, error, /*joinGesture*/ false,
                                  /*persist*/ true)
                            : (paramClipScope
                                   ? session.setClipBuiltinPluginParameter (
                                         trackIndex, paramClipIndex, paramBuiltinIndex, paramId,
                                         raw, error, false, true)
                                   : session.setBuiltinPluginParameter (
                                         trackIndex, paramBuiltinIndex, paramId, raw, error,
                                         false, true));

        if (! ok)
        {
            setStatus (error, true);

            if (onNotice != nullptr)
                onNotice (error, true);
        }
        else
        {
            setStatus (juce::String(), false);
        }

        refreshAutomationRowStates();
    }

    bool FxPanel::selectedExternalSupportsAutomation() const
    {
        const auto* entry = selectedEntry();
        return entry != nullptr && ! entry->builtin && ! entry->missing
               && ! entry->isInstrument && source != fxwin::Source::Clip;
    }

    bool FxPanel::showingExternalAutomation() const
    {
        return selectedExternalSupportsAutomation() && externalAutomationView;
    }

    bool FxPanel::selectedParamIsMasterPlugin() const
    {
        return source == fxwin::Source::Master && isSelectedExternal();
    }

    void FxPanel::resetExternalViewForKey (const fxwin::EditorKey& key)
    {
        if (! (key == externalViewKey))
        {
            externalViewKey = key;
            externalViewUserChoice = false;
            externalAutomationView = false;
        }
    }

    void FxPanel::setExternalAutomationView (bool automation)
    {
        if (! selectedExternalSupportsAutomation())
            return;

        externalViewUserChoice = true;
        externalAutomationView = automation;

        // P2-2d: the native editor is only HIDDEN in the Automation view — never
        // destroyed/recreated; returning to Editor shows it again (layoutEditorHost).
        if (automation)
        {
            if (auto* editor = embeddedEditor.getComponent())
                editor->setVisible (false);

            editorViewport.setVisible (false);
        }

        syncExternalParametersForSelection();
        updateSelectionUi();
        resized();
        repaint();
    }

    void FxPanel::rebuildExternalParameters()
    {
        clearExternalParameterRows();

        const auto* entry = selectedEntry();

        if (entry == nullptr || entry->builtin || ! selectedExternalSupportsAutomation())
            return;

        externalParamMasterScope = source == fxwin::Source::Master;
        externalParamTrackIndex = trackIndex;
        externalParamPluginIndex = entry->index;
        externalParamKey = juce::String (externalParamMasterScope ? "M" : "T") + ":"
                           + juce::String (externalParamTrackIndex) + ":"
                           + entry->vendor + ":" + entry->name + ":"
                           + juce::String (entry->index);

        const auto params = externalParamMasterScope
                                ? session.getMasterPluginAutomatableParameters (false,
                                                                                entry->index)
                                : session.getTrackPluginAutomatableParameters (trackIndex,
                                                                               false,
                                                                               entry->index);

        if (params.empty())
        {
            paramsHint.setText (tr (TextKey::Auto_FxParamsEmpty), juce::dontSendNotification);
            paramsHint.setTooltip ({});
            paramsHint.setVisible (true);
            return;
        }

        paramsHint.setVisible (false);

        for (const auto& info : params)
        {
            pluginparam::Target target;
            target.master = externalParamMasterScope;
            target.trackIndex = externalParamMasterScope ? -1 : trackIndex;
            target.builtin = false;
            target.vendor = entry->vendor;
            target.name = entry->name;
            target.pluginIndex = entry->index;
            target.paramID = info.paramID;
            target.clipIndex = -1;

            auto row = std::make_unique<ExternalParamRow> (info, target);
            const auto paramId = row->getParamId();

            float defaultNormalised = 0.0f;

            if (! session.nativeToNormalisedPluginParameter (target, info.defaultValue,
                                                             defaultNormalised))
                defaultNormalised = info.normalizedValue;

            row->setDefaultNormalised (defaultNormalised);
            row->setDisplayedValue (info.normalizedValue);
            row->setReadout (session.formatPluginParameterValue (target, info.normalizedValue));
            row->onGestureStart = [this, paramId]
            {
                pluginparam::Target t;

                if (externalAutomationTargetForParam (paramId, t))
                    beginRowGestureFor (paramId, true, t);
            };
            row->onGestureEnd = [this, paramId] { endParameterGesture (paramId); };
            row->onLiveValue = [this, paramId] (float v)
            {
                applyExternalParameterLive (paramId, v);
            };
            row->onCommitValue = [this, paramId] (float v)
            {
                applyExternalParameterCommit (paramId, v);
            };
            row->onAutoClick = [this, paramId]
            {
                pluginparam::Target t;

                if (externalAutomationTargetForParam (paramId, t))
                    openLaneForAutomationTarget (t);
            };

            paramContent.addAndMakeVisible (*row);
            externalParamRows.push_back (std::move (row));
        }

        refreshAutomationRowStates();
    }

    void FxPanel::syncExternalParametersForSelection()
    {
        if (! showingExternalAutomation())
        {
            if (! externalParamRows.empty())
                clearExternalParameterRows();

            return;
        }

        const auto* entry = selectedEntry();

        if (entry == nullptr || entry->builtin || entry->missing || entry->isInstrument)
        {
            clearExternalParameterRows();
            return;
        }

        const auto key = juce::String (source == fxwin::Source::Master ? "M" : "T") + ":"
                         + juce::String (trackIndex) + ":" + entry->vendor + ":"
                         + entry->name + ":" + juce::String (entry->index);

        if (key != externalParamKey || externalParamRows.empty())
            rebuildExternalParameters();
        else
            updateExternalParameterValues();
    }

    void FxPanel::updateExternalParameterValues()
    {
        if (externalParamRows.empty())
            return;

        const auto params = externalParamMasterScope
                                ? session.getMasterPluginAutomatableParameters (
                                      false, externalParamPluginIndex)
                                : session.getTrackPluginAutomatableParameters (
                                      trackIndex, false, externalParamPluginIndex);

        for (auto& row : externalParamRows)
        {
            if (row == nullptr)
                continue;

            for (const auto& fresh : params)
            {
                if (fresh.paramID != row->getParamId())
                    continue;

                const auto displayed = row->getDisplayedValue();

                if (! row->isDragging())
                    row->setDisplayedValue (fresh.normalizedValue);

                const auto value = row->isDragging() ? displayed : fresh.normalizedValue;
                row->resetLiveReadoutCache();
                row->setReadout (
                    session.formatPluginParameterValue (row->getTarget(), value));
                break;
            }
        }
    }

    void FxPanel::applyExternalParameterLive (const juce::String& paramId, float normalised)
    {
        if (rowGestureRefused && paramId == rowGestureParamId)
            return;

        if (rowGestureWrite && rowGestureActive && paramId == rowGestureParamId)
        {
            juce::String error;

            if (! session.updatePluginAutomationWrite (rowGestureTarget, normalised, error))
            {
                setErrorStatus (error.isNotEmpty() ? error : tr (TextKey::Auto_WriteFailed),
                                true);
                return;
            }

            // P2-2d m8: refresh the row readout during a live write drag (cached
            // per 1e-4 value step, never formatted in paint()).
            for (auto& row : externalParamRows)
                if (row != nullptr && row->getParamId() == paramId
                    && row->prepareLiveReadout (normalised))
                {
                    row->setReadout (session.formatPluginParameterValue (row->getTarget(),
                                                                         normalised));
                    break;
                }
        }
    }

    void FxPanel::applyExternalParameterCommit (const juce::String& paramId, float normalised)
    {
        if (rowGestureRefused && paramId == rowGestureParamId)
        {
            updateExternalParameterValues();
            return;
        }

        if (rowGestureWrite && rowGestureActive && paramId == rowGestureParamId)
            return;

        pluginparam::Target target;

        if (! externalAutomationTargetForParam (paramId, target))
            return;

        juce::String error;

        if (! session.setPluginParameterValue (target, normalised, error, true))
        {
            setErrorStatus (error.isNotEmpty() ? error : tr (TextKey::Auto_WriteFailed), true);
            return;
        }

        setStatus (juce::String(), false);

        for (auto& row : externalParamRows)
            if (row != nullptr && row->getParamId() == paramId)
            {
                row->setReadout (session.formatPluginParameterValue (target, normalised));
                break;
            }

        refreshAutomationRowStates();
    }

    void FxPanel::refreshAutomationRowStates()
    {
        const bool masterNoWrite = source == fxwin::Source::Master;

        if (! paramRows.empty())
        {
            if (! paramClipScope && paramBuiltinIndex >= 0 && selectedEntry() != nullptr
                && selectedEntry()->builtin && selectedEntry()->enabled)
            {
                builtinAutomatable = paramMasterScope
                                         ? session.getMasterPluginAutomatableParameters (
                                               true, paramBuiltinIndex)
                                         : session.getTrackPluginAutomatableParameters (
                                               trackIndex, true, paramBuiltinIndex);
            }
            else if (! paramClipScope && (selectedEntry() == nullptr
                                          || ! selectedEntry()->enabled))
            {
                builtinAutomatable.clear();
            }

            for (auto& row : paramRows)
            {
                if (row == nullptr)
                    continue;

                pluginparam::Target target;
                const bool haveTarget = builtinAutomationTargetForParam (row->getParamKey(),
                                                                         target);
                bool hasBadge = false;
                bool armed = false;
                bool writing = false;

                if (haveTarget && ! paramClipScope && selectedEntry() != nullptr
                    && selectedEntry()->enabled)
                {
                    for (const auto& info : builtinAutomatable)
                        if (info.paramID == target.paramID)
                        {
                            hasBadge = true;
                            const auto laneOpen = automationLaneOpenProvider != nullptr
                                                  && automationLaneOpenProvider (target);
                            writing = session.isPluginParameterAutomationRecording (target);
                            armed = laneOpen || info.hasCurve;
                            break;
                        }
                }

                row->setAutomationState (hasBadge, armed, writing, locked,
                                         masterNoWrite && hasBadge);
            }
        }

        if (! externalParamRows.empty())
        {
            const auto params = externalParamMasterScope
                                    ? session.getMasterPluginAutomatableParameters (
                                          false, externalParamPluginIndex)
                                    : session.getTrackPluginAutomatableParameters (
                                          trackIndex, false, externalParamPluginIndex);
            const auto* entry = selectedEntry();
            const bool enabled = entry != nullptr && entry->enabled;

            for (auto& row : externalParamRows)
            {
                if (row == nullptr)
                    continue;

                bool exists = false;
                bool hasCurve = false;

                for (const auto& info : params)
                    if (info.paramID == row->getParamId())
                    {
                        exists = true;
                        hasCurve = info.hasCurve;
                        break;
                    }

                const auto target = row->getTarget();
                const bool hasBadge = enabled && exists;
                const bool laneOpen = hasBadge && automationLaneOpenProvider != nullptr
                                      && automationLaneOpenProvider (target);
                const bool writing = hasBadge
                                     && session.isPluginParameterAutomationRecording (target);
                row->setAutomationState (hasBadge, laneOpen || hasCurve, writing, locked,
                                         masterNoWrite && hasBadge);
            }
        }
    }
    bool FxPanel::captureCurrentRecipe (juce::String& outJson, juce::String& error,
                                        juce::StringArray* warnings) const
    {
        CaptureOptions options;
        options.fullChains = true;
        return session.captureMixStateAsRecipeJson (outJson, error, warnings, options);
    }

    plugintransfer::ScopeAddress FxPanel::currentScopeAddress() const
    {
        if (source == fxwin::Source::Master)
            return plugintransfer::ScopeAddress::forMaster();

        if (source == fxwin::Source::Clip)
            return plugintransfer::ScopeAddress::forClip (trackIndex + 1, clipId);

        if (trackIndex >= 0 && trackIndex < session.getNumAudioTracks()
            && session.isCueReturnTrack (trackIndex))
        {
            for (int i = 0; i < session.getNumCueMixes(); ++i)
            {
                const auto info = session.getCueMix (i);

                if (info.returnTrackIndex == trackIndex && info.name.isNotEmpty())
                    return plugintransfer::ScopeAddress::forBus (info.name);
            }
        }

        return plugintransfer::ScopeAddress::forTrack (trackIndex + 1);
    }

    juce::String FxPanel::currentScopeDisplayLabel() const
    {
        const auto scope = currentScopeAddress();

        if (source == fxwin::Source::Master)
            return tr (TextKey::Transfer_ScopeMaster);

        if (scope.kind == plugintransfer::ScopeAddress::Kind::bus)
            return transferui::scopeLabel (scope);

        if (source == fxwin::Source::Clip && isClipResolved())
            return tr (TextKey::Transfer_ScopeClip, { { "name", selectedClipName() } });

        auto label = juce::String ("TRK ") + juce::String (trackIndex + 1);

        if (trackIndex >= 0 && trackIndex < session.getNumAudioTracks())
        {
            const auto name = session.getTrackName (trackIndex);

            if (name.isNotEmpty())
                label << " " << name;
        }

        return label;
    }

    bool FxPanel::makeSelectedSelector (plugintransfer::PluginSelector& selector) const
    {
        const auto* entry = selectedEntry();

        if (entry == nullptr || session.getEdit() == nullptr)
            return false;

        if (source == fxwin::Source::Clip && ! isClipResolved())
            return false;

        selector = {};
        selector.scope = currentScopeAddress();
        selector.builtin = entry->builtin;

        if (entry->builtin)
        {
            selector.typeId = entry->typeId;
        }
        else
        {
            selector.vendor = entry->vendor;
            selector.name = entry->name;
            selector.ordinal = entry->index;
        }

        return true;
    }

    bool FxPanel::copySelectedSettings()
    {
        if (locked || session.getEdit() == nullptr)
            return false;

        auto reportError = [this] (const juce::String& error)
        {
            const auto message = transferui::copyFailedStatus (
                error.isNotEmpty() ? error : juce::String (tr (TextKey::Fx_NoClipboard)));
            setStatus (message, true);

            if (onNotice != nullptr)
                onNotice (message, true);

            updateControls();
            return false;
        };

        if (selectedEntry() == nullptr)
            return reportError (tr (TextKey::Fx_NoClipboard));

        if (selectedIsMissing())
            return reportError (tr (TextKey::Fx_MissingTitle));

        plugintransfer::PluginSelector selector;

        if (! makeSelectedSelector (selector))
            return reportError (tr (TextKey::Fx_NoClipboard));

        const auto label = selectedEntry()->label;
        juce::String recipeJson;
        juce::String error;
        juce::StringArray warnings;

        if (! captureCurrentRecipe (recipeJson, error, &warnings))
            return reportError (error);

        if (! transferui::rememberSettings (recipeJson, session.getNumAudioTracks(), selector,
                                           label, error))
            return reportError (error);

        setStatusWithWarnings (transferui::copiedSettingsStatus (label), warnings, false);
        updateControls();
        repaint();
        return true;
    }

    bool FxPanel::copyCurrentChain()
    {
        if (locked || session.getEdit() == nullptr)
            return false;

        auto reportError = [this] (const juce::String& error)
        {
            const auto message = transferui::copyFailedStatus (
                error.isNotEmpty() ? error : juce::String (tr (TextKey::Fx_NoClipboard)));
            setStatus (message, true);

            if (onNotice != nullptr)
                onNotice (message, true);

            updateControls();
            return false;
        };

        if (source == fxwin::Source::Clip && ! isClipResolved())
            return reportError (tr (TextKey::Fx_NoClipboard));

        if (source != fxwin::Source::Master
            && (trackIndex < 0 || trackIndex >= session.getNumAudioTracks()))
            return reportError (tr (TextKey::Fx_NoClipboard));

        const auto scope = currentScopeAddress();
        const auto label = currentScopeDisplayLabel();
        juce::String recipeJson;
        juce::String error;
        juce::StringArray warnings;

        if (! captureCurrentRecipe (recipeJson, error, &warnings))
            return reportError (error);

        if (! transferui::rememberChain (recipeJson, session.getNumAudioTracks(), scope, label,
                                        error))
            return reportError (error);

        setStatusWithWarnings (transferui::copiedChainStatus (label), warnings, false);
        updateControls();
        repaint();
        return true;
    }

    void FxPanel::setStatusWithWarnings (const juce::String& base,
                                         const juce::StringArray& warnings, bool notifyHost)
    {
        const auto message = transferui::warningStatus (base, warnings);
        setStatus (message, false);
        statusLabel.setTooltip (warnings.isEmpty() ? juce::String()
                                                   : transferui::warningsTooltip (warnings));

        if (notifyHost && onNotice != nullptr)
            onNotice (message, false);
    }

    void FxPanel::setErrorStatus (const juce::String& message, bool notifyHost)
    {
        setStatus (message, true);

        if (notifyHost && onNotice != nullptr)
            onNotice (message, true);
    }

    bool FxPanel::pasteSettingsToCurrentScope()
    {
        if (locked || session.getEdit() == nullptr)
            return false;

        const auto& clip = transferui::clipboard();

        if (clip.kind != transferui::ClipboardKind::settings)
        {
            setErrorStatus (transferui::noClipboardStatus());
            return false;
        }

        if (source == fxwin::Source::Clip && ! isClipResolved())
        {
            setErrorStatus (transferui::pasteFailedStatus (
                tr (TextKey::Fx_PanelNoAudioClips)));
            return false;
        }

        if (source == fxwin::Source::Track
            && (trackIndex < 0 || trackIndex >= session.getNumAudioTracks()))
        {
            setErrorStatus (transferui::pasteFailedStatus (tr (TextKey::Fx_PanelNoTrack)));
            return false;
        }

        if (selectedIsMissing())
        {
            setErrorStatus (transferui::pasteFailedStatus (tr (TextKey::Fx_MissingTitle)));
            return false;
        }

        juce::String error;
        juce::StringArray warnings;
        const bool ok = session.applyPluginSettingsRecipeToScope (
            clip.recipeJson, clip.selector, currentScopeAddress(), error, &warnings, true);

        if (! ok)
        {
            setErrorStatus (transferui::pasteFailedStatus (
                error.isNotEmpty() ? error : session.getLastError()));
            refresh();
            return false;
        }

        setStatusWithWarnings (transferui::pastedSettingsStatus (clip.label), warnings, true);
        refresh();
        return true;
    }

    bool FxPanel::pasteChainToCurrentScope()
    {
        if (locked || session.getEdit() == nullptr)
            return false;

        const auto& clip = transferui::clipboard();

        if (clip.kind != transferui::ClipboardKind::chain)
        {
            setErrorStatus (transferui::noClipboardStatus());
            return false;
        }

        if (source == fxwin::Source::Clip
            && (! isClipResolved() || ! haveAudioClips))
        {
            setErrorStatus (transferui::pasteFailedStatus (
                tr (TextKey::Fx_PanelNoAudioClips)));
            return false;
        }

        if (source == fxwin::Source::Track
            && (trackIndex < 0 || trackIndex >= session.getNumAudioTracks()))
        {
            setErrorStatus (transferui::pasteFailedStatus (tr (TextKey::Fx_PanelNoTrack)));
            return false;
        }

        juce::String error;
        juce::StringArray warnings;
        const bool ok = session.applyChainRecipeToScope (
            clip.recipeJson, clip.scope, currentScopeAddress(), error, &warnings, true);

        if (! ok)
        {
            setErrorStatus (transferui::pasteFailedStatus (
                error.isNotEmpty() ? error : session.getLastError()));
            refresh();
            return false;
        }

        setStatusWithWarnings (transferui::pastedChainStatus (clip.label), warnings, true);
        refresh();
        return true;
    }

    bool FxPanel::pasteSettingsToTrack (int targetTrackIndex)
    {
        if (locked || session.getEdit() == nullptr)
            return false;

        const auto& clip = transferui::clipboard();

        if (clip.kind != transferui::ClipboardKind::settings)
        {
            setErrorStatus (transferui::noClipboardStatus());
            return false;
        }

        juce::String error;
        juce::StringArray warnings;
        const bool ok = session.applyPluginSettingsRecipeToTrack (
            clip.recipeJson, clip.selector, targetTrackIndex, error, &warnings, true);

        if (! ok)
        {
            setErrorStatus (transferui::pasteFailedStatus (
                error.isNotEmpty() ? error : session.getLastError()));
            refresh();
            return false;
        }

        setStatusWithWarnings (transferui::pastedSettingsStatus (clip.label), warnings, true);
        refresh();
        return true;
    }

    bool FxPanel::pasteChainToTrack (int targetTrackIndex)
    {
        if (locked || session.getEdit() == nullptr)
            return false;

        const auto& clip = transferui::clipboard();

        if (clip.kind != transferui::ClipboardKind::chain)
        {
            setErrorStatus (transferui::noClipboardStatus());
            return false;
        }

        juce::String error;
        juce::StringArray warnings;
        const bool ok = session.applyChainRecipeToTrack (clip.recipeJson, clip.scope,
                                                         targetTrackIndex, error, &warnings,
                                                         true);

        if (! ok)
        {
            setErrorStatus (transferui::pasteFailedStatus (
                error.isNotEmpty() ? error : session.getLastError()));
            refresh();
            return false;
        }

        setStatusWithWarnings (transferui::pastedChainStatus (clip.label), warnings, true);
        refresh();
        return true;
    }

    bool FxPanel::applySelectedSettingsToTrack (int targetTrackIndex)
    {
        if (locked || session.getEdit() == nullptr || selectedEntry() == nullptr)
            return false;

        if (selectedIsMissing())
        {
            setErrorStatus (transferui::pasteFailedStatus (tr (TextKey::Fx_MissingTitle)));
            return false;
        }

        plugintransfer::PluginSelector selector;

        if (! makeSelectedSelector (selector))
            return false;

        const auto label = selectedEntry()->label;
        juce::String error;
        juce::StringArray warnings;
        const bool ok = session.applyPluginSettingsToTrack (0, selector, targetTrackIndex, error,
                                                            &warnings, true);

        if (! ok)
        {
            setErrorStatus (transferui::pasteFailedStatus (
                error.isNotEmpty() ? error : session.getLastError()));
            refresh();
            return false;
        }

        setStatusWithWarnings (transferui::pastedSettingsStatus (label), warnings, true);
        refresh();
        return true;
    }

    bool FxPanel::applyCurrentChainToTrack (int targetTrackIndex)
    {
        if (locked || session.getEdit() == nullptr)
            return false;

        if (source == fxwin::Source::Clip && ! isClipResolved())
            return false;

        const auto scope = currentScopeAddress();
        const auto label = currentScopeDisplayLabel();
        juce::String error;
        juce::StringArray warnings;
        const bool ok = session.applyChainToTrack (0, scope, targetTrackIndex, error, &warnings,
                                                   true);

        if (! ok)
        {
            setErrorStatus (transferui::pasteFailedStatus (
                error.isNotEmpty() ? error : session.getLastError()));
            refresh();
            return false;
        }

        setStatusWithWarnings (transferui::pastedChainStatus (label), warnings, true);
        refresh();
        return true;
    }

    void FxPanel::chooseTargetTrack (const juce::String& title,
                                     std::function<void (int trackIndex)> onPicked)
    {
        if (session.getEdit() == nullptr)
            return;

        juce::StringArray labels;
        std::vector<int> trackIndices;
        int initialIndex = -1;
        int disabledIndex = -1;

        for (int i = 0; i < session.getNumAudioTracks(); ++i)
        {
            if (session.isMidiTrack (i))
                continue;

            if (i == trackIndex)
            {
                if (source == fxwin::Source::Track)
                    disabledIndex = (int) trackIndices.size();
                else
                    initialIndex = (int) trackIndices.size();
            }

            auto name = session.getTrackName (i);

            if (name.isEmpty())
                name = tr (TextKey::Common_Track);

            labels.add (juce::String ("TRK ") + juce::String (i + 1) + " " + name);
            trackIndices.push_back (i);
        }

        if (trackIndices.empty())
        {
            setErrorStatus (transferui::pasteFailedStatus (tr (TextKey::Transfer_NoTargetTrack)));
            return;
        }

        if (disabledIndex >= 0)
            initialIndex = -1;
        else if (initialIndex < 0)
            initialIndex = 0;

        auto dialog = std::make_unique<TrackPickDialog> (title, labels, initialIndex,
                                                         disabledIndex);
        juce::Component::SafePointer<FxPanel> safe (this);
        dialog->onAccept = [safe, trackIndices, onPicked] (int pickedIndex)
        {
            if (safe == nullptr || pickedIndex < 0
                || pickedIndex >= (int) trackIndices.size() || onPicked == nullptr)
                return;

            onPicked (trackIndices[(size_t) pickedIndex]);
        };

        juce::DialogWindow::LaunchOptions options;
        options.content.setOwned (dialog.release());
        options.dialogTitle = title;
        options.dialogBackgroundColour = brand::bgPanel;
        options.componentToCentreAround = this;
        options.useNativeTitleBar = true;
        options.resizable = false;
        options.escapeKeyTriggersCloseButton = true;
        options.launchAsync();
    }

    void FxPanel::showTrackTransferMenu()
    {
        if (locked || session.getEdit() == nullptr)
            return;

        const bool hasSelected = selectedEntry() != nullptr && ! selectedIsMissing();
        const bool hasChain = ! entries.empty()
                              && ! (source == fxwin::Source::Clip && ! isClipResolved());
        const auto& clip = transferui::clipboard();
        const bool hasSettingsClip = clip.kind == transferui::ClipboardKind::settings;
        const bool hasChainClip = clip.kind == transferui::ClipboardKind::chain;

        juce::PopupMenu menu;
        menu.addItem (1, tr (TextKey::Fx_ApplySettingsTrack), hasSelected);
        menu.addItem (2, tr (TextKey::Fx_ApplyChainTrack), hasChain);
        menu.addSeparator();
        menu.addItem (3, tr (TextKey::Fx_PasteToTrack), hasSettingsClip);
        menu.addItem (4, tr (TextKey::Fx_PasteChainToTrack), hasChainClip);

        juce::Component::SafePointer<FxPanel> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&trackTransferButton),
                            [safe] (int result)
                            {
                                if (safe == nullptr || result == 0)
                                    return;

                                if (result == 1)
                                    safe->chooseTargetTrack (
                                        tr (TextKey::Fx_ApplySettingsTrack),
                                        [safe] (int target)
                                        {
                                            if (safe != nullptr)
                                                safe->applySelectedSettingsToTrack (target);
                                        });
                                else if (result == 2)
                                    safe->chooseTargetTrack (
                                        tr (TextKey::Fx_ApplyChainTrack),
                                        [safe] (int target)
                                        {
                                            if (safe != nullptr)
                                                safe->applyCurrentChainToTrack (target);
                                        });
                                else if (result == 3)
                                    safe->chooseTargetTrack (
                                        tr (TextKey::Fx_PasteToTrack),
                                        [safe] (int target)
                                        {
                                            if (safe != nullptr)
                                                safe->pasteSettingsToTrack (target);
                                        });
                                else if (result == 4)
                                    safe->chooseTargetTrack (
                                        tr (TextKey::Fx_PasteChainToTrack),
                                        [safe] (int target)
                                        {
                                            if (safe != nullptr)
                                                safe->pasteChainToTrack (target);
                                        });
                            });
    }

    //==============================================================================
    // P3-4: per-plugin scene badges
    void FxPanel::rebuildSceneBadges()
    {
        sceneBadgeKinds.assign (entries.size(), scenebadge::Kind::none);

        const bool mode = sceneModeProvider != nullptr && sceneModeProvider();
        const int regionId = mode && activeRegionProvider != nullptr ? activeRegionProvider() : 0;
        const int serial = session.getSessionSerial();
        const int revision = session.getMarkerRevision();
        juce::String baseJsonNow;

        if (mode && regionId > 0 && baseRecipeProvider != nullptr)
            baseJsonNow = baseRecipeProvider();

        auto& cache = sceneBadgeCache;
        const bool needsRebuild = ! cache.built || cache.sessionSerial != serial
                                  || cache.markerRevision != revision || cache.mode != mode
                                  || cache.regionId != regionId
                                  || cache.baseJsonKey != baseJsonNow;

        if (needsRebuild)
        {
            cache = {};
            cache.built = true;
            cache.sessionSerial = serial;
            cache.markerRevision = revision;
            cache.mode = mode;
            cache.regionId = regionId;
            cache.baseJsonKey = baseJsonNow;

            if (mode && regionId > 0 && session.getEdit() != nullptr)
            {
                // One read of the scene map (never getMixSceneRecipeJson per region).
                const auto scenesMap = session.getMixSceneRecipes();
                const auto activeIt = scenesMap.find (regionId);
                juce::String parseError;

                if (activeIt != scenesMap.end() && activeIt->second.isNotEmpty()
                    && mixrecipe::parseScene (activeIt->second, session.getNumAudioTracks(),
                                              cache.active, parseError))
                {
                    cache.hasActive = true;

                    if (baseJsonNow.isNotEmpty()
                        && mixrecipe::parseScene (baseJsonNow, session.getNumAudioTracks(),
                                                  cache.base, parseError))
                        cache.hasBase = true;

                    for (auto& [markerId, json] : scenesMap)
                    {
                        if (markerId == regionId || json.isEmpty())
                            continue;

                        mixrecipe::Recipe other;

                        if (mixrecipe::parseScene (json, session.getNumAudioTracks(), other,
                                                   parseError))
                            cache.others.push_back (std::move (other));
                    }
                }
            }
        }

        if (! cache.mode || cache.regionId <= 0 || ! cache.hasActive || entries.empty())
            return;

        if (source == fxwin::Source::Clip && ! isClipResolved())
            return;

        const auto scope = currentScopeAddress();
        const std::optional<bool> dirtyEdits = sceneDirtyProvider != nullptr
                                                   ? std::optional<bool> (sceneDirtyProvider())
                                                   : std::nullopt;
        std::vector<const mixrecipe::Recipe*> others;

        for (auto& other : cache.others)
            others.push_back (&other);

        for (size_t i = 0; i < entries.size(); ++i)
        {
            const auto& entry = entries[i];
            scenebadge::ChainIdentity identity;
            identity.builtin = entry.builtin;
            identity.typeId = entry.typeId;
            identity.vendor = entry.vendor;
            identity.name = entry.name;
            sceneBadgeKinds[i] = scenebadge::badgeFor (
                cache.active, cache.hasBase ? &cache.base : nullptr, others, scope, identity,
                dirtyEdits);
        }
    }

    scenebadge::Kind FxPanel::selectedSceneBadgeKind() const
    {
        if (selectedRow < 0 || selectedRow >= (int) sceneBadgeKinds.size())
            return scenebadge::Kind::none;

        return sceneBadgeKinds[(size_t) selectedRow];
    }

    //==============================================================================
    fxwin::PanelInputs FxPanel::collectPanelInputs() const
    {
        const bool hasSession = session.getEdit() != nullptr;
        const bool hasTrack = hasSession && trackIndex >= 0
                              && trackIndex < session.getNumAudioTracks();
        const auto* entry = selectedEntry();

        fxwin::PanelInputs in;
        in.hasSession = hasSession;
        in.hasTrack = hasTrack;
        in.source = source;
        in.clipAvailable = source != fxwin::Source::Clip || clipResolved;
        in.hasSelection = entry != nullptr;
        in.selectedBuiltin = entry != nullptr && entry->builtin;
        in.selectedMissing = entry != nullptr && ! entry->builtin && entry->missing;
        in.hasEmbeddedEditor = entry != nullptr && ! entry->builtin && embeddedEditor != nullptr;
        in.editorWindowOpen = entry != nullptr && ! entry->builtin && isSelectedWindowOpen();
        in.editorCreateFailed = entry != nullptr && ! entry->builtin && editorFailed;
        return in;
    }

    fxwin::PanelState FxPanel::currentPanelState() const
    {
        return fxwin::decidePanelState (collectPanelInputs());
    }

    //==============================================================================
    void FxPanel::detachEmbeddedEditor()
    {
        if (auto* component = embeddedEditor.getComponent())
        {
            component->removeComponentListener (this);
            editorContainer.removeChildComponent (component);
        }

        embeddedEditor = nullptr;
    }

    void FxPanel::releaseEditorNow()
    {
        detachEmbeddedEditor();
        session.releaseTrackPluginEditor();
        session.releaseClipPluginEditor();
        session.releaseMasterPluginEditor();
        editorKey = {};
        editorAttempted = false;
        editorFailed = false;
        editorHadComponent = false;
        editorErrorText.clear();
        editorHostFits = true;
        editorNativeWidth = 0;
        editorNativeHeight = 0;
        windowOpenLast = false;
        editorContainer.setEditorFrame ({});
        editorViewport.setVisible (false);
    }

    void FxPanel::syncEditorForSelection()
    {
        auto* entry = selectedEntry();

        if (entry == nullptr || entry->builtin)
        {
            if (embeddedEditor != nullptr || session.hasEmbeddedPluginEditor())
                releaseEditorNow();
            else
            {
                editorKey = {};
                editorAttempted = false;
                editorFailed = false;
                editorHadComponent = false;
                editorErrorText.clear();
                editorHostFits = true;
                windowOpenLast = false;
                editorViewport.setVisible (false);
            }

            return;
        }

        const auto key = selectedEditorKey();
        const bool windowOpen = isSelectedWindowOpen();

        if (entry->missing)
        {
            // A missing plugin never creates or tries to create an editor; clear
            // the attempt flag so a missing -> available transition (same key)
            // loads the editor on the next refresh.
            if (embeddedEditor != nullptr || session.hasEmbeddedPluginEditor())
                releaseEditorNow();

            editorKey = key;
            editorAttempted = false;
            editorFailed = false;
            editorErrorText.clear();
            editorHadComponent = false;
            editorHostFits = true;
            windowOpenLast = false;
            editorViewport.setVisible (false);
            return;
        }

        if (editorHadComponent && embeddedEditor == nullptr)
        {
            // The slot dropped the editor (e.g. undo/redo released it).
            editorHadComponent = false;

            if (! windowOpen)
            {
                editorAttempted = false;
                editorFailed = false;
                editorErrorText.clear();
            }
        }

        if (windowOpen)
        {
            if (embeddedEditor != nullptr)
            {
                detachEmbeddedEditor();
                session.releaseTrackPluginEditor();
                session.releaseClipPluginEditor();
                session.releaseMasterPluginEditor();
                editorHadComponent = false;
            }

            editorKey = key;
            editorAttempted = false;
            editorFailed = false;
            editorErrorText.clear();
            editorHostFits = true;
            windowOpenLast = true;
            editorViewport.setVisible (false);
            return;
        }

        if (key != editorKey)
        {
            releaseEditorNow();
            editorKey = key;
        }

        if (embeddedEditor == nullptr
            && fxwin::shouldAttemptEditor (false, windowOpen, editorAttempted))
        {
            juce::String error;
            juce::Component* created = nullptr;

            if (source == fxwin::Source::Master)
            {
                created = session.acquireMasterPluginEditor (entry->index, error);
            }
            else if (source == fxwin::Source::Clip)
            {
                if (isClipResolved())
                    created = session.acquireClipPluginEditor (trackIndex, clipIndex, entry->index,
                                                               error);
                else
                    error.clear();
            }
            else
            {
                created = session.acquireTrackPluginEditor (trackIndex, entry->index, error);
            }

            editorAttempted = true;

            if (created != nullptr)
            {
                editorFailed = false;
                editorErrorText.clear();
                embeddedEditor = created;
                editorHadComponent = true;
                // P0-1: attach HIDDEN — the native view must never appear before
                // layoutEditorHost has checked that it fits the viewport.
                editorHostFits = false;
                editorContainer.addChildComponent (created);
                created->setVisible (false);
                created->addComponentListener (this);
                editorViewport.setVisible (false);
                editorContainer.repaint();
            }
            else if (error.isNotEmpty())
            {
                editorFailed = true;
                editorErrorText = error;
            }
            else
            {
                editorFailed = false;
                editorErrorText.clear();
            }
        }
        else if (embeddedEditor != nullptr)
        {
            editorFailed = false;
        }

        windowOpenLast = false;
    }

    //==============================================================================
    void FxPanel::updateSelectionUi()
    {
        const bool hasEdit = session.getEdit() != nullptr;
        const bool hasTrack = hasEdit && trackIndex >= 0
                              && trackIndex < session.getNumAudioTracks();
        const auto state = currentPanelState();
        const bool external = isSelectedExternal();
        const bool windowOpen = isSelectedWindowOpen();

        trackChip.setToggleState (source == fxwin::Source::Track, juce::dontSendNotification);
        clipChip.setToggleState (source == fxwin::Source::Clip, juce::dontSendNotification);
        masterChip.setToggleState (source == fxwin::Source::Master, juce::dontSendNotification);
        clipBox.setVisible (source == fxwin::Source::Clip && hasTrack);
        const bool master = source == fxwin::Source::Master;
        moveUpButton.setVisible (master);
        moveDownButton.setVisible (master);

        const bool externalAutomation = showingExternalAutomation();
        paramViewport.setVisible (state == fxwin::PanelState::Builtin || externalAutomation);
        editorViewport.setVisible (state == fxwin::PanelState::EmbeddedEditor
                                   && editorHostFits && ! externalAutomation);

        openInWindowButton.setVisible (external && ! windowOpen);
        bringToFrontButton.setVisible (state == fxwin::PanelState::SeparateWindow
                                       && ! externalAutomation);
        embedButton.setVisible (state == fxwin::PanelState::SeparateWindow
                                && ! externalAutomation);
        retryButton.setVisible (state == fxwin::PanelState::EditorError
                                && ! externalAutomation);

        updateControls();
    }

    void FxPanel::updateTooltips()
    {
        const bool hasTrack = session.getEdit() != nullptr && trackIndex >= 0
                              && trackIndex < session.getNumAudioTracks();
        const bool hasSource = source == fxwin::Source::Master ? session.getEdit() != nullptr
                                                                : hasTrack;
        const int clipCount = isClipResolved() ? chainCount : 0;
        const int count = source == fxwin::Source::Clip ? clipCount : (int) entries.size();
        const bool atLimit = hasSource && fxwin::sourceAtLimit (source, count);

        builtinBox.setTooltip (atLimit ? fxwin::clipLimitTooltip()
                                       : tr (TextKey::Fx_BuiltinBoxTip));
        addBuiltinButton.setTooltip (
            atLimit ? fxwin::clipLimitTooltip()
                    : tr (TextKey::Fx_AddBuiltinTip));
        addPluginButton.setTooltip (
            atLimit ? fxwin::clipLimitTooltip()
                    : tr (TextKey::Fx_AddPluginTip));
        removeButton.setTooltip (tr (TextKey::Fx_RemoveTip));
        bypassButton.setTooltip (tr (TextKey::Fx_BypassTip));
        closeButton.setTooltip (tr (TextKey::Fx_CloseTip));
        trackChip.setTooltip (tr (TextKey::Fx_TrackChipTip));
        clipChip.setTooltip (tr (TextKey::Fx_ClipChipTip));
        masterChip.setTooltip (tr (TextKey::Fx_MasterChipTip));
        moveUpButton.setTooltip (tr (TextKey::Fx_MoveUpTip));
        moveDownButton.setTooltip (tr (TextKey::Fx_MoveDownTip));
        openInWindowButton.setTooltip (selectedIsMissing()
                                           ? tr (TextKey::Fx_OpenMissingTip)
                                           : tr (TextKey::Fx_OpenWindowTip));

        if (source == fxwin::Source::Clip)
        {
            if (! haveAudioClips)
                clipBox.setTooltip (tr (TextKey::Fx_NoClipsTip));
            else
                clipBox.setTooltip (fxwin::counterTooltip (clipCount)
                                    + tr (TextKey::Fx_SelectClipSuffix));
        }
        else
        {
            clipBox.setTooltip ({});
        }

        const auto badgeKind = selectedSceneBadgeKind();
        chainList.setTooltip (badgeKind == scenebadge::Kind::none
                                  ? juce::String()
                                  : scenebadge::tooltip (badgeKind));

        copySettingsButton.setTooltip (selectedIsMissing() ? tr (TextKey::Fx_MissingTitle)
                                                           : tr (TextKey::Fx_CopySettings));
        pasteSettingsButton.setTooltip (
            transferui::hasClipboard (transferui::ClipboardKind::settings)
                ? (selectedIsMissing() ? tr (TextKey::Fx_MissingTitle)
                                       : tr (TextKey::Fx_PasteSettings))
                : tr (TextKey::Fx_NoClipboard));
        copyChainButton.setTooltip (entries.empty() ? juce::String()
                                                    : tr (TextKey::Fx_CopyChain));
        pasteChainButton.setTooltip (
            transferui::hasClipboard (transferui::ClipboardKind::chain)
                ? tr (TextKey::Fx_PasteChain)
                : tr (TextKey::Fx_NoClipboard));
        trackTransferButton.setTooltip (tr (TextKey::Fx_TrackTransferMenu));
    }

    void FxPanel::updateControls()
    {
        const bool hasEdit = session.getEdit() != nullptr;
        const bool hasTrack = hasEdit && trackIndex >= 0
                              && trackIndex < session.getNumAudioTracks();
        const bool master = source == fxwin::Source::Master;
        const bool clipOk = source != fxwin::Source::Clip || isClipResolved();
        const bool hasSource = master ? hasEdit : (hasTrack && clipOk);
        const int count = source == fxwin::Source::Clip
                              ? (isClipResolved() ? chainCount : 0)
                              : (int) entries.size();
        const bool atLimit = fxwin::sourceAtLimit (source, count);

        const auto enable = fxwin::computeActionEnablement (hasSource, locked,
                                                            builtinBox.getNumItems(),
                                                            selectedEntry() != nullptr, atLimit);

        chainList.setEnabled (enable.chainList);
        builtinBox.setEnabled (enable.builtinBox);
        addBuiltinButton.setEnabled (enable.addBuiltin);
        addPluginButton.setEnabled (enable.addPlugin);
        const auto* selected = selectedEntry();
        bypassButton.setEnabled (selected != nullptr && hasSource && ! locked);
        bypassButton.setButtonText (selected != nullptr && ! selected->enabled
                                        ? tr (TextKey::Fx_EnableButton)
                                        : tr (TextKey::Fx_BypassButton));
        removeButton.setEnabled (enable.remove);
        closeButton.setEnabled (enable.close);

        trackChip.setEnabled (hasTrack && ! locked);
        clipChip.setEnabled (hasTrack && ! locked);
        masterChip.setEnabled (hasEdit && ! locked);
        clipBox.setEnabled (hasTrack && source == fxwin::Source::Clip && haveAudioClips
                            && ! locked);

        const auto* sel = selectedEntry();
        const bool canReorder = master && sel != nullptr && hasSource && ! locked;
        moveUpButton.setEnabled (canReorder && selectedRow > 0);
        moveDownButton.setEnabled (canReorder && selectedRow >= 0
                                   && selectedRow + 1 < (int) entries.size());

        const bool external = isSelectedExternal();
        const bool missing = selectedIsMissing();
        const bool windowOpen = isSelectedWindowOpen();

        const bool clipReady = source != fxwin::Source::Clip
                               || (isClipResolved() && haveAudioClips);
        const bool hasSelectedPlugin = selected != nullptr && ! missing;

        copySettingsButton.setEnabled (hasSource && ! locked && hasSelectedPlugin);
        pasteSettingsButton.setEnabled (hasSource && ! locked && clipReady
                                        && hasSelectedPlugin
                                        && transferui::hasClipboard (
                                            transferui::ClipboardKind::settings));
        copyChainButton.setEnabled (hasSource && ! locked && clipReady && ! entries.empty());
        pasteChainButton.setEnabled (hasSource && ! locked && clipReady
                                     && transferui::hasClipboard (
                                         transferui::ClipboardKind::chain));
        trackTransferButton.setEnabled (hasSource && ! locked);

        openInWindowButton.setEnabled (
            fxwin::canOpenInWindow (external, missing, windowOpen, locked));

        bringToFrontButton.setEnabled (! locked);
        embedButton.setEnabled (! locked);
        retryButton.setEnabled (! locked);

        updateTooltips();
    }

    void FxPanel::setStatus (const juce::String& text, bool isError)
    {
        statusText = text;
        statusIsError = isError;
        statusLabel.setText (text, juce::dontSendNotification);
        statusLabel.setTooltip ({});
        statusLabel.setColour (juce::Label::textColourId,
                               isError ? brand::errorText : brand::textSecondary);
    }

    void FxPanel::setLocked (bool shouldBeLocked)
    {
        if (locked == shouldBeLocked)
            return;

        locked = shouldBeLocked;

        if (locked)
        {
            if (picker != nullptr && picker->isVisible())
                closePicker();

            // Move the keyboard focus OFF the foreign editor explicitly (some
            // plugins ignore setEnabled(false)) and hand it to the blocker so no
            // transport key reaches the plugin while a render owns the Edit.
            if (auto* editor = embeddedEditor.getComponent())
            {
                auto* focused = juce::Component::getCurrentlyFocusedComponent();

                if (focused != nullptr && (focused == editor || editor->isParentOf (focused)))
                    focused->giveAwayKeyboardFocus();
            }

            editorBlocker.setVisible (true);
            editorBlocker.toFront (false);
            editorBlocker.grabKeyboardFocus();
        }
        else
        {
            editorBlocker.setVisible (false);
        }

        updateSelectionUi();

        if (! locked && isVisible())
            refresh();

        resized();
        repaint();
    }

    bool FxPanel::isPickerOpen() const
    {
        return picker != nullptr && picker->isVisible();
    }

    bool FxPanel::ownsEmbeddedEditorFocus() const
    {
        auto* editor = embeddedEditor.getComponent();

        if (editor == nullptr)
            return false;

        auto* focused = juce::Component::getCurrentlyFocusedComponent();

        if (focused == nullptr)
            return false;

        return focused == editor || editor->isParentOf (focused);
    }

    //==============================================================================
    // Actions
    void FxPanel::addBuiltin()
    {
        if (locked || updating || session.getEdit() == nullptr)
            return;

        const bool master = source == fxwin::Source::Master;

        if (! master && (trackIndex < 0 || trackIndex >= session.getNumAudioTracks()))
            return;

        if (source == fxwin::Source::Clip && ! isClipResolved())
            return;

        const auto& types = rrs::builtin::effects();
        const int row = builtinBox.getSelectedId() - 1;

        if (row < 0 || row >= (int) types.size())
            return;

        const auto& type = types[(size_t) row];

        if (source == fxwin::Source::Clip && fxwin::isAtClipLimit (chainCount))
        {
            const auto notice = fxwin::clipLimitNotice();
            setStatus (notice, true);

            if (onNotice != nullptr)
                onNotice (notice, true);

            return;
        }

        juce::String error;
        const bool inserted = master
                                  ? session.insertMasterBuiltinPlugin (type.typeId, error)
                                  : (source == fxwin::Source::Track
                                         ? session.insertBuiltinPlugin (trackIndex, type.typeId,
                                                                       error)
                                         : session.insertClipBuiltinPlugin (trackIndex, clipIndex,
                                                                            type.typeId, error));

        if (! inserted)
        {
            auto message = error.isNotEmpty() ? error : session.getLastError();

            if (source == fxwin::Source::Clip && message.containsIgnoreCase ("maximum"))
                message = fxwin::clipLimitNotice();

            setStatus (message, true);

            if (onNotice != nullptr)
                onNotice (message, true);

            refresh();
            return;
        }

        int newBuiltinIndex = -1;

        if (master)
        {
            for (auto& info : session.getMasterBuiltinPlugins())
                if (info.typeId == type.typeId)
                    newBuiltinIndex = info.pluginIndex;
        }
        else if (source == fxwin::Source::Track)
        {
            for (auto& info : session.getTrackBuiltinPlugins (trackIndex))
                if (info.typeId == type.typeId)
                    newBuiltinIndex = info.pluginIndex;
        }
        else
        {
            for (auto& info : session.getClipBuiltinPlugins (trackIndex, clipIndex))
                if (info.typeId == type.typeId)
                    newBuiltinIndex = info.pluginIndex;
        }

        forcedSelectionRow = juce::jmax (0, newBuiltinIndex);
        refresh();
        setStatus (fxwin::addedStatus (type.displayName), false);
    }

    void FxPanel::removeSelected()
    {
        if (locked || session.getEdit() == nullptr)
            return;

        auto* selected = selectedEntry();

        if (selected == nullptr)
            return;

        const auto entry = *selected;
        const int oldRow = juce::jmax (0, selectedRow);

        if (source == fxwin::Source::Clip && ! isClipResolved())
            return;

        // Destroy the in-window editor BEFORE the Session removes the plugin
        // (destroy-before-create/remove on the message thread).
        releaseEditorNow();
        clearParameterRows();
        clearExternalParameterRows();
        externalViewUserChoice = false;
        externalAutomationView = false;
        externalViewKey = {};

        juce::String error;
        bool removed = false;

        if (source == fxwin::Source::Master)
        {
            if (entry.builtin)
                removed = session.removeMasterBuiltinPlugin (entry.index, error);
            else
                removed = session.removeMasterPlugin (entry.index, error);
        }
        else if (source == fxwin::Source::Track)
        {
            if (entry.builtin)
            {
                removed = session.removeBuiltinPlugin (trackIndex, entry.index, error);
            }
            else
            {
                removed = session.removePlugin (trackIndex, entry.index);
                error = removed ? juce::String() : session.getLastError();
            }
        }
        else
        {
            if (entry.builtin)
                removed = session.removeClipBuiltinPlugin (trackIndex, clipIndex, entry.index,
                                                           error);
            else
                removed = session.removeClipPlugin (trackIndex, clipIndex, entry.index, error);
        }

        if (! removed)
        {
            if (error.isEmpty())
                error = session.getLastError();

            if (error.isEmpty())
                error = tr (TextKey::Fx_RemoveFailed);

            setStatus (error, true);

            if (onNotice != nullptr)
                onNotice (error, true);

            refresh();
            return;
        }

        forcedSelectionRow = oldRow;
        refresh();
        setStatus (fxwin::removedStatus (entry.label, undoShortcutKey()), false);
    }

    void FxPanel::moveSelected (int delta)
    {
        if (locked || ! isMasterSource() || selectedRow < 0)
            return;

        auto* selected = selectedEntry();

        if (selected == nullptr)
            return;

        const auto entry = *selected;
        const int targetRow = selectedRow + delta;

        if (targetRow < 0 || targetRow >= (int) entries.size())
            return;

        const auto& other = entries[(size_t) targetRow];

        // Reorder within the same plugin kind (built-ins and externals have their
        // own index spaces in the Session API and in `buildChain`).
        if (other.builtin != entry.builtin)
        {
            const auto notice = tr (TextKey::Fx_MoveBlocked);
            setStatus (notice, true);

            if (onNotice != nullptr)
                onNotice (notice, true);

            return;
        }

        juce::String error;
        const bool moved = entry.builtin
                               ? session.moveMasterBuiltinPlugin (entry.index, other.index, error)
                               : session.moveMasterPlugin (entry.index, other.index, error);

        if (! moved)
        {
            if (error.isEmpty())
                error = session.getLastError();

            if (error.isEmpty())
                error = tr (TextKey::Fx_MoveFailed);

            setStatus (error, true);

            if (onNotice != nullptr)
                onNotice (error, true);

            return;
        }

        forcedSelectionRow = targetRow;
        refresh();
        setStatus (juce::String(), false);
    }

    void FxPanel::toggleSelectedBypass()
    {
        if (locked || session.getEdit() == nullptr)
            return;

        auto* selected = selectedEntry();

        if (selected == nullptr)
            return;

        const auto entry = *selected;

        if (source == fxwin::Source::Clip && ! isClipResolved())
            return;

        const bool targetEnabled = ! entry.enabled;
        juce::String error;
        bool changed = false;

        if (source == fxwin::Source::Master)
        {
            changed = entry.builtin
                          ? session.setMasterBuiltinPluginEnabled (entry.index, targetEnabled,
                                                                   error)
                          : session.setMasterPluginEnabled (entry.index, targetEnabled, error);
        }
        else if (source == fxwin::Source::Track)
        {
            changed = entry.builtin
                          ? session.setBuiltinPluginEnabled (trackIndex, entry.index,
                                                             targetEnabled, error)
                          : session.setPluginEnabled (trackIndex, entry.index,
                                                      targetEnabled, error);
        }
        else
        {
            changed = entry.builtin
                          ? session.setClipBuiltinPluginEnabled (trackIndex, clipIndex,
                                                                 entry.index, targetEnabled,
                                                                 error)
                          : session.setClipPluginEnabled (trackIndex, clipIndex,
                                                          entry.index, targetEnabled,
                                                          error);
        }

        if (! changed)
        {
            if (error.isEmpty())
                error = session.getLastError();

            if (error.isEmpty())
                error = tr (TextKey::Fx_BypassTip);

            setStatus (error, true);

            if (onNotice != nullptr)
                onNotice (error, true);

            refresh();
            return;
        }

        refresh();
        setStatus (tr (TextKey::Fx_BypassStatus, { { "name", entry.label } }), false);
    }

    void FxPanel::openInWindowSelected()
    {
        if (locked)
            return;

        auto* selected = selectedEntry();

        if (selected == nullptr || selected->builtin || selected->missing)
            return;

        if (isSelectedWindowOpen())
            return;

        if (source == fxwin::Source::Clip && ! isClipResolved())
            return;

        const int pluginIndex = selected->index;

        // Destroy the in-window editor before the engine creates the separate
        // window (one editor per instance).
        releaseEditorNow();

        const bool opened = source == fxwin::Source::Master
                                ? session.showMasterPluginEditor (pluginIndex)
                                : (source == fxwin::Source::Track
                                       ? session.showPluginEditor (trackIndex, pluginIndex)
                                       : session.showClipPluginEditor (trackIndex, clipIndex,
                                                                       pluginIndex));

        if (! opened)
        {
            const juce::String message = tr (TextKey::Fx_OpenEditorFailed);
            setStatus (message, true);

            if (onNotice != nullptr)
                onNotice (message, true);

            refresh();
            return;
        }

        refresh();
    }

    void FxPanel::bringToFrontSelected()
    {
        if (locked)
            return;

        auto* selected = selectedEntry();

        if (selected == nullptr || selected->builtin || selected->missing)
            return;

        const bool raised = source == fxwin::Source::Master
                                ? session.bringMasterPluginEditorWindowToFront (selected->index)
                                : (source == fxwin::Source::Track
                                       ? session.bringTrackPluginEditorWindowToFront (
                                             trackIndex, selected->index)
                                       : (isClipResolved()
                                              ? session.bringClipPluginEditorWindowToFront (
                                                    trackIndex, clipIndex, selected->index)
                                              : false));

        if (! raised)
        {
            const juce::String message = tr (TextKey::Fx_BringToFrontFailed);
            setStatus (message, true);

            if (onNotice != nullptr)
                onNotice (message, true);

            refresh();
        }
    }

    void FxPanel::embedSelected()
    {
        if (locked)
            return;

        auto* selected = selectedEntry();

        if (selected == nullptr || selected->builtin)
            return;

        if (source == fxwin::Source::Clip && ! isClipResolved())
            return;

        if (! isSelectedWindowOpen())
            return;

        const int pluginIndex = selected->index;
        const bool closed = source == fxwin::Source::Master
                                ? session.closeMasterPluginEditorWindow (pluginIndex)
                                : (source == fxwin::Source::Track
                                       ? session.closeTrackPluginEditorWindow (trackIndex,
                                                                               pluginIndex)
                                       : session.closeClipPluginEditorWindow (trackIndex,
                                                                              clipIndex,
                                                                              pluginIndex));

        if (! closed)
        {
            const juce::String message = tr (TextKey::Fx_CloseEditorFailed);
            setStatus (message, true);

            if (onNotice != nullptr)
                onNotice (message, true);

            refresh();
            return;
        }

        editorKey = selectedEditorKey();
        editorAttempted = false;
        editorFailed = false;
        editorErrorText.clear();
        editorHadComponent = false;
        refresh();

        const auto state = currentPanelState();

        if (state == fxwin::PanelState::NoInWindowEditor
            || state == fxwin::PanelState::EditorError)
        {
            const juce::String message = tr (TextKey::Fx_EditorErrorTitle);
            setStatus (message, true);

            if (onNotice != nullptr)
                onNotice (message, true);
        }
    }

    void FxPanel::retryEditor()
    {
        if (locked)
            return;

        releaseEditorNow();
        refresh();
    }

    void FxPanel::selectRowAndRefresh (int row)
    {
        selectedRow = row;
        refresh();
    }

    //==============================================================================
    // Plugin picker
    void FxPanel::openPicker()
    {
        if (locked || picker == nullptr || session.getEdit() == nullptr)
            return;

        const bool master = source == fxwin::Source::Master;

        if (! master && (trackIndex < 0 || trackIndex >= session.getNumAudioTracks()))
            return;

        if (source == fxwin::Source::Clip && ! isClipResolved())
            return;

        const int count = source == fxwin::Source::Clip ? chainCount : (int) entries.size();

        if (fxwin::sourceAtLimit (source, count))
            return;

        const auto target = fxwin::makePickerTarget (
            source, master ? -1 : trackIndex,
            source == fxwin::Source::Clip ? clipId : juce::String(),
            source == fxwin::Source::Clip ? clipIndex : -1,
            master ? juce::String() : session.getTrackName (trackIndex),
            master ? juce::String() : selectedClipName());

        if (! target.valid)
            return;

        pickerTarget = target;
        picker->setBounds (getLocalBounds());
        picker->open (target.title);
        picker->toFront (true);
    }

    void FxPanel::closePicker()
    {
        if (picker != nullptr)
            picker->close();

        pickerTarget = {};
    }

    juce::String FxPanel::insertPluginFromPicker (const juce::PluginDescription& description)
    {
        if (session.getEdit() == nullptr)
            return tr (TextKey::Common_NoOpenSession);

        // Insert into the target captured when the picker opened; never into
        // whichever source/track happens to be selected when Insert is pressed.
        const auto target = pickerTarget;

        if (! target.valid)
            return tr (TextKey::Fx_PickerTargetNoTarget);

        int resolvedClipIndex = -1;
        bool resolvedClipIsAudio = false;

        if (target.source == fxwin::Source::Clip)
        {
            resolvedClipIndex = session.findClipIndexById (target.trackIndex, target.clipId);
            resolvedClipIsAudio = resolvedClipIndex >= 0
                                  && session.isAudioClip (target.trackIndex, resolvedClipIndex);
        }

        if (auto targetError = fxwin::pickerTargetError (target, session.getEdit() != nullptr,
                                                         session.getNumAudioTracks(),
                                                         resolvedClipIndex, resolvedClipIsAudio);
            targetError.isNotEmpty())
            return targetError;

        juce::String error;
        bool inserted = false;

        if (target.source == fxwin::Source::Master)
        {
            inserted = session.insertMasterPlugin (description, error);

            if (! inserted && error.isEmpty())
                error = session.getLastError();
        }
        else if (target.source == fxwin::Source::Track)
        {
            inserted = session.insertPlugin (target.trackIndex, description, -1);

            if (! inserted)
                error = session.getLastError();
        }
        else
        {
            inserted = session.insertClipPlugin (target.trackIndex, resolvedClipIndex,
                                                 description, error);

            if (! inserted && error.isEmpty())
                error = session.getLastError();
        }

        if (! inserted)
        {
            if (error.isEmpty())
                error = tr (TextKey::Fx_InsertFailed);

            return error;
        }

        closePicker();

        const bool stillShowingTarget = source == target.source
                                        && (source == fxwin::Source::Master
                                            || (trackIndex == target.trackIndex
                                                && (source == fxwin::Source::Track
                                                    || clipId == target.clipId)));

        if (stillShowingTarget)
        {
            forcedSelectionRow = 1000000;
            refresh();
        }
        else
        {
            refresh();
        }

        setStatus (fxwin::addedStatus (
                       fxwin::externalLabel (description.manufacturerName, description.name)),
                   false);
        return {};
    }

    //==============================================================================
    void FxPanel::refresh()
    {
        if (updating || locked)
            return;

        const juce::ScopedValueSetter<bool> guard (updating, true);

        const bool hasEdit = session.getEdit() != nullptr;
        const bool isMaster = source == fxwin::Source::Master;
        const bool hasTrack = hasEdit && trackIndex >= 0
                              && trackIndex < session.getNumAudioTracks();

        if (! hasEdit || (! isMaster && ! hasTrack))
        {
            if (picker != nullptr && picker->isVisible())
                closePicker();

            releaseEditorNow();
            clearParameterRows();
            clearExternalParameterRows();
            entries.clear();
            selectedRow = -1;
            forcedSelectionRow = -2;
            chainCount = 0;
            clipResolved = false;
            haveAudioClips = false;
            titleText = "FX";
            sceneBadgeKinds.assign (entries.size(), scenebadge::Kind::none);
            sceneBadgeCache = {};
            lastSceneModeForChip = sceneModeProvider != nullptr && sceneModeProvider();
            lastSceneRestoredForChip = sceneRestoredProvider != nullptr
                                       && sceneRestoredProvider();
            chainList.updateContent();
            chainList.deselectAllRows();
            updateSelectionUi();
            resized();
            repaint();
            return;
        }

        titleText = isMaster ? fxwin::masterTitle()
                             : fxwin::titleText (trackIndex, session.getTrackName (trackIndex));

        if (source == fxwin::Source::Clip)
        {
            if (clipId.isEmpty())
            {
                chooseInitialClip();
            }
            else
            {
                const int found = session.findClipIndexById (trackIndex, clipId);

                if (found < 0)
                {
                    // The clip disappeared under the Clip source: never keep a dead
                    // Clip selected — switch to Track and report it.
                    if (picker != nullptr && picker->isVisible())
                        closePicker();

                    source = fxwin::Source::Track;
                    clipId.clear();
                    clipIndex = -1;
                    clipResolved = false;
                    selectedRow = -1;
                    forcedSelectionRow = -2;
                    releaseEditorNow();
                    clearParameterRows();
                    clearExternalParameterRows();
                    externalViewUserChoice = false;
                    externalAutomationView = false;
                    externalViewKey = {};

                    const auto notice = fxwin::clipGoneNotice();
                    setStatus (notice, true);

                    if (onNotice != nullptr)
                        onNotice (notice, true);
                }
                else if (! session.isAudioClip (trackIndex, found))
                {
                    clipId.clear();
                    clipIndex = -1;
                    clipResolved = false;
                    chooseInitialClip();
                }
            }

            if (source == fxwin::Source::Clip)
            {
                if (clipId.isNotEmpty())
                {
                    clipIndex = session.findClipIndexById (trackIndex, clipId);
                    clipResolved = clipIndex >= 0 && session.isAudioClip (trackIndex, clipIndex);
                }
                else
                {
                    clipIndex = -1;
                    clipResolved = false;
                }
            }

            rebuildClipChoices();
        }
        else
        {
            clipIndex = -1;
            clipResolved = false;
        }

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

        if (forcedSelectionRow != -2)
        {
            if (! entries.empty())
                selectedRow = juce::jlimit (0, (int) entries.size() - 1, forcedSelectionRow);

            forcedSelectionRow = -2;
        }
        else if (hadSelection)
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

        syncParametersForSelection();
        syncEditorForSelection();
        {
            const auto key = selectedEditorKey();
            resetExternalViewForKey (key);

            const auto* sel = selectedEntry();
            const auto identity = sel == nullptr
                                      ? juce::String()
                                      : (sel->builtin
                                             ? juce::String ("b|") + sel->typeId + "|"
                                                   + juce::String (sel->index)
                                             : juce::String ("e|") + sel->vendor + "|"
                                                   + sel->name + "|" + juce::String (sel->index));

            if (identity != externalViewIdentity)
            {
                externalViewIdentity = identity;
                externalViewUserChoice = false;
                externalAutomationView = false;
            }

            if (selectedExternalSupportsAutomation() && ! externalViewUserChoice)
            {
                const auto state = currentPanelState();
                externalAutomationView = ! (state == fxwin::PanelState::EmbeddedEditor
                                            || state == fxwin::PanelState::SeparateWindow);
            }
        }
        syncExternalParametersForSelection();
        refreshAutomationRowStates();
        lastSceneModeForChip = sceneModeProvider != nullptr && sceneModeProvider();
        lastSceneRestoredForChip = sceneRestoredProvider != nullptr
                                   && sceneRestoredProvider();
        rebuildSceneBadges();
        updateSelectionUi();
        resized();
        repaint();
    }

    //==============================================================================
    // Paint / layout
    void FxPanel::paint (juce::Graphics& g)
    {
        g.fillAll (brand::bgPanel);
        g.setColour (brand::border);
        g.drawRect (getLocalBounds(), 1);

        auto titleArea = titleTextBounds;
        sceneChipBounds = {};
        rightSceneBadgeBounds = {};

        if (lastSceneModeForChip && titleArea.getWidth() > 160)
        {
            const auto chipFont = brand::uiMedium (10.0f);
            const auto sceneChipFont = brand::uiMedium (10.0f);
            auto sceneChipText = tr (TextKey::Marker_SceneBadge);

            if (lastSceneRestoredForChip)
            {
                auto restoredText = tr (TextKey::Marker_ScenesRestoredBadge);
                const auto restoredWidth = juce::GlyphArrangement::getStringWidthInt (
                                               sceneChipFont, restoredText)
                                           + 16;
                const auto restoredRect = titleArea.removeFromRight (restoredWidth)
                                              .withSizeKeepingCentre (restoredWidth, 16);
                g.setColour (brand::accentMuted);
                g.fillRoundedRectangle (restoredRect.toFloat(), 3.0f);
                g.setColour (brand::accent);
                g.setFont (sceneChipFont);
                g.drawFittedText (restoredText, restoredRect, juce::Justification::centred, 1);
                titleArea.removeFromRight (6);
            }

            const auto sceneChipWidth = juce::GlyphArrangement::getStringWidthInt (
                                            sceneChipFont, sceneChipText)
                                        + 16;
            const auto chipRect = titleArea.removeFromRight (sceneChipWidth)
                                      .withSizeKeepingCentre (sceneChipWidth, 16);
            sceneChipBounds = chipRect;
            g.setColour (brand::bgElevated);
            g.fillRoundedRectangle (chipRect.toFloat(), 3.0f);
            g.setColour (brand::textSecondary);
            g.setFont (chipFont);
            g.drawFittedText (sceneChipText, chipRect, juce::Justification::centred, 1);
            titleArea.removeFromRight (8);
        }

        g.setColour (brand::textPrimary);
        g.setFont (brand::uiSemiBold (16.0f));
        g.drawText (titleText, titleArea, juce::Justification::centredLeft, true);

        const bool hasEdit = session.getEdit() != nullptr;
        const bool hasTrack = hasEdit && trackIndex >= 0
                              && trackIndex < session.getNumAudioTracks();
        const bool hasSource = hasEdit && (source == fxwin::Source::Master || hasTrack);

        if (hasSource)
        {
            g.setColour (brand::textTertiary);
            g.setFont (brand::uiRegular (11.0f));
            g.drawFittedText (fxwin::sourceHint (source, trackIndex), sourceHintBounds,
                              juce::Justification::topLeft, 2);

            g.setColour (brand::textSecondary);
            g.setFont (brand::uiRegular (11.0f));
            g.drawText (fxwin::chainCaption (source, chainCount), chainCaptionBounds,
                        juce::Justification::centredLeft, true);
        }
        else
        {
            g.setColour (brand::textSecondary);
            g.setFont (brand::uiRegular (11.0f));
            g.drawText (tr (TextKey::Fx_Chain), chainCaptionBounds, juce::Justification::centredLeft, true);
        }

        // Clip counter chip (painted; only in Clip mode).
        if (source == fxwin::Source::Clip && hasTrack)
        {
            const int count = isClipResolved() ? chainCount : 0;
            const bool atLimit = fxwin::isAtClipLimit (count);
            g.setColour (brand::bgElevated);
            g.fillRoundedRectangle (counterBounds.toFloat(), 4.0f);
            g.setColour (atLimit ? brand::warning : brand::textSecondary);
            g.setFont (brand::uiMedium (10.0f));
            g.drawText (fxwin::counterText (count), counterBounds,
                        juce::Justification::centred, true);
        }

        const auto state = currentPanelState();
        const auto* entry = selectedEntry();

        // Right header: name + badge (the Open in window button is a child).
        if (entry != nullptr && hasSource)
        {
            auto nameArea = rightHeaderBounds;

            if (openInWindowButton.isVisible())
                nameArea.setRight (openInWindowButton.getX() - 8);

            // P2-2d: the view-chip pair also occupies the header's left part of the
            // right edge; the name never runs under the chips.
            const int chipsLeft = ! viewEditorChipBounds.isEmpty()
                                      ? viewEditorChipBounds.getX()
                                      : (! viewAutomationChipBounds.isEmpty()
                                             ? viewAutomationChipBounds.getX()
                                             : nameArea.getRight());

            if (! viewEditorChipBounds.isEmpty() || ! viewAutomationChipBounds.isEmpty())
                nameArea.setRight (juce::jmin (nameArea.getRight(), chipsLeft - 8));

            const auto badgeFont = brand::uiMedium (10.0f);
            const auto badgeWidth = juce::GlyphArrangement::getStringWidthInt (badgeFont,
                                                                               entry->badge) + 20;
            const auto badgeHeight = 16;
            const auto selectedSceneKind = selectedSceneBadgeKind();
            const auto sceneText = scenebadge::label (selectedSceneKind);
            const auto sceneWidth = sceneText.isEmpty()
                                        ? 0
                                        : juce::GlyphArrangement::getStringWidthInt (badgeFont,
                                                                                     sceneText)
                                              + 14;
            const auto sceneSlot = sceneWidth > 0 ? sceneWidth + 6 : 0;
            const auto nameFont = brand::uiSemiBold (12.0f);
            const auto maxNameWidth = juce::jmax (
                0, nameArea.getWidth() - badgeWidth - sceneSlot - 8);
            const auto nameWidth = juce::jmin (maxNameWidth,
                                               juce::GlyphArrangement::getStringWidthInt (nameFont,
                                                                                          entry->label));

            g.setFont (nameFont);
            g.setColour (brand::textPrimary);
            g.drawText (entry->label, nameArea.getX(), nameArea.getY(), maxNameWidth,
                        nameArea.getHeight(), juce::Justification::centredLeft, true);

            const auto badgeX = juce::jmin (nameArea.getRight() - badgeWidth - sceneSlot,
                                            nameArea.getX() + nameWidth + 8);
            const auto badgeRect = juce::Rectangle<int> (badgeX,
                                                         rightHeaderBounds.getCentreY()
                                                             - badgeHeight / 2,
                                                         badgeWidth, badgeHeight);

            g.setColour (entry->missing ? brand::warning.withAlpha (0.22f) : brand::bgElevated);
            g.fillRoundedRectangle (badgeRect.toFloat(), 3.0f);
            g.setColour (entry->missing ? brand::warning : brand::textSecondary);
            g.setFont (badgeFont);
            g.drawText (entry->badge, badgeRect, juce::Justification::centred, true);

            if (sceneWidth > 0)
            {
                const auto sceneRect = juce::Rectangle<int> (
                    juce::jmin (nameArea.getRight() - sceneWidth, badgeRect.getRight() + 6),
                    rightHeaderBounds.getCentreY() - badgeHeight / 2, sceneWidth, badgeHeight);
                rightSceneBadgeBounds = sceneRect;
                juce::Colour background = brand::bgElevated;
                juce::Colour sceneColour = brand::textSecondary;

                if (selectedSceneKind == scenebadge::Kind::missingInScene)
                {
                    background = brand::warning.withAlpha (0.22f);
                    sceneColour = brand::warning;
                }
                else if (selectedSceneKind == scenebadge::Kind::addedByThisScene)
                {
                    background = brand::accentMuted;
                    sceneColour = brand::accent;
                }

                g.setColour (background);
                g.fillRoundedRectangle (sceneRect.toFloat(), 3.0f);
                g.setColour (sceneColour);
                g.setFont (badgeFont);
                g.drawFittedText (sceneText, sceneRect, juce::Justification::centred, 1);
            }

            // P2-2d: `[Editor][Automation]` view chips for external effects.
            const auto drawViewChip = [&] (juce::Rectangle<int> chip, TextKey key, bool on)
            {
                if (chip.isEmpty())
                    return;

                g.setColour (on ? brand::accentMuted : brand::bgTertiary);
                g.fillRoundedRectangle (chip.toFloat(), 3.0f);
                g.setColour (on ? brand::borderFocus : brand::border);
                g.drawRoundedRectangle (chip.toFloat().reduced (0.5f), 3.0f, 1.0f);
                g.setColour (on ? brand::textPrimary : brand::textSecondary);
                g.setFont (brand::uiMedium (11.0f));
                g.drawText (tr (key), chip, juce::Justification::centred, true);
            };

            if (selectedExternalSupportsAutomation())
            {
                drawViewChip (viewEditorChipBounds, TextKey::Auto_FxViewEditor,
                              ! showingExternalAutomation());
                drawViewChip (viewAutomationChipBounds, TextKey::Auto_FxViewAutomation,
                              showingExternalAutomation());
            }
        }

        const auto footer = fxwin::footerText (state);

        if (footer.isNotEmpty())
        {
            g.setColour (brand::textTertiary);
            g.setFont (brand::uiRegular (11.0f));
            g.drawText (footer, rightFooterBounds, juce::Justification::centredLeft, true);
        }

        // P2-2d: in the external `Automation` view the right content is the row
        // viewport (a child); no editor/state card is painted underneath it.
        if (showingExternalAutomation())
            return;

        // P0-1: the embedded editor does not fit the viewport — it is hidden and
        // this card explains why (Open in window stays available in the header).
        if (state == fxwin::PanelState::EmbeddedEditor && ! editorHostFits)
        {
            const auto card = cardBounds;

            if (! card.isEmpty())
            {
                g.setColour (brand::bgTertiary);
                g.fillRoundedRectangle (card.toFloat(), 6.0f);
                g.setColour (brand::border);
                g.drawRoundedRectangle (card.toFloat().reduced (0.5f), 6.0f, 1.0f);

                auto inner = card.reduced (16, 14);
                g.setColour (brand::textPrimary);
                g.setFont (brand::uiMedium (12.0f));
                g.drawText (fxwin::editorTooLargeTitle (editorNativeWidth, editorNativeHeight),
                            inner.removeFromTop (22), juce::Justification::centredLeft, true);
                inner.removeFromTop (6);
                g.setColour (brand::textSecondary);
                g.setFont (brand::uiRegular (12.0f));
                g.drawFittedText (fxwin::editorTooLargeBody(), inner,
                                  juce::Justification::topLeft, 3);
            }

            return;
        }

        if (state == fxwin::PanelState::Builtin || state == fxwin::PanelState::EmbeddedEditor)
            return;

        const auto title = state == fxwin::PanelState::EditorError
                               ? (editorErrorText.isNotEmpty() ? editorErrorText
                                                               : fxwin::panelTitle (state, source))
                               : fxwin::panelTitle (state, source);
        const auto body = fxwin::panelBody (state);

        if (! fxwin::panelIsCard (state))
        {
            auto area = rightContentBounds.reduced (16);
            const int titleH = 20;
            const int bodyH = body.isNotEmpty() ? 36 : 0;
            area = area.withSizeKeepingCentre (area.getWidth(), titleH + bodyH);

            g.setColour (state == fxwin::PanelState::Missing ? brand::warning
                                                             : brand::textPrimary);
            g.setFont (brand::uiMedium (12.0f));
            g.drawText (title, area.removeFromTop (titleH), juce::Justification::centred, true);

            if (bodyH > 0)
            {
                g.setColour (brand::textSecondary);
                g.setFont (brand::uiRegular (12.0f));
                g.drawFittedText (body, area, juce::Justification::centred, 2);
            }

            return;
        }

        const auto card = cardBounds;

        if (card.getWidth() <= 0 || card.getHeight() <= 0)
            return;

        g.setColour (brand::bgTertiary);
        g.fillRoundedRectangle (card.toFloat(), 6.0f);
        g.setColour (brand::border);
        g.drawRoundedRectangle (card.toFloat().reduced (0.5f), 6.0f, 1.0f);

        auto inner = card.reduced (16, 14);
        auto titleRow = inner.removeFromTop (22);

        g.setColour (state == fxwin::PanelState::Missing ? brand::warning : brand::textPrimary);
        g.setFont (brand::uiMedium (12.0f));
        g.drawText (title, titleRow, juce::Justification::centredLeft, true);

        inner.removeFromTop (6);

        auto bodyText = body;

        if (state == fxwin::PanelState::EditorError && editorErrorText.isNotEmpty()
            && editorErrorText != title)
            bodyText = editorErrorText;

        if (bodyText.isNotEmpty())
        {
            g.setColour (brand::textSecondary);
            g.setFont (brand::uiRegular (12.0f));
            g.drawFittedText (bodyText, inner, juce::Justification::topLeft, 4);
        }
    }

    void FxPanel::paintOverChildren (juce::Graphics& g)
    {
        if (! locked)
            return;

        g.setColour (brand::bgWindow.withAlpha (0.60f));
        g.fillRect (contentWholeBounds);

        g.setColour (brand::textPrimary);
        g.setFont (brand::uiMedium (12.0f));
        g.drawText (fxwin::busyText(), contentWholeBounds, juce::Justification::centred, true);

        // The busy scrim replaces the ordinary status line.
        g.setColour (brand::bgPanel);
        g.fillRect (statusBounds);
        g.setColour (brand::textPrimary);
        g.setFont (brand::uiMedium (12.0f));
        g.drawText (fxwin::busyText(), statusBounds, juce::Justification::centredLeft, true);
    }

    void FxPanel::resized()
    {
        auto area = getLocalBounds().reduced (14);
        titleBounds = area.removeFromTop (fxwin::titleHeight);

        // Title row: source chips + clip combo + counter live in the right strip;
        // the strip is removed from the row's RIGHT edge so the painted title can
        // never run underneath the controls.
        {
            const auto layout = fxwin::layoutTitleRow (titleBounds, source);
            titleTextBounds = layout.titleText;
            trackChip.setBounds (layout.trackChip);
            clipChip.setBounds (layout.clipChip);
            masterChip.setBounds (layout.masterChip);
            clipBox.setBounds (layout.clipBox);
            counterBounds = layout.counter;
        }

        auto bottom = area.removeFromBottom (fxwin::bottomZoneHeight);
        area.removeFromBottom (8);
        contentWholeBounds = getLocalBounds().reduced (14);
        contentWholeBounds.removeFromTop (fxwin::titleHeight);
        contentWholeBounds.removeFromBottom (fxwin::bottomZoneHeight);
        editorBlocker.setBounds (contentWholeBounds);

        // Bottom zone: two action rows + status centred vertically in its 124 px.
        {
            const int rowsHeight = fxwin::actionRowHeight + 6 + fxwin::actionRowHeight + 8
                                   + fxwin::statusHeight;
            const int topPad = juce::jmax (0, (bottom.getHeight() - rowsHeight) / 2);
            auto rows = bottom.withTrimmedTop (topPad);

            auto actionRow = rows.removeFromTop (fxwin::actionRowHeight);
            auto row = actionRow;
            builtinBox.setBounds (row.removeFromLeft (240).withSizeKeepingCentre (240, 28));
            row.removeFromLeft (8);
            addBuiltinButton.setBounds (row.removeFromLeft (112).withSizeKeepingCentre (112, 28));
            row.removeFromLeft (8);
            addPluginButton.setBounds (row.removeFromLeft (112).withSizeKeepingCentre (112, 28));
            row.removeFromLeft (8);
            bypassButton.setBounds (row.removeFromLeft (92).withSizeKeepingCentre (92, 28));

            closeButton.setBounds (row.removeFromRight (84).withSizeKeepingCentre (84, 28));
            row.removeFromRight (8);
            removeButton.setBounds (row.removeFromRight (92).withSizeKeepingCentre (92, 28));

            rows.removeFromTop (6);
            auto transferRow = rows.removeFromTop (fxwin::actionRowHeight);
            auto transfer = transferRow;

            auto placeTransfer = [&transfer] (BrandButton& button)
            {
                const int width = juce::jmin (button.getPreferredWidth(),
                                              juce::jmax (0, transfer.getWidth()));
                button.setBounds (transfer.removeFromLeft (width)
                                      .withSizeKeepingCentre (width, 28));

                if (transfer.getWidth() > 0)
                    transfer.removeFromLeft (8);
            };

            placeTransfer (copySettingsButton);
            placeTransfer (pasteSettingsButton);
            placeTransfer (copyChainButton);
            placeTransfer (pasteChainButton);
            placeTransfer (trackTransferButton);

            rows.removeFromTop (8);
            statusBounds = rows.removeFromTop (fxwin::statusHeight);
            statusLabel.setBounds (statusBounds);
        }

        auto left = area.removeFromLeft (fxwin::chainColumnWidth);
        area.removeFromLeft (10);
        rightBounds = area;

        {
            auto leftContent = left;
            sourceHintBounds = leftContent.removeFromTop (30);
            auto captionRow = leftContent.removeFromTop (18);
            chainCaptionBounds = captionRow;

            if (source == fxwin::Source::Master)
            {
                auto btnRow = captionRow.removeFromRight (96);
                moveDownButton.setBounds (btnRow.removeFromRight (46)
                                              .withSizeKeepingCentre (46, 18));
                btnRow.removeFromRight (4);
                moveUpButton.setBounds (btnRow.removeFromRight (46)
                                            .withSizeKeepingCentre (46, 18));
                chainCaptionBounds = captionRow;
            }

            leftContent.removeFromTop (4);
            chainListBounds = leftContent;
            chainList.setBounds (chainListBounds);
        }

        {
            auto r = rightBounds;
            rightHeaderBounds = r.removeFromTop (fxwin::rightHeaderHeight);
            {
                auto headerRow = rightHeaderBounds;
                openInWindowButton.setBounds (
                    headerRow.removeFromRight (openInWindowWidth)
                        .withSizeKeepingCentre (openInWindowWidth, 24));

                // P2-2d: `[Editor][Automation]` view chips (external Track/Master
                // effect, not missing/instrument), left of `Open in window` (8 gap).
                viewEditorChipBounds = {};
                viewAutomationChipBounds = {};

                if (selectedExternalSupportsAutomation())
                {
                    const auto chipFont = brand::uiMedium (11.0f);
                    const auto editorW = juce::GlyphArrangement::getStringWidthInt (
                                             chipFont, tr (TextKey::Auto_FxViewEditor))
                                         + 16;
                    const auto automationW = juce::GlyphArrangement::getStringWidthInt (
                                                 chipFont, tr (TextKey::Auto_FxViewAutomation))
                                             + 16;
                    headerRow.removeFromRight (8);
                    viewAutomationChipBounds =
                        headerRow.removeFromRight (automationW)
                            .withSizeKeepingCentre (automationW, 20);
                    headerRow.removeFromRight (4);
                    viewEditorChipBounds =
                        headerRow.removeFromRight (editorW).withSizeKeepingCentre (editorW, 20);
                }
            }

            rightFooterBounds = r.removeFromBottom (fxwin::footerHeight);
            rightContentBounds = r;
        }

        paramViewport.setBounds (rightContentBounds);
        editorViewport.setBounds (rightContentBounds);

        const auto state = currentPanelState();
        cardBounds = rightContentBounds.reduced (10);

        if (state == fxwin::PanelState::SeparateWindow)
        {
            auto btnRow = cardBounds.reduced (16, 14).removeFromBottom (28);
            embedButton.setBounds (btnRow.removeFromRight (92).withSizeKeepingCentre (92, 28));
            btnRow.removeFromRight (editorButtonGap);
            bringToFrontButton.setBounds (
                btnRow.removeFromRight (124).withSizeKeepingCentre (124, 28));
        }
        else if (state == fxwin::PanelState::EditorError)
        {
            auto btnRow = cardBounds.reduced (16, 14).removeFromBottom (28);
            retryButton.setBounds (btnRow.removeFromRight (84).withSizeKeepingCentre (84, 28));
        }

        if (showingExternalAutomation())
        {
            const int contentWidth = juce::jmax (120, paramViewport.getMaximumVisibleWidth());
            const int contentHeight =
                externalParamRows.empty()
                    ? juce::jmax (40, paramViewport.getHeight() - 2)
                    : (int) externalParamRows.size() * ExternalParamRow::rowHeight;
            paramContent.setSize (contentWidth, contentHeight);
            paramsHint.setBounds (0, 8, contentWidth, juce::jmin (60, contentHeight));

            for (int i = 0; i < (int) externalParamRows.size(); ++i)
                if (externalParamRows[(size_t) i] != nullptr)
                    externalParamRows[(size_t) i]->setBounds (
                        0, i * ExternalParamRow::rowHeight, contentWidth,
                        ExternalParamRow::rowHeight);
        }
        else if (state == fxwin::PanelState::Builtin)
        {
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

        if (state == fxwin::PanelState::EmbeddedEditor && ! showingExternalAutomation())
            layoutEditorHost();

        editorBlocker.setBounds (contentWholeBounds);

        if (picker != nullptr)
            picker->setBounds (getLocalBounds());
    }

    void FxPanel::layoutEditorHost()
    {
        if (layingOutEditor)
            return;

        auto* editor = embeddedEditor.getComponent();

        if (editor == nullptr)
        {
            editorHostFits = true;
            editorNativeWidth = 0;
            editorNativeHeight = 0;
            return;
        }

        const juce::ScopedValueSetter<bool> guard (layingOutEditor, true);

        // P0-1: hide the foreign (possibly native) view IMMEDIATELY, before the fit
        // check. A native VST3/AU view is not clipped by our Viewport, so a partially
        // visible editor must never survive a resize / key change.
        editor->setVisible (false);
        editorViewport.setVisible (false);

        auto* editorComponent = dynamic_cast<te::Plugin::EditorComponent*> (editor);

        fxwin::EditorHostLayout layout;

        for (int pass = 0; pass < 2; ++pass)
        {
            const int viewportWidth = juce::jmax (0, editorViewport.getMaximumVisibleWidth());
            const int viewportHeight = juce::jmax (0, editorViewport.getMaximumVisibleHeight());

            const auto* constrainer = editorComponent != nullptr
                                          ? editorComponent->getBoundsConstrainer()
                                          : nullptr;
            const bool resizable = editorComponent != nullptr
                                   && editorComponent->isEditorResizable()
                                   && constrainer != nullptr;

            int minW = 0, minH = 0, maxW = 0, maxH = 0;

            if (resizable && constrainer != nullptr)
            {
                minW = constrainer->getMinimumWidth();
                minH = constrainer->getMinimumHeight();
                maxW = constrainer->getMaximumWidth();
                maxH = constrainer->getMaximumHeight();
            }

            layout = fxwin::layoutEditorHost (
                viewportWidth, viewportHeight, editor->getWidth(), editor->getHeight(),
                resizable, minW, minH, maxW, maxH, fxwin::editorInset);

            editorContainer.setSize (layout.containerWidth, layout.containerHeight);

            const juce::Rectangle<int> editorBounds (layout.editorX, layout.editorY,
                                                     layout.editorWidth, layout.editorHeight);
            editor->setBounds (editorBounds);
            editorContainer.setEditorFrame (layout.fit ? editorBounds
                                                       : juce::Rectangle<int>());
        }

        editorNativeWidth = layout.editorWidth;
        editorNativeHeight = layout.editorHeight;
        editorHostFits = layout.fit;

        const auto presentation = fxwin::presentEditorHost (true, layout);
        const bool showEditor = presentation.editorVisible && ! showingExternalAutomation();
        editor->setVisible (showEditor);
        editorViewport.setVisible (showEditor);
        editorContainer.repaint();
        repaint();
    }

    //==============================================================================
    // Window resize (edge/corner) and keyboard
    int FxPanel::edgesAt (juce::Point<int> position) const noexcept
    {
        return overlaywin::hitEdges (getLocalBounds(), position);
    }

    bool FxPanel::isTitleDragPoint (juce::Point<int> position) const noexcept
    {
        // The title text area is the exposed (empty) part of the title row: the
        // right-hand control strip (chips / clip combo / counter) is excluded.
        return overlaywin::hitTitle (titleTextBounds, position);
    }

    void FxPanel::cancelWindowGesture()
    {
        bool cancelledSomething = false;

        if (resizing)
        {
            resizing = false;
            cancelledSomething = true;

            if (onResizeRequest != nullptr)
                onResizeRequest (resizeStartX, resizeStartY, resizeStartWidth,
                                 resizeStartHeight, false, true);
        }

        titleDragPending = false;

        if (titleDragActive)
        {
            titleDragActive = false;
            cancelledSomething = true;

            if (onMoveEnd != nullptr)
                onMoveEnd (true);
        }

        if (cancelledSomething)
            setMouseCursor (juce::MouseCursor::NormalCursor);
    }

    juce::MouseCursor FxPanel::cursorForEdges (int edges) noexcept
    {
        const bool left = (edges & overlaywin::edgeLeft) != 0;
        const bool right = (edges & overlaywin::edgeRight) != 0;
        const bool top = (edges & overlaywin::edgeTop) != 0;
        const bool bottom = (edges & overlaywin::edgeBottom) != 0;

        if ((left && top) || (right && bottom))
            return juce::MouseCursor::TopLeftCornerResizeCursor;

        if ((right && top) || (left && bottom))
            return juce::MouseCursor::TopRightCornerResizeCursor;

        if (left || right)
            return juce::MouseCursor::LeftRightResizeCursor;

        if (top || bottom)
            return juce::MouseCursor::UpDownResizeCursor;

        return juce::MouseCursor::NormalCursor;
    }

    void FxPanel::mouseMove (const juce::MouseEvent& e)
    {
        if (locked)
        {
            setMouseCursor (juce::MouseCursor::NormalCursor);
            return;
        }

        const auto position = e.getPosition();

        if (statusBounds.contains (position) && statusLabel.getTooltip().isNotEmpty())
        {
            setTooltip (statusLabel.getTooltip());
        }
        else if (lastSceneModeForChip && sceneChipBounds.contains (position))
        {
            setTooltip (tr (TextKey::Marker_SwitchScenesTooltip));
        }
        else if (! rightSceneBadgeBounds.isEmpty()
                 && rightSceneBadgeBounds.contains (position))
        {
            const auto kind = selectedSceneBadgeKind();
            setTooltip (kind == scenebadge::Kind::none ? juce::String()
                                                       : scenebadge::tooltip (kind));
        }
        else
        {
            setTooltip ({});
        }

        if (titleDragActive)
        {
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);
            return;
        }

        const int edges = edgesAt (e.getPosition());

        if (edges != 0)
            setMouseCursor (cursorForEdges (edges));
        else if (isTitleDragPoint (e.getPosition()))
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        else
            setMouseCursor (juce::MouseCursor::NormalCursor);
    }

    void FxPanel::mouseExit (const juce::MouseEvent&)
    {
        if (! resizing && ! titleDragActive)
            setMouseCursor (juce::MouseCursor::NormalCursor);
    }

    void FxPanel::mouseDown (const juce::MouseEvent& e)
    {
        if (locked || resizing || titleDragActive)
            return;

        // P2-2d: external effect view chips (`[Editor][Automation]`).
        if (selectedExternalSupportsAutomation() && ! locked)
        {
            if (! viewEditorChipBounds.isEmpty()
                && viewEditorChipBounds.contains (e.getPosition()))
            {
                setExternalAutomationView (false);
                return;
            }

            if (! viewAutomationChipBounds.isEmpty()
                && viewAutomationChipBounds.contains (e.getPosition()))
            {
                setExternalAutomationView (true);
                return;
            }
        }

        const int edges = edgesAt (e.getPosition());

        if (edges != 0)
        {
            resizing = true;
            resizeEdges = edges;
            resizeStartX = getX();
            resizeStartY = getY();
            resizeStartWidth = getWidth();
            resizeStartHeight = getHeight();
            resizeStartScreenPos = e.getScreenPosition();
            setMouseCursor (cursorForEdges (resizeEdges));
            grabKeyboardFocus();
            return;
        }

        if (isTitleDragPoint (e.getPosition()))
        {
            titleDragPending = true;
            titleDragActive = false;
            titleDragStartScreenPos = e.getScreenPosition();
            grabKeyboardFocus();
        }
    }

    void FxPanel::mouseDrag (const juce::MouseEvent& e)
    {
        if (resizing)
        {
            const auto screen = e.getScreenPosition();
            const int dx = screen.x - resizeStartScreenPos.x;
            const int dy = screen.y - resizeStartScreenPos.y;

            const auto resized = overlaywin::resizeBy (
                { resizeStartX, resizeStartY, resizeStartWidth, resizeStartHeight },
                resizeEdges, dx, dy, fxwin::minWidth, fxwin::minHeight);

            if (onResizeRequest != nullptr)
                onResizeRequest (resized.x, resized.y, resized.width, resized.height, false,
                                 false);

            return;
        }

        if (! titleDragPending && ! titleDragActive)
            return;

        const auto screen = e.getScreenPosition();

        if (! titleDragActive)
        {
            if (std::abs (screen.x - titleDragStartScreenPos.x) < overlaywin::dragThreshold
                && std::abs (screen.y - titleDragStartScreenPos.y) < overlaywin::dragThreshold)
                return;

            titleDragActive = true;
            titleDragPending = false;
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);

            if (onMoveBegin != nullptr)
                onMoveBegin();
        }

        if (onMoveDrag != nullptr)
            onMoveDrag (screen.x - titleDragStartScreenPos.x,
                        screen.y - titleDragStartScreenPos.y);
    }

    void FxPanel::mouseUp (const juce::MouseEvent& e)
    {
        if (resizing)
        {
            resizing = false;

            if (onResizeRequest != nullptr)
                onResizeRequest (getX(), getY(), getWidth(), getHeight(), true, false);

            setMouseCursor (edgesAt (e.getPosition()) != 0
                                ? cursorForEdges (edgesAt (e.getPosition()))
                                : juce::MouseCursor::NormalCursor);
            return;
        }

        if (titleDragActive)
        {
            titleDragActive = false;
            titleDragPending = false;

            if (onMoveEnd != nullptr)
                onMoveEnd (false);
        }
        else
        {
            titleDragPending = false;
        }
    }

    bool FxPanel::keyPressed (const juce::KeyPress& key)
    {
        if (picker != nullptr && picker->isVisible())
            return picker->handleKey (key);

        if (ownsEmbeddedEditorFocus())
            return false;

        if (key.getKeyCode() == juce::KeyPress::escapeKey
            && (titleDragActive || titleDragPending || resizing))
        {
            cancelWindowGesture();
            return true;
        }

        if (key.getKeyCode() == juce::KeyPress::escapeKey && ! locked)
        {
            if (onClose != nullptr)
                onClose();

            return true;
        }

        return false;
    }

    //==============================================================================
    // Clip list interaction is intentionally not editable through Session here.

#if RRS_STUDIO_TEST_HOOKS
    std::vector<FxPanel::ParamDisplayInfo> FxPanel::getDisplayedParametersForTest() const
    {
        std::vector<ParamDisplayInfo> displayed;
        displayed.reserve (paramRows.size());

        for (const auto& row : paramRows)
            if (row != nullptr)
                displayed.push_back ({ row->getParamKey(), row->getRawValue(),
                                       row->getDefaultRaw() });

        return displayed;
    }

    std::vector<int> FxPanel::getSceneBadgeKindsForTest() const
    {
        std::vector<int> kinds;
        kinds.reserve (sceneBadgeKinds.size());

        for (auto kind : sceneBadgeKinds)
            kinds.push_back ((int) kind);

        return kinds;
    }

    std::vector<FxPanel::AutomationRowInfo> FxPanel::getAutomationRowsForTest() const
    {
        std::vector<AutomationRowInfo> out;

        for (const auto& row : paramRows)
        {
            if (row == nullptr)
                continue;

            AutomationRowInfo info;
            info.paramID = row->getParamKey();
            info.name = row->getParamKey();
            info.external = false;
            info.hasBadge = row->hasAutomationBadge();
            info.armed = row->isAutomationArmed();
            info.writing = row->isAutomationWriting();
            info.masterNoWrite = row->isMasterNoWrite();

            pluginparam::Target target;

            if (builtinAutomationTargetForParam (info.paramID, target))
            {
                session.nativeToNormalisedPluginParameter (target, row->getRawValue(),
                                                           info.normalisedValue);
                info.readout = session.formatPluginParameterValue (target,
                                                                   info.normalisedValue);
            }

            out.push_back (std::move (info));
        }

        for (const auto& row : externalParamRows)
        {
            if (row == nullptr)
                continue;

            AutomationRowInfo info;
            info.paramID = row->getParamId();
            info.name = row->getDisplayLabel();
            info.external = true;
            info.hasBadge = row->hasAutomationBadge();
            info.armed = row->isAutomationArmed();
            info.writing = row->isAutomationWriting();
            info.masterNoWrite = source == fxwin::Source::Master && info.hasBadge;
            info.normalisedValue = row->getDisplayedValue();
            info.readout = row->getReadout();
            out.push_back (std::move (info));
        }

        return out;
    }

    bool FxPanel::triggerAutomationBadgeForTest (const juce::String& paramID)
    {
        for (auto& row : paramRows)
            if (row != nullptr && row->getParamKey() == paramID && row->hasAutomationBadge())
            {
                if (row->onAutoClick != nullptr)
                    row->onAutoClick();

                return true;
            }

        for (auto& row : externalParamRows)
            if (row != nullptr && row->getParamId() == paramID && row->hasAutomationBadge())
            {
                if (row->onAutoClick != nullptr)
                    row->onAutoClick();

                return true;
            }

        return false;
    }

    bool FxPanel::beginRowGestureForTest (const juce::String& paramID)
    {
        for (auto& row : paramRows)
            if (row != nullptr && row->getParamKey() == paramID)
            {
                if (row->onGestureStart != nullptr)
                    row->onGestureStart();

                return true;
            }

        for (auto& row : externalParamRows)
            if (row != nullptr && row->getParamId() == paramID)
            {
                if (row->onGestureStart != nullptr)
                    row->onGestureStart();

                return true;
            }

        return false;
    }

    void FxPanel::updateRowGestureForTest (const juce::String& paramID, float value)
    {
        for (auto& row : paramRows)
            if (row != nullptr && row->getParamKey() == paramID)
            {
                if (row->onLiveValue != nullptr)
                    row->onLiveValue (value);

                return;
            }

        for (auto& row : externalParamRows)
            if (row != nullptr && row->getParamId() == paramID)
            {
                if (row->onLiveValue != nullptr)
                    row->onLiveValue (value);

                return;
            }
    }

    void FxPanel::endRowGestureForTest (const juce::String& paramID)
    {
        for (auto& row : paramRows)
            if (row != nullptr && row->getParamKey() == paramID)
            {
                if (row->onGestureEnd != nullptr)
                    row->onGestureEnd();

                return;
            }

        for (auto& row : externalParamRows)
            if (row != nullptr && row->getParamId() == paramID)
            {
                if (row->onGestureEnd != nullptr)
                    row->onGestureEnd();

                return;
            }
    }

    void FxPanel::selectChainRowForTest (int row)
    {
        if (row < 0 || row >= (int) entries.size())
            return;

        selectedRow = row;
        refresh();
    }

    bool FxPanel::hasExternalViewChipsForTest() const
    {
        return selectedExternalSupportsAutomation();
    }

    void FxPanel::setExternalAutomationViewForTest (bool automation)
    {
        setExternalAutomationView (automation);
    }
#endif
} // namespace rrs
