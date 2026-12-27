// raw-radio-studio — deterministic ID3v2.3 tag writer/reader (see header).

#include "Id3Tags.h"

#include <algorithm>
#include <cstring>

namespace rrs::id3
{
    namespace
    {
        void appendBytes (std::vector<std::uint8_t>& out, const char* text,
                          std::size_t length)
        {
            for (std::size_t i = 0; i < length; ++i)
                out.push_back ((std::uint8_t) (unsigned char) text[i]);
        }

        void appendSynchsafe (std::vector<std::uint8_t>& out, std::uint32_t value)
        {
            out.push_back ((std::uint8_t) ((value >> 21) & 0x7F));
            out.push_back ((std::uint8_t) ((value >> 14) & 0x7F));
            out.push_back ((std::uint8_t) ((value >> 7) & 0x7F));
            out.push_back ((std::uint8_t) (value & 0x7F));
        }

        std::uint32_t readSynchsafe (const std::uint8_t* data)
        {
            return ((std::uint32_t) (data[0] & 0x7F) << 21)
                   | ((std::uint32_t) (data[1] & 0x7F) << 14)
                   | ((std::uint32_t) (data[2] & 0x7F) << 7)
                   | (std::uint32_t) (data[3] & 0x7F);
        }

        /** ID3v2.3 frame SIZE is a plain 32-bit big-endian integer (only the
            tag header's size field at offset 6 is synchsafe; synchsafe frame
            sizes arrived in ID3v2.4). */
        void appendUint32BE (std::vector<std::uint8_t>& out, std::uint32_t value)
        {
            out.push_back ((std::uint8_t) ((value >> 24) & 0xFF));
            out.push_back ((std::uint8_t) ((value >> 16) & 0xFF));
            out.push_back ((std::uint8_t) ((value >> 8) & 0xFF));
            out.push_back ((std::uint8_t) (value & 0xFF));
        }

        std::uint32_t readUint32BE (const std::uint8_t* data)
        {
            return ((std::uint32_t) data[0] << 24)
                   | ((std::uint32_t) data[1] << 16)
                   | ((std::uint32_t) data[2] << 8)
                   | (std::uint32_t) data[3];
        }

        /** True when every code point of `text` fits in Latin-1 (<= 0xFF). */
        bool isLatin1 (const juce::String& text)
        {
            for (auto character : text)
                if (((juce::juce_wchar) character) > 0xFF)
                    return false;

            return true;
        }

        void appendUtf16Le (std::vector<std::uint8_t>& out, juce::juce_wchar code)
        {
            if (code <= 0xFFFF)
            {
                out.push_back ((std::uint8_t) (code & 0xFF));
                out.push_back ((std::uint8_t) ((code >> 8) & 0xFF));
                return;
            }

            const auto v = (std::uint32_t) code - 0x10000u;
            const auto high = (std::uint16_t) (0xD800u + (v >> 10));
            const auto low = (std::uint16_t) (0xDC00u + (v & 0x3FFu));
            out.push_back ((std::uint8_t) (high & 0xFF));
            out.push_back ((std::uint8_t) ((high >> 8) & 0xFF));
            out.push_back ((std::uint8_t) (low & 0xFF));
            out.push_back ((std::uint8_t) ((low >> 8) & 0xFF));
        }

        /** Encodes a text payload: encoding byte + (BOM +) bytes. Prefers
            Latin-1 (encoding 0), falls back to UTF-16LE with BOM (encoding 1). */
        void appendTextPayload (std::vector<std::uint8_t>& frame, const juce::String& text)
        {
            if (isLatin1 (text))
            {
                frame.push_back (0);
                for (auto character : text)
                    frame.push_back ((std::uint8_t) ((juce::juce_wchar) character & 0xFF));

                return;
            }

            frame.push_back (1);
            frame.push_back (0xFF);
            frame.push_back (0xFE);

            for (auto character : text)
                appendUtf16Le (frame, (juce::juce_wchar) character);
        }

