# Ручное тестирование C3: объединённое окно FX (Track/Clip, встроенный редактор, пикер)

Практический чек-лист ручной приёмки **C3 пакета (a) «Внешние плагины как встроенные»** — окно
`FxPanel` с источниками Track/Clip, встроенным нативным редактором VST, встроенным пикером плагинов,
лимитом 5 на клип, busy-lock и запоминанием размера окна. Основа: [`UX_FX_WINDOW.md`](UX_FX_WINDOW.md)
§5 (22 критерия), реализация — `src/ui/FxPanel.{h,cpp}`, `src/ui/FxWindowModel.h`,
`src/ui/MainComponent.{h,cpp}`, `src/studio/Session.{h,cpp}`, `src/studio/AudioEngine.{h,cpp}`.

**Сборка:**

| Что | Значение |
|---|---|
| Приложение | `/Applications/raw-radio-studio.app` (версия **0.1.3**) |
| Артефакт C3 | `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **14 514 040 B**, mtime **2026-12-16 19:44:41**, sha256 `a8588d7a6fd9555c2e0f0b29be0e54eb73ae3a3c2a474648c1800bdd65dd9a16`; бинарь `Contents/MacOS/raw-radio-studio` sha256 `81ac57060004ef7807b12f097920ae6c34ae71b2c11bc0c3a105a2bf613732e1` (сборка из кода `160867c`) |
| Проверка версии | `raw-radio-studio --version` → `raw-radio-studio 0.1.3  (JUCE 9.0.3, Tracktion Engine 3.5.0)` |
| Статус | **installed — awaiting owner acceptance** (установлено 2026-12-16; приложение после установки не запускалось) |
| Откат | `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261216T164449Z/` |

> **Как понять, что установлена именно C3-сборка:** откройте FX на любом треке — в заголовке
> должны быть сегменты **`Track` | `Clip`** и новый заголовок `FX - TRK n <имя>`; в старой
> C2-сборке окно `FxPanel` 760×500 без Track/Clip.

**Источник C1/C2:** сценарии external state в сценах/рецептах и CLI (`--apply-mix`,
`--export-regions`, `--export-stems --region`) — в [`MANUAL_TEST_C1_C2.md`](MANUAL_TEST_C1_C2.md);
C3 новых CLI-флагов не добавляет.

---

## 1. Безопасность и подготовка

> **НЕ трогать боевой `~/concerts/concert-2026-12-12`** — ни в GUI, ни CLI. Все проверки — на
> копиях в `$TMPDIR`; `raw/` в копиях read-only, меняется только `studio/`.

```bash
export WORK="${TMPDIR%/}/raw-radio-c3"
mkdir -p "$WORK"
export APP="/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio"
"$APP" --version
shasum -a 256 "$APP"
# сверить с HANDOFF_MIX_MASTERING.md §1: 81ac57060004ef7807b12f097920ae6c34ae71b2c11bc0c3a105a2bf613732e1
```

`--help` у бинаря нет; `"$APP" --open-project` без значения печатает usage. Полный список флагов и
их семантика — `MANUAL_TEST_C1_C2.md` §1.

Маленькая копия (рекомендуется для всех GUI-шагов; **109 MB**, 3 канала `mic`/`room_l`/`room_r`,
длина 231.408 с, изначально 0 регионов и 0 клип-плагинов):

```bash
cp -R ~/concerts/rap-061226-nik-7 "$WORK/rap-c3"
```

Для сцен/region-экспорта создайте два региона на копии (секунды; без `--verify` пишет в
`studio/` копии) и разбейте клип трека `mic` на два (для Clip-режима и проверки исчезновения
клипа):

```bash
"$APP" --open-project "$WORK/rap-c3" --add-region 10:20 --add-region 30:40
# ожидается: в конце вывода ... authored: 0 marker(s), 2 region(s); exit 0
```

Опционально (тяжёлый концерт — только APFS-клон, если хотите проверить на реальных 8 регионах и
`Reverb`-возврате с Dragonfly):

```bash
cp -Rc ~/concerts/concert-2026-12-12 "$WORK/concert-2026-12-12"   # clonefile, блоки общие
```

Открыть копию в GUI: приложение `/Applications/raw-radio-studio.app` → тулбар **Concert** (иконка
`waveform`) → **Open concert session...** → выбрать **`$WORK/rap-c3`** (не оригинал).
Ожидается сессия с 3 треками и 2 регионами в панели **Markup**.

**Подготовка клипов (до открытия FX):**

- [ ] В аранжировке выбрать клип на треке `mic` (Track 1), поставить плейхед примерно на 60 с
      (клик по линейке) и нажать **`S`** (кнопка-ножницы «Split the selected clip at the playhead»).
      На треке `mic` станут два клипа: `mic  0:00.0-1:00.0` (примерно) и второй до конца.
- [ ] Нажать кнопку **Save session** (иконка дискеты в тулбаре).

Имена и время клипов в `clipBox` строятся как `formatClipTime`: `M:SS.s` (например, `0:12.5`,
`2:05.3`), строка клипа — `имя  start-end`.

---

## 2. Окно FX: открытие, Track/Clip, клипы

- [ ] Выбрать трек `mic` (Track 1) в аранжировке/микшере; открыть FX — кнопка **FX** в тулбаре
      (иконка `arrows-horizontal`) или **FX-чип** на полосе трека в микшере.
      Ожидается: окно FX по центру главного окна, **1000×640** (первый запуск/дефолт),
      заголовок `FX - TRK 1 mic`, чипы **`Track` | `Clip`**, активен `Track`, под заголовком
      подсказка `Effects on TRK 1 apply to the whole track.`, слева `Chain (N)`.
- [ ] Закрыть окно (`Close` или `Esc` в хроме). Открыть снова: источник снова **`Track`**
      (не запоминается — решение владельца), даже если до закрытия был Clip.
- [ ] Нажать **`Clip`**: появляется `clipBox` со списком аудиоклипов трека (у нас два: до и после
      split; имена + время), счётчик **`N/5`**, подсказка `Effects on this clip apply only while
      it plays (max 5 plugins).`, слева `Chain (N/5)`.
- [ ] Переключить `clipBox` между двумя клипами: цепь/счётчик меняются для выбранного клипа.
      MIDI-клипы в `clipBox` — disabled с пометкой (если у трека есть MIDI-клип; в `rap-c3` его
      нет — проверяется на сессии с MIDI-клипом).
- [ ] Нажать **`Track`**: `clipBox` и счётчик скрываются, возвращается цепь трека.
- [ ] При открытом FX переключить выделенный трек в аранжировке (например, `room_l`): окно следует
      за выделением (заголовок `FX - TRK 2 room_l`), источник сохраняется (Track остаётся Track;
      Clip — выбирает аудиоклип нового трека).

---

## 3. Built-in: `Add built-in`, слайдеры + guidance, undo/redo

- [ ] В режиме **Clip** выбрать первый клип трека `mic`; в выпадающем `builtinBox` выбрать
      **`Low-pass filter`** (displayName из `rrs::builtin::effects()`; список: `Reverb`, `Delay`,
      `Chorus`, `Phaser`, `4-band EQ`, `Compressor`, `Low-pass filter`, `Pitch shift`) и нажать
      **`Add built-in`**.
      Ожидается: строка в цепи с номером и бейджем **`Built-in`**, выделена; статус
      `Added Low-pass filter.`; счётчик `1/5`, `Chain (1/5)`; справа — слайдеры параметров с
      **guidance**-полосой (зелёная typical-зона, красная вне, default-тик, tooltip, `Reset`),
      footer `Drag = one undo step. Double-click or Reset = default.`
- [ ] **Проверка параметров при открытии (FX-фикс `833cf2f`):** слайдеры built-in **сразу**
      показывают применённые значения из Session (не дефолт/середину до первого drag); если
      значение было изменено ранее и сохранено — после повторного открытия/перезапуска видно то
      же значение, что в проекте. После drag/undo/redo значения обновляются согласованно; при
      переключении сцены/региона видимые слайдеры built-in обновляются без ручного вмешательства;
      смена сцены/undo не порождает лишних `save`/`undo`-шагов/сообщений change.
- [ ] Перетащить слайдер `frequency` (или другой) — звук/значение меняется; отпустить.
      Нажать **`Cmd+Z`** (фокус в хроме окна FX): drag откатился одним шагом; **`Cmd+Shift+Z`** —
      вернулся. Двойной клик по слайдеру (или `Reset`) — значение default.
- [ ] Повторить `Add built-in` на треке (режим `Track`, например `Reverb`): вставка в цепь трека;
      бейдж `Built-in`, статус `Added Reverb.`; на клипе этот плагин не появляется.
- [ ] Выбрать built-in на клипе и нажать **`Remove`**: строка исчезает, статус
      `Removed Low-pass filter. Undo: Cmd/Ctrl+Z.` (или macOS-вариант подсказки `Undo: ...`);
      **`Cmd+Z`** возвращает строку и параметры. Удаление built-in — отдельный undo-шаг.
- [ ] В `Track`-режиме проверить, что `Add built-in`/`Remove` работают так же (без лимита 5).

---

## 4. `Add plugin...` — встроенный пикер (Dragonfly Hall Reverb)

На этой машине установлен VST3 `Michael Willis and Rob vd Berg | Dragonfly Hall Reverb` (см.
`--list-plugins`: `plugins listed: 42`).

- [ ] В режиме **Track** (или Clip) нажать **`Add plugin...`**.
      Ожидается: модальная карточка поверх окна FX, заголовок `Add plugin - TRK 1 mic` (или
      `Add plugin - Clip "<имя клипа>"`), поле **`Search plugins...`**, кнопка **`Scan`**,
      список известных эффектов (строка `vendor / name  (VST3)`), кнопки **`Insert`** / **`Cancel`**.
      `Insert` disabled, пока строка не выбрана; в списке только эффекты.
- [ ] Ввести в поиск `Dragonfly` — список фильтруется; выбрать строку
      `Michael Willis and Rob vd Berg / Dragonfly Hall Reverb  (VST3)` и нажать **`Insert`**.
      Ожидается: пикер закрылся, в цепи появилась строка `Michael Willis and Rob vd Berg / Dragonfly
      Hall Reverb` с бейджем **`VST`**, статус `Added ...`, справа открылся **встроенный редактор**
      плагина; счётчик вырос (для клипа — `N/5`).
- [ ] Открыть `Add plugin...` снова → **`Cancel`**: пикер закрывается без вставки.
- [ ] Открыть снова → **`Esc`** (фокус в поиске или в пикере): пикер закрывается без вставки.
- [ ] Открыть снова → клик по затемнённому фону вне карточки (scrim): пикер закрывается.
- [ ] Открыть снова → выбрать плагин и **двойной клик** по строке: вставка происходит, пикер
      закрывается.
- [ ] Нажать **`Scan`**: кнопка меняет текст на `Scanning...`, подсказка показывает
      `Scanning... N plugins known`; по завершении список обновляется, кнопка снова `Scan`.
      `PluginBrowser` (панель **Plugins**) при этом не менялся.
- [ ] Если открыть пикер в Clip-режиме и мысленно/программно сменить трек/клип/источник —
      пикер закрывается (по коду); визуально достаточно проверить, что вставка идёт в текущий
      источник и не утекает на трек при Clip-выборе.

---

## 5. Встроенный нативный редактор VST: ресайз/скролл, подписи

- [ ] Выбрать в цепи Dragonfly Hall Reverb: справа — нативный редактор плагина в рамке 1 px /
      inset 8 px, **без перекраски** чужого UI. Footer: `Native editor - changes are saved with the
      project and are not undoable.`
- [ ] Изменить параметр в редакторе Dragonfly (любой заметный, например размер/микс — на выбор),
      нажать кнопку **Save session**, закрыть окно FX и/или переоткрыть сессию (Concert → Open
      concert session... → та же копия). Открыть FX на том же треке/клипе, выбрать Dragonfly:
      значение параметра должно сохраниться (плагин восстановлен из сохранённого состояния).
- [ ] Изменить параметр в редакторе и нажать **`Cmd+Z`** при фокусе **внутри** редактора: хост не
      перехватывает клавиши (клавиши у плагина); откат studio-undo к нативному редактору не
      применяется (подсказка в окне это прямо говорит). После `Save session` правка сохраняется.
- [ ] Ресайз окна FX: тянуть правый/нижний край (6 px) или угол (12 px); минимум **840×560**,
      максимум — область главного окна `reduced(20)`. Для редактора:
  - fixed-size редактор — показывается в своём нативном размере, **центрируется по горизонтали
    сверху**, при нехватке места появляются полосы прокрутки по осям;
  - resizable редактор — заполняет viewport в пределах своего constrainer.
- [ ] Проверить отсутствие обрезаний/наложений заголовка: `FX - TRK n ...` слева, а `Track | Clip`,
      `clipBox` и `N/5` — в правой полосе; при узком окне заголовок обрезается, но не залезает под
      контролы (проверка title-row — в unit-тесте `fx window: title row reserves the control strip
      on the right (no overlap)`).

---

## 6. `Open in window` / `Bring to front` / `Embed` и один редактор на инстанс

- [ ] Выбрать Dragonfly; в шапке правой зоны нажать **`Open in window`**.
      Ожидается: встроенный редактор исчезает, открывается отдельное окно плагина; справа —
      карточка **`Editor is open in a separate window.`** с кнопками **`Bring to front`** и
      **`Embed`**; `Open in window` в шапке скрыта/неактивна.
- [ ] Нажать **`Bring to front`** — отдельное окно поднимается на передний план (нового окна не
      появляется).
- [ ] Закрыть отдельное окно плагина его крестиком (title bar close): в течение ~200 мс poll
      обновится состояние; окно FX снова показывает встроенный редактор (или карточку `Retry` при
      ошибке создания); двойного редактора нет.
- [ ] Снова `Open in window` → нажать **`Embed`**: отдельное окно закрывается, редактор снова
      встроен в окно FX; повторный `Open in window` снова открывает **одно** отдельное окно.
- [ ] Проверить путь через панель **Plugins**: при живом встроенном редакторе трека открыть
      **Plugins**, выбрать тот же плагин и нажать **`Open`** — встроенный редактор сначала
      освобождается, открывается одно отдельное окно (второго редактора нет).
- [ ] То же для клипа: в режиме `Clip` выбрать Dragonfly на клипе и проверить
      `Open in window` / `Embed` (слот клип-редактора; тесты
      `fx editor slot: separate window, Embed, close and clip plugins`).

---

## 7. Remove (built-in / external) и undo

- [ ] Выбрать внешний Dragonfly в цепи (встроенный редактор виден) и нажать **`Remove`**.
      Ожидается: редактор исчезает без падений/утечек, строка удаляется, статус
      `Removed <label>. Undo: Cmd/Ctrl+Z.`, выбор переходит на соседнюю строку (или пустая
      цепь). `Cmd+Z` возвращает плагин и строку; `Cmd+Shift+Z` — снова убирает.
- [ ] Нажать `Remove` на missing-строке (если есть; см. §9) — работает, редактор не создаётся.
- [ ] Ошибка удаления (если возникнет) — сообщение в статусе и в строке статуса хоста; редактор
      восстанавливается.

---

## 8. Лимит 5 плагинов на клип

Возьмите второй (чистый от плагинов) клип трека `mic` или новую копию `rap-c3`.

- [ ] В режиме **Clip** на выбранном клипе добавить 5 плагинов: например, `Add built-in` для
      `Low-pass filter`, `Delay`, `Reverb`, `Compressor` + `Add plugin...` → Dragonfly
      `Insert` (или 5 built-in). Счётчик становится **`5/5`** (warning-цвет), `Chain (5/5)`.
- [ ] Проверить: `Add built-in`, `Add plugin...` и `builtinBox` **disabled**; тултип —
      `Clip limit reached: 5 plugins (built-in + VST)`; `Remove` активна.
- [ ] Удалить один (`Remove`) → счётчик `4/5`, кнопки добавления снова активны.
- [ ] Проверить лимит в сцене/CLI (кратко): на 5/5-клипе `Store current mix as scene` в **Markup**;
      сцена содержит `clipPlugins` с 5 записями. `--apply-mix` с шестым **required** плагином на
      этот клип даёт ошибку до мутаций (`needs 6 plugin slot(s) but only 5 free ... maximum 5`,
      exit 1), а с `optional: true` — warning `is at the plugin limit (5); optional plugin skipped`
      и пропуск 6-го (exit 0). Подробные команды и JSON — `MANUAL_TEST_C1_C2.md` §4.5.
- [ ] У трека лимита нет: в Track-режиме можно добавить больше 5 (проверять по счётчику `Chain (N)`
      без `/5`).

---

## 9. Состояния: missing плагин, нет редактора, ошибка, клип исчез

- [ ] **Клип исчез:** в режиме **Clip** выбрать клип A (его имя/время видны в `clipBox`). Не
      закрывая окно FX, разделить (S) или удалить (Delete) именно этот клип в аранжировке (если
      окно перекрывает клип — уменьшите окно/потяните за край или кликните по видимому участку
      аранжировки; фокус нужен аранжировке, не FX). В течение ~200 мс poll (или по change-message)
      окно FX переключается на **`Track`**, статус:
      `Clip no longer exists (split, deleted or moved). Switched to Track.`
      Старый `clipId` больше не адресуется; выбор другого клипа в `clipBox` снова доступен.
- [ ] **Missing плагин:** воспроизводится, когда проект/сцена ссылается на отсутствующий VST
      (например, копия проекта открыта на машине без Dragonfly, или плагин удалён из системы —
      на этой машине Dragonfly установлен, поэтому **безопасно вручную не воспроизводится**;
      покрыто автотестами `fx editor slot: a missing plugin becomes available under the same key`).
      Ожидаемое UI по коду: строка с бейджем **`Missing`** (warning), карточка
      `Plugin not found.` с пояснением, редактор не создаётся, `Open in window` disabled,
      `Remove` активна. Если у вас есть такой проект — откройте копию и проверьте; `Remove` должен
      удалять строку, `Undo` возвращать.
- [ ] **Нет редактора** (`nullptr` у плагина): карточка `No in-window editor` + `Open in window`
      остаётся как fallback (для плагинов без собственного UI; на Dragonfly не воспроизводится —
      покрыто unit `fx window: action rules, picker titles and state machine`).
- [ ] **Ошибка создания редактора:** карточка `Could not create the plugin editor.` + кнопка
      **`Retry`**; повторного автоматического создания на каждом refresh нет; `Retry` пробует
      снова (покрыто unit/integration; вручную — если плагин упадёт при создании редактора).
- [ ] **Пустая цепь / нет аудиоклипов:** для трека/клипа без плагинов — `No effects on this
      track.` / `No effects on this clip.`; на треке без аудиоклипов в Clip-режиме —
      `This track has no audio clips.` (например, на MIDI/служебном треке, если есть).

---

## 10. Busy-lock во время офлайн-рендера

- [ ] Открыть FX, выбрать трек/клип с Dragonfly (встроенный редактор виден).
- [ ] Запустить рендер так, чтобы окно FX осталось открытым: кнопка **Export session to 24-bit WAV**
      в тулбаре (иконка `download-simple`) → выбрать файл в `$WORK` → начать экспорт (на `rap-c3`
      рендер быстрый; при желании — на копии концерта длиннее).
      Пока идёт рендер: окно FX остаётся видимым, фон затемнён scrim'ом с текстом
      **`Offline render in progress - editing locked`**; все контролы disabled; поверх области
      редактора — blocker (клики/клавиши в нативный редактор не доходят), сам редактор не
      уничтожается.
- [ ] После завершения рендера: блокировка снята, контролы активны, встроенный редактор жив
      (не пересоздан/не потерян), статус обычный.
- [ ] Проверить, что в busy нельзя закрыть окно/изменить цепь/открыть пикер (всё disabled).

---

## 11. Persist размера окна между запусками

> **P0-2 (`c877ab9`) изменил поведение:** окно FX теперь **перетаскивается** за заголовок и
> **ресайзится**, сохраняются **позиция и размер** (`ui.fxWindowX`/`ui.fxWindowY`/`ui.fxWindowWidth`/
> `ui.fxWindowHeight`); старые настройки без X/Y центрируются; `Esc` отменяет drag/resize. На
> сборке C3 без P0 окно по-прежнему центрируется. Полный чек-лист P0 — `MANUAL_TEST_FX_WINDOWS.md`;
> здесь — базовый C3-сценарий.

- [ ] Открыть FX; изменить размер окна за край/угол (например, 1100×700; в пределах
      `[840×560 … overlay]`). Закрыть окно FX.
- [ ] Полностью закрыть приложение (**Cmd+Q** / Quit) и запустить снова; открыть ту же копию
      сессии, открыть FX. Ожидается: окно снова того же размера (не 1000×640); на сборке с P0
      сохраняются и позиция, и размер; на C3-сборке без P0 — по центру.
- [ ] Проверить настройки приложения (не проекта):
      `~/Library/Application Support/raw-radio-studio/raw-radio-studio.settings` содержит
      `ui.fxWindowWidth` и `ui.fxWindowHeight` (с P0 также `ui.fxWindowX`/`ui.fxWindowY`); в
      `studio/session.tracktionedit` этих ключей нет (геометрия — настройки приложения).
- [ ] Уменьшить окно до минимума/раздуть и перезапустить: clamp к `840×560` / области оверлея;
      битое/отсутствующее значение (если очистить ключи в settings) → **1000×640**.

---

## 12. Фокус и горячие клавиши

- [ ] Фокус в **хроме окна FX** (не в редакторе): `Space` — play/stop, `R` — запись, `A` — arm,
      `Home` — fit, `±` — зум, `Z` — zoom-to-selection работают как раньше (гейты `HotkeyGate` не
      закрыты); кнопки окна после клика не забирают `Space` (кнопка не фокусируется по клику).
- [ ] Фокус **внутри нативного редактора** Dragonfly: клавиши (включая `Space`, `Esc`) идут
      плагину; транспорт не запускается от `Space`, окно FX не закрывается по `Esc`.
- [ ] `Esc` в хроме окна FX (не в редакторе/пикере) — закрывает окно FX.
- [ ] `Esc` в пикере — закрывает пикер (окно FX остаётся).
- [ ] `Cmd+Z` / `Cmd+Shift+Z` в хроме FX — undo/redo студии (built-in параметры/удаление/вставка);
      в нативном редакторе — плагин, не студия.

---

## 13. Клип-плагины в сценах региона (Store/Apply, live scenes)

На копии `$WORK/rap-c3` уже есть 2 региона (10–20 с и 30–40 с).

- [ ] В FX (режим `Clip`) выбрать клип трека `mic`, добавить built-in `Low-pass filter` и задать
      `frequency` заметным значением (например, `10` — сильно режет); второй клип не трогать.
- [ ] Открыть панель **Markup**; у первого региона меню строки (кнопка с иконкой скачивания,
      тултип «Export this region (mix / multitrack / stems)») → **`Store current mix as scene`**.
      Ожидается: статус `Stored mix scene on region "<label>".`; у региона появился бейдж `scene`.
- [ ] Проверить JSON-аудит сцены (например, `studio/mix/regions/<markerId>.json`):
      `"version": 2`, есть `"clipPlugins"`, в нём запись с `clipId` выбранного клипа и
      `"builtin": "lowpass"` (и `params` с `frequency`).
- [ ] Изменить `frequency` в FX на другое значение (например, `20000`); в **Markup** у того же
      региона меню → **`Apply scene`**. Ожидается: статус `Applied mix scene to region "..."`,
      значение `frequency` вернулось к сохранённому (`10`), цепь клипа не задублирована.
- [ ] В **Markup** включить тумблер **`Scenes follow regions`**. Убедиться, что активный регион
      следует за плейхедом/кликом строки (статус `Scene: <label>` или `Base mix`). Изменить
      `frequency` (при активном регионе), подождать ≥1 с (автосохранение с debounce 800 мс);
      кликнуть строку второго региона (у него нет сцены → применится `Base mix`), затем вернуться
      на первый регион → значение из его сцены вернулось; цепь/счётчик не изменились.
- [ ] Выключить `Scenes follow regions`.
- [ ] Применить сцену через GUI-экспорт региона (Markup → Export mix) — рендер применит сцену с
      clipPlugins и откатит её; для CLI-проверки см. §14.

---

## 14. CLI-проверка (кратко; подробности — `MANUAL_TEST_C1_C2.md` §4)

C3 новых флагов не добавил; проверяем, что клип-плагины, добавленные через GUI, совместимы с
`--apply-mix` / `--export-regions`:

```bash
# закрыть GUI перед CLI-командами на той же копии
# 1) экспорт всех регионов (2 региона) — сцена применяется и откатывается; в отчёте scene
"$APP" --open-project "$WORK/rap-c3" --export-regions "$WORK/c3-regions"
# ожидается: exported: 1/2 ... scene: ...; exported: 2/2 ...; regions exported: 2; exit 0

