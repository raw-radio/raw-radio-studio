// raw-radio-studio — Inputs/Tracks model (Epic 9, stage R2b-1).

#include "InputTrackModel.h"

#include <algorithm>
#include <set>

namespace rrs
{
    namespace
    {
        juce::String roleFor (const juce::StringArray& roles, int index)
        {
            if (index >= 1 && index <= roles.size() && roles[index - 1].trim().isNotEmpty())
                return roles[index - 1].trim();

            return "mic_" + juce::String (index);
        }

        float clampVolume (float db) noexcept   { return juce::jlimit (-100.0f, 24.0f, db); }
        float clampPan (float pan) noexcept     { return juce::jlimit (-1.0f, 1.0f, pan); }
    }

    //==============================================================================
    InputTrackModel InputTrackModel::concertPreset (int hardwareInputs,
                                                    const juce::StringArray& roles)
    {
        // Identity map: device channels 1..N feed session channels 1..N (the studio
        // default and every preset that selects all inputs in order).
        const auto count = juce::jlimit (0, 32, hardwareInputs);
        std::vector<int> inputs;

        for (int i = 1; i <= count; ++i)
            inputs.push_back (i);

        return concertPreset (inputs, roles);
    }

    InputTrackModel InputTrackModel::concertPreset (const std::vector<int>& hardwareInputs,
                                                    const juce::StringArray& roles)
    {
        InputTrackModel model;

        for (size_t i = 0; i < hardwareInputs.size(); ++i)
        {
            // 1-based, clamped like `setInputs()` does: the model's ceiling is 32
            // physical channels. The list is NOT de-duplicated — a repeated channel
            // is a second track on the same input (duplicate take), which the model
            // and the recorder support; `setInputs()` sorts, we keep the session
            // order here (roles pair by position, not by channel number).
            const int hardwareInput = juce::jlimit (1, 32, hardwareInputs[i]);
            const auto role = roleFor (roles, (int) i + 1);

            InputSource input;
            input.hardwareInput = hardwareInput;
            input.enabled = true;
            input.role = role;
            model.inputs.push_back (input);

            TrackBinding track;
            track.index = (int) i + 1;
            track.name = role;
            track.inputHardware = hardwareInput;
            model.tracks.push_back (track);
        }

        return model;
    }

    InputTrackModel InputTrackModel::studioDefault (int hardwareInputs)
    {
        InputTrackModel model;
        const auto count = juce::jlimit (0, 2, hardwareInputs);

        for (int i = 1; i <= count; ++i)
        {
            InputSource input;
            input.hardwareInput = i;
            input.enabled = true;
            input.role = roleFor ({}, i);
            model.inputs.push_back (input);
        }

        TrackBinding track;
        track.index = 1;
        track.name = model.inputs.empty() ? juce::String ("Track 1") : model.inputs.front().role;
        track.inputHardware = model.inputs.empty() ? 0 : model.inputs.front().hardwareInput;
        model.tracks.push_back (track);
        return model;
    }

    void InputTrackModel::setInputs (std::vector<InputSource> newInputs)
    {
        inputs = std::move (newInputs);

        for (auto& input : inputs)
            input.hardwareInput = juce::jlimit (1, 32, input.hardwareInput);

        std::sort (inputs.begin(), inputs.end(),
                   [] (const InputSource& a, const InputSource& b)
                   { return a.hardwareInput < b.hardwareInput; });
    }

    void InputTrackModel::setTracks (std::vector<TrackBinding> newTracks)
    {
        tracks = std::move (newTracks);
        renumberTracks();
    }

    void InputTrackModel::renumberTracks()
    {
        int index = 1;

        for (auto& track : tracks)
        {
            track.index = index++;
            track.volumeDb = clampVolume (track.volumeDb);
            track.pan = clampPan (track.pan);
        }
    }

    InputSource* InputTrackModel::findInput (int hardwareInput)
    {
        for (auto& input : inputs)
            if (input.hardwareInput == hardwareInput)
                return &input;

        return nullptr;
    }

    const InputSource* InputTrackModel::findInput (int hardwareInput) const
    {
        return const_cast<InputTrackModel*> (this)->findInput (hardwareInput);
    }

