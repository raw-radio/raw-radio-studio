# Ручное тестирование Epic 8: экран аранжировки (сайдбар, контролы дорожек, волна, диагностика, зум/snap, loop/punch)

Практический чек-лист ручной приёмки **Epic 8** ([`STUDIO_SPEC.md`](STUDIO_SPEC.md) §9 «Epic 8 —
Arrangement UX»; статусы/планы — [`EPIC8_GAPS.md`](EPIC8_GAPS.md) (**E8-0.1 sync, 2026-12-24**);
визуальная спека — [`EPIC8_UX_SPEC.md`](EPIC8_UX_SPEC.md)). Скелет создан E8-0.1; **все статусы
разделов — pending** (чек-лист не выполнен). Per-phase dmg не делать — проверка на сборке из
`main` или dmg по решению владельца.

**Статус фаз (2026-12-24):**

| Фаза | Содержание | Статус | Раздел |
|---|---|---|---|
| **1a** | Сайдбар (Устройство/Каналы/Статус, ширина/сворачивание persist), ручное сворачивание микшера, мин. высота лейна 56 px + вертикальный скролл + пресет 56/72/96 | **delivered** | `[1a]` |
| **1b** | Контролы в дорожке: arm/mute/solo + input selector + мини-метр, хоткеи (Space/R/A) | **delivered** | `[1b]` |
| **2** | Волна клипов (живой тейк/обычные клипы, ребра, полосы L/R, dB/linear + normalise) | **delivered** (`3c710cc`, `a0b4dfd`, `d0359a4`) | `[2]` |
| **input** | Input routing & recording semantics (группировка 1 трек = 1 устройство/пара, Mono/Stereo, 1-канальный моно-тейк, occupancy, right-click remove, re-apply после смены устройства, live-growing тейк) | **delivered** (`871e6c1`…`f1a3180`, `a0b4dfd`, `d0359a4`) | `[input]` |
| **3** | Статус-строка: LAT / XRUN / CPU%, компактный вход-метр + пары активных каналов L/R в `MeterPanel` | **не начата** | `[3]` |
| **4** | Таймлайн: zoom 4–400 px/s, `[-][Fit][+]`, follow только при воспроизведении/записи, seconds-snap (off/0.1/0.25/1) + сетка/индикатор | **partial** (R3-5 `d91b3b2`: `TimelineViewState`, zoom/pan/fit/follow, persist `ui.timelineView`) | `[4]` |
| **5** | Loop-range/loop playback/loop-record/punch-in/out (model-driven only; concert/legacy — отказ; loop-жест только в 6 px band) | **не начата** | `[5]` |

**Безопасность:** проверять на копиях в `$TMPDIR/raw-radio-epic8/`; `~/concerts/*` и релиз не
трогать; живые аудио-проверки — на Linux-105 по [`DEV_AUDIO_LINUX.md`](DEV_AUDIO_LINUX.md)
(ALSA loopback), GUI-визуал — на Mac.

---

## `[1a]` — сайдбар, высоты лейнов, скролл (delivered)

- [ ] `[1a]` Панель устройства — в левой сворачиваемой колонке, аккордеон Устройство / Каналы /
      Статус; ширина resizable (240…420, rail 44); состояние/ширина/секции переживают перезапуск
      (`ui.sidebar*`).
- [ ] `[1a]` Ручное сворачивание микшера (шапка 22 px); auto-hide по высоте окна сохранён.
- [ ] `[1a]` Мин. высота лейна 56 px, вертикальный скролл (без `Viewport`), пресет 56/72/96 в
      правом краю edit-row (R-B).
- [ ] `[1a]` Масштаб: 1100×820 — всё помещается; сайдбар не отъедает клипы на 8 дорожках.
- [ ] `[1a]` Прокрутка колесом: вертикальная над лейнами — скролл лейнов; горизонтальный свайп по
      оси времени — pan; Cmd/Ctrl+wheel — zoom; Shift+wheel — pan.

## `[1b]` — контролы в дорожке (delivered)

- [ ] `[1b]` Gutter 112 px: arm / mute / solo / input selector / мини-уровень; состояние едино с
      микшером; индикатор входа — только для armed+mapped+on-device.
- [ ] `[1b]` Хоткеи Space / R / A (при фокусе на `MainComponent`, не в piano-roll overlay;
      auto-repeat guard).
- [ ] `[1b]` MIDI/instrument и playback-only треки: без input chip/мини-метра; слот зарезервирован.
- [ ] `[1b]` Метры не замирают при свёрнутом микшере; master-метр pre-fader учитывает
      `getMasterGainDb()`, mute обнуляет.

## `[2]` — волна клипов (delivered)

- [ ] `[2]` Волна рисуется вместо сплошной заливки; живой тейк — из thumbnail движка, обычные
      клипы — `SmartThumbnail`; live-детекция по `sourceFile`.
- [ ] `[2]` Дефолт: dB-шкала + peak normalisation OFF; тумблеры `Scale: linear/dB` и `Normalise
      peaks` персистятся (`ui.waveformScale`, `ui.waveformNormalise`); мусорное значение → дефолт.
