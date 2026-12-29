# Ручное тестирование P2: автоматизация громкости и панорамы (лейн, режимы, write-on-move)

Практический чек-лист ручной приёмки **пакета P2** (`PLAN_STUDIO_LEVEL.md` §3, P2-1;
контракт — [`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.12 FR-AUT-1…8; UX-спека —
[`UX_AUTOMATION.md`](UX_AUTOMATION.md)): лейн автоматизации под выбранным треком и master-лейн,
точки/кривая/Безье, zoom/snap, режимы `read/touch/latch/write`, write-on-move из микшера
(трек, мастер, linked-pair), undo «одна транзакция на действие/проезд», persistence в
`.tracktionedit`, рендер с автоматизацией, master mute при master-volume кривой, orphan curve.

Основа: `src/ui/AutomationLaneLayout.h` (plan), `src/ui/TrackLaneLayout.h`,
`src/ui/TimelineViewState.h`, `src/ui/MixerPanel.{h,cpp}`, `src/ui/MainComponent.{h,cpp}`,
`src/studio/Session.{h,cpp}`, `src/ui/EditActionLock.h`, `src/ui/UiText.h`,
`EPIC9_GAPS.md` §5.5.

**Статус пакетов (2026-12-22):**

| Пакет | Содержание | Статус |
|---|---|---|
| **P2-1a** | ядро/Session API: track volume + pan, master volume/pan, одна кривая linked-pair, конвертер, master mute wins, orphan-скан, static setter guards, undo/redo fix | **доставлено merge `f95bbd2`** (ветка `feat/p2-1a-automation-core` от `main` `2c21da3`: `8e5cad0` + фикс `b8fd611`; дельта-ревью `approve with comments` на `b8fd611`; гейт 2 на `b8fd611` Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`). Режимы, write-on-move и точечный CRUD в 1a **не входят**; в установленную сборку `5bec73a` 1a пока не входит — install нового билда dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance |
| **P2-1c** | рецепт v4 (`panAutomation[]`, `masterAutomation`, `pairAutomation[]`, pair по `pairId`); дубли запрещены; capture пары — один раз; cheap P2-1a fixes | **доставлено merge `08f37c4`** (ветка `feat/p2-1c-recipe-v4` от `main` `f7e73a7`: `85f0e63`; ревью `approve with comments`; гейт 2 на `85f0e63` Release 12/12 `363.30 s` + ASan 12/12 `415.24 s`; unit 231 / 84 201, `mix recipe v4:*` 2/2 (196), `automation:*` 12/12 (472)); входит в установленную сборку `f52f156` (`51fd6e04…`/dmg `3335bcd6…`, devops 2026-12-21, installed — awaiting owner acceptance) — install нового dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance |
| **P2-1b** | режимы `read/touch/latch/write` (per-track) + write-on-move + `WR`, пасс = одна транзакция `Automation pass`, punch-out, read-trim/offset-жесты, `isRecording` guard, pair refusal, 4 ключа `Auto_*` | **доставлено merge `1fdc21e`** (ветка `feat/p2-1b-modes-write` от `main` `03f9712`: `110f773` + фикс `5e77759`; дельта-ревью `approve with comments` на `5e77759`; гейт 2 на `5e77759` Release 12/12 `371.60 s` + ASan 12/12 `421.95 s`; unit 233 / 84 450, `automation:*` 20/20 (737)); live-область/селекторы в лейне — 1d; входит в установленную сборку `f52f156` (`51fd6e04…`/dmg `3335bcd6…`, devops 2026-12-21, installed — awaiting owner acceptance) |
| **P2-1d** | лейн UI: 64 px + master-лейн, заголовок (Vol/Pan, режимы, snap, `×`), точки/Bézier/Linear/Clear, live-пасс `WR`, orphan hint, `AUTO`/`WR`-бейджи, `EditActionLock` `"automation"` 6→7, 39 ключей `Auto_*`, point API, pair-лейн (без режима/live — FR-MX-4); fix `553e40c` M1/M2 | **доставлено merge `f52f156`** (ветка `feat/p2-1d-lane-ui` от `main` `689e42c`: `ef80e71` + фикс `553e40c`; дельта-ревью `approve with comments` на `553e40c`; гейт 2 на `553e40c` Release 12/12 `370.91 s` + ASan 12/12 `427.92 s`); **P2-1 (1a–1d) в `main`**; входит в установленную сборку `f52f156` (`51fd6e04…`/dmg `3335bcd6…`, devops 2026-12-21, installed — awaiting owner acceptance) — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance; **приёмка — после установки новой сборки** |
| **P2-2a** | plugin parameter automation core (FR-AUT-8 фаза 2): `PluginParameterMap.h`, listing builtin/external эффектов на треках/bus/мастере, `get/set/clearPluginParameterAutomation`, plugin-kind point CRUD, static guards, orphan, render ≥ 1 дБ | **доставлено merge `a666dee`** (ветка `feat/p2-2a-plugin-automation-core` от `main` `becd934`: `0ee88b9` + test fixes `dcb3063`/`2b07f75`; ревью `approve with comments` на `0ee88b9`; гейт 2 на `2b07f75` Release 12/12 `375.97 s` + ASan 12/12 `434.23 s`; unit 243 / 183 904, `automation:*` 29/29 (1450), регресс 100/100 (4846)); в установленную `f52f156` не входит |
| **P2-2c** | рецепт v5 (`pluginAutomation[]`, FR-AUT-7/8 фаза 2): `MixRecipe` v5, scope track/bus/master, builtin/external identity, 10 000 точек/1000 entries, minimal writer (v1–v4 байт-в-байт), capture, apply phase 1/2 + keep-set + отложенная проверка планового external `paramId`, сцены v5, `--apply-mix`/`MixFileModel` v1..v5 | **доставлено merge `56ca1ba`** (ветка `feat/p2-2c-recipe-v5` от `main` `11fed4f` (код-база `a666dee`): `985aac9` + фикс `1fdba0d`; ревью `approve with comments` на `985aac9` → дельта `approve with comments` на `1fdba0d`; гейт 2 на `1fdba0d`: Release 12/12 `381.80 s` + ASan 12/12 `438.99 s`; unit 244 / 184 132, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `automation:*` 29/29 (1451), `plugin transfer*` 13/13 (462)); в установленную `f52f156` не входит |
| **P2-2b** | write-on-move plugin-параметров (FR-AUT-8 фаза 2): `begin/update/endPluginAutomationWrite`, `isPluginParameterAutomationRecording`, `getPluginParameterAutomationValue`; пасс = одна undo `Automation pass`, один save, пустой пасс без undo/save; трек-плагин делит `Track::automationMode`; master plugin write запрещён; touch/write punch-out, latch до stop, play-start punch-in; refusals, linked-pair member plugin write разрешён | **доставлено merge `8ea56b9`** (ветка `feat/p2-2b-plugin-write` от `main` `374a057`: `c355aee`; ревью `approve with comments` на `c355aee`; гейт 2 на `c355aee`: Release 12/12 `385.04 s` (build 132 s) + ASan 12/12 `444.56 s`; unit 244 / 184 132, `automation:*` 33/33 (1741), `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `plugin transfer*` 13/13 (462)); в установленную `f52f156` не входит |
| **P2-2d** | plugin parameter UI (FR-AUT-6/8 фаза 2): FX-чип `FX ▾`/поповер, plugin-лейн (ось 0..1, gutter 2-строк., readout), master-plugin без write, builtin `ParamRow` `AUTO`/`WR` + write-on-move drag, external `Editor`/`Automation` + строки 28 px, микшер `AUTO` 24/54, 10 ключей (#40–#49, всего 49) | **доставлено merge `4735bd4`** (ветка `feat/p2-2d-plugin-ui` от `main` `e5ec6f4`: `added2b` + `a727faf` + `e9cd17a` + `e9184eb`; ревью 1-й раунд `changes requested` на `a727faf` (B1, M1 54 px, миноры) → фикс `e9cd17a` → дельта `approve with comments` → фикс теста `e9184eb`; гейт 2 на `e9184eb` (105): Release 12/12 `387.21 s` + ASan 12/12 `448.98 s`; unit 245 / 185 437, `automation:*` 37/37 (2 032), `fx panel*` 2/2 (174), `automation fx picker:*` 1/1 (41), `mix recipe v5:*` 5/5 (368), `plugin transfer*` 13/13 (462); Mac fast-set 3/3, `--i18n` OK, `add_test=12`); в установленную `f52f156` не входит |
| **P2-2e** | docs-пакет: синхронизация `UX_AUTOMATION`/`MANUAL_TEST_P2`/`USAGE*`/`MIXING_GUIDE`/`STUDIO_SPEC`/`EPIC9_GAPS`/`HANDOFF*`/`PLAN_STUDIO_LEVEL`/`DEVELOPMENT` с P2-2a–2d; gate policy | **этот пакет** (P2-2e; код не меняется) |
| **P2-1e** | верификация/добор тестов: рендер ≥ 1 дБ RMS (track/pair/pair-pan), reopen/relocation, master/pair orphan ghost'ы, master mute при pan-кривой, mute трека + volume curve + solo | **доставлено в коде merge `fdf16e6`** (ветка `feat/p2-1e-verification` от `main` `762f4da`: `e9672f3` + фикс `2c9a180`; только `tests/test_integration.cpp`, +655; ревью `approve with comments` на `e9672f3`; ASan-гейт на `2c9a180` 12/12 `521.51 s`; 5 новых тестов, `automation:*` 42/42 (2 273), unit 271 / 193 303) — **P2-1 (1a–1e) полностью в коде**; **ручная приёмка P2 — на установленной сборке `f52f156`** (`51fd6e04…`, dmg `3335bcd6…`, devops 2026-12-21, installed — awaiting owner acceptance; владелец ещё не принимал) или новой сборке |

Пункты чек-листа помечены пакетом `[1a]`/`[1b]`/`[1c]`/`[1d]` **по исходной разбивке UX-спеки**
(`1b` — лейн, `1c` — write-on-move, `1d` — верификация/рендер). В актуальной нумерации
`PLAN_STUDIO_LEVEL.md` §3 это соответственно **1d** (лейн UI), **1b** (режимы/write-on-move) и
**1e** (верификация); рецепт v4 — **1c**. Пока пакет не реализован, его пункты **не выполняются**
и не считаются проваленными (отметить «ожидает пакет»).

**Сборка:** **установлена сборка `f52f156` (devops, 2026-12-21)** — P2-1a–1d (lane UI, режимы,
рецепт v4) + всё ранее; бинарь **`51fd6e04…`** (32 420 704 B, `--version` 0.1.3, quarantine снят,
GUI не запускался), dmg `3335bcd6…` (15 024 934 B, mtime 2026-12-21 18:37:34 MSK, `hdiutil verify`
VALID) — **installed — awaiting owner acceptance**; rollback `…20261221T151534Z/` = прежняя
`5bec73a`. Факты — `HANDOFF_MIX_MASTERING.md` §1; **приёмка — на этой сборке** (владелец ещё не
принимал). Проверка установленного: `raw-radio-studio --version`; в бинаре должны быть символы
`AutomationLaneLayout` / `clearAutomation` (P2-1a/1b/1d) и `beginAutomationWrite` (P2-1b).

**Безопасность:** всё делать на **копиях** в `$TMPDIR/raw-radio-p2/`; оригиналы
`~/concerts/*` и релиз не трогать.
```bash
W="${TMPDIR%/}/raw-radio-p2"; mkdir -p "$W"
cp -R ~/concerts/rap-061226-nik-7 "$W/rap-p2"          # малая копия (3 трека)
cp -R ~/concerts/concert-2026-12-12 "$W/concert-p2"    # если нужен linked-pair (room_l + room_r)
SETTINGS="$HOME/Library/Application Support/raw-radio-studio/raw-radio-studio.settings"
cp "$SETTINGS" "$W/settings.backup.xml"
```

**Что нужно для ручной проверки:** копия сессии с 3+ треками (1–2 с аудиоклипами),
сессия с импортированной concert-master парой (`*_l` + `*_r`) для linked-pair, master-стрип,
микшер открыт, транспорт играет (слышен звук), достаточное окно для лейна (аранжировка ≥ 3
треков). Для рендера — существующий экспорт WAV (сессия/регион); для проверки уровня —
`ffmpeg -i out.wav -af volumedetect -f null -` или `raw-radio-studio --measure out.wav`.

---

## 0. P2-1a: ядро автоматизации — API, master mute, orphan (**delivered merge `f95bbd2`**)

**Статус:** **доставлено merge `f95bbd2`** (`merge: P2-1a automation core — track pan, master
volume/pan, linked-pair curves, master mute, orphan warning`; ветка `feat/p2-1a-automation-core`
от `2c21da3`: `8e5cad0` + фикс `b8fd611`; дельта-ревью `approve with comments` на `b8fd611`;
гейт 2 на `b8fd611`: Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`). В установленной сборке
`5bec73a` P2-1a пока нет (install нового билда — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance); эти пункты
проверяются в `main`/на сборке из `main`. UI-лейна для 1a-кривых ещё нет (1d) — кривые создаются
через Session API/тесты (`automation:*`), а не лейном.

- [ ] `[1a]` **Конвертер и API (автотесты ветки):** unit 230 / 84 016 (новые `automation map:
      volume converter extremes and round-trip (FR-AUT-2)`, `…pan…`, `…validation and
      linked-pair pan expansion (FR-AUT-1/2/5)`); integration `automation:*` **10/10 (422
      assertions)**, регресс 59/59 (2 088) / 67/67 (2 421); Mac fast-set 3/3, `--i18n` OK,
      `add_test = 12`. Покрыто: track pan/master volume/master pan round-trip, undo/redo,
      `persist=false` не пишет файл, offset, clamp, ошибки; linked pair (включая lead=второй,
      offset у краёв); `automation: pan and master curves change the render (measured >= 1 dB
      RMS)`; legacy volume/recipe/scenes зелёные.
- [ ] `[1a]` **Master mute wins:** при непустой master-volume кривой mute мастера глушит выход
      (в мониторинге и в offline render — `MonitorLimiterPlugin` `rrsMasterMuted` zeroing до
      render bypass); снятие mute возвращает звук по кривой без изменения кривой; fader gain не
      пишется как −100 dB. Fail-closed: если узел mute не создан (лимит вставок 16) —
      `setMasterMute(true)` → false, `lastError` = `Could not create the master mute node in the
      master chain.`, состояние не меняется. FR-LIM-5: без mute лимитер/0 dBFS clamp по-прежнему
      bypass в offline render.
- [ ] `[1a]` **Orphan curve:** на копии проекта с кривой для отсутствующего параметра open не
      падает; в warnings — `warning: ignored orphan automation curve for missing parameter
      '<paramID>'` (для legacy-кривой без `paramID` — по `name`, напр. `GhostLegacy`); кривая не
      удаляется и сохраняется после save. UI-ключ `Auto_OrphanIgnored`/лейн — 1d.
- [ ] `[1a]` **Static setter guards:** при непустой кривой `setTrackGainDb` / `setTrackPan` /
      `setMasterPan` не двигают точку кривой (вызывают `updateToFollowCurve` без undo/save); без
      кривой — как раньше; trim существующей кривой — только через offset (pair — в shift-
      пространстве). `MixRecipeApply`: пустой `automation[]` очищает кривую до применения
      `tracks[].gainDb` (сцена «очистить кривую + фейдер» работает).
- [ ] `[1a]` **Linked pair API:** generic `set/clear/offsetTrackAutomation` для участника пары
      отклоняется (`Track belongs to a linked pair; use the pair automation API.`); legacy
      `*TrackVolumeAutomation` участникам доступна (совместимость; per-member конфликт рецепта
      закроет v4 в 1c); pan пары — shift/balance с round-trip s∈[−1,1].
- [ ] `[1a]` **Рецепт `mix.json` v1/v2 не сломан:** старый рецепт с `automation[]` для volume
      трека применяется как раньше (регресс); новые поля (`panAutomation[]`, `masterAutomation`,
      `pairAutomation[]`) — рецепт **v4, P2-1c (доставлено `08f37c4`; см. §4a)**, в 1a их нет.

## 1. P2-1b: лейн автоматизации — открыть/закрыть, геометрия, заголовок

Подготовка: откройте `$W/rap-p2` (Open concert session... → выбрать копию).

- [ ] `[1b]` **Открыть лейн трека:** на стрипе трека в микшере — компактный бейдж **`AUTO`**
      (RU `АВТО`) в строке FX-чипов; клик → трек выбирается, под его дорожкой в аранжировке
      появляется **лейн автоматизации** (строка 64 px: заголовок 22 + полоса кривой 38), в
      заголовке слева `AUTO TRK n`, справа `[Vol][Pan] [Read ▾] [Off ▾] [×]`.
- [ ] `[1b]` **Закрыть:** клик `×` → лейн исчезает, бейдж возвращается в idle (если режим
      `Read`). Повторный клик `AUTO` — снова открыть. Клик `AUTO` на другом треке: лейн
      переезжает под выбранный трек (открыт только один трек-лейн).
- [ ] `[1b]` **Следование выделению:** при открытом лейне выберите другой трек кликом по его
      дорожке/клипу (или в микшере) — лейн **переезжает под новый выбранный трек** (высота
      строки 64 px, подпись `AUTO TRK <новый n>`). Выделение клипа не ломается.
- [ ] `[1b]` **Master-лейн:** клик `AUTO` на стрипе **Master** → внизу стека дорожек
      появляется master-лейн (`AUTO Master`, чипы `[Master Vol][Master Pan]`, свой селектор
      режима, snap, `×`). Трек-лейн и master-лейн могут быть открыты одновременно.
- [ ] `[1b]` **Пресеты высоты дорожек не ломаются:** меню высоты (compact 56 / normal 72 /
      large 96) при открытом лейне — высота трек-лейнов меняется по пресету, лейн остаётся
      64 px; клипы/фейды/trim-хит-зоны совпадают с отрисовкой.
- [ ] `[1b]` **Вертикальный скролл:** при малом окне/многих треках открытие лейна не сжимает
      дорожки — появляется/удлиняется вертикальный скроллбар; колесо над дорожками листает
      треки вместе с лейном; при открытии лейна, оказавшегося ниже видимой области, вид
      минимально докручивается, чтобы лейн был виден; хит-тесты (клик по клипу, кнопки
      arm/mute/solo/input в gutter, hover) соответствуют отрисованным прямоугольникам.
- [ ] `[1b]` **Переключение параметра:** чипы `[Vol][Pan]` (мастер — `[Master Vol][Master Pan]`,
      пара — `[Pair Vol][Pair Pan]`) переключают активный параметр лейна (подсветка активного
      чипа); кривая/точки показываются для выбранного параметра; выбор запоминается в
      настройках приложения между запусками (не в проекте).
- [ ] `[1b]` **Режим — один на трек:** выберите `Touch` в лейне `Vol` → переключитесь на `Pan`:
      селектор показывает **тот же** `Touch`; смените на `Read` в `Pan` → в `Vol` тоже `Read`;
      тултип бейджа `AUTO` показывает текущий режим. У мастера — свой режим (не зависит от
      треков). Смена режима не удаляет точки; `Cmd/Ctrl+Z` возвращает режим (одна транзакция),
      статус `Automation mode: <mode>` (RU `Режим автоматизации: <mode>`).
- [ ] `[1b]` **Закрытие при armed-режиме:** при режиме `Touch`/`Latch`/`Write` закройте лейн
      `×` — режим **не сбрасывается**, бейдж `AUTO` на стрипе остаётся акцентным, тултип
      показывает режим; клик по бейджу открывает лейн с прежним режимом.
- [ ] `[1b]` **Блокировка на рендере:** запустите экспорт/рендер и во время него откройте
      лейн — лейн и контролы disabled, поверх полосы scrim с текстом `Offline render in
      progress - editing locked` (RU перевод `Fx_BusyText`); клики по точкам/чипам не меняют
      проект; после окончания рендера лейн снова активен.

## 2. P2-1b: точки, кривая, Безье, snap, zoom/pan

- [ ] `[1b]` **Ось значения:** для `Vol` — сетка/метки `0`, `-12`, `-24`, `-40` (дБ), верх
      полосы `+6 dB`, низ — mute detent (`-inf`); для `Pan` — `R` сверху, `C` в середине, `L`
      снизу (+ пунктир ±0.5). Пустая полоса показывает подсказку `No points. Double-click to
      add one.` (RU `Точек нет. Двойной клик - добавить.`).
- [ ] `[1b]` **Добавить точку:** двойной клик по пустому месту полосы кривой → появляется
      точка в месте клика (время по x, значение по y), точка выбрана (кольцо), статус
      `Automation point added.`; контекстное меню (правый клик по пустому) → `Add point here`
      — то же. Клик по пустой полосе (один) добавляет точку только при двойном клике.
- [ ] `[1b]` **Двигать точку:** drag по точке — время и значение следуют за курсором (курсор
      «рука»), в строке статуса readout `{time}  {value}` (например `0:12.5  -6.2 dB` / `R 40`);
      после отпускания — **один** шаг undo; `Cmd/Ctrl+Z` возвращает точку в прежнее место
      (одна транзакция), `Cmd/Ctrl+Shift+Z` — повторяет.
- [ ] `[1b]` **Ограничения drag:** точку нельзя утащить ниже `-inf`/выше `+6 dB` (pan: за
      `L`/`R`), время не уходит < 0 и за длину сессии; точку нельзя протянуть сквозь соседнюю
      (упирается в соседа с минимальным зазором); автоскролла при drag к краю нет.
- [ ] `[1b]` **`Esc` отменяет drag:** во время перетаскивания нажмите `Esc` — точка
      возвращается на прежнее место, новый шаг undo не появляется.
- [ ] `[1b]` **Удалить точку:** выберите точку кликом, нажмите `Delete`/`Backspace` (фокус —
      аранжировка/лейн) → точка удалена, статус `Automation point deleted.`; клип при этом не
      удалён (выделение клипа снято кликом по лейну). То же через меню `Delete point`. Если
      удалена последняя точка — полоса пустая с подсказкой.
- [ ] `[1b]` **Удалить кривую:** правый клик по полосе/точке → `Delete curve` → все точки
      удалены, статус `Automation curve deleted.`; одна транзакция undo (возвращает все точки).
- [ ] `[1b]` **Форма сегмента (Безье):** выберите точку (не последнюю) → у неё справа
      появляется ромб-ручка; drag ручки по вертикали изгибает сегмент вправо от точки (кривая
      перерисовывается live); double-click по ручке — сегмент линейный (`curve = 0`);
      `Cmd/Ctrl+Z` отменяет изгиб одним шагом. Звук соответствует нарисованной кривой.
- [ ] `[1b]` **Snap по времени:** селектор `Off / 0.1 s / 0.25 s / 1 s` (default `Off`);
      включите `0.25 s` → в полосе появляется вертикальная сетка шага; добавляемые/перемещаемые
      точки примагничиваются к кратным 0.25 с; значение не снапится. Удерживайте `Alt` при
      drag — snap временно выключен (после отпускания настройка прежняя). Состояние snap
      сохраняется между запусками (настройка приложения `ui.automationSnap`), в проект не
      пишется.
- [ ] `[1b]` **Zoom / pan:** при любом масштабе (`+`/`-`, `Cmd/Ctrl+wheel` к курсору, Home/Fit)
      кривая и точки выровнены с клипами и плейхедом; `Shift+wheel`/горизонтальный свайп панорамируют
      время (follow выключается, как обычно); вертикальное колесо листает дорожки; hit-зона
      точки не «плывёт» (≈9 px на экране). Во время активного drag точки колесо над лейном
      не меняет вид.
- [ ] `[1b]` **Плейхед и воспроизведение:** при play линия плейхеда проходит через лейн;
      на кривой в точке плейхеда виден маркер текущего значения; фейдер/пан микшера следуют
      кривой.
- [ ] `[1b]` **I18n (RU):** переключите язык на `Русский` и перезапустите: подписи
      `АВТО`, `Громк.`/`Панорама`, `Мастер громк.`/`Мастер панорама`, `Пара громк.`/`Пара панорама`,
      `Чтение`/`Касание`/`Фиксация`/`Запись`, `Выкл`/`0.1 с`/`0.25 с`/`1 с`, меню, статусы и
      тултипы переведены и не обрезаются (чипы 84/88/116 px, комбо 84 px, тултипы ≤ 360 px,
      подсказка полосы ≤ 2 строк).

## 3. P2-1a/1c: режимы и запись движением (микшер)

**Подготовка:** играет аудио (Space), слышен трек; откройте лейн на треке (`Vol`),
режим по умолчанию `Read`.

- [ ] `[1c]` **Read не пишет:** в `Read` при play подвигайте фейдер трека **без** кривой —
      значение меняется статически, точки не появляются, бейдж не `WR`.
- [ ] `[1c]` **Read + кривая (прежний trim-путь):** создайте 2–3 точки кривой громкости
      трека; при play потяните фейдер трека — вся кривая сдвигается по дельте (фейдер следует
      кривой), точки не добавляются, `Cmd/Ctrl+Z` отменяет весь drag одним шагом. То же для
      pan трека, master volume/pan и пары (если реализован обобщённый offset-жест): одна
      транзакция на drag.
- [ ] `[1c]` **Touch (volume трека):** выберите режим `Touch` при play, потяните фейдер трека
      → в лейне появляется область пасса (`record`-цвет) и точки, выросшие за время удержания;
      на стрипе и в заголовке лейна — **`WR`** (RU `ЗАП`); отпустите фейдер — запись
      останавливается (`WR` гаснет), статус `Automation pass recorded.`; после отпускания звук
      идёт по кривой; `Cmd/Ctrl+Z` убирает **весь проезд** одним шагом.
- [ ] `[1c]` **Latch:** выберите `Latch`, при play потяните фейдер и отпустите — `WR`
      **остаётся**, запись продолжается последним значением; нажмите Stop — `WR` гаснет,
      пасс закрыт; `Cmd/Ctrl+Z` убирает весь проезд одним шагом.
- [ ] `[1c]` **Write:** выберите `Write`; при наличии кривой нажмите play — запись начинается
      сразу со старта (без касания фейдера, `WR` горит); коснитесь фейдера и отпустите —
      punch-out, движок переводит трек в **`Latch`** (селектор режима и тултип бейджа
      обновляются на `Latch`); нажмите play снова — без движения фейдера запись не стартует.
      (С пустой кривой `Write` пишет с первого движения; после отпускания — тоже `Latch`.)
      Ожидаемое поведение движка (UX_AUTOMATION §7 п. 9): undo пасса после `write → latch`
      может вернуть и режим `Write`.
- [ ] `[1c]` **Остановленный транспорт:** в режиме `Touch`/`Latch`/`Write` при Stop
      подвигайте фейдер — значение меняется статически, точки не пишутся, в статусе один раз
      на жест `Stopped: automation is not recorded.` (RU `Стоп: автоматизация не пишется.`).
- [ ] `[1c]` **Pan трека:** то же для pan-полосы при play в `Touch` — точки пишутся в кривую
      `Pan` (переключитесь на чип `Pan` в лейне — точки видны), `WR` на стрипе; undo — один
      проезд.
- [ ] `[1c]` **Master (volume и pan):** в режиме не-`Read` на мастере (селектор в master-лейне)
      двиньте фейдер/пан мастера при play → пишется master-кривая (`Master Vol`/`Master Pan`),
      `WR` на мастер-стрипе/в master-лейне; undo — один проезд. Режим мастера не зависит от
      режимов треков.
- [ ] `[1c]` **Linked-pair (одна кривая):** на сессии с парой (`room_l`+`room_r`) откройте
      лейн у участника пары → заголовок `AUTO Pair`, чипы `Pair Vol`/`Pair Pan`; при play
      двиньте фейдер пары в `Touch` → пишется **одна** кривая пары, оба участника следуют ей
      синхронно; в Edit не появляется двух независимых кривых участников (переоткрытие/открытие
      партнёра показывает ту же кривую).
- [ ] `[1c]` **Колесо в writing-режиме:** при play в `Touch` покрутите колесо над фейдером
      трека → шаг 0.1 дБ, точки пишутся серией (burst), через ~0.4 с после последнего щелчка
      запись останавливается (`WR` гаснет), undo — один шаг на серию.
- [ ] `[1c]` **Во время пасса:** выбор параметра и селектор режима в лейне disabled;
      клик по точкам игнорируется со статусом `Recording automation - wait for punch-out.`
      (RU `Идёт запись автоматизации - дождитесь остановки.`); `×` и snap доступны.
- [ ] `[1a]` **Mute/solo vs кривые:** при непустой master-volume кривой включите mute мастера
      — выход тихий (кривая не пробивает mute); снимите mute — звук снова по кривой (готово в 1a:
      `automation: master mute silences the render even with a master volume curve (P2-1a)`). То
      же для muted/solo трека с volume-кривой. Mute/solo не создают точек и не пишутся в кривую.
- [ ] `[1a]` **Undo/redo через API/лейн:** в 1a — set/clear/offset кривой (track pan/master/
      pair) = одна undo-транзакция (`Track pan automation`, `Master volume automation`, `Pair pan
      automation`, …), undo/redo сохраняют полный стек при отличии explicit-значения (тест
      `automation: undo and redo keep the full stack when the explicit value differs (P2-1a)`);
      добавление/перемещение/изгиб/удаление точки через лейн — в 1d (доставлено `f52f156`).

## 3b. P2-1b: режимы и write-on-move — **доставлено merge `1fdc21e`**

**Статус:** **доставлено merge `1fdc21e`** (`merge: P2-1b automation modes and write-on-move`;
ветка `feat/p2-1b-modes-write` от `main` `03f9712`: `110f773` + фикс `5e77759`; дельта-ревью
`approve with comments` на `5e77759` — M1/M2 закрыты; гейт 2 на `5e77759`: Release 12/12
`371.60 s` + ASan 12/12 `421.95 s`). В установленной сборке `5bec73a` P2-1b пока нет (install
нового — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance); UI-лейна
и селекторов режимов ещё нет (1d) — режимы/write-on-move проверяются автотестами ветки и, после
мержа/сборки, микшером (drag/колесо в не-`read` режиме; режим меняется через Session API/тесты, не
из лейна). Пометки `[1c]` в §3 выше относятся к write-on-move по исходной разбивке UX-спеки —
это нынешний **1b**.

- [ ] `[1b]` **Режимы (per-track):** `get/setAutomationMode` (трек), `get/setMasterAutomationMode`
      (мастер); default `read`; значение сохраняется в `.tracktionedit` и восстанавливается при
      reopen; `persist=false` не пишет; равное значение — no-op; смена режима — одна undo
      `Automation mode`; смена режима **не удаляет** точки кривой; смена режима во время пасса
      отклоняется; на open Session включает чтение/запись автоматизации (чужой Edit с
      `automationRead=false` не отключает чтение).
- [ ] `[1b]` **Write-on-move (touch/write):** при play в режиме `Touch`/`Write` потяните фейдер
      трека → точки пишутся движком (`parameterChangeGestureBegin/End` + `setParameter`, flush
      10 Гц); один пасс (press→release) = **одна** undo-транзакция `Automation pass`; `Cmd/Ctrl+Z`
      убирает **весь** проезд; пустой пасс (без движения) не оставляет undo/save; `persist=false`
      не пишет; `Write` с кривой — запись со старта, punch-out на отпускании (движок переводит
      трек в `Latch`); `Write` без кривой — с первого движения.
- [ ] `[1b]` **Latch:** запись идёт до Stop (закрытие пасса в `stop()`/`pause()` и 10 Гц
      таймере); `Write → Latch` для мастера — **только если мастер реально писал**
      (`masterPunchedIn`); иначе режим не меняется, пустой пасс не dirty.
- [ ] `[1b]` **Read не пишет:** в `Read` при play фейдер/пан без кривой — статическое значение,
      точки не появляются; `Read + кривая` — track volume: прежний trim-сдвиг кривой; track pan /
      master volume/pan — обобщённый offset-жест (`beginAutomationOffsetGesture`/`offsetAutomation`/
      `endAutomationOffsetGesture`), одна undo `Offset <scope> <param> automation`, один save на
      drag, относительный от точки нажатия; legacy `begin/endTrackVolumeAutomationGesture` —
      обёртки.
- [ ] `[1b]` **Вне playback / запись тейка:** при `Stop` или `isRecording()` (концертный/студийный
      тейк) write API отказ, `writingAutomation` суспендится/восстанавливается; фейдер/пан работают
      как static setter (+ подсказка `Auto_NotPlayingHint`).
- [ ] `[1b]` **Pair refusal:** write-on-move и offset через трек для участника linked-pair
      отклоняются (`Track belongs to a linked pair; use the pair automation API.`); legacy
      `offsetTrackVolumeAutomation` не тронут (1a-совместимость); pair-стрип/режим пары — FR-MX-4
      (1d/позже).
- [ ] `[1b]` **Микшер / WR-бейдж:** drag/колесо фейдера/пана трека/мастера: `playing && mode !=
      read` → write-gesture; `read + curve` → trim/offset; без playback/`isRecording` → static
      setter (+hint); double-click в write-режиме идёт через жест; WR-бейдж `Auto_BadgeWrite`
      (`WR`/`ЗАП`) на стрипе; Stop во время drag — уже закрытый пасс = успех (без ложного
      `Auto_WriteFailed`); ключи `Auto_PassRecorded`/`Auto_WriteFailed`; master
      mute/limiter/ceiling/send/trim/pan не задеты.
- [ ] `[1b]` **Офлайн-рендер:** `restoreTransportAfterOfflineRender` открывает пасс до
      `transport.play` (guard в `Session::play()`); undo/redo/close/createOrOpenEdit сбрасывают
      пасс; после пасса `refreshAutomationAfterUndoRedo`; вызовы update вне пасса/после stop
      безопасны.
- [ ] `[1b]` **Follow-ups (не блокеры):** pair write/offset + pair-стрип (FR-MX-4, 1d/далее);
      offset-жест pan/мастера относительный от точки нажатия (без jump-to-click; трек volume —
      старый jump-trim); playback в обход `Session::play()` может начать Write punch-in вне пасса
      (документировано в `Session.h`); GUI-визуал WR/live-области — 1d; авто-тесты pair-режима/
      стрипа — 1d; M1/M2 nit'ы (`punchesOutOnGestureEnd`/`modeAfterGesturePunchOut` test-only;
      double-click в write-режиме обрабатывает результат).

## 3c. P2-1d: лейн и точки (UI) — **доставлено merge `f52f156`**

**Статус:** **доставлено merge `f52f156`** (`merge: P2-1d automation lane UI — lane, point
editing, snap, Auto_* keys`; ветка `feat/p2-1d-lane-ui` от `main` `689e42c`: `ef80e71` + фикс
`553e40c`; дельта-ревью `approve with comments` на `553e40c` — M1/M2 закрыты; гейт 2 на
`553e40c`: Release 12/12 `370.91 s` + ASan 12/12 `427.92 s`; гейт на `ef80e71` до фикса:
Release 12/12 `370.24 s`, ASan 11/12 — флейк `playback_selftest`, на `553e40c` прошёл — не
канон). **P2-1 (1a–1d) в `main`.** **Установлено (devops, 2026-12-21):** сборка `f52f156` —
бинарь **`51fd6e04e8def4b1ef32be800396a2b62133e93f8d1b0e9f2a99ad0339aa984b`** (32 420 704 B,
`--version` 0.1.3, quarantine снят, GUI не запускался), dmg `3335bcd6…` (15 024 934 B, mtime
2026-12-21 18:37:34 MSK, verify VALID) — **installed — awaiting owner acceptance**; rollback
`…20261221T151534Z/` = прежняя `5bec73a`. **Приёмка — на установленной сборке `51fd6e04…`
(владелец ещё не принимал).** Ручное (не покрыто автотестами): визуал лейнов/бейджей, перетаскивание,
скролл/пресеты, контекстное меню, live-область, busy-scrim, RU-строки. Основа:
`src/ui/AutomationLaneLayout.h`, `AutomationSnap.h`, `AutomationLaneModel.h`,
`MainComponent.{h,cpp}`, `MixerPanel.{h,cpp}`, `Session.h` (point API), `EditActionLock.h`.

- [ ] `[1d]` **Открыть/закрыть:** на стрипе трека в микшере — компактный бейдж **`AUTO`** (RU
      `АВТО`, тултип `Auto_BadgeTip`); клик → трек выбирается, под его дорожкой появляется
      **лейн 64 px** (header 22 + полоса кривой 38 + отступы 4), в заголовке слева `AUTO TRK n`,
      справа `[Vol][Pan] [Read ▾] [Off ▾] [×]`. `×` закрывает; бейдж `AUTO` на мастере
      открывает **master-лейн** внизу стека (`AUTO Master`, `[Master Vol][Master Pan]`, свой
      режим); оба лейна могут быть открыты одновременно.
- [ ] `[1d]` **Следование выделению, пресеты, скролл:** при открытом лейне выберите другой трек
      → лейн переезжает под него; меню высоты дорожек (compact 56 / normal 72 / large 96) не
      ломается, лейн остаётся 64 px; при малом окне появляется/удлиняется вертикальный скролл;
      клики по клипам/кнопкам arm/mute/solo/input совпадают с отрисовкой; при открытии лейна
      ниже видимой области вид минимально докручивается.
- [ ] `[1d]` **Параметр и режим:** чипы `[Vol][Pan]` (мастер — `[Master Vol][Master Pan]`, пара —
      `[Pair Vol][Pair Pan]`) переключают активный параметр (запоминается в настройках
      `ui.automationParam`/`ui.automationMasterParam`); режим — **один на трек** (Vol и Pan
      показывают один и тот же `Read/Touch/Latch/Write`; у мастера свой); смена режима в лейне
      меняет режим Session (одна undo `Automation mode`), точки не удаляет, статус
      `Auto_ModeStatus`; закрытие лейна при armed-режиме его не сбрасывает; тултип бейджа
      показывает текущий режим.
- [ ] `[1d]` **Ось значения и пустое состояние:** `Vol` — метки `0`, `-12`, `-24`, `-40` (дБ),
      верх `+6 dB`, низ mute detent; `Pan` — `R`/`C`/`L` (+ пунктир ±0.5); пустая полоса —
      `No points. Double-click to add one.` (`Auto_EmptyLane`).
- [ ] `[1d]` **Добавить/двигать/удалить:** двойной клик по пустой полосе / контекст
      `Add point here` → точка в месте клика, выбрана, статус `Auto_PointAdded`; drag точки —
      время и значение, readout `{time}  {value}` (`Auto_PointReadout`), после отпускания —
      **один** шаг undo; clamp по `-inf/+6 dB`/`±1` и времени `[0, sessionLength]`; точку нельзя
      протянуть сквозь соседнюю; `Esc` отменяет drag без undo; `Delete`/`Backspace` / контекст
      `Delete point` → `Auto_PointDeleted`; контекст `Delete curve` → `Auto_CurveCleared` (одна
      undo возвращает все точки).
- [ ] `[1d]` **Безье/Linear:** у выбранной (не последней) точки — ромб-ручка (`Auto_ShapeHandleTip`);
      drag изгибает сегмент вправо от точки (кривая live), double-click ручки / `Linear shape` —
      `curve = 0`; одна undo на изгиб; звук соответствует кривой.
- [ ] `[1d]` **Snap, zoom/pan:** селектор `Off / 0.1 s / 0.25 s / 1 s` (default `Off`), сетка от
      `0`, значение не снапится, `Alt` временно выключает; `ui.automationSnap` сохраняется между
      запусками; при любом зуме/пане кривая и точки выровнены с клипами/плейхедом, hit-зона
      ~9 px; колесо над лейном во время drag игнорируется.
- [ ] `[1d]` **Live-пасс и WR:** при play в `Touch/Latch/Write` drag фейдера/пана в микшере
      рисует live-область пасса и точки `record`-цветом, заголовок `WR` (`Auto_BadgeWrite`),
      селектор параметра/режима disabled, клик по точкам игнорируется со статусом
      `Auto_RecordingLock`-контекста; `×` и snap доступны; после punch-out — статус
      `Auto_PassRecorded`.
- [ ] `[1d]` **Орphan:** проект с кривой для отсутствующего параметра открывается; в warnings —
      `Auto_OrphanIgnored` (`Ignored automation curves for missing parameters: <n>.`), в лейне —
      `Auto_OrphanLane` (`Curve ignored: parameter is missing.`), контролы (кроме `×`) disabled.
- [ ] `[1d]` **Концертная запись:** при `isRecording()` write API отклоняется (фейдер/пан — static
      setter, подсказка `Auto_NotPlayingHint`), лейн продолжает редактировать точки; после
      тейка — запись автоматизации.
- [ ] `[1d]` **Pair-лейн:** у участника пары заголовок `AUTO Pair`, чипы `Pair Vol`/`Pair Pan`;
      показывается/редактируется **одна** кривая пары через pair API; **селектор режима
      disabled, live-записи пары нет** (FR-MX-4/pair-стрип — follow-up); generic write/offset
      участника через трек отклоняются.
- [ ] `[1d]` **Render lock / busy scrim:** во время экспорта лейн и контролы disabled, поверх —
      scrim `Fx_BusyText` (`Offline render in progress - editing locked`); после рендера лейн
      активен; клики не меняют проект.
- [ ] `[1d]` **I18n (RU):** переключите язык на `Русский` и перезапустите: `АВТО`/`ЗАП`,
      `Громк.`/`Панорама`, `Мастер громк.`/`Мастер панорама`, `Пара громк.`/`Пара панорама`,
      `Чтение`/`Касание`/`Фиксация`/`Запись`, `Выкл`/`0.1 с`/`0.25 с`/`1 с`, меню, статусы и
      тултипы переведены и не обрезаются (всего 39 ключей `Auto_*`; RU-бюджеты — unit).
- [ ] `[1d]` **Настройки приложения:** `ui.automationLaneOpen`, `ui.automationMasterLaneOpen`,
      `ui.automationParam`, `ui.automationMasterParam`, `ui.automationSnap` — в настройках
      приложения, не в проекте; кривые и режимы — в `.tracktionedit`; `studio/notes.json` вторую
      копию не содержит.
- [ ] `[1d]` **Follow-ups (не блокеры):** pair-лейн — mode selector disabled / live pair write
      нет (FR-MX-4/стрип); `paint` всё ещё строит `juce::Path` (как существующий); GUI-визуал/
      статус после drag/undo — ручная проверка; pair write/offset/pair-стрип FR-MX-4; offset-жест
      pan/мастера от точки нажатия; playback в обход `Session::play()`; open follow-ups 1a/1c/1b.

## 3d. P2-1d UX fix + linked-pair trim (0.1.6, merge `8b836d4`) — **доставлено; проверки pending**

**Статус:** доставлено в `main` (merge `8b836d4`, 2026-12-27; ветка `fix/automation-lane-ux` от
`main` `bf29413`: `53f274e` + `0dce37b` + `44ef266`; 10 файлов, +1480/−165; ревью раунд 1
`changes requested` → дельта `approve`; ASan-гейт на `44ef266`: `ctest` 12/12 `612.06 s`, unit
318 / 278 962, `automation:*` 44/44 (2423)). **0.1.6 принята владельцем.** Дополнение 0.1.8
(merge `3b8f2a5`, 2026-12-28): **два уса Bézier (in/out) у выбранной точки** — блок ниже
«Два уса Bézier (0.1.8)»; **0.1.8 принята владельцем** (2026-12-29). Полировка 0.1.9 (merge
`d12f43c`, 2026-12-29): review-ниты закрыты — hover-readout пересчитывается при смене
параметра/FX-target/трека, pair-fallback пишет при отличии от текущей кривой члена и сбрасывает
`bypass=false` у совпавшего, hover-подсветка сверяет `selectedPoint`, tie-break in/out
задокументирован и покрыт unit (incoming), один hit-test на клик; поведение для ручной
проверки то же, что в блоке «Два уса Bézier» + `Alt`-hover на loop band (Epic 8).

- [ ] `[2-1d]` **Пустая lane (baseline + pill):** откройте лейн `Vol` у трека без точек (и с
      треком/мастером/парой/plugin-параметром) — поверх пустой полосы **пунктирная baseline**
      текущего статического уровня и pill-значение (напр. `-5.0 dB`, для pan `C`), подсказка
      `No points. Double-click to add one.` (`Auto_EmptyLane`) на месте. Сдвиньте фейдер при
      закрытом/открытом лейне — pill/baseline обновляются. Во время экспорта (`busy` scrim) и
      при отсутствующей цели baseline не рисуется.
- [ ] `[2-1d]` **Снап значения:** поставьте точку на `Vol` — значение ложится на шаг **0.5 дБ**
      (напр. `-5.0 dB`); с зажатым `Shift` — шаг **0.1 дБ**. `Pan` — **0.05** (`Shift` 0.01);
      plugin normalised — **0.01** (`Shift` 0.001). В пределах **±2 px** от baseline значение
      примагничивается к ней. `Alt` при создании/драге отключает и сетку времени, и
      снап/магнит значения. `Shift`-драг — смещение указателя ×0.1.
- [ ] `[2-1d]` **Горизонтальный drag:** тяните точку строго вбок (без изменения Y) — значение
      не меняется (снап/магнит не применяются); тяните вверх/вниз — значение снапится.
- [ ] `[2-1d]` **Hover-readout:** наведите курсор на полосу кривой — тултип `время  значение`
      (формат как у `Auto_PointReadout`); зажмите/отпустите `Shift`/`Alt` без движения мыши —
      значение в тултипе пересчитывается; у края band тултип не вылезает за ширину; увод
      мыши (`mouseExit`) — тултип исчезает.
- [ ] `[2-1d]` **Ручка Безье:** выберите точку (не последнюю), зажмите ромб-ручку и потяните —
      сегмент справа изгибается live (раньше ручка не бралась мышью; курсор/выбор не сбрасывается
      на mouse-down); отпустите — одна undo `Curve shape`; двойной клик по ручке — `Linear`
      (`curve = 0`); `Esc` во время драга — отмена без новой undo. При **одной** точке ручки нет.
      Hover/двойной клик/тултип используют приоритет точка → ручка → полоса.
- [ ] `[2-1d]` **Два уса Безье (0.1.8, merge `3b8f2a5`):** выбранная **внутренняя** точка
      (не первая и не последняя) показывает **два ромба-уса** — in (слева, сегмент слева) и out
      (справа, сегмент справа). Выделите **правую** (последнюю) точку — виден только **in-ус**;
      потяните его вверх/вниз — изгибается **левый сегмент** (`curve` предыдущей точки), одна
      undo `Curve shape`. **Первая** точка — только **out-ус** (правит правый сегмент).
      Выделите среднюю из 3 точек — оба уса; усы одного сегмента (out левой / in правой) —
      **один скаляр**, двигаются синхронно (движок хранит одну форму сегмента; это не баг).
      Двойной клик по **любому** усу (в т.ч. in) → `Linear` (прямая линия сегмента).
      `Esc` во время драга — отмена без undo; клик вне/смена выделения/lane switch — drag
      сбрасывается. **Одна** точка — усов нет. Удаление точек до 1 — усы не висят в воздухе;
      смена числа точек/трека/параметра — усы пересчитываются. Undo возвращает форму сегмента.
      Проверьте на **track Vol, track Pan, plugin-параметре, pair-лейне и master-лейне** —
      логика усов общая. При двух точках: у левой `out`, у правой `in` — сегмент гнётся с любого
      конца. Когда in- и out-ус совпадают на экране (один и тот же скаляр сегмента), приоритет
      хвата — **incoming** (документированный tie-break, 0.1.9). Hover-readout/подсветка после
      смены параметра, FX-target или трека пересчитываются (0.1.9).
- [ ] `[2-1d]` **Pair: фейдер/pan/колесо с кривой (FR-MX-4 partial):** откройте проект с
      linked-pair (`room_l/room_r` или `pair_*`) и кривой пары (`pairAutomation[]` fade-out или
      пара-лейн); при **play в `Read`** потяните **фейдер** участника пары — кривая пары
      тримится (оба участника идут вместе), **ошибки `Track belongs to a linked pair; use the
      pair automation API.` нет**; отпустите — **одна** undo `Offset pair volume automation` и
      один save; пустой жест (без движения) — без undo/save. То же для **pan** и **колеса
      фейдера** (`Offset pair pan automation` / volume).
- [ ] `[2-1d]` **Pair без кривой / отказы:** у пары **без кривой** фейдер/pan/колесо участника
      идут прежним static-путём (ошибки нет, кривая не создаётся). При recording/рендере/
      открытом write-pass — отказ без порчи кривой. Generic track automation API участнику
      пары по-прежнему отказывает; **write-on-move (Touch/Latch/Write) участнику пары
      по-прежнему запрещён** (P2-1b).
- [ ] `[2-1d]` **Регрессия 1d:** drag точки/добавление/удаление/контекст/`Esc`/snap времени/
      zoom/pan, Vol/Pan/FX, bystander-точки, undo/redo после жестов; 49 ключей `Auto_*` без
      новых i18n-строк; RU-интерфейс без обрезаний; hover при зуме/пане (0.1.9: ключ кэша
      readout сбрасывается на смене параметра/FX-target/трека — тултип не показывает старое
      значение).

## 4. P2-1a/1d: persistence, reopen, relocation, orphan curve

- [ ] `[1a]` **Кривые только в `.tracktionedit`:** после создания кривых на треке, мастере и
      паре выполните Save (Cmd/Ctrl+S) — в `studio/notes.json` нет полей автоматизации/кривых;
      в `session.tracktionedit` есть узлы автоматизации (XML).
- [ ] `[1a]` **Reopen:** закройте и снова откройте копию — кривые, точки, формы сегментов и
      **режимы** (селекторы `Touch/Latch/Write`) восстановлены; статический trim (фейдер) без
      кривой тоже на месте.
- [ ] `[1a]` **Relocation:** скопируйте папку сессии в другое место (`cp -R "$W/rap-p2"
      "$W/rap-p2-moved"`), откройте копию — кривые и режимы на месте, звук с автоматизацией.
- [ ] `[1a]` **[1a API / 1d UI] Orphan curve warning:** (в 1a — studio warning
      `warning: ignored orphan automation curve for missing parameter '<paramID>'` при open, тест
      `automation: an orphan curve still opens, warns and is preserved (FR-AUT-7)`; UI-строка
      `Auto_OrphanIgnored`/лейн — в 1d, `f52f156`) на **копии** проекта (не оригинале) вручную
      отредактируйте файл `studio/*.tracktionedit` (или удалите/переименуйте параметр так, чтобы
      кривая ссылалась на отсутствующий параметр) — проект **открывается без падения**,
      кривая игнорируется, звук идёт от статического значения; в строке статуса —
      `Ignored automation curves for missing parameters: <n>.` (RU
      `Пропущено кривых для отсутствующих параметров: <n>.`), без модального диалога. Если
      открыть лейн на такой цели — предупреждение `Curve ignored: parameter is missing.`
      (RU `Кривая пропущена: параметр отсутствует.`), контролы (кроме `×`) disabled.
- [ ] `[1a]` **Рецепт `mix.json` v1/v2 не сломан:** старый рецепт с `automation[]` для
      volume трека применяется как раньше (регресс); пустой `automation[]` очищает кривую до
      `tracks[].gainDb` (pre-pass, `MixRecipeApply`, фикс `b8fd611`); новые поля
      (`panAutomation[]`, `masterAutomation`, `pairAutomation[]`, pair по `pairId`) — рецепт v4,
      **P2-1c**.

## 4a. P2-1c: рецепт v4 (`panAutomation[]`, `masterAutomation`, `pairAutomation[]`) — **доставлено merge `08f37c4`**

**Статус:** **доставлено merge `08f37c4`** (`merge: P2-1c recipe v4 — pan, master and pair
automation`; ветка `feat/p2-1c-recipe-v4` от `main` `f7e73a7`: `85f0e63`; ревью `approve with
comments`; гейт 2 на `85f0e63`: Release 12/12 `363.30 s` + ASan 12/12 `415.24 s`). В установленной
сборке `5bec73a` рецепта v4 пока нет (v1–v3; install нового — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance).
Проверки — на копии в `$TMPDIR/raw-radio-p2/`, через
`raw-radio-studio --apply-mix <file.json>` и сцены/`Mix file` (без порчи оригиналов).

- [ ] `[1c]` **v4-поля в файле с версией `<4` отвергаются:** JSON `schemaVersion: 3` с любым из
      `panAutomation[]`/`masterAutomation`/`pairAutomation[]` → ошибка парсера `requires version 4`
      (ожидание `expected 1 .. 4` — в сообщении), без мутаций проекта.
- [ ] `[1c]` **v1/v2/v3 не сломаны:** старые `mix.json`/сцены без новых кривых применяются как
      раньше; writer минимальный — файл без новых полей остаётся v3 (v1/v2/v3 байт-в-байт).
- [ ] `[1c]` **`panAutomation[]`:** трек (не участник пары) с панорамной кривой применяется
      (`--apply-mix`), звук панорамируется; пустой `points: []` снимает pan-кривую; повтор —
      идемпотентен (same-curve no-op).
- [ ] `[1c]` **`masterAutomation`:** `volume` и/или `pan` мастера применяются; пустой `{}` —
      ошибка парсинга; отсутствующий подобъект — существующая кривая мастера не трогается;
      `points: []` — снимает кривую; `master mute` глушит и при активной `Master Vol`-кривой.
- [ ] `[1c]` **`pairAutomation[]`:** `pairId` — id linked-pair (`optional: true`); заблокированные
      кривые применяются к паре один раз (оба участника следуют); неизвестный `pairId`: с
      `optional: true` — предупреждение и пропуск, без `optional` — ошибка; `pairId` с пустой
      строкой/одним из `volume`/`pan` без кривой — ошибка валидации.
- [ ] `[1c]` **Конфликты участника пары (FR-AUT-1):** `panAutomation[]` для участника
      link-group — **всегда ошибка**; `automation[]` участника + `pairAutomation[].volume` его
      пары — ошибка; легаси `automation[]` участника **без** pair-volume разрешён (v3-совместимость).
- [ ] `[1c]` **Дубли запрещены:** два `automation[]` с одним `trackIndex`, два `panAutomation[]`
      с одним `trackIndex`, два `pairAutomation[]` с одним `pairId` — ошибка (для `automation[]`
      это ужесточение и для v1–v3: раньше побеждала последняя запись).
- [ ] `[1c]` **Захват (`capture`/Save):** сессия с кривыми пары — в рецепте пара пишется один раз
      в `pairAutomation[]` (`pairId`, `optional: true`), участники **не** дублируются в
      `automation[]`/`panAutomation[]`; непарный трек: volume → `automation[]`, pan →
      `panAutomation[]`; мастер → `masterAutomation` (только непустые кривые); пары без кривых не
      пишутся; старые сцены/`mix.json` без новых кривых остаются v3.
- [ ] `[1c]` **Сцены:** region-сцена с v4-полями применяется (`--region`/apply сцены), счётчики
      `Outcome` (`panAutomation`/`masterAutomation`/`pairAutomation`) растут; в строке
      `mix applied:`/тосте этих счётчиков пока нет (follow-up); `--apply-mix`/`MixFileModel.h`
      принимают v1..v4.
- [ ] `[1c]` **Cheap P2-1a fixes:** `offsetPairAutomation` при зажатом shift — no-op (нет
      undo/save/notify); reopen с `masterMuted == true` без mute-node (лимитер не создан) —
      `masterMuted` сбрасывается + studio warning (не fail-open); дубли `automation[]` — ошибка.
- [ ] `[1c]` **Follow-ups (не блокеры):** capture пары канон с lead — при расхождении легаси
      per-member volume/non-lead pan теряется без warning; допуски `sameAutomationPoints` 1e-4 vs
      `MixRecipeApply` 1e-6; `Outcome` счётчики не в `mix applied:`/тосте; sparse optional
      unknown pair всё равно save; `pairAutomation` до фильтрации cue-return; стиль
      `MixRecipeApply.h`; устаревшие комментарии «v1/v2 recipe» в `MixRecipe.h`.

## 4b. P2-2a: plugin parameter automation core — **доставлено merge `a666dee`**

**Статус:** **доставлено merge `a666dee`** (`merge: P2-2a plugin parameter automation core`; ветка
`feat/p2-2a-plugin-automation-core` от `main` `becd934`: `0ee88b9` core + test fixes
`dcb3063`/`2b07f75` — UAF только в тесте, не прод-код; ревью `approve with comments` на
`0ee88b9`; гейт 2 на `2b07f75`: Release 12/12 `375.97 s` + ASan 12/12 `434.23 s`; ASan на
`0ee88b9`/`dcb3063` падали на UAF в тесте — не прод-код). **В установленную сборку `f52f156` не
входит** — новая dmg после 2b–2d/решения. **Scope v1:** эффекты на треках/bus/мастере; **clip-
плагины и инструменты вне v1**; write-on-move (2b) доставлено `8ea56b9`, рецепт v5 (2c)
доставлено `56ca1ba`, UI lane picker/FX ParamRow (2d) — доставлено `4735bd4` (см. §4e).

- [ ] `[2-2a]` **API/автотесты (ветка, доставлено `a666dee`):** unit **243 / 183 904**;
      integration `automation:*` **29/29 (1 450)**, регресс **100/100 (4 846)**; Mac fast-set 3/3,
      `--i18n` OK, `add_test = 12`. Покрыто: `PluginParameterMap.h` (normalized↔native через
      `NormalisableRange`, `validatePoints`, лимит 10 000 точек); listing
      `getTrackPluginAutomatableParameters`/`getMasterPluginAutomatableParameters` (builtin и
      external эффекты на треках вкл. return/bus и мастере; inactive/дубли пропускаются;
      защищённые `VolumeAndPan`/`LevelMeter`/`rrsMonitorLimiter`/`rrsLoudnessMeter`, инструменты
      и clip-плагины исключены); `get/set/clearPluginParameterAutomation` (normalized 0..1; одна
      undo `Plugin parameter automation`/`Clear plugin parameter automation`; `persist=false`;
      `bypass=false`; `updateToFollowCurve`; `restartPlayback`; save); point CRUD через plugin-kind
      `AutomationCurveTarget`; static guards builtin/master/generic `setPluginParameterValue` +
      `ExternalPluginParameterUndoAction`; трек-плагин делит `Track::automationMode` с volume/pan,
      master-плагин — кривые/read/recipe без write/режима (2b); orphan-тесты (paramID исчез,
      плагин удалён, clip-plugin ghost); EN-ошибки (`No such plugin parameter.`, clip/instrument/
      protected not supported); render builtin/external/master ≥ 1 дБ RMS (факт ~8.5/8.5/9.54 dB);
      state+curve/reopen/relocation.
- [ ] `[2-2a]` **Follow-ups (ревью, не блокеры):** no-op set/clear пустой кривой даёт undo/save;
      ε-сравнение в static setter; case/trim identity для external-плагинов; проверка результата
      `ExternalPluginParameterUndoAction::perform`; nit active/конвертер лейна для 2b.
- [ ] `[2-2d]` **Доставлено `4735bd4`:** UI lane picker / FX ParamRow — см. §4e; 2e — docs-пакет.

## 4c. P2-2c: рецепт v5 (`pluginAutomation[]`) — **доставлено merge `56ca1ba`**

**Статус:** **доставлено merge `56ca1ba`** (`merge: P2-2c recipe v5 — pluginAutomation[] (FR-AUT-7/8)`;
ветка `feat/p2-2c-recipe-v5` от `main` `11fed4f` (код-база `a666dee`): `985aac9` + фикс `1fdba0d`;
ревью `approve with comments` на `985aac9` → дельта-ревью `approve with comments` на `1fdba0d`;
гейт 2 на `1fdba0d`: Release 12/12 `381.80 s` + ASan 12/12 `438.99 s`; unit 244 / 184 132,
`mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*`
40/40 (1831), `automation:*` 29/29 (1451), `plugin transfer*` 13/13 (462)). **В установленную
сборку `f52f156` не входит**; новая dmg — по решению (после 2d/2e; 2d доставлен `4735bd4`).
Проверки — на копии в `$TMPDIR/raw-radio-p2/`, через `raw-radio-studio --apply-mix <file.json>`
и сцены/`Mix file` (без порчи оригиналов).

- [ ] `[2-2c]` **v5-парсинг и writer:** JSON с `"version": 5` и `pluginAutomation[]` применяется
      (`--apply-mix` понимает v1..v5); `pluginAutomation` в документе `"version": 4` → ошибка
      парсера `pluginAutomation: requires version 5` (`expected 1 .. 5` для версии 6); файл без
      `pluginAutomation` (v1–v4) пишется байт-в-байт как прежде; пустые `points` пишутся `[]`;
      `index`/`ordinal` — только >0.
- [ ] `[2-2c]` **Сцена с plugin-кривой:** рецепт v5 с `pluginAutomation[]` для трек-эффекта
      (builtin `builtin`+`index` или external `vendor`+`name`+`ordinal`, `paramId` из листинга
      `getTrackPluginAutomatableParameters`) и кривой `points` (`value` normalized 0..1, `time`
      >= 0 non-decreasing, `curve` −1..1) — `--apply-mix` применяет (кривая слышна/меняет
      параметр); `scope` `track`/`bus`/`master` (`trackIndex` 1-based, `bus` exact cue-mix имя,
      `master` без обоих); `params`/`state`/`enabled` в записи — ошибка; дубль ключа `(scope,
      trackIndex|bus, identity, paramId)` — ошибка; `trackIndex` вне диапазона — ошибка.
- [ ] `[2-2c]` **clear:** `points: []` снимает кривую (clear); exact (`pluginsExact: true`) повтор
      с той же кривой — no-op; sparse-повтор идентичной кривой применяется как форма-рекорд
      (один save).
- [ ] `[2-2c]` **optional-пропуск / отложенная проверка:** отсутствующий плагин или `paramId`:
      `optional: true` → warning+skip (остальное применяется), без `optional` → ошибка; для
      планового **external** (вставленного этим же рецептом `plugins[]`/`buses[].plugins`/
      `masterPlugins`) `paramId` проверяется сразу после блока вставки плагинов, при провале
      файл/аудит не пишутся (structural-записи подавлены до успеха; в памяти формы/плагин уже
      изменены — исключение в `MixRecipeApply.h`); protected/instrument/clip → ошибка (instrument
      даже с `optional`).
- [ ] `[2-2c]` **`persist=false`/no-op:** применённая через API кривая с `persist=false` не пишет
      файл; no-op (совпадающая кривая у exact) — без записи; sparse-рецепт с только-optional
      пропусками делает один save (форма-рекорд).
- [ ] `[2-2c]` **Сцены/`MixFileModel`:** region-сцена с v5-полями применяется и восстанавливается
      (`RegionSceneGuard`); `--apply-mix`/`MixFileModel` принимают v1..v5;
      `Outcome.pluginAutomation` растёт (в строке `mix applied:`/тосте счётчика нет — follow-up).
- [ ] `[2-2c]` **Follow-ups (не блокеры):** m2 кэширование listing/scratch builtin в phase 1;
      external undo/redo (`ExternalPlugin::flushPluginStateToValueTree()` пишет `state`-чанк через
      `UndoManager` и добавляет пустые undo-действия — предсуществующее); миноры дельта-ревью
      (`MixRecipeApply.h:64-77` формулировка no-save + ранняя очистка `automation[]`;
      `deferredPluginAutomationFailed` при required failed-resolve; тест external keep-set с
      отсутствующим параметром; возможный дубль warning); CLI/GUI счётчик `pluginAutomation` не
      добавлялся.

## 4d. P2-2b: plugin parameter write-on-move — **доставлено merge `8ea56b9`**

**Статус:** **доставлено merge `8ea56b9`** (`merge: P2-2b plugin parameter write-on-move
(FR-AUT-8)`; ветка `feat/p2-2b-plugin-write` от `main` `374a057`: `c355aee`; ревью `approve with
comments` на `c355aee`; гейт 2 на `c355aee`: Release 12/12 `385.04 s` (build 132 s) + ASan 12/12
`444.56 s`; unit 244 / 184 132, `automation:*` 33/33 (1741), `mix recipe v5:*` 5/5 (368), `mix
recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `plugin transfer*`
13/13 (462)). **В установленную сборку `f52f156` не входит**; новая dmg — после 2d/решения.
Проверки — на копии в `$TMPDIR/raw-radio-p2/`; полная синхронизация `UX_AUTOMATION`/`USAGE*`/
`MANUAL_TEST` — в 2e.

- [ ] `[2-2b]` **API/автотесты (ветка, доставлено `8ea56b9`):** unit **244 / 184 132**;
      integration `automation:*` **33/33 (1741)**, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*`
      2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `plugin transfer*` 13/13
      (462); Mac fast-set 3/3, `--i18n` OK, `add_test=12`; 4 новых integration-кейса, старые
      тесты не изменены — 0 удалённых строк. Покрыто: `Session` API
      `beginPluginAutomationWrite(target, error, persist=true)`, `updatePluginAutomationWrite(target,
      normalisedValue, error)`, `endPluginAutomationWrite(target, error)`,
      `isPluginParameterAutomationRecording(target)`, `getPluginParameterAutomationValue(target)`
      (normalised 0..1); `AutomationWritePass` с plugin-целью, один пасс = одна undo-транзакция
      `Automation pass`, dirty по `getNumActionsInCurrentTransaction() > 0` + `sawRecording`,
      пустой пасс (движок ничего не записал) — без undo/save, `persist=false` — без записи, один
      save в конце; запись через движок (`parameterChangeGestureBegin/End` + `setParameter(pluginparam::
      normalisedToNative(valueRange, v), sendNotification)`, flush 10 Hz); NaN/±Inf и выход за
      0..1 — отказ с EN-ошибкой (не clamp).
- [ ] `[2-2b]` **Режимы/write-on-move (ручная проверка GUI — на сборке с 2d, см. §4e):** трек-плагин делит
      `Track::automationMode` с volume/pan; touch/write — punch-out на gesture end (`write→latch`
      движком); latch — пасс до stop; plugin-carrying play-start punch-in; в `read` / вне
      playback / при `isRecording` / `isRendering` — отказ; смена режима точки не удаляет;
      **master plugin write запрещён** (`Master plugin parameters do not support write-on-move.`),
      master-кривые read/recipe работают без write.
- [ ] `[2-2b]` **Refusals / pair-member / take-guard:** отказ: master, clip (`clipIndex>=0`),
      instrument, protected, inactive, missing, no param (ошибки резолва 2a), второй target при
      открытом пассе, volume/pan↔plugin пасс взаимоисключение, mutation API
      (`set/clearPluginParameterAutomation`, point CRUD) при открытом пассе; **linked-pair member
      plugin write разрешён** (pair-API покрывает только volume/pan; отдельный тест), volume/pan
      pair-refusal сохранён; при `isRecording` (concert/studio take) write API отказывает
      (suspend/restore `writingAutomation`); offline-render resume; `!edit->isRendering()` в
      finish-таймере и guard'ах begin/update.
- [ ] `[2-2b]` **Follow-ups (ревью, не блокеры):** m1 зеркалировать детект play-start punch-in с
      движком (движок `punchInWriteParams` может писать любые `hasAutomationPoints()` на
      Write-треке, вкл. инструмент/clip/protected-кривые в чужом Edit; Session-детект их не
      видит → документировать/зеркалировать; обсудить запрет структурных plugin-операций во
      время открытого пасса); m2 `samePluginWriteTarget` не учитывает `typeId`/`vendor`/`name`;
      m3 тест «protected» — осмысленная проверка; m4 формулировка «пустой пасс»; m5 тест-гэпы
      latch re-arm (`end → begin → update → end`), adoption auto-punch пасса плагин-жестом; m6
      nit `isRendering()` guard для прямых stop/pause/suspend; m7 хрупкость тестов на подстроки
      ошибок.

## 4e. P2-2d: plugin parameter UI (FX-чип/поповер, plugin-лейн, FX ParamRow, mixer badges) — **доставлено merge `4735bd4`**

**Статус:** **доставлено merge `4735bd4`** (`merge: P2-2d plugin parameter UI — lane FX picker, FX
ParamRow, AUTO/WR badges (FR-AUT-6/8)`; `--no-ff --signoff`; ветка `feat/p2-2d-plugin-ui` от `main`
`e5ec6f4` (UX-спека): `added2b` (`backend follow-ups and lane target model`) + `a727faf` (`FX
parameter lane picker, FX ParamRow AUTO/WR badges and mixer plugin badges`) + `e9cd17a` (`P2-2d
review — refuse FX-row gesture fallback, mixer AUTO 54 px threshold, minors`) + `e9184eb`
(`test(studio): isolate P2-2d FX-row refusal test from external plugin state-flush undo stray`)).
Ревью: 1-й раунд **`changes requested`** на `a727faf` (блокер B1 — отказ
`beginPluginAutomationWrite` в FX-строке проваливался в статический путь/ломал `Automation pass`;
мажор M1 — порог `AUTO` 62 px vs канон 54; миноры) → фикс `e9cd17a` → дельта-ревью **`approve
with comments`** (B1/M1 закрыты; миноры в follow-up) → на гейте ASan выявлен over-constrained тест
B1 (`getUndoDescription` после `save()` с external-кривой: `ExternalPlugin::flushPluginStateToValueTree`
добавляет пустое undo-действие — pre-existing) → фикс теста `e9184eb` (разделение builtin/external
сессий) → гейт 2 на `e9184eb` (Linux-105): **Release 12/12 `387.21 s`** + **ASan 12/12 `448.98 s`**
(ASan-сборка полная 1309 s; Release build 146 s). **В установленную сборку `f52f156` не входит**;
новая dmg — по решению владельца (после 2d/2e). Проверки — на копии в `$TMPDIR/raw-radio-p2/` и
на сборке из `main` (`4735bd4`+); оригиналы `~/concerts/*` не трогать. Ручной прогон — после
установки новой dmg (сейчас — на сборке из `main`).

- [ ] `[2-2d]` **Автотесты (ветка, доставлено `4735bd4`):** unit **245 / 185 437**; integration
      `automation:*` **37/37 (2 032)**, `fx panel*` **2/2 (174)**, `automation fx picker:*`
      **1/1 (41)**, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196),
      `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `plugin transfer*` 13/13 (462); Mac
      fast-set 3/3, `python3 tools/check_ui_ascii.py src --i18n` OK, `add_test=12`. Покрыто: no-op
      `set/clearPluginParameterAutomation` (ε time 1e-9/value,curve 1e-6) без undo/save/restart;
      ε `valuesClose` (Inf/NaN → false) в `setPluginParameterValue`/builtin/master setter; external
      identity trim + case-insensitive; `ExternalPluginParameterUndoAction::perform == false` →
      ошибка без save/notify; `formatPluginParameterValue`; `serializePluginParameterTarget`/
      `resolvePersistedPluginParameterTarget` (строгий percent-кодек: `%FF`/`%00`/invalid UTF-8 →
      отказ); `curveTargetForLane`; mixer-хелперы; `!isRendering()` guard в
      `pause()/stop()/suspendAutomationWriteForRecording()` (+ таймер); throttle `Auto_PassRecorded`
      300 мс (`shouldReportPassRecorded`); инвалидация lane-кэша после сцены
      (`sceneChangeInvalidatesLaneCache`); B1 70 assertions, picker 41.
- [ ] `[2-2d]` **Трек-лейн — `FX ▾` и поповер:** в заголовке трек-лейна чипы `[Vol][Pan][FX ▾]`
      (мастер — `[Master Vol][Master Pan][FX ▾]`, pair — без FX; overflow `FX→Pan→Vol`, при
      нехватке текста чип скрывается, левее gutter+4 не заходит). Клик по `FX ▾` открывает
      поповер 280×≤320: заголовок `Automation parameter`, группы builtin/external (дизамбигуация
      `(k)` при одинаковых отображаемых именах), строки 24 px, галочка активного, скролл при
      >320 px, клавиатура `Up/Down/Enter/Esc`, закрытие кликом вне/повторным кликом/сменой
      трека/лейна/busy; пустое состояние `No automatable plugin parameters.`; bypassed/inactive/
      missing/instrument в список не попадают. Выбор строки делает plugin-параметр активным
      (`Vol`/`Pan` off), сбрасывает выбранную точку, **режим не меняет**; повторный выбор
      `Vol`/`Pan` возвращает; `ui.automationFxTarget`/`ui.automationMasterFxTarget` переживают
      перезапуск; неразрешимая цель → лейн на `Vol` без перезаписи ключей.
- [ ] `[2-2d]` **Plugin-лейн:** ось normalized `0..1` линейна (сетка 0/0.5/1 без подписей); gutter
      2 строки (`AUTO TRK n` / `FX <param>`); add/drag/Delete/ручка Безье/Linear/Clear — по одной
      undo (как Vol/Pan, через plugin-kind); Shift/Esc/snap; readout из
      `formatPluginParameterValue` (единицы плагина; fallback `0.37`), кэш не в `paint()`;
      empty/orphan/busy scrim — существующие состояния; live `WR` при записи/пассе; при
      `isRecording()` точки редактируются, запись отклоняется.
- [ ] `[2-2d]` **Master-plugin:** лейн открывается (master-лейн), кривая/точки редактируются и
      читаются; селектор режима всегда disabled + тултип `Master plugin: no write-on-move`; `WR`
      не появляется; режим мастера (volume/pan) и `Track::automationMode` не меняются.
- [ ] `[2-2d]` **FX-окно, builtin `ParamRow`:** строка 54 px сохранена (label 150, Reset 52×22),
      бейдж `AUTO`/`WR` 24–34×14 под label слева; клик по `AUTO` открывает лейн на этом
      треке/master и параметре (режим не меняется; повторный клик не закрывает); drag слайдера
      при play в `Touch`/`Latch`/`Write` пишет пасс через `begin/update/endPluginAutomationWrite`
      (один undo `Automation pass` + один save, `WR`, live-кривая; ошибка → EN/`Auto_WriteFailed`);
      `Read`/стоп — статика (+`Auto_NotPlayingHint` при режиме ≠ Read и остановленном); отказ
      `begin` (открытый пасс другого target/`locked`/резолв) **не** проваливается в static: нет
      save/undo/смены значения, пасс A жив; master-plugin — только статика + тултип/подсказка
      `Auto_MasterPluginNoWrite`, `WR` нет.
- [ ] `[2-2d]` **FX-окно, external:** в right header чипы вида `[Editor][Automation]` (только
      external-эффект Track/Master; не clip/instrument/missing); `Editor → Automation` скрывает
      редактор (`setVisible(false)`), не уничтожает (состояние/окно/`Embed`/`Retry` сохранены),
      возврат показывает без пересоздания; по умолчанию `Editor` при доступном редакторе, иначе
      `Automation`; вид `Automation` — строки 28 px (`AUTO`/`WR`, label 150, normalized slider
      0..1, readout 88, тултип `paramID`), пустой каталог → `No automatable parameters.`; drag
      слайдера — write/static как у параметра трека, master — статика + подсказка, без `WR`;
      clip-источник — без `Automation`-вида и без `AUTO`.
- [ ] `[2-2d]` **Микшер:** бейдж `AUTO`/`WR` — min **24 px** (16–23 px не рисуются), скрыт на
      стрипах **< 54 px** (`autoBadgeMinStripWidth = 24 + 2 + 12 + 2 + 14`; на стрипах 54–61 px
      бейдж виден), `B ≥ 12`/`FX ≥ 14` не сжаты ниже минимумов; `armed` при открытом лейне/режиме
      ≠ Read/наличии plugin-кривой; `WR` при записи volume/pan или любого plugin-параметра трека
      (мастер — только volume/pan); клик — прежний (открыть/закрыть лейн на текущем параметре/
      fallback `Vol`).
- [ ] `[2-2d]` **RU-строки и EN ASCII:** все 49 ключей `Auto_*` (10 новых #40–#49: `Auto_ParamFx`,
      `Auto_FxChipTip`, `Auto_FxPickerTitle`, `Auto_FxPickerEmpty`, `Auto_FxRowAutoTip`,
      `Auto_FxRowWriteTip`, `Auto_MasterPluginNoWrite`, `Auto_FxViewEditor`, `Auto_FxViewAutomation`,
      `Auto_FxParamsEmpty`; существующие 39 не переименованы); RU в `UiTranslationsRu.cpp` влезают
      в слоты (§5.3 UX-спеки); `python3 tools/check_ui_ascii.py src --i18n` → OK.
- [ ] `[2-2d]` **Follow-ups (ревью, не блокеры):** n1 статус-ошибка для `locked`-отказа; n3 мёртвая
      декларация `endRowGestureFor`; n4 ужесточить static-ветку `applyParameterLive`; n5 nit
      `fxPluginParamLabel`; m10 кэш обходов в `MixerPanel::paint`/`FxPanel` 5 Гц; тесты —
      сохранение `embeddedEditor` при Editor↔Automation (нет external с редактором), `WR` микшера
      через панель, end-to-end double-toast, UI-тест тика m1. Наблюдение:
      `ExternalPlugin::flushPluginStateToValueTree` пишет state-чанк через `UndoManager` и добавляет
      пустые undo-действия (pre-existing, учтено в тесте `e9184eb`).

## 5. P2-1d: рендер с автоматизацией

- [ ] `[1d]` **Рендер ≥ 1 дБ RMS:** на копии сессии с треком (например, `mic`) создайте
      volume-кривую: первая половина клипа `0 dB` (точка на верху/у `0`), вторая — `-12 dB`
      (две точки, линейный спад или ступень); экспортируйте регион/сессию WAV (обычный путь
      экспорта). Измерьте RMS двух половин (`ffmpeg -i out.wav -af volumedetect -f null -` или
      `raw-radio-studio --measure out.wav`): разница **≥ 1 дБ** в правильную сторону (вторая
      половина тише).
- [ ] `[1d]` **Автоматизация не запекается в статику:** после рендера проверьте, что фейдер
      трека/кривая в проекте не изменились; повторный рендер с той же кривой даёт тот же
      результат; если кривую удалить (`Delete curve`) — экспорт снова слышен ровно (уровень
      возвращается к статике).
- [ ] `[1d]` **Master-volume кривая в рендере:** кривая на `Master Vol` (спад `-12 dB` во
      второй половине) → экспорт тише во второй половине ≥ 1 дБ RMS; master mute (флаг) в
      проект-рендер не запекается отдельно от кривой (mute не «лечит» кривую и не попадает в
      кривую).
- [ ] `[1d]` **Pan-кривая в рендере (стерео-источник):** спад/сдвиг панорамы в правый/левый
      канал во второй половине → в экспорте L/R балансировка меняется предсказуемо.
- [ ] `[1d]` **Регресс экспорта без автоматизации:** проект без кривых экспортируется
      идентично прежней сборке (уровень/длительность).

## 6. Известные ограничения P2 (ожидаемое поведение, не баг приёмки)

- режим — один на трек (громкость и панорама делят `Track::automationMode`); у мастера свой;
- `Write` → `Latch` на отпускании — движковое поведение; авто-переключение попадает в undo
  пасса (§7 UX-спеки);
- `Write` с пустой кривой не стартует на play-start (нужно движение), т.к. движок прокалывает
  только параметры с точками;
- точки из рецепта выше `+6 dB` рисуются у верхней границы полосы, readout показывает
  фактическое значение; редактирование в лейне ограничено `+6 dB`;
- нет мультивыделения/копирования точек, reorder drag'ом, edge-snap к клипам/маркерам;
- нет лейна/бейджа на return-шинах; автоматизация параметров плагинов (P2-2: 2a core + 2c рецепт
  v5 + 2b write-on-move + 2d UI в `main` — `a666dee`/`56ca1ba`/`8ea56b9`/`4735bd4`, в установленную
  `f52f156` не входят): clip-плагины и инструменты вне v1, master-plugin без write/`WR`, pair-лейн
  без `FX`-чипа; приёмка 2d — §4e;
- автоскролла при drag точки нет; точки в пределах ~2 px по времени на широком зуме
  считаются одной при добавлении;
- ошибки движка `src/studio` в RU-интерфейсе остаются EN (P0.5b).

## 7. Автотесты (справочно, план P2)

```bash
scripts/local-macos-build.sh --test              # fast-set 3/3
python3 tools/check_ui_ascii.py src --i18n       # ui-ascii: OK / ui-i18n: OK
# канон: гейт 2 на 105 — Release + ASan ctest 12/12
```

**Факт (`b8fd611`, ветка `feat/p2-1a-automation-core`, доставлено `f95bbd2`; автор `[прогон]`):** unit **230 / 84 016**
(новые `automation map: volume converter extremes and round-trip (FR-AUT-2)`, `…pan…`,
`…validation and linked-pair pan expansion (FR-AUT-1/2/5)`); integration `automation:*`
**10/10 (422 assertions)**, регресс 59/59 (2 088) / 67/67 (2 421): `automation: track pan and
master curves round-trip, undo and honour persist (P2-1a)`, `automation: linked pair volume and
pan curves stay together with one undo (FR-AUT-1)`, `automation: linked pair pan offsets at
clamp edges stay a valid pair (P2-1a)`, `automation: static pan/gain setters preserve curves
(P2-1a)`, `automation: undo and redo keep the full stack when the explicit value differs
(P2-1a)`, `automation: linked pair with the second member as lead still reads and trims pan
shifts (P2-1a)`, `automation: master mute silences the render even with a master volume curve
(P2-1a)`, `automation: master mute fails closed when the mute node cannot be created (P2-1a)`,
`automation: an orphan curve still opens, warns and is preserved (FR-AUT-7)`, `automation: pan
and master curves change the render (measured >= 1 dB RMS)`; Mac fast-set 3/3, `check_ui_ascii
--i18n` OK, `add_test = 12`. **Gate 2 on `b8fd611`:** Release **12/12** (`361.49 s`), ASan **12/12** (`413.34 s`)
on 105 (gate on `8e5cad0` before the fix: Release 12/12 `359.71 s` + ASan 12/12 `410.05 s` — not
canonical).

**Факт P2-2a (`0ee88b9` + test fixes `dcb3063`/`2b07f75`, ветка `feat/p2-2a-plugin-automation-core`,
доставлено `a666dee`; автор `[прогон]`):** unit **243 / 183 904**; integration `automation:*`
**29/29 (1 450)**, регресс **100/100 (4 846)**; Mac fast-set 3/3, `--i18n` OK, `add_test = 12`.
Гейт 2 на `2b07f75`: Release 12/12 (`375.97 s`), ASan 12/12 (`434.23 s`); ASan на
`0ee88b9`/`dcb3063` падали на UAF в тесте — не прод-код.

**Факт P2-2b (`c355aee`, ветка `feat/p2-2b-plugin-write`, доставлено `8ea56b9`; автор `[прогон]`):**
unit **244 / 184 132**; integration `automation:*` **33/33 (1741)**, `mix recipe v5:*` 5/5 (368),
`mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `plugin transfer*`
13/13 (462); Mac fast-set 3/3, `--i18n` OK, `add_test = 12`; 4 новых integration-кейса (33
`automation:*` всего; старые тесты не изменены — 0 удалённых строк). Гейт 2 на `c355aee`: Release
12/12 (`385.04 s`, build 132 s), ASan 12/12 (`444.56 s`) (configure→build ~1046 s; первичный
локальный ssh оборвался по 900-секундному лимиту инструмента во время ASan-сборки, удалённый
процесс продолжился, лог `ctest` подтвердил 12/12, exit 0 — не падение гейта).

**Факт P2-2c (`1fdba0d`, ветка `feat/p2-2c-recipe-v5`, доставлено `56ca1ba`; автор `[прогон]`):**
unit **244 / 184 132**; integration `mix recipe v5:*` **5/5 (368)**, `mix recipe v4:*` 2/2 (196),
`mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `automation:*` 29/29 (1451), `plugin transfer*`
13/13 (462); Mac fast-set 3/3, `--i18n` OK, `add_test = 12`. Гейт 2 на `1fdba0d`: Release 12/12
(`381.80 s`), ASan 12/12 (`438.99 s`).

**Факт P2-2d (`e9184eb`, ветка `feat/p2-2d-plugin-ui` от `main` `e5ec6f4`, доставлено `4735bd4`;
автор `[прогон]`):** unit **245 / 185 437**; integration `automation:*` **37/37 (2 032)**, `fx
panel*` **2/2 (174)**, `automation fx picker:*` **1/1 (41)**, `mix recipe v5:*` 5/5 (368), `mix
recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `plugin transfer*`
13/13 (462); Mac fast-set 3/3, `--i18n` OK, `add_test=12`. Гейт 2 на `e9184eb` (105): Release
12/12 (`387.21 s`), ASan 12/12 (`448.98 s`) (ASan-сборка полная 1309 s; Release build 146 s).
Ревью: 1-й раунд `changes requested` на `a727faf` (B1 — отказ `beginPluginAutomationWrite` в
FX-строке проваливался в static/ломал `Automation pass`; M1 — порог `AUTO` 62 px vs канон 54;
миноры) → фикс `e9cd17a` → дельта `approve with comments` (B1/M1 закрыты) → фикс теста `e9184eb`
(over-constrained B1-тест: `flushPluginStateToValueTree` добавляет пустое undo-действие —
pre-existing).

**Факт P2-1d (`ef80e71` + фикс `553e40c`, ветка `feat/p2-1d-lane-ui`, доставлено `f52f156`; автор `[прогон]`):** unit
**241 / 183 835** (+8 кейсов: pure layout/snap/hit/mapping/scroll/snap/pair/keys/i18n budgets/
EditActionLock); integration `automation:*` **24/24 (1006)** (+4 кейса, включая engine-parity 75
assertions), регресс-набор **75/75 (2702)**; Mac fast-set 3/3, `--i18n` OK, `add_test = 12`;
**Гейт 2 на `553e40c`:** Release **12/12** (`370.91 s`), ASan **12/12** (`427.92 s`) на 105 (гейт на `ef80e71` до фикса: Release 12/12 `370.24 s`, ASan 11/12 — флейк `playback_selftest`, на `553e40c` прошёл — не канон). Фикс `553e40c` (ревью): M1 — engine Bézier parity
(`curve*2` в `bezierPoint`; `autocurve::valueAt` vs `te::AutomationCurve::getValueAt`,
`shapeHandle` vs `getBezierHandle`, ±0.25/±0.5/±0.75/±1), M2 — `layoutTrackFxRow` (резерв
`bypassMin 12 + fxMin 14 + gaps`, `AUTO` скрыт при <16 px, B/FX минимумы сохранены на
38/46/50/60/70/100; unit), minors (bounds `selectedTrackIndex` после undo/redo, no-op
`move`/`setCurve` без undo/save, кэш `AutomationCacheKey`/`automationCacheDirty`, `pointAt`/без
копии вектора в `paint`, один бейдж `AUTO→WR`, сброс `Auto_PointReadout` после `mouseUp`,
`nextIndexAfter >=`, удалены `laneEmpty`/`isValidGrid`/дубль, тултипы не на disabled/orphan,
hover без `refreshTimelineWindow`).

**Факт P2-1b (`5e77759`, ветка `feat/p2-1b-modes-write`, доставлено `1fdc21e`; автор `[прогон]`):** unit
**233 / 84 450** (`automation modes:*`, `ui text: automation write*`); integration `automation:*`
**20/20 (737 assertions)**, регресс **47/47 (2 454) / 13/13 (553)**; покрыто: режимы/reopen/
persist/undo, force read/write flags, touch/write pass + одна undo + undo всего пасса + redo,
`write→latch` (трек/мастер), latch до stop, read не пишет, offset pan/master одна undo,
`persist=false`, `isRecording` guard, pair refusal write/offset, M1/M2 регрессы, offline render
resume, второй undo, update вне пасса/stop. Mac fast-set 3/3, `--i18n` OK, `add_test = 12`. Гейт
**Гейт 2 на `5e77759`:** Release **12/12** (`371.60 s`), ASan **12/12** (`421.95 s`) на 105
(на `110f773` до фикса: Release `366.91 s` + ASan `421.01 s` — не канон).

**Факт P2-1c (`85f0e63`, ветка `feat/p2-1c-recipe-v4`, доставлено `08f37c4`; автор `[прогон]`):** unit
**231 / 84 201** (новый `mix recipe v4` unit — **185 assertions**: parse/write/reject в `<4`/
minimal version/NaN/`MixFileModel` v4); integration 4 новых — `mix recipe v4:*` **2/2 (196)**,
`automation:*` **12/12 (472)**, регресс recipe v1–v3/scenes/`clipEdits`/plugin transfer passed;
Mac fast-set 3/3, `--i18n` OK, `add_test = 12`. Предсуществующее Mac-падение `bypass: autosave
lifts and restores the monitoring bypass` (`test_integration.cpp:27295`) — не регресс (падает и
на базе/старом 105). **Гейт 2 на `85f0e63`:** Release **12/12** (`363.30 s`), ASan **12/12**
(`415.24 s`) на 105.

**Факт P2-1e (`e9672f3` + фикс `2c9a180`, ветка `feat/p2-1e-verification` от `main` `762f4da`,
доставлено merge `fdf16e6`; автор `[прогон]`):** только `tests/test_integration.cpp` (+655);
ревью `code-reviewer`: **`approve with comments`** на `e9672f3` (блокеров/мажоров нет; миноры
m1–m4 закрыты `2c9a180`: структурная проверка `notes.json` — перезапись через маркер, `REQUIRE`
existence/non-empty, JSON `routing`/`markers`/`linkGroups`, рекурсивно нет
`points`/`paramID`/`paramId`; повторный reopen orphan-ghost'ов — третий open, оба ghost'а +
`count==2` + валидные кривые; комментарий pair-pan margin ~7.2 дБ; pair volume
`Approx(12.0).epsilon(0.15)`). **ASan-гейт на `2c9a180` (105, инкрементально):** `ctest`
**12/12**, **`521.51 s`** (integration `471.41 s`, unit `3.50 s`); targeted ASan `automation:*`
**42/42 (2 272)**. Release (105): unit **271 / 193 303**; новые P2-1e **5/5 (262 assertions)**;
`automation:*` **42/42 (2 273)**; регресс **80/80 (7 497)**; Mac fast-set 3/3; `--i18n` OK;
`add_test=12`. **5 новых тестов:** (1) `track volume and linked pair curves change the render
(measured >= 1 dB RMS, P2-1e)` — track volume 12.00 дБ, pair volume 12.00 дБ, pair pan ±1 shift
7.23 дБ; (2) `curves and modes survive reopen and a moved session directory (FR-AUT-7, P2-1e)` —
копия каталога, удаление оригинала, open с нового пути (`sourceFile.existsAsFile()`),
`notes.json` без второй копии кривых; (3) `orphan curves on the master and a linked pair still
open, warn and are preserved (FR-AUT-7, P2-1e)` — оба warning, `count==2`, переживают третий
reopen; (4) `master mute silences the render with a master pan curve (P2-1e)` — peak < 0.001,
кривая не тронута; (5) `a muted track renders silent with a volume curve and solo keeps the
curve (P2-1e)` — un-solo возвращает уровень. Прод-багов нет; новый тест падал SIGSEGV из-за
удержания `VolumeAndPanPlugin::Ptr` через `session.close()` — исправлено тестовым скоупом (как
P2-2a); существующие тесты не ослаблены (0 удалений). **Приёмка P2** — ручная, на установленной
`f52f156` (позже/новой сборке); чек-лист `[1a]`–`[1e]` + `[2-2a]`–`[2-2d]` остаётся в силе.

Планируемые к 1b/1d/1e (ещё не в коде) — **историческая запись; 1b/1d/1e доставлены (`1fdc21e`/`f52f156`/`fdf16e6`)**: `AutomationLaneLayout` — регрессия против
`computeLaneRects`/`laneIndexAtY` без флагов, вставка строки 64 px, `maxScrollOffset`,
`rowAtY`, `minGap`, snap-формат, форматеры readout (`-6.2 dB`/`-inf`/`L 35`/`C`/`R 40`),
`EditActionLock::lockedPanels` содержит `"automation"`, бюджеты RU новых ключей `Auto_*`;
integration: `automation: mode persists across reopen`, `automation: write pass is one undo
step`; рецепт v4.