        /** COMM payload: encoding + language "eng" + empty short description +
            text. The description terminator follows the encoding (00 or 00 00)
            and the description carries a BOM for UTF-16 (as does the text). */
        void appendCommentPayload (std::vector<std::uint8_t>& frame, const juce::String& text)
        {
            if (isLatin1 (text))
            {
                frame.push_back (0);
                appendBytes (frame, "eng", 3);
                frame.push_back (0);   // empty description terminator
                for (auto character : text)
                    frame.push_back ((std::uint8_t) ((juce::juce_wchar) character & 0xFF));

                return;
            }

            frame.push_back (1);
            appendBytes (frame, "eng", 3);
            // Empty description: BOM + terminator.
            frame.push_back (0xFF);
            frame.push_back (0xFE);
            frame.push_back (0x00);
            frame.push_back (0x00);
            // Text: BOM + UTF-16LE.
            frame.push_back (0xFF);
            frame.push_back (0xFE);

            for (auto character : text)
                appendUtf16Le (frame, (juce::juce_wchar) character);
        }

        bool appendFrame (std::vector<std::uint8_t>& out, const char* id,
                          const std::vector<std::uint8_t>& payload)
        {
            if ((int) payload.size() > 0x0FFFFFFF)
                return false;

            appendBytes (out, id, 4);
            appendUint32BE (out, (std::uint32_t) payload.size());
            out.push_back (0);   // flags
            out.push_back (0);
            out.insert (out.end(), payload.begin(), payload.end());
            return true;
        }

        bool appendTextFrame (std::vector<std::uint8_t>& out, const char* id,
                              const juce::String& text)
        {
            if (text.isEmpty())
                return true;

            std::vector<std::uint8_t> payload;
            appendTextPayload (payload, text);
            return appendFrame (out, id, payload);
        }

        bool validateField (const juce::String& value, const char* name, juce::String& error)
        {
            if (value.length() > maxFieldLength)
            {
                error = juce::String (name) + " is longer than "
                        + juce::String (maxFieldLength) + " characters.";
                return false;
            }

            for (auto character : value)
            {
                const auto code = (juce::juce_wchar) character;

                if (code < 0x20 || code == 0x7F)
                {
                    error = juce::String (name) + " contains a control character.";
                    return false;
                }
            }

            return true;
        }

        bool decodeTextBytes (const std::uint8_t* data, int length, std::uint8_t encoding,
                              juce::String& out)
        {
            if (length < 0)
                return false;

            out.clear();

            if (encoding == 1 || encoding == 2)
            {
                const bool littleEndian = encoding == 1;
                int start = 0;

                if (length >= 2)
                {
                    if (data[0] == 0xFF && data[1] == 0xFE)
                    {
                        start = 2;
                    }
                    else if (data[0] == 0xFE && data[1] == 0xFF)
                    {
                        // UTF-16BE (rare here): handled by the byte order below.
                        start = 2;
                    }
                }

                const bool bigEndian = (length >= 2 && data[0] == 0xFE && data[1] == 0xFF);
                const int end = length;

                for (int i = start; i + 1 < end; i += 2)
                {
                    std::uint32_t unit = (littleEndian && ! bigEndian)
                                             ? (std::uint32_t) data[i]
                                                   | ((std::uint32_t) data[i + 1] << 8)
                                             : ((std::uint32_t) data[i] << 8)
                                                   | (std::uint32_t) data[i + 1];
                    if (unit == 0)
                        break;

                    if (unit >= 0xD800 && unit <= 0xDBFF && i + 3 < end)
                    {
                        const std::uint32_t next =
                            (littleEndian && ! bigEndian)
                                ? (std::uint32_t) data[i + 2]
                                      | ((std::uint32_t) data[i + 3] << 8)
                                : ((std::uint32_t) data[i + 2] << 8)
                                      | (std::uint32_t) data[i + 3];

                        if (next >= 0xDC00 && next <= 0xDFFF)
                        {
                            unit = 0x10000 + ((unit - 0xD800) << 10) + (next - 0xDC00);
                            i += 2;
                        }
                    }

                    out += juce::String::charToString ((juce::juce_wchar) unit);
                }

                return true;
            }

            // ISO-8859-1 / Latin-1 (encoding 0).
            for (int i = 0; i < length; ++i)
            {
                if (data[i] == 0)
                    break;

                out += juce::String::charToString ((juce::juce_wchar) data[i]);
            }

            return true;
        }