    std::vector<const InputSource*> InputTrackModel::enabledInputs() const
    {
        std::vector<const InputSource*> enabled;

        for (auto& input : inputs)
            if (input.enabled)
                enabled.push_back (&input);

        return enabled;
    }

    bool InputTrackModel::setInputEnabled (int hardwareInput, bool shouldEnable)
    {
        auto* input = findInput (hardwareInput);

        if (input == nullptr)
            return false;

        input->enabled = shouldEnable;

        if (shouldEnable)
            return true;

        input->armed = false;

        // An armed track cannot point at a disabled input: disarm it too (the
        // validation would otherwise block every save until the user finds it).
        for (auto& track : tracks)
            if (track.inputHardware == hardwareInput && track.armed)
                track.armed = false;

        return true;
    }

    InputSource* InputTrackModel::ensureInputEnabled (int hardwareInput)
    {
        if (hardwareInput <= 0)
            return nullptr;

        hardwareInput = juce::jlimit (1, 32, hardwareInput);

        if (auto* input = findInput (hardwareInput))
        {
            input->enabled = true;
            return input;
        }

        InputSource added;
        added.hardwareInput = hardwareInput;
        added.enabled = true;
        added.role = "mic_" + juce::String (hardwareInput);
        inputs.push_back (added);

        // Same invariant as `setInputs`: the list stays ordered by channel number,
        // so the panel renders IN 01 … IN N in that order.
        std::sort (inputs.begin(), inputs.end(),
                   [] (const InputSource& a, const InputSource& b)
                   { return a.hardwareInput < b.hardwareInput; });

        return findInput (hardwareInput);
    }

    bool InputTrackModel::removeInput (int hardwareInput)
    {
        const auto it = std::find_if (inputs.begin(), inputs.end(),
                                      [hardwareInput] (const InputSource& input)
                                      { return input.hardwareInput == hardwareInput; });

        if (it == inputs.end())
            return false;

        inputs.erase (it);

        // Tracks bound to the removed input become None (and unarmed): a dangling
        // reference would be nulled on the next load anyway, so do it explicitly.
        for (auto& track : tracks)
            if (track.inputHardware == hardwareInput)
            {
                track.inputHardware = 0;
                track.armed = false;
            }

        return true;
    }

    int InputTrackModel::removeUnusedInputs()
    {
        std::set<int> used;

        for (auto& track : tracks)
            if (track.inputHardware != 0)
                used.insert (track.inputHardware);

        for (auto& input : inputs)
            if (input.armed)
                used.insert (input.hardwareInput);

        const auto before = inputs.size();

        inputs.erase (std::remove_if (inputs.begin(), inputs.end(),
                                      [&used] (const InputSource& input)
                                      { return used.count (input.hardwareInput) == 0; }),
                      inputs.end());

        return (int) (before - inputs.size());
    }

    std::vector<int> InputTrackModel::inputsInUse() const
    {
        std::set<int> bound;

        for (auto& track : tracks)
            if (track.inputHardware != 0)
                bound.insert (track.inputHardware);

        for (auto& input : inputs)
            if (input.armed)
                bound.insert (input.hardwareInput);

        std::vector<int> inUse;

        for (auto& input : inputs)
            if (input.enabled && bound.count (input.hardwareInput) != 0)
                inUse.push_back (input.hardwareInput);

        return inUse;
    }

    bool InputTrackModel::setInputRole (int hardwareInput, const juce::String& role)
    {
        auto* input = findInput (hardwareInput);

        if (input == nullptr || role.trim().isEmpty())
            return false;

        input->role = role.trim();
        return true;
    }

    bool InputTrackModel::setTrackName (int trackIndex, const juce::String& name)
    {
        auto* track = findTrack (trackIndex);

        if (track == nullptr || name.trim().isEmpty())
            return false;

        track->name = name.trim();
        return true;
    }

    bool InputTrackModel::setInputTrimDb (int hardwareInput, float db)
    {
        auto* input = findInput (hardwareInput);

        if (input == nullptr)
            return false;

        // Monitor-side safety: never above +6 dB (feedback headroom).
        input->trimDb = juce::jlimit (-24.0f, 6.0f, db);
        return true;
    }

    bool InputTrackModel::setInputArmed (int hardwareInput, bool shouldArm)
    {
        auto* input = findInput (hardwareInput);

        if (input == nullptr || (shouldArm && ! input->enabled))
            return false;

        input->armed = shouldArm;
        return true;
    }

