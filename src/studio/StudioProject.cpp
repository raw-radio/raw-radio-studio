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
                    const auto integral = std::floor (d);

                    if (d >= 0.0 && d < 9.0e15 && std::abs (d - integral) < 1.0e-9)
                    {
                        out = (juce::int64) integral;
                        return true;
                    }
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

        /** Largest frame accepted from a manifest (≈52 million years at 48 kHz).
            Guards `int64` JSON values from overflowing sample maths downstream. */
        constexpr juce::int64 maxMarkerFrame = 9000000000000000LL;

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

        /** True for a `channels[].fileName` that cannot escape the audio
            directory: exactly `NN_<role>.wav` with the two-digit index matching
            the channel, lowercase `[a-z0-9_]`, no separators and no `..`. */
        bool isValidChannelFileName (int index, const juce::String& name)
        {
            const auto prefix = juce::String (index).paddedLeft ('0', 2) + "_";

            if (! name.startsWith (prefix) || ! name.endsWith (".wav"))
                return false;

            if (name.contains ("/") || name.contains ("\\") || name.contains (".."))
                return false;

            if (name != name.toLowerCase())
                return false;

            const auto stem = name.dropLastCharacters (4);

            if (stem.length() <= prefix.length())
                return false;

            for (auto c : stem)
                if (! (juce::CharacterFunctions::isLetterOrDigit (c) || c == '_'))
                    return false;

            return true;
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
        return parts.joinIntoString ("  -  ");
    }

    //==============================================================================
    StudioProject::LoadResult StudioProject::load (const juce::File& path)
    {
        LoadResult result;

        auto target = path;

        if (target.existsAsFile())
        {
            // Accept a path to the manifest itself, not only its directory:
            // `raw/recording.json` lives one level below the project root, while
            // `record.json` / `session.json` sit in the root.
            const auto name = target.getFileName();

            if (name.equalsIgnoreCase ("recording.json")
                && target.getParentDirectory().getFileName().equalsIgnoreCase ("raw"))
                target = target.getParentDirectory().getParentDirectory();
            else
                target = target.getParentDirectory();
        }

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

        if (project.status == "degraded" || project.status == "failed")
            project.warnings.add ("The source session status is \"" + project.status
                                  + "\": it may be incomplete - verify it with `cm-record verify`.");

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
            std::set<juce::String> usedRoles;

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

                const bool hadFileName = readString (entry, "fileName", channel.fileName)
                                             && channel.fileName.isNotEmpty();

                if (! hadFileName)
                {
                    channel.fileName = defaultFileName (channel.index, "channel");
                    project.warnings.add ("Channel " + juce::String (channel.index)
                                          + " has no fileName; using \"" + channel.fileName + "\".");
                }
                else if (! isValidChannelFileName (channel.index, channel.fileName))
                {
                    // Path safety is a hard error: a crafted fileName could point
                    // anywhere (`../../etc`, an absolute path, another channel).
                    problems.add ("channel " + juce::String (channel.index)
                                  + " has an unsafe fileName \"" + channel.fileName
                                  + "\" (expected "
                                  + juce::String (channel.index).paddedLeft ('0', 2)
                                  + "_<role>.wav inside the audio directory)");
                    continue;
                }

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

                // `hardwareInput` is OPTIONAL (an older cm manifest / a stereo entry
                // has none): 0 means "unknown", the caller falls back to the channel
                // ordinal. It is metadata only — the WAV path never depends on it.
                juce::int64 hardwareInput = 0;

                if (readInt (entry, "hardwareInput", hardwareInput)
                    && hardwareInput >= 1 && hardwareInput <= 32)
                    channel.hardwareInput = (int) hardwareInput;

                if (! usedRoles.insert (channel.role.toLowerCase()).second)
                    project.warnings.add ("Duplicate channel role \"" + channel.role
                                          + "\"; tracks are matched by channel index, not by name.");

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
        // (v3 requires it); a mismatch means the session is incomplete. Entries
        // that do not describe the opened channels are reported, not fatal: the
        // timeline audio in `raw/tracks` is what the studio actually reads.
        if (auto* files = arrayMember (manifest, "files"))
        {
            if (channelsVar != nullptr && files->size() != channelsVar->size())
                problems.add ("channel/file count mismatch: " + juce::String (channelsVar->size())
                              + " channels but " + juce::String (files->size()) + " files[] entries");

            std::set<int> listedChannels;

            for (auto& entry : *files->getArray())
            {
                juce::int64 channelIndex = 0;
                juce::String filePath;

                if (! readInt (entry, "channelIndex", channelIndex) || channelIndex < 1 || channelIndex > 32)
                {
                    project.warnings.add ("files[] has an entry without a valid 1-based channelIndex.");
                    continue;
                }

                if (! listedChannels.insert ((int) channelIndex).second)
                    project.warnings.add ("files[] lists channel " + juce::String (channelIndex)
                                          + " more than once.");

                if (! readString (entry, "path", filePath) || filePath.isEmpty())
                    project.warnings.add ("files[] entry for channel " + juce::String (channelIndex)
                                          + " has no path.");
            }

            for (auto& channel : project.channels)
                if (listedChannels.find (channel.index) == listedChannels.end())
                    project.warnings.add ("files[] has no entry for channel "
                                          + juce::String (channel.index) + ".");
        }
        else
        {
            problems.add ("files[] is missing (the session has no finalized channel manifest)");
        }

        // --- edits.markers[] --------------------------------------------------
        //
        // Markers are metadata (FR-CM-2), not audio: a malformed or unsupported
        // entry is skipped with a warning and never makes a session unusable.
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

                    const auto describe = marker.id.isNotEmpty() ? marker.id : marker.label;

                    if (! readInt (entry, "frame", frame) || frame < 0 || frame > maxMarkerFrame)
                    {
                        project.warnings.add ("Skipped marker \"" + describe
                                              + "\": no valid non-negative frame.");
                        continue;
                    }

                    marker.startFrame = frame;

                    if (marker.kind == "point")
                    {
                        marker.endFrame = frame;
                    }
                    else if (marker.kind == "region")
                    {
                        if (! readInt (entry, "endFrame", endFrame) || endFrame > maxMarkerFrame)
                        {
                            project.warnings.add ("Skipped region \"" + describe + "\": missing endFrame.");
                            continue;
                        }

                        if (endFrame < frame)
                        {
                            project.warnings.add ("Skipped region \"" + describe
                                                  + "\": endFrame < frame.");
                            continue;
                        }

                        if (endFrame == frame)
                        {
                            // cm writes a zero-length region legally (`end_frame <
                            // frame` is its only invalid form). Keep the label as a
                            // one-sample region instead of rejecting the session.
                            endFrame = frame + 1;
                            project.warnings.add ("Region \"" + describe
                                                  + "\" has zero length; imported as a one-sample region.");
                        }

                        marker.endFrame = endFrame;
                    }
                    else
                    {
                        project.warnings.add ("Skipped marker \"" + describe + "\": unknown kind \""
                                              + marker.kind + "\".");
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

        juce::Array<juce::var> importMarkersCopy (importMarkers);
        object->setProperty ("importMarkers", importMarkersCopy);

        // Empty in an older file: still written (as an empty string), so a reader
        // can tell "no marker write yet" from "this build never knew the field".
        object->setProperty ("markersWrittenAt", markersWrittenAt);

        juce::Array<juce::var> linkGroupsCopy (linkGroups);
        object->setProperty ("linkGroups", linkGroupsCopy);

        if (! inputTrackModel.isVoid())
            object->setProperty ("inputTrackModel", inputTrackModel);

        // R4b: the routing audit copy (FR-RTM-14). Written, never read back (D33).
        if (! routing.isVoid())
            object->setProperty ("routing", routing);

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
        if (auto* model = value.getDynamicObject())
        {
            notes.inputTrackModel = model->getProperty (juce::Identifier ("inputTrackModel"));
            notes.routing = model->getProperty (juce::Identifier ("routing"));
        }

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
            if (auto* memberValue = arrayMember (parent, name))
                if (auto* items = memberValue->getArray())
                    out = *items;
        };

        copyArray (value, "tracks", notes.tracks);
        copyArray (value, "markers", notes.markers);
        copyArray (value, "importMarkers", notes.importMarkers);
        copyArray (value, "linkGroups", notes.linkGroups);

        // Backwards compatible: a notes.json written before `markersWrittenAt`
        // existed simply has no such key (empty stays empty), and a file without
        // `importMarkers` reads as an empty snapshot.
        readString (value, "markersWrittenAt", notes.markersWrittenAt);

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
