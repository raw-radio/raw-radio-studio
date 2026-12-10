# HANDOFF — эпик 9 (mix/mastering): состояние ветки и что делать дальше

> Оперативный хендофф для сессии без контекста. Составлен 2026-12-10 по фактам репозитория
> (`git log`, `HEAD`, `gh run list`, `docs/EPIC9_GAPS.md`, `docs/PLAN_MIX_MASTERING.md`,
> `docs/STUDIO_SPEC.md` 1.14.0); дополнен после ревью пакета `7691d63..660b3fa` (`changes
> requested`, §4). Источник истины по требованиям — спека, по статусам —
> `docs/EPIC9_GAPS.md`; этот файл — снимок «где мы сейчас», он устаревает быстрее обоих.

## 1. Где мы

| Что | Значение |
|-----|----------|
| Ветка | `feat/mix-mastering` (на момент составления рабочее дерево было чистым; untracked был только этот файл) |
| HEAD | **`660b3fa`** — `fix(routing): close() silences MON, middle-track prune shifts, pure monitor mix` (2026-12-10) |
| Полный SHA | `660b3fa7e08c06aa98d2b7eba658571c7c53b33d` |
| CI на HEAD | **зелёный**: run `48591139689`, `workflow_dispatch`, `success`, 2026-12-10T16:18:49Z, `headSha` = `660b3fa` (26m19s). Зелёный CI — **не** `approve` |
| Ревью `7691d63..660b3fa` | **`changes requested`** на `660b3fa` (2026-12-10) — сборка **не утверждена**, фиксы отдельным пакетом (§4) |
| Версия проекта (`CMakeLists.txt`) | **0.1.3** → имя артефакта `raw-radio-studio-0.1.3-macos` |
| Спека | `docs/STUDIO_SPEC.md` **1.14.0** (2026-12-10), решения **D26–D33** |
| Локальные гейты | Только удалённая Linux-машина (SSH-таргет `<build-user>@<build-host>` — адрес и логин в приватной заметке, в `docs/` не переносятся), каталоги `~/projects/raw-radio/{src,build,build-asan,verify,artifacts}`; **на macOS не собирать** |
| CTest | **10 тестов** (`test_studio`, `test_integration` + 8 headless-хелперов), Release и ASan — **по отчётам агентов, здесь не перепроверялось** |

Тесты по отчётам агентов (в этом хендоффе **не перепрогонялись**): unit **112** кейсов,
integration **121** кейс, Release 10/10, ASan 10/10. Любая цифра перед публикацией — только из
свежего прогона на боксе.

## 2. Процесс — обязателен, без исключений

Каждый пакет изменений (один коммит или серия) проходит гейты **по порядку**, каждый — жёсткий стоп
(`docs/DEVELOPMENT.md`, §1):

| # | Гейт | Кто | Доказательство |
|---|------|-----|----------------|
| 1 | Изменение сделано и самопроверено (один логический пакет, RT-safety) | автор | diff |
| 2 | **Release + ASan `ctest`** на Linux-боксе (10/10 в обоих) | автор | вывод CTest |
| 3 | **CI зелёный** (`build`: macOS + Ubuntu 24.04, `asan`) | пайплайн | run |
| 4 | **Code review `approve`** независимым `code-reviewer` (не автором) | ревьюер | вердикт с именем коммита |
| 5 | **Приёмка владельцем** на Mac/реальном железе с упакованной сборкой | владелец | запись в `EPIC9_GAPS.md` |
| 6 | Коммит/мерж (DCO `-s`), тег — только в конце последовательности стадий | автор | git |

Ключевое:

- **Зелёный CI — не ревью.** Гейты 2–3 не видят контрактных регрессий и отсутствующих guard'ов
  (§7.1 `EPIC9_GAPS.md`: R2–R4 прошли CI+ASan и всё равно дали блокеры B1–B4).
- `approve` выдаётся на **конкретный коммит**; любой следующий коммит его аннулирует → ревью
  **дельты** (`reviewed..HEAD`).
- Без `approve` сборка **не устанавливается** и следующая стадия **не начинается**.
- Блокеры (crash/потеря данных/безопасность/регресс контракта) и мажоры закрываются до мержа;
  мажор можно вынести в follow-up только с записью причины, ID требования и планируемой стадии.

## 3. Что доставлено (по коммитам, проверено в дереве)

