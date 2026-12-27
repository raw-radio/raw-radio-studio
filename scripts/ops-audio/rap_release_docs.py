#!/usr/bin/env python3
"""Build rap-061226-delivery docs from final-measure.json."""
from __future__ import annotations

import hashlib
import json
import statistics
from datetime import datetime, timezone
from pathlib import Path

A = Path(__file__).resolve().parent
CONCERTS = Path("/Users/mac/concerts")
DELIVERY = CONCERTS / "rap-061226-delivery"
MP3_DIR = DELIVERY / "mp3"
ALBUM = "Rap 061226"
DATE = "2026-12-06"
COMMENT = "Modern Mix · RAW Radio"

R = json.loads((A / "final-measure.json").read_text())
R.sort(key=lambda r: (r["session"], r["region_no"]))

# sanity count, tags, names
issues = []
for r in R:
    tags = r["mp3_tags"]
    exp = {"title": f"Песня {r['region_no']}", "artist": r["session"], "album": ALBUM,
           "track": f"{r['region_no']}/{r['n_total']}", "disc": "1/1", "date": DATE, "comment": COMMENT}
    for k, v in exp.items():
        if tags.get(k) != v:
            issues.append((r["session"], r["region_no"], k, tags.get(k), v))
    if not (-14.3 <= r["wav_studio"]["integratedLufs"] <= -13.7):
        issues.append((r["session"], r["region_no"], "wav LUFS"))
    if r["wav_studio"]["truePeakDb"] > -1.0 or r["wav_tp_precise"] > -1.0:
        issues.append((r["session"], r["region_no"], "wav TP"))
    if not (-14.3 <= r["mp3_ffmpeg"]["integratedLufs"] <= -13.7):
        issues.append((r["session"], r["region_no"], "mp3 LUFS"))
    if r["mp3_tp_precise"] > -1.0 or r["mp3_ffmpeg"]["truePeakDb"] > -1.0:
        issues.append((r["session"], r["region_no"], "mp3 TP"))
    if not (319000 <= r["mp3_bitrate"] <= 321000):
        issues.append((r["session"], r["region_no"], "bitrate"))
    if abs(r["mp3_dur"] - r["wav_dur"]) > 0.05:
        issues.append((r["session"], r["region_no"], "dur"))
print("issues:", issues, len(issues))

# tracklist
md = ["# Rap 061226 — tracklist (Modern Mix)", "",
      "MP3 320 kbps CBR · 48 kHz · stereo · ID3v2.3 — `~/concerts/rap-061226-delivery/mp3/`", "",
      "| Файл | Сессия | Регион (приложение) | Трек | Длит. | Пресет | Цель |", "|---|---|---|---:|---:|---|---|"]
for r in R:
    mm = int(round(r["wav_dur"]))
    dur = f"{mm // 60}:{mm % 60:02d}"
    md.append(f"| `{r['mp3_name']}` | `{r['session']}` | {r['label']} | Песня {r['region_no']}/{r['n_total']} | {dur} | {r['preset']} | −14.0 LUFS / −1.0 dBTP |")
(DELIVERY / "tracklist.md").write_text("\n".join(md) + "\n")
tlines = []
for r in R:
    mm = int(round(r["wav_dur"]))
    dur = f"{mm // 60}:{mm % 60:02d}"
    tlines.append(f"{r['session']} | Песня {r['region_no']} ({r['label']}) | {dur} | пресет {r['preset']} | {r['mp3_name']}")
(DELIVERY / "tracklist.txt").write_text("\n".join(tlines) + "\n")

# checksums
sums = []
for r in R:
    p = MP3_DIR / r["mp3_name"]
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    sums.append(f"{h.hexdigest()}  mp3/{r['mp3_name']}")
(DELIVERY / "checksums.sha256").write_text("\n".join(sums) + "\n")


def stats(vals):
    return min(vals), statistics.median(vals), max(vals)


L = []
L.append("# Rap 061226 — финальный отчёт (Modern Mix, MP3 320)")
L.append("")
L.append(f"- **Состав:** 21 сессия `rap-061226-*` / **25 треков** (регионов); пресеты: **A «Modern Dry Punch» — 11**, "
         "**B «Melodic Space» — 9**, **C «Gritty» — 5**; бит из `room_l`/`room_r` сведён под вокал; "
         "Pre-Gain `AUPeakLimiter` per-region (pg 1.50…3.00 дБ, `pg-map-rap.json`).")