        bool readFrameId (const std::uint8_t* data, char* id)
        {
            for (int i = 0; i < 4; ++i)
            {
                const auto c = data[i];

                if (! ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')))
                    return false;

                id[i] = (char) c;
            }

            id[4] = 0;
            return true;
        }
    }

    bool validate (const Id3Tags& tags, juce::String& error)
    {
        error.clear();

        if (! validateField (tags.title, "Title", error)
            || ! validateField (tags.artist, "Artist", error)
            || ! validateField (tags.albumArtist, "Album artist", error)
            || ! validateField (tags.album, "Album", error)
            || ! validateField (tags.genre, "Genre", error)
            || ! validateField (tags.year, "Year", error)
            || ! validateField (tags.comment, "Comment", error))
            return false;

        if (tags.year.isNotEmpty())
        {
            if (tags.year.length() != 4 || ! tags.year.containsOnly ("0123456789"))
            {
                error = "Year must be 4 digits.";
                return false;
            }
        }

        if (tags.track < 0 || tags.trackTotal < 0)
        {
            error = "Track number and total must not be negative.";
            return false;
        }

        if (tags.track == 0 && tags.trackTotal > 0)
        {
            error = "Track total needs a track number.";
            return false;
        }

        if (tags.track > 0 && tags.trackTotal > 0 && tags.track > tags.trackTotal)
        {
            error = "Track number cannot exceed the track total.";
            return false;
        }

        return true;
    }

    bool buildId3v23 (const Id3Tags& tags, std::vector<std::uint8_t>& out,
                      juce::String& error)
    {
        out.clear();

        if (! validate (tags, error))
            return false;

        std::vector<std::uint8_t> frames;

        if (! appendTextFrame (frames, "TIT2", tags.title)
            || ! appendTextFrame (frames, "TPE1", tags.artist)
            || ! appendTextFrame (frames, "TPE2", tags.albumArtist)
            || ! appendTextFrame (frames, "TALB", tags.album))
            return false;

        if (tags.track > 0)
        {
            auto trackText = juce::String (tags.track);

            if (tags.trackTotal > 0)
                trackText << "/" << tags.trackTotal;

            if (! appendTextFrame (frames, "TRCK", trackText))
                return false;
        }

        if (! appendTextFrame (frames, "TYER", tags.year)
            || ! appendTextFrame (frames, "TCON", tags.genre))
            return false;

        if (tags.comment.isNotEmpty())
        {
            std::vector<std::uint8_t> payload;
            appendCommentPayload (payload, tags.comment);

            if (! appendFrame (frames, "COMM", payload))
                return false;
        }

        if (frames.empty())
            return true;   // nothing to tag: empty buffer

        if (frames.size() > 0x0FFFFFFF)
        {
            error = "The ID3 tag is too large.";
            return false;
        }

        out.reserve (10 + frames.size());
        appendBytes (out, "ID3", 3);
        out.push_back (3);   // ID3v2.3
        out.push_back (0);   // revision
        out.push_back (0);   // flags (no unsynchronisation, no extended header, no footer)
        appendSynchsafe (out, (std::uint32_t) frames.size());
        out.insert (out.end(), frames.begin(), frames.end());
        return true;
    }

