// raw-radio-studio — LIVE region scenes: the active region owns the mix.
//
// Owner request (R7): every song of a long concert should hold ITS mix. With the
// "Scenes follow regions" mode ON this controller keeps the mix of the region under
// the playhead (or of the region the operator clicked in the Markup list):
//
//   * switching to a region first AUTO-SAVES the previous region's edits into its
//     scene (if the current mix differs from what was last applied/stored), then
//     applies the new region's scene — or the captured BASE mix when that region has
//     no scene yet;
//   * edits made while a region is active are auto-saved into its scene after a short
//     debounce (`tick` + `flush`), so the next switch brings them back;
//   * a region WITHOUT a scene lives on the base mix until its first edit creates one;
//   * a removed active region is dropped silently (there is nowhere to write its edit)
//     and the next region the playhead enters takes over;
//   * `tick()` only CAPTURES the mix when a change was notified (`dirty`) - it never
//     snapshots the whole mix at the frame rate.
//
// The mode is OFF by default (the panel's toggle turns it on): with it off the
// session behaves exactly as before. The panel's toggle is persisted as the app
// setting `ui.scenesFollowRegions` (default false) — never in the project.
//   * A MANUAL toggle ON (`setSceneModeEnabled(true, error)` / the third argument
//     left false) captures the current mix as the in-memory BASE (never written to
//     the Edit) and changes nothing in the session.
//   * A RESTORE ON (`setSceneModeEnabled(true, error, /*applyActiveRegionScene*/ true)`,
//     used after opening a session when the setting is ON) captures the current
//     mix as BASE and APPLIES the active region's scene under the playhead (or
//     leaves BASE when that region has no scene; a playhead in a gap keeps
//     `activeRegionId == 0`/BASE and the next `tick()` switches when it enters a
//     region). The apply goes through `MixRecipeApply` with `persist = false`.
//     A new Edit while the mode is ON follows the same restore rule in
//     `syncSession()`; while a render owns the Edit (`isBusy`) the restore apply
//     is deferred to the first safe `tick()`.
//     A failed capture/apply reports an error and does not silently enable the
//     mode (the caller keeps the setting off / shows the notice).
// Turning it off flushes the active region first and leaves the session state alone.
//
// Scene state survives a new Edit while the mode is ON: `syncSession()` resets
// the cached active region/base and re-captures BASE from the new Edit, then
// applies the active region's scene (same restore rule).
//
// While a render owns the Edit (`isBusy` = `MainComponent::anyExportBusy`) the
// controller DOES NOTHING: no switching, no auto-save, no writes. The owner flushes
// before an export/save/close instead.
//
// Scope / known limits (documented, same as the scene model):
//   * a snapshot is `Session::captureMixStateAsRecipeJson` with
//     `CaptureOptions{fullChains = true}` (v3: `pluginsExact: true`, full builtin /
//     external / clip chains with `enabled: false` where bypassed, `clipEdits[]` for
//     clips whose gain/pan/offset/pitch differ from default): faders/pan/mute/solo,
//     sends, buses (+ return gain + built-in/external plugins), track/master
//     built-in and EXTERNAL hosted plugins (vendor/name/ordinal/base64 state, always
//     optional), CLIP plugins on audio clips (`clipPlugins[]` — built-in effects
//     with params and external plugins with state, addressed by track + clipId and
//     ALWAYS optional, so a vanished/moved clip warns instead of failing the scene),
//     master gain and track volume automation. Large states are capped by the recipe
//     schema;
//   * switching applies through the existing `MixRecipeApply` (persist=false: no
//     save on every switch). A new v3 scene is EXACT: chains the scene does not list
//     are removed and missing ones inserted, so structural additions/removals a scene
//     made are undone by the next region's base (its own snapshot carries the full
//     chains). Legacy v1/v2 scenes stay sparse overrides (structural additions are
//     not removed); existing scene files are never rewritten by switching/rendering;
//   * a switch is not required to be one undo step (it is a series of ordinary
//     Session edits; manual edits stay undo-able as before).
//
// Message thread only. No GUI dependencies: the integration suite drives it with
// `tick()` by hand.

#pragma once

#include <juce_core/juce_core.h>

#include <functional>
#include <vector>

#include "studio/RegionMixScene.h"

namespace rrs
{
    class Session;

    /** App-settings persistence for the "Scenes follow regions" toggle (pure;
        the key lives in the application `PropertiesFile`, never in the project). */
    namespace regionscenes
    {
        inline constexpr const char* followRegionsSettingKey = "ui.scenesFollowRegions";
        inline constexpr bool defaultFollowRegionsEnabled = false;

        /** Tolerates missing/garbage values: anything except `1`/`true`
            (case-insensitive, trimmed) is OFF. */
        inline bool parseFollowRegionsSetting (const juce::String& value) noexcept
        {
            const auto normalized = value.trim().toLowerCase();
            return normalized == "1" || normalized == "true";
        }

        inline juce::String serializeFollowRegionsSetting (bool enabled)
        {
            return enabled ? "1" : "0";
        }

        /** The stored preference follows the controller's ACTUAL mode after an
            attempted restore/toggle: a failed restore turns it OFF instead of
            retrying silently on every open while the UI checkbox reads OFF. */
        inline bool syncFollowRegionsPreference (bool /*storedPreference*/,
                                                 bool sceneModeEnabled) noexcept
        {
            return sceneModeEnabled;
        }
    }