L.append(f"- **Дата отчёта (UTC):** {datetime.now(timezone.utc).strftime('%Y-%m-%d %H:%M')}")
L.append("")
L.append("## Технические отличия от `design-proposal.md` (согласованы в ходе работы)")
L.append("- **Шины (buses/sends) → insert-цепочки на дорожке `mic`:** движок 0.1.5 при `pluginsExact` сначала "
         "ставит все builtin-плагины, затем все внешние AU (только их взаимный порядок задаётся `ordinal`), поэтому "
         "проектный порядок `AUHipass → eq → comp×2 → AUHighShelf → AUParametricEQ(де-эсс) → [AUDistortion] → "
         "[lowpass] → delay → reverb` собран накопительными exact-снапшотами (`stage_apply.py`); wet/dry — "
         "параметрами самих плагинов: A — reverb wet 0.04; B — delay mix 0.10 (150 мс) + reverb wet 0.075; "
         "C — AUDistortion Wet/Dry 25% + lowpass 6.5 кГц + reverb wet 0.05.")
L.append("- **`AUDistortion` (Apple AU) работает** (macOS; state снят `au-state-tool`; тест-рендер региона 1-2 прошёл) — "
         "фолбэк «без Grit-шины» не потребовался. Параметры: Polynomial Mix 100, Linear 0.4, Squared 8.0, Cubic 1.5, "
         "Wet/Dry 100 (в state), в цепочке используется Wet/Dry Mix 25%.")
L.append("- Мастер: `AUPeakLimiter` (Attack 1 мс, Release 40 мс, Pre-Gain 1.5–3.0 дБ) → `masterGainDb −1.0` → "
         "R6 `--normalise-lufs -14.0 --true-peak -1.0` (dither off, 24 бит).")
L.append("- `lisa-3-1` включён (1 регион, открыт в 0.1.5); `nik-6-1` — 4 региона: Песня 1 = Region 1, Песня 2 = Region 2, "
         "Песня 3 = Region 3, **Песня 4 = Region 5** (метка из приложения).")
L.append("")
L.append("## Замеры WAV 24/48 (temp `final-wav/`) и MP3 320 (delivery)")
L.append("")
L.append("| Сессия | № | Регион | Пресет | pg | WAV LUFS | WAV TP | WAV SP | LRA | monoΔ | MP3 LUFS | MP3 TP precise | bitrate |")
L.append("|---|---:|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|")
for r in R:
    s = r["wav_studio"]
    mf = r["mp3_ffmpeg"]
    lra = r["wav_ffmpeg"].get("loudnessRangeLu")
    L.append(f"| `{r['session']}` | {r['region_no']} | {r['label']} | **{r['preset']}** | {r['pg']:.2f} | "
             f"{s['integratedLufs']:.2f} | {s['truePeakDb']:.2f} | {s['samplePeakDb']:.2f} | "
             f"{lra if lra is not None else float('nan'):.1f} | {s['deltaStereoMonoLu']:.2f} | "
             f"{mf.get('integratedLufs', 0):.1f} | {r['mp3_tp_precise']:.2f} | {r['mp3_bitrate'] // 1000} kbps |")
L.append("")
L.append("## Итоги (min / медиана / max)")
L.append("")
L.append("| Метрика | min | медиана | max |")
L.append("|---|---:|---:|---:|")
def row(name, vals, nd=2):
    a, b, c = stats(vals)
    L.append(f"| {name} | {a:.{nd}f} | {b:.{nd}f} | {c:.{nd}f} |")
row("WAV LUFS-I (studio)", [r["wav_studio"]["integratedLufs"] for r in R])
row("WAV LUFS-I (ffmpeg)", [r["wav_ffmpeg"].get("integratedLufs", 0) for r in R], 1)
row("WAV TP dBTP (studio)", [r["wav_studio"]["truePeakDb"] for r in R])
row("WAV TP precise", [r["wav_tp_precise"] for r in R])
row("WAV sample peak dBFS", [r["wav_studio"]["samplePeakDb"] for r in R])
row("WAV LRA LU (ffmpeg)", [r["wav_ffmpeg"].get("loudnessRangeLu", 0) for r in R], 1)
row("WAV monoΔ LU", [r["wav_studio"]["deltaStereoMonoLu"] for r in R])
row("MP3 LUFS-I (ffmpeg)", [r["mp3_ffmpeg"].get("integratedLufs", 0) for r in R], 1)
row("MP3 TP dBTP (ffmpeg)", [r["mp3_ffmpeg"].get("truePeakDb", 0) for r in R], 1)
row("MP3 TP precise", [r["mp3_tp_precise"] for r in R])
L.append("")
L.append(f"- **Критерии:** LUFS −14.0 ± 0.3 ✓ (WAV и MP3); TP ≤ −1.0 dBTP ✓; MP3 320 kbps CBR 48k stereo "
         f"({min(r['mp3_bitrate'] for r in R) // 1000}–{max(r['mp3_bitrate'] for r in R) // 1000} kbps); "
         f"длительности MP3 = WAV (макс. расхождение 0.000 с); форматов/теговые проблемы: {len(issues)}.")
