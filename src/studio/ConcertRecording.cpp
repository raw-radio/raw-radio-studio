// raw-radio-studio — concert-master compatible recording session (Epic 9, R2-A1).
// See ConcertRecording.h for the contract and the on-disk layout.

#include "studio/ConcertRecording.h"
#include "studio/ConcertGuards.h"

#include <juce_cryptography/juce_cryptography.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <ctime>
#include <set>
#include <limits>
#include <thread>

#if JUCE_MAC || JUCE_LINUX || JUCE_ANDROID || JUCE_BSD
 #include <cerrno>
 #include <fcntl.h>
 #include <sys/stat.h>
 #include <unistd.h>
 #define RRS_POSIX_HARDLINKS 1
 #define RRS_POSIX_FALLOCATE 1
#else
 #define RRS_POSIX_HARDLINKS 0
 #define RRS_POSIX_FALLOCATE 0
#endif

#ifndef RAW_RADIO_STUDIO_VERSION
 #define RAW_RADIO_STUDIO_VERSION "0.1.3-dev"
#endif

namespace rrs
{
    namespace
    {
        constexpr int maxChannels = 32;

        //==========================================================================
        // Text helpers
        //==========================================================================

        /** Cyrillic -> Latin transliteration (mirrors cm's `slugify_concert`
            table, `concert-master/src/concert_master/recording/spec.py`). */
        juce::String transliterate (juce::juce_wchar c)
        {
            switch (c)
            {
                case 0x0430: return "a";    case 0x0431: return "b";
                case 0x0432: return "v";    case 0x0433: return "g";
                case 0x0434: return "d";    case 0x0435: return "e";
                case 0x0451: return "e";    case 0x0436: return "zh";
                case 0x0437: return "z";    case 0x0438: return "i";
                case 0x0439: return "y";    case 0x043a: return "k";
                case 0x043b: return "l";    case 0x043c: return "m";
                case 0x043d: return "n";    case 0x043e: return "o";
                case 0x043f: return "p";    case 0x0440: return "r";
                case 0x0441: return "s";    case 0x0442: return "t";
                case 0x0443: return "u";    case 0x0444: return "f";
                case 0x0445: return "kh";   case 0x0446: return "ts";
                case 0x0447: return "ch";   case 0x0448: return "sh";
                case 0x0449: return "shch"; case 0x044a: return {};
                case 0x044b: return "y";    case 0x044c: return {};
                case 0x044d: return "e";    case 0x044e: return "yu";
                case 0x044f: return "ya";
                // Ukrainian / Belarusian
                case 0x0456: return "i";    case 0x0457: return "yi";
                case 0x0454: return "ye";   case 0x0491: return "g";
                case 0x045e: return "u";
                default: break;
            }

            return {};
        }

        /** Lowercase for the characters that occur in role/concert names (ASCII +
            Cyrillic); everything else is left for the ASCII filter. */
        juce::juce_wchar lowerCopy (juce::juce_wchar c)
        {
            if (c >= 'A' && c <= 'Z')
                return (juce::juce_wchar) (c - 'A' + 'a');

            if (c >= 0x0410 && c <= 0x042f)       // А..Я
                return (juce::juce_wchar) (c + 0x20);

            if (c == 0x0401)                      // Ё
                return 0x0451;

            if (c >= 0x0400 && c <= 0x040f)       // І, Ї, Є, Ђ…
                return (juce::juce_wchar) (c + 0x50);

            if (c == 0x0490)                      // Ґ
                return 0x0491;

            return c;
        }

        /** cm's `slugify_concert`: transliterate, keep `[a-z0-9]`, collapse the
            rest to `-`, trim, cap at 64 characters. */
        juce::String slugifyImpl (const juce::String& value)
        {
            juce::String out;
            bool pendingDash = false;

            for (auto rawChar : value.trim())
            {
                const auto c = lowerCopy (rawChar);
                const auto mapped = c < 0x80 ? juce::String::charToString (c)
                                             : transliterate (c);

                for (auto ch : mapped)
                {
                    if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))
                    {
                        if (pendingDash && out.isNotEmpty())
                            out += '-';

                        pendingDash = false;
                        out += ch;
                    }
                    else
                    {
                        pendingDash = true;
                    }
                }
            }

            if (out.length() > 64)
                out = out.substring (0, 64).trimCharactersAtEnd ("-");

