# Ручное тестирование Epic 8: экран аранжировки (сайдбар, контролы дорожек, волна, диагностика, зум/snap, loop/punch)

Практический чек-лист ручной приёмки **Epic 8** ([`STUDIO_SPEC.md`](STUDIO_SPEC.md) §9 «Epic 8 —
Arrangement UX»; статусы/планы — [`EPIC8_GAPS.md`](EPIC8_GAPS.md) (**фаза 5c sync, 2026-12-25**);
визуальная спека — [`EPIC8_UX_SPEC.md`](EPIC8_UX_SPEC.md)). Скелет создан E8-0.1; **статусы
разделов обновлены по доставке кода, сами ручные проверки — pending** (чек-лист не выполнен).
Per-phase dmg не делать — проверка на сборке из `main` (`e7781fd`+) или dmg по решению владельца.
**Переустановка обязательна** — установленная сборка (`c167ee3d…`/`d0d09ea9…`) не содержит
E8-3/E8-4/E8-5 и R7.

**Статус фаз (2026-12-25):**

| Фаза | Содержание | Статус | Раздел |
|---|---|---|---|
| **1a** | Сайдбар (Устройство/Каналы/Статус, ширина/сворачивание persist), ручное сворачивание микшера, мин. высота лейна 56 px + вертикальный скролл + пресет 56/72/96 | **delivered** | `[1a]` |
| **1b** | Контролы в дорожке: arm/mute/solo + input selector + мини-метр, хоткеи (Space/R/A) | **delivered** | `[1b]` |
| **2** | Волна клипов (живой тейк/обычные клипы, ребра, полосы L/R, dB/linear + normalise) | **delivered** (`3c710cc`, `a0b4dfd`, `d0359a4`) | `[2]` |
| **input** | Input routing & recording semantics (группировка 1 трек = 1 устройство/пара, Mono/Stereo, 1-канальный моно-тейк, occupancy, right-click remove, re-apply после смены устройства, live-growing тейк) | **delivered** (`871e6c1`…`f1a3180`, `a0b4dfd`, `d0359a4`) | `[input]` |
| **3** | Статус-строка: LAT / XRUN / CPU%, компактный вход-метр + пары активных каналов L/R в `MeterPanel` | **3a/3b delivered** (`ab6ed79`+`05aaa7b`→`678374a`, `9949f5e`→`6a80bec`); ручные проверки pending | `[3]` |
| **4** | Таймлайн: `[-][Fit][+]` + snap-чип, follow только при воспроизведении/записи, seconds-snap (off/0.1/0.25/1) + сетка/индикатор | **code complete** (`e82514c`: E8-4.1/4.2a/4.2b/4.3; база R3-5 `d91b3b2`); ручные проверки pending | `[4]` |
| **5** | Loop-range/loop playback/punch-in/out (model-driven only; concert/legacy — отказ; loop-жест только в 6 px band) | **5a delivered** (`116a4dd`: loop-range model/playback core + record-pass safety; фикс `6d69c9c`; дельта-ревью `approve`); **5b delivered** (`cc9cc0c`: loop band в ruler + жесты + record-while-looping guard; фикс `831676a`; дельта-ревью `approve`); **5c delivered** (`e7781fd`: punch-in/out — plan, Session API, recording prep, auto-stop, loop-band UI; фиксы `cf3b768`/`6b0f693`; дельта-ревью #2 `approve`); **5d — pending** (manual `[5]`, финальная приёмка, опц. dmg); loop-record deferred (decision A) | `[5]` |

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

## `[3]` — runtime diagnostics (3a/3b delivered; manual pending)

**Статус:** код доставлен — **3a** merge `678374a` (`ab6ed79` + фикс `05aaa7b`) и **3b** merge
`6a80bec` (`9949f5e`); ручные проверки ниже — **pending у владельца**; per-phase dmg нет (сборка из
`main` `6a80bec`+).

- [ ] `[3]` Статус-строка **28 px** (было 22): `сообщение | триада LAT·XRUN·CPU | компактный метр`;
      разделители 1 px/inset 8; при узком окне метр резервируется первым справа, сначала дропается
      триада, затем метр; `recordHudLabel` 18 px и action row не изменились.
- [ ] `[3]` LAT (round-trip) в статус-строке; offline (нет устройства) → `--` (не фейковый 0).
- [ ] `[3]` CPU% сглаженный (Tracktion `getCpuUsage()`×100, int 0..100): `<70 ok / 70–90 warn /
      >90 overload`; 30 Hz опрос на message thread; при экспорте триада/полосы/labels/trough
      гаснут до 60 %; overload мигает 1 Гц.
- [ ] `[3]` XRUN: `AudioEngine::getXRunCount()` (JUCE `getCurrentAudioDevice()->getXRunCount()`,
      CoreAudio/ALSA, без патча Tracktion); окно активности 2 с (0 / 1–9 / ≥10 overload); при
      отсутствии счётчика → `--`/unavailable (не 0); **живой рост под нагрузкой** (CoreAudio/ALSA)
      проверить вручную — headless не проверялся.
- [ ] `[3]` Компактный вход-метр в статус-строке: только активные каналы — stereo L/R (2×6×16),
      mono одна полоса `Mono`, 0 активных/offline → `--`.
- [ ] `[3]` Тултипы триады/метра (композитный ≤ 360 px EN/RU) работают и во время экспорта;
      RU/EN визуал вручную.
- [ ] `[3]` `MeterPanel` IN — пары активных каналов: XR18 18 каналов → **9 пар**; 14/15/16 →
      mono `14` + stereo `15/16`; mono-устройство → одна полоса `Mono`; 0→1→2 активных канала;
      неактивные скрыты без мерцания (стабильные id/порядок); `MASTER↔IN`, collapsed — без
      изменений; offline → тихая `--`.
- [ ] `[3]` Автотесты: unit `runtime diagnostics:*` 8/8 (384), `input meters:*` 3/112, unit 296 /
      273 162 (105), Mac fast-set 3/3, `--i18n` OK, `add_test=12`; ASan-гейт: 3a на `05aaa7b`
      12/12 `538.47 s` (сборка 1477 s), 3b на `9949f5e` 12/12 `533.89 s` (сборка 1473 s).
- [ ] `[3]` Ограничения (не баги): живой XRUN на дропаутах headless не проверялся; визуал 28 px /
      тултипов / микро-метра — ручной; CPU Tracktion сглажен и не per-core; per-phase dmg нет.

## `[4]` — timeline zoom + follow + snap (code complete `e82514c`; ручные проверки pending)

**Статус:** код доставлен — merge **`e82514c`** (`feat/e8-4-timeline` от `main` `7cc1c11`:
`0c521f6`; 12 файлов, +1272/−46; новые `src/ui/TimeGridSnap.h`, `src/ui/TimelineRulerControls.h`;
ревью `code-reviewer` **`approve with comments`**, блокеров/мажоров нет). База — Epic 9 R3-5
`d91b3b2` (`TimelineViewState`, zoom/pan/fit/follow, persist `ui.timelineView`). Ручные проверки
ниже — **pending у владельца**; per-phase dmg нет (сборка из `main` `e82514c`+).

- [x] `[4]` Базовое: `TimelineViewState` (`originSeconds`, `spanSeconds`, `followPlayhead`),
      zoom/pan/fit/follow, persist `ui.timelineView` (`d91b3b2`); окно не переподгоняется при
      росте длины.
- [ ] `[4]` **Follow только при воспроизведении/записи (E8-4.1):** при play/record плейхед
      ведёт окно; **остановленный** seek (клик по линейке/дорожкам) и **драг плейхеда в
      остановленном состоянии** окно **не двигают**; take-tracker не изменился; ручной pan
      по-прежнему выключает follow (напоминание в статус-строке, `F` возвращает).
- [ ] `[4]` **Snap-чип в линейке (E8-4.2b):** `Snap off / 0.1 / 0.25 / 1`; левый клик —
      цикл `off → 0.1 → 0.25 → 1 → off`; ПКМ — меню; смена значения видна в чипе и в строке
      статуса. Дефолт — **off** (`ui.timeSnapEnabled=false`, `ui.timeSnapSeconds=0.25`), состояние
      переживает перезапуск.
- [ ] `[4]` **Grid-snap (E8-4.2a/b):** при включённом шаге move/trim квантуются к сетке
      (шаги 0.1 / 0.25 / 1 с, half tie → вверх); **split** снапится только к сетке (на границе
      клипа — raw playhead); **edge-snap** (края клипов, `0`, playhead) побеждает, если край
      ближе или равно (tie → край; внутри edges tie → меньшему времени); при `off` — только
      edge-snap, **целосекундной привязки по умолчанию нет**.
- [ ] `[4]` **`Alt` обходит привязку полностью** (drag и split); hairline-сетка в `trackLaneArea`
      (alpha 0.55 `brand::border`) видна при читаемом зуме и скрыта при Alt-drag.
- [ ] `[4]` **Кнопки зума линейки (E8-4.3):** `[-] 24×20 · [Fit] 32×20 · [+] 24×20` + snap-чип
      76×20 в правом кластере линейки (gaps 4/8/8, inset 8); hover/paint/disabled/tooltips;
      клики по контролам **не** дают seek/scrubbing/selection; disabled-кнопка потребляет клик без
      callback; ПКМ по чипу → меню. Шаг кнопок 1.25× (клавиатура `+/-` — 1.5×); якорь зума —
      playhead, если он в окне, иначе центр. [Fit] активна, когда вид = fit; `[+]` упирается в
      min span 1 с; `[-]` на Fit ещё активна до 1.05× длины сессии; max span `min(6 h, 1.05×
      session)`.
- [ ] `[4]` **Границы/z-order:** диапазон зума — span-модель R3 (кламп 4–400 px/s **не
      вводился**); порог читаемости hairlines 6 px; сетка рисуется поверх клипов; кластер
      контролов перекрывает крайние тики/маркеры линейки. (Отклонения от `EPIC8_UX_SPEC.md` §7 —
      зафиксированы в `EPIC8_GAPS.md`.)
- [ ] `[4]` **Известный follow-up (не блокер):** клики в gap'ах внутри `clusterBounds()` пока
      проваливаются в scrub/seek (цель — consume без callback).
- [ ] `[4]` **Клавиатура/wheel:** `Cmd/Ctrl+wheel`, `+/-`, `F/Home`, `Z` работают как раньше;
      зум вокруг playhead/центра сохраняет видимую точку; колесо/панорама без регресса
      выделения/экспорта.
- [ ] `[4]` **Fit 56-минутной сессии** работает (fit = вся длина сессии), при узком ruler чип
      опускается, кластер валиден с ширины 104 px; проверить на 1100×820; RU/EN ключи
      `Timeline_*` (16 шт.) без обрезки.
- [ ] `[4]` Автотесты: Mac fast-set 3/3; `--i18n` OK; `add_test=12`; unit **304 / 273 813**
      (105; Mac 273 800); targeted integration `timeline*,Epic 4 clip editing*,clip edits:*`
      6/6 (167); `automation:*,markup:*,timeline seek*` 66/66 (2 894); targeted unit 8/134;
      integration `timeline: ruler zoom buttons…` 1/16; **ASan-гейт на `0c521f6` (105,
      инкрементально):** сборка 1451 s, `ctest` **12/12**, **537.07 s** (unit 8.53 s,
      integration 478.34 s); targeted ASan `timeline*,clip snap*,Epic 4 clip editing*` — unit
      15/21 (431), integration 5/111.
- [ ] `[4]` Ограничения (не баги): целосекундная привязка исчезла по умолчанию (grid только
      явно); диапазон зума — span-модель (см. выше); клики в gap'ах кластера; ручной визуал
      pending; per-phase dmg нет.

## `[5]` — loop-range / loop playback / loop band / punch-in/out (5a/5b/5c delivered `116a4dd`/`cc9cc0c`/`e7781fd`; 5d pending)

**Статус:** **5a — код доставлен** merge **`116a4dd`** (`feat/e8-5a-loop-core` от `main`
`7b58035`: `0bdd55c` + фикс `6d69c9c`; 8 файлов, +1825/−8; новый `src/studio/LoopRangeMath.h`;
ревью 1-й раунд `changes requested` (M1 dirty) → `6d69c9c`, **дельта-ревью `approve`**).
ASan-гейт на `6d69c9c`: сборка 1492.21 s, `ctest` 12/12 `557.05 s` (integration 494.31 s);
unit **307 / 275 906**; targeted 13/13 (301), регресс 41/41 (5266), 12/12 (280); Mac fast-set 3/3;
`--i18n` OK; `add_test=12`. **5b — код доставлен** merge **`cc9cc0c`** (`feat/e8-5b-loop-band`
от `main` `2ebc069`: `2d86720` + фикс `831676a`; 11 файлов, +2038/−54; новый
`src/ui/TimelineLoopBand.h`; ревью 1-й раунд `changes requested` (M1 rollback-тесты, M2
marker/band приоритет) → `831676a` → **дельта-ревью `approve`**). ASan-гейт на `831676a` (105):
сборка `rc=0`; полный `ctest` **12/12**, **553.41 s** (integration 495.64 s, unit 7.69 s);
unit **310 / 276 895**; integration **448** кейсов; targeted **11/283** passed; Mac fast-set
3/3 (`raw_radio_studio_tests`, `concert_check_helpers`, `ui_ascii`); `check_ui_ascii.py src
--i18n` → `ui-ascii: OK`, `ui-i18n: OK`; `add_test=12`. **5c — код доставлен** merge
**`e7781fd`** (`feat/e8-5c-punch` от `main` `415d04f`: `b02a3f0` + `9cf3210` + `6a4c58e` +
`cf3b768` + `6b0f693`; 10 файлов, +4401/−17; новый `src/studio/PunchPlan.h`; ревью раунд 1
`changes requested` (B1–B4) → `cf3b768` → дельта #1 `changes requested` (R1, M1–M6) →
`6b0f693` → **дельта #2 `approve`** (N1–N6 follow-up'ы; **закрыты в 0.1.9 merge `d12f43c`** —
ревью `approve with comments` → `6826b2f` → дельта `approve`; Linux Release/ASan 12/12 на
`6826b2f`, unit 324, integration 513; чек-лист — блок ниже)). ASan-гейт на `6b0f693` (105): сборка
`rc=0`; полный `ctest` **12/12**, **602.32 s** (integration 543.69 s, unit 7.59 s); unit
**316 / 278 897**; integration **481** кейс; targeted `punch*,loop band*,loop range*,record
refused*,WavExport*` **51/51 (1380 asserts)**; Release targeted **51/51**, регресс
`timeline:*,engine self-stop*,loop points survive*,WavExport*` **21/21 (477)**; Mac fast-set
3/3; `--i18n` OK; `add_test=12`. **Фаза 5 (5a/5b/5c) — code complete; 5d — pending; ручные
проверки ниже — pending у владельца.** **Переустановка обязательна** — установленная сборка
(`c167ee3d…`/`d0d09ea9…`) не содержит E8-3/E8-4/E8-5 и R7. **Loop-record отложен — decision A**
(v1 = loop playback + punch; TE 3.5.0 даёт 1 клип + скрытые `_take_`/дубли/`<Deleted>`,
recovery-риски); 5b добавил guard `record()` при `looping`.

