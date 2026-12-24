# Ручное тестирование P1: точные сцены плагинов v3, bypass, клипы, verify и WavExport

Практический чек-лист ручной приёмки **пакета P1** (`PLAN_STUDIO_LEVEL.md` §2, коммиты `864029c`
… `24e326e`, merge `e12d9f2`): точные структурные сцены (`pluginsExact`), per-plugin и
временный monitoring bypass, `clipEdits` (pan/gain/offset/pitch), split/duplicate клип-плагинов,
`--verify` multi-clip/return/relative, `WavExport` в непустую папку, перенос настроек (API).
Основа: `src/studio/MixRecipe.h`, `MixRecipeApply.cpp`, `Session.h`, `PluginSettingsTransfer.h`,
`src/ui/FxPanel.cpp`, `src/ui/MixerPanel.cpp`, `src/main.cpp`, `EPIC9_GAPS.md` §5.4s.

**Сборка:** на момент записи P1-сборка/установка **не выполнялась** (установленный
`/Applications/raw-radio-studio.app` — это сборка P0.5, `c8c35b7`); после сборки/установки P1
впишите фактические dmg/sha256 в `HANDOFF_MIX_MASTERING.md` §1 и проверьте здесь. Проверка
версии/символов: `raw-radio-studio --version`; в бинаре должны быть символы
`PluginSettingsTransfer` / `setMixScenes` (P1). **Не выдумывать sha — заполнять по файлу.**

**Безопасность:** всё делать на **копиях** в `$TMPDIR/raw-radio-p1/`; оригинал
`~/concerts/concert-2026-12-12` и релиз не трогать.
```bash
W="$TMPDIR/raw-radio-p1"; mkdir -p "$W"
cp -R ~/concerts/concert-2026-12-12 "$W/concert"   # или минимальная копия с 2 регионами
```

**Что нужно для ручной проверки:** копия концерта (Doob-регион + new-bands-регион), 2–3 реальных
плагина (VST3/AU — из `--list-plugins`), копия 2–3 аудиоклипов на одном треке (split / duplicate),
CLI `raw-radio-studio --open-project <copy> --verify`.

---

## 1. P1-3: точные сцены — Doob и new-bands в одном Edit

**Подготовка:** откройте копию концерта в студии, включите **Scenes follow regions** (P0-3) или
переключайте сцены вручную. Убедитесь, что для Doob-региона и new-bands-региона есть сцены (или
создайте их: **Store current mix as scene**; новая сцена должна записаться как `version: 3`,
`pluginsExact: true`, `enabled: false` где выключено).

- [ ] **Doob-сцена:** откройте/примените сцену Doob-региона → на mic-треке стоят Doob mic-FX
      (например, `AUHipass`/EQ/комп), на дрэм-треках — Doob-цепочки, aux-шина — Doob-цепочка.
- [ ] **new-bands-сцена:** переключитесь на сцену new-bands-региона → цепочки **заменились
      точно**: mic FX Doob удалены, если их нет в new-bands; new-bands дрэмы/aux встали; ничего
      лишнего не осталось.
- [ ] **Обратно на Doob:** переключение точное и идемпотентное (повторное применение той же сцены
      не плодит плагины и не меняет микс).
- [ ] **Лишние плагины удаляются:** вручную добавьте на трек/клип лишний плагин, примените
      точную сцену — плагин удалён (undo возвращает).
- [ ] **Недостающие вставляются:** вручную удалите плагин из сцены, примените сцену — плагин
      вернулся с `state`/`params`/`enabled`.
- [ ] **`persist=false` не пишет проект:** `--export-regions` или live-переключение региона на
      копии не меняет `session.tracktionedit` на диске (снимок sha/mtime до и после — неудачный
      структурный шаг не должен переписывать файл); после явного Save — меняет.
- [ ] **Откат (rollback):** сцена добавила плагин, затем откат к Base (рендер/guard) — добавленный
      плагин удалён, удалённые возвращены.
- [ ] **Монитор-лимитер/метр не тронуты:** `rrsMonitorLimiter`/`LevelMeterPlugin` в мастер-цепи
      остаются после любого переключения сцены.
- [ ] **Ёмкость клипа:** сцена с 5+ клип-плагинами: лишние сверх 5 отклоняются/предупреждаются
      после удаления лишних (сначала освобождается ёмкость, потом вставка).
- [ ] **Старые v1/v2 сцены:** применяются разреженно (без удаления лишних плагинов) и **не
      переписываются** при применении/рендере.
