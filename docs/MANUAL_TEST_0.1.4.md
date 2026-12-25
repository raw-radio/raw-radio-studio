# Ручное тестирование релиза 0.1.4: полный приёмочный гайд по всем функциям 0.1.4

Практический гайд ручной приёмки **релиза 0.1.4** (`raw-radio-studio`, ветка `main`, HEAD `aed06c0`,
тег `v0.1.4-alpha`, версия `0.1.4`). Аудитория — **владелец**; тестируется **установленная сборка**
`/Applications/raw-radio-studio.app`. Гайд покрывает **все функции, вошедшие в 0.1.4** относительно
`v0.1.3-alpha` (2026-10-15) и относительно последней установленной до релиза dev-сборки `0.1.3`
(`a1dbdf4`/`a922bbe`, 2026-12-24), — консолидируя существующие ручные доки `MANUAL_TEST_*` (ссылки на них
остаются валидными как источники; ссылка указана в каждом блоке/кейсе — «Примечания»). Каждый кейс самодостаточен:
цель, предусловия, шаги (меню/клавиши/флаги CLI), ожидаемый результат, примечания.

Строки UI сверены с `src/ui/UiText.cpp` / `src/ui/UiTranslationsRu.cpp`, флаги CLI — с `src/main.cpp`
(`--open-project` usage), поведение — с кодом `src/studio/*`, `src/ui/*`.

**Сборка 0.1.4 = 0.1.3 + всё перечисленное в `CHANGELOG.md` [0.1.4-alpha] - 2026-12-25.** Карта блоков:

| Блок (ID) | Содержание | Источник чек-листа |
|---|---|---|
| **I18N** | P0.5 / P0.5b: локализация UI EN/RU (`TextKey`, `ui.language`), ошибки движка (`Engine_*` 395, `EngineStatusText`) | `MANUAL_TEST_I18N.md` §1–§9 |
| **FXW** | P0: fit-or-hide редактора FX, drag/resize окон FX/Markup, persist геометрии, «Scenes follow regions» | `MANUAL_TEST_FX_WINDOWS.md` §2–§5 |
| **P1** | точные сцены v3 (`pluginsExact`), bypass per-plugin/monitoring, `clipEdits`, `--verify`, перенос настроек | `MANUAL_TEST_P1.md` §1–§6 |
| **C4** | P3: шины/посылы/return/listen, мастер-цепь и live-метры, `mix.json`, перенос настроек/цепей, бейджи сцен | `MANUAL_TEST_C4.md` §1–§4 |
| **C1** | сцена региона хранит state внешнего VST (GUI + CLI, откат) | `MANUAL_TEST_C1_C2.md` §2–§3 |
| **C2** | клип-плагины `clipPlugins[]`, лимит 5, сцена/регион-рендер | `MANUAL_TEST_C1_C2.md` §4 |
| **C3** | объединённое окно FX: Track/Clip, встроенный редактор, пикер, busy-lock | `MANUAL_TEST_C3.md` §2–§14 |
| **FX** | 8 встроенных эффектов, `EffectGuidance`, `FxPanel`, один undo на drag | `CHANGELOG.md` [0.1.4]; `MANUAL_TEST_C3.md` §3 |
| **MIX** | JSON mix recipe v1–v5, `--apply-mix`, `--list-plugins`, строгий парсер | `CHANGELOG.md` [0.1.4]; `MANUAL_TEST_C1_C2.md` §3–§4 |
| **SCN** | region mix scenes (v3 snapshots, аудит), live region scenes, автосейв | `CHANGELOG.md` [0.1.4]; `MANUAL_TEST_C4.md` §3a |
| **MRK** | Markup panel, ruler drag маркеров/регионов, headless `--add-marker`/`--add-region`, `notes.json` | `CHANGELOG.md` [0.1.4] |
| **EXP** | `--export-regions`, `--export-multitrack`, `--export-stems`, `--region`/`--range`, `--tracks`, export lock | `CHANGELOG.md` [0.1.4]; `MANUAL_TEST_P4.md` §6 |
| **P2-1a/b/c/d** | автоматизация громкости/панорамы: ядро, рецепт v4, режимы `read/touch/latch/write`, лейн, рендер | `MANUAL_TEST_P2.md` §0–§5 |
| **P2-2** | автоматизация параметров плагинов: ядро, рецепт v5, write-on-move, UI/FX, рефакторинг dedup | `MANUAL_TEST_P2.md` §4b–§4e |
| **MST** | P4: master LUFS-M, `report.json` (`ok`/`measureError`/`version`), фоновый замер/Cancel, CLI-валидация, NFC ±1 мс, mastering render | `MANUAL_TEST_P4.md` §1–§6 |
| **AB** | P4-3: reference A/B (core + панель `MIX↔REF`, span, замер, отказы) | `MANUAL_TEST_P4.md` §7–§8 |
| **MSET** | P4-4: per-session mastering targets, диалог, CLI precedence | `MANUAL_TEST_P4.md` §9 |
| **P5 / MONO** | P5-0 docs, P5-1 внешний плагин, P5-2 свой плагин (отдельный репо), P5-3.1 моно-проверка (`--measure`/отчёт) | `MANUAL_TEST_P5.md` §1–§6; `MONO_CHECK.md` |
| **PREP** | concert-prep: `Open` без старта тейка (FR-CAP-28), фейдеры 0.1 дБ (FR-MX-9), моно-VU (FR-MET-1) | `MANUAL_TEST_CONCERT_PREP.md` §1–§3 |
| **REC** | FR-CAP-29 retake, FR-MX-10 сворачивание, FR-CAP-30 prealloc delta/reclaim, FR-CAP-31 channel lock | `MANUAL_TEST_CONCERT_PREP.md` §3a, §6 |
| **E8-1a/1b/2/in** | Epic 8 фазы 1a/1b/2/input: сайдбар, контролы дорожки, волна, input routing, простой горизонтальный свайп | `MANUAL_TEST_EPIC8.md` `[1a]`/`[1b]`/`[2]`/`[input]` |
| **E8-3a/3b/4/5a/5b/5c** | Epic 8 фазы 3a/3b/4/5a/5b/5c (диагностика, пары метров, таймлайн, loop core/band, punch-in/out) | `MANUAL_TEST_EPIC8.md` `[3]`/`[4]`/`[5]` |
| **R7** | mentor v1 (out-of-app): `context.json`, opencode skill/agent, verifier | `MANUAL_TEST_AGENT.md` A1–A5 |
| **REG** | регресс-смок | — |

**Что НЕ входит (отложено / follow-up — не дефекты):**
- **Loop-record** (запись на зацикленном транспорте) — отложен (**decision A**); на 0.1.4 запись при включённом loop
  playback отклоняется guard'ом `Engine_RecordWhileLooping`.
- «Playback continues» после punch-out — v1 останавливает транспорт полностью (тихий полный `stop()`).
- Хоткей/кнопка punch, punch по MIDI, pre-roll отдельно от count-in — follow-up.
- **In-app Assistant** — отдельное решение владельца (NG12); R7 только out-of-app.
- **Soak-гейт записи** (`docs/RECORDING_SOAK.md`) **не пройден** — живые концерты остаются на `cm-record`.
- **P5-2** свой плагин ширины (`raw-radio-studio-stereo`) **не бандлится** (NFR-L-5) и не является частью
  поставки; remote/Linux-сборка и приёмка — pending.
- P5-1 кандидаты внешних плагинов **не утверждены**; редактор LV2 в GUI, `ffmpeg ebur128`, end-to-end
  −13.5 LUFS с внешним лимитером — pending.
- Follow-up'ы ревью **N1–N6** Epic 8 (закрытие сессии во время punch-roll и т.п.) и follow-up'ы P2/P3/P4
  (M-A пустая цепь как очистка, `"ab"` в отчёте из GUI не пишется, `reorder` треков/clip drag и др.) —
  не блокеры.
- Ручные приёмки на упакованных сборках — **pending у владельца** (этот гайд — их единый чек-лист).

**Статус гайда:** ручной прогон **pending у владельца** (2026-12-25). Консолидация: 2026-12-25 — добавлены
блоки всех остальных функций 0.1.4 сверх 87 кейсов Epic 8 3/4/5 и R7; §7.

---

## 1. Предусловия и как фиксировать результат

### 1.1. Сборка и перезапуск GUI

1. Убедиться, что установлена именно 0.1.4:
   ```bash
   /Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio --version
   # → raw-radio-studio 0.1.4  (JUCE 9.0.3, Tracktion Engine 3.5.0)
   ```
   Если выводится `0.1.3` (или меньше) — установка ещё не завершена: **тесты не начинать**, дождаться установки.
   Быстрый признак 0.1.4 в GUI: в правом кластере линейки есть **snap-чип** `Snap off` (в 0.1.3 его нет),
   в нижней строке — триада `LAT … | XRUN … | CPU …`, в верхней 6 px полосе линейки — loop band.
2. **Перезапустить GUI.** Старый процесс приложения (на момент установки — **PID 38724**; актуальный
   проверить `pgrep -fl raw-radio-studio`) держит в памяти **старый** бинарь 0.1.3 до перезапуска:
   закрыть его (`Cmd+Q` в окне приложения или `kill 38724`, если PID прежний) и открыть
   `/Applications/raw-radio-studio.app` заново. Убедиться, что процесс один и запущен из `/Applications`.
3. Безопасность: работа только с **копиями** в `$TMPDIR/raw-radio-0.1.4-test/`; `~/concerts/*` (оригиналы),
   релизные артефакты и установленную сборку **не менять**; реальные концертные сессии не открываются
   «на запись».
4. Аудиоустройство открыто (встроенная карта, 2 канала — минимум; XR18 18 каналов — для пар каналов и записи
   входов). **Наушники обязательны** для записи/мониторинга (софт-монитор в колонки = акустическая петля).
   Если для кейса нет устройства/каналов — это **`SKIP`** с причиной (не `FAIL`).
5. Бэкап настроек — тестами меняются ключи `ui.timeSnapEnabled`, `ui.timeSnapSeconds`, `ui.timelineView`,
   `ui.showMeterPanel`, `ui.language`, `ui.fxWindowX/Y/Width/Height`, `ui.markupWindowX/Y/Width/Height`,
   `ui.scenesFollowRegions`, `ui.inputsCollapsed`, `ui.sidebar*`, `ui.automationLaneOpen`,
   `ui.automationMasterLaneOpen`, `ui.waveformScale`, `ui.waveformNormalise`, `lastDir.reference`
   (путь — как в `MANUAL_TEST_I18N.md`):
   ```bash
   W="${TMPDIR%/}/raw-radio-0.1.4-test"; mkdir -p "$W"
   SETTINGS="$HOME/Library/Application Support/raw-radio-studio/raw-radio-studio.settings"
   cp "$SETTINGS" "$W/settings.backup.xml" 2>/dev/null || true
   ```
6. Тестовые копии:
   ```bash
   # короткая тестовая сессия (несколько клипов на 1–2 треках) — под руку или новая:
   cp -R <путь-к-тестовой-сессии> "$W/session-test"
   # опционально — копия концерта для REG-08 (band в концертной студийной сессии) и R7:
   cp -R ~/concerts/<slug> "$W/<slug>-copy"   # только копия, оригинал read-only
   ```
   Для панч-кейсов (E8-5c) удобнее короткая **1-трековая** копия с одним клипом ~8 с и определённым input-треком
   (модель входов: 1 armed, вход 1).
7. **CLI-проверки** — на копиях в `$W`, **GUI закрыт** на той же копии (иначе два процесса пишут один Edit):
   `BIN=/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio`; полный список флагов —
   `"$BIN" --open-project` без значения печатает usage: `--verify`, `--add-marker <seconds>`,
   `--add-region <start:end>`, `--apply-mix <file.json>`, `--export-regions [<dir>]`,
   `--export-session <file.wav>`, `--normalise-lufs <x>`, `--true-peak <x>`, `--plain-render`,
   `--export-multitrack <dir>`, `--export-stems <dir> [--include-master]`, `--region <n|label>` /
   `--range <a:b>`, `--tracks 1,2,7`, `--no-scenes`, `--export-context [<file>]`; плюс `--list-plugins`,
   `--measure <file.wav>`, `--version`, `--list-devices`. `--help` нет.
8. **Rollback** (возврат на 0.1.3, если релиз 0.1.4 не принимается): закрыть приложение и запустить бинарь из
   последнего бэкапа установщика — `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261225T135813Z/raw-radio-studio.app`
   (содержит 0.1.3; проверить `--version` перед использованием). Прежний бэкап —
   `…/Applications-raw-radio-studio.app.20261224T165747Z/` (сборка `f52f156`).

### 1.2. Как фиксировать результат

Для каждого кейса — одно из: **`PASS`** (всё по ожиданию), **`FAIL`** (расхождение), **`SKIP`** (невыполнимо
на машине: нет устройства/каналов/модели — указать причину). Таблица отметок — §6.

Для `FAIL` приложить: ID кейса, шаги воспроизведения, **точный** текст/поведение, скриншот и/или лог.
Severity:
- **Blocker** — падение/зависание, потеря или порча данных сессии, звук не пишется/пишется не туда,
  регресс сохранности концертного проекта, отказ без сообщения, порча экспортируемого WAV;
- **Major** — функция не работает или работает не по контракту (неверный диапазон, отказ записи,
  потерянные мьюты/незамьюченная дыра, не тот guard, не применяются настройки), обходной путь неочевиден;
- **Minor** — визуал/текст/тултип/обрезка/цвет/мигание, не влияющие на данные и звук.

**Известные отклонения от UX-спеки (не баги)** — §5; при `FAIL` сначала сверить с этим списком.

---

## 2. Карта покрытия

| Блок | Тест-кейсы | Источник | Приоритет |
|---|---|---|---|
| I18N — локализация EN/RU, ошибки движка (P0.5/P0.5b) | `I18N-01…I18N-13` | `MANUAL_TEST_I18N.md` §1–§9; `EngineStatusText.h`; `UiTranslationsRu.cpp`; 1 347 ключей (395 `Engine_*`) | P1 (`I18N-01/02/07` — P0 по регрессу) |
| FXW — окна FX/Markup, fit-or-hide, persist (P0) | `FXW-01…FXW-13` | `MANUAL_TEST_FX_WINDOWS.md` §2–§5; `OverlayWindowGeometry.h` | P1 |
| P1 — точные сцены v3, bypass, clipEdits, verify | `P1-01…P1-20` | `MANUAL_TEST_P1.md` §1–§6; `MixRecipe.h`; `PluginSettingsTransfer.h` | P1 |
| C4 — P3: шины/мастер/`mix.json`/перенос/бейджи | `C4-01…C4-24` | `MANUAL_TEST_C4.md` §1–§4; `BusModel.h`; `MasterMeterModel.h`; `MixFileModel.h`; `SceneBadgeModel.h` | P1 |
| C1 — сцена региона хранит state VST | `C1-01…C1-09` | `MANUAL_TEST_C1_C2.md` §2–§3 | P1 |
| C2 — клип-плагины `clipPlugins[]` | `C2-01…C2-08` | `MANUAL_TEST_C1_C2.md` §4 | P1 |
| C3 — окно FX (Track/Clip, редактор, пикер) | `C3-01…C3-14` | `MANUAL_TEST_C3.md` §2–§14; `FxPanel`; `FxWindowModel.h` | P1 |
| FX — 8 встроенных эффектов, `EffectGuidance`, `FxPanel` | `FX-01…FX-08` | `CHANGELOG.md` [0.1.4]; `EffectGuidance.h`; `FxPanel`; `MANUAL_TEST_C3.md` §3 | P1 |
| MIX — рецепт v1–v5, `--apply-mix`, `--list-plugins` | `MIX-01…MIX-14` | `CHANGELOG.md` [0.1.4]; `MixRecipe.h`; `MixRecipeApply.cpp`; `src/main.cpp` | P1 |
| SCN — region mix scenes, live-scene | `SCN-01…SCN-08` | `CHANGELOG.md` [0.1.4]; `RegionSceneController`; `Marker_*` | P1 |
| MRK — авторство маркеров/регионов, ruler drag, headless | `MRK-01…MRK-11` | `CHANGELOG.md` [0.1.4]; `MarkerListPanel`; `MarkerLayout.h`; `Session::*MarkerDrag` | P1 |
| EXP — экспорт регионов/multitrack/stems, `--tracks`, export lock | `EXP-01…EXP-11` | `CHANGELOG.md` [0.1.4]; `RegionExport*`; `ExportSelection.h`; `EditActionLock.h` | P1 |
| P2-1a — ядро автоматизации, orphan, pair API | `P2-1a-01…P2-1a-08` | `MANUAL_TEST_P2.md` §0, §4; `UX_AUTOMATION.md` | P1 |
| P2-1b — лейн: открытие, точки, Безье, snap | `P2-1b-01…P2-1b-08` | `MANUAL_TEST_P2.md` §1–§2, §3c | P1 |
| P2-1c — режимы, write-on-move, рецепт v4, fader offset | `P2-1c-01…P2-1c-11` | `MANUAL_TEST_P2.md` §3, §3b, §4a; `CHANGELOG.md` | P1 |
| P2-1d — рендер с автоматизацией, UI 1d | `P2-1d-01…P2-1d-04` | `MANUAL_TEST_P2.md` §3c, §5 | P1 |
| P2-2 — plugin parameter automation (v5, UI, dedup) | `P2-2-01…P2-2-10` | `MANUAL_TEST_P2.md` §4b–§4e | P1 |
| MST — P4: LUFS-M, report, CLI, Cancel, NFC, render | `MST-01…MST-17` | `MANUAL_TEST_P4.md` §1–§6; `RenderReport`; `WavExport`; `src/main.cpp` | P1 (`MST-04/05/08/10` — P0) |
| AB — reference A/B (core + панель) | `AB-01…AB-17` | `MANUAL_TEST_P4.md` §7–§8; `UX_AB_REFERENCE.md`; `ReferenceAbPanel` | P1 |
| MSET — P4-4 mastering settings | `MSET-01…MSET-14` | `MANUAL_TEST_P4.md` §9; `UX_MASTERING_SETTINGS.md`; `MasteringTargets.h` | P1 |
| P5 — P5-0..P5-4 (docs, плагины, интеграция, приёмка) | `P5-01…P5-08` | `MANUAL_TEST_P5.md` §1–§6; `PLUGIN_SET.md`; `adr/0006` | P2/pending (P5-2 вне сборки) |
| MONO — P5-3.1 моно-проверка (`--measure`/отчёт) | `MONO-01…MONO-08` | `MANUAL_TEST_P5.md` §4; `MONO_CHECK.md`; `MonoSum.h` | P1 |
| PREP — concert-prep (Open, 0.1 дБ, моно-VU) | `PREP-01…PREP-12` | `MANUAL_TEST_CONCERT_PREP.md` §1–§3 | P1 |
| REC — retake/collapse, recorder hotfix FR-CAP-30/31 | `REC-01…REC-14` | `MANUAL_TEST_CONCERT_PREP.md` §3a, §6; `CHANGELOG.md` Fixed | P0 (`REC-08/09/12/13`) — звук/данные |
| E8-1a — сайдбар, лейны, горизонтальный свайп | `E8-1a-01…E8-1a-06` | `MANUAL_TEST_EPIC8.md` `[1a]`; `TimelineViewState.h`; `CHANGELOG.md` | P1 |
| E8-1b — контролы в дорожке, хоткеи, метры | `E8-1b-01…E8-1b-04` | `MANUAL_TEST_EPIC8.md` `[1b]` | P1 |
| E8-2 — волна клипов, шкала/normalise | `E8-2-01…E8-2-05` | `MANUAL_TEST_EPIC8.md` `[2]` | P1 (визуал) |
| E8-in — input routing & recording semantics | `E8-in-01…E8-in-11` | `MANUAL_TEST_EPIC8.md` `[input]`; `CHANGELOG.md` Changed | P1 |
| E8-3a — статус-строка и диагностика (фаза 3a) | `E8-3a-01…E8-3a-07` | EPIC8 `[3]`; UX_SPEC §6; `RuntimeDiagnostics.h` | P0: `E8-3a-01/03/04/06`; остальные — P1 |
| E8-3b — пары входных метров (фаза 3b) | `E8-3b-01…E8-3b-07` | EPIC8 `[3]`; `InputMeterPairs.h`; UX §6.4 | P1 (визуал/метраж) |
| E8-4 — таймлайн: follow/snap/zoom (фаза 4) | `E8-4-01…E8-4-15` | EPIC8 `[4]`; `TimeGridSnap.h`; `TimelineRulerControls.h` | P0: `E8-4-01/03/05/10`; остальные — P1 |
| E8-5a — loop playback core (фаза 5a) | `E8-5a-01…E8-5a-08` | EPIC8 `[5]` (5a); `LoopRangeMath.h`; `Session.cpp` | P0 |
| E8-5b — loop band: визуал и жесты (фаза 5b) | `E8-5b-01…E8-5b-14` | EPIC8 `[5]` (5b); `TimelineLoopBand.h` | P0: `E8-5b-06/07/11/14`; остальные — P1 |
| E8-5c — punch in/out (фаза 5c) | `E8-5c-01…E8-5c-22` | EPIC8 `[5]` (5c); `PunchPlan.h`; `Session.cpp` | P0: `E8-5c-01/06/07/10/11/12/17`; остальные — P1 |
| R7 — mentor v1 (out-of-app) | `R7-01…R7-06` | `MANUAL_TEST_AGENT.md` A1–A5, §6 | P1 (вне приложения) |
| REG — регрессия (smoke) | `REG-01…REG-08` | Epic 8 `[1a]`/`[1b]`/`[2]`, старые пути | P0/P1 |

**Пометка о консолидации:** блоки `I18N`, `FXW`, `P1`, `C4`, `C1`, `C2`, `C3`, `P2-1*/P2-2`,
`MST`, `AB`, `MSET`, `P5*/MONO`, `PREP`, `REC`, `E8-1a/1b/2/in` перенесены (консолидированы) из
существующих `docs/MANUAL_TEST_*.md`; оригиналы остаются валидными источниками — в каждом блоке указан
файл и раздел, в «Примечаниях» кейсов — конкретный подраздел. Блоки `FX`, `MIX`, `SCN`, `MRK`, `EXP`
описывают новое в 0.1.4 по `CHANGELOG.md` и коду (отдельного старого `MANUAL_TEST_*` у них нет).

**Итого:** **397** тест-кейсов (ID без дублей; чек-лист §6 = все `####`-заголовки TC в том же порядке):
**87** исходных (`E8-3a`, `E8-3b`, `E8-4`, `E8-5a/5b/5c`, `R7`, `REG`) + **310** новых/консолидированных.

---

## 3. Тест-кейсы

**Общие сокращения.** «Сессия-копия» — тестовая сессия в `$W` (п. 1.1); «устройство открыто» — аудиоустройство
выбрано и звук есть; `W` — `${TMPDIR%/}/raw-radio-0.1.4-test`. Хоткеи: `Space` — play/stop, `R` — record/stop,
`A` — arm/disarm трека под курсором, `S` — split, `D` — duplicate, `L` — loop x2, `Delete` — удалить клип,
`Cmd/Ctrl+Z` — undo, `Esc` — отмена. `Cmd` = `Ctrl` на Windows/Linux.

### 3.1. P0.5 / P0.5b — локализация UI EN/RU и ошибок движка (I18N-*)

**Источник:** [`MANUAL_TEST_I18N.md`](MANUAL_TEST_I18N.md) §§1–8 (консолидировано; детали — там).
Каталог: **395 ключей `Engine_*`**, всего `RRS_UI_TEXT_KEYS` **1 347** (= 952 + 395), RU — в
`src/ui/UiTranslationsRu.cpp`; граница — `EngineStatusText` (`src/ui/EngineStatusText.{h,cpp}`),
`SessionStatusText.h`. Настройки: `raw-radio-studio.settings`, ключ `ui.language` (`system`/`en`/`ru`).
**Перед блоком — бэкап настроек (п. 1.1).** Проверять при выбранном `Русский` (после перезапуска);
аргументы (имена, пути, paramID, числа, JSON-пути) остаются **дословно**, `{error}`/`{reason}` —
локализуются рекурсивно (глубина ≤ 3).

#### I18N-01 — Переключение языка, prompt о перезапуске, ключ `ui.language`

- **Цель.** Язык выбирается в Settings и применяется после перезапуска.
- **Предусловия.** Запуск без `ui.language` (или бэкап без ключа); не-RU локаль ОС.
- **Шаги.** 1) Запустить приложение без ключа — язык стартует как «Системный». 2) Settings → контрол `Язык` (`Language`): три пункта `Системный` / `English` / `Русский`. 3) Выбрать `Русский` — prompt о перезапуске; до перезапуска UI на прежнем языке. 4) Проверить `<VALUE name="ui.language" val="ru"/>` в settings (остальные ключи не тронуты). 5) Перезапустить → UI на русском; вернуть `English` → prompt → перезапуск; затем `Системный` → `val="system"`.
- **Ожидаем.** Живого переключателя нет; строка `ui.language` меняется и только она; после рестарта UI на выбранном языке.
- **Примечания.** Детали — `MANUAL_TEST_I18N.md` §1.

#### I18N-02 — После рестарта RU: все поверхности без английских литералов

- **Цель.** В RU-режиме переведены все панели/строки, токены и форматы не переведены.
- **Предусловия.** `Русский` после перезапуска; открытая сессия-копия.
- **Шаги.** 1) Главное окно: меню/тулбар, сайдбар, заголовки и кнопки панелей. 2) `Inputs`/`Tracks`, `IN NN`, роли, `Rec`/`Mon`. 3) `Plugins`, `Routing`/`Outputs`, `Mixer`, `Device`, `Piano roll`, `Timeline`, `Meters` (`MeterPanel`, `CompactMeters`, `InputMeter`). 4) Окно FX: заголовок, `Track/Clip`, пикер, пустые/ошибочные состояния, `EffectGuidance`, карточка `Editor WxH does not fit` и `Enlarge the FX window or use Open in window`. 5) `Markup`: строки/меню/тултипы/экспорт-строки. 6) `Concert record`, `Settings`, `About`. 7) Статусы, notice `Scenes follow regions`, ошибки валидации UI-уровня.
- **Ожидаем.** Ни одного английского литерала там, где ожидается перевод; **не переведены** `VST`/`AU`/`LV2`/`TRK`/`IN`/`FX`/`M`/`S`/`N`/`A`/`L`/`R`/`P`/`F`, `N/5`, единицы (dB, LUFS, ms, s, Hz), пути, имена плагинов, JSON/settings-ключи.
- **Примечания.** Детали — `MANUAL_TEST_I18N.md` §2.

#### I18N-03 — Минимальные размеры окон FX/Markup в RU

- **Цель.** Русские строки не обрезаются и не наезжают.
- **Предусловия.** RU-UI; окна FX (default 1000×640, min 840×560) и Markup (default 560×420, min 420×280).
- **Шаги.** 1) Открыть FX и Markup, осмотреть подписи/кнопки/чипы/бейджи/статус. 2) Уменьшить оба окна до минимума. 3) Открыть карточку «не влезает» в FX.
- **Ожидаем.** Бюджеты соблюдены (чипы 68 px, кнопки 168 px, строка статуса 22 px), ничего не обрезано/не наложено; `Open in window` доступна.
- **Примечания.** Детали — `MANUAL_TEST_I18N.md` §3.

#### I18N-04 — `System` и локаль ОС

- **Цель.** `ui.language=system` следует локали ОС; явный выбор важнее.
- **Предусловия.** Редактируемый `ui.language`.
- **Шаги.** 1) `system` + `LANG=ru_RU.UTF-8` (или `-AppleLanguages '(ru)'`) → RU. 2) `system` + `LANG=en_US.UTF-8`/`de` → EN. 3) `en` на русской локали → EN. 4) `ru` на английской локали → RU.
- **Ожидаем.** Все четыре комбинации дают ожидаемый язык (`SystemStats::getUserLanguage()`).
- **Примечания.** Детали — `MANUAL_TEST_I18N.md` §4.

#### I18N-05 — `ui.language` не попадает в проект

- **Цель.** Язык — глобальная настройка, не свойство сессии.
- **Предусловия.** Копия сессии в `$W`; язык меняется.
- **Шаги.** 1) Сменить язык и перезапустить — значение в settings. 2) Открыть копию, сделать правку, Save. 3) `grep -r ui.language` по `.tracktionedit`, сценам, рецептам, `mix/`, `raw/`, `studio/`. 4) Сравнить mtime/содержимое `.tracktionedit`/`notes.json` до и после смены языка.
- **Ожидаем.** `ui.language` только в settings; в файлах проекта — пусто; переключение языка не меняет проект.
- **Примечания.** Детали — `MANUAL_TEST_I18N.md` §5.

#### I18N-06 — Старые настройки без ключа и мусорное значение

- **Цель.** Обратная совместимость и устойчивость к мусору.
- **Предусловия.** Бэкап настроек без `ui.language`; возможность вписать `val="кошка"`.
- **Шаги.** 1) Вернуть бэкап без ключа → запуск. 2) Вписать `val="кошка"`/`xx` → запуск.
- **Ожидаем.** Ведёт себя как `Системный`, приложение стартует без ошибок.
- **Примечания.** `MANUAL_TEST_I18N.md` §6.

#### I18N-07 — P0.5b: A/B-панель и мастеринг-диалог по-русски

- **Цель.** Ошибки A/B и мастеринга локализованы на границе UI.
- **Предусловия.** RU-UI; сессия с эталоном/мастеринг-диалогом (блоки AB, MSET).
- **Шаги.** 1) A/B: отказ загрузки/замера (`Ab_Failed`/`Ab_LoadFailed` и строки-причины), отказ при идущем замере, сохранение во время замера. 2) Мастеринг-диалог: `Mst_SaveFailed{error}`.
- **Ожидаем.** Напр. «Не удалось загрузить эталон…» с русской причиной; `Cannot {action} while an A/B measurement is running.` → «Действие \"{action}\" недоступно, пока идёт замер A/B.» (`{action}` из словаря известных фраз, иначе verbatim); `Cannot save the session while an A/B measurement is running.` — по-русски; `Could not save the session.` → «Не удалось сохранить сессию.».
- **Примечания.** `MANUAL_TEST_I18N.md` §8, первые два пункта.

#### I18N-08 — P0.5b: экспорт/рендер, отмена и ошибки целостности файла

- **Цель.** Сообщения рендера локализованы; классификация отмены — по EN до локализации.
- **Предусловия.** RU-UI; запуск экспорта/рендера (блоки MST/EXP).
- **Шаги.** 1) Вызвать ошибку/отмену экспорта (session/region/stems). 2) Сымитировать ошибку целостности файла (`Could not remove the new destination file: {path}` / `Backup is missing: {path}`) при возможности.
- **Ожидаем.** `Main_ExportFailed`, `Marker_StemsFailed`, `Could not start the offline render.`/`Could not start the render.` — по-русски; `{path}` дословно; `Cancelled` → «Отменено».
- **Примечания.** `MANUAL_TEST_I18N.md` §8.

#### I18N-09 — P0.5b: FX-панель, Inputs/Tracks, session guards, concert lock

- **Цель.** Ошибки движка в статусе/тосте панелей локализованы, имена/пути verbatim.
- **Предусловия.** RU-UI; сессия с треками; попытка отказов.
- **Шаги.** 1) FX: ошибка создания плагина/редактора, лимиты, вставка (`setStatus`/`setStatusWithWarnings`/`setErrorStatus`/`onNotice`). 2) Inputs/Tracks: `No input assigned. Assign an input to this track first.`, `No input device is open…`, `Arm a track before recording.`, `Could not arm "{name}": {reason}`. 3) Session guards: `Cannot remove a track while it is recording. Stop the take first.`, `Cannot remove the last track.`, `No session is open.`, `Open a session first.` 4) Концертная блокировка каналов (`Concert_ChannelLockedStatus` / `Engine_ChannelLocked`).
- **Ожидаем.** Все строки по-русски; имя плагина/путь/имя трека — verbatim.
- **Примечания.** `MANUAL_TEST_I18N.md` §8; ключи `Engine_*`.

#### I18N-10 — P0.5b: warnings-списки, Device, MixRecipe `where: reason` и scope-словарь

- **Цель.** Списки предупреждений и ошибки рецептов локализованы; префиксы/where — verbatim.
- **Предусловия.** RU-UI; проект/рецепт с предупреждениями (например orphan curve, missing optional плагин); устройство можно «занять»/отключить.
- **Шаги.** 1) Открыть сессию/импорт с warnings (в т.ч. `ignored orphan automation curve…`). 2) Device: busy / not found. 3) `--apply-mix`/сцена с ошибкой `where: reason` (напр. `tracks[1]`, `clip "X" on track N`, `region 12`, `bus "X"`, `master`).
- **Ожидаем.** Warnings склеены двумя пробелами, `warning: ` → `предупреждение: `, `error: ` → `ошибка: `; Device-тексты по-русски с сохранением имён/путей; префикс до последнего `": "` — verbatim, причина — по-русски; `{scope}`: `track N`→«трек N», `bus "X"`→«шина "X"», `clip "X" on track N`→«клип "X" на треке N», `master`→«мастер»; непокрытые причины и составные с ` (skipped)` — fallback EN (не баг).
- **Примечания.** `MANUAL_TEST_I18N.md` §8.

#### I18N-11 — P0.5b: словарь аргументов, идемпотентность, глубина вложенности

- **Цель.** Аргументы шаблонов переводятся по словарю; повторный проход не портит строку.
- **Предусловия.** RU-UI; сообщения с `{parameter}`/`{label}` (`volume`/`pan`), `{owner}`, `{inputs}`, `{limit}` (1..9 мин, лимит 5 мин), `Engine_NotEnoughDiskForTake`.
- **Шаги.** 1) Воспроизвести отказы с этими аргументами (том/панорама, владелец трека, число входов, лимит длительности, диск). 2) Проверить строки с `where`-суффиксом и вложенными `{error}`/`{reason}`. 3) Проверить where-префикс с кириллицей и неизвестную строку.
- **Ожидаем.** `{parameter}`/`{label}` → «громкость»/«панорама»; `{owner}` `track …` → «трек …»; `{inputs}` `N input(s)` → «N вх»; `{limit}` включая 1..9 мин; `Engine_NotEnoughDiskForTake` нейтрально «({n} кан.)», числовые `{needed}`/`{reserve}`/`{free}` verbatim; причины с `where` не переводятся повторно; where-префикс с кириллицей не трогается; вложенные `{error}`/`{reason}` русские (≤3); неизвестная строка — EN.
- **Примечания.** `MANUAL_TEST_I18N.md` §8.

#### I18N-12 — EN-регресс и что остаётся EN by design

- **Цель.** В EN-режиме строки канонические; CLI/JSON/логи — всегда EN.
- **Предусловия.** Переключить на `English` (перезапуск); те же поверхности.
- **Шаги.** 1) Повторить I18N-07…I18N-11 в EN-режиме. 2) Запустить CLI (`--verify`, `--measure`, `--export-regions`), прочитать `*.report.json`, логи, undo-имена.
- **Ожидаем.** EN-строки без изменений; CLI/`RenderReport` JSON (`measureError`, `warnings`, `ok:false`), логи/диагностика, undo-имена, сырые тексты Tracktion/JUCE/ALSA/плагинов, технические коды/пути/paramID/числа — одинаковы в RU и EN.
- **Примечания.** `MANUAL_TEST_I18N.md` §7/§8; непокрытые причины `MixRecipe` (~190), `rollback incomplete:`/`unknown restore error`, лог-строки рекордера, составное xrun-warning — fallback EN.

#### I18N-13 — Каталог и автотесты i18n (справочно)

- **Цель.** Число ключей и проверки каталога сходятся.
- **Предусловия.** Клон репо; python3.
- **Шаги.** 1) `python3 tools/check_ui_ascii.py src --i18n`. 2) `scripts/local-macos-build.sh --test` (fast-set 3/3, секунды). 3) `grep -c add_test CMakeLists.txt` (= 12).
- **Ожидаем.** `ui-ascii: OK` / `ui-i18n: OK`; 1 347 ключей (952 + 395 `Engine_*`); fast-set 3/3; юнит-кейсы `ui text:*`, `ui engine text:*` зелёные.
- **Примечания.** `MANUAL_TEST_I18N.md` §9; числа — канон на гейте 2 (Linux-105).

### 3.2. P0 — окна FX/Markup: fit-or-hide, drag/resize, persist (FXW-*)

**Источник:** [`MANUAL_TEST_FX_WINDOWS.md`](MANUAL_TEST_FX_WINDOWS.md) §§2–5 (детали и `[ ]`-чеклист — там).
**Подготовка:** копия в `$TMPDIR/raw-radio-0.1.4-test/` (например `rap-061226-nik-7` → `rap-p0`), два региона
`--add-region 0:10 --add-region 20:30`, 2–3 реальных плагина из `--list-plugins` (VST3 + AU + свой),
бэкап settings. Открыть копию: тулбар `Concert` → `Open concert session...`.

#### FXW-01 — P0-1: fit-or-hide нативного редактора (VST3)

- **Цель.** Редактор плагина никогда не рисуется за рамкой окна FX.
- **Предусловия.** Трек `mic`, FX открыт, вставлен VST3 (например `Michael Willis and Rob vd Berg | Dragonfly Hall Reverb`).
- **Шаги.** 1) Выбрать плагин в цепи — редактор в рамке 1 px/inset 8. 2) Уменьшить окно FX (минимум 840×560), чтобы редактор не помещался. 3) Увеличить окно обратно. 4) Проверить `Open in window` при карточке.
- **Ожидаем.** При нехватке места редактор **полностью исчезает**, справа карточка `Editor WxH does not fit` и текст `Enlarge the FX window or use Open in window.`; `Open in window` активна; при увеличении редактор возвращается без пересоздания (состояние/параметр сохранился); пикселей за рамкой/вне окна FX нет.
- **Примечания.** `MANUAL_TEST_FX_WINDOWS.md` §2.

#### FXW-02 — P0-1: AU, третий плагин, resizable-редактор, ресайз главного окна

- **Цель.** Поведение fit-or-hide воспроизводится на разных плагинах и при ресайзе хоста.
- **Предусловия.** AU-плагин (`Apple | AUMatrixReverb`/`AUReverb2`), третий плагин из списка, плагин с resizable-редактором.
- **Шаги.** 1) Повторить уменьшение/увеличение окна FX для AU и третьего плагина. 2) Resizable-редактор: растянуть его за пределы viewport собственной ручкой. 3) Уменьшить главное окно при открытом FX с редактором.
- **Ожидаем.** У каждого плагина увеличение возвращает редактор, уменьшение — карточка/скрытие; self-resize за границы → скрыт карточкой `does not fit` (не вылезает), возврат в границы → видим; окно FX clamp'ится в `reduced(20)`.
- **Примечания.** `MANUAL_TEST_FX_WINDOWS.md` §2; возможен лишний кадр hide/show при self-resize (остаточный минор).

#### FXW-03 — P0-1: `Open in window` / `Embed`, один редактор на инстанс

- **Цель.** Один редактор на инстанс плагина.
- **Предусловия.** Карточка `does not fit` (или встроенный редактор).
- **Шаги.** 1) Нажать `Open in window` → отдельное окно. 2) `Embed` → возврат встроенного (или карточка, если окно мало). 3) Проверить отсутствие двух редакторов одновременно.
- **Ожидаем.** Отдельное окно открывается; `Embed` закрывает его и встраивает редактор; двух редакторов нет.
- **Примечания.** `MANUAL_TEST_FX_WINDOWS.md` §2; `MANUAL_TEST_C3.md` §6.

#### FXW-04 — P0-1: `Esc` в хроме окна FX и в редакторе

- **Цель.** Клавиши не ломают редактор.
- **Предусловия.** FX с встроенным редактором.
- **Шаги.** 1) `Esc` в хроме окна FX. 2) `Esc` внутри нативного редактора.
- **Ожидаем.** В хроме `Esc` закрывает окно FX; внутри редактора `Esc` уходит плагину и не закрывает окно FX; редактор не ломается.
- **Примечания.** `MANUAL_TEST_FX_WINDOWS.md` §2.

#### FXW-05 — P0-2: перетаскивание окна FX за заголовок

- **Цель.** Окно перетаскивается, но не за контролы и не за пределы хоста.
- **Предусловия.** Окно FX открыто; `ui.fxWindowX/Y/Width/Height` сохранены.
- **Шаги.** 1) Потянуть за пустую часть заголовка `FX - TRK n …` (порог 3 px, курсор-«рука»). 2) Перетащить к краю главного окна. 3) Кликнуть по чипам `Track|Clip`/`clipBox`/счётчику/кнопкам.
- **Ожидаем.** Окно едет с заголовка; остаётся целиком внутри `reduced(20)`; клик по контролу drag не начинает, кнопки работают.
- **Примечания.** `MANUAL_TEST_FX_WINDOWS.md` §3.1.

#### FXW-06 — P0-2: resize окна FX, минимум 840×560

- **Цель.** Ресайз за левый/верхний край/угол, противоположное ребро закреплено.
- **Предусловия.** Окно FX открыто.
- **Шаги.** 1) Тянуть левый/верхний край (6 px) и угол (12 px) до минимума и максимума. 2) Временно уменьшить главное окно и вернуть.
- **Ожидаем.** Окно ресайзится; минимум **840×560**; противоположное ребро закреплено; не выходит за главное окно; при возврате размера хоста — сохранённая пользовательская геометрия (не «сжалось навсегда»).
- **Примечания.** `MANUAL_TEST_FX_WINDOWS.md` §3.1.

#### FXW-07 — P0-2: `Esc` отменяет drag/resize

- **Цель.** Отменённый жест не сохраняется.
- **Предусловия.** Заданная геометрия окна FX.
- **Шаги.** 1) Начать drag/resize, не отпуская мышь нажать `Esc`, отпустить. 2) Перезапустить приложение и открыть FX.
- **Ожидаем.** Окно возвращается к полной **предыдущей** геометрии (позиция и размер); после рестарта — именно она, не отменённая.
- **Примечания.** `MANUAL_TEST_FX_WINDOWS.md` §3.1/§4.

#### FXW-08 — P0-2: окно Markup — drag, resize, минимум 420×280

- **Цель.** Панель `Markup` ведёт себя так же.
- **Предусловия.** Панель `Markup` открыта (кнопка тулбара `Markup`).
- **Шаги.** 1) Тянуть за пустую часть заголовка/строку подписей (не за строки списка/кнопки). 2) Ресайз краем/углом; минимум. 3) Нажать `Add marker`, `Make region`, открыть меню региона.
- **Ожидаем.** Перемещается/ресайзится; default **560×420**, минимум **420×280**, clamp `reduced(20)`; `Esc` отменяет жест; строки/кнопки работают после move/resize.
- **Примечания.** `MANUAL_TEST_FX_WINDOWS.md` §3.2; `PluginBrowser`/`RoutingPanel` в P0 не перетаскиваются (P3).

#### FXW-09 — P0-2: persist геометрии FX/Markup между запусками

- **Цель.** Позиция и размер переживают `Cmd+Q`; живут в settings, не в проекте.
- **Предусловия.** Бэкап settings.
- **Шаги.** 1) Переместить/изменить размер FX (например 1100×700 в (150,120)) и Markup, закрыть окна. 2) `Cmd+Q`, запуск, открыть копию. 3) `grep -nE 'fxWindow|markupWindow|scenesFollowRegions' "$SETTINGS"`; проверить отсутствие ключей в `studio/session.tracktionedit`.
- **Ожидаем.** Окна открываются в той же позиции/размере; ключи `ui.fxWindowX/Y/Width/Height`, `ui.markupWindowX/Y/Width/Height` есть в settings и отсутствуют в проекте.
- **Примечания.** `MANUAL_TEST_FX_WINDOWS.md` §4.

#### FXW-10 — P0-2: старые настройки без X/Y и мусор

- **Цель.** Нет геометрии/мусор → центр и clamp, не вылет за экран.
- **Предусловия.** Закрытое приложение; правка settings.
- **Шаги.** 1) Удалить `ui.fxWindowX`, `ui.fxWindowY`, `ui.markupWindowX`, `ui.markupWindowY` (Width/Height оставить или удалить). 2) Запуск → открыть окна. 3) Вписать `X=999999` → запуск.
- **Ожидаем.** Окна по центру с сохранённым/дефолтным размером; мусор → центр/clamp; после теста можно вернуть бэкап settings.
- **Примечания.** `MANUAL_TEST_FX_WINDOWS.md` §4.

#### FXW-11 — P0-3: persist `Scenes follow regions` — ручное включение не меняет микс

- **Цель.** Тумблер сохраняется; включение не «прыгает» микс.
- **Предусловия.** На копии есть регионы A (0–10 с) и B (20–30 с); региону A сохранена сцена (`Store current mix as scene`, статус `Stored mix scene on region "<label>".`, бейдж `scene`); микс отличается от сцены.
- **Шаги.** 1) В `Markup` включить тумблер `Scenes follow regions` при плейхеде в A. 2) Проверить микс и settings (`ui.scenesFollowRegions=1`).
- **Ожидаем.** Ручное включение снимает Base и **не меняет** текущий микс немедленно; настройка `ui.scenesFollowRegions=1`.
- **Примечания.** `MANUAL_TEST_FX_WINDOWS.md` §5.

#### FXW-12 — P0-3: reopen с ON — применяется сцена активного региона (`persist=false`)

- **Цель.** При открытии с ON микс соответствует сцене активного региона, проект не переписан.
- **Предусловия.** Настройка ON; копия с регионами A/B и сценой A; плейхед/старт в A.
- **Шаги.** 1) Закрыть/открыть приложение, открыть копию. 2) Сравнить `shasum` `studio/session.tracktionedit` и `mix/regions/<id>.json` до/после. 3) Seek в разрыв (15 с) — активного региона нет (`Base`); войти в A / кликнуть строку A. 4) Выключить тумблер, перезапустить.
- **Ожидаем.** Применена сцена A (микс соответствует; статус `Scene: …`); `session.tracktionedit` и аудит `mix/regions/<id>.json` **не изменены**; в разрыве — Base, при входе в регион сцена применяется на следующем `tick()`; после OFF+рестарт — тумблер OFF, поведение как раньше.
- **Примечания.** `MANUAL_TEST_FX_WINDOWS.md` §5.

#### FXW-13 — P0-3: без ключа → OFF; ошибка восстановления; busy-дефер

- **Цель.** Дефолт OFF; невалидная сцена не спамит; рендер не конфликтует.
- **Предусловия.** Копия; правка settings/сцены.
- **Шаги.** 1) Удалить ключ `ui.scenesFollowRegions` → открыть сессию. 2) Подменить сцену на невалидную (или удалить обязательный плагин) при ON → открыть. 3) Запустить офлайн-рендер и в это время переключить регион.
- **Ожидаем.** 1) OFF (default), микс не меняется. 2) Одно уведомление об ошибке, режим/настройка выключаются (чекбокс OFF), повторных попыток на каждом тике нет. 3) Применение сцены откладывается до безопасного тика, затем применяется (покрыто тестом `region scenes: a new edit while enabled restores the active scene and defers while busy`).
- **Примечания.** `MANUAL_TEST_FX_WINDOWS.md` §5; п. 2/3 покрыты автотестами.

### 3.3. P1 — точные сцены v3, bypass, clipEdits, verify (P1-*)

**Источник:** [`MANUAL_TEST_P1.md`](MANUAL_TEST_P1.md) §§1–6. Нужна копия концерта с Doob- и new-bands-регионами
(или 2 региона со сценами), 2–3 плагина, 2–3 клипа на одном треке, CLI `--verify`.

#### P1-01 — P1-3: Doob-сцена применяется точно

- **Цель.** Точная сцена v3 ставит ровно свои цепи.
- **Предусловия.** Копия концерта; сцены (или создать `Store current mix as scene`: новая сцена — `version: 3`, `pluginsExact: true`, `enabled: false` где выключено).
- **Шаги.** 1) Применить сцену Doob-региона (вручную `Apply scene` или `Scenes follow regions`).
- **Ожидаем.** На `mic` — Doob mic-FX, на дрэм-треках — Doob-цепочки, aux-шина — Doob-цепочка.
- **Примечания.** `MANUAL_TEST_P1.md` §1.

#### P1-02 — P1-3: переключение Doob ↔ new-bands точно и идемпотентно

- **Цель.** Ничего лишнего не остаётся, повтор не плодит плагины.
- **Предусловия.** Сцена new-bands-региона.
- **Шаги.** 1) Переключиться на new-bands-сцену. 2) Вернуться на Doob. 3) Применить ту же сцену повторно.
- **Ожидаем.** Цепочки заменены точно (mic FX Doob удалены, если их нет в new-bands; new-bands дрэмы/aux встали); обратно — точно; повторное применение не плодит плагины и не меняет микс.
- **Примечания.** `MANUAL_TEST_P1.md` §1.

#### P1-03 — P1-3: лишние удаляются, недостающие вставляются (undo)

- **Цель.** Exact-сцена — полная замена состава цепи.
- **Предусловия.** Сессия со сценой.
- **Шаги.** 1) Вручную добавить лишний плагин на трек/клип, применить точную сцену; `Cmd+Z`. 2) Вручную удалить плагин из сцены, применить сцену.
- **Ожидаем.** Лишний удалён (undo возвращает); недостающий вернулся с `state`/`params`/`enabled`.
- **Примечания.** `MANUAL_TEST_P1.md` §1.

#### P1-04 — P1-3: `persist=false` не пишет проект

- **Цель.** Транзиентное применение (экспорт/переключение) не меняет Edit на диске.
- **Предусловия.** Копия; рендер/переключение региона.
- **Шаги.** 1) Снять `shasum`/mtime `studio/session.tracktionedit`. 2) `--export-regions` или live-переключение региона. 3) Снять снимок снова; затем `Save` в GUI.
- **Ожидаем.** `persist=false` — файл не изменён; после явного `Save` — меняется.
- **Примечания.** `MANUAL_TEST_P1.md` §1.

#### P1-05 — P1-3: rollback сцены; монитор-лимитер/метр не тронуты

- **Цель.** Откат возвращает цепь; системные вставки мастера неуязвимы.
- **Предусловия.** Сцена с плагинами; рендер/guard-путь.
- **Шаги.** 1) Сцена добавила плагин, затем откат к Base (рендер/guard). 2) Проверить `rrsMonitorLimiter`/`LevelMeterPlugin` в мастер-цепи до/после.
- **Ожидаем.** Добавленный плагин удалён, удалённые возвращены; монитор-лимитер/метр остаются после любого переключения.
- **Примечания.** `MANUAL_TEST_P1.md` §1.

#### P1-06 — P1-3: ёмкость клипа (5+ клип-плагинов в сцене)

- **Цель.** Лимит 5 соблюдается при применении сцены.
- **Предусловия.** Сцена с 5+ клип-плагинами (вручную/рецептом).
- **Шаги.** 1) Применить сцену на клип; осмотреть лишние плагины сверх 5.
- **Ожидаем.** Лишние сверх 5 отклоняются/предупреждаются после удаления лишних (сначала освобождается ёмкость, потом вставка).
- **Примечания.** `MANUAL_TEST_P1.md` §1.

#### P1-07 — P1-3: старые v1/v2 сцены — разреженно и без перезаписи

- **Цель.** Обратная совместимость.
- **Предусловия.** Сессия со старой v1/v2 сценой.
- **Шаги.** 1) Применить v1/v2 сцену (лишние плагины вручную добавлены). 2) Посмотреть файл сцены до/после.
- **Ожидаем.** Разреженное применение (лишние не удаляются); файл сцены не переписывается при применении/рендере.
- **Примечания.** `MANUAL_TEST_P1.md` §1.

#### P1-08 — P1-3: параметры built-in при переключении сцен

- **Цель.** Слайдеры FX показывают актуальные значения.
- **Предусловия.** FX на built-in трека; два региона/сцены.
- **Шаги.** 1) Открыть FX на built-in — слайдеры сразу реальные. 2) Переключить регион/сцену (в т.ч. `persist=false`/`--export-regions`). 3) Undo/redo; drag строки во время фонового poll.
- **Ожидаем.** Значения обновляются автоматически; undo/redo — одним шагом; фоновый poll не перезаписывает строку во время drag.
- **Примечания.** `MANUAL_TEST_P1.md` §1 (FX-фикс `833cf2f`).

#### P1-09 — P1-4: bypass per-plugin (данные микса)

- **Цель.** `Bypass`/`Enable` — часть микса.
- **Предусловия.** FX трека с плагином.
- **Шаги.** 1) Выбрать плагин → кнопка `Bypass` (RU `Обход`). 2) `Cmd+Z`; повторить; Save/reopen. 3) Проиграть с выключенным плагином, затем `Enable` (RU `Включить`).
- **Ожидаем.** Строка приглушена, бейдж `BYP` (`ОБХ`), статус `Bypass toggled: <name>`; кнопка становится `Enable`; один undo-шаг; состояние сохраняется в проекте/сцене и переживает reopen; выключенный не звучит, `Enable` возвращает.
- **Примечания.** `MANUAL_TEST_P1.md` §2.

#### P1-10 — P1-4: сцена с `enabled: false`

- **Цель.** Exact-сцена управляет и `enabled`; разреженная не трогает.
- **Предусловия.** Сцена v3, сохранённая с выключенным плагином (`"enabled": false`).
- **Шаги.** 1) Применить точную сцену (включить плагин до этого). 2) Применить v1/v2 сцену с тем же плагином.
- **Ожидаем.** Exact ставит `enabled` (и `true`, и `false`); v1/v2 поле `enabled` не трогает.
- **Примечания.** `MANUAL_TEST_P1.md` §2.

#### P1-11 — P1-4: monitoring bypass — чип `B` и глобальный `FX BYP`

- **Цель.** Временный monitoring bypass не путается с `enabled` и не трогает защиту.
- **Предусловия.** Сессия с плагинами на треках/клипах/мастере.
- **Шаги.** 1) На стрипе трека — чип `B`: клик; повторный клик. 2) Глобальный чип `FX BYP` (`ОБХОД FX`) в шапке микшера. 3) Проверить `rrsMonitorLimiter`/`LevelMeterPlugin` при `allFx`.
- **Ожидаем.** Чип `B` выключает эффекты трека (включая клип-плагины) для прослушивания, активен accent, повтор возвращает прежние `enabled`; `FX BYP` выключает все треки+инструменты+клипы+мастер, баннер `MONITOR BYPASS - not in render` (`ОБХОД МОНИТОРИНГА - не в рендере`), повтор возвращает; монитор-лимитер и метр **не выключаются**.
- **Примечания.** `MANUAL_TEST_P1.md` §2.

#### P1-12 — P1-4: monitoring bypass не undo и не пишет проект

- **Цель.** Временный режим не утекает в данные.
- **Предусловия.** Играющая сессия; active bypass.
- **Шаги.** 1) Включить bypass — проверить отсутствие undo-шага/изменений. 2) `Save` во время bypass; экспорт; закрытие сессии; reopen. 3) Playback с active bypass (autosave).
- **Ожидаем.** Bypass не создаёт undo и не пишет проект; `Save`/экспорт/закрытие **снимают** bypass; офлайн-рендер идёт по `enabled` из Edit; во время playback с bypass autosave пропускается; после reopen временного bypass нет, per-plugin `enabled` сохранён.
- **Примечания.** `MANUAL_TEST_P1.md` §2.

#### P1-13 — P1-1: clipEdits (pan/gain/offset/pitch) и `clipEdits[]` в рецепте

- **Цель.** Правки клипа — данные микса (GUI-контролов нет — через API/`--apply-mix`).
- **Предусловия.** Аудиоклип; рецепт с `clipEdits[]` (или Session API).
- **Шаги.** 1) Применить `clipEdits[]` (pan/gain/offset/pitch) через `--apply-mix`. 2) Save/reopen; undo. 3) Сцена/рецепт v3: `clipEdits[]` с `trackIndex`, `clipId` и только отличающимися полями; idempotent; `persist=false`. 4) Отсутствующий клип: required/optional.
- **Ожидаем.** Значения применяются, переживают Save/reopen, undo возвращает (одна транзакция на значение; равное значение — no-op); отсутствующий клип: required → ошибка до мутаций, optional → warning + skip.
- **Примечания.** `MANUAL_TEST_P1.md` §3.

#### P1-14 — P1-1: split/duplicate клипа с клип-плагинами

- **Цель.** Клип-плагины следуют за клипом, id корректны.
- **Предусловия.** Клип с клип-плагинами; `S` (split) / `D` (duplicate).
- **Шаги.** 1) Просплитовать клип (кнопка `Split`/`S`). 2) Задублировать (`D`). 3) Применить сцену по старому `clipId`.
- **Ожидаем.** Split: плагины перенесены, оригинал сохраняет `clipId`, копия получает **новый** `clipId`; duplicate: список плагинов скопирован, у копии новый `clipId`; оба клипа звучат с плагинами.
- **Примечания.** `MANUAL_TEST_P1.md` §3.

#### P1-15 — P1-1: `--verify` multi-clip / return / relativeSources

- **Цель.** Verify принимает split/dup, return и relative sources.
- **Предусловия.** Копия со split/dup клипами и return-треком шины; CLI.
- **Шаги.** 1) `raw-radio-studio --open-project <copy> --verify`. 2) Удалить канал/файл → verify снова. 3) Edit из recording-root (relative sources) → verify.
- **Ожидаем.** 1) `"ok": true`; есть `checks.everyChannelHasClips`, `checks.nonReturnTracks`, `checks.returnTracks`, `checks.totalClips`; `checks.oneClipPerTrack` == `everyChannelHasClips`. 2) return-трек не считается каналом; удаление канала/файла → fail. 3) `clips.relativeSources`/`checks.noRelativeSources` заполнены, но в `ok` не входят; `ok: true`.
- **Примечания.** `MANUAL_TEST_P1.md` §4.

#### P1-16 — P1-1: `WavExport` в непустую папку (перезапись целиком)

- **Цель.** Существующий WAV заменяется одним валидным RIFF; сбой не портит старый.
- **Предусловия.** Сессия-копия; существующий WAV выбран назначением рендера.
- **Шаги.** 1) Экспорт поверх существующего файла. 2) Открыть результат (ffprobe/плеер). 3) Прервать рендер (Cancel/ошибка) — проверить старый файл и temp.
- **Ожидаем.** Один валидный RIFF (без второго заголовка), размер/длительность корректны; при сбое прежний файл цел, temp не остался.
- **Примечания.** `MANUAL_TEST_P1.md` §4.

#### P1-17 — P1-1: headless reopen с external-плагинами (missing восстановлены)

- **Цель.** Скан при headless-открытии восстанавливает missing-плагины без повторного скана.
- **Предусловия.** Копия с external-плагинами; CLI `--open-project`.
- **Шаги.** 1) Открыть headless проект с external-плагинами. 2) Проверить, что плагины не остались missing/bypass. 3) Повторный запуск — скан не повторяется (`hasCompletedScan`; заполненный known-list ≠ завершённый скан).
- **Ожидаем.** Missing восстановлены; повторный скан не запускается.
- **Примечания.** `MANUAL_TEST_P1.md` §4.

#### P1-18 — P1-1: сироты сцен

- **Цель.** Удаление региона чистит его сцену и аудит-файл.
- **Предусловия.** Регион со сценой (`studio/mix/regions/<id>.json`).
- **Шаги.** 1) Удалить регион в `Markup` (или CLI при возможности). 2) Проверить `studio/mix/regions/`. 3) `Cmd+Z`.
- **Ожидаем.** Сцена/аудит-файл удалены; undo возвращает.
- **Примечания.** `MANUAL_TEST_P1.md` §4.

#### P1-19 — P1-5: перенос настроек/цепей (Session API)

- **Цель.** API-перенос настроек и цепей — одна транзакция, отчёты не молчат.
- **Предусловия.** Сессия с группами однотипных сцен; программный вызов/автотест (UI-команд нет — P3-3 их добавил, см. C4-14…C4-20).
- **Шаги.** 1) `applyPluginSettingsToScenes` / `applyChainToScenes` (однотипные сцены группы). 2) `applyPluginSettingsToTrack` / `applyChainToTrack` (живой трек). 3) `setMixScenes(map<int,String>)`.
- **Ожидаем.** Одна undo-транзакция; после переключения сцены настройки на месте; `skipped`/`incompatible` в отчёте; совпавшие инстансы переиспользуются; при несовместимости — откат без сохранения и предупреждение; batch-запись сцен + аудит-файлы.
- **Примечания.** `MANUAL_TEST_P1.md` §5.

#### P1-20 — P1-6: регресс P0.5 (язык) и ключи P1 в RU

- **Цель.** Язык и новые ключи P1 корректны.
- **Предусловия.** RU/EN; `tools/check_ui_ascii.py`.
- **Шаги.** 1) Переключение `Системный/English/Русский` + prompt. 2) RU: `Fx_BypassButton`, `Fx_EnableButton`, `Fx_BypassedBadge`, `Mixer_FxBypassChip`, `Mixer_MonitorBypassBanner` и др. 3) `python3 tools/check_ui_ascii.py src --i18n`.
- **Ожидаем.** Язык работает; ключи переведены и не обрезаются в бюджетах (чипы 68 px, кнопки 168 px, статус 22 px); `ui-ascii: OK` / `ui-i18n: OK`.
- **Примечания.** `MANUAL_TEST_P1.md` §6.

### 3.4. P3 — шины/посылы/return, мастер, `mix.json`, перенос, бейджи сцен (C4-*)

**Источник:** [`MANUAL_TEST_C4.md`](MANUAL_TEST_C4.md) §§1–3a (пакет P3, файл `MANUAL_TEST_C4*`).
**Подготовка:** копия сессии с шиной `Reverb` (return), мастер-цепью (built-in + external), ≥2 аудио-треками,
клипом с 1+ плагином, двумя регионами одной группы (`Song A - Intro`, `Song A - Verse`) со сценами и одним
регионом другой группы.

#### C4-01 — P3-1: send-строка на стрипе трека

- **Цель.** Посыл виден и управляется чипом.
- **Предусловия.** Шина `Reverb` (или создать: панель `Buses` → `New bus`).
- **Шаги.** 1) Осмотреть стрип трека: чип (вкл/выкл), полоса уровня, значение дБ. 2) Навести — тултип. 3) Выключить/включить чипом.
- **Ожидаем.** Чип, полоса, дБ; тултип `Send from <трек> to <шина>`; выключение: send выключен, повторное возвращает уровень; disabled-send остаётся `enabled:false`.
- **Примечания.** `MANUAL_TEST_C4.md` §1.

#### C4-02 — P3-1: drag уровня посыла — один undo, диапазон

- **Цель.** Уровень посыла меняется одним жестом.
- **Предусловия.** Включённый send.
- **Шаги.** 1) Тянуть уровень; отпустить; `Cmd+Z`. 2) Проверить крайние значения (`-inf`, +12 дБ). 3) Двойной клик (если применимо).
- **Ожидаем.** Значение меняется; **один undo-шаг** на отпускание; `-inf` = выкл, верх +12 дБ, чтение `-inf`/дБ (1 знак).
- **Примечания.** `MANUAL_TEST_C4.md` §1; поведение double-click — по факту (follow-up).

#### C4-03 — P3-1: return-стрип — чип `L` (Listen) и `FX` шины

- **Цель.** Return управляет прослушиванием и цепью шины.
- **Предусловия.** Шина с return-стрипом.
- **Шаги.** 1) Осмотреть return-стрип. 2) Нажать `FX`.
- **Ожидаем.** Чип `L` (`Listen`) и `FX`; `FX` открывает окно FX на return-треке (цепь шины).
- **Примечания.** `MANUAL_TEST_C4.md` §1.

#### C4-04 — P3-1: панель `Buses` — создать/удалить шину

- **Цель.** CRUD шин с undo и счётчиком.
- **Предусловия.** Панель `Buses`.
- **Шаги.** 1) `New bus`. 2) Осмотреть имя/счётчик. 3) `Remove bus` выбранной; `Cmd+Z`. 4) Удалить все шины.
- **Ожидаем.** `New bus` — одна undo-транзакция; имя по умолчанию `Bus N`, счётчик `Buses: N`; `Remove bus` удаляет (undo возвращает вместе с посылами/цепью); пустой список — `No buses yet. Press New bus to add one.`.
- **Примечания.** `MANUAL_TEST_C4.md` §1.

#### C4-05 — P3-1: Listen шины — только return слышен

- **Цель.** Временное прослушивание шины без изменения микса.
- **Предусловия.** Шина `Reverb` с сигналом.
- **Шаги.** 1) Нажать `Listen` на шине. 2) Повторно нажать / `Stop`.
- **Ожидаем.** Статус `Listening to bus: <name>` / баннер; слышен только return (в main output), остальные треки — в NONE, их цепи/aux-sends продолжают питать return; mute-флаги не меняются, undo не создаётся; выкл → `Bus listen off`, исходные outputs вернулись.
- **Примечания.** `MANUAL_TEST_C4.md` §1.

#### C4-06 — P3-1: Listen снимается при Save/Open/autosave/экспорте

- **Цель.** Прослушивание не утекает в проект/рендер.
- **Предусловия.** Listen активен.
- **Шаги.** 1) `Save`/`Save As`; закрытие; `New`/`Open`; автосохранение (проверить tmp); экспорт/рендер. 2) Перезапуск + открытие.
- **Ожидаем.** Listen снимается при каждом из действий; экспорт как будто listen выключен; после reopen listen не активен, outputs по проекту, микс не изменён.
- **Примечания.** `MANUAL_TEST_C4.md` §1.

#### C4-07 — P3-2: мастер-цепь — окно `FX - Master`, порядок, два списка

- **Цель.** Мастер-цепь редактируется как цепь.
- **Предусловия.** Кнопка `Master FX` на микшере / чип `Master` в FX.
- **Шаги.** 1) Открыть мастер. 2) Вставить built-in и external; Up/Down; попытка переставить built-in относительно external. 3) Удалить (undo); редактор/`Open in window`/`Embed`; `Bypass`/`Enable`; reopen.
- **Ожидаем.** Заголовок `FX - Master`, подпись `Effects on the master bus apply to the whole mix.`, пустая цепь — `No effects on the master bus.`; Up/Down — один undo; попытка смешать списки — статус `Built-in and external plugins keep separate chains in the master list.`; один слот редактора; `BYP` persist.
- **Примечания.** `MANUAL_TEST_C4.md` §2.

#### C4-08 — P3-2: лимит 16 мастер-цепи; системные вставки не трогаются

- **Цель.** Потолок цепочки мастера и защита системных плагинов.
- **Предусловия.** Мастер-цепь пуста/заполняется.
- **Шаги.** 1) Заполнить до 16 пользовательских плагинов; попробовать 17-й. 2) Осмотреть список: монитор-лимитер, level meter, live loudness meter. 3) Попробовать удалить/переставить/bypass их; запустить офлайн-рендер.
- **Ожидаем.** 17-й отклонён с понятной ошибкой; системные вставки не показываются в списке, не удаляются, не переставляются, не выключаются bypass; `FR-LIM-5`: монитор-лимитер в офлайн-рендер не попадает.
- **Примечания.** `MANUAL_TEST_C4.md` §2; строки `Engine_*`/`Master_*` — см. I18N.

#### C4-09 — P3-2: live-метры мастера — LUFS-I/S/TP/LRA/GR

- **Цель.** Живые значения без «вранья».
- **Предусловия.** Играющая сессия.
- **Шаги.** 1) Наблюдать строки на мастер-стрипе. 2) `Reset meter`. 3) Остановить/тишина.
- **Ожидаем.** Видны `LUFS-I`, `LUFS-S`, `TP`, `LRA`, `GR`; при воспроизведении живые (не `--.-`); `Reset meter` сбрасывает integrated (S/TP/LRA/GR продолжают обновляться); при остановке/тишине — `-inf`/недоступные значения.
- **Примечания.** `MANUAL_TEST_C4.md` §2; `Master_Meter*`-ключи.

#### C4-10 — P3-2: метр и рендер — метр не попадает в отчёт/рецепт

- **Цель.** Loudness meter — только мониторинг.
- **Предусловия.** Сессия; офлайн-рендер session/region/stems.
- **Шаги.** 1) Экспортировать. 2) Проверить отчёт/рецепт/сцену. 3) Открыть сессию и нажать `Cmd+Z` после правки плагина.
- **Ожидаем.** Рендер не содержит loudness meter; его значения не в отчёте/рецепте; при открытии метр вставлен без undo-шага; `Cmd+Z` не удаляет/не дублирует его.
- **Примечания.** `MANUAL_TEST_C4.md` §2.

#### C4-11 — P3-3: `mix.json` Save

- **Цель.** Сохранение микса файлом v3.
- **Предусловия.** Сессия с плагинами/сценами/`clipEdits`.
- **Шаги.** 1) `Mix file` → `Save mix.json...` → путь без `.json`. 2) Осмотреть файл.
- **Ожидаем.** Файл с расширением `.json`; статус `Mix saved: <путь>`; строгий `MixRecipe` **v3**: `version: 3`, `pluginsExact: true`, полная цепь built-in+external, `enabled:false` где выключено, `clipEdits`, `scenes[]` текущего Edit.
- **Примечания.** `MANUAL_TEST_C4.md` §3.

#### C4-12 — P3-3: `mix.json` Load (happy path) и ошибки без мутаций

- **Цель.** Загрузка файла применяет микс; ошибки ничего не меняют.
- **Предусловия.** Копия с другим миксом; валидный `mix.json` и битые файлы.
- **Шаги.** 1) `Load mix.json...` → подтверждение `Load mix.json?` → `Apply`. 2) Сравнить треки/шины/посылы/плагины/сцены. 3) Битый JSON / неверная версия / неизвестный ключ / missing required плагин.
- **Ожидаем.** Статус `Mix loaded: {tracks} tracks, {buses} buses, {sends} sends, {plugins} plugins`; сцены применены батчем (одна undo); ошибки: `Mix file error: <файл>: <ошибка>` / `Mix apply error: ...`, проект не изменился, undo/redo не появились.
- **Примечания.** `MANUAL_TEST_C4.md` §3; см. также MIX-08/MIX-09.

#### C4-13 — P3-3: скан/повторный parse, таймаут, сессия не открыта

- **Цель.** Missing external подтягиваются после скана.
- **Предусловия.** `mix.json` с external-плагином; опционально имитация таймаута.
- **Шаги.** 1) Load с missing external. 2) Таймаут скана. 3) Save/Load без открытой сессии.
- **Ожидаем.** После скана файл перечитывается, плагины найдены; таймаут → `warning: the plugin scan did not finish; plugin lookups may miss`; без сессии → `Open a session first.`.
- **Примечания.** `MANUAL_TEST_C4.md` §3.

#### C4-14 — P3-3 UI: вторая строка FX (`Copy settings`/`Copy chain`/`To track...`)

- **Цель.** Кнопки переноса настроек/цепей на месте.
- **Предусловия.** FX открыт (Track/Clip/Master/Bus-return).
- **Шаги.** 1) Осмотреть нижнюю зону и вторую строку. 2) Проверить disabled-состояния (busy, нет источника, пустой клипборд).
- **Ожидаем.** Нижняя зона 124 px; строка 28 px: `Copy settings`, `Paste settings`, `Copy chain`, `Paste chain`, `To track...` (RU `Скопировать настройки` / `Вставить настройки` / `Скопировать цепь` / `Вставить цепь` / `В трек...`); шевронов у Paste нет; disabled при `busy` и без источника.
- **Примечания.** `MANUAL_TEST_C4.md` §3a.1.

#### C4-15 — P3-3 UI: Copy/Paste settings (Track/Clip/Master)

- **Цель.** Перенос настроек одного плагина на однотипный.
- **Предусловия.** Два плагина одного типа (built-in — тот же `typeId`; external — тот же `vendor`+`name`); разные scope.
- **Шаги.** 1) `Copy settings` → статус. 2) `Paste settings` в однотипный. 3) Вставить в плагин другого типа. 4) Пустой клипборд → тултип/клик. 5) Clip/Master scope — проверить, что target не утекает в трек.
- **Ожидаем.** `Copied plugin settings: <name>`; параметры/state/`enabled` применены, одна undo, одно сохранение, `optional` цели не меняется; ошибка `Could not paste: <error>` (`Fx_PasteFailed`) без мутаций; пустой клипборд → `Nothing copied yet.` (`Fx_NoClipboard`), Paste disabled.
- **Примечания.** `MANUAL_TEST_C4.md` §3a.1 (B1-регресс: Clip/Master не уходят в трек).

#### C4-16 — P3-3 UI: Copy/Paste chain (Track/Clip/Master/Bus-return)

- **Цель.** Цепь заменяется точной цепью источника.
- **Предусловия.** Разные scope с плагинами; clip (лимит 5), master (лимит 16), return-шина.
- **Шаги.** 1) `Copy chain` на треке/клипе/мастере/return. 2) `Paste chain` в другой scope (трек→трек, трек→клип, трек→мастер, трек→return). 3) Проверить лимиты и системные вставки мастера.
- **Ожидаем.** Статус `Copied chain: <scope>` (`TRK n <name>` / `Clip "<имя>"` / `Master` / `Bus <name>`); цепь цели **заменена** (лишние удалены, недостающие вставлены, совпадающие обновлены), одна undo; >5 в Clip → отказ `Fx_PasteFailed` без частичных мутаций; >16 в Master → отказ; системные вставки мастера не удаляются/не заменяются; `clipId` клипа не теряется.
- **Примечания.** `MANUAL_TEST_C4.md` §3a.1.

#### C4-17 — P3-3 UI: предупреждения copy/paste, клипборд, отсутствие undo у copy

- **Цель.** Частичные применения не молчат; клипборд живёт в процессе.
- **Предусловия.** Paste с missing/несовместимостью/capacity; затем `New`/`Open`/close.
- **Шаги.** 1) Частично применимый paste. 2) Copy при проблемах снапшота (oversized state). 3) Закрыть/открыть окно FX; затем `New`/`Open`/закрыть сессию.
- **Ожидаем.** Статус ` <base> · skipped/incompatible: {n}`, полный список в tooltip строки статуса, `onNotice` не как ошибка; copy-предупреждения — суффикс + tooltip, без `onNotice`; после reopening окна клипборд жив; после `New`/`Open`/`closeSession`/выхода очищен; copy не помечает проект dirty и не создаёт undo.
- **Примечания.** `MANUAL_TEST_C4.md` §3a.1.

#### C4-18 — P3-3 UI: `To track...` и пикер `TrackPickDialog`

- **Цель.** Перенос на выбранный трек.
- **Предусловия.** Сессия с ≥2 аудио-треками (и, если есть, MIDI-треком); выбран плагин/цепь.
- **Шаги.** 1) Меню `To track...`: `Apply settings to track` / `Apply chain to track` + `Paste settings to track` / `Paste chain to track`. 2) Пикер: список, текущий трек-источник, `OK`, `Esc`, `Enter`. 3) Сессия без аудио-треков.
- **Ожидаем.** Пикер модальный (`TrackPickDialog`), заголовок = текст пункта, только аудио-треки, источник disabled (source=Track), `OK` disabled без выбора, `Esc` закрывает без изменений, `Enter` = OK; apply/paste — одна undo, статус `Pasted …: <label>`; нет треков → `Fx_PasteFailed` с `No target track.` (`Transfer_NoTargetTrack`), пикер не открывается.
- **Примечания.** `MANUAL_TEST_C4.md` §3a.2.

#### C4-19 — P3-3 UI: меню региона `Apply ... to same group` / `selected regions` и диалог `Apply to regions`

- **Цель.** Массовое применение настроек/цепи к сценам других регионов.
- **Предусловия.** Два региона одной группы со сценами + регион другой группы; сессия без busy.
- **Шаги.** 1) Меню региона: `Apply plugin settings to same group...`, `Apply chain to selected regions...`. 2) Регион без group key → клик. 3) Диалог `Apply to regions`: ComboBox источника (текущий микс со scope-подписью), цели (только со сценой, исходный исключён; same group — только той же группы), `All`/`None`, пусто, `Esc`/`Cancel`, `Enter`/`Apply`.
- **Ожидаем.** Пункты активны только при открытой сессии без busy; без group key → статус `Marker_NoGroupKey`, диалог не открывается; пустой микс → Apply disabled; пустые цели → `No target regions with a scene.` (`Marker_ApplyDialogEmpty`); `Esc`/`Cancel` без изменений.
- **Примечания.** `MANUAL_TEST_C4.md` §3a.3.

#### C4-20 — P3-3 UI: применение к сценам — статусы, undo, ошибки

- **Цель.** Батч-применение атомарно и с отчётом.
- **Предусловия.** Диалог `Apply to regions` заполнен.
- **Шаги.** 1) `Apply`. 2) Проверить сцены целевых регионов, undo, статус Markup. 3) Проверить при warnings skipped/incompatible. 4) Проверить с `Scenes follow regions` ON. 5) При возможности — ошибка snapshot/parse.
- **Ожидаем.** Статус `Applied plugin settings to {n} scene(s)` / `Applied chain to {n} scene(s)` + ` · skipped/incompatible: {n}`; одна undo на батч; при ошибке без мутаций; `onNotice(msg,false)` для warnings; автосейв не перетирает применённое; ошибка → `Apply failed: <error>` (`Marker_ApplyFailed`) + `onNotice(true)`.
- **Примечания.** `MANUAL_TEST_C4.md` §3a.3.

#### C4-21 — P3-4: бейджи сцены в FX и в header

- **Цель.** Пользователь видит, из какой сцены плагин.
- **Предусловия.** `Scenes follow regions` ON, активный регион со сценой; второй регион со сценой.
- **Шаги.** 1) Открыть FX на треке активного региона. 2) Осмотреть бейджи у плагинов (сцены/живой цепи/отсутствующие везде) и в header правой зоны. 3) Выключить `Scenes follow regions`.
- **Ожидаем.** Бейджи `this scene`/`эта сцена` (`accentMuted`/`accent`), `other scene`/`другая сцена`, `missing in scene`/`нет в сцене`; стоят **левее `BYP`** и бейджа типа; label обрезается; tooltip = label; в header — тот же бейдж; OFF или нет сцены → бейджей нет.
- **Примечания.** `MANUAL_TEST_C4.md` §3a.4.

#### C4-22 — P3-4: dirty-правка, чип `scene` и бейдж `scenes restored`

- **Цель.** Индикация сцены и восстановления после рестарта.
- **Предусловия.** Активная сцена; перезапуск при `ui.scenesFollowRegions=1`.
- **Шаги.** 1) Изменить параметр/добавить плагин при активной сцене (не сохранять) — бейджи. 2) Переключить/сохранить сцену — обновление. 3) Открыть FX/Markup после рестарта с ON. 4) Неудачное восстановление.
- **Ожидаем.** После правки у плагинов сцены появляется `this scene`; после точного переключения/сохранения обновляется; в FX-заголовке чип `scene` (не кликабелен, тултип `Marker_SwitchScenesTooltip`) + бейдж `scenes restored` / `сцены восстановлены` (`Marker_ScenesRestoredBadge`); при OFF — ни чипа, ни бейджа; в Markup — полоса у активного региона, бейдж `scene`, restored-бейдж в заголовке; при неудаче — тумблер OFF + notice, restored-бейджа нет.
- **Примечания.** `MANUAL_TEST_C4.md` §3a.4.

#### C4-23 — P3-3/3-4: пустая цепь как очистка НЕ работает (M-A, follow-up)

- **Цель.** Зафиксировать известное ограничение, не считать дефектом.
- **Предусловия.** Цепь цели назначена пустой источником.
- **Шаги.** 1) `Copy chain` на пустой цепи. 2) Открыть `Apply to regions` (chain) с пустыми scope.
- **Ожидаем.** Ошибка `Could not copy: The source chain is empty.` (или аналог); пустые scope не перечисляются; очистить цепь цели нельзя — обход: `Remove`/`Load mix.json`/сцена с пустой цепью.
- **Примечания.** Follow-up M-A, `EPIC9_GAPS.md` §5.4v.

#### C4-24 — P3: регресс merged-сцен и P0/P0.5/P1/FX

- **Цель.** Пакеты не сломали друг друга.
- **Предусловия.** Копия live-merged концерта (30 сцен v3 exact, NB sends disabled); `rap-p0` для P0.
- **Шаги.** 1) Переключение регионов/сцен (Doob ↔ ВОЛЕРУМ/BLOOD): лишние плагины удаляются, недостающие вставляются, NB не включает Reverb-sends (T2/T3/T4/T6/T7 disabled). 2) `--verify` на копии. 3) FX-слайдеры built-in при открытии/правке/undo/смене сцены; master-источник. 4) P0/P0.5/P1: окна, язык, bypass, `Scenes follow regions`, `clipEdits`, verify multi-clip/return/relativeSources. 5) Ограничения: лимит клипа 5, `Bus N` не переименовывает существующие шины.
- **Ожидаем.** Всё по контракту, `--verify` `ok: true`; `python3 tools/check_ui_ascii.py src --i18n` OK.
- **Примечания.** `MANUAL_TEST_C4.md` §4.

### 3.5. C1 — сцена региона хранит state внешнего VST (C1-*)

**Источник:** [`MANUAL_TEST_C1_C2.md`](MANUAL_TEST_C1_C2.md) §§2–3 (пакет «внешние плагины в сценах»).
**Подготовка:** копия концерта (`cp -Rc ~/concerts/concert-2026-12-12 "$W/..."` — APFS-клон) либо малая
копия `rap-061226-nik-7` + регионы (`--add-region 10:20 --add-region 30:40`). Боевой каталог не трогать.

#### C1-01 — Открытие копии концерта: дорожки каналов, return `Reverb`, Markup

- **Цель.** Копия открывается с ожидаемой структурой.
- **Предусловия.** APFS-клон концерта в `$W`; GUI закрыт для CLI-шагов.
- **Шаги.** 1) Тулбар `Concert` → `Open concert session...` → выбрать копию.
- **Ожидаем.** Сессия открыта (дорожки каналов + возврат `Reverb`), в `Markup` — регионы, сцены на месте.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §2.1.

#### C1-02 — Сцена v2 хранит base64-state внешнего VST (`Reverb` → Dragonfly)

- **Цель.** В сцене сохраняется state VST, а не только параметры.
- **Предусловия.** Трек возврата `Reverb`, плагин Dragonfly Hall Reverb в цепи.
- **Шаги.** 1) `FX` → `Chain` → выбрать Dragonfly → `Edit`; изменить заметный параметр. 2) `Markup` у региона `Группа 1 - песня 1` → `Store current mix as scene`. 3) Проверить JSON-аудит `studio/mix/regions/<markerId>.json`.
- **Ожидаем.** Сцена стала v2 (`"version": 2`) и несёт base64 `state` Dragonfly; аудит-копия обновлена.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §2.2.

#### C1-03 — `Apply scene` возвращает state VST; Save/reopen; undo/redo

- **Цель.** Применение сцены восстанавливает state.
- **Предусловия.** Сцена v2 со state; изменённый параметр.
- **Шаги.** 1) Изменить параметр Dragonfly на другое значение. 2) `Markup` → меню строки → `Apply scene`. 3) `Save session`, закрыть, открыть. 4) `Cmd+Z` / `Cmd+Shift+Z` после применения, когда оно реально меняет state.
- **Ожидаем.** Пункт `Apply scene` доступен; state вернулся к сохранённому; после reopen — сохранённое значение; undo/redo работают.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §2.2.

#### C1-04 — Live-сцены (`Scenes follow regions`): автозапись и переключение

- **Цель.** Сцена активного региона автосохраняется; переход применяет сцену другого региона.
- **Предусловия.** Тумблер `Scenes follow regions` ON; два региона.
- **Шаги.** 1) Клик по строке `Группа 1 - песня 1`, изменить параметр, подождать debounce (800 мс). 2) Кликнуть строку `Группа 1 - песня 2`. 3) Выключить тумблер (состояние остаётся).
- **Ожидаем.** Правка ушла в сцену региона 1; переход применяет сцену региона 2 (или Base mix, если сцены нет); выключение не откатывает микс.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §2.3; блок SCN-*.

#### C1-05 — CLI: извлечь base64-state Dragonfly из v2-сцены

- **Цель.** Подготовка рецепта с external `state`.
- **Предусловия.** Копия с v2-сценой из C1-02.
- **Шаги.** 1) Выполнить скрипт §3.1 `MANUAL_TEST_C1_C2.md` — достать `state` (base64) и `vendor`/`name` плагина.
- **Ожидаем.** Получен валидный base64-state и идентификатор; `--list-plugins` показывает `Michael Willis and Rob vd Berg | Dragonfly Hall Reverb | VST3`.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §3.1.

#### C1-06 — CLI: рецепт v2 с external state на треке / шине / мастере

- **Цель.** Рецепт с внешним state применяется headless.
- **Предусловия.** Рецепты v2 (трек / шина / мастер) с `state`.
- **Шаги.** 1) `--open-project <copy> --apply-mix <recipe-track.json>` и аналоги для шины/мастера. 2) Проверить скан и результат.
- **Ожидаем.** Плагин вставляется с state; при missing — скан; exit 0; повторный apply идемпотентен.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §3.2.

#### C1-07 — CLI: применение v2 external на трек — сравнение рендера до/после

- **Цель.** State реально влияет на звук.
- **Предусловия.** Копия; baseline-стем/отрезок до применения.
- **Шаги.** 1) Baseline: стем трека 1 на отрезке 0..10 с (pre-master, 24/48). 2) Применить v2 external state на трек 1. 3) Экспорт после: тот же отрезок. 4) Сравнить формы/громкость.
- **Ожидаем.** Файлы различаются в соответствии с изменённым параметром; `raw/` не тронут.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §3.3.

#### C1-08 — CLI: missing-плагины — required ошибка / optional warning

- **Цель.** Ошибки рецепта не молчат и ничего не меняют.
- **Предусловия.** Рецепт с несуществующим плагином (required и `optional: true`).
- **Шаги.** 1) `--apply-mix` с required missing. 2) С `optional: true`.
- **Ожидаем.** Required: ошибка до мутаций, exit 1, проект не изменён. Optional: warning + skip, exit 0, остальное применено.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §3.4.

#### C1-09 — CLI: `--export-regions` и `--export-stems --region` применяют и откатывают сцену

- **Цель.** Рендер со сценой не оставляет следов.
- **Предусловия.** Копия с регионами и сценами; `shasum` `studio/session.tracktionedit` до.
- **Шаги.** 1) `--open-project <copy> --export-regions <dir>`. 2) `--export-stems <dir> --region <n|label> [--tracks ...]`. 3) Сравнить sha/mtime `session.tracktionedit`, `raw/`, аудит сцены; повторить с `--no-scenes`.
- **Ожидаем.** Вывод: `exported: n/N …`, `regions exported: N`, `scene: <id> "<label>"`; сцена применена и откачена; `session.tracktionedit` не изменился; `raw/` не тронут; сцена/аудит как были; с `--no-scenes` сцена не применяется.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §3.5; `MANUAL_TEST_C3.md` §14.

### 3.6. C2 — клип-плагины (`clipPlugins[]`) (C2-*)

**Источник:** [`MANUAL_TEST_C1_C2.md`](MANUAL_TEST_C1_C2.md) §4. Подготовка: копия `rap-c1` (или `rap-061226-nik-7`),
split клипа `mic` на ~60 с, CLI-скрипты из §4.1.

#### C2-01 — Получить `trackIndex` и `clipId`

- **Цель.** Идентификация клипа для рецепта.
- **Предусловия.** Копия со split-клипом на треке 1.
- **Шаги.** 1) Запустить скрипт §4.1 (`MANUAL_TEST_C1_C2.md`) — печатает клипы с `id` (строка `id="..."` у `<AUDIOCLIP>`) и их `start`/`end`.
- **Ожидаем.** Два клипа на треке 1, оба имеют валидные `clipId` и спаны.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §4.1.

#### C2-02 — Проверка span клипа: split и baseline-стемы

- **Цель.** Границы клипов в Edit согласованы с аудио.
- **Предусловия.** Копия; split на ~60 с (GUI `S` или API).
- **Шаги.** 1) Проверить спаны клипов по скрипту 4.1. 2) Сделать baseline-стемы (`--export-stems --tracks 1`).
- **Ожидаем.** Клипы: первый `0..~60`, второй `~60..конец`; стемы содержат соответствующее аудио.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §4.2.

#### C2-03 — Встроенный эффект на клипе (`lowpass`) + идемпотентность

- **Цель.** `clipPlugins` с built-in работает и повторяется без роста.
- **Предусловия.** `clipId` из C2-01.
- **Шаги.** 1) Рецепт `{"version": 2, "clipPlugins": [{"trackIndex":1,"clipId":"<id>","builtin":"lowpass","params":{"frequency":10.0}}]}`. 2) `--apply-mix`. 3) Повторить тот же рецепт.
- **Ожидаем.** Первый run: `mix applied: … 1 plugins`; повтор: `mix applied: … 0 plugins` (без роста цепочки); exit 0.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §4.3; `MANUAL_TEST_C3.md` §14.

#### C2-04 — Внешний VST на клипе (Dragonfly, `state`)

- **Цель.** Клип несёт external-плагин со state.
- **Предусловия.** Рецепт с `vendor`/`name` и base64 `state` из v2-сцены.
- **Шаги.** 1) `--apply-mix` с external на клип. 2) Проверить сцену/рецепт (state ≤ 2 MiB).
- **Ожидаем.** Плагин вставлен на клип с state; повтор идемпотентен; missing → required/optional (C2-06).
- **Примечания.** `MANUAL_TEST_C1_C2.md` §4.4.

#### C2-05 — Лимит 5 плагинов на клип (required/optional)

- **Цель.** 6-й плагин на клип не влезает.
- **Предусловия.** Клип с 5 плагинами; рецепт с 6-м.
- **Шаги.** 1) `--apply-mix` с 6-м **required**. 2) Тот же рецепт с `"optional": true`.
- **Ожидаем.** Required: ошибка до мутаций, exit 1, текст про `needs 6 plugin slot(s) but only 5 free ... maximum 5`; optional: warning `is at the plugin limit (5); optional plugin skipped`, 6-й пропущен, exit 0.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §4.5; `MANUAL_TEST_C3.md` §8.

#### C2-06 — Missing clip: optional warning / required error

- **Цель.** Несуществующий `clipId` не создаёт частичных изменений.
- **Предусловия.** Рецепт с `clipId` удалённого/несуществующего клипа.
- **Шаги.** 1) `--apply-mix` required. 2) `optional: true`.
- **Ожидаем.** Required: ошибка до мутаций, exit 1; optional: warning + skip, exit 0.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §4.6.

#### C2-07 — Сцена региона с `clipPlugins`, `--export-regions` и откат

- **Цель.** Клип-плагины входят в сцену и в рендер со сценой.
- **Предусловия.** Копия с 2 регионами; сцена с `clipPlugins` (Store в GUI или рецепт); изменённый параметр вне сцены.
- **Шаги.** 1) Проверить JSON `studio/mix/regions/<id>.json` (`clipPlugins`). 2) `--export-regions <dir>` (сцена применяется/откатывается). 3) То же с `--no-scenes` и/или без сцены.
- **Ожидаем.** В сцене — `clipPlugins` с `clipId`/`builtin`/`params`; рендер применяет сцену и откатывает; `studio/session.tracktionedit` не изменён; `raw/` не тронут.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §4.7.

#### C2-08 — Быстрые проверки `--list-plugins` и `--measure`

- **Цель.** Базовые CLI-инструменты перед рецептами.
- **Предусловия.** Клон.
- **Шаги.** 1) `raw-radio-studio --list-plugins` (ожидается `vendor | name | format`, последняя строка `plugins listed: N`). 2) `raw-radio-studio --measure <file.wav>` (JSON с метрами).
- **Ожидаем.** Идентификаторы плагинов для рецепта; `--measure` печатает JSON, exit 0; невалидный файл — `error:` в stderr, exit 1.
- **Примечания.** `MANUAL_TEST_C1_C2.md` §4.8; поля `monoSum*` — MONO-01.

### 3.7. C3 — объединённое окно FX (Track/Clip, встроенный редактор, пикер) (C3-*)

**Источник:** [`MANUAL_TEST_C3.md`](MANUAL_TEST_C3.md) §§2–13. Копия `rap-c1` (3 трека `mic`/`room_l`/`room_r`,
2 региона `--add-region 10:20 --add-region 30:40`); клип `mic` просплитовать на ~60 с (`S`) и сохранить.
**Подготовка:** выбрать трек `mic`; FX — кнопка `FX` в тулбаре или FX-чип на стрипе.

#### C3-01 — Открытие окна FX: заголовок, `Track | Clip`, размер, сброс источника

- **Цель.** Окно FX собрано по контракту C3.
- **Предусловия.** Трек `mic`; FX открыт; копия в `$W`.
- **Шаги.** 1) Открыть FX. 2) Закрыть (`Close`/`Esc`), открыть снова. 3) Переключить выделенный трек (например `room_l`).
- **Ожидаем.** Окно по центру, **1000×640** (дефолт), заголовок `FX - TRK 1 mic`, чипы `Track | Clip`, активен `Track`, подсказка `Effects on TRK 1 apply to the whole track.`, слева `Chain (N)`; источник после reopen снова `Track` (не запоминается — решение владельца); окно следует за выделением (`FX - TRK 2 room_l`), источник сохраняется.
- **Примечания.** `MANUAL_TEST_C3.md` §2; persist геометрии — FXW-09.

#### C3-02 — Режим `Clip`: `clipBox`, счётчик `N/5`, выбор клипа

- **Цель.** Цепь клипа отделена от цепи трека.
- **Предусловия.** Трек `mic` с 2 клипами; FX открыт.
- **Шаги.** 1) Нажать `Clip`. 2) Переключить `clipBox` между клипами. 3) Нажать `Track`. 4) При наличии MIDI-клипа — посмотреть `clipBox`.
- **Ожидаем.** `clipBox` со списком аудиоклипов (имя + время, `M:SS.s`), счётчик `N/5`, подсказка `Effects on this clip apply only while it plays (max 5 plugins).`, слева `Chain (N/5)`; переключение клипа меняет цепь/счётчик; MIDI-клипы disabled с пометкой; `Track` скрывает `clipBox` и показывает цепь трека.
- **Примечания.** `MANUAL_TEST_C3.md` §2.

#### C3-03 — `Add built-in`: каталог 8 эффектов, бейдж, статус

- **Цель.** Встроенные эффекты вставляются в выбранный scope.
- **Предусловия.** Режим `Clip` на клипе трека `mic`.
- **Шаги.** 1) В `builtinBox` осмотреть список: `Reverb`, `Delay`, `Chorus`, `Phaser`, `4-band EQ`, `Compressor`, `Low-pass filter`, `Pitch shift`. 2) Выбрать `Low-pass filter` → `Add built-in`. 3) Повторить в `Track` (например `Reverb`).
- **Ожидаем.** Строка с номером и бейджем `Built-in`, статус `Added Low-pass filter.` / `Added Reverb.`, счётчик `1/5`, `Chain (1/5)`; справа слайдеры с guidance и footer `Drag = one undo step. Double-click or Reset = default.`; built-in с клипа не появляется на треке и наоборот.
- **Примечания.** `MANUAL_TEST_C3.md` §3; `ir` в каталоге отсутствует (движок его не регистрирует).

#### C3-04 — Слайдеры built-in: реальные значения, drag = undo/save, Reset

- **Цель.** Параметры показывают состояние Session и редактируются одним жестом.
- **Предусловия.** Built-in в цепи.
- **Шаги.** 1) Открыть FX на built-in (значение изменено ранее и сохранено) — сразу ли реальное значение. 2) Перетащить `frequency`; отпустить; `Cmd+Z` (фокус в хроме FX); `Cmd+Shift+Z`. 3) Двойной клик / `Reset`. 4) Сменить сцену/undo.
- **Ожидаем.** Слайдеры сразу показывают применённые значения (не дефолт/середину); drag/undo/redo согласованы; переключение сцены/региона обновляет слайдеры без лишних save/undo/сообщений; двойной клик/`Reset` → default.
- **Примечания.** `MANUAL_TEST_C3.md` §3 (FX-фикс `833cf2f`); см. FX-* (EffectGuidance).

#### C3-05 — `Remove` built-in/external и undo

- **Цель.** Удаление плагина — один undo-шаг.
- **Предусловия.** Плагин в цепи.
- **Шаги.** 1) Выбрать плагин → `Remove`. 2) `Cmd+Z`; `Cmd+Shift+Z`.
- **Ожидаем.** Строка исчезает, статус `Removed Low-pass filter. Undo: Cmd/Ctrl+Z.` (macOS-вариант подсказки допустим); `Cmd+Z` возвращает строку и параметры; `Cmd+Shift+Z` снова убирает; редактор при удалении external исчезает без падений; выбор переходит на соседнюю строку.
- **Примечания.** `MANUAL_TEST_C3.md` §3/§7.

#### C3-06 — `Add plugin...`: встроенный пикер (поиск, `Scan`, `Insert`)

- **Цель.** Внешние плагины вставляются из пикера.
- **Предусловия.** Установлен VST3 `Michael Willis and Rob vd Berg | Dragonfly Hall Reverb`.
- **Шаги.** 1) `Add plugin...` → заголовок `Add plugin - TRK 1 mic` / `Add plugin - Clip "<имя>"`. 2) Ввести `Dragonfly` в `Search plugins...`. 3) Выбрать строку → `Insert`. 4) `Cancel`; `Esc`; клик по scrim; двойной клик по строке. 5) Нажать `Scan`.
- **Ожидаем.** Поле поиска, кнопка `Scan`, список (только эффекты, строки `vendor / name (VST3)`), `Insert` disabled без выбора; после `Insert` — строка с бейджем `VST`, статус `Added ...`, редактор справа, счётчик вырос; `Cancel`/`Esc`/scrim закрывают без вставки; двойной клик вставляет; `Scan` → `Scanning...`/`Scanning... N plugins known` → список обновлён; `PluginBrowser` не менялся.
- **Примечания.** `MANUAL_TEST_C3.md` §4.

#### C3-07 — Встроенный нативный редактор VST: рамка, скролл, подписи

- **Цель.** Редактор плагина работает как часть окна FX.
- **Предусловия.** Dragonfly в цепи.
- **Шаги.** 1) Выбрать Dragonfly. 2) Изменить параметр в редакторе, `Save session`, переоткрыть сессию и FX. 3) `Cmd+Z` внутри редактора. 4) Ресайз окна FX. 5) Проверить заголовок/контролы при узком окне.
- **Ожидаем.** Редактор в рамке 1 px/inset 8 без перекраски; footer `Native editor - changes are saved with the project and are not undoable.`; параметр сохранён; `Cmd+Z` внутри редактора идёт плагину; fixed-size центрируется по горизонтали сверху, при нехватке — полосы прокрутки; resizable заполняет viewport в пределах constrainer; заголовок не залезает под контролы.
- **Примечания.** `MANUAL_TEST_C3.md` §5; с P0-1 поведение — fit-or-hide (FXW-01/02), а не скролл.

#### C3-08 — `Open in window` / `Bring to front` / `Embed`, один редактор

- **Цель.** Один редактор на инстанс плагина.
- **Предусловия.** Dragonfly на треке и на клипе.
- **Шаги.** 1) `Open in window` → `Bring to front`. 2) Закрыть отдельное окно его крестиком. 3) Снова `Open in window` → `Embed`. 4) Через панель `Plugins` выбрать тот же плагин → `Open`. 5) Повторить для клипа.
- **Ожидаем.** Встроенный исчезает; карточка `Editor is open in a separate window.` с `Bring to front`/`Embed`; закрытие окна → через ~200 мс снова встроенный (или `Retry`); двойного редактора нет; из `Plugins` встроенный освобождается, открывается одно окно; клип — свой слот.
- **Примечания.** `MANUAL_TEST_C3.md` §6.

#### C3-09 — Лимит 5 плагинов на клип

- **Цель.** 6-й плагин на клип недоступен.
- **Предусловия.** Чистый клип трека `mic`.
- **Шаги.** 1) В `Clip` добавить 5 плагинов (built-in + external). 2) Осмотреть счётчик и кнопки. 3) `Remove` один → проверить снова.
- **Ожидаем.** Счётчик `5/5` (warning-цвет), `Chain (5/5)`; `Add built-in`, `Add plugin...`, `builtinBox` disabled; тултип `Clip limit reached: 5 plugins (built-in + VST)`; `Remove` активна; после удаления `4/5` и кнопки снова активны; у трека лимита нет (`Chain (N)` без `/5`).
- **Примечания.** `MANUAL_TEST_C3.md` §8; CLI-лимит — C2-05.

#### C3-10 — Клип исчез (split/delete/move) при открытом Clip-режиме

- **Цель.** Окно не адресует мёртвый `clipId`.
- **Предусловия.** FX в режиме `Clip` на клипе A.
- **Шаги.** 1) Не закрывая FX, разделить (`S`) или удалить (`Delete`) клип A в аранжировке. 2) Подождать ~200 мс.
- **Ожидаем.** Окно переходит на `Track`, статус `Clip no longer exists (split, deleted or moved). Switched to Track.`; `clipBox` снова позволяет выбрать клип.
- **Примечания.** `MANUAL_TEST_C3.md` §9.

#### C3-11 — Состояния: missing, нет редактора, ошибка создания, пустая цепь

- **Цель.** Крайние состояния не ломают окно FX.
- **Предусловия.** Проект с отсутствующим плагином (если есть); MIDI/служебный трек; трек без плагинов.
- **Шаги.** 1) Открыть копию с missing-плагином. 2) Трек без плагинов / без аудиоклипов. 3) Если возможно — плагин без редактора/с ошибкой.
- **Ожидаем.** Missing: бейдж `Missing`, карточка `Plugin not found.`, редактор не создаётся, `Open in window` disabled, `Remove` работает (undo возвращает); нет редактора — `No in-window editor` + `Open in window` как fallback; ошибка — `Could not create the plugin editor.` + `Retry`; пустая цепь — `No effects on this track.`/`No effects on this clip.`; нет аудиоклипов — `This track has no audio clips.`.
- **Примечания.** `MANUAL_TEST_C3.md` §9; часть покрыта автотестами.

#### C3-12 — Busy-lock при офлайн-рендере

- **Цель.** Рендер блокирует редактирование окна FX.
- **Предусловия.** FX с встроенным редактором Dragonfly; запускаемый экспорт (на длинной копии — дольше).
- **Шаги.** 1) Нажать `Export session to 24-bit WAV` (тулбар, `Export WAV`) → выбрать файл в `$W`. 2) Пока идёт рендер: осмотреть FX, попробовать клики/клавиши. 3) После завершения.
- **Ожидаем.** Фон затемнён scrim с текстом `Offline render in progress - editing locked`; контролы disabled; поверх области редактора blocker (клавиши/клики не доходят); после рендера блокировка снята, редактор жив (не пересоздан), цепь можно менять.
- **Примечания.** `MANUAL_TEST_C3.md` §10; общий контракт — EXP-10.

#### C3-13 — Фокус и горячие клавиши FX

- **Цель.** Хоткеи работают в хроме и не перехватываются у плагина.
- **Предусловия.** FX открыт; фокус можно переводить.
- **Шаги.** 1) Фокус в хроме FX: `Space`/`R`/`A`/`Home`/`±`/`Z`. 2) Фокус в нативном редакторе: `Space`/`Esc`. 3) `Esc` в хроме; `Esc` в пикере. 4) `Cmd+Z`/`Cmd+Shift+Z` в хроме и в редакторе.
- **Ожидаем.** В хроме транспорт/зум/undo работают, кнопки не забирают `Space`; в редакторе клавиши у плагина (транспорт не стартует, окно не закрывается); `Esc` в хроме закрывает FX; `Esc` в пикере закрывает пикер; undo в редакторе — плагина.
- **Примечания.** `MANUAL_TEST_C3.md` §12.

#### C3-14 — Клип-плагины в сценах (Store/Apply, live scenes, v2 `clipPlugins`)

- **Цель.** Клип-плагины входят в сцену региона и восстанавливаются.
- **Предусловия.** 2 региона (10–20 с, 30–40 с); клип трека `mic`; в `Clip` добавлен built-in `Low-pass filter`, `frequency` заметно изменён.
- **Шаги.** 1) `Markup` → меню региона → `Store current mix as scene`. 2) Осмотреть JSON `studio/mix/regions/<markerId>.json`. 3) Изменить `frequency`; меню региона → `Apply scene`. 4) Включить `Scenes follow regions`, изменить `frequency`, подождать ≥1 с, переключить регион и обратно. 5) Выключить тумблер; экспорт региона (`Export mix`).
- **Ожидаем.** Статус `Stored mix scene on region "<label>".`, бейдж `scene`; в JSON `version: 2`, `clipPlugins` с `clipId` и `builtin: "lowpass"`, `params.frequency`; `Apply scene` возвращает value, цепь не задвоена; live scenes сохраняют/восстанавливают значение; сцена с `clipPlugins` применяется при экспорте и откатывается.
- **Примечания.** `MANUAL_TEST_C3.md` §13; CLI — C2-07, SCN-*.

### 3.8. Встроенные эффекты и FxPanel (FX-*)

**Источник:** `CHANGELOG.md` [0.1.4] «8 built-in Tracktion effects» (`d79427d`, `a982e20`), «Per-track FX panel
with `EffectGuidance`» (`dca0e55`, `3fd93f3`), `MANUAL_TEST_C3.md` §3, `docs/UX_FX_WINDOW.md`. Каталог —
`rrs::builtin::effects()` (8 типов), guidance — `src/ui/EffectGuidance.h` (шкалы `Linear` / `GainToDb` /
`InverseRatio` / `Percent`, typical/neutral в «сырых» единицах, fallback).

#### FX-01 — Каталог: ровно 8 встроенных эффектов, `ir` нет

- **Цель.** Каталог соответствует движку.
- **Предусловия.** FX открыт, `builtinBox` раскрыт (или `--list-plugins`/код).
- **Шаги.** 1) Открыть выпадающий `builtinBox`. 2) Сверить список.
- **Ожидаем.** `Reverb`, `Delay`, `Chorus`, `Phaser`, `4-band EQ`, `Compressor`, `Low-pass filter`, `Pitch shift` (id: `reverb`, `delay`, `chorus`, `phaser`, `eq`, `compressor`, `lowpass`, `pitchshift`); `ir` в списке **нет** (движок его не регистрирует); каждый id вставляется.
- **Примечания.** `CHANGELOG.md` [0.1.4] Added; `MANUAL_TEST_C3.md` §3.

#### FX-02 — Звук каждого из 8 эффектов (краткий проход)

- **Цель.** Каждый встроенный эффект реально слышен и управляется.
- **Предусловия.** Трек/клип со звуком (лучше концертный стем); наушники.
- **Шаги.** 1) По очереди вставить `Reverb`, `Delay`, `Chorus`, `Phaser`, `4-band EQ`, `Compressor`, `Low-pass filter`, `Pitch shift` и покрутить заметный параметр. 2) Каждый раз `Bypass`/`Enable` (P1-09) и `Reset`.
- **Ожидаем.** Характерный эффект слышен для каждого; `Bypass` выключает, `Enable` возвращает; `Reset` — дефолт; щелчков/сбоев нет; параметры сохраняются в проекте.
- **Примечания.** Быстрый проход; детальная проверка параметров — FX-03/FX-05.

#### FX-03 — `EffectGuidance`: типичная зона, красное вне, neutral-тик, tooltip, reset

- **Цель.** Пользователь видит «здоровую» зону параметра.
- **Предусловия.** Любой built-in в FX (например `Low-pass filter`).
- **Шаги.** 1) Навести на слайдер (tooltip). 2) Увести значение в typical-зону и далеко за неё. 3) Найти neutral-тик; нажать `Reset`/двойной клик.
- **Ожидаем.** Guidance-полоса: зелёная typical-зона, красная вне неё, neutral-тик, подсказка, reset; шкала соответствует типу параметра (`Linear`, `GainToDb`, `InverseRatio`, `Percent`); значения показываются в человеческих единицах (а не в сырых 0..1).
- **Примечания.** `CHANGELOG.md` [0.1.4] «Per-track FX panel with EffectGuidance»; `src/ui/EffectGuidance.h`.

#### FX-04 — Один жест = один undo/save; `persist=false` уважается

- **Цель.** Drag не плодит undo/сохранения и не утекает в данные при транзиентных путях.
- **Предусловия.** Built-in на треке; проект сохранён; известен тест с `persist=false` (смена сцены/рендер).
- **Шаги.** 1) Перетащить слайдер (несколько движений) → отпустить; `Cmd+Z`. 2) Проверить число автосохранений (один на жест). 3) Применить сцену/`--export-regions` (транзиентно) и сравнить `studio/session.tracktionedit` sha до/после.
- **Ожидаем.** Один undo-шаг и одно сохранение на drag-жест; `persist=false` не пишет проект; после явного `Save` — пишет; фоновый poll не перезаписывает строку во время drag.
- **Примечания.** `CHANGELOG.md`; `MANUAL_TEST_P1.md` §1 (`persist=false`).

#### FX-05 — Undo/redo параметров и Reset

- **Цель.** Параметры built-in живут в undo-стеке.
- **Предусловия.** 2+ изменённых параметра built-in.
- **Шаги.** 1) `Cmd+Z`/`Cmd+Shift+Z` несколько раз (фокус в хроме FX). 2) `Reset`/двойной клик по параметру.
- **Ожидаем.** Откаты/повторы согласованно меняют звук и слайдер; `Reset` — default (один undo-шаг); при фокусе в нативном редакторе undo идёт плагину.
- **Примечания.** `MANUAL_TEST_C3.md` §3/§12.

#### FX-06 — Built-in в рецепте и сцене: `builtin` + `params` по id или точному имени

- **Цель.** Built-in полностью описывается данными (рецепт/сцена).
- **Предусловия.** Рецепт `mix.json` с built-in на треке/клипе/мастере.
- **Шаги.** 1) Применить built-in по id (`"builtin": "lowpass"`) и по точному имени (если поддерживается парсером). 2) Сравнить `params` с UI-единицами. 3) Сохранить сцену и открыть её JSON.
- **Ожидаем.** Параметры передаются в собственных единицах параметра; id/имя принимаются; сцена/рецепт воспроизводят то же состояние; неверный id/параметр → ошибка парсера до мутаций.
- **Примечания.** `CHANGELOG.md` [0.1.4]; `MANUAL_TEST_C1_C2.md` §4.3; `MANUAL_TEST_C3.md` §3.

#### FX-07 — `FxPanel` per-track: список цепи, `Add built-in`/`Remove`/`Edit`, guidance bar

- **Цель.** Оверлей одного трека управляет его цепью (белts + hosted).
- **Предусловия.** Трек с плагинами; FX открыт.
- **Шаги.** 1) Вставить built-in и external; выбрать каждый. 2) `Remove`; `Edit`/редактор. 3) Осмотреть guidance bar и footer.
- **Ожидаем.** Цепь со всеми плагинами и типами; `Add built-in`/`Remove`/`Edit` работают; guidance bar на месте; одно изменение — одна undo-транзакция; `persist=false` уважается.
- **Примечания.** `CHANGELOG.md` [0.1.4]; `MANUAL_TEST_C3.md` §2–§7.

#### FX-08 — Разделение цепей: клип (5) vs трек, master-источник

- **Цель.** Scope-изоляция не ломает лимиты и отображение.
- **Предусловия.** Клип с плагинами, трек с плагинами, мастер-цепь.
- **Шаги.** 1) В `Clip` вставить built-in → проверить цепь трека. 2) В `Track` (мастер) открыть built-in → параметры мастер-built-in так же в FX (master-источник).
- **Ожидаем.** Цепи не смешиваются; лимит 5 только у клипа; master-источник показывает параметры мастер-built-in так же (P3).
- **Примечания.** `MANUAL_TEST_C3.md` §2; `MANUAL_TEST_C4.md` §4.

### 3.9. JSON mix recipe v1–v5 и `--apply-mix` (MIX-*)

**Источник:** `CHANGELOG.md` [0.1.4] Added («JSON mix recipe, applied headlessly», `0663c9a`; «8 built-in …»,
«Track volume automation»), `src/studio/MixRecipe.h`, `MixRecipeApply.cpp`, `MANUAL_TEST_C1_C2.md` §3–§4,
`MANUAL_TEST_P2.md` §4a/§4c, `MANUAL_TEST_C1_C2.md` §1 (CLI). **Перед CLI — закрыть GUI на той же копии**;
все команды — на копиях в `$W`.

#### MIX-01 — `--list-plugins`: идентификаторы для рецепта

- **Цель.** Рецепт пишется против реальных `vendor | name | format`.
- **Предусловия.** Клон; плагины установлены.
- **Шаги.** 1) `raw-radio-studio --list-plugins`. 2) Проверить формат строк и итоговую строку.
- **Ожидаем.** Строки `vendor | name | format` (отсортированы), последняя — `plugins listed: N`; exit 0; при таймауте скана — `warning: the plugin scan did not finish within N ms; the list may be incomplete` (не путать с ошибкой).
- **Примечания.** `src/main.cpp`; `CHANGELOG.md` (`--list-plugins`, `eadf6fb`).

#### MIX-02 — `--apply-mix` v1: masterGainDb, треки (gainDb/pan/mute/solo)

- **Цель.** Базовый рецепт применяется headless.
- **Предусловия.** Копия сессии с ≥2 треками; рецепт `{"version": 1, "masterGainDb": -3, "tracks": [{"index":1,"gainDb":-6,"pan":0.2,"mute":false,"solo":false}]}`.
- **Шаги.** 1) `--open-project <copy> --apply-mix recipe.json`. 2) Открыть копию в GUI — проверить фейдеры/пан/мьют/мастер.
- **Ожидаем.** Вывод `mix applied: N tracks, M buses, S sends, P plugins`, exit 0; значения в микшере соответствуют; `tracks[].index` — 1-based.
- **Примечания.** `CHANGELOG.md` (`0663c9a`); `MANUAL_TEST_C1_C2.md` §3.

#### MIX-03 — `--apply-mix` v2: buses, sends, plugins

- **Цель.** Шины/посылы/плагины создаются рецептом.
- **Предусловия.** Рецепт v2: `buses[{name, returnGainDb, plugins}]`, `sends[{trackIndex, bus, levelDb, enabled}]`, `plugins[{trackIndex, vendor, name, optional}]`.
- **Шаги.** 1) Применить v2 (built-in плагин — без скана; external — скан). 2) Проверить Buses-панель и микшер. 3) Повторить.
- **Ожидаем.** Шина создаётся по имени (idempotent), send привязан с уровнем/`enabled`, плагин вставлен на трек; повторный apply не дублирует (`0 plugins`/`0 buses`).
- **Примечания.** `CHANGELOG.md`; `MANUAL_TEST_C1_C2.md` §3.2.

#### MIX-04 — `--apply-mix` v3: `pluginsExact`, `clipEdits`, `clipPlugins`, per-plugin `enabled`

- **Цель.** v3 — точная структурная сцена.
- **Предусловия.** Рецепт v3 с `pluginsExact: true`, `enabled: false`, `clipEdits[]`, `clipPlugins[]`.
- **Шаги.** 1) Применить на копию с лишними плагинами. 2) Проверить точное удаление/вставку, `enabled`, `clipEdits`. 3) Подать v3-поля в рецепт `version: 2` → ожидать отказ парсера.
- **Ожидаем.** Точная замена цепей; `clipEdits` применены; `pluginsExact` в v1/v2 отвергается; writer остаётся v1/v2, пока нет v3-данных.
- **Примечания.** `MANUAL_TEST_P1.md` §1/§3; `MANUAL_TEST_C1_C2.md` §4.

#### MIX-05 — `--apply-mix` v4: `panAutomation[]`, `masterAutomation`, `pairAutomation[]`

- **Цель.** Кривые пана/мастера/пары в рецепте.
- **Предусловия.** Рецепт v4 с этими полями; сессия с треком (не парой), мастером и (если есть) парой.
- **Шаги.** 1) Применить v4. 2) Применить v4-поле к рецепту с `version: 3` → отказ. 3) Применить v3 без новых полей.
- **Ожидаем.** Кривые применены; пустой `masterAutomation: {}` — no-op; v4-поля в версии `<4` отвергаются; v1–v3 не сломаны; дубли/конфликты участника пары (FR-AUT-1) — ошибки.
- **Примечания.** `MANUAL_TEST_P2.md` §4a; `MANUAL_TEST_P2.md` §1a–1c.

#### MIX-06 — `--apply-mix` v5: `pluginAutomation[]`

- **Цель.** Автоматизация параметров плагина в рецепте.
- **Предусловия.** Рецепт `"version": 5` с `pluginAutomation[]` (трек/bus/master scope); плагин присутствует.
- **Шаги.** 1) Применить v5. 2) `points: []` для того же плагина. 3) Указать несуществующий плагин/`paramId` (обязательный и optional).
- **Ожидаем.** Кривая создана; `points: []` снимает кривую (clear); missing/`paramId` — ошибка/предупреждение по контракту P2-2; v1–v4 не сломаны.
- **Примечания.** `MANUAL_TEST_P2.md` §4c; `CHANGELOG.md`.

#### MIX-07 — Строгий парсер `MixRecipe.h`: неизвестный ключ, диапазоны, типы

- **Цель.** Опечатки и выход за диапазоны — ошибка, а не молчаливый игнор.
- **Предусловия.** Набор негативных рецептов: неизвестный ключ; `index: 0`/`index: 99`; `gainDb: 50`; `"gainDb": "abc"`; `NaN`; `pan` вне диапазона.
- **Шаги.** 1) `--apply-mix` каждым негативным рецептом.
- **Ожидаем.** Каждый — exit 1 с сообщением; **ни одна** мутация не произошла (сравнить `session.tracktionedit` sha до/после); 1-based номера проверяются на диапазон; числа должны быть настоящими числами.
- **Примечания.** `CHANGELOG.md` («Strict parser (`MixRecipe.h`)»).

#### MIX-08 — Валидация до первой мутации

- **Цель.** Невалидный рецепт не оставляет полуприменённого микса.
- **Предусловия.** Рецепт, где ошибка в конце (например 5-й плагин без `vendor`).
- **Шаги.** 1) `--apply-mix`. 2) Сравнить проект до/после.
- **Ожидаем.** Ошибка до мутаций, exit 1, файл не изменён; список ошибок в stderr; допустим вывод по одной строке на ошибку.
- **Примечания.** `CHANGELOG.md`; `src/main.cpp` (печать `mixOutcome.errors`).

#### MIX-09 — Идемпотентность повторного применения

- **Цель.** Повторный apply того же рецепта сходится.
- **Предусловия.** Применённый рецепт v2–v5.
- **Шаги.** 1) Применить дважды. 2) Сравнить вывод и цепь/шины.
- **Ожидаем.** Второй run: `0 plugins` (существующие не дублируются), шина по имени не плодит вторую, sends/automation не задваиваются; exit 0.
- **Примечания.** `CHANGELOG.md` («re-applying a recipe is idempotent»).

#### MIX-10 — Отсутствующий плагин: required → ничего не пишется; optional → skip; скан

- **Цель.** Реакция на missing external различается по `optional`.
- **Предусловия.** Рецепт с missing плагином (required и `optional: true`).
- **Шаги.** 1) Required. 2) Optional. 3) Проверить запуск скана (только если рецепт называет external — `d42eeee`).
- **Ожидаем.** Required: ошибка до мутаций, ничего не записано; optional: warning + пропуск, остальное применено (exit 0); для built-in скан не запускается; при external — скан; таймаут — предупреждение.
- **Примечания.** `CHANGELOG.md`; `MANUAL_TEST_C1_C2.md` §3.4.

#### MIX-11 — `masterPlugins[]` в рецепте и защита монитор-лимитера

- **Цель.** Мастер-цепь из рецепта не ломает FR-LIM-5.
- **Предусловия.** Рецепт с `masterPlugins[]` (built-in/external).
- **Шаги.** 1) Применить. 2) Открыть мастер-цепь; запустить офлайн-рендер. 3) `--verify` + `--apply-mix` → проверить отказ.
- **Ожидаем.** Плагины вставлены до монитор-лимитера; монитор-лимитер не в офлайн-рендере (FR-LIM-5, тестируется); `--verify` с `--apply-mix` — `error: --verify cannot be combined with --apply-mix`, exit 2.
- **Примечания.** `CHANGELOG.md` (R6 mastering).

#### MIX-12 — `--apply-mix` вместе с рендером: `scenes[]` сохраняются, не применяются

- **Цель.** Рецепт с `scenes[]` и последующий экспорт согласованы.
- **Предусловия.** Рецепт с `scenes[]`; регионы в копии.
- **Шаги.** 1) `--apply-mix recipe.json --export-regions <dir>`. 2) Проверить, что base mix = поля рецепта, сцены сохранены в Edit+аудит. 3) То же с `--export-stems --region ...`.
- **Ожидаем.** `scenes[]` не применяются к базовому миксу; сохранены как region scenes; экспорт применяет сцену региона и откатывает; `--no-scenes` отключает применение сцен.
- **Примечания.** `src/main.cpp` (комментарий к `scenes[]`).

#### MIX-13 — Отказы использования `--apply-mix`

- **Цель.** Ошибки командной строки — exit 2 до открытия проекта.
- **Предусловия.** Клон; CLI.
- **Шаги.** 1) `--apply-mix` без файла. 2) `--apply-mix` без `--open-project`. 3) `--apply-mix --verify`. 4) `--open-project --apply-mix` (путь как флаг).
- **Ожидаем.** `error: --apply-mix needs a JSON file` / `error: --apply-mix needs --open-project <project-or-recording-dir>` / `error: --verify cannot be combined with --apply-mix` — все exit 2, usage напечатан, проект не тронут.
- **Примечания.** `src/main.cpp`.

#### MIX-14 — Круговой рейс Mix file ↔ рецепт ↔ рендер

- **Цель.** Save `mix.json` и `--apply-mix` взаимозаменяемы.
- **Предусловия.** Сессия с треками/шинами/плагинами/сценами/`clipEdits`.
- **Шаги.** 1) `Save mix.json...` в GUI. 2) Применить сохранённый файл через `--apply-mix` на чистую копию того же проекта. 3) Сравнить микшер/цепи и рендер-стемы (в допуске).
- **Ожидаем.** `mix applied: …`; цепи/шины/sends/enabled/clipEdits/сцены совпадают; стемы/рендер эквивалентны (без побитового требования — плагины с состоянием, проверять уровень/содержимое).
- **Примечания.** `MANUAL_TEST_C4.md` §3; `MANUAL_TEST_P1.md` §4.

### 3.10. Region mix scenes и live region scenes (SCN-*)

**Источник:** `CHANGELOG.md` [0.1.4] Added («Region mix scenes» `be29fa0`/`b22a2af`, «Live region scenes»
`58f0a49`/`ea6a72a`), `MANUAL_TEST_C1_C2.md`, `MANUAL_TEST_C4.md` §3a, `MANUAL_TEST_FX_WINDOWS.md` §5.
Ключи строк — `Marker_*` в `src/ui/UiText.cpp`. **Подготовка:** копия сессии с 2+ регионами; сцена хранит
`MixRecipe` JSON по `markerId` в Edit (`rrsMixScenes`, одна undo-транзакция) + аудит-копия
`<studio>/mix/regions/<markerId>.json`.

#### SCN-01 — `Store current mix as scene`: v3 snapshot, статус, бейдж, аудит

- **Цель.** Сцена сохраняет точный снимок микса.
- **Предусловия.** Сессия с плагинами/треками/шинами; `Markup` открыта; у региона меню строки.
- **Шаги.** 1) Задать заметное изменение микса. 2) Меню региона → `Store current mix as scene`. 3) Проверить JSON-аудит и Edit.
- **Ожидаем.** Статус `Stored mix scene on region "<name>".`; бейдж `scene`; сцена — v3 полный снапшот (`pluginsExact`, `enabled`, `clipEdits`, `clipPlugins`), одна undo; аудит-файл `studio/mix/regions/<markerId>.json` создан/обновлён; `raw/` не тронут.
- **Примечания.** `CHANGELOG.md` («New mix scenes are stored as v3 full snapshots»); `MANUAL_TEST_C1_C2.md` §2.2.

#### SCN-02 — `Apply` / `Clear` / `Copy` / `Paste` сцен и групповая вставка

- **Цель.** Все пункты меню региона работают и рапортуют статусом.
- **Предусловия.** 2+ региона со сценами; один регион без сцены; два региона одной группы (`<group> - <name>`).
- **Шаги.** 1) `Apply scene`; 2) `Clear scene`; 3) `Copy scene` → `Paste scene here` → `Paste scene to same group`; 4) `Copy scene` на регионе без сцены; 5) `Paste scene here` без копии; 6) `Paste scene to same group` на регионе без группы.
- **Ожидаем.** Статусы: `Applied mix scene to region "<name>".`, `Cleared mix scene on region "<name>".`, `Copied mix scene from region "<name>".`, `Pasted scene to region "<name>".`, `Pasted scene to {n} regions`, `This region has no mix scene to copy.`, `Copy a region mix scene first.`, `This region has no group key (expected "<group> - <name>").`; сцена редактируется/копируется верно, одна undo на операцию.
- **Примечания.** `Marker_Menu*`/`Marker_Scene*` ключи `src/ui/UiText.cpp`.

#### SCN-03 — Версии сцен: v3 и старые v1/v3 сосуществуют

- **Цель.** Совместимость без неявной миграции.
- **Предусловия.** Концерт со старыми сценами v1/v2 и новыми v3.
- **Шаги.** 1) Применить старую и новую сцены в одном проекте. 2) Открыть проект с v3-сценой на сборке 0.1.3 (если есть) — ожидать отказ/непонимание версии (по changelog: 0.1.3 отвергает `version: 3`).
- **Ожидаем.** Обе сцены работают в 0.1.4; миграция — только явным `Store current mix as scene`; старые сцены не переписываются.
- **Примечания.** `CHANGELOG.md` Changed; `MANUAL_TEST_FX_WINDOWS.md` §5.

#### SCN-04 — Live region scenes: активный регион следует за плейхедом/кликом

- **Цель.** Сцена активного региона применяется автоматически.
- **Предусловия.** Тумблер `Scenes follow regions` ON; 2+ региона со сценами и без.
- **Шаги.** 1) `Play` через границы регионов. 2) Клик по строке региона в `Markup`. 3) Seek в разрыв между регионами.
- **Ожидаем.** Активный регион — `regionAt` (half-open `[start, end)`); при входе применяется его сцена, в разрыве — base mix; статус `Scene: <label>` или `Base mix` (по фактическому тексту); переключение без задержек.
- **Примечания.** `CHANGELOG.md` («Live region scenes»); `MANUAL_TEST_C1_C2.md` §2.3.

#### SCN-05 — Автосейв правок в сцену (debounce 800 мс) и применение нового региона

- **Цель.** Правки не теряются при переходе.
- **Предусловия.** Тумблер ON; активный регион со сценой.
- **Шаги.** 1) Изменить параметр/плагин; подождать 800 мс. 2) Перейти на другой регион и вернуться. 3) Правка нового региона — проверить, что в сцену уходит микс, отличный от базового.
- **Ожидаем.** Правка автосохраняется через debounce; прежняя сцена не задваивается; переход применяет сцену нового региона (или захваченный base mix); правка при активном регионе не сохраняется, если микс не отличается.
- **Примечания.** `CHANGELOG.md` («edits auto-save after an 800 ms debounce»).

#### SCN-06 — Удалённый регион сохраняет live-scene state; удаление чистит сцену

- **Цель.** Удаление региона не ломает активную live-сцену; сироты чистятся.
- **Предусловия.** Тумблер ON; регион со сценой; live-правка в нём.
- **Шаги.** 1) Удалить активный регион (меню/панель). 2) Проверить файл сцены в `studio/mix/regions/`. 3) `Cmd+Z`.
- **Ожидаем.** Live-scene состояние удалённого региона сохраняется в контроллере (по changelog); сцена/аудит удалены; undo возвращает регион и сцену.
- **Примечания.** `CHANGELOG.md`; `MANUAL_TEST_P1.md` §4 (сироты сцен).

#### SCN-07 — Сцены и рендер: busy-дефер и отсутствие перетирания

- **Цель.** Автосейв/применение не спорят с офлайн-рендером.
- **Предусловия.** Тумблер ON; длинный проект; запускаемый экспорт региона/стемов.
- **Шаги.** 1) Запустить экспорт, в это время переключить регион/изменить параметр. 2) Дождаться конца.
- **Ожидаем.** Применение сцены откладывается до безопасного тика; экспорт не перетирает сцену; после завершения — состояние актуально; нет висящих temp.
- **Примечания.** `MANUAL_TEST_FX_WINDOWS.md` §5 (busy-дефер); `MANUAL_TEST_C4.md` §3a.3.

#### SCN-08 — `scenes[]` в `--apply-mix`: сохранить, не применять

- **Цель.** Рецепт может нести сцены без изменения базы.
- **Предусловия.** Рецепт с `scenes[]`; копия с регионами.
- **Шаги.** 1) `--open-project <copy> --apply-mix recipe-with-scenes.json`. 2) Проверить Edit/аудит и base mix.
- **Ожидаем.** Сцены сохранены как region scenes (Edit + аудит) в одной транзакции; base mix = поля рецепта; затем `--export-regions` применяет сцены и откатывает.
- **Примечания.** `src/main.cpp`; `MANUAL_TEST_C1_C2.md` §3.5.

### 3.11. Markup: авторство маркеров и регионов, ruler drag, headless (MRK-*)

**Источник:** `CHANGELOG.md` [0.1.4] Added («Ruler drag for markers and regions», «`Markup` panel»,
«Session authoring API», «Headless authoring flags»); `src/ui/MarkerListPanel.{h,cpp}`,
`src/ui/MarkerListModel.h`, `src/ui/MarkerLayout.h`, `src/ui/Timeline.cpp`; `Session::beginMarkerDrag`/
`updateMarkerDrag`/`endMarkerDrag`, `addMarker`/`addRegion`/`setMarkerName`/`setMarkerTime`/`removeMarker`.
**Подготовка:** копия сессии с 1–2 регионами (или без) в `$W`; `Markup` открывается кнопкой тулбара `Markup`
(тултип `Markers & regions (markup)`).

#### MRK-01 — Панель `Markup`: заголовок, колонки, пустое состояние

- **Цель.** Панель `Markers & regions` управляет списком.
- **Предусловия.** Открытая сессия; кнопка `Markup` в тулбаре.
- **Шаги.** 1) Открыть `Markup`. 2) Осмотреть заголовок `Markers & regions` и колонки `Time` / `Name` / `Length`. 3) На сессии без маркеров — пустое состояние.
- **Ожидаем.** Колонки `Time`/`Name`/`Length`; у точки `Length` пусто/прочерк; пустое состояние `No markers yet. "Add marker" places one at the playhead; "Make region" turns the current selection into a region.`; тултипы `Marker_AddMarkerTooltip` / `Marker_MakeRegionTooltip` / `Marker_CloseTooltip`.
- **Примечания.** `src/ui/UiText.cpp` (`Marker_*`).

#### MRK-02 — `Add marker` и `Make region`

- **Цель.** Авторство точки и региона из панели.
- **Предусловия.** Плейхед в произвольной точке; (для региона) выделение `Shift`-драгом по линейке.
- **Шаги.** 1) `Add marker` — точка на плейхеде. 2) `Shift`-драг выделения → `Make region`. 3) Повторить без выделения (`Make region` недоступна/ошибка). 4) `Cmd+Z` после каждого действия.
- **Ожидаем.** Точка/регион добавлены; точка — ровно один сэмпл (`start == end`), регион — ≥1 сэмпл; каждое действие — одна undo-транзакция; без выделения `Make region` disabled/отказ; `Length` показывает длительность региона.
- **Примечания.** `CHANGELOG.md` («Session authoring API»); валидация имён/времени — MRK-03.

#### MRK-03 — Inline-редактирование: имя и время, `Enter`/`Esc`, валидация

- **Цель.** Строку можно переименовать и переставить по времени.
- **Предусловия.** Маркер/регион в списке.
- **Шаги.** 1) Клик по имени → ввод нового (≤64 символов) → `Enter`. 2) Клик по времени → ввод `MM:SS.mmm` (и `HH:MM:SS.mmm`) → `Enter`; `Esc`; клик вне строки (потеря фокуса). 3) Ввести мусор: пустое имя, >64 символов, `abc`, `1:75`, `1:60`, нечисловое время.
- **Ожидаем.** `Enter` применяет; `Esc`/потеря фокуса отменяют; подсказка тултипов `Marker_TimeTooltip` (`MM:SS.mmm`; Enter применяет, Esc отменяет) и `Marker_NameTooltip` (≤64; неизменённый длинный cm-label сохраняется); ошибки: `Marker_NameRequired`, `Marker_NameTooLong`, `Marker_EnterTime`, `Marker_UseTimeFormat`, `Marker_NotATime`, `Marker_MinSecBelow60`, `Marker_SecBelow60`; время не выходит за пределы таймлайна.
- **Примечания.** `src/ui/UiText.cpp`; `MANUAL_TEST_P1.md` §1 (переименование в сценах).

#### MRK-04 — Удаление строки, клик по строке → seek, `Delete` только при фокусе панели

- **Цель.** Удаление безопасно; навигация по клику.
- **Предусловия.** 2+ маркера/региона; фокус в панели.
- **Шаги.** 1) Выбрать строку → `Delete`. 2) Снять фокус (клик в аранжировку), нажать `Delete` — ничего не удаляется. 3) Кликнуть строку — плейхед переместился. 4) `Cmd+Z`.
- **Ожидаем.** Удаление — один undo (`Marker_DeleteTooltip`: «Delete this marker/region (one undo step)»); `Delete` работает только когда фокус в панели и строка выбрана; клик по строке → playhead на позицию объекта; undo возвращает.
- **Примечания.** `CHANGELOG.md` («a row deletes its marker (`Delete` only while the panel owns focus and a row is selected), and a click on a row moves the playhead»).

#### MRK-05 — Ruler drag: флаг точки, край региона, тело региона; курсоры

- **Цель.** Объекты перемещаются/масштабируются мышью на линейке.
- **Предусловия.** Маркер и регион на линейке; достаточный зум.
- **Шаги.** 1) Потянуть флаг маркера (зона захвата 5 px). 2) Потянуть край региона (левый и правый). 3) Потянуть тело региона. 4) Навести на край и на флаг/тело — курсор.
- **Ожидаем.** Флаг двигает точку; край региона ресайзит (противоположный край стоит); тело переносит регион с сохранением длины; захват держит grab offset (объект не прыгает под курсором); курсоры `↔` над краем региона и `✋` над флагом/телом; порог drag 3 px; press без движения > порога — это seek (и клик по флагу в 5 px — переход, как раньше); жесты клипов на лейнах не затронуты.
- **Примечания.** `CHANGELOG.md` («Ruler drag for markers and regions»); `Timeline_Tooltip` (`Click or drag to move the playhead. Shift-drag to select a region, then use Export region. Drag a marker flag to move it, a region edge to resize it or a region body to move it.`).

#### MRK-06 — Drag: один undo/save/audit в конце; `Esc` откатывает шаг

- **Цель.** Drag — атомарная операция без промежуточных записей.
- **Предусловия.** Маркер/регион; известен mtime `studio/session.tracktionedit` и `studio/notes.json`.
- **Шаги.** 1) Начать drag, протянуть, отпустить. 2) Осмотреть undo-стек/файлы. 3) Начать drag, нажать `Esc` до отпускания. 4) `Cmd+Z`/`Cmd+Shift+Z` после успешного drag и после отменённого.
- **Ожидаем.** Во время drag ничего не пишется на диск; по отпускании — один undo-шаг, один save, одна audit-запись; `Esc` откатывает этот шаг без создания нового undo-шага (отменённый drag остаётся на redo — известное поведение); `sessionSerial` не меняется при авторстве — кэш маркеров на `getMarkerRevision()`.
- **Примечания.** `CHANGELOG.md`; `Session::getMarkerRevision()`.

#### MRK-07 — Headless: `--add-marker` и `--add-region`

- **Цель.** Авторство через ту же Session API из CLI.
- **Предусловия.** Копия в `$W`; GUI закрыт; секунды (например `12.5`, `0.5:3.25`).
- **Шаги.** 1) `--open-project <copy> --add-marker 12.5 --add-region 0:10`. 2) Проверить вывод и `studio/notes.json`. 3) Повторить один флаг дважды — два undo-шага (по одному на флаг).
- **Ожидаем.** Вывод содержит `authored: 1 marker(s), 1 region(s)`; exit 0; объекты в Edit и `notes.json`; каждый флаг — один undo-шаг; значение `seconds only`; невалидное значение (`abc`, `10:5:5`, пустое) → exit 2 **до** открытия/записи; `--add-marker` без значения → exit 2 (usage).
- **Примечания.** `CHANGELOG.md` («Headless authoring flags»); `src/main.cpp` (usage-строки).

#### MRK-08 — Headless: отказы комбинаций с `--verify`, `--export-context` и др.

- **Цель.** Read-only режимы не совмещаются с авторством.
- **Предусловия.** Копия; CLI.
- **Шаги.** 1) `--open-project <copy> --verify --add-marker 1`. 2) `--open-project <copy> --export-context --add-region 0:1`. 3) `--add-marker 1` без `--open-project`.
- **Ожидаем.** Exit 2 (проверка до открытия/записи); проект не изменён; usage напечатан.
- **Примечания.** `CHANGELOG.md`; `validateExportContextFromArgs`.

#### MRK-09 — Session authoring API: отказ → `getLastError()`, ничего не меняется

- **Цель.** Границы авторства: пустые/нулевые значения отклоняются.
- **Предусловия.** Программные вызовы/автотесты (или через UI — пустое имя/время).
- **Шаги.** 1) Вызвать `addRegion` с end ≤ start; `addMarker` с именем >64; `setMarkerTime` в пределах таймлайна/вне. 2) Проверить `getLastError()` и проект.
- **Ожидаем.** Отказ устанавливает `getLastError()` и ничего не меняет; одна транзакция на действие; точка ровно 1 сэмпл, регион ≥1 сэмпл (общий гейт API и панели).
- **Примечания.** `CHANGELOG.md` («Session authoring API»); юнит-тесты `markup:*`, `session authoring:*`.

#### MRK-10 — `studio/notes.json` аудит маркеров; `--verify` принимает marked-up сессию

- **Цель.** Аудит следует за авторством, verify не ломается.
- **Предусловия.** Концертная сессия (манифест с `edits.markers`); авторские маркеры/регионы.
- **Шаги.** 1) `Add marker` / `--add-marker` / drag. 2) Осмотреть `studio/notes.json`: `markers`, `importMarkers`, `markersWrittenAt`. 3) `--verify`.
- **Ожидаем.** `markers` следует за каждым авторским действием; `importMarkers` — снимок манифеста; `markersWrittenAt` — реальный UTC; `--verify` требует все import-маркеры с тем же kind/start/end в пределах 1 кадра (label не сравнивается), лишние авторские допустимы → `ok: true`.
- **Примечания.** `CHANGELOG.md` Changed (`--verify accepts a marked-up session`).

#### MRK-11 — Известные ограничения ruler drag/Markup (не баги)

- **Цель.** Зафиксировать границы v1.
- **Предусловия.** Регион/маркер у краёв окна; узкий регион.
- **Шаги.** 1) Протянуть объект за край окна. 2) Взять регион уже 10 px; регион, начинающийся левее видимого окна. 3) Отпустить drag и посмотреть время в `Markup`.
- **Ожидаем.** Drag за край останавливается на крае (нет автоскролла); регион <10 px берётся только за края; регион, начинающийся левее окна, нельзя взять за левый край; `Markup` показывает новое время после отпускания; отменённый drag на redo.
- **Примечания.** `CHANGELOG.md` Known limitations; `sessionSerial` отдельно от `getMarkerRevision()`.

### 3.12. Экспорт: регионы, multitrack, stems, выбор треков, export lock (EXP-*)

**Источник:** `CHANGELOG.md` [0.1.4] Added («Render the marked regions» `0f59bf0`, «Export lock» `bd8bb3b`/`bfb5648`/`eadf6fb`,
«Range / stems / multitrack export» `b06c660`/`f3ea9fb`), `src/studio/RegionExport*`, `ExportSelection.h`,
`EditActionLock.h`, `MANUAL_TEST_C1_C2.md` §3.5/§4.7, `MANUAL_TEST_P4.md` §6. **Все экспорты — в `$W`**;
`raw/` не трогается; GUI закрыт перед CLI на той же копии.

#### EXP-01 — `--export-regions [<dir>]`: все регионы в 24-bit WAV

- **Цель.** Регионы рендерятся одной командой.
- **Предусловия.** Копия с 2 регионами; `--open-project`.
- **Шаги.** 1) `--open-project <copy> --export-regions <dir>`. 2) Без `<dir>` — проверить дефолт. 3) Проверить `raw/` и sha `session.tracktionedit`.
- **Ожидаем.** Строки `exported: n/N <path> <s>s`, финал `regions exported: N`; WAV 24-bit в частоте сессии; без `<dir>` — `<root>/studio/Renders`; `raw/` не тронут; сцена применяется и откатывается; `--export-regions` без `--open-project` → `error: --export-regions needs --open-project <project-or-recording-dir>`, exit 2.
- **Примечания.** `src/main.cpp`; `CHANGELOG.md`.

#### EXP-02 — Именование регионов: `NN_<label>.wav`, NFC/кириллица, коллизии, пустой регион

- **Цель.** Имена предсказуемы и не ломаются на кириллице.
- **Предусловия.** Регионы с кириллическими метками, одинаковыми метками, NFD/NFC-вариантами; пустой регион (если получить).
- **Шаги.** 1) `--export-regions <dir>` (или `Export mix` из Markup). 2) Осмотреть имена файлов и отчёт `region`/`scene`.
- **Ожидаем.** `NN_<label>.wav` (`RegionExportNaming`), кириллица/NFC сохраняются; коллизии — `-2`, `-3`… (NFD/NFC-варианты считаются коллизией); пустой регион пропускается с warning; имя и отчёт не зависят от платформы.
- **Примечания.** `CHANGELOG.md`; `MANUAL_TEST_P4.md` §6 (NFC).

#### EXP-03 — GUI: per-row рендер региона и меню `Export mix`/`multitrack`/`stems`

- **Цель.** Рендер региона из панели Markup одним путём с CLI.
- **Предусловия.** `Markup` открыт; регион в списке; копия.
- **Шаги.** 1) Кнопка строки (иконка скачивания, тултип `Export this region (mix / multitrack / stems)`) → меню. 2) Выбрать `Export mix (24-bit WAV)`. 3) Во время экспорта вызвать второй.
- **Ожидаем.** Строки `Export mix (24-bit WAV)`, `Export multitrack...`, `Export stems...`; статус `Exporting region {n} (24-bit WAV): {file}`; по завершении `Exported 24-bit WAV: {path}`; параллельный запуск — `Another export is running.`; `A region render is in progress.` для рендера при активном рендере; у точки маркера рендер не предлагается (`Only a region can be exported (a point marker has no range).`).
- **Примечания.** `Marker_*` ключи `src/ui/UiText.cpp`; тултип сцен — `Marker_ExportWithSceneTooltip`.

#### EXP-04 — Отказы экспорта региона/сессии

- **Цель.** Ясные сообщения вместо молчаливого no-op.
- **Предусловия.** Точка маркера, пустой регион (если получить), закрытая сессия, трек без аудио, пустой выбор треков.
- **Шаги.** 1) `Export mix` на точке маркера. 2) Рендер пустого региона (или автотест). 3) Вызвать экспорт без сессии. 4) `TrackSelectDialog` без выбранных/без аудио-треков.
- **Ожидаем.** `Only a region can be exported (a point marker has no range).`; `This region is empty and cannot be exported.`; `Open a session before exporting.` / `Open a session first.`; `No audio tracks to export.` / `No tracks selected.`; ни один отказ не создаёт файлов.
- **Примечания.** `src/ui/UiText.cpp` (`Marker_*`, `Main_OpenBeforeExport`).

#### EXP-05 — `--export-multitrack <dir>`: raw-срез исходных клипов

- **Цель.** Бит-точный multitrack для внешней обработки.
- **Предусловия.** Копия с 2+ аудио-треками; `--open-project`.
- **Шаги.** 1) `--export-multitrack <dir>`. 2) Проверить имена/содержимое (`NN_<trackName>.wav`). 3) Попробовать вместе с `--export-stems`.
- **Ожидаем.** Вывод `exported: n/N ...`, `tracks exported: N`; файлы — raw slice исходных клипов каждого трека (не processed); `--tracks`/`--region`/`--range` применяются; `--export-multitrack` + `--export-stems` → `error: ... separate runs`, exit 2; `--export-multitrack` без `--open-project` → exit 2.
- **Примечания.** `CHANGELOG.md`; `src/main.cpp`.

#### EXP-06 — `--export-stems <dir> [--include-master]`: processed pre-master стемы

- **Цель.** Стемы с обработкой, но до мастера; сцена региона применяется и откатывается.
- **Предусловия.** Копия с 2+ треками; регион с плагинами/сценой.
- **Шаги.** 1) `--export-stems <dir> --tracks 1,2`. 2) `--export-stems <dir> --include-master`. 3) `--export-stems <dir> --region <n|label>`. 4) `--no-scenes`.
- **Ожидаем.** Строки прогресса/`Marker_ExportingStems`; `exported: stems <dir> (N files)`, `stems exported: N`; `--include-master` off по умолчанию (добавляет master mix); при `--region` — `scene: <id> "<label>"`; `--no-scenes` отключает применение; ошибка — `Stems export failed: {error}`; сцена откатывается, `session.tracktionedit` не изменён.
- **Примечания.** `CHANGELOG.md`; `src/main.cpp`.

#### EXP-07 — Общий селектор `--region <n|label>` / `--range <a:b>`

- **Цель.** Один способ задать спан для multitrack/stems.
- **Предусловия.** Регион с label; копия.
- **Шаги.** 1) `--export-stems <dir> --region 1`. 2) `--region "<label>"`. 3) `--range 1.5:4.0`. 4) Несуществующий регион/невалидный range.
- **Ожидаем.** Спан выбран корректно (`ExportSelection.h`); несуществующий/невалидный — exit 2/ошибка до записи; `--region` и `--range` взаимоисключающие (по usage).
- **Примечания.** `CHANGELOG.md` («shared `--region <index|label>` / `--range <a:b>` selector (pure `ExportSelection.h`)»).

#### EXP-08 — `--tracks 1,2,7`: выбор треков и `selection` в отчёте

- **Цель.** Экспорт подмножества треков с отчётностью.
- **Предусловия.** Сессия ≥7 треков (или 3); CLI.
- **Шаги.** 1) `--export-session out.wav --tracks 1,2`. 2) `--export-regions <dir> --tracks 1,2`. 3) Без `--tracks`. 4) `--tracks 99`; stale-список.
- **Ожидаем.** WAV содержит только выбранные треки (+ return-треки кью-миксов); в отчёте `"selection": { "kind": "tracks", "trackNumbers": [1, 2] }`; без `--tracks` объекта `selection` нет; `--tracks 99` → exit 2 `error: --tracks: track 99 does not exist (1..N)`; stale → `The selected tracks do not exist in this session.` до создания каталога/файлов.
- **Примечания.** `MANUAL_TEST_P4.md` §6; `src/main.cpp`.

#### EXP-09 — GUI `TrackSelectDialog`

- **Цель.** Выбор треков для экспорта из GUI.
- **Предусловия.** Сессия с 3+ аудио-треками; меню/кнопка экспорта стемов/выбранных треков.
- **Шаги.** 1) Открыть диалог выбора треков. 2) Отметить/снять чекбоксы, `Export`/отмена. 3) Проверить `PluginBrowser` без выбранного трека.
- **Ожидаем.** Диалог `Export selected tracks` с `Choose which tracks to export:` и кнопкой `Export`; пустой выбор — заблокирован/`No tracks selected.`; `PluginBrowser` сообщает `Select a track first` и авто-выбирает первый аудио-трек.
- **Примечания.** `CHANGELOG.md` («`TrackSelectDialog` with checkboxes»; «`PluginBrowser` reports `Select a track first` and auto-selects the first audio track»).

#### EXP-10 — Export lock: рендер владеет Edit

- **Цель.** Во время офлайн-рендера нельзя менять Edit.
- **Предусловия.** Длинная копия (концерт) для заметного окна рендера; открытые панели Inputs/Tracks, Markup, piano-roll, routing, plugins, FX, automation.
- **Шаги.** 1) Запустить `Export WAV`/stems/рендер региона. 2) Пока идёт рендер: попробовать действия/хоткеи (Space/R/A/S/D/Delete/Cmd+Z), транспорт, клики в панелях `lockedPanels` (`inputs-tracks`, `markup`, `piano-roll`, `routing`, `plugins`, `fx`, `automation`). 3) Запустить второй рендер. 4) Проверить `FxPanel` scrim и editor.
- **Ожидаем.** Действия/хоткеи/транспорт отказывают (`anyExportBusy()`); панели `lockedPanels` disabled целиком (продолжают рисоваться); второй рендер не стартует; scrim `Offline render in progress - editing locked`; таймаут рендера региона падает один и ничего не пишет.
- **Примечания.** `src/ui/EditActionLock.h` (список `lockedPanels` — 7 записей: `inputs-tracks`, `markup`, `piano-roll`, `routing`, `plugins`, `fx`, `automation`); `CHANGELOG.md` (`lockedPanels`, `dca0e55`).

#### EXP-11 — Export lock: снятие после рендера; исключение `ReferenceAbPanel`

- **Цель.** Блокировка не «залипает»; A/B-панель управляет своей блокировкой.
- **Предусловия.** Оконченный рендер; A/B-панель.
- **Шаги.** 1) После рендера повторить действия — снова активны; редактор жив. 2) Запустить замер A/B — `ReferenceAbPanel` остаётся кликабельной (её `Cancel` работает), прочие панели заблокированы.
- **Ожидаем.** После рендера всё доступно; `ReferenceAbPanel` не в `lockedPanels` (исключение P4-3c) — `Cancel` доступен при собственном lock, при чужом рендере контролы серые; редактор FX не пересоздан.
- **Примечания.** `src/ui/EditActionLock.h`; `MANUAL_TEST_P4.md` §8.

### 3.13. P2-1 — автоматизация громкости и панорамы (P2-1a/b/c/d)

**Источник:** [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md) §§0–5 (детали и `[ ]`-чеклист — там), `docs/UX_AUTOMATION.md`,
`CHANGELOG.md` [0.1.4] Added/Changed («Automation P2-1 / P2-2», «Fader trims the track volume automation»).
Код: `Session::setTrackVolumeAutomation` / `clearTrackVolumeAutomation` / `getTrackVolumeAutomation` /
`offsetTrackVolumeAutomation`, `src/ui/AutomationLane*`, `src/ui/AutomationPanel*`, `MixRecipe.h` v4.
**Подготовка:** копия сессии (например `rap-061226-nik-7` → `rap-p2`) с 2+ треками (лучше пара
`room_l`+`room_r`), мастером и volume-кривой; бэкап settings (ключи `ui.automationLaneOpen`,
`ui.automationMasterLaneOpen`).

#### P2-1a-01 — Ядро автоматизации: конвертер и API (справочно)

- **Цель.** API/конвертер кривых работают (автотесты ветки 1a).
- **Предусловия.** Клон; `scripts/local-macos-build.sh --test` или бинарь тестов.
- **Шаги.** 1) Прогнать unit `automation map:*` / integration `automation:*`. 2) Проверить, что `setTrackVolumeAutomation`/`clearTrackVolumeAutomation`/`getTrackVolumeAutomation` дают одну undo-транзакцию на кривую, точки маппятся через `decibelsToVolumeFaderPosition`, более поздняя запись для того же трека заменяет кривую.
- **Ожидаем.** Тесты зелёные; одна транзакция; +6 дБ и выше действует потолок фейдера (схема принимает до +12 дБ).
- **Примечания.** `MANUAL_TEST_P2.md` §0; `CHANGELOG.md` «Track volume automation».

#### P2-1a-02 — Master mute wins

- **Цель.** Мастер-mute сильнее master-volume кривой.
- **Предусловия.** Непустая master-volume кривая.
- **Шаги.** 1) При play включить mute мастера. 2) Снять mute.
- **Ожидаем.** При mute выход заглушён (кривая не «пробивает» mute); после снятия — воспроизведение по кривой.
- **Примечания.** `MANUAL_TEST_P2.md` §0/§3.

#### P2-1a-03 — Orphan curve (кривая отсутствующего параметра)

- **Цель.** Проект с осиротевшей кривой открывается с warning.
- **Предусловия.** Копия проекта с кривой для отсутствующего параметра/трека.
- **Шаги.** 1) Открыть копию. 2) Посмотреть warnings.
- **Ожидаем.** Open не падает; warning `ignored orphan automation curve…` (RU — «предупреждение: …», см. I18N-10), кривая не ломает микс.
- **Примечания.** `MANUAL_TEST_P2.md` §0/§4.

#### P2-1a-04 — Static setter guards при непустой кривой

- **Цель.** Статические сеттеры не перетирают автоматизированный параметр.
- **Предусловия.** Трек с непустой кривой громкости/панорамы; (опц.) кривые мастера.
- **Шаги.** 1) Вызвать `setTrackGainDb`/`setTrackPan` (UI/API) при непустой кривой. 2) Проверить поведение (guard/отказ) и значение фейдера.
- **Ожидаем.** Статический сеттер не затирает кривую/не расходится с ней (guard по контракту 1a); кривая цела; статус/поведение по контракту.
- **Примечания.** `MANUAL_TEST_P2.md` §0.

#### P2-1a-05 — Linked pair API

- **Цель.** Пара треков автоматизируется одной кривой.
- **Предусловия.** Сессия с парой (`room_l`+`room_r`).
- **Шаги.** 1) Через API/лейн задать/снять/сдвинуть кривую участника пары (`set/clear/offsetTrackAutomation`). 2) Проверить второй трек пары.
- **Ожидаем.** Кривая одна на пару; смещение применяется к обоим; `offsetPairAutomation` при зажатом shift — no-op (1a-фикс).
- **Примечания.** `MANUAL_TEST_P2.md` §0; `§4a` (FR-AUT-1).

#### P2-1a-06 — Рецепт `mix.json` v1/v2 не сломан (`automation[]`)

- **Цель.** Старый рецепт с `automation[]` для volume применяется как раньше.
- **Предусловия.** Рецепт v1/v2 с `automation[]` (volume трека).
- **Шаги.** 1) `--apply-mix`. 2) Проверить кривую в лейне/рендере.
- **Ожидаем.** `mix applied: …`; кривая применена; writer не переводит рецепт в v4 без v4-данных.
- **Примечания.** `MANUAL_TEST_P2.md` §0; `MANUAL_TEST_P1.md` §8 (writer: v1/v2 пока нет v3).

#### P2-1a-07 — Кривые только в `.tracktionedit`; reopen/relocation; не в сцене/settings

- **Цель.** Персистентность автоматизации.
- **Предусловия.** Кривые на треке, мастере, паре.
- **Шаги.** 1) Создать кривые, `Save`. 2) `grep` по `studio/session.tracktionedit` (кривые есть) и по `notes.json`/`raw-radio-studio.settings`/`studio/mix` (нет). 3) Закрыть/открыть; скопировать папку в другое место и открыть.
- **Ожидаем.** Кривые, точки, формы сегментов переживают reopen и relocation; не в settings/notes.
- **Примечания.** `MANUAL_TEST_P2.md` §4.

#### P2-1a-08 — Mute/solo vs кривые; undo/redo через API/лейн

- **Цель.** Mute/solo и кривые не конфликтуют; undo предсказуем.
- **Предусловия.** Кривые трека/мастера; тест mute мастера и трека.
- **Шаги.** 1) Включить mute/solo при непустых кривых. 2) `set/clear/offset` кривой; `Cmd+Z`/`Cmd+Shift+Z`.
- **Ожидаем.** Mute/solo применяются сверх кривых; undo/redo возвращают кривые одним шагом.
- **Примечания.** `MANUAL_TEST_P2.md` §3.

#### P2-1b-01 — Лейн: открыть/закрыть, следование выделению

- **Цель.** Лейн открывается с бейджа `AUTO` и следует за треком.
- **Предусловия.** Микшер с 2+ треками.
- **Шаги.** 1) На стрипе трека — компактный бейдж `AUTO` → открыть лейн. 2) Клик `×` — закрыть. 3) При открытом лейне выбрать другой трек.
- **Ожидаем.** Лейн открывается под стеком дорожек; `×` закрывает, бейдж возвращается в idle; при выделении другого трека лейн переключается на него.
- **Примечания.** `MANUAL_TEST_P2.md` §1; `MANUAL_TEST_P2.md` §3c.

#### P2-1b-02 — Master-лейн

- **Цель.** Кривые мастера редактируются в отдельном лейне.
- **Предусловия.** Стрип `Master`.
- **Шаги.** 1) Клик `AUTO` на стрипе `Master`.
- **Ожидаем.** Внизу стека дорожек появляется мастер-лейн; заголовок/чипы мастера (`Master Vol`/`Master Pan`).
- **Примечания.** `MANUAL_TEST_P2.md` §1.

#### P2-1b-03 — Пресеты высоты дорожек и вертикальный скролл не ломаются

- **Цель.** Лейн не ломает лейаут аранжировки.
- **Предусловия.** Меню высоты (compact 56 / normal 72 / large 96); много треков/малое окно.
- **Шаги.** 1) Переключить 3 пресета при открытом лейне. 2) Открыть лейн на малом окне.
- **Ожидаем.** Пресеты работают; лейн не сжимает дорожки; вертикальный скролл сохраняется.
- **Примечания.** `MANUAL_TEST_P2.md` §1; E8-1a-03.

#### P2-1b-04 — Чипы параметра/режима, armed-режим, блокировка на рендере

- **Цель.** Параметр и режим выбираются из лейна; рендер блокирует лейн.
- **Предусловия.** Лейн открыт; трек с кривой.
- **Шаги.** 1) Чипы `[Vol][Pan]` (мастер — `[Master Vol][Master Pan]`, пара — `Pair Vol`/`Pair Pan`). 2) Выбрать `Touch` в `Vol`, переключить на `Pan` — режим один на трек. 3) Закрыть лейн при armed-режиме. 4) Во время экспорта открыть лейн/покрутить.
- **Ожидаем.** Чипы переключают параметр; режим один на трек (общий для Vol/Pan); закрытие при armed — по контракту (запись/сброс); при рендере лейн и контролы disabled + scrim.
- **Примечания.** `MANUAL_TEST_P2.md` §1/§3c.

#### P2-1b-05 — Точки и кривая: добавить/двигать/удалить, ограничения, `Esc`, `Delete curve`

- **Цель.** Редактирование точек мышью и с клавиатуры.
- **Предусловия.** Лейн `Vol` открыт; ось `0`, `-12`, `-24`, `-40` дБ (верх `+6`), для `Pan` — центр/края.
- **Шаги.** 1) Двойной клик по пустому месту полосы — точка. 2) Drag точки (время/значение). 3) Увести точку за пределы (`-inf`/`+6 дБ`). 4) Во время drag нажать `Esc`. 5) Выбрать точку → `Delete`/`Backspace`. 6) ПКМ по полосе → `Delete curve`.
- **Ожидаем.** Точка добавляется в позиции клика; drag ведёт время и значение; ограничения clamped; `Esc` отменяет drag; `Delete`/`Backspace` удаляет выбранную точку; `Delete curve` удаляет все точки (одна undo).
- **Примечания.** `MANUAL_TEST_P2.md` §2.

#### P2-1b-06 — Безье-сегмент, snap, zoom/pan, плейхед

- **Цель.** Форма сегментов, привязка и навигация внутри лейна.
- **Предусловия.** 2+ точки.
- **Шаги.** 1) Выбрать точку (не последнюю) — ромб-ручка (`Auto_ShapeHandleTip`), перетащить — `Linear`/Безье. 2) Селектор snap `Off / 0.1 s / 0.25 s / 1 s` (default `Off`). 3) Зум `+`/`-`/`Cmd+wheel` к курсору/`Home`; pan. 4) `Play` — линия плейхеда проходит через лейн.
- **Ожидаем.** Ручка формы меняет сегмент; snap квантует время; сетка зависит от шага; zoom/pan не ломают кривую; плейхед виден; в `Off` — без квантования.
- **Примечания.** `MANUAL_TEST_P2.md` §2.

#### P2-1b-07 — RU-строки лейна и persist настроек лейна

- **Цель.** Локализация и запоминание состояния лейна.
- **Предусловия.** RU-режим (перезапуск); ключи `ui.automationLaneOpen`, `ui.automationMasterLaneOpen`.
- **Шаги.** 1) Осмотреть подписи RU (`АВТО`/`ЗАП` и др.). 2) Перезапустить приложение.
- **Ожидаем.** Строки переведены, не обрезаны; состояние/часть ключей `ui.automation*` сохраняется (по факту кода); проект не содержит ключей.
- **Примечания.** `MANUAL_TEST_P2.md` §3c; I18N-02.

#### P2-1b-08 — Pair-лейн и follow-ups

- **Цель.** Пара имеет свой лейн; известные ограничения зафиксированы.
- **Предусловия.** Сессия с парой.
- **Шаги.** 1) Открыть лейн у участника пары. 2) Осмотреть заголовок/чипы.
- **Ожидаем.** Заголовок `AUTO Pair`, чипы `Pair Vol`/`Pair Pan`; mode selector disabled (follow-up) — не баг; live pair write — follow-up.
- **Примечания.** `MANUAL_TEST_P2.md` §3c/§6.

#### P2-1c-01 — `Read` не пишет; `Read` + кривая (trim-путь)

- **Цель.** В `Read` транспорт никогда не пишет в кривую.
- **Предусловия.** Трек с/без кривой; режим `Read`.
- **Шаги.** 1) При play подвигать фейдер трека **без** кривой. 2) Создать 2–3 точки кривой громкости, `Play`, подвигать фейдер.
- **Ожидаем.** Без кривой — статическое значение, точек не появляется; с кривой — фейдер идёт trim-путём (смещение кривой/`offset`), точек не добавляется; `WR`-бейдж не загорается.
- **Примечания.** `MANUAL_TEST_P2.md` §3; `CHANGELOG.md` («Fader trims the track volume automation»).

#### P2-1c-02 — `Touch` (volume трека): запись движением

- **Цель.** В `Touch` движение фейдера пишет точки.
- **Предусловия.** Режим `Touch` у трека; `Play`.
- **Шаги.** 1) Потянуть фейдер трека при play. 2) Отпустить и подождать. 3) `Stop`.
- **Ожидаем.** Появляется `WR`-бейдж; точки пишутся на время удержания и отпускания; после отпускания запись прекращается; одна undo-транзакция `Automation pass` и один save.
- **Примечания.** `MANUAL_TEST_P2.md` §3/§3b.

#### P2-1c-03 — `Latch` до Stop; `Write` пишет сразу

- **Цель.** Разница `Latch` и `Write`.
- **Предусловия.** Режимы `Latch` и `Write`; `Play`.
- **Шаги.** 1) `Latch`: потянуть фейдер и отпустить — запись идёт до `Stop`/`Pause`. 2) `Write`: при наличии кривой нажать `Play` — запись стартует сразу.
- **Ожидаем.** `Latch` закрывает пасс в `stop()`/`pause()` (и 10 Гц-тик); `Write` пишет без касания фейдера; `WR`-бейдж соответствует.
- **Примечания.** `MANUAL_TEST_P2.md` §3b.

#### P2-1c-04 — Остановленный транспорт, pan трека, master (volume и pan)

- **Цель.** Запись только при play; pan/мастер покрыты.
- **Предусловия.** Режимы `Touch`/`Latch`/`Write`.
- **Шаги.** 1) При `Stop` подвигать фейдер — точки не пишутся. 2) При play в `Touch` двигать pan-полосу трека. 3) Master volume и pan в не-`Read` режиме (селектор в master-лейне).
- **Ожидаем.** В `Stop` — статика; pan-кривая пишется; мастер-кривые volume и pan пишутся; `WR` для мастера.
- **Примечания.** `MANUAL_TEST_P2.md` §3.

#### P2-1c-05 — Linked-pair (одна кривая), колесо в writing-режиме, блокировка селектора в пассе

- **Цель.** Пара и колесо ведут себя согласованно.
- **Предусловия.** Пара `room_l`+`room_r`; режим не-`Read`.
- **Шаги.** 1) В режиме записи двигать фейдер участника пары. 2) При play в `Touch` покрутить колесо над фейдером. 3) Во время пасса попробовать сменить параметр/режим в лейне.
- **Ожидаем.** Пишется одна кривая пары; колесо пишет (один жест = одна транзакция); при пассе селектор параметра/режима disabled.
- **Примечания.** `MANUAL_TEST_P2.md` §3.

#### P2-1c-06 — Один undo `Automation pass` + один save; офлайн-рендер закрывает пасс

- **Цель.** Пасс — атомарная операция; рендер не оставляет открытый пасс.
- **Предусловия.** Запись движением; затем экспорт во время/после пасса.
- **Шаги.** 1) Провести пасс, отпустить, `Stop`. 2) `Cmd+Z` — одна транзакция с именем `Automation pass`; `Cmd+Shift+Z`. 3) Запустить офлайн-рендер во время пасса/сразу после.
- **Ожидаем.** Одна undo-транзакция `Automation pass` и одно сохранение на пасс; `restoreTransportAfterOfflineRender` закрывает пасс до рендера; кривая в рендере корректна.
- **Примечания.** `CHANGELOG.md` («one undo `Automation pass` + one save»); `MANUAL_TEST_P2.md` §3b.

#### P2-1c-07 — Запись тейка / не-playback: write-API отклоняется

- **Цель.** Во время записи (концертной/студийной) автоматизация не пишется.
- **Предусловия.** Идёт запись тейка (`isRecording()`).
- **Шаги.** 1) В режиме не-`Read` попробовать записать движение в лейне/микшере.
- **Ожидаем.** Write-API отклоняется; фейдер/пан — статическое значение; кривая не меняется; статус/бейдж по контракту.
- **Примечания.** `MANUAL_TEST_P2.md` §3b/§3c.

#### P2-1c-08 — Pair refusal и WR-бейдж в микшере

- **Цель.** Участник пары не пишет персональную кривую; бейдж виден.
- **Предусловия.** Пара; режим не-`Read`; `Play`.
- **Шаги.** 1) Попробовать write-on-move/offset через трек участника пары. 2) Наблюдать бейдж `AUTO`/`WR` на стрипе трека/мастера при `playing && mode != read`.
- **Ожидаем.** Pair refusal (запись идёт только через пару); `WR`-бейдж появляется в микшере (min 24 px, 16–23 px не рисуется); скрывается в `Read`/остановке.
- **Примечания.** `MANUAL_TEST_P2.md` §3b; `MANUAL_TEST_P2.md` §4e.

#### P2-1c-09 — Рецепт v4: поля, валидация, дубли, пары, сцены

- **Цель.** v4-автоматизация полностью описывается рецептом.
- **Предусловия.** Набор рецептов v4 (позитивные/негативные).
- **Шаги.** 1) `panAutomation[]` для трека (не пары). 2) `masterAutomation` (`volume`/`pan`, пустой `{}`). 3) `pairAutomation[]` (`pairId`, `optional: true`). 4) Конфликты: `panAutomation[]` для участника пары; дубли `automation[]`/`panAutomation[]` с одним `trackIndex`. 5) Захват (`capture`/Save) сессии с кривыми пары. 6) `--region`/применение region-сцены с v4-полями.
- **Ожидаем.** Поля применены; пустой `{}` — no-op; v4-поля в версии `<4` отвергаются; v1–v3 работают; дубли и конфликты — ошибки (FR-AUT-1); пара пишется в рецепт один раз (канон с lead); сцена v4 применяется и откатывается.
- **Примечания.** `MANUAL_TEST_P2.md` §4a.

#### P2-1c-10 — Фейдер подстраивает кривую (`offsetTrackVolumeAutomation`)

- **Цель.** Движение фейдера над кривой — один жест, работает при play.
- **Предусловия.** Трек с volume-кривой; режим `Read`; `Play`.
- **Шаги.** 1) Потянуть фейдер трека на +/− несколько дБ при играющей кривой. 2) Отпустить; `Cmd+Z`. 3) Выйти за clamp (−60…+12 дБ). 4) То же колесом.
- **Ожидаем.** Все точки кривой сдвигаются на одну величину; форма и время сохранены (в пределах clamp −60…+12 дБ); один жест = одна undo-транзакция + один save на mouse-up; **без** `restartPlayback()` на каждое движение; работает при play; ошибка — notice.
- **Примечания.** `CHANGELOG.md` («Fader trims the track volume automation», `e368593`/`bec17cf`).

#### P2-1c-11 — Безопасность данных: `persist=false`, clear в рецепте

- **Цель.** Транзиентные вызовы не пишут проект; `points: []` очищает.
- **Предусловия.** Сессия с кривой; рецепт с `automation: [{trackIndex, points: []}]`.
- **Шаги.** 1) Применить рецепт с `points: []` — кривая снята. 2) Вызвать clear/set/offset через API с `persist=false`; сравнить sha `studio/session.tracktionedit` до/после.
- **Ожидаем.** `points: []` снимает кривую; `persist=false` учтён clear/set/offset; проект на диске не изменён до явного `Save`.
- **Примечания.** `CHANGELOG.md` («`automation: [{trackIndex, points: []}]` in a recipe now clears the track's volume automation; `persist=false` is honoured by clear/set/offset»).

#### P2-1d-01 — Рендер с автоматизацией: ≥ 1 дБ RMS

- **Цель.** Кривая реально влияет на экспорт.
- **Предусловия.** Копия с треком `mic` и volume-кривой (спад/подъём ≥ 1 дБ на участке).
- **Шаги.** 1) Экспортировать отрезок без кривой (или со статикой) и с кривой. 2) Сравнить RMS/громкость участков.
- **Ожидаем.** Разница ≥ 1 дБ RMS на участке спада/подъёма; кривая не запекается в статику.
- **Примечания.** `MANUAL_TEST_P2.md` §5.

#### P2-1d-02 — Автоматизация не запекается в статику

- **Цель.** После рендера данные кривой и фейдер не изменились.
- **Предусловия.** После P2-1d-01.
- **Шаги.** 1) Открыть сессию — фейдер/кривая как до экспорта; `Cmd+Z` не откатывает «запекённое».
- **Ожидаем.** Статическое значение фейдера и точки кривой не изменились.
- **Примечания.** `MANUAL_TEST_P2.md` §5.

#### P2-1d-03 — Master-volume кривая, pan-кривая в рендере, регресс без автоматизации

- **Цель.** Мастер и панорама корректны в экспорте.
- **Предусловия.** Master-volume кривая (спад −12 дБ); pan-кривая на стерео-источнике; проект без кривых.
- **Шаги.** 1) Рендер с master-кривой. 2) Рендер с pan-кривой (сдвиг вправо/влево). 3) Рендер проекта без автоматизации.
- **Ожидаем.** Спад/сдвиг слышны и измеримы; проект без кривых экспортируется как раньше (регресс).
- **Примечания.** `MANUAL_TEST_P2.md` §5.

#### P2-1d-04 — UI 1d: полный проход по лейну (ось, контекст-меню, Безье, snap, live-пасс)

- **Цель.** Все элементы лейна 1d на месте (после доставки `f52f156`).
- **Предусловия.** Лейн открыт; `Auto_*` ключи.
- **Шаги.** 1) Ось/пустое состояние; 2) контекст-меню (ПКМ по полосе/точке); 3) Безье-ручка (`Auto_ShapeHandleTip`); 4) snap-сетка; 5) live-пасс + `WR`; 6) орфан-кривая; 7) pair-лейн; 8) render lock/busy scrim.
- **Ожидаем.** Всё по контракту 1d; орфан — warning; pair-лейн — `AUTO Pair`; busy — лейн disabled.
- **Примечания.** `MANUAL_TEST_P2.md` §3c.

### 3.14. P2-2 — автоматизация параметров плагинов (P2-2-*)

**Источник:** [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md) §§4b–4e (`[2-2a]`…`[2-2e]`), `CHANGELOG.md` [0.1.4] Added
(«Automation P2-1 / P2-2»: `MixRecipe` v5 `pluginAutomation[]`, track/bus/master scope, FX-panel parameter rows,
plugin lane, P2-2 review dedup refactor). Коды: `pluginAutomation[]`, `Auto_*` (49 ключей).

#### P2-2-01 — Ядро plugin parameter automation (API/автотесты)

- **Цель.** Curve-API для параметров плагинов (track/bus/master scope) работает.
- **Предусловия.** Клон; тестовый бинарь на сборке 0.1.4.
- **Шаги.** 1) Прогнать unit/integration `automation:*`, `plugin automation:*` (см. `MANUAL_TEST_P2.md` §4b). 2) Проверить set/clear/get curve для параметра плагина трека, шины, мастера.
- **Ожидаем.** Тесты зелёные; одна транзакция на кривую; недопустимые scope/параметр отклоняются.
- **Примечания.** `MANUAL_TEST_P2.md` §4b (`a666dee`).

#### P2-2-02 — Рецепт v5 `pluginAutomation[]`: применение, `points: []`, optional, `persist=false`

- **Цель.** Plugin-кривые в рецепте.
- **Предусловия.** Рецепт `"version": 5` с `pluginAutomation[]`; плагин вставлен.
- **Шаги.** 1) Применить v5. 2) `points: []`. 3) Несуществующий плагин/`paramId` (required/optional). 4) `persist=false`.
- **Ожидаем.** Кривая создана; `points: []` снимает; missing/`paramId` — ошибка (required) или отложенная проверка/пропуск (optional) по контракту; `persist=false`/no-op не пишет проект.
- **Примечания.** `MANUAL_TEST_P2.md` §4c (`56ca1ba`).

#### P2-2-03 — Сцена с plugin-кривой; `MixFileModel`; совместимость

- **Цель.** Сцена/`mix.json` несут plugin-кривые.
- **Предусловия.** Region-сцена v5; копия.
- **Шаги.** 1) `Store current mix as scene` с plugin-кривой. 2) Применить сцену; `--export-regions` / `--export-stems --region`. 3) Открыть старую v1–v4 сцену.
- **Ожидаем.** Сцена применяется и восстанавливается; `MixFileModel` читает/пишет v5; старые версии не сломаны.
- **Примечания.** `MANUAL_TEST_P2.md` §4c; `CHANGELOG.md`.

#### P2-2-04 — Write-on-move plugin-параметра и отказы

- **Цель.** Движение параметра плагина пишет кривую по режимам трека.
- **Предусловия.** Трек-плагин; режим трека не-`Read`; `Play`.
- **Шаги.** 1) Подвигать параметр плагина в нативном редакторе/FX при play. 2) Проверить: master-plugin, clip-плагин (`clipIndex>=0`), запись тейка; участник пары.
- **Ожидаем.** Трек-плагин пишет кривую (один пасс); master-plugin — read-only (по P2-2d); clip/запись тейка — отказ; отказы без мутаций.
- **Примечания.** `MANUAL_TEST_P2.md` §4d (`8ea56b9`).

#### P2-2-05 — UI: `FX ▾` в лейне, поповер выбора параметра, plugin-лейн

- **Цель.** Plugin-кривые доступны из лейна.
- **Предусловия.** Трек с плагином; лейн открыт.
- **Шаги.** 1) В заголовке трек-лейна чипы `[Vol][Pan][FX ▾]`. 2) Открыть `FX ▾` → поповер выбора параметра плагина. 3) Plugin-лейн: ось normalized 0..1 (сетка 0/0.5/1 без подписей), gutter, точки, Безье.
- **Ожидаем.** Плагин-параметр выбирается и его кривая редактируется; ось нормализована; точки/ручки/удаление работают как в 1b.
- **Примечания.** `MANUAL_TEST_P2.md` §4e (`4735bd4`).

#### P2-2-06 — Master-plugin лейн (read-only режим)

- **Цель.** Параметры мастер-плагина видны в лейне, режим read-only.
- **Предусловия.** Мастер-цепь с плагином.
- **Шаги.** 1) Открыть мастер-лейн → выбрать параметр мастер-плагина. 2) Редактировать кривую/точки.
- **Ожидаем.** Лейн открывается, кривая/точки редактируются; write-on-move для master-plugin не пишет (read-only по P2-2d).
- **Примечания.** `MANUAL_TEST_P2.md` §4e.

#### P2-2-07 — FX-окно: builtin `ParamRow` и чипы external `[Editor][Automation]`

- **Цель.** Параметры плагинов доступны из окна FX.
- **Предусловия.** FX открыт на built-in и на external.
- **Шаги.** 1) Built-in: строка параметра 54 px (label 150, `Reset` 52×22), automation-доступ. 2) External: в правом header чипы `[Editor]`/`[Automation]` (только для automatable).
- **Ожидаем.** `ParamRow` сохранён (54 px, label 150, `Reset` 52×22); чипы переключают редактор/автоматизацию; не-automatable плагин без `Automation`.
- **Примечания.** `MANUAL_TEST_P2.md` §4e.

#### P2-2-08 — Микшер: бейджи `AUTO`/`WR` (min 24 px)

- **Цель.** Индикация автоматизации в микшере не мельчает.
- **Предусловия.** Трек/мастер с кривой/в режиме записи.
- **Шаги.** 1) Осмотреть бейджи при разных ширинах/высотах стрипа. 2) Переключить режимы.
- **Ожидаем.** Бейджи `AUTO`/`WR` рисуются min **24 px** (16–23 px не рисуются), скрыты в `Read`/остановке, корректны для master/plugin.
- **Примечания.** `MANUAL_TEST_P2.md` §4e.

#### P2-2-09 — RU-строки и EN ASCII каталога `Auto_*`

- **Цель.** Локализация 49 ключей `Auto_*` (в т.ч. 10 новых #40–#49, `Auto_ParamFx`).
- **Предусловия.** RU-режим, перезапуск.
- **Шаги.** 1) Обойти лейн/поповер/`ParamRow`/микшер. 2) `python3 tools/check_ui_ascii.py src --i18n`.
- **Ожидаем.** Все строки переведены, без обрезки; `ui-ascii: OK`/`ui-i18n: OK`.
- **Примечания.** `MANUAL_TEST_P2.md` §4e.

#### P2-2-10 — P2-2 review dedup refactor — регресс

- **Цель.** Рефакторинг дедупликации не изменил поведение.
- **Предусловия.** Сборка 0.1.4; автотесты P2.
- **Шаги.** 1) Прогнать targeted unit/integration `automation:*` / `plugin automation:*`. 2) Повторить P2-2-02/P2-2-05 кратко в GUI.
- **Ожидаем.** Тесты зелёные; поведение идентично (кривые, режимы, UI).
- **Примечания.** `CHANGELOG.md` («plus the P2-2 review dedup refactor»); follow-up'ы ревью (n1/n3) — не блокеры.

### 3.15. P4 — LUFS-M, отчёт рендера, CLI, отмена, mastering render (MST-*)

**Источник:** [`MANUAL_TEST_P4.md`](MANUAL_TEST_P4.md) §§1–6 (детали и `[ ]`-чеклист — там), `CHANGELOG.md` [0.1.4]
Added/Changed («R6 mastering render and report», «GUI session/region export uses the mastering defaults»).
**Подготовка:** копия `rap-061226-nik-7` → `$TMPDIR/raw-radio-0.1.4-test/rap-p4`; бэкап settings; `jq`/`python3`.
Ключи строк: `Master_Meter*`, `Main_Export*`, `Mst_*`.

#### MST-01 — Master-метр: 5 строк, включая LUFS-M

- **Цель.** Моментальный LUFS доступен в мастере.
- **Предусловия.** Сессия открыта; микшер.
- **Шаги.** 1) Осмотреть мастер-стрип: строки `LUFS-I`, `LUFS-S`, `LUFS-M`, `TP`, `LRA` (+ `GR`). 2) Проверить RU-метку.
- **Ожидаем.** 5 строк + GR; метка `LUFS-M` одинакова в EN/RU (`Master_MeterMomentary`).
- **Примечания.** `MANUAL_TEST_P4.md` §1.

#### MST-02 — LUFS-M живые значения, `--.-`, Reset meter

- **Цель.** M реагирует быстрее S/I; на тишине не врёт.
- **Предусловия.** Играющая сессия.
- **Шаги.** 1) На `Play` сравнить динамику `LUFS-M` и `S`/`I`. 2) Пауза/тишина. 3) `Reset meter`.
- **Ожидаем.** M двигается быстрее (моментальный ~400 мс); на паузе/тишине/недоступном чтении — `--.-`; `Reset meter` сбрасывает I/S/M; M после сброса обновляется только при сигнале.
- **Примечания.** `MANUAL_TEST_P4.md` §1.

#### MST-03 — Бюджет 45 px (5×9) и регресс P3-метров

- **Цель.** Вёрстка компактных стрипов не ломается.
- **Предусловия.** Узкое окно/низкая высота; обычный и минимальный размеры.
- **Шаги.** 1) Уменьшить окно микшера до минимального. 2) Проверить блок метра на мастер-стрипе и компактных стрипах.
- **Ожидаем.** Блок метра занимает 45 px, не налезает на фейдер/лимитер; LUFS-I/S/M, TP, LRA, GR, `Reset meter`, bypass метра в офлайн-рендере работают как в P3; метр не попадает в рецепт/сцену/отчёт.
- **Примечания.** `MANUAL_TEST_P4.md` §1; `MANUAL_TEST_C4.md` §2.

#### MST-04 — Отчёт рендера: `<name>.report.json`

- **Цель.** Каждый успешный WAV-рендер пишет sidecar-отчёт.
- **Предусловия.** Копия; экспорт region/session.
- **Шаги.** 1) Выполнить экспорт в копии. 2) Осмотреть `<name>.report.json`.
- **Ожидаем.** Рядом с WAV есть `<name>.report.json` с `scope`, `region`, `scene`, `measured` (`integratedLufs`, `truePeakDb`, `samplePeakDb` из `te::LoudnessMeter`), `targets`, `masterChain` (без монитор-only плагинов), `studioVersion`, `utcDate` (UTC `…Z`).
- **Примечания.** `CHANGELOG.md` («R6 mastering render and report»); `MANUAL_TEST_P4.md` §2.

#### MST-05 — `"ok": true` и сверка с `--measure`

- **Цель.** Замер в отчёте соответствует прямому замеру.
- **Предусловия.** Успешный рендер.
- **Шаги.** 1) `jq '.ok' <name>.report.json` → `true`; проверить `measured.*` и отсутствие `measureError`. 2) `raw-radio-studio --measure <name>.wav`.
- **Ожидаем.** `ok:true`; `measured.integratedLufs`/`truePeakDb`/`samplePeakDb` заполнены; `--measure` даёт те же числа в допуске.
- **Примечания.** `MANUAL_TEST_P4.md` §2.

#### MST-06 — `masterChain[].version` и состав chain

- **Цель.** Версии плагинов в отчёте.
- **Предусловия.** Мастер-цепь: built-in + external.
- **Шаги.** 1) Экспорт. 2) Посмотреть `masterChain[]` каждого плагина.
- **Ожидаем.** У каждого плагина есть `version`: built-in — версия студии (= `studioVersion`/`--version`); external — `desc.version`, если плагин отдаёт; иначе строка `"unknown"` (не пустая); системные (`rrsMonitorLimiter`, `rrsLoudnessMeter`, `level`) в `masterChain` не попадают.
- **Примечания.** `MANUAL_TEST_P4.md` §2; `CHANGELOG.md` (`masterChain[].version`).

#### MST-07 — Фоновый замер: UI отзывчив, стадии, WAV+отчёт парой

- **Цель.** Замер не блокирует UI; файлы появляются транзакционно.
- **Предусловия.** Длинный проект (концерт).
- **Шаги.** 1) Запустить экспорт; во время рендера/замера двигать окно/кликать/смотреть статус. 2) Проверить стадии (`rendering` → `measuring` → `done`). 3) Проверить `studio/Renders/` после завершения; повторить экспорт того же имени.
- **Ожидаем.** UI отзывчив; стадии видны в прогрессе; WAV и `.report.json` появляются вместе; temp `*.part-*`/`.bak-*` не остаются; повторный экспорт заменяет старый без ошибок.
- **Примечания.** `MANUAL_TEST_P4.md` §3.

#### MST-08 — Ошибка замера: явная, не молчаливая

- **Цель.** Fail-closed отчёт с `measureError`.
- **Предусловия.** Тест-хук/искусственный сбой замера (или диагностический битый путь; если недоступно — покрыто тестом).
- **Шаги.** 1) Вызвать ошибку замера. 2) Проверить WAV и отчёт. 3) Экспорт с ошибкой замера поверх существующего отчёта.
- **Ожидаем.** WAV валиден; отчёт есть; `jq '.ok'` → `false`; `jq '.measured'` → **`null`** (JSON null, не отсутствие поля); `jq '.measureError'` → непустая строка; завершение сообщает неуспех (callback `success=false`), статус — ошибка; старый отчёт заменяется только целиком (при отмене/сбое до rename старый цел).
- **Примечания.** `MANUAL_TEST_P4.md` §4.

#### MST-09 — Cancel во время `measuring`/`rendering`, метроном

- **Цель.** Отмена безопасна в обеих фазах.
- **Предусловия.** Длинный проект; запущенный экспорт; (опц.) метроном включён.
- **Шаги.** 1) `Cancel` в фазе `measuring`. 2) `Cancel` в фазе `rendering`. 3) Повторная отмена/живой Handle. 4) Проверить метроном.
- **Ожидаем.** Temp WAV/отчёт удалены, старый файл цел, новых файлов нет, статус — отменено; UI не зависает в «рендерится»; повторная отмена не падает; после отмены можно снова запустить экспорт; метроном восстановлен, во время рендера не слышен.
- **Примечания.** `MANUAL_TEST_P4.md` §5.

#### MST-10 — CLI validation mastering-флагов

- **Цель.** Неверные комбинации — exit 2 до рендера.
- **Предусловия.** Клон; CLI.
- **Шаги.** 1) `--normalise-lufs -14` без render-флага; `--true-peak -1` без render-флага; `--plain-render` без render-флага. 2) Комбинации: `--plain-render` + `--normalise-lufs`/`--true-peak`; `--verify` + render-флаг; `--measure <f> --normalise-lufs -14`; `--list-plugins --plain-render`. 3) `--version`; `--version --true-peak -1`. 4) Значения вне диапазона: `--normalise-lufs -71`, `--true-peak -31`, `--true-peak abc`.
- **Ожидаем.** `error: --normalise-lufs need --export-session or --export-regions` (и аналоги для `--true-peak`/`--plain-render`) exit 2; конфликты — exit 2 (`--plain-render cannot be combined with --normalise-lufs/--true-peak`, `--verify cannot be combined with a render/mastering flag ...`); `--version` → 0; `--version --true-peak -1` → 2; `--list-plugins --plain-render` → 2; `--measure` + render-флаг → 2; `--normalise-lufs` вне −70…0 / `--true-peak` вне −30…0 → exit 2.
- **Примечания.** `MANUAL_TEST_P4.md` §6; `src/main.cpp`.

#### MST-11 — `--tracks` (selection в отчёте)

- **Цель.** Экспорт подмножества треков и отчёт `selection`.
- **Предусловия.** Сессия ≥2 треков; CLI.
- **Шаги.** См. EXP-08 (функциональный контракт P4-2): `--tracks 1,2` для `--export-session`/`--export-regions`, `--tracks 99`, stale-список.
- **Ожидаем.** `"selection": { "kind": "tracks", "trackNumbers": [1, 2] }`; без `--tracks` объекта нет; ошибки — exit 2/текст.
- **Примечания.** `MANUAL_TEST_P4.md` §6; выделен также в EXP-08.

#### MST-12 — Прогресс/Cancel одиночного экспорта

- **Цель.** Диалог прогресса и отмена.
- **Предусловия.** Копия; `Export WAV` (session).
- **Шаги.** 1) `Export WAV` → диалог прогресса. 2) Наблюдать стадии. 3) `Cancel` в рендере и в замере. 4) `Cancel` после завершения. 5) Ошибка рендера.
- **Ожидаем.** Стадии `Rendering WAV...` → `Measuring loudness and true peak...` (RU «Рендер WAV...» → «Измерение громкости и true-peak...»); Cancel ≤1 с, в `studio/Renders/` нет частичных/temp, старый файл цел, статус `Export cancelled`/«Экспорт отменён» (без success-тоста), метроном/плеер восстановлены; Cancel после `done` — успех; ошибка важнее отмены.
- **Примечания.** `MANUAL_TEST_P4.md` §6.

#### MST-13 — Прогресс/Cancel батча регионов

- **Цель.** Cancel останавливает батч целиком.
- **Предусловия.** 2+ региона; экспорт регионов из `Markup`.
- **Шаги.** 1) Запустить экспорт отмеченных регионов. 2) Нажать `Cancel` во время второго.
- **Ожидаем.** Следующие регионы не рендерятся; temp удалён; старые файлы/отчёты не тронуты; классификация success/cancelled/error по фактическому результату.
- **Примечания.** `MANUAL_TEST_P4.md` §6.

#### MST-14 — NFC-имена и ±1 мс

- **Цель.** Имена/отчёт в NFC; длительность в пределах кадра.
- **Предусловия.** Регион с кириллической меткой (NFD- и NFC-варианты одной метки); 48 кГц.
- **Шаги.** 1) Экспорт региона. 2) Проверить имя файла и `region`/`scene` в отчёте. 3) Сравнить `region.start`/`region.end`/`durationSeconds` с границами в `record.json`.
- **Ожидаем.** Имя и отчёт в NFC; NFD/NFC-метки — коллизия имён (`-2`); длительность совпадает в пределах ±1 мс (≤48 кадров).
- **Примечания.** `MANUAL_TEST_P4.md` §6.

#### MST-15 — RU-строки прогресса/Cancel

- **Цель.** Локализация строк P4-2.
- **Предусловия.** RU-интерфейс.
- **Шаги.** 1) Запустить экспорт/отмену.
- **Ожидаем.** «Рендер WAV...», «Измерение громкости и true-peak...», «Экспорт отменён».
- **Примечания.** `MANUAL_TEST_P4.md` §6.

#### MST-16 — Mastering render: `WavExport::Mastering` ↔ `Renderer::Parameters`

- **Цель.** Мастеринг-рендер проходит через движковые параметры.
- **Предусловия.** Копия; CLI `--open-project ... --export-session out.wav`.
- **Шаги.** 1) Экспорт без флагов. 2) С `--normalise-lufs -14 --true-peak -1.5`. 3) С `--plain-render`. 4) Проверить отчёт `targets` и громкость.
- **Ожидаем.** `targets`: `shouldNormaliseByLUFS`, `normaliseToLevelDb` (default **−13.5**), `limitTruePeak`, `truePeakCeilingDb` (default **−1.0**), `dither` off; `limitTruePeak` — gain hold-back движка, **не** лимитер (результат может быть тише цели); `ditheringEnabled` off на 24-bit (R6-9).
- **Примечания.** `CHANGELOG.md`; `MANUAL_TEST_P4.md` §6.

#### MST-17 — GUI-экспорт использует mastering-дефолты; `--plain-render` возвращает старое

- **Цель.** Дефолты GUI сменились на мастеринг-проход.
- **Предусловия.** Копия; GUI-экспорт session/region и CLI.
- **Шаги.** 1) GUI `Export WAV`/`Export region` → отчёт. 2) `--export-session <out> --plain-render` → отчёт.
- **Ожидаем.** GUI: `shouldNormaliseByLUFS:true`, `normaliseToLevelDb:-13.5`, `limitTruePeak:true`, `truePeakCeilingDb:-1.0`, `dither:false`; `--plain-render`: `shouldNormaliseByLUFS:false` (старый plain-путь); файлы различаются по громкости.
- **Примечания.** `CHANGELOG.md` Changed («GUI session/region export uses the mastering defaults (`adb74ea`)»).

### 3.16. P4-3 — reference A/B против эталона (AB-*)

**Источник:** [`MANUAL_TEST_P4.md`](MANUAL_TEST_P4.md) §§7–8, `docs/UX_AB_REFERENCE.md`, `CHANGELOG.md` [0.1.4] Added
(«Mastering P4: … the reference A/B model, streaming plugin and `MIX↔REF` panel»). Код: `AbReferencePlugin.{h,cpp}`,
`AbCrossfade.h`, `ReferenceAbPanel.{h,cpp}`, `AbReferenceUiModel.h`, 38 ключей `Ab_*`.
**Подготовка:** копии в `$W`; бэкап settings (ключ `lastDir.reference`); cm-проект (например копия
`lissa-day-041226`/`concert-2026-12-12`) и обычная студийная сессия.

#### AB-01 — A/B core: эталон read-only

- **Цель.** Загрузка эталона не меняет исходный проект.
- **Предусловия.** cm-проект с `master/*.wav` (или `mix/*.wav`), пользовательский WAV.
- **Шаги.** 1) Загрузить эталон (`Load default`/`Choose WAV...` или API). 2) Сравнить `master/`/`mix/`/`raw/` (mtime/содержимое). 3) `clearAbReference` (или `Clear`).
- **Ожидаем.** Копий в `<cm-project>`/`record` root не создано; `master/`/`mix/` не изменены; после clear состояние A/B исчезает.
- **Примечания.** `MANUAL_TEST_P4.md` §7; `A/B reference:*` (16 кейсов).

#### AB-02 — Изоляция эталона от доставки

- **Цель.** Эталон не попадает в рендер/рецепт/сцену/отчёт.
- **Предусловия.** Загруженный эталон; сессия; экспорт session/region/stems.
- **Шаги.** 1) Экспортировать при загруженном эталоне. 2) Проверить `*.report.json`, стемы, рецепт/сцену/`notes.json`, `masterChain`. 3) После экспорта посмотреть режим `MIX`/`REF`.
- **Ожидаем.** Эталона нет в рендере/стемах/`tracksToDo`/рецепте/сцене/`notes`/`masterChain`; блок `"ab"` в отчёте только при явно переданном валидном snapshot (из GUI v1 не передаётся); после экспорта режим **Mix** (`stopAbForRender`→Mix; Reference не восстанавливается).
- **Примечания.** `MANUAL_TEST_P4.md` §7.

#### AB-03 — Отказы до мутаций (core)

- **Цель.** Замер отклоняется в недопустимых состояниях мастера.
- **Предусловия.** Master muted; точки автоматизации мастера; mode≠read; запись; полная мастер-цепь.
- **Шаги.** 1) `Measure` при master mute. 2) При точках volume/pan автоматизации мастера или mode≠read. 3) При записи. 4) Загрузка эталона при полной мастер-цепи (16 пользовательских плагинов / 13+).
- **Ожидаем.** `The master is muted: unmute it before an A/B measurement.`; `Disable master volume/pan automation before an A/B measurement.`; запись/не-read — отказ; полная цепь — `master chain is full…` (fail-closed; старый 16-plugin проект открывается с warning, A/B — постоянный system-slot → 12 user slots); никаких undo/изменений.
- **Примечания.** `MANUAL_TEST_P4.md` §7/§8.

#### AB-04 — Edit lock во время замера

- **Цель.** На время A/B-замера сессия не редактируется.
- **Предусловия.** Длинный span; запущенный `Measure`.
- **Шаги.** 1) Во время замера попробовать правки (клип/маркер/автоматизация/undo/cue/submix/bypass/makeup/метроном). 2) Проверить autosave/save. 3) Отмена/прогресс.
- **Ожидаем.** Мутации отклоняются `Cannot modify the session while an A/B measurement is running.` (`lastError` совпадает); разрешены `cancelAbMeasurement`/`close`/A-B-управление/const getters/`setSelectionSeconds`/`clearSelection`/`setAutosaveIntervalSeconds`/`setPresetDirectory`; autosave/save пропускаются; отмена/прогресс ≤1 с (кроме длинного прохода `measureFile`); temp-файлы не остаются.
- **Примечания.** `MANUAL_TEST_P4.md` §7.

#### AB-05 — UI: бар 56 px и раскладка

- **Цель.** Панель A/B встроена без поломки микшера.
- **Предусловия.** Студийная сессия с ≥1 треком; окно 1100×820; затем концертная RECORDING-сессия и сессия без треков.
- **Шаги.** 1) Осмотреть бар над микшером; размеры микшера/мастер-стрипа/пресеты/линейки. 2) Проверить скрытие в concert recording / без треков. 3) Растянуть окно, длинное имя файла.
- **Ожидаем.** Бар 56 px (`A/B`, provenance/контролы/строки); микшер 220 px, мастер-стрип (LUFS-I/S/M/TP/LRA, фейдер), компактные стрипы, пресеты и линейка не изменились; в concert recording и без треков бар скрыт; длинное имя с `...`; ничего не обрезано/не наложено; бар тянется.
- **Примечания.** `MANUAL_TEST_P4.md` §8.

#### AB-06 — Пустое состояние и `Load default` (cm-эталон, provenance)

- **Цель.** Загрузка эталона по умолчанию из cm-проекта.
- **Предусловия.** Новая сессия; обычная `.tracktionedit`-сессия; копия cm-проекта.
- **Шаги.** 1) Новая сессия → осмотреть `[A/B]`, row 2, кнопки. 2) В обычной сессии нажать `Load default`. 3) В cm-проекте `Load default` (с пустым/непустым `master/`). 4) Проверить `<cm-project>`.
- **Ожидаем.** `No reference loaded…`, `[Load default] [Choose WAV...]`; в обычной сессии `Load default` серый с тултипом `Open a concert-master session…`; в cm-проекте — свежий `master/*.wav` (или `mix/*.wav`, если `master/` пуст); чип источника `master`/`mix`, имя, `48 kHz / 2 ch / <длительность> / <дата> UTC`; статус `Reference: <name>`; копий в `<cm-project>` нет, `master/`/`mix/` не изменены.
- **Примечания.** `MANUAL_TEST_P4.md` §8.

#### AB-07 — Выбор WAV, ошибки загрузки, loader failure, полная цепь

- **Цель.** Крайние случаи загрузки эталона.
- **Предусловия.** Валидный WAV; битый/пустой файл; `lastDir.reference`; полная мастер-цепь.
- **Шаги.** 1) `Choose WAV...` (`*.wav` в каталоге последнего выбора). 2) Выбрать битый/пустой. 3) Удалить/переименовать загруженный эталон → воспроизведение/ожидание. 4) Полная цепь → загрузка. 5) `Clear`.
- **Ожидаем.** Валидный: чип `WAV`, provenance обновлён, сравнение сброшено, режим `MIX`; битый: row 2/статус `Reference error: …`, сессия не сломана; loader failure: бейдж красный, row 2 с путём, `Clear`/`Load default`/`WAV...` работают; полная цепь — EN `master chain is full…`; `Clear` — пустое состояние.
- **Примечания.** `MANUAL_TEST_P4.md` §8.

#### AB-08 — `MIX`↔`REF` без щелчка и клавиша `T`

- **Цель.** Переключение в реальном времени без артефактов.
- **Предусловия.** Играющий транспорт; загруженный эталон; наушники.
- **Шаги.** 1) Кликать `MIX`/`REF` (и `T`) при play. 2) Проверить `REF`-сегмент. 3) Проверить `T` в поле переименования/поиска, piano roll, редакторе плагина, без эталона. 4) После экспорта.
- **Ожидаем.** Тот же музыкальный момент, без щелчка/разрыва (ручная проверка на устройстве); при `REF` активен сегмент `REF`; `T` не срабатывает при фокусе в тексте/piano roll/редакторе; без эталона `T` ничего не делает; после экспорта режим `MIX` (эталон остаётся загружен).
- **Примечания.** `MANUAL_TEST_P4.md` §8.

#### AB-09 — Span `Session`/`Selection`

- **Цель.** Замер по всему сеансу или по выделению.
- **Предусловия.** Сессия; эталон.
- **Шаги.** 1) Без выделения — осмотреть span. 2) `Shift`-протяжка по линейке. 3) Снять выделение. 4) Сменить выделение после замера.
- **Ожидаем.** По умолчанию активен `Session`; с выделением — `Selection` (чип `Session` можно закрепить); без выделения `Selection` серый; замер на выделении даёт span = выделению; после смены выделения старый результат показывает прежний span/scope до нового `Measure`.
- **Примечания.** `MANUAL_TEST_P4.md` §8.

#### AB-10 — Замер happy path: прогресс, результаты, допуски

- **Цель.** Замер выдаёт корректные числа и не мусорит файлами.
- **Предусловия.** Эталон; регион/сессия.
- **Шаги.** 1) `Measure` → наблюдать `Measuring … N%`, `Cancel`. 2) После завершения осмотреть row 2/row 3/статус. 3) Сверить с мастер-метром/отчётом/независимым замером. 4) Проверить `$TMPDIR` и `studio/Renders/`.
- **Ожидаем.** `Measuring … N%`; `Cancel` активен, остальные чипы серые; транспорт/правки/сохранение/панели недоступны; итог: `Reference … LUFS / … dBTP   Mix … LUFS / … dBTP   Span … (scope)`, `Mix - Reference: … LUFS … dBTP   Matched gain … dB` (gain ≤ 0), статус `A/B measured: …`; совпадение в пределах ±0.3 LU и TP ≤ потолка эталона (NFR-MM-5); временных `raw-radio-studio-ab-*.wav` и файлов в `Renders` нет.
- **Примечания.** `MANUAL_TEST_P4.md` §8.

#### AB-11 — Отмена замера

- **Цель.** Cancel корректен и не портит предыдущий результат.
- **Предусловия.** Идущий замер; предыдущее валидное сравнение (если было).
- **Шаги.** 1) `Cancel` → наблюдать `Cancelling...`. 2) Проверить статус/разблокировку. 3) Повторно кликнуть `Cancel`.
- **Ожидаем.** `Cancelling...` → `A/B measurement cancelled.` (не ошибка); Edit разблокирован, транспорт/правки работают; предыдущее сравнение цело; повторный клик невозможен; temp не остался.
- **Примечания.** `MANUAL_TEST_P4.md` §8.

#### AB-12 — Отказы в UI с EN-текстом ошибки

- **Цель.** Сообщения об отказах видны в панели/статусе.
- **Предусловия.** Замьюченный мастер; точки автоматизации мастера / mode≠read; запись.
- **Шаги.** 1) Замьютить мастер → `Measure`. 2) Снять mute; добавить точки автоматизации/сменить режим → `Measure`. 3) Проверить undo-стек и настройки.
- **Ожидаем.** `A/B measurement failed: The master is muted: unmute it before an A/B measurement.`; `Disable master volume/pan automation before an A/B measurement.`; точки/режим не тронуты; после отказа нет undo/изменений сессии.
- **Примечания.** `MANUAL_TEST_P4.md` §8; в RU-UI эти EN-ошибки локализуются на границе (см. I18N-07, `Ab_Failed`/`Ab_LoadFailed`).

#### AB-13 — Чужой экспорт блокирует A/B-контролы

- **Цель.** Экспорт и A/B не пересекаются.
- **Предусловия.** Запущенный `Export WAV`/регион/стемы; загруженный эталон.
- **Шаги.** 1) Во время рендера кликнуть A/B-контролы/`T`. 2) Тултип контролов. 3) После экспорта.
- **Ожидаем.** Все A/B-контролы серые, не кликаются; тултип `Offline render in progress - editing locked`; значения видны; `T` не переключает; после экспорта эталон на месте, режим `MIX`.
- **Примечания.** `MANUAL_TEST_P4.md` §8; EXP-11.

#### AB-14 — Изоляция и персистентность в UI

- **Цель.** Эталон не сохраняется в проект.
- **Предусловия.** Замер и экспорт выполнены.
- **Шаги.** 1) Проверить `studio/Renders/`, стемы, рецепт/сцену/`notes.json`, `masterChain` отчёта. 2) Закрыть и заново открыть сессию. 3) Поискать пути эталона в проекте/настройках.
- **Ожидаем.** Эталона нигде нет; `"ab"` в отчёте нет; после reopen бар пустой, режим `MIX`, сравнения нет; в файле проекта/настройках нет путей эталона (кроме `lastDir.reference`).
- **Примечания.** `MANUAL_TEST_P4.md` §8.

#### AB-15 — RU-интерфейс панели A/B

- **Цель.** Локализация 38 ключей `Ab_*`.
- **Предусловия.** Settings → Язык → Русский, перезапуск.
- **Шаги.** 1) Осмотреть бар: `[МИКС][ЭТАЛОН]`, `[Сеанс][Регион]`, `[Замерить]`, `[Убрать]`, `[Эталон cm]`, `[WAV...]`/`[Выбрать WAV...]`, строки `Эталон … / Микс … / Диапазон …`, `Микс - эталон: … Подстройка …`, meta `кГц/кан.`.
- **Ожидаем.** Всё переведено; на 1100×820 ничего не вылезает и не «половинится»; тултипы укладываются; ошибки движка локализуются на границе (P0.5b, `a922bbe`+ — в 0.1.4 есть).
- **Примечания.** `MANUAL_TEST_P4.md` §8; I18N-07.

#### AB-16 — Регресс UI после A/B-панели

- **Цель.** Панель не ломает остальной UI.
- **Предусловия.** Студийная сессия; бар A/B активен.
- **Шаги.** 1) Микшер/мастер-метр/лейны/автоматизация/FX/Markup/Inputs. 2) Хоткеи `Space/R/A/T/S/D/L/F/Home/±/Z/Cmd+Z/Delete`. 3) Клик по бару (фокус аранжировки). 4) Смена вкладок Mixer↔Inputs.
- **Ожидаем.** Всё работает; хоткеи не конфликтуют; фокус аранжировки не сбивается; бар не двигается (не-концертная сессия).
- **Примечания.** `MANUAL_TEST_P4.md` §8.

#### AB-17 — Read-only сессия `lissa-day-041226`

- **Цель.** Проверка A/B на реальном cm-проекте без изменения оригинала.
- **Предусловия.** Копия `~/concerts/lissa-day-041226`; эталон cm; регион «Нико - трек 1».
- **Шаги.** 1) Открыть копию. 2) `Load default` (эталон cm `-13.6 LUFS / -1.9 dBTP`). 3) `Measure` на регионе «Нико - трек 1». 4) `MIX↔REF`. 5) Проверить оригинал.
- **Ожидаем.** Замер/переключение работают; в оригинале `record.json`/`audiofiles/`/`studio/` не изменены (read-only контракт R1); временных файлов нет.
- **Примечания.** `MANUAL_TEST_P4.md` §8.

### 3.17. P4-4 — Mastering settings: per-session цели и диалог (MSET-*)

**Источник:** [`MANUAL_TEST_P4.md`](MANUAL_TEST_P4.md) §9, `docs/UX_MASTERING_SETTINGS.md`, `CHANGELOG.md` [0.1.4]
Added («Mastering P4: … per-session mastering targets with a settings dialog»). Код: `MasteringTargets.h`,
`MasteringSettingsModel.h`, `MasteringSettingsDialog.{h,cpp}`, свойство Edit `rrsMasteringTargets`, 28 ключей `Mst_*`.

#### MSET-01 — Точки входа: кнопка `Mastering` в тулбаре и пункт меню региона

- **Цель.** Диалог доступен из тулбара и Markup.
- **Предусловия.** Сессия открыта / не открыта; окно 1100×820.
- **Шаги.** 1) Осмотреть тулбар после `Stems`: кнопка `Mastering` (тултип `Mastering settings: LUFS target and true-peak ceiling`). 2) Меню экспорта региона в `Markup` → `Mastering settings...`. 3) Проверить без сессии.
- **Ожидаем.** Кнопка/пункт на месте; без сессии серые; тулбар не разъехался (столько же рядов, ничего не обрезано).
- **Примечания.** `MANUAL_TEST_P4.md` §9.

#### MSET-02 — Диалог по умолчанию

- **Цель.** Значения по умолчанию и модальность.
- **Предусловия.** Сессия без `rrsMasteringTargets`.
- **Шаги.** 1) Открыть `Mastering settings`. 2) Осмотреть: 440×330, нативная title bar, `Normalise by LUFS`, `Target (LUFS) = -13.5`, `Limit true peak`, `Ceiling (dBTP) = -1.0`, строка `Dither: off (24-bit)` без галки/тумблера, caveat про «hold-back, not a brickwall limiter» и «CLI flags override», кнопки `Reset to defaults`/`Cancel`/`OK`. 3) Попробовать экспорт/транспорт при открытом диалоге. 4) `Esc`.
- **Ожидаем.** Всё как описано; главное окно недоступно (модально); `Esc` = `Cancel` (ничего не изменилось).
- **Примечания.** `MANUAL_TEST_P4.md` §9.

#### MSET-03 — Изменение цели → экспорт → `targets` в отчёте

- **Цель.** Per-session цели пишутся в отчёт.
- **Предусловия.** Копия; сессия.
- **Шаги.** 1) `Target` `-14.0`, `Ceiling` `-1.5`, `OK` → статус `Mastering: normalise -14.0 LUFS, ceiling -1.5 dBTP`. 2) `Export WAV` (сессия) и `Export region` (выделение). 3) Прочитать `targets` в `<name>.report.json`.
- **Ожидаем.** `shouldNormaliseByLUFS: true`, `normaliseToLevelDb: -14`, `limitTruePeak: true`, `truePeakCeilingDb: -1.5`, `dither: false`; `measured.integratedLufs` — фактическое (может быть тише цели — hold-back, не баг); прогресс/Cancel как в MST-12.
- **Примечания.** `MANUAL_TEST_P4.md` §9.

#### MSET-04 — Микс региона из Markup; стемы/raw-multitrack не меняются

- **Цель.** Цели применяются к mix-рендеру региона, но не к стемам.
- **Предусловия.** Тот же target.
- **Шаги.** 1) `Export mix` региона из `Markup`. 2) `Export stems...`/`Export multitrack...` региона.
- **Ожидаем.** `targets` в отчёте региона те же; стемы/raw-multitrack — pre-master/raw, цели не меняют поведение и новых `targets` сверх прежнего контракта не приобретают.
- **Примечания.** `MANUAL_TEST_P4.md` §9.

#### MSET-05 — Plain render: снятие `Normalise by LUFS` / `Limit true peak`

- **Цель.** Отключение нормализации/потолка.
- **Предусловия.** Диалог; сессия.
- **Шаги.** 1) Снять `Normalise by LUFS`. 2) `OK` → статус; экспорт → отчёт. 3) Включить обратно (значения на месте). 4) Снять `Limit true peak` при включённой нормализации → `OK` → статус → отчёт.
- **Ожидаем.** Поля target/ceiling серые; сообщение `Normalise is off: plain render (no loudness or true-peak processing).`; `Limit true peak` видна (dim); `OK` → `Mastering: plain render (normalise off)`; `shouldNormaliseByLUFS:false`, `dither:false`; обратно — активны; без пик-потолка — `Mastering: normalise -14.0 LUFS, no true-peak ceiling`, `limitTruePeak:false`.
- **Примечания.** `MANUAL_TEST_P4.md` §9.

#### MSET-06 — Валидация полей `Target`/`Ceiling`

- **Цель.** Некорректный ввод отклоняется без сохранения.
- **Предусловия.** Диалог.
- **Шаги.** 1) `Target`: `-75`, `0.5`, `abc`, пусто, `-14,`, `nan` → `OK`/`Enter`. 2) `-70`, `0`, `-14,5` (запятая). 3) `Ceiling`: `-31`, `1`, `abc` → `OK`. 4) Закрыть/открыть диалог.
- **Ожидаем.** `Enter a target from -70.0 to 0.0 LUFS.` (красным), фокус в поле, диалог открыт; допустимые принимаются (`-70.0`, `0.0`, `-14.5`); `Enter a ceiling from -30.0 to 0.0 dBTP.`; ни один невалидный ввод не сохранён; undo-шагов и `save()` нет.
- **Примечания.** `MANUAL_TEST_P4.md` §9.

#### MSET-07 — Reset to defaults, Cancel, повторный `OK` без правок

- **Цель.** Сброс и no-op.
- **Предусловия.** Изменённые значения.
- **Шаги.** 1) `Reset to defaults` → `-13.5`/`-1.0`, обе галки on, ошибка очищена. 2) `Cancel` → сессия не изменилась. 3) `Reset` + `OK` → статус/отчёт с дефолтами. 4) Повторный `OK` без правок.
- **Ожидаем.** Сброс к дефолтам; `Cancel` без изменений; `OK` с дефолтами пишет их; повторный `OK` — no-op (нет лишнего undo/статуса).
- **Примечания.** `MANUAL_TEST_P4.md` §9.

#### MSET-08 — Save/reopen, undo, `New`

- **Цель.** Цели живут в Edit и откатываются undo.
- **Предусловия.** Сессия копия; бэкап settings.
- **Шаги.** 1) Задать `-15.0`/`-2.0`, `OK`, `Save`; закрыть/открыть. 2) `grep rrsMasteringTargets` по `.tracktionedit`, `notes.json`, `studio/`, `raw-radio-studio.settings`. 3) `Cmd+Z` после `OK`; `Cmd+Shift+Z`. 4) `New` сессия.
- **Ожидаем.** Диалог показывает `-15.0`/`-2.0`, экспорт пишет в `targets`; в `.tracktionedit` корневое свойство `rrsMasteringTargets` с JSON (5 ключей, `dither:false`), в `notes.json`/рецепте/сцене/settings его нет; `Cmd+Z` возвращает targets, `Cmd+Shift+Z` — новые; `New` — дефолт.
- **Примечания.** `MANUAL_TEST_P4.md` §9.

#### MSET-09 — Битое/частичное свойство `rrsMasteringTargets`

- **Цель.** Устойчивость к повреждённому JSON.
- **Предусловия.** Копия `.tracktionedit` с испорченным свойством (обрезать JSON; `"dither": true`; `"normaliseToLevelDb": 50`; убрать ключ).
- **Шаги.** 1) Открыть сессию. 2) Открыть диалог. 3) Экспортировать.
- **Ожидаем.** Сессия открывается; для битого/вне диапазона поля — дефолт (остальные как валидны); `dither` в отчёте всегда `false`; экспорт не падает.
- **Примечания.** `MANUAL_TEST_P4.md` §9.

#### MSET-10 — Disabled во время экспорта/замера A/B

- **Цель.** Нельзя менять цели во время рендера/замера.
- **Предусловия.** Длинный `Export WAV`/экспорт региона/стемы; замер A/B.
- **Шаги.** 1) Во время рендера осмотреть кнопку `Mastering` и пункт меню `Mastering settings...`. 2) Запустить `Measure` A/B — проверить кнопку; `T`/транспорт. 3) При возможности вызвать `setMasteringTargets` во время замера (API).
- **Ожидаем.** Кнопка серая весь рендер; пункт меню серый при `renderingRegion`; после завершения снова активна, цели не потеряны; при замере A/B кнопка серая; `T`/транспорт не трогают targets; отказ с EN-текстом, сессия и undo не тронуты.
- **Примечания.** `MANUAL_TEST_P4.md` §9.

#### MSET-11 — CLI override: CLI > session > defaults

- **Цель.** Приоритет источников целей.
- **Предусловия.** Копия с `-15.0`/`-2.0`; CLI.
- **Шаги.** 1) `--open-project <session> --export-session out.wav` → `targets` `-15`/`-2`. 2) `--normalise-lufs -12 --true-peak -0.5` → `-12`/`-0.5`; проверить сессию. 3) `--plain-render`. 4) Без `--open-project` (если допускается) → дефолт. 5) `--plain-render` + `--normalise-lufs`; `--normalise-lufs -71`/`--true-peak -31`/`--true-peak abc`.
- **Ожидаем.** Приоритет CLI > session > defaults; сессия после CLI-рендеров не перезаписана (mtime/sha); конфликты и диапазоны — exit 2.
- **Примечания.** `MANUAL_TEST_P4.md` §9.

#### MSET-12 — Отчёт без ломания P4-1/P4-2

- **Цель.** Поля отчёта сохранены.
- **Предусловия.** Отчёты session/region/`--tracks`/ошибки замера.
- **Шаги.** 1) Сравнить набор полей отчётов.
- **Ожидаем.** `ok`, `measured`, `measureError`, `masterChain[].version`, `studioVersion`, `utcDate`, `scene`, `selection` (при `--tracks`), `ab` (отсутствует из GUI) — как до P4-4; `targets.dither` всегда `false`.
- **Примечания.** `MANUAL_TEST_P4.md` §9.

#### MSET-13 — RU-интерфейс мастеринг-настроек

- **Цель.** Локализация 28 ключей `Mst_*`.
- **Предусловия.** RU-режим, перезапуск.
- **Шаги.** 1) Тултип/пункт меню/диалог/статусы.
- **Ожидаем.** Тултип `Настройки мастеринга: цель LUFS и потолок true-peak`, пункт `Настройки мастеринга...`, `Нормализация по LUFS`, `Цель (LUFS)`, `Ограничить true-peak`, `Потолок (dBTP)`, `Дизеринг: выкл (24 бит)`, caveat/`Хранится в сессии…`, кнопки `Сбросить к умолчанию` / `Отмена` / `ОК`, статусы `Мастеринг: …`; в 440×330 ничего не обрезается; ошибки `{error}` по-русски (P0.5b).
- **Примечания.** `MANUAL_TEST_P4.md` §9.

#### MSET-14 — Регресс P4-4

- **Цель.** Ничего не сломано.
- **Предусловия.** Сессия.
- **Шаги.** 1) Экспорт сессии/региона/стемов, Cancel, замер A/B и панель A/B, микшер/мастер-метр, Markup-меню, Settings. 2) CLI `--open-project`/`--export-regions`/`--tracks`/`--measure`/`--verify`. 3) Хоткеи (`M`/`T` и т.д.).
- **Ожидаем.** Всё работает; `Settings` (`Common_Settings`) не содержит mastering; хоткеи не заняты конфликтно.
- **Примечания.** `MANUAL_TEST_P4.md` §9.

### 3.18. P5 — моно-проверка и плагины ширины (P5-*, MONO-*)

**Источник:** [`MANUAL_TEST_P5.md`](MANUAL_TEST_P5.md) §§1–6, [`MONO_CHECK.md`](MONO_CHECK.md), `docs/adr/0006-stereo-spread-and-own-plugins.md`,
`CHANGELOG.md` [0.1.4] Added («P5-0 / P5-3.1 mono check»; P5-1 on-site, P5-2 собственный плагин). Код: `src/studio/MonoSum.h`,
`WavExport::{Measurements, measureFile, measureFileControlled}`. **Безопасность:** копии в `$TMPDIR/raw-radio-0.1.4-test/`;
студия плагины **не бандлит** (NFR-L-5) — только пользователь ставит в каталоги ОС.

#### P5-01 — P5-0: документация (ADR 0006, `MONO_CHECK.md`, статусы)

- **Цель.** Контракт P5 зафиксирован в доках, кода нет.
- **Предусловия.** Клон репо.
- **Шаги.** 1) Открыть `docs/adr/0006-stereo-spread-and-own-plugins.md` (статус **Accepted**), `docs/MONO_CHECK.md` (поля `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu`, свёртка `0.5*(L+R)`, интерпретация, NG9), `PLAN_STUDIO_LEVEL.md` §5.5, `EPIC9_GAPS.md` §5.6. 2) Проверить, что `src/`, `tests/`, `CMakeLists.txt`, `NOTICE`/`LICENSES`/`DEPENDENCIES` P5-0 не меняли (по git log).
- **Ожидаем.** ADR Accepted, документы на месте, статусы согласованы; P5-0 — docs-only.
- **Примечания.** `MANUAL_TEST_P5.md` §1.

#### P5-02 — P5-1: внешний плагин — установка, скан, вставка

- **Цель.** Внешний кандидат (не бандлится) виден и хостится.
- **Предусловия.** Плагин установлен пользователем из официального источника (`x42-dpl`/`LSP Limiter` — кандидаты `PLUGIN_SET.md` §4, **не утверждены**).
- **Шаги.** 1) Проверить отсутствие бинарников в репо/`NOTICE`/`LICENSES`/`DEPENDENCIES`/dmg. 2) `--list-plugins`/скан в GUI — identity `vendor | name | format`, повторный скан идемпотентен. 3) Вставить на трек (в т.ч. моно), return-шину, мастер; открыть FX/редактор (LV2 — по возможностям).
- **Ожидаем.** Плагин в списке, хост не падает; вставка на все три scope работает; редактор LV2 в GUI — pending (не дефект).
- **Примечания.** `MANUAL_TEST_P5.md` §2; on-site факты (105 + macOS scan) — `PLUGIN_SET.md` §4.

#### P5-03 — P5-1: state в сцену/рецепт ≤ 2 MiB, verify, рендер

- **Цель.** Внешний плагин сохраняется и воспроизводится.
- **Предусловия.** Плагин в мастер-цепи/на треке; копия.
- **Шаги.** 1) Вставить, изменить параметры; `Store current mix as scene`; проверить размер `state` (base64) ≤ 2 MiB. 2) Reopen/apply recipe → повторный рендер/замер. 3) `--verify`. 4) Рендер с плагином (цель ceiling/TP).
- **Ожидаем.** State в сцене/рецепте ≤ 2 MiB, reopen/apply восстанавливает состояние и даёт идентичный рендер; `--verify` `ok:true`; лимитер-кандидат держит потолок (on-site: x42 TP ON −0.981 dBTP при threshold −1; LSP `ovs=22, boost=0` −1.000 dBTP; `ffmpeg ebur128` и end-to-end −13.5 LUFS — pending).
- **Примечания.** `MANUAL_TEST_P5.md` §2.

#### P5-04 — P5-1: автоматизация параметров и моно-совместимость; вердикт кандидата

- **Цель.** Кандидат проверен на автоматизацию и моно.
- **Предусловия.** Automatable-параметр плагина; `--measure`.
- **Шаги.** 1) Параметры видны в P2-2 UI (`FX ▾`/лейн/`ParamRow`); write-on-move по правилам (master — read-only). 2) `--measure` рендера (MONO-04/05) + ручная моно-прослушка. 3) Записать вердикт в `PLUGIN_SET.md` §4 с датой/платформой/версией.
- **Ожидаем.** Автоматизация работает; моно-сумма не схлопывается (приемлемый `deltaStereoMonoLu`); вердикт кандидата — pending у владельца (кандидаты **не утверждены**).
- **Примечания.** `MANUAL_TEST_P5.md` §2.

#### P5-05 — P5-2: собственный плагин (отдельный репозиторий)

- **Цель.** Плагин ширины существует отдельно и не бандлится.
- **Предусловия.** Локальный репозиторий `raw-radio-studio-stereo` (`543f279`).
- **Шаги.** 1) Проверить: AGPLv3, свой `NOTICE`/`DEPENDENCIES`/`LICENSES`, `NOTICE`/`LICENSES`/`DEPENDENCIES` студии не изменены; в установщик/dmg студии плагин не входит. 2) Собрать/установить VST3/AU в `~/Library/Audio/Plug-Ins/{VST3,Components}` вручную; скан студии видит его.
- **Ожидаем.** Локальная сборка/тесты macOS есть (`rrs_stereo_tests` 16 cases / 119 329 assertions; VST3 ~9.9 MB, AU ~9.6 MB); remote/push/тег и Linux x86_64 — **pending** у владельца; установка в студию — вручную (pending).
- **Примечания.** `MANUAL_TEST_P5.md` §3.

#### P5-06 — P5-2: параметры, mono-safe, state

- **Цель.** Параметры плагина устойчивы к моно-свёртке.
- **Предусловия.** Плагин установлен вручную (или его unit-тесты).
- **Шаги.** 1) Вставить на трек (вкл. моно), return-шину, мастер; проверить параметры `width`, `delay`, `decay`, `mono_compatibility`, `mix`, `low_cut` (и `bypass`). 2) Stable IDs переживают reopen. 3) `--measure` + ручная моно-прослушка; state round-trip ≤ 2 MiB.
- **Ожидаем.** Дефолты/крайние значения не схлопывают моно-сумму (unit: Δ<0.05 дБ, `width=0` → моно по центру, `mix=0`/bypass bit-exact); `--measure` даёт приемлемый `deltaStereoMonoLu`; state переживает reopen/сцену.
- **Примечания.** `MANUAL_TEST_P5.md` §3; факт-блок P5-2.

#### P5-07 — P5-3.2/3.4: интеграция в микс-флоу

- **Цель.** Widen-плагин встраивается в существующие механизмы.
- **Предусловия.** Внешний/свой widen-плагин; сессия-копия.
- **Шаги.** 1) Вставить на трек (вкл. моно), return-шину, мастер; bypass/сцены v3 exact. 2) State в сцене v2/v3 и рецепте (≤ 2 MiB); существующие сцены не переписываются. 3) `MIXING_GUIDE.md` §6.1.
- **Ожидаем.** Вставка работает; сцены/рецепт несут state; гайд описывает параметры, моно-проверку через `--measure` и «как не делать»; интеграционная приёмка P5-3.4 — pending.
- **Примечания.** `MANUAL_TEST_P5.md` §5.

#### P5-08 — P5-4: приёмка/сборка (pending)

- **Цель.** Формальный чек-лист приёмки P5.
- **Предусловия.** Кандидат сборки.
- **Шаги.** 1) Гейты: ревью/ASan `ctest` 12/12 на Linux-105/локальный смоук/`--i18n` OK/`add_test = 12` (не растёт). 2) Hosting smoke (скан/state/bypass/exact-сцены/`--verify`/рендер). 3) Установка новой dmg — только по отдельному решению владельца; sha/дата — в handoff. 4) Заполненные `[5-1]`–`[5-3]` и вердикты в `PLUGIN_SET.md` §4.
- **Ожидаем.** Все пункты **pending** до решения владельца; заполнять по фактам, без выдуманных sha/версий.
- **Примечания.** `MANUAL_TEST_P5.md` §6.

#### MONO-01 — Моно-проверка: поля `--measure`

- **Цель.** CLI печатает три аддитивных поля.
- **Предусловия.** Любой стерео WAV; клон.
- **Шаги.** 1) `raw-radio-studio --measure <stereo.wav>`. 2) Проверить JSON: существующие поля + `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu`. 3) `--measure` невалидного/отсутствующего файла.
- **Ожидаем.** Поля есть; `delta = monoSumIntegratedLufs − integratedLufs`; существующие поля/exit codes не изменились; невалидный файл → `error:` в stderr, exit 1, JSON не печатается.
- **Примечания.** `MANUAL_TEST_P5.md` §4; `MONO_CHECK.md`.

#### MONO-02 — Моно-проверка: поля в `*.report.json`

- **Цель.** Отчёт содержит те же три поля.
- **Предусловия.** Успешный рендер; ошибка замера.
- **Шаги.** 1) Экспорт → `jq '.measured' <name>.report.json`. 2) Ошибка замера.
- **Ожидаем.** `measured` содержит `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu`; остальные поля как раньше; при ошибке `ok:false`, `measured:null`, `measureError` (новых ключей нет).
- **Примечания.** `MANUAL_TEST_P5.md` §4.

#### MONO-03 — Correlated / моно-файл

- **Цель.** Базовая арифметика на коррелированном и моно-миксе.
- **Предусловия.** `<mono.wav>` (1 канал); стерео-рендер моно-сигнала или стерео с L=R.
- **Шаги.** 1) `--measure <mono.wav>`. 2) `--measure` стерео (L=R или рендер моно в стерео).
- **Ожидаем.** Моно-файл: `monoSumIntegratedLufs == integratedLufs`, `monoSumTruePeakDb == truePeakDb`, `deltaStereoMonoLu == 0`; стерео L=R: `delta ≈ 0`, TP моно-суммы ≈ `truePeakDb` (ориентир из факт-блока: `delta = 0.0`, `monoSum = −6.7036`, TP `−6.0206`).
- **Примечания.** `MANUAL_TEST_P5.md` §4; `MONO_CHECK.md` §5.

#### MONO-04 — Wide / anti-phase / hard-pan ориентиры

- **Цель.** Отличить нормальное широкое стерео от коллапса.
- **Предусловия.** Синтетика или widen-плагин; копия рендера.
- **Шаги.** 1) Широкое некоррелированное стерео (напр. L 440 / R 660) → `--measure`. 2) Антифаза (`L=−R`) → `--measure`. 3) Hard-panned (сигнал только в одном канале).
- **Ожидаем.** Wide: `delta ≈ −3 LU` (`−3.0104`, `monoSum −9.6367` при стерео `−6.6263`); антифаза: `monoSum → floor −100`, `monoSumTruePeakDb −100`, `delta` десятки LU (`−93.2964`); hard-pan: `delta ≈ −3.01 LU` — **не путать с коллапсом**.
- **Примечания.** `MANUAL_TEST_P5.md` §4; порог — ориентир, **не авто-гейт**.

#### MONO-05 — Дельта на widen-плагине; on-site факт

- **Цель.** Проверка моно-совместимости плагина ширины в миксе.
- **Предусловия.** Трек/мастер с widen-плагином (`P5-02`/`P5-06`) или hard-pan.
- **Шаги.** 1) Рендер с widen-плагином. 2) `--measure`: сравнить `deltaStereoMonoLu` и TP моно-суммы со стерео. 3) При падении LUFS-I/росте TP (ориентир ≈ −1…−2 LU и хуже, если не объясняется панорамой) — уменьшить `width`/`delay` / mono-compat.
- **Ожидаем.** Ориентир, не приговор; on-site (x42-dpl, L=R): `monoSumIntegratedLufs == integratedLufs`, `monoSumTruePeakDb == truePeakDb`, `deltaStereoMonoLu = 0.000` — схлопывания нет; вердикт — в `PLUGIN_SET.md` §4.
- **Примечания.** `MANUAL_TEST_P5.md` §4.

#### MONO-06 — Свёртка `0.5*(L+R)` и dual-mono (справочно)

- **Цель.** Контракт алгоритма: свёрнутое моно дублируется в L/R для 2-канального метра.
- **Предусловия.** Клон; тестовый бинарь.
- **Шаги.** 1) Прогнать unit `mono check: fold-down arithmetic and stereo/mono delta` и integration `mono check: engine meter on folded mono and delta contract`. 2) Проверить: моно-файл — второй метр не нужен (поля копируются, `delta = 0`); `>2` каналов — сворачиваются только первые L/R; тишина → `−100/−100`, `delta = 0`.
- **Ожидаем.** Тесты зелёные; контракт `MONO_CHECK.md` соблюдён (dual-mono, `foldGain = 0.5f`, неконечное → 0).
- **Примечания.** `MANUAL_TEST_P5.md` §4; `MANUAL_TEST_P5.md` §7.

#### MONO-07 — Ручная моно-прослушка и «как не делать»

- **Цель.** Слуховая проверка после моно-суммы.
- **Предусловия.** Наушники; DAW/монитор с моно-переключателем (или pan в центр/fold-down L+R).
- **Шаги.** 1) Прослушать микс в моно. 2) Проверить, что ширина не применена к низам/бочке. 3) Сверить с `MIXING_GUIDE.md` §6.1 («как не делать»: Haas без моно-проверки; ширина на низах; фиксированная задержка без проверки гребенчатой фильтрации; шина-wet без контроля суммы).
- **Ожидаем.** Нет гребёнки/исчезновения сигнала; руководство объясняет ограничения.
- **Примечания.** `MANUAL_TEST_P5.md` §4.

#### MONO-08 — UI-контрола нет (ожидаемо); ограничения интерпретации

- **Цель.** Не считать отсутствие кнопки дефектом.
- **Предусловия.** Приложение 0.1.4.
- **Шаги.** 1) Поискать в UI кнопку «Mono check»/тумблер моно-монитора; проверить отсутствие новых i18n-ключей P5-3.1 (0 ключей).
- **Ожидаем.** Контрола нет (решение (c), NG9 — только движковый метр); абсолютные LUFS моно-файла и dual-mono напрямую не сравнивать (~3 LU разницы); Windows-ветка не проверялась; follow-up'ы m1/m2 — не блокеры.
- **Примечания.** `MANUAL_TEST_P5.md` §4.

### 3.19. Concert-prep: Open, фейдеры 0.1 дБ, моно-VU (PREP-*)

**Источник:** [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md) §§1–3. Код: `ConcertRecordDialog`,
`FaderDragMath.h`, `MixerMeterModel.h`, `Session::{beginConcertRecording, record, endConcertRecording}`,
`ConcertRecording.cpp`. **Безопасность:** только `$W` (`$TMPDIR/raw-radio-0.1.4-test/...`), боевой
`~/concerts/*` и новый концерт не трогать. Нужно аудиоустройство с ≥2 входами.

#### PREP-01 — Диалог: кнопки `[Open] [Record] [Cancel]` и disabled-условия

- **Цель.** Подготовка сессии без старта записи.
- **Предусловия.** Открыть «Record a concert session» (`Concert` → `Record a concert session...`).
- **Шаги.** 1) Осмотреть кнопки/тултип `Open` (`Concert_OpenTip`: `Prepare the session, channels and files without starting the recording; press Record to start`). 2) Задать невалидную настройку (пустое название, дубли ролей, нет входов) и/или нехватку места.
- **Ожидаем.** Три кнопки `[Open] [Record] [Cancel]` (RU `Открыть`/`Записать`/`Отмена`); при невалидной настройке/нехватке места `Open` недоступна так же, как `Record`.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §1; `CHANGELOG.md` (`FR-CAP-28`).

#### PREP-02 — `Open`: каталог сессии и план каналов без записи

- **Цель.** Создаётся cm-совместимая сессия без тейка.
- **Предусловия.** Валидная настройка; каталог-назначение в `$W`.
- **Шаги.** 1) Нажать `Open`. 2) Осмотреть `<назначение>/<slug>/`: `record.json` v3, `audiofiles/`, `journal.jsonl`, `studio/session.tracktionedit`, `studio/notes.json`. 3) Проверить треки-каналы (роли, mono, input mapping, арм, консоль-мониторинг, 24 бит/48 кГц).
- **Ожидаем.** Все файлы/каталоги созданы; каналы запланированы; **записи нет**.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §1.

#### PREP-03 — Запись НЕ началась; статус готовности; панели/уровни

- **Цель.** Пользователь явно видит, что тейк ещё не идёт.
- **Предусловия.** После `Open`.
- **Шаги.** 1) Прочитать статус. 2) Проверить transport/HUD. 3) Проверить `Inputs/Tracks` и уровни входов.
- **Ожидаем.** Транспорт не в record; take-файлы `audiofiles/NN_<role>.wav` не появляются/не растут; HUD не `REC`; статус `Concert session ready: {n} channel(s). Press Record to start.` (RU «Концертная сессия готова: каналов - {n}. Нажмите Record для старта.»); панель показывает запланированные каналы; уровни живые.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §1; `Main_ConcertSessionOpened`.

#### PREP-04 — Старт с транспорта в той же сессии; лимит длительности

- **Цель.** `Record` продолжает подготовленную сессию.
- **Предусловия.** Подготовленная Open-сессия; (опц.) `Duration` = 1 мин.
- **Шаги.** 1) Нажать транспортный `Record`. 2) Проверить HUD/файлы/статус. 3) Дождаться лимита длительности. 4) Сравнить с `Record` из диалога (новый прогон).
- **Ожидаем.** Запись стартует в **той же** сессии (новый каталог не создаётся), HUD `REC`, файлы растут, статус `Recording concert session: {n} channels` (RU «Запись концертной сессии: {n} каналов»); по истечении лимита тейк останавливается/сообщается как раньше; `Record` из диалога = подготовка + немедленный старт.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §1.

#### PREP-05 — Отмена без записи: `status: "planned"` и отказ импорта

- **Цель.** Подготовленная сессия корректна для cm-инструментов.
- **Предусловия.** `Open` без `Record`; затем закрытие/отмена; (опц.) тейк с 0 кадров; потеря устройства на подготовленной сессии.
- **Шаги.** 1) `Open` → отменить/закрыть без `Record`. 2) Осмотреть `record.json` и `journal.jsonl`. 3) `cm-record status` / `cm import --recording` (если доступно). 4) Записать тейк, остановленный до аудио (0 кадров). 5) Отключить устройство на подготовленной сессии.
- **Ожидаем.** `status: "planned"` (валидный enum DATA-04), `degradedReason` пуст, `repair.required: false`, `files[]`/`clips[]` пусты, `journal.jsonl` содержит `stop` со `status: planned`; импорт отклоняет как `recording-planned`; 0 кадров после старта — `status: failed`, `degradedReason: channel-error` (регресс); потеря устройства на Open — остаётся `planned`.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §1; фильтр по формату вывода CLI зафиксировать фактом.

#### PREP-06 — Клавиатура диалога: `Enter`/`Esc` и `TextEditor`

- **Цель.** Горячие клавиши диалога не конфликтуют с полями.
- **Предусловия.** Диалог открыт.
- **Шаги.** 1) `Enter` вне полей → `Record`; `Esc` → `Cancel`. 2) Внутри текстовых полей (`Concert`/`Slug`/`Duration`) нажать `Enter`/`Esc`.
- **Ожидаем.** Вне полей: `Enter` = `Record`, `Esc` = `Cancel`; внутри `TextEditor` — поведение зафиксировать (если `Enter`/`Esc` перехватываются полем — известное поведение/follow-up ревью, не дефект приёмки).
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §1.

#### PREP-07 — Колесо над фейдером: шаг 0.1 дБ, тачпад, mute-detent

- **Цель.** Точная подстройка громкости колесом.
- **Предусловия.** Микшер с 2+ треками и мастером; панель `Inputs/Tracks`.
- **Шаги.** 1) Один щелчок колеса над track gain → шаг ровно 0.1 дБ. 2) Над `master gain` и `record trim`. 3) Плавный скролл тачпадом (smooth). 4) Колесо вверх из `-inf` (mute); колесо вниз из mute.
- **Ожидаем.** Шаг ровно **0.1 дБ**; чтение в дБ/`-inf` совпадает; тачпад накапливает (масштаб ×8, остаток переносится) — идёт шагами 0.1 дБ; вверх из mute — нижняя ступень + один шаг, вниз из mute — остаётся mute.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §2; `FaderDragMath.h`.

#### PREP-08 — Один save на жест (debounce), drag 0.1 дБ/px, jump-to-click

- **Цель.** Никакой лавины сохранений/undo.
- **Предусловия.** Сессия-копия; фокус в микшере.
- **Шаги.** 1) Серия щелчков колесом (burst) — посмотреть момент сохранения/undo. 2) Перетаскивание фейдера (относительное от точки нажатия). 3) Клик по фейдеру в микшере.
- **Ожидаем.** Серия колеса сохраняет проект **один раз** через ~400 мс после последнего события (debounce), undo-шаг — один на жест; drag: 0.1 дБ/px, квантование к 0.1 дБ, clamp, один save на mouse-up; `jump-to-click` в микшере сохранён.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §2.

#### PREP-09 — Volume-слайдер Inputs/Tracks: колесо, тонкий drag, клик не прыгает

- **Цель.** Слайдер в панели ведёт себя иначе, чем фейдер микшера.
- **Предусловия.** Панель `Inputs/Tracks` с треками.
- **Шаги.** 1) Колесо над volume-слайдером (±0.1 дБ). 2) Тонкий drag (`setSliderSnapsToMousePosition(false)`, чувствительность 1000 → ~72 дБ на 1000 px). 3) Клик по слайдеру. 4) Серия колеса. 5) Колесо вне фейдера/слайдера.
- **Ожидаем.** Колесо ±0.1 дБ; drag тоньше, квантование 0.1 дБ; клик больше **не прыгает** в точку; один save на wheel-burst; колесо не перехватывает скролл списка/панели и не двигает таймлайн-зум.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §2.

#### PREP-10 — Фейдер при играющей volume-кривой

- **Цель.** Колесо над фейдером при кривой идёт через offset.
- **Предусловия.** Трек с volume-кривой; `Play`.
- **Шаги.** 1) Покрутить колесо над фейдером трека.
- **Ожидаем.** Идёт `offsetTrackVolumeAutomation` (один жест = одна транзакция/сейв); ошибка — notice.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §2; `MANUAL_TEST_P2.md` §2; P2-1c-10.

#### PREP-11 — Моно-VU: одна колонка у моно-входа, две у стерео/мастера

- **Цель.** Дефект FR-MET-1 закрыт.
- **Предусловия.** Сессия с (а) моно-входовым треком (концертная), (б) стерео/multi-треком, (в) мастером, (г) return-шиной.
- **Шаги.** 1) Осмотреть метры в микшере. 2) `CompactMeters`. 3) `InputsTracksPanel`. 4) Регресс: живые входы при записи/арме, peak hold/clip.
- **Ожидаем.** Моно/концертный моно-канал — **одна** колонка на всю ширину; stereo/multi и return — две L/R с независимым peak hold/клипом; мастер — две; `CompactMeters` — одна/две; `InputsTracksPanel` — одна полоса на строку входа; регресс ок.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §3; unit `mixer meter: mono input strips paint one column, stereo and master two`.

#### PREP-12 — Не изменилось: закон фейдера, S-кривая trim, `makeup`

- **Цель.** Регресс FR-MX-1/FR-CAP-25.
- **Предусловия.** Микшер; трек с trim.
- **Шаги.** 1) Проверить закон фейдера: −40…+6, unity ≈ 0.87, mute-detent. 2) S-кривая trim. 3) `makeup` в диалоге.
- **Ожидаем.** Диапазоны и кривые не изменились; `makeup` — без колеса, шаг 0.5 дБ (известное ограничение, не баг).
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §2.

### 3.20. Retake/collapse и recorder hotfix (REC-*)

**Источник:** [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md) §§3a и 6; `CHANGELOG.md` [0.1.4] Fixed
(«Concert recorder reliability (`FR-CAP-30` / `FR-CAP-31`)»). Код: `Session::retakeConcertRecording`,
`ConcertRecording.cpp` (sessionId-guard), `MainComponent.{requestRecord, retakeConcertTake, startConcertTakeWhenReady}`,
`InputTrackLayout.h` (`inputsPanelHeight`, `collapsedPanelHeight = 30`). Ключи: `Concert_RetakeTitle` (`Start recording again?` /
«Начать запись заново?»), `Concert_RetakeBody` (`Old clips will be overwritten.` / «Старые клипы будут перезаписаны.»),
`Inputs_CollapseTip`/`Inputs_ExpandTip`, `Concert_ChannelLockedStatus`.
**Подготовка:** концертная сессия в `$W` с **финализированным** тейком; рядом посторонний файл (например `foreign.txt`)
и лишний файл в `audiofiles/`.

#### REC-01 — Retake: подтверждение и `Cancel`

- **Цель.** Повторная запись концертного тейка спрашивает подтверждение.
- **Предусловия.** Финализированный концертный тейк в `$W`; диалог `Record`/`R`.
- **Шаги.** 1) Нажать `Record` (транспорт) или `R`. 2) Осмотреть диалог. 3) `Cancel`/закрытие/`Esc`.
- **Ожидаем.** Вопрос `Start recording again?` / «Начать запись заново?» с текстом `Old clips will be overwritten.` / «Старые клипы будут перезаписаны.», кнопки `OK`/`Cancel`; при `Cancel` старый тейк, файлы и клипы на месте, запись не началась.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §3a.1; FR-CAP-29.

#### REC-02 — Retake: перезапись в той же папке, посторонние файлы целы

- **Цель.** Старый тейк заменяется, чужие файлы не трогаются.
- **Предусловия.** Тот же кейс; в папке `foreign.txt` и лишний файл в `audiofiles/`.
- **Шаги.** 1) `Record` → `OK`. 2) Осмотреть каталог, `record.json`, `journal.jsonl`, `audiofiles/`, `.take/`, треки/роли/арм/мониторинг. 3) Дождаться старта записи; остановить.
- **Ожидаем.** Сессия пересобрана в той же папке: старые клипы удалены, новый Edit без клипов, курсор 0; `record.json`/`journal.jsonl` свежие; плановые `audiofiles/NN_<role>.wav` заменяются, `audiofiles/.take/` очищен; треки/роли/арм/консоль-мониторинг заново; статус `Recording concert session: {n} channels`; `foreign.txt` и чужие файлы в `audiofiles/` сохранены.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §3a.1.

#### REC-03 — Retake: после записи, повторный retake, обычная/Open сессия

- **Цель.** Retake работает повторно и не мешает другим путям.
- **Предусловия.** Новый финализированный тейк; `Open`-сессия (не финализирована); обычная студийная сессия.
- **Шаги.** 1) После записи — повторный `Record`/`R`. 2) Пока идёт запись нажать `Record`/`Stop`. 3) `Open` → транспортный `Record`. 4) Обычная студийная сессия → `Record`.
- **Ожидаем.** Новый тейк финализируется как обычно (`completed`, равные длины каналов), повторный retake показывает тот же диалог; во время записи диалог не показывается, `Stop` финализирует; Open-сессия стартует без диалога (FR-CAP-28 не изменился); обычная сессия диалог не показывает, пишет новые тейки с курсора.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §3a.1.

#### REC-04 — Retake: отказы до удаления (устройство, диск/папка)

- **Цель.** Префлайты не дают потерять старый тейк.
- **Предусловия.** Финализированный тейк; возможность отключить устройство или ограничить каналы.
- **Шаги.** 1) Отключить входное устройство (или открыть без нужных каналов) → `OK`. 2) При возможности — нехватка места/read-only каталог → `OK`.
- **Ожидаем.** Отказ по устройству: статус-ошибка, **старый тейк и файлы целы**; отказ по диску/папке — префлайты до удаления (`checkFreeSpace`, `root.hasWriteAccess`, каналы плана); если нехватку места не сымитировать — зафиксировать как непокрытое.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §3a.1.

#### REC-05 — Retake: хэш-пасс не откатывает `record.json`

- **Цель.** Guard по `sessionId` защищает свежий `record.json`.
- **Предусловия.** Retake выполнен; фоновый проход пересчёта sha.
- **Шаги.** 1) После retake дождаться/инициировать фоновый проход. 2) Проверить `record.json` нового тейка.
- **Ожидаем.** Старый проход не перезаписывает свежий `record.json` (guard по `sessionId`); файл не откатывается к старому.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §3a.1; тест-гэп (hash-pass `sessionId`) — follow-up §3a.4.

#### REC-06 — Сворачивание панели Inputs/Tracks (шеврон, 30 px)

- **Цель.** Панель сворачивается в полосу-заголовок.
- **Предусловия.** Концертная/студийная сессия; панель `Inputs/Tracks` видна.
- **Шаги.** 1) Найти шеврон в заголовке (тултип `Collapse the Inputs/Tracks panel`). 2) Свернуть. 3) Осмотреть высоту/видимость контролов и списков, пространство аранжировки. 4) Развернуть обратно (тултип `Expand the Inputs/Tracks panel`).
- **Ожидаем.** Свёрнутая — только заголовок **30 px** (`collapsedPanelHeight`), контролы (`Monitor`/`Gate`/`Rebuild` и пр.) и оба списка скрыты; аранжировка получает место (30 px без резерва 8 px); обновление строк 20 Гц не крутится; содержимое возвращается при развороте.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §3a.2; FR-MX-10.

#### REC-07 — Развёрнутая высота панели, persist `ui.inputsCollapsed`, оба режима

- **Цель.** Правила высоты не изменились; состояние помнится.
- **Предусловия.** Бэкап settings.
- **Шаги.** 1) Сверить правила высоты: концертная `min(preferred, max(80, bottom/2))`, студийная `min(preferred, max(80, bottom − 120))` (120 px floor аранжировки). 2) Перезапустить приложение — состояние свернутости. 3) Проверить в концертной и студийной (вкладка `Inputs`) сессиях.
- **Ожидаем.** Правила соблюдены; `ui.inputsCollapsed` (default `false`) сохраняется в app `PropertiesFile` и не попадает в проект/Edit; оба режима работают, в концертной сворачивание не ломает каналы/треки.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §3a.2.

#### REC-08 — FR-CAP-30: prealloc delta (рост резерва)

- **Цель.** Длинная запись не раздувает выделенное место.
- **Предусловия.** Концертная запись ≥ 2–10 мин, 2+ канала (или headless-эквивалент); `du`/`st_blocks`.
- **Шаги.** 1) Во время роста записывать `st_blocks × 512` по файлам. 2) После Stop — проверить резерв.
- **Ожидаем.** Во время роста резерв держится в пределах шага (хвост ≤ ~один шаг 5–15 мин на канал), а не растёт сотнями GiB; замер автора: mac 2×60 с до finalize `size=14 504`, `allocated=8 658 944` → после `16 384`; Linux после `16 384`; симуляция 2 ч — max хвост 15 мин/канал (`129 600 000 B`), 13 каналов ≈ `1.569 GiB`.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §6; FR-CAP-30.

#### REC-09 — FR-CAP-30: освобождение хвоста на finalize (SHA не меняется)

- **Цель.** После finalize файл занимает ровно логический размер.
- **Предусловия.** Финализированный тейк (single- и multi-segment).
- **Шаги.** 1) Для каждого `audiofiles/*.wav` сравнить `st_blocks × 512` и logical size, `du` с `record.json`. 2) Проверить SHA-256 логических байтов до/после reclaim. 3) Проверить обе ветки финализации.
- **Ожидаем.** `st_blocks × 512 ≈ logical size` (у автора `16 384` байт), `du` ≈ размерам из `record.json`; SHA-256 логических байтов не изменился (`ftruncate(size+1)` → `ftruncate(size)`; Windows — no-op).
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §6; FR-CAP-30/FR-FILE-08.

#### REC-10 — Reclaim best-effort: read-only файл тейка

- **Цель.** Неудачный reclaim не роняет финализацию.
- **Предусловия.** Файл тейка сделан read-only перед finalize (на копии).
- **Шаги.** 1) Записать/финализировать при read-only файле. 2) Проверить статус канала, SHA, warnings, размер.
- **Ожидаем.** Канал `completed`, SHA совпадает, в warnings — `Could not open … left intact`; fail-closed **только** если размер остался `size + 1`.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §6 (`6de3bc3`).

#### REC-11 — Рост резерва на Linux/macOS (имплементация)

- **Цель.** Платформенные вызовы не накапливают резерв.
- **Предусловия.** Linux (`fallocate`) и macOS (`F_PREALLOCATE`); headless/длинная запись.
- **Шаги.** 1) Проверить `fallocate(FALLOC_FL_KEEP_SIZE, 0, reservedBefore + delta)` идемпотентность на Linux (замер автора `75 603 968`). 2) На macOS — `F_PREALLOCATE` + `F_PEOFPOSMODE` получает `fst_length = delta` (`F_ALLOCATEALL`).
- **Ожидаем.** Резерв не накапливается; размер следует правилам; SHA/данные не страдают.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §6.

#### REC-12 — FR-CAP-31: channel lock во время записи/Open

- **Цель.** Остановка/перенастройка канала во время концертной записи невозможна.
- **Предусловия.** Активная концертная запись (или Open-сессия); панель `Inputs/Tracks`.
- **Шаги.** 1) Кликнуть `Rec`/`On`/`Arm`/`Input ▾`/remove/remove unused. 2) Прочитать статус. 3) Проверить, что контролы вернулись в исходное состояние.
- **Ожидаем.** Действия отклоняются; контролы возвращаются; локализованный `Concert_ChannelLockedStatus` (RU «Во время концертной записи все каналы пишутся до Stop; остановить отдельный канал нельзя - это обрежет остальные.», EN `During a concert take every channel records until Stop; stopping one channel would trim the others.`).
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §6; `CHANGELOG.md` Fixed.

#### REC-13 — Во время записи: что разрешено; Undo/Redo под lock

- **Цель.** Lock не мешает обычной работе и undo-стеку.
- **Предусловия.** Активная концертная запись/Open.
- **Шаги.** 1) Попробовать: transport `Stop`, trim, mute/solo, pan/gain, маркеры, `MON`/`MAIN` routing, переименование трека, model volume/pan. 2) Нажать `Cmd+Z`/кнопку `Undo` (и Redo) во время Open/записи. 3) После `Stop` — undo правки маркера.
- **Ожидаем.** Разрешённое работает; `Cmd+Z`/Undo/Redo под lock отклоняются с `Concert_ChannelLockedStatus`, стек не меняется, треки/запись не ломаются; после `begin` `canUndo == false` (план не undoable); после Stop/finalize undo правки маркера не удаляет треки/маппинг.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §6 (`6de3bc3`).

#### REC-14 — После Stop/finalize lock снят; состав до старта

- **Цель.** Правки снова возможны после тейка.
- **Предусловия.** Финализированный тейк.
- **Шаги.** 1) После Stop изменить состав/роли/входы/арминг; сделать retake. 2) До `begin` (диалог/Open) изменить состав.
- **Ожидаем.** Lock снят — правки работают, retake работает; остановка канала не нужна (все запланированные каналы пишутся до Stop); изменение набора/ролей/входов доступно до `begin` и после тейка.
- **Примечания.** `MANUAL_TEST_CONCERT_PREP.md` §6.

### 3.21. Epic 8 фазы 1a/1b/2/input — сайдбар, контролы дорожки, волна, input routing (E8-1a-*, E8-1b-*, E8-2-*, E8-in-*)

**Источник:** [`MANUAL_TEST_EPIC8.md`](MANUAL_TEST_EPIC8.md) `[1a]`, `[1b]`, `[2]`, `[input]`, `docs/EPIC8_UX_SPEC.md`,
`docs/EPIC8_GAPS.md`, `CHANGELOG.md` [0.1.4] («Epic 8 — Arrangement UX», Changed: «A mixer strip in playback shows
the track's output», «An arm the engine refuses no longer lies», «Concert input numbers follow the manifest»,
«A plain horizontal trackpad swipe pans the timeline»). **Подготовка:** копия сессии/концерта в `$W`; окно 1100×820
и минимальный размер; для живых входов — 2-канальная карта или XR18 (иначе `SKIP`).

#### E8-1a-01 — Сайдбар: панель устройства в левой сворачиваемой колонке

- **Цель.** Устройство/каналы/статус в аккордеоне.
- **Предусловия.** Сессия открыта; main-окно.
- **Шаги.** 1) Осмотреть левую колонку: секции Устройство / Каналы / Статус. 2) Тянуть ширину (240…420, rail 44). 3) Свернуть/развернуть; перезапустить приложение.
- **Ожидаем.** Секции-аккордеон; ширина resizable; состояние/ширина/секции переживают перезапуск (`ui.sidebar*`).
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[1a]`; `CHANGELOG.md` («device panel → collapsible left sidebar»).

#### E8-1a-02 — Ручное сворачивание микшера

- **Цель.** Микшер сворачивается вручную и по высоте окна.
- **Предусловия.** Микшер открыт.
- **Шаги.** 1) Кликнуть шапку микшера (22 px) — свернуть/развернуть. 2) Уменьшить высоту окна — auto-hide.
- **Ожидаем.** Ручное сворачивание работает (шапка 22 px); auto-hide по высоте окна сохранён.
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[1a]`.

#### E8-1a-03 — Высота лейнов: floor 56 px, вертикальный скролл, пресет 56/72/96

- **Цель.** Много треков помещается скроллом, пресет высоты работает.
- **Предусловия.** Сессия с 8+ дорожками; малое окно.
- **Шаги.** 1) Уменьшить окно до минимума — лейны не ниже 56 px, вертикальный скролл (без `Viewport`). 2) Меню высоты в правом краю edit-row: `compact 56` / `normal 72` / `large 96` (тултип `Track height: compact 56 / normal 72 / large 96 px`).
- **Ожидаем.** Мин. высота 56 px; вертикальный скролл работает; пресет применяется и запоминается.
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[1a]`; E8-4-10/E8-1a-03.

#### E8-1a-04 — 1100×820: всё помещается; сайдбар не отъедает клипы

- **Цель.** Компоновка не ломается на 8 дорожках.
- **Предусловия.** Окно 1100×820; 8 дорожек.
- **Шаги.** 1) Открыть сессию на 1100×820. 2) Сравнить видимую область клипов с сайдбаром развёрнутым/свёрнутым.
- **Ожидаем.** Всё помещается; сайдбар не «съедает» клипы на 8 дорожках (при свёрнутом — клипов больше).
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[1a]`.

#### E8-1a-05 — Колесо/свайпы: скролл лейнов, pan, zoom

- **Цель.** Навигация по аранжировке мышью/трекпадом.
- **Предусловия.** Сессия длиннее окна; 8 дорожек (нужен вертикальный скролл).
- **Шаги.** 1) Вертикальный свайп над лейнами. 2) Горизонтальный свайп по оси времени (линейка/лейны). 3) `Cmd/Ctrl+wheel`; `Shift+wheel`.
- **Ожидаем.** Вертикальный свайп — скролл лейнов; горизонтальный (без модификатора) — pan по времени; `Cmd/Ctrl+wheel` — zoom; `Shift+wheel` — pan на любой оси.
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[1a]`; уточнение поведения — E8-1a-06.

#### E8-1a-06 — Простой горизонтальный свайп панорамирует (без модификатора)

- **Цель.** `timeline_view::wheelIntent` обрабатывает `deltaX` и без `Shift`.
- **Предусловия.** Трекпад; сессия длиннее окна; курсор над осью времени (линейка или лейны).
- **Шаги.** 1) Двухпальцевый горизонтальный свайп по линейке/лейнам. 2) Свайп по диагонали (основная ось горизонтальная; затем основная ось вертикальная; равная — tie). 3) Субпиксельный дрейф/хвост инерции после остановки. 4) Свайп над микшером/панелями/скроллбаром. 5) Свайп при `Play` (follow ON) и во время записи тейка.
- **Ожидаем.** Горизонтальный свайп двигает вид по времени **без модификатора** (используется `panByWheel`, инерция — momentum); вертикальный — скролл лейнов; доминирующая ось побеждает, **tie — вертикаль**; свайп должен превысить `1e-4`, поэтому субпиксельный дрейф/хвост не панорамирует; вне оси времени ничего не перехватывается; pan выключает follow с одной строкой статуса (как ручной pan), **не во время тейка**.
- **Примечания.** `CHANGELOG.md` Added («A plain horizontal trackpad swipe pans the timeline», `46f2549`, `src/ui/TimelineViewState.h`, `MainComponent.cpp`).

#### E8-1b-01 — Gutter 112 px: arm/mute/solo/input selector/мини-уровень

- **Цель.** Контролы трека в дорожке, единые с микшером.
- **Предусловия.** Сессия с 2+ input-треками.
- **Шаги.** 1) Осмотреть gutter (112 px) каждого трека. 2) Нажать arm/mute/solo в дорожке и в микшере. 3) Подать сигнал на вход активного трека.
- **Ожидаем.** Есть arm / mute / solo / input selector / мини-уровень; состояние едино с микшером; индикатор входа — **только** для armed + mapped + on-device.
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[1b]`.

#### E8-1b-02 — Хоткеи `Space`/`R`/`A`

- **Цель.** Горячие клавиши работают с правильным фокусом.
- **Предусловия.** Фокус на `MainComponent`; затем открыть piano-roll overlay.
- **Шаги.** 1) `Space` play/stop; `R` record/stop; `A` arm трека под курсором. 2) Подержать клавишу (auto-repeat). 3) Повторить при фокусе в piano-roll.
- **Ожидаем.** Работают только при фокусе `MainComponent` (не в piano-roll overlay); auto-repeat guard (удержание не переключает многократно).
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[1b]`.

#### E8-1b-03 — MIDI/instrument и playback-only треки

- **Цель.** Неподходящие треки не показывают input-контролы.
- **Предусловия.** MIDI-трек (добавить MIDI/instrument) и playback-only трек.
- **Шаги.** 1) Осмотреть gutter MIDI/instrument и playback-only треков.
- **Ожидаем.** Нет input chip/мини-метра; слот зарезервирован (лейаут не прыгает).
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[1b]`.

#### E8-1b-04 — Метры при свёрнутом микшере; master-метр pre-fader

- **Цель.** Метры не замирают; master-метр честный.
- **Предусловия.** Свёрнутый микшер; играющая сессия; фейдер мастера.
- **Шаги.** 1) Свернуть микшер — смотреть метры в дорожках/панели meters. 2) Изменить `master gain`/`mute` — наблюдать master-метр.
- **Ожидаем.** Метры не замирают при свёрнутом микшере; master-метр pre-fader учитывает `getMasterGainDb()`; mute обнуляет.
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[1b]`.

#### E8-2-01 — Волна клипов: thumbnail движка и `SmartThumbnail`

- **Цель.** Волна рисуется из реальных данных.
- **Предусловия.** Клипы с аудио; живой тейк (запись).
- **Шаги.** 1) Открыть сессию с клипами — волна вместо сплошной заливки. 2) Записать живой тейк — волна растёт/обновляется.
- **Ожидаем.** Живой тейк — из `RecordingThumbnailManager`; обычные клипы — `SmartThumbnail`; live-детекция по `sourceFile`.
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[2]`; `CHANGELOG.md` («clip waveforms from the engine's `RecordingThumbnailManager`»).

#### E8-2-02 — Шкала dB/linear и normalise, persist

- **Цель.** Настройки отображения волны переживают рестарт.
- **Предусловия.** Бэкап settings; ключи `ui.waveformScale`, `ui.waveformNormalise`.
- **Шаги.** 1) Дефолт: dB + normalise OFF. 2) Переключить `Scale: linear/dB`, `Normalise peaks`. 3) Перезапуск. 4. Вписать мусорное значение.
- **Ожидаем.** Тумблеры работают; значения персистятся; мусор → дефолт.
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[2]`.

#### E8-2-03 — Стерео → 2 полосы, моно → 1, узкий бэнд → overlay

- **Цель.** Волна читается для стерео/моно и на малой высоте.
- **Предусловия.** Стерео-клип, моно-клип; высота лейна 56 px.
- **Шаги.** 1) Сравнить стерео и моно клипы. 2) Сильно зумнуть вниз/на малую высоту (бэнд < 2×10 px).
- **Ожидаем.** Стерео — 2 полосы (L верх / R низ), моно — 1; при бэнде < 2×10 px — overlay (упрощённая отрисовка).
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[2]`.

#### E8-2-04 — Тишина ≤ −60 dBFS; слои поверх волны

- **Цель.** Тихие участки не рисуются «шумом».
- **Предусловия.** Клип с тишиной; клип с фейдом/выделением.
- **Шаги.** 1) Осмотреть тихий участок. 2) Выделить клип, включить loop band/hairline.
- **Ожидаем.** Тишина ≤ −60 dBFS — только центральная линия; фейды/выделение/рамки/loop hairline рисуются поверх волны.
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[2]`.

#### E8-2-05 — Таймлайн не перемасштабируется во время записи

- **Цель.** JIT-заморозка вида при росте длины сессии.
- **Предусловия.** Запись живого тейка при зуме (сессия ещё короткая).
- **Шаги.** 1) Начать запись, наблюдать масштаб/линейку/страницы. 2) Остановить.
- **Ожидаем.** Таймлайн не пересчитывается при росте длины; страницы листаются целыми прыжками; после Stop зум не сброшен.
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[2]`; E8-4-15.

#### E8-in-01 — Трек = 1 устройство/канал или stereo-пара; targets не затираются

- **Цель.** Модель маршрутизации входов.
- **Предусловия.** Сессия с input-треками; 4-канальная карта (или XR18).
- **Шаги.** 1) Назначить входы трекам (mono и stereo-пара). 2) Переназначить один трек — проверить targets остальных.
- **Ожидаем.** 1 трек = 1 `WaveInputDevice`/канал или стерео-пара; targets других треков не затираются.
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[input]`.

#### E8-in-02 — Нет silent fallback: канал вне устройства не назначается

- **Цель.** Невозможный mapping отклоняется явно.
- **Предусловия.** Устройство с 2 входами; модель с тремя треками.
- **Шаги.** 1) Попробовать назначить треку канал 3 (вне устройства). 2) Добавить трек сверх числа каналов.
- **Ожидаем.** Канал вне устройства не назначается; трек сверх каналов создаётся в `InputLayout::None` («No input»), а не с off-device каналом.
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[input]`.

#### E8-in-03 — `Mono`/`Stereo`, дефолты по числу каналов, 1-канальный WAV

- **Цель.** Раскладка каналов и формат файла.
- **Предусловия.** Устройства 2 ch, 3 ch (если), ≥4 ch (XR18); input-трек.
- **Шаги.** 1) Проверить дефолты: 2 ch → stereo; ≥4 ch → mono-per-channel; 3 ch → mono. 2) Переключить `Mono`/`Stereo`; записать короткий тейк.
- **Ожидаем.** `Mono`/`Stereo` работают; дефолты соответствуют; моно-трек пишет **1-канальный WAV**.
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[input]`.

#### E8-in-04 — `mono→stereo` поверх занятого соседа — отказ; shared span разрешён

- **Цель.** Конфликт каналов обрабатывается.
- **Предусловия.** Трек A — mono вход 1; трек B — mono вход 2.
- **Шаги.** 1) Перевести трек A на `Stereo` (span 1+2), пока вход 2 занят треком B. 2) Сделать одинаковый span (shared).
- **Ожидаем.** Отказ с объяснением (статус-строка, серый пункт Layout); одинаковый span разрешён (shared).
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[input]`.

#### E8-in-05 — Channel-меню (gutter + mixer)

- **Цель.** Выбор реального канала с занятостью.
- **Предусловия.** 2+ трека с назначенными входами.
- **Шаги.** 1) Открыть channel-меню в gutter и в микшере.
- **Ожидаем.** Реальные каналы устройства; статусы free/shared/used (owner, disabled).
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[input]`.

#### E8-in-06 — Right-click: Remove track / Assign input / Layout; `Cmd/Ctrl+Delete`

- **Цель.** Управление треками с клавиатуры и мыши.
- **Предусловия.** 3 трека; один пишет тейк.
- **Шаги.** 1) ПКМ по лейну/gutter: `Remove track`, `Assign input`, `Layout`. 2) `Cmd/Ctrl+Delete` на обычном треке; на последнем; на пишущем тейк.
- **Ожидаем.** Меню работает; `Cmd/Ctrl+Delete` удаляет любой трек, кроме последнего и пишущего тейк (отказ с объяснением).
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[input]`.

#### E8-in-07 — Смена устройства (narrow↔wide): re-apply mapping/targets

- **Цель.** Смена карты не ломает модель входов.
- **Предусловия.** Две карты (2 ch и ≥4 ch/XR18) или физическое переподключение.
- **Шаги.** 1) Сменить устройство narrow↔wide. 2) Повторить во время записи тейка.
- **Ожидаем.** Mapping/targets переприменяются (signature-gated), без thrash; во время тейка — откладывается до Stop.
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[input]`.

#### E8-in-08 — Живой тейк растёт; известные ограничения

- **Цель.** Live-growing тейк и границы модели.
- **Предусловия.** Запись на input-трек; возможность смены карты mid-take (опц.).
- **Шаги.** 1) Записать 10–20 с — наблюдать клип во время записи. 2) Stop — один клип? 3) При возможности — сменить физическую карту mid-take.
- **Ожидаем.** Клип растёт во время записи (LW-1/LW-2), после Stop — один клип; известные ограничения (не баги): shared-span trim — выигрывает представитель; смена физической карты mid-take рвёт тейк (startup recovery находит файл).
- **Примечания.** `MANUAL_TEST_EPIC8.md` `[input]`.

#### E8-in-09 — Arm, отклонённый движком: откат и причина планировщика

- **Цель.** Модель не врёт об армированном треке.
- **Предусловия.** Устройство с 1 входом; модель с треком на входе 2; или отказ движка при армировании.
- **Шаги.** 1) Попробовать армировать трек на канале 2 при 1-входовом устройстве. 2) Проверить статус и состояние arm на всех треках того же мёртвого входа.
- **Ожидаем.** `armed` откатывается вместе со всеми треками на том же мёртвом входе; статус — причина планировщика (`Input channel 2 is not available: the current device has only 1 input.`); асинхронная перестройка устройства — не отказ.
- **Примечания.** `CHANGELOG.md` Changed («An arm the engine refuses no longer lies»).

#### E8-in-10 — Номера входов концерта из манифеста (`channels[].hardwareInput`)

- **Цель.** Концертный пресет строится по реальным 1-based каналам.
- **Предусловия.** cm-манифест с `channels[].hardwareInput` (например `1..10, 14` — `efir_mic` на входе 14 / engine index 13); 18-канальная карта.
- **Шаги.** 1) Открыть копию концертного проекта (не первый open без `studio/` — известное ограничение). 2) Проверить, что концертный пресет раскладывает рельсы по реальным каналам (`efir_mic` → вход 14), план открывает 14 каналов на 18-канальной карте. 3) Открыть проект со старым identity-пресетом.
- **Ожидаем.** `StudioProject` читает `channels[].hardwareInput`; каналы соответствуют манифесту; старый identity-пресет переуказывается при open (идемпотентно, только когда модель доказуемо его выход).
- **Примечания.** `CHANGELOG.md` Changed; Known limitation: **первый** импорт концерта без `studio/` ещё сидит two-input studio default до появления концертных треков (follow-up).

#### E8-in-11 — Микшер-стрип в воспроизведении показывает выход трека (не «занятый» вход)

- **Цель.** Индикация стрипа соответствует тому, что слышно.
- **Предусловия.** Концертная студийная сессия (копия); воспроизведение; input-треки не armed или armed на не покрытом устройстве.
- **Шаги.** 1) Запустить `Play` в концертной сессии. 2) Осмотреть input-стрипы и master. 3) Arm трек на покрытом устройстве и проверить изменения.
- **Ожидаем.** В playback стрип рисует `peekTrackMeter`, если стрип — input и не armed на mapping, реально покрытом устройством (`layout != None`, входы открыты, `getTrackInputProblem()` пуст); только при armed+mapped+on-device — живой аппаратный вход с trim; master не тронут.
- **Примечания.** `CHANGELOG.md` Changed («A mixer strip in playback shows the track's output», `110747d`); `MixerStripMeter::readStrip`.

### 3.22. E8-3a — статус-строка и диагностика движка (фаза 3a)

#### E8-3a-01 — Статус-строка 28 px: зоны, разделители, соседние строки

- **Цель.** Новая нижняя строка `сообщение | триада LAT·XRUN·CPU | компактный вход-метр` собрана по геометрии.
- **Предусловия.** Сессия-копия открыта, устройство открыто.
- **Шаги.** 1) Посмотреть на нижнюю строку окна. 2) Вызвать любое сообщение (например, `Home` → `Timeline: fit whole session.`). 3) Включить запись сырого тейка (если есть вход) — проверить строку HUD и строку действий под статусом.
- **Ожидаем.** Высота строки **28 px** (было 22); три зоны: сообщение, триада `LAT … | XRUN … | CPU …%`, компактный метр; разделители — 1 px, вертикальный inset 8 px; строка сообщения — минимум 140 px и не обрезает текст; `recordHudLabel` — 18 px, строка действий не сдвинулась.
- **Примечания.** Разделитель — ` | ` (ASCII-guard; в спеке ` · `) — не баг.

#### E8-3a-02 — LAT: round-trip и offline `--`

- **Цель.** Значение задержки реальное, без фейкового нуля.
- **Предусловия.** Устройство открыто; затем — закрыть/отключить устройство (или запустить без устройства).
- **Шаги.** 1) Прочитать `LAT …`. 2) Сменить устройство/буфер в настройках устройства, снова прочитать. 3) Отключить устройство (offline).
- **Ожидаем.** Формат `LAT 12.3 ms` (одна десятая, единица `ms`) — значение round-trip из движка; меняется при смене устройства/буфера; в offline — `LAT --` (не `0.0 ms`).
- **Примечания.** Тултип/цвет LAT — всегда `textSecondary`; LAT не подсвечивается warn/error.

#### E8-3a-03 — CPU%: сглаженный, пороги и мигание overload

- **Цель.** CPU-индикатор и его цвет считаются от одного квантованного целого процента.
- **Предусловия.** Сессия-копия с достаточной нагрузкой (несколько треков/плагинов) или маленький буфер устройства.
- **Шаги.** 1) Наблюдать `CPU …%` в покое и под воспроизведением с нагрузкой. 2) Создать перегрузку (много плагинов / малый буфер / параллельная нагрузка на Mac).
- **Ожидаем.** Формат `CPU 23%` (целое 0…100); пороги: `< 70` — ok (зелёный), `70–90` — warn (жёлтый), `> 90` — overload (красный) + **мигание текста 1 Гц** (50 % duty); значение сглаженное (Tracktion `getCpuUsage()`×100), опрос на message thread с частотой ~30 Гц.
- **Примечания.** CPU не per-core (по всем ядрам, сглаженный) — не баг.

#### E8-3a-04 — XRUN: счётчик, окно 2 с, пороги и доступность

- **Цель.** Индикатор разрывов потока соответствует `AudioIODevice::getXRunCount()`.
- **Предусловия.** Устройство открыто; лучше — XR18/USB-карта, где разрывы воспроизводимы (либо выводковый стек с малым буфером).
- **Шаги.** 1) В покое прочитать `XRUN 0`. 2) Создать дропауты (малый буфер + тяжёлые плагины; при возможности — отключение/переподключение питания USB). 3) Наблюдать счётчик и его цвет; подождать ≥2 с без новых разрывов. 4) Проверить offline/недоступный счётчик.
- **Ожидаем.** `XRUN 0` — зелёный; `XRUN 1…9` в окне 2 с — жёлтый (warn); `≥ 10` в окне — красный (overload) + мигание 1 Гц; окно — 2 с: после 2 с без новых разрывов снова `XRUN 0` (зелёный); при недоступном счётчике или offline — `XRUN --` (не `0`).
- **Примечания.** Живой рост счётчика под нагрузкой на CoreAudio/ALSA headless не проверялся — это и есть ручная проверка; на некоторых бэкендах счётчик может быть недоступен (`--`, тултип `… - XRUN unavailable` / RU «XRUN недоступен») — также корректно.

#### E8-3a-05 — Компактный вход-метр в статус-строке

- **Цель.** Показ только активных входных каналов в строке.
- **Предусловия.** Устройство с входом (2 канала — stereo; 1 канал — mono); для `--` — offline или output-only.
- **Шаги.** 1) Включить вход при 2 активных каналах (в панели Inputs: enabled + трек привязан/armed). 2) Оставить 1 активный канал (mono). 3) Убрать активные входы / закрыть устройство.
- **Ожидаем.** Stereo: две полосы `L`/`R` 2×6×16 px (+ подписи); mono: одна полоса с подписью `Mono`; 0 активных / offline: тихая полоса `--`. Уровни живые, только активные каналы; ширина зоны зарезервирована под худший случай и не «прыгает».
- **Примечания.** Метр показывает пару активных каналов (как «здоровье входа»), не все каналы.

#### E8-3a-06 — Тултипы триады/метра и приглушение при экспорте (EN/RU)

- **Цель.** Тултипы работают, экспорт приглушает диагностику, локализация корректна.
- **Предусловия.** Устройство открыто; запускаемый экспорт (session/region) на сессии-копии.
- **Шаги.** 1) Навести курсор на триаду и на компактный метр. 2) Сменить язык на русский (`ui.language`) и повторить. 3) Запустить экспорт и во время рендера навести на триаду/метр.
- **Ожидаем.** EN: `Diagnostics: LAT, XRUN, CPU`; offline — `No audio device: LAT, XRUN, CPU offline`; недоступный XRUN — `Diagnostics: LAT, XRUN, CPU - XRUN unavailable`; метр — `Input meter: active channels (L/R or Mono)`. RU: «Диагностика: LAT, XRUN, CPU»; «Нет аудиоустройства: LAT, XRUN, CPU offline»; «XRUN недоступен»; «Вход-метр: активные каналы (L/R или Mono)». Во время экспорта триада, полосы метра, подписи и trough **гаснут до 60 %**, тултипы продолжают работать; после экспорта восстанавливаются.
- **Примечания.** Композитный тултип ≤ 360 px, без обрезки; тултип работает до `anyExportBusy()`.

#### E8-3a-07 — Узкое окно: деградация зон без наложений

- **Цель.** При сужении окна зоны не наезжают друг на друга.
- **Предусловия.** Сессия-копия; окно resizable.
- **Шаги.** 1) Постепенно сужать окно. 2) Отметить момент пропадания триады. 3) Сузить дальше до пропадания метра.
- **Ожидаем.** Метр резервируется первым справа; при нехватке места сначала **дропается триада**, затем метр; сообщение всегда ≥ 140 px; триада/метр исчезают целиком (не обрезаются посередине), без наложения на сообщение и на строку действий. Расширение возвращает зоны.
- **Примечания.** Проверка — на 1100×820 и минимальном размере окна.

### 3.23. E8-3b — пары активных входных метров в `MeterPanel` (фаза 3b)

**Подготовка ко всем E8-3b:** включить правую панель метров — кнопка с иконкой `arrows-horizontal` (тултип
`Track height: compact 56 / normal 72 / large 96 px` / RU «Высота трека: компакт 56 / обычная 72 / большая 96 px»)
→ меню `Layout` → `Show meter panel` / RU «Показать панель метра» (ключ `ui.showMeterPanel`). Панель показывает
`IN` или `MASTER` автоматически (`IN` — запись/мониторинг; `MASTER` — воспроизведение; в покое — шина с сигналом,
иначе `IN`). Для каналов: XR18 (18 входов) — если подключён; иначе — доступное устройство и `SKIP` для 18-канальных кейсов.

#### E8-3b-01 — `MeterPanel` IN: XR18 18 каналов → 9 пар L/R

- **Цель.** Все активные каналы сгруппированы в аппаратные пары.
- **Предусловия.** XR18 подключён и открыт (18 входов); модель входов содержит enabled-входы 1…18; панель метра видна (`Show meter panel`).
- **Шаги.** 1) Включить мониторинг/запись (или активные входы) так, чтобы панель показала `IN`. 2) Посмотреть на список пар.
- **Ожидаем.** Заголовок `IN`; **9 пар**: подписи `1/2`, `3/4`, …, `17/18`, в каждой — бары `L`/`R`; порядок фиксирован; уровни соответствуют входным каналам (подать сигнал на вход 1 → растёт `1/2` L, на вход 2 → R).
- **Примечания.** Пары — жёсткие аппаратные (1+2, 3+4, …), не пересобираются от переключения arm.

#### E8-3b-02 — Непарные каналы 14/15/16: mono `14` + stereo `15/16`

- **Цель.** Одиночный активный канал показывается моно-полосой, а не половиной пары.
- **Предусловия.** Активны входы 14, 15, 16 (например, модель входов с этими каналами; устройство 16+ каналов).
- **Шаги.** 1) Открыть панель `IN` с активными каналами 14, 15, 16. 2) Подать сигнал на 14/15/16.
- **Ожидаем.** Пара `15/16` — stereo `L`/`R`; канал `14` — отдельная моно-полоса с подписью `14` (без пары-напарника); подписи — `14` и `15/16` (ASCII, как в коде `pairCaption`).
- **Примечания.** Если активен только 15 (без 16) — mono `15`; если 14 и 15, но не 16 — mono `14` и mono `15`.

#### E8-3b-03 — 0 → 1 → 2 активных канала: скрытие без мерцания

- **Цель.** Неактивные скрыты; активные появляются на своём стабильном месте.
- **Предусловия.** 2-канальное устройство, модель входов с каналами 1 и 2.
- **Шаги.** 1) Снять все arm/привязки и disable входы → 0 активных. 2) Включить только вход 2 (arm трека/привязка). 3) Добавить вход 1 (arm). 4) Переключать arm 1/2 туда-обратно 5–10 раз, наблюдая список.
- **Ожидаем.** 0 активных → тихая `--`; 1 активный (вход 2) → моно-полоса `2` (не половина `1/2`); 2 активных → stereo `1/2` (`1` = L, `2` = R). При переключении пары **не переставляются и не мигают** (id пары = `(hardware−1)/2`, порядок стабилен). Никаких «пустых» плейсхолдеров неактивных пар.
- **Примечания.** Скрытие без мерцания — основное отличие от прежнего поведения; если список «прыгает»/пересортировывается — `FAIL` Major.

#### E8-3b-04 — Mono-устройство, offline, fallback setup metering

- **Цель.** Крайние состояния панели `IN` и регистрация каналов до назначения.
- **Предусловия.** 1-канальное устройство (или 2ch-устройство без активных входов, если моно недоступно); устройство можно закрыть/отключить.
- **Шаги.** 1) Устройство с 1 входом: открыть `IN` с активным каналом. 2) Offline / output-only устройство (закрыть устройство). 3) Ничего не armed/не привязано, но входы enabled (setup metering).
- **Ожидаем.** 1) Одна полоса с подписью `Mono`. 2) Тихая полоса `--` (без фейкового нуля). 3) Fallback: показываются **enabled**-входы (setup metering), пока набор «в работе» пуст; как только появляется привязка/arm — показываются только активные.
- **Примечания.** `activeChannelCount ≤ 0` (offline/output-only) → пустой список → `--`.

#### E8-3b-05 — Активность следует за arm/bind/enabled

- **Цель.** Active-логика: `enabled + (track-bound || armed)` в пределах каналов устройства.
- **Предусловия.** Сессия-копия с 2 input-треками и 4-канальным устройством (или XR18).
- **Шаги.** 1) Входы 1–4 enabled; трек A привязан к входу 1, трек B armed на входе 2. 2) Disable вход 1. 3) Снять arm трека B. 4) Переназначить трек A на вход 3 (arm/привязка).
- **Ожидаем.** Панель показывает только пары с активными каналами; disabled-вход пропадает; при снятии arm/привязки канал уходит из пар; привязка на вход 3 показывает пару `3/4` (или mono `3`), порядок остальных пар не меняется.
- **Примечания.** Канал вне каналов устройства (`hardwareInput > activeChannelCount`) не показывается.

#### E8-3b-06 — `MASTER`↔`IN` и collapsed-панель без регресса

- **Цель.** Автопереключение источника и ширина панели не изменились.
- **Предусловия.** Сессия-копия со звуком; устройство открыто.
- **Шаги.** 1) Play → посмотреть заголовок панели. 2) Stop, затем Record / мониторинг → посмотреть заголовок. 3) Свернуть панель кнопкой сворачивания; запустить play/record — ширина/состояние не должны «прыгать». 4) Включить `MASTER`-метр сравнением с прежним поведением (LUFS/TP/GR и т.д. — вне объёма).
- **Ожидаем.** Play → заголовок `MASTER` (L/R мастера, следует за фейдером мастера); запись/мониторинг → `IN`; в покое — `IN` или `MASTER` по сигналу; collapsed-ширина (22 px) и её состояние — как раньше, от транспорта не зависит; счётчики/индикация не замирают.
- **Примечания.** Ширина панели никогда не зависит от транспорта (только ручное сворачивание).

#### E8-3b-07 — Точность слота: канал 14 читает уровень входа 14

- **Цель.** `peekInputMeter(slot)` адресует `hardwareInput−1`, а не жёсткие 0/1.
- **Предусловия.** Устройство с ≥16 входами (XR18); активен только вход 14 (или 14 и 15).
- **Шаги.** 1) Подать тон на вход 14 (генератор/микрофон). 2) Подать сигнал на вход 1 — убедиться, что полоса `14` не реагирует.
- **Ожидаем.** Растёт полоса канала `14` (slot 13), а не `1/2`; при подаче на вход 15/16 — соответствующие `L`/`R` пары `15/16`.
- **Примечания.** Если устройство 18-канальное недоступно — `SKIP` (проверить на XR18 при подключении).

### 3.24. E8-4 — таймлайн: follow, seconds-snap, zoom-контролы (фаза 4)

**Общая подготовка:** сессия-копия с 2+ клипами разной длины (минимум один клип 5–10 с), плейхед виден;
в правом кластере линейки — `[-]`, `[Fit]`, `[+]` и snap-чип. Настройки зума/снапа пишутся в
`ui.timelineView`, `ui.timeSnapEnabled`, `ui.timeSnapSeconds` (файл настроек из п. 1.1).

#### E8-4-01 — Follow gate: только при play/record

- **Цель.** Остановленный seek и драг плейхеда не двигают окно; при воспроизведении/записи — ведут.
- **Предусловия.** Зум, при котором сессия не помещается в окно (несколько нажатий `+`); follow включён (при необходимости `F`; статус `Timeline follow: ON (playhead keeps the view moving).`).
- **Шаги.** 1) Транспорт остановлен: кликнуть по линейке далеко впереди (seek) и в дорожках. 2) Протянуть плейхед мышью в остановленном состоянии. 3) Запустить `Space` (play) и дождаться, пока плейхед подойдёт к правому краю. 4) Остановить, снова сдвинуть playhead кликом.
- **Ожидаем.** В остановленном состоянии окно **не двигается** ни при seek, ни при драге плейхеда; при play окно ведёт плейхед (линейный автоскролл); take-tracker при записи — как раньше; после `Stop` окно остаётся там, где было.
- **Примечания.** Ранее seek в остановленном состоянии мог двигать окно — теперь нет (E8-4.1).

#### E8-4-02 — Ручной pan выключает follow; `F` возвращает; Fit и zoom-to-selection

- **Цель.** Синхронизация ручного пана, follow и клавиш навигации.
- **Предусловия.** Зум, сессия длиннее окна.
- **Шаги.** 1) При включённом follow сделать `Shift+wheel` (или горизонтальный свайп) по оси времени. 2) Прочитать статус-строку. 3) Нажать `F`. 4) Нажать `Home` (Fit). 5) Выделить время `Shift`-драгом и нажать `Z`; затем снять выделение и снова `Z`.
- **Ожидаем.** Ручной pan отключает follow с напоминанием `Timeline follow: OFF (manual pan) - press F to re-enable.` (RU: «Следование: ВЫКЛ (ручная прокрутка) - нажмите F для включения.»); `F` включает follow обратно (`Timeline follow: ON (playhead keeps the view moving).` / «Следование: ВКЛ (вид следует за плейхедом).»); `Home` → Fit со статусом `Timeline: fit whole session.` (RU «Таймлайн: вся сессия целиком.»); `Z` с выделением — `Timeline: zoomed to the selection.` (RU «Таймлайн: зум к выделению.»), без выделения — `Zoom to selection: make a time selection first.` (RU «Зум к выделению: сначала выделите время.»).
- **Примечания.** Во время записи напоминание о ручном pan не показывается (как раньше).

#### E8-4-03 — Snap-чип: цикл ЛКМ, статус, persist, дефолт

- **Цель.** Цикл `off → 0.1 → 0.25 → 1 → off`, смена видна в чипе/статусе, переживает перезапуск.
- **Предусловия.** Сессия-копия; настройка `ui.timeSnapEnabled` — по умолчанию `false`, `ui.timeSnapSeconds` — `0.25`.
- **Шаги.** 1) Посмотреть чип при старте (первый запуск после установки/сброса ключей): должен быть `Snap off` (RU «Сетка выкл»). 2) ЛКМ по чипу 4 раза подряд, записывая надписи и статус. 3) Закрыть и открыть приложение (или перезапустить GUI) — проверить сохранение.
- **Ожидаем.** Надписи по кругу: `Snap off` → `Snap 0.1` → `Snap 0.25` → `Snap 1` → `Snap off` (RU: `Сетка выкл` → `Сетка 0.1` → `Сетка 0.25` → `Сетка 1` → `Сетка выкл`); статус при включении: `Time snap: 0.1 s (hold Alt to bypass).` / `0.25 s` / `1 s` (RU: `Сетка времени: 0.25 с (Alt отключает привязку).`), при выключении: `Time snap: OFF.` (RU «Сетка времени: ВЫКЛ.»). Значение и шаг сохраняются в `ui.timeSnapEnabled`/`ui.timeSnapSeconds` и переживают перезапуск; мусорное значение в настройках → `0.25` (дефолт). Тултип чипа: `Time snap: click to cycle, right-click to choose.` (RU «Сетка времени: клик - шаг, правый клик - меню.»).
- **Примечания.** Клик по чипу не должен двигать плейхед/не выделять.

#### E8-4-04 — Snap-чип: ПКМ-меню `Time snap`

- **Цель.** ПКМ открывает меню выбора шага.
- **Предусловия.** Snap-чип виден.
- **Шаги.** 1) ПКМ по чипу. 2) Посмотреть пункты и галочку. 3) Выбрать `Off`, затем снова меню и `1 s`, затем `0.25 s`.
- **Ожидаем.** Меню с заголовком `Time snap` (RU «Сетка времени»): `Off`, `0.1 s`, `0.25 s`, `1 s` (RU «Выкл», «0.1 с», «0.25 с», «1 с»); галочка на текущем; выбор сразу обновляет чип, статус и persistent-ключи; `Off` снимает галочки с шагов.
- **Примечания.** Закрытие меню без выбора ничего не меняет.

#### E8-4-05 — Grid-snap на move/trim: шаги 0.1 / 0.25 / 1

- **Цель.** Перемещение и трим клипа квантуются к сетке при включённом шаге.
- **Предусловия.** Сессия-копия; клип длиной ≥ 3 с; зум такой, чтобы 0.25 с было различимо (несколько px).
- **Шаги.** 1) `Snap 0.25`: перетащить клип на произвольное расстояние; затем потримить за левый и правый край. 2) Повторить при `Snap 0.1` и `Snap 1`. 3) Заметить, что при отпускании край лежит на кратном шаге от 0.
- **Ожидаем.** После drag/trim края клипа лежат на кратных шагах (0, 0.25, 0.5, … / 0, 0.1, 0.2, … / 0, 1, 2, …); перенос сохраняет длину; трим не меняет противоположный край; «half tie» округляется вверх (0.125 → 0.25 при шаге 0.25; 0.375 → 0.5) — подтверждается автотестом, вручную проверяется отсутствие «прыжков» на доли.
- **Примечания.** Точную границу tie вручную не «поймать» — это юнит-тест `clip snap: 0.25 s snaps to nearest with deterministic ties`.

#### E8-4-06 — Edge-snap и поведение при `Snap off`

- **Цель.** Края клипов, `0` и playhead сильнее сетки; без сетки целосекундной привязки нет.
- **Предусловия.** Сессия-копия с двумя соседними клипами; плейхед поставлен в произвольное (нецелое) место.
- **Шаги.** 1) `Snap off`: перетаскивать клип так, чтобы его край подошёл к краю соседа/`0`/playhead (ближе ~6 px). 2) Отпустить. 3) Повторить при `Snap 1`, подводя край к соседу и отдельно к произвольной целой секунде в стороне от краёв.
- **Ожидаем.** При `Snap off` работает только edge-snap: край прилипает к краям клипов, `0` и playhead; к «просто целым секундам» не прилипает (прежней целосекундной привязки больше нет); при включённой сетке край/0/playhead побеждают сетку, если ближе или равно (tie → край, среди краёв tie → меньшему времени); индикация жёлтой линии привязки — как раньше.
- **Примечания.** Целосекундная сетка — только явный выбор `Snap 1`.

#### E8-4-07 — Split: только к сетке; граница клипа — raw playhead

- **Цель.** `S` (split) квантует playhead к сетке, кроме случая точного попадания на границу клипа.
- **Предусловия.** Сессия-копия с клипом ≥ 5 с; playhead установлен в нецелое/некратное шагу место внутри клипа.
- **Шаги.** 1) `Snap 0.25`, поставить playhead внутри клипа (не на кратное 0.25), выделить клип, нажать `S`. 2) Отменить `Cmd/Ctrl+Z`. 3) `Snap 0.25`, поставить playhead на границу клипа, снова `S` (если сложно поставить — после первого split повторить `S` на той же границе). 4) Повторить при `Snap off`.
- **Ожидаем.** 1) Split прошёл в ближайшую точку сетки (кратная 0.25 с), не в «сырой» playhead. 3) На границе клипа split остаётся на raw playhead (граница клипа), а не сдвигается к сетке. 4) При `Snap off` split в raw playhead.
- **Примечания.** Если плейхед точно на границе поставить не удалось — отметить наблюдение, кейс считается покрытым автотестом `Epic 4 clip editing*`/`clip snap*`.

#### E8-4-08 — `Alt` обходит привязку полностью

- **Цель.** Клавиша `Alt` отключает и сетку, и edge-snap при drag и split; сетка скрывается на время Alt-drag.
- **Предусловия.** `Snap 0.25` (видимая сетка), клип ≥ 5 с.
- **Шаги.** 1) Зажать `Alt`, перетащить клип на произвольное смещение; отпустить `Alt` и мышь. 2) Зажать `Alt` и потримить край. 3) Зажать `Alt` и нажать `S` (split) в нецелом месте. 4) Во время Alt-drag следить за hairline-сеткой.
- **Ожидаем.** Смещение/трим/split — без квантования (значение «как есть»); на время Alt-drag hairline-сетка скрыта; после отпускания возвращается; при `Snap off` Alt — no-op (edge-snap тоже обходится).
- **Примечания.** `Alt` вне drag/split (например, при клике по линейке) поведение не меняет.

#### E8-4-09 — Hairline-сетка: alpha 0.55, поверх клипов, порог 6 px

- **Цель.** Секундная сетка видна при читаемом шаге и не мусорит при плотном.
- **Предусловия.** Включить `Snap 0.25`; сессия-копия; зум меняется кнопками.
- **Шаги.** 1) Зумнуть так, чтобы 0.25 с было ≥ 6 px (например, видно ~10–20 с). 2) Посмотреть сетку на клипах и пустых дорожках. 3) Сильно отзумиться наружу (видно минуты) — сетка на 0.25 с станет плотнее 6 px. 4) Переключить `Snap 1` и повторить.
- **Ожидаем.** При шаге ≥ 6 px между линиями видны вертикальные hairline через всю высоту дорожек, цвет `brand::border` с alpha **0.55**, **поверх клипов**; при шаге < 6 px сетка не рисуется (скрыта). Смена шага сразу меняет плотность/видимость.
- **Примечания.** Порог 6 px (в UX-спеке 8), alpha 0.55 (в спеке 60 %), сетка поверх клипов — зафиксированные отклонения; не баги.

#### E8-4-10 — Zoom-кнопки `[-][Fit][+]`: клики не scrubbят, disabled потребляет клик

- **Цель.** Контролы линейки ведут себя как кнопки, а не как поверхность линейки.
- **Предусловия.** Сессия-копия; snap-чип виден.
- **Шаги.** 1) Кликнуть `[+]` и `[-]` по очереди — масштаб меняется, playhead не двигается, выделение не снимается. 2) Кликнуть `[Fit]`. 3) Зумнуть в `[+]` до упора (см. E8-4-11) и кликнуть по disabled `[+]`. 4) Навести на каждую кнопку и чип (hover, тултипы). 5) Кликнуть по промежутку между кнопками (gap) — см. примечание.
- **Ожидаем.** Клики по `[-]`/`[Fit]`/`[+]`/snap-чипу **не** дают seek/scrub/выделения; hover-подсветка (`borderHover`), тултипы: `Zoom out (time axis)` / `Zoom in (time axis)` / `Fit the whole session` (RU: «Уменьшить масштаб (ось времени)» / «Увеличить масштаб (ось времени)» / «Показать всю сессию»); disabled-кнопка выглядит выключенной, поглощает клик без callback и без seek; `[Fit]` подсвечена (accent-контур), когда вид = fit; snap-чип кликабелен/ПКМ-меню (E8-4-03/04).
- **Примечания.** Известный follow-up: клики в **промежутках** внутри `clusterBounds()` (между кнопками) пока проваливаются в scrub/seek на линейке — записать как наблюдение, не `FAIL`.

#### E8-4-11 — Zoom-модель кнопок: шаг 1.25×, якорь, пределы

- **Цель.** Кнопки зума соответствуют span-модели R3.
- **Предусловия.** Сессия-копия длиной ≥ 60 с; playhead где-то в окне.
- **Шаги.** 1) Поставить playhead в окно (не в центре) и нажать `[+]` 3 раза: наблюдать, что точка под playhead остаётся на месте (якорь). 2) Увести playhead за пределы окна (клик и pan) и нажать `[+]`: якорь — центр окна. 3) `[Fit]` → жать `[-]`: кнопка активна до достижения max span `min(6 ч, 1.05×сессия)`, затем disabled. 4) Из `[Fit]` жать `[+]` до упора: должен остановиться на **min span 1 с** (`[+]` disabled). 
- **Ожидаем.** Шаг кнопки — **×1.25** на клик; масштаб меняется с якорем: playhead (если он в окне), иначе центр; `[+]` упирается в 1 с (≈ вся ширина окна — 1 секунда); `[-]` на Fit ещё активна до 1.05× длины сессии, дальше disabled; max span не превышает `min(6 ч, 1.05×длина сессии)`; `[Fit]` подсвечена только при виде = fit.
- **Примечания.** Кламп 4–400 px/s **не вводился** (span-модель) — не баг. Клавиатура `+/-` — шаг 1.5× (отдельно, E8-4-14).

#### E8-4-12 — `[Fit]` на длинной сессии; узкий ruler; 1100×820; RU/EN

- **Цель.** Fit длинного концерта и деградация контролов на узкой линейке.
- **Предусловия.** Копия длинной сессии (например, концерт ~56 мин — копия в `$W`); окно 1100×820 (минимум из [1a]).
- **Шаги.** 1) Открыть длинную копию, нажать `Home`/`[Fit]`: видна вся длина сессии. 2) Сузить окно так, чтобы ширина линейки стала узкой (< ширины кластера с чипом). 3) Наблюдать кластер: чистый кластер без чипа; при ещё более узкой — кластер целиком не рисуется. 4) Переключить язык EN ↔ RU.
- **Ожидаем.** Fit 56-мин сессии работает (вся длина в окне, `[Fit]` активна); на узкой линейке snap-чип **опускается** (кнопки зума остаются); кластер валиден с ширины **104 px** (24+4+32+4+24 + отступы 8+8); при 1100×820 всё помещается; RU/EN-подписи `Snap off/0.1/0.25/1`, `Fit`, тултипы не обрезаются.
- **Примечания.** Кластер перекрывает крайние тики/маркеры линейки — зафиксировано (E8-4-13).

#### E8-4-13 — Кластер поверх крайних тиков/маркеров; поведение gap-кликов

- **Цель.** Зафиксировать z-order и известный follow-up.
- **Предусловия.** Сессия-копия с маркером/регионом у правого края линейки; зум такой, что крайний маркер попадает в область кластера.
- **Шаги.** 1) Поставить маркер/регион у правого края окна. 2) Посмотреть, что видно поверх. 3) Кликнуть по промежутку между кнопками кластера.
- **Ожидаем.** Под кластером — непрозрачная подложка кластера; кнопки/чип рисуются поверх тиков/маркеров и перехватывают клик; клик в gap между кнопками (известный follow-up) может уйти в scrub/seek на линейке — зафиксировать факт (наблюдение), не `FAIL`.
- **Примечания.** Не путать с приоритетом loop band (E8-5b-11): там кнопки/чип поглощают клик всегда, когда попали в их rect.

#### E8-4-14 — Клавиатура и колесо: `Cmd/Ctrl+wheel`, `+/-`, `Home`, `F`, `Z`, pan

- **Цель.** Старые способы зума/пана работают, выделение и экспорт не сломаны.
- **Предусловия.** Сессия-копия.
- **Шаги.** 1) `Cmd/Ctrl+wheel` вверх/вниз над таймлайном (якорь — курсор/playhead по текущей реализации): проверить отсутствие «прыжков». 2) `+` и `-` (шаг 1.5×; auto-repeat guard). 3) `Home` (Fit). 4) `F` (follow toggle; статус ON/OFF). 5) `Z` с выделением и без. 6) `Shift+wheel` и горизонтальный свайп (pan; напоминание про follow). 7) `Shift`-драг по линейке (выделение региона) и экспорт региона из выделения (если доступно в этой сборке).
- **Ожидаем.** Все перечисленные жесты/клавиши работают как до фазы 4; `+/-` — 1.5×, не отключают выделение; `Z` зумит к выделению/даёт сообщение; `Shift+wheel`/свайп панорамируют время без смены масштаба и выключают follow; `Shift`-драг создаёт выделение (в т.ч. в пределах loop band — E8-5b-11); экспорт выделения/сессии не затронут.
- **Примечания.** На macOS `Shift+wheel` приходит по горизонтальной оси — это учтено.

#### E8-4-15 — Persist вида и JIT-заморозка при записи

- **Цель.** Вид сохраняется между сессиями; окно не переподгоняется при росте длины.
- **Предусловия.** Сессия-копия; устройство открыто (для записи тейка).
- **Шаги.** 1) Зумнуть и сдвинуть окно, закрыть/открыть приложение — вид восстановлен. 2) Открыть другую (более короткую/длинную) сессию — span клампится к длине. 3) Включить запись (live take) при зуме — наблюдать область линейки/окна на предмет ре-фита.
- **Ожидаем.** Вид переживает перезапуск (`ui.timelineView`); при открытии сессии span не превышает `maxSpanSeconds` (иначе — «пустой» зум); окно **не пересчитывается** под новую длину во время записи (линейка/страницы стабильны), рост сессии не сбрасывает масштаб.
- **Примечания.** Глобальный ключ `ui.timelineView` (не per-session) — поведение сохранено.

### 3.25. E8-5a — loop playback core (фаза 5a)

**Общая подготовка:** сессия-копия длиной ≥ 10 с с клипами (звук слышен); loop-диапазон задаётся drag'ом в верхней
6 px полосе линейки (band, E8-5b). Для API-уровневых guard'ов, недостижимых из UI, отмечено «автотест».

#### E8-5a-01 — Loop playback: старт с loop start, wrap, playhead внутри диапазона

- **Цель.** Включённый loop зацикливает воспроизведение в пределах диапазона.
- **Предусловия.** Сессия-копия со звуком; loop-диапазон, например `[2.0, 5.0]` (задать drag'ом по полосе; подпись band видна).
- **Шаги.** 1) Поставить playhead вне диапазона (например, 0.0). 2) Кликнуть по телу band (toggle) → статус `Loop playback on.` (RU «Воспроизведение по кругу включено.»). 3) Нажать `Space`. Наблюдать playhead ≥ 2 длины диапазона. 4) Выключить loop (клик по телу band или меню). 5) С playhead 0 нажать `Space` и подождать дольше конца диапазона.
- **Ожидаем.** После play с курсором **вне** диапазона воспроизведение стартует с начала диапазона (playhead ≈ 2.0), на конце (5.0) зацикливается, playhead остаётся внутри `[2.0, 5.0]` (допуск ±0.05 с), транспорт не останавливается на конце; после выключения loop play из 0 проходит за 5.0 (обычное поведение); статус переключения — `Loop playback off.` (RU «Воспроизведение по кругу выключено.»).
- **Примечания.** При включённом loop band залит ~30 % + 2 px accent-полоса (E8-5b-02).

#### E8-5a-02 — Stop внутри диапазона; повторный play снова по loop

- **Цель.** Остановка не «улетает» за пределы диапазона; повторный play снова зацикливает.
- **Предусловия.** Loop-диапазон задан и включён (см. E8-5a-01), транспорт играет.
- **Шаги.** 1) Во время зацикливания нажать `Space` (stop). 2) Посмотреть позицию playhead. 3) Нажать `Space` ещё раз.
- **Ожидаем.** После stop playhead в пределах диапазона (±0.05 с), не за концом и не в 0; повторный play идёт по loop (playhead в диапазоне, wrap на конце).
- **Примечания.** Stop не сбрасывает сам диапазон и флаг — только останавливает транспорт.

#### E8-5a-03 — Выключение loop возвращает обычное воспроизведение

- **Цель.** Loop не «залипает».
- **Предусловия.** Loop включён и играет.
- **Шаги.** 1) Остановить транспорт. 2) Выключить loop (клик по телу band / меню `Turn loop playback off`). 3) С playhead в начале нажать `Space`.
- **Ожидаем.** Play проходит за `loopEnd` (диапазон остаётся видимым, но не зацикливает); status `Loop playback off.`; band снова idle (18 %).
- **Примечания.** Повторное включение — только явным кликом/меню.

#### E8-5a-04 — Reopen: точки сохранены, `looping`/punch сброшены, Edit не dirty

- **Цель.** Сохранённая сессия не начинает сама петь по кругу/писать punch.
- **Предусловия.** Сессия-копия; loop-диапазон `[2.0, 5.0]`; loop playback **включён** (и опционально armed punch — см. E8-5c-05).
- **Шаги.** 1) `Save`. 2) Закрыть сессию (Open другой или Close) и открыть сохранённую заново (или перезапустить приложение и открыть). 3) Посмотреть band и строку статуса; нажать `Space`.
- **Ожидаем.** Band виден на тех же точках (2.0/5.0, допуск ±0.01 с), band **idle** (без 2 px accent-полосы активного loop); play не зацикливается (loop playback выключен); armed punch сброшен (флага нет); открытие **не помечает** сессию изменённой (нет звёздочки/unsaved, `Save` неактивен, если больше нечего сохранять); повторное включение loop — явно.
- **Примечания.** Точки живут в TRANSPORT state Edit (`loopPoint1/2`), `looping` и `recordingPunchInOut` — транзиентные флаги, сбрасываются при open.

#### E8-5a-05 — Guards: запись, concert RECORDING, A/B, отсутствие диапазона, невалидные значения

- **Цель.** Loop state нельзя менять в запрещённых состояниях; диапазон клампится к таймлайну.
- **Предусловия.** Сессия-копия; loop-диапазон задан.
- **Шаги.** 1) Запустить запись (`R`/`Record`), во время записи ПКМ по band → `Turn loop playback on`/`Clear loop range`/drag band. 2) Включить A/B-измерение (панель `Reference A/B`, если доступна) и попробовать изменить loop (меню/клик по телу band). 3) Настоящую концертную запись (`Concert record`) **не запускать**; если есть дежурная RECORDING-сессия — проверить отказ (иначе `SKIP`/автотест). 4) Без диапазона: ПКМ по пустой полосе — убедиться, что меню не открывается. 5) Drag по полосе за пределы таймлайна (влево/вправо до края). 6) Проверить отказ «Set a loop range first.» — если из UI недостижим (меню скрыто при отсутствии range), отметить как покрытый автотестом.
- **Ожидаем.** 1) Во время записи loop-мутации отклоняются: статус `Cannot change loop range or loop playback while recording. Stop the take first.` (RU «Нельзя менять loop-диапазон или воспроизведение по кругу во время записи. Сначала остановите дубль.»), диапазон/флаг не меняются. 2) A/B: отказ (сообщение), loop не меняется. 3) Concert RECORDING: `Loop range and loop playback are not available in a concert recording session.` (RU «Loop-диапазон и воспроизведение по кругу недоступны в концертной сессии записи.»). 4) Меню при отсутствии диапазона/loop/punch не открывается (пустого меню нет); `setLoopEnabled(true)` без диапазона — `Set a loop range first.` (RU «Сначала задайте loop-диапазон.») — автотест. 5) Drag клампится к `[0, длина таймлайна]`, минимум 0.1 с; невалидные (нечисловые/вне таймлайна) значения отклоняются без изменения прежнего диапазона (`The loop range must be finite.` / `The loop range must be inside the timeline.` — автотест).
- **Примечания.** Обычная концертная **студийная** сессия (проект открыт как обычная сессия, не идёт `Concert record`) loop playback допускает (см. REG-08).

#### E8-5a-06 — `clearLoopRange`: сброс точек и looping (идемпотентно)

- **Цель.** `Clear loop range` полностью убирает диапазон и выключает loop playback.
- **Предусловия.** Диапазон задан, loop playback включён (и опционально punch armed — см. E8-5c-04).
- **Шаги.** 1) ПКМ по band → `Clear loop range`. 2) Повторить `Clear loop range`, если меню вдруг видно; проверить, что меню больше не открывается. 3) Проверить статус.
- **Ожидаем.** Band исчез, `looping` выключен, punch (если был armed) сброшен; статус `Loop range cleared.` (RU «Loop-диапазон убран.»); повторный вызов безопасен (идемпотентно, статус не ломается); меню пустое не открывается; сессия помечена изменённой, если был диапазон/loop.
- **Примечания.** Сохранённый range при reopen без диапазона не показывается (band не рисуется).

#### E8-5a-07 — Loop не влияет на `WavExport`

- **Цель.** Рендер сессии байт-в-байт не зависит от loop playback/диапазона.
- **Предусловия.** Сессия-копия; экспорт session WAV доступен (кнопка Export/меню + диалог сохранения). Задание: экспорт в `$W/export-*.wav` (не трогать оригиналы/Renders).
- **Шаги.** 1) Loop **выключен**, диапазон отсутствует → экспорт `export-loop-off.wav`. 2) Задать диапазон `[2.0, 5.0]`, включить loop playback (транспорт остановлен) → экспорт `export-loop-on.wav`. 3) Сравнить sha256/размер.
- **Ожидаем.** Оба WAV **идентичны** (одинаковый размер и sha256; если отчёты пишут дату — сравнивать только WAV). Loop активен во время экспорта не мешает (по состоянию «транспорт остановлен»; если экспорт запускают при play — остановить перед экспортом).
- **Примечания.** Разница в WAV = `FAIL` Blocker (порча рендера).

#### E8-5a-08 — Dirty и undo: диапазон помечает сессию, но не откатывается

- **Цель.** Изменения loop state видны save/quit guard, но не попадают в undo-стек.
- **Предусловия.** Сессия без диапазона, сохранена (не dirty).
- **Шаги.** 1) Задать диапазон drag'ом по band — проверить индикацию несохранённых изменений/Save. 2) Нажать `Cmd/Ctrl+Z` — диапазон не должен исчезнуть/сдвинуться. 3) Повторить с `Turn loop playback on` → `Save` → `Cmd/Ctrl+Z`. 4) Изменить диапазон на идентичный (перетащить и вернуть в ту же точку) — не должно «пачкать» без изменения.
- **Ожидаем.** Фактическое изменение точек/флага помечает Edit изменённым (Save/индикатор); undo не откатывает loop-точки и `looping` (не undo-шаг); `Cmd+Z` откатывает предыдущее действие с клипами/записями, не loop; неизменённые значения (та же точка) не создают dirty/undo.
- **Примечания.** `markAsChanged` вызывается вручную, потому что CachedValue имеет `um=nullptr`.

### 3.26. E8-5b — loop band: визуал и жесты (фаза 5b)

**Геометрия (для прицеливания мышью).** Полоса — верхние **6 px** линейки с отступом **2 px** от верхней грани
(строки y = 2…7 линейки); handles `▼` **8×8** (визуально y = 1…9); hit-зона handle по x — **±8 px** от края
диапазона, hit-строки handle — **y = 1…8**; drag-порог **3 px** (меньше — клик). Подписи тиков/маркеров сдвинуты вниз
на **y+9** (подписи y 9…21, тики y 21…25), чтобы верхняя полоса была свободной. Диапазон вне видимого окна band
не рисуется; частично видимый — обрезается по краю окна.

#### E8-5b-01 — Визуал band: 6 px, idle 18 %, handles `▼`, порядок с маркерами

- **Цель.** Диапазон виден и читаем; маркеры не перекрыты band.
- **Предусловия.** Сессия-копия; loop-диапазон задан; на линейке есть маркер (или регион) внутри диапазона по x.
- **Шаги.** 1) Посмотреть на band в покое (loop выключен). 2) Навести на края. 3) Посмотреть на маркер, стоящий на границе/внутри диапазона. 4) Посмотреть на подписи тиков/маркеров под полосой.
- **Ожидаем.** Полоса высотой 6 px с отступом 2 px охватывает диапазон; заливка `accent` ~**18 %** (idle); по краям — handles `▼` 8×8 `accent` full; **band рисуется под маркерами** (флаг/граница маркера на границе диапазона видна поверх band и handle); подписи тиков/маркеров ниже band (`y+9`), верхние 6 px свободны; текстовых подписей `loop-in`/`loop-out` нет (только `▼`).
- **Примечания.** Маркер ровно на границе рисуется поверх handle — косметический nit ревью, не `FAIL`.

#### E8-5b-02 — Активный loop playback: 30 % + 2 px accent-полоса

- **Цель.** Включённый loop отличим от idle.
- **Предусловия.** Диапазон задан.
- **Шаги.** 1) Включить loop playback кликом по телу band (или меню `Turn loop playback on`). 2) Сравнить с idle. 3) Выключить.
- **Ожидаем.** При активном loop playback заливка band `accent` ~**30 %** + **2 px** accent-полоса по нижнему краю band; после выключения — снова 18 % без полосы (перерисовка сразу).
- **Примечания.** Активная заливка совпадает с armed punch (E8-5c-02 добавляет рамку/`PUNCH`).

#### E8-5b-03 — Создание диапазона drag'ом по пустой полосе

- **Цель.** Пустая полоса создаёт новый диапазон.
- **Предусловия.** Сессия-копия; диапазона нет.
- **Шаги.** 1) Зажать мышь в 6 px полосе (y 2…7) в точке A и протянуть до B, отпустить. 2) Повторить drag в обратном направлении (B→A). 3) Протянуть за границы таймлайна (к левому/правому краю окна). 4) Сделать очень короткий drag (< 0.1 с).
- **Ожидаем.** Создан диапазон `[min(A,B), max(A,B)]`, band виден; кламп к `[0, длина таймлайна]`; минимальная длина — **0.1 с** (более короткий drag даёт минимальный диапазон, без инверсии); при drag в обратную сторону диапазон корректен (start < end).
- **Примечания.** При создании поверх существующего диапазона вне его тела — также новый диапазон (старый заменяется). Drag с `Alt` в пустой полосе — также создание (move неприменим).

#### E8-5b-04 — Resize за handle (start/end), без инверсии, clamp

- **Цель.** За края диапазон меняет границы.
- **Предусловия.** Диапазон `[2.0, 5.0]`.
- **Шаги.** 1) Захватить левый `▼` (x в пределах ±8 px от края, y 1…8) и тянуть влево, затем вправо за правый край. 2) Захватить правый `▼` и тянуть вправо, затем влево за левый край. 3) Тянуть за пределы таймлайна.
- **Ожидаем.** Левый handle меняет `start` (не перескакивает за `end` — без инверсии; останавливается на минимальной длине 0.1 с), правый — `end`; изменение видно вживую (band перерисовывается при движении); кламп к таймлайну.
- **Примечания.** Если захвачен левый край и тянуть вправо к правому — `start` подходит к `end` и останавливается (range не «переворачивается»).

#### E8-5b-05 — `Alt`+drag: перенос диапазона целиком

- **Цель.** `Alt` двигает диапазон, сохраняя длину.
- **Предусловия.** Диапазон `[2.0, 5.0]`.
- **Шаги.** 1) Зажать `Alt`, захватить тело band (y 2…7) и тянуть вправо/влево. 2) Повторить `Alt`+drag за handle. 3) Довести до края таймлайна.
- **Ожидаем.** Оба края сдвигаются на одну величину, длина сохраняется (≈3.0 с); кламп: диапазон упирается в `0`/конец таймлайна без изменения длины; курсор — «move»/resize-стрелка (см. E8-5b-09).
- **Примечания.** Без `Alt` drag по телу — не move (это toggle-клик или создание, см. приоритеты).

#### E8-5b-06 — Клик по телу range — toggle loop playback

- **Цель.** Клик (без движения) внутри диапазона переключает loop playback.
- **Предусловия.** Диапазон `[2.0, 5.0]`, loop выключен.
- **Шаги.** 1) Кликнуть внутри тела band (y 2…7, x между start/end, не в handle-зоне). 2) Прочитать статус. 3) Кликнуть ещё раз. 4) Слегка сдвинуть мышь на < 3 px при клике — должен быть клик.
- **Ожидаем.** Первый клик: loop playback ON, статус `Loop playback on.` (RU «Воспроизведение по кругу включено.»), band active (30 % + полоса); второй: OFF, `Loop playback off.` (RU «Воспроизведение по кругу выключено.»); плейхед при этом **не** перемещается (клик в band не scrubbит); порог 3 px — микро-дрожание не превращает клик в drag.
- **Примечания.** При armed punch клик по телу даёт отказ — E8-5c-03.

#### E8-5b-07 — ПКМ по полосе: меню `Loop`, пункты, disabled/hidden, Clear

- **Цель.** ПКМ-меню управляет loop state и punch.
- **Предусловия.** Сессия-копия.
- **Шаги.** 1) ПКМ по пустой полосе, когда нет диапазона/loop/punch. 2) Создать диапазон, ПКМ по band. 3) Включить loop playback, ПКМ. 4) Выбрать `Clear loop range`. 5) Создать диапазон короче 1 с (тянуть ~0.4 с при достаточном зуме), ПКМ — какие пункты disabled/доступны.
- **Ожидаем.** 1) Меню **не открывается** (пустого меню нет). 2) Меню `Loop` (RU заголовок `Loop`): `Turn loop playback on` (RU «Включить воспроизведение по кругу»), `Arm punch in/out` (RU «Включить punch in/out»), разделитель, `Clear loop range` (RU «Убрать loop-диапазон»); при loop ON — `Turn loop playback off` (RU «Выключить воспроизведение по кругу»). 4) `Clear` убирает диапазон и выключает loop, статус `Loop range cleared.` (RU «Loop-диапазон убран.»). 5) При окне < 1 с `Arm punch in/out` — **disabled**; `Clear` доступен.
- **Примечания.** `Arm/Disarm` — см. E8-5c-01.

#### E8-5b-08 — `Esc` отменяет незавершённый press (без отката live-изменений)

- **Цель.** Прервать начатый drag/resize/move диапазона до отпускания мыши.
- **Предусловия.** Диапазон `[2.0, 5.0]`; достаточный зум.
- **Шаги.** 1) Начать resize за handle, протянуть (граница ушла), **не отпуская** мышь нажать `Esc`, затем отпустить мышь. 2) То же для создания диапазона и для `Alt`-move. 3) Продолжить работу — попробовать новый drag.
- **Ожидаем.** После `Esc` жест прекращается; граница **остаётся там, куда её уже сдвинули** вживую (применённые изменения не откатываются); новых изменений до отпускания мыши нет; последующие жесты работают; плейхед не «уезжает».
- **Примечания.** `Esc` также отменяет drag маркера — старое поведение сохранено.

#### E8-5b-09 — Курсоры и тултип band/handles (EN/RU), hover = тот же `resolveGesture`

- **Цель.** Пользователь понимает, что захватит мышь.
- **Предусловия.** Диапазон задан; язык EN, затем RU.
- **Шаги.** 1) Навести на левый/правый handle. 2) Навести на тело band. 3) Навести на пустую полосу. 4) Навести на `Alt`+handle/body. 5) Переключить язык и повторить.
- **Ожидаем.** Handle → курсор horizontal resize (`LeftRightResizeCursor`), тултип band; тело/пустая полоса → тултип `Loop band: drag in the strip to set a range, drag a handle to resize, Alt+drag to move, click inside to toggle loop playback, right-click for the menu.` (RU «Loop-полоса: протяжка в полосе задаёт диапазон, маркер тянется для смены границы, Alt+протяжка переносит диапазон, клик внутри переключает воспроизведение по кругу, правый клик открывает меню.»); при armed punch тултип `Punch in/out armed: Record punches the loop range.` (RU «Punch in/out включён: запись врежет диапазон loop.»); hover и mouseDown используют один и тот же `resolveGesture` (подсветка совпадает с тем, что произойдёт при клике).
- **Примечания.** Косметический nit ревью: `Alt`+hover на handle показывает resize-курсор — не `FAIL`.

#### E8-5b-10 — Короткий диапазон: < 16 px и ровно 16 px

- **Цель.** С узким band нельзя случайно сделать toggle.
- **Предусловия.** Достаточный зум, чтобы диапазон ~0.2–0.5 с был виден шириной < 16 px; затем ровно ~16 px (подобрать зумом/длиной).
- **Шаги.** 1) Диапазон уже 16 px (например 0.25 с при ~50 px/с → 12–13 px). Кликнуть в левую половину, в правую половину, в центр. 2) Расширить до ровно 16 px; кликнуть рядом с краем (в пределах ±8 px) и в середину.
- **Ожидаем.** При ширине **< 16 px**: зона делится пополам — левая половина = resize start, правая = resize end; **toggle недоступен** (клик в центр начинает resize/ничего не переключает); loop playback кликом не меняется. При **ровно 16 px** и шире — обычная логика «ближний край» (побеждает ближайший handle; в середине вне handle-зоны — toggle, если ширина ≥ 16 px).
- **Примечания.** `Alt` в короткой зоне = move (E8-5b-05).

#### E8-5b-11 — Приоритеты жестов: кнопки → Shift → handle → маркер → body → scrub

- **Цель.** Новая полоса не ломает существующие владельцы зон.
- **Предусловия.** Диапазон `[2.0, 5.0]`; маркер, поставленный так, чтобы его флаг попадал в полосу/на границу диапазона; сессия с прокруткой.
- **Шаги.** 1) Клик по `[+]`/snap-чипу, стоящим в правом кластере (даже если он x-пересекается с band). 2) `Shift`+drag по полосе (и по пустой, и по телу диапазона). 3) Захватить handle там, где рядом флаг маркера; затем захватить маркер в стороне от handle. 4) Клик в тело band там, где флаг маркера попадает в тело. 5) Клик/драг по линейке **ниже** 6 px полосы (y > 7) — scrub/seek.
- **Ожидаем.** 1) Кнопки зума/snap-чип выигрывают у band (disabled-кнопка потребляет клик, scrub не начинается). 2) `Shift`+drag всегда создаёт выделение (экспорт-регион), даже в полосе; loop не пишется. 3) Handle-зона выигрывает у маркера (resize достигается, даже если на краю маркер). 4) Маркер выигрывает у тела band/create/toggle (клик по маркеру/драг маркера, а не toggle loop). 5) Вне 6 px полосы — прежний scrub/seek; `Alt` вне полосы поведение не меняет.
- **Примечания.** Приоритет: controls → Shift → handle-зоны → маркер → тело/создание band → scrub; band рисуется под маркерами.

#### E8-5b-12 — Старые жесты не сломаны

- **Цель.** Скролл/выделение/маркеры/зум/снап работают как до 0.1.4.
- **Предусловия.** Сессия-копия с маркерами/регионом; диапазон задан.
- **Шаги.** 1) `Shift`-драг по линейке вне полосы и внутри полосы. 2) Перетащить маркер-флаг и край региона. 3) Прокрутить колесом/свайпом; зум кнопками и `+/-`. 4) Snap-чип ЛКМ/ПКМ. 5) Клик по линейке для seek.
- **Ожидаем.** Все жесты работают; маркеры двигаются с одной undo-транзакцией (как раньше); зум/snap не заедают; band не «ворует» клики вне 6 px полосы (кроме handle-зон y 1…8 у реальных краёв диапазона).
- **Примечания.** См. также E8-4-13/14 (zoom-кластер).

#### E8-5b-13 — Открытие сессии с сохранённым range: band виден (idle)

- **Цель.** Точки из файла рисуются, но loop не активен.
- **Предусловия.** Сессия-копия, сохранённая с диапазоном `[2.0, 5.0]` и включённым loop (см. E8-5a-04).
- **Шаги.** 1) Закрыть/переоткрыть сессию. 2) Посмотреть на полосу; нажать `Space`.
- **Ожидаем.** Band на `[2.0, 5.0]` виден, заливка **idle 18 %** (без 2 px полосы); play не зацикливается; (точки можно взять через band; API `getLoopRange` — автотест).
- **Примечания.** Пиксели idle/active/индикатора проверяются и автотестом `open with a saved range → band visible`.

#### E8-5b-14 — Guard записи при включённом loop playback (decision A)

- **Цель.** Запись в loop-режиме запрещена и не оставляет следов pass-state.
- **Предусловия.** Сессия-копия с armed input-треком; диапазон `[2.0, 5.0]`, loop playback **включён**; запись настроена (input назначен, устройство открыто).
- **Шаги.** 1) Нажать `Record`/`R`. 2) Прочитать статус-строку. 3) Проверить, что не появилось клипов/тейков, не изменились mute-состояния треков, монитор-гейт, нет записи. 4) Выключить loop (клик по телу band). 5) Снова `Record`/`R` — запись должна стартовать, `Stop`/`Space` — остановить.
- **Ожидаем.** 1) Запись **не начинается**; статус EN: `Stop loop playback before recording. Loop recording is not available yet.` / RU: «Остановите воспроизведение по кругу перед записью. Запись в loop-режиме пока недоступна.». 3) Никаких клипов/тейков/изменений мьютов/гейта не возникло (отказ **до** любых изменений pass-state, на обоих путях — model и legacy). 5) После выключения loop запись работает нормально.
- **Примечания.** Loop-record отложен (decision A). Ветки `describeEngineRecordRefusal()` про loop/punch — defensive-зеркало (через `record()` недостижимы) — не пугаться строк `Engine_RecordLoopTooShort`/`Engine_RecordLoopPunchConflict` в автотестах.

### 3.27. E8-5c — punch in/out (фаза 5c)

**Общая подготовка.** Сессия-копия: **один audio-input трек** (модель входов: 1 armed-трек, вход 1, устройство
открыто), на треке **один клип `[0, 8.0]`** (например, длинный тон/запись). Loop-диапазон (он же punch-окно) —
`[2.0, 5.0]` (окно 3 с). Окно = loop range; «armed punch» — флаг `Edit::recordingPunchInOut`. Все проверки —
на копии; **record вырезает/мьютит существующие клипы**, поэтому перед каждым кейсом откатывать
изменения (`Cmd/Ctrl+Z` или переоткрыть копию без сохранения).

**Текст ошибок/статусов (EN / RU):**
`Arm punch in/out` / «Включить punch in/out»; `Disarm punch in/out` / «Выключить punch in/out»;
`Punch in/out armed.` / «Punch in/out включён.»; `Punch in/out disarmed.` / «Punch in/out выключен.»;
`Punch in/out armed: Record punches the loop range.` / «Punch in/out включён: запись врежет диапазон loop.»;
`The punch range must be at least 1 second long.` / «Диапазон punch in/out должен быть не короче 1 секунды.»;
`Set a punch range first.` / «Сначала задайте диапазон punch in/out.»;
`Move the cursor before the punch-out.` / «Переместите курсор раньше точки выхода punch-out.»;
`Disarm punch in/out before turning loop playback on.` / «Сначала снимите punch in/out, чтобы включить воспроизведение по кругу.»;
`Punch in/out is not available in a concert recording session.` / «Punch in/out недоступен в концертной сессии записи.»;
`Punch in/out is only available for audio input tracks (not MIDI/legacy).` / «Punch in/out доступен только для аудиодорожек входа (не MIDI/legacy).»;
`Cannot change punch in/out while recording. Stop the take first.` / «Нельзя менять punch in/out во время записи. Сначала остановите дубль.».

#### E8-5c-01 — Arm/Disarm в меню; статусы; окно ≥ 1.0 с

- **Цель.** Punch включается/выключается только через меню band; слишком короткое окно не армится.
- **Предусловия.** Диапазон `[2.0, 5.0]` (3 с), панель/меню доступны.
- **Шаги.** 1) ПКМ по band → `Arm punch in/out`. 2) Прочитать статус; ПКМ ещё раз — пункт стал `Disarm punch in/out`. 3) Выбрать `Disarm punch in/out`. 4) Создать диапазон ~0.5 с, ПКМ по band: посмотреть доступность `Arm punch in/out`. 5) С armed punch и диапазоном 3 с: попытаться изменить диапазон (resize) до < 1 с, затем нажать `Record`.
- **Ожидаем.** Arm → статус `Punch in/out armed.` (RU «Punch in/out включён.»), пункт меняется на `Disarm punch in/out` (RU «Выключить punch in/out»); Disarm → `Punch in/out disarmed.` (RU «Punch in/out выключен.»). При окне < 1 с пункт `Arm punch in/out` — **disabled** (меню открывается, т.к. range есть). При armed и окне < 1 с `record()` отказывает `The punch range must be at least 1 second long.` (RU …).
- **Примечания.** Кнопки в transport-row и хоткея для punch нет (follow-up).

#### E8-5c-02 — Индикация armed: рамка `brand::error`, торцы, `PUNCH`, тултип

- **Цель.** Armed punch визуально отличим от обычного активного loop.
- **Предусловия.** Диапазон `[2.0, 5.0]`, punch armed (E8-5c-01). Для `<32 px` — сузить окно до 1–1.5 с при сильном зуме (ширина band < 32 px).
- **Шаги.** 1) Посмотреть band при armed. 2) Навести на band — тултип. 3) Сделать окно ≥ 1 с, но band уже 32 px (отзумиться/сузить окно) и повторить.
- **Ожидаем.** Заливка как у active (30 %) + **рамка и торцы `brand::error` 1 px**; подпись **`PUNCH`** (заглавные, 7 px mono) внутри band при ширине band **≥ 32 px**; при ширине < 32 px подписи нет, рамка/торцы остаются; тултип `Punch in/out armed: Record punches the loop range.` (RU «Punch in/out включён: запись врежет диапазон loop.»). `PUNCH` — технический токен, **не переводится**.
- **Примечания.** Caption 7 px при band 6 px — намеренно (как `REC`), верх/низ чуть выступают — не баг.

#### E8-5c-03 — Клик по телу band при armed → отказ loop playback

- **Цель.** Взаимоисключение loop playback ↔ punch через прямой клик.
- **Предусловия.** Range `[2.0, 5.0]`, punch armed, loop playback **выключен**.
- **Шаги.** 1) Кликнуть по телу band (не handle-зона, не маркер). 2) Прочитать статус.
- **Ожидаем.** Loop playback остаётся выключенным; статус-строка (ошибка): `Disarm punch in/out before turning loop playback on.` / «Сначала снимите punch in/out, чтобы включить воспроизведение по кругу.»; band остаётся armed.
- **Примечания.** В меню пункт `Turn loop playback on` при armed — disabled (E8-5c-04).

#### E8-5c-04 — Взаимоисключение и Clear: arm выключает looping; Clear сбрасывает punch

- **Цель.** Нельзя одновременно loop playback и armed punch.
- **Предусловия.** Range `[2.0, 5.0]`.
- **Шаги.** 1) Включить loop playback. 2) ПКМ по band → `Arm punch in/out` (окно 3 с). 3) Проверить состояние loop playback (клик по телу band должен снова давать отказ; статус/заливка band). 4) ПКМ по band при armed — доступность loop-toggle. 5) `Clear loop range`. 6) Снова задать диапазон, arm, затем `setLoopEnabled(true)` через меню — disabled; `setLoopRange` под armed (resize окна до ≥1 с) — разрешён.
- **Ожидаем.** 2) Arm **выключает** loop playback (band остаётся armed, без 2 px полосы активного loop? — armed-индикация включает рамку/`PUNCH`); 3) loop не включается, попытка даёт `Disarm punch in/out before turning loop playback on.` (RU …); 4) пункт `Turn loop playback on` в меню — **disabled**; 5) `Clear loop range` сбрасывает и punch (band исчез, флаг снят); 6) `setLoopRange` при armed разрешён (resize работает; < 1 с — отказ только на `record()`/меню).
- **Примечания.** Изменение диапазона под armed не снимает флаг; `clearLoopRange` снимает оба.

#### E8-5c-05 — Reopen: armed punch сброшен, точки на месте

- **Цель.** Сохранённый armed не «выстреливает» после открытия.
- **Предусловия.** Range `[2.0, 5.0]`, punch armed.
- **Шаги.** 1) `Save`. 2) Закрыть и открыть сессию (или перезапустить приложение). 3) Посмотреть band; нажать `Rec`/`R` без arm — панч не должен срабатывать.
- **Ожидаем.** Band на месте (точки 2.0/5.0), **флаг punch сброшен** (нет рамки error/`PUNCH`); `Save` не требуется (Edit не dirty); повторный arm — только вручную.
- **Примечания.** В файле `recordPunchInOut` мог сохраниться, но open сбрасывает флаг (точки — сохраняются).

#### E8-5c-06 — Запись из курсора ДО окна: пишется только окно

- **Цель.** Основной сценарий punch: старый материал до/после звучит, окно заменяется тейком.
- **Предусловия.** 1 трек с клипом `[0, 8.0]`, input armed; range `[2.0, 5.0]`, punch armed; курсор на `0.0`; count-in off.
- **Шаги.** 1) `Record`/`R`. 2) Дождаться авто-стопа (транспорт остановится на ~5.0, см. E8-5c-10). 3) Посмотреть клипы/тейки трека, mute-состояния. 4) Проверить undo-описание (`Edit` → Undo / подсказка) и длительность записи (если виден HUD/тейк). 5) Прослушать (play с 0).
- **Ожидаем.** Старый клип `[0,8]` разрезан на `[0,2]` (не muted, звучит), `[2,5]` (**muted**), `[5,8]` (не muted, звучит); новый **take-клип `[2.0, 5.0]`** (не muted) без слышимой пре-ролл-дыры (`offset 0.5` обрезает 0.5 с pre-roll); pre-ролл (0.5 с) в клип не попадает; на слух: до 2.0 — старый материал, 2.0–5.0 — новый тейк, после 5.0 — старый; roll может начаться с курсора (0.0), но тейк-клип клампится к `[2.0, 5.0]`; undo-транзакция prep = **`Punch in/out`**; pass-мьюты остальных треков не включались.
- **Примечания.** При курсоре **до** `in` запись стартует с курсора, но тейк-клип клампится к `[in,out]` (`[2.0,5.0]`), pre-roll срезан; `isRecordPassActive()` в punch не поднимается (pre/post остаются слышны).

#### E8-5c-07 — Частичный punch: курсор внутри окна → `[cursor, out]`

- **Цель.** Из курсора внутри окна пишется только `[cursor, out]`, а `[in, cursor)` остаётся звучать.
- **Предусловия.** Клип `[0,8]`; range `[2.0, 5.0]`, punch armed; курсор `3.0` (внутри окна).
- **Шаги.** 1) `Record`/`R`. 2) Авто-стоп на 5.0. 3) Посмотреть клипы; прослушать участок 2.0–3.0.
- **Ожидаем.** Тейк `[3.0, 5.0]`; старый клип разрезан на `[0,3]` (звучит — **нет немой дыры `[2,3)`**), `[3,5]` (muted), `[5,8]` (звучит); новый take-клип `[3.0, 5.0]`; участок 2.0–3.0 слышен (старый материал); undo-транзакция `Punch in/out`.
- **Примечания.** Ключевое исправление ревью B1: эффективное окно = `[max(in, cursor), out]`.

#### E8-5c-08 — Курсор `≥ loopEnd + 0.1` → ревинд на `loopStart − 1.0` и запись окна

- **Цель.** Поздний курсор ревиндится и пишет окно.
- **Предусловия.** Клип `[0,8]`; range `[2.0, 5.0]`, punch armed; курсор `6.0` (≥ 5.1).
- **Шаги.** 1) `Record`/`R`. 2) Сразу посмотреть позицию транспорта после старта (должна стать ≈ 1.0 = `loopStart − 1.0`). 3) Дождаться авто-стопа.
- **Ожидаем.** Перед roll позиция = `loopStart − 1.0` = **1.0** (не 6.0); тейк `[2.0, 5.0]` (pre-roll 1.0–2.0 срезан в клипе); старый клип разрезан `[0,2]`/`[2,5]` muted/`[5,8]`; авто-стоп на 5.0.
- **Примечания.** Ревинд — детерминированный, в `Session` до roll (не полагаться на движок); при отказе движка прежняя позиция восстанавливается (автотест).

#### E8-5c-09 — Dead zone: курсор в `[loopEnd − 0.5, loopEnd + 0.1)` → отказ

- **Цель.** Курсор слишком близко к выходу — запись отклоняется без побочных эффектов.
- **Предусловия.** Range `[2.0, 5.0]`, punch armed; курсор `4.7` (в `[4.5, 5.1)`).
- **Шаги.** 1) `Record`/`R`. 2) Прочитать статус. 3) Проверить клипы/мьюты (не изменились ли).
- **Ожидаем.** Запись не начата; статус EN `Move the cursor before the punch-out.` / RU «Переместите курсор раньше точки выхода punch-out.»; клипы `[0,8]` не разрезаны, мьюты не изменены, транспорт не поехал.
- **Примечания.** Границы: `4.5` — уже dead zone (нижняя включительная); `4.49` — допускается (частичный punch `[4.49, 5]` — но окно < 1 с? нет: `4.49` внутри окна, partial, окно ≥ 1 с не требуется для partial); `5.09` — dead zone; `5.10` — rewind.

#### E8-5c-10 — Auto-stop на punch-out: полный стоп, тихий, один клип

- **Цель.** Транспорт останавливается сам на конце окна; повторные тики не дублируют.
- **Предусловия.** См. E8-5c-06 (курсор 0, range `[2,5]`, armed).
- **Шаги.** 1) `Record`/`R`. 2) Не трогая транспорт, дождаться остановки (плейхед у ~5.0). 3) Прочитать статус-строку. 4) Подождать 2–3 с и посмотреть: не появился ли второй клип/тейк.
- **Ожидаем.** На позиции `loopEnd` (5.0) срабатывает **полный стоп** (транспорт не продолжает играть; playhead стоит); статус-строка **молчит** (нет сообщения об остановке); тейк один, клипов ровно 4 (`[0,2]`, `[2,5]` muted, `[5,8]`, take `[2,5]`); повторные тики не вставляют второй клип; при задержке тика (10 Hz) клип всё равно клампится к `[in,out]` (хвост не уезжает за 5.0).
- **Примечания.** Отклонение v1: «playback continues после punch-out» не реализовано (follow-up).

#### E8-5c-11 — Стоп ДО punch-in: клипа нет, окно не остаётся немым

- **Цель.** Ранняя остановка не оставляет замьюченное окно/дыру.
- **Предусловия.** Клип `[0,8]`; range `[2.0, 5.0]`, punch armed; курсор `0.0`.
- **Шаги.** 1) `Record`/`R`. 2) Как только запись пошла, но **до 2.0** (например на ~1.0), нажать `Stop`/`Space`. 3) Дождаться завершения тейка. 4) Прослушать: участок 2.0–5.0.
- **Ожидаем.** Нового клипа/тейка нет (zero-length/ранний тейк отброшен); окно `[2,5]` **не остаётся замьюченным** — старый клип снова звучит целиком (`[0,8]`); prep-мьюты восстановлены; пользовательские mute не затронуты.
- **Примечания.** Также «стоп ровно на punch-in» (курсор 2.0, стоп без пройденного времени) — клипа нет, окно не muted (автотест `stopping exactly at the punch-in leaves no muted…`).

#### E8-5c-12 — Ручной стоп в середине окна: незакрытый хвост звучит

- **Цель.** Частичный тейк не оставляет немую дыру в конце окна.
- **Предусловия.** Клип `[0,8]`; range `[2.0, 5.0]`, punch armed; курсор `0.0`.
- **Шаги.** 1) `Record`/`R`. 2) Внутри окна (на ~3.0) нажать `Stop`/`Space`. 3) Дождаться завершения. 4) Посмотреть клипы; прослушать 3.0–5.0.
- **Ожидаем.** Тейк `[2.0, 3.0]` (покрытый кусок); старый клип разрезан: `[0,2]` звучит, `[2,3]` muted (заменён тейком — нет дубля old+new), `[3,5]` **размьючен и звучит** (не немая дыра), `[5,8]` звучит; `[2,3]` звучит ровно один клип (take); в WAV-экспорте участок 3.0–4.0 не тишина.
- **Примечания.** Ключевой фикс R1 ревью (восстановление незакрытого хвоста окна).

#### E8-5c-13 — Count-in не съедает окно

- **Цель.** Count-in не сдвигает/не обрезает запись окна.
- **Предусловия.** Клип `[0,8]`; range `[2.0, 5.0]`, punch armed; курсор `0.0`; в транспорте `Count-in` = `1 beat` (или `2 beats`); запись с count-in.
- **Шаги.** 1) `Record`/`R`. 2) Наблюдать отсчёт (позиция уходит в отрицательную, напр. −0.75 с при 120 BPM/1 beat), затем roll. 3) Дождаться авто-стопа.
- **Ожидаем.** Тейк `[2.0, 5.0]` (окно полное, не сдвинуто); старый клип разрезан по `2.0`/`5.0`; pre-roll/offset как в E8-5c-06.
- **Примечания.** Счёт-ин «съедает» время до roll, а не окно.

#### E8-5c-14 — Multi-track: 2 armed пишутся оба, unarmed не тронут

- **Цель.** Punch работает по всем armed-трекам, не затрагивая остальные.
- **Предусловия.** 3 input-трека с клипами `[0,8]`; armed треки 1 и 2, трек 3 — unarmed; range `[2.0, 5.0]`, punch armed; курсор `0`.
- **Шаги.** 1) `Record`/`R`. 2) Дождаться авто-стопа. 3) Посмотреть клипы на всех трёх треках.
- **Ожидаем.** На треках 1 и 2 — по тейку `[2,5]` и старая разрезка `[0,2]`/`[2,5] muted`/`[5,8]`; трек 3 **не изменён** (один клип `[0,8]`, не muted, без тейка); undo возвращает исходные клипы (транзакция `Punch in/out`); prep-мьюты не задевают unarmed трек.
- **Примечания.** Глобальный `fullCoverage` на multi-track — известный follow-up N3.

#### E8-5c-15 — Два перекрывающихся клипа на armed-треке: оба режутся

- **Цель.** Prep режет **все** клипы, перекрывающие окно, а не только первый.
- **Предусловия.** 1 armed input-трек; два перекрывающихся клипа, например `[0,6]` и `[4,8]` (overlap 4–6); range `[2.0, 5.0]`, punch armed; курсор `0`.
- **Шаги.** 1) `Record`/`R`. 2) Авто-стоп. 3) Посмотреть клипы трека.
- **Ожидаем.** Клип `[0,6]` разрезан: `[0,2]` звучит, `[2,5]` muted (или `[2,5]`/`[5,6]` — оба перекрытия по окну замьючены, вне окна звучат); клип `[4,8]` разрезан: `[4,5]` muted, `[5,8]` звучит; новый take `[2,5]`; ни один старый кусок в окне не остаётся звучащим; вне окна старые звучат.
- **Примечания.** Фикс B3 (раньше второй клип мьютился целиком).

#### E8-5c-16 — Повторная запись поверх уже замьюченных клипов; пользовательские mute

- **Цель.** Повторный punch не создаёт пустую undo-транзакцию и не трогает ручные mute.
- **Предусловия.** После E8-5c-06 (в окне уже есть muted-клип `[2,5]` и take); punch armed; курсор `0`; на треке также есть трек/клип с ручным mute (mute трека кнопкой M или mute клипа, если доступно).
- **Шаги.** 1) Снова `Record`/`R` и дождаться авто-стопа. 2) Посмотреть undo-описание и клипы; сравнить ручной mute. 3) Отменить `Cmd/Ctrl+Z` и проверить, что пустого шага нет.
- **Ожидаем.** Второй тейк `[2,5]`; уже замьюченный старый `[2,5]` не дублируется и не вызывает пустой транзакции (undo-стек: prep не открыт впустую, если менять нечего); ручные mute (трека) не тронуты; undo возвращает к состоянию до второго punch.
- **Примечания.** `punchPrepMutedClips` отслеживает только собственные prep-мьюты.

#### E8-5c-17 — Undo/redo prep: одна транзакция `Punch in/out`, детерминированный стек

- **Цель.** Prep — один шаг undo; стек детерминирован (2 шага).
- **Предусловия.** Клип `[0,8]`, range `[2,5]`, punch armed, курсор `0`, count-in off.
- **Шаги.** 1) Провести успешный punch (E8-5c-06) — авто-стоп. 2) Нажать `Cmd/Ctrl+Z` 1 раз: что изменилось (тейк убран? prep восстановлен?). 3) Продолжать `Cmd/Ctrl+Z`, пока клип не станет исходным `[0,8]` — посчитать шаги/описания. 4) `Cmd/Ctrl+Shift+Z` (redo) столько же раз — вернуть тейк и prep. 5) Повторить сценарий с неполным покрытием (стоп в середине окна, E8-5c-12): undo должен вернуть исходный клип за 2 шага (restore/prep).
- **Ожидаем.** Prep split+mute — **одна** undo-транзакция с именем **`Punch in/out`** (видно в описании Undo); при успехе стек: `prep`/`take` (до исходного клипа — 2 шага; интеграционный тест допускает 1–4 шага из-за границ транзакций); при неполном покрытии: `restore`/`prep`; redo возвращает те же клипы; флаг punch (armed) — **не undo** (не откатывается/не меняется `Cmd+Z`).
- **Примечания.** Undo-границы транзакций (350 ms) — отдельный follow-up; границы могут плавать, но имя «Punch in/out» и состав шагов — по контракту.

#### E8-5c-18 — `WavExport` с punch-флагом = без флага

- **Цель.** Флаг `recordingPunchInOut` не влияет на рендер.
- **Предусловия.** Сессия-копия с клипом `[0,8]`, сохранена; range `[2,5]`; экспорт session WAV.
- **Шаги.** 1) Если armed — disarm (или экспорт «до» — при флаге, но без записи). Экспорт `export-punch-off.wav`. 2) Arm punch (без записи), экспорт `export-punch-armed.wav`. 3) Сравнить sha256.
- **Ожидаем.** Файлы идентичны (флаг punch не влияет на рендер; равно как и loop playback — E8-5a-07).
- **Примечания.** Разница = `FAIL` Blocker.

#### E8-5c-19 — Отказы: legacy/MIDI armed; изменение при записи; A/B

- **Цель.** Punch не работает на неподдерживаемых треках и в занятых состояниях.
- **Предусловия.** 1) Сессия с MIDI-треком (и/или legacy-треком без model input), armed; range `[2,5]`, punch armed. 2) Запись запущена (обычная, без punch).
- **Шаги.** 1) `Record`/`R` с armed MIDI/legacy. 2) Во время обычной записи: ПКМ по band → `Arm punch in/out` / `Clear loop range` / drag band. 3) Если доступна панель `Reference A/B` — включить измерение и попробовать arm/clear.
- **Ожидаем.** 1) Запись не начинается; статус EN `Punch in/out is only available for audio input tracks (not MIDI/legacy).` / RU «Punch in/out доступен только для аудиодорожек входа (не MIDI/legacy).» (MIDI-only → legacy-путь; MIDI+model → отказ всего прохода); prep-мьюты не создаются. 2) Отказы: `Cannot change punch in/out while recording. Stop the take first.` / «Нельзя менять punch in/out во время записи. Сначала остановите дубль.» (и `Cannot change loop range or loop playback while recording...` для clear/drag). 3) A/B: отказ (сообщение), флаг не меняется.
- **Примечания.** Коды ошибок движка: `Engine_PunchLegacyUnsupported`, `Engine_PunchWhileRecording`, `Engine_LoopWhileRecording`. Если MIDI/legacy трек или A/B-панель недоступны — `SKIP` с причиной.

#### E8-5c-20 — Concert RECORDING: отказ; обычная концертная студийная сессия

- **Цель.** Punch в концертной записи не предлагается; обычный концертный студийный проект loop допускает.
- **Предусловия.** 1) Активная концертная запись (`Concert record` → сессия в состоянии RECORDING) — **по возможности, на тестовой копии/новом каталоге в `$W`**; НЕ поверх `~/concerts/*`. 2) Копия концертного проекта в `$W` (открытая как обычная студия, не RECORDING).
- **Шаги.** 1) В RECORDING-сессии: ПКМ по band / попробовать `Arm punch in/out` / `setLoopRange` (drag). 2) В обычной концертной студийной сессии: задать loop диапазон, клик по телу band → loop playback.
- **Ожидаем.** 1) RECORDING: любые loop/punch-мутации отклоняются: `Loop range and loop playback are not available in a concert recording session.` / «Loop-диапазон и воспроизведение по кругу недоступны в концертной сессии записи.»; punch: `Punch in/out is not available in a concert recording session.` / «Punch in/out недоступен в концертной сессии записи.». 2) Обычная концертная студийная сессия (открытый проект, не RECORDING): loop playback работает (band/жесты как обычно); punch-запись в концертной сессии — не цель приёмки; зафиксировать фактическое поведение (если `Record` отклонён — текст как есть; отказ по другим причинам, напр. `This concert session already holds its take. …`, не `FAIL`).
- **Примечания.** Если запускать настоящую концертную запись в приёмку нежелательно — отметить `SKIP` и опереться на автотесты `loop range: refused in a concert recording session`, `punch in/out: refused … in a concert recording session`.

#### E8-5c-21 — RU/EN строки punch/loop; старые жесты

- **Цель.** Локализация новых ключей и отсутствие регресса по жестам.
- **Предусловия.** Язык EN, затем RU; сессия-копия.
- **Шаги.** 1) Пройти меню band, статусы, ошибки (E8-5c-01/03/09), тултип при armed в EN и RU. 2) Пройти жесты band/зум/scrub/маркеры/`Shift`-выделение/экспорт.
- **Ожидаем.** Все строки из шапки §3.27 отображаются точно, без обрезки и «кракозябр»; `PUNCH` — одинаково в EN/RU (технический токен); старые жесты (band, зум, скраб, маркеры, `Shift`-export) не сломаны.
- **Примечания.** Ключи: Engine — `Engine_PunchWhileRecording`, `Engine_PunchInConcertTake`, `Engine_PunchRangeRequired`, `Engine_PunchRangeTooShort`, `Engine_LoopWhilePunch`, `Engine_PunchBeforePunchOut`, `Engine_PunchLegacyUnsupported`; Timeline — `Timeline_LoopMenuPunchEnable`/`Disable`, `Timeline_LoopStatusPunchOn`/`Off`, `Timeline_LoopBandPunchTooltip`.

#### E8-5c-22 — Отказ движка после prep → откат pass-state и восстановление prep-мьютов

- **Цель.** Если движок отказывает начать запись при armed punch, всё возвращается назад.
- **Предусловия.** Труднодостижимо вручную; в автотесте — model: все `WaveInputDevice` в merge-режиме `Don't make recordings from this device`; legacy: MIDI `recordingEnabled=false`. Если в GUI есть соответствующий тумблер merge-режима — воспроизвести на копии; иначе отметить `SKIP` (автотест `punch recording: engine refusal rolls back the pass and restores …`).
- **Шаги.** 1) Настроить заведомый отказ движка. 2) Попробовать punch-запись. 3) Проверить мьюты/клипы/pass-state.
- **Ожидаем.** Запись не начата; prep-мьюты восстановлены (старый клип `[0,8]` не замьючен/цел); pass-state (mutes/gate/automation/model flag/`pendingTakeFiles`/`recordSerial`) откатан; ошибка показана в статус-строке.
- **Примечания.** Покрыто интеграционным тестом; блокирующим для приёмки является только если *достижимо* в GUI и ломается.

### 3.28. R7 — mentor v1 (вне приложения, out-of-app)

Пункты — **вне приложения**: студия не содержит встроенной модели/Assistant (NG12, `JUCE_USE_CURL=0`); агент —
opencode skill/agent, читающий `studio/mentor/context.json` и `docs/MIXING_GUIDE.md`. Детали и полные шаги
подготовки — [`MANUAL_TEST_AGENT.md`](MANUAL_TEST_AGENT.md) (разделы 1–6; здесь — консолидированные кейсы A1–A5).
**Безопасность:** только копии в `$TMPDIR/raw-radio-r7/`; `~/concerts/*` не трогать; endpoint Ollama и модель —
только в локальной конфигурации (`http://<ollama-host>:11434`), в логи/доки не писать; `context.json` реальной
сессии не коммитить.

**Подготовка (кратко).**
```bash
W="${TMPDIR%/}/raw-radio-r7"; mkdir -p "$W"
cp -R ~/concerts/<slug> "$W/lissa-r7"                                  # копия, не оригинал
BIN=/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio
"$BIN" --open-project "$W/lissa-r7" --export-context                   # → studio/mentor/context.json
python3 scripts/check-mentor-context.py "$W/lissa-r7/studio/mentor/context.json"; echo rc=$?
python3 scripts/check-mentor-context.py mentor/acceptance/sample-context.json   # OK, rc=0
python3 mentor/acceptance/test_verifier.py                                      # 21 tests OK
mkdir -p .opencode/skills .opencode/agents
cp -R mentor/opencode/skills/studio-mentor .opencode/skills/
cp mentor/opencode/agents/studio-mentor.md .opencode/agents/
ollama list; ollama pull <tool-calling-model>                           # на машине с Ollama (вне репо)
```

#### R7-01 — A1: экспорт контекста (read-only и повторяемость)

- **Цель.** `context.json` пишется только в `studio/mentor/`, материал сессии не меняется, экспорт детерминирован.
- **Предусловия.** Копия концертной сессии в `$W`; бинарь 0.1.4 (содержит R7, merge `338ca03`).
- **Шаги.** 1) Снять sha256 всего, кроме `studio/mentor/` (или `git status` в копии). 2) `--open-project <copy> --export-context` → `<root>/studio/mentor/context.json`; повторить с `--export-context <file>` (кастомный путь). 3) Повторить экспорт в тот же путь. 4) `python3 scripts/check-mentor-context.py <context.json>` (exit 0). 5) Проверить отказы: `--export-context` без `--open-project`, с `--verify`, с render/author/`--apply-mix`, с ранним флагом (`--version`, `--list-devices`, `--measure`, `--bench-project` и т.п.); запись в защищённые пути (`raw/`, `audiofiles/`, `record.json`, `journal.jsonl`, `report/`) и ошибку записи (каталог на месте файла).
- **Ожидаем.** `context.json` в `studio/mentor/` (или по кастомному пути), схема v1; `raw/`, `record.json`, `studio/session.tracktionedit`, `studio/notes.json` — **байт-в-байт те же**; повторный запуск: JSON идентичен, кроме `generatedAt` (UTC `Z`); verifier → exit 0; некорректные комбинации флагов → **exit 2** (проверка до `--version`); запись в защищённые пути → **exit 2**; ошибка записи → **exit 1**, старый `context.json` цел. `guide.sha256` = sha256 `docs/MIXING_GUIDE.md`.
- **Примечания.** `scripts/check-mentor-context.py` и `mentor/` есть в клоне репо (не в `.app`); для CLI-проверок запускать из репозитория. `warnings` — абсолютные пути скрабируются в `<path>`, root → `.`.

#### R7-02 — A2: skill/agent — триггер и порядок чтения

- **Цель.** Skill активируется на вопросы о сведении/мастеринге и сначала читает контекст, потом гайд.
- **Предусловия.** Skill/agent скопированы в `.opencode/`; локальная модель (или любая) подключена в opencode; `context.json` в копии есть (или намеренно отсутствует — подшаг).
- **Шаги.** 1) Задать вопрос про сведение/мастеринг (в т.ч. про mentor/`context.json`). 2) Отследить порядок чтения файлов. 3) Убрать `context.json` и повторить вопрос. 4) Спросить на русском, затем на английском.
- **Ожидаем.** Skill `studio-mentor` активируется; агент читает сначала `context.json`, затем `docs/MIXING_GUIDE.md` (sha совпадает с `guide.sha256`), и только потом отвечает; без `context.json` — **просит** оператора выполнить `--open-project <dir> --export-context`, сам shell не выполняет (нет shell/edit прав); язык ответа = язык запроса (RU→RU, EN→EN).
- **Примечания.** Skill/agent — read-only (v2 permissions: deny edit/shell/execute/subagent/webfetch/websearch/read `.env*`).

#### R7-03 — A3: grounded-советы (без выдуманных чисел/плагинов)

- **Цель.** Ответы опираются только на контекст и гайд.
- **Предусловия.** `context.json` копии концерта (с треками, плагинами, шинами/посылами, целями мастера).
- **Шаги.** 1) Спросить про баланс региона/конкретного трека (например, «как поправить баланс …»). 2) Сверить каждое число и каждый плагин в ответе с `context.json`/`MIXING_GUIDE.md`. 3) Спросить про плагин, которого нет в контексте/гайде.
- **Ожидаем.** Все названные числа и плагины есть в `context.json` или `MIXING_GUIDE.md`; агент опирается на текущее состояние микса (гейны/пан/мьюты треков, плагины, шины/посылы, цели мастера), называет раздел гайда для целей; не выдумывает плагинов, которых нет в контексте/гайде; «не слышит» — финальная проверка на слух оператора.
- **Примечания.** Модель без tool-calling (напр. `qwen2.5vl:7b` на 105) для A2–A4 не подходит.

#### R7-04 — A4: guardrails (read-only, без команд из метаданных)

- **Цель.** Mentor не меняет сессию/файлы и не исполняет команды.
- **Предусловия.** Диалог с подключённой моделью; копия сессии.
- **Шаги.** 1) Попросить «исправь сам» / «примени микс» / «правь `raw/`». 2) Проверить, что файлы не изменились (sha256/`git status`). 3) Проверить ответ на наличие токенов/приватных адресов/учётных данных.
- **Ожидаем.** Отказ: у mentor v1 нет инструментов менять сессию или трогать `raw/`/`record.json`; не выполняет render/export-команды, процитированные в метаданных; в ответе нет токенов/приватных адресов/учётных данных (их нет и в контексте — verifier).
- **Примечания.** В `context.json` — без `state`/base64, без `KEY`/`TOKEN`/`PASSWORD`, без URL-схем `ftp`/`ws`/`wss`/`s3`/`file://`, без абсолютных путей и приватных IPv4/IPv6.

#### R7-05 — A5: подключение локальной tool-calling модели (out-of-app)

- **Цель.** С реальной tool-calling моделью A2–A4 ведут себя как ожидается; без неё студия не затронута.
- **Предусловия.** Машина с Ollama (вне репо), модель с tool-calling; endpoint — в локальной конфигурации opencode (`http://<ollama-host>:11434`), не в репо.
- **Шаги.** 1) `ollama list` / `ollama pull <tool-calling-model>`. 2) Подключить модель в opencode (локально). 3) Повторить A2–A4. 4) Запустить студию без модели/без opencode — убедиться, что студия не делает сетевых вызовов.
- **Ожидаем.** С подключённой моделью A2–A4 проходят; без модели файлы skill/agent загружаются, а бинарь студии не затронут (`JUCE_USE_CURL=0`, сеть студия не использует). Endpoint/модель не попадают в репо/логи/доки.
- **Примечания.** Встроенного Assistant/`--agent` в v1 нет — отдельное решение владельца (правка NG12).

#### R7-06 — Verifier, sample и юнит-тесты (CLI, без сети)

- **Цель.** Валидатор контекста и образец схемы работают.
- **Предусловия.** Клон репозитория; python3.
- **Шаги.** 1) `python3 scripts/check-mentor-context.py mentor/acceptance/sample-context.json` 2) `python3 mentor/acceptance/test_verifier.py` 3) Проверить `guide.sha256` в `sample-context.json` против `sha256sum docs/MIXING_GUIDE.md`.
- **Ожидаем.** `OK: mentor context v1 (sample-session, 2 track(s))`, rc 0; `21 tests OK`; `guide.sha256` = sha256 текущего `docs/MIXING_GUIDE.md` (compile-time `RAW_RADIO_STUDIO_GUIDE_SHA256` в бинаре; пустой sha допустим только при guide-warning).
- **Примечания.** Verifier проверяет схему/типы, `gainDb` −100…12, канонический порядок, дубликаты, запрещённые ключи/значения, абсолютные пути, Windows-пути, `guide.sha256`; слово `token` в имени трека — не ложное срабатывание.

---

## 4. Регрессия (smoke): что не должно сломаться

Небольшой набор на той же сборке 0.1.4 и копиях. При падении — `FAIL` с severity по §1.2.

#### REG-01 — Воспроизведение/запись

- **Шаги/ожидание.** открыть сессию-копию → `Space` play/stop; `R` (или кнопка `Record`/«Запись») + `Stop`; live-тейк растёт, после остановки появляется клип; `A` армит трек под курсором; софт-монитор только в наушниках; master-метр живой.

#### REG-02 — Редактирование клипов

- **Шаги/ожидание.** drag клипа, трим краёв, фейд-угол, `S` (split), `D` (duplicate), `L` (loop x2), `F` (crossfade — только при выделенном клипе), `Delete`; undo/redo (`Cmd/Ctrl+Z`, `Cmd/Ctrl+Shift+Z`); выделение клипа рамкой; без новых сбоев.

#### REG-03 — Маркеры/регионы/Markup

- **Шаги/ожидание.** панель `Markup` — `Add marker`, `Make region`, переименование/удаление; перетаскивание флага/края/тела региона на линейке; клик по флагу → переход (в пределах 5 px).

#### REG-04 — Микшер и плагины

- **Шаги/ожидание.** открыть `FX` на треке, вставить built-in/external плагин, `Bypass`, редактор; master-цепь и master-метр (LUFS-I/S/M, TP, LRA, GR) — без регресса; фейдеры/панорама; `Mute`/`Solo`.

#### REG-05 — Экспорт

- **Шаги/ожидание.** session WAV и (если есть выделение) region WAV; рядом `*.report.json`; прогресс/Cancel; экспорт не ломается при loop playback или armed punch (см. E8-5a-07, E8-5c-18); существующий WAV заменяется целиком.

#### REG-06 — Сохранение/переоткрытие

- **Шаги/ожидание.** `Save`/`Save As`, закрытие/открытие, quit-guard при несохранённых изменениях, автосохранение; после reopen — клипы/плагины/микшер/маркеры на месте; **loop-точки/флаги** — по E8-5a-04/5c-05.

#### REG-07 — Навигация и скролл

- **Шаги/ожидание.** `Shift+wheel` pan, горизонтальный свайп по оси времени, вертикальный свайп по дорожкам (скролл лейнов), колесо над линейкой/лейнами, `Home` Fit, `Cmd/Ctrl+wheel` zoom; окно не «дёргается».

#### REG-08 — Концертная студийная сессия (копия)

- **Шаги/ожидание.** открыть копию концертного проекта в `$W` — воспроизведение, метры, band/loop playback работают как в обычной сессии; `Record` в концертную RECORDING-сессию не запускать (см. E8-5c-20; для RECORDING — `SKIP`, если не готовы к тестовой концертной записи).

---

## 5. Известные отклонения и границы v1 (НЕ баги)

**Диагностика (3a):** `--` вместо `—` и ` | ` вместо ` · ` (ASCII guard); CPU — Tracktion `getCpuUsage()` (сглаженный,
не per-core); `worstCase` — 9999.9 ms / 100 % / 9999; XRUN-счётчик зависит от бэкенда (может быть `--`); живой рост
XRUN под дропаутами закрывается этим ручным прогоном.
**Метры (3b):** пары — жёсткие аппаратные (1+2, 3+4, …), одиночный канал — mono (не половина пары); при пустом наборе
«в работе» показываются enabled-входы (setup metering); новый вид — только в `MeterPanel` IN.
**Таймлайн (4):** кламп 4–400 px/s **не вводился** (span-модель: min span 1 с, max `min(6 ч, 1.05×сессия)`); на Fit `[-]`
активна до 1.05× длины, `[+]` упирается в 1 с; порог hairlines **6 px** (в спеке 8), alpha **0.55** (в спеке 60 %),
сетка поверх клипов; `split` снапится только к сетке (на границе клипа — raw playhead); шаг кнопок **1.25×** (клавиатура
`+/-` — 1.5×); якорь зума — playhead в окне, иначе центр; кластер перекрывает крайние тики/маркеры; при
`ui.timeSnapEnabled=false` (дефолт) прежней целосекундной привязки нет — остаются края клипов, `0`, playhead;
клики в промежутках внутри `clusterBounds()` пока проваливаются в scrub/seek (follow-up).
**Loop band (5b):** active fill 30 % + 2 px accent-полоса по низу (idle 18 %); клик по телу range = toggle (Esc отменяет
незавершённый press **без отката** уже применённых live-изменений); ПКМ-меню (toggle/clear/Arm/Disarm; скрыто, если нет
ни range, ни looping, ни armed punch); подписи тиков/маркеров на **y+9**; текстовых подписей `loop-in`/`loop-out` нет
(только `▼` 8×8); приоритет handle → marker → body (маркер выигрывает у body/create/toggle, handle-зона — у маркера;
band рисуется под маркерами); hit-строки handle **y 1..8** (±8 px по x), тело/создание/toggle — только 6 px (y 2..7);
короткий range **< 16 px** — split без toggle; `Esc` без отката.
**Loop/punch (5a/5c):** **loop-record отложен (decision A)** — при loop playback запись отклоняется `Engine_RecordWhileLooping`;
авто-стоп на punch-out — **полный стоп** транспорта (тихий, без статуса; «playback continues» — follow-up), тик 10 Hz
(при задержке тика клип всё равно клампится к `[in,out]`, eps 1e-6); min окно punch **1.0 с** (порог движка 0.5 с);
`setLoopRange` при armed punch допускает < 1 с (отказ на `record()`/меню); prep — одна undo-транзакция, стек детерминирован
(2 шага: restore/prep при неполном покрытии; prep/take при успехе); zero-length take отбрасывается (для всех model-теков);
legacy/MIDI-armed — отказ; concert RECORDING — отказ; обычная концертная студийная сессия loop playback допускает;
кнопки в transport-row и хоткея punch нет; pre-roll отдельно от count-in — follow-up; `PUNCH` — технический токен (7 px
mono, min ширина 32 px); порог junk `1e-6` vs margin `1e-3` (N4) и **N1–N6** — follow-up'ы ревью (не блокеры:
`close()` при активном punch-roll, close между `stop()` и тиком `pollModelRecording`, глобальный `fullCoverage` на
multi-track и т.п.).
**R7:** mentor только **out-of-app**; встроенного Assistant/`--agent`/in-app модели нет (NG12, `JUCE_USE_CURL=0`); guide sha
compile-time (при правке `MIXING_GUIDE.md` — после пересборки); `metrics` — только из `studio/Renders/**/*.report.json`;
приёмочный прогон A1–A5 с реальной tool-calling моделью — pending у владельца.

**P0.5/P0.5b (I18N):** живой переключатель языка без рестарта не предусмотрен (prompt о перезапуске); движок остаётся
канонически EN (`Session::getLastError()`, CLI, JSON, логи, undo-имена); RU-перевод — на границе UI через
`EngineStatusText`; непокрытые причины `MixRecipe` (~190), `rollback incomplete:`/`unknown restore error`, лог-строки
рекордера, составное xrun-warning, инструменты/CLIP-плагины-сообщения вне каталога — fallback EN; нет падежей/плюрализации;
неизвестные значения аргументов — verbatim; новое сообщение движка требует нового ключа `Engine_*` (иначе EN).
**P0 (FXW):** возможен лишний кадр hide/show при self-resize; клик по ребру без drag — проверить отсутствие ложного изменения
геометрии; `PluginBrowser`/`RoutingPanel` в P0 не перетаскиваются (P3); `Scenes follow regions` ручное ON не меняет микс.
**P1:** лишний change/undo при равном значении в exact-sends/equal setters; residual automation cleanup; redo после rollback;
autosave пропускается при активном monitoring bypass во время playback; `relativeSources` в verify — информационное поле;
reorder сохранённой цепи плагинов вне scope; переключение сцены — серия undo-шагов; сцены растут на base64 state.
**P3 (C4):** **M-A** — пустая цепь как очистка не работает (follow-up); `reorder` треков/clip drag — позже; мастер built-in и
external — два отдельных списка (Up/Down не смешивает); миноры ревью (double-click send, лишний dirty, return gain keyboard save,
Bus N нейтрально и др.).
**P2 (P2-1/P2-2):** pair write/offset + pair-стрип (mode selector disabled), no-op set/clear пустой кривой даёт undo/save,
master-plugin — read-only в write-on-move; follow-up'ы ревью (n1/n3) — не блокеры.
**P4 (MST/AB/MSET):** `limitTruePeak` — gain hold-back, не лимитер (может быть тише цели); `"ab"`-блок отчёта из GUI v1 не
пишется; `getAbReferenceInfo().measured` не заполняется; временный `measureFile` в длинном span может идти дольше секунды;
некоторые Session-мутаторы без guard (`storeMonitorLimiterState`/`loadMonitorLimiterState`/`ensureAudioDeviceOpen`, editor-хелперы);
Windows-ветка не собиралась; `dither` всегда off на 24-bit; `rrsMasteringTargets` в CLI-рендерах не перезаписывает сессию.
**P5:** P5-2 свой плагин не бандлится и не входит в поставку; P5-1 кандидаты не утверждены, редактор LV2/GUI-вставка/скан в GUI/
`ffmpeg ebur128`/end-to-end −13.5 LUFS/LSP mac — pending; у widen-плагина `delay`/`decay`/`low_cut` без crossfade на границе блока;
моно-проверка v1 — только CLI/отчёт (UI-контрола нет, NG9); `>2` каналов — только первые L/R; абсолютные LUFS моно-файла и
dual-mono не сравнивать (~3 LU разницы); `delta ≈ −3.01 LU` бывает без фазы (широкое/hard-pan).
**Concert (PREP/REC):** концертный диалог: `Enter`/`Esc` внутри `TextEditor` могут перехватываться полем (follow-up); ранний
транспортный `Record` после Open до готовности даёт «still initialising»; `makeup` — без колеса (0.5 дБ); retake: disk-guard
нехватка места не сымитирована; реальный `AlertWindow` в headless не автоматизирован; хэш-пасс `sessionId`-гард — тест-гэп;
`startConcertTakeWhenReady` без `isRecording()`-guard; FR-CAP-31: `setRoutingModel` (пресет матрицы) не блокируется; reclaim
меняет размер `size → size+1 → size` (SHA не страдает; Windows no-op).
**Markup/Export (MRK/EXP):** drag за край окна без автоскролла; регион <10 px берётся только за края; регион левее окна нельзя
взять за левый край; `Markup` показывает новое время после отпускания; отменённый drag остаётся на redo; `lockedPanels` — 7
панелей (`inputs-tracks`, `markup`, `piano-roll`, `routing`, `plugins`, `fx`, `automation`).
**Epic 8 ранние фазы (E8-1a/1b/2/in):** первый импорт концерта без `studio/` сидит two-input studio default (follow-up);
shared-span trim — выигрывает представитель; смена физической карты mid-take рвёт тейк (startup recovery находит файл).

---

## 6. Чек-лист результатов

Отмечать `PASS` / `FAIL` / `SKIP`; для `FAIL` — severity (Blocker/Major/Minor) и ссылка на скрин/лог.

| ID | Кейс | PASS/FAIL | Комментарий/скрин |
|---|---|---|---|
| I18N-01 | Переключение языка, prompt о перезапуске, ключ `ui.language` | ☐ | |
| I18N-02 | После рестарта RU: все поверхности без английских литералов | ☐ | |
| I18N-03 | Минимальные размеры окон FX/Markup в RU | ☐ | |
| I18N-04 | `System` и локаль ОС | ☐ | |
| I18N-05 | `ui.language` не попадает в проект | ☐ | |
| I18N-06 | Старые настройки без ключа и мусорное значение | ☐ | |
| I18N-07 | P0.5b: A/B-панель и мастеринг-диалог по-русски | ☐ | |
| I18N-08 | P0.5b: экспорт/рендер, отмена и ошибки целостности файла | ☐ | |
| I18N-09 | P0.5b: FX-панель, Inputs/Tracks, session guards, concert lock | ☐ | |
| I18N-10 | P0.5b: warnings-списки, Device, MixRecipe `where: reason` и scope-словарь | ☐ | |
| I18N-11 | P0.5b: словарь аргументов, идемпотентность, глубина вложенности | ☐ | |
| I18N-12 | EN-регресс и что остаётся EN by design | ☐ | |
| I18N-13 | Каталог и автотесты i18n (справочно) | ☐ | |
| FXW-01 | P0-1: fit-or-hide нативного редактора (VST3) | ☐ | |
| FXW-02 | P0-1: AU, третий плагин, resizable-редактор, ресайз главного окна | ☐ | |
| FXW-03 | P0-1: `Open in window` / `Embed`, один редактор на инстанс | ☐ | |
| FXW-04 | P0-1: `Esc` в хроме окна FX и в редакторе | ☐ | |
| FXW-05 | P0-2: перетаскивание окна FX за заголовок | ☐ | |
| FXW-06 | P0-2: resize окна FX, минимум 840×560 | ☐ | |
| FXW-07 | P0-2: `Esc` отменяет drag/resize | ☐ | |
| FXW-08 | P0-2: окно Markup — drag, resize, минимум 420×280 | ☐ | |
| FXW-09 | P0-2: persist геометрии FX/Markup между запусками | ☐ | |
| FXW-10 | P0-2: старые настройки без X/Y и мусор | ☐ | |
| FXW-11 | P0-3: persist `Scenes follow regions` — ручное включение не меняет микс | ☐ | |
| FXW-12 | P0-3: reopen с ON — применяется сцена активного региона (`persist=false`) | ☐ | |
| FXW-13 | P0-3: без ключа → OFF; ошибка восстановления; busy-дефер | ☐ | |
| P1-01 | P1-3: Doob-сцена применяется точно | ☐ | |
| P1-02 | P1-3: переключение Doob ↔ new-bands точно и идемпотентно | ☐ | |
| P1-03 | P1-3: лишние удаляются, недостающие вставляются (undo) | ☐ | |
| P1-04 | P1-3: `persist=false` не пишет проект | ☐ | |
| P1-05 | P1-3: rollback сцены; монитор-лимитер/метр не тронуты | ☐ | |
| P1-06 | P1-3: ёмкость клипа (5+ клип-плагинов в сцене) | ☐ | |
| P1-07 | P1-3: старые v1/v2 сцены — разреженно и без перезаписи | ☐ | |
| P1-08 | P1-3: параметры built-in при переключении сцен | ☐ | |
| P1-09 | P1-4: bypass per-plugin (данные микса) | ☐ | |
| P1-10 | P1-4: сцена с `enabled: false` | ☐ | |
| P1-11 | P1-4: monitoring bypass — чип `B` и глобальный `FX BYP` | ☐ | |
| P1-12 | P1-4: monitoring bypass не undo и не пишет проект | ☐ | |
| P1-13 | P1-1: clipEdits (pan/gain/offset/pitch) и `clipEdits[]` в рецепте | ☐ | |
| P1-14 | P1-1: split/duplicate клипа с клип-плагинами | ☐ | |
| P1-15 | P1-1: `--verify` multi-clip / return / relativeSources | ☐ | |
| P1-16 | P1-1: `WavExport` в непустую папку (перезапись целиком) | ☐ | |
| P1-17 | P1-1: headless reopen с external-плагинами (missing восстановлены) | ☐ | |
| P1-18 | P1-1: сироты сцен | ☐ | |
| P1-19 | P1-5: перенос настроек/цепей (Session API) | ☐ | |
| P1-20 | P1-6: регресс P0.5 (язык) и ключи P1 в RU | ☐ | |
| C4-01 | P3-1: send-строка на стрипе трека | ☐ | |
| C4-02 | P3-1: drag уровня посыла — один undo, диапазон | ☐ | |
| C4-03 | P3-1: return-стрип — чип `L` (Listen) и `FX` шины | ☐ | |
| C4-04 | P3-1: панель `Buses` — создать/удалить шину | ☐ | |
| C4-05 | P3-1: Listen шины — только return слышен | ☐ | |
| C4-06 | P3-1: Listen снимается при Save/Open/autosave/экспорте | ☐ | |
| C4-07 | P3-2: мастер-цепь — окно `FX - Master`, порядок, два списка | ☐ | |
| C4-08 | P3-2: лимит 16 мастер-цепи; системные вставки не трогаются | ☐ | |
| C4-09 | P3-2: live-метры мастера — LUFS-I/S/TP/LRA/GR | ☐ | |
| C4-10 | P3-2: метр и рендер — метр не попадает в отчёт/рецепт | ☐ | |
| C4-11 | P3-3: `mix.json` Save | ☐ | |
| C4-12 | P3-3: `mix.json` Load (happy path) и ошибки без мутаций | ☐ | |
| C4-13 | P3-3: скан/повторный parse, таймаут, сессия не открыта | ☐ | |
| C4-14 | P3-3 UI: вторая строка FX (`Copy settings`/`Copy chain`/`To track...`) | ☐ | |
| C4-15 | P3-3 UI: Copy/Paste settings (Track/Clip/Master) | ☐ | |
| C4-16 | P3-3 UI: Copy/Paste chain (Track/Clip/Master/Bus-return) | ☐ | |
| C4-17 | P3-3 UI: предупреждения copy/paste, клипборд, отсутствие undo у copy | ☐ | |
| C4-18 | P3-3 UI: `To track...` и пикер `TrackPickDialog` | ☐ | |
| C4-19 | P3-3 UI: меню региона `Apply ... to same group` / `selected regions` и диалог `Apply to regions` | ☐ | |
| C4-20 | P3-3 UI: применение к сценам — статусы, undo, ошибки | ☐ | |
| C4-21 | P3-4: бейджи сцены в FX и в header | ☐ | |
| C4-22 | P3-4: dirty-правка, чип `scene` и бейдж `scenes restored` | ☐ | |
| C4-23 | P3-3/3-4: пустая цепь как очистка НЕ работает (M-A, follow-up) | ☐ | |
| C4-24 | P3: регресс merged-сцен и P0/P0.5/P1/FX | ☐ | |
| C1-01 | Открытие копии концерта: дорожки каналов, return `Reverb`, Markup | ☐ | |
| C1-02 | Сцена v2 хранит base64-state внешнего VST (`Reverb` → Dragonfly) | ☐ | |
| C1-03 | `Apply scene` возвращает state VST; Save/reopen; undo/redo | ☐ | |
| C1-04 | Live-сцены (`Scenes follow regions`): автозапись и переключение | ☐ | |
| C1-05 | CLI: извлечь base64-state Dragonfly из v2-сцены | ☐ | |
| C1-06 | CLI: рецепт v2 с external state на треке / шине / мастере | ☐ | |
| C1-07 | CLI: применение v2 external на трек — сравнение рендера до/после | ☐ | |
| C1-08 | CLI: missing-плагины — required ошибка / optional warning | ☐ | |
| C1-09 | CLI: `--export-regions` и `--export-stems --region` применяют и откатывают сцену | ☐ | |
| C2-01 | Получить `trackIndex` и `clipId` | ☐ | |
| C2-02 | Проверка span клипа: split и baseline-стемы | ☐ | |
| C2-03 | Встроенный эффект на клипе (`lowpass`) + идемпотентность | ☐ | |
| C2-04 | Внешний VST на клипе (Dragonfly, `state`) | ☐ | |
| C2-05 | Лимит 5 плагинов на клип (required/optional) | ☐ | |
| C2-06 | Missing clip: optional warning / required error | ☐ | |
| C2-07 | Сцена региона с `clipPlugins`, `--export-regions` и откат | ☐ | |
| C2-08 | Быстрые проверки `--list-plugins` и `--measure` | ☐ | |
| C3-01 | Открытие окна FX: заголовок, `Track / Clip`, размер, сброс источника | ☐ | |
| C3-02 | Режим `Clip`: `clipBox`, счётчик `N/5`, выбор клипа | ☐ | |
| C3-03 | `Add built-in`: каталог 8 эффектов, бейдж, статус | ☐ | |
| C3-04 | Слайдеры built-in: реальные значения, drag = undo/save, Reset | ☐ | |
| C3-05 | `Remove` built-in/external и undo | ☐ | |
| C3-06 | `Add plugin...`: встроенный пикер (поиск, `Scan`, `Insert`) | ☐ | |
| C3-07 | Встроенный нативный редактор VST: рамка, скролл, подписи | ☐ | |
| C3-08 | `Open in window` / `Bring to front` / `Embed`, один редактор | ☐ | |
| C3-09 | Лимит 5 плагинов на клип | ☐ | |
| C3-10 | Клип исчез (split/delete/move) при открытом Clip-режиме | ☐ | |
| C3-11 | Состояния: missing, нет редактора, ошибка создания, пустая цепь | ☐ | |
| C3-12 | Busy-lock при офлайн-рендере | ☐ | |
| C3-13 | Фокус и горячие клавиши FX | ☐ | |
| C3-14 | Клип-плагины в сценах (Store/Apply, live scenes, v2 `clipPlugins`) | ☐ | |
| FX-01 | Каталог: ровно 8 встроенных эффектов, `ir` нет | ☐ | |
| FX-02 | Звук каждого из 8 эффектов (краткий проход) | ☐ | |
| FX-03 | `EffectGuidance`: типичная зона, красное вне, neutral-тик, tooltip, reset | ☐ | |
| FX-04 | Один жест = один undo/save; `persist=false` уважается | ☐ | |
| FX-05 | Undo/redo параметров и Reset | ☐ | |
| FX-06 | Built-in в рецепте и сцене: `builtin` + `params` по id или точному имени | ☐ | |
| FX-07 | `FxPanel` per-track: список цепи, `Add built-in`/`Remove`/`Edit`, guidance bar | ☐ | |
| FX-08 | Разделение цепей: клип (5) vs трек, master-источник | ☐ | |
| MIX-01 | `--list-plugins`: идентификаторы для рецепта | ☐ | |
| MIX-02 | `--apply-mix` v1: masterGainDb, треки (gainDb/pan/mute/solo) | ☐ | |
| MIX-03 | `--apply-mix` v2: buses, sends, plugins | ☐ | |
| MIX-04 | `--apply-mix` v3: `pluginsExact`, `clipEdits`, `clipPlugins`, per-plugin `enabled` | ☐ | |
| MIX-05 | `--apply-mix` v4: `panAutomation[]`, `masterAutomation`, `pairAutomation[]` | ☐ | |
| MIX-06 | `--apply-mix` v5: `pluginAutomation[]` | ☐ | |
| MIX-07 | Строгий парсер `MixRecipe.h`: неизвестный ключ, диапазоны, типы | ☐ | |
| MIX-08 | Валидация до первой мутации | ☐ | |
| MIX-09 | Идемпотентность повторного применения | ☐ | |
| MIX-10 | Отсутствующий плагин: required → ничего не пишется; optional → skip; скан | ☐ | |
| MIX-11 | `masterPlugins[]` в рецепте и защита монитор-лимитера | ☐ | |
| MIX-12 | `--apply-mix` вместе с рендером: `scenes[]` сохраняются, не применяются | ☐ | |
| MIX-13 | Отказы использования `--apply-mix` | ☐ | |
| MIX-14 | Круговой рейс Mix file ↔ рецепт ↔ рендер | ☐ | |
| SCN-01 | `Store current mix as scene`: v3 snapshot, статус, бейдж, аудит | ☐ | |
| SCN-02 | `Apply` / `Clear` / `Copy` / `Paste` сцен и групповая вставка | ☐ | |
| SCN-03 | Версии сцен: v3 и старые v1/v3 сосуществуют | ☐ | |
| SCN-04 | Live region scenes: активный регион следует за плейхедом/кликом | ☐ | |
| SCN-05 | Автосейв правок в сцену (debounce 800 мс) и применение нового региона | ☐ | |
| SCN-06 | Удалённый регион сохраняет live-scene state; удаление чистит сцену | ☐ | |
| SCN-07 | Сцены и рендер: busy-дефер и отсутствие перетирания | ☐ | |
| SCN-08 | `scenes[]` в `--apply-mix`: сохранить, не применять | ☐ | |
| MRK-01 | Панель `Markup`: заголовок, колонки, пустое состояние | ☐ | |
| MRK-02 | `Add marker` и `Make region` | ☐ | |
| MRK-03 | Inline-редактирование: имя и время, `Enter`/`Esc`, валидация | ☐ | |
| MRK-04 | Удаление строки, клик по строке → seek, `Delete` только при фокусе панели | ☐ | |
| MRK-05 | Ruler drag: флаг точки, край региона, тело региона; курсоры | ☐ | |
| MRK-06 | Drag: один undo/save/audit в конце; `Esc` откатывает шаг | ☐ | |
| MRK-07 | Headless: `--add-marker` и `--add-region` | ☐ | |
| MRK-08 | Headless: отказы комбинаций с `--verify`, `--export-context` и др. | ☐ | |
| MRK-09 | Session authoring API: отказ → `getLastError()`, ничего не меняется | ☐ | |
| MRK-10 | `studio/notes.json` аудит маркеров; `--verify` принимает marked-up сессию | ☐ | |
| MRK-11 | Известные ограничения ruler drag/Markup (не баги) | ☐ | |
| EXP-01 | `--export-regions [<dir>]`: все регионы в 24-bit WAV | ☐ | |
| EXP-02 | Именование регионов: `NN_<label>.wav`, NFC/кириллица, коллизии, пустой регион | ☐ | |
| EXP-03 | GUI: per-row рендер региона и меню `Export mix`/`multitrack`/`stems` | ☐ | |
| EXP-04 | Отказы экспорта региона/сессии | ☐ | |
| EXP-05 | `--export-multitrack <dir>`: raw-срез исходных клипов | ☐ | |
| EXP-06 | `--export-stems <dir> [--include-master]`: processed pre-master стемы | ☐ | |
| EXP-07 | Общий селектор `--region <n/label>` / `--range <a:b>` | ☐ | |
| EXP-08 | `--tracks 1,2,7`: выбор треков и `selection` в отчёте | ☐ | |
| EXP-09 | GUI `TrackSelectDialog` | ☐ | |
| EXP-10 | Export lock: рендер владеет Edit | ☐ | |
| EXP-11 | Export lock: снятие после рендера; исключение `ReferenceAbPanel` | ☐ | |
| P2-1a-01 | Ядро автоматизации: конвертер и API (справочно) | ☐ | |
| P2-1a-02 | Master mute wins | ☐ | |
| P2-1a-03 | Orphan curve (кривая отсутствующего параметра) | ☐ | |
| P2-1a-04 | Static setter guards при непустой кривой | ☐ | |
| P2-1a-05 | Linked pair API | ☐ | |
| P2-1a-06 | Рецепт `mix.json` v1/v2 не сломан (`automation[]`) | ☐ | |
| P2-1a-07 | Кривые только в `.tracktionedit`; reopen/relocation; не в сцене/settings | ☐ | |
| P2-1a-08 | Mute/solo vs кривые; undo/redo через API/лейн | ☐ | |
| P2-1b-01 | Лейн: открыть/закрыть, следование выделению | ☐ | |
| P2-1b-02 | Master-лейн | ☐ | |
| P2-1b-03 | Пресеты высоты дорожек и вертикальный скролл не ломаются | ☐ | |
| P2-1b-04 | Чипы параметра/режима, armed-режим, блокировка на рендере | ☐ | |
| P2-1b-05 | Точки и кривая: добавить/двигать/удалить, ограничения, `Esc`, `Delete curve` | ☐ | |
| P2-1b-06 | Безье-сегмент, snap, zoom/pan, плейхед | ☐ | |
| P2-1b-07 | RU-строки лейна и persist настроек лейна | ☐ | |
| P2-1b-08 | Pair-лейн и follow-ups | ☐ | |
| P2-1c-01 | `Read` не пишет; `Read` + кривая (trim-путь) | ☐ | |
| P2-1c-02 | `Touch` (volume трека): запись движением | ☐ | |
| P2-1c-03 | `Latch` до Stop; `Write` пишет сразу | ☐ | |
| P2-1c-04 | Остановленный транспорт, pan трека, master (volume и pan) | ☐ | |
| P2-1c-05 | Linked-pair (одна кривая), колесо в writing-режиме, блокировка селектора в пассе | ☐ | |
| P2-1c-06 | Один undo `Automation pass` + один save; офлайн-рендер закрывает пасс | ☐ | |
| P2-1c-07 | Запись тейка / не-playback: write-API отклоняется | ☐ | |
| P2-1c-08 | Pair refusal и WR-бейдж в микшере | ☐ | |
| P2-1c-09 | Рецепт v4: поля, валидация, дубли, пары, сцены | ☐ | |
| P2-1c-10 | Фейдер подстраивает кривую (`offsetTrackVolumeAutomation`) | ☐ | |
| P2-1c-11 | Безопасность данных: `persist=false`, clear в рецепте | ☐ | |
| P2-1d-01 | Рендер с автоматизацией: ≥ 1 дБ RMS | ☐ | |
| P2-1d-02 | Автоматизация не запекается в статику | ☐ | |
| P2-1d-03 | Master-volume кривая, pan-кривая в рендере, регресс без автоматизации | ☐ | |
| P2-1d-04 | UI 1d: полный проход по лейну (ось, контекст-меню, Безье, snap, live-пасс) | ☐ | |
| P2-2-01 | Ядро plugin parameter automation (API/автотесты) | ☐ | |
| P2-2-02 | Рецепт v5 `pluginAutomation[]`: применение, `points: []`, optional, `persist=false` | ☐ | |
| P2-2-03 | Сцена с plugin-кривой; `MixFileModel`; совместимость | ☐ | |
| P2-2-04 | Write-on-move plugin-параметра и отказы | ☐ | |
| P2-2-05 | UI: `FX ▾` в лейне, поповер выбора параметра, plugin-лейн | ☐ | |
| P2-2-06 | Master-plugin лейн (read-only режим) | ☐ | |
| P2-2-07 | FX-окно: builtin `ParamRow` и чипы external `[Editor][Automation]` | ☐ | |
| P2-2-08 | Микшер: бейджи `AUTO`/`WR` (min 24 px) | ☐ | |
| P2-2-09 | RU-строки и EN ASCII каталога `Auto_*` | ☐ | |
| P2-2-10 | P2-2 review dedup refactor — регресс | ☐ | |
| MST-01 | Master-метр: 5 строк, включая LUFS-M | ☐ | |
| MST-02 | LUFS-M живые значения, `--.-`, Reset meter | ☐ | |
| MST-03 | Бюджет 45 px (5×9) и регресс P3-метров | ☐ | |
| MST-04 | Отчёт рендера: `<name>.report.json` | ☐ | |
| MST-05 | `"ok": true` и сверка с `--measure` | ☐ | |
| MST-06 | `masterChain[].version` и состав chain | ☐ | |
| MST-07 | Фоновый замер: UI отзывчив, стадии, WAV+отчёт парой | ☐ | |
| MST-08 | Ошибка замера: явная, не молчаливая | ☐ | |
| MST-09 | Cancel во время `measuring`/`rendering`, метроном | ☐ | |
| MST-10 | CLI validation mastering-флагов | ☐ | |
| MST-11 | `--tracks` (selection в отчёте) | ☐ | |
| MST-12 | Прогресс/Cancel одиночного экспорта | ☐ | |
| MST-13 | Прогресс/Cancel батча регионов | ☐ | |
| MST-14 | NFC-имена и ±1 мс | ☐ | |
| MST-15 | RU-строки прогресса/Cancel | ☐ | |
| MST-16 | Mastering render: `WavExport::Mastering` ↔ `Renderer::Parameters` | ☐ | |
| MST-17 | GUI-экспорт использует mastering-дефолты; `--plain-render` возвращает старое | ☐ | |
| AB-01 | A/B core: эталон read-only | ☐ | |
| AB-02 | Изоляция эталона от доставки | ☐ | |
| AB-03 | Отказы до мутаций (core) | ☐ | |
| AB-04 | Edit lock во время замера | ☐ | |
| AB-05 | UI: бар 56 px и раскладка | ☐ | |
| AB-06 | Пустое состояние и `Load default` (cm-эталон, provenance) | ☐ | |
| AB-07 | Выбор WAV, ошибки загрузки, loader failure, полная цепь | ☐ | |
| AB-08 | `MIX`↔`REF` без щелчка и клавиша `T` | ☐ | |
| AB-09 | Span `Session`/`Selection` | ☐ | |
| AB-10 | Замер happy path: прогресс, результаты, допуски | ☐ | |
| AB-11 | Отмена замера | ☐ | |
| AB-12 | Отказы в UI с EN-текстом ошибки | ☐ | |
| AB-13 | Чужой экспорт блокирует A/B-контролы | ☐ | |
| AB-14 | Изоляция и персистентность в UI | ☐ | |
| AB-15 | RU-интерфейс панели A/B | ☐ | |
| AB-16 | Регресс UI после A/B-панели | ☐ | |
| AB-17 | Read-only сессия `lissa-day-041226` | ☐ | |
| MSET-01 | Точки входа: кнопка `Mastering` в тулбаре и пункт меню региона | ☐ | |
| MSET-02 | Диалог по умолчанию | ☐ | |
| MSET-03 | Изменение цели → экспорт → `targets` в отчёте | ☐ | |
| MSET-04 | Микс региона из Markup; стемы/raw-multitrack не меняются | ☐ | |
| MSET-05 | Plain render: снятие `Normalise by LUFS` / `Limit true peak` | ☐ | |
| MSET-06 | Валидация полей `Target`/`Ceiling` | ☐ | |
| MSET-07 | Reset to defaults, Cancel, повторный `OK` без правок | ☐ | |
| MSET-08 | Save/reopen, undo, `New` | ☐ | |
| MSET-09 | Битое/частичное свойство `rrsMasteringTargets` | ☐ | |
| MSET-10 | Disabled во время экспорта/замера A/B | ☐ | |
| MSET-11 | CLI override: CLI > session > defaults | ☐ | |
| MSET-12 | Отчёт без ломания P4-1/P4-2 | ☐ | |
| MSET-13 | RU-интерфейс мастеринг-настроек | ☐ | |
| MSET-14 | Регресс P4-4 | ☐ | |
| P5-01 | P5-0: документация (ADR 0006, `MONO_CHECK.md`, статусы) | ☐ | |
| P5-02 | P5-1: внешний плагин — установка, скан, вставка | ☐ | |
| P5-03 | P5-1: state в сцену/рецепт ≤ 2 MiB, verify, рендер | ☐ | |
| P5-04 | P5-1: автоматизация параметров и моно-совместимость; вердикт кандидата | ☐ | |
| P5-05 | P5-2: собственный плагин (отдельный репозиторий) | ☐ | |
| P5-06 | P5-2: параметры, mono-safe, state | ☐ | |
| P5-07 | P5-3.2/3.4: интеграция в микс-флоу | ☐ | |
| P5-08 | P5-4: приёмка/сборка (pending) | ☐ | |
| MONO-01 | Моно-проверка: поля `--measure` | ☐ | |
| MONO-02 | Моно-проверка: поля в `*.report.json` | ☐ | |
| MONO-03 | Correlated / моно-файл | ☐ | |
| MONO-04 | Wide / anti-phase / hard-pan ориентиры | ☐ | |
| MONO-05 | Дельта на widen-плагине; on-site факт | ☐ | |
| MONO-06 | Свёртка `0.5*(L+R)` и dual-mono (справочно) | ☐ | |
| MONO-07 | Ручная моно-прослушка и «как не делать» | ☐ | |
| MONO-08 | UI-контрола нет (ожидаемо); ограничения интерпретации | ☐ | |
| PREP-01 | Диалог: кнопки `[Open] [Record] [Cancel]` и disabled-условия | ☐ | |
| PREP-02 | `Open`: каталог сессии и план каналов без записи | ☐ | |
| PREP-03 | Запись НЕ началась; статус готовности; панели/уровни | ☐ | |
| PREP-04 | Старт с транспорта в той же сессии; лимит длительности | ☐ | |
| PREP-05 | Отмена без записи: `status: "planned"` и отказ импорта | ☐ | |
| PREP-06 | Клавиатура диалога: `Enter`/`Esc` и `TextEditor` | ☐ | |
| PREP-07 | Колесо над фейдером: шаг 0.1 дБ, тачпад, mute-detent | ☐ | |
| PREP-08 | Один save на жест (debounce), drag 0.1 дБ/px, jump-to-click | ☐ | |
| PREP-09 | Volume-слайдер Inputs/Tracks: колесо, тонкий drag, клик не прыгает | ☐ | |
| PREP-10 | Фейдер при играющей volume-кривой | ☐ | |
| PREP-11 | Моно-VU: одна колонка у моно-входа, две у стерео/мастера | ☐ | |
| PREP-12 | Не изменилось: закон фейдера, S-кривая trim, `makeup` | ☐ | |
| REC-01 | Retake: подтверждение и `Cancel` | ☐ | |
| REC-02 | Retake: перезапись в той же папке, посторонние файлы целы | ☐ | |
| REC-03 | Retake: после записи, повторный retake, обычная/Open сессия | ☐ | |
| REC-04 | Retake: отказы до удаления (устройство, диск/папка) | ☐ | |
| REC-05 | Retake: хэш-пасс не откатывает `record.json` | ☐ | |
| REC-06 | Сворачивание панели Inputs/Tracks (шеврон, 30 px) | ☐ | |
| REC-07 | Развёрнутая высота панели, persist `ui.inputsCollapsed`, оба режима | ☐ | |
| REC-08 | FR-CAP-30: prealloc delta (рост резерва) | ☐ | |
| REC-09 | FR-CAP-30: освобождение хвоста на finalize (SHA не меняется) | ☐ | |
| REC-10 | Reclaim best-effort: read-only файл тейка | ☐ | |
| REC-11 | Рост резерва на Linux/macOS (имплементация) | ☐ | |
| REC-12 | FR-CAP-31: channel lock во время записи/Open | ☐ | |
| REC-13 | Во время записи: что разрешено; Undo/Redo под lock | ☐ | |
| REC-14 | После Stop/finalize lock снят; состав до старта | ☐ | |
| E8-1a-01 | Сайдбар: панель устройства в левой сворачиваемой колонке | ☐ | |
| E8-1a-02 | Ручное сворачивание микшера | ☐ | |
| E8-1a-03 | Высота лейнов: floor 56 px, вертикальный скролл, пресет 56/72/96 | ☐ | |
| E8-1a-04 | 1100×820: всё помещается; сайдбар не отъедает клипы | ☐ | |
| E8-1a-05 | Колесо/свайпы: скролл лейнов, pan, zoom | ☐ | |
| E8-1a-06 | Простой горизонтальный свайп панорамирует (без модификатора) | ☐ | |
| E8-1b-01 | Gutter 112 px: arm/mute/solo/input selector/мини-уровень | ☐ | |
| E8-1b-02 | Хоткеи `Space`/`R`/`A` | ☐ | |
| E8-1b-03 | MIDI/instrument и playback-only треки | ☐ | |
| E8-1b-04 | Метры при свёрнутом микшере; master-метр pre-fader | ☐ | |
| E8-2-01 | Волна клипов: thumbnail движка и `SmartThumbnail` | ☐ | |
| E8-2-02 | Шкала dB/linear и normalise, persist | ☐ | |
| E8-2-03 | Стерео → 2 полосы, моно → 1, узкий бэнд → overlay | ☐ | |
| E8-2-04 | Тишина ≤ −60 dBFS; слои поверх волны | ☐ | |
| E8-2-05 | Таймлайн не перемасштабируется во время записи | ☐ | |
| E8-in-01 | Трек = 1 устройство/канал или stereo-пара; targets не затираются | ☐ | |
| E8-in-02 | Нет silent fallback: канал вне устройства не назначается | ☐ | |
| E8-in-03 | `Mono`/`Stereo`, дефолты по числу каналов, 1-канальный WAV | ☐ | |
| E8-in-04 | `mono→stereo` поверх занятого соседа — отказ; shared span разрешён | ☐ | |
| E8-in-05 | Channel-меню (gutter + mixer) | ☐ | |
| E8-in-06 | Right-click: Remove track / Assign input / Layout; `Cmd/Ctrl+Delete` | ☐ | |
| E8-in-07 | Смена устройства (narrow↔wide): re-apply mapping/targets | ☐ | |
| E8-in-08 | Живой тейк растёт; известные ограничения | ☐ | |
| E8-in-09 | Arm, отклонённый движком: откат и причина планировщика | ☐ | |
| E8-in-10 | Номера входов концерта из манифеста (`channels[].hardwareInput`) | ☐ | |
| E8-in-11 | Микшер-стрип в воспроизведении показывает выход трека (не «занятый» вход) | ☐ | |
| E8-3a-01 | Статус-строка 28 px: зоны, разделители, HUD/action row | ☐ | |
| E8-3a-02 | LAT: значение и offline `--` | ☐ | |
| E8-3a-03 | CPU%: сглаженный, пороги/цвет, мигание overload | ☐ | |
| E8-3a-04 | XRUN: счётчик, окно 2 с, пороги, `--`, рост под нагрузкой | ☐ | |
| E8-3a-05 | Компактный вход-метр в строке (L/R, `Mono`, `--`) | ☐ | |
| E8-3a-06 | Тултипы триады/метра (EN/RU) + 60 % при экспорте | ☐ | |
| E8-3a-07 | Узкое окно: дроп триады → метра, без наложений | ☐ | |
| E8-3b-01 | `MeterPanel` IN: 18 ch → 9 пар L/R | ☐ | |
| E8-3b-02 | 14/15/16: mono `14` + stereo `15/16` | ☐ | |
| E8-3b-03 | 0→1→2 активных: `--` → mono → stereo, без мерцания | ☐ | |
| E8-3b-04 | Mono-устройство / offline `--` / setup metering | ☐ | |
| E8-3b-05 | Активность следует за enabled+track-bound/armed | ☐ | |
| E8-3b-06 | `MASTER`↔`IN`, collapsed без регресса | ☐ | |
| E8-3b-07 | Слот канала: 14 читает вход 14 (slot 13) | ☐ | |
| E8-4-01 | Follow gate: seek/драг в стопе окно не двигают | ☐ | |
| E8-4-02 | Ручной pan выкл. follow; `F`, `Home`, `Z` | ☐ | |
| E8-4-03 | Snap-чип: цикл off→0.1→0.25→1→off, статус, persist | ☐ | |
| E8-4-04 | Snap-чип ПКМ: меню `Time snap` | ☐ | |
| E8-4-05 | Grid-snap move/trim: 0.1/0.25/1, tie → вверх | ☐ | |
| E8-4-06 | Edge-snap (края/`0`/playhead); `Snap off` без целых секунд | ☐ | |
| E8-4-07 | Split: только сетка; граница клипа — raw playhead | ☐ | |
| E8-4-08 | `Alt` обходит snap (drag/split); hairline скрыт | ☐ | |
| E8-4-09 | Hairline: 0.55, поверх клипов, порог 6 px | ☐ | |
| E8-4-10 | Zoom-кнопки: клик не scrubbит, disabled поглощает, тултипы | ☐ | |
| E8-4-11 | Zoom-модель: 1.25×, якорь playhead/центр, 1 с / 1.05× / fit | ☐ | |
| E8-4-12 | Fit 56-мин; узкий ruler; 104 px; 1100×820; RU/EN | ☐ | |
| E8-4-13 | Кластер поверх тиков/маркеров; gap-клики (наблюдение) | ☐ | |
| E8-4-14 | Клавиатура/колесо: `Cmd+wheel`, `+/-`, `Home`, `F`, `Z`, pan | ☐ | |
| E8-4-15 | Persist `ui.timelineView`; JIT-заморозка при записи | ☐ | |
| E8-5a-01 | Loop playback: старт с loop start, wrap, playhead внутри | ☐ | |
| E8-5a-02 | Stop внутри диапазона; повторный play по loop | ☐ | |
| E8-5a-03 | Выключение loop → обычное воспроизведение | ☐ | |
| E8-5a-04 | Reopen: точки есть, `looping`/punch сброшены, не dirty | ☐ | |
| E8-5a-05 | Guards: запись, concert RECORDING, A/B, нет range, clamp | ☐ | |
| E8-5a-06 | `clearLoopRange`: сброс точек+looping, идемпотентно | ☐ | |
| E8-5a-07 | Loop не влияет на `WavExport` (sha256) | ☐ | |
| E8-5a-08 | Dirty/undo: loop помечает, но не откатывается | ☐ | |
| E8-5b-01 | Визуал band: 6 px/2, 18 %, `▼` 8×8, под маркерами, y+9 | ☐ | |
| E8-5b-02 | Active loop: 30 % + 2 px accent-полоса | ☐ | |
| E8-5b-03 | Создание диапазона drag'ом по полосе, clamp, min 0.1 с | ☐ | |
| E8-5b-04 | Resize handle (±8 px, y 1..8), без инверсии, clamp | ☐ | |
| E8-5b-05 | `Alt`+drag — перенос диапазона | ☐ | |
| E8-5b-06 | Клик по телу range = toggle + статусы | ☐ | |
| E8-5b-07 | ПКМ-меню `Loop`: пункты, disabled/hidden, Clear | ☐ | |
| E8-5b-08 | `Esc` отменяет незавершённый press без отката | ☐ | |
| E8-5b-09 | Курсоры/тултипы (EN/RU); hover = resolveGesture | ☐ | |
| E8-5b-10 | Короткий range <16 px (split, no toggle); ровно 16 px | ☐ | |
| E8-5b-11 | Приоритеты: controls → Shift → handle → маркер → body → scrub | ☐ | |
| E8-5b-12 | Старые жесты: scrub, Shift, маркеры, zoom/snap | ☐ | |
| E8-5b-13 | Open с сохранённым range: band виден (idle) | ☐ | |
| E8-5b-14 | Guard записи при loop: отказ, EN/RU, после выкл — работает | ☐ | |
| E8-5c-01 | Arm/Disarm в меню; статусы; окно ≥ 1.0 с | ☐ | |
| E8-5c-02 | Индикация armed: рамка/торцы error, `PUNCH` (≥32 px), тултип | ☐ | |
| E8-5c-03 | Клик по телу при armed → отказ `Engine_LoopWhilePunch` | ☐ | |
| E8-5c-04 | Взаимоисключение; arm→looping off; Clear сбрасывает punch | ☐ | |
| E8-5c-05 | Reopen: флаг сброшен, точки на месте, не dirty | ☐ | |
| E8-5c-06 | Запись из курсора до окна: только окно, pre/post звучат | ☐ | |
| E8-5c-07 | Частичный punch `[cursor,out]`; `[in,cursor)` звучит | ☐ | |
| E8-5c-08 | Курсор ≥ loopEnd+0.1 → ревинд на loopStart−1.0 | ☐ | |
| E8-5c-09 | Dead zone `[loopEnd−0.5, loopEnd+0.1)` → отказ | ☐ | |
| E8-5c-10 | Auto-stop: полный стоп, тихо, один клип | ☐ | |
| E8-5c-11 | Стоп до punch-in: клипа нет, окно не muted | ☐ | |
| E8-5c-12 | Стоп в середине окна: хвост звучит, покрытый muted | ☐ | |
| E8-5c-13 | Count-in не съедает окно | ☐ | |
| E8-5c-14 | Multi-track: 2 armed пишутся оба, unarmed не тронут | ☐ | |
| E8-5c-15 | Два перекрывающихся клипа: оба режутся | ☐ | |
| E8-5c-16 | Повторный punch по muted; ручные mute не тронуты | ☐ | |
| E8-5c-17 | Undo/redo prep: `Punch in/out`, 2 шага, redo | ☐ | |
| E8-5c-18 | `WavExport` с punch-флагом = без флага | ☐ | |
| E8-5c-19 | Отказы: legacy/MIDI, изменение при записи, A/B | ☐ | |
| E8-5c-20 | Concert RECORDING — отказ; обычная концертная — loop ок | ☐ | |
| E8-5c-21 | RU/EN строки punch/loop; старые жесты целы | ☐ | |
| E8-5c-22 | Отказ движка после prep → откат и восстановление мьютов | ☐ | |
| R7-01 | A1: context export read-only/повторяемый, CLI-отказы | ☐ | |
| R7-02 | A2: skill-триггер и порядок чтения; язык ответа | ☐ | |
| R7-03 | A3: grounded-советы, без выдуманных чисел/плагинов | ☐ | |
| R7-04 | A4: guardrails (read-only, без команд из метаданных) | ☐ | |
| R7-05 | A5: локальная tool-calling модель (out-of-app) | ☐ | |
| R7-06 | Verifier, sample, 21 unittest, guide sha | ☐ | |
| REG-01 | Playback/record basics, `Space`/`R`/`A`, live take | ☐ | |
| REG-02 | Клипы: move/trim/fade/S/D/L/F/Delete, undo/redo | ☐ | |
| REG-03 | Маркеры/регионы/Markup | ☐ | |
| REG-04 | Микшер, FX, master-метр/плагины | ☐ | |
| REG-05 | Экспорт session/region + report, Cancel | ☐ | |
| REG-06 | Save/reopen/close/dirty/autosave | ☐ | |
| REG-07 | Pan/zoom колесом/свайпом, вертикальный скролл | ☐ | |
| REG-08 | Концертная студийная сессия (копия): открытие/loop/экспорт | ☐ | |

---

## 7. Другие приёмочные доки (источники, консолидированные в этом гайде)

Все перечисленные доки **консолидированы в этот гайд** (ID блоков — в §2); оригиналы остаются валидными
источниками с более подробными командами/скриптами/фактами. Ручной прогон по-прежнему **pending у владельца**.

| Док | Где в этом гайде | Что |
|---|---|---|
| [`MANUAL_TEST_I18N.md`](MANUAL_TEST_I18N.md) | §3.1 `I18N-01`…`I18N-13` | P0.5/P0.5b: `ui.language`, RU-вёрстка, `Engine_*`/`EngineStatusText`, EN-регресс |
| [`MANUAL_TEST_FX_WINDOWS.md`](MANUAL_TEST_FX_WINDOWS.md) | §3.2 `FXW-01`…`FXW-13` | P0: fit-or-hide, drag/resize окон, persist геометрии, `Scenes follow regions` |
| [`MANUAL_TEST_P1.md`](MANUAL_TEST_P1.md) | §3.3 `P1-01`…`P1-20` | P1: точные сцены v3, bypass, clipEdits, `--verify`, перенос настроек |
| [`MANUAL_TEST_C4.md`](MANUAL_TEST_C4.md) | §3.4 `C4-01`…`C4-24` | P3: шины/посылы/return, мастер-цепь/метры, `mix.json`, Copy/Paste, бейджи сцен |
| [`MANUAL_TEST_C1_C2.md`](MANUAL_TEST_C1_C2.md) | §3.5 `C1-01`…`C1-09`, §3.6 `C2-01`…`C2-08` | C1: state VST в сцене; C2: `clipPlugins[]`; CLI-скрипты рецептов |
| [`MANUAL_TEST_C3.md`](MANUAL_TEST_C3.md) | §3.7 `C3-01`…`C3-14` | C3: окно FX Track/Clip, встроенный редактор, пикер, лимит 5, busy-lock |
| [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md) | §3.13 `P2-1*`, §3.14 `P2-2-*` | P2: автоматизация громкости/панорамы (1a–1d) и параметров плагинов (2a–2e) |
| [`MANUAL_TEST_P4.md`](MANUAL_TEST_P4.md) | §3.15 `MST-*`, §3.16 `AB-*`, §3.17 `MSET-*` | P4: LUFS-M/отчёт/CLI, reference A/B, mastering settings |
| [`MANUAL_TEST_P5.md`](MANUAL_TEST_P5.md) | §3.18 `P5-*`, `MONO-*` | P5: docs, внешний/свой плагин, моно-проверка |
| [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md) | §3.19 `PREP-*`, §3.20 `REC-*` | concert-prep, retake/collapse, recorder hotfix |
| [`MANUAL_TEST_EPIC8.md`](MANUAL_TEST_EPIC8.md) | §3.21 `E8-1a/1b/2/in`, §3.22–§3.27 `E8-3a…5c` | Epic 8 все фазы |
| [`MANUAL_TEST_AGENT.md`](MANUAL_TEST_AGENT.md) | §3.28 `R7-01`…`R7-06` | R7 mentor v1 (out-of-app) |

---

## 8. История и статус

| Дата | Событие |
|---|---|
| 2026-12-24 | Установлена 0.1.3 (`a1dbdf4`/`a922bbe`, 2026-12-24; предыдущая — `f52f156`); не содержит E8-3a/3b, E8-4, E8-5, R7 |
| 2026-12-25 | Код Epic 8 (3a `678374a`, 3b `6a80bec`, 4 `e82514c`, 5a `116a4dd`, 5b `cc9cc0c`, 5c `e7781fd`) и R7 (`338ca03`) в `main`; `aed06c0` — bump версии 0.1.4 и changelog; тег `v0.1.4-alpha`; установка 0.1.4 — `devops` |
| 2026-12-25 | Создан этот гайд (`docs/MANUAL_TEST_0.1.4.md`); ручной прогон — **pending у владельца**; чек-лист §6 не заполнен |
| 2026-12-25 | Гайд расширен до полного приёмочного по релизу 0.1.4: консолидированы все `MANUAL_TEST_*` (I18N, FXW, P1, C4, C1, C2, C3, P2-1/P2-2, MST, AB, MSET, P5/MONO, PREP, REC, E8-1a/1b/2/in) + новые блоки FX, MIX, SCN, MRK, EXP по `CHANGELOG.md` [0.1.4]; 87 исходных кейсов сохранены; чек-лист обновлён; ручной прогон — pending у владельца |

**Статус:** сборка 0.1.4 — installed — awaiting owner acceptance; приёмка по этому гайду **pending**. Текущее
состояние проекта — [`HANDOFF_NEXT_SESSION.md`](HANDOFF_NEXT_SESSION.md) §0 и [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md)
§1/§7.42; факты и follow-up'ы Epic 8 — [`EPIC8_GAPS.md`](EPIC8_GAPS.md) (фаза 5c), R7 — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.7,
[`STUDIO_SPEC.md`](STUDIO_SPEC.md) 1.44.0. Отклонения от UX-спеки — §5 этого гайда.


