// raw-radio-studio — source-aware meter panel (Epic 9, R2-A3).
//
// Replaces the fixed input meter to the right of the timeline: live inputs while
// recording/monitoring, the master bus during playback, and a narrow collapsed
// strip when there is nothing to show. The decision lives in MeterPanelSource.h
// (pure, unit-tested); this component only draws it.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

#include "MeterPanelSource.h"

namespace rrs
{
    class Session;

    class MeterPanel final : public juce::Component,
                             private juce::Timer
    {
    public:
        explicit MeterPanel (Session&);
        ~MeterPanel() override;

        /** Manual collapse only (a button); never driven by the transport. */
        void setCollapsed (bool shouldCollapse, bool notify = false);
        bool isCollapsed() const noexcept { return collapsed; }

        /** Called when the user toggles the panel (the owner persists + re-lays out). */
        void setCollapsedChangedCallback (std::function<void (bool)> callback);

        int getPreferredWidth() const noexcept;
        meterpanel::Source getSource() const noexcept { return source; }

        void paint (juce::Graphics&) override;
        void resized() override;

        static constexpr int expandedWidth = 180;
        static constexpr int collapsedWidth = 22;

    private:
        void timerCallback() override;
        void drawBar (juce::Graphics&, juce::Rectangle<int> area, const juce::String& caption,
                      float peak, float hold, int labelWidth = 28) const;

        Session& session;
        std::function<void (bool)> onCollapsedChanged;
        meterpanel::Source source = meterpanel::Source::input;
        bool collapsed = false;
        juce::TextButton collapseButton { "<" };

        struct Bar
        {
            juce::String caption;
            float peak = 0.0f;
            float hold = 0.0f;
            int labelWidth = 28;
        };

        /** A visual group of bars: the stable L/R pair (caption = hardware
            numbers, 1 or 2 bars) in IN mode, or the unlabelled L/R master pair.
            The group caption is drawn in a narrow left column spanning its bars,
            so pairing costs no vertical space. */
        struct Group
        {
            juce::String caption;
            std::vector<Bar> bars;
        };

        std::vector<Group> groups;
        /** R4-3: max gain reduction of the monitor limiter since the last tick. */
        float limiterGrDb = 0.0f;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeterPanel)
    };
}
