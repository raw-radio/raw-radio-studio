// raw-radio-studio — routing matrix model (R4b-1, spec §3.15).
//
// Engine-free: destinations (REC/MON/MAIN) x sources (IN hw / TRK model index) x
// tap points, with the model-level rules and the "one application of gain"
// invariant. Persisted as an Edit-state ValueTree by Session; notes.json is only
// an audit copy (the Edit is the source of truth, D33).

#pragma once

#include <juce_core/juce_core.h>

#include <algorithm>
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
    /** The frozen MON level grid: -60…+6 dB in 0.5 dB steps (FR-RTM-4/11). */
    inline constexpr float monitorDbStep = 0.5f;

    /** Snaps a MON level to the frozen grid and clamps it to the frozen range.
        The clamp runs twice on purpose: rounding the lowest clamped value (-60.4)
        would land on -60.5, i.e. outside the range. */
    inline float snapMonitorDb (float db) noexcept
    {
        const auto stepped = std::round (juce::jlimit (minMonitorDb, maxMonitorDb, db) / monitorDbStep)
                           * monitorDbStep;
        return juce::jlimit (minMonitorDb, maxMonitorDb, stepped);
    }

    /** True when `db` sits on the MON grid (an off-grid value can only come from a
        hand-edited file or a buggy caller, never from the UI). */
    inline bool isOnMonitorGrid (float db) noexcept
    {
        if (db < minMonitorDb - 1.0e-3f || db > maxMonitorDb + 1.0e-3f)
            return false;

        return std::abs (db / monitorDbStep - std::round (db / monitorDbStep)) < 1.0e-3f;
    }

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

        const auto db = snapMonitorDb (send.gainDb);
        return (float) std::pow (10.0, db / 20.0);
    }

    /** DETERMINISTIC write of one device block for the MON bus.

        `dst` is the device callback's output buffer. For a callback that is NOT
        first in JUCE's list it is the SHARED temp buffer, which JUCE allocates
        WITHOUT clearing (`tempBuffer.setSize (..., avoidReallocating = true)`,
        `juce_AudioDeviceManager.cpp`) and then sums into the real output — so
        anything left in it is added AGAIN on every following block. This function
        therefore overwrites **every** channel of `dst` on every call:

          * `active == false` (monitor off, gated, session closed) — all `numDst`
            channels become ZERO, so a stale monitor block can never be summed back;
          * `active == true` — channels 0..1 carry the mix `clamp(Σ in·trim·gain)`
            (MON is a stereo bus) and channels 2..N are zeroed (they used to keep
            whatever the previous block left there).

        `dst` is NEVER read (no accumulation from our own output). Writing zeros is
        safe for ANY callback order: when this tap happens to be `callbacks[0]` the
        real output is zeroed *before* the engine's own callback is summed into it.

        CAVEAT (channels 2..N): this function zeroes "our" whole buffer, so if a
        SECOND `AudioIODeviceCallback` ever writes into channels >= 2 of the same
        buffer, its contribution would be erased. Today that is safe: the tap is the
        last callback JUCE runs (registered after the engine's own) and MON is a stereo
        bus, so no other writer touches those channels. A future multi-channel MON bus
        must widen `mixed` here instead of leaving channels to another writer.

        Pure, allocation- and lock-free — RT-safe, unit-tested. */
    inline void writeMonitorBlock (float* const* dst, int numDst,
                                   const float* const* in, int numIn,
                                   const float* trims, const float* gains,
                                   int numSamples, bool active,
                                   float ceiling = 0.8912509f) noexcept
    {
        if (dst == nullptr || numDst <= 0 || numSamples <= 0)
            return;

        // MON is a stereo bus: only channels 0..1 can carry signal.
        const auto mixed = active ? juce::jmin (numDst, 2) : 0;

        for (int out = 0; out < numDst; ++out)
        {
            auto* target = dst[out];

            if (target == nullptr)
                continue;

            if (out >= mixed || in == nullptr || trims == nullptr || gains == nullptr)
            {
                std::fill (target, target + numSamples, 0.0f);
                continue;
            }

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

                target[s] = juce::jlimit (-ceiling, ceiling, sum);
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

        /** Enables/disables an EXISTING cell of any receiver (the lists UI keeps a
            REC cell when its control goes off, and switches it back on later — the
            stored level/tap/place are reused instead of re-adding the cell, which
            `addSend` would refuse as a duplicate). Returns false when there is no such
            cell. */
        bool setSendEnabled (Receiver, const Source&, bool enabled);

        juce::var toVar() const;
        bool fromVar (const juce::var&, juce::String& error);

        /** Human-readable AUDIT block for `<studio>/notes.json` (FR-RTM-14): the
            sends, the preset that produced them, a timestamp and a `source` marker.
            The Edit remains the source of truth (D33) — this block is written and
            never read back. */
        juce::var toAuditVar (const juce::String& presetName,
                              const juce::String& changedAtIso) const;

        /** Drops sends whose input is no longer enabled / track index is gone. */
        void prune (const std::vector<int>& inputNumbers, int trackCount);
        /** Drops sends for inputs no longer present (all model numbers, incl.
            disabled). The allowed list is deduplicated first. */
        void pruneInputs (const std::vector<int>& allInputNumbers);
        /** A track was removed from the model: drop its sends and shift the
            remaining track indices down. */
        void shiftAfterTrackRemoval (int removedTrackModelIndex);
        /** A track was INSERTED into the model at `insertedTrackModelIndex` (the
            model renumbers its tracks): shift the track sources at or after that
            index UP by one, so `MAIN`/`MON` sends keep pointing at the same track.
            The inserted track has no cells yet — see `ensureDefaultMainSend`. */
        void shiftAfterTrackInsertion (int insertedTrackModelIndex);

        /** Rewrites TRACK sources through `oldToNewModelIndex` (1-based, element 0
            unused): entry `[i]` is the new model index of old track `i`, or 0 when that
            track is gone (its cells are dropped then). Used when a WHOLE model set
            inserts/removes tracks in the middle, where a plain index shift is not
            enough. The mapping must be injective (the model is). */
        void remapTrackSources (const std::vector<int>& oldToNewModelIndex);

        /** FR-RTM-16: gives a NEWLY enabled input its default `IN -> REC` cell
            (post-trim, 1:1). Returns false (no change) when the cell already
            exists or the number is invalid. */
        bool ensureDefaultRecSend (int hardwareInput);
        /** FR-RTM-5/16: gives a NEWLY inserted/appended track its default
            `TRK -> MAIN` cell (post-fader). False when it already exists. */
        bool ensureDefaultMainSend (int trackModelIndex);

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
        /** Normalises one cell (REC/MAIN carry no level/mute; a MON input cell is
            `post-trim`, a MON track cell `post-fader`) and validates it against the
            receiver/tap/level rules. Returns false with `error` for an illegal cell;
            duplicate detection is the caller's job (`addSend`). */
        static bool normaliseAndValidate (Send&, juce::String& error);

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
