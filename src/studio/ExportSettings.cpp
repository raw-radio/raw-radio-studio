// raw-radio-studio — per-session export settings (see header).

#include "ExportSettings.h"

#include "Id3Tags.h"

namespace rrs::exportsettings
{
    namespace
    {
        void addTagProperties (juce::DynamicObject& object, const ExportTags& tags)
        {
            object.setProperty (jsonKeyTitle, tags.title);
            object.setProperty (jsonKeyArtist, tags.artist);
            object.setProperty (jsonKeyAlbumArtist, tags.albumArtist);
            object.setProperty (jsonKeyAlbum, tags.album);
            object.setProperty (jsonKeyGenre, tags.genre);
            object.setProperty (jsonKeyYear, tags.year);
            object.setProperty (jsonKeyComment, tags.comment);
        }

        juce::String readString (juce::DynamicObject* object, const char* key)
        {
            if (object == nullptr)
                return {};

            const auto value = object->getProperty (key);
            return value.isString() ? value.toString() : juce::String();
        }
    }

    bool validateTags (const ExportTags& tags, juce::String& error)
    {
        error.clear();

        id3::Id3Tags asId3;
        asId3.title = tags.title;
        asId3.artist = tags.artist;
        asId3.albumArtist = tags.albumArtist;
        asId3.album = tags.album;
        asId3.genre = tags.genre;
        asId3.year = tags.year;
        asId3.comment = tags.comment;

        if (! id3::validate (asId3, error))
            return false;

        return true;
    }

    bool validate (const ExportSettings& settings, juce::String& error)
    {
        error.clear();

        // Tags are written only when the MP3 companion is enabled: a session
        // with damaged stored tags must still allow a WAV-only export
        // (`--no-mp3`, or MP3 off) instead of blocking it.
        if (! settings.mp3Enabled)
            return true;

        return validateTags (settings.tags, error);
    }

    juce::String toJson (const ExportSettings& settings)
    {
        juce::DynamicObject::Ptr root (new juce::DynamicObject());
        root->setProperty (jsonKeyMp3Enabled, settings.mp3Enabled);

        juce::DynamicObject::Ptr tags (new juce::DynamicObject());
        addTagProperties (*tags, settings.tags);
        root->setProperty (jsonKeyTags, juce::var (tags.get()));

        return juce::JSON::toString (juce::var (root.get()), false);
    }

    ExportSettings fromJson (const juce::String& json)
    {
        auto result = defaultSettings();

        if (json.trim().isEmpty())
            return result;

        const auto parsed = juce::JSON::parse (json);
        auto* object = parsed.getDynamicObject();

        if (object == nullptr)
            return result;

        const auto enabled = object->getProperty (jsonKeyMp3Enabled);

        if (enabled.isBool())
            result.mp3Enabled = (bool) enabled;

        auto* tagsObject = object->getProperty (jsonKeyTags).getDynamicObject();

        if (tagsObject != nullptr)
        {
            result.tags.title = readString (tagsObject, jsonKeyTitle);
            result.tags.artist = readString (tagsObject, jsonKeyArtist);
            result.tags.albumArtist = readString (tagsObject, jsonKeyAlbumArtist);
            result.tags.album = readString (tagsObject, jsonKeyAlbum);
            result.tags.genre = readString (tagsObject, jsonKeyGenre);
            result.tags.year = readString (tagsObject, jsonKeyYear);
            result.tags.comment = readString (tagsObject, jsonKeyComment);
        }

        return result;
    }

    bool sameSettings (const ExportSettings& a, const ExportSettings& b) noexcept
    {
        return a.mp3Enabled == b.mp3Enabled && a.tags.title == b.tags.title
               && a.tags.artist == b.tags.artist && a.tags.albumArtist == b.tags.albumArtist
               && a.tags.album == b.tags.album && a.tags.genre == b.tags.genre
               && a.tags.year == b.tags.year && a.tags.comment == b.tags.comment;
    }

    bool parseTagsJson (const juce::String& json, ExportTagsPatch& out, juce::String& error)
    {
        error.clear();
        out = ExportTagsPatch {};

        if (json.trim().isEmpty())
        {
            error = "empty JSON";
            return false;
        }

        const auto parsed = juce::JSON::parse (json);
        auto* object = parsed.getDynamicObject();

        if (object == nullptr)
        {
            error = "expected a JSON object";
            return false;
        }

        static const char* const allowed[] = { jsonKeyTitle, jsonKeyArtist,
                                               jsonKeyAlbumArtist, jsonKeyAlbum,
                                               jsonKeyGenre, jsonKeyYear, jsonKeyComment };

        for (const auto& property : object->getProperties())
        {
            const auto key = property.name.toString();
            bool known = false;

            for (auto* name : allowed)
                if (key == name)
                    known = true;

            if (! known)
            {
                error = "unknown key: " + key;
                return false;
            }

            const auto& value = property.value;
            juce::String text;

            if (value.isString())
            {
                text = value.toString();
            }
            else if (key == jsonKeyYear && (value.isInt() || value.isInt64()))
            {
                text = juce::String ((juce::int64) value);
            }
            else
            {
                error = key + " must be a string";
                return false;
            }

            if (key == jsonKeyTitle) { out.hasTitle = true; out.values.title = text; }
            else if (key == jsonKeyArtist) { out.hasArtist = true; out.values.artist = text; }
            else if (key == jsonKeyAlbumArtist) { out.hasAlbumArtist = true; out.values.albumArtist = text; }
            else if (key == jsonKeyAlbum) { out.hasAlbum = true; out.values.album = text; }
            else if (key == jsonKeyGenre) { out.hasGenre = true; out.values.genre = text; }
            else if (key == jsonKeyYear) { out.hasYear = true; out.values.year = text; }
            else if (key == jsonKeyComment) { out.hasComment = true; out.values.comment = text; }
        }

        // Validate the values that were supplied (empty fields are fine).
        // No flag prefix here: the caller adds `--mp3-tags: ` once.
        if (! validateTags (out.values, error))
            return false;

        return true;
    }

    ExportTags applyPatch (const ExportTags& base, const ExportTagsPatch& patch)
    {
        auto result = base;

        if (patch.hasTitle) result.title = patch.values.title;
        if (patch.hasArtist) result.artist = patch.values.artist;
        if (patch.hasAlbumArtist) result.albumArtist = patch.values.albumArtist;
        if (patch.hasAlbum) result.album = patch.values.album;
        if (patch.hasGenre) result.genre = patch.values.genre;
        if (patch.hasYear) result.year = patch.values.year;
        if (patch.hasComment) result.comment = patch.values.comment;

        return result;
    }

    bool resolveSettings (const ExportSettings& base,
                          const ExportSettingsOverride& overrideSettings,
                          ExportSettings& out, juce::String& error)
    {
        error.clear();
        out = base;

        if (overrideSettings.mp3Mode == ExportSettingsOverride::Mp3Mode::forceOn)
            out.mp3Enabled = true;
        else if (overrideSettings.mp3Mode == ExportSettingsOverride::Mp3Mode::forceOff)
            out.mp3Enabled = false;

        if (overrideSettings.hasTags)
            out.tags = applyPatch (base.tags, overrideSettings.tagsPatch);

        return validate (out, error);
    }
}
