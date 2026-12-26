// raw-radio-studio — Inputs/Tracks model (Epic 9, stage R2b-1).
//
// The owner's model for overdub/routing, without any recording logic yet:
//
//   * INPUTS are the ENABLED physical device channels (XR18: 18). Each has
//     `enabled`, a role/name, its `hardwareInput` number, `arm` (record this input)
//     and a meter (the meter stays in `InputLevels`, not here).
//   * TRACKS are unbounded. A track points at one ENABLED input (or None), has
//     volume/pan, an output (Master only for now) and its own `arm`.
//   * One input may feed SEVERAL tracks; recording the same input into two tracks
//     AT THE SAME TIME is forbidden — `validate()` reports the conflicting pair
//     with a message (the recording step will refuse on it).
//
// Engine-free (juce_core only) so the whole model, its validation, its JSON
// round-trip and the concert migration are unit-testable without a device.
// Persistence: the JSON is stored in the Edit state (`rrsInputTrackModel`) and
// mirrored into `<session>/studio/notes.json` for audit.

#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace rrs
{
    struct InputSource
    {
        int hardwareInput = 0;      ///< 1-based device input (1..32).
        bool enabled = false;       ///< Part of this session's input list.
        juce::String role;          ///< Sanitised role/name (`mic_1`, `kick`, …).
        bool armed = false;         ///< Record this input.

        /** R2b-3: digital input trim (dB) applied by Tracktion's `WaveInputDevice`
            BEFORE the record tap and the monitor bus, so it changes both what is
            recorded and what is heard (and the meters show the trimmed level).
            Range -24..+24, default 0. */
        float trimDb = 0.0f;

        bool operator== (const InputSource& other) const noexcept
        {
            return hardwareInput == other.hardwareInput && enabled == other.enabled
                && role == other.role && armed == other.armed && trimDb == other.trimDb;
        }
    };

    /** One completed take of a track (R2b-2): the engine clip's file on disk and
        where it sits on the timeline. Stored in the model so `notes.json` carries
        an auditable take list per track. */
    struct TakeRecord
    {
        int number = 0;                 ///< 1-based take ordinal within the track.
        juce::String fileName;          ///< File name only (recordings directory).
        double startSeconds = 0.0;
        double endSeconds = 0.0;

        bool operator== (const TakeRecord& other) const noexcept
        {
            return number == other.number && fileName == other.fileName
                && startSeconds == other.startSeconds && endSeconds == other.endSeconds;
        }
    };

    struct TrackBinding
    {
        int index = 0;              ///< 1-based track ordinal (stable while the set lives).
        juce::String name;
        int inputHardware = 0;      ///< 0 = None (playback/MIDI track, no live input).
        float volumeDb = 0.0f;
        float pan = 0.0f;           ///< -1 (left) .. +1 (right).
        bool armed = false;

        /** R2b-2: engine track identity, so a model track keeps pointing at the
            same engine track when the model order changes (a track inserted in
            the middle). Empty for a track whose engine track is not created yet
            (legacy sessions are matched by ordinal on the first sync). */
        juce::String engineItemID;

        /** R2b-2: next take number handed to the recording namer. A counter, not
            `takes.size() + 1`, so a failed/zero-length take never reuses a name
            (Tracktion deletes zero-length files by name). */
        int nextTake = 1;
        std::vector<TakeRecord> takes;

        bool operator== (const TrackBinding& other) const noexcept
        {
            return index == other.index && name == other.name
                && inputHardware == other.inputHardware && volumeDb == other.volumeDb
                && pan == other.pan && armed == other.armed
                && engineItemID == other.engineItemID
                && nextTake == other.nextTake && takes == other.takes;
        }
    };

    class InputTrackModel
    {
    public:
        /** Concert preset: every device input enabled 1:1 and one track per input
            (roles from `roles` when the sizes match, else `mic_N`). */
        static InputTrackModel concertPreset (int hardwareInputs,
                                              const juce::StringArray& roles = {});

        /** Concert preset over an EXPLICIT hardware map: `hardwareInputs` are the
            real 1-based device channels of the session, in SESSION order (channel 1
            of the plan first). `roles[i]` names session channel `i + 1`, exactly like
            the `NN_<role>.wav` numbering of the cm manifest.

            This is the SAME preset with honest numbering: a cm session whose
            manifest feeds `1..10, 14` (a console channel 14 for the broadcast mic)
            keeps input 14 as input 14 instead of renumbering it to 11, so the input
            channel plan opens 14 channels on a device that has them and a track
            mapped to 14 is a track on channel 14, not on 11. Duplicate/out-of-range
            values are clamped to 1..32; a repeated channel becomes a second track on
            the same input (a supported duplicate take), never a silent drop. */
        static InputTrackModel concertPreset (const std::vector<int>& hardwareInputs,
                                              const juce::StringArray& roles = {});

        /** Studio default: `min(hardwareInputs, 2)` inputs enabled and ONE track
            bound to the first enabled input. */
        static InputTrackModel studioDefault (int hardwareInputs);

        const std::vector<InputSource>& getInputs() const noexcept       { return inputs; }
        const std::vector<TrackBinding>& getTracks() const noexcept      { return tracks; }
        std::vector<TrackBinding>& getTracks() noexcept                  { return tracks; }

        void setInputs (std::vector<InputSource> newInputs);
        void setTracks (std::vector<TrackBinding> newTracks);

        InputSource* findInput (int hardwareInput);
        const InputSource* findInput (int hardwareInput) const;
        std::vector<const InputSource*> enabledInputs() const;

        /** Enables/disables an input. Disabling also disarms the tracks bound to it
            (an armed track without a live input is meaningless). */
        bool setInputEnabled (int hardwareInput, bool shouldEnable);

        /** Makes sure `hardwareInput` exists in the model AND is enabled: re-enables
            an existing row or appends a fresh one with the default `mic_N` role.
            Returns the row (nullptr for 0). Used by the channel choosers, where the
            owner may pick a device channel the session has never touched yet. */
        InputSource* ensureInputEnabled (int hardwareInput);
        /** Removes an input from the list entirely (the owner's "×"/Remove — old
            experiments left inputs 1/2/13 enabled forever). Any track bound to it
            becomes None and is disarmed. Returns true when something was removed. */
        bool removeInput (int hardwareInput);

        /** Removes every input that is neither bound to a track nor armed (the
            owner's leftover 1/2/10/11/12/13 after experiments). Returns the number
            removed. */
        int removeUnusedInputs();

        /** ENABLED inputs that are actually in use: bound to a track or armed.
            Empty when nothing is assigned (the meter panel then falls back to the
            full enabled list for setup). */
        std::vector<int> inputsInUse() const;
        bool setInputRole (int hardwareInput, const juce::String& role);

        /** Renames a MODEL track. The name only affects the UI and the FUTURE take file
            names (`<session>_<track>_Take_<n>.wav`): files already recorded keep theirs.
            Trims; refuses an empty name. */
        bool setTrackName (int trackIndex, const juce::String& name);
        bool setInputArmed (int hardwareInput, bool shouldArm);
        /** Digital input trim in dB (clamped to -24..+24). */
        bool setInputTrimDb (int hardwareInput, float db);

        /** Appends a track bound to `inputHardware` (0 = None) and returns its
            1-based index, or -1 when the input does not exist. */
        int addTrack (int inputHardware, const juce::String& name = {});

        /** R2b-2 "New track from this input": inserts a track right AFTER
            `afterTrackIndex` (0/invalid = append at the end), bound to the same
            input, arm OFF. Returns the new 1-based index, or -1 on a bad input. */
        int addTrackAfter (int afterTrackIndex, int inputHardware, const juce::String& name = {});

        /** R2b-2: hands out the next take number for `trackIndex` and bumps the
            counter (call ONCE when a take starts). Returns 0 for an unknown track. */
        int allocateTakeNumber (int trackIndex);

        /** R2b-2: appends a completed take (and keeps `nextTake` ahead of it). */
        bool addTakeRecord (int trackIndex, const TakeRecord& take);

        /** Filename-safe token for a track name (`Lead Vox` -> `lead-vox`), used
            by the take naming scheme. Empty name -> `track`. */
        static juce::String fileNameToken (const juce::String& text);

        /** R2b-2 take file name: `<session>_<track>_take<N>.wav`. */
        static juce::String takeFileName (const juce::String& sessionToken,
                                          const juce::String& trackName,
                                          int takeNumber);
        bool removeTrack (int trackIndex);
        TrackBinding* findTrack (int trackIndex);
        const TrackBinding* findTrack (int trackIndex) const;
        bool setTrackInput (int trackIndex, int hardwareInput);
        bool setTrackArmed (int trackIndex, bool shouldArm);
        bool setTrackVolumeDb (int trackIndex, float db);
        bool setTrackPan (int trackIndex, float pan);

        struct Validation
        {
            bool ok = true;
            juce::String error;
            int firstTrack = -1;    ///< 1-based tracks of the conflict (0 = n/a).
            int secondTrack = -1;
            int hardwareInput = 0;
        };

        /** The recording gate. Duplicate recording (the same input into several
            armed tracks) is DELIBERATELY ALLOWED — the owner records independent
            duplicate takes; each track gets its own file (R2b-2). Real errors only:
            an armed track without an input, or a track pointing at a disabled /
            missing input. */
        Validation validate() const;

        /** True when `hardwareInput` is used by more than one ARMED track (the UI
            marks those tracks `dupe`; recording still goes ahead). */
        bool isDuplicateArmedInput (int hardwareInput) const;

        /** Pure UI helper: which inputs a track may select. Sharing is allowed, so
            EVERY physical channel of the device (1..`deviceInputChannels`) is
            offered — enabled or not, modelled or not — plus `None`; the arm/duplicate
            rules are reported by `validate()` instead of hiding choices.
            `deviceInputChannels` is the device's active input count
            (`Session::getNumInputChannels`); 0 (headless/unit use) falls back to the
            highest channel present in the model, so a model-only caller still gets a
            sane list. */
        std::vector<int> selectableInputsForTrack (int trackIndex,
                                                   int deviceInputChannels = 0) const;

        /** Pure UI helper: `TRK 2, TRK 5` — the ordinals of the model tracks bound to
            `hardwareInput` (empty when none). The choosers mark an input with it so
            the owner sees at a glance that a channel is already in use (duplicate
            takes stay selectable — they are a supported flow). */
        juce::String tracksUsingInputLabel (int hardwareInput) const;

        /** True when the model mirrors a concert/recording manifest's channel list:
            one track per manifest channel, in session order, each on the manifest's
            real 1-based device channel, AND the `inputs[]` list really carries those
            device channels (count + presence). Input/track NAMES and other per-track
            settings are not compared (the owner may rename them); only the layout
            is. Used by a recording-session reopen to tell a real concert model
            apart from a stale/default one (`studioDefault(2)`, another session's
            model) that must be replaced by the manifest preset. */
        bool matchesChannelLayout (const std::vector<int>& hardwareInputs) const;

        /** Bug-C repair for a STORED model written by the old identity concert
            preset: `hardwareInputs` are the manifest's real 1-based channels in
            session order. The rewrite happens ONLY when the model is provably that
            preset's output — one input and one track per session channel, both
            numbered `1..N` in order — and the manifest really differs, so a model the
            owner edited (or a genuinely 1:1 session) is never touched. Silent
            otherwise. Returns true when something changed. */
        bool repairLegacyConcertInputs (const std::vector<int>& hardwareInputs);

        bool isEmpty() const noexcept { return inputs.empty() && tracks.empty(); }

        /** Load-time repair: an ARMED track without an input is invalid (the
            engine would bind it to the first device). Disarms it and reports why.
            Returns true when something changed. */
        bool sanitizeArmedTracks (juce::StringArray& warnings);

        juce::var toVar() const;
        bool fromVar (const juce::var& value, juce::String& error);

        bool operator== (const InputTrackModel& other) const noexcept
        {
            return inputs == other.inputs && tracks == other.tracks;
        }

    private:
        std::vector<InputSource> inputs;
        std::vector<TrackBinding> tracks;

        void renumberTracks();
    };
}
