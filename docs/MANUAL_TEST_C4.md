# Ручное тестирование P3: шины/посылы/return, мастер-секция + метры, mix.json, pure scene badges

Практический чек-лист ручной приёмки **пакета P3** (`PLAN_STUDIO_LEVEL.md` §4, коммиты `130fc1c`,
`423cf1f`, `0badcc9`, `16525ab`, `793dca8`, `edfc364`, merge `4bc00dc`): P3-1 шины/посылы/return
и transient bus-listen, P3-2 мастер-цепь, live LUFS-I/S/TP/LRA + GR, лимит 16, источник `Master`;
P3-3 `mix.json` Save/Load в GUI; P3-4 pure `SceneBadgeModel` + EN/RU-ключи; регресс merged-сцен.
Основа: `src/ui/BusModel.h`, `MasterMeterModel.h`, `MixFileModel.h`, `SceneBadgeModel.h`,
`MixerPanel.cpp`, `RoutingPanel.cpp`, `FxPanel.cpp`, `MainComponent.cpp`, `src/studio/Session.h`,
`LoudnessMeterPlugin.h`, `AudioEngine.h`, `EPIC9_GAPS.md` §5.4u. **Секция 3a** — ручная приёмка
**P3-3/P3-4 UI** (merge `76cbf02`: `14d4f7c` + фикс `0f4b37d`, дельта-ревью `approve with
comments` на `0f4b37d`, гейт 2 на `0f4b37d` Release 12/12 `334.23 s` + ASan 12/12 `384.92 s`;
`EPIC9_GAPS.md` §5.4v; P3 полностью закрыт).

**Сборка/установка (devops, 2026-12-21, последняя):** установлено **`f52f156`** — P2 1a–1d
(automation core/recipe v4/modes+write-on-move/lane UI) + P3 (`76cbf02`) + concert-prep (`4f71621`)
+ retake/collapse (`061a89e`) + recorder hotfix (`5bec73a`) — build `scripts/local-macos-build.sh
--jobs 4` (`build ok in 2206s`, configure 10 s, всего 36:57, ccache 527/865 hits = 37.86 %, cache
0.8/5.0 GB); dmg `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` (**15 024 934 B**, mtime 2026-12-21
18:37:34 MSK, sha256 `3335bcd6418876c426e315aa3bb492e9a072204f6ac0fd7650c8a5c8011c54f6`, `hdiutil
verify` VALID); бинарь `/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio` —
**32 420 704 B**, mtime Dec 21 18:34:40 2026, sha256
`51fd6e04e8def4b1ef32be800396a2b62133e93f8d1b0e9f2a99ad0339aa984b`, `--version` 0.1.3, Info.plist
0.1.3/0.1.3, quarantine снят, том отмонтирован, GUI не запускался — **installed — awaiting owner
acceptance** (владелец ещё не принимал). Rollback — `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261221T151534Z/`
(прежняя установленная `5bec73a`, бинарь `f1a69853…`, 32 225 024 B, 0.1.3; старые 12 бэкапов не
тронуты). Проверка установленного:
`--version` 0.1.3 и наличие символов `MixFileModel`/`LoudnessMeterPlugin`/`getMasterLoudness`/
`PluginTransferUiModel`/`TrackPickDialog`/`RegionApplyDialog`/`Marker_ScenesRestoredBadge` в
бинаре. **Секция 3a (P3-3/P3-4 UI)** — в `main` (`76cbf02`) и в установленной сборке.

**Безопасность:** работу с `mix.json`, шинами и мастером — на **копии** сессии/концерта в
`$TMPDIR/raw-radio-p3/`; оригинал `~/concerts/concert-2026-12-12/studio/` не трогать.
```bash
W="$TMPDIR/raw-radio-p3"; mkdir -p "$W"
cp -R ~/concerts/concert-2026-12-12/studio "$W/studio-copy"
```

---

## 1. P3-1: шины, посылы, return и listen

Подготовка: открыть копию сессии с шиной **Reverb** (или создать шину: панель **Buses** →
**New bus**).

- [ ] **Send-строка на стрипе трека:** виден чип (вкл/выкл), полоса уровня и значение в дБ;
      тултип `Send from <трек> to <шина>`; выключение чипом — send выключен, повторное включение
      возвращает уровень (disabled-send остаётся `enabled:false`).
