#!/usr/bin/env python3
"""Measure WAVs NN 15..29 in a directory: studio report.json measured + ffmpeg ebur128."""
from __future__ import annotations

import concurrent.futures as cf
import json
import os
import re
import subprocess
import sys
from pathlib import Path

FFMPEG = "/opt/homebrew/bin/ffmpeg"


def ff(path: str) -> dict:
    r = subprocess.run([FFMPEG, "-hide_banner", "-nostats", "-i", path, "-af", "ebur128=peak=true",
                        "-f", "null", "-"], capture_output=True, text=True)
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
    d = Path(sys.argv[1])
    out_json = Path(sys.argv[2]) if len(sys.argv) > 2 else d / "measure.json"
    files = []
    for p in sorted(d.glob("*.wav")):
        m = re.match(r"(\d+)_", p.name)
        if m and 15 <= int(m.group(1)) <= 29:
            files.append((int(m.group(1)), p))
    files.sort(key=lambda t: t[0])
    with cf.ThreadPoolExecutor(max_workers=5) as ex:
        ffs = list(ex.map(lambda t: ff(str(t[1])), files))
    rows = []
    for (nn, p), f in zip(files, ffs):
        rep = json.loads((p.with_suffix("").with_suffix(".report.json")).read_text())
        m = rep["measured"]
        rows.append({
            "nn": nn, "wav": p.name, "ffmpeg": f,
            "studio": {"integratedLufs": m["integratedLufs"], "truePeakDb": m["truePeakDb"],
                       "samplePeakDb": m["samplePeakDb"],
                       "deltaStereoMonoLu": m["deltaStereoMonoLu"],
                       "durationSeconds": m.get("durationSeconds")},
            "scene": rep.get("scene"), "region": rep.get("region"), "targets": rep.get("targets"),
        })
    out_json.write_text(json.dumps(rows, ensure_ascii=False, indent=1))
    print("nn | ff LUFS/TP/LRA | studio LUFS/TP/SP | C | monoD | scene")
    for r in rows:
        s = r["studio"]; f = r["ffmpeg"]
        C = s["truePeakDb"] - s["integratedLufs"]
        print(f"{r['nn']:2d} | {f['integratedLufs']:6.1f} {f['truePeakDb']:6.1f} {f['loudnessRangeLu']:5.1f} | "
              f"{s['integratedLufs']:7.2f} {s['truePeakDb']:6.2f} {s['samplePeakDb']:6.2f} | {C:5.2f} | {s['deltaStereoMonoLu']:5.2f} | {r['scene']}")


if __name__ == "__main__":
    main()