- [ ] `[5]` **Loop playback/зацикливание (5a, модель):** после `setLoopRange(start,end)` +
      `setLoopEnabled(true)` воспроизведение стартует с начала диапазона (даже если курсор вне
      него), на конце зацикливается и держит playhead внутри; выключение loop возвращает обычное
      поведение (play за конец диапазона).
- [ ] `[5]` **Позиция после stop:** остановка на зацикливании оставляет playhead в пределах
      диапазона (без улёта/прыжка за пределы); повторный play снова идёт по loop.
- [ ] `[5]` **Reset `looping` при reopen:** сохранить сессию с loop-точками и включённым loop →
      открыть заново: точки сохранены (видны/берутся `getLoopRange`/band), но `looping` и
      `recordingPunchInOut` сброшены — сессия не начинает петь/писать по кругу unexpectedly;
      повторное включение — явно. Открытие не помечает Edit грязным.
- [ ] `[5]` **Guards 5a:** `setLoopEnabled(true)` без диапазона → отказ «Set a loop range
      first.»; `setLoopRange/clearLoopRange/setLoopEnabled` при записи/record pass → отказ;
      при A/B-измерении → отказ; в concert RECORDING-сессии → отказ (обычная концертная
      студийная сессия playback допускает loop); non-finite/вне таймлайна → отказ без изменения
      прежнего диапазона; `clearLoopRange` сбрасывает и точки, и `looping` (идемпотентно).
