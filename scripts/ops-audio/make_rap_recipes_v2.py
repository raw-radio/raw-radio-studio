#!/usr/bin/env python3
"""Build simplified 'Quality V2' rap recipes: one calm universal chain for all 25 regions."""
from __future__ import annotations

import json
from pathlib import Path

A = Path(__file__).resolve().parent
AU = A / "au-states"
M = json.loads((A / "metrics.json").read_text())
RA = {f"{r['session']}|R{r['region_no']}": r for r in json.loads((A / "room-analysis.json").read_text())}
BLEED = {"rap-061226-lisa-1-2", "rap-061226-lisa-2", "rap-061226-lisa-3",
         "rap-061226-lisa-3-1", "rap-061226-lisa-5"}
BRIGHT = {"rap-061226-lisa-2", "rap-061226-lisa-3", "rap-061226-lisa-3-1"}


def au(name: str) -> str:
    return json.loads((AU / f"{name}.json").read_text())["state"]["base64"]


def ext(name: str, ordinal: int, state_name: str) -> dict:
    return {"vendor": "Apple", "name": name, "ordinal": ordinal, "optional": True,
            "state": au(state_name)}


def params_of(r: dict) -> dict:
    slug = r["session"]
    ra = RA[f"{slug}|R{r['region_no']}"]
    f0 = ra.get("f0_median_hz") or 0.0
    mc = ra["mic_char"]
    pres = mc["pres_2_4k"]
    sv = mc["sibilance"]["e_5_9k_vs_1_5k_db"]
    if slug in BLEED:
        hpf = 115
    elif f0 < 160:
        hpf = 90
    elif f0 < 200:
        hpf = 95
    else:
        hpf = 100
    if slug in BRIGHT:
        presence = 0.0
        deess = 2.0
    else:
        presence = 1.5 if pres < -21.0 else 1.0
        if sv > -7.5:
            deess = 3.0
        elif sv <= -11.0:
            deess = 2.0
        else:
            deess = 2.5
    air = f0 < 200.0
    return {"hpf": hpf, "presence": presence, "deess": deess, "air": air}


def build_scene(r: dict, pg: float) -> dict:
    p = params_of(r)
    gmic = round(-22.5 - r["mic"]["rms_active_dbfs"], 1)
    gbeat = round(-23.0 - r["room"]["lufs_stereo"], 1)
    ext_ord = 1
    pl = [ext("AUHipass", 0, f"AUHipass-{p['hpf']}")]
    eq = {"Low-pass freq": 90.0, "Low-pass gain": 0.0, "Low-pass Q": 0.7,
          "Mid freq 1": 325.0, "Mid gain 1": -2.0, "Mid Q 1": 1.0,
          "Mid freq 2": 3750.0, "Mid gain 2": p["presence"], "Mid Q 2": 0.8,
          "High-pass freq": 7000.0, "High-pass gain": 0.0, "High-pass Q": 0.7}
    pl.append({"builtin": "eq", "params": eq})
    pl.append({"builtin": "compressor", "params": {
        "threshold": 0.158, "ratio": 0.333, "attack": 10.0, "release": 90.0,
        "output gain": 2.5, "input gain": 0.0}})
    if p["air"]:
        pl.append(ext("AUHighShelfFilter", ext_ord, "AUHighShelf-10k-p1.0"))
        ext_ord += 1
    d = p["deess"]
    ds = f"{d:.1f}"
    pl.append(ext("AUParametricEQ", ext_ord, f"AUParamEQ-6500-Q3.0-m{ds}"))
    pl.append({"builtin": "reverb", "params": {"room size": 0.32, "damping": 0.55,
                                               "wet level": 0.03, "dry level": 0.5,
                                               "width": 0.9, "mode": 0.0}})
    plugins = []
    for e in pl:
        plugins.append({"trackIndex": 1, **e})
    for ti in (2, 3):
        plugins.append({"trackIndex": ti, **ext("AUHipass", 0, "AUHipass-30")})
    pg_s = f"{pg:.2f}".rstrip("0").rstrip(".")
    tracks = [
        {"index": 1, "gainDb": gmic, "pan": 0.0, "mute": False, "solo": False},
        {"index": 2, "gainDb": gbeat, "pan": -1.0, "mute": False, "solo": False},
        {"index": 3, "gainDb": gbeat, "pan": 1.0, "mute": False, "solo": False},
    ]
    master = [{"vendor": "Apple", "name": "AUPeakLimiter", "ordinal": 0, "optional": True,
               "state": au(f"AUPeakLimiter-pg{pg_s}")}]
    return {"version": 5, "pluginsExact": True, "masterGainDb": -1.0,
            "tracks": tracks, "plugins": plugins, "masterPlugins": master,
            "_params": p, "_gmic": gmic, "_gbeat": gbeat}


def main() -> None:
    pg_path = A / "pg-map-rap-v2.json"
    if pg_path.exists():
        pg_map = json.loads(pg_path.read_text())
    else:
        pg_map = {"default": 4.0, "regions": {}}
    sessions = sorted({r["session"] for r in M})
    meta = {}
    for slug in sessions:
        regs = sorted([r for r in M if r["session"] == slug], key=lambda r: r["region_no"])
        scenes = []
        for i, r in enumerate(regs, 1):
            key = f"{slug}|R{r['region_no']}"
            pg = float(pg_map["regions"].get(key, pg_map.get("default", 4.0)))
            pg_map["regions"].setdefault(key, pg)
            sc = build_scene(r, pg)
            meta[key] = {"params": sc.pop("_params"), "gmic": sc.pop("_gmic"),
                         "gbeat": sc.pop("_gbeat"), "pg": pg, "rms": r["mic"]["rms_active_dbfs"],
                         "f0": RA[key].get("f0_median_hz")}
            scenes.append({"region": i, "scene": sc})
        base = json.loads(json.dumps(scenes[0]["scene"]))
        base.pop("pluginsExact", None)
        doc = {"version": 5, "masterGainDb": -1.0, "tracks": base["tracks"],
               "plugins": base["plugins"], "masterPlugins": base["masterPlugins"],
               "scenes": scenes}
        (A / "recipes-v2").mkdir(exist_ok=True)
        (A / "recipes-v2" / f"{slug}.json").write_text(json.dumps(doc, ensure_ascii=False, indent=1))
    pg_path.write_text(json.dumps(pg_map, ensure_ascii=False, indent=1))
    (A / "v2-region-params.json").write_text(json.dumps(meta, ensure_ascii=False, indent=1))
    print("recipes-v2 written:", len(sessions), "sessions; regions", len(meta))
    for k in sorted(meta, key=lambda x: (x.split("|")[0], int(x.split("R")[1]))):
        m = meta[k]
        print(f"{k:32s} rms={m['rms']:6.1f} f0={str(m['f0']):>5} gmic={m['gmic']:+5.1f} gbeat={m['gbeat']:+5.1f} "
              f"hpf={m['params']['hpf']} P={m['params']['presence']} D={m['params']['deess']} air={m['params']['air']} pg={m['pg']}")


if __name__ == "__main__":
    main()
