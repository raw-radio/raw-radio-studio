// raw-radio-studio — WAV -> verified 320 kbps CBR MP3 (see header).

#include "Mp3Export.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include "WavExport.h"
#include "studio/LameEncoder.h"

namespace rrs::mp3export
{
    FrameInfo parseFrameHeader (const std::uint8_t* data, std::size_t size)
    {
        FrameInfo info;

        if (data == nullptr || size < 4)
            return info;

        const std::uint32_t header = ((std::uint32_t) data[0] << 24)
                                     | ((std::uint32_t) data[1] << 16)
                                     | ((std::uint32_t) data[2] << 8)
                                     | (std::uint32_t) data[3];

        if ((header & 0xFFE00000u) != 0xFFE00000u)
            return info;

        const int versionId = (int) ((header >> 19) & 0x3);
        const int layer = (int) ((header >> 17) & 0x3);
        const int bitrateIndex = (int) ((header >> 12) & 0xF);
        const int sampleRateIndex = (int) ((header >> 10) & 0x3);
        const int channelMode = (int) ((header >> 6) & 0x3);
        const bool padding = ((header >> 9) & 0x1) != 0;

        if (versionId != 3)   // MPEG-1
            return info;

        if (layer != 1)       // Layer III
            return info;

        static constexpr int mpeg1Layer3Bitrates[] = {
            0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0
        };
        static constexpr int mpeg1SampleRates[] = { 44100, 48000, 32000, 0 };

        const int bitrate = mpeg1Layer3Bitrates[bitrateIndex];
        const int sampleRate = mpeg1SampleRates[sampleRateIndex];

        if (bitrate <= 0 || sampleRate <= 0)
            return info;

        const int frameBytes = (144 * bitrate * 1000) / sampleRate + (padding ? 1 : 0);

        info.valid = true;
        info.sampleRate = sampleRate;
        info.bitrateKbps = bitrate;
        info.frameBytes = frameBytes;
        info.channels = channelMode == 3 ? 1 : 2;
        info.padding = padding;
        return info;
    }

    namespace
    {
        /** Total bytes of an optional ID3v2 tag at the start of `bytes`. */
        std::size_t id3HeaderBytes (const std::uint8_t* bytes, std::size_t size)
        {
            if (size < 10 || bytes[0] != 'I' || bytes[1] != 'D' || bytes[2] != '3')
                return 0;

            const std::uint32_t tagSize = ((std::uint32_t) (bytes[6] & 0x7F) << 21)
                                          | ((std::uint32_t) (bytes[7] & 0x7F) << 14)
                                          | ((std::uint32_t) (bytes[8] & 0x7F) << 7)
                                          | (std::uint32_t) (bytes[9] & 0x7F);

            return 10 + (std::size_t) tagSize;
        }

        struct FrameScan
        {
            bool ok = false;
            int sampleRate = 0;
            int channels = 0;
            int frameCount = 0;
            juce::String error;
        };

        FrameScan scanBytes (const std::uint8_t* bytes, std::size_t size)
        {
            FrameScan result;
            const std::size_t start = id3HeaderBytes (bytes, size);

            if (start >= size)
            {
                result.error = "No MPEG audio frames after the ID3 tag.";
                return result;
            }

            std::size_t position = start;

            while (position < size)
            {
                const auto info = parseFrameHeader (bytes + position, size - position);

                if (! info.valid)
                {
                    result.error = "Invalid MPEG frame header at byte "
                                   + juce::String ((juce::int64) position);
                    return result;
                }

                if (info.bitrateKbps != bitrateKbps)
                {
                    result.error = "MPEG frame bitrate is " + juce::String (info.bitrateKbps)
                                   + " kbps (expected 320 kbps CBR).";
                    return result;
                }

                if (result.sampleRate == 0)
                {
                    result.sampleRate = info.sampleRate;
                    result.channels = info.channels;
                }
                else if (info.sampleRate != result.sampleRate)
                {
                    result.error = "MPEG sample rate changes mid-stream.";
                    return result;
                }

                if (position + (std::size_t) info.frameBytes > size)
                {
                    result.error = "Truncated MPEG frame at byte "
                                   + juce::String ((juce::int64) position);
                    return result;
                }

                ++result.frameCount;
                position += (std::size_t) info.frameBytes;
            }

            if (result.frameCount == 0)
            {
                result.error = "No MPEG audio frames found.";
                return result;
            }

            result.ok = true;
            return result;
        }

