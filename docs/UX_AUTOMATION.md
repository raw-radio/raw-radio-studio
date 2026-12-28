# P2 — автоматизация громкости и панорамы (стадия R5): лейн, режимы, write-on-move. UX-спека

> **Статус:** **P2-2d plugin parameter UI доставлено в `main` (merge `4735bd4`,
> 2026-12-22; ветка `feat/p2-2d-plugin-ui` от `main` `e5ec6f4` (эта UX-спека): `added2b`
> (`backend follow-ups and lane target model`) + `a727faf` (`FX parameter lane picker, FX
> ParamRow AUTO/WR badges and mixer plugin badges`) + `e9cd17a` (`P2-2d review — refuse FX-row
> gesture fallback, mixer AUTO 54 px threshold, minors`) + `e9184eb` (`test(studio): isolate
> P2-2d FX-row refusal test from external plugin state-flush undo stray`) → merge `4735bd4`
> (`merge: P2-2d plugin parameter UI — lane FX picker, FX ParamRow, AUTO/WR badges (FR-AUT-6/8)`;
> `--no-ff --signoff`). Ревью: 1-й раунд **`changes requested`** на `a727faf` (блокер B1 —
> отказ `beginPluginAutomationWrite` в FX-строке проваливался в статический путь/ломал
> `Automation pass`; мажор M1 — порог `AUTO` 62 px vs канон 54; миноры) → фикс `e9cd17a` →
> дельта-ревью **`approve with comments`** (B1/M1 закрыты; миноры в follow-up) → на гейте ASan
> выявлен over-constrained тест B1 (`getUndoDescription` после `save()` с external-кривой:
> `ExternalPlugin::flushPluginStateToValueTree` добавляет пустое undo-действие — pre-existing) →
> фикс теста `e9184eb` (разделение builtin/external сессий) → гейт 2 на `e9184eb` (105):
> Release 12/12 `387.21 s` + ASan 12/12 `448.98 s` (ASan-сборка полная 1309 s; Release build
> 146 s). Числа (Release): unit **245 / 185 437**; `automation:*` 37/37 (2 032); `fx panel*`
> 2/2 (174); `automation fx picker:*` 1/1 (41); `mix recipe v5:*` 5/5 (368); `plugin transfer*`
> 13/13 (462); `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831); Mac fast-set 3/3;
> `python3 tools/check_ui_ascii.py src --i18n` OK; `add_test=12`. Что вошло (19 файлов): новые
> `src/studio/PluginAutomationTarget.h`, `src/ui/AutomationFxPicker.h`; изменены
> `src/studio/Session.{h,cpp}`, `src/ui/{AutomationLaneLayout,AutomationLaneModel,MixerLayout,FxWindowModel}.h`,
> `src/ui/MainComponent.{h,cpp}`, `src/ui/FxPanel.{h,cpp}`, `src/ui/MixerPanel.{h,cpp}`,
> `src/ui/UiText.{h,cpp}`, `src/ui/UiTranslationsRu.cpp`, `tests/test_studio.cpp`,
> `tests/test_integration.cpp`. Backend/follow-ups: no-op `set/clearPluginParameterAutomation`
> (ε time 1e-9/value,curve 1e-6) без undo/save/restart; ε `valuesClose` (Inf/NaN → false) в
> `setPluginParameterValue`/builtin/master setter; external identity в `resolvePluginForAutomation`
> trim + case-insensitive; `ExternalPluginParameterUndoAction::perform == false` → ошибка без
> save/notify; `formatPluginParameterValue`, `serializePluginParameterTarget`/
> `resolvePersistedPluginParameterTarget` (строгий percent-кодек: `%FF`/`%00`/invalid UTF-8 →
> отказ), `curveTargetForLane`, mixer-хелперы (`hasTrackPluginAutomationCurve`/
> `hasMasterPluginAutomationCurve`/`isAnyTrackPluginParameterRecording`); `!isRendering()` guard
> в `pause()/stop()/suspendAutomationWriteForRecording()` (+ таймер); double-toast throttle
> 300 мс (`shouldReportPassRecorded`); инвалидация lane-кэша после сцены
> (`sceneChangeInvalidatesLaneCache`). UI: чип `FX ▾` (трек/master; pair — нет; overflow
> `FX→Pan→Vol`), поповер 280×≤320 (группы builtin/external, дизамбигуация `(k)`, галочка,
> скролл, клавиатура, Esc/клик-вне, empty; bypassed/inactive/missing/instrument отфильтрованы);
> normalized-ось 0..1 (сетка 0/0.5/1), 2-строк. gutter, readout из `formatPluginParameterValue` с
> кэшем; жесты/undo plugin-kind (как Vol/Pan); live `WR`/30 Hz poll только при записи/пассе;
> persist `ui.automationFxTarget`/`ui.automationMasterFxTarget` (старые `ui.automationParam`/
> `ui.automationMasterParam` совместимы; нерезолв → fallback `Vol` без перезаписи ключей);
> master-plugin — кривые/точки можно, режим disabled + тултип `Auto_MasterPluginNoWrite`, `WR`
> нет; track-plugin делит `Track::automationMode`. FX-окно/ParamRow/микшер: builtin `ParamRow`
> 54 px + бейджи `AUTO`/`WR` под label, клик → лейн на этом треке/master и параметре,
> write-on-move drag через `begin/update/endPluginAutomationWrite` (иначе статика +
> `Auto_NotPlayingHint`; master — статика + тултип); external — view-toggle
> `[Editor][Automation]` в right header (редактор hide, не destroy), строки 28 px (normalized
> slider/readout, `AUTO`/`WR`, `Auto_FxParamsEmpty`), master-plugin — без `WR`/записи; микшер
> `AUTO` min **24 px**, скрыт на стрипах **< 54 px** (порог 24+2+12+2+14), armed при
> plugin-кривой/режиме трека, `WR` при plugin-записи трека (мастер — только vol/pan); **10
> новых ключей #40–#49** — всего **49** `Auto_*`, существующие 39 не тронуты. Фикс `e9cd17a`:
> B1 — `RowGestureStart { write, staticPath, refused }`, при отказе не открывается static, нет
> save/undo/смены значения, пасс A жив; M1 — `autoBadgeMinStripWidth = 54`; миноры m1 тик
> FX-цели после FX→Vol→FX, m2 `fxPluginParamLabel` два прохода, m3 фильтр bypassed, m4
> occurrence не в `pluginIndex`, m5 строгий percent-декодер, m6 Inf-guard, m7 тултипы
> слайдеров + hover, m8 external readout live в write-drag, m9 `samePluginWriteTarget`
> (typeId/vendor/name trim+ignore-case), m11 чистки; тест-хуки/новые тесты (B1 70 assertions,
> picker 41). **P2-2a–2e: 2a–2d доставлены (`a666dee`/`56ca1ba`/`8ea56b9`/`4735bd4`), 2e — этот
> docs-пакет.** **В установленную сборку `f52f156` не входит** — awaiting owner acceptance; новая
> dmg — по решению владельца (после 2d/2e). Follow-up'ы 2d — `EPIC9_GAPS.md` §5.4z8 (n1
> статус-ошибка `locked`-отказа; n3 мёртвая декларация `endRowGestureFor`; n4 ужесточить
> static-ветку `applyParameterLive`; n5 nit `fxPluginParamLabel`; m10 кэш обходов в
> `MixerPanel::paint`/`FxPanel` 5 Гц; тесты: сохранение `embeddedEditor` при Editor↔Automation,
> `WR` микшера через панель, end-to-end double-toast, UI-тест тика m1); ранее открытые
> follow-up'ы 2a/2b/2c сохраняются (§5.4z5–§5.4z7).
>
> Ранее — **P2-2b plugin parameter write-on-move доставлено в `main` (merge `8ea56b9`,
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
> новая dmg после 2d/решения; **2d UI lane picker/FX ParamRow — доставлено `4735bd4` (см. выше), 2e — этот docs-пакет.**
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
> `8ea56b9` (см. выше); 2d — доставлено `4735bd4` (см. выше); 2e — этот docs-пакет.**
> Ранее — **P2-2a plugin parameter automation core доставлено в `main` (merge `a666dee`,
> 2026-12-21; ветка `feat/p2-2a-plugin-automation-core` от `main` `becd934`: `0ee88b9` core +
> test fixes `dcb3063`/`2b07f75`; ревью `approve with comments` на `0ee88b9`; гейт 2 на
> `2b07f75` Release 12/12 `375.97 s` + ASan 12/12 `434.23 s`; ASan на `0ee88b9`/`dcb3063` — UAF
> в тесте, не прод-код; unit 243 / 183 904, `automation:*` 29/29 (1450), регресс 100/100 (4846));
> **в установленную сборку `f52f156` не входит — новая dmg после 2b–2d/решения.** Scope v1:
> эффекты на треках/bus/мастере через `PluginParameterTarget` + `PluginParameterMap.h`
> (normalized↔native, `validatePoints`, 10k), listing builtin/external, `get/set/
> clearPluginParameterAutomation` (normalized 0..1), plugin-kind point CRUD, static guards;
> **clip-плагины и инструменты вне v1**; **write-on-move plugin-параметров (2b доставлено
> `8ea56b9`), рецепт v5 (2c доставлено `56ca1ba`), UI lane picker / FX ParamRow (2d доставлено
> `4735bd4`).** **P2-1 (1a+1b+1c+1d) доставлено в `main`; установлено в сборке `f52f156` (devops,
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
>
> **UX-спека P2-2d (этот документ):** UI выбора plugin-параметра в лейне + `FX ParamRow` +
> бейджи `AUTO`/`WR` — **реализовано и доставлено в `main` (merge `4735bd4`)** (разделы §1.4,
> §2.2, §2.3, §2.6, §3, §4.7, §5, §6, §7, §8; в установленную сборку `f52f156` не входит; в
> дереве все **49** ключей `Auto_*`: 39 существующих не переименованы + 10 новых #40–#49).

---

## 0. Принципы и что НЕ входит

1. **Модель = движковая** (FR-AUT-2). Кривые — это `te::AutomationCurve` на
   `AutomatableParameter` (точки `{time, value, curve}`), движок Tracktion 3.5.0, своего
   параллельного стора нет. Студия только рисует/редактирует точки и пишет их через Session API.
2. **Два параметра, три цели** (FR-AUT-1): **volume** и **pan** для (а) **трека**, (б) **мастера**,
   (в) **linked-pair** (одна кривая на пару, применяется один раз к обоим участникам). В **P2-2**
   (FR-AUT-8 phase 2, §2.6/§4.7) лейн трека/мастера дополнительно может показывать **plugin-параметр
   эффекта** (builtin/external; normalized `0..1`) — это не третий «параметр FR-AUT-1» и не новая
   цель, а отдельный вид параметра лейна с теми же точками/undo/режимом трека.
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

- автоматизация **clip-плагинов** и **инструментов** и любых параметров кроме volume/pan и
  plugin-параметров эффектов трека/bus/мастера (**P2-2**: 2a–2e, §2.6/§4.7; clip-плагины и
  инструменты — вне v1);
- trim/relative-режим как отдельный режим (движок его не имеет; существующий в студии
  fader-trim кривой в `Read` сохраняется — §4.4, ничего нового не вводится);
- MIDI-learn / control-surface arming, автоматизация по темпу/битам, автоматизация мониторинг-
  лимитера и любых monitoring-path контролов;
- мультивыделение точек, рамка выделения, копирование/вставка точек, reorder точек drag'ом;
- отдельная панель/стрип linked-pair (FR-MX-4) и пара-лейн с plugin-параметрами; **FX-чипа в
  pair-лейне нет** (pair API — только volume/pan); return/bus-трек, выбранный как трек, показывает
  свои plugin-параметры в обычном трек-лейне (§2.6).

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
| `ui.automationParam` | `vol` / `pan` / `fx` | `vol` | активный параметр трек-лейна (вид); `fx` — plugin-параметр (§2.6; без валидной цели → fallback `vol`) |
| `ui.automationMasterParam` | `vol` / `pan` / `fx` | `vol` | активный параметр master-лейна; `fx` — master plugin-параметр |
| `ui.automationFxTarget` | строка цели plugin-параметра (§2.6) | пусто | запомненная цель трек-лейна; не стирается при переключении на `vol`/`pan` и при неразрешимой цели |
| `ui.automationMasterFxTarget` | строка цели plugin-параметра (§2.6) | пусто | то же для master-лейна |
| `ui.automationSnap` | `off` / `0.1` / `0.25` / `1` | `off` | snap точек по времени, общий для всех лейнов (FR-AUT-6) |

Ключи `ui.automationFxTarget`/`ui.automationMasterFxTarget` — **новые** (P2-2d); старые значения
`ui.automationParam`/`ui.automationMasterParam` (`vol`/`pan`) остаются валидными без миграции.
Неизвестное значение `*Param` → `vol` (как сейчас); `fx` без цели/с неразрешимой целью → эффективно
`vol`, при этом сырые значения ключей не перезаписываются (§2.6 «Persist»).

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
│  AUTO TRK 3                      │  [Vol][Pan][FX ▾]  [Read ▾]  [Off ▾]               [x]  │
├──────────────────────────────────┼─────────────────────────────────────────────────────────┤
│  -24                             │  curveBand 38 px: сетка, кривая, точки, ручка Безье     │
└──────────────────────────────────┴─────────────────────────────────────────────────────────┘
```

`[FX ▾]` — только у трек-лейна и master-лейна; в pair-лейне только `[Pair Vol][Pair Pan]`
(§2.2/§2.6). В plugin-режиме подпись gutter — две строки (`AUTO TRK 3` / `FX <param>`, §2.2/§2.6).

### 2.2 Контролы заголовка лейна

Заголовок — painted-строка 22 px (контролы высотой 18 px, вертикально по центру: `y+2..y+20`);
слева в gutter — подпись, справа от gutter (от `lane.x + gutterWidth + 4`), прижаты к правому краю
(`lane.right - 4`): `[параметры] [режим ▾] [snap ▾] … [×]`. У трек-лейна и master-лейна параметров
три: `[Vol][Pan][FX ▾]` / `[Master Vol][Master Pan][FX ▾]`; у pair — два (`[Pair Vol][Pair Pan]`,
FX-чипа нет).

| Контрол | Стиль / размер | Enabled когда | Поведение | Строка (ключ) |
|---|---|---|---|---|
| Подпись (gutter, `uiSemiBold(10)`, `textSecondary`) | `AUTO` + цель: `TRK {n}` / `Master` / `Pair`; при записи на этом лейне — `WR` + цель цветом `brand::record`. Для plugin-параметра — **вторая строка** под подписью: `FX <имя>` (`Auto_ParamFx` + имя параметра/плагина, `uiMedium(9)`, `textSecondary`; при записи — `brand::record`), 2 строки по 10 px в тех же 22 px, отступ 3 px; обрезка с `…` по ширине gutter − 6 px (106 px), полное имя — в FX-окне/лейне | всегда | только индикация; `WR` = `session.isAutomationRecording(target, param)` (vol/pan) или `session.isPluginParameterAutomationRecording(target)` (plugin); в plugin-строке — `FX` + `PluginParameterInfo.name` (fallback `paramID`; при одинаковых именах у разных плагинов — `<plugin> - <param>`, §2.6) | `Auto_Badge` (+ `Auto_BadgeWrite`, `Mixer_Master`, `Auto_CaptionPair`, `Auto_ParamFx`); `TRK {n}` — существующий токен как в FX |
| Переключатель параметра (чипы) | трек: `[Vol][Pan][FX ▾]`; мастер: `[Master Vol][Master Pan][FX ▾]`; пара: `[Pair Vol][Pair Pan]`. Высота 18, ширина = текст + 16 (`uiMedium(11)`), gap 2; FX-чип — текст + 16 + 10 (шеврон 8×5 справа, как у combo, 4 px от края). on = `accentMuted` фон + `borderFocus` рамка + `textPrimary`, off = `bgTertiary` + `border` + `textSecondary`, hover — `borderHover`; disabled (busy/запись/активный write-pass/orphan) — `textDisabled`, клик игнорируется | не busy, не запись на этом лейне, параметр доступен (не orphan) | `Vol`/`Pan`/`Master Vol`/`Master Pan` — переключают активный параметр лейна (вид, §1.4); сбрасывают выбранную точку; **режим не меняется** (он общий). `FX ▾` — открывает поповер выбора plugin-параметра (§2.6); выбор строки делает активным plugin-параметр (чипы `Vol`/`Pan` становятся off и наоборот), сбрасывает выбранную точку, режим не меняет; запомненная цель `ui.automation*FxTarget` при переключении на `Vol`/`Pan` не стирается; тултип `Auto_FxChipTip` | `Auto_ParamVolume` / `Auto_ParamPan` / `Auto_ParamMasterVolume` / `Auto_ParamMasterPan` / `Auto_ParamPairVolume` / `Auto_ParamPairPan` / `Auto_ParamFx` |
| Селектор режима | «ComboBox» 84×18 (`bgTertiary`, 1 px `border`, `uiRegular(11)`, шеврон 8 px `textSecondary`); popup: `Read` / `Touch` / `Latch` / `Write` с галочкой текущего | не busy, не запись на этом лейне, параметр доступен; **для master-plugin — всегда disabled** (`modeEditable=false`) | `session.setAutomationMode(target, mode)` — одна undo-транзакция; точки не уничтожаются; статус `Auto_ModeStatus`; тултип `Auto_ModeTip` (для track-plugin — общий `Track::automationMode` с vol/pan). Master-plugin: режим мастера (volume/pan) не трогается, тултип `Auto_MasterPluginNoWrite` | `Auto_ModeRead` / `Auto_ModeTouch` / `Auto_ModeLatch` / `Auto_ModeWrite` |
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
**Plugin-параметр трека** (включая return/bus) делит `Track::automationMode` с volume/pan (P2-2b;
селектор в plugin-лейне пишет тот же режим трека). **Master-plugin** режима не имеет: селектор в
master-plugin лейне всегда disabled с тултипом `Auto_MasterPluginNoWrite`, режим master-трека
(volume/pan) не меняется.

### 2.3 Бейдж `AUTO` / `WR` на стрипе микшера

| Где | Геометрия | Состояния | Клик |
|---|---|---|---|
| Стрип трека | новый прямоугольник `StripControls::auto` в существующей `fxRow` (14 px), **слева** от `B`/`L` и `FX`: ширина `jlimit(24, 34, fxRow.getWidth()/3)`, высота 12 (`reduced(1,1)`), шрифт `uiSemiBold(8)`, текст по центру. **P2-2d:** минимальная полезная ширина бейджа — **24 px** (полу-бейджи 16–23 px не рисуются); бейдж скрывается на стрипах **< 54 px** (канон: 24 + 2 + 12 + 2 + 14 = 54 px — `autoBadgeMinStripWidth`; на стрипах 54–61 px бейдж виден, §5.3/§8); пустой rect = не рисуется и не кликается, `B`/`FX` сохраняют минимумы | `idle`: `bgPanel` + `border` + `textSecondary`, текст `AUTO`; `armed` (лейн этого трека открыт **или** `getAutomationMode(target) != Read` **или** у цели есть plugin-кривая хотя бы одного plugin-параметра, `getTrackPluginAutomatableParameters` → `hasCurve` / Session-хелпер): `accentMuted` + `accent` рамка/текст, `AUTO`; `writing` (`isAutomationRecording` по volume/pan **или** `isPluginParameterAutomationRecording` любого plugin-параметра трека): фон `brand::record` @22 %, текст/рамка `brand::record`, текст `WR`; `busy` (render lock): `textDisabled` | переключает лейн под этим треком: если лейн открыт на этом треке — закрыть, иначе открыть и **выбрать трек** (`selectedTrackIndex = index`, снять выделение клипа, перестроить лейауты). Тултип `Auto_BadgeTip` с названием режима (`Automation: Read. Click to show the lane.`) |
| Стрип мастера | новая строка 14 px **над** `pan` (после `limiterCeiling`), полная ширина внутренней области, та же отрисовка (стрип мастера ≥ 56 px — бейдж не скрывается) | те же; `writing` при записи master volume или pan (**не** при plugin-параметрах: master-plugin write запрещён, `WR` для него не бывает); `armed` дополнительно при наличии master plugin-кривой | переключает master-лейн (`ui.automationMasterLaneOpen`); тултип тот же |
| Return/шин-стрип | бейджа нет (как и в 1d; вне scope); plugin-параметры return-трека доступны в его трек-лейне, когда трек выбран (§2.6) | — | — |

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

### 2.6 Plugin-параметр в лейне: `FX ▾`, поповер и семантика (P2-2d, FR-AUT-8 phase 2)

> **Статус:** реализовано и доставлено в `main` (P2-2d, merge `4735bd4`). Движковая основа — P2-2a/2b
> (`getTrackPluginAutomatableParameters` / `getMasterPluginAutomatableParameters`,
> `PluginParameterTarget`, point CRUD через `AutomationCurveTarget::plugin`, `begin/update/end
> PluginAutomationWrite`, `isPluginParameterAutomationRecording`,
> `getPluginParameterAutomationValue`). Пункты — в `MANUAL_TEST_P2.md` `[2-2d]` (дописать в 2e).

**Где доступно.** Трек-лейн (включая return/bus-трек, выбранный как трек) и master-лейн. В
**pair-лейне FX-чипа нет** (pair API — только volume/pan; кривые plugin-параметров — per-track).
Clip-плагины и инструменты вне v1: движок их не листит, AUTO для них не показывается.

**Источник списка (один и тот же для поповера, распознавания сохранённой цели и строк FX-окна).**
Для трека: эффекты в порядке цепи (builtins `getTrackBuiltinPlugins(trackIndex)` → externals
`getTrackPlugins(trackIndex)`), для каждого — `getTrackPluginAutomatableParameters(trackIndex,
builtin, pluginIndex)`; для master — `getMasterBuiltinPlugins()` / `getMasterPlugins()` +
`getMasterPluginAutomatableParameters(builtin, pluginIndex)`. Плагины с пустым каталогом
(неактивные/bypassed, дубли, защищённые `VolumeAndPan`/`LevelMeter`/`rrsMonitorLimiter`/
`rrsLoudnessMeter`, инструменты, missing) в список не попадают; параметры с `active=false` и
дубли `paramID` исключены движком (P2-2a) — UI ничего не досчитывает и не фильтрует повторно.
`PluginParameterTarget`: `master` (для master-лейна), `trackIndex` (0-based; для master
игнорируется), `builtin = true` → `typeId` из `BuiltinPluginInfo` + `pluginIndex` (индекс среди
builtins трека/мастера), `builtin = false` → `vendor` + `name` из `PluginIdentity` +
`pluginIndex` (ordinal среди externals), `paramID = PluginParameterInfo.paramID`, `clipIndex = -1`.

**FX-чип.**
- Расположение: в группе чипов параметра справа от `Pan`: `[Vol][Pan][FX ▾]` (трек),
  `[Master Vol][Master Pan][FX ▾]` (мастер), 2 px между чипами, 4 px до combo режима; высота 18,
  `uiMedium(11)`, радиус 3; текст `Auto_ParamFx` (`FX`), шеврон 8×5 как у combo (4 px от правого
  края, 1.2 px линии).
- Ширина: `textWidth("FX") + 16 + 10` (≈ 40 px; бюджет чипа ≤ 48 px). Стили on/off/hover/disabled —
  как у чипов параметра (§2.2); on = активный параметр лейна именно plugin-параметр.
- Overflow (`layoutHeader`, добавляется `HeaderMetrics::fxChipWidth` и `HeaderPart::fxChip`):
  close 18 + 4; snap/mode как сейчас (84 → min 64); чипы раскладываются справа налево в порядке
  **FX → Pan → Vol** (FX приоритетнее, остаётся рядом с combo режима). Если на чип остаётся меньше
  `textWidth + 8` (текст не помещается) — его rect пустой: чип не рисуется и не кликается; левее
  `lane.x + gutterWidth + 4` контролы не заходят. Pair-лейн: 2 чипа, без FX.
- Enabled: `laneParameterEnabled(state)` (не busy, не orphan, не запись на этом лейне, нет
  открытого write-pass). В disabled клик игнорируется, тултип не обязателен. При открытии/закрытии
  лейна, смене выбранного трека, busy или смене состояния записи открытый поповер закрывается.

**Поповер выбора (кастомный overlay-child `MainComponent`, не `juce::PopupMenu` — нужны группы,
скролл и заголовок).**
- Якорь: левый край под `fxChip` (screen rect чипа), `x = chip.x`, `y = chip.bottom + 2`; если
  снизу не хватает места — над чипом (`y = chip.y − height − 2`); clamp в границы `MainComponent`
  с отступом 4 px.
- Размер: ширина **280 px** (min 220 / max 320 при узком родителе), высота = контент, максимум
  **320 px**; padding 6 px; фон `bgPanel`, 1 px `border`, радиус 3 (как у чипов). Тень/скрим не
  нужны.
- Заголовок: строка 22 px, `Auto_FxPickerTitle` (`Automation parameter`), `uiSemiBold(10)`,
  `textSecondary`, слева 8 px.
- Группы: плагины в порядке цепи (builtins → externals); заголовок группы 20 px, `uiSemiBold(10)`,
  `textSecondary`, слева 8 px, фон без отдельной плашки (разделитель 1 px `brand::border @0.5`
  между группами). Текст: builtin — отображаемое имя эффекта из цепи (`FxWindowModel` label);
  external — `externalLabel(vendor, name)` (`vendor / name`, или `name` при пустом vendor); если
  одинаковых отображаемых имён у плагинов цепи несколько — суффикс ` (k)` (1-based номер
  экземпляра среди одноимённых, ASCII).
- Строки параметров: высота 24 px, `uiRegular(12)`, `textPrimary`, слева 16 px (место под
  галочку), справа 8 px; hover — фон `bgElevated`; нажатие (mouseUp внутри строки) — выбор.
  Текст `info.name` (fallback `paramID` при пустом имени), обрезка с `…`. Тултип строки — сырой
  `paramID` (ASCII/UTF-8 движка, не переводится; без нового ключа).
- Отметка выбранного: у активного параметра лейна (только если lane-параметр = plugin и
  `target` совпадает: master, builtin/typeId/vendor/name/pluginIndex/paramID) — векторная галочка
  ~10 px `brand::accent` слева (не глиф шрифта); при открытии — `ensureRowVisible`.
- Скролл: при высоте контента > 320 px — вертикальный скроллбар 8 px (`bgTertiary`/`border`,
  thumb `textTertiary`), колесо мыши скроллит список; заголовок не скроллится.
- Закрытие: клик вне поповера, `Esc`, повторный клик по `FX ▾`, выбор строки, закрытие/смена
  трека/лейна, busy, потеря фокуса окна. Клавиатура: `Up/Down` — подсветка по строкам (заголовки
  групп пропускаются), `Enter` — выбрать, `Esc` — закрыть; при открытии подсвечена отмеченная
  строка (или первая).
- Пустое состояние: заголовок + по центру 48 px `Auto_FxPickerEmpty` (`No automatable plugin
  parameters.`, `uiRegular(11)`, `textTertiary`), обрезка/перенос по 264 px; поповер открывается и
  закрывается как обычно.

```
┌─ FX ▾ chip ─┐
└─────────────┘
┌─ Automation parameter ───────────────┐  280 px
│ Reverb                               │  20 px группа (builtin)
│ ✓  Mix                               │  24 px (выбран)
│    Decay                             │
│ Vendor / Compressor (2)              │  20 px (external, второй экземпляр)
│    Threshold                         │
│    Ratio                             │
│ ░ скроллбар 8 px (если > 320 px) ░   │
└──────────────────────────────────────┘
```

**Семантика выбора.** Выбор строки: активный параметр лейна = этот plugin-параметр; выбранная
точка сбрасывается (`automationSelectedPoint = -1`); `Track::automationMode` / master-mode **не
меняются**; пишутся `ui.automationParam=fx` (или `ui.automationMasterParam=fx`) и
`ui.automationFxTarget` (или `ui.automationMasterFxTarget`) — сразу, `saveIfNeeded()`; лейн
перерисовывается (кэш помечается dirty), полоса показывает кривую plugin-параметра; scroll
clamp (лейн не прыгает, если строка уже видна). Переключение на `Vol`/`Pan` чипом: активный
параметр = volume/pan, `ui.automationParam` = `vol`/`pan`, выбранная точка сбрасывается, режим не
меняется; сохранённая FX-цель остаётся в `ui.automation*FxTarget` (возврат на FX-чип → поповер с
отметкой, если она всё ещё резолвится, иначе без отметки). `Vol/Pan` при активном FX — off,
FX-чип — on, и наоборот.

**Ось и отображение plugin-кривой.**
- Значения во всём UI plugin-слоя — **normalized `0..1`** (конвертация normalized ↔ native только
  через `NormalisableRange` параметра/`PluginParameterMap.h`; линейная интерполяция из guidance
  display запрещена). Ось Y линейна: `0` внизу полосы, `1` вверху (`y = bottom − v·height`), без
  fader-law/pan-меток; точки/Безье считаются в normalized и переводятся движком при записи.
- Сетка: 3 горизонтальные линии (0, 0.5, 1) `brand::border @0.5`, **без числовых подписей** в
  gutter (единицы зависят от плагина); вертикальная сетка snap — как у Vol/Pan. Пустая полоса —
  `Auto_EmptyLane`; orphan — `Auto_OrphanLane`; busy scrim — `Fx_BusyText` (§3.2).
- Gutter: 2 строки (§2.2): `AUTO TRK n`/`AUTO Master` (+`WR` при записи) и `FX <param>`.
  `<param>` = `PluginParameterInfo.name` (fallback `paramID`); если в списке цели несколько
  параметров с одинаковым именем у разных плагинов — `<plugin label> - <param>`; обрезка `…` до
  106 px (полное имя параметра доступно в FX-окне; отдельных тултипов у gutter нет).
- Читаемое значение (readout): единый форматтер
  `formatPluginParameterValue(target, normalized)` поверх движкового
  `AutomatableParameter::valueToString(native)` (`native = normalisedToNative(valueRange, v)`);
  текст плагина (включая единицы: `%`, `ms`, `Hz`, ...) используется как есть; если текст пуст /
  форматтер недоступен / исключение — fallback: normalized с **2 знаками**, точка-разделитель,
  clamp `0..1`: `"0.00"` … `"0.37"` … `"1.00"` (проценты не используем — единицы плагина могут
  быть не %). Кэш: ключ `(target, edit/revision, точка-ревизия/число точек, нормализованное
  значение с квантованием 1e-4)`; пересчёт на message thread при refresh/10 Гц-обновлении, **не в
  `paint()`** и не на каждый кадр; результат обрезается `…` по доступной ширине слота.
- Где виден readout: (а) статус при drag точки — существующий `Auto_PointReadout` =
  `{time}  {value}` (формат времени `M:SS.s`, значение — форматтер выше); (б) readout в строках
  FX-окна (§4.7, 88 px, обрезка). На оси/в gutter числовой readout не рисуется.

**Точки, жесты, undo — те же, что Vol/Pan (§3.4), через `AutomationCurveTarget{kind=plugin,
plugin=target}`.** Add (двойной клик/меню, значение clamp `0..1`), drag (snap/Alt, Shift — ×0.25,
readout/Esc), Delete/меню, Bézier-ручка/Linear/Clear — одна Session-транзакция на действие (имена
undo — plugin-kind: `Add automation point`/`Move automation point`/`Curve shape`/`Delete
automation point`/`Clear automation curve`); `minGap`/соседи/`[0, sessionLength]` — как §3.5.
`isPluginParameterAutomationRecording(target)` — блокировка правок полосы (`Auto_RecordingLock`,
как §3.4); `anyExportBusy()`/`EditActionLock "automation"` — scrim/disabled; `isRecording()`
(концертная запись) — точки редактируются, write API (если кто-то инициирует) отказывает; ошибки
Session — EN-статус. Orphan-кривые (нерезолвящаяся цель) — существующий `Auto_OrphanLane`;
сохранённая цель, не резолвящаяся при загрузке/смене трека → fallback на `Vol` (см. Persist).

**Live-пасс и запись.** Track-plugin: режим — `Track::automationMode` (селектор в лейне),
`WR` в gutter при `isPluginParameterAutomationRecording(target)`, live-область пасса/точки — как
§3.7 (`getAutomationPassStartSeconds()` общий). Master-plugin: `WR` не показывается, режим `disabled`; кривая читается/редактируется/рендерится (как в recipe v5), запись невозможна (P2-2b).

**Persist / сериализация цели.**
- `ui.automationParam` / `ui.automationMasterParam`: добавляется значение `fx`; существующие
  `vol`/`pan` валидны. Отдельные ключи цели: `ui.automationFxTarget` (трек-лейн) и
  `ui.automationMasterFxTarget` (master-лейн).
- Формат строки (ASCII, стабильный, без пробелов):
  - builtin: `builtin:<typeId>:<index>:<paramId>`
  - external: `external:<vendor>:<name>:<ordinal>:<paramId>`
  где `<index>` — 0-based вхождение среди плагинов того же `typeId` (builtin), `<ordinal>` —
  0-based ordinal среди externals (как в recipe v5), `<typeId>/<vendor>/<name>/<paramId>` —
  компоненты, percent-кодированные в UTF-8: вне `[A-Za-z0-9._-]` → `%XX` (`%` тоже кодируется);
  пустые vendor/name допустимы (пустой компонент). Парсер строгий (число частей, вид, неотрицательные
  целые, непустые typeId/paramId); любой мусор/неизвестный вид → «цель отсутствует» (исключений
  нет, ключ не перезаписывается).
- Резолв: по текущему списку (§2.6) — builtin по `typeId` + вхождение `index`; external по
  case-insensitive/trim `vendor`+`name` + ordinal; затем наличие `paramID` в каталоге. В
  `PluginParameterTarget.pluginIndex` подставляется индекс среди builtins (для builtin) / среди
  externals (для external) — индекс в текущей цепи, а не сохранённый occurrence. Цепь/трек
  не хранятся: цель разрешается на **текущем выбранном треке** (лейн следует за выделением).
- Fallback: `ui.automation*Param = fx`, но цель пуста/не резолвится (плагин удалён/не загружен/
  неактивен/инструмент/clip/заменён) → эффективный активный параметр лейна = `Vol` (чип `Vol` on,
  `FX` off); статус-тост не нужен; сырые `ui.automation*Param`/`ui.automation*FxTarget` **не
  перезаписываются** (при возврате плагина/трека цель снова резолвится). Явный выбор пользователя
  (чип/строка) перезаписывает ключи; выбор `Vol`/`Pan` меняет только `ui.automation*Param`.
  Невалидный `typeId`/формат ключа — как отсутствие цели.

---

## 3. Точки и кривая

### 3.1 Ось значения

| Параметр | Низ полосы | Верх полосы | Закон | Метки/сетка | Readout |
|---|---|---|---|---|---|
| Volume (трек / мастер / пара) | mute detent `-inf` | `+6.0 dB` | закон фейдера FR-MX-1 (`FaderTaper.h`, линейно в дБ `-40…+6`, unity ≈ 0.870; `p=0` — mute) | линии/метки `0`, `-12`, `-24`, `-40` (и линия `+6` по верху) | `-6.2 dB`, `+3.0 dB`, `-inf` |
| Pan | `L` (`-1.0`) | `R` (`+1.0`) | линейно | `R` (верх), `C` (середина), `L` (низ); пунктир ±0.5 без меток | `L 35`, `C`, `R 40` |
| **Plugin-параметр** (трек / bus / мастер; §2.6) | `0.0` (normalized) | `1.0` (normalized) | **линейно** в normalized (без fader-law/pan-меток) | 3 линии `0` / `0.5` / `1` `brand::border @0.5`, **без числовых подписей** в gutter | движковый `valueToString(native)`; fallback `0.37` (2 знака, normalized) |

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
- **Plugin-параметр:** в Session/лейне все значения и точки — normalized `0..1`; native ↔ normalized
  только через `NormalisableRange` параметра (`PluginParameterMap.h`), не линейно из display
  guidance. Readout — `formatPluginParameterValue(target, normalized)` поверх движкового
  `valueToString(native)` с кэшем (target + revision + точки + значение, §2.6), fallback `0.00`/`0.37`;
  единицы и формат — как отдаёт плагин (может быть нечисловой текст/дискретные состояния).

### 3.2 Рисование

| Элемент | Стиль |
|---|---|
| Фон строки лейна | `brand::laneAlt`; 1 px `brand::border` сверху и снизу (отделяет от соседних трек-лейнов) |
| Сетка значения | 1 px `brand::border @0.5` по меткам оси (plugin: 3 линии 0/0.5/1 без подписей); при snap ≠ off — вертикальные 1 px `brand::border @0.35` по шагу |
| Кривая | 1.5 px `brand::accent` (flat-cap/round-join), рисуется по сегментам через движковую кривую (`getValueAt` / bezier) — совпадает со звуком |
| Кривая в записи (live) | 2 px `brand::record` на области пасса (от x старта пасса до плейхеда); остальная кривая остаётся `accent` |
| Точки | см. §2.4(B); в записи — `brand::record` |
| Ручка Безье | ромб 6×6, только у выбранной точки с правым соседом; `textSecondary`, hover/drag — `accent` |
| Область пасса | заливка `brand::record @18%` от x старта пасса до x плейхеда |
| Маркер текущего значения | кольцо r=2.5 `textPrimary @60%` на кривой в x плейхеда (при play) |
| Плейхед / маркеры | поверх лейна (существующая отрисовка) |
| Пустая полоса | по центру `Auto_EmptyLane` (`uiRegular(11)`, `textTertiary`) |
| Baseline пустого лейна | **реализовано (0.1.6, merge `8b836d4`)**: пунктирная линия текущего (статического) уровня параметра + pill-значение (формат readout); для track/master/pair/plugin; в кэше (`refreshAutomationLaneCaches`, инвалидация change-сообщениями); не рисуется при `busy` и при отсутствии цели |
| Hover-readout | **реализовано (0.1.6)**: под курсором над `curveBand` — тултип `время  значение` (кэш; пересчёт при смене `Shift`/`Alt` без движения мыши; кламп по ширине band; `mouseExit` чистит) |
| Orphan | по центру `Auto_OrphanLane` (`uiRegular(11)`, `brand::warning`) |
| Busy (render) | scrim `bgWindow @60%` + `Fx_BusyText` по центру (`textSecondary`) |

Плейхед двигается 30 Гц и так (pump); кривая в проезде обновляется по флашу движка (10 Гц) —
перерисовка лейна привязана к существующему таймеру `MainComponent` (во время play), без
отдельного 60-герцового таймера и без аллокаций в `paint()` (геометрия строк кешируется в
`rebuildTrackLaneRects`, как сейчас). Для plugin-лейна кэш кривой/подписи/readout включается в
существующий кэш (`AutomationCacheKey` + `automationCacheDirty`): в `paint()` — только
кэшированные точки/текст, никаких вызовов Session/`valueToString` на кадр.

### 3.3 Hit-зоны и курсоры

| Зона | Hit-зона (экранные px, независимо от зума) | Курсор |
|---|---|---|
| Точка | круг радиуса **9 px** от центра точки (ближайшая; при равенстве — меньший индекс) | `PointingHandCursor`; при перетаскивании — `DraggingHandCursor` |
| Ручка Безье | радиус **8 px** от позиции `getBezierHandle`, только у выбранной точки | `PointingHandCursor` / `DraggingHandCursor` |
| Пустая полоса кривой | всё остальное в `curveBand` | `CrosshairCursor` |
| Gutter / заголовок / вне лейна | контролы заголовка — свои прямые; gutter — inert | `NormalCursor` |
| Вне `trackLaneArea` | — | обычные курсоры аранжировки |

Приоритет hit-теста: точка → ручка Безье → пустая полоса. Во время активного перетаскивания
hit-тест не меняется до `mouseUp`/`Esc`. **Реализовано (0.1.6):** один общий хелпер
`autolane::hitTestCurveBand` / `MainComponent::automationCurveHitAt` для hover/mousedown/
double-click/tooltip; на mouse-down hit-тест считается по выбору до клика
(`selectedBefore`), поэтому ручка выбранной точки берётся мышью; `selectTrack` вызывается
только при смене трека. **Курсоры из таблицы выше в реализации по-прежнему не задаются**
(отклонение — §8.2).

### 3.4 Действия

| Действие | Условие / жест | Результат | Undo (одна транзакция) | Статус |
|---|---|---|---|---|
| Выбрать точку | клик по точке (без движения > 3 px) | точка выбрана; `selectedTrackIndex = laneTrack`, `selectedClipIndex = -1` | нет | — |
| Снять выбор | клик по пустой полосе | выбранной точки нет | нет | — |
| Добавить точку | **двойной клик** по пустой полосе | время = x→time (snap), значение = y→value (clamp), `curve = 0`; новая точка выбирается; если в пределах `minGap` по времени уже есть точка — только выбрать её (без добавления) | `Add automation point` | `Auto_PointAdded` |
| Добавить точку (меню) | правый клик по пустой полосе → `Add point here` | то же, время = позиция курсора (snap) | `Add automation point` | `Auto_PointAdded` |
| Двигать точку | drag по точке | время (snap, clamp к соседям/сессии) + значение (clamp оси; **снап значения**: volume 0.5 дБ / `Shift` 0.1 дБ, pan 0.05 / 0.01, normalized 0.01 / 0.001; **магнит к baseline ±2 px**; `Alt` отключает сетку и магнит; `Shift`-драг — смещение указателя ×0.1; чисто горизонтальный drag значение не меняет); readout в статусе + **hover-readout** (`время  значение`, кэш, §3.2); автоскролла нет | `Move automation point` (весь drag) | `Auto_PointReadout` во время drag |
| Отменить drag | `Esc` во время drag | точка возвращается; транзакция не закрывается с изменениями (отмена, как drag маркера); redo-стек не трогается | нет нового шага | — |
| Удалить точку | `Delete`/`Backspace` при выбранной точке, или меню `Delete point` | точка удалена; выбор снят; если точек не осталось — кривая пуста (пустой лейн-хинт) | `Delete automation point` | `Auto_PointDeleted` |
| Форма сегмента | drag ручки Безье | `curve` ∈ `[-1, +1]` (50 px по вертикали = 1.0, clamp), сегмент справа от выбранной точки; кривая перерисовывается live; **0.1.6:** mouse-down больше не сбрасывает выбор (`selectTrack` только при смене трека) — ручка реально берётся мышью; при 1 точке ручка не рисуется (ровная линия) | `Curve shape` (весь drag) | — |
| Линейный сегмент | двойной клик по ручке, или меню `Linear` | `curve = 0` (если уже 0 — no-op, без транзакции) | `Curve shape` | — |
| Удалить кривую | правый клик по полосе/точке → `Delete curve` (enabled при ≥1 точке) | все точки удалены, выбор снят | `Clear automation curve` | `Auto_CurveCleared` |
| Контекстное меню | правый клик по точке: `Delete point` / `Linear` / `Delete curve`; по пустому: `Add point here` / `Delete curve` | пункты disabled по состоянию | — | — |
| Во время записи на этом параметре | `isAutomationRecording(target, param)` (vol/pan) или `isPluginParameterAutomationRecording(pluginTarget)` | все действия над точками игнорируются; клик → статус `Auto_RecordingLock` (не чаще 1 раза в 2 с) | — | `Auto_RecordingLock` |
| Render lock / orphan | `anyExportBusy()` или `hasOrphan` | контролы и полоса disabled; курсор `NormalCursor` | — | — |

Для **plugin-параметра** те же действия идут через `AutomationCurveTarget{kind=plugin,
plugin=target}` (значения normalized `0..1`, clamp `0..1`); имена undo-транзакций — те же
plugin-kind. `isRecording()` (концертная запись) точки не блокирует (write API отказывает —
§2.6/§4.7). Orphan-состояние plugin-лейна — как §1.5.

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
  выключает snap (настройка не меняется). **Значение снапится (0.1.6, `AutomationLaneModel.h`
  `valueSnapStep`):** volume 0.5 дБ (`Shift` 0.1 дБ), pan 0.05 (`Shift` 0.01), normalized
  0.01 (`Shift` 0.001); магнит к baseline ±2 px по сырому y до снапа; `Alt` отключает и
  сетку, и магнит; при чисто горизонтальном драге значение не меняется. При `off` — без
  привязки по времени.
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
- **Plugin-параметр трека** (P2-2d): `WR` в заголовке — `isPluginParameterAutomationRecording(target)`;
  live-область пасса и точки — те же (`getAutomationPassStartSeconds()` общий, 10 Гц флаш движка);
  запись идёт из write-жеста FX-строки (§4.7). **Master-plugin**: `WR` не бывает, live-записи
  нет (кривая только читается/редактируется/рендерится).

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
- **Linked pair (0.1.6, merge `8b836d4`, FR-MX-4 partial):** Read+play drag фейдера, пана или
  колесо фейдера **участника пары**, у которой есть кривая, идут в pair-жест
  (`beginPairAutomationOffsetGesture` / `offsetPairAutomation` /
  `endPairAutomationOffsetGesture`, `AutomationOffsetGesture` с `pairBasePoints` +
  `pairRequestedDelta`: in-place `setPointValue` от базы, без clear+add на каждый move;
  fallback clear+add только при разном числе точек); одна undo `Offset pair volume|pan
  automation`, один save на end, пустой жест — без undo/save. Без кривой (или у пары нет
  группы) — прежний static-путь. Отказы: recording/rendering/открытый write-pass/нет группы/
  нет кривой. Generic track API участнику пары по-прежнему отказывает; write-on-move для
  участника пары по-прежнему запрещён (P2-1b).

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

### 4.7 Plugin-параметры в FX-окне и микшере (P2-2d, FR-AUT-8 phase 2)

> **Статус:** реализовано и доставлено в `main` (P2-2d, merge `4735bd4`). Все параметры ниже — только для
> plugin-параметров эффектов: builtin/external на треке (включая return/bus) и мастере, кроме
> clip-плагинов и инструментов. Значения API — normalized `0..1` (`PluginParameterMap.h`);
> преобразование native ↔ normalized — только через `NormalisableRange` параметра (не линейно из
> guidance display). Строки параметров обновляются на refresh/5 Гц таймере `FxPanel` и по
> Session change-сообщениям; в `paint()` — только кэш (без listing/`valueToString` на кадр).

#### 4.7.1 Бейдж `AUTO` / `WR` строки параметра (общий для builtin и external)

- Геометрия: прямоугольник высотой **14 px** (`reduced(1,1)` как у стрипа), ширина
  `jlimit(24, 34, textWidth(uiSemiBold(8), текст) + 8)`, радиус 3, текст по центру, `uiSemiBold(8)`.
  Текст — `Auto_Badge` (`AUTO`) / `Auto_BadgeWrite` (`WR`); бюджеты те же (RU `АВТО`/`ЗАП`
  `textWidth + 8 <= 34`).
- Состояния:
  - `idle` (нет кривой, лейн не на этом параметре): `bgPanel` + 1 px `border` + `textSecondary`,
    `AUTO`;
  - `armed` (лейн открыт на этом же `target`+`paramID` **или** у параметра есть кривая —
    `PluginParameterInfo.hasCurve` / непустые точки): `accentMuted` + `accent` рамка/текст, `AUTO`;
  - `writing` (`session.isPluginParameterAutomationRecording(target)`): фон `brand::record @22%`,
    рамка/текст `brand::record`, текст `WR` (важнее `armed`);
  - `busy` (render lock / `EditActionLock`): `textDisabled`, клик игнорируется (панель и так под
    scrim); hover у enabled — рамка `borderHover`.
- Клик по бейджу (enabled): «открыть лейн на этом параметре»:
  - трек: `selectedTrackIndex = trackIndex` (снять выбор клипа — как выбор трека), открыть
    трек-лейн (`ui.automationLaneOpen=true`), активный параметр = этот plugin-параметр
    (`ui.automationParam=fx`, `ui.automationFxTarget` — сериализация §2.6), сброс выбранной точки,
    clamp/докрутка скролла, чтобы строка лейна была видна; **режим не меняется**;
  - master: открыть master-лейн (`ui.automationMasterLaneOpen=true`), `ui.automationMasterParam=fx`,
    `ui.automationMasterFxTarget`, сброс выбранной точки, clamp скролла (трек не переключается);
  - повторный клик по уже открытому на этом параметре лейну не закрывает его (идемпотентно
    «показать»).
- Тултип: `Auto_FxRowAutoTip` (`AUTO`), `Auto_FxRowWriteTip` (`WR`). Hit-зона = rect бейджа
  (остальная строка — свои контролы). Для master-plugin бейдж `AUTO` работает так же, `WR` не
  показывается никогда (см. §4.7.4).
- Бейдж **отсутствует** (не рисуется, без placeholder и тултипа), если: scope `Clip`; плагин
  неэффект/инструмент/missing; плагин или параметр не входят в каталог автоматизации (bypassed/
  inactive, дубли, защищённые, пустой `paramID`). Строки/слайдеры при этом могут оставаться
  (builtin — нативные слайдеры; external — см. §4.7.3) без `AUTO`.

#### 4.7.2 Встроенный (`builtin`) эффект: `ParamRow`

- Геометрия строки **54 px не меняется** (UX_FX_WINDOW §1.1): label-колонка 150 px, слайдер +
  guidance-полоса, `Reset` 52×22 — на месте. В левой колонке: label (`uiRegular(12)`,
  `textPrimary`, обрезка `…`) в полосе `y=4..24` (20 px), под ним бейдж `AUTO`/`WR`
  (§4.7.1) слева `x=0`, `y=28..42`; правая часть строки не сдвигается.
- Бейдж показывается только для эффекта в Track/Master scope, если параметр есть в каталоге
  `getTrackPluginAutomatableParameters` / `getMasterPluginAutomatableParameters` (сопоставление по
  `paramID`; параметры с пустым `paramID` пропускаются). Clip scope / bypassed / нет в каталоге →
  бейджа нет.
- Drag слайдера (существующие `onGestureStart/onLiveValue/onGestureEnd` → `applyParameterLive/
  Commit`) для plugin-цели:
  - **трек (не clip)**, `automation::writesOnValueChange(session.isPlaying(),
    session.getAutomationMode(trackIndex), session.isRecording()) == true`: на press —
    `beginPluginAutomationWrite(target, error)`; на движение — `updatePluginAutomationWrite(target,
    normalised, error)`; на release — `endPluginAutomationWrite(target, error)`. Один пасс = одна
    undo `Automation pass` + один save (пустой пасс — без undo/save) — целиком на Session.
    `normalised` считается из native значения параметра через `NormalisableRange` (кэшировать
    диапазон по target, не из guidance): для текущего значения — `PluginParameterInfo.normalizedValue`,
    для промежуточного native во время drag — хелпер Session/`PluginParameterMap` с реальным
    `valueRange` параметра (линейная формула по `minValue`/`maxValue` из `PluginParameterInfo` не
    годится при skew). Ошибка begin/update/end → статус: EN-текст ошибки
    движка, если непуст, иначе `Auto_WriteFailed`; слайдер обновляется к живому значению при
    refresh (без исключений).
  - иначе (Read / остановлен / идёт концертная запись `isRecording()` / clip scope): прежний
    статический путь (`applyParameterLive/Commit` → builtin setter), как сейчас. Для трека при
    `!session.isPlaying() && !session.isRecording() && mode != Read` — один раз на жест статус
    `Auto_NotPlayingHint` (throttle 2 с, как у микшера).
  - **master** (§4.7.4): только статический путь; если `session.isPlaying() && !isRecording() &&
    getMasterAutomationMode() != Read` — один раз на жест статус-подсказка
    `Auto_MasterPluginNoWrite`; тултип слайдера/readout строки дополняется
    `Auto_MasterPluginNoWrite`.
- Во время `isPluginParameterAutomationRecording(target)` бейдж — `WR`; live-значение слайдера
  обновляется существующим refresh (5 Гц/change); запись идёт из текущего drag или из движка
  (auto-punch), повторных действий не требуется.
- Пока открыт write-pass другого target/параметра, drag по строке не запускает второй пасс:
  Session откажет в `begin` → статус-ошибка; исключений нет.
- Тултип строки — существующий (`buildTooltip`), без изменений (кроме master-добавки §4.7.4).
  Бейдж — mouse-клик (фокус не забирает, `setWantsKeyboardFocus(false)`).

#### 4.7.3 Внешний (hosted) эффект: нормализованные строки + нативный редактор

- **Правая зона** выбранного external-эффекта получает два вида (view), переключаемых
  сегмент-чипами в right header 32 px: `[Editor][Automation]` (`Auto_FxViewEditor` /
  `Auto_FxViewAutomation`, высота 20, ширина = текст + 16, gap 4, `uiMedium(11)`, стили on/off/
  hover как у чипов параметров §2.2; размещаются левее `Open in window` с gap 8). Чипы видны
  только для external-эффекта в Track/Master scope (не clip, не instrument, не missing); для
  builtin чипов нет (там всегда `ParamRow`).
- Нативный редактор **сохраняется**: переключение `Editor → Automation` только скрывает
  editor-host (`setVisible(false)`) — компонент не уничтожается, `EditorKey` не меняется,
  состояние плагина/окно/`Open in window`/`Embed`/`Retry` остаются; возврат на `Editor`
  показывает редактор без пересоздания (fit пересчитывается существующим путём). В `Automation`
  виде редактор скрыт, чтобы не сжимать его viewport (fit-or-hide не ломается).
- Вид по умолчанию: `Editor`, если панель в `EmbeddedEditor`/`SeparateWindow` (и редактор
  доступен), иначе `Automation` (`NoEditor`, `EditorError`); выбор сбрасывается на дефолт при
  смене выбранного плагина/источника/трека.
- `Automation` вид: viewport (скролл как у `paramViewport`) со списком параметров выбранного
  плагина (`getTrackPluginAutomatableParameters(trackIndex, false, externalOrdinal)` /
  `getMasterPluginAutomatableParameters(false, ordinal)`), порядок — движковый.
  - Строка **28 px**, без разделителей; `[AUTO/WR 34×14]` слева (x=0, по центру), gap 6, label
    150 px (`uiRegular(12)`, `textPrimary`, обрезка `…`; текст `info.name`, fallback `paramID`;
    тултип строки — `paramID`), gap 4, слайдер нормализованный `0..1`
    (`LinearHorizontal`, без text box, высота 18, track `accent`, trough `meterTrough`, thumb
    `accent`; double-click = normalized default из `PluginParameterInfo.defaultValue`), gap 8,
    readout 88 px справа (`uiRegular(11)`, `textSecondary`, выравнивание вправо, обрезка `…`;
    текст — кэш `formatPluginParameterValue(target, normalized)` §2.6: движковый `valueToString`,
    fallback `0.37`). Минимальная ширина слайдера в правой зоне ≥ 120 px (right-зона min ~532 px).
  - Drag слайдера: значения сразу normalized `0..1`; условие записи/статики и вызовы Session — как
    §4.7.2 (трек: `writesOnValueChange` → `begin/update/endPluginAutomationWrite`; иначе
    `setPluginParameterValue(target, v, error)` — один undo/save на жест/клик; master — только
    статически + подсказка/тултип §4.7.4). `Auto_NotPlayingHint` — как §4.7.2. Curve-guard
    статического setter'а — на Session (кривая не перезаписывается).
  - Бейдж `AUTO`/`WR` — §4.7.1; клик открывает лейн на этом треке/master с этим параметром.
  - Пустой каталог (bypassed/inactive, нет активных параметров): список пуст — по центру
    `Auto_FxParamsEmpty` (`uiRegular(11)`, `textTertiary`), бейджей `AUTO` нет.
- Clip scope: ни `Automation`-вида, ни `AUTO`, ни записи — только существующий нативный
  редактор/карточки (v1). Защищённые узлы (`VolumeAndPan`, `LevelMeter`, `rrsMonitorLimiter`,
  `rrsLoudnessMeter`) в цепи/списке не появляются. Instrument/missing: без `Automation`-вида;
  существующее поведение FX-окна.
- Ошибки drag/static — статус-строка FX-окна (EN ошибка движка, иначе `Auto_WriteFailed`).

#### 4.7.4 Master-plugin (master chain)

- В лейне (master-plugin параметр): кривая рисуется/редактируется/читается теми же действиями
  (§2.6/§3.4), орфан/empty/busy — как везде; **селектор режима всегда disabled** с тултипом
  `Auto_MasterPluginNoWrite`; `WR` не показывается; live-записи нет; `Track::automationMode` и
  `getMasterAutomationMode()` (volume/pan мастера) не изменяются.
- В FX-окне (builtin `ParamRow` и external строки master-scope): `AUTO` работает (открывает
  master-лейн с этим параметром); слайдер только статический (`setBuiltinPluginParameter` /
  `setPluginParameterValue`; при наличии кривой — curve-guard Session); `WR` не рисуется.
  Тултип слайдера/readout/строки дополняется `Auto_MasterPluginNoWrite`; при drag во время play
  в режиме мастера ≠ `Read` (и не `isRecording()`) — один раз на жест статус-подсказка
  `Auto_MasterPluginNoWrite` (не ошибка). Запись plugin-параметра мастера не запускается никогда.
- Попытка вызвать write API для master-plugin от Session отклоняется
  (`Master plugin parameters do not support write-on-move.`) — UI это не инициирует.

#### 4.7.5 Микшер

- Порог и скрытие бейджа `AUTO`/`WR` — §2.3 (`min` 24 px, скрыт на стрипах < 54 px и когда 24 px
  не помещаются с `B ≥ 12` / `FX ≥ 14`). `armed` дополнительно при наличии plugin-кривой цели;
  `WR` — при записи volume/pan или любого plugin-параметра трека (у мастера — только volume/pan).
- Клик по бейджу не меняет поведение: открыть/закрыть лейн на этом треке/master; какой именно
  параметр показать — определяется текущим `ui.automation*Param` (включая plugin-цель, если она
  резолвится; иначе fallback `Vol`, §2.6). Выбор plugin-параметра — в лейне (`FX ▾`) или в
  FX-окне (`AUTO` строки).

---

## 5. Строки EN/RU

> **Статус ключей:** в коде уже все **39 ключей** `Auto_*` (`grep Auto_` = 39): 4 из P2-1b
> (доставлено `1fdc21e`) — `Auto_BadgeWrite`, `Auto_NotPlayingHint`, `Auto_WriteFailed`,
> `Auto_PassRecorded`; 35 новых — в P2-1d (доставлено `f52f156`) —
> см. §5.1. EN — дословно из таблиц §5.1, RU — в `UiTranslationsRu.cpp` (RU-бюджеты unit); ошибки
> движка `src/studio` остаются EN.
>
> **P2-2d (доставлено `4735bd4`):** добавлены **10 новых ключей** `Auto_*` (#40–#49, §5.1);
> существующие **39 не переименованы и не меняют текст** — в коде всего **49** ключей `Auto_*`
> (`grep -o Auto_ src/ui/UiText.h | sort -u | wc -l` = 49).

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
| 40 | `Auto_ParamFx` | `FX` | `FX` | **2d:** чип `FX ▾` в заголовке трек/master-лейна (текст + шеврон; бюджет чипа ≤ 48 px) и префикс 2-й строки gutter `FX <param>`; технический токен, не переводится |
| 41 | `Auto_FxChipTip` | `Choose a plugin parameter to automate` | `Выбрать параметр плагина для автоматизации` | **2d:** тултип чипа `FX ▾` (`uiRegular(12)`, ≤ 360 px) |
| 42 | `Auto_FxPickerTitle` | `Automation parameter` | `Параметр автоматизации` | **2d:** заголовок поповера выбора plugin-параметра (22 px, `uiSemiBold(10)`, ≤ 264 px) |
| 43 | `Auto_FxPickerEmpty` | `No automatable plugin parameters.` | `Нет автоматизируемых параметров плагинов.` | **2d:** пустое состояние поповера (`uiRegular(11)`, ≤ 264 px, по центру) |
| 44 | `Auto_FxRowAutoTip` | `Show the automation lane for this parameter` | `Показать лейн автоматизации этого параметра` | **2d:** тултип бейджа `AUTO` в `ParamRow`/строке external (`uiRegular(12)`, ≤ 360 px) |
| 45 | `Auto_FxRowWriteTip` | `Recording automation for this parameter` | `Идёт запись автоматизации этого параметра` | **2d:** тултип бейджа `WR` в `ParamRow`/строке external (≤ 360 px) |
| 46 | `Auto_MasterPluginNoWrite` | `Master plugin: no write-on-move` | `Мастер-плагин: запись движением недоступна` | **2d:** тултип disabled селектора режима в master-plugin лейне + тултип/статус-подсказка строк master-plugin при попытке записи (≤ 360 px) |
| 47 | `Auto_FxViewEditor` | `Editor` | `Редактор` | **2d:** чип вида `Editor` в right header внешнего эффекта (`uiMedium(11)`, текст + 16; ≤ 84 px) |
| 48 | `Auto_FxViewAutomation` | `Automation` | `Автоматизация` | **2d:** чип вида `Automation` (нормализованные строки) внешнего эффекта (≤ 100 px) |
| 49 | `Auto_FxParamsEmpty` | `No automatable parameters.` | `Нет автоматизируемых параметров.` | **2d:** пустой список в `Automation`-виде внешнего эффекта/bypassed (`uiRegular(11)`, ≤ 264 px) |

> **2d-ключи:** плейсхолдеров нет; EN — ASCII; RU — в `UiTranslationsRu.cpp`. Токены
> `FX`/`Editor`/`Automation`/`AUTO`/`WR` — из `Auto_*`, не дублируются; `Auto_Badge`/
> `Auto_BadgeWrite` переиспользуются для бейджей строк FX-окна (§5.2).

### 5.2 Переиспользуются (не дублировать)

| Ключ | EN | Где в P2 |
|---|---|---|
| `Fx_BusyText` | `Offline render in progress - editing locked` | scrim лейна при render lock |
| `Mixer_Master` | `Master` / `Мастер` | подпись `AUTO Master` |
| `Auto_Badge` / `Auto_BadgeWrite` | `AUTO` / `WR` | бейджи `AUTO`/`WR` в строках FX-окна (2d, §4.7.1) — те же ключи и бюджеты 24–34 px |
| `Auto_OrphanLane` / `Auto_EmptyLane` / `Auto_PointReadout` | — | plugin-лейн (2d): orphan/empty/статус drag — как Vol/Pan |
| `Auto_NotPlayingHint` / `Auto_WriteFailed` | — | FX-строки при статическом drag в writing-режиме / ошибке записи (2d) |
| `Fx_NoAdjustableParameters` | `No adjustable parameters.` | пустой список builtin-параметров `ParamRow` (как сейчас; external пустой список — `Auto_FxParamsEmpty`) |
| `Main_UndoDone` / `Main_RedoDone` | — | статусы undo/redo (как сейчас) |

### 5.3 Бюджеты вёрстки (unit-тест «RU strings stay within fixed-slot budgets» — дополнить)

- Чипы-бейджи `AUTO`/`WR` на стрипе/лейне: ширина слота 24–34 px при `uiSemiBold(8)` — RU
  `АВТО`/`ЗАП` проверить `textWidth(font, tr(key)) + 8 <= 34` (и для `uiSemiBold(10)` подпись
  лейна ≤ 112 px вместе с `TRK n`/`Мастер`/`Пара`).
- Чипы параметров лейна (`uiMedium(11)`, высота 18): ширина = текст + 16; бюджеты:
  трек ≤ 84 px, пара ≤ 88 px, мастер ≤ 116 px (EN `Master Vol` и RU `Мастер панорама` — худшие).
  **2d:** FX-чип = текст + 16 + 10 (шеврон) ≤ 48 px; при нехватке ширины чип скрывается
  (`< text + 8`), а не обрезается.
- **2d, строки FX-окна:** бейдж `AUTO`/`WR` — `uiSemiBold(8)`, 24–34×14 px (те же бюджеты
  `Auto_Badge`/`Auto_BadgeWrite`); label 150 px (`uiRegular(12)`); readout external-строки 88 px
  (`uiRegular(11)`, обрезка `…`, fallback-значение `0.37` — 2 знака); строка external 28 px,
  правый header — чипы видов `Auto_FxViewEditor` (≤ 84 px) и `Auto_FxViewAutomation` (≤ 100 px)
  при `uiMedium(11)`; FX-окно min 840 px сохраняет правую зону ≥ ~532 px.
- **2d, лейн/поповер:** gutter 2-я строка `FX <param>` (`uiMedium(9)`, ≤ 106 px, обрезка `…`;
  движковое имя не под RU-бюджет); поповер 280 px (220–320), заголовок/empty ≤ 264 px
  (`Auto_FxPickerTitle` `uiSemiBold(10)`, `Auto_FxPickerEmpty`/`Auto_FxParamsEmpty`
  `uiRegular(11)`); строки/группы — движковые имена (обрезка).
- Комбобоксы режима/snap: слот 84 px, содержимое ≤ 84 − 20 (шеврон) = 64 px; RU `Фиксация` —
  проверить.
- Тултипы (`uiRegular(12)`): ≤ 360 px (проверить `Auto_BadgeTip`, `Auto_ModeTip`, `Auto_SnapTip`,
  `Auto_OrphanIgnored`, `Auto_EmptyLane`, `Auto_RecordingLock`, `Auto_NotPlayingHint`);
  `Auto_LaneHint` — ≤ 720 px (две строки, как guidance); **2d:** `Auto_FxChipTip`,
  `Auto_FxRowAutoTip`, `Auto_FxRowWriteTip`, `Auto_MasterPluginNoWrite` — ≤ 360 px.
- Строка статуса — 22 px по высоте (`uiRegular(12)`), как сейчас.
- Гарды: `python3 tools/check_ui_ascii.py src --i18n` → `ui-ascii: OK` / `ui-i18n: OK`.

---

## 6. Критерии приёмки (UX)

| # | Критерий | FR |
|---|---|---|
| 1 | Лейн открывается бейджем `AUTO` на стрипе трека/мастера и закрывается `×`; живёт **только под выбранным треком**, переезжает при смене выделения; master-лейн — последней строкой стека; оба открываются одновременно | FR-AUT-6 |
| 2 | Открытие/закрытие лейна не меняет высоту трек-лейнов (пресеты compact 56 / normal 72 / large 96), геометрию клипов, `laneIndexAtY`-хит-тесты; при нехватке места появляется/удлиняется вертикальный скролл; `autolane` без флагов побитово равен `computeLaneRects` (unit-тест) | FR-AUT-6 |
| 3 | Заголовок лейна: параметр (`Vol`/`Pan`; `Master Vol`/`Master Pan`; `Pair Vol`/`Pair Pan`; трек/мастер + `FX ▾` — §2.6), селектор режима `Read/Touch/Latch/Write`, селектор snap `Off/0.1 s/0.25 s/1 s`, `×`; режим — **один на трек** (Vol и Pan и track-plugin делят `Track::automationMode`), у мастера свой; смена режима не удаляет точки, пишется в Edit, undo — одна транзакция | FR-AUT-3 |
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
| 15 | Вне scope FR-AUT-8 (v1 plugin-параметров): клип-плагины и инструменты, отдельный trim-режим, MIDI-learn, темпо-кривые, автоматизация лимитера; plugin-параметры эффектов трека/bus/мастера — в P2-2 (2a–2e) | FR-AUT-8 |
| 16 | Рендер с автоматизацией (offline) отличается от статического ≥ **1 дБ RMS** (окно с кривой `-12 dB` против `0 dB`); рендер учитывает кривую, master mute не запекается в кривую | FR-AUT-7 / план §3 |
| 17 | Ручной чек-лист [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md) пройден; GUI-визуал — ручной (GUI-компоненты в тест-бинари не входят), чистая логика (`autolane`, конвертер, форматеры) — unit | Политика студии |
| 18 | **2d, FX-чип и поповер (§2.6):** трек/master-лейн имеют чипы `[Vol][Pan][FX ▾]` / `[Master Vol][Master Pan][FX ▾]` (pair — нет); поповер 280×≤320 с заголовком, группами плагинов (builtin имя / external `vendor / name` + ` (k)` при дублях), строками 24 px, галочкой активного, скроллом и empty-state; выбор делает plugin-параметр активным, сбрасывает точку, **режим не меняется**; чипы Vol/Pan↔FX переключаются; цель сериализуется в `ui.automation*FxTarget`, не резолвится → fallback `Vol` без порчи ключей | FR-AUT-8 |
| 19 | **2d, plugin-лейн:** ось normalized `0..1` линейна (без fader-law/pan-меток; сетка 0/0.5/1 без подписей); gutter 2 строки (`AUTO/WR TRK n` / `FX <param>`); add/drag/Delete/ручка/Linear/Clear — как §3.4 через plugin-target, значения clamp `0..1`, одно действие = одна undo; readout — движковый `valueToString` (fallback `0.37`), кэш не в `paint()`; orphan/empty/busy/запись — существующие состояния; `isRecording()` точки не блокирует | FR-AUT-5, FR-AUT-6, FR-AUT-8 |
| 20 | **2d, master-plugin:** кривая редактируется/читается; селектор режима всегда disabled с тултипом `Auto_MasterPluginNoWrite`; `WR` не показывается; режим мастера (volume/pan) и `Track::automationMode` не трогаются; write не инициируется | FR-AUT-8 |
| 21 | **2d, FX-строки:** builtin `ParamRow` (54 px, 150 label, Reset) получает бейдж `AUTO`/`WR` 24–34×14 (armed при кривой/открытом лейне; WR при записи); drag слайдера трека в play + режим ≠ Read пишет пасс через `begin/update/endPluginAutomationWrite` (одна undo `Automation pass`, один save; ошибка → EN/`Auto_WriteFailed`), иначе статика (+`Auto_NotPlayingHint`); external получает чипы вида `Editor`/`Automation`, нативный редактор сохраняется (hide, не destroy), строки 28 px (бейдж, label 150, slider 0..1, readout 88, тултип `paramID`) и `Auto_FxParamsEmpty`; clip/instrument/bypassed/protected/missing — без AUTO | FR-AUT-8 |
| 22 | **2d, микшер:** бейдж `AUTO`/`WR` min 24 px (никаких 16–23), скрыт на стрипах < 54 px (и когда 24 px не помещаются с `B ≥ 12`/`FX ≥ 14`); `armed` при открытом лейне/mode ≠ Read/наличии plugin-кривой; `WR` при записи volume/pan или plugin-параметра трека; клик — прежний | FR-AUT-6, FR-AUT-8 |
| 23 | **2d, i18n:** 10 новых ключей §5.1 #40–#49 (EN ASCII, RU в `UiTranslationsRu.cpp`), существующие 39 не переименованы; RU укладывается в §5.3; `check_ui_ascii --i18n` OK | P0.5 |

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
| 8 | Лейн для return/шин-треков | Вне P2; бейджа/лейна на return-стрипе нет. **2d:** return/bus-трек, выбранный как трек, показывает свои plugin-параметры в обычном трек-лейне (§2.6) |
| 9 | Undo пасса в `Write` откатывает и авто-переключение `write → latch` (движок кладёт смену режима в текущую транзакцию) | **Принять** как поведение движка; задокументировать в `USAGE`, в `MANUAL_TEST_P2` — ожидаемое |
| 10 | Закрытие лейна при режиме ≠ `Read`: оставить armed или сбросить в `Read` | **Оставить armed** (FR-AUT-3: режим — состояние сессии, сохраняется с Edit); бейдж стрипа акцентный, тултип показывает режим |
| 11 | Точки кривой на запись во время `Write` с пустой кривой: движок не делает punch-in на play-start | **Принять**: запись с первого движения (как Touch), затем → Latch; подсказка в `USAGE` |
| 12 | Snap к границам клипов/маркеров (edge-snap как у клипов) | Вне P2; только сетка времени (§3.5) |
| 13 | **2d:** как хранить выбранный plugin-параметр | **`ui.automation*Param=fx` + отдельные строковые ключи `ui.automation*FxTarget`** (`builtin:<typeId>:<index>:<paramId>` / `external:<vendor>:<name>:<ordinal>:<paramId>`, percent-encoding); трек не хранится (лейн следует за выбранным треком); неразрешимая цель → fallback `Vol`, ключи не перезаписываются (§2.6) |
| 14 | **2d:** где у external-плагина показывать нормализованные строки, не сломав нативный редактор | **View-чипы `Editor` / `Automation` в right header**; редактор скрывается (`setVisible(false)`), не уничтожается и не сжимается; по умолчанию `Editor` при доступном редакторе, иначе `Automation` (§4.7.3) |
| 15 | **2d:** формат readout при отсутствии движкового текста | **Normalized с 2 знаками** (`0.37`, точка-разделитель, clamp `0..1`); при наличии — движковый `valueToString(native)` как есть (единицы плагина); кэш вне `paint()` (§2.6) |
| 16 | **2d:** порядок/overflow FX-чипа в заголовке | **`[Vol][Pan][FX ▾]`** / `[Master Vol][Master Pan][FX ▾]`; чипы раскладываются справа налево `FX → Pan → Vol`, чип скрывается, если не помещается текст (+8 px padding), левее gutter+4 не заходят; pair — без FX |
| 17 | **2d:** write и режим master-plugin | **Запись запрещена всегда** (P2-2b); `WR` не показывается; селектор режима в master-plugin лейне disabled + `Auto_MasterPluginNoWrite`; режим мастера (volume/pan) не меняется; drag в строках — только статический setter + подсказка/тултип |
| 18 | **2d:** порог бейджа `AUTO` в микшере | **min 24 px** (бейджи 16–23 px не рисуются), скрыт на стрипах **< 54 px** (`autoBadgeMinStripWidth = 24 + 2 + 12 + 2 + 14 = 54`, §2.3/§8; на 54–61 px бейдж виден); `B`/`FX` сохраняют минимумы |

---

## 8. Пакеты P2-1 и статусы

| Пакет | Содержание | Статус |
|---|---|---|
| **P2-1a** — ядро: модель и Session API | track volume/pan, master volume/pan, одна кривая linked-pair (generic API, legacy-обёртки); конвертер `AutomationMap.h` + unit-тесты; master mute wins (limiter zeroing; FR-LIM-5 note); static setter guards + `MixRecipeApply` pre-pass; orphan-скан и предупреждение при open; undo/redo fix | **доставлено merge `f95bbd2`** (`feat/p2-1a-automation-core`: `8e5cad0` + фикс `b8fd611`; дельта-ревью `approve with comments` на `b8fd611`, блокеров/мажоров нет; гейт 2 на `b8fd611` Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`; unit 230 / 84 016). Режимы и write-on-move в 1a **не входят** (1b); точечный CRUD API («add/move/delete point») — 1b/1d; `MixRecipe` v4 — 1c. В установленную сборку `5bec73a` пока не входит (install нового билда — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance). Детали — `EPIC9_GAPS.md` §5.4z |
| **P2-1c** — рецепт v4 | `panAutomation[]` `{trackIndex, points[{time,pan,curve}]}`, `masterAutomation {volume,pan}` (пустой `{}` отвергается; отсутствующий подобъект — не трогать), `pairAutomation[]` `{pairId, optional?, volume?, pan?}`; v4-поля в `<4` отвергаются; минимальный writer (v1–v3 байт-в-байт); дубли `automation[]`/`panAutomation[]`/`pairAutomation[]` запрещены (`automation[]` — ужесточение и для v1–v3); capture — пара один раз в `pairAutomation[]` (`optional:true`); apply — `panAutomation` участника пары и member `automation[]` + pair `volume` — ошибка; unknown `pairId`: optional → warning/skip; cheap P2-1a fixes; unit 231 / 84 201, `mix recipe v4:*` 2/2 (196), `automation:*` 12/12 (472) | **доставлено merge `08f37c4`** (`feat/p2-1c-recipe-v4`: `85f0e63` от `f7e73a7`; ревью `approve with comments`; гейт 2 на `85f0e63` Release 12/12 `363.30 s` + ASan 12/12 `415.24 s`); входит в установленную сборку `f52f156` (`51fd6e04…`/dmg `3335bcd6…`, devops 2026-12-21, installed — awaiting owner acceptance) (install нового — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance) |
| **P2-1b** — режимы + write-on-move | режимы `read/touch/latch/write` на цель (`Track::automationMode`; volume и pan трека делят один; у мастера свой; persist в Edit); запись громкости/панорамы трека, мастера (пары — 1d/FR-MX-4) из микшера (drag + колесо); пасс = одна undo `Automation pass`; punch-out touch/latch/write (`write → latch`: трек — движок, мастер — только если реально писал); read+play+кривая — trim (volume трека) / обобщённый offset-жест (pan трека, master volume/pan, от точки нажатия); `isRecording()` guard; pair refusal; WR-бейдж `Auto_BadgeWrite`; ключи `Auto_NotPlayingHint`, `Auto_WriteFailed`, `Auto_PassRecorded`; offline render resume; `persist=false`; одна undo `Automation mode`. **Live-область пасса и селектор режима в лейне — 1d** | **доставлено merge `1fdc21e`** (`feat/p2-1b-modes-write`: `110f773` + фикс `5e77759` от `03f9712`; дельта-ревью `approve with comments` на `5e77759`; гейт 2 на `5e77759` Release 12/12 `371.60 s` + ASan 12/12 `421.95 s`); unit 233 / 84 450, `automation:*` 20/20 (737); входит в установленную сборку `f52f156` (`51fd6e04…`/dmg `3335bcd6…`, devops 2026-12-21, installed — awaiting owner acceptance) |
| **P2-1d** — лейн и точки (UI) | `AutomationLaneLayout.h`/`AutomationSnap.h`/`AutomationLaneModel.h`, Session point API (`AutomationCurveTarget`, add/move/setCurve/delete/clear/get, `getIgnoredOrphanAutomationCount()`, `getAutomationPassStartSeconds()`), лейн в `MainComponent` (64 px + master-лейн, точки/Bézier/Linear/Clear, Vol/Pan/режимы, snap/Alt, live-пасс `WR`, orphan hint, `EditActionLock` `"automation"` 6→7, busy scrim, `isRecording()` guard, pair-лейн через pair API без режима/live), `MixerPanel` `AUTO`/`WR`-бейджи, все 39 ключей `Auto_*`, RU-бюджеты unit; unit 241 / 183 835, `automation:*` 24/24 (1006), регресс 75/75 (2702); fix `553e40c` — M1/M2 (engine-parity 75 assertions, `layoutTrackFxRow`), minors | **доставлено merge `f52f156`** (`feat/p2-1d-lane-ui`: `ef80e71` + фикс `553e40c` от `689e42c`; дельта-ревью `approve with comments` на `553e40c`; гейт 2 на `553e40c` Release 12/12 `370.91 s` + ASan 12/12 `427.92 s`); **P2-1 (1a–1d) в `main`**; dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance; входит в установленную сборку `f52f156` (`51fd6e04…`/dmg `3335bcd6…`, devops 2026-12-21, installed — awaiting owner acceptance) |
| **P2-2a** — plugin parameter automation core | `PluginParameterMap.h` (normalized↔native через `NormalisableRange`, `validatePoints`, max 10 000 points); `PluginParameterTarget`/`PluginParameterInfo`; listing builtin/external эффектов на треках (вкл. return/bus) и мастере (protected `VolumeAndPan`/`LevelMeter`/`rrsMonitorLimiter`/`rrsLoudnessMeter`, инструменты/clip-плагины исключены); `get/set/clearPluginParameterAutomation` (normalized 0..1; undo `Plugin parameter automation`/`Clear plugin parameter automation`; `persist=false`; `bypass=false`); plugin-kind point CRUD; static guards; orphan; render ≥ 1 дБ RMS (~8.5/8.5/9.54 dB); scope v1 — эффекты, clip-плагины/инструменты вне; unit 243 / 183 904, `automation:*` 29/29 (1450), регресс 100/100 (4846) | **доставлено merge `a666dee`** (`feat/p2-2a-plugin-automation-core`: `0ee88b9` + test fixes `dcb3063`/`2b07f75`; ревью `approve with comments` на `0ee88b9`; гейт 2 на `2b07f75` Release 12/12 `375.97 s` + ASan 12/12 `434.23 s`); в установленную `f52f156` не входит; **2b** write-on-move (`8ea56b9`) → **2c** рецепт v5 (`56ca1ba`) → **2d** UI lane picker/FX ParamRow (`4735bd4`) → **2e** — этот docs-пакет |
| **P2-2d** — UI lane picker / FX ParamRow + бейджи `AUTO`/`WR` | FX-чип `FX ▾` + поповер выбора plugin-параметра в трек/master-лейне (не pair), serialized target keys (`ui.automationFxTarget`/`ui.automationMasterFxTarget`), fallback `Vol`; plugin-ось normalized `0..1`, точки/жесты/undo через plugin-kind, readout `formatPluginParameterValue`+кэш/fallback `0.37`; master-plugin — кривые/точки можно, mode disabled + `Auto_MasterPluginNoWrite`, без `WR`; builtin `ParamRow` (54 px) — бейдж `AUTO`/`WR` + write-on-move drag (отказ не проваливается в static, B1); external — view-чипы `Editor`/`Automation`, строки 28 px (бейдж, label 150, slider 0..1, readout 88), нативный редактор сохраняется (hide, не destroy); микшер — `AUTO` min 24 px / скрыт < 54 px (`autoBadgeMinStripWidth=54`), armed при plugin-кривой, `WR` при plugin-записи; 10 новых ключей `Auto_*` (#40–#49, всего 49); `EditActionLock` busy scrim; clip/instrument/pair/узкие стрипы/orphan — ограничения v1 | **доставлено merge `4735bd4`** (`feat/p2-2d-plugin-ui` от `e5ec6f4`: `added2b` + `a727faf` + `e9cd17a` + `e9184eb`; 1-й раунд ревью `changes requested` на `a727faf` (B1, M1 54 px, миноры) → фикс `e9cd17a` → дельта `approve with comments` → фикс теста `e9184eb`; гейт 2 на `e9184eb` (105): Release 12/12 `387.21 s` + ASan 12/12 `448.98 s`; unit 245 / 185 437, `automation:*` 37/37 (2 032), `fx panel*` 2/2 (174), `automation fx picker:*` 1/1 (41), `mix recipe v5:*` 5/5 (368), `plugin transfer*` 13/13 (462)); в установленную `f52f156` не входит; ручная приёмка — `MANUAL_TEST_P2.md` `[2-2d]`; **P2-2a–2d доставлены, 2e — docs-пакет**; попутные фиксы — §8.1 |
| **P2-1e** — верификация и приёмка | integration: рендер с автоматизацией ≥ 1 дБ RMS, reopen/relocation, orphan curve, undo пасса, master mute при master-volume кривой (часть уже в 1a-тестах); синхронизация доков (`USAGE_RU`/`USAGE`, `STUDIO_SPEC` §3.12 статусы, `EPIC9_GAPS` §5.5); прохождение [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md); ревью `code-reviewer` | после 1b/1d |

### 8.1 P2-2d — реализовано (merge `4735bd4`); ручные проверки — `MANUAL_TEST_P2.md` `[2-2d]`

**Что вошло (реализовано merge `4735bd4`; файлы/типы — фактические):**
- `src/ui/AutomationLaneLayout.h` — `HeaderPart::fxChip`, `HeaderMetrics::fxChipWidth`, раскладка
  3 чипов (`[Vol][Pan][FX ▾]`) и хит-зона; линейная ось plugin-параметра (normalized `0..1`) в
  `valueToAxisPosition`/`yForValue`/`valueForY`, сетка 0/0.5/1 без подписей.
- `src/ui/AutomationLaneModel.h` — plugin-состояние лейна (активный plugin-target, 2-строчная
  подпись gutter, доступность/disabled, persist `ui.automation*Param=fx` +
  `ui.automation*FxTarget`, сериализация/парсинг/резолв цели, fallback, readout-форматтер с кэшем /
  fallback `0.37`); pure-хелперы и unit-тесты (бюджеты RU, сериализация, fallback, layout).
- `src/ui/MainComponent.{h,cpp}` — FX-чип и поповер выбора (overlay-child, группы/строки/скролл/
  Esc/внешний клик/клавиатура), переключение активного параметра без смены режима, plugin-лейн
  (кривая/точки/жесты/undo через plugin-target, live-пасс `WR`, orphan, busy scrim, `isRecording`),
  кэш readout не в `paint()`, общий хелпер «открыть лейн на plugin-параметре» для FX-окна.
- `src/ui/FxPanel.{h,cpp}` / `src/ui/FxWindowModel.h` — бейдж `AUTO`/`WR` в `ParamRow` (54 px
  сохранён), write-on-move drag (begin/update/end) для трека, master — только статика + подсказка/
  тултип; external: view-чипы `Editor`/`Automation` в right header, сохранение нативного редактора
  (hide/show, без destroy), строки 28 px (badge, label, slider, readout), `Auto_FxParamsEmpty`,
  clip/instrument/bypassed/missing — без AUTO.
- `src/ui/MixerLayout.h` / `MixerPanel.cpp` — `autoBadgeMinWidth = 24`, скрытие при стрипе < 54 px
  (и когда 24 px не помещаются с `B`/`FX` минимумами), `armed` с plugin-кривой, `WR` с
  `isPluginParameterAutomationRecording` любого plugin-параметра трека.
- `src/ui/UiText.h` / `UiTranslationsRu.cpp` — 10 ключей §5.1 #40–#49 (EN ASCII; RU в
  `UiTranslationsRu.cpp`), unit-тест бюджетов §5.3; существующие 39 ключей не трогать.

**Ручные проверки — перенесены в [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md) `[2-2d]` (P2-2e; ниже — ориентир из спеки):**
- [ ] Трек-лейн: `[Vol][Pan][FX ▾]`; клик по FX — поповер (группы builtin/external, отметка,
      скролл, Esc/клик вне, пустое состояние); выбор → plugin-параметр активен, `Vol`/`Pan` off,
      выбранная точка сброшена, режим не изменился; переключение обратно на `Vol`/`Pan`; повторное
      открытие поповера; узкая ширина (чип скрывается, контролы не залезают на gutter).
- [ ] Plugin-лейн: ось 0..1 линейна, сетка 0/0.5/1 без подписей; gutter `AUTO TRK n` / `FX <param>`;
      add/drag/Delete/ручка Безье/Linear/Clear — по одной undo; Shift/Esc/snap; `Auto_PointReadout`
      с движковым текстом и fallback `0.37`; empty/orphan/busy scrim; при `isRecording()` точки
      редактируются, запись отклоняется.
- [ ] Master-plugin: лейн открывается (master-лейн), кривая редактируется; селектор режима
      disabled + `Auto_MasterPluginNoWrite`; `WR` не появляется; режим мастера (volume/pan) не
      меняется.
- [ ] Write-on-move из FX-окна: builtin `ParamRow` — `AUTO`/`WR`, drag при play в `Touch`/`Latch`/
      `Write` пишет пасс (один undo на проход, `WR`, live-кривая), `Read`/стоп — статика +
      `Auto_NotPlayingHint`; ошибка → `Auto_WriteFailed`/EN. Master-plugin — только статика, тултип/
      подсказка `Auto_MasterPluginNoWrite`, `WR` нет.
- [ ] External: чипы `Editor`/`Automation`; переключение туда-обратно не пересоздаёт редактор;
      строки 28 px (label/slider/readout/AUTO/WR), пустой каталог → `Auto_FxParamsEmpty`;
      clip-источник без AUTO/второго вида; instrument/missing/bypassed без AUTO.
- [ ] Микшер: бейдж скрыт на стрипах < 54 px и не рисуется 16–23 px; `B`/`FX` не сжаты ниже
      минимумов; armed при plugin-кривой; `WR` при записи plugin-параметра трека; клик открывает
      лейн (текущий параметр/fallback `Vol`).
- [ ] Persistence/fallback: выбор plugin-цели переживает перезапуск (настройки приложения);
      удаление/отключение плагина → лейн на `Vol`, ключи не перезаписаны; возврат плагина →
      цель снова резолвится; RU-строки влезают в слоты (§5.3), EN ASCII.

**Ограничения v1 (явно):**
1. **Clip-плагины и инструменты** не автоматизируются и не листятся; для Clip-источника в FX-окне
   нет `AUTO`, view `Automation` и записи (только нативный редактор/карточки, как сейчас).
2. **Master-plugin:** запись/`WR` запрещены (P2-2b); лейн — просмотр/правка точек/read/recipe;
   селектор режима disabled; `Track::automationMode` и режим мастера (volume/pan) не меняются.
3. **Pair:** в pair-лейне нет FX-чипа; pair API — только volume/pan; plugin-кривые — per-track
   (участник linked-pair пишет/редактирует свой plugin-параметр в своём трек-лейне).
4. **Ширина/узкие стрипы:** FX-чип и обычные чипы могут скрываться в очень узком заголовке
   (порог `< текст + 8`), gutter не перекрывается; бейдж `AUTO` микшера скрыт на стрипах
   < 54 px (`autoBadgeMinStripWidth = 24 + 2 + 12 + 2 + 14 = 54`; на 54–61 px бейдж виден);
   бейджи 16–23 px не рисуются; отсутствие бейджа = нет точки входа с этого стрипа (лейн открывается из
   другого места/широкого окна).
5. **Orphan/fallback:** неразрешимая сохранённая цель (`ui.automation*Param=fx`) → эффективный
   `Vol` без перезаписи ключей и без тоста; осиротевшие кривые в `.tracktionedit` — существующий
   `Auto_OrphanIgnored` при открытии и `Auto_OrphanLane` в лейне; неактивные/bypassed/дубли/
   защищённые (`VolumeAndPan`/`LevelMeter`/`rrsMonitorLimiter`/`rrsLoudnessMeter`)/инструменты/
   missing в список не попадают.
6. **Ось/readout:** plugin-ось только normalized `0..1` без числовых подписей (единицы — только в
   движковом `valueToString`/readout); fallback при отсутствии текста — `0.00`…`1.00` (2 знака);
   readout кэшируется, в `paint()` движок не опрашивается.
7. **Вне v1:** отдельный режим/лейн для pair-plugin, мультивыделение/копирование точек, MIDI-learn,
   темпо-кривые, лимитер/monitoring-path, редактирование `MixRecipe` из UI (рецепт v5 — P2-2c,
   без нового GUI-счётчика).

**Попутно с 2d (сделано в `4735bd4`: no-op, ε-сравнение, external identity trim/ignore-case, проверка
`ExternalPluginParameterUndoAction::perform`, guard `!isRendering()`, throttle 300 мс, инвалидация
lane-кэша после сцены; тесты — B1 70 assertions, picker 41):** no-op `set/clearPluginParameterAutomation` (пустая/равная кривая) без undo/save;
ε-сравнение в статическом plugin-setter'е; case/trim-независимая идентичность external-плагина
(vendor/name, как в recipe v5) и проверка результата `ExternalPluginParameterUndoAction::perform`;
двойной toast/status при остановке во время write-жеста; guard `!isRendering()` в begin/update/
finish; `automationCacheDirty` после смены сцены, меняющей только автоматизацию. Визуальных
изменений относительно этой спеки нет — только корректность/консистентность.

### 8.2 P2-1d UX fix + linked-pair fader trim (0.1.6, merge `8b836d4`) — отклонения от спеки

**Статус:** доставлено в `main` (merge `8b836d4`, 2026-12-27; ветка `fix/automation-lane-ux` от
`main` `bf29413`: `53f274e` + `0dce37b` + `44ef266`; 10 файлов, +1480/−165; ревью раунд 1
`changes requested` → дельта `approve`; гейт ASan на `44ef266`: `ctest` 12/12 `612.06 s`,
unit 318 / 278 962, `automation:*` 44/44 (2423); в установленной 0.1.5 фикса нет — нужна
сборка 0.1.6). Ручные проверки — `MANUAL_TEST_P2.md` §3d `[2-1d]`.

**Отклонения/дополнения к спеке (факт по коду, ревью):**
1. **Baseline + pill в пустом лейне:** спека рисовала только `Auto_EmptyLane`; теперь в пустом
   лейне (нет точек) рисуется **пунктирная baseline текущего статического уровня** и
   pill-значение (track/master/pair/plugin); значение — из кэша
   `refreshAutomationLaneCaches`, кэш инвалидируется change-сообщениями; при `busy`/render
   lock или отсутствующей цели baseline не показывается; `Auto_EmptyLane` сохранён.
2. **Hover-readout:** в спеке readout только в статусе при drag/выборе; теперь под курсором
   над полосой — тултип `время  значение` (кэш, пересчёт при смене `Shift`/`Alt` без движения
   мыши, кламп по ширине band, `mouseExit` чистит). Новых i18n-ключей нет (49 `Auto_*`).
3. **Общий hit-test:** единый `autolane::hitTestCurveBand`/`automationCurveHitAt` (приоритет
   точка → ручка → полоса) для hover/mousedown/double-click/tooltip; на mouse-down выбор
   фиксируется до клика (`selectedBefore`) — ручка Безье реально берётся мышью; чистый
   `decideCurveBandMouseDown` в `AutomationLaneLayout.h`. **Курсоры из §3.3 по-прежнему не
   реализованы** (lane cursor не меняется).
4. **Value snap (в спеке было «значение не снапится»):** volume 0.5 дБ (`Shift` 0.1 дБ), pan
   0.05 (`Shift` 0.01), normalized 0.01 (`Shift` 0.001); магнит к baseline ±2 px; `Alt`
   отключает сетку времени, снап значения и магнит; чисто горизонтальный drag значение не
   меняет; `Shift`-драг — смещение указателя ×0.1 (в спеке было ×0.25).
5. **1 точка — без ручки Безье** (по правилу движка: нет правого соседа, линия ровная).
6. **Pair offset-жест (FR-MX-4 partial):** Read+play drag фейдера/пана/колесо участника пары
   с кривой тримит кривую пары in-place от базы (`pairBasePoints` + `pairRequestedDelta`),
   одна undo `Offset pair volume|pan automation`, один save; без кривой — static; отказы
   recording/rendering/открытый пасс/нет группы/нет кривой; write-on-move пары всё ещё
   запрещён.

### 8.3 P2-1d Bézier handles fix (0.1.8, merge `3b8f2a5`) — уточнения к §8.2 (два уса у выбранной точки)

**Статус:** доставлено в `main` (merge `3b8f2a5`, 2026-12-28; ветка `fix/automation-bezier-handles`
от `main` `97e0e59`: `53bac24`; 6 файлов, +691/−58; ревью `code-reviewer` —
`approve with comments`, блокеров/мажоров нет; Mac fast-set 3/3 (unit 323 / 280 851); Linux 105
Release `ctest` 12/12 `501.98 s`, ASan 12/12 `635.41 s`, `automation:*` 45/2480, `add_test=12`;
`check_ui_ascii.py src --i18n` OK). Баг владельца на 0.1.7: у выбранной точки был один ус, а у
правой точки кривую изменить было нельзя.

**Отклонения/уточнения к спеке (факт по коду):**
1. **Два уса у выбранной точки:** interior-точка показывает **in-ус** (правит `curve`
   **предыдущей** точки, сегмент слева) и **out-ус** (правит собственную `curve`, сегмент
   справа); **first** — только out, **last** — только in, **1 точка** — усов нет.
   `ShapeHandleSide {incoming, outgoing}`, `shapeHandleCurvePointIndex`/`shapeHandleReferences`.
2. **Синхронность усов (ограничение движка):** Tracktion `AutomationCurve` хранит **один**
   скаляр `curve` (−1…+1) на точку (форма сегмента к следующей точке). Поэтому out-ус левой
   точки и in-ус правой — один и тот же скаляр, оба ромба синхронны; независимых in/out-касательных
   движок не хранит.
3. **Позиция усов:** движковый `getBezierHandle` соответствующего сегмента
   (`shapeHandleAxis`/`shapeHandlePixelForSelection`); ближайший из in/out определяется
   `shapeHandleHitInfoAxis`; hit-приоритет точка → ус → полоса общий для hover/mouse-down/
   double-click/cursor/tooltip (`hitTestCurveBand`/`decideCurveBandMouseDown` несут
   `shapeSelectedPoint`/`shapeSide`). Tie-break при совпадении позиций in/out — всегда incoming
   (incoming перебирается первым, строгое `<` по расстоянию).
4. **Drag:** `curveForShapeHandleDrag` — in правит `curve` предыдущей точки, out — своей; знак/
   масштаб/клэмп как раньше (50 px = 1.0, −1…+1); preview синхронен с кривой; **одна undo
   `Curve shape`**; `Esc`/клик-вне/смена выделения/lane switch чистят drag-state.
5. **Double-click:** по **любому** усу = `Linear` (owner = точка-владелец сегмента: для in-уса —
   предыдущая).
6. **Pair/plugin/master лейны** идут общим путём (та же логика усов); новых i18n-ключей нет
   (используется `Auto_ShapeHandleTip`).