- [ ] `[2]` Стерео → 2 полосы (L верх / R низ), моно → 1; при бэнде < 2×10 px — overlay.
- [ ] `[2]` Тишина ≤ −60 dBFS — только центральная линия; фейды/выделение/рамки/loop hairline
      поверх волны.
- [ ] `[2]` Таймлайн не перемасштабируется во время записи (JIT-заморозка), страницы листаются
      целыми прыжками.

## `[input]` — input routing & recording semantics (delivered)

- [ ] `[input]` 1 трек = 1 `WaveInputDevice`/канал или стерео-пара; targets не затираются.
- [ ] `[input]` Нет silent fallback: канал вне устройства не назначается; трек сверх каналов
      создаётся в `InputLayout::None` («No input»), а не с off-device каналом.
- [ ] `[input]` `Mono`/`Stereo` работают; дефолты 2 ch → stereo, ≥4 ch → mono-per-channel (3 ch →
      mono); моно-трек пишет **1-канальный WAV**.
- [ ] `[input]` `mono→stereo` поверх занятого соседа — отказ с объяснением (статус-строка,
      серый пункт Layout); одинаковый span разрешён (shared).
- [ ] `[input]` Channel-меню (gutter + mixer): реальные каналы, free/shared/used (owner, disabled).
- [ ] `[input]` Right-click по лейну/gutter: Remove track + Assign input + Layout; hotkey
      Cmd/Ctrl+Delete удаляет любой трек (кроме последнего и пишущего тейк).
- [ ] `[input]` Смена устройства (narrow↔wide) переприменяет mapping/targets (signature-gated),
      без thrash; во время тейка — откладывается до Stop.
- [ ] `[input]` Живой тейк растёт во время записи (LW-1/LW-2), после Stop — один клип.
- [ ] `[input]` Известные ограничения (не баги): shared-span trim — выигрывает представитель;
      смена физической карты mid-take рвёт тейк (startup recovery находит файл).

## `[3]` — runtime diagnostics (не начата)

- [ ] `[3]` LAT (round-trip) в статус-строке 28 px.
- [ ] `[3]` XRUN: при отсутствии счётчика — `—`/`unavailable` (LAT+CPU показываются; без патча
      Tracktion); при доступном — растёт под нагрузкой.
- [ ] `[3]` CPU% сглаженный, 30 Hz.
- [ ] `[3]` Компактный вход-метр в статус-строке + пары активных каналов L/R в `MeterPanel`;
      неактивные скрыты без мерцания.
- [ ] `[3]` Pure-math тесты (форматирование/гейтинг) зелёные; ручной визуал RU/EN.

## `[4]` — timeline zoom + follow + snap (partial: R3-5 delivered; остаток pending)

- [x] `[4]` Базовое: `TimelineViewState` (`originSeconds`, `spanSeconds`, `followPlayhead`),
      zoom/pan/fit/follow, persist `ui.timelineView` (`d91b3b2`); окно не переподгоняется при
      росте длины.
- [ ] `[4]` Zoom 4–400 px/s, `Cmd/Ctrl+wheel` вокруг курсора; кнопки `[-][Fit][+]` в линейке.
- [ ] `[4]` Follow автоскролл **только** при воспроизведении/записи (не в остановленном состоянии).
- [ ] `[4]` Seconds-snap: off по умолчанию; шаги 0.1 / 0.25 / 1 с; сетка hairline + индикатор;
      применяется к drag/trim/split.
- [ ] `[4]` Сверка диапазона (origin/span clamp, zoom-to-selection/region) — без регресса
      выделения/экспорта.

## `[5]` — loop-range / loop playback / loop-record / punch-in/out (не начата)

- [ ] `[5]` Loop-диапазон: жест **только в верхней 6 px полосе** линейки (не на клипах; Shift+drag
      остаётся region selection); модель — `TransportControl::setLoopIn/Out/Range`.
- [ ] `[5]` Loop playback: транспорт зацикливается в диапазоне; индикация loop band на линейке.
- [ ] `[5]` Loop-record: `record()` на зацикленном транспорте; поведение тейков (новая тейк на
      проход / overlay) — по результату проверки TE 3.5.0; pre-roll = существующий count-in.
- [ ] `[5]` Punch-in/out: `recordingPunchInOut = true` + тот же loop-диапазон; запись только внутри
      окна; проверить поведение на границах loop и с count-in.
- [ ] `[5]` **Только model-driven:** concert/legacy сессии — отказ (без тихой смены поведения).
- [ ] `[5]` Тесты + ручной сценарий.

## Автотесты / гейты (справочно)

```bash
scripts/local-macos-build.sh --test              # fast-set (Mac-смоук)
python3 tools/check_ui_ascii.py src --i18n       # ui-ascii: OK / ui-i18n: OK
# канон: гейт 2 на 105 — ASan-сборка + ctest 12/12 (Linux)
grep -c add_test CMakeLists.txt                  # = 12
```
