# HANDOFF — новая сессия оркестратора (2026-12-19)

Компактный снимок состояния проекта `raw-radio-studio` для новой сессии оркестратора. Полный
оперативный снимок — [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) (§1, §6.6, §7.7–§7.12,
§11); статусы пакетов — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) (`§5.4q`–`§5.4u`); план — 
[`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md) (§1, §1.5, §2, §4, §3, §5); канон требований —
[`STUDIO_SPEC.md`](STUDIO_SPEC.md) (1.17.0).

## 1. Где мы сейчас

| Что | Значение |
|---|---|
| Ветка / HEAD | `main` **`4bc00dc`** — merge P3 (`feat/p3-ui-mixer-master`: `130fc1c`, `423cf1f`, `0badcc9`, `16525ab`, `793dca8`, `edfc364`); docs-HEAD — коммит этого docs-пакета (P3), **локальный, не запушен** |
| CI (необязателен) | **не гейт**, не переоткрывать (`DEVELOPMENT.md` §1, owner decision 2026-12-15). Run P3 **`50450653832`** — на момент записи `queued` (ubuntu in_progress, macOS/asan queued), проверить позже; P0.5/P1 — `completed/cancelled` (ubuntu+asan success, macOS/publish cancelled — не блок); FX-фикс `50373614280` — перепроверить; P0 `50287023067` — перепроверить |
| Гейт 2 / тесты P3 | Release **12/12** (`331.69 s`) + ASan **12/12** (`380.10 s`) на 105; локально fast-set 3/3, unit **214 / 82 434**, targeted integration **88/88 (3724)**, `add_test`=12, `check_ui_ascii.py src --i18n` OK |
| Ревью P3 | 1-й раунд `changes requested` (B1 bus-listen New/Open, B2 autosave, M1 send undo/drag, M2 `loadMixFile` UAF, M3 lazy loudness meter, миноры) → фикс `edfc364` → **`approve with comments`** (follow-ups — §7.12) |
| Установленная сборка | **P1 + FX-фикс (`833cf2f`)** — `installed — awaiting owner acceptance`: dmg 14 798 160 B, mtime 2026-12-18 22:43:37, sha256 `901656e7…`, бинарь `9ba8bdde…`; rollback `Applications-raw-radio-studio.app.20261218T194343Z/` (P1, `991fd7f3…`). **P3 dmg/установка — после devops** (не выполнялись; вписать в `HANDOFF_MIX_MASTERING.md` §1 фактические цифры) |
| Спека | `STUDIO_SPEC.md` **1.17.0** (delivery note P3, без новых FR-ID) |
| Старые откатные сборки | `$TMPDIR/raw-radio-studio-rollback/`: `…20261218T194343Z/` (P1), `…20261218T182325Z/` (P0.5), `…20261218T141128Z/` (P0), `…20261218T113710Z/` (C3), `…20261216T164449Z/` (C2), `…20261216T122905Z/` (C1), `…20261216T080322Z/`, `app-installed-bd916697/` |

## 2. Что доставлено

| Пакет | Коммиты / merge | Суть | Чек-лист / статус |
|---|---|---|---|
| **P0** | `ce31589`, `2827807`, merge `c877ab9` | FX fit-or-hide, drag/resize FX+Markup, persist `ui.scenesFollowRegions` + restore | `MANUAL_TEST_FX_WINDOWS.md`, `EPIC9_GAPS.md` §5.4q |
| **P0.5** | `9a3dea4`, `5716431`, merge `c8c35b7` | локализация UI EN/RU: `TextKey`/713 ключей, `UiTranslationsRu.cpp`, `ui.language`, Settings → Язык + prompt | `MANUAL_TEST_I18N.md`, §5.4r; ошибки `src/studio` — EN до **P0.5b** |
| **P1** | `864029c`…`24e326e`, merge `e12d9f2` | MixRecipe v3 (`clipEdits`, `enabled`, `pluginsExact`), точные структурные сцены (`persist=false` без записи, rollback), bypass per-plugin + monitoring, multi-clip remap, `WavExport` temp+rename, `--verify` multi-clip/return-aware (`relativeSources` INFO), `PluginSettingsTransfer.h` + `setMixScenes`/`apply*ToScenes`/`apply*ToTrack` | `MANUAL_TEST_P1.md`, §5.4s; миноры §7.10 |
| **FX-фикс** | `0d6f930`, merge `833cf2f` | слайдеры built-in сразу показывают живые значения (`currentValue`), ключ `paramID`/`name`, poll 5 Гц, без ложных save/undo | §5.4t; миноры §7.11 |
| **P3** | `130fc1c`, `423cf1f`, `0badcc9`, `16525ab`, `793dca8`, `edfc364`, merge `4bc00dc` | P3-1 шины/посылы/return + transient bus-listen; P3-2 мастер-цепь, лимит 16, live LUFS-I/S/TP/LRA + GR (`LoudnessMeterPlugin`), источник `Master` в FX; P3-3 (часть) `mix.json` Save/Load в GUI; P3-4 pure `SceneBadgeModel` + EN/RU-ключи | `MANUAL_TEST_C4.md`, §5.4u; миноры §7.12; **P3 частично** |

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

## 4. Что осталось (очередь)

1. **P3 остаток** (первый приоритет):
   - **P3-3 UI:** `Copy settings` / `Paste settings` / `Copy chain` / `Paste chain` в FX-окне
     (ключи `Fx_CopySettings`/`Fx_PasteSettings`/`Fx_CopyChain`/`Fx_PasteChain` и статусы уже в
     каталоге); меню региона `Apply plugin settings to same group…` / `Apply chain to selected
     regions…` (диалог с чекбоксами регионов, отчёт `skipped`/`incompatible`, одна undo);
     кросс-трек live-paste (`Fx_PasteToTrack`/`Fx_PasteChainToTrack`, `apply*ToTrack`);
   - **P3-4 UI:** отрисовка бейджей сцены в цепи FX (`SceneBadgeModel`: `this scene` / `other
     scene` / `missing in scene`, ключи `Fx_SceneBadge*`) и вывод apply-предупреждений
     (capacity skip, missing clip/plugin) в статус; индикатор восстановленного режима;
   - reorder треков / clip drag; хвосты docs по UX/SPEC при необходимости;
   - **follow-up-миноры:** P1 — `HANDOFF` §7.10; FX-фикс — §7.11; P3 — §7.12; P0/P0.5 — §7.8/§7.9;
     C1–C3 — `EPIC9_GAPS.md` §5.4m–§5.4o.
2. **P2 — автоматизация** (`PLAN_STUDIO_LEVEL.md` §3): pan-кривая треков, volume/pan мастера,
   linked-pair одна кривая, `read/touch/latch/write`, write-on-move, GUI-лейн (добавить/сдвинуть
   точку, Bézier, zoom/snap), поля рецепта v3 (согласовать схему при реализации), P2-2 —
   автоматизация параметров плагинов.
3. **P4 — R6/A-B/живые метры + VST-набор** (`PLAN_STUDIO_LEVEL.md` §5): R6 follow-ups (`version`
   в `masterChain`, фоновый замер, A/B, мастер-секция — часть уже в P3), declip/HPF/gate, VST-набор,
   brickwall-лимитер как отдельный пакет/решение.
4. **P0.5b** — перевод ошибок/сообщений движка `src/studio` (разблокирован после P1-2; в v1 EN).
5. **Пакет R** — recorder prealloc-tail (`PLAN_STUDIO_LEVEL.md` §2a / `EPIC9_GAPS.md` §4.2 п. 20).
6. **Агент** — Ollama/105, tool-calling модель (`MIXING_GUIDE.md` §4; очередь (g) в
   `PLAN_MIX_GUI_AGENT.md` §5b).
7. **Приёмка владельцем:** P3 по `MANUAL_TEST_C4.md`, P1/FX-фикс — `MANUAL_TEST_P1.md` /
   `MANUAL_TEST_C3.md`, P0.5 — `MANUAL_TEST_I18N.md`, P0 — `MANUAL_TEST_FX_WINDOWS.md`.
8. **P3 dmg/установка — после devops** (вписать в `HANDOFF_MIX_MASTERING.md` §1).

## 5. Где лежат доки, артефакты и бэкапы

- **Доки:** `docs/HANDOFF_MIX_MASTERING.md` (оперативный снимок + §11 стартовый промпт),
  `docs/EPIC9_GAPS.md` (статусы §5.4q–§5.4u + задачи R5/R6), `docs/PLAN_STUDIO_LEVEL.md` (план
  P0/P0.5/P1/P3/P2/P4), `docs/PLAN_MIX_GUI_AGENT.md` (§5a/§5b очередь), `docs/STUDIO_SPEC.md`
  (1.17.0), `docs/USAGE_RU.md`/`USAGE.md` (§17 P3), `docs/UX_FX_WINDOW.md`,
  `docs/MIXING_GUIDE.md` §11.1, чек-листы `MANUAL_TEST_{C1_C2,C3,C4,FX_WINDOWS,I18N,P1}.md`,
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

Состояние на 2026-12-19: main HEAD 4bc00dc (merge P3 — шины/посылы/return, мастер-секция +
live LUFS/TP, mix.json GUI, pure scene badges). Доставлено: P0, P0.5, P1, FX-фикс (0d6f930 /
833cf2f), P3 частично (P3-1, P3-2, P3-3 mix.json Save/Load, P3-4 pure SceneBadgeModel + EN/RU
ключи). Ревью P3 — approve with comments на edfc364; гейт 2 Release 12/12 (331.69 s) + ASan 12/12
(380.10 s); локально unit 214 / 82 434, targeted integration 88/88 (3724), add_test=12,
check_ui_ascii.py --i18n OK. CI — НЕ гейт (не переоткрывать; run 50450653832 на момент записи
queued; P0.5/P1 completed/cancelled). Установленная сборка — P1+FX-fix (833cf2f, dmg sha
901656e7..., binary 9ba8bdde..., awaiting owner acceptance); P3 dmg/install — после devops.

Концерт-итог: релиз откопирован владельцем и УДАЛЁН из ~/concerts/concert-2026-12-12/studio/Renders/
(2026-12-19; ~65.5 GiB freed, 164 GiB free); оставлено studio/ 215M (notes 38 маркеров, session —
объединённый Edit, 30 сцен v3 exact merged Doob+ВОЛЕРУМ/BLOOD, NB sends disabled, --verify ok;
session sha 4773caac..., notes 82246dc4...), audiofiles 19G, record/journal/report; reclaim
prealloc-хвоста проверен — хвоста нет (mix-work/reclaim/REPORT.md); ~/concerts/_acceptance
почищен до 80K. КОНЦЕРТ НЕ ТРОГАТЬ (ни studio/, ни audiofiles/, ни record.json) без явной
просьбы владельца.

Прочитай сначала: docs/HANDOFF_NEXT_SESSION.md (этот файл), docs/HANDOFF_MIX_MASTERING.md §1,
§6.6, §7.7-§7.12, §11; docs/PLAN_STUDIO_LEVEL.md §4 (P3 статус и остаток), §3 (P2), §5 (P4),
§1.5 (P0.5b); docs/EPIC9_GAPS.md §5.4s-§5.4u и §5.5-§5.7; docs/STUDIO_SPEC.md (1.17.0) §3.9-3.13,
§12; docs/DEVELOPMENT.md §1; docs/MANUAL_TEST_C4.md; docs/USAGE_RU.md §17; docs/UX_FX_WINDOW.md.

Первая команда: продолжить остаток P3 — P3-3 UI (Copy/Paste settings/chain в FX-окне, меню
Apply plugin settings to same group / Apply chain to selected regions с диалогом/отчётом/одной
undo, кросс-трек live-paste) и P3-4 UI (отрисовка бейджей сцены в цепи FX по SceneBadgeModel,
предупреждения apply в статус). Начни с новой ветки от main (git checkout -b feat/p3-3-p3-4-ui)
либо продолжения feat/p3-ui-mixer-master — только если ветка чистая; план: cpp-audio-dev (Session/
wiring), designer (UI), docs-writer (docs/USAGE/UX/SPEC/MANUAL_TEST_C4/EPIC9 §5.4v), ревью
code-reviewer отдельным агентом, гейт 2 Release+ASan 12/12 на 105, локальный fast-set + целевые
интеграционные тесты, check_ui_ascii.py --i18n; мерж DCO (-s) и запись статуса в EPIC9_GAPS/
HANDOFF/PLAN_STUDIO/USAGE/README. Ключи EN/RU (Fx_CopySettings/PasteSettings/CopyChain/PasteChain,
Marker_Apply*, Fx_SceneBadge*, Fx_Paste*ToTrack) и Session API P1-5 уже есть — не дублировать.

После остатка P3: P2 (автоматизация: pan/master/linked-pair, read/touch/latch/write,
write-on-move, lane UI, поля рецепта v3) → P4 (R6 follow-ups/A-B/VST-набор, brickwall-лимитер
отдельным решением) → P0.5b (перевод ошибок src/studio, разблокирован после P1-2); плюс
follow-up'ы P0/P0.5/P1/FX-фикс/P3 (HANDOFF §7.8-§7.12), C1-C3 (EPIC9 §5.4m-§5.4o), пакет R
(recorder prealloc-tail) и агент (MIXING_GUIDE §4, PLAN_MIX_GUI_AGENT §5b (g)). Приёмка
владельцем — по MANUAL_TEST_C4.md (P3), MANUAL_TEST_P1.md/C3 (P1/FX), MANUAL_TEST_I18N.md (P0.5),
MANUAL_TEST_FX_WINDOWS.md (P0); P3 dmg/build/install — поручить devops и записать фактические
цифры в HANDOFF §1 (не выдумывать).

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
