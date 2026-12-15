// raw-radio-studio — raw multitrack export (see MultitrackExport.h).

#include "MultitrackExport.h"

#include <algorithm>

#include "studio/RegionExportNaming.h"
#include "studio/Session.h"
#include "studio/WavExport.h"

namespace rrs::multitrack
{
    namespace
    {
        /** The track's WAVE clips, in timeline order. */
        std::vector<Session::ClipInfo> waveClips (const Session& session, int trackIndex)
        {
            std::vector<Session::ClipInfo> clips;

            for (auto& clip : session.getClips (trackIndex))
                if (clip.isWave && clip.sourceFile != juce::File())
                    clips.push_back (clip);

            return clips;
        }

        std::unique_ptr<juce::AudioFormatReader> openReader (const juce::File& file)
        {
            juce::AudioFormatManager formats;
            formats.registerBasicFormats();
            return std::unique_ptr<juce::AudioFormatReader> (
                formats.createReaderFor (std::make_unique<juce::FileInputStream> (file)));
        }
    }

    bool isRawAudioTrack (const Session& session, int trackIndex)
    {
        if (trackIndex < 0 || trackIndex >= session.getNumAudioTracks())
            return false;

        if (session.isMidiTrack (trackIndex) || session.isCueReturnTrack (trackIndex))
            return false;

        return ! waveClips (session, trackIndex).empty();
    }

    std::vector<int> defaultTracks (const Session& session)
    {
        std::vector<int> tracks;

        for (int i = 0; i < session.getNumAudioTracks(); ++i)
            if (isRawAudioTrack (session, i))
                tracks.push_back (i);

        return tracks;
    }

    std::vector<exportsel::RegionRef> regionsForSelection (const Session& session)
    {
        std::vector<exportsel::RegionRef> regions;

        for (auto& marker : session.getMarkers())
            if (marker.isRegion)
                regions.push_back ({ marker.name, marker.startSeconds, marker.endSeconds });

        return regions;
    }

