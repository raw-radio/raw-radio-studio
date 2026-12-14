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
            outcome.result = ScanResult::timedOut;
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

        // The master fader first: every later step is relative to the same mix.
        if (recipe.masterGainDb.has_value())
            session.setMasterGainDb ((float) *recipe.masterGainDb);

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

        /** Inserts `reference` on `trackIndex` unless the chain already hosts it.
            `optional: true` turns a miss/refusal into a `warning: …` line; otherwise
            it is an `error: …` and the recipe fails. */
        auto insertReference = [&] (int trackIndex, const PluginRef& reference,
                                    const juce::String& where)
        {
            if (alreadyHosts (session, trackIndex, reference))
                return;   // idempotent: the plugin is already in this chain

            const auto known = findKnownPlugin (host, reference);

            if (! known.has_value())
            {
                const auto message = where + ": plugin " + quoted (reference.vendor) + " / "
                                     + quoted (reference.name) + " is not in the scanned list";

                (reference.optional ? outcome.warnings : outcome.errors)
                    .add ((reference.optional ? "warning: " : "error: ") + message);
                return;
            }

            if (! session.insertPlugin (trackIndex, *known))
            {
                const auto message = where + ": " + session.getLastError();

                (reference.optional ? outcome.warnings : outcome.errors)
                    .add ((reference.optional ? "warning: " : "error: ") + message);
                return;
            }

            ++outcome.plugins;
        };

        // --- buses (cue mixes) ----------------------------------------------------
        for (int i = 0; i < (int) recipe.buses.size(); ++i)
        {
            const auto& bus = recipe.buses[(size_t) i];
            const auto where = "buses[" + juce::String (i) + "]";

            auto cueIndex = findBus (session, bus.name);

            if (cueIndex < 0)
            {
                cueIndex = session.createCueMix (bus.name);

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

            // A MIX bus returns to the master: `createCueMix` prefers a free hardware
            // output pair (a monitoring cue), which would leave it out of the mix.
            session.setTrackOutputToDefault (info.returnTrackIndex);

            if (bus.returnGainDb.has_value())
                session.setTrackGainDb (info.returnTrackIndex, (float) *bus.returnGainDb);

            for (int p = 0; p < (int) bus.plugins.size(); ++p)
                insertReference (info.returnTrackIndex, bus.plugins[(size_t) p],
                                 where + ".plugins[" + juce::String (p) + "]");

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

        // --- track plugins (last: a plugin on a bus is a return-chain insert) ------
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

            insertReference (trackIndex, entry.plugin, where);
        }

        outcome.ok = outcome.errors.isEmpty();

        if (outcome.ok)
        {
            // ONE write for the whole recipe + the audit copy, the normal path.
            session.save();
            session.writeMarkerAuditCopy();
        }

        return outcome;
    }
}