- [ ] **Drag уровня:** тянем посыл — значение меняется; отпускание — **один undo-шаг**; `Cmd+Z`
      возвращает прежний уровень одним шагом (не по одному на клик drag); двойной клик — по
      назначению (см. follow-up, если поведение отличается — записать).
- [ ] **Диапазон:** `-inf` = выкл; верх +12 дБ; значения читаются `-inf`/дБ (1 знак).
- [ ] **Return-стрип:** на возврате шины B-слот — чип **`L`** (`Listen`), рядом `FX` шины;
      нажатие `FX` открывает окно FX на return-треке (цепь шины: плагины шины).
- [ ] **Buses panel:** `New bus` создаёт шину (одна undo-транзакция), `Remove bus` удаляет
      выбранную (undo возвращает вместе с посылами/цепью), счётчик `Buses: N`, имя по умолчанию
      `Bus N`; пустой список — `No buses yet. Press New bus to add one.`
- [ ] **Listen:** нажать `Listen` на шине → в микшере статус `Listening to bus: <name>` /
      баннер; слышен **только** return этой шины: return идёт в default (main) output, остальные
      треки — в NONE, но их цепи/aux-sends продолжают работать и питать return; **mute-флаги не
      меняются**, undo не создаётся. Повторное нажатие/`Stop` → `Bus listen off`, исходные
      outputs вернулись.
- [ ] **Listen снимается:** при `Save`/`Save As`, закрытии, `New`/`Open`, автосохранении
      (проверить tmp-версию — там listen уже снят) и при **любом экспорте/рендере** (экспорт
      должен быть таким, как будто listen выключен).
- [ ] **Save/close leak:** включить listen, сохранить, перезапустить/открыть — listen не
      активен, outputs соответствуют проекту, микс не изменился.
- [ ] **i18n:** в RU-интерфейсе — `Шина N`, `Слушать`/`Остановить`, `Возврат`, `FX`, тултипы
      переведены, без обрезки в 68/168/22 px бюджетах.

## 2. P3-2: мастер-цепь, лимит 16, live-метры LUFS/TP/GR

- [ ] **Открыть мастер:** кнопка `Master FX` на микшере (или чип `Master` в окне FX) → заголовок
      `FX - Master`, подпись `Effects on the master bus apply to the whole mix.`, пустая цепь —
      `No effects on the master bus.`
- [ ] **Master chain:** вставить built-in и external (через `Add built-in`/`Add plugin...`),
      выбрать, **Up/Down** — порядок меняется (один undo-шаг); попытка переставить built-in
      относительно external — статус `Built-in and external plugins keep separate chains in the
      master list.`; удалить (undo), открыть редактор/`Open in window`/`Embed` (один слот
      редактора), `Bypass`/`Enable` + бейдж `BYP` (persist, переживает reopen).
- [ ] **Лимит 16:** заполнить мастер-цепь до 16 пользовательских плагинов (built-in/external);
      17-й отклоняется с понятной ошибкой; системные вставки (монитор-лимитер, level meter,
      live loudness meter) в списке не показываются, не удаляются, не переставляются и не
      выключаются bypass'ом; `FR-LIM-5`: монитор-лимитер в офлайн-рендер не попадает.
- [ ] **Live-метры мастера:** на мастер-стрипе видны **LUFS-I**, **LUFS-S**, **TP**, **LRA**,
      **GR**; при воспроизведении значения живые (не `--.-`); `Reset meter` сбрасывает
      integrated (S/TP/LRA/GR продолжают обновляться); при остановке/тишине — `-inf`/недоступные
      значения, без «вранья» (нет ложных чисел).
- [ ] **Метр и рендер:** офлайн-рендер (session/region/stems) **не содержит** loudness meter
      (bypass), его значения не попадают в отчёт и рецепт; при открытии сессии метр вставлен
      **без undo-шага** (undo/redo не удаляет/не дублирует его; `Cmd+Z` после правки плагина не
      трогает метр).
- [ ] **Master gain:** изменение master gain/pan/mute работает и сохраняется (где применимо по
      текущему поведению), на метры и рендер не влияет некорректно.