| Стадия | Что именно | Опорные коммиты |
|--------|-----------|-----------------|
| **R1** | Импорт cm-сессии (read-only `record.json` v3 → клипы, маркеры/именованные регионы, `studio/` как место состояния); приёмка на реальной `lissa-day-041226` (macOS, 2026-12-06) | `e3e501f`, `0093aa5`, `975c2bf`, `8aed012` |
| **R2-A** | Нативная запись концерта в cm-формате: `record.json` + `journal.jsonl` + `audiofiles/NN_role.wav`, equal lengths, sha256, prealloc/disk-guard, обработка потери устройства, RF64-ремонт (`WavRepair`) | `f55c2ac`, `e0f1962`, `f24c761`, `eaae96c`, `735605b`, `dd374f3`, `a3fa152`, `5630123` |
| **R2-A3** | UI записи: роли-чекбоксы, стерео-пары, диалог, полосы каналов, метры | `fd25f52`, `c6cdd48`, `9b5d989` |
| **R2-A3d/e** | Абсолютные канонические пути клипов + миграция legacy-относительных, восстановление устройства при старте (`applyPersistedDeviceSetup`), `--selftest-playback` | `66ea413`, `2916055`, `11f9fc7`, `810b091` |
| **R2b** | Модель Inputs/Tracks (`InputTrackModel`), запись с курсора (`startModelTake`), уникальные имена тейков, дубль-тейк, trim, Monitor `Console`/`Studio` + monitor gate, панель Inputs/Tracks | `fcb2af7`, `f8b018c`, `b97e089`, `c4bed64`, `c4ee89f`, `6c76b6e`, `eba9762`, `64d8375` (P0: монитор никогда не включается сам) |
| **R3** | Фиксированный пользовательский зум + follow (`TimelineViewState`), окно не перефитится при росте длины, персист вью, zoom-to-selection, rebuild из `record.json` с бэкапом, `--bench-project` | `d91b3b2`, `d5caf07`, `f9173b0` |
| **R4** | Стерео-метры треков, solo с bypass в рендере, мастер-полоса с лимитером, мастер-лимитер **плагином** (`MonitorLimiterPlugin`), stems по выбранным трекам, экспорт с прогрессом/cancel | `a0e89e8`, `b18653b`, `cab5889`, `9afbd8f`, `8fab97a`, `b59c00c`, `2e05e6c` |
| **Коррекция контракта** | Выходная защита = мастер-плагин в графе Edit: `LIM off` = жёсткий **0 dBFS**, `LIM on` = потолок (дефолт −1.0 dBFS, 0…−6), в оффлайн-рендер не попадает (bypass). Старый «клэмп в последнем device-callback» признан архитектурно невозможным и снят (FR-CAP-27) | `3735859`, `86e3a4e`, `07d6bcf` |
| **Gain staging** | Per-track метры pre-FX / post-FX / post-fader, пост-FX makeup (−12…+24 dB, шаг 0.5), подсказки (loss ≥3 dB за 2 с, low input −40 dB за 3 с), identity-маппинг model→engine (insert/MIDI сдвиги), persist | `87fbea5`, `d00d027`, `8fce810` |
| **R4b-1…3a** | Модель `routing.sends[]` (`RoutingModel.{h,cpp}`: `Receiver{REC,MON,MAIN}`, `SourceKind{Input,Track}`, `Tap{PostTrim,PreFader,PostFader}`), персист в Edit-state, пресеты, input monitor bus; затем два фикса: MON пишется только как микс, prune со сдвигом индексов, `close()` сбрасывает `monitorOn` (**но** последний блок остаётся в `tempBuffer` — B1, §4). Ревью пакета — **`changes requested`** (§4) | `7691d63`, `c25ebf8`, `660b3fa` |

Что реально есть в дереве сейчас: `src/studio/{RoutingModel,MonitorLimiterPlugin,TrackGainStagePlugin,StemsExport,WavExport,WavRepair,GainStageHints}.*`,
`src/ui/{StemSelection,CompactMeters,InputMenuModel,TimelineViewState}.*`. Чего **нет**:
`MonitorPanel`, `RoutingTab` — это остаток UI-части R4b (§5).

## 4. Ревью пакета `7691d63..660b3fa` — **закрыто: `changes requested`**

Вердикт `code-reviewer` на `660b3fa` (2026-12-10): **`changes requested`**. `approve` на `660b3fa`
**не выдано**, поэтому установка сборки с этого коммита была **преждевременной**: процесс
(`docs/DEVELOPMENT.md` §1–3, гейт 4) требует `approve` до установки и до следующей стадии.
Фиксы идут **отдельным пакетом**, следующее ревью — по **дельте**, `approve` будет на новый коммит.

