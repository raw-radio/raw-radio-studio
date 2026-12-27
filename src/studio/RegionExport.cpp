// raw-radio-studio — export the marked regions (see RegionExport.h).

#include "RegionExport.h"

#include <atomic>

#include "studio/Session.h"
#include "studio/UnicodeNfc.h"
#include "studio/WavExport.h"

namespace rrs::regionexport
{
    namespace
    {
        /** State shared with the render callback. The callback can arrive through a
            DEFERRED message (`WavExport` restores the metronome with `callAsync`), i.e.
            AFTER `renderOne` returned and its stack frame died. Reference captures here
            were a use-after-free, so the lambda takes the shared pointer BY VALUE: the
            state outlives whichever comes last. */
        struct RenderState
        {
            std::atomic<bool> finished { false };
            bool succeeded = false;
            juce::String message;
        };

        /** Wait budget for one region (ms): generous by default — a region renders in a
            fraction of its own duration — and overridable so the timeout path is
            testable. `0` gives up before the first poll. */
        int waitBudgetMs (double durationSeconds, int timeoutMs)
        {
            if (timeoutMs >= 0)
                return timeoutMs;

            return (int) (30000.0 + durationSeconds * 3000.0);
        }

        /** Renders one planned region through the shared `WavExport` and waits for it
            while pumping the message loop (the renderer's callback arrives there).
            P4-2: `control` polls for cancel (the render is cancelled and its temps
            removed before returning; the completion is drained so the deferred
            metronome restore still runs while the Handle is alive) and receives
            overall progress. `engineTrackIndices`/`selectionTrackNumbers` carry
            the selected-track scope (empty = full mix). */
        bool renderOne (tracktion::Edit& edit, const PlannedRegion& planned,
                        CompletedRegion& completed, juce::String& error, int timeoutMs,
                        WavExportMastering mastering, bool hasScene, int sceneId,
                        const juce::String& sceneLabel, const ExportControl& control,
                        const std::vector<int>& engineTrackIndices,
                        const std::vector<int>& selectionTrackNumbers,
                        const Mp3ExportOptions& mp3Options)
        {
            const auto state = std::make_shared<RenderState>();

            // The range CARRIES the label so the render report names the region.
            WavExportRange range;
            range.startSeconds = planned.region.startSeconds;
            range.endSeconds = planned.region.endSeconds;
            range.label = planned.region.label;
            range.hasScene = hasScene;
            range.sceneMarkerId = sceneId;
            range.sceneLabel = sceneLabel;
            range.trackIndices = engineTrackIndices;
            range.selectionTrackNumbers = selectionTrackNumbers;

            auto handle = WavExport::start (edit, planned.destination,
                                            [state] (bool success, juce::File, juce::String text)
                                            {
                                                state->succeeded = success;
                                                state->message = text;
                                                state->finished.store (true);
                                            },
                                            /*suppressMetronome*/ true, range, mastering,
                                            mp3Options);

            if (handle == nullptr)
            {
                error = "could not start the offline render";
                return false;
            }

            const auto pushProgress = [&control, &handle] ()
            {
                if (! control.onProgress || handle == nullptr)
                    return;

                const auto stage = handle->getStage();

                // Stage mapping: rendering 0..0.9, measurement 0.9..1.0 and a
                // completed render reaches exactly 1.0 (never rolls back from
                // `done` to the rendering formula).
                if (stage == WavRenderStage::done)
                {
                    control.onProgress (1.0f);
                    return;
                }

                if (stage == WavRenderStage::measuring)
                {
                    control.onProgress (0.9f + 0.1f * juce::jlimit (0.0f, 1.0f,
                                                                    handle->getReportProgress()));
                    return;
                }

                if (stage == WavRenderStage::rendering)
                    control.onProgress (0.9f * juce::jlimit (0.0f, 1.0f,
                                                             handle->getProgress()));
                // failed/cancelled: no progress is emitted after the terminal state.
            };

            const auto duration = juce::jmax (0.0, planned.region.endSeconds
                                                       - planned.region.startSeconds);
            const auto deadline = juce::Time::getMillisecondCounterHiRes()
                                  + (double) waitBudgetMs (duration, timeoutMs);

            while (! state->finished.load()
                   && juce::Time::getMillisecondCounterHiRes() < deadline)
            {
                if (control.shouldCancel && control.shouldCancel())
                {
                    // Read the stage BEFORE cancelling, then RE-READ after the
                    // join: if the render/measurement already FAILED, the queued
                    // completion carries the real error — never mask it as
                    // "Cancelled". If it already COMPLETED (`done`), finish as a
                    // success instead of discarding an installed file.
                    const auto stageBefore = handle->getStage();
                    handle->cancelAndWait();

                    const auto decision = rrs::wavCancelDecisionAfterJoin (
                        stageBefore, handle->getStage());

                    // Pump briefly so WavExport's queued completion runs its
                    // metronome restore while the Handle is still alive (the
                    // liveness token is only cleared on destruction). The
                    // completion is posted via callAsync on this (message) thread,
                    // so the first dispatch delivers it; 1 s is only a safety
                    // margin and the fallback below never blocks longer.
                    const auto drainDeadline = juce::Time::getMillisecondCounterHiRes()
                                               + 1000.0;

                    while (! state->finished.load()
                           && juce::Time::getMillisecondCounterHiRes() < drainDeadline)
                        if (! juce::MessageManager::getInstance()->runDispatchLoopUntil (5))
                            break;

                    handle.reset();

                    if (decision == rrs::WavCancelDecision::waitForCompletion)
                    {
                        error = (state->finished.load() && state->message.isNotEmpty())
                                    ? state->message
                                    : juce::String ("the render failed");
                        return false;
                    }

                    if (decision == rrs::WavCancelDecision::finishAsSuccess)
                    {
                        // Same return shape as the normal success path below:
                        // `exportPlanned` fills hasScene/sceneId/sceneLabel and
                        // restores the scene snapshot after this returns.
                        completed.plan = planned;
                        completed.seconds = duration;
                        return true;
                    }

                    error = "Cancelled";
                    return false;
                }

                pushProgress();

                // A quit request makes the loop return FALSE and stop dispatching: a
                // hot spin to the deadline would then look like a render timeout on a
                // perfectly normal exit.
                if (! juce::MessageManager::getInstance()->runDispatchLoopUntil (20))
                {
                    handle.reset();   // cancels the render
                    error = "the app is quitting";
                    return false;
                }
            }

            // Only a completed render pushes the final 1.0; a timeout / quit /
            // cancel leaves the last observed value as-is.
            if (state->finished.load() && state->succeeded)
                pushProgress();

            handle.reset();

            if (! state->finished.load() || ! state->succeeded)
            {
                error = state->message.isNotEmpty() ? state->message
                                                    : juce::String ("the render timed out");
                return false;
            }

            completed.plan = planned;
            completed.seconds = duration;
            return true;
        }
    }

