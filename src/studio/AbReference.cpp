// raw-radio-studio — reference A/B model (see header; FR-AB-1..3).

#include "AbReference.h"

#include <algorithm>
#include <cmath>
#include <memory>

namespace rrs::ab_reference
{
    juce::String abSourceToString (AbSource source)
    {
        switch (source)
        {
            case AbSource::projectMaster: return "project-master";
            case AbSource::projectMix:    return "project-mix";
            case AbSource::userFile:      return "user";
        }

        return "user";
    }

    std::optional<AbSource> abSourceFromString (const juce::String& text)
    {
        if (text == "project-master")
            return AbSource::projectMaster;

        if (text == "project-mix")
            return AbSource::projectMix;

        if (text == "user")
            return AbSource::userFile;

        return std::nullopt;
    }

    namespace
    {
        juce::String toUtcIso8601 (const juce::Time& time)
        {
            // Real UTC ("...Z") from the stored instant: `formatted` otherwise
            // renders LOCAL time with a UTC label (same rule as RenderReport).
            const juce::Time shifted (time.toMilliseconds()
                                      - juce::int64 (time.getUTCOffsetSeconds()) * 1000);
            return shifted.formatted ("%Y-%m-%dT%H:%M:%SZ");
        }

        /** Opens the file read-only through the WAV reader and requires a
            non-empty stream. Never writes or creates anything. Returns null
            (and fills `reason` when given) on any failure. */
        std::unique_ptr<juce::AudioFormatReader> openReadableWav (const juce::File& file,
                                                                  juce::String* reason)
        {
            const auto fail = [&file, reason] (const juce::String& message)
            {
                if (reason != nullptr)
                    *reason = message + file.getFullPathName();

                return std::unique_ptr<juce::AudioFormatReader>();
            };

            if (! file.existsAsFile())
                return fail ("Reference file does not exist: ");

            juce::WavAudioFormat wav;
            std::unique_ptr<juce::AudioFormatReader> reader (
                wav.createReaderFor (new juce::FileInputStream (file), true));

            if (reader == nullptr)
                return fail ("Reference file is not a readable WAV: ");

            if (reader->sampleRate <= 0.0 || reader->numChannels == 0
                || reader->lengthInSamples <= 0)
                return fail ("Reference WAV is empty or malformed: ");

            return reader;
        }

        bool probeReadableWav (const juce::File& file)
        {
            return openReadableWav (file, nullptr) != nullptr;
        }

        bool isReferenceCandidateName (const juce::String& name)
        {
            if (name.isEmpty() || name.startsWithChar ('.') || name.startsWithChar ('~'))
                return false;

            if (name.contains (".part-"))
                return false;

            return name.endsWithIgnoreCase (".wav");
        }

        juce::Array<juce::File> sortedCandidates (const juce::File& directory)
        {
            juce::Array<juce::File> candidates;

            if (! directory.isDirectory())
                return candidates;

            juce::Array<juce::File> children;
            directory.findChildFiles (children, juce::File::findFiles, false);

            for (const auto& child : children)
                if (isReferenceCandidateName (child.getFileName()))
                    candidates.add (child);

            std::sort (candidates.begin(), candidates.end(),
                       [] (const juce::File& a, const juce::File& b)
                       {
                           const auto aTime = a.getLastModificationTime().toMilliseconds();
                           const auto bTime = b.getLastModificationTime().toMilliseconds();

                           if (aTime != bTime)
                               return aTime > bTime;   // newest first

                           return a.getFileName().compare (b.getFileName()) < 0;
                       });

            return candidates;
        }

        void setError (juce::String* outError, const juce::String& message)
        {
            if (outError != nullptr)
                *outError = message;
        }

        juce::String formatSignedOneDecimal (double value, const char* unit)
        {
            if (! std::isfinite (value))
                return juce::String ("-- ") + unit;

            const double scaled = value * 10.0;
            double rounded = std::isfinite (scaled) ? std::round (scaled) : scaled;

            if (! std::isfinite (rounded))
                return juce::String ("-- ") + unit;

            rounded /= 10.0;

            if (! std::isfinite (rounded))
                return juce::String ("-- ") + unit;

            if (rounded == 0.0)
                return juce::String ("0.0 ") + unit;

            const auto text = juce::String::formatted ("%+.1f", rounded);

            if (! text.containsOnly ("0123456789+-."))
                return juce::String ("-- ") + unit;

            return text + " " + juce::String (unit);
        }
    }

    juce::File findDefaultAbReference (const juce::File& cmProjectRoot,
                                       AbSource* outSource, juce::String* outError)
    {
        if (! cmProjectRoot.isDirectory())
        {
            setError (outError,
                      "Concert-master project directory does not exist: "
                          + cmProjectRoot.getFullPathName());
            return {};
        }

        struct SearchDirectory
        {
            const char* name;
            AbSource source;
        };

        const SearchDirectory searchOrder[] = {
            { "master", AbSource::projectMaster },
            { "mix", AbSource::projectMix }
        };

        for (const auto& search : searchOrder)
        {
            const auto candidates = sortedCandidates (cmProjectRoot.getChildFile (search.name));

            for (const auto& candidate : candidates)
            {
                if (! probeReadableWav (candidate))
                    continue;

                if (outSource != nullptr)
                    *outSource = search.source;

                setError (outError, {});
                return candidate;
            }
        }

        setError (outError,
                  "No readable reference WAV found in "
                      + cmProjectRoot.getChildFile ("master").getFullPathName() + " or "
                      + cmProjectRoot.getChildFile ("mix").getFullPathName());
        return {};
    }

