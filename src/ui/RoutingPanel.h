// raw-radio-studio — routing + software cue mixes panel (Epic 3, FR-MIX-2 /
// FR-MON-3/4).
//
// A themed in-window overlay (shown by MainComponent) that exposes:
//   * per-track output assignment (which hardware output pair a track plays to),
//   * submix folders (track -> bus/group -> master),
//   * software cue mixes: add/remove a cue, assign its output pair, and set the
//     selected track's send level/enable into the selected cue.
//
// All actions are message-thread edits of the Edit. UI-only; never touches the
// audio thread.

#pragma once

#include <JuceHeader.h>

#include <functional>

#include "studio/Session.h"
#include "ui/BrandButton.h"
#include "ui/UiText.h"

namespace rrs
{
    class RoutingPanel final : public juce::Component,
                               private juce::Timer
    {
    public:
        explicit RoutingPanel (Session&);
        ~RoutingPanel() override;

        std::function<void()> onClose;

        /** Opens the FX window on a bus return track (A3). */
        std::function<void (int trackIndex)> onOpenFx;

        /** Re-reads the session (tracks/submixes/cues) — call when shown. */
        void refresh();

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        void timerCallback() override;

        void rebuildTrackList();
        void rebuildOutputList (juce::ComboBox&, const juce::String& currentID);
        void rebuildSubmixList();
        void rebuildCueList();
        void refreshControlsFromSelection();
        void updateStatus();

        int selectedTrackIndex() const;
        int selectedCueIndex() const;

        void applyTrackOutput();
        void applyCueOutput();
        void applySend();
        void applyReturnGain();
        void toggleBusListen();

        Session& session;
        bool updating = false;

        juce::ComboBox trackBox;
        juce::ComboBox outputBox;

        juce::ComboBox submixBox;
        BrandButton addSubmixButton { tr (TextKey::Routing_NewBus) };
        BrandButton assignSubmixButton { tr (TextKey::Routing_Assign) };
        BrandButton unassignSubmixButton { tr (TextKey::Routing_Unassign) };

        juce::ComboBox cueBox;
        BrandButton addCueButton { tr (TextKey::Routing_AddCue), BrandButton::Style::Primary };
        BrandButton removeCueButton { tr (TextKey::Routing_RemoveCue) };
        juce::ComboBox cueOutputBox;

        BrandButton sendToggle { tr (TextKey::Routing_SendChip), BrandButton::Style::Chip };
        juce::Slider sendSlider { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
        juce::Label sendLabel;

        // A3 bus return controls: listen (cue-monitor, not a mix mute), return gain
        // and the bus FX chain button.
        BrandButton listenButton { tr (TextKey::Bus_ListenButton), BrandButton::Style::Chip };
        BrandButton returnFxButton { tr (TextKey::Bus_ReturnFxButton) };
        juce::Slider returnGainSlider { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
        juce::Label returnGainLabel;

        juce::Label statusLabel;
        BrandButton closeButton { tr (TextKey::Common_Close) };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RoutingPanel)
    };
}
