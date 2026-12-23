// raw-radio-studio — minimal, dependency-free Unicode NFC normalisation
// (FR-MST-3: file names and the render report's region label are NFC).
//
// The studio only needs NFC for names people actually type into a markup
// region: Cyrillic (Й/Ё and the accented Cyrillic block), Latin with diacritics
// (Latin-1 Supplement + Latin Extended-A) and Hangul syllables. That is exactly
// what this header covers — canonical decomposition + canonical composition
// with the standard blocking rule and combining-class ordering.
//
//   * Already-NFC text is returned unchanged.
//   * Anything outside the supported tables (CJK, emoji, unknown combining
//     marks, ...) is copied through verbatim: an unsupported code point is
//     never dropped, replaced or reordered.
//   * Invalid UTF-8 makes `normalize` return its input untouched (no lossy
//     round-trip).
//
// Header-only (no CMake target change) and uses only `juce_core` + the standard
// library. Canonical COMBINING class values follow UnicodeData (verified against
// Python `unicodedata` 13.0) for U+0300..U+036F and the supported combining
// blocks (U+0483..U+0487, U+1AB0.., U+1DC0.., U+20D0.., U+FE20..); a combining
// mark outside those blocks is treated as class 0 (starter) by the ordering pass
// and is never dropped or altered.

