// raw-radio-studio — copy plugin settings / chains between mix recipes (pure).
//
// P1-5: the testable half of "Copy settings / Paste settings / Copy chain / Paste
// chain" and "Apply plugin settings / Apply chain to scenes". A recipe is the same
// strict MixRecipe v3 document used by scenes and CLI recipes; this header only
// rewrites parsed `Recipe` values and reports what was skipped/incompatible — the
// caller validates through the strict parser before writing anything.
//
// Semantics (owner decisions, PLAN_STUDIO_LEVEL.md §2 P1-5):
//   * single plugin settings = builtin type id + params, or external vendor/name +
//     state + effective `enabled`. `optional` is NEVER transferred (the target keeps
//     its own optional flag);
//   * a single plugin matches the target scope by builtin type id / external
//     (vendor, name); no match is reported as `skipped`/`incompatible` (never silent);
//   * a chain is the list of builtin + external PluginRef entries of a scope
//     (track / bus / master / clip); applying it REPLACES the target scope's chain
//     and (when requested) marks the recipe `pluginsExact: true` (v3 exact scene).
//
// Pure: juce_core + MixRecipe.h only; no engine, no GUI. Unit-tested in test_studio.

#pragma once

#include "MixRecipe.h"

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

namespace rrs::plugintransfer
{
    /** Which part of a recipe the transfer addresses (1-based track numbers, like
        every MixRecipe field). */
    struct ScopeAddress
    {
        enum class Kind
        {
            track,
            bus,
            master,
            clip
        };

        Kind kind = Kind::track;
        int trackIndex = 1;     ///< track / clip: 1-based audio track number
        juce::String busName;   ///< bus: `buses[].name`
        juce::String clipId;    ///< clip: `clipPlugins[].clipId`

        static ScopeAddress forTrack (int trackNumber)
        {
            ScopeAddress s;
            s.kind = Kind::track;
            s.trackIndex = trackNumber;
            return s;
        }

        static ScopeAddress forBus (const juce::String& name)
        {
            ScopeAddress s;
            s.kind = Kind::bus;
            s.busName = name;
            return s;
        }

        static ScopeAddress forMaster()
        {
            ScopeAddress s;
            s.kind = Kind::master;
            return s;
        }

        static ScopeAddress forClip (int trackNumber, const juce::String& id)
        {
            ScopeAddress s;
            s.kind = Kind::clip;
            s.trackIndex = trackNumber;
            s.clipId = id;
            return s;
        }
    };

    /** Identifies the source plugin in a recipe scope. */
    struct PluginSelector
    {
        ScopeAddress scope;
        bool builtin = true;
        juce::String typeId;    ///< builtin: stable studio id ("eq", "reverb", ...)
        juce::String vendor;    ///< external: exact manufacturer
        juce::String name;      ///< external: exact plugin name
        int ordinal = -1;       ///< external: exact ordinal, or -1 = first identity
    };

    /** Extracted single-plugin settings (no `optional`). */
    struct PluginSettings
    {
        ScopeAddress sourceScope;
        bool builtin = true;
        juce::String typeId;
        juce::String vendor;
        juce::String name;
        std::vector<std::pair<juce::String, double>> params;
        juce::String state;
        std::optional<bool> enabled;
        bool sourceExact = false;
    };

    /** What one transfer did; warnings never include silent skips. */
    struct TransferReport
    {
        bool changed = false;
        int applied = 0;
        int skipped = 0;
        int incompatible = 0;
        juce::StringArray warnings;
    };

    namespace detail
    {
        inline std::vector<mixrecipe::PluginRef*> scopeRefs (mixrecipe::Recipe& recipe,
                                                             const ScopeAddress& scope)
        {
            std::vector<mixrecipe::PluginRef*> refs;

            switch (scope.kind)
            {
                case ScopeAddress::Kind::track:
                    for (auto& entry : recipe.plugins)
                        if (entry.trackIndex == scope.trackIndex)
                            refs.push_back (&entry.plugin);
                    break;

                case ScopeAddress::Kind::bus:
                    for (auto& bus : recipe.buses)
                        if (bus.name.trim() == scope.busName.trim())
                            for (auto& ref : bus.plugins)
                                refs.push_back (&ref);
                    break;

                case ScopeAddress::Kind::master:
                    for (auto& ref : recipe.masterPlugins)
                        refs.push_back (&ref);
                    break;

                case ScopeAddress::Kind::clip:
                    for (auto& entry : recipe.clipPlugins)
                        if (entry.trackIndex == scope.trackIndex
                            && entry.clipId == scope.clipId)
                            refs.push_back (&entry.plugin);
                    break;
            }

            return refs;
        }

