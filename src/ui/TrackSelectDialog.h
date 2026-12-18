// raw-radio-studio — "which tracks to export?" dialog (UI only, header-only).
//
// The Markup panel's region exports ("Export multitrack…" / "Export stems…") let the
// operator pick the tracks: one checkbox per audio track, the ones that actually carry
// audio in the region pre-ticked, All / None shortcuts, OK / Cancel. Shown through a
// `juce::DialogWindow::LaunchOptions` (the usual modal dialog of the app).
//
// UI-only: the caller owns the export; this component only returns a list of indices.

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
    class TrackSelectDialog final : public juce::Component
    {
    public:
        TrackSelectDialog (const juce::StringArray& names, const std::vector<bool>& initial)
        {
            for (int i = 0; i < names.size(); ++i)
            {
                auto* toggle = toggles.add (new juce::ToggleButton (names[i]));
                toggle->setToggleState (i < (int) initial.size()
                                            && initial[(size_t) i], juce::dontSendNotification);
                addAndMakeVisible (toggle);
            }

            allButton.setTooltip (tr (TextKey::TrackSelect_SelectEvery));
            noneButton.setTooltip (tr (TextKey::TrackSelect_SelectNone));
            allButton.onClick = [this] { setAll (true); };
            noneButton.onClick = [this] { setAll (false); };
            okButton.onClick = [this] { accept(); };
            cancelButton.onClick = [this] { dismiss(); };

            addAndMakeVisible (allButton);
            addAndMakeVisible (noneButton);
            addAndMakeVisible (okButton);
            addAndMakeVisible (cancelButton);

            setSize (380, juce::jmax (160, 92 + juce::jmax (1, names.size()) * 24));
        }

        /** Called with the 0-based indices of the ticked tracks, then the dialog closes. */
        std::function<void (const std::vector<int>&)> onAccept;

        std::vector<int> selectedIndices() const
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
            g.fillAll (rrs::brand::bgPanel);
            g.setColour (rrs::brand::textSecondary);
            g.setFont (rrs::brand::uiRegular (12.0f));
            g.drawText (tr (TextKey::TrackSelect_Title), getLocalBounds().reduced (12, 8).removeFromTop (18),
                        juce::Justification::centredLeft);
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (12);

            area.removeFromTop (22);   // title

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
            const auto selected = selectedIndices();
            auto callback = onAccept;
            dismiss();

            if (callback != nullptr)
                callback (selected);
        }

        void dismiss()
        {
            if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
                window->exitModalState (0);
        }

        juce::OwnedArray<juce::ToggleButton> toggles;
        BrandButton allButton { tr (TextKey::Common_All) };
        BrandButton noneButton { tr (TextKey::Common_None) };
        BrandButton okButton { tr (TextKey::Common_Ok), BrandButton::Style::Primary };
        BrandButton cancelButton { tr (TextKey::Common_Cancel) };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TrackSelectDialog)
    };
}