#pragma once

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace rrs::nfc
{
    namespace detail
    {
        struct Decomposition
        {
            std::uint32_t composite;
            std::uint32_t base;
            std::uint32_t mark;
        };

        // Canonical decompositions of precomposed characters whose base is a
        // plain (non-composite) character. Hangul is handled algorithmically.
        inline constexpr Decomposition decompositions[] =
        {
            // --- Latin-1 Supplement (U+00C0..U+00FF; the un-decomposable ones
            //     such as Æ, Ð, Ø, Þ, ß are deliberately absent) -------------
            { 0x00C0, 0x0041, 0x0300 }, { 0x00C1, 0x0041, 0x0301 },
            { 0x00C2, 0x0041, 0x0302 }, { 0x00C3, 0x0041, 0x0303 },
            { 0x00C4, 0x0041, 0x0308 }, { 0x00C5, 0x0041, 0x030A },
            { 0x00C7, 0x0043, 0x0327 },
            { 0x00C8, 0x0045, 0x0300 }, { 0x00C9, 0x0045, 0x0301 },
            { 0x00CA, 0x0045, 0x0302 }, { 0x00CB, 0x0045, 0x0308 },
            { 0x00CC, 0x0049, 0x0300 }, { 0x00CD, 0x0049, 0x0301 },
            { 0x00CE, 0x0049, 0x0302 }, { 0x00CF, 0x0049, 0x0308 },
            { 0x00D1, 0x004E, 0x0303 },
            { 0x00D2, 0x004F, 0x0300 }, { 0x00D3, 0x004F, 0x0301 },
            { 0x00D4, 0x004F, 0x0302 }, { 0x00D5, 0x004F, 0x0303 },
            { 0x00D6, 0x004F, 0x0308 },
            { 0x00D9, 0x0055, 0x0300 }, { 0x00DA, 0x0055, 0x0301 },
            { 0x00DB, 0x0055, 0x0302 }, { 0x00DC, 0x0055, 0x0308 },
            { 0x00DD, 0x0059, 0x0301 },
            { 0x00E0, 0x0061, 0x0300 }, { 0x00E1, 0x0061, 0x0301 },
            { 0x00E2, 0x0061, 0x0302 }, { 0x00E3, 0x0061, 0x0303 },
            { 0x00E4, 0x0061, 0x0308 }, { 0x00E5, 0x0061, 0x030A },
            { 0x00E7, 0x0063, 0x0327 },
            { 0x00E8, 0x0065, 0x0300 }, { 0x00E9, 0x0065, 0x0301 },
            { 0x00EA, 0x0065, 0x0302 }, { 0x00EB, 0x0065, 0x0308 },
            { 0x00EC, 0x0069, 0x0300 }, { 0x00ED, 0x0069, 0x0301 },
            { 0x00EE, 0x0069, 0x0302 }, { 0x00EF, 0x0069, 0x0308 },
            { 0x00F1, 0x006E, 0x0303 },
            { 0x00F2, 0x006F, 0x0300 }, { 0x00F3, 0x006F, 0x0301 },
            { 0x00F4, 0x006F, 0x0302 }, { 0x00F5, 0x006F, 0x0303 },
            { 0x00F6, 0x006F, 0x0308 },
            { 0x00F9, 0x0075, 0x0300 }, { 0x00FA, 0x0075, 0x0301 },
            { 0x00FB, 0x0075, 0x0302 }, { 0x00FC, 0x0075, 0x0308 },
            { 0x00FD, 0x0079, 0x0301 }, { 0x00FF, 0x0079, 0x0308 },

            // --- Latin Extended-A (U+0100..U+017F; non-decomposable letters
            //     such as Đ/Ł/Œ are absent) ----------------------------------
            { 0x0100, 0x0041, 0x0304 }, { 0x0101, 0x0061, 0x0304 },
            { 0x0102, 0x0041, 0x0306 }, { 0x0103, 0x0061, 0x0306 },
            { 0x0104, 0x0041, 0x0328 }, { 0x0105, 0x0061, 0x0328 },
            { 0x0106, 0x0043, 0x0301 }, { 0x0107, 0x0063, 0x0301 },
            { 0x0108, 0x0043, 0x0302 }, { 0x0109, 0x0063, 0x0302 },
            { 0x010A, 0x0043, 0x0307 }, { 0x010B, 0x0063, 0x0307 },
            { 0x010C, 0x0043, 0x030C }, { 0x010D, 0x0063, 0x030C },
            { 0x010E, 0x0044, 0x030C }, { 0x010F, 0x0064, 0x030C },
            { 0x0112, 0x0045, 0x0304 }, { 0x0113, 0x0065, 0x0304 },
            { 0x0114, 0x0045, 0x0306 }, { 0x0115, 0x0065, 0x0306 },
            { 0x0116, 0x0045, 0x0307 }, { 0x0117, 0x0065, 0x0307 },
            { 0x0118, 0x0045, 0x0328 }, { 0x0119, 0x0065, 0x0328 },
            { 0x011A, 0x0045, 0x030C }, { 0x011B, 0x0065, 0x030C },
            { 0x011C, 0x0047, 0x0302 }, { 0x011D, 0x0067, 0x0302 },
            { 0x011E, 0x0047, 0x0306 }, { 0x011F, 0x0067, 0x0306 },
            { 0x0120, 0x0047, 0x0307 }, { 0x0121, 0x0067, 0x0307 },
            { 0x0122, 0x0047, 0x0327 }, { 0x0123, 0x0067, 0x0327 },
            { 0x0124, 0x0048, 0x0302 }, { 0x0125, 0x0068, 0x0302 },
            { 0x0128, 0x0049, 0x0303 }, { 0x0129, 0x0069, 0x0303 },
            { 0x012A, 0x0049, 0x0304 }, { 0x012B, 0x0069, 0x0304 },
            { 0x012C, 0x0049, 0x0306 }, { 0x012D, 0x0069, 0x0306 },
            { 0x012E, 0x0049, 0x0328 }, { 0x012F, 0x0069, 0x0328 },
            { 0x0130, 0x0049, 0x0307 },
            { 0x0134, 0x004A, 0x0302 }, { 0x0135, 0x006A, 0x0302 },
            { 0x0136, 0x004B, 0x0327 }, { 0x0137, 0x006B, 0x0327 },
            { 0x0139, 0x004C, 0x0301 }, { 0x013A, 0x006C, 0x0301 },
            { 0x013B, 0x004C, 0x0327 }, { 0x013C, 0x006C, 0x0327 },
            { 0x013D, 0x004C, 0x030C }, { 0x013E, 0x006C, 0x030C },
            { 0x0143, 0x004E, 0x0301 }, { 0x0144, 0x006E, 0x0301 },
            { 0x0145, 0x004E, 0x0327 }, { 0x0146, 0x006E, 0x0327 },
            { 0x0147, 0x004E, 0x030C }, { 0x0148, 0x006E, 0x030C },
            { 0x014C, 0x004F, 0x0304 }, { 0x014D, 0x006F, 0x0304 },
            { 0x014E, 0x004F, 0x0306 }, { 0x014F, 0x006F, 0x0306 },
            { 0x0150, 0x004F, 0x030B }, { 0x0151, 0x006F, 0x030B },
            { 0x0154, 0x0052, 0x0301 }, { 0x0155, 0x0072, 0x0301 },
            { 0x0156, 0x0052, 0x0327 }, { 0x0157, 0x0072, 0x0327 },
            { 0x0158, 0x0052, 0x030C }, { 0x0159, 0x0072, 0x030C },
            { 0x015A, 0x0053, 0x0301 }, { 0x015B, 0x0073, 0x0301 },
            { 0x015C, 0x0053, 0x0302 }, { 0x015D, 0x0073, 0x0302 },
            { 0x015E, 0x0053, 0x0327 }, { 0x015F, 0x0073, 0x0327 },
            { 0x0160, 0x0053, 0x030C }, { 0x0161, 0x0073, 0x030C },
            { 0x0162, 0x0054, 0x0327 }, { 0x0163, 0x0074, 0x0327 },
            { 0x0164, 0x0054, 0x030C }, { 0x0165, 0x0074, 0x030C },
            { 0x0168, 0x0055, 0x0303 }, { 0x0169, 0x0075, 0x0303 },
            { 0x016A, 0x0055, 0x0304 }, { 0x016B, 0x0075, 0x0304 },
            { 0x016C, 0x0055, 0x0306 }, { 0x016D, 0x0075, 0x0306 },
            { 0x016E, 0x0055, 0x030A }, { 0x016F, 0x0075, 0x030A },
            { 0x0170, 0x0055, 0x030B }, { 0x0171, 0x0075, 0x030B },
            { 0x0172, 0x0055, 0x0328 }, { 0x0173, 0x0075, 0x0328 },
            { 0x0174, 0x0057, 0x0302 }, { 0x0175, 0x0077, 0x0302 },
            { 0x0176, 0x0059, 0x0302 }, { 0x0177, 0x0079, 0x0302 },
            { 0x0178, 0x0059, 0x0308 },
            { 0x0179, 0x005A, 0x0301 }, { 0x017A, 0x007A, 0x0301 },
            { 0x017B, 0x005A, 0x0307 }, { 0x017C, 0x007A, 0x0307 },
            { 0x017D, 0x005A, 0x030C }, { 0x017E, 0x007A, 0x030C },

            // --- Cyrillic basics + Supplement (Й/Ё and the accented letters) --
            { 0x0400, 0x0415, 0x0300 }, { 0x0450, 0x0435, 0x0300 },
            { 0x0401, 0x0415, 0x0308 }, { 0x0451, 0x0435, 0x0308 },
            { 0x0403, 0x0413, 0x0301 }, { 0x0453, 0x0433, 0x0301 },
            { 0x040C, 0x041A, 0x0301 }, { 0x045C, 0x043A, 0x0301 },
            { 0x040D, 0x0418, 0x0300 }, { 0x045D, 0x0438, 0x0300 },
            { 0x0407, 0x0406, 0x0308 }, { 0x0457, 0x0456, 0x0308 },
            { 0x0419, 0x0418, 0x0306 }, { 0x0439, 0x0438, 0x0306 },
            { 0x040E, 0x0423, 0x0306 }, { 0x045E, 0x0443, 0x0306 },
            { 0x0476, 0x0474, 0x030F }, { 0x0477, 0x0475, 0x030F },
            { 0x04C1, 0x0416, 0x0306 }, { 0x04C2, 0x0436, 0x0306 },
            { 0x04D0, 0x0410, 0x0306 }, { 0x04D1, 0x0430, 0x0306 },
            { 0x04D2, 0x0410, 0x0308 }, { 0x04D3, 0x0430, 0x0308 },
            { 0x04D6, 0x0415, 0x0306 }, { 0x04D7, 0x0435, 0x0306 },
            { 0x04DA, 0x04D8, 0x0308 }, { 0x04DB, 0x04D9, 0x0308 },
            { 0x04DC, 0x0416, 0x0308 }, { 0x04DD, 0x0436, 0x0308 },
            { 0x04DE, 0x0417, 0x0308 }, { 0x04DF, 0x0437, 0x0308 },
            { 0x04E2, 0x0418, 0x0304 }, { 0x04E3, 0x0438, 0x0304 },
            { 0x04E4, 0x0418, 0x0308 }, { 0x04E5, 0x0438, 0x0308 },
            { 0x04E6, 0x041E, 0x0308 }, { 0x04E7, 0x043E, 0x0308 },
            { 0x04EA, 0x04E8, 0x0308 }, { 0x04EB, 0x04E9, 0x0308 },
            { 0x04EC, 0x042D, 0x0308 }, { 0x04ED, 0x044D, 0x0308 },
            { 0x04EE, 0x0423, 0x0304 }, { 0x04EF, 0x0443, 0x0304 },
            { 0x04F0, 0x0423, 0x0308 }, { 0x04F1, 0x0443, 0x0308 },
            { 0x04F2, 0x0423, 0x030B }, { 0x04F3, 0x0443, 0x030B },
            { 0x04F4, 0x0427, 0x0308 }, { 0x04F5, 0x0447, 0x0308 },
            { 0x04F8, 0x042B, 0x0308 }, { 0x04F9, 0x044B, 0x0308 },
        };

        /** Canonical combining classes for the combining blocks this header
            supports (UnicodeData: U+0300..U+036F, U+0483..U+0487, U+1AB0..U+1ABD,
            U+1ABF..U+1AC0, U+1DC0..U+1DFF, U+20D0..U+20F0, U+FE20..U+FE2F).
            Code points with class 0 (starters, U+034F, U+0488/0489, U+1ABE,
            U+20DD..U+20E0, ...) and every code point outside these blocks fall
            through to 0 and are preserved verbatim. */
        struct CombiningRange
        {
            std::uint32_t first;
            std::uint32_t last;
            int combiningClass;
        };

        inline constexpr CombiningRange combiningRanges[] =
        {
            { 0x0300, 0x0314, 230 }, { 0x0315, 0x0315, 232 }, { 0x0316, 0x0319, 220 },
            { 0x031A, 0x031A, 232 }, { 0x031B, 0x031B, 216 }, { 0x031C, 0x0320, 220 },
            { 0x0321, 0x0322, 202 }, { 0x0323, 0x0326, 220 }, { 0x0327, 0x0328, 202 },
            { 0x0329, 0x0333, 220 }, { 0x0334, 0x0338, 1 },   { 0x0339, 0x033C, 220 },
            { 0x033D, 0x0344, 230 }, { 0x0345, 0x0345, 240 }, { 0x0346, 0x0346, 230 },
            { 0x0347, 0x0349, 220 }, { 0x034A, 0x034C, 230 }, { 0x034D, 0x034E, 220 },
            // U+034F COMBINING GRAPHEME JOINER is ccc 0 (omitted).
            { 0x0350, 0x0352, 230 }, { 0x0353, 0x0356, 220 }, { 0x0357, 0x0357, 230 },
            { 0x0358, 0x0358, 232 }, { 0x0359, 0x035A, 220 }, { 0x035B, 0x035B, 230 },
            { 0x035C, 0x035C, 233 }, { 0x035D, 0x035E, 234 }, { 0x035F, 0x035F, 233 },
            { 0x0360, 0x0361, 234 }, { 0x0362, 0x0362, 233 }, { 0x0363, 0x036F, 230 },
            // Cyrillic combining marks: U+0488/0489 are ccc 0 (omitted).
            { 0x0483, 0x0487, 230 },
            { 0x1AB0, 0x1AB4, 230 }, { 0x1AB5, 0x1ABA, 220 }, { 0x1ABB, 0x1ABC, 230 },
            { 0x1ABD, 0x1ABD, 220 }, { 0x1ABF, 0x1AC0, 220 },
            { 0x1DC0, 0x1DC1, 230 }, { 0x1DC2, 0x1DC2, 220 }, { 0x1DC3, 0x1DC9, 230 },
            { 0x1DCA, 0x1DCA, 220 }, { 0x1DCB, 0x1DCC, 230 }, { 0x1DCD, 0x1DCD, 234 },
            { 0x1DCE, 0x1DCE, 214 }, { 0x1DCF, 0x1DCF, 220 }, { 0x1DD0, 0x1DD0, 202 },
            { 0x1DD1, 0x1DF5, 230 }, { 0x1DF6, 0x1DF6, 232 }, { 0x1DF7, 0x1DF8, 228 },
            { 0x1DF9, 0x1DF9, 220 }, { 0x1DFB, 0x1DFB, 230 }, { 0x1DFC, 0x1DFC, 233 },
            { 0x1DFD, 0x1DFD, 220 }, { 0x1DFE, 0x1DFE, 230 }, { 0x1DFF, 0x1DFF, 220 },
            { 0x20D0, 0x20D1, 230 }, { 0x20D2, 0x20D3, 1 },   { 0x20D4, 0x20D7, 230 },
            { 0x20D8, 0x20DA, 1 },   { 0x20DB, 0x20DC, 230 }, { 0x20E1, 0x20E1, 230 },
            { 0x20E5, 0x20E6, 1 },   { 0x20E7, 0x20E7, 230 }, { 0x20E8, 0x20E8, 220 },
            { 0x20E9, 0x20E9, 230 }, { 0x20EA, 0x20EB, 1 },   { 0x20EC, 0x20EF, 220 },
            { 0x20F0, 0x20F0, 230 },
            { 0xFE20, 0xFE26, 230 }, { 0xFE27, 0xFE2D, 220 }, { 0xFE2E, 0xFE2F, 230 },
        };

        inline int combiningClass (std::uint32_t cp) noexcept
        {
            for (const auto& range : combiningRanges)
                if (cp >= range.first && cp <= range.last)
                    return range.combiningClass;

            return 0;
        }

        inline void decomposeOne (std::uint32_t cp, std::vector<std::uint32_t>& out)
        {
            // Hangul syllable decomposition (Unicode §3.12).
            if (cp >= 0xAC00 && cp <= 0xD7A3)
            {
                const std::uint32_t s = cp - 0xAC00;
                out.push_back (0x1100 + s / 588);
                out.push_back (0x1161 + (s % 588) / 28);

                if (const auto t = s % 28; t != 0)
                    out.push_back (0x11A7 + t);

                return;
            }

            for (const auto& entry : decompositions)
            {
                if (entry.composite == cp)
                {
                    out.push_back (entry.base);
                    out.push_back (entry.mark);
                    return;
                }
            }

            out.push_back (cp);
        }

        /** Canonical composition of a starter + one character, or 0 when they
            do not compose. */
        inline std::uint32_t composePair (std::uint32_t base, std::uint32_t mark) noexcept
        {
            // Hangul LV composition then LVT composition.
            if (base >= 0x1100 && base <= 0x1112 && mark >= 0x1161 && mark <= 0x1175)
                return 0xAC00 + ((base - 0x1100) * 21 + (mark - 0x1161)) * 28;

            if (base >= 0xAC00 && base <= 0xD7A3 && ((base - 0xAC00) % 28) == 0
                && mark >= 0x11A8 && mark <= 0x11C2)
                return base + (mark - 0x11A7);

            for (const auto& entry : decompositions)
                if (entry.base == base && entry.mark == mark)
                    return entry.composite;

            return 0;
        }

        /** Strict UTF-8 decode. Returns false on malformed input (the caller
            then leaves the original string untouched). */
        inline bool decodeUtf8 (const char* data, std::size_t size,
                                std::vector<std::uint32_t>& out)
        {
            out.clear();
            out.reserve (size);

            std::size_t i = 0;

            while (i < size)
            {
                const auto byte = static_cast<unsigned char> (data[i]);

                if (byte < 0x80)
                {
                    out.push_back (byte);
                    ++i;
                    continue;
                }

                int extra = 0;
                std::uint32_t cp = 0;

                if ((byte & 0xE0) == 0xC0) { extra = 1; cp = byte & 0x1F; }
                else if ((byte & 0xF0) == 0xE0) { extra = 2; cp = byte & 0x0F; }
                else if ((byte & 0xF8) == 0xF0) { extra = 3; cp = byte & 0x07; }
                else return false;

                if (i + (std::size_t) extra >= size)
                    return false;

                for (int k = 1; k <= extra; ++k)
                {
                    const auto cont = static_cast<unsigned char> (data[i + (std::size_t) k]);

                    if ((cont & 0xC0) != 0x80)
                        return false;

                    cp = (cp << 6) | (cont & 0x3F);
                }

                // Reject overlongs, surrogates and out-of-range code points.
                static constexpr std::uint32_t minimumForLength[4] = { 0x0, 0x80, 0x800, 0x10000 };

                if (cp < minimumForLength[extra] || cp > 0x10FFFF
                    || (cp >= 0xD800 && cp <= 0xDFFF))
                    return false;

                out.push_back (cp);
                i += (std::size_t) extra + 1;
            }

            return true;
        }

        inline void encodeUtf8 (std::vector<std::uint32_t> const& input, std::string& out)
        {
            out.clear();

            for (auto cp : input)
            {
                if (cp < 0x80)
                {
                    out.push_back (static_cast<char> (cp));
                }
                else if (cp < 0x800)
                {
                    out.push_back (static_cast<char> (0xC0 | (cp >> 6)));
                    out.push_back (static_cast<char> (0x80 | (cp & 0x3F)));
                }
                else if (cp < 0x10000)
                {
                    out.push_back (static_cast<char> (0xE0 | (cp >> 12)));
                    out.push_back (static_cast<char> (0x80 | ((cp >> 6) & 0x3F)));
                    out.push_back (static_cast<char> (0x80 | (cp & 0x3F)));
                }
                else
                {
                    out.push_back (static_cast<char> (0xF0 | (cp >> 18)));
                    out.push_back (static_cast<char> (0x80 | ((cp >> 12) & 0x3F)));
                    out.push_back (static_cast<char> (0x80 | ((cp >> 6) & 0x3F)));
                    out.push_back (static_cast<char> (0x80 | (cp & 0x3F)));
                }
            }
        }
    }

    /** Returns `text` in Unicode NFC. Supported: Cyrillic, Latin with
        diacritics (Latin-1 Supplement + Latin Extended-A), Hangul; any other
        code point is preserved verbatim. Invalid UTF-8 returns `text`
        unchanged. */
    inline juce::String normalize (const juce::String& text)
    {
        if (text.isEmpty())
            return text;

        const auto* data = text.toRawUTF8();
        const auto size = text.getNumBytesAsUTF8();

        std::vector<std::uint32_t> decoded;

        if (! detail::decodeUtf8 (data, size, decoded))
            return text;

        std::vector<std::uint32_t> decomposed;
        decomposed.reserve (decoded.size() * 2);

        for (auto cp : decoded)
            detail::decomposeOne (cp, decomposed);

        // Canonical ordering of combining marks inside each starter segment
        // (stable insertion sort by combining class; starters stay in place).
        for (std::size_t i = 1; i < decomposed.size(); ++i)
        {
            const auto cp = decomposed[i];
            const auto cc = detail::combiningClass (cp);

            if (cc == 0)
                continue;

            std::size_t j = i;

            while (j > 0)
            {
                const auto prevClass = detail::combiningClass (decomposed[j - 1]);

                if (prevClass == 0 || prevClass <= cc)
                    break;

                decomposed[j] = decomposed[j - 1];
                --j;
            }

            decomposed[j] = cp;
        }

        // Canonical composition with the standard blocking rule.
        std::vector<std::uint32_t> composed;
        composed.reserve (decomposed.size());

        std::size_t starterIndex = static_cast<std::size_t> (-1);
        int lastClass = 0;

        for (auto cp : decomposed)
        {
            const auto cc = detail::combiningClass (cp);

            if (starterIndex != static_cast<std::size_t> (-1) && (lastClass == 0 || lastClass < cc))
            {
                const auto merged = detail::composePair (composed[starterIndex], cp);

                if (merged != 0)
                {
                    composed[starterIndex] = merged;
                    continue;
                }
            }

            if (cc == 0)
            {
                starterIndex = composed.size();
                lastClass = 0;
            }
            else
            {
                lastClass = cc;
            }

            composed.push_back (cp);
        }

        std::string utf8;
        detail::encodeUtf8 (composed, utf8);

        // Nothing changed: return the original string (identity, not a copy).
        if (utf8.size() == size && std::equal (utf8.begin(), utf8.end(), data))
            return text;

        return juce::String::fromUTF8 (utf8.data(), (int) utf8.size());
    }
}
