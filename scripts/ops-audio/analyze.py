#!/usr/bin/env python3
"""Streaming per-region analysis of concert-19-12-2026-full (read-only).

O(block) memory; reads each region's 9 channels block-wise (10 s blocks).
Outputs regions-metrics.json + CSV tables.
"""
from __future__ import annotations

import json
import math
import time
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy import signal

ROOT = Path("/Users/mac/concerts/concert-19-12-2026-full")
OUT = Path(__file__).resolve().parent
NOTES = ROOT / "studio" / "notes.json"

CHANNELS = [
    ("bd", "audiofiles/01_bd.wav"),
    ("dro", "audiofiles/02_dro.wav"),
    ("tom1", "audiofiles/03_tom1.wav"),
    ("tom2", "audiofiles/04_tom2.wav"),
    ("tom3", "audiofiles/05_tom3.wav"),
    ("aux_l", "audiofiles/06_aux_l.wav"),
    ("aux_r", "audiofiles/07_aux_r.wav"),
    ("hat_l", "audiofiles/08_hat_l.wav"),
    ("hat_r", "audiofiles/09_hat_r.wav"),
]
ROLES = [c[0] for c in CHANNELS]
SR = 48000
SEG = 4800                    # 100 ms
BLOCK = 100 * SEG             # 10 s
FS = 2147483648.0
CLIP_THRESHOLD = 0.999        # ~ -0.0087 dBFS
NEAR_FULL = 8388606 / 8388608.0  # within 1 LSB of 24-bit full scale

# ITU-R BS.1770-4 K-weighting @ 48 kHz
K_B1 = np.array([1.53512485958697, -2.69169618940638, 1.19839281085285], dtype=np.float64)
K_A1 = np.array([1.0, -1.69065929318241, 0.73248077421585], dtype=np.float64)
K_B2 = np.array([1.0, -2.0, 1.0], dtype=np.float64)
K_A2 = np.array([1.0, -1.99004745483398, 0.99007225036621], dtype=np.float64)


def _db(x: float) -> float:
    return -120.0 if x <= 0 else 20.0 * math.log10(x)


def _lufs(ms: float) -> float:
    return -120.0 if ms <= 0 else -0.691 + 10.0 * math.log10(ms)


def _top_k_update(top: list[tuple[float, int]], absx: np.ndarray, base: int, k: int = 6):
    if len(absx) <= k:
        idx = np.arange(len(absx))
    else:
        idx = np.argpartition(absx, -k)[-k:]
    cand = [(float(absx[i]), base + int(i)) for i in idx if absx[i] > 0]
    merged = top + cand
    merged.sort(key=lambda t: t[0], reverse=True)
    return merged[:k]


