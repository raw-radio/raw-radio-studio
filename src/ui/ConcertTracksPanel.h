// raw-radio-studio — concert channel strips panel (Epic 9, R2-A3).
//
// Shown instead of the mixer strip while a concert recording session is active:
// one compact row per input channel (index/role, hardware input, level meter,
// arm + mute, recording / no-signal state), scrollable so 18..32 channels stay
// readable. It only reads `Session` (peek APIs) and calls the same per-track
// setters the mixer uses — the ordinary (non-concert) layout never shows it.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

namespace rrs
{
    class Session;

    /** One channel row. */
    class ConcertChannelStrip final : public juce::Component
    {
    public:
        /** @param partnerTrack  the paired track (stereo pair: one strip, two
                                meters, arm/mute applied to both), or -1. */
        ConcertChannelStrip (Session& session, int trackIndex, int partnerTrack = -1);

        void paint (juce::Graphics&) override;
        void resized() override;
        void refresh();                 ///< meter + state (20 Hz)
        int getTrackIndex() const noexcept { return trackIndex; }

        static constexpr int preferredHeight = 30;

    private:
        Session& session;
        const int trackIndex;

        juce::Label indexLabel, roleLabel, inputLabel, stateLabel;
        juce::TextButton armButton { "Arm" }, muteButton { "M" };
        const int partner = -1;
        float meterDb[2] { -100.0f, -100.0f };
        float peakHoldDb[2] { -100.0f, -100.0f };
        bool recording = false;
        bool hasSignal = false;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConcertChannelStrip)
    };

    class ConcertTracksPanel final : public juce::Component,
                                     private juce::Timer
    {
    public:
        explicit ConcertTracksPanel (Session&);
        ~ConcertTracksPanel() override;

        /** Rebuilds the rows for the current session (call on session changes). */
        void refreshStructure();

        /** Remaining-time text ("осталось 12:34"), supplied by the owner. */
        void setRemainingProvider (std::function<juce::String()> provider);

        void paint (juce::Graphics&) override;
        void resized() override;

        static constexpr int headerHeight = 24;
        static constexpr int preferredHeight = 208;

    private:
        void timerCallback() override;
        void updateHeader();

        Session& session;
        juce::Label header;
        juce::Viewport viewport;
        juce::Component content;
        std::vector<std::unique_ptr<ConcertChannelStrip>> strips;
        std::function<juce::String()> remainingProvider;
        juce::String statusText;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConcertTracksPanel)
    };
}
