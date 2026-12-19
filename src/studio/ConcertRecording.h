// raw-radio-studio — concert-master compatible recording session (Epic 9, stage R2-A1).
//
// The studio can record a **concert-master (cm) recording session**: one WAV per
// input channel named exactly like `cm-record` writes it, plus the two manifests
// that make the result readable by `cm-record`/`cm import` without conversion:
//
//   <parent>/<slug>/
//     record.json                 # cm session contract, schemaVersion "3"
//     journal.jsonl               # append-only frame journal (minimal, FR-JRN)
//     audiofiles/NN_<role>.wav    # mono, 48 kHz, 24-bit int, one per channel
//
// Nothing here touches the audio thread: the Tracktion take files are written by
// the engine exactly as before (the only change is *where* the transport asks for
// the file name), and this module observes them from the message thread (sizes
// for the journal, headers/hashes at finalize). The ordinary (non-concert)
// recording path is untouched: `StudioEngineBehaviour::getFileForNewAudioRecording`
// keeps its `Recordings/<session>_<track>_Take_<n>.wav` naming until a concert
// session installs a namer.
//
// Contract notes (`concert-master/docs/RECORDER_SPEC.md` §6.4/§6.5 and
// `docs/record.schema.json`):
//
//   * `channels[].fileName` = `NN_<sanitize_role(role)>.wav` (DATA-32/33);
//   * `channels[]` are 1..N in track order, `hardwareInput` is 1-based;
//   * `clips[]` (v3) holds one whole-file clip per channel at `timelineStartFrame`
//     = 0 — the studio records a single take per session (cm appends a new take
//     to the same WAV; the studio refuses a second pass instead of overwriting);
//   * `journal.jsonl` is the minimal cm shape: `header`, periodic `frames`
//     (<= 2 s apart), `xrun` on a detected stream gap, `stop`;
//   * `files[].sha256` is the whole-file digest; it is filled asynchronously
//     after the take (the message thread must not hash gigabytes) or
//     synchronously on explicit request (tests).
//
// This module is engine-free (JUCE core + audio-formats) so the whole format can
// be unit-tested without audio hardware.

#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <memory>
#include <vector>

namespace rrs
{
    /** One capture channel of a concert session (1-based `index` = `NN`). */
    struct ConcertChannel
    {
        int index = 0;                  ///< 1..32, unique.
        juce::String role;              ///< Sanitised role, `[a-z0-9_]`.
        juce::String name;              ///< Human name (`Kick`, `Room L`, …).
        int hardwareInput = 0;          ///< 1-based device input that feeds it.
    };

    /** What the user asked for (raw, before sanitisation/validation). */
    struct ConcertSessionRequest
    {
        juce::File parentDirectory;     ///< Session root = `<parent>/<slug>`.
        juce::String slug;              ///< Empty -> derived from `concert`.
        juce::String concert;           ///< Human concert name (required).
        juce::String language = "ru";   ///< `ru` | `en` (DATA-21).
        juce::String presetId;          ///< Display only (never written to the document).
        juce::StringArray roles;        ///< 1..32 raw roles, one per channel.
        juce::StringArray names;        ///< Optional display names (same count).
        /** 1-based device input per role (same count). Empty = identity map
            (role i comes from input i). A sparse map (1,2,9,10) keeps the session
            channels numbered 1..N while `hardwareInput` stays the real input. */
        std::vector<int> inputs;
        /** Adjacent hardware-input pairs edited as one strip (`room_l`+`room_r`).
            The take is still two mono files. */
        std::vector<std::pair<int, int>> pairs;

        // Device snapshot (filled by `Session` from the live engine).
        juce::String deviceKind;        ///< e.g. `XR18` (free form, non-empty).
        juce::String deviceName;
        juce::String deviceBackend = "none"; ///< `coreaudio` | `alsa` | `none`.
        juce::String deviceId;
        int bufferFrames = 0;
        int sampleRate = 48000;         ///< Only 48000 is accepted (DATA-06).
        int bitDepth = 24;              ///< Only 24 (int24) is accepted.
        /** Compute the whole-file sha256 in `finalize()` instead of a background
            pass. A headless run that exits right after finalize needs it. */
        bool synchronousHashes = false;