- [ ] `[5]` **Loop не влияет на рендер:** `WavExport` сессии с включённым loop совпадает с
      экспортом с выключенным loop (байты/результат).
- [ ] `[5]` **Record-pass safety (5a):** при отказе движка записать в loop < 2 с / loop+punch /
      generic — откат mutes/monitor gate/automation/model-флага, запись не начинается, ошибка
      канонически EN (RU в UI); engine self-stop во время loop-записи (смена `looping`, seek,
      stop) не оставляет клипы замьюченными и корректно завершает pass.
- [ ] `[5]` **Loop band — визуал (5b):** в верхней 6 px полосе линейки (отступ 2 px) рисуется
      band: idle — заливка `accent` ~18 %; при активном loop playback — ~30 % + 2 px accent-полоса
      по низу band; handles `▼` 8×8 `accent` full по краям диапазона; band **под маркерами**
      (маркер на границе виден поверх band/handle); подписи тиков/маркеров сдвинуты на `y+9`
      (подписи ниже band, тики/маркеры не перекрывают верхние 6 px).
- [ ] `[5]` **Loop band — жесты (5b):** drag по пустой полосе (6 px, y 2..7) создаёт новый
      диапазон; drag по handle-зоне (±8 px по x от края, hit-строки y 1..8) — resize
      (`resizeStart`/`resizeEnd` без инверсии, clamp к таймлайну); `Alt`+drag по band/handle —
      перенос диапазона целиком; клик по телу range — toggle loop playback (статус
      «Loop playback on./off.»); правый клик по полосе — меню «Turn loop playback on/off» +
      «Clear loop range» (скрыто при `!hasRange && !looping`); `Esc` отменяет незавершённый
      press (уже применённые live-изменения не откатываются); курсоры/тултип (в т.ч. RU).