| ID | Класс | Формулировка |
|----|-------|--------------|
| B1 | блокер | при `monitorOn=false`/`close()` последний мониторимый блок остаётся в неочищаемом `tempBuffer` JUCE и суммируется в каждый следующий блок; интеграционный тест проверял только флаги |
| B2 | блокер | `setMonitoringEnabled(true)` включает одновременно Tracktion device-monitor и `MON`-шину → на пресете `Overdub 1 mic` микрофон слышен дважды (гребёнка); гейт тейка глушил только device-monitor |
| MAJOR-1 | мажор | вставка трека не сдвигает существующие sends и не даёт новому треку sends |
| MAJOR-2 | мажор | `mixMonitorBlock` пишет максимум 2 канала |
| MAJOR-3 | мажор | у concert-сессий аудит-копия routing в `studio/notes.json` отсутствует (пишется только для ordinary-сессий) |
| MAJOR-4 | мажор | `fromVar`/`defaults` молча деградируют: нет `enabled` → `false`, мусор → пустая модель «успешно», дубли входов |

Полные формулировки и что именно должен закрыть фикс-пакет — `docs/EPIC9_GAPS.md` §7.2.
Решения владельца (2026-12-10, окончательные), обязательные для пакета: **`MON`-шина — единственный
путь мониторинга входов в v1** (device-monitor для входов всегда off, `monitoringEnabled` включает
только `MON`, гейт тейка глушит и её); **у входа один tap — `post-trim`**; оверлей Epic 3
переименовывается в **`Outputs`**, имя `Routing` отдаётся матрице; панель Monitor — **немодальный
оверлей по кнопке**.

## 5. Дальше по плану

| Очередь | Работа | Требования | Файлы (план) |
|---------|--------|-----------|--------------|
| 0 | **Фикс-пакет ревью** (следующий шаг): B1 — гасить/очищать MON при `off`/`close()` + аудио-тест; B2 — device-monitor для входов всегда off, `monitoringEnabled` включает только `MON`, гейт тейка глушит и `MON`; MAJOR-1 — сдвиг sends при вставке трека и sends для нового трека; MAJOR-2 — `mixMonitorBlock` на все выходные каналы; MAJOR-3 — аудит-копия routing для concert-сессий; MAJOR-4 — строгий `fromVar`/`defaults` (нет `enabled` → ошибка, мусор → ошибка, дубли отклоняются). Затем **ревью дельты** до `approve` | FR-RTM-4/6/14/17, FR-CAP-19/26 | `RoutingModel.{h,cpp}`, `Session.cpp`, `tests/*` |
| 1 | **UI R4b**: списки `→ Rec` / `→ Track ▾` / `→ Mon` (+уровень) в строках Inputs, `Input ▾` / `New track from this input` / `Monitor on/off + level` в стрипе трека, компактная **панель Monitor** — **немодальный оверлей по кнопке `Monitor`** (источники + уровень −60…+6 дБ шаг 0.5 + mute + общий уровень), вкладка **«Routing»** — три таблицы (Record/Monitor/Master), точки tap (зелёный/жёлтый/голубой) + легенда, «точка по умолчанию», пресеты `Concert 18ch` / `Overdub 1 mic` / `Board L/R`; в этом же пакете старый оверлей Epic 3 переименовать в **`Outputs`** («Outputs, Submixes & Cues») — файлы/классы не переименовываются, имя `Routing` отдаётся матрице | FR-RTM-10…14 | `src/ui/InputsTracksPanel.cpp`, `MixerPanel.cpp`, новый `MonitorPanel.*`, новый `RoutingTab.*`, `MainComponent.*`, `RoutingPanel.cpp` (только заголовок/кнопка) |
| 2 | **Track→MON**: send-плагин + ring buffer, задержка на блок — сейчас модель принимает `TRK→MON`, но **звука нет**; отдельная стадия после фикс-пакета и UI | FR-RTM-7/11/17 | `Session.cpp`, плагин сенда |
| 3 | **R5 — автоматизация** (фейдер/панорама, read/touch/latch/write, один проезд = одна undo, lane-UI на зуме R3) | FR-AUT-1…8 | `Session.*`, lane-UI |
| 4 | **R6 — мастеринг**: LUFS/TP (EBU R128), рендер региона/трека/стемов, доставка `studio/Renders/*.wav` 24/48 + JSON-отчёт, A/B с эталоном `cm` (`<cm-project>/master/*.wav`), решение по dither (R6-9, дефолт off на 24 бит) | FR-MST-1…7, FR-AB-1…5 | `WavExport.*`, новый `Renders/` |
| 5 | **R7 — наставник** (opencode-агент вне приложения, `studio/mentor/context.json`) | FR-MM-16 | docs/skill |
| 6 | **Soak 2 ч × 18 кан. через USB-петлю** + `kill -9` drill — гейт D31; без него живые концерты остаются на `cm-record` | NFR-CAP-1…5 | `docs/RECORDING_SOAK.md` |

