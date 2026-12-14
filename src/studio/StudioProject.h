// raw-radio-studio — concert-master session import model (Epic 9, stage R1/M1).
//
// Reads a concert-master (cm) project or a bare cm recording root **read-only**
// and exposes what the studio needs to build a playable `Edit`:
//
//   * one entry per `channels[]` (index, role, name, timeline WAV),
//   * `edits.markers` (point markers and named regions), mapped from integer
//     frames at the session rate (48 kHz),
//   * import-default link groups for stereo role pairs (`room_l`/`room_r`,
//     `board_l`/`board_r`, …).
//
// The contract is frozen by `docs/STUDIO_SPEC.md` §3.9.2 (FR-CM-1…7) and
// `docs/adr/0002-cm-session-import.md`: `record.json` **v3 only**, the timeline
// is already flattened by `cm import` (`raw/tracks/<NN>_<role>.wav`), so
// `edits.clips` is provenance and is never re-applied. This module is
// engine-free (JUCE core + audio-formats only) so the parser is unit-testable
// without a Tracktion `Edit`.
//
// Nothing here writes to disk except `writeNotesFile` / `StudioNotes`, which
// target `<project>/studio/notes.json` — the only place the studio may persist
// state (FR-CM-3/FR-CM-4).

#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <memory>
#include <vector>

namespace rrs
{
    class StudioProject
    {
    public:
        /** Where the session was opened from.
            * `concertProject`   — a cm project: `session.json` + `raw/recording.json`
                                  + `raw/tracks/<NN>_<role>.wav`; studio state goes
                                  to `<project>/studio/`.
            * `recordingSession` — a bare cm recording root: `record.json` +
                                  `audiofiles/<NN>_<role>.wav`; the studio state
                                  goes to `<root>/studio/` (with an explicit
                                  warning). */
        enum class Kind
        {
            concertProject,
            recordingSession
        };

        /** One imported channel: a mono (or, for a foreign stereo source, stereo)
            timeline WAV. `lengthSeconds`/`numChannels` come from the file header,
            never from metadata, so a truncated WAV cannot silently claim a
            longer timeline. */
        struct Channel
        {
            int index = 0;                  ///< 1-based `channels[].index`.
            juce::String role;              ///< `channels[].role` (fallback: `NN_<role>` stem).
            juce::String name;              ///< `channels[].name` (fallback: role).
            juce::String fileName;          ///< `channels[].fileName`, e.g. `01_mic_1.wav`.
            juce::File file;                ///< Resolved timeline file (absolute).
            double lengthSeconds = 0.0;
            int numChannels = 0;            ///< Source channels (1 = mono, 2 = stereo).
            double sampleRate = 0.0;
            /** `channels[].hardwareInput` — the REAL 1-based device channel the
                recorder captured (cm keeps the console channel number even when the
                session channels are numbered 1..N: `11_efir_mic.wav` may come from
                input 14). 0 when the manifest has no such field (an older manifest,
                or a stereo pair entry): the caller then falls back to `index`. */
            int hardwareInput = 0;
        };

        /** One `edits.markers[]` entry. `kind` is `"point"` or `"region"`;
            a region carries `endFrame >= startFrame` (cm also writes zero-length
            regions, which are imported as a one-sample region with a warning),
            a point does not. */
        struct Marker
        {
            juce::String id;
            juce::String kind;
            juce::String label;
            juce::int64 startFrame = 0;
            juce::int64 endFrame = 0;

            bool isRegion() const noexcept  { return kind == "region"; }
            double startSeconds (double sampleRate) const noexcept
            {
                return sampleRate > 0.0 ? (double) startFrame / sampleRate : 0.0;
            }
            double endSeconds (double sampleRate) const noexcept
            {
                return sampleRate > 0.0 ? (double) endFrame / sampleRate : 0.0;
            }
        };

        /** An explicit imported link group (FR-CM-6 / FR-MM-5). The import
            default pairs `<prefix>_l` + `<prefix>_r`; the group is data, so a
            user may later break or create one without renaming anything. */
        struct LinkGroup
        {
            juce::String id;            ///< e.g. `pair_room`.
            juce::String kind;          ///< `"stereo_pair"` today.
            juce::String leadRole;      ///< The control owner (`*_l` by default).
            juce::StringArray roles;    ///< Members in channel order.
        };

        struct LoadResult
        {
            bool success = false;
            juce::String error;
            /** The loaded session; null when `success` is false. */
            std::unique_ptr<StudioProject> project;
        };

        /** Loads `path`, which may be the project/recording directory or one of
            its JSON manifests. Never writes to disk. Returns a failed result with
            a user-facing `error` when the session is not a valid v3 session. */
        static LoadResult load (const juce::File& path);

        Kind getKind() const noexcept                       { return kind; }
        const juce::File& getRoot() const noexcept          { return root; }
        const juce::File& getStudioDirectory() const noexcept { return studioDirectory; }
        const juce::File& getRecordingJson() const noexcept { return recordingJson; }
        const juce::File& getSessionJson() const noexcept   { return sessionJson; }