- [ ] `[5]` **Короткий диапазон (5b):** диапазон уже 16 px — зона делится пополам (левая =
      resize start, правая = resize end), toggle недоступен; ровно 16 px — обычное поведение
      «ближний край».
- [ ] `[5]` **Не сломаны старые жесты (5b):** scrub по линейке вне 6 px полосы, `Shift`+drag
      region selection вкл. в полосе, drag маркеров, кнопки зума/снап-чип поверх band
      (disabled-кнопка поглощает клик), hover — тот же `resolveGesture`; маркер выигрывает у
      body/create/toggle, handle-зона — у маркера; `Alt` вне полосы не меняет поведение.
- [ ] `[5]` **Open с сохранённым range (5b):** сессия с сохранёнными loop-точками открывается с
      видимым band (проверить пиксели idle/active/индикатора); `looping` при этом сброшен (см.
      reset `looping` выше).
- [ ] `[5]` **Guard записи при loop playback (5b, decision A):** при включённом loop playback
      `record()` отказывает ДО любых изменений pass-state (mutes/gate/automation/model-флаг) на
      обоих путях (model и legacy); статус: EN «Stop loop playback before recording. Loop
      recording is not available yet.», RU «Остановите воспроизведение по кругу перед записью.
      Запись в loop-режиме пока недоступна.». После выключения loop запись снова работает;
      откатные сценарии при отказе движка (reachable open pass) — в автотестах.