- [ ] **i18n:** `LUFS-I`, `LUFS-S`, `TP`, `LRA`, `GR`, `Сброс метра` / `Reset meter`, подписи
      мастера — EN/RU по каталогу, без обрезки.

## 3. P3-3 (часть): `mix.json` Save/Load в GUI

- [ ] **Save:** меню/кнопка **Mix file** → `Save mix.json...` → выбрать путь; файл создаётся с
      расширением `.json` (если не указано); статус `Mix saved: <путь>`. Файл — строгий
      `MixRecipe` **v3** (`version: 3`, `pluginsExact: true`, полная цепь built-in+external,
      `enabled:false`, `clipEdits` где есть, `scenes[]` текущего Edit).
- [ ] **Load (happy path):** на копии с другим миксом — `Load mix.json...` → подтверждение
      `Load mix.json?` (текст с именем файла) → `Apply`; после скана плагинов — применение;
      статус `Mix loaded: {tracks} tracks, {buses} buses, {sends} sends, {plugins} plugins`;
      треки/шины/посылы/плагины/сцены соответствуют файлу; сцены применились батчем (одна
      undo-транзакция).
- [ ] **Ошибки без мутаций:** битый JSON / неверная версия / неизвестный ключ / отсутствующий
      обязательный плагин → статус `Mix file error: <файл>: <ошибка>` или `Mix apply error: ...`,
      текущий микс/проект **не изменился** (undo/redo не появились).
- [ ] **Скан и повторный parse:** если сканирование плагинов запускалось (missing external) —
      после скана файл перечитывается безопасно, плагины находятся; таймаут скана → предупреждение
      `warning: the plugin scan did not finish; plugin lookups may miss`.
- [ ] **Без сессии:** без открытой сессии Save/Load → `Open a session first.`
- [ ] **Ограничения (не баг приёмки):** в сборке `4bc00dc` UI P3-3/P3-4 отсутствовал — теперь
      **доставлен** merge `76cbf02` (ветка `feat/p3-3-p3-4-ui`: `14d4f7c` + фикс `0f4b37d`,
      дельта-ревью **`approve with comments` на `0f4b37d`**, гейт 2 на `0f4b37d` Release 12/12
      `334.23 s` + ASan 12/12 `384.92 s`) — проверять по секции **3a** на сборке с этим мержем;
      вне P3 остаются только **reorder треков / clip drag** и **M-A** (пустая цепь как
      «очистка» — follow-up). UX-спека — [`UX_FX_WINDOW.md`](UX_FX_WINDOW.md) §8; статусы —
      `EPIC9_GAPS.md` §5.4v; отдельный чек-лист concert-prep —
      [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md).

## 3a. P3-3/P3-4 UI: Copy/Paste settings/chain, `To track...`, Apply to regions, бейджи сцены (delivered, merge `76cbf02`)

> **Статус:** **delivered** — ветка `feat/p3-3-p3-4-ui` (`14d4f7c` + фикс `0f4b37d`) смержена в
> `main` как **`76cbf02`** (`merge: P3 remainder — FX copy/paste settings and chains, apply to
> group/regions, scene badges and warnings`). Ревью: 1-й раунд `changes requested` (B1/M1–M8) →
> дельта `approve with comments` на `0f4b37d`. Гейт 2 на `0f4b37d`: Release **12/12**
> (`334.23 s`), ASan **12/12** (`384.92 s`). Чек-лист — по фактическому коду (`0f4b37d`):
> `src/ui/FxPanel.cpp`, `PluginTransferUiModel.h`, `PluginTransferDialogs.h`,
> `MarkerListPanel.cpp`, `SceneBadgeModel.h`, `MainComponent.cpp`, `Session.cpp`. Установленная
> сборка (devops, 2026-12-20): `5bec73a` (P3 `76cbf02` + concert-prep `4f71621` + retake/
> collapse `061a89e` + recorder hotfix `5bec73a`), dmg `76a148de…`, бинарь `f1a69853…`,
> `installed — awaiting owner acceptance`; ранее `061a89e` (`4ce12769…`) — в rollback.

**Подготовка:** копия сессии с шиной **Reverb** (return), мастер-цепью (built-in + external),
треками (≥2 аудио), клипом с 1+ плагином; **два региона одной группы** (`Song A - Intro`,
`Song A - Verse`) со сценами и один регион другой группы/без группы; 2–3 региона со сценами
для chain-целей.

