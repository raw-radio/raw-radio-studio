// raw-radio-studio — concert-master session import model (see the header).

#include "StudioProject.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace rrs
{
    namespace
    {
        /** JSON object member, or nullptr when `value` is not an object / has no
            such key. */
        const juce::var* member (const juce::var& value, const char* name)
        {
            if (auto* object = value.getDynamicObject())
                return object->getProperties().getVarPointer (juce::Identifier (name));

            return nullptr;
        }

        bool readString (const juce::var& parent, const char* name, juce::String& out)
        {
            if (auto* value = member (parent, name))
            {
                if (value->isString())
                {
                    out = value->toString();
                    return true;
                }

                if (value->isInt() || value->isInt64() || value->isDouble())
                {
                    out = value->toString();
                    return true;
                }
            }

            return false;
        }

        bool readInt (const juce::var& parent, const char* name, juce::int64& out)
        {
            if (auto* value = member (parent, name))
            {
                if (value->isInt() || value->isInt64())
                {
                    out = (juce::int64) *value;
                    return true;
                }

                if (value->isDouble())
                {
                    const auto d = (double) *value;

                    if (d >= 0.0 && d < 9.0e15 && d == std::floor (d))
                    {
                        out = (juce::int64) d;
                        return true;
                    }
                }
            }

            return false;
        }

        bool readDouble (const juce::var& parent, const char* name, double& out)
        {
            if (auto* value = member (parent, name))
            {
                if (value->isInt() || value->isInt64() || value->isDouble())
                {
                    out = (double) *value;
                    return true;
                }
            }

            return false;
        }

        const juce::var* arrayMember (const juce::var& parent, const char* name)
        {
            if (auto* value = member (parent, name))
                if (value->isArray())
                    return value;

            return nullptr;
        }

        juce::StringArray joined (const juce::StringArray& problems)
        {
            juce::StringArray result;

            for (auto& problem : problems)
                result.add ("  - " + problem);

            return result;
        }

        /** cm data rules: lowercase ASCII, `[a-z0-9_]`, everything else becomes
            `_` (roles are already sanitised by cm; this only covers hand-edited
            manifests). */
        juce::String sanitiseRole (const juce::String& role)
        {
            juce::String out;

            for (auto c : role.toLowerCase())
                out += (juce::CharacterFunctions::isLetterOrDigit (c) || c == '_')
                           ? juce::String::charToString (c)
                           : juce::String ("_");

            return out.isEmpty() ? juce::String ("channel") : out;
        }

        /** `NN_<role>.wav` — matching cm's `channels[].fileName` convention. */
        juce::String defaultFileName (int index, const juce::String& role)
        {
            return juce::String (index).paddedLeft ('0', 2) + "_" + sanitiseRole (role) + ".wav";
        }

        /** A channel source's real audio properties. Returns an error string when
            the file cannot be decoded (missing / truncated / unsupported). */
        juce::String probeWav (const juce::File& file, double& lengthSeconds, int& numChannels, double& sampleRate)
        {
            juce::AudioFormatManager formats;
            formats.registerBasicFormats();

            std::unique_ptr<juce::AudioFormatReader> reader;

            if (file.existsAsFile())
                reader.reset (formats.createReaderFor (file));

            if (reader == nullptr || reader->lengthInSamples <= 0)
                return "cannot read a valid WAV header: " + file.getFullPathName();

            numChannels = (int) reader->numChannels;
            sampleRate = reader->sampleRate;
            lengthSeconds = sampleRate > 0.0 ? (double) reader->lengthInSamples / sampleRate : 0.0;

            if (numChannels <= 0 || lengthSeconds <= 0.0)
                return "the WAV contains no audio: " + file.getFullPathName();

            if (std::abs (sampleRate - 48000.0) > 0.001)
                return "unexpected sample rate " + juce::String (sampleRate, 0)
                     + " Hz (a concert-master session is fixed at 48000 Hz): " + file.getFullPathName();

            return {};
        }
    }

    //==============================================================================
    juce::String StudioProject::fileStemForChannel (int index, const juce::String& role)
    {
        return defaultFileName (index, role);
    }

    double StudioProject::getLengthSeconds() const
    {
        double longest = 0.0;

        for (auto& channel : channels)
            longest = juce::jmax (longest, channel.lengthSeconds);

        return longest;
    }

    juce::String StudioProject::getProvenanceText() const
    {
        juce::StringArray parts;
        parts.add (concert.isNotEmpty() ? concert : (isRecordingSession() ? "Recording session" : "Concert project"));

        if (slug.isNotEmpty())
            parts.add (slug);

        parts.add (juce::String ((int) channels.size()) + " ch");
        parts.add (juce::String (sampleRate) + " Hz");
        return parts.joinIntoString ("  \xc2\xb7  ");
    }

    //==============================================================================
    StudioProject::LoadResult StudioProject::load (const juce::File& path)
    {
        LoadResult result;

        auto target = path;

        if (target.existsAsFile())
            target = target.getParentDirectory();

        if (! target.isDirectory())
        {
            result.error = "Not a directory:\n" + path.getFullPathName();
            return result;
        }

        StudioProject project;

        const auto cmManifest = target.getChildFile ("raw").getChildFile ("recording.json");
        const auto rootManifest = target.getChildFile ("record.json");

        if (cmManifest.existsAsFile())
        {
            project.kind = Kind::concertProject;
            project.root = target;
            project.recordingJson = cmManifest;
            project.sessionJson = target.getChildFile ("session.json");
        }
        else if (rootManifest.existsAsFile())
        {
            project.kind = Kind::recordingSession;
            project.root = target;
            project.recordingJson = rootManifest;
        }
        else
        {
            result.error = "No concert session found in:\n" + target.getFullPathName()
                         + "\nExpected a concert-master project (session.json + raw/recording.json + "
                           "raw/tracks/) or a recording session (record.json + audiofiles/).";
            return result;
        }

        project.studioDirectory = target.getChildFile ("studio");

        const auto manifest = juce::JSON::parse (project.recordingJson);

        if (! manifest.isObject())
        {
            result.error = "Could not parse the session manifest:\n" + project.recordingJson.getFullPathName();
            return result;
        }

        juce::StringArray problems;

        readString (manifest, "schemaVersion", project.schemaVersion);

        if (project.schemaVersion != "3")
        {
            result.error = "Unsupported session schema version \""
                         + (project.schemaVersion.isEmpty() ? juce::String ("none") : project.schemaVersion)
                         + "\" in " + project.recordingJson.getFullPathName()
                         + "\nOnly record.json v3 is supported; re-import the recording with "
                           "`cm import --recording` (v1/v2 are out of scope).";
            return result;
        }

        readString (manifest, "slug", project.slug);
        readString (manifest, "concert", project.concert);
        readString (manifest, "sessionId", project.sessionId);
        readString (manifest, "createdAt", project.createdAt);
        readString (manifest, "status", project.status);

        juce::int64 sampleRate = 0;

        if (auto* format = member (manifest, "format"))
        {
            if (! readInt (*format, "sampleRate", sampleRate) || sampleRate != 48000)
                problems.add ("format.sampleRate is not 48000 Hz (a concert-master session has no resampling)");
        }
        else
        {
            problems.add ("missing format block (sampleRate expected to be 48000)");
        }

        project.sampleRate = 48000;

        // --- channels[] -------------------------------------------------------
        auto* channelsVar = arrayMember (manifest, "channels");
        const auto audioDir = project.kind == Kind::concertProject
                                  ? target.getChildFile ("raw").getChildFile ("tracks")
                                  : target.getChildFile ("audiofiles");

        if (channelsVar == nullptr || channelsVar->size() == 0)
        {
            problems.add ("channels[] is empty or missing");
        }
        else
        {
            std::set<int> usedIndices;
            std::set<juce::String> usedFileNames;

            for (auto& entry : *channelsVar->getArray())
            {
                Channel channel;
                juce::int64 index = 0;

                if (! readInt (entry, "index", index) || index < 1 || index > 32)
                {
                    problems.add ("a channel has no valid 1-based index");
                    continue;
                }

                channel.index = (int) index;

                if (! usedIndices.insert (channel.index).second)
                {
                    problems.add ("duplicate channel index " + juce::String (channel.index));
                    continue;
                }

                if (! readString (entry, "fileName", channel.fileName) || channel.fileName.isEmpty())
                    channel.fileName = defaultFileName (channel.index, "channel");

                if (! readString (entry, "role", channel.role) || channel.role.isEmpty())
                {
                    // Fallback: `NN_<role>.wav` → `<role>` (cm's file naming).
                    const auto stem = channel.fileName.upToLastOccurrenceOf (".", false, false);
                    channel.role = stem.contains ("_") ? stem.fromFirstOccurrenceOf ("_", false, false) : stem;

                    if (channel.role.isEmpty())
                        channel.role = "channel_" + juce::String (channel.index);
                }

                if (! readString (entry, "name", channel.name) || channel.name.isEmpty())
                    channel.name = channel.role;

                const auto fileNameKey = channel.fileName.toLowerCase();

                if (! usedFileNames.insert (fileNameKey).second)
                {
                    problems.add ("two channels share the file name \"" + channel.fileName + "\"");
                    continue;
                }

                channel.file = audioDir.getChildFile (channel.fileName);
                const auto probeError = probeWav (channel.file, channel.lengthSeconds,
                                                  channel.numChannels, channel.sampleRate);

                if (probeError.isNotEmpty())
                {
                    problems.add (probeError);
                    continue;
                }

                if (channel.numChannels > 1)
                    project.warnings.add ("Channel " + juce::String (channel.index) + " (\"" + channel.role
                                          + "\") is a " + juce::String (channel.numChannels)
                                          + "-channel file; it is imported as a stereo track.");

                project.channels.push_back (channel);
            }

            std::sort (project.channels.begin(), project.channels.end(),
                       [] (const Channel& a, const Channel& b) { return a.index < b.index; });
        }

        // File-count cross-check: `files[]` is the recorder's per-channel manifest
        // (v3 requires it); a mismatch means the session is incomplete.
        if (auto* files = arrayMember (manifest, "files"))
        {
            if (channelsVar != nullptr && files->size() != channelsVar->size())
                problems.add ("channel/file count mismatch: " + juce::String (channelsVar->size())
                              + " channels but " + juce::String (files->size()) + " files[] entries");
        }
        else
        {
            problems.add ("files[] is missing (the session has no finalized channel manifest)");
        }

        // --- edits.markers[] --------------------------------------------------
        if (auto* edits = member (manifest, "edits"))
        {
            if (auto* markersVar = arrayMember (*edits, "markers"))
            {
                for (auto& entry : *markersVar->getArray())
                {
                    Marker marker;
                    juce::int64 frame = 0;
                    juce::int64 endFrame = 0;

                    readString (entry, "id", marker.id);
                    readString (entry, "kind", marker.kind);
                    readString (entry, "label", marker.label);

                    if (! readInt (entry, "frame", frame) || frame < 0)
                    {
                        problems.add ("a marker has no valid non-negative frame");
                        continue;
                    }

                    marker.startFrame = frame;

                    if (marker.kind == "region")
                    {
                        if (! readInt (entry, "endFrame", endFrame) || endFrame <= frame)
                        {
                            problems.add ("region \"" + marker.label + "\" has endFrame <= frame");
                            continue;
                        }

                        marker.endFrame = endFrame;
                    }
                    else if (marker.kind == "point")
                    {
                        marker.endFrame = frame;
                    }
                    else
                    {
                        problems.add ("marker \"" + marker.id + "\" has unknown kind \"" + marker.kind + "\"");
                        continue;
                    }

                    project.markers.push_back (marker);
                }
            }
        }

        // --- link groups (import default: `<prefix>_l` + `<prefix>_r`) --------
        for (auto& left : project.channels)
        {
            if (! left.role.endsWithIgnoreCase ("_l"))
                continue;

            const auto prefix = left.role.dropLastCharacters (2);
            const auto rightRole = prefix + "_r";

            for (auto& right : project.channels)
            {
                if (right.role.equalsIgnoreCase (rightRole))
                {
                    LinkGroup group;
                    group.id = "pair_" + sanitiseRole (prefix);
                    group.kind = "stereo_pair";
                    group.leadRole = left.role;
                    group.roles.add (left.role);
                    group.roles.add (right.role);
                    project.linkGroups.push_back (group);
                    break;
                }
            }
        }

        // --- provenance ------------------------------------------------------
        if (project.kind == Kind::concertProject)
        {
            if (project.sessionJson.existsAsFile())
            {
                const auto session = juce::JSON::parse (project.sessionJson);

                if (auto* projectBlock = member (session, "project"))
                {
                    juce::String title;

                    if (readString (*projectBlock, "title", title) && title.isNotEmpty())
                        project.concert = title;
                }

                if (auto* recordingBlock = member (session, "recording"))
                {
                    juce::String startedAt;

                    if (readString (*recordingBlock, "startedAt", startedAt) && startedAt.isNotEmpty())
                        project.createdAt = startedAt;
                }
            }
            else
            {
                project.warnings.add ("No session.json: showing provenance from raw/recording.json only.");
            }
        }
        else
        {
            project.warnings.add ("Opened a bare recording session (no concert-master project). "
                                  "Studio state will be written to \"" + project.studioDirectory.getFullPathName()
                                  + "\" next to the recording; the recording itself stays read-only.");
        }

        if (! problems.isEmpty())
        {
            result.error = "The session is not usable:\n" + joined (problems).joinIntoString ("\n");
            return result;
        }

        if (project.channels.empty())
        {
            result.error = "The session has no channels to open.";
            return result;
        }

        result.success = true;
        result.project = std::make_unique<StudioProject> (std::move (project));
        return result;
    }

    //==============================================================================
    juce::var StudioProject::Notes::toVar() const
    {
        auto* object = new juce::DynamicObject();
        object->setProperty ("version", version);
        object->setProperty ("studioVersion", studioVersion);
        object->setProperty ("sourceKind", sourceKind);
        object->setProperty ("sourceRoot", sourceRoot);
        object->setProperty ("recordingFile", recordingFile);
        object->setProperty ("schemaVersion", schemaVersion);
        object->setProperty ("slug", slug);
        object->setProperty ("concert", concert);
        object->setProperty ("createdAt", createdAt);
        object->setProperty ("status", status);
        object->setProperty ("sampleRate", sampleRate);
        object->setProperty ("channelCount", channelCount);

        juce::Array<juce::var> tracksCopy (tracks);
        object->setProperty ("tracks", tracksCopy);

        juce::Array<juce::var> markersCopy (markers);
        object->setProperty ("markers", markersCopy);

        juce::Array<juce::var> linkGroupsCopy (linkGroups);
        object->setProperty ("linkGroups", linkGroupsCopy);

        juce::Array<juce::var> warningList;

        for (auto& warning : warnings)
            warningList.add (warning);

        object->setProperty ("warnings", warningList);
        return juce::var (object);
    }

    bool StudioProject::Notes::fromVar (const juce::var& value, Notes& notes, juce::String& error)
    {
        if (! value.isObject())
        {
            error = "notes.json is not a JSON object";
            return false;
        }

        juce::int64 version = 0;

        if (! readInt (value, "version", version) || version != Notes {}.version)
        {
            error = "notes.json has an unsupported version";
            return false;
        }

        readString (value, "studioVersion", notes.studioVersion);
        readString (value, "sourceKind", notes.sourceKind);
        readString (value, "sourceRoot", notes.sourceRoot);
        readString (value, "recordingFile", notes.recordingFile);
        readString (value, "schemaVersion", notes.schemaVersion);
        readString (value, "slug", notes.slug);
        readString (value, "concert", notes.concert);
        readString (value, "createdAt", notes.createdAt);
        readString (value, "status", notes.status);

        juce::int64 number = 0;

        if (readInt (value, "sampleRate", number))
            notes.sampleRate = (int) number;

        if (readInt (value, "channelCount", number))
            notes.channelCount = (int) number;

        auto copyArray = [] (const juce::var& parent, const char* name, juce::Array<juce::var>& out)
        {
            if (auto* value = arrayMember (parent, name))
                if (auto* items = value->getArray())
                    out = *items;
        };

        copyArray (value, "tracks", notes.tracks);
        copyArray (value, "markers", notes.markers);
        copyArray (value, "linkGroups", notes.linkGroups);

        if (auto* warnings = arrayMember (value, "warnings"))
            for (auto& warning : *warnings->getArray())
                notes.warnings.add (warning.toString());

        return true;
    }

    bool StudioProject::writeNotesFile (const juce::File& studioDirectory, const Notes& notes, juce::String& error)
    {
        if (! studioDirectory.isDirectory() && ! studioDirectory.createDirectory())
        {
            error = "Could not create the studio directory:\n" + studioDirectory.getFullPathName();
            return false;
        }

        const auto file = studioDirectory.getChildFile ("notes.json");

        if (! file.replaceWithText (juce::JSON::toString (notes.toVar(), false)))
        {
            error = "Could not write the studio sidecar:\n" + file.getFullPathName();
            return false;
        }

        return true;
    }

    bool StudioProject::readNotesFile (const juce::File& studioDirectory, Notes& notes, juce::String& error)
    {
        const auto file = studioDirectory.getChildFile ("notes.json");

        if (! file.existsAsFile())
        {
            error = "No notes.json in the studio directory";
            return false;
        }

        return Notes::fromVar (juce::JSON::parse (file), notes, error);
    }
}
