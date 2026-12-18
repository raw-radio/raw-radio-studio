# Ручное тестирование P0.5: локализация UI EN/RU (`ui.language`, каталог `TextKey`)

Практический чек-лист ручной приёмки **пакета P0.5** (`PLAN_STUDIO_LEVEL.md` §1.5, коммиты
`9a3dea4`, `5716431`, merge `c8c35b7`): переключение языка `Системный / English / Русский`,
переживание рестарта, `System` по локали ОС, отсутствие обрезки/наложения в RU, изоляция
`ui.language` от проекта. Основа: `src/ui/UiLanguage.h`, `src/ui/UiText.{h,cpp}`,
`src/ui/UiTranslationsRu.cpp`, `src/ui/MainComponent.cpp` (`showSettings`, `loadSettings`,
`loadStartupLanguageSetting`), `tools/check_ui_ascii.py`, `EPIC9_GAPS.md` §5.4r.

**Сборка (P0.5):** `/Applications/raw-radio-studio.app`, версия **0.1.3**, код `c8c35b7`;
dmg `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — 14 562 061 B, sha256
`0ce79e078da9cda7f852958270565ed7376ad6b7a02a2ebdfa393e63538862ee`, бинарь sha256
`2db27b2808bf48403ec33d67e0c1592e372b3a6557b080454d27dae1f5246c00`; rollback —
`$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261218T141128Z/`.
Проверка версии: `raw-radio-studio --version` → `raw-radio-studio 0.1.3  (JUCE 9.0.3, Tracktion
Engine 3.5.0)`; наличие P0.5 в бинаре — символы `rrs::uiText`/`LanguageSetting` и RU-строки
(`Системный`).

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

- **Ошибки движка `src/studio`** (`Session::getLastError()` и др.) в RU-интерфейсе видны
  **на английском** — перевод после **P0.5b** (после P1-2).
- **Живой переключатель языка без рестарта** не предусмотрен (prompt о перезапуске).
- Логи и CLI остаются на английском.
- Плюрализация — шаблонами («Клипов: {n}»), без сложных форм.

## 8. Автотесты (справочно)

```bash
python3 tools/check_ui_ascii.py src --i18n     # ui-ascii: OK / ui-i18n: OK
scripts/local-macos-build.sh --test            # fast-set 3/3
```
Unit (новые): `ui text: every key has non-empty EN and RU and matching placeholders`,
`ui language: settings parse leniently and system resolves from the locale tag`,
`ui text: current language defaults to English, switches and falls back to EN`,
`ui text: RU strings stay within fixed-slot budgets`,
`ui text: RU validation and notices are Cyrillic`,
`ui text: brand fonts have Cyrillic glyphs for RU keys`; integration:
`ui language: the setting round-trips through a PropertiesFile and never touches the edit or
recipe` (канон — гейт 2 на 105: Release 12/12 + ASan 12/12).