        inline std::vector<const mixrecipe::PluginRef*> constScopeRefs (
            const mixrecipe::Recipe& recipe, const ScopeAddress& scope)
        {
            std::vector<const mixrecipe::PluginRef*> refs;

            switch (scope.kind)
            {
                case ScopeAddress::Kind::track:
                    for (auto& entry : recipe.plugins)
                        if (entry.trackIndex == scope.trackIndex)
                            refs.push_back (&entry.plugin);
                    break;

                case ScopeAddress::Kind::bus:
                    for (auto& bus : recipe.buses)
                        if (bus.name.trim() == scope.busName.trim())
                            for (auto& ref : bus.plugins)
                                refs.push_back (&ref);
                    break;

                case ScopeAddress::Kind::master:
                    for (auto& ref : recipe.masterPlugins)
                        refs.push_back (&ref);
                    break;

                case ScopeAddress::Kind::clip:
                    for (auto& entry : recipe.clipPlugins)
                        if (entry.trackIndex == scope.trackIndex
                            && entry.clipId == scope.clipId)
                            refs.push_back (&entry.plugin);
                    break;
            }

            return refs;
        }

        inline juce::String scopeLabel (const ScopeAddress& scope)
        {
            switch (scope.kind)
            {
                case ScopeAddress::Kind::track:
                    return "track " + juce::String (scope.trackIndex);
                case ScopeAddress::Kind::bus:
                    return "bus \"" + scope.busName + "\"";
                case ScopeAddress::Kind::master:
                    return "master";
                case ScopeAddress::Kind::clip:
                    return "clip \"" + scope.clipId + "\" on track "
                           + juce::String (scope.trackIndex);
            }

            return {};
        }

        /** Replaces the target plugin's bypass flag from the settings.
            Sparse source + absent `enabled` = not specified (leave the target alone).
            Exact source + absent `enabled` = enabled (true), so a sparse target that
            left the flag absent MUST get an explicit `true` to re-enable the plugin
            (its absence means "do not touch"). Returns true when the target changed. */
        inline bool replaceEnabled (mixrecipe::PluginRef& target,
                                    const PluginSettings& settings, bool targetExact)
        {
            if (! settings.enabled.has_value() && ! settings.sourceExact)
                return false;

            const bool sourceEnabled = settings.enabled.value_or (true);
            std::optional<bool> desired;

            if (targetExact)
            {
                // Exact snapshot: absence means enabled -> keep it minimal.
                if (! sourceEnabled)
                    desired = false;
            }
            else
            {
                // Sparse target: explicit true/false is required to apply/re-enable.
                desired = sourceEnabled;
            }

            const bool same = target.enabled.has_value() == desired.has_value()
                              && (! desired.has_value()
                                  || *target.enabled == *desired);

            if (same)
                return false;

            target.enabled = desired;
            return true;
        }
    }

    /** Extracts the settings of the plugin selected in `recipe`'s scope. Returns
        nullopt + `error` when no such plugin exists (never silently empty). */
    inline std::optional<PluginSettings> extractPluginSettings (const mixrecipe::Recipe& recipe,
                                                               const PluginSelector& selector,
                                                               juce::String* error = nullptr)
    {
        if (error != nullptr)
            error->clear();

        const auto refs = detail::constScopeRefs (recipe, selector.scope);

        const mixrecipe::PluginRef* found = nullptr;

        if (selector.builtin)
        {
            for (auto* ref : refs)
                if (ref->isBuiltin() && ref->builtin == selector.typeId.trim())
                {
                    found = ref;
                    break;
                }
        }
        else
        {
            for (auto* ref : refs)
                if (! ref->isBuiltin() && ref->vendor.trim() == selector.vendor.trim()
                    && ref->name.trim() == selector.name.trim()
                    && (selector.ordinal < 0 || ref->ordinal.value == selector.ordinal))
                {
                    found = ref;
                    break;
                }

            if (found == nullptr && selector.ordinal >= 0)
                for (auto* ref : refs)
                    if (! ref->isBuiltin() && ref->vendor.trim() == selector.vendor.trim()
                        && ref->name.trim() == selector.name.trim())
                    {
                        found = ref;
                        break;
                    }
        }

        if (found == nullptr)
        {
            if (error != nullptr)
                *error = selector.builtin
                             ? "built-in \"" + selector.typeId + "\" not found in "
                                   + detail::scopeLabel (selector.scope)
                             : "external plugin \"" + selector.vendor + " / "
                                   + selector.name + "\" not found in "
                                   + detail::scopeLabel (selector.scope);
            return std::nullopt;
        }

        PluginSettings settings;
        settings.sourceScope = selector.scope;
        settings.builtin = found->isBuiltin();
        settings.typeId = found->builtin;
        settings.vendor = found->vendor;
        settings.name = found->name;
        settings.params = found->params;
        settings.state = found->state;
        settings.enabled = found->enabled;
        settings.sourceExact = recipe.pluginsExact;
        return settings;
    }

