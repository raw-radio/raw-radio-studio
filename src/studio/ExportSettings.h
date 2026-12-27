// raw-radio-studio — per-session export settings (MP3 mix export + tags).
//
// Pure model (JUCE core only): the JSON stored in the session's root state
// property `rrsExportSettings`, the CLI override shape and validation. The
// Session owns get/set (one undo transaction + save); this module owns the
// canonical serialisation and the rules:
//
//   * `mp3Enabled` defaults to TRUE (MP3 is always written next to the WAV mix
//     unless the user turns it off or passes `--no-mp3`); a session without the
//     property reads `mp3Enabled=true` with empty tags;
//   * tags: title, artist, albumArtist, album, genre, year, comment — empty
//     fields are skipped when writing ID3; control characters and fields over
//     255 characters are refused; year is 4 ASCII digits when present;
//   * `resolveExportSettings(base, override)` applies the CLI precedence
//     CLI > session > default(true).

#pragma once

#include <juce_core/juce_core.h>

namespace rrs
{
    /** The ID3 metadata fields a user can set for mix exports. */
    struct ExportTags
    {
        juce::String title;
        juce::String artist;
        juce::String albumArtist;
        juce::String album;
        juce::String genre;
        juce::String year;
        juce::String comment;
    };

    /** Per-session export settings. */
    struct ExportSettings
    {
        bool mp3Enabled = true;
        ExportTags tags;
    };

    /** Partial tag override carried by `--mp3-tags <json>` (only present keys
        replace the session values). */
    struct ExportTagsPatch
    {
        bool hasTitle = false;
        bool hasArtist = false;
        bool hasAlbumArtist = false;
        bool hasAlbum = false;
        bool hasGenre = false;
        bool hasYear = false;
        bool hasComment = false;
        ExportTags values;

        bool isEmpty() const noexcept
        {
            return ! hasTitle && ! hasArtist && ! hasAlbumArtist && ! hasAlbum
                   && ! hasGenre && ! hasYear && ! hasComment;
        }
    };

    /** CLI override of the session export settings (one render only). */
    struct ExportSettingsOverride
    {
        enum class Mp3Mode
        {
            useSession,
            forceOn,
            forceOff
        };

        Mp3Mode mp3Mode = Mp3Mode::useSession;
        bool hasTags = false;
        ExportTagsPatch tagsPatch;
    };

    namespace exportsettings
    {
        inline constexpr const char* jsonKeyMp3Enabled = "mp3Enabled";
        inline constexpr const char* jsonKeyTags = "tags";
        inline constexpr const char* jsonKeyTitle = "title";
        inline constexpr const char* jsonKeyArtist = "artist";
        inline constexpr const char* jsonKeyAlbumArtist = "albumArtist";
        inline constexpr const char* jsonKeyAlbum = "album";
        inline constexpr const char* jsonKeyGenre = "genre";
        inline constexpr const char* jsonKeyYear = "year";
        inline constexpr const char* jsonKeyComment = "comment";

        /** Defaults: MP3 on, empty tags (what a new session / a missing
            `rrsExportSettings` property reads). */
        inline ExportSettings defaultSettings() noexcept
        {
            return ExportSettings {};
        }

        /** Validates the tag fields: <=255 chars, no control characters, year
            must be 4 ASCII digits when non-empty. */
        bool validateTags (const ExportTags& tags, juce::String& error);

        /** Validates the whole settings object. */
        bool validate (const ExportSettings& settings, juce::String& error);

        /** Canonical JSON for the session root property. */
        juce::String toJson (const ExportSettings& settings);

        /** Lenient read: missing/invalid fields fall back to defaults
            (`mp3Enabled=true`, empty tags). Unknown keys are ignored. */
        ExportSettings fromJson (const juce::String& json);

        /** Field-for-field equality (trimmed? no — exact stored strings). */
        bool sameSettings (const ExportSettings& a, const ExportSettings& b) noexcept;

        /** Parses `--mp3-tags <json>`: a JSON object of string fields (title,
            artist, albumArtist, album, genre, year, comment). Unknown keys,
            non-object JSON and non-string values are errors. The parsed values
            are validated with the same rules as the session tags. */
        bool parseTagsJson (const juce::String& json, ExportTagsPatch& out,
                            juce::String& error);

        /** Applies a patch over base tags (present keys win, absent keep base). */
        ExportTags applyPatch (const ExportTags& base, const ExportTagsPatch& patch);

        /** Resolves the effective settings for one render: CLI override beats the
            session base, which already carries the default (`mp3Enabled=true`).
            Validates the final tags. */
        bool resolveSettings (const ExportSettings& base,
                              const ExportSettingsOverride& overrideSettings,
                              ExportSettings& out, juce::String& error);
    }
}
