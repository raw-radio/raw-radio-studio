// raw-radio-studio — small modal dialogs for plugin settings/chain transfer (P3-3).
//
// Header-only, styled like TrackSelectDialog:
//   * TrackPickDialog   — choose a single target track (cross-track paste/apply),
//   * RegionApplyDialog — choose the source plugin/chain of the CURRENT mix and
//                         the target regions.
// Modal top-level juce::DialogWindow (one deviation from UX §8.5 child+scrim —
// documented in the hand-off); Esc cancels, Enter confirms a valid selection.
// All visible strings come from the UiText catalog.

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <vector>

#include "ui/BrandButton.h"
#include "ui/BrandColours.h"
#include "ui/BrandFonts.h"
#include "ui/UiText.h"

namespace rrs
{
    //==============================================================================
    /** Pick one target track (radio list; the current source track can be disabled). */
    class TrackPickDialog final : public juce::Component
    {
    public:
        TrackPickDialog (const juce::String& titleText, const juce::StringArray& trackLabels,
                         int initialIndex, int disabledIndex = -1)
            : title (titleText)
        {
            for (int i = 0; i < trackLabels.size(); ++i)
            {
                auto* toggle = toggles.add (new juce::ToggleButton (trackLabels[i]));
                toggle->setRadioGroupId (3111);
                toggle->setWantsKeyboardFocus (false);

                if (i == disabledIndex)
                {
                    toggle->setEnabled (false);
                }
                else
                {
                    toggle->onClick = [this, toggle]
                    {
                        if (toggle->getToggleState())
                            updateOkEnabled();
                    };
                    toggle->setToggleState (i == initialIndex, juce::dontSendNotification);
                }

                addAndMakeVisible (toggle);
            }

            okButton.onClick = [this] { accept(); };
            cancelButton.onClick = [this] { dismiss(); };
            okButton.setWantsKeyboardFocus (false);
            cancelButton.setWantsKeyboardFocus (false);
            addAndMakeVisible (okButton);
            addAndMakeVisible (cancelButton);
            setWantsKeyboardFocus (true);
            setSize (420, juce::jmax (130, 112 + juce::jmax (1, trackLabels.size()) * 24));
            updateOkEnabled();
        }

        void visibilityChanged() override
        {
            if (isVisible())
                grabKeyboardFocus();
        }

        std::function<void (int trackIndex)> onAccept;

        int selectedIndex() const
        {
            for (int i = 0; i < toggles.size(); ++i)
                if (toggles[i] != nullptr && toggles[i]->getToggleState()
                    && toggles[i]->isEnabled())
                    return i;

            return -1;
        }

        bool keyPressed (const juce::KeyPress& key) override
        {
            if (key.getKeyCode() == juce::KeyPress::escapeKey)
            {
                dismiss();
                return true;
            }

            if (key.getKeyCode() == juce::KeyPress::returnKey)
            {
                if (selectedIndex() >= 0)
                    accept();

                return true;
            }

            return false;
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (brand::bgPanel);
            g.setColour (brand::textPrimary);
            g.setFont (brand::uiMedium (13.0f));
            g.drawText (title, getLocalBounds().reduced (12, 8).removeFromTop (20),
                        juce::Justification::centredLeft, true);
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (12);
            area.removeFromTop (24);
            auto buttons = area.removeFromBottom (30);
            cancelButton.setBounds (buttons.removeFromRight (80));
            buttons.removeFromRight (8);
            okButton.setBounds (buttons.removeFromRight (80));
            area.removeFromBottom (8);

            for (auto* toggle : toggles)
                if (toggle != nullptr)
                    toggle->setBounds (area.removeFromTop (24));
        }

    private:
        void updateOkEnabled()
        {
            okButton.setEnabled (selectedIndex() >= 0);
        }

        void accept()
        {
            const auto index = selectedIndex();

            if (index < 0)
                return;

            auto callback = onAccept;
            dismiss();

            if (callback != nullptr)
                callback (index);
        }

        void dismiss()
        {
            if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
                window->exitModalState (0);
        }

