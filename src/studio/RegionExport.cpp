// raw-radio-studio — export the marked regions (see RegionExport.h).

#include "RegionExport.h"

#include <atomic>

#include "studio/Session.h"
#include "studio/WavExport.h"

namespace rrs::regionexport
{
    namespace
    {
        /** Renders one planned region through the shared `WavExport` and waits for it
            while pumping the message loop (the renderer's callback arrives there).
            The deadline is generous — a region takes a fraction of its own duration —
            and only exists so a wedged render cannot hang the app forever. */
        bool renderOne (tracktion::Edit& edit, const PlannedRegion& planned,
                        CompletedRegion& completed, juce::String& error)
        {
            std::atomic<bool> finished { false };
            bool succeeded = false;
            juce::String message;

            auto handle = WavExport::start (edit, planned.destination,
                                            [&] (bool success, juce::File, juce::String text)
                                            {
                                                succeeded = success;
                                                message = text;
                                                finished.store (true);
                                            },
                                            /*suppressMetronome*/ true,
                                            { planned.region.startSeconds,
                                              planned.region.endSeconds });

            if (handle == nullptr)
            {
                error = "could not start the offline render";
                return false;
            }

            const auto duration = juce::jmax (0.0, planned.region.endSeconds
                                                       - planned.region.startSeconds);
            const auto deadline = juce::Time::getMillisecondCounterHiRes()
                                  + 30000.0 + duration * 3000.0;

            while (! finished.load() && juce::Time::getMillisecondCounterHiRes() < deadline)
                juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

            handle.reset();

            if (! finished.load() || ! succeeded)
            {
                error = message.isNotEmpty() ? message : juce::String ("the render timed out");
                return false;
            }

            completed.plan = planned;
            completed.seconds = duration;
            return true;
        }
    }

    std::vector<RegionSpan> regionsFromSession (const Session& session)
    {
        std::vector<RegionSpan> regions;

        // `getMarkers()` is already ordered by time; only real ranges are regions.
        for (auto& marker : session.getMarkers())
            if (marker.isRegion)
                regions.push_back ({ marker.startSeconds, marker.endSeconds, marker.name,
                                     marker.markerId });

        return regions;
    }

    juce::File defaultOutDirectory (const Session& session)
    {
        const auto studio = session.getStudioDirectory();

        if (studio != juce::File())
            return studio.getChildFile ("Renders");

        // An ordinary session has no cm root: keep the sidecar shape the app already
        // uses (`<session dir>/studio/...`) instead of inventing a folder elsewhere.
        return session.getEditFile().getParentDirectory()
                     .getChildFile ("studio")
                     .getChildFile ("Renders");
    }

    PlannedRegion planOne (const RegionSpan& region, int index, const juce::File& outDir)
    {
        outDir.createDirectory();

        juce::StringArray usedNames;
        const auto base = baseFileName (index, sanitizeLabel (region.label));

        PlannedRegion planned;
        planned.index = index;
        planned.region = region;
        planned.destination = outDir.getChildFile (uniqueFileName (base, usedNames));
        return planned;
    }

    std::vector<PlannedRegion> planAll (const std::vector<RegionSpan>& regions,
                                        const juce::File& outDir)
    {
        std::vector<PlannedRegion> plans;

        if (regions.empty())
            return plans;   // nothing to write: do not create the folder either

        outDir.createDirectory();

        juce::StringArray usedNames;
        int index = 0;

        for (auto& region : regions)
        {
            ++index;

            PlannedRegion planned;
            planned.index = index;
            planned.region = region;
            planned.destination = outDir.getChildFile (
                uniqueFileName (baseFileName (index, sanitizeLabel (region.label)), usedNames));
            plans.push_back (std::move (planned));
        }

        return plans;
    }

    Outcome exportPlanned (Session& session, const std::vector<PlannedRegion>& plans,
                           const Progress& onWritten)
    {
        Outcome outcome;

        if (session.getEdit() == nullptr)
        {
            outcome.errors.add ("error: no session is open");
            return outcome;
        }

        if (session.isRecording())
        {
            outcome.errors.add ("error: a take is recording - stop it before exporting");
            return outcome;
        }

        if (plans.empty())
            return outcome;

        // The offline renderer frees the live playback context (and with it input
        // monitoring) and never rebuilds it; capture once for the whole batch and
        // restore it at the end. Solo is a LISTENING aid, so it is bypassed for the
        // render and reinstated afterwards — an export contains every track.
        const auto transportState = session.captureTransportForOfflineRender();

        session.setSoloBypassForRender (true);

        for (auto& planned : plans)
        {
            CompletedRegion completed;
            juce::String error;

            if (! renderOne (*session.getEdit(), planned, completed, error))
            {
                outcome.errors.add ("error: " + planned.destination.getFileName() + ": " + error);
                continue;
            }

            outcome.written.push_back (completed);

            if (onWritten)
                onWritten (completed);
        }

        session.setSoloBypassForRender (false);

        // A headless open (or a session that never played) has no live context to
        // rebuild, so restoring would allocate one for nothing.
        if (transportState.contextWasAllocated || transportState.wasPlaying
            || transportState.wasRecording)
            session.restoreTransportAfterOfflineRender (transportState);

        return outcome;
    }

    Outcome exportMarkedRegions (Session& session, const juce::File& outDir,
                                 const Progress& onWritten)
    {
        return exportPlanned (session, planAll (regionsFromSession (session), outDir),
                              onWritten);
    }
}
