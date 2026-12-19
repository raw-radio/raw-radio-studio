# C3 — объединённое окно FX (внешние VST + встроенные эффекты), UX-спека

> **Статус:** **реализовано (C3, merge `160867c`)** — UX-спека была входом для `cpp-audio-dev`;
> **P0 (`c877ab9`) обновил спеку:** fit-or-hide редактора (§0/§1.4.1), окно FX перетаскивается
> за заголовок и ресайзится с persist позиции/размера (§1.1); **P0.5 (`c8c35b7`)** — строки
> окна переведены на каталог EN/RU (`TextKey`/`tr`, RU в `src/ui/UiTranslationsRu.cpp`,
> `ui.language`; §0/§1.6). Статус доставки, ограничения и follow-ups — `EPIC9_GAPS.md`
> §5.4o/§5.4q/§5.4r, `PLAN_STUDIO_LEVEL.md` §1/§1.5; ручные чек-листы — `MANUAL_TEST_C3.md`,
> `MANUAL_TEST_FX_WINDOWS.md`, `MANUAL_TEST_I18N.md`. Текст ниже — проектный макет (поправки:
> §1.4.1 — fixed-size редактор центрируется по горизонтали сверху, fit-or-hide без скролла
> нативного редактора; §1.1 — позиция+размер хранятся; §1.6 — строки EN/RU через каталог).
> Документ — вход для C3 пакета (a) §5b (`PLAN_MIX_GUI_AGENT.md`), после C1/C2
> (Session API для внешних VST и встроенных на треке и на клипе уже есть).
> **Скоуп:** `raw-radio-studio` (десктоп, JUCE 9.0.3 + Tracktion 3.5.0, C++20), окно `FxPanel`.
> **Язык UI-строк (P0.5):** EN — дословно строки из таблиц ниже (ASCII); RU — перевод в
> `src/ui/UiTranslationsRu.cpp` (единственный allowlist кириллицы) через каталог `TextKey`/`tr`;
> выбор в Settings → **Язык** (`Системный`/`English`/`Русский`, `ui.language`, после перезапуска);
> ошибки движка `src/studio` остаются EN до P0.5b. В вайрфреймах — EN-строки, в тексте — русские
> пояснения.

---

## 0. Принципы и что меняется относительно текущего FxPanel

Текущий `src/ui/FxPanel.{h,cpp}` — оверлей трека 760×500: слева список цепи (`built-in` +
`hosted`), снизу `built-in type ▾` / `Add built-in` / `Remove` / `Edit` / `Close` + status, справа
слайдеры параметров выбранного built-in с `EffectGuidance` (guidance-bar, reset, двойной клик,
tooltip). Для внешнего плагина `Edit` открывает **отдельное окно** (`showPluginEditor`).
Клип-плагинов в GUI нет.

**Язык строк (P0.5):** все подписи/кнопки/карточки/guidance окна FX берутся из каталога EN/RU
(`TextKey`/`tr`; EN — дословно ASCII-строки таблиц ниже, RU — `src/ui/UiTranslationsRu.cpp` —
единственный allowlist кириллицы), выбор языка — `ui.language` (Settings → Язык, после
перезапуска); RU-строки обязаны укладываться в бюджеты вёрстки (чипы 68 px, бейджи, кнопки
168 px, статус 22 px; проверка — unit-тест `RU strings stay within fixed-slot budgets`);
ошибки движка `src/studio` остаются EN до P0.5b. Подробно — §1.6, `EPIC9_GAPS.md` §5.4r,
`MANUAL_TEST_I18N.md`.

C3 делает одно окно **«внешний плагин — как встроенный»**:

1. **Одно плавающее окно** (оверлей в главном окне, как сейчас; не docked, `lockedPanels`
   сохраняется). Заголовок + переключатель источника **Track / Clip**.