        /** Known take length in seconds (0 = unknown: the UI/`--seconds` path).
            Drives the pre-recording disk preflight and the preallocation size. */
        double durationLimitSeconds = 0.0;
    };

    /** The validated, on-disk shape of a session (pure data, unit-testable). */
    class ConcertSessionPlan
    {
    public:
        /** Validates `request` and builds the plan. On failure `error` explains
            why and `plan` is untouched; recoverable input problems (a role that
            had to be sanitised, a missing display name) are appended to
            `warnings`. The parent directory is created here. */
        static bool fromRequest (const ConcertSessionRequest& request,
                                 ConcertSessionPlan& plan,
                                 juce::String& error,
                                 juce::StringArray& warnings);

        // --- pure helpers (exposed for the UI and the unit tests) -----------
        /** DATA-32: transliterate -> slug (dashes) -> `_`, empty becomes
            `unknown`. */
        static juce::String sanitizeRole (const juce::String& role);
        /** DATA-03: path-safe concert slug (`a-z0-9-`, max 64), `concert` when
            the input has no usable characters. */
        static juce::String slugify (const juce::String& concert);
        /** DATA-33: `NN_<sanitize_role(role)>.wav`. */
        static juce::String fileNameForChannel (int index, const juce::String& role);
        /** DATA-02: `rec-YYYYMMDD-HHMMSS-<6 lowercase hex>`. */
        static juce::String makeSessionId (juce::int64 nowMs, juce::uint32 randomBits);
        /** Built-in role presets (mirrors the cm recorder presets by role/name):
            `band-18`, `band-8`, `board-2`. Unknown ids return an empty array. */
        static juce::StringArray presetRoles (const juce::String& presetId);
        static juce::StringArray presetNames (const juce::String& presetId);
        /** Preset ids, in menu order. */
        static juce::StringArray presetIds();
        /** Default role for channel `index` (`mic_1`, `mic_2`, …). */
        static juce::String defaultRole (int index);

        // --- disk guard (FR-CAP-10/22) --------------------------------------
        /** Bytes one take needs: `channels * 48000 * 3` per second. */
        static juce::int64 bytesForSeconds (int channels, double seconds);
        /** The duration the disk guard/preallocation assumes when the take length
            is unknown (15 min, the cm recorder's start reservation). */
        static constexpr double defaultReservationSeconds = 900.0;
        /** Head-room kept free on top of the take's own requirement. */
        static constexpr juce::int64 minimumReserveBytes = (juce::int64) 2 * 1024 * 1024 * 1024;

        /** Pre-flight against the volume's free space. Pure (the caller supplies
            `freeBytes`), so the refusal path is unit-testable without a disk.
            `neededBytes` is the take's own requirement (duration limit or the
            15 min reservation), `reserveBytes` the head-room kept free. Fills
            `error` with a human message when there is not enough space. */
        bool checkFreeSpace (juce::int64 freeBytes, juce::String& error,
                             juce::int64& neededBytes, juce::int64& reserveBytes) const;

        /** Free-form variant used by the UI model (no plan needed). */
        static bool checkFreeSpaceFor (int channels, double durationLimitSeconds,
                                       juce::int64 freeBytes, juce::String& error,
                                       juce::int64& neededBytes, juce::int64& reserveBytes);

        // --- plan data ------------------------------------------------------
        const juce::File& getRoot() const noexcept                   { return root; }
        const juce::String& getSessionId() const noexcept            { return sessionId; }
        const juce::String& getSlug() const noexcept                 { return slug; }
        const juce::String& getConcert() const noexcept              { return concert; }
        const juce::String& getLanguage() const noexcept              { return language; }
        const juce::String& getPresetId() const noexcept              { return presetId; }
        const juce::String& getDeviceKind() const noexcept            { return deviceKind; }
        const juce::String& getDeviceName() const noexcept            { return deviceName; }
        const juce::String& getDeviceBackend() const noexcept         { return deviceBackend; }
        const juce::String& getDeviceId() const noexcept              { return deviceId; }
        const juce::String& getCreatedAt() const noexcept             { return createdAt; }
        int getBufferFrames() const noexcept                          { return bufferFrames; }
        double getDurationLimitSeconds() const noexcept                { return durationLimitSeconds; }
        int getSampleRate() const noexcept                            { return sampleRate; }
        int getBitDepth() const noexcept                              { return bitDepth; }
        bool getSynchronousHashes() const noexcept                    { return synchronousHashes; }

