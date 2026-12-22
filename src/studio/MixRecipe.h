// raw-radio-studio — JSON mix recipe (v1/v2/v3/v4/v5): schema + STRICT parser (pure, header-only).
//
// Owner request 2026-12-14: a mix must apply and REPEAT headlessly, without the GUI,
// so the whole "session tweaking" stage can be scripted. The recipe is a small JSON
// document; this header is the only place that knows its shape, and it is
// deliberately pure (juce_core only, no engine, no GUI) so the unit-test binary can
// cover every validation rule without a session:
//
//   {
//     "version": 2,
//     "masterGainDb": 0.0,
//     "tracks":  [ { "index": 1, "gainDb": 0.0, "pan": -0.3, "mute": false, "solo": false } ],
//     "buses":   [ { "name": "Reverb", "returnGainDb": -8.0,
//                    "plugins": [ { "vendor": "Vendor", "name": "Plugin", "optional": false } ] } ],
//     "sends":   [ { "trackIndex": 6, "bus": "Reverb", "levelDb": -10.0, "enabled": true } ],
//     "plugins": [ { "trackIndex": 1, "vendor": "Vendor", "name": "Plugin", "optional": false } ],
//     "clipPlugins": [ { "trackIndex": 1, "clipId": "1042", "builtin": "lowpass",
//                        "params": { "frequency": 8000.0 }, "optional": true } ]
//   }
//
// Version 2 adds the EXTERNAL (hosted) plugin state and CLIP plugin instances: an
// external entry may carry `ordinal` (0-based index among the scope's external plugins,
// chain order; default 0) and `state` (non-empty valid base64 of the plugin state, max
// 2 MiB decoded). `clipPlugins[]` (v2 ONLY; refused in v1) holds plugins hosted on an
// AUDIO clip's own plugin list, addressed by `trackIndex` + `clipId` (the clip's
// `EditItemID` string, stable across save/reopen/move/trim, but NOT split/duplicate/
// recreate/track move): either a built-in (`builtin` + `params`) or an external plugin
// (`vendor` + `name` + `ordinal` + `state`). Both are refused in a v1 document;
// `params` stays built-in only. The writer emits version 2 when clipPlugins exist or an
// external entry has state / an explicit ordinal, so a built-in-only capture without
// clip plugins stays byte-identical to the v1 document.
//
// Version 3 (P1-2) adds three additive fields:
//   * `clipEdits[]`: per-AUDIO-clip gain/pan/offset/pitch edits, addressed like
//     `clipPlugins[]` by 1-based `trackIndex` + `clipId`, with an optional flag:
//     `{ "trackIndex": 1, "clipId": "1042", "gainDb": -3.0, "pan": 0.25,
//        "offsetSeconds": 0.0, "pitchSemitones": 0.0, "optional": true }`.
//     Ranges: gainDb -60..+12, pan -1..+1, offsetSeconds >= 0 finite,
//     pitchSemitones -24..+24. Duplicate (trackIndex, clipId) entries are refused.
//   * `enabled` on every `PluginRef` (plugins, buses[].plugins, masterPlugins,
//     clipPlugins; built-in and external): false = bypassed (`Plugin::setEnabled`).
//     Absent means "not specified": a sparse recipe leaves the plugin untouched, an
//     EXACT snapshot (`pluginsExact: true`) means enabled (true). Capture writes
//     only `false`.
//   * `pluginsExact`: top-level bool (v3 only, default false). True = the recipe is
//     a COMPLETE snapshot of every plugin chain: all audio tracks, the return tracks
//     of the listed buses, the master and all clips named in `clipPlugins[]` —
//     missing plugins are inserted, extra plugins are removed, state/params/enabled
//     are applied. Bus creation/removal (`buses[]`) stays sparse.
// All three fields are refused in a version < 3 document; the writer emits version 3
// only when v3 data exists (v1/v2 documents stay byte-identical). A scene body may
// carry them too; nested `scenes` are still refused.
//
// Version 4 (P2-1c; FR-AUT-1/7) adds three additive automation fields:
//   * `panAutomation[]`: per-track PAN curves (every linked-pair member is refused:
//     a pair owns its curve through `pairAutomation[]`):
//       { "trackIndex": 1, "points": [ { "time": 0.0, "pan": -0.5, "curve": 0.0 } ] }
//     `pan` is -1..+1, `curve` -1..+1, `time` >= 0 and never going backwards; an
//     EMPTY `points` list means "clear this track's pan automation". Duplicate
//     trackIndex entries are refused.
//   * `masterAutomation`: the master's curves, each sub-object optional (absent =
//     untouched, `"points": []` = clear):
//       { "volume": { "points": [ { "time": 0.0, "db": 0.0, "curve": 0.0 } ] },
//         "pan":    { "points": [ { "time": 0.0, "pan": 0.0, "curve": 0.0 } ] } }
//     An empty object (neither `volume` nor `pan`) is refused.
//   * `pairAutomation[]`: linked-pair curves by `LinkedTrackGroup::id` (one curve set
//     applied once to every member, FR-AUT-1):
//       { "pairId": "pair-1", "optional": true,
//         "volume": { "points": [ { "time": 0.0, "db": 0.0, "curve": 0.0 } ] },
//         "pan":    { "points": [ { "time": 0.0, "pan": 0.0, "curve": 0.0 } ] } }
//     `pairId` is required and non-empty; duplicates are refused; at least one of
//     `volume`/`pan` is required (each optional; `"points": []` = clear). `optional`
//     defaults to false: an unknown pair is then a hard failure, true = warning + skip
//     (capture writes `optional: true`, exactly like clip target entries).
// All three fields are refused in a version < 4 document; the writer emits version 4
// only when v4 data exists (v1/v2/v3 documents stay byte-identical; a v5 writer keeps
// every v1..v4 document byte-identical too).
//
// Version 5 (P2-2c; FR-AUT-8 / FR-AUT-7) adds one additive field:
//   * `pluginAutomation[]`: plugin parameter automation curves (P2-2a targets),
//     applied to effects on tracks / cue-mix returns / the master:
//       { "scope": "track" | "bus" | "master",
//         "trackIndex": 1,            // scope "track" only (1-based, return tracks allowed)
//         "bus": "Reverb",            // scope "bus" only (exact cue-mix name)
//         "builtin": "delay", "index": 0,   // builtin branch: catalogue id + 0-based
//                                            // occurrence among the same typeId (default 0)
//         "vendor": "V", "name": "N", "ordinal": 0,  // external branch (0-based among
//                                                    // hosted externals, default 0)
//         "paramId": "mix proportion",       // AutomatableParameter::paramID
//         "points": [ { "time": 0.0, "value": 0.5, "curve": 0.0 } ],  // normalized 0..1
//         "optional": true }
//     `scope` is mandatory; `trackIndex`/`bus` are refused for the other scopes;
//     plugin identity is exactly ONE branch (builtin+index or vendor+name+ordinal —
//     mixing them is an error); `paramId` is required and non-empty; `points` is
//     required (an EMPTY list clears the curve), each point `value` is normalized
//     0..1, `curve` -1..+1, `time` >= 0 and never going backwards; at most 10 000
//     points (`pluginparam::maxPoints`) per curve and at most 1000 entries;
//     duplicate key (scope, trackIndex|bus, plugin identity, paramId) is refused;
//     `optional` defaults to false (a missing plugin/parameter is then a hard
//     failure). `params`/`state`/`enabled` are refused on an entry.
// `pluginAutomation` is refused in a version < 5 document; the writer emits version 5
// only when `pluginAutomation` is non-empty (v1..v4 documents stay byte-identical).
//
// Rules the parser enforces (a mix that silently misapplies is worse than a refusal):
//   * every field except `version` is optional; `version` must be 1, 2, 3, 4 or 5;
//   * track numbers (`index`, `trackIndex`) are 1-BASED, like the mixer's TRK 1.., and
//     must fall in 1..<numAudioTracks> — the caller passes the count in;
//   * `pan` is -1..+1, `gainDb`/`masterGainDb`/`returnGainDb` -60..+12 dB,
//     `levelDb` -100..+12 dB; a value outside is an error naming the field;
//   * an UNKNOWN key anywhere is an error (a typo like "gain" instead of "gainDb"
//     must not be silently ignored);
//   * `optional` defaults to false (a missing plugin is then a hard failure).
//
// Numbers must be real numbers: `true`, `"0"` and `null` are refused rather than
// coerced. Applying the parsed recipe is `studio/MixRecipeApply.h` (engine side).

#pragma once

#include <juce_core/juce_core.h>

#include "BuiltinEffects.h"
#include "PluginParameterMap.h"

