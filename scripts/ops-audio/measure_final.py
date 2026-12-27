#!/usr/bin/env python3
"""Re-measure delivery files: studio --measure via ASCII symlink + ffmpeg on WAV/MP3."""
from __future__ import annotations

import concurrent.futures as cf
import json
import os
import re
import subprocess
from pathlib import Path

SESSION = Path("/Users/mac/concerts/concert-19-12-2026-full")
WAV_DIR = SESSION / "delivery/wav"
MP3_DIR = SESSION / "delivery/mp3"
ANALYSIS = Path(__file__).resolve().parent
LINKS = ANALYSIS / "measure-links"
BIN = "/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio"
FFMPEG = "/opt/homebrew/bin/ffmpeg"


def measure_ffmpeg(path: str) -> dict:
    r = subprocess.run(
        [FFMPEG, "-hide_banner", "-nostats", "-i", path, "-af", "ebur128=peak=true", "-f", "null", "-"],
        capture_output=True, text=True)
    err = r.stderr
    out: dict = {}
    m = re.findall(r"Integrated loudness:\s*\n\s*I:\s*(-?[\d.]+)\s*LUFS", err)
    if m:
        out["integratedLufs"] = float(m[-1])
    m = re.findall(r"Loudness range:\s*\n\s*LRA:\s*([\d.]+)\s*LU", err)
    if m:
        out["loudnessRangeLu"] = float(m[-1])
    m = re.findall(r"True peak:\s*\n\s*Peak:\s*(-?[\d.]+)\s*dBFS", err)
    if m:
        out["truePeakDb"] = float(m[-1])
    return out


def precise_true_peak(path: str) -> float | None:
    """Max lavfi.r128.true_peak (linear) over all 100 ms blocks -> dBFS."""
    import os
    import tempfile
    import math
    with tempfile.NamedTemporaryFile(suffix=".txt", delete=False) as tf:
        name = tf.name
    try:
        subprocess.run(
            [FFMPEG, "-hide_banner", "-nostats", "-i", path,
             "-af", f"ebur128=peak=true:metadata=1,ametadata=mode=print:file={name}",
             "-f", "null", "-"], capture_output=True)
        txt = Path(name).read_text(errors="replace")
        vals = [float(x) for x in re.findall(r"lavfi\.r128\.true_peak=([\d.eE+-]+)", txt)]
        return round(20 * math.log10(max(vals)), 3) if vals else None
    finally:
        try:
            os.unlink(name)
        except OSError:
            pass


def one(r: dict) -> dict:
    nn = r["nn"]
    link = LINKS / f"{nn}.wav"
    if link.is_symlink() or link.exists():
        link.unlink()
    os.symlink(WAV_DIR / r["wav"], link)
    res = subprocess.run([BIN, "--measure", str(link)], capture_output=True, text=True)
    if res.returncode != 0:
        r["studio"] = {"error": (res.stderr or res.stdout).strip()[-400:]}
    else:
        lines = [l for l in res.stdout.splitlines() if l.strip().startswith("{")]
        r["studio"] = json.loads(lines[-1])
    r["ffmpeg_wav"] = measure_ffmpeg(str(WAV_DIR / r["wav"]))
    r["ffmpeg_mp3"] = measure_ffmpeg(str(MP3_DIR / r["mp3"]))
    r["wav_tp_precise_db"] = precise_true_peak(str(WAV_DIR / r["wav"]))
    r["mp3_tp_precise_db"] = precise_true_peak(str(MP3_DIR / r["mp3"]))
    return r


def main() -> None:
    LINKS.mkdir(exist_ok=True)
    regs = json.loads((ANALYSIS / "measure.json").read_text())
    with cf.ThreadPoolExecutor(max_workers=5) as ex:
        regs = list(ex.map(one, regs))
    (ANALYSIS / "measure.json").write_text(json.dumps(regs, ensure_ascii=False, indent=1))
    for r in regs:
        s = r["studio"]
        fw, fm = r["ffmpeg_wav"], r["ffmpeg_mp3"]
        print(f"{r['wav']}: studio I={s.get('integratedLufs')} TP={s.get('truePeakDb')} "
              f"SP={s.get('samplePeakDb')} LRA={s.get('loudnessRangeLu')} "
              f"monoD={s.get('deltaStereoMonoLu')} | wav ffmpeg I={fw.get('integratedLufs')} "
              f"TP={fw.get('truePeakDb')} LRA={fw.get('loudnessRangeLu')} | "
              f"mp3 I={fm.get('integratedLufs')} TP={fm.get('truePeakDb')} "
              f"precise wav={r.get('wav_tp_precise_db')} mp3={r.get('mp3_tp_precise_db')}")


if __name__ == "__main__":
    main()