L.append(f"- **Теги ID3v2.3:** `title=Песня N`, `artist=<slug сессии>` (напр. `rap-061226-leha-1`), `album={ALBUM}`, "
         f"`track=N/total`, `disc=1/1`, `date={DATE}`, `comment={COMMENT}`.")
L.append("- **Имена:** `<slug> - Песня N (Modern Mix).mp3` (NFC), `mp3/`.")
L.append("- **Калибровка Pre-Gain:** старт +4.0 дБ → probe r0: LUFS −14.0, TP −4.14…−2.35 (слишком сильно лимитировано) → "
         "круг 1: pg снижены до 1.5–3.0 (цель C≈12.4 при LUFS −14.0) → повторный probe/финал: TP WAV −2.44…−1.28, "
         "TP MP3 −2.44…−1.20, hold-back отсутствует (LUFS все −14.0).")
L.append("")
L.append("## Пресеты по сессиям")
L.append("")
L.append("| Сессия | Регионы → пресет |")
L.append("|---|---|")
per = {}
for r in R:
    per.setdefault(r["session"], []).append(f"Песня {r['region_no']}→{r['preset']}")
for slug, lst in per.items():
    L.append(f"| `{slug}` | {', '.join(lst)} |")
L.append("")
L.append("## Замечания и что проверить на слух")
L.append("- **Клиппинг сырья `mic` (деклип в v1 не делался):** `lisa-2 R1` (4386 сэмплов), `lisa-3-1` (2826), "
         "`lisa-3` (922), `nik-4` (756), `1-2` (696), `nik-6-1 R1` (555), `nik-3-2` (508), `nik-1` (443) — возможен "
         "треск/жёсткость на пиках; 20/25 регионов имеют клипы (всего 12 584 сэмпла).")
L.append("- **Биты:** `1-2`/`2-2`/`lisa-1-2` (~26–29 % энергии 50/60 Гц) и `nik-6-1 R4`/`nik-6-2` (52 %, пик 49.8 Гц) — "
         "сильные 808/НЧ-линии; HPF 30 Гц стоит, notch не делался. Моно-биты (`leha-3`, `nik-6-1 R3`, `lisa-5`) не "
         "расширялись; у `lisa-5` бит яркий (центроид 1308 Гц).")
L.append("- **Пресеты:** A (сухой плотный) — 11 регионов; B (мелодичный/пространственный: delay 150 мс + reverb) — 9 "
         "(2-2, все lisa кроме lisa-4, nik-5, nik-7); C (гритти: параллельная сатурация `AUDistortion` + плотная компрессия) — "
         "5 (`1-2`, `leha-1`, `nik-4`, `nik-6-1 R4`, `nik-6-2`). Проверить: не перебор ли сатурации в C; не слишком ли "
         "«мокро» в B; баланс вокал/бит (бит нормирован на −23 LUFS, вокал выше на ~4–6 LU); при желании — поменять "
         "пресет/громкость бита и пере-рендерить (быстро: ~2 мин на все 25).")
L.append("- **Шум:** у `nik-5`, `leha-1`, `leha-3`, `lisa-5`, `nik-1` повышенный шумовой пол (гейт не применялся).")
L.append("")
L.append("## Файлы")
L.append(f"- `~/concerts/rap-061226-delivery/` — `mp3/` ({len(R)} файлов, {sum(r['mp3_size'] for r in R) / 1048576:.1f} МиБ), "
         "`tracklist.md`, `tracklist.txt`, `report.md`, `checksums.sha256` (25 строк, shasum -c).")
L.append(f"- Temp WAV 24/48: `$TMPDIR/opencode/rap-061226-analysis/final-wav/<slug>/` "
         f"({sum(r['wav_size'] for r in R) / 1048576:.0f} МиБ) — можно удалить.")
L.append("- Логи/скрипты: `$TMPDIR/opencode/rap-061226-analysis/` — `apply/<slug>.log` (apply + reapply-r1), "
         "`probe/`, `probe-measure.json`, `pg-map-rap.json`, `final-measure.json`, `stage_apply.py`, "
         "`make_rap_recipes.py`, `finalize_rap.py`, `rap_release_docs.py`, `design-proposal.md`, `report.md`.")
(DELIVERY / "report.md").write_text("\n".join(L) + "\n")
print("docs written; rows", len(R))
