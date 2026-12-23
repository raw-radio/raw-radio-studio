# Ручное тестирование P4: метры мастера (LUFS-M), отчёт рендера и render hardening

Практический чек-лист ручной приёмки **пакета P4** (`PLAN_STUDIO_LEVEL.md` §5; контракт —
[`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.13 FR-MST-1…7, FR-AB-1…5): луфс-метр мастера с моментом
**LUFS-M**, отчёт мастеринг-рендера (`<name>.report.json`) с версиями плагинов и фоновым замером,
явная ошибка замера, отмена во время замера/рендера, транзакционная установка WAV+отчёта;
**P4-2:** CLI-валидация mastering-флагов, выбранные треки (`--tracks`), прогресс/Cancel
одиночного экспорта и региона, NFC-имена и ±1 мс.
**P4-3a/3b:** модель эталона + reference A/B core — `AbReferencePlugin` (read-only стриминг в
синхроне, equal-gain crossfade, attenuation-only match), `Session` A/B API, фоновый замер с
offline isolation/restore и post-master transform, Edit lock, `"ab"` в отчёте только по явному
snapshot; UI A/B — **P4-3c (pending)**.

Основа: `src/studio/RenderReport.{h,cpp}`, `src/studio/WavExport.{h,cpp}`,
`src/studio/ExportCli.h`, `src/studio/ExportSelection.h`, `src/studio/UnicodeNfc.h`,
`src/studio/WavRenderStage.h`, `src/studio/AbReferencePlugin.{h,cpp}`,
`src/studio/AbCrossfade.h`, `src/studio/Session.{h,cpp}`,
`src/ui/RegionExportOutcomeUi.h`, `src/ui/MasterMeterModel.h`, `src/ui/MixerLayout.h`,
`src/ui/MixerPanel.cpp`, `src/ui/UiText.{h,cpp}`, `EPIC9_GAPS.md` §5.6.

**Статус пакетов (2026-12-23):**

| Пакет | Содержание | Статус |
|---|---|---|
| **P4-1** | LUFS-M (5-я строка master-метра), `masterChain[].version`, фоновый замер/отчёт (`ok`, `measured:null`+`measureError` при ошибке), `Handle::getStage()`/`getReportProgress()`/`cancelAndWait()`, транзакционная установка WAV+report (`installPairAtomically`) | **доставлено merge `efd5a36`** (ветка `feat/p4-1-meter-report` от `main` `0c91e0c`: `db548c0` + `c6f3813` + `bd0a231`; ревью 1-й раунд `approve with comments` на `db548c0` → фикс `c6f3813` → дельта `approve with comments` → тест-миноры `bd0a231`; гейт ASan на `c6f3813` 12/12 `454.67 s`, на `bd0a231` 12/12 `457.68 s` (105; инкрементальная сборка); unit 246 / 183 268; Release targeted 103/103 (5 043), вкл. `mastering render*` 7/7 (168); Mac fast-set 3/3, `--i18n` OK, `add_test=12`); в установленную `f52f156` не входит |
| **P4-2** | render scope/CLI validation (`ExportCli.h`), `--tracks` для `--export-session`/`--export-regions` + `selection` в отчёте, прогресс/Cancel одиночного экспорта и региона (`RegionExport::ExportControl`, `RegionExportOutcomeUi.h`, `WavRenderStage.h`), NFC (`UnicodeNfc.h`) и ±1 мс; follow-up'ы P4-1 m2/m4/m6 | **доставлено merge `36f2f9a`** (ветка `feat/p4-2-render-hardening` от `main` `524bd32`: `e8a5dae` + фиксы ревью `2d63dde`, `99b3a66`, `e0f07df`, `fa5f1be`; ревью `code-reviewer`: 1-й раунд `approve with comments` → `changes requested` ×3 (NFC CCC не по `UnicodeData`; post-join `failed` race в `MainComponent`; классификация отмены региона по флагу) → финал `approve with comments` на `fa5f1be`; гейт ASan на `fa5f1be` 12/12 `466.22 s` (105; сборка `569 s`); unit Mac 252 / 183 560, 105 Release 252 / 183 573; targeted `region export*, WavExport*` 13/13 (322); регресс 95/95 (4 843); Mac fast-set 3/3, `--i18n` OK, `add_test=12`); в установленную `f52f156` не входит |
| **P4-3a** | модель A/B эталона: discovery/metadata, attenuation-only loudness matching, JSON snapshot | **доставлено merge `d94d6c8`** (ветка `feat/p4-3a-ab-model` от `main` `71bbe68`: `4af07a3` + `8888fd8`) |
| **P4-3b** | reference A/B core: `AbReferencePlugin` (read-only streaming sync/equal-gain crossfade), `AbCrossfade.h`, `Session` API/`ensureMasterAbPlugin`/transient A/B, фоновый замер с offline isolation/restore и post-master transform, Edit lock, `"ab"` в отчёте только по явному snapshot (FR-AB-1…5 core) | **доставлено merge `bf40b03`** (ветка `feat/p4-3b-ab-plugin` от `main` `d94d6c8`: `a56a8c5` + фиксы ревью `a755850`, `858b600`, `b3642ec`; ревью `changes requested` ×3 → `approve with comments` на `b3642ec`; гейт ASan на `b3642ec` 12/12 `492.68 s` (105; сборка 1140 s); unit 258 / 185 834, `A/B reference:*` 16/4 753; регресс зелёный; Mac fast-set 3/3, `--i18n` OK, `add_test=12`) |
| **P4-3c** | UI A/B (панель/переключатель/provenance/дельта/measuring-состояния, i18n, manual checklist) | **pending** |
| **P4-4** | путь к −13.5 LUFS (brickwall-лимитер), mastering UI, FR-MM-15 VST-набор, docs | **pending** |

**Сборка:** установленная сборка `f52f156` (devops, 2026-12-21) **P4-1, P4-2 и P4-3a/3b не
содержит** — приёмка P4-1 и P4-2 идёт на сборке из `main` `bf40b03`+ или новой dmg (по решению
владельца, после P4); A/B UI (P4-3c) ещё не входит — приёмка A/B по `[4-3b]` только после
P4-3c. Факты — `HANDOFF_MIX_MASTERING.md` §1, §7.25, §7.26, §7.27.

**Безопасность:** всё делать на **копиях** в `$TMPDIR/raw-radio-p4/`; оригиналы `~/concerts/*`
и релиз не трогать; существующий файл в `studio/Renders/` — только копия.
```bash
W="${TMPDIR%/}/raw-radio-p4"; mkdir -p "$W"
cp -R ~/concerts/rap-061226-nik-7 "$W/rap-p4"          # малая копия (3 трека)
SETTINGS="$HOME/Library/Application Support/raw-radio-studio/raw-radio-studio.settings"
cp "$SETTINGS" "$W/settings.backup.xml"
```

**Что нужно для ручной проверки:** копия сессии/концерта с мастер-цепью (хотя бы один плагин —
built-in или external), транспортом (слышен звук), доступ к `studio/Renders/` копии проекта и
`jq`/`python3` для чтения `*.report.json`.

---

## 1. Master-метр: 5 строк с LUFS-M (`[4-1]`, FR-MST-1)

- [ ] `[4-1]` **Пять строк на master-стрипе:** при открытой сессии в микшере на мастер-стрипе
      видны строки **LUFS-I**, **LUFS-S**, **LUFS-M**, **TP**, **LRA** (+ GR лимитера). В
      русском интерфейсе метка `LUFS-M` та же (ключ `Master_MeterMomentary`, EN/RU `LUFS-M`).
- [ ] `[4-1]` **Живые значения:** при проигрывании значения **M** двигаются быстрее `S`/`I`
      (моментальный замер ~400 мс); на паузе/тишине/без доступных чтений показывается `--.-`
      (невалидное значение), остальные — как раньше (`--.-`/`-inf`).
- [ ] `[4-1]` **Reset meter:** кнопка сбрасывает integrated/S/M; **M** после сброса обновляется
      заново только при наличии сигнала.
- [ ] `[4-1]` **Бюджет вёрстки (45 px = 5×9):** на компактных стрипах (узкое окно/низкая
      высота) блок метра занимает **45 px** и не налезает на фейдер/лимитер; проверьте
      обычный и минимальный размеры окна микшера, на master-стрипе — то же.
- [ ] `[4-1]` **Регресс P3:** LUFS-I/LUFS-S/TP/LRA, GR лимитера, Reset meter и bypass метра в
      офлайн-рендере работают как раньше; метр по-прежнему не пишется в рецепт/сцену/отчёт.

## 2. Отчёт рендера: `version` и `ok` (`[4-1]`, FR-MST-6)

- [ ] `[4-1]` **Файл отчёта:** выполните экспорт (region/session) в копии проекта; рядом с WAV
      появился `<name>.report.json`, внутри — `ok`, `measured`, `targets`, `masterChain`,
      `studioVersion`, `utcDate`, `scope`/`region`/`scene` (как раньше).
- [ ] `[4-1]` **`"ok": true`:** при успешном замере `jq '.ok' <name>.report.json` → `true`,
      `measured.integratedLufs`/`truePeakDb`/`samplePeakDb` заполнены, `measureError` отсутствует.
- [ ] `[4-1]` **Версии в `masterChain`:** у каждого плагина мастер-цепи есть `version`:
      - built-in — версия студии (совпадает с `studioVersion` / `--version`);
      - external — версия из дескриптора плагина (`desc.version`), если плагин её отдаёт;
      - если плагин версию не отдаёт — строка `"unknown"` (не пустая);
      - системные плагины (`rrsMonitorLimiter`, `rrsLoudnessMeter`, `level`) в `masterChain`
        по-прежнему **не попадают**.
- [ ] `[4-1]` **Сравнение с `--measure`:** `raw-radio-studio --measure <name>.wav` даёт те же
      числа (в пределах ранее принятого допуска).

## 3. Фоновый замер и стадии (`[4-1]`, FR-MST-4/6)

- [ ] `[4-1]` **UI не зависает:** на большом проекте (концерт) во время экспорта окно
      остаётся отзывчивым (перетаскивание/клики/статус обновляются), нет «заморозки» на время
      замера файла; статус/этап прогресса движется (`rendering` → `measuring` → `done`), а не
      прыгает из «рендер» сразу в «готово».
- [ ] `[4-1]` **WAV появляется только парой с отчётом:** в `studio/Renders/` конечный WAV и
      `.report.json` появляются вместе; временных `*.part-*` после завершения нет; старый
      (существовавший до экспорта) WAV/отчёт не остаётся полузаменённым при успехе.
- [ ] `[4-1]` **Повторный экспорт:** экспорт того же имени поверх существующего файла проходит
      без ошибок, старый файл заменяется, `.bak-*` в каталоге после успеха не остаётся.

## 4. Ошибка замера (`[4-1]`, FR-MST-6/7)

- [ ] `[4-1]` **Явная ошибка, не молчаливый пропуск:** если замер не удался (в тестовой сборке —
      через тест-хук/искусственный сбой; вручную — например, недоступный/битый путь при
      диагностике), результат: **WAV валиден** (открывается/играет), отчёт есть,
      `jq '.ok'` → `false`, `jq '.measured'` → **`null`** (JSON null, не отсутствие поля),
      `jq '.measureError'` → непустая текстовая строка; завершение сообщает неуспех
      (callback `success=false`), в статусе — ошибка, а не «готово».
- [ ] `[4-1]` **Старый отчёт цел:** если экспорт с ошибкой замера идёт поверх существующего
      отчёта, он заменяется только целиком (не обрезан, не пустой); при отмене/сбое до
      финального rename старый файл не тронут.

## 5. Отмена во время `measuring`/`rendering` (`[4-1]`, FR-MST-4)

- [ ] `[4-1]` **Cancel во время замера:** запустите экспорт на длинном проекте и нажмите
      `Cancel` в фазе `measuring` (статус/прогресс замера) — временный WAV/отчёт удалены,
      **старый** файл в `studio/Renders/` цел, новых файлов нет, статус — отменено.
- [ ] `[4-1]` **Cancel во время рендера:** то же в фазе `rendering` — временных файлов нет,
      старый файл цел.
- [ ] `[4-1]` **Handle и повторная отмена:** отмена при живом Handle доставляет завершение
      (UI не зависает в «рендерится»), повторный `cancelAndWait` (в тестах — повторная
      отмена) не падает/не блокирует; после отмены можно снова запустить экспорт.
- [ ] `[4-1]` **Метроном:** если метроном был включён, после отмены/ошибки/успеха он
      восстановлен (щелчки/подсветка снова идут как до рендера); во время рендера метроном
      не слышен.

## 6. Render scope, CLI, прогресс/Cancel, NFC и ±1 мс (`[4-2]`, FR-MST-3/4/5/7)

CLI-проверки — на бинаре сборки из `36f2f9a`+ (GUI не запускается):

- [ ] `[4-2]` **CLI validation:** `--normalise-lufs -14` без `--export-session`/`--export-regions`
      → exit 2, `error: --normalise-lufs need --export-session or --export-regions`; то же для
      `--true-peak -1`, `--plain-render` и комбинаций (`--normalise-lufs/--true-peak`);
      `--version` → 0; `--version --true-peak -1` → 2; `--list-plugins --plain-render` → 2;
      `--measure <file.wav> --normalise-lufs -14` → 2; `--plain-render` вместе с
      `--normalise-lufs`/`--true-peak` (при наличии render-флага) → ошибка конфликта.
- [ ] `[4-2]` **Selected tracks (`--tracks`):** `--open-project <сессия> --export-session <out.wav>
      --tracks 1,2` — WAV содержит только выбранные треки (+ return-треки кью-миксов); отчёт
      `*.report.json` содержит `"selection": { "kind": "tracks", "trackNumbers": [1, 2] }`; без
      `--tracks` объекта `selection` в отчёте нет. То же для `--export-regions <dir> --tracks 1,2`.
      `--tracks 99` → exit 2 `error: --tracks: track 99 does not exist (1..N)`. Несуществующий
      выбранный трек (stale-список) → `The selected tracks do not exist in this session.` до
      создания каталога/файлов.
- [ ] `[4-2]` **Прогресс/Cancel одиночного экспорта:** «Export WAV» → модальное окно с прогрессом
      и кнопкой Cancel: стадии `Rendering WAV...` → `Measuring loudness and true peak...` (RU:
      «Рендер WAV...» → «Измерение громкости и true-peak...»). Cancel во время рендера/замера →
      отмена за ≤ 1 с, в `studio/Renders/` нет частичных файлов и temp, старый файл/отчёт не
      тронуты, статус «Export cancelled» / «Экспорт отменён» (без success-тоста), метроном/плеер
      восстановлены.
- [ ] `[4-2]` **Cancel после завершения:** если к моменту нажатия Cancel файл уже записан (`done`),
      экспорт завершается успехом (не «отменён»), файл и отчёт на месте.
- [ ] `[4-2]` **Ошибка важнее отмены:** если рендер/замер упал, ошибка показывается как ошибка (не
      маскируется под «Export cancelled»).
- [ ] `[4-2]` **Прогресс/Cancel региона:** в панели Markup экспорт отмеченных регионов показывает
      прогресс/Cancel-диалог; Cancel останавливает батч (следующие регионы не рендерятся), удаляет
      temp, старые файлы/отчёты не тронуты; реальная ошибка/успех классифицируются по фактическому
      результату (success / cancelled / error).
- [ ] `[4-2]` **NFC-имена:** регион с кириллической меткой (и NFD-, и NFC-написанием одной и той
      же метки) → файл в NFC-имени и отчёт `region`/`scene` в NFC; коллизия двух меток,
      различающихся только NFD/NFC, обрабатывается как коллизия имён; имя и отчёт не зависят от
      платформы.
- [ ] `[4-2]` **±1 мс:** длительность региона в отчёте (`region.start`/`region.end`,
      `durationSeconds`) совпадает с границами региона в `record.json` в пределах ±1 мс (для
      48 кГц — ≤48 кадров).
- [ ] `[4-2]` **RU-строки:** в русском интерфейсе диалог показывает «Рендер WAV...», «Измерение
      громкости и true-peak...», «Экспорт отменён» (EN: `Rendering WAV...`, `Measuring loudness
      and true peak...`, `Export cancelled`).

## 7. A/B против эталона — reference A/B core (`[4-3b]`, FR-AB-1…5)

> **Статус:** core доставлен (`d94d6c8` + `bf40b03`); **UI A/B (P4-3c) — pending**, поэтому
> ручная проверка панели/переключателя/provenance/дельта-индикации/measuring-состояний
> выполняется после P4-3c. Ниже — API/автотесты и что проверить после UI.

- [ ] `[4-3b]` **Автотесты (на сборке из `main` `bf40b03`+):** unit `A/B crossfade math…` и
      integration `A/B reference:*` — **16 кейсов (4 753 assertions)** (база + review):
      `load is read-only and leaves cm root untouched`, `switching mix/reference is
      sample-aligned and click-free`, `matched loudness equalises integrated readings and
      reports deltas`, `never enters render, stems, recipe or scene`, `state is not persisted
      across save/open`, `render report includes ab block only for matching scope`, `master
      chain full refuses A/B loading cleanly`, `cancel/timeout of measurement leaves no
      temporary deliverable` + offline playback/Solo/bypass isolation, ±6 dB/pan/asymmetric
      stereo/mono + automation/mute refusals, sample-rate 44.1/96 + reverse order, edit lock
      guard sweep (clip/marker/automation/undo/cue/submix/setMonitoringBypass/
      setTrackMakeupDb/metronome), late mute, loader failure, NaN range/NFC. Приёмка — прогон
      `ctest -R "A/B reference"` / targeted на сборке из `bf40b03`+.
- [ ] `[4-3b]` **Эталон read-only:** загрузка эталона (`<cm-project>/master/*.wav` или
      `mix/*.wav`, либо пользовательский WAV) не создаёт копий в `<cm-project>`/`record`
      root, не меняет `master/` или `mix/`; после `clearAbReference` состояние A/B исчезает.
- [ ] `[4-3b]` **Изоляция от доставки (после UI P4-3c):** эталон не попадает в рендер
      (`--export-session`/`--export-regions`), стемы, `tracksToDo`, рецепт/сцену/`notes`,
      `masterChain` отчёта; `*.report.json` содержит блок `"ab"` только при явно переданном
      валидном snapshot (иначе поля нет — не из глобального состояния); после экспорта A/B
      возвращается в **Mix** (`stopAbForRender`→Mix; Reference после экспорта не
      восстанавливается).
- [ ] `[4-3b]` **Отказы до мутаций:** при master volume/pan automation points/recording/
      mode≠read замер отказывает с `Disable master volume/pan automation before an A/B
      measurement.`; при `masterMuted` — `The master is muted: unmute it before an A/B
      measurement.`; при полной мастер-цепи загрузка A/B отказывает (`master chain is
      full…`, fail-closed; старый 16-plugin проект открывается с warning, A/B — постоянный
      system-slot → 12 user slots).
- [ ] `[4-3b]` **Edit lock во время замера:** на время активного A/B-замера мутации сессии
      отклоняются (`Cannot modify the session while an A/B measurement is running.`,
      `lastError` совпадает); разрешены `cancelAbMeasurement`/`close`/A-B-управление/const
      getters/`setSelectionSeconds`/`clearSelection`/`setAutosaveIntervalSeconds`/
      `setPresetDirectory`; autosave/save пропускаются; отмена/прогресс ≤1 с (кроме длинного
      прохода `measureFile`), временные файлы не остаются.
- [ ] `[4-3b]` **После UI P4-3c (панель/переключатель/provenance/дельта/measuring):**
      загруженный эталон показывает provenance (имя/дата/измеренные LUFS/TP) и не путается с
      миксом; переключение Mix/Reference — жест, тот же музыкальный момент; ΔLUFS/ΔTP и
      measuring-состояния видны, `cancel` работает; ручная проверка **click-free** на реальном
      устройстве и опциональный M2-кейс с разными уровнями mix/ref — после UI.
- [ ] `[4-3b]` **Известные ограничения (не баг приёмки):** clip-плагины/инструменты вне v1;
      `storeMonitorLimiterState`/`loadMonitorLimiterState`/`ensureAudioDeviceOpen` (+
      editor-хелперы) ещё без guard или private; часть cue/convert guard-тестов слабая;
      `close()` при активном замере и `routingSavePending` может потерять отложенный routing;
      guard на transport-мутаторах (play/pause/stop/…) fail-closed — UI P4-3c учитывать;
      Windows-ветка не собиралась (POSIX); `stopAbForRender()`→Mix (Reference после экспорта
      не восстанавливается).

## 8. Ограничения P4-1 (ожидаемое поведение, не баг приёмки)

- A/B против эталона (`FR-AB-1…5`) ещё нет — **P4-3**; полей A/B в `*.report.json` нет.
- Dither по умолчанию **выключен** (24-бит) и пишется как `targets.dither`; подтверждение
  владельца (R6-9) — открыто.
- Crash между двумя rename (WAV установлен, отчёт — ещё нет) оставляет `*.bak-<uuid>` —
  известное ограничение (m6); авто-восстановление бэкапа не выполняется.
- Windows-ветка backup/move/restore в P4-1 (и `installAtomically` в P4-2) не собиралась/не
  тестировалась (только POSIX).
- Тест-хуки (инъекция ошибки установки/замера) доступны только в тестовых сборках
  (`RRS_STUDIO_TEST_HOOKS`), в релиз не входят.
- Ошибки движка `src/studio` в RU-интерфейсе остаются EN (P0.5b).

### Ограничения P4-2 (ожидаемое поведение, не баг приёмки)

- Диалог прогресса/Cancel создаётся только при `getPeer()!=nullptr` (в headless-тестах его нет) —
  GUI-диалоги проверяются вручную по §6.
- `isRegionExportCancelledError` матчит суффикс `Cancelled` — форма `NotCancelled`/
  `OperationCancelled` может быть принята за отмену (follow-up, не блокер).
- UI-wiring тест `MarkerListPanel::exportRegion` отсутствует — покрыт только pure-классификатор
  `RegionExportOutcomeUi.h`.
- `Main_ExportFailed` при пустом `{error}` показывает пустой текст ошибки (follow-up).
- Windows-ветка `installAtomically` не собиралась/не тестировалась (POSIX only).

## 9. Автотесты (справочно)

```bash
scripts/local-macos-build.sh --test              # fast-set 3/3
python3 tools/check_ui_ascii.py src --i18n       # ui-ascii: OK / ui-i18n: OK
# канон: гейт ASan на 105 — ctest 12/12
```

**Факт P4-2 (`fa5f1be`, ветка `feat/p4-2-render-hardening` от `main` `524bd32`, доставлено
`36f2f9a`; автор/ревьюер `[прогон]`/`[отчёт]`):** ветка: `e8a5dae` + фиксы ревью `2d63dde`,
`99b3a66`, `e0f07df`, `fa5f1be` → merge `36f2f9a` (`--no-ff --signoff`; 22 файла; новые
`src/studio/ExportCli.h`, `src/studio/UnicodeNfc.h`, `src/studio/WavRenderStage.h`,
`src/ui/RegionExportOutcomeUi.h`; `src/studio/ExportSelection.h` изменён). Ревью `code-reviewer`:
1-й раунд `approve with comments` → `changes requested` ×3 (NFC CCC не по `UnicodeData`; post-join
`failed` race в `MainComponent`; классификация отмены региона в `MarkerListPanel` по флагу вместо
`Outcome`) → финал `approve with comments` на `fa5f1be`. Гейт: ASan на `fa5f1be` **12/12
`466.22 s`** (105; инкрементальная сборка `569 s`; integration `416.24 s`, unit `3.42 s`;
промежуточные фиксы `2d63dde`/`99b3a66`/`e0f07df` — `467.33`/`467.86`/`468.45 s`, не канон).
Локально: unit Mac **252 / 183 560**, 105 Release **252 / 183 573**; targeted `region export*,
WavExport*` **13/13 (322)**; регресс **95/95 (4 843)** (`mastering render*, master loudness*,
master chain*, stems export*, region scenes*, live region scenes*, mix scenes*, mix recipe*, clip
plugins in scenes*, automation:*`); Mac fast-set 3/3, `--i18n` OK, `add_test=12`. Follow-up'ы:
см. §8 «Ограничения P4-2».

**Факт P4-1 (`bd0a231`, ветка `feat/p4-1-meter-report` от `main` `0c91e0c`, доставлено
`efd5a36`; автор/ревьюер `[прогон]`):** unit **246 / 183 268**; Release targeted **103/103
(5 043)**, вкл. `mastering render*` **7/7 (168)**; Mac fast-set 3/3, `--i18n` OK, `add_test=12`.
Гейт: ASan на `c6f3813` 12/12 `454.67 s`, на `bd0a231` **12/12 `457.68 s`** (105; инкрементальная
сборка). Ревью: 1-й раунд `approve with comments` на `db548c0` → фикс `c6f3813` → дельта
`approve with comments` → тест-миноры `bd0a231`. Файлы (13): новые `src/studio/RenderReport.{h,cpp}`;
изменены `CMakeLists.txt`, `src/studio/WavExport.{h,cpp}`, `src/ui/{MasterMeterModel,MixerLayout}.h`,
`src/ui/MixerPanel.cpp`, `src/ui/UiText.{h,cpp}`, `src/ui/UiTranslationsRu.cpp`,
`tests/test_studio.cpp`, `tests/test_integration.cpp`. Follow-up'ы: m2 (stale-комментарий
`WavExport.h`, в P4-2), m4 (error-пути `installAtomically`, P4-2/следующий пакет), m6 (crash между
rename — известное ограничение), Windows-ветка не собиралась.


**Факт P4-3a/3b (`b3642ec`, ветка `feat/p4-3b-ab-plugin` от `main` `d94d6c8` (P4-3a модель
`d94d6c8`), доставлено `bf40b03`; автор/ревьюер `[прогон]`/`[отчёт]`):** `a56a8c5` + фиксы
ревью `a755850`, `858b600`, `b3642ec` → merge `bf40b03` (`--no-ff --signoff`; 17 файлов,
+5 173/−34; новые `src/studio/AbReferencePlugin.{h,cpp}`, `src/studio/AbCrossfade.h`). Ревью
`code-reviewer`: 1-й раунд `changes requested` (M1 offline isolation/restore; M2 master
gain/pan; M3 sample-rate race; M4 Edit not guarded) → `a755850` → дельта `changes requested`
(M2 блокер: master automation/побочные эффекты `setParameter`; M4 неполный; `error`
out-параметр; ложноположительный `mutError`; тесты) → `858b600` → дельта `changes requested`
(M4: `setMonitoringBypass`/`removeInstrument`/`convertTrackToMidi`/cue/submix/send/
`setTrackMakeupDb`/метроном/presets/routing persist; `&error`; тесты) → `b3642ec` → дельта
`approve with comments` (блокеров/мажоров нет). Гейт ASan на `b3642ec` (105, инкрементальная
сборка 1140 s): **12/12 `492.68 s`** (integration `442.46 s`, unit `3.45 s`; на `858b600`
490 s — не канон); targeted `A/B reference:*` 16/4 753, `master chain*` 3/111, `master
loudness*` 1/549, unit `A/B *` 6/2 258. Числа Release (105): unit **258 / 185 834**, `A/B
reference:*` **16 / 4 753**, регресс зелёный (`master loudness*` 1/549, `master chain*`
3/111, `bypass: monitoring bypass*` 2/58, `WavExport*` 7/138, `mastering render*` 7/168,
`region export*` 6/184, `mix recipe*` 24/1 292, `mix scenes*` 13/441, `automation:*` 37/2 011,
`markup:*` 23/612, `clip plugins*` 8/597, `Epic 4*` 6/169, `offline export restores*` 1/15);
Mac fast-set 3/3, `--i18n` OK, `add_test=12`. Follow-up'ы: см. §7 «Известные ограничения».