def _measure_lag(path_a: str, path_b: str, center: int, length: int, max_lag: int = 480) -> dict:
    """Cross-correlation lag of b relative to a on a short segment around `center`."""
    out = {"lag_samples": None, "lag_corr": None, "seg_start_frame": None, "seg_frames": 0}
    with sf.SoundFile(path_a) as fa, sf.SoundFile(path_b) as fb:
        start = max(0, center - length // 2)
        if start + length > fa.frames:
            start = max(0, fa.frames - length)
        length = min(length, fa.frames - start)
        if length < max_lag * 4:
            return out
        fa.seek(start)
        fb.seek(start)
        a = fa.read(length, dtype="int32").astype(np.float64) / FS
        b = fb.read(length, dtype="int32").astype(np.float64) / FS
    ea = float(np.dot(a, a))
    eb = float(np.dot(b, b))
    if ea <= 0 or eb <= 0:
        return out
    xc = signal.correlate(b, a, mode="full", method="fft")
    mid = len(a) - 1
    lo = max(0, mid - max_lag)
    hi = min(len(xc), mid + max_lag + 1)
    window = xc[lo:hi]
    k = int(np.argmax(np.abs(window)))
    lag = (lo + k) - mid
    corr = float(window[k] / math.sqrt(ea * eb))
    out["lag_samples"] = int(lag)
    out["lag_corr"] = round(corr, 5)
    out["seg_start_frame"] = int(start)
    out["seg_frames"] = int(length)
    return out


def _true_peak(path: str, start_abs: int, end_abs: int, tops: list[tuple[float, int]]) -> tuple[float, float]:
    """4x-oversampled true-peak estimate around top sample peaks.

    `tops` positions are region-relative; shifted by `start_abs` here.
    Returns (tp_linear, tp_dbfs). Falls back to sample peak if no candidates.
    """
    if not tops:
        return 0.0, -120.0
    best = 0.0
    with sf.SoundFile(path) as f:
        for val, rel_pos in tops[:4]:
            pos = start_abs + int(rel_pos)
            a = max(0, pos - 48)
            b = min(f.frames, pos + 48)
            if b - a < 16:
                continue
            f.seek(a)
            x = f.read(b - a, dtype="int32").astype(np.float64) / FS
            y = signal.resample_poly(x, 4, 1)
            # interior only (avoid filter edge)
            pad = 4 * 16
            if len(y) > 2 * pad:
                y = y[pad:-pad]
            best = max(best, float(np.max(np.abs(y))))
    return best, _db(best)


def analyze_region(region: dict) -> dict:
    start = int(region["startFrame"])
    end = int(region["endFrame"])
    n = end - start
    dur = n / SR
    t0 = time.time()
    nc = len(ROLES)
    res: dict = {
        "id": region["id"],
        "label": region["label"],
        "start_sec": region["startSeconds"],
        "end_sec": region["endSeconds"],
        "frames": n,
        "duration_sec": round(dur, 6),
        "channels": {},
        "pairs": {},
        "corr": {},
    }

    s1 = np.zeros(nc, dtype=np.float64)
    s2 = np.zeros(nc, dtype=np.float64)
    sum_xy = np.zeros((nc, nc), dtype=np.float64)
    peak_val = np.zeros(nc, dtype=np.float64)
    peak_pos = np.zeros(nc, dtype=np.int64)
    tops: list[list[tuple[float, int]]] = [[] for _ in range(nc)]
    clip_n = np.zeros(nc, dtype=np.int64)
    near_n = np.zeros(nc, dtype=np.int64)
    clip_runs = np.zeros(nc, dtype=np.int64)
    trailing_run = np.zeros(nc, dtype=np.int64)
    seg_k: list[list[float]] = [[] for _ in range(nc)]     # 100 ms K-weighted mean-square
    seg_p: list[list[float]] = [[] for _ in range(nc)]     # 100 ms plain mean-square
    win_active_pos = np.zeros(nc, dtype=np.int64)           # frame of max 100ms plain ms
    win_active_ms = np.zeros(nc, dtype=np.float64)
    zi1 = [np.zeros(2, dtype=np.float64) for _ in range(nc)]
    zi2 = [np.zeros(2, dtype=np.float64) for _ in range(nc)]

    handles = [sf.SoundFile(str(ROOT / rel)) for _, rel in CHANNELS]
    try:
        for h in handles:
            h.seek(start)
        done = 0
        while done < n:
            take = min(BLOCK, n - done)
            raw = [h.read(take, dtype="int32") for h in handles]
            blen = min(len(x) for x in raw)
            if blen == 0:
                break
            X = np.empty((nc, blen), dtype=np.float32)
            for ci in range(nc):
                xf = raw[ci][:blen].astype(np.float32) / FS
                xf64 = xf.astype(np.float64)
                X[ci] = xf
                s1[ci] += float(xf64.sum())
                s2[ci] += float(np.dot(xf64, xf64))
                ad = np.abs(xf)
                mi = int(np.argmax(ad))
                if ad[mi] > peak_val[ci]:
                    peak_val[ci] = float(ad[mi])
                    peak_pos[ci] = done + mi
                tops[ci] = _top_k_update(tops[ci], ad, done)
                clip_mask = ad >= CLIP_THRESHOLD
                if clip_mask.any():
                    clip_n[ci] += int(clip_mask.sum())
                    padded = np.concatenate(([0], clip_mask.view(np.int8), [0]))
                    d = np.diff(padded)
                    starts = np.where(d == 1)[0]
                    ends = np.where(d == -1)[0]
                    for a0, b0 in zip(starts, ends):
                        run_len = int(b0 - a0) + (int(trailing_run[ci]) if a0 == 0 else 0)
                        if run_len >= 3:
                            clip_runs[ci] += 1
                    if clip_mask[-1]:
                        rev = clip_mask[::-1]
                        trailing_run[ci] = int(blen if rev.all() else np.argmin(rev))
                    else:
                        trailing_run[ci] = 0
                else:
                    trailing_run[ci] = 0
                near_n[ci] += int((ad >= NEAR_FULL).sum())
                nseg = blen // SEG
                if nseg > 0:
                    ys, zi1[ci] = signal.lfilter(K_B1, K_A1, xf64, zi=zi1[ci])
                    ys, zi2[ci] = signal.lfilter(K_B2, K_A2, ys, zi=zi2[ci])
                    ys = ys[: nseg * SEG].reshape(nseg, SEG)
                    ms = np.mean(ys * ys, axis=1)
                    seg_k[ci].extend(ms.tolist())
                    xs = xf64[: nseg * SEG].reshape(nseg, SEG)
                    pms = np.mean(xs * xs, axis=1)
                    seg_p[ci].extend(pms.tolist())
                    j = int(np.argmax(pms))
                    if pms[j] > win_active_ms[ci]:
                        win_active_ms[ci] = float(pms[j])
                        win_active_pos[ci] = done + j * SEG
            G = X @ X.T
            sum_xy += G.astype(np.float64)
            done += blen
    finally:
        for h in handles:
            h.close()

    total_n = max(done, 1)
    mean = s1 / total_n
    exx = sum_xy / total_n
    cov = exx - np.outer(mean, mean)
    std = np.sqrt(np.maximum(np.diag(cov), 0.0))
    corr = np.zeros((nc, nc), dtype=np.float64)
    for i in range(nc):
        for j in range(nc):
            if std[i] > 0 and std[j] > 0:
                corr[i, j] = cov[i, j] / (std[i] * std[j])

    # --- per-channel metrics -------------------------------------------------
    for ci, role in enumerate(ROLES):
        pk = peak_val[ci]
        pk_db = _db(pk)
        p_ms = np.array(seg_p[ci], dtype=np.float64)
        k_ms = np.array(seg_k[ci], dtype=np.float64)
        overall_rms = math.sqrt(s2[ci] / total_n) if total_n else 0.0
        if len(p_ms) > 0:
            p_db = 10.0 * np.log10(np.maximum(p_ms, 1e-24))
            mx_db = float(np.max(p_db)) if len(p_db) else -120.0
            gate_db = max(-70.0, mx_db - 40.0)
            active = p_db > gate_db
            active_ms = float(np.mean(p_ms[active])) if active.any() else 0.0
            active_rms_db = 10.0 * math.log10(active_ms) if active_ms > 0 else -120.0
            # short-term 3 s (30 segments), 0.1 s hop
            st = []
            if len(k_ms) >= 30:
                c = np.convolve(k_ms, np.ones(30) / 30.0, mode="valid")
                st = [_lufs(v) for v in c]
            # 1 s windows for noise floor
            if len(p_ms) >= 10:
                one_s = np.convolve(p_ms, np.ones(10), mode="valid") / 10.0
                one_db = 10.0 * np.log10(np.maximum(one_s, 1e-24))
                floor_db = float(np.percentile(one_db, 10))
                n_quiet = int((one_db <= max(-55.0, mx_db - 35.0)).sum())
            else:
                floor_db = -120.0
                n_quiet = 0
        else:
            active_rms_db = -120.0
            mx_db = -120.0
            st = []
            floor_db = -120.0
            n_quiet = 0
        # LUFS-I gated (400 ms blocks = 4 segments, 75% overlap)
        lufs_i = -120.0
        if len(k_ms) >= 4:
            blocks_ms = np.convolve(k_ms, np.ones(4) / 4.0, mode="valid")
            l_blocks = -0.691 + 10.0 * np.log10(np.maximum(blocks_ms, 1e-24))
            gate1 = l_blocks > -70.0
            if gate1.any():
                abs_ms = float(np.mean(blocks_ms[gate1]))
                rel = _lufs(abs_ms) - 10.0
                gate2 = gate1 & (l_blocks > rel)
                if gate2.any():
                    lufs_i = _lufs(float(np.mean(blocks_ms[gate2])))
        st_med = float(np.percentile(st, 50)) if st else -120.0
        st_p95 = float(np.percentile(st, 95)) if st else -120.0
        st_max = float(max(st)) if st else -120.0
        dead = (pk == 0.0) or (active_rms_db < -60.0)
        tp_lin, tp_db = _true_peak(str(ROOT / dict(CHANNELS)[role]), start, end, tops[ci])
        res["channels"][role] = {
            "peak_dbfs": round(pk_db, 2),
            "peak_time_abs_sec": round((start + int(peak_pos[ci])) / SR, 3),
            "peak_time_rel_sec": round(int(peak_pos[ci]) / SR, 3),
            "tp_est_dbtp": round(tp_db, 2),
            "rms_dbfs": round(_db(overall_rms), 2),
            "rms_active_dbfs": round(active_rms_db, 2),
            "crest_db": round(pk_db - active_rms_db, 2) if active_rms_db > -120 else None,
            "lufs_i": round(lufs_i, 2),
            "lufs_s_med": round(st_med, 2),
            "lufs_s_p95": round(st_p95, 2),
            "lufs_s_max": round(st_max, 2),
            "clip_count": int(clip_n[ci]),
            "clip_pct": round(100.0 * clip_n[ci] / total_n, 4),
            "clip_runs_ge3": int(clip_runs[ci]),
            "near_full_count": int(near_n[ci]),
            "noise_floor_dbfs": round(floor_db, 2),
            "quiet_1s_windows": int(n_quiet),
            "dead": bool(dead),
            "dc_dbfs": round(_db(abs(mean[ci])), 2),
        }

    # --- pairs ---------------------------------------------------------------
    idx = {r: i for i, r in enumerate(ROLES)}

    def pair_metrics(a: str, b: str) -> dict:
        i, j = idx[a], idx[b]
        pa = float(res["channels"][a]["rms_dbfs"])
        pb = float(res["channels"][b]["rms_dbfs"])
        # linear powers (mean square)
        ma = s2[i] / total_n
        mb = s2[j] / total_n
        mab = exx[i, j]
        fold = 0.25 * (ma + mb + 2.0 * mab)
        stereo_avg = 0.5 * (ma + mb)
        mono_loss = 10.0 * math.log10(fold / stereo_avg) if fold > 0 and stereo_avg > 0 else -120.0
        balance = pa - pb  # L - R, dB
        c = float(corr[i, j])
        active_a = not res["channels"][a]["dead"]
        active_b = not res["channels"][b]["dead"]
        # lag on the loudest 10 s segment
        center = start + int(win_active_pos[j if active_b else i])
        lag = _measure_lag(str(ROOT / dict(CHANNELS)[a]), str(ROOT / dict(CHANNELS)[b]),
                           center, min(10 * SR, n)) if (active_a and active_b) else {
            "lag_samples": None, "lag_corr": None, "seg_start_frame": None, "seg_frames": 0}
        return {
            "corr": round(c, 4),
            "balance_db_l_minus_r": round(balance, 2),
            "mono_loss_db": round(mono_loss, 2),
            "fold_rms_dbfs": round(_db(math.sqrt(fold)) if fold > 0 else -120.0, 2),
            "active_a": active_a,
            "active_b": active_b,
            "lag_samples": lag["lag_samples"],
            "lag_corr": lag["lag_corr"],
            "lag_seg_start_sec": round(lag["seg_start_frame"] / SR, 2) if lag["seg_start_frame"] is not None else None,
        }

    res["pairs"]["aux_l/aux_r"] = pair_metrics("aux_l", "aux_r")
    res["pairs"]["hat_l/hat_r"] = pair_metrics("hat_l", "hat_r")
    res["corr"] = {r: {r2: round(float(corr[idx[r], idx[r2]]), 3) for r2 in ROLES} for r in ROLES}
    # active channel summary
    active_roles = [r for r in ROLES if not res["channels"][r]["dead"]]
    res["dead_channels"] = [r for r in ROLES if res["channels"][r]["dead"]]
    # mix proxy: sum of active powers (equal weights, raw recording)
    tot_power = sum((s2[idx[r]] / total_n) for r in active_roles)
    res["mix_proxy_rms_dbfs"] = round(10.0 * math.log10(tot_power) if tot_power > 0 else -120.0, 2)
    res["mix_proxy_peak_dbfs"] = round(max(res["channels"][r]["peak_dbfs"] for r in active_roles) if active_roles else -120.0, 2)
    res["elapsed_s"] = round(time.time() - t0, 1)
    return res


def main() -> None:
    notes = json.loads(NOTES.read_text())
    markers = [m for m in notes["markers"] if m.get("kind") == "region"]
    markers.sort(key=lambda m: m["startFrame"])
    all_res = []
    t0 = time.time()
    for m in markers:
        r = analyze_region(m)
        all_res.append(r)
        ch = r["channels"]
        print(
            f"[{m['id']:2d}] {m['label'][:42]:42s} dur={r['duration_sec']:6.1f}s "
            f"mix_proxy={r['mix_proxy_rms_dbfs']:6.1f} peak={r['mix_proxy_peak_dbfs']:5.1f} "
            f"auxcorr={r['pairs']['aux_l/aux_r']['corr']:+.2f} "
            f"hatcorr={r['pairs']['hat_l/hat_r']['corr']:+.2f} dead={','.join(r['dead_channels']) or '-'} "
            f"({r['elapsed_s']}s)",
            flush=True,
        )
    (OUT / "regions-metrics.json").write_text(json.dumps(all_res, ensure_ascii=False, indent=1))
    print(f"total {time.time() - t0:.1f}s")


if __name__ == "__main__":
    main()
