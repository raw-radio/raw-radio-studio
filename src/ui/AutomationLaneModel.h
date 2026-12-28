// raw-radio-studio — automation lane model (P2-1d; FR-AUT-5/6).
//
// Pure, GUI-free half of the automation lane: what the lane draws (target / active
// parameter / mode / live state / orphan), the point-edit operations used by the
// mouse handlers (add / move / delete / curve shape — clamping, neighbour gaps and
// order preserved), the status readouts (`M:SS.s  -6.2 dB` / `L 35`) and the
// persisted app-setting keys (`ui.automation*`, UX_AUTOMATION §1.4).
//
// The lane component (MainComponent) only paints cached state and maps gestures onto
// these helpers; the actual edit is ONE Session call per action (Session::
// addAutomationPoint / moveAutomationPoint / setAutomationPointCurve /
// deleteAutomationPoint / clearAutomationCurve), so one action = one undo step.
//
// Unit-tested in tests/test_studio.cpp (also included by the integration test).

#pragma once

#include <juce_core/juce_core.h>

#include "studio/AutomationModes.h"
#include "studio/PluginAutomationTarget.h"
#include "ui/AutomationLaneLayout.h"
#include "ui/AutomationSnap.h"
#include "ui/UiText.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <vector>

namespace rrs::autolane
{
    //==========================================================================
    // App settings (juce::PropertiesFile, NOT the project — UX §1.4). Values are
    // clamped on load: unknown param -> vol, unknown snap -> off.

    inline constexpr const char* laneOpenSettingKey = "ui.automationLaneOpen";
    inline constexpr const char* masterLaneOpenSettingKey = "ui.automationMasterLaneOpen";
    inline constexpr const char* paramSettingKey = "ui.automationParam";
    inline constexpr const char* masterParamSettingKey = "ui.automationMasterParam";
    /** P2-2d: serialized plugin target keys (never rewritten on fallback). */
    inline constexpr const char* fxTargetSettingKey = "ui.automationFxTarget";
    inline constexpr const char* masterFxTargetSettingKey = "ui.automationMasterFxTarget";

    /** P2-2d: the lane's selected parameter kind (`fx` = plugin parameter). */
    enum class LaneParam
    {
        volume,
        pan,
        fx
    };

    inline const char* paramSettingValue (LaneParam parameter) noexcept
    {
        switch (parameter)
        {
            case LaneParam::volume: return "vol";
            case LaneParam::pan:    return "pan";
            case LaneParam::fx:     return "fx";
        }

        return "vol";
    }

    /** P2-2d strict-ish parser: `fx` -> fx, `pan` -> pan, anything else -> volume. */
    inline LaneParam laneParamFromSetting (const juce::String& text) noexcept
    {
        if (text == "fx")
            return LaneParam::fx;

        if (text == "pan")
            return LaneParam::pan;

        return LaneParam::volume;
    }

    inline automation::Parameter toParameter (LaneParam parameter) noexcept
    {
        return parameter == LaneParam::pan ? automation::Parameter::Pan
                                           : automation::Parameter::Volume;
    }

    /** Effective lane parameter: `fx` without a resolved target falls back to `Vol`
        (raw keys are never rewritten — UX §2.6 Persist). */
    inline LaneParam effectiveLaneParam (LaneParam configured, bool fxTargetResolved) noexcept
    {
        if (configured == LaneParam::fx && ! fxTargetResolved)
            return LaneParam::volume;

        return configured;
    }

    /** The lane only has plugin targets on track/master lanes (never the pair lane). */
    inline bool laneSupportsPluginParameter (bool isMaster, bool isPair) noexcept
    {
        return isMaster || ! isPair;
    }

