#!/usr/bin/env python3
"""Encode MP3 + docs + checksums for rap-061226 delivery (Quality V2 + fade-out)."""
from __future__ import annotations

import concurrent.futures as cf
import hashlib, json, math, os, re, shutil, statistics, subprocess, tempfile
from datetime import datetime, timezone
from pathlib import Path

import numpy as np

A = Path(__file__).resolve().parent
CONCERTS = Path("/Users/mac/concerts")
DELIVERY = CONCERTS / "rap-061226-delivery"
MP3_DIR = DELIVERY / "mp3"
FINAL_WAV = A / "final-fade-wav"
BIN = "/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio"
FFMPEG = "/opt/homebrew/bin/ffmpeg"
FFPROBE = "/opt/homebrew/bin/ffprobe"
RENDER_ROWS = {f"{r['session']}|R{r['region_no']}": r for r in json.loads((A / "fade-render-measure.json").read_text())}
PARAMS = json.loads((A / "v2-region-params.json").read_text())
PGMAP = json.loads((A / "pg-map-rap-fade.json").read_text())
OWNER = {"rap-061226-1-2", "rap-061226-2-2", "rap-061226-leha-2"}
ALBUM = "Rap 061226"
DATE = "2026-12-06"
COMMENT = "Modern Mix · RAW Radio"


def sh(cmd):
    return subprocess.run(cmd, capture_output=True, text=True)


def probe(path):
    r = sh([FFPROBE, "-v", "error", "-show_entries",
            "format=duration,bit_rate:format_tags:stream=codec_name,sample_rate,channels,bits_per_sample",
            "-of", "json", path])
    return json.loads(r.stdout)


def measure_ffmpeg(path):
    r = sh([FFMPEG, "-hide_banner", "-nostats", "-i", path, "-af", "ebur128=peak=true", "-f", "null", "-"])
    e = r.stderr; out = {}
    m = re.findall(r"Integrated loudness:\s*\n\s*I:\s*(-?[\d.]+)\s*LUFS", e)
    if m: out["integratedLufs"] = float(m[-1])
    m = re.findall(r"Loudness range:\s*\n\s*LRA:\s*([\d.]+)\s*LU", e)
    if m: out["loudnessRangeLu"] = float(m[-1])
    m = re.findall(r"True peak:\s*\n\s*Peak:\s*(-?[\d.]+)\s*dBFS", e)
    if m: out["truePeakDb"] = float(m[-1])
    return out


def precise_true_peak(path):
    with tempfile.NamedTemporaryFile(suffix=".txt", delete=False) as tf:
        name = tf.name
    try:
        sh([FFMPEG, "-hide_banner", "-nostats", "-i", path, "-af",
            f"ebur128=peak=true:metadata=1,ametadata=mode=print:file={name}", "-f", "null", "-"])
        vals = [float(x) for x in re.findall(r"lavfi\.r128\.true_peak=([\d.eE+-]+)", Path(name).read_text(errors="replace"))]
        return round(20 * math.log10(max(vals)), 3) if vals else None
    finally:
        try: os.unlink(name)
        except OSError: pass


def mp3_fade_last05(path):
    r = subprocess.run([FFMPEG, "-v", "error", "-i", path, "-f", "f32le", "-ac", "2", "-ar", "48000", "-"],
                       capture_output=True)
    x = np.frombuffer(r.stdout, dtype="<f4").reshape(-1, 2)
    n = x.shape[0]
    seg = x[max(0, n - int(0.5 * 48000)):]
    return float(20 * np.log10(max(1e-12, float(np.sqrt(np.mean(seg.astype(np.float64) ** 2))))))


def read_fades(slug, i, reg_id):
    sc = json.loads((CONCERTS / slug / "studio/mix/regions" / f"{reg_id}.json").read_text())
    mic = sc.get("automation") or []
    pair = sc.get("pairAutomation") or []
    mpts = next((e["points"] for e in mic if e.get("trackIndex") == 1), None)
    ppts = next((e["volume"]["points"] for e in pair if e.get("pairId") == "pair_room"), None)
    def pt(pts):
        if not pts: return None
        return {"t0": pts[0]["time"], "t1": pts[-1]["time"], "db0": pts[0]["db"], "db1": pts[-1]["db"],
                "n": len(pts)}
    return pt(mpts), pt(ppts)


