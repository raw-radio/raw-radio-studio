# Ручное тестирование P0.5 / P0.5b: локализация UI EN/RU и ошибок движка

Практический чек-лист ручной приёмки **пакета P0.5** (`PLAN_STUDIO_LEVEL.md` §1.5, коммиты
`9a3dea4`, `5716431`, merge `c8c35b7`) и **пакета P0.5b** (`PLAN_STUDIO_LEVEL.md` §1.5b — локализация
ошибок/сообщений движка на границе UI; **P0.5b-1 merge `bcf2837`**, **P0.5b-2 merge `5c937d1`**,
**P0.5b-3 merge `a922bbe`**, 2026-12-24): переключение языка `Системный / English / Русский`,
переживание рестарта, `System` по локали ОС, отсутствие обрезки/наложения в RU, изоляция
`ui.language` от проекта, русские ошибки движка в RU-UI и канонический EN в EN-режиме/CLI/JSON.
Основа: `src/ui/UiLanguage.h`, `src/ui/UiText.{h,cpp}`, `src/ui/UiTranslationsRu.cpp`,
`src/ui/EngineStatusText.{h,cpp}`, `src/ui/SessionStatusText.h`, `src/ui/MainComponent.cpp`
(`showSettings`, `loadSettings`, `loadStartupLanguageSetting`), `tools/check_ui_ascii.py`,
`EPIC9_GAPS.md` §5.4r (P0.5) и §5.4z11 (P0.5b), `HANDOFF_MIX_MASTERING.md` §7.34.

