# SOURCES — реестр внешних источников и исследований

Короткий реестр того, **откуда взяты числа и решения** в аудио/студийной части (не дублирует
источники — большие тексты и заметки живут по ссылкам). Правило: `scout` при любом research
дописывает сюда **3–10 строк** (тема/источник/что взяли/статус/дата+кто), детали — в HANDOFF/отчёт.
Статусы: `[ФАКТ]` — проверено по коду/устройству/замеру; `[ОРИЕНТИР]` — правило/диапазон, не догма;
`[СТАНДАРТ]` — стандарт/спека; `[ПРОВЕРИТЬ]` — не подтверждено на нашем железе; `[ОТКЛОНЕНО]` —
рассмотрено и отброшено (с причиной).

## 1. Стандарты и громкость

| Тема | Источник / URL | Что взяли | Статус | Дата + кто |
|---|---|---|---|---|
| Громкость/TP стриминга | Spotify for Artists — «Loudness normalization» | нормализация к −14 LUFS, просьба мастер ≤ −1 dBTP (≤ −2 при > −14); отсюда цель проекта −13.5 LUFS | `[ФАКТ]` | 2026-12-26 `docs-writer`/`MIXING_GUIDE` |
| Broadcast loudness | EBU R128 (v5.0) + EBU Tech 3342 (LRA) | −23 LUFS / TP ≤ −1 dBTP для broadcast; ориентир LRA 6–10 LU (рок/полуакустика), rock&pop 4–9 LU | `[СТАНДАРТ]` | 2026-12-26 |
| Измерение | ITU-R BS.1770 (-4) | K-взвешивание, гейтинг −70 LUFS абс. / −10 LU отн., блоки 400 мс, TP 4× oversampling | `[СТАНДАРТ]` | 2026-12-26 |
| LRA/метрики | AES TD1008 | терминология loudness/пиков | справочно | 2026-12-26 |
| Измерение (инструмент) | ffmpeg `ebur128=peak=true`, `adeclip` docs | независимый замер: `I/LRA/True peak` (метка ffmpeg «dBFS» = dBTP); расхождение с `te::LoudnessMeter` ±0.1–0.3 дБ | `[ФАКТ]` | 2026-12-26 (сессии) |
| Приёмка громкости | `docs/MIXING_GUIDE.md` §2, §8.4; `MONO_CHECK.md` | `--measure`/`.report.json` + ffmpeg на WAV и MP3; ceiling важнее цели | `[ФАКТ]` | 2026-12-27 |

## 2. Практика сведения (ориентиры, не догмы)

| Тема | Источник | Что взяли | Статус | Дата + кто |
|---|---|---|---|---|
| EQ-подсказки по частотам | SOS — «Mixing Essentials» (EQ cookbook), «Mixing A Live Recording»; iZotope — EQ/compression guides | характерные частоты ролей (bd/dro/tom/hat/aux/mic), стартовые срезы | `[ОРИЕНТИР]` | 2026-12-26 |
| Компрессия | SOS «Drum Compression», «The SOS Guide To Mix Compression»; iZotope Ultimate Drum Compression, Essential Bass Compression; FOH «Manic Compression Part 2» | диапазоны ratio/attack/release по ролям (bd 2.5–3:1, dro 2.5:1, aux 2:1; glue 2:1) | `[ОРИЕНТИР]` | 2026-12-26 |
| Громкость до микса | SOS «Should I gain-stage to −6 or −18 dBFS?»; Audient «The Beginner's Guide to Headroom»; Rise Up Mastering «Gain staging before you mix» | цель тримов −18…−10 dBFS (взято −12 по max-peak каналов) | `[ОРИЕНТИР]` | 2026-12-26 |
| Вокал | SOS «Vocal Production», «Techniques For Vocal De-essing», «Managing Sibilance»; iZotope «De-essing dos and don'ts», «How to EQ vocals» | HPF по регистру, presence ~3.5–4к, де-эсс 6.5к (статический срез) | `[ОРИЕНТИР]` | 2026-12-27 (`rap-061226`) |
| Мастер/лимитер | iZotope «An introduction to limiters», «Mastering Guide»; Rise Up Mastering «Mix-bus glue», «Intersample peaks»; SOS «10 Essential Mix Checks» | glue 1–3 дБ GR, лимитер последним, GR 1–3 дБ, контроль sample peak ≤ −1.2…−1.5 dBFS | `[ОРИЕНТИР]` | 2026-12-26 |
| Bleed/фаза | Tapetown «Room and Ambient Mics»; AudioTechnology «Comb Filtering 3»; Waves «14 Tips to Mix a Better Live Recording» | проверка bleed/пары/моно-суммы; `MONO_CHECK.md` (измерение, не обработка) | `[ОРИЕНТИР]` | 2026-12-26 |
| Клиппинг сырья | Wikipedia «Clipping (audio)», iZotope RX De-clip, Audition DeClipper; `MIXING_GUIDE.md` §1.1 | хард-клип необратим, трим/EQ его не лечат; внешний деклип — вне студии | `[ФАКТ]` | 2026-12-26 |
| Reverb | Dragonfly Hall Reverb manual (Michael Willis & Rob van den Berg) | диапазоны Size/Predelay/Decay/Dry/Low/High Cut для концертного зала | `[ОРИЕНТИР]` | 2026-12-26 |
| Apple AU | Apple «Dynamics Processor» / System Audio Units / `AudioUnitParameters.h`; AudioKit DynamicsProcessor | параметры `AUPeakLimiter` (sample-peak, ceiling 0 dBFS), `AUDynamicsProcessor` | `[ФАКТ]` (probe) / `[ПРОВЕРИТЬ]` (экспандер) | 2026-12-26 |

