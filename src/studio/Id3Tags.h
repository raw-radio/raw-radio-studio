// raw-radio-studio — deterministic ID3v2.3 tag writer/reader (MP3 export).
//
// Pure module (JUCE core + the standard library only, no engine, no I/O, no
// LAME): builds the ID3v2.3 header prepended to an exported MP3 and parses it
// back for verification/tests.
//
// Contract:
//   * allowlist of frames, in a FIXED order: TIT2 (title), TPE1 (artist),
//     TPE2 (album artist), TALB (album), TRCK (track), TYER (year),
//     TCON (genre), COMM (comment);
//   * text values representable in Latin-1 are written with encoding 0
//     (ISO-8859-1); anything else with encoding 1 (UTF-16LE + BOM);
//   * ID3v2.3 sizes: the TAG header size is synchsafe (7-bit bytes), while
//     every FRAME size is a plain 32-bit big-endian integer (synchsafe frame
//     sizes are ID3v2.4 only — a synchsafe frame size breaks any payload >=
//     128 bytes for spec-compliant readers); no padding, no TSSE, no
//     timestamps — the output depends ONLY on the input fields;
//   * validation: empty fields are skipped, control characters are refused,
//     each field is capped at 255 characters, the year is 4 ASCII digits and
//     a track number may not exceed the track total;
//   * all-empty tags produce an EMPTY buffer (no tag prepended).

#pragma once

#include <juce_core/juce_core.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace rrs::id3
{
    /** The ID3v2.3 tag fields this studio writes (and parses back). */
    struct Id3Tags
    {
        juce::String title;        // TIT2
        juce::String artist;       // TPE1
        juce::String albumArtist;  // TPE2
        juce::String album;        // TALB
        juce::String genre;        // TCON
        juce::String year;         // TYER (exactly 4 ASCII digits)
        juce::String comment;      // COMM
        int track = 0;             // TRCK numerator (0 = not written)
        int trackTotal = 0;        // TRCK denominator (0 = not written)

        bool isEmpty() const noexcept
        {
            return title.isEmpty() && artist.isEmpty() && albumArtist.isEmpty()
                   && album.isEmpty() && genre.isEmpty() && year.isEmpty()
                   && comment.isEmpty() && track <= 0;
        }
    };

    /** Max characters kept in one field (validated, never silently truncated). */
    inline constexpr int maxFieldLength = 255;

    /** Validates every field. Returns false + a short English reason. Empty
        fields are valid (they are skipped). No control characters, length <=
        255, year must be 4 digits when present, track >= 1 when present and
        track <= total when both are given. */
    bool validate (const Id3Tags& tags, juce::String& error);

    /** Builds the ID3v2.3 tag bytes (header + frames, no padding). Returns an
        empty vector when `tags` has no writable fields. On a validation error
        returns false + `error` and leaves `out` empty. */
    bool buildId3v23 (const Id3Tags& tags, std::vector<std::uint8_t>& out,
                      juce::String& error);

    /** Convenience wrapper: empty buffer on invalid input. */
    std::vector<std::uint8_t> buildId3v23 (const Id3Tags& tags);

    struct ParsedTag
    {
        bool present = false;
        Id3Tags tags;
        int totalBytes = 0;
        juce::String error;
    };

    /** Parses an ID3v2.3 tag at the start of `data` (size bytes). `present`
        false when the buffer does not start with an ID3v2.3 header. A malformed
        tag sets `error` (and `present` true with whatever was readable). */
    ParsedTag parseId3v23 (const std::uint8_t* data, std::size_t size);

    /** True when `tags` equals `other` on every field. */
    bool sameTags (const Id3Tags& a, const Id3Tags& b) noexcept;
}