    /** P2-2d: disambiguates duplicate plugin display labels in the lane picker:
        every member of a duplicate group gets ` (k)` (1-based occurrence, ASCII);
        unique labels stay untouched. */
    inline std::vector<juce::String> disambiguatePluginLabels (
        const std::vector<juce::String>& labels)
    {
        std::vector<juce::String> out = labels;

        for (size_t i = 0; i < labels.size(); ++i)
        {
            int occurrence = 0;
            int total = 0;

            for (size_t j = 0; j < labels.size(); ++j)
                if (labels[j] == labels[i])
                {
                    ++total;

                    if (j <= i)
                        ++occurrence;
                }

            if (total > 1)
                out[i] = labels[i] + " (" + juce::String (occurrence) + ")";
        }

        return out;
    }

    /** P2-2d m2: two-pass FX label resolution for the lane gutter / picker:
        pass 1 finds the target parameter's display name (fallback paramID), pass 2
        scans OTHER plugins for a parameter with the same display name -> duplicate
        (<plugin> - <param>). Pure so both plugin orders are unit-testable. */
    struct FxLabelPlugin
    {
        juce::String pluginLabel;
        bool isTarget = false;
        // (paramID, display name) pairs in catalogue order.
        std::vector<std::pair<juce::String, juce::String>> parameters;
    };

    inline juce::String fxPluginParamLabel (const std::vector<FxLabelPlugin>& plugins,
                                            const juce::String& targetParamId,
                                            juce::String* paramNameOut = nullptr,
                                            bool* duplicateOut = nullptr)
    {
        juce::String paramName = targetParamId;
        juce::String targetPluginLabel;
        bool foundTarget = false;

        // Pass 1: target parameter name + plugin label.
        for (const auto& plugin : plugins)
        {
            if (! plugin.isTarget)
                continue;

            targetPluginLabel = plugin.pluginLabel;

            for (const auto& entry : plugin.parameters)
                if (entry.first == targetParamId)
                {
                    paramName = entry.second.isNotEmpty() ? entry.second : entry.first;
                    foundTarget = true;
                    break;
                }

            break;
        }

        juce::ignoreUnused (foundTarget);

        // Pass 2: any OTHER plugin exposing a parameter with the same display name.
        bool duplicate = false;

        for (const auto& plugin : plugins)
        {
            if (plugin.isTarget)
                continue;

            for (const auto& entry : plugin.parameters)
            {
                const auto name = entry.second.isNotEmpty() ? entry.second : entry.first;

                if (name == paramName)
                {
                    duplicate = true;
                    break;
                }
            }

            if (duplicate)
                break;
        }

        if (paramNameOut != nullptr)
            *paramNameOut = paramName;

        if (duplicateOut != nullptr)
            *duplicateOut = duplicate;

        if (duplicate && targetPluginLabel.isNotEmpty())
            return targetPluginLabel + " - " + paramName;

        return paramName;
    }

    /** P2-2d: a scene/region switch (or applying a scene) invalidates the open
        lane cache even when no explicit session change notification arrived. */
    inline bool sceneChangeInvalidatesLaneCache (int previousRegionId,
                                                 int currentRegionId) noexcept
    {
        return previousRegionId != currentRegionId;
    }

    //==========================================================================
    // Lane state model (what we draw / what is enabled)

    struct LaneState
    {
        bool isMaster = false;
        bool isPair = false;
        int trackIndex = -1;          ///< selected track for the track lane (pair member)
        int groupIndex = -1;          ///< link-group index for the pair lane
        automation::Parameter parameter = automation::Parameter::Volume;
        automation::Mode mode = automation::Mode::read;
        bool modeEditable = true;     ///< false for a pair lane (pair mode is FR-MX-4)
        bool recording = false;       ///< live write on this lane's parameter
        bool writeActive = false;     ///< any write pass is open (Session)
        bool playing = false;
        bool busy = false;            ///< offline render lock
        bool parameterAvailable = true;   ///< false = orphan state (curve ignored)
        bool hasPoints = false;
        double playheadSeconds = 0.0;
        double passStartSeconds = -1.0;
        /** P2-2d: plugin parameter active on this lane (resolved target). */
        bool fxActive = false;
        pluginparam::Target pluginTarget;
        // Cache for paint (computed on refresh, never in paint):
        juce::String fxParamLabel;    ///< parameter name (fallback paramID)
        juce::String fxGutterLabel;   ///< `FX <param>` second gutter line text
    };