        /** Streams the file's MPEG frames (skips an optional ID3v2 tag) so a long
            export does not have to be held in memory. */
        FrameScan scanFileFrames (const juce::File& file)
        {
            FrameScan result;
            juce::FileInputStream stream (file);

            if (! stream.openedOk())
            {
                result.error = "Could not open the MP3 file.";
                return result;
            }

            const auto fileSize = stream.getTotalLength();

            if (fileSize <= 0)
            {
                result.error = "The MP3 file is empty.";
                return result;
            }

            unsigned char headerBytes[10] {};
            juce::int64 position = 0;

            if (stream.read (headerBytes, 10) == 10
                && headerBytes[0] == 'I' && headerBytes[1] == 'D' && headerBytes[2] == '3')
            {
                const std::uint32_t tagSize =
                    ((std::uint32_t) (headerBytes[6] & 0x7F) << 21)
                    | ((std::uint32_t) (headerBytes[7] & 0x7F) << 14)
                    | ((std::uint32_t) (headerBytes[8] & 0x7F) << 7)
                    | (std::uint32_t) (headerBytes[9] & 0x7F);
                position = 10 + (juce::int64) tagSize;

                if (fileSize - position < 4)
                {
                    result.error = "No MPEG audio frames after the ID3 tag.";
                    return result;
                }
            }

            if (! stream.setPosition (position))
            {
                result.error = "Could not seek to the first MPEG frame.";
                return result;
            }

            while (position < fileSize)
            {
                unsigned char frameHeader[4] {};

                if (stream.read (frameHeader, 4) != 4)
                {
                    result.error = "Truncated MPEG frame header.";
                    return result;
                }

                const auto info = parseFrameHeader (frameHeader, 4);

                if (! info.valid)
                {
                    result.error = "Invalid MPEG frame header at byte "
                                   + juce::String (position);
                    return result;
                }

                if (info.bitrateKbps != bitrateKbps)
                {
                    result.error = "MPEG frame bitrate is " + juce::String (info.bitrateKbps)
                                   + " kbps (expected 320 kbps CBR).";
                    return result;
                }

                if (result.sampleRate == 0)
                {
                    result.sampleRate = info.sampleRate;
                    result.channels = info.channels;
                }
                else if (info.sampleRate != result.sampleRate)
                {
                    result.error = "MPEG sample rate changes mid-stream.";
                    return result;
                }

                if (position + (juce::int64) info.frameBytes > fileSize)
                {
                    result.error = "Truncated MPEG frame at byte " + juce::String (position);
                    return result;
                }

                ++result.frameCount;
                position += info.frameBytes;

                if (! stream.setPosition (position))
                {
                    result.error = "Could not seek to the next MPEG frame.";
                    return result;
                }
            }

            if (result.frameCount == 0)
            {
                result.error = "No MPEG audio frames found.";
                return result;
            }

            result.ok = true;
            return result;
        }

        bool verifyTagInFile (const juce::File& file, const id3::Id3Tags& expected,
                              juce::String& error)
        {
            std::vector<std::uint8_t> wanted;
            juce::String buildError;

            if (! id3::buildId3v23 (expected, wanted, buildError))
            {
                error = "Invalid ID3 tags: " + buildError;
                return false;
            }

            if (wanted.empty())
                return true;

            juce::FileInputStream stream (file);

            if (! stream.openedOk())
            {
                error = "Could not open the MP3 file for tag verification.";
                return false;
            }

            std::vector<std::uint8_t> head (wanted.size() + 16);
            const int read = stream.read (head.data(), (int) head.size());

            if (read < 10)
            {
                error = "Missing ID3v2.3 tag in the MP3 file.";
                return false;
            }

            const auto parsed = id3::parseId3v23 (head.data(), (std::size_t) read);

            if (! parsed.present || parsed.error.isNotEmpty())
            {
                error = "ID3v2.3 tag verification failed: "
                        + (parsed.error.isNotEmpty() ? parsed.error
                                                     : juce::String ("missing"));
                return false;
            }

            if (! id3::sameTags (parsed.tags, expected))
            {
                error = "ID3v2.3 tag does not round-trip.";
                return false;
            }

            return true;
        }
    }

    bool verifyMpegFrames (const std::vector<std::uint8_t>& bytes, int& sampleRate,
                           int& channels, int& frameCount, juce::String& error)
    {
        const auto scan = scanBytes (bytes.data(), bytes.size());
        sampleRate = scan.sampleRate;
        channels = scan.channels;
        frameCount = scan.frameCount;
        error = scan.error;
        return scan.ok;
    }
}

