// raw-radio-studio — apply a JSON mix recipe (see MixRecipeApply.h).

#include "MixRecipeApply.h"

#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <set>

#include "studio/AutomationCurveMatch.h"
#include "studio/PluginAutomationTarget.h"
#include "studio/PluginHost.h"
#include "studio/Session.h"

namespace rrs::mixrecipe
{
    namespace
    {
        juce::String quoted (const juce::String& text)
        {
            return "\"" + text + "\"";
        }

        /** The scanned plugin with EXACTLY this vendor + name (trimmed).
            Recipes are strict: the shared identity helper runs case-sensitive. */
        std::optional<juce::PluginDescription> findKnownPlugin (PluginHost& host,
                                                                const PluginRef& reference)
        {
            for (auto& description : host.getKnownPlugins ({}, PluginHost::PluginFilter::all))
                if (pluginparam::sameExternalIdentity (description.manufacturerName,
                                                       description.name, reference.vendor,
                                                       reference.name,
                                                       /*caseSensitive*/ true))
                    return description;

            return std::nullopt;
        }

        /** Positional index of the cue bus named `name`, or -1 (the idempotency key). */
        int findBus (Session& session, const juce::String& name)
        {
            for (int i = 0; i < session.getNumCueMixes(); ++i)
                if (session.getCueMix (i).name == name)
                    return i;

            return -1;
        }

        bool sameBlock (const juce::MemoryBlock& a, const juce::MemoryBlock& b)
        {
            return a.getSize() == b.getSize()
                   && (a.getSize() == 0
                       || std::memcmp (a.getData(), b.getData(), a.getSize()) == 0);
        }

        /** v4 (P2-1c): converts recipe curve points to the Session/engine point form
            (parameter units: dB for Volume, native pan -1..+1 for Pan). */
        std::vector<Session::AutomationPoint> toVolumeCurve (
            const std::vector<AutomationPoint>& points)
        {
            std::vector<Session::AutomationPoint> out;
            out.reserve (points.size());

            for (auto& point : points)
                out.push_back ({ point.timeSeconds, (float) point.gainDb, (float) point.curve });

            return out;
        }

        std::vector<Session::AutomationPoint> toPanCurve (
            const std::vector<PanAutomationPoint>& points)
        {
            std::vector<Session::AutomationPoint> out;
            out.reserve (points.size());

            for (auto& point : points)
                out.push_back ({ point.timeSeconds, (float) point.pan, (float) point.curve });

            return out;
        }

        /** Curve equality used for exact-snapshot idempotency and no-op clears:
            recipe tolerance `CurveTolerance::recipeNoOp` (1e-4 — wider than the
            Session API 1e-6 no-op tolerance). */
        bool sameCurve (const std::vector<Session::AutomationPoint>& current,
                        const std::vector<Session::AutomationPoint>& wanted)
        {
            return curvematch::curvesMatch (current, wanted,
                                            curvematch::CurveTolerance::recipeNoOp);
        }

        /** v5 (P2-2c): recipe plugin-automation points -> the Session/engine point
            form (normalized 0..1 values, same units as the P2-2a API). */
        std::vector<Session::PluginAutomationPoint> toPluginCurve (
            const std::vector<PluginAutomationPoint>& points)
        {
            std::vector<Session::PluginAutomationPoint> out;
            out.reserve (points.size());

            for (auto& point : points)
                out.push_back ({ point.timeSeconds, (float) point.value, (float) point.curve });

            return out;
        }

        /** Curve equality for plugin-parameter automation (normalized 0..1):
            the same recipe tolerance as `sameCurve`. */
        bool samePluginCurve (const std::vector<Session::PluginAutomationPoint>& current,
                              const std::vector<Session::PluginAutomationPoint>& wanted)
        {
            return curvematch::curvesMatch (current, wanted,
                                            curvematch::CurveTolerance::recipeNoOp);
        }
    }

    ScanOutcome ensurePluginsScanned (PluginHost& host, bool needed, int timeoutMs)
    {
        ScanOutcome outcome;
        outcome.timeoutMs = timeoutMs;

        if (! needed)
        {
            // No plugin in the recipe: do not start (or wait on) anything.
            outcome.found = host.getNumKnownPlugins();
            return outcome;
        }

        // Guard against a repeated scan in one process (e.g. the CLI headless-reopen
        // pre-scan already completed, then `--apply-mix` asks for a scan again). Only a
        // scan that ran to its natural end counts: a non-empty list after a PARTIAL
        // (timed-out/cancelled) scan must not be mistaken for a completed one.
        if (host.hasCompletedScan())
        {
            // A scan already ran to its natural end in this process (even if it found
            // zero plugins): do not scan again on every call.
            outcome.found = host.getNumKnownPlugins();
            outcome.result = ScanResult::completed;
            return outcome;
        }

        if (timeoutMs <= 0)
        {
            // A budget that cannot cover the wait: report the miss instead of leaving a
            // probe thread behind. (This is also the deterministic timeout path in tests.)
            outcome.result = ScanResult::timedOut;
            outcome.found = host.getNumKnownPlugins();
            return outcome;
        }

        host.startScan (/*rescanExisting*/ false);

        const auto deadline = juce::Time::getMillisecondCounterHiRes() + (double) timeoutMs;

        // The scanner reports through the message loop; pumping it is exactly how the
        // offline render waits, so a headless run and the GUI wait the same way.
        while (host.isScanning() && juce::Time::getMillisecondCounterHiRes() < deadline)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

        outcome.found = host.getNumKnownPlugins();

        if (host.isScanning())
        {
            // The run is about to resolve plugins (and then exit): do not leave a probe
            // in flight. Whatever was found so far stays usable.
            host.cancelScan();

            // `cancelScan` is COOPERATIVE — the worker can still be appending to the
            // known list while we read it. Give it a bounded grace period (pumping the
            // same loop) before the list is consulted. A quit request ends the wait at
            // once (the loop returns false and stops dispatching).
            const auto grace = juce::Time::getMillisecondCounterHiRes() + 2000.0;
            bool quitting = false;

            while (host.isScanning() && juce::Time::getMillisecondCounterHiRes() < grace)
                if (! juce::MessageManager::getInstance()->runDispatchLoopUntil (20))
                {
                    quitting = true;
                    break;
                }

            outcome.result = ScanResult::timedOut;

            if (quitting || host.isScanning())
            {
                // Still writing (or shutting down): do NOT read the list while the
                // scanner may be mutating it. Report "unknown" and let the recipe's
                // `optional` decision speak.
                outcome.found = 0;
                outcome.warnings.add (quitting
                                          ? "warning: the plugin scan was cancelled by a quit"
                                          : "warning: the plugin scan could not be stopped; "
                                            "the plugin list is unknown");
                return outcome;
            }

            outcome.found = host.getNumKnownPlugins();
            return outcome;
        }

        outcome.result = ScanResult::completed;
        return outcome;
    }

