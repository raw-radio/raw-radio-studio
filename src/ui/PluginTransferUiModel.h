// raw-radio-studio — pure UI model for plugin settings/chain transfer (P3-3).
//
// The testable half of:
//   * the in-process Copy/Paste clipboard of the FX window (settings or a whole
//     chain, stored as a recipe JSON snapshot so a later paste never re-reads a
//     changed source; never persisted and never an undo step itself),
//   * the source/target choices of the region "Apply ... to same group / selected
//     regions" dialogs (plugin settings or chain scope from the source region's
//     scene or from the current mix; same-group targets by the region label prefix),
//   * the status/report strings (applied/skipped/incompatible + warnings).
//
// Pure: MixRecipe.h + PluginSettingsTransfer.h + RegionMixScene.h + UiText.h.
// Unit-tested in tests/test_studio.cpp.

#pragma once

#include <juce_core/juce_core.h>

#include "studio/MixRecipe.h"
#include "studio/PluginSettingsTransfer.h"
#include "studio/RegionMixScene.h"
#include "ui/EngineStatusText.h"
#include "ui/FxWindowModel.h"
#include "ui/UiText.h"

#include <algorithm>
#include <vector>

namespace rrs::transferui
{
    //==============================================================================
    // Scope / plugin labels
    inline juce::String scopeLabel (const plugintransfer::ScopeAddress& scope)
    {
        switch (scope.kind)
        {
            case plugintransfer::ScopeAddress::Kind::track:
                return tr (TextKey::Transfer_ScopeTrack, { { "n", juce::String (scope.trackIndex) } });
            case plugintransfer::ScopeAddress::Kind::bus:
                return tr (TextKey::Transfer_ScopeBus, { { "name", scope.busName } });
            case plugintransfer::ScopeAddress::Kind::master:
                return tr (TextKey::Transfer_ScopeMaster);
            case plugintransfer::ScopeAddress::Kind::clip:
                return tr (TextKey::Transfer_ScopeClip, { { "name", scope.clipId } });
        }

        return {};
    }

    inline juce::String pluginRefName (const mixrecipe::PluginRef& ref)
    {
        if (ref.isBuiltin())
        {
            if (auto* type = builtin::find (ref.builtin))
                return type->displayName;

            return ref.builtin;
        }

        return fxwin::externalLabel (ref.vendor, ref.name.trim());
    }

    inline juce::String pluginChoiceLabel (const plugintransfer::ScopeAddress& scope,
                                           const mixrecipe::PluginRef& ref)
    {
        return scopeLabel (scope) + " - " + pluginRefName (ref);
    }

    inline juce::String chainChoiceLabel (const plugintransfer::ScopeAddress& scope, int count)
    {
        const auto countText = tr (TextKey::Transfer_ChainCount, { { "n", juce::String (count) } });
        return scopeLabel (scope) + " (" + countText + ")";
    }

    //==============================================================================
    // In-process clipboard (lives for the app run, never persisted, never in undo)
    enum class ClipboardKind
    {
        none,
        settings,
        chain
    };

    struct ClipboardEntry
    {
        ClipboardKind kind = ClipboardKind::none;
        juce::String recipeJson;   ///< snapshot captured at copy time
        juce::String label;        ///< plugin/scope label for status
        plugintransfer::PluginSelector selector;
        plugintransfer::ScopeAddress scope;
    };

    inline ClipboardEntry& clipboard()
    {
        static ClipboardEntry entry;
        return entry;
    }

    inline void clearClipboard()
    {
        clipboard() = {};
    }

    /** Extracts a validated settings snapshot from `recipeJson`. On failure `error`
        explains why and `out` is untouched. */
    inline bool extractSettingsSnapshot (const juce::String& recipeJson, int numAudioTracks,
                                         const plugintransfer::PluginSelector& selector,
                                         const juce::String& label, ClipboardEntry& out,
                                         juce::String& error)
    {
        error.clear();

        mixrecipe::Recipe recipe;
        juce::String parseError;

        if (! mixrecipe::parseScene (recipeJson, numAudioTracks, recipe, parseError))
        {
            error = parseError;
            return false;
        }

        juce::String extractError;
        const auto settings = plugintransfer::extractPluginSettings (recipe, selector,
                                                                     &extractError);

        if (! settings.has_value())
        {
            if (extractError.isEmpty())
                extractError = "The selected plugin is not in the source scene.";

            error = extractError;
            return false;
        }

        ClipboardEntry entry;
        entry.kind = ClipboardKind::settings;
        entry.recipeJson = recipeJson;
        entry.label = label;
        entry.selector = selector;
        entry.scope = selector.scope;
        out = std::move (entry);
        return true;
    }