namespace rrs
{
    bool encodeFromWav (const juce::File& wavFile, const juce::File& mp3File,
                        const id3::Id3Tags& tags, Mp3ExportResult& result,
                        juce::String& error)
    {
        error.clear();

        if (! wavFile.existsAsFile())
        {
            error = "The WAV master does not exist: " + wavFile.getFullPathName();
            return false;
        }

        std::vector<std::uint8_t> tagBytes;
        juce::String tagError;

        if (! id3::buildId3v23 (tags, tagBytes, tagError))
        {
            error = tagError.isNotEmpty() ? tagError : juce::String ("Invalid ID3 tags.");
            return false;
        }

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> wavReader (
            wav.createReaderFor (new juce::FileInputStream (wavFile), true));

        if (wavReader == nullptr || wavReader->lengthInSamples <= 0
            || wavReader->sampleRate <= 0.0)
        {
            error = "Could not read the WAV master: " + wavFile.getFullPathName();
            return false;
        }

        const int sourceChannels = (int) wavReader->numChannels;
        const int outChannels = sourceChannels >= 2 ? 2 : 1;
        const int inRate = (int) std::llround (wavReader->sampleRate);

        if (inRate < 32000)
        {
            error = "MP3 320 kbps export requires a sample rate of at least 32 kHz.";
            return false;
        }

        const int outRate = inRate > 48000 ? 48000 : inRate;
        const double sourceSeconds = (double) wavReader->lengthInSamples
                                     / (double) wavReader->sampleRate;

        if (mp3File.getParentDirectory() != juce::File()
            && ! mp3File.getParentDirectory().isDirectory())
            mp3File.getParentDirectory().createDirectory();

        if (mp3File.existsAsFile())
            mp3File.deleteFile();

        auto fail = [&mp3File, &error] (const juce::String& message)
        {
            if (mp3File.existsAsFile())
                mp3File.deleteFile();

            error = message;
            return false;
        };

        {
            juce::FileOutputStream out (mp3File);

            if (! out.openedOk())
                return fail ("Could not write the MP3 file: " + mp3File.getFullPathName());

            if (! tagBytes.empty()
                && (! out.write (tagBytes.data(), (int) tagBytes.size())
                    || out.getStatus().failed()))
                return fail ("Could not write the ID3 tag.");

            LameEncoder encoder;

            if (! encoder.configure (inRate, outChannels, error))
                return fail (error);

            constexpr int blockSize = 4096;
            juce::AudioBuffer<float> buffer (outChannels, blockSize);
            std::vector<std::uint8_t> encoded;
            encoded.reserve (blockSize * 2);

            for (juce::int64 position = 0; position < wavReader->lengthInSamples;
                 position += blockSize)
            {
                const auto samples = (int) juce::jmin ((juce::int64) blockSize,
                                                       wavReader->lengthInSamples - position);

                if (! wavReader->read (&buffer, 0, samples, position, true, outChannels > 1))
                    return fail ("Could not read the WAV master.");

                encoded.clear();

                if (! encoder.encodeFloatBlock (buffer.getReadPointer (0),
                                                outChannels > 1
                                                    ? buffer.getReadPointer (1)
                                                    : nullptr,
                                                samples, encoded, error))
                    return fail (error);

                if (! encoded.empty()
                    && (! out.write (encoded.data(), (int) encoded.size())
                        || out.getStatus().failed()))
                    return fail ("Could not write the MP3 stream.");
            }

            encoded.clear();

            if (! encoder.flush (encoded, error))
                return fail (error);

            if (! encoded.empty()
                && (! out.write (encoded.data(), (int) encoded.size())
                    || out.getStatus().failed()))
                return fail ("Could not write the final MP3 frame.");

            out.flush();

            if (out.getStatus().failed())
                return fail ("Could not finalize the MP3 file.");
        }

        if (! mp3File.existsAsFile() || mp3File.getSize() <= 0)
            return fail ("The MP3 encoder produced no file.");

        // --- verification ------------------------------------------------------
        if (! mp3export::verifyTagInFile (mp3File, tags, error))
            return fail (error);

        // The frame scan is streamed (long exports must not be loaded into RAM).
        {
            const auto scan = mp3export::scanFileFrames (mp3File);

            if (! scan.ok)
                return fail (scan.error);

            if (scan.sampleRate != outRate)
                return fail ("MPEG sample rate mismatch: expected " + juce::String (outRate)
                             + ", found " + juce::String (scan.sampleRate) + ".");

            if (scan.channels != outChannels)
                return fail ("MPEG channel count mismatch.");

            // --- decode verification (JUCE MP3 decoder) ------------------------
            juce::MP3AudioFormat mp3;
            std::unique_ptr<juce::AudioFormatReader> mp3Reader (
                mp3.createReaderFor (new juce::FileInputStream (mp3File), true));

            if (mp3Reader == nullptr || mp3Reader->lengthInSamples <= 0
                || mp3Reader->sampleRate <= 0.0)
                return fail ("Could not decode the MP3 file for verification.");

            if ((int) std::llround (mp3Reader->sampleRate) != outRate)
                return fail ("Decoded MP3 sample rate mismatch.");

            if ((int) mp3Reader->numChannels != outChannels)
                return fail ("Decoded MP3 channel count mismatch.");

            const double decodedSeconds = (double) mp3Reader->lengthInSamples
                                          / (double) mp3Reader->sampleRate;
            const double tolerance = (double) mp3export::mpeg1Layer3FrameSamples
                                     / (double) outRate;

            // LAME 3.100 always adds its 576-sample encoder delay plus at least
            // 576 samples of POSTDELAY flush padding, so a gapless-unaware
            // decoder (juce::MP3AudioFormat) reports the WAV duration + 1..2
            // MPEG frames. Verify against the codec's EXACT expected decoded
            // length (same formula as LAME's lame_encode_flush) within one
            // frame, and keep the decoded duration inside [WAV, WAV + 2 frames].
            {
                const double minAllowed = sourceSeconds - 1.0e-6;
                // Resampled input (>48k) adds LAME's 16-sample resampler delay.
                const double resampleMargin =
                    inRate == outRate ? 0.0 : 32.0 / (double) outRate;
                const double maxAllowed =
                    sourceSeconds + 2.0 * tolerance + resampleMargin + 1.0e-6;

                if (decodedSeconds < minAllowed || decodedSeconds > maxAllowed)
                    return fail ("Decoded MP3 duration " + juce::String (decodedSeconds, 3)
                                 + " s is outside the WAV " + juce::String (sourceSeconds, 3)
                                 + " s + 2 MPEG frames window.");

                if (inRate == outRate)
                {
                    const juce::int64 samplesToEncode = wavReader->lengthInSamples + 576;
                    juce::int64 endPadding =
                        (juce::int64) mp3export::mpeg1Layer3FrameSamples
                        - (samplesToEncode % (juce::int64) mp3export::mpeg1Layer3FrameSamples);

                    if (endPadding < 576)
                        endPadding += mp3export::mpeg1Layer3FrameSamples;

                    const juce::int64 expectedSamples = samplesToEncode + endPadding;
                    const juce::int64 diff = std::abs (mp3Reader->lengthInSamples
                                                       - expectedSamples);

                    if (diff > (juce::int64) mp3export::mpeg1Layer3FrameSamples)
                        return fail ("Decoded MP3 duration " + juce::String (decodedSeconds, 3)
                                     + " s differs from the expected encoded length by more "
                                       "than one MPEG frame.");
                }
            }

            // Decode-level measurement with the ENGINE's own meter (the same
            // te::LoudnessMeter pass the WAV report uses).
            const auto measured = WavExport::measureMp3File (mp3File);

            if (! measured.valid)
                return fail ("Could not measure the decoded MP3: "
                             + (measured.error.isNotEmpty()
                                    ? measured.error
                                    : juce::String ("unknown error")));

            result = Mp3ExportResult {};
            result.sampleRate = mp3Reader->sampleRate;
            result.channels = (int) mp3Reader->numChannels;
            result.bitrateKbps = mp3export::bitrateKbps;
            result.cbr = true;
            result.tagVersion = "ID3v2.3";
            result.sizeBytes = mp3File.getSize();
            result.durationSeconds = decodedSeconds;
            result.measuredValid = true;
            result.integratedLufs = measured.integratedLufs;
            result.truePeakDb = measured.truePeakDb;
            result.samplePeakDb = measured.samplePeakDb;
            result.measureError.clear();
        }

        return true;
    }

    bool encodeFromWav (const juce::File& wavFile, const juce::File& mp3File,
                        const id3::Id3Tags& tags, juce::String& error)
    {
        Mp3ExportResult ignored;
        return encodeFromWav (wavFile, mp3File, tags, ignored, error);
    }
}