2. Слева — цепь выбранного источника; справа — «сцена» выбранного элемента:
   - built-in → слайдеры + guidance (как сейчас);
   - external → **встроенный нативный `AudioProcessorEditor`** (child в рамке; **fit-or-hide**:
     редактор целиком вписывается в viewport — или скрывается и показывается карточка
     `Editor WxH does not fit` / `Enlarge the FX window or use Open in window.`; прокрутки
     нативного редактора нет — его `NSView`/XEmbed/HWND не клипуется `Viewport`);
   - отдельное окно остаётся **опцией** (`Open in window`, fallback и для плагинов без editor'а).
3. Для клипа — вставка **и built-in, и внешнего VST** в цепь клипа, лимит **5** плагинов суммарно
   (`getClipPluginListSize`), только `AudioClipBase`.
4. Понятные состояния: **missing** плагин, **нет редактора** (`nullptr`), **пустая цепь**,
   **busy-lock** во время офлайн-рендера.
5. Правки в нативном редакторе идут в инстанс **не через undo** и фиксируются при сохранении
   проекта/сцены — это явно написано в окне (бейдж + подпись) и в подсказке.

**Решения владельца (закрыты — см. §7):** источник при открытии — **всегда Track**; кнопка
**`Embed`** обязательна (возврат редактора из отдельного окна в окно FX); размер окна FX
**сохраняется между запусками** (через существующий `juce::PropertiesFile` настроек
`MainComponent`); вставка плагина — **встроенный модальный пикер** в окне FX (`PluginBrowser`
не меняется).

**Что НЕ входит в C3 (вне scope):**

- GUI мастер-цепи (внешние VST на мастере, FR-MM-8), посылы/шины/return в микшере (A3/A4).
- Автоматизация параметров плагинов/панорамы (R5) и лейн автоматизации.
- Brickwall-лимитер / цель −13.5 LUFS (отдельный пакет).
- Перестановка (reorder) плагинов в цепи drag-and-drop; пресеты; байпас; «Add plugin» для шин и
  мастера; каталог guidance для внешних VST (у внешних — нет «норм», только hint про редактор).
- «Generic editor» для VST без собственного UI (см. §3.11 и §7).
- Тесты GUI (по политике студии GUI-компоненты в тест-бинари не входят; чистая логика выбора
  источника/индексации — в `Session`).

---

## 1. Информационная архитектура окна

### 1.1 Геометрия (база — текущий `FxPanel`, отступы 4/8/12/16/24)

| Элемент | Было (FxPanel) | C3 | Обоснование |
|---|---|---|---|
| Предпочтительный размер | 760×500 | **1000×640** | справа нужен встроенный редактор (типовой VST ~500–700×300–500) |
| Минимальный размер | — (не ресайзился) | **840×560** | 260 цепь + 10 + ≥540 правой зоне; справа ≥ 400 editor viewport |
| Максимальный размер | = область оверлея | = область оверлея (`MainComponent` bounds `.reduced(20)`), жёсткого потолка нет | окно живёт внутри главного; clamp при ресайзе главного |
| Заголовок (painted title) | 34 px, `uiSemiBold(16)` | **36 px** + сегменты источника справа | в заголовке переключатель Track/Clip |
| Левая колонка (цепь) | 220 px | **260 px** | бейджи `Built-in`/`VST`, `2/5`, `missing` |
| Зазор колонок | 10 px | 10 px | как было |
| Строка списка цепи | 22 px | **24 px** | бейдж в строке не теснит label |
| Заголовок правой зоны | caption 18 px | **32 px** (название + бейдж + `Open in window`) | кнопка в контексте выбранного плагина |
| Нижняя зона | 84 px | **96 px** | строка действий (28) + status (22) + отступы |
| Отступы контента | `reduced(14)` | `reduced(14)` | база как была |
| `ParamRow` | 54 px, label 150, slider 28, bar 14, Reset 52×22 | **без изменений** | не трогать проверенную guidance-полосу |
| Рамка редактора | — | 1 px `brand::border`, inset 8 px от viewport | визуально отделяет чужой UI от бренда |
| Resize-зона окна | — | 6 px по краям + угол 12×12 | оверлей, не `DocumentWindow` |

Окно **перемещается за пустую часть заголовка** (порог 3 px; чипы/`clipBox`/счётчик/кнопки — не
ручки) и **ресайзится** за край (6 px) / угол (12 px); при ресайзе левого/верхнего ребра
противоположное ребро закреплено. Окно всегда остаётся целиком внутри области оверлея главного
окна (`bounds.reduced(20)`). `Esc` во время drag/resize отменяет жест и возвращает полную
предыдущую геометрию (позицию и размер). Временно уменьшенное главное окно не сжимает
сохранённый предпочтительный размер — оно лишь clamp'ит показанные bounds.

**Персистентность позиции и размера между запусками (P0-2):**
- хранятся **x, y, ширина, высота** в существующем файле настроек приложения
  `juce::PropertiesFile` (`<app data>/raw-radio-studio/raw-radio-studio.settings`, тот же, что у
  `loadSettings()` / `persistUiState()` в `MainComponent`). Ключи — **`ui.fxWindowX`,
  `ui.fxWindowY`, `ui.fxWindowWidth`, `ui.fxWindowHeight`**; для окна `Markup` —
  **`ui.markupWindowX`, `ui.markupWindowY`, `ui.markupWindowWidth`, `ui.markupWindowHeight`**
  (`OverlayWindowGeometry.h`, `fxwin::windowXKey`/`windowYKey`/`windowWidthKey`/`windowHeightKey`).
  Настройки — **приложения**, а не проекта: в `.tracktionedit` и в `PropertiesFile` Tracktion
  геометрия окон **не** пишется.
- **Запись**: по завершении жеста (mouseUp / конец resize) — `persistFxWindowGeometry()` /
  `persistMarkupWindowGeometry()` с `saveIfNeeded()`, не на каждый пиксель drag. Пишется итоговая
  геометрия после clamp.
- **Чтение**: в `applyLoadedUiState()` (`loadSettings()` в конструкторе `MainComponent`).
  Отсутствие/мусор размеров → дефолтный размер (**1000×640** для FX, **560×420** для Markup);
  старые файлы без `X`/`Y` (только размер) → окно **центрируется**; правдоподобная сохранённая
  позиция clamp'ится в область оверлея при каждом открытии/ресайзе главного окна.
- Если главное окно меньше минимального — окно занимает доступную область (min уступает
  родителю), сохранённое значение при этом не перезаписывается, пока пользователь сам не потянет
  за угол.
- Новых файлов настроек/стора/дизайн-систем не вводится; тестовый/headless-путь не затрагивается
  (чистая геометрия вынесена в `OverlayWindowGeometry.h` и покрыта юнитом). `PluginBrowser` и
  `RoutingPanel` в P0 не трогались (их draggable/resizable/persist — P3).

Аннотированная схема (общие полосы):

```
┌──────────────────────────────────────────────────────────────────────────────┐
│ title 36:  FX - TRK 3 Vocal                [Track|Clip]  [clip ▾]  2/5       │
├────────────────────── 260 ──────────────────┬─────────── правая зона ────────┤
│ src hint (одной строкой, 11 px, textTertiary)│ header 32: name [badge] [Open] │
│ caption 18: "Chain (2)"                     │ viewport: built-in rows ИЛИ     │
│ ┌─ chainList (ListBox, row 24) ───────────┐ │  editor host (рамка/скролл)     │
│ │ …                                       │ │  ИЛИ state-карточка             │
│ └─────────────────────────────────────────┘ │ footer 22: caption/hint        │
├─────────────────────────────────────────────┴───────────────────────────────┤
│ action row 28: [builtin type ▾] [Add built-in] [Add plugin…]  [Remove] [Close]│
│ status 22: …                                                                  │
└──────────────────────────────────────────────────────────────────────────────┘
```

### 1.2 Заголовок и переключатель источника Track / Clip

- Слева (painted): `FX - TRK 3 Vocal` — как сейчас (`FX - ` + `session.getTrackName(trackIndex)`;
  0-базный номер трека показывать как в студии 1-базный: `TRK 3` = `trackIndex + 1`).
  Без открытой сессии/трека — `FX` (текущее empty-состояние).
- Справа: **сегментированный переключатель `Track | Clip`** — два `BrandButton::Style::Chip`
  (каждый ~68×24; on-state = `brand::accentMuted` фон + `brand::borderFocus` рамка + `textPrimary`;
  off = `bgTertiary` + `border` + `brand::textSecondary`). Активный источник виден **всегда** —
  и по чипу, и по подписи-хинту под заголовком слева (`Chain (2)` в Track-режиме и
  `Chain (2/5)` в Clip-режиме несут тот же смысл).
- В режиме **Clip** правее чипов — `ComboBox clipBox` (ширина 240, высота 24) со списком
  аудиоклипов трека + счётчик `N/5` (painted chip 44×18: `textSecondary`; на лимите
  `N == 5` → `brand::warning`). В режиме **Track** `clipBox` и счётчик скрыты (не просто
  disabled — место не держим, заголовок не «прыгает» при переключении; сегменты и кнопки
  действий остаются на своих местах).
- Элементы `clipBox`: `"<имя клипа>  M:SS.s–M:SS.s"`, список — `session.getClips(trackIndex)`
  (отсортирован по времени старта). MIDI-клипы (если попадут в список) показываются с суффиксом
  `"  (MIDI - no plugins)"` и **disabled** (только `AudioClipBase` держит плагины).
  Внутренне выбранный клип = его стабильный `clipId = session.getClipId(trackIndex, clipIndex)`;
  на каждом refresh индекс переразрешается через `session.findClipIndexById(trackIndex, clipId)`.
- Под заголовком слева, над подписью цепи, — **src hint** (`uiRegular(11)`, `textTertiary`):
  - Track: `Effects on TRK 3 apply to the whole track.`
  - Clip: `Effects on this clip apply only while it plays (max 5 plugins).`
  (для новичка: почему в Track цепь бесконечна, а в Clip — «5»).
- **Источник `Master` (P3-2, `4bc00dc`):** в заголовке появляется третий сегмент-чип **`Master`**
  (`Master FX` на микшере открывает окно сразу с ним) — окно показывает мастер-цепь: заголовок
  `FX - Master`, подпись `Effects on the master bus apply to the whole mix.`, цепь
  `Chain (N)` (built-in и external — два отдельных списка; `Up`/`Down` не смешивает их, статус
  `Fx_MoveBlocked`), пикер `Add plugin - Master`, пустая цепь `No effects on the master bus.`,
  кнопки **`Up`/`Down`** (reorder выбранного, undo), **`Bypass`/`Enable`** + бейдж `BYP`,
  редактор/`Open in window`/`Embed` (слот одного редактора, `showMasterPluginEditor` и др.).
  Системные вставки — монитор-лимитер, мастер level meter, live loudness meter — в списке
  пользовательских плагинов не показываются и защищены от remove/bypass; лимит мастер-цепи —
  **16** плагинов (`AudioEngine::getEditLimits().maxNumMasterPlugins = 16`). Ключи:
  `Fx_TitleMaster`, `Fx_SourceHintMaster`, `Fx_ChainCaptionMaster`, `Fx_EmptyChainTitleMaster`,
  `Fx_PickerTitleMaster`, `Fx_MasterChipTip`, `Fx_MoveUpButton`/`Fx_MoveDownButton`,
  `Fx_MoveUpTip`/`Fx_MoveDownTip`, `Fx_MoveFailed`, `Fx_MoveBlocked`.

### 1.3 Левая колонка: цепь

- Подпись caption (painted, 18 px, `uiRegular(11)`, `textSecondary`): `Chain (N)` для трека,
  `Chain (N/5)` для клипа, где **N = engine count** (для клипа — `getClipPluginListSize`, истинный
  счёт с узлами движка; tooltip счётчика: `N of 5 plugin slots used (built-in + VST)`).
  Если engine count > числа видимых строк (в цепи клипа есть некаталожный узел движка) — это
  учтено счётчиком, отдельной строкой не показываем.
- `chainList` (`ListBox`, rowHeight 24, `bgTertiary`, outline `border` 1 px, как сейчас):
  - Порядок: **built-in сначала, затем external** — как в движке (`getTrackBuiltinPlugins` /
    `getTrackPlugins`; `getClipBuiltinPlugins` / `getClipPlugins`). Показ **ordinal** в колонке
    перед именем (`1`, `2`, …) — простой порядковый номер строки, чтобы глазом читать «порядок
    цепи»; порядок сам не редактируется (reorder — вне C3).
  - Строка: `[номер] [label] ............ [badge]`. `label`: built-in — `displayName` из
    `rrs::builtin::effects()` (как сейчас); external — `vendor / name` (как сейчас; если vendor
    пуст — `name`).
  - **Бейдж** справа, `uiMedium(10)`, чип 10 px padding: `Built-in` (`bgElevated`,
    `textSecondary`), `VST` (`bgElevated`, `textSecondary`; для формата можно писать формат:
    `VST`/`AU`/`LV2` — по `PluginInfo::format`; допустимо `VST` единым, если формат не нужен),
    `Missing` (фон `brand::warning` @22 %, текст `brand::warning`).
  - Selection: фон `brand::accentMuted`, текст `textPrimary` — как сейчас.
  - Missing-строка: label в `brand::warning`, бейдж `Missing`; selectable (нужен доступ к
    `Remove` и пояснению).
  - **Бейджи сцены (P3-4, §8.3):** при разрешённой опорной сцене (активный регион со
    сценой) в строке перед бейджем типа/`BYP` рисуется маленький бейдж сцены
    (`this scene` / `other scene` / `missing in scene`, `uiMedium(10)`, высота 14) —
    `[#][label …][scene badge][BYP][Built-in/VST/Missing]`; label по-прежнему обрезается
    `…` (tooltip строки — полное имя), цвета и тултипы — §8.3. Без опорной сцены бейджа
    сцены нет, строка выглядит как раньше.
  - Пустая цепь: список пуст, правая зона показывает empty-hint (см. §1.5 / вайрфрейм d1).
- `chainList.setEnabled(hasSource && !busy)`; при busy — по общему lock (ниже).

### 1.4 Правая зона: выбранный элемент

Header 32 px (painted кроме кнопки): слева — имя выбранного (`displayName` / `vendor / name`,
`uiSemiBold(12)`, `textPrimary`, обрезка с `…`) + бейдж (как в списке); справа —
`Open in window` (`BrandButton::Style::Secondary`, 124×24) **только для external** (для built-in
скрыта; для missing — disabled; для no-editor — disabled с tooltip; в режиме «уже в отдельном
окне» — скрыта, там свои кнопки в state-карточке).

Ниже — `content` (до footer 22 px):

| Состояние выбранного | Что в content | Footer (hint, 11 px, `textTertiary`) |
|---|---|---|
| **built-in** | `paramViewport` со слайдерами `ParamRow` + guidance (как сейчас; `No adjustable parameters.` если пусто) | `Drag = one undo step. Double-click or Reset = default.` |
| **external, embedded editor** | editor host: рамка + нативный редактор (см. §1.4.1) | `Native editor · changes are saved with the project and are not undoable.` |
| **external, редактор не влезает** (P0-1, `!fit`) | редактор скрыт (`setVisible(false)`, слот сохраняет владение); карточка **`Editor WxH does not fit`** + `Enlarge the FX window or use Open in window.`; `Open in window` остаётся активной в шапке | — |
| **external, отдельное окно** | state-карточка: `Editor is open in a separate window.` + `[Bring to front]` + `[Embed]` | то же |
| **external, нет редактора** (`nullptr`/`createEditor` не дал) | state-карточка: title `No in-window editor`, body `This plugin does not provide an editor window. Use "Open in window" to try the plugin's own window.` | — |
| **external, ошибка создания** | state-карточка: `Could not create the plugin editor.` + `[Retry]` | — |
| **external, missing** | state-карточка (warning): `Plugin not found.` body `The plugin file is missing or failed to load. Its saved state stays in the project; remove it from the chain if you do not need it.` | — |
| **цепь пуста** | hint (как сейчас): `No effects on this track. Add a built-in effect or a plugin below.` (для клипа: `No effects on this clip. Add a built-in effect or a plugin below.`) | — |
| **нет трека / нет сессии** | `No open session.` / `No track selected.` (как сейчас) | — |
| **Clip: нет аудиоклипов** | `This track has no audio clips. Clip effects can only be added to an audio clip.` | — |
| **Clip: клип исчез** | не состояние: при refresh `findClipIndexById == -1` → переключение на Track + notice (см. §3.2) | — |

#### 1.4.1 Editor host (встроенный нативный редактор)

- Структура: `editorViewport` (рамка-хост; **нативный редактор не скроллится** — его
  `NSView`/XEmbed/HWND не клипуется программным `Viewport`, P0-1) → `editorContainer` → сам
  `AudioProcessorEditor` (child, НЕ owned контейнером; владение — у слота редактора, владелец живёт
  на message thread). Контейнер никогда не превышает viewport.
- **Рамка**: вокруг границ редактора — 1 px `brand::border` + inset 8 px от края viewport; фон
  контейнера/пустого места — `brand::bgWindow`; вокруг редактора никаких брендовых оверлеев и
  перекраски — это чужой UI, его не трогаем.
- **Fit-or-hide (P0-1):**
  - `fxwin::layoutEditorHost()` возвращает `fit`: fixed-редактор влезает, только если
    `w + 2*inset <= viewportWidth` и `h + 2*inset <= viewportHeight`; resizable укладывается в
    `[min..max]` своего constrainer внутри viewport (иначе `fit=false`).
  - `fxwin::presentEditorHost()`: `editorVisible = hasEditor && fit`, `showFitCard = hasEditor &&
    !fit`. При `fit` fixed-редактор показывается в своём размере, **центрируется по горизонтали
    сверху** (inset 8); resizable заполняет viewport в пределах constrainer. Вокруг редактора —
    свободное место `bgWindow`.
  - При `!fit` встроенный редактор **немедленно скрывается** (`setVisible(false)`, не
    уничтожается; слот сохраняет владение и `EditorKey`), показывается карточка `Editor WxH does
    not fit` / `Enlarge the FX window or use Open in window.`; кнопка `Open in window` остаётся
    доступной в шапке правой зоны. После увеличения окна FX редактор возвращается **без
    пересоздания** (тот же `EditorKey`).
  - При self-resize resizable-редактора (своей ручкой внутри constrainer) контейнер слушает
    `ComponentListener::componentMovedOrResized` и перепроверяет
    `fxwin::editorBoundsFitViewport()` — редактор, выросший за viewport, скрывается карточкой;
    при возврате в границы — снова виден. Любой ресайз окна FX/главного окна сначала скрывает
    редактор, затем пересчитывает fit.
- **Blocker-слой** поверх области редактора (Transparent-`Component` над viewport) нужен только
  в двух случаях: (а) busy-lock (§3e) — перехватывает все мыши/клавиши к редактору; (б) если
  поверх редактора рисуется сценарий «редактор неактивен» (не используется в C3 вне busy).
  В обычном режиме блокера нет — редактор кликается напрямую.
- **Жизненный цикл** (message thread, при пересоздании — строго destroy-before-create):
  - ключ встроенного редактора: `{source, trackIndex, clipId (для Clip), kind, index, typeId}`
    (для клипа `index` — `builtinIndex`/`pluginIndex`, `clipId` стабильный, не `clipIndex`);
    `refresh()` (в т.ч. частые `Session` change-сообщения) пересоздаёт редактор **только при смене
    ключа**; изменение значений параметров/переименование — не повод;
  - при смене выбранного плагина / источника / клипа / трека / удалении выбранного: сначала
    `removeChildComponent(editor)` + `reset()` (уничтожение на message thread), затем создание
    нового (или state-карточка); одновременно существует не более одного встроенного редактора;
  - если плагин выбран и его редактор уже открыт в отдельном окне (через PluginBrowser «Open» или
    прежний путь) — новый редактор **не создаётся**, показывается состояние «в отдельном окне»;
  - **перед** удалением плагина (`Remove`) встроенный редактор уничтожается **до** вызова
    `Session::removePlugin` / `removeClipPlugin` (не даём движку удалить инстанс под живым
    редактором);
  - при закрытии окна (`Close`, Esc, `setVisible(false)` из `MainComponent`, конец сессии) —
    редактор уничтожается; утечек нет (владение `std::unique_ptr` у слота/FxPanel);
  - ошибка `createEditor` (nullptr/исключение плагина) — состояние «ошибка создания», один
    повторный вызов не делаем автоматически на каждом `refresh()` (запоминаем попытку по ключу),
    только по `[Retry]` или смене ключа;
  - владелец встроенного редактора — слот редактора (`Session`/`StudioUIBehaviour`), а не
    FxPanel: FxPanel только добавляет `Component*` child'ом и снимает перед release; сам
    `Open in window`/`Embed` и инвариант «один редактор» — §3.7.
- Плагин может открыть собственные окна (preset browser, лицензия) — это его дело; хосту ничего
  не требуется.

### 1.5 Нижняя строка действий и status

Одна строка действий (28 px), порядок слева направо:

| Контрол | Тип / размер | Enabled когда | Поведение |
|---|---|---|---|
| `builtinBox` (`ComboBox`, 240×28) | как сейчас | `hasSource && !busy && builtinBox.getNumItems() > 0` | тип built-in для добавления (`rrs::builtin::effects()`); подпись-тултип: `Built-in effect type to insert on the selected source (Ctrl/Cmd: track or clip)` → без «источник» лишнего, просто `Built-in effect type to insert at the end of the chain` |
| `Add built-in` (`BrandButton::Primary`, 112×28) | как сейчас | `hasSource && !busy && builtinBox.getNumItems() > 0 && !sourceAtLimit` | вставка в конец цепи текущего источника (Track: `insertBuiltinPlugin`; Clip: `insertClipBuiltinPlugin`); при лимите клипа — disabled + tooltip `Clip limit reached: 5 plugins (built-in + VST)` |
| `Add plugin…` (`BrandButton::Secondary`, 112×28) | новый | `hasSource && !busy && !sourceAtLimit` | открывает встроенный модальный пикер внешних плагинов (см. §3.5) с целью = текущий источник; при лимите клипа — disabled + тот же tooltip |
| `Remove` (`BrandButton::Secondary`, 92×28) | как сейчас | `hasSource && !busy && selectedEntry() != nullptr` | удаление выбранного (без диалога подтверждения — undo; см. §3.6) |
| `Close` (`BrandButton::Secondary`, 84×28) | как сейчас | `!busy` (как `setEnabled(false)` панели сейчас — при busy кнопка тоже недоступна; окно закроется по концу рендера/через повторное открытие) | `onClose()` → `MainComponent` скрывает окно и уничтожает редактор |

- `sourceAtLimit` = (source == Clip) && `session.getClipPluginListSize(trackIndex, clipIndex) >= 5`
  (константа `maxPluginsOnClip`; в UI — именованное `constexpr int clipPluginLimit = 5`, не
  магические числа). Для Track лимита нет → всегда false.
- Пространство между `Add plugin…` и `Remove` — растяжка (flex stretch).
- **Строка клипборда/переноса (P3-3, §8.1):** нижняя зона растёт 96 → **124 px**
  (`fxwin::bottomZoneHeight = 124`): строка действий 28 px + **вторая строка** 28 px (gap 6) +
  строка статуса 22 px (gap 8). В второй строке — **пять** кнопок `BrandButton::Secondary`
  (высота 28; ширина по тексту + 12, min 112, бюджет RU ≤ **168 px**): `Copy settings` /
  `Paste settings` / `Copy chain` / `Paste chain` / **`To track...`** (`Fx_TrackTransferMenu`,
  popup-меню кросс-трек действий, §8.1.4; **шеврона `▾` у Paste нет**). Строка видна всегда в
  Track/Clip/Master; enabled-условия и статусы — таблица §8.1.1.
  Предпочтительный размер окна (1000×640) и минимум (840×560) не меняются; при нехватке
  высоты справа срабатывает существующий fit-or-hide (§1.4.1).
- **Status** (22 px, `uiRegular(12)`, `textSecondary`; ошибка — `brand::errorText`): последняя
  операция; ошибки `Session` (текст возвращаемого `error`/`getLastError()`) дублируются через
  `onNotice(text, isError)` в статус-строку хоста (как сейчас). Сообщения — §3.9; строки
  copy/paste/apply и предупреждения apply/warnings — §8.1/§8.2/§8.4.
- **Индикатор `Scenes follow regions` (P3-4, §8.4):** при включённом режиме в заголовке окна
  FX справа — painted-чип **`scene`** (`Marker_SceneBadge`, `bgElevated`, `textSecondary`,
  `uiMedium(10)`, высота 16; tooltip `Marker_SwitchScenesTooltip`); при восстановленном из
  настроек режиме рядом — **отдельный** restored-бейдж `Marker_ScenesRestoredBadge`; при
  выключенном режиме обоих нет. В Markup — существующий тумблер + акцентная полоса активного
  региона + restored-бейдж `Marker_ScenesRestoredBadge` в заголовке панели; бейдж `scene` — на
  регионах со сценой.
- `Edit` из старого FxPanel **упраздняется**: его роль выполняет `Open in window` в заголовке
  правой зоны (контекстный кнопке выбранного external); отдельная вторая кнопка не нужна.
- Кнопки **не** получают клавиатурный фокус по клику (`setWantsKeyboardFocus(false)` для
  `BrandButton` в этом окне, если ещё не так), чтобы `Space`/`R`/`A` из транспорта не «съедались»
  нажатием кнопки (см. §3.13).

### 1.6 Список UI-строк (новые/изменённые; для `FxPanel`)

> **P0.5 (i18n):** все строки ниже — ключи каталога `TextKey`/`RRS_UI_TEXT_KEYS` (`src/ui/UiText.h`);
> колонка «Строка (EN)» — дословная EN-строка (ASCII, `UiText.cpp`, совпадает с прежним UI);
> RU-переводы — в `src/ui/UiTranslationsRu.cpp` (единственный allowlist кириллицы,
> `tools/check_ui_ascii.py --i18n`). Выбор языка — `ui.language` (`system|en|ru`, Settings → Язык,
> после перезапуска); ошибки движка `src/studio` остаются EN (P0.5b). **RU-бюджеты вёрстки:**
> чипы **68 px**, бейджи, кнопки **168 px**, строка статуса **22 px**; длины измеряются реальным
> брендовым шрифтом в unit-тесте (`ui text: RU strings stay within fixed-slot budgets`).
> Плюрализация — шаблонами вида «Клипов: {n}»; токены `VST`/`AU`/`LV2`/`TRK`/`IN`/`FX`, `N/5` и
> форматы не переводятся. **P1 (`e12d9f2`):** в правой зоне окна FX — кнопка **`Bypass`** /
> **`Enable`** (`Обход`/`Включить`) для выбранного плагина, приглушённая строка и бейдж **`BYP`**
> (`ОБХ`), статус `Bypass toggled: {name}`; ключи `Fx_BypassButton`, `Fx_EnableButton`,
> `Fx_BypassedBadge`, `Fx_BypassTip`, `Fx_BypassStatus` (`EPIC9_GAPS.md` §5.4s). **P3
> (`4bc00dc`):** ключи Master-источника (`Fx_TitleMaster`, `Fx_SourceHintMaster`,
> `Fx_ChainCaptionMaster`, `Fx_EmptyChainTitleMaster`, `Fx_PickerTitleMaster`, `Fx_MasterChipTip`,
> `Fx_MoveUpButton`, `Fx_MoveDownButton`, `Fx_MoveUpTip`, `Fx_MoveDownTip`, `Fx_MoveFailed`,
> `Fx_MoveBlocked`), мастер-метров (`Master_MeterIntegrated`/`Short`/`TruePeak`/`Range`/`Gr`,
> `Master_MeterUnavailable`, `Master_ResetMeter`, `Master_ResetTip`, `Master_FxChip`,
> `Master_FxTip`), `mix.json` (`MixFile_*`) и зарезервированные под остаток P3-3/P3-4
> `Fx_CopySettings`/`Fx_PasteSettings`/`Fx_CopyChain`/`Fx_PasteChain`,
> `Marker_ApplySettingsToGroup`/`Marker_ApplyChainToRegions`, `Fx_SceneBadge*` (`EPIC9_GAPS.md`
> §5.4u). **Остаток P3-3/P3-4 (UI, ветка `feat/p3-3-p3-4-ui`, `0f4b37d`, §8):** новых ключей
> **8** (кумулятивно к `77d15e5`): `Fx_TrackTransferMenu` (`To track...` / `В трек...`),
> `Transfer_ScopeTrack` (`Track {n}`), `Transfer_ScopeBus` (`Bus {name}`),
> `Transfer_ScopeMaster` (`Master`), `Transfer_ScopeClip` (`Clip {name}`),
> `Transfer_ChainCount` (`{n} plugins`), `Transfer_NoTargetTrack` (`No target track.`),
> `Marker_ScenesRestoredBadge` (`scenes restored` / `сцены восстановлены`). Удалены/не
> используются: `Transfer_OriginScene`, `Transfer_OriginCurrentMix`, `Transfer_PickTrackHint`,
> `Fx_SceneBadgeAddedTip`/`OtherTip`/`MissingTip`; `Marker_ApplySettingsPickTrack`/
> `Marker_ApplyChainPickTrack` остаются в каталоге, в коде не используются. RU-переводы — в
> `UiTranslationsRu.cpp`; бюджеты RU-вёрстки (чипы 68, кнопки 168, статус 22 px) сохраняются.

| Ключ | Строка (EN) | Примечание |
|---|---|---|
| Title | `FX - TRK <n> <name>` | существующая |
| Source chip | `Track` / `Clip` | новые |
| Clip combo item | `<name>  M:SS.s–M:SS.s` | новый; MIDI-суффикс `  (MIDI - no plugins)` |
| Clip counter | `<N>/5` | painted |
| Src hint (Track) | `Effects on TRK <n> apply to the whole track.` | новый |
| Src hint (Clip) | `Effects on this clip apply only while it plays (max 5 plugins).` | новый |
| Chain caption | `Chain (N)` / `Chain (N/5)` | существующее + `/5` |
| Badge | `Built-in` / `VST` / `Missing` | новые |
| Action | `Add built-in` / `Add plugin…` / `Remove` / `Close` / `Open in window` | `Add plugin…`/`Open in window` новые |
| Editor footer | `Native editor · changes are saved with the project and are not undoable.` | новый |
| Built-in footer | `Drag = one undo step. Double-click or Reset = default.` | новый |
| Picker title | `Add plugin - TRK <n> <name>` / `Add plugin - Clip "<name>"` | новый |
| Picker buttons | `Insert` / `Scan` / `Cancel` | новые |
| Picker empty | `No known plugins yet. Press Scan to search for plugins.` | новое |
| Picker hint | `Effects only; inserted at the end of the chain.` | новое |
| State: no editor | `No in-window editor` / `This plugin does not provide an editor window. Use "Open in window" to try the plugin's own window.` | новые |
| State: editor error | `Could not create the plugin editor.` + `Retry` | новые |
| State: separate | `Editor is open in a separate window.` + `Bring to front` + `Embed` | новые |
| State: missing | `Plugin not found.` / `The plugin file is missing or failed to load. Its saved state stays in the project; remove it from the chain if you do not need it.` | новые |
| State: no clips | `This track has no audio clips. Clip effects can only be added to an audio clip.` | новое |
| Empty chain | `No effects on this track. Add a built-in effect or a plugin below.` / `... on this clip. ...` | расширить существующую |
| Clip limit tooltip | `Clip limit reached: 5 plugins (built-in + VST)` | новое |
| Counter tooltip | `N of 5 plugin slots used (built-in + VST)` | новое |
| Busy scrim | `Offline render in progress - editing locked` | новое |
| Notices | `Added <label>.` / `Removed <label>. Undo: Ctrl+Z.` | уточнить существующие |
| Notice: clip gone | `Clip no longer exists (split, deleted or moved). Switched to Track.` | новое |
| Notice: clip limit | `Clip is at the plugin limit (5).` | новое |

---

## 2. Вайрфреймы

> Во всех схемах: тёмная тема (`brand::bgPanel` фон окна, `brand::bgTertiary` — список/поля,
> `brand::accent`/`accentMuted` — выбор и активный чип, `brand::border` — рамки, `brand::warning` —
> missing/лимит, `brand::errorText` — ошибки). Ширина символов условна.

### (a) Track + выбран built-in

```
┌──────────────────────────────────────────────────────────────────────────────────────────────┐
│ FX - TRK 3 Vocal                    [ Track | Clip ]                              36 px      │
│                                     └ on ──┘    └ off ┘                                      │
├───────────────────────────────┬──────────────────────────────────────────────────────────────┤
│ Chain (2)                     │ EQ                      [Built-in]                            │  ← header 32
│ ┌───────────────────────────┐ ├──────────────────────────────────────────────────────────────┤
│ │▌1  EQ        [Built-in]   │ │ Low shelf             [=======|=====]     -1.5 dB    [Reset] │
│ │ 2  Reverb    [Built-in]   │ │ ░░░░░░░░░░░░▓▓▓▓▓▓▓▓▓▓▓▓▓░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░  │  ← guidance bar
│ └───────────────────────────┘ │ ...                                                          │     (red | green typical | red)
│                               │ High shelf            [====|========]     +2.0 dB    [Reset] │
│                               │ ░░░░░░░░░░░░▓▓▓▓▓▓▓▓▓▓▓▓▓░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░  │
│  chainList 260 px, row 24     │ [vertical scrollbar ▐]                                       │
│                               ├──────────────────────────────────────────────────────────────┤
│                               │ Drag = one undo step. Double-click or Reset = default.       │  ← footer 22
├───────────────────────────────┴──────────────────────────────────────────────────────────────┤
│ [ Compressor        ▾ ] [ Add built-in ] [ Add plugin… ]          [ Remove ]        [ Close ] │
│ Status: Added Compressor.                                                                     │
└──────────────────────────────────────────────────────────────────────────────────────────────┘
```

После вставки built-in он выделяется в списке (как сейчас), справа — его слайдеры.
Кнопка `Open in window` для built-in не показывается.

### (b) Track + внешний VST с встроенным редактором

```
┌──────────────────────────────────────────────────────────────────────────────────────────────┐
│ FX - TRK 3 Vocal                    [ Track | Clip ]                              36 px      │
├───────────────────────────────┬──────────────────────────────────────────────────────────────┤
│ Chain (2)                     │ Dragonfly Hall Reverb   [VST]              [ Open in window ] │  ← 124×24
│ ┌───────────────────────────┐ ├──────────────────────────────────────────────────────────────┤
│ │ 1  Compressor [Built-in]  │ │ ┌─ editor viewport (scroll ↓/→ если редактор > viewport) ────┐ │
│ │▌2  Dragonfly / Hall … [VST]│ │ │ ┌────────────────────────────────────────────────────────┐ │ │
│ └───────────────────────────┘ │ │ │  native AudioProcessorEditor (child, чужой UI, без      │ │ │
│                               │ │ │  перекраски)                                            │ │ │
│                               │ │ │  [ Dry ]────────●────────[ Wet ]        ◉ RESIZE GRIP   │ │ │
│                               │ │ └────────────────────────────────────────────────────────┘ │ │
│                               │ │  ← рамка 1 px border, inset 8 px                           │ │
│                               │ └────────────────────────────────────────────────────────────┘ │
│                               ├──────────────────────────────────────────────────────────────┤
│                               │ Native editor · changes are saved with the project and are    │  ← footer 22
│                               │ not undoable.                              (2 строки / ellipsis)│
├───────────────────────────────┴──────────────────────────────────────────────────────────────┤
│ [ Compressor        ▾ ] [ Add built-in ] [ Add plugin… ]          [ Remove ]        [ Close ] │
│ Status: Added Dragonfly Hall Reverb.                                                          │
└──────────────────────────────────────────────────────────────────────────────────────────────┘
```

- `Open in window` нажата → встроенный редактор уничтожается (release), вызывается
  `Session::showPluginEditor(track, pluginIndex)` (отдельное окно), правая зона переходит в
  состояние «отдельное окно»:

```
│ Dragonfly Hall Reverb   [VST]                      (Open in window скрыта)                    │
├──────────────────────────────────────────────────────────────────────────────────────────────┤
│  ┌────────────────────────────────────────────────────────────────────────────────────────┐  │
│  │  Editor is open in a separate window.                                                  │  │
│  │                                                                            [Embed]     │  │
│  │  [ Bring to front ]                                                                    │  │
│  └────────────────────────────────────────────────────────────────────────────────────────┘  │
```

  `Bring to front` — поднять окно редактора; `Embed` — закрыть отдельное окно (слот освобождает
  редактор через `PluginWindowState`, см. §3.7) и заново создать редактор встроенным в правую
  зону; состояние возвращается к «editor host», фокус — в редактор. `Embed` показывается в этом
  состоянии **всегда** (решение владельца). Ошибка закрытия/создания → status error +
  `onNotice`, окно остаётся/переходит в state-карточку с `Open in window`.

### (c) Clip source: выбор клипа, цепь клипа, лимит 5

```
┌──────────────────────────────────────────────────────────────────────────────────────────────┐
│ FX - TRK 3 Vocal         [ Track | Clip ]   [ vocal  0:12.5–0:48.2 ▾ ]   2/5         36 px    │
│                          └ off ┘ └ on ─┘                                   └─┘ chip              │
├───────────────────────────────┬──────────────────────────────────────────────────────────────┤
│ Effects on this clip apply    │ Reverb                  [Built-in]                            │
│ only while it plays (max 5    ├──────────────────────────────────────────────────────────────┤
│ plugins).                     │ Dry/wet               [======|======]       35 %      [Reset] │
│ Chain (2/5)                   │ ░░░░░░░░░░▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░  │
│ ┌───────────────────────────┐ │ Room size             [=====|=======]      0.60      [Reset] │
│ │▌1  Reverb     [Built-in]  │ │ ░░░░░░░░░░░░▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░  │
│ │ 2  Dragonfly / Hall … [VST]│ │ [vertical scrollbar ▐]                                     │
│ └───────────────────────────┘ ├──────────────────────────────────────────────────────────────┤
│                               │ Drag = one undo step. Double-click or Reset = default.       │
├───────────────────────────────┴──────────────────────────────────────────────────────────────┤
│ [ Compressor        ▾ ] [ Add built-in ] [ Add plugin… ]          [ Remove ]        [ Close ] │
│ Status:                                                                                       │
└──────────────────────────────────────────────────────────────────────────────────────────────┘
```

Тот же экран при **достигнутом лимите** (клип имеет 5 слотов, напр. 3 built-in + 2 VST):

```
┌──────────────────────────────────────────────────────────────────────────────────────────────┐
│ FX - TRK 3 Vocal         [ Track | Clip ]   [ vocal  0:12.5–0:48.2 ▾ ]   5/5         36 px    │
│                                                                           └─┘ brand::warning  │
├───────────────────────────────┬──────────────────────────────────────────────────────────────┤
│ Effects on this clip apply    │ Dragonfly Hall Reverb   [VST]              [ Open in window ] │
│ only while it plays (max 5    ├──────────────────────────────────────────────────────────────┤
│ plugins).                     │ ┌─ editor viewport ─────────────────────────────────────────┐ │
│ Chain (5/5)                   │ │ ┌────────────────────────────────────────────────────────┐ │ │
│ ┌───────────────────────────┐ │ │ │  native AudioProcessorEditor                           │ │ │
│ │ 1  Reverb     [Built-in]  │ │ │ └────────────────────────────────────────────────────────┘ │ │
│ │ 2  Delay      [Built-in]  │ │ └───────────────────────────────────────────────────────────┘ │
│ │ 3  Compressor [Built-in]  │ ├──────────────────────────────────────────────────────────────┤
│ │ 4  X…         [VST]       │ │ Native editor · changes are saved with the project and are    │
│ │▌5  Dragonfly … [VST]      │ │ not undoable.                                                 │
│ └───────────────────────────┘ │                                                               │
├───────────────────────────────┴──────────────────────────────────────────────────────────────┤
│ [ Compressor        ▾ ] [ Add built-in ] [ Add plugin… ]          [ Remove ]        [ Close ] │
│           disabled ──┘   disabled ──┘  disabled ──┘                                          │
│ Status: Clip is at the plugin limit (5).        (tooltip on disabled: Clip limit reached:     │
│                                                 5 plugins (built-in + VST))                   │
└──────────────────────────────────────────────────────────────────────────────────────────────┘
```

- Add-кнопки **disabled** при `N >= 5`; ховер-тултип на контейнере combo/кнопки объясняет лимит
  (disabled `BrandButton` тултип показывать не обязан — тултип ставится на `ComboBox`/обёртку
  и дублируется tooltip'ом строки-статуса `Chain (5/5)` и счётчика `5/5`).
- `Remove` остаётся активной; после удаления `N` становится `4/5`, счётчик возвращается к
  `textSecondary`, Add-кнопки снова enabled.
- Смена клипа в `clipBox` (другой `clipId`): цепь справа перестраивается, выбранный плагин ->
  первый в цепи нового клипа (или пусто), редактор пересоздаётся по ключу с новым `clipId`.
- Client-цепь на клипе может содержать и built-in, и external в любом сочетании (порядок показа:
  built-ins первыми, затем external — как в движке); лимит общий на оба вида.

### (d) Состояния: пусто / нет редактора / missing / нет клипов / отдельное окно

**(d1) Track, цепь пуста (или Clip, цепь пуста):**

```
┌──────────────────────────────────────────────────────────────────────────────────────────────┐
│ FX - TRK 3 Vocal                    [ Track | Clip ]                              36 px      │
├───────────────────────────────┬──────────────────────────────────────────────────────────────┤
│ Effects on TRK 3 apply to the │                                                              │
│ whole track.                  │                                                              │
│ Chain (0)                     │        No effects on this track.                             │
│ ┌───────────────────────────┐ │        Add a built-in effect or a plugin below.              │
│ │                           │ │                                                              │
│ │  (empty ListBox)          │ │                                                              │
│ └───────────────────────────┘ │                                                              │
├───────────────────────────────┴──────────────────────────────────────────────────────────────┤
│ [ Compressor        ▾ ] [ Add built-in ] [ Add plugin… ]          [ Remove ]        [ Close ] │
│                                                                       └ disabled ┘           │
│ Status:                                                                                       │
└──────────────────────────────────────────────────────────────────────────────────────────────┘
```

**(d2) Внешний плагин без редактора (`createEditor` вернул nullptr):**

```
│ Chain (1)                     │ Some VST      [VST]                        [ Open in window ] │
│ ┌───────────────────────────┐ ├──────────────────────────────────────────────────────────────┤
│ │▌1  Some / VST [VST]       │ │  ┌────────────────────────────────────────────────────────┐  │
│ └───────────────────────────┘ │  │  No in-window editor                                   │  │
│                               │  │  This plugin does not provide an editor window.        │  │
│                               │  │  Use "Open in window" to try the plugin's own window.  │  │
│                               │  └────────────────────────────────────────────────────────┘  │
```

**`Open in window` при этом остаётся enabled** (fallback: отдельное окно/окно самого плагина; если
и оно не откроется — status error `Could not open the plugin editor.`). Состояние «ошибка
создания» отличается текстом `Could not create the plugin editor.` + кнопка `Retry` (создаётся
по требованию, не на каждом refresh).

**(d3) Missing плагин (трек или клип):**

```
│ Chain (2/5)                   │ Dragonfly / Hall …   [Missing]                              │
│ ┌───────────────────────────┐ ├──────────────────────────────────────────────────────────────┤
│ │ 1  Reverb     [Built-in]  │ │  ┌────────────────────────────────────────────────────────┐  │
│ │▌2  Dragonfly … [Missing]  │ │  │  ⚠ Plugin not found.                                   │  │
│ └───────────────────────────┘ │  │  The plugin file is missing or failed to load.         │  │
│                               │  │  Its saved state stays in the project; remove it from  │  │
│                               │  │  the chain if you do not need it.                      │  │
│                               │  └────────────────────────────────────────────────────────┘  │
├───────────────────────────────┴──────────────────────────────────────────────────────────────┤
│ [ Compressor        ▾ ] [ Add built-in ] [ Add plugin… ]          [ Remove ]        [ Close ] │
│                                                          (enabled ──┘)                        │
```

- `Open in window` — **disabled** (тултип `Plugin is missing; no editor to open.`);
- `Remove` — **enabled** (строка selectable; состояние снимается undo/повторным открытием);
- add-кнопки не блокируются (лимит учитывает missing-слот, как engine count);
- цвет карточки/бейджа — `brand::warning` (текст `textSecondary`); иконка-«⚠» рисуется
  примитивом/Phosphor из `IconCache` (без новых ассетов).

**(d4) Clip, на треке нет аудиоклипов (или выбранный клип — MIDI):**

```
│ FX - TRK 3 Vocal         [ Track | Clip ]   [ No audio clips            ▾ ]   0/5          │
├───────────────────────────────┬──────────────────────────────────────────────────────────────┤
│ Chain (0/5)                   │  ┌────────────────────────────────────────────────────────┐  │
│ ┌───────────────────────────┐ │  │  This track has no audio clips.                        │  │
│ │  (empty)                  │ │  │  Clip effects can only be added to an audio clip.      │  │
│ └───────────────────────────┘ │  └────────────────────────────────────────────────────────┘  │
├───────────────────────────────┴──────────────────────────────────────────────────────────────┤
│ [ Compressor        ▾ ] [ Add built-in ] [ Add plugin… ]          [ Remove ]        [ Close ] │
│   disabled ────────────┘   disabled ────┘  disabled ───┘            disabled ───┘             │
```

### (e) Busy lock (идёт офлайн-рендер)

Окно **остаётся на экране** (как сейчас: панель disabled, не скрывается), рисуется затемняющий
scrim `brand::bgWindow` @60 % поверх всей области контента + строка по центру
`uiMedium(12)`, `brand::textPrimary`: `Offline render in progress - editing locked`.
Отдельный **blocker-Component** поверх editor viewport перехватывает мышь/клавиши (нативный
редактор может игнорировать `setEnabled(false)` — клики не должны до него доходить); сам
редактор при этом **не уничтожается** (после рендера пользователь продолжает с того же места).
`setEnabled(false)` панели (как сегодня в `refreshTransportUi`) сохраняется для контролов; `Close`
тоже недоступна (как сейчас); рендер закончился → `setLocked(false)` снимает scrim и блокер,
`refresh()` подтягивает актуальную цепь.

```
┌──────────────────────────────────────────────────────────────────────────────────────────────┐
│ FX - TRK 3 Vocal                    [ Track | Clip ]                              36 px      │
├───────────────────────────────┬──────────────────────────────────────────────────────────────┤
│ Chain (2)                     │ Dragonfly Hall Reverb   [VST]              [ Open in window ] │
│ ┌───────────────────────────┐ ├──────────────────────────────────────────────────────────────┤
│ │ 1  Compressor [Built-in]  │ │ ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒ │
│ │▌2  Dragonfly … [VST]      │ │ ▒▒▒▒▒▒  Offline render in progress - editing locked  ▒▒▒▒▒▒ │
│ └───────────────────────────┘ │ ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒ (blocker над editor viewport) ▒▒▒▒▒▒▒▒▒▒▒▒ │
│                               │ ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒ │
├───────────────────────────────┴──────────────────────────────────────────────────────────────┤
│ [ Compressor        ▾ ] [ Add built-in ] [ Add plugin… ]          [ Remove ]        [ Close ] │  ← все disabled
│ Status: Offline render in progress - editing locked (оверлей заменяет обычную status-строку)  │
└──────────────────────────────────────────────────────────────────────────────────────────────┘
```

Примечание: если окно FX было закрыто к началу рендера — оно не открывается (существующий
`openFxPanel` делает `if (anyExportBusy()) return;`), ничего не меняется.

---

## 3. Взаимодействия

### 3.1 Открытие / закрытие / выбор трека

- Открытие: как сейчас — FX-чип на стрипе `MixerPanel` или кнопка тулбара (`onOpenFx` /
  `fxButton`). Повторный клик по FX-чипу того же трека закрывает окно (существующее поведение
  `openFxPanel`: visible && тот же track → hide). Если окно открыто на другом треке — следует на
  выбранный (setTrack + refresh + toFront).
- **Источник при открытии** — всегда **Track** (решение владельца: клип — только явным
  переключателем; никогда не запоминается между открытиями, даже если предыдущий раз был Clip).
  Внутри Track выбор строки: сохраняется по identity (kind+index+typeId) как сейчас; если
  сохранённого нет — первая строка; при пустой цепи — `-1` и empty-hint.
- **Закрытие**: `Close`; `Esc` — только когда фокус **не** в нативном редакторе и **не** в пикере
  (см. §3.13); скрытие окна хостом (`toggleOverlay` другого оверлея, закрытие сессии,
  `refreshTransportUi` при `!hasEdit`, конец рендера не закрывает). На закрытии: уничтожить
  встроенный редактор (release), снять блокер; состояние выбора/размера — не обязательно
  сохранять (размер окна помнит `MainComponent`, см. §1.1).
- **Смена выбранного трека в аранжировке** при открытом окне: окно следует
  (`setTrack(newTrack)` + `refresh()`); источник сохраняется (Track остаётся Track; Clip —
  выбирается выбранный в аранжировке клип нового трека, если он audio, иначе первый audio-клип,
  иначе state «нет аудиоклипов»); выбранный плагин сбрасывается на первую строку/ничего;
  редактор пересоздаётся по ключу. При смене сессии (`!hasEdit`) окно закрывается.

### 3.2 Переключение Track ↔ Clip (и выбор клипа)

- Клик по `Clip`: источник = Clip. Выбранный клип: если в аранжировке выбран аудиоклип этого
  трека — он; иначе первый аудиоклип (по времени старта из `getClips`); иначе списка нет →
  state «нет аудиоклипов», `clipBox` показывает `No audio clips` disabled, Add-кнопки disabled.
  `clipId` запоминается; выбранная строка цепи — первая (или −1); старый встроенный редактор
  уничтожается; создаётся новый по ключу (или state-карточка). Статус: пустой (без notice).
- Клик по `Track`: источник = Track; `clipId` можно помнить для возврата в Clip (если клип ещё
  жив); выбор строки — первая/сохранённая по identity (проще — первая, как при открытии).
  Редактор пересоздаётся.
- Смена клипа в `clipBox`: `clipIndex = findClipIndexById(track, clipId)`; если найден —
  перестроить цепь, selection = первая строка, редактор пересоздать; если `-1` (клип исчез
  между refresh) — выбор обновляется на следующий доступный клип (или state «нет клипов»),
  notice `Clip no longer exists (split, deleted or moved). Switched to Track.` не нужен, пока
  пользователь сам не выбрал: при **refresh**, если текущий `clipId` не найден, окно
  переключается на **Track** и даёт notice (§3.2 refresh), чтобы не держать «мёртвый» Clip.
- Счётчик `N/5` обновляется на каждом refresh (engine count `getClipPluginListSize`).
  Цвет: `textSecondary`; при `N >= 5` — `brand::warning`. Счётчик кликабелен? Нет (painted,
  `setInterceptsMouseClicks(false, false)`), tooltip — на caption/счётчике (через
  `getTooltip` области не сделать — tooltip на `ComboBox`/caption-компоненте; достаточно
  tooltip'а disabled-контролов и status-notice).

### 3.3 Выбор плагина в цепи

- Одиночный клик по строке `chainList` → `selectedRowsChanged` → выбор. Built-in: показать
  слайдеры (rebuild, если сменился typeId/index) или обновить значения (если тот же). External:
  правая зона = editor host / state-карточка. Старый редактор уничтожается **до** создания
  нового (строго на message thread).
- Стрелки ↑/↓ в `chainList` двигают выбор (стандарт `ListBox`) → то же поведение пересоздания
  редактора на каждом переходе. Это допустимо (один редактор в единицу времени, destroy→create
  синхронно); в доке для QA отметить возможную задержку на тяжёлом VST.
- Двойной клик по строке: для external — если встроенного редактора нет и плагин не missing,
  пытается `Open in window` (как быстрый fallback); иначе ничего (selection уже сработал).
- `refresh()` (по `Session` change-сообщениям, пока окно видимо): перестраивает цепь; сохраняет
  выбор по identity `(builtin, index, typeId)` / `(external index)`; **редактор** пересоздаёт
  только при смене ключа; если выбранный плагин исчез — выбор переходит на ближайшую строку
  (следующая, иначе предыдущая, иначе −1), редактор уничтожается. Смена `clipId`-адресации —
  ключ редактора включает `clipId`.

### 3.4 `Add built-in`

1. Пользователь выбирает тип в `builtinBox` (каталог `rrs::builtin::effects()`, как сейчас) и
   жмёт `Add built-in`.
2. Track: `session.insertBuiltinPlugin(trackIndex, typeId, error)`;
   Clip: `session.insertClipBuiltinPlugin(trackIndex, clipIndex, typeId, error)`.
3. Успех: `refresh()`, выбрать только что вставленный элемент (последний своего вида; для
   built-in — по `pluginIndex`+`typeId`, как сейчас), status `Added <displayName>.`;
   редактор пересоздаётся (built-in редактора не имеет — просто слайдеры).
4. Отказ: `error` (текст Session) → status в `errorText` + `onNotice(error, true)`. Если клип у
   лимита — кнопки были disabled заранее; гонка (лимит занят параллельно) → Session вернёт
   ошибку лимита, покажем её как есть + notice `Clip is at the plugin limit (5).`

### 3.5 `Add plugin…` — вставка внешнего VST на трек и на клип

**Рекомендация: встроенный пикер-диалог внутри окна FX (модальный child `FxPanel`), а не
расширение `PluginBrowser` целью Clip.**

Обоснование:
- один окно-центричный поток: выбрал источник (Track/Clip) → `Add plugin…` → выбрал плагин →
  он тут же выделен в цепи, справа — его редактор; никаких переключений между двумя оверлеями
  (`toggleOverlay` прячет один при показе другого) и потери контекста «куда вставляю»;
- `PluginBrowser` остаётся своим инструментом (скан, поиск, пресеты, «Open/Remove» трековых
  плагинов), его UI/логика не раздуваются третьим режимом «цель — клип»; меньше риск регресса
  Epic 3/5 и меньше кода;
- путь вставки для Track и Clip одинаков (один диалог, разный вызов Session).

**Решение владельца:** встроенный модальный пикер в окне FX; `PluginBrowser` **не меняется**.
Влияние на `USAGE*`: новый раздел про `Add plugin…` и пикер (docs-writer).

**Спек пикера:**

```
┌─ FxPanel 1000×640 ────────────────────────────────────────────────────────────────────────────┐
│  ░░░░░░░░ scrim (bgWindow @60%) поверх всего окна Fx ░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░ │
│  ░  ┌──────────────────────────────────────── 520×420, bgPanel, border ───────────────────┐ ░ │
│  ░  │ Add plugin - Clip "vocal"                                                           │ ░ │
│  ░  ├─────────────────────────────────────────────────────────────────────────────────────┤ ░ │
│  ░  │ [ Search plugins…                            ]                         [  Scan  ]   │ ░ │
│  ░  ├─────────────────────────────────────────────────────────────────────────────────────┤ ░ │
│  ░  │ ┌─────────────────────────────────────────────────────────────────────────────────┐ │ ░ │
│  ░  │ │ Dragonfly  / Hall Reverb                                                        │ │ ░ │
│  ░  │ │ FabFilter  / Pro-Q 3                                                            │ │ ░ │
│  ░  │ │ TDR        / Nova                                                               │ │ ░ │
│  ░  │ │ … (ListBox, row 24, vertical scroll)                                            │ │ ░ │
│  ░  │ └─────────────────────────────────────────────────────────────────────────────────┘ │ ░ │
│  ░  ├─────────────────────────────────────────────────────────────────────────────────────┤ ░ │
│  ░  │ Effects only; inserted at the end of the chain.                                     │ ░ │
│  ░  │                                              [ Insert ]   [ Cancel ]                 │ ░ │
│  ░  └─────────────────────────────────────────────────────────────────────────────────────┘ ░ │
│  ░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░ │
└──────────────────────────────────────────────────────────────────────────────────────────────┘
```

- Открытие: `Add plugin…` (enabled если есть источник, не busy, не лимит клипа). Заголовок
  `Add plugin - TRK <n> <name>` / `Add plugin - Clip "<clip name>"`.
- Данные: `PluginHost::getKnownPlugins(searchText)` — известные **эффекты** (тот же фильтр
  kind=Effects, что у `PluginBrowser`; инструменты не предлагаются для FX-цепи). Строки
  `vendor / name` (`PluginIdentity`-стиль); поиск — по подстроке (регистронезависимо), как в
  PluginBrowser; `Search plugins…` — writable `juce::TextEditor` (временно переводит фокус-гейт
  в `TextField`, транспортные хоткеи при печати не срабатывают — существующее правило
  `HotkeyGate`).
- `Scan` — `host.startScan(false, …)`; пока скан идёт — кнопка disabled/«Scanning…» и прогресс
  (можно строкой в footer: `Scanning… N plugins known`), список обновляется по таймеру (как в
  PluginBrowser, 5 Гц), фокус на поле поиска сохраняется. Пока known пуст — footer
  `No known plugins yet. Press Scan to search for plugins.`, `Insert` disabled.
- `Insert` (или двойной клик по строке / Enter при фокусе в списке): вызвать
  `session.insertPlugin(trackIndex, desc)` — Track — или
  `session.insertClipPlugin(trackIndex, clipIndex, desc, error)` — Clip; (вставка в конец цепи).
  Успех → закрыть пикер, `refresh()`, выбрать вставленный плагин (последний external), status
  `Added <vendor / name>.`, справа — его редактор/state-карточка. Отказ → ошибка в footer
  пикера (`brand::errorText`) и не закрывать (если отказ из-за лимита — текст Session; UX
  заранее блокирует кнопку при 5/5).
- `Cancel` / `Esc` / клик по scrim — закрыть пикер без изменений. Esc при открытом пикере
  закрывает **пикер**, не окно FX.
- Пока пикер открыт, встроенный редактор `FxPanel` не уничтожается и не получает ввод
  (scrim-блокер перехватывает мышь).
- After insert: если плагин `missing` при вставке/создании инстанса не удалось — Session
  вернёт `false`+ошибку, покажем в пикере.

### 3.6 `Remove`

- Без диалога подтверждения (undo покрывает): Track-built-in `removeBuiltinPlugin`;
  Track-external `removePlugin` (его отдельное окно закрывается движком); Clip-built-in
  `removeClipBuiltinPlugin`; Clip-external `removeClipPlugin`.
- Порядок операций: (1) если выбранный плагин имеет встроенный редактор — уничтожить его
  (release) **до** вызова Session; (2) вызов Session; (3) при отказе — error в status +
  `onNotice`, редактор пересоздать (если был) / остаться на ключе; (4) успех — `refresh()`,
  выбрать ближайшую строку (следующая, иначе предыдущая, иначе −1), status
  `Removed <label>. Undo: Ctrl+Z.` (на macOS `Cmd+Z` — текст по платформе, как в других
  сообщениях студии; допустимо нейтральное `Undo is available.`). Для external это структурное
  сохранение проекта (Session уже сохраняет) — оно же откатывается undo.
- Missing-плагин удаляется так же (Remove enabled) — без редактора.

### 3.7 `Open in window` / `Embed` (и слот одного редактора)

**Инвариант:** у инстанса плагина в единицу времени существует **не более одного** редактора —
либо встроенный (child в окне FX), либо в отдельном окне (`PluginEditorWindow` из
`StudioUIBehaviour::createPluginWindow`, создаваемое движком из `PluginWindowState::showWindow`).
Оба пути (FxPanel и `PluginBrowser` → `Session::showPluginEditor` / `showClipPluginEditor`) идут
через **слот редактора Session/UIBehaviour**, поэтому второй редактор на тот же инстанс не
появляется.

**`Open in window`** (заголовок правой зоны, только external):
1. Слот освобождает встроенный редактор (destroy-before-create на message thread — FxPanel
   снимает child, слот делает `reset()`).
2. `showPluginEditor(trackIndex, pluginIndex)` / `showClipPluginEditor(trackIndex, clipIndex,
   pluginIndex)` → `ExternalPlugin::showWindowExplicitly()` → движок через
   `StudioUIBehaviour::createPluginWindow` создаёт `PluginEditorWindow`
   (`state.pluginWindow`, `state.isWindowShowing()`), кладёт туда `Plugin::createEditor()`.
3. Успех (`state.isWindowShowing()` / `state.pluginWindow != nullptr`) → правая зона переходит в
   состояние «отдельное окно» (`Bring to front` / `Embed`). Отказ (окно не создалось; плагин
   без редактора) → status error `Could not open the plugin editor.` + `onNotice`, вернуться к
   state-карточке; если встроенный редактор был — попытаться пересоздать (один раз, по ключу).

**`Bring to front`** — поднять/сфокусировать отдельное окно: через слот достать
`state.pluginWindow` (наш `PluginEditorWindow` / `DocumentWindow`) и вызвать
`toFront(true)` / `setMinimised(false)`.

**`Embed`** (возврат из отдельного окна в окно FX; решение владельца — кнопка есть всегда в
состоянии «отдельное окно»):
1. Слот закрывает отдельное окно через `PluginWindowState` плагина (`ExternalPlugin::windowState`,
   публичный `std::unique_ptr<WindowState> windowState` у `Plugin`, либо `plugin->windowState.get()`;
   `closeWindowExplicitly()` удаляет `pluginWindow` — а с ним и content-editor; если окно уже
   скрыто/`pluginWindow` не пуст, но `isWindowShowing() == false`, гарантированно сбросить
   `pluginWindow` через `hideWindowForShutdown()`/`deleteWindow()`-путь, чтобы не осталось
   второго живого редактора). `wasExplicitlyClosed`/`temporarilyHidden` движка после этого
   сбрасываются вызовом `showWindowExplicitly()` при следующем `Open in window` (слот это не
   обходит).
2. Слот получает editor заново: `externalPlugin->createEditor()` (Tracktion
   `Plugin::EditorComponent`, `std::unique_ptr<juce::Component>`; nullptr = нет редактора) и
   отдаёт владение встроенному слоту (FxPanel добавляет `Component*` child'ом в
   `editorContainer`; lifetime — слот/FxPanel, на message thread).
3. Успех → правая зона = editor host (рамка/скролл/constrainer по §1.4.1), редактор
   **не** дублируется с отдельным окном (его уже нет), фокус — в редактор. Ошибка
   закрытия/создания (`nullptr`/исключение плагина) → status error + `onNotice`, состояние
   `No in-window editor` / `Could not create the plugin editor.` + `Retry`, отдельное окно
   закрыто.

**Перехват `PluginWindowState` / слот (требуемый API, для §6):**
- Session/UIBehaviour хранит на каждый адресуемый плагин (`track`-external или `clip`-external
  по `EditItemID`, ключ = `(source, trackIndex, clipId, kind, index/typeId)` как в §1.4.1)
  состояние слота: `None | Embedded | Window`, `std::unique_ptr<juce::Component> embedded`.
- `bool session.showPluginEditor(track, pluginIndex)` и `showClipPluginEditor(track, clipIndex,
  pluginIndex)`: **сначала** освобождают встроенный редактор этого плагина, если он у слота,
  затем `showWindowExplicitly()`. Это закрывает гонку «PluginBrowser → Open» при живом
  встроенном редакторе (второго `AudioProcessorEditor` на одном инстансе не возникает).
- `isTrackPluginEditorWindowOpen(track, pluginIndex)` / `isClipPluginEditorWindowOpen(track,
  clipIndex, pluginIndex)` — правда, если `plugin->windowState != nullptr &&
  state->isWindowShowing()` (а также если `pluginWindow != nullptr`); используется для выбора
  состояния «отдельное окно» при refresh/выборе плагина.
- `closeTrackPluginEditorWindow(...)` / `closeClipPluginEditorWindow(...)` — удалить
  `state->pluginWindow` (`closeWindowExplicitly()`; при `pluginWindow != nullptr` и не
  показывающемся — принудительный сброс `hideWindowForShutdown()`), с проверкой
  `isWindowShowing() == false` после. Используется `Embed`.
- `acquireTrackPluginEditor(track, plugin, juce::String& error)` / `acquireClipPluginEditor(...)`
  → `juce::Component*` (владение у слота; `nullptr` + `error` = нет редактора/ошибка);
  `releaseTrackPluginEditor()` / `releaseClipPluginEditor()` — уничтожить встроенный редактор
  слота (`unique_ptr::reset()`, child предварительно снят FxPanel); вызывается при смене
  ключа, `Remove`, `Close`/скрытии окна, `Open in window`, конце сессии.
- `Embed` = `close*PluginEditorWindow()` → `acquire*PluginEditor()` (строго в этом порядке на
  message thread).
- Движок может сам закрывать отдельное окно (`PluginWindowState` таймер/уэксплицит,
  `hideWindowForShutdown()` при `processingChanged`, смена устройства, уход плагина) — слот
  при `refresh()` и по `Session` change-сообщению перепроверяет `isWindowShowing()`: если окно
  исчезло (пользователь закрыл крестиком `PluginEditorWindow::closeButtonPressed` →
  `closeWindowExplicitly`), состояние «отдельное окно» меняется на «встроенный редактор»
  (создать заново) или на editor-host, если плагин ещё выбран; встроенный редактор движком
  не затрагивается (он не в `pluginWindow`), но при `processingChanged`/`hideWindowForShutdown`
  редактор не уничтожается — это нормально.
- Всё — на message thread; `PluginEditorWindow` (`src/studio/AudioEngine.cpp`) можно оставить
  как есть (он уже владеет content и помнит `lastWindowBounds`); при `Embed` закрытое окно
  просто удаляется движком, `lastWindowBounds` не мешает.

### 3.8 Слайдеры built-in: drag / reset / guidance — как сейчас

- **Живые значения (FX-фикс `0d6f930`/merge `833cf2f`):** `ParamRow` стартует с `currentValue`
  (`setRawValue`, `dontSendNotification` + guard) — при открытии окна видны применённые значения,
  а не дефолт до первого drag; обновление после правки/сцены/undo идёт по ключу `paramID` или
  `name` (`matchesKey`), `rebuildParameters` вызывает `updateParameterValues`, а `pollNeedsRefresh`
  для видимого built-in FX сверяет `getBuiltinPluginParameters`/`getClipBuiltinPluginParameters` с
  отображаемыми раз в ~200 мс (5 Гц; drag-строки и не-built-in пропускаются) — transient scene
  apply (`persist=false` без change-message) тоже доходит до слайдеров. Ложных save/undo/change
  нет; drag = один undo, undo/redo — один шаг (`EPIC9_GAPS.md` §5.4t, тест `fx panel: built-in
  sliders show the live parameter values on open, refresh, scene switch and undo`).
- Поведение `ParamRow` не меняется: guidance-bar (зелёная typical-зона, красная вне, белый тик
  neutral/default), двойной клик = default, `Reset` = default, tooltip label + hint + typical +
  default + range.
- Drag = один undo-шаг:
  - Track: `beginBuiltinParameterGesture()` / `setBuiltinPluginParameter(..., joinGesture=true)` /
    `endBuiltinParameterGesture()` (как сейчас);
  - Clip: `beginClipBuiltinPluginParameterGesture()` /
    `setClipBuiltinPluginParameter(..., joinGesture=true)` /
    `endClipBuiltinPluginParameterGesture()`.
- Клик без drag (или `Reset`/двойной клик) — один commit (`joinGesture=false`), как сейчас.
- Ошибка Session в live/commit — status `errorText` + `onNotice`; слайдер возвращается к
  живому значению при следующем refresh (не оставляем «фантом»).
- В режиме Clip подпись-хинт внизу/слева напоминает «applies only while it plays»; на самих
  слайдерах ничего не меняется.

### 3.9 Ошибки, notices, status

- Единая строка status внизу окна (`textSecondary`/`errorText`). Успех/инфо — слева;
  ошибки `Session` — дословный текст `error`/`getLastError()`.
- Все ошибки additionally уходят в `onNotice(message, isError)` → статус-строка `MainComponent`
  (как сейчас), чтобы сообщение было видно и после закрытия окна.
- Ошибки пикера показываются **в пикере** (footer), не в основном status; при закрытии пикера
  успешной вставкой — status основного окна.
- Notice при исчезновении клипа/сессии: `Clip no longer exists …` через status окна + onNotice.

### 3.10 Лимит 5 для клипа

- Источник истины — `session.getClipPluginListSize(trackIndex, clipIndex)` (все узлы движка,
  включая некаталожные). Порог — `maxPluginsOnClip` (5).
- При `N >= 5`: `Add built-in`, `Add plugin…`, `builtinBox` disabled; тултипы объясняют
  `Clip limit reached: 5 plugins (built-in + VST)`; счётчик `5/5` в `brand::warning`; caption
  `Chain (5/5)`.
- Track этим не ограничен (лимита нет).
- Если лимит достигнут после refresh (внешний путь, например, apply сцены) — просто disabled
  состояние; notice не нужен (не действие пользователя).

### 3.11 Missing плагин

- Определяется по `PluginIdentity::missing` / `PluginInfo::missing` (для трека и клипа).
- Строка: label `brand::warning`, бейдж `Missing`.
- Правая зона: карточка `Plugin not found.` (см. d3). `Open in window` disabled;
  `Remove` enabled; `Add` не зависит.
- Плагин в состоянии «missing» **не** создаёт редактор и не пытается его создать.
- State в проекте/сцене сохраняется (Session его хранит; удаление — явное действие
  пользователя, undo возвращает).

### 3.12 Busy lock

- `MainComponent::refreshTransportUi` при `busy` (`anyExportBusy()`): уже вызывает
  `fxPanel.setEnabled(!busy)` + держит `"fx"` в `editlock::lockedPanels`; дополнительно —
  `fxPanel.setLocked(busy)` (новый метод): рисует scrim + текст, включает blocker поверх
  editor viewport, делает disabled Close/все контролы (дублирует общий `setEnabled`).
- Окно не закрывается рендером и не уничтожает редактор; после рендера `setLocked(false)` —
  scrim снят, `refresh()`, редактор жив.
- `openFxPanel` при busy по-прежнему не открывает окно (`return`).
- Клик по editor blocker'у ничего не делает; нативный плагин не получает ни мыши, ни
  клавиш (blocker — mouse-прозрачный только для no-op, keyboard focus с редактора снимается
  при lock: `editor->giveAwayKeyboardFocusIfAny()` / перевод фокуса на сам blocker, чтобы
  хоткеи транспорта не уходили в плагин; сам транспорт при busy выключен по существующему
  правилу).

### 3.13 Фокус и клавиатура

- **Транспортные хоткеи не меняются и не перехватываются окном.**
  - `hotkeys::gates(Focus, pianoRollVisible)` остаётся как есть; FX-окно **не** добавляет
    новое закрытие гейтов (в отличие от piano-roll). Пока фокус в хроме окна FX и это не
    writable `TextEditor` — `Space/R/A/Home/±/Z` продолжают работать как в `MainComponent`
    (`focusKind = OtherControl`). Поэтому кнопки FX-окна не берут клавиатурный фокус по клику
    (`setWantsKeyboardFocus(false)` для `BrandButton`, `ComboBox` не фокусировать; `chainList`
    допускает фокус для стрелок, но `Space` сам не потребляет);
  - если фокус в `Search plugins…` пикера (writable `TextEditor`) — существующее правило
    `Focus::TextField` само отключает транспортные хоткеи на время печати (как в поиске
    `PluginBrowser`);
  - если фокус **внутри нативного редактора плагина** (пользователь кликнул в чужой UI) —
    клавиши принадлежат плагину; это ожидаемо, документируется в USAGE («клик по таймлайну/
    цепочке возвращает управление хоткеям»);
  - `Esc`: в хроме окна FX (фокус на `chainList`, пустой зоне, кнопках — но не в
    редакторе/пикере) — закрыть окно = `onClose()`; при открытом пикере — закрыть пикер;
    в нативном редакторе — принадлежит плагину (хост не перехватывает). Реализация: `Esc`
    обрабатывается `FxPanel::keyPressed` (или `keyListener` на фокусе списка), не глобальным
    `MainComponent::keyPressed`.
- `Tab`/`Shift+Tab` — стандартная JUCE focus traversal по контролам окна (список,
  слайдеры/редактор, кнопки); у нативного редактора своя internal tab-навигация.
- `Enter`/`Space` на сфокусированной кнопке — её нажатие (стандарт JUCE); т.к. кнопки не
  держат фокус по клику, конфликт с транспортом минимален.
- Пикер: `Enter` в списке/поиске = `Insert` (если Insert enabled), `Esc` = `Cancel`; стрелки
  двигают выбор в списке.

---

## 4. Доступность и эргономика

### 4.1 Типографика и отступы (согласовано с текущим FxPanel)

| Элемент | Шрифт | Цвет |
|---|---|---|
| Заголовок окна | `brand::uiSemiBold(16)` | `brand::textPrimary` |
| Заголовок правой зоны (имя плагина) | `brand::uiSemiBold(12)` | `brand::textPrimary` |
| Строки цепи / label параметра | `brand::uiRegular(12)` | `brand::textPrimary` (selected) / `brand::textSecondary` (обычная) |
| Caption (`Chain (N)`) / hint / footer | `brand::uiRegular(11)` | `brand::textSecondary` / `brand::textTertiary` |
| Бейдж (`Built-in`/`VST`/`Missing`), счётчик `N/5` | `brand::uiMedium(10)` | `textSecondary` / `brand::warning` (missing, 5/5) |
| Status | `brand::uiRegular(12)` | `textSecondary` / `brand::errorText` (ошибка) |
| Карточки состояний (title) | `brand::uiMedium(12)` | `textPrimary` (missing-заголовок — `brand::warning`) |
| Карточки состояний (body) | `brand::uiRegular(12)` | `textSecondary` |
| Слайдеры/Reset/guidance | без изменений (`ParamRow`) | без изменений |

Токены — только существующие (`src/ui/BrandColours.h`): `bgPanel`, `bgTertiary`, `bgElevated`,
`bgWindow`, `accent`, `accentMuted`, `border`, `borderHover`, `borderFocus`, `textPrimary`,
`textSecondary`, `textTertiary`, `textDisabled`, `success`, `warning`, `error`, `errorText`,
`meterTrough`, `record` (для красной зоны guidance). Новых цветов/ассетов/иконок-файлов нет;
иконки (если нужны) — только из существующего `IconCache` (Phosphor) или примитивы в `paint()`.
`BrandButton` — существующих стилей: `Primary` (`Add built-in`), `Secondary` (остальные,
включая `Open in window`, `Add plugin…`, пикер), `Chip` (сегменты `Track | Clip`).

### 4.2 Клавиатура и фокус

См. §3.13. Конфликты: (а) `Space` на сфокусированной кнопке — предотвращено отказом кнопок
от фокуса по клику; (б) фокус в редакторе — клавиши у плагина, это нормально; (в) пикер —
поиск как writable-поле, гейт `TextField` уже корректен; (г) `Esc` в редакторе не закрывает
окно.

### 4.3 Видимость источника

- Источник виден трижды: активный чип `Track`/`Clip` (акцентный фон), src hint под заголовком
  слева (что именно затронет добавление/удаление), подпись цепи `Chain (N)` / `Chain (N/5)`.
- В режиме Clip — выбранный клип с временем в `clipBox` и счётчик `N/5`.
- Кнопки `Add built-in` / `Add plugin…` всегда работают на **текущий источник** (тултип
  явно: `Insert the selected built-in effect at the end of the chain (current source)` /
  `Insert an external plugin at the end of the chain (current source)`).

### 4.4 Что видит новичок

- Built-in: guidance-полоса даёт «норму» (зелёная зона typical), красная — «скорее ошибка»,
  white tick — default; tooltip и подпись footer объясняют drag=undo + reset.
- External: справа — сам редактор плагина; footer сообщает, что настройки сохраняются с
  проектом и не откатываются undo; бейдж `VST` и `Open in window` подсказывают, что это
  чужой UI.
- Длинные имена плагинов обрезаются `…` (ellipsis), полное имя — в tooltip строки и в заголовке
  правой зоны (там места больше; при переполнении — тоже elipsis + tooltip).
- Состояния «нет редактора»/«missing»/«ошибка» — не пустая серая зона, а карточка с текстом
  и действием (кнопка/пояснение).
- Пустая цепь — явный hint и активные add-кнопки (не тупик).

### 4.5 Производительность/эргономика

- Пересоздание встроенного редактора — только по смене ключа и строго на message thread;
  на каждом `refresh()` (5 Гц и по сообщениям Session) редактор **не** пересоздаётся.
- Уничтожение редактора перед удалением плагина и перед закрытием окна — обязательно
  (нет висячих редакторов/утечек; один редактор на инстанс: встроенный **или** отдельное окно).
- При переключении источника/плагина возможна короткая задержка на тяжёлом VST; UI не
  блокирует рендер; состоянии busy не требуется.

---

## 5. Приёмочные UX-критерии (чек-лист)

1. Окно FX открывается по FX-чипу/кнопке тулбара, перетаскивается за пустую часть заголовка,
   ресайзится краем/углом (6/12 px), предпочтительный размер **1000×640**, минимум **840×560**,
   при ресайзе главного окна clamp'ится в `reduced(20)`; **позиция и размер сохраняются между
   запусками** в `juce::PropertiesFile` настроек приложения (`ui.fxWindowX`/`ui.fxWindowY`/
   `ui.fxWindowWidth`/`ui.fxWindowHeight`); старые файлы без X/Y — центрируются; битые/
   отсутствующие ключи → 1000×640; `Esc` отменяет drag/resize и возвращает полную геометрию;
   временно уменьшенное главное окно не сжимает сохранённый preferred-размер (P0-2).
2. В заголовке — `FX - TRK <n> <name>`, переключатель `Track | Clip` (активный виден
   акцентом), в Clip-режиме — `clipBox` (имя + время) и счётчик `N/5`.
3. Левая колонка `260 px`: цепь в порядке движка (built-ins, затем external), строки 24 px с
   номером, бейджами `Built-in`/`VST` (или формат) и `Missing`; selection — `accentMuted`;
   missing — `warning`-текст.
4. Выбран built-in → справа слайдеры `ParamRow` с guidance-bar; drag = один undo-шаг; двойной
   клик/Reset = default; tooltip как раньше; footer `Drag = one undo step...`. Для трека —
   `beginBuiltinParameterGesture`/`setBuiltinPluginParameter`/`end...`; для клипа —
   `beginClipBuiltinPluginParameterGesture`/`setClipBuiltinPluginParameter(joinGesture=true)`/
   `endClipBuiltinPluginParameterGesture`.
5. Выбран external с редактором → справа — нативный `AudioProcessorEditor` в рамке 1 px/inset 8,
   как child viewport'а; **fit-or-hide (P0-1):** редактор виден, только если целиком вписывается
   в viewport (fixed — центрируется по горизонтали сверху; resizable — в пределах constrainer);
   при `!fit` редактор скрыт (не уничтожен) и показана карточка `Editor WxH does not fit` /
   `Enlarge the FX window or use Open in window.`, `Open in window` активна; увеличение окна
   возвращает редактор без пересоздания; self-resize resizable-редактора перепроверяется
   `editorBoundsFitViewport`; чужой UI не перекрашивается и не прокручивается Viewport'ом. Footer
   про «сохраняется с проектом, не откатывается undo».
6. `Open in window` (заголовок правой зоны, только external) освобождает встроенный редактор
   через слот и открывает отдельное окно (`showPluginEditor` / `showClipPluginEditor`,
   `PluginEditorWindow` из `PluginWindowState`); состояние «отдельное окно» с `Bring to front` и
   `Embed`; при уже открытом отдельном окне встроенный редактор не создаётся; «Open» из
   `PluginBrowser` при живом встроенном редакторе сначала освобождает его (второго редактора на
   инстансе нет).
7. `Embed` (всегда доступна в состоянии «отдельное окно») закрывает отдельное окно через слот
   (`PluginWindowState::closeWindowExplicitly()` / сброс `pluginWindow`) и заново создаёт
   редактор встроенным (`Plugin::createEditor()`), возвращая editor host; отдельного окна после
   этого нет; повторный `Open in window` снова открывает одно отдельное окно; закрытие
   отдельного окна крестиком возвращает состояние к встроенному редактору (или state-карточке
   `Retry` при ошибке); ошибка `Embed` — status + `onNotice`, без двух редакторов одновременно.
8. External без редактора (`nullptr`) → карточка `No in-window editor` + `Open in window`
   enabled (fallback); ошибка создания → `Could not create the plugin editor.` + `Retry`;
   авто-повторов создания на каждом refresh нет.
9. Missing плагин (трек и клип) → label и бейдж `Missing`, карточка `Plugin not found.` с
   пояснением, `Open in window` disabled, `Remove` enabled, редактор не создаётся.
10. `Add built-in` вставляет тип из `rrs::builtin::effects()` в **текущий источник** (Track —
   `insertBuiltinPlugin`, Clip — `insertClipBuiltinPlugin`), новый элемент выделяется, status
   `Added <name>.`; отказ → ошибка в status + `onNotice`.
11. `Add plugin…` открывает встроенный модальный пикер (заголовок с источником/клипом, поиск,
    `Scan`, список известных эффектов, `Insert`/`Cancel`, `Esc`/scrim = отмена, двойной клик =
    вставка); вставка идёт в текущий источник (Track — `insertPlugin`, Clip —
    `insertClipPlugin`); ошибки показываются в пикере; `PluginBrowser` не изменён.
12. `Remove` — без подтверждения; встроенный редактор уничтожается **до** вызова Session;
    после успеха выбор переходит на соседнюю строку, status `Removed <label>. Undo: Ctrl+Z.`
    (для Track/Clip built-in и external; для missing тоже работает). Ошибка → status +
    `onNotice`, редактор восстанавливается.
13. Clip-режим: только `AudioClipBase` (MIDI-клипы в списке disabled с пометкой); выбор
    клипа — по `clipId`, на refresh индекс переразрешается через `findClipIndexById`; если
    клип исчез (split/delete/move) — окно переключается на Track и даёт notice; при
    отсутствии аудиоклипов — state-карточка и disabled add/remove.
14. Лимит 5 клипа: счётчик `N/5` из `getClipPluginListSize`; при `N >= 5` — `5/5` цветом
    `warning`, `Add built-in`, `Add plugin…`, `builtinBox` disabled с тултипом про лимит,
    `Remove` активна; на треке лимита нет.
15. Busy-lock: при офлайн-рендере (session export / stems / region export) окно остаётся
    видимым, затемнено scrim'ом с текстом `Offline render in progress - editing locked`, все
    контролы disabled, поверх editor viewport — blocker (клики/клавиши в нативный редактор не
    доходят), редактор не уничтожается; после рендера lock снимается, редактор жив; `"fx"`
    по-прежнему в `editlock::lockedPanels` (6 панелей, юнит-тест не меняется).
16. Клавиатура/фокус: транспортные хоткеи (`Space/R/A/Home/±/Z`) действуют в хроме окна FX
    как раньше (гейты `HotkeyGate` не закрываются); `Esc` в хроме закрывает окно (не в
    редакторе/не в пикере); в пикере `Esc` закрывает пикер; в нативном редакторе клавиши у
    плагина; кнопки FX не перехватывают `Space` по клику.
17. Смена источника/трека/клипа/плагина: старый редактор уничтожается до создания нового
    (один редактор в единицу времени, на message thread); `refresh()` без смены ключа редактор
    не пересоздаёт; при удалении выбранного плагина выбор → соседняя строка.
18. Закрытие окна (`Close`, Esc, скрытие хостом, конец сессии) уничтожает встроенный редактор
    и блокер; повторное открытие стартует с источника Track и размера из памяти.
19. Токены/шрифты — только из `BrandColours.h`/`BrandFonts.h`, кнопки `BrandButton`; новых
    цветов, ассетов, зависимостей нет; `gui`/`ui_ascii`-чек и существующие тесты зелёные
    (GUI-компоненты в тест-бинари не входят; чистая логика выбора источника/индексации, если
    выносится, — под юнит).
20. `USAGE_RU.md`/`USAGE.md` описывают `Add plugin…`, Clip-источник, лимит 5, `Open in window`,
    `Embed`, подпись про «не undo» и missing; `EPIC9_GAPS.md` §5.4o (delivery note) добавлен
    docs-writer'ом.
21. Повторное открытие окна FX после перезапуска приложения использует сохранённую геометрию
    `ui.fxWindowX`/`ui.fxWindowY`/`ui.fxWindowWidth`/`ui.fxWindowHeight` (в пределах min/max и
    области оверлея; `Esc`-отмена не сохраняет отменённый жест); настройки — приложения,
    `.tracktionedit`/проект не меняются.
22. Известные плагины для пикера берутся из `PluginHost::getKnownPlugins` (эффекты); скан из
    пикера не ломает состояние `PluginBrowser`; `PluginBrowser` не изменён (0 правок в файле).
23. **P3-3 FX (§8.1):** в окне FX — вторая строка 28 px (`Copy settings`, `Paste settings`,
    `Copy chain`, `Paste chain`, **`To track...`**; нижняя зона 96 → **124 px**, preferred/min не
    меняются); enabled по таблице §8.1.1; клипборд in-process (snapshot recipe-JSON; не
    персистится, не undo, не dirty; переживает закрытие/повторное окно FX; очищается в
    `~MainComponent`/`onSessionOpened`/`closeSession`); settings копируют params/state/
    эффективный `enabled` **без** `optional`; chain заменяет цепь scope точной цепью (одна
    undo-транзакция, persist); статусы `Copied…`/`Pasted…`/`Could not copy|paste: {error}`
    (ключи §8.1.3), предупреждения/ошибки — без частичных мутаций; Clip-лимит 5/мастер-лимит 16
    и защищённые системные вставки мастера соблюдаются; кнопка `To track...` открывает меню
    `Apply/Paste … to track` (§8.1.4) с модальным `TrackPickDialog` (top-level
    `juce::DialogWindow`; `TRK n <name>`, источник disabled, Enter/Esc), успех/ошибка/
    предупреждения по §8.1.4; пустая цепь как очистка — **follow-up M-A** (§8.6).
24. **P3-3 Markup (§8.2):** в меню региона — `Apply plugin settings to same group...` и
    `Apply chain to selected regions...` (enabled при `isRegion && scenesOk`); правило группы —
    `regionGroupKey` (trim prefix до первого `" - "` / `" — "`; пустой ключ → статус
    `Marker_NoGroupKey`, диалог не открыт); диалог `Apply to regions` (top-level
    `juce::DialogWindow`, §8.2.2): подсказка, выбор плагина (settings) / scope (chain)
    **текущего микса** (chain — только непустые scope), список целевых регионов чекбоксами
    (источник исключён, регионы без сцены не показываются), `All`/`None`, пусто →
    `Marker_ApplyDialogEmpty` + Apply disabled, `Apply`/`Cancel`/`Esc`/`Enter`; отчёт
    `Applied … to {n} scene(s)` (+ ` · skipped/incompatible: {n}`), ошибка →
    `Apply failed: {error}` + `onNotice`; батч-запись — **одна** undo-транзакция, при ошибке
    без мутаций; сцена активного региона не перетирается автосейвом (`onSceneActionDone` →
    `noteExternalStateChange`).
25. **P3-4 бейджи (§8.3):** в строке цепи и в header правой зоны — бейдж сцены по
    `SceneBadgeModel::decide/label`: `this scene` (accentMuted/accent), `other scene`
    (bgElevated/textSecondary), `missing in scene` (warning @22 % / warning); `this scene` — по
    `hasUnsavedSceneEdits()` (dirty контроллера; fallback — сравнение с base-миксом); тултип —
    короткий label; без опорной сцены/при `none` бейджа нет; существующие `Built-in`/`VST`/
    `Missing`/`BYP` и цвета строк не меняются; новые токены/иконки не вводятся; чистая логика
    бейджей покрыта unit.
26. **P3-4 предупреждения/режим (§8.4):** предупреждения apply/capture (capacity skip, missing
    clip/plugin, skipped target) доходят до статуса Markup/FX (`textSecondary`, суффикс
    ` · Marker_ApplySkipped {n}`, первое предупреждение — текстом в `onNotice(msg,false)`, полный
    список — tooltip; ошибки — `errorText`); индикатор восстановленного `Scenes follow regions` —
    тумблер Markup = фактическое состояние контроллера, акцентная полоса активного региона,
    бейдж `scene` на регионах со сценой, restored-бейдж `Marker_ScenesRestoredBadge` в Markup и
    рядом с чипом `scene` в заголовке FX; после неудачного восстановления режим/тумблер OFF +
    notice ошибки. `ui_ascii --i18n` OK (+8 ключей), RU-бюджеты 168/22 px соблюдены.

---

## 6. Изменения по файлам (для `cpp-audio-dev`, без реализации)

> **Выполнено (C3 `160867c`; P0 `c877ab9`);** актуальные изменения P0 — в §1.1 (позиция+размер,
> drag/resize, `Esc`), §1.4.1 (fit-or-hide, без скролла нативного редактора), §5 (обновлённые
> критерии 1/5/21); таблица ниже — исходный план C3, часть «позиция не хранится» перекрыта
> P0-2.

| Файл | Что меняется |
|---|---|
| `src/ui/FxPanel.h` | Модель источника `enum class Source { Track, Clip }`; `setTrack` (существующий) + выбор клипа (`setClipId`, `clipBox`, `clipIndex` переразрешается через `Session::findClipIndexById`); члены: `source`, `clipId`, `clipIndex`, `editorViewport`, `editorContainer`, `editorBlocker`, `juce::Component* embeddedEditor` (владение — у слота редактора Session/UIBehaviour, FxPanel только child; НЕ `unique_ptr` в FxPanel), `EditorKey` (source/track/clipId/kind/index/typeId), флаг attempt-failed, `locked`; кнопки `addPluginButton`, `openInWindowButton`, `bringToFrontButton`, `embedButton`, `retryEditorButton`, `insertPluginButton`, `scanPluginsButton`, `cancelPickerButton`, пикер-состояние (`pickerVisible`, `juce::TextEditor pluginSearch`, `juce::ListBox knownList`/модель, `juce::ComboBox clipBox`, `juce::Array<juce::PluginDescription> pickerKnown`, таймер обновления known); API для хоста: `setLocked(bool)`, `onEditorRequest`/`onEmbedRequest`/`onBringToFrontRequest` (или прямой доступ к слоту), `getPreferredWidth/Height`, `static constexpr minWidth=840/minHeight=560/preferredWidth=1000/preferredHeight=640`; `onClose`, `onNotice`, `onClipChanged` (опционально), `onUserResized` (финальный размер для персиста). Убрать `editButton` (роль — `Open in window`). |
| `src/ui/FxPanel.cpp` | Верстка по §1/§2 (заголовок 36 + сегменты Chip + clipBox + счётчик; левая колонка 260, строки 24 с бейджами; правая зона: header 32, `ParamRow`-viewport / editor host / state-карточки; footer 22; нижняя строка действий 96); painted бейджи/счётчик/scrim/рамка/resize-grips; обработка resize-мыши с clamp min/max (или через host-callback `onUserResize`); `paint`/`resized`; выбор источника/клипа; `rebuildChain()` с `getClipPlugins`/`getClipBuiltinPlugins`/`getClipPluginListSize`; `ensureEditor()`/`destroyEditor()` (destroy-before-create, ключ, refresh не трогает при том же ключе, ошибка создания → состояние retry); `addBuiltin()` → ветка Track/Clip; `openPicker()`/`closePicker()`/`insertFromPicker()` → `insertPlugin`/`insertClipPlugin` (+ известные плагины через `PluginHost&`); `removeSelected()` → ветка Track/Clip, `destroyEditor` до Session; `openInWindow()` → `showPluginEditor`/`showClipPluginEditor`; `setLocked()` (scrim + blocker, снятие фокуса с редактора); `keyPressed` для `Esc` (с учётом фокуса/пикера); `updateControls()` по `sourceAtLimit`/`missing`/`hasSource`; status-сообщения §1.6; `ParamRow` gesture-ветка для Clip (`beginClipBuiltinPluginParameterGesture`/`setClipBuiltinPluginParameter(joinGesture=true)`/`end...`). |
| `src/ui/PluginBrowser.{h,cpp}` | **Не меняется** (встроенный модальный пикер — решение владельца; 0 правок). `Open` в PluginBrowser продолжает вызывать `Session::showPluginEditor` — тот через слот освобождает встроенный редактор при необходимости. |
| `src/ui/MainComponent.h/.cpp` | `FxPanel fxPanel { session, pluginHost }` (изменить конструктор на `(Session&, PluginHost&)` — известные плагины для пикера); хранение пользовательского размера окна FX (`fxUserSize`/`fxBounds`) и clamp в `getLocalBounds().reduced(20)` в `resized()` (не затирать пользовательский размер предпочтительным при каждом resized); персистентность размера через существующий `settings` (`juce::PropertiesFile`): ключи `ui.fxWindowWidth`, `ui.fxWindowHeight` в `applyLoadedUiState()` (дефолт 1000×640, clamp в min 840×560 и в область оверлея) и запись в `persistUiState()`/по `onUserResized` с `saveIfNeeded()` (позиция не хранится — окно всегда центрируется); в `resized()` — реальные bounds FX-окна из сохранённого размера; в `refreshTransportUi` — `fxPanel.setLocked(busy)` рядом с `setEnabled(!busy)` (и при показе в `toggleOverlay`/`openFxPanel`); слот редактора: принять реализацию через Session/StudioUIBehaviour — см. ниже; `openFxPanel` — существующее поведение сохранить (same track → hide; другой → setTrack + refresh + toFront), добавить синхронизацию выбранного клипа при `setTrack` (передать «выбранный клип аранжировки» опциональным провайдером, как `selectedTrackProvider` у PluginBrowser); гарантировать destroy редактора при скрытии окна концом сессии/скрытием (`refreshTransportUi`, `closeSession`). |
| `src/studio/Session.h/.cpp` + `StudioUIBehaviour` (слот редактора) | Слот одного редактора на адресуемый плагин (трек/клип-external по `EditItemID`): состояние `None | Embedded | Window` + `std::unique_ptr<juce::Component> embedded`; API (см. §3.7): `acquireTrackPluginEditor(trackIndex, pluginIndex, juce::String& error) -> juce::Component*`, `acquireClipPluginEditor(trackIndex, clipIndex, pluginIndex, error)`, `releaseTrackPluginEditor()`, `releaseClipPluginEditor()`, `isTrackPluginEditorWindowOpen(...)`/`isClipPluginEditorWindowOpen(...)` (по `plugin->windowState->isWindowShowing()`/`pluginWindow != nullptr`), `closeTrackPluginEditorWindow(...)`/`closeClipPluginEditorWindow(...)` (через `PluginWindowState::closeWindowExplicitly()`, при необходимости сброс `pluginWindow` через `hideWindowForShutdown()`-путь). `showPluginEditor`/`showClipPluginEditor` сначала освобождают встроенный редактор этого плагина, затем `showWindowExplicitly()` — второй редактор на инстанс не создаётся (включая путь `PluginBrowser` → `Open`). `Embed` = `close*PluginEditorWindow` → `acquire*PluginEditor`. Всё на message thread; закрытие окна крестиком (`PluginEditorWindow::closeButtonPressed` → `closeWindowExplicitly`) и исчезновение окна движком (`hideWindowForShutdown`/`processingChanged`) ловятся перепроверкой `isWindowShowing()` в `refresh()`/change-сообщении. |
| `src/studio/AudioEngine.cpp` (`PluginEditorWindow`) | Без обязательных изменений: создаётся из `StudioUIBehaviour::createPluginWindow` по `PluginWindowState::showWindow`, `state.pluginWindow` удаляется `closeWindowExplicitly()`/`hideWindowForShutdown()` — этого достаточно для `Open in window`/`Embed`. Слоту нужен доступ к `externalPlugin->windowState` (`Plugin::WindowState`, публичный `unique_ptr`) — через Session (существующий `externalPluginAt`/`clipExternalPluginAt`). |
| `src/ui/EffectGuidance.h` | Не меняется. |
| `src/ui/EditActionLock.h` | Не меняется (`"fx"` уже в `lockedPanels`, 6 панелей). |
| `docs/USAGE_RU.md`, `docs/USAGE.md`, `docs/EPIC9_GAPS.md` | Вне кода C3 — docs-writer: описание окна FX (Track/Clip, лимит 5, пикер, `Open in window`, подпись «не undo», missing), delivery note §5.4o. |
| `src/ui/PluginTransferUiModel.h` | **P3-3/P3-4 (§8):** pure-модель in-process клипборда FX (`ClipboardKind { none, settings, chain }`, `ClipboardEntry { recipeJson, label, selector, scope }`, `rememberSettings`/`rememberChain`/`extract*Snapshot`/`hasClipboard`/`clearClipboard`), snapshot recipe-JSON (без `optional`), source/target choices (`collectSettingsChoices`/`collectChainChoices` — chain только непустые; `sameGroupTargets`/`otherSceneRegions`/`initialTargetSelection`), форматирование статусов (`Fx_Copied*`/`Fx_Pasted*`/`Fx_Copy|PasteFailed`/`Marker_ApplySkipped`/`sceneApplyStatus`), метки scope (`Transfer_Scope*`/`Transfer_ChainCount`). GUI-независим, unit в `tests/test_studio.cpp`. |
| `src/ui/PluginTransferDialogs.h` | **P3-3 (§8):** `TrackPickDialog` (радио-список `TRK n <name>`, source disabled, `Common_Ok`/`Common_Cancel`, Enter/Esc) и `RegionApplyDialog` (ComboBox источника, чекбоксы целей, `All`/`None`, `Marker_ApplyDialogEmpty`, Apply/Cancel, Enter/Esc); оба — модальные **top-level `juce::DialogWindow`** (как `ConcertRecordDialog`, native title bar), header-only. |
| `src/studio/Session.h/.cpp` | **P3-3 (`0f4b37d`):** `applyPluginSettingsRecipeToScope`, `applyChainRecipeToScope`, `applyPluginSettingsRecipeToTrack`, `applyChainRecipeToTrack`, `applyPluginSettingsToTrack`/`applyChainToTrack` (текущий микс/`-1`/0), `getMixSceneRecipes`; внутренние `applyPluginSettingsToTrackCore`/`applyPluginSettingsToClip`/`applyPluginSettingsToMaster`/`applyChainToClip`/`applyChainToMaster`/`resolveBusReturnTrack`; одна undo-транзакция + save (`persist=true`), ошибка без частичных мутаций; Clip 5, Master 16, системные вставки защищены; `PluginIdentity::isInstrument` (инструменты не матчатся переносом эффектов). |
| `src/ui/FxPanel.h/.cpp` | **P3-3 (§8.1):** вторая строка 28 px, нижняя зона 96 → **124 px** (`fxwin::bottomZoneHeight`); кнопки `copySettingsButton`/`pasteSettingsButton`/`copyChainButton`/`pasteChainButton`/`trackTransferButton` (`Fx_TrackTransferMenu`; Secondary 28, `setWantsKeyboardFocus(false)`), popup-меню `To track...` (`Fx_ApplySettingsTrack`/`Fx_ApplyChainTrack`/`Fx_PasteToTrack`/`Fx_PasteChainToTrack`), пикер `TrackPickDialog` через `juce::DialogWindow::LaunchOptions`; copy/paste через `transferui` + `Session::apply*RecipeToScope`, статусы §8.1.3 с предупреждениями-tooltip и `onNotice`; тултипы disabled-состояний. **P3-4 (§8.3/§8.4):** провайдеры `sceneModeProvider`/`activeRegionProvider`/`baseRecipeProvider`/`sceneDirtyProvider`/`sceneRestoredProvider`; бейдж сцены в `paintListBoxItem` (левее `BYP`/бейджа типа) и в header правой зоны; painted-чип `scene` (`Marker_SceneBadge`) + отдельный restored-бейдж (`Marker_ScenesRestoredBadge`) в заголовке. |
| `src/ui/SceneBadgeModel.h` | **P3-4 (§8.3):** `Kind`/`Presence`/`decide`/`label`/`tooltip` (tooltip = label), `recipeHasBuiltin`/`recipeHasExternal`/`recipeHasIdentity`, `presenceFor`/`badgeFor` с `std::optional<bool> sceneDirtyEdits` (dirty контроллера; fallback — base-сравнение). Pure, unit-тесты. |
| `src/ui/MarkerListPanel.h/.cpp` | **P3-3 (§8.2):** пункты меню `Marker_ApplySettingsToGroup`/`Marker_ApplyChainToRegions` (для регионов, `scenesOk`); `Marker_NoGroupKey`; `RegionApplyDialog` через `juce::DialogWindow::LaunchOptions`; источник — текущий микс (`captureMixStateAsRecipeJson(fullChains=true)`, choices с `sourceMarkerId=-1`); вызовы `Session::applyPluginSettingsToScenes`/`applyChainToScenes`, отчёт `Marker_ApplySettingsDone`/`ApplyChainDone` (+ `Marker_ApplySkipped`, первое предупреждение суффиксом + tooltip, `onNotice(msg,false)`), ошибка `Marker_ApplyFailed` + `onNotice`, `onSceneActionDone` → `noteExternalStateChange()`. **P3-4 (§8.4):** restored-бейдж `Marker_ScenesRestoredBadge` в заголовке (`accentMuted`/`accent`), тумблер = фактическое состояние, бейдж `Marker_SceneBadge` на регионах со сценой, полоса активного региона. |
| `src/ui/MainComponent.h/.cpp` | **P3-3/P3-4 (§8):** владение/очистка клипборда `transferui::clearClipboard()` в `~MainComponent`, `onSessionOpened`, `closeSession`; провайдеры FX/Markup (`sceneModeProvider`, `activeRegionProvider`, `baseRecipeProvider`, `sceneDirtyProvider` = `sceneController.hasUnsavedSceneEdits()`, `sceneRestoredProvider`); `onSceneActionDone` → `sceneController.noteExternalStateChange()`; `onNotice` в статус хоста. |
| `src/ui/UiText.h`, `src/ui/UiText.cpp`, `src/ui/UiTranslationsRu.cpp` | **P3-3/P3-4 (§8):** +8 ключей (`Fx_TrackTransferMenu`, `Transfer_ScopeTrack`/`Bus`/`Master`/`Clip`, `Transfer_ChainCount`, `Transfer_NoTargetTrack`, `Marker_ScenesRestoredBadge`); убраны `Transfer_OriginScene`/`Transfer_OriginCurrentMix`/`Transfer_PickTrackHint`/`Fx_SceneBadge*Tip`; `Marker_ApplySettingsPickTrack`/`Marker_ApplyChainPickTrack` в каталоге, в коде не используются. Проверка: `tools/check_ui_ascii.py src --i18n` OK, RU-бюджеты 168/22 px. |
| `tests/test_studio.cpp`, `tests/test_integration.cpp` | **P3-3/P3-4 (§8):** unit `PluginTransferUiModel`/`SceneBadgeModel` (клипборд, choices/targets/строки отчёта, бейджи active/base/other/dirty); integration — FX clipboard cross-track paste settings/chain (одна undo, предупреждения), region apply dialog model + panel report (одна undo), clip/master/bus-return scope paste (лимиты 5/16, системные вставки), recipe scope invalid/missing/persist=false, scene badges в FX-панели; `add_test = 12` не растёт. |

**Готовность C3 (для ревью/приёмки):** чек-лист §5 выполняется вручную; Release+ASan
`ctest` 12/12 на Linux-боксе; `grep -c add_test CMakeLists.txt` не растёт без нужды; новые
чистые хелперы (если появятся — например, выбор клипа/лимит-предикат) покрыты юнит-тестами;
режим `pluginEditor`-слота не течёт на смене/закрытии (проверка ASan/leak-детектором при
повторных переключениях).

---

## 7. Решения владельца (открытые вопросы §7 закрыты)

| # | Вопрос | Решение владельца | Где в доке |
|---|---|---|---|
| 1 | Дефолтный источник при каждом открытии окна FX | **Всегда Track**; клип — только явным переключателем `Track | Clip`. Не запоминается между открытиями. | §3.1 |
| 2 | Кнопка `Embed` из состояния «отдельное окно» | **Обязательна в C3**: закрыть отдельное окно через `PluginWindowState` и заново создать редактор встроенным. Требуемый API слота — в §3.7; `PluginBrowser`/`PluginEditorWindow` не ломаются. | §2 (b), §3.7, §6 |
| 3 | Хранение размера окна FX между запусками | **Persist между запусками** через существующий `juce::PropertiesFile` настроек приложения `MainComponent`: ключи `ui.fxWindowWidth`, `ui.fxWindowHeight` (только размер, без позиции — окно всегда центрируется; настройки приложения, не проекта). Запись в `persistUiState()`/по финалу resize, чтение в `applyLoadedUiState()`, clamp min 840×560 / область оверлея; мусор/отсутствие → 1000×640. Новых сторов/файлов/дизайн-систем нет. | §1.1, §5 (п.1, 21), §6 |
| 4 | Вставка внешнего плагина на трек/клип | **Встроенный модальный пикер в окне FX**; `PluginBrowser` не меняется. | §3.5, §5 (п.11), §6 |

**Вне вопросов владельцу (дефолты по умолчанию, меняются без архитектурных последствий):**

- **`VST`-бейдж:** показывать формат из `PluginInfo::format` (`VST`/`AU`/`LV2`), пустой → `VST`
  (информативнее, ничего не ломает).
- **Смена выбранного трека при открытом окне:** окно следует за выделением (текущее поведение
  `openFxPanel`), источник сохраняется (Track → Track; Clip → выбранный/первый audio-клип нового
  трека, иначе state «нет аудиоклипов»).
- **Повторное открытие после закрытия:** источник сбрасывается на Track (п.1), размер берётся из
  настроек (п.3), выбор трека/плагина не запоминается.

Открытых вопросов, блокирующих C3, не осталось.

---

## 8. P3-3/P3-4 UI: копирование/применение и бейджи сцены (остаток P3)

> **Статус:** UX-спека синхронизирована с кодом и **доставлена** — ветка
> **`feat/p3-3-p3-4-ui`**: коммиты **`14d4f7c`** + фикс **`0f4b37d`**, **merge `76cbf02`** в
> `main` (`merge: P3 remainder — FX copy/paste settings and chains, apply to group/regions,
> scene badges and warnings`); дельта-ревью **`approve with comments`** на `0f4b37d`; гейт 2 на
> `0f4b37d`: Release **12/12** (`334.23 s`), ASan **12/12** (`384.92 s`) (на `14d4f7c` был зелёный:
> Release 12/12 `331.46 s`, ASan 12/12 `380.09 s`). **P3 полностью закрыт.** Документ
> описывает **реализованное** поведение (отклонения от исходного проекта помечены ниже);
> открытые follow-up'ы (M-A и др.) — `EPIC9_GAPS.md` §5.4v / `HANDOFF_MIX_MASTERING.md` §7.13,
> остаточные UX-вопросы — §8.6. Опирается на: EN/RU-каталог (`src/ui/UiText.h`),
> `PluginSettingsTransfer.h` (P1-5), `Session::applyPluginSettings*`/`applyChain*` (P1-5 + `0f4b37d`),
> `SceneBadgeModel.h`, `RegionMixScene.h::regionGroupKey`, `MixRecipeApply`/`warnings`.
> Pure-модели: **`src/ui/PluginTransferUiModel.h`** и **`src/ui/PluginTransferDialogs.h`**
> (не `FxClipboardModel.h`). Новые ключи EN/RU (§8.5) — 8 штук кумулятивно к `77d15e5`.

### 8.1 Окно FX: `Copy settings` / `Paste settings` / `Copy chain` / `Paste chain` / `To track…`

#### 8.1.1 Размещение и контролы

- Нижняя зона окна FX — **124 px** (`fxwin::bottomZoneHeight = 124`, было 96): строка действий
  (28 px) + **вторая строка** 28 px (gap 6) + строка статуса 22 px (gap 8):

```
├──────────────────────────────────────────────────────────────────────────────────────────────┤
│ [ Compressor        ▾ ] [ Add built-in ] [ Add plugin… ] [ Bypass ]   [ Remove ]   [ Close ]  │ ← action 28
│ [ Copy settings ] [ Paste settings ] [ Copy chain ] [ Paste chain ] [ To track... ]           │ ← transfer 28
│ Status: Copied chain: TRK 3 Vocal                                                            │ ← status 22
└──────────────────────────────────────────────────────────────────────────────────────────────┘
```

- Во второй строке — **пять** кнопок `BrandButton::Secondary`, высота 28, ширина по тексту + 12
  (min 112; **RU ≤ 168 px**), gap 8, выравнивание слева: `Copy settings`, `Paste settings`,
  `Copy chain`, `Paste chain`, **`To track...`** (`Fx_TrackTransferMenu`). **Шеврона `▾` у
  `Paste settings`/`Paste chain` нет** (отклонение от исходного проекта §8.1.4): кросс-трек
  действия вынесены в отдельную кнопку `To track...` с popup-меню. Кнопки без клавиатурного
  фокуса по клику (`setWantsKeyboardFocus(false)`).
- Подсказки (существующие ключи, без новых): `Copy settings` → `Fx_CopySettings` (при missing —
  `Fx_MissingTitle`); `Paste settings` → `Fx_PasteSettings` (при missing — `Fx_MissingTitle`);
  при пустом клипборде — `Fx_NoClipboard`; `Copy chain` → `Fx_CopyChain` (при пустой цепи тултипа
  нет); `Paste chain` → `Fx_PasteChain` / `Fx_NoClipboard`; `To track...` →
  `Fx_TrackTransferMenu`. При `busy`/locked тултипы не важны (scrim §3.12).
- Вторая строка видна всегда (Track/Clip/Master), в т.ч. при пустой цепи/отсутствии сессии —
  кнопки disabled по таблице.

| Контрол | Стиль / размер | Enabled когда | Поведение | Статус (ключ → EN / RU) |
|---|---|---|---|---|
| `Copy settings` | `BrandButton::Secondary`, h 28, RU ≤ 168 | `hasSource && !locked && selectedEntry() != nullptr && !selectedIsMissing()` | Снимает полный snapshot текущего микса (`captureCurrentRecipe` → `MixRecipe` v3 JSON, `fullChains=true`), затем `transferui::rememberSettings(recipeJson, numAudioTracks, selector, label, error)`: в клипборд кладётся **snapshot recipe-JSON** + `selector` (built-in `typeId` / external `vendor`+`name`+`ordinal`, scope) + `label`; `optional` **не переносится**. Ошибка чтения/снапшота — статус-ошибка без изменений клипборда | Успех: `Fx_CopiedSettings` `Copied plugin settings: {name}` / `Скопированы настройки плагина: {name}` (`{name}` = label выбранного). Capture-предупреждения — суффикс ` · Marker_ApplySkipped {n}` + tooltip. Ошибка: `Fx_CopyFailed` `Could not copy: {error}` / `Не удалось скопировать: {error}` + `onNotice(error,true)` |
| `Paste settings` | то же | `hasSource && !locked && clipReady && selectedEntry() != nullptr && !selectedIsMissing() && clipboard.kind == settings` | `Session::applyPluginSettingsRecipeToScope(clip.recipeJson, clip.selector, currentScopeAddress(), ...)`: вставляет настройки в **выбранный** плагин целевого scope по совпадению (built-in — тот же `typeId`; external — `vendor`+`name`); `optional` цели сохраняется; несовпадение → отказ без мутаций; **одна undo-транзакция + один save** (`persist=true`); обновляет слайдеры/редактор | Успех: `Fx_PastedSettings` `Pasted plugin settings: {name}` / `Вставлены настройки плагина: {name}` (`{name}` = label цели); предупреждения — ` · Marker_ApplySkipped {n}` + `onNotice(msg,false)` + tooltip. Отказ/ошибка: `Fx_PasteFailed` `Could not paste: {error}` / `Не удалось вставить: {error}` + `onNotice(true)` |
| `Copy chain` | `Secondary`, h 28, RU ≤ 168 | `hasSource && !locked && clipReady && !entries.empty()` | Снимает snapshot текущего микса (`fullChains=true`) и `transferui::rememberChain(recipeJson, numAudioTracks, scope, label, error)` — **только из полного точного snapshot** (`pluginsExact=true`; иначе отказ «The source chain is sparse…»); в клипборд — snapshot JSON + scope-источник + label | Успех: `Fx_CopiedChain` `Copied chain: {name}` / `Скопирована цепь: {name}` (`{name}` = подпись scope-источника: `TRK n <name>` / `Clip "<имя>"` / `Master`). Ошибка: `Fx_CopyFailed` |
| `Paste chain` | `Secondary`, h 28, RU ≤ 168 | `hasSource && !locked && clipReady && clipboard.kind == chain` | `Session::applyChainRecipeToScope(clip.recipeJson, clip.scope, currentScopeAddress(), ...)` — **заменяет** цепь целевого scope точной цепью из клипборда (лишние удаляются, недостающие вставляются, совпадающие обновляются; `optional`/state/enabled как в P1-3); лимиты: Clip **5**, Master **16** + защита системных вставок; **одна** undo-транзакция + save; ошибка — без частичных мутаций | Успех: `Fx_PastedChain` `Pasted chain: {name}` / `Вставлена цепь: {name}`; предупреждения — ` · Marker_ApplySkipped {n}` + `onNotice(false)` + tooltip. Отказ/лимит/ошибка: `Fx_PasteFailed` + `onNotice(true)` |
| `To track...` | `Secondary`, h 28, RU ≤ 168 | `hasSource && !locked` | Открывает popup-меню кросс-трек действий (§8.1.4): `Apply settings to track` / `Apply chain to track` / `Paste settings to track` / `Paste chain to track` (меню `withTargetComponent(&trackTransferButton)`) | Меню; ошибка — статус FX `Fx_PasteFailed` / `Transfer_NoTargetTrack` + `onNotice(true)` |

- **Пустая цепь как «очистка» не реализована (follow-up M-A, см. §8.6):** `extractChain` на пустой
  цепи возвращает ошибку `The source chain is empty.` (`Fx_CopyFailed`), а `collectChainChoices`
  перечисляет только **непустые** scope (`count > 0`). Вставить пустую цепь (удалить все плагины
  целевого scope) сейчас нельзя; для очистки — Remove/Load `mix.json` с пустой цепью/сцена.
- Все кнопки дополнительно disabled при `locked` (офлайн-рендер: `setLocked`/scrim §3.12),
  `!hasSource` (нет сессии/трека), в Clip-режиме без разрешённого клипа (`clipReady`).
- После paste `refresh()` перерисовывает список цепи/слайдеры built-in параметров; редактор
  external пересоздаётся по ключу (state применился к тому же инстансу — ключ не меняется).
- Copy-операции не создают undo-шаг и не помечают проект dirty; capture-предупреждения
  показываются в статусе FX (суффикс + tooltip), но `onNotice` на успешный copy не вызывается.
- Paste-предупреждения (skipped/incompatible/capacity/missing) — та же строка статуса с суффиксом
  ` · Marker_ApplySkipped {n}`, полный список — в tooltip статуса, первое/сводное сообщение
  дублируется в статус хоста через `onNotice(message, false)` (**не ошибка**).

#### 8.1.2 Клипборд (in-process, не персистится, не undo)

- Pure-модель **`src/ui/PluginTransferUiModel.h`**: `ClipboardKind { none, settings, chain }`,
  `ClipboardEntry { kind, recipeJson, label, selector, scope }`; функции `rememberSettings` /
  `rememberChain` / `extractSettingsSnapshot` / `extractChainSnapshot` / `hasClipboard` /
  `clearClipboard` / `clipboard()` (in-process синглтон в pure-заголовке).
- **Клипборд держит snapshot `recipeJson`**, снятый в момент copy (`captureMixStateAsRecipeJson`
  `fullChains=true`): последующий paste **не перечитывает** изменившийся источник; `selector`
  (settings) / `scope` (chain) + `label` — для матчинга и статусов.
- **Владение/жизненный цикл:** клипборд принадлежит приложению (`MainComponent`):

  `rrs::transferui::clearClipboard()` вызывается в `~MainComponent()`, `onSessionOpened()`
  (New/Open/создание концертной сессии) и `closeSession()`. Не пишется в проект/`PropertiesFile`,
  не создаёт undo-шаг, не помечает проект dirty; переживает закрытие/повторное открытие окна FX,
  смену трека/клипа/источника.
- **Что переносится:** settings — параметры + state + эффективный `enabled`; `optional` —
  **никогда** (цель сохраняет свой флаг). chain — весь список плагинов scope (built-in +
  external) точной цепи; для сцен `applyChainToScenes` помечает `pluginsExact: true`.
- **Совместимость:** settings built-in → только built-in того же `typeId`; external — только
  external с тем же `vendor`+`name`; chain — к любому scope, лимиты цели (Clip 5, Master 16,
  защищённые системные вставки) соблюдает движок; несовпадение/переполнение → отчёт/ошибка, без
  «тихих» пропусков.

#### 8.1.3 Статусы, предупреждения, ошибки

| Событие | Ключ / формат | Поведение |
|---|---|---|
| Копирование настроек/цепи | `Fx_CopiedSettings` / `Fx_CopiedChain` (`{name}`) | `textSecondary`, без `onNotice`; `{name}` — label выбранного плагина / подпись scope-источника (`TRK n <name>` / `Clip "<имя>"` / `Master`) |
| Вставка настроек/цепи | `Fx_PastedSettings` / `Fx_PastedChain` (`{name}`) | `textSecondary`; `{name}` — label цели (plugin) / имя scope-источника цепи; при предупреждениях — ` · Marker_ApplySkipped {n}` + `onNotice(msg,false)` + tooltip |
| Ошибка копирования | `Fx_CopyFailed` `Could not copy: {error}` | `brand::errorText` + `onNotice(error, true)` |
| Ошибка вставки/лимит/несовпадение/пустой клипборд | `Fx_PasteFailed` `Could not paste: {error}` / `Fx_NoClipboard` | `brand::errorText` + `onNotice(true)`; `{error}` — текст отчёта/движка (EN до P0.5b) |
| Предупреждения при copy/paste | суффикс `transferui::warningStatus`: `base · ` + `Marker_ApplySkipped` `skipped/incompatible: {n}` | tooltip статуса — полный список (`warnings.joinToString("\n")`); при paste первое сообщение — `onNotice(msg,false)`; при copy `onNotice` не вызывается |
| Нет подходящего трека для `To track...` | `Transfer_NoTargetTrack` `No target track.` | `Fx_PasteFailed` + `onNotice(true)` (пикер не открывается) |
| Нет в клипборде | `Fx_NoClipboard` `Nothing copied yet.` | показывается как tooltip disabled-Paste; по клику недоступно (disabled) |

- Ошибки также дублируются в статус-строку хоста (`onNotice`, как в §3.9); успешные операции
  `onNotice` не вызывают (только предупреждения — как non-error).
- RU-строки — существующие переводы `UiTranslationsRu.cpp`; проверка бюджетов — существующим
  unit-тестом (`ui text: RU strings stay within fixed-slot budgets`), `ui_ascii --i18n`.

#### 8.1.4 Кросс-трек: кнопка `To track...` и пикер трека

- Кнопка **`To track...`** (`Fx_TrackTransferMenu`) открывает `juce::PopupMenu`:
  1. `Fx_ApplySettingsTrack` — «Apply settings to track» / «Применить настройки к треку»
     (enabled, когда выбран не-missing плагин в FX);
  2. `Fx_ApplyChainTrack` — «Apply chain to track» / «Применить цепь к треку» (enabled, когда
     цепь текущего scope непуста и клип разрешён);
  3. separator;
  4. `Fx_PasteToTrack` — «Paste settings to track» / «Вставить настройки в трек» (enabled, когда в
     клипборде settings);
  5. `Fx_PasteChainToTrack` — «Paste chain to track» / «Вставить цепь в трек» (enabled, когда в
     клипборде chain).
- Пункт меню открывает **модальный `juce::DialogWindow`** (`TrackPickDialog`,
  `PluginTransferDialogs.h`; top-level окно с нативной рамкой, как `ConcertRecordDialog` —
  **не** child+scrim; отклонение от исходного §8.5 зафиксировано в hand-off):
  - Заголовок окна/диалога = текст выбранного пункта (`Fx_ApplySettingsTrack` /
    `Fx_ApplyChainTrack` / `Fx_PasteToTrack` / `Fx_PasteChainToTrack`);
  - Список — **радио-кнопки** (`juce::ToggleButton`, одна группа) по всем **аудио**трекам
    (MIDI-треки пропускаются): `TRK <n> <name>` (`n` = индекс+1; пустое имя → `Common_Track`);
  - Текущий трек-источник (когда источник FX — `Track`) **disabled**; для Clip/Master-источника
    текущий трек просто предвыбран, если есть;
  - Кнопки `Common_Ok` / `Common_Cancel` (`BrandButton::Primary` / `Secondary`); `Enter` = OK
    (при выбранном), `Esc` = закрыть без изменений; `OK` disabled без выбора;
  - Нет аудиотреков → `Transfer_NoTargetTrack` в статус FX, пикер не открывается.
- Применение после OK: `Paste … to track` — `Session::applyPluginSettingsRecipeToTrack` /
  `applyChainRecipeToTrack` со snapshot из клипборда; `Apply … to track` —
  `Session::applyPluginSettingsToTrack(0, …)` / `applyChainToTrack(0, …)` (**текущий микс**,
  клипборд не нужен). Одна undo-транзакция + один save (`persist=true`).
- Результат: успех → статус FX `Fx_PastedSettings` / `Fx_PastedChain` с `{name}` = label
  источника (plugin label / scope-источник); предупреждения — ` · Marker_ApplySkipped {n}` +
  `onNotice(false)` + tooltip. Ошибка → **диалог уже закрыт** (принят по OK), ошибка в статус FX
  (`Fx_PasteFailed` / `Fx_NoClipboard`) + `onNotice(true)`; частичных мутаций нет (движок
  валидирует/rollback).
- `Esc` закрывает активный диалог/меню, не окно FX/Markup.

### 8.2 Меню региона (Markup): Apply to same group / selected regions

#### 8.2.1 Пункты меню региона

В меню региона (`MarkerListPanel::showExportMenu`, после `Paste scene to same group`) — separator
и два новых пункта (только для регионов, `isRegion`):

| Пункт | EN / RU (ключ) | Enabled | Условие/цели |
|---|---|---|---|
| Apply plugin settings to same group... | `Marker_ApplySettingsToGroup` → «Apply plugin settings to same group...» / «Применить настройки плагина к группе...» | `isRegion && scenesOk` (открытая сессия, не busy/рендер) | Клик: если `regionGroupKey(label)` пуст → статус `Marker_NoGroupKey` (`brand::errorText`, `onNotice`), диалог не открывается. Иначе диалог §8.2.2, цели = регионы той же группы со сценой, **исключая исходный** (`transferui::sameGroupTargets`) |
| Apply chain to selected regions... | `Marker_ApplyChainToRegions` → «Apply chain to selected regions...» / «Применить цепь к выбранным регионам...» | `isRegion && scenesOk` | Диалог §8.2.2, цели = все другие регионы со сценой (`transferui::otherSceneRegions`), исключая исходный; пользователь отмечает чекбоксами |

- Правило «same group» — `rrs::mixscene::regionGroupKey`: обрезанный префикс до **первого**
  разделителя `" - "` или `" — "` (em dash); label без разделителя → пустой ключ.
- При `busy`/рендере региона пункты disabled (как scene-пункты меню).

#### 8.2.2 Диалог `Apply to regions`

- **Источник обеих команд — текущий микс** (`captureMixStateAsRecipeJson(fullChains=true)`, затем
  `collectSettingsChoices(recipe, -1, "")` / `collectChainChoices(recipe, -1, "")`); сцена
  исходного региона как шаблон **не используется**.
- Модальный **top-level `juce::DialogWindow`** (`RegionApplyDialog`, `PluginTransferDialogs.h`,
  нативная рамка; не child+scrim). Заголовок — `Marker_ApplyDialogTitle`, подсказка —
  `Marker_ApplyDialogHint`, ширина 440, высота `max(190, 166 + rows*24)`:

```
┌─ Apply to regions ───────────────────────────────────────────┐  ← Marker_ApplyDialogTitle
│ Choose the target regions                                    │  ← Marker_ApplyDialogHint (11, textTertiary)
│ [ Track 2 - Compressor                                 ▾ ]   │  ← ComboBox источника
│ [x] Song A - Intro                                           │  ← ToggleButton, row 24
│ [x] Song A - Verse                                           │
│ [ ] Song A - Solo                                            │
│                              [ All ] [ None ]  [ Apply ] [ Cancel ] │
└──────────────────────────────────────────────────────────────┘
```

| Элемент | Стиль / размер | Содержание / поведение |
|---|---|---|
| Заголовок | painted, `uiMedium(13)`, `textPrimary` | `Marker_ApplyDialogTitle` «Apply to regions» / «Применить к регионам» |
| Подсказка | `uiRegular(11)`, `textTertiary` | `Marker_ApplyDialogHint` «Choose the target regions» / «Выберите целевые регионы» |
| Источник | `juce::ComboBox`, h 24 | Список выбора **текущего микса**: settings — `transferui::pluginChoiceLabel` (`<scope> - <plugin>`, scope: `Track n` / `Bus <name>` / `Master` / `Clip <clipId>`; built-in — displayName, external — `vendor / name`); chain — `chainChoiceLabel` (`<scope> (<n> plugins)`), **только непустые scope**; default — первый; пустой список → ComboBox disabled, Apply disabled |
| Список целей | `juce::ToggleButton` row 24 | Только регионы со сценой; исходный исключён; регионы без сцены не показываются; строки = имена регионов (label) |
| Предвыбор | — | `Apply … to same group`: отмечены все цели (`initialTargetSelection(targets, 0, false)`); `Apply chain to selected regions`: если в Markup есть выделение (`selectedId`) — отмечена только совпадающая цель, иначе все (`initialTargetSelection(targets, selectedId, true)`) |
| `All` / `None` | `BrandButton::Secondary`, 64 px | отметить все / снять все |
| Пусто | — | целей нет (`toggles.isEmpty()`): вместо списка painted `Marker_ApplyDialogEmpty` «No target regions with a scene.» / «Нет целевых регионов со сценой.» (`textSecondary`, по центру), `Apply` disabled |
| `Apply` | `BrandButton::Primary`, 92×28, `MixFile_Apply` | enabled при выбранном источнике и ≥1 отмеченной цели; `Enter` = Apply |
| `Cancel` | `BrandButton::Secondary`, 84×28, `Common_Cancel` | `Esc` = закрыть без изменений |

- Capture-предупреждения (snapshot текущего микса) показываются сразу в статусе Markup (первое
  текстом, полный список — tooltip) и затем добавляются к `warnings` результата.
- Применение после Apply: `Session::applyPluginSettingsToScenes(sourceMarkerId,
  targets, selector)` / `applyChainToScenes(...)` (источник `-1`/текущий микс; сцены меняются
  одним батчем `setMixScenes` — **одна undo-транзакция** + один save; ошибка — без мутаций).
  Диалог закрывается по Apply; ошибка/предупреждения выводятся в **статус Markup**.
- После успешного батча при активном scene-режиме вызывается `onSceneActionDone` →
  `sceneController.noteExternalStateChange()`, чтобы автосейв активного региона не перетёр
  применённое и не создал лишний undo.

#### 8.2.3 Статусы/отчёт (Markup)

`transferui::sceneApplyStatus`:

| Событие | Ключ | EN / RU | Цвет |
|---|---|---|---|
| Применено настроек | `Marker_ApplySettingsDone` | «Applied plugin settings to {n} scene(s)» / «Настройки применены к сценам: {n}» | `textSecondary` |
| Применена цепь | `Marker_ApplyChainDone` | «Applied chain to {n} scene(s)» / «Цепь применена к сценам: {n}» | `textSecondary` |
| Пропущено/несовместимо | `Marker_ApplySkipped` (суффикс через ` · `) | «skipped/incompatible: {n}» / «пропущено/несовместимо: {n}» | `textSecondary` |
| Предупреждения | первое предупреждение — ещё один суффикс ` · ` к строке; полный список — tooltip | текст движка EN (P0.5b) | `textSecondary` (`reportWithWarnings`, `onNotice(msg,false)`) |
| Ошибка | `Marker_ApplyFailed` | «Apply failed: {error}» / «Ошибка применения: {error}» | `brand::errorText` + `onNotice(true)` |
| Нет группы | `Marker_NoGroupKey` | сущ. строка | `brand::errorText` |
| Нет целей | `Marker_ApplyDialogEmpty` | в диалоге | `textSecondary` |

- Caller-ошибки snapshot (capture/parse) показываются как `Marker_ApplyFailed` с текстом ошибки.
- Тексты предупреждений — EN движка до P0.5b; без спама: показ на действие/переход.

### 8.3 P3-4: бейджи сцены в цепи FX

**Опорная сцена.** Бейджи показываются только при включённом `Scenes follow regions` и
активном регионе (`RegionSceneController::getActiveRegionId()`) с сохранённой сценой; иначе
бейджей нет (строка цепи/header как в C3/P1). Активные/другие сцены читаются один раз
(`Session::getMixSceneRecipes()`), base-снимок — `baseRecipeProvider` (`getBaseRecipeJson`).

**Флаги присутствия (контракт `SceneBadgeModel` — `scenebadge::presenceFor`/`badgeFor`):**
- `inCurrentScene` = плагин живой цепи (built-in `typeId` / external `vendor`+`name`) есть в
  рецепте активной сцены в том же scope (`Track n`, `Clip(track, clipId)`, `Master`, `Bus`);
- `inAnotherScene` = есть в сцене любого другого региона в том же scope;
- `addedWhileSceneActive` = в активной сцене **и** (приоритет) `sceneDirtyProvider()` →
  `RegionSceneController::hasUnsavedSceneEdits()` (dirty контроллера); если провайдер не задан —
  fallback-сравнение с base-миксом (`inActive && !inBase`); без base-снимка — `inActive`
  (консервативно, никогда не скрывает);
- `Kind = scenebadge::decide(presence)`; label — `scenebadge::label(kind)`; **tooltip =
  короткий label** (`scenebadge::tooltip(kind)` — отдельных Tip-ключей нет).

| Kind | EN / RU | Где | Фон / текст | Тултип | Смысл |
|---|---|---|---|---|---|
| `addedByThisScene` | `this scene` / `эта сцена` (`Fx_SceneBadgeAdded`) | строка цепи + header правой зоны | фон `brand::accentMuted`, текст `brand::accent` (в выбранной строке — `textPrimary`) | тот же label | плагин добавлен/изменён в этой сцене (есть несохранённые правки сцены); точное переключение сцены его снимет |
| `onlyInAnotherScene` | `other scene` / `другая сцена` (`Fx_SceneBadgeOther`) | то же | фон `brand::bgElevated`, текст `brand::textSecondary` | тот же label | плагин есть в сцене другого региона |
| `missingInScene` | `missing in scene` / `нет в сцене` (`Fx_SceneBadgeMissing`) | то же | фон `brand::warning` @22 %, текст `brand::warning` | тот же label | плагин не числится в активной сцене (будет снят при точном применении сцены) |
| `none` | — | — | бейдж не рисуется | — | — |

**Геометрия/отрисовка.**
- Бейдж: `brand::uiMedium(10)`, высота 14, радиус 3, ширина = текст + 12 (в header — +14), gap 6;
  в строке цепи 24 px — **справа налево**: `[тип] [BYP если выкл] [scene]` (сцена левее `BYP` и
  бейджа типа, gap 6), label обрезается (`drawFittedText`); в header правой зоны 32 px — после
  имени плагина и бейджа типа: `name [тип][scene]` (сцена справа от типа), имя сжимается по
  ширине. Цвета строки (missing — `warning`, bypass — `textTertiary`, selected — `accentMuted`)
  не меняются; `Missing`/`BYP`/`Built-in`/`VST` без изменений. Новых токенов/иконок/ассетов нет.
- Тултип строки цепи и бейджа в header — короткий label сцены; бейдж не перехватывает мышь.
- Pure-логика — `src/ui/SceneBadgeModel.h` (`decide`, `label`, `tooltip`, `recipeHasBuiltin/
  recipeHasExternal/recipeHasIdentity`, `presenceFor`, `badgeFor`), unit-тесты в
  `tests/test_studio.cpp`; GUI-компоненты в тест-бинарь не входят.

### 8.4 P3-4: предупреждения apply и индикатор режима

**Предупреждения apply/capture в статусе.**
- Источники: `MixRecipeApply` (`applyMixSceneToSession`, `RegionSceneController` apply/capture),
  `applyPluginSettingsToScenes`/`applyChainToScenes`/`apply*RecipeTo*`/`apply*ToTrack` —
  возвращают `warnings` (`StringArray`): пропуск capacity (лимит 5 clip / 16 master), missing
  clip/plugin, невалидная/пропущенная сцена, ошибки capture.
- Markup: первое предупреждение выводится текстом в строке статуса Markup (`textSecondary`,
  **не** ошибка) и дублируется в `onNotice(msg, false)` (статус хоста); полный список — tooltip
  строки статуса (`warnings.joinToString("\n")`). Для apply-to-scenes дополнительно счётчик
  `Marker_ApplySkipped {n}` в основной строке (§8.2.3). Ошибки (не предупреждения) — как раньше
  (`brand::errorText` + `onNotice(true)`).
- FX: предупреждения copy/paste/apply-to-track выводятся в статус FX по §8.1.3/§8.1.4 и
  дублируются в `onNotice(msg, false)` (для paste/apply; для copy — нет).
- Тексты предупреждений — EN движка до P0.5b; новых Tip-ключей не вводим. Без спама: показ на
  действие/переход, не на каждый `tick()`.

**Индикатор восстановленного `Scenes follow regions`.**
- Markup: существующий тумблер (`scenesToggle`) отражает **фактическое** состояние контроллера
  (`isSceneModeEnabled()`), не сохранённое `ui.scenesFollowRegions`; акцентная полоса слева на
  строке активного региона (`activeRegionId`); бейдж `scene` (`Marker_SceneBadge`, `accent`
  @22 % / `accent`, `uiSemiBold(10)`) на регионах со сценой; **отдельный restored-бейдж** —
  painted-чип `scenes restored` (`Marker_ScenesRestoredBadge`, `accentMuted` / `accent`,
  `uiMedium(10)`, высота 16, радиус 3, ширина `jlimit(80, max(80, title/2), text+14)`) в
  заголовке панели справа, только при `modeActive && sceneRestoredProvider()`. После перезапуска
  при `ui.scenesFollowRegions=1`: успешное восстановление — тумблер ON + полоса + сцена
  применена + restored-бейдж; неудача — контроллер сбрасывает режим OFF + `onNotice(error,
  true)`, restored-бейджа нет.
- FX: при `sceneMode` ON в заголовке окна (справа в `titleArea`) — painted-чип **`scene`**
  (`Marker_SceneBadge`, `bgElevated`/`textSecondary`, `uiMedium(10)`, h 16, padding ~8; tooltip
  `Marker_SwitchScenesTooltip`, не кликабелен); при `sceneRestoredProvider()` рядом **отдельный**
  restored-бейдж (`Marker_ScenesRestoredBadge`, `accentMuted`/`accent`, h 16, gap 6);
  при OFF чипов нет.
- Отдельного баннера/новых Tip-ключей нет.

### 8.5 Контракт реализации (факт кода `0f4b37d`)

- **Ключи/строки:** 8 новых EN/RU ключей (кумулятивно к `77d15e5`): `Fx_TrackTransferMenu`,
  `Transfer_ScopeTrack`, `Transfer_ScopeBus`, `Transfer_ScopeMaster`, `Transfer_ScopeClip`,
  `Transfer_ChainCount`, `Transfer_NoTargetTrack`, `Marker_ScenesRestoredBadge`.
  **Удалены/не используются:** `Transfer_OriginScene`, `Transfer_OriginCurrentMix`,
  `Transfer_PickTrackHint`, `Fx_SceneBadgeAddedTip`, `Fx_SceneBadgeOtherTip`,
  `Fx_SceneBadgeMissingTip` (убраны из каталога); `Marker_ApplySettingsPickTrack` /
  `Marker_ApplyChainPickTrack` остаются в каталоге, но в коде не используются (заголовки
  пикера — `Fx_ApplySettingsTrack` / `Fx_ApplyChainTrack` / `Fx_PasteToTrack` /
  `Fx_PasteChainToTrack`). RU-бюджеты (кнопки 168, статус 22, чипы 68) —
  существующий unit + `tools/check_ui_ascii.py src --i18n`.
- **Pure-файлы:** `src/ui/PluginTransferUiModel.h` (клипборд, source/target choices, отчётные
  строки, `initialTargetSelection`), `src/ui/PluginTransferDialogs.h` (`TrackPickDialog`,
  `RegionApplyDialog` — top-level `DialogWindow`), `src/ui/SceneBadgeModel.h`.
- **Движок:** `Session::applyPluginSettingsRecipeToScope` / `applyChainRecipeToScope` /
  `applyPluginSettingsRecipeToTrack` / `applyChainRecipeToTrack` / `applyPluginSettingsToTrack`
  / `applyChainToTrack` / `applyPluginSettingsToScenes` / `applyChainToScenes` /
  `getMixSceneRecipes`; одна undo-транзакция + один save (`persist=true`), ошибка — без
  частичных мутаций; `optional` цели сохраняется; Clip 5, Master 16, системные вставки
  защищены. Клипборд хранит snapshot recipe-JSON и снимается через
  `captureMixStateAsRecipeJson` с `fullChains=true` (copy из полного снапшота).
- **Отклонения от исходного проекта (зафиксированы):** нижняя зона 124 px (не 128); кнопка
  `To track…` + меню вместо шеврона `▾` у Paste; модальные диалоги — top-level
  `juce::DialogWindow` (не child+scrim); пустая цепь как «очистка» не реализована (M-A).

### 8.6 Открытые UX-вопросы (оставшиеся)

1. **M-A (Major, follow-up): пустая цепь как очистка.** `extractChain` на пустой цепи возвращает
   ошибку, `collectChainChoices` не показывает пустые scope — вставить пустую цепь (снять все
   плагины цели одним paste/apply) нельзя. Требуется решение: поддержать пустую цепь в
   `extractChain`/`collectChainChoices`/`applyChain*` (и в диалоге chain-choices) либо явно
   оставить вне scope и документировать обходной путь (`mix.json`/сцена с пустой цепью).
2. **Dirty-визуал бейджа:** `addedWhileSceneActive` опирается на грубое `hasUnsavedSceneEdits()`
   контроллера (любая несохранённая правка сцены помечает все плагины сцены `this scene`);
   тонкая семантика «изменён именно этот плагин» — при появлении dirty-провайдера по плагину;
   e2e-тест `hasUnsavedSceneEdits` → бейдж не покрыт.
3. **Внешний плагин / P5:** стерео-спред/ширина (Haas/doubler/widener) остаётся в backlog **P5**
   (FR-MM-17 / D34, `PLAN_STUDIO_LEVEL.md` §5.5) — отдельных UX-вопросов для P3-3/P3-4 нет.

**Закрыты решениями `0f4b37d`:** источник apply-диалога = текущий микс (не сцена исходного
региона); кросс-трек вход = отдельная кнопка `To track...` + меню (не шеврон у Paste); tooltip
бейджей = короткий label (без новых Tip-ключей); формат предупреждений — суффикс
`Marker_ApplySkipped {n}` + первое/список в tooltip; приоритет `SceneBadgeModel` — при
`!inCurrentScene` всегда `other scene`/`missing in scene`, `this scene` — только при
`inCurrentScene && addedWhileSceneActive`.