        const std::vector<ConcertChannel>& getChannels() const noexcept { return channels; }
        const std::vector<std::pair<int, int>>& getPairs() const noexcept { return pairs; }

        /** `<root>/record.json`. */
        juce::File getRecordFile() const;
        /** `<root>/journal.jsonl`. */
        juce::File getJournalFile() const;
        /** `<root>/audiofiles`. */
        juce::File getAudioDirectory() const;
        /** Absolute path of a channel's WAV, or an empty File for a bad index. */
        juce::File fileForChannel (int channelIndex) const;
        /** Root-relative path written to `files[].path` (`audiofiles/NN_role.wav`). */
        static juce::String relativeFilePath (int channelIndex, const juce::String& role);

    private:
        juce::File root;
        juce::String sessionId, slug, concert, language, createdAt, presetId;
        juce::String deviceKind, deviceName, deviceBackend, deviceId;
        int bufferFrames = 0;
        int sampleRate = 48000;
        int bitDepth = 24;
        bool synchronousHashes = false;
        double durationLimitSeconds = 0.0;
        std::vector<ConcertChannel> channels;
        std::vector<std::pair<int, int>> pairs;   ///< Hardware-input pairs (1-based).
    };

    /** Writes one concert session: `record.json`, `journal.jsonl` and the
        per-channel bookkeeping around the engine-recorded WAVs.

        Message-thread only (it is driven by `Session`'s timer), except the
        optional background hash pass, which only reads finished files and
        rewrites `record.json` atomically. */
    class ConcertRecorder
    {
    public:
        /** What the recorder measured from a take's WAV. */
        struct WavInfo
        {
            bool valid = false;
            juce::int64 dataOffset = 0;     ///< First payload byte.
            juce::int64 frames = 0;
            juce::int64 dataBytes = 0;
            int channels = 0;
            int bitsPerSample = 0;
            double sampleRate = 0.0;
            bool rf64 = false;
        };

        /** Walks the RIFF/RF64 chunk list (fmt + data, plus any `bext`/`iXML`
            the engine wrote) and derives frames from the payload. Re-read on
            every call, so a growing file can be polled. */
        static WavInfo readWavInfo (const juce::File& file);

        /** Whole-file SHA-256 (lowercase hex), or an empty string on error. */
        static juce::String sha256OfFile (const juce::File& file);

        explicit ConcertRecorder (ConcertSessionPlan plan);
        ~ConcertRecorder();

        /** Creates `<root>/audiofiles`, writes `record.json` (status
            `recording`) and opens `journal.jsonl` (the `header` event is
            deferred until the take files exist, so its `dataOffset` is real). */
        bool begin (juce::String& error);

        /** Records where the engine writes `channelIndex`'s take for the CURRENT
            segment. Called from the recording-file namer on the message thread.
            Also hard-links the file to a protected twin, so a Tracktion graph
            rebuild mid-take (`clearNodes()` discards the recording context and
            unlinks the take) cannot destroy the audio we already have. */
        void noteTakeFile (int channelIndex, const juce::File& file);

        /** Starts segment `segment` (1-based). The first segment is implicit at
            `begin`; every engine discard restarts the take into a new segment.
            Emits `take.restarted` (segment, framesAtRestart) and remembers the
            moment of the loss so a `take.gap` event can be derived. */
        void beginSegment (int segment);

        /** The current (1-based) segment index. */
        int getSegmentIndex() const noexcept              { return segmentIndex; }

        /** Engine path of a channel's segment (`audiofiles/.take/NN_role.segK.wav`). */
        juce::File segmentFileFor (int channelIndex, int segment) const;

        /** True when the current segment's file was unlinked by the engine and no
            audio of the new segment has been seen yet — i.e. the take must be
            restarted (or finalized degraded). */
        bool segmentLost() const noexcept                 { return currentSegmentLost; }

        /** How many times the take was restarted after an engine discard. */
        int getRestartCount() const noexcept              { return segmentIndex - 1; }