            return out;
        }

        juce::String isoUtc (juce::int64 epochMs)
        {
            // RFC3339 UTC with milliseconds (record.schema.json `date-time`).
            // JUCE's `Time` only exposes LOCAL calendar fields, so the UTC parts
            // come from gmtime.
            const std::time_t seconds = (std::time_t) (epochMs / 1000);
            std::tm parts = {};

           #if JUCE_WINDOWS
            gmtime_s (&parts, &seconds);
           #else
            gmtime_r (&seconds, &parts);
           #endif

            return juce::String::formatted ("%04d-%02d-%02dT%02d:%02d:%02d.%03dZ",
                                            parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_mday,
                                            parts.tm_hour, parts.tm_min, parts.tm_sec,
                                            (int) (epochMs >= 0 ? epochMs % 1000
                                                                : 1000 + (epochMs % 1000)));
        }

        juce::int64 nowMs()
        {
            return juce::Time::currentTimeMillis();
        }

        juce::var emptyArray()
        {
            return juce::var (juce::Array<juce::var>());
        }

        juce::var readJsonObject (const juce::File& file)
        {
            if (! file.existsAsFile())
                return {};

            const auto parsed = juce::JSON::parse (file.loadFileAsString());
            return parsed.isObject() ? parsed : juce::var();
        }

        bool writeJsonAtomically (const juce::File& file, const juce::var& document, juce::String& error)
        {
            if (! file.getParentDirectory().isDirectory())
            {
                error = "The session directory does not exist:\n"
                      + file.getParentDirectory().getFullPathName();
                return false;
            }

            juce::TemporaryFile temp (file);

            {
                auto stream = temp.getFile().createOutputStream();

                if (stream == nullptr || ! stream->openedOk())
                {
                    error = "Could not write:\n" + file.getFullPathName();
                    return false;
                }

                stream->writeText (juce::JSON::toString (document, true) + "\n", false, false, "\n");
                stream->flush();
            }

            if (! temp.overwriteTargetFileWithTemporary())
            {
                error = "Could not replace:\n" + file.getFullPathName();
                return false;
            }

            return true;
        }

        juce::String creatorTag()
        {
            // The cm contract only accepts `cm-record/<ver>` or `cm-import/<ver>`
            // (DATA-42 / record.schema.json). There is no producer-neutral value,
            // so the studio identifies itself inside the cm namespace rather than
            // writing a document `cm-record verify` would reject.
            return juce::String ("cm-record/studio-") + RAW_RADIO_STUDIO_VERSION;
        }

        //==========================================================================
        // Background hash pass (never on the message thread)
        //
        // `files[].sha256` is optional (DATA-15) but `cm-record verify` compares
        // it when present, so a real concert must carry the real digests. Hashing
        // tens of gigabytes on the message thread would freeze the UI, hence this
        // one-shot pass over the finished files: it re-reads `record.json`, adds
        // the missing digests and rewrites the document atomically. If the process
        // exits first, the document simply stays without digests (still valid).
        //==========================================================================
        void runHashPass (juce::File recordFile, ConcertSessionPlan plan)
        {
            auto document = readJsonObject (recordFile);

            if (! document.isObject())
                return;

            auto* object = document.getDynamicObject();
            auto* files = object != nullptr ? object->getProperty ("files").getArray() : nullptr;

            if (files == nullptr)
                return;

            bool changed = false;

            for (auto& entry : *files)
            {
                auto* fileObject = entry.getDynamicObject();

                if (fileObject == nullptr)
                    continue;

                if (fileObject->getProperty ("sha256").toString().isNotEmpty())
                    continue;

                const auto file = plan.fileForChannel ((int) fileObject->getProperty ("channelIndex"));

                if (! file.existsAsFile())
                    continue;

                const auto digest = ConcertRecorder::sha256OfFile (file);

                if (digest.isEmpty())
                    continue;

                fileObject->setProperty ("sha256", digest);
                changed = true;
            }

            if (! changed)
                return;

            // A retake/new session can replace this document while the pass runs:
            // never overwrite a record.json that now belongs to a different session.
            const auto sessionId = document.getProperty ("sessionId", juce::var()).toString();
            const auto current = readJsonObject (recordFile);

            if (! current.isObject()
                || current.getProperty ("sessionId", juce::var()).toString() != sessionId)
                return;

            juce::String error;
            writeJsonAtomically (recordFile, document, error);
        }

        /** Hard link (POSIX `link`): a second name for the same inode. An unlink
            of the original (Tracktion's `clearNodes()` discards the recording
            context and deletes its file) then cannot free the take's data. */
        bool createHardLink (const juce::File& target, const juce::File& linkFile)
        {
            if (! target.existsAsFile())
                return false;

            if (linkFile.existsAsFile())
                return true;               // already protected (idempotent)

           #if RRS_POSIX_HARDLINKS
            if (! linkFile.getParentDirectory().createDirectory())
                return false;

            const auto from = target.getFullPathName();
            const auto to = linkFile.getFullPathName();

            return ::link (from.toRawUTF8(), to.toRawUTF8()) == 0;
           #else
            juce::ignoreUnused (linkFile);
            return false;
           #endif
        }

        /** Reserves `deltaBytes` MORE disk space for `file` on top of the
            `reservedBefore` bytes already reserved, WITHOUT changing the file
            size (the recorder's frame accounting reads the logical size).

            FR-CAP-30: macOS `fcntl(F_PREALLOCATE)` with `F_PEOFPOSMODE` adds
            `fst_length` on top of the blocks already allocated. Passing the new
            TOTAL there was the 2026-12-19 incident (~170 GiB tail for ~13 GB of
            audio), so macOS gets only the DELTA. Linux `fallocate(KEEP_SIZE)` is
            specified as a range, so the idempotent total (`reservedBefore +
            deltaBytes` from offset 0) yields the same total allocation without
            accumulating.

            Best effort: a filesystem that cannot preallocate returns false and
            the caller keeps `reservedBytes` unchanged (the take relies on the
            preflight). */
        bool reserveFileSpace (const juce::File& file, juce::int64 reservedBefore,
                               juce::int64 deltaBytes)
        {
           #if RRS_POSIX_FALLOCATE
            if (deltaBytes <= 0 || ! file.existsAsFile())
                return false;

            const auto fd = ::open (file.getFullPathName().toRawUTF8(), O_RDWR);

            if (fd < 0)
                return false;

            bool ok = false;

           #if JUCE_LINUX || JUCE_ANDROID
            // FALLOC_FL_KEEP_SIZE: allocate blocks, keep the file length. The
            // total form is idempotent: re-running it for the same total does
            // not add blocks, and `reservedBefore + deltaBytes` is exactly the
            // new total this caller wants.
            const auto total = reservedBefore + deltaBytes;
            ok = total > 0
                 && ::fallocate (fd, 0x01 /* FALLOC_FL_KEEP_SIZE */, 0, (off_t) total) == 0;
           #elif JUCE_MAC
            juce::ignoreUnused (reservedBefore);
            fstore_t store = {};
            // F_ALLOCATEALL (not F_ALLOCATECONTIG): on APFS the contiguous attempt
            // can return success with a PARTIAL `fst_bytesalloc`, which would make
            // `reservedBytes` promise more than the disk holds; F_ALLOCATEALL
            // allocates the whole delta or fails.
            store.fst_flags = F_ALLOCATEALL;
            store.fst_posmode = F_PEOFPOSMODE;
            store.fst_offset = 0;
            // DELTA only: F_PEOFPOSMODE extends the physical allocation by
            // `fst_length` beyond the blocks that are already allocated.
            store.fst_length = (off_t) deltaBytes;
            ok = ::fcntl (fd, F_PREALLOCATE, &store) != -1;
           #else
            juce::ignoreUnused (reservedBefore);
           #endif

            ::close (fd);
            return ok;
           #else
            juce::ignoreUnused (file, reservedBefore, deltaBytes);
            return false;
           #endif
        }

        /** `fsync` on an existing file (an independent fd, so it works while the
            engine holds its own writer handle). */
        bool syncFileToDisk (const juce::File& file)
        {
           #if RRS_POSIX_FALLOCATE
            if (! file.existsAsFile())
                return false;

            const auto fd = ::open (file.getFullPathName().toRawUTF8(), O_RDONLY);

            if (fd < 0)
                return false;

            const bool ok = ::fsync (fd) == 0;
            ::close (fd);
            return ok;
           #else
            juce::ignoreUnused (file);
            return false;
           #endif
        }

        juce::uint32 readU32 (const juce::uint8* p)
        {
            return (juce::uint32) p[0] | ((juce::uint32) p[1] << 8)
                 | ((juce::uint32) p[2] << 16) | ((juce::uint32) p[3] << 24);
        }

        juce::uint16 readU16 (const juce::uint8* p)
        {
            return (juce::uint16) ((juce::uint16) p[0] | ((juce::uint16) p[1] << 8));
        }
    }

    //==============================================================================
    // Pure helpers
    //==============================================================================
    juce::String ConcertSessionPlan::slugify (const juce::String& concert)
    {
        const auto slug = slugifyImpl (concert);
        return slug.isNotEmpty() ? slug : juce::String ("concert");
    }

    juce::String ConcertSessionPlan::sanitizeRole (const juce::String& role)
    {
        // DATA-32: slugify -> `-` becomes `_`; slugify already produced
        // `[a-z0-9-]`, so this is a plain substitution. Empty -> `unknown`.
        auto slug = slugifyImpl (role).replaceCharacter ('-', '_');

        if (slug.isEmpty())
            slug = "unknown";

        return slug;
    }

    juce::String ConcertSessionPlan::fileNameForChannel (int index, const juce::String& role)
    {
        return juce::String (juce::jlimit (1, maxChannels, index)).paddedLeft ('0', 2)
             + "_" + sanitizeRole (role) + ".wav";
    }

    juce::String ConcertSessionPlan::makeSessionId (juce::int64 epochMs, juce::uint32 randomBits)
    {
        const std::time_t seconds = (std::time_t) (epochMs / 1000);
        std::tm parts = {};

       #if JUCE_WINDOWS
        gmtime_s (&parts, &seconds);
       #else
        gmtime_r (&seconds, &parts);
       #endif

        return juce::String::formatted ("rec-%04d%02d%02d-%02d%02d%02d-%06x",
                                        parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_mday,
                                        parts.tm_hour, parts.tm_min, parts.tm_sec,
                                        (unsigned int) (randomBits & 0xffffffu));
    }

    juce::StringArray ConcertSessionPlan::presetIds()
    {
        return { "band-18", "band-8", "board-2" };
    }

    juce::StringArray ConcertSessionPlan::presetRoles (const juce::String& presetId)
    {
        // Mirrors concert-master/recorder/presets/*.json (roles only; the studio
        // maps channel N to hardware input N).
        if (presetId == "band-18")
            return { "kick", "snare", "hihat", "oh_l", "oh_r", "bass", "gtr1", "gtr2", "keys",
                     "vox1", "vox2", "vox3", "vox4", "tom1", "tom2", "ride", "room_l", "room_r" };

        if (presetId == "band-8")
            return { "kick", "snare", "oh_l", "oh_r", "bass", "gtr1", "vox1", "vox2" };

        if (presetId == "board-2")
            return { "board_l", "board_r" };

        return {};
    }

    juce::StringArray ConcertSessionPlan::presetNames (const juce::String& presetId)
    {
        if (presetId == "band-18")
            return { "Kick", "Snare", "Hi-hat", "Overhead L", "Overhead R", "Bass", "Guitar 1",
                     "Guitar 2", "Keys", "Vocal 1", "Vocal 2", "Vocal 3", "Vocal 4", "Tom 1",
                     "Tom 2", "Ride", "Room L", "Room R" };

        if (presetId == "band-8")
            return { "Kick", "Snare", "Overhead L", "Overhead R", "Bass", "Guitar 1",
                     "Vocal 1", "Vocal 2" };

        if (presetId == "board-2")
            return { "Board L", "Board R" };

        return {};
    }

    juce::String ConcertSessionPlan::defaultRole (int index)
    {
        return "mic_" + juce::String (juce::jlimit (1, maxChannels, index));
    }

    juce::int64 ConcertSessionPlan::bytesForSeconds (int channels, double seconds)
    {
        if (channels <= 0 || seconds <= 0.0)
            return 0;

        return (juce::int64) (juce::jmax (1, channels) * 48000.0 * 3.0 * seconds);
    }

    bool ConcertSessionPlan::checkFreeSpace (juce::int64 freeBytes, juce::String& error,
                                             juce::int64& neededBytes, juce::int64& reserveBytes) const
    {
        if (channels.empty())
        {
            error.clear();
            neededBytes = 0;
            reserveBytes = 0;
            return true;    // nothing to record (defensive: fromRequest rejects it)
        }

        return checkFreeSpaceFor ((int) channels.size(), durationLimitSeconds, freeBytes,
                                  error, neededBytes, reserveBytes);
    }

    bool ConcertSessionPlan::checkFreeSpaceFor (int channels, double durationLimitSeconds,
                                                juce::int64 freeBytes, juce::String& error,
                                                juce::int64& neededBytes, juce::int64& reserveBytes)
    {
        error.clear();
        neededBytes = 0;
        reserveBytes = 0;

        if (channels <= 0)
            return true;    // nothing to record (defensive: fromRequest rejects it)

        const auto duration = durationLimitSeconds > 0.0 ? durationLimitSeconds
                                                          : defaultReservationSeconds;

        neededBytes = bytesForSeconds (channels, duration);
        reserveBytes = juce::jmax (neededBytes / 4, minimumReserveBytes);

        const auto required = neededBytes + reserveBytes;

        if (freeBytes >= required)
            return true;

        const auto describe = [] (juce::int64 bytes)
        {
            return juce::String (bytes / (1024.0 * 1024.0 * 1024.0), 1) + " GB";
        };

        error = "Not enough free disk space for a "
              + juce::String (channels) + "-channel take"
              + (durationLimitSeconds > 0.0
                     ? " of " + juce::String (durationLimitSeconds / 60.0, 0) + " min"
                     : juce::String (" (no duration limit: reserving ")
                           + juce::String (defaultReservationSeconds / 60.0, 0) + " min)")
              + ": need " + describe (neededBytes)
              + " + " + describe (reserveBytes) + " head-room, free "
              + describe (juce::int64 (freeBytes > 0 ? freeBytes : 0)) + ".";
        return false;
    }

    //==============================================================================
    bool ConcertSessionPlan::fromRequest (const ConcertSessionRequest& request,
                                          ConcertSessionPlan& plan,
                                          juce::String& error,
                                          juce::StringArray& warnings)
    {
        plan = ConcertSessionPlan();
        warnings.clear();

        if (request.parentDirectory == juce::File()
            || request.parentDirectory.getFullPathName().isEmpty())
        {
            error = "Choose a destination folder for the recording session.";
            return false;
        }

        if (request.concert.trim().isEmpty())
        {
            error = "Enter a concert name for the session.";
            return false;
        }

        if (request.roles.isEmpty())
        {
            error = "A concert session needs at least one channel role.";
            return false;
        }

        if (request.roles.size() > maxChannels)
        {
            error = "A concert session supports at most " + juce::String (maxChannels) + " channels.";
            return false;
        }

        if (request.sampleRate != 48000)
        {
            error = "A concert session is fixed at 48000 Hz (the device runs at "
                  + juce::String (request.sampleRate) + " Hz).";
            return false;
        }

        if (request.bitDepth != 24)
        {
            error = "A concert session records 24-bit WAV (the device records "
                  + juce::String (request.bitDepth) + "-bit).";
            return false;
        }

        if (request.deviceBackend != "coreaudio" && request.deviceBackend != "alsa"
            && request.deviceBackend != "none")
        {
            error = "Unknown audio backend \"" + request.deviceBackend + "\".";
            return false;
        }

        if (! request.parentDirectory.isDirectory() && ! request.parentDirectory.createDirectory())
        {
            error = "Could not create the destination folder:\n"
                  + request.parentDirectory.getFullPathName();
            return false;
        }

        const auto concert = request.concert.trim();
        const auto slug = slugifyImpl (request.slug.trim().isNotEmpty() ? request.slug : concert);

        if (slug.isEmpty())
        {
            error = "The session folder name has no usable characters (a-z, 0-9, -).";
            return false;
        }

        if (! request.inputs.empty() && (int) request.inputs.size() != request.roles.size())
        {
            error = "The input map has " + juce::String ((int) request.inputs.size())
                  + " entries for " + juce::String (request.roles.size()) + " roles.";
            return false;
        }

        juce::StringArray seenRoles;
        std::set<int> usedInputs;

        for (int i = 0; i < request.roles.size(); ++i)
        {
            const int hardwareInput = request.inputs.empty() ? i + 1 : request.inputs[(size_t) i];

            if (hardwareInput < 1 || hardwareInput > maxChannels)
            {
                error = "Channel " + juce::String (i + 1) + " maps to input "
                      + juce::String (hardwareInput) + " (must be 1.." + juce::String (maxChannels) + ").";
                return false;
            }

            if (! usedInputs.insert (hardwareInput).second)
            {
                error = "Input " + juce::String (hardwareInput) + " is used by more than one channel.";
                return false;
            }

            const auto rawRole = request.roles[i].trim();
            const auto role = sanitizeRole (rawRole);

            if (rawRole.isEmpty())
                warnings.add ("Channel " + juce::String (i + 1) + " has no role; using \"" + role + "\".");
            else if (role != rawRole)
                warnings.add ("Channel " + juce::String (i + 1) + " role \"" + rawRole
                              + "\" was sanitised to \"" + role + "\".");

            if (seenRoles.contains (role, true))
            {
                error = "Duplicate channel role \"" + role
                      + "\" (file names must be unique, case-insensitively).";
                return false;
            }

            seenRoles.add (role);

            ConcertChannel channel;
            channel.index = i + 1;
            channel.role = role;
            channel.hardwareInput = hardwareInput;
            channel.name = i < request.names.size() && request.names[i].trim().isNotEmpty()
                               ? request.names[i].trim()
                               : role;

            plan.channels.push_back (channel);
        }

        // Pairs must reference two selected inputs and be adjacent.
        std::set<int> selectedInputs;

        for (auto& ch : plan.channels)
            selectedInputs.insert (ch.hardwareInput);

        for (auto& pair : request.pairs)
        {
            if (! selectedInputs.count (pair.first) || ! selectedInputs.count (pair.second)
                || pair.first == pair.second)
                continue;

            plan.pairs.push_back ({ juce::jmin (pair.first, pair.second),
                                    juce::jmax (pair.first, pair.second) });
        }

        plan.root = request.parentDirectory.getChildFile (slug);
        plan.slug = slug;
        plan.concert = concert;
        plan.language = request.language == "en" ? "en" : "ru";
        plan.sampleRate = 48000;
        plan.bitDepth = 24;
        plan.synchronousHashes = request.synchronousHashes;
        plan.durationLimitSeconds = juce::jmax (0.0, request.durationLimitSeconds);
        plan.bufferFrames = juce::jlimit (0, 65536, request.bufferFrames);
        plan.deviceBackend = request.deviceBackend;
        plan.deviceKind = request.deviceKind.trim().isNotEmpty() ? request.deviceKind.trim()
                                                                 : juce::String ("studio");
        plan.deviceName = request.deviceName.trim().isNotEmpty() ? request.deviceName.trim()
                                                                 : plan.deviceKind;
        plan.deviceId = request.deviceId;
        plan.presetId = request.presetId;
        plan.createdAt = isoUtc (nowMs());
        plan.sessionId = makeSessionId (nowMs(), (juce::uint32) juce::Random::getSystemRandom().nextInt());

        return true;
    }

    juce::File ConcertSessionPlan::getRecordFile() const     { return root.getChildFile ("record.json"); }
    juce::File ConcertSessionPlan::getJournalFile() const    { return root.getChildFile ("journal.jsonl"); }
    juce::File ConcertSessionPlan::getAudioDirectory() const { return root.getChildFile ("audiofiles"); }

    juce::File ConcertSessionPlan::fileForChannel (int channelIndex) const
    {
        for (auto& channel : channels)
            if (channel.index == channelIndex)
                return getAudioDirectory().getChildFile (fileNameForChannel (channel.index, channel.role));

        return {};
    }

    juce::String ConcertSessionPlan::relativeFilePath (int channelIndex, const juce::String& role)
    {
        return "audiofiles/" + fileNameForChannel (channelIndex, role);
    }

    //==============================================================================
    // WAV header / digest helpers
    //==============================================================================
    ConcertRecorder::WavInfo ConcertRecorder::readWavInfo (const juce::File& file)
    {
        WavInfo info;

        juce::FileInputStream in (file);

        if (! in.openedOk())
            return info;

        const juce::int64 size = in.getTotalLength();

        if (size < 44)
            return info;

        juce::uint8 header[12] = {};

        if (in.read (header, 12) != 12)
            return info;

        const bool isRf64 = std::memcmp (header, "RF64", 4) == 0;

        if (! isRf64 && std::memcmp (header, "RIFF", 4) != 0)
            return info;

        if (std::memcmp (header + 8, "WAVE", 4) != 0)
            return info;

        info.rf64 = isRf64;

        juce::int64 pos = 12;
        bool haveFmt = false;
        int chunkGuard = 0;

        while (pos + 8 <= size && chunkGuard++ < 64)
        {
            juce::uint8 chunk[8] = {};

            if (! in.setPosition (pos) || in.read (chunk, 8) != 8)
                break;

            const auto chunkSize = (juce::int64) readU32 (chunk + 4);
            const juce::int64 payload = pos + 8;

            if (std::memcmp (chunk, "fmt ", 4) == 0)
            {
                juce::uint8 fmt[16] = {};

                if (in.setPosition (payload) && in.read (fmt, 16) >= 16)
                {
                    info.channels = (int) readU16 (fmt + 2);
                    info.sampleRate = (double) readU32 (fmt + 4);
                    info.bitsPerSample = (int) readU16 (fmt + 14);
                    haveFmt = info.channels > 0 && info.bitsPerSample > 0;
                }
            }
            else if (std::memcmp (chunk, "data", 4) == 0)
            {
                info.dataOffset = payload;

                juce::int64 declared = chunkSize;

                if (chunkSize == 0 || (juce::uint32) chunkSize == 0xffffffffu)
                    declared = size - payload;          // header not finalised yet
                else
                    declared = juce::jmin (declared, size - payload);

                info.dataBytes = juce::jmax ((juce::int64) 0, declared);
                break;
            }

            // Chunks are word-aligned (a pad byte follows an odd payload).
            pos = payload + chunkSize + (chunkSize & 1);
        }

        if (! haveFmt || info.dataOffset <= 0)
            return info;

        const juce::int64 frameBytes = (juce::int64) info.channels * (info.bitsPerSample / 8);

        if (frameBytes <= 0)
            return info;

        info.frames = info.dataBytes / frameBytes;
        info.valid = true;
        return info;
    }

    juce::String ConcertRecorder::sha256OfFile (const juce::File& file)
    {
        juce::FileInputStream in (file);

        if (! in.openedOk())
            return {};

        juce::SHA256 hash (in);
        return hash.toHexString().toLowerCase();
    }

    //==============================================================================
    // Recorder
    //==============================================================================
    ConcertRecorder::ConcertRecorder (ConcertSessionPlan sessionPlan)
        : plan (std::move (sessionPlan))
    {
        channels.resize (plan.getChannels().size());
    }

    ConcertRecorder::~ConcertRecorder()
    {
        // Never leave a session claiming "recording" after the owner is gone.
        if (active && ! finalized)
        {
            active = false;
            finalize (false);
        }
    }

    bool ConcertRecorder::begin (juce::String& error)
    {
        if (active || finalized)
        {
            error = "The concert session has already been started.";
            return false;
        }

        lastError.clear();

        const auto root = plan.getRoot();

        if (root.existsAsFile())
        {
            error = "The session path is a file:\n" + root.getFullPathName();
            return false;
        }

        if (root.getChildFile ("record.json").existsAsFile())
        {
            error = "A session already exists in:\n" + root.getFullPathName()
                  + "\nPick another destination or remove the existing session first.";
            return false;
        }

        if (! plan.getAudioDirectory().createDirectory())
        {
            error = "Could not create the session folder:\n"
                  + plan.getAudioDirectory().getFullPathName();
            return false;
        }

        // Protected twins live next to the takes so a hard link can be made on
        // the same filesystem (`link()` never crosses devices).
        plan.getAudioDirectory().getChildFile (".take").createDirectory();

        if (! root.hasWriteAccess())
        {
            error = "The session folder is not writable:\n" + root.getFullPathName();
            return false;
        }

        // FR-JRN-01: append-only, one event per line, flushed with the audio. The
        // stream stays open for the session's lifetime.
        journal = std::make_unique<juce::FileOutputStream> (plan.getJournalFile());

        if (journal == nullptr || journal->failedToOpen())
        {
            journal.reset();
            error = "Could not create the session journal:\n" + plan.getJournalFile().getFullPathName();
            return false;
        }

        active = true;
        finalized = false;
        seq = 0;
        takeFilesStarted = false;
        takeAttempted = false;
        headerWritten = false;
        xrunCount = 0;
        droppedFrames = 0;
        interrupted = false;
        warnedAboutProtection = false;
        segmentIndex = 1;
        currentSegmentLost = false;
        lossAtMs = 0;
        framesAtLoss = 0;
        firstInterruptFrame = -1;
        segmentStartMs = 0;
        gaps.clear();
        channels.assign (channels.size(), ChannelState {});
        firstFrameMs = 0;
        lastMinFrames = 0;
        lastGapBaselineFrames = 0;
        lastFramesEventMs = 0;
        takeStartMs = 0;
        startedAtMs = nowMs();
        finishedAtMs = 0;

        if (! writeRecord ("recording", error))
        {
            active = false;
            return false;
        }

        return true;
    }

    juce::File ConcertRecorder::segmentFileFor (int channelIndex, int segment) const
    {
        const auto index = juce::jlimit (1, maxChannels, channelIndex);
        const auto segmentNumber = juce::jmax (1, segment);

        for (auto& channel : plan.getChannels())
            if (channel.index == index)
            {
                const auto stem = ConcertSessionPlan::fileNameForChannel (channel.index, channel.role)
                                      .upToLastOccurrenceOf (".", false, false);

                return plan.getAudioDirectory().getChildFile (".take")
                           .getChildFile (stem + ".seg" + juce::String (segmentNumber) + ".wav");
            }

        return {};
    }

    juce::File ConcertRecorder::protectedSegmentFileFor (int channelIndex, int segment) const
    {
        const auto file = segmentFileFor (channelIndex, segment);

        if (file == juce::File())
            return {};

        return file.getSiblingFile (file.getFileNameWithoutExtension() + ".prot.wav");
    }

    ConcertRecorder::Segment& ConcertRecorder::currentSegment (size_t channel)
    {
        auto& state = channels[channel];

        if (state.segments.empty())
            state.segments.resize (1);

        return state.segments.back();
    }

    bool ConcertRecorder::takeFilesStartedForSegment() const
    {
        for (auto& state : channels)
            if (! state.segments.empty())
                if (auto& segment = state.segments.back(); segment.measured && segment.frames > 0)
                    return true;

        return false;
    }

    bool ConcertRecorder::protectSegment (size_t channelIndex, Segment& state)
    {
        if (state.file == juce::File())
            return false;

        if (state.protectedFile == juce::File())
            state.protectedFile = protectedSegmentFileFor (plan.getChannels()[channelIndex].index,
                                                           segmentIndex);

        if (state.protectedFile == juce::File())
            return false;

        if (state.protectedFile.existsAsFile())
            return true;

        if (! state.file.existsAsFile())
            return false;

        if (! createHardLink (state.file, state.protectedFile))
        {
            if (! warnedAboutProtection)
            {
                warnedAboutProtection = true;
                sessionWarnings.add ("Could not hard-link the take segments for crash protection ("
                                     + state.protectedFile.getParentDirectory().getFullPathName()
                                     + "); a graph rebuild during the take could lose audio.");
            }

            return false;
        }

        return true;
    }

    void ConcertRecorder::noteTakeFile (int channelIndex, const juce::File& file)
    {
        if (! active || finalized)
            return;

        takeAttempted = true;

        for (size_t i = 0; i < channels.size(); ++i)
        {
            if (plan.getChannels()[i].index != channelIndex)
                continue;

            auto& state = currentSegment (i);
            state.file = file;
            state.protectedFile = protectedSegmentFileFor (channelIndex, segmentIndex);
            protectSegment (i, state);
        }
    }

    void ConcertRecorder::beginSegment (int segment)
    {
        if (! active || finalized)
            return;

        segmentIndex = juce::jmax (segmentIndex + 1, segment);
        currentSegmentLost = false;
        segmentStartMs = 0;
        lastGapBaselineFrames = 0;

        if (lossAtMs == 0)
            lossAtMs = nowMs();

        // Every channel gets an empty slot for the new segment; the namer fills
        // the actual paths as the engine creates them.
        for (auto& state : channels)
            state.segments.resize ((size_t) segmentIndex);

        auto* event = new juce::DynamicObject();
        event->setProperty ("kind", "warning");
        event->setProperty ("code", "take.restarted");
        event->setProperty ("segment", segmentIndex);
        event->setProperty ("framesAtRestart", getTakeFrames());
        appendJournal (juce::var (event));

        lastFramesEventMs = 0;
    }

    void ConcertRecorder::appendJournal (juce::var event)
    {
        if (journal == nullptr || ! journal->openedOk() || ! event.isObject())
            return;

        auto* object = event.getDynamicObject();

        if (object == nullptr)
            return;

        object->setProperty ("v", 1);
        object->setProperty ("seq", ++seq);
        object->setProperty ("at", isoUtc (nowMs()));

        journal->writeText (juce::JSON::toString (event, /*allOnOneLine=*/true) + "\n", false, false, "\n");
        journal->flush();
    }

    void ConcertRecorder::appendFramesEvent (juce::int64 now)
    {
        auto* event = new juce::DynamicObject();
        event->setProperty ("kind", "frames");

        juce::Array<juce::var> list;

        for (size_t i = 0; i < channels.size(); ++i)
        {
            juce::int64 frames = 0;
            juce::int64 bytes = 0;

            for (auto& segment : channels[i].segments)
            {
                frames += segment.measured ? segment.frames : 0;
                bytes += segment.measured ? segment.bytes : 0;
            }

            auto* entry = new juce::DynamicObject();
            entry->setProperty ("i", plan.getChannels()[i].index);
            entry->setProperty ("frames", frames);
            entry->setProperty ("writtenBytes", bytes);
            list.add (juce::var (entry));
        }

        event->setProperty ("ch", juce::var (list));
        appendJournal (juce::var (event));
        lastFramesEventMs = now;
    }

    void ConcertRecorder::appendHeaderEvent()
    {
        auto* event = new juce::DynamicObject();
        event->setProperty ("kind", "header");
        event->setProperty ("sessionId", plan.getSessionId());

        juce::Array<juce::var> list;

        for (size_t i = 0; i < channels.size(); ++i)
        {
            const auto& channel = plan.getChannels()[i];
            auto* entry = new juce::DynamicObject();
            entry->setProperty ("index", channel.index);
            entry->setProperty ("file", ConcertSessionPlan::relativeFilePath (channel.index, channel.role));
            const auto& state = channels[i];
            entry->setProperty ("dataOffset", state.segments.empty() ? (juce::int64) 0
                                                                    : state.segments.back().dataOffset);
            entry->setProperty ("frameBytes", (juce::int64) (plan.getBitDepth() / 8));
            list.add (juce::var (entry));
        }

        auto* format = new juce::DynamicObject();
        format->setProperty ("sampleRate", plan.getSampleRate());
        format->setProperty ("sampleFormat", "int24");
        event->setProperty ("format", juce::var (format));
        event->setProperty ("channels", juce::var (list));

        appendJournal (juce::var (event));
        headerWritten = true;
    }

    void ConcertRecorder::appendXrunEvent (juce::int64 lostFrames, juce::int64 now)
    {
        auto* event = new juce::DynamicObject();
        event->setProperty ("kind", "xrun");
        event->setProperty ("counter", "audio");
        event->setProperty ("lostFrames", juce::jmax ((juce::int64) 0, lostFrames));
        event->setProperty ("source", "timestamp-gap");
        event->setProperty ("estimated", true);
        appendJournal (juce::var (event));
        lastFramesEventMs = now;
    }

    void ConcertRecorder::tick()
    {
        if (! active || finalized)
            return;

        const auto now = nowMs();
        const double rate = (double) plan.getSampleRate();
        bool anyMeasured = false;
        juce::int64 minTotal = std::numeric_limits<juce::int64>::max();
        juce::int64 maxTotal = 0;

        for (size_t c = 0; c < channels.size(); ++c)
        {
            auto& state = channels[c];
            auto& segment = currentSegment (c);

            if (segment.file == juce::File())
                continue;

            if (! segment.file.existsAsFile())
            {
                // The engine unlinked the segment (a Tracktion graph rebuild
                // discards the recording context and deletes its file). The
                // hard-link twin still holds the inode, so nothing is lost; the
                // session restarts the take into the next segment.
                if (segment.measured && segment.frames > 0 && ! segment.lost)
                {
                    segment.lost = true;
                    currentSegmentLost = true;
                    interrupted = true;

                    if (firstInterruptFrame < 0)
                        firstInterruptFrame = lastMinFrames;

                    lossAtMs = now;
                    framesAtLoss = getTakeFrames();

                    if (segment.protectedFile.existsAsFile())
                        sessionWarnings.add ("The engine dropped the take file for channel "
                                             + juce::String (plan.getChannels()[c].index)
                                             + " mid-take (audio preserved: "
                                             + juce::String (segment.frames) + " frames).");

                    auto* event = new juce::DynamicObject();
                    event->setProperty ("kind", "warning");
                    event->setProperty ("code", "take.file-lost");
                    event->setProperty ("channel", plan.getChannels()[c].index);
                    event->setProperty ("segment", segmentIndex);
                    event->setProperty ("frames", segment.frames);
                    appendJournal (juce::var (event));
                }

                if (! segment.lost && ! segment.measured)
                    continue;
            }
            else
            {
                if (! segment.measured)
                    protectSegment (c, segment);

                // FR-CAP-9/22 + FR-CAP-30: reserve the take's extents up front
                // (blocks only: the file length is untouched, so the size-derived
                // frame count in our journal stays honest). Growth reserves ONLY the
                // delta needed to keep a bounded head-room (one 5-minute step) and
                // never adds the running total; a filesystem without preallocation
                // is tolerated (the preflight already checked free space).
                const auto reservationStep = ConcertSessionPlan::bytesForSeconds (1, 300.0); // 5 min

                const auto wanted = plan.getDurationLimitSeconds() > 0.0
                                        ? ConcertSessionPlan::bytesForSeconds (1, plan.getDurationLimitSeconds())
                                        : ConcertSessionPlan::bytesForSeconds (1, ConcertSessionPlan::defaultReservationSeconds);

                const auto written = juce::jmax ((juce::int64) 0, segment.file.getSize() - segment.dataOffset);
                const auto step = concertguard::planPreallocStep (segment.reservedBytes, written,
                                                                 wanted, reservationStep);

                if (step.reserve)
                {
                    if (reserveFileSpace (segment.file, segment.reservedBytes, step.delta))
                    {
                        preallocatedBytes += step.delta;
                        segment.reservedBytes = step.newReserved;
                    }
                }

                const auto info = readWavInfo (segment.file);

                if (! info.valid)
                    continue;

                const bool firstFramesOfSegment = segment.frames == 0 && info.frames > 0;

                segment.frames = info.frames;
                segment.dataOffset = info.dataOffset;
                segment.bytes = info.dataBytes;
                segment.numChannels = info.channels;
                segment.bitsPerSample = info.bitsPerSample;
                segment.sampleRate = info.sampleRate;
                segment.rf64 = info.rf64;
                segment.measured = true;

                // A new segment started producing frames: close the gap that the
                // engine's rebuild opened. The length is the wall-clock distance
                // between the loss and the first new frame (the only estimate the
                // engine gives us).
                if (firstFramesOfSegment && segmentIndex > 1 && lossAtMs > 0)
                {
                    const auto gapFrames = juce::jmax ((juce::int64) 0,
                                                       (juce::int64) ((double) (now - lossAtMs)
                                                                      * rate / 1000.0));

                    Gap gap;
                    gap.startFrame = juce::jmax ((juce::int64) 0, framesAtLoss);
                    gap.frames = gapFrames;

                    if (gapFrames > 0)
                    {
                        gaps.push_back (gap);

                        auto* event = new juce::DynamicObject();
                        event->setProperty ("kind", "warning");
                        event->setProperty ("code", "take.gap");
                        event->setProperty ("segment", segmentIndex);
                        event->setProperty ("startFrame", gap.startFrame);
                        event->setProperty ("frames", gap.frames);
                        appendJournal (juce::var (event));
                    }

                    lossAtMs = 0;
                }
            }

            juce::int64 total = 0;

            for (auto& seg : state.segments)
                total += seg.measured ? seg.frames : 0;

            state.measuredFrames = total;
            anyMeasured = true;
            minTotal = juce::jmin (minTotal, total);
            maxTotal = juce::jmax (maxTotal, total);
        }

        // A restart that never produced a single frame (the engine discarded the
        // fresh recording before our timer could protect it) counts as another
        // loss, so the session restarts once more instead of silently ending.
        if (! currentSegmentLost && segmentIndex > 1 && segmentEmptySinceMs > 0
            && now - segmentEmptySinceMs > 2000 && ! takeFilesStartedForSegment())
        {
            currentSegmentLost = true;
            interrupted = true;

            // No `take.gap` is written here (the segment never produced a frame), so the
            // timeline position of the hole is the only record of WHEN it happened
            // (review D2).
            if (firstInterruptFrame < 0)
                firstInterruptFrame = lastMinFrames;

            auto* event = new juce::DynamicObject();
            event->setProperty ("kind", "warning");
            event->setProperty ("code", "take.file-lost");
            event->setProperty ("segment", segmentIndex);
            event->setProperty ("frames", (juce::int64) 0);
            appendJournal (juce::var (event));
        }

        if (! anyMeasured)
            return;

        if (firstFrameMs == 0 && minTotal > 0)
            firstFrameMs = now;

        if (segmentStartMs == 0 && maxTotal > 0)
            segmentStartMs = now;

        if (segmentEmptySinceMs > 0 && takeFilesStartedForSegment())
            segmentEmptySinceMs = 0;

        juce::ignoreUnused (maxTotal);
        lastMinFrames = (minTotal == std::numeric_limits<juce::int64>::max()) ? 0 : minTotal;

        if (! takeFilesStarted)
        {
            takeFilesStarted = true;
            takeStartMs = now;
            lastFramesEventMs = 0;

            if (! headerWritten)
                appendHeaderEvent();
        }

        // FR-JRN-01: at least every 2 s; 500 ms keeps the crash window small.
        if (now - lastFramesEventMs >= 500)
            appendFramesEvent (now);

        // Gap detection (estimated). JUCE reports device errors only for start
        // failures, so a stream gap is derived from the wall clock versus the
        // payload of the CURRENT segment (a restart starts a new wall-clock
        // window, so the segments' own timings are what matters).
        if (segmentStartMs > 0)
        {
            juce::int64 segmentFrames = 0;

            for (auto& state : channels)
                if (! state.segments.empty())
                    segmentFrames = juce::jmax (segmentFrames,
                                                state.segments.back().measured ? state.segments.back().frames
                                                                               : (juce::int64) 0);

            const juce::int64 elapsed = juce::jmax ((juce::int64) 0, now - segmentStartMs);
            const juce::int64 expected = (juce::int64) ((double) elapsed * rate / 1000.0);
            const juce::int64 deficit = expected - segmentFrames;

            if (deficit > lastGapBaselineFrames + (juce::int64) rate)
            {
                const auto lost = deficit - lastGapBaselineFrames;
                appendXrunEvent (lost, now);
                ++xrunCount;
                droppedFrames += lost;
                lastGapBaselineFrames = deficit;
            }
            else if (deficit + (juce::int64) (rate / 2) < lastGapBaselineFrames)
            {
                // The writer caught up: never report the same gap twice.
                lastGapBaselineFrames = juce::jmax ((juce::int64) 0, deficit);
            }
        }
    }

    juce::var ConcertRecorder::buildDocument (const juce::String& status,
                                              const juce::String& degradedReason,
                                              bool finalised,
                                              bool withHashes) const
    {
        auto* document = new juce::DynamicObject();
        document->setProperty ("schemaVersion", "3");
        document->setProperty ("sessionId", plan.getSessionId());
        document->setProperty ("slug", plan.getSlug());
        document->setProperty ("concert", plan.getConcert());
        document->setProperty ("createdAt", plan.getCreatedAt());
        document->setProperty ("createdBy", creatorTag());
        document->setProperty ("status", status);
        document->setProperty ("language", plan.getLanguage());

        auto* device = new juce::DynamicObject();
        device->setProperty ("kind", plan.getDeviceKind());
        device->setProperty ("name", plan.getDeviceName());
        device->setProperty ("backend", plan.getDeviceBackend());
        device->setProperty ("deviceId", plan.getDeviceId().isNotEmpty() ? juce::var (plan.getDeviceId())
                                                                         : juce::var());
        device->setProperty ("bufferFrames", plan.getBufferFrames() > 0 ? juce::var (plan.getBufferFrames())
                                                                        : juce::var());
        document->setProperty ("device", juce::var (device));

        auto* format = new juce::DynamicObject();
        format->setProperty ("sampleRate", plan.getSampleRate());
        format->setProperty ("sampleFormat", "int24");
        format->setProperty ("bitDepth", plan.getBitDepth());
        format->setProperty ("container", "auto");
        format->setProperty ("endianness", "little");
        format->setProperty ("channelLayout", "mono");
        document->setProperty ("format", juce::var (format));

        document->setProperty ("tap", "PreEQ");

        juce::Array<juce::var> channelList;

        for (auto& channel : plan.getChannels())
        {
            auto* entry = new juce::DynamicObject();
            entry->setProperty ("index", channel.index);
            entry->setProperty ("role", channel.role);
            entry->setProperty ("name", channel.name);
            entry->setProperty ("hardwareInput", channel.hardwareInput);
            entry->setProperty ("fileName",
                                ConcertSessionPlan::fileNameForChannel (channel.index, channel.role));
            channelList.add (juce::var (entry));
        }

        document->setProperty ("channels", juce::var (channelList));

        auto* gainPolicy = new juce::DynamicObject();
        gainPolicy->setProperty ("mode", "fixed-at-soundcheck");
        gainPolicy->setProperty ("note",
                                 "Set the interface gains at soundcheck and do not touch them during "
                                 "the show.");
        document->setProperty ("gainPolicy", juce::var (gainPolicy));

        auto* backup = new juce::DynamicObject();
        backup->setProperty ("kind", "broadcast-mp3");
        backup->setProperty ("note", "Enable the RAW Radio broadcast recording as a backup.");
        document->setProperty ("backup", juce::var (backup));

        auto* monitor = new juce::DynamicObject();
        monitor->setProperty ("mode", "a");
        monitor->setProperty ("outputDevice", "same");
        monitor->setProperty ("outputDeviceId", juce::var());
        monitor->setProperty ("outputSampleRate", 48000);
        monitor->setProperty ("channelIndex", juce::var());
        monitor->setProperty ("gainDb", 0.0);
        monitor->setProperty ("loopback", false);
        monitor->setProperty ("clockWarning", false);
        document->setProperty ("monitor", juce::var (monitor));

        juce::int64 payloadBytes = 0;
        juce::int64 minFrames = std::numeric_limits<juce::int64>::max();
        juce::Array<juce::var> fileList;

        if (finalised)
        {
            // Every entry describes the ASSEMBLED file that is really on disk —
            // never a segment, never a path that only exists in memory.
            for (size_t i = 0; i < channels.size(); ++i)
            {
                const auto& channel = plan.getChannels()[i];
                const auto finalFile = plan.fileForChannel (channel.index);
                const auto info = readWavInfo (finalFile);

                if (! info.valid || info.frames <= 0)
                    continue;

                auto* entry = new juce::DynamicObject();
                entry->setProperty ("channelIndex", channel.index);
                entry->setProperty ("path", ConcertSessionPlan::relativeFilePath (channel.index, channel.role));
                entry->setProperty ("format", info.rf64 ? "rf64" : "wav");
                entry->setProperty ("dataOffset", info.dataOffset);
                entry->setProperty ("frames", info.frames);
                entry->setProperty ("bytes", info.dataBytes);

                if (withHashes)
                {
                    const auto digest = sha256OfFile (finalFile);

                    if (digest.isNotEmpty())
                        entry->setProperty ("sha256", digest);
                }

                fileList.add (juce::var (entry));
                payloadBytes += info.dataBytes;
                minFrames = juce::jmin (minFrames, info.frames);
            }
        }

        if (minFrames == std::numeric_limits<juce::int64>::max())
            minFrames = 0;

        auto* telemetry = new juce::DynamicObject();
        telemetry->setProperty ("enabled", true);
        telemetry->setProperty ("periodMs", 1000);
        telemetry->setProperty ("audioXrunCount", xrunCount);
        telemetry->setProperty ("diskWriteErrorCount", 0);
        telemetry->setProperty ("droppedFrames", droppedFrames);
        telemetry->setProperty ("lastUpdateAt", finalised ? juce::var (isoUtc (finishedAtMs)) : juce::var());
        document->setProperty ("telemetry", juce::var (telemetry));

        auto* journalState = new juce::DynamicObject();
        journalState->setProperty ("path", "journal.jsonl");
        journalState->setProperty ("formatVersion", 1);
        journalState->setProperty ("flushIntervalMs", 2000);
        journalState->setProperty ("framesFlushed", minFrames);
        journalState->setProperty ("writtenBytes", payloadBytes);
        journalState->setProperty ("lastSeq", seq);
        journalState->setProperty ("lastFlushAt", finalised ? juce::var (isoUtc (finishedAtMs)) : juce::var());
        document->setProperty ("journal", juce::var (journalState));

        document->setProperty ("files", juce::var (fileList));

        // DATA-51: one whole-file clip per channel at the timeline start. A take
        // with no audio leaves `clips: []` (an empty timeline — a failed session).
        juce::Array<juce::var> clipList;

        if (finalised && minFrames > 0)
        {
            int clipNumber = 1;

            for (auto& channel : plan.getChannels())
            {
                auto* source = new juce::DynamicObject();
                source->setProperty ("channel", channel.index);
                source->setProperty ("startFrame", (juce::int64) 0);

                auto* clip = new juce::DynamicObject();
                clip->setProperty ("id", "c-" + juce::String (clipNumber++));

                juce::Array<juce::var> targets;
                targets.add (channel.index);
                clip->setProperty ("channels", juce::var (targets));

                juce::Array<juce::var> sources;
                sources.add (juce::var (source));
                clip->setProperty ("sources", juce::var (sources));

                clip->setProperty ("timelineStartFrame", (juce::int64) 0);
                clip->setProperty ("lengthFrames", minFrames);
                clip->setProperty ("fadeInFrames", (juce::int64) 0);
                clip->setProperty ("fadeOutFrames", (juce::int64) 0);
                clipList.add (juce::var (clip));
            }
        }

        document->setProperty ("clips", juce::var (clipList));

        auto* edits = new juce::DynamicObject();
        edits->setProperty ("version", 1);
        edits->setProperty ("markers", emptyArray());
        document->setProperty ("edits", juce::var (edits));

        auto* repair = new juce::DynamicObject();
        repair->setProperty ("required",
                             status != "completed" && status != "recording" && status != "planned");
        repair->setProperty ("reason", degradedReason.isNotEmpty() ? juce::var (degradedReason)
                                                                   : juce::var());
        document->setProperty ("repair", juce::var (repair));

        auto* summary = new juce::DynamicObject();

        if (finalised)
        {
            // `firstFrameMs` is the moment the first frame hit the disk — the
            // honest start of the take (device init/count-in are not recording).
            const auto startedMs = firstFrameMs > 0 ? firstFrameMs
                                                    : (takeStartMs > 0 ? takeStartMs : startedAtMs);
            summary->setProperty ("startedAt", juce::var (isoUtc (startedMs)));
            summary->setProperty ("finishedAt", juce::var (isoUtc (finishedAtMs)));
            summary->setProperty ("durationSec",
                                  minFrames > 0 ? juce::var ((double) minFrames / 48000.0) : juce::var());
            summary->setProperty ("degradedReason", degradedReason.isNotEmpty()
                                                        ? juce::var (degradedReason)
                                                        : juce::var());
        }
        else
        {
            summary->setProperty ("startedAt", juce::var (isoUtc (firstFrameMs > 0 ? firstFrameMs
                                                                                    : startedAtMs)));
            summary->setProperty ("finishedAt", juce::var());
            summary->setProperty ("durationSec", juce::var());
            summary->setProperty ("degradedReason", juce::var());
        }

        summary->setProperty ("repaired", false);
        document->setProperty ("summary", juce::var (summary));

        document->setProperty ("runbookVersion", "3");

        return juce::var (document);
    }

    bool ConcertRecorder::writeRecord (const juce::String& status, juce::String& error)
    {
        return writeJsonAtomically (plan.getRecordFile(),
                                    buildDocument (status, {}, false, false),
                                    error);
    }

    juce::int64 ConcertRecorder::getGapsTotalFrames() const noexcept
    {
        juce::int64 total = 0;

        for (auto& gap : gaps)
            total += gap.frames;

        return total;
    }

    void ConcertRecorder::noteDeviceLost (const juce::String& reason)
    {
        if (! active || finalized || deviceLost)
            return;

        deviceLost = true;
        interrupted = true;

        auto* event = new juce::DynamicObject();
        event->setProperty ("kind", "warning");
        event->setProperty ("code", "device.lost");
        event->setProperty ("reason", reason.isNotEmpty() ? reason : juce::String ("unknown"));
        event->setProperty ("segment", segmentIndex);
        event->setProperty ("frames", getTakeFrames());
        appendJournal (juce::var (event));

        sessionWarnings.add ("The audio device was lost: " + reason
                             + ". The take was stopped and finalized.");
    }

    bool ConcertRecorder::flushAndSync()
    {
        if (! active && ! finalized)
            return false;

        bool ok = true;

        for (auto& state : channels)
            for (auto& segment : state.segments)
            {
                if (segment.file != juce::File() && segment.file.existsAsFile())
                    ok = syncFileToDisk (segment.file) && ok;

                if (segment.protectedFile != juce::File() && segment.protectedFile.existsAsFile())
                    ok = syncFileToDisk (segment.protectedFile) && ok;
            }

        return ok;
    }

    juce::Array<juce::File> ConcertRecorder::activeSegmentFiles() const
    {
        juce::Array<juce::File> files;

        for (size_t i = 0; i < channels.size(); ++i)
        {
            if (channels[i].segments.empty())
                continue;

            const auto& segment = channels[i].segments.back();

            if (segment.file != juce::File() && segment.file.existsAsFile())
                files.add (segment.file);
        }

        return files;
    }

    ConcertRecorder::FinalizeSignals ConcertRecorder::collectFinalizeSignals() const
    {
        FinalizeSignals signals;
        // `deviceLost` is NOT part of "take started": a prepared-only session (Open)
        // that loses the device before Record must stay `planned` on close, not failed.
        signals.takeStarted = hasTakeStarted();
        signals.deviceLost = deviceLost;
        signals.interrupted = interrupted;
        signals.gapFrames = getGapsTotalFrames();
        signals.xruns = xrunCount;
        signals.restarts = getRestartCount();

        // Split the restart gaps: one that ENDS inside the startup window is the engine's
        // post-start device-list rebuild (owner report 2026-12-11: `take.file-lost` ~0.9 s
        // in, a 1.833 s gap, all files intact) — a note, not a degradation. Anything later
        // is audio lost in the middle of the set.
        splitGapsByWindow (gaps, 48000, signals.startGapFrames, signals.lateGapFrames);

        // A hole AFTER the window with no measurable gap (the restarted segment never
        // wrote a frame, so no `take.gap` exists) is still lost audio (review D2).
        const auto windowFrames = (juce::int64) std::ceil (startGapWindowSeconds * 48000.0);
        signals.interruptedAfterWindow = interrupted && firstInterruptFrame > windowFrames;

        juce::int64 minFrames = std::numeric_limits<juce::int64>::max();
        juce::int64 maxFrames = 0;

        for (auto& state : channels)
        {
            if (! state.measured || state.measuredFrames <= 0)
            {
                signals.anyChannelMissing = true;
                continue;
            }

            minFrames = juce::jmin (minFrames, state.measuredFrames);
            maxFrames = juce::jmax (maxFrames, state.measuredFrames);
        }

        signals.maxFrames = maxFrames;
        signals.lengthsDiffer = maxFrames > 0 && minFrames != maxFrames;
        return signals;
    }

    juce::String ConcertRecorder::classifyForFinalize (const FinalizeSignals& signals,
                                                       juce::String& degradedReason)
    {
        degradedReason.clear();

        if (signals.maxFrames <= 0)
        {
            // A prepared session whose take never started is NOT a failure: cm's
            // schema (DATA-04) defines `planned` for exactly this state ("the
            // recording was never started; nothing to import").
            if (! signals.takeStarted)
            {
                degradedReason.clear();
                return "planned";
            }

            degradedReason = "channel-error";
            return "failed";
        }

        // OWNER REPORT (2026-12-11, XR18, 8 x 120 s): a device-list rebuild ~0.9 s after
        // the start made the engine discard the take, the restart path recovered it, and a
        // `device-lost` reason was written although `device.lost = 0` — the pipeline then
        // demanded `--accept-degraded` for a take that lost no device. `device-lost` is now
        // reserved for a REAL loss.
        if (signals.deviceLost)
        {
            degradedReason = "device-lost";
            return "degraded";
        }

        // Data actually missing: a channel with no audio, unequal lengths, or frames lost to
        // a restart AFTER the startup window. The cm enum has no finer value than
        // `channel-error`; `degradedCauseForSignals` names the real cause.
        //
        // Deliberately NOT here:
        //  * `xruns` (review M2) — derived from the wall clock, so a stalled message thread
        //    produces one while the audio is intact; telemetry + warning;
        //  * a restart INSIDE the startup window (owner report 2026-12-11, XR18) — the
        //    engine's post-start device rebuild discards the first ~1 s of every take and
        //    the restart path recovers it; the files are complete and equal-length, so the
        //    take is `completed` and the lost frames are reported as a warning plus
        //    `getStartGapFrames()` (the cm enum has no `start-gap` value and `summary` is
        //    closed by the schema).
        if (signals.anyChannelMissing || signals.lengthsDiffer || signals.lateGapFrames > 0
            || signals.interruptedAfterWindow)
        {
            degradedReason = "channel-error";
            return "degraded";
        }

        // A start-window restart (with or without a measured gap) or a restart that lost
        // NOTHING: one file per channel, equal lengths.
        return "completed";
    }

    juce::String ConcertRecorder::degradedCauseForSignals (const FinalizeSignals& signals)
    {
        if (signals.maxFrames <= 0 && ! signals.takeStarted)
            return {};

        if (signals.deviceLost)
            return "device-lost";

        if (signals.maxFrames <= 0 || signals.anyChannelMissing)
            return "channel-error";

        // A gap AFTER the startup window, or a file the engine discarded once the take
        // already held material: real lost audio.
        if (signals.lateGapFrames > 0 || signals.interruptedAfterWindow)
            return "interrupted";

        if (signals.startGapFrames > 0)
            return "start-gap";

        // A restart/file-discard that lost nothing (the twin kept every frame).
        if (signals.interrupted || signals.restarts > 0)
            return "take-restart";

        // `xruns` are telemetry, not a degradation cause (see `classifyForFinalize`): they
        // are reported by the HUD and by the warning `finalize()` records.
        return {};
    }

    juce::String ConcertRecorder::getDegradedCause() const
    {
        return degradedCauseForSignals (collectFinalizeSignals());
    }

    void ConcertRecorder::splitGapsByWindow (const std::vector<Gap>& gapList, int sampleRate,
                                              juce::int64& startGapFrames,
                                              juce::int64& lateGapFrames)
    {
        startGapFrames = 0;
        lateGapFrames = 0;

        const auto rate = juce::jmax (1, sampleRate);
        const auto windowFrames = (juce::int64) std::ceil (startGapWindowSeconds * (double) rate);

        for (auto& gap : gapList)
        {
            // Both ends must be inside: a gap that STARTS inside the window but runs past
            // it lost audio of the performance, so it is late.
            if (gap.startFrame <= windowFrames && gap.startFrame + gap.frames <= windowFrames)
                startGapFrames += gap.frames;
            else
                lateGapFrames += gap.frames;
        }
    }

    juce::int64 ConcertRecorder::getStartGapFrames() const
    {
        juce::int64 startFrames = 0;
        juce::int64 lateFrames = 0;
        splitGapsByWindow (gaps, 48000, startFrames, lateFrames);
        return startFrames;
    }

    juce::String ConcertRecorder::statusForFinalize (juce::String& degradedReason) const
    {
        return classifyForFinalize (collectFinalizeSignals(), degradedReason);
    }

    //==============================================================================
    // Segment assembly: the engine writes one WAV per segment (a graph rebuild
    // starts a new one); the session contract wants exactly one file per channel.
    //==============================================================================
    namespace
    {
        bool writeCanonicalWavHeader (juce::OutputStream& out, juce::int64 frames,
                                      int sampleRate, int numChannels, int bitsPerSample)
        {
            const juce::int64 frameBytes = (juce::int64) numChannels * (bitsPerSample / 8);
            const juce::int64 dataBytes = frames * frameBytes;

            auto writeU32 = [&out] (juce::uint32 value)
            {
                char bytes[4] = { (char) (value & 0xff), (char) ((value >> 8) & 0xff),
                                  (char) ((value >> 16) & 0xff), (char) ((value >> 24) & 0xff) };
                out.write (bytes, 4);
            };
            auto writeU16 = [&out] (juce::uint16 value)
            {
                char bytes[2] = { (char) (value & 0xff), (char) ((value >> 8) & 0xff) };
                out.write (bytes, 2);
            };

            out.write ("RIFF", 4);
            writeU32 ((juce::uint32) (36 + dataBytes));
            out.write ("WAVE", 4);
            out.write ("fmt ", 4);
            writeU32 (16);
            writeU16 (1);                                   // PCM
            writeU16 ((juce::uint16) numChannels);
            writeU32 ((juce::uint32) sampleRate);
            writeU32 ((juce::uint32) (sampleRate * frameBytes));
            writeU16 ((juce::uint16) frameBytes);
            writeU16 ((juce::uint16) bitsPerSample);
            out.write ("data", 4);
            writeU32 ((juce::uint32) dataBytes);

            return out.getPosition() == 44;
        }

        /** Releases the preallocated tail of a finished WAV without changing its
            logical bytes (FR-CAP-30 / FR-FILE-08). A plain `ftruncate(size)` does
            NOT drop blocks allocated beyond EOF on APFS; growing by one byte and
            truncating back to the original size makes the second truncate free
            every block past EOF. The +1 byte is immediately truncated away and the
            original payload is untouched (verified on APFS: st_blocks returns to
            logical size, SHA-256 unchanged). On Linux the same grow/shrink drops
            extents left by `fallocate(KEEP_SIZE)`.

            Policy: BEST-EFFORT, fail-closed only on corruption risk. If the file
            cannot be opened/measured or the first grow fails, its bytes are still
            intact at the original logical size: return true and put a warning in
            `message` (the channel is NOT failed). The only fatal case is when the
            grow succeeded and the shrink-back failed on both attempts (the logical
            size would stay `size + 1`): then message holds the error and false is
            returned. Platforms without POSIX truncate are a silent no-op. */
        bool reclaimFilePrealloc (const juce::File& file, juce::String& message)
        {
            message.clear();

           #if RRS_POSIX_FALLOCATE
            if (! file.existsAsFile())
                return true;    // nothing to reclaim (a missing file is handled by the caller)

            const auto path = file.getFullPathName();
            const auto fd = ::open (path.toRawUTF8(), O_RDWR);

            if (fd < 0)
            {
                message = "Could not open " + path
                        + " to release the preallocated tail; the file was left intact.";
                return true;
            }

            struct stat info = {};

            if (::fstat (fd, &info) != 0)
            {
                ::close (fd);
                message = "Could not measure " + path
                        + " to release the preallocated tail; the file was left intact.";
                return true;
            }

            const auto size = (juce::int64) info.st_size;

            if (size <= 0)
            {
                ::ftruncate (fd, 0);
                ::close (fd);
                return true;
            }

            if (::ftruncate (fd, (off_t) (size + 1)) != 0)
            {
                // The grow failed: logical size is untouched, keep the channel.
                message = "Could not release the preallocated tail of " + path
                        + "; the file was left at its logical size.";
                ::close (fd);
                return true;
            }

            if (::ftruncate (fd, (off_t) size) != 0)
                ::ftruncate (fd, (off_t) size);     // second attempt

            struct stat after = {};
            const auto restored = (::fstat (fd, &after) == 0)
                                      ? ((juce::int64) after.st_size == size)
                                      : (file.getSize() == size);

            ::close (fd);

            if (! restored)
            {
                message = "Could not restore " + path
                        + " after releasing the preallocated tail (logical size left at "
                        + juce::String (size + 1) + " bytes).";
                return false;
            }

            return true;
           #else
            juce::ignoreUnused (file, message);
            return true;
           #endif
        }

        /** Trims a WAV to `frames` IN PLACE (no copy): truncates the payload and
            rewrites the RIFF/`data` sizes. Used when a single segment is a little
            longer than the shortest channel — copying gigabytes to drop one block
            would be absurd. */
        bool trimWavInPlace (const juce::File& file, juce::int64 frames, juce::String& error)
        {
            const auto info = ConcertRecorder::readWavInfo (file);

            if (! info.valid || info.channels <= 0 || info.bitsPerSample <= 0)
            {
                error = "Cannot trim " + file.getFullPathName() + ": unreadable WAV header";
                return false;
            }

            const auto frameBytes = (juce::int64) info.channels * (info.bitsPerSample / 8);
            const auto targetSize = info.dataOffset + frames * frameBytes;

            if (targetSize > file.getSize())
            {
                error = "Cannot trim " + file.getFullPathName() + ": shorter than requested";
                return false;
            }

            juce::FileOutputStream out (file);      // opens O_RDWR, does NOT truncate

            if (! out.openedOk())
            {
                error = "Cannot open " + file.getFullPathName() + " for trimming";
                return false;
            }

            char sizeField[4] = {};

            auto writeU32Field = [&out, &sizeField] (juce::int64 position, juce::int64 value)
            {
                sizeField[0] = (char) (value & 0xff);
                sizeField[1] = (char) ((value >> 8) & 0xff);
                sizeField[2] = (char) ((value >> 16) & 0xff);
                sizeField[3] = (char) ((value >> 24) & 0xff);

                return out.setPosition (position) && out.write (sizeField, 4);
            };

            // Truncate first (it flushes), then patch the sizes.
            if (! out.setPosition (targetSize) || ! out.truncate())
            {
                error = "Cannot truncate " + file.getFullPathName();
                return false;
            }

            const bool ok = writeU32Field (info.dataOffset - 4, targetSize - info.dataOffset)
                         && writeU32Field (4, targetSize - 8);

            if (! ok)
            {
                error = "Cannot rewrite the header of " + file.getFullPathName();
                return false;
            }

            out.flush();
            return true;
        }

        bool copyPayload (const juce::File& source, juce::int64 dataOffset, juce::int64 dataBytes,
                          juce::OutputStream& out)
        {
            juce::FileInputStream in (source);

            if (! in.openedOk() || ! in.setPosition (dataOffset))
                return false;

            constexpr int chunkSize = 1 << 20;
            juce::HeapBlock<char> buffer ((size_t) chunkSize);
            juce::int64 remaining = dataBytes;

            while (remaining > 0)
            {
                const auto want = (int) juce::jmin ((juce::int64) chunkSize, remaining);
                const auto got = in.read (buffer.getData(), want);

                if (got <= 0)
                    return false;

                if (! out.write (buffer.getData(), (size_t) got))
                    return false;

                remaining -= got;
            }

            return true;
        }
    }

    bool ConcertRecorder::assembleChannel (size_t channelIndex, juce::int64 limitFrames,
                                           juce::String& error)
    {
        auto& state = channels[channelIndex];
        const auto& channel = plan.getChannels()[channelIndex];
        const auto finalFile = plan.fileForChannel (channel.index);

        // A segment the engine unlinked is read from its hard-link twin (same
        // inode, so the payload is complete and exact).
        struct Source
        {
            juce::File file;
            juce::File engineFile;
            juce::File twin;
            juce::int64 dataOffset = 0;
            juce::int64 bytes = 0;
            juce::int64 frames = 0;
            int numChannels = 0;
            int bitsPerSample = 0;
            double sampleRate = 0.0;
            bool fromTwin = false;
        };

        std::vector<Source> present;
        juce::int64 totalFrames = 0;

        for (auto& segment : state.segments)
        {
            Source source;
            source.engineFile = segment.file;
            source.twin = segment.protectedFile;

            const bool engineFileThere = segment.file != juce::File() && segment.file.existsAsFile();
            const bool twinThere = segment.protectedFile != juce::File()
                                && segment.protectedFile.existsAsFile();

            if (! engineFileThere && ! twinThere)
                continue;

            source.file = engineFileThere ? segment.file : segment.protectedFile;
            source.fromTwin = ! engineFileThere;

            const auto info = readWavInfo (source.file);

            if (! info.valid || info.frames <= 0)
                continue;

            source.dataOffset = info.dataOffset;
            source.bytes = info.dataBytes;
            source.frames = info.frames;
            source.numChannels = info.channels;
            source.bitsPerSample = info.bitsPerSample;
            source.sampleRate = info.sampleRate;

            totalFrames += source.frames;
            present.push_back (source);
        }

        if (present.empty())
            return false;

        auto cleanup = [&present]
        {
            for (auto& source : present)
            {
                if (source.engineFile != juce::File() && source.engineFile.existsAsFile()
                    && source.engineFile != source.file)
                    source.engineFile.deleteFile();

                if (source.twin != juce::File() && source.twin.existsAsFile()
                    && source.twin != source.file)
                    source.twin.deleteFile();
            }
        };

        // One segment: rename (no copy) and, when it is a little longer than the
        // shortest channel, trim it in place. The engine's own header stays
        // valid, and `files[].dataOffset` keeps pointing at its payload.
        if (present.size() == 1 && present.front().numChannels == 1
            && present.front().bitsPerSample == 24)
        {
            auto& source = present.front();

            if (source.file != finalFile)
            {
                finalFile.deleteFile();

                if (! source.file.moveFileTo (finalFile))
                {
                    error = "Could not move the take into " + finalFile.getFullPathName();
                    return false;
                }
            }

            cleanup();
            source.file = finalFile;

            auto info = readWavInfo (finalFile);

            if (! info.valid || info.frames <= 0)
            {
                error = "The assembled take is not a valid WAV: " + finalFile.getFullPathName();
                return false;
            }

            // Always truncate to the exact payload: this both enforces the equal
            // length invariant and releases the preallocated tail (FR-FILE-08), so
            // the archived take does not keep a 15-minute extent on disk.
            const auto targetFrames = juce::jmin (info.frames, limitFrames);

            if (targetFrames < info.frames || info.dataOffset + info.dataBytes != finalFile.getSize())
            {
                if (! trimWavInPlace (finalFile, targetFrames, error))
                    return false;
            }

            // FR-CAP-30 / FR-FILE-08: even a channel whose logical size already
            // equals its payload (the shortest one, or every channel when lengths
            // match) may carry a preallocated tail. Release it unconditionally so
            // `st_blocks * 512 ≈ size` for every final `audiofiles/*.wav` and the
            // hash pass sees only the payload. Best effort: a skipped reclaim is a
            // session warning, never a failed channel.
            {
                juce::String reclaimMessage;

                if (! reclaimFilePrealloc (finalFile, reclaimMessage))
                {
                    error = reclaimMessage;
                    return false;
                }

                if (reclaimMessage.isNotEmpty())
                    sessionWarnings.add (reclaimMessage);
            }

            info = readWavInfo (finalFile);

            if (! info.valid || info.frames != juce::jmin (source.frames, limitFrames))
            {
                error = "The trimmed take is inconsistent: " + finalFile.getFullPathName();
                return false;
            }

            state.measuredFrames = info.frames;
            state.measured = true;
            state.segments = { Segment {} };
            state.segments[0].frames = info.frames;
            return true;
        }

        // Several segments: concatenate the payloads sample-exactly into a fresh
        // canonical WAV (mono 24-bit at the session rate; the engine writes that).
        const auto& first = present.front();

        if (first.numChannels != 1 || first.bitsPerSample != 24
            || juce::roundToInt (first.sampleRate) != plan.getSampleRate())
        {
            error = "Unexpected take format (only mono 24-bit/48 kHz is supported): "
                  + first.file.getFullPathName();
            return false;
        }

        // Every channel is capped at `limitFrames` (the shortest channel) so the
        // session has one length, which `cm` requires. Trimming beats zero-padding:
        // padding would invent audio at the end of the take.
        const auto frameBytes = (juce::int64) 3;     // mono 24-bit
        const auto outputFrames = juce::jmin (totalFrames, limitFrames);

        if (outputFrames <= 0)
            return false;

        const auto temp = finalFile.getSiblingFile (finalFile.getFileNameWithoutExtension()
                                                    + ".assembling.wav");
        temp.deleteFile();

        {
            auto out = temp.createOutputStream();

            if (out == nullptr || ! out->openedOk())
            {
                error = "Could not write " + temp.getFullPathName();
                return false;
            }

            if (! writeCanonicalWavHeader (*out, outputFrames, plan.getSampleRate(), 1, 24))
            {
                error = "Could not write the WAV header for " + temp.getFullPathName();
                return false;
            }

            juce::int64 remainingBytes = outputFrames * frameBytes;

            for (auto& source : present)
            {
                if (remainingBytes <= 0)
                    break;

                const auto take = juce::jmin (source.bytes, remainingBytes);

                if (take <= 0)
                    continue;

                if (! copyPayload (source.file, source.dataOffset, take, *out))
                {
                    error = "Could not copy " + source.file.getFullPathName()
                          + " into the assembled take";
                    out.reset();
                    temp.deleteFile();
                    return false;
                }

                remainingBytes -= take;
            }

            out->flush();
            out.reset();

            if (remainingBytes > 0)
            {
                error = "The assembled take is short by " + juce::String (remainingBytes)
                      + " bytes: " + finalFile.getFullPathName();
                temp.deleteFile();
                return false;
            }
        }

        finalFile.deleteFile();

        if (! temp.moveFileTo (finalFile))
        {
            error = "Could not move the assembled take into " + finalFile.getFullPathName();
            temp.deleteFile();
            return false;
        }

        // The freshly written file has no preallocated tail, but reclaim anyway:
        // the contract is identical for both finalisation paths (FR-CAP-30). Same
        // best-effort policy as above.
        {
            juce::String reclaimMessage;

            if (! reclaimFilePrealloc (finalFile, reclaimMessage))
            {
                error = reclaimMessage;
                return false;
            }

            if (reclaimMessage.isNotEmpty())
                sessionWarnings.add (reclaimMessage);
        }

        const auto info = readWavInfo (finalFile);

        if (! info.valid || info.frames != outputFrames)
        {
            error = "The assembled take is inconsistent (" + juce::String (info.frames)
                  + " vs " + juce::String (outputFrames) + " frames): "
                  + finalFile.getFullPathName();
            return false;
        }

        cleanup();

        state.measuredFrames = info.frames;
        state.measured = true;
        state.segments = { Segment {} };
        state.segments[0].frames = info.frames;
        return true;
    }

    bool ConcertRecorder::finalize (const bool synchronousHashes)
    {
        if (! active)
            return false;

        // FR-CAP-9/12, NFR-CAP-4: force the audio (and our journal) out to disk
        // BEFORE the manifest is written, so a stop/crash right after finalize
        // cannot leave a record.json that describes data still in page cache.
        flushAndSync();

        active = false;

        // The engine has closed the files by now (the caller finalizes after the
        // transport stopped and the sizes settled): assemble one WAV per channel.
        //
        // Each input device writes its own file, so the per-channel totals can
        // differ by up to one audio block (the writer's last block boundary plus
        // the per-device latency adjust). With several segments the sums diverge
        // even more. `cm` rejects a session whose channel lengths differ, so every
        // channel is trimmed to the SHORTEST one (never zero-padded: padding would
        // invent audio at the end of the take).
        juce::int64 minTotal = std::numeric_limits<juce::int64>::max();
        juce::int64 maxTotal = 0;
        bool anyRaw = false;

        for (auto& state : channels)
        {
            juce::int64 total = 0;

            for (auto& segment : state.segments)
                if (segment.measured && segment.frames > 0)
                    total += segment.frames;

            if (total > 0)
            {
                anyRaw = true;
                minTotal = juce::jmin (minTotal, total);
                maxTotal = juce::jmax (maxTotal, total);
            }
        }

        if (! anyRaw)
            minTotal = 0;

        for (size_t c = 0; c < channels.size(); ++c)
        {
            auto& state = channels[c];

            if (state.segments.empty() || minTotal <= 0)
                continue;

            juce::String assembleError;

            if (! assembleChannel (c, minTotal, assembleError))
            {
                if (assembleError.isNotEmpty())
                    sessionWarnings.add (assembleError);

                continue;
            }

            const auto finalFile = plan.fileForChannel (plan.getChannels()[c].index);
            const auto info = readWavInfo (finalFile);

            if (! info.valid || info.frames <= 0)
            {
                state.measuredFrames = 0;
                continue;
            }

            state.measuredFrames = info.frames;
        }

        // `statusForFinalize` reads per-channel totals.
        for (auto& state : channels)
            state.measured = state.measuredFrames > 0;

        // Report the invariant trim: `cm` needs equal channel lengths, and the
        // engine's own counts are not block-aligned across devices.
        trimmedFrames = maxTotal > minTotal ? maxTotal - minTotal : 0;

        if (trimmedFrames > 0)
        {
            auto* event = new juce::DynamicObject();
            event->setProperty ("kind", "warning");
            event->setProperty ("code", "take.trimmed");
            event->setProperty ("frames", trimmedFrames);
            event->setProperty ("channelMaxFrames", maxTotal);
            event->setProperty ("channelMinFrames", minTotal);
            appendJournal (juce::var (event));

            sessionWarnings.add ("Trimmed " + juce::String (trimmedFrames)
                                 + " frame(s) from the longest channels so every channel "
                                   "has the same length (cm requires it).");
        }

        // Drop the staging directory once it is empty (a twin that could not be
        // assembled is kept: losing audio is worse than a leftover file).
        bool anyStagingLeft = false;

        for (auto& state : channels)
            for (auto& segment : state.segments)
                if (segment.protectedFile.existsAsFile() || segment.file.existsAsFile())
                    anyStagingLeft = true;

        if (! anyStagingLeft)
            plan.getAudioDirectory().getChildFile (".take").deleteRecursively();

        juce::String degradedReason;
        const auto status = statusForFinalize (degradedReason);
        finishedAtMs = nowMs();
        finalized = true;

        // REVIEW M2: a measured stream gap is WORTH TELLING (the take may be shorter than
        // the wall clock) but it is not a degradation of the files: telemetry + warning.
        // D3: "complete and equal-length" is only claimed when the take really is
        // `completed`; a degraded take must not be described as intact.
        const auto intact = status == "completed";

        if (xrunCount > 0)
            sessionWarnings.add ("The recorder measured " + juce::String (xrunCount)
                                 + " stream gap(s) (xrun): the take may be shorter than the wall "
                                   "clock"
                                 + (intact ? juce::String (", but the channel files are complete "
                                                           "and equal-length.")
                                           : juce::String ("."))
                                 + " See the journal.");

        // OWNER REPORT 2026-12-11: every take restarts once right after the start (the
        // engine's post-start device-list rebuild). D4: say WHERE the hole is (start..end
        // inside the window) instead of a bare total.
        juce::int64 startGaps = 0;
        juce::int64 lateGaps = 0;
        splitGapsByWindow (gaps, 48000, startGaps, lateGaps);

        if (startGaps > 0)
        {
            juce::int64 firstFrame = -1;
            juce::int64 lastEnd = -1;

            for (auto& gap : gaps)
            {
                if (gap.startFrame + gap.frames > (juce::int64) std::ceil (startGapWindowSeconds * 48000.0))
                    continue;

                if (firstFrame < 0 || gap.startFrame < firstFrame)
                    firstFrame = gap.startFrame;

                lastEnd = juce::jmax (lastEnd, gap.startFrame + gap.frames);
            }

            sessionWarnings.add ("The take restarted inside the first "
                                 + juce::String (startGapWindowSeconds, 1) + " s: "
                                 + juce::String ((double) startGaps / 48000.0, 3)
                                 + " s missing (gap "
                                 + juce::String ((double) juce::jmax ((juce::int64) 0, firstFrame) / 48000.0, 3)
                                 + "-" + juce::String ((double) juce::jmax ((juce::int64) 0, lastEnd) / 48000.0, 3)
                                 + " s)"
                                 + (intact ? juce::String ("; the channel files are complete and equal-length.")
                                           : juce::String (".")));
        }

        // The journal closes first, so `record.json` never lags behind it; the
        // `stop` event is appended BEFORE the document is built so
        // `journal.lastSeq`/`lastFlushAt` describe the finished journal.
        {
            auto* stop = new juce::DynamicObject();
            stop->setProperty ("kind", "stop");
            stop->setProperty ("status", status);
            appendJournal (juce::var (stop));
        }

        if (journal != nullptr)
        {
            journal->flush();
            journal.reset();
        }

        const auto document = buildDocument (status, degradedReason, true, synchronousHashes);

        juce::String error;

        if (! writeJsonAtomically (plan.getRecordFile(), document, error))
        {
            lastError = error;
            return false;
        }

        if (! synchronousHashes)
        {
            if (auto* object = document.getDynamicObject())
            {
                const auto filesVar = object->getProperty ("files");

                if (auto* files = filesVar.getArray(); files != nullptr && ! files->isEmpty())
                {
                    const auto recordFile = plan.getRecordFile();
                    const auto copiedPlan = plan;
                    std::thread ([recordFile, copiedPlan] { runHashPass (recordFile, copiedPlan); }).detach();
                }
            }
        }

        return true;
    }

    juce::var ConcertRecorder::readRecordJson() const
    {
        return readJsonObject (plan.getRecordFile());
    }

    juce::int64 ConcertRecorder::getTotalBytes() const noexcept
    {
        juce::int64 total = 0;

        for (auto& state : channels)
            for (auto& segment : state.segments)
                if (segment.measured)
                    total += segment.bytes;

        return total;
    }
}
