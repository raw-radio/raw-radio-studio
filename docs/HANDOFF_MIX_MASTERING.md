# HANDOFF — эпик 9: разметка концерта → сведение и мастеринг

> Снимок на **2026-12-13**, ветка `feat/mix-mastering`. Источник истины по **требованиям** —
> [`STUDIO_SPEC.md`](STUDIO_SPEC.md) (1.14.2), по **статусам** — [`EPIC9_GAPS.md`](EPIC9_GAPS.md),
> по **процессу** — [`DEVELOPMENT.md`](DEVELOPMENT.md) §1. Этот файл — оперативный снимок «где мы
> сейчас»; он устаревает быстрее обоих и не пересказывает спеку.
>
> **Пометки источника у чисел:** `[файл]` — прочитано в репозитории/на диске, `[git]` — `git log`/
> `git show`, `[прогон]` — отчёт агента о прогоне гейтов (здесь не перепроверялся), `[отчёт]` —
> данные владельца/ревьюера. Число без пометки — вывод из арифметики, который так и назван.

## 1. Где мы

| Что | Значение |
|-----|----------|
| Ветка / HEAD кода | `feat/mix-mastering` / **`7d2bf2a`** — `fix(markup): stamp the audit copy in real UTC; reject malformed CLI times; verify region ends` [git] |
| HEAD-6 (стадия разметки) | `7d2bf2a`, `c255fa5` (аудит из Edit, verify принимает размеченные сессии, headless-флаги), `b4fd30a` (скролл к новой строке, харденинг, Delete-гейт), `03fb4dd` (панель `Markup`), `43af003` (ревизия маркеров отдельно от serial, единый регион-гейт, порядок строк), `9a11826` (API авторства в `Session`) [git] |
| До них | `d7adf78` (docs: решение по UX разметки), `3660db1` (docs: перепись handoff), `cda2405` (правый канал моно-тейка; `Shift`+wheel) [git] |
| Дерево / пуш | чисто; **не отправлено**: `origin/feat/mix-mastering` отстаёт на 6 коммитов стадии разметки (плюс этот docs-пакет) — push не делался [git] |
| Ревью | **`approve` на `7d2bf2a`** — блокеров 0; открытые follow-up: **N1** (TZ-независимый ассерт штампа) и **N2** (headless-флаги в документации — закрыт этим пакетом) [отчёт] |
| Гейт 2 (Linux-бокс) | **пройден на `7d2bf2a`** (Release + ASan `ctest`); точные счётчики кейсов здесь не перепроверялись [прогон] |
| CI (гейт 4) | на `7d2bf2a` **не запускался** — политика «один прогон на финальном кандидате»; обязателен до мержа и до приёмки (§2) [файл: `DEVELOPMENT.md` §1] |
| CTest | **12** тестов (`grep -c add_test CMakeLists.txt` = 12: 2 бинаря + 10 headless-хелперов) — стадия разметки новых не добавляла [файл + прогон] |
| Кейсы (локальный прогон, macOS Release) | unit **165**, integration **208**, 0 skipped; из них `-tc="marker list:*"` — 8 кейсов / 115 ассертов, `-tc="markup:*"` — 20 кейсов / 375 ассертов [прогон] |
| Версия | **0.1.3** (`CMakeLists.txt:23`), имя артефакта `raw-radio-studio-0.1.3-macos` [файл] |
| Спека | `STUDIO_SPEC.md` **1.14.2** (FR-CM-8 присвоен 2026-12-13); решения D26–D33 (§12 спеки) [файл] |
| Артефакт установки | `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — 14 323 687 B, mtime **2026-12-12 13:54**, т.е. собран с кода **до** стадии разметки (`cda2405` 13:51); прежние sha256 (`4a61d322…69bcb3` dmg, `b5a0a711…add8f6392` бинарь) относятся к нему. dmg из `7d2bf2a` для приёмки владельцем **ещё не собран** — `sha256` фиксируется при сборке/приёмке, не выдумывать [файл] |
| Откатные сборки | `$TMPDIR/raw-radio-studio-rollback/`: `0aea96b8…` (13.7M) и `bd25b2405a7e344f15b729b304fab963be3682e922625ba95a64a5d1f95e540e` — ранее установленная сборка `0142bac`, 13.6M [файл] |
| Данные пользователя | `~/Library/raw-radio-studio`, `~/concerts` установкой не тронуты [отчёт] |

Чего **нет** в дереве: `MonitorPanel`, `RoutingTab` (UI-часть R4b), `studio/Renders/` (первый
потребитель — R6), region-as-scope (фокус/соло/зум-по-региону/рендер по региону — R4-5,
`FR-MM-4`/`FR-MX-7`) [файл: `ls src/ui`; `EPIC9_GAPS.md` §4.1, §5.4].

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
| **Разметка** | отрисовка (`87aa730`: флажок/подпись на линейке, линия/подложка на дорожках, клик в 5 px от флажка двигает плейхед) + **авторство** (стадия разметки, FR-CM-8): панель-список `Markup` (`src/ui/MarkerListPanel.{h,cpp}` над чистым `src/ui/MarkerListModel.h`), API в `Session`, аудит-копия из Edit в `studio/notes.json`. `MarkerLayout.h` по-прежнему `RENDERING ONLY` — линейка не менялась |

## 5. СТАДИЯ РАЗМЕТКИ — доставлена (`7d2bf2a`)

**Статус:** доставлена серией `9a11826` → `7d2bf2a`, ревью **`approve` на `7d2bf2a`** (блокеров 0),
требование — **FR-CM-8** (`STUDIO_SPEC.md` §3.9.2, версия спеки 1.14.2). Остаётся **приёмка
владельцем** на dmg из `7d2bf2a` (§5.4, §2 гейт 5) и region-as-scope (R4-5). Разделы 5.1–5.3 ниже
оставлены как зафиксированный контракт стадии и как запись того, что именно реализовано.

**Зачем (было):** `concert-2026-12-12` приходит с `markers: 0`; без разметки нет регионов, а регион —
единица фокуса/сведения/рендера (`FR-MM-4`). Разметка — предусловие мастеринга. Сессия §3 всё ещё
не размечена: авторство теперь **возможно**, но прогон на боевой сессии — часть приёмки (§5.4 п.1).

### 5.1 Контракт (нарушать нельзя)

- **Источник истины — состояние Edit**: маркеры живут в `edit->getMarkerManager()` и уезжают в
  `.tracktionedit` (`<MARKERTRACK>` уже есть в `studio/session.tracktionedit`, `FR-CM-4`). Как у
  маршрутизации (D33): Edit побеждает, копия — аудит.
- **Аудит-копия** — в `<cm-project>/studio/` или `~/concerts/<slug>/studio/` (`studio/notes.json`
  уже существует у концертной записи). Второй правды нет: копия никогда не читается обратно.
- **Запись read-only**: `record.json`, `journal.jsonl`, `audiofiles/` **не трогаются** (`FR-CM-3`).
- **Концертная сессия = сессия студии**: авторство в ней **разрешено** (решение владельца;
  `EPIC9_GAPS.md` §5.4h уже это отражает). Требование — **FR-CM-8** (присвоено 2026-12-13,
  `STUDIO_SPEC.md` §3.9.2).
- Только message thread, никаких аллокаций в аудио-колбэке. Undo — **одна транзакция
  `UndoManager`** на действие (образец — clip-edit, `Session.h:679`).

### 5.2 Поведение — панель `Markup` (решение владельца 2026-12-13; реализовано)

**Решение (не переоткрывать).** UX авторской разметки берём **как в concert-master**: отдельная
**панель-список**, а не клики по линейке. Конфликт жестов из прежней версии этого раздела решён
именно так: жесты линейки **не меняются** — клик/драг по линейке остаются seek/scrub, `Shift`+drag
остаётся выбором диапазона для экспорта (`FR-EXP-2`), клик в 5 px от флажка двигает плейхед
(`87aa730`). Разметка создаётся и правится в панели, на таймлайне она **только отображается**.

**Реализовано** в `src/ui/MarkerListPanel.{h,cpp}` (немодальный оверлей 560×420; в тулбаре —
icon-only кнопка `bookmark-simple` с тултипом «Markers & regions (markup)» рядом с
`Plugins`/`Routing`; подписи кнопок в панели — `Add marker` / `Make region`). Чистая часть
(строки, формат/парсинг времени, валидация, предикат Delete) — `src/ui/MarkerListModel.h`, покрыта
юнит-тестами.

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

### 5.3 Где писать (как сделано)

- **Панель `Markup`** — `src/ui/MarkerListPanel.{h,cpp}` (немодальный оверлей внутри окна, по образцу
  `PluginBrowser`/`RoutingPanel`; `preferredWidth/Height` 560×420), чистая логика — отдельный
  заголовок `src/ui/MarkerListModel.h`, чтобы юнит-тесты шли без GUI. Кнопка — icon-only
  `bookmark-simple` в тулбаре.
- `src/ui/MarkerLayout.h` — чистая геометрия/хит-тест; шапка `Scope: RENDERING ONLY` **осталась
  верной**: панель меняет состояние, линейка по-прежнему только рисует.
- `src/ui/Timeline.cpp` + `MainComponent::mouseDown/mouseDrag/mouseUp` — **не тронуты** в части
  жестов: seek/scrub, `Shift`+drag (`FR-EXP-2`) и клик в 5 px от флажка (`87aa730`) остались как были.
- `Session` — операции `addMarker` / `addRegion` / `setMarkerName` / `setMarkerTime` / `removeMarker`
  (не `renameMarker`/`moveMarker` из наброска): `bool` + `getLastError()`, **своя транзакция
  `UndoManager`** на вызов, no-op на «то же имя / то же время» без транзакции и без `save()`.
  Point-маркер — ровно 1 сэмпл; регион несёт свойство `rrsStudioRegion`, гейт «регион ≥ 1 сэмпла»
  один для API и для панели (`markers::isUsableRegionSpan` + `Session::getMarkerSampleRate()`);
  `setMarkerTime` у региона двигает обе границы с сохранением длины. `getMarkerRevision()` —
  отдельно от `sessionSerial` (см. §5.4h в `EPIC9_GAPS.md`).
- ~~**Ловушка аудит-копии**~~ — **закрыта** (`c255fa5`): писатель берёт `markers` из **движка**
  (`Session::getMarkers()`), а снимок импорта (`raw/recording.json` → `edits.markers`) уезжает в
  отдельное поле `importMarkers`; `markersWrittenAt` — настоящий UTC-штамп (`7d2bf2a`), лишняя запись
  при неизменном наборе пропускается (`markerAuditSignature`). Копия по-прежнему только пишется и
  никогда не читается обратно (D27/D33).
- Headless расширен вместо отдельного GUI-теста: `--open-project <dir> --add-marker <seconds>` /
  `--add-region <start:end>`, `--verify` принимает размеченные сессии (§7.3, N2); save/open —
  интеграционные кейсы `markup:*`.

### 5.4 Acceptance

Статус построчно (2026-12-13): **1–4 выполнены на уровне API/GUI/тестов**, **5 — только в части
гейтов**; приёмка владельцем (п.5, последний шаг) **не поставлена** — её ставит владелец на dmg,
собранном из `7d2bf2a`.

1. На `~/concerts/concert-2026-12-12` размечены песни **обеих команд** (≥ 2 региона, оба набора),
   маркеры/регионы переживают save → quit → open. — **не выполнено**: боевая сессия в этом
   пакете не размечалась (док-пакет правил только `docs/`). Механизм готов и проверен на фикстурах
   (`markup:*`: save/close/reopen, кириллица, `(time, id)`-порядок), сам прогон на
   `concert-2026-12-12` — первый шаг приёмки владельцем.
2. Undo откатывает каждое из P2–P5 **одним** шагом; redo возвращает. — **выполнено**: интеграционный
   кейс «every authoring action is exactly one undo step and redo returns it» + «three adds undo to
   empty and redo restores the same markers» (тот же набор — и для `setMarkerName`/`setMarkerTime`/
   `removeMarker`).
3. Read-only доказан: `stat -f '%m %z' record.json journal.jsonl audiofiles/*` до и после авторства
   не меняется. — **выполнено** тестом «authoring in a concert session never touches record.json or
   audiofiles (read-only)» (снимок байтов файлов до/после).
4. Тесты — **в существующих бинарях** (`tests/test_studio.cpp` — логика/хит-тест, undo;
   `tests/test_integration.cpp` — save/open + read-only). `grep -c add_test CMakeLists.txt` остаётся
   **12**: новый CTest не добавляем. — **выполнено**: `grep -c add_test` = 12, кейсы `marker list:*`
   (unit) и `markup:*` (integration); собственный headless-чек `--verify` расширен, а не добавлен.
5. Гейты §2: Release + ASan 12/12 → `approve` → один CI на кандидате → приёмка владельцем. —
   **частично**: гейт 2 пройден на `7d2bf2a`, `approve` на `7d2bf2a` есть; **CI на кандидате не
   запускался**, **приёмка владельцем не поставлена**.

**Вне scope этой стадии:** region-as-scope (focus/solo/zoom-to-region/рендер по региону — R4-5,
`FR-MM-4`/`FR-MX-7`), снап/сетка (Epic 8 фаза 4), tempo map (`FR-ED-7`), запись разметки в
`record.json`, MIDI/маркеры в piano roll.

## 6. СЛЕДУЮЩАЯ СТАДИЯ: сведение и мастеринг

Разметка больше не блокер: маркеры/регионы авторятся (FR-CM-8), боевую сессию можно размечать и
сводить. Что осталось до настоящего сведения: **region-as-scope** (§5 «вне scope», R4-5) — он нужен
для сведения **по регионам** (`FR-MM-4`), но не мешает сводить всю сессию; и остаток R4/R4b (мастер-
цепочка для пользовательских плагинов, списки маршрутизации). Мастеринг (R6) — **не начат**: ни
LUFS/true-peak, ни нормализации рендера в коде нет, `cm master` остаётся только эталоном A/B.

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

- **ID требования присвоен: FR-CM-8** (`STUDIO_SPEC.md` §3.9.2, документ 1.14.2) — «ID ещё нет»
  снято. Статус стадии — `EPIC9_GAPS.md` §5.4h.
- **N2 (docs) — закрыт этим пакетом:** headless-флаги авторства задокументированы (§5.3 и §11):
  `--open-project <dir> --add-marker <seconds>` / `--add-region <start:end>` — **только секунды**
  (грамматика панели `MM:SS` намеренно не используется), каждая — один вызов Session API и один
  undo-шаг, с `--verify` несовместимы (**exit 2**), мусорное значение — exit 2 **без открытия и
  записи** проекта; `--verify` размеченную сессию принимает (все *импортные* маркеры на месте, kind +
  границы ±1 кадр, подпись не сравнивается).
- **N1 (код, открыт):** ассерт `markersWrittenAt` должен быть независим от TZ — штамп пишется в
  настоящем UTC (`t − offset`, `7d2bf2a`), но тест, сверяющий его с локальным временем, на машине в
  другом поясе даст ложный красный. Не доки-правка.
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

## 10. Чем проверено (2026-12-13, docs-пакет стадии разметки)

- `git log --oneline -12` → `7d2bf2a` — последний **код**-коммит (стадия разметки, 6 коммитов поверх
  `d7adf78`); `git status --porcelain` — пусто до этой правки; `git log @{u}..HEAD` — **6 коммитов**
  не отправлено (push не делался) [git].
- `grep -c add_test CMakeLists.txt` → **12**; `CMakeLists.txt:23` → `VERSION 0.1.3` [файл].
- `scripts/local-macos-build.sh --test --jobs 4` → fast-набор **3/3** (unit +
  `concert_check_helpers` + `ui_ascii`), 4 с; это **смоук, не гейт 2** [прогон].
- Полные бинари этого дерева (Release, macOS): unit **165** кейсов / 26 415 ассертов, integration
  **208** / 4 081, 0 failed, 0 skipped; `-tc="marker list:*"` → 8 кейсов / 115 ассертов;
  `-tc="markup:*"` → 20 кейсов / 375 ассертов [прогон].
- `stat -f '%N %Sm %z' dist/raw-radio-studio-0.1.3-macos-arm64.dmg` → 14 323 687 B,
  **2026-12-12 13:54** (позже `cda2405` 13:51 и раньше коммитов разметки) — dmg стадию разметки не
  содержит; sha256 старых артефактов — `4a61d322…69bcb3` (dmg), `b5a0a711…add8f6392` (бинарь) [файл].
- `~/concerts/concert-2026-12-12/record.json` — `status`, `summary`, `format`, `channels`, `files`,
  `clips`, `edits`, `journal`, `repair`, `telemetry`; `report/record-check.json` — `ok: true`,
  `findings: []`; `studio/notes.json` — `linkGroups`, `markers`, `routing`, `inputTrackModel` [файл].
- `du -sh`, `stat -f '%z %b'`, питон-подсчёт по `journal.jsonl` (типы событий) — §3; те же подсчёты
  по `rap-061226-nik-7` и `projects/lissa-day-041226/raw/recording.json` — `frames` и наличие
  `sha256` [файл].
- `grep`/чтение кода стадии: `Session.h` (`addMarker`/`addRegion`/`setMarkerName`/`setMarkerTime`/
  `removeMarker`, `getMarkerRevision()` vs `getSessionSerial()`, `writeMarkerAuditCopy()`),
  `Session.cpp` (`markerAuditVar()` → `notes.markers`, `importMarkers` в merge, `lastMarkerAuditSignature`),
  `src/ui/MarkerListModel.h` (формат/парсинг/валидация/порядок строк/`isUsableRegionSpan`),
  `src/ui/MarkerListPanel.h` (P1–P6, `preferredWidth/Height` 560×420, Delete только при фокусе панели),
  `src/main.cpp` (`parseNonNegativeSeconds`, `--add-marker`/`--add-region`, exit 2 с `--verify`,
  verify сравнивает kind + границы ±1 кадр), `src/studio/StudioProject.h` (`markers`/`importMarkers`/
  `markersWrittenAt`), `tests/check_open_project_verify.py` (авторство → verify) [файл].
- `grep`/чтение прежнего контекста: `src/ui/MarkerLayout.h` (шапка «RENDERING ONLY»),
  `MainComponent::commitClipDrag()`/`mouseWheelMove()`, `TimelineViewState.h:145` (`wheelPanSeconds`),
  `TrackGainStagePlugin.cpp:124`, `ConcertRecording.cpp:2046`/`1359`, `CompactMeters.cpp:218`
  (LUFS — R6), `WavExport.h`/`StemsExport.h` (прогресс/cancel, 24-бит WAV), `MeterPanel.cpp:133`,
  `MixerPanel.cpp:225` (метры) [файл].
- `EPIC9_GAPS.md` §5.4h (переписано под «delivered»), §4.1 п.1, §1.5, §5.4 (R4-5);
  `STUDIO_SPEC.md` §3.9.2 (FR-CM-2…8) + §13 changelog 1.14.2 [файл].
- **Не выполнялось здесь:** гейт 2 (Linux Release/ASan), CI-прогон, сборка dmg из `7d2bf2a`,
  установка, приёмка на железе, экспорт сессии. Числа гейта 2 и вердикт ревью — из отчётов
  координатора/ревьюера, не из этого документа; локальные прогоны §10 — смоук.

## 11. Стартовый промпт для следующей сессии (сведение/мастеринг)

```text
Repo: raw-radio-studio, branch feat/mix-mastering, HEAD 7d2bf2a (markup stage delivered; tree clean,
NOT pushed — 6 commits ahead of origin).
Read first: docs/HANDOFF_MIX_MASTERING.md (§5 status, §6 next stage, §7.3 open items),
docs/EPIC9_GAPS.md §4.1 and §5.4/§5.4h, docs/STUDIO_SPEC.md §3.9 (FR-CM-8, FR-MM-4/7/8/9/10/11/12/13),
§3.11–3.13, §12 (D26–D33), docs/DEVELOPMENT.md §1.
State: marker/region authoring is DELIVERED (FR-CM-8) — do NOT re-open the gesture question, do NOT
rework the Markup panel; the only stage leftovers are the owner's acceptance on a dmg from 7d2bf2a
(mark both bands on ~/concerts/concert-2026-12-12, stat of record.json unchanged) and region-as-scope.
Task: the next stage is mixing/mastering. Either region-as-scope (FR-MM-4 / FR-MX-7: focus, solo by
region, next/prev marker, zoom-to-region — the gap that unblocks mixing BY region) or R6 directly
(FR-MM-9 LUFS integrated/short-term + true peak, FR-MM-10 normalisation via Renderer::Parameters,
default −13.5 LUFS / −1.0 dBTP). None of R6 exists in the tree today — do not present it as done.
Invariants: record.json / journal.jsonl / audiofiles stay read-only (FR-CM-3); the Edit is the source of
truth and studio/notes.json only an audit copy (D27/D33); no own DSP (NG9); cm mix/master is an A/B
reference object only (D26). No allocations in the audio callback.
Gates: scripts/local-macos-build.sh --test (smoke) → Release+ASan 12/12 on the Linux box (rsync -a
--no-times, isolated dir) → code-reviewer approve on the exact commit → one CI run on the final candidate
→ owner acceptance. Commit with -s (DCO). Keep add_test at 12 unless the stage deliberately adds a
headless helper. Do NOT run gates in a shared worktree.
```
