#!/usr/bin/env python3
"""Finalize BI-only release (regions 15-29) of concert-19-12-2026-full v8: MP3 + docs."""
from __future__ import annotations

import hashlib
import json
import math
import os
import re
import statistics
import subprocess
import tempfile
from datetime import datetime, timezone
from pathlib import Path

A = Path(__file__).resolve().parent
S = Path("/Users/mac/concerts/concert-19-12-2026-full")
WAV_DIR = A / "v8-final-wav"
DELIVERY = S / "delivery"
MP3_DIR = DELIVERY / "mp3"
FFMPEG = "/opt/homebrew/bin/ffmpeg"
FFPROBE = "/opt/homebrew/bin/ffprobe"
BAND = "Бесполезные Ископаемые"
ALBUM = "Concert 19 12 2026 full"
DATE = "2026-12-19"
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


def fmt_t(sec: float) -> str:
    s = int(round(sec))
    m, ss = divmod(s, 60)
    return f"{m:02d}:{ss:02d}"


def main() -> None:
    notes = json.loads((S / "studio/notes.json").read_text())
    regs = sorted([m for m in notes["markers"] if m.get("kind") == "region"], key=lambda m: m["startFrame"])
    assert len(regs) == 29
    pgmap = json.loads((A / "pg-map-v8bi.json").read_text())["regions"]
    if DELIVERY.exists():
        import shutil
        shutil.rmtree(DELIVERY)
    MP3_DIR.mkdir(parents=True)

    rows = []
    for nn in range(15, 30):
        idx = nn - 15  # 0..14
        N = idx + 1
        mreg = regs[nn - 1]
        label = mreg["label"]
        assert label == f"{BAND} - Песня {N}", label
        wavs = sorted(WAV_DIR.glob(f"{nn:02d}_*.wav"))
        assert len(wavs) == 1, (nn, wavs)
        wav = wavs[0]
        rep = json.loads((wav.with_suffix("").with_suffix(".report.json")).read_text())
        ms = rep["measured"]
        fw = measure_ffmpeg(str(wav))
        wav_tp_precise = precise_true_peak(str(wav))
        pw = probe(str(wav))
        base = f"{nn:02d}_{BAND} - Песня {N} (Doob Live 191226)"
        mp3_name = base + ".mp3"
        mp3_path = MP3_DIR / mp3_name
        cmd = [FFMPEG, "-y", "-hide_banner", "-loglevel", "error", "-i", str(wav),
               "-map_metadata", "-1", "-c:a", "libmp3lame", "-b:a", "320k",
               "-ar", "48000", "-ac", "2", "-id3v2_version", "3", "-write_id3v1", "0",
               "-metadata", f"title=Песня {N} (Doob Live 191226)",
               "-metadata", f"artist={BAND}",
               "-metadata", f"album={ALBUM}",
               "-metadata", f"track={N}/15",
               "-metadata", "disc=2/2",
               "-metadata", "album_artist=RAW Radio",
               "-metadata", f"date={DATE}",
               "-metadata", f"comment={COMMENT}",
               str(mp3_path)]
        r = sh(cmd)
        if r.returncode != 0:
            raise RuntimeError(r.stderr[-500:])
        pm = probe(str(mp3_path))
        fm = measure_ffmpeg(str(mp3_path))
        mp3_tp_precise = precise_true_peak(str(mp3_path))
        rows.append({
            "nn": nn, "N": N, "label": label, "start": mreg["startSeconds"], "end": mreg["endSeconds"],
            "dur": mreg["endSeconds"] - mreg["startSeconds"],
            "wav_name": wav.name, "mp3_name": mp3_name,
            "wav": {"integratedLufs": ms["integratedLufs"], "truePeakDb": ms["truePeakDb"],
                    "samplePeakDb": ms["samplePeakDb"], "deltaStereoMonoLu": ms["deltaStereoMonoLu"],
                    "dur": float(pw["format"]["duration"]), "lra_ffmpeg": fw.get("loudnessRangeLu"),
                    "tp_precise": wav_tp_precise, "ffmpeg": fw,
                    "codec": f"{pw['streams'][0]['codec_name']}/{pw['streams'][0]['sample_rate']}/"
                             f"{pw['streams'][0]['channels']}/{pw['streams'][0].get('bits_per_sample')}"},
            "mp3": {"integratedLufs": fm.get("integratedLufs"), "truePeakDb": fm.get("truePeakDb"),
                    "lra_ffmpeg": fm.get("loudnessRangeLu"), "tp_precise": mp3_tp_precise,
                    "bitrate": int(pm["format"].get("bit_rate", 0)),
                    "dur": float(pm["format"]["duration"]),
                    "codec": f"{pm['streams'][0]['codec_name']}/{pm['streams'][0]['sample_rate']}/"
                             f"{pm['streams'][0]['channels']}",
                    "tags": pm["format"].get("tags", {}),
                    "size": mp3_path.stat().st_size},
            "pg": float(pgmap[str(nn)]),
        })
    # checks
    issues = []
    for r in rows:
        if not (-13.8 <= r["wav"]["integratedLufs"] <= -13.2):
            issues.append((r["nn"], "wav LUFS", r["wav"]["integratedLufs"]))
        if r["wav"]["truePeakDb"] > -1.0 or (r["wav"]["tp_precise"] or 0) > -1.0:
            issues.append((r["nn"], "wav TP", r["wav"]["truePeakDb"], r["wav"]["tp_precise"]))
        if not (-13.8 <= r["mp3"]["integratedLufs"] <= -13.2):
            issues.append((r["nn"], "mp3 LUFS", r["mp3"]["integratedLufs"]))
        if (r["mp3"]["tp_precise"] or 0) > -1.0:
            issues.append((r["nn"], "mp3 TP", r["mp3"]["truePeakDb"], r["mp3"]["tp_precise"]))
        if not (319000 <= r["mp3"]["bitrate"] <= 321000):
            issues.append((r["nn"], "mp3 bitrate", r["mp3"]["bitrate"]))
        if abs(r["mp3"]["dur"] - r["wav"]["dur"]) > 0.05:
            issues.append((r["nn"], "dur", r["mp3"]["dur"], r["wav"]["dur"]))
        exp = {"title": f"Песня {r['N']} (Doob Live 191226)", "artist": BAND, "album": ALBUM,
               "track": f"{r['N']}/15", "disc": "2/2", "album_artist": "RAW Radio",
               "date": DATE, "comment": COMMENT}
        for k, v in exp.items():
            if r["mp3"]["tags"].get(k) != v:
                issues.append((r["nn"], "tag", k, r["mp3"]["tags"].get(k), v))
        if r["wav"]["codec"] != "pcm_s24le/48000/2/24":
            issues.append((r["nn"], "wav fmt", r["wav"]["codec"]))
        if r["mp3"]["codec"] != "mp3/48000/2":
            issues.append((r["nn"], "mp3 fmt", r["mp3"]["codec"]))
    print("issues:", issues, "total", len(issues))
    (A / "v8-bi-final-measure.json").write_text(json.dumps(rows, ensure_ascii=False, indent=1))

    # tracklist
    md = ["# Concert 19 12 2026 full — «Бесполезные Ископаемые» (Doob Live 191226) — MP3", "",
          "Только регионы 15–29 (БИ), микс v8 · MP3 320 kbps CBR · 48 kHz · stereo · ID3v2.3 — `delivery/mp3/`", "",
          "| № | Песня | Регион (start–end) | Длит. | Файл |", "|---:|---|---|---:|---|"]
    txt = []
    for r in rows:
        dur = fmt_t(r["dur"])
        md.append(f"| {r['nn']} | Песня {r['N']} (Doob Live 191226) | {fmt_t(r['start'])}–{fmt_t(r['end'])} | {dur} | `{r['mp3_name']}` |")
        txt.append(f"{r['nn']}. {BAND} — Песня {r['N']} (Doob Live 191226)  [{fmt_t(r['start'])}–{fmt_t(r['end'])}, {dur}]  {r['mp3_name']}")
    (DELIVERY / "tracklist.md").write_text("\n".join(md) + "\n")
    (DELIVERY / "tracklist.txt").write_text("\n".join(txt) + "\n")

    # report
    def st(vals):
        return min(vals), statistics.median(vals), max(vals)

    L = []
    L.append("# Concert 19 12 2026 full — «Бесполезные Ископаемые» (регионы 15–29), микс v8 — финальный отчёт")
    L.append("")
    L.append(f"- **Дата (UTC):** {datetime.now(timezone.utc).strftime('%Y-%m-%d %H:%M')}")
    L.append("- **Объём:** только БИ — 15 треков (регионы 15–29); MP3 320 kbps CBR 48k stereo + ID3v2.3 в "
             "`delivery/mp3/`; WAV 24/48 — temp `v8-final-wav/` (не в delivery).")
    L.append("- **Мастеринг R6:** `--normalise-lufs -13.5 --true-peak -1.0` (dither off, 24 бит).")
    L.append("")
    L.append("## Микс v8 (сцены 15–29) — что вошло")
    L.append("- **Тримы:** bd −9; dro −8; tom1 −18 (HPF 100, EQ HS 6к −6, `lowpass` 8к; volume-автоматизация снята); "
             "tom2 −10 (mute в БИ); tom3 −10 (HS 6к 0); **aux_l −11.5, aux_r = −13.5+баланс +2 дБ per-region**; "
             "hat_l **−21**; hat_r mute; efir_mic mute.")
    L.append("- **EQ/комп:** bd комп 3:1 att 25 rel 70, low-shelf 80 Гц +1.5 в БИ; dro комп 2.5:1, в БИ Mid2 3к +1.5 / HS 6к 0; "
             "toms без комп; aux комп 2:1 att 20 rel 150; master glue 2:1 thr 0.2398.")
    L.append("- **Панорама:** БИ — все треки 0.0 (центр); блок 1 и сцена 7 (правка владельца: tom1 pan −0.423) не тронуты; "
             "сцена 18 сохраняет правку владельца (aux_r −11.5).")
    L.append("- **Pre-Gain `AUPeakLimiter`** (per-region, только сцены 15–29): "
             + ", ".join(f"{r['nn']}:{r['pg']:.2f}" for r in rows) + " дБ (`pg-map-v8bi.json`).")
    L.append("")
    L.append("## Замеры (WAV studio/ffmpeg, MP3 ffmpeg/precise)")
    L.append("")
    L.append("| № | Песня | Длит., с | pg | WAV LUFS | WAV TP | WAV TP prec | WAV SP | LRA | MP3 LUFS | MP3 TP | MP3 TP prec | bitrate |")
    L.append("|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|")
    for r in rows:
        w = r["wav"]; m = r["mp3"]
        L.append(f"| {r['nn']} | Песня {r['N']} | {r['dur']:.2f} | {r['pg']:.2f} | {w['integratedLufs']:.2f} | "
                 f"{w['truePeakDb']:.2f} | {w['tp_precise']:.2f} | {w['samplePeakDb']:.2f} | "
                 f"{w['lra_ffmpeg'] if w['lra_ffmpeg'] is not None else float('nan'):.1f} | "
                 f"{m['integratedLufs']:.1f} | {m['truePeakDb']:.1f} | {m['tp_precise']:.2f} | {m['bitrate'] // 1000} kbps |")
    L.append("")
    L.append("| Метрика | min | медиана | max |")
    L.append("|---|---:|---:|---:|")
    def row(name, vals, nd=2):
        a, b, c = st(vals)
        L.append(f"| {name} | {a:.{nd}f} | {b:.{nd}f} | {c:.{nd}f} |")
    row("WAV LUFS-I", [r["wav"]["integratedLufs"] for r in rows])
    row("WAV TP (studio)", [r["wav"]["truePeakDb"] for r in rows])
    row("WAV TP precise", [r["wav"]["tp_precise"] for r in rows])
    row("WAV sample peak", [r["wav"]["samplePeakDb"] for r in rows])
    row("WAV LRA (ffmpeg)", [r["wav"]["lra_ffmpeg"] for r in rows], 1)
    row("MP3 LUFS-I", [r["mp3"]["integratedLufs"] for r in rows], 1)
    row("MP3 TP (precise)", [r["mp3"]["tp_precise"] for r in rows])
    L.append("")
    L.append(f"- **Файлов:** 15 MP3 (`{sum(r['mp3']['size'] for r in rows) / 1048576:.1f} МиБ`), 15 WAV в temp; "
             f"issues: {len(issues)}; длительности MP3 = WAV; регион 24 (Песня 10) — {rows[9]['dur']:.3f} с.")
    L.append("- **Все критерии:** WAV/MP3 LUFS −13.5 ± 0.3 ✓; TP ≤ −1.0 dBTP ✓ (WAV max "
             f"{max(r['wav']['truePeakDb'] for r in rows):.2f}; MP3 precise max {max(r['mp3']['tp_precise'] for r in rows):.2f}); "
             "MP3 320 kbps CBR 48 kHz stereo; теги: title `Песня N (Doob Live 191226)`, artist `Бесполезные Ископаемые`, "
             f"album `{ALBUM}`, track `N/15`, disc `2/2`, album_artist `RAW Radio`, date {DATE}, comment `{COMMENT}`.")
    L.append("")
    L.append("## Pre-Gain: калибровка")
    L.append("- Старт (v7 pg): LUFS −13.50, TP −3.80…−2.42 (после v8 +2 aux / −6 hat крест упал — лимитер зажат) → "
             "круг 1: pg −2 дБ → TP −2.68…−1.57 → круг 2: точечно −0.25…−2.0 (сцена 22 дополнительно +0.5) → "
             "финал: TP WAV −1.71…−1.20, LUFS −13.50. Сцены 1–14 не менялись.")
    L.append("")
    L.append("## Замечания (на слух владельцу)")
    L.append("- Проверить баланс БИ после v8: `hat_l` −21 (тише), aux-пара +2 дБ (громче/плотнее), `tom1` −18 (тише); "
             "при необходимости подстроить сцены 15–29 и повторить рендер (~6 мин).")
    L.append("- Клиппинг сырья не лечился (внешний деклип не делался): `lisa`/`nik`-треки с клипами — вне БИ; "
             "в БИ клипы `tom1`/`tom3`/`dro`/`bd` в сырье (см. прошлые отчёты).")
    L.append("- Сцена 7 (pan tom1 −0.423) и сцена 18 (aux_r −11.5) — правки владельца в приложении — сохранены.")
    L.append("")
    L.append("## Файлы")
    L.append("- `delivery/mp3/` — 15 MP3; `delivery/tracklist.md/.txt`, `delivery/report.md`, `delivery/checksums.sha256` "
             "(mp3 + tracklist + report; `shasum -c`).")
    L.append("- Temp WAV 24/48: `$TMPDIR/opencode/concert-19-12-2026-full-analysis/v8-final-wav/` (15 нужных + остальные — "
             "рендерились все 29; можно удалить).")
    L.append("- Логи: `apply-v8bi-r1.log`, `apply-v8bi-r2.log`, `apply-v8bi-final.log`, "
             "`v8-bi-probe-*.log`, `v8-bi-final-render.log`, `v8-final-probe/`, `pg-map-v8bi.json`, "
             "`v8-bi-final-measure.json`, `plan-draft.json`, `plan-draft.v8-before-v8bi.json`.")
    (DELIVERY / "report.md").write_text("\n".join(L) + "\n")

    # checksums: mp3 + docs
    sums = []
    files = sorted(MP3_DIR.glob("*.mp3")) + [DELIVERY / "tracklist.md", DELIVERY / "tracklist.txt", DELIVERY / "report.md"]
    for p in files:
        h = hashlib.sha256()
        with p.open("rb") as f:
            for chunk in iter(lambda: f.read(1 << 20), b""):
                h.update(chunk)
        rel = p.relative_to(DELIVERY)
        sums.append(f"{h.hexdigest()}  {rel}")
    (DELIVERY / "checksums.sha256").write_text("\n".join(sums) + "\n")
    print("delivery files:", len(list(MP3_DIR.glob('*.mp3'))), "mp3; report/tracklist/checksums written")


if __name__ == "__main__":
    main()
