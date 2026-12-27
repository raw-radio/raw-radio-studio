#!/usr/bin/env python3
"""Deeper room_l/room_r analysis: beat/music vs room/bleed; rhythm; vocal coherence; stereo."""
from __future__ import annotations

import json
import math
import os
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy import signal

import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
from analyze_rap import lufs_mono, lufs_stereo, rms_series, spectral, BANDS  # noqa: E402

CONCERTS = Path("/Users/mac/concerts")
OUT = Path(__file__).resolve().parent
SR = 48000


def db(x, eps=1e-15):
    return 10.0 * np.log10(np.maximum(x, eps))


def frames_pow(x: np.ndarray, win: int, hop: int) -> np.ndarray:
    n = max(0, (len(x) - win) // hop + 1)
    if n <= 0:
        return np.array([])
    out = np.empty(n, dtype=np.float64)
    for i in range(n):
        s = i * hop
        seg = x[s:s + win]
        out[i] = float(np.mean(seg.astype(np.float64) ** 2))
    return out


def onset_env(x: np.ndarray, band=None) -> np.ndarray:
    """Spectral-flux-like onset envelope at 100 fps (10 ms hop)."""
    if band is not None:
        sos = signal.butter(4, band, btype="bandpass", fs=SR, output="sos")
        x = signal.sosfilt(sos, x)
    win = 1024
    hop = 480
    n = max(0, (len(x) - win) // hop + 1)
    if n < 10:
        return np.array([])
    # magnitude spectrum energy in frames
    e = np.empty(n)
    for i in range(n):
        seg = x[i * hop:i * hop + win].astype(np.float64) * np.hanning(win)
        S = np.abs(np.fft.rfft(seg)) ** 2
        e[i] = S.sum()
    le = np.log10(e + 1e-12)
    oe = np.maximum(0.0, np.diff(le, prepend=le[0]))
    return oe


def tempo_from_onset(oe: np.ndarray, fps=100.0, lo_bpm=55, hi_bpm=200, max_lag_s=4.0):
    if len(oe) < int(fps * 3):
        return None
    o = oe - oe.mean()
    if o.std() < 1e-9:
        return None
    # autocorrelation via FFT
    n = len(o)
    nfft = 1 << int(np.ceil(np.log2(2 * n)))
    F = np.fft.rfft(o, nfft)
    ac = np.fft.irfft(F * np.conj(F), nfft)[:n]
    ac = ac / (ac[0] + 1e-30)
    min_lag = int(round(fps * 60.0 / hi_bpm))
    max_lag = min(int(round(fps * 60.0 / lo_bpm)), len(ac) - 1)
    seg = ac[min_lag:max_lag + 1]
    if len(seg) < 3:
        return None
    # pick top peaks
    peaks = []
    for i in range(1, len(seg) - 1):
        if seg[i] > seg[i - 1] and seg[i] >= seg[i + 1] and seg[i] > 0.02:
            peaks.append((float(seg[i]), min_lag + i))
    peaks.sort(reverse=True)
    top = []
    for v, lag in peaks[:5]:
        bpm = 60.0 * fps / lag
        # check 2x lag strength
        h = float(ac[2 * lag]) if 2 * lag < len(ac) else None
        top.append({"ac": round(v, 3), "bpm": round(bpm, 1), "ac_2x": None if h is None else round(h, 3)})
    # best in typical 70-180 range
    return {"peaks": top, "max_lag_ac": round(float(seg.max()), 3)}


def main() -> None:
    sessions = sorted(CONCERTS.glob("rap-061226-*"))
    metrics = {f"{r['session']}|R{r['region_no']}": r for r in json.loads((OUT / "metrics.json").read_text())}
    out = []
    sos4k = signal.butter(4, 4000, btype="highpass", fs=SR, output="sos")
    for sd in sessions:
        slug = sd.name
        notes_p = sd / "studio" / "notes.json"
        if not notes_p.exists():
            continue
        regs = [m for m in json.loads(notes_p.read_text()).get("markers", []) if m.get("kind") == "region"]
        regs.sort(key=lambda m: m["startFrame"])
        for ri, reg in enumerate(regs, 1):
            f0, f1 = int(reg["startFrame"]), int(reg["endFrame"])
            n = f1 - f0
            data = {}
            for role, fn in (("mic", "01_mic.wav"), ("room_l", "02_room_l.wav"), ("room_r", "03_room_r.wav")):
                with sf.SoundFile(str(sd / "audiofiles" / fn)) as f:
                    f.seek(f0)
                    data[role] = np.asarray(f.read(n, dtype="float32", always_2d=False), dtype=np.float32)
            mic, rl, rr = data["mic"], data["room_l"], data["room_r"]
            mid = (rl.astype(np.float64) + rr) / 2.0
            side = (rl.astype(np.float64) - rr) / 2.0
            rec: dict = {"session": slug, "region_no": ri, "dur_s": round(n / SR, 1)}

            # --- VAD speech mask from mic (50ms) ---
            r50 = rms_series(mic, 2400)
            r50db = 20 * np.log10(np.maximum(r50, 1e-9))
            nf = float(np.percentile(r50db, 10))
            thr = max(nf + 8.0, float(r50db.max()) - 28.0)
            speech = r50db > thr
            rec["vad_frac"] = round(float(speech.mean()), 3)

            # --- room energy during speech/pause per band ---
            def band_env(x, lo, hi):
                sos = signal.butter(4, [lo, hi], btype="bandpass", fs=SR, output="sos")
                y = signal.sosfilt(sos, x)
                return rms_series(y, 2400) ** 2  # 50ms power

            band_defs = [(40, 150), (150, 400), (400, 1000), (1000, 4000), (4000, 8000), (8000, 14000)]
            n_fr = len(speech)
            speech_fr = speech[:n_fr]
            # align band envelopes length
            band_stats = {}
            for lo, hi in band_defs:
                e = band_env(mid.astype(np.float32), lo, hi)
                m = min(len(e), n_fr)
                es = e[:m]
                sp = speech_fr[:m]
                # require minimum frames
                if sp.sum() > 5 and (~sp).sum() > 5:
                    lv_sp = float(db(es[sp].mean()))
                    lv_pa = float(db(es[~sp].mean()))
                    band_stats[f"{lo}-{hi}"] = {"speech_db": round(lv_sp, 1), "pause_db": round(lv_pa, 1),
                                                 "diff_db": round(lv_sp - lv_pa, 1)}
                else:
                    band_stats[f"{lo}-{hi}"] = None
            rec["room_band_speech_pause"] = band_stats

            # --- vocal coherence mic -> room_mid (300-3000 Hz) via cross-spectrum ---
            sosv = signal.butter(4, [300, 3000], btype="bandpass", fs=SR, output="sos")
            m_v = signal.sosfilt(sosv, mic.astype(np.float32))
            r_v = signal.sosfilt(sosv, mid.astype(np.float32))
            nseg = 8192
            hop = 4096
            nsegc = min(n_fr := (len(mic) - nseg) // hop + 1, 4000)
            if nsegc > 4:
                # average cross spectrum over evenly sampled segments
                idxs = np.linspace(0, nsegc - 1, min(nsegc, 1500)).astype(int)
                w = np.hanning(nseg)
                S_mm = np.zeros(nseg // 2 + 1)
                S_rr = np.zeros(nseg // 2 + 1)
                S_mr = np.zeros(nseg // 2 + 1, dtype=complex)
                for i in idxs:
                    s = i * hop
                    M = np.fft.rfft(m_v[s:s + nseg] * w)
                    R = np.fft.rfft(r_v[s:s + nseg] * w)
                    S_mm += np.abs(M) ** 2
                    S_rr += np.abs(R) ** 2
                    S_mr += M * np.conj(R)
                coh = (np.abs(S_mr) ** 2) / (S_mm * S_rr + 1e-30)
                f = np.fft.rfftfreq(nseg, 1 / SR)
                msk = (f >= 300) & (f <= 3000)
                rec["coherence_mic_room_300_3k"] = round(float(np.average(coh[msk], weights=S_mm[msk] + 1e-30)), 3)
                # band coherence
                rec["coherence_bands"] = {}
                for lo, hi in [(150, 400), (400, 1000), (1000, 2500), (2500, 5000), (5000, 10000)]:
                    mm = (f >= lo) & (f < hi)
                    rec["coherence_bands"][f"{lo}-{hi}"] = round(float(np.average(coh[mm], weights=S_mm[mm] + 1e-30)), 3)
                # estimate bleed transfer in 400-2500 Hz: ratio of coherent part power to mic power
                mm = (f >= 400) & (f <= 2500)
                H = S_mr[mm] / (S_mm[mm] + 1e-30)
                coh_energy = float(np.sum(coh[mm] * S_mm[mm]))
                tot_mic = float(np.sum(S_mm[mm])) + 1e-30
                tot_room = float(np.sum(S_rr[mm])) + 1e-30
                rec["bleed_share_of_room_400_2500_db"] = round(float(db(coh_energy / tot_room)), 1)
                rec["bleed_gain_mic_to_room_db"] = round(float(db(coh_energy / tot_mic)), 1)
                rec["room_vs_mic_400_2500_db"] = round(float(db(tot_room / tot_mic)), 1)

            # --- rhythm / tempo on room mid / low / high / vocal-band ---
            rhythm = {}
            # compute onset envs at 20ms frames using band-limited energy differences (faster & robust)
            def env_at(x, lo, hi, win=960):
                if lo is None:
                    y = x
                else:
                    sos = signal.butter(4, [lo, hi], btype="bandpass", fs=SR, output="sos")
                    y = signal.sosfilt(sos, x)
                nwin = len(y) // win
                p = (y[: nwin * win].reshape(nwin, win).astype(np.float64) ** 2).mean(axis=1)
                return p

            for name, lo, hi in [("full", None, None), ("low", 40, 150), ("mid", 200, 2000),
                                 ("high", 4000, 12000), ("vocal", 300, 3000)]:
                e = env_at(mid.astype(np.float32), lo, hi, 960)  # 20 ms -> 50 fps
                le = np.log10(e + 1e-12)
                oe = np.maximum(0.0, np.diff(le, prepend=le[0]))
                t = tempo_from_onset(oe, fps=50.0)
                if t:
                    rhythm[name] = t
            rec["rhythm"] = rhythm

            # --- onsets density & beat strength ---
            # high-band (snare/hat) onset peaks per second
            eh = env_at(mid.astype(np.float32), 2000, 10000, 480)  # 10ms -> 100 fps
            leh = np.log10(eh + 1e-12)
            oh = np.maximum(0.0, np.diff(leh, prepend=leh[0]))
            thr_o = float(np.percentile(oh, 98))
            if thr_o > 0:
                on = oh > max(thr_o, 0.05)
                # count runs
                runs = int(np.sum(on[1:] & ~on[:-1]))
                rec["hf_onset_rate_hz"] = round(runs / (len(eh) * 0.01), 2)

            # --- stereo analysis ---
            rec["stereo"] = {
                "corr_full": round(float(np.corrcoef(rl, rr)[0, 1]), 3),
                "mid_rms_db": round(float(db(np.mean(mid ** 2))), 1),
                "side_rms_db": round(float(db(np.mean(side ** 2))), 1),
                "side_minus_mid_db": round(float(db(np.mean(side ** 2)) - db(np.mean(mid ** 2))), 1),
            }
            # band-specific L/R corr and side/mid
            for lo, hi in [(40, 150), (150, 1000), (1000, 4000), (4000, 12000)]:
                sos = signal.butter(4, [lo, hi], btype="bandpass", fs=SR, output="sos")
                l_b = signal.sosfilt(sos, rl.astype(np.float32))
                r_b = signal.sosfilt(sos, rr.astype(np.float32))
                c = float(np.corrcoef(l_b, r_b)[0, 1]) if l_b.std() > 0 and r_b.std() > 0 else None
                m_b = (l_b.astype(np.float64) + r_b) / 2
                s_b = (l_b.astype(np.float64) - r_b) / 2
                rec["stereo"][f"band_{lo}_{hi}"] = {
                    "corr": None if c is None else round(c, 3),
                    "side_mid_db": round(float(db(np.mean(s_b ** 2)) - db(np.mean(m_b ** 2))), 1),
                }

            # --- spectrum detail & hum ---
            sp = spectral(mid.astype(np.float32))
            rec["spec_mid"] = sp
            f, pxx = signal.welch(mid.astype(np.float32), fs=SR, nperseg=min(32768, len(mid)), noverlap=8192)
            # top spectral peaks (prominence)
            idx = np.argsort(pxx)[-400:]
            peaks = []
            for i in sorted(idx):
                if 0 < i < len(pxx) - 1 and pxx[i] > pxx[i - 1] and pxx[i] >= pxx[i + 1]:
                    peaks.append((float(f[i]), float(db(pxx[i]))))
            peaks.sort(key=lambda t: -t[1])
            rec["spectral_peaks_hz_db"] = [[round(fr, 1), round(v, 1)] for fr, v in peaks[:10]]
            # energy at 50/60 Hz and harmonic
            def e_at(fr, tol=2.0):
                m = (f >= fr - tol) & (f <= fr + tol)
                return float(pxx[m].sum())
            tot = float(pxx.sum()) + 1e-30
            rec["hum_50_60_pct"] = round(float(100 * (e_at(50) + e_at(60)) / tot), 2)

            # --- microm metrics for voice design ---
            # F0 estimate via FFT autocorr on voiced frames (~85 ms), sampled every 50 ms
            hop_f0 = 2400  # 50 ms hop
            win_f0 = 4096
            f0s = []
            nfft = 8192
            frames = range(0, max(0, len(mic) - win_f0), hop_f0)
            # cap number of frames for speed (uniform stride)
            frames = list(frames)
            if len(frames) > 600:
                idxs = np.linspace(0, len(frames) - 1, 600).astype(int)
                frames = [frames[i] for i in idxs]
            for s in frames:
                seg = mic[s:s + win_f0].astype(np.float64)
                if np.sqrt(np.mean(seg ** 2)) < 10 ** ((nf + 10) / 20):
                    continue
                seg = seg - seg.mean()
                F = np.fft.rfft(seg, nfft)
                ac = np.fft.irfft(F * np.conj(F), nfft)[:win_f0]
                ac = ac / (ac[0] + 1e-30)
                lo_lag = int(SR / 350)
                hi_lag = int(SR / 60)
                if hi_lag >= len(ac):
                    continue
                k = lo_lag + int(np.argmax(ac[lo_lag:hi_lag]))
                v = float(ac[k])
                if v > 0.45:
                    f0s.append(SR / k)
            if len(f0s) >= 10:
                rec["f0_median_hz"] = round(float(np.median(f0s)), 1)
                rec["f0_p10_p90"] = [round(float(np.percentile(f0s, 10)), 1), round(float(np.percentile(f0s, 90)), 1)]
                rec["f0_voiced_frames"] = len(f0s)
            else:
                rec["f0_median_hz"] = None
            # mic vocal character ratios from speech spectrum
            spm = metrics[f"{slug}|R{ri}"]["mic"]["spec_speech"]
            bd = spm["bands_db"]
            def bd_band(i0, i1):
                return round(float(10 * math.log10(sum(10 ** (v / 10) for v in bd[i0:i1 + 1]) + 1e-12)), 1)
            rec["mic_char"] = {
                "mud_200_350": bd_band(3, 3),
                "nasal_800_1200": bd_band(6, 6),
                "pres_2_4k": bd_band(8, 8),
                "sib_5_9k": bd_band(10, 11),
                "air_9_12k": bd_band(12, 12),
                "sub_60": bd_band(0, 0),
                "low_60_120": bd_band(1, 1),
                "centroid": spm["centroid_hz"],
                "sibilance": metrics[f"{slug}|R{ri}"]["mic"]["sibilance"],
            }
            out.append(rec)
            print(f"{slug} R{ri}: coh={rec.get('coherence_mic_room_300_3k')} bleed_share={rec.get('bleed_share_of_room_400_2500_db')} "
                  f"rhythm_full={rec['rhythm'].get('full',{}).get('peaks',[{}])[:2]} "
                  f"rhythm_high={rec['rhythm'].get('high',{}).get('peaks',[{}])[:1]} "
                  f"onset_rate={rec.get('hf_onset_rate_hz')} f0={rec.get('f0_median_hz')} stereo={rec['stereo']['corr_full']}/{rec['stereo']['side_minus_mid_db']}",
                  flush=True)
    (OUT / "room-analysis.json").write_text(json.dumps(out, ensure_ascii=False, indent=1))
    print("done", len(out))


if __name__ == "__main__":
    main()