    /** P2-2d: converts the lane view state into the Session curve target (pure):
        plugin kind when an fx target is active, master/track/pair otherwise. */
    inline automation::CurveTarget curveTargetForLane (const LaneState& state)
    {
        automation::CurveTarget target;
        target.parameter = state.parameter;

        if (state.fxActive)
        {
            target.kind = automation::CurveTargetKind::plugin;
            target.index = -1;
            target.plugin = state.pluginTarget;
            return target;
        }

        if (state.isMaster)
        {
            target.kind = automation::CurveTargetKind::master;
            target.index = -1;
        }
        else if (state.isPair)
        {
            target.kind = automation::CurveTargetKind::pair;
            target.index = state.groupIndex;
        }
        else
        {
            target.kind = automation::CurveTargetKind::track;
            target.index = state.trackIndex;
        }

        return target;
    }

    /** The lane value axis for the current state (normalized for plugin params). */
    inline ValueAxis laneValueAxis (const LaneState& state) noexcept
    {
        if (state.fxActive)
            return ValueAxis::normalized;

        return axisForParameter (state.parameter);
    }

    /** True when this lane is a master-chain plugin parameter: the mode selector is
        always disabled (write-on-move is refused for master plugins, P2-2b). */
    inline bool isMasterPluginLane (const LaneState& state) noexcept
    {
        return state.isMaster && state.fxActive;
    }

    /** P2-2d: master-plugin lane has NO write-on-move: mode selector always disabled
        and its tooltip is the dedicated `Auto_MasterPluginNoWrite` key. */
    inline TextKey laneModeTipKey (const LaneState& state) noexcept
    {
        return isMasterPluginLane (state) ? TextKey::Auto_MasterPluginNoWrite
                                          : TextKey::Auto_ModeTip;
    }

    /** The lane is interactive when no render owns the Edit and its parameter exists. */
    inline bool laneControlsEnabled (const LaneState& state) noexcept
    {
        return ! state.busy && state.parameterAvailable;
    }

    inline bool laneCloseEnabled (const LaneState& state) noexcept
    {
        return ! state.busy;
    }

    /** Parameter switch / mode selector are disabled while the lane is recording
        (or a write pass is open) — UX §2.2 / §2.4(C). */
    inline bool laneParameterEnabled (const LaneState& state) noexcept
    {
        return laneControlsEnabled (state) && ! state.recording && ! state.writeActive;
    }

    inline bool laneModeEnabled (const LaneState& state) noexcept
    {
        return laneParameterEnabled (state) && state.modeEditable
               && ! isMasterPluginLane (state);
    }

    /** Snap is available during a recording pass too (only busy/orphan disable it). */
    inline bool laneSnapEnabled (const LaneState& state) noexcept
    {
        return laneControlsEnabled (state);
    }

    /** Point edits are ignored while recording this parameter or while any write
        pass is open (status: lock hint; the Session refuses point edits then too). */
    inline bool laneCurveEditable (const LaneState& state) noexcept
    {
        return laneControlsEnabled (state) && ! state.recording && ! state.writeActive;
    }

    inline TextKey modeTextKey (automation::Mode mode) noexcept
    {
        switch (mode)
        {
            case automation::Mode::read:  return TextKey::Auto_ModeRead;
            case automation::Mode::touch: return TextKey::Auto_ModeTouch;
            case automation::Mode::latch: return TextKey::Auto_ModeLatch;
            case automation::Mode::write: return TextKey::Auto_ModeWrite;
        }

        return TextKey::Auto_ModeRead;
    }

