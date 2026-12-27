# AUDIO_PLAYBOOK — обработка звука в raw-radio-studio (плейбук сессий, «одним экраном»)

Компактная память между сессиями: рабочий воркфлоу, проверенные числа, грабли. Числа — из отчётов
сессий 2026-12-26/27 и скриптов `scripts/ops-audio/` (перенесены из `$TMPDIR/opencode/*-analysis`).
Канон метода — `MIXING_GUIDE.md`; здесь — что именно сработало.

**Карта знаний:** звук/обработка → этот файл · внешние источники и research → `SOURCES.md` ·
код/сборка/процесс → `DEV_PLAYBOOK.md` · параметры → `presets/` · скрипты → `scripts/ops-audio/` ·
скиллы → `docs/skills/` (`audio-playbook`, `studio-dev`).

## 1. TL;DR — воркфлоу

```bash
BIN=/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio
S=~/concerts/<slug>                       # ~/concerts — ТОЛЬКО по явному разрешению владельца
cp -R "$S/studio" "$S/studio.before-mix"  # 0. бэкап ОБЯЗАТЕЛЕН перед --apply-mix (GUI сессии закрыты)
# 1. анализ (read-only): analyze*.py -> метрики/отчёты в-analysis каталог
# 2. план: MixRecipe v5 (JSON, сцены per-region) + validate_recipe.py
"$BIN" --open-project "$S" --apply-mix plan.json       # 3. применить (один писатель!)
"$BIN" --open-project "$S" --verify                    # 4. verify -> {"ok":true,...}
"$BIN" --open-project "$S" --export-regions "$PROBE" --normalise-lufs -13.5 --true-peak -1.0  # 5. probe-рендер в temp
# 6. замер: <wav>.report.json (measured) + ffmpeg -hide_banner -nostats -i f.wav -af ebur128=peak=true -f null -
# 7. Pre-Gain калибровка (hold-back: R6 не добирает LUFS) -> повтор 3–5
# 8. финальный рендер (0.1.7+: рядом с WAV пишется MP3 320 + <name>.report.json; --no-mp3 выключает)
# 9. доставка: files + tracklist.md/.txt + report.md + checksums.sha256 (shasum -c)
```

Где что лежит:
- канон: `docs/MIXING_GUIDE.md`, `MONO_CHECK.md`, `PLUGIN_SET.md`, `USAGE_RU.md` §21 (MP3), `MANUAL_TEST_MP3.md`;
- пресеты: `docs/presets/*.json` (+ `README.md`); скрипты: `scripts/ops-audio/` (+ `README.md`);
- временные analysis-каталоги: `$TMPDIR/opencode/concert-19-12-2026-full-analysis/`,
  `$TMPDIR/opencode/rap-061226-analysis/` — **временно** (чистить; главное уже в `docs/presets` и `scripts/ops-audio`);
- XR18: `~/concerts/_acceptance/ROUTING_XR18.md` + `~/concerts/_acceptance/loopback/` (`osc_probe.py`,
  `osc_set.py` — dry-run/снимок/откат).

Правила: один писатель на сессию (GUI закрыт перед CLI); `--apply-mix` пишет в `studio/`, сырьё
(`record.json`, `audiofiles/`) не трогается (сверять fingerprint); `~/concerts` — только по явному
разрешению владельца; temp WAV после доставки удалять; `playback_selftest` — известный флейк ASan.

## 2. Концертный пайплайн (`concert-19-12-2026-full`: 10 кан., 3:18:44, 29 регионов)

Сессия: `~/concerts/concert-19-12-2026-full`, 10 кан. (9 рабочих + `efir_mic` mute), 48 кГц/24 бит,
29 регионов = треки (маркеры `kind:"region"` в `studio/notes.json`: `Region N` / метки, регионы 1–14
«Бандана+», 15–29 «Бесполезные Ископаемые»; разрыв 4204–6403 с не размечен).

