// raw-radio-studio — routing matrix model (R4b-1, spec §3.15).
//
// Engine-free: destinations (REC/MON/MAIN) x sources (IN hw / TRK model index) x
// tap points, with the model-level rules and the "one application of gain"
// invariant. Persisted as an Edit-state ValueTree by Session; notes.json is only
// an audit copy (the Edit is the source of truth, D33).

#pragma once

#include <juce_core/juce_core.h>

#include <cmath>
#include <vector>

namespace rrs::routing
{
    enum class Receiver { REC, MON, MAIN };
    enum class SourceKind { Input, Track };
    enum class Tap { PostTrim, PreFader, PostFader };

    struct Source
    {
        SourceKind kind = SourceKind::Input;
        int index = 0;   // 1-based: input hardware number / model track index

        bool operator== (const Source& o) const noexcept
        {
            return kind == o.kind && index == o.index;
        }
        bool operator!= (const Source& o) const noexcept { return ! (*this == o); }
    };

    struct Send
    {
        Receiver receiver = Receiver::MON;
        Source source;
        Tap tap = Tap::PostTrim;
        bool enabled = true;
        float gainDb = 0.0f;   // MON only, -60..+6, step 0.5
        bool mute = false;     // MON only

        bool operator== (const Send& o) const noexcept
        {
            return receiver == o.receiver && source == o.source && tap == o.tap
                && enabled == o.enabled && gainDb == o.gainDb && mute == o.mute;
        }
    };

    struct Validation
    {
        bool ok = true;
        juce::String error;   // "duplicate-send" | "bad-tap" | "bad-source" | "bad-level"
    };

    inline constexpr float minMonitorDb = -60.0f;
    inline constexpr float maxMonitorDb = 6.0f;

    /** The gain actually applied by one MON cell on top of the source signal.
        `post-trim` already carries the trim; `post-fader` already carries the
        source fader — the cell level is applied exactly once in both cases. */
    inline float monitorCellGainDb (const Send& send) noexcept
    {
        return juce::jlimit (minMonitorDb, maxMonitorDb, send.gainDb);
    }

    /** Total linear gain a single MON cell applies (post-trim input / post-fader
        track). Used by the audio tap and by the level-invariant test. Mute = 0. */
    inline float monitorCellGain (const Send& send) noexcept
    {
        if (send.mute)
            return 0.0f;

        const auto db = juce::jlimit (minMonitorDb, maxMonitorDb, send.gainDb);
        return (float) std::pow (10.0, db / 20.0);
    }

    /** Writes the monitor mix for one block: `dst[s] = clamp(Σ in·trim·gain)`.
        IMPORTANT: `dst` is NEVER read — the callback's output buffer is an
        uncleared temp that JUCE sums into the real output, so reading it would
        accumulate the monitor every block. Pure + unit-tested. */
    inline void mixMonitorBlock (float* const* dst, int numDst,
                                 const float* const* in, int numIn,
                                 const float* trims, const float* gains,
                                 int numSamples, float ceiling = 0.8912509f) noexcept
    {
        const auto outs = juce::jmin (numDst, 2);

        for (int out = 0; out < outs; ++out)
        {
            if (dst[out] == nullptr)
                continue;

            for (int s = 0; s < numSamples; ++s)
            {
                float sum = 0.0f;

                for (int ch = 0; ch < numIn; ++ch)
                {
                    const auto g = gains[ch];

                    if (g <= 0.0f || in[ch] == nullptr)
                        continue;

                    sum += in[ch][s] * trims[ch] * g;
                }

                dst[out][s] = juce::jlimit (-ceiling, ceiling, sum);
            }
        }
    }

    class RoutingModel
    {
    public:
        RoutingModel() = default;

        const std::vector<Send>& getSends() const noexcept { return sends; }
        void setSends (std::vector<Send> s) { sends = std::move (s); }

        /** Validates + adds a send. Rejects duplicates (same receiver+source),
            illegal taps/sources/levels with `result.error`. */
        bool addSend (const Send& send, Validation* result = nullptr);

        bool removeSend (Receiver, const Source&);
        const Send* findSend (Receiver, const Source&) const;

        std::vector<Send> sendsFor (Receiver) const;

        /** Adds a MON cell (or updates it): one cell per source. */
        bool upsertMonitorSend (const Send& send, Validation* result = nullptr);

        /** Enables/disables + level for a MON source. */
        bool setMonitorEnabled (const Source&, bool enabled);
        bool setMonitorLevel (const Source&, float gainDb);
        bool setMonitorMute (const Source&, bool mute);

        juce::var toVar() const;
        bool fromVar (const juce::var&, juce::String& error);

        /** Drops sends whose input is no longer enabled / track index is gone. */
        void prune (const std::vector<int>& inputNumbers, int trackCount);
        /** Drops sends for inputs no longer present (all model numbers, incl.
            disabled). */
        void pruneInputs (const std::vector<int>& allInputNumbers);
        /** A track was removed from the model: drop its sends and shift the
            remaining track indices down. */
        void shiftAfterTrackRemoval (int removedTrackModelIndex);

        bool operator== (const RoutingModel& o) const noexcept { return sends == o.sends; }

        /** Fresh session defaults: REC = every enabled input 1:1 (post-trim),
            MON empty, MAIN = all tracks (post-fader). */
        static RoutingModel defaults (int enabledInputs, int tracks);
        /** Same, but with the ACTUAL hardware input numbers (sparse 14/15/16). */
        static RoutingModel defaults (const std::vector<int>& inputNumbers, int tracks);

        // Built-in presets (data only; a preset never creates/shapes tracks).
        static RoutingModel concert18ch (int inputs = 18, int tracks = 0);
        static RoutingModel concert18ch (const std::vector<int>& inputNumbers, int tracks);
        static RoutingModel overdub1Mic (int firstInput = 1, int minusTrack = 1);
        /** Two mono sources board_l/board_r (hardware inputs 1/2) to two tracks.
            The link pair is a separate entity and is NOT created here. */
        static RoutingModel boardLR (int trackL = 1, int trackR = 2);

    private:
        std::vector<Send> sends;
    };

    /** A named user preset (set of sends). */
    struct Preset
    {
        juce::String name;
        RoutingModel model;
    };

    juce::String receiverToString (Receiver);
    juce::String tapToString (Tap);
    Receiver receiverFromString (const juce::String&);
    Tap tapFromString (const juce::String&);
}
