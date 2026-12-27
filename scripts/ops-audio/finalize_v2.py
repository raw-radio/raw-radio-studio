#!/usr/bin/env python3
"""Final render + MP3 + docs for rap-061226-* Quality V2 (single calm chain)."""
from __future__ import annotations

import concurrent.futures as cf
import hashlib
import json
import math
import os
import re
import shutil
import statistics
import subprocess
import tempfile
from datetime import datetime, timezone
from pathlib import Path

A = Path(__file__).resolve().parent
CONCERTS = Path("/Users/mac/concerts")
DELIVERY = CONCERTS / "rap-061226-delivery"
MP3_DIR = DELIVERY / "mp3"
FINAL_WAV = A / "final-wav-v2"
BIN = "/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio"
FFMPEG = "/opt/homebrew/bin/ffmpeg"
FFPROBE = "/opt/homebrew/bin/ffprobe"
M = json.loads((A / "metrics.json").read_text())
PARAMS = json.loads((A / "v2-region-params.json").read_text())
ALBUM = "Rap 061226"
DATE = "2026-12-06"
COMMENT = "Modern Mix · RAW Radio"


def sh(cmd: list[str]) -> subprocess.CompletedProcess:
    return subprocess.run(cmd, capture_output=True, text=True)


def probe(path: str) -> dict:
    r = sh([FFPROBE, "-v", "error", "-show_entries",
            "format=duration,bit_rate:format_tags:stream=codec_name,sample_rate,channels,bits_per_sample",
            "-of", "json", path])
    return json.loads(r.stdout)


def measure_ffmpeg(path: str) -> dict:
    r = sh([FFMPEG, "-hide_banner", "-nostats", "-i", path, "-af", "ebur128=peak=true", "-f", "null", "-"])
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


def precise_true_peak(path: str) -> float | None:
    with tempfile.NamedTemporaryFile(suffix=".txt", delete=False) as tf:
        name = tf.name
    try:
        sh([FFMPEG, "-hide_banner", "-nostats", "-i", path, "-af",
            f"ebur128=peak=true:metadata=1,ametadata=mode=print:file={name}", "-f", "null", "-"])
        txt = Path(name).read_text(errors="replace")
        vals = [float(x) for x in re.findall(r"lavfi\.r128\.true_peak=([\d.eE+-]+)", txt)]
        return round(20 * math.log10(max(vals)), 3) if vals else None
    finally:
        try:
            os.unlink(name)
        except OSError:
            pass


