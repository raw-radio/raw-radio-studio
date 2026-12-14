// raw-radio-studio — the built-in (Tracktion) effects the studio exposes (pure).
//
// The pinned engine ships a handful of usable effects, so a mix can be built with NO
// third-party binaries at all (a concert mix on a fresh machine, a CI run, a recipe
// that must be reproducible). This header is the catalogue: a stable studio id, a
// human name and the engine's plugin type name. The PARAMETER list is NOT duplicated
// here - it comes from the live plugin (`Session::getBuiltinPluginParameters` /
// `getBuiltinEffectParameters`), so it can never drift from the pinned engine.
//
// ONLY EFFECTS THE PINNED ENGINE ACTUALLY REGISTERS BELONG HERE. `ImpulseResponsePlugin`
// is in the engine's sources but NOT in `PluginManager::initialise()` in Tracktion 3.5:
// `createNewPlugin ("impulseResponse", ...)` returns a null Ptr, so listing it would put
// a dead row in the browser and in the "available" list of every error message. The
// integration suite inserts EVERY id below to keep that from happening again.
//
// Pure: no engine, no GUI, unit-tested.

#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace rrs::builtin
{
    /** One built-in effect. */
    struct EffectType
    {
        juce::String typeId;      ///< Stable studio id (recipe/UI): "reverb", "eq", ...
        juce::String displayName; ///< What the browser shows: "Reverb", "4-band EQ", ...
        juce::String xmlTypeName; ///< The engine's plugin type (te::XxxPlugin::xmlTypeName).
    };

    /** The eight effects the pinned engine registers, in browser order. Ids are stable:
        a recipe written today keeps working (they are never renumbered or reused). */
    inline const std::vector<EffectType>& effects()
    {
        static const std::vector<EffectType> catalogue
        {
            { "reverb",      "Reverb",           "reverb" },
            { "delay",       "Delay",            "delay" },
            { "chorus",      "Chorus",           "chorus" },
            { "phaser",      "Phaser",           "phaser" },
            { "eq",          "4-band EQ",        "4bandEq" },
            { "compressor",  "Compressor",       "compressor" },
            { "lowpass",     "Low-pass filter",  "lowpass" },
            { "pitchshift",  "Pitch shift",      "pitchShifter" },
        };

        return catalogue;
    }

    /** The type for `typeId` (case-insensitive), or nullptr. */
    inline const EffectType* find (const juce::String& typeId)
    {
        for (auto& type : effects())
            if (type.typeId.equalsIgnoreCase (typeId.trim()))
                return &type;

        return nullptr;
    }

    /** The type for the engine's plugin type name, or nullptr (this is also what keeps
        the engine's own volume/pan/level/gain-stage nodes out of "built-in effects"). */
    inline const EffectType* findByXmlTypeName (const juce::String& xmlTypeName)
    {
        for (auto& type : effects())
            if (type.xmlTypeName == xmlTypeName)
                return &type;

        return nullptr;
    }

    /** `reverb, delay, ...` - for an error message that lists what IS available. */
    inline juce::String availableIds()
    {
        juce::StringArray ids;

        for (auto& type : effects())
            ids.add (type.typeId);

        return ids.joinIntoString (", ");
    }
}
