# scripts/ops-audio — ops-скрипты аудио-пайплайна (НЕ часть CMake и не часть студии)

Перенесены из временных каталогов сессий 2026-12-26/27
(`$TMPDIR/opencode/concert-19-12-2026-full-analysis/`, `$TMPDIR/opencode/rap-061226-analysis/`), где рядом
с ними лежали рабочие данные (`au-states/`, `regions-metrics.json`, `metrics.json`, `room-analysis.json`,
`plan-draft.json`, `recipes-v2/`, `pg-map-*.json`, `v8-final-wav/`, `final-fade-wav/`). Скрипты используют
`A = Path(__file__).resolve().parent` — запускать из каталога с данными (скопировать туда скрипт), либо
править путь. **Абсолютные пути в коде (не переносить на другой хост без правки):** `~/concerts/*`,
`/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio`, `/opt/homebrew/bin/ffmpeg|ffprobe`,
`.../concert-master/.venv/bin/python` (`render_fade_check`-класса скрипты — вне этого набора).
Синтаксис проверен `python3 -m py_compile`; рантайм-зависимости: Python 3.12, `numpy`/`scipy`/`soundfile`
(venv `concert-master`), `ffmpeg`/`ffprobe`, установленная `raw-radio-studio`.

| Файл | Что делает |
|---|---|
| `analyze.py` | стриминговый per-region анализ сырья концерта (RMS/peak/TP-est/LUFS/bleed/клипы) → `regions-metrics.json` + CSV |
| `analyze_drums2.py` | второй проход: spill хэта и баланс томов по регионам (read-only) |
| `make_plan_v2.py` | генератор черновика MixRecipe v5 (gain staging −12 dBFS, HPF/EQ/комп/мастер) по `regions-metrics.json` + `notes.json` (+ правки владельца в коде: bd +3, hat_l −3) |
| `make_v8bi_recipe.py` | сборка BI-рецепта v8 из текущих сцен сессии (сохраняет правки владельца) + новая карта Pre-Gain |
| `validate_recipe.py` | строгая проверка рецепта v5 (ключи, типы, allowlist) до `--apply-mix` |
| `measure_final.py` | пере-замер `delivery/` (WAV + MP3): `raw-radio-studio --measure` + `ffmpeg ebur128=peak=true` |
| `measure_v8bi.py` | замер WAV NN 15..29 из каталога рендера: `report.json` + ffmpeg |
| `finalize_v8bi.py` | финальная сборка BI-релиза v8 (регионы 15–29): MP3 320 + ID3v2.3 + tracklist/report/checksums + проверки |
| `release_v7_docs.py` | docs релиза v7: tracklist, `checksums.sha256`, `report.md` по `measure.json` |
| `retag_release_suffix.py` | дописать суффикс в заголовки без пере-рендера (WAV `LIST/INFO INAM`, ID3v2.3 `TIT2`, имена файлов) |
| `analyze_rap.py` | per-region диагностика рэп-сессий (`mic`, `room_l/r`: LUFS, RMS, f0, клипы, шум, паузы) |
| `analyze_room.py` | диагностика `room_l/room_r`: минус или зал (когерентность с mic, ритмика, спектр) |
| `make_rap_recipes_v2.py` | генератор 25 рецептов Quality V2 (HPF/EQ/комп/air/де-эсс/reverb, gain сцены, Pre-Gain) |
| `stage_apply.py` | staged-apply: цепочка `pluginsExact`-снапшотами (порядок builtin/AU как в рецепте) + финальный apply |
| `apply_all.py` | применение staged-рецептов ко всем сессиям `rap-061226-*`, verify, сверка сцен, raw-fingerprint |
| `add_fade_rap.py` | генератор fade-out рецептов: `automation[]` на mic + `pairAutomation[]` pair_room (4.0 с → −60 дБ) |
| `apply_fade_rap.py` | бэкап + apply fade-рецептов 18 сессиям; проверка цепей/сцен/кривых/сырья |
| `finalize_v2.py` | сборка доставки Quality V2: рендер WAV в temp, MP3 320, теги, отчёты, checksums |
| `finalize_fade.py` | сборка доставки V2 + fade: MP3 + docs + checksums, замеры WAV/MP3/fade |
| `fix_pg_fade.py` | точечная правка Pre-Gain 3 сессиям спарс-рецептом (сохраняет automation/кривые) |
| `rap_release_docs.py` | docs релиза `rap-061226` (tracklist/checksums/report из замеров) |
| `probe_all_v2.py` | probe-рендер всех 21 рэп-сессии в temp + замер `ebur128` |

Допущения: XR18 студией **не управляется** (OSC-инструменты — `~/concerts/_acceptance/loopback/`,
роутинг — `~/concerts/_acceptance/ROUTING_XR18.md`); `~/concerts` — чтение, запись только по явному
разрешению владельца; `--apply-mix` пишет в `<slug>/studio/` — сначала бэкап `studio.before-*`, GUI-сессии
закрыты (один писатель). В CI/CMake набор не входит.

**CAPTURE:** после аудио-сессии — 3–10 строк в `docs/AUDIO_PLAYBOOK.md` §7 (что сработало/нет);
полученные числа — в `docs/presets/*.json` (+ `docs/presets/README.md`); новые ops-скрипты —
сюда, с строкой в таблице выше.
