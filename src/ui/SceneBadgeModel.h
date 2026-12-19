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

#include <optional>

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

    /** Tooltip is the short badge text itself (UX §8.3/§8.6 — no extra keys). */
    inline juce::String tooltip (Kind kind)
    {
        return label (kind);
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

    //==============================================================================
    // Live-chain presence against scene recipes (P3-4)

    struct ChainIdentity
    {
        bool builtin = false;
        juce::String typeId;
        juce::String vendor;
        juce::String name;
    };

    /** True when `recipe` lists the live chain entry `identity` in `scope`. */
    inline bool recipeHasIdentity (const mixrecipe::Recipe& recipe,
                                   const plugintransfer::ScopeAddress& scope,
                                   const ChainIdentity& identity)
    {
        if (identity.builtin)
            return recipeHasBuiltin (recipe, scope, identity.typeId);

        return recipeHasExternal (recipe, scope, identity.vendor, identity.name);
    }

    /** Presence of one LIVE chain entry relative to the active scene:
        * `inCurrentScene` — the active scene's recipe lists it;
        * `inAnotherScene` — any other region's scene lists it;
        * `addedWhileSceneActive` — it is in the active scene and the base mix
          (captured before scene mode) does not list it, i.e. the scene brought it
          in and a switch to a region/base without it will remove it. */
    /** `sceneDirtyEdits` (optional, from RegionSceneController) implements the UX
        §8.3 rule: `this scene` means the active scene has unsaved edits (dirty).
        When the controller does not provide it, the base-mix comparison is the
        documented fallback; without a base snapshot an entry present in the active
        scene is still reported as `this scene` (conservative, never suppressed). */
    inline Presence presenceFor (const mixrecipe::Recipe& activeScene,
                                 const mixrecipe::Recipe* baseMix,
                                 const std::vector<const mixrecipe::Recipe*>& otherScenes,
                                 const plugintransfer::ScopeAddress& scope,
                                 const ChainIdentity& identity,
                                 std::optional<bool> sceneDirtyEdits = std::nullopt)
    {
        Presence presence;
        const bool inActive = recipeHasIdentity (activeScene, scope, identity);
        const bool inBase = baseMix != nullptr
                            && recipeHasIdentity (*baseMix, scope, identity);
        bool inOther = false;

        if (! inActive)
            for (auto* other : otherScenes)
                if (other != nullptr && recipeHasIdentity (*other, scope, identity))
                {
                    inOther = true;
                    break;
                }

        presence.inCurrentScene = inActive;
        presence.inAnotherScene = inOther;

        if (sceneDirtyEdits.has_value())
            presence.addedWhileSceneActive = inActive && *sceneDirtyEdits;
        else if (baseMix != nullptr)
            presence.addedWhileSceneActive = inActive && ! inBase;
        else
            presence.addedWhileSceneActive = inActive;

        return presence;
    }

    inline Kind badgeFor (const mixrecipe::Recipe& activeScene,
                          const mixrecipe::Recipe* baseMix,
                          const std::vector<const mixrecipe::Recipe*>& otherScenes,
                          const plugintransfer::ScopeAddress& scope,
                          const ChainIdentity& identity,
                          std::optional<bool> sceneDirtyEdits = std::nullopt)
    {
        return decide (presenceFor (activeScene, baseMix, otherScenes, scope, identity,
                                    sceneDirtyEdits));
    }
}