    Outcome exportRange (Session& session, const juce::File& outDir,
                         double startSeconds, double endSeconds,
                         const std::vector<int>& trackIndices)
    {
        Outcome outcome;

        if (session.getEdit() == nullptr)
        {
            outcome.errors.add ("error: no session is open");
            return outcome;
        }

        const auto numTracks = session.getNumAudioTracks();
        const auto rangeStart = juce::jmax (0.0, startSeconds);
        const auto wholeSession = endSeconds <= rangeStart;

        // The session's content end (used for the whole-session default): the last
        // wave clip's end over every audio track, so every file has the same length.
        auto contentEnd = 0.0;

        for (int i = 0; i < numTracks; ++i)
            for (auto& clip : waveClips (session, i))
                contentEnd = juce::jmax (contentEnd, clip.startSeconds + clip.lengthSeconds);

        auto rangeEnd = wholeSession ? contentEnd : endSeconds;

        if (! wholeSession && rangeEnd <= rangeStart)
        {
            outcome.errors.add ("error: the range is empty");
            return outcome;
        }

        // --- which tracks -----------------------------------------------------------
        std::vector<int> tracks;

        if (trackIndices.empty())
        {
            tracks = defaultTracks (session);
        }
        else
        {
            for (auto trackIndex : trackIndices)
            {
                if (trackIndex < 0 || trackIndex >= numTracks)
                {
                    outcome.errors.add ("error: track " + juce::String (trackIndex + 1)
                                        + " does not exist (1.." + juce::String (numTracks)
                                        + ") - skipped");
                    continue;
                }

                if (! isRawAudioTrack (session, trackIndex))
                {
                    outcome.errors.add ("error: track " + juce::String (trackIndex + 1) + " ("
                                        + session.getTrackName (trackIndex)
                                        + ") is not an audio track with audio - skipped");
                    continue;
                }

                if (std::find (tracks.begin(), tracks.end(), trackIndex) == tracks.end())
                    tracks.push_back (trackIndex);
            }
        }

        if (tracks.empty())
        {
            outcome.errors.add ("error: no audio tracks to export");
            return outcome;
        }

        if (! outDir.createDirectory())
        {
            outcome.errors.add ("error: could not create the directory: "
                                + outDir.getFullPathName());
            return outcome;
        }

        juce::StringArray usedNames;

        for (int position = 0; position < (int) tracks.size(); ++position)
        {
            const auto trackIndex = tracks[(size_t) position];
            const auto clips = waveClips (session, trackIndex);
            const auto trackName = session.getTrackName (trackIndex);
            const auto displayName = trackName.isNotEmpty() ? trackName
                                                            : ("Track " + juce::String (trackIndex + 1));

            // The first source clip defines the output format (rate + channels); every
            // clip must agree on the rate, or the slice would silently resample.
            auto firstReader = openReader (clips.front().sourceFile);

            if (firstReader == nullptr || firstReader->sampleRate <= 0.0)
            {
                outcome.errors.add ("error: track " + juce::String (trackIndex + 1) + ": could "
                                    "not read " + clips.front().sourceFile.getFullPathName());
                continue;
            }

            const auto sampleRate = firstReader->sampleRate;
            const auto channels = juce::jmax (1, (int) firstReader->numChannels);
            const auto startSample = (juce::int64) std::llround (rangeStart * sampleRate);
            const auto endSample = (juce::int64) std::llround (rangeEnd * sampleRate);
            const auto numOutSamples = (int) juce::jmax ((juce::int64) 0, endSample - startSample);

            if (numOutSamples <= 0)
            {
                outcome.errors.add ("error: track " + juce::String (trackIndex + 1)
                                    + ": the range is shorter than one sample");
                continue;
            }

            // INT samples end to end: a fixed-point copy is BIT-EXACT (float <-> 24-bit
            // conversion on the way in and out could move a sample by one LSB).
            std::vector<std::vector<int>> buffer ((size_t) channels,
                                                  std::vector<int> ((size_t) numOutSamples, 0));

            bool readFailed = false;

            for (auto& clip : clips)
            {
                const auto clipStart = clip.startSeconds;
                const auto clipEnd = clip.startSeconds + clip.lengthSeconds;
                const auto sliceStart = juce::jmax (clipStart, rangeStart);
                const auto sliceEnd = juce::jmin (clipEnd, rangeEnd);

                if (! (sliceEnd > sliceStart))
                    continue;

                auto reader = openReader (clip.sourceFile);

                if (reader == nullptr || reader->sampleRate <= 0.0)
                {
                    readFailed = true;
                    break;
                }

                if (std::abs (reader->sampleRate - sampleRate) > 0.5)
                {
                    readFailed = true;
                    break;
                }

                const auto outFrom = (int) (std::llround (sliceStart * sampleRate) - startSample);
                const auto outTo = (int) (std::llround (sliceEnd * sampleRate) - startSample);

                // The source frame the slice starts at: the clip's own offset PLUS how
                // far into the clip the slice begins.
                const auto sourceFrom = (juce::int64) std::llround (
                    (clip.offsetSeconds + (sliceStart - clipStart)) * sampleRate);

                const auto wanted = (int) juce::jmax (0, juce::jmin (outTo, numOutSamples) - outFrom);

                if (wanted <= 0)
                    continue;

                if (sourceFrom < 0 || sourceFrom >= reader->lengthInSamples)
                    continue;   // the clip points past the file: silence

                const auto available = (int) juce::jmin ((juce::int64) wanted,
                                                         reader->lengthInSamples - sourceFrom);
                const auto copyChannels = juce::jmin (channels, (int) reader->numChannels);

                if (available > 0)
                {
                    std::vector<std::vector<int>> temp ((size_t) copyChannels,
                                                        std::vector<int> ((size_t) available, 0));
                    std::vector<int*> pointers;

                    for (int ch = 0; ch < copyChannels; ++ch)
                        pointers.push_back (temp[(size_t) ch].data());

                    reader->read (pointers.data(), copyChannels, sourceFrom, available,
                                  /*fillLeftoverChannelsWithCopies*/ false);

                    for (int ch = 0; ch < copyChannels; ++ch)
                        std::copy (temp[(size_t) ch].begin(), temp[(size_t) ch].end(),
                                   buffer[(size_t) ch].begin() + outFrom);
                }
            }

            if (readFailed)
            {
                outcome.errors.add ("error: track " + juce::String (trackIndex + 1) + " ("
                                    + displayName + "): could not read a clip source "
                                    "(missing file or a different sample rate)");
                continue;
            }

            // `<dir>/NN_<trackName>.wav`: the same naming rule as the region export.
            const auto fileName = regionexport::uniqueFileName (
                regionexport::baseFileName (position + 1, regionexport::sanitizeLabel (displayName)),
                usedNames);
            const auto destination = outDir.getChildFile (fileName);

            {
                juce::WavAudioFormat wav;
                destination.deleteFile();
                auto fileStream = std::make_unique<juce::FileOutputStream> (destination);

                if (! fileStream->openedOk())
                {
                    outcome.errors.add ("error: could not write " + destination.getFullPathName());
                    continue;
                }

                std::unique_ptr<juce::OutputStream> stream = std::move (fileStream);

                // PCM samples only: no tag metadata is handed to the writer.
                auto writer = wav.createWriterFor (stream,
                                                   juce::AudioFormatWriterOptions{}
                                                       .withSampleRate (sampleRate)
                                                       .withNumChannels (channels)
                                                       .withBitsPerSample (WavExport::bitDepth));

                std::vector<const int*> writePointers;

                for (int ch = 0; ch < channels; ++ch)
                    writePointers.push_back (buffer[(size_t) ch].data());

                if (writer == nullptr || ! writer->write (writePointers.data(), numOutSamples))
                {
                    outcome.errors.add ("error: could not write " + destination.getFullPathName());
                    continue;
                }

                writer.reset();
            }

            outcome.written.push_back ({ trackIndex, destination,
                                         (double) numOutSamples / sampleRate,
                                         (int) std::lround (sampleRate), channels });
        }

        return outcome;
    }
}
