// raw-radio-studio — reference A/B model: reference discovery, read-only
// reference info, loudness-matched comparison and report snapshot
// (FR-AB-1..3).
//
// The comparison state is transient monitoring state: it is never written
// into the Edit, a recipe, a scene or `notes.json` (FR-AB-4), and the reference
// is only ever opened read-only — never copied into the recording root or the
// concert-master project (FR-AB-1). No DSP lives here (FR-AB-5): the module
// discovers/reads the reference metadata, applies the attenuation-only matched
// gain and formats the deltas for the UI/report. Kept free of Tracktion Engine
// (only JUCE core + audio formats for the read-only header probe) so the unit
// binary covers it without an audio device or an Edit.

#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_formats/juce_audio_formats.h>

#include <optional>

namespace rrs::ab_reference
{
    /** Where the reference came from (FR-AB-1): the `cm` project master, the
        `cm` project mix fallback, or a user-picked WAV. The strings are the
        report's `reference.source` values. */
    enum class AbSource
    {
        projectMaster,
        projectMix,
        userFile
    };

    /** Stable report/JSON spelling: `"project-master"`, `"project-mix"`, `"user"`. */
    juce::String abSourceToString (AbSource source);

    /** Inverse of `abSourceToString`; `std::nullopt` for anything else. */
    std::optional<AbSource> abSourceFromString (const juce::String& text);

    /** Which side of the A/B monitor is audible. Never persisted (FR-AB-4). */
    enum class AbMonitorMode
    {
        mix,
        reference
    };

    /** Measured loudness of one side over the evaluated span. `valid == false`
        means the meter produced no usable reading (e.g. silence -> -inf). */
    struct AbMeasurements
    {
        bool valid = false;
        double integratedLufs = 0.0;
        double truePeakDb = 0.0;
    };

    /** Provenance of the loaded reference (FR-AB-1/FR-AB-3). `isValid()` is
        false and `error` is non-empty when the file could not be opened
        read-only as a non-empty WAV. `measured` is filled by the measurement
        stage (loading only reads the header, so it defaults to invalid). */
    struct AbReferenceInfo
    {
        juce::File file;
        AbSource source = AbSource::userFile;
        juce::String modifiedUtc;
        double sampleRate = 0.0;
        int channels = 0;
        double durationSeconds = 0.0;
        AbMeasurements measured;
        juce::String error;

        bool isValid() const noexcept
        {
            return error.isEmpty()
                   && file.getFullPathName().isNotEmpty()
                   && sampleRate > 0.0
                   && channels > 0
                   && durationSeconds > 0.0;
        }
    };

    /** The evaluated span (a marked region by default, FR-AB-2/FR-MX-7):
        seconds on the shared timeline plus the region's label. */
    struct AbEvaluationRange
    {
        double startSeconds = 0.0;
        double endSeconds = 0.0;
        juce::String label;
    };

    /** Result of an A/B comparison (FR-AB-3): deltas are mix - reference,
        `matchedGainDb` is attenuation-only (`<= 0`). When either measurement is
        not usable the result is invalid and its deltas/matched gain are 0
        (the input measurements and range are still copied for diagnosis). */
    struct AbComparison
    {
        bool valid = false;
        AbMeasurements mixMeasured;
        AbMeasurements referenceMeasured;
        double deltaLufs = 0.0;
        double deltaTruePeakDb = 0.0;
        double matchedGainDb = 0.0;
        AbEvaluationRange evaluated;
    };

    /** Report-ready snapshot of one A/B (FR-MST-6/FR-AB-3): the reference
        provenance, the evaluated span, the mix measurement and the deltas —
        with the reference's own measured LUFS/TP nested under
        `reference.measured`. */
    struct AbReportSnapshot
    {
        bool valid = false;
        AbReferenceInfo reference;
        AbEvaluationRange evaluated;
        AbMeasurements mixMeasured;
        double deltaLufs = 0.0;
        double deltaTruePeakDb = 0.0;
        double matchedGainDb = 0.0;