    AbReferenceInfo readAbReferenceInfo (const juce::File& file, AbSource source,
                                         juce::String* outError)
    {
        AbReferenceInfo info;
        info.file = file;
        info.source = source;

        juce::String reason;
        auto reader = openReadableWav (file, &reason);

        if (reader == nullptr)
        {
            info = AbReferenceInfo {};
            info.file = file;
            info.source = source;
            info.error = reason;
            setError (outError, reason);
            return info;
        }

        info.sampleRate = reader->sampleRate;
        info.channels = (int) reader->numChannels;
        info.durationSeconds = (double) reader->lengthInSamples / reader->sampleRate;
        info.modifiedUtc = toUtcIso8601 (file.getLastModificationTime());
        setError (outError, {});
        return info;
    }

    AbReferenceInfo loadAbReference (const juce::File& file, AbSource source,
                                     juce::String* outError)
    {
        return readAbReferenceInfo (file, source, outError);
    }

    double abMatchedGainDb (double mixIntegratedLufs, double refIntegratedLufs)
    {
        if (! std::isfinite (mixIntegratedLufs) || ! std::isfinite (refIntegratedLufs))
            return 0.0;

        const double delta = mixIntegratedLufs - refIntegratedLufs;

        if (! std::isfinite (delta) || delta == 0.0)
            return 0.0;

        // Attenuation-only: the louder side is brought down by |delta|. This
        // is the mix-side gain for the monitoring stage; the comparison is
        // never boosted so the true peak cannot rise (FR-AB-3).
        return -std::abs (delta);
    }

    AbComparison computeAbComparison (const AbMeasurements& mix,
                                      const AbMeasurements& reference,
                                      const AbEvaluationRange& range)
    {
        AbComparison result;
        result.mixMeasured = mix;
        result.referenceMeasured = reference;
        result.evaluated = range;

        const auto isUsable = [] (const AbMeasurements& measurements)
        {
            return measurements.valid
                   && std::isfinite (measurements.integratedLufs)
                   && std::isfinite (measurements.truePeakDb);
        };

        if (! isUsable (mix) || ! isUsable (reference))
            return result;   // invalid, deltas/gain stay 0

        const double deltaLufs = mix.integratedLufs - reference.integratedLufs;
        const double deltaTruePeakDb = mix.truePeakDb - reference.truePeakDb;

        if (! std::isfinite (deltaLufs) || ! std::isfinite (deltaTruePeakDb))
            return result;

        result.valid = true;
        result.deltaLufs = deltaLufs;
        result.deltaTruePeakDb = deltaTruePeakDb;
        result.matchedGainDb = abMatchedGainDb (mix.integratedLufs,
                                                reference.integratedLufs);
        return result;
    }

    AbReportSnapshot buildAbReportSnapshot (const AbReferenceInfo& reference,
                                            const AbComparison& comparison)
    {
        if (! comparison.valid || ! reference.isValid())
            return {};

        AbReportSnapshot snapshot;
        snapshot.valid = true;
        snapshot.reference = reference;
        snapshot.reference.measured = comparison.referenceMeasured;
        snapshot.evaluated = comparison.evaluated;
        snapshot.mixMeasured = comparison.mixMeasured;
        snapshot.deltaLufs = comparison.deltaLufs;
        snapshot.deltaTruePeakDb = comparison.deltaTruePeakDb;
        snapshot.matchedGainDb = comparison.matchedGainDb;
        return snapshot;
    }

    juce::var AbReportSnapshot::toReportVar() const
    {
        if (! valid)
            return {};

        juce::DynamicObject::Ptr root (new juce::DynamicObject());

        juce::DynamicObject::Ptr ref (new juce::DynamicObject());
        ref->setProperty ("file", reference.file.getFullPathName());
        ref->setProperty ("source", abSourceToString (reference.source));
        ref->setProperty ("modifiedUtc", reference.modifiedUtc);

        juce::DynamicObject::Ptr refMeasured (new juce::DynamicObject());
        refMeasured->setProperty ("integratedLufs", reference.measured.integratedLufs);
        refMeasured->setProperty ("truePeakDb", reference.measured.truePeakDb);
        ref->setProperty ("measured", juce::var (refMeasured.get()));
        root->setProperty ("reference", juce::var (ref.get()));

        juce::DynamicObject::Ptr evaluatedObject (new juce::DynamicObject());
        evaluatedObject->setProperty ("start", evaluated.startSeconds);
        evaluatedObject->setProperty ("end", evaluated.endSeconds);
        evaluatedObject->setProperty ("label", evaluated.label);
        root->setProperty ("evaluated", juce::var (evaluatedObject.get()));

        juce::DynamicObject::Ptr mixObject (new juce::DynamicObject());
        mixObject->setProperty ("integratedLufs", mixMeasured.integratedLufs);
        mixObject->setProperty ("truePeakDb", mixMeasured.truePeakDb);
        root->setProperty ("mixMeasured", juce::var (mixObject.get()));

        root->setProperty ("deltaLufs", deltaLufs);
        root->setProperty ("deltaTruePeakDb", deltaTruePeakDb);
        root->setProperty ("matchedGainDb", matchedGainDb);
        return juce::var (root.get());
    }

    juce::String AbReportSnapshot::toJsonString (bool pretty) const
    {
        if (! valid)
            return {};

        return juce::JSON::toString (toReportVar(), ! pretty);
    }

    juce::String formatAbDeltaLufs (double deltaLufs)
    {
        return formatSignedOneDecimal (deltaLufs, "LUFS");
    }

    juce::String formatAbDeltaTruePeak (double deltaTruePeakDb)
    {
        return formatSignedOneDecimal (deltaTruePeakDb, "dBTP");
    }

    juce::String formatAbMatchedGain (double matchedGainDb)
    {
        return formatSignedOneDecimal (matchedGainDb, "dB");
    }
}