    std::vector<std::uint8_t> buildId3v23 (const Id3Tags& tags)
    {
        std::vector<std::uint8_t> out;
        juce::String ignored;
        buildId3v23 (tags, out, ignored);
        return out;
    }

    ParsedTag parseId3v23 (const std::uint8_t* data, std::size_t size)
    {
        ParsedTag result;

        if (data == nullptr || size < 10 || data[0] != 'I' || data[1] != 'D' || data[2] != '3')
            return result;

        if (data[3] != 3)
        {
            result.present = true;
            result.error = "Not an ID3v2.3 tag.";
            return result;
        }

        result.present = true;
        const auto tagSize = readSynchsafe (data + 6);

        if ((std::size_t) tagSize + 10 > size)
        {
            result.error = "Truncated ID3 tag.";
            return result;
        }

        result.totalBytes = 10 + (int) tagSize;

        std::size_t position = 10;
        const std::size_t end = 10 + (std::size_t) tagSize;

        while (position + 10 <= end)
        {
            const auto* frame = data + position;
            char id[5];

            if (! readFrameId (frame, id))
            {
                result.error = "Invalid ID3 frame identifier.";
                break;
            }

            const auto frameSize = readUint32BE (frame + 4);

            if (position + 10 + (std::size_t) frameSize > end)
            {
                result.error = "Truncated ID3 frame.";
                break;
            }

            const std::uint8_t* payload = frame + 10;
            const auto payloadSize = (int) frameSize;
            const auto idString = juce::String (id);
            juce::String text;

            if (payloadSize <= 0)
            {
                position += 10 + frameSize;
                continue;
            }

            if (idString == "COMM")
            {
                const auto encoding = payload[0];
                int cursor = 1;

                if (payloadSize < 4)
                {
                    result.error = "Malformed COMM frame.";
                    position += 10 + frameSize;
                    continue;
                }

                cursor += 3;   // language

                // Skip the short description (terminated by 0 or 00 00).
                if (encoding == 0 || encoding == 3)
                {
                    while (cursor < payloadSize && payload[cursor] != 0)
                        ++cursor;

                    ++cursor;
                }
                else
                {
                    if (cursor + 1 < payloadSize && payload[cursor] == 0xFF
                        && payload[cursor + 1] == 0xFE)
                        cursor += 2;

                    while (cursor + 1 < payloadSize
                           && ! (payload[cursor] == 0 && payload[cursor + 1] == 0))
                        cursor += 2;

                    cursor += 2;
                }

                if (cursor <= payloadSize)
                    decodeTextBytes (payload + cursor, payloadSize - cursor, encoding, text);

                result.tags.comment = text;
            }
            else if (payloadSize >= 1)
            {
                const auto encoding = payload[0];
                decodeTextBytes (payload + 1, payloadSize - 1, encoding, text);

                if (idString == "TIT2") result.tags.title = text;
                else if (idString == "TPE1") result.tags.artist = text;
                else if (idString == "TPE2") result.tags.albumArtist = text;
                else if (idString == "TALB") result.tags.album = text;
                else if (idString == "TYER") result.tags.year = text;
                else if (idString == "TCON") result.tags.genre = text;
                else if (idString == "TRCK")
                {
                    const auto slash = text.indexOfChar ('/');

                    if (slash >= 0)
                    {
                        result.tags.track = text.substring (0, slash).getIntValue();
                        result.tags.trackTotal = text.substring (slash + 1).getIntValue();
                    }
                    else
                    {
                        result.tags.track = text.getIntValue();
                    }
                }
            }

            position += 10 + frameSize;
        }

        return result;
    }

    bool sameTags (const Id3Tags& a, const Id3Tags& b) noexcept
    {
        return a.title == b.title && a.artist == b.artist
               && a.albumArtist == b.albumArtist && a.album == b.album
               && a.genre == b.genre && a.year == b.year && a.comment == b.comment
               && a.track == b.track && a.trackTotal == b.trackTotal;
    }
}