    int InputTrackModel::addTrack (int hardwareInput, const juce::String& name)
    {
        return addTrackAfter (0, hardwareInput, name);
    }

    int InputTrackModel::addTrackAfter (int afterTrackIndex, int hardwareInput,
                                        const juce::String& name)
    {
        if (hardwareInput != 0 && findInput (hardwareInput) == nullptr)
            return -1;

        TrackBinding track;
        track.index = (int) tracks.size() + 1;

        if (name.trim().isNotEmpty())
        {
            track.name = name.trim();
        }
        else if (const auto* input = findInput (hardwareInput))
        {
            track.name = input->role;
        }
        else
        {
            track.name = "Track " + juce::String (track.index);
        }

        track.inputHardware = hardwareInput;

        // Insert right AFTER the reference track (the owner's "second take of the
        // same input" flow), otherwise append. Arm stays OFF: a freshly added
        // track must never start recording by accident.
        int insertionPosition = (int) tracks.size();

        if (afterTrackIndex > 0)
            for (int i = 0; i < (int) tracks.size(); ++i)
                if (tracks[(size_t) i].index == afterTrackIndex)
                {
                    insertionPosition = i + 1;
                    break;
                }

        tracks.insert (tracks.begin() + insertionPosition, track);
        renumberTracks();

        return insertionPosition + 1;
    }

    int InputTrackModel::allocateTakeNumber (int trackIndex)
    {
        auto* track = findTrack (trackIndex);

        if (track == nullptr)
            return 0;

        const auto number = juce::jmax (1, track->nextTake);
        track->nextTake = number + 1;
        return number;
    }

    bool InputTrackModel::addTakeRecord (int trackIndex, const TakeRecord& take)
    {
        auto* track = findTrack (trackIndex);

        if (track == nullptr)
            return false;

        track->takes.push_back (take);
        track->nextTake = juce::jmax (track->nextTake, take.number + 1);
        return true;
    }

    juce::String InputTrackModel::fileNameToken (const juce::String& text)
    {
        juce::String token;

        for (auto character : text.trim())
        {
            if (juce::CharacterFunctions::isLetterOrDigit (character))
                token << juce::String::charToString (juce::CharacterFunctions::toLowerCase (character));
            else if (token.isNotEmpty() && ! token.endsWithChar ('-'))
                token << '-';
        }

        token = token.trimCharactersAtEnd ("-");

        if (token.isEmpty())
            token = "track";

        return token.substring (0, 40);
    }

    juce::String InputTrackModel::takeFileName (const juce::String& sessionToken,
                                                const juce::String& trackName,
                                                int takeNumber)
    {
        auto session = sessionToken.trim().isEmpty() ? juce::String ("Session")
                                                     : sessionToken.trim();
        auto track = trackName.trim().isEmpty() ? juce::String ("Track") : trackName.trim();

        // The `<session>_<track>_Take_<n>.wav` shape is load-bearing: the crash
        // recovery scan routes an orphaned take back to its track by matching the
        // `_<track>_Take_` infix (`Session::trackForRecoveredTake`).
        return juce::File::createLegalFileName (session + "_" + track + "_Take_"
                                                + juce::String (juce::jmax (1, takeNumber)) + ".wav");
    }

    bool InputTrackModel::removeTrack (int trackIndex)
    {
        const auto it = std::find_if (tracks.begin(), tracks.end(),
                                      [trackIndex] (const TrackBinding& track)
                                      { return track.index == trackIndex; });

        if (it == tracks.end())
            return false;

        tracks.erase (it);
        renumberTracks();
        return true;
    }

    TrackBinding* InputTrackModel::findTrack (int trackIndex)
    {
        for (auto& track : tracks)
            if (track.index == trackIndex)
                return &track;

        return nullptr;
    }

    const TrackBinding* InputTrackModel::findTrack (int trackIndex) const
    {
        return const_cast<InputTrackModel*> (this)->findTrack (trackIndex);
    }

    bool InputTrackModel::setTrackInput (int trackIndex, int hardwareInput)
    {
        auto* track = findTrack (trackIndex);

        if (track == nullptr)
            return false;

        if (hardwareInput != 0)
        {
            auto* input = findInput (hardwareInput);

            if (input == nullptr || ! input->enabled)
                return false;
        }

        track->inputHardware = hardwareInput;
        return true;
    }

