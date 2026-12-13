# HANDOFF — эпик 9: разметка концерта → сведение и мастеринг

> Снимок на **2026-12-13**, ветка `feat/mix-mastering`. Источник истины по **требованиям** —
> [`STUDIO_SPEC.md`](STUDIO_SPEC.md) (1.14.1), по **статусам** — [`EPIC9_GAPS.md`](EPIC9_GAPS.md),
> по **процессу** — [`DEVELOPMENT.md`](DEVELOPMENT.md) §1. Этот файл — оперативный снимок «где мы
> сейчас»; он устаревает быстрее обоих и не пересказывает спеку.
>
> **Пометки источника у чисел:** `[файл]` — прочитано в репозитории/на диске, `[git]` — `git log`/
> `git show`, `[прогон]` — отчёт агента о прогоне гейтов (здесь не перепроверялся), `[отчёт]` —
> данные владельца/ревьюера. Число без пометки — вывод из арифметики, который так и назван.

## 1. Где мы

| Что | Значение |
|-----|----------|
| Ветка / HEAD кода | `feat/mix-mastering` / **`cda2405`** — `fix(meters,arrange): keep a mono take's right channel; make Shift+wheel pan again` [git] |
| HEAD-5 (до доков) | `cda2405`, `1950aaf` (волна клипа привязана к окну), `af3a319` (docs Inputs-панели), `f538f5d` (input-метры = вход, мастер post-fader), `3c6cd03` (выбор канала для `+`, весь девайс в `Input ▾`) [git] |
| Дерево / пуш | чисто; `origin/feat/mix-mastering` = локальная ветка, неотправленных коммитов нет. Поверх `cda2405` — **только доки** (этот файл) [git] |
| Ревью | **`approve with comments` на `cda2405`** — блокеров и мажоров нет, остались MINOR/UX (§7.1) [отчёт] |
| Гейт 2 (Linux-бокс) | Release **12/12** + ASan **12/12** на `cda2405`, `rsync --no-times`; unit ≈ **156** кейсов, integration ≈ **186** [прогон] |
| CI (гейт 4) | на `cda2405` **не запускался** — политика «один прогон на финальном кандидате»; обязателен до мержа и до приёмки (§2) [файл: `DEVELOPMENT.md` §1] |
| CTest | **12** тестов (`grep -c add_test CMakeLists.txt` = 12: 2 бинаря + 10 headless-хелперов) [файл] |
| Версия | **0.1.3** (`CMakeLists.txt:23`), имя артефакта `raw-radio-studio-0.1.3-macos` [файл] |
| Спека | `STUDIO_SPEC.md` **1.14.1**; решения D26–D33 (§12 спеки) [файл] |
| Артефакт установки | `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **14 323 687 B**, sha256 `4a61d322b92125cb8af87bae9cbc5153c47c4dbd9efe9d207decc7210369bcb3`; бинарь в бандле и в `/Applications/raw-radio-studio.app` — sha256 `b5a0a711c04b89a8c51bfd2aca26ca6b7f0bcee503133d40e7df0eaadd8f6392`; версия 0.1.3, ad-hoc (без notarization), quarantine снят [файл] |
| Откатные сборки | `$TMPDIR/raw-radio-studio-rollback/`: `0aea96b8…` (13.7M) и `bd25b2405a7e344f15b729b304fab963be3682e922625ba95a64a5d1f95e540e` — ранее установленная сборка `0142bac`, 13.6M [файл] |
| Данные пользователя | `~/Library/raw-radio-studio`, `~/concerts` установкой не тронуты [отчёт] |

Чего **нет** в дереве: `MonitorPanel`, `RoutingTab` (UI-часть R4b), `studio/Renders/` (первый
потребитель — R6), авторства маркеров (разметка только рисуется) [файл: `ls src/ui`;
`EPIC9_GAPS.md` §5.4h].

## 2. Процесс — обязателен, без исключений

| # | Гейт | Кто | Доказательство |
|---|------|-----|----------------|
| 1 | Изменение сделано и самопроверено (один логический пакет, RT-safety) | автор | diff |
| 2 | **Release + ASan `ctest`** на Linux-боксе, 12/12 в обеих конфигурациях — канонические числа | автор | вывод CTest |
| 3 | **Code review `approve`** независимым `code-reviewer` на **конкретный коммит** | ревьюер | вердикт с именем коммита |
| 4 | **CI зелёный на финальном кандидате** (macOS + Ubuntu + asan) — один прогон, до мержа и до приёмки | пайплайн | run кандидата |
| 5 | **Приёмка владельцем** на упакованной сборке / реальном железе | владелец | запись в `EPIC9_GAPS.md` |
| 6 | Коммит/мерж — DCO (`git commit -s`); тег — в конце последовательности стадий | автор | git |

- `approve` выдан на коммит → **любой следующий коммит его аннулирует**; ревью идёт по дельте
  `reviewed..HEAD`.
- **Зелёный CI ≠ ревью**: гейты 2 и 4 не видят контрактных регрессий (история: R2–R4 прошли
  локальные гейты и CI, а ревью нашло блокеры B1–B4 — `EPIC9_GAPS.md` §7 «Why it is now
  mandatory»).
- Итерации — локально: `scripts/local-macos-build.sh --test` (быстрый device-free набор, секунды),
  dmg через `packaging/macos/make-dmg.sh` (такой же неподписанный, как CI). **Mac-сборка — смоук,
  не гейт**: канонические числа только с Linux-бокса.
- Артефакт: кандидат собран локально → ставится локальный dmg, его `sha256` фиксируется здесь и в
  `EPIC9_GAPS.md`; кандидат из CI → ставится артефакт прогона.

**Грабли, которые уже ломали работу:**

1. **Параллельные агенты в одном рабочем дереве** → дубли правок и чужие `reset`. Гейты гонять в
   изолированном каталоге (`~/projects/raw-radio/verify`) либо **сериализовать** пакеты.
2. **`.git/` не попадает в rsync** → HEAD на боксе проверять по содержимому (сверка sha/md5
   файла-маркера), иначе можно «успешно» прогнать гейты на старом дереве.
3. **`rsync -a --no-times`**: не переносить mtime (иначе ninja/ctest путаются в порядке сборки).

## 3. Записанный концерт `~/concerts/concert-2026-12-12`

Боевая сессия, на которой следующая стадия и проверяется.

| Что | Значение |
|-----|----------|
| Статус | `completed`, `summary.durationSec` **12 649.788** (**3:30:49**), `degradedReason: null`, `repair.required: false` [файл: `record.json`] |
| Формат | 11 каналов, **int24 / 48 kHz**, BWF, `channelLayout: mono`, устройство XR18 (CoreAudio, buffer 512) [файл] |
| Каналы | `1 bd · 2 dro · 3 tom1 · 4 tom2 · 5 hat · 6 mic · 7 git · 8 bass · 9 aux_l · 10 aux_r · 11 efir_mic` [файл] |
| Раскладка (от владельца) | **1–8 — первый бэнд** (мультитрек), **9–10 — второй бэнд** (стереопара: `studio/notes.json` → `linkGroups[0] = {id: pair_aux, kind: stereo_pair, roles: [aux_l, aux_r], trackIndices: [8, 9]}`, одна группа), **11 — `efir_mic`** (эфирный микрофон) [файл + отчёт] |
| Длины | 607 189 840 кадров на каждом канале (равны), 1 821 569 520 B на канал [файл] |
| Клипы / разметка | `clips` 11 (по одному на канал, `lengthFrames` = 607 189 840), `edits.markers: []`, `studio/notes.json.markers: []` [файл] |
| Журнал | `header 1 · frames 24 581 · xrun 23 · stop 1` (24 606 строк) [файл] |
| Телеметрия | `audioXrunCount` 23, `diskWriteErrorCount` 0, `droppedFrames` 1 127 904 (≈ 23.5 с при 48k) [файл] — это **оценка** дефицита payload против стенных часов (`ConcertRecording.cpp:1359`); файлы равной длины, `verify` ok → за доказанную потерю **не выдавать** |
| `cm-record verify` | `ok: true`, `findings: []`, warnings/errors 0 (`report/record-check.json`) [файл] |
| `sha256` файлов | в `record.json` **нет**: `files[]` = `channelIndex/path/format/dataOffset/frames/bytes`. В `rap-061226-nik-7` и `projects/lissa-day-041226/raw/recording.json` ключ `sha256` есть → GUI-путь записи хэши не считает (`buildDocument(..., withHashes)`), открытый пункт [файл] |
| Диск | логически **20.0 GB** (11 × 1.82 GB), фактически **`du -sh` = 163 GiB**; `stat` — распределено 17.1–18.5 GB на канал у 10 из 11 (ch 10 — 1.82 GB) [файл] — причина видна в коде: `ConcertRecording.cpp:2046` обрезает файл только если `targetFrames < frames` **или** `dataOffset + dataBytes != size`; здесь оба условия ложны → prealloc-хвост не освобождён (в коде комментарий ссылается на `FR-FILE-08`, в спеке такого ID нет — завести/уточнить при пакете). Долг, §7.4 |
| Что видит студия | **11 треков, 11/11 клипов разрешены, `markers: 0`, `regions: 0`** [отчёт] |

Следствие: песен не размечено **ни одной** — сведение по регионам (`FR-MM-4`: регион = единица
фокуса/сведения/рендера) начать нельзя, пока не сделана разметка (§5).

## 4. Что уже доставлено (контекст, не задачи)

| Область | Есть в дереве |
|---------|---------------|
| **R1** | read-only импорт cm-сессии (`record.json` v3 → моно-треки, маркеры/именованные регионы, `studio/` как место состояния); приёмка на реальной `lissa-day-041226` |
| **R2-A / R2b** | нативный рекордер в cm-формате (`record.json` + `journal.jsonl` + `audiofiles/NN_role.wav`, equal lengths, RF64-ремонт `WavRepair`); модель Inputs/Tracks, запись с курсора, тейки, trim, Monitor `Console`/`Studio` + гейт (сам не включается) |
| **R3** | пользовательский зум + follow (`TimelineViewState`), персист вью, rebuild из `record.json` с бэкапом, `--bench-project` (тайминги частичные) |
| **R4** | реальные стерео-метры стрипов (`MixerPanel.cpp:225`), solo с bypass в рендере, мастер-лимитер **плагином** (`LIM off` = жёсткий 0 dBFS, `LIM on` = потолок −1.0 dBFS, 0…−6; в оффлайн-рендер не попадает), экспорт сессии/региона/стемов — 24-бит WAV, у стемов есть прогресс-бар и Cancel (`MainComponent.cpp:2117`, `2126`) |
| **R4b + S1** | модель маршрутизации `REC`/`MON`/`MAIN` + tap'ы, персист в Edit-state, пресеты, аудит-копия в `studio/notes.json`; UI-строка Inputs `Rec` / `→ Track` / `Mon` (+ уровень −60…+6 дБ шаг 0.5) |
| **Gain staging** | per-track taps pre-FX / post-FX / post-fader, makeup −12…+24 дБ, подсказки (loss ≥3 dB/2 с, low input −40 dB/3 с) |
| **Классификация записи** | стартовый gap в окне **5.0 с** → `completed` + warning (не деградация), позже окна → `degraded`; `xrun` — телеметрия (HUD/журнал), потеря устройства — один модальный алерт |
| **Метры и пульт** | input-строки метрят **вход**, мастер — post-fader (`OUT L/R`); моно-тейк больше не теряет правый канал (`cda2405`, `getNumOutputChannelsGivenInputs`); `+` объявляет MODEL-трек и спрашивает канал (`3c6cd03`) |
| **Арранжмент** | бин волны клипа привязан к окну (`1950aaf`), Shift+wheel пан по **обеим** осям с видимым шагом и выключением follow (`cda2405`) |
| **Разметка** | **только отрисовка** (`87aa730`): флажок/подпись на линейке, линия/подложка на дорожках, клик в 5 px от флажка двигает плейхед. Авторства нет — `MarkerLayout.h` прямо пишет `Scope: RENDERING ONLY` |

## 5. NEXT STAGE: marker & region authoring (главный шаг)

**Зачем:** `concert-2026-12-12` приходит с `markers: 0`; без разметки нет регионов, а регион — это
единица фокуса/сведения/рендера (`FR-MM-4`). Разметка — предусловие мастеринга, а не «украшение».

### 5.1 Контракт (нарушать нельзя)

- **Источник истины — состояние Edit**: маркеры живут в `edit->getMarkerManager()` и уезжают в
  `.tracktionedit` (`<MARKERTRACK>` уже есть в `studio/session.tracktionedit`, `FR-CM-4`). Как у
  маршрутизации (D33): Edit побеждает, копия — аудит.
- **Аудит-копия** — в `<cm-project>/studio/` или `~/concerts/<slug>/studio/` (`studio/notes.json`
  уже существует у концертной записи). Второй правды нет: копия никогда не читается обратно.
- **Запись read-only**: `record.json`, `journal.jsonl`, `audiofiles/` **не трогаются** (`FR-CM-3`).
- **Концертная сессия = сессия студии**: авторство в ней **разрешено** (решение владельца;
  `EPIC9_GAPS.md` §5.4h уже это отражает). ID требования на авторскую разметку всё ещё нет —
  завести его вместе со спекой, ID не выдумывать.
- Только message thread, никаких аллокаций в аудио-колбэке. Undo — **одна транзакция
  `UndoManager`** на действие (образец — clip-edit, `Session.h:679`).

### 5.2 Поведение — панель `Markup` (решение владельца 2026-12-13)

**Решение (не переоткрывать).** UX авторской разметки берём **как в concert-master**: отдельная
**панель-список**, а не клики по линейке. Конфликт жестов из прежней версии этого раздела решён
именно так: жесты линейки **не меняются** — клик/драг по линейке остаются seek/scrub, `Shift`+drag
остаётся выбором диапазона для экспорта (`FR-EXP-2`), клик в 5 px от флажка двигает плейхед
(`87aa730`). Разметка создаётся и правится в панели, на таймлайне она **только отображается**.

Состав панели:

- список маркеров и регионов: **время / имя / длительность**;
- **«Добавить маркер»** — point-маркер на позиции плейхеда;
- **«Сделать регион»** — регион из текущего выделения (тот самый `Shift`+drag, `FR-EXP-2`; пустое
  выделение — кнопка недоступна);
- правка **имени** и **времени** в строке, удаление из строки;
- клик по строке → плейхед переходит на это время;
- на таймлайне маркеры/регионы только отображаются (уже реализовано в `87aa730`).

Эталон для сверки: `~/projects/raw_radio/concert-master/web` (панель списка маркеров и её строки) +
`src/concert_master/server/store.py` (marker API: create/replace/delete с проверкой ревизии).

| # | Действие (панель `Markup`) | Ожидание |
|---|----------------------------|----------|
| P1 | список маркеров и регионов | строки по времени: время / имя / длительность (у маркера длительность пустая) |
| P2 | «Добавить маркер» | point-маркер на позиции плейхеда, имя по умолчанию, новая строка выделена |
| P3 | «Сделать регион» | регион из текущего выделения, сразу запрос имени; вырожденное выделение (< 1 тик) не создаётся |
| P4 | правка в строке: имя и время | **Enter** — применить, **Esc**/потеря фокуса — отмена (образец — `src/ui/RenameModel.h`); правка времени меняет и начало региона |
| P5 | удаление из строки | удаление маркера/региона; `Delete` при выбранной строке списка; при пустом выделении `Delete` не перехватывается у клиповых операций |
| P6 | клик по строке | плейхед переходит на время строки (для региона — на его начало) |
| P7 | undo / redo | **P2–P5 = по одному шагу**, redo возвращает |
| P8 | save → quit → open | набор переживает `.tracktionedit` и повторное открытие (в т.ч. `openConcertSession`) |

**Что этим решением заменено (старая версия §5, до 2026-12-13):**

- **A1** «клик по линейке вне флажка → новый маркер» — **заменено** на **P2** («Добавить маркер» на
  плейхеде); клик по линейке остаётся seek/scrub.
- **A5** «`Shift`+drag по линейке → регион» — **заменено** на **P3** («Сделать регион» из готового
  выделения); сам `Shift`+drag не переопределяется.
- Заодно снимаются с линейки: **A2** (drag флажка), **A3** (двойной клик по флажку/подписи), **A6**
  (drag краёв региона) — всё это теперь правка **времени в строке** (**P4**); **A4** (`Delete`)
  переносится в строку списка (**P5**). A7/A8 сохраняются как P7/P8.

### 5.3 Где писать (проверено в дереве)

- **Панель `Markup` — новый компонент** (`src/ui/MarkerListPanel.{h,cpp}` по образцу
  `src/ui/InputsTracksPanel`; чистая логика строк/форматирования времени — отдельный заголовок,
  чтобы юнит-тесты шли без GUI). Размещение (третья кнопка нижней панели рядом с `Mixer`/`Inputs`
  или отдельная панель) — решать при реализации, спеке это не противоречит.
- `src/ui/MarkerLayout.h` — чистая геометрия/хит-тест (уже покрыта юнит-тестами); шапку
  `Scope: RENDERING ONLY` **оставляем верной**: панель меняет состояние, линейка по-прежнему только
  рисует.
- `src/ui/Timeline.cpp` + `MainComponent::mouseDown/mouseDrag/mouseUp` — **не трогаем**: seek/scrub,
  `Shift`+drag (`FR-EXP-2`) и клик в 5 px от флажка (`87aa730`) остаются как есть.
- `Session` — новые операции (`addMarker` / `removeMarker` / `renameMarker` / `moveMarker` /
  `setRegionBounds`) в стиле clip-edit: `bool` + `lastError`, своя транзакция. `Session::getMarkers()`
  уже читает `edit->getMarkerManager()`; регион отличается свойством `rrsStudioRegion`
  (`idStudioRegion`, `Session.cpp:70`/`2480`) или длиной — при создании ставить/снимать его
  согласованно, иначе `cm`-импортированный регион и созданный в студии будут разного вида.
- **Ловушка аудит-копии:** `Session.cpp:2550` пишет `notes.markers` из `StudioProject::getMarkers()`
  (т.е. из **импортированного** `record.json`), а не из движка → авторская разметка в копии не
  появится, пока writer не переключить на `Session::getMarkers()` (сохранив пометку «import
  snapshot» или добавив timestamp). Решить и зафиксировать в спеке.
- Если дешевле — расширить headless `--open-project --verify`, чтобы авторские маркеры проверялись
  без GUI; иначе интеграционный save/open (см. 5.4).

### 5.4 Acceptance

1. На `~/concerts/concert-2026-12-12` размечены песни **обеих команд** (≥ 2 региона, оба набора),
   маркеры/регионы переживают save → quit → open.
2. Undo откатывает каждое из P2–P5 **одним** шагом; redo возвращает.
3. Read-only доказан: `stat -f '%m %z' record.json journal.jsonl audiofiles/*` до и после авторства
   не меняется.
4. Тесты — **в существующих бинарях** (`tests/test_studio.cpp` — логика/хит-тест, undo;
   `tests/test_integration.cpp` — save/open + read-only). `grep -c add_test CMakeLists.txt` остаётся
   **12**: новый CTest не добавляем.
5. Гейты §2: Release + ASan 12/12 → `approve` → один CI на кандидате → приёмка владельцем.

**Вне scope этой стадии:** region-as-scope (focus/solo/zoom-to-region/рендер по региону — R4-5,
`FR-MM-4`/`FR-MX-7`), снап/сетка (Epic 8 фаза 4), tempo map (`FR-ED-7`), запись разметки в
`record.json`, MIDI/маркеры в piano roll.

## 6. После разметки: сведение и мастеринг

**Уже есть:** фейдеры/пан/mute/solo, хостинг плагинов in-process (VST3 по умолчанию, LV2 opt-in,
AU на macOS), мастер-лимитер плагином, экспорт сессии / региона / стемов — 24-бит WAV на частоте
сессии.

**Чего нет (не выдавать за готовое):**

| ID | Не реализовано |
|----|----------------|
| `FR-MM-9` | LUFS (integrated/short-term) и true-peak на мастере — в `CompactMeters.cpp:218` только зарезервированное место под «LUFS» |
| `FR-MM-10` | нормализация рендера: `shouldNormaliseByLUFS`, **−13.5 LUFS / −1.0 dBTP** (дефолт), override на сессию/рендер |
| `FR-MM-11` | A/B с эталоном (`cm`-мастер как референс-трек, переключение на согласованной громкости) |
| `FR-MM-8` | UI мастер-цепочки: `PluginBrowser` целится **только в треки** (`getNumAudioTracks`, цели «Master» нет) |
| `FR-MM-6` | автоматизация фейдера/пана (R5) |
| `FR-MM-4` | регион как scope (R4-5) — см. §5 «вне scope» |

Открытая неясность по `FR-MM-12`: прогресс и Cancel **есть у стемов** (`MainComponent.cpp:2117`,
`2126`), у одиночного экспорта сессии/региона — только `getProgress()`/`cancel()` в API и `cancel()`
на закрытии; полную поверхность (прогресс + отмена) проверить и закрыть при R6.

Уточнение по метрам (`FR-MM-7`) — **два разных места**, не путать: стрипы микшера дают реальные
L/R (`MixerPanel.cpp:225`), а большая правая панель сводит мастер в один бар `max(L, R)`
(`MeterPanel.cpp:133`). `EPIC9_GAPS.md` §4.1 п.2 описывает именно панель; при работе над `FR-MM-7`
уточнять формулировку требования, а не считать его закрытым целиком.

- **`cm master`/`cm mix` — только эталон для A/B**, не рабочий инструмент (D26). Готовый референс:
  `~/concerts/projects/lissa-day-041226/report/master.json` — target −13.5 LUFS / −1.0 dBTP,
  трек «Нико - трек 1» после мастеринга **−13.6 LUFS**, verified TP **−1.93 dBTP**, gain +7.5 дБ [файл].
- **Требует замера:** экспорт 3.5-часовой сессии (12 649.79 s × 11 треков) — время, RSS, отсутствие
  дропов. Цифр нет ни в коде, ни в отчётах; замер — отдельная задача приёмки R6.
- **Диск:** 163 GiB уже занято prealloc-хвостами (§3). Оценка объёма (арифметика, не замер):
  стерео-микс 24/48 ≈ 1.04 GB/ч → ~3.6 GB на 3:30; стемы моно 24/48 ≈ 0.52 GB/ч на трек → ~20 GB
  на 11 треков. Место проверять **до** запуска рендера.

## 7. Открытые пункты и долги

### 7.1 Миноры ревью `cda2405` (не блокеры, но закрыть)

| # | Находка | Проверено |
|---|---------|-----------|
| a | `MainComponent::commitClipDrag()` (`src/ui/MainComponent.cpp:3905`) снимает `dragWindowFrozen`/`dragWindowSpan`, но итоговое окно не усыновляется в `timelineView` → `refreshTimelineWindow()` восстановит вид из `timelineView`, и после move-драга с автоскроллом картинка может «отпрыгнуть» | код [файл] |
| b | Пан/зум во время тейка — тихий no-op: `timelineView` обновляется, но `timelineWindowTracker.updateWithWindow(isRecording=true, …)` держит окно по тейку; сообщения (как «follow: OFF») нет | код [файл] |
| c | Знак горизонтальной оси `Shift`+wheel на железе не проверен: `wheelPanSeconds()` (`src/ui/TimelineViewState.h:145`) кодирует `dx > 0` → позже, `dy > 0` → раньше | код [файл], поведение — приёмка |
| d | Комментарий `src/studio/TrackGainStagePlugin.cpp:124` («the old braces put this inside the branch») описывает **несуществовавший** баг: в `1950aaf` `publish(...)` уже стоял вне `if` (скобок у `if` не было вовсе; `cda2405` добавил только `{ }` вокруг `for`) → переписать формулировку; заявленная в сообщении «заморозка метра на 0 dB» этим изменением не объясняется — проверить, что регресс-тест действительно падает на коде до `cda2405` | `git show cda2405 -- src/studio/TrackGainStagePlugin.cpp` [git] |
| e | Нет гарда на call-site колеса: `MainComponent::mouseWheelMove` (`src/ui/MainComponent.cpp:4030`) проверяет модификатор, `edit != nullptr` и «над осью времени», но не состояние (piano roll/оверлеи) — сейчас совпадает, но хрупко | код [файл] |

### 7.2 Панель Inputs/Tracks и запись

- **P1/P2:** identity-реконсайл без ordinal fallback, **обязательный `engineItemID`**, volume/pan
  модели → движок, `InputSource::armed` (решение владельца) — `EPIC9_GAPS.md` §5.4i.
- **REC → take writer** (`FR-RTM-3`): `REC`-ячейки модель принимает и UI показывает, но рекордер
  пишет по `Arm` / `IN→TRK` — «один источник на канал, `post-trim`» пока контракт модели, не
  поведение рекордера.
- **S2** оверлей Monitor (немодальный) · **S3** общий уровень монитора · **S4** `Monitor on/off` +
  уровень в стрипе трека · **S5** вкладка `Routing` + переименование оверлея Epic 3 в `Outputs` ·
  **S6** пресеты + undo одним шагом.
- Мелкие follow-up'ы того же ревью (`EPIC9_GAPS.md` §5.4i): тест M1 проверяет adopt-ветку, а не
  prune→recreate; `applyInputTrackModelToEngine` не проверяет, что identity-цель — input-трек;
  M4/M7 без тестов; convert→restore теряет non-default sends (`TRK→MON`).

### 7.3 Разметка и эпики

- `EPIC9_GAPS.md` §5.4h направление уже фиксирует (решение 2026-12-13), но **ID требования на
  авторскую разметку всё ещё нет** — завести его вместе со спекой §5 (сам ID не выдумывать).
- `hi-res` волна и глубина зума — `docs/EPIC8_GAPS.md`; снап/сетка — Epic 8 фаза 4.

### 7.4 Надёжность, экспорт, упаковка

- **Prealloc-хвост не освобождается** после записи (§3): 163 GiB вместо 20 GB. Репро
  и фикс — отдельный пакет; до него место на диске планировать по `du`, а не по `record.json`.
- `record.json` без `sha256` на GUI-пути записи (§3).
- **Soak-гейт D31 не пройден**: живые концерты пишутся `cm-record`, а не студией — протокол
  `docs/RECORDING_SOAK.md`, гейт 2 ч × 18 кан. и 3 ч × 32 кан. + `kill -9` drill; операторская
  памятка — `docs/RECORDING_CONCERT_RUNBOOK.md`.
- `packaging/macos/make-dmg.sh`: нет `--help`, версия берётся не из `Info.plist`.
- Флейки: `playback_selftest` (integration) и `M2f` — известные, воспроизводятся не всегда.

### 7.5 Follow-up'ы прошлых ревью (не fixed)

**NEW-1…NEW-6** (видимость провала отложенного flush, тест no-op `onInputMon`, `hasWriteAccess()`
вместо `save()`, `saveAs()` без сброса флага, формулировка теста) — `EPIC9_GAPS.md` §5.4b
«Post-approve follow-ups». **N1–N7** — семь hygiene-миноров аудит-копии (`.bak`-политика,
асимметрия `writeStudioNotes`, косметика; нумерация ревьюера — в `EPIC9_GAPS.md` они идут без ID,
пунктами «R4b follow-ups») — там же. **D1–D4** (`db4e99b`: маркеры после `close()`, клик мимо
`isEnabled`, переключение только цвета вместо полного репейнта, показ хвоста вместо начала) —
§5.4b. **D3–D7** ревью гейтов хоткеев (`Cmd+Delete` на широком гейте, prune в концертной сессии
вне `studio/`, guard'ы без тестов, D6 — по вердикту ревью, `updateFrame` используется только
тестами) — §5.4i, без записи закрытыми не считать.

### 7.6 Известные ограничения (проверено в коде, не переоткрывать)

`TRK→MON` не звучит (send-плагина нет) · дубль-тейк = побайтовая копия файла · RF64-writer для
merged > 4 GiB отсутствует (мультисегментный тейк выше ≈8.28 ч 24/48 моно вне контракта) ·
per-track routing на произвольные пары выходов XR18 — `later` · headless-тест `MON` ограничен
(`AudioEngine(false)`, alias-guard) · нет runtime-восстановления по журналу, `cm-record
verify|repair` не обёрнуты, `record.json` в CI со схемой не сверяется, 32-канальная запись не
замерена.

## 8. Сборка, гейты, установка

```bash
# смоук на Mac (не гейт): быстрый device-free набор, секунды
scripts/local-macos-build.sh --test

# гейт 2 — Linux-бокс (адрес/логин в приватной заметке; каталоги ~/projects/raw-radio/{src,build,build-asan,verify,artifacts})
rsync -a --no-times --delete --exclude '.git/' --exclude 'build*/' --exclude 'dist/' \
  --exclude 'Testing/' ./ <build-user>@<build-host>:~/projects/raw-radio/src/