Шаги: (1) `analyze.py` — per-region метрики (RMS/peak/TP-est/LUFS/bleed/клипы) → `regions-metrics.json`;
(2) `analyze_drums2.py` — spill хэта/баланс томов; (3) черновик MixRecipe v5 (`make_plan_v2.py`):
сцены per-region, gain staging, HPF/EQ/комп, мастер; (4) `--apply-mix` + `--verify`; (5) probe-рендер
всех 29 в temp → замер → **перекалибровка Pre-Gain лимитера**; (6) финальный рендер `--export-regions`
(0.1.7: WAV 24/48 + MP3 320 + `.report.json` по умолчанию); (7) доставка `delivery/{wav,mp3}/`,
tracklist, report.md, checksums.

Цели: **−13.5 LUFS** / **−1.0 dBTP** (ceiling важнее цели: лучше −15 LUFS и TP −1.0, чем перегруз).

Числа v8 (финал; диапазоны — `docs/presets/concert-mix-v8.json`):
- **Тримы: база −12 dBFS** (peak → −12 по max-peak регионов), затем правки владельца: `bd −9`,
  `dro` −11 (№1–5) / −10 (№6–14) / −8 (БИ), `tom1 −18`, `tom2 −10`, `tom3 −10`, `aux_l` −13.5 (Б1) / −11.5
  (БИ), `aux_r = −13.5 + balance(L−R)` per-region (БИ: +2.0 дБ), `hat_l` −15 (Б1) / −21 (БИ), `hat_r` −12,
  `efir_mic` 0.
- **HPF (`AUHipass`, Resonance 0):** bd 30 · dro 80 · tom1/2/3 80 (tom1 100 в v6+) · hat_l/hat_r 250 ·
  aux 35 · `efir_mic` mute.
- **EQ:** только срезы (v2); `tom1`: HS 6к −6 + `lowpass` 8000 Гц; `tom3`: HS 6к 0; в БИ `dro` Mid2 3к +1.5,
  HS 6к 0, `bd` LS 80 +1.5.
- **Компрессоры (builtin `compressor`, raw ratio = 1/N):** bd `0.1123`, 3:1, att 25, rel 70 (с v6; в v2
  было 2.5:1 att 15 rel 80) · dro `0.089`, 2.5:1, att 20, rel 120 · aux_l/aux_r `0.1413`, 2:1, att 20, rel 150.
  Томы/хэты — без компрессора. Пороги = порог v1 × 0.63096 (−4 дБ под сдвиг тримов).
- **Мастер:** glue `compressor` 2:1 (`0.5`), att 20, rel 180, thr `0.2398`; затем **`AUPeakLimiter`**
  (att 1 мс, rel 40 мс) с **Pre-Gain per-scene** (state `AUPeakLimiter-pg<N>.json`); `masterGainDb −1.0`;
  R6 `--normalise-lufs -13.5 --true-peak -1.0` (dither off). Master EQ не нужен.
- **Pan:** Б1 как в v5 (`tom1 −0.45`, `tom3 +0.45`, `aux_l −1`, `aux_r +1`, `hat_l −0.35`, `hat_r +0.35`);
  **БИ (15–29): все pan = 0.0** (центр; блок в моно). Сцена 7 — правка владельца `tom1 pan −0.423`.
- **Mute:** `hat_r` mute везде (мёртв/щёлкает; выброс 20:08–25:15 в №3–4); `tom2` mute в БИ (мёртв в Б2);
  `efir_mic` mute везде.
- **Pre-Gain-калибровка (hold-back):** `limitTruePeak` = hold-back усиления, не лимитер → если LUFS <
  цели, поднимать Pre-Gain на `(C − 12.3)/0.5` дБ (шаг 0.25, C = TP−LUFS), приоритет TP ≤ −1.0.
  Карты: v2 `7.25…14.75`, v7 `9.0…17.0` (25 сцен изменились), v8-БИ `10.0…14.25` (2 круга от карты v7:
  −2 дБ всем → точечно −0.25…−2.0).
- **Моно-чек:** `--measure` → `deltaStereoMonoLu` в `.report.json` (`MONO_CHECK.md`); v7: Б1 −0.16…−0.31,
  Б2 0.00; v8-БИ 0.00.
- **Замеры v8-БИ (15 треков):** WAV LUFS −13.50 все, TP studio −1.71…−1.39 (precise −1.713…−1.34),
  SP max −1.91, LRA 3.5–10.4; MP3 LUFS −13.5, TP precise −1.863…−1.351, bitrate 320.0–320.1 kbps,
  длительности = WAV. 0 issues.
