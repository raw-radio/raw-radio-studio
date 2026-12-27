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

        if (fields.mp3.present)
        {
            juce::DynamicObject::Ptr mp3 (new juce::DynamicObject());
            mp3->setProperty ("file", fields.mp3.file);
            mp3->setProperty ("bitrateKbps", fields.mp3.bitrateKbps);
            mp3->setProperty ("cbr", fields.mp3.cbr);
            mp3->setProperty ("sampleRate", fields.mp3.sampleRate);
            mp3->setProperty ("channels", fields.mp3.channels);
            mp3->setProperty ("tagVersion", fields.mp3.tagVersion);
            mp3->setProperty ("sizeBytes", (juce::int64) fields.mp3.sizeBytes);
            mp3->setProperty ("durationSeconds", fields.mp3.durationSeconds);

            juce::DynamicObject::Ptr measuredMp3 (new juce::DynamicObject());
            measuredMp3->setProperty ("valid", fields.mp3.measuredValid);

            if (fields.mp3.measuredValid)
            {
                measuredMp3->setProperty ("integratedLufs", fields.mp3.integratedLufs);
                measuredMp3->setProperty ("truePeakDb", fields.mp3.truePeakDb);
                measuredMp3->setProperty ("samplePeakDb", fields.mp3.samplePeakDb);
            }

            measuredMp3->setProperty ("error",
                                     fields.mp3.measureError.isNotEmpty()
                                         ? fields.mp3.measureError
                                         : juce::String());
            mp3->setProperty ("measured", juce::var (measuredMp3.get()));
            mp3->setProperty ("truePeakOverCeilingDb", fields.mp3.truePeakOverCeilingDb);

            if (fields.mp3.warning.isNotEmpty())
                mp3->setProperty ("warning", fields.mp3.warning);

            root->setProperty ("mp3", juce::var (mp3.get()));
        }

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

        std::atomic<bool>& failThirdInstallFlag()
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

    bool installFilesAtomically (const std::vector<InstallEntry>& entries,
                                 juce::String& error)
    {
        if (entries.empty())
        {
            error = "Nothing to install.";
            return false;
        }

        for (const auto& entry : entries)
            if (! entry.temp.existsAsFile())
            {
                error = "Missing temporary file: " + entry.temp.getFullPathName();
                return false;
            }

        for (const auto& entry : entries)
            if (! validateDestination (entry.destination, error))
                return false;

        std::vector<juce::File> backups (entries.size());
        std::vector<char> hadOriginal (entries.size(), 0);
        std::size_t backedUp = 0;

        auto rollbackBackups = [&] (const juce::String& reason)
        {
            juce::String restoreErrors;

            for (std::size_t i = 0; i < backedUp; ++i)
            {
                juce::String restoreError;

                if (! restoreReplacedFile (entries[i].destination, backups[i],
                                           hadOriginal[i] != 0, restoreError))
                    restoreErrors += restoreError + " ";
            }

            error = reason;

            if (restoreErrors.isNotEmpty())
                error += " (rollback incomplete: " + restoreErrors.trim() + ")";

            return false;
        };

        for (std::size_t i = 0; i < entries.size(); ++i)
        {
            bool had = false;

            if (! backupBeforeReplace (entries[i].destination, backups[i], had, error))
                return rollbackBackups (error);

            hadOriginal[i] = had ? 1 : 0;

            backedUp = i + 1;
        }

        std::size_t installed = 0;

        auto rollbackInstalled = [&] (const juce::String& reason) -> bool
        {
            juce::String restoreErrors;

            for (std::size_t i = 0; i < backedUp; ++i)
            {
                juce::String restoreError;

                if (! restoreReplacedFile (entries[i].destination, backups[i],
                                           hadOriginal[i] != 0, restoreError))
                    restoreErrors += restoreError + " ";
            }

            error = reason;

            if (restoreErrors.isNotEmpty())
                error += " (rollback incomplete: " + restoreErrors.trim() + ")";

            return false;
        };

        for (std::size_t i = 0; i < entries.size(); ++i)
        {
           #if RRS_STUDIO_TEST_HOOKS
            if (i == 1 && failSecondInstallFlag().load (std::memory_order_acquire))
                return rollbackInstalled ("injected report install failure");

            if (i == 2 && failThirdInstallFlag().load (std::memory_order_acquire))
                return rollbackInstalled ("injected mp3 install failure");
           #endif

            if (! moveIntoPlace (entries[i].temp, entries[i].destination))
                return rollbackInstalled ("Could not replace the destination file: "
                                          + entries[i].destination.getFullPathName());

            installed = i + 1;
        }

        juce::ignoreUnused (installed);

        // m4: success is the install; a backup that cannot be removed is reported
        // as a warning (the previous files are still safe under `*.bak-*`).
        for (std::size_t i = 0; i < entries.size(); ++i)
            if (hadOriginal[i] && backups[i].existsAsFile() && ! backups[i].deleteFile())
                juce::Logger::writeToLog (
                    "warning: could not remove backup file: "
                    + backups[i].getFullPathName());

        return true;
    }

    bool installPairAtomically (const juce::File& tempA, const juce::File& destinationA,
                                const juce::File& tempB, const juce::File& destinationB,
                                juce::String& error)
    {
        return installFilesAtomically ({ { tempA, destinationA }, { tempB, destinationB } },
                                       error);
    }

   #if RRS_STUDIO_TEST_HOOKS
    void setFailSecondInstallForTests (bool shouldFail)
    {
        failSecondInstallFlag().store (shouldFail, std::memory_order_release);
    }

    void setFailThirdInstallForTests (bool shouldFail)
    {
        failThirdInstallFlag().store (shouldFail, std::memory_order_release);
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
