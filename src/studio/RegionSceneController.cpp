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

    int RegionSceneController::getPlayheadRegionId() const
    {
        if (session.getEdit() == nullptr)
            return 0;

        return mixscene::regionAt (regions(), session.getPositionSeconds());
    }

    void RegionSceneController::resetForSessionChange()
    {
        lastSessionSerial = -1;
        syncSession();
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
        dirty = false;
        applying = false;
        lastChangeMs = 0.0;

        if (! sceneMode || session.getEdit() == nullptr)
            return;

        // A new session while the mode is ON: capture ITS mix as the new base (the
        // "enable again captures the base" rule).
        juce::String captureError;
        juce::String json;

        if (session.captureMixStateAsRecipeJson (json, captureError))
        {
            baseJson = json;
            lastCapturedJson = json;
            activeRegionId = getPlayheadRegionId();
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

        if (! session.captureMixStateAsRecipeJson (json, captureError))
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

        if (! session.captureMixStateAsRecipeJson (json, captureError))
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
            return false;

        lastCapturedJson = json;
        dirty = false;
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

        // 1) the region we are leaving: auto-save its edits into its scene first.
        if (activeRegionId != 0 && ! storeActiveRegionNow (error))
            return false;

        // 2) the region we are entering: its scene, or the captured base mix.
        const auto sceneJson = session.getMixSceneRecipeJson (markerId);
        const auto hasScene = sceneJson.isNotEmpty();
        const auto& target = hasScene ? sceneJson : baseJson;

        if (target.isNotEmpty() && ! applyRecipe (target, error))
            return false;

        activeRegionId = markerId;
        dirty = false;
        lastChangeMs = 0.0;

        // "Last captured" is the CAPTURE of the state we just applied, not the raw
        // target JSON: a stored scene may be PARTIAL (two fields), while a capture is
        // the full mix - comparing the next capture against the partial scene would
        // look like an operator edit and rewrite the scene on the next flush.
        juce::String appliedCapture;
        juce::String captureError;

        lastCapturedJson = session.captureMixStateAsRecipeJson (appliedCapture, captureError)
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

        if (session.captureMixStateAsRecipeJson (json, captureError))
        {
            lastCapturedJson = json;

            if (activeRegionId == 0)
                baseJson = json;

            dirty = false;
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

        // 2) Debounced auto-save of the active region's edits. The compare is on the
        //    captured JSON, so a change message we caused ourselves (or a state that
        //    came back to the stored one) never schedules a write.
        juce::String current;
        juce::String captureError;

        if (! session.captureMixStateAsRecipeJson (current, captureError))
            return;

        const auto now = juce::Time::getMillisecondCounterHiRes();

        if (current == lastCapturedJson)
        {
            dirty = false;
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

        if (! dirty)
        {
            dirty = true;
            lastChangeMs = now;
            return;
        }

        if (now - lastChangeMs >= autoSaveDebounceMs)
        {
            juce::String storeError;

            if (! storeActiveRegionNow (storeError))
                notice ("Scene auto-save failed: " + storeError, true);
        }
    }
}