- **MP3 320 + ID3v2.3** (0.1.7; v7/v8 собирались ffmpeg `libmp3lame -id3v2_version 3 -write_id3v1 0`):
  `title`=метка региона (+ суффикс ` (Doob Live 191226)` в v7), `artist`=группа, `album`
  `Concert 19 12 2026 full`, `track N/15`, `disc 2/2`, `album_artist RAW Radio`, `date 2026-12-19`,
  `comment Modern Mix · RAW Radio`; имена `NN_<label>.wav/.mp3/.report.json` (NFC).
- **Клиппинг сырья** не лечится тримом (tom1 14 183 сэмпла/29 рег., tom3 6 103/29, bd 21 рег., hat_r
  199 450; `dro` клипует только №1–5). Внешний деклип — опционально, вне студии.

## 3. Rap-пайплайн (`rap-061226-*`: 21 сессия / 25 регионов; Quality V2 + fade-out)

- **`room_l/room_r` = stereo-бит (минус)**, не зал (когерентность с `mic` 0.001–0.003, непрерывен в
  паузах, темпы/808). `mic` (track 1) — вокал. Бит: pan −1/+1, `AUHipass` 30 Гц, gain =
  **−23.0 − room_LUFS** (оба канала).
- **Вокал:** вход `mic` RMS речи → **−22.5 dBFS** (gain сцены = −22.5 − rms_active_dbfs); один пресет
  на всех (A/B/C, `AUDistortion`, delay/chorus убраны):
  `AUHipass 90–115` (115 — bleed `lisa-1-2/2/3/3-1/5`; 90 f0<160; 95 f0<200; 100 иначе) →
  `eq`: Mid1 **325 Гц −2.0**, Mid2 **3750 Гц +1.0…+1.5** (0 у `lisa-2/3/3-1`) →
  `compressor`: **3:1 (0.333)**, att 10, rel 90, thr **0.158**, out **+2.5 дБ** (GR 3–5) →
  `AUHighShelfFilter` **10к +1.0** (только f0<200) → `AUParametricEQ` де-эсс **6500 Q3 −2.0…−3.0** →
  `reverb`: room **0.32**, damp **0.55**, wet **0.03**, dry 0.5, width 0.9, mode 0.
- **Мастер:** `AUPeakLimiter` (Pre-Gain per-region **2.0–5.5 дБ**, после fade у 4 регионов выше:
  1-2 → 5.5, lisa-1-2 → 4.5, lisa-5 → 3.5, leha-1 → 2.5) → `masterGainDb −1.0` → R6
  **−14.0 LUFS / −1.0 dBTP**.
- **Порядок цепочки в 0.1.5:** свежий `--apply-mix` кладёт builtin раньше external →
  **staged apply `pluginsExact`-снапшотами** (`stage_apply.py` / `apply_all.py`), затем полный рецепт.
- **Fade-out:** `automation[]` на `mic` + `pairAutomation[]` `pair_room` (2 точки, `curve 0`, от
  `regionEnd − 4.0 с` на уровне сцены до `regionEnd` **−60 дБ**); добавлено 18 сессиям / 22 регионам,
  3 авторские (`1-2`, `2-2`, `leha-2`) не тронуты. Pre-Gain правится спарс-рецептом (`fix_pg_fade.py`,
  сохраняет кривые).
- **Замеры V2+fade (финал):** WAV LUFS −14.00…−13.99, TP −2.82…−1.14; MP3 LUFS −14.0, TP precise
  −2.58…−1.11; 320 kbps, 25 файлов (92.7 МиБ), 0 issues. (V2 без fade: WAV TP −2.08…−1.35, MP3 −2.05…−1.32.)
- **Теги:** `title=Песня N`, `artist=<slug>`, `album=Rap 061226`, `track N/total`, `disc 1/1`,
  `date=2026-12-06`, `comment=Modern Mix · RAW Radio`; доставка `~/concerts/rap-061226-delivery/`.
