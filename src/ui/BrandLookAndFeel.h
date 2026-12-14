// raw-radio-studio — RAW Radio LookAndFeel.
//
// Maps the default JUCE colour IDs onto the rrs::brand tokens so every stock
// component (buttons, combos, menus, sliders, scrollbars, tooltips, alerts)
// picks up the RAW Radio dark/orange theme without per-component overrides.
//
// Applied once from the application entry point via
// `juce::LookAndFeel::setDefaultLookAndFeel`; UI-only, never touched from the
// audio thread.

#pragma once

#include <JuceHeader.h>

namespace rrs
{
    class BrandLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        BrandLookAndFeel();

        /** Popup lists use 20 px rows instead of the ~16 px default (the combo label's
            height): the routing lists are the primary UI (FR-RTM-10) and a denser menu
            is hard to hit. Stateless — no allocation, no state, safe to call per popup.
            Deliberately the ONE global override, so every combo keeps the brand colours
            (`Component::findColour` short-circuits on a component's own LookAndFeel, so a
            local one here would have replaced the whole palette). */
        juce::PopupMenu::Options getOptionsForComboBoxPopupMenu (juce::ComboBox&,
                                                                juce::Label&) override;

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BrandLookAndFeel)
    };
}