    /** Extracts a validated chain snapshot from `recipeJson` (source must be a
        complete exact snapshot — `pluginsExact: true`). */
    inline bool extractChainSnapshot (const juce::String& recipeJson, int numAudioTracks,
                                      const plugintransfer::ScopeAddress& scope,
                                      const juce::String& label, ClipboardEntry& out,
                                      juce::String& error)
    {
        error.clear();

        mixrecipe::Recipe recipe;
        juce::String parseError;

        if (! mixrecipe::parseScene (recipeJson, numAudioTracks, recipe, parseError))
        {
            error = parseError;
            return false;
        }

        if (! recipe.pluginsExact)
        {
            error = "The source chain is sparse (pluginsExact is false); "
                    "copy a chain only from a full snapshot.";
            return false;
        }

        juce::String extractError;
        const auto chain = plugintransfer::extractChain (recipe, scope, &extractError);

        if (! chain.has_value())
        {
            if (extractError.isEmpty())
                extractError = "The source chain is empty.";

            error = extractError;
            return false;
        }

        ClipboardEntry entry;
        entry.kind = ClipboardKind::chain;
        entry.recipeJson = recipeJson;
        entry.label = label;
        entry.scope = scope;
        out = std::move (entry);
        return true;
    }

    inline bool rememberSettings (const juce::String& recipeJson, int numAudioTracks,
                                  const plugintransfer::PluginSelector& selector,
                                  const juce::String& label, juce::String& error)
    {
        ClipboardEntry entry;

        if (! extractSettingsSnapshot (recipeJson, numAudioTracks, selector, label, entry,
                                       error))
            return false;

        clipboard() = std::move (entry);
        return true;
    }

    inline bool rememberChain (const juce::String& recipeJson, int numAudioTracks,
                               const plugintransfer::ScopeAddress& scope,
                               const juce::String& label, juce::String& error)
    {
        ClipboardEntry entry;

        if (! extractChainSnapshot (recipeJson, numAudioTracks, scope, label, entry, error))
            return false;

        clipboard() = std::move (entry);
        return true;
    }

    inline bool hasClipboard (ClipboardKind kind)
    {
        return clipboard().kind == kind;
    }

    //==============================================================================
    // Source choices (from a parsed recipe, tagged with its origin)
    struct SettingsChoice
    {
        int sourceMarkerId = 0;   ///< <= 0 = the current mix
        plugintransfer::PluginSelector selector;
        juce::String label;
    };

    struct ChainChoice
    {
        int sourceMarkerId = 0;
        plugintransfer::ScopeAddress scope;
        juce::String label;
    };

    inline plugintransfer::PluginSelector selectorForRef (
        const plugintransfer::ScopeAddress& scope, const mixrecipe::PluginRef& ref)
    {
        plugintransfer::PluginSelector selector;
        selector.scope = scope;
        selector.builtin = ref.isBuiltin();
        selector.typeId = ref.builtin;
        selector.vendor = ref.vendor;
        selector.name = ref.name;
        selector.ordinal = ref.ordinal.specified ? (int) ref.ordinal.value : -1;
        return selector;
    }

    inline std::vector<SettingsChoice> collectSettingsChoices (const mixrecipe::Recipe& recipe,
                                                               int sourceMarkerId,
                                                               const juce::String& originLabel)
    {
        std::vector<SettingsChoice> choices;

        auto add = [&] (const plugintransfer::ScopeAddress& scope,
                        const mixrecipe::PluginRef& ref)
        {
            SettingsChoice choice;
            choice.sourceMarkerId = sourceMarkerId;
            choice.selector = selectorForRef (scope, ref);
            choice.label = originLabel.isNotEmpty() ? originLabel + " - "
                                                          + pluginChoiceLabel (scope, ref)
                                                    : pluginChoiceLabel (scope, ref);
            choices.push_back (std::move (choice));
        };

        for (auto& entry : recipe.plugins)
            add (plugintransfer::ScopeAddress::forTrack (entry.trackIndex), entry.plugin);

        for (auto& bus : recipe.buses)
            for (auto& ref : bus.plugins)
                add (plugintransfer::ScopeAddress::forBus (bus.name), ref);

        for (auto& ref : recipe.masterPlugins)
            add (plugintransfer::ScopeAddress::forMaster(), ref);

        for (auto& entry : recipe.clipPlugins)
            add (plugintransfer::ScopeAddress::forClip (entry.trackIndex, entry.clipId),
                 entry.plugin);

        return choices;
    }