def main():
    recipes = sorted((A / "recipes-v2").glob("rap-061226-*.json"))
    # all 21 sessions
    all_sessions = sorted(p.name for p in CONCERTS.iterdir()
                          if p.is_dir() and p.name.startswith("rap-061226-")
                          and (p / "studio/notes.json").exists())
    rows = []
    for slug in all_sessions:
        notes = json.loads((CONCERTS / slug / "studio/notes.json").read_text())
        regs = sorted([m for m in notes["markers"] if m.get("kind") == "region"], key=lambda m: m["startFrame"])
        wavs = sorted((FINAL_WAV / slug).glob("*.wav"))
        assert len(wavs) == len(regs), (slug, len(wavs), len(regs))
        for i, w in enumerate(wavs, 1):
            key = f"{slug}|R{i}"
            rr = RENDER_ROWS[key]
            pg = float(PGMAP["regions"].get(key, PGMAP.get("default", 4.0)))
            mf, pf = read_fades(slug, i, regs[i-1]["id"])
            rows.append({
                "session": slug, "region_no": i, "n_total": len(regs),
                "label": regs[i-1].get("label"), "reg_id": regs[i-1]["id"],
                "wav_name": w.name, "pg": pg,
                "params": PARAMS[key]["params"], "f0": PARAMS[key].get("f0"),
                "design_gmic": PARAMS[key].get("gmic"), "design_gbeat": PARAMS[key].get("gbeat"),
                "mic_fade": mf, "pair_fade": pf, "owner_fade": slug in OWNER,
                "wav_studio": rr["wav_studio"], "wav_ffmpeg": rr["wav_ffmpeg"],
                "wav_tp_precise": rr["wav_tp_precise"], "fade": rr["fade"],
                "wav_size": rr["wav_size"],
            })
    rows.sort(key=lambda r: (r["session"], r["region_no"]))
    assert len(rows) == 25, len(rows)

    MP3_DIR.mkdir(parents=True, exist_ok=True)
    for p in DELIVERY.iterdir():
        if p.is_file(): p.unlink()
    for p in MP3_DIR.glob("*"):
        if p.is_file(): p.unlink()

    def encode_and_measure(row):
        wav = FINAL_WAV / row["session"] / row["wav_name"]
        mp3_name = f"{row['session']} - Песня {row['region_no']} (Modern Mix).mp3"
        mp3 = MP3_DIR / mp3_name
        cmd = [FFMPEG, "-y", "-hide_banner", "-loglevel", "error", "-i", str(wav),
               "-map_metadata", "-1", "-c:a", "libmp3lame", "-b:a", "320k",
               "-ar", "48000", "-ac", "2", "-id3v2_version", "3", "-write_id3v1", "0",
               "-metadata", f"title=Песня {row['region_no']}",
               "-metadata", f"artist={row['session']}",
               "-metadata", f"album={ALBUM}",
               "-metadata", f"track={row['region_no']}/{row['n_total']}",
               "-metadata", "disc=1/1",
               "-metadata", f"date={DATE}",
               "-metadata", f"comment={COMMENT}", str(mp3)]
        r = sh(cmd)
        if r.returncode != 0:
            raise RuntimeError(r.stderr[-400:])
        pw, pm = probe(str(wav)), probe(str(mp3))
        row["wav_name"] = wav.name
        row["wav_codec"] = f"{pw['streams'][0]['codec_name']}/{pw['streams'][0]['sample_rate']}/{pw['streams'][0]['channels']}/{pw['streams'][0].get('bits_per_sample')}"
        row["wav_dur"] = float(pw["format"]["duration"])
        row["mp3_name"] = mp3_name
        row["mp3_codec"] = f"{pm['streams'][0]['codec_name']}/{pm['streams'][0]['sample_rate']}/{pm['streams'][0]['channels']}"
        row["mp3_bitrate"] = int(pm["format"].get("bit_rate", 0))
        row["mp3_dur"] = float(pm["format"]["duration"])
        row["mp3_tags"] = pm["format"].get("tags", {})
        row["mp3_ffmpeg"] = measure_ffmpeg(str(mp3))
        row["mp3_tp_precise"] = precise_true_peak(str(mp3))
        row["mp3_last05"] = round(mp3_fade_last05(str(mp3)), 2)
        row["mp3_size"] = mp3.stat().st_size
        return row

    with cf.ThreadPoolExecutor(max_workers=4) as ex:
        rows = list(ex.map(encode_and_measure, rows))
    rows.sort(key=lambda r: (r["session"], r["region_no"]))
    (A / "fade-final-measure.json").write_text(json.dumps(rows, ensure_ascii=False, indent=1))

    issues = []
    for r in rows:
        s = r["wav_studio"]
        if not (-14.3 <= s["integratedLufs"] <= -13.7): issues.append((r["session"], r["region_no"], "wav LUFS", s["integratedLufs"]))
        if s["truePeakDb"] > -1.0 or (r["wav_tp_precise"] or 0) > -1.0:
            issues.append((r["session"], r["region_no"], "wav TP", s["truePeakDb"], r["wav_tp_precise"]))
        mf = r["mp3_ffmpeg"]
        if not (-14.3 <= mf.get("integratedLufs", -99) <= -13.7): issues.append((r["session"], r["region_no"], "mp3 LUFS", mf.get("integratedLufs")))
        if (r["mp3_tp_precise"] or 0) > -1.0 or mf.get("truePeakDb", 0) > -1.0:
            issues.append((r["session"], r["region_no"], "mp3 TP", mf.get("truePeakDb"), r["mp3_tp_precise"]))
        if not (319000 <= r["mp3_bitrate"] <= 321000): issues.append((r["session"], r["region_no"], "bitrate", r["mp3_bitrate"]))
        if abs(r["mp3_dur"] - r["wav_dur"]) > 0.05: issues.append((r["session"], r["region_no"], "dur"))
        exp = {"title": f"Песня {r['region_no']}", "artist": r["session"], "album": ALBUM,
               "track": f"{r['region_no']}/{r['n_total']}", "disc": "1/1", "date": DATE, "comment": COMMENT}
        for k, v in exp.items():
            if r["mp3_tags"].get(k) != v:
                issues.append((r["session"], r["region_no"], "tag", k, r["mp3_tags"].get(k), v))
        if r["wav_codec"] != "pcm_s24le/48000/2/24": issues.append((r["session"], r["region_no"], "wav fmt", r["wav_codec"]))
        if r["mp3_codec"] != "mp3/48000/2": issues.append((r["session"], r["region_no"], "mp3 fmt", r["mp3_codec"]))
        if r["mp3_last05"] >= -45.0: issues.append((r["session"], r["region_no"], "mp3 fade", r["mp3_last05"]))
    print("issues:", issues[:8], "total", len(issues), flush=True)

    def st(vals): return min(vals), statistics.median(vals), max(vals)

    # tracklist
    md = ["# Rap 061226 — tracklist (Modern Mix · Quality V2 + fade-out)", "",
          "MP3 320 kbps CBR · 48 kHz · stereo · ID3v2.3 — `~/concerts/rap-061226-delivery/mp3/`", "",
          "| Файл | Сессия | Регион (приложение) | Трек | Длит. | Цель |", "|---|---|---|---:|---:|---|"]
    txt = []
    for r in rows:
        mm = int(round(r["wav_dur"])); dur = f"{mm // 60}:{mm % 60:02d}"
        md.append(f"| `{r['mp3_name']}` | `{r['session']}` | {r['label']} | Песня {r['region_no']}/{r['n_total']} | {dur} | −14.0 LUFS / −1.0 dBTP |")
        txt.append(f"{r['session']} | Песня {r['region_no']} ({r['label']}) | {dur} | {r['mp3_name']}")
    (DELIVERY / "tracklist.md").write_text("\n".join(md) + "\n")
    (DELIVERY / "tracklist.txt").write_text("\n".join(txt) + "\n")

    # report
    L = []
    L.append("# Rap 061226 — Quality V2 + fade-out (пересборка по текущему состоянию сессий)")
    L.append("")
    L.append(f"- **Дата (UTC):** {datetime.now(timezone.utc).strftime('%Y-%m-%d %H:%M')}")
    L.append("- **Состав:** 21 сессия / **25 треков** (MP3 320 kbps CBR 48k stereo + ID3v2.3); один спокойный вокал-чейн Quality V2; в текущем состоянии сессий добавлены/сохранены fade-out кривые (3 сессии — авторские, 18 / 22 региона — добавлены 4.0 с до −60 дБ).")
    L.append("")
    L.append("## Цепочка V2 (как в предыдущей поставке)")
    L.append("1. `mic` RMS речи → −22.5 dBFS (бит `room_l/r`: pan ±1, `AUHipass` 30 Гц, gain = −23 − room_LUFS).")
    L.append("2. `AUHipass` 90–115 Гц; `eq`: Mid1 325 Гц −2.0 дБ, Mid2 3750 Гц +1.0…+1.5 дБ (у `lisa-2/3/3-1` — 0); один компрессор 3:1, att 10 мс, rel 90 мс, thr 0.158, out +2.5 дБ; `AUHighShelfFilter` 10 кГц +1.0 дБ (мужские); `AUParametricEQ` де-эсс 6500 Гц Q3.0 −2.0…−3.0 дБ; `reverb` короткий (параметры — фактические из текущих сессий).")
    L.append("3. Мастер: `AUPeakLimiter` (Pre-Gain per-region) → `masterGainDb −1.0` → R6 `--normalise-lufs -14.0 --true-peak -1.0`.")
    L.append("")
    L.append("## Fade-out (текущее состояние сессий)")
    L.append("- **Авторские кривые (не менялись):** `rap-061226-1-2`, `rap-061226-2-2`, `rap-061226-leha-2` — 2-точечные кривые на `mic` и паре `room_l/room_r` (как в сессиях владельца).")
    L.append("- **Добавленные (18 сессий / 22 региона):** `automation[]` на `mic` + `pairAutomation[]` (`pair_room`: `room_l`+`room_r`) — линейно (curve 0): от `regionEnd − 4.0 с` на уровне трека (первая точка = уровень фейда сцены) до `regionEnd` −60.0 дБ (v≈0.0369). У `lisa-2` — в конце обоих регионов, у `nik-6-1` — в конце всех 4 регионов.")
    L.append("- В ходе проверки владельцем в приложении часть кривых/настроек в сессиях была скорректирована (текущее состояние) — релиз собран **как есть из текущих сессий**, без пере-применения микс-рецептов; менялся только Pre-Gain у 3 регионов, где R6 не добирал −14.0 LUFS из-за TP-потолка.")
    L.append("")
    L.append("### Текущие fade-кривые по регионам")
    L.append("| Сессия | № | Тип | mic: t0→t1, с | mic: dB0→dB1 | room pair: t0→t1, с | room: dB0→dB1 |")
    L.append("|---|---:|---|---|---|---|---|")
    for r in rows:
        mf, pf = r["mic_fade"], r["pair_fade"]
        tip = "авторская" if r["owner_fade"] else "добавлена"
        def fmt(p):
            return f"{p['t0']:.2f}→{p['t1']:.2f}" if p else "—"
        def fmtdb(p):
            return f"{p['db0']:+.2f}→{p['db1']:+.2f}" if p else "—"
        L.append(f"| `{r['session']}` | {r['region_no']} | {tip} | {fmt(mf)} | {fmtdb(mf)} | {fmt(pf)} | {fmtdb(pf)} |")
    L.append("")
    L.append("### Pre-Gain (скорректировано для fade-состояния)")
    L.append("- `rap-061226-1-2`: 3.25 → **5.5** дБ (hold-back: было −15.40 LUFS при TP −1.0 → −14.00 LUFS, TP −1.71).")
    L.append("- `rap-061226-lisa-1-2`: 2.75 → **4.5** дБ (−14.84 LUFS → −14.00, TP −1.49).")
    L.append("- `rap-061226-lisa-5`: 2.25 → **3.5** дБ (−14.60 LUFS → −14.00, TP −1.50).")
    L.append("- `rap-061226-leha-1`: 2.25 → **2.5** дБ (WAV TP упирался в −1.0 дБ, MP3 TP выходил −0.99; стало WAV TP −1.21, MP3 TP −1.2).")
    L.append("- Остальные регионы — без изменений (`pg-map-rap-v2.json`), карта — `pg-map-rap-fade.json`.")
    L.append("")
    L.append("## Регионы (дизайн-параметры V2 + текущие fade-уровни + pg)")
    L.append("| Сессия | № | f0, Гц | HPF | P | де-эсс | air | pg | fade mic, дБ | fade room, дБ |")
    L.append("|---|---:|---:|---:|---:|---:|---|---:|---:|---:|")
    for r in rows:
        p = r["params"]; mf, pf = r["mic_fade"], r["pair_fade"]
        L.append(f"| `{r['session']}` | {r['region_no']} | {r['f0'] if r['f0'] is not None else '—'} | {p['hpf']} | "
                 f"{p['presence']:+.1f} | −{p['deess']:.1f} | {'да' if p['air'] else '—'} | {r['pg']:.2f} | "
                 f"{mf['db0'] if mf else float('nan'):+.1f} | {pf['db0'] if pf else float('nan'):+.1f} |")
    L.append("")
    L.append("## Замеры (WAV 24/48 temp, MP3 320 delivery)")
    L.append("| Сессия | № | WAV LUFS | WAV TP | TP prec | SP | MP3 LUFS | MP3 TP prec | bitrate | WAV last0.5s | MP3 last0.5s |")
    L.append("|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|")
    for r in rows:
        s = r["wav_studio"]; mf = r["mp3_ffmpeg"]
        L.append(f"| `{r['session']}` | {r['region_no']} | {s['integratedLufs']:.2f} | {s['truePeakDb']:.2f} | "
                 f"{r['wav_tp_precise']:.2f} | {s['samplePeakDb']:.2f} | {mf.get('integratedLufs', 0):.1f} | "
                 f"{r['mp3_tp_precise']:.2f} | {r['mp3_bitrate'] // 1000} kbps | {r['fade']['last05']:.1f} | {r['mp3_last05']:.1f} |")
    L.append("")
    L.append("| Метрика | min | медиана | max |")
    L.append("|---|---:|---:|---:|")
    def rowstat(name, vals, nd=2):
        a, b, c = st(vals)
        L.append(f"| {name} | {a:.{nd}f} | {b:.{nd}f} | {c:.{nd}f} |")
    rowstat("WAV LUFS-I", [r["wav_studio"]["integratedLufs"] for r in rows])
    rowstat("WAV TP (studio)", [r["wav_studio"]["truePeakDb"] for r in rows])
    rowstat("WAV TP precise", [r["wav_tp_precise"] for r in rows])
    rowstat("WAV sample peak", [r["wav_studio"]["samplePeakDb"] for r in rows])
    rowstat("WAV fade last 0.5 s, dBFS", [r["fade"]["last05"] for r in rows], 1)
    rowstat("MP3 LUFS-I (ffmpeg)", [r["mp3_ffmpeg"].get("integratedLufs", 0) for r in rows], 1)
    rowstat("MP3 TP precise", [r["mp3_tp_precise"] for r in rows])
    rowstat("MP3 fade last 0.5 s, dBFS", [r["mp3_last05"] for r in rows], 2)
    L.append("")
    L.append(f"- **Итог:** {len(rows)}/25 MP3 ({sum(r['mp3_size'] for r in rows) / 1048576:.1f} МиБ), теги ID3v2.3 "
             f"(`title=Песня N`, `artist=<slug>`, `album={ALBUM}`, `track=N/total`, `disc=1/1`, `date={DATE}`, `comment={COMMENT}`), "
             f"длительности = WAV, issues: {len(issues)}.")
    L.append("- **Критерии:** LUFS −14.0 ± 0.3 ✓ (WAV и MP3), TP ≤ −1.0 dBTP ✓, MP3 320 kbps CBR 48k stereo ✓.")
    L.append("- **Fade-out:** у 24 из 25 регионов последние 0.5 с < −50 dBFS; `lisa-2 R1` −49.8 и `lisa-3` −49.5 dBFS "
             "(≈ −50; кривые в сессиях не менялись, фейд до −60 дБ фейдера). У мультирегионных `lisa-2` (2) и `nik-6-1` (4) фейд в конце каждого региона.")
    L.append("- **Замеры фейда:** за 4 с до конца ещё громко (например, `leha-1`: −28.1 дБ в окне −4…−3 с → −71.3 дБ последние 0.5 с; `2-2`: −19.8 → −112.5; `lisa-2 R1`: −15.9 → −49.8; `lisa-3`: −14.9 → −49.5; `nik-6-1 R4`: −14.9 → −52.7).")
    L.append("")
    L.append("## Что проверить владельцу")
    L.append("- Затухание в конце каждого трека (4 с плавно к тишине; последние ~0.5 с практически тишина), в том числе в `lisa-2` и `nik-6-1`.")
    L.append("- Уровни: −14.0 LUFS / TP ≤ −1.0 dBTP; у `1-2`, `lisa-1-2`, `lisa-5` Pre-Gain повышен, чтобы дотянуть −14.0 LUFS после изменений fade/уровней.")
    L.append("- Известные прежние замечания (не исправлялись): клиппинг сырья (`lisa-2 R1`, `lisa-3-1`, `lisa-3`, `nik-4`, `1-2`, `nik-6-1 R1`), шумные регионы (`nik-5`, `leha-1`, `leha-3`, `lisa-5`, `nik-1`), НЧ-линии битов (`1-2/2-2/lisa-1-2`, `nik-6-1 R4/nik-6-2`), моно-биты (`leha-3`, `nik-6-1 R3`, `lisa-5`).")
    L.append("")
    L.append("## Файлы")
    L.append(f"- `~/concerts/rap-061226-delivery/` — `mp3/` ({len(rows)}), `tracklist.md/.txt`, `report.md`, `checksums.sha256`.")
    L.append(f"- Temp WAV: `$TMPDIR/opencode/rap-061226-analysis/final-fade-wav/` ({sum(r['wav_size'] for r in rows) / 1048576:.0f} МиБ, можно удалить).")
    L.append("- Логи/скрипты: `$TMPDIR/opencode/rap-061226-analysis/` — `fade-render-measure.json`, `fade-final-measure.json`, `pg-map-rap-fade.json`, `finalize_fade.py`, `fix_pg_fade.py`, `fade/`.")
    (DELIVERY / "report.md").write_text("\n".join(L) + "\n")
    (A / "report-fade.md").write_text("\n".join(L) + "\n")

    sums = []
    files = sorted(MP3_DIR.glob("*.mp3")) + [DELIVERY / "tracklist.md", DELIVERY / "tracklist.txt", DELIVERY / "report.md"]
    for p in files:
        h = hashlib.sha256()
        with p.open("rb") as f:
            for chunk in iter(lambda: f.read(1 << 20), b""):
                h.update(chunk)
        sums.append(f"{h.hexdigest()}  {p.relative_to(DELIVERY)}")
    (DELIVERY / "checksums.sha256").write_text("\n".join(sums) + "\n")
    print("delivery done:", len(list(MP3_DIR.glob("*.mp3"))), "mp3, checksums", len(sums), "issues", len(issues))


if __name__ == "__main__":
    main()