ssh <build-user>@<build-host> 'cd ~/projects/raw-radio/src \
  && cmake -S . -B ../build -DCMAKE_BUILD_TYPE=Release && cmake --build ../build --parallel 12 \
  && ctest --test-dir ../build -C Release --output-on-failure'
ssh <build-user>@<build-host> 'cd ~/projects/raw-radio/src \
  && cmake -S . -B ../build-asan -DCMAKE_BUILD_TYPE=RelWithDebInfo -DRAW_RADIO_STUDIO_ENABLE_ASAN=ON \
  && cmake --build ../build-asan --parallel 12 && ctest --test-dir ../build-asan --output-on-failure'

# артефакт для приёмки
packaging/macos/make-dmg.sh                     # → dist/raw-radio-studio-0.1.3-macos-arm64.dmg
shasum -a 256 dist/raw-radio-studio-0.1.3-macos-arm64.dmg
hdiutil attach -nobrowse dist/raw-radio-studio-0.1.3-macos-arm64.dmg
cp -R /Volumes/raw-radio-studio/raw-radio-studio.app /Applications/
hdiutil detach /Volumes/raw-radio-studio && xattr -dr com.apple.quarantine /Applications/raw-radio-studio.app
```

Версия проекта — из `CMakeLists.txt` (сейчас 0.1.3); после правки версии синхронизировать имя dmg,
`Info.plist` и записи в этом файле. Сборки **неподписанные** (notarization отложена).

## 9. Тест-сессии

| Путь | Что внутри |
|------|------------|
| `~/concerts/concert-2026-12-12` | **боевая** (§3): 11 каналов, 3:30:49, два бэнда, `markers: 0` — цель стадии §5 |
| `~/concerts/projects/lissa-day-041226` + `~/concerts/lissa-day-041226` | эталон cm (4 канала, 3 345.8 с = 55:45) и та же запись, открытая студией (`studio/`); в `report/master.json` — эталон мастеринга «Нико - трек 1» (−13.6 LUFS / −1.93 dBTP) [файл] |
| `~/concerts/rap-061226-nik-7` | 3 канала (`mic`, `room_l`, `room_r`), 11 107 584 кадра = 231.4 с — быстрый смоук save/open и разметки [файл] |
| `~/Downloads/test/test1.tracktionedit` | маленький Edit (13 274 B, 3 входа) — смоук модели/маршрутизации [файл] |

18-канальной 56-минутной фикстуры на диске нет: генерировать харнесом (~8.6 ГБ 24/48) прежде чем
принимать любые числа SLA.

## 10. Чем проверено (2026-12-13)

- `git log --oneline -10` → `cda2405` — последний **код**-коммит, поверх него только доки;
  `git status --porcelain` — пусто до этой правки; `git rev-parse @{u}` →
  `origin/feat/mix-mastering`, `git log @{u}..HEAD` — пусто [git].
- `grep -c add_test CMakeLists.txt` → **12**; `CMakeLists.txt:23` → `VERSION 0.1.3` [файл].
- `shasum -a 256 dist/raw-radio-studio-0.1.3-macos-arm64.dmg` → `4a61d322…69bcb3`,
  `ls -l` → 14 323 687 B; `shasum -a 256 /Applications/raw-radio-studio.app/Contents/MacOS/…` →
  `b5a0a711…add8f6392`; `CFBundleShortVersionString` → `0.1.3`; откатные dmg в `$TMPDIR` —
  `0aea96b8…`, `bd25b240…` [файл].
- `~/concerts/concert-2026-12-12/record.json` — `status`, `summary`, `format`, `channels`, `files`,
  `clips`, `edits`, `journal`, `repair`, `telemetry`; `report/record-check.json` — `ok: true`,
  `findings: []`; `studio/notes.json` — `linkGroups`, `markers`, `routing`, `inputTrackModel` [файл].
- `du -sh`, `stat -f '%z %b'`, питон-подсчёт по `journal.jsonl` (типы событий) — §3; те же подсчёты
  по `rap-061226-nik-7` и `projects/lissa-day-041226/raw/recording.json` — `frames` и наличие
  `sha256` [файл].
- `grep`/чтение: `src/ui/MarkerLayout.h` (шапка «RENDERING ONLY»), `Session::getMarkers()`
  (`edit->getMarkerManager()`), `Session.cpp:2550` (аудит-копия из импорта), `Session.h:679`
  (одна транзакция на правку клипа), `MainComponent::commitClipDrag()`/`mouseWheelMove()`,
  `TimelineViewState.h:145` (`wheelPanSeconds`), `TrackGainStagePlugin.cpp:124`,
  `ConcertRecording.cpp:2046`/`1359`, `CompactMeters.cpp:218` (LUFS — R6),
  `WavExport.h`/`StemsExport.h` (прогресс/cancel, 24-бит WAV), `MeterPanel.cpp:133`,
  `MixerPanel.cpp:225` (метры) [файл].
- `EPIC9_GAPS.md` §5.4h (авторство open, «no requirement ID yet»), §4.1 п.1 (только отрисовка),
  §5.4i/§5.4b (P1/P2, NEW/N/D); `STUDIO_SPEC.md` §3.9.2–3.9.4 (FR-CM-2/3/4, FR-MM-4/7/8/9/10/11/12/13)
  [файл].
- **Не выполнялось здесь:** сборки, `ctest`, ASan, установка dmg, приёмка на железе, экспорт
  сессии. Числа гейта 2 и вердикт ревью — из отчётов агента/ревьюера, не из этого документа.

## 11. Стартовый промпт для следующей сессии (разметка)

```text
Repo: raw-radio-studio, branch feat/mix-mastering, HEAD cda2405 (tree clean, pushed).
Read first: docs/HANDOFF_MIX_MASTERING.md (§3 concert facts, §5 authoring), docs/EPIC9_GAPS.md §5.4h,
docs/STUDIO_SPEC.md §3.9.2 (FR-CM-2/3/4) and §12 (D27/D33), docs/DEVELOPMENT.md §1.
Task: marker & region authoring per HANDOFF §5.2 (P1–P8) — a LIST PANEL (`Markup`), not ruler gestures:
"Добавить маркер" at the playhead, "Сделать регион" from the current selection, inline edit of name/time,
delete from the row, click on a row moves the playhead, ONE undo step per action.
Gesture question is CLOSED (owner decision 2026-12-13): ruler click = seek/scrub, Shift-drag = FR-EXP-2
export selection — do NOT re-open it, do NOT add modifiers or a markup tool-mode.
Source of truth = Edit state (edit->getMarkerManager(), .tracktionedit); audit copy in studio/notes.json
(mind Session.cpp:2540 reads the import, not the engine); record.json/journal.jsonl/audiofiles are read-only.
Concert sessions are studio sessions — authoring allowed (update EPIC9_GAPS §5.4h + add a requirement ID).
Acceptance: author §5.4 — mark both bands on ~/concerts/concert-2026-12-12, survive save/open, undo per
action, stat of record.json unchanged, tests in existing binaries only (add_test stays 12).
Gates: scripts/local-macos-build.sh --test (smoke) → Release+ASan 12/12 on the Linux box (rsync -a
--no-times, isolated dir) → code-reviewer approve on the exact commit → one CI run on the final candidate
→ owner acceptance. Commit with -s (DCO). Do NOT run gates in a shared worktree.
```