- [ ] `[5]` **Punch in/out — арм/дизарм и индикация (5c):** ПКМ-меню band → **Arm punch in/out**
      / **Disarm punch in/out** (EN/RU; статус «Punch in/out armed./disarmed.»); при armed:
      заливка как active + рамка и торцы `brand::error` 1 px + подпись `PUNCH` (7 px mono, при
      ширине band ≥32 px) + tooltip; loop toggle в меню disabled; клик по телу band при armed →
      ошибка в статус-строке; min окно **1.0 с** (меню/`record()` отказ «The punch range must be
      at least 1 second long.» / RU); кнопки в transport-row и хоткея нет (follow-up).
- [ ] `[5]` **Punch-запись из курсора (5c):** курсор до окна → `Record` пишит только окно
      `[in,out]` (pre/post старые клипы слышны); после окна — авто-стоп (см. ниже); частичный
      punch из курсора внутри окна → клип `[cursor,out]` (не `[in,out]`, без немой дыры).
- [ ] `[5]` **Auto-stop на punch-out (5c):** по достижении конца окна транспорт
      **останавливается** (полный `Session::stop()`, тихий — без статус-ключа); отклонение v1 —
      «playback continues» не реализовано (follow-up); с задержкой тика 10 Hz клип всё равно
      клампится к `[in,out]`.