        /** One wall-clock gap between segments (frames at 48 kHz). */
        struct Gap
        {
            juce::int64 startFrame = 0;   ///< Timeline frame where audio is missing.
            juce::int64 frames = 0;       ///< Estimated missing frames.
        };

        /** Gaps detected across restarts (empty when nothing was lost). */
        const std::vector<Gap>& getGaps() const noexcept   { return gaps; }

        /** Periodic bookkeeping: `frames` (<= 2 s apart) and gap detection. */
        void tick();

        //==========================================================================
        /** Everything the final status/reason depends on, gathered once so the decision
            itself is PURE (unit-tested without a recorder). */
        struct FinalizeSignals
        {
            /** True once a take actually began (the engine asked for a take file, a
                segment restarted, or the device was lost while recording). A
                prepared-but-never-started session (FR-CAP-28 Open, or a session
                closed before any take) finalizes as `planned` (cm schema DATA-04)
                instead of a misleading `failed` / `channel-error`. */
            bool takeStarted = false;
            bool deviceLost = false;          ///< a REAL `device.lost` (`noteDeviceLost`)
            bool interrupted = false;         ///< the engine unlinked a take file
            bool anyChannelMissing = false;
            bool lengthsDiffer = false;
            /** Frames lost across restarts (all gaps, both kinds below). */
            juce::int64 gapFrames = 0;
            /** Frames lost to gaps that END inside the startup window — the engine's
                post-start device-list rebuild lands there, before any material is
                recorded, so it is a NOTE, not a degradation (owner field report, XR18). */
            juce::int64 startGapFrames = 0;
            /** Frames lost to gaps AFTER the startup window: the performance lost audio
                in the middle of the set, which stays `degraded` / `interrupted`. */
            juce::int64 lateGapFrames = 0;
            /** An interruption (the engine discarded the segment) happened AFTER the
                startup window. The measured gap can be ZERO there (a restarted segment
                that never produced a frame writes no `take.gap`), so this signal keeps
                such a hole a degradation (review D2). */
            bool interruptedAfterWindow = false;
            /** Stream gaps the recorder reported. TELEMETRY ONLY: the count is derived
                from the wall clock (`expected - written`), so a stalled message thread
                also shows up here — it never makes a take `degraded` (review M2). */
            int xruns = 0;
            int restarts = 0;                 ///< segment restarts (> 0 without loss: fine)
            juce::int64 maxFrames = 0;        ///< longest measured channel
        };

        /** `status` + `degradedReason` for a finished take.

            `device-lost` is reserved for a REAL device loss. Data actually missing (a
            channel with no audio, unequal lengths, frames lost to a restart AFTER the
            startup window) is `degraded` / `channel-error`. A restart inside the startup
            window (`startGapWindowSeconds`) — the engine's post-start device rebuild, which
            happens before the take holds any material — and a restart that lost NOTHING are
            `completed`: the files are complete and equal-length, and the loss (if any) is
            recorded as a warning plus `getStartGapFrames()` (the cm enum has no value for
            it, and `summary` is closed by the schema). */
        static juce::String classifyForFinalize (const FinalizeSignals&,
                                                juce::String& degradedReason);

        /** The STUDIO-side cause for the journal/report (`record.json`'s enum cannot carry
            it): `device-lost`, `channel-error`, `interrupted`, `start-gap`,
            `take-restart`, or empty for a clean take. `xrun` is NOT a cause: it is
            telemetry (see `FinalizeSignals::xruns`). */
        static juce::String degradedCauseForSignals (const FinalizeSignals&);

        /** `FinalizeSignals` read from this recorder (after `finalize` they describe the
            finished take; before it, what is known so far). */
        FinalizeSignals collectFinalizeSignals() const;

        /** Studio-side cause of this take (see `degradedCauseForSignals`). */
        juce::String getDegradedCause() const;

        /** Frames lost to a restart that happened inside the startup window (see
            `startGapWindowSeconds`). A NOTE for the report/warning, never a degradation
            when the channel files are intact and equal-length. */
        juce::int64 getStartGapFrames() const;

        /** Window (seconds from the timeline start) inside which a restart is the engine's
            post-start rebuild: 5 s. The observed artefact starts at ~0.9 s and ends at
            ~2.7 s, and a 3 s window left only 267 ms of margin against a 100 ms tick — one
            slower rebuild would have made the take `degraded` again (review D5). The first
            five seconds of a concert are count-in / room noise, so nothing musical can be
            lost there. */
        static constexpr double startGapWindowSeconds = 5.0;

