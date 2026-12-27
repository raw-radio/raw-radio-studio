#!/usr/bin/env python3
"""Second-pass: spill transfer metrics & tom balance per region."""
from __future__ import annotations

import json
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy import signal

SESSION = Path("/Users/mac/concerts/concert-19-12-2026-full")
OUT = Path(__file__).resolve().parent
SR = 48000
FILES = {"tom1": "03_tom1.wav", "tom2": "04_tom2.wav", "tom3": "05_tom3.wav",
         "hat_l": "08_hat_l.wav", "hat_r": "09_hat_r.wav", "aux_l": "06_aux_l.wav"}


def db(x):
    return 10.0 * np.log10(np.maximum(x, 1e-15))


def enc_power(x: np.ndarray) -> np.ndarray:
    n = len(x) // 960
    return (x[: n * 960].reshape(n, 960).astype(np.float64) ** 2).mean(axis=1)


def main() -> None:
    notes = json.loads((SESSION / "studio/notes.json").read_text())
    regs = sorted([m for m in notes["markers"] if m["kind"] == "region"],
                  key=lambda m: m["startFrame"])
    sos = signal.butter(4, 4000, btype="highpass", fs=SR, output="sos")
    out = []
    for i, m in enumerate(regs, 1):
        f0, f1 = int(m["startFrame"]), int(m["endFrame"])
        p = {}
        hf = {}
        for ch, fn in FILES.items():
            if ch in ("tom2", "hat_r") and i >= 15:
                continue
            with sf.SoundFile(str(SESSION / "audiofiles" / fn)) as f:
                f.seek(f0)
                x = np.asarray(f.read(f1 - f0, dtype="float32", always_2d=False))
            p[ch] = enc_power(x)
            if ch in ("tom1", "tom2", "tom3", "hat_l", "hat_r"):
                hf[ch] = enc_power(signal.sosfilt(sos, x).astype(np.float32))
            del x
        n = min(len(v) for v in p.values())
        p = {k: v[:n] for k, v in p.items()}
        hf = {k: v[:n] for k, v in hf.items()}
        e1 = p["tom1"]
        ehl = p["hat_l"]
        row = {"id": i, "label": m["label"]}
        # tom1 quiet frames: bottom 30% of tom1 broadband power
        q30 = np.percentile(e1, 30)
        quiet = e1 <= q30
        row["tom1_quiet_frac"] = float(quiet.mean())
        row["quiet_broad_dbfs"] = {k: round(float(db(p[k][quiet].mean())), 1) for k in p}
        row["quiet_hf_dbfs"] = {k: round(float(db(hf[k][quiet].mean())), 1) for k in hf}
        # HF transfer coefficient: tom HF / hat_l HF in tom1-quiet frames (dB)
        row["hf_transfer_db"] = {
            k: round(float(db(hf[k][quiet].mean()) - db(hf["hat_l"][quiet].mean())), 1)
            for k in ("tom1", "tom2", "tom3") if k in hf
        }
        row["quiet_hf_corr_tom1_hatl"] = (round(float(np.corrcoef(
            np.log10(hf["tom1"][quiet] + 1e-15), np.log10(hf["hat_l"][quiet] + 1e-15))[0, 1]), 2)
            if quiet.sum() > 10 else None)
        # hat-only frames: hat_l high AND tom1 low
        hl80 = np.percentile(ehl, 80)
        hat_only = (ehl >= hl80) & quiet
        row["hat_only_frames"] = int(hat_only.sum())
        if hat_only.sum() > 5:
            row["hat_only_dbfs"] = {k: round(float(db(p[k][hat_only].mean())), 1) for k in p}
            row["hat_only_hf_dbfs"] = {k: round(float(db(hf[k][hat_only].mean())), 1) for k in hf}
            row["hat_only_transfer_db"] = {
                k: round(float(db(hf[k][hat_only].mean()) - db(hf["hat_l"][hat_only].mean())), 1)
                for k in ("tom1", "tom2", "tom3") if k in hf
            }
        # tom1 loud frames (top 5%) HF fraction & level
        top1 = e1 >= np.percentile(e1, 95)
        row["tom1_top5_frac_of_energy"] = float(e1[top1].sum() / e1.sum())
        row["tom1_hf_frac_top5_db"] = round(float(db(hf["tom1"][top1].mean()) - db(e1[top1].mean())), 1)
        row["tom1_hf_frac_all_db"] = round(float(db(hf["tom1"].mean()) - db(e1.mean())), 1)
        # tom3 loud frames
        if "tom3" in p:
            e3 = p["tom3"]
            to3 = e3 >= np.percentile(e3, 95)
            row["tom3_top5_frac_of_energy"] = float(e3[to3].sum() / e3.sum())
            row["tom3_rms_95_relative_to_tom1_95"] = round(
                float(db(np.sqrt(e3[to3].mean())) - db(np.sqrt(e1[top1].mean()))), 1)
        # levels ratio
        row["rms_t1_minus_t3_active"] = None
        out.append(row)
        print(f"region {i:02d} done", flush=True)

    (OUT / "drums-metrics2.json").write_text(json.dumps(out, ensure_ascii=False, indent=1))
    print("written drums-metrics2.json")


if __name__ == "__main__":
    main()
