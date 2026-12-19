# HANDOFF — новая сессия оркестратора (2026-12-19)

Компактный снимок состояния проекта `raw-radio-studio` для новой сессии оркестратора. Полный
оперативный снимок — [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) (§1, §6.6, §7.7–§7.12,
§11); статусы пакетов — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) (`§5.4q`–`§5.4u`); план — 
[`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md) (§1, §1.5, §2, §4, §3, §5); канон требований —
[`STUDIO_SPEC.md`](STUDIO_SPEC.md) (1.18.0).

## 1. Где мы сейчас

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `be80300`** (`docs(concert-prep): record Open, 0.1 dB faders and mono meters delivery`; код-HEAD `main` **`4f71621`** — `merge: concert-prep — concert session Open, 0.1 dB faders, mono input meters`). P3 полностью закрыт (`4bc00dc` + `76cbf02`; docs `1a1a0df`), concert-prep доставлен (`4f71621`: `d390741` + `2caa5d0`). Рабочее дерево чисто; docs-коммиты не запушены |
| Гейт 2 | **concert-prep (`2caa5d0`, merge `4f71621`):** Release **12/12** (`341.26 s`) + ASan **12/12** (`390.72 s`) на 105; **P3-3/P3-4 UI (`0f4b37d`, merge `76cbf02`):** Release **12/12** (`334.23 s`) + ASan **12/12** (`384.92 s`); **P3 база (`4bc00dc`):** Release 12/12 (`331.69 s`) + ASan 12/12 (`380.10 s`); на `14d4f7c` был зелёный (`331.46 s`/`380.09 s`) |
| Локальные числа concert-prep (`2caa5d0`) | автор: fast-set **3/3**, unit **219 / 83 231**, integration `concert Open*,concert recording*` **8/172**, `check_ui_ascii.py src --i18n` OK, `add_test`=12 (на `d390741`: unit 219 / 83 191, `concert Open*` 2/46); ревьюер: integration `concert Open*` **4/4 (76 assertions)** |
| Локальные числа P3-3/P3-4 UI (`0f4b37d`) | автор: fast-set **3/3**, unit **216 / 82 768**, targeted integration **28/28 (1053)** на Mac, `check_ui_ascii.py src --i18n` OK, `add_test`=12 (+4 integration, 3 обновлены); ревьюер: unit **216 / 82 768**, **8 новых ключей EN/RU**, **6 удалено** |
| CI (необязателен) | **не гейт**, не переоткрывать (`DEVELOPMENT.md` §1, owner decision 2026-12-15). Run P3 **`50450653832`** — на момент записи `queued` (ubuntu in_progress, macOS/asan queued), проверить позже; P0.5/P1 — `completed/cancelled` (ubuntu+asan success, macOS/publish cancelled — не блок); FX-фикс `50373614280` — перепроверить; P0 `50287023067` — перепроверить |
| Гейт 2 / тесты P3 (база) | Release **12/12** (`331.69 s`) + ASan **12/12** (`380.10 s`) на 105; локально fast-set 3/3, unit **214 / 82 434**, targeted integration **88/88 (3724)**, `add_test`=12, `check_ui_ascii.py src --i18n` OK |
| Ревью P3 (база) | 1-й раунд `changes requested` (B1 bus-listen New/Open, B2 autosave, M1 send undo/drag, M2 `loadMixFile` UAF, M3 lazy loudness meter, миноры) → фикс `edfc364` → **`approve with comments`** (follow-ups — §7.12) |
| Ревью P3-остатка | **дельта `approve with comments` на `0f4b37d`** (`14d4f7c` + фикс `0f4b37d`; 1-й раунд `changes requested` — B1 wrong-scope Clip/Master paste, M1–M8); **смержен `76cbf02` — delivered**; открытые follow-up'ы (M-A пустая цепь-очистка — Major и др.) — `EPIC9_GAPS.md` §5.4v, `HANDOFF_MIX_MASTERING.md` §7.13; `docs/UX_FX_WINDOW.md` §8 синхронизирован |
| Ревью concert-prep | **`approve` на `2caa5d0`** (`d390741` + фикс `2caa5d0`, merge `4f71621`; на `d390741` — `approve with comments`: Major `deviceLost` на idle-подготовленной сессии + 2 minor); **delivered** — FR-CAP-28 (Open), FR-MX-9 (фейдеры 0.1 дБ), FR-MET-1 (моно-VU); открытые follow-up'ы (§5.4w / §7.14): Enter/Esc в TextEditor, ранний транспортный Record до ready, makeup без wheel, concertTakeStartedMs/concertLimitMinutes nit, destructor flush InputsTracksPanel nit |
| Следующий шаг | **Приёмка владельцем установленной сборки** (`P3 76cbf02` + `concert-prep 4f71621`, docs-состояние `be80300`) по `MANUAL_TEST_CONCERT_PREP.md`, `MANUAL_TEST_C4.md` (§3a), `MANUAL_TEST_P1.md`/`MANUAL_TEST_C3.md`, `MANUAL_TEST_I18N.md`, `MANUAL_TEST_FX_WINDOWS.md`; затем **P2** → **P4** → **P5** → **P0.5b** → пакет **R** → **агент**; open follow-up'ы P3 и concert-prep — отдельной строкой |
| Установленная сборка | **P3 (`76cbf02`) + concert-prep (`4f71621`) — `installed — awaiting owner acceptance`** (devops, 2026-12-19): сборка Release `scripts/local-macos-build.sh --jobs 4` (configure 9 s, build 241 s, ccache 411/784 = 52.42 %), `--version` 0.1.3 (JUCE 9.0.3, Tracktion Engine 3.5.0), Info.plist 0.1.3; **dmg** `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **14 921 825 B**, mtime **2026-12-19 14:14:51 MSK**, sha256 `da877660a0e0d42f71184b6856a5e160d5c88b2c0462c118abd4e1a7aa3e7220` (`hdiutil verify` VALID, `make-dmg` exit 0); бинарь `/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio` — **32 201 984 B**, sha256 `1538df7d525bd26e2eab4cfbe564fe7724aecb4f1ea1d1bc0e1420eed4759e91`; `--version` 0.1.3 (exit 0); quarantine снят; **GUI не запускался**. В сборке: P3-3/P3-4 UI, кнопка Open в диалоге концерта, фейдеры ±0.1 дБ/тонкий drag, моно-VU. **Rollback:** `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261219T111459Z/raw-radio-studio.app` — прежняя установленная сборка, фактический бинарь sha256 `6d22210f7d25a79517e17b240391deb29383dfd9ada3ef849b6cc8ebb053cef1` (0.1.3; **расхождение**: ранее задокументирована `9ba8bdde…`, причина не разбиралась); 9 старых бэкапов + `app-installed-bd916697/` не тронуты |
| Спека | `STUDIO_SPEC.md` **1.18.0** (FR-CAP-28, FR-MX-9, FR-MET-1 — **delivered** merge `4f71621` (`d390741` + `2caa5d0`, гейт 2 на `2caa5d0` 12/12), FR-MM-17, D34, уточнения NG9/FR-MM-2/FR-MM-15; P3-3/P3-4 UI — delivered `76cbf02`, гейт 2 на `0f4b37d` 12/12; ранее 1.17.0 — delivery note P3 база) |
| Старые откатные сборки | `$TMPDIR/raw-radio-studio-rollback/`: `…20261218T194343Z/` (P1), `…20261218T182325Z/` (P0.5), `…20261218T141128Z/` (P0), `…20261218T113710Z/` (C3), `…20261216T164449Z/` (C2), `…20261216T122905Z/` (C1), `…20261216T080322Z/`, `app-installed-bd916697/` |

## 2. Что доставлено

| Пакет | Коммиты / merge | Суть | Чек-лист / статус |
|---|---|---|---|
| **P0** | `ce31589`, `2827807`, merge `c877ab9` | FX fit-or-hide, drag/resize FX+Markup, persist `ui.scenesFollowRegions` + restore | `MANUAL_TEST_FX_WINDOWS.md`, `EPIC9_GAPS.md` §5.4q |
| **P0.5** | `9a3dea4`, `5716431`, merge `c8c35b7` | локализация UI EN/RU: `TextKey`/713 ключей, `UiTranslationsRu.cpp`, `ui.language`, Settings → Язык + prompt | `MANUAL_TEST_I18N.md`, §5.4r; ошибки `src/studio` — EN до **P0.5b** |
| **P1** | `864029c`…`24e326e`, merge `e12d9f2` | MixRecipe v3 (`clipEdits`, `enabled`, `pluginsExact`), точные структурные сцены (`persist=false` без записи, rollback), bypass per-plugin + monitoring, multi-clip remap, `WavExport` temp+rename, `--verify` multi-clip/return-aware (`relativeSources` INFO), `PluginSettingsTransfer.h` + `setMixScenes`/`apply*ToScenes`/`apply*ToTrack` | `MANUAL_TEST_P1.md`, §5.4s; миноры §7.10 |
| **FX-фикс** | `0d6f930`, merge `833cf2f` | слайдеры built-in сразу показывают живые значения (`currentValue`), ключ `paramID`/`name`, poll 5 Гц, без ложных save/undo | §5.4t; миноры §7.11 |
| **P3** | `130fc1c`, `423cf1f`, `0badcc9`, `16525ab`, `793dca8`, `edfc364`, merge `4bc00dc` | P3-1 шины/посылы/return + transient bus-listen; P3-2 мастер-цепь, лимит 16, live LUFS-I/S/TP/LRA + GR (`LoudnessMeterPlugin`), источник `Master` в FX; P3-3 (часть) `mix.json` Save/Load в GUI; P3-4 pure `SceneBadgeModel` + EN/RU-ключи | `MANUAL_TEST_C4.md`, §5.4u; миноры §7.12; **P3 частично** |
| **P3-3/P3-4 UI** | `14d4f7c` + фикс `0f4b37d`, merge **`76cbf02`** (ветка `feat/p3-3-p3-4-ui`) | Copy/Paste settings/chain в FX (2-я строка, зона 124 px, кнопка `To track...` + меню), пикер `TrackPickDialog`/диалог `RegionApplyDialog` (top-level `DialogWindow`), меню региона Apply to same group/selected regions (источник — текущий микс), бейджи сцены через `SceneBadgeModel` (dirty через `hasUnsavedSceneEdits()`), предупреждения apply в статус, restored-бейдж `Marker_ScenesRestoredBadge`; +8 ключей EN/RU, −6 | **delivered** (P3 полностью закрыт; §5.4v); ревью: 1-й раунд `changes requested` (B1, M1–M8) → дельта `approve with comments` на `0f4b37d`; гейт 2 на `0f4b37d`: Release 12/12 `334.23 s` + ASan 12/12 `384.92 s`; локально fast-set 3/3, unit 216 / 82 768, targeted integration 28/28 (1053), `add_test`=12; open follow-up'ы — §7.13 (M-A и др.); UX §8 синхронизирован; приёмка — `MANUAL_TEST_C4.md` §3a; **в установленной сборке** (P3 `76cbf02` + concert-prep `4f71621`; dmg `da877660…`, бинарь `1538df7d…`, installed — awaiting owner acceptance) |
| **concert-prep** (delivered) | `d390741` + фикс `2caa5d0`, merge **`4f71621`** (ветка `feat/concert-prep` от `76cbf02`) | **Open** (FR-CAP-28: `[Open][Record][Cancel]`, подготовка без `session.record()`, статус `Main_ConcertSessionOpened`, старт транспортным Record; закрытие без записи → `status: planned`, cm DATA-04; `cm import` → `recording-planned`; тейк с 0 кадров → `failed`/`channel-error`), **фейдеры 0.1 дБ** (FR-MX-9: `FaderDragMath.h`, колесо 0.1 дБ / тачпад ×8 accumulate, тонкий drag 0.1 дБ/px, debounced save 400 мс на burst, `WheelSlider` в Inputs без jump-to-click, `makeup` не тронут), **моно-VU** (FR-MET-1: `MixerMeterModel::meterIsMono`, дефект закрыт) | **delivered** (merge `4f71621`; §5.4w); ревью `approve with comments` на `d390741` (Major deviceLost-idle + 2 minor) → **`approve` на `2caa5d0`**; гейт 2 на `2caa5d0`: Release 12/12 `341.26 s` + ASan 12/12 `390.72 s`; локально автор fast-set 3/3, unit 219 / 83 231, integration `concert Open*,concert recording*` 8/172, `add_test`=12; ревьюер `concert Open*` 4/4 (76); открытые follow-up'ы — §7.14; **в установленной сборке** (dmg `da877660…`, бинарь `1538df7d…`, installed — awaiting owner acceptance); чек-лист `MANUAL_TEST_CONCERT_PREP.md` |
| **Установка P3 + concert-prep** (devops) | main `be80300` (код `4f71621`: P3 `76cbf02` + concert-prep `4f71621`) | dmg `da877660…` (14 921 825 B, mtime 2026-12-19 14:14:51 MSK, verify VALID), бинарь `1538df7d…` (32 201 984 B), `--version` 0.1.3, quarantine снят, GUI не запускался | **installed — awaiting owner acceptance**; rollback `…20261219T111459Z/` (бинарь `6d22210f…`, расхождение с ранее задокументированной `9ba8bdde…`); детали — `HANDOFF_MIX_MASTERING.md` §1 |

## 3. Концерт-итог и очистка (2026-12-19)

- **Релиз откопирован владельцем и удалён** из `~/concerts/concert-2026-12-12/studio/Renders/`;
  старые `studio.bak-*` и temp-артефакты удалены; освобождено ~**65.5 GiB** → **164 GiB free**.
- **Оставлено:** `studio/` **215M** — `notes.json` (38 маркеров), `session.tracktionedit`
  (объединённый Edit, **30 сцен v3 exact** merged Doob+ВОЛЕРУМ/BLOOD, NB sends disabled,
  `--verify ok`), `mix/` (30 audit JSON v3), `mix-work/` (рецепты/знания/логи, `reclaim/REPORT.md`),
  `audiofiles/` **19G**, `record.json`, `journal.jsonl` (17M), `report/`.
- **Live merged sha (на диске 2026-12-19):** `session.tracktionedit` **`4773caac…`**,
  `notes.json` **`82246dc4…`** (ранее `6a024dc9…`/`0e11f6a1…`).
- **Reclaim prealloc-хвоста:** хвоста нет (`st_blocks = 1.82G/файл`; over-allocation 2 816 B/файл =
  округление APFS; sha 11/11 after=before; `cm record verify` exit 0; `mix-work/reclaim/REPORT.md`,
  `SHA256SUMS` 15 строк).
- **`~/concerts/_acceptance`** почищен **687M → 80K** — оставлены `BASELINE_XR18.md`,
  `baseline-xr18-2026-12-06/`, `ROUTING_XR18.md`.
- **Aftershock 04–08 итог:** round dynamics + owner balance — comp outputs owner: mic +1.5…+2.07,
  git +2.2…+3.22, bass +2.44/+2.14/0/0; looser thr/ratio/attack; master comp thr .38 ratio .60
  out 0; **LRA 2.9 / 2.2 / 2.7 / 7.2 / 3.6**, LUFS **−13.5**, TP **−2.1…−4.1**; остальные песни
  не трогались; релиз у владельца (`Renders/` в студии удалён).
- **Не трогать** концерт/сессию/`studio/` без явной просьбы владельца.
- **Новый концерт — 2026-12-19 вечером:** **Open** доставлен (`4f71621`, concert-prep) и в
  установленной сборке (dmg `da877660…`, бинарь `1538df7d…`, installed — awaiting owner
  acceptance); старый `concert-2026-12-12` не трогать.

## 4. Что осталось (очередь)

1. **Приёмка владельцем установленной сборки** (`P3 76cbf02` + `concert-prep 4f71621`, dmg
   sha256 `da877660…`, бинарь `1538df7d…`; **installed — awaiting owner acceptance**, GUI не
   запускался): `MANUAL_TEST_CONCERT_PREP.md` (Open/фейдеры/моно-VU), `MANUAL_TEST_C4.md` (§3a
   P3-3/P3-4 UI), `MANUAL_TEST_P1.md` / `MANUAL_TEST_C3.md`, `MANUAL_TEST_I18N.md`,
   `MANUAL_TEST_FX_WINDOWS.md`. Владелец ещё не принимал — не выдавать за принятое.
2. **После приёмки — P2 автоматизация** (`PLAN_STUDIO_LEVEL.md` §3): pan-кривая треков,
   volume/pan мастера, linked-pair одна кривая, `read/touch/latch/write`, write-on-move,
   GUI-лейн (добавить/сдвинуть точку, Bézier, zoom/snap), поля рецепта v3 (согласовать схему
   при реализации), P2-2 — автоматизация параметров плагинов.
3. **P4 — R6/A-B/живые метры + VST-набор** (`PLAN_STUDIO_LEVEL.md` §5): R6 follow-ups (`version`
   в `masterChain`, фоновый замер, A/B, мастер-секция — часть уже в P3), declip/HPF/gate, VST-набор,
   brickwall-лимитер как отдельный пакет/решение.
4. **P5 — backlog (решение владельца 2026-12-19): стерео-спред/ширина (Haas / doubler / widener)
   + внешние/свои плагины** (`PLAN_STUDIO_LEVEL.md` §5.5; FR-MM-17, D34, NG9/FR-MM-2 уточнены,
   FR-MM-15 расширена, ADR 0006 planned): универсально для любого источника — трек/инструмент,
   группа/шина, return, мастер; параметры amount/delay/decay/mono compatibility + моно-проверка;
   пер-секционно — производная от P2-2 автоматизации/редактирования; **внешний** плагин из
   курируемого набора (кандидаты не утверждены без проверки лицензии/arm64/формата/state ≤ 2 MiB/
   моно-совместимости) + **свой** плагин отдельным плагин-проектом (свой репозиторий/лицензия),
   хостится как сторонний, **не бандлится** (NFR-L-5).
5. **P0.5b** — перевод ошибок/сообщений движка `src/studio` (разблокирован после P1-2; в v1 EN).
6. **Пакет R** — recorder prealloc-tail (`PLAN_STUDIO_LEVEL.md` §2a / `EPIC9_GAPS.md` §4.2 п. 20).
7. **Агент** — Ollama/105, tool-calling модель (`MIXING_GUIDE.md` §4; очередь (g) в
   `PLAN_MIX_GUI_AGENT.md` §5b).
8. **Open follow-up'ы — отдельной строкой (не блокеры):**
   - **concert-prep** (`EPIC9_GAPS.md` §5.4w / `HANDOFF_MIX_MASTERING.md` §7.14): `Enter`/`Esc` в
     `ConcertRecordDialog::keyPressed` при фокусе в `TextEditor` (JUCE потребляет Return/Esc —
     проверить/`KeyListener`); ранний транспортный Record после Open до `isConcertRecordingReady()`
     даёт «still initialising» (может понадобиться второе нажатие); `makeup` слайдер без wheel/
     шаг 0.5; `concertTakeStartedMs`/`concertLimitMinutes` фактически не читаются (nit);
     `InputsTracksPanel` destructor flush `save()` на закрытой сессии (nit);
   - **P3-3/P3-4 UI** (§5.4v / §7.13): **M-A** пустая цепь-очистка (Major), poll
     `sceneDirtyProvider`, instrument-фильтр, copy-warnings, дубли capture-warnings, clipboard-clear
     тест, mid-step rollback clip/master, external на bus/clip, `hasUnsavedSceneEdits` e2e, дубли
     settings-core/chain-planner, nit'ы; также reorder треков / clip drag (вне P3);
   - follow-up-миноры прошлых ревью: P1 — §7.10; FX-фикс — §7.11; P3 база — §7.12; P0/P0.5 —
     §7.8/§7.9; C1–C3 — `EPIC9_GAPS.md` §5.4m–§5.4o.
9. **Зафиксировать расхождение rollback-бинаря:** прежняя установленная сборка фактически имела
   бинарь `6d22210f…`, а не задокументированную `9ba8bdde…` (P1+FX-фикс, 2026-12-18); причина не
   разбиралась — при необходимости разобрать отдельно (не блокер).
10. **Концерт `concert-2026-12-12`** и новый концерт 2026-12-19 вечера — не трогать без просьбы.

## 5. Где лежат доки, артефакты и бэкапы

- **Доки:** `docs/HANDOFF_MIX_MASTERING.md` (оперативный снимок + §11 стартовый промпт),
  `docs/EPIC9_GAPS.md` (статусы §5.4q–§5.4w + задачи R5/R6), `docs/PLAN_STUDIO_LEVEL.md` (план
  P0/P0.5/P1/P3/P2/P4/P5 + concert-prep §4.5), `docs/PLAN_MIX_GUI_AGENT.md` (§5a/§5b очередь),
  `docs/STUDIO_SPEC.md` (1.18.0), `docs/USAGE_RU.md`/`USAGE.md` (§10/§12/§13/§17),
  `docs/UX_FX_WINDOW.md` (§8 синхронизирован с кодом `0f4b37d`), `docs/MIXING_GUIDE.md` §11.1 (и §6.1 — стерео-ширина,
  planned), чек-листы `MANUAL_TEST_{C1_C2,C3,C4,FX_WINDOWS,I18N,P1,CONCERT_PREP}.md`,
  `docs/README.md`, этот файл.
- **Артефакт:** установлено **P3 (`76cbf02`) + concert-prep (`4f71621`)** — dmg `da877660…`
  (`dist/raw-radio-studio-0.1.3-macos-arm64.dmg`, 14 921 825 B, mtime 2026-12-19 14:14:51 MSK),
  бинарь `1538df7d…` (32 201 984 B), `installed — awaiting owner acceptance` (GUI не запускался);
  rollback `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261219T111459Z/`
  (прежняя установленная сборка, фактический бинарь `6d22210f…` — **расхождение** с ранее
  задокументированной `9ba8bdde…`); история dmg — в `HANDOFF` §1.
- **Бэкапы отката:** `$TMPDIR/raw-radio-studio-rollback/…` (см. таблицу §1).
- **Концерт:** `~/concerts/concert-2026-12-12/` — `audiofiles/` 19G, `studio/` 215M
  (`session.tracktionedit`, `notes.json`, `mix/regions/` 30 JSON, `mix-work/` вкл. `reclaim/`);
  **`Renders/` нет** (релиз у владельца); `~/concerts/_acceptance/` — 80K (baseline/ROUTING).
- **Релизные бэкапы (temp):** `$TMPDIR/release-before-*` — наличие проверить перед чисткой
  (не удалять без указания владельца).

## 6. Готовый стартовый промпт для оркестратора новой сессии

```text
Ты — оркестратор проекта raw-radio-studio (/Users/mac/projects/raw_radio/raw-radio-studio).
Роль: декомпозировать задачу, вести разработку через профильных агентов (cpp-audio-dev /
frontend-dev / designer / docs-writer / code-reviewer / devops), гонять гейты, фиксировать
статусы в доках и отдавать владельцу отчёт с фактами; сам не выдумывай числа и не трогай код
вне выданных пакетов без решения владельца.

Состояние на 2026-12-19 (вечер): main HEAD be80300 (docs(concert-prep); код-HEAD main 4f71621 —
merge concert-prep: concert session Open, 0.1 dB faders, mono input meters; ветка feat/concert-prep
от 76cbf02 = d390741 + фикс 2caa5d0, ревью approve with comments на d390741 (Major deviceLost-idle
+ 2 minor) → approve на 2caa5d0, гейт 2 на 2caa5d0 Release 12/12 341.26 s + ASan 12/12 390.72 s).
Ранее main 1a1a0df (docs P3-3/P3-4 UI) / 76cbf02 (P3 remainder: 14d4f7c + 0f4b37d, approve with
comments на 0f4b37d, гейт 2 12/12 334.23 s / 384.92 s). ОБЕ ЧАСТИ В MAIN: P3 полностью закрыт
(base 4bc00dc + 76cbf02) + concert-prep (4f71621). Локально concert-prep: автор fast-set 3/3,
unit 219 / 83 231, integration `concert Open*,concert recording*` 8/172, add_test=12,
check_ui_ascii.py --i18n OK (на d390741: unit 219 / 83 191, concert Open* 2/46); ревьюер:
integration `concert Open*` 4/4 (76 assertions). Ранее P3-3/P3-4 UI: unit 216 / 82 768, targeted
integration 28/28 (1053), 8 новых ключей EN/RU, 6 удалено. P3 база 4bc00dc: Release 12/12
331.69 s + ASan 12/12 380.10 s, unit 214 / 82 434, targeted integration 88/88 (3724). Доставлено:
P0, P0.5, P1, FX-фикс (0d6f930 / 833cf2f), P3 полностью (P3-1, P3-2, P3-3 mix.json + copy/paste/
apply/To track, P3-4 pure + бейджи/предупреждения/restored), concert-prep (Open FR-CAP-28, фейдеры
0.1 дБ FR-MX-9, моно-VU FR-MET-1). CI — НЕ гейт (не переоткрывать; run 50450653832 на момент
записи queued; P0.5/P1 completed/cancelled).

**УСТАНОВЛЕНО (devops, 2026-12-19):** P3 (76cbf02) + concert-prep (4f71621), docs-состояние
be80300 — сборка Release `scripts/local-macos-build.sh --jobs 4` (configure 9 s, build 241 s,
ccache 411/784 = 52.42 %), `--version` `raw-radio-studio 0.1.3 (JUCE 9.0.3, Tracktion Engine
3.5.0)`, Info.plist 0.1.3. dmg `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — 14 921 825 B,
mtime 2026-12-19 14:14:51 MSK, sha256 `da877660a0e0d42f71184b6856a5e160d5c88b2c0462c118abd4e1a7aa3e7220`
(`hdiutil verify` VALID, make-dmg exit 0). Бинарь `/Applications/raw-radio-studio.app/Contents/
MacOS/raw-radio-studio` — 32 201 984 B, sha256 `1538df7d525bd26e2eab4cfbe564fe7724aecb4f1ea1d1bc0e1420eed4759e91`,
`--version` 0.1.3 (exit 0), quarantine снят, **GUI не запускался** — **installed — awaiting owner
acceptance** (владелец ещё не принимал). Rollback: `$TMPDIR/raw-radio-studio-rollback/
Applications-raw-radio-studio.app.20261219T111459Z/raw-radio-studio.app` — прежняя установленная
сборка, фактический бинарь sha256 `6d22210f7d25a79517e17b240391deb29383dfd9ada3ef849b6cc8ebb053cef1`
(0.1.3; **расхождение** с ранее задокументированной `9ba8bdde…` — зафиксировать фактом, причина не
разбиралась); 9 старых бэкапов + app-installed-bd916697 не тронуты. Спека — 1.18.0 (FR-CAP-28/
FR-MX-9/FR-MET-1 — delivered 4f71621; FR-MM-17/D34 — backlog P5; P3-3/P3-4 UI — delivered
76cbf02; UX_FX_WINDOW §8 синхронизирован с кодом). Открытые follow-up'ы — отдельной строкой:
concert-prep (EPIC9_GAPS §5.4w / HANDOFF §7.14: Enter/Esc в TextEditor, ранний транспортный Record
до ready, makeup без wheel, concertTakeStartedMs/concertLimitMinutes nit, destructor flush
InputsTracksPanel nit) и P3-3/P3-4 UI (M-A пустая цепь-очистка — Major и др., §5.4v / §7.13).

После приёмки владельцем: P2 автоматизация → P4 R6/A-B/VST-набор → P5 backlog: стерео-спред/
ширина (Haas/doubler/widener) универсально для любого источника (трек/шина/мастер, mono-safe) +
внешние и свои плагины (решение владельца 2026-12-19; свои — отдельный плагин-проект, не
бандлится; NG9 уточнён; ADR 0006 planned) → P0.5b → пакет R → агент.

Концерт-итог: релиз откопирован владельцем и УДАЛЁН из ~/concerts/concert-2026-12-12/studio/Renders/
(2026-12-19; ~65.5 GiB freed, 164 GiB free); оставлено studio/ 215M (notes 38 маркеров, session —
объединённый Edit, 30 сцен v3 exact merged Doob+ВОЛЕРУМ/BLOOD, NB sends disabled, --verify ok;
session sha 4773caac..., notes 82246dc4...), audiofiles 19G, record/journal/report; reclaim
prealloc-хвоста проверен — хвоста нет (mix-work/reclaim/REPORT.md); ~/concerts/_acceptance
почищен до 80K. КОНЦЕРТ НЕ ТРОГАТЬ (ни studio/, ни audiofiles/, ни record.json) без явной
просьбы владельца.

Прочитай сначала: docs/HANDOFF_NEXT_SESSION.md (этот файл), docs/HANDOFF_MIX_MASTERING.md §1,
§6.6, §7.7-§7.13, §11; docs/PLAN_STUDIO_LEVEL.md §4 (P3 статус и остаток), §4.5 (concert-prep),
§5.5 (P5), §3 (P2), §5 (P4), §1.5 (P0.5b); docs/EPIC9_GAPS.md §5.4s-§5.4w и §5.5-§5.7;
docs/STUDIO_SPEC.md (1.18.0) §3.9-3.13, §12; docs/DEVELOPMENT.md §1; docs/MANUAL_TEST_C4.md;
docs/USAGE_RU.md §10/§12/§17; docs/UX_FX_WINDOW.md §8.

Первая команда: приёмка владельцем установленной сборки (P3 76cbf02 + concert-prep 4f71621;
dmg sha256 da877660..., бинарь 1538df7d..., installed — awaiting owner acceptance, GUI не
запускался) по MANUAL_TEST_CONCERT_PREP.md, MANUAL_TEST_C4.md (§3a), MANUAL_TEST_P1.md /
MANUAL_TEST_C3.md, MANUAL_TEST_I18N.md, MANUAL_TEST_FX_WINDOWS.md; владелец ещё не принимал —
не выдавать за принятое. После приёмки — P2 → P4 → P5 → P0.5b → R → агент; открытые follow-up'ы
concert-prep (§5.4w / §7.14) и P3-3/P3-4 UI (§5.4v / §7.13) — отдельной строкой; зафиксировать
расхождение rollback-бинаря (`6d22210f…` vs задокументированная `9ba8bdde…`).

Процесс и гейты: П0/P0.5/P1/P3 — прецедент: план → реализация профильными агентами → ревью
code-reviewer отдельным агентом (approve обязателен) → гейт 2 на Linux-105 (Release + ASan
ctest 12/12, команды в HANDOFF §8) → локальный смоук `scripts/local-macos-build.sh --test` →
мерж с DCO (`git commit -s`) → docs-обновление (EPIC9_GAPS, HANDOFF, PLAN_STUDIO, USAGE,
MANUAL_TEST, README, STUDIO_SPEC при необходимости) → отчёт владельцу с sha/файлами/гейтами.
CI опционален (не гейт; один workflow_dispatch на кандидата — рекомендация, красный не блок;
не переоткрывать вопрос CI). Числа в доках — только из прогонов/файлов, с пометками
[прогон]/[отчёт]/[файл]/[gh]; секреты/токены/пути с логинами в доки не вставлять. Не пушить и не
ставить теги без явной команды. Не разрушать данные пользователя (концерт, бэкапы).
```