# 2) применение рецепта v2 с clipPlugins (пример built-in lowpass на клип).
#    clipId взять из копии: скрипт из MANUAL_TEST_C1_C2.md §4.1 (trackIndex 1-based).
CLIP_ID=<id_клипа_трека_1>   # подставить реальный clipId (строка id="..." у <AUDIOCLIP>)
python3 - "$WORK" "$CLIP_ID" <<'EOF'
import json, sys
w, clip = sys.argv[1], sys.argv[2]
json.dump({"version": 2, "clipPlugins": [
    {"trackIndex": 1, "clipId": clip, "builtin": "lowpass",
     "params": {"frequency": 10.0}}]}, open(w + "/recipe-lowpass.json", "w"), indent=2)
EOF
"$APP" --open-project "$WORK/rap-c3" --apply-mix "$WORK/recipe-lowpass.json"
# ожидается: mix applied: ... 1 plugins (при первой вставке) либо 0 plugins (повтор), exit 0

# 3) стемы выбранного региона (сцена применяется/откатывается)
"$APP" --open-project "$WORK/rap-c3" --export-stems "$WORK/c3-stems" --region 1 --tracks 1
# ожидается: строки прогресса, exported: stems ...; scene: <id> "<label>"; exit 0
```

После экспортов проверьте:
- `studio/session.tracktionedit` не изменился сценой (сравнить `shasum` до/после; сцена
  применяется с `persist=false` и откатывается `RegionSceneGuard`);
- `raw/` копии не тронут; сцена в Edit/аудите — как была;
- повторный `--apply-mix` того же рецепта сходится (`0 plugins`, без роста цепочки).

Если для клипа нужен внешний VST (Dragonfly) в рецепте — см. `MANUAL_TEST_C1_C2.md` §4.4
(реквизиты `vendor`/`name`, base64 `state` из v2-сцены; `--list-plugins` подтверждает
`Michael Willis and Rob vd Berg | Dragonfly Hall Reverb | VST3`).

---

## 15. Автотесты (опционально)

```bash
scripts/local-macos-build.sh --test --jobs 4     # fast-set: unit + helpers + ui_ascii, секунды