    inline std::vector<ChainChoice> collectChainChoices (const mixrecipe::Recipe& recipe,
                                                         int sourceMarkerId,
                                                         const juce::String& originLabel)
    {
        std::vector<ChainChoice> choices;

        auto add = [&] (const plugintransfer::ScopeAddress& scope, int count)
        {
            if (count <= 0)
                return;

            ChainChoice choice;
            choice.sourceMarkerId = sourceMarkerId;
            choice.scope = scope;
            choice.label = originLabel.isNotEmpty() ? originLabel + " - "
                                                          + chainChoiceLabel (scope, count)
                                                    : chainChoiceLabel (scope, count);
            choices.push_back (std::move (choice));
        };

        std::vector<int> trackIndices;
        std::vector<int> trackCounts;

        for (auto& entry : recipe.plugins)
        {
            const auto found = std::find (trackIndices.begin(), trackIndices.end(),
                                          entry.trackIndex);

            if (found == trackIndices.end())
            {
                trackIndices.push_back (entry.trackIndex);
                trackCounts.push_back (1);
            }
            else
            {
                ++trackCounts[(size_t) (found - trackIndices.begin())];
            }
        }

        for (size_t i = 0; i < trackIndices.size(); ++i)
            add (plugintransfer::ScopeAddress::forTrack (trackIndices[i]), trackCounts[i]);

        for (auto& bus : recipe.buses)
            add (plugintransfer::ScopeAddress::forBus (bus.name), (int) bus.plugins.size());

        add (plugintransfer::ScopeAddress::forMaster(), (int) recipe.masterPlugins.size());

        std::vector<juce::String> clipKeys;
        std::vector<plugintransfer::ScopeAddress> clipScopes;
        std::vector<int> clipCounts;

        for (auto& entry : recipe.clipPlugins)
        {
            const auto key = juce::String (entry.trackIndex) + "/" + entry.clipId;
            const auto found = std::find (clipKeys.begin(), clipKeys.end(), key);

            if (found == clipKeys.end())
            {
                clipKeys.push_back (key);
                clipScopes.push_back (
                    plugintransfer::ScopeAddress::forClip (entry.trackIndex, entry.clipId));
                clipCounts.push_back (1);
            }
            else
            {
                ++clipCounts[(size_t) (found - clipKeys.begin())];
            }
        }

        for (size_t i = 0; i < clipScopes.size(); ++i)
            add (clipScopes[i], clipCounts[i]);

        return choices;
    }

    //==============================================================================
    // Region targets (the same label-prefix group rule as `pasteSceneToGroup`)
    struct SceneRegionInfo
    {
        int markerId = 0;
        juce::String label;
        bool hasScene = false;
    };

    struct TargetChoice
    {
        int markerId = 0;
        juce::String label;
    };

    /** Regions in the SAME group as `sourceMarkerId` that carry a scene; the source
        region itself is excluded. Regions without a scene are never offered (the
        apply never creates scenes implicitly). */
    inline std::vector<TargetChoice> sameGroupTargets (
        const std::vector<SceneRegionInfo>& regions, int sourceMarkerId)
    {
        juce::String sourceLabel;

        for (auto& region : regions)
            if (region.markerId == sourceMarkerId)
            {
                sourceLabel = region.label;
                break;
            }

        const auto groupKey = mixscene::regionGroupKey (sourceLabel);

        if (groupKey.isEmpty())
            return {};

        std::vector<TargetChoice> targets;

        for (auto& region : regions)
        {
            if (region.markerId == sourceMarkerId || ! region.hasScene)
                continue;

            if (mixscene::regionGroupKey (region.label) == groupKey)
                targets.push_back ({ region.markerId, region.label });
        }

        return targets;
    }