## 6. Как поставить сборку (macOS)

```bash
gh run download <runId> -n raw-radio-studio-0.1.3-macos      # артефакт из CI (dmg)
# имя файла: raw-radio-studio-0.1.3-macos-arm64.dmg (или -x86_64; dmg одноархитектурный)
hdiutil attach -nobrowse raw-radio-studio-0.1.3-macos-arm64.dmg
cp -R /Volumes/raw-radio-studio/raw-radio-studio.app /Applications/
hdiutil detach /Volumes/raw-radio-studio
xattr -dr com.apple.quarantine /Applications/raw-radio-studio.app
RRS_DEBUG_GUI=1 open -a raw-radio-studio                      # запуск с диагностикой GUI
```

Артефакты CI (`.github/workflows/ci.yml`): `raw-radio-studio-<версия>-macos` (`dist/*.dmg`),
`raw-radio-studio-<версия>-linux` (`.AppImage` + `.deb`), retention 14 дней; сборки **неподписанные**
(notarization отложена, §8.5 спеки). Сборка под конкретный пакет ревью — только с коммита, у
которого есть `approve` и зелёный CI.

## 7. Ключевые решения (D26–D33, спека §12)

| ID | Решение |
|----|---------|
| D26 | Студия — **единственный** инструмент сведения/мастеринга; внешних DAW нет; только сторонние плагины (своего DSP нет); бит-в-бит воспроизводимость не обещается — детерминизм живёт в `cm` |
| D27 | Импорт cm-сессии — **read-only**, файловый; маркеры → маркеры/именованные регионы; состояние студии — в `<cm-project>/studio/` |
| D28 | Доставка — **только WAV 24 бит на частоте сессии** (сессия/регион/стемы); MP3 320 + ID3 + checksums — вне приложения (`cm`/ffmpeg) |
| D29 | Запись — **нативный рекордер в студии** (свой writer thread, 18–32 моно-канала, метры/армы на канал, пресеты), не супервизор над `cm-record` |
| D30 | Формат записи — cm-совместимый (`record.json` v3 + `journal.jsonl` + `audiofiles/*.wav`); RF64 — писателем JUCE; `verify`/`repair` делегируются CLI `cm-record` |
| D31 | Гейт переключения: живые концерты на `cm-record`, пока не пройден soak (2 ч × 18, 3 ч × 32, 0 xrun, equal lengths, verify/repair зелёные, `kill -9` drill) |
| D32 | Маршрутизация студии: приёмники **`REC` / `MON` / `MAIN`**, типизированные источники **`IN 1..N`** (каналы устройства; XR18 = 18, не предел) и **`TRK 1..N`**, точки съёма **`post-trim` / `pre-fader` / `post-fader`**; списки — основной UI, «Routing» — обзорная матрица; дубли отправок отказывает **модель**; в пульт студия **не пишет** (никаких OSC/MIDI/сеть) |
| D33 | Состояние маршрутизации — **Edit state** (`routing.sends[]` как custom ValueTree в `.tracktionedit`) = единственный источник истины; `studio/notes.json` — только аудит-копия (расходятся → побеждает Edit, копия перезаписывается). `Board L/R` = два моно-трека + линк-пара, **не** стерео-трек; пресет задаёт только sends |

Матрица и инварианты (FR-RTM-1…17):

| Приёмник | Источники | Tap | Правила |
|----------|-----------|-----|---------|
| `REC` | `IN 1..N` | `post-trim` | один источник на канал; два armed-трека с одного входа = **два файла + бейдж-предупреждение**, не ошибка |
| `MON` | `IN` + `TRK` | вход `post-trim` (v1 — **единственный** tap; `post-fader` для входа появится вместе с input-фейдером/FX), трек `post-fader` | своя громкость на источник (−60…+6 дБ, шаг 0.5) + отдельный mute; **монитор никогда не включается сам**; выход на встроенные динамики — подтверждение с предупреждением о петле |
| `MAIN` | `TRK` | `post-fader`/pan | мастер-сумма + мастер-лимитер; `TRK→MON` и `TRK→MAIN` одновременно — намеренно (наушники vs микс) |

