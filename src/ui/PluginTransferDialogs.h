// raw-radio-studio — small modal dialogs for plugin settings/chain transfer (P3-3).
//
// Header-only, styled like TrackSelectDialog:
//   * SourceTrackPickDialog — choose a source plugin/chain + the target track,
//   * RegionApplyDialog     — choose the source plugin/chain + target regions,
//   * TrackPickDialog       — choose a single target track.
// All labels are supplied pre-translated by the caller.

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
    /** Pick one target track (radio list). */
    class TrackPickDialog final : public juce::Component
    {
    public:
        TrackPickDialog (const juce::String& titleText, const juce::StringArray& trackLabels,
                         int initialIndex)
            : title (titleText)
        {
            for (int i = 0; i < trackLabels.size(); ++i)
            {
                auto* toggle = toggles.add (new juce::ToggleButton (trackLabels[i]));
                toggle->setRadioGroupId (3111);
                toggle->setToggleState (i == initialIndex, juce::dontSendNotification);
                addAndMakeVisible (toggle);
            }

            okButton.onClick = [this] { accept(); };
            cancelButton.onClick = [this] { dismiss(); };
            addAndMakeVisible (okButton);
            addAndMakeVisible (cancelButton);
            setSize (420, juce::jmax (130, 112 + juce::jmax (1, trackLabels.size()) * 24));
        }

        std::function<void (int trackIndex)> onAccept;

        int selectedIndex() const
        {
            for (int i = 0; i < toggles.size(); ++i)
                if (toggles[i] != nullptr && toggles[i]->getToggleState())
                    return i;

            return -1;
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (brand::bgPanel);
            g.setColour (brand::textPrimary);
            g.setFont (brand::uiMedium (13.0f));
            g.drawText (title, getLocalBounds().reduced (12, 8).removeFromTop (20),
                        juce::Justification::centredLeft);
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
    /** Pick a source (plugin or chain scope) AND a target track. */
    class SourceTrackPickDialog final : public juce::Component
    {
    public:
        SourceTrackPickDialog (const juce::String& titleText, const juce::String& hintText,
                               const juce::StringArray& sourceLabels,
                               const juce::StringArray& trackLabels, int initialTrack)
            : title (titleText), hint (hintText)
        {
            for (int i = 0; i < sourceLabels.size(); ++i)
                sourceBox.addItem (sourceLabels[i], i + 1);

            if (sourceBox.getNumItems() > 0)
                sourceBox.setSelectedId (1, juce::dontSendNotification);

            for (int i = 0; i < trackLabels.size(); ++i)
            {
                auto* toggle = toggles.add (new juce::ToggleButton (trackLabels[i]));
                toggle->setRadioGroupId (3112);
                toggle->setToggleState (i == initialTrack, juce::dontSendNotification);
                addAndMakeVisible (toggle);
            }

            addAndMakeVisible (sourceBox);
            okButton.onClick = [this] { accept(); };
            cancelButton.onClick = [this] { dismiss(); };
            addAndMakeVisible (okButton);
            addAndMakeVisible (cancelButton);
            setSize (440, juce::jmax (170, 150 + juce::jmax (1, trackLabels.size()) * 24));
        }

        std::function<void (int sourceIndex, int trackIndex)> onAccept;

        int selectedSource() const
        {
            return sourceBox.getSelectedId() - 1;
        }

        int selectedTrack() const
        {
            for (int i = 0; i < toggles.size(); ++i)
                if (toggles[i] != nullptr && toggles[i]->getToggleState())
                    return i;

            return -1;
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (brand::bgPanel);
            g.setColour (brand::textPrimary);
            g.setFont (brand::uiMedium (13.0f));
            g.drawText (title, getLocalBounds().reduced (12, 8).removeFromTop (20),
                        juce::Justification::centredLeft);
            g.setColour (brand::textSecondary);
            g.setFont (brand::uiRegular (11.0f));
            g.drawText (hint, getLocalBounds().reduced (12, 8).withTrimmedTop (22).removeFromTop (16),
                        juce::Justification::centredLeft);
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (12);
            area.removeFromTop (40);
            sourceBox.setBounds (area.removeFromTop (24));
            area.removeFromTop (8);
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
        void accept()
        {
            const auto sourceIndex = selectedSource();
            const auto trackIndex = selectedTrack();

            if (sourceIndex < 0 || trackIndex < 0)
                return;

            auto callback = onAccept;
            dismiss();

            if (callback != nullptr)
                callback (sourceIndex, trackIndex);
        }

        void dismiss()
        {
            if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
                window->exitModalState (0);
        }

        juce::String title;
        juce::String hint;
        juce::ComboBox sourceBox;
        juce::OwnedArray<juce::ToggleButton> toggles;
        BrandButton okButton { tr (TextKey::Common_Ok), BrandButton::Style::Primary };
        BrandButton cancelButton { tr (TextKey::Common_Cancel) };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SourceTrackPickDialog)
    };

    //==============================================================================
    /** Pick a source (plugin or chain scope) and one or more target regions. */
    class RegionApplyDialog final : public juce::Component
    {
    public:
        RegionApplyDialog (const juce::String& titleText, const juce::String& hintText,
                           const juce::StringArray& sourceLabels,
                           const juce::StringArray& targetLabels)
            : title (titleText), hint (hintText)
        {
            for (int i = 0; i < sourceLabels.size(); ++i)
                sourceBox.addItem (sourceLabels[i], i + 1);

            if (sourceBox.getNumItems() > 0)
                sourceBox.setSelectedId (1, juce::dontSendNotification);

            for (int i = 0; i < targetLabels.size(); ++i)
            {
                auto* toggle = toggles.add (new juce::ToggleButton (targetLabels[i]));
                toggle->setToggleState (true, juce::dontSendNotification);
                addAndMakeVisible (toggle);
            }

            allButton.onClick = [this] { setAll (true); };
            noneButton.onClick = [this] { setAll (false); };
            okButton.onClick = [this] { accept(); };
            cancelButton.onClick = [this] { dismiss(); };

            addAndMakeVisible (sourceBox);
            addAndMakeVisible (allButton);
            addAndMakeVisible (noneButton);
            addAndMakeVisible (okButton);
            addAndMakeVisible (cancelButton);

            setSize (480, juce::jmax (190, 166 + juce::jmax (1, targetLabels.size()) * 24));
        }

        std::function<void (int sourceIndex, const std::vector<int>& targetIndices)> onAccept;

        int selectedSource() const
        {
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
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (brand::bgPanel);
            g.setColour (brand::textPrimary);
            g.setFont (brand::uiMedium (13.0f));
            g.drawText (title, getLocalBounds().reduced (12, 8).removeFromTop (20),
                        juce::Justification::centredLeft);
            g.setColour (brand::textSecondary);
            g.setFont (brand::uiRegular (11.0f));
            g.drawText (hint, getLocalBounds().reduced (12, 8).withTrimmedTop (22).removeFromTop (16),
                        juce::Justification::centredLeft);
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (12);
            area.removeFromTop (40);
            sourceBox.setBounds (area.removeFromTop (24));
            area.removeFromTop (8);

            auto buttons = area.removeFromBottom (30);
            cancelButton.setBounds (buttons.removeFromRight (80));
            buttons.removeFromRight (8);
            okButton.setBounds (buttons.removeFromRight (80));
            buttons.removeFromRight (16);
            allButton.setBounds (buttons.removeFromLeft (64));
            buttons.removeFromLeft (8);
            noneButton.setBounds (buttons.removeFromLeft (64));
            area.removeFromBottom (8);

            for (auto* toggle : toggles)
                if (toggle != nullptr)
                    toggle->setBounds (area.removeFromTop (24));
        }

    private:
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
        juce::ComboBox sourceBox;
        juce::OwnedArray<juce::ToggleButton> toggles;
        BrandButton allButton { tr (TextKey::Common_All) };
        BrandButton noneButton { tr (TextKey::Common_None) };
        BrandButton okButton { tr (TextKey::Common_Ok), BrandButton::Style::Primary };
        BrandButton cancelButton { tr (TextKey::Common_Cancel) };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RegionApplyDialog)
    };
} // namespace rrs
