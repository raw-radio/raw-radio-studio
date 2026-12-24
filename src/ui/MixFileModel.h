// raw-radio-studio — mix.json GUI file model (P3-3, A5).
//
// Pure helpers around the MixRecipe v1..v5 document used by the Export/Import mix
// buttons: the same strict parser as `--apply-mix` (errors are "<field>: <what>"
// and NOTHING is mutated on a parse failure), default file name, the
// `.json` extension rule and the catalog strings for status/errors.
//
// Pure: MixRecipe.h + UiText.h only; unit-tested in tests/test_studio.cpp.

#pragma once

#include <juce_core/juce_core.h>

#include "studio/MixRecipe.h"
#include "ui/EngineStatusText.h"
#include "ui/UiText.h"

namespace rrs::mixfile
{
    inline constexpr const char* defaultFileName = "mix.json";

    /** Ensures the chosen path carries the `.json` extension. */
    inline juce::File withJsonExtension (juce::File file)
    {
        if (! file.hasFileExtension ("json"))
            file = file.withFileExtension ("json");

        return file;
    }

    /** Parses and validates a mix.json document exactly like the CLI `--apply-mix`
        (strict v1/v2/v3/v4/v5 parser; 1-based track indices; regions resolve `scenes[]`).
        Returns false + "<field>: <what>" on ANY error, leaving `out` unused. */
    inline bool parseMixJson (const juce::String& json, int numAudioTracks,
                              const std::vector<mixrecipe::SceneRegion>& regions,
                              mixrecipe::Recipe& out, juce::String& error)
    {
        error.clear();
        mixrecipe::Recipe parsed;

        if (! mixrecipe::parse (json, numAudioTracks, parsed, error, regions))
            return false;

        out = std::move (parsed);
        return true;
    }

    inline juce::String menuTip()       { return tr (TextKey::MixFile_MenuTip); }
    inline juce::String saveItem()      { return tr (TextKey::MixFile_Save); }
    inline juce::String loadItem()      { return tr (TextKey::MixFile_Load); }
    inline juce::String saveTitle()     { return tr (TextKey::MixFile_SaveTitle); }
    inline juce::String openTitle()     { return tr (TextKey::MixFile_OpenTitle); }

    inline juce::String savedStatus (const juce::String& path)
    {
        return tr (TextKey::MixFile_Saved, { { "path", path } });
    }

    inline juce::String saveFailedStatus (const juce::String& why)
    {
        return tr (TextKey::MixFile_SaveFailed, { { "error", localizeEngineMessage (why) } });
    }

    inline juce::String parseErrorStatus (const juce::String& fileName, const juce::String& error)
    {
        return tr (TextKey::MixFile_LoadError,
                   { { "file", fileName }, { "error", localizeEngineMessage (error) } });
    }

    inline juce::String confirmTitle()  { return tr (TextKey::MixFile_ConfirmTitle); }

    inline juce::String confirmBody (const juce::String& fileName)
    {
        return tr (TextKey::MixFile_ConfirmBody, { { "file", fileName } });
    }

    inline juce::String applyButton()   { return tr (TextKey::MixFile_Apply); }

    inline juce::String appliedStatus (int tracks, int buses, int sends, int plugins)
    {
        return tr (TextKey::MixFile_Applied,
                   { { "tracks", juce::String (tracks) },
                     { "buses", juce::String (buses) },
                     { "sends", juce::String (sends) },
                     { "plugins", juce::String (plugins) } });
    }

    inline juce::String applyFailedStatus (const juce::String& error)
    {
        return tr (TextKey::MixFile_ApplyFailed, { { "error", localizeEngineMessage (error) } });
    }

    /** First error/warning joined for a compact status line. */
    inline juce::String joinMessages (const juce::StringArray& messages)
    {
        return messages.joinIntoString ("; ");
    }
}
