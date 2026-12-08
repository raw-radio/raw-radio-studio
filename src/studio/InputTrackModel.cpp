// raw-radio-studio — Inputs/Tracks model (Epic 9, stage R2b-1).

#include "InputTrackModel.h"

#include <algorithm>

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
        InputTrackModel model;
        const auto count = juce::jlimit (0, 32, hardwareInputs);

        for (int i = 1; i <= count; ++i)
        {
            InputSource input;
            input.hardwareInput = i;
            input.enabled = true;
            input.role = roleFor (roles, i);
            model.inputs.push_back (input);

            TrackBinding track;
            track.index = i;
            track.name = input.role;
            track.inputHardware = i;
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

    bool InputTrackModel::setInputRole (int hardwareInput, const juce::String& role)
    {
        auto* input = findInput (hardwareInput);

        if (input == nullptr || role.trim().isEmpty())
            return false;

        input->role = role.trim();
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
        tracks.push_back (track);
        renumberTracks();
        return tracks.back().index;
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

            if (! track.armed)
                continue;

            // The gate: the same input cannot be recorded into two tracks at once.
            for (auto& other : tracks)
            {
                if (other.index == track.index || ! other.armed
                    || other.inputHardware != track.inputHardware)
                    continue;

                result.ok = false;
                result.error = "Tracks " + juce::String (track.index) + " and "
                             + juce::String (other.index) + " are both armed from input "
                             + juce::String (track.inputHardware)
                             + "; one input can feed only one armed track at a time.";
                result.firstTrack = track.index;
                result.secondTrack = other.index;
                result.hardwareInput = track.inputHardware;
                return result;
            }
        }

        return result;
    }

    std::vector<int> InputTrackModel::selectableInputsForTrack (int) const
    {
        std::vector<int> selectable { 0 };      // None is always available

        for (auto* input : enabledInputs())
            selectable.push_back (input->hardwareInput);

        return selectable;
    }

    //==============================================================================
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
            entry->setProperty ("volumeDb", (double) track.volumeDb);
            entry->setProperty ("pan", (double) track.pan);
            entry->setProperty ("armed", track.armed);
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
                track.inputHardware = (int) object->getProperty (juce::Identifier ("input"));
                track.volumeDb = (float) (double) object->getProperty (juce::Identifier ("volumeDb"));
                track.pan = (float) (double) object->getProperty (juce::Identifier ("pan"));
                track.armed = (bool) object->getProperty (juce::Identifier ("armed"));
                newTracks.push_back (track);
            }
        }

        if (newInputs.empty() && newTracks.empty())
        {
            error = "input/track model has neither inputs nor tracks";
            return false;
        }

        setInputs (std::move (newInputs));
        setTracks (std::move (newTracks));

        // Tracks that point at a missing/disabled input fall back to None so a
        // hand-edited notes/edit never leaves a dangling reference.
        for (auto& track : tracks)
            if (track.inputHardware != 0)
            {
                const auto* input = findInput (track.inputHardware);

                if (input == nullptr || ! input->enabled)
                {
                    track.inputHardware = 0;
                    track.armed = false;
                }
            }

        return true;
    }
}
