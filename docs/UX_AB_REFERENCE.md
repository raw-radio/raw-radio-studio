# P4-3c — Reference A/B: панель эталона, переключатель и дельты. UX-спека

> **Статус (2026-12-24): реализована и доставлена — P4-3c merge `922a110`** (ветка
> `feat/p4-3c-ab-ui` от `main` `cd0da4f`: `6de5706` + фиксы ревью `c4384e9`, `9996aad`, `c5bd920`;
> 16 файлов, +4 053/−6; новые `src/ui/AbReferenceUiModel.h`, `src/ui/ReferenceAbPanel.{h,cpp}`;
> ревью `changes requested` ×3 → `approve with comments` на `c5bd920`; гейт ASan на `c5bd920`
> 12/12 `503.35 s` на 105; unit 267 / 189 349, targeted 104 / 8 740). Ядро reference A/B
> доставлено в `main`: модель — P4-3a (`d94d6c8`), плагин/стриминг/Session API/замер/отчёт —
> P4-3b (`bf40b03`). **Ручная приёмка `[4-3c]` — pending у владельца** (§9 перенесён в
> [`MANUAL_TEST_P4.md`](MANUAL_TEST_P4.md) §8); в установленную `f52f156` не входит.
> Контракт — [`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.13.2 (**FR-AB-1…5**, точность — **NFR-MM-5**),
> статус — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.6 (R6-6/R6-8), [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md)
> §7.28 (ранее §7.27), ручной чек-лист — [`MANUAL_TEST_P4.md`](MANUAL_TEST_P4.md) §8 `[4-3c]`
> (ядро — §7 `[4-3b]`), звук —
> [`MIXING_GUIDE.md`](MIXING_GUIDE.md) §8.5. Образец структуры/бюджетов — [`UX_AUTOMATION.md`](UX_AUTOMATION.md)
> §5.1–5.3, [`UX_FX_WINDOW.md`](UX_FX_WINDOW.md).
> **Скоуп:** `raw-radio-studio` (десктоп, JUCE 9.0.3 + Tracktion 3.5.0, C++20), новый компонент
> `ReferenceAbPanel` (компактный бар) + чистая модель `AbReferenceUiModel.h` + каталог строк EN/RU.
> **Язык UI-строк (P0.5):** EN — дословно ASCII-строки таблиц ниже; RU — в
> `src/ui/UiTranslationsRu.cpp` (единственный allowlist кириллицы), доступ через `tr(TextKey)`.
> Ошибки движка `src/studio` (Session/loader) в RU-интерфейсе остаются **EN** (P0.5b) — это
> осознанное ограничение v1. В вайрфреймах — EN-строки; пояснения — по-русски.

---

## 0. Принципы и что НЕ входит

1. **A/B — это прослушивание и сравнение, не «догонялка цели»** (FR-AB-5). Панель только
   показывает измеренные значения и дельты; никаких авто-EQ/авто-лимитера/подгонки под эталон,
   никакой «целевой» окраски дельт (зелёный/красный) в v1. Matched gain — attenuation-only
   (`<= 0 dB`), применяется **Session/плагином**, не UI.
2. **Эталон read-only и транзиентен** (FR-AB-1/FR-AB-4). UI не копирует файл, не пишет в проект
   и не хранит A/B-состояние: после `open`/`New`/`Close` панель снова пустая, режим `MIX`,
   сравнения нет. Единственный «след» в настройках приложения — каталог последнего файлового
   диалога (`LastDirectoryStore::Kind::reference`), это не состояние A/B.
3. **Один жест = один вызов Session API.** Клик `MIX`/`REF` → `setAbMonitorMode`/`toggleAbReference`;
   `Measure` → `startAbMeasurement`; `Cancel` → `cancelAbMeasurement`; `Clear` → `clearAbReference`;
   загрузка → `loadAbReference`; `Load default` → `findDefaultAbReference` + `loadAbReference`.
   Своей параллельной копии comparison/monitor mode панель не держит — читает Session.
4. **Не ломать раскладку.** Панель — **отдельный компактный бар 56 px** в правой колонке
   **над** нижней панелью (Mixer/Inputs). Внутрь `MixerPanel` (220 px) бар не встраивается:
   бюджет мастер-стрипа исчерпан (45 px read-out + 25 px ход фейдера — см. unit-тест
   `masterFaderTravel == 25`). Высоты `MixerPanel::preferredHeight = 220`, `headerHeight = 22`,
   пресеты дорожек 56/72/96, компактные стрипы и `laneIndexAtY` не меняются. Бар забирает 56 + 6 px
   у области аранжировки (при минимальном окне 1100×820 остаётся ~300 px, ≥ 80 px гарантируется
   условием показа).
5. **Замер владеет Edit** (Edit lock P4-3b). Пока `isEditLockedByAbMeasurement()` истинно,
   `MainComponent::anyExportBusy()` уже блокирует транспорт/правки/сохранение/панели; в самой
   панели A/B disabled **всё, кроме `Cancel`**. Панель **не** добавляется в
   `editlock::lockedPanels` (их 7, unit-тест это фиксирует) и **не** гасится через
   `setEnabled(false)` на время собственного замера — иначе недоступен `Cancel`. На время
   *чужих* экспортов (session/stems/region) панель полностью инертна (`setExportBusy`).
6. **Никакого аудио-кода в UI.** Панель только читает состояние и вызывает Session на message
   thread; плагин `rrsAbReference`/кроссфейд/замер — в `src/studio`, не здесь.
7. **Ошибки — в строку статуса и в строку 2 панели.** Текст ошибки Session/движка — EN как есть;
   локализуется только префикс/подпись (`Ab_Failed`/`Ab_LoadFailed`). Строка статуса —
   существующий копируемый `statusLabel` (ошибки можно копировать в баг-репорт).
8. **A/B не появляется в live-записи концерта.** В concert recording session
   (`Session::isConcertRecordingSession()` — нижняя панель = Inputs/Tracks, вкладки скрыты) бар
   скрыт: это студийно-сведение-инструмент (R6), не запись дубля.

**Что НЕ входит в P4-3c (v1):**

- персистентность A/B (путь эталона, MIX/REF, comparison, scope, дельты) — ни в проект, ни в
  `notes.json`, ни в настройки, ни в сцены/рецепт;
- автоматическое измерение при загрузке/смене span/правках мастера; «устаревание» сравнения
  (кроме сброса при загрузке нового эталона/новой сессии) — пользователь жмёт `Measure`;
- произвольный диапазон замера (start/end-редактор), выбор региона из списка маркеров, авто-loop
  замера; только «весь сеанс» / «выделение на линейке» (см. §1.4);
- `ab`-блок в `*.report.json` из GUI: отчёт пишет `"ab"` только при явно переданном валидном
  `AbReportSnapshot` (`WavExportRange::abReport`); GUI v1 его не передаёт (сравнение — в панели).
  Проводка snapshot в экспорт — отдельный follow-up; ручной замер и панель — v1;
- авто-подгонка/нормализация по эталону, target coloring, история замеров, несколько эталонов
  одновременно, drag-and-drop файла в панель, загрузка не-WAV;
- перевод ошибок движка `src/studio` на RU (P0.5b), Windows-сборка/проверка (POSIX-ветка);
- ручная проверка click-free на живом устройстве — обязательна, но выполняется на этапе приёмки
  (`[4-3c]`, §9), а не автотестом.

---

## 1. Раскладка и геометрия

### 1.1 Размещение

**Решение: отдельный горизонтальный бар `ReferenceAbPanel` высотой `56 px`** (`abrefui::panelHeight`),
во всю ширину правой рабочей колонки, **непосредственно над нижней панелью (Mixer / Inputs)**,
под аранжировкой.

```
MainComponent (правая колонка, ширина W ≥ 708 px при окне ≥ 1100 px)
┌ вкладки Mixer | Inputs (26 px) ────────────────────────────────────────────────────────┐
│                                                                                        │
│  аранжировка: линейка + selection label + дорожки (≥ 80 px резерва)                     │
│                                                                                        │
├ ReferenceAbPanel (56 px) ◄── новый бар, НАД нижней панелью ─────────────────────────────┤
│ [A/B] [master] ref-master-2026-12-18.wav        [Session][Selection] [MIX][REF] …       │
│ Reference -13.6 LUFS / -1.9 dBTP   Mix -13.4 LUFS / -1.5 dBTP   Span 0:00.0 - 3:30.5   │
│ Mix - Reference: +0.2 LUFS  +0.4 dBTP   Matched gain -0.2 dB     48 kHz / 2 ch / …     │
├ MixerPanel (220 px) / InputsTracksPanel — БЕЗ ИЗМЕНЕНИЙ ───────────────────────────────┤
│ action row …                                                                           │
│ statusLabel (22 px)                                                                    │
└────────────────────────────────────────────────────────────────────────────────────────┘
```

**Порядок в `MainComponent::resized()` (после вкладок и размещения нижней панели, до `auto middle = bottom;`):**

```cpp
const bool abBarVisible = ! concertMode
                          && session.getEdit() != nullptr
                          && (session.getNumAudioTracks() > 0 || session.hasAbReference())
                          && bottom.getHeight() >= abrefui::panelHeight + 6 + 80;
referencePanel.setVisible (abBarVisible);
if (abBarVisible)
{
    bottom.removeFromBottom (6);                                  // зазор до нижней панели
    referencePanel.setBounds (bottom.removeFromBottom (abrefui::panelHeight));
}
```

- Бар виден и при свёрнутом микшере (22 px заголовок), и на вкладке Inputs (не-концертная сессия):
  он не часть `MixerPanel`, а самостоятельный элемент правой колонки.
- Скрыт: нет открытой сессии; нет аудиотреков и нет эталона; concert recording session; высота
  не позволяет оставить аранжировке ≥ 80 px.
- Ширины: правая колонка ≥ **708 px** при минимальном окне 1100×820 (сайдбар
  `effectiveMaxWidth(1100) = 360`), внутренняя ширина бара ≥ **684 px** (`reduced(10, …)`).
  Все бюджеты §5.3 посчитаны на 684 px.
- Бар **не** перекрывает/не сдвигает `MixerPanel` (220 px) и его заголовок (22 px), не трогает
  `laneContentX`, `gutterWidth`, `uniformLaneHeight`, пресеты 56/72/96, `laneIndexAtY`.
- `refreshTransportUi()` вызывает `referencePanel.setExportBusy(exportInProgress || stemsInProgress
  || regionExportInProgress)`; `referencePanel.onStatus = [this](msg, isErr){ showStatus(msg, isErr); };`
  `referencePanel.onLoadDefault` / `referencePanel.onChooseFile` → методы `MainComponent`
  (владение `LastDirectoryStore` и асинхронным `FileChooser` — как у остальных диалогов).

**Почему не внутри `MixerPanel`:** мастер-стрип — 56–84 px, в нём уже 5 строк метра (`45 px`),
`AUTO`-бейдж (14), панорама (18), потолок/лимитер (14), кнопки (20), fader-travel ровно 25 px
(unit-тест). Встраивание бара в 220 px сломало бы проверенный бюджет; подъём
`MixerPanel::preferredHeight` изменил бы «существующую высоту» микшера. Отдельный бар над
панелью — минимальное вмешательство.

### 1.2 Геометрия и токены

| Элемент | Значение |
|---|---|
| Высота бара `panelHeight` | **56 px** (3 строки: `22 + 14 + 14` + padding `3/3`) |
| Внутренние отступы | `reduced(10, 3)` → контент `W×50`, строки: row1 `y+3..y+25` (22), row2 `y+25..y+39` (14), row3 `y+39..y+53` (14) |
| Фон бара | `brand::bgPanel`, `fillRoundedRectangle(…, 8.0f)` (как `MixerPanel`), без рамки; прогресс-подчёркивание клипуется скруглением |
| Чипы-контролы | высота **22 px**, радиус **4 px**, шрифт `brand::uiSemiBold(10)`, ширина = `ceil(textWidth) + 16` (мин. 36 px для toggle-сегментов), gap внутри сегмента **2 px**, между группами **8 px**, `Measure↔Clear` **4 px**, `Load default↔WAV...` **4 px** |
| Бейдж `A/B` | высота 18 px (по центру row1), радиус 4, `uiSemiBold(10)`, ширина `max(30, textWidth+12)` |
| Чип источника | высота 18 px, радиус 4, `uiSemiBold(9)`, ширина `textWidth + 12` (≈ 28–45 px) |
| Имя файла | `brand::uiMedium(11)`, `textPrimary`, одна строка, обрезка с `…` (JUCE ellipsis), flex-ширина; tooltip `Ab_ProvTip` |
| Row 2/3 числа | `brand::monoRegular(10)`; подсказки/статусы — `brand::uiRegular(10)`; meta справа — `brand::monoRegular(9)` (или `uiRegular(10)`) `textTertiary` |
| Прогресс-подчёркивание | 2 px по нижнему краю бара (`y+54..y+56`), трек `bgTertiary`, заполнение `brand::accent` × progress, только в measuring |
| Токены цвета | активный чип: `accentMuted` фон + `accent` рамка + `textPrimary`; обычный: `bgTertiary` + `border` + `textSecondary`; hover: `borderHover` (+ `textPrimary`); pressed: `bgElevated`; disabled: `bgTertiary` + `border` + `textDisabled`; ошибка: `errorText`; Cancel: `record @18%` фон + `record` рамка + `recordHover` текст (hover `record @30%`) |
| Горизонтальные зазоры row1 | слева: `badge 30` —6— `source` —6— `name` (flex, min 48, ellipsis) —≥8— `controls` (справа) |
| Справа row1 (порядок) | `[Session][Selection]` —8— `[MIX][REF]` —8— `[Measure]`/`[Cancel]` —4— `[Clear]` —8— `[Load default]` —4— `[WAV...]` |
| Пустое состояние | слева только `[A/B]`; справа только `[Load default] [Choose WAV...]` (toggle/scope/measure/clear скрыты) |
| Row 2 | одна строка на всю ширину, обрезка `…`; при ошибке — `errorText`; tooltip — полный текст |
| Row 3 | слева `Ab_DeltasLine` (при валидном сравнении) или пусто; справа-прижато `Ab_Meta` (если эталон валиден/загружен); при нехватке ширины meta скрывается первой (tooltip `Ab_ProvTip` остаётся на блоке provenance) |
| Hit-зоны | совпадают с нарисованными rect'ами (`AbPanelLayout`), зазор ≥ 2 px между чипами; высота hit ≥ 22 px; курсор `pointingHandCursor` над enabled-чипом; `setWantsKeyboardFocus(false)` + `setMouseClickGrabsKeyboardFocus(false)` (клик по бару не крадёт клавиатуру у аранжировки) |
| Обновление | собственный `Timer` 15 Гц (прогресс/`isEditLockedByAbMeasurement`/`getAbMonitorMode`) + `ChangeListener` на `Session`; `paint()` без дискового I/O, форматированные строки кэшируются при sync |

Проверенные ширины (шрифты из `assets/fonts`, 10 pt): `MIX` 19.2, `REF` 18.5, `Measure` 42.2,
`Clear` 25.7, `Load default` 60.4, `WAV...` 31.9, `Session` 38.2, `Selection` 45.1; RU: `МИКС` 30.8,
`ЭТАЛОН` 42.7, `Замерить` 49.2, `Убрать` 35.7, `Эталон cm` ≈ 52, `WAV...` 31.9, `Сеанс` 31.1,
`Регион` 35.2. Сумма правого кластера: EN ≈ **451 px**, RU ≈ **475 px**; слева фикс. 87–90 px →
имени файла остаётся **≥ 110 px** даже в RU на минимальной ширине (684 px).

### 1.3 Overflow-правила (никогда не наложение)

1. Имя файла сжимается (ellipsis) первой; при ширине < 48 px — скрывается (остаются бейдж, чип
   источника; tooltip `Ab_ProvTip` — на бейдже/источнике).
2. Row 2: если строка не помещается — ellipsis вправо (полный текст в tooltip и, для ошибок, в
   строке статуса).
3. Row 3: при нехватке ширины скрывается правый `Ab_Meta` (provenance остаётся в tooltip
   `Ab_ProvTip`); строка дельт не сокращается по сегментам. В рабочем диапазоне (контент ≥ 684 px,
   фактические ~528 px EN / ~525 px RU) не срабатывает ничего; при экстремально узком контенте
   (< 360 px, вне рабочего диапазона окна) строка дельт рисуется одной строкой с ellipsis вправо
   (tooltip `Ab_DeltasTip` остаётся пояснением).
4. Чипы никогда не «половинные»: при нехватке места скрывается группа scope целиком (её
   дублирует span в row 2/3), затем — текст load-кнопок → иконки; в рабочих размерах (≥ 684 px)
   не срабатывает ни один из этих тиров (unit-тест на 684 px).

### 1.4 Span (диапазон замера): семантика по умолчанию

- **Span = `[startSeconds, endSeconds]`**; передаётся в `Session::startAbMeasurement(start, end, …)`.
- Два варианта: **`Session`** (весь сеанс: `0 .. session.getEdit()->getLength().inSeconds()`) и
  **`Selection`** (выделение на линейке: `session.hasSelection()` →
  `getSelectionStartSeconds()/getSelectionEndSeconds()` — Shift-протяжка по линейке, существующий
  FR-EXP-2; маркер-регионы Markup в v1 не используются).
- **Дефолт:** если выделение есть — активен `Selection`; если нет — `Session`. Модель:
  `pinned` (optional) сбрасывается при загрузке/смене эталона, новой сессии и `Clear`;
  `effectiveScope(hasSelection, pinned) = hasSelection ? pinned.value_or(Selection) : Session`;
  если `pinned == Selection` и выделение исчезло — эффективный scope становится `Session` и
  `pinned` очищается. Клик по чипу `Session`/`Selection` пинует выбор (в пределах панели; не
  персистится).
- Чип `Selection` disabled при `!session.hasSelection()` (tooltip `Ab_ScopeTip` объясняет
  Shift-протяжку). Оба чипа disabled во время замера/экспорта.
- **Отображаемый span результата** берётся из `comparison.evaluated.startSeconds/endSeconds`
  (Session), а не из текущего селектора; подпись scope (`Session`/`Selection`) — из UI-состояния
  на момент успешного замера (`comparisonScope`; Session не возвращает label в comparison, а
  `getAbReportSnapshot` кладёт label из переданного range). Если после замера пользователь
  сменил scope/выделение — старый результат остаётся с **своим** span/scope до следующего
  `Measure` (не пересчитывается, не «перерисовывается» под новый span).
- Ошибки диапазона (нулевая длина сессии, пустой диапазон, запись идёт, master muted/automation)
  возвращает `startAbMeasurement` (false + `error`) — панель показывает `Ab_Failed{error}` в
  строке 2 и в строке статуса (EN-текст движка).

---

## 2. Контролы

Все контролы — **painted-чипы** внутри `ReferenceAbPanel` (как чипы заголовка `MixerPanel` /
заголовка лейна), без `juce::Button`; hit-test и tooltip — по `abrefui::layout(...)`.

| Контрол | Вид / размер | Enabled когда | Действие | Тултип / строка |
|---|---|---|---|---|
| Бейдж `A/B` | pill 30×18, `uiSemiBold(10)`; пусто — `bgTertiary/border/textSecondary`; эталон — `accentMuted/accent/textPrimary`; ошибка загрузки — `record@22%/record/recordHover` | — (индикация + hover-зона tooltip) | — | `Ab_Badge` / `Ab_BadgeTip` |
| Чип источника | pill 18 px, `uiSemiBold(9)`, `bgTertiary/border/textSecondary`; текст `master` / `mix` / `WAV` | показывается при загруженном эталоне (в т.ч. load error) | — (hover-зона provenance) | `Ab_SourceMaster` / `Ab_SourceMix` / `Ab_SourceUser`; tooltip `Ab_ProvTip` |
| Имя файла (provenance) | `uiMedium(11)`, ellipsis | — | hover-зона tooltip | `Ab_ProvTip` (полный путь + дата UTC + read-only) |
| Scope `[Session][Selection]` | 2 чипа-сегмента (gap 2), активный — accent-стиль | `hasReference && !measuring && !exportBusy`; `Selection` дополнительно `session.hasSelection()` | `scopeSession` / `scopeSelection` — пин scope (не запускает замер) | `Ab_ScopeSession` / `Ab_ScopeSelection`; tooltip `Ab_ScopeTip` |
| Переключатель `[MIX][REF]` | 2 чипа-сегмента; активный сторона = `session.getAbMonitorMode()`; `REF` неактивен, если нет эталона | `hasReference && !measuring && !exportBusy` | `MIX` → `session.setAbMonitorMode(mix)`; `REF` → `…reference`; переключение — жест, звук/кроссфейд делает плагин; UI только вызывает Session и перерисовывает | `Ab_ToggleMix` / `Ab_ToggleRef`; tooltip `Ab_ToggleTip` |
| `Measure` | чип 22 px, `uiSemiBold(10)` | `hasReference && !loadError && !measuring && !exportBusy && edit != null` | `startAbMeasurement(start, end, error, done)` по эффективному scope; до вызова — запомнить span+scope; `false` → `Ab_Failed`; `true` → measuring | `Ab_Measure`; tooltip `Ab_MeasureTip` |
| `Cancel` (на месте `Measure` во время замера) | красный чип `record@18%`/`record`/`recordHover`, текст `Common_Cancel` | только measuring/cancelling (пока `isEditLockedByAbMeasurement()`), disabled после первого клика («cancelling») | `cancelRequested = true; session.cancelAbMeasurement();` → строка 2 `Ab_Cancelling`; `done` завершает состояние | `Common_Cancel`; tooltip `Ab_CancelTip` |
| `Clear` | нейтральный чип | `hasReference || loadError` (в т.ч. `!hasAbReference()` при ошибке загрузки) `&& !measuring && !exportBusy` | `session.clearAbReference()`; сброс локальных `pinned`/`comparisonScope`/ошибок; статус `Ab_ClearedStatus` | `Ab_Clear`; tooltip `Ab_ClearTip` |
| `Load default` | нейтральный чип; в пустом состоянии — текстовая кнопка | `hasReference==false || loadError` ИЛИ всегда? — **всегда при `!measuring && !exportBusy`** (заменить эталон), но только если `session.isConcertSession() && session.getStudioProject() != nullptr` | `onLoadDefault()` → `MainComponent`: root = `getStudioProject()->getRoot()`; `ab_reference::findDefaultAbReference(root, &source, &err)`; при ошибке — `Ab_LoadFailed` (статус + `showLoadError`); успех → `loadAbReference(file, err, source)`; успех → `Ab_LoadedStatus` | `Ab_LoadDefault`; tooltip `Ab_LoadDefaultTip` (disabled — `Ab_NoProjectTip`) |
| `WAV...` / `Choose WAV...` | нейтральный чип; в пустом состоянии текст `Ab_ChooseEmpty`, при загруженном — `Ab_Choose` | `!measuring && !exportBusy` | `onChooseFile()` → `MainComponent`: `FileChooser` (openMode, `canSelectFiles`, filter `*.wav`, title `Ab_ChooseTitle`, старт — `lastDirectories->getDirectory(Kind::reference, fallback)`); результат → `rememberFile(Kind::reference, file)` → `loadAbReference(file, err, userFile)` | `Ab_Choose` / `Ab_ChooseEmpty`; tooltip `Ab_ChooseTip` |
| Горячая клавиша `T` | — | `session.hasAbReference() && !anyExportBusy() && transportHotkeysAllowed` (не в writable-тексте, не в piano roll, не в embedded-редакторе плагина) | `session.toggleAbReference()` (MIX↔REF); без референса — `return false` (не потреблять); с auto-repeat guard | отражено в `Ab_ToggleTip` |

**Тултипы при disabled:** если контрол выключен из-за **чужого** экспорта/рендера — tooltip
`Fx_BusyText` («Offline render in progress - editing locked»); если из-за замера — tooltip
контрола остаётся его обычным (кроме `Cancel`, который активен); если `Load default` недоступен
без cm-сессии — `Ab_NoProjectTip`. Для `Selection` без выделения — `Ab_ScopeTip`.

**Клавиатура/фокус:** своих фокус-ловушек нет; `Space/R/A` и прочие глобальные хоткеи работают
как раньше (клик по бару не забирает фокус). `T` обрабатывается в `MainComponent::keyPressed`
**после** раннего `if (anyExportBusy()) return false;` (как транспортные хоткеи) и под
`hotkeys::gates(Focus, pianoRoll).transport`; `Esc` замер не отменяет (ранний return при lock) —
отмена только кнопкой `Cancel`.

---

## 3. Состояния и потоки

### 3.1 Матрица состояний (по `Session` + локальный UI)

Состояние панели выводится из:
`edit = session.getEdit()`, `loaded = session.hasAbReference()`,
`info = session.getAbReferenceInfo()`, `comparison = session.getAbComparison()`,
`locked = session.isEditLockedByAbMeasurement()`, `measuring = locked && !cancelRequested`,
`cancelRequested` (локально), `exportBusy` (из `MainComponent`: `exportInProgress ||
stemsInProgress || regionExportInProgress`), `loadError` (`info.error` непустой ИЛИ локальный
текст из `showLoadError`).

| Состояние | Условие | Row 1 | Row 2 | Row 3 | Прогресс |
|---|---|---|---|---|---|
| `empty` | `!loaded && !loadError && !locked` | `[A/B]` + `[Load default] [Choose WAV...]` | `Ab_EmptyHint` (`textTertiary`) | пусто | нет |
| `loadError` (без пригодного эталона) | `loadError && !loaded` (loader fail: `info.error` непусто; или локальная ошибка загрузки при `!loaded`) | бейдж в error-цвете, `[source?] [name?]`; controls: `Load default`, `Choose WAV...`, `Clear` | `Ab_LoadFailed{error}` (`errorText`, ellipsis; tooltip — полный) | meta, если `info` валиден | нет |
| `loaded` (не замерено) | `loaded && !comparison.valid && !locked` | badge accent, source, name; scope, MIX/REF, Measure, Clear, Load default, WAV | `Ab_NotMeasured` | meta справа | нет |
| `measuring` | `locked && !cancelRequested` | всё disabled (dim), вместо Measure — `Cancel` (record-стиль) | `Ab_Measuring{start,end,scope,pct}` | meta (dim) | 2 px accent-underlined по `getAbMeasurementProgress()` |
| `cancelling` | `locked && cancelRequested` | всё disabled, `Cancel` disabled | `Ab_Cancelling` | meta (dim) | заморожено/последнее значение |
| `measured` | `loaded && comparison.valid && !locked` | как `loaded`; `MIX`/`REF` активная сторона = `getAbMonitorMode()` | `Ab_MeasuredLine{ref,mix,span,scope}` | `Ab_DeltasLine` слева + meta справа; tooltip row3 — `Ab_DeltasTip` | нет |
| `measured + error` | `loaded && сравнение валидно, но последний замер/загрузка дали ошибку` (последняя валидная comparison сохраняется Session) | как `loaded` | `Ab_Failed{error}` / `Ab_LoadFailed{error}` (`errorText`) | дельты последнего валидного сравнения (не скрывать) + meta | нет |
| `exportBusy` (наложение) | `exportBusy && !locked` | все контролы dim/inert (tooltip `Fx_BusyText`), значения видны | последняя строка состояния/результата (dim) | как было (dim) | нет |
| `hidden` | нет edit / нет треков и нет эталона / concert mode / не хватает высоты | — | — | — | — |

**Приоритет:** `locked` (measuring/cancelling) > `exportBusy` > `loadError` > `empty/loaded/measured`.
Если `loaded == true`, но попытка загрузить **другой** файл не удалась (`loadError` непустой, старый
эталон цел) — панель остаётся в обычном состоянии `loaded`/`measured` со всеми контролами, а
row 2 показывает `Ab_LoadFailed{error}` (вместо строки результата/`Ab_NotMeasured`); `Clear`
сбрасывает и эталон, и ошибку.
В `exportBusy` во время замера быть не может (замер сам блокирует экспорт через `anyExportBusy()`,
а чужие экспорты не стартуют поверх замера). После чужого экспорта Session делает
`stopAbForRender()` → `getAbMonitorMode() == mix`, эталон остаётся загруженным; панель при
следующем sync покажет `MIX` (Reference после экспорта не восстанавливается — контракт P4-3b).

### 3.2 Загрузка эталона

**`Load default` (MainComponent):**
1. `root = session.getStudioProject()->getRoot()` (только при `session.isConcertSession()`;
   иначе кнопка disabled с `Ab_NoProjectTip`).
2. `ab_reference::findDefaultAbReference(root, &source, &error)` (read-only: `master/*.wav` → fallback
   `mix/*.wav`, свежий по mtime; файл не открывается на запись/не копируется).
3. Ошибка/пусто → `referencePanel.showLoadError(error)` + `showStatus(tr(Ab_LoadFailed, {{"error", error}}), true)`.
4. Файл найден → `session.loadAbReference(file, error, source)`.
   - `true` → `referencePanel.showLoadError({})`, `showStatus(tr(Ab_LoadedStatus, {{"name", file.getFileName()}}))`;
     Session сбрасывает comparison и ставит монитор в `mix` → панель `loaded`, `MIX`.
   - `false` → `showLoadError(error)` + статус-ошибка `Ab_LoadFailed{error}` (например, «master chain is
     full…» или нечитаемый WAV). Предыдущий эталон/сравнение не меняются (Session валидирует до
     мутаций/cancel).

**`WAV...` / `Choose WAV...` (MainComponent):** тот же `loadAbReference(file, error, userFile)`,
`FileChooser` — open, только файлы, `*.wav`, старт из `Kind::reference` (fallback — папка
`session.getEditFile()`, иначе домашняя), после выбора — `rememberFile`. Отмена диалога — тихо.

**Loader failure (поздний отказ):** после успешной загрузки потоковый загрузчик плагина может
упасть (`hasReferenceLoadError()`): `hasAbReference()` становится `false`, а
`getAbReferenceInfo().error` — непустой (сообщение Session с путём). Панель не считает это
`empty`: переходит в `loadError` (бейдж error-цвет, row 2 `Ab_LoadFailed{error}`), доступны
`Clear`, `Load default`, `Choose WAV...`. `Clear` возвращает `empty`.

**Новый эталон** (поверх загруженного): `comparison` сбрасывается Session; локальные
`comparisonScope`, `pinned`, `loadError` сбрасываются панелью; `MIX`.

**Смена/закрытие сессии:** `Session` обнуляет A/B-состояние (P4-3b); панель сбрасывает
`pinned/loadError/comparisonScope/measuring*` по `session.getSessionSerial()`; `Clear`/`New`/`Open`
→ `empty`.

### 3.3 Замер

1. Пользователь жмёт `Measure` (enabled по §2).
2. UI определяет `scope = effectiveScope(session.hasSelection(), pinned)`;
   `start/end`: `Selection` → `getSelectionStartSeconds()/getSelectionEndSeconds()`; `Session` →
   `0 .. session.getEdit()->getLength().inSeconds()`.
3. `session.startAbMeasurement(start, end, error, done)`:
   - `false` → `error` (EN движка: «No reference is loaded.», «The master is muted: unmute it
     before an A/B measurement.», «Disable master volume/pan automation before an A/B
     measurement.», «The evaluation range is invalid…», «…outside the session.», «An A/B
     measurement is already running.» и т.п.) → row 2 `Ab_Failed{error}`, статус-ошибка
     `Ab_Failed{error}`; `comparison` не меняется; Edit не блокируется.
   - `true` → `measuring`: `locked` (Session держит `abMeasurement`), `pendingStart/End/Scope`
     запоминаются, `cancelRequested = false`; `MainComponent::refreshTransportUi()` (вызывается
     по таймеру/change) видит `anyExportBusy()` = true и гасит транспорт/правки/панели; панель
     остаётся активной только для `Cancel`.
4. Прогресс: Timer панели 15 Гц читает `session.getAbMeasurementProgress()` (0..1, clamp) и
   рисует строку `Ab_Measuring{…, pct}` + подчёркивание. Стадии Session не отдаёт — одна строка.
5. `Cancel`: `cancelRequested = true; session.cancelAbMeasurement();` → строка `Ab_Cancelling`;
   `Cancel` disabled (повторный клик не нужен); ждём `done`.
6. `done(ok, err)` приходит на message thread (`callAsync`, в конце `postFinish`; к этому моменту
   Session уже снял `abMeasurement`, восстановил offline-изоляцию/транспорт/метр):
   - `ok == true` → `comparison = session.getAbComparison()` (валидна), `comparisonScope =
     pendingScope`; статус `Ab_MeasuredStatus{dLufs,dTp,gain}` (формуляры `formatAb*`);
     `cancelRequested=false`; локальная ошибка очищается; панель → `measured`.
   - `ok == false && err == "Cancelled"` → статус `Ab_CancelledStatus` (не ошибка, не красным);
     `cancelRequested=false`; предыдущее валидное сравнение (если было) остаётся.
   - `ok == false` (иное) → row 2 `Ab_Failed{err}` (ошибка), статус-ошибка `Ab_Failed{err}`;
     предыдущее сравнение остаётся (row 3 — последние дельты); `cancelRequested=false`.
   Классификация — чистая функция `abrefui::classifyMeasurementDone(ok, err)` (аналог
   `RegionExportOutcomeUi`: `ok` важнее флага отмены; `"Cancelled"` — точное совпадение).
7. Во время lock панель не вызывает мутирующих Session-методов, кроме `cancelAbMeasurement`;
   остальные чипы инертны (клики игнорируются, hover-курсора нет).

### 3.4 Переключение MIX/REF и горячая клавиша

- Клик `MIX`/`REF` → `session.setAbMonitorMode(mode)`; при `false` (нет эталона/плагина) — ничего
  не менять (чип disabled). После вызова панель перерисовывает активный сегмент из
  `session.getAbMonitorMode()` (не из локальной переменной).
- `T` (в `MainComponent::keyPressed`): при `session.hasAbReference()` и `!anyExportBusy()` и
  `transportHotkeysAllowed` и без модификаторов → `session.toggleAbReference()`, затем
  `referencePanel.syncFromSession()`; auto-repeat guard (`isRepeat`). Без эталона — `return false`.
- Во время `measuring`/`cancelling`/`exportBusy` — переключение недоступно (чипы disabled, `T`
  не проходит ранний `anyExportBusy()` guard).

### 3.5 Formatting значений (чистые хелперы `AbReferenceUiModel.h`)

| Что | Как | Пример |
|---|---|---|
| Измеренные LUFS/TP эталона/микса | `mastermeter::formatLufs(float(value), true)` / `formatTruePeak(float(value), true)` (одна цифра после точки; согласовано с мастер-метром) | `-13.6`, `-1.9`; `-inf` при digital silence |
| ΔLUFS / ΔTP / matched gain | **готовые** формуляры ядра: `ab_reference::formatAbDeltaLufs`, `formatAbDeltaTruePeak`, `formatAbMatchedGain` (ASCII, 1 знак, знак для ненулевого, `0.0 LUFS`, `-- LUFS` при non-finite) | `+0.2 LUFS`, `+0.4 dBTP`, `-0.2 dB` |
| Span-время | `formatAbSpanTime(sec)`: `m:ss.s` (`0:00.0`, `3:30.5`), при ≥ 1 ч — `h:mm:ss.s` (`1:02:03.0`); отрицательное → `0:00.0` | `0:00.0 - 3:30.5` |
| Частота | `formatAbRateKhz(rate)`: целое → `48`, `96`; иначе 1 знак (`44.1`, `88.2`) | `48` в `Ab_Meta` |
| Дата | `formatAbUtcShort(info.modifiedUtc)` из ISO-строки `YYYY-MM-DDTHH:MM:SSZ` → `YYYY-MM-DD HH:MM` (для `Ab_Meta`; `UTC` — в шаблоне ключа); неожиданный формат → первые 16 символов/как есть | `2026-12-18 21:41` |
| Дельты: смысл | `Δ = mix − reference`; matched gain `<= 0 dB` (attenuation-only) | `Mix - Reference: +0.2 LUFS +0.4 dBTP Matched gain -0.2 dB` |

Значения сравнения читаются **только** из `session.getAbComparison()` (`valid`, `mixMeasured`,
`referenceMeasured`, `deltaLufs`, `deltaTruePeakDb`, `matchedGainDb`, `evaluated`).
`getAbReferenceInfo().measured` после замера Session не заполняет (всегда default/invalid) — см.
§10, вопрос 1.

### 3.6 Синхронизация с `Session` и `MainComponent`

- Панель подписывается на `Session` (`ChangeListener`) и имеет `Timer` 15 Гц; `syncFromSession()`
  читает константные геттеры и обновляет кэш строк/раскладки/repaint только при изменении
  видимых данных. `loadError`: `info.error` (непустой) ИЛИ локальный `loadErrorText`;
  локальный очищается при успешной загрузке/`Clear`/новой сессии.
- `MainComponent` владеет: файловым диалогом (`FileChooser` + `LastDirectoryStore`), вызовом
  `findDefaultAbReference`/`loadAbReference` (load-ошибки → `referencePanel.showLoadError` +
  `showStatus`), `setExportBusy(...)`, горячей клавишей `T`.
- `ReferenceAbPanel` владеет: отображением, `scope`/`pinned`, `cancelRequested`, вызовом
  `setAbMonitorMode`/`startAbMeasurement`/`cancelAbMeasurement`/`clearAbReference`, статусами
  замера/очистки через `onStatus(msg, isError)`.
- `Session` остаётся источником истины для `hasAbReference`, `getAbReferenceInfo`,
  `getAbMonitorMode`, `getAbComparison`, `isEditLockedByAbMeasurement`,
  `getAbMeasurementProgress`, `hasSelection`/границ выделения.

---

## 4. Вайрфреймы

Ширина — правая колонка (мин. 684 px контента); в вайрфреймах — EN-строки; RU-пример — (G).

**(A) Пусто (`empty`):**
```
┌ ReferenceAbPanel 56 px ──────────────────────────────────────────────────────────────────────────┐
│ [A/B]                                                     [Load default]  [Choose WAV...]      │ 22
│ No reference loaded - load the cm project master or choose a WAV.                              │ 14
│                                                                                              │ 14
└──────────────────────────────────────────────────────────────────────────────────────────────┘
```
`Load default` disabled (серый) при `!isConcertSession()`, tooltip `Ab_NoProjectTip`.

**(B) Эталон загружен, ещё не замерено (`loaded`):**
```
│ [A/B] [master] ref-master-2026-12-18.wav     [Session][Selection] [MIX][REF] [Measure] [Clear] [Load default] [WAV...] │ 22
│ Not measured yet (press Measure)                                                               │ 14
│                                             48 kHz / 2 ch / 3:30.5 / 2026-12-18 21:41 UTC      │ 14
```
`REF`-чип enabled, но не активен (активен `MIX`).

**(C) Идёт замер (`measuring`, 45%):**
```
│ [A/B] [master] ref-master-2026-12-18.wav     (scope/toggle/clear/load — dim)        [Cancel]   │ 22
│ Measuring 0:00.0 - 3:30.5 (Session)... 45%                                                    │ 14
│                                             48 kHz / 2 ch / 3:30.5 / 2026-12-18 21:41 UTC (dim)│ 14
│ ▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░ 2 px accent │
└──────────────────────────────────────────────────────────────────────────────────────────────┘
```
После клика `Cancel` — row 2: `Cancelling...`, `Cancel` dim; прогресс-полоса замирает.

**(D) Сравнение готово (`measured`):**
```
│ [A/B] [master] ref-master-2026-12-18.wav     [Session][Selection] [MIX][REF] [Measure] [Clear] [Load default] [WAV...] │ 22
│ Reference -13.6 LUFS / -1.9 dBTP   Mix -13.4 LUFS / -1.5 dBTP   Span 0:00.0 - 3:30.5 (Session) │ 14
│ Mix - Reference:  +0.2 LUFS  +0.4 dBTP   Matched gain -0.2 dB   48 kHz / 2 ch / 3:30.5 / 2026-12-18 21:41 UTC │ 14
```
`REF`-чип акцентирован, если пользователь слушает эталон; Δ — нейтральным `textPrimary` (без
зелёного/красного). Tooltip row 3 — `Ab_DeltasTip`; tooltip row 2 — полный текст строки.

**(E) Ошибка замера (например, мастер замьючен):**
```
│ [A/B] [master] ref-master-2026-12-18.wav     [Session][Selection] [MIX][REF] [Measure] [Clear] [Load default] [WAV...] │ 22
│ A/B measurement failed: The master is muted: unmute it before an A/B measurement.   (errorText)│ 14
│ Mix - Reference:  +0.2 LUFS  +0.4 dBTP   Matched gain -0.2 dB   48 kHz / 2 ch / 3:30.5 / …  UTC │ 14
```
Предыдущее валидное сравнение (если было) остаётся в row 3; row 2 показывает новую ошибку.

**(F) Чужой экспорт/рендер (`exportBusy`):**
```
│ [A/B] [master] ref-master-2026-12-18.wav     (все контролы dim, tooltip: Fx_BusyText)          │ 22
│ Reference -13.4 … (dim)                                                                        │ 14
│ Mix - Reference: … (dim)                                                                       │ 14
```
После окончания экспорта эталон остаётся, режим — `MIX` (Session `stopAbForRender()`), значения
сохраняются.

**(G) RU-интерфейс (`measured`):**
```
│ [A/B] [мастер] ref-master-2026-12-18.wav     [Сеанс][Регион] [МИКС][ЭТАЛОН] [Замерить] [Убрать] [Эталон cm] [WAV...] │ 22
│ Эталон -13.6 LUFS / -1.9 dBTP   Микс -13.4 LUFS / -1.5 dBTP   Диапазон 0:00.0 - 3:30.5 (Сеанс) │ 14
│ Микс - эталон:  +0.2 LUFS  +0.4 dBTP   Подстройка -0.2 dB   48 kHz / 2 кан. / 3:30.5 / 2026-12-18 21:41 UTC │ 14
```
Ширина строки 2 ≈ 564 px, строки 3 ≈ 525 px — укладывается в 684 px (unit-тест).

---

## 5. Строки EN/RU

### 5.1 Новые ключи (`Ab_*`, каталог `TextKey` / `RRS_UI_TEXT_KEYS`)

> EN — ASCII (только `-`, `'`, `"`, `...`; никаких `…`, `—`, `→`, `Δ`). RU — в
> `UiTranslationsRu.cpp` (ASCII + кириллица U+0400–U+04FF, без типографских знаков). Ошибки
> движка `src/studio` остаются EN. Плейсхолдеры: `{rate}`, `{ch}`, `{dur}`, `{date}`, `{name}`,
> `{path}`, `{refLufs}`, `{refTp}`, `{mixLufs}`, `{mixTp}`, `{start}`, `{end}`, `{scope}`,
> `{dLufs}`, `{dTp}`, `{gain}`, `{pct}`, `{error}`. Единицы `LUFS`/`dBTP`/`dB`/`kHz` — в шаблонах
> ключей (не отдельные технические литералы в `drawText`).

| # | Ключ | EN | RU | Где / бюджет |
|---|---|---|---|---|
| 1 | `Ab_Badge` | `A/B` | `A/B` | бейдж бара, `uiSemiBold(10)`, pill ≥ 30×18 |
| 2 | `Ab_BadgeTip` | `Reference A/B: listening only, never rendered or saved` | `Эталон A/B: только прослушивание, не рендерится` | тултип бейджа (≤ 360 px @12) |
| 3 | `Ab_SourceMaster` | `master` | `мастер` | чип источника, `uiSemiBold(9)`, pill ≤ 46 px |
| 4 | `Ab_SourceMix` | `mix` | `микс` | чип источника |
| 5 | `Ab_SourceUser` | `WAV` | `WAV` | чип источника (пользовательский WAV) |
| 6 | `Ab_LoadDefault` | `Load default` | `Эталон cm` | чип load-default (в пустом состоянии — текстовая кнопка) |
| 7 | `Ab_LoadDefaultTip` | `Load cm master: master/*.wav, else mix/*.wav (read-only)` | `Эталон cm: master/*.wav, иначе mix/*.wav (только чтение)` | тултип (≤ 360 px) |
| 8 | `Ab_NoProjectTip` | `Open a concert-master session to load the default reference` | `Эталон cm: откройте сессию concert-master` | тултип disabled `Load default` (≤ 360) |
| 9 | `Ab_Choose` | `WAV...` | `WAV...` | чип выбора файла (эталон загружен) |
| 10 | `Ab_ChooseEmpty` | `Choose WAV...` | `Выбрать WAV...` | чип выбора файла (пустое состояние) |
| 11 | `Ab_ChooseTip` | `Choose a reference WAV (read-only, never copied)` | `Выбрать WAV-эталон (только чтение, не копируется)` | тултип (≤ 360) |
| 12 | `Ab_ChooseTitle` | `Choose reference WAV` | `Выбрать WAV-эталон` | заголовок `FileChooser` |
| 13 | `Ab_ScopeSession` | `Session` | `Сеанс` | чип scope, чип ≤ 55 px EN / 48 RU |
| 14 | `Ab_ScopeSelection` | `Selection` | `Регион` | чип scope, ≤ 62 px EN / 52 RU (disabled без выделения) |
| 15 | `Ab_ScopeTip` | `Span: whole session or the timeline selection (Shift-drag)` | `Диапазон: сеанс или выделение линейки (Shift-протяжка)` | тултип scope (≤ 360) |
| 16 | `Ab_ToggleMix` | `MIX` | `МИКС` | сегмент toggle, чип ≥ 36 px, `uiSemiBold(10)` |
| 17 | `Ab_ToggleRef` | `REF` | `ЭТАЛОН` | сегмент toggle, чип ≤ 59 px RU |
| 18 | `Ab_ToggleTip` | `Hear MIX or REF (short crossfade). T toggles.` | `Слушать MIX или REF (кроссфейд). Клавиша T.` | тултип toggle (≤ 360) |
| 19 | `Ab_Measure` | `Measure` | `Замерить` | чип (≤ 59 EN / 66 RU) |
| 20 | `Ab_MeasureTip` | `Measure mix and reference over the span (background)` | `Замерить микс и эталон на диапазоне (в фоне)` | тултип (≤ 360) |
| 21 | `Ab_CancelTip` | `Cancel the A/B measurement` | `Отменить замер A/B` | тултип `Cancel` (текст кнопки — `Common_Cancel`) |
| 22 | `Ab_Clear` | `Clear` | `Убрать` | чип (≤ 42 EN / 52 RU) |
| 23 | `Ab_ClearTip` | `Unload the reference (not saved with the session)` | `Убрать эталон (не сохраняется в сессии)` | тултип (≤ 360) |
| 24 | `Ab_EmptyHint` | `No reference loaded - load the cm project master or choose a WAV.` | `Эталон не загружен - загрузите мастер cm или выберите WAV.` | row 2, `uiRegular(10)`, ≤ 600 px (факт. ~320) |
| 25 | `Ab_NotMeasured` | `Not measured yet (press Measure)` | `Ещё не замерено (нажмите "Замерить")` | row 2, `uiRegular(10)` |
| 26 | `Ab_Meta` | `{rate} kHz / {ch} ch / {dur} / {date} UTC` | `{rate} кГц / {ch} кан. / {dur} / {date} UTC` | row 3 справа, `monoRegular(9/10)`, ≤ 240 px |
| 27 | `Ab_MeasuredLine` | `Reference {refLufs} LUFS / {refTp} dBTP   Mix {mixLufs} LUFS / {mixTp} dBTP   Span {start} - {end} ({scope})` | `Эталон {refLufs} LUFS / {refTp} dBTP   Микс {mixLufs} LUFS / {mixTp} dBTP   Диапазон {start} - {end} ({scope})` | row 2, `monoRegular(10)`, ≤ 600 px (факт. ~564) |
| 28 | `Ab_DeltasLine` | `Mix - Reference:  {dLufs}  {dTp}   Matched gain {gain}` | `Микс - эталон:  {dLufs}  {dTp}   Подстройка {gain}` | row 3 слева, `monoRegular(10)`, ≤ 360 px (факт. ~300) |
| 29 | `Ab_DeltasTip` | `Deltas are mix minus reference; matched gain <= 0 dB only.` | `Разница = микс минус эталон; подстройка только <= 0 dB.` | тултип row 3 (≤ 360) |
| 30 | `Ab_Measuring` | `Measuring {start} - {end} ({scope})... {pct}%` | `Замер {start} - {end} ({scope})... {pct}%` | row 2, `monoRegular(10)`, ≤ 320 px |
| 31 | `Ab_Cancelling` | `Cancelling...` | `Отмена...` | row 2, `uiRegular(10)` |
| 32 | `Ab_Failed` | `A/B measurement failed: {error}` | `Ошибка замера A/B: {error}` | row 2 (`errorText`, ellipsis) + статус-ошибка; `{error}` — EN движка |
| 33 | `Ab_LoadFailed` | `Reference error: {error}` | `Ошибка эталона: {error}` | row 2 / статус-ошибка (load/default/loader failure); `{error}` — EN движка |
| 34 | `Ab_LoadedStatus` | `Reference: {name}` | `Эталон: {name}` | статус после загрузки |
| 35 | `Ab_ClearedStatus` | `Reference cleared` | `Эталон убран` | статус после `Clear` |
| 36 | `Ab_MeasuredStatus` | `A/B measured: {dLufs}, {dTp}, matched gain {gain}` | `Замер A/B: {dLufs}, {dTp}, подстройка {gain}` | статус после успешного замера |
| 37 | `Ab_CancelledStatus` | `A/B measurement cancelled.` | `Замер A/B отменён.` | статус после отмены (не ошибка) |
| 38 | `Ab_ProvTip` | `{path}\n{date} UTC - read-only (never copied or rendered)` | `{path}\n{date} UTC - только чтение (не копируется)` | тултип provenance-блока (2 строки; вторая ≤ 360 px) |

Итого **38 новых ключей** `Ab_*`. В коде до P4-3c ключей `Ab_*` нет (`grep 'X(Ab_' src/ui/UiText.h`
пуст).

### 5.2 Переиспользуются (не дублировать)

| Ключ | EN / RU | Где в P4-3c |
|---|---|---|
| `Common_Cancel` | `Cancel` / `Отмена` | текст кнопки `Cancel` (на месте `Measure` во время замера) |
| `Fx_BusyText` | `Offline render in progress - editing locked` / `Идёт офлайн-рендер - редактирование заблокировано` | тултип disabled-контролов при чужом экспорте/рендере |
| `Master_MeterIntegrated` / `Master_MeterTruePeak` / `Master_MeterUnavailable` / `Master_MeterMinusInf` | `LUFS-I` / `TP` / `--.-` / `-inf` | не дублируются: числа измерений форматируются `mastermeter::formatLufs/formatTruePeak` (одна цифра; `--.-`/`-inf` для невалидных, хотя в валидном comparison они валидны) |
| `Main_ExportCancelled` и пр. | — | не используются (это экспорт, не замер A/B); у замера свои `Ab_CancelledStatus`/`Ab_Cancelling` |

Проверено: ключей `Common_Cancel`, `Common_Close`, `Common_Remove`, `Common_Reset`, `Main_Export*`,
`Master_*`, `Mixer_*` достаточно для переиспользования; дублей `Ab_*` нет.

### 5.3 Бюджеты вёрстки (дополнить unit-тест «RU strings stay within fixed-slot budgets»)

Контент бара ≥ **684 px** (правая колонка 708 − 2×12). Шрифты — `assets/fonts` (`BrandFonts`):
- **Чипы row 1** (`uiSemiBold(10)`, ширина = `textWidth + 16`, высота 22):
  - toggle: EN `MIX` 35 / `REF` 35 (мин 36), RU `МИКС` 47 / `ЭТАЛОН` 59; группа ≤ 72 EN / 108 RU;
  - scope: EN `Session` 55 / `Selection` 62, RU `Сеанс` 47 / `Регион` 52; группа ≤ 119 EN / 102 RU;
  - `Measure` ≤ 59 EN / 66 RU; `Clear` ≤ 42 EN / 52 RU; `Load default` ≤ 77 EN / RU `Эталон cm` ≤ 68;
    `WAV...` ≤ 48; `Choose WAV...` ≤ 88 EN / 94 RU (пустое состояние, контролов меньше);
    `Cancel` ≤ 50 EN / 55 RU.
  - Сумма правого кластера (загруженный эталон, idle): EN ≤ 451 px, RU ≤ 470 px → имя файла ≥ 120 px
    на 684 px.
- **Бейдж/источник:** `A/B` ≤ 30 px (`textWidth+12` ≥ 30); `master` ≤ 42 / `мастер` ≤ 45 / `mix` ≤ 28 /
  `микс` ≤ 35 / `WAV` ≤ 33.
- **Row 2:** `Ab_EmptyHint` ≤ 600; `Ab_NotMeasured` ≤ 300 (`textWidth(uiRegular(10))`); `Ab_Measuring`
  при sample `0:00.0 - 3:30.5` и `45%` ≤ 320; `Ab_MeasuredLine` с sample
  `-13.6 / -1.9 / -13.4 / -1.5 / 0:00.0 - 3:30.5` ≤ 620 (факт. 564; RU 564); при 1 ч span
  (`1:02:03.0`) — ≤ 640 и допускается ellipsis.
- **Row 3:** `Ab_DeltasLine` с sample `+0.2 LUFS`, `+0.4 dBTP`, `-0.2 dB` ≤ 360 (факт. 300 EN / 289 RU);
  `Ab_Meta` с `48 kHz / 2 ch / 3:30.5 / 2026-12-18 21:41 UTC` ≤ 240 (факт. 216 EN / 224 RU).
  `deltas + gap(12) + meta ≤ 684` (факт. ~528 EN / ~525 RU).
- **Тултипы** (`uiRegular(12)`): все ≤ 360 px по ширине (вторая строка `Ab_ProvTip` ≤ 360; первая —
  путь, не бюджетируется).
- **Статус-строка:** высота 22 px (`uiRegular(12)`), как сейчас; `Ab_MeasuredStatus`/`Ab_Failed` не
  бюджетируются по ширине (строка скроллируемая/копируемая).
- **Гарды:** `python3 tools/check_ui_ascii.py src --i18n` → `ui-ascii: OK` / `ui-i18n: OK` (EN — ASCII;
  RU только в `UiTranslationsRu.cpp`; никаких «сырых» строк в UI-вызовах).
- **Unit-тесты (дополнить `tests/test_studio.cpp`):** `abrefui::layout` при 684 px в состояниях
  `empty/loaded/measured/measuring` (EN+RU) — rect'ы внутри бара, не пересекаются, в порядке;
  `effectiveScope`/сброс `pinned`; `classifyMeasurementDone`; форматтеры `formatAbDuration`,
  `formatAbSpanTime`, `formatAbRateKhz`, `formatAbUtcShort`; сборка строк через `formatAbDeltaLufs`/
  `formatAbDeltaTruePeak`/`formatAbMatchedGain` (включая `0.0`/`--`); бюджеты §5.3; `LastDirectoryStore::Kind::reference`
  не пересекается с другими kind.

---

## 6. Ориентир по файлам (для `cpp-audio-dev`, без реализации)

| Файл | Что меняется | Зачем |
|---|---|---|
| `src/ui/AbReferenceUiModel.h` (**новый, pure**, без Tracktion/окна) | Константы (`panelHeight = 56`, `row1Height = 22`, `row2/3 = 14`, `padX = 10`, `padY = 3`, `chipHeight = 22`, `chipPad = 16`, `badgeWidth = 30`, `progressHeight = 2`); `enum class AbPanelAction { none, loadDefault, chooseFile, scopeSession, scopeSelection, toggleMix, toggleRef, measure, cancel, clear }`; `struct AbPanelState { bool hasEdit; bool concertMode; bool hasReference; bool loadError; bool exportBusy; bool selectionAvailable; AbSource source; AbMonitorMode mode; bool comparisonValid; bool measuring; bool cancelRequested; float progress; bool defaultAvailable; ... }`; `struct AbPanelLayout` (rect'ы чипов, provenance, row2/3, `progressRect`); `layout(bounds, state, strings)` (использует `tr()`/бренд-шрифты для ширин); `hitTest`/`actionEnabled`/`tooltipKey`; `classifyMeasurementDone(ok, err)`; `effectiveScope(hasSelection, pinned)`; `formatAbSpanTime`, `formatAbDuration`, `formatAbRateKhz`, `formatAbUtcShort`; сборщики строк `measuredLine(...)`, `deltasLine(...)`, `metaLine(...)`, `measuringLine(...)` | вся логика/геометрия/форматирование без GUI — unit-тестируется (как `MasterMeterModel.h`/`AutomationLaneLayout.h`) |
| `src/ui/ReferenceAbPanel.{h,cpp}` (**новый**) | `class ReferenceAbPanel final : public juce::Component, public juce::TooltipClient, private juce::ChangeListener, private juce::Timer`; `static constexpr int preferredHeight = 56;`; `paint`, `resized`, `mouseDown/mouseMove/mouseExit`, `getTooltip`; `setExportBusy(bool)`, `showLoadError(const juce::String&)`, `syncFromSession()`; callbacks `onStatus(msg, isError)`, `onLoadDefault()`, `onChooseFile()`; локальное состояние `pinned`, `cancelRequested`, `comparisonScope`, `pending{start,end,scope}`, `loadErrorText`, `lastSessionSerial`; Timer 15 Гц + `ChangeListener` | компактный бар; painted-чипы; прогресс-подчёркивание; Cancel во время lock |
| `src/ui/MainComponent.{h,cpp}` | член `ReferenceAbPanel referencePanel { session };` + `addAndMakeVisible`; раскладка в `resized()` (§1.1, до `auto middle = bottom;`); `referencePanel.setVisible(...)`; в конструкторе — callbacks: `onStatus → showStatus`, `onLoadDefault → loadDefaultAbReference()`, `onChooseFile → chooseAbReference()`; методы `loadDefaultAbReference()`, `chooseAbReference()`, `loadAbReferenceFrom(file, source)` (FileChooser/LastDirectoryStore/ошибки → `referencePanel.showLoadError` + `showStatus`); `refreshTransportUi()` → `referencePanel.setExportBusy(exportInProgress \|\| stemsInProgress \|\| regionExportInProgress)`; `keyPressed`: `T` под `transportHotkeysAllowed`, после `anyExportBusy()` guard, с `isRepeat`; комментарий у `anyExportBusy()`/`lockedPanels`: панель — владелец lock'а и не гасится целиком | интеграция |
| `src/ui/EditActionLock.h` | **только комментарий**: `ReferenceAbPanel` намеренно не в `lockedPanels` (иначе `Cancel` недоступен во время замера); список остаётся 7, unit-тест не меняется | инвариант lock'а |
| `src/studio/LastDirectoryStore.{h,cpp}` | `Kind::reference` → ключ `"lastDir.reference"` (по образцу `mixFile`) | диалог выбора WAV не затирает `lastDir.import`/`export`/проекты |
| `src/ui/UiText.h`, `src/ui/UiText.cpp`, `src/ui/UiTranslationsRu.cpp` | 38 ключей `Ab_*` (§5.1): EN-таблица + RU-таблица | i18n P0.5 |
| `tests/test_studio.cpp` | unit-тесты `AbReferenceUiModel` (§5.3), бюджеты RU строк, `LastDirectoryStore::reference` | гейт без GUI |
| `src/studio/Session.{h,cpp}`, `AbReference*`, `AbReferencePlugin*` | **без изменений** для v1. Опциональный follow-up: заполнять `AbReferenceInfo.measured` после замера (см. §10.1) | ядро уже доставлено |

**Контракт вызовов (`Session`):**
- `bool hasAbReference() const`;
- `AbReferenceInfo getAbReferenceInfo() const` (`file`, `source`, `modifiedUtc`, `sampleRate`,
  `channels`, `durationSeconds`, `error`; `measured` — не заполняется);
- `bool setAbMonitorMode(AbMonitorMode)`, `AbMonitorMode getAbMonitorMode() const`,
  `bool toggleAbReference()`;
- `AbComparison getAbComparison() const` (`valid`, `mixMeasured`, `referenceMeasured`,
  `deltaLufs`, `deltaTruePeakDb`, `matchedGainDb`, `evaluated{startSeconds,endSeconds,label}`);
- `bool startAbMeasurement(double start, double end, juce::String& error,
  std::function<void(bool ok, const juce::String& err)> done)`;
- `void cancelAbMeasurement()`; `bool isEditLockedByAbMeasurement() const`;
  `float getAbMeasurementProgress() const`;
- `bool loadAbReference(const juce::File&, juce::String& error, AbSource = userFile)`;
  `void clearAbReference()`;
- `ab_reference::findDefaultAbReference(const juce::File& cmProjectRoot, AbSource* outSource,
  juce::String* outError)` — из `src/studio/AbReference.h` (`AbReferenceUiModel.h` без Tracktion,
  может включать `studio/AbReference.h` для формирующих функций `formatAb*` или только для типов;
  форматтеры `formatAb*` — чистые, без GUI);
- `Session::getStudioProject()`, `StudioProject::getRoot()` (корень cm-проекта для default);
  `Session::isConcertSession()`, `Session::getSessionSerial()`, `Session::hasSelection()`,
  `getSelectionStartSeconds()/EndSeconds()`, `getEdit()->getLength().inSeconds()`.

**Не трогать:** `MixerPanel.{h,cpp}` (геометрия стрипов/220 px/заголовок), `MixerLayout.h`,
`MasterMeterModel.h`, `TrackLaneLayout.h`, `AutomationLaneLayout.h`, `EditActionLock.h` (список
`lockedPanels`), `RenderReport`/`WavExport`/`RegionExport`, `AbReference*`/`AbReferencePlugin*`.

---

## 7. Критерии приёмки (UX)

| # | Критерий | FR |
|---|---|---|
| 1 | Бар `ReferenceAbPanel` (56 px) виден над нижней панелью в студийной сессии с ≥ 1 аудиотреком; скрыт в concert recording session, без треков/без edit и при нехватке высоты (< 56+6+80); `MixerPanel` 220/22, ход фейдера мастера 25 px, пресеты 56/72/96 и `laneIndexAtY` не изменены | раскладка, FR-AB-1 |
| 2 | Пустое состояние: `[A/B]` + `[Load default] [Choose WAV...]`, row 2 `Ab_EmptyHint`; `Load default` disabled вне concert-master сессии с `Ab_NoProjectTip`; после `Clear` — снова пусто и `MIX` | FR-AB-1 |
| 3 | `Load default` берёт `<cm-project>/master/*.wav` → fallback `mix/*.wav` (read-only, без копий/записи в проект); `Choose WAV...` — диалог `*.wav` с `Kind::reference`; provenance виден: источник (`master`/`mix`/`WAV`), имя файла, `Ab_Meta` (rate/ch/dur/date UTC); тултип `Ab_ProvTip` — полный путь/дата/read-only | FR-AB-1 |
| 4 | Ошибки загрузки (`findDefaultAbReference`/`loadAbReference`/loader failure `info.error`) показаны: row 2 `Ab_LoadFailed{error}` (errorText) + строка статуса; loader failure не выглядит как `empty` (доступны `Clear`/`Load default`/`Choose WAV...`); ошибки движка EN | FR-AB-1 |
| 5 | `MIX`/`REF` (клик/`T`) переключает только монитор (`setAbMonitorMode`/`toggleAbReference`), активный сегмент = `getAbMonitorMode()`; disabled без эталона/во время замера/экспорта; `T` не срабатывает в текстовом поле, piano roll, embedded-редакторе, при `anyExportBusy()`; switch без щелчка и в той же музыкальной позиции (ручная проверка на устройстве) | FR-AB-2 |
| 6 | Замер: `Measure` по эффективному scope (`Selection` если выделение есть, иначе `Session`; pinned-выбор; `Selection` disabled без выделения; сброс pinned при смене эталона/сессии); row 2 `Ab_Measuring{span,scope,pct}` + прогресс-подчёркивание (15 Гц); в measuring/cancelling активен только `Cancel`, `Cancel` → `Ab_Cancelling` → `Ab_CancelledStatus` (не ошибка), повторный клик невозможен; Edit lock (транспорт/правки/сохранение/панели) и его снятие — через существующий `anyExportBusy()` | FR-AB-3 |
| 7 | Результат: `Ab_MeasuredLine` (измеренные эталон и микс, span/scope из `comparison.evaluated` + запомненный scope) и `Ab_DeltasLine` (`Mix - Reference:` через `formatAbDeltaLufs/formatAbDeltaTruePeak` + `formatAbMatchedGain`; matched gain ≤ 0 dB); значения — из `getAbComparison()`, не из `getAbReferenceInfo().measured`; после смены scope/выделения старый результат сохраняет свой span; ошибка замера показывает row 2 `Ab_Failed{error}` + статус-ошибку, последнее валидное сравнение в row 3 не стирается; новый эталон/сессия сбрасывают comparison | FR-AB-3, FR-AB-5 |
| 8 | Отказы до мутаций (`masterMuted` → «The master is muted…», master vol/pan automation → «Disable master volume/pan automation…», запись/режим ≠ read, пустой/вне сессии диапазон, нет эталона) показываются как `Ab_Failed{error}`; никаких undo/правок; звук/сессия не изменены | FR-AB-3, FR-AB-4 |
| 9 | Изоляция/транзиентность: эталон не попадает в рендер/стемы/рецепт/сцены/`notes`/`masterChain`; после open/reopen/New — пусто и `MIX`; A/B-состояние не пишется в проект/настройки (кроме `lastDir.reference`); `exportBusy` (session/region/stems) — все A/B-контролы инертны (tooltip `Fx_BusyText`), значения видны; после экспорта эталон остаётся, режим `MIX` | FR-AB-4 |
| 10 | Нейтральные дельты: нет target-окрашивания/предупреждений «не в цели», нет авто-подгонки/авто-EQ/авто-лимитера; matched gain применяет Session/плагин (attenuation-only); UI только отображает | FR-AB-5 |
| 11 | Раскладка: на окне 1100×820 (правая колонка 708, контент 684) в EN и RU все чипы/строки влезают без наложений; имя файла обрезается `…`; row 3 при нехватке скрывает meta первой; hit-зоны = нарисованные rect'ы, высота ≥ 22 px; клик не крадёт клавиатурный фокус | раскладка |
| 12 | i18n: 38 новых ключей `Ab_*` (§5.1) в EN (ASCII) и RU (`UiTranslationsRu.cpp`); существующие не переименованы/не задублированы (`Common_Cancel`, `Fx_BusyText`, `Master_*` переиспользованы); бюджеты §5.3 проходят; `check_ui_ascii --i18n` OK | P0.5 |
| 13 | `editlock::lockedPanels` по-прежнему 7 (unit-тест зелёный); панель не в списке и не гасится через `setEnabled(false)` во время собственного замера — `Cancel` кликабелен; при чужих экспортах панель инертна через `setExportBusy` | FR-AB-4 / lock |
| 14 | Ручной чек-лист §9 (`[4-3c]`) пройден на сборке из `main` после P4-3c; click-free и NFR-MM-5 (±0.3 LU / TP ≤ потолка эталона) — на реальном устройстве/сессии `lissa-day-041226`; GUI-визуал — ручной, чистая логика/бюджеты — unit (политика студии); Windows-ветка не проверялась (POSIX) | приёмка |

---

## 8. Ограничения v1 и известные лимиты (не баги приёмки)

- A/B-состояние **не персистится** нигде: ни путь эталона, ни `MIX/REF`, ни comparison, ни scope,
  ни `pinned`; `lastDir.reference` — только каталог файлового диалога.
- Ошибки `Session`/движка в RU-интерфейсе остаются **EN** (P0.5b): строка 2/статус показывают
  локализованный префикс (`Ab_Failed`/`Ab_LoadFailed`) + EN-текст.
- Span — только «весь сеанс» или выделение на линейке (Shift-протяжка); произвольный диапазон,
  выбор маркер-региона из списка, loop-замер — вне v1. `Session::startAbMeasurement` сам
  клампит конец по длине Edit; UI показывает то, что вернуло сравнение.
- `AbReferenceInfo.measured` не заполняется после замера; эталонные LUFS/TP берутся из
  `getAbComparison().referenceMeasured` (валидная comparison). До первого успешного замера
  эталонные значения не показываются (row 2 — `Ab_NotMeasured`).
- Нет индикации «сравнение устарело» при правках мастера/транспорта после замера: comparison
  живёт до нового замера/нового эталона/новой сессии (Session не версионирует сравнение);
  пользователь жмёт `Measure` заново.
- Нейтральные дельты: никакой подсветки относительно ±0.3 LU / потолка — NFR-MM-5 проверяется
  приёмкой/ручным чек-листом, а не цветом в UI (FR-AB-5).
- `ab`-блок в `*.report.json` из GUI не пишется (нужен явный `AbReportSnapshot` в
  `WavExportRange::abReport`; GUI v1 его не передаёт). Ручной замер в панели отчёт не создаёт.
- `T` — глобальная клавиша только при `!anyExportBusy()`, без модификаторов, вне текстовых полей,
  piano roll и embedded-редактора плагина; во время замера/экспорта отмена/переключение — только
  мышью (`Esc` замер не отменяет).
- `Load default` и `Choose WAV...` вызываются на message thread; `findDefaultAbReference` делает
  read-only листинг `master/`/`mix/` + чтение заголовков WAV (быстро, но не в фоне); выбор файла —
  асинхронный `FileChooser`.
- Нет drag-and-drop файла в бар, нет загрузки не-WAV, нет нескольких эталонов/истории.
- Бар скрыт в concert recording session (live-запись дубля) и при отсутствии аудиотреков.
- Максимальная ширина/минимальная: правый столбец ≥ 708 px при окне ≥ 1100×820; при экстремально
  узком окне (вне рабочего диапазона) срабатывают overflow-правила §1.3; Windows-сборка не
  проверялась (POSIX).

---

## 9. Ручные проверки (перенесены в `MANUAL_TEST_P4.md` §8 `[4-3c]`)

> Чек-лист перенесён в [`MANUAL_TEST_P4.md`](MANUAL_TEST_P4.md) §8 (`[4-3c]`) при доставке P4-3c
> (`922a110`); ниже — исходный текст спеки для сверки. Сборка — из `main` `922a110`+ (в
> установленную `f52f156` A/B UI не входит). Работать на **копиях** в `$TMPDIR/raw-radio-p4/`
> (как §«Безопасность» в `MANUAL_TEST_P4.md`); оригиналы `~/concerts/*` не трогать; перед
> проверкой сохранить копию `raw-radio-studio.settings`.

- [ ] `[4-3c]` **Бар и раскладка:** открыть студийную сессию с ≥ 1 треком — над микшером появился
      бар 56 px (`A/B`, provenance/контролы/строки). Микшер 220 px, мастер-стрип (LUFS-I/S/M/TP/LRA,
      фейдер), компактные стрипы, пресеты высоты дорожек и линейка не изменились. В concert
      recording session (live-дубль) и в сессии без треков бар скрыт. Окно 1100×820: ничего не
      наложено/не обрезано, длинное имя файла — с `…`; растяните окно — бар тянется.
- [ ] `[4-3c]` **Пустое состояние / default:** новая сессия — `[A/B]`, row 2 `No reference loaded…`,
      `[Load default] [Choose WAV...]`. В обычной `.tracktionedit`-сессии `Load default` серый с
      тултипом `Open a concert-master session…`. Открыть cm-проект (`Open concert session` с
      копией `lissa-day-041226`/`concert-2026-12-12`) → `Load default` берёт свежий
      `master/*.wav` (или `mix/*.wav`, если `master/` пуст); чип источника `master`/`mix`, имя,
      `48 kHz / 2 ch / <длительность> / <дата> UTC`; статус `Reference: <name>`. Проверить:
      в `<cm-project>` не появилось копий, `master/`/`mix/` не изменены (mtime/содержимое).
- [ ] `[4-3c]` **Выбор WAV / ошибки загрузки:** `WAV...`/`Choose WAV...` открывает диалог с
      фильтром `*.wav` в каталоге последнего выбора (`lastDir.reference`); выбрать валидный WAV —
      чип `WAV`, provenance обновился, сравнение сброшено, режим `MIX`. Выбрать битый/пустой
      файл — row 2 и статус `Reference error: …` (EN-причина), старая сессия не сломана;
      `Clear` возвращает пустое состояние. Удалить/переименовать загруженный эталон и нажать
      воспроизведение/подождать — loader failure: бейдж красный, row 2 с путём, `Clear`/`Load
      default`/`WAV...` работают. Полная мастер-цепь (13+ пользовательских плагинов): загрузка
      отказывает с EN-сообщением `master chain is full…` в статусе.
- [ ] `[4-3c]` **MIX/REF без щелчка:** при играющем транспорте переключать `MIX`↔`REF` кликом и
      клавишей `T` — тот же музыкальный момент, без щелчка/разрыва (наушники/мониторы; ручная
      проверка на реальном устройстве); при `REF` активный сегмент `REF`; вернуться в `MIX`.
      Проверить: `T` не срабатывает при фокусе в поле переименования/поиска, в piano roll, в
      редакторе плагина; без загруженного эталона `T` ничего не делает. Если предыдущий экспорт
      завершился — режим после него `MIX` (эталон остаётся загружен).
- [ ] `[4-3c]` **Span по умолчанию:** без выделения активен `Session` (row 2/3 — диапазон всего
      сеанса); Shift-протяжка по линейке → активен `Selection`, чип `Session` можно нажать и
      закрепить; снять выделение — активен `Session`; `Selection` серый без выделения. Замер на
      выделении даёт span = выделению; после смены выделения старый результат показывает свой
      прежний span/scope до нового `Measure`.
- [ ] `[4-3c]` **Замер (happy path):** `Measure` → row 2 `Measuring … N%`, подчёркивание растёт;
      `Cancel` активен, остальные чипы серые; на время замера транспорт/правки/сохранение/панели
      недоступны (как при экспорте). По завершении: row 2 `Reference … LUFS / … dBTP   Mix … LUFS /
      … dBTP   Span … (scope)`, row 3 `Mix - Reference: … LUFS … dBTP   Matched gain … dB` (gain
      ≤ 0), статус `A/B measured: …`; сравнить с мастер-метром/отчётом/независимым замером:
      в пределах ±0.3 LU и TP ≤ потолка эталона (NFR-MM-5 на реальной сессии). Проверить
      отсутствие временных `raw-radio-studio-ab-*.wav` в `$TMPDIR` после завершения и отсутствие
      файлов в `studio/Renders/`.
- [ ] `[4-3c]` **Отмена замера:** во время замера нажать `Cancel` → `Cancelling...` → статус
      `A/B measurement cancelled.` (не ошибка), Edit разблокирован, транспорт/правки работают,
      предыдущее валидное сравнение (если было) не пострадало; повторный клик невозможен;
      временные файлы не остались.
- [ ] `[4-3c]` **Отказы до мутаций (EN-ошибки в RU-интерфейсе):** замьютить мастер → `Measure` →
      row 2/статус `A/B measurement failed: The master is muted: unmute it before an A/B
      measurement.`; снять mute — замер идёт. Добавить точки автоматизации громкости/панорамы
      мастера или перевести мастер в режим ≠ `Read` → `Disable master volume/pan automation before
      an A/B measurement.` (точки/режим не тронуты); идёт запись/не-read → отказ. После отказа —
      никаких undo-шагов/изменений сессии.
- [ ] `[4-3c]` **Чужой экспорт:** запустить `Export WAV`/регион/стемы — на время рендера все A/B
      контролы серые и не кликаются (тултип `Offline render in progress - editing locked`),
      значения видны; `T` не переключает. После экспорта эталон на месте, режим `MIX`.
- [ ] `[4-3c]` **Изоляция/персистентность:** после замера и экспорта эталон не появился в
      `studio/Renders/`, стемах, рецепте/сцене/`notes.json`, `masterChain` отчёта; в
      `*.report.json` блока `"ab"` нет (snapshot из GUI не передаётся). Закрыть и заново открыть
      сессию — бар пустой, режим `MIX`, сравнения нет; в файле проекта/настройках нет путей
      эталона (кроме `lastDir.reference`).
- [ ] `[4-3c]` **RU-интерфейс:** Settings → Язык → Русский, перезапуск: `[МИКС][ЭТАЛОН]`,
      `[Сеанс][Регион]`, `[Замерить]`, `[Убрать]`, `[Эталон cm]`, `[WAV...]`/`[Выбрать WAV...]`,
      строки `Эталон … / Микс … / Диапазон …`, `Микс - эталон: … Подстройка …`, meta `кГц/кан.`;
      на 1100×820 ничего не вылезает и не «половинится»; тултипы укладываются в ширину; ошибки
      движка остаются EN.
- [ ] `[4-3c]` **Регресс:** микшер/мастер-метр/лейны/автоматизация/FX-окно/Markup/Inputs-вкладка
      работают как до P4-3c; хоткеи `Space/R/A/T/S/D/L/F/Home/±/Z/Cmd+Z/Delete` не конфликтуют;
      клик по бару не сбивает фокус аранжировки; смена вкладок Mixer↔Inputs не двигает бар
      (не-концертная сессия).

---

## 10. Открытые вопросы и дефолты (вопросы к `cpp-audio-dev`)

| # | Вопрос / риск | Дефолт спеки |
|---|---|---|
| 1 | `getAbReferenceInfo().measured` после замера остаётся default/invalid (Session заполняет только `comparison.referenceMeasured`) — UI не должен показывать эталонные LUFS/TP из `info.measured` | UI берёт эталонные/миксовые измерения **только** из `getAbComparison()`; опциональный follow-up — заполнять `info.measured` в Session (не блокер) |
| 2 | Как получить корень cm-проекта для `findDefaultAbReference` | `session.isConcertSession() ? session.getStudioProject()->getRoot() : File()`; если cm-проект открыт как обычный `.tracktionedit` (не через `Open concert session`), `Load default` disabled с `Ab_NoProjectTip`; альтернатива — новый `Session::loadDefaultAbReference(error)` (не требуется для v1) |
| 3 | `ReferenceAbPanel` пишет в Edit (через Session) и при этом не входит в `editlock::lockedPanels` (7) / не гасится `setEnabled(!busy)` | Осознанное исключение: панель сама владеет lock'ом замера и обязана оставить `Cancel` активным; на чужие экспорты — `setExportBusy()` (инертна). Unit-тест `lockedPanels == 7` не меняется; комментарий в `EditActionLock.h` уточняется |
| 4 | Классификация `done(ok, err)` | Чистая `abrefui::classifyMeasurementDone`: `ok == true` → success (даже если нажат Cancel); иначе `err == "Cancelled"` (точное совпадение, Session пишет именно так) → cancelled; иначе error → `Ab_Failed{err}` |
| 5 | Прогресс/отмена: `isAbMeasuring()` становится false сразу после `cancelAbMeasurement()`, а `isEditLockedByAbMeasurement()` остаётся true до `done` | Состояние `measuring/cancelling` в UI ведётся по `isEditLockedByAbMeasurement()` + локальному `cancelRequested`; `done` всегда приходит на message thread (в т.ч. при отмене/ошибке); при закрытии/смене сессии (`shutdownAbMeasurement`) панель скрывается/сбрасывается по `getSessionSerial()` |
| 6 | После экспорта `stopAbForRender()` ставит `MIX`, `clearAbForRender()` возвращает плагин, но не `REF` | Принято (контракт P4-3b): после экспорта панель показывает `MIX`; эталон остаётся загруженным; `REF` пользователь включает заново |
| 7 | Горячая клавиша `T`: свободна ли (не занята `Space/R/A/F/z/Z/Home/±/\`)? | Да, `T` не используется; обработка после `if (anyExportBusy()) return false;`, под `transportHotkeysAllowed`, с `isRepeat`; без референса `return false` (не потреблять); во время замера/экспорта не работает (ранний guard) |
| 8 | Ошибки `Session`/`findDefaultAbReference` в RU-UI | Показываем EN-текст движка под локализованным префиксом (`Ab_Failed`/`Ab_LoadFailed`) — P0.5b; строка статуса копируемая; `showLoadError` дублирует ошибку в строку 2 (ellipsis + полный tooltip) |
| 9 | Отчёт `"ab"`: GUI v1 не передаёт `AbReportSnapshot` | `*.report.json` из GUI блока `"ab"` не содержит; проводка snapshot в `WavExportRange::abReport` — отдельный follow-up (вне P4-3c); проверка отчёта — только `[4-3b]`/CLI |
| 10 | Span: «регион» — это выделение на линейке (Shift-drag) или маркер-регион Markup? | **Выделение на линейке** (`session.hasSelection()`, `getSelectionStartSeconds/EndSeconds`); маркер-регионы Markup в v1 не используются; при желании — follow-up |
| 11 | Loader failure: `hasAbReference()` false, `getAbReferenceInfo().error` непустой; не путать с `empty` | Панель проверяет `info.error` (и локальный `loadErrorText`) раньше `empty`; состояние `loadError` с доступными `Clear`/`Load default`/`Choose WAV...` |
| 12 | `findDefaultAbReference`/чтение заголовка на message thread при клике `Load default` | Принято для v1 (один клик, read-only листинг + заголовки WAV); вынос в фон — follow-up при жалобах на отзывчивость |
| 13 | `AbEvaluationRange.label` в `getAbComparison().evaluated` пустой (UI не передаёт label в `startAbMeasurement`) | Подпись scope (`Session`/`Selection`) хранит панель на момент успешного замера (`comparisonScope`); span start/end — из `comparison.evaluated`; отчётный label — вне UI v1 |
| 14 | `loaded`, но `comparison` от предыдущего замера после смены эталона/сессии | Session сам сбрасывает `abLastComparison` на `loadAbReference`/`clearAbReference`/reopen; панель дополнительно сбрасывает `pinned`/`comparisonScope`/`loadErrorText` при смене `getSessionSerial()`/файла эталона |
