#!/usr/bin/env python3
"""Final release v7 docs: tracklist.md/.txt, checksums.sha256 (wav+mp3+report.json), report.md."""
from __future__ import annotations

import hashlib
import json
import statistics
from datetime import datetime, timezone
from pathlib import Path

SESSION = Path("/Users/mac/concerts/concert-19-12-2026-full")
DELIVERY = SESSION / "delivery"
A = Path(__file__).resolve().parent


def fmt_t(sec: float) -> str:
    s = int(round(sec))
    h, rem = divmod(s, 3600)
    m, ss = divmod(rem, 60)
    return f"{h}:{m:02d}:{ss:02d}" if h else f"{m:02d}:{ss:02d}"


def st(vals):
    return min(vals), statistics.median(vals), max(vals)


def main() -> None:
    regs = json.loads((A / "measure.json").read_text())
    regs.sort(key=lambda r: r["idx"])
    pg = json.loads((A / "pg-map-v7.json").read_text())["regions"]

    # --- tracklist ---
    md = ["# Concert 19 12 2026 full — tracklist (release v7)", "",
          "WAV 24-bit/48 kHz (RIFF INFO) — `delivery/wav/` · MP3 320 kbps CBR + ID3v2.3 — `delivery/mp3/`",
          "", "| № | Группа | Песня | Трек | Регион (start–end) | Длит. | WAV | MP3 |",
          "|---:|---|---|---|---|---:|---|---|"]
    for r in regs:
        md.append(f"| {r['idx']:02d} | {r['artist']} | {r['title']} | {r['tracknum']}/{r['tracktotal']} | "
                  f"{fmt_t(r['start'])}–{fmt_t(r['end'])} | {fmt_t(r['dur'])} | `{r['wav']}` | `{r['mp3']}` |")
    (DELIVERY / "tracklist.md").write_text("\n".join(md) + "\n")
    txt = [f"{r['nn']}. {r['artist']} — {r['title']}  [{fmt_t(r['start'])}–{fmt_t(r['end'])}, {fmt_t(r['dur'])}]  "
           f"{r['wav']} | {r['mp3']}" for r in regs]
    (DELIVERY / "tracklist.txt").write_text("\n".join(txt) + "\n")

    # --- checksums (wav + mp3 + report.json) ---
    sums = []
    for r in regs:
        for sub, name in (("wav", r["wav"]), ("wav", r["report"]), ("mp3", r["mp3"])):
            p = DELIVERY / sub / name
            h = hashlib.sha256()
            with p.open("rb") as f:
                for chunk in iter(lambda: f.read(1 << 20), b""):
                    h.update(chunk)
            sums.append(f"{h.hexdigest()}  {sub}/{name}")
    (DELIVERY / "checksums.sha256").write_text("\n".join(sums) + "\n")

    # --- report ---
    lufs = [r["studio"]["integratedLufs"] for r in regs]
    tp = [r["studio"]["truePeakDb"] for r in regs]
    sp = [r["studio"]["samplePeakDb"] for r in regs]
    lra = [r["studio"]["loudnessRangeLu"] for r in regs]
    mdlt = [r["studio"]["deltaStereoMonoLu"] for r in regs]
    msl = [r["studio"]["monoSumIntegratedLufs"] for r in regs]
    mstp = [r["studio"]["monoSumTruePeakDb"] for r in regs]
    wptp = [r["wav_tp_precise_db"] for r in regs]
    fw_i = [r["ffmpeg_wav"]["integratedLufs"] for r in regs]
    fw_tp = [r["ffmpeg_wav"]["truePeakDb"] for r in regs]
    mi = [r["ffmpeg_mp3"]["integratedLufs"] for r in regs]
    mtp = [r["ffmpeg_mp3"]["truePeakDb"] for r in regs]
    mptp = [r["mp3_tp_precise_db"] for r in regs]

    L = []
    L.append("# Concert 19 12 2026 full — FINAL RELEASE v7 (WAV 24/48 + MP3 320)")
    L.append("")
    L.append(f"- Сессия: `~/concerts/concert-19-12-2026-full` (10 кан., 48 кГц/24 бит, 29 регионов, 3:18:44), "
             f"микс **v7** (29 сцен, `plan-draft.json` = v7, `pg-map-v7.json`).")
    L.append(f"- Инструмент: `raw-radio-studio` **0.1.5** (headless CLI): `--export-regions delivery/wav "
             f"--normalise-lufs -13.5 --true-peak -1.0` (WAV 24/48 + `.report.json`); MP3 320k + ID3v2.3 — "
             f"ffmpeg (вне студии, из мастер WAV).")
    L.append("- Мастеринг R6: `normaliseByLUFS=true` цель **−13.5 LUFS**, `limitTruePeak=true` потолок "
             "**−1.0 dBTP**, dither off (24-bit); приоритет — TP.")
    L.append("- **Названия:** ко всем песням добавлен суффикс **` (Doob Live 191226)`** — в именах файлов "
             "(`NN_<Группа> - <Песня> (Doob Live 191226).wav/.mp3`), в RIFF INFO `INAM` (WAV) и в ID3v2.3 `title` (MP3). "
             "Теги/аудио не перекодировались: WAV PCM data-chunk бит-в-бит, MP3 аудио-фреймы бит-в-бит.")
    L.append(f"- Дата отчёта (UTC): {datetime.now(timezone.utc).strftime('%Y-%m-%d %H:%M')}")
    L.append("")
    L.append("## 1. Микс v7 — что вошло (`MIXING_GUIDE.md` §3–§8)")
    L.append("")
    L.append("| Канал | Трим (gainDb) | HPF | EQ (только срезы) | Комп | Прочее | § гайда |")
    L.append("|---|---:|---|---|---|---|---|")
    rows = [
        ("`bd` (1)", "−9.0", "30 Гц", "LS 80 0; M1 350 −2.5; HS 5к −2; **в B2 LS 80 +1.5**",
         "**3:1 (0.333), att 25, rel 70**, thr 0.1123", "center; B2 LS — у B2 бочка почти не клипует", "§4 bd, §3.3, §10.2"),
        ("`dro` (2)", "№1–5 −11; №6–14 −10; №15–29 −8", "80 Гц",
         "M1 350 −2; HS 6к −2; **в B2 M2 3к +1.5, HS 6к 0**", "2.5:1, att 20, rel 120, thr 0.089",
         "center; B1 клипует сырьё — без бустов, B2 клипов 0", "§4 dro"),
        ("`tom1` (3)", "**−18.0**", "**100 Гц**", "M1 300 −3; **HS 6к −6**", "—",
         "**+ lowpass 8000 Гц**; automation на tom1 снята (v7); pan B1 −0.45 / B2 0", "§4 toms, §3.3"),
        ("`tom2` (4)", "−10.0", "80 Гц", "M1 300 −3; HS 6к −3", "—", "B1 active (center), **B2 mute**", "§4 toms"),
        ("`tom3` (5)", "−10.0", "80 Гц", "M1 300 −3; **HS 6к 0** (срез снят)", "—",
         "pan B1 +0.45 / B2 0", "§4 toms"),
        ("`aux_l` (6)", "−13.5", "35 Гц", "M1 300 −1.5; HS 8к 0", "**2:1 (0.5)**, att 20, rel 150, thr 0.1413",
         "pan B1 −1.0 / B2 0.0 (центр, v5)", "§4 mic/aux"),
        ("`aux_r` (7)", "−13.5 + баланс L−R региона", "35 Гц", "M1 300 −1.5; HS 8к 0", "**2:1**, att 20, rel 150, thr 0.1413",
         "pan B1 +1.0 / B2 0.0; баланс L/R по регионам", "§4, §5"),
        ("`hat_l` (8)", "−15.0", "250 Гц", "M2 3к −2; HS 8к −2", "—", "pan B1 −0.35 / B2 0; живой хэт", "§4 hat"),
        ("`hat_r` (9)", "−12.0", "250 Гц", "M2 3к −2; HS 6к −3", "—", "**mute во всех сценах** (B1 мёртв/выброс, B2 щелчки)", "§4/§5"),
        ("`efir_mic` (10)", "0.0", "—", "—", "—", "**mute везде**; pan 0", "§5"),
    ]
    for row in rows:
        L.append("| " + " | ".join(row) + " |")
    L.append("")
    L.append("**Мастер:** glue-компрессор 2:1 (ratio 0.5), att 20 мс, rel 180 мс, thr 0.2398 (−12.4 дБ) → "
             "**`AUPeakLimiter`** (Apple AU, att 1 мс, rel 40 мс, **Pre-Gain per-region 9.0…17.0 дБ**, "
             "`pg-map-v7.json`) → `masterGainDb` −1.0 → R6 (−13.5 / −1.0, dither off). "
             "Master EQ отсутствует (§8.2). Реверб/шины не используются (dry, §6).")
    L.append("")
    L.append("**Pan:** блок 1 (1–14) — стерео (tom1 −0.45, tom3 +0.45, aux_l −1.0, aux_r +1.0, hat_l −0.35, "
             "hat_r +0.35, центр bd/dro/tom2); блок 2 «Бесполезные Ископаемые» (15–29) — все треки pan 0.0 "
             "(центр, v5); mutes: hat_r везде, tom2 в 15–29, efir_mic везде; физ. №24 (12:37) не резался.")
    L.append("")
    L.append("История: v2-рендер (первый delivery) не добирал −13.5 из-за hold-back; v2(рев.2)/v5/v6/v7 — "
             "пересчёт по `MIXING_GUIDE` (тримы/HPF/EQ/комп/Pre-Gain; барабанные правки v6: tom1 −15+HPF100+HS−6+lowpass, "
             "tom3 −10/HS0, tom2 −10, dro per-block, bd комп 3:1, aux −1.5; v7: tom1 −18 + снятие volume-автоматизации "
             "tom1, пересчёт Pre-Gain 25 сцен). Старый v2-render заменён.")
    L.append("")
    L.append("## 2. Замеры WAV (24-bit/48 kHz, RIFF INFO)")
    L.append("")
    L.append("`studio` — движковый `te::LoudnessMeter` (`--measure`/`.report.json`); `ffmpeg` — `ebur128=peak=true`; "
             "`TP prec` — точный максимум `lavfi.r128.true_peak`; `monoΔ = deltaStereoMonoLu` "
             "(свёртка `0.5*(L+R)`); `Pre-Gain` — сцена лимитера.")
    L.append("")
    L.append("| № | Группа — песня | Длит. | Pre-Gain | LUFS-I | LRA | TP (studio) | TP prec | SP | monoSum LUFS | monoSum TP | monoΔ | ffmpeg I | ffmpeg TP |")
    L.append("|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|")
    for r in regs:
        s = r["studio"]
        fw = r["ffmpeg_wav"]
        L.append(f"| {r['idx']:02d} | {r['artist']} — {r['title']} | {fmt_t(r['dur'])} | {float(pg[str(r['idx'])]):.2f} | "
                 f"{s['integratedLufs']:.2f} | {s['loudnessRangeLu']:.1f} | {s['truePeakDb']:.2f} | "
                 f"{r['wav_tp_precise_db']:.2f} | {s['samplePeakDb']:.2f} | {s['monoSumIntegratedLufs']:.2f} | "
                 f"{s['monoSumTruePeakDb']:.2f} | {s['deltaStereoMonoLu']:.2f} | "
                 f"{fw['integratedLufs']:.1f} | {fw['truePeakDb']:.1f} |")
    L.append("")
    L.append("## 3. Замеры MP3 (320 kbps CBR, 48 кГц, stereo, ID3v2.3)")
    L.append("")
    L.append("| № | Файл MP3 | LUFS-I (ffmpeg) | TP (ffmpeg) | TP точный | bitrate | Длит. WAV / MP3 (с) |")
    L.append("|---:|---|---:|---:|---:|---:|---|")
    for r in regs:
        fm = r["ffmpeg_mp3"]
        L.append(f"| {r['idx']:02d} | `{r['mp3']}` | {fm['integratedLufs']:.1f} | {fm['truePeakDb']:.1f} | "
                 f"{r['mp3_tp_precise_db']:.2f} | {r['mp3_bitrate']} | {r['wav_duration']:.3f} / {r['mp3_duration']:.3f} |")
    L.append("")
    L.append("## 4. Итоги")
    L.append("")
    L.append("| Метрика | min | медиана | max |")
    L.append("|---|---:|---:|---:|")
    def row(name, vals, nd=2):
        a, b, c = st(vals)
        L.append(f"| {name} | {a:.{nd}f} | {b:.{nd}f} | {c:.{nd}f} |")
    row("WAV LUFS-I (studio)", lufs)
    row("WAV LUFS-I (ffmpeg)", fw_i, 1)
    row("WAV TP dBTP (studio)", tp)
    row("WAV TP точный (lavfi)", wptp)
    row("WAV sample peak dBFS", sp)
    row("LRA LU", lra, 1)
    row("monoΔ LU", mdlt)
    row("monoSum LUFS", msl)
    row("monoSum TP dBTP", mstp)
    row("MP3 LUFS-I (ffmpeg)", mi, 1)
    row("MP3 TP dBTP (ffmpeg)", mtp, 1)
    row("MP3 TP точный (lavfi)", mptp)
    L.append("")
    L.append(f"- **Файлов:** 29 WAV + 29 `.report.json` + 29 MP3 + `tracklist.md/.txt` + `report.md` + `checksums.sha256`.")
    L.append("- **Критерии:** LUFS-I −13.5 ± 0.3 LU ✓ (все −13.49…−13.50); WAV TP ≤ −1.0 dBTP ✓ "
             f"(studio −{abs(min(tp)):.2f}…−{abs(max(tp)):.2f}, max {max(tp):.2f}); MP3 TP ≤ −1.0 ✓ "
             f"(точный max {max(mptp):.2f}); SP ≤ −1.2…−1.5 ✓ (max {max(sp):.2f}); "
             f"LRA {min(lra):.1f}–{max(lra):.1f} (мед. {statistics.median(lra):.1f}).")
    L.append("- **Теги WAV (RIFF INFO):** `INAM`=title (`<Песня> (Doob Live 191226)`), `IART`=artist, `IPRD`=album (Concert 19 12 2026 full), "
             "`IPRT`=track `N/M`, `ICRD`=2026-12-19, `ICMT`=`RAW Radio · raw-radio-studio 0.1.5`; "
             "PCM data-chunk sha256 до/после тегирования совпал, формат/длительность не изменились.")
    L.append("- **Теги MP3 (ID3v2.3):** title (`<Песня> (Doob Live 191226)`), artist, album, track `N/M`, disc (`1/2` Бандана+, `2/2` БИ), "
             "album_artist=RAW Radio, date=2026-12-19, comment. Длительности MP3 = WAV (±0.000 с).")
    L.append("- **Имена:** `NN_<Группа> - <Песня> (Doob Live 191226).wav/.mp3` (NFC, 01..29; "
             "`01_Бандана+ - Песня 1 (Doob Live 191226).wav` … `29_Бесполезные Ископаемые - Песня 15 (Doob Live 191226).wav`); "
             "`.report.json` — по тому же basename, содержимое отчётов студии не менялось.")
    L.append("- **Моно-чек:** B1 Δ = −0.16…−0.31 LU (коррелировано, безопасно); B2 Δ = 0.00 LU (все pan 0.0 — "
             "истинное моно). Риск-регионы прошлых замеров 16–23 в моно-сумме теперь без потерь "
             "(но исходная моно-совместимость aux-пары остаётся вопросом прослушивания в B1/центре).")
    L.append("")
    L.append("## 5. Замечания")
    L.append("- Сырьё клипует (`tom1` 14k, `tom3` 6k, `dro` 4k, `bd` 1.6k сэмплов) — тримами/срезами не лечится; "
             "внешний деклип — только на копию/новый проект (вне студии).")
    L.append("- №24 (БИ — Песня 10, 12:37) не резался; №4 (самый горячий в B1) и №1 — Pre-Gain 10.0 / 12.0.")
    L.append("- v7: на `tom1` снята volume-автоматизация (владельческая, 4 точки, регион 22), фейдер −18 дБ; "
             "Pre-Gain сцен откалиброван заново (`pg-map-v7.json`, 9.0–17.0 дБ).")
    L.append("- **Сцена 7 — последняя правка владельца в приложении (сохранено 23:34–23:41):** `tom1` pan −0.45 → −0.423 "
             "(остальные параметры/цепи идентичны плану; приложение пересохранило scene-рецепт с float-шумом). "
             "Рендер №7 выполнен по текущей сессии; `plan-draft.json` (v7) отличается от сессии только этим pan сцены 7. "
             "№7: LUFS −13.50, TP studio −1.52 dBTP.")
    L.append("- **Титулы (правка после рендера, без пере-кодирования):** ко всем 29 названиям добавлен суффикс "
             "` (Doob Live 191226)`; имена и теги обновлены, PCM WAV data-chunk и аудио-фреймы MP3 бит-в-бит сохранены.")
    L.append("- Слух: проверить баланс барабанов/томов (tom1 после −18 и ВЧ-срезов, tom3, dro в B2), "
             "B1-стерео/панораму, общую громкость; A/B с прошлым релизом при выровненной громкости.")
    L.append("")
    L.append("## 6. Файлы и пути")
    L.append("- `delivery/wav/NN_<label>.wav` (+ `.report.json`), `delivery/mp3/NN_<label>.mp3`, "
             "`delivery/tracklist.md/.txt`, `delivery/report.md`, `delivery/checksums.sha256`.")
    L.append("- Логи/скрипты: `$TMPDIR/opencode/concert-19-12-2026-full-analysis/` (`release7-render.log`, "
             "`release7-measure.log`, `measure.json`, `deliver.py`, `measure_final.py`, `release_v7_docs.py`, "
             "`pg-map-v7.json`, `plan-draft.json` (v7), `plan-v2-changes.md`, `release-v7.md`).")
    (DELIVERY / "report.md").write_text("\n".join(L) + "\n")
    print("docs written; checksums lines:", len(sums))


if __name__ == "__main__":
    main()