- [ ] **Параметры built-in при переключении сцен (FX-фикс `833cf2f`):** открыть окно FX на
      built-in трека → слайдеры сразу показывают текущие значения; переключить регион/сцену →
      значения слайдеров обновляются автоматически (в т.ч. transient `persist=false` и
      `--export-regions`); undo/redo обновляет значения одним шагом; во время drag строки
      фоновый poll её не перезаписывает.

## 2. P1-4: bypass — per-plugin и monitoring (A/B)

**Per-plugin (в данных микса):**
- [ ] В окне **FX** выберите плагин цепи → кнопка **`Bypass`** (RU: `Обход`) выключает его:
      строка приглушена, бейдж **`BYP`** (`ОБХ`), статус `Bypass toggled: <name>`; кнопка
      становится **`Enable`** (`Включить`) и возвращает плагин.
- [ ] Тумблер — **один undo-шаг** (`Cmd/Ctrl+Z` возвращает), состояние сохраняется в проекте/сцене
      и переживает перезапуск/повторное открытие (reopen).
- [ ] Сцена, сохранённая с выключенным плагином, содержит `enabled: false`; применение точной
      сцены снова выключает/включает плагин (exact ставит `enabled` и для `true`); разреженная
      v1/v2-сцена поле `enabled` не трогает.
- [ ] Выключенный плагин **не звучит** при проигрывании, но возвращается при `Enable`.

**Monitoring bypass (временный, не в рендере):**
- [ ] В микшере на стрипе трека — чип **`B`**: клик → все эффекты этого трека (включая плагины его
      клипов) выключены для прослушивания; чип активен (цвет accent); повторный клик возвращает
      прежнее состояние `enabled` у каждого плагина.
- [ ] Глобальный чип **`FX BYP`** (RU: `ОБХОД FX`) в шапке микшера → все треки + инструменты +
      клипы + мастер выключены; появляется баннер **`MONITOR BYPASS - not in render`** (`ОБХОД
      МОНИТОРИНГА - не в рендере`); повторный клик возвращает.
- [ ] **Монитор-лимитер и метр** (`rrsMonitorLimiter`, `LevelMeterPlugin`) **не выключаются**
      даже при `allFx` — защита выхода работает.
- [ ] Bypass **не создаёт undo и не пишет** проект; `Save` во время активного bypass **снимает**
      его перед записью (состояние не утекает в проект); экспорт/рендер и закрытие сессии тоже
      снимают bypass; офлайн-рендер идёт по состоянию микса (`enabled` из Edit), а не по
      мониторинговому режиму.
- [ ] Во время playback с активным bypass autosave пропускается; при снятии — обычное поведение.
- [ ] Перезапуск/reopen: после сохранения проекта с выключенным per-plugin плагином состояние
      сохраняется, временный monitoring bypass — нет (его не было в проекте).

## 3. P1-1: клипы — clipEdits и split/duplicate

- [ ] На аудиоклипе измените **pan / gain / offset / pitch** через Session API или `--apply-mix`
      с `clipEdits[]` (GUI-контролов пока нет): значения применяются, переживают Save/reopen, undo
      возвращает (одна транзакция на значение, равное значение — no-op).
- [ ] Сцена/рецепт v3 содержит `clipEdits[]` с `trackIndex`, `clipId` и только отличающимися
      полями; `--apply-mix` применяет `clipEdits`, idempotent, `persist=false` не пишет проект;
      отсутствующий клип: required → ошибка до мутаций, optional → warning + skip.
- [ ] **Split** клипа с клип-плагинами: плагины перенесены; оригинал сохраняет свой `clipId`, копия
      получает **новый** `clipId` (сцена по старому `clipId` адресует оригинал).
- [ ] **Duplicate** клипа: список клип-плагинов скопирован, у копии новый `clipId`; оба клипа
      звучат с плагинами.

## 4. P1-1: `--verify`, `WavExport`, headless reopen, сироты

- [ ] **Multi-clip:** `raw-radio-studio --open-project <copy> --verify` на копии со split/dup
      клипами и return-треком шины → `"ok": true`; поля `checks.everyChannelHasClips`,
      `checks.nonReturnTracks`, `checks.returnTracks`, `checks.totalClips` присутствуют;
      `checks.oneClipPerTrack` = `everyChannelHasClips`.