**Сборки:**
- **P0.5** — `/Applications/raw-radio-studio.app`, версия **0.1.3**, код `c8c35b7`;
  dmg `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — 14 562 061 B, sha256
  `0ce79e078da9cda7f852958270565ed7376ad6b7a02a2ebdfa393e63538862ee`, бинарь sha256
  `2db27b2808bf48403ec33d67e0c1592e372b3a6557b080454d27dae1f5246c00`; rollback —
  `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261218T141128Z/`.
- **P0.5b** в установленную сборку **`f52f156` не входит** (она не менялась) — для приёмки
  P0.5b нужна сборка из `main` **`a922bbe`+** (новая dmg — по решению владельца).
- Проверка версии: `raw-radio-studio --version` → `raw-radio-studio 0.1.3  (JUCE 9.0.3, Tracktion
  Engine 3.5.0)`; наличие P0.5/P0.5b в бинаре — символы `rrs::uiText`/`LanguageSetting`,
  `localizeEngineMessage`/`localizeEngineMessages`/`sessionStatusText`, ключи `Engine_*` и
  RU-строки (`Системный`, «Отменено»).

**Настройки приложения:**
`$HOME/Library/Application Support/raw-radio-studio/raw-radio-studio.settings`
(ключ `ui.language`: `system` / `en` / `ru`; по умолчанию `system`). Перед тестами — бэкап:
```bash
SETTINGS="$HOME/Library/Application Support/raw-radio-studio/raw-radio-studio.settings"
W="$TMPDIR/raw-radio-p05"; mkdir -p "$W"; cp "$SETTINGS" "$W/settings.backup.xml"
```

---

## 1. Переключение языка и prompt о перезапуске

- [ ] Запустить приложение **без** `ui.language` в настройках (или удалить строку из копии
      настроек) — UI в EN (для не-RU локали ОС) / RU (для `ru*`); язык стартует как `Системный`.
- [ ] Открыть **Settings** → контрол **Язык** (в EN-UI — `Language`): три пункта —
      `Системный` / `English` / `Русский`.
- [ ] Выбрать `Русский` → появляется prompt о том, что язык интерфейса изменится после
      перезапуска приложения; **до перезапуска UI остаётся на прежнем языке** (живого
      переключателя нет).
- [ ] В `raw-radio-studio.settings` появилась строка `<VALUE name="ui.language" val="ru"/>`
      (и только она — остальные настройки не тронуты).
- [ ] Перезапустить приложение → UI на русском.
- [ ] Вернуть `English` → prompt → перезапуск → UI на английском; `val="en"` в настройках.
- [ ] Выбрать `Системный` → `val="system"` (или ключ присутствует со значением `system`).

## 2. После рестарта RU — все панели/строки

При выбранном `Русский` (после перезапуска) обойти все поверхности; ни одного английского
литерала там, где ожидается перевод:

- [ ] главное окно: меню/тулбар, **Sidebar** («Пульт», «Плеер», «Плейлисты», «Сетка»,
      «Премьеры», «Шоу», «История» и т.д.), заголовки и кнопки панелей;
- [ ] **Inputs** / **Tracks**, `IN NN` (токены/счётчики не переводятся), роли, `Rec`/`Mon`
      в RU-варианте;
- [ ] **Plugins** (`PluginBrowser`), **Routing**/**Outputs**, **Mixer**, **Device**,
      **Piano roll**, **Timeline**, **Meters** (`MeterPanel`, `CompactMeters`, `InputMeter`);
- [ ] **FX**-окно: заголовок, Track/Clip, кнопки пикера, пустые/ошибочные состояния,
      `EffectGuidance` (лейблы и подсказки), карточка `Editor WxH does not fit` и
      `Enlarge the FX window or use Open in window` — на русском;
- [ ] **Markup**-окно: маркеры/регионы, контекстные меню, тултипы, экспорт-строки, диалоги;
- [ ] **Concert record** (`ConcertRecordDialog`), **Settings**, **About**;
- [ ] статусы/уведомления (в т.ч. notice о `Scenes follow regions`), ошибки валидации
      **UI-уровня** (диалоги/тосты) — кириллицей;
- [ ] **токены и форматы НЕ переведены:** `VST`/`AU`/`LV2`/`TRK`/`IN`/`FX`/`M`/`S`/`N`/`A`/`L`/`R`/`P`/`F`,
      `N/5`, единицы (dB, LUFS, ms, s, Hz), пути, имена плагинов, JSON/settings-ключи.

## 3. Минимальные размеры окон и вёрстка RU

- [ ] В RU-интерфейсе окно FX (default 1000×640, min 840×560) и Markup (default 560×420, min
      420×280) — все подписи/кнопки/чипы/бейджи/статус видны, без обрезки по краям и наложения
      (бюджеты: чипы 68 px, кнопки 168 px, строка статуса 22 px).
- [ ] Уменьшить окна до минимальных размеров — RU-строки не наезжают друг на друга.
- [ ] Карточка «не влезает» в RU не ломает вёрстку и не обрезает текст; `Open in window`
      доступна.

## 4. `System` и локаль ОС

- [ ] `ui.language=system`, запуск на **русской** локали ОС → UI на русском. На macOS:
      `LANG=ru_RU.UTF-8 open -a /Applications/raw-radio-studio.app` (или
      `/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio -AppleLanguages '(ru)'`
      — проверять фактический UI после старта; `SystemStats::getUserLanguage()` читает язык
      ОС/приложения).
- [ ] `ui.language=system`, запуск на **английской** (или немецкой `de`) локали → UI на
      английском (`LANG=en_US.UTF-8`, `-AppleLanguages '(en)'` / `'(de)'`).
- [ ] Явный `English` (`ui.language=en`) на **русской** локали ОС → UI на английском
      (явный выбор важнее локали).
- [ ] Явный `Русский` (`ui.language=ru`) на **английской** локали → UI на русском.

## 5. `ui.language` переживает рестарт и не попадает в проект

- [ ] После смены языка и перезапуска значение `ui.language` сохраняется в
      `raw-radio-studio.settings` (и только там).
- [ ] Открыть/изменить концерт (например, копию сессии `$TMPDIR/raw-radio-p0/rap-p0` или
      `~/concerts/concert-2026-12-12` **копию**, не оригинал) → в `.tracktionedit`, сценах,
      рецептах, `mix/` и `raw/` **нет** `ui.language` (grep по файлам проекта — пусто).
- [ ] Переключение языка не меняет `.tracktionedit`/сцены/`notes.json` (mtime/содержимое).

## 6. Старые настройки без ключа / мусор

- [ ] Восстановить бэкап настроек **без** `ui.language` → запуск → поведение как `Системный`
      (EN на не-RU локали, RU на `ru*`), без ошибок.
- [ ] Выставить вручную мусорное значение (`<VALUE name="ui.language" val="кошка"/>` или `xx`) →
      запуск → трактуется как `Системный`, приложение стартует нормально.

## 7. Известные границы (ожидаемое поведение, не баг приёмки)

- **Ошибки движка `src/studio` (архитектура (b), P0.5b доставлен):** движок остаётся
  канонически **EN** (`Session::getLastError()`, out-`error`, списки warnings); в RU-UI они
  переводятся **на границе отображения** через `EngineStatusText` (`Engine_*` в каталоге
  `UiText`; EN-таблица = дословно строки движка, RU — в `UiTranslationsRu.cpp`; EN-режим —
  no-op). **Что остаётся EN by design:** CLI (`main.cpp`), JSON-отчёт `RenderReport`
  (`measureError`, `warnings`, `ok:false`), логи/диагностика, undo-имена, сырые тексты
  Tracktion/JUCE/ALSA/плагинов, технические коды/пути/имена; непокрытые причины `MixRecipe`
  (~190 причин: частые фрагменты + where-путь verbatim; непокрытые/составные с ` (skipped)` —
  fallback EN); `rollback incomplete:`/`unknown restore error`, лог-строки рекордера,
  составное xrun-warning; where-префикс, уже содержащий кириллицу (гард идемпотентности).
- **Живой переключатель языка без рестарта** не предусмотрен (prompt о перезапуске).
- Логи и CLI остаются на английском.
- Плюрализация — шаблонами («Клипов: {n}»), без сложных форм; в P0.5b — нейтральные
  формулировки без падежей/плюрализации.

## 8. P0.5b — ошибки/сообщения движка (EN/RU)

**Статус:** P0.5b-1/2/3 доставлены (merge `bcf2837` / `5c937d1` / `a922bbe`, 2026-12-24;
ревью `code-reviewer` — `approve with comments` на каждом пакете); ручная приёмка по этому
разделу — **pending у владельца** (нужна сборка из `main` `a922bbe`+). Каталог: 395 ключей
`Engine_*` (всего `RRS_UI_TEXT_KEYS` 1 347 = 952 + 395), RU — в
`src/ui/UiTranslationsRu.cpp`.

Проверять при выбранном `Русский` (после перезапуска); **аргументы** (имена, пути, paramID,
числа, JSON-пути) должны оставаться **дословно** (без перевода), `{error}`/`{reason}` —
локализуются рекурсивно (глубина ≤ 3).

- [ ] **A/B-панель:** отказы/ошибки загрузки и замера (`Ab_Failed`/`Ab_LoadFailed` и
      строки-причины) — по-русски, напр. «Не удалось загрузить эталон…» с русской причиной;
      отказ при идущем замере: `Cannot {action} while an A/B measurement is running.` →
      «Действие "{action}" недоступно, пока идёт замер A/B.» (`{action}` — из словаря
      известных фраз `rejectAbMeasurementMutation`, иначе verbatim);
      `Cannot save the session while an A/B measurement is running.` — по-русски.
- [ ] **Мастеринг-диалог:** `Mst_SaveFailed{error}` — русский текст ошибки (напр.
      `Could not save the session.` → «Не удалось сохранить сессию.»); сохранение идёт,
      статусы успеха — русские.
- [ ] **Экспорт/рендер:** `Main_ExportFailed`, `Marker_StemsFailed`,
      `Could not start the offline render.` / `Could not start the render.` — по-русски;
      ошибки целостности файла: `Could not remove the new destination file: {path}` /
      `Backup is missing: {path}` — русский шаблон, `{path}` дословно; `Cancelled` →
      «Отменено» (классификация отмены — по EN до локализации).
- [ ] **FX-панель:** `setStatus`/`setStatusWithWarnings`/`setErrorStatus`/`onNotice` —
      ошибки движка (создание плагина/редактора, лимиты, вставка) в статусе/тосте по-русски;
      имя плагина/путь — verbatim.
- [ ] **Inputs/Tracks:** статусы и отказы — `No input assigned. Assign an input to this track
      first.`, `No input device is open…`, `Arm a track before recording.` и т.п. — по-русски;
      `Could not arm "{name}": {reason}` — имя verbatim, причина локализуется.
- [ ] **Session guards:** `Cannot remove a track while it is recording. Stop the take first.`,
      `Cannot remove the last track.`, `No session is open.`, `Open a session first.` — по-русски;
      блокировка каналов концерта (`Concert_ChannelLockedStatus` / `Engine_ChannelLocked`) —
      русская строка.
- [ ] **Warnings** (открытие/импорт/concert/transfer/сцены): список warnings показывается
      локализованным (склейка двумя пробелами); префикс `warning: ` → `предупреждение: `,
      `error: ` → `ошибка: `; усиление `ignored orphan automation curve…` — по-русски.
- [ ] **Device:** busy/not found/switch (`The audio device is busy and could not be opened…`,
      `The selected audio device could not be found…`, `DeviceError.h`/`DevicePanel`) — русский
      текст с сохранением технических имён/путей.
- [ ] **MixRecipe/сцены (`where: reason`):** префикс до последнего `": "` — **verbatim**
      (`region 12`, `tracks[1]`, `clip "X" on track N`, JSON-путь), причина — по-русски;
      `{scope}`: `track N`→«трек N», `bus "X"`→«шина "X"», `clip "X" on track N`→«клип "X" на
      треке N», `master`→«мастер»; неизвестное значение — verbatim; непокрытые причины и
      составные с ` (skipped)` — fallback EN (не баг приёмки).
- [ ] **Словарь аргументов:** `{parameter}`/`{label}` (`volume`/`pan`) → «громкость»/«панорама»;
      `{owner}` `track …` → «трек …» (имя verbatim); `{inputs}` `N input(s)` → «N вх»;
      `{limit}` `of N min` / `(no duration limit: reserving N min)` — включая **1..9 мин**
      (проверить лимит 5 мин); `Engine_NotEnoughDiskForTake` — нейтрально «({n} кан.)» и
      числовые `{needed}`/`{reserve}`/`{free}` verbatim.
- [ ] **Идемпотентность/двойной проход:** причины с `where`-суффиксом не переводятся повторно;
      where-префикс с кириллицей не трогается; вложенные `{error}`/`{reason}` — русские, глубина
      ≤ 3; неизвестная строка возвращается как есть (fallback EN).
- [ ] **EN-регресс:** переключить язык на `English` (перезапуск) → все те же поверхности
      показывают **канонические EN-строки** без изменений; CLI/JSON/логи — всегда EN.
- [ ] **Что НЕ должно переводиться:** `main.cpp`/CLI-вывод и сообщения, `RenderReport` JSON
      (`measureError`, `warnings`, `ok:false`), логи/диагностика, undo-имена, сырые тексты
      Tracktion/JUCE/ALSA/плагинов, технические коды, пути, paramID, числа, JSON-пути; в
      RU-режиме они выглядят так же, как в EN.
- [ ] **Известные ограничения (не баг приёмки):** нет падежей/плюрализации (нейтральные
      формулировки); неизвестные значения аргументов — verbatim; непокрытые `MixRecipe`-причины и
      `rollback incomplete:`/`unknown restore error`, лог-строки рекордера и составное
      xrun-warning — fallback EN; инструменты/CLIP-плагины-сообщения, не входящие в каталог, —
      EN; при добавлении новых сообщений движка ключ `Engine_*` нужно дописывать в каталог
      (иначе fallback EN).

## 9. Автотесты (справочно)

```bash
python3 tools/check_ui_ascii.py src --i18n     # ui-ascii: OK / ui-i18n: OK (1 347 ключей)
scripts/local-macos-build.sh --test            # fast-set 3/3
```

Unit (P0.5): `ui text: every key has non-empty EN and RU and matching placeholders`,
`ui language: settings parse leniently and system resolves from the locale tag`,
`ui text: current language defaults to English, switches and falls back to EN`,
`ui text: RU strings stay within fixed-slot budgets`,
`ui text: RU validation and notices are Cyrillic`,
`ui text: brand fonts have Cyrillic glyphs for RU keys`; integration:
`ui language: the setting round-trips through a PropertiesFile and never touches the edit or
recipe`.

Unit (P0.5b): `ui engine text: every Engine key has EN, RU and matching placeholders`,
`ui engine text: exact messages localize in RU and unknown fall back to EN`,
`ui engine text: templates keep names, paths and numbers verbatim`,
`ui engine text: English UI returns canonical messages unchanged`,
`ui engine text: localisation is idempotent and does not re-substitute arguments`,
`ui engine text: SessionStatusText localises the channel-lock refusal`,
`ui engine text: Session, A/B, mastering, automation, export and plugin messages localize in RU`,
`ui engine text: UI model formatters localise nested engine errors`,
`ui engine text: RU argument dictionary and prefixed/where fallbacks (P0.5b-3)`;
integration: `engine status i18n: UI surfaces localise engine errors under RU and stay canonical
under EN`. Числа (сообщения агентов, 2026-12-24): unit **282 / 272 100**; integration
`engine status i18n` **1/1 (98)**; targeted **63/63 (2 543)** после фикса `2af7021`; Mac
fast-set 3/3; `--i18n` OK; `add_test=12`.

Гейты 2 (ASan, Linux-105, инкрементально): P0.5b-1 на `17c2f65` — сборка 1 394 s, `ctest`
**12/12**, `526.00 s`; P0.5b-2 на `8434a64` — сборка 1 386 s, `ctest` **12/12**, `526.64 s`
(targeted ASan `ui engine text*,ui text*` 16/98 062; `engine status i18n*,automation:*`
43/2 329); P0.5b-3 на `2af7021` — сборка 1 403 s, `ctest` **12/12**, `531.32 s` (integration
`476.40 s`; targeted ASan `ui engine text*,ui text*` 17/17 (141 422), integration
`engine status i18n*` 1/1 (98)). Канон — `ctest` 12/12 на 105.
