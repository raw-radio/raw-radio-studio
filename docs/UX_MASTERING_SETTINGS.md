# P4-4 — настройки мастеринга сессии (per-session mastering targets). UX-спека

> **Статус (2026-12-24): спека (design), реализация не начата.** База — `main` `dbb5663`.
> **Скоуп:** `raw-radio-studio` (десктоп, JUCE 9.0.3 + Tracktion 3.5.0, C++20), новый компактный
> диалог `MasteringSettingsDialog` + чистая модель `MasteringSettingsModel.h` + session-хранилище
> `rrsMasteringTargets` + каталог строк EN/RU. **Контракт** — [`STUDIO_SPEC.md`](STUDIO_SPEC.md)
> §3.13 (**FR-MST-2/5/6**, **FR-MM-10**, **FR-MM-15**, **NG9**, **D34**), план —
> [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md) §5 (**P4-4**), статус —
> [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.6 (**R6-2**, **R6-7**, **R6-9**). Образец структуры/бюджетов —
> [`UX_AB_REFERENCE.md`](UX_AB_REFERENCE.md), [`UX_AUTOMATION.md`](UX_AUTOMATION.md) §5.1–5.3,
> [`UX_FX_WINDOW.md`](UX_FX_WINDOW.md). Ручной чек-лист — блок в §9 (для будущего
> [`MANUAL_TEST_P4.md`](MANUAL_TEST_P4.md) §9 `[4-4]`).
> **Язык UI-строк (P0.5):** EN — дословно ASCII-строки таблиц ниже; RU — в
> `src/ui/UiTranslationsRu.cpp` (единственный allowlist кириллицы), доступ через `tr(TextKey)`.
> Ошибки движка `src/studio` (Session/валидация) в RU-интерфейсе остаются **EN** (P0.5b) — это
> осознанное ограничение v1. В вайрфреймах — EN-строки; пояснения — по-русски.

---

## 0. Принципы и что НЕ входит

1. **Цели мастеринга — per-session, а не глобальная настройка приложения.** Четыре значения
   (`normaliseByLUFS`, `normaliseToLevelDb`, `limitTruePeak`, `truePeakCeilingDb`) + фиксированный
   `dither=false` хранятся в `.tracktionedit` — корневое свойство `rrsMasteringTargets` (JSON,
   §3.7), переживают `save`/`open`. Не `mix`-данные: в recipe, сцены региона, `notes.json`,
   `studio/`-sidecar, настройки приложения (`PropertiesFile`) и `masterChain` **не пишутся**
   (как A/B-состояние P4-3). `Common_Settings` (язык/автосейв) — про приложение, не про сессию.
2. **Дефолт = `defaultMastering()`** (FR-MST-2): `normaliseByLUFS=true`, `normaliseToLevelDb=−13.5`,
   `limitTruePeak=true`, `truePeakCeilingDb=−1.0`, `dither=false`. Сессия без свойства (или с
   битым/частичным JSON) читает дефолт — «молча отличаться от дефолта» не может.
3. **Приоритет: CLI override > настройки сессии > дефолт.** GUI-экспорт (микс сессии, микс
   региона) использует настройки сессии; CLI-флаги `--normalise-lufs` / `--true-peak` /
   `--plain-render` перекрывают их на один рендер и **не** пишутся в сессию. Отчёт
   `*.report.json` всегда фиксирует **фактические** `targets` (FR-MST-6) — их пишет
   `WavExport` из полученной структуры, а не из сессии повторно.
4. **Свой DSP не пишется (NG9 / FR-MM-2).** UI **не обещает** «−13.5 LUFS всегда»:
   `limitTruePeak` в движке — **gain hold-back** (придерживание усиления, чтобы true-peak не
   превысил потолок, даже если результат тише цели), **не brickwall-лимитер**. Путь к −13.5 LUFS:
   внешний лимитер (VST3/AU/LV2) в мастер-цепи через существующий хост (P3-1) или `cm`/ffmpeg на
   этапе доставки вне студии. Это прямо написано в диалоге (§2, `Mst_HoldBackCaveat`) и в тултипе.
   При недостижимом таргете фактическое значение — `measured.integratedLufs` отчёта; статус после
   экспорта показывает `measured`, если ниже цели (`Main_ExportedWav*` — вне P4-4, §8).
5. **Dither — вне UI (R6-9, решение принято).** 24-bit, `ditheringEnabled=false` всегда:
   `targets.dither=false` в каждом отчёте, тумблера нет; в диалоге — **статичная строка**
   `Dither: off (24-bit)` (видно, что политика осознанная, и её нельзя «случайно включить»).
6. **Один жест = один вызов Session API.** `OK` → `session.setMasteringTargets(...)` (одна
   undo-транзакция + один `save()`); `Reset to defaults` — только поля диалога (не мутация);
   `Cancel`/`Esc` — ничего. Диалог своей копии настроек, кроме редактируемых полей, не держит:
   открывается со значениями `session.getMasteringTargets()`.
7. **Диалог недоступен, пока Edit занят.** Кнопка/пункт меню disabled, когда `anyExportBusy()`
   (экспорт/стемы/рендер региона/замер A/B) или нет открытой сессии; `Session::setMasteringTargets`
   дополнительно закрыт `rejectAbMeasurementMutation("change mastering targets")` (defense-in-depth)
   и не мутирует при отказе. Диалог модальный — во время его открытия ни рендер, ни замер начать
   нельзя (кнопки экспорта/транспорта за модальным окном не кликаются).
8. **Не ломать P4-1/P4-2.** Прогресс/Cancel-диалог (`AlertWindow` в `beginWavExport`,
   `MarkerListPanel::exportRegion`), стадии `rendering/measuring`, `cancelAndWait`,
   `RegionExportOutcomeUi` и формат отчёта (`ok`/`measured`/`measureError`/`targets`/`masterChain`/
   `selection`/`ab`) не меняются; меняется только **откуда берётся структура `mastering`** и
   добавляется один диалог + одна кнопка/пункт меню.

**Что НЕ входит в P4-4 (v1):**

- собственный brickwall-лимитер/компрессор/нормализатор (NG9 / D34); авто-добавление лимитера в
  мастер-цепь; изменение `masterChain`/рецепта из диалога;
- тумблер dither или выбор noise-shaping (R6-9: всегда `false`);
- глобальные (app-level) дефолты мастеринга, пресеты/шаблоны («Spotify −14», «club» и т.п.),
  экспорт/импорт настроек;
- per-region / per-track / per-stem цели: только **сессия**; регион и стемы наследуют (стемы и
  raw-multitrack — pre-master, их цели не касаются, §7);
- интерактивный предпросмотр «сколько получится LUFS/TP до рендера», live-пересчёт метра под
  цель, «догнать цель» авто-гейном;
- запись mastering targets в recipe/scene/notes/отчёт как нового поля (отчёт уже пишет `targets`);
- UI-флаги CLI (`--plain-render` и т.п.) — CLI-контракт не меняется, кроме базы §7.4;
- MP3/ID3 и прочая доставка (FR-MST-7 — вне студии), Windows-сборка/проверка.

---

## 1. Раскладка и точки входа

### 1.1 Откуда открывается

| Точка | Что | Enabled когда | Действие |
|---|---|---|---|
| Тулбар `MainComponent` | новая icon-only кнопка **`masteringButton`** (`BrandButton`, иконка `sliders-horizontal`, `Style::Secondary`), в группе 1 **сразу после `stemsButton`**: `[Export][Export region][Clear region][Stems][Mastering]`; `setTooltip(Main_MasteringTip)`, доступное имя — `Main_BtnMastering` | `hasEdit && ! busy` (то же условие, что у `exportButton` в `refreshTransportUi`; `busy = anyExportBusy()`) | `openMasteringSettings()` → диалог |
| `MarkerListPanel::showExportMenu` | пункт **`Mastering settings...`** (`Marker_MenuMastering`) после экспортных пунктов (1–3) + separator, до блока сцен: `Export mix / Export multitrack / Export stems` · `Mastering settings...` · `Store scene...` | `session.getEdit() != nullptr && ! renderingRegion && isEnabled() && onOpenMasteringSettings != nullptr` | новый колбэк `std::function<void()> onOpenMasteringSettings` (владелец — `MainComponent`, тот же `openMasteringSettings()`) |
| `mixFileButton` menu / `Common_Settings` / контекстные меню | **нет** — это не mix-данные и не app-настройки | — | — |

- `MainComponent::resized()`/`layoutActionRow`: добавить `{ &masteringButton, 1 }` в `entries[]`
  (группа 1, после `stemsButton`) и `&masteringButton` в список `refreshTransportUi`
  (`button->setEnabled (hasEdit && ! busy)`). **Проверить**, что на минимальном окне 1100×820
  `layoutActionRow` не добавляет лишний ряд (кнопка icon-only ≈ 32 px; если ряд переполняется —
  сказать владельцу, не уменьшать существующие).
- `MainComponent::refreshTransportUi` дополнительно: `markerListPanel` уже получает
  `canStartRender`/`onRenderBusy`; `onOpenMasteringSettings` — простая лямбда на
  `[this] { openMasteringSettings(); }` (панель переживает смену сессии — колбэк не владеет
  состоянием).
- `openMasteringSettings()` в `MainComponent`:

```cpp
void MainComponent::openMasteringSettings()
{
    if (anyExportBusy() || session.getEdit() == nullptr)
        return;

    juce::Component::SafePointer<MainComponent> safe (this);
    MasteringSettingsDialog::launch (
        this, session.getMasteringTargets(),
        [safe] (const WavExportMastering& targets, juce::String& error) -> bool
        {
            auto* self = safe.getComponent();

            if (self == nullptr || self->session.getEdit() == nullptr)
                return false;

            if (! self->session.setMasteringTargets (targets, error))
                return false;

            self->showStatus (masteringui::savedStatusText (targets));   // §3.5
            return true;
        });
}
```

### 1.2 Диалог `MasteringSettingsDialog`

**Отдельный модальный диалог** (не панель, не оверлей, не встраивание в тулбар), запускается
через `juce::DialogWindow::LaunchOptions` — как `TrackSelectDialog`/`ConcertRecordDialog`:
`dialogTitle = tr(Mst_DialogTitle)`, `dialogBackgroundColour = brand::bgPanel`,
`componentToCentreAround = this`, `useNativeTitleBar = true`, `resizable = false`,
`escapeKeyTriggersCloseButton = true`, `launchAsync()`. Содержимое — `MasteringSettingsDialog`
(`juce::Component`, фиксированный размер **440×330 px**).

```
┌ Mastering settings ──────────────────────────────────────────────┐
│  Targets for WAV mix renders of this session (24-bit).           │ 16  uiRegular(12) textSecondary
│                                                                  │
│  [x] Normalise by LUFS           Target (LUFS)  [  -13.5  ]      │ 22  toggle 190 | label 96 R | editor 72
│                                        -70.0 .. 0.0              │ 12  uiRegular(10) textTertiary
│  [x] Limit true peak            Ceiling (dBTP)  [   -1.0  ]      │ 22
│                                       -30.0 .. 0.0               │ 12
│  ──────────────────────────────────────────────────────────────  │ 1   brand::border
│  Dither: off (24-bit)                                            │ 16  uiRegular(12) textSecondary
│                                                                  │
│  Gain hold-back only, not a brickwall limiter: add a limiter     │ 11  uiRegular(11) textTertiary (≤ 2 строки)
│  plugin to the master chain for -13.5 LUFS delivery.             │
│  Saved in this session; CLI flags override it for command-line   │ 11
│  renders.                                                        │
│                                                                  │
│  (сообщение: ошибка / plain-render hint)                         │ 11  errorText | accent
│                                                                  │
│  [Reset to defaults]                          [ Cancel ] [ OK ]   │ 30  BrandButton (OK — Primary)
└──────────────────────────────────────────────────────────────────┘
```

### 1.3 Геометрия и токены

| Элемент | Значение |
|---|---|
| Диалог | **440×330 px** фиксированно, контент `reduced(14)` = **412 px** ширины |
| Фон | `brand::bgPanel` (как `TrackSelectDialog`); заголовок — в нативной title bar (`Mst_DialogTitle`), внутри дублирующей шапки нет |
| Intro | `y+14..30` (16), `uiRegular(12)`, `textSecondary`, одна строка, ellipsis при нехватке |
| Строки-контролы | высота **22 px**, две строки: row1 `y=38`, row2 `y=80`; под каждой — range-hint `12 px` (`y=62`/`y=104`) |
| Toggle | `juce::ToggleButton` слева, ширина слота **190 px** (`uiRegular(12)`, `textPrimary`); хит-зона — весь слот (клик по подписи тоже переключает) |
| Поле-подпись | `juce::Label` справа-прижата, слот **96 px** (`uiRegular(12)`, `textSecondary`), `x = 254..350` |
| Редактор числа | `juce::TextEditor`, **72×22 px**, `x = 354..426` (`uiRegular(12)` или `monoRegular(12)` для цифр, `textPrimary`, выравнивание по центру/справа), `setInputRestrictions` **не** ограничивает набор символов (валидация — на `OK`/`Enter`, §3.3), `selectAll on focus` |
| Range-hint | под редактором, `x = 354..426` справа, `uiRegular(10)`/`monoRegular(10)`, `textTertiary`; `Mst_TargetRange` / `Mst_CeilingRange` |
| Separator | 1 px `brand::border` на всю ширину 412 px, `y=122` |
| Dither-строка | `y=129..145` (16), `uiRegular(12)`, `textSecondary`, **не контрол** (без toggle/хит-зоны; hover-зона tooltip — вся строка) |
| Caveat-блок | `y=151..209`: `Mst_HoldBackCaveat` (до 2 строк `uiRegular(11)`, `textTertiary`) + `Mst_CliScopeNote` (до 2 строк, `textTertiary`) |
| Строка сообщения | `y=217..245` (резерв 2 строки `uiRegular(11)`): ошибка `errorText`, или `Mst_PlainRenderHint` (`textSecondary`); одновременно видно только одно; пусто → пусто |
| Кнопки | внизу, ряд **30 px**, `y=286..316` (отступ 8 от низа контента): слева `Reset to defaults` (`BrandButton`, `Style::Secondary`, `getPreferredWidth()`), справа `Cancel` (80 px) —8— `OK` (80 px, `Style::Primary`); как `TrackSelectDialog` |
| Токены цвета | обычный текст `textPrimary`; подписи/подсказки `textSecondary`/`textTertiary`; disabled-контрол `textDisabled` (подпись) + `bgTertiary`/`border` (редактор), фон редактора `bgTertiary`, рамка `border` → focus `accent`; ошибка `errorText`; hover кнопок/чекбоксов — штатный `BrandLookAndFeel`/`borderHover`, pressed `bgElevated` |
| Шрифты/иконки | только `brand::uiRegular/uiMedium/monoRegular` (§1.2–1.3), иконка тулбара — `sliders-horizontal` из Phosphor (как остальные `BrandButton`) |

На 440 px EN/RU-строки укладываются без переноса в подписях/редакторе/кнопках; caveat и scope note
допускают перенос до 2 строк каждая (бюджеты §5.3).

---

## 2. Контролы

| Контрол | Вид / размер | Enabled когда | Действие | Тултип / бюджет |
|---|---|---|---|---|
| `Normalise by LUFS` | `ToggleButton` + подпись `Mst_NormaliseLabel`, слот 190 px | всегда (в открытом диалоге) | toggle `normaliseByLUFS`; при снятой галке — «plain»-состояние (§3.2): поля цели/потолка disabled | `Mst_NormaliseTip` (≤ 360 px) |
| `Target (LUFS)` | label `Mst_TargetField` (96 px) + `TextEditor` 72×22 | `normaliseByLUFS == true` | ввод цели интегрированной громкости, десятичная точка или запятая, 1 знак после точки при показе; диапазон **−70.0 .. 0.0** (как `--normalise-lufs`) | тултип редактора `Mst_TargetTip` (≤ 360 px); hint `Mst_TargetRange`; disabled-подсказка — нет (просто dim) |
| `Limit true peak` | `ToggleButton` + подпись `Mst_CeilingLabel`, слот 190 px | `normaliseByLUFS == true` (hold-back действует только в LUFS-режиме) | toggle `limitTruePeak`; при снятой галке поле потолка disabled (значение сохраняется и показывается) | `Mst_CeilingTip` (≤ 360 px) |
| `Ceiling (dBTP)` | label `Mst_CeilingField` + `TextEditor` 72×22 | `normaliseByLUFS && limitTruePeak` | ввод потолка true-peak, диапазон **−30.0 .. 0.0** (как `--true-peak`) | тултип `Mst_CeilingFieldTip` (≤ 360 px); hint `Mst_CeilingRange` |
| `Dither: off (24-bit)` | статичная строка, **не контрол** | — | — (всегда `dither=false`; в отчёте `targets.dither: false`) | `Mst_DitherTip` (≤ 360 px, hover по строке) |
| `Reset to defaults` | `BrandButton` `Mst_ResetDefaults`, слева в ряду кнопок | всегда | заполняет поля `defaultMastering()`: normalise on, −13.5, limit on, −1.0; очищает ошибку; **не** сохраняет и **не** закрывает | `Mst_ResetTip` (≤ 360 px) |
| `Cancel` | `BrandButton` `Common_Cancel`, 80 px | всегда | закрыть без изменений (`dismiss`, `exitModalState(0)`); `Esc` — то же | — (не нужен) |
| `OK` | `BrandButton` `Common_Ok`, 80 px, `Style::Primary` | всегда (валидация — на клик) | `accept()` (§3.3): валидирует → при ошибке остаётся открытым с сообщением; иначе `onAccept(targets, error)`; успех → закрыть + статус; отказ Session → остаться + `Mst_SaveFailed{error}` | — |

**Tooltip-каверзы (обязательный текст, §5):**
- `Mst_CeilingTip` — короткий: «придерживает усиление, чтобы true-peak не превысил потолок»;
- `Mst_HoldBackCaveat` — постоянная строка в диалоге: **не brickwall-лимитер**, для −13.5 LUFS
  нужен лимитер-плагин в мастер-цепи;
- `Mst_CliScopeNote` — хранится в сессии, CLI-флаги перекрывают.

**Hover / фокус / клавиатура:**

- Hover: чекбоксы — подсветка подписи (штатный LnF), редакторы — `borderHover`, кнопки — штатный
  hover `BrandButton`; курсор `pointingHandCursor` на кнопках/чекбоксах (JUCE `Button` сам),
  `I-beam` в редакторах. Dither-строка hover не подсвечивается (только tooltip).
- Tab-порядок (`setExplicitFocusOrder`): `Normalise toggle → Target editor (если enabled) → Ceiling toggle → Ceiling editor (если enabled) → Reset → Cancel → OK`. Начальный фокус — **корень диалога** (`setWantsKeyboardFocus(true)`), не редактор: случайный ввод не портит числа.
- `Enter`/`Return`: в `TextEditor` — `onReturnKey` → `accept()` (как клик `OK`); в любом другом
  месте — `keyPressed` (`returnKey`) → `accept()`. `OK` — default-кнопка визуально (Primary).
- `Esc`: закрывает диалог как `Cancel` (нативный `escapeKeyTriggersCloseButton = true`; в
  `keyPressed` дополнительно ничего не перехватываем).
- `Space`: переключает чекбокс под фокусом (штатное `ToggleButton`); модификаторы не нужны.
- В `paint()` нет валидации и I/O; ошибка/сообщение — `juce::Label` (или один label, меняющий текст
  и цвет), не перерисовка по таймеру. Таймеров/dirty-опроса нет.
- `setWantsKeyboardFocus(false)` на декоративных элементах; `setTitle`/`setDescription` на
  редакторах (`Mst_TargetField`/`Mst_CeilingField`) и тултипы на всех контролах — доступность
  (имя + назначение + диапазон).

---

## 3. Состояния и потоки

### 3.1 Матрица состояний

Диалог выводит состояние из локальных полей (initial = `session.getMasteringTargets()` при
`launch`) + результата валидации:

| Состояние | Условие | Поля | Сообщение | Кнопки |
|---|---|---|---|---|
| `default` | поля равны stored (или дефолту) | normalise on, ceiling on, числа | пусто | все enabled |
| `dirty` | поля отличаются от stored | редактируемые | пусто | все enabled |
| `plain` | `normaliseByLUFS == false` | normalise off; target editor, ceiling toggle+editor **disabled** (dim), значения видны | `Mst_PlainRenderHint` (`Mst_CliScopeNote` остаётся выше) | все enabled |
| `invalid` | на `OK`/`Enter` число не распарсилось или вне диапазона (при enabled-контроле) | как было | `Mst_InvalidTarget` / `Mst_InvalidCeiling` (`errorText`), фокус → проблемный редактор | все enabled (диалог открыт) |
| `saving-failed` | `onAccept` вернул `false` (отказ Session) | как было (введённые значения не потеряны) | `Mst_SaveFailed{error}` (`errorText`, EN-текст движка) | все enabled; окно открыто |
| `no-change` | на `OK` итог равен stored (`masteringTargetsEqual`) | — | — | закрыть без транзакции/статуса |

**Приоритет сообщения:** ошибка (`invalid`/`saving-failed`) > `plain` > пусто. Тултипы при
disabled-контролах остаются обычными (объясняют, почему disabled: `Mst_CeilingTip` — «только при
Normalise»).

### 3.2 Plain-состояние (оба «выключено»)

- Снятая галка `Normalise by LUFS` = **plain render** (как `--plain-render`): `normaliseByLUFS=false`;
  target editor и вся группа потолка disabled (dim), значения **не** затираются (включил обратно —
  прежние числа на месте).
- Сохраняемая структура при `plain`: `normaliseByLUFS=false`, `limitTruePeak` — как в сторе
  (галка потолка остаётся в своём состоянии, просто disabled, чтобы при возврате нормализации
  выбор не терялся); `WavExport` в LUFS-режим не входит (`isMastering()==false`), движок потолок
  игнорирует; отчёт пишет `targets` как есть (`shouldNormaliseByLUFS:false`, `limitTruePeak` —
  сохранённый bool). Это осознанное решение (единая структура «что хранится = что в отчёте»),
  отметить в `WAV_EXPORT`/USAGE (§8).
- `Target`/`Ceiling` в `plain` можно не парсить (disabled): при `OK` в структуру идут текущие
  stored-числа (без изменения).

### 3.3 `OK` → валидация → `Session::setMasteringTargets`

1. **Сбор полей:** `normalise = toggle; ceilingOn = toggle;`
   - `normalise &&` target-редактор → `parseMasteringValue(text, /*isCeiling*/ false)`:
     trim, пусто → ошибка; принять `.` и `,` как десятичный разделитель (нормализовать в `.`);
     `+`/`-` допускаются; всё, что не число (буквы, пробелы внутри, `,` дважды, `nan`/`inf`,
     хвосты) → ошибка; результат **конечный** (не NaN/Inf) и в `[−70.0, 0.0]` включительно;
     иначе → `Mst_InvalidTarget`, фокус в редактор, `return` (диалог открыт, сессия не тронута).
   - `normalise && ceilingOn &&` ceiling-редактор → то же с `[−30.0, 0.0]` → `Mst_InvalidCeiling`.
   - Числа, не участвующие в рендере (disabled), берутся из stored-структуры (или дефолта).
   - Ввод **не клампится** молча: вне диапазона — явная ошибка (как CLI exit 2).
2. **Итог:** `WavExportMastering out { normalise, target, ceilingOn, ceiling, /*dither*/ false }`.
   `dither` всегда `false` (R6-9).
3. `masteringui::masteringTargetsEqual(out, stored)` → `true`: закрыть без транзакции и без
   статуса (no-op, как `setMixScene` на том же JSON).
4. Иначе — `onAccept(out, error)` → `MainComponent`: `session.setMasteringTargets(out, error)`:
   - **Session-валидация (backstop, EN):** конечность, `[−70, 0]` / `[−30, 0]`, иначе `false` +
     `error` (`"The mastering target must be between -70 and 0 LUFS."` /
     `"The true-peak ceiling must be between -30 and 0 dBTP."`);
   - **Гварды:** `rejectAbMeasurementMutation("change mastering targets")` (замер A/B — отказ с EN
     `"Cannot change mastering targets while an A/B measurement is running."`-класса текстом из
     хелпера); нет `Edit` → `false` + `"No session is open."`;
   - **Запись:** одна undo-транзакция (`beginNewTransaction("Mastering targets")`), сериализация
     в JSON (§3.7), `edit->state.setProperty(idMasteringTargets, json, undoManager)`, `save()`.
     Ошибка записи/save → `false` + `error` (`getLastError()`-текст), свойство откатывается
     (как в остальных authoring-вызовах — либо до мутации проверено всё, либо откат).
   - `true` → диалог закрывается (`exitModalState(1)`), `MainComponent::showStatus`:
     - `normaliseByLUFS=false` → `Mst_SavedPlainStatus`;
     - `normaliseByLUFS && limitTruePeak` → `Mst_SavedStatus{target, ceiling}`;
     - `normaliseByLUFS && !limitTruePeak` → `Mst_SavedNoCeilingStatus{target}`.
   - `false` → диалог **не** закрывается, в строке сообщения `Mst_SaveFailed{error}` (`errorText`),
     введённые значения остаются; статус-строка `MainComponent` тоже дублирует ошибку
     (по образцу `showStatus(error, true)`).

### 3.4 `Cancel` / `Esc` / `Reset to defaults`

- `Cancel`/`Esc`: `dismiss()` → `findParentComponentOfClass<DialogWindow>()->exitModalState(0)` —
  никаких вызовов Session, undo-шагов, статусов, `save()`.
- `Reset to defaults`: поля ← `defaultMastering()` (normalise on, −13.5, limit on, −1.0), ошибка
  очищается, сообщение — пусто/`Mst_PlainRenderHint` по состоянию; `dirty` относительно stored = да,
  если stored не совпадает с дефолтом. `OK` после reset применяет дефолт (если stored уже дефолт —
  `no-change`, закрытие без транзакции).

### 3.5 Чистые хелперы `MasteringSettingsModel.h` (+ `src/studio/MasteringTargets.h`)

| Хелпер | Что | Пример |
|---|---|---|
| `masteringui::formatMasteringValue(float)` | 1 знак после точки, ASCII `.`, всегда со знаком для отрицательных: `-13.5`, `-1.0`, `-14.0`, `0.0` | `-13.5` |
| `masteringui::parseMasteringValue(text, bool isCeiling, float& out, TextKey& errorKey)` | trim → пусто отказ; `,`→`.`; строгий разбор числа; finite; диапазон из `masteringtargets::` констант; `ok` возвращает `errorKey` (`Mst_InvalidTarget`/`Mst_InvalidCeiling`) | `"-14"` → `-14.0f`; `"-14,5"` → `-14.5f`; `"abc"`, `"-71"`, `"0.5"`, `""`, `"nan"` → отказ |
| `masteringui::masteringTargetsEqual(a, b)` | побитово-толерантное сравнение флоатов (`==` после сериализации/через `juce::approximatelyEqual`), булы `==`; `dither` не сравнивается (всегда `false`) | `-13.5f == -13.5f` → true |
| `masteringui::savedStatusText(targets)` | выбирает `Mst_SavedStatus` / `Mst_SavedNoCeilingStatus` / `Mst_SavedPlainStatus`, подставляет `{target}`/`{ceiling}` через `formatMasteringValue` | — |
| `masteringtargets::validate(const WavExportMastering&, juce::String& error)` | studio-валидация (та же, EN-сообщения; используется `Session::setMasteringTargets` и CLI-base при чтении) | — |
| `masteringtargets::toJson(const WavExportMastering&)` / `fromJson(const juce::String&)` | сериализация/разбор `rrsMasteringTargets` (§3.7) | — |
| `masteringtargets::constants` | `minTargetLufs = -70.0f`, `maxTargetLufs = 0.0f`, `minCeilingDb = -30.0f`, `maxCeilingDb = 0.0f` — **единый источник** для UI-валидации, Session и CLI-парсинга (сейчас литералы в `main.cpp:3411-3421`) | — |

### 3.6 Синхронизация с `Session` и `MainComponent`

- `MainComponent` владеет: кнопкой `masteringButton`, `openMasteringSettings()`, выдачей
  `targets` в `beginWavExport` (**убрать дефолт `mastering = rrs::defaultMastering()` из
  объявления** `beginWavExport` — или передавать явно из `exportSession`/`exportRegion`
  `session.getMasteringTargets()`, чтобы GUI не мог молча уехать в дефолт), статусами после OK.
- `MarkerListPanel` владеет: пунктом меню и колбэком `onOpenMasteringSettings`; в `exportRegion`
  передаёт в `regionexport::exportPlanned(...)` **`session.getMasteringTargets()`** вместо
  `rrs::defaultMastering()` (единственное место в панели, где микс-рендер региона получает цели).
- `MasteringSettingsDialog` владеет: полями, валидацией, `Reset`, `Cancel`, `OK`, сообщением.
- `Session` — источник истины: `getMasteringTargets()` (stored или дефолт) / `setMasteringTargets()`.
- Диалог не видит `Export`-прогресс: он модальный и открывается только при `!anyExportBusy()`;
  закрытие диалога не трогает `exportInProgress`/`wavExportRequestId`/`exportHandle`.

### 3.7 Хранилище: `rrsMasteringTargets` (для `cpp-audio-dev`)

- **Где:** корневое свойство `edit->state` (`juce::Identifier idMasteringTargets { "rrsMasteringTargets" }`,
  рядом с `rrsMixScenes`/`rrsStudioRegion` в `Session.cpp` — блок `id…` констант). Значение —
  строка JSON (как сцены) или `var`-объект; **рекомендуется строка JSON** (совместимо с
  `writeMarkerAuditCopy`/отладкой):

```json
{
  "normaliseByLUFS": true,
  "normaliseToLevelDb": -13.5,
  "limitTruePeak": true,
  "truePeakCeilingDb": -1.0,
  "dither": false
}
```

- **Ключи 1:1 с `WavExportMastering`** (и с `targets` отчёта — `shouldNormaliseByLUFS` →
  `normaliseByLUFS`: в отчёте исторически `targets.shouldNormaliseByLUFS`, в свойстве —
  `normaliseByLUFS`; допустимо любое, зафиксировать в `RenderReport.h`/USING; главное —
  единый разбор и обратная совместимость приложения).
- **Чтение (`fromJson`):** отсутствует свойство → `defaultMastering()`. Строка не JSON/не объект →
  `defaultMastering()` (не падаем, не пишем). Поле отсутствует/неверного типа/не finite/вне
  диапазона → **дефолт этого поля** (остальные берутся как валидны); `dither` игнорируется и
  всегда возвращается `false` (даже если в файле `true`). Неизвестные ключи игнорируются.
  «Fail open к дефолту» — сессия всегда открывается, рендер всегда возможен.
- **Запись (`toJson`):** ровно пять ключей, `dither` всегда `false`; `normaliseToLevelDb` /
  `truePeakCeilingDb` — числа (не строки), 1 знак не обязателен (хранить фактический `float`).
- **Не пишется:** в MixRecipe/сцены, `notes.json`, `studio/`, app `PropertiesFile`, `masterChain`,
  отчёт как новое поле (отчёт уже пишет `targets`).
- **Save/open:** свойство едет в `.tracktionedit` (корневой state сериализуется движком);
  после `save()`/`open()` `getMasteringTargets()` возвращает сохранённое; новая сессия (New) —
  дефолт.
- **Undo:** одна транзакция на изменение; undo возвращает прежние targets (и следующий экспорт
  использует их); `no-change` — без транзакции.

---

## 4. Вайрфреймы

Ширина 440 px; EN-строки; пояснения — по-русски.

**(A) Открыт, дефолт/сохранено (`default` / `dirty`, normalise on, ceiling on):**
```
┌ Mastering settings ──────────────────────────────────────────────┐
│  Targets for WAV mix renders of this session (24-bit).           │
│                                                                  │
│  [x] Normalise by LUFS           Target (LUFS)  [  -13.5  ]      │
│                                        -70.0 .. 0.0              │
│  [x] Limit true peak            Ceiling (dBTP)  [   -1.0  ]      │
│                                       -30.0 .. 0.0               │
│  ──────────────────────────────────────────────────────────────  │
│  Dither: off (24-bit)                                            │
│                                                                  │
│  Gain hold-back only, not a brickwall limiter: add a limiter     │
│  plugin to the master chain for -13.5 LUFS delivery.             │
│  Saved in this session; CLI flags override it for command-line   │
│  renders.                                                        │
│                                                                  │
│                                                                  │
│  [Reset to defaults]                          [ Cancel ] [ OK ]   │
└──────────────────────────────────────────────────────────────────┘
```

**(B) Plain (`normaliseByLUFS` снят):**
```
│  [ ] Normalise by LUFS           Target (LUFS)  [  -13.5  ]  (dim, disabled) │
│                                        -70.0 .. 0.0              │
│  [x] Limit true peak            Ceiling (dBTP)  [   -1.0  ]  (dim, disabled) │
│  ──────────────────────────────────────────────────────────────  │
│  Dither: off (24-bit)                                            │
│  Gain hold-back only, not a brickwall limiter: add a limiter     │
│  plugin to the master chain for -13.5 LUFS delivery.             │
│  Saved in this session; CLI flags override it for command-line   │
│  renders.                                                        │
│  Normalise is off: plain render (no loudness or true-peak processing). │
│  [Reset to defaults]                          [ Cancel ] [ OK ]   │
```
(строка `Limit true peak` остаётся видимой с прежней галкой, но dim; при повторном включении
`Normalise` она снова активна.)

**(C) Невалидный ввод (`invalid`), ввод `-75`:**
```
│  [x] Normalise by LUFS           Target (LUFS)  [   -75    ]      │
│                                        -70.0 .. 0.0              │
│  ...                                                             │
│  Enter a target from -70.0 to 0.0 LUFS.                          │  errorText
│  [Reset to defaults]                          [ Cancel ] [ OK ]   │
```
`OK` не закрывает диалог; фокус в `Target (LUFS)`.

**(D) Отказ сохранения (`saving-failed`, например замер A/B):**
```
│  Could not save mastering settings: Cannot change mastering targets while an A/B measurement is running. │
│  [Reset to defaults]                          [ Cancel ] [ OK ]   │
```
(errorText, перенос до 2 строк; EN-текст движка.)

**(E) Ceiling выключен при включённой нормализации (`normalise on, limit off`):**
```
│  [x] Normalise by LUFS           Target (LUFS)  [  -14.0  ]      │
│  [ ] Limit true peak            Ceiling (dBTP)  [   -1.0  ]  (dim, disabled) │
```
Статус после OK — `Mastering: normalise -14.0 LUFS, no true-peak ceiling`.

**(F) RU-интерфейс (`default`):**
```
┌ Настройки мастеринга ────────────────────────────────────────────┐
│  Цели для WAV-микса этой сессии (24 бит).                        │
│  [x] Нормализация по LUFS        Цель (LUFS)    [  -13.5  ]      │
│                                        -70.0 .. 0.0              │
│  [x] Ограничить true-peak     Потолок (dBTP)    [   -1.0  ]      │
│                                       -30.0 .. 0.0               │
│  ──────────────────────────────────────────────────────────────  │
│  Дизеринг: выкл (24 бит)                                         │
│  Только придерживание усиления, не brickwall-лимитер: для        │
│  -13.5 LUFS добавьте лимитер в мастер-цепь.                      │
│  Хранится в сессии; флаги CLI перекрывают при рендере из консоли.│
│  [Сбросить к умолчанию]                       [ Отмена ] [ ОК ]  │
└──────────────────────────────────────────────────────────────────┘
```

**(G) Тулбар (фрагмент, группа 1):**
```
[Export] [Export region] [Clear region] [Stems] [Mastering] [Plugins] [Mix file] [Routing] [FX] [Markup] ...
```
`Mastering` — icon-only (`sliders-horizontal`), accent не несёт; disabled на время экспорта/замера
(тултип остаётся `Mastering settings: LUFS target and true-peak ceiling`).

---

## 5. Строки EN/RU

### 5.1 Новые ключи (`Mst_*` + 3 точки входа, каталог `TextKey` / `RRS_UI_TEXT_KEYS`)

> EN — ASCII (только `-`, `'`, `"`, `...`; никаких `…`, `—`, `→`, `Δ`). RU — в
> `UiTranslationsRu.cpp` (ASCII + кириллица U+0400–U+04FF, без типографских знаков). Ошибки
> движка `src/studio` остаются EN. Плейсхолдеры: `{target}`, `{ceiling}`, `{error}`. Единицы
> `LUFS`/`dBTP`/`бит` — в шаблонах ключей, не отдельные литералы в `drawText`/`setText`.
> Префикс `Mst_` не занят (`grep Mst_ src/ui/UiText.h` — 0); `Master_*` — это мастер-метр, не
> путать.

| # | Ключ | EN | RU | Где / бюджет |
|---|---|---|---|---|
| 1 | `Main_BtnMastering` | `Mastering` | `Мастеринг` | текст `BrandButton` (иконка-only → доступное имя), `uiMedium(14)`; 0 видимой ширины |
| 2 | `Main_MasteringTip` | `Mastering settings: LUFS target and true-peak ceiling` | `Настройки мастеринга: цель LUFS и потолок true-peak` | тултип тулбарной кнопки, ≤ 360 px @12 |
| 3 | `Marker_MenuMastering` | `Mastering settings...` | `Настройки мастеринга...` | пункт `MarkerListPanel::showExportMenu` |
| 4 | `Mst_DialogTitle` | `Mastering settings` | `Настройки мастеринга` | `DialogWindow::LaunchOptions::dialogTitle` + доступное имя диалога |
| 5 | `Mst_Intro` | `Targets for WAV mix renders of this session (24-bit).` | `Цели для WAV-микса этой сессии (24 бит).` | intro-строка, `uiRegular(12)`, ≤ 412 px, 1 строка |
| 6 | `Mst_NormaliseLabel` | `Normalise by LUFS` | `Нормализация по LUFS` | подпись toggle, слот 190 px, `uiRegular(12)` |
| 7 | `Mst_NormaliseTip` | `Normalise the render to the target integrated loudness` | `Нормализация рендера к целевой интегральной громкости` | тултип toggle, ≤ 360 px |
| 8 | `Mst_TargetField` | `Target (LUFS)` | `Цель (LUFS)` | подпись поля, слот 96 px (право), `uiRegular(12)` |
| 9 | `Mst_TargetTip` | `Loudness target in LUFS, -70.0 to 0.0 (default -13.5)` | `Цель громкости в LUFS, от -70.0 до 0.0 (по умолчанию -13.5)` | тултип редактора + `setDescription`, ≤ 360 px |
| 10 | `Mst_TargetRange` | `-70.0 .. 0.0` | `-70.0 .. 0.0` | hint под полем, `monoRegular(10)`, ≤ 100 px |
| 11 | `Mst_CeilingLabel` | `Limit true peak` | `Ограничить true-peak` | подпись toggle, слот 190 px |
| 12 | `Mst_CeilingTip` | `Holds the gain back so true peak stays under the ceiling` | `Придерживает усиление, чтобы true-peak не превысил потолок` | тултип toggle, ≤ 360 px |
| 13 | `Mst_CeilingField` | `Ceiling (dBTP)` | `Потолок (dBTP)` | подпись поля, слот 96 px |
| 14 | `Mst_CeilingFieldTip` | `Ceiling in dBTP, -30.0 to 0.0 (default -1.0)` | `Потолок в dBTP, от -30.0 до 0.0 (по умолчанию -1.0)` | тултип редактора + `setDescription`, ≤ 360 px |
| 15 | `Mst_CeilingRange` | `-30.0 .. 0.0` | `-30.0 .. 0.0` | hint под полем, `monoRegular(10)`, ≤ 100 px |
| 16 | `Mst_DitherFixed` | `Dither: off (24-bit)` | `Дизеринг: выкл (24 бит)` | статичная строка (не контрол), `uiRegular(12)`, ≤ 412 px |
| 17 | `Mst_DitherTip` | `Dither is off at 24-bit; reports record dither: false` | `Дизеринг выключен на 24 бит; отчёт пишет dither: false` | тултип dither-строки, ≤ 360 px |
| 18 | `Mst_HoldBackCaveat` | `Gain hold-back only, not a brickwall limiter: add a limiter plugin to the master chain for -13.5 LUFS delivery.` | `Только придерживание усиления, не brickwall-лимитер: для -13.5 LUFS добавьте лимитер в мастер-цепь.` | caveat-блок, `uiRegular(11)`, ≤ 2 строк по 412 px |
| 19 | `Mst_CliScopeNote` | `Saved in this session; CLI flags override it for command-line renders.` | `Хранится в сессии; флаги CLI перекрывают при рендере из консоли.` | caveat-блок (2-я строка), `uiRegular(11)`, ≤ 2 строк по 412 px |
| 20 | `Mst_PlainRenderHint` | `Normalise is off: plain render (no loudness or true-peak processing).` | `Нормализация выкл: обычный рендер (без громкости и true-peak).` | строка сообщения в `plain`, `uiRegular(11)`, `textSecondary`, ≤ 2 строк по 412 px |
| 21 | `Mst_InvalidTarget` | `Enter a target from -70.0 to 0.0 LUFS.` | `Введите цель от -70.0 до 0.0 LUFS.` | строка сообщения (`errorText`), `uiRegular(11)` |
| 22 | `Mst_InvalidCeiling` | `Enter a ceiling from -30.0 to 0.0 dBTP.` | `Введите потолок от -30.0 до 0.0 dBTP.` | строка сообщения (`errorText`) |
| 23 | `Mst_ResetDefaults` | `Reset to defaults` | `Сбросить к умолчанию` | кнопка `BrandButton`; EN/RU ≤ 168 px (кап кнопок) |
| 24 | `Mst_ResetTip` | `Reset to -13.5 LUFS / -1.0 dBTP defaults` | `Сброс к умолчанию: -13.5 LUFS / -1.0 dBTP` | тултип кнопки, ≤ 360 px |
| 25 | `Mst_SavedStatus` | `Mastering: normalise {target} LUFS, ceiling {ceiling} dBTP` | `Мастеринг: нормализация {target} LUFS, потолок {ceiling} dBTP` | строка статуса после OK (normalise + ceiling) |
| 26 | `Mst_SavedNoCeilingStatus` | `Mastering: normalise {target} LUFS, no true-peak ceiling` | `Мастеринг: нормализация {target} LUFS, без потолка true-peak` | строка статуса после OK (normalise on, ceiling off) |
| 27 | `Mst_SavedPlainStatus` | `Mastering: plain render (normalise off)` | `Мастеринг: обычный рендер (нормализация выкл)` | строка статуса после OK (plain) |
| 28 | `Mst_SaveFailed` | `Could not save mastering settings: {error}` | `Не удалось сохранить настройки мастеринга: {error}` | строка сообщения (`errorText`) + дубль в статусе; `{error}` — EN движка, до 2 строк |

### 5.2 Переиспользуются (не дублировать)

| Ключ | EN | Где в P4-4 |
|---|---|---|
| `Common_Ok` | `OK` / `ОК` | кнопка `OK` диалога (как `TrackSelectDialog`) |
| `Common_Cancel` | `Cancel` / `Отмена` | кнопка `Cancel` диалога; прогресс-диалог P4-2 не трогается |
| `Main_BtnExportWav` / `Main_ExportTip` и др. экспортные | — | не меняются; новая кнопка только добавляет `Main_BtnMastering`/`Main_MasteringTip` |
| `Main_ExportedWav`, `Main_ExportFailed`, `Main_Export*` | — | статусы/прогресс P4-1/P4-2 без изменений |
| `Fx_BusyText` | `Offline render in progress - editing locked` | не используется в самом диалоге (он модальный и не открывается при busy); тултип кнопки тулбара при busy остаётся `Main_MasteringTip` (disabled-состояние как у `exportButton`) |
| `Marker_DialogExportStems` / `Marker_DialogExportMultitrack` и пункты меню | — | соседние пункты `showExportMenu` не меняются |

### 5.3 Бюджеты вёрстки (unit-тест «RU strings stay within fixed-slot budgets» — дополнить)

- **Кнопка:** `Mst_ResetDefaults` — `textWidth(brand::uiMedium(14), tr(key)) + 2*12 <= 168`
  (EN `Reset to defaults`, RU `Сбросить к умолчанию`); `Common_Ok`/`Common_Cancel` — как сейчас
  (фикс. 80 px, `uiMedium(14)`).
- **Подписи toggle:** слот **190 px** `uiRegular(12)` — `Mst_NormaliseLabel`, `Mst_CeilingLabel`
  (EN/RU).
- **Подписи полей:** слот **96 px** `uiRegular(12)` — `Mst_TargetField`, `Mst_CeilingField`
  (EN/RU).
- **Редакторы:** 72×22; значение форматируется `formatMasteringValue` (макс. `-70.0`/`-30.0`/
  `-13.5`/`0.0` — 5 символов) — помещается; ручной ввод длиннее показывается скроллом
  `TextEditor`, не влияет на вёрстку.
- **Hints:** `Mst_TargetRange`, `Mst_CeilingRange` — ≤ 100 px `monoRegular(10)`.
- **Intro/Dither:** ≤ 412 px, одна строка `uiRegular(12)`: `Mst_Intro`, `Mst_DitherFixed`.
- **Caveat-блок:** `Mst_HoldBackCaveat` и `Mst_CliScopeNote` — `textWidth(uiRegular(11), tr(key))
  <= 2 * 412` каждый (перенос до 2 строк; высота блока 4×14=56 px).
- **Строка сообщения:** `Mst_InvalidTarget`, `Mst_InvalidCeiling`, `Mst_PlainRenderHint`,
  `Mst_SaveFailed{error}` — `uiRegular(11)`, до 2 строк по 412 px (резерв 28 px).
- **Тултипы (`uiRegular(12)`, ≤ 360 px):** `Main_MasteringTip`, `Mst_NormaliseTip`,
  `Mst_TargetTip`, `Mst_CeilingTip`, `Mst_CeilingFieldTip`, `Mst_DitherTip`, `Mst_ResetTip`.
- **Строка статуса** — 22 px `uiRegular(12)` (`Mst_Saved*`), как остальные статусы.
- **Пункт меню** `Marker_MenuMastering` — без бюджета (PopUpMenu).
- **Проверка:** `python3 tools/check_ui_ascii.py src --i18n` → `ui-ascii: OK` / `ui-i18n: OK`;
  плейсхолдеры `{target}`/`{ceiling}`/`{error}` совпадают EN/RU в каждой паре.

---

## 6. Ориентир по файлам (для `cpp-audio-dev`, без реализации)

**Новые:**
- `src/ui/MasteringSettingsDialog.h` / `.cpp` — `juce::Component` 440×330, `static void launch(owner, initial, onAccept)`
  (`onAccept: std::function<bool(const WavExportMastering&, juce::String& error)>`), `keyPressed`
  (Return → `accept`, Esc → `dismiss`), поля/валидация/сообщение, `paint` — фон `bgPanel`.
  Образцы: `TrackSelectDialog.h` (`BrandButton` OK/Cancel, `DialogWindow::LaunchOptions`),
  `ConcertRecordDialog.cpp` (`launch`, `keyPressed`).
- `src/ui/MasteringSettingsModel.h` — чистые хелперы §3.5 (без GUI-зависимостей, тестируется в
  unit-бинаре: `formatMasteringValue`, `parseMasteringValue`, `masteringTargetsEqual`,
  `savedStatusText`; header-only, как `AbReferenceUiModel.h`/`RegionExportOutcomeUi.h`).
- `src/studio/MasteringTargets.h` (+ `.cpp` при необходимости) — `masteringtargets::` константы
  диапазонов, `validate`, `toJson`/`fromJson`, `idMasteringTargets`; юнит-тесты в
  `tests/test_studio.cpp`.

**Изменяемые:**
- `src/studio/Session.h` / `.cpp` — `WavExportMastering getMasteringTargets() const` (stored или
  `defaultMastering()`; реализация — `fromJson` свойства `rrsMasteringTargets`),
  `bool setMasteringTargets (const WavExportMastering&, juce::String& error)` (валидация →
  `rejectAbMeasurementMutation("change mastering targets")` → одна undo-транзакция + `save()` →
  `no-op` при равенстве). `idMasteringTargets` — рядом с `idMixScenes`/`idStudioRegion`.
- `src/ui/MainComponent.h` / `.cpp` — `BrandButton masteringButton { tr (TextKey::Main_BtnMastering), BrandButton::Style::Secondary };`,
  иконка `sliders-horizontal` + `setIconOnly(true)`, тултип `Main_MasteringTip`; в
  `layoutActionRow::entries[]` после `stemsButton`; в `refreshTransportUi` — `setEnabled(hasEdit && ! busy)`;
  `openMasteringSettings()`; `exportSession()`/`exportRegion()` передают `session.getMasteringTargets()`
  в `beginWavExport` (и убрать дефолт `mastering = defaultMastering()` из `beginWavExport`, чтобы
  вызовы были явными); `markerListPanel.onOpenMasteringSettings = [this] { openMasteringSettings(); };`;
  `beginWavExport`/`finishWavExport`/прогресс-диалог **не** менять по сути.
- `src/ui/MarkerListPanel.h` / `.cpp` — `std::function<void()> onOpenMasteringSettings;`; пункт
  меню `Marker_MenuMastering` (после экспортных 1–3, до сцен; enabled
  `session.getEdit() != nullptr && ! renderingRegion && isEnabled() && onOpenMasteringSettings != nullptr`);
  в `exportRegion` — `session.getMasteringTargets()` вместо `rrs::defaultMastering()` (строка ~1061).
  `exportStemsRegion` / `exportMultitrackRegion` / `MainComponent::exportStemsTo` — **не трогать**
  (pre-master / raw).
- `src/ui/UiText.h` (`RRS_UI_TEXT_KEYS` — 28 ключей §5.1), `src/ui/UiText.cpp` (EN),
  `src/ui/UiTranslationsRu.cpp` (RU).
- `src/main.cpp` — CLI-база: если сессия открыта/has Edit и mastering-флаги **не** заданы и
  `--plain-render` нет → `request.mastering = session.getMasteringTargets()` (вместо
  `defaultMastering()`); заданные флаги перекрывают поля (§7.4). Диапазоны парсинга — из
  `masteringtargets::` констант (тексты ошибок CLI не менять).
- `tests/test_studio.cpp` — unit: формат/парсинг/диапазоны/`masteringTargetsEqual`/JSON
  round-trip/битый JSON/отсутствие свойства/`dither` всегда false/Session save→open→targets/
  no-op без undo/отказ при A/B-замере (если доступен в unit) / RU-бюджеты §5.3.
- `tests/test_integration.cpp` (опционально) — GUI-путь: `session.setMasteringTargets(...)` →
  экспорт → отчёт `targets` совпадает с заданным; CLI: `--open-project` без флагов берёт targets
  сессии, с `--normalise-lufs` — перекрывает.

---

## 7. Ограничения v1 и известные лимиты (не баги приёмки)

1. **Никакого собственного brickwall-лимитера** (NG9 / D34): `limitTruePeak` — gain hold-back
   движка; при недостижимом таргете рендер будет **тише** цели, и отчёт покажет фактический
   `measured.integratedLufs`/`truePeakDb`. Для стабильных −13.5 LUFS нужен лимитер-плагин в
   мастер-цепи (вручную) или пост-обработка `cm`/ffmpeg.
2. **Dither — всегда off на 24 бит** (R6-9): тумблера нет, `targets.dither=false`; смена политики
   — отдельное решение владельца.
3. **Plain render = `normaliseByLUFS=false`**: `limitTruePeak` не работает без LUFS-режима
   (значение в структуре/отчёте сохраняется, движок его игнорирует) — см. §3.2.
4. **CLI-перекрытие:** `--normalise-lufs <x>` / `--true-peak <x>` / `--plain-render` действуют на
   один рендер и не пишутся в сессию; конфликт `--plain-render` + mastering-флаги — прежний
   exit 2; диапазоны −70..0 LUFS / −30..0 dBTP. CLI-база = targets сессии (если сессия открыта и
   есть свойство), иначе дефолт; **если задан mastering-флаг, он перекрывает соответствующее поле
   сессии** (`--true-peak` включает `limitTruePeak=true`; `--normalise-lufs` включает
   `normaliseByLUFS=true` — вопрос 1 §10).
5. **Изменения применяются к следующему рендеру:** уже идущий экспорт/замер использует targets,
   взятые на старте (`beginWavExport`/`exportPlanned` получили копию структуры); диалог в это время
   недоступен.
6. **GUI-пути с целями:** полный микс сессии (`exportSession`), микс выделенного региона
   (`exportRegion`), микс региона из `MarkerListPanel::exportRegion`; CLI `--export-session`/
   `--export-regions` (без overrides). **Без целей:** стемы (session/region — pre-master),
   raw-multitrack, `--export-multitrack`/`--export-stems`, A/B-замер (идёт plain, FR-AB-4/5),
   `renderPreview`/внутренние рендеры.
7. **Per-session, не глобально:** новая/открытая другая сессия — свои targets (или дефолт);
   приложение не помнит «последние» targets между сессиями.
8. **Отчёт без новых полей:** `targets` уже есть (P4-1/P4-2); P4-4 меняет только значения,
   которые туда попадают. Поля `ok`/`measured`/`measureError`/`masterChain`/`selection`/`ab`
   не трогаются (регресс P4-1/P4-2 обязателен в ручной проверке).
9. **A/B-замер и mastering targets независимы:** замер не читает targets, targets не меняют
   `getAbComparison`/панель; отказ `setMasteringTargets` во время замера — defense-in-depth
   (кнопка/меню и так disabled через `anyExportBusy()`).
10. **Ошибки движка — EN** (P0.5b): `{error}` в `Mst_SaveFailed` остаётся EN в RU-интерфейсе.
11. **Модальность:** пока диалог открыт, главное окно неактивно (экспорт/замер не стартуют);
    на headless (`getPeer()==nullptr`) диалог не создаётся — тесты вызывают Session API напрямую.

---

## 8. Критерии приёмки (UX)

| # | Критерий | FR |
|---|---|---|
| 1 | В тулбаре `MainComponent` есть icon-only кнопка `Mastering` (`sliders-horizontal`) сразу после `Stems`, тултип `Main_MasteringTip`; disabled без сессии и во время любого экспорта/замера (`anyExportBusy()`); в `MarkerListPanel` меню экспорта региона есть пункт `Mastering settings...` (disabled при `renderingRegion`/без сессии); других точек входа нет | FR-MM-10 |
| 2 | Клик открывает модальный диалог `Mastering settings` 440×330 (нативная title bar, не resizable, Esc = Cancel), поля = `session.getMasteringTargets()`; ввод не активен до фокуса в поле (фокус на корне) | FR-MST-2 |
| 3 | Контролы: `Normalise by LUFS` (toggle 190), `Target (LUFS)` (editor 72, диапазон −70.0..0.0), `Limit true peak` (toggle 190), `Ceiling (dBTP)` (editor 72, −30.0..0.0), статичная строка `Dither: off (24-bit)` **без тумблера**, кнопки `Reset to defaults` / `Cancel` / `OK` (Primary), постоянный caveat `Gain hold-back only, not a brickwall limiter…` и `Saved in this session; CLI flags override…` | FR-MST-2, FR-MST-5, NG9 |
| 4 | Снятие `Normalise by LUFS` → plain: поля цели и потолка disabled (dim), строка `Mst_PlainRenderHint`; `OK` сохраняет `normaliseByLUFS=false`; повторное включение возвращает прежние числа и активные контролы | FR-MST-2 |
| 5 | Валидация: нечисловой/пустой/`nan`/вне диапазона ввод → `Mst_InvalidTarget`/`Mst_InvalidCeiling` (`errorText`), фокус в поле, диалог открыт, сессия/undo не тронуты; `,` принимается как десятичный разделитель; ввод не клампится молча | FR-MST-2 |
| 6 | `OK` при изменении: одна undo-транзакция + один `save()`; при равенстве stored — no-op без транзакции/статуса; статус: `Mst_SavedStatus{target,ceiling}` / `Mst_SavedNoCeilingStatus{target}` / `Mst_SavedPlainStatus`; `Cancel`/`Esc` — ничего не меняют | FR-MST-2 |
| 7 | `Reset to defaults` заполняет поля `defaultMastering()` (−13.5 LUFS, −1.0 dBTP, normalise+ceiling on), очищает ошибку, не сохраняет и не закрывает; `OK` после reset применяет дефолт | FR-MST-2 |
| 8 | `Session::getMasteringTargets()` / `setMasteringTargets()`: свойство `rrsMasteringTargets` в `edit->state`; save→open сохраняет; новая сессия — дефолт; отсутствующее/битое/частичное свойство → дефолт (по полям); `dither` в файле игнорируется и всегда `false`; `setMasteringTargets` при A/B-замере отказывает (`rejectAbMeasurementMutation`) и не мутирует | FR-MST-2, FR-MST-5 |
| 9 | Прецедент: GUI-экспорт (сессия, регион, микс региона Markup) использует targets сессии; CLI без mastering-флагов (на открытой сессии) — targets сессии; `--normalise-lufs`/`--true-peak`/`--plain-render` перекрывают на рендер и не пишутся в сессию; диапазоны и exit-коды CLI прежние | FR-MST-2 |
| 10 | Отчёт `*.report.json` фиксирует фактические `targets` (`shouldNormaliseByLUFS`/`normaliseToLevelDb`/`limitTruePeak`/`truePeakCeilingDb`/`dither`), `measured`/`ok`/`measureError`/`masterChain`/`selection`/`ab` не сломаны; `dither` всегда `false`; `limitTruePeak=false` и plain отражаются в отчёте | FR-MST-6, FR-MST-5 |
| 11 | Прогресс/Cancel-диалоги P4-2 (`beginWavExport`, `MarkerListPanel::exportRegion`) работают как раньше; открытие/закрытие диалога настроек не влияет на `exportInProgress`, `wavExportRequestId`, `exportHandle`, транспорт | FR-MST-3/4 |
| 12 | Стемы (session/region) и raw-multitrack цели не используют (`defaultMastering`-независимы, как раньше); A/B-замер не читает targets | FR-MST-3, FR-AB-5 |
| 13 | В recipe/сцены региона/`notes.json`/настройки приложения mastering targets не попадают; в отчёте нет новых полей | FR-MST-2, FR-AB-4 (принцип) |
| 14 | Тулбар на 1100×820: новый icon ряд не ломает `layoutActionRow` (не появляется лишний ряд); диалог в EN/RU укладывается в 440×330 без обрезки/наложения; тултипы ≤ 360 px; строки §5.3 в бюджетах; `check_ui_ascii.py src --i18n` OK | P0.5 |
| 15 | RU: все 28 ключей §5.1 в `UiTranslationsRu.cpp`, ASCII в EN, без типографских знаков; ошибки движка EN; `Все`/`Отмена`/`ОК` переиспользованы | P0.5 |
| 16 | Ручной чек-лист §9 пройден (в т.ч. `targets`/`measured` в отчёте, save/reopen, CLI override, отказ, disabled во время экспорта, dither off) | Политика студии |

---

## 9. Ручные проверки (блок для `MANUAL_TEST_P4.md` §9 `[4-4]`)

> Сборка — из `main` после merge P4-4. Работать на **копиях** в `$TMPDIR/raw-radio-p4/`;
> оригиналы `~/concerts/*` не трогать. Источник — этот документ.

- [ ] `[4-4]` **Точки входа:** открыть сессию — в тулбаре после `Stems` кнопка `Mastering`
      (icon-only, тултип `Mastering settings: LUFS target and true-peak ceiling`); в меню
      экспорта региона (`Markup`) — пункт `Mastering settings...`. Без сессии кнопка/пункт
      серые. На 1100×820 тулбар не разъехался (столько же рядов, ничего не обрезано).
- [ ] `[4-4]` **Диалог по умолчанию:** клик → модальное окно `Mastering settings` 440×330 с
      нативной title bar; `[x] Normalise by LUFS`, `Target (LUFS) = -13.5`, `[x] Limit true
      peak`, `Ceiling (dBTP) = -1.0`, строка `Dither: off (24-bit)` **без галки/тумблера**,
      caveat про «hold-back, not a brickwall limiter» и «CLI flags override», кнопки
      `Reset to defaults` / `Cancel` / `OK`. Пока диалог открыт, экспорт/транспорт в главном
      окне не нажимаются; `Esc` закрывает как `Cancel` (ничего не изменилось).
- [ ] `[4-4]` **Изменение цели → экспорт → отчёт:** поставить target `-14.0`, ceiling `-1.5`,
      `OK` → статус `Mastering: normalise -14.0 LUFS, ceiling -1.5 dBTP`; `Export WAV` (сессия)
      и `Export region` (выделение) → в `<name>.report.json` блок `targets`:
      `shouldNormaliseByLUFS: true`, `normaliseToLevelDb: -14`, `limitTruePeak: true`,
      `truePeakCeilingDb: -1.5`, `dither: false`; `measured.integratedLufs` — фактическое
      (может быть тише цели — это hold-back, не баг); проверить, что прогресс/Cancel-диалог
      P4-2 работает как раньше, Cancel на рендере не оставляет файлов/не меняет старые.
- [ ] `[4-4]` **Микс региона из Markup:** тот же target применить и экспортировать регион из
      `Markup` (`Export mix`) → `targets` в отчёте региона те же; стемы/raw-multitrack региона
      — цели не меняют поведение (pre-master/raw), отчётов `targets` с новыми значениями не
      приобретают сверх прежнего контракта.
- [ ] `[4-4]` **Plain render:** снять `Normalise by LUFS` → поля target/ceiling серые, под
      сообщением `Normalise is off: plain render (no loudness or true-peak processing).`,
      галка `Limit true peak` видна (dim); `OK` → статус `Mastering: plain render (normalise
      off)`; экспорт → `targets.shouldNormaliseByLUFS: false`, `dither: false`, файл — обычный
      рендер (сравнить на слух/метром: без LUFS-нормализации). Включить `Normalise` обратно —
      `-14.0`/`-1.5` на месте, контролы активны. Снять также `Limit true peak` при
      включённой нормализации → `OK` → статус `Mastering: normalise -14.0 LUFS, no true-peak
      ceiling`; отчёт `limitTruePeak: false`.
- [ ] `[4-4]` **Валидация:** ввести `-75`, `0.5`, `abc`, пусто, `-14,` (или `nan`) в `Target`
      → `OK`/`Enter` → `Enter a target from -70.0 to 0.0 LUFS.` (красным), фокус в поле,
      диалог открыт; `-70`, `0`, `-14,5` (запятая) — принимаются (`-70.0`, `0.0`, `-14.5`).
      В `Ceiling`: `-31`, `1`, `abc` → `Enter a ceiling from -30.0 to 0.0 dBTP.` Ни один
      невалидный ввод не сохранился: закрыть/открыть диалог — прежние значения; undo-шагов
      и `save()` нет.
- [ ] `[4-4]` **Reset to defaults:** изменить значения, нажать `Reset to defaults` → поля
      `-13.5`/`-1.0`, обе галки on, ошибка очищена; `Cancel` → сессия не изменилась; снова
      `Reset` + `OK` → статус с дефолтами, отчёт с `-13.5`/`-1.0`; повторный `OK` без правок
      — no-op (нет лишнего undo-шага/статуса).
- [ ] `[4-4]` **Save/reopen и undo:** задать `-15.0`/`-2.0`, `OK`, `Save`; закрыть и открыть
      сессию — диалог показывает `-15.0`/`-2.0`, экспорт пишет их в `targets`. В файле
      `.tracktionedit` есть корневое свойство `rrsMasteringTargets` с JSON (5 ключей,
      `dither:false`); в `studio/notes.json`, recipe/сцене региона, `studio/`-sidecar и
      `raw-radio-studio.settings` его нет. `Cmd+Z` после `OK` — возвращает прежние targets
      (следующий экспорт пишет прежние); `Cmd+Shift+Z` — снова новые. `New` сессия — дефолт.
- [ ] `[4-4]` **Битое/частичное свойство:** в копии сессии испортить `rrsMasteringTargets`
      (обрезать JSON; поставить `"dither": true`, `"normaliseToLevelDb": 50`, убрать ключ) →
      сессия открывается; диалог показывает дефолт для битого/вне диапазона поля (остальные —
      как валидны); `dither` в отчёте всегда `false`; экспорт не падает.
- [ ] `[4-4]` **Disabled во время экспорта/замера:** запустить длинный `Export WAV`/регион/
      стемы — кнопка `Mastering` серая весь рендер, пункт меню `Mastering settings...` серый
      при `renderingRegion`; после завершения снова активна, цели не потеряны. Запустить
      замер A/B (`Measure`) — кнопка серая на время замера; `T`/транспорт не трогают targets.
      Если удалось вызвать `setMasteringTargets` во время замера (программно/через API) —
      отказ с EN-текстом, сессия и undo не тронуты.
- [ ] `[4-4]` **CLI override:** на копии сессии с `-15.0`/`-2.0`:
      `--open-project <session> --export-session out.wav` → `targets` = `-15`/`-2`;
      `--open-project <session> --export-session out.wav --normalise-lufs -12 --true-peak -0.5`
      → `-12`/`-0.5` (сессия не изменилась — повторно открыть диалог: `-15.0`/`-2.0`);
      `--plain-render` → `shouldNormaliseByLUFS:false`; `--export-session` без `--open-project`
      (если допускается) → дефолт `-13.5`/`-1.0`; `--plain-render` + `--normalise-lufs` → exit 2;
      `--normalise-lufs -71` / `--true-peak -31` / `--true-peak abc` → exit 2 (тексты прежние).
      Сессия после CLI-рендеров не перезаписана (`git`/mtime копии).
- [ ] `[4-4]` **Отчёт без ломания P4-1/P4-2:** в отчётах (сессия, регион, `--tracks`, ошибка
      замера) поля `ok`, `measured`, `measureError`, `masterChain[].version`, `studioVersion`,
      `utcDate`, `scene`, `selection` (при `--tracks`), `ab` (отсутствует из GUI) — как до
      P4-4; `targets.dither` всегда `false`.
- [ ] `[4-4]` **RU-интерфейс:** Settings → Язык → Русский, перезапуск: тултип `Настройки
      мастеринга: цель LUFS и потолок true-peak`, пункт меню `Настройки мастеринга...`, диалог:
      `Нормализация по LUFS`, `Цель (LUFS)`, `Ограничить true-peak`, `Потолок (dBTP)`,
      `Дизеринг: выкл (24 бит)`, caveat/`Хранится в сессии…`, кнопки `Сбросить к умолчанию` /
      `Отмена` / `ОК`, статусы `Мастеринг: …`; в 440×330 ничего не переносится сверх
      допустимого/не обрезается; ошибки движка в `{error}` остаются EN.
- [ ] `[4-4]` **Регресс:** экспорт сессии/региона/стемов, Cancel, замер A/B и панель A/B,
      микшер/мастер-метр, Markup-меню (пункты сцен на месте), Settings (`Common_Settings` не
      содержит mastering), `--open-project`/`--export-regions`/`--tracks`/`--measure`/`--verify`
      работают как раньше; хоткеи не конфликтуют (`M`/`T` и т.д. не заняты).

---

## 10. Открытые вопросы и дефолты (вопросы к `cpp-audio-dev`)

| # | Вопрос | Дефолт (если не решено иначе) |
|---|---|---|
| 1 | **CLI:** `--true-peak <x>` на сессии, где `normaliseByLUFS=false`: включать ли `normaliseByLUFS=true`? И `--normalise-lufs` — включает `normaliseByLUFS=true`? | **Да, оба флага включают соответствующий режим**: `--normalise-lufs <x>` → `normaliseByLUFS=true`, target=x; `--true-peak <x>` → `limitTruePeak=true`, ceiling=x **и** `normaliseByLUFS=true` (потолок без LUFS-режима инертен; так прежнее поведение CLI на дефолтной сессии сохраняется полностью). Если `cpp-audio-dev` считает иначе — зафиксировать в `USAGE` и здесь, но флаги не должны «молча ничего не делать» |
| 2 | **CLI-база:** берёт ли `--export-session`/`--export-regions` targets открытой сессии всегда (если свойство есть) или только с `--open-project`? | **Всегда, когда есть Edit с `rrsMasteringTargets`** (в т.ч. `--export-session` после `--open-project`); без сессии/свойства — `defaultMastering()`. Проверить все CLI-пути (§6 `main.cpp`) |
| 3 | **Undo для настроек:** одна undo-транзакция на `setMasteringTargets` (как сцены региона) или не-undo-настройка (как `countIn`/автосейв)? | **Одна undo-транзакция + `save()`** (настройка сессии, видимая в отчёте; undo возвращает прежние targets). `no-change` — без транзакции |
| 4 | **`limitTruePeak` в plain:** хранить как есть (галка видна, disabled) или принудительно `false` при `normaliseByLUFS=false`? | **Хранить как есть** (выбор потолка не теряется при возврате нормализации); в plain движок потолок не применяет, отчёт пишет сохранённый bool; UI объясняет `Mst_PlainRenderHint`. Если ревью потребует «отчёт = фактически применённое», писать `limitTruePeak=false` при `normaliseByLUFS=false` в отчёте — решить с ревьюером |
| 5 | **Поле `dither` в свойстве:** писать `false` в JSON или не писать вовсе? | **Писать `false`** (5 ключей, 1:1 со структурой); при чтении игнорировать и всегда возвращать `false` |
| 6 | **Имя JSON-ключа нормализации:** `normaliseByLUFS` (как поле структуры) или `shouldNormaliseByLUFS` (как в `targets` отчёта)? | **`normaliseByLUFS`** в свойстве; отчёт не менять (`shouldNormaliseByLUFS` — существующий контракт P4-1/P4-2) |
| 7 | **Точка входа в тулбаре:** отдельная кнопка или пункт в существующем меню (`mixFileButton`)? | **Отдельная icon-only кнопка `sliders-horizontal` после `Stems`** + пункт в `MarkerListPanel::showExportMenu`; проверить `layoutActionRow` на 1100×820 (если добавляет ряд — сказать владельцу) |
| 8 | **Дефолтный параметр `beginWavExport(..., mastering = defaultMastering())`:** убирать или оставить? | **Убрать дефолт** (передавать `session.getMasteringTargets()` явно из `exportSession`/`exportRegion`), чтобы GUI не мог молча уехать в дефолт; если уберётся больно — оставить, но все GUI-вызовы явные |
| 9 | **Десятичный разделитель:** принимать ли `,` в редакторах (RU-клавиатура)? | **Да, принимать `,`** как алиас `.` при разборе; показ всегда с `.` (`formatMasteringValue`, ASCII) |
| 10 | **Статус после `OK`:** нужен ли отдельный статус для `limitTruePeak=false`? | **Да** — `Mst_SavedNoCeilingStatus` (иначе статус врёт «ceiling -1.0», хотя потолок выключен) |
| 11 | **Модальность/владелец диалога:** `DialogWindow::LaunchOptions` (как `TrackSelectDialog`) допустим без `enterModalState`? | **Да** (`launchAsync`, `escapeKeyTriggersCloseButton=true`, `resizable=false`), как `TrackSelectDialog`/`ConcertRecordDialog`; открытие guarded `!anyExportBusy() && getEdit()!=nullptr` |
| 12 | **`MarkerListPanel::exportRegion`** получает targets через `Session&` (панель уже держит `Session&`) — без нового колбэка; `onOpenMasteringSettings` — только чтобы открыть диалог | Подтвердить; если у панели нет доступа к `session.getMasteringTargets()` в нужном месте — пробросить через тот же колбэк-провайдер |