    /** Applies extracted settings to the matching plugin in the target scope. A
        missing/incompatible plugin is reported as skipped/incompatible and the target
        is NOT changed. `optional` on the target is preserved. */
    inline TransferReport applyPluginSettings (mixrecipe::Recipe& target,
                                               const PluginSettings& settings,
                                               const ScopeAddress& targetScope)
    {
        TransferReport report;
        const auto refs = detail::scopeRefs (target, targetScope);
        mixrecipe::PluginRef* match = nullptr;

        if (settings.builtin)
        {
            for (auto* ref : refs)
                if (ref->isBuiltin() && ref->builtin == settings.typeId)
                {
                    match = ref;
                    break;
                }

            if (match == nullptr)
            {
                ++report.skipped;
                ++report.incompatible;
                report.warnings.add ("skipped: incompatible plugin - no built-in \""
                                     + settings.typeId + "\" in "
                                     + detail::scopeLabel (targetScope));
                return report;
            }
        }
        else
        {
            for (auto* ref : refs)
                if (! ref->isBuiltin() && ref->vendor.trim() == settings.vendor.trim()
                    && ref->name.trim() == settings.name.trim())
                {
                    match = ref;
                    break;
                }

            if (match == nullptr)
            {
                ++report.skipped;
                ++report.incompatible;
                report.warnings.add ("skipped: incompatible plugin - no external \""
                                     + settings.vendor + " / " + settings.name
                                     + "\" in " + detail::scopeLabel (targetScope));
                return report;
            }
        }

        bool changed = false;

        if (settings.builtin)
        {
            // Sparse source without params carries no parameter data: do not wipe
            // the target's parameters with an empty list.
            if (! settings.params.empty() && match->params != settings.params)
            {
                match->params = settings.params;
                changed = true;
            }

            // `optional` is never transferred: keep the target's own flag.
        }
        else
        {
            // Same rule for external state: empty state in a sparse source is
            // "not carried", not "clear the plugin state".
            if (settings.state.isNotEmpty() && match->state != settings.state)
            {
                match->state = settings.state;
                changed = true;
            }
        }

        if (detail::replaceEnabled (*match, settings, target.pluginsExact))
            changed = true;

        const bool hasTransferableData =
            (settings.builtin ? ! settings.params.empty() : settings.state.isNotEmpty())
            || settings.enabled.has_value() || settings.sourceExact;

        if (! hasTransferableData)
        {
            ++report.skipped;
            ++report.incompatible;
            report.warnings.add ("skipped: incompatible - no transferable settings for "
                                 + detail::scopeLabel (targetScope));
            return report;
        }

        report.changed = changed;
        report.applied = changed ? 1 : 0;
        return report;
    }

    /** Extracts one scope's chain (builtin + external entries, in recipe order). */
    inline std::optional<std::vector<mixrecipe::PluginRef>> extractChain (
        const mixrecipe::Recipe& recipe, const ScopeAddress& scope,
        juce::String* error = nullptr)
    {
        if (error != nullptr)
            error->clear();

        const auto refs = detail::constScopeRefs (recipe, scope);
        std::vector<mixrecipe::PluginRef> chain;
        chain.reserve (refs.size());

        for (auto* ref : refs)
            chain.push_back (*ref);

        if (chain.empty())
        {
            if (error != nullptr)
                *error = "the source scope " + detail::scopeLabel (scope) + " has no plugins";
            return std::nullopt;
        }

        return chain;
    }

    /** Validates a transferred recipe through the strict scene parser before any
        write (returns false + `error` on a broken/empty document). */
    inline bool validateRecipe (const mixrecipe::Recipe& recipe, int numAudioTracks,
                                juce::String& error)
    {
        const auto json = mixrecipe::toJson (recipe);

        if (json.trim().isEmpty())
        {
            error = "the resulting recipe is empty";
            return false;
        }

        mixrecipe::Recipe parsed;
        return mixrecipe::parseScene (json, numAudioTracks, parsed, error);
    }