        /** Splits restart gaps by the startup window (`startGapWindowSeconds`): frames
            whose gap starts AND ends inside it go to `startGapFrames`, everything else to
            `lateGapFrames` (a gap that starts inside and ends OUTSIDE is late). Pure, so
            the boundary is unit-tested (review D6). */
        static void splitGapsByWindow (const std::vector<Gap>& gaps, int sampleRate,
                                       juce::int64& startGapFrames,
                                       juce::int64& lateGapFrames);

        /** Finalises: `files[]` (frames/bytes/sha256), `clips[]`, `summary`,
            the `stop` event and the final `record.json`. `status` is `completed`
            unless a channel is missing or its length differs (`degraded` /
            `failed`, `degradedReason: channel-error`); a session whose take never
            started (no take file / no device loss) is `planned` (cm DATA-04, no
            degraded reason). When `synchronousHashes`
            is false the digests are filled by a background pass (the document is
            valid without them — DATA-15 marks `sha256` optional). */
        bool finalize (bool synchronousHashes = false);

        bool isActive() const noexcept                    { return active; }
        bool isFinalized() const noexcept                 { return finalized; }
        const juce::String& getLastError() const noexcept { return lastError; }
        const ConcertSessionPlan& getPlan() const noexcept { return plan; }
        juce::File getRecordFile() const                  { return plan.getRecordFile(); }

        /** True once this take's files were seen (the take really produced audio). */
        bool hasTakeFiles() const noexcept                { return takeFilesStarted; }

        /** True once the take actually began (the engine requested a take file, a
            segment restarted, or the take was interrupted). A prepared-only session
            (FR-CAP-28 Open) that never rolled stays false — a device loss while it
            waits must not turn it into a failed take. */
        bool hasTakeStarted() const noexcept
        {
            return takeAttempted || takeFilesStarted || interrupted || segmentIndex > 1;
        }

        /** `journal.lastSeq` (0 before `begin`). */
        int getLastSeq() const noexcept                   { return seq; }

        /** Shortest measured channel in frames (0 before the first file). */
        juce::int64 getTakeFrames() const noexcept        { return lastMinFrames; }

        /** Sum of the payload bytes measured across channels (settle check). */
        juce::int64 getTotalBytes() const noexcept;

        /** Absolute take path of a channel, or an empty File for a bad index. */
        juce::File fileForChannel (int channelIndex) const { return plan.fileForChannel (channelIndex); }

        /** How many stream gaps the recorder reported. */
        int getXrunCount() const noexcept                 { return xrunCount; }

        /** Total frames the restarts lost (sum of `gaps[]`). */
        juce::int64 getGapsTotalFrames() const noexcept;

        /** Frames trimmed from the longest channels at finalize (equal lengths). */
        juce::int64 getTrimmedFrames() const noexcept     { return trimmedFrames; }

        /** Bytes reserved on disk for the take (preallocation). */
        juce::int64 getPreallocatedBytes() const noexcept { return preallocatedBytes; }

        /** True when the audio device disappeared during the take (the session is
            finalized `degraded` / `device-lost`; there is no auto-resume). */
        bool wasDeviceLost() const noexcept               { return deviceLost; }

        /** Records the device loss in the journal; the caller stops + finalizes. */
        void noteDeviceLost (const juce::String& reason);

        /** Flushes/fsyncs the take files Tracktion is writing (`fsync` on the
            inode, so a crash right after this leaves complete data on disk). */
        bool flushAndSync();

        /** Files of the CURRENT segment (for the in-progress header finaliser). */
        juce::Array<juce::File> activeSegmentFiles() const;

        /** True when the engine unlinked a take file mid-take (the audio was kept
            through the protected twin; the session is finalized degraded). */
        bool wasInterrupted() const noexcept              { return interrupted; }

        /** Non-fatal problems (currently: the filesystem refused the hard-link
            crash protection). */
        const juce::StringArray& getWarnings() const noexcept { return sessionWarnings; }