        juce::String title;
        juce::OwnedArray<juce::ToggleButton> toggles;
        BrandButton okButton { tr (TextKey::Common_Ok), BrandButton::Style::Primary };
        BrandButton cancelButton { tr (TextKey::Common_Cancel) };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TrackPickDialog)
    };

    //==============================================================================
    /** Pick a source (plugin or chain scope of the current mix) and target regions. */
    class RegionApplyDialog final : public juce::Component
    {
    public:
        RegionApplyDialog (const juce::String& titleText, const juce::String& hintText,
                           const juce::StringArray& sourceLabels,
                           const juce::StringArray& targetLabels,
                           const std::vector<bool>& initialSelection = {})
            : title (titleText), hint (hintText)
        {
            for (int i = 0; i < sourceLabels.size(); ++i)
                sourceBox.addItem (sourceLabels[i], i + 1);

            if (sourceBox.getNumItems() > 0)
                sourceBox.setSelectedId (1, juce::dontSendNotification);
            else
                sourceBox.setEnabled (false);

            sourceBox.onChange = [this] { updateApplyEnabled(); };
            sourceBox.setWantsKeyboardFocus (false);

            for (int i = 0; i < targetLabels.size(); ++i)
            {
                auto* toggle = toggles.add (new juce::ToggleButton (targetLabels[i]));
                const bool initiallyChecked = i >= (int) initialSelection.size()
                                              || initialSelection[(size_t) i];
                toggle->setToggleState (initiallyChecked, juce::dontSendNotification);
                toggle->setWantsKeyboardFocus (false);
                toggle->onClick = [this] { updateApplyEnabled(); };
                addAndMakeVisible (toggle);
            }

            allButton.onClick = [this] { setAll (true); };
            noneButton.onClick = [this] { setAll (false); };
            applyButton.onClick = [this] { accept(); };
            cancelButton.onClick = [this] { dismiss(); };

            allButton.setWantsKeyboardFocus (false);
            noneButton.setWantsKeyboardFocus (false);
            applyButton.setWantsKeyboardFocus (false);
            cancelButton.setWantsKeyboardFocus (false);

            addAndMakeVisible (sourceBox);
            addAndMakeVisible (allButton);
            addAndMakeVisible (noneButton);
            addAndMakeVisible (applyButton);
            addAndMakeVisible (cancelButton);

            setWantsKeyboardFocus (true);
            setSize (440, juce::jmax (190, 166 + juce::jmax (1, targetLabels.size()) * 24));
            updateApplyEnabled();
        }

        void visibilityChanged() override
        {
            if (isVisible())
                grabKeyboardFocus();
        }

        std::function<void (int sourceIndex, const std::vector<int>& targetIndices)> onAccept;

        int selectedSource() const
        {
            if (sourceBox.getNumItems() <= 0)
                return -1;

            return sourceBox.getSelectedId() - 1;
        }

        std::vector<int> selectedTargets() const
        {
            std::vector<int> selected;

            for (int i = 0; i < toggles.size(); ++i)
                if (toggles[i] != nullptr && toggles[i]->getToggleState())
                    selected.push_back (i);

            return selected;
        }

        void setAll (bool shouldSelect)
        {
            for (auto* toggle : toggles)
                if (toggle != nullptr)
                    toggle->setToggleState (shouldSelect, juce::dontSendNotification);

            updateApplyEnabled();
        }

        bool keyPressed (const juce::KeyPress& key) override
        {
            if (key.getKeyCode() == juce::KeyPress::escapeKey)
            {
                dismiss();
                return true;
            }

            if (key.getKeyCode() == juce::KeyPress::returnKey)
            {
                if (applyButton.isEnabled())
                    accept();

                return true;
            }

            return false;
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (brand::bgPanel);
            g.setColour (brand::textPrimary);
            g.setFont (brand::uiMedium (13.0f));
            g.drawText (title, getLocalBounds().reduced (12, 8).removeFromTop (20),
                        juce::Justification::centredLeft, true);
            g.setColour (brand::textTertiary);
            g.setFont (brand::uiRegular (11.0f));
            g.drawText (hint, getLocalBounds().reduced (12, 8).withTrimmedTop (22).removeFromTop (16),
                        juce::Justification::centredLeft, true);

            if (toggles.isEmpty() && ! listArea.isEmpty())
            {
                g.setColour (brand::textSecondary);
                g.setFont (brand::uiRegular (12.0f));
                g.drawText (tr (TextKey::Marker_ApplyDialogEmpty), listArea,
                            juce::Justification::centred, true);
            }
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (12);
            area.removeFromTop (40);
            sourceBox.setBounds (area.removeFromTop (24));
            area.removeFromTop (8);

            auto buttons = area.removeFromBottom (30);
            cancelButton.setBounds (buttons.removeFromRight (84));
            buttons.removeFromRight (8);
            applyButton.setBounds (buttons.removeFromRight (92));
            buttons.removeFromRight (16);
            allButton.setBounds (buttons.removeFromLeft (64));
            buttons.removeFromLeft (8);
            noneButton.setBounds (buttons.removeFromLeft (64));
            area.removeFromBottom (8);

            listArea = area;

            for (auto* toggle : toggles)
                if (toggle != nullptr)
                    toggle->setBounds (area.removeFromTop (24));
        }

    private:
        void updateApplyEnabled()
        {
            applyButton.setEnabled (selectedSource() >= 0 && ! selectedTargets().empty());
        }

        void accept()
        {
            const auto sourceIndex = selectedSource();
            const auto targets = selectedTargets();

            if (sourceIndex < 0 || targets.empty())
                return;

            auto callback = onAccept;
            dismiss();

            if (callback != nullptr)
                callback (sourceIndex, targets);
        }

        void dismiss()
        {
            if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
                window->exitModalState (0);
        }

        juce::String title;
        juce::String hint;
        juce::Rectangle<int> listArea;
        juce::ComboBox sourceBox;
        juce::OwnedArray<juce::ToggleButton> toggles;
        BrandButton allButton { tr (TextKey::Common_All) };
        BrandButton noneButton { tr (TextKey::Common_None) };
        BrandButton applyButton { tr (TextKey::MixFile_Apply), BrandButton::Style::Primary };
        BrandButton cancelButton { tr (TextKey::Common_Cancel) };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RegionApplyDialog)
    };
} // namespace rrs