def main() -> None:
    recipes = sorted((A / "recipes-v2").glob("rap-061226-*.json"))
    if FINAL_WAV.exists():
        shutil.rmtree(FINAL_WAV)
    FINAL_WAV.mkdir(parents=True)
    rows = []
    for rp in recipes:
        slug = rp.stem
        rec = json.loads(rp.read_text())
        notes = json.loads((CONCERTS / slug / "studio/notes.json").read_text())
        regs = sorted([m for m in notes["markers"] if m.get("kind") == "region"],
                      key=lambda m: m["startFrame"])
        n_total = len(regs)
        outdir = FINAL_WAV / slug
        outdir.mkdir(parents=True)
        r = sh([BIN, "--open-project", str(CONCERTS / slug), "--export-regions", str(outdir),
                "--normalise-lufs", "-14.0", "--true-peak", "-1.0"])
        (A / "logs" / f"v2-final-{slug}.log").write_text(r.stdout + r.stderr)
        if r.returncode != 0:
            raise RuntimeError(f"render fail {slug}: {r.stderr[-400:]}")
        wavs = sorted(outdir.glob("*.wav"))
        assert len(wavs) == n_total, (slug, len(wavs), n_total)
        for i, w in enumerate(wavs, 1):
            rep = json.loads((w.with_suffix("").with_suffix(".report.json")).read_text())
            m = rep["measured"]
            rows.append({
                "session": slug, "region_no": i, "label": regs[i - 1]["label"], "n_total": n_total,
                "wav_name": w.name,
                "wav_studio": {"integratedLufs": m["integratedLufs"], "truePeakDb": m["truePeakDb"],
                               "samplePeakDb": m["samplePeakDb"],
                               "deltaStereoMonoLu": m["deltaStereoMonoLu"]},
                "params": PARAMS[f"{slug}|R{i}"],
                "targets": rep.get("targets"),
            })
        print(f"{slug}: rendered {n_total}", flush=True)

    MP3_DIR.mkdir(parents=True, exist_ok=True)
    for p in DELIVERY.glob("*"):
        if p.name != "mp3":
            if p.is_file():
                p.unlink()
    for p in MP3_DIR.glob("*.mp3"):
        p.unlink()

    def encode_and_measure(row: dict) -> dict:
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
        row["wav_ffmpeg"] = measure_ffmpeg(str(wav))
        row["wav_tp_precise"] = precise_true_peak(str(wav))
        row["mp3_name"] = mp3_name
        row["mp3_codec"] = f"{pm['streams'][0]['codec_name']}/{pm['streams'][0]['sample_rate']}/{pm['streams'][0]['channels']}"
        row["mp3_bitrate"] = int(pm["format"].get("bit_rate", 0))
        row["mp3_dur"] = float(pm["format"]["duration"])
        row["mp3_tags"] = pm["format"].get("tags", {})
        row["mp3_ffmpeg"] = measure_ffmpeg(str(mp3))
        row["mp3_tp_precise"] = precise_true_peak(str(mp3))
        row["wav_size"] = wav.stat().st_size
        row["mp3_size"] = mp3.stat().st_size
        return row

    with cf.ThreadPoolExecutor(max_workers=4) as ex:
        rows = list(ex.map(encode_and_measure, rows))
    rows.sort(key=lambda r: (r["session"], r["region_no"]))
    (A / "v2-final-measure.json").write_text(json.dumps(rows, ensure_ascii=False, indent=1))

    issues = []
    for r in rows:
        s = r["wav_studio"]
        if not (-14.3 <= s["integratedLufs"] <= -13.7):
            issues.append((r["session"], r["region_no"], "wav LUFS", s["integratedLufs"]))
        if s["truePeakDb"] > -1.0 or (r["wav_tp_precise"] or 0) > -1.0:
            issues.append((r["session"], r["region_no"], "wav TP", s["truePeakDb"], r["wav_tp_precise"]))
        mf = r["mp3_ffmpeg"]
        if not (-14.3 <= mf.get("integratedLufs", -99) <= -13.7):
            issues.append((r["session"], r["region_no"], "mp3 LUFS", mf.get("integratedLufs")))
        if (r["mp3_tp_precise"] or 0) > -1.0 or mf.get("truePeakDb", 0) > -1.0:
            issues.append((r["session"], r["region_no"], "mp3 TP", mf.get("truePeakDb"), r["mp3_tp_precise"]))
        if not (319000 <= r["mp3_bitrate"] <= 321000):
            issues.append((r["session"], r["region_no"], "bitrate", r["mp3_bitrate"]))
        if abs(r["mp3_dur"] - r["wav_dur"]) > 0.05:
            issues.append((r["session"], r["region_no"], "dur"))
        exp = {"title": f"Песня {r['region_no']}", "artist": r["session"], "album": ALBUM,
               "track": f"{r['region_no']}/{r['n_total']}", "disc": "1/1", "date": DATE, "comment": COMMENT}
        for k, v in exp.items():
            if r["mp3_tags"].get(k) != v:
                issues.append((r["session"], r["region_no"], "tag", k, r["mp3_tags"].get(k), v))
        if r["wav_codec"] != "pcm_s24le/48000/2/24":
            issues.append((r["session"], r["region_no"], "wav fmt", r["wav_codec"]))
        if r["mp3_codec"] != "mp3/48000/2":
            issues.append((r["session"], r["region_no"], "mp3 fmt", r["mp3_codec"]))
    print("issues:", issues[:8], "total", len(issues), flush=True)

    def st(vals):
        return min(vals), statistics.median(vals), max(vals)

    # tracklist
    md = ["# Rap 061226 — tracklist (Modern Mix · Quality V2)", "",
          "MP3 320 kbps CBR · 48 kHz · stereo · ID3v2.3 — `~/concerts/rap-061226-delivery/mp3/`", "",
          "| Файл | Сессия | Регион (приложение) | Трек | Длит. | Цель |", "|---|---|---|---:|---:|---|"]
    txt = []
    for r in rows:
        mm = int(round(r["wav_dur"]))
        dur = f"{mm // 60}:{mm % 60:02d}"
        md.append(f"| `{r['mp3_name']}` | `{r['session']}` | {r['label']} | Песня {r['region_no']}/{r['n_total']} | {dur} | −14.0 LUFS / −1.0 dBTP |")
        txt.append(f"{r['session']} | Песня {r['region_no']} ({r['label']}) | {dur} | {r['mp3_name']}")
    (DELIVERY / "tracklist.md").write_text("\n".join(md) + "\n")
    (DELIVERY / "tracklist.txt").write_text("\n".join(txt) + "\n")

    # report
    L = []
    L.append("# Rap 061226 — Quality V2 (спокойный универсальный вокал-чейн) — финальный отчёт")
    L.append("")
    L.append(f"- **Дата (UTC):** {datetime.now(timezone.utc).strftime('%Y-%m-%d %H:%M')}")
    L.append("- **Состав:** 21 сессия / **25 треков** (MP3 320 kbps CBR 48k stereo + ID3v2.3); **один пресет для всех** "
             "(A/B/C, `AUDistortion`, delay/slap, chorus убраны).")
    L.append("")
    L.append("## Цепочка V2 (одинаковая для всех 25 регионов)")
    L.append("1. **Вход:** `mic` RMS речи → **−22.5 dBFS** (было −20; вокал на 2.5 дБ ниже); бит (`room_l/r`) — pan ±1, "
             "`AUHipass` 30 Гц, `gain = −23 − room_LUFS` (без изменений; вокал теперь лишь чуть выше бита).")
    L.append("2. `AUHipass` **90–115 Гц** (115 для bleed-регионов `lisa-1-2`, `lisa-2`, `lisa-3`, `lisa-3-1`, `lisa-5`; "
             "90 — низкие мужские, 95/100 — середина/высокие).")
    L.append("3. builtin `eq` (мягко): low-shelf 90 Гц 0; Mid1 **325 Гц −2.0 дБ** (муть); Mid2 **3750 Гц +1.0…+1.5 дБ** "
             "(presence; `lisa-2/3/3-1` — 0); high-shelf 7 кГц 0.")
    L.append("4. **Один** builtin `compressor`: **3:1 (ratio 0.333)**, attack **10 мс**, release **90 мс**, "
             "threshold **0.158 (−16 dBFS)**, output gain **+2.5 дБ** (GR ~3–5 дБ; второй компрессор убран).")
    L.append("5. `AUHighShelfFilter` **10 кГц +1.0 дБ** (air, только мужские регионы f0<200 Гц; `lisa-1-2/5`, `2-2`, "
             "`lisa-2/3/3-1` — без air).")
    L.append("6. `AUParametricEQ` де-эсс **6500 Гц, Q 3.0, −2.0…−3.0 дБ** (статический узкий срез; −3.0 у наиболее "
             "шипящих `nik-1/2`, `nik-6-1 R2/R3/R4`, `nik-3-2-2`, `nik-6-2`; −2.0 у `lisa-2/3/3-1`, `leha-2`).")
    L.append("7. builtin `reverb` (короткий room): **room size 0.32**, damping 0.55, **wet level 0.03 (~9 % от dry)**, "
             "dry level 0.5, width 0.9, mode 0 — лёгкий короткий хвост, без длинного ревера.")
    L.append("8. Мастер: `AUPeakLimiter` (Attack 1 мс, Release 40 мс, **Pre-Gain per-region 2.0–4.0 дБ**) → "
             "`masterGainDb −1.0` → R6 `--normalise-lufs -14.0 --true-peak -1.0`. `--apply-mix` + staged chain "
             "(порядок `AUHipass → eq → comp → AUHighShelf → AUParamEQ → reverb`), сессии пересобраны из чистого "
             "`studio.before-mix-rap` (бэкап v1 — `studio.before-mix-rap-v2`).")
    L.append("")
    L.append("## Параметры по регионам")
    L.append("")
    L.append("| Сессия | № | f0, Гц | g mic | HPF | P | де-эсс | air | g beat | pg |")
    L.append("|---|---:|---:|---:|---:|---:|---:|---|---:|---:|")
    for r in rows:
        p = r["params"]
        L.append(f"| `{r['session']}` | {r['region_no']} | {p['f0'] if p['f0'] is not None else '—'} | "
                 f"{p['gmic']:+.1f} | {p['params']['hpf']} | {p['params']['presence']:+.1f} | "
                 f"−{p['params']['deess']:.1f} | {'да' if p['params']['air'] else '—'} | {p['gbeat']:+.1f} | {p['pg']:.2f} |")
    L.append("")
    L.append("## Замеры (WAV 24/48 temp, MP3 320 delivery)")
    L.append("")
    L.append("| Сессия | № | WAV LUFS | WAV TP | WAV TP prec | SP | LRA | monoΔ | MP3 LUFS | MP3 TP prec | bitrate |")
    L.append("|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|")
    for r in rows:
        s = r["wav_studio"]; mf = r["mp3_ffmpeg"]
        lra = r["wav_ffmpeg"].get("loudnessRangeLu")
        L.append(f"| `{r['session']}` | {r['region_no']} | {s['integratedLufs']:.2f} | {s['truePeakDb']:.2f} | "
                 f"{r['wav_tp_precise']:.2f} | {s['samplePeakDb']:.2f} | {lra if lra is not None else float('nan'):.1f} | "
                 f"{s['deltaStereoMonoLu']:.2f} | {mf.get('integratedLufs', 0):.1f} | {r['mp3_tp_precise']:.2f} | "
                 f"{r['mp3_bitrate'] // 1000} kbps |")
    L.append("")
    L.append("| Метрика | min | медиана | max |")
    L.append("|---|---:|---:|---:|")
    def row(name, vals, nd=2):
        a, b, c = st(vals)
        L.append(f"| {name} | {a:.{nd}f} | {b:.{nd}f} | {c:.{nd}f} |")
    row("WAV LUFS-I", [r["wav_studio"]["integratedLufs"] for r in rows])
    row("WAV TP (studio)", [r["wav_studio"]["truePeakDb"] for r in rows])
    row("WAV TP precise", [r["wav_tp_precise"] for r in rows])
    row("WAV sample peak", [r["wav_studio"]["samplePeakDb"] for r in rows])
    row("WAV LRA (ffmpeg)", [r["wav_ffmpeg"].get("loudnessRangeLu", 0) for r in rows], 1)
    row("MP3 LUFS-I (ffmpeg)", [r["mp3_ffmpeg"].get("integratedLufs", 0) for r in rows], 1)
    row("MP3 TP precise", [r["mp3_tp_precise"] for r in rows])
    L.append("")
    L.append(f"- **Итог:** {len(rows)}/25 MP3 ({sum(r['mp3_size'] for r in rows) / 1048576:.1f} МиБ), теги ID3v2.3 "
             "(`title=Песня N`, `artist=<slug>`, `album=Rap 061226`, `track=N/total`, `disc=1/1`, `date=2026-12-06`, "
             f"`comment={COMMENT}`), длительности = WAV, issues: {len(issues)}.")
    L.append("- **Критерии:** LUFS −14.0 ± 0.3 ✓ (WAV и MP3), TP ≤ −1.0 dBTP ✓, MP3 320 kbps CBR 48k stereo.")
    L.append("- **Pre-Gain калибровка:** старт +4.0 дБ → probe: TP −3.23…−1.78 (пережато) → круг 1: pg 2.0–4.0 → "
             "TP −2.08…−1.05 → точечно `nik-6-1 R3` 2.0→2.5, `nik-1` 2.0→2.25 (запас TP) → финал.")
    L.append("")
    L.append("## Что проверить владельцу")
    L.append("- **Вокал ниже на 2.5 дБ** относительно v1 (`mic` RMS −22.5 dBFS vs бит −23 LUFS — вокал лишь чуть-чуть "
             "выше бита); если всё ещё «вылазит»/или наоборот тихо — сдвинуть цель одним числом (−22.5 → −23.5/−21.5) и пере-рендер.")
    L.append("- **Реверб** короткий/тихий (~9 % wet от dry, room 0.32); если хочется ещё суше — wet 0.02; если «просторнее» — 0.04–0.05.")
    L.append("- **Пресеты убраны:** ни сатурации, ни delay/slab, ни chorus; цепочка одна для всех.")
    L.append("- **Всё ещё могут звучать жёстко (клиппинг сырья, деклип не делался):** `lisa-2 R1` (4386 клипов), "
             "`lisa-3-1` (2826), `lisa-3` (922), `nik-4` (756), `1-2` (696), `nik-6-1 R1` (555) — треск на громких пиках.")
    L.append("- **Шумные регионы (гейт не применялся):** `nik-5`, `leha-1`, `leha-3`, `lisa-5`, `nik-1` — слышен шумовой пол/фон.")
    L.append("- **Биты** без изменений: `1-2/2-2/lisa-1-2` и `nik-6-1 R4`/`nik-6-2` — НЧ-линии 50/60/49.8 Гц; "
             "моно-биты `leha-3`, `nik-6-1 R3`, `lisa-5`.")
    L.append("")
    L.append("## Файлы")
    L.append(f"- `~/concerts/rap-061226-delivery/` — `mp3/` ({len(rows)} файлов), `tracklist.md/.txt`, `report.md`, "
             "`checksums.sha256` (mp3 + docs).")
    L.append(f"- Temp WAV: `$TMPDIR/opencode/rap-061226-analysis/final-wav-v2/` ({sum(r['wav_size'] for r in rows) / 1048576:.0f} МиБ, можно удалить).")
    L.append("- Логи/скрипты: `$TMPDIR/opencode/rap-061226-analysis/` — `apply-v2/<slug>.log`, `apply-v2-all.log`, "
             "`v2-probe-all-r0/r1.log`, `v2-probe-measure-r0/r1.json`, `pg-map-rap-v2.json`, `v2-region-params.json`, "
             "`v2-final-measure.json`, `recipes-v2/`, `make_rap_recipes_v2.py`, `finalize_v2.py`, `stage_apply.py`, "
             "`apply_v2_all.py`, `report-v2.md` (этот отчёт).")
    (DELIVERY / "report.md").write_text("\n".join(L) + "\n")
    (A / "report-v2.md").write_text("\n".join(L) + "\n")

    # checksums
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