# unit: 193 passed / 27 641 assertions при полном прогоне; новые 7:
./build-macos/raw_radio_studio_tests_artefacts/Release/raw_radio_studio_tests -tc="fx window*"

# integration: 6 кейсов / 162 assertions (fx editor slot* / fx window*)
./build-macos/raw_radio_studio_integration_tests_artefacts/Release/raw_radio_studio_integration_tests -tc="fx editor slot*,fx window*"
```

Ожидается: fast-set 3/3; `fx window*` — 7/7; integration — 6/6 / 162 assertions. Регрессионный набор
(`inserted hosted plugin*`, `plugin presets*`, `mix recipe*`, `clip plugins*`) — 23/23 (1295) по
отчёту гейта. Полный `ctest` на Mac может блокироваться на CoreAudio — канонические числа — гейт 2
(Linux-бокс).

---

## 16. Что зафиксировать в отчёте

- Установленная C3-сборка: размер/mtime/sha256 dmg и бинаря из `HANDOFF_MIX_MASTERING.md` §1
  (если после сборки запись обновлена) + путь rollback.
- Открытие FX: заголовок, Track/Clip, размер по умолчанию/после перезапуска, кламп/центрирование.
- Clip: выбор клипа (имя+время), `N/5`, лимит 5 (`5/5`, disabled + tooltip), исчезновение клипа
  после split/delete (`Clip no longer exists... Switched to Track`).
- Built-in: `Add built-in`, слайдеры+guidance, drag = 1 undo/save, `Reset`, `Remove` + undo.
- Внешний VST: пикер (поиск/`Scan`/`Insert`/`Cancel`/двойной клик/`Esc`/scrim), встроенный
  редактор (рамка/центрирование/constrainer; с P0-1 — fit-or-hide, без скролла; см.
  `MANUAL_TEST_FX_WINDOWS.md`), `Open in window` / `Bring to front` /
  `Embed`, закрытие отдельного окна, один редактор на инстанс, подпись про «не undo».
- Busy-lock при экспорте (scrim/blocker/снятие), фокус/`Space`/`Esc`/`Cmd+Z` в редакторе и вне.
- Сцены: `Store current mix as scene` → v2 c `clipPlugins`; `Apply scene`; `Scenes follow regions`;
  CLI `--export-regions` / `--export-stems --region`; откат сцены; `raw/` не тронут.
- Missing плагин: если проверяли на проекте без VST — поведение `Missing`/`Remove`/undo; иначе
  отметить, что покрыто автотестами.
- Отклонения и замечания — в `EPIC9_GAPS.md` §5.4o / `HANDOFF_MIX_MASTERING.md`.

См. также: [`UX_FX_WINDOW.md`](UX_FX_WINDOW.md) §5, [`MANUAL_TEST_C1_C2.md`](MANUAL_TEST_C1_C2.md),
[`USAGE_RU.md`](USAGE_RU.md) §15 / [`USAGE.md`](USAGE.md) §15, [`EPIC9_GAPS.md`](EPIC9_GAPS.md)
§5.4o.
