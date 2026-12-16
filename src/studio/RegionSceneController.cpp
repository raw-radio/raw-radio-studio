// raw-radio-studio — live region scenes (see RegionSceneController.h).

#include "RegionSceneController.h"

#include "studio/Session.h"

namespace rrs
{
    RegionSceneController::RegionSceneController (Session& sessionToUse)
        : session (sessionToUse)
    {
    }

    void RegionSceneController::notice (const juce::String& message, bool isError)
    {
        if (onNotice != nullptr)
            onNotice (message, isError);
    }

    bool RegionSceneController::captureMixState (juce::String& outJson, juce::String& error)
    {
        juce::StringArray warnings;
        const auto ok = session.captureMixStateAsRecipeJson (outJson, error, &warnings);

        if (ok && ! warnings.isEmpty())
        {
            const auto joined = warnings.joinIntoString (" ");

            if (joined != lastCaptureWarning)
            {
                lastCaptureWarning = joined;
                notice (joined);
            }
        }

        return ok;
    }

    std::vector<mixscene::RegionWindow> RegionSceneController::regions() const
    {
        std::vector<mixscene::RegionWindow> windows;

        for (auto& marker : session.getMarkers())
            if (marker.isRegion)
                windows.push_back ({ marker.markerId, marker.startSeconds, marker.endSeconds });

        return windows;
    }

    juce::String RegionSceneController::regionLabel (int markerId) const
    {
        for (auto& marker : session.getMarkers())
            if (marker.markerId == markerId)
                return marker.name;

        return {};
    }

    bool RegionSceneController::regionExists (int markerId) const
    {
        if (markerId <= 0 || session.getEdit() == nullptr)
            return false;

        for (auto& marker : session.getMarkers())
            if (marker.markerId == markerId && marker.isRegion)
                return true;

        return false;
    }

    int RegionSceneController::getPlayheadRegionId() const
    {
        if (session.getEdit() == nullptr)
            return 0;

        return mixscene::regionAt (regions(), session.getPositionSeconds());
    }

    void RegionSceneController::syncSession()
    {
        const auto serial = session.getSessionSerial();

        if (serial == lastSessionSerial)
            return;

        lastSessionSerial = serial;
        activeRegionId = 0;
        baseJson.clear();
        lastCapturedJson.clear();
        lastCaptureWarning.clear();
        dirty = false;
        applying = false;
        lastChangeMs = 0.0;

        if (! sceneMode || session.getEdit() == nullptr)
            return;

        // A new session while the mode is ON: capture ITS mix as the new base (the
        // "enable again captures the base" rule).
        juce::String captureError;
        juce::String json;

        if (captureMixState (json, captureError))
        {
            baseJson = json;
            lastCapturedJson = json;
            // NOT the playhead's region: nothing was applied yet, and highlighting a
            // region whose scene is not the live mix would be a lie. `tick()` switches
            // (and applies) on its next pass.
            activeRegionId = 0;
        }
    }

    bool RegionSceneController::setSceneModeEnabled (bool shouldEnable, juce::String& error)
    {
        error.clear();
        syncSession();

        if (shouldEnable == sceneMode)
            return true;

        if (! shouldEnable)
        {
            // Turning the mode OFF: flush the active region, then leave the session's
            // current state exactly as it is.
            juce::String flushError;

            if (! flush (flushError) && flushError.isNotEmpty())
                notice (flushError, true);

            sceneMode = false;
            dirty = false;
            return true;
        }

        if (session.getEdit() == nullptr)
        {
            error = "Open a session before enabling region scenes.";
            return false;
        }

        juce::String captureError;
        juce::String json;

        if (! captureMixState (json, captureError))
        {
            error = "Could not capture the current mix: " + captureError;
            return false;
        }

        // ON: the current mix becomes the in-memory BASE; the session is NOT touched.
        sceneMode = true;
        baseJson = json;
        lastCapturedJson = json;
        activeRegionId = getPlayheadRegionId();
        dirty = false;
        lastChangeMs = 0.0;
        lastStoreFailed = false;
        return true;
    }

    bool RegionSceneController::applyRecipe (const juce::String& recipeJson, juce::String& error)
    {
        error.clear();

        if (recipeJson.isEmpty())
            return true;

        // Re-entrancy guard: the change messages our own apply triggers must not look
        // like an operator edit (and the capture-based compare in `tick` would ignore
        // them anyway).
        const juce::ScopedValueSetter<bool> guard (applying, true);
        return session.applyMixRecipeJsonToSession (recipeJson, error, /*persist*/ false);
    }

    bool RegionSceneController::storeActiveRegionNow (juce::String& error)
    {
        error.clear();

        if (session.getEdit() == nullptr || activeRegionId == 0)
        {
            dirty = false;
            return true;
        }

        juce::String captureError;
        juce::String json;

        if (! captureMixState (json, captureError))
        {
            error = "could not capture the current mix: " + captureError;
            return false;
        }

        if (json == lastCapturedJson)
        {
            dirty = false;   // the state IS what was last applied/stored
            return true;
        }

        if (! session.setMixScene (activeRegionId, json, error))
        {
            // The region was REMOVED under us (deleted / undone): there is nowhere to
            // write the edit, so drop the active region instead of failing forever on
            // every tick. Not an error.
            if (! regionExists (activeRegionId))
            {
                activeRegionId = 0;
                dirty = false;
                lastStoreFailed = false;
                error.clear();
                return true;
            }

            return false;
        }

        lastCapturedJson = json;
        dirty = false;
        lastStoreFailed = false;
        return true;
    }

