// raw-radio-studio — per-plugin scene badges pure model (P3-4, req 4 UI).
//
// The testable half of the FX window's "plugins per scene" indication:
//   * missing-in-scene  — the chain has a plugin the active scene does not list;
//   * only-in-another   — the plugin is not in this scene but another region's
//                         scene lists it (hint that a scene switch will add it);
//   * added-by-this     — the plugin was added while this scene is active and
//                         will be removed on the next exact scene switch.
// The caller supplies the presence flags from the parsed recipes; labels go
// through the EN/RU catalog. Pure: MixRecipe.h + UiText.h only, unit-tested.

#pragma once

#include <juce_core/juce_core.h>

#include "studio/MixRecipe.h"
#include "studio/PluginSettingsTransfer.h"
#include "ui/UiText.h"

namespace rrs::scenebadge
{
    enum class Kind
    {
        none,
        addedByThisScene,
        onlyInAnotherScene,
        missingInScene
    };

    struct Presence
    {
        bool inCurrentScene = true;
        bool inAnotherScene = false;
        bool addedWhileSceneActive = false;   ///< tracked by the caller (dirty edit)
    };

    inline Kind decide (const Presence& presence) noexcept
    {
        if (! presence.inCurrentScene)
            return presence.inAnotherScene ? Kind::onlyInAnotherScene : Kind::missingInScene;

        if (presence.addedWhileSceneActive)
            return Kind::addedByThisScene;

        return Kind::none;
    }

    inline juce::String label (Kind kind)
    {
        switch (kind)
        {
            case Kind::addedByThisScene: return tr (TextKey::Fx_SceneBadgeAdded);
            case Kind::onlyInAnotherScene: return tr (TextKey::Fx_SceneBadgeOther);
            case Kind::missingInScene: return tr (TextKey::Fx_SceneBadgeMissing);
            case Kind::none:
            default: return {};
        }
    }

    /** True when `recipe` lists the built-in `typeId` in `scope` (track 1-based,
        bus name, master or clip). */
    inline bool recipeHasBuiltin (const mixrecipe::Recipe& recipe,
                                  const plugintransfer::ScopeAddress& scope,
                                  const juce::String& typeId)
    {
        auto matches = [&] (const mixrecipe::PluginRef& ref)
        {
            return ref.isBuiltin() && ref.builtin.trim() == typeId.trim();
        };

        switch (scope.kind)
        {
            case plugintransfer::ScopeAddress::Kind::track:
                for (auto& entry : recipe.plugins)
                    if (entry.trackIndex == scope.trackIndex && matches (entry.plugin))
                        return true;
                return false;

            case plugintransfer::ScopeAddress::Kind::bus:
                for (auto& bus : recipe.buses)
                    if (bus.name.trim() == scope.busName.trim())
                        for (auto& ref : bus.plugins)
                            if (matches (ref))
                                return true;
                return false;

            case plugintransfer::ScopeAddress::Kind::master:
                for (auto& ref : recipe.masterPlugins)
                    if (matches (ref))
                        return true;
                return false;

            case plugintransfer::ScopeAddress::Kind::clip:
                for (auto& entry : recipe.clipPlugins)
                    if (entry.trackIndex == scope.trackIndex && entry.clipId == scope.clipId
                        && matches (entry.plugin))
                        return true;
                return false;
        }

        return false;
    }

    /** External sibling: vendor+name match in `scope`. */
    inline bool recipeHasExternal (const mixrecipe::Recipe& recipe,
                                   const plugintransfer::ScopeAddress& scope,
                                   const juce::String& vendor, const juce::String& name)
    {
        auto matches = [&] (const mixrecipe::PluginRef& ref)
        {
            return ! ref.isBuiltin() && ref.vendor.trim() == vendor.trim()
                   && ref.name.trim() == name.trim();
        };

        switch (scope.kind)
        {
            case plugintransfer::ScopeAddress::Kind::track:
                for (auto& entry : recipe.plugins)
                    if (entry.trackIndex == scope.trackIndex && matches (entry.plugin))
                        return true;
                return false;

            case plugintransfer::ScopeAddress::Kind::bus:
                for (auto& bus : recipe.buses)
                    if (bus.name.trim() == scope.busName.trim())
                        for (auto& ref : bus.plugins)
                            if (matches (ref))
                                return true;
                return false;

            case plugintransfer::ScopeAddress::Kind::master:
                for (auto& ref : recipe.masterPlugins)
                    if (matches (ref))
                        return true;
                return false;

            case plugintransfer::ScopeAddress::Kind::clip:
                for (auto& entry : recipe.clipPlugins)
                    if (entry.trackIndex == scope.trackIndex && entry.clipId == scope.clipId
                        && matches (entry.plugin))
                        return true;
                return false;
        }

        return false;
    }
}
