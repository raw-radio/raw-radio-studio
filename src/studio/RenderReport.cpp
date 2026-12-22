// raw-radio-studio — render report model and atomic file install (see header).

#include "RenderReport.h"

#include <cstdio>

namespace rrs::render_report
{
    juce::String currentUtcDate()
    {
        // Real UTC ("...Z"): `toISO8601` would format LOCAL time with a UTC label.
        const auto now = juce::Time::getCurrentTime();
        const juce::Time shifted (now.toMilliseconds()
                                  - juce::int64 (now.getUTCOffsetSeconds()) * 1000);
        return shifted.formatted ("%Y-%m-%dT%H:%M:%SZ");
    }

    juce::var buildRenderReport (const ReportFields& fields)
    {
        juce::DynamicObject::Ptr root (new juce::DynamicObject());
        root->setProperty ("file", fields.file);
        root->setProperty ("scope", fields.isRegion ? "region" : "session");

        if (fields.isRegion)
        {
            juce::DynamicObject::Ptr region (new juce::DynamicObject());
            region->setProperty ("label", fields.regionLabel);
            region->setProperty ("start", fields.regionStart);
            region->setProperty ("end", fields.regionEnd);
            root->setProperty ("region", juce::var (region.get()));
        }

        if (fields.hasScene)
        {
            juce::DynamicObject::Ptr scene (new juce::DynamicObject());
            scene->setProperty ("id", fields.sceneId);
            scene->setProperty ("label", fields.sceneLabel);
            root->setProperty ("scene", juce::var (scene.get()));
        }

        root->setProperty ("sampleRate", fields.measuredValid ? fields.sampleRate : 0.0);
        root->setProperty ("bitDepth", fields.measuredValid ? fields.bitDepth : 0);
        root->setProperty ("durationSeconds",
                           fields.measuredValid ? fields.durationSeconds : 0.0);

        // P4-1: explicit outcome of the engine measurement. A failed measurement
        // is written as `ok:false` + `measured:null` + `measureError` (never a
        // silently skipped report).
        root->setProperty ("ok", fields.measuredValid);

        if (fields.measuredValid)
        {
            juce::DynamicObject::Ptr measured (new juce::DynamicObject());
            measured->setProperty ("integratedLufs", fields.integratedLufs);
            measured->setProperty ("truePeakDb", fields.truePeakDb);
            measured->setProperty ("samplePeakDb", fields.samplePeakDb);
            root->setProperty ("measured", juce::var (measured.get()));
        }
        else
        {
            root->setProperty ("measured", juce::var());   // JSON null
            root->setProperty ("measureError",
                               fields.measureError.isNotEmpty()
                                   ? fields.measureError
                                   : juce::String ("Could not measure the rendered file."));
        }

        juce::DynamicObject::Ptr targets (new juce::DynamicObject());
        targets->setProperty ("normaliseByLUFS", fields.normaliseByLUFS);
        targets->setProperty ("normaliseToLevelDb", fields.normaliseToLevelDb);
        targets->setProperty ("limitTruePeak", fields.limitTruePeak);
        targets->setProperty ("truePeakCeilingDb", fields.truePeakCeilingDb);
        targets->setProperty ("dither", fields.dither);
        root->setProperty ("targets", juce::var (targets.get()));

        juce::Array<juce::var> chain;

        for (const auto& plugin : fields.masterChain)
        {
            juce::DynamicObject::Ptr entry (new juce::DynamicObject());
            entry->setProperty ("name", plugin.name);
            entry->setProperty ("vendor", plugin.vendor);
            entry->setProperty ("version", versionOrUnknown (plugin.version));

            if (plugin.builtin)
                entry->setProperty ("builtin", true);

            chain.add (juce::var (entry.get()));
        }

        root->setProperty ("masterChain", chain);
        root->setProperty ("studioVersion", fields.studioVersion);
        root->setProperty ("utcDate", fields.utcDate);
        return juce::var (root.get());
    }

    juce::File tempSiblingFor (const juce::File& destination)
    {
        return destination.getSiblingFile (destination.getFileName() + ".part-"
                                           + juce::Uuid().toString());
    }

    bool writeTextToTempFile (const juce::File& tempFile, const juce::String& text,
                              juce::String& error)
    {
        const auto parent = tempFile.getParentDirectory();

        if (parent != juce::File() && ! parent.isDirectory() && ! parent.createDirectory())
        {
            error = "Could not create the directory: " + parent.getFullPathName();
            return false;
        }

        if (! tempFile.replaceWithText (text) || ! tempFile.existsAsFile())
        {
            tempFile.deleteFile();
            error = "Could not write the file: " + tempFile.getFullPathName();
            return false;
        }

        return true;
    }

    bool installAtomically (const juce::File& tempFile, const juce::File& destination,
                            juce::String& error)
    {
        if (! tempFile.existsAsFile())
        {
            error = "Missing temporary file: " + tempFile.getFullPathName();
            return false;
        }

       #if JUCE_MAC || JUCE_LINUX || JUCE_ANDROID
        if (std::rename (tempFile.getFullPathName().toRawUTF8(),
                         destination.getFullPathName().toRawUTF8())
            == 0)
            return true;

        error = "Could not replace the destination file: "
                + destination.getFullPathName();
        return false;
       #else
        if (destination.existsAsFile() && ! destination.deleteFile())
        {
            error = "Could not replace the destination file: "
                    + destination.getFullPathName();
            return false;
        }

        if (tempFile.moveFileTo (destination))
            return true;

        error = "Could not replace the destination file: "
                + destination.getFullPathName();
        return false;
       #endif
    }

    bool writeTextAtomically (const juce::File& destination, const juce::String& text,
                              juce::String& error)
    {
        const auto tempFile = tempSiblingFor (destination);

        if (! writeTextToTempFile (tempFile, text, error))
            return false;

        if (! installAtomically (tempFile, destination, error))
        {
            tempFile.deleteFile();
            return false;
        }

        return true;
    }
}
