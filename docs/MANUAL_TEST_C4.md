# Ручное тестирование P3: шины/посылы/return, мастер-секция + метры, mix.json, pure scene badges

Практический чек-лист ручной приёмки **пакета P3** (`PLAN_STUDIO_LEVEL.md` §4, коммиты `130fc1c`,
`423cf1f`, `0badcc9`, `16525ab`, `793dca8`, `edfc364`, merge `4bc00dc`): P3-1 шины/посылы/return
и transient bus-listen, P3-2 мастер-цепь, live LUFS-I/S/TP/LRA + GR, лимит 16, источник `Master`;
P3-3 `mix.json` Save/Load в GUI; P3-4 pure `SceneBadgeModel` + EN/RU-ключи; регресс merged-сцен.
Основа: `src/ui/BusModel.h`, `MasterMeterModel.h`, `MixFileModel.h`, `SceneBadgeModel.h`,
`MixerPanel.cpp`, `RoutingPanel.cpp`, `FxPanel.cpp`, `MainComponent.cpp`, `src/studio/Session.h`,
`LoudnessMeterPlugin.h`, `AudioEngine.h`, `EPIC9_GAPS.md` §5.4u.

**Сборка P3:** на момент записи P3-сборка/установка — **после devops** (ещё не выполнялась;
установленное приложение — P1+FX-фикс `833cf2f`). После установки P3 впишите dmg/размер/mtime/
sha256/бинарь/rollback в `HANDOFF_MIX_MASTERING.md` §1 и проверьте здесь. Проверка: `--version`
(0.1.3) и наличие символов `MixFileModel`/`LoudnessMeterPlugin`/`getMasterLoudness` в бинаре.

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
- [ ] **Ограничения (не баг приёмки):** UI-команд `Copy settings`/`Paste settings`/`Copy chain`/
      `Paste chain`, меню `Apply plugin settings to same group…`/`Apply chain to selected
      regions…`, кросс-трек live-paste **пока нет**; бейджи сцены в цепи (`this scene`/`other
      scene`/`missing in scene`) **не отрисованы**; reorder треков/clip drag — позже.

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

## 6. Известные ограничения/миноры P3 (ожидаемое, не баг приёмки)

- P3-3 остаток: UI copy/paste/apply-to-scenes/кросс-трек live-paste (ключи и Session API есть).
- P3-4 остаток: отрисовка бейджей сцены в цепи FX и предупреждений apply в статус.
- reorder треков/clip drag — позже.
- Мастер built-in и external — два отдельных списка; Up/Down не смешивает их.
- Миноры ревью P3: double-click send gesture, лишний dirty, return gain keyboard save, 17-й
  loudness при 16 legacy, reload recipe scan, Bus N нейтрально и др. (`HANDOFF_MIX_MASTERING.md`
  §7.12).
- Ошибки движка `src/studio` в RU-UI остаются EN (P0.5b); живой переключатель языка — нет.
