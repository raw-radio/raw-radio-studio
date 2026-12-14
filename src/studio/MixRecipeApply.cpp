// raw-radio-studio — apply a JSON mix recipe (see MixRecipeApply.h).

#include "MixRecipeApply.h"

#include <optional>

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

        bool alreadyHosts (Session& session, int trackIndex, const PluginRef& reference)
        {
            for (auto& plugin : session.getTrackPlugins (trackIndex))
                if (plugin.vendor.trim() == reference.vendor
                    && plugin.name.trim() == reference.name)
                    return true;

            return false;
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

    Outcome apply (Session& session, const Recipe& recipe, PluginHost& host)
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
                busReturn
            };

            Target target = Target::track;
            int trackIndex = 0;   ///< Target::track
            int busIndex = 0;     ///< Target::busReturn (into `recipe.buses`)
            PluginRef reference;
            juce::String where;
            std::optional<juce::PluginDescription> description;
            bool alreadyThere = false;
        };

        std::vector<PluginPlan> pluginPlans;

        auto planPlugin = [&] (PluginPlan plan, bool alreadyThere)
        {
            plan.alreadyThere = alreadyThere;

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

            PluginPlan plan;
            plan.target = PluginPlan::Target::track;
            plan.trackIndex = trackIndex;
            plan.reference = entry.plugin;
            plan.where = where;
            planPlugin (std::move (plan), alreadyHosts (session, trackIndex, entry.plugin));
        }

        for (int b = 0; b < (int) recipe.buses.size(); ++b)
        {
            const auto& bus = recipe.buses[(size_t) b];
            const auto cue = findBus (session, bus.name);
            const auto returnTrack = cue >= 0 ? session.getCueMix (cue).returnTrackIndex : -1;

            for (int p = 0; p < (int) bus.plugins.size(); ++p)
            {
                PluginPlan plan;
                plan.target = PluginPlan::Target::busReturn;
                plan.busIndex = b;
                plan.reference = bus.plugins[(size_t) p];
                plan.where = "buses[" + juce::String (b) + "].plugins["
                             + juce::String (p) + "]";

                planPlugin (std::move (plan),
                            returnTrack >= 0
                                && alreadyHosts (session, returnTrack,
                                                 bus.plugins[(size_t) p]));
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

            if (send.enabled.has_value())
                applied = session.setCueSendEnabled (trackIndex, cueIndex, *send.enabled)
                          && applied;

            if (send.levelDb.has_value())
                applied = session.setCueSendLevelDb (trackIndex, cueIndex,
                                                     (float) *send.levelDb)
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
            if (plan.alreadyThere || ! plan.description.has_value())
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

            if (session.insertPlugin (trackIndex, *plan.description))
            {
                structuralWrite = true;
                ++outcome.plugins;
                continue;
            }

            const auto message = plan.where + ": " + session.getLastError();

            (plan.reference.optional ? outcome.warnings : outcome.errors)
                .add ((plan.reference.optional ? "warning: " : "error: ") + message);
        }

        outcome.ok = outcome.errors.isEmpty();

        if (outcome.ok)
        {
            // ONE write for the whole recipe + the audit copy, the normal path.
            session.save();
            session.writeMarkerAuditCopy();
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
