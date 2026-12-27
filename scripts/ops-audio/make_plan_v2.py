#!/usr/bin/env python3
"""Builds plan-draft.json v2 (MixRecipe v5) aligned with MIXING_GUIDE.md.

Changes vs draft v1 (kept as plan-draft.v1-original.json):
- Gain staging: per-track target peak -12 dBFS (was -8; §3.2 range -18..-10).
- HPF (§4): dro 80 (was 100), toms 80 (was 60), hat_l/hat_r 250 (was 180);
  bd 30, aux 35 unchanged; Resonance 0 dB everywhere.
- Compressors (§4 / §3.3): bd 2.5:1 att 15 rel 80; dro 2.5:1 att 20 rel 120;
  aux 2:1 att 20 rel 150. Thresholds rescaled by 10^(-4/20)=0.63096 for the -4 dB trim.
- Master chain (§8): glue comp 2:1 (ratio 0.5), attack 20, release 180,
  threshold 0.38*0.63096; no master EQ; AUPeakLimiter last (att 1 ms,
  rel 40 ms, Pre-Gain from AUPeakLimiter-pg<N>.json).
- Mutes unchanged: hat_r mute everywhere, tom2 mute in block 2 (15..29),
  efir_mic mute.
"""
from __future__ import annotations

import argparse
import json
import math
from pathlib import Path

OUT = Path(__file__).resolve().parent
D = json.loads((OUT / "regions-metrics.json").read_text())
NOTES = json.loads(Path("/Users/mac/concerts/concert-19-12-2026-full/studio/notes.json").read_text())


def au_state(name: str) -> str:
    p = OUT / "au-states" / f"{name}.json"
    return json.loads(p.read_text())["state"]["base64"]


TRACK_ROLE = [
    (1, "bd"), (2, "dro"), (3, "tom1"), (4, "tom2"), (5, "tom3"),
    (6, "aux_l"), (7, "aux_r"), (8, "hat_l"), (9, "hat_r"), (10, "efir_mic"),
]

TARGET_PEAK_DBFS = -12.0  # per-channel pre-mix peak ceiling (MIXING_GUIDE §3.2: -18..-10)
TRIM: dict[str, float] = {}
for _, role in TRACK_ROLE[:9]:
    pk = max(x["channels"][role]["peak_dbfs"] for x in D)
    TRIM[role] = round(TARGET_PEAK_DBFS - pk, 1)
TRIM["efir_mic"] = 0.0
# Owner adjustment (2026-12-26): raise BD +3 dB, lower hat_l -3 dB (hat_r untouched/muted).
TRIM["bd"] += 3.0        # -12.0 -> -9.0
TRIM["hat_l"] -= 3.0     # -12.0 -> -15.0

PAN = {
    "bd": 0.0, "dro": 0.0, "tom1": -0.45, "tom2": 0.0, "tom3": 0.45,
    "aux_l": -1.0, "aux_r": 1.0, "hat_l": -0.35, "hat_r": 0.35, "efir_mic": 0.0,
}

# MIXING_GUIDE §4 HPF ranges: bd 30-40, dro 70-90, tom 60-100, hat 200-400, aux 35-40
HPF_HZ = {"bd": 30, "dro": 80, "tom1": 80, "tom2": 80, "tom3": 80,
          "aux_l": 35, "aux_r": 35, "hat_l": 250, "hat_r": 250}

TRIM_SHIFT = 10.0 ** (-4.0 / 20.0)  # -4 dB relative to draft v1 (0.63096)


def eq_params(low_hz, low_db, low_q, m1_hz, m1_db, m1_q, m2_hz, m2_db, m2_q, hi_hz, hi_db, hi_q):
    return {
        "Low-pass freq": float(low_hz), "Low-pass gain": float(low_db), "Low-pass Q": float(low_q),
        "Mid freq 1": float(m1_hz), "Mid gain 1": float(m1_db), "Mid Q 1": float(m1_q),
        "Mid freq 2": float(m2_hz), "Mid gain 2": float(m2_db), "Mid Q 2": float(m2_q),
        "High-pass freq": float(hi_hz), "High-pass gain": float(hi_db), "High-pass Q": float(hi_q),
    }