        /** Wall-clock time of the first recorded frame (0 before it). This is the
            `summary.startedAt` stamp — not the process or session start. */
        juce::int64 getFirstFrameTimeMs() const noexcept  { return firstFrameMs; }

        /** Re-reads `record.json` (used by the tests to observe the asynchronous
            hash pass). */
        juce::var readRecordJson() const;

    private:
        /** One take segment of one channel (the engine writes a new file after
            every graph rebuild; the recorder concatenates them at finalize). */
        struct Segment
        {
            juce::File file;              ///< The path the engine writes.
            juce::File protectedFile;     ///< Hard-link twin of this segment.
            juce::int64 frames = 0;
            juce::int64 dataOffset = 0;
            juce::int64 bytes = 0;
            juce::int64 reservedBytes = 0;   ///< Preallocated extent for this segment.
            int numChannels = 0;
            int bitsPerSample = 0;
            double sampleRate = 0.0;
            bool measured = false;
            bool lost = false;            ///< The engine unlinked this segment.
            bool rf64 = false;
        };

        struct ChannelState
        {
            std::vector<Segment> segments;   ///< Index 0 = segment 1.
            juce::int64 measuredFrames = 0;  ///< Frames of the assembled take.
            bool measured = false;           ///< The assembled file exists.
        };

        Segment& currentSegment (size_t channel);

        /** True when the CURRENT segment already produced frames. */
        bool takeFilesStartedForSegment() const;

        /** Creates/refreshes the hard-link twin of a segment (POSIX `link()`: a
            second name for the same inode, so an unlink of the engine's path
            keeps the data). */
        bool protectSegment (size_t channel, Segment&);

        juce::File protectedSegmentFileFor (int channelIndex, int segment) const;

        /** Concatenates the segment payloads of `channelIndex` into
            `audiofiles/NN_<role>.wav` (24-bit/48 kHz mono, sample exact), capped at
            `limitFrames` so every channel ends up with exactly the same length
            (`cm` rejects a session whose channel lengths differ). A single
            full-length segment is renamed instead of copied. */
        bool assembleChannel (size_t channelIndex, juce::int64 limitFrames, juce::String& error);

        juce::var buildDocument (const juce::String& status,
                                 const juce::String& degradedReason,
                                 bool finalised,
                                 bool withHashes) const;
        bool writeRecord (const juce::String& status, juce::String& error);
        void appendJournal (juce::var event);
        void appendHeaderEvent();
        void appendFramesEvent (juce::int64 nowMs);
        void appendXrunEvent (juce::int64 lostFrames, juce::int64 nowMs);
        juce::String statusForFinalize (juce::String& degradedReason) const;

        ConcertSessionPlan plan;
        std::vector<ChannelState> channels;
        std::unique_ptr<juce::FileOutputStream> journal;
        juce::StringArray sessionWarnings;

        bool active = false;
        bool finalized = false;
        bool takeFilesStarted = false;
        /** A take file was requested from the recorder namer (the take began) —
            separates "prepared, never recorded" (`planned`) from "started, no audio"
            (`failed` / `channel-error`). */
        bool takeAttempted = false;
        bool headerWritten = false;
        bool interrupted = false;
        bool currentSegmentLost = false;
        bool deviceLost = false;
        bool warnedAboutProtection = false;
        juce::int64 trimmedFrames = 0;
        juce::int64 preallocatedBytes = 0;
        int segmentIndex = 1;
        int seq = 0;
        int xrunCount = 0;
        juce::int64 droppedFrames = 0;
        juce::int64 lossAtMs = 0;
        juce::int64 framesAtLoss = 0;
        /** Take frames at the FIRST interruption (-1 = none): tells a startup restart
            from a hole in the middle of the set even when no gap was measurable. */
        juce::int64 firstInterruptFrame = -1;
        juce::int64 segmentStartMs = 0;
        juce::int64 segmentEmptySinceMs = 0;
        std::vector<Gap> gaps;

        juce::int64 takeStartMs = 0;
        juce::int64 lastFramesEventMs = 0;
        juce::int64 lastGapBaselineFrames = 0;
        juce::int64 lastMinFrames = 0;
        juce::int64 startedAtMs = 0;
        juce::int64 firstFrameMs = 0;
        juce::int64 finishedAtMs = 0;

        juce::String lastError;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConcertRecorder)
    };
}