    bool InputTrackModel::setTrackArmed (int trackIndex, bool shouldArm)
    {
        auto* track = findTrack (trackIndex);

        if (track == nullptr)
            return false;

        if (shouldArm)
        {
            const auto* input = findInput (track->inputHardware);

            if (input == nullptr || ! input->enabled)
                return false;
        }

        track->armed = shouldArm;
        return true;
    }

    bool InputTrackModel::setTrackVolumeDb (int trackIndex, float db)
    {
        if (auto* track = findTrack (trackIndex))
        {
            track->volumeDb = clampVolume (db);
            return true;
        }

        return false;
    }

    bool InputTrackModel::setTrackPan (int trackIndex, float pan)
    {
        if (auto* track = findTrack (trackIndex))
        {
            track->pan = clampPan (pan);
            return true;
        }

        return false;
    }

    InputTrackModel::Validation InputTrackModel::validate() const
    {
        Validation result;

        if (tracks.empty())
        {
            result.ok = false;
            result.error = "Add at least one track.";
            return result;
        }

        if (enabledInputs().empty())
        {
            result.ok = false;
            result.error = "Enable at least one input.";
            return result;
        }

        for (auto& track : tracks)
        {
            if (track.inputHardware == 0)
            {
                if (track.armed)
                {
                    result.ok = false;
                    result.error = "Track " + juce::String (track.index)
                                 + " is armed but has no input.";
                    result.firstTrack = track.index;
                    return result;
                }

                continue;
            }

            const auto* input = findInput (track.inputHardware);

            if (input == nullptr || ! input->enabled)
            {
                result.ok = false;
                result.error = "Track " + juce::String (track.index) + " points at input "
                             + juce::String (track.inputHardware) + " which is not enabled.";
                result.firstTrack = track.index;
                result.hardwareInput = track.inputHardware;
                return result;
            }

            // NOTE: two armed tracks on the SAME input are valid (owner request:
            // independent duplicate takes). `isDuplicateArmedInput` marks them in
            // the UI; the recorder gives each track its own file.
        }

        return result;
    }

    bool InputTrackModel::isDuplicateArmedInput (int hardwareInput) const
    {
        if (hardwareInput == 0)
            return false;

        int count = 0;

        for (auto& track : tracks)
            if (track.armed && track.inputHardware == hardwareInput && ++count > 1)
                return true;

        return false;
    }

    std::vector<int> InputTrackModel::selectableInputsForTrack (int, int deviceInputChannels) const
    {
        std::vector<int> selectable { 0 };      // None is always available

        int highestModelled = 0;

        for (auto& input : inputs)
            highestModelled = juce::jmax (highestModelled, input.hardwareInput);

        // The owner's rule: the TRACK may be pointed at ANY physical channel of the
        // device, not only the ones this session already lists. A disabled or not yet
        // modelled channel is offered too — picking it enables the input
        // (`ensureInputEnabled`), never silently maps the track to a different one.
        const int limit = deviceInputChannels > 0
                              ? juce::jlimit (1, 32, deviceInputChannels)
                              : highestModelled;

        for (int hardwareInput = 1; hardwareInput <= limit; ++hardwareInput)
            selectable.push_back (hardwareInput);

        return selectable;
    }

    juce::String InputTrackModel::tracksUsingInputLabel (int hardwareInput) const
    {
        juce::String label;

        if (hardwareInput == 0)
            return label;

        for (auto& track : tracks)
            if (track.inputHardware == hardwareInput)
                label << (label.isEmpty() ? "" : ", ") << "TRK " << track.index;

        return label;
    }

    //==============================================================================
    bool InputTrackModel::matchesChannelLayout (const std::vector<int>& hardwareInputs) const
    {
        if (hardwareInputs.empty() || tracks.size() != hardwareInputs.size())
            return false;

        if (inputs.size() < hardwareInputs.size())
            return false;

        for (size_t i = 0; i < tracks.size(); ++i)
        {
            const int hardware = juce::jlimit (1, 32, hardwareInputs[i]);

            if (tracks[i].inputHardware != hardware)
                return false;

            if (findInput (hardware) == nullptr)
                return false;
        }

        return true;
    }

