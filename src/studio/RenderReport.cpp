// raw-radio-studio — render report model and atomic file install (see header).

#include "RenderReport.h"

#include <atomic>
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

        if (! fields.selectionTrackNumbers.empty())
        {
            juce::DynamicObject::Ptr selection (new juce::DynamicObject());
            selection->setProperty ("kind", "tracks");
            juce::Array<juce::var> numbers;

            for (auto number : fields.selectionTrackNumbers)
                numbers.add (number);

            selection->setProperty ("trackNumbers", numbers);
            root->setProperty ("selection", juce::var (selection.get()));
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
            measured->setProperty ("monoSumIntegratedLufs", fields.monoSumIntegratedLufs);
            measured->setProperty ("monoSumTruePeakDb", fields.monoSumTruePeakDb);
            measured->setProperty ("deltaStereoMonoLu", fields.deltaStereoMonoLu);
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

        if (! fields.abReport.isVoid())
            root->setProperty ("ab", fields.abReport);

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

    namespace
    {
        /** Moves `source` onto `destination` (same-directory rename on POSIX;
            `moveFileTo` elsewhere). The caller guarantees `destination` is free
            or is being replaced after its old file was backed up. */
        bool moveIntoPlace (const juce::File& source, const juce::File& destination)
        {
           #if JUCE_MAC || JUCE_LINUX || JUCE_ANDROID
            return std::rename (source.getFullPathName().toRawUTF8(),
                                destination.getFullPathName().toRawUTF8())
                   == 0;
           #else
            return source.moveFileTo (destination);
           #endif
        }

        bool validateDestination (const juce::File& destination, juce::String& error)
        {
            const auto parent = destination.getParentDirectory();

            if (parent != juce::File() && ! parent.isDirectory())
            {
                error = "Destination directory does not exist: "
                        + parent.getFullPathName();
                return false;
            }

            if (destination.exists() && ! destination.existsAsFile())
            {
                error = "Destination is not a regular file: "
                        + destination.getFullPathName();
                return false;
            }

            return true;
        }

        /** Moves any existing destination to a sibling `*.bak-<uuid>` path. */
        bool backupBeforeReplace (const juce::File& destination, juce::File& backupFile,
                                  bool& hadOriginal, juce::String& error)
        {
            backupFile = juce::File();
            hadOriginal = false;

            if (! destination.exists())
                return true;

            if (! destination.existsAsFile())
            {
                error = "Destination is not a regular file: "
                        + destination.getFullPathName();
                return false;
            }

            const auto backup = destination.getSiblingFile (
                destination.getFileName() + ".bak-" + juce::Uuid().toString());

            if (! moveIntoPlace (destination, backup))
            {
                error = "Could not back up the destination file: "
                        + destination.getFullPathName();
                return false;
            }

            backupFile = backup;
            hadOriginal = true;
            return true;
        }

        /** Removes any newly installed file at `destination` and restores the
            backup (or leaves `destination` absent when there was no original). */
        bool restoreReplacedFile (const juce::File& destination,
                                  const juce::File& backupFile, bool hadOriginal,
                                  juce::String& error)
        {
            if (destination.exists())
            {
                if (! destination.existsAsFile() || ! destination.deleteFile())
                {
                    error = "Could not remove the new destination file: "
                            + destination.getFullPathName();
                    return false;
                }
            }

            if (! hadOriginal)
                return true;

            if (! backupFile.existsAsFile())
            {
                error = "Backup is missing: " + backupFile.getFullPathName();
                return false;
            }

            if (! moveIntoPlace (backupFile, destination))
            {
                error = "Could not restore the previous destination file: "
                        + destination.getFullPathName();
                return false;
            }

            return true;
        }

       #if RRS_STUDIO_TEST_HOOKS
        std::atomic<bool>& failSecondInstallFlag()
        {
            static std::atomic<bool> flag { false };
            return flag;
        }
       #endif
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
        // POSIX rename replaces atomically; the previous destination survives a
        // failed rename untouched.
        if (moveIntoPlace (tempFile, destination))
            return true;

        error = "Could not replace the destination file: "
                + destination.getFullPathName();
        return false;
       #else
        // Windows fallback (header contract): back the old destination up FIRST
        // and restore it if the move fails — the previous file is never lost.
        // m4: the failure text is built fresh from the current failure and the
        // restore reason only (never concatenated with stale error text).
        juce::File backup;
        bool hadOriginal = false;

        if (! backupBeforeReplace (destination, backup, hadOriginal, error))
            return false;

        if (moveIntoPlace (tempFile, destination))
        {
            if (hadOriginal && backup.existsAsFile() && ! backup.deleteFile())
                juce::Logger::writeToLog (
                    "warning: could not remove backup file: " + backup.getFullPathName());

            return true;
        }

        juce::String restoreError;
        const bool restored = restoreReplacedFile (destination, backup, hadOriginal,
                                                    restoreError);
        juce::String failure = "Could not replace the destination file: "
                               + destination.getFullPathName();

        if (! restored)
            failure += " (rollback incomplete: "
                       + (restoreError.isNotEmpty() ? restoreError
                                                    : juce::String ("unknown restore error"))
                       + ")";

        error = failure;
        return false;
       #endif
    }

    bool installPairAtomically (const juce::File& tempA, const juce::File& destinationA,
                                const juce::File& tempB, const juce::File& destinationB,
                                juce::String& error)
    {
        if (! tempA.existsAsFile())
        {
            error = "Missing temporary file: " + tempA.getFullPathName();
            return false;
        }

        if (! tempB.existsAsFile())
        {
            error = "Missing temporary file: " + tempB.getFullPathName();
            return false;
        }

        if (! validateDestination (destinationA, error)
            || ! validateDestination (destinationB, error))
            return false;

        juce::File backupA, backupB;
        bool hadA = false, hadB = false;

        if (! backupBeforeReplace (destinationA, backupA, hadA, error))
            return false;

        if (! backupBeforeReplace (destinationB, backupB, hadB, error))
        {
            juce::String restoreError;

            if (! restoreReplacedFile (destinationA, backupA, hadA, restoreError))
                error += " (rollback incomplete: "
                         + (restoreError.isNotEmpty() ? restoreError
                                                      : juce::String ("unknown restore error"))
                         + ")";

            return false;
        }

        auto rollback = [&] (const juce::String& reason) -> bool
        {
            juce::String restoreErrorA, restoreErrorB;
            const bool restoredA = restoreReplacedFile (destinationA, backupA, hadA,
                                                        restoreErrorA);
            const bool restoredB = restoreReplacedFile (destinationB, backupB, hadB,
                                                        restoreErrorB);

            error = reason;

            if (! restoredA || ! restoredB)
                error += " (rollback incomplete: "
                         + (restoredA ? juce::String() : restoreErrorA + " ")
                         + (restoredB ? juce::String() : restoreErrorB) + ")";

            return false;
        };

        if (! moveIntoPlace (tempA, destinationA))
            return rollback ("Could not replace the destination file: "
                             + destinationA.getFullPathName());

       #if RRS_STUDIO_TEST_HOOKS
        if (failSecondInstallFlag().load (std::memory_order_acquire))
            return rollback ("injected report install failure");
       #endif

        if (! moveIntoPlace (tempB, destinationB))
            return rollback ("Could not replace the destination file: "
                             + destinationB.getFullPathName());

        // m4: success is the install; a backup that cannot be removed is reported
        // as a warning (the previous files are still safe under `*.bak-*`).
        const auto removeBackup = [] (const juce::File& backup)
        {
            if (backup.existsAsFile() && ! backup.deleteFile())
                juce::Logger::writeToLog (
                    "warning: could not remove backup file: " + backup.getFullPathName());
        };

        if (hadA)
            removeBackup (backupA);

        if (hadB)
            removeBackup (backupB);

        return true;
    }

   #if RRS_STUDIO_TEST_HOOKS
    void setFailSecondInstallForTests (bool shouldFail)
    {
        failSecondInstallFlag().store (shouldFail, std::memory_order_release);
    }
   #endif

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