    /** Replaces the target scope's chain with `chain`. For a target bus that the
        recipe does not name, the transfer is reported skipped/incompatible (the bus
        list stays sparse; never created silently). `exactChains` is allowed ONLY
        when BOTH the source and the target are complete exact snapshots
        (`pluginsExact == true`); otherwise the transfer is skipped/incompatible with
        a warning and the target (including its exact flag) is NOT mutated. */
    inline TransferReport applyChain (mixrecipe::Recipe& target, const ScopeAddress& targetScope,
                                      const std::vector<mixrecipe::PluginRef>& chain,
                                      bool sourceExact, bool exactChains, int numAudioTracks,
                                      juce::String* error = nullptr)
    {
        TransferReport report;

        if (error != nullptr)
            error->clear();

        if (exactChains && (! sourceExact || ! target.pluginsExact))
        {
            ++report.skipped;
            ++report.incompatible;
            report.warnings.add (
                juce::String ("skipped: incompatible exact chain transfer - ")
                + (! sourceExact ? "the source chain is a sparse snapshot"
                                 : "the target scene is sparse")
                + " (exact chains require pluginsExact in both source and target)");
            return report;
        }

        if (chain.empty())
        {
            if (error != nullptr)
                *error = "the source chain is empty";
            return report;
        }

        switch (targetScope.kind)
        {
            case ScopeAddress::Kind::track:
            {
                if (targetScope.trackIndex < 1 || targetScope.trackIndex > numAudioTracks)
                {
                    if (error != nullptr)
                        *error = "track " + juce::String (targetScope.trackIndex)
                                 + " is outside 1 .. " + juce::String (numAudioTracks);
                    return report;
                }

                std::vector<mixrecipe::TrackPluginEntry> rebuilt;
                bool inserted = false;

                for (auto& entry : target.plugins)
                {
                    if (entry.trackIndex != targetScope.trackIndex)
                    {
                        rebuilt.push_back (entry);
                        continue;
                    }

                    if (! inserted)
                    {
                        for (auto ref : chain)
                            rebuilt.push_back ({ targetScope.trackIndex, ref });
                        inserted = true;
                    }
                }

                if (! inserted)
                    for (auto ref : chain)
                        rebuilt.push_back ({ targetScope.trackIndex, ref });

                target.plugins = std::move (rebuilt);
                break;
            }

            case ScopeAddress::Kind::bus:
            {
                mixrecipe::BusEntry* bus = nullptr;

                for (auto& candidate : target.buses)
                    if (candidate.name.trim() == targetScope.busName.trim())
                    {
                        bus = &candidate;
                        break;
                    }

                if (bus == nullptr)
                {
                    ++report.skipped;
                    ++report.incompatible;
                    report.warnings.add ("skipped: incompatible bus \"" + targetScope.busName
                                         + "\" is not defined in the target recipe");
                    return report;
                }

                bus->plugins.clear();

                for (auto ref : chain)
                    bus->plugins.push_back (ref);
                break;
            }

            case ScopeAddress::Kind::master:
                target.masterPlugins.clear();

                for (auto ref : chain)
                    target.masterPlugins.push_back (ref);
                break;

            case ScopeAddress::Kind::clip:
            {
                if (targetScope.trackIndex < 1 || targetScope.trackIndex > numAudioTracks)
                {
                    if (error != nullptr)
                        *error = "track " + juce::String (targetScope.trackIndex)
                                 + " is outside 1 .. " + juce::String (numAudioTracks);
                    return report;
                }

                target.clipPlugins.erase (
                    std::remove_if (target.clipPlugins.begin(), target.clipPlugins.end(),
                                    [&] (const mixrecipe::ClipPluginEntry& entry)
                                    {
                                        return entry.trackIndex == targetScope.trackIndex
                                               && entry.clipId == targetScope.clipId;
                                    }),
                    target.clipPlugins.end());

                for (auto ref : chain)
                    target.clipPlugins.push_back (
                        { targetScope.trackIndex, targetScope.clipId, ref });
                break;
            }
        }

        // The target already is an exact snapshot (checked above); never flip a
        // sparse target to exact implicitly.
        report.applied = 1;
        report.changed = true;
        return report;
    }
}