- Не сделано: гейт на шумных (`nik-5`, `leha-1/3`, `lisa-5`, `nik-1`), деклип клипов сырья, notch 50/60 Гц.

## 4. XR18 (пульт; студией НЕ управляется)

Доступ: `192.168.2.70:10024` OSC/UDP, fw **1.26**, 18×18 USB @ 48 кГц. Инструменты в
`~/concerts/_acceptance/loopback/`: `osc_probe.py` (read-only), `osc_set.py` (**dry-run по умолчанию**,
`--apply` → сам снимает snapshot и печатает откат). Правила/таблица OSC — `_acceptance/ROUTING_XR18.md`:
`/routing/usb/NN/pos` (`0`=AIN, **`2`=IN**, `6`=POSTEQ, `10`=POST), `/routing/usb/NN/src` (0–15=Ch01–16,
16–17=AuxL/R, 18–25=Fx1L…Fx4R). **Перед любой правкой — снимок; откат — `--restore <snap> --apply`.**

Запись через USB: tap **PreEQ = сухой** (обработка пульта на записанный файл не влияет); wet — только
через офлайн-проход (USB return → канал → FX → USB send POST → запись → выравнивание → verify).

**Цепь для записи/мастеринга через пульт (владелец одобрил, путь «A»)** — полный JSON:
`docs/presets/xr18-vocal-chain.json`. Канал: HPF 90–100 → Gate EXP2 thr −50…−45, range −15…−10,
key HPF 150 → PEQ 110, **300 −2.5**, **4к +2.5**, HS 9–10к +1.5…2 → Comp 3:1 att 10–15 rel 80–120,
GR 3–5, makeup +2…4. FX: **1 Tube Stage** (DRIVE 18–22, EVEN 20, ODD 25, GAIN −2, LO/HI CUT 90/13к) →
**2 DeEsser** (Male, Lo-Band 2, Hi-Band 4) → **3 Fair Compressor** (INPUT +10, THRESH 3–4, TIME 3,
OUTPUT +4…6, BIAS/BALANCE центр) → **4 Plate Reverb** (LEVEL −12…−9, PRE DELAY 25, DECAY 1.1, SIZE 40,
DAMP 6к, DIFF 65, LO/HI CUT 200/7.5к, BASS MULT 1.0, XOVER 250, MOD DEP 10, MOD SPD 25). Tap **POST**,
фейдер **0**, пики **−3…−6 dBFS**, dry-дубль с Input/Pre EQ для страховки. Порядок FX важен (де-эсс
после сатурации/компра, реверб последним). **Лимитер на канал не ставить** — только мастер-этап.
Wet-pass офлайн (USB return → канал → FX → USB send POST → запись → выравнивание → verify) — пилот/скрипт
отдельно (planned). Решение владельца (2026-12-27): **FR-RTM-15 отменяется** (пульт свой, главное —
снимок/откат).

## 5. Ловушки (проверенные факты)

- **Фейдер игнорируется при активной volume-автоматизации** (`setTrackGainDb` не перезаписывает curve):
  снять кривую `"automation":[{"trackIndex":N,"points":[]}]` или через UI (v7: том1 «не менялся» пока
  кривая жива).
- **pair-member fader/pan/wheel с кривой** идут через pair-жест только в **0.1.6+** (`0.1.5` падает
  ошибкой `Track belongs to a linked pair…`).
- **GUI vs CLI:** GUI `Export mix` рендерит текущий live-микс; CLI `--export-regions` применяет
  **сохранённую сцену** региона — несохранённые правки в сцену потеряются → `Store current mix as scene`
  или режим `Scenes follow regions`.
- `rrsMonitorLimiter` (LIM) в офлайн-рендер **не входит** (FR-LIM-5) — это защита наушников, не мастеринг.
- **Длительность MP3 = WAV + 1–2 MPEG-кадра** (LAME delay 576 + POSTDELAY); **TP-warning у MP3 — не
  ошибка** (WAV остаётся эталоном; TP может подняться — мерить `ffmpeg ebur128=peak=true`).