    std::vector<RegionSpan> regionsFromSession (const Session& session,
                                                juce::StringArray* warnings)
    {
        std::vector<RegionSpan> regions;

        // `getMarkers()` is already ordered by time; only real ranges are regions.
        for (auto& marker : session.getMarkers())
        {
            if (! marker.isRegion)
                continue;

            const RegionSpan span { marker.startSeconds, marker.endSeconds, marker.name,
                                    marker.markerId };

            // A corrupted marker (end <= start) would be read by `WavExportRange` as
            // "the whole session": skip it loudly instead of rendering hours into one
            // file.
            if (! isExportableRegion (span))
            {
                if (warnings != nullptr)
                    warnings->add (emptyRegionWarning (span.label));

                continue;
            }

            regions.push_back (span);
        }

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

    RegionSceneGuard::~RegionSceneGuard()
    {
        juce::String ignored;
        restore (ignored);
    }

    bool RegionSceneGuard::prepare (int markerId, juce::String& error, bool applyScenes,
                                    bool persist, juce::StringArray* warnings)
    {
        error.clear();
        snapshotJson.clear();
        snapshotValid = false;
        sceneApplied = false;
        sceneMarkerId = 0;

        if (! applyScenes || session.getEdit() == nullptr)
            return true;

        if (session.getMixSceneRecipeJson (markerId).isEmpty())
            return true;

        juce::String captureError;
        juce::StringArray localWarnings;
        CaptureOptions captureOptions;
        captureOptions.fullChains = true;   // exact snapshot: rollback removes scene-added plugins

        if (! session.captureMixStateAsRecipeJson (snapshotJson, captureError,
                                                   warnings != nullptr ? warnings
                                                                       : &localWarnings,
                                                   captureOptions))
        {
            error = "could not capture the current mix: " + captureError;
            return false;
        }

        snapshotValid = true;
        sceneMarkerId = markerId;

        juce::String applyError;

        if (! session.applyMixSceneToSession (markerId, applyError, persist, warnings))
        {
            juce::String restoreError;
            restore (restoreError);
            error = applyError;

            if (restoreError.isNotEmpty())
                error << " (and the mix could not be restored: " << restoreError << ")";

            return false;
        }

        sceneApplied = true;
        return true;
    }

    bool RegionSceneGuard::restore (juce::String& error)
    {
        error.clear();

        if (! snapshotValid)
            return true;

        snapshotValid = false;
        juce::String restoreError;

        if (! session.applyMixRecipeJsonToSession (snapshotJson, restoreError, false))
        {
            error = "could not restore the mix after the region render: " + restoreError;
            return false;
        }

        return true;
    }

    Outcome exportPlanned (Session& session, const std::vector<PlannedRegion>& plans,
                           const Progress& onWritten, int timeoutMs, WavExportMastering mastering,
                           bool applyScenes, const ExportControl& control,
                           const std::vector<int>& engineTrackIndices,
                           const std::vector<int>& selectionTrackNumbers,
                           const ExportSettingsOverride& exportOverride)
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

        ExportSettings effectiveSettings;
        juce::String settingsError;

        if (! exportsettings::resolveSettings (session.getExportSettings(), exportOverride,
                                               effectiveSettings, settingsError))
        {
            outcome.errors.add ("error: " + settingsError);
            return outcome;
        }

        // `plans` may be a single row (the Markup panel exports one region with
        // its GLOBAL index N). The TRCK denominator must cover the highest index
        // so a single region 2 exports as 2/2 instead of failing track<=total.
        int totalRegions = (int) plans.size();

        for (const auto& plan : plans)
            totalRegions = juce::jmax (totalRegions, plan.index);

        // A transient monitoring bypass (A/B) is never part of a render.
        session.clearMonitoringBypass();
        session.stopAbForRender();

        // The offline renderer frees the live playback context (and with it input
        // monitoring) and never rebuilds it; capture once for the whole batch and
        // restore it at the end. Solo is a LISTENING aid, so it is bypassed for the
        // render and reinstated afterwards — an export contains every track.
        const auto transportState = session.captureTransportForOfflineRender();

        session.setSoloBypassForRender (true);

        for (auto& planned : plans)
        {
            // A cancel requested between regions stops the batch before the next
            // scene is touched or another render starts (FR-MST-4).
            if (control.shouldCancel && control.shouldCancel())
            {
                outcome.errors.add ("error: Cancelled");
                break;
            }

            CompletedRegion completed;
            juce::String error;

            // Per-region scene: capture -> apply -> render -> restore (RAII, so a
            // failed render or an early exit still restores the base mix).
            RegionSceneGuard sceneGuard (session);
            juce::String sceneError;
            juce::StringArray sceneWarnings;

            if (! sceneGuard.prepare (planned.region.markerId, sceneError, applyScenes,
                                      /*persist*/ false, &sceneWarnings))
            {
                for (auto& warning : sceneWarnings)
                    outcome.warnings.add (planned.destination.getFileName() + ": " + warning);

                outcome.errors.add ("error: " + planned.destination.getFileName() + ": "
                                    + sceneError);
                continue;
            }

            for (auto& warning : sceneWarnings)
                outcome.warnings.add (planned.destination.getFileName() + ": " + warning);

            const bool hasScene = sceneGuard.hasScene();
            const auto sceneLabel = nfc::normalize (planned.region.label);

            // Per-region MP3 companion options: title = the region label (NFC;
            // empty/invalid -> the WAV file stem), track = NN/total, the rest
            // from the resolved export settings.
            Mp3ExportOptions mp3Options;
            mp3Options.enabled = effectiveSettings.mp3Enabled;
            mp3Options.tags.artist = effectiveSettings.tags.artist;
            mp3Options.tags.albumArtist = effectiveSettings.tags.albumArtist;
            mp3Options.tags.album = effectiveSettings.tags.album;
            mp3Options.tags.genre = effectiveSettings.tags.genre;
            mp3Options.tags.year = effectiveSettings.tags.year;
            mp3Options.tags.comment = effectiveSettings.tags.comment;
            mp3Options.tags.track = planned.index;
            mp3Options.tags.trackTotal = totalRegions;

            const auto regionTitle = nfc::normalize (planned.region.label).trim();
            mp3Options.tags.title = regionTitle.isNotEmpty()
                                        ? regionTitle
                                        : planned.destination.getFileNameWithoutExtension();

            juce::String tagsError;

            if (mp3Options.enabled && ! id3::validate (mp3Options.tags, tagsError))
            {
                // A broken/over-long label falls back to the WAV stem; anything
                // still invalid is a real error for this region.
                mp3Options.tags.title = planned.destination.getFileNameWithoutExtension();

                if (! id3::validate (mp3Options.tags, tagsError))
                {
                    juce::String restoreError;
                    sceneGuard.restore (restoreError);
                    outcome.errors.add ("error: " + planned.destination.getFileName() + ": "
                                        + tagsError);
                    continue;
                }
            }

            if (! renderOne (*session.getEdit(), planned, completed, error, timeoutMs, mastering,
                             hasScene, hasScene ? planned.region.markerId : 0,
                             hasScene ? sceneLabel : juce::String(), control, engineTrackIndices,
                             selectionTrackNumbers, mp3Options))
            {
                juce::String restoreError;
                sceneGuard.restore (restoreError);
                outcome.errors.add ("error: " + planned.destination.getFileName() + ": " + error);

                if (restoreError.isNotEmpty())
                    outcome.errors.add ("error: " + planned.destination.getFileName() + ": "
                                        + restoreError);

                if (error == "Cancelled")
                    break;

                continue;
            }

            juce::String restoreError;

            if (! sceneGuard.restore (restoreError))
                outcome.errors.add ("error: " + planned.destination.getFileName() + ": "
                                    + restoreError);

            completed.hasScene = hasScene;
            completed.sceneId = hasScene ? planned.region.markerId : 0;
            completed.sceneLabel = hasScene ? sceneLabel : juce::String();

            if (mp3Options.enabled)
                completed.mp3Destination = WavExport::mp3FileFor (planned.destination);

            outcome.written.push_back (completed);

            if (onWritten)
                onWritten (completed);
        }

        session.setSoloBypassForRender (false);
        session.clearAbForRender();

        // A headless open (or a session that never played) has no live context to
        // rebuild, so restoring would allocate one for nothing.
        if (transportState.contextWasAllocated || transportState.wasPlaying
            || transportState.wasRecording)
            session.restoreTransportAfterOfflineRender (transportState);

        return outcome;
    }

    Outcome exportMarkedRegions (Session& session, const juce::File& outDir,
                                 const Progress& onWritten, int timeoutMs,
                                 WavExportMastering mastering, bool applyScenes,
                                 const ExportControl& control,
                                 const std::vector<int>& engineTrackIndices,
                                 const std::vector<int>& selectionTrackNumbers,
                                 const ExportSettingsOverride& exportOverride)
    {
        return exportPlanned (session, planAll (regionsFromSession (session), outDir),
                              onWritten, timeoutMs, mastering, applyScenes, control,
                              engineTrackIndices, selectionTrackNumbers, exportOverride);
    }
}