    bool InputTrackModel::repairLegacyConcertInputs (const std::vector<int>& hardwareInputs)
    {
        const auto count = (int) inputs.size();

        if (count <= 0 || (int) hardwareInputs.size() != count || (int) tracks.size() != count)
            return false;

        // The old `concertPreset()` signature: input and track `i` both pointed at
        // device channel `i + 1`, in session order. Anything else is the owner's
        // decision (or a newer manifest) and must be left alone.
        for (int i = 0; i < count; ++i)
        {
            if (inputs[(size_t) i].hardwareInput != i + 1)
                return false;

            if (tracks[(size_t) i].inputHardware != i + 1)
                return false;
        }

        bool differs = false;

        for (int i = 0; i < count; ++i)
            if (juce::jlimit (1, 32, hardwareInputs[(size_t) i]) != i + 1)
                differs = true;

        if (! differs)
            return false;   // a genuine 1:1 session: nothing to repair

        for (int i = 0; i < count; ++i)
        {
            const int hardwareInput = juce::jlimit (1, 32, hardwareInputs[(size_t) i]);
            inputs[(size_t) i].hardwareInput = hardwareInput;
            tracks[(size_t) i].inputHardware = hardwareInput;
        }

        return true;
    }

    //==============================================================================
    bool InputTrackModel::sanitizeArmedTracks (juce::StringArray& warnings)
    {
        bool changed = false;

        for (auto& track : tracks)
            if (track.armed && track.inputHardware == 0)
            {
                track.armed = false;
                warnings.addIfNotAlreadyThere ("Track " + juce::String (track.index)
                                               + " was armed without an input; disarmed.");
                changed = true;
            }

        return changed;
    }

    juce::var InputTrackModel::toVar() const
    {
        auto* root = new juce::DynamicObject();
        root->setProperty ("version", 1);

        juce::Array<juce::var> inputList;

        for (auto& input : inputs)
        {
            auto* entry = new juce::DynamicObject();
            entry->setProperty ("hardwareInput", input.hardwareInput);
            entry->setProperty ("enabled", input.enabled);
            entry->setProperty ("role", input.role);
            entry->setProperty ("armed", input.armed);
            entry->setProperty ("trimDb", (double) input.trimDb);
            inputList.add (juce::var (entry));
        }

        root->setProperty ("inputs", juce::var (inputList));

        juce::Array<juce::var> trackList;

        for (auto& track : tracks)
        {
            auto* entry = new juce::DynamicObject();
            entry->setProperty ("index", track.index);
            entry->setProperty ("name", track.name);
            entry->setProperty ("input", track.inputHardware);
            // Explicit alias: external inspectors / older tooling look for
            // `inputHardware`; keep both so the assignment is never read as null.
            entry->setProperty ("inputHardware", track.inputHardware);
            entry->setProperty ("volumeDb", (double) track.volumeDb);
            entry->setProperty ("pan", (double) track.pan);
            entry->setProperty ("armed", track.armed);
            entry->setProperty ("nextTake", track.nextTake);

            if (track.engineItemID.isNotEmpty())
                entry->setProperty ("engineItemID", track.engineItemID);

            if (! track.takes.empty())
            {
                juce::Array<juce::var> takeList;

                for (auto& take : track.takes)
                {
                    auto* takeEntry = new juce::DynamicObject();
                    takeEntry->setProperty ("number", take.number);
                    takeEntry->setProperty ("file", take.fileName);
                    takeEntry->setProperty ("start", take.startSeconds);
                    takeEntry->setProperty ("end", take.endSeconds);
                    takeList.add (juce::var (takeEntry));
                }

                entry->setProperty ("takes", juce::var (takeList));
            }

            trackList.add (juce::var (entry));
        }

        root->setProperty ("tracks", juce::var (trackList));
        return juce::var (root);
    }