    /** Every other region carrying a scene (targets for "Apply chain to selected
        regions..." — the operator then ticks the ones wanted; the source region is
        excluded). */
    inline std::vector<TargetChoice> otherSceneRegions (
        const std::vector<SceneRegionInfo>& regions, int sourceMarkerId)
    {
        std::vector<TargetChoice> targets;

        for (auto& region : regions)
        {
            if (region.markerId == sourceMarkerId || ! region.hasScene)
                continue;

            targets.push_back ({ region.markerId, region.label });
        }

        return targets;
    }

    //==============================================================================
    // Status / report strings
    inline juce::String copiedSettingsStatus (const juce::String& name)
    {
        return tr (TextKey::Fx_CopiedSettings, { { "name", name } });
    }

    inline juce::String copiedChainStatus (const juce::String& name)
    {
        return tr (TextKey::Fx_CopiedChain, { { "name", name } });
    }

    inline juce::String pastedSettingsStatus (const juce::String& name)
    {
        return tr (TextKey::Fx_PastedSettings, { { "name", name } });
    }

    inline juce::String pastedChainStatus (const juce::String& name)
    {
        return tr (TextKey::Fx_PastedChain, { { "name", name } });
    }

    inline juce::String copyFailedStatus (const juce::String& error)
    {
        return tr (TextKey::Fx_CopyFailed, { { "error", localizeEngineMessage (error) } });
    }

    inline juce::String pasteFailedStatus (const juce::String& error)
    {
        return tr (TextKey::Fx_PasteFailed, { { "error", localizeEngineMessage (error) } });
    }

    inline juce::String noClipboardStatus()
    {
        return tr (TextKey::Fx_NoClipboard);
    }

    /** Middle-dot status separator without a non-ASCII source literal. */
    inline juce::String statusSeparator()
    {
        const auto dot = juce::String::charToString ((juce::juce_wchar) 0x00B7);
        return juce::String (" ") + dot + " ";
    }

    /** Successful operation with warnings: secondary status base + ` · `
        `Marker_ApplySkipped {n}`; the full list belongs in the status tooltip. */
    inline juce::String warningStatus (const juce::String& base,
                                       const juce::StringArray& warnings)
    {
        if (warnings.isEmpty())
            return base;

        return base + statusSeparator()
               + tr (TextKey::Marker_ApplySkipped,
                     { { "n", juce::String ((int) warnings.size()) } });
    }

    inline juce::String warningsTooltip (const juce::StringArray& warnings)
    {
        return warnings.joinIntoString ("\n");
    }

    struct SceneApplyResult
    {
        bool chain = false;
        bool ok = true;
        int applied = 0;
        int skipped = 0;
        int incompatible = 0;
        juce::StringArray warnings;
        juce::String error;
    };

    inline juce::String sceneApplyStatus (const SceneApplyResult& result)
    {
        if (! result.ok)
            return tr (TextKey::Marker_ApplyFailed,
                       { { "error", localizeEngineMessage (result.error) } });

        auto text = tr (result.chain ? TextKey::Marker_ApplyChainDone
                                     : TextKey::Marker_ApplySettingsDone,
                        { { "n", juce::String (result.applied) } });

        const int problems = result.skipped > 0 ? result.skipped : result.incompatible;

        if (problems > 0)
            text << statusSeparator()
                 << tr (TextKey::Marker_ApplySkipped, { { "n", juce::String (problems) } });

        if (! result.warnings.isEmpty())
            text << statusSeparator() << localizeEngineMessage (result.warnings[0]);

        return text;
    }

    /** Markup dialog target preselection: "same group" ticks every listed target;
        "selected regions" ticks the Markup selection when it intersects the list,
        otherwise every target. */
    inline std::vector<bool> initialTargetSelection (const std::vector<TargetChoice>& targets,
                                                     int selectedMarkerId, bool chainMode)
    {
        std::vector<bool> selected (targets.size(), true);

        if (chainMode && selectedMarkerId != 0)
            for (size_t i = 0; i < targets.size(); ++i)
                selected[i] = targets[i].markerId == selectedMarkerId;

        return selected;
    }

    inline juce::String dialogTitle()     { return tr (TextKey::Marker_ApplyDialogTitle); }
    inline juce::String dialogHint()      { return tr (TextKey::Marker_ApplyDialogHint); }
    inline juce::String dialogEmpty()     { return tr (TextKey::Marker_ApplyDialogEmpty); }
}
