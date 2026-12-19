# HANDOFF — новая сессия оркестратора (2026-12-19)

Компактный снимок состояния проекта `raw-radio-studio` для новой сессии оркестратора. Полный
оперативный снимок — [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) (§1, §6.6, §7.7–§7.12,
§11); статусы пакетов — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) (`§5.4q`–`§5.4u`); план — 
[`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md) (§1, §1.5, §2, §4, §3, §5); канон требований —
[`STUDIO_SPEC.md`](STUDIO_SPEC.md) (1.18.0).

## 1. Где мы сейчас

| Что | Значение |
|---|---|
| Ветка / HEAD | **`main` HEAD `76cbf02`** — `merge: P3 remainder — FX copy/paste settings and chains, apply to group/regions, scene badges and warnings` (`--no-ff --signoff`; ветка `feat/p3-3-p3-4-ui`: `14d4f7c` + `0f4b37d`, смержена); + docs-коммит (локальный, не запушен) |
| Гейт 2 | **P3-3/P3-4 UI (`0f4b37d`, merge `76cbf02`):** Release **12/12** (`334.23 s`) + ASan **12/12** (`384.92 s`) на 105; ранее на `14d4f7c` — Release 12/12 (`331.46 s`) + ASan 12/12 (`380.09 s`); P3 база (`4bc00dc`) — Release 12/12 (`331.69 s`) + ASan 12/12 (`380.10 s`) |
| Локальные числа P3-3/P3-4 UI | автор: fast-set **3/3**, unit **216 / 82 768**, targeted integration **28/28 (1053)** на Mac, `check_ui_ascii.py src --i18n` OK, `add_test`=12 (+4 integration, 3 обновлены); ревьюер: unit **216 / 82 768**, **8 новых ключей EN/RU**, **6 удалено** |
| CI (необязателен) | **не гейт**, не переоткрывать (`DEVELOPMENT.md` §1, owner decision 2026-12-15). Run P3 **`50450653832`** — на момент записи `queued` (ubuntu in_progress, macOS/asan queued), проверить позже; P0.5/P1 — `completed/cancelled` (ubuntu+asan success, macOS/publish cancelled — не блок); FX-фикс `50373614280` — перепроверить; P0 `50287023067` — перепроверить |
| Гейт 2 / тесты P3 (база) | Release **12/12** (`331.69 s`) + ASan **12/12** (`380.10 s`) на 105; локально fast-set 3/3, unit **214 / 82 434**, targeted integration **88/88 (3724)**, `add_test`=12, `check_ui_ascii.py src --i18n` OK |
| Ревью P3 (база) | 1-й раунд `changes requested` (B1 bus-listen New/Open, B2 autosave, M1 send undo/drag, M2 `loadMixFile` UAF, M3 lazy loudness meter, миноры) → фикс `edfc364` → **`approve with comments`** (follow-ups — §7.12) |
| Ревью P3-остатка | **дельта `approve with comments` на `0f4b37d`** (`14d4f7c` + фикс `0f4b37d`; 1-й раунд `changes requested` — B1 wrong-scope Clip/Master paste, M1–M8); **смержен `76cbf02` — delivered**; открытые follow-up'ы (M-A пустая цепь-очистка — Major и др.) — `EPIC9_GAPS.md` §5.4v, `HANDOFF_MIX_MASTERING.md` §7.13; `docs/UX_FX_WINDOW.md` §8 синхронизирован |
| В работе / следующий пакет | **concert-prep** (**приоритет**, planned / в работе): **Open** (FR-CAP-28) + фейдеры 0.1 дБ (FR-MX-9) + моно-VU (дефект FR-MET-1) — ветка от `main` `76cbf02`, `cpp-audio-dev`, чек-лист `MANUAL_TEST_CONCERT_PREP.md`; дедлайн — новый концерт **2026-12-19 вечером**; затем P3 dmg/install (после devops) |
| Установленная сборка | **P1 + FX-фикс (`833cf2f`)** — `installed — awaiting owner acceptance`: dmg 14 798 160 B, mtime 2026-12-18 22:43:37, sha256 `901656e7…`, бинарь `9ba8bdde…`; rollback `Applications-raw-radio-studio.app.20261218T194343Z/` (P1, `991fd7f3…`). **P3 dmg/установка — после devops** (не выполнялись; вписать в `HANDOFF_MIX_MASTERING.md` §1 фактические цифры) |
| Спека | `STUDIO_SPEC.md` **1.18.0** (planned additions: FR-CAP-28, FR-MX-9, FR-MET-1 дефект, FR-MM-17, D34, уточнения NG9/FR-MM-2/FR-MM-15; P3-3/P3-4 UI — **delivered** merge `76cbf02`, гейт 2 на `0f4b37d` 12/12; ранее 1.17.0 — delivery note P3 база) |
| Старые откатные сборки | `$TMPDIR/raw-radio-studio-rollback/`: `…20261218T194343Z/` (P1), `…20261218T182325Z/` (P0.5), `…20261218T141128Z/` (P0), `…20261218T113710Z/` (C3), `…20261216T164449Z/` (C2), `…20261216T122905Z/` (C1), `…20261216T080322Z/`, `app-installed-bd916697/` |

## 2. Что доставлено

| Пакет | Коммиты / merge | Суть | Чек-лист / статус |
|---|---|---|---|
| **P0** | `ce31589`, `2827807`, merge `c877ab9` | FX fit-or-hide, drag/resize FX+Markup, persist `ui.scenesFollowRegions` + restore | `MANUAL_TEST_FX_WINDOWS.md`, `EPIC9_GAPS.md` §5.4q |
| **P0.5** | `9a3dea4`, `5716431`, merge `c8c35b7` | локализация UI EN/RU: `TextKey`/713 ключей, `UiTranslationsRu.cpp`, `ui.language`, Settings → Язык + prompt | `MANUAL_TEST_I18N.md`, §5.4r; ошибки `src/studio` — EN до **P0.5b** |
| **P1** | `864029c`…`24e326e`, merge `e12d9f2` | MixRecipe v3 (`clipEdits`, `enabled`, `pluginsExact`), точные структурные сцены (`persist=false` без записи, rollback), bypass per-plugin + monitoring, multi-clip remap, `WavExport` temp+rename, `--verify` multi-clip/return-aware (`relativeSources` INFO), `PluginSettingsTransfer.h` + `setMixScenes`/`apply*ToScenes`/`apply*ToTrack` | `MANUAL_TEST_P1.md`, §5.4s; миноры §7.10 |
| **FX-фикс** | `0d6f930`, merge `833cf2f` | слайдеры built-in сразу показывают живые значения (`currentValue`), ключ `paramID`/`name`, poll 5 Гц, без ложных save/undo | §5.4t; миноры §7.11 |
| **P3** | `130fc1c`, `423cf1f`, `0badcc9`, `16525ab`, `793dca8`, `edfc364`, merge `4bc00dc` | P3-1 шины/посылы/return + transient bus-listen; P3-2 мастер-цепь, лимит 16, live LUFS-I/S/TP/LRA + GR (`LoudnessMeterPlugin`), источник `Master` в FX; P3-3 (часть) `mix.json` Save/Load в GUI; P3-4 pure `SceneBadgeModel` + EN/RU-ключи | `MANUAL_TEST_C4.md`, §5.4u; миноры §7.12; **P3 частично** |
| **P3-3/P3-4 UI** | `14d4f7c` + фикс `0f4b37d`, merge **`76cbf02`** (ветка `feat/p3-3-p3-4-ui`) | Copy/Paste settings/chain в FX (2-я строка, зона 124 px, кнопка `To track...` + меню), пикер `TrackPickDialog`/диалог `RegionApplyDialog` (top-level `DialogWindow`), меню региона Apply to same group/selected regions (источник — текущий микс), бейджи сцены через `SceneBadgeModel` (dirty через `hasUnsavedSceneEdits()`), предупреждения apply в статус, restored-бейдж `Marker_ScenesRestoredBadge`; +8 ключей EN/RU, −6 | **delivered** (P3 полностью закрыт; §5.4v); ревью: 1-й раунд `changes requested` (B1, M1–M8) → дельта `approve with comments` на `0f4b37d`; гейт 2 на `0f4b37d`: Release 12/12 `334.23 s` + ASan 12/12 `384.92 s`; локально fast-set 3/3, unit 216 / 82 768, targeted integration 28/28 (1053), `add_test`=12; open follow-up'ы — §7.13 (M-A и др.); UX §8 синхронизирован; приёмка — `MANUAL_TEST_C4.md` §3a; dmg/install — после devops (pending) |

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
- **Новый концерт — 2026-12-19 вечером:** приоритет — кнопка **Open** (пакет **concert-prep**,
  в работе); старый `concert-2026-12-12` не трогать.

## 4. Что осталось (очередь)

1. **concert-prep — приоритет (новый концерт 2026-12-19 вечером; в работе / planned, ветка от `main`
   `76cbf02`, `cpp-audio-dev`, `PLAN_STUDIO_LEVEL.md` §4.5, чек-лист
   `MANUAL_TEST_CONCERT_PREP.md`):**
   - **Open** (FR-CAP-28): кнопка `Open`/`Открыть` в диалоге «Record a concert session» — та же
     подготовка `Session::beginConcertRecording(request)` (каталог/slug, `record.json` v3,
     `audiofiles/`, `journal.jsonl`, `studio/`, треки-каналы), ожидание
     `isConcertRecordingReady()`, **без** `session.record()`; старт — транспортной кнопкой Record;
     статус `Concert session ready: {n} channel(s). Press Record to start.` / RU; ключи
     `Concert_OpenButton`/`Concert_OpenTip`/`Main_ConcertSessionOpened` — проектируемые; отмена/
     закрытие без записи — существующий `finalize()` без кадров → `status: failed`,
     `degradedReason: channel-error` (открытый вопрос к владельцу — не выдумывать новый статус);
   - **фейдеры** (FR-MX-9): колесо/тачпад шаг 0.1 дБ (накопление, один жест = один undo/save),
     drag тоньше + квантование 0.1 дБ — track/master gain, record trim, volume в Inputs/Tracks;
   - **моно-VU** (дефект FR-MET-1): `MixerPanel::drawMeter` рисует 2 колонки для всех стрипов,
     `readStrip` дублирует моно-вход в `peakDb[1]` → моно-вход (`InputLayout::Mono`) и концертные
     моно-каналы — одна колонка на всю ширину; stereo/multi и мастер — две; `CompactMeters` и
     `InputsTracksPanel` уже соответствуют.
2. **P3 dmg/установка — после devops** (pending; установленная сборка пока P1+FX-фикс `833cf2f`;
   вписать фактические dmg/sha/rollback в `HANDOFF_MIX_MASTERING.md` §1 — не выдумывать).
3. **P2 — автоматизация** (`PLAN_STUDIO_LEVEL.md` §3): pan-кривая треков, volume/pan мастера,
   linked-pair одна кривая, `read/touch/latch/write`, write-on-move, GUI-лейн (добавить/сдвинуть
   точку, Bézier, zoom/snap), поля рецепта v3 (согласовать схему при реализации), P2-2 —
   автоматизация параметров плагинов.
4. **P4 — R6/A-B/живые метры + VST-набор** (`PLAN_STUDIO_LEVEL.md` §5): R6 follow-ups (`version`
   в `masterChain`, фоновый замер, A/B, мастер-секция — часть уже в P3), declip/HPF/gate, VST-набор,
   brickwall-лимитер как отдельный пакет/решение.
5. **P5 — backlog (решение владельца 2026-12-19): стерео-спред/ширина (Haas / doubler / widener)
   + внешние/свои плагины** (`PLAN_STUDIO_LEVEL.md` §5.5; FR-MM-17, D34, NG9/FR-MM-2 уточнены,
   FR-MM-15 расширена, ADR 0006 planned): универсально для любого источника — трек/инструмент,
   группа/шина, return, мастер; параметры amount/delay/decay/mono compatibility + моно-проверка;
   пер-секционно — производная от P2-2 автоматизации/редактирования; **внешний** плагин из
   курируемого набора (кандидаты не утверждены без проверки лицензии/arm64/формата/state ≤ 2 MiB/
   моно-совместимости) + **свой** плагин отдельным плагин-проектом (свой репозиторий/лицензия),
   хостится как сторонний, **не бандлится** (NFR-L-5). После основных работ.
6. **P0.5b** — перевод ошибок/сообщений движка `src/studio` (разблокирован после P1-2; в v1 EN).
7. **Пакет R** — recorder prealloc-tail (`PLAN_STUDIO_LEVEL.md` §2a / `EPIC9_GAPS.md` §4.2 п. 20).
8. **Агент** — Ollama/105, tool-calling модель (`MIXING_GUIDE.md` §4; очередь (g) в
   `PLAN_MIX_GUI_AGENT.md` §5b).
9. **Follow-up'ы P3-3/P3-4 UI — отдельной строкой (не блокеры, открыты):** **M-A** пустая
   цепь-очистка (Major), poll по `sceneDirtyProvider`, instrument-фильтр, copy-warnings,
   дубли capture-warnings, тест clipboard-clear, mid-step rollback clip/master, external на
   bus/clip, `hasUnsavedSceneEdits` e2e, дубли settings-core/chain-planner, nit'ы —
   `EPIC9_GAPS.md` §5.4v / `HANDOFF_MIX_MASTERING.md` §7.13; также reorder треков / clip drag
   (вне P3) и follow-up-миноры прошлых ревью: P1 — §7.10; FX-фикс — §7.11; P3 — §7.12;
   P0/P0.5 — §7.8/§7.9; C1–C3 — `EPIC9_GAPS.md` §5.4m–§5.4o.
10. **Приёмка владельцем:** P3 (включая P3-3/P3-4 UI) — `MANUAL_TEST_C4.md` (§3a), P1/FX-фикс —
   `MANUAL_TEST_P1.md` / `MANUAL_TEST_C3.md`, P0.5 — `MANUAL_TEST_I18N.md`, P0 —
   `MANUAL_TEST_FX_WINDOWS.md`; concert-prep — `MANUAL_TEST_CONCERT_PREP.md` после реализации.

## 5. Где лежат доки, артефакты и бэкапы

- **Доки:** `docs/HANDOFF_MIX_MASTERING.md` (оперативный снимок + §11 стартовый промпт),
  `docs/EPIC9_GAPS.md` (статусы §5.4q–§5.4w + задачи R5/R6), `docs/PLAN_STUDIO_LEVEL.md` (план
  P0/P0.5/P1/P3/P2/P4/P5 + concert-prep §4.5), `docs/PLAN_MIX_GUI_AGENT.md` (§5a/§5b очередь),
  `docs/STUDIO_SPEC.md` (1.18.0), `docs/USAGE_RU.md`/`USAGE.md` (§10/§12/§13/§17),
  `docs/UX_FX_WINDOW.md` (§8 синхронизирован с кодом `0f4b37d`), `docs/MIXING_GUIDE.md` §11.1 (и §6.1 — стерео-ширина,
  planned), чек-листы `MANUAL_TEST_{C1_C2,C3,C4,FX_WINDOWS,I18N,P1,CONCERT_PREP}.md`,
  `docs/README.md`, этот файл.
- **Артефакт:** установлен P1+FX-фикс (`901656e7…`/`9ba8bdde…`); P1+FX-fix dmg в `dist/`; P0.5/P0/C3
  dmg — история в `HANDOFF` §1; **P3 — после devops**.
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

Состояние на 2026-12-19 (вечер): main HEAD 76cbf02 — merge P3 remainder (FX copy/paste settings
and chains, apply to group/regions, scene badges and warnings; ветка feat/p3-3-p3-4-ui = 14d4f7c
+ фикс 0f4b37d, ревью changes requested (B1/M1–M8) → дельта approve with comments на 0f4b37d,
гейт 2 на 0f4b37d Release 12/12 334.23 s + ASan 12/12 384.92 s) + docs-коммит (локальный, не
запушен). P3 ПОЛНОСТЬЮ ЗАКРЫТ (base 4bc00dc + 76cbf02). Локально P3-3/P3-4 UI: автор fast-set
3/3, unit 216 / 82 768, targeted integration 28/28 (1053) на Mac, add_test=12,
check_ui_ascii.py --i18n OK (+4 integration, 3 обновлены); ревьюер: unit 216/82 768, 8 новых
ключей EN/RU, 6 удалено. Ранее P3 база 4bc00dc: Release 12/12 (331.69 s) + ASan 12/12
(380.10 s), unit 214 / 82 434, targeted integration 88/88 (3724). Доставлено: P0, P0.5, P1,
FX-фикс (0d6f930 / 833cf2f), P3 полностью (P3-1, P3-2, P3-3 mix.json + copy/paste/apply/To track,
P3-4 pure + бейджи/предупреждения/restored). CI — НЕ гейт (не переоткрывать; run 50450653832 на
момент записи queued; P0.5/P1 completed/cancelled). Установленная сборка — P1+FX-fix (833cf2f,
dmg sha 901656e7..., binary 9ba8bdde..., awaiting owner acceptance); P3 dmg/install — после
devops (pending). Спека — 1.18.0 (planned additions: FR-CAP-28, FR-MX-9, FR-MET-1 дефект,
FR-MM-17, D34; P3-3/P3-4 UI — delivered 76cbf02; UX_FX_WINDOW §8 синхронизирован с кодом).
Открытые follow-up'ы P3-3/P3-4 UI: M-A пустая цепь-очистка (Major) и др. — EPIC9_GAPS §5.4v /
HANDOFF_MIX_MASTERING §7.13.

Следующий приоритет (2026-12-19 вечером — новый концерт): пакет concert-prep (Open FR-CAP-28 +
фейдеры 0.1 дБ FR-MX-9 + моно-VU дефект FR-MET-1) — planned / в работе, ветка от main 76cbf02,
cpp-audio-dev, чек-лист MANUAL_TEST_CONCERT_PREP.md. Затем: P3 dmg/install (после devops) →
P2 автоматизация → P4 R6/A-B/VST-набор → P5 backlog: стерео-спред/ширина (Haas/doubler/widener)
универсально для любого источника (трек/шина/мастер, mono-safe) + внешние и свои плагины
(решение владельца 2026-12-19; свои — отдельный плагин-проект, не бандлится; NG9 уточнён;
ADR 0006 planned) → P0.5b → пакет R → агент.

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

Первая команда: начать concert-prep (Open + фейдеры 0.1 дБ + моно-VU) веткой от main 76cbf02
(cpp-audio-dev; чек-лист MANUAL_TEST_CONCERT_PREP.md), дедлайн — концерт 2026-12-19 вечером;
открытые follow-up'ы P3-3/P3-4 UI (M-A пустая цепь-очистка — Major и список) —
EPIC9_GAPS §5.4v / HANDOFF §7.13 — отдельной строкой после приоритетов; P3 dmg/install —
после devops (pending). План: cpp-audio-dev, designer (Open-диалог/клавиатура —
при необходимости), docs-writer (EPIC9_GAPS §5.4v/§5.4w, HANDOFF, PLAN_STUDIO, USAGE*,
STUDIO_SPEC delivery note, MANUAL_TEST_CONCERT_PREP), code-reviewer отдельным агентом, гейт 2
Release+ASan 12/12 на 105, локальный fast-set + целевые интеграционные тесты,
check_ui_ascii.py --i18n; мерж DCO (-s) и запись статуса в EPIC9_GAPS/HANDOFF/PLAN_STUDIO/
USAGE/README.

После concert-prep: P2 (автоматизация: pan/master/linked-pair, read/touch/latch/write,
write-on-move, lane UI, поля рецепта v3) → P4 (R6 follow-ups/A-B/VST-набор, brickwall-лимитер
отдельным решением) → P5 (стерео-спред/ширина + внешние/свои плагины, backlog) → P0.5b (перевод
ошибок src/studio, разблокирован после P1-2); плюс follow-up'ы P0/P0.5/P1/FX-фикс/P3
(HANDOFF §7.8-§7.13), C1-C3 (EPIC9 §5.4m-§5.4o), пакет R (recorder prealloc-tail) и агент
(MIXING_GUIDE §4, PLAN_MIX_GUI_AGENT §5b (g)). Приёмка владельцем — по MANUAL_TEST_C4.md (P3, §3a — P3-3/P3-4 UI),
MANUAL_TEST_P1.md/C3 (P1/FX), MANUAL_TEST_I18N.md (P0.5), MANUAL_TEST_FX_WINDOWS.md (P0),
MANUAL_TEST_CONCERT_PREP.md (concert-prep); P3 dmg/build/install — поручить devops и записать
фактические цифры в HANDOFF §1 (не выдумывать).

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