Полные списки URL практики — `~/concerts/concert-2026-12-12/studio/mix-work/knowledge/research-notes.md`
§13 (локальные заметки, **не в репо**); сводка в `MIXING_GUIDE.md` §12.

## 3. Плагины-кандидаты (PLUGIN_SET §4; бинарники не бандлятся)

| Тема | Источник | Что взяли | Статус | Дата + кто |
|---|---|---|---|---|
| True-peak лимитер #1 | x42-limiter / dpl.lv2 v0.7.3 (Robin Gareus), URI `http://gareus.org/oss/lv2/dpl#stereo` / `#mono` | GPL-3.0, LV2; ceiling −10…0 дБ шаг 0.1, TP toggle (4×). On-site 105: «как мастер-плагин», TP ON th −1 → **−0.981 dBTP**, state 459 B, round-trip ок | `[ФАКТ]` (105) / `[ПРОВЕРИТЬ]` (macOS хостинг, редактор LV2, GUI-вставка) | 2026-12-24 `scout` + on-site P5-1 |
| True-peak лимитер #2 | LSP Limiter `lsp-plugins` 1.2.38 (Vladimir Sadovnikov), URI `http://lsp-plug.in/plugins/lv2/limiter_stereo` | LGPL-3.0; True Peak-режимы с 1.2.24 (apt 1.2.14 не имеет), ставить 1.2.38 вместо apt; `ovs=22` + **`boost=0`** → −1.000 dBTP | `[ФАКТ]` (105) / `[ПРОВЕРИТЬ]` (macOS-сборка) | 2026-12-24 `scout` + on-site P5-1 |
| Лимитер (закрытый) | LoudMax v1.47 (Thomas Mundt) | closed freeware, macOS-only; только по решению владельца, без бинарников | `[ОТКЛОНЕНО]` как кандидат по умолчанию | 2026-12-24 |
| Baseline лимитер | Apple `AUPeakLimiter` (stock macOS AU) | sample-peak, ceiling фиксирован 0 dBFS, Pre-Gain/attack/release; TP не гарантирует (+0.057 dBTP при +20 дБ Pre-Gain) | `[ФАКТ]` | 2026-12-26 |
| Отклонённые лимитеры | Calf, MDA Limiter, TDR Nova (это EQ), D16 Frontier, Kilohearts, Melda MFreeFX, ReaPlugs, Airwindows (как лимитер), calfNXT, zam-plugins (GPL-2.0-only несовместима с AGPLv3), zita-dpl1 | причины — `PLUGIN_SET.md` §4.1 | `[ОТКЛОНЕНО]` | 2026-12-24 `scout` |
| Свой плагин P5-2 | локальный репозиторий `raw-radio-studio-stereo` (`feat: P5-2 stereo spread…`, `543f279`) | M/S widener, моно-безопасный; VST3/AU; **не бандлится** (NFR-L-5) | `[ФАКТ]` (собран/тесты) / `[ПРОВЕРИТЬ]` (Linux, ручная приёмка) | 2026-12-24 |

## 4. XR18 (пульт) — аналоговые аналоги FX и управление

