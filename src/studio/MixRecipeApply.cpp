// raw-radio-studio — apply a JSON mix recipe (see MixRecipeApply.h).

#include "MixRecipeApply.h"

#include <cstring>
#include <optional>
#include <set>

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

        /** The scanned plugin with EXACTLY this vendor + name (trimmed). */
        std::optional<juce::PluginDescription> findKnownPlugin (PluginHost& host,
                                                                const PluginRef& reference)
        {
            for (auto& description : host.getKnownPlugins ({}, PluginHost::PluginFilter::all))
                if (description.manufacturerName.trim() == reference.vendor
                    && description.name.trim() == reference.name)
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

        bool alreadyHostsAt (const std::vector<Session::PluginIdentity>& identities,
                             const PluginRef& reference)
        {
            for (auto& plugin : identities)
                if (plugin.index == reference.ordinal
                    && plugin.vendor.trim() == reference.vendor
                    && plugin.name.trim() == reference.name)
                    return true;

            return false;
        }

        juce::String duplicateKey (const juce::String& scope, const PluginRef& reference)
        {
            return scope + "\x1f" + reference.vendor + "\x1f" + reference.name + "\x1f"
                   + juce::String (reference.ordinal);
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

    Outcome apply (Session& session, const Recipe& recipe, PluginHost& host,
                   ApplyOptions options)
    {
        Outcome outcome;

        if (session.getEdit() == nullptr)
        {
            outcome.errors.add ("error: no session is open");
            return outcome;
        }

        const auto numTracks = session.getNumAudioTracks();

        //==============================================================================
        // PHASE 1 - resolve every plugin, read-only.
        //
        // `createCueMix`, `setTrackOutputToDefault` and `insertPlugin` SAVE the project
        // themselves, so a required plugin discovered missing half way through would
        // already have written the faders. Resolution happens first for that reason:
        // a miss here returns before the first Session call.
        struct PluginPlan
        {
            enum class Target
            {
                track,
                busReturn,
                master
            };

            Target target = Target::track;
            int trackIndex = 0;   ///< Target::track
            int busIndex = 0;     ///< Target::busReturn (into `recipe.buses`)
            PluginRef reference;
            juce::String where;
            std::optional<juce::PluginDescription> description;   ///< external only
            juce::String builtinTypeId;                           ///< built-in only
            std::vector<std::pair<juce::String, float>> params;   ///< resolved ids
            bool hasState = false;                                ///< external state decoded
            juce::MemoryBlock stateBytes;
            bool alreadyThere = false;
        };

        std::vector<PluginPlan> pluginPlans;
        std::set<juce::String> seenExternalKeys;

        auto findParameter = [] (const std::vector<Session::BuiltinParameterInfo>& catalogue,
                                 const juce::String& key)
            -> const Session::BuiltinParameterInfo*
        {
            for (auto& info : catalogue)
                if (info.paramID.equalsIgnoreCase (key) || info.name.equalsIgnoreCase (key))
                    return &info;

            return nullptr;
        };

        auto planPlugin = [&] (PluginPlan plan, bool alreadyThere)
        {
            plan.alreadyThere = alreadyThere;

            if (plan.reference.isBuiltin())
            {
                if (plan.reference.ordinal != 0)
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

            if (plan.reference.ordinal < 0)
            {
                outcome.errors.add ("error: " + plan.where
                                    + ": ordinal must be a non-negative integer");
                return;
            }

            if (recipe.version > 0 && recipe.version < 2
                && (plan.reference.ordinal > 0 || plan.reference.state.isNotEmpty()))
            {
                outcome.errors.add ("error: " + plan.where
                                    + ": ordinal/state require version 2");
                return;
            }

            if (plan.reference.state.isNotEmpty())
            {
                juce::String stateError;

                if (! decodePluginStateBase64 (plan.reference.state, plan.stateBytes, stateError))
                {
                    outcome.errors.add ("error: " + plan.where + ".state: " + stateError);
                    return;
                }

                plan.hasState = true;
            }

            if (! alreadyThere)
                plan.description = findKnownPlugin (host, plan.reference);

            if (! alreadyThere && ! plan.description.has_value())
            {
                const auto message = plan.where + ": plugin " + quoted (plan.reference.vendor)
                                     + " / " + quoted (plan.reference.name)
                                     + " is not in the scanned list";

                (plan.reference.optional ? outcome.warnings : outcome.errors)
                    .add ((plan.reference.optional ? "warning: " : "error: ") + message);
            }

            pluginPlans.push_back (std::move (plan));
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

            if (! entry.plugin.isBuiltin())
            {
                const auto key = "track:" + juce::String (trackIndex) + "\x1f"
                                 + duplicateKey ("", entry.plugin);

                if (! seenExternalKeys.insert (key).second)
                {
                    outcome.errors.add ("error: " + where
                                        + ": duplicate external plugin "
                                        + quoted (entry.plugin.vendor) + " / "
                                        + quoted (entry.plugin.name) + " at ordinal "
                                        + juce::String (entry.plugin.ordinal));
                    continue;
                }
            }

            PluginPlan plan;
            plan.target = PluginPlan::Target::track;
            plan.trackIndex = trackIndex;
            plan.reference = entry.plugin;
            plan.where = where;

            bool alreadyThere = false;

            if (entry.plugin.isBuiltin())
            {
                for (auto& info : session.getTrackBuiltinPlugins (trackIndex))
                    if (info.typeId == entry.plugin.builtin)
                        alreadyThere = true;
            }
            else
            {
                alreadyThere = alreadyHostsAt (session.getTrackPlugins (trackIndex),
                                               entry.plugin);
            }

            planPlugin (std::move (plan), alreadyThere);
        }

        for (int b = 0; b < (int) recipe.buses.size(); ++b)
        {
            const auto& bus = recipe.buses[(size_t) b];
            const auto cue = findBus (session, bus.name);
            const auto returnTrack = cue >= 0 ? session.getCueMix (cue).returnTrackIndex : -1;

            for (int p = 0; p < (int) bus.plugins.size(); ++p)
            {
                const auto& reference = bus.plugins[(size_t) p];

                if (! reference.isBuiltin())
                {
                    const auto key = "bus:" + bus.name + "\x1f"
                                     + duplicateKey ("", reference);

                    if (! seenExternalKeys.insert (key).second)
                    {
                        outcome.errors.add ("error: buses[" + juce::String (b)
                                            + "].plugins[" + juce::String (p)
                                            + "]: duplicate external plugin "
                                            + quoted (reference.vendor) + " / "
                                            + quoted (reference.name) + " at ordinal "
                                            + juce::String (reference.ordinal));
                        continue;
                    }
                }

                PluginPlan plan;
                plan.target = PluginPlan::Target::busReturn;
                plan.busIndex = b;
                plan.reference = reference;
                plan.where = "buses[" + juce::String (b) + "].plugins["
                             + juce::String (p) + "]";

                bool alreadyThere = false;

                if (returnTrack >= 0)
                {
                    if (reference.isBuiltin())
                    {
                        for (auto& info : session.getTrackBuiltinPlugins (returnTrack))
                            if (info.typeId == reference.builtin)
                                alreadyThere = true;
                    }
                    else
                    {
                        alreadyThere = alreadyHostsAt (session.getTrackPlugins (returnTrack),
                                                       reference);
                    }
                }

                planPlugin (std::move (plan), alreadyThere);
            }
        }

        // Master bus: built-in effects (FR-MM-8) and, in v2, external hosted plugins.
        for (int i = 0; i < (int) recipe.masterPlugins.size(); ++i)
        {
            const auto& reference = recipe.masterPlugins[(size_t) i];

            if (! reference.isBuiltin())
            {
                const auto key = "master\x1f" + duplicateKey ("", reference);

                if (! seenExternalKeys.insert (key).second)
                {
                    outcome.errors.add ("error: masterPlugins[" + juce::String (i)
                                        + "]: duplicate external plugin "
                                        + quoted (reference.vendor) + " / "
                                        + quoted (reference.name) + " at ordinal "
                                        + juce::String (reference.ordinal));
                    continue;
                }
            }

            PluginPlan plan;
            plan.target = PluginPlan::Target::master;
            plan.reference = reference;
            plan.where = "masterPlugins[" + juce::String (i) + "]";

            bool alreadyThere = false;

            if (reference.isBuiltin())
            {
                for (auto& info : session.getMasterBuiltinPlugins())
                    if (info.typeId == reference.builtin)
                        alreadyThere = true;
            }
            else
            {
                alreadyThere = alreadyHostsAt (session.getMasterPlugins(), reference);
            }

            planPlugin (std::move (plan), alreadyThere);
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


        // The master fader first: every later step is relative to the same mix.
        if (recipe.masterGainDb.has_value()
            && ! session.setMasterGainDb ((float) *recipe.masterGainDb))
            outcome.errors.add ("error: the master fader could not be set");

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
                applied = session.setTrackGainDb (trackIndex, (float) *entry.gainDb) && applied;

            if (entry.pan.has_value())
                applied = session.setTrackPan (trackIndex, (float) *entry.pan) && applied;

            if (entry.mute.has_value())
                applied = session.setTrackMute (trackIndex, *entry.mute) && applied;

            if (entry.solo.has_value())
                applied = session.setTrackSolo (trackIndex, *entry.solo) && applied;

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

            if (bus.returnGainDb.has_value()
                && ! session.setTrackGainDb (info.returnTrackIndex, (float) *bus.returnGainDb))
                outcome.errors.add ("error: " + where + ": the return fader could not be set: "
                                    + session.getLastError());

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

        // --- the resolved plugins (last: a bus insert needs its return track) ------
        for (auto& plan : pluginPlans)
        {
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

            // --- master-bus plugins (built-in effects + v2 external) --------------
            if (plan.target == PluginPlan::Target::master)
            {
                if (plan.reference.isBuiltin())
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
                        if (! session.setMasterBuiltinPluginParameter (masterIndex, paramId,
                                                                       value, error,
                                                                       /*persist*/ false))
                            outcome.errors.add ("error: " + plan.where + ".params: " + error);
                    }

                    continue;
                }

                // external plugin on the master chain
                int masterIndex = plan.reference.ordinal;

                if (! plan.alreadyThere)
                {
                    if (! plan.description.has_value())
                        continue;

                    const int before = (int) session.getMasterPlugins().size();
                    juce::String error;

                    if (! session.insertMasterPlugin (*plan.description, error))
                    {
                        (plan.reference.optional ? outcome.warnings : outcome.errors)
                            .add ((plan.reference.optional ? "warning: " : "error: ")
                                  + plan.where + ": " + error);
                        continue;
                    }

                    structuralWrite = true;
                    ++outcome.plugins;
                    masterIndex = before;
                }

                if (plan.hasState)
                {
                    juce::String error;

                    if (session.setMasterPluginState (masterIndex, plan.stateBytes, error,
                                                      /*persist*/ false))
                    {
                        ++outcome.externalStates;
                    }
                    else
                    {
                        (plan.reference.optional ? outcome.warnings : outcome.errors)
                            .add ((plan.reference.optional ? "warning: " : "error: ")
                                  + plan.where + ".state: " + error);
                    }
                }

                continue;
            }

            // --- built-in effects ------------------------------------------------
            if (plan.reference.isBuiltin())
            {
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

                continue;
            }

            // --- external hosted plugins (track insert / bus return) --------------
            {
                int externalIndex = plan.reference.ordinal;

                if (! plan.alreadyThere)
                {
                    if (! plan.description.has_value())
                        continue;

                    const int before = (int) session.getTrackPlugins (trackIndex).size();

                    if (! session.insertPlugin (trackIndex, *plan.description))
                    {
                        const auto message = plan.where + ": " + session.getLastError();

                        (plan.reference.optional ? outcome.warnings : outcome.errors)
                            .add ((plan.reference.optional ? "warning: " : "error: ")
                                  + message);
                        continue;
                    }

                    structuralWrite = true;
                    ++outcome.plugins;
                    externalIndex = before;
                }

                if (plan.hasState)
                {
                    juce::String error;

                    if (session.setExternalPluginState (trackIndex, externalIndex,
                                                        plan.stateBytes, error,
                                                        /*persist*/ false))
                    {
                        ++outcome.externalStates;
                    }
                    else
                    {
                        (plan.reference.optional ? outcome.warnings : outcome.errors)
                            .add ((plan.reference.optional ? "warning: " : "error: ")
                                  + plan.where + ".state: " + error);
                    }
                }
            }
        }

        // --- volume automation (last: a curve rides on the track's volume plugin) ---
        for (int i = 0; i < (int) recipe.automation.size(); ++i)
        {
            const auto& entry = recipe.automation[(size_t) i];
            const auto where = "automation[" + juce::String (i) + "]";

            std::vector<Session::VolumeAutomationPoint> points;

            for (auto& point : entry.points)
                points.push_back ({ point.timeSeconds, (float) point.gainDb,
                                    (float) point.curve });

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

        outcome.ok = outcome.errors.isEmpty();

        if (outcome.ok)
        {
            if (options.persist)
            {
                // ONE write for the whole recipe + the audit copy, the normal path.
                // An equal external state is a no-op inside `setExternalPluginState`
                // (no undo step / no save of its own); the recipe still owns this one.
                session.save();
                session.writeMarkerAuditCopy();
            }
        }
        else if (structuralWrite)
        {
            // Those Session calls save by themselves: the project on disk is NOT the
            // pre-run one, and saying otherwise would be a lie.
            outcome.warnings.add ("warning: the project was saved before the failure");
        }

        return outcome;
    }
}