    bool InputTrackModel::fromVar (const juce::var& value, juce::String& error)
    {
        auto* root = value.getDynamicObject();

        if (root == nullptr)
        {
            error = "input/track model is not a JSON object";
            return false;
        }

        std::vector<InputSource> newInputs;

        if (auto* list = root->getProperty (juce::Identifier ("inputs")).getArray())
        {
            for (auto& entry : *list)
            {
                auto* object = entry.getDynamicObject();

                if (object == nullptr)
                    continue;

                InputSource input;
                input.hardwareInput = (int) object->getProperty (juce::Identifier ("hardwareInput"));
                input.enabled = (bool) object->getProperty (juce::Identifier ("enabled"));
                input.role = object->getProperty (juce::Identifier ("role")).toString();
                input.armed = (bool) object->getProperty (juce::Identifier ("armed"));
                input.trimDb = juce::jlimit (-24.0f, 6.0f,
                                             (float) (double) object->getProperty (juce::Identifier ("trimDb")));

                if (input.hardwareInput < 1 || input.hardwareInput > 32)
                    continue;

                if (input.role.trim().isEmpty())
                    input.role = "mic_" + juce::String (input.hardwareInput);

                newInputs.push_back (input);
            }
        }

        std::vector<TrackBinding> newTracks;

        if (auto* list = root->getProperty (juce::Identifier ("tracks")).getArray())
        {
            for (auto& entry : *list)
            {
                auto* object = entry.getDynamicObject();

                if (object == nullptr)
                    continue;

                TrackBinding track;
                track.name = object->getProperty (juce::Identifier ("name")).toString();
                // `input` is canonical; `inputHardware` is the explicit alias written
                // by toVar() for external tooling. Prefer the canonical key, fall back
                // to the alias only when `input` is absent/None.
                track.inputHardware = (int) object->getProperty (juce::Identifier ("input"));

                if (track.inputHardware == 0
                    && object->hasProperty (juce::Identifier ("inputHardware")))
                    track.inputHardware = (int) object->getProperty (juce::Identifier ("inputHardware"));
                track.volumeDb = (float) (double) object->getProperty (juce::Identifier ("volumeDb"));
                track.pan = (float) (double) object->getProperty (juce::Identifier ("pan"));
                track.armed = (bool) object->getProperty (juce::Identifier ("armed"));
                track.engineItemID = object->getProperty (juce::Identifier ("engineItemID")).toString();
                track.nextTake = juce::jmax (1, (int) object->getProperty (juce::Identifier ("nextTake")));

                if (auto* takeList = object->getProperty (juce::Identifier ("takes")).getArray())
                {
                    for (auto& takeValue : *takeList)
                    {
                        auto* takeObject = takeValue.getDynamicObject();

                        if (takeObject == nullptr)
                            continue;

                        TakeRecord take;
                        take.number = juce::jmax (0, (int) takeObject->getProperty (juce::Identifier ("number")));
                        take.fileName = takeObject->getProperty (juce::Identifier ("file")).toString();
                        take.startSeconds = (double) takeObject->getProperty (juce::Identifier ("start"));
                        take.endSeconds = (double) takeObject->getProperty (juce::Identifier ("end"));

                        if (take.fileName.isNotEmpty())
                            track.takes.push_back (take);
                    }

                    for (auto& take : track.takes)
                        track.nextTake = juce::jmax (track.nextTake, take.number + 1);
                }

                newTracks.push_back (track);
            }
        }

        // An EMPTY model is valid: it is what a session with every track removed
        // persists (owner report 2026-12-12). Only a non-object root is an error —
        // treating "nothing to read" as corrupt made the delete resurrect the tracks.
        setInputs (std::move (newInputs));

        // A track's channel assignment must NEVER be lost on load. If it points at
        // an input that is missing from the list (or was disabled), auto-create /
        // re-enable that input instead of nulling `inputHardware` — the old
        // fallback below silently turned every assignment into "None", which is
        // exactly the owner's "all tracks inputHardware = null" loss.
        for (auto& track : newTracks)
            if (track.inputHardware != 0)
            {
                if (auto* input = findInput (track.inputHardware))
                    input->enabled = true;
                else
                {
                    InputSource source;
                    source.hardwareInput = juce::jlimit (1, 32, track.inputHardware);
                    source.enabled = true;
                    source.role = "mic_" + juce::String (source.hardwareInput);
                    inputs.push_back (source);
                    track.inputHardware = source.hardwareInput;
                }
            }

        setTracks (std::move (newTracks));

        // Keep the inputs sorted after any auto-created ones (setInputs sorted the
        // loaded list; the appended sources above are handled here).
        std::sort (inputs.begin(), inputs.end(),
                   [] (const InputSource& a, const InputSource& b)
                   { return a.hardwareInput < b.hardwareInput; });

        return true;
    }
}