# Cuts only, no boosts anywhere (clipping channels, §4 / §11 guidance).
EQ = {
    "bd": eq_params(80, 0.0, 0.7, 350, -2.5, 1.0, 3000, 0.0, 1.0, 5000, -2.0, 0.8),
    "dro": eq_params(100, 0.0, 0.7, 350, -2.0, 1.0, 3000, 0.0, 1.0, 6000, -2.0, 0.8),
    "tom1": eq_params(80, 0.0, 0.7, 300, -3.0, 1.0, 3000, 0.0, 1.0, 6000, -3.0, 0.8),
    "tom2": eq_params(80, 0.0, 0.7, 300, -3.0, 1.0, 3000, 0.0, 1.0, 6000, -3.0, 0.8),
    "tom3": eq_params(80, 0.0, 0.7, 300, -3.0, 1.0, 3000, 0.0, 1.0, 6000, -3.0, 0.8),
    "aux_l": eq_params(100, 0.0, 0.7, 300, -1.5, 1.0, 3000, 0.0, 1.0, 8000, 0.0, 0.7),
    "aux_r": eq_params(100, 0.0, 0.7, 300, -1.5, 1.0, 3000, 0.0, 1.0, 8000, 0.0, 0.7),
    "hat_l": eq_params(100, 0.0, 0.7, 300, 0.0, 1.0, 3000, -2.0, 1.0, 8000, -2.0, 0.8),
    "hat_r": eq_params(100, 0.0, 0.7, 300, 0.0, 1.0, 3000, -2.0, 1.0, 6000, -3.0, 0.8),
}

# Thresholds: draft v1 raw * 10^(-4/20) (same drive relative to the -4 dB lower tracks).
COMP = {
    # bd: 2.5:1, attack 10-20 ms, release 50-100 ms (§4 bd)
    "bd": {"threshold": round(0.178 * TRIM_SHIFT, 4), "ratio": 0.4, "attack": 15.0,
           "release": 80.0, "output gain": 0.0, "input gain": 0.0},
    # dro: 2.5:1, attack/release slower than the kick (§4 dro)
    "dro": {"threshold": round(0.141 * TRIM_SHIFT, 4), "ratio": 0.4, "attack": 20.0,
            "release": 120.0, "output gain": 0.0, "input gain": 0.0},
    # aux (instruments+vocal): 2:1 moderate, attack 20, release 150 (§4 mic/aux)
    "aux_l": {"threshold": round(0.224 * TRIM_SHIFT, 4), "ratio": 0.5, "attack": 20.0,
              "release": 150.0, "output gain": 0.0, "input gain": 0.0},
    "aux_r": {"threshold": round(0.224 * TRIM_SHIFT, 4), "ratio": 0.5, "attack": 20.0,
              "release": 150.0, "output gain": 0.0, "input gain": 0.0},
}

# §8.1 glue: 2:1, attack 10-30 ms, release 100-300 ms, threshold scaled for -4 dB trim.
MASTER_COMP = {"threshold": round(0.38 * TRIM_SHIFT, 4), "ratio": 0.5, "attack": 20.0,
               "release": 180.0, "output gain": 0.0, "input gain": 0.0}


def plugins_list() -> list[dict]:
    out: list[dict] = []
    for idx, role in TRACK_ROLE[:9]:
        hz = HPF_HZ[role]
        state = au_state(f"AUHipass-{hz}")
        out.append({
            "trackIndex": idx, "vendor": "Apple", "name": "AUHipass",
            "ordinal": 0, "optional": True, "state": state,
        })
        out.append({"trackIndex": idx, "builtin": "eq", "params": EQ[role]})
        if role in COMP:
            out.append({"trackIndex": idx, "builtin": "compressor", "params": COMP[role]})
    return out


def pg_state(pg: float) -> str:
    s = f"{pg:.2f}".rstrip("0").rstrip(".")
    return au_state(f"AUPeakLimiter-pg{s}")


def master_plugins(limiter_pg: float) -> list[dict]:
    return [
        {"builtin": "compressor", "params": MASTER_COMP},
        {
            "vendor": "Apple", "name": "AUPeakLimiter", "ordinal": 0, "optional": True,
            "state": pg_state(limiter_pg),
        },
    ]