    inline TextKey snapTextKey (autosnap::Grid grid) noexcept
    {
        switch (grid)
        {
            case autosnap::Grid::off:     return TextKey::Auto_SnapOff;
            case autosnap::Grid::tenth:   return TextKey::Auto_Snap01;
            case autosnap::Grid::quarter: return TextKey::Auto_Snap025;
            case autosnap::Grid::second:  return TextKey::Auto_Snap1;
        }

        return TextKey::Auto_SnapOff;
    }

    inline TextKey paramChipTextKey (bool isMaster, bool isPair,
                                     automation::Parameter parameter) noexcept
    {
        if (isMaster)
            return parameter == automation::Parameter::Volume ? TextKey::Auto_ParamMasterVolume
                                                              : TextKey::Auto_ParamMasterPan;

        if (isPair)
            return parameter == automation::Parameter::Volume ? TextKey::Auto_ParamPairVolume
                                                              : TextKey::Auto_ParamPairPan;

        return parameter == automation::Parameter::Volume ? TextKey::Auto_ParamVolume
                                                          : TextKey::Auto_ParamPan;
    }

    //==========================================================================
    // Point editing (pure; the lane commits the result through ONE Session call)

    /** Lane edit clamp of a value: volume [-60 dB .. +6 dB] (the fader law bottom is
        the mute detent), pan -1..+1; normalized (plugin parameter) 0..1;
        curve -1..+1; time [0, maxTimeSeconds]. */
    inline float clampEditValue (automation::Parameter parameter, float value) noexcept
    {
        if (std::isnan (value))
            return 0.0f;

        if (parameter == automation::Parameter::Volume)
            return juce::jlimit (automation::minVolumeDb, laneMaxVolumeDb, value);

        return juce::jlimit (automation::minPan, automation::maxPan, value);
    }

    inline float clampEditValue (ValueAxis axis, float value) noexcept
    {
        if (std::isnan (value))
            return 0.0f;

        if (axis == ValueAxis::volume)
            return juce::jlimit (automation::minVolumeDb, laneMaxVolumeDb, value);

        if (axis == ValueAxis::pan)
            return juce::jlimit (automation::minPan, automation::maxPan, value);

        return juce::jlimit (0.0f, 1.0f, value);
    }

    //==========================================================================
    // P2-1d UX fix: value placement snap + base-level magnet (owner bug report).
    //
    // The lane band is only 38 px over the whole volume travel (~1.2 dB per
    // pixel), so a click could never land on the displayed fader value (e.g.
    // `-5.0 dB`): the mouse only addresses ~1.2 dB steps. Placement and drags
    // therefore snap the VALUE to a readable step (default 0.5 dB; Shift fine =
    // 0.1 dB) and magnetically latch to the current/static level shown by the
    // empty-lane baseline (within a couple of screen pixels). Alt bypasses both
    // (same rule as the time snap). Time snapping is untouched (AutomationSnap).

    inline constexpr float baseSnapTolerancePx = 2.0f;

    /** Value grid step for mouse placement/drag: volume 0.5 dB (fine 0.1 dB),
        pan 0.05 (fine 0.01), normalized plugin axis 0.01 (fine 0.001). */
    inline float valueSnapStep (ValueAxis axis, bool fine) noexcept
    {
        if (axis == ValueAxis::volume)
            return fine ? 0.1f : 0.5f;

        if (axis == ValueAxis::pan)
            return fine ? 0.01f : 0.05f;

        return fine ? 0.001f : 0.01f;
    }

    /** Rounds `value` to the nearest value-grid step (multiples from 0, like the
        time grid) and clamps to the lane edit range. */
    inline float snapValueToGrid (ValueAxis axis, float value, bool fine) noexcept
    {
        if (! std::isfinite (value))
            return 0.0f;

        const auto step = valueSnapStep (axis, fine);

        if (step <= 0.0f)
            return clampEditValue (axis, value);

        return clampEditValue (axis, std::round (value / step) * step);
    }

