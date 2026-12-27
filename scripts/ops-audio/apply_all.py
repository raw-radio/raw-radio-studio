#!/usr/bin/env python3
"""Apply staged rap recipes to all real sessions, log, verify."""
from __future__ import annotations

import hashlib
import json
import subprocess
import sys
import time
from pathlib import Path

A = Path(__file__).resolve().parent
sys.path.insert(0, str(A))
from stage_apply import run_apply, stage_chain  # noqa: E402

BIN = "/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio"
CONCERTS = Path("/Users/mac/concerts")


def verify(slug: str) -> dict:
    r = subprocess.run([BIN, "--open-project", str(CONCERTS / slug), "--verify"],
                       capture_output=True, text=True)
    lines = [l for l in r.stdout.splitlines() if l.strip().startswith("{")]
    return json.loads(lines[-1]) if lines else {"ok": False, "error": r.stderr[-300:]}


def raw_fp(slug: str) -> str:
    sd = CONCERTS / slug
    h = hashlib.sha256()
    h.update((sd / "record.json").read_bytes())
    for w in sorted((sd / "audiofiles").glob("*.wav")):
        sz = w.stat().st_size
        with w.open("rb") as f:
            head = f.read(1048576)
            f.seek(max(0, sz - 1048576))
            tail = f.read(1048576)
        h.update(w.name.encode())
        h.update(str(sz).encode())
        h.update(head)
        h.update(tail)
    return h.hexdigest()


def main() -> None:
    recipes = sorted((A / "recipes").glob("rap-061226-*.json"))
    fp_before = json.loads((A / "raw-fingerprints.json").read_text())
    results = {}
    for rp in recipes:
        slug = rp.stem
        t0 = time.time()
        rec = json.loads(rp.read_text())
        n_scenes = len(rec["scenes"])
        work = A / "apply-stage" / slug
        work.mkdir(parents=True, exist_ok=True)
        log = []
        try:
            stage_chain(str(CONCERTS / slug), rec, work)
            rc, out = run_apply(str(CONCERTS / slug), rp)
            log.append(out)
            if rc != 0:
                raise RuntimeError(f"final apply rc={rc}: {out[-800:]}")
        except Exception as e:  # noqa: BLE001
            log.append(f"ERROR: {e}")
            (A / "apply" / f"{slug}.log").write_text("\n".join(log))
            results[slug] = {"ok": False, "error": str(e)}
            print(slug, "FAILED", str(e)[:300], flush=True)
            continue
        (A / "apply" / f"{slug}.log").write_text("\n".join(log))
        v = verify(slug)
        # check regions json/scenes match
        regs = sorted([m for m in json.loads((CONCERTS / slug / "studio/notes.json").read_text())["markers"]
                       if m.get("kind") == "region"], key=lambda m: m["startFrame"])
        regions_dir = CONCERTS / slug / "studio/mix/regions"
        scene_files = sorted(regions_dir.glob("*.json")) if regions_dir.exists() else []
        match = 0
        for s in rec["scenes"]:
            marker_id = regs[s["region"] - 1]["id"]
            p = regions_dir / f"{marker_id}.json"
            if p.exists() and json.loads(p.read_text()) == s["scene"]:
                match += 1
        fp_ok = raw_fp(slug) == fp_before.get(slug)
        results[slug] = {
            "ok": bool(v.get("ok")) and match == n_scenes and len(regs) == n_scenes,
            "apply_rc": rc, "verify_ok": v.get("ok"), "regions": len(regs), "scenes": n_scenes,
            "scenes_match": match, "scene_files": len(scene_files),
            "raw_unchanged": fp_ok, "sec": round(time.time() - t0, 1),
        }
        print(slug, results[slug], flush=True)
    (A / "apply-all-results.json").write_text(json.dumps(results, indent=1))
    bad = [s for s, r in results.items() if not r.get("ok")]
    print("DONE; sessions:", len(results), "failed:", bad)


if __name__ == "__main__":
    main()