        const juce::String& getSchemaVersion() const noexcept { return schemaVersion; }
        const juce::String& getSlug() const noexcept          { return slug; }
        const juce::String& getConcert() const noexcept       { return concert; }
        const juce::String& getSessionId() const noexcept     { return sessionId; }
        const juce::String& getCreatedAt() const noexcept     { return createdAt; }
        const juce::String& getStatus() const noexcept        { return status; }
        int getSampleRate() const noexcept                    { return sampleRate; }

        const std::vector<Channel>& getChannels() const noexcept   { return channels; }
        const std::vector<Marker>& getMarkers() const noexcept     { return markers; }
        const std::vector<LinkGroup>& getLinkGroups() const noexcept { return linkGroups; }
        const juce::StringArray& getWarnings() const noexcept      { return warnings; }

        /** Longest source channel in seconds (0 when empty). */
        double getLengthSeconds() const;

        /** One-line read-only provenance for status bars (FR-CM-7), e.g.
            `Lissa Day 04.12.26 · lissa-day-041226 · 4 ch · 48 kHz`. */
        juce::String getProvenanceText() const;

        /** True when the session is a bare recording root (the studio must warn
            that its state is written next to the recording). */
        bool isRecordingSession() const noexcept { return kind == Kind::recordingSession; }

        //==========================================================================
        /** Sidecar written to `<studio>/notes.json` (FR-CM-4). It records the
            provenance, the role→track map, the imported markers/regions and the
            link groups, so a reopened studio project can be audited without
            re-parsing the (possibly changed) cm session. */
        struct Notes
        {
            int version = 1;
            juce::String studioVersion;
            juce::String sourceKind;        ///< `concert-project` | `recording-session`.
            juce::String sourceRoot;        ///< Absolute project/recording root (display only).
            juce::String recordingFile;     ///< Root-relative manifest path.
            juce::String schemaVersion;
            juce::String slug;
            juce::String concert;
            juce::String createdAt;
            juce::String status;
            int sampleRate = 0;
            int channelCount = 0;

            juce::Array<juce::var> tracks;      ///< { trackIndex, channelIndex, role, name, file }
            /** The MARKER SET OF THE EDIT (the source of truth, D33) as of
                `markersWrittenAt`: `{ id, kind, label, startFrame, endFrame,
                startSeconds, endSeconds, source: "editor" }`. Refreshed by every
                marker authoring call (and on open), so the copy follows the session. */
            juce::Array<juce::var> markers;
            /** The import SNAPSHOT (`raw/recording.json`'s `edits.markers`), kept as
                the pre-authoring record: `{ id, kind, label, startFrame, endFrame,
                startSeconds, endSeconds }`. Written only; never read back (D33). */
            juce::Array<juce::var> importMarkers;
            /** UTC ISO-8601 stamp of the last marker-set write (empty in files
                written before this field existed). */
            juce::String markersWrittenAt;
            juce::Array<juce::var> linkGroups;  ///< { id, kind, leadRole, roles[], trackIndices[] }
            /** R2b-1: the Inputs/Tracks model (enabled inputs, bindings, arm) as
                JSON; empty when the studio has not adopted the model yet. */
            juce::var inputTrackModel;
            /** R4b / FR-RTM-14: the routing matrix AUDIT copy — `{ sends[], preset,
                changedAt, source: "edit" }`. Written only: the Edit state is the
                source of truth and this block is never read back (D33). */
            juce::var routing;
            juce::StringArray warnings;

            juce::var toVar() const;
            static bool fromVar (const juce::var&, Notes&, juce::String& error);
        };

        /** Writes `notes` to `<studio>/notes.json`. Returns false (and leaves a
            reason in `error`) when the file cannot be written. */
        static bool writeNotesFile (const juce::File& studioDirectory, const Notes&, juce::String& error);

        /** Reads `<studio>/notes.json`. Returns false when missing or invalid —
            the caller then treats the project as "no sidecar yet". */
        static bool readNotesFile (const juce::File& studioDirectory, Notes&, juce::String& error);

        //==========================================================================
        /** Sanitised role/file stem used when `channels[].fileName` is absent
            (`NN_<sanitised role>.wav`, cm data rules). */
        static juce::String fileStemForChannel (int index, const juce::String& role);

    private:
        Kind kind = Kind::concertProject;
        juce::File root;             ///< Project (cm) or recording root.
        juce::File studioDirectory;  ///< `<root>/studio`.
        juce::File recordingJson;    ///< `raw/recording.json` or `record.json`.
        juce::File sessionJson;      ///< `session.json` (cm project only, may not exist).

        juce::String schemaVersion;
        juce::String slug;
        juce::String concert;
        juce::String sessionId;
        juce::String createdAt;
        juce::String status;
        int sampleRate = 48000;

        std::vector<Channel> channels;
        std::vector<Marker> markers;
        std::vector<LinkGroup> linkGroups;
        juce::StringArray warnings;
    };
}