    /** Value for a mouse y: grid snap (bypassed by `altDown`), then magnetic
        snap to the current/static parameter level when it is within
        `baseTolerancePx` screen pixels (bypassed by Alt; not applied in the
        Shift fine mode so the fine drag stays free around the baseline). */
    inline float resolveLaneValue (ValueAxis axis, float rawValue, float baseValue,
                                   bool hasBaseValue, bool altDown, bool fine,
                                   juce::Rectangle<int> band,
                                   float baseTolerancePx = baseSnapTolerancePx) noexcept
    {
        const auto value = clampEditValue (axis, rawValue);

        if (altDown)
            return value;

        // The magnet tests the RAW pointer value against the drawn baseline y
        // (before the grid can move the value out of the zone).
        if (! fine && hasBaseValue && std::isfinite (baseValue))
        {
            const auto base = clampEditValue (axis, baseValue);
            const auto yValue = yForValue (axis, value, band);
            const auto yBase = yForValue (axis, base, band);

            if (std::abs (yValue - yBase) <= baseTolerancePx)
                return base;
        }

        return snapValueToGrid (axis, value, fine);
    }

    inline automation::Point sanitizePoint (ValueAxis axis, double timeSeconds, float value,
                                            float curve, double maxTimeSeconds) noexcept
    {
        automation::Point point;
        point.timeSeconds = std::isfinite (timeSeconds)
                                ? juce::jlimit (0.0, juce::jmax (0.0, maxTimeSeconds), timeSeconds)
                                : 0.0;
        point.value = clampEditValue (axis, value);
        point.curve = automation::clampCurve (curve);
        return point;
    }

    inline automation::Point sanitizePoint (automation::Parameter parameter, double timeSeconds,
                                            float value, float curve,
                                            double maxTimeSeconds) noexcept
    {
        return sanitizePoint (axisForParameter (parameter), timeSeconds, value, curve,
                              maxTimeSeconds);
    }

    /** Nearest existing point within `minGapSeconds` of `timeSeconds` (ties: smaller
        index), or -1. Used when adding: an existing point is selected instead. */
    inline int pointIndexNearTime (const std::vector<automation::Point>& points,
                                   double timeSeconds, double minGapSeconds) noexcept
    {
        int best = -1;
        double bestDistance = 0.0;
        const auto gap = juce::jmax (0.0, minGapSeconds);

        for (int i = 0; i < (int) points.size(); ++i)
        {
            const auto distance = std::abs (points[(size_t) i].timeSeconds - timeSeconds);

            if (distance > gap)
                continue;

            if (best < 0 || distance < bestDistance)
            {
                best = i;
                bestDistance = distance;
            }
        }

        return best;
    }

    struct AddPointResult
    {
        int index = -1;      ///< existing point index, or the new point's index
        bool added = false;
    };

    /** Adds a point (time already snapped by the caller), clamped and inserted in
        time order (after any equal-time point, like the engine's `addPoint`). If a
        point already exists within `minGapSeconds` (<= 2 screen px), that point is
        selected instead — no duplicate is created. */
    inline AddPointResult addPoint (ValueAxis axis,
                                    std::vector<automation::Point>& points,
                                    double timeSeconds, float value,
                                    double maxTimeSeconds, double minGapSeconds) noexcept
    {
        const auto near = pointIndexNearTime (points, timeSeconds, minGapSeconds);

        if (near >= 0)
            return { near, false };

        const auto point = sanitizePoint (axis, timeSeconds, value, 0.0f, maxTimeSeconds);

        auto insertion = points.begin();

        while (insertion != points.end() && insertion->timeSeconds <= point.timeSeconds)
            ++insertion;

        const auto index = (int) (insertion - points.begin());
        points.insert (insertion, point);
        return { index, true };
    }

    inline AddPointResult addPoint (automation::Parameter parameter,
                                    std::vector<automation::Point>& points,
                                    double timeSeconds, float value,
                                    double maxTimeSeconds, double minGapSeconds) noexcept
    {
        return addPoint (axisForParameter (parameter), points, timeSeconds, value,
                         maxTimeSeconds, minGapSeconds);
    }