### 3a.1. Окно FX: вторая строка, Copy/Paste settings и chain (Track/Clip/Master/Bus-return)

- [ ] **Вёрстка:** нижняя зона **124 px**; вторая строка 28 px: `Copy settings` /
      `Paste settings` / `Copy chain` / `Paste chain` / **`To track...`** (RU: `Скопировать
      настройки` / `Вставить настройки` / `Скопировать цепь` / `Вставить цепь` / `В трек...` —
      по каталогу); **шевронов `▾` у Paste нет**; кнопки disabled при `busy` (scrim) и без
      источника.
- [ ] **Copy/Paste settings (Track):** открыть FX трека, выбрать плагин, `Copy settings` →
      статус `Copied plugin settings: <name>` (`Fx_CopiedSettings`); выбрать другой плагин того
      же типа (built-in — тот же `typeId`; external — тот же `vendor`+`name`), `Paste settings`
      → параметры/state/`enabled` применены, **одна undo** (`Cmd+Z` возвращает одним шагом) и
      одно сохранение; `optional` цели не меняется; слайдеры/редактор обновились.
- [ ] **Несовпадение/ошибка:** вставить settings в плагин другого типа → статус-ошибка
      `Could not paste: <error>` (`Fx_PasteFailed`) + уведомление хоста, мутаций нет; пустой
      клипборд → `Paste settings` disabled, тултип `Nothing copied yet.` (`Fx_NoClipboard`),
      при клике (если доступно) — ошибка без мутаций.
- [ ] **Copy/Paste chain (Track/Clip/Master/Bus-return):** `Copy chain` на треке/клипе/мастере/
      return-шине → статус `Copied chain: <scope>` (scope-подпись: `TRK n <name>` / `Clip
      "<имя>"` / `Master`; для return — `Bus <name>` — проверить); `Paste chain` в **другой**
      scope (например, трек → другой трек, трек → клип, трек → мастер, трек → return шины) →
      цепь цели **заменена** точной цепью источника (лишние удалены, недостающие вставлены,
      совпадающие обновлены); **одна undo**; `optional`/state/`enabled` как в сценах.
- [ ] **Лимиты и защита:** вставка цепи из >5 плагинов в **Clip** → отказ `Fx_PasteFailed`,
      без частичных мутаций; >16 плагинов в **Master** (или достигнутый лимит 16) → отказ;
      системные вставки мастера (монитор-лимитер, level meter, live loudness meter) **не**
      удаляются/не заменяются. Для Clip — старый `clipId`/клип не теряется, цепь клипа
      применяется именно к выбранному клипу (`source == Clip`).
- [ ] **Clip/Master paste settings:** settings в выбранный плагин клипа и мастера — меняется
      именно target-scope (не трек под ним); B1-регресс: при `source == Clip` paste не уходит в
      трек, при `source == Master` — не в трек; для Clip без разрешённого клипа кнопки
      disabled/ошибка.
- [ ] **Предупреждения:** если paste частично неприменим (missing/несовместимость/capacity) —
      статус ` <base> · skipped/incompatible: {n}`, полный список — в tooltip строки статуса,
      уведомление хоста (`onNotice`) **не** как ошибка; при успешном copy предупреждения capture
      — суффикс + tooltip, без `onNotice`.
- [ ] **Capture warnings copy:** copy при проблемах снапшота (например, oversized state) —
      статус с ` · skipped/incompatible: {n}` и tooltip; клипборд при этом — по фактическому
      поведению (зафиксировать, если отличается от ожиданий).
- [ ] **Клипборд in-process:** после закрытия/повторного открытия окна FX клипборд жив;
      после `New`/`Open`/закрытия сессии (`closeSession`) и выхода — очищен (Paste disabled,
      tooltip `Nothing copied yet.`); проект не помечается dirty от copy; copy не создаёт undo.

### 3a.2. Кросс-трек: кнопка `To track...` и пикер

- [ ] **Меню `To track...`:** `Apply settings to track` / `Apply chain to track` (enabled по
      наличию выбранного плагина / непустой цепи) + разделитель + `Paste settings to track` /
      `Paste chain to track` (enabled по клипборду).
