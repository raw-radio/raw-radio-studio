#!/usr/bin/env python3
"""Strict mirror of studio MixRecipe v5 parser rules for our generated draft."""
import base64, json, sys

TOP = {"version","masterGainDb","tracks","buses","sends","plugins","clipPlugins","clipEdits",
       "automation","panAutomation","masterAutomation","pairAutomation","pluginAutomation",
       "masterPlugins","pluginsExact","scenes"}
SCENE_TOP = TOP - {"scenes"}
TRACK_KEYS = {"index","gainDb","pan","mute","solo"}
PLUGIN_KEYS = {"builtin","params","vendor","name","optional","ordinal","state","enabled"}
TRACK_PLUGIN_KEYS = PLUGIN_KEYS | {"trackIndex"}
SCENE_ENTRY_KEYS = {"region","scene"}
BUILTINS = {"reverb","delay","chorus","phaser","eq","compressor","lowpass","pitchshift"}

def check(cond, msg):
    if not cond:
        raise AssertionError(msg)

def num(x): return isinstance(x,(int,float)) and not isinstance(x,bool)

def check_plugin(p, with_track):
    allowed = TRACK_PLUGIN_KEYS if with_track else PLUGIN_KEYS
    check(set(p) <= allowed, f"unknown plugin keys {set(p)-allowed}")
    if with_track:
        check(isinstance(p.get("trackIndex"), int) and 1 <= p["trackIndex"] <= 10, "bad trackIndex")
    has_builtin = "builtin" in p
    has_ext = ("vendor" in p) or ("name" in p)
    check(has_builtin != has_ext, "plugin must be exactly builtin OR external")
    if has_builtin:
        check(p["builtin"] in BUILTINS, f"unknown builtin {p['builtin']}")
        check(set(p) <= ({"trackIndex"} if with_track else set()) | {"builtin","params","optional","enabled"},
              "builtin extras")
        params = p.get("params", {})
        check(isinstance(params, dict), "params must be object")
        for k,v in params.items():
            check(num(v), f"param {k} not number")
    else:
        check(isinstance(p.get("vendor"), str) and p["vendor"], "vendor")
        check(isinstance(p.get("name"), str) and p["name"], "name")
        if "state" in p:
            check(isinstance(p["state"], str) and p["state"], "state str")
            raw = base64.b64decode(p["state"], validate=True)
            check(0 < len(raw) <= 2*1024*1024, f"state size {len(raw)}")
        if "ordinal" in p:
            check(isinstance(p["ordinal"], int) and p["ordinal"] >= 0, "ordinal")
        if "optional" in p:
            check(isinstance(p["optional"], bool), "optional bool")
        if "enabled" in p:
            check(isinstance(p["enabled"], bool), "enabled bool")

def check_body(b, allow_scenes=False):
    allowed = TOP if allow_scenes else SCENE_TOP
    check(set(b) <= allowed, f"unknown top keys {set(b)-allowed}")
    check(b.get("version") == 5, "version must be 5")
    check(num(b.get("masterGainDb",0)) and -60 <= b["masterGainDb"] <= 12, "masterGainDb range")
    if "pluginsExact" in b: check(isinstance(b["pluginsExact"], bool), "pluginsExact bool")
    for t in b.get("tracks", []):
        check(set(t) <= TRACK_KEYS, f"track keys {set(t)}")
        check(isinstance(t["index"], int) and 1 <= t["index"] <= 10, "track index")
        if "gainDb" in t: check(num(t["gainDb"]) and -60 <= t["gainDb"] <= 12, "gainDb range")
        if "pan" in t: check(num(t["pan"]) and -1 <= t["pan"] <= 1, "pan range")
        for k in ("mute","solo"):
            if k in t: check(isinstance(t[k], bool), f"{k} bool")
    for p in b.get("plugins", []): check_plugin(p, True)
    for p in b.get("masterPlugins", []): check_plugin(p, False)
    # automation[]: this project uses only empty-points entries (clear a track curve)
    if "automation" in b:
        check(isinstance(b["automation"], list), "automation list")
        seen_auto=set()
        for e in b["automation"]:
            check(set(e) == {"trackIndex","points"}, f"automation entry keys {set(e)}")
            check(isinstance(e["trackIndex"], int) and 1 <= e["trackIndex"] <= 10, "automation trackIndex")
            check(e["trackIndex"] not in seen_auto, "duplicate automation trackIndex")
            seen_auto.add(e["trackIndex"])
            check(e["points"] == [], "automation points non-empty not supported by this validator")
    for key in ("buses","sends","clipPlugins","clipEdits","panAutomation","pairAutomation","pluginAutomation"):
        check(key not in b or b[key] == [], f"{key} unused")
    if "scenes" in b:
        check(allow_scenes, "nested scenes refused")
        seen=set()
        check(isinstance(b["scenes"], list), "scenes list")
        for e in b["scenes"]:
            check(set(e) == SCENE_ENTRY_KEYS, f"scene entry keys {set(e)}")
            check(isinstance(e["region"], int) and 1 <= e["region"] <= 29, "region number")
            check(e["region"] not in seen, "duplicate region")
            seen.add(e["region"])
            check_body(e["scene"], False)

doc = json.load(open(sys.argv[1]))
check_body(doc, True)
print("OK: plan-draft.json passes strict schema checks; scenes:", len(doc["scenes"]))