    bool RegionSceneController::switchToRegion (int markerId, juce::String& error)
    {
        error.clear();
        syncSession();

        if (! sceneMode || markerId <= 0)
            return true;   // off, or nothing to switch to (the state stays as it is)

        if (isBusy != nullptr && isBusy())
            return true;   // a render owns the Edit: paused, no switch, no writes

        if (markerId == activeRegionId)
            return true;

        // 1) the region we are leaving: auto-save its edits into its scene first. A
        //    failed store (e.g. the region vanished) must NEVER block the switch: the
        //    operator asked to go somewhere else - report it once and carry on.
        if (activeRegionId != 0)
        {
            juce::String storeError;

            if (! storeActiveRegionNow (storeError))
            {
                notice ("Could not auto-save the previous region's scene: " + storeError,
                        true);
                dirty = false;

                if (! regionExists (activeRegionId))
                    activeRegionId = 0;
            }
        }

        // 2) the region we are entering: its scene, or the captured base mix.
        const auto sceneJson = session.getMixSceneRecipeJson (markerId);
        const auto hasScene = sceneJson.isNotEmpty();
        const auto& target = hasScene ? sceneJson : baseJson;

        if (target.isNotEmpty() && ! applyRecipe (target, error))
            return false;

        activeRegionId = markerId;
        dirty = false;
        lastChangeMs = 0.0;
        lastStoreFailed = false;

        // "Last captured" is the CAPTURE of the state we just applied, not the raw
        // target JSON: a stored scene may be PARTIAL (two fields), while a capture is
        // the full mix - comparing the next capture against the partial scene would
        // look like an operator edit and rewrite the scene on the next flush.
        juce::String appliedCapture;
        juce::String captureError;

        lastCapturedJson = captureMixState (appliedCapture, captureError)
                               ? appliedCapture
                               : target;

        notice (hasScene ? juce::String ("Scene: ") + regionLabel (markerId)
                         : juce::String ("Base mix"));
        return true;
    }

    bool RegionSceneController::flush (juce::String& error)
    {
        error.clear();
        syncSession();

        if (! sceneMode || activeRegionId == 0 || session.getEdit() == nullptr)
            return true;

        if (isBusy != nullptr && isBusy())
            return true;

        return storeActiveRegionNow (error);
    }

    void RegionSceneController::notifySessionChanged()
    {
        if (! sceneMode || applying)
            return;

        if (isBusy != nullptr && isBusy())
            return;

        syncSession();

        if (! sceneMode)
            return;

        dirty = true;
        lastChangeMs = juce::Time::getMillisecondCounterHiRes();
    }

    void RegionSceneController::noteExternalStateChange()
    {
        if (! sceneMode)
            return;

        juce::String captureError;
        juce::String json;

        if (captureMixState (json, captureError))
        {
            lastCapturedJson = json;

            if (activeRegionId == 0)
                baseJson = json;

            dirty = false;
            lastStoreFailed = false;
        }
    }

    void RegionSceneController::tick()
    {
        syncSession();

        if (! sceneMode || applying || session.getEdit() == nullptr)
            return;

        if (isBusy != nullptr && isBusy())
            return;

        // 1) Follow the playhead into another region (only when it is INSIDE one; a
        //    playhead in a gap leaves the current state alone).
        const auto playheadRegion = getPlayheadRegionId();

        if (playheadRegion != 0 && playheadRegion != activeRegionId)
        {
            juce::String switchError;

            if (! switchToRegion (playheadRegion, switchError))
                notice ("Region scene switch failed: " + switchError, true);

            return;   // the switch already flushed the previous region
        }

        // 2) Debounced auto-save of the active region's edits. ONLY a change
        //    notification arms this (`notifySessionChanged`): the mix is NOT captured
        //    on every frame - a 30 Hz snapshot of the whole mix was pure overhead.
        if (! dirty)
            return;

        juce::String current;
        juce::String captureError;

        if (! captureMixState (current, captureError))
            return;

        if (current == lastCapturedJson)
        {
            dirty = false;   // the state came back to what was last applied/stored
            return;
        }

        if (activeRegionId == 0)
        {
            // No region yet: edits outside a region refine the BASE (they are not a
            // scene of anything).
            baseJson = current;
            lastCapturedJson = current;
            dirty = false;
            return;
        }

        const auto now = juce::Time::getMillisecondCounterHiRes();

        if (now - lastChangeMs < autoSaveDebounceMs)
            return;

        juce::String storeError;
        const auto stored = storeActiveRegionNow (storeError);

        // One notice per failure episode, not one per tick.
        if (! stored && ! lastStoreFailed)
            notice ("Scene auto-save failed: " + storeError, true);

        lastStoreFailed = ! stored;
    }
}