        /** JSON-shape `juce::var`:
            `{ reference: { file, source, modifiedUtc,
                            measured: { integratedLufs, truePeakDb } },
               evaluated: { start, end, label },
               mixMeasured: { integratedLufs, truePeakDb },
               deltaLufs, deltaTruePeakDb, matchedGainDb }`.
            Returns a void `var` when `! valid`. `reference.file` is the full
            path. */
        juce::var toReportVar() const;

        /** JSON text of `toReportVar()`; empty string when `! valid`. */
        juce::String toJsonString (bool pretty = false) const;
    };

    /** Finds the default reference for a concert-master project (FR-AB-1):
        the newest readable non-empty `*.wav` in `<cm-project>/master/`, or —
        only when that yields nothing — in `<cm-project>/mix/`. The extension
        match is case-insensitive; hidden files (leading `.`), `~` temp files
        and names containing `.part-` are ignored. Ordering is newest
        modification time first, ties broken lexicographically by file name.
        The file is only probed read-only (never copied, created or modified).

        Returns an invalid `juce::File{}` (and a reason in `outError` when
        given) when neither directory holds a readable WAV. `outSource` is set
        only on success. */
    juce::File findDefaultAbReference (const juce::File& cmProjectRoot,
                                       AbSource* outSource = nullptr,
                                       juce::String* outError = nullptr);

    /** Reads one reference's metadata read-only (`WavAudioFormat` +
        `AudioFormatReader` header probe; never writes the file). On failure
        returns an invalid `AbReferenceInfo` with `error` set and fills
        `outError` when given. */
    AbReferenceInfo readAbReferenceInfo (const juce::File& file, AbSource source,
                                         juce::String* outError = nullptr);

    /** Loads a user-picked (or otherwise resolved) reference without copying
        it: same read-only contract as `readAbReferenceInfo`. */
    AbReferenceInfo loadAbReference (const juce::File& file, AbSource source,
                                     juce::String* outError = nullptr);

    /** Attenuation-only loudness-matching gain (FR-AB-3): the louder side is
        attenuated by `|mix - ref|`, so the result is always `<= 0` (a boost is
        never applied, the true peak never rises). Attenuation in LU is applied
        as the same number of dB on the linear gain stage. Non-finite inputs or
        an exact match return 0. */
    double abMatchedGainDb (double mixIntegratedLufs, double refIntegratedLufs);

    /** Compares the mix and reference measurements over `range` (FR-AB-3).
        Both measurements must be `valid` with finite integrated LUFS and true
        peak; otherwise the comparison is invalid with zero deltas/gain
        (`evaluated` and the measured copies are retained). */
    AbComparison computeAbComparison (const AbMeasurements& mix,
                                      const AbMeasurements& reference,
                                      const AbEvaluationRange& range);

    /** Builds the report snapshot from a loaded reference and its comparison.
        Valid only when both are valid; an invalid result is a default
        snapshot with `valid == false`. On success `reference.measured` is
        taken from `comparison.referenceMeasured`. */
    AbReportSnapshot buildAbReportSnapshot (const AbReferenceInfo& reference,
                                            const AbComparison& comparison);

    /** UI/report formatters (ASCII-only, one decimal, explicit sign for a
        non-zero value, `0.0` unsigned, `--` for a non-finite value):
        `"+0.8 LUFS"`, `"-0.4 LUFS"`, `"0.0 LUFS"`, `"-- LUFS"`;
        `formatAbDeltaTruePeak` uses `dBTP`;
        `formatAbMatchedGain` uses `dB` (e.g. `"-0.8 dB"`). */
    juce::String formatAbDeltaLufs (double deltaLufs);
    juce::String formatAbDeltaTruePeak (double deltaTruePeakDb);
    juce::String formatAbMatchedGain (double matchedGainDb);
}
