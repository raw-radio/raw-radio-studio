// raw-radio-studio — the shared Input menu builder (RT-8).
//
// Both the arrangement gutter popup (MainComponent::showLaneInputMenu) and the
// mixer-strip popup (MixerPanel::showInputMenu) build their Channel/Layout
// submenus from this ONE place, read the occupancy from the ONE source
// (`Session::getInputChannelMenu`), decode the result with
// `InputMenuModel.h:decodeResult` and apply it with `applySelection`. The two
// menus therefore cannot diverge (the B1 bug was exactly a hand-rolled
// channel/layout id test that mistook a layout id for a channel).
//
// Only the `juce::PopupMenu` construction lives here; the pure ids/decoder/model
// are in `InputMenuModel.h` (unit-testable without JUCE-GUI).

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <vector>

#include "studio/InputGrouping.h"
#include "ui/UiText.h"
#include "ui/InputMenuModel.h"

namespace rrs::input_menu
{
    /** Builds the Channel submenu: one item per real device channel, ticking the
        current one and marking channels owned by another track.

        `trackNameFor` resolves the owning track index to a display name (the
        labels read `IN 02 — used by "Input 1"` / `IN 02 — shared with "Input 1"`). */
    inline juce::PopupMenu buildChannelMenu (const std::vector<ChannelMenuItem>& items,
                                             int currentChannel,
                                             bool assigned,
                                             const std::function<juce::String (int)>& trackNameFor)
    {
        juce::PopupMenu menu;

        for (const auto& item : items)
        {
            const bool isCurrent = assigned && item.channel == currentChannel;
            const auto ownerName = item.ownerTrackIndex >= 0 ? trackNameFor (item.ownerTrackIndex)
                                                             : juce::String();
            // Same identity form as the panel and the statuses: `IN 02` is the
            // PHYSICAL device channel, never a track ordinal.
            const auto channelText = juce::String (item.channel + 1).paddedLeft ('0', 2);
            auto label = "IN " + channelText;
            bool enabled = true;

            switch (item.availability)
            {
                case ChannelAvailability::Free:
                    break;

                case ChannelAvailability::Shared:
                    // RT-4: an identical span may be shared — selectable.
                    label = tr (TextKey::InputMenu_SharedWith,
                                { { "ch", channelText }, { "name", ownerName } });
                    break;

                case ChannelAvailability::Used:
                    label = tr (TextKey::InputMenu_UsedBy,
                                { { "ch", channelText }, { "name", ownerName } });
                    enabled = false;
                    break;

                case ChannelAvailability::OffDevice:
                    // RT-2b keeps an off-device channel selectable so it becomes a
                    // visible "invalid" state with a concrete reason — never
                    // disabled, only hinted.
                    label = tr (TextKey::InputMenu_NeedsMoreChannels,
                                { { "ch", channelText } });
                    break;
            }

            menu.addItem (channelItemBase + item.channel, label, enabled, isCurrent);
        }

        return menu;
    }

    /** Builds the Layout submenu. A disabled layout is labelled with `blockedHint`
        (RT-6) so the reason is visible without opening a dialog. */
    inline juce::PopupMenu buildLayoutMenu (InputLayout current, const LayoutAvailability& available,
                                            const juce::String& blockedHint)
    {
        juce::PopupMenu menu;

        auto add = [&menu, &blockedHint] (int id, const juce::String& name, bool enabled, bool ticked)
        {
            auto label = name;

            if (! enabled && blockedHint.isNotEmpty())
                label += "  - " + blockedHint;

            menu.addItem (id, label, enabled, ticked);
        };

        add (layoutAuto,   tr (TextKey::InputMenu_Auto),          available.autoLayout, current == InputLayout::Auto);
        add (layoutMono,   tr (TextKey::InputMenu_Mono),          available.mono,       current == InputLayout::Mono);
        add (layoutStereo, tr (TextKey::InputMenu_Stereo),        available.stereo,     current == InputLayout::Stereo);
        add (layoutMulti,  tr (TextKey::InputMenu_MultiChannel),  available.multi,      current == InputLayout::MultiChannel);

        return menu;
    }
}