| Тема | Источник | Что взяли | Статус | Дата + кто |
|---|---|---|---|---|
| Мануал XR18 | «X-AIR» мануал, **локально**: `~/Downloads/M_BE_0605-AAA_X-AIR_EN/ru/_full_ru.md` (FX §10, строки 1566–1986; каналы §5.4–5.13, §7.6–7.9; PDF `M_BE_0605-AAA_X-AIR_EN.pdf`) | список FX/параметров (Tube Stage, DeEsser, Fair Compressor, Plate Reverb, и др.), семантика каналов | `[ФАКТ]` (первоисточник) / локальный путь, не в репо | 2026-12-27 |
| Цепь записи через пульт | решение владельца (2026-12-27) + мануал §10 + `docs/presets/xr18-vocal-chain.json` | значения канал-стрипа/FX1–4, tap POST на USB Sends, dry-дубль, лимитер не на канал | `[ФАКТ]` (решение) / `[ПРОВЕРИТЬ]` (on-site пилот) | 2026-12-27 |
| OSC-доступ | `~/concerts/_acceptance/ROUTING_XR18.md`; `~/concerts/_acceptance/loopback/` (`osc_probe.py`, `osc_set.py`) | XR18 `192.168.2.70:10024` (LAN, не секрет), fw 1.26, `routing/usb/NN/pos` (0=AIN, 2=IN, 6=POSTEQ, 10=POST), `src`-таблица, порядок снимок→правка→откат | `[ФАКТ]` (проверено на устройстве) | 2026-12-06 / 2026-12-27 |
| Аналоги FX в студии | `$TMPDIR/opencode/xr18-fx-equivalents.md` (черновик research, read-only, вне репо) | LSP Deesser / 1.2.38 (LGPL-3.0), TDR Nova 2.2.3 (closed freeware, `tokyodawn.net/tdr-nova`), Airwindows Consolidated (MIT, `baconpaul/airwin2rack`), Surge XT Effects 1.4.1 (GPL-3.0, `surge-synth-team.org`), Dragonfly Plate/Room/Early Reflections 3.2.10 (GPL-3.0, `michaelwillis/dragonfly-reverb`), Klanghelm MJUC jr. 1.5.0 / DC1A 3.5.0 / IVGI (closed freeware, `klanghelm.com`), ChowDSP BYOD 1.3.0 (GPL-3.0, `chowdsp.com`), mda-lv2 (GPL-2.0+, Transient/DeEss/Detune) | `[ПРОВЕРИТЬ]` (кандидаты, on-site не проверялись) | 2026-12-27 `scout` |

## 5. Кодирование/доставка/лицензии

| Тема | Источник | Что взяли | Статус | Дата + кто |
|---|---|---|---|---|
| MP3-энкодер | LAME 3.100 (`https://lame.sourceforge.io/`), вендорен в `third_party/lame/` | encoder-only, shared `libmp3lame`, LGPL-2.0-or-later (+ `gain_analysis` LGPL-2.1); тексты — `LICENSES/`, гвард — `scripts/check-lame-bundle.sh`, rebuild — `docs/REBUILD_WITH_LAME.md` | `[ФАКТ]` | 2026-12-27 |
| Решение D35 / ADR 0007 | `docs/adr/0007-mp3-encoding-lame.md`, `STUDIO_SPEC.md` §3.13.1 | MP3 320 CBR + ID3v2.3 по умолчанию в студии; WAV — эталон; `--no-mp3`; TP-warning не ошибка | `[ФАКТ]` | 2026-12-27 |
| Путь «без плагина» | `PLUGIN_SET.md` §6: `concert-master` (`cm master`/`deliver`, свой look-ahead лимитер, `--target-lufs`/`--target-tp`/`--limiter-ceiling`) и ffmpeg (`loudnorm`/`alimiter`) | достижение −13.5/TP вне студии; `limitTruePeak` рендера — hold-back, не brickwall | `[ФАКТ]` (отчёт `scout` по коду `cm`) | 2026-12-27 |
| Внешние сервисы | — | не использовались (в студии сетевых запросов нет, `JUCE_USE_CURL=0`) | n/a | — |

## 6. Внутренние рабочие заметки (вне репо, временные)

- `$TMPDIR/opencode/xr18-fx-equivalents.md` — черновик аналогов XR18 FX (см. §4);
- `$TMPDIR/opencode/concert-19-12-2026-full-analysis/` и `rap-061226-analysis/` — отчёты/замеры
  сессий 2026-12-26/27 (числа зафиксированы в `docs/presets/` и `docs/AUDIO_PLAYBOOK.md`;
  скрипты перенесены в `scripts/ops-audio/`);
- `~/concerts/concert-2026-12-12/studio/mix-work/knowledge/research-notes.md` §13 — полные URL практики.

## 7. Что осталось проверить (`[ПРОВЕРИТЬ]`)

1. x42-dpl на macOS: хостинг/рендер/редактор LV2 (проверен только скан).
2. LSP 1.2.38 на macOS: сборка из исходников.
3. `ffmpeg ebur128` cross-check на 105 (там ffmpeg отсутствует).
4. End-to-end −13.5 LUFS с внешним лимитером (проверен только ceiling).
5. Кандидаты аналогов XR18 FX (§4) — identity/скан/state ≤ 2 MiB/round-trip на 105 и Mac.
6. XR18 wet-pass офлайн (пилот/скрипт) — planned.
