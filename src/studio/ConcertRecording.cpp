// raw-radio-studio — concert-master compatible recording session (Epic 9, R2-A1).
// See ConcertRecording.h for the contract and the on-disk layout.

#include "studio/ConcertRecording.h"

#include <juce_cryptography/juce_cryptography.h>

#include <algorithm>
#include <cstring>
#include <ctime>
#include <limits>
#include <thread>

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

            juce::String error;
            writeJsonAtomically (recordFile, document, error);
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

        juce::StringArray seenRoles;

        for (int i = 0; i < request.roles.size(); ++i)
        {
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
            channel.hardwareInput = i + 1;
            channel.name = i < request.names.size() && request.names[i].trim().isNotEmpty()
                               ? request.names[i].trim()
                               : role;

            plan.channels.push_back (channel);
        }

        plan.root = request.parentDirectory.getChildFile (slug);
        plan.slug = slug;
        plan.concert = concert;
        plan.language = request.language == "en" ? "en" : "ru";
        plan.sampleRate = 48000;
        plan.bitDepth = 24;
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
        headerWritten = false;
        xrunCount = 0;
        droppedFrames = 0;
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

    void ConcertRecorder::noteTakeFile (int channelIndex, const juce::File& file)
    {
        if (! active || finalized)
            return;

        for (size_t i = 0; i < channels.size(); ++i)
            if (plan.getChannels()[i].index == channelIndex)
                channels[i].takeFile = file;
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
            auto* entry = new juce::DynamicObject();
            entry->setProperty ("i", plan.getChannels()[i].index);
            entry->setProperty ("frames", channels[i].frames);
            entry->setProperty ("writtenBytes", channels[i].bytes);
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
            entry->setProperty ("dataOffset", channels[i].dataOffset);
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
        bool anyMeasured = false;
        juce::int64 minFrames = std::numeric_limits<juce::int64>::max();

        for (auto& state : channels)
        {
            if (state.takeFile == juce::File() || ! state.takeFile.existsAsFile())
                continue;

            const auto info = readWavInfo (state.takeFile);

            if (! info.valid)
                continue;

            state.frames = info.frames;
            state.dataOffset = info.dataOffset;
            state.bytes = info.dataBytes;
            state.measured = true;
            anyMeasured = true;
            minFrames = juce::jmin (minFrames, info.frames);
        }

        if (! anyMeasured)
            return;

        lastMinFrames = minFrames;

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
        // payload on disk. Writer buffering (< 1 s) never fires.
        if (takeStartMs > 0)
        {
            const double rate = (double) plan.getSampleRate();
            const juce::int64 expected = (juce::int64) ((double) (now - takeStartMs) * rate / 1000.0);
            const juce::int64 deficit = expected - minFrames;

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
            for (size_t i = 0; i < channels.size(); ++i)
            {
                const auto& state = channels[i];

                if (! state.measured)
                    continue;

                const auto& channel = plan.getChannels()[i];
                auto* entry = new juce::DynamicObject();
                entry->setProperty ("channelIndex", channel.index);
                entry->setProperty ("path", ConcertSessionPlan::relativeFilePath (channel.index, channel.role));
                entry->setProperty ("format", state.rf64 ? "rf64" : "wav");
                entry->setProperty ("dataOffset", state.dataOffset);
                entry->setProperty ("frames", state.frames);
                entry->setProperty ("bytes", state.bytes);

                if (withHashes)
                {
                    const auto digest = sha256OfFile (state.takeFile);

                    if (digest.isNotEmpty())
                        entry->setProperty ("sha256", digest);
                }

                fileList.add (juce::var (entry));
                payloadBytes += state.bytes;
                minFrames = juce::jmin (minFrames, state.frames);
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
        repair->setProperty ("required", status != "completed" && status != "recording");
        repair->setProperty ("reason", degradedReason.isNotEmpty() ? juce::var (degradedReason)
                                                                   : juce::var());
        document->setProperty ("repair", juce::var (repair));

        auto* summary = new juce::DynamicObject();

        if (finalised)
        {
            const auto startedMs = takeStartMs > 0 ? takeStartMs : startedAtMs;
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
            summary->setProperty ("startedAt", juce::var (isoUtc (startedAtMs)));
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

    juce::String ConcertRecorder::statusForFinalize (juce::String& degradedReason) const
    {
        degradedReason.clear();

        bool anyMissing = false;
        juce::int64 minFrames = std::numeric_limits<juce::int64>::max();
        juce::int64 maxFrames = 0;

        for (auto& state : channels)
        {
            if (! state.measured)
            {
                anyMissing = true;
                continue;
            }

            minFrames = juce::jmin (minFrames, state.frames);
            maxFrames = juce::jmax (maxFrames, state.frames);
        }

        if (maxFrames == 0)
        {
            degradedReason = "channel-error";
            return "failed";
        }

        if (anyMissing || minFrames != maxFrames)
        {
            degradedReason = "channel-error";
            return "degraded";
        }

        return "completed";
    }

    bool ConcertRecorder::finalize (const bool synchronousHashes)
    {
        if (! active)
            return false;

        active = false;

        // A last measurement so `files[]` reflects what is on disk (the writer
        // has closed the files by the time the caller finalizes).
        for (auto& state : channels)
        {
            if (state.takeFile == juce::File() || ! state.takeFile.existsAsFile())
                continue;

            const auto info = readWavInfo (state.takeFile);

            if (! info.valid)
                continue;

            state.frames = info.frames;
            state.dataOffset = info.dataOffset;
            state.bytes = info.dataBytes;
            state.rf64 = info.rf64;
            state.measured = true;
        }

        juce::String degradedReason;
        const auto status = statusForFinalize (degradedReason);
        finishedAtMs = nowMs();
        finalized = true;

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
            if (state.measured)
                total += state.bytes;

        return total;
    }
}
