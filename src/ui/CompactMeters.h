// raw-radio-studio — COMPACT top-bar meters (Audacity-style).
//
// Two small meters at the right end of the transport row instead of a big
// right-hand panel:
//   * IN  — the input that is being recorded (armed -> selected -> none), one bar
//           for a mono layout, two for stereo/multi, plus its caption.
//   * OUT — master L/R with peak-hold + clip lamp, and a compact `LIM · GR` readout.
//
// Fixed size, manual nothing: it never changes size with the transport/source.
// Values come from the SAME sources as before (`InputTap` via peekInputMeter,
// peekMasterMeter, MonitorLimiter GR) — no new audio path. LUFS is R6: only the
// reserved space is implied by the layout, not drawn.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

#include "MeterPanelSource.h"

namespace rrs
{
    class Session;

    class CompactMeters final : public juce::Component,
                                private juce::Timer
    {
    public:
        explicit CompactMeters (Session&);
        ~CompactMeters() override = default;

        /** Which track is selected (MainComponent owns the selection). */
        void setSelectedTrackProvider (std::function<int()> provider);

        int getPreferredWidth() const noexcept  { return meterpanel::compactMeterWidth; }
        int getPreferredHeight() const noexcept { return meterpanel::compactMeterHeight; }

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;   // peak reset

        /** Test hook: current INPUT source (pure decision run against the session). */
        meterpanel::InputSourceInfo getInputSourceForTest() const;

    private:
        void timerCallback() override;
        void updateSource();

        Session& session;
        std::function<int()> selectedTrack;
        meterpanel::InputSourceInfo inputSource;

        static constexpr float floorDb = -54.0f;

        struct Bar
        {
            float db = floorDb;
            float hold = floorDb;
            bool clipped = false;
        };

        Bar inputBars[2];
        Bar outBars[2];
        float grDb = 0.0f;
        double lastUpdateMs = 0.0;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompactMeters)
    };
}