- `report.json` — это `<name>.report.json` рядом с WAV (без `.wav` в имени: `NN_label.report.json`).
- **MP3 по умолчанию включён** (0.1.7); выключить — `--no-mp3` или тумблер в `Export settings…`
  (хранится в `.tracktionedit` `rrsExportSettings`); `--mp3-tags` с `--export-regions` запрещает `title`.
- `solo` в офлайн-рендере отключается (`soloBypassForRender`) — замеры «только трек» через `mute`.
- `playback_selftest` — известный флейк ASan (повторять прогон).
- Сборка dmg на Mac после bump версии — полная и долгая (в сессии на 0.1.7 — порядка полутора часов
  по опыту оператора; в HANDOFF зафиксированы сборки 569–1120 с без dmg — требует замера).
- Temp-пробы WAV в `$TMPDIR` (десятки ГБ) чистить после доставки; `measure-links/` — ASCII-симлинки
  для `--measure` (кириллица в путях).

## 6. Ссылки

`MIXING_GUIDE.md` (метод, §2 цели, §3 gain staging, §4 роли, §8 мастер/Pre-Gain, §10 workflow) ·
`MONO_CHECK.md` · `PLUGIN_SET.md` · `USAGE_RU.md` §21 / `USAGE.md` §21 (MP3, `Export settings`) ·
`MANUAL_TEST_MP3.md` · `docs/presets/README.md` · `scripts/ops-audio/README.md` ·
`~/concerts/_acceptance/ROUTING_XR18.md` · `PLAN_MIX_MASTERING.md` · `PLAN_STUDIO_LEVEL.md` ·
`~/concerts/rap-061226-delivery/report.md`, `~/concerts/concert-19-12-2026-full/delivery/report.md` ·
`$TMPDIR/opencode/concert-19-12-2026-full-analysis/` (`plan-v2-changes.md`, `release-v7.md`,
`drums-report.md`, `regions-report.md`) · `$TMPDIR/opencode/rap-061226-analysis/` (`report-v2.md`,
`report-fade.md`, `design-proposal.md`).

## 7. Журнал аудио-сессий (правило ведения)

В конце каждой аудио-сессии дописывать сюда **3–10 строк** (дата / что сделали / что сработало /
что нет) — не в HANDOFF.

- **2026-12-26 `concert-19-12-2026-full` v2–v7** — анализ 29 регионов, план MixRecipe v5 (тримы −12,
  HPF/EQ/комп, glue+AUPeakLimiter). Сработало: Pre-Gain per-scene по probe (v2 7.25…14.75); правки
  владельца (bd −9, hat_l −15, БИ pan 0) применены `--apply-mix` + `--verify`. Не сработало: правка
  `tom1` не действовала при живой volume-автоматизации (сняли `points: []`); после v6/v7 крест вырос →
  hold-back → пересчёт Pre-Gain (v7 9.0…17.0). v7 доставлен: 29 WAV+MP3+report, суффикс
  ` (Doob Live 191226)`, `shasum -c` 87/87.
- **2026-12-27 `concert-19-12-2026-full` v8 (БИ)** — hat_l −21, aux +2 в сценах 15–29; 2 круга
  Pre-Gain (10.0…14.25); доставка только БИ (15 MP3), 0 issues. Сработало: сохранение правок владельца
  через `make_v8bi_recipe.py` (сцена 7 pan, сцена 18 aux_r). Не делали: клиппинг сырья (деклип вне студии).
- **2026-12-27 `rap-061226-*` Quality V2 + fade** — один спокойный вокал-чейн на 25 регионов
  (vocal RMS −22.5, бит −23, −14.0/−1.0). Сработало: staged apply `pluginsExact` для порядка
  builtin/AU; Pre-Gain-калибровка; fade `automation + pairAutomation` 4 с → −60 дБ; 25/25 MP3, 0 issues.
  Не сработало/не делали: A/B/C-пресеты v1 (отменены), гейт на шумных, деклип.
- **2026-12-27 XR18** — разведка OSC (`ROUTING_XR18.md`), аналог цепи в студии
  (`$TMPDIR/opencode/xr18-fx-equivalents.md`), цепочка записи через пульт одобрена владельцем
  (`docs/presets/xr18-vocal-chain.json`), FR-RTM-15 отменён. Wet-pass офлайн — planned.
