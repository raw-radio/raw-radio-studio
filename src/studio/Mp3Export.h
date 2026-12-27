// raw-radio-studio — stream a mastered WAV into a verified 320 kbps CBR MP3.
//
// `encodeFromWav` reads the rendered (mastered) 24-bit WAV through JUCE's
// `WavAudioFormat` as float, encodes with the vendored LAME 3.100 (48 kHz,
// 320 kbps CBR, joint stereo / mono, quality 2, no VBR tag, automatic ID3 off),
// prepends a deterministic ID3v2.3 tag (`Id3Tags`) and then VERIFIES the file:
//
//   * the ID3v2.3 tag parses back and matches the requested fields;
//   * `juce::MP3AudioFormat` decodes the file: sample rate, channels and
//     duration within one MPEG frame (1152 / 48000 s) of the WAV;
//   * every MPEG audio frame is MPEG-1 Layer III, CBR 320 kbps, same rate;
//   * the decoded audio is measured with the engine's own meter (the same
//     `te::LoudnessMeter` pass `WavExport::measureFile` uses) for the report.
//
// Any failure returns false + `error`; the caller deletes the temp file.

#pragma once

#include <juce_core/juce_core.h>

#include <cstdint>
#include <vector>

#include "studio/Id3Tags.h"

namespace rrs
{
    /** Result of one MP3 encode + verification (feeds the `.report.json`
        `mp3` block). */
    struct Mp3ExportResult
    {
        double sampleRate = 48000.0;
        int channels = 2;
        int bitrateKbps = 320;
        bool cbr = true;
        juce::String tagVersion = "ID3v2.3";
        juce::int64 sizeBytes = 0;
        double durationSeconds = 0.0;

        bool measuredValid = false;
        float integratedLufs = 0.0f;
        float truePeakDb = 0.0f;
        float samplePeakDb = 0.0f;
        juce::String measureError;
    };

    namespace mp3export
    {
        /** MP3 bitrate fixed by the studio export contract. */
        inline constexpr int bitrateKbps = 320;

        /** MPEG-1 Layer III frame size in samples (duration tolerance = 1 frame). */
        inline constexpr int mpeg1Layer3FrameSamples = 1152;

        /** True when a byte buffer starts with an MPEG-1 Layer III frame header
            and this frame is 320 kbps CBR (used by the frame scan and tests). */
        struct FrameInfo
        {
            bool valid = false;
            int sampleRate = 0;
            int bitrateKbps = 0;
            int frameBytes = 0;
            int channels = 0;   // 1 = mono, 2 = stereo/joint
            bool padding = false;
        };

        FrameInfo parseFrameHeader (const std::uint8_t* data, std::size_t size);

        /** Scans the MPEG frames after an optional ID3v2.3 tag: every frame must
            be MPEG-1 Layer III, CBR 320, same sample rate; returns false + reason
            on any gap/other bitrate. Fills `firstSampleRate`/`firstChannels`/
            `frameCount`/`audioBytes`. */
        bool verifyMpegFrames (const std::vector<std::uint8_t>& bytes, int& sampleRate,
                               int& channels, int& frameCount, juce::String& error);
    }

    /** Encodes `wavFile` to `mp3File` (which is overwritten/created) and verifies
        it. `tags` is written as ID3v2.3 (empty fields skipped). On failure returns
        false + `error`, leaves no partially written `mp3File` behind. */
    bool encodeFromWav (const juce::File& wavFile, const juce::File& mp3File,
                        const id3::Id3Tags& tags, Mp3ExportResult& result,
                        juce::String& error);

    /** Convenience overload without the verification readings. */
    bool encodeFromWav (const juce::File& wavFile, const juce::File& mp3File,
                        const id3::Id3Tags& tags, juce::String& error);
}