    /** Moves an existing point: time clamped to [0, maxTime] AND between its
        neighbours with `minGapSeconds` (order never changes; when the neighbours are
        closer than two gaps the time stays and only the value changes); value clamped
        to the lane edit range; curve untouched. */
    inline bool movePoint (ValueAxis axis,
                           std::vector<automation::Point>& points, int index,
                           double timeSeconds, float value, double maxTimeSeconds,
                           double minGapSeconds) noexcept
    {
        if (index < 0 || index >= (int) points.size())
            return false;

        auto& point = points[(size_t) index];
        const auto gap = juce::jmax (0.0, minGapSeconds);
        const auto maxTime = juce::jmax (0.0, maxTimeSeconds);
        double newTime = std::isfinite (timeSeconds)
                             ? juce::jlimit (0.0, maxTime, timeSeconds)
                             : point.timeSeconds;
        const auto low = index > 0
                             ? points[(size_t) (index - 1)].timeSeconds + gap
                             : 0.0;
        const auto high = index + 1 < (int) points.size()
                              ? points[(size_t) (index + 1)].timeSeconds - gap
                              : maxTime;

        if (low <= high)
            newTime = juce::jlimit (low, high, newTime);
        else
            newTime = point.timeSeconds;

        point.timeSeconds = newTime;
        point.value = clampEditValue (axis, value);
        return true;
    }

    inline bool movePoint (automation::Parameter parameter,
                           std::vector<automation::Point>& points, int index,
                           double timeSeconds, float value, double maxTimeSeconds,
                           double minGapSeconds) noexcept
    {
        return movePoint (axisForParameter (parameter), points, index, timeSeconds, value,
                          maxTimeSeconds, minGapSeconds);
    }

    inline bool deletePoint (std::vector<automation::Point>& points, int index) noexcept
    {
        if (index < 0 || index >= (int) points.size())
            return false;

        points.erase (points.begin() + index);
        return true;
    }

    inline bool setPointCurve (std::vector<automation::Point>& points, int index,
                               float curve) noexcept
    {
        if (index < 0 || index >= (int) points.size())
            return false;

        const auto clamped = automation::clampCurve (curve);

        if (points[(size_t) index].curve == clamped)
            return false;

        points[(size_t) index].curve = clamped;
        return true;
    }

    inline void clearPoints (std::vector<automation::Point>& points) noexcept
    {
        points.clear();
    }

    /** Curve shape from a vertical handle drag: 50 px = 1.0 unit, clamped to -1..+1.
        The direction is chosen so the drawn handle follows the pointer (a rising
        segment's handle moves down for positive curve in the engine's bezier, so
        "drag up" may mean "decrease" there). */
    inline float curveForHandleDrag (ValueAxis axis,
                                     const std::vector<automation::Point>& points, int index,
                                     float startCurve, double dragUpPixels,
                                     juce::Rectangle<int> curveBand) noexcept
    {
        if (index < 0 || index + 1 >= (int) points.size())
            return automation::clampCurve (startCurve);

        const auto& p1 = points[(size_t) index];
        const auto& p2 = points[(size_t) (index + 1)];
        const auto handleYFor = [&] (float curve)
        {
            const auto handle = shapeHandleForAxis (axis, p1.timeSeconds, p1.value,
                                                    p2.timeSeconds, p2.value, curve);
            return handle.valid ? (double) yForValue (axis, handle.value, curveBand) : 0.0;
        };

        const auto y0 = handleYFor (startCurve);
        const auto yUp = handleYFor (juce::jlimit (automation::minCurve, automation::maxCurve,
                                                   startCurve + 0.05f));
        const auto direction = (yUp <= y0) ? 1.0 : -1.0;
        const auto delta = direction * dragUpPixels / shapeHandlePixelsPerUnit;
        return automation::clampCurve (startCurve + (float) delta);
    }

