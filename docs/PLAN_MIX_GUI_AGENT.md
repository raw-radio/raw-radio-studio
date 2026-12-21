# raw-radio-studio — план: GUI-инструменты обработки, R6 и агент с внешней LLM

> **Статус:** план; **ни один пункт не начат** (кроме того, что уже лежит в `main`, см. §1).
> **Обновление 2026-12-15:** часть пакетов уже в `main` — **A1/A2** (FX-панель + `EffectGuidance`,
> `fd6ae9b`), **A8** (сцены регионов, `db666a2`), **стемы/мультитрек** (A7, `029abc6`),
> **R6-рендер** (§3, `4969faf`); статусы — у пунктов ниже и в `EPIC9_GAPS.md` §5.4k.
> Составлен 2026-12-14 после ручного сведения `~/concerts/concert-2026-12-12` headless-инструментами
> (`--export-regions`, `--apply-mix`, …; см. [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §6.1–6.2).
> **Требований с ID здесь нет:** GUI-панель, R6 и агент должны прийти в
> [`STUDIO_SPEC.md`](STUDIO_SPEC.md) **отдельным пакетом вместе с текстом требований** — как было с
> FR-CM-8 («ID присвоен с текстом спеки»). Этот файл — только план работ и критерии готовности;
> строка этого файла требованием не является.
> **Не переоткрывать:** сведение `concert-2026-12-12` уже выполнено через CLI-слой
> (`Session` / `MixRecipe`), а не в GUI. GUI и агент обязаны идти **через тот же слой**, что и CLI,
> чтобы один и тот же микс воспроизводился любым из трёх путей.

## 0. Рамки и принципы

- **Один слой мутаций на всех.** Ручной GUI, CLI (`--apply-mix`) и агент меняют сессию только через
  `Session` и JSON-рецепт (`src/studio/MixRecipe.h` + `MixRecipeApply.cpp`); своего «второго микшера»
  в GUI или у агента нет.
- **DSP детерминирован, LLM только выбирает параметры.** Числа (LUFS/TP, уровни, частоты) считает
  движок/`ffmpeg`, не модель.
- **`raw/` read-only** (`FR-CM-3`), правки — только в `studio/` и `.tracktionedit`.
- **Последнее слово за человеком** (подтверждение перед финальным рендером).
- **Без собственного DSP** (NG9): EQ/комп/реверб — встроенные эффекты Tracktion или внешние
  плагины; свои только утилиты вне аудио-пути (измерители/каталог подсказок).

## 1. Опора — что уже есть в `main` (`5f1b25f`)

| Что | Где | Коммиты |
|-----|-----|---------|
| Экспорт **размеченных регионов**: `--export-regions [<dir>]` (по умолчанию `<root>/studio/Renders`) + кнопка на строке региона в панели `Markup`; общий путь `RegionExport`, имена `RegionExportNaming` (`NN_<label>.wav`, NFC-кириллица сохраняется) | `src/studio/RegionExport*`, `src/main.cpp`, `src/ui/MarkerListPanel.cpp` | `0f59bf9` |
| Рецепт микса v1: `--apply-mix <mix.json>` — `tracks` (gain/pan/mute/solo), `buses` (cue-микс + return в мастер, плагины шины), `sends`, `plugins` (внешние по vendor+name; встроенные — `builtin`+`params`), `masterGainDb`, `automation`; строгая схема (неизвестный ключ — ошибка), валидация **до** мутаций, идемпотентность (повтор не плодит шины/плагины) | `src/studio/MixRecipe.h`, `MixRecipeApply.{h,cpp}` | `0663c9a` |
| Автоскан плагинов перед резолвом (только если рецепт называет внешний плагин) | `MixRecipeApply.cpp` (`ensurePluginsScanned`) | `d42eeee` |
| Сериализация экспортов (один рендер на Edit), безопасный таймаут, резолв плагинов до записи, `--list-plugins` (список identity для рецепта) | `src/main.cpp`, `RegionExport`, `MainComponent` | `eadf6fb` |
| Лок на время рендера: `EditActionLock.h` (`editlock::editActionsLocked`, `lockedPanels` — 5 панелей: Inputs/Tracks, Markup, piano-roll, routing, plugins) | `src/ui/EditActionLock.h`, `MainComponent` | `bd8bb3b`, `bfb5648` |
| Встроенные эффекты Tracktion: 8 типов (`reverb`, `delay`, `chorus`, `phaser`, `eq`, `compressor`, `lowpass`, `pitchshift`); `builtin` + `params` в рецепте; без `ir` (не зарегистрирован в пине) | `src/studio/BuiltinEffects.h`, `Session` (`getBuiltinPluginParameters`), браузер плагинов | `d79427d`, `a982e20` |
| Автоматизация громкости трека: `automation: [{trackIndex, points: [{time, db, curve}]}]`; `Session::setTrackVolumeAutomation` / `clearTrackVolumeAutomation` / `getTrackVolumeAutomation`; шкала фейдера через `decibelsToVolumeFaderPosition` (−60…+12 дБ, `curve` −1…+1) | `src/studio/Session.{h,cpp}`, `MixRecipe*` | `75c4bae` |

Мержи в `main`: `ed89b39` (инструменты, экспорт регионов, локи), `d6f8781` (встроенные эффекты),
`5f1b25f` (автоматизация). Тесты — в существующих бинарях (например `mix recipe: the v1 parser is
strict about versions, ranges and typos`, `mix recipe: a JSON recipe applies, repeats without
duplicates and spares raw/`, `built-in effects: a recipe inserts, configures and never duplicates
them`, `mix recipe: track volume automation applies, repeats and survives a reopen`, `region export:
the marked regions render into the output folder only`, `edit lock: every panel that writes to the
Edit is on the lock list`) [файл].

**Ограничения, о которых надо помнить (проверено в коде):**
- `solo` в **рендере намеренно отключается** (`soloBypassForRender`: экспорт обязан содержать все
  треки) — для замеров использовать `mute`, а не `solo`.
- Автоматизация выше **+6 дБ** фактически звучит как +6 дБ: `decibelsToVolumeFaderPosition` +
  параметр `volume` с диапазоном `0…1`, где `volumeFaderPositionToDB(1.0) = +6 дБ` (верхняя граница
  фейдера), хотя схема принимает до +12 дБ.
- Дубли `trackIndex` в `automation[]` — **последняя запись побеждает** (каждая заменяет кривую
  целиком).
- **Мастер-лимитер в офлайн-рендер не попадает** (by design, `§3.14`/FR-LIM): потолок задаёт только
  `masterGainDb`; true-peak проверяется замером.

## 2. Пакет A — GUI-инструменты обработки (ручное сведение/мастеринг)

Цель пакета: то же, что уже умеет CLI, но руками в окне — без JSON-файла и терминала, при этом
**каждое действие GUI оставляет сессию воспроизводимой тем же `mix.json`**.

### A1. FX-цепочка трека
**Статус 2026-12-15: доставлено** (`dca0e55`, `3fd93f3`, merge `fd6ae9b`) — `src/ui/FxPanel.{h,cpp}`:
оверлей трека (FX-чип на стрипе `MixerPanel` или кнопка тулбара), `Add built-in` / `Remove` / `Edit`,
цепи built-in + hosted; слайдеры в человеческих единицах с guidance-bar; `Session::removeBuiltinPlugin`
(undo), `setBuiltinPluginParameter` / `setMasterBuiltinPluginParameter` — одна undo-транзакция на
изменение, drag-gesture (`beginBuiltinParameterGesture` / `joinGesture` / `endBuiltinParameterGesture`)
= один undo + один save; `persist=false` уважается; `lockedPanels` = 6 (`fx`). Follow-up'ы ревью —
`EPIC9_GAPS.md` §5.4k.
- **Цель:** список эффектов трека — встроенные и внешние — добавить/удалить, редактор параметров
  built-in, кнопка **Edit** (окно плагина) для внешних; **один шаг undo** на действие.
- **Состав:** панель/секция «FX» в стрипе трека (или в существующей панели эффектов), источник данных
  — `Session::getTrackPlugins`, вставка — существующий путь `PluginBrowser`, для built-in — по
  `builtin::effects()`.
- **Человеческие единицы:** слайдеры с диапазонами и единицами — показывать **дБ** (нелинейные
  значения Tracktion), **«N:1»** для ratio, **мс** для attack/release, **Гц/кГц** для частот.
  Список параметров и их единиц — из живого плагина (`getBuiltinPluginParameters`), без дублирования
  каталога в коде.
- **Готовность:** добавить/удалить встроенный и внешний эффект, изменить параметр, undo/redo
  возвращают состояние; сохранение → переоткрытие сохраняет цепочку; внешний плагин открывается
  кнопкой Edit; `grep -c add_test` не растёт без нужды (чистая логика — юнит, GUI — нет).

### A2. Каталог подсказок `EffectGuidance` (данные + юнит-тесты)
**Статус 2026-12-15: доставлено** (`dca0e55`) — `src/ui/EffectGuidance.h` (pure: 8 типов, шкалы
`Linear` / `GainToDb` / `InverseRatio` / `Percent`, typical/neutral в raw, fallback; диапазоны из
живого `getBuiltinEffectParameters`); guidance-bar в `FxPanel` (typical-зона, красная вне, neutral-тик,
reset/двойной клик, tooltip label + hint + typical + default + range); тест `built-in effects: every
live parameter has guidance inside its range`.
- **Цель:** подсказки/«нормы» на шкалах параметров и метрах: **дефолт, типичный диапазон, tooltip,
  красные зоны** — чтобы новичок видел «норму», а не сырое число.
- **Форма:** заголовочный файл с данными (чистый, без GUI) + юнит-тесты; ключ — `builtin` id +
  id/имя параметра, для плагинов — по vendor+name (опционально); «красная зона» — диапазон,
  в котором значение почти наверняка ошибка (не запрет).
- **Стартовые значения (черновик, уточнить при реализации):**

  | Область | Подсказка |
  |---------|-----------|
  | EQ (полка/пик) | ±2–4 дБ; Q 0.7–1.4; срез низа 80–120 Гц (вокал/гитара) / 30–40 Гц (бас/бочка); «муть» 250–500 Гц; присутствие 2–5 кГц |
  | Компрессор | порог −24…−12 дБ (вокал −18…−14); ratio 2:1–4:1; attack 10–30 мс; release 80–200 мс; makeup 0…+3 дБ |
  | Реверб-шина | room 0.5–0.8; damping 0.3–0.6; dry 0; wet 0.8–1.0; width 0.8–1.0 |
  | Посылы | вокал −6…−4 дБ; snare/git −14…−12 дБ; toms −20 дБ |
  | Метры | отметка −13.5 LUFS; потолок −1.0 dBTP |
  | Фейдер трека | отметка target (напр. −3 дБ на вокале относительно первой версии — как в `concert-2026-12-12`) |

- **Факт движка для реализации:** встроенный `4bandEq` — это **low shelf + 2 пика + high shelf**
  (`tracktion_Equaliser.cpp`), **HPF у него нет**; в id параметров полки исторически названы
  `Low-pass freq/gain/Q` и `High-pass …`, а отображаемые имена — `Low-shelf`/`High-shelf` — подсказки
  должны это переводить, чтобы не путать.
- **Готовность:** данные покрыты юнит-тестами (у каждого встроенного эффекта и ключевого параметра
  есть guidance или явный «нет подсказки»); UI показывает диапазон/tooltip/красную зону.

### A3. Посылы, шины, return в микшере
**Статус 2026-12-15: открыто.**
- **Цель:** удобный Send/return UI в микшер-стрипе: выбрать шину (cue-микс), уровень посыла, кнопка
  «слушать шину»; `returnGainDb` и плагины шины — в её стрипе.
- **Опора:** `RoutingPanel` уже умеет cue-миксы; API `Session::getCueMix(…)`, рецепт — `buses`/`sends`.
- **Готовность:** создать шину, добавить плагин на шину, послать/снять посыл, изменить уровень;
  повтор применения рецепта не плодит сущности; undo на действие.

### A4. Мастер-секция
**Статус 2026-12-15: частично** — мастер-цепочка built-in через `masterPlugins[]` /
`Session::insertMasterBuiltinPlugin` (перед монитор-лимитером) и оффлайн-замер LUFS/TP (отчёт,
`--measure`) есть; живого LUFS-метра в мастер-секции и GUI мастер-цепи нет.
- **Цель:** master gain, лимитер, **LUFS-I / LRA / true-peak** метры (это же ядро R6, см. §3).
- **Готовность:** мастер-стрип показывает LUFS-I/short-term/LRA/TP; изменение master gain и лимитера
  отражается в метрах.

### A5. Рецепт в GUI: Export/Import `mix.json`
**Статус 2026-12-15: открыто** (есть только CLI `--apply-mix` и writer `Recipe` в `MixRecipe.h`).
- **Цель:** кнопки «Сохранить микс в файл» / «Применить микс из файла» — ровно тот же JSON, что ест
  `--apply-mix` (**это же протокол для агента**).
- **Опора:** написать/прочитать `Recipe` в `MixRecipe.h` (writer рядом с parser), применить —
  `MixRecipeApply`.
- **Готовность:** экспорт → импорт в новой сессии даёт одинаковый микс (сверять `getMixState`/рецепт);
  ошибки парсера показываются как в CLI (поле + причина), мутаций нет при ошибке.

### A6. Автоматизация в GUI
**Статус 2026-12-15: открыто** — API/рецепт громкости трека есть (`setTrackVolumeAutomation`), UI
редактирования кривой нет.
- **Цель:** редактировать кривую громкости трека (поинты + Bezier) на лейне трека — в т.ч. для
  вокала (`Aftershock №5` сводился именно так).
- **Опора:** `Session::setTrackVolumeAutomation` (одна транзакция undo на кривую), `getTrackVolumeAutomation`.
- **Готовность:** добавить/сдвинуть/удалить точку, изменить `curve`; undo/redo; save/reopen;
  повторное открытие показывает ту же кривую; UI не даёт выйти за ±12 дБ схемы (и предупреждает про
  потолок фейдера +6 дБ).

### A7. Дополнительные DSP-инструменты
**Статус 2026-12-15: частично** — headless-стемы/мультитрек доставлены (`029abc6`); HPF / gate /
declip остаются открытыми.
- **HPF** — отдельный фильтр высоких частот (у встроенного EQ его нет): встроенный эффект, если
  движок регистрирует подходящий (`lowpass` — не то), либо внешний свободный плагин; иначе — свой
  минимальный плагин в графе Edit (NG9 не нарушается: это примитив, а не «свой DSP-пакет»; решение
  владельца).
- **Gate/expander** для томов/барабанов — в Tracktion нет; внешний плагин из курируемого набора.
- **Declip** баса/хэта/томов — внешний плагин; проверять на `concert-2026-12-12` (клиппинг в
  исходниках, см. HANDOFF §6.2).
- **Headless-рендер стемов по регионам** — **доставлено (2026-12-15, `029abc6`)**: `--export-stems
  <dir> [--include-master] [--region <n|label> | --range <a:b>] [--tracks 1,2,7]` (pre-master, с
  прогрессом) и `--export-multitrack <dir>` (побитовая нарезка исходников); GUI — меню строки региона
  (`Export mix` / `Export multitrack…` / `Export stems…`), `TrackSelectDialog`. Follow-up: блочный
  стриминг `MultitrackExport`, `int`-счётчик > ~12.4 ч (`EPIC9_GAPS.md` §5.4k).
- **Готовность:** у каждого пункта — тест (для CLI-части) и запись в `USAGE*`; declip проверен
  замером TP до/после.

### A8. Сцены микса на регион (Region mix scenes) — **доставлено (2026-12-15, `db666a2`: `be29fa0`, `b22a2af`)**

- **Что:** сцена = `MixRecipe`-JSON на регион (по `markerId`), хранится в Edit (свойство `rrsMixScenes`,
  одна undo-транзакция) + аудит-копия `<studio>/mix/regions/<markerId>.json` (обратно не читается, D33).
- **API:** `Session::setMixScene` / `clearMixScene` / `getMixScenes` / `getMixSceneRecipeJson` /
  `captureMixStateAsRecipeJson` / `applyMixSceneToSession`.
- **Рецепт и рендер:** `scenes[]` в `--apply-mix` сохраняет сцены, не меняя базовый микс (в теле сцены
  `scenes` запрещены); `--export-regions` / `--export-stems --region` применяет сцену региона через
  RAII-снимок/откат, `--no-scenes` отключает, `scene` пишется в `.report.json`.
- **GUI:** меню региона в `Markup` — `Store current mix as scene`, `Apply scene`, `Clear scene`,
  `Copy scene`, `Paste scene here`, `Paste scene to same group` (по префиксу label до `" - "` / `" — "`);
  бейдж scene.
- **Ограничения/долги:** `captureMixStateAsRecipeJson` не снимает внешние hosted-плагины; **сироты**
  сцен при удалении региона (id переиспользуются — чистить в `syncMixSceneAuditFiles`); **структурные
  сцены не откатываются** (bus/plugin, добавленный сценой, остаётся после рендера; структурный шаг
  пишет проект даже при `persist=false` — либо откат undo-позицией, либо запрет структурных записей в
  сцене); paste-to-group = N undo-транзакций.

## 2a. Пакет R — рекордер: освобождение prealloc-хвоста (перекрыт hotfix-пакетом: merge `5bec73a`, `feat/recorder-hotfix` `d1a2588` + фикс `6de3bc3`, доставлено 2026-12-20)

Не GUI и не сведение, но стоит в ближайших работах рядом с declip/HPF/gate (A7) и R6: на диске
`~/concerts/concert-2026-12-12/audiofiles` занято **97.5 GB блоков на 20.0 GB данных** (`stat`:
`st_blocks × 512`; `du -sh` = 91G, замер 2026-12-15): 6 файлов 1.0× (`01_bd`, `04_tom2`, `06_mic`,
`07_git`, `08_bass`, `10_aux_r`), **5 файлов ~9.4–9.8×** — `02_dro` 17.78, `03_tom1` 17.44, `05_hat`
17.12, `09_aux_l` 17.12, `11_efir_mic` 17.12 GB (≈77.5 GB «в никуда»); данные целы (`cm-record
verify` ok). Причина: `reserveFileSpace()` предрезервирует блоки **за EOF**
(`fcntl(F_PREALLOCATE)`/`F_PEOFPOSMODE` на macOS, `fallocate(FALLOC_FL_KEEP_SIZE)` на Linux), а
условие обрезки в финализации (`ConcertRecording.cpp:2057`) видит только логические размеры.
Подробный план — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §4.2 п. 20.

- **Требование:** после финализации занятые блоки ≈ логическому размеру (`st_blocks × 512 ≈ size`),
  хвоста за EOF нет; **ID требований — присвоить с текстом спеки** (не придумывать).
- **Что сделать:** условие/освобождение должно видеть резерв (сравнить с выделенным размером или
  освобождать всегда); освобождение — hole punch (`F_PUNCHHOLE` / `FALLOC_FL_PUNCH_HOLE`) или
  пересоздание файла из payload (копия → атомарная замена), либо резерв без удержания блоков;
  покрыть оба пути финализации (одиночный сегмент и сборку); поправить/убрать комментарий про
  `FR-FILE-08`.
- **Тест:** allocated ≈ logical после headless-записи/финализации (`st_blocks` в тесте), плюс
  после crash-recovery (`kill -9` drill), если путь затронут.
- **Repro:** `stat -f '%N %z %b' audiofiles/` (macOS `%b` = 512-байтные блоки) / `du -B1`.
- **One-off reclaim старых сессий — опционально и только с явного разрешения владельца:** копия
  payload → sha256 логических байтов до/после → атомарная замена; `cm-record verify` до и после;
  `audiofiles/` для студии/сведения остаётся read-only.
- **Пока не исправлено:** место на диске планировать по `du`/занятым блокам, не по `record.json`
  (сейчас `du` 97.5 GB на запись при 20 GB данных).
- **Гейты:** [`DEVELOPMENT.md`](DEVELOPMENT.md) — локальная сборка/смоук + гейт 2 (Release + ASan
  на Linux-боксе) + review `approve` + приёмка; CI необязателен.

## 3. Пакет B — R6: громкость, метр и доставка

Контракт R6 уже написан (`STUDIO_SPEC.md` §3.13, `FR-MST-1…7`, `FR-AB-1…5`; задачи `R6-1…R6-9` —
`PLAN_MIX_MASTERING.md`, `EPIC9_GAPS.md` §5.6). Пакет закрывает его в следующем порядке:

1. **R6-1 — LUFS/TP метр** (`te::LoudnessMeter`: integrated/short-term/LRA/TP) в мастер-секции.
2. **R6-2 — нормализация рендера:** `shouldNormaliseByLUFS`, `normaliseToLevelDb = −13.5`,
   `limitTruePeak`, `truePeakCeilingDb = −1.0` (все переопределяемы). Сейчас рендер идёт без
   нормализации: финальные миксы `concert-2026-12-12` — **−20.3…−22.9 LUFS при TP −1.0 dBTP**
   (замер `ffmpeg ebur128`, HANDOFF §6.2), т.е. до цели −13.5 LUFS не дожаты.
3. **Лимитер в офлайн-рендере.** Сейчас мастер-лимитер (плагин в графе Edit) в офлайн-рендер
   **bypassed by design**; R6 обязан либо включить его в рендер, либо доказать, что `limitTruePeak`
   движка его заменяет — решение зафиксировать в спеке.
4. **R6-4/R6-5** — рендер региона и прогресс/Cancel: частично есть (`RegionExport` + лок на время
   рендера, `0f59bf9`, `bd8bb3b`, `bfb5648`), но приёмка R6 (sidecar-отчёт, ±1 мс, NFC) не снята.
5. **R6-7** — доставка: `studio/Renders/*.wav` (24/48) + JSON-отчёт (цели рендера, `dither: on|off`,
   цепочка с версиями), плюс **MP3 320 + ID3** — по `§3.9.4` вне студии (`cm`/ffmpeg), не в приложении.
6. **R6-9** — решение по dither (дефолт off на 24 битах) — ждёт подтверждения владельца; **R6-6** —
   A/B с `cm`-эталоном — после метра и нормализации.

**Статус 2026-12-15:** п.2 (нормализация рендера) и отчёт (п.5) — **доставлены** (`adb74ea`, `8ea9a25`,
merge `4969faf`): `WavExport::Mastering` → `Renderer::Parameters`, `.report.json`,
`--export-session` / `--normalise-lufs` / `--true-peak` / `--plain-render` / `--measure`, `masterPlugins[]`;
п.1 (метр) — **частично**: оффлайн-замер (отчёт, `--measure`), живого LUFS-метра на мастере нет;
п.3 (лимитер в офлайн-рендере) — **остаётся как есть**: мастер-лимитер в офлайн-рендер не попадает
(FR-LIM-5, доказано тестами), потолок задаёт `limitTruePeak` движка (hold-back усиления, не лимитер);
п.4 — частично (регион/диапазон/стемы/мультитрек есть, ±1 мс-тест не записан; прогресс у стемов, у
одиночного рендера нет); п.6 — A/B (FR-AB-1…5) открыт, dither-дефолт всё ещё ждёт подтверждения
владельца. Follow-up'ы ревью — `EPIC9_GAPS.md` §5.4k.

## 4. Пакет C — агент в приложении (внешняя LLM)

### C1. Среда и модель
- **LLM — внешний OpenAI-совместимый API**; вариант для локального запуска — **Ollama на Linux-боксе**
  (адрес бокса — в приватной заметке, в публичный репо не переносить; эндпоинт по умолчанию —
  `http://<host-бокса>:11434`). Бокс **без GPU** (12 ядер, 62 ГБ RAM) [отчёт]: 7–8B идут быстро,
  14B — медленно.
- **На боксе сейчас есть только `qwen2.5vl:7b`** (vision, **без tool-calling**) [отчёт] → нужна
  tool-calling модель: `qwen2.5:14b-instruct` / `qwen3:8b` / `llama3.1:8b` (проверить `ollama list`
  и tool-calling на старте пакета; конкретную модель выбирает владелец).
- Никаких сетевых вызовов кроме выбранного эндпоинта; ключ — только в локальном конфиге
  (не в репо, не в `studio/`).

### C2. Раннер
- **Панель «Assistant»** в приложении + CLI-флаг `--agent` (тот же цикл, headless, для прогонов и
  тестов): цикл **LLM ↔ инструменты**.
- Лимиты: итерации (напр. 40), суммарное время, размер истории; **лог** каждого шага (в `studio/`
  или рядом с сессией, с маскированием секретов); кнопка **Стоп**.
- **Обязательный `approve` человека** перед финальным рендером (и перед любой массовой мутацией —
  показывать diff рецепта).
- Агент работает только с **allowlist** инструментов; shell/файловая система вне модели — нет.

### C3. Инструменты (allowlist)
| Инструмент | Что делает |
|-----------|------------|
| `open_session` | открыть проект/сессию (read-only для `raw/`) |
| `get_markers` / `get_regions` | список разметки |
| `add_region` / `rename` | авторство разметки (через API FR-CM-8) |
| `get_tracks` | треки, роли, цепочки, фейдеры/панорама, `mute` |
| `analyze(region)` | LUFS/LRA/TP + спектр по полосам; per-track — через `mute` (**не** `solo`) |
| `list_builtin_effects(+guidance)` / `list_plugins` | встроенные эффекты с подсказками и внешние плагины (`--list-plugins`) |
| `get_mix_state` | текущее состояние микса (как в рецепте) |
| `apply_mix(recipe)` | применить рецепт (валидация до мутаций; один undo-шаг на изменение) |
| `clear_automation` | снять кривую громкости трека |
| `export_regions` | рендер размеченных регионов в папку прослушивания |
| `measure_mix` | замер готовых файлов/микса (LUFS, TP) |
| `render_stems` | стемы (когда появится headless-путь, §2 A7) |

### C4. Знания
- **`docs/MIXING_GUIDE.md`** (новый): цели по инструментам (как в `EffectGuidance`), спектр
  −3…−6 дБ/окт, LUFS/TP, этапы: **анализ → нарезка → баланс → гейн-стейджинг → EQ/комп → посылы →
  мастер → замер → итерация**; запрет трогать `raw/`; лимиты (фейдер +6 дБ, `mute` вместо `solo`
  при замерах, лимитер не в рендере).
- Тот же документ читает человек и подключается к агенту как системный контекст (короткий).

### C5. Гарантии
- DSP детерминирован; LLM выбирает только параметры рецепта.
- `raw/` read-only; мутации — только через `Session`/рецепт (валидация схемы, undo).
- Каждый шаг агента виден в логе; финальный рендер — только после подтверждения человека.

### C6. Ограничения и риски
- Качество советов 7–14B на CPU — проверять на реальных кейсах, не заявлять «как инженер».
- Галлюцинации чисел/плагинов: **обязательная валидация диапазонов и имён** (схема `MixRecipe` уже
  строгая; неизвестный плагин → ошибка до мутаций).
- У модели **нет слуха**: оценка — по числам, финальное решение — прослушивание человеком.

## 5. Порядок и зависимости

| Шаг | Пакет | Статус (2026-12-15) | Зависит от | Почему в этом порядке |
|-----|-------|---------------------|-----------|-----------------------|
| 0 | **R: prealloc-tail release (рекордер)** — §2a | открыто | — | отдельный пакет, можно делать параллельно; пока не исправлено — место на диске считать по `du` (сейчас 97.5 GB на 20 GB данных) |
| — | **A8 сцены регионов** — §2 | **доставлено** (`db666a2`) | — | сделано вне очереди (2026-12-15) |
| 1 | A1 FX-цепочка + A2 каталог подсказок | **доставлено** (`fd6ae9b`) | — | без редактора эффектов GUI бессмыслен |
| 2 | A3 посылы/шины | открыто | A1 | send нужен для реверб-шины, как в `concert-2026-12-12` |
| 3 | A5 рецепт в GUI | открыто | A1/A3 (и уже есть CLI) | `mix.json` становится протоколом для агента |
| 4 | B R6 метр → нормализация → лимитер → отчёт | **частично**: рендер+отчёт доставлены (`4969faf`), живой метр и A/B открыты | A4 | метры — общая основа для A4 и агента |
| 5 | A6 автоматизация в GUI | открыто (API/рецепт есть) | A1 | кривая независима, но нужен просмотр лейна |
| 6 | C агент | открыто | A5, B (метры), `MIXING_GUIDE.md` | агенту нужны стабильные инструменты и метрики |
| 7 | A7 доп. DSP (HPF/gate/declip, stems-флаг) | **частично**: стемы/мультитрек доставлены (`029abc6`); HPF/gate/declip открыты | — | можно параллельно после A1 |

**Спека:** ID требований для GUI/R6/агента — **отдельный пакет**: сначала текст в `STUDIO_SPEC.md`
(§3.9/§3.11–3.13/новый раздел про агента) и решение владельца, затем задачи с этими ID здесь и в
`PLAN_MIX_MASTERING.md`. До этого в доках — только ссылки на этот план.

## 5a. Follow-up'ы доставленного (2026-12-15, не исправлено)

Полный список — `EPIC9_GAPS.md` §5.4k; кратко:
- **R6-рендер:** `version` в `masterChain`; замер отчёта синхронный (~125× realtime → ~100 с на 3.5 ч
  сессии), хочет фоновый поток; молчаливый пропуск отчёта при сбое замера; `--normalise-lufs` /
  `--true-peak` без рендер-флага игнорируются.
- **Экспорт диапазона:** блочный стриминг `MultitrackExport` (сейчас срез трека целиком в памяти,
  ~2.4 GB моно за 3.5 ч); `int`-счётчик > ~12.4 ч; `PluginBrowser` — `statusNotice.clear()` в
  `insertSelected` / open / remove / savePreset.
- **Сцены:** сироты сцен при удалении региона (id переиспользуются); структурные сцены не
  откатываются (bus/plugin остаётся; структурный шаг пишет проект при `persist=false`); paste-to-group
  = N undo-транзакций.
- **FX-панель:** Debug `jassertfalse` в `UndoManager::perform` при undo/redo built-in-параметра
  (двойная запись; Release корректен); undo-action адресует плагин по `(track, builtinIndex)`, не по
  `EditItemID`; мелочи (`begin` дважды без `end`, двойной refresh, −14 px на стрипе).
- **C1 (внешние плагины в сценах/рендерах, 2026-12-16; `EPIC9_GAPS.md` §5.4m):** undo/redo
  восстанавливает state-chunk, но не layout/changed-param маркеры; структурная вставка сцены
  сохраняет проект даже при `persist=false` и не откатывается RAII-снимком; дублированная
  `earlierSameIdentity`-логика в `MixRecipeApply` и `main.cpp`; `RegionSceneController` notice может
  быть перебит; нет тестов смешанных явных/неявных `ordinal` и round-trip `toJson` v2 с явным
  `ordinal` 0; `RegionExport` warnings default; нестабильные байты `getStateInformation` у части VST;
  рост сцен на base64 state (до 2 MiB/плагин/сцена); GUI внешней мастер-цепи нет (FR-MM-8).
- **C2 (клип-плагины, 2026-12-16; `EPIC9_GAPS.md` §5.4n):** структурная вставка клип-плагина
  сохраняет проект даже при `persist=false` и не откатывается RAII-снимком; правки в нативном
  редакторе не через undo (C3); `showClipPluginEditor` без headless-теста в C2 (покрыт C3-интеграцией
  через слот редактора); capacity-skip и неконтигуозные `ordinal`-рецепты — только hand-written тесты;
  apply-warnings не доходят до live-scene UI (`RegionSceneController`); формулировка runtime-guard
  без «maximum»; дубль логики в `planPlugin`; клип-плагины только на `AudioClipBase` (MIDI-клип не
  может), split/duplicate/recreate или перенос на другой трек меняют `clipId` → «missing clip»
  (captured — `optional`).
- **C3 (объединённое окно FX, 2026-12-16; `EPIC9_GAPS.md` §5.4o):** GUI-визуал/ощущения не покрыты
  автотестами — ручная приёмка по `UX_FX_WINDOW.md` §5 (22 критерия); реальный
  `PluginEditorWindow` (кнопка закрытия/moved/resized) не покрыт интеграционно (тесты идут через
  `HeadlessPluginWindow`); undo/redo освобождает любой embedded-редактор безусловно;
  `missing→available` в `FxPanel` — на ближайшем refresh (таймер не опрашивает missing-флаг);
  `removeCueMix` освобождает embedded безусловно; `insertPluginInternal` вызывает
  `ensureTrackGainStagePlugins` по всем трекам (низкий риск); `pickerTargetError` проверяет
  `trackIndex`, не идентичность трека; title tiny-row; C1/C2-миноры остаются.

## 5b. Очередь следующей сессии (2026-12-15) — (a)…(h)

Состояние на 2026-12-15: сцены 8 регионов выставлены владельцем в GUI (live scenes), релиз-рендер
сделан (`~/concerts/concert-2026-12-12/studio/Renders/release/`, `HANDOFF_MIX_MASTERING.md` §6.6);
fader trims track volume automation доставлен (`5ef016a`, `EPIC9_GAPS.md` §5.4l). На 2026-12-16
C1–C3 пакета (a) доставлены в `main` (ядро пакета (a) закрыто). **На 2026-12-18: финальный общий
релиз `concert-2026-12-12` — 30 песен** (Doob round10: NIDAVELLIR 01–03, Aftershock 04–08;
новые группы ВОЛЕРУМ 09–18, BLOOD DEALERS 19–30); **цель −13.5 LUFS / TP −1.0 достигнута**
(all 30: −13.50 LUFS, TP ≤ −1.0; `EPIC9_GAPS.md` §5.4p, `HANDOFF_MIX_MASTERING.md` §6.6); новые
группы сведены и приняты владельцем; релиз готов к публикации. **На 2026-12-18 P0 доставлен**
(`ce31589` → `2827807`, merge `c877ab9`): P0-1 fit-or-hide FX-редактора, P0-2 drag/resize FX+Markup
с persist геометрии, P0-3 persist `Scenes follow regions` + restore сцены; `EPIC9_GAPS.md` §5.4q,
`MANUAL_TEST_FX_WINDOWS.md`. **На 2026-12-18 P0.5 доставлен** (`9a3dea4`, `5716431`, merge
`c8c35b7`): локализация UI EN/RU — каталог `TextKey`/`RRS_UI_TEXT_KEYS` (713 ключей), `UiLanguage.h`,
`UiText.{h,cpp}`, RU-таблица `UiTranslationsRu.cpp`, настройка `ui.language`, селектор в Settings +
prompt о перезапуске, миграция всех user-facing строк UI; `EPIC9_GAPS.md` §5.4r,
`MANUAL_TEST_I18N.md`; сборка установлена, ожидает приёмки владельца. **На 2026-12-18 P1 доставлен**
(`864029c`…`24e326e`, merge `e12d9f2`): MixRecipe v3 (`clipEdits[]`, `enabled`, `pluginsExact`),
точные структурные сцены (`persist=false` без записи, rollback, идемпотентность, сироты сцен),
bypass per-plugin + временный monitoring bypass (UI FxPanel BYP + MixerPanel B/FX BYP/баннер),
multi-clip remap (split/dup/offset/fades/gain/pan/pitch/clip-плагины/`clipId`), `clipEdits` API+apply,
`WavExport` temp+rename, `--verify` multi-clip/return-aware (`relativeSources` информативный),
headless скан-recovery, `PluginSettingsTransfer.h` + `setMixScenes`/`apply*ToScenes`/`apply*ToTrack`,
split/duplicate копируют clip-плагины с новым `clipId`; ревью **`approve`** на `24e326e`; гейт 2
Release/ASan 12/12 на 105; локально unit 210 / 77 791 assertions; `EPIC9_GAPS.md` §5.4s,
`MANUAL_TEST_P1.md`; спека 1.16.0. **На 2026-12-18 FX-фикс доставлен** (`0d6f930`, merge `833cf2f`):
слайдеры built-in сразу показывают живые значения при открытии и обновляются по сцене/undo;
`EPIC9_GAPS.md` §5.4t. **На 2026-12-18 live studio объединён** (30 сцен v3 exact merged Doob +
ВОЛЕРУМ/BLOOD, NB sends disabled, `--verify ok`); **2026-12-19 релиз откопирован владельцем и
удалён из студии**, очистка ~65.5 GiB. **На 2026-12-19 P3 доставлен частично** (`130fc1c`…`edfc364`,
merge `4bc00dc`): P3-1 шины/посылы/return + transient bus-listen, P3-2 мастер-цепь (лимит 16) +
live LUFS-I/S/TP/LRA + GR (`LoudnessMeterPlugin`), P3-3 `mix.json` Save/Load в GUI, P3-4 pure
`SceneBadgeModel` + EN/RU-ключи; ревью `approve with comments` на `edfc364`; гейт 2
Release/ASan 12/12 на 105; локально unit 214 / 82 434, targeted integration 88/88 (3724);
`EPIC9_GAPS.md` §5.4u, `MANUAL_TEST_C4.md`; спека 1.18.0. **Остаток P3 (P3-3/P3-4 UI)** —
ветка `feat/p3-3-p3-4-ui` (`14d4f7c` + фикс `0f4b37d`), дельта-ревью `approve with comments` на
`0f4b37d`, **доставлено merge `76cbf02`** (P3 полностью закрыт; `EPIC9_GAPS.md` §5.4v); **concert-prep** (Open FR-CAP-28, фейдеры 0.1 дБ
FR-MX-9, моно-VU FR-MET-1; `PLAN_STUDIO_LEVEL.md` §4.5) — **доставлено** merge `4f71621`
(`d390741` + фикс `2caa5d0`, `approve` на `2caa5d0`, гейт 2 на `2caa5d0` Release 12/12 `341.26 s`
+ ASan 12/12 `390.72 s`; локально unit 219 / 83 231, integration `concert Open*,concert
recording*` 8/172; follow-up'ы — `EPIC9_GAPS.md` §5.4w; **установлено devops 2026-12-19** — dmg `da877660…`, бинарь `1538df7d…`; затем `061a89e`);
**доставлено merge `061a89e`**: `feat/concert-retake-collapse` @ `be13c87` — FR-CAP-29 retake +
FR-MX-10 сворачивание Inputs/Tracks (`PLAN_STUDIO_LEVEL.md` §4.6; ревью `approve with comments`,
гейт 2 на `be13c87` 12/12; **установлено devops 2026-12-19**: dmg `134cceae…`, бинарь `4ce12769…`,
`installed — awaiting owner acceptance`); **2026-12-20 — recorder reliability hotfix доставлен
(merge `5bec73a`; `feat/recorder-hotfix`: `d1a2588` + фикс `6de3bc3`; дельта-ревью `approve with
comments` на `6de3bc3`, гейт 2 на `6de3bc3` Release 12/12 `352.61 s` + ASan 12/12 `401.86 s`) и
установлен devops 2026-12-20 (dmg `76a148de…` 14 936 030 B, бинарь `f1a69853…` 32 225 024 B,
`installed — awaiting owner acceptance`; rollback `…20261220T185225Z/` = прежняя `061a89e`):**
FR-CAP-30 prealloc delta + FR-CAP-31 channel lock
(инцидент `concert-19-12-2026`; `PLAN_STUDIO_LEVEL.md` §2b, `EPIC9_GAPS.md` §5.4y; полная сессия
`concert-19-12-2026-full` 10 ch 3:18:44 verify ok); **2026-12-21 — P2-1a automation core доставлено merge
`f95bbd2`** (ветка `feat/p2-1a-automation-core` от `main` `2c21da3`: `8e5cad0` + фикс `b8fd611`;
дельта-ревью `approve with comments` на `b8fd611` — блокеров/мажоров нет, minor follow-ups; гейт 2
на `b8fd611`: Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`; unit 230 / 84 016, integration
`automation:*` 10/10 (422)): track pan, master volume/pan,
linked-pair curves (Session API), `AutomationMap.h`, master mute wins, orphan warning, static
setter guards, undo/redo fix — `EPIC9_GAPS.md` §5.4z, `HANDOFF_MIX_MASTERING.md` §7.17,
`STUDIO_SPEC.md` §3.12 (partial); UX-спека `UX_AUTOMATION.md`, чек-лист `MANUAL_TEST_P2.md` (1a).
**2026-12-21 — P2-1c recipe v4 доставлено merge `08f37c4`** (ветка `feat/p2-1c-recipe-v4` от
`main` `f7e73a7`: `85f0e63`; ревью `approve with comments`; гейт 2 на `85f0e63` Release 12/12
`363.30 s` + ASan 12/12 `415.24 s`): `MixRecipe` v4
(`panAutomation[]`, `masterAutomation`, `pairAutomation[]` по `pairId`; v4-поля отвергаются в `<4`;
дубли `automation[]`/`panAutomation[]`/`pairAutomation[]` запрещены; capture пары — один раз;
конфликты apply; cheap P2-1a fixes; unit 231 / 84 201, `mix recipe v4:*` 2/2, `automation:*`
12/12). **2026-12-21 — P2-1b modes/write-on-move доставлено merge `1fdc21e`** (ветка
`feat/p2-1b-modes-write` от `main` `03f9712`: `110f773` + фикс `5e77759`; дельта-ревью
`approve with comments` на `5e77759`; гейт 2 на `5e77759` Release 12/12 `371.60 s` + ASan 12/12
`421.95 s`): per-track режимы `read/touch/latch/write`, write-on-move (пасс = одна undo `Automation pass`), offset-жесты
pan/мастера, WR-бейдж, 4 ключа `Auto_*`; unit 233 / 84 450, `automation:*` 20/20 (737), регресс
47/47 (2454)/13/13 (553). **2026-12-21 — P2-1d lane UI доставлено merge `f52f156`** (ветка `feat/p2-1d-lane-ui` от
`main` `689e42c`: `ef80e71` + фикс `553e40c`; дельта-ревью `approve with comments` на `553e40c`;
гейт 2 на `553e40c` Release 12/12 `370.91 s` + ASan 12/12 `427.92 s`; гейт на `ef80e71` до фикса:
ASan 11/12 — флейк `playback_selftest`, на `553e40c` прошёл — не канон): `AutomationLaneLayout.h`/
`AutomationSnap.h`/`AutomationLaneModel.h`, Session point API, лейн в `MainComponent` (64 px,
master-лейн, точки/Bézier, режимы, snap, live-пасс `WR`, orphan, `EditActionLock` `"automation"`,
guard `isRecording()`, pair-лейн через pair API без режима/live), `AUTO`/`WR` бейджи, 39 ключей
`Auto_*`; unit 241 / 183 835, `automation:*` 24/24 (1006), регресс 75/75 (2702). **P2-1 (1a–1d) в `main`**. **2026-12-21 — P2-2a plugin parameter automation core доставлено merge `a666dee`** (ветка
`feat/p2-2a-plugin-automation-core` от `becd934`: `0ee88b9` + test fixes `dcb3063`/`2b07f75`;
ревью `approve with comments` на `0ee88b9`; гейт 2 на `2b07f75` Release 12/12 `375.97 s` + ASan
12/12 `434.23 s`; ASan на `0ee88b9`/`dcb3063` — UAF в тесте, не прод-код): `PluginParameterMap.h`
(normalized↔native, `validatePoints`, 10k), listing builtin/external эффектов на треках/bus/мастере,
`get/set/clearPluginParameterAutomation` (normalized 0..1), plugin-kind point CRUD, static guards,
orphan, render ≥ 1 дБ (~8.5/8.5/9.54 dB); scope v1 — эффекты (clip-плагины/инструменты вне);
unit 243 / 183 904, `automation:*` 29/29 (1450), регресс 100/100 (4846). Далее P2: **2c** рецепт
v5 → **2b** write-on-move → **2d** UI lane picker/FX ParamRow → **2e**; P2-1e (добор/приёмка P2);
dmg/install `f52f156` — DONE (devops 2026-12-21: dmg `3335bcd6…`, бинарь `51fd6e04…`), installed —
awaiting owner acceptance; новая dmg — после 2b–2d/решения; затем P4 → **P5** (стерео-спред/ширина
+ внешние/свои плагины, backlog; §5.5) → P0.5b → R → агент — [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md);
компактный handoff — `HANDOFF_NEXT_SESSION.md`. Приёмка владельцем установленной сборки `f52f156` —
pending.

- **(a) Внешние плагины как встроенные** — **C1+C2+C3 доставлены (2026-12-16); ядро пакета (a)
  закрыто; Doob-релиз (round10) и финальный общий релиз 30 песен (2026-12-18) — цель −13.5 LUFS /
  TP −1.0 достигнута** (external `AUPeakLimiter` Pre-Gain в сценах + master-компрессор;
  `EPIC9_GAPS.md` §5.4p): C1 (`4a82e98`) — ядро external state (MixRecipe v2, `ordinal`/`state`,
  capture с warnings, Session API get/set state трека/шин/мастера, `MixRecipeApply` фазы 1/2,
  сцены/рендеры, скан в CLI; `EPIC9_GAPS.md` §5.4m, спека 1.14.7); **C2 (`b6ed2b8`) — клип-плагины**
  (hosted VST + встроенные на `AudioClipBase::pluginList`, лимит 5, адресация `(trackIndex, clipId)`,
  Session API, `clipPlugins[]` в MixRecipe v2, capture/apply с optional-политикой и capacity-skip,
  сцены и pre-scan; `EPIC9_GAPS.md` §5.4n, спека 1.14.8); **C3 (`160867c`) — объединённое окно FX**
  (`FxPanel`: Track/Clip, встроенный нативный редактор, встроенный пикер, `Open in window`/
  `Embed`, лимит 5, busy-lock, persist размера; `FxWindowModel.h`, слот редактора в `Session`,
  `UX_FX_WINDOW.md`, `EPIC9_GAPS.md` §5.4o, спека 1.14.9). **Новые группы:** ВОЛЕРУМ — стереопара
  aux, per-song баланс-коррекция, `AUNBandEQ` presence (+2.5 дБ @2.5 кГц, −1.5 дБ @350 Гц),
  Pre-Gain +12/+13, cut песни 9; BLOOD DEALERS — aux без close-барабанов + drums 1–5 (AUHipass,
  EQ-срезы, комп 2:1), round2 aux −1.5 дБ + `AUNBandEQ` −1.5 дБ @2.5 кГц, Pre-Gain +6/+7/+8.
  **Открыто:** brickwall-лимитер как отдельный пакет/решение (цель −13.5 для концерта достигнута);
  миноры и follow-ups C1–C3 (см. §5a и `EPIC9_GAPS.md` §5.4m–§5.4p); приёмка владельцем C1–C3
  (ручные чек-листы `MANUAL_TEST_C1_C2.md`, `MANUAL_TEST_C3.md`); **P0 доставлен** (P0-1 fit-or-hide,
  P0-2 окна FX/Markup, P0-3 persist сцен — `EPIC9_GAPS.md` §5.4q, `MANUAL_TEST_FX_WINDOWS.md`,
  остаточные миноры §7.8 HANDOFF); **P0.5 доставлен** — i18n EN/RU (`PLAN_STUDIO_LEVEL.md` §1.5:
  `UiLanguage.h`/`UiText.{h,cpp}`/`UiTranslationsRu.cpp`, 713 ключей, `ui.language`, селектор в
  настройках + prompt, миграция строк панелей, тесты, `MANUAL_TEST_I18N.md`; `EPIC9_GAPS.md`
  §5.4r, установлено — ожидает приёмки владельца, миноры §7.9 HANDOFF; P0.5b — ошибки
  `src/studio` после P1-2); **P1 доставлен** (`864029c`…`24e326e`, merge `e12d9f2`): MixRecipe v3
  (`clipEdits`/`enabled`/`pluginsExact`), точные структурные сцены (`persist=false` + откат),
  bypass per-plugin и monitoring, перенос настроек/цепей (API), multi-clip/remap, `WavExport`
  temp+rename, `--verify` multi-clip/return (`relativeSources` — INFO), headless скан-recovery;
  ревью `approve` на `24e326e`, миноры §7.10 HANDOFF, `EPIC9_GAPS.md` §5.4s, `MANUAL_TEST_P1.md`;
  **следующий шаг — объединить Doob + new-bands сцены в живой студии; затем P2/P3/P4 и P0.5b**:
  [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md): P2 — автоматизация (pan/master/linked-pair,
  read/touch/latch/write, write-on-move, lane UI); P3 — шины/мастер/`mix.json` UI, UI-команды/
  пикер переноса настроек (P3-3), `PluginBrowser`/`Routing` drag/resize; P4 — R6/A-B/живые метры,
  VST-набор; P0.5b — ошибки `src/studio` после P1-2 (разблокирован).
- **(b) GUI-автоматизация** — лейн/кривая на дорожке, редактирование поинтов/Безье (FR-AUT-6),
  видимость кривых (сейчас — API/рецепт + trim фейдером; **P2-1a automation core доставлено merge
  `f95bbd2`** (`feat/p2-1a-automation-core`: `8e5cad0` + фикс `b8fd611`; ревью `approve with
  comments` на `b8fd611`; гейт 2 на `b8fd611` 12/12) — API для track pan/master volume-pan/
  linked-pair и master mute over curve; lane UI — P2-1d, режимы/write-on-move — P2-1b, рецепт v4 —
  P2-1c).
- **(c) Посылы/reverb-шина в UI** — доступ к микшеру в концертном режиме, return-трек `Reverb`.
- **(d) Осевой лок жеста тачпада** — горизонтальный пан vs вертикальный скролл треков не дёргать
  вторым (`EPIC8_GAPS.md`, фаза 1a).
- **(e) R6 follow-up'ы** — `version` в `masterChain`, фоновый замер отчёта, A/B (FR-AB-1…5),
  мастер-секция с LUFS-метрами; declip/HPF/gate — вне студии (NG9) или внешними плагинами.
- **(f) Пакет R** — рекордер prealloc-tail (`§2a`, `EPIC9_GAPS.md` §4.2 п. 20).
- **(g) Агент** — Ollama/105, tool-calling модель, `MIXING_GUIDE.md` (`§4`).
- **(h) Известные follow-up'ы** — сцены: сироты и структурный откат/точные сцены и `paste-to-group`
  закрыты в P1 (`e12d9f2`, `EPIC9_GAPS.md` §5.4s; миноры §7.10 HANDOFF); P3 закрыл шины/посылы/
  return, мастер + live LUFS/TP, `mix.json` Save/Load, pure-бейджи (`4bc00dc`, §5.4u; миноры §7.12
  HANDOFF); остаток P3 (P3-3/P3-4 UI) — **доставлено** merge `76cbf02` (`14d4f7c` + `0f4b37d`),
  `approve with comments` на `0f4b37d`, гейт 2 12/12 (P3 полностью закрыт; `EPIC9_GAPS.md`
  §5.4v; открытые follow-up'ы — §7.13 / §5.4v); **concert-prep** — **доставлено** merge `4f71621`
  (`d390741` + фикс `2caa5d0`, `approve` на `2caa5d0`, гейт 2 на `2caa5d0` 12/12; открытые
  follow-up'ы — §7.14 / §5.4w; **установлено devops 2026-12-19** (dmg `da877660…`, бинарь `1538df7d…`; затем `061a89e`));
  **доставлено `061a89e`:** `feat/concert-retake-collapse` @ `be13c87` — FR-CAP-29 retake +
  FR-MX-10 сворачивание Inputs/Tracks (§4.6; установлено 2026-12-19: dmg `134cceae…`, бинарь
  `4ce12769…`, awaiting owner acceptance); **hotfix доставлен и установлен (2026-12-20)**: merge
  `5bec73a` (`feat/recorder-hotfix`: `d1a2588` + фикс `6de3bc3`), гейт 2 на `6de3bc3` Release 12/12
  `352.61 s` + ASan 12/12 `401.86 s`, установлено — dmg `76a148de…`, бинарь `f1a69853…`,
  `installed — awaiting owner acceptance`; backlog — P5 (стерео-спред/ширина + внешние/свои плагины).
  Остаются — автоматизация выше +6 дБ звучит как +6 дБ; true-peak limit — это hold-back усиления,
  а не лимитер (`EPIC9_GAPS.md` §5.4l). **Путь к −13.5 LUFS:** для концерта
  `concert-2026-12-12` цель −13.5 LUFS / TP −1.0 **достигнута** (2026-12-18, все 30 песен:
  −13.50 LUFS, TP ≤ −1.0) через external `AUPeakLimiter` Pre-Gain в сценах + master-компрессор
  (`EPIC9_GAPS.md` §5.4p); отдельный brickwall-лимитер остаётся пакетом/решением в P4
  (`PLAN_STUDIO_LEVEL.md`). Финальный релиз: 30 WAV+report+MP3+checksums 60/60, Doob round10
  принят, ВОЛЕРУМ 09–18 и BLOOD DEALERS 19–30 приняты владельцем (`HANDOFF_MIX_MASTERING.md`
  §6.6).

**См. также:** [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md) — план расширения студии до студийного
уровня (P0, P0.5, P1, FX-фикс, P3, concert-prep, retake/collapse, recorder hotfix, P2-1a core
доставлены, P2-1c recipe v4 доставлено `08f37c4`, P2-1b modes/write-on-move доставлено `1fdc21e`, P2-1d lane UI доставлено `f52f156` (P2-1 1a–1d в main); P2-2a plugin parameter automation core доставлено `a666dee`; далее P2-1e / 2c → 2b → 2d → 2e, P4; P0.5b после P1-2
разблокирован, новые требования владельца, 2026-12-19; P2-1 (1a–1d) в `main`; dmg/install
`f52f156` — DONE (devops 2026-12-21: dmg `3335bcd6…`, бинарь `51fd6e04…`), installed — awaiting
owner acceptance).

**CI (политика, 2026-12-15):** не гейт, но **рекомендуется** — один `gh workflow run ci.yml --ref
main` (`workflow_dispatch`) на кандидата; на self-hosted раннерах (105 box + Mac) быстро и бесплатно
(~6 мин warm: macOS 1m47s, ubuntu 5m17s, asan 5m36s; fast test set на macOS) и даёт Linux + macOS +
упаковку + ASan на чистых окружениях; красный optional CI — повод разобраться, не блок; вопрос CI
закрыт (`docs/DEVELOPMENT.md` §1), не переоткрывать.

## 6. Критерии «пакет принят» (общие)

- Изменение проходит обычные гейты (`docs/DEVELOPMENT.md`): локальный смоук → Release + ASan `ctest`
  12/12 на Linux-боксе → ревью `approve` на конкретный коммит → CI на кандидате → приёмка владельцем.
- Ни один инструмент GUI/агента не обходит `Session`/`MixRecipe`; `raw/` не изменён (проверка
  снимком байтов); undo работает на каждое действие.
- Повторный прогон того же рецепта/действия сходится (идемпотентность).
- Документация: `USAGE*` — что видит пользователь, `EPIC9_GAPS.md` — статус, здесь — снятые пункты.

## 7. Что НЕ входит

- Автоматизация плагинов и панорамы (R5 — отдельная стадия), MIDI-агент, облачные сервисы кроме
  выбранного OpenAI-совместимого эндпоинта, собственные DSP-плагины (NG9), запись/правка `raw/`.
- Автоматическое мастеринг-решение «на глаз» без человека (ML-подбор — нет).
