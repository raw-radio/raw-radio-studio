#!/usr/bin/env python3
"""Build v8-BI recipe from the ACTUAL current session scenes (preserving owner edits) + new Pre-Gain map."""
from __future__ import annotations

import base64
import copy
import html
import json
import re
import sys
from pathlib import Path

SESSION = Path("/Users/mac/concerts/concert-19-12-2026-full")
A = Path(__file__).resolve().parent
AU_DIR = A / "au-states"


def au_state(pg: float) -> str:
    s = f"{pg:.2f}".rstrip("0").rstrip(".")
    return json.loads((AU_DIR / f"AUPeakLimiter-pg{s}.json").read_text())["state"]["base64"]


def pg_of_state(state: str) -> float | None:
    for f in AU_DIR.glob("AUPeakLimiter-pg*.json"):
        if json.loads(f.read_text())["state"]["base64"] == state:
            return float(f.stem[len("AUPeakLimiter-pg"):])
    return None


def main() -> None:
    pg_path = Path(sys.argv[1]) if len(sys.argv) > 1 else A / "pg-map-v8bi.json"
    pgmap = json.loads(pg_path.read_text())
    base_plan = json.loads((A / "plan-draft.json").read_text())
    x = (SESSION / "studio/session.tracktionedit").read_text(encoding="utf-8", errors="replace")
    arr = json.loads(html.unescape(re.search(r'rrsMixScenes="([^"]*)"', x).group(1)))
    by_marker = {e["markerId"]: json.loads(e["recipe"]) for e in arr}
    notes = json.loads((SESSION / "studio/notes.json").read_text())
    regs = sorted([m for m in notes["markers"] if m.get("kind") == "region"], key=lambda m: m["startFrame"])
    assert len(regs) == 29
    doc = {
        "version": 5,
        "masterGainDb": base_plan["masterGainDb"],
        "tracks": copy.deepcopy(base_plan["tracks"]),
        "plugins": copy.deepcopy(base_plan["plugins"]),
        "masterPlugins": copy.deepcopy(base_plan["masterPlugins"]),
    }
    if "automation" in base_plan:
        doc["automation"] = copy.deepcopy(base_plan["automation"])
    scenes = []
    for pos, m in enumerate(regs, 1):
        mid = m["id"]
        sc = copy.deepcopy(by_marker[mid])
        if sc.get("version") != 5:
            sc["version"] = 5  # normalize captured v3 for validator; content/values untouched
        if 15 <= pos <= 29:
            want = float(pgmap["regions"][str(pos)]) if str(pos) in pgmap["regions"] else float(pgmap["regions"].get(str(pos), pgmap["default"]))
            for pl in sc.get("masterPlugins", []):
                if pl.get("name") == "AUPeakLimiter":
                    cur = pg_of_state(pl["state"])
                    if cur != want:
                        print(f"scene {pos}: limiter pg {cur} -> {want}")
                        pl["state"] = au_state(want)
        scenes.append({"region": pos, "scene": sc})
    doc["scenes"] = scenes
    out = A / "plan-draft.json"
    out.write_text(json.dumps(doc, ensure_ascii=False, indent=1))
    print("plan-draft.json updated:", out.stat().st_size, "bytes; scenes", len(scenes))


if __name__ == "__main__":
    main()