- [ ] **Пикер `TrackPickDialog`:** модальное top-level окно (нативная рамка, как
      `ConcertRecordDialog`), заголовок = текст пункта; список радио-кнопок `TRK n <name>`
      (только аудиотреки; MIDI-треки отсутствуют); **текущий трек-источник disabled** при
      источнике `Track`; `OK` disabled без выбора; `Esc` — закрыть без изменений, `Enter` — OK.
- [ ] **Paste … to track:** вставка в целевой трек из snapshot клипборда (settings/chain), одна
      undo, статус `Pasted …: <label источника>` (+ предупреждения); целевой трек — `TRK n`.
- [ ] **Apply … to track:** применяет **текущий** выбранный плагин / текущую цепь scope FX к
      выбранному треку (клипборд не нужен), одна undo, статус `Pasted …` (по факту кода —
      `Fx_PastedSettings`/`Fx_PastedChain` с label источника); при ошибке — `Fx_PasteFailed` +
      `onNotice(true)` (диалог уже закрыт после OK).
- [ ] **Нет аудиотреков:** пункт меню/выбор → статус `Fx_PasteFailed` с текстом
      `No target track.` (`Transfer_NoTargetTrack`), пикер не открывается.

### 3a.3. Меню региона: Apply to same group / selected regions

- [ ] **Пункты меню** региона (`showExportMenu`, после `Paste scene to same group`): `Apply
      plugin settings to same group...` и `Apply chain to selected regions...`; видны/включены
      только для региона и при открытой сессии без busy/рендера.
- [ ] **Пустой group key:** регион с label без `" - "`/`" — "` → клик `Apply plugin settings to
      same group...` → статус-ошибка `Marker_NoGroupKey`, диалог не открывается.
- [ ] **Диалог `Apply to regions`** (top-level `juce::DialogWindow`; заголовок `Apply to
      regions` / «Применить к регионам», подсказка «Выберите целевые регионы»):
  - [ ] **Источник — текущий микс** (не сцена исходного региона): ComboBox содержит плагины
        текущего микса с scope-подписью (`Track n - <плагин>`, `Bus <name> - …`, `Master - …`,
        `Clip <clipId> - …`); для chain — только **непустые** scope (`Track n (N plugins)` и
        т.п.); пустой микс → список пуст, Apply disabled.
  - [ ] **Цели:** только другие регионы со сценой (исходный исключён; без сцены не показаны);
        для `same group` — только регионы той же группы; чекбоксы; `All`/`None` работают;
        предвыбор: same group — все; chain — пересечение с выделением Markup, иначе все.
  - [ ] **Пусто:** если целей нет — текст `No target regions with a scene.` / «Нет целевых
        регионов со сценой.» (`Marker_ApplyDialogEmpty`), `Apply` disabled.
  - [ ] **`Esc`/`Cancel`** закрывают диалог без изменений; **`Enter`/`Apply`** применяет при
        выбранном источнике и ≥1 цели; ошибка/предупреждения — в статус Markup (не в footer).
- [ ] **Применение к сценам:** после Apply сцены целевых регионов обновлены; в статусе Markup —
      `Applied plugin settings to {n} scene(s)` / `Applied chain to {n} scene(s)` (RU по
      каталогу), при skipped/incompatible — ` · skipped/incompatible: {n}`; **одна undo** на
      весь батч; при ошибке — без мутаций; предупреждения — текст + tooltip статуса (не ошибка),
      `onNotice(msg,false)`; при активном `Scenes follow regions` автосейв не перетирает
      применённое (проверить переключение региона после apply).
- [ ] **Ошибка snapshot/parse** (если удалось воспроизвести) → статус `Apply failed: <error>`
      (`Marker_ApplyFailed`, `brand::errorText`) + `onNotice(true)`.

### 3a.4. Бейджи сцены (P3-4) и индикатор восстановленного режима

- [ ] **Нет опорной сцены:** `Scenes follow regions` OFF или у активного региона нет сцены →
      бейджей сцены в цепи/header нет (как раньше).