#include <cmath>
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace rrs::mixrecipe
{
    inline constexpr int schemaVersion = 5;
    inline constexpr int minSchemaVersion = 1;
    inline constexpr int maxPluginStateBytes = 2 * 1024 * 1024;
    /** v5: maximum number of `pluginAutomation[]` entries in one recipe. */
    inline constexpr int maxPluginAutomationEntries = 1000;
    /** v5: maximum number of points on one plugin parameter curve (shared with
        the P2-2a Session API limit in `PluginParameterMap.h`). */
    inline constexpr int maxPluginAutomationPoints = pluginparam::maxPoints;

    inline constexpr double minGainDb = -60.0;
    inline constexpr double maxGainDb = 12.0;
    inline constexpr double minSendLevelDb = -100.0;
    inline constexpr double maxSendLevelDb = 12.0;
    inline constexpr double minPan = -1.0;
    inline constexpr double maxPan = 1.0;
    inline constexpr double minAutomationDb = -60.0;
    inline constexpr double maxAutomationDb = 12.0;
    inline constexpr double minAutomationCurve = -1.0;
    inline constexpr double maxAutomationCurve = 1.0;
    inline constexpr double minPitchSemitones = -24.0;
    inline constexpr double maxPitchSemitones = 24.0;

    /** The `ordinal` field: remembers whether it was explicitly present, so a
        hand-built recipe that sets `ordinal = 0` is still distinguishable from the
        default (v1 / built-in reject any explicit `ordinal`). */
    struct PluginOrdinal
    {
        int value = 0;
        bool specified = false;

        PluginOrdinal() = default;
        PluginOrdinal (int v) noexcept : value (v), specified (true) {}
        PluginOrdinal& operator= (int v) noexcept { value = v; specified = true; return *this; }
        operator int() const noexcept { return value; }
    };

    /** One plugin: either an EXTERNAL plugin by exact identity (`manufacturerName` +
        `name` in JUCE's terms) or a BUILT-IN effect by its studio type id. The two are
        mutually exclusive - a recipe that names both is a mistake, not a preference. */
    struct PluginRef
    {
        juce::String vendor;
        juce::String name;

        /** `true`: a missing plugin is a warning; `false` (the default): a failure. */
        bool optional = false;

        /** A built-in effect id (`builtin::effects()`): "reverb", "eq", ... */
        juce::String builtin;

        /** Built-in parameters to set, in the parameter's OWN units, by id or by exact
            name (case-insensitive). Only valid with `builtin`. */
        std::vector<std::pair<juce::String, double>> params;

        /** External only, v2: 0-based index among the scope's external plugins in
            chain order (matches `getTrackPlugins`/`getMasterPlugins`). Default 0. */
        PluginOrdinal ordinal;

        /** External only, v2: base64 of the plugin state (max 2 MiB decoded). Empty
            means "no state carried". */
        juce::String state;

        /** v3: explicit bypass flag. `nullopt` = not specified (sparse recipe leaves
            the plugin untouched; exact snapshot treats it as enabled). Capture writes
            only `false`. */
        std::optional<bool> enabled;

        bool isBuiltin() const noexcept { return builtin.isNotEmpty(); }
    };

    /** One `tracks[]` entry: the 1-based track plus whichever fields it sets. */
    struct TrackEntry
    {
        int index = 0;
        std::optional<double> gainDb;
        std::optional<double> pan;
        std::optional<bool> mute;
        std::optional<bool> solo;
    };

    /** One `buses[]` entry: a cue bus (aux return) with its plugins. */
    struct BusEntry
    {
        juce::String name;
        std::optional<double> returnGainDb;
        std::vector<PluginRef> plugins;
    };

    /** One `sends[]` entry: a track's send into a named bus. */
    struct SendEntry
    {
        int trackIndex = 0;
        juce::String bus;
        std::optional<double> levelDb;
        std::optional<bool> enabled;
    };

    /** One `plugins[]` entry: a plugin on a track's insert chain. */
    struct TrackPluginEntry
    {
        int trackIndex = 0;
        PluginRef plugin;
    };

    /** One `clipPlugins[]` entry (v2 only): a plugin on an AUDIO clip's own
        `pluginList` (stored as `<PLUGIN>` children of `<AUDIOCLIP>`). The clip is
        addressed by its stable `EditItemID` string (`Session::getClipId`), which
        survives save/reopen/move/trim but NOT split/duplicate/recreate. */
    struct ClipPluginEntry
    {
        int trackIndex = 0;       ///< 1-based track number (like `plugins[]`)
        juce::String clipId;      ///< `clip->itemID.toString()`
        PluginRef plugin;
    };

    /** One `clipEdits[]` entry (v3 only): per-clip level/pan/source-offset/pitch
        edits addressed by the same 1-based track + clip id as `clipPlugins[]`. A
        missing clip is an error before mutations when required, or a warning + skip
        when `optional` (capture writes `optional: true`, exactly like clipPlugins). */
    struct ClipEditEntry
    {
        int trackIndex = 0;
        juce::String clipId;
        std::optional<double> gainDb;
        std::optional<double> pan;
        std::optional<double> offsetSeconds;
        std::optional<double> pitchSemitones;
        bool optional = false;
    };

    /** One point of a track's volume automation curve. */
    struct AutomationPoint
    {
        double timeSeconds = 0.0;
        double gainDb = 0.0;
        double curve = 0.0;   ///< Tracktion's segment shape, -1 .. +1 (0 = linear)
    };

    /** One `automation[]` entry: a track's whole volume curve (replaces it). An EMPTY
        `points` list means "clear this track's volume automation". */
    struct AutomationEntry
    {
        int trackIndex = 0;
        std::vector<AutomationPoint> points;
    };

    /** One point of a track's PAN automation curve (v4). `pan` is -1..+1. */
    struct PanAutomationPoint
    {
        double timeSeconds = 0.0;
        double pan = 0.0;
        double curve = 0.0;   ///< Tracktion's segment shape, -1 .. +1 (0 = linear)
    };

    /** One `panAutomation[]` entry (v4): a track's whole pan curve. An EMPTY `points`
        list means "clear this track's pan automation". */
    struct PanAutomationEntry
    {
        int trackIndex = 0;
        std::vector<PanAutomationPoint> points;
    };

    /** `masterAutomation` (v4): the master's volume and/or pan curves. An absent
        optional sub-curve leaves that parameter untouched; a present EMPTY list clears
        the curve. The parser refuses an object that sets neither. */
    struct MasterAutomation
    {
        std::optional<std::vector<AutomationPoint>> volume;
        std::optional<std::vector<PanAutomationPoint>> pan;

        bool hasAnyCurve() const noexcept
        {
            return volume.has_value() || pan.has_value();
        }
    };

    /** One `pairAutomation[]` entry (v4): a linked pair's curves, addressed by
        `LinkedTrackGroup::id` (FR-AUT-1: one curve set applied once to every member).
        `pairId` is required and non-empty; at least one of `volume` / `pan` must be
        present (absent = untouched, empty list = clear). `optional`: an unknown pair
        is a warning + skip when true, a hard failure (before mutations) when false. */
    struct PairAutomationEntry
    {
        juce::String pairId;
        std::optional<std::vector<AutomationPoint>> volume;
        std::optional<std::vector<PanAutomationPoint>> pan;
        bool optional = false;

        bool hasAnyCurve() const noexcept
        {
            return volume.has_value() || pan.has_value();
        }
    };

    /** v5 (P2-2c): addressing scope of a `pluginAutomation[]` entry. */
    enum class PluginAutomationScope
    {
        track,   ///< `trackIndex` (1-based; a return track is a plain track too)
        bus,     ///< `bus`: exact cue-mix name (see `findBus`)
        master   ///< the master chain
    };

    inline const char* pluginAutomationScopeName (PluginAutomationScope scope) noexcept
    {
        switch (scope)
        {
            case PluginAutomationScope::track:  return "track";
            case PluginAutomationScope::bus:    return "bus";
            case PluginAutomationScope::master: return "master";
        }

        return "track";
    }

    /** One point of a plugin-parameter automation curve (v5). `value` is the
        NORMALISED parameter position 0..1 (the engine's `AutomatableParameter`
        converts to/from native units); `curve` is Tracktion's segment shape
        -1..+1 (0 = linear). */
    struct PluginAutomationPoint
    {
        double timeSeconds = 0.0;
        double value = 0.0;   ///< normalized 0 .. 1
        double curve = 0.0;   ///< -1 .. +1
    };

    /** One `pluginAutomation[]` entry (v5): a plugin parameter's whole automation
        curve. `scope` + `trackIndex`|`bus` address the chain; the plugin identity
        is exactly ONE branch — built-in (`builtin` catalogue id + 0-based `index`
        occurrence among the same typeId) or external (`vendor` + `name` + 0-based
        `ordinal` among hosted externals). `points` is required; an EMPTY list
        means "clear this parameter's curve". `optional`: a missing plugin or
        parameter is a warning + skip when true, a hard failure before mutations
        when false. */
    struct PluginAutomationEntry
    {
        PluginAutomationScope scope = PluginAutomationScope::track;
        int trackIndex = 0;        ///< scope == track: 1-based engine track
        juce::String bus;          ///< scope == bus: exact cue-mix name
        juce::String builtin;      ///< builtin branch: catalogue type id
        int index = 0;             ///< builtin branch: 0-based occurrence among same typeId
        juce::String vendor;       ///< external branch
        juce::String name;         ///< external branch
        int ordinal = 0;           ///< external branch: 0-based among hosted externals
        juce::String paramId;      ///< `AutomatableParameter::paramID`
        std::vector<PluginAutomationPoint> points;
        bool optional = false;

        bool isBuiltin() const noexcept { return builtin.isNotEmpty(); }
    };

    /** The parsed recipe. */
    struct Recipe;

    /** One marked region a recipe's `scenes[]` entry may target: the engine marker
        id plus the label `region` may match by exact text. The caller passes these
        in timeline order; a numeric `region` is its 1-based position in this list. */
    struct SceneRegion
    {
        int markerId = 0;
        juce::String label;
    };

    /** One `scenes[]` entry: a region selector plus a parsed MixRecipe body. */
    struct SceneEntry
    {
        juce::String region;      ///< the selector as written (number or label)
        int markerId = 0;         ///< resolved region marker id
        juce::String sceneJson;   ///< compact JSON of `scene` (validated)
        std::shared_ptr<Recipe> scene; ///< parsed scene body
    };

    struct Recipe
    {
        int version = 0;
        std::optional<double> masterGainDb;
        std::vector<TrackEntry> tracks;
        std::vector<BusEntry> buses;
        std::vector<SendEntry> sends;
        std::vector<TrackPluginEntry> plugins;
        std::vector<ClipPluginEntry> clipPlugins;
        std::vector<ClipEditEntry> clipEdits;
        std::vector<AutomationEntry> automation;

        // v4 (P2-1c; FR-AUT-1/7): per-track pan curves, master curves and linked-pair
        // curves addressed by `LinkedTrackGroup::id`. Capture writes only non-empty
        // curves; a pair's volume curve is written ONLY to `pairAutomation[].volume`,
        // never duplicated per member in `automation[]` (per-member entries for a pair
        // member stay the legacy volume path when the pair has no volume curve).
        std::vector<PanAutomationEntry> panAutomation;
        MasterAutomation masterAutomation;
        std::vector<PairAutomationEntry> pairAutomation;

        // v5 (P2-2c; FR-AUT-8/7): plugin parameter automation curves on tracks,
        // cue-mix returns and the master (`scope` addresses one of the three). The
        // writer emits public ids only when non-empty; v1..v4 documents stay
        // byte-identical.
        std::vector<PluginAutomationEntry> pluginAutomation;

        /** v3: true = COMPLETE snapshot of every plugin chain (see the header note). */
        bool pluginsExact = false;

        /** `masterPlugins[]`: BUILT-IN effects on the master bus (FR-MM-8) in v1, plus
            EXTERNAL hosted plugins in v2 (vendor/name/optional/ordinal/state). */
        std::vector<PluginRef> masterPlugins;

        /** Optional `scenes[]`: per-region mix scenes carried in a full recipe
            document. They are NOT applied by `MixRecipeApply::apply` — the CLI
            saves them into the Edit as region scenes. A scene body cannot itself
            contain `scenes` (strict). Two entries naming the same region (by number
            or label) are a validation error (duplicates are refused, not merged). */
        std::vector<SceneEntry> scenes;
    };

    /** Validates a VOLUME curve's points (`automation[]`, `masterAutomation.volume`,
        `pairAutomation[].volume`): finite numbers, time >= 0 and non-decreasing,
        dB inside -60 .. +12, curve inside -1 .. +1. Empty when usable (an empty list
        is valid and means "clear the curve"). Returns "<where>: <what>" otherwise. */
    inline juce::String automationPointsError (const std::vector<AutomationPoint>& points)
    {
        double previousTime = 0.0;

        for (int i = 0; i < (int) points.size(); ++i)
        {
            const auto& point = points[(size_t) i];
            const auto where = "points[" + juce::String (i) + "]";

            if (! std::isfinite (point.timeSeconds) || ! std::isfinite (point.gainDb)
                || ! std::isfinite (point.curve))
                return where + ": not a number";

            if (point.timeSeconds < 0.0)
                return where + ".time: must be >= 0";

            if (i > 0 && point.timeSeconds < previousTime)
                return where + ".time: must not go backwards";

            if (point.gainDb < minAutomationDb || point.gainDb > maxAutomationDb)
                return where + ".db: " + juce::String (point.gainDb, 4) + " is outside "
                       + juce::String (minAutomationDb, 4) + " .. "
                       + juce::String (maxAutomationDb, 4);

            if (point.curve < minAutomationCurve || point.curve > maxAutomationCurve)
                return where + ".curve: " + juce::String (point.curve, 4) + " is outside -1 .. 1";

            previousTime = point.timeSeconds;
        }

        return {};
    }

    /** Validates a PAN curve's points (`panAutomation[]`, `masterAutomation.pan`,
        `pairAutomation[].pan`): the same rules with pan bounded to -1 .. +1. An empty
        list is valid and means "clear the curve". */
    inline juce::String panAutomationPointsError (const std::vector<PanAutomationPoint>& points)
    {
        double previousTime = 0.0;

        for (int i = 0; i < (int) points.size(); ++i)
        {
            const auto& point = points[(size_t) i];
            const auto where = "points[" + juce::String (i) + "]";

            if (! std::isfinite (point.timeSeconds) || ! std::isfinite (point.pan)
                || ! std::isfinite (point.curve))
                return where + ": not a number";

            if (point.timeSeconds < 0.0)
                return where + ".time: must be >= 0";

            if (i > 0 && point.timeSeconds < previousTime)
                return where + ".time: must not go backwards";

            if (point.pan < minPan || point.pan > maxPan)
                return where + ".pan: " + juce::String (point.pan, 4) + " is outside "
                       + juce::String (minPan, 4) + " .. " + juce::String (maxPan, 4);

            if (point.curve < minAutomationCurve || point.curve > maxAutomationCurve)
                return where + ".curve: " + juce::String (point.curve, 4) + " is outside -1 .. 1";

            previousTime = point.timeSeconds;
        }

        return {};
    }

    /** Empty when `entry` is usable on a session with `numAudioTracks` tracks, else
        "<where>: <what>". The parser refuses malformed JSON already; this re-checks a
        hand-built Recipe BEFORE the first mutation (the same rule as a missing plugin). */
    inline juce::String automationEntryError (const AutomationEntry& entry, int numAudioTracks)
    {
        if (entry.trackIndex < 1 || entry.trackIndex > numAudioTracks)
            return "trackIndex " + juce::String (entry.trackIndex) + " is outside 1 .. "
                   + juce::String (numAudioTracks);

        return automationPointsError (entry.points);
    }

    /** v4: same check for a `panAutomation[]` entry. */
    inline juce::String panAutomationEntryError (const PanAutomationEntry& entry,
                                                 int numAudioTracks)
    {
        if (entry.trackIndex < 1 || entry.trackIndex > numAudioTracks)
            return "trackIndex " + juce::String (entry.trackIndex) + " is outside 1 .. "
                   + juce::String (numAudioTracks);

        return panAutomationPointsError (entry.points);
    }

    /** v4: validates `masterAutomation` curves (absent sub-curves are skipped; a
        present curve is validated like any other). Empty when usable. */
    inline juce::String masterAutomationError (const MasterAutomation& master)
    {
        if (master.volume.has_value())
        {
            const auto problem = automationPointsError (*master.volume);

            if (problem.isNotEmpty())
                return "volume: " + problem;
        }

        if (master.pan.has_value())
        {
            const auto problem = panAutomationPointsError (*master.pan);

            if (problem.isNotEmpty())
                return "pan: " + problem;
        }

        return {};
    }

    /** v4: validates one `pairAutomation[]` entry's own fields and curves (pair
        resolution and duplicates are the apply step's job). Empty when usable. */
    inline juce::String pairAutomationEntryError (const PairAutomationEntry& entry)
    {
        if (entry.pairId.trim().isEmpty())
            return "pairId: missing or empty";

        if (! entry.hasAnyCurve())
            return "needs at least one of \"volume\" or \"pan\"";

        if (entry.volume.has_value())
        {
            const auto problem = automationPointsError (*entry.volume);

            if (problem.isNotEmpty())
                return "volume: " + problem;
        }

        if (entry.pan.has_value())
        {
            const auto problem = panAutomationPointsError (*entry.pan);

            if (problem.isNotEmpty())
                return "pan: " + problem;
        }

        return {};
    }

    /** v5: validates one plugin-parameter curve's points: finite numbers, time >= 0
        and non-decreasing, normalized value 0..1, curve -1..+1, at most
        `maxPluginAutomationPoints` (10 000) points. Empty when usable (an empty list
        is valid and means "clear the curve"). */
    inline juce::String pluginAutomationPointsError (
        const std::vector<PluginAutomationPoint>& points)
    {
        if ((int) points.size() > maxPluginAutomationPoints)
            return "too many points: " + juce::String ((int) points.size()) + " (at most "
                   + juce::String (maxPluginAutomationPoints)
                   + " per plugin parameter curve)";

        double previousTime = 0.0;

        for (int i = 0; i < (int) points.size(); ++i)
        {
            const auto& point = points[(size_t) i];
            const auto where = "points[" + juce::String (i) + "]";

            if (! std::isfinite (point.timeSeconds) || ! std::isfinite (point.value)
                || ! std::isfinite (point.curve))
                return where + ": not a number";

            if (point.timeSeconds < 0.0)
                return where + ".time: must be >= 0";

            if (i > 0 && point.timeSeconds < previousTime)
                return where + ".time: must not go backwards";

            if (point.value < 0.0 || point.value > 1.0)
                return where + ".value: " + juce::String (point.value, 4)
                       + " is outside 0 .. 1";

            if (point.curve < minAutomationCurve || point.curve > maxAutomationCurve)
                return where + ".curve: " + juce::String (point.curve, 4)
                       + " is outside -1 .. 1";

            previousTime = point.timeSeconds;
        }

        return {};
    }

    /** v5: validates one `pluginAutomation[]` entry on its own (duplicates,
        plugin/bus resolution and parameter existence are checked by the apply step).
        Empty when usable. */
    inline juce::String pluginAutomationEntryError (const PluginAutomationEntry& entry,
                                                    int numAudioTracks)
    {
        switch (entry.scope)
        {
            case PluginAutomationScope::track:
                if (entry.trackIndex < 1 || entry.trackIndex > numAudioTracks)
                    return "trackIndex " + juce::String (entry.trackIndex)
                           + " is outside 1 .. " + juce::String (numAudioTracks);

                if (entry.bus.isNotEmpty())
                    return "bus only applies to scope \"bus\"";

                break;

            case PluginAutomationScope::bus:
                if (entry.bus.trim().isEmpty())
                    return "bus: missing or empty";

                if (entry.trackIndex != 0)
                    return "trackIndex only applies to scope \"track\"";

                break;

            case PluginAutomationScope::master:
                if (entry.trackIndex != 0)
                    return "trackIndex only applies to scope \"track\"";

                if (entry.bus.isNotEmpty())
                    return "bus only applies to scope \"bus\"";

                break;
        }

        if (entry.isBuiltin())
        {
            if (rrs::builtin::find (entry.builtin) == nullptr)
                return "unknown built-in \"" + entry.builtin + "\" (available: "
                       + rrs::builtin::availableIds() + ")";

            if (entry.vendor.isNotEmpty() || entry.name.isNotEmpty())
                return "builtin cannot be combined with vendor/name";

            if (entry.ordinal != 0)
                return "ordinal only applies to an external plugin";

            if (entry.index < 0)
                return "index must be a non-negative integer";
        }
        else
        {
            if (entry.vendor.trim().isEmpty())
                return "vendor: missing or empty";

            if (entry.name.trim().isEmpty())
                return "name: missing or empty";

            if (entry.index != 0)
                return "index only applies to a built-in effect";

            if (entry.ordinal < 0)
                return "ordinal must be a non-negative integer";
        }

        if (entry.paramId.trim().isEmpty())
            return "paramId: missing or empty";

        const auto pointsProblem = pluginAutomationPointsError (entry.points);

        if (pointsProblem.isNotEmpty())
            return "points: " + pointsProblem;

        return {};
    }

    /** True when the recipe NAMES at least one plugin (a track insert or a bus), i.e.
        resolving it needs the scanned plugin list. The headless path scans only then —
        a mix that touches no plugin must not pay for (or wait on) a scan. */
    inline bool needsPluginScan (const Recipe& recipe) noexcept
    {
        // A BUILT-IN effect needs no scan at all: it ships with the engine, so a recipe
        // that only uses built-ins must not pay for (or wait on) a plugin scan.
        for (auto& entry : recipe.plugins)
            if (! entry.plugin.isBuiltin())
                return true;

        for (auto& bus : recipe.buses)
            for (auto& reference : bus.plugins)
                if (! reference.isBuiltin())
                    return true;

        // Master external plugins need the scan too (built-in master effects do not).
        for (auto& reference : recipe.masterPlugins)
            if (! reference.isBuiltin())
                return true;

        // Clip external plugins need the scan; built-in clip effects do not.
        for (auto& entry : recipe.clipPlugins)
            if (! entry.plugin.isBuiltin())
                return true;

        // A scene body naming an external plugin needs the same scan.
        for (auto& scene : recipe.scenes)
            if (scene.scene != nullptr && needsPluginScan (*scene.scene))
                return true;

        return false;
    }

    /** True when `text` is a non-empty, valid base64 plugin-state blob within the
        2 MiB cap. Both the canonical standard base64 and JUCE's
        `MemoryBlock::toBase64Encoding()` form ("<len>.<chars>") are accepted; the
        standard form is what `encodePluginStateBase64` writes. */
    inline bool decodePluginStateBase64 (const juce::String& text, juce::MemoryBlock& out,
                                         juce::String& error)
    {
        error.clear();
        out.reset();

        if (text.isEmpty())
        {
            error = "empty (expected base64 plugin state)";
            return false;
        }

        const auto tooLarge = [] (juce::String& message)
        {
            message = "plugin state is too large (max "
                      + juce::String (maxPluginStateBytes) + " bytes decoded)";
            return false;
        };

        if (text.containsChar ('.'))
        {
            // JUCE MemoryBlock form: <decoded byte count>.<alphabet chars>.
            const int dot = text.indexOfChar ('.');

            if (dot <= 0)
            {
                error = "invalid base64 plugin state";
                return false;
            }

            const auto lengthText = text.substring (0, dot);
            juce::int64 declared = 0;

            for (int i = 0; i < lengthText.length(); ++i)
            {
                const auto c = lengthText[i];

                if (c < '0' || c > '9')
                {
                    error = "invalid base64 plugin state";
                    return false;
                }

                if (declared <= (juce::int64) maxPluginStateBytes)
                    declared = declared * 10 + (juce::int64) (c - '0');
            }

            if (declared <= 0)
            {
                error = "invalid base64 plugin state";
                return false;
            }

            if (declared > (juce::int64) maxPluginStateBytes)
                return tooLarge (error);

            const auto payload = text.substring (dot + 1);
            const auto payloadLength = payload.length();
            const auto expected =
                ((declared * 8) + 5) / 6;

            if ((juce::int64) payloadLength != expected)
            {
                error = "invalid base64 plugin state";
                return false;
            }

            auto payloadChars = payload.getCharPointer();

            for (int i = 0; i < payloadLength; ++i)
            {
                const auto c = payloadChars.getAndAdvance();
                const bool valid = (c == '.')
                                   || (c >= 'A' && c <= 'Z')
                                   || (c >= 'a' && c <= 'z')
                                   || (c >= '0' && c <= '9')
                                   || c == '+';

                if (! valid)
                {
                    error = "invalid base64 plugin state";
                    return false;
                }
            }

            if (! out.fromBase64Encoding (text) || (juce::int64) out.getSize() != declared)
            {
                error = "invalid base64 plugin state";
                return false;
            }

            // Canonical JUCE MemoryBlock form only (re-encoding must match exactly;
            // changed trailing padding bits decode to the same bytes but re-encode
            // differently and are rejected).
            if (out.toBase64Encoding() != text)
            {
                error = "invalid base64 plugin state";
                return false;
            }

            return true;
        }

        // Standard base64: check the alphabet and the encoded-size cap BEFORE
        // decoding so a huge string cannot allocate unbounded memory.
        const auto maxEncoded = (((juce::int64) maxPluginStateBytes + 2) / 3) * 4;
        const auto textLength = text.length();

        if ((juce::int64) textLength > maxEncoded)
            return tooLarge (error);

        auto textChars = text.getCharPointer();

        for (int i = 0; i < textLength; ++i)
        {
            const auto c = textChars.getAndAdvance();
            const bool valid = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')
                               || (c >= '0' && c <= '9') || c == '+' || c == '/'
                               || c == '=';

            if (! valid)
            {
                error = "invalid base64 plugin state";
                return false;
            }
        }

        juce::MemoryOutputStream decoded (juce::jmin ((size_t) maxPluginStateBytes,
                                                      (size_t) 4096));

        if (! juce::Base64::convertFromBase64 (decoded, text)
            || decoded.getDataSize() == 0)
        {
            error = "invalid base64 plugin state";
            return false;
        }

        if (decoded.getDataSize() > (size_t) maxPluginStateBytes)
            return tooLarge (error);

        // Canonical base64 only: re-encoding must reproduce the exact text (rejects
        // non-canonical padding such as "AA=A" that the tolerant decoder accepts).
        if (juce::Base64::toBase64 (decoded.getData(), decoded.getDataSize()) != text)
        {
            error = "invalid base64 plugin state";
            return false;
        }

        out.replaceAll (decoded.getData(), decoded.getDataSize());
        return true;
    }

    inline juce::String encodePluginStateBase64 (const juce::MemoryBlock& bytes)
    {
        if (bytes.getSize() == 0)
            return {};

        return juce::Base64::toBase64 (bytes.getData(), bytes.getSize());
    }

    /** True when any entry carries v2-only data. A built-in `optional: true` was
        only accepted by the v2 master/plugin parser (v1 master entries take
        `builtin` + `params` only), so it forces version 2 as well. */
    inline bool needsVersion2 (const Recipe& recipe) noexcept
    {
        // Clip plugins only exist in v2 (a v1 document refuses `clipPlugins`).
        if (! recipe.clipPlugins.empty())
            return true;

        const auto needs = [] (const PluginRef& reference)
        {
            if (reference.isBuiltin())
                return reference.optional;

            return (reference.ordinal.specified && reference.ordinal.value > 0)
                   || reference.state.isNotEmpty();
        };

        for (auto& entry : recipe.plugins)
            if (needs (entry.plugin))
                return true;

        for (auto& bus : recipe.buses)
            for (auto& reference : bus.plugins)
                if (needs (reference))
                    return true;

        for (auto& reference : recipe.masterPlugins)
            if (needs (reference))
                return true;

        // A parsed v2 document with an EXPLICIT `ordinal: 0` must round-trip as v2
        // (otherwise the explicit ordinal is dropped and re-reads as implicit).
        if (recipe.version >= 2)
        {
            const auto hasExplicitOrdinal = [] (const PluginRef& reference)
            {
                return ! reference.isBuiltin() && reference.ordinal.specified;
            };

            for (auto& entry : recipe.plugins)
                if (hasExplicitOrdinal (entry.plugin))
                    return true;

            for (auto& bus : recipe.buses)
                for (auto& reference : bus.plugins)
                    if (hasExplicitOrdinal (reference))
                        return true;

            for (auto& reference : recipe.masterPlugins)
                if (hasExplicitOrdinal (reference))
                    return true;
        }

        return false;
    }

    /** True when the recipe carries any v3-only field: `clipEdits`, an explicit
        `enabled`, or `pluginsExact`. */
    inline bool needsVersion3 (const Recipe& recipe) noexcept
    {
        if (recipe.pluginsExact || ! recipe.clipEdits.empty())
            return true;

        const auto hasEnabled = [] (const PluginRef& reference)
        {
            return reference.enabled.has_value();
        };

        for (auto& entry : recipe.plugins)
            if (hasEnabled (entry.plugin))
                return true;

        for (auto& bus : recipe.buses)
            for (auto& reference : bus.plugins)
                if (hasEnabled (reference))
                    return true;

        for (auto& reference : recipe.masterPlugins)
            if (hasEnabled (reference))
                return true;

        for (auto& entry : recipe.clipPlugins)
            if (hasEnabled (entry.plugin))
                return true;

        return false;
    }

    /** True when the recipe carries any v4-only field: `panAutomation[]`,
        `masterAutomation` (any sub-curve) or `pairAutomation[]`. */
    inline bool needsVersion4 (const Recipe& recipe) noexcept
    {
        return ! recipe.panAutomation.empty()
               || recipe.masterAutomation.hasAnyCurve()
               || ! recipe.pairAutomation.empty();
    }

    /** True when the recipe carries any v5-only field: `pluginAutomation[]`. */
    inline bool needsVersion5 (const Recipe& recipe) noexcept
    {
        return ! recipe.pluginAutomation.empty();
    }

    /** The schema version `toJson` writes: 5 only when v5 data exists, else 4 when
        v4 data exists, else 3 when v3 data exists, else 2 when v2 data exists, else
        1 (minimal version; v1/v2/v3/v4 documents stay byte-identical). */
    inline int effectiveVersion (const Recipe& recipe) noexcept
    {
        if (needsVersion5 (recipe))
            return 5;

        if (needsVersion4 (recipe))
            return 4;

        if (needsVersion3 (recipe))
            return 3;

        return needsVersion2 (recipe) ? 2 : 1;
    }

    /** Duplicate key: an EXPLICIT ordinal reserves one (scope, ordinal) slot
        regardless of vendor/name; an implicit (v1 / omitted) ordinal keeps the
        original duplicate-by-(scope, vendor, name) semantics. */
    inline juce::String externalDuplicateKey (const juce::String& scope,
                                              const PluginRef& reference)
    {
        if (reference.ordinal.specified)
            return "slot\x1f" + scope + "\x1f" + juce::String (reference.ordinal.value);

        return "ident\x1f" + scope + "\x1f" + reference.vendor.trim() + "\x1f"
               + reference.name.trim();
    }

    /** Finds an external plugin in a scope's identity list: exact (ordinal, vendor,
        name) first, then the first same-identity plugin at another ordinal (so a
        reorder/shift never inserts a duplicate). Returns the ACTUAL 0-based external
        index, or -1. Works with `Session::PluginIdentity` and any lookalike. */
    template <typename Identity>
    inline int findExternalExact (const std::vector<Identity>& identities,
                                  const PluginRef& reference)
    {
        const auto vendor = reference.vendor.trim();
        const auto name = reference.name.trim();

        for (auto& identity : identities)
            if (identity.index == reference.ordinal.value
                && identity.vendor.trim() == vendor && identity.name.trim() == name)
                return identity.index;

        return -1;
    }

    template <typename Identity>
    inline int findExternalIdentity (const std::vector<Identity>& identities,
                                     const PluginRef& reference)
    {
        if (const auto exact = findExternalExact (identities, reference); exact >= 0)
            return exact;

        const auto vendor = reference.vendor.trim();
        const auto name = reference.name.trim();

        for (auto& identity : identities)
            if (identity.vendor.trim() == vendor && identity.name.trim() == name)
                return identity.index;

        return -1;
    }

    /** P1-3 exact-chain matching: the first unused identity matching (ordinal, vendor,
        name), else the first unused identity with the same vendor/name at another
        ordinal. Returns the POSITION in `identities` (for the caller's `used` mask),
        or -1. Pure; shared by `MixRecipeApply` and the unit tests. */
    template <typename Identity>
    inline int selectExactExternalIndex (const std::vector<Identity>& identities,
                                         const std::vector<bool>& used,
                                         const PluginRef& reference)
    {
        const auto vendor = reference.vendor.trim();
        const auto name = reference.name.trim();

        for (int i = 0; i < (int) identities.size(); ++i)
        {
            if (i < (int) used.size() && used[(size_t) i])
                continue;

            const auto& identity = identities[(size_t) i];

            if (identity.index == reference.ordinal.value
                && identity.vendor.trim() == vendor && identity.name.trim() == name)
                return i;
        }

        for (int i = 0; i < (int) identities.size(); ++i)
        {
            if (i < (int) used.size() && used[(size_t) i])
                continue;

            const auto& identity = identities[(size_t) i];

            if (identity.vendor.trim() == vendor && identity.name.trim() == name)
                return i;
        }

        return -1;
    }

    /** P1-3 exact-chain matching for built-in effects: the first unused occurrence of
        `typeId` (duplicates match one-by-one in recipe order). Returns the POSITION. */
    inline int selectExactBuiltinIndex (const std::vector<juce::String>& typeIds,
                                        const std::vector<bool>& used,
                                        const juce::String& typeId)
    {
        for (int i = 0; i < (int) typeIds.size(); ++i)
        {
            if (i < (int) used.size() && used[(size_t) i])
                continue;

            if (typeIds[(size_t) i] == typeId)
                return i;
        }

        return -1;
    }

    /** True when `refs` (one scope's recipe entries, in recipe order) contains an
        earlier external entry with the same vendor/name and a lower ordinal. */
    inline bool hasEarlierSameExternalIdentity (const std::vector<const PluginRef*>& refs,
                                                const PluginRef& reference)
    {
        if (reference.isBuiltin())
            return false;

        const auto vendor = reference.vendor.trim();
        const auto name = reference.name.trim();

        for (auto* other : refs)
            if (other != nullptr && ! other->isBuiltin()
                && other->vendor.trim() == vendor && other->name.trim() == name
                && other->ordinal.value < reference.ordinal.value)
                return true;

        return false;
    }

    /** True when one external entry would INSERT into this identity list under
        apply's convergence rules (absent identity, or a second instance at the next
        ordinal when an earlier same-identity entry exists). Shared by
        `externalScopeNeedsInsert` and `MixRecipeApply`. */
    template <typename Identity>
    inline bool externalEntryExpectsInsert (const std::vector<Identity>& identities,
                                            const PluginRef& reference,
                                            bool earlierSameIdentity)
    {
        if (reference.isBuiltin())
            return false;

        if (findExternalExact (identities, reference) >= 0)
            return false;

        if (findExternalIdentity (identities, reference) < 0)
            return true;

        return reference.ordinal.value == (int) identities.size()
               && earlierSameIdentity;
    }

    /** True when applying these external entries to a scope with `identities` would
        INSERT a plugin (an unknown identity, or a second instance at the next
        ordinal): the pure decision both `MixRecipeApply` and the CLI scene pre-scan
        use to know whether the scanned plugin list is required. Built-ins and
        already-present identities never need a scan (a conflict/hole is a warning,
        not an insert). */
    template <typename Identity>
    inline bool externalScopeNeedsInsert (const std::vector<const PluginRef*>& refs,
                                          const std::vector<Identity>& identities)
    {
        for (auto* reference : refs)
        {
            if (reference == nullptr || reference->isBuiltin())
                continue;

            if (externalEntryExpectsInsert (identities, *reference,
                                            hasEarlierSameExternalIdentity (refs, *reference)))
                return true;
        }

        return false;
    }

    namespace detail
    {
        inline bool setError (juce::String& error, const juce::String& where,
                              const juce::String& what)
        {
            error = (where.isNotEmpty() ? where + ": " : juce::String()) + what;
            return false;
        }

        /** `where` for an array element, e.g. "tracks[2]". */
        inline juce::String at (const char* array, int index)
        {
            return juce::String (array) + "[" + juce::String (index) + "]";
        }

        /** The first property of `object` that is not in `allowed`, or empty. */
        inline juce::String firstUnknownKey (const juce::DynamicObject& object,
                                             std::initializer_list<const char*> allowed)
        {
            const auto& properties = object.getProperties();

            for (int i = 0; i < properties.size(); ++i)
            {
                const auto name = properties.getName (i).toString();
                bool known = false;

                for (auto* candidate : allowed)
                    if (name == candidate)
                    {
                        known = true;
                        break;
                    }

                if (! known)
                    return name;
            }

            return {};
        }

        /** A JSON number (never a bool/string/null), finite. */
        inline bool readNumber (const juce::var& value, double& out)
        {
            if (value.isBool() || ! (value.isInt() || value.isInt64() || value.isDouble()))
                return false;

            out = (double) value;
            return std::isfinite (out);
        }

        /** An integral JSON number (no `1.5`): track numbers are indices. */
        inline bool readInteger (const juce::var& value, int& out)
        {
            double number = 0.0;

            if (! readNumber (value, number) || std::floor (number) != number
                || std::abs (number) > 1.0e9)
                return false;

            out = (int) number;
            return true;
        }

        inline juce::String outsideRange (double value, double low, double high)
        {
            return juce::String (value, 4) + " is outside " + juce::String (low, 4) + " .. "
                   + juce::String (high, 4);
        }

        /** Reads an automation `points` ARRAY strictly (each point is an object with
            `time`, the value field named `valueKey` and an optional `curve`): finite
            numbers, time >= 0 and not going backwards, value inside `low .. high`,
            curve inside -1 .. +1. The value lands in `PointType::*valueMember`. Shared
            by every curve field (`automation[]`, `panAutomation[]`, `masterAutomation`,
            `pairAutomation[]`) so the rules and wording cannot drift apart. */
        template <typename PointType>
        inline bool readAutomationPoints (const juce::var& pointsVar, const juce::String& where,
                                          const char* valueKey, double low, double high,
                                          std::vector<PointType>& out,
                                          double PointType::* valueMember,
                                          juce::String& error)
        {
            const auto* points = pointsVar.getArray();

            if (points == nullptr)
                return setError (error, where, "must be an array");

            double previousTime = 0.0;

            for (int p = 0; p < points->size(); ++p)
            {
                const auto pointWhere = where + "[" + juce::String (p) + "]";
                auto* pointObject = points->getReference (p).getDynamicObject();

                if (pointObject == nullptr)
                    return setError (error, pointWhere, "must be an object");

                if (auto unknown = firstUnknownKey (*pointObject, { "time", valueKey, "curve" });
                    unknown.isNotEmpty())
                    return setError (error, pointWhere, "unknown key \"" + unknown + "\"");

                PointType point;

                if (! readNumber (pointObject->getProperty ("time"), point.timeSeconds))
                    return setError (error, pointWhere + ".time", "missing or not a number");

                double value = 0.0;

                if (! readNumber (pointObject->getProperty (valueKey), value))
                    return setError (error, pointWhere + "." + valueKey,
                                     "missing or not a number");

                point.*valueMember = value;

                if (pointObject->hasProperty ("curve")
                    && ! readNumber (pointObject->getProperty ("curve"), point.curve))
                    return setError (error, pointWhere + ".curve", "not a number");

                if (point.timeSeconds < 0.0)
                    return setError (error, pointWhere + ".time", "must be >= 0");

                if (p > 0 && point.timeSeconds < previousTime)
                    return setError (error, pointWhere + ".time", "must not go backwards");

                const auto storedValue = point.*valueMember;

                if (storedValue < low || storedValue > high)
                    return setError (error, pointWhere + "." + valueKey,
                                     outsideRange (storedValue, low, high));

                if (point.curve < minAutomationCurve || point.curve > maxAutomationCurve)
                    return setError (error, pointWhere + ".curve",
                                     outsideRange (point.curve, minAutomationCurve,
                                                   maxAutomationCurve));

                previousTime = point.timeSeconds;
                out.push_back (point);
            }

            return true;
        }

        /** Reads a `{ "points": [...] }` curve sub-object (master/pair automation):
            unknown keys refused, `points` required (an empty list is valid = clear). */
        template <typename PointType>
        inline bool parseCurveObject (const juce::var& value, const juce::String& where,
                                      const char* valueKey, double low, double high,
                                      std::optional<std::vector<PointType>>& out,
                                      double PointType::* valueMember, juce::String& error)
        {
            auto* object = value.getDynamicObject();

            if (object == nullptr)
                return setError (error, where, "must be an object");

            if (auto unknown = firstUnknownKey (*object, { "points" }); unknown.isNotEmpty())
                return setError (error, where, "unknown key \"" + unknown + "\"");

            if (! object->hasProperty ("points"))
                return setError (error, where + ".points",
                                 "missing (an empty list clears the curve)");

            std::vector<PointType> points;

            if (! readAutomationPoints (object->getProperty ("points"), where + ".points",
                                        valueKey, low, high, points, valueMember, error))
                return false;

            out = std::move (points);
            return true;
        }
    }

    /** Assigns implicit (unspecified) ordinals sequentially per scope in recipe
        order, skipping explicitly used ordinals. `specified` stays false, so the
        writer / `needsVersion2` never turn a v1 or omitted-ordinal recipe into v2
        because of an implicit >0. Idempotent. */
    inline void assignImplicitOrdinals (Recipe& recipe)
    {
        const auto assignScope = [] (const std::vector<PluginRef*>& refs)
        {
            std::set<int> used;

            for (auto* reference : refs)
                if (reference->ordinal.specified)
                    used.insert (reference->ordinal.value);

            int next = 0;

            for (auto* reference : refs)
            {
                if (reference->ordinal.specified)
                    continue;

                while (used.count (next) > 0)
                    ++next;

                reference->ordinal.value = next;
                used.insert (next);
                ++next;
            }
        };

        std::map<int, std::vector<PluginRef*>> byTrack;

        for (auto& entry : recipe.plugins)
            if (! entry.plugin.isBuiltin())
                byTrack[entry.trackIndex].push_back (&entry.plugin);

        for (auto& [track, refs] : byTrack)
        {
            juce::ignoreUnused (track);
            assignScope (refs);
        }

        std::map<juce::String, std::vector<PluginRef*>> byBus;

        for (auto& bus : recipe.buses)
            for (auto& reference : bus.plugins)
                if (! reference.isBuiltin())
                    byBus[bus.name].push_back (&reference);

        for (auto& [busName, refs] : byBus)
        {
            juce::ignoreUnused (busName);
            assignScope (refs);
        }

        std::vector<PluginRef*> masterRefs;

        for (auto& reference : recipe.masterPlugins)
            if (! reference.isBuiltin())
                masterRefs.push_back (&reference);

        assignScope (masterRefs);

        std::map<std::pair<int, juce::String>, std::vector<PluginRef*>> byClip;

        for (auto& entry : recipe.clipPlugins)
            if (! entry.plugin.isBuiltin())
                byClip[{ entry.trackIndex, entry.clipId }].push_back (&entry.plugin);

        for (auto& [clipKey, refs] : byClip)
        {
            juce::ignoreUnused (clipKey);
            assignScope (refs);
        }
    }

    /** Reads one plugin object (`vendor` + `name` [+ `optional`, `ordinal`, `state`]).
        `extraKeys` names the keys the CALLER owns on the same object (a track plugin
        also carries `trackIndex`), so they are not reported as unknown. `version` gates
        the v2-only `ordinal` / `state` fields (refused in a v1 document). */
    inline bool parsePlugin (const juce::var& value, const juce::String& where,
                             PluginRef& out, juce::String& error, int version,
                             const juce::StringArray& extraKeys = {})
    {
        auto* object = value.getDynamicObject();

        if (object == nullptr)
            return detail::setError (error, where, "must be an object");

        const auto unknown = [&] () -> juce::String
        {
            const auto& properties = object->getProperties();

            for (int i = 0; i < properties.size(); ++i)
            {
                const auto key = properties.getName (i).toString();

                if (key == "vendor" || key == "name" || key == "optional"
                    || key == "builtin" || key == "params" || key == "ordinal"
                    || key == "state" || key == "enabled" || extraKeys.contains (key))
                    continue;

                return key;
            }

            return {};
        }();

        if (unknown.isNotEmpty())
            return detail::setError (error, where, "unknown key \"" + unknown + "\"");

        const auto hasBuiltin = object->hasProperty ("builtin");
        const auto hasVendor = object->hasProperty ("vendor");
        const auto hasName = object->hasProperty ("name");
        const auto hasOrdinal = object->hasProperty ("ordinal");
        const auto hasState = object->hasProperty ("state");
        const auto hasEnabled = object->hasProperty ("enabled");

        if (hasBuiltin && (hasVendor || hasName))
            return detail::setError (error, where,
                                     "builtin cannot be combined with vendor/name");

        if (! hasBuiltin && ! (hasVendor && hasName))
        {
            if (hasOrdinal)
                return detail::setError (error, where + ".ordinal",
                                         "requires vendor and name");

            if (hasState)
                return detail::setError (error, where + ".state",
                                         "requires vendor and name");

            return detail::setError (error, where,
                                     "needs either builtin or vendor + name");
        }

        if (hasOrdinal && hasBuiltin)
            return detail::setError (error, where + ".ordinal",
                                     "only applies to an external plugin");

        if (hasState && hasBuiltin)
            return detail::setError (error, where + ".state",
                                     "only applies to an external plugin");

        if (hasOrdinal && version < 2)
            return detail::setError (error, where + ".ordinal", "requires version 2");

        if (hasState && version < 2)
            return detail::setError (error, where + ".state", "requires version 2");

        if (hasEnabled && version < 3)
            return detail::setError (error, where + ".enabled", "requires version 3");

        PluginRef reference;

        if (hasBuiltin)
        {
            if (! object->getProperty ("builtin").isString())
                return detail::setError (error, where + ".builtin", "must be a string");

            const auto typeId = object->getProperty ("builtin").toString().trim();
            const auto* type = rrs::builtin::find (typeId);

            if (type == nullptr)
                return detail::setError (error, where + ".builtin",
                                         "unknown built-in \"" + typeId + "\" (available: "
                                             + rrs::builtin::availableIds() + ")");

            reference.builtin = type->typeId;

            if (object->hasProperty ("params"))
            {
                auto* params = object->getProperty ("params").getDynamicObject();

                if (params == nullptr)
                    return detail::setError (error, where + ".params", "must be an object");

                const auto& properties = params->getProperties();

                for (int i = 0; i < properties.size(); ++i)
                {
                    const auto key = properties.getName (i).toString().trim();
                    double value = 0.0;

                    if (key.isEmpty())
                        return detail::setError (error, where + ".params",
                                                 "a parameter name cannot be empty");

                    if (! detail::readNumber (properties.getValueAt (i), value))
                        return detail::setError (error, where + ".params." + key,
                                                 "not a number");

                    reference.params.emplace_back (key, value);
                }
            }
        }
        else
        {
            const auto vendor = object->getProperty ("vendor").toString().trim();
            const auto name = object->getProperty ("name").toString().trim();

            if (vendor.isEmpty())
                return detail::setError (error, where + ".vendor", "missing or empty");

            if (name.isEmpty())
                return detail::setError (error, where + ".name", "missing or empty");

            // `.toString()` on a NUMBER would accept it; an empty check above rejects it,
            // but a number that stringifies to "1" would pass — so require a string.
            if (! object->getProperty ("vendor").isString()
                || ! object->getProperty ("name").isString())
                return detail::setError (error, where, "vendor/name must be strings");

            if (object->hasProperty ("params"))
                return detail::setError (error, where + ".params",
                                         "only a built-in effect takes params");

            reference.vendor = vendor;
            reference.name = name;

            if (hasOrdinal)
            {
                int ordinal = 0;

                if (! detail::readInteger (object->getProperty ("ordinal"), ordinal))
                    return detail::setError (error, where + ".ordinal",
                                             "must be a non-negative integer");

                if (ordinal < 0)
                    return detail::setError (error, where + ".ordinal",
                                             "must be a non-negative integer");

                reference.ordinal = ordinal;
            }

            if (hasState)
            {
                const auto stateValue = object->getProperty ("state");

                if (! stateValue.isString())
                    return detail::setError (error, where + ".state", "must be a string");

                const auto stateText = stateValue.toString();
                juce::MemoryBlock decoded;
                juce::String stateError;

                if (! decodePluginStateBase64 (stateText, decoded, stateError))
                    return detail::setError (error, where + ".state", stateError);

                reference.state = stateText;
            }
        }

        if (object->hasProperty ("optional"))
        {
            const auto flag = object->getProperty ("optional");

            if (! flag.isBool())
                return detail::setError (error, where + ".optional", "must be true or false");

            reference.optional = (bool) flag;
        }

        if (hasEnabled)
        {
            const auto flag = object->getProperty ("enabled");

            if (! flag.isBool())
                return detail::setError (error, where + ".enabled", "must be true or false");

            reference.enabled = (bool) flag;
        }

        out = std::move (reference);
        return true;
    }

    /** Serialises a recipe back to compact JSON (the base recipe fields; `scenes[]`
        is a document wrapper and is not included). Used by `captureMixStateAsRecipeJson`
        so a captured snapshot always parses through the same strict parser. */
    inline juce::String toJson (const Recipe& recipeIn)
    {
        // Normalise a COPY: implicit (unspecified) ordinals are assigned sequentially
        // per scope before serialising. A v2 document (clipPlugins always force v2)
        // writes `ordinal` for every external entry, so several hand-built implicit
        // entries must not all come out as `ordinal: 0` (the strict parser would
        // reject its own writer's duplicates). `specified` stays untouched.
        Recipe recipe = recipeIn;
        assignImplicitOrdinals (recipe);

        const auto version = effectiveVersion (recipe);

        auto pluginToVar = [version] (const PluginRef& plugin)
        {
            juce::DynamicObject::Ptr object (new juce::DynamicObject());

            if (plugin.isBuiltin())
            {
                object->setProperty ("builtin", plugin.builtin);

                if (! plugin.params.empty())
                {
                    juce::DynamicObject::Ptr params (new juce::DynamicObject());

                    for (auto& [key, value] : plugin.params)
                        params->setProperty (key, value);

                    object->setProperty ("params", juce::var (params.get()));
                }
            }
            else
            {
                object->setProperty ("vendor", plugin.vendor);
                object->setProperty ("name", plugin.name);

                if (version >= 2)
                    object->setProperty ("ordinal", plugin.ordinal.value);

                if (plugin.state.isNotEmpty())
                    object->setProperty ("state", plugin.state);
            }

            // A built-in clip entry is captured `optional: true` too (missing clip =
            // warning), so the writer must emit it for BOTH plugin kinds.
            if (plugin.optional)
                object->setProperty ("optional", true);

            // v3: enabled is emitted only when explicitly known (capture writes it only
            // for a bypassed plugin; a parsed explicit `true` round-trips).
            if (plugin.enabled.has_value())
                object->setProperty ("enabled", *plugin.enabled);

            return juce::var (object.get());
        };

        juce::DynamicObject::Ptr root (new juce::DynamicObject());
        root->setProperty ("version", version);

        if (recipe.pluginsExact)
            root->setProperty ("pluginsExact", true);

        if (recipe.masterGainDb.has_value())
            root->setProperty ("masterGainDb", *recipe.masterGainDb);

        if (! recipe.tracks.empty())
        {
            juce::Array<juce::var> tracks;

            for (auto& entry : recipe.tracks)
            {
                juce::DynamicObject::Ptr object (new juce::DynamicObject());
                object->setProperty ("index", entry.index);

                if (entry.gainDb.has_value())
                    object->setProperty ("gainDb", *entry.gainDb);

                if (entry.pan.has_value())
                    object->setProperty ("pan", *entry.pan);

                if (entry.mute.has_value())
                    object->setProperty ("mute", *entry.mute);

                if (entry.solo.has_value())
                    object->setProperty ("solo", *entry.solo);

                tracks.add (juce::var (object.get()));
            }

            root->setProperty ("tracks", juce::var (tracks));
        }

        if (! recipe.buses.empty())
        {
            juce::Array<juce::var> buses;

            for (auto& entry : recipe.buses)
            {
                juce::DynamicObject::Ptr object (new juce::DynamicObject());
                object->setProperty ("name", entry.name);

                if (entry.returnGainDb.has_value())
                    object->setProperty ("returnGainDb", *entry.returnGainDb);

                if (! entry.plugins.empty())
                {
                    juce::Array<juce::var> plugins;

                    for (auto& plugin : entry.plugins)
                        plugins.add (pluginToVar (plugin));

                    object->setProperty ("plugins", juce::var (plugins));
                }

                buses.add (juce::var (object.get()));
            }

            root->setProperty ("buses", juce::var (buses));
        }

        if (! recipe.sends.empty())
        {
            juce::Array<juce::var> sends;

            for (auto& entry : recipe.sends)
            {
                juce::DynamicObject::Ptr object (new juce::DynamicObject());
                object->setProperty ("trackIndex", entry.trackIndex);
                object->setProperty ("bus", entry.bus);

                if (entry.levelDb.has_value())
                    object->setProperty ("levelDb", *entry.levelDb);

                if (entry.enabled.has_value())
                    object->setProperty ("enabled", *entry.enabled);

                sends.add (juce::var (object.get()));
            }

            root->setProperty ("sends", juce::var (sends));
        }

        if (! recipe.plugins.empty())
        {
            juce::Array<juce::var> plugins;

            for (auto& entry : recipe.plugins)
            {
                auto pluginVar = pluginToVar (entry.plugin);
                auto* object = pluginVar.getDynamicObject();
                object->setProperty ("trackIndex", entry.trackIndex);
                plugins.add (pluginVar);
            }

            root->setProperty ("plugins", juce::var (plugins));
        }

        if (! recipe.clipPlugins.empty())
        {
            juce::Array<juce::var> clipPlugins;

            for (auto& entry : recipe.clipPlugins)
            {
                auto pluginVar = pluginToVar (entry.plugin);
                auto* object = pluginVar.getDynamicObject();
                object->setProperty ("trackIndex", entry.trackIndex);
                object->setProperty ("clipId", entry.clipId);
                clipPlugins.add (pluginVar);
            }

            root->setProperty ("clipPlugins", juce::var (clipPlugins));
        }

        if (! recipe.clipEdits.empty())
        {
            juce::Array<juce::var> clipEdits;

            for (auto& entry : recipe.clipEdits)
            {
                juce::DynamicObject::Ptr object (new juce::DynamicObject());
                object->setProperty ("trackIndex", entry.trackIndex);
                object->setProperty ("clipId", entry.clipId);

                if (entry.gainDb.has_value())
                    object->setProperty ("gainDb", *entry.gainDb);

                if (entry.pan.has_value())
                    object->setProperty ("pan", *entry.pan);

                if (entry.offsetSeconds.has_value())
                    object->setProperty ("offsetSeconds", *entry.offsetSeconds);

                if (entry.pitchSemitones.has_value())
                    object->setProperty ("pitchSemitones", *entry.pitchSemitones);

                if (entry.optional)
                    object->setProperty ("optional", true);

                clipEdits.add (juce::var (object.get()));
            }

            root->setProperty ("clipEdits", juce::var (clipEdits));
        }

        auto volumePointsToVar = [] (const std::vector<AutomationPoint>& points)
        {
            juce::Array<juce::var> array;

            for (auto& point : points)
            {
                juce::DynamicObject::Ptr pointObject (new juce::DynamicObject());
                pointObject->setProperty ("time", point.timeSeconds);
                pointObject->setProperty ("db", point.gainDb);
                pointObject->setProperty ("curve", point.curve);
                array.add (juce::var (pointObject.get()));
            }

            return juce::var (array);
        };

        auto panPointsToVar = [] (const std::vector<PanAutomationPoint>& points)
        {
            juce::Array<juce::var> array;

            for (auto& point : points)
            {
                juce::DynamicObject::Ptr pointObject (new juce::DynamicObject());
                pointObject->setProperty ("time", point.timeSeconds);
                pointObject->setProperty ("pan", point.pan);
                pointObject->setProperty ("curve", point.curve);
                array.add (juce::var (pointObject.get()));
            }

            return juce::var (array);
        };

        auto curveToVar = [] (const juce::var& points)
        {
            juce::DynamicObject::Ptr object (new juce::DynamicObject());
            object->setProperty ("points", points);
            return juce::var (object.get());
        };

        if (! recipe.automation.empty())
        {
            juce::Array<juce::var> automation;

            for (auto& entry : recipe.automation)
            {
                juce::DynamicObject::Ptr object (new juce::DynamicObject());
                object->setProperty ("trackIndex", entry.trackIndex);
                object->setProperty ("points", volumePointsToVar (entry.points));
                automation.add (juce::var (object.get()));
            }

            root->setProperty ("automation", juce::var (automation));
        }

        // v4: only non-empty curves are written; the writer emits version 4 when any
        // of these blocks is present (see effectiveVersion).
        if (! recipe.panAutomation.empty())
        {
            juce::Array<juce::var> panAutomation;

            for (auto& entry : recipe.panAutomation)
            {
                juce::DynamicObject::Ptr object (new juce::DynamicObject());
                object->setProperty ("trackIndex", entry.trackIndex);
                object->setProperty ("points", panPointsToVar (entry.points));
                panAutomation.add (juce::var (object.get()));
            }

            root->setProperty ("panAutomation", juce::var (panAutomation));
        }

        if (recipe.masterAutomation.hasAnyCurve())
        {
            juce::DynamicObject::Ptr object (new juce::DynamicObject());

            if (recipe.masterAutomation.volume.has_value())
                object->setProperty ("volume",
                                     curveToVar (volumePointsToVar (*recipe.masterAutomation.volume)));

            if (recipe.masterAutomation.pan.has_value())
                object->setProperty ("pan",
                                     curveToVar (panPointsToVar (*recipe.masterAutomation.pan)));

            root->setProperty ("masterAutomation", juce::var (object.get()));
        }

        if (! recipe.pairAutomation.empty())
        {
            juce::Array<juce::var> pairAutomation;

            for (auto& entry : recipe.pairAutomation)
            {
                juce::DynamicObject::Ptr object (new juce::DynamicObject());
                object->setProperty ("pairId", entry.pairId);

                if (entry.optional)
                    object->setProperty ("optional", true);

                if (entry.volume.has_value())
                    object->setProperty ("volume", curveToVar (volumePointsToVar (*entry.volume)));

                if (entry.pan.has_value())
                    object->setProperty ("pan", curveToVar (panPointsToVar (*entry.pan)));

                pairAutomation.add (juce::var (object.get()));
            }

            root->setProperty ("pairAutomation", juce::var (pairAutomation));
        }

        // v5: only non-empty curves are written; the writer emits version 5 when the
        // list is non-empty (see effectiveVersion). `index`/`ordinal` are emitted only
        // when non-zero (default 0); an empty `points` list is written as `[]`.
        if (! recipe.pluginAutomation.empty())
        {
            juce::Array<juce::var> pluginAutomation;

            for (auto& entry : recipe.pluginAutomation)
            {
                juce::DynamicObject::Ptr object (new juce::DynamicObject());
                object->setProperty ("scope", pluginAutomationScopeName (entry.scope));

                if (entry.scope == PluginAutomationScope::track)
                    object->setProperty ("trackIndex", entry.trackIndex);
                else if (entry.scope == PluginAutomationScope::bus)
                    object->setProperty ("bus", entry.bus);

                if (entry.isBuiltin())
                {
                    object->setProperty ("builtin", entry.builtin);

                    if (entry.index > 0)
                        object->setProperty ("index", entry.index);
                }
                else
                {
                    object->setProperty ("vendor", entry.vendor);
                    object->setProperty ("name", entry.name);

                    if (entry.ordinal > 0)
                        object->setProperty ("ordinal", entry.ordinal);
                }

                object->setProperty ("paramId", entry.paramId);

                juce::Array<juce::var> points;

                for (auto& point : entry.points)
                {
                    juce::DynamicObject::Ptr pointObject (new juce::DynamicObject());
                    pointObject->setProperty ("time", point.timeSeconds);
                    pointObject->setProperty ("value", point.value);
                    pointObject->setProperty ("curve", point.curve);
                    points.add (juce::var (pointObject.get()));
                }

                object->setProperty ("points", juce::var (points));

                if (entry.optional)
                    object->setProperty ("optional", true);

                pluginAutomation.add (juce::var (object.get()));
            }

            root->setProperty ("pluginAutomation", juce::var (pluginAutomation));
        }

        if (! recipe.masterPlugins.empty())
        {
            juce::Array<juce::var> masterPlugins;

            for (auto& reference : recipe.masterPlugins)
                masterPlugins.add (pluginToVar (reference));

            root->setProperty ("masterPlugins", juce::var (masterPlugins));
        }

        return juce::JSON::toString (juce::var (root.get()), false);
    }

    /** Strictly parses a v1..v5 recipe (internal entry point with a switch for nested
        `scenes` inside a scene body). */
    inline bool parseImpl (const juce::String& json, int numAudioTracks, Recipe& out,
                           juce::String& error,
                           const std::vector<SceneRegion>& regions, bool allowScenes)
    {
        out = Recipe {};
        error.clear();

        const auto parsed = juce::JSON::parse (json);
        auto* root = parsed.getDynamicObject();

        if (root == nullptr)
            return detail::setError (error, {}, "the recipe must be a JSON object");

        const auto unknown = allowScenes
            ? detail::firstUnknownKey (*root,
                                       { "version", "masterGainDb", "tracks", "buses",
                                         "sends", "plugins", "clipPlugins", "clipEdits",
                                         "automation", "panAutomation", "masterAutomation",
                                         "pairAutomation", "pluginAutomation", "masterPlugins",
                                         "pluginsExact", "scenes" })
            : detail::firstUnknownKey (*root,
                                       { "version", "masterGainDb", "tracks", "buses",
                                         "sends", "plugins", "clipPlugins", "clipEdits",
                                         "automation", "panAutomation", "masterAutomation",
                                         "pairAutomation", "pluginAutomation", "masterPlugins",
                                         "pluginsExact" });

        if (unknown.isNotEmpty())
            return detail::setError (error, {}, "unknown key \"" + unknown + "\"");

        int version = 0;

        if (! root->hasProperty ("version"))
            return detail::setError (error, "version", "missing (expected 1 .. 5)");

        if (! detail::readInteger (root->getProperty ("version"), version))
            return detail::setError (error, "version", "not an integer");

        if (version < minSchemaVersion || version > schemaVersion)
            return detail::setError (error, "version",
                                     juce::String (version) + " is unsupported (expected "
                                         + juce::String (minSchemaVersion) + " .. "
                                         + juce::String (schemaVersion) + ")");

        out.version = version;

        if (root->hasProperty ("clipPlugins") && version < 2)
            return detail::setError (error, "clipPlugins", "requires version 2");

        if (root->hasProperty ("clipEdits") && version < 3)
            return detail::setError (error, "clipEdits", "requires version 3");

        if (root->hasProperty ("pluginsExact") && version < 3)
            return detail::setError (error, "pluginsExact", "requires version 3");

        if (root->hasProperty ("panAutomation") && version < 4)
            return detail::setError (error, "panAutomation", "requires version 4");

        if (root->hasProperty ("masterAutomation") && version < 4)
            return detail::setError (error, "masterAutomation", "requires version 4");

        if (root->hasProperty ("pairAutomation") && version < 4)
            return detail::setError (error, "pairAutomation", "requires version 4");

        if (root->hasProperty ("pluginAutomation") && version < 5)
            return detail::setError (error, "pluginAutomation", "requires version 5");

        if (root->hasProperty ("pluginsExact"))
        {
            const auto flag = root->getProperty ("pluginsExact");

            if (! flag.isBool())
                return detail::setError (error, "pluginsExact", "must be true or false");

            out.pluginsExact = (bool) flag;
        }

        auto parseOptionalGain = [&error] (const juce::DynamicObject& object,
                                           const char* key, const juce::String& where,
                                           std::optional<double>& target, double low,
                                           double high)
        {
            if (! object.hasProperty (key))
                return true;

            double value = 0.0;

            if (! detail::readNumber (object.getProperty (key), value))
                return detail::setError (error, where + "." + key, "not a number");

            if (value < low || value > high)
                return detail::setError (error, where + "." + key,
                                         detail::outsideRange (value, low, high));

            target = value;
            return true;
        };

        auto parseOptionalBool = [&error] (const juce::DynamicObject& object, const char* key,
                                          const juce::String& where,
                                          std::optional<bool>& target)
        {
            if (! object.hasProperty (key))
                return true;

            const auto value = object.getProperty (key);

            if (! value.isBool())
                return detail::setError (error, where + "." + key, "must be true or false");

            target = (bool) value;
            return true;
        };

        auto checkTrackNumber = [&error, numAudioTracks] (int index, const juce::String& where)
        {
            if (index < 1 || index > numAudioTracks)
                return detail::setError (error, where,
                                         juce::String (index) + " is outside 1 .. "
                                             + juce::String (numAudioTracks)
                                             + " (track numbers are 1-based)");
            return true;
        };

        if (! parseOptionalGain (*root, "masterGainDb", {}, out.masterGainDb,
                                 minGainDb, maxGainDb))
            return false;

        // --- tracks ---------------------------------------------------------------
        if (root->hasProperty ("tracks"))
        {
            const auto tracks = root->getProperty ("tracks");

            if (const auto* array = tracks.getArray())
            {
                for (int i = 0; i < array->size(); ++i)
                {
                    const auto where = detail::at ("tracks", i);
                    auto* object = array->getReference (i).getDynamicObject();

                    if (object == nullptr)
                        return detail::setError (error, where, "must be an object");

                    if (auto unknown = detail::firstUnknownKey (*object,
                                                                { "index", "gainDb", "pan",
                                                                  "mute", "solo" });
                        unknown.isNotEmpty())
                        return detail::setError (error, where,
                                                 "unknown key \"" + unknown + "\"");

                    TrackEntry entry;

                    if (! detail::readInteger (object->getProperty ("index"), entry.index))
                        return detail::setError (error, where + ".index",
                                                 "missing or not an integer");

                    if (! checkTrackNumber (entry.index, where + ".index"))
                        return false;

                    if (! parseOptionalGain (*object, "gainDb", where, entry.gainDb,
                                             minGainDb, maxGainDb)
                        || ! parseOptionalGain (*object, "pan", where, entry.pan,
                                                minPan, maxPan)
                        || ! parseOptionalBool (*object, "mute", where, entry.mute)
                        || ! parseOptionalBool (*object, "solo", where, entry.solo))
                        return false;

                    out.tracks.push_back (std::move (entry));
                }
            }
            else
            {
                return detail::setError (error, "tracks", "must be an array");
            }
        }

        // Duplicate EXTERNAL entries in the same (scope, ordinal) slot are a
        // validation error regardless of vendor/name (one chain position, one entry).
        std::set<juce::String> seenExternal;

        // --- buses ----------------------------------------------------------------
        if (root->hasProperty ("buses"))
        {
            const auto buses = root->getProperty ("buses");

            if (const auto* array = buses.getArray())
            {
                for (int i = 0; i < array->size(); ++i)
                {
                    const auto where = detail::at ("buses", i);
                    auto* object = array->getReference (i).getDynamicObject();

                    if (object == nullptr)
                        return detail::setError (error, where, "must be an object");

                    if (auto unknown = detail::firstUnknownKey (*object,
                                                                { "name", "returnGainDb",
                                                                  "plugins" });
                        unknown.isNotEmpty())
                        return detail::setError (error, where,
                                                 "unknown key \"" + unknown + "\"");

                    BusEntry entry;
                    entry.name = object->getProperty ("name").toString().trim();

                    if (entry.name.isEmpty())
                        return detail::setError (error, where + ".name", "missing or empty");

                    if (! parseOptionalGain (*object, "returnGainDb", where, entry.returnGainDb,
                                             minGainDb, maxGainDb))
                        return false;

                    if (object->hasProperty ("plugins"))
                    {
                        if (const auto* plugins = object->getProperty ("plugins").getArray())
                        {
                            for (int p = 0; p < plugins->size(); ++p)
                            {
                                PluginRef reference;

                                if (! parsePlugin (plugins->getReference (p),
                                                   where + ".plugins[" + juce::String (p) + "]",
                                                   reference, error, version))
                                    return false;

                                if (! reference.isBuiltin())
                                {
                                    const auto key = externalDuplicateKey ("bus:" + entry.name,
                                                                           reference);

                                    if (! seenExternal.insert (key).second)
                                        return detail::setError (
                                            error, where + ".plugins[" + juce::String (p) + "]",
                                            "duplicate external plugin on the bus \""
                                                + entry.name + "\" (same identity or "
                                                  "explicit ordinal)");
                                }

                                entry.plugins.push_back (std::move (reference));
                            }
                        }
                        else
                        {
                            return detail::setError (error, where + ".plugins", "must be an array");
                        }
                    }

                    out.buses.push_back (std::move (entry));
                }
            }
            else
            {
                return detail::setError (error, "buses", "must be an array");
            }
        }

        // --- sends ----------------------------------------------------------------
        if (root->hasProperty ("sends"))
        {
            const auto sends = root->getProperty ("sends");

            if (const auto* array = sends.getArray())
            {
                for (int i = 0; i < array->size(); ++i)
                {
                    const auto where = detail::at ("sends", i);
                    auto* object = array->getReference (i).getDynamicObject();

                    if (object == nullptr)
                        return detail::setError (error, where, "must be an object");

                    if (auto unknown = detail::firstUnknownKey (*object,
                                                                { "trackIndex", "bus",
                                                                  "levelDb", "enabled" });
                        unknown.isNotEmpty())
                        return detail::setError (error, where,
                                                 "unknown key \"" + unknown + "\"");

                    SendEntry entry;

                    if (! detail::readInteger (object->getProperty ("trackIndex"),
                                               entry.trackIndex))
                        return detail::setError (error, where + ".trackIndex",
                                                 "missing or not an integer");

                    if (! checkTrackNumber (entry.trackIndex, where + ".trackIndex"))
                        return false;

                    entry.bus = object->getProperty ("bus").toString().trim();

                    if (entry.bus.isEmpty())
                        return detail::setError (error, where + ".bus", "missing or empty");

                    if (! parseOptionalGain (*object, "levelDb", where, entry.levelDb,
                                             minSendLevelDb, maxSendLevelDb)
                        || ! parseOptionalBool (*object, "enabled", where, entry.enabled))
                        return false;

                    out.sends.push_back (std::move (entry));
                }
            }
            else
            {
                return detail::setError (error, "sends", "must be an array");
            }
        }

        // --- plugins --------------------------------------------------------------
        if (root->hasProperty ("plugins"))
        {
            const auto plugins = root->getProperty ("plugins");

            if (const auto* array = plugins.getArray())
            {
                for (int i = 0; i < array->size(); ++i)
                {
                    const auto where = detail::at ("plugins", i);
                    auto* object = array->getReference (i).getDynamicObject();

                    if (object == nullptr)
                        return detail::setError (error, where, "must be an object");

                    if (auto unknown = detail::firstUnknownKey (*object,
                                                                { "trackIndex", "vendor",
                                                                  "name", "optional", "builtin",
                                                                  "params", "ordinal",
                                                                  "state", "enabled" });
                        unknown.isNotEmpty())
                        return detail::setError (error, where,
                                                 "unknown key \"" + unknown + "\"");

                    TrackPluginEntry entry;

                    if (! detail::readInteger (object->getProperty ("trackIndex"),
                                               entry.trackIndex))
                        return detail::setError (error, where + ".trackIndex",
                                                 "missing or not an integer");

                    if (! checkTrackNumber (entry.trackIndex, where + ".trackIndex"))
                        return false;

                    if (! parsePlugin (array->getReference (i), where, entry.plugin, error,
                                       version, { "trackIndex" }))
                        return false;

                    if (! entry.plugin.isBuiltin())
                    {
                        const auto key = externalDuplicateKey ("track:"
                                                                   + juce::String (entry.trackIndex),
                                                               entry.plugin);

                        if (! seenExternal.insert (key).second)
                            return detail::setError (
                                error, where,
                                "duplicate external plugin on track "
                                    + juce::String (entry.trackIndex)
                                    + " (same identity or explicit ordinal)");
                    }

                    out.plugins.push_back (std::move (entry));
                }
            }
            else
            {
                return detail::setError (error, "plugins", "must be an array");
            }
        }

        // --- clipPlugins (v2 only: plugins on AUDIO clips, addressed by clipId) ----
        if (root->hasProperty ("clipPlugins"))
        {
            const auto clipPlugins = root->getProperty ("clipPlugins");

            if (const auto* array = clipPlugins.getArray())
            {
                for (int i = 0; i < array->size(); ++i)
                {
                    const auto where = detail::at ("clipPlugins", i);
                    auto* object = array->getReference (i).getDynamicObject();

                    if (object == nullptr)
                        return detail::setError (error, where, "must be an object");

                    ClipPluginEntry entry;

                    if (! detail::readInteger (object->getProperty ("trackIndex"),
                                               entry.trackIndex))
                        return detail::setError (error, where + ".trackIndex",
                                                 "missing or not an integer");

                    if (! checkTrackNumber (entry.trackIndex, where + ".trackIndex"))
                        return false;

                    if (! object->hasProperty ("clipId"))
                        return detail::setError (error, where + ".clipId",
                                                 "missing (expected a clip id string)");

                    if (! object->getProperty ("clipId").isString())
                        return detail::setError (error, where + ".clipId",
                                                 "must be a string");

                    entry.clipId = object->getProperty ("clipId").toString().trim();

                    if (entry.clipId.isEmpty())
                        return detail::setError (error, where + ".clipId", "missing or empty");

                    if (! parsePlugin (array->getReference (i), where, entry.plugin, error,
                                       version, { "trackIndex", "clipId" }))
                        return false;

                    if (! entry.plugin.isBuiltin())
                    {
                        const auto key = externalDuplicateKey (
                            "clip:" + juce::String (entry.trackIndex) + ":" + entry.clipId,
                            entry.plugin);

                        if (! seenExternal.insert (key).second)
                            return detail::setError (
                                error, where,
                                "duplicate external plugin on clip \"" + entry.clipId
                                    + "\" (same identity or explicit ordinal)");
                    }

                    out.clipPlugins.push_back (std::move (entry));
                }
            }
            else
            {
                return detail::setError (error, "clipPlugins", "must be an array");
            }
        }

        // --- clipEdits (v3 only: per-clip gain/pan/offset/pitch edits) -------------
        if (root->hasProperty ("clipEdits"))
        {
            const auto clipEdits = root->getProperty ("clipEdits");

            if (const auto* array = clipEdits.getArray())
            {
                std::set<juce::String> seenClips;

                for (int i = 0; i < array->size(); ++i)
                {
                    const auto where = detail::at ("clipEdits", i);
                    auto* object = array->getReference (i).getDynamicObject();

                    if (object == nullptr)
                        return detail::setError (error, where, "must be an object");

                    if (auto unknown = detail::firstUnknownKey (*object,
                                                                { "trackIndex", "clipId",
                                                                  "gainDb", "pan",
                                                                  "offsetSeconds",
                                                                  "pitchSemitones",
                                                                  "optional" });
                        unknown.isNotEmpty())
                        return detail::setError (error, where,
                                                 "unknown key \"" + unknown + "\"");

                    ClipEditEntry entry;

                    if (! detail::readInteger (object->getProperty ("trackIndex"),
                                               entry.trackIndex))
                        return detail::setError (error, where + ".trackIndex",
                                                 "missing or not an integer");

                    if (! checkTrackNumber (entry.trackIndex, where + ".trackIndex"))
                        return false;

                    if (! object->hasProperty ("clipId"))
                        return detail::setError (error, where + ".clipId",
                                                 "missing (expected a clip id string)");

                    if (! object->getProperty ("clipId").isString())
                        return detail::setError (error, where + ".clipId",
                                                 "must be a string");

                    entry.clipId = object->getProperty ("clipId").toString().trim();

                    if (entry.clipId.isEmpty())
                        return detail::setError (error, where + ".clipId",
                                                 "missing or empty");

                    const auto clipKey = juce::String (entry.trackIndex) + "\x1f"
                                         + entry.clipId;

                    if (! seenClips.insert (clipKey).second)
                        return detail::setError (error, where,
                                                 "duplicate clip edit on track "
                                                     + juce::String (entry.trackIndex)
                                                     + " clip \"" + entry.clipId + "\"");

                    if (! parseOptionalGain (*object, "gainDb", where, entry.gainDb,
                                             minGainDb, maxGainDb)
                        || ! parseOptionalGain (*object, "pan", where, entry.pan,
                                                minPan, maxPan)
                        || ! parseOptionalGain (*object, "pitchSemitones", where,
                                                entry.pitchSemitones,
                                                minPitchSemitones, maxPitchSemitones))
                        return false;

                    if (object->hasProperty ("offsetSeconds"))
                    {
                        double offset = 0.0;

                        if (! detail::readNumber (object->getProperty ("offsetSeconds"),
                                                  offset))
                            return detail::setError (error, where + ".offsetSeconds",
                                                     "not a number");

                        if (offset < 0.0)
                            return detail::setError (error, where + ".offsetSeconds",
                                                     "must be >= 0");

                        entry.offsetSeconds = offset;
                    }

                    if (object->hasProperty ("optional"))
                    {
                        const auto flag = object->getProperty ("optional");

                        if (! flag.isBool())
                            return detail::setError (error, where + ".optional",
                                                     "must be true or false");

                        entry.optional = (bool) flag;
                    }

                    out.clipEdits.push_back (std::move (entry));
                }
            }
            else
            {
                return detail::setError (error, "clipEdits", "must be an array");
            }
        }

        // --- automation (track volume curves; v1+) ---------------------------------
        if (root->hasProperty ("automation"))
        {
            const auto automation = root->getProperty ("automation");

            if (const auto* array = automation.getArray())
            {
                std::set<int> seenTracks;

                for (int i = 0; i < array->size(); ++i)
                {
                    const auto where = detail::at ("automation", i);
                    auto* object = array->getReference (i).getDynamicObject();

                    if (object == nullptr)
                        return detail::setError (error, where, "must be an object");

                    if (auto unknown = detail::firstUnknownKey (*object, { "trackIndex",
                                                                          "points" });
                        unknown.isNotEmpty())
                        return detail::setError (error, where,
                                                 "unknown key \"" + unknown + "\"");

                    AutomationEntry entry;

                    if (! detail::readInteger (object->getProperty ("trackIndex"),
                                               entry.trackIndex))
                        return detail::setError (error, where + ".trackIndex",
                                                 "missing or not an integer");

                    if (! checkTrackNumber (entry.trackIndex, where + ".trackIndex"))
                        return false;

                    // One entry per track: duplicates are refused (last-wins would
                    // silently drop a curve).
                    if (! seenTracks.insert (entry.trackIndex).second)
                        return detail::setError (error, where + ".trackIndex",
                                                 "duplicate automation entry for track "
                                                     + juce::String (entry.trackIndex));

                    if (! object->hasProperty ("points"))
                        return detail::setError (error, where + ".points",
                                                 "missing (an empty list clears the curve)");

                    // An EMPTY `points` list is valid and means "clear this track's
                    // volume automation" (a scene for a song without a curve must be
                    // able to remove one left by another song).
                    if (! detail::readAutomationPoints (object->getProperty ("points"),
                                                        where + ".points", "db",
                                                        minAutomationDb, maxAutomationDb,
                                                        entry.points,
                                                        &AutomationPoint::gainDb, error))
                        return false;

                    out.automation.push_back (std::move (entry));
                }
            }
            else
            {
                return detail::setError (error, "automation", "must be an array");
            }
        }

        // --- panAutomation (v4: track pan curves) ----------------------------------
        if (root->hasProperty ("panAutomation"))
        {
            const auto panAutomation = root->getProperty ("panAutomation");

            if (const auto* array = panAutomation.getArray())
            {
                std::set<int> seenTracks;

                for (int i = 0; i < array->size(); ++i)
                {
                    const auto where = detail::at ("panAutomation", i);
                    auto* object = array->getReference (i).getDynamicObject();

                    if (object == nullptr)
                        return detail::setError (error, where, "must be an object");

                    if (auto unknown = detail::firstUnknownKey (*object, { "trackIndex",
                                                                          "points" });
                        unknown.isNotEmpty())
                        return detail::setError (error, where,
                                                 "unknown key \"" + unknown + "\"");

                    PanAutomationEntry entry;

                    if (! detail::readInteger (object->getProperty ("trackIndex"),
                                               entry.trackIndex))
                        return detail::setError (error, where + ".trackIndex",
                                                 "missing or not an integer");

                    if (! checkTrackNumber (entry.trackIndex, where + ".trackIndex"))
                        return false;

                    if (! seenTracks.insert (entry.trackIndex).second)
                        return detail::setError (error, where + ".trackIndex",
                                                 "duplicate panAutomation entry for track "
                                                     + juce::String (entry.trackIndex));

                    if (! object->hasProperty ("points"))
                        return detail::setError (error, where + ".points",
                                                 "missing (an empty list clears the curve)");

                    // An EMPTY list clears the track's pan automation.
                    if (! detail::readAutomationPoints (object->getProperty ("points"),
                                                        where + ".points", "pan", minPan,
                                                        maxPan, entry.points,
                                                        &PanAutomationPoint::pan, error))
                        return false;

                    out.panAutomation.push_back (std::move (entry));
                }
            }
            else
            {
                return detail::setError (error, "panAutomation", "must be an array");
            }
        }

        // --- masterAutomation (v4: master volume / pan curves) ---------------------
        if (root->hasProperty ("masterAutomation"))
        {
            const auto masterAutomation = root->getProperty ("masterAutomation");
            auto* object = masterAutomation.getDynamicObject();

            if (object == nullptr)
                return detail::setError (error, "masterAutomation", "must be an object");

            if (auto unknown = detail::firstUnknownKey (*object, { "volume", "pan" });
                unknown.isNotEmpty())
                return detail::setError (error, "masterAutomation",
                                         "unknown key \"" + unknown + "\"");

            if (! object->hasProperty ("volume") && ! object->hasProperty ("pan"))
                return detail::setError (error, "masterAutomation",
                                         "needs at least one of \"volume\" or \"pan\"");

            if (object->hasProperty ("volume")
                && ! detail::parseCurveObject (object->getProperty ("volume"),
                                               "masterAutomation.volume", "db",
                                               minAutomationDb, maxAutomationDb,
                                               out.masterAutomation.volume,
                                               &AutomationPoint::gainDb, error))
                return false;

            if (object->hasProperty ("pan")
                && ! detail::parseCurveObject (object->getProperty ("pan"),
                                               "masterAutomation.pan", "pan", minPan, maxPan,
                                               out.masterAutomation.pan,
                                               &PanAutomationPoint::pan, error))
                return false;
        }

        // --- pairAutomation (v4: linked-pair curves by LinkedTrackGroup::id) --------
        if (root->hasProperty ("pairAutomation"))
        {
            const auto pairAutomation = root->getProperty ("pairAutomation");

            if (const auto* array = pairAutomation.getArray())
            {
                std::set<juce::String> seenPairs;

                for (int i = 0; i < array->size(); ++i)
                {
                    const auto where = detail::at ("pairAutomation", i);
                    auto* object = array->getReference (i).getDynamicObject();

                    if (object == nullptr)
                        return detail::setError (error, where, "must be an object");

                    if (auto unknown = detail::firstUnknownKey (*object,
                                                                { "pairId", "optional",
                                                                  "volume", "pan" });
                        unknown.isNotEmpty())
                        return detail::setError (error, where,
                                                 "unknown key \"" + unknown + "\"");

                    PairAutomationEntry entry;

                    if (! object->hasProperty ("pairId"))
                        return detail::setError (error, where + ".pairId",
                                                 "missing (expected a pair id string)");

                    if (! object->getProperty ("pairId").isString())
                        return detail::setError (error, where + ".pairId",
                                                 "must be a string");

                    entry.pairId = object->getProperty ("pairId").toString().trim();

                    if (entry.pairId.isEmpty())
                        return detail::setError (error, where + ".pairId",
                                                 "missing or empty");

                    if (! seenPairs.insert (entry.pairId).second)
                        return detail::setError (error, where + ".pairId",
                                                 "duplicate pairAutomation entry for pair \""
                                                     + entry.pairId + "\"");

                    if (object->hasProperty ("optional"))
                    {
                        const auto flag = object->getProperty ("optional");

                        if (! flag.isBool())
                            return detail::setError (error, where + ".optional",
                                                     "must be true or false");

                        entry.optional = (bool) flag;
                    }

                    if (! object->hasProperty ("volume") && ! object->hasProperty ("pan"))
                        return detail::setError (error, where,
                                                 "needs at least one of \"volume\" or \"pan\"");

                    if (object->hasProperty ("volume")
                        && ! detail::parseCurveObject (object->getProperty ("volume"),
                                                       where + ".volume", "db",
                                                       minAutomationDb, maxAutomationDb,
                                                       entry.volume,
                                                       &AutomationPoint::gainDb, error))
                        return false;

                    if (object->hasProperty ("pan")
                        && ! detail::parseCurveObject (object->getProperty ("pan"),
                                                       where + ".pan", "pan", minPan, maxPan,
                                                       entry.pan,
                                                       &PanAutomationPoint::pan, error))
                        return false;

                    out.pairAutomation.push_back (std::move (entry));
                }
            }
            else
            {
                return detail::setError (error, "pairAutomation", "must be an array");
            }
        }

        // --- pluginAutomation (v5: plugin parameter curves) -------------------------
        if (root->hasProperty ("pluginAutomation"))
        {
            const auto pluginAutomation = root->getProperty ("pluginAutomation");

            if (const auto* array = pluginAutomation.getArray())
            {
                if (array->size() > maxPluginAutomationEntries)
                    return detail::setError (
                        error, "pluginAutomation",
                        "too many entries: " + juce::String (array->size()) + " (at most "
                            + juce::String (maxPluginAutomationEntries) + ")");

                std::set<juce::String> seenEntries;

                for (int i = 0; i < array->size(); ++i)
                {
                    const auto where = detail::at ("pluginAutomation", i);
                    auto* object = array->getReference (i).getDynamicObject();

                    if (object == nullptr)
                        return detail::setError (error, where, "must be an object");

                    if (auto unknown = detail::firstUnknownKey (
                            *object,
                            { "scope", "trackIndex", "bus", "builtin", "index", "vendor",
                              "name", "ordinal", "paramId", "points", "optional" });
                        unknown.isNotEmpty())
                        return detail::setError (error, where,
                                                 "unknown key \"" + unknown + "\"");

                    if (! object->hasProperty ("scope"))
                        return detail::setError (
                            error, where + ".scope",
                            "missing (expected \"track\", \"bus\" or \"master\")");

                    if (! object->getProperty ("scope").isString())
                        return detail::setError (
                            error, where + ".scope",
                            "must be \"track\", \"bus\" or \"master\"");

                    // m3 review: strict scope token — no trim (`" track "` is refused).
                    const auto scopeText = object->getProperty ("scope").toString();
                    PluginAutomationEntry entry;

                    if (scopeText == "track")
                        entry.scope = PluginAutomationScope::track;
                    else if (scopeText == "bus")
                        entry.scope = PluginAutomationScope::bus;
                    else if (scopeText == "master")
                        entry.scope = PluginAutomationScope::master;
                    else
                        return detail::setError (
                            error, where + ".scope",
                            "unknown scope \"" + scopeText
                                + "\" (expected \"track\", \"bus\" or \"master\")");

                    const bool hasTrackIndex = object->hasProperty ("trackIndex");
                    const bool hasBus = object->hasProperty ("bus");

                    if (entry.scope == PluginAutomationScope::track)
                    {
                        if (! hasTrackIndex)
                            return detail::setError (
                                error, where + ".trackIndex",
                                "missing (scope \"track\" needs a 1-based trackIndex)");

                        if (! detail::readInteger (object->getProperty ("trackIndex"),
                                                   entry.trackIndex))
                            return detail::setError (error, where + ".trackIndex",
                                                     "missing or not an integer");

                        if (! checkTrackNumber (entry.trackIndex, where + ".trackIndex"))
                            return false;

                        if (hasBus)
                            return detail::setError (error, where + ".bus",
                                                     "only applies to scope \"bus\"");
                    }
                    else if (entry.scope == PluginAutomationScope::bus)
                    {
                        if (hasTrackIndex)
                            return detail::setError (error, where + ".trackIndex",
                                                     "only applies to scope \"track\"");

                        if (! hasBus)
                            return detail::setError (
                                error, where + ".bus",
                                "missing (scope \"bus\" needs a bus name)");

                        if (! object->getProperty ("bus").isString())
                            return detail::setError (error, where + ".bus",
                                                     "must be a string");

                        entry.bus = object->getProperty ("bus").toString().trim();

                        if (entry.bus.isEmpty())
                            return detail::setError (error, where + ".bus",
                                                     "missing or empty");
                    }
                    else
                    {
                        if (hasTrackIndex)
                            return detail::setError (error, where + ".trackIndex",
                                                     "only applies to scope \"track\"");

                        if (hasBus)
                            return detail::setError (error, where + ".bus",
                                                     "only applies to scope \"bus\"");
                    }

                    const bool hasBuiltin = object->hasProperty ("builtin");
                    const bool hasIndex = object->hasProperty ("index");
                    const bool hasVendor = object->hasProperty ("vendor");
                    const bool hasName = object->hasProperty ("name");
                    const bool hasOrdinal = object->hasProperty ("ordinal");

                    if (hasBuiltin && (hasVendor || hasName))
                        return detail::setError (error, where,
                                                 "builtin cannot be combined with vendor/name");

                    if (hasBuiltin)
                    {
                        if (hasOrdinal)
                            return detail::setError (error, where + ".ordinal",
                                                     "only applies to an external plugin");

                        if (! object->getProperty ("builtin").isString())
                            return detail::setError (error, where + ".builtin",
                                                     "must be a string");

                        const auto typeId = object->getProperty ("builtin").toString().trim();

                        if (typeId.isEmpty())
                            return detail::setError (error, where + ".builtin",
                                                     "missing or empty");

                        if (rrs::builtin::find (typeId) == nullptr)
                            return detail::setError (
                                error, where + ".builtin",
                                "unknown built-in \"" + typeId + "\" (available: "
                                    + rrs::builtin::availableIds() + ")");

                        entry.builtin = typeId;

                        if (hasIndex)
                        {
                            int index = 0;

                            if (! detail::readInteger (object->getProperty ("index"), index)
                                || index < 0)
                                return detail::setError (error, where + ".index",
                                                         "must be a non-negative integer");

                            entry.index = index;
                        }
                    }
                    else if (hasVendor || hasName)
                    {
                        if (hasIndex)
                            return detail::setError (error, where + ".index",
                                                     "only applies to a built-in effect");

                        if (! hasVendor)
                            return detail::setError (error, where + ".vendor",
                                                     "requires vendor and name");

                        if (! hasName)
                            return detail::setError (error, where + ".name",
                                                     "requires vendor and name");

                        if (! object->getProperty ("vendor").isString())
                            return detail::setError (error, where + ".vendor",
                                                     "must be a string");

                        if (! object->getProperty ("name").isString())
                            return detail::setError (error, where + ".name",
                                                     "must be a string");

                        entry.vendor = object->getProperty ("vendor").toString().trim();
                        entry.name = object->getProperty ("name").toString().trim();

                        if (entry.vendor.isEmpty())
                            return detail::setError (error, where + ".vendor",
                                                     "missing or empty");

                        if (entry.name.isEmpty())
                            return detail::setError (error, where + ".name",
                                                     "missing or empty");

                        if (hasOrdinal)
                        {
                            int ordinal = 0;

                            if (! detail::readInteger (object->getProperty ("ordinal"),
                                                       ordinal)
                                || ordinal < 0)
                                return detail::setError (
                                    error, where + ".ordinal",
                                    "must be a non-negative integer");

                            entry.ordinal = ordinal;
                        }
                    }
                    else if (hasIndex)
                    {
                        return detail::setError (error, where + ".index",
                                                 "requires builtin");
                    }
                    else if (hasOrdinal)
                    {
                        return detail::setError (error, where + ".ordinal",
                                                 "requires vendor and name");
                    }
                    else
                    {
                        return detail::setError (error, where,
                                                 "needs either builtin or vendor + name");
                    }

                    if (! object->hasProperty ("paramId"))
                        return detail::setError (error, where + ".paramId",
                                                 "missing or not a string");

                    if (! object->getProperty ("paramId").isString())
                        return detail::setError (error, where + ".paramId",
                                                 "must be a string");

                    entry.paramId = object->getProperty ("paramId").toString().trim();

                    if (entry.paramId.isEmpty())
                        return detail::setError (error, where + ".paramId",
                                                 "missing or empty");

                    if (! object->hasProperty ("points"))
                        return detail::setError (error, where + ".points",
                                                 "missing (an empty list clears the curve)");

                    {
                        const auto pointsVar = object->getProperty ("points");

                        if (const auto* pointArray = pointsVar.getArray();
                            pointArray != nullptr
                            && pointArray->size() > maxPluginAutomationPoints)
                            return detail::setError (
                                error, where + ".points",
                                "too many points: " + juce::String (pointArray->size())
                                    + " (at most "
                                    + juce::String (maxPluginAutomationPoints)
                                    + " per plugin parameter curve)");
                    }

                    if (! detail::readAutomationPoints (
                            object->getProperty ("points"), where + ".points", "value", 0.0,
                            1.0, entry.points, &PluginAutomationPoint::value, error))
                        return false;

                    if (object->hasProperty ("optional"))
                    {
                        const auto flag = object->getProperty ("optional");

                        if (! flag.isBool())
                            return detail::setError (error, where + ".optional",
                                                     "must be true or false");

                        entry.optional = (bool) flag;
                    }

                    // One entry per (scope, target, plugin identity, paramId): a
                    // duplicate would silently drop the other curve.
                    juce::String scopeKey;

                    if (entry.scope == PluginAutomationScope::track)
                        scopeKey = "track\x1f" + juce::String (entry.trackIndex);
                    else if (entry.scope == PluginAutomationScope::bus)
                        scopeKey = "bus\x1f" + entry.bus;
                    else
                        scopeKey = "master";

                    const auto pluginKey = entry.isBuiltin()
                                               ? "builtin\x1f" + entry.builtin + "\x1f"
                                                     + juce::String (entry.index)
                                               : "external\x1f" + entry.vendor + "\x1f"
                                                     + entry.name + "\x1f"
                                                     + juce::String (entry.ordinal);

                    if (! seenEntries.insert (scopeKey + "\x1f" + pluginKey + "\x1f"
                                              + entry.paramId)
                               .second)
                        return detail::setError (
                            error, where,
                            "duplicate pluginAutomation entry for the same scope, plugin "
                            "and paramId");

                    out.pluginAutomation.push_back (std::move (entry));
                }
            }
            else
            {
                return detail::setError (error, "pluginAutomation", "must be an array");
            }
        }

        // --- masterPlugins (master bus: built-ins in v1, built-ins + external v2) ---
        if (root->hasProperty ("masterPlugins"))
        {
            const auto masterPlugins = root->getProperty ("masterPlugins");

            if (const auto* array = masterPlugins.getArray())
            {
                for (int i = 0; i < array->size(); ++i)
                {
                    const auto where = detail::at ("masterPlugins", i);
                    auto* object = array->getReference (i).getDynamicObject();

                    if (object == nullptr)
                        return detail::setError (error, where, "must be an object");

                    if (version == 1)
                    {
                        // v1: built-in master effects only (unchanged strictness).
                        if (auto unknown = detail::firstUnknownKey (*object, { "builtin",
                                                                              "params" });
                            unknown.isNotEmpty())
                            return detail::setError (error, where,
                                                     "unknown key \"" + unknown + "\""
                                                     " (master entries take builtin + params only)");

                        if (! object->hasProperty ("builtin")
                            || ! object->getProperty ("builtin").isString())
                            return detail::setError (error, where + ".builtin",
                                                     "missing or not a string");

                        const auto typeId = object->getProperty ("builtin").toString().trim();
                        const auto* type = rrs::builtin::find (typeId);

                        if (type == nullptr)
                            return detail::setError (error, where + ".builtin",
                                                     "unknown built-in \"" + typeId
                                                         + "\" (available: "
                                                         + rrs::builtin::availableIds() + ")");

                        PluginRef reference;
                        reference.builtin = type->typeId;

                        if (object->hasProperty ("params"))
                        {
                            auto* params = object->getProperty ("params").getDynamicObject();

                            if (params == nullptr)
                                return detail::setError (error, where + ".params",
                                                         "must be an object");

                            const auto& properties = params->getProperties();

                            for (int p = 0; p < properties.size(); ++p)
                            {
                                const auto key = properties.getName (p).toString().trim();
                                double value = 0.0;

                                if (key.isEmpty())
                                    return detail::setError (error, where + ".params",
                                                             "a parameter name cannot be empty");

                                if (! detail::readNumber (properties.getValueAt (p), value))
                                    return detail::setError (error, where + ".params." + key,
                                                             "not a number");

                                reference.params.emplace_back (key, value);
                            }
                        }

                        out.masterPlugins.push_back (std::move (reference));
                        continue;
                    }

                    PluginRef reference;

                    if (! parsePlugin (array->getReference (i), where, reference, error,
                                       version))
                        return false;

                    if (! reference.isBuiltin())
                    {
                        const auto key = externalDuplicateKey ("master", reference);

                        if (! seenExternal.insert (key).second)
                            return detail::setError (
                                error, where,
                                "duplicate external plugin on the master "
                                "(same identity or explicit ordinal)");
                    }

                    out.masterPlugins.push_back (std::move (reference));
                }
            }
            else
            {
                return detail::setError (error, "masterPlugins", "must be an array");
            }
        }

        // --- scenes (document wrapper: per-region scene bodies) -------------------
        if (allowScenes && root->hasProperty ("scenes"))
        {
            const auto scenes = root->getProperty ("scenes");

            if (const auto* array = scenes.getArray())
            {
                std::set<int> seenMarkerIds;

                for (int i = 0; i < array->size(); ++i)
                {
                    const auto where = detail::at ("scenes", i);
                    auto* object = array->getReference (i).getDynamicObject();

                    if (object == nullptr)
                        return detail::setError (error, where, "must be an object");

                    if (auto unknown = detail::firstUnknownKey (*object, { "region", "scene" });
                        unknown.isNotEmpty())
                        return detail::setError (error, where,
                                                 "unknown key \"" + unknown + "\"");

                    if (! object->hasProperty ("region"))
                        return detail::setError (error, where + ".region",
                                                 "missing (a 1-based region number or an exact label)");

                    const auto regionValue = object->getProperty ("region");
                    int markerId = 0;
                    juce::String regionText;

                    if (regionValue.isString())
                    {
                        const auto wanted = regionValue.toString().trim();
                        regionText = wanted;

                        if (wanted.isEmpty())
                            return detail::setError (error, where + ".region",
                                                     "missing or empty");

                        for (auto& region : regions)
                            if (region.label.trim() == wanted)
                            {
                                markerId = region.markerId;
                                break;
                            }

                        if (markerId == 0)
                            return detail::setError (error, where + ".region",
                                                     "unknown region \"" + wanted + "\"");
                    }
                    else
                    {
                        int index = 0;

                        if (! detail::readInteger (regionValue, index))
                            return detail::setError (error, where + ".region",
                                                     "must be a 1-based region number or an exact label");

                        if (index < 1 || index > (int) regions.size())
                            return detail::setError (
                                error, where + ".region",
                                regions.empty()
                                    ? juce::String ("there are no regions in this session")
                                    : juce::String (index) + " is outside 1 .. "
                                          + juce::String ((int) regions.size())
                                          + " (region numbers are 1-based)");

                        markerId = regions[(size_t) index - 1].markerId;
                        regionText = juce::String (index);
                    }

                    if (seenMarkerIds.count (markerId) > 0)
                        return detail::setError (error, where + ".region",
                                                 "duplicate scene for region \"" + regionText
                                                     + "\"");

                    if (! object->hasProperty ("scene"))
                        return detail::setError (error, where + ".scene",
                                                 "missing (expected a recipe object)");

                    const auto sceneVar = object->getProperty ("scene");

                    if (sceneVar.getDynamicObject() == nullptr)
                        return detail::setError (error, where + ".scene", "must be an object");

                    const auto sceneJson = juce::JSON::toString (sceneVar, false);
                    Recipe body;
                    juce::String bodyError;

                    if (! parseImpl (sceneJson, numAudioTracks, body, bodyError, {}, false))
                    {
                        error = where + ".scene: " + bodyError;
                        return false;
                    }

                    SceneEntry entry;
                    entry.region = regionText;
                    entry.markerId = markerId;
                    entry.sceneJson = sceneJson;
                    entry.scene = std::make_shared<Recipe> (std::move (body));
                    seenMarkerIds.insert (markerId);
                    out.scenes.push_back (std::move (entry));
                }
            }
            else
            {
                return detail::setError (error, "scenes", "must be an array");
            }
        }

        assignImplicitOrdinals (out);
        return true;
    }

    /** Strictly parses a v1..v5 recipe. `numAudioTracks` is the session's track count the
        1-based indices are checked against. Returns false with `error` set to
        "<field>: <what>" (never partially applied — the caller parses first).
        `regions` (in timeline order) resolves `scenes[].region`; a recipe without
        `scenes` never requires it. */
    inline bool parse (const juce::String& json, int numAudioTracks, Recipe& out,
                       juce::String& error,
                       const std::vector<SceneRegion>& regions = {})
    {
        return parseImpl (json, numAudioTracks, out, error, regions, true);
    }

    /** Strictly parses a scene BODY: the same recipe fields, but `scenes` is not
        allowed inside a scene (no nesting). */
    inline bool parseScene (const juce::String& json, int numAudioTracks, Recipe& out,
                            juce::String& error)
    {
        return parseImpl (json, numAudioTracks, out, error, {}, false);
    }
}