def track_entry(idx: int, role: str, gain: float, pan: float, mute: bool) -> dict:
    return {"index": idx, "gainDb": float(gain), "pan": float(pan), "mute": bool(mute), "solo": False}


def build_scene(region: dict, limiter_pg: float) -> dict:
    b = region["pairs"]["aux_l/aux_r"]["balance_db_l_minus_r"]
    aux_r_gain = round(TRIM["aux_l"] + b, 1)  # equalise L/R to aux_l (raw balance = L-R dB)
    block2 = region["id"] >= 15
    tracks = []
    for idx, role in TRACK_ROLE:
        if role == "efir_mic":
            tracks.append(track_entry(idx, role, 0.0, 0.0, True))
            continue
        gain = TRIM[role]
        pan = PAN[role]
        # Owner request: in "Бесполезные Ископаемые" (regions 15-29) every track's pan
        # equals track 1's pan in that same scene (bd = 0.0, center) -> whole BI block mono.
        if block2:
            pan = PAN["bd"]
        mute = False
        if role == "aux_r":
            gain = aux_r_gain
        if role == "tom2" and block2:
            mute = True
        if role == "hat_r":
            mute = True  # broken in B1 (dead/noise/spike), weak+full-scale clicks in B2
        tracks.append(track_entry(idx, role, gain, pan, mute))
    return {
        "version": 5,
        "pluginsExact": True,
        "masterGainDb": -1.0,
        "tracks": tracks,
        "plugins": plugins_list(),
        "masterPlugins": master_plugins(limiter_pg),
    }


def build_doc(limiter_pg: float, region_ids: list[int] | None = None,
              pg_map: dict | None = None) -> dict:
    by_id = {x["id"]: x for x in D}
    if region_ids is None:
        region_ids = list(range(1, 30))

    def pg_for(rid: int) -> float:
        if pg_map and str(rid) in pg_map.get("regions", {}):
            return float(pg_map["regions"][str(rid)])
        if pg_map and "default" in pg_map:
            return float(pg_map["default"])
        return float(limiter_pg)

    scenes = [{"region": i + 1, "scene": build_scene(by_id[rid], pg_for(rid))}
              for i, rid in enumerate(region_ids)]
    base = build_scene(by_id[region_ids[0]], pg_for(region_ids[0]))
    base.pop("pluginsExact", None)
    return {
        "version": 5,
        "masterGainDb": -1.0,
        "tracks": base["tracks"],
        "plugins": base["plugins"],
        "masterPlugins": base["masterPlugins"],
        "scenes": scenes,
    }


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--limiter-pg", type=float, default=9)
    ap.add_argument("--pg-map", type=Path)
    ap.add_argument("--scratch-out", type=Path)
    ap.add_argument("--regions", type=str, default="1,18")
    args = ap.parse_args()

    orig = OUT / "plan-draft.v1-original.json"
    cur = OUT / "plan-draft.json"
    if not orig.exists() and cur.exists():
        orig.write_text(cur.read_text())

    pg_map = json.loads(args.pg_map.read_text()) if args.pg_map else None
    doc = build_doc(args.limiter_pg, pg_map=pg_map)
    cur.write_text(json.dumps(doc, ensure_ascii=False, indent=1))
    print("plan-draft.json written", cur.stat().st_size, "bytes; limiter pg", args.limiter_pg,
          "map" if pg_map else "")
    print("TRIM", TRIM)
    print("HPF", HPF_HZ)
    print("COMP", {k: (v["threshold"], v["ratio"], v["attack"], v["release"]) for k, v in COMP.items()})
    print("MASTER_COMP", MASTER_COMP)

    if args.scratch_out:
        ids = [int(x) for x in args.regions.split(",") if x.strip()]
        sdoc = build_doc(args.limiter_pg, ids, pg_map=pg_map)
        args.scratch_out.write_text(json.dumps(sdoc, ensure_ascii=False, indent=1))
        print("scratch recipe written", args.scratch_out, "regions", ids)


if __name__ == "__main__":
    main()
