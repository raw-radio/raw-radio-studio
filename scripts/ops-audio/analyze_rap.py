#!/usr/bin/env python3
"""Read-only diagnostics for rap-061226-* sessions (24 regions): mic + room_l/room_r.

Outputs metrics.json (per region/channel + room analysis) and prints compact tables.
"""
from __future__ import annotations

import glob
import json
import math
import os
import socket
import sys
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy import signal

CONCERTS = Path("/Users/mac/concerts")
OUT = Path(__file__).resolve().parent
SR = 48000

BANDS = [(0, 60), (60, 120), (120, 200), (200, 350), (350, 500), (500, 800), (800, 1200),
         (1200, 2000), (2000, 3000), (3000, 5000), (5000, 7000), (7000, 9000), (9000, 12000),
         (12000, 16000), (16000, 24000)]
BAND_NAMES = [f"{a}-{b}" for a, b in BANDS]


def db(x, eps=1e-15):
    return 10.0 * np.log10(np.maximum(x, eps))


def lufs_mono(x: np.ndarray) -> float | None:
    """BS.1770-4 integrated loudness for mono (K-weighting + gating)."""
    if len(x) < 19200:
        return None
    # stage1 high-shelf, stage2 RLB highpass (coefficients for 48 kHz)
    b1 = [1.53512485958697, -2.69169618940638, 1.19839281085285]
    a1 = [1.0, -1.69065929318241, 0.73248077421585]
    b2 = [1.0, -2.0, 1.0]
    a2 = [1.0, -1.99004745483398, 0.99007225036621]
    y = signal.lfilter(b1, a1, x.astype(np.float64))
    y = signal.lfilter(b2, a2, y)
    block = 19200
    hop = 4800
    n = (len(y) - block) // hop + 1
    if n <= 0:
        return None
    # mean square per block
    c = np.concatenate([[0.0], np.cumsum(y * y)])
    starts = np.arange(n) * hop
    ms = (c[starts + block] - c[starts]) / block
    l = -0.691 + 10.0 * np.log10(np.maximum(ms, 1e-15))
    abs_gate = l > -70.0
    if not abs_gate.any():
        return None
    rel_thresh = -0.691 + 10.0 * np.log10(np.mean(ms[abs_gate])) - 10.0
    use = abs_gate & (l > rel_thresh)
    if not use.any():
        return None
    return float(-0.691 + 10.0 * np.log10(np.mean(ms[use])))


def lufs_stereo(l: np.ndarray, r: np.ndarray) -> float | None:
    if len(l) < 19200:
        return None
    b1 = [1.53512485958697, -2.69169618940638, 1.19839281085285]
    a1 = [1.0, -1.69065929318241, 0.73248077421585]
    b2 = [1.0, -2.0, 1.0]
    a2 = [1.0, -1.99004745483398, 0.99007225036621]
    block, hop = 19200, 4800
    ms = None
    for x in (l, r):
        y = signal.lfilter(b2, a2, signal.lfilter(b1, a1, x.astype(np.float64)))
        c = np.concatenate([[0.0], np.cumsum(y * y)])
        n = (len(y) - block) // hop + 1
        if n <= 0:
            return None
        starts = np.arange(n) * hop
        m = (c[starts + block] - c[starts]) / block
        ms = m if ms is None else ms + m
    lum = -0.691 + 10.0 * np.log10(np.maximum(ms, 1e-15))
    ag = lum > -70.0
    if not ag.any():
        return None
    rel = -0.691 + 10.0 * np.log10(np.mean(ms[ag])) - 10.0
    use = ag & (lum > rel)
    if not use.any():
        return None
    return float(-0.691 + 10.0 * np.log10(np.mean(ms[use])))


def lra_approx(x: np.ndarray) -> float | None:
    """Approximate LRA: short-term (3 s, 1 s hop) loudness range (10th-95th pct)."""
    if len(x) < 3 * SR:
        return None
    b1 = [1.53512485958697, -2.69169618940638, 1.19839281085285]
    a1 = [1.0, -1.69065929318241, 0.73248077421585]
    b2 = [1.0, -2.0, 1.0]
    a2 = [1.0, -1.99004745483398, 0.99007225036621]
    y = signal.lfilter(b2, a2, signal.lfilter(b1, a1, x.astype(np.float64)))
    c = np.concatenate([[0.0], np.cumsum(y * y)])
    block, hop = 3 * SR, SR
    n = (len(y) - block) // hop + 1
    if n < 2:
        return None
    starts = np.arange(n) * hop
    ms = (c[starts + block] - c[starts]) / block
    l = -0.691 + 10.0 * np.log10(np.maximum(ms, 1e-15))
    keep = l[l > -70.0]
    if len(keep) < 2:
        return None
    return float(np.percentile(keep, 95) - np.percentile(keep, 10))


