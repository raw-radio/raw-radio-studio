// raw-radio-studio — render report model and atomic file install (FR-MST-6/7).
//
// Pure bookkeeping for the sidecar `<name>.report.json` written next to a
// mastering render (FR-MST-6): the values come from the engine's own meter and
// the render's parameters; this module owns no DSP and touches no Edit. Kept
// free of the Tracktion Engine so it is unit-testable without a device/Edit
// (only JUCE core + the standard library).
//
// P4-1 additions: `masterChain[].version` on every entry (external plugin
// version, or the studio version for built-ins; `"unknown"` when the plugin
// reports none), an explicit `ok` flag and, when the engine measurement fails,
// `measured: null` with a non-empty `measureError` — a failed measurement is
// never silently skipped. Files are written temp-to-sibling + atomic rename so
// a partial write can never replace the previous report.

#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace rrs::render_report
{
    /** Stable non-empty version placeholder used when a plugin reports no
        version (external `PluginDescription::version` is often empty). */
    inline constexpr const char* unknownVersion = "unknown";

    /** Non-empty trimmed version, or `unknownVersion`. */
    inline juce::String versionOrUnknown (juce::String version)
    {
        version = version.trim();
        return version.isEmpty() ? juce::String (unknownVersion) : version;
    }

    /** One entry of the report's `masterChain` (user-visible master-chain
        plugins only: monitor-only system plugins are excluded before this). */
    struct MasterChainEntry
    {
        juce::String name;
        juce::String vendor;
        juce::String version;
        bool builtin = false;
    };

    /** MP3 companion block of the report (present only when an MP3 was written;
        a WAV-only render's report carries no `mp3` key and stays byte-compatible
        with the pre-MP3 format). */
    struct Mp3ReportFields
    {
        bool present = false;
        juce::String file;
        int bitrateKbps = 320;
        bool cbr = true;
        double sampleRate = 48000.0;
        int channels = 2;
        juce::String tagVersion = "ID3v2.3";
        juce::int64 sizeBytes = 0;
        double durationSeconds = 0.0;

        bool measuredValid = false;
        float integratedLufs = 0.0f;
        float truePeakDb = 0.0f;
        float samplePeakDb = 0.0f;
        juce::String measureError;

        double truePeakOverCeilingDb = 0.0;
        juce::String warning;
    };

    /** Fields of the report. `measuredValid == false` means the engine
        measurement failed: the report carries `ok:false`, `measured:null` and
        `measureError` instead of omitting the report. */
    struct ReportFields
    {
        juce::String file;
        bool isRegion = false;
        juce::String regionLabel;
        double regionStart = 0.0;
        double regionEnd = 0.0;
        bool hasScene = false;
        int sceneId = 0;
        juce::String sceneLabel;

        bool measuredValid = false;
        double sampleRate = 0.0;
        int bitDepth = 0;
        double durationSeconds = 0.0;
        float integratedLufs = 0.0f;
        float truePeakDb = 0.0f;
        float samplePeakDb = 0.0f;
        // FR-MM-17 / docs/MONO_CHECK.md §3: additive mono-fold measurement
        // fields of `measured` (engine meter on 0.5*(L+R)).
        float monoSumIntegratedLufs = 0.0f;
        float monoSumTruePeakDb = 0.0f;
        float deltaStereoMonoLu = 0.0f;
        juce::String measureError;

        // FR-MST-2/5: the mastering targets as they were actually applied.
        bool normaliseByLUFS = false;
        float normaliseToLevelDb = -13.5f;
        bool limitTruePeak = true;
        float truePeakCeilingDb = -1.0f;
        bool dither = false;

        std::vector<MasterChainEntry> masterChain;
        juce::String studioVersion;
        juce::String utcDate;

        /** FR-AB-3/P4-3: optional A/B report value (`AbReportSnapshot::toReportVar()`)
            written as `ab` only when non-void (explicitly passed by the caller). */
        juce::var abReport;

        /** FR-MST-3: 1-based track numbers selected for a `--tracks` render.
            Empty = the full mix (no `selection` object is written, so reports of
            an unselected render are byte-compatible with the pre-P4-2 ones). */
        std::vector<int> selectionTrackNumbers;

        /** Optional MP3 companion block (`mp3` key written only when present). */
        Mp3ReportFields mp3;
    };

    /** Builds the report value tree as a `juce::var` (a DynamicObject). */
    juce::var buildRenderReport (const ReportFields& fields);

    /** Timer-safe UTC stamp `YYYY-MM-DDTHH:MM:SSZ` (never local time with a UTC
        label). */
    juce::String currentUtcDate();

    /** Sibling temp path used for atomic replacement of `destination`
        (`<name>.part-<uuid>`). */
    juce::File tempSiblingFor (const juce::File& destination);

    /** Writes `text` in full to `tempFile` (creating its directory). Does NOT
        touch any existing destination. */
    bool writeTextToTempFile (const juce::File& tempFile, const juce::String& text,
                              juce::String& error);

    /** Atomically replaces `destination` with `tempFile` (same directory ->
        POSIX rename). On failure `destination` is left as it was. */
    bool installAtomically (const juce::File& tempFile, const juce::File& destination,
                            juce::String& error);

    /** Convenience: temp write + atomic install. The previous report survives
        any failure before the final rename (never truncated/partially written). */
    bool writeTextAtomically (const juce::File& destination, const juce::String& text,
                              juce::String& error);

    /** Transactional install of TWO files (the rendered WAV and its report):
        preflights both destinations, backs up any existing files to sibling
        `*.bak-<uuid>` paths, installs `tempA` then `tempB`, and rolls BOTH back
        (old files restored, newly installed files removed) if either install
        fails. On success the backups are deleted. On failure the caller still
        owns/cleans the remaining temp files; the previous destination/report are
        never left half-replaced.

        m4: a failed backup/restore carries its reason in `error` (never
        swallowed), and a backup that cannot be deleted after a successful
        install is logged — the installation itself has succeeded. The Windows
        fallback branch composes a fresh failure message without concatenating
        stale error text.

        Known limitation (m6): a crash BETWEEN the two renames (A installed, B
        not yet) can leave the pair half-updated with the previous file under its
        `*.bak-<uuid>` sibling; there is no automatic recovery of that backup. */
    bool installPairAtomically (const juce::File& tempA, const juce::File& destinationA,
                                const juce::File& tempB, const juce::File& destinationB,
                                juce::String& error);

    /** One temp -> destination entry for `installFilesAtomically`. */
    struct InstallEntry
    {
        juce::File temp;
        juce::File destination;
    };

    /** Transactional install of N files (N >= 1): preflights every temp and
        destination, backs up every existing destination to `*.bak-<uuid>`,
        installs all files, and rolls ALL of them back if any single install
        fails. On success the backups are deleted. `installPairAtomically` is
        the two-file wrapper (same behaviour as before); the P1 MP3 export uses
        the three-file form (WAV + report + MP3). */
    bool installFilesAtomically (const std::vector<InstallEntry>& entries,
                                 juce::String& error);

   #if RRS_STUDIO_TEST_HOOKS
    /** Test hook: makes `installPairAtomically` (or the equivalent 2-entry
        install) fail after the first file was installed (rollback path). */
    void setFailSecondInstallForTests (bool shouldFail);

    /** Test hook: makes the N-file install fail after the THIRD file was
        installed (0-based index 2) — exercises the MP3 rollback path. */
    void setFailThirdInstallForTests (bool shouldFail);
   #endif
}
