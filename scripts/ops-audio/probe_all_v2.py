#!/usr/bin/env python3
"""Probe-render all rap sessions to temp, measure (studio report + ffmpeg ebur128)."""
from __future__ import annotations

import concurrent.futures as cf
import json
import re
import subprocess
import sys
import time
from pathlib import Path

A = Path(__file__).resolve().parent
BIN = "/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio"
FFMPEG = "/opt/homebrew/bin/ffmpeg"
CONCERTS = Path("/Users/mac/concerts")


def ff(path: str) -> dict:
    r = subprocess.run([FFMPEG, "-hide_banner", "-nostats", "-i", path,
                        "-af", "ebur128=peak=true", "-f", "null", "-"],
                       capture_output=True, text=True)
    e = r.stderr
    out = {}
    m = re.findall(r"Integrated loudness:\s*\n\s*I:\s*(-?[\d.]+)\s*LUFS", e)
    if m:
        out["integratedLufs"] = float(m[-1])
    m = re.findall(r"Loudness range:\s*\n\s*LRA:\s*([\d.]+)\s*LU", e)
    if m:
        out["loudnessRangeLu"] = float(m[-1])
    m = re.findall(r"True peak:\s*\n\s*Peak:\s*(-?[\d.]+)\s*dBFS", e)
    if m:
        out["truePeakDb"] = float(m[-1])
    return out


def main() -> None:
    probe_out = Path(sys.argv[1]) if len(sys.argv) > 1 else A / "probe"
    out_json = Path(sys.argv[2]) if len(sys.argv) > 2 else A / "v2-probe-measure.json"
    sessions = sorted(p.stem for p in (A / "recipes-v2").glob("rap-061226-*.json"))
    # import mapping recipes position -> marker ids & labels
    rows = []
    t_all = time.time()
    for slug in sessions:
        rec = json.loads((A / "recipes-v2" / f"{slug}.json").read_text())
        notes = json.loads((CONCERTS / slug / "studio/notes.json").read_text())
        regs = sorted([m for m in notes["markers"] if m.get("kind") == "region"],
                      key=lambda m: m["startFrame"])
        outdir = probe_out / slug
        logp = A / "probe" / f"{slug}.log"
        logp.parent.mkdir(parents=True, exist_ok=True)
        if outdir.exists():
            for p in outdir.iterdir():
                p.unlink()
        outdir.mkdir(parents=True, exist_ok=True)
        r = subprocess.run([BIN, "--open-project", str(CONCERTS / slug), "--export-regions",
                            str(outdir), "--normalise-lufs", "-14.0", "--true-peak", "-1.0"],
                           capture_output=True, text=True)
        logp.write_text(r.stdout + r.stderr)
        if r.returncode != 0:
            print(slug, "EXPORT FAILED", r.returncode, flush=True)
        wavs = sorted(outdir.glob("*.wav"))
        with cf.ThreadPoolExecutor(max_workers=4) as ex:
            ffs = list(ex.map(ff, [str(w) for w in wavs]))
        for i, (w, fm) in enumerate(zip(wavs, ffs), 1):
            rep = json.loads((outdir / (w.stem + ".report.json")).read_text())
            m = rep["measured"]
            rows.append({
                "session": slug, "region_no": i, "marker_id": regs[i - 1]["id"],
                "label": regs[i - 1]["label"],
                "wav": w.name,
                "ffmpeg": fm,
                "studio": {
                    "integratedLufs": m["integratedLufs"], "truePeakDb": m["truePeakDb"],
                    "samplePeakDb": m["samplePeakDb"], "loudnessRangeLu": m.get("loudnessRangeLu"),
                    "deltaStereoMonoLu": m["deltaStereoMonoLu"],
                },
                "targets": rep.get("targets"),
                "pg": None,
            })
        print(f"{slug}: {len(wavs)} region(s)", flush=True)
    pg_map = json.loads((A / "pg-map-rap-v2.json").read_text())
    for r in rows:
        r["pg"] = pg_map["regions"].get(f"{r['session']}|R{r['region_no']}")
    out_json.write_text(json.dumps(rows, ensure_ascii=False, indent=1))
    print("done", len(rows), "regions in", round(time.time() - t_all, 1), "s")


if __name__ == "__main__":
    main()
