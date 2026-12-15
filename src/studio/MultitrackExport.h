// raw-radio-studio — raw multitrack export of a region/range (owner request).
//
// The owner wants to hand musicians their song as RAW material: a bit-exact slice of
// every selected track's source clips over a range, one WAV per track, NO rendering
// and NO processing (no fades, no plugins, no gain). "Stems" (processed, pre-master)
// are `StemsExport`; this is the other half.
//
// For each selected track its wave clips are intersected with [start, end) and the
// frames are copied straight from `clip.sourceFile` (honouring the clip's
// `offsetSeconds`), so the samples are IDENTICAL to the source; a gap (no clip) is
// written as silence. Output: `<dir>/NN_<trackName>.wav`, 24-bit, at the SOURCE's
// sample rate (no resampling - bit-exactness wins; concert material is 48 kHz, the
// session rate), with the source's channel count.
//
// Frame maths: `startSample = llround(start * sr)`, `endSample = llround(end * sr)`.
//
// Message-thread only (it reads and writes files on the calling thread; a range slice
// is fast - it is a copy).

#pragma once

#include <JuceHeader.h>

#include <vector>

#include "studio/ExportSelection.h"

namespace rrs
{
    class Session;

    namespace multitrack
    {
        /** One written track. */
        struct ExportedTrack
        {
            int trackIndex = -1;      ///< 0-based engine track index
            juce::File file;
            double seconds = 0.0;
            int sampleRate = 0;
            int channels = 0;
        };

        struct Outcome
        {
            std::vector<ExportedTrack> written;
            juce::StringArray errors;   ///< "error: ..." lines; an empty list = success
        };

        /** 0-based indices of the audio tracks that carry at least one WAVE clip (the
            default selection: MIDI tracks and cue returns are not raw audio). */
        std::vector<int> defaultTracks (const Session& session);

        /** True when `trackIndex` is an audio track that can be exported raw. */
        bool isRawAudioTrack (const Session& session, int trackIndex);

        /** Slices the tracks over [startSeconds, endSeconds) into `outDir`.
            `endSeconds <= startSeconds` means "the whole session" (the end of the last
            wave clip). `trackIndices` are 0-BASED engine indices (empty = default).
            Refusals (unknown/non-audio track, a track with no wave clips) are reported
            in `errors` and the remaining tracks are still exported. */
        Outcome exportRange (Session& session, const juce::File& outDir,
                             double startSeconds, double endSeconds,
                             const std::vector<int>& trackIndices);

        /** Region / range as `exportsel::RegionRef` list (only the marked REGIONS,
            in timeline order) - what `--region <index|label>` resolves against. */
        std::vector<exportsel::RegionRef> regionsForSelection (const Session& session);
    }
}