    Outcome apply (Session& session, const Recipe& recipeIn, PluginHost& host,
                   ApplyOptions options)
    {
        Outcome outcome;

        if (session.getEdit() == nullptr)
        {
            outcome.errors.add ("error: no session is open");
            return outcome;
        }

        // A transient monitoring bypass is not mix data: lift it before resolving or
        // applying a recipe/scene so the edit's real enabled state is what is compared.
        if (session.isMonitoringBypassActive())
            session.clearMonitoringBypass();

        // Normalise implicit (unspecified) ordinals sequentially per scope; a copy
        // keeps the caller's const recipe untouched and `specified` stays false.
        Recipe recipe = recipeIn;
        assignImplicitOrdinals (recipe);

        const auto numTracks = session.getNumAudioTracks();

        //==============================================================================
        // PHASE 1 - resolve every plugin, read-only.
        //
        // `createCueMix`, `setTrackOutputToDefault`, `insertPlugin` and
        // `insertMasterPlugin` SAVE the project themselves, so a required plugin
        // discovered missing half way through would already have written the faders.
        // Resolution and validation happen first for that reason: a miss here returns
        // before the first Session call.
        struct PluginPlan
        {
            enum class Target
            {
                track,
                busReturn,
                master,
                clip
            };

            Target target = Target::track;
            int trackIndex = 0;   ///< Target::track / Target::clip
            int busIndex = 0;     ///< Target::busReturn (into `recipe.buses`)
            juce::String clipId;  ///< Target::clip
            PluginRef reference;
            juce::String where;
            std::optional<juce::PluginDescription> description;   ///< external only
            juce::String builtinTypeId;                           ///< built-in only
            std::vector<std::pair<juce::String, float>> params;   ///< resolved ids
            bool hasState = false;                                ///< external state decoded
            juce::MemoryBlock stateBytes;
            bool skipState = false;                               ///< missing optional plugin in chain
            bool scanWarningAdded = false;
            bool scanMissingReported = false;
            bool alreadyThere = false;
            bool exactInsert = false;  ///< phase-1 exact simulation: this entry inserts
            bool capacitySkip = false; ///< optional entry skipped by the clip capacity plan
        };

        std::vector<PluginPlan> pluginPlans;
        std::set<juce::String> seenExternalSlots;
        bool clipBuiltinChanged = false;
        bool enabledChanged = false;
        bool clipEditsChanged = false;
        bool exactFormChanged = false;
        bool builtinParamsChanged = false;
        bool automationChanged = false;
        bool pluginAutomationChanged = false;   ///< v5 (P2-2c): pluginAutomation[] changed

        // P1-3 exact chain reconciliation (read-only phase-1 plan + phase-2 apply).
        struct ExactDesired
        {
            PluginPlan* plan = nullptr;
            bool matched = false;
            bool insert = false;
            bool skip = false;   // optional unavailable / clip capacity
        };

        struct ExactScope
        {
            enum class Kind { track, busReturn, master, clip };
            Kind kind = Kind::track;
            int trackIndex = -1;
            int busIndex = -1;
            juce::String clipId;
            int clipIndex = -1;
            std::vector<int> removeExternals;   // current external ordinals (descending)
            std::vector<int> removeBuiltins;    // current builtin indices (descending)
            std::vector<ExactDesired> builtins; // recipe order
            std::vector<ExactDesired> externals;// stable ordinal order
        };

        std::vector<ExactScope> exactScopes;

        struct ClipEditPlan
        {
            int trackIndex = -1;
            juce::String clipId;
            int clipIndex = -1;
            mixrecipe::ClipEditEntry entry;
        };

        std::vector<ClipEditPlan> clipEditPlans;

        auto findParameter = [] (const std::vector<Session::BuiltinParameterInfo>& catalogue,
                                 const juce::String& key)
            -> const Session::BuiltinParameterInfo*
        {
            for (auto& info : catalogue)
                if (info.paramID.equalsIgnoreCase (key) || info.name.equalsIgnoreCase (key))
                    return &info;

            return nullptr;
        };

        auto scopeIdentities = [&] (const PluginPlan& plan)
            -> std::vector<Session::PluginIdentity>
        {
            if (plan.target == PluginPlan::Target::master)
                return session.getMasterPlugins();

            if (plan.target == PluginPlan::Target::clip)
            {
                const auto clipIndex = session.findClipIndexById (plan.trackIndex,
                                                                  plan.clipId);
                return clipIndex >= 0 ? session.getClipPlugins (plan.trackIndex, clipIndex)
                                      : std::vector<Session::PluginIdentity> {};
            }

            if (plan.target == PluginPlan::Target::track)
                return session.getTrackPlugins (plan.trackIndex);

            if (plan.busIndex < 0 || plan.busIndex >= (int) recipe.buses.size())
                return {};

            const auto cue = findBus (session, recipe.buses[(size_t) plan.busIndex].name);

            if (cue < 0)
                return {};

            const auto returnTrack = session.getCueMix (cue).returnTrackIndex;
            return returnTrack >= 0 ? session.getTrackPlugins (returnTrack)
                                    : std::vector<Session::PluginIdentity> {};
        };

        auto earlierSameIdentityFor = [&] (const PluginPlan& plan) -> bool
        {
            std::vector<const PluginRef*> refs;

            if (plan.target == PluginPlan::Target::master)
            {
                for (auto& other : recipe.masterPlugins)
                    refs.push_back (&other);
            }
            else if (plan.target == PluginPlan::Target::clip)
            {
                for (auto& entry : recipe.clipPlugins)
                    if (entry.trackIndex == plan.trackIndex + 1
                        && entry.clipId == plan.clipId)
                        refs.push_back (&entry.plugin);
            }
            else if (plan.target == PluginPlan::Target::busReturn)
            {
                if (plan.busIndex >= 0 && plan.busIndex < (int) recipe.buses.size())
                    for (auto& other : recipe.buses[(size_t) plan.busIndex].plugins)
                        refs.push_back (&other);
            }
            else
            {
                for (auto& entry : recipe.plugins)
                    if (entry.trackIndex == plan.trackIndex + 1)
                        refs.push_back (&entry.plugin);
            }

            return hasEarlierSameExternalIdentity (refs, plan.reference);
        };

        auto planPlugin = [&] (PluginPlan plan)
        {
            if (plan.reference.isBuiltin())
            {
                if (plan.reference.ordinal.specified)
                {
                    outcome.errors.add ("error: " + plan.where
                                        + ": ordinal only applies to an external plugin");
                    return;
                }

                if (plan.reference.state.isNotEmpty())
                {
                    outcome.errors.add ("error: " + plan.where
                                        + ": state only applies to an external plugin");
                    return;
                }

                plan.builtinTypeId = plan.reference.builtin;

                // A hand-built Recipe may bypass the parser: refuse an unknown type with
                // the list of what exists (the parser says the same).
                if (rrs::builtin::find (plan.builtinTypeId) == nullptr)
                {
                    outcome.errors.add ("error: " + plan.where + ": unknown built-in "
                                        + quoted (plan.builtinTypeId) + " (available: "
                                        + rrs::builtin::availableIds() + ")");
                    return;
                }

                // Validate `params` against the TYPE's own catalogue (a scratch instance,
                // nothing inserted): a typo, a wrong type or an out-of-range value fails
                // BEFORE the first mutation - the same rule as a missing plugin.
                const auto catalogue = session.getBuiltinEffectParameters (plan.builtinTypeId);

                if (catalogue.empty() && ! plan.reference.params.empty())
                    outcome.errors.add ("error: " + plan.where + ": built-in "
                                        + quoted (plan.builtinTypeId)
                                        + " reports no parameters");

                for (auto& [key, value] : plan.reference.params)
                {
                    const auto* info = findParameter (catalogue, key);

                    if (info == nullptr)
                    {
                        outcome.errors.add ("error: " + plan.where + ".params: unknown parameter "
                                            + quoted (key) + " for built-in "
                                            + quoted (plan.builtinTypeId));
                        continue;
                    }

                    if (value < (double) info->minValue || value > (double) info->maxValue)
                    {
                        outcome.errors.add ("error: " + plan.where + ".params." + key + ": "
                                            + juce::String (value, 4) + " is outside "
                                            + juce::String (info->minValue, 4) + " .. "
                                            + juce::String (info->maxValue, 4));
                        continue;
                    }

                    plan.params.emplace_back (info->paramID, (float) value);
                }

                // Built-in presence: by type id (existing behaviour).
                if (plan.target == PluginPlan::Target::master)
                {
                    for (auto& info : session.getMasterBuiltinPlugins())
                        if (info.typeId == plan.reference.builtin)
                            plan.alreadyThere = true;
                }
                else if (plan.target == PluginPlan::Target::clip)
                {
                    const auto clipIndex = session.findClipIndexById (plan.trackIndex,
                                                                      plan.clipId);

                    if (clipIndex >= 0)
                        for (auto& info : session.getClipBuiltinPlugins (plan.trackIndex,
                                                                         clipIndex))
                            if (info.typeId == plan.reference.builtin)
                                plan.alreadyThere = true;
                }
                else
                {
                    const auto trackIndex = plan.target == PluginPlan::Target::track
                                                ? plan.trackIndex
                                                : [&] ()
                    {
                        if (plan.busIndex < 0 || plan.busIndex >= (int) recipe.buses.size())
                            return -1;

                        const auto cue = findBus (session,
                                                  recipe.buses[(size_t) plan.busIndex].name);
                        return cue >= 0 ? session.getCueMix (cue).returnTrackIndex : -1;
                    }();

                    if (trackIndex >= 0)
                        for (auto& info : session.getTrackBuiltinPlugins (trackIndex))
                            if (info.typeId == plan.reference.builtin)
                                plan.alreadyThere = true;
                }

                plan.exactInsert = ! plan.alreadyThere;
                pluginPlans.push_back (std::move (plan));
                return;
            }

            // --- external (hosted) plugin ----------------------------------------
            if (! plan.reference.params.empty())
            {
                outcome.errors.add ("error: " + plan.where
                                    + ": only a built-in effect takes params");
                return;
            }

            if (plan.reference.ordinal.value < 0)
            {
                outcome.errors.add ("error: " + plan.where
                                    + ": ordinal must be a non-negative integer");
                return;
            }

            if (recipe.version == 1
                && (plan.reference.ordinal.specified || plan.reference.state.isNotEmpty()))
            {
                outcome.errors.add ("error: " + plan.where
                                    + ": ordinal/state require version 2");
                return;
            }

            if (plan.reference.state.isNotEmpty())
            {
                juce::String stateError;

                if (! decodePluginStateBase64 (plan.reference.state, plan.stateBytes,
                                               stateError))
                {
                    outcome.errors.add ("error: " + plan.where + ".state: " + stateError);
                    return;
                }

                plan.hasState = true;
            }

            const auto identities = scopeIdentities (plan);
            const auto exact = findExternalExact (identities, plan.reference);
            const auto any = findExternalIdentity (identities, plan.reference);

            auto checkMissing = [&] (int index) -> bool
            {
                if (index < 0)
                    return false;

                auto missing = false;

                for (auto& identity : identities)
                    if (identity.index == index)
                    {
                        missing = identity.missing;
                        break;
                    }

                if (! missing)
                    return false;

                const auto message = plan.where + ": plugin "
                                     + quoted (plan.reference.vendor) + " / "
                                     + quoted (plan.reference.name)
                                     + " is missing in the chain";

                if (plan.reference.optional)
                {
                    outcome.warnings.add ("warning: " + message + " (state skipped)");
                    plan.skipState = true;
                }
                else
                {
                    outcome.errors.add ("error: " + message);
                }

                return true;
            };

            if (exact >= 0)
            {
                checkMissing (exact);
                plan.alreadyThere = true;
                pluginPlans.push_back (std::move (plan));
                return;
            }

            const auto earlierSameIdentity = earlierSameIdentityFor (plan);
            const auto expectsInsert = externalEntryExpectsInsert (
                identities, plan.reference, earlierSameIdentity);

            if (expectsInsert)
            {
                plan.description = findKnownPlugin (host, plan.reference);

                if (! plan.description.has_value())
                {
                    const auto message = plan.where + ": plugin "
                                         + quoted (plan.reference.vendor) + " / "
                                         + quoted (plan.reference.name)
                                         + " is not in the scanned list";

                    (plan.reference.optional ? outcome.warnings : outcome.errors)
                        .add ((plan.reference.optional ? "warning: " : "error: ") + message);
                    plan.scanWarningAdded = plan.reference.optional;
                    plan.scanMissingReported = true;
                }
            }
            else
            {
                // Conflict / hole: no insertion is expected; still honour the missing
                // policy for an identity that IS present in the chain.
                if (any >= 0)
                    checkMissing (any);
            }

            plan.alreadyThere = exact >= 0 || any >= 0;
            // `exactInsert` for clip scopes is decided by the exact phase-1 capacity
            // simulation below (it accounts for holes / repeated identities and the
            // actual clip plugin-list size). Other scopes do not need it.
            pluginPlans.push_back (std::move (plan));
        };

        auto slotDuplicate = [&] (const juce::String& scope, const PluginRef& reference,
                                  const juce::String& where) -> bool
        {
            if (reference.isBuiltin())
                return false;

            const auto key = externalDuplicateKey (scope, reference);

            if (seenExternalSlots.insert (key).second)
                return false;

            outcome.errors.add ("error: " + where
                                + ": duplicate external plugin in scope "
                                + quoted (scope) + " (same identity or explicit ordinal)");
            return true;
        };

        for (int i = 0; i < (int) recipe.plugins.size(); ++i)
        {
            const auto& entry = recipe.plugins[(size_t) i];
            const auto where = "plugins[" + juce::String (i) + "]";
            const auto trackIndex = entry.trackIndex - 1;

            if (trackIndex < 0 || trackIndex >= numTracks)
            {
                outcome.errors.add ("error: " + where + ": there is no track "
                                    + juce::String (entry.trackIndex));
                continue;
            }

            if (slotDuplicate ("track:" + juce::String (entry.trackIndex), entry.plugin,
                               where))
                continue;

            PluginPlan plan;
            plan.target = PluginPlan::Target::track;
            plan.trackIndex = trackIndex;
            plan.reference = entry.plugin;
            plan.where = where;
            planPlugin (std::move (plan));
        }

        for (int b = 0; b < (int) recipe.buses.size(); ++b)
        {
            const auto& bus = recipe.buses[(size_t) b];

            for (int p = 0; p < (int) bus.plugins.size(); ++p)
            {
                PluginPlan plan;
                plan.target = PluginPlan::Target::busReturn;
                plan.busIndex = b;
                plan.reference = bus.plugins[(size_t) p];
                plan.where = "buses[" + juce::String (b) + "].plugins["
                             + juce::String (p) + "]";

                if (slotDuplicate ("bus:" + bus.name, plan.reference, plan.where))
                    continue;

                planPlugin (std::move (plan));
            }
        }

        // Master bus: built-in effects (FR-MM-8) and, in v2, external hosted plugins.
        for (int i = 0; i < (int) recipe.masterPlugins.size(); ++i)
        {
            const auto& reference = recipe.masterPlugins[(size_t) i];

            PluginPlan plan;
            plan.target = PluginPlan::Target::master;
            plan.reference = reference;
            plan.where = "masterPlugins[" + juce::String (i) + "]";

            if (slotDuplicate ("master", reference, plan.where))
                continue;

            planPlugin (std::move (plan));
        }

        // Clip plugins (v2 only): addressed by clipId on a 1-based track number.
        for (int i = 0; i < (int) recipe.clipPlugins.size(); ++i)
        {
            const auto& entry = recipe.clipPlugins[(size_t) i];
            const auto where = "clipPlugins[" + juce::String (i) + "]";
            const auto trackIndex = entry.trackIndex - 1;

            if (trackIndex < 0 || trackIndex >= numTracks)
            {
                outcome.errors.add ("error: " + where + ": there is no track "
                                    + juce::String (entry.trackIndex));
                continue;
            }

            if (slotDuplicate ("clip:" + juce::String (entry.trackIndex) + ":"
                                   + entry.clipId,
                               entry.plugin, where))
                continue;

            Session::ClipInfo clipInfo;
            const auto clipIndex = session.findClipIndexById (trackIndex, entry.clipId);
            const bool clipAvailable = clipIndex >= 0
                                       && session.getClipInfo (trackIndex, clipIndex, clipInfo)
                                       && clipInfo.isWave;

            if (! clipAvailable)
            {
                // A missing clip is resolved BEFORE any plugin validation: an
                // optional clip (capture marks every clip entry optional) is a
                // warning + skip even if its stored params/state are stale, so one
                // vanished clip can never abort the whole recipe/render. A required
                // missing clip stays a phase-1 error with nothing mutated.
                const auto message = where + ": missing clip \"" + entry.clipId
                                     + "\" on track " + juce::String (entry.trackIndex);

                (entry.plugin.optional ? outcome.warnings : outcome.errors)
                    .add ((entry.plugin.optional ? "warning: " : "error: ") + message);
                continue;
            }

            PluginPlan plan;
            plan.target = PluginPlan::Target::clip;
            plan.trackIndex = trackIndex;
            plan.clipId = entry.clipId;
            plan.reference = entry.plugin;
            plan.where = where;
            planPlugin (std::move (plan));
        }

        // --- v5 (P2-2c): pluginAutomation[] structural validation + keep-set -------
        // Structural validation and scope resolution happen BEFORE the exact planner
        // (so its keep-set can protect a plugin addressed by a curve) and before ANY
        // mutation. The target resolution against the final chain (planned inserts +
        // exact reconciliation) runs after the exact planner below.
        struct PluginAutomationSetup
        {
            int entryIndex = 0;
            int trackIndex = -1;   ///< engine track (scope=track or an existing bus return)
            int busIndex = -1;     ///< matching recipe.buses[] index (scope=bus)
            bool skip = false;
            bool valid = false;
            /** Planned EXTERNAL insert: its parameter list does not exist until the
                plugin is inserted, so `paramId` is checked in phase 2 immediately
                after the plugin-insertion block (see MixRecipeApply.h). */
            bool deferredExternalParamCheck = false;
        };

        struct PluginAutomationKeep
        {
            bool builtin = true;
            juce::String typeId;
            int occurrence = 0;
            juce::String vendor;
            juce::String name;
            int ordinal = 0;
            juce::String paramId;
        };

        std::vector<PluginAutomationSetup> pluginAutomationSetups;
        std::map<int, std::vector<PluginAutomationKeep>> trackPluginAutomationKeeps;
        std::map<int, std::vector<PluginAutomationKeep>> busPluginAutomationKeeps;
        std::vector<PluginAutomationKeep> masterPluginAutomationKeeps;
        std::set<juce::String> seenPluginAutomationKeys;

        const bool tooManyPluginAutomationEntries =
            (int) recipe.pluginAutomation.size() > maxPluginAutomationEntries;

        if (tooManyPluginAutomationEntries)
            outcome.errors.add ("error: pluginAutomation: too many entries: "
                                + juce::String ((int) recipe.pluginAutomation.size())
                                + " (at most "
                                + juce::String (maxPluginAutomationEntries) + ")");

        for (int i = 0; i < (int) recipe.pluginAutomation.size(); ++i)
        {
            if (tooManyPluginAutomationEntries)
                break;

            const auto& entry = recipe.pluginAutomation[(size_t) i];
            const auto where = "pluginAutomation[" + juce::String (i) + "]";
            const auto problem = pluginAutomationEntryError (entry, numTracks);

            if (problem.isNotEmpty())
            {
                outcome.errors.add ("error: " + where + ": " + problem);
                continue;
            }

            PluginAutomationSetup setup;
            setup.entryIndex = i;
            juce::String scopeKey;

            if (entry.scope == PluginAutomationScope::track)
            {
                setup.trackIndex = entry.trackIndex - 1;
                scopeKey = "track\x1f" + juce::String (setup.trackIndex);
            }
            else if (entry.scope == PluginAutomationScope::bus)
            {
                const auto busName = entry.bus.trim();
                const auto cue = findBus (session, busName);

                if (cue >= 0)
                {
                    setup.trackIndex = session.getCueMix (cue).returnTrackIndex;

                    if (setup.trackIndex < 0)
                    {
                        const auto message = where + ": bus \"" + busName
                                             + "\" has no return track";

                        if (entry.optional)
                        {
                            outcome.warnings.add ("warning: " + message + " (skipped)");
                            setup.skip = true;
                            setup.valid = true;
                            pluginAutomationSetups.push_back (setup);
                            continue;
                        }

                        outcome.errors.add ("error: " + message);
                        continue;
                    }
                }

                for (int b = 0; b < (int) recipe.buses.size(); ++b)
                    if (recipe.buses[(size_t) b].name.trim() == busName)
                    {
                        setup.busIndex = b;
                        break;
                    }

                if (setup.trackIndex < 0 && setup.busIndex < 0)
                {
                    const auto message = where + ": unknown bus \"" + busName + "\"";

                    if (entry.optional)
                    {
                        outcome.warnings.add ("warning: " + message + " (skipped)");
                        setup.skip = true;
                        setup.valid = true;
                        pluginAutomationSetups.push_back (setup);
                        continue;
                    }

                    outcome.errors.add ("error: " + message);
                    continue;
                }

                scopeKey = "bus\x1f" + busName;
            }
            else
            {
                scopeKey = "master";
            }

            // Duplicate (scope, target, plugin identity, paramId) refused (the parser
            // does this too; a hand-built Recipe can still carry one).
            const auto pluginKey = entry.isBuiltin()
                                       ? "builtin\x1f" + entry.builtin + "\x1f"
                                             + juce::String (entry.index)
                                       : "external\x1f" + entry.vendor.trim() + "\x1f"
                                             + entry.name.trim() + "\x1f"
                                             + juce::String (entry.ordinal);

            if (! seenPluginAutomationKeys
                     .insert (scopeKey + "\x1f" + pluginKey + "\x1f" + entry.paramId.trim())
                     .second)
            {
                outcome.errors.add ("error: " + where
                                    + ": duplicate pluginAutomation entry for the same "
                                      "scope, plugin and paramId");
                continue;
            }

            setup.valid = true;
            pluginAutomationSetups.push_back (setup);

            PluginAutomationKeep keep;
            keep.builtin = entry.isBuiltin();
            keep.paramId = entry.paramId.trim();

            if (keep.builtin)
            {
                keep.typeId = entry.builtin;
                keep.occurrence = entry.index;
            }
            else
            {
                keep.vendor = entry.vendor.trim();
                keep.name = entry.name.trim();
                keep.ordinal = entry.ordinal;
            }

            if (entry.scope == PluginAutomationScope::master)
                masterPluginAutomationKeeps.push_back (keep);
            else if (setup.busIndex >= 0)
                busPluginAutomationKeeps[setup.busIndex].push_back (keep);
            else if (setup.trackIndex >= 0)
                trackPluginAutomationKeeps[setup.trackIndex].push_back (keep);
        }

        // Clip capacity (phase 1, read-only): simulate the exact phase-2 insert count
        // per clip (built-ins + external convergence rules: holes, repeated identities,
        // missing optional plugins), using the ACTUAL clip plugin-list size (all kinds
        // of plugins, not just studio built-ins/externals). Required inserts that do
        // not fit are a phase-1 error before any mutation; OPTIONAL inserts over the
        // limit are skipped with a warning (required entries get the slots first), so
        // a captured scene on a full/replaced clip still applies the rest.
        // (exact chain planning replaces the sparse clip-capacity simulation below)
        if (! recipe.pluginsExact)
        {
            const auto limit = session.getEdit() != nullptr
                                   ? session.getEdit()
                                         ->engine.getEngineBehaviour()
                                         .getEditLimits()
                                         .maxPluginsOnClip
                                   : 5;

            std::map<std::pair<int, juce::String>, std::vector<PluginPlan*>> clipPlans;

            for (auto& plan : pluginPlans)
                if (plan.target == PluginPlan::Target::clip)
                    clipPlans[{ plan.trackIndex, plan.clipId }].push_back (&plan);

            for (auto& [clipKey, plans] : clipPlans)
            {
                const auto clipIndex = session.findClipIndexById (clipKey.first,
                                                                  clipKey.second);

                if (clipIndex < 0)
                    continue;

                // External entries in the exact phase-2 order (stable by ordinal).
                std::vector<PluginPlan*> externalPlans;

                for (auto* plan : plans)
                    if (! plan->reference.isBuiltin())
                        externalPlans.push_back (plan);

                std::stable_sort (externalPlans.begin(), externalPlans.end(),
                                  [] (const PluginPlan* a, const PluginPlan* b)
                                  {
                                      return a->reference.ordinal.value
                                             < b->reference.ordinal.value;
                                  });

                // Simulate phase 2's external chain decisions on a virtual identity
                // list (no engine mutation).
                auto identities = session.getClipPlugins (clipKey.first, clipIndex);
                std::set<juce::String> seenIdentities;

                for (auto* plan : externalPlans)
                {
                    plan->exactInsert = false;
                    const auto identityKey = plan->reference.vendor.trim() + "\x1f"
                                             + plan->reference.name.trim();
                    const bool earlierSame = seenIdentities.contains (identityKey);
                    seenIdentities.insert (identityKey);

                    if (plan->skipState)
                        continue;

                    if (findExternalExact (identities, plan->reference) >= 0)
                        continue;

                    const auto any = findExternalIdentity (identities, plan->reference);
                    const auto count = (int) identities.size();
                    const auto desired = plan->reference.ordinal.value;
                    const bool needInsert =
                        any >= 0 ? (desired == count && earlierSame) : true;

                    if (! needInsert || ! plan->description.has_value())
                        continue;

                    const auto insertOrdinal = juce::jlimit (0, count, desired);

                    for (auto& identity : identities)
                        if (identity.index >= insertOrdinal)
                            ++identity.index;

                    Session::PluginIdentity added;
                    added.vendor = plan->reference.vendor;
                    added.name = plan->reference.name;
                    added.index = insertOrdinal;
                    added.missing = false;
                    identities.push_back (added);
                    plan->exactInsert = true;
                }

                const auto existing = session.getClipPluginListSize (clipKey.first,
                                                                     clipIndex);
                const auto freeSlots = juce::jmax (0, limit - existing);
                int requiredInserts = 0;

                for (auto* plan : plans)
                    if (plan->exactInsert && ! plan->reference.optional)
                        ++requiredInserts;

                if (requiredInserts > freeSlots)
                {
                    outcome.errors.add ("error: clip \"" + clipKey.second + "\" on track "
                                        + juce::String (clipKey.first + 1) + " needs "
                                        + juce::String (requiredInserts)
                                        + " plugin slot(s) but only "
                                        + juce::String (freeSlots) + " free ("
                                        + juce::String (existing) + " of "
                                        + juce::String (limit) + " used, maximum "
                                        + juce::String (limit) + ")");
                    continue;
                }

                int optionalLeft = freeSlots - requiredInserts;

                auto allowOptional = [&] (PluginPlan* plan)
                {
                    if (! plan->exactInsert || ! plan->reference.optional)
                        return;

                    if (optionalLeft > 0)
                    {
                        --optionalLeft;
                        return;
                    }

                    plan->capacitySkip = true;
                    outcome.warnings.add ("warning: " + plan->where + ": clip \""
                                          + clipKey.second + "\" on track "
                                          + juce::String (clipKey.first + 1)
                                          + " is at the plugin limit ("
                                          + juce::String (limit)
                                          + "); optional plugin skipped");
                };

                // Phase 2 order: built-ins first (recipe order), then externals sorted.
                for (auto* plan : plans)
                    if (plan->reference.isBuiltin())
                        allowOptional (plan);

                for (auto* plan : externalPlans)
                    allowOptional (plan);
            }
        }

        // --- exact chain planning (v3 `pluginsExact`, phase 1 read-only) -----------
        // Every non-return audio track, every listed bus return track, the master and
        // every clip named in `clipPlugins[]` is compared against the recipe's complete
        // chain: extra current plugins are removed, missing desired ones inserted.
        if (recipe.pluginsExact)
        {
            const auto clipLimit = session.getEdit() != nullptr
                                       ? session.getEdit()
                                             ->engine.getEngineBehaviour()
                                             .getEditLimits()
                                             .maxPluginsOnClip
                                       : 5;

            std::map<int, std::vector<PluginPlan*>> trackPlans;
            std::map<int, std::vector<PluginPlan*>> busPlans;
            std::vector<PluginPlan*> masterPlanPtrs;
            std::map<std::pair<int, juce::String>, std::vector<PluginPlan*>> clipPlans;

            for (auto& plan : pluginPlans)
            {
                if (plan.target == PluginPlan::Target::track)
                    trackPlans[plan.trackIndex].push_back (&plan);
                else if (plan.target == PluginPlan::Target::busReturn)
                    busPlans[plan.busIndex].push_back (&plan);
                else if (plan.target == PluginPlan::Target::master)
                    masterPlanPtrs.push_back (&plan);
                else
                    clipPlans[{ plan.trackIndex, plan.clipId }].push_back (&plan);
            }

            std::set<int> returnTracks;

            for (int c = 0; c < session.getNumCueMixes(); ++c)
                if (const auto info = session.getCueMix (c); info.returnTrackIndex >= 0)
                    returnTracks.insert (info.returnTrackIndex);

            auto splitPlans = [] (const std::vector<PluginPlan*>& plans)
            {
                std::pair<std::vector<PluginPlan*>, std::vector<PluginPlan*>> split;

                for (auto* p : plans)
                    (p->reference.isBuiltin() ? split.first : split.second).push_back (p);

                return split;
            };

            auto planScope = [&] (ExactScope scope,
                                  const std::vector<PluginPlan*>& plans,
                                  std::vector<Session::BuiltinPluginInfo> currentBuiltins,
                                  std::vector<Session::PluginIdentity> currentExternals,
                                  int clipListSize,
                                  const std::vector<PluginAutomationKeep>& keeps,
                                  bool parameterMaster, int parameterTrackIndex)
            {
                auto [builtinPlans, externalPlans] = splitPlans (plans);

                for (auto* p : builtinPlans)
                    if (p->reference.isBuiltin())
                        scope.builtins.push_back ({ p, false, false, false });

                for (auto* p : externalPlans)
                    if (! p->reference.isBuiltin())
                        scope.externals.push_back ({ p, false, false, false });

                std::stable_sort (scope.externals.begin(), scope.externals.end(),
                                  [] (const ExactDesired& a, const ExactDesired& b)
                                  {
                                      return a.plan->reference.ordinal.value
                                             < b.plan->reference.ordinal.value;
                                  });

                // Built-ins match by type id (first unused occurrence).
                std::vector<juce::String> currentBuiltinTypes;

                for (auto& info : currentBuiltins)
                    currentBuiltinTypes.push_back (info.typeId);

                std::vector<bool> builtinUsed (currentBuiltins.size(), false);

                for (auto& desired : scope.builtins)
                {
                    const int found = selectExactBuiltinIndex (
                        currentBuiltinTypes, builtinUsed, desired.plan->reference.builtin);

                    if (found >= 0)
                    {
                        builtinUsed[(size_t) found] = true;
                        desired.matched = true;
                    }
                    else
                    {
                        desired.insert = true;
                    }
                }

                // P2-2c keep-set: a built-in addressed by `pluginAutomation[]` must
                // survive the exact reconciliation (the curve is applied AFTER the
                // chain is reconciled). Keep removed current plugins of that typeId
                // ONLY when the requested occurrence is reachable (max possible
                // occurrences > index) and the parameter exists — a skipped optional
                // entry must never hold a plugin alive (M2 review).
                const auto listingHasParam = [&] (bool builtin, int currentPluginIndex,
                                                  const juce::String& paramId) -> bool
                {
                    if (currentPluginIndex < 0)
                        return false;

                    const auto listing =
                        parameterMaster
                            ? (builtin
                                   ? session.getMasterPluginAutomatableParameters (
                                         true, currentPluginIndex)
                                   : session.getMasterPluginAutomatableParameters (
                                         false, currentPluginIndex))
                            : (parameterTrackIndex >= 0
                                   ? (builtin
                                          ? session.getTrackPluginAutomatableParameters (
                                                parameterTrackIndex, true,
                                                currentPluginIndex)
                                          : session.getTrackPluginAutomatableParameters (
                                                parameterTrackIndex, false,
                                                currentPluginIndex))
                                   : std::vector<Session::PluginParameterInfo> {});

                    for (auto& info : listing)
                        if (info.paramID == paramId)
                            return true;

                    return false;
                };

                const auto keepHasParameter = [&] (const PluginAutomationKeep& keep) -> bool
                {
                    if (! keep.builtin)
                        return true;   // externals are checked on the concrete candidate

                    for (auto& info : currentBuiltins)
                        if (info.typeId == keep.typeId)
                            return listingHasParam (true, info.pluginIndex, keep.paramId);

                    for (auto& info : session.getBuiltinEffectParameters (keep.typeId))
                        if (info.paramID == keep.paramId)
                            return true;

                    return false;
                };

                for (auto& keep : keeps)
                    if (keep.builtin)
                    {
                        int keptCurrentCount = 0;

                        for (int k = 0; k < (int) currentBuiltins.size(); ++k)
                            if (builtinUsed[(size_t) k]
                                && currentBuiltins[(size_t) k].typeId == keep.typeId)
                                ++keptCurrentCount;

                        int insertedCount = 0;

                        for (auto& desired : scope.builtins)
                            if (desired.insert && ! desired.skip
                                && desired.plan->reference.isBuiltin()
                                && desired.plan->reference.builtin == keep.typeId)
                                ++insertedCount;

                        if (keptCurrentCount + insertedCount > keep.occurrence)
                            continue;   // already satisfied by the desired snapshot

                        std::vector<int> removedCandidates;

                        for (int k = 0; k < (int) currentBuiltins.size(); ++k)
                            if (! builtinUsed[(size_t) k]
                                && currentBuiltins[(size_t) k].typeId == keep.typeId)
                                removedCandidates.push_back (k);

                        const int possibleTotal = keptCurrentCount + insertedCount
                                                  + (int) removedCandidates.size();

                        if (possibleTotal <= keep.occurrence)
                            continue;   // unreachable target: never keep for a skip

                        if (! keepHasParameter (keep))
                            continue;   // parameter missing: skipped optional / error

                        const int needed =
                            keep.occurrence + 1 - (keptCurrentCount + insertedCount);

                        for (int i = 0; i < needed && i < (int) removedCandidates.size();
                             ++i)
                            builtinUsed[(size_t) removedCandidates[(size_t) i]] = true;
                    }

                for (int k = 0; k < (int) currentBuiltins.size(); ++k)
                    if (! builtinUsed[(size_t) k])
                        scope.removeBuiltins.push_back (currentBuiltins[(size_t) k].pluginIndex);

                std::sort (scope.removeBuiltins.rbegin(), scope.removeBuiltins.rend());

                // Externals match by exact (ordinal, vendor, name), then by identity at
                // another ordinal (first unused occurrence).
                std::vector<bool> externalUsed (currentExternals.size(), false);

                for (auto& desired : scope.externals)
                {
                    const auto& ref = desired.plan->reference;
                    const int found = selectExactExternalIndex (currentExternals,
                                                                externalUsed, ref);

                    if (found >= 0)
                    {
                        externalUsed[(size_t) found] = true;
                        desired.matched = true;
                    }
                    else if (! desired.plan->description.has_value())
                    {
                        if (! desired.plan->scanMissingReported)
                        {
                            const auto message = desired.plan->where + ": plugin "
                                                 + quoted (ref.vendor) + " / "
                                                 + quoted (ref.name)
                                                 + " is not in the scanned list";
                            (ref.optional ? outcome.warnings : outcome.errors)
                                .add ((ref.optional ? "warning: " : "error: ") + message);
                            desired.plan->scanMissingReported = true;
                        }

                        desired.skip = true;
                    }
                    else
                    {
                        desired.insert = true;
                    }
                }

                // P2-2c keep-set for externals addressed by `pluginAutomation[]`:
                // simulate the provisional final external chain (kept current +
                // planned inserts at their ordinals) and un-remove a current plugin
                // of the same identity when the requirement is still unsatisfied.
                for (auto& keep : keeps)
                    if (! keep.builtin)
                    {
                        for (int attempt = 0;
                             attempt <= (int) currentExternals.size(); ++attempt)
                        {
                            struct ProvisionalExternal
                            {
                                juce::String vendor;
                                juce::String name;
                            };

                            std::vector<ProvisionalExternal> finalList;

                            for (int k = 0; k < (int) currentExternals.size(); ++k)
                                if (externalUsed[(size_t) k])
                                    finalList.push_back (
                                        { currentExternals[(size_t) k].vendor.trim(),
                                          currentExternals[(size_t) k].name.trim() });

                            for (auto& desired : scope.externals)
                            {
                                if (! desired.insert || desired.skip
                                    || ! desired.plan->description.has_value())
                                    continue;

                                const int at = juce::jlimit (
                                    0, (int) finalList.size(),
                                    desired.plan->reference.ordinal.value);
                                finalList.insert (
                                    finalList.begin() + at,
                                    { desired.plan->description->manufacturerName.trim(),
                                      desired.plan->description->name.trim() });
                            }

                            bool satisfied = false;

                            if (keep.ordinal >= 0 && keep.ordinal < (int) finalList.size()
                                && finalList[(size_t) keep.ordinal].vendor == keep.vendor
                                && finalList[(size_t) keep.ordinal].name == keep.name)
                                satisfied = true;
                            else
                                for (auto& candidate : finalList)
                                    if (candidate.vendor == keep.vendor
                                        && candidate.name == keep.name)
                                    {
                                        satisfied = true;
                                        break;
                                    }

                            if (satisfied)
                                break;

                            int pick = -1;
                            const auto sameIdentity = [&] (int k)
                            {
                                return ! externalUsed[(size_t) k]
                                       && pluginparam::sameExternalIdentity (
                                           currentExternals[(size_t) k].vendor,
                                           currentExternals[(size_t) k].name, keep.vendor,
                                           keep.name, /*caseSensitive*/ true);
                            };

                            for (int k = 0; k < (int) currentExternals.size(); ++k)
                                if (sameIdentity (k)
                                    && currentExternals[(size_t) k].index == keep.ordinal)
                                {
                                    pick = k;
                                    break;
                                }

                            if (pick < 0)
                                for (int k = 0; k < (int) currentExternals.size(); ++k)
                                    if (sameIdentity (k))
                                    {
                                        pick = k;
                                        break;
                                    }

                            if (pick < 0)
                                break;

                            // M2: a parameter that does not exist means the entry is
                            // skipped/fails later — never keep a plugin for it.
                            if (! listingHasParam (false,
                                                   currentExternals[(size_t) pick].index,
                                                   keep.paramId))
                                break;

                            externalUsed[(size_t) pick] = true;
                        }
                    }

                for (int k = 0; k < (int) currentExternals.size(); ++k)
                    if (! externalUsed[(size_t) k])
                        scope.removeExternals.push_back (currentExternals[(size_t) k].index);

                std::sort (scope.removeExternals.rbegin(), scope.removeExternals.rend());

                // Clip capacity is computed AFTER the planned removals.
                if (clipListSize >= 0 && scope.kind == ExactScope::Kind::clip)
                {
                    const auto removed = (int) scope.removeBuiltins.size()
                                         + (int) scope.removeExternals.size();
                    const auto remaining = juce::jmax (0, clipListSize - removed);
                    const auto freeSlots = juce::jmax (0, clipLimit - remaining);
                    int requiredInserts = 0;

                    for (auto& d : scope.builtins)
                        if (d.insert && ! d.skip && ! d.plan->reference.optional)
                            ++requiredInserts;

                    for (auto& d : scope.externals)
                        if (d.insert && ! d.skip && ! d.plan->reference.optional)
                            ++requiredInserts;

                    if (requiredInserts > freeSlots)
                    {
                        outcome.errors.add ("error: clip \"" + scope.clipId + "\" on track "
                                            + juce::String (scope.trackIndex + 1)
                                            + " needs " + juce::String (requiredInserts)
                                            + " plugin slot(s) but only "
                                            + juce::String (freeSlots) + " free ("
                                            + juce::String (clipListSize) + " of "
                                            + juce::String (clipLimit)
                                            + " used, maximum "
                                            + juce::String (clipLimit) + ")");
                    }

                    int optionalLeft = juce::jmax (0, freeSlots - requiredInserts);

                    auto allowOptional = [&] (ExactDesired& d)
                    {
                        if (! d.insert || d.skip || ! d.plan->reference.optional)
                            return;

                        if (optionalLeft > 0)
                        {
                            --optionalLeft;
                            return;
                        }

                        d.skip = true;
                        outcome.warnings.add ("warning: " + d.plan->where + ": clip \""
                                              + scope.clipId + "\" on track "
                                              + juce::String (scope.trackIndex + 1)
                                              + " is at the plugin limit ("
                                              + juce::String (clipLimit)
                                              + "); optional plugin skipped");
                    };

                    for (auto& d : scope.builtins)
                        allowOptional (d);

                    for (auto& d : scope.externals)
                        allowOptional (d);
                }

                exactScopes.push_back (std::move (scope));
            };

            for (int t = 0; t < numTracks; ++t)
            {
                if (returnTracks.count (t) > 0)
                    continue;

                ExactScope scope;
                scope.kind = ExactScope::Kind::track;
                scope.trackIndex = t;
                auto it = trackPlans.find (t);
                planScope (std::move (scope),
                           it != trackPlans.end() ? it->second
                                                  : std::vector<PluginPlan*> {},
                           session.getTrackBuiltinPlugins (t),
                           session.getTrackPlugins (t), -1, trackPluginAutomationKeeps[t],
                           false, t);
            }

            for (int b = 0; b < (int) recipe.buses.size(); ++b)
            {
                ExactScope scope;
                scope.kind = ExactScope::Kind::busReturn;
                scope.busIndex = b;
                const auto cue = findBus (session, recipe.buses[(size_t) b].name);
                const auto returnTrack = cue >= 0 ? session.getCueMix (cue).returnTrackIndex : -1;

                std::vector<PluginAutomationKeep> keeps;

                if (auto bit = busPluginAutomationKeeps.find (b);
                    bit != busPluginAutomationKeeps.end())
                    keeps.insert (keeps.end(), bit->second.begin(), bit->second.end());

                if (returnTrack >= 0)
                    if (auto tit = trackPluginAutomationKeeps.find (returnTrack);
                        tit != trackPluginAutomationKeeps.end())
                        keeps.insert (keeps.end(), tit->second.begin(), tit->second.end());

                auto it = busPlans.find (b);
                planScope (std::move (scope),
                           it != busPlans.end() ? it->second
                                                : std::vector<PluginPlan*> {},
                           returnTrack >= 0 ? session.getTrackBuiltinPlugins (returnTrack)
                                            : std::vector<Session::BuiltinPluginInfo> {},
                           returnTrack >= 0 ? session.getTrackPlugins (returnTrack)
                                            : std::vector<Session::PluginIdentity> {},
                           -1, keeps, false, returnTrack);
            }

            {
                ExactScope scope;
                scope.kind = ExactScope::Kind::master;
                planScope (std::move (scope), masterPlanPtrs,
                           session.getMasterBuiltinPlugins(), session.getMasterPlugins(), -1,
                           masterPluginAutomationKeeps, true, -1);
            }

            for (auto& [clipKey, plans] : clipPlans)
            {
                const auto clipIndex = session.findClipIndexById (clipKey.first,
                                                                  clipKey.second);

                if (clipIndex < 0)
                    continue;

                ExactScope scope;
                scope.kind = ExactScope::Kind::clip;
                scope.trackIndex = clipKey.first;
                scope.clipId = clipKey.second;
                scope.clipIndex = clipIndex;
                planScope (std::move (scope), plans,
                           session.getClipBuiltinPlugins (clipKey.first, clipIndex),
                           session.getClipPlugins (clipKey.first, clipIndex),
                           session.getClipPluginListSize (clipKey.first, clipIndex),
                           std::vector<PluginAutomationKeep> {}, false, -1);
            }

            // P1-3/4: exact snapshot covers EVERY audio clip: a clip the scene does
            // not name (no `clipPlugins[]` entry) has an EMPTY chain and its plugins
            // are removed. Without this a clip whose plugins were cleared would stay
            // sticky forever (it disappears from `clipPlugins[]` when empty).
            for (int t = 0; t < numTracks; ++t)
            {
                for (auto& clipInfo : session.getClips (t))
                {
                    if (! clipInfo.isWave)
                        continue;

                    const auto clipId = session.getClipId (t, clipInfo.clipIndex);

                    if (clipId.isEmpty())
                        continue;

                    if (clipPlans.count ({ t, clipId }) > 0)
                        continue;

                    ExactScope scope;
                    scope.kind = ExactScope::Kind::clip;
                    scope.trackIndex = t;
                    scope.clipId = clipId;
                    scope.clipIndex = clipInfo.clipIndex;
                    planScope (std::move (scope), {},
                               session.getClipBuiltinPlugins (t, clipInfo.clipIndex),
                               session.getClipPlugins (t, clipInfo.clipIndex),
                               session.getClipPluginListSize (t, clipInfo.clipIndex),
                               std::vector<PluginAutomationKeep> {}, false, -1);
                }
            }
        }

        // --- clipEdits (v3): validate every target BEFORE any mutation --------------
        for (int i = 0; i < (int) recipe.clipEdits.size(); ++i)
        {
            const auto& entry = recipe.clipEdits[(size_t) i];
            const auto where = "clipEdits[" + juce::String (i) + "]";
            const auto trackIndex = entry.trackIndex - 1;
            bool valid = true;

            if (trackIndex < 0 || trackIndex >= numTracks)
            {
                outcome.errors.add ("error: " + where + ": there is no track "
                                    + juce::String (entry.trackIndex));
                continue;
            }

            auto checkRange = [&] (const std::optional<double>& value, double low, double high,
                                   const char* name)
            {
                if (! value.has_value())
                    return;

                if (! std::isfinite (*value) || *value < low || *value > high)
                {
                    outcome.errors.add ("error: " + where + "." + name + ": "
                                        + juce::String (*value, 4) + " is outside "
                                        + juce::String (low, 4) + " .. "
                                        + juce::String (high, 4));
                    valid = false;
                }
            };

            auto checkNonNegative = [&] (const std::optional<double>& value, const char* name)
            {
                if (! value.has_value())
                    return;

                if (! std::isfinite (*value) || *value < 0.0)
                {
                    outcome.errors.add ("error: " + where + "." + name
                                        + ": must be a finite number >= 0");
                    valid = false;
                }
            };

            checkRange (entry.gainDb, mixrecipe::minGainDb, mixrecipe::maxGainDb, "gainDb");
            checkRange (entry.pan, mixrecipe::minPan, mixrecipe::maxPan, "pan");
            checkRange (entry.pitchSemitones, mixrecipe::minPitchSemitones,
                        mixrecipe::maxPitchSemitones, "pitchSemitones");
            checkNonNegative (entry.offsetSeconds, "offsetSeconds");

            if (! valid)
                continue;

            const auto clipIndex = session.findClipIndexById (trackIndex, entry.clipId);
            Session::ClipInfo info;
            const bool available = clipIndex >= 0
                                   && session.getClipInfo (trackIndex, clipIndex, info)
                                   && info.isWave;

            if (! available)
            {
                const auto message = where + ": missing clip \"" + entry.clipId
                                     + "\" on track " + juce::String (entry.trackIndex);

                (entry.optional ? outcome.warnings : outcome.errors)
                    .add ((entry.optional ? "warning: " : "error: ") + message);
                continue;
            }

            clipEditPlans.push_back ({ trackIndex, entry.clipId, clipIndex, entry });
        }

        // Volume automation is validated here too: the parser refuses a malformed JSON,
        // but a hand-built Recipe can still name a bad point, and nothing may be written
        // in that case either.
        for (int i = 0; i < (int) recipe.automation.size(); ++i)
        {
            const auto problem = automationEntryError (recipe.automation[(size_t) i],
                                                       numTracks);

            if (problem.isNotEmpty())
                outcome.errors.add ("error: automation[" + juce::String (i) + "]: " + problem);
        }

        // --- v4 (P2-1c): panAutomation / masterAutomation / pairAutomation ---------
        // Validated BEFORE the first mutation exactly like plugins/tracks/clipEdits.
        // Linked-pair rules (FR-AUT-1, one curve per pair):
        //   * a `panAutomation[]` entry for a link-group member is ALWAYS refused (no
        //     legacy per-member pan path exists; the pair owns pan via pairAutomation);
        //   * an `automation[]` volume entry for a member whose pair has a
        //     `pairAutomation[].volume` curve is a conflict (two curves, one pair);
        //     without a pair volume curve it stays the legacy per-member path;
        //   * `pairAutomation[].pairId` resolves against `Session::getLinkGroups()`
        //     (trimmed exact id): unknown pair = warning + skip when `optional`, else
        //     error before mutations;
        //   * duplicate entries (automation[]/panAutomation[] trackIndex,
        //     pairAutomation[] pairId) are refused.
        const auto linkGroups = session.getLinkGroups();
        std::map<int, int> groupIndexByTrack;

        for (int g = 0; g < (int) linkGroups.size(); ++g)
            for (int trackIndex : linkGroups[(size_t) g].trackIndices)
                groupIndexByTrack[trackIndex] = g;

        struct PairAutomationPlan
        {
            int entryIndex = 0;
            int groupIndex = 0;
        };

        std::vector<PairAutomationPlan> pairAutomationPlans;

        for (int i = 0; i < (int) recipe.panAutomation.size(); ++i)
        {
            const auto& entry = recipe.panAutomation[(size_t) i];
            const auto where = "panAutomation[" + juce::String (i) + "]";
            const auto problem = panAutomationEntryError (entry, numTracks);

            if (problem.isNotEmpty())
                outcome.errors.add ("error: " + where + ": " + problem);

            const auto trackIndex = entry.trackIndex - 1;

            if (trackIndex >= 0 && trackIndex < numTracks)
                if (const auto found = groupIndexByTrack.find (trackIndex);
                    found != groupIndexByTrack.end())
                    outcome.errors.add (
                        "error: " + where + ": track " + juce::String (entry.trackIndex)
                        + " belongs to linked pair \""
                        + linkGroups[(size_t) found->second].id
                        + "\"; use pairAutomation[] (FR-AUT-1: one curve per pair)");
        }

        {
            std::set<int> seenPanTracks;

            for (int i = 0; i < (int) recipe.panAutomation.size(); ++i)
                if (! seenPanTracks.insert (recipe.panAutomation[(size_t) i].trackIndex).second)
                    outcome.errors.add ("error: panAutomation[" + juce::String (i)
                                        + "]: duplicate trackIndex "
                                        + juce::String (
                                            recipe.panAutomation[(size_t) i].trackIndex));
        }

        if (recipe.masterAutomation.hasAnyCurve())
        {
            const auto problem = masterAutomationError (recipe.masterAutomation);

            if (problem.isNotEmpty())
                outcome.errors.add ("error: masterAutomation: " + problem);
        }

        {
            std::set<juce::String> seenPairs;

            for (int i = 0; i < (int) recipe.pairAutomation.size(); ++i)
            {
                const auto& entry = recipe.pairAutomation[(size_t) i];
                const auto where = "pairAutomation[" + juce::String (i) + "]";
                const auto pairId = entry.pairId.trim();

                if (pairId.isEmpty())
                {
                    outcome.errors.add ("error: " + where + ": pairId: missing or empty");
                    continue;
                }

                if (! seenPairs.insert (pairId).second)
                    outcome.errors.add ("error: " + where + ": duplicate pairId \"" + pairId
                                        + "\"");

                const auto problem = pairAutomationEntryError (entry);

                if (problem.isNotEmpty())
                    outcome.errors.add ("error: " + where + ": " + problem);

                int groupIndex = -1;

                for (int g = 0; g < (int) linkGroups.size(); ++g)
                    if (linkGroups[(size_t) g].id.trim() == pairId)
                    {
                        groupIndex = g;
                        break;
                    }

                if (groupIndex < 0)
                {
                    if (entry.optional)
                        outcome.warnings.add ("warning: " + where + ": unknown pair \"" + pairId
                                              + "\" (skipped)");
                    else
                        outcome.errors.add ("error: " + where + ": unknown pair \"" + pairId
                                            + "\"");
                    continue;
                }

                pairAutomationPlans.push_back ({ i, groupIndex });
            }
        }

        {
            std::set<int> pairVolumeGroups;

            for (auto& plan : pairAutomationPlans)
                if (recipe.pairAutomation[(size_t) plan.entryIndex].volume.has_value())
                    pairVolumeGroups.insert (plan.groupIndex);

            std::set<int> seenAutomationTracks;

            for (int i = 0; i < (int) recipe.automation.size(); ++i)
            {
                const auto& entry = recipe.automation[(size_t) i];
                const auto where = "automation[" + juce::String (i) + "]";

                if (! seenAutomationTracks.insert (entry.trackIndex).second)
                    outcome.errors.add ("error: " + where + ": duplicate trackIndex "
                                        + juce::String (entry.trackIndex));

                const auto trackIndex = entry.trackIndex - 1;

                if (trackIndex < 0 || trackIndex >= numTracks)
                    continue;

                if (const auto found = groupIndexByTrack.find (trackIndex);
                    found != groupIndexByTrack.end()
                    && pairVolumeGroups.count (found->second) > 0)
                    outcome.errors.add (
                        "error: " + where + ": track " + juce::String (entry.trackIndex)
                        + " belongs to linked pair \""
                        + linkGroups[(size_t) found->second].id
                        + "\" which has a pairAutomation[] volume curve (FR-AUT-1: "
                          "one curve per pair)");
            }
        }

        // --- v5 (P2-2c): resolve pluginAutomation[] targets BEFORE any mutation -----
        // The chain is simulated as it will be after the plugin blocks of this recipe
        // (planned sparse inserts from plugins[] / buses[].plugins / masterPlugins, or
        // the exact snapshot's reconciliation with the pluginAutomation keep-set).
        // Parameter existence is checked via the Session listing when the plugin is
        // already in the chain and via the built-in catalogue for a planned built-in
        // insert; a planned EXTERNAL insert's parameters can only be listed after the
        // insert (phase 2) — its parameter check is deferred there.
        if (! pluginAutomationSetups.empty())
        {
            struct SimBuiltin
            {
                juce::String typeId;
                bool planned = false;
                int currentIndex = -1;
            };

            struct SimExternal
            {
                juce::String vendor;
                juce::String name;
                bool missing = false;
                bool instrument = false;
                bool planned = false;
                int currentIndex = -1;
            };

            struct SimChain
            {
                std::vector<SimBuiltin> builtins;
                std::vector<SimExternal> externals;
            };

            auto currentChainFor = [&] (bool masterFlag, int trackIndex) -> SimChain
            {
                SimChain chain;

                if (masterFlag && session.getEdit() != nullptr)
                {
                    for (auto& info : session.getMasterBuiltinPlugins())
                        chain.builtins.push_back ({ info.typeId, false, info.pluginIndex });

                    for (auto& identity : session.getMasterPlugins())
                        chain.externals.push_back ({ identity.vendor, identity.name,
                                                     identity.missing, identity.isInstrument,
                                                     false, identity.index });
                }
                else if (! masterFlag && trackIndex >= 0 && trackIndex < numTracks)
                {
                    for (auto& info : session.getTrackBuiltinPlugins (trackIndex))
                        chain.builtins.push_back ({ info.typeId, false, info.pluginIndex });

                    for (auto& identity : session.getTrackPlugins (trackIndex))
                        chain.externals.push_back ({ identity.vendor, identity.name,
                                                     identity.missing, identity.isInstrument,
                                                     false, identity.index });
                }

                return chain;
            };

            auto busReturnTrackIndexFor = [&] (int recipeBusIndex) -> int
            {
                if (recipeBusIndex < 0
                    || recipeBusIndex >= (int) recipe.buses.size())
                    return -1;

                const auto cue = findBus (session, recipe.buses[(size_t) recipeBusIndex].name);
                return cue >= 0 ? session.getCueMix (cue).returnTrackIndex : -1;
            };

            auto simulateChainFor = [&] (const PluginAutomationSetup& setup,
                                         const PluginAutomationEntry& entry) -> SimChain
            {
                const bool masterFlag = entry.scope == PluginAutomationScope::master;
                int engineTrack = -1;

                if (entry.scope == PluginAutomationScope::bus)
                {
                    if (setup.trackIndex >= 0)
                        engineTrack = setup.trackIndex;
                    else if (setup.busIndex >= 0)
                        engineTrack = busReturnTrackIndexFor (setup.busIndex);
                }
                else if (entry.scope == PluginAutomationScope::track)
                {
                    engineTrack = setup.trackIndex;
                }

                SimChain chain;

                if (masterFlag || engineTrack >= 0)
                    chain = currentChainFor (masterFlag, engineTrack);
                // A bus this recipe creates has an empty current chain: only the
                // planned inserts from buses[].plugins define its final chain.

                const auto scopeMatchesPlan = [&] (const PluginPlan& plan) -> bool
                {
                    if (masterFlag)
                        return plan.target == PluginPlan::Target::master;

                    if (engineTrack < 0)
                        return plan.target == PluginPlan::Target::busReturn
                               && setup.busIndex >= 0 && plan.busIndex == setup.busIndex;

                    if (plan.target == PluginPlan::Target::track
                        && plan.trackIndex == engineTrack)
                        return true;

                    if (plan.target == PluginPlan::Target::busReturn)
                        return busReturnTrackIndexFor (plan.busIndex) == engineTrack;

                    return false;
                };

                if (recipe.pluginsExact)
                {
                    const ExactScope* scope = nullptr;

                    if (masterFlag)
                    {
                        for (auto& candidate : exactScopes)
                            if (candidate.kind == ExactScope::Kind::master)
                            {
                                scope = &candidate;
                                break;
                            }
                    }
                    else if (engineTrack >= 0)
                    {
                        for (auto& candidate : exactScopes)
                            if (candidate.kind == ExactScope::Kind::track
                                && candidate.trackIndex == engineTrack)
                            {
                                scope = &candidate;
                                break;
                            }

                        if (scope == nullptr)
                            for (auto& candidate : exactScopes)
                                if (candidate.kind == ExactScope::Kind::busReturn
                                    && busReturnTrackIndexFor (candidate.busIndex)
                                           == engineTrack)
                                {
                                    scope = &candidate;
                                    break;
                                }
                    }
                    else if (setup.busIndex >= 0)
                    {
                        for (auto& candidate : exactScopes)
                            if (candidate.kind == ExactScope::Kind::busReturn
                                && candidate.busIndex == setup.busIndex)
                            {
                                scope = &candidate;
                                break;
                            }
                    }

                    if (scope == nullptr)
                        return chain;   // this chain is not reconciled by the exact snapshot

                    const std::set<int> removedBuiltins (scope->removeBuiltins.begin(),
                                                         scope->removeBuiltins.end());
                    const std::set<int> removedExternals (scope->removeExternals.begin(),
                                                          scope->removeExternals.end());
                    SimChain finalChain;

                    for (auto& builtin : chain.builtins)
                        if (removedBuiltins.count (builtin.currentIndex) == 0)
                            finalChain.builtins.push_back (builtin);

                    for (auto& desired : scope->builtins)
                        if (desired.insert && ! desired.skip
                            && desired.plan->reference.isBuiltin())
                            finalChain.builtins.push_back (
                                { desired.plan->reference.builtin, true, -1 });

                    for (auto& external : chain.externals)
                        if (removedExternals.count (external.currentIndex) == 0)
                            finalChain.externals.push_back (external);

                    for (auto& desired : scope->externals)
                    {
                        if (! desired.insert || desired.skip
                            || ! desired.plan->description.has_value())
                            continue;

                        const int at = juce::jlimit (
                            0, (int) finalChain.externals.size(),
                            desired.plan->reference.ordinal.value);
                        finalChain.externals.insert (
                            finalChain.externals.begin() + at,
                            { desired.plan->description->manufacturerName,
                              desired.plan->description->name, false,
                              desired.plan->description->isInstrument, true, -1 });
                    }

                    return finalChain;
                }

                // Sparse recipe: mirror phase 2 (built-ins first in pluginPlans order,
                // then externals sorted by scope/ordinal; an existing identity is never
                // inserted twice).
                for (auto& plan : pluginPlans)
                {
                    if (! plan.reference.isBuiltin() || ! scopeMatchesPlan (plan))
                        continue;

                    if (! plan.alreadyThere)
                        chain.builtins.push_back ({ plan.reference.builtin, true, -1 });
                }

                std::vector<const PluginPlan*> externalPlans;

                for (auto& plan : pluginPlans)
                    if (! plan.reference.isBuiltin() && scopeMatchesPlan (plan))
                        externalPlans.push_back (&plan);

                std::stable_sort (externalPlans.begin(), externalPlans.end(),
                                  [] (const PluginPlan* a, const PluginPlan* b)
                                  {
                                      if (a->target != b->target)
                                          return (int) a->target < (int) b->target;
                                      if (a->trackIndex != b->trackIndex)
                                          return a->trackIndex < b->trackIndex;
                                      if (a->clipId != b->clipId)
                                          return a->clipId < b->clipId;
                                      if (a->busIndex != b->busIndex)
                                          return a->busIndex < b->busIndex;
                                      return a->reference.ordinal.value
                                             < b->reference.ordinal.value;
                                  });

                auto findExactSimulatedExternal = [&] (const PluginRef& ref) -> int
                {
                    const auto vendor = ref.vendor.trim();
                    const auto name = ref.name.trim();

                    for (int k = 0; k < (int) chain.externals.size(); ++k)
                        if (k == ref.ordinal.value
                            && pluginparam::sameExternalIdentity (
                                chain.externals[(size_t) k].vendor,
                                chain.externals[(size_t) k].name, vendor, name,
                                /*caseSensitive*/ true))
                            return k;

                    return -1;
                };

                auto findAnySimulatedExternal = [&] (const PluginRef& ref) -> int
                {
                    const auto vendor = ref.vendor.trim();
                    const auto name = ref.name.trim();

                    for (int k = 0; k < (int) chain.externals.size(); ++k)
                        if (pluginparam::sameExternalIdentity (
                                chain.externals[(size_t) k].vendor,
                                chain.externals[(size_t) k].name, vendor, name,
                                /*caseSensitive*/ true))
                            return k;

                    return -1;
                };

                std::set<juce::String> seenIdentity;

                for (auto* planPtr : externalPlans)
                {
                    const auto& plan = *planPtr;
                    const auto identityKey = plan.reference.vendor.trim() + "\x1f"
                                             + plan.reference.name.trim();
                    const bool earlierSame = seenIdentity.count (identityKey) > 0;
                    seenIdentity.insert (identityKey);

                    if (plan.skipState || plan.capacitySkip)
                        continue;

                    if (findExactSimulatedExternal (plan.reference) >= 0)
                        continue;   // already in the chain: no insert

                    const int anyMatch = findAnySimulatedExternal (plan.reference);
                    bool needInsert = false;

                    if (anyMatch >= 0)
                        needInsert = plan.reference.ordinal.value
                                         == (int) chain.externals.size()
                                     && earlierSame;
                    else
                        needInsert = true;

                    if (! needInsert || ! plan.description.has_value())
                        continue;

                    const int at = juce::jlimit (0, (int) chain.externals.size(),
                                                 plan.reference.ordinal.value);
                    chain.externals.insert (
                        chain.externals.begin() + at,
                        { plan.description->manufacturerName, plan.description->name,
                          false, plan.description->isInstrument, true, -1 });
                }

                return chain;
            };

            for (auto& setup : pluginAutomationSetups)
            {
                if (setup.skip || ! setup.valid)
                    continue;

                const auto& entry = recipe.pluginAutomation[(size_t) setup.entryIndex];
                const auto where = "pluginAutomation[" + juce::String (setup.entryIndex) + "]";
                const auto chain = simulateChainFor (setup, entry);

                const auto reportPluginMissing = [&] ()
                {
                    const auto pluginLabel =
                        entry.isBuiltin()
                            ? "built-in \"" + entry.builtin + "\" (index "
                                  + juce::String (entry.index) + ")"
                            : "external plugin \"" + entry.vendor + " / " + entry.name
                                  + "\" (ordinal " + juce::String (entry.ordinal) + ")";
                    const auto message = where + ": " + pluginLabel + " is not in the chain";

                    if (entry.optional)
                    {
                        outcome.warnings.add ("warning: " + message + " (skipped)");
                        setup.skip = true;
                    }
                    else
                    {
                        outcome.errors.add ("error: " + message);
                    }
                };

                const auto reportParamMissing = [&] (const juce::String& pluginLabel)
                {
                    const auto message = where + ": no such parameter \"" + entry.paramId
                                         + "\" on " + pluginLabel;

                    if (entry.optional)
                    {
                        outcome.warnings.add ("warning: " + message + " (skipped)");
                        setup.skip = true;
                    }
                    else
                    {
                        outcome.errors.add ("error: " + message);
                    }
                };

                const bool masterFlag = entry.scope == PluginAutomationScope::master;
                const int engineTrack = masterFlag ? -1 : setup.trackIndex;

                if (entry.isBuiltin())
                {
                    const auto pluginLabel = "built-in \"" + entry.builtin + "\"";
                    int occurrence = 0;
                    int position = -1;

                    for (int k = 0; k < (int) chain.builtins.size(); ++k)
                        if (chain.builtins[(size_t) k].typeId == entry.builtin)
                        {
                            if (occurrence == entry.index)
                            {
                                position = k;
                                break;
                            }

                            ++occurrence;
                        }

                    if (position < 0)
                    {
                        reportPluginMissing();
                        continue;
                    }

                    const auto& simulated = chain.builtins[(size_t) position];

                    if (simulated.planned || simulated.currentIndex < 0)
                    {
                        // Planned built-in insert: a scratch instance's catalogue is the
                        // same parameter list the engine will expose.
                        bool found = false;

                        for (auto& info : session.getBuiltinEffectParameters (entry.builtin))
                            if (info.paramID == entry.paramId)
                            {
                                found = true;
                                break;
                            }

                        if (! found)
                            reportParamMissing (pluginLabel);
                    }
                    else
                    {
                        const auto listing =
                            masterFlag
                                ? session.getMasterPluginAutomatableParameters (
                                      true, simulated.currentIndex)
                                : (engineTrack >= 0
                                       ? session.getTrackPluginAutomatableParameters (
                                             engineTrack, true, simulated.currentIndex)
                                       : std::vector<Session::PluginParameterInfo> {});
                        bool found = false;

                        for (auto& info : listing)
                            if (info.paramID == entry.paramId)
                            {
                                found = true;
                                break;
                            }

                        if (! found)
                            reportParamMissing (pluginLabel);
                    }
                }
                else
                {
                    const auto pluginLabel =
                        "external plugin \"" + entry.vendor + " / " + entry.name + "\"";
                    int match = -1;

                    for (int k = 0; k < (int) chain.externals.size(); ++k)
                        if (k == entry.ordinal
                            && pluginparam::sameExternalIdentity (
                                chain.externals[(size_t) k].vendor,
                                chain.externals[(size_t) k].name, entry.vendor, entry.name,
                                /*caseSensitive*/ true))
                        {
                            match = k;
                            break;
                        }

                    if (match < 0)
                        for (int k = 0; k < (int) chain.externals.size(); ++k)
                            if (pluginparam::sameExternalIdentity (
                                    chain.externals[(size_t) k].vendor,
                                    chain.externals[(size_t) k].name, entry.vendor, entry.name,
                                    /*caseSensitive*/ true))
                            {
                                match = k;
                                break;
                            }

                    if (match < 0)
                    {
                        reportPluginMissing();
                        continue;
                    }

                    const auto& simulated = chain.externals[(size_t) match];

                    if (simulated.instrument)
                    {
                        outcome.errors.add (
                            "error: " + where + ": " + pluginLabel
                            + ": plugin parameter automation is not supported for "
                              "instrument plugins");
                        continue;
                    }

                    if (simulated.planned || simulated.currentIndex < 0)
                    {
                        // A planned external insert has no parameter list before it is
                        // inserted: defer the `paramId` check to phase 2, immediately
                        // after the plugin-insertion block (see MixRecipeApply.h).
                        setup.deferredExternalParamCheck = true;
                        continue;
                    }

                    const auto listing =
                        masterFlag
                            ? session.getMasterPluginAutomatableParameters (
                                  false, simulated.currentIndex)
                            : (engineTrack >= 0
                                   ? session.getTrackPluginAutomatableParameters (
                                         engineTrack, false, simulated.currentIndex)
                                   : std::vector<Session::PluginParameterInfo> {});
                    bool found = false;

                    for (auto& info : listing)
                        if (info.paramID == entry.paramId)
                        {
                            found = true;
                            break;
                        }

                    if (! found)
                        reportParamMissing (pluginLabel);
                }
            }
        }

        if (! outcome.errors.isEmpty())
        {
            // A required plugin (or an impossible track) is missing: nothing has been
            // touched yet, so nothing is written either.
            outcome.ok = false;
            return outcome;
        }

        //==============================================================================
        // PHASE 2 - mutate. `structuralWrite` records that an existing Session call has
        // already persisted the project (they save themselves); that is what the
        // honest warning below is about.
        bool structuralWrite = false;
        const auto clipPluginLimit = session.getEdit() != nullptr
                                         ? session.getEdit()
                                               ->engine.getEngineBehaviour()
                                               .getEditLimits()
                                               .maxPluginsOnClip
                                         : 5;

        // P2-2c (M1 review): a planned EXTERNAL plugin's parameter list exists only
        // after the plugin is inserted; its deferred `paramId` check runs right after
        // the plugin-insertion block below. While such a recipe is being applied, all
        // structural saves stay suppressed so a failure there leaves the project file
        // unchanged (the successful path still writes once in the final save).
        bool hasDeferredPluginAutomation = false;

        for (auto& setup : pluginAutomationSetups)
            if (setup.valid && ! setup.skip && setup.deferredExternalParamCheck)
                hasDeferredPluginAutomation = true;

        // P1-3: `persist = false` never writes the Edit (not even through a structural
        // insert/remove/bus step); an exact apply also defers every structural write so
        // `persist = true` writes the project ONCE at the end. The suppression is lifted
        // before the final save below so that save is the only write.
        const bool writesSuppressed = ! options.persist || recipe.pluginsExact
                                      || hasDeferredPluginAutomation;
        std::unique_ptr<Session::ScopedWriteSuppression> writeSuppression;

        if (writesSuppressed)
            writeSuppression = std::make_unique<Session::ScopedWriteSuppression> (session);

        // The master fader first: every later step is relative to the same mix.
        if (recipe.masterGainDb.has_value())
        {
            if (std::abs (session.getMasterGainDb() - (float) *recipe.masterGainDb)
                > 1.0e-4f)
                exactFormChanged = true;

            if (! session.setMasterGainDb ((float) *recipe.masterGainDb))
                outcome.errors.add ("error: the master fader could not be set");
        }

        // P2-1a: an EMPTY `automation[]` entry CLEARS the track's curve. Clear those
        // before the per-track faders below: the static fader/pan setters keep an
        // existing curve untouched (they refresh the parameter to follow it), so the
        // scene's fader could never land while the old curve was still attached
        // (a scene that clears another song's curve and sets a gain of its own).
        std::set<int> preClearedEmptyAutomationTracks;

        for (const auto& automationEntry : recipe.automation)
        {
            if (! automationEntry.points.empty())
                continue;

            const auto trackIndex = automationEntry.trackIndex - 1;

            if (trackIndex < 0 || trackIndex >= numTracks)
                continue;

            if (session.getTrackVolumeAutomation (trackIndex).empty())
                continue;

            juce::String clearError;

            if (session.clearTrackVolumeAutomation (trackIndex, clearError,
                                                    /*persist*/ false))
            {
                preClearedEmptyAutomationTracks.insert (trackIndex);
                automationChanged = true;
            }
        }

        // --- per-track fader / pan / mute / solo -----------------------------------
        for (int i = 0; i < (int) recipe.tracks.size(); ++i)
        {
            const auto& entry = recipe.tracks[(size_t) i];
            const auto where = "tracks[" + juce::String (i) + "]";
            const auto trackIndex = entry.index - 1;

            if (trackIndex < 0 || trackIndex >= numTracks)
            {
                outcome.errors.add ("error: " + where + ": there is no track "
                                    + juce::String (entry.index) + " (1-based, "
                                    + juce::String (numTracks) + " audio tracks)");
                continue;
            }

            bool applied = true;

            if (entry.gainDb.has_value())
            {
                if (std::abs (session.getTrackGainDb (trackIndex) - (float) *entry.gainDb)
                    > 1.0e-4f)
                    exactFormChanged = true;

                applied = session.setTrackGainDb (trackIndex, (float) *entry.gainDb) && applied;
            }

            if (entry.pan.has_value())
            {
                if (std::abs (session.getTrackPan (trackIndex) - (float) *entry.pan)
                    > 1.0e-4f)
                    exactFormChanged = true;

                applied = session.setTrackPan (trackIndex, (float) *entry.pan) && applied;
            }

            if (entry.mute.has_value())
            {
                if (session.isTrackMuted (trackIndex) != *entry.mute)
                    exactFormChanged = true;

                applied = session.setTrackMute (trackIndex, *entry.mute) && applied;
            }

            if (entry.solo.has_value())
            {
                if (session.isTrackSolo (trackIndex) != *entry.solo)
                    exactFormChanged = true;

                applied = session.setTrackSolo (trackIndex, *entry.solo) && applied;
            }

            if (! applied)
            {
                outcome.errors.add ("error: " + where + ": " + session.getLastError());
                continue;
            }

            ++outcome.tracks;
        }

        // --- buses (cue mixes) ----------------------------------------------------
        for (int i = 0; i < (int) recipe.buses.size(); ++i)
        {
            const auto& bus = recipe.buses[(size_t) i];
            const auto where = "buses[" + juce::String (i) + "]";

            auto cueIndex = findBus (session, bus.name);
            const auto existed = cueIndex >= 0;

            if (! existed)
            {
                cueIndex = session.createCueMix (bus.name);
                structuralWrite = true;

                if (cueIndex < 0)
                {
                    outcome.errors.add ("error: " + where + ": " + session.getLastError());
                    continue;
                }
            }

            const auto info = session.getCueMix (cueIndex);

            if (info.returnTrackIndex < 0)
            {
                outcome.errors.add ("error: " + where + ": the bus has no return track");
                continue;
            }

            if (existed)
            {
                // Never re-route a bus the operator already had behind their back.
                outcome.warnings.add ("warning: bus \"" + bus.name
                                      + "\" existed (its output was left unchanged)");
            }
            else
            {
                // A MIX bus returns to the master: `createCueMix` prefers a free
                // hardware output pair (a monitoring cue), which is not part of a mix.
                session.setTrackOutputToDefault (info.returnTrackIndex);
                structuralWrite = true;
            }

            if (bus.returnGainDb.has_value())
            {
                if (std::abs (session.getTrackGainDb (info.returnTrackIndex)
                              - (float) *bus.returnGainDb)
                    > 1.0e-4f)
                    exactFormChanged = true;

                if (! session.setTrackGainDb (info.returnTrackIndex,
                                              (float) *bus.returnGainDb))
                    outcome.errors.add ("error: " + where
                                        + ": the return fader could not be set: "
                                        + session.getLastError());
            }

            ++outcome.buses;   // created OR reused: the same recipe converges
        }

        // --- sends (after the buses exist) ----------------------------------------
        for (int i = 0; i < (int) recipe.sends.size(); ++i)
        {
            const auto& send = recipe.sends[(size_t) i];
            const auto where = "sends[" + juce::String (i) + "]";
            const auto trackIndex = send.trackIndex - 1;
            const auto cueIndex = findBus (session, send.bus);

            if (cueIndex < 0)
            {
                outcome.errors.add ("error: " + where + ": unknown bus " + quoted (send.bus));
                continue;
            }

            if (trackIndex < 0 || trackIndex >= numTracks)
            {
                outcome.errors.add ("error: " + where + ": there is no track "
                                    + juce::String (send.trackIndex));
                continue;
            }

            bool applied = true;

            if (send.levelDb.has_value()
                && std::abs (session.getCueSendLevelDb (trackIndex, cueIndex)
                             - (float) *send.levelDb)
                       > 1.0e-4f)
                exactFormChanged = true;

            if (send.enabled.has_value()
                && session.isCueSendEnabled (trackIndex, cueIndex) != *send.enabled)
                exactFormChanged = true;

            // Level first: `setCueSendLevelDb` creates a send and enables it, so a
            // captured DISABLED send must be disabled AFTER the level is restored.
            if (send.levelDb.has_value())
                applied = session.setCueSendLevelDb (trackIndex, cueIndex,
                                                     (float) *send.levelDb)
                          && applied;

            if (send.enabled.has_value())
                applied = session.setCueSendEnabled (trackIndex, cueIndex, *send.enabled)
                          && applied;

            if (! applied)
            {
                outcome.errors.add ("error: " + where + ": " + session.getLastError());
                continue;
            }

            ++outcome.sends;
        }

        // --- exact plugin chains (v3 `pluginsExact`): removals, inserts, params/state -
        if (recipe.pluginsExact)
        {
            auto scopeTrackIndex = [&] (const ExactScope& scope) -> int
            {
                if (scope.kind == ExactScope::Kind::master)
                    return -1;

                if (scope.kind == ExactScope::Kind::busReturn)
                {
                    if (scope.busIndex < 0
                        || scope.busIndex >= (int) recipe.buses.size())
                        return -1;

                    const auto cue = findBus (session,
                                              recipe.buses[(size_t) scope.busIndex].name);
                    return cue >= 0 ? session.getCueMix (cue).returnTrackIndex : -1;
                }

                return scope.trackIndex;
            };

            auto scopeClipIndex = [&] (const ExactScope& scope) -> int
            {
                if (scope.kind != ExactScope::Kind::clip)
                    return -1;

                const auto index = session.findClipIndexById (scope.trackIndex,
                                                             scope.clipId);
                return index >= 0 ? index : scope.clipIndex;
            };

            auto scopeLabel = [] (const ExactScope& scope)
            {
                if (scope.kind == ExactScope::Kind::master)
                    return juce::String ("master");

                if (scope.kind == ExactScope::Kind::clip)
                    return "clip \"" + scope.clipId + "\" on track "
                           + juce::String (scope.trackIndex + 1);

                return "track " + juce::String (scope.trackIndex + 1);
            };

            // 1) remove the plugins the exact chain does not contain.
            for (auto& scope : exactScopes)
            {
                const int trackIndex = scopeTrackIndex (scope);
                const int clipIndex = scopeClipIndex (scope);

                if (scope.kind != ExactScope::Kind::master && trackIndex < 0)
                    continue;

                if (scope.kind == ExactScope::Kind::clip && clipIndex < 0)
                    continue;

                for (int index : scope.removeExternals)
                {
                    juce::String error;
                    bool removed = false;

                    if (scope.kind == ExactScope::Kind::master)
                        removed = session.removeMasterPlugin (index, error);
                    else if (scope.kind == ExactScope::Kind::clip)
                        removed = session.removeClipPlugin (trackIndex, clipIndex, index,
                                                            error);
                    else
                    {
                        removed = session.removePlugin (trackIndex, index);
                        error = session.getLastError();
                    }

                    if (! removed)
                    {
                        outcome.errors.add ("error: " + scopeLabel (scope)
                                            + ": could not remove plugin: " + error);
                        continue;
                    }

                    ++outcome.pluginsRemoved;
                    structuralWrite = true;
                }

                for (int index : scope.removeBuiltins)
                {
                    juce::String error;
                    bool removed = false;

                    if (scope.kind == ExactScope::Kind::master)
                        removed = session.removeMasterBuiltinPlugin (index, error);
                    else if (scope.kind == ExactScope::Kind::clip)
                        removed = session.removeClipBuiltinPlugin (trackIndex, clipIndex,
                                                                   index, error);
                    else
                        removed = session.removeBuiltinPlugin (trackIndex, index, error);

                    if (! removed)
                    {
                        outcome.errors.add ("error: " + scopeLabel (scope)
                                            + ": could not remove built-in effect: "
                                            + error);
                        continue;
                    }

                    ++outcome.pluginsRemoved;
                    structuralWrite = true;
                }
            }

            // 2) insert the missing plugins.
            for (auto& scope : exactScopes)
            {
                const int trackIndex = scopeTrackIndex (scope);
                const int clipIndex = scopeClipIndex (scope);

                if (scope.kind != ExactScope::Kind::master && trackIndex < 0
                    && scope.kind != ExactScope::Kind::busReturn)
                    continue;

                if (scope.kind == ExactScope::Kind::busReturn && trackIndex < 0)
                    continue;

                if (scope.kind == ExactScope::Kind::clip && clipIndex < 0)
                    continue;

                for (auto& desired : scope.builtins)
                {
                    if (! desired.insert || desired.skip)
                        continue;

                    juce::String error;
                    bool inserted = false;

                    if (scope.kind == ExactScope::Kind::master)
                        inserted = session.insertMasterBuiltinPlugin (
                            desired.plan->reference.builtin, error);
                    else if (scope.kind == ExactScope::Kind::clip)
                        inserted = session.insertClipBuiltinPlugin (
                            trackIndex, clipIndex, desired.plan->reference.builtin,
                            error);
                    else
                        inserted = session.insertBuiltinPlugin (
                            trackIndex, desired.plan->reference.builtin, error);

                    if (! inserted)
                    {
                        (desired.plan->reference.optional ? outcome.warnings
                                                          : outcome.errors)
                            .add ((desired.plan->reference.optional ? "warning: "
                                                                    : "error: ")
                                  + desired.plan->where + ": " + error);
                        desired.skip = true;
                        continue;
                    }

                    structuralWrite = true;
                    ++outcome.plugins;
                }

                for (auto& desired : scope.externals)
                {
                    if (! desired.insert || desired.skip)
                        continue;

                    if (! desired.plan->description.has_value())
                    {
                        desired.skip = true;
                        continue;
                    }

                    juce::String error;
                    bool inserted = false;
                    const auto ordinal = desired.plan->reference.ordinal.value;

                    if (scope.kind == ExactScope::Kind::master)
                        inserted = session.insertMasterPlugin (
                            *desired.plan->description, error, ordinal);
                    else if (scope.kind == ExactScope::Kind::clip)
                        inserted = session.insertClipPluginAtExternalOrdinal (
                            trackIndex, clipIndex, *desired.plan->description,
                            ordinal, error);
                    else
                    {
                        inserted = session.insertPluginAtExternalOrdinal (
                            trackIndex, *desired.plan->description, ordinal);
                        error = session.getLastError();
                    }

                    if (! inserted)
                    {
                        (desired.plan->reference.optional ? outcome.warnings
                                                          : outcome.errors)
                            .add ((desired.plan->reference.optional ? "warning: "
                                                                    : "error: ")
                                  + desired.plan->where + ": " + error);
                        desired.skip = true;
                        continue;
                    }

                    structuralWrite = true;
                    ++outcome.plugins;
                }
            }

            // 3) apply built-in params and external state to the final chains.
            for (auto& scope : exactScopes)
            {
                const int trackIndex = scopeTrackIndex (scope);
                const int clipIndex = scopeClipIndex (scope);

                if (scope.kind != ExactScope::Kind::master && trackIndex < 0)
                    continue;

                if (scope.kind == ExactScope::Kind::clip && clipIndex < 0)
                    continue;

                // Built-ins: consume the current list by type id in recipe order.
                std::vector<Session::BuiltinPluginInfo> currentBuiltins;

                if (scope.kind == ExactScope::Kind::master)
                    currentBuiltins = session.getMasterBuiltinPlugins();
                else if (scope.kind == ExactScope::Kind::clip)
                    currentBuiltins = session.getClipBuiltinPlugins (trackIndex,
                                                                     clipIndex);
                else
                    currentBuiltins = session.getTrackBuiltinPlugins (trackIndex);

                std::map<juce::String, std::vector<int>> builtinQueue;

                for (auto& info : currentBuiltins)
                    builtinQueue[info.typeId].push_back (info.pluginIndex);

                for (auto& desired : scope.builtins)
                {
                    if (desired.skip || ! desired.plan->reference.isBuiltin())
                        continue;

                    auto& queue = builtinQueue[desired.plan->reference.builtin];

                    if (queue.empty())
                        continue;

                    const auto actualIndex = queue.front();
                    queue.erase (queue.begin());

                    for (auto& [paramId, value] : desired.plan->params)
                    {
                        // Equal value is a no-op: do not mark changed/flags (and do
                        // not enter a transaction) unless it really differs.
                        const auto catalogue =
                            scope.kind == ExactScope::Kind::master
                                ? session.getMasterBuiltinPluginParameters (actualIndex)
                                : scope.kind == ExactScope::Kind::clip
                                      ? session.getClipBuiltinPluginParameters (
                                            trackIndex, clipIndex, actualIndex)
                                      : session.getBuiltinPluginParameters (
                                            trackIndex, actualIndex);
                        bool equal = false;
                        bool known = false;

                        for (auto& info : catalogue)
                            if (info.paramID.equalsIgnoreCase (paramId)
                                || info.name.equalsIgnoreCase (paramId))
                            {
                                known = true;
                                const auto clamped = juce::jlimit (
                                    info.minValue, info.maxValue, (float) value);
                                equal = info.currentValue == clamped;
                                break;
                            }

                        if (known && equal)
                            continue;

                        juce::String error;
                        bool ok = false;

                        if (scope.kind == ExactScope::Kind::master)
                            ok = session.setMasterBuiltinPluginParameter (
                                actualIndex, paramId, value, error, /*joinGesture*/ false,
                                /*persist*/ false);
                        else if (scope.kind == ExactScope::Kind::clip)
                        {
                            ok = session.setClipBuiltinPluginParameter (
                                trackIndex, clipIndex, actualIndex, paramId, value, error,
                                /*joinGesture*/ false, /*persist*/ false);

                            if (ok)
                                clipBuiltinChanged = true;
                        }
                        else
                            ok = session.setBuiltinPluginParameter (
                                trackIndex, actualIndex, paramId, value, error,
                                /*joinGesture*/ false, /*persist*/ false);

                        if (! ok)
                            outcome.errors.add ("error: " + desired.plan->where
                                                + ".params: " + error);
                        else if (scope.kind != ExactScope::Kind::clip)
                            builtinParamsChanged = true;
                    }

                    // P1-4: exact snapshots treat an absent `enabled` as enabled, so a
                    // scene re-enables a plugin an earlier scene bypassed.
                    const auto targetEnabled = desired.plan->reference.enabled.value_or (true);
                    bool currentEnabled = true;

                    for (auto& info : currentBuiltins)
                        if (info.pluginIndex == actualIndex)
                        {
                            currentEnabled = info.enabled;
                            break;
                        }

                    if (currentEnabled != targetEnabled)
                    {
                        juce::String error;
                        bool ok = false;

                        if (scope.kind == ExactScope::Kind::master)
                            ok = session.setMasterBuiltinPluginEnabled (actualIndex,
                                                                        targetEnabled,
                                                                        error, false);
                        else if (scope.kind == ExactScope::Kind::clip)
                            ok = session.setClipBuiltinPluginEnabled (trackIndex, clipIndex,
                                                                      actualIndex,
                                                                      targetEnabled, error,
                                                                      false);
                        else
                            ok = session.setBuiltinPluginEnabled (trackIndex, actualIndex,
                                                                  targetEnabled, error,
                                                                  false);

                        if (! ok)
                            outcome.warnings.add ("warning: " + desired.plan->where
                                                  + ": could not set enabled: " + error);
                        else
                            enabledChanged = true;
                    }
                }

                // Externals: consume the current list in recipe order (prefer exact
                // ordinal, then first same identity).
                std::vector<Session::PluginIdentity> currentExternals;

                if (scope.kind == ExactScope::Kind::master)
                    currentExternals = session.getMasterPlugins();
                else if (scope.kind == ExactScope::Kind::clip)
                    currentExternals = session.getClipPlugins (trackIndex, clipIndex);
                else
                    currentExternals = session.getTrackPlugins (trackIndex);

                std::vector<bool> externalUsed (currentExternals.size(), false);

                for (auto& desired : scope.externals)
                {
                    if (desired.skip || desired.plan->reference.isBuiltin())
                        continue;

                    const auto& ref = desired.plan->reference;
                    const int found = selectExactExternalIndex (currentExternals,
                                                                externalUsed, ref);

                    if (found < 0)
                        continue;

                    externalUsed[(size_t) found] = true;
                    const auto actualIndex = currentExternals[(size_t) found].index;

                    if (desired.plan->hasState && ! desired.plan->skipState)
                    {
                        juce::MemoryBlock currentState;
                        bool haveCurrent = false;
                        juce::String readError;

                        if (scope.kind == ExactScope::Kind::master)
                            haveCurrent = session.getMasterPluginState (actualIndex,
                                                                         currentState,
                                                                         readError);
                        else if (scope.kind == ExactScope::Kind::clip)
                            haveCurrent = session.getClipPluginState (trackIndex,
                                                                       clipIndex,
                                                                       actualIndex,
                                                                       currentState,
                                                                       readError);
                        else
                            haveCurrent = session.getExternalPluginState (trackIndex,
                                                                           actualIndex,
                                                                           currentState,
                                                                           readError);

                        if (! haveCurrent
                            || ! sameBlock (currentState, desired.plan->stateBytes))
                        {
                            juce::String error;
                            bool stateApplied = false;

                            if (scope.kind == ExactScope::Kind::master)
                                stateApplied = session.setMasterPluginState (
                                    actualIndex, desired.plan->stateBytes, error, false);
                            else if (scope.kind == ExactScope::Kind::clip)
                                stateApplied = session.setClipPluginState (
                                    trackIndex, clipIndex, actualIndex,
                                    desired.plan->stateBytes, error, false);
                            else
                                stateApplied = session.setExternalPluginState (
                                    trackIndex, actualIndex, desired.plan->stateBytes,
                                    error, false);

                            if (! stateApplied)
                            {
                                (ref.optional ? outcome.warnings : outcome.errors)
                                    .add ((ref.optional ? "warning: " : "error: ")
                                          + desired.plan->where + ".state: " + error);
                            }
                            else
                            {
                                ++outcome.externalStates;
                            }
                        }
                    }

                    // P1-4 enabled (exact: absent = true; re-enables a bypassed plugin).
                    {
                        const auto targetEnabled = ref.enabled.value_or (true);
                        const bool currentEnabled = currentExternals[(size_t) found].enabled;

                        if (currentEnabled != targetEnabled)
                        {
                            juce::String error;
                            bool ok = false;

                            if (scope.kind == ExactScope::Kind::master)
                                ok = session.setMasterPluginEnabled (actualIndex,
                                                                     targetEnabled, error,
                                                                     false);
                            else if (scope.kind == ExactScope::Kind::clip)
                                ok = session.setClipPluginEnabled (trackIndex, clipIndex,
                                                                   actualIndex,
                                                                   targetEnabled, error,
                                                                   false);
                            else
                                ok = session.setPluginEnabled (trackIndex, actualIndex,
                                                               targetEnabled, error, false);

                            if (! ok)
                                outcome.warnings.add ("warning: " + desired.plan->where
                                                      + ": could not set enabled: "
                                                      + error);
                            else
                                enabledChanged = true;
                        }
                    }
                }
            }
        }

        // --- the resolved plugins (last: a bus insert needs its return track) ------
        // Built-ins first (in recipe order), then external hosted plugins sorted by
        // scope + ordinal so position shifts are deterministic regardless of JSON order.
        for (auto& plan : pluginPlans)
        {
            if (recipe.pluginsExact)
                break;

            if (! plan.reference.isBuiltin())
                continue;

            auto trackIndex = plan.trackIndex;

            if (plan.target == PluginPlan::Target::busReturn)
            {
                const auto& bus = recipe.buses[(size_t) plan.busIndex];
                const auto cue = findBus (session, bus.name);
                trackIndex = cue >= 0 ? session.getCueMix (cue).returnTrackIndex : -1;

                if (trackIndex < 0)
                {
                    outcome.errors.add ("error: " + plan.where + ": the bus "
                                        + quoted (bus.name) + " disappeared");
                    continue;
                }
            }

            // --- master-bus built-in effects (no track) ---------------------------
            if (plan.target == PluginPlan::Target::master)
            {
                if (! plan.alreadyThere)
                {
                    juce::String error;

                    if (! session.insertMasterBuiltinPlugin (plan.builtinTypeId, error))
                    {
                        (plan.reference.optional ? outcome.warnings : outcome.errors)
                            .add ((plan.reference.optional ? "warning: " : "error: ")
                                  + plan.where + ": " + error);
                        continue;
                    }

                    structuralWrite = true;
                    ++outcome.plugins;
                }

                if (plan.params.empty())
                    continue;

                int masterIndex = -1;

                for (auto& info : session.getMasterBuiltinPlugins())
                    if (info.typeId == plan.builtinTypeId)
                    {
                        masterIndex = info.pluginIndex;
                        break;
                    }

                if (masterIndex < 0)
                {
                    outcome.errors.add ("error: " + plan.where
                                        + ": the master built-in disappeared");
                    continue;
                }

                for (auto& [paramId, value] : plan.params)
                {
                    juce::String error;

                    // persist=false: the recipe owns the ONE final save below (and
                    // a transient apply with persist=false must write nothing).
                    if (! session.setMasterBuiltinPluginParameter (masterIndex, paramId, value,
                                                                   error, /*joinGesture*/ false,
                                                                   /*persist*/ false))
                        outcome.errors.add ("error: " + plan.where + ".params: " + error);
                }

                continue;
            }

            // --- clip built-in effects -------------------------------------------
            if (plan.target == PluginPlan::Target::clip)
            {
                const auto clipIndex = session.findClipIndexById (plan.trackIndex,
                                                                  plan.clipId);

                if (clipIndex < 0)
                {
                    const auto message = plan.where + ": missing clip \"" + plan.clipId
                                         + "\"";

                    (plan.reference.optional ? outcome.warnings : outcome.errors)
                        .add ((plan.reference.optional ? "warning: " : "error: ")
                              + message);
                    continue;
                }

                if (plan.capacitySkip)
                    continue;   // optional over the clip limit: warning already emitted

                if (! plan.alreadyThere)
                {
                    if (session.getClipPluginListSize (plan.trackIndex, clipIndex)
                        >= clipPluginLimit)
                    {
                        const auto message = plan.where + ": clip \"" + plan.clipId
                                             + "\" is at the plugin limit ("
                                             + juce::String (clipPluginLimit) + ")";

                        (plan.reference.optional ? outcome.warnings : outcome.errors)
                            .add ((plan.reference.optional ? "warning: " : "error: ")
                                  + message
                                  + (plan.reference.optional ? "; optional plugin skipped"
                                                             : juce::String()));
                        continue;
                    }

                    juce::String error;

                    if (! session.insertClipBuiltinPlugin (plan.trackIndex, clipIndex,
                                                           plan.builtinTypeId, error))
                    {
                        (plan.reference.optional ? outcome.warnings : outcome.errors)
                            .add ((plan.reference.optional ? "warning: " : "error: ")
                                  + plan.where + ": " + error);
                        continue;
                    }

                    structuralWrite = true;
                    ++outcome.plugins;
                }

                if (plan.params.empty())
                    continue;

                int builtinIndex = -1;

                for (auto& info : session.getClipBuiltinPlugins (plan.trackIndex, clipIndex))
                    if (info.typeId == plan.builtinTypeId)
                    {
                        builtinIndex = info.pluginIndex;
                        break;
                    }

                if (builtinIndex < 0)
                {
                    outcome.errors.add ("error: " + plan.where
                                        + ": the clip built-in disappeared");
                    continue;
                }

                const auto catalogue = session.getClipBuiltinPluginParameters (
                    plan.trackIndex, clipIndex, builtinIndex);

                for (auto& [paramId, value] : plan.params)
                {
                    const Session::BuiltinParameterInfo* info = nullptr;

                    for (auto& candidate : catalogue)
                        if (candidate.paramID.equalsIgnoreCase (paramId)
                            || candidate.name.equalsIgnoreCase (paramId))
                        {
                            info = &candidate;
                            break;
                        }

                    if (info != nullptr)
                    {
                        const auto clamped = juce::jlimit (info->minValue, info->maxValue,
                                                           value);

                        if (info->currentValue == clamped)
                            continue;   // equal value: no undo step, no change, no save
                    }

                    juce::String error;

                    if (! session.setClipBuiltinPluginParameter (plan.trackIndex, clipIndex,
                                                                 builtinIndex, paramId,
                                                                 value, error,
                                                                 /*joinGesture*/ false,
                                                                 /*persist*/ false))
                    {
                        outcome.errors.add ("error: " + plan.where + ".params: " + error);
                    }
                    else
                    {
                        clipBuiltinChanged = true;
                    }
                }

                continue;
            }

            // --- track/bus built-in effects --------------------------------------
            if (! plan.alreadyThere)
            {
                juce::String error;

                if (! session.insertBuiltinPlugin (trackIndex, plan.builtinTypeId, error))
                {
                    (plan.reference.optional ? outcome.warnings : outcome.errors)
                        .add ((plan.reference.optional ? "warning: " : "error: ")
                              + plan.where + ": " + error);
                    continue;
                }

                structuralWrite = true;
                ++outcome.plugins;
            }

            if (plan.params.empty())
                continue;

            // Params apply on EVERY run: an existing built-in is UPDATED, never
            // duplicated - that is what makes re-applying a recipe converge.
            int builtinIndex = -1;

            for (auto& info : session.getTrackBuiltinPlugins (trackIndex))
                if (info.typeId == plan.builtinTypeId)
                {
                    builtinIndex = info.pluginIndex;
                    break;
                }

            if (builtinIndex < 0)
            {
                outcome.errors.add ("error: " + plan.where + ": the built-in disappeared");
                continue;
            }

            for (auto& [paramId, value] : plan.params)
            {
                juce::String error;

                // persist=false: one save for the whole recipe (below), never one
                // per parameter; and no write at all on the transient path.
                if (! session.setBuiltinPluginParameter (trackIndex, builtinIndex, paramId,
                                                         value, error, /*joinGesture*/ false,
                                                         /*persist*/ false))
                    outcome.errors.add ("error: " + plan.where + ".params: " + error);
            }
        }

        // --- external hosted plugins (track / bus return / master) ---------------
        std::vector<PluginPlan*> externalPlans;

        for (auto& plan : pluginPlans)
            if (! plan.reference.isBuiltin())
                externalPlans.push_back (&plan);

        std::stable_sort (externalPlans.begin(), externalPlans.end(),
                          [] (const PluginPlan* a, const PluginPlan* b)
                          {
                              if (a->target != b->target)
                                  return (int) a->target < (int) b->target;
                              if (a->trackIndex != b->trackIndex)
                                  return a->trackIndex < b->trackIndex;
                              if (a->clipId != b->clipId)
                                  return a->clipId < b->clipId;
                              if (a->busIndex != b->busIndex)
                                  return a->busIndex < b->busIndex;
                              return a->reference.ordinal.value
                                     < b->reference.ordinal.value;
                          });

        std::set<juce::String> seenIdentityInScope;

        for (auto* planPtr : externalPlans)
        {
            if (recipe.pluginsExact)
                break;   // exact chains were applied above

            auto& plan = *planPtr;
            const auto scopeKey = plan.target == PluginPlan::Target::clip
                                      ? juce::String ((int) plan.target) + ":"
                                            + juce::String (plan.trackIndex) + ":"
                                            + plan.clipId
                                      : juce::String ((int) plan.target) + ":"
                                            + juce::String (plan.trackIndex) + ":"
                                            + juce::String (plan.busIndex);
            const auto identityKey = scopeKey + "\x1f" + plan.reference.vendor.trim()
                                     + "\x1f" + plan.reference.name.trim();
            const bool earlierSameIdentity = seenIdentityInScope.contains (identityKey);
            const auto finishSeen = [&] () { seenIdentityInScope.insert (identityKey); };
            auto trackIndex = plan.trackIndex;
            int clipIndex = -1;

            if (plan.target == PluginPlan::Target::busReturn)
            {
                const auto& bus = recipe.buses[(size_t) plan.busIndex];
                const auto cue = findBus (session, bus.name);
                trackIndex = cue >= 0 ? session.getCueMix (cue).returnTrackIndex : -1;

                if (trackIndex < 0)
                {
                    outcome.errors.add ("error: " + plan.where + ": the bus "
                                        + quoted (bus.name) + " disappeared");
                    continue;
                }
            }
            else if (plan.target == PluginPlan::Target::clip)
            {
                clipIndex = session.findClipIndexById (trackIndex, plan.clipId);

                if (clipIndex < 0)
                {
                    const auto message = plan.where + ": missing clip \"" + plan.clipId
                                         + "\"";

                    (plan.reference.optional ? outcome.warnings : outcome.errors)
                        .add ((plan.reference.optional ? "warning: " : "error: ")
                              + message);
                    finishSeen();
                    continue;
                }
            }

            if (plan.target == PluginPlan::Target::clip && plan.capacitySkip)
            {
                finishSeen();
                continue;   // optional over the clip limit: warning already emitted
            }

            if (plan.skipState)
            {
                finishSeen();
                continue;   // a missing OPTIONAL plugin in the chain: no insert/state
            }

            const auto desiredOrdinal = plan.reference.ordinal.value;
            auto identities = scopeIdentities (plan);
            auto match = findExternalExact (identities, plan.reference);
            bool needInsert = false;
            bool clampWarning = false;

            if (match >= 0)
            {
                auto missing = false;

                for (auto& identity : identities)
                    if (identity.index == match)
                    {
                        missing = identity.missing;
                        break;
                    }

                if (missing)
                {
                    finishSeen();
                    continue;   // required was an error in phase 1; optional skipped
                }
            }
            else
            {
                const auto anyMatch = findExternalIdentity (identities, plan.reference);
                const auto count = (int) identities.size();

                if (anyMatch >= 0)
                {
                    if (externalEntryExpectsInsert (identities, plan.reference,
                                                    earlierSameIdentity))
                    {
                        // A second instance of the same plugin at the next ordinal.
                        needInsert = true;
                    }
                    else if (desiredOrdinal < count)
                    {
                        // Slot occupied by a different plugin and the same identity
                        // lives elsewhere: conflict/reorder -> never duplicate.
                        outcome.warnings.add ("warning: " + plan.where + ": plugin "
                                              + quoted (plan.reference.vendor) + " / "
                                              + quoted (plan.reference.name)
                                              + " exists at ordinal " + juce::String (anyMatch)
                                              + " instead of the requested "
                                              + juce::String (desiredOrdinal)
                                              + "; not duplicated");
                        match = anyMatch;
                    }
                    else
                    {
                        // Stray/hole ordinal for an already-present plugin: never grow.
                        outcome.warnings.add ("warning: " + plan.where + ": plugin "
                                              + quoted (plan.reference.vendor) + " / "
                                              + quoted (plan.reference.name)
                                              + " exists at ordinal " + juce::String (anyMatch)
                                              + " (requested ordinal "
                                              + juce::String (desiredOrdinal)
                                              + "); not duplicated");
                        match = anyMatch;
                    }
                }
                else
                {
                    needInsert = true;

                    if (desiredOrdinal > count)
                        clampWarning = true;
                }
            }

            // Minor M2/M4: re-check missing on a matched identity even in a
            // conflict/hole branch after live chain changes.
            if (! needInsert && match >= 0)
            {
                auto missing = false;

                for (auto& identity : identities)
                    if (identity.index == match)
                    {
                        missing = identity.missing;
                        break;
                    }

                if (missing)
                {
                    finishSeen();
                    continue;
                }
            }

            int actualIndex = match;

            if (needInsert)
            {
                if (! plan.description.has_value())
                {
                    if (! plan.scanWarningAdded)
                    {
                        const auto message = plan.where + ": plugin "
                                             + quoted (plan.reference.vendor) + " / "
                                             + quoted (plan.reference.name)
                                             + " is not in the scanned list";

                        (plan.reference.optional ? outcome.warnings : outcome.errors)
                            .add ((plan.reference.optional ? "warning: " : "error: ")
                                  + message);
                        plan.scanWarningAdded = plan.reference.optional;
                    }

                    finishSeen();
                    continue;
                }

                if (plan.target == PluginPlan::Target::clip
                    && session.getClipPluginListSize (trackIndex, clipIndex)
                           >= clipPluginLimit)
                {
                    const auto message = plan.where + ": clip \"" + plan.clipId
                                         + "\" is at the plugin limit ("
                                         + juce::String (clipPluginLimit) + ")";

                    (plan.reference.optional ? outcome.warnings : outcome.errors)
                        .add ((plan.reference.optional ? "warning: " : "error: ") + message
                              + (plan.reference.optional ? "; optional plugin skipped"
                                                         : juce::String()));
                    finishSeen();
                    continue;
                }

                const auto before = (int) identities.size();
                const auto insertOrdinal = juce::jlimit (0, before, desiredOrdinal);

                if (clampWarning)
                    outcome.warnings.add ("warning: " + plan.where + ": requested ordinal "
                                          + juce::String (desiredOrdinal)
                                          + " is past the external chain end ("
                                          + juce::String (before) + "); inserted at "
                                          + juce::String (insertOrdinal));

                juce::String error;
                const bool inserted =
                    plan.target == PluginPlan::Target::master
                        ? session.insertMasterPlugin (*plan.description, error, insertOrdinal)
                        : plan.target == PluginPlan::Target::clip
                              ? session.insertClipPluginAtExternalOrdinal (
                                    trackIndex, clipIndex, *plan.description, insertOrdinal,
                                    error)
                              : session.insertPluginAtExternalOrdinal (trackIndex,
                                                                       *plan.description,
                                                                       insertOrdinal);

                if (! inserted)
                {
                    const auto message = plan.where + ": "
                                         + (plan.target == PluginPlan::Target::master
                                                || plan.target == PluginPlan::Target::clip
                                                ? error
                                                : session.getLastError());

                    (plan.reference.optional ? outcome.warnings : outcome.errors)
                        .add ((plan.reference.optional ? "warning: " : "error: ")
                              + message);
                    finishSeen();
                    continue;
                }

                structuralWrite = true;
                ++outcome.plugins;

                if (plan.target == PluginPlan::Target::clip)
                {
                    clipIndex = session.findClipIndexById (trackIndex, plan.clipId);

                    if (clipIndex < 0)
                    {
                        const auto message = plan.where + ": missing clip \""
                                             + plan.clipId + "\"";

                        (plan.reference.optional ? outcome.warnings : outcome.errors)
                            .add ((plan.reference.optional ? "warning: " : "error: ")
                                  + message);
                        finishSeen();
                        continue;
                    }
                }

                identities = scopeIdentities (plan);
                const auto afterIndex = findExternalExact (identities, plan.reference);
                actualIndex = afterIndex >= 0
                                  ? afterIndex
                                  : [&]
                {
                    const auto any = findExternalIdentity (identities, plan.reference);
                    return any >= 0 ? any : insertOrdinal;
                }();
            }

            finishSeen();

            if (! plan.hasState || plan.skipState)
                continue;

            juce::MemoryBlock currentState;
            bool haveCurrent = false;

            if (plan.target == PluginPlan::Target::master)
            {
                juce::String readError;
                haveCurrent = session.getMasterPluginState (actualIndex, currentState,
                                                            readError);
            }
            else if (plan.target == PluginPlan::Target::clip)
            {
                juce::String readError;
                haveCurrent = session.getClipPluginState (trackIndex, clipIndex,
                                                          actualIndex, currentState,
                                                          readError);
            }
            else
            {
                juce::String readError;
                haveCurrent = session.getExternalPluginState (trackIndex, actualIndex,
                                                              currentState, readError);
            }

            if (haveCurrent && sameBlock (currentState, plan.stateBytes))
                continue;   // equal state: no undo transaction, no change

            juce::String error;
            const bool stateApplied =
                plan.target == PluginPlan::Target::master
                    ? session.setMasterPluginState (actualIndex, plan.stateBytes, error,
                                                    /*persist*/ false)
                    : plan.target == PluginPlan::Target::clip
                          ? session.setClipPluginState (trackIndex, clipIndex, actualIndex,
                                                        plan.stateBytes, error,
                                                        /*persist*/ false)
                          : session.setExternalPluginState (trackIndex, actualIndex,
                                                            plan.stateBytes, error,
                                                            /*persist*/ false);

            if (! stateApplied)
            {
                (plan.reference.optional ? outcome.warnings : outcome.errors)
                    .add ((plan.reference.optional ? "warning: " : "error: ")
                          + plan.where + ".state: " + error);
                continue;
            }

            ++outcome.externalStates;
        }

        // --- P2-2c (M1): resolve a live plugin target (shared by the deferred
        //     planned-external `paramId` check and the phase-2 curve loop) -----------
        auto resolvePluginAutomationTarget = [&] (const PluginAutomationSetup& setup,
                                                  const PluginAutomationEntry& entry,
                                                  Session::PluginParameterTarget& target,
                                                  juce::String& pluginLabel) -> bool
        {
            const bool masterFlag = entry.scope == PluginAutomationScope::master;
            int engineTrack = -1;

            if (entry.scope == PluginAutomationScope::track)
            {
                engineTrack = setup.trackIndex;
            }
            else if (entry.scope == PluginAutomationScope::bus)
            {
                engineTrack = setup.trackIndex;

                if (engineTrack < 0)
                {
                    // A bus created by this recipe earlier in phase 2.
                    const auto cue = findBus (session, entry.bus.trim());

                    if (cue >= 0)
                        engineTrack = session.getCueMix (cue).returnTrackIndex;
                }
            }

            target = Session::PluginParameterTarget {};
            target.master = masterFlag;
            target.trackIndex = masterFlag ? -1 : engineTrack;
            target.clipIndex = -1;
            target.paramID = entry.paramId;

            if (entry.isBuiltin())
            {
                pluginLabel = "built-in \"" + entry.builtin + "\" (index "
                              + juce::String (entry.index) + ")";
                const auto builtins =
                    masterFlag
                        ? (session.getEdit() != nullptr
                               ? session.getMasterBuiltinPlugins()
                               : std::vector<Session::BuiltinPluginInfo> {})
                        : (engineTrack >= 0
                               ? session.getTrackBuiltinPlugins (engineTrack)
                               : std::vector<Session::BuiltinPluginInfo> {});
                int occurrence = 0;

                for (auto& info : builtins)
                    if (info.typeId == entry.builtin)
                    {
                        if (occurrence == entry.index)
                        {
                            target.builtin = true;
                            target.typeId = info.typeId;
                            target.pluginIndex = info.pluginIndex;
                            return true;
                        }

                        ++occurrence;
                    }

                return false;
            }

            pluginLabel = "external plugin \"" + entry.vendor + " / " + entry.name
                          + "\" (ordinal " + juce::String (entry.ordinal) + ")";
            const auto identities =
                masterFlag
                    ? (session.getEdit() != nullptr
                           ? session.getMasterPlugins()
                           : std::vector<Session::PluginIdentity> {})
                    : (engineTrack >= 0
                           ? session.getTrackPlugins (engineTrack)
                           : std::vector<Session::PluginIdentity> {});
            int match = -1;

            for (auto& identity : identities)
                if (identity.index == entry.ordinal
                    && pluginparam::sameExternalIdentity (identity.vendor, identity.name,
                                                          entry.vendor, entry.name,
                                                          /*caseSensitive*/ true))
                {
                    match = identity.index;
                    break;
                }

            if (match < 0)
                for (auto& identity : identities)
                    if (pluginparam::sameExternalIdentity (identity.vendor, identity.name,
                                                           entry.vendor, entry.name,
                                                           /*caseSensitive*/ true))
                    {
                        match = identity.index;
                        break;
                    }

            for (auto& identity : identities)
                if (identity.index == match)
                {
                    target.builtin = false;
                    target.vendor = identity.vendor;
                    target.name = identity.name;
                    target.pluginIndex = identity.index;
                    return true;
                }

            return false;
        };

        // M1: check deferred `paramId`s for planned external inserts immediately
        // after the plugin-insertion block (before clip edits / automation / v4-v5
        // curves). Earlier phase-2 form fields + the insert itself may already have
        // mutated the in-memory Edit (documented exception in MixRecipeApply.h); the
        // write suppression above guarantees the project file is not saved on failure.
        bool deferredPluginAutomationFailed = false;

        for (auto& setup : pluginAutomationSetups)
        {
            if (setup.skip || ! setup.valid || ! setup.deferredExternalParamCheck)
                continue;

            const auto& entry = recipe.pluginAutomation[(size_t) setup.entryIndex];
            const auto where = "pluginAutomation[" + juce::String (setup.entryIndex) + "]";
            Session::PluginParameterTarget target;
            juce::String pluginLabel;

            if (! resolvePluginAutomationTarget (setup, entry, target, pluginLabel))
                continue;   // the final curve loop reports a missing plugin

            if (session.hasPluginParameterTarget (target))
                continue;

            const auto message = where + ": no such parameter \"" + entry.paramId
                                 + "\" on " + pluginLabel;

            if (entry.optional)
            {
                outcome.warnings.add ("warning: " + message + " (skipped)");
                setup.skip = true;
            }
            else
            {
                outcome.errors.add ("error: " + message);
                deferredPluginAutomationFailed = true;
            }
        }

        // --- sparse per-plugin `enabled` (v3 recipes without pluginsExact) ----------
        // Absent `enabled` = "do not touch" in a sparse recipe (v1/v2 never carry it);
        // an explicit true/false is applied to the matching existing/inserted plugin.
        if (! recipe.pluginsExact && ! deferredPluginAutomationFailed)
        {
            for (auto& plan : pluginPlans)
            {
                if (! plan.reference.enabled.has_value())
                    continue;

                // A plan skipped by clip capacity / a missing optional plugin is NOT
                // in the chain: never toggle enabled on some other instance.
                if (plan.capacitySkip || plan.skipState)
                    continue;

                const bool targetEnabled = *plan.reference.enabled;

                if (plan.reference.isBuiltin())
                {
                    int occurrence = 0;

                    for (auto& other : pluginPlans)
                    {
                        if (&other == &plan)
                            break;

                        if (other.target == plan.target
                            && other.trackIndex == plan.trackIndex
                            && other.busIndex == plan.busIndex
                            && other.clipId == plan.clipId
                            && other.reference.isBuiltin()
                            && other.reference.builtin == plan.reference.builtin)
                            ++occurrence;
                    }

                    std::vector<Session::BuiltinPluginInfo> current;
                    int trackIndex = plan.trackIndex;
                    int clipIndex = -1;

                    if (plan.target == PluginPlan::Target::master)
                        current = session.getMasterBuiltinPlugins();
                    else if (plan.target == PluginPlan::Target::clip)
                    {
                        clipIndex = session.findClipIndexById (plan.trackIndex,
                                                               plan.clipId);
                        if (clipIndex >= 0)
                            current = session.getClipBuiltinPlugins (plan.trackIndex,
                                                                     clipIndex);
                    }
                    else if (plan.target == PluginPlan::Target::busReturn)
                    {
                        const auto& bus = recipe.buses[(size_t) plan.busIndex];
                        const auto cue = findBus (session, bus.name);
                        trackIndex = cue >= 0 ? session.getCueMix (cue).returnTrackIndex
                                              : -1;
                        if (trackIndex >= 0)
                            current = session.getTrackBuiltinPlugins (trackIndex);
                    }
                    else
                        current = session.getTrackBuiltinPlugins (trackIndex);

                    const Session::BuiltinPluginInfo* match = nullptr;
                    int seenOfType = 0;

                    for (auto& info : current)
                        if (info.typeId == plan.reference.builtin)
                        {
                            if (seenOfType == occurrence)
                            {
                                match = &info;
                                break;
                            }
                            ++seenOfType;
                        }

                    if (match == nullptr || match->enabled == targetEnabled)
                        continue;

                    juce::String error;
                    bool ok = false;

                    if (plan.target == PluginPlan::Target::master)
                        ok = session.setMasterBuiltinPluginEnabled (
                            match->pluginIndex, targetEnabled, error, false);
                    else if (plan.target == PluginPlan::Target::clip)
                        ok = session.setClipBuiltinPluginEnabled (
                            plan.trackIndex, clipIndex, match->pluginIndex, targetEnabled,
                            error, false);
                    else if (trackIndex >= 0)
                        ok = session.setBuiltinPluginEnabled (
                            trackIndex, match->pluginIndex, targetEnabled, error, false);

                    if (! ok)
                        (plan.reference.optional ? outcome.warnings : outcome.errors)
                            .add ((plan.reference.optional ? "warning: " : "error: ")
                                  + plan.where + ".enabled: " + error);
                    else
                        enabledChanged = true;

                    continue;
                }

                const auto identities = scopeIdentities (plan);
                int match = findExternalExact (identities, plan.reference);

                if (match < 0)
                    match = findExternalIdentity (identities, plan.reference);

                if (match < 0)
                    continue;

                bool currentEnabled = true;

                for (auto& identity : identities)
                    if (identity.index == match)
                    {
                        currentEnabled = identity.enabled;
                        break;
                    }

                if (currentEnabled == targetEnabled)
                    continue;

                juce::String error;
                bool ok = false;

                if (plan.target == PluginPlan::Target::master)
                    ok = session.setMasterPluginEnabled (match, targetEnabled, error,
                                                         false);
                else if (plan.target == PluginPlan::Target::clip)
                {
                    const auto clipIndex = session.findClipIndexById (plan.trackIndex,
                                                                      plan.clipId);

                    if (clipIndex >= 0)
                        ok = session.setClipPluginEnabled (plan.trackIndex, clipIndex,
                                                           match, targetEnabled, error,
                                                           false);
                }
                else if (plan.target == PluginPlan::Target::busReturn)
                {
                    const auto& bus = recipe.buses[(size_t) plan.busIndex];
                    const auto cue = findBus (session, bus.name);
                    const auto trackIndex = cue >= 0
                                                ? session.getCueMix (cue).returnTrackIndex
                                                : -1;

                    if (trackIndex >= 0)
                        ok = session.setPluginEnabled (trackIndex, match, targetEnabled,
                                                       error, false);
                }
                else
                {
                    ok = session.setPluginEnabled (plan.trackIndex, match, targetEnabled,
                                                   error, false);
                }

                if (! ok)
                    (plan.reference.optional ? outcome.warnings : outcome.errors)
                        .add ((plan.reference.optional ? "warning: " : "error: ")
                              + plan.where + ".enabled: " + error);
                else
                    enabledChanged = true;
            }
        }

        // --- clipEdits (v3): gain / pan / source offset / pitch -------------------
        // In an EXACT snapshot clip edits are a COMPLETE snapshot: every audio clip's
        // target values come from its clipEdits[] entry (absent field/clip = default
        // 0). Compare CURRENT against TARGET and call each setter only when it differs:
        // re-applying the same scene is a no-op (no 0 intermediate step, no extra undo
        // transaction, no outcome.clipEdits increment, no save). Sparse (non-exact)
        // recipes keep touching only the fields/entries they list.
        std::unique_ptr<Session::ScopedWriteSuppression> clipEditSuppression;

        if (writeSuppression == nullptr
            && (recipe.pluginsExact || ! clipEditPlans.empty()))
            clipEditSuppression = std::make_unique<Session::ScopedWriteSuppression> (session);

        if (deferredPluginAutomationFailed)
        {
            // The deferred planned-external parameter check failed: leave every
            // later block (clip edits, automation, v4/v5 curves) untouched.
        }
        else if (recipe.pluginsExact)
        {
            std::map<std::pair<int, juce::String>, const mixrecipe::ClipEditEntry*>
                exactEdits;

            for (auto& plan : clipEditPlans)
                exactEdits[{ plan.trackIndex, plan.clipId }] = &plan.entry;

            for (int t = 0; t < numTracks; ++t)
            {
                for (auto& clipInfo : session.getClips (t))
                {
                    if (! clipInfo.isWave)
                        continue;

                    const int clipIndex = clipInfo.clipIndex;
                    const auto clipId = session.getClipId (t, clipIndex);
                    const mixrecipe::ClipEditEntry* edit = nullptr;

                    if (clipId.isNotEmpty())
                    {
                        const auto it = exactEdits.find ({ t, clipId });

                        if (it != exactEdits.end())
                            edit = it->second;
                    }

                    const auto targetGain = (float) (edit != nullptr && edit->gainDb.has_value()
                                                         ? *edit->gainDb
                                                         : 0.0);
                    const auto targetPan = (float) (edit != nullptr && edit->pan.has_value()
                                                        ? *edit->pan
                                                        : 0.0);
                    const auto targetOffset = edit != nullptr
                                                  && edit->offsetSeconds.has_value()
                                                  ? *edit->offsetSeconds
                                                  : 0.0;
                    const auto targetPitch =
                        (float) (edit != nullptr && edit->pitchSemitones.has_value()
                                      ? *edit->pitchSemitones
                                      : 0.0);

                    bool clipChanged = false;

                    if (std::abs (session.getClipGainDb (t, clipIndex) - targetGain)
                        > 1.0e-5f)
                        clipChanged = session.setClipGainDb (t, clipIndex, targetGain, false)
                                      || clipChanged;

                    if (std::abs (session.getClipPan (t, clipIndex) - targetPan)
                        > 1.0e-5f)
                        clipChanged = session.setClipPan (t, clipIndex, targetPan, false)
                                      || clipChanged;

                    if (std::abs (session.getClipOffsetSeconds (t, clipIndex)
                                  - targetOffset)
                        > 1.0e-9)
                        clipChanged = session.setClipOffsetSeconds (t, clipIndex,
                                                                    targetOffset, false)
                                      || clipChanged;

                    if (std::abs (session.getClipPitchSemitones (t, clipIndex)
                                  - targetPitch)
                        > 1.0e-5f)
                        clipChanged = session.setClipPitchSemitones (
                                          t, clipIndex, targetPitch, false)
                                      || clipChanged;

                    if (clipChanged)
                    {
                        ++outcome.clipEdits;
                        clipEditsChanged = true;
                    }
                }
            }
        }
        else
        {
            for (auto& plan : clipEditPlans)
            {
                const auto clipIndex = session.findClipIndexById (plan.trackIndex,
                                                                  plan.clipId);
                Session::ClipInfo info;

                if (clipIndex < 0
                    || ! session.getClipInfo (plan.trackIndex, clipIndex, info)
                    || ! info.isWave)
                {
                    const auto message = "clip \"" + plan.clipId + "\" on track "
                                         + juce::String (plan.trackIndex + 1)
                                         + " disappeared";

                    if (plan.entry.optional)
                        outcome.warnings.add ("warning: " + message);
                    else
                        outcome.errors.add ("error: " + message);
                    continue;
                }

                bool changed = false;

                if (plan.entry.gainDb.has_value()
                    && std::abs (info.gainDb - (float) *plan.entry.gainDb) > 1.0e-4f)
                    changed = session.setClipGainDb (plan.trackIndex, clipIndex,
                                                     (float) *plan.entry.gainDb,
                                                     /*persist*/ false)
                              || changed;

                if (plan.entry.pan.has_value()
                    && std::abs (info.pan - (float) *plan.entry.pan) > 1.0e-4f)
                    changed = session.setClipPan (plan.trackIndex, clipIndex,
                                                  (float) *plan.entry.pan, false)
                              || changed;

                if (plan.entry.offsetSeconds.has_value()
                    && std::abs (info.offsetSeconds - *plan.entry.offsetSeconds) > 1.0e-6)
                    changed = session.setClipOffsetSeconds (
                                  plan.trackIndex, clipIndex,
                                  *plan.entry.offsetSeconds, false)
                              || changed;

                if (plan.entry.pitchSemitones.has_value()
                    && std::abs (info.pitchSemitones - (float) *plan.entry.pitchSemitones)
                           > 1.0e-4f)
                    changed = session.setClipPitchSemitones (
                                  plan.trackIndex, clipIndex,
                                  (float) *plan.entry.pitchSemitones, false)
                              || changed;

                if (changed)
                {
                    ++outcome.clipEdits;
                    clipEditsChanged = true;
                }
            }
        }

        // End the local coalescing scope (one change/restart for the whole clip-edit
        // block) before the single final save below.
        clipEditSuppression.reset();

        // --- volume automation (last: a curve rides on the track's volume plugin) ---
        for (int i = 0;
             i < (int) recipe.automation.size() && ! deferredPluginAutomationFailed; ++i)
        {
            const auto& entry = recipe.automation[(size_t) i];
            const auto where = "automation[" + juce::String (i) + "]";

            if (entry.points.empty()
                && preClearedEmptyAutomationTracks.count (entry.trackIndex - 1) > 0)
            {
                // Already cleared before the track faders (see the pre-pass); the
                // entry still counts as applied exactly as the old late clear did.
                ++outcome.automation;
                continue;
            }

            std::vector<Session::VolumeAutomationPoint> points;

            for (auto& point : entry.points)
                points.push_back ({ point.timeSeconds, (float) point.gainDb,
                                    (float) point.curve });

            const auto currentCurve = session.getTrackVolumeAutomation (entry.trackIndex - 1);
            const auto gainDbAt = [] (const auto& point) { return point.gainDb; };
            const bool sameCurve = curvematch::curvesMatchWith (
                currentCurve, points, curvematch::CurveTolerance::recipeNoOp, gainDbAt,
                gainDbAt);

            if (recipe.pluginsExact && sameCurve)
                continue;   // exact repeat: no transaction, no change

            if (! sameCurve)
                automationChanged = true;

            juce::String error;

            // An EMPTY points list CLEARS the track's volume automation (a song's scene
            // without a curve must remove one another song's scene left behind).
            // `persist = false` for BOTH branches: `apply` owns the single save at its
            // end (under `options.persist`), so a transient apply (render snapshot /
            // live scene switch) writes NOTHING here and a persisted one saves ONCE.
            const auto applied = points.empty()
                                     ? session.clearTrackVolumeAutomation (entry.trackIndex - 1,
                                                                           error, /*persist*/ false)
                                     : session.setTrackVolumeAutomation (entry.trackIndex - 1,
                                                                         points, error,
                                                                         /*persist*/ false);

            if (! applied)
            {
                outcome.errors.add ("error: " + where + ": " + error);
                continue;
            }

            // Replaced, never appended: re-applying the same recipe converges.
            ++outcome.automation;
        }

        // --- v4 pan / master / pair automation (after the volume curves) ----------
        // Same contract as the volume automation block above: `persist = false` (the
        // ONE save belongs to `apply`), an empty `points` list clears (and clearing an
        // already-empty curve is a no-op), an exact (`pluginsExact`) apply whose curve
        // already matches is skipped, and a real change marks `automationChanged` so
        // an exact snapshot is written once.
        for (int i = 0;
             i < (int) recipe.panAutomation.size() && ! deferredPluginAutomationFailed; ++i)
        {
            const auto& entry = recipe.panAutomation[(size_t) i];
            const auto where = "panAutomation[" + juce::String (i) + "]";
            const auto trackIndex = entry.trackIndex - 1;
            const auto wanted = toPanCurve (entry.points);
            const auto current = session.getTrackAutomation (trackIndex,
                                                             Session::AutomationParameter::Pan);
            const bool same = sameCurve (current, wanted);

            if (recipe.pluginsExact && same)
                continue;

            if (! same)
                automationChanged = true;

            if (wanted.empty() && current.empty())
            {
                ++outcome.panAutomation;
                continue;
            }

            juce::String error;
            const auto applied =
                wanted.empty()
                    ? session.clearTrackAutomation (trackIndex, Session::AutomationParameter::Pan,
                                                    error, /*persist*/ false)
                    : session.setTrackAutomation (trackIndex, Session::AutomationParameter::Pan,
                                                  wanted, error, /*persist*/ false);

            if (! applied)
            {
                outcome.errors.add ("error: " + where + ": " + error);
                continue;
            }

            ++outcome.panAutomation;
        }

        if (recipe.masterAutomation.volume.has_value() && ! deferredPluginAutomationFailed)
        {
            const auto where = juce::String ("masterAutomation.volume");
            const auto wanted = toVolumeCurve (*recipe.masterAutomation.volume);
            const auto current = session.getMasterAutomation (Session::AutomationParameter::Volume);
            const bool same = sameCurve (current, wanted);

            if (! (recipe.pluginsExact && same))
            {
                if (! same)
                    automationChanged = true;

                if (wanted.empty() && current.empty())
                {
                    ++outcome.masterAutomation;
                }
                else
                {
                    juce::String error;
                    const auto applied =
                        wanted.empty()
                            ? session.clearMasterAutomation (
                                  Session::AutomationParameter::Volume, error, /*persist*/ false)
                            : session.setMasterAutomation (Session::AutomationParameter::Volume,
                                                           wanted, error, /*persist*/ false);

                    if (! applied)
                        outcome.errors.add ("error: " + where + ": " + error);
                    else
                        ++outcome.masterAutomation;
                }
            }
        }

        if (recipe.masterAutomation.pan.has_value() && ! deferredPluginAutomationFailed)
        {
            const auto where = juce::String ("masterAutomation.pan");
            const auto wanted = toPanCurve (*recipe.masterAutomation.pan);
            const auto current = session.getMasterAutomation (Session::AutomationParameter::Pan);
            const bool same = sameCurve (current, wanted);

            if (! (recipe.pluginsExact && same))
            {
                if (! same)
                    automationChanged = true;

                if (wanted.empty() && current.empty())
                {
                    ++outcome.masterAutomation;
                }
                else
                {
                    juce::String error;
                    const auto applied =
                        wanted.empty()
                            ? session.clearMasterAutomation (Session::AutomationParameter::Pan,
                                                             error, /*persist*/ false)
                            : session.setMasterAutomation (Session::AutomationParameter::Pan,
                                                           wanted, error, /*persist*/ false);

                    if (! applied)
                        outcome.errors.add ("error: " + where + ": " + error);
                    else
                        ++outcome.masterAutomation;
                }
            }
        }

        for (auto& plan : pairAutomationPlans)
        {
            if (deferredPluginAutomationFailed)
                break;

            const auto& entry = recipe.pairAutomation[(size_t) plan.entryIndex];
            const auto where = "pairAutomation[" + juce::String (plan.entryIndex) + "]";

            if (entry.volume.has_value())
            {
                const auto wanted = toVolumeCurve (*entry.volume);
                const auto current = session.getPairAutomation (
                    plan.groupIndex, Session::AutomationParameter::Volume);
                const bool same = sameCurve (current, wanted);

                if (! (recipe.pluginsExact && same))
                {
                    if (! same)
                        automationChanged = true;

                    if (wanted.empty() && current.empty())
                    {
                        ++outcome.pairAutomation;
                    }
                    else
                    {
                        juce::String error;
                        const auto applied =
                            wanted.empty()
                                ? session.clearPairAutomation (
                                      plan.groupIndex, Session::AutomationParameter::Volume,
                                      error, /*persist*/ false)
                                : session.setPairAutomation (
                                      plan.groupIndex, Session::AutomationParameter::Volume,
                                      wanted, error, /*persist*/ false);

                        if (! applied)
                            outcome.errors.add ("error: " + where + ".volume: " + error);
                        else
                            ++outcome.pairAutomation;
                    }
                }
            }

            if (entry.pan.has_value())
            {
                const auto wanted = toPanCurve (*entry.pan);
                const auto current = session.getPairAutomation (
                    plan.groupIndex, Session::AutomationParameter::Pan);
                const bool same = sameCurve (current, wanted);

                if (! (recipe.pluginsExact && same))
                {
                    if (! same)
                        automationChanged = true;

                    if (wanted.empty() && current.empty())
                    {
                        ++outcome.pairAutomation;
                    }
                    else
                    {
                        juce::String error;
                        const auto applied =
                            wanted.empty()
                                ? session.clearPairAutomation (
                                      plan.groupIndex, Session::AutomationParameter::Pan,
                                      error, /*persist*/ false)
                                : session.setPairAutomation (
                                      plan.groupIndex, Session::AutomationParameter::Pan,
                                      wanted, error, /*persist*/ false);

                        if (! applied)
                            outcome.errors.add ("error: " + where + ".pan: " + error);
                        else
                            ++outcome.pairAutomation;
                    }
                }
            }
        }

        // --- v5 pluginAutomation (last: after the chain AND v4 curves are settled) --
        // Same contract as the v4 automation blocks: `persist = false` (apply owns the
        // ONE save), an empty `points` list clears, an exact (`pluginsExact`) apply
        // whose curve already matches is skipped, and a real change marks
        // `pluginAutomationChanged` so an exact snapshot is written once. Targets were
        // resolved in phase 1; a plugin inserted by this recipe (or a bus it created)
        // gets a fresh target here against the live final chain. NOTE: the exact
        // same-curve skip is deliberately `pluginsExact`-only — a sparse repeat applies
        // the identical curve again and writes as a form recipe (same as v4).
        for (auto& setup : pluginAutomationSetups)
        {
            if (deferredPluginAutomationFailed)
                break;

            if (setup.skip || ! setup.valid)
                continue;

            const auto& entry = recipe.pluginAutomation[(size_t) setup.entryIndex];
            const auto where = "pluginAutomation[" + juce::String (setup.entryIndex) + "]";
            Session::PluginParameterTarget target;
            juce::String pluginLabel;
            const bool pluginFound =
                resolvePluginAutomationTarget (setup, entry, target, pluginLabel);

            if (! pluginFound)
            {
                const auto message = where + ": " + pluginLabel + " is not in the chain";

                if (entry.optional)
                    outcome.warnings.add ("warning: " + message + " (skipped)");
                else
                    outcome.errors.add ("error: " + message);

                continue;
            }

            if (! session.hasPluginParameterTarget (target))
            {
                const auto message = where + ": no such parameter \"" + entry.paramId
                                     + "\" on " + pluginLabel;

                if (entry.optional)
                    outcome.warnings.add ("warning: " + message + " (skipped)");
                else
                    outcome.errors.add ("error: " + message);

                continue;
            }

            const auto wanted = toPluginCurve (entry.points);
            const auto current = session.getPluginParameterAutomation (target);
            const bool same = samePluginCurve (current, wanted);

            if (recipe.pluginsExact && same)
                continue;

            if (! same)
                pluginAutomationChanged = true;

            if (wanted.empty() && current.empty())
            {
                ++outcome.pluginAutomation;
                continue;
            }

            juce::String error;
            const bool applied =
                wanted.empty()
                    ? session.clearPluginParameterAutomation (target, error,
                                                              /*persist*/ false)
                    : session.setPluginParameterAutomation (target, wanted, error,
                                                            /*persist*/ false);

            if (! applied)
            {
                outcome.errors.add ("error: " + where + ": " + error);
                continue;
            }

            ++outcome.pluginAutomation;
        }

        outcome.ok = outcome.errors.isEmpty();

        // End the write-suppression scope BEFORE the single final save (or the
        // failure bookkeeping below); the destructor emits one coalesced change
        // message + playback restart if anything structural changed.
        if (writeSuppression)
            writeSuppression.reset();

        if (outcome.ok)
        {
            if (options.persist)
            {
                if (recipe.pluginsExact)
                {
                    // Exact snapshot: write ONLY when something actually changed.
                    // Re-applying the same scene (same chains/states/params/enabled,
                    // same faders/sends/automation/clip edits) is a no-op for the file.
                    const bool anythingChanged = structuralWrite
                                                 || outcome.externalStates > 0
                                                 || clipBuiltinChanged
                                                 || builtinParamsChanged
                                                 || enabledChanged
                                                 || clipEditsChanged
                                                 || exactFormChanged
                                                 || automationChanged
                                                 || pluginAutomationChanged;

                    if (anythingChanged)
                    {
                        session.save();
                        session.writeMarkerAuditCopy();
                    }
                }
                else
                {
                    // Sparse recipe: a recipe that only names external plugins (or clip
                    // plugins/clip edits) and changed nothing writes NOTHING: repeating
                    // it N times adds no save. Any non-external form field keeps the old
                    // contract: one save for the whole recipe + the audit copy.
                    bool onlyExternalRecipe = ! recipe.masterGainDb.has_value()
                                              && recipe.tracks.empty()
                                              && recipe.sends.empty()
                                              && recipe.automation.empty()
                                              && recipe.panAutomation.empty()
                                              && ! recipe.masterAutomation.hasAnyCurve()
                                              && recipe.pairAutomation.empty()
                                              && recipe.pluginAutomation.empty();

                    if (onlyExternalRecipe)
                    {
                        for (auto& bus : recipe.buses)
                        {
                            if (bus.returnGainDb.has_value())
                                onlyExternalRecipe = false;

                            for (auto& plugin : bus.plugins)
                                if (plugin.isBuiltin())
                                    onlyExternalRecipe = false;
                        }

                        for (auto& entry : recipe.plugins)
                            if (entry.plugin.isBuiltin())
                                onlyExternalRecipe = false;

                        for (auto& reference : recipe.masterPlugins)
                            if (reference.isBuiltin())
                                onlyExternalRecipe = false;
                    }

                    const bool convergedExternalOnly = onlyExternalRecipe
                                                       && ! structuralWrite
                                                       && outcome.externalStates == 0
                                                       && ! clipBuiltinChanged
                                                       && ! enabledChanged
                                                       && ! clipEditsChanged;

                    if (! convergedExternalOnly)
                    {
                        session.save();
                        session.writeMarkerAuditCopy();
                    }
                }
            }
        }
        else if (structuralWrite)
        {
            if (writesSuppressed)
            {
                // A transient apply (`persist = false`) must leave the file as it was;
                // an exact persisted apply saved structural changes only in memory, so
                // write them once now (same honest contract as the sparse path).
                // P2-2c M1: a failed deferred planned-external parameter check never
                // writes either — the file stays as it was before the apply.
                if (options.persist && recipe.pluginsExact
                    && ! deferredPluginAutomationFailed)
                {
                    session.save();
                    session.writeMarkerAuditCopy();
                    outcome.warnings.add ("warning: the project was saved before the failure");
                }
            }
            else
            {
                // Those Session calls save by themselves: the project on disk is NOT the
                // pre-run one, and saying otherwise would be a lie.
                outcome.warnings.add ("warning: the project was saved before the failure");
            }
        }

        return outcome;
    }
}