- [ ] `[5]` **Пороги движка (5c):** курсор в мёртвой зоне (`≥ loopEnd−0.5`) → отказ
      `Engine_PunchBeforePunchOut` («Move the cursor before the punch-out.» / RU); курсор
      `≥ loopEnd+0.1` → ревинд на `loopStart−1.0` перед roll; окно <1 с → отказ
      `Engine_PunchRangeTooShort`.
- [ ] `[5]` **Границы надёжности (5c):** стоп до punch-in (звук не пошёл) → клип не создаётся,
      окно не остаётся замьюченным; ручной стоп в середине окна → незакрытый хвост окна слышен
      (размьют), покрытый кусок остаётся muted; отказ движка после prep → откат pass-state +
      восстановление prep-мьютов; zero-length take отбрасывается; повторная запись поверх уже
      замьюченных клипов не оставляет пустую undo-транзакцию; 2 перекрывающихся клипа на
      armed-треке — оба режутся; count-in окно не съедает; 2 armed трека пишутся оба; undo/redo
      prep (одна транзакция «Punch in/out»); `WavExport` с punch-флагом = без флага.
- [ ] `[5]` **Отказы (5c):** concert RECORDING-сессия → `Engine_PunchInConcertTake`; legacy/MIDI
      armed (MIDI-only → legacy-путь; MIDI+model → отказ прохода) →
      `Engine_PunchLegacyUnsupported`; при armed punch `setLoopEnabled(true)` →
      `Engine_LoopWhilePunch` («Disarm punch in/out before turning loop playback on.», RU
      «Сначала снимите punch in/out, чтобы включить воспроизведение по кругу.»);
      `setPunchInOutEnabled(true)` выключает looping; `clearLoopRange` сбрасывает и punch;
      `setLoopRange` при armed punch разрешён; запись во время armed punch при активной записи
      → `Engine_PunchWhileRecording`.
- [ ] `[5]` **Reopen и i18n (5c):** сохранённый armed punch после reopen → флаг сброшен, точки
      диапазона на месте (band виден); EN/RU-строки (7 engine + 5
      `Timeline_LoopMenuPunchEnable`/`Disable`, `Timeline_LoopStatusPunchOn`/`Off`,
      `Timeline_LoopBandPunchTooltip`) без обрезки; старые жесты band/зум/скраб/маркеры/
      `Shift`-export не сломаны.
- [ ] `[5]` **5c — код доставлен** (`e7781fd`; см. статус выше); ручные проверки выше —
      **pending у владельца**.
- [ ] `[5]` **0.1.9 polish (merge `d12f43c`) — закрытие N1–N6 + 5a/5b ниты:** закройте сессию
      (`Close`) во время активной punch-записи (после roll, до auto-stop) — take **сохраняется**:
      в `Renders`/`audiofiles` есть полный тейк и take-клип, окно не остаётся замьюченным без
      замены (нет take-клипа без записи); Discard в диалоге несохранённых изменений во время
      записи также сохраняет take (data priority). **Multi-track punch:** два armed трека, на
      одном из них прежний клип в окне отсутствует (или не покрыт take) — после раннего стопа
      у трека без take хвост окна снова звучит (per-track coverage), у трека с полным take
      мьюты остаются. Zero-length non-punch (`≤1e-6`) по-прежнему отбрасывается, крошечный
      ненулевой non-punch сохраняется. **5b:** `Alt`-hover на handle loop band показывает
      курсор перемещения (move); no-op правка loop-диапазона не помечает сессию грязной и не
      создаёт undo.
- [ ] `[5]` **Остаток 5d (pending):** docs (синхронизированы этим docs-коммитом), ручной прогон
      `[5]`, финальная приёмка владельца, опциональный финальный dmg из `main` по решению
      владельца + переустановка; loop-record — **deferred** (decision A).

## Автотесты / гейты (справочно)

```bash
scripts/local-macos-build.sh --test              # fast-set (Mac-смоук)
python3 tools/check_ui_ascii.py src --i18n       # ui-ascii: OK / ui-i18n: OK
# канон: гейт 2 на 105 — ASan-сборка + ctest 12/12 (Linux)
grep -c add_test CMakeLists.txt                  # = 12
```
