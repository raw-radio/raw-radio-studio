#!/usr/bin/env python3
"""Add end-of-region fade-out automation (like owner's 1-2/2-2/leha-2 sessions)
to all other rap-061226 sessions with regions (18 sessions / 22 regions).

Fade model (mirrors owner edits): mic track (`automation[]` trackIndex 1) and
room pair (`pairAutomation[]` pair_room volume, tracks 2+3), 2 points, curve 0,
linear from region end - 4.0 s (track's mix gainDb) to region end (-60 dB).
"""
from __future__ import annotations

import json, shutil
from pathlib import Path

A = Path(__file__).resolve().parent
CONCERTS = Path("/Users/mac/concerts")
SR = 48000.0
FADE_SECONDS = 4.0
END_DB = -60.0
SKIP = {"rap-061226-1-2", "rap-061226-2-2", "rap-061226-leha-2"}


def main() -> None:
    src = A / "recipes-v2"
    dst = A / "recipes-v2-fade"
    dst.mkdir(exist_ok=True)
    plan = {}
    for rp in sorted(src.glob("rap-061226-*.json")):
        slug = rp.stem
        if slug in SKIP:
            continue
        rec = json.loads(rp.read_text())
        notes = json.loads((CONCERTS / slug / "studio/notes.json").read_text())
        regs = sorted([m for m in notes["markers"] if m.get("kind") == "region"],
                      key=lambda m: m["startFrame"])
        assert len(regs) == len(rec["scenes"]), (slug, len(regs), len(rec["scenes"]))
        # verify pair_room present
        links = notes.get("linkGroups") or []
        pair_ids = [g.get("id") for g in links]
        assert "pair_room" in pair_ids, (slug, pair_ids)
        plan[slug] = []
        for i, (sc_entry, reg) in enumerate(zip(rec["scenes"], regs), 1):
            scene = sc_entry["scene"]
            assert not scene.get("automation") and not scene.get("pairAutomation"), (slug, i)
            gmic = scene["tracks"][0]["gainDb"]
            gbeat_l = scene["tracks"][1]["gainDb"]
            gbeat_r = scene["tracks"][2]["gainDb"]
            assert gbeat_l == gbeat_r, (slug, i, gbeat_l, gbeat_r)
            end_s = reg["endFrame"] / SR
            start_s = end_s - FADE_SECONDS
            assert start_s > reg["startFrame"] / SR, (slug, i)
            auto = [{"trackIndex": 1, "points": [
                {"time": start_s, "db": gmic, "curve": 0.0},
                {"time": end_s, "db": END_DB, "curve": 0.0}]}]
            pair = [{"pairId": "pair_room", "optional": True, "volume": {"points": [
                {"time": start_s, "db": gbeat_l, "curve": 0.0},
                {"time": end_s, "db": END_DB, "curve": 0.0}]}}]
            # rebuild scene in capture key order: version,pluginsExact,masterGainDb,tracks,plugins,automation,pairAutomation,masterPlugins
            new_scene = {"version": scene.get("version", 5),
                         "pluginsExact": scene.get("pluginsExact", True),
                         "masterGainDb": scene.get("masterGainDb", -1.0),
                         "tracks": scene["tracks"],
                         "plugins": scene["plugins"],
                         "automation": auto,
                         "pairAutomation": pair,
                         "masterPlugins": scene["masterPlugins"]}
            for k in scene:
                assert k in new_scene, (slug, i, k)
            sc_entry["scene"] = new_scene
            plan[slug].append({
                "region": i, "markerId": reg["id"], "start": reg["startFrame"] / SR,
                "end": end_s, "fade_start": start_s, "gmic": gmic, "gbeat": gbeat_l})
        # base top-level = region 1 automation (same as scene[0])
        sc0 = rec["scenes"][0]["scene"]
        newrec = {"version": rec.get("version", 5),
                  "masterGainDb": rec.get("masterGainDb", -1.0),
                  "tracks": sc0["tracks"],
                  "plugins": sc0["plugins"],
                  "automation": sc0["automation"],
                  "pairAutomation": sc0["pairAutomation"],
                  "masterPlugins": sc0["masterPlugins"],
                  "scenes": rec["scenes"]}
        (dst / f"{slug}.json").write_text(json.dumps(newrec, ensure_ascii=False, indent=1))
    (A / "fade" / "plan.json").write_text(json.dumps(plan, ensure_ascii=False, indent=1))
    print("sessions", len(plan), "regions", sum(len(v) for v in plan.values()))
    for slug, items in plan.items():
        for it in items:
            print(f"{slug:26s} R{it['region']} end={it['end']:.3f} fade={it['fade_start']:.3f}..{it['end']:.3f} "
                  f"mic={it['gmic']:+.1f} room={it['gbeat']:+.1f} -> {END_DB}")


if __name__ == "__main__":
    main()