- [ ] **Return-трек** не считается каналом; при удалении канала/файла verify по-прежнему `fail`.
- [ ] **`relativeSources` информационный:** Edit из recording-root (relative sources) проходит
      verify (`ok: true`); `clips.relativeSources`/`checks.noRelativeSources` заполнены, но в `ok`
      не входят.
- [ ] **WavExport в непустую папку:** выберите существующий WAV назначением рендера → файл
      заменён одним валидным RIFF (ffprobe/открытие — без второго заголовка; размер/длительность
      корректны); при сбое рендера (например, отмена/ошибка) прежний файл остаётся целым, temp
      не остаётся.
- [ ] **Headless reopen missing external:** откройте headless проект с external-плагинами →
      после скана missing-плагины восстановлены (не остаются missing/bypass); скан не
      запускается повторно, если он уже завершён (`hasCompletedScan`; заполненный known-list не
      считается завершённым сканом).
- [ ] **Сироты сцен:** удалите регион с сценой → сцена/аудит-файл удалены; undo возвращает.

## 5. P1-5: перенос настроек/цепей (API; UI-команд пока нет)

- [ ] Через Session API (`applyPluginSettingsToScenes` / `applyChainToScenes`): перенос настроек с
      одного региона на однотипные сцены группы — одна undo-транзакция, после переключения сцены
      настройки на месте; `skipped`/`incompatible` попадают в отчёт (не молча).
- [ ] `applyPluginSettingsToTrack` / `applyChainToTrack`: перенос на живой трек — один save/undo,
      совпавшие инстансы переиспользуются, при несовместимости/ошибке — откат без сохранения и
      предупреждение.
- [ ] `setMixScenes(map<int,String>)` — batch-запись нескольких сцен = одна undo-транзакция + аудит-файлы.
- [ ] **UI-команд/пикера `Copy settings`/`Paste settings` пока нет** — это P3-3 (не баг приёмки).

## 6. Регресс P0.5 (язык)

- [ ] Переключение `Системный / English / Русский` и prompt о перезапуске работают как раньше;
      новые ключи P1 (`Fx_BypassButton`, `Fx_EnableButton`, `Fx_BypassedBadge`,
      `Mixer_FxBypassChip`, `Mixer_MonitorBypassBanner` и др.) переведены в RU и не обрезаются в
      бюджетах (чипы 68 px, кнопки 168 px, статус 22 px).
- [ ] `python3 tools/check_ui_ascii.py src --i18n` → `ui-ascii: OK` / `ui-i18n: OK`.

## 7. Известные ограничения P1 (ожидаемое поведение, не баг приёмки)

- лишний change/undo при выставлении равного значения в exact-sends/equal setters;
- residual automation cleanup;
- redo после rollback;
- autosave пропускается, пока monitoring bypass активен во время playback;
- `applyText` (сообщение);
- `relativeSources` в verify-доках — информационное поле;
- reorder сохранённой цепи плагинов вне scope; переключение сцены — серия undo-шагов
  (документировано в `RegionSceneController.h`); сцены растут на base64 state; UI-команды/пикер
  переноса настроек — P3-3; ошибки движка `src/studio` в RU-UI на сборке без P0.5b (`f52f156`)
  остаются EN; P0.5b доставлен (`a922bbe`) — в RU-UI локализуются на границе отображения
  (`MANUAL_TEST_I18N.md` §8; движок/CLI/JSON/логи — EN).

## 8. Автотесты (справочно)

```bash
scripts/local-macos-build.sh --test              # fast-set 3/3
python3 tools/check_ui_ascii.py src --i18n       # OK
# канон: гейт 2 на 105 — Release + ASan ctest 12/12
```
Unit (P1, новые): `mix recipe v3: clipEdits and plugin enabled parse strictly and stay v3`,
`mix recipe v3: pluginsExact is refused in v1/v2 and round-trips`,
`mix recipe v3: writer stays v1/v2 unless v3 data exists`,
`mix recipe v3: exact chain matching prefers exact identity and consumes duplicates`,
`plugin transfer: built-in params and external state copy by identity; mismatches are reported`,
`plugin transfer: chain copy rewrites scene JSON and keeps v3 exact flag` (всего unit: 210 /
77 791 assertions); integration — 33 новых кейса (`mix scenes v3: …`, `bypass: …`, `clip edits: …`,
`concert remap: …`, `verify: …`, `mastering render: …`, `plugin transfer: …`, `clip plugins: split
and duplicate …`).