    class RegionSceneController
    {
    public:
        /** Auto-save debounce: an edit is written into the active region's scene only
            after this long without further edits (and immediately on `flush`). */
        static constexpr double autoSaveDebounceMs = 800.0;

        explicit RegionSceneController (Session&);

        /** UI notice ("Scene: <label>" / "Base mix" / an error). */
        std::function<void (const juce::String& message, bool isError)> onNotice;

        /** The owner says whether a render owns the Edit right now (no switching, no
            auto-save while it does). */
        std::function<bool()> isBusy;

        //==============================================================================
        bool isSceneModeEnabled() const noexcept   { return sceneMode; }
        int getActiveRegionId() const noexcept     { return activeRegionId; }
        /** True while the active region has unsaved mix edits awaiting auto-save. */
        bool hasUnsavedSceneEdits() const noexcept { return dirty; }

        /** Turns "Scenes follow regions" on/off. ON: captures the current mix as the
            in-memory BASE, adopts the region under the playhead, changes nothing in the
            session. ON with `applyActiveRegionScene` (RESTORE): additionally applies
            the active region's scene (or leaves BASE when it has none; in a gap the
            next `tick()` switches when entering a region) with `persist = false`; if
            a render owns the Edit the apply is deferred. A failed capture/apply
            returns false and leaves the mode OFF. OFF: flushes the active region,
            leaves the state as it is. */
        bool setSceneModeEnabled (bool shouldEnable, juce::String& error,
                                  bool applyActiveRegionScene = false);

        /** The region covering the playhead, or 0 when it is in a gap / outside. */
        int getPlayheadRegionId() const;

        /** The region a row click / explicit switch targets. In scene mode it performs
            the full switch (flush previous -> apply new scene or base). With the mode
            OFF it only remembers the target (no session change). */
        bool switchToRegion (int markerId, juce::String& error);

        /** Writes the active region's pending edits into its scene NOW (no debounce).
            Safe no-op when there is nothing to do, the mode is off, no region is
            active, or a render is busy. */
        bool flush (juce::String& error);

        /** The GUI timer calls this: follows the playhead into another region and
            runs the debounced auto-save. Cheap when nothing is pending. */
        void tick();

        /** The owner's ChangeListener says the session changed (an edit happened).
            Ignored while a scene is being applied, during a render, and with the mode
            off. */
        void notifySessionChanged();

        /** A manual scene action from the panel changed the mix behind our back (e.g.
            "Apply scene"): adopt the current state as "already saved" so the
            auto-save does not immediately rewrite the active region's scene. */
        void noteExternalStateChange();


        /** Test/diagnostic: the captured BASE recipe JSON (empty when off). */
        const juce::String& getBaseRecipeJson() const noexcept   { return baseJson; }
        /** Test/diagnostic: the JSON last applied / stored for the active region. */
        const juce::String& getLastCapturedJson() const noexcept { return lastCapturedJson; }

    private:
        /** Syncs the cached session serial (a new/closed session drops the state and
            re-captures the base in scene mode). */
        void syncSession();

        juce::String regionLabel (int markerId) const;
        std::vector<mixscene::RegionWindow> regions() const;
        /** True while `markerId` is still a marked REGION on the open edit. */
        bool regionExists (int markerId) const;

        /** Applies `recipeJson` with `persist = false` and sets `lastCapturedJson`. */
        bool applyRecipe (const juce::String& recipeJson, juce::String& error);

        /** Applies the active region's scene (or leaves BASE; gap -> active 0) after
            a restore / a new Edit. Never writes the Edit (`persist = false`). While
            `isBusy` sets `pendingRestoreApply` and returns true (deferred to `tick`). */
        bool applyRestoredActiveRegion (juce::String& error);
        /** Retries a deferred restore once the render is done (captures BASE first
            when the new-Edit sync was deferred too). */
        bool performPendingRestore (juce::String& error);

        /** The active region's pending edits -> its scene (no debounce, no busy check
            beyond the caller's). */
        bool storeActiveRegionNow (juce::String& error);

        void notice (const juce::String& message, bool isError = false);

        /** Captures the mix with a warnings sink; a NEW non-empty warning set is
            surfaced once through `notice` (no per-tick spam). */
        bool captureMixState (juce::String& outJson, juce::String& error);

        juce::String lastCaptureWarning;
        juce::String lastApplyWarning;
        Session& session;

        bool sceneMode = false;
        int activeRegionId = 0;
        juce::String baseJson;
        juce::String lastCapturedJson;
        /** A restore/apply was deferred because a render owned the Edit (or a new
            Edit arrived during one); `tick()` retries it once `isBusy` clears. */
        bool pendingRestoreApply = false;
        /** The active region whose stored scene could not be applied on a new Edit:
            suppress the automatic playhead retry until the playhead leaves it (one
            notice instead of a failed switch every tick). */
        int restoreFailedRegionId = 0;

        /** Re-entrancy guard: changes we cause ourselves must not schedule a save. */
        bool applying = false;
        /** An edit happened since the last apply/store; the debounce clock runs from
            `lastChangeMs`. */
        bool dirty = false;
        double lastChangeMs = 0.0;
        /** Last auto-save attempt failed: the notice is raised on the transition only,
            so a tick loop cannot spam the status line. */
        bool lastStoreFailed = false;

        int lastSessionSerial = -1;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RegionSceneController)
    };
}