def rms_series(x: np.ndarray, win: int) -> np.ndarray:
    n = len(x) // win
    if n == 0:
        return np.array([])
    return np.sqrt((x[: n * win].reshape(n, win).astype(np.float64) ** 2).mean(axis=1))


def spectral(x: np.ndarray) -> dict:
    nseg = min(16384, len(x))
    if nseg < 512:
        return {}
    f, pxx = signal.welch(x, fs=SR, nperseg=nseg, noverlap=nseg // 2, window="hann", detrend=False)
    tot = pxx.sum() + 1e-30
    bands = []
    for lo, hi in BANDS:
        m = (f >= lo) & (f < hi)
        bands.append(float(pxx[m].sum() / tot))
    centroid = float((f * pxx).sum() / tot)
    cum = np.cumsum(pxx) / tot
    roll95 = float(f[np.searchsorted(cum, 0.95)])
    flatness = float(np.exp(np.mean(np.log(pxx[1:] + 1e-30))) / (np.mean(pxx[1:]) + 1e-30))
    return {"bands_db": [round(float(10 * math.log10(max(b, 1e-12))), 1) for b in bands],
            "centroid_hz": round(centroid, 1), "rolloff95_hz": round(roll95, 1),
            "flatness": round(flatness, 4)}


def env20(x: np.ndarray) -> np.ndarray:
    n = len(x) // 960
    return (x[: n * 960].reshape(n, 960).astype(np.float64) ** 2).mean(axis=1)


def env_corr(a, b):
    n = min(len(a), len(b))
    if n < 20:
        return None
    la = np.log10(a[:n] + 1e-12)
    lb = np.log10(b[:n] + 1e-12)
    if la.std() < 1e-9 or lb.std() < 1e-9:
        return None
    return float(np.corrcoef(la, lb)[0, 1])


def xcorr_wave(a, b, max_lag=4800):
    n = min(len(a), len(b), 48000 * 40)
    a = a[:n].astype(np.float64)
    b = b[:n].astype(np.float64)
    a = a - a.mean()
    b = b - b.mean()
    if a.std() < 1e-12 or b.std() < 1e-12:
        return None, None
    c = signal.correlate(a, b, mode="full", method="fft")
    lags = signal.correlation_lags(len(a), len(b), mode="full")
    mask = np.abs(lags) <= max_lag
    c = c[mask]
    lags = lags[mask]
    norm = np.sqrt((a * a).sum() * (b * b).sum()) + 1e-30
    c = c / norm
    i = int(np.argmax(np.abs(c)))
    return float(c[i]), int(lags[i])


def tempo_autocorr(env: np.ndarray, sr_frame=50.0, lo_bpm=60, hi_bpm=200):
    """Autocorrelation of onset envelope (50 fps frames) for tempo estimate."""
    if len(env) < 400:
        return None
    e = np.log10(env + 1e-12)
    # onset strength = positive difference, smoothed slightly
    oe = np.maximum(0.0, np.diff(e, prepend=e[0]))
    oe = oe - oe.mean()
    if oe.std() < 1e-9:
        return None
    ac = signal.correlate(oe, oe, mode="full")[len(oe) - 1:]
    ac = ac / (ac[0] + 1e-30)
    min_lag = int(round(sr_frame * 60.0 / hi_bpm))
    max_lag = int(round(sr_frame * 60.0 / lo_bpm))
    if max_lag >= len(ac):
        max_lag = len(ac) - 1
    if min_lag >= max_lag:
        return None
    seg = ac[min_lag:max_lag]
    i = int(np.argmax(seg))
    best = float(seg[i])
    lag = min_lag + i
    bpm = 60.0 * sr_frame / lag
    # harmonic check: peak at 2*lag
    harm = float(ac[min(len(ac) - 1, 2 * lag)]) if 2 * lag < len(ac) else None
    return {"bpm": round(bpm, 1), "ac_peak": round(best, 3), "ac_2x": None if harm is None else round(harm, 3)}


def analyze_region(slug: str, reg: dict, reg_no: int) -> dict:
    d = CONCERTS / slug
    f0, f1 = int(reg["startFrame"]), int(reg["endFrame"])
    n = f1 - f0
    ch = {}
    for role, fn in (("mic", "01_mic.wav"), ("room_l", "02_room_l.wav"), ("room_r", "03_room_r.wav")):
        with sf.SoundFile(str(d / "audiofiles" / fn)) as f:
            f.seek(f0)
            x = np.asarray(f.read(n, dtype="float32", always_2d=False), dtype=np.float32)
        ch[role] = x

    out = {"session": slug, "region_id": reg.get("id"), "region_no": reg_no, "label": reg.get("label"),
           "start_s": round(f0 / SR, 3), "end_s": round(f1 / SR, 3), "dur_s": round(n / SR, 2)}
    sos4k = signal.butter(4, 4000, btype="highpass", fs=SR, output="sos")
    sos300 = signal.butter(4, 300, btype="highpass", fs=SR, output="sos")

    # MIC metrics
    mic = ch["mic"]
    power = float(np.mean(mic.astype(np.float64) ** 2))
    peak = float(np.max(np.abs(mic)))
    r50 = rms_series(mic, 2400)  # 50 ms
    r100 = rms_series(mic, 4800)
    r50db = 20 * np.log10(np.maximum(r50, 1e-9))
    peak_abs = np.abs(mic)
    clipped = int((peak_abs >= 0.999).sum())
    nearfull = int((peak_abs >= 0.98).sum())
    dc = float(np.mean(mic))
    # noise floor: 10th pct of 50ms rms
    nf = float(np.percentile(r50db, 10))
    # VAD threshold: max(nf + 8 dB, max - 28 dB)
    thr = max(nf + 8.0, float(r50db.max()) - 28.0)
    speech = r50db > thr
    sp_frac = float(speech.mean())
    sp_rms = float(np.sqrt(np.mean(10 ** (r50db[speech] / 10.0)))) if speech.any() else 0.0
    # pauses (runs of not speech), longest in s
    longest = 0
    cur = 0
    pauses = 0
    prev_speech = False
    for v in speech:
        if not v:
            cur += 1
        else:
            if cur > 0:
                pauses += 1
                longest = max(longest, cur)
            cur = 0
            prev_speech = True
    if cur > 0:
        pauses += 1
        longest = max(longest, cur)
    mic_spec_all = spectral(mic)
    # spectrum on speech parts only (concatenate speech frames)
    sp_idx = np.repeat(speech, 2400)
    if len(sp_idx) < len(mic):
        sp_idx = np.concatenate([sp_idx, np.zeros(len(mic) - len(sp_idx), bool)])
    sp_idx = sp_idx[: len(mic)]
    mic_speech = mic[sp_idx] if sp_idx.sum() > 4800 else mic
    mic_spec_sp = spectral(mic_speech)
    m_hf = signal.sosfilt(sos4k, mic)
    m_hf_env = env20(m_hf)
    # sibilance: 5-9 k vs 1-5k on speech
    f, pxx = signal.welch(mic_speech, fs=SR, nperseg=min(16384, len(mic_speech)), noverlap=4096)
    def bandpow(lo, hi):
        m = (f >= lo) & (f < hi)
        return float(pxx[m].sum())
    tot_sp = float(pxx.sum()) + 1e-30
    sib = {
        "e_5_9k_db_rel": round(10 * math.log10(bandpow(5000, 9000) / tot_sp + 1e-12), 1),
        "e_5_9k_vs_1_5k_db": round(10 * math.log10((bandpow(5000, 9000) + 1e-30) / (bandpow(1000, 5000) + 1e-30)), 1),
        "e_9_12k_db_rel": round(10 * math.log10(bandpow(9000, 12000) / tot_sp + 1e-12), 1),
    }
    ch["mic"] = {
        "rms_dbfs": round(float(db(power)), 2),
        "rms_active_dbfs": round(float(20 * math.log10(max(sp_rms, 1e-9))), 2),
        "peak_dbfs": round(float(20 * math.log10(max(peak, 1e-9))), 2),
        "crest_db": round(float(20 * math.log10(max(peak, 1e-9)) - db(power)), 2),
        "lufs_i": None if lufs_mono(mic) is None else round(lufs_mono(mic), 2),
        "lra": None if lra_approx(mic) is None else round(lra_approx(mic), 2),
        "clipped_samples": clipped, "nearfull_samples": nearfull,
        "dc": round(dc, 6),
        "noise_floor_dbfs": round(nf, 1),
        "vad_thr_dbfs": round(thr, 1),
        "vad_speech_frac": round(sp_frac, 3),
        "vad_pause_count": pauses,
        "vad_longest_pause_s": round(longest * 0.05, 2),
        "spec_all": mic_spec_all, "spec_speech": mic_spec_sp, "sibilance": sib,
        "hf_env": m_hf_env, "env20": env20(mic),
    }

    # ROOM metrics
    room = {}
    for role in ("room_l", "room_r"):
        x = ch[role]
        power = float(np.mean(x.astype(np.float64) ** 2))
        peak = float(np.max(np.abs(x)))
        rr50 = rms_series(x, 2400)
        rrdb = 20 * np.log10(np.maximum(rr50, 1e-9))
        room[role] = {
            "rms_dbfs": round(float(db(power)), 2),
            "peak_dbfs": round(float(20 * np.log10(max(peak, 1e-9))), 2),
            "crest_db": round(float(20 * np.log10(max(peak, 1e-9)) - db(power)), 2),
            "lufs_i_ch": None if lufs_mono(x) is None else round(lufs_mono(x), 2),
            "clipped_samples": int((np.abs(x) >= 0.999).sum()),
            "dc": round(float(np.mean(x)), 6),
            "noise_floor_dbfs": round(float(np.percentile(rrdb, 10)), 1),
            "env20": env20(x),
            "spec_all": spectral(x),
        }
    rl, rr = ch["room_l"], ch["room_r"]
    room_lufs = lufs_stereo(rl, rr)
    room_lra = lra_approx((rl.astype(np.float64) + rr) * 0.5)
    corr_lr = float(np.corrcoef(rl, rr)[0, 1]) if rl.std() > 0 and rr.std() > 0 else None
    # HF correlation L/R
    hfl = signal.sosfilt(sos4k, rl)
    hfr = signal.sosfilt(sos4k, rr)
    corr_lr_hf = float(np.corrcoef(hfl, hfr)[0, 1]) if hfl.std() > 0 and hfr.std() > 0 else None
    mid = (rl.astype(np.float64) + rr) / 2.0
    side = (rl.astype(np.float64) - rr) / 2.0
    ms_ratio = float(db(np.mean(side * side)) - db(np.mean(mid * mid)))
    lr_balance = float(db(np.mean(rl.astype(np.float64) ** 2)) - db(np.mean(rr.astype(np.float64) ** 2)))
    # room envelopes
    e_mic = ch["mic"]["env20"]
    e_rl = room["room_l"]["env20"]
    e_rr = room["room_r"]["env20"]
    e_room_mid = env20(mid.astype(np.float32))
    e_room = e_room_mid
    # room during mic pauses vs speech
    n_fr = min(len(e_mic), len(e_room))
    speech_fr = np.repeat(speech, 2)[: n_fr]
    if len(speech_fr) < n_fr:
        speech_fr = np.concatenate([speech_fr, np.zeros(n_fr - len(speech_fr), bool)])
    room_during_speech = float(db(e_room[speech_fr].mean())) if speech_fr.any() else None
    room_during_pause = float(db(e_room[~speech_fr].mean())) if (~speech_fr).any() else None
    # room HF envelope & correlation with mic HF
    hf_room = signal.sosfilt(sos4k, mid.astype(np.float32))
    e_hf_room = env20(hf_room)
    # waveform correlation (bleed test) mic vs room channels (40 s chunk)
    xc_l = xcorr_wave(mic, rl)
    xc_r = xcorr_wave(mic, rr)
    # tempo / rhythm: midpoint (mono) & bands
    midf = mid.astype(np.float32)
    # onset env for tempo at 50 fps (use 20ms env -> diff)
    tempo_all = tempo_autocorr(e_room, 50.0)
    # low band (kick/bass 40-150) and high band (4-10k hat) envelopes for rhythm
    sos_low = signal.butter(4, [40, 150], btype="bandpass", fs=SR, output="sos")
    sos_high = signal.butter(4, [4000, 10000], btype="bandpass", fs=SR, output="sos")
    e_low = env20(signal.sosfilt(sos_low, midf))
    e_high = env20(signal.sosfilt(sos_high, midf))
    tempo_low = tempo_autocorr(e_low, 50.0)
    tempo_high = tempo_autocorr(e_high, 50.0)
    # room spectral: overall & during mic pauses
    room_spec = spectral(midx := mid.astype(np.float32))
    # music tonalness: pitch salience (autocorrelation of low band) -- just flatness already in spectral
    room.update({
        "lufs_stereo": None if room_lufs is None else round(room_lufs, 2),
        "lra_mid": None if room_lra is None else round(room_lra, 2),
        "corr_lr": None if corr_lr is None else round(corr_lr, 3),
        "corr_lr_hf": None if corr_lr_hf is None else round(corr_lr_hf, 3),
        "mid_side_db": round(ms_ratio, 1),
        "l_r_balance_db": round(lr_balance, 2),
        "spec_mid": room_spec,
        "corr_env_room_mic": round(env_corr(e_room, e_mic), 3) if env_corr(e_room, e_mic) is not None else None,
        "corr_hf_room_mic": round(env_corr(e_hf_room, m_hf_env), 3) if env_corr(e_hf_room, m_hf_env) is not None else None,
        "corr_env_lr": round(env_corr(e_rl, e_rr), 3) if env_corr(e_rl, e_rr) is not None else None,
        "room_during_speech_dbfs": None if room_during_speech is None else round(room_during_speech, 2),
        "room_during_pause_dbfs": None if room_during_pause is None else round(room_during_pause, 2),
        "pause_vs_speech_db": None if (room_during_pause is None or room_during_speech is None) else round(room_during_pause - room_during_speech, 2),
        "xcorr_mic_room_l": None if xc_l[0] is None else {"r": round(xc_l[0], 4), "lag_samples": xc_l[1]},
        "xcorr_mic_room_r": None if xc_r[0] is None else {"r": round(xc_r[0], 4), "lag_samples": xc_r[1]},
        "tempo_all": tempo_all, "tempo_low": tempo_low, "tempo_high": tempo_high,
        "low_band_db": round(float(db(np.mean(e_low))), 2),
        "high_band_db": round(float(db(np.mean(e_high))), 2),
    })

    # MIC vs room loudness
    out["mic"] = ch["mic"]
    out["room"] = room
    out["mic_minus_room_lufs"] = None
    if ch["mic"]["lufs_i"] is not None and room_lufs is not None:
        out["mic_minus_room_lufs"] = round(ch["mic"]["lufs_i"] - room_lufs, 2)
    # drop big arrays before serialisation
    out["mic"].pop("env20", None)
    out["mic"].pop("hf_env", None)
    for k in ("room_l", "room_r"):
        room[k].pop("env20", None)
    return out


def main() -> None:
    sessions = sorted(glob.glob(str(CONCERTS / "rap-061226-*")))
    results = []
    for sd in sessions:
        slug = os.path.basename(sd)
        notes_p = Path(sd) / "studio" / "notes.json"
        if not notes_p.exists():
            continue
        notes = json.loads(notes_p.read_text())
        regs = [m for m in notes.get("markers", []) if m.get("kind") == "region"]
        regs.sort(key=lambda m: m["startFrame"])
        for i, reg in enumerate(regs, 1):
            r = analyze_region(slug, reg, i)
            results.append(r)
            print(f"{slug} R{i}: dur={r['dur_s']}s mic LUFS={r['mic']['lufs_i']} peak={r['mic']['peak_dbfs']} "
                  f"clip={r['mic']['clipped_samples']} vad={r['mic']['vad_speech_frac']} "
                  f"room LUFS={r['room']['lufs_stereo']} corr={r['room']['corr_lr']} "
                  f"tempo={r['room']['tempo_all']} mic-env-corr={r['room']['corr_env_room_mic']} "
                  f"pause-speech={r['room']['pause_vs_speech_db']} xcorr={r['room']['xcorr_mic_room_l']}",
                  flush=True)
    (OUT / "metrics.json").write_text(json.dumps(results, ensure_ascii=False, indent=1))
    print("done", len(results), "regions")


if __name__ == "__main__":
    main()