- [ ] **Бейджи в цепи FX:** при `Scenes follow regions` ON и активном регионе со сценой —
      у плагинов, добавленных сценой/изменённых (dirty контроллера после правки —
      `hasUnsavedSceneEdits()`), бейдж `this scene` / `эта сцена` (`accentMuted`/`accent`,
      в выбранной строке — `textPrimary`); плагин живой цепи, отсутствующий в активной сцене,
      но присутствующий в сцене другого региона — `other scene` / `другая сцена`
      (`bgElevated`/`textSecondary`); отсутствующий везде — `missing in scene` / `нет в сцене`
      (`warning` @22 % / `warning`). Бейдж стоит **левее `BYP` и бейджа типа** (`Built-in`/`VST`/
      `Missing`); label обрезается по ширине; `BYP`/цвета строк не сломаны; tooltip = короткий
      label (отдельных Tip-строк нет).
- [ ] **Бейдж в header правой зоны:** после имени/бейджа типа выбранного плагина — тот же
      бейдж сцены; при `none` — отсутствует.
- [ ] **Dirty-правка:** изменить параметр/добавить плагин при активной сцене (не сохранено) →
      бейдж `this scene` появляется у плагинов сцены; после точного переключения сцены/сохранения
      сцены — обновляется (fallback-сравнение с base, если dirty-провайдер не даёт значения).
      (Тонкая семантика «изменён именно этот плагин» — follow-up, см. §6.)
- [ ] **Чип `scene` + restored-бейдж в FX:** при `Scenes follow regions` ON в заголовке окна —
      чип `scene` (`bgElevated`/`textSecondary`, тултип `Marker_SwitchScenesTooltip`, не
      кликабелен); после перезапуска при `ui.scenesFollowRegions=1` и успешном восстановлении —
      **отдельный** бейдж `scenes restored` / `сцены восстановлены`
      (`Marker_ScenesRestoredBadge`, `accentMuted`/`accent`) рядом; при OFF — ни чипа, ни
      бейджа.
- [ ] **Markup:** тумблер = фактическое состояние контроллера; полоса у активного региона;
      бейдж `scene` на регионах со сценой; restored-бейдж `Marker_ScenesRestoredBadge` в
      заголовке панели при восстановлении; при неудачном восстановлении — тумблер OFF + notice
      ошибки, бейджа restored нет.

### 3a.5. Пустая цепь как очистка — **НЕ работает (follow-up M-A)**

- [ ] **Зафиксировать как известное ограничение:** `Copy chain` на пустой цепи → ошибка
      `Could not copy: The source chain is empty.` (или аналогично); в диалоге `Apply to
      regions` (chain) пустые scope **не перечисляются**; очистить цепь цели одним paste/apply
      нельзя — обход: `Remove`/`Load mix.json`/сцена с пустой цепью. Не считать дефектом
      приёмки; follow-up M-A — `EPIC9_GAPS.md` §5.4v.

### 3a.6. Автотесты P3-3/P3-4 UI (справочно)

- [ ] `scripts/local-macos-build.sh --test` → fast-set **3/3**; unit **216 / 82 768**
      (+2 кейса P3-3/P3-4 UI: `plugin transfer ui: clipboard snapshots, choices, targets and
      report strings (P3-3)`, `scene badge model: live presence against active, base and other
      scenes (P3-4)` — остальные новые кейсы в integration); targeted integration **28/28
      (1053)** на Mac (новые: FX clipboard cross-track settings/chain paste одна undo;
      region apply dialog model + panel report; clip/master/bus-return scope paste; recipe scope
      invalid/missing/persist=false; scene badges в FX-панели); `add_test` = **12**;
      `python3 tools/check_ui_ascii.py src --i18n` OK (+8 ключей EN/RU, −6).
- [ ] Гейт 2 на `0f4b37d` — Release **12/12** (`334.23 s`) + ASan **12/12** (`384.92 s`).

## 4. Регресс merged-сцен и P0/P0.5/P1/FX

- [ ] На **копии** live-merged концерта (30 сцен v3 exact, NB sends disabled): переключение
      регионов/сцен работает точно (Doob mic-FX/дрэмы/aux ↔ ВОЛЕРУМ/BLOOD), лишние плагины
      удаляются, недостающие вставляются; NB сцены не включают Reverb-sends (T2/T3/T4/T6/T7
      disabled); `--verify` на копии — `ok: true`.
- [ ] **FX-слайдеры:** при открытии built-in в окне FX сразу видны реальные значения; после
      правки/undo/redo/смены сцены — обновление; master-источник показывает параметры
      мастер-built-in так же.
