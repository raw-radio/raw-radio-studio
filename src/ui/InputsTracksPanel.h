// raw-radio-studio — Inputs / Tracks panels (Epic 9, stage R2b-1).
//
// Two independent lists, both driven by `Session::getInputTrackModel()`:
//
//   INPUTS — every ENABLED device channel: number, role, meter (from the shared
//            per-channel `InputLevels`), arm, enable toggle.
//   TRACKS — every model track: name, input selector (None + enabled inputs),
//            volume, pan, arm.
//
// The panels only edit the MODEL (persisted in the edit state and mirrored into
// `studio/notes.json`); the engine-side recording that consumes the model is the
// next stage (R2b-2). Meter drawing is shared with the mixer (`peekTrackMeter`
// for tracks, `peekInputMeter` for inputs) — no separate metering path.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

#include "studio/InputTrackLayout.h"
#include "studio/InputTrackModel.h"

namespace rrs
{
    class Session;

    class InputsTracksPanel final : public juce::Component,
                                    private juce::Timer
    {
    public:
        explicit InputsTracksPanel (Session&);
        ~InputsTracksPanel() override;

        /** Rebuilds both lists from the session model (call on session changes). */
        void refreshStructure();

        /** Surfaces a model validation problem or an informational notice
            (MainComponent -> status line). `isError` picks the colour. */
        void setNoticeCallback (std::function<void (const juce::String&, bool isError)> callback);

        // Row callbacks (the nested row classes are members of this class).
        void onInputEnabled (int hardwareInput, bool shouldEnable);
        void onInputRole (int hardwareInput, const juce::String& role);
        void onInputArmed (int hardwareInput, bool shouldArm);
        void onTrackInput (int trackIndex, int hardwareInput);
        void onTrackVolume (int trackIndex, float db);
        void onTrackPan (int trackIndex, float pan);
        void onTrackArmed (int trackIndex, bool shouldArm);

        void paint (juce::Graphics&) override;
        void resized() override;

        /** "Add input..." turns the first disabled device input on; "New track"
            appends a track bound to the first enabled input. Both edit only the
            model (R2b-1). */
        void addNextDisabledInput();
        int addTrackFromFirstEnabledInput();

        static constexpr int preferredHeight = 214;

    private:
        class InputRow;
        class TrackRow;

        void timerCallback() override;      // 20 Hz: meters + row state
        void applyModel (const InputTrackModel&);   // persists through the session
        void rebuildRows();
        void updateHeader();
        void report (const juce::String& message, bool isError = false);

        Session& session;
        juce::Label header;
        juce::Label inputsTitle, tracksTitle;
        juce::TextButton addInputButton { "+ Input" };
        juce::TextButton addTrackButton { "+ Track" };
        juce::Viewport inputsViewport, tracksViewport;
        juce::Component inputsContent, tracksContent;
        std::vector<std::unique_ptr<InputRow>> inputRows;
        std::vector<std::unique_ptr<TrackRow>> trackRows;

        bool rebuilding = false;
        std::function<void (const juce::String&, bool isError)> onNotice;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InputsTracksPanel)
    };
}
