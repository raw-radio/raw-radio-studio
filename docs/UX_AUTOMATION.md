# P2 — автоматизация громкости и панорамы (стадия R5): лейн, режимы, write-on-move. UX-спека

> **Статус:** **P2-2b plugin parameter write-on-move доставлено в `main` (merge `8ea56b9`,
> 2026-12-22; ветка `feat/p2-2b-plugin-write` от `main` `374a057`: `c355aee`; ревью `approve with
> comments` на `c355aee` — блокеров/мажоров нет, миноры в follow-up; гейт 2 на `c355aee`:
> Release 12/12 `385.04 s` (build 132 s) + ASan 12/12 `444.56 s` (configure→build ~1046 s;
> первичный локальный ssh оборвался по 900-секундному лимиту инструмента во время ASan-сборки,
> удалённый процесс продолжился, лог `ctest` подтвердил 12/12, exit 0 — не падение гейта); unit
> 244 / 184 132, `automation:*` 33/33 (1741), `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2
> (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `plugin transfer*` 13/13 (462); Mac
> fast-set 3/3, `--i18n` OK, `add_test=12`): Session API `beginPluginAutomationWrite(target, error,
> persist=true)` / `updatePluginAutomationWrite(target, normalisedValue, error)` /
> `endPluginAutomationWrite(target, error)`, `isPluginParameterAutomationRecording(target)`,
> `getPluginParameterAutomationValue(target)` (normalised 0..1); один пасс = одна undo
> `Automation pass` + один save, пустой пасс — без undo/save, `persist=false` — без записи;
> запись через движок (`parameterChangeGestureBegin/End` + `setParameter(pluginparam::
> normalisedToNative(valueRange, v), sendNotification)`, flush 10 Hz); NaN/±Inf/вне 0..1 — отказ
> с EN-ошибкой (не clamp); трек-плагин делит `Track::automationMode` с volume/pan; `read`/
> не-playing/`isRecording`/`isRendering` — отказ; смена режима точки не удаляет; **master plugin
> write запрещён** (`Master plugin parameters do not support write-on-move.`), master-кривые
> read/recipe работают без write; touch/write — punch-out на gesture end (`write→latch` движком);
> latch — пасс до stop; plugin-carrying play-start punch-in; refusals master/clip (`clipIndex>=0`)/
> instrument/protected/inactive/missing/no param, второй target, volume/pan↔plugin пасс
> взаимоисключение, mutation API при открытом пассе; **linked-pair member plugin write разрешён**
> (pair-API только volume/pan), volume/pan pair-refusal сохранён; 4 новых integration-кейса (33
> `automation:*`; старые тесты не изменены). **В установленную сборку `f52f156` не входит** —
> новая dmg после 2d/решения; **2d UI lane picker/FX ParamRow / 2e — pending.**
> Ранее — **P2-2c recipe v5 (`pluginAutomation[]`) доставлено в `main` (merge `56ca1ba`,
> 2026-12-22; ветка `feat/p2-2c-recipe-v5` от `main` `11fed4f` (код-база `a666dee`): `985aac9` +
> фикс `1fdba0d`; ревью `approve with comments` на `985aac9` → дельта `approve with comments`
> на `1fdba0d`; гейт 2 на `1fdba0d`: Release 12/12 `381.80 s` + ASan 12/12 `438.99 s`; unit 244 /
> 184 132, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,
> clipEdits:*` 40/40 (1831), `automation:*` 29/29 (1451), `plugin transfer*` 13/13 (462); Mac
> fast-set 3/3, `--i18n` OK, `add_test=12`): `MixRecipe` v5 — поле `pluginAutomation[]` (корень и
> сцены; `scope` `track`/`bus`/`master`; builtin или external identity ровно одна ветка;
> `paramId`; `points` обязателен, пустой = clear; `value` normalized 0..1, `curve` −1..1;
> лимиты 10 000 точек / 1000 entries; `optional`; `version < 5` → `requires version 5`),
> минимальный writer (v1–v4 байт-в-байт), capture, apply (phase 1 + keep-set `pluginsExact` +
> отложенная проверка планового external `paramId` при `writesSuppressed`; missing plugin/
> parameter `optional` → warning+skip, required → ошибка; protected/instrument/clip → ошибка;
> phase 2 `persist=false`, `sameCurve`-skip только при `pluginsExact`), сцены v5, `--apply-mix`/
> `MixFileModel` v1..v5; CLI/GUI счётчик `pluginAutomation` не добавлялся. **В установленную
> сборку `f52f156` не входит** — новая dmg после 2b–2d/решения; **2b write-on-move доставлено
> `8ea56b9` (см. выше); 2d UI lane picker/FX ParamRow / 2e — pending.**
> Ранее — **P2-2a plugin parameter automation core доставлено в `main` (merge `a666dee`,
> 2026-12-21; ветка `feat/p2-2a-plugin-automation-core` от `main` `becd934`: `0ee88b9` core +
> test fixes `dcb3063`/`2b07f75`; ревью `approve with comments` на `0ee88b9`; гейт 2 на
> `2b07f75` Release 12/12 `375.97 s` + ASan 12/12 `434.23 s`; ASan на `0ee88b9`/`dcb3063` — UAF
> в тесте, не прод-код; unit 243 / 183 904, `automation:*` 29/29 (1450), регресс 100/100 (4846));
> **в установленную сборку `f52f156` не входит — новая dmg после 2b–2d/решения.** Scope v1:
> эффекты на треках/bus/мастере через `PluginParameterTarget` + `PluginParameterMap.h`
> (normalized↔native, `validatePoints`, 10k), listing builtin/external, `get/set/
> clearPluginParameterAutomation` (normalized 0..1), plugin-kind point CRUD, static guards;
> **clip-плагины и инструменты вне v1**; **write-on-move plugin-параметров (2b), рецепт v5 (2c),
> UI lane picker / FX ParamRow (2d) — pending.** **P2-1 (1a+1b+1c+1d) доставлено в `main`; установлено в сборке `f52f156` (devops,
> 2026-12-21; dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3,
> GUI не запускался — installed — awaiting owner acceptance; rollback `…20261221T151534Z/` =
> прежняя `5bec73a`).** **P2-1a automation core** — доставлено merge `f95bbd2` (`feat/p2-1a-
> automation-core`: `8e5cad0` + фикс `b8fd611`; ревью `approve with comments` на `b8fd611`; гейт 2
> на `b8fd611` Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`); **P2-1c recipe v4** — доставлено
> merge `08f37c4` (`85f0e63`; ревью `approve with comments`; гейт 2 Release 12/12 `363.30 s` +
> ASan 12/12 `415.24 s`); **P2-1b modes/write-on-move** — доставлено merge `1fdc21e` (`110f773` +
> фикс `5e77759`; ревью `approve with comments` на `5e77759`; гейт 2 Release 12/12 `371.60 s` +
> ASan 12/12 `421.95 s`); **P2-1d lane UI** — доставлено merge `f52f156` (ветка
> `feat/p2-1d-lane-ui` от `main` `689e42c`: `ef80e71` + фикс `553e40c`; ревью `approve with
> comments` на `553e40c` — M1/M2 закрыты, engine-parity 75 assertions; гейт 2 на `553e40c`
> Release 12/12 `370.91 s` + ASan 12/12 `427.92 s`; гейт на `ef80e71` до фикса: ASan 11/12 —
> флейк `playback_selftest`, на `553e40c` прошёл — не канон): `AutomationLaneLayout.h` (64 px лейн
> = header 22 + curveBand 38 + 4 под выбранным треком, master-лейн внизу, gutter 112 px, hit
> 9 px, Bézier-ручка 8 px, engine-совместимый Bézier, регресс геометрии без лейнов),
> `AutomationSnap.h` (`off/0.1/0.25/1 s`, сетка от 0, Alt), `AutomationLaneModel.h` (настройки
> `ui.automation*`), Session point API, лейн в `MainComponent` (открытие/закрытие `AUTO`/`×`,
> подъезд под выбранный трек, точки/Bézier/Linear/Clear, Vol/Pan/режимы, snap, live-пасс `WR`,
> orphan hint, `EditActionLock` `"automation"` 6→7, busy scrim, `isRecording()` guard, pair-лейн
> через pair API — селектор режима disabled, live-пары нет), `MixerPanel` `AUTO`/`WR`-бейджи, все
> **39 ключей `Auto_*`** в коде (4 — 1b, 35 — 1d). **Приёмка** (визуал/драг/скролл/меню/live/busy/
> RU) — на установленной сборке `f52f156` по `MANUAL_TEST_P2.md` `[1d]` / §3c (владелец ещё не
> принимал). Фикс `553e40c` (ревью): M1 — engine Bézier parity (`curve*2` в `bezierPoint`,
> parity-тест 75 assertions), M2 — `layoutTrackFxRow` (резерв B/FX, `AUTO` скрыт при <16 px,
> unit), minors (кэш `AutomationCacheKey`, `pointAt`/без копии вектора, один `AUTO→WR` бейдж и
> др.). Follow-ups: pair-лейн (mode disabled/live pair нет) + pair-стрип FR-MX-4; порог `AUTO`
> 16–23 px/стрипы <54 px; `paint` всё ещё строит `juce::Path` (как существующий); GUI-визуал/
> статус после drag/undo — ручная проверка.
> **P2-1b modes/write-on-move — доставлено merge `1fdc21e`** (`feat/p2-1b-modes-write`: `110f773` +
> фикс `5e77759` от `03f9712`; дельта-ревью `approve with comments` на `5e77759`; гейт 2 на
> `5e77759` Release 12/12 `371.60 s` + ASan 12/12 `421.95 s`): per-track режимы
> `read/touch/latch/write` (`AutomationModes.h`, persist в Edit), write-on-move (пасс = одна undo
> `Automation pass`, dirty по открытым действиям, punch-out, latch до Stop, `write→latch` мастера
> только если писал, offline render resume, `isRecording()` guard), обобщённые offset-жесты
> pan/мастера, отказ участнику linked-pair, WR-бейдж; ключи `Auto_BadgeWrite`/
> `Auto_NotPlayingHint`/`Auto_WriteFailed`/`Auto_PassRecorded` — в коде в 1b; остальные 35 `Auto_*` —
> в коде в 1d; lane/селекторы/live-область — доставлено `f52f156`, pair-стрип — FR-MX-4. **P2-1c recipe v4 —
> доставлено merge `08f37c4`** (`feat/p2-1c-recipe-v4`: `85f0e63` от `f7e73a7`; ревью
> `approve with comments`; гейт 2 на `85f0e63`: Release 12/12 `363.30 s` + ASan 12/12
> `415.24 s`): `MixRecipe` v4 — `panAutomation[]`, `masterAutomation`, `pairAutomation[]` по
> `pairId`; v4-поля в `<4` отвергаются; дубли запрещены; захват пары — один раз в
> `pairAutomation[]` (`optional:true`); конфликты участника пары — ошибка; `--apply-mix`/
> `MixFileModel.h` v1..v4; старые сцены остаются v3. Session API для
> track volume/pan, master volume/pan и linked-pair, конвертер `AutomationMap.h`, master mute
> wins, orphan-предупреждение при open, static setter guards, undo/redo fix —
> [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4z. **Все подпакеты 1a–1d доставлены; все 39 ключей §5 в
> коде.** P2-1 (1a–1d) входит в установленную сборку `f52f156` (`51fd6e04…`/dmg `3335bcd6…`,
> devops 2026-12-21, installed — awaiting owner acceptance; прежняя `5bec73a` — rollback).
> не меняет требования — контракт стадии в [`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.12 (FR-AUT-1…8)
> и план — в [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md) §3 (P2-1/P2-2). Ручная приёмка —
> [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md).
> **Скоуп:** `raw-radio-studio` (десктоп, JUCE 9.0.3 + Tracktion Engine 3.5.0, C++20),
> аранжировка (`MainComponent`) и микшер (`MixerPanel`).
> **Язык UI-строк:** EN — дословно ASCII-строки из таблиц (§5), RU — перевод в
> `src/ui/UiTranslationsRu.cpp` (единственный allowlist кириллицы) через каталог `TextKey`/`tr`;
> выбор в Settings → **Язык** (`ui.language`); ошибки движка `src/studio` остаются EN.
> В вайрфреймах — EN-строки, в тексте — русские пояснения. Новые ключи получают префикс `Auto_`
> и **не дублируют** существующие (`Fx_BusyText`, `Mixer_Master` переиспользуются, §5.2).
>
> **Пакеты P2-1 (актуальная нумерация `PLAN_STUDIO_LEVEL.md` §3):** **1a** — ядро/core API
> (**delivered `f95bbd2`**), **1c** — рецепт v4 (`panAutomation[]`, `masterAutomation`,
> `pairAutomation[]`, pair по `pairId`), **1b** — режимы + write-on-move, **1d** — lane UI и ключи
> `Auto_*`, **1e** — верификация/приёмка. В тексте §1–§4/§6 и в `MANUAL_TEST_P2.md` метки
> исходной разбивки (`1b` — лейн, `1c` — write-on-move, `1d` — верификация/рендер) соответствуют
> нынешним **1d**, **1b** и **1e** соответственно. Разбиение и статусы — §8.

---

## 0. Принципы и что НЕ входит

1. **Модель = движковая** (FR-AUT-2). Кривые — это `te::AutomationCurve` на
   `AutomatableParameter` (точки `{time, value, curve}`), движок Tracktion 3.5.0, своего
   параллельного стора нет. Студия только рисует/редактирует точки и пишет их через Session API.
2. **Два параметра, три цели** (FR-AUT-1): **volume** и **pan** для (а) **трека**, (б) **мастера**,
   (в) **linked-pair** (одна кривая на пару, применяется один раз к обоим участникам).
3. **Один жест = один вызов Session API = одна undo-транзакция** (FR-AUT-5). Проезд записи
   (pass) — одна транзакция, а не по точке.
4. **Режим — на цель, не на параметр** (так в движке, §1.1): у трека громкость и панорама делят
   один `Track::automationMode`; у мастера — `Edit::getMasterTrack()->automationMode`; у пары —
   один режим пары. В лейне это **один** селектор `Read/Touch/Latch/Write`, общий для `Vol` и `Pan`.
5. **Лейн — только под выбранным треком**; master-лейн — внизу стека; оба — переменная строка
   **64 px**, вставленная в вертикальный стек лейнов, не меняя `uniformLaneHeight`, пресеты и
   геометрию клипов (FR-AUT-6).
6. **Состояние UI — в настройках приложения**, кривые и режим — в `.tracktionedit` (FR-AUT-7):
   вторую копию кривых в `studio/notes.json`/рецепт R5 не пишет.

**Не входит в P2 (границы FR-AUT-8):**

- автоматизация параметров плагинов (P2-2), любые параметры кроме volume/pan;
- trim/relative-режим как отдельный режим (движок его не имеет; существующий в студии
  fader-trim кривой в `Read` сохраняется — §4.4, ничего нового не вводится);
- MIDI-learn / control-surface arming, автоматизация по темпу/битам, автоматизация мониторинг-
  лимитера и любых monitoring-path контролов;
- мультивыделение точек, рамка выделения, копирование/вставка точек, reorder точек drag'ом;
- лейн для return/шин (шин-треков) — follow-up; pair-стрип как отдельная панель — R4.

---

## 1. Модель, движок, инварианты (для разработчика)

### 1.1 Привязка к Tracktion Engine 3.5.0 (факты, на которые опирается UX)

| Что | Движок | Следствие для UI |
|---|---|---|
| Параметр громкости трека/мастера | `VolumeAndPanPlugin::volParam` (range `0..1`, значение — позиция фейдера `te::decibelsToVolumeFaderPosition`; `+6 dB = 1.0`) | точка хранит позицию фейдера; `-inf` = `0`; `+6 dB` — верх оси лейна |
| Параметр панорамы | `VolumeAndPanPlugin::panParam` (range `-1..+1`) | точка хранит панораму `-1..+1`; нормализация в `0..1` — только для рисования |
| Мастер | `Edit::getMasterSliderPosParameter()` / `getMasterPanParameter()` | те же параметры и конвертеры, что у трека |
| Кривая | `AutomationCurve` на параметре (`addPoint(time, value, curve, um)`, `removePoint`, `setCurveValue`, `getValueAt`, `getBezierHandle(index)`) | `curve` ∈ `-1..+1` (0 = линейно), сегмент справа от точки; форма рисуется по движковой кривой — экран и звук совпадают |
| Режим | `Track::automationMode` (`CachedValue<AutomationMode>`, сохраняется в Edit XML); `getAutomationMode(param)` → `param.getTrack()->automationMode`, для мастера — `masterTrack->automationMode` | **один режим на трек** (Vol и Pan), отдельный у мастера, сохраняется с Edit, undo доступен |
| Запись движением | `AutomationRecordManager`: `parameterChangeGestureBegin/End`, `postAutomationChange`; флаш точек на message thread **10 Гц** (батчи); `simplifyAfterRecording` по умолчанию включён; `glide` — движковая настройка | точки появляются в лейне во время проезда пачками ~100 мс; запись идёт только на message thread, аудио-колбэк ничего не аллоцирует |
| Punch-out | `parameterChangeGestureEnd`: `touch` → punch-out; `latch` → писать до остановки; `write` → punch-out **и `track->automationMode = latch`** | отпускание в `Write` переводит трек в `Latch` (селектор/тултип обновляются) — поведение движка, не баг |
| Write punch-in | на старте play движок прокалывает только параметры с уже существующей кривой (`punchInWriteParams` → `hasAutomationPoints()`); без кривой запись начинается с первого движения | «Write с пустой кривой» = запись с первого жеста (как Touch), затем → Latch |
| Значение без жеста | изменение параметра без `gestureBegin` (колесо) при play + writing: `touch` — авто-punch-out через 2 с; `latch` — пишет до stop; `write` — punch-out через 2 с + → Latch | колесо в студии всё равно инкапсулируется в жест (burst 400 мс, §4.5) — поведение предсказуемо |
| Флаги чтения/записи | `TransportControl` `automationRead`/`automationWrite` (оба default `true`) | Session держит оба `true`; тумблеров «читать/писать автоматизацию» в v1 нет |

### 1.2 Session API (контракт для `cpp-audio-dev`; имена — предложение, смысл обязателен)

> **Факт P2-1a (доставлено `f95bbd2`: `feat/p2-1a-automation-core`, `8e5cad0` + фикс `b8fd611`):**
> в коде уже есть ядро API с другими именами — `setTrackAutomation` / `clearTrackAutomation` /
> `offsetTrackAutomation` / `getTrackAutomation` (track volume/pan), `setMasterAutomation` /
> `clearMasterAutomation` / `offsetMasterAutomation` / `getMasterAutomation`,
> `setPairAutomation` / `clearPairAutomation` / `offsetPairAutomation` / `getPairAutomation`;
> legacy `set/clear/offset/getTrackVolumeAutomation` + gesture-методы. Точечный CRUD
> (`addAutomationPoint`, drag и т.п.) и режимы/запись — следующие подпакеты (1b/1d); таблица
> ниже остаётся контрактом для них.

Один вызов = одна операция пользователя = одна undo-транзакция (FR-AUT-5):

| Вызов (предложение) | Что делает | Undo-имя (одна транзакция) |
|---|---|---|
| `AutomationTarget { Track{index} , Master, Pair{groupIndex} }`, `AutomationParam { Volume, Pan }` | адресация цели | — |
| `getAutomationPoints(target, param)` → `{timeSeconds, value, curve}[]` | чтение кривой (в домене параметра) | — |
| `addAutomationPoint(target, param, timeSeconds, value, error)` → index | вставка точки (сортировка движком) | `Add automation point` |
| `beginAutomationPointDrag(target, param, index, error)` / `updateAutomationPointDrag(timeSeconds, value, error)` / `endAutomationPointDrag()` | drag точки одним жестом (без save/rebuild на каждый mouse-move) | `Move automation point` |
| `setAutomationPointCurve(target, param, index, curve, error)` (+ gesture-вариант для drag ручки) | форма сегмента `-1..+1` | `Curve shape` |
| `deleteAutomationPoint(target, param, index, error)` | удаление точки | `Delete automation point` |
| `clearAutomation(target, param, error)` | удалить кривую целиком | `Clear automation curve` |
| `getAutomationMode(target)` / `setAutomationMode(target, mode, error)` | режим (на трек / мастер-трек / пару) | `Automation mode` |
| `isAutomationRecording(target, param)` | идёт ли сейчас запись (`AutomatableParameter::isCurrentlyRecording()` + флаг по парсингу) | — |
| `beginAutomationWriteGesture(target, param, error)` / `endAutomationWriteGesture()` | жест записи (движковый `parameterChangeGestureBegin/End`); при play+не-Read; `end` закрывает пасс-транзакцию | пасс: `Automation pass` (одна на весь проезд) |
| `setAutomationWriteValue(target, param, value, error)` | значение во время жеста записи (dB/pan; движок сам пишет точки) | входит в пасс |
| `beginAutomationOffsetGesture / offsetAutomationCurve(delta) / endAutomationOffsetGesture` | `Read` + play + есть кривая: сдвиг всей кривой (обобщение существующего `beginTrackVolumeAutomationGesture`/`offsetTrackVolumeAutomation`/`endTrackVolumeAutomationGesture` для volume трека) | `Offset automation curve` (volume трека — прежнее имя) |
| `getAutomationValue(target, param)` / преобразования `automationValueFromDb/DbFromValue` | единый конвертер (FR-AUT-2), тесты на краях `-inf`, `-40`, `0`, `+6` и pan `-1/0/+1` | — |
| orphan-скан при open: `getIgnoredAutomationCount()` / предупреждение | кривая без параметра игнорируется, открытие не падает (FR-AUT-7) | — |

**Пасс = одна транзакция.** Session открывает `UndoManager::beginNewTransaction("Automation pass")` на
старте пасса (gesture begin; для `Write` с существующей кривой — на play-start punch-in) и **не**
начинает новую транзакцию на каждую порцию движкового флаша (10 Гц). `punchOut` (gesture end для
`touch`/`write`, transport stop для `latch`/`write`) закрывает пасс; статус — `Auto_PassRecorded`.
Внутренние операции Session во время открытого пасса не должны вызывать `beginNewTransaction`.
Побочный эффект движка `write → latch` попадает в ту же транзакцию (undo возвращает кривую и
режим — задокументировано, §7 п. 9).

### 1.3 Изменения в существующих модулях (минимум, без ломки)

| Файл | Что | Почему |
|---|---|---|
| `src/ui/AutomationLaneLayout.h` (**новый, pure**, JUCE-geometry, без Tracktion) | вставка строки лейна в вертикальный стек: `automationLaneHeight = 64`, `headerHeight = 22`; `rows(area, numTracks, laneHeight, scrollOffsetY, bool trackLane, bool masterLane)` → `Row{kind: Track/Automation/Master, trackIndex, rect}`; `trackRects(rows)`; `stackHeight`, `maxScrollOffset`, `clampScrollOffset`, `rowAtY`; `laneCurveBand(rect)` | единая геометрия для paint/hit-test/скролла; при `false/false` результаты **побитово** совпадают с `track_lane::computeLaneRects`/`laneIndexAtY` (unit-тест регрессии) |
| `src/ui/TrackLaneLayout.h` | **не трогать** (`computeLaneRects`, `uniformLaneHeight`, `laneIndexAtY`, `splitLane`, `controlAt`, `gutterWidth = 112` — как есть) | пресеты высоты 56/72/96 и `laneIndexAtY` не ломаются |
| `src/ui/MainComponent.{h,cpp}` | `rebuildTrackLaneRects()` дополнительно заполняет `automationLaneRect`/`masterLaneRect` (по `autolane::rows`), hit-тесты по `trackLaneRects` остаются (прямоугольники треков сдвигаются, строка лейна в массив треков не входит); перестроение на смене выделения/открытии лейна; paint лейна; `getMouseCursor`; `keyPressed` (Delete приоритет точки); `EditActionLock::lockedPanels` + `"automation"` (массив 6 → 7 + unit-тест + `refreshTransportUi`); `persistUiState`/`loadSettings` (§1.4); `showStatus` сообщений §5 | лейн живёт в существующей аранжировке, без нового overlay |
| `src/ui/MixerPanel.{h,cpp}` | `StripControls::auto` (track — в `fxRow` перед `B`/`L`; master — новая строка 14 px над `pan`); состояния/`WR`; в `mouseDown/Drag/Up` ветка записи по режиму (§4); badge hit-test | бейдж `AUTO`/`WR`, запись движением |
| `src/studio/Session.{h,cpp}` | API §1.2, конвертер, orphan-скан, `setReadingAutomation(true)`/`setWritingAutomation(true)` | FR-AUT-2/3/4/5/7 |
| `src/ui/UiText.h` / `UiText.cpp` / `UiTranslationsRu.cpp` | новые ключи §5 + unit-тест бюджетов RU | i18n |
| `src/studio/MixRecipe*` | поля **v4** (P2-1c: `panAutomation[]`, `masterAutomation`, `pairAutomation[]`, pair по `pairId`; схема — не предмет UX; в 1a их нет) | план §3 |

### 1.4 Настройки приложения (`juce::PropertiesFile`, НЕ проект)

| Ключ | Значение | Default | Примечание |
|---|---|---|---|
| `ui.automationLaneOpen` | bool | `false` | лейн под выбранным треком открыт |
| `ui.automationMasterLaneOpen` | bool | `false` | master-лейн внизу стека открыт |
| `ui.automationParam` | `vol` / `pan` | `vol` | активный параметр трек-лейна (вид) |
| `ui.automationMasterParam` | `vol` / `pan` | `vol` | активный параметр master-лейна |
| `ui.automationSnap` | `off` / `0.1` / `0.25` / `1` | `off` | snap точек по времени, общий для всех лейнов (FR-AUT-6) |

В `.tracktionedit` пишутся только **кривые** и **режимы** (`Track::automationMode`). В
`studio/notes.json` кривые/режимы **не** дублируются (FR-AUT-7). В рецепт `mix.json` режимы
не входят (рецепт — микс, не view/arm-состояние).

### 1.5 Persistence, relocation, orphan (FR-AUT-7)

- Кривая едет внутри `.tracktionedit` (движковый state параметра); Save/Open/перенос папки
  проекта — без потерь. Второй копии нет.
- Открытие проекта с кривой, ссылающейся на несуществующий параметр (например, удалённый
  трек/плагин после ручной правки `.tracktionedit`), **не падает**: кривая игнорируется,
  звук идёт от статического значения; в строку статуса один раз выводится предупреждение
  `Auto_OrphanIgnored` (`{n}` — число пропущенных кривых). Диалога нет.
- Если лейн открыт на цели с осиротевшей кривой — полоса кривой показывает предупреждение
  `Auto_OrphanLane`, контролы лейна (кроме закрытия) disabled.

---

## 2. Лейн автоматизации

### 2.1 Размещение и геометрия

**Решение: фиксированная высота строки лейна `64 px`** (не переменная 56–72 и не зависит от
пресета высоты дорожек).

Обоснование:
- Строка лейна **вставляется между строками стека** и не участвует в `uniformLaneHeight(areaHeight,
  numTracks, preset)`: формула трек-лейнов получает те же входы, что и сейчас, — открытие лейна
  **не сжимает** дорожки и не меняет пресеты 56/72/96; стек просто становится выше на 64 px, и
  `maxScrollOffset` растёт на 64 px (при нехватке места появляется/удлиняется вертикальный
  скроллбар — `updateLaneScrollBar` использует `autolane::maxScrollOffset`).
- 64 = `headerHeight 22` + `curveBand 38` + отступы 4 (2+2). 38 px полосы хватает на 8-пиксельные
  маркеры с 9-пиксельной hit-зоной (≥ 8–10 px), читаемые подписи оси и ручку Безье; при 56 px
  полоса падает до 30 px и точки «слипаются» с заголовком; при 72 px лейн уже сравним с
  large-пресетом дорожки и съедает место в невысоком окне. Константа зависит только от лейна.
- Переменная высота по пресету (`presetHeight`) усложнила бы scroll-математику и hit-тесты без
  пользы; при желании позже — `autolane::laneHeightForPreset()` (не в P2).

Правила стека:
- **Трек-лейн** — сразу **под** выбранным треком (между его строкой и следующим треком);
  показывается при `ui.automationLaneOpen && selectedTrackIndex >= 0`; при смене выделения
  переезжает под новый выбранный трек. Для участника linked-pair лейн показывает **кривую
  пары** (`Pair Vol`/`Pair Pan`, §2.2).
- **Master-лейн** — последней строкой стека, после последнего трека (включая master-строку
  подсветки нет); показывается при `ui.automationMasterLaneOpen`; оба лейна могут быть открыты
  одновременно.
- Координаты по X — как у строк треков: `lane.x = area.x + hMargin`, ширина `area.width - 2*hMargin`;
  левая **112 px** — переиспользуемый `track_lane::gutterWidth` (подпись/ось), полоса кривой —
  `lane.withTrimmedLeft(gutterWidth)`; отображение времени ↔ x — **то же**, что у клипов и линейки:
  `Timeline::xForTime/timeForX(time, currentTimelineWindow(), trackTimelineArea)`. Кривая
  выровнена с клипами и плейхедом на любом зуме.
- Открытие лейна: если нижняя граница строки ниже видимой области — скролл минимально
  докручивается (clamp), чтобы строка была видна. Закрытие/смена выделения — scroll offset
  только clamp'ится (вид не прыгает).
- Плейхед и линии маркеров/регионов рисуются **поверх** лейна (позиция читается в лейне).
- `EditActionLock`: лейн — панель, мутирующая Edit; в `lockedPanels` добавляется `"automation"`
  (unit-тест списка), при `anyExportBusy()` лейн и его контролы disabled, поверх полосы — scrim
  и текст `Fx_BusyText` (существующий ключ, `Offline render in progress - editing locked`).

Анатомия строки (64 px):

```
┌─ lane (x = area.x + hMargin, width = area.width - 16) ─────────────────────────────────────┐
│ gutter 112 px                    │ header 22 px: controls (right-aligned)                  │
│  AUTO TRK 3                      │  [Vol][Pan]  [Read ▾]  [Off ▾]                     [x]  │
├──────────────────────────────────┼─────────────────────────────────────────────────────────┤
│  -24                             │  curveBand 38 px: сетка, кривая, точки, ручка Безье     │
└──────────────────────────────────┴─────────────────────────────────────────────────────────┘
```

### 2.2 Контролы заголовка лейна

Заголовок — painted-строка 22 px (контролы высотой 18 px, вертикально по центру: `y+2..y+20`);
слева в gutter — подпись, справа от gutter (от `lane.x + gutterWidth + 4`), прижаты к правому краю
(`lane.right - 4`): `[параметр] [режим ▾] [snap ▾] … [×]`.

| Контрол | Стиль / размер | Enabled когда | Поведение | Строка (ключ) |
|---|---|---|---|---|
| Подпись (gutter, `uiSemiBold(10)`, `textSecondary`) | `AUTO` + цель: `TRK {n}` / `Master` / `Pair`; при записи на этом лейне — `WR` + цель цветом `brand::record` | всегда | только индикация; `WR` = `session.isAutomationRecording(target, param)` | `Auto_Badge` (+ `Auto_BadgeWrite`, `Mixer_Master`, `Auto_CaptionPair`); `TRK {n}` — существующий токен как в FX |
| Переключатель параметра (чипы) | трек: `[Vol][Pan]`; мастер: `[Master Vol][Master Pan]`; пара: `[Pair Vol][Pair Pan]`. Высота 18, ширина = текст + 16 (`uiMedium(11)`), gap 2; on = `accentMuted` фон + `borderFocus` рамка + `textPrimary`, off = `bgTertiary` + `border` + `textSecondary`, hover — `borderHover` | не busy, не запись на этом лейне | переключает активный параметр лейна (вид, §1.4); сбрасывает выбранную точку; **режим не меняется** (он общий) | `Auto_ParamVolume` / `Auto_ParamPan` / `Auto_ParamMasterVolume` / `Auto_ParamMasterPan` / `Auto_ParamPairVolume` / `Auto_ParamPairPan` |
| Селектор режима | «ComboBox» 84×18 (`bgTertiary`, 1 px `border`, `uiRegular(11)`, шеврон 8 px `textSecondary`); popup: `Read` / `Touch` / `Latch` / `Write` с галочкой текущего | не busy, не запись на этом лейне | `session.setAutomationMode(target, mode)` — одна undo-транзакция; точки не уничтожаются; статус `Auto_ModeStatus`; тултип `Auto_ModeTip` | `Auto_ModeRead` / `Auto_ModeTouch` / `Auto_ModeLatch` / `Auto_ModeWrite` |
| Селектор snap | «ComboBox» 84×18 (min 64 при тесной ширине); popup: `Off` / `0.1 s` / `0.25 s` / `1 s` | не busy | пишет `ui.automationSnap` сразу (app setting, не проект); snap — только по времени (§3.5); тултип `Auto_SnapTip` | `Auto_SnapOff` / `Auto_Snap01` / `Auto_Snap025` / `Auto_Snap1` |
| Закрытие `×` | 18×18, две штриховые линии 8 px `textSecondary`, hover — `bgElevated` + `textPrimary` | не busy | закрывает лейн (трек — `ui.automationLaneOpen=false`; мастер — `ui.automationMasterLaneOpen=false`); **режим не сбрасывается** (armed остаётся, бейдж на стрипе акцентный); тултип `Auto_LaneCloseTip` | — |
| Полоса кривой (вся `curveBand`) | см. §3 | не busy, не orphan, не запись на этом параметре | редактирование точек (§3.4); тултип `Auto_LaneHint` | — |

**Режим — один на трек (явно).** В движке Tracktion 3.5 (`tracktion_Track.h`:
`juce::CachedValue<AutomationMode> automationMode`, `IDs::automationMode`) режим хранится на
треке, а `getAutomationMode(AutomatableParameter&)` возвращает `track->automationMode` (для
master-параметров — `Edit::getMasterTrack()->automationMode`). Поэтому **volume и pan трека делят
один режим**: переключение `Read → Touch` в лейне `Pan` меняет `Track::automationMode`, и
селектор в лейне `Vol` этого же трека (и тултип бейджа на стрипе) покажут `Touch`. Отдельного
режима на параметр нет и не вводится. У мастера — свой режим (master-трек), у пары — свой (пара).

### 2.3 Бейдж `AUTO` / `WR` на стрипе микшера

| Где | Геометрия | Состояния | Клик |
|---|---|---|---|
| Стрип трека | новый прямоугольник `StripControls::auto` в существующей `fxRow` (14 px), **слева** от `B`/`L` и `FX`: ширина `jlimit(24, 34, fxRow.getWidth()/3)`, высота 12 (`reduced(1,1)`), шрифт `uiSemiBold(8)`, текст по центру | `idle`: `bgPanel` + `border` + `textSecondary`, текст `AUTO`; `armed` (лейн этого трека открыт **или** `getAutomationMode(target) != Read`, или у пары/трека есть включённый режим): `accentMuted` + `accent` рамка/текст, `AUTO`; `writing` (`isAutomationRecording` по любому параметру цели): фон `brand::record` @22 %, текст/рамка `brand::record`, текст `WR`; `busy` (render lock): `textDisabled` | переключает лейн под этим треком: если лейн открыт на этом треке — закрыть, иначе открыть и **выбрать трек** (`selectedTrackIndex = index`, снять выделение клипа, перестроить лейауты). Тултип `Auto_BadgeTip` с названием режима (`Automation: Read. Click to show the lane.`) |
| Стрип мастера | новая строка 14 px **над** `pan` (после `limiterCeiling`), полная ширина внутренней области, та же отрисовка | те же; `writing` при записи master volume или pan | переключает master-лейн (`ui.automationMasterLaneOpen`); тултип тот же |
| Return/шин-стрип | бейджа нет (вне scope) | — | — |

`WR` важнее `armed` (пока идёт запись — красный `WR`). Индикация смены режима: тултип бейджа
всегда содержит текущий режим; при смене режима в лейне — статус `Auto_ModeStatus`.

### 2.4 Вайрфреймы

**(A) Лейн выбранного трека, параметр `Vol`, режим `Read`, точек нет:**

```
┌────────────────────────────────────────────────────────────────────────────────────────────┐
│ TRK 1 mic        [●][M][S][M1] │ ████ clip ████████████████                                │ 72
│ TRK 2 guitar     [●][M][S][M2] │        ██████ clip ██████                                │ 72
│ AUTO TRK 2   [Vol][Pan] [Read ▾] [Off ▾]                                           [×]     │ 22
│    0 ────────────────────────────────────────────────────────────────────────────────────   │
│  -12 ────────────────────────────────────────────────────────────────────────────────────   │ 38
│  -24 ────────────────────────────────────────────────────────────────────────────────────   │
│  -40 ──────────────────────────────── No points. Double-click to add one. ──────────────   │
│ TRK 3 room_l     [ ][M][S][M3] │ ██████████████████████████                               │ 72
│ TRK 4 room_r     [ ][M][S][M4] │ ██████████████████████████                               │ 72
├────────────────────────────────────────────────────────────────────────────────────────────┤
│ TRK 5 vocal      [●][M][S][M5] │  (ниже — master-лейн последней строкой стека)             │ 72
│ AUTO Master  [Master Vol][Master Pan] [Read ▾] [Off ▾]                             [×]     │ 22
│    0 ────────────────────────────────────────────────────────────────────────────────────   │
│  -24 ────────────────────────────────────────────────────────────────────────────────────   │ 38
└────────────────────────────────────────────────────────────────────────────────────────────┘
```

Подписи оси — в gutter справа от метки (`lane.x + gutterWidth - 4`, `uiRegular(7.5)`,
`textTertiary`), горизонтальные линии сетки `brand::border @0.5` 1 px по меткам; при включённом
snap — вертикальные линии по сетке шага `brand::border @0.35`.

**(B) Кривая с точками; выбрана точка и видна ручка Безье:**

```
│ AUTO TRK 2   [Vol][Pan] [Touch ▾] [0.25 s ▾]                                       [×]     │
│    0 ─────────────●════════════════●─────────────────────────────────────────────────────   │
│  -12 ────────────╲                  ╲                         ●──────────────────────────   │
│  -24 ─────────────╲────●─────────────╲───────────────────────────────────────────────────   │
│  -40 ──────────────╲──────────────────╲─────────◇───────────────────────────────────────    │
│                         ▲             ▲                                                     │
│                    selected point    shape handle (drag = bend, double-click = linear)      │
```

- Кривая: 1.5 px `brand::accent`; записываемая (live) часть — 2 px `brand::record`.
- Точка: круг r=4 (`brand::accent`, обводка 1 px `brand::bgWindow`); hover r=4.5; выбранная
  r=5 с кольцом 1.5 px `brand::textPrimary`; точка в проезде — `brand::record`.
- Ручка формы сегмента: ромб 6×6 (`textSecondary` → `accent` при hover/drag), рисуется **только
  у выбранной точки** и только если у неё есть правая точка; позиция — движковая
  `AutomationCurve::getBezierHandle(index)` (при `curve == 0` — середина хорды).
- Маркер текущего значения: кольцо r=2.5 `brand::textPrimary @60%` на кривой в x плейхеда,
  пока транспорт играет (и режим ≠ Read, или кривая непуста).

**(C) Проезд записи (режим `Latch`, удержание после отпускания):**

```
│ WR TRK 2    [Vol][Pan] [Latch ▾] [Off ▾]                                           [×]     │
│    0 ───●═══════●▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓●▶                                     │
│  -12 ──────╲═════╲▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓  пишется последнее значение до Stop   │
│  -24 ────────────●▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓                                      │
│  -40 ───────────────────────────────────────────────────────────────────────────────────   │
```

`▓` — область пасса (pass start x … playhead x, `brand::record @18%`); точки, записанные
этим пассом, — `brand::record`; `▶` — плейхед (рисуется поверх лейна). Заголовок — `WR`,
параметр и режим недоступны (disabled), закрытие и snap доступны.

**(D) Стрипы микшера (бейдж):**

```
┌──────────┐ ┌──────────┐ ┌──────────┐ ┌───────────┐
│   mic    │ │  guitar  │ │  room_l  │ │  Master   │
│          │ │          │ │          │ │           │
│[FX][B][AUTO]  [FX][B][AUTO] [FX][B][AUTO]   (master)  │
│  idle    │ │  armed   │ │  WR       │ │  [AUTO]   │   ← armed: accentMuted; WR: record
│  ...     │ │  ...     │ │  ...      │ │  ...      │
└──────────┘ └──────────┘ └──────────┘ └───────────┘
```

### 2.5 Фокус и клавиатура

- Клик по лейну/его контролам забирает фокус аранжировки (`grabKeyboardFocus`, как сейчас в
  `mouseDown` аранжировки): `Delete`/`Backspace` удаляет **выбранную точку**, если она есть, иначе
  работает прежнее «удалить клип» (клип в этот момент не выбран — клик по лейну снимает выбор
  клипа). `Cmd/Ctrl+Z` — глобальный undo; `Esc` — отмена активного перетаскивания точки/ручки
  (без записи в undo-стек, как drag маркера).
- Клик по кривой **не** двигает плейхед (seek остаётся на линейке/таймлайне).
- Текстовых полей в лейне нет; `Space/R/A/F/Home` и зум работают как раньше.

---

## 3. Точки и кривая

### 3.1 Ось значения

| Параметр | Низ полосы | Верх полосы | Закон | Метки/сетка | Readout |
|---|---|---|---|---|---|
| Volume (трек / мастер / пара) | mute detent `-inf` | `+6.0 dB` | закон фейдера FR-MX-1 (`FaderTaper.h`, линейно в дБ `-40…+6`, unity ≈ 0.870; `p=0` — mute) | линии/метки `0`, `-12`, `-24`, `-40` (и линия `+6` по верху) | `-6.2 dB`, `+3.0 dB`, `-inf` |
| Pan | `L` (`-1.0`) | `R` (`+1.0`) | линейно | `R` (верх), `C` (середина), `L` (низ); пунктир ±0.5 без меток | `L 35`, `C`, `R 40` |

- Конвертация значения — **один конвертер** в `Session` (§1.2): dB ↔ позиция движка
  (`decibelsToVolumeFaderPosition` / `volumeFaderPositionToDB`), pan — `-1..+1` (домен
  `panParam`). В UI y считается по закону фейдера (та же таблица, что у фейдера микшера);
  «нормализация 0..1» — только для рисования.
- Точки, пришедшие из рецепта выше `+6 dB` (рецепт допускает до `+12`), рисуются **clamp'нутыми**
  к верху полосы; readout показывает реальное значение; **редактирование** в лейне clamp'ится
  к `[-inf, +6]` (также движок ограничивает `volParam` диапазоном `0..1` = `+6 dB`, см.
  `EPIC9_GAPS.md` §5.4j C11).
- Readout выбранной/перетаскиваемой точки — в строке статуса: `Auto_PointReadout` = `{time}  {value}`
  (время `M:SS.s`, как `fxwin::formatClipTime`); после отпускания — обычный статус.

### 3.2 Рисование

| Элемент | Стиль |
|---|---|
| Фон строки лейна | `brand::laneAlt`; 1 px `brand::border` сверху и снизу (отделяет от соседних трек-лейнов) |
| Сетка значения | 1 px `brand::border @0.5` по меткам оси; при snap ≠ off — вертикальные 1 px `brand::border @0.35` по шагу |
| Кривая | 1.5 px `brand::accent` (flat-cap/round-join), рисуется по сегментам через движковую кривую (`getValueAt` / bezier) — совпадает со звуком |
| Кривая в записи (live) | 2 px `brand::record` на области пасса (от x старта пасса до плейхеда); остальная кривая остаётся `accent` |
| Точки | см. §2.4(B); в записи — `brand::record` |
| Ручка Безье | ромб 6×6, только у выбранной точки с правым соседом; `textSecondary`, hover/drag — `accent` |
| Область пасса | заливка `brand::record @18%` от x старта пасса до x плейхеда |
| Маркер текущего значения | кольцо r=2.5 `textPrimary @60%` на кривой в x плейхеда (при play) |
| Плейхед / маркеры | поверх лейна (существующая отрисовка) |
| Пустая полоса | по центру `Auto_EmptyLane` (`uiRegular(11)`, `textTertiary`) |
| Orphan | по центру `Auto_OrphanLane` (`uiRegular(11)`, `brand::warning`) |
| Busy (render) | scrim `bgWindow @60%` + `Fx_BusyText` по центру (`textSecondary`) |

Плейхед двигается 30 Гц и так (pump); кривая в проезде обновляется по флашу движка (10 Гц) —
перерисовка лейна привязана к существующему таймеру `MainComponent` (во время play), без
отдельного 60-герцового таймера и без аллокаций в `paint()` (геометрия строк кешируется в
`rebuildTrackLaneRects`, как сейчас).

### 3.3 Hit-зоны и курсоры

| Зона | Hit-зона (экранные px, независимо от зума) | Курсор |
|---|---|---|
| Точка | круг радиуса **9 px** от центра точки (ближайшая; при равенстве — меньший индекс) | `PointingHandCursor`; при перетаскивании — `DraggingHandCursor` |
| Ручка Безье | радиус **8 px** от позиции `getBezierHandle`, только у выбранной точки | `PointingHandCursor` / `DraggingHandCursor` |
| Пустая полоса кривой | всё остальное в `curveBand` | `CrosshairCursor` |
| Gutter / заголовок / вне лейна | контролы заголовка — свои прямые; gutter — inert | `NormalCursor` |
| Вне `trackLaneArea` | — | обычные курсоры аранжировки |

Приоритет hit-теста: точка → ручка Безье → пустая полоса. Во время активного перетаскивания
hit-тест не меняется до `mouseUp`/`Esc`.

### 3.4 Действия

| Действие | Условие / жест | Результат | Undo (одна транзакция) | Статус |
|---|---|---|---|---|
| Выбрать точку | клик по точке (без движения > 3 px) | точка выбрана; `selectedTrackIndex = laneTrack`, `selectedClipIndex = -1` | нет | — |
| Снять выбор | клик по пустой полосе | выбранной точки нет | нет | — |
| Добавить точку | **двойной клик** по пустой полосе | время = x→time (snap), значение = y→value (clamp), `curve = 0`; новая точка выбирается; если в пределах `minGap` по времени уже есть точка — только выбрать её (без добавления) | `Add automation point` | `Auto_PointAdded` |
| Добавить точку (меню) | правый клик по пустой полосе → `Add point here` | то же, время = позиция курсора (snap) | `Add automation point` | `Auto_PointAdded` |
| Двигать точку | drag по точке | время (snap, clamp к соседям/сессии) + значение (clamp оси; `Shift` — точность ×0.25); readout в статусе; автоскролла нет | `Move automation point` (весь drag) | `Auto_PointReadout` во время drag |
| Отменить drag | `Esc` во время drag | точка возвращается; транзакция не закрывается с изменениями (отмена, как drag маркера); redo-стек не трогается | нет нового шага | — |
| Удалить точку | `Delete`/`Backspace` при выбранной точке, или меню `Delete point` | точка удалена; выбор снят; если точек не осталось — кривая пуста (пустой лейн-хинт) | `Delete automation point` | `Auto_PointDeleted` |
| Форма сегмента | drag ручки Безье | `curve` ∈ `[-1, +1]` (50 px по вертикали = 1.0, clamp), сегмент справа от выбранной точки; кривая перерисовывается live | `Curve shape` (весь drag) | — |
| Линейный сегмент | двойной клик по ручке, или меню `Linear` | `curve = 0` (если уже 0 — no-op, без транзакции) | `Curve shape` | — |
| Удалить кривую | правый клик по полосе/точке → `Delete curve` (enabled при ≥1 точке) | все точки удалены, выбор снят | `Clear automation curve` | `Auto_CurveCleared` |
| Контекстное меню | правый клик по точке: `Delete point` / `Linear` / `Delete curve`; по пустому: `Add point here` / `Delete curve` | пункты disabled по состоянию | — | — |
| Во время записи на этом параметре | `isAutomationRecording(target, param)` | все действия над точками игнорируются; клик → статус `Auto_RecordingLock` (не чаще 1 раза в 2 с) | — | `Auto_RecordingLock` |
| Render lock / orphan | `anyExportBusy()` или `hasOrphan` | контролы и полоса disabled; курсор `NormalCursor` | — | — |

Каждое действие вызывает **ровно один** метод Session API (§1.2); drag-жесты используют пару
`begin/update.../end` одного вызова-жеста (одна транзакция и один save на `end`), как уже
сделано для `beginTrackVolumeAutomationGesture`.

### 3.5 Ограничения

- Время точки: `[0, sessionLength]` (`edit->getLength().inSeconds()`, как у таймлайна/клипов);
  clamp при добавлении и перемещении.
- Соседние точки: перемещаемая точка не проходит сквозь соседей — `prev.time + minGap ≤ t ≤
  next.time - minGap`, где `minGap = max(0.001 s, время 2 px при текущем зуме)`; порядок точек
  drag'ом не меняется (reorder — вне scope). Если сдвиг по времени невозможен — меняется только
  значение.
- Значение: volume — `[-inf, +6 dB]` (закон фейдера, низ = mute detent); pan — `[-1, +1]`;
  `curve` — `[-1, +1]`.
- Snap: `ui.automationSnap` ∈ {off, 0.1, 0.25, 1 s}; сетка — кратные шагу от `0`; применяется к
  **времени** (добавление и движение): `round(t/step)*step`; `Alt` на время удерживания
  выключает snap (настройка не меняется); значение не снапится. При `off` — без привязки.
- Клик/двойной клик за пределами `curveBand` — не добавляет точек (заголовок/линейка — свои
  жесты).

### 3.6 Zoom / pan (`TimelineViewState`)

- Точки хранятся в секундах; x считается `Timeline::xForTime(time, window, trackTimelineArea)`
  от `currentTimelineWindow()` — тот же `Window`, что у клипов и линейки. При любом зуме/пане
  (min span 1 s, max 6 h) кривая, точки и сетка пересчитываются от окна; клиппинг — по
  `curveBand` (`Graphics::reduceClipRegion`).
- Hit-зона 9 px — в **экранных** пикселях (не зависит от зума). `minGap` в секундах зависит от
  зума (2 px): на глубоком зуме точки можно ставить ближе, на широком — они сливаются (точки в
  пределах 2 px по времени считаются одной при добавлении/hit-тесте).
- Жесты колеса над лейном — как над дорожками (`timeline_view::wheelIntent`): `Cmd/Ctrl+wheel` —
  зум к курсору (`zoomAt`), `Shift+wheel` и горизонтальный свайп — пан времени (`panByWheel`,
  снимает follow), вертикальное колесо над дорожками — вертикальный скролл лейнов. **Во время
  активного drag точки/ручки** колесо над лейном игнорируется (окно не прыгает под курсором).
- Автоскролла при drag к краю нет (как у drag маркера/флажка); точка упирается в край окна
  (время clamp'ится к крайнему видимому x, затем к `[0, sessionLength]`).

### 3.7 Live-запись и воспроизведение

- В проезде (см. §4) лейн показывает: область пасса (`brand::record @18%`), записанные точки
  `brand::record`, кривую live (обновляется по флашу 10 Гц), заголовок `WR`.
- В Read/Play непустая кривая просто читается движком; на лейне — маркер текущего значения
  (кольцо на кривой в x плейхеда), фейдер/пан микшера следуют кривой (существующий
  `updateToFollowCurve`).
- После `punchOut` статус `Auto_PassRecorded` (не sticky), лейн возвращается к обычному виду.

---

## 4. Write-on-move (микшер)

### 4.1 Применимость

Цели: **трек** (volume, pan), **мастер** (volume, pan), **linked-pair** (volume, pan — одна
кривая пары). Режим — `session.getAutomationMode(target)` (§2.2). Запись движением возможна
**только при `session.isPlaying()`** и режиме ≠ `Read`; при остановленном транспорте изменение
фейдера/пана — статическое (как сейчас) в любом режиме.

### 4.2 Поведение по режимам

| Режим | При `isPlaying()` нажатие/движение | Отпускание | Остановка транспорта | При остановленном (drag/wheel) |
|---|---|---|---|---|
| **Read** | не пишет. Если у параметра есть кривая — **offset-жест** кривой по дельте указателя (§4.4), одна транзакция + один save на отпускание; без кривой — статический setter (как сейчас) | конец offset-жеста | — | статический setter |
| **Touch** | `beginAutomationWriteGesture` → движок пишет с нажатия; точки появляются пачками 10 Гц; бейдж `WR` | `endAutomationWriteGesture` → движок punch-out (запись остановлена), пасс закрыт | `punchOut` движка (если транспорт остановлен во время удержания) — пасс закрыт | статический setter; на первом движении в writing-режиме при остановленном — статус `Auto_NotPlayingHint` (одноразово на жест) |
| **Latch** | `beginAutomationWriteGesture` → пишет с первого движения | **продолжает писать** последнее значение до Stop; бейдж `WR` остаётся | `punchOut` движка → пасс закрыт, `WR` гаснет | статический setter + `Auto_NotPlayingHint` |
| **Write** | play-start: движок прокалывает параметры **с существующей кривой** (пишет сразу, без жеста); без кривой — запись начинается с первого движения; бейдж `WR` | `endAutomationWriteGesture` → punch-out; движок **переводит `Track::automationMode` → `Latch`** (селектор в лейне и тултип бейджа обновляются; запись больше не стартует сама — чтобы снова писать со старта, выбрать `Write`) | `punchOut` движка → пасс закрыт | статический setter + `Auto_NotPlayingHint` |

Уточнения:
- `write → latch` на gesture end — **поведение движка** (`AutomationRecordManager::
  parameterChangeGestureEnd`, `t->automationMode = latch`); в UI это отражается обновлением
  селектора режима и тултипа бейджа; отдельного диалога/подсказки нет.
- Для мастера и пары действуют те же правила; запись master volume/pan идёт в master-параметры,
  пары — в одну кривую пары.
- `Write`-punch-in включает все параметры трека с кривой (громкость и панораму — они делят
  `Track::automationMode`): если кривая есть только у громкости, панорама в Write-режиме без
  движения не пишется (у неё нет точек — движок её не прокалывает, §1.1).
- Если `beginAutomationWriteGesture`/`end...` вернули ошибку — статус `Auto_WriteFailed`
  (`brand::errorText`), незавершённая транзакция закрывается, исключений в UI нет.

### 4.3 Пасс = одна транзакция

- Пасс открывает одну транзакцию `Automation pass` (в `Write` с кривой — на play-start
  punch-in; в `Touch`/`Latch`/`Write`-без-кривой — на gesture begin). Все движковые флаши
  (10 Гц) и финальный `punchOut` (включая `simplifyAfterRecording`) попадают в неё.
- `Cmd/Ctrl+Z` после пасса снимает **весь проезд** (точки в пройденном диапазоне возвращаются к
  прежнему состоянию кривой); `Cmd/Ctrl+Shift+Z` — возвращает. Второй `Cmd+Z` отменяет
  предыдущую операцию (например, `Automation mode`).
- Изменения других параметров/целей — отдельные транзакции (undo касается только затронутого
  параметра, FR-AUT-5).
- Индикация занятости: бейдж `WR` на стрипе и `WR` в заголовке лейна (если лейн открыт на этой
  цели); фейдер/пан-полоса во время пасса получают 1 px рамку `brand::record @60%`; режимный
  селектор и переключатель параметра в лейне на время пасса disabled.

### 4.4 `Read` + есть кривая при play: прежний trim-путь

- **Трек, volume** — существующее поведение без изменений: `beginTrackVolumeAutomationGesture`
  на mouse-down, `offsetTrackVolumeAutomation(deltaDb)` на движение (инкрементально от значения
  на старте жеста), `endTrackVolumeAutomationGesture` на mouse-up — одна транзакция, один save,
  `updateToFollowCurve` следует кривой (`MixerPanel::faderDragTrimsCurve`, `USAGE_RU` §12).
- **Pan трека, master volume/pan, pair volume/pan** — то же правило обобщённо (§1.2,
  `beginAutomationOffsetGesture/offsetAutomationCurve/endAutomationOffsetGesture`): drag сдвигает
  **всю** кривую на дельту указателя (volume — дБ-дельта в пространстве позиции фейдера, clamp
  `[-inf, +6]`; pan — линейная дельта, clamp `-1..+1`), одна транзакция `Offset automation
  curve`, один save на отпускание. Кривой нет (0 точек) — обычный статический setter.
- То же для колеса: burst-жест (debounce 400 мс, существующий `PendingWheel::curveGesture`) —
  один save на серию.

### 4.5 Колесо в writing-режимах

- Колесо над фейдером при play и режиме ≠ Read: существующий debounce 400 мс открывает
  `beginAutomationWriteGesture`, шаги колеса идут как `setAutomationWriteValue` (0.1 дБ/шаг по
  FR-MX-9), по истечении 400 мс — `endAutomationWriteGesture` (Touch — punch-out; Write —
  punch-out + → Latch; Latch — продолжает писать до Stop). Пауза на `pan` — колеса у пана нет
  (как сейчас), запись пана — drag.

### 4.6 Mute / solo и master-volume кривая

- `setMasterMute`/`solo` — отдельные флаги, автоматизация их **не** трогает и не переопределяет:
  при mute мастера выход тихий независимо от master-volume кривой; снятие mute возвращает
  звучание по кривой. То же для mute/solo трека и кривой трека. Mute/solo не создают точек и не
  пишутся в кривую.
- Монитор-лимитер и любые monitoring-path контролы не автоматизируются (FR-AUT-8).

---

## 5. Строки EN/RU

> **Статус ключей:** в коде уже все **39 ключей** `Auto_*` (`grep Auto_` = 39): 4 из P2-1b
> (доставлено `1fdc21e`) — `Auto_BadgeWrite`, `Auto_NotPlayingHint`, `Auto_WriteFailed`,
> `Auto_PassRecorded`; 35 новых — в P2-1d (доставлено `f52f156`) —
> см. §5.1. EN — дословно из таблиц §5.1, RU — в `UiTranslationsRu.cpp` (RU-бюджеты unit); ошибки
> движка `src/studio` остаются EN.

### 5.1 Новые ключи (`Auto_*`, каталог `TextKey`/`RRS_UI_TEXT_KEYS`)

> EN — ASCII (только `-`, `'`, `...`; никаких типографских символов). RU — в
> `UiTranslationsRu.cpp`. Токены `TRK`, `Vol`, `Pan`, `Read/Touch/Latch/Write` в подписях-чипах
> переводятся ключами ниже; единицы `dB`, `L`/`C`/`R` в readout — технические токены
> (allowlist `check_ui_ascii.py --i18n`). Плейсхолдеры: `{n}`, `{mode}`, `{time}`, `{value}`.

| # | Ключ | EN | RU | Где / бюджет |
|---|---|---|---|---|
| 1 | `Auto_Badge` | `AUTO` | `АВТО` | чип стрипа (`uiSemiBold(8)`, ширина 24–34 px) и подпись лейна (`uiSemiBold(10)`) |
| 2 | `Auto_BadgeWrite` | `WR` | `ЗАП` | там же, состояние записи (`record`) |
| 3 | `Auto_ParamVolume` | `Vol` | `Громк.` | чип параметра, трек |
| 4 | `Auto_ParamPan` | `Pan` | `Панорама` | чип параметра, трек |
| 5 | `Auto_ParamMasterVolume` | `Master Vol` | `Мастер громк.` | чип параметра, мастер |
| 6 | `Auto_ParamMasterPan` | `Master Pan` | `Мастер панорама` | чип параметра, мастер |
| 7 | `Auto_ParamPairVolume` | `Pair Vol` | `Пара громк.` | чип параметра, пара |
| 8 | `Auto_ParamPairPan` | `Pair Pan` | `Пара панорама` | чип параметра, пара |
| 9 | `Auto_CaptionPair` | `Pair` | `Пара` | подпись лейна пары (`AUTO Pair`) |
| 10 | `Auto_ModeRead` | `Read` | `Чтение` | пункт селектора режима |
| 11 | `Auto_ModeTouch` | `Touch` | `Касание` | пункт селектора режима |
| 12 | `Auto_ModeLatch` | `Latch` | `Фиксация` | пункт селектора режима |
| 13 | `Auto_ModeWrite` | `Write` | `Запись` | пункт селектора режима |
| 14 | `Auto_SnapOff` | `Off` | `Выкл` | пункт селектора snap |
| 15 | `Auto_Snap01` | `0.1 s` | `0.1 с` | пункт селектора snap |
| 16 | `Auto_Snap025` | `0.25 s` | `0.25 с` | пункт селектора snap |
| 17 | `Auto_Snap1` | `1 s` | `1 с` | пункт селектора snap |
| 18 | `Auto_BadgeTip` | `Automation: {mode}. Click to show the lane.` | `Автоматизация: {mode}. Клик - показать лейн.` | тултип бейджа стрипа; `{mode}` — строка режима (10–13) |
| 19 | `Auto_LaneCloseTip` | `Hide the automation lane` | `Скрыть лейн автоматизации` | тултип `×` |
| 20 | `Auto_ModeTip` | `Automation mode (volume and pan share one mode)` | `Режим автоматизации: общий для громкости и панорамы` | тултип селектора режима |
| 21 | `Auto_SnapTip` | `Snap point times to the grid. Hold Alt to disable while dragging.` | `Привязка точек к сетке времени. Alt - временно выключить.` | тултип селектора snap |
| 22 | `Auto_LaneHint` | `Double-click to add a point. Drag moves it. Delete removes. Alt disables snap. Shift = fine value.` | `Двойной клик - добавить точку. Перетаскивание - сдвинуть. Delete - удалить. Alt - без привязки. Shift - точное значение.` | тултип полосы кривой (бюджет 2×360 px) |
| 23 | `Auto_ShapeHandleTip` | `Drag to bend the segment. Double-click - linear.` | `Потяните, чтобы изогнуть сегмент. Двойной клик - линейно.` | тултип ручки Безье |
| 24 | `Auto_AddPointHere` | `Add point here` | `Добавить точку здесь` | контекстное меню (пустая полоса) |
| 25 | `Auto_DeletePoint` | `Delete point` | `Удалить точку` | контекстное меню (точка) |
| 26 | `Auto_LinearShape` | `Linear` | `Линейно` | контекстное меню (точка) |
| 27 | `Auto_ClearCurve` | `Delete curve` | `Удалить кривую` | контекстное меню |
| 28 | `Auto_PointAdded` | `Automation point added.` | `Точка автоматизации добавлена.` | статус |
| 29 | `Auto_PointDeleted` | `Automation point deleted.` | `Точка автоматизации удалена.` | статус |
| 30 | `Auto_CurveCleared` | `Automation curve deleted.` | `Кривая автоматизации удалена.` | статус |
| 31 | `Auto_ModeStatus` | `Automation mode: {mode}` | `Режим автоматизации: {mode}` | статус |
| 32 | `Auto_PassRecorded` | `Automation pass recorded.` | `Проезд автоматизации записан.` | статус (после punch-out) |
| 33 | `Auto_PointReadout` | `{time}  {value}` | `{time}  {value}` | статус во время drag точки |
| 34 | `Auto_NotPlayingHint` | `Stopped: automation is not recorded.` | `Стоп: автоматизация не пишется.` | статус, один раз на жест в writing-режиме при остановленном |
| 35 | `Auto_WriteFailed` | `Could not record automation.` | `Не удалось записать автоматизацию.` | статус-ошибка (`errorText`) |
| 36 | `Auto_OrphanIgnored` | `Ignored automation curves for missing parameters: {n}.` | `Пропущено кривых для отсутствующих параметров: {n}.` | статус при открытии (один раз) |
| 37 | `Auto_OrphanLane` | `Curve ignored: parameter is missing.` | `Кривая пропущена: параметр отсутствует.` | полоса кривой (orphan) |
| 38 | `Auto_EmptyLane` | `No points. Double-click to add one.` | `Точек нет. Двойной клик - добавить.` | пустая полоса кривой |
| 39 | `Auto_RecordingLock` | `Recording automation - wait for punch-out.` | `Идёт запись автоматизации - дождитесь остановки.` | статус при клике по точкам во время записи |

### 5.2 Переиспользуются (не дублировать)

| Ключ | EN | Где в P2 |
|---|---|---|
| `Fx_BusyText` | `Offline render in progress - editing locked` | scrim лейна при render lock |
| `Mixer_Master` | `Master` / `Мастер` | подпись `AUTO Master` |
| `Main_UndoDone` / `Main_RedoDone` | — | статусы undo/redo (как сейчас) |

### 5.3 Бюджеты вёрстки (unit-тест «RU strings stay within fixed-slot budgets» — дополнить)

- Чипы-бейджи `AUTO`/`WR` на стрипе/лейне: ширина слота 24–34 px при `uiSemiBold(8)` — RU
  `АВТО`/`ЗАП` проверить `textWidth(font, tr(key)) + 8 <= 34` (и для `uiSemiBold(10)` подпись
  лейна ≤ 112 px вместе с `TRK n`/`Мастер`/`Пара`).
- Чипы параметров лейна (`uiMedium(11)`, высота 18): ширина = текст + 16; бюджеты:
  трек ≤ 84 px, пара ≤ 88 px, мастер ≤ 116 px (EN `Master Vol` и RU `Мастер панорама` — худшие).
- Комбобоксы режима/snap: слот 84 px, содержимое ≤ 84 − 20 (шеврон) = 64 px; RU `Фиксация` —
  проверить.
- Тултипы (`uiRegular(12)`): ≤ 360 px (проверить `Auto_BadgeTip`, `Auto_ModeTip`, `Auto_SnapTip`,
  `Auto_OrphanIgnored`, `Auto_EmptyLane`, `Auto_RecordingLock`, `Auto_NotPlayingHint`);
  `Auto_LaneHint` — ≤ 720 px (две строки, как guidance).
- Строка статуса — 22 px по высоте (`uiRegular(12)`), как сейчас.
- Гарды: `python3 tools/check_ui_ascii.py src --i18n` → `ui-ascii: OK` / `ui-i18n: OK`.

---

## 6. Критерии приёмки (UX)

| # | Критерий | FR |
|---|---|---|
| 1 | Лейн открывается бейджем `AUTO` на стрипе трека/мастера и закрывается `×`; живёт **только под выбранным треком**, переезжает при смене выделения; master-лейн — последней строкой стека; оба открываются одновременно | FR-AUT-6 |
| 2 | Открытие/закрытие лейна не меняет высоту трек-лейнов (пресеты compact 56 / normal 72 / large 96), геометрию клипов, `laneIndexAtY`-хит-тесты; при нехватке места появляется/удлиняется вертикальный скролл; `autolane` без флагов побитово равен `computeLaneRects` (unit-тест) | FR-AUT-6 |
| 3 | Заголовок лейна: параметр (`Vol`/`Pan`; `Master Vol`/`Master Pan`; `Pair Vol`/`Pair Pan`), селектор режима `Read/Touch/Latch/Write`, селектор snap `Off/0.1 s/0.25 s/1 s`, `×`; режим — **один на трек** (Vol и Pan делят `Track::automationMode`), у мастера свой; смена режима не удаляет точки, пишется в Edit, undo — одна транзакция | FR-AUT-3 |
| 4 | Точки: двойной клик/меню — добавить; drag — время (snap, Alt — без) + значение (clamp; Shift — точно); Delete/меню — удалить; меню — удалить кривую; ручка Безье — изогнуть сегмент (double-click — линейно); каждое действие = один вызов Session API = одна undo-транзакция; drag отменяется `Esc` без шага undo | FR-AUT-5, FR-AUT-6 |
| 5 | Кривая и точки корректны на любом зуме/пане (`TimelineViewState`, 1 s…6 h), x совпадает с клипами/плейхедом; hit-зоны ≥ 8 px в экранных пикселях; время clamp `[0, sessionLength]`, точки не проходят сквозь соседей; `minGap` ≥ 1 ms и ≥ 2 px | FR-AUT-6 |
| 6 | Snap по времени `0.1/0.25/1 s`, default `off`, хранится в `ui.automationSnap` (настройки приложения), Alt временно выключает; snap не влияет на значение | FR-AUT-6 |
| 7 | Write-on-move: при `isPlaying()` и режиме ≠ Read drag/колесо фейдера/пана (трек, мастер, пара) пишет точки через движок; `Touch` — punch-out на отпускании; `Latch` — до Stop; `Write` — с play-start (с кривой) / первого движения, на отпускании движок → `Latch`; бейдж `WR` + заголовок `WR` + live-область пасса; при остановленном транспорте — статическое значение + `Auto_NotPlayingHint`; `Read` не пишет (volume — прежний trim-путь, §4.4) | FR-AUT-3, FR-AUT-4 |
| 8 | Пасс = **одна** undo-транзакция (undo убирает весь проезд, не по точке); ошибки — `Auto_WriteFailed`, транзакция не остаётся открытой | FR-AUT-4, FR-AUT-5 |
| 9 | Треки/мастер/пара: volume и pan обеих целей; linked-pair — **одна** кривая (`Pair Vol`/`Pair Pan`) под лидером пары, применяется один раз к обоим участникам (нет двух кривых, которые могут разойтись) | FR-AUT-1, FR-MX-4 |
| 10 | Конвертер значений один: volume dB ↔ позиция фейдера движка (тесты `-inf`, `-40`, `0`, `+6`), pan `-1/0/+1`; точки > `+6 dB` из рецепта рисуются clamp'нутыми, readout — фактический | FR-AUT-2 |
| 11 | Кривые только в `.tracktionedit` (save/reopen/перенос папки), в `studio/notes.json` второй копии нет; проект с осиротевшей кривой открывается, кривая игнорируется, статус `Auto_OrphanIgnored`, звук от статического значения; открытый лейн такой цели показывает `Auto_OrphanLane` | FR-AUT-7 |
| 12 | Mute/solo мастера и треков не зависят от кривых: mute мастера глушит выход и при идущей master-volume кривой; снятие mute возвращает кривую | FR-AUT-1 (контракт FR-MX-3) |
| 13 | Render lock (`EditActionLock::lockedPanels` содержит `"automation"`): лейн и его контролы disabled, scrim `Fx_BusyText`; anyExportBusy блокирует и точки, и запись | FR-AUT-5 (lock) |
| 14 | i18n: ключи §5.1 в EN (ASCII) и RU; RU укладывается в бюджеты §5.3; `check_ui_ascii --i18n` OK | P0.5 |
| 15 | Вне scope FR-AUT-8: нет автоматизации параметров плагинов, нет отдельного trim-режима, нет MIDI-learn, нет темпо-кривых, нет автоматизации лимитера | FR-AUT-8 |
| 16 | Рендер с автоматизацией (offline) отличается от статического ≥ **1 дБ RMS** (окно с кривой `-12 dB` против `0 dB`); рендер учитывает кривую, master mute не запекается в кривую | FR-AUT-7 / план §3 |
| 17 | Ручной чек-лист [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md) пройден; GUI-визуал — ручной (GUI-компоненты в тест-бинари не входят), чистая логика (`autolane`, конвертер, форматеры) — unit | Политика студии |

---

## 7. Открытые вопросы и принятые дефолты

| # | Вопрос | Дефолт (если не решено иначе) |
|---|---|---|
| 1 | Где хранится кривая linked-pair: на параметре submix-папки пары (одна кривая, применяется один раз) или на лидере с зеркалированием значения | **Параметр submix-папки пары** (`applyConcertPairFolders` создаёт её на импорте; один `AutomatableParameter`, одна `AutomationCurve`). Fallback, если у папки нет пригодного параметра: Session зеркалит вычисленное значение на оба участника — **кривая всё равно одна** |
| 2 | `Read` + play + есть кривая для pan / мастера / пары: trim-сдвиг или запрет drag | **Обобщить trim-сдвиг** (как volume трека, §4.4): одна транзакция, один save; поведение фейдера одинаково на всех целях |
| 3 | Высота лейна: фиксированная 64 или по пресету дорожек | **Фиксированная 64 px** (§2.1) |
| 4 | Привязка сетки snap: кратные от `0` или от плейхеда | **Кратные от `0`** (детерминированно, не зависит от позиции) |
| 5 | Поля `MixRecipe` для новых кривых (`panAutomation[]`, `masterAutomation[], pairAutomation[]` с `pairId` или обобщённый `automation[]` с `target`/`param`) | **Решено (2026-12-21): рецепт v4, P2-1c** — `panAutomation[]`, `masterAutomation`, `pairAutomation[]`, pair по `pairId`; v1/v2 не ломаются; UX читает только Edit |
| 6 | Запись автоматизации во время записи концерта/дубля (R2, `isRecording()`) | **Не пишем**: write-on-move только при `isPlaying()`; в концертной записи автоматизация — после неё |
| 7 | Мультивыделение/копирование точек, drag-переупорядочивание | Вне P2 (v1 — одна выбранная точка, порядок не меняется) |
| 8 | Лейн для return/шин-треков | Вне P2; бейджа/лейна на return-стрипе нет |
| 9 | Undo пасса в `Write` откатывает и авто-переключение `write → latch` (движок кладёт смену режима в текущую транзакцию) | **Принять** как поведение движка; задокументировать в `USAGE`, в `MANUAL_TEST_P2` — ожидаемое |
| 10 | Закрытие лейна при режиме ≠ `Read`: оставить armed или сбросить в `Read` | **Оставить armed** (FR-AUT-3: режим — состояние сессии, сохраняется с Edit); бейдж стрипа акцентный, тултип показывает режим |
| 11 | Точки кривой на запись во время `Write` с пустой кривой: движок не делает punch-in на play-start | **Принять**: запись с первого движения (как Touch), затем → Latch; подсказка в `USAGE` |
| 12 | Snap к границам клипов/маркеров (edge-snap как у клипов) | Вне P2; только сетка времени (§3.5) |

---

## 8. Пакеты P2-1 и статусы

| Пакет | Содержание | Статус |
|---|---|---|
| **P2-1a** — ядро: модель и Session API | track volume/pan, master volume/pan, одна кривая linked-pair (generic API, legacy-обёртки); конвертер `AutomationMap.h` + unit-тесты; master mute wins (limiter zeroing; FR-LIM-5 note); static setter guards + `MixRecipeApply` pre-pass; orphan-скан и предупреждение при open; undo/redo fix | **доставлено merge `f95bbd2`** (`feat/p2-1a-automation-core`: `8e5cad0` + фикс `b8fd611`; дельта-ревью `approve with comments` на `b8fd611`, блокеров/мажоров нет; гейт 2 на `b8fd611` Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`; unit 230 / 84 016). Режимы и write-on-move в 1a **не входят** (1b); точечный CRUD API («add/move/delete point») — 1b/1d; `MixRecipe` v4 — 1c. В установленную сборку `5bec73a` пока не входит (install нового билда — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance). Детали — `EPIC9_GAPS.md` §5.4z |
| **P2-1c** — рецепт v4 | `panAutomation[]` `{trackIndex, points[{time,pan,curve}]}`, `masterAutomation {volume,pan}` (пустой `{}` отвергается; отсутствующий подобъект — не трогать), `pairAutomation[]` `{pairId, optional?, volume?, pan?}`; v4-поля в `<4` отвергаются; минимальный writer (v1–v3 байт-в-байт); дубли `automation[]`/`panAutomation[]`/`pairAutomation[]` запрещены (`automation[]` — ужесточение и для v1–v3); capture — пара один раз в `pairAutomation[]` (`optional:true`); apply — `panAutomation` участника пары и member `automation[]` + pair `volume` — ошибка; unknown `pairId`: optional → warning/skip; cheap P2-1a fixes; unit 231 / 84 201, `mix recipe v4:*` 2/2 (196), `automation:*` 12/12 (472) | **доставлено merge `08f37c4`** (`feat/p2-1c-recipe-v4`: `85f0e63` от `f7e73a7`; ревью `approve with comments`; гейт 2 на `85f0e63` Release 12/12 `363.30 s` + ASan 12/12 `415.24 s`); входит в установленную сборку `f52f156` (`51fd6e04…`/dmg `3335bcd6…`, devops 2026-12-21, installed — awaiting owner acceptance) (install нового — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance) |
| **P2-1b** — режимы + write-on-move | режимы `read/touch/latch/write` на цель (`Track::automationMode`; volume и pan трека делят один; у мастера свой; persist в Edit); запись громкости/панорамы трека, мастера (пары — 1d/FR-MX-4) из микшера (drag + колесо); пасс = одна undo `Automation pass`; punch-out touch/latch/write (`write → latch`: трек — движок, мастер — только если реально писал); read+play+кривая — trim (volume трека) / обобщённый offset-жест (pan трека, master volume/pan, от точки нажатия); `isRecording()` guard; pair refusal; WR-бейдж `Auto_BadgeWrite`; ключи `Auto_NotPlayingHint`, `Auto_WriteFailed`, `Auto_PassRecorded`; offline render resume; `persist=false`; одна undo `Automation mode`. **Live-область пасса и селектор режима в лейне — 1d** | **доставлено merge `1fdc21e`** (`feat/p2-1b-modes-write`: `110f773` + фикс `5e77759` от `03f9712`; дельта-ревью `approve with comments` на `5e77759`; гейт 2 на `5e77759` Release 12/12 `371.60 s` + ASan 12/12 `421.95 s`); unit 233 / 84 450, `automation:*` 20/20 (737); входит в установленную сборку `f52f156` (`51fd6e04…`/dmg `3335bcd6…`, devops 2026-12-21, installed — awaiting owner acceptance) |
| **P2-1d** — лейн и точки (UI) | `AutomationLaneLayout.h`/`AutomationSnap.h`/`AutomationLaneModel.h`, Session point API (`AutomationCurveTarget`, add/move/setCurve/delete/clear/get, `getIgnoredOrphanAutomationCount()`, `getAutomationPassStartSeconds()`), лейн в `MainComponent` (64 px + master-лейн, точки/Bézier/Linear/Clear, Vol/Pan/режимы, snap/Alt, live-пасс `WR`, orphan hint, `EditActionLock` `"automation"` 6→7, busy scrim, `isRecording()` guard, pair-лейн через pair API без режима/live), `MixerPanel` `AUTO`/`WR`-бейджи, все 39 ключей `Auto_*`, RU-бюджеты unit; unit 241 / 183 835, `automation:*` 24/24 (1006), регресс 75/75 (2702); fix `553e40c` — M1/M2 (engine-parity 75 assertions, `layoutTrackFxRow`), minors | **доставлено merge `f52f156`** (`feat/p2-1d-lane-ui`: `ef80e71` + фикс `553e40c` от `689e42c`; дельта-ревью `approve with comments` на `553e40c`; гейт 2 на `553e40c` Release 12/12 `370.91 s` + ASan 12/12 `427.92 s`); **P2-1 (1a–1d) в `main`**; dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance; входит в установленную сборку `f52f156` (`51fd6e04…`/dmg `3335bcd6…`, devops 2026-12-21, installed — awaiting owner acceptance) |
| **P2-2a** — plugin parameter automation core | `PluginParameterMap.h` (normalized↔native через `NormalisableRange`, `validatePoints`, max 10 000 points); `PluginParameterTarget`/`PluginParameterInfo`; listing builtin/external эффектов на треках (вкл. return/bus) и мастере (protected `VolumeAndPan`/`LevelMeter`/`rrsMonitorLimiter`/`rrsLoudnessMeter`, инструменты/clip-плагины исключены); `get/set/clearPluginParameterAutomation` (normalized 0..1; undo `Plugin parameter automation`/`Clear plugin parameter automation`; `persist=false`; `bypass=false`); plugin-kind point CRUD; static guards; orphan; render ≥ 1 дБ RMS (~8.5/8.5/9.54 dB); scope v1 — эффекты, clip-плагины/инструменты вне; unit 243 / 183 904, `automation:*` 29/29 (1450), регресс 100/100 (4846) | **доставлено merge `a666dee`** (`feat/p2-2a-plugin-automation-core`: `0ee88b9` + test fixes `dcb3063`/`2b07f75`; ревью `approve with comments` на `0ee88b9`; гейт 2 на `2b07f75` Release 12/12 `375.97 s` + ASan 12/12 `434.23 s`); в установленную `f52f156` не входит; **2b** write-on-move → **2c** рецепт v5 → **2d** UI lane picker/FX ParamRow → **2e** pending |
| **P2-1e** — верификация и приёмка | integration: рендер с автоматизацией ≥ 1 дБ RMS, reopen/relocation, orphan curve, undo пасса, master mute при master-volume кривой (часть уже в 1a-тестах); синхронизация доков (`USAGE_RU`/`USAGE`, `STUDIO_SPEC` §3.12 статусы, `EPIC9_GAPS` §5.5); прохождение [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md); ревью `code-reviewer` | после 1b/1d |