- [ ] **P0/P0.5:** окна FX/Markup drag/resize + persist; язык EN/RU, `ui.language`, после
      перезапуска; новые P3-строки переведены, `python3 tools/check_ui_ascii.py src --i18n` → OK.
- [ ] **P1:** bypass/BYP, `Scenes follow regions`, `clipEdits` (API/`--apply-mix`), verify
      multi-clip/return/`relativeSources` — без регрессий.
- [ ] **Доп. ограничения:** лимит клипа 5 не сломан; клип-плагины/сцены/рецепты читаются
      по-прежнему; UI-список `Bus N` — имя по умолчанию, не переименовывает существующие шины.

## 5. Автотесты (справочно)

```bash
scripts/local-macos-build.sh --test              # fast-set 3/3
python3 tools/check_ui_ascii.py src --i18n       # ui-ascii: OK / ui-i18n: OK
# канон: гейт 2 на 105 — Release 12/12 (331.69 s) + ASan 12/12 (380.10 s)
```
Unit (P3, новые): `bus model: send levels, labels and strip send-row geometry (A3/P3-1)`,
`master meter model: LUFS / true-peak / GR formatting never lies (P3-2)`,
`mix file model: strict parse errors, json extension and status strings (P3-3)`,
`scene badge model: presence decides added/other/missing labels (P3-4)` (всего unit: 214 /
82 434 assertions); integration — 9 новых кейсов (`bus UI: …`, `master chain: …`,
`master loudness: …`, `mix file: …`; targeted integration 88/88, 3724 assertions).

**P3-3/P3-4 UI (merge `76cbf02`, `14d4f7c` + `0f4b37d`; локальные числа; гейт 2 на `0f4b37d`
Release 12/12 `334.23 s` + ASan 12/12 `384.92 s`):** автор — fast-set 3/3, unit **216 / 82 768**, targeted integration
**28/28 (1053)** на Mac, `check_ui_ascii.py --i18n` OK, `add_test`=12 (+4 integration, 3
обновлены); ревьюер — unit 216 / 82 768, **8 новых ключей EN/RU**, **6 удалено**. Новые unit:
`plugin transfer ui: clipboard snapshots, choices, targets and report strings (P3-3)`,
`scene badge model: live presence against active, base and other scenes (P3-4)`; новые
integration: FX clipboard cross-track settings/chain paste (одна undo, предупреждения), region
apply dialog model + panel report (одна undo), clip/master/bus-return scope paste (лимиты 5/16,
системные вставки), recipe scope invalid/missing/`persist=false`, scene badges в FX-панели.

## 6. Известные ограничения/миноры P3 (ожидаемое, не баг приёмки)

- **P3-3/P3-4 UI:** доставлено merge `76cbf02` (P3 полностью закрыт). Остаётся:
  - **M-A (Major, follow-up):** пустая цепь как «очистка» не реализована (`extractChain`/
    `collectChainChoices`/`applyChain*`; chain-choices только непустые) — см. §3a.5;
  - **reorder треков / clip drag** — вне пакета, позже.
  - Прочие открытые follow-up'ы ревью (poll `sceneDirtyProvider`, instrument-фильтр, copy-warnings,
    дубли capture-warnings, clipboard-clear тест, mid-step rollback, external bus/clip,
    `hasUnsavedSceneEdits` e2e, дубли settings-core/chain-planner, nit'ы) — не блокеры, список в
    `EPIC9_GAPS.md` §5.4v / `HANDOFF_MIX_MASTERING.md` §7.13.
- Мастер built-in и external — два отдельных списка; Up/Down не смешивает их.
- Миноры ревью P3: double-click send gesture, лишний dirty, return gain keyboard save, 17-й
  loudness при 16 legacy, reload recipe scan, Bus N нейтрально и др. (`HANDOFF_MIX_MASTERING.md`
  §7.12).
- Ошибки движка `src/studio` в RU-UI: на сборке **без** P0.5b (установленная `f52f156`) — EN; на
  сборке из `main` `a922bbe`+ они переводятся на границе отображения (`Engine_*`/`EngineStatusText`,
  P0.5b; движок/CLI/JSON/логи — EN; непокрытые причины — fallback EN; см. `MANUAL_TEST_I18N.md` §8);
  живой переключатель языка — нет.