Инварианты: **усиление применяется ровно один раз** (при `post-trim` фейдер входа не звучит,
при `post-fader` — звучит; уровень ячейки добавляется один раз); **запись pre-fader** — mute, solo,
фейдеры и уровень монитора не меняют файл; **trim = запись**, **input fader = монитор**,
**track fader = мастер**; `LIM off` = 0 dBFS, `LIM on` = потолок; лимитер — мастер-плагин и в
оффлайн-рендере bypass.

## 8. Известные ограничения (проверено в коде, не переоткрывать)

Полный список — `docs/EPIC9_GAPS.md` §4 (R1 §4.1, R2/R2b §4.2). Главное для текущей работы:

1. **`TRK→MON` не звучит.** Модель принимает send, аудио-пути нет — send-плагин + ring buffer и
   задержка на блок остаются в работе (см. §5, шаг 2).
2. **Дубль-тейк = копия файла.** Tracktion даёт одному входу одну цель записи, второй armed-трек
   получает побайтовую копию — та же performance, не независимый второй дубль.
3. **RF64-writer для merged >4 ГиБ отсутствует.** Мультисегментный тейк (рестарт графа) склеивается в
   обычный WAV; выше 4 ГиБ (≈ 8.28 ч 24/48 моно) — вне контракта. Односегментные тейки идут через
   RF64-путь JUCE.
4. **Per-track output routing на произвольные пары выходов XR18** — `later` (микс уходит в Out 1/2).
5. **LUFS/LUFS-M/TP — R6**, сейчас их нет.
6. **Headless-аудиотест `MON` ограничен.** В хостед-харнессе (`AudioEngine(false)`) tap — это
   `callbacks[0]`, где выход алиасит вход, и alias-guard штатно отключает запись `MON`; математика
   микса покрыта юнит-тестами `monitorCellGain`/`mixMonitorBlock`. Поэтому накопление блока в
   `tempBuffer` (B1, §4) этот путь не ловит — фикс-пакет обязан добавить отдельный тест на
   «MON замолкает при off/close»; «слышно ли» — по-прежнему приёмка на Mac + наушники.
7. Нет runtime-восстановления по журналу, нет счётчика xrun в UI, нет блокирующего алерта при потере
   устройства, `cm-record verify|repair` не обёрнуты, `record.json` в CI со схемой не сверяется,
   32-канальная запись не замерена.
8. **Общего monitor level нет.** Монитор входов идёт **только** через `MON`-шину (v1, решение
   владельца 2026-12-10): device-monitor Tracktion для входов не используется, поэтому вход не
   слышен через FX/фейдер записываемого трека — это осознанно. Per-source уровень и mute есть в
   модели (`RoutingModel::Send.gainDb`/`mute`), но **не в UI**; **общий** уровень монитора
   (FR-RTM-11) — слайс в плане, не реализован. Trim `WaveInputDevice::inputGainDb` общий для записи
   и мониторинга by design (R2b-3). **До фикс-пакета** (B2, §4) сборка включает device-monitor вместе
   с `MON`-шиной: на `Overdub 1 mic` микрофон слышен дважды.
9. Точность `--bench-project` частичная: `scrollFps`/`zoomOpsPerSec` — тайминги view-функций, не
   рендера; SLA на 18-канальной 56-минутной фикстуре **не замерен** (NFR-MM-1…4 не приняты).

## 9. Тест-сессии (проверено на месте, 2026-12-10)

| Путь | Что внутри |
|------|-----------|
| `~/Downloads/test/test1.tracktionedit` | маленький Edit (13.5 KB), 3 входа — быстрый смоук модели/маршрутизации |
| `~/concerts/rap-061226-nik-7` | `record.json` v3 + `journal.jsonl` + `audiofiles/`: **3 канала** (`mic`, `room_l`, `room_r`), `frames = 11 107 584` ⇒ **231.4 с** |
| `~/concerts/projects/lissa-day-041226` | реальная сессия-эталон: `raw/recording.json`, **4 канала** (`mic_1`, `mic_2`, `room_l`, `room_r`), `frames = 160 599 296` ⇒ **3345.8 с = 55:45**; эталон мастеринга от `cm`: регион «Нико - трек 1» 100.2 с, `report/master.json` — **−13.6 LUFS / −1.9 dBTP** |
| `~/concerts/_acceptance/concert-2026-12-07` | приёмочный набор: `concert-2026-12-07/`, `logs/`, `report/`, `run/` |