    inline float curveForHandleDrag (automation::Parameter parameter,
                                     const std::vector<automation::Point>& points, int index,
                                     float startCurve, double dragUpPixels,
                                     juce::Rectangle<int> curveBand) noexcept
    {
        return curveForHandleDrag (axisForParameter (parameter), points, index, startCurve,
                                   dragUpPixels, curveBand);
    }

    /** Curve shape from a drag of the selected point's `side` handle (P2-1d owner
        bug: both endpoints of a segment must bend it). An in-handle edits the
        PREVIOUS point's `curve` (`selected-1`, segment i-1 -> i); an out-handle edits
        the selected point's `curve` (`selected`, segment i -> i+1). The sign/scale is
        the same as `curveForHandleDrag` for that segment's handle (50 px = 1.0, the
        drawn diamond follows the pointer). Missing neighbour / out-of-range point
        returns the clamped `startCurve` unchanged (no draggable handle). */
    inline float curveForShapeHandleDrag (ValueAxis axis,
                                          const std::vector<automation::Point>& points,
                                          int selectedPointIndex, ShapeHandleSide side,
                                          float startCurve, double dragUpPixels,
                                          juce::Rectangle<int> curveBand) noexcept
    {
        const auto curveIndex = shapeHandleCurvePointIndex (
            selectedPointIndex, (int) points.size(), side);
        return curveForHandleDrag (axis, points, curveIndex, startCurve, dragUpPixels,
                                   curveBand);
    }

    inline float curveForShapeHandleDrag (automation::Parameter parameter,
                                          const std::vector<automation::Point>& points,
                                          int selectedPointIndex, ShapeHandleSide side,
                                          float startCurve, double dragUpPixels,
                                          juce::Rectangle<int> curveBand) noexcept
    {
        return curveForShapeHandleDrag (axisForParameter (parameter), points, selectedPointIndex,
                                        side, startCurve, dragUpPixels, curveBand);
    }

    //==========================================================================
    // Readouts / formatting

    /** `M:SS.s` — same format as the FX window's clip time (`fxwin::formatClipTime`). */
    inline juce::String formatPointTime (double seconds)
    {
        if (! std::isfinite (seconds) || seconds < 0.0)
            seconds = 0.0;

        const auto totalTenths = (juce::int64) std::llround (seconds * 10.0);
        const auto minutes = totalTenths / 600;
        const auto secs = (totalTenths / 10) % 60;
        const auto tenths = totalTenths % 10;

        return juce::String::formatted ("%lld:%02lld.%lld", (long long) minutes,
                                        (long long) secs, (long long) tenths);
    }

    /** `-6.2 dB`, `+3.0 dB`, `-inf` (the fader floor reads as the mute detent). */
    inline juce::String formatVolumeValue (float db)
    {
        if (! std::isfinite (db) || fader::level.isSilentDb (db))
            return "-inf";

        auto text = juce::String (db, 1);

        if (db > 0.0f && ! text.startsWith ("+"))
            text = "+" + text;

        return text + " dB";
    }

    /** `L 35`, `C`, `R 40` (percent of the pan travel). */
    inline juce::String formatPanValue (float pan)
    {
        const auto clamped = juce::jlimit (automation::minPan, automation::maxPan,
                                           std::isfinite (pan) ? pan : 0.0f);
        const auto percent = (int) std::lround (std::abs (clamped) * 100.0f);

        if (percent <= 0)
            return "C";

        return juce::String (clamped < 0.0f ? "L" : "R") + " " + juce::String (percent);
    }

    inline juce::String formatPointValue (automation::Parameter parameter, float value)
    {
        return parameter == automation::Parameter::Volume ? formatVolumeValue (value)
                                                          : formatPanValue (value);
    }

    /** `Auto_PointReadout` body: `{time}  {value}` (UX §3.1). */
    inline juce::String pointReadout (automation::Parameter parameter, double timeSeconds,
                                      float value)
    {
        return formatPointTime (timeSeconds) + "  " + formatPointValue (parameter, value);
    }
}