18-канальной 56-минутной фикстуры на диске **нет** — её нужно генерировать харнесом (~8.6 ГБ
24/48) прежде чем принимать любые числа SLA.

## 10. Долг документации — синхронизирован 2026-12-10, остаток

Закрыто этим пакетом: `docs/EPIC9_GAPS.md` §5.4 (R4-1 → `delivered`, R4-3 → `partial`, R4-8 →
`delivered` с открытым «heavily limited», R4-10 → `delivered`) и §5.4b (модель/персист/пресеты →
`delivered`, UI/`TRK→MON`/приёмка → `open`), плюс §4.2 п.15 (мониторинг только через `MON`-шину) и
новый §7.2 с вердиктом ревью; `docs/STUDIO_SPEC.md` 1.14.0 (FR-RTM-4 v1-оговорка, поверхность панели
Monitor, переименование `Outputs`/`Routing`); `docs/USAGE*` — кнопка `Outputs`.

Остаток: раздел про маршрутизацию (`Rec`/`Track`/`Mon`, панель Monitor, вкладка `Routing`) в
`USAGE.md`/`USAGE_RU.md` **не описан** — писать, когда UI появится в дереве (сейчас его нет).
Статусы R4/R4b снова трогать только в пакете, который меняет соответствующий код.

## 11. Факты и проверки, на которых построен файл

- `git status --porcelain` — на момент составления: пусто (untracked был только этот файл);
  `git rev-parse --short HEAD` → `660b3fa`.
- `git log --oneline` / `git show --stat` по `7691d63`, `c25ebf8`, `660b3fa` — состав пакета R4b;
  `git show --stat` по `a0e89e8` (стерео-метры), `b18653b`/`2e05e6c`/`07d6bcf`/`cab5889` (лимитер),
  `8fab97a`/`b59c00c` (стемы + прогресс/cancel), `87fbea5`/`d00d027`/`8fce810` (gain staging) —
  статусы §3 `EPIC9_GAPS.md`.
- `gh run list --limit 6` → все `success`; `gh run view 48591139689` → `headSha = 660b3fa`, `success`.
  **Зелёный CI не заменяет ревью** — вердикт по пакету `changes requested` (§4).
- `grep add_test CMakeLists.txt` → 10 регистраций CTest.
- `src/studio/RoutingModel.h` — `Receiver{REC,MON,MAIN}`, `SourceKind{Input,Track}`,
  `Tap{PostTrim,PreFader,PostFader}`, `Send` (`enabled`, `gainDb`, `mute`), `Preset`; `Session.h` —
  `getLinkGroups`, `monitorGateEnabled`, `setMonitorMode`; `WavExport.h` — `getProgress()/cancel()`;
  `ui/MixerPanel.h` — `limiterToggle`/`limiterCeiling`; `studio/GainStageHints.h` — порог 3 dB/2 с,
  low input −40 dB/3 с, makeup −12…+24 шаг 0.5; `ui/MixerPanel.cpp` — два бара L/R на стрип.
- `Session::writeStudioTakeNotes` — пишет `routing` в `studio/notes.json` только для ordinary-сессий;
  concert-путь (`writeStudioNotes`) ключа `routing` не содержит (MAJOR-3, §4).
- `Session::applyMonitoringToDevices` / `beginMonitorGate` — device-monitor включается вместе с
  `monitorOn`, гейт тейка снимает только device-monitor (B2, §4).
- `RoutingModel::fromVar` — `enabled` читается как `(bool) getProperty("enabled")` (нет ключа → false),
  мусор даёт пустую модель с `true` (MAJOR-4, §4).
- `python3` по `record.json`/`recording.json` — каналы и `frames` тест-сессий (§9).
- `ls src/ui` — `MonitorPanel`/`RoutingTab` отсутствуют (UI R4b не начат).
- Версия из `CMakeLists.txt` → `VERSION 0.1.3`; имя артефакта из `.github/workflows/ci.yml` →
  `raw-radio-studio-${{ env.STUDIO_VERSION }}-macos`.
- **Не выполнялось здесь:** сборки, `ctest`, ASan, установка dmg, приёмка на железе — это гейты 2 и 5,
  они закрываются автором и владельцем, а не этим документом. Числа тестов (CTest 10, unit 112,
  integration 121) — **по отчётам агентов**, в этом хендоффе не перепроверялись.
