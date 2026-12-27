# План: расширение студии до студийного уровня (P0, P0.5, P1–P5, включая новые требования владельца)

> **Статус (2026-12-27, обновлено):** **P2-1d lane UX fix + linked-pair fader/pan/wheel trim
> (FR-MX-4 partial) — delivered (merge `8b836d4`)** (ветка `fix/automation-lane-ux` от `main`
> `bf29413`: `53f274e` + `0dce37b` + `44ef266`; 10 файлов, +1480/−165; ревью раунд 1
> `changes requested` → дельта `approve`; ASan на `44ef266`: `ctest` 12/12 `612.06 s`, unit
> 318 / 278 962, `automation:*` 44/44 (2423)); §3; установленная 0.1.5 фикса не содержит —
> нужна сборка **0.1.6** + переустановка; `STUDIO_SPEC.md` **1.45.0**; §7.45.
> **Ранее (2026-12-25):** **Epic 8 фаза 5c (punch-in/out) — delivered in code**
> (merge **`e7781fd`**: `feat/e8-5c-punch` от `main` `415d04f`: `b02a3f0` + `9cf3210` +
> `6a4c58e` + `cf3b768` + `6b0f693`, 10 файлов, +4401/−17; новый `src/studio/PunchPlan.h`;
> ревью 1-й раунд `changes requested` → `cf3b768` → дельта #1 `changes requested` → `6b0f693`
> → дельта #2 `approve` (N1–N6 follow-up'ы); ASan на `6b0f693` 12/12 `602.32 s`, unit
> **316 / 278 897**, integration **481**, targeted 51/51; **фаза 5 (5a/5b/5c) — code
> complete**); **loop-record отложен (decision A)**, остаток — **5d** (manual `[5]` /
> финальная приёмка / опц. финальный dmg), ручная приёмка `MANUAL_TEST_EPIC8.md` `[5]` —
> pending; **переустановка обязательна** (установленная сборка не содержит E8-3/E8-4/E8-5 и
> R7); `STUDIO_SPEC.md` **1.44.0**; §7. Ранее — **Epic 8 фаза 5b (loop band в ruler +
> record-while-looping guard) — delivered in code** (merge **`cc9cc0c`**: `feat/e8-5b-loop-band`
> от `main` `2ebc069`: `2d86720` + фикс `831676a`, 11 файлов, +2038/−54; новый
> `src/ui/TimelineLoopBand.h`; 6 px band, handles 8×8, `Alt`+drag move, короткий диапазон
> split, `record()` guard при `looping` — `Engine_RecordWhileLooping` EN/RU; ревью 1-й раунд
> `changes requested` → `831676a` → дельта `approve`; ASan на `831676a` 12/12 `553.41 s`,
> unit **310 / 276 895**); **5a дельта-ревью `approve`**; `STUDIO_SPEC.md` **1.43.0** → **1.44.0**; §7.
> Ранее — **Epic 8 фаза 5a (E8-5.1 model + E8-5.0 probe safety) —
> delivered in code** (merge **`116a4dd`**: `feat/e8-5a-loop-core` от `7b58035`: `0bdd55c` +
> фикс `6d69c9c`, 8 файлов, +1825/−8; новый `src/studio/LoopRangeMath.h`; `Session` loop API
> `setLoopRange`/`clearLoopRange`/`getLoopRange`/`hasLoopRange`/`setLoopEnabled`/`isLoopEnabled`,
> guards recording/pass/concert/A-B, open reset `looping`/`recordingPunchInOut`, record-pass
> safety Defects 1/2; дельта-ревью `approve`; ASan на `6d69c9c` 12/12 `557.05 s`; unit
> **307 / 275 906**; `STUDIO_SPEC.md` 1.42.0). **Очередь: Epic 8 фаза 5d**
> (manual `[5]` → финальная приёмка → опц. финальный dmg/переустановка; 5c `e7781fd` —
> delivered in code) → финальная приёмка / опц. dmg
> (`EPIC8_GAPS.md`). Ранее — **Epic 8 фаза 4 (E8-4.1/4.2a/4.2b/4.3) — code complete**
> (merge **`e82514c`**: `feat/e8-4-timeline` от `main` `7cc1c11`: `0c521f6`, 12 файлов,
> +1272/−46; новые `src/ui/TimeGridSnap.h`, `src/ui/TimelineRulerControls.h`; ревью `approve
> with comments`; ASan на `0c521f6` 12/12 `537.07 s` (сборка 1451 s); unit **304 / 273 813**
> (105; Mac 273 800); `STUDIO_SPEC.md` **1.41.0**; ручная приёмка `MANUAL_TEST_EPIC8.md` `[4]` —
> pending у владельца; §7). **Очередь: Epic 8 фаза 5b → 5c → 5d** (loop-band UI/жесты в ruler
> 6 px band → punch-in/out UI → docs/приёмка/финальный dmg) → финальная приёмка / опц. dmg
> (`EPIC8_GAPS.md`). Ранее — **Epic 8 фаза 3 (E8-3a + E8-3b) — код доставлен** (merge
> **`678374a`**: `feat/e8-3a-runtime-diagnostics` от `e319528`: `ab6ed79` + фикс `05aaa7b`, 11
> файлов, +1463/−8, новый `src/ui/RuntimeDiagnostics.h`; merge **`6a80bec`**:
> `feat/e8-3b-input-meters` от `678374a`: `9949f5e`, 4 файла, +648/−51, новый
> `src/ui/InputMeterPairs.h`; ревью 3a `changes requested` → `approve with comments`, 3b
> `approve with comments`; ASan на `05aaa7b` 12/12 `538.47 s` (сборка 1477 s), на `9949f5e`
> 12/12 `533.89 s` (сборка 1473 s); unit 296 / 273 162; `STUDIO_SPEC.md` **1.40.0**; ручная
> приёмка `MANUAL_TEST_EPIC8.md` `[3]` — pending у владельца; §7). Ранее — **R7 mentor v1 (out-of-app) — доставлено merge `338ca03`**
> (`feat/r7-mentor` от `main` `2a525b6`: `5d190fd` + фикс `130db15`; `context.json` export +
> `mentor/opencode/` skill/agent + verifier/5 acceptance; `STUDIO_SPEC.md` **1.39.0**; ручной
> прогон acceptance с реальной моделью — pending, `MANUAL_TEST_AGENT.md`; §5.7); **in-app Assistant —
> отдельным решением владельца (правка NG12)**. Ранее — **P0.5b (1/2/3) — локализация ошибок/сообщений движка на
> границе UI — доставлено** (merge `bcf2837` / `5c937d1` / `a922bbe`; архитектура (b), 395
> `Engine_*`; `STUDIO_SPEC.md` **1.37.0**; ручная приёмка `MANUAL_TEST_I18N.md` §8 — pending у
> владельца; §1.5b); ранее — **P5-3.1 mono-check measurement доставлено merge `3f0acce`**
> (`STUDIO_SPEC.md` 1.36.0; §5.5); **P5-1/P5-2/P5-3.4/P5-4 pending**.
>
> **Статус плана:** план; **кода/тестов/коммитов нет** — этот документ фиксирует пакеты, порядок,
> API, тесты и критерии приёмки. Требования с новыми ID в `STUDIO_SPEC.md` присвоены этим
> docs-пакетом (1.18.0): **FR-CAP-28** (Open, concert-prep), **FR-MX-9** (фейдеры 0.1 дБ,
> concert-prep), **FR-MM-17** (стерео-спред/ширина + свои плагины, P5), уточнения NG9/FR-MM-2/
> FR-MM-15 и **D34**; FR-CAP-28 / FR-MX-9 / FR-MET-1 — **delivered** merge `4f71621` (concert-prep);
> FR-MM-17 / D34 — **P5-0 docs доставлено** (ADR 0006 Accepted, `MONO_CHECK.md`, `MANUAL_TEST_P5.md`);
> **P5-3.1 mono-check measurement — доставлено merge `3f0acce`** (`--measure`/`measured`: 3 аддитивных
> поля, движковый 2-канальный метр на свёрнутом моно); **P5-1/P5-2/P5-3.4/P5-4 pending**.
> **Дата:** 2026-12-25 (обновлено: **Epic 8 фаза 5c — delivered in code merge `e7781fd`**
> (`feat/e8-5c-punch` от `main` `415d04f`: `b02a3f0` + `9cf3210` + `6a4c58e` + `cf3b768` +
> `6b0f693`, 10 файлов, +4401/−17; новый `src/studio/PunchPlan.h`; punch-in/out: plan, Session
> API, prep split+mute в одной undo, авто-стоп, отказы concert/legacy; ревью 1-й раунд
> `changes requested` → `cf3b768` → дельта #1 `changes requested` → `6b0f693` → дельта #2
> `approve`; ASan на `6b0f693` 12/12 `602.32 s`, unit 316 / 278 897, integration 481; фаза 5
> code complete; `STUDIO_SPEC.md` **1.44.0**; §7). Ранее: **Epic 8 фаза 5b — delivered in code
> merge `cc9cc0c`** (`feat/e8-5b-loop-band` от `main` `2ebc069`: `2d86720` + фикс `831676a`,
> 11 файлов, +2038/−54; новый `src/ui/TimelineLoopBand.h`; loop band/жесты в ruler +
> record-while-looping guard; ревью 1-й раунд `changes requested` → `831676a` → дельта
> `approve`; ASan на `831676a` 12/12 `553.41 s`, unit 310 / 276 895; `STUDIO_SPEC.md`
> **1.43.0**; §7). Ранее: **Epic 8 фаза 5a —
> delivered in code merge `116a4dd`** (`feat/e8-5a-loop-core` от `7b58035`: `0bdd55c` + фикс
> `6d69c9c`, 8 файлов, +1825/−8; новый `src/studio/LoopRangeMath.h`; `Session` loop API +
> guards + open reset + record-pass safety; дельта-ревью `approve`; ASan на `6d69c9c` 12/12
> `557.05 s`, unit 307 / 275 906; loop-record deferred — decision A; `STUDIO_SPEC.md`
> **1.42.0**; §7). Ранее: **Epic 8 фаза 4
> (E8-4.1/4.2a/4.2b/4.3) — code complete merge `e82514c`** (`feat/e8-4-timeline` от `main`
> `7cc1c11`: `0c521f6`, 12 файлов, +1272/−46; новые `src/ui/TimeGridSnap.h`,
> `src/ui/TimelineRulerControls.h`; ревью `approve with comments`; ASan на `0c521f6` 12/12
> `537.07 s` (сборка 1451 s); unit **304 / 273 813** (105; Mac 273 800); ручная приёмка
> `MANUAL_TEST_EPIC8.md` `[4]` pending; `STUDIO_SPEC.md` **1.41.0**; §7).
> Ранее: **Epic 8 фаза 3 (3a/3b) — код доставлен merge `678374a` /
> `6a80bec`** (`feat/e8-3a-runtime-diagnostics` от `e319528`: `ab6ed79` + фикс `05aaa7b`, 11
> файлов, +1463/−8; `feat/e8-3b-input-meters` от `678374a`: `9949f5e`, 4 файла, +648/−51; ревью
> 3a `changes requested` → `approve with comments`, 3b `approve with comments`; ASan на `05aaa7b`
> 12/12 `538.47 s` (сборка 1477 s), на `9949f5e` 12/12 `533.89 s` (сборка 1473 s); unit 296 /
> 273 162; ручная приёмка `MANUAL_TEST_EPIC8.md` `[3]` pending; `STUDIO_SPEC.md` **1.40.0**; §7).
> Ранее: **R7 mentor v1 (out-of-app) — доставлено merge `338ca03`**
> (`feat/r7-mentor` от `main` `2a525b6`: `5d190fd` + фикс ревью `130db15`; 17 файлов, +3 445/−4;
> ревью `changes requested` → `approve with comments`; ASan-гейт на `130db15` 12/12 `539.44 s`
> (сборка 1 637 s), targeted `mentor context*,concert session:*` 12/12 (310); unit **285 / 272 304**
> (Mac 285 / 272 291), targeted `mentor context*,export CLI*` 4/235, `test_verifier.py` 21 tests OK,
> Mac fast-set 3/3, `--i18n` OK, `add_test=12`; `STUDIO_SPEC.md` **1.39.0**; §5.7); ранее:
> **P0.5b — локализация ошибок движка доставлена merge `bcf2837`/
> `5c937d1`/`a922bbe`** (ветки `feat/p0-5b-engine-i18n`/`-coverage`/`-rest`: `17c2f65` → `bcf2837`;
> `8434a64` → `5c937d1`, 17 файлов, +1 202/−85; `e78bde0` + фикс `2af7021` → `a922bbe`, 14 файлов,
> +1 354/−29; ревью `approve with comments` на каждом; ASan на `17c2f65` 12/12 `526.00 s`, на
> `8434a64` 12/12 `526.64 s`, на `2af7021` 12/12 `531.32 s`; unit **282 / 272 100**; integration
> `engine status i18n` 1/1 (98); targeted 63/63 (2 543); Mac fast-set 3/3; `--i18n` OK;
> `add_test=12`; `STUDIO_SPEC.md` **1.37.0**; §1.5b); ранее: **P5-3.1 mono-check measurement —
> доставлено merge `3f0acce`**
> (ветка `feat/p5-3-mono-check` от `main` `45054a5`: `51962f8` + `3284b4c`; 8 файлов, +362/−1; новый
> `src/studio/MonoSum.h`; ревью `approve with comments` на `3284b4c` (F1 — док-синк `MONO_CHECK.md`,
> m1/m2 — follow-up); ASan-гейт на `3284b4c` 12/12 `527.53 s` (сборка 1 366 s), targeted
> 41/5 376; unit **272 / 193 325** (Mac 272 / 193 312), targeted 41 (5 374), Mac fast-set 3/3,
> `--i18n` OK, `add_test=12`; `STUDIO_SPEC.md` **1.36.0**); ранее — **P5-0 docs — доставлено
> (docs-only: ADR 0006 Accepted —
> `docs/adr/0006-stereo-spread-and-own-plugins.md`, `docs/MONO_CHECK.md`, `docs/MANUAL_TEST_P5.md`,
> `STUDIO_SPEC.md` 1.35.0)**; ранее — **P2-1e verification/добор тестов — доставлено merge `fdf16e6`**
> (ветка `feat/p2-1e-verification` от `main` `762f4da`: `e9672f3` + фикс `2c9a180`; только
> `tests/test_integration.cpp`, +655; ревью `approve with comments` на `e9672f3`; ASan-гейт на
> `2c9a180` 12/12 `521.51 s`; unit 271 / 193 303; новые P2-1e 5/5 (262 assertions),
> `automation:*` 42/42 (2 273), регресс 80/80 (7 497)); **P2-1 (1a–1e) полностью доставлен в
> коде**; **P5-0.1 scout — кандидаты `PLUGIN_SET.md` §4 (проверено по докам/пакетам, on-site
> pending)**, **LV2 включён по умолчанию**; **P4-4 per-session mastering settings и диалог —
> доставлено merge `804fac8`** (ветка `feat/p4-4-mastering` от `main` `b707f37`, UX-спека
> `docs/UX_MASTERING_SETTINGS.md`: `40a3902` + фиксы ревью `075f7c4`, `57a6f4d`; 21 файл,
> +3 459/−121; новые `src/studio/MasteringTargets.h`, `src/ui/MasteringSettingsModel.h`,
> `src/ui/MasteringSettingsDialog.{h,cpp}`, `src/ui/ActionRowLayout.h`,
> `assets/icons/sliders-horizontal.svg`; ревью `changes requested` → `changes requested` →
> `approve with comments` на `57a6f4d`; гейт ASan на `57a6f4d` 12/12 `513.82 s` (105; сборка
> 1 377 s); unit 271 / 193 303; `mastering settings:*` 10/10 (454); регресс 150/150 (10 131);
> **P4 (P4-1..P4-4) полностью доставлен в коде; ручная приёмка P2/P4 pending у владельца**; §5);
> ранее — **P4-3c reference A/B panel UI — доставлено merge
> `922a110`** (ветка `feat/p4-3c-ab-ui` от `main` `cd0da4f`, UX-спека `docs/UX_AB_REFERENCE.md`:
> `6de5706` + фиксы ревью `c4384e9`, `9996aad`, `c5bd920`; 16 файлов, +4 053/−6; новые
> `src/ui/AbReferenceUiModel.h`, `src/ui/ReferenceAbPanel.{h,cpp}`; ревью `changes requested` ×3 →
> `approve with comments` на `c5bd920`; гейт ASan на `c5bd920` 12/12 `503.35 s` (105; сборка
> 1276 s); unit 267 / 189 349; targeted 104 / 8 740; B1 2 / 43; **P4-3 полностью доставлен в части
> кода (P4-3a/3b/3c); ручная приёмка `[4-3c]` pending у владельца**; §5); ранее — **P4-3b
> reference A/B core — доставлено merge
> `bf40b03`** (ветка `feat/p4-3b-ab-plugin` от `main` `d94d6c8`: `a56a8c5` + фиксы ревью
> `a755850`, `858b600`, `b3642ec`; ревью `changes requested` ×3 → `approve with comments` на
> `b3642ec`; гейт ASan на `b3642ec` 12/12 `492.68 s` (105; сборка 1140 s); unit 258 / 185 834;
> `A/B reference:*` 16/4 753; база — P4-3a модель `d94d6c8`; **UI P4-3c pending**, §5);
> ранее — **P4-2 render hardening — доставлено
> merge `36f2f9a`** (ветка `feat/p4-2-render-hardening` от `main` `524bd32`: `e8a5dae` + фиксы
> ревью `2d63dde`, `99b3a66`, `e0f07df`, `fa5f1be`; ревью `approve with comments` → `changes
> requested` ×3 → `approve with comments` на `fa5f1be`; гейт ASan на `fa5f1be` 12/12 `466.22 s`
> (105; сборка `569 s`); unit 252 / 183 573; `region export*, WavExport*` 13/13 (322); регресс
> 95/95 (4 843)); §5; **P4-2 delivered, next P4-3**; ранее: **P4-1 master meter LUFS-M and background render report — доставлено
> merge `efd5a36`** (ветка `feat/p4-1-meter-report` от `main` `0c91e0c`: `db548c0` + `c6f3813` +
> `bd0a231`; ревью 1-й раунд `approve with comments` на `db548c0` → фикс `c6f3813` → дельта
> `approve with comments` → тест-миноры `bd0a231`; гейт ASan на `bd0a231` 12/12 `457.68 s` (105;
> на `c6f3813` 12/12 `454.67 s`); unit 246 / 183 268; Release targeted 103/103 (5 043), вкл.
> `mastering render*` 7/7 (168)); §5; **P4-1 delivered, next P4-2**; ранее — **P2-2 review dedup
> (refactor) — доставлено merge `0c91e0c`** (ветка `refactor/p2-2-dedup` от `main` `584ca0c`:
> `26c772c` + фикс `330ea2e`; 14 файлов, новый `src/studio/AutomationCurveMatch.h`; ревью
> `approve with comments`; ASan на `330ea2e` 12/12 `449.78 s`; unit 244 / 183 172; поведение не
> менялось; §3); ранее: **P2-2d plugin parameter UI — доставлено merge `4735bd4`**
> (ветка `feat/p2-2d-plugin-ui` от `main` `e5ec6f4` (UX-спека `docs/UX_AUTOMATION.md`): `added2b` +
> `a727faf` + `e9cd17a` + `e9184eb`; ревью 1-й раунд `changes requested` на `a727faf` (B1, M1 54 px,
> миноры) → фикс `e9cd17a` → дельта `approve with comments` → фикс теста `e9184eb`; гейт 2 на
> `e9184eb` (105): Release 12/12 `387.21 s` + ASan 12/12 `448.98 s`; unit 245 / 185 437,
> `automation:*` 37/37 (2 032), `fx panel*` 2/2 (174), `automation fx picker:*` 1/1 (41),
> `mix recipe v5:*` 5/5 (368), `plugin transfer*` 13/13 (462)); §3; **P2-2a–2d доставлены, 2e —
> docs-пакет**; ранее: **P2-2b plugin parameter write-on-move — доставлено merge
> `8ea56b9`** (ветка `feat/p2-2b-plugin-write` от `main` `374a057`: `c355aee`; ревью `approve
> with comments` на `c355aee`; гейт 2 на `c355aee`: Release 12/12 `385.04 s` (build 132 s) +
> ASan 12/12 `444.56 s`; unit 244 / 184 132, `automation:*` 33/33 (1741), `mix recipe v5:*` 5/5
> (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831),
> `plugin transfer*` 13/13 (462)); §3; ранее: **P2-2c recipe v5 (`pluginAutomation[]`) —
> доставлено merge `56ca1ba`** (ветка `feat/p2-2c-recipe-v5` от `main` `11fed4f` (код-база
> `a666dee`): `985aac9` + фикс `1fdba0d`; ревью `approve with comments` на `985aac9` → дельта
> `approve with comments` на `1fdba0d`; гейт 2 на `1fdba0d`: Release 12/12 `381.80 s` + ASan
> 12/12 `438.99 s`; unit 244 / 184 132, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196),
> `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `automation:*` 29/29 (1451), `plugin
> transfer*` 13/13 (462)); §3; ранее: **P2-2a plugin parameter automation core — доставлено merge
> `a666dee`** (ветка `feat/p2-2a-plugin-automation-core` от `main` `becd934`: `0ee88b9` + test
> fixes `dcb3063`/`2b07f75`; ревью `approve with comments` на `0ee88b9`; гейт 2 на `2b07f75`:
> Release 12/12 `375.97 s` + ASan 12/12 `434.23 s`; unit 243 / 183 904, `automation:*` 29/29
> (1450), регресс 100/100 (4846)); §3; ранее: **P2-1d lane UI — доставлено merge `f52f156`** (ветка
> `feat/p2-1d-lane-ui` от `main` `689e42c`: `ef80e71` + фикс `553e40c`; дельта-ревью
> `approve with comments` на `553e40c` — M1/M2 закрыты; гейт 2 на `553e40c`: Release 12/12
> `370.91 s` + ASan 12/12 `427.92 s`); **P2-1 (1a+1b+1c+1d) в `main`**; §3; ранее:
> **P2-1b modes/write-on-move — доставлено merge `1fdc21e`**
> (ветка `feat/p2-1b-modes-write` от `main` `03f9712`: `110f773` + фикс `5e77759`; дельта-ревью
> `approve with comments` на `5e77759` — M1/M2 закрыты; гейт 2 на `5e77759`: Release 12/12
> `371.60 s` + ASan 12/12 `421.95 s`; unit 233 / 84 450, `automation:*` 20/20 (737), регресс
> 47/47/13/13); §3; ранее: **P2-1c recipe v4 — доставлено merge `08f37c4`** (ветка
> `feat/p2-1c-recipe-v4` от `main` `f7e73a7`: `85f0e63`; ревью `approve with comments` —
> блокеров/мажоров нет, minor follow-ups; гейт 2 на `85f0e63`: Release 12/12 `363.30 s` + ASan
> 12/12 `415.24 s`; локально unit 231 / 84 201, `mix recipe v4:*` 2/2 (196), `automation:*`
> 12/12 (472)); §3; ранее: **P2-1a
> automation core — доставлено merge `f95bbd2`** (ветка
> `feat/p2-1a-automation-core` от `main` `2c21da3`: `8e5cad0` + фикс `b8fd611`; дельта-ревью
> `approve with comments` на `b8fd611` — блокеров/мажоров нет, minor follow-ups; гейт 2 на
> `b8fd611`: Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`; локально unit 230 / 84 016,
> integration `automation:*` 10/10 (422)); §3. **P2-1 (1a–1d) в `main`; dmg/install из `main`
> `f52f156` (P2 1a–1d) — DONE (devops, 2026-12-21)**: dmg `3335bcd6…` 15 024 934 B (mtime
> 2026-12-21 18:37:34 MSK, verify VALID), бинарь `51fd6e04…` 32 420 704 B (`--version` 0.1.3,
> quarantine снят, GUI не запускался) — **installed — awaiting owner acceptance**; rollback
> `…20261221T151534Z/` = прежняя `5bec73a` (`f1a69853…`). Ранее: 2026-12-20 —
> hotfix рекордера `FR-CAP-30/31` — **доставлено merge
> `5bec73a`** (`d1a2588` + фикс `6de3bc3`; гейт 2 на `6de3bc3` Release 12/12 `352.61 s` + ASan
> 12/12 `401.86 s`, §2b) и **установлено devops 2026-12-20** — dmg `76a148de…` (14 936 030 B),
> бинарь `f1a69853…` (32 225 024 B, `--version` 0.1.3), `installed — awaiting owner acceptance`;
> rollback `…20261220T185225Z/` = прежняя `061a89e` (`4ce12769…`);
> `concert-19-12-2026-full` 10 ch 3:18:44 verify ok; инцидент `concert-19-12-2026` — §5.4y; остальное — как 2026-12-19: **P3 полностью доставлен** — base `4bc00dc` + остаток P3-3/P3-4
> UI `76cbf02`; **concert-prep** доставлен `4f71621` (гейт 2 на `2caa5d0` 12/12) и установлен
> devops — dmg `da877660…` / бинарь `1538df7d…`, `installed — awaiting owner acceptance`;
> **concert-retake-collapse** — **доставлено** merge `061a89e` (`be13c87`; ревью `approve with
> comments` на `be13c87`, блокеров нет; гейт 2 на `be13c87` Release 12/12 `350.12 s` + ASan 12/12
> `397.84 s`): FR-CAP-29 retake + FR-MX-10 сворачивание Inputs/Tracks; установлено devops
> 2026-12-19 — dmg `134cceae…`, бинарь `4ce12769…`, затем вошло в сборку `5bec73a`);
> P5 — backlog), `main` HEAD docs `2c21da3` (код-HEAD `5bec73a`), версия 0.1.3.
> **Не трогать:** боевой концерт `~/concerts/concert-2026-12-12` (в т.ч. идущий отдельный рендер новых
> групп) и 8 существующих сцен `studio/mix/regions/1..8.json` — все изменения плана **ленивые**:
> существующие файлы не переписываются, парсер читает v1/v2/v3, writer пишет минимальную версию.
> **Опора:** [`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md) §5a/§5b, [`EPIC9_GAPS.md`](EPIC9_GAPS.md)
> §5.4k–§5.4o, [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §6.6/§7/§11,
> [`UX_FX_WINDOW.md`](UX_FX_WINDOW.md), [`MIXING_GUIDE.md`](MIXING_GUIDE.md),
> [`STUDIO_SPEC.md`](STUDIO_SPEC.md) (NG9, FR-AUT/FR-MM/FR-AB/FR-LIM/FR-MST, MixRecipe),
> [`DEVELOPMENT.md`](DEVELOPMENT.md) (гейты).

## 0. Цель, инварианты, общие критерии

**Цель:** довести студию до рабочего студийного инструмента: (а) починить и довести оболочку окон/FX
до рабочего состояния, (б) сделать микс-данные и сцены полноценными (клипы, плагины на сцену, bypass,
перенос настроек), (в) закрыть GUI-долги (шины/посылы/мастер/`mix.json`, автоматизация), (г) закрыть
R6/A-B/живые метры и путь к −13.5 LUFS. Отдельным шагом после P0 — локализация интерфейса EN/RU
(пакет P0.5).

**Инварианты (не переоткрывать):**
- **Один слой мутаций:** GUI, CLI (`--apply-mix`, `--render`, экспорт) и будущий агент меняют сессию
  только через `Session` + `MixRecipe`/`MixRecipeApply`; второго микшера нет.
- **`raw/` read-only**; правки только в `studio/` и `.tracktionedit`. `scenes` в `--apply-mix` базу не
  меняют; рендер-сцены идут через `RegionSceneGuard`/`persist=false`.
- **NG9 — без своего DSP в ядре:** EQ/комп/лимитер/реверб — встроенные эффекты Tracktion или
  внешние VST3/LV2/AU (лимитер — библиотечный/движковый, не свой алгоритм). **Уточнено 2026-12-19
  (решение владельца, D34):** **свои плагины** (например, Haas/doubler/стерео-widener) —
  отдельные плагин-проекты (свой репозиторий/лицензия, VST3/AU/LV2), хостятся студией тем же
  публичным путём, что и сторонние, и **не бандлятся** (NFR-L-5); ADR 0006 — **Accepted**
  (2026-12-24, `docs/adr/0006-stereo-spread-and-own-plugins.md`).
- **`persist=false` = ни одной записи:** никакой `save()`, ни структурный шаг, ни `setMixScene`.
- **Undo:** одно пользовательское действие = одна `UndoManager`-транзакция (где возможно; для
  структурных сцен — см. P1-3, задокументированная политика).
- **Идемпотентность:** повтор рецепта/сцены сходится (не плодит плагины/шины/шаги).
- **Ленивая совместимость:** v1/v2 документы парсятся и применяются как раньше; writer пишет v3 только
  при наличии v3-данных; существующие сцены/рендеры не переписываются.
- **Тесты — только в двух существующих бинарях** (`tests/test_studio.cpp` unit,
  `tests/test_integration.cpp` integration); `grep -c add_test CMakeLists.txt` = **12** не растёт.
  GUI-визуал автотестами не покрывается — ручные чек-листы (designer/docs-writer).
- **Гейты:** локальный смоук (`scripts/local-macos-build.sh --test`) → Release+ASan `ctest` 12/12 на
  Linux-боксе (гейт 2) → обязательное ревью `approve` (code-reviewer, не автор) → optional CI на
  кандидате → приёмка владельцем + запись sha256 dmg.
- **UI-принадлежность:** UX/виджеты/подсказки — `designer`; `USAGE*`, `EPIC9_GAPS.md`, `UX_FX_WINDOW.md`,
  delivery notes в `STUDIO_SPEC.md` — `docs-writer`; код — `cpp-audio-dev`; ревью — `code-reviewer`.
- **i18n (P0.5, доставлено `c8c35b7`):** все user-facing GUI-строки — через каталог (`TextKey`/`tr`;
  EN дословно = текущие, дефолт и тесты — EN); кириллица только в `src/ui/UiTranslationsRu.cpp`
  (узкий allowlist `tools/check_ui_ascii.py`); `ui.language` — только в app `PropertiesFile`;
  новые панели P1–P4 сразу через каталог.

---

## 1. Пакет P0 — оболочка и bugfix (высокий приоритет, отдельный малый релиз)

> **Статус (2026-12-18): P0 доставлен** — `ce31589` → `2827807`, merge `c877ab9`; ревью `changes
> requested` → `approve with comments` на `2827807`; гейт 2 Release+ASan 12/12 на 105; локально
> fast 3/3, unit 198, `add_test` = 12, `ui_ascii` OK. Детали — `EPIC9_GAPS.md` §5.4q, `HANDOFF_MIX_MASTERING.md`
> §1/§7.8; ручной чек-лист — `MANUAL_TEST_FX_WINDOWS.md`. Остаточные миноры ревью — follow-up.

### P0-1. Баг: нативный `AudioProcessorEditor` рисуется за пределами рамки/окна (FX-clip)

**Симптом владельца:** в окне FX встроенный редактор внешнего плагина при скролле/нехватке места
рисуется вне своей рамки и окна; скрытая часть остаётся видимой; скролл лишь двигает UI туда-сюда,
не обрезая.

**Причина (проверено в коде/пинах):**
- `FxPanel` (`src/ui/FxPanel.cpp`) держит редактор в `editorViewport` (`juce::Viewport`) →
  `editorContainer` (`FxEditorHostComponent`) → `embeddedEditor` (`Session::acquire*PluginEditor` →
  `ExternalPlugin::createEditor()` → `AudioProcessorEditorContentComp` → `juce::AudioProcessorEditor`).
- На macOS редакторы VST3/AU — **нативные `NSView`** (`NSViewComponentWithParent` в
  `juce_VST3PluginFormat.cpp:563`, `NSViewComponent` в JUCE AU; `juce_gui_extra/native/juce_NSViewComponent_mac.mm:91`
  — `[peerView addSubview: view]`, т.е. view добавляется к **peer-виду топового окна**, а не к
  JUCE-контейнеру FX-панели). Клиппинг `Viewport`/`Component::paintComponentAndChildren`
  (`g.reduceClipRegion`) — только программный; нативную view он не ограничивает. `InnerNSView` из
  `NSViewComponentWithParent.h` клипует лишь собственных детей к **границам редактора**, но не к
  viewport/окну. Итог: при скролле/нехватке места нативная view остаётся видимой поверх панели/окна
  (обрезается только край главного окна). На Linux (XEmbed) и Windows (child HWND) — тот же класс:
  нативное окно клипуется peer-окном, а не `Viewport`.
- Усугубляет `fxwin::layoutEditorHost`: для fixed-редактора, не влезающего в viewport, либо для
  resizable с `min > available` контейнер становится больше viewport (`containerWidth/Height =
  max(vw, w+2*inset)`) → включается скролл, который для нативного редактора не клипует.

**Фикс (рекомендуемый, без правки пинов и без своего DSP):** никогда не «скроллить» нативный
редактор внутри программного `Viewport`; редактор либо **виден целиком**, либо **не встроен**:
1. `fxwin::layoutEditorHost` возвращает `fit` (bool): fixed-редактор влезает в `viewport - 2*inset`;
   resizable укладывается в `[min..max]` constrainer внутри `viewport`. Контейнер редактора не
   превышает viewport (скролла редактора нет; `Viewport` остаётся только как рамка-хост).
2. Если `!fit`: встроенный редактор **скрывается** (`setVisible(false)`; не уничтожается, слот
   Session сохраняет владение) и показывается карточка состояния: «Editor N×M does not fit — enlarge
   the FX window or Open in window» (ASCII-строки в `FxWindowModel.h`, бейдж/подсказка).
   `Open in window` доступна всегда. После увеличения окна FX (P0-2) редактор снова
   `setVisible(true)` без пересоздания (тот же `EditorKey`).
3. Защита на переходе: при любом ресайзе окна/главного окна/смене ключа — немедленная скрытие, если
   `!fit` (не оставлять частично видимую нативную view). `releaseEditorNow`/release-пути слота не
   меняются.
4. Отвергнутые альтернативы (задокументировать в delivery note): child-`ComponentPeer`-окно вокруг
   редактора (z-order/фокус/флаги, сложно); правка pinned JUCE/Tracktion (запрещено, пины).
5. UX-сказка для «не влез» + подсказка про ресайз/`Open in window` — designer; строки — ASCII
   (`tools/check_ui_ascii.py`).

**Тесты:** unit — `fx window: editor host reports fit and hides a too-large editor` (расширение
`fxwin::layoutEditorHost` + state-machine; `tests/test_studio.cpp`); существующие
`fx window: editor host layout (fixed vs resizable)`, `fx editor slot:*` остаются зелёными.
Manual-чек-лист (новый `docs/MANUAL_TEST_FX_WINDOWS.md`): 3 реальных плагина (VST3 fixed большой, AU
большой, resizable) на macOS (+ Linux/XEmbed при наличии UI-плагина): ресайз окна FX/главного окна,
скролл отсутствует/скрытый редактор не светится за рамкой; `Open in window`/`Embed` работают.

**Приёмка:** ни одного пикселя редактора вне правой зоны при любых размерах/положении окна FX;
увеличение окна возвращает встроенный редактор; отсутствие регресса `fx editor slot` тестов;
`add_test` = 12; ручной чек-лист подписан владельцем. **Оценка:** M. **Зависимости:** нет (P0-2
желательно следом для «раздвинуть окно»). **8 сцен/релиз:** не затрагиваются (только `FxPanel`/
`FxWindowModel`, настройки приложения).

### P0-2. Внутренние окна приложения: перетаскивание за заголовок, ресайз, persist позиции/размера

**Сейчас (проверено):**
- `FxPanel`: ресайз краем/углом (`edgesAt`/resize gesture), размер сохраняется в `PropertiesFile`
  приложения (`MainComponent::persistUiState`/`applyLoadedUiState`, ключи `ui.fxWindowWidth/Height`
  из `FxWindowModel.h`), **позиция не хранится** — всегда центрируется (`MainComponent::layoutFxPanel`,
  `fxPanelResizeRequested`, clamp к `getLocalBounds().reduced(20)`), перетаскивания нет.
- `MarkerListPanel` (Markup): фиксированные `preferredWidth=560/preferredHeight=420`, центрируется,
  ни переноса, ни ресайза.
- `PluginBrowser`/`RoutingPanel`: фиксированные 780×520 (clamp), центрируются, не двигаются/не
  ресайзятся. `pianoRoll` — почти весь экран (не плавающее окно, оставить так).
- `FxPluginPicker` — модальный оверлей-ребёнок `FxPanel` (на весь bounds окна FX) → при движении
  окна FX следует автоматически; менять не нужно.

**Состав:**
1. Чистый header `src/ui/OverlayWindowGeometry.h` (unit-тестируемый, без GUI): состояние
   `{x,y,w,h}`, `defaultCentred(area, preferred)`, `clampToOverlay(area.reduced(20))`,
   `hitTitle`, `hitEdges` (константы 6/12 px как в `FxWindowModel.h`), `moveBy`, `resizeBy(edges)`
   с min-размерами; имена ключей `<prefix>.x/y/width/height`.
2. **FX-окно (P0-2a):** drag за пустую часть заголовка (`titleBounds` без чипов/`clipBox`/счётчика,
   порог 3 px, курсор drag/hand; Esc — отмена жеста); резкайз как сейчас; персист **x,y,w,h**
   (`ui.fxWindowX`, `ui.fxWindowY` + существующие W/H) в `onGeometryChanged(rect, isFinal)` на
   конец жеста; при главном `resized()` — clamp в область оверлея (окно остаётся видимым целиком);
   старые настройки без x/y → по-прежнему центр (обратная совместимость), битые значения → центр/
   default size (`readSavedWindowSize`-семантика). Сохранить существующий тест `fx window: size
   persists in a PropertiesFile and clamps on load`.
3. **Markup-окно (P0-2b):** drag за `headerRow`/заголовок (строки/кнопки списка не задеты),
   ресайз краем/углом (min ~420×280; default 560×420), персист `ui.markupWindowX/Y/Width/Height`;
   `MarkerListPanel::preferredWidth/Height` остаются дефолтами/clamp.
4. **Опционально (P0-2c, можно в P3):** та же оболочка для `PluginBrowser`/`RoutingPanel`
   (`ui.pluginBrowserWindow*`, `ui.routingWindow*`); `pianoRoll` — не трогать.
5. Настройки — **только приложения** (`PropertiesFile`), `.tracktionedit` не трогается. Запись —
   атомарно на конец жеста (`saveIfNeeded`), не на каждый пиксель.
6. Designer: аффорданс перетаскивания (курсор, подсветка заголовка/хвата, визуальные ручки ресайза
   без новых токенов), обновление `UX_FX_WINDOW.md` (§1.1: позиция теперь хранится, окно
   перетаскиваемое).

**Тесты (unit, `tests/test_studio.cpp`):** `overlay geometry: clamp keeps a window inside a shrinking
area`, `overlay geometry: header drag moves and edge resize respects the minimum size`,
`overlay geometry: missing or garbage keys fall back to the default centre`; интеграционные GUI-тесты
не нужны (хедлесс их не инстанцирует). Manual-чек-лист — `MANUAL_TEST_FX_WINDOWS.md`.

**Приёмка:** FX и Markup двигаются за заголовок и ресайзятся краем/углом в пределах главного окна;
позиция+размер переживают рестарт; старый файл настроек (только размер) центрируется; пикер/контент
внутри FX следуют за окном; хоткеи и клики по контролам заголовка не сломаны; `add_test` = 12.
**Оценка:** L. **Зависимости:** P0-1 (общая геометрия редактора/«влезает»); P0-3 независимо.
**8 сцен/релиз:** только настройки приложения, концерт не тронут.

### P0-3. Persist переключателя «Scenes follow regions» + корректное восстановление

**Сейчас:** `RegionSceneController::sceneMode` — рантайм-флаг (после рестарта OFF); сцены хранятся в
Edit (`rrsMixScenes`) + аудит-файлы, не теряются. Включение (`setSceneModeEnabled(true)`) снимает
текущий микс в **BASE** и НЕ применяет сцену активного региона (`activeRegionId =
getPlayheadRegionId()`, состояние сессии не меняется; `tick()` переключит только при входе в другой
регион).

**Состав:**
1. Ключ настроек приложения `ui.scenesFollowRegions` (bool, default false): запись в
   `MainComponent::onSceneModeToggled` (+ `persistUiState`), чтение — при открытии сессии
   (после появления `session.getEdit()`, не в `loadSettings` до сессии).
2. `RegionSceneController`: новый вход восстановления/включения с опцией
   `applyActiveRegionScene` (например, `restoreSceneMode(error)` или перегрузка
   `setSceneModeEnabled(enable, error, bool applyActiveRegionScene = false)`):
   - старое поведение UI-тоггла (`false`) сохраняет существующие тесты «включение ничего не меняет»;
   - restore (`true`): снять BASE, затем применить сцену региона под плейхедом (или BASE, если сцены
     нет) через существующий путь `switchToRegion`/`applyRecipe` с `persist=false`; плейхед в
     разрыве → `activeRegionId=0`, BASE, переключение на следующем `tick()`;
   - при `isBusy` (рендер владеет Edit) — отложить до безопасной точки; ошибка захвата → notice,
     настройка не переключается молча; `syncSession` при новом открытом Edit с включённым режимом
     сохраняет режим и следует тому же правилу восстановления (зафиксировать в комментариях/тесте).
3. Документировать поведение в `RegionSceneController.h` и `USAGE_RU.md`/`USAGE.md` (docs-writer).
4. Состояние не пишется в проект; `.tracktionedit`, сцены и `raw/` не затрагиваются при
   restore-применении (кроме явных правок пользователя после).

**Тесты:** integration — `region scenes: enabling keeps the mix, restoring applies the active region
scene`, `region scenes: restore in a gap keeps the base and switches when entering a region`; unit —
`region scenes: the follow-regions setting defaults off and tolerates garbage` (чистый парсер/константа
ключа); существующие live-scene тесты зелёные. Manual: тоггл и позиция/применение после рестарта.

**Приёмка:** галочка переживает рестарт; после открытия концерта с ON активный регион получает свою
сцену (или BASE), без записи проекта в рендер-окне; OFF — ровно старое поведение; 8 существующих сцен
v1 работают как раньше. **Оценка:** S. **Зависимости:** нет. **8 сцены/релиз:** существующие v1-сцены
читаются без изменений; при restore применяется их сцена (в т.ч. v1), файлы не переписываются.

---

## 1.5. Пакет P0.5 — локализация UI (EN/RU)

> **Статус:** **доставлено (2026-12-18, merge `c8c35b7`; коммиты `9a3dea4`, `5716431`)** — статус
> доставки, гейты, числа тестов, ограничения (P0.5b — отдельный пакет, см. **§1.5b**, доставлен
> 2026-12-24) и остаточные миноры ревью — `EPIC9_GAPS.md` §5.4r, `HANDOFF_MIX_MASTERING.md`
> §1/§7.9; ручной чек-лист — `MANUAL_TEST_I18N.md`. Дизайн ниже — проектный план (реализация ему соответствует: каталог
> `TextKey`/`RRS_UI_TEXT_KEYS` — 713 ключей, `UiLanguage.h`, `UiText.{h,cpp}`,
> `UiTranslationsRu.cpp`, `ui.language`, селектор в Settings + prompt о перезапуске). Идёт
> **сразу после P0 и до P1/P3**; только EN/RU. Новые FR-ID не присваиваются без отдельного пакета
> спеки; delivery note в `STUDIO_SPEC.md` — версия 1.15.0.

**Цель.** Сделать все user-facing строки GUI переводимыми и добавить русскую локаль (EN/RU) без
изменения поведения и существующих EN-строк: EN дословно равен текущим строкам (старые тесты и
скриншоты не ломаются), RU — полный перевод строк `src/ui/**` и чистых моделей; выбор языка — в
настройках приложения. Ошибки движка (`src/studio`) остаются канонически EN; их перевод в RU-UI —
**P0.5b** (§1.5b, доставлено 2026-12-24: локализация на границе отображения через `Engine_*`).

**Инварианты (не переоткрывать):**
- **Все user-facing GUI-строки — через каталог** (`TextKey`/`tr`/`uiText`); пользовательских
  строковых литералов в `src/ui/**` не остаётся. EN-таблица — ASCII и **дословно текущие строки**;
  дефолт и тесты — **EN**.
- **Язык — только настройка приложения:** `ui.language` (`system|en|ru`, default `system`) живёт в
  `PropertiesFile` приложения (`<app data>/raw-radio-studio/raw-radio-studio.settings`); в
  `.tracktionedit`, сцены, рецепты и `raw/` **не пишется**. `system` + локаль ОС `ru*` → RU, иначе
  EN; мусор/отсутствие → `system`. Локаль ОС читает **только** `MainComponent::loadSettings()`.
- **Кириллица — только в `src/ui/UiTranslationsRu.cpp`:** узкий allowlist в
  `tools/check_ui_ascii.py` — ровно этот файл (ASCII + кириллица U+0400–U+04FF, без типографской
  пунктуации/эмодзи); `--i18n`-скан без нового `add_test`.
- **Новые панели P1–P4** сразу пишутся через каталог; строки/ошибки `src/studio` — EN до **P0.5b**
  (после P1-2).
- **EN дословно = текущие строки:** старые тесты (`ui_ascii`, fx window, guidance, marker list,
  mix recipe и т. п.) остаются зелёными без переписывания ожиданий.
- **Тесты — только в двух существующих бинарях** (`tests/test_studio.cpp`, `tests/test_integration.cpp`);
  `grep -c add_test CMakeLists.txt` = 12 не растёт.

**Состав (файлы и API):**
- `src/ui/UiLanguage.h` — `enum class UiLanguage { En, Ru }`, `enum class LanguageSetting { System, En, Ru }`;
  `parseLanguageSetting` (lenient: `system`/`en`/`ru`, мусор → `system`), `resolveLanguage(setting, localeTag)`
  (`system` + `ru*` → `Ru`, иначе `En`; явные `en`/`ru` — как задано), `currentLanguage()` /
  `setCurrentLanguage` (atomic, default `En`; локаль ОС читается только в
  `MainComponent::loadSettings()`).
- `src/ui/UiText.{h,cpp}` — `enum class TextKey` + макрос-список `RRS_UI_TEXT_KEYS` (один источник
  ключей для EN/RU таблиц и проверок), `tr(TextKey)` / `uiText(TextKey)`; EN-таблица — ASCII,
  дословно текущие строки. `src/ui/UiTranslationsRu.cpp` — RU-таблица UTF-8 (кириллица), единственный
  allowlist; `applyPlaceholders` с совпадением имён плейсхолдеров (`{n}`, `{name}`, …).
- Свой компилируемый каталог `TextKey` + макрос-список ключей **вместо** `juce::LocalisedStrings`
  (нет рантайм-парсинга/файлов локализации, пропущенный ключ — ошибка компиляции, плейсхолдеры
  проверяются тестом).
- Настройки: селектор языка (`System`/`EN`/`RU`) в `showSettings`; запись `ui.language`; при смене —
  prompt «изменение применится после перезапуска приложения» (живой переключатель без рестарта —
  вне scope); чтение в `MainComponent::loadSettings()` → `setCurrentLanguage`.
- Миграция строк: `FxWindowModel` (включая `fxwin::editorTooLargeTitle/Body`, status/notice),
  `EffectGuidance.h`, `FxPanel`, `MarkerList*`, `MainComponent`, `InputsTracksPanel`,
  `PluginBrowser`, `RoutingPanel`, `MixerPanel`, `DevicePanel`, `PianoRoll`, `Timeline`, `Meter`,
  `Sidebar`, `CompactMeters`, `ConcertRecordDialog` и чистые модели — в каталог.
- `tools/check_ui_ascii.py`: allowlist ровно `src/ui/UiTranslationsRu.cpp` (ASCII + кириллица
  U+0400–U+04FF, без типографской пунктуации/эмодзи), `--i18n`-скан (все ключи имеют EN и RU,
  плейсхолдеры совпадают, дубли/пустые строки запрещены).

**Границы v1 (EN/RU):**
- строки `src/ui/**` (~700–850 строк) и чистые модели (`FxWindowModel`, `EffectGuidance`,
  `MarkerListModel`, `ConcertRecordDialog` и т. д.);
- **не переводятся:** CLI-флаги/логи, имена плагинов, технические токены `VST`/`AU`/`LV2`/`TRK`/
  `IN`/`FX`, счётчик `N/5`, пути, формат времени `M:SS.s-M:SS.s`; сообщения `src/studio` (ошибки
  движка/валидация рецепта) — EN до P0.5b;
- плюрализация — только шаблонами вида `"X: {n}"` (без one/few/many);
- RU-вёрстка: бюджеты длин — чипы **68 px**, бейджи, кнопки **168 px**, статус **22 px**; проверка
  реальным шрифтом в unit (`brand::uiRegular`/`uiSemiBold`), ручной чек-лист `MANUAL_TEST_I18N.md`.

**Подпакеты и порядок:**
- **P0.5-1 — каркас:** `UiLanguage.h`, `UiText.{h,cpp}`, EN-каталог, макрос `RRS_UI_TEXT_KEYS`,
  `tr`/`uiText`; unit-тесты каталога/языка/плейсхолдеров; `tools/check_ui_ascii.py` allowlist/`--i18n`.
- **P0.5-2 — настройка/селектор/prompt:** `ui.language` в `MainComponent::loadSettings()`/
  `persistUiState()`, селектор в `showSettings`, prompt «после перезапуска», resolve `system`+`ru*`,
  тест round-trip `PropertiesFile` (не трогает Edit/рецепт).
- **P0.5-3 — ядро UI (FX/Markup/Main):** `FxWindowModel`, `EffectGuidance`, `FxPanel`,
  `MarkerList*`, `MainComponent`; RU-таблица для этих строк; бюджеты длин.
- **P0.5-4 — остальные панели:** `InputsTracksPanel`, `PluginBrowser`, `RoutingPanel`,
  `MixerPanel`, `DevicePanel`, `PianoRoll`, `Timeline`, `Meter`, `Sidebar`, `CompactMeters`,
  `ConcertRecordDialog`, чистые модели; RU-таблица; `ui_ascii` проходит.
- **P0.5-5 — UX/доки/приёмка:** `MANUAL_TEST_I18N.md` (EN/RU/System, рестарт, плейсхолдеры,
  длинные строки, бюджеты, отсутствие кириллицы вне allowlist), обновление `USAGE_RU.md`/
  `USAGE.md`/`STUDIO_SPEC` (delivery note), SHA256SUMS/финалы, приёмка владельцем.

**Тесты (unit/integration, существующие бинари; имена из плана):**
- unit: `ui text: every key has non-empty EN and RU and matching placeholders`,
  `ui language: settings parse leniently and system resolves from the locale tag`,
  `ui text: current language defaults to English, switches and falls back to EN`,
  `ui text: RU strings stay within fixed-slot budgets`,
  `ui text: RU validation and notices are Cyrillic`,
  `ui text: brand fonts have Cyrillic glyphs for RU keys`;
- integration: `ui language: the setting round-trips through a PropertiesFile and never touches the
  edit or recipe`;
- существующие тесты строк/UI остаются зелёными (EN дословно = текущие);
- `ui_ascii`: allowlist ровно `src/ui/UiTranslationsRu.cpp`; `--i18n`-скан без нового `add_test`.

**Приёмка:** выбор `system`/`en`/`ru` сохраняется между запусками; `system`+`ru*` → RU, иначе EN;
EN дословно = текущий UI; RU-строки укладываются в бюджеты (чипы/бейджи/кнопки/статус); кириллица
только в `UiTranslationsRu.cpp`; `ui.language` не попадает в `.tracktionedit`/сцену/рецепт;
`ui_ascii` и `--i18n` зелёные; `MANUAL_TEST_I18N.md` подписан владельцем.
**Оценка:** L/XL (резать на P0.5-1/2/3/4/5). **Зависимости:** P0 (окна/строки FX/Markup
стабилизированы); новые строки P1–P4 — сразу через каталог. **8 сцен/релиз:** только строки UI и
app setting `ui.language`; сцены, рецепты, рендеры и `raw/` не затрагиваются.

---

> **Примечание (2026-12-24):** P0.5b вынесен в отдельный подраздел **§1.5b** ниже.

## 1.5b. Пакет P0.5b — локализация ошибок/сообщений движка (архитектура (b))

> **Статус:** **доставлено в коде (2026-12-24; merge `bcf2837` / `5c937d1` / `a922bbe`)** —
> P0.5b-1 (`17c2f65` → `bcf2837`), P0.5b-2 (`8434a64` → `5c937d1`; 17 файлов, +1 202/−85),
> P0.5b-3 (`e78bde0` + фикс ревью `2af7021` → `a922bbe`; 14 файлов, +1 354/−29); ревью
> `code-reviewer` — `approve with comments` на каждом; ASan-гейты (105, инкрементально):
> `17c2f65` 12/12 `526.00 s` (сборка 1 394 s), `8434a64` 12/12 `526.64 s` (сборка 1 386 s),
> `2af7021` 12/12 `531.32 s` (сборка 1 403 s); unit **282 / 272 100**, integration `engine status
> i18n` 1/1 (98), targeted 63/63 (2 543), Mac fast-set 3/3, `--i18n` OK, `add_test=12`;
> `STUDIO_SPEC.md` **1.37.0** (delivery note; FR/NFR не менялись). Ручная приёмка —
> [`MANUAL_TEST_I18N.md`](MANUAL_TEST_I18N.md) §8 — **pending у владельца** (нужна сборка из
> `main` `a922bbe`+; установленная `f52f156` не меняется; новая dmg — решение владельца).
> Статус и follow-up'ы — `EPIC9_GAPS.md` §5.4z11, `HANDOFF_MIX_MASTERING.md` §7.34.

**Архитектура (b): движок EN, перевод на границе UI, fallback EN.** `src/studio/**` остаётся
канонически английским (`Session::getLastError()`, out-`error`, списки warnings; ~706 существующих
EN-проверок не ломаются); CLI, `RenderReport` JSON, логи/диагностика, undo-имена и сырые тексты
Tracktion/JUCE/ALSA/плагинов **не переводятся**. UI переводит при отображении через
`src/ui/EngineStatusText.{h,cpp}` (`localizeEngineMessage`/`localizeEngineMessages`/
`sessionStatusText`; inline `sessionStatusText(Session)` в `SessionStatusText.h`,
`sessionRefusalText` — алиас, `isConcertChannelLockRefusal` по EN) по ключам `Engine_*` в
существующем каталоге `UiText`: `RRS_ENGINE_TEXT_KEYS` первым в `RRS_UI_TEXT_KEYS`, EN-таблица =
дословно строки движка (канон), RU — в `UiTranslationsRu.cpp`, EN-режим — no-op, неизвестное —
fallback EN, идемпотентность. **395 `Engine_*`** (13 пилот P0.5b-1 + 177 P0.5b-2 + 205 P0.5b-3;
всего `RRS_UI_TEXT_KEYS` 1 347): Session guards/inputs/MIDI/clips/submix/cue/insert/presets/
warnings, A/B, mastering, automation, export/render (`WavExport`/`StemsExport`/`RegionExport`/
`RenderReport`/region scenes + `Cancelled` → «Отменено» классификацией по EN), plugins/FX,
trim-шаблоны, Device (`AudioEngine`/`DeviceError.h` + `DevicePanel`), `ConcertRecordDialog`,
`MixRecipe` ~55 частых причин + where-путь verbatim, `PluginSettingsTransfer`, `StudioProject`
(ошибки + 15 warnings), `AudioImport`, `ConcertRecordSetup`, `ConcertRecording` UI-warnings,
`InputTrackModel`/`InputGrouping`, A/B measure, WAV export. Проводка: `MainComponent`, `FxPanel`,
`MarkerListPanel`, `MixerPanel`, `InputsTracksPanel`, `PluginBrowser`, `RoutingPanel`,
`AbReferenceUiModel`, `MasteringSettingsDialog`, `MixFileModel.h`, `PluginTransferUiModel.h`.
Классификаторы сравнивают EN до локализации; `lastError`/out-`error`/отчёт/CLI/логи — EN.

**Правила границы:** шаблоны `{...}`; аргументы (имена, пути, paramID, числа, JSON-пути) —
verbatim; рекурсивно локализуются только `{error}`/`{reason}` (глубина ≤ 3); префиксы
`warning: `/`error: ` → `предупреждение: `/`ошибка: `; `where: reason` — префикс до последнего
`": "` verbatim, известная причина — по-русски; гард идемпотентности — where-префикс с
кириллицей не трогается. **Словарь аргументов** `localizeEngineArgument`/`russianEngineArgument`:
`{parameter}`/`{label}` volume/pan → «громкость»/«панорама»; `{action}` (23/23 фраз
`rejectAbMeasurementMutation`); `{owner}` (`track …` → «трек …»); `{inputs}` (`N input(s)` →
«N вх»); `{limit}` (`of N min`/`reserving N min`, включая 1..9 мин — исправлено `2af7021`);
`{scope}` (`track N`→«трек N», `bus "X"`→«шина "X"», `clip "X" on track N`→«клип "X" на треке N»,
`master`→«мастер»); неизвестное — verbatim. RU-строки — через `fromUTF8`; нейтральная
формулировка `Engine_NotEnoughDiskForTake` «({n} кан.)»; `applyPlaceholders` — single-pass;
`tools/check_ui_ascii.py` раскрывает вложенные key-макросы; `EngineStatusText.cpp` в CMake
app/unit/integration (`add_test=12`).

**Не переводятся (by design):** CLI (`main.cpp`), JSON-отчёт (`measureError`/`warnings`/
`ok:false`), логи/диагностика, undo-имена, Tracktion/JUCE/ALSA/плагинные сырые тексты,
технические коды/пути/имена; не все ~190 причин `MixRecipe` (частые фрагменты + where-путь
verbatim; непокрытые/составные с ` (skipped)` — fallback EN); `rollback incomplete:`/`unknown
restore error`; лог-строки рекордера/составное xrun-warning; where-префикс с кириллицей.
Язык — без live-switch (как P0.5); без падежей/плюрализации (нейтральные формулировки). Новые
сообщения движка → дописывать ключ `Engine_*` в каталог (иначе fallback EN).

**Остаток / follow-up'ы (не блокеры):** m3 — заменить character-heuristic гард явным флагом «уже
локализовано»; m5 — кэш/индекс разобранных шаблонов (395 ключей / 164 шаблона; сейчас
message-thread, не в `paint`); вынести канонические EN-строки движка в константы + авто-сверка
каталога (drift); словарь для новых `{action}`/`{limit}`/`{inputs}` (неизвестные — verbatim);
добрать оставшиеся recipe-причины/составные `(skipped)`; Device/HUD/ConcertRecordDialog RU-визуал
вручную; старые RU-термины («армить/тейк») — опционально.

**Приёмка:** [`MANUAL_TEST_I18N.md`](MANUAL_TEST_I18N.md) §8 (RU-UI: русские ошибки движка с
verbatim-аргументами; EN-регресс; CLI/JSON/логи EN; известные fallback'и).

---

## 2. Пакет P1 — данные микса v3: клипы, сцены как полный снимок, bypass, перенос настроек

> **Статус:** **доставлено (2026-12-18, merge `e12d9f2`; коммиты `864029c`, `f2f8a80`, `57b64dc`,
> `af4e2f8`, `6b915e3`, `d2bb7ea`, `df441ea`, `76cf77b`, `24e326e`)** — ревью `approve` на
> `24e326e` (несколько раундов `changes requested` → фикс; миноры — `HANDOFF_MIX_MASTERING.md`
> §7.10), гейт 2 Release/ASan 12/12, локально unit 210 / 77 791 assertions, targeted integration
> зелёные; статус доставки, тесты, ограничения — `EPIC9_GAPS.md` §5.4s, ручной чек-лист —
> `MANUAL_TEST_P1.md`, спека — `STUDIO_SPEC.md` 1.16.0 (delivery note). Дизайн ниже — проектный
> план (реализация ему соответствует). Следующий шаг после P1 — объединить Doob + new-bands сцены
> в живой студии; далее P2/P3/P4 и P0.5b (ошибки `src/studio` — разблокирован после P1-2).

Базовый план P1 (multi-clip/double-track/clipEdits + долги) объединён с новыми требованиями 4–6;
общий фундамент — **MixRecipe v3** (P1-2).

### P1-1. Multi-clip / double-track / clipEdits-фундамент и долги (базовый план)

- **`Session::remapConcertClipsToCanonical`** (`Session.cpp:14258`): сейчас при `clipsOnTrack.size() != 1`
  удаляет все клипы и вставляет один клип с нуля (теряются split/duplicate/offset/fades/pan/clip
  plugins/clipId). Фикс: обрабатывать **каждый** клип на треке: если источник клипа принадлежит
  каналу (совпадение исходного файла/имени) — `SourceFileReference::setToFile(canonical,
  alwaysAbsolute)` **in place**, позиции/длина/`offset`/fades/loop/gain/pan/pitch/plugins сохраняются;
  `clipId` не меняется (клип не пересоздаётся). Несколько клипов одного канала (split/duplicate)
  остаются как есть; если клип ссылается на несуществующий/удалённый сегмент — warning и
  `inspectConcertClips` его покажет. Обновить `--verify` (`runOpenConcertProject`): проверка
  `everyTrackHasOneClip` → multi-clip-aware (каждый канал покрыт ≥1 клипом, все источники резолвятся,
  нет relative sources, return-треки не считаются каналами; поля отчёта — аддитивно, старые ключи не
  ломать или документировать). Тесты: `concert remap: split/duplicate/offset/clipId/clip plugins
  survive reopen and verify`, `verify: multi-clip session with return track is accepted; missing
  channel still fails`.
- **WavExport append-баг:** `juce::FileOutputStream::openHandle` (`juce_SharedCode_posix.h:487`)
  открывает существующий файл `O_RDWR` с позицией в EOF (`O_TRUNC` нет), поэтому повторный рендер в
  существующий WAV **дописывает второй RIFF**. Фикс: рендер в временный файл-сосед
  (`<dest>.part-<uuid>`) и атомарная замена (удаление/переименование), при ошибке/отмене временный
  файл удаляется, старый dest не портится. Тесты: `mastering render: rendering over an existing WAV
  replaces it with a single valid RIFF`, `render failure keeps the previous destination file`.
- **Клип-эдиты (API):** `AudioClipBase` уже имеет `setGainDB/getGainDB`, `setPan/getPan`,
  `setOffset(TimeDuration)`, `setPitchChange/getPitchChange/ getPitchRatio` (проверено в пинах).
  Добавить `Session`: `get/setClipGainDb`, `get/setClipPan`, `get/setClipOffsetSeconds`,
  `get/setClipPitchSemitones` (диапазоны как в схеме v3, одна undo-транзакция, `persist=false`
  уважается, равное значение — no-op). `ClipInfo` расширить полями (аддитивно). Тесты unit/integration
  на round-trip/undo/reopen.
- **Прочие долги базового P1:** warnings `MixRecipeApply`/capture доходят до live-scene UI
  (`RegionSceneController`, `RegionSceneExport`, `--export-regions`); сироты сцен при удалении
  региона (`syncMixSceneAuditFiles` + прунинг карты в `removeMarker`, id не наследуются);
  `clipId` при split/duplicate (зафиксировать: `insertClipCopy` переносит список клип-плагинов;
  оригинал сохраняет `clipId`, копия — новый; сцена по старому `clipId` адресует оригинал; тест +
  документация); `--apply-mix`/сцена с внешним плагином в новом процессе — скан до открытия Edit
  или переинициализация после скана (убрать ложное «missing»). **Оценка:** L.

### P1-2. MixRecipe v3 (схема + строгий парсер + writer)

`schemaVersion = 3`, `min=1`; `parse`/`parseScene` принимают 1..3; v1/v2 остаются строгими (новые
поля/типы в них запрещены). Writer: минимальная версия — как сейчас 1/2, **3 только при v3-данных**;
захват без v3-данных остаётся байт-в-байт прежним (v1/v2).

| Новое поле v3 | Где | Семантика |
|---|---|---|
| `clipEdits[]` | top-level | `{ trackIndex (1-based), clipId, gainDb? [-60..+12], pan? [-1..+1], offsetSeconds? [≥0, finite], pitchSemitones? [-24..+24], optional? (default false) }`; адресация как `clipPlugins`; неизвестный ключ — ошибка; отсутствующий клип: required → ошибка до мутаций, optional → warning+skip (захват пишет `optional:true`, как `clipPlugins`). |
| `enabled` | в каждом `PluginRef` (`plugins[]`, `buses[].plugins[]`, `masterPlugins[]`, `clipPlugins[]`), builtin и external | bool, default `true`; `false` = плагин выключен (bypass, `te::Plugin::setEnabled(false)`). В **точном** режиме (`pluginsExact`) отсутствие = `true` (полный снимок); в разреженном режиме отсутствие = «не трогать» (v1/v2 и обычные рецепты). При записи `enabled` пишется только `false` (разреженно), если не точный снимок. |
| `pluginsExact` | top-level | bool, default `false`, только v3. `true` = рецепт является **полным снимком цепей плагинов**: все аудио-треки, return-треки шин, мастер и все клипы; лишние плагины в этих scope удаляются, недостающие вставляются, состояние/параметры/`enabled` применяются (см. P1-3). Создание/удаление шин (`buses[]`) остаётся разреженным (вне точного scope). |

- `params` — по-прежнему только built-in; `state` — только external; взаимные исключения/дубли/ordinal
  правила v2 не меняются; v3-проверки: `clipEdits`/`enabled`/`pluginsExact` в `version<3` → ошибка.
- Захват: новый режим `captureMixStateAsRecipeJson(..., CaptureOptions{fullChains})` — для **сцен**
  (`Store current mix as scene`, `RegionSceneController`, `RegionSceneGuard`-снимок) пишет v3:
  `pluginsExact:true`, полные цепи builtin+external (с `state`, `ordinal`, `optional:true`) +
  `clipPlugins[]` + `clipEdits[]` (где отличаются от дефолта) + `enabled:false` где выключено +
  `masterPlugins[]`. Обычный захват/CLI-рецепты по умолчанию — прежний разреженный v1/v2 (старые
  тесты и побайтовый round-trip сохраняются).
- Тесты unit (`tests/test_studio.cpp`): `mix recipe v3: clipEdits and plugin enabled parse strictly
  and stay v3`, `mix recipe v3: pluginsExact is refused in v1/v2 and round-trips`,
  `mix recipe v3: writer stays v1/v2 unless v3 data exists`. **Оценка:** M.

### P1-3. Структурные сцены: точная сверка цепей + `persist=false` без записи + откат

**API/движок:**
- `Session`: подавление записи (RAII-скоуп, message thread): пока активно — `save()`/автосейв
  структурных операций (`insertPluginInternal`, `insertBuiltinPlugin`, `removeBuiltinPlugin`,
  `removePlugin`, `insertMaster*`, `removeMaster*`, `insertClip*`, `removeClip*`, `createCueMix`)
  не пишет проект и не эмитит лишние change-сообщения; явный `save()` после скоупа — единственная
  запись (только если `persist=true`). Добавить недостающие `removeMasterPlugin` /
  `removeMasterBuiltinPlugin` (проверить наличие; если есть — переиспользовать).
- `MixRecipeApply` при `pluginsExact:true`:
  - **Фаза 1 (read-only):** по каждому scope (каждый аудио-трек 1..N, каждый return-трек
    перечисленных шин, мастер, каждый клип по `(trackIndex, clipId)`) сравнить желаемую цепь
    (builtin по типу, external по `(ordinal, vendor, name)` с identity-fallback) с текущей; посчитать
    вставки/удаления/обновления (`params`/`state`/`enabled`), ёмкость клипа (5) **после** удалений,
    missing required → ошибка до мутаций, optional → warning. `Outcome` дополнить счётчиками
    (например, `pluginsRemoved`) аддитивно.
  - **Фаза 2:** удалить лишние (сначала освободить embedded-редактор через существующие
    release-пути `releaseEmbeddedEditorIfOwnedBy*`), применить state/params/`enabled` (`persist=false`),
    вставить недостающие позиционно (ordinal/порядок; порядок сохранённых плагинов не
    переупорядочивается — reorder вне этого пакета), всё под подавлением записи; при `persist=false`
    проект не пишется; при `persist=true` — одна финальная запись. Плагины, совпавшие по identity,
    не пересоздаются (только state/params/enabled) — минимум структурных операций и задержек.
  - Монитор-лимитер (`rrsMonitorLimiter`) и `LevelMeterPlugin` мастер-цепи **никогда** не удаляются
    и не пересоздаются (защита выхода, FR-LIM-5).
  - `pluginsExact:false` (v1/v2/обычные рецепты) — прежнее разреженное поведение без удалений.
- **`RegionSceneGuard`/`RegionSceneController`:** снимок базы захватывается в режиме `fullChains`
  (v3, `pluginsExact:true`), откат = точное применение снимка → плагины, добавленные сценой,
  удаляются, удалённые — возвращаются; `persist=false` гарантирует, что `.tracktionedit` не
  перезаписан (тест: sha/mtime до/после `--export-regions` со структурной сценой). Live-создание
  сцены (`Store current mix as scene`) пишет v3-снимок; старые v1/v2-сцены применяются разреженно
  (ленивая миграция: перезапись только явным `Store`).
- **Политика undo:** структурные шаги остаются undo-able (каждый — своя транзакция, как сейчас);
  переключение сцены = серия шагов (документировано в `RegionSceneController.h`); опционально —
  единая транзакция для явного «Apply scene»/`paste-to-group` (batch `setMixScenes`, P1-5).
  Сироты сцен и `removeMarker` — из P1-1.
- **Риски:** удаление/пересоздание внешнего VST при переключении региона во время воспроизведения
  (задержка message thread, ре-инициализация плагина, возможная потеря состояния при нестабильном
  state — уже известное ограничение); клипы с `clipId` после split (missing warning); рост сцен
  (base64 state на полную цепь). Митигация: сверка identity → только state/params, без пересоздания;
  не переключать/не мутировать при `isBusy`; тесты на повтор идемпотентности и отсутствие записи.
- **Тесты:** integration — `mix scenes v3: a full-chain scene inserts missing and removes extra
  plugins`, `mix scenes v3: switching between scenes restores chains and persists=false writes no
  project`, `mix scenes v3: rollback removes scene-added plugins (guard restore)`, `mix recipe v3:
  exact clip chains enforce the 5-plugin cap after removals`, `mix scenes v1/v2 stay sparse (no
  removals)`; unit — планнер/сверка с identity/ordinal/дублями built-in (новая чистая функция в
  `MixRecipe.h`/`MixRecipeApply`). **Оценка:** XL (можно резать P1-3a движок/сверка, P1-3b
  guard/controller/UI warnings). **Зависимости:** P1-2.

### P1-4. Bypass плагинов: персистентный per-plugin и временный per-track/глобальный

**(a) Per-plugin (в данных микса):**
- `te::Plugin::setEnabled(bool)`/`isEnabled()` — `enabled` как `CachedValue` в состоянии плагина
  (undo-able, переживает reopen). Добавить `enabled` в `PluginIdentity`/`BuiltinPluginInfo`/клип- и
  мастер-инфо (аддитивно, default true).
- `Session` API (message thread, одна undo-транзакция, `persist=false` уважается, равное значение —
  no-op): `setPluginEnabled(track, pluginIndex, bool, error, persist)` (external трека),
  `setBuiltinPluginEnabled(track, builtinIndex, ...)`, `setMasterPluginEnabled`/`setMasterBuiltinPluginEnabled`,
  `setClipPluginEnabled`/`setClipBuiltinPluginEnabled`. Если `canBeDisabled()==false` — понятная
  ошибка/no-op.
- Захват (сцены, P1-2) пишет `enabled:false`; фактическое применение (`MixRecipeApply`) —
  фаза 2 с `persist=false`, точный режим ставит `enabled` и для `true` (снимает старый bypass).
  v1/v2 сцены поле не трогают.

**(b) Временный мониторинговый bypass (A/B «что изменилось», НЕ микшер-данные):**
- `Session` transient API: `setMonitoringBypass(scope)` / `clearMonitoringBypass()` /
  `isMonitoringBypassActive()`. Scope: `trackFx(track)` (цепь трека + плагины его аудиоклипов),
  `trackInstrument(track)` (инструмент MIDI-трека), `masterFx` (мастер-цепь), `allFx` (все треки +
  инструменты + клипы + мастер). **Никогда** не выключает `rrsMonitorLimiter`/`LevelMeterPlugin`
  (защита выхода, FR-LIM-5).
- Реализация: запоминает прежние `enabled` и вызывает `setEnabled(false)` (с подавлением
  undo/записи); `clear` восстанавливает; `Session::save()` **сначала снимает** monitoring-bypass
  (чтобы состояние не утекло в проект при случайном сохранении); рендер/экспорт
  (`MainComponent` перед любым экспортом, `main.cpp` перед рендером) и закрытие сессии вызывают
  `clearMonitoringBypass()`; офлайн-рендер всегда идёт по состоянию микса (`enabled` из Edit), а не
  по мониторинговому режиму.
- Тесты integration: `bypass: per-plugin enabled round-trips through scene, undo and reopen`,
  `bypass: exact scene re-enables a disabled plugin; sparse scenes leave it`, `bypass: monitoring
  bypass restores enabled state, writes nothing and is lifted by save/render`, `bypass: monitoring
  bypass never disables the monitor limiter`. Unit: валидация `enabled` в v3/планнере.
  **Оценка:** L. **Зависимости:** P1-2, P1-3. **UI:** базовый bypass доставлен в P1 (`FxPanel`
  Bypass/Enable + BYP, `MixerPanel` B / FX BYP / баннер); расширенная индикация/P3-2 — см. §4.

### P1-5. Копирование/применение настроек плагинов и цепей между сценами/регионами (API)

- Чистый `src/studio/PluginSettingsTransfer.h` (+ unit): извлечение «настроек плагина» (builtin id +
  params; external vendor/name + state + enabled; `optional` не переносится) и «цепи» (builtin+
  external записи scope); перенос в целевой recipe:
  - single plugin: совпадение по типу (builtin id) / identity `(vendor,name)` (external); в целевом
    scope — замена params/state/enabled у соответствующей записи; нет совпадения/несовместимость →
    `skipped`/`incompatible` в отчёте (никогда молча);
  - chain: замена цепей выбранного scope в целевом recipe (для сцен — с `pluginsExact:true`,
    полная цепь); валидация результата строгим парсером до записи; пустой/битый результат → ошибка.
- `Session`: batch `setMixScenes(map<int,String>, error)` — одна undo-транзакция + аудит-файлы
  (закрывает долг «paste-to-group = N транзакций»); `applyPluginSettingsToScenes(sourceMarkerId,
  targets, selector, ...)` / `applyChainToScenes(...)`: читает исходную сцену/текущий микс, применяет
  чистый перенос к JSON целевых сцен, пишет batch-ом; целевые регионы без сцены → `skipped` с
  warning (не создаём неявно); живой сессии — при активном `sceneMode` вызывается
  `noteExternalStateChange()`; применение к живому треку (кросс-трек) — через существующие
  `Session::set*`/`MixRecipeApply` с `persist=false` + одна запись.
- Тесты unit: `plugin transfer: built-in params and external state copy by identity; mismatches are
  reported`, `plugin transfer: chain copy rewrites scene JSON and keeps v3 exact flag`; integration:
  `plugin transfer: apply settings to same-group scenes is one undo and survives switch`,
  `plugin transfer: missing/incompatible plugin warns without mutating`, `mix scenes: batch store
  is one undo transaction`. **Оценка:** M/L. **Зависимости:** P1-2, P1-3. **UI** — P3-3.

---

## 2b. Пакет Recorder reliability hotfix — prealloc delta + stopped-channel guard (**доставлено: merge `5bec73a`**)

> **Статус (2026-12-20): доставлено в `main` — merge `5bec73a`** (`merge: recorder hotfix —
> prealloc delta, tail reclaim, concert channel lock (FR-CAP-30/31)`; `--no-ff --signoff`), ветка
> `feat/recorder-hotfix` от `main` `2fa9068`: коммиты `d1a2588`
> (`recorder: reserve prealloc delta, release tail, lock concert channels (FR-CAP-30/31)`) + фикс
> `6de3bc3` (`recorder: lock undo/redo under concert lock, best-effort tail reclaim`). **Ревью:**
> дельта-ревью **`approve with comments`** на `6de3bc3` (блокеров/мажоров нет; Nit/Info +
> follow-up `setRoutingModel`/submix под lock). **Гейт 2 на `6de3bc3`:** Release **12/12**
> (`352.61 s`), ASan **12/12** (`401.86 s`) на 105 (первый ASan упал из-за устаревшего объекта
> `test_studio.cpp.o` со старым enum `Concert_ChannelLocked` — не дефект кода; после пересборки
> 12/12). Требования `STUDIO_SPEC.md` **1.20.0** (delivery note в changelog): **FR-CAP-30**
> (prealloc-рост выделяет только **дельту**; хвост освобождается при финализации/реклайме) и
> **FR-CAP-31** (остановка отдельного канала в концертном тейке запрещена lock'ом на время
> активного рекордера; контракт `cm` равных длин сохранён) — **delivered**. Новый ключ EN/RU
> (один): `Concert_ChannelLockedStatus` (`During a concert take every channel records until Stop;
> stopping one channel would trim the others.` / «Во время концертной записи все каналы пишутся
> до Stop; остановить отдельный канал нельзя - это обрежет остальные.»). **Dmg/установка новой
> сборки — DONE (devops, 2026-12-20):** dmg `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` —
> **14 936 030 B**, mtime **2026-12-20 21:52:15 MSK**, sha256
> `76a148dea11c65d4b5f7a8507d0388e5891178635c68c170d58bd477486686f3` (`hdiutil verify` exit 0
> VALID); бинарь `/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio` —
> **32 225 024 B**, mtime 2026-12-20 21:52:08, sha256
> `f1a698533bd114c16cc541a7b6516df92ea68172b73774ce98fd415fc918d05e` (= сборка = внутри dmg),
> `--version` 0.1.3, Info.plist 0.1.3, quarantine снят, том отмонтирован, **GUI не запускался** —
> **installed — awaiting owner acceptance**; сборка `scripts/local-macos-build.sh --jobs 4`:
> configure 7 s, build 7 s (48 шагов, инкрементально), tests skipped, ccache 509/1003 (50.75 %),
> cache 0.7/5.0 GB; rollback
> `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261220T185225Z/` —
> прежняя `061a89e` (бинарь `4ce12769…`, 32 224 704 B, mtime 2026-12-19 15:47:02; всего 12
> бэкапов, старые не тронуты). **Очередь:** приёмка владельцем → P2 → P4 → P5 → P0.5b → R →
> агент; фикс macOS-раннера — после концерта отдельной строкой; open follow-up'ы — отдельной
> строкой.

### Проблема/фикс 1 — prealloc delta (FR-CAP-30)

- **Факт (root cause):** `ConcertRecorder::reserveFileSpace` (`src/studio/ConcertRecording.cpp:305-340`)
  + growth path (`grown = reservedBytes + 300 s`, `:1207-1234`): на macOS `fcntl(F_PREALLOCATE)`
  + `F_PEOFPOSMODE` **добавляет `grown` поверх уже выделенного** (а не дельту) → 13 каналов за
  ~2 ч накопили ~**170 GiB** хвоста при ~13 GB данных; диск 330–390 MiB free (`LOW DISK`). Временный
  обход оператора: `chmod 400` на `.take/*.wav` (блокирует `reserveFileSpace` open O_RDWR; движок
  пишет через открытые fd) + удаление APFS-клонов; после Stop `finalize` освободил хвост (172 GiB).
  На Linux `fallocate(0, KEEP_SIZE, bytes)` не накапливает — **проверить и покрыть тестом**.
- **Фикс (реализовано `d1a2588`):** `reserveFileSpace(file, reservedBefore, deltaBytes)` —
  macOS `F_PREALLOCATE`+`F_PEOFPOSMODE`, `fst_length = delta` (ровно дельта), `F_ALLOCATEALL`
  вместо `F_ALLOCATECONTIG` (APFS мог вернуть 0 с частичным `fst_bytesalloc`); Linux
  `fallocate(FALLOC_FL_KEEP_SIZE, 0, reservedBefore + delta)` — идемпотентный total;
  `segment.reservedBytes` растёт только при успехе; Windows no-op. Планировщик роста
  (`concertguard::planPreallocStep`, `src/studio/ConcertGuards.h`): low-water `step/4`, top-up
  до `written + step` (5 мин) вместо `reserved += step` на 75 % (обгон 4/3).
  `reclaimFilePrealloc()` — всегда в `assembleChannel` (single rename/trim + multi-segment):
  `ftruncate(size)` хвост не освобождает, `ftruncate(size+1)`→`ftruncate(size)` освобождает (SHA
  не меняется; APFS/Linux; Windows no-op). **`6de3bc3`:** reclaim best-effort — сбой
  `open()/fstat()/первого ftruncate` только warning (канал остаётся `completed`, байты целы),
  fail-closed только если size остался `size+1`; комментарий `ConcertGuards.h` исправлен; nit'ы
  тестов (границы `maxTail == want`, `<= 900s*rate = 129 600 000 B`, `*13 <=
  bytesForSeconds(13,900)`, SHA с эталоном до prealloc/finalize, порог `size + 64 KiB`).
- **Замеры/тесты (`d1a2588`, `[прогон]`):** mac 2×60 s до finalize `size=14 504`,
  `allocated=8 658 944` → после `16 384`; Linux после `16 384`; рост mac `written=32 400 301`,
  `reserved=75 600 301`, `allocated=75 612 160` (Linux `75 603 968`); симуляция 2 ч: max хвост
  **15 мин/канал** (`129 600 000 B`), 13 каналов ≈ **1.569 GiB**. Unit: `concert prealloc
  planning reserves only the delta and keeps a bounded tail (FR-CAP-30)`, `concert finalize
  releases the preallocated tail on every channel (FR-CAP-30 / FR-FILE-08)`, `concert finalize
  releases preallocated tails on the multi-segment path (FR-CAP-30)`, `concert prealloc growth
  reserves only the delta on a real file (FR-CAP-30)`. Ручной reclaim существующих — только по
  явному указанию владельца.

### Проблема/фикс 2 — stopped-channel guard (FR-CAP-31)

- **Факт:** `finalize()` выравнивает все каналы по самому короткому (`minTotal`,
  `trimWavInPlace` in-place truncate; `ConcertRecording.cpp:2062-2100, 2240+`). Остановили 4 из 13
  каналов в 20:42–20:48 → официальная сессия `concert-19-12-2026` стала 13 WAV × 1:42:15 (срез
  `take.trimmed` 278 008 832 кадра = 1:36:32 с активных 9 каналов); полные активные каналы
  сохранены rescue-клонами APFS (3:18:43.94) и собраны в новую сессию `concert-19-12-2026-full`
  (10 каналов, verify ok).
- **Фикс (реализовано `d1a2588`):** lock на всё время активного `concertRecorder`
  (`beginConcertRecording`/Open → finalize), снимается после finalize;
  `Session::isConcertChannelLocked()`/`concertChannelLockedMessage()` (`src/studio/ConcertGuards.h`).
  Guard'ы: `setInputTrackModel` (diff по enabled/armed/role/hardwareInput, add/remove
  input/track, `track.inputHardware`/`armed`), `setTrackArmed(index,false)` (re-arm `true` —
  внутренний путь), `setTrackInputMapping`, `removeInput`, `removeUnusedInputs`,
  `removeAudioTrack`, `addAudioTrack`, `createTrackFromInput`, `convertTrackToMidi`,
  `updateRoutingSend(REC)`; `adoptConcertInputModel` в `begin` — внутренний bypass. Разрешены:
  transport Stop, trim, mute/solo, pan/gain, маркеры, MON/MAIN routing, переименование трека,
  model volume/pan, вообще история тейков. UI: `InputsTracksPanel` перечитывает/перестраивает
  модель и показывает локализованный статус; `MixerPanel`/`MainComponent` —
  `src/ui/SessionStatusText.h`. Новый ключ: `Concert_ChannelLockedStatus` (`During a concert
  take every channel records until Stop; stopping one channel would trim the others.`/«Во время
  концертной записи все каналы пишутся до Stop; остановить отдельный канал нельзя - это обрежет
  остальные.»). **Undo/redo под lock (`6de3bc3`):**
  `Session::undo()/redo()` → false + locked-ошибка (стек не тронут); `beginConcertRecording`
  после setup делает `clearUndoHistory()` + `beginNewTransaction()` (план не undoable; после
  finalize undo маркера не удаляет треки/маппинг); `MainComponent::undoEdit()/redoEdit()`
  показывают локализованный `Concert_ChannelLockedStatus`.
- **Тесты:** unit `concert guards: lock lifetime and channel-affecting model diffs (FR-CAP-31)`;
  integration `concert recording: the channel lock refuses stopping or remapping channels until
  finalize (FR-CAP-31)` — расширен `6de3bc3` до **108 assertions** (canUndo==false после begin,
  undo/redo false под lock, транспорт не остановлен, после finalize без потери треков/mapping);
  UI integration `Inputs/Tracks panel: a concert lock refusal restores the controls and reports
  the locked status` (29 assertions); новый unit `concert finalize keeps the channel when the
  prealloc tail cannot be reclaimed (best effort)` (read-only take → `completed`, SHA совпадает,
  warning `Could not open … left intact`); ручной регресс — `MANUAL_TEST_CONCERT_PREP.md` §6.
- **Локально/105 (`[прогон]`):** на `d1a2588` — Mac fast-set 3/3, `check_ui_ascii --i18n` OK,
  `add_test=12`; Linux 105 Release — unit 226 / 83 969, полный `ctest -C Release` 12/12
  (353.89 s). На **`6de3bc3`**: Mac fast-set 3/3; unit prealloc/guard 5 кейсов / 183 assertions;
  targeted integration channel-lock **108/108**, panel **29/29**; Linux Release — unit **227 /
  83 921**, channel-lock 108/108, panel 29/29, `--i18n` OK, `add_test=12`. **Гейт 2 на `6de3bc3`:**
  Release **12/12** (`352.61 s`), ASan **12/12** (`401.86 s`) (первый ASan — stale
  `test_studio.cpp.o` со старым enum `Concert_ChannelLocked`, не код; после пересборки 12/12).
- **Follow-up (не блокеры):** `setRoutingModel` (пресет матрицы) не блокируется (REC-ячейки
  матрицы — аудит, не движок записи; если REC станет функциональным — добавить diff-guard);
  `reclaimFilePrealloc` меняет размер `size→size+1→size` (APFS/Linux ок, SHA не страдает;
  Windows no-op); полный integration на Mac невозможен (CoreAudio headless) — новые тесты прошли
  на Linux 105.

### Приёмка и гейты

- Процесс общий: ревью `code-reviewer` (`approve` обязателен) → гейт 2 на Linux-боксе (Release
  + ASan `ctest` 12/12) → локальный fast-set → опциональный CI → мерж DCO → docs-обновление
  (`EPIC9_GAPS.md` §5.4y, `HANDOFF*`, `STUDIO_SPEC.md` delivery note/bump, `USAGE*`, `README.md`).
- **Очередь (2026-12-22):** ~~P2-1a automation core~~ (доставлено `f95bbd2`) → ~~P2-1c рецепт v4~~
  (доставлено `08f37c4`) → ~~P2-1b режимы/write-on-move~~ (доставлено `1fdc21e`) → 1d lane UI
  (доставлено `f52f156`; P2-1 1a–1d в `main`) → 1e приёмка (`MANUAL_TEST_P2.md`); **P2-2a core
  доставлено `a666dee`**, **2c рецепт v5 доставлено `56ca1ba`**, **2b write-on-move доставлено
  `8ea56b9`**, **2d plugin parameter UI доставлено `4735bd4`** → **2e** docs (этот пакет); приёмка
  владельцем установленной сборки `f52f156` (`51fd6e04…`/dmg `3335bcd6…`, devops 2026-12-21) —
  pending (новая dmg — по решению владельца после 2d/2e) → P4 → P5 → P0.5b → пакет R →
  агент; фикс macOS-раннера — после концерта отдельной строкой; кандидаты на доп. очистку
  (`concert-19-12-2026`, `lissa-day-041226`, `rap-*`) — по решению владельца.

---

## 3. Пакет P2 — автоматизация (базовый план)

> **Статус (2026-12-24): P2-1e verification — доставлено merge `fdf16e6`** (ветка
> `feat/p2-1e-verification` от `main` `762f4da`: `e9672f3` + фикс `2c9a180`; только
> `tests/test_integration.cpp`, +655; ревью `approve with comments` на `e9672f3`, миноры m1–m4
> закрыты `2c9a180`; ASan-гейт на `2c9a180` (105, инкрементально) `ctest` 12/12 `521.51 s`,
> targeted ASan `automation:*` 42/42 (2 272); Release unit **271 / 193 303**, новые P2-1e **5/5
> (262 assertions)**, `automation:*` **42/42 (2 273)**, регресс 80/80 (7 497)). **P2-1 (1a–1e)
> полностью доставлен в коде; ручная приёмка P2 на установленной `f52f156` — pending у
> владельца.** Ранее (2026-12-22): P2-2d plugin parameter UI — доставлено merge `4735bd4`** (ветка
> `feat/p2-2d-plugin-ui` от `main` `e5ec6f4` (UX-спека `docs/UX_AUTOMATION.md`): `added2b` +
> `a727faf` + `e9cd17a` + `e9184eb` → merge `4735bd4` (`--no-ff --signoff`); ревью 1-й раунд
> `changes requested` на `a727faf` (блокер B1 — отказ `beginPluginAutomationWrite` в FX-строке
> проваливался в static/ломал `Automation pass`; мажор M1 — порог `AUTO` 62 px vs канон 54;
> миноры) → фикс `e9cd17a` → дельта `approve with comments` (B1/M1 закрыты; миноры в follow-up) →
> гейт ASan выявил over-constrained тест B1 (`flushPluginStateToValueTree` добавляет пустое
> undo-действие — pre-existing) → фикс теста `e9184eb` → гейт 2 на `e9184eb` (Linux-105): Release
> 12/12 `387.21 s` + ASan 12/12 `448.98 s` (ASan-сборка полная 1309 s; Release build 146 s);
> unit **245 / 185 437**, `automation:*` 37/37 (2 032), `fx panel*` 2/2 (174), `automation fx
> picker:*` 1/1 (41), `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix
> scenes*,clipEdits:*` 40/40 (1831), `plugin transfer*` 13/13 (462); Mac fast-set 3/3, `--i18n` OK,
> `add_test=12`; 19 файлов (новые `src/studio/PluginAutomationTarget.h`, `src/ui/AutomationFxPicker.h`);
> FX-чип `FX ▾` + поповер, plugin-лейн (normalized 0..1, 2-строк. gutter, readout с кэшем),
> master-plugin — кривые/точки можно, режим disabled + `Auto_MasterPluginNoWrite`, `WR` нет;
> builtin `ParamRow` 54 px + `AUTO`/`WR` + write-on-move drag (B1 — отказ не проваливается в static);
> external `[Editor][Automation]` (редактор hide, не destroy) + строки 28 px; микшер `AUTO` min
> 24 px / скрыт < 54 px (`autoBadgeMinStripWidth=54`); 10 новых ключей #40–#49 (всего 49 `Auto_*`).
> Установленная `f52f156` не менялась — P2-2 (2a–2d) в неё не входит; новая dmg — по решению
> владельца (после 2d/2e); 2e — этот docs-пакет. **Ранее (2026-12-22): P2-2b plugin parameter
> write-on-move — доставлено merge `8ea56b9`**
> (ветка `feat/p2-2b-plugin-write` от `main` `374a057`: `c355aee` (`feat(studio): plugin parameter
> write-on-move (P2-2b, FR-AUT-8)`) → merge `8ea56b9` (`--no-ff --signoff`); ревью `approve with
> comments` на `c355aee` (блокеров/мажоров нет; миноры в follow-up); гейт 2 на `c355aee`
> (Linux-105): Release 12/12 `385.04 s` (build 132 s) + ASan 12/12 `444.56 s` (configure→build
> ~1046 s; первичный локальный ssh оборвался по 900-секундному лимиту инструмента во время
> ASan-сборки, удалённый процесс продолжился, лог `ctest` подтвердил 12/12, exit 0 — не падение
> гейта); unit 244 / 184 132, `automation:*` 33/33 (1741), `mix recipe v5:*` 5/5 (368), `mix
> recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `plugin transfer*`
> 13/13 (462); Mac fast-set 3/3, `--i18n` OK, `add_test=12`): Session API
> `begin/update/endPluginAutomationWrite(target, error[, persist])` (значения normalised 0..1),
> `isPluginParameterAutomationRecording`, `getPluginParameterAutomationValue`; `AutomationWritePass`
> расширен plugin-целью, пасс = одна undo `Automation pass`, один save, пустой пасс — без
> undo/save, `persist=false` — без записи; запись через движок (`parameterChangeGestureBegin/End`
> + `setParameter(pluginparam::normalisedToNative(valueRange, v), sendNotification)`, flush
> 10 Hz); NaN/±Inf и выход за 0..1 — отказ с EN-ошибкой (не clamp). Трек-плагин делит
> `Track::automationMode` с volume/pan; `read`/не-playing/`isRecording`/`isRendering` — отказ;
> смена режима точки не удаляет; **master plugin write запрещён** (`Master plugin parameters do
> not support write-on-move.`), master-кривые read/recipe без write. Touch/write — punch-out на
> gesture end (`write→latch` движком); latch — пасс до stop; plugin-carrying play-start punch-in
> в `beginAutomationPassForPlayStart`; offline-render resume; `!edit->isRendering()` в
> finish-таймере и guard'ах begin/update. Refusals: master/clip (`clipIndex>=0`)/instrument/
> protected/inactive/missing/no param, второй target при открытом пассе, volume/pan↔plugin пасс
> взаимоисключение, mutation API (`set/clearPluginParameterAutomation`, point CRUD) при открытом
> пассе; **linked-pair member plugin write разрешён** (pair-API только volume/pan; отдельный
> тест), volume/pan pair-refusal сохранён. 4 новых integration-кейса (33 `automation:*` всего;
> старые тесты не изменены — 0 удалённых строк). Установленная `f52f156` не менялась — P2-2b в
> неё не входит; новая dmg — по решению; 2b/2d доставлены (`8ea56b9`/`4735bd4`, см. выше), 2e — этот docs-пакет.
> **Ранее (2026-12-22): P2-2c recipe v5 (`pluginAutomation[]`) — доставлено merge `56ca1ba`**
> (ветка `feat/p2-2c-recipe-v5` от `main` `11fed4f` (код-база `a666dee`): `985aac9` + фикс
> `1fdba0d`; 1-й раунд ревью `approve with comments` на `985aac9` (блокеров нет; 2 мажора — M1
> контракт/тест deferred `paramId` планового external, M2 keep-set для skipped-optional в
> `pluginsExact` — + миноры) → дельта-ревью `approve with comments` на `1fdba0d` (блокеров/
> мажоров нет; M1/M2 закрыты, миноры в follow-up); гейт 2 на `1fdba0d` (Linux-105): Release
> 12/12 `381.80 s` + ASan 12/12 `438.99 s`; unit 244 / 184 132, `mix recipe v5:*` 5/5 (368),
> `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `automation:*`
> 29/29 (1451), `plugin transfer*` 13/13 (462); Mac fast-set 3/3, `--i18n` OK, `add_test=12`):
> `MixRecipe` v5 — `pluginAutomation[]` (корень и сцены; `scope` track/bus/master; builtin или
> external identity ровно одна ветка; `paramId`; `points` обязателен, пустой = clear; `value`
> normalized 0..1, `curve` −1..1; лимиты 10 000 точек / 1000 entries; `optional` default false;
> `version < 5` → `requires version 5`, версия 6 → `expected 1 .. 5`), минимальный writer (v1–v4
> байт-в-байт), capture, apply (phase 1 + keep-set `pluginsExact` + отложенная проверка
> планового external `paramId` при `writesSuppressed` до успеха; missing optional → warning+skip,
> required → ошибка; protected/instrument/clip → ошибка; phase 2 `persist=false`, `sameCurve`-skip
> только при `pluginsExact`, sparse-повтор — форма-рекорд), сцены v5, `--apply-mix`/`MixFileModel`
> v1..v5. Установленная `f52f156` не менялась — P2-2c в неё не входит; новая dmg — после 2b–2d /
> по решению; 2b доставлен `8ea56b9`, 2d — `4735bd4`, 2e — docs-пакет (см. выше).
> **Ранее (2026-12-21): P2-2a plugin parameter automation core — доставлено merge `a666dee`**
> (ветка `feat/p2-2a-plugin-automation-core` от `main` `becd934`: `0ee88b9` + test fixes
> `dcb3063`/`2b07f75` — UAF только в тесте, не прод-код; ревью `approve with comments` на
> `0ee88b9` — блокеров/мажоров нет; гейт 2 на `2b07f75`: Release 12/12 `375.97 s` + ASan 12/12
> `434.23 s`; ASan-прогоны `0ee88b9`/`dcb3063` падали на UAF в тесте — не прод-код):
> `PluginParameterMap.h` (normalized↔native через `NormalisableRange`, `validatePoints`, лимит
> 10 000 точек), `PluginParameterTarget`/`PluginParameterInfo`, листинг builtin/external
> эффектов на треках (вкл. return/bus) и мастере (inactive/дубли пропускаются; защищённые
> `VolumeAndPan`/`LevelMeter`/`rrsMonitorLimiter`/`rrsLoudnessMeter`, инструменты и clip-плагины
> исключены), `get/set/clearPluginParameterAutomation` (normalized 0..1; undo `Plugin parameter
> automation`/`Clear plugin parameter automation`; `persist=false`; `bypass=false`;
> `updateToFollowCurve`; `restartPlayback`; save), point CRUD через plugin-kind
> `AutomationCurveTarget`, static guards (`setPluginParameterValue`, `ExternalPluginParameterUndoAction`),
> orphan-тесты, render ≥ 1 дБ RMS (~8.5/8.5/9.54 dB), state+curve/reopen/relocation. **Scope v1:**
> эффекты на треках/bus/мастере; clip-плагины и инструменты вне v1. Тесты: unit 243 / 183 904,
> `automation:*` 29/29 (1450), регресс 100/100 (4846), Mac fast-set 3/3, `--i18n` OK,
> `add_test=12`. Установленная `f52f156` не менялась — awaiting owner acceptance; новая dmg —
> после 2b–2d / по решению.
> **Ранее — P2-1d lane UI доставлено merge `f52f156`** (ветка
> `feat/p2-1d-lane-ui` от `main` `689e42c`: `ef80e71` + фикс `553e40c`; дельта-ревью
> `approve with comments` на `553e40c` — M1/M2 закрыты, engine-parity 75 assertions; гейт 2 на
> `553e40c`: Release 12/12 `370.91 s` + ASan 12/12 `427.92 s`; гейт на `ef80e71` до фикса:
> ASan 11/12 — флейк `playback_selftest`, на `553e40c` прошёл — не канон): `AutomationLaneLayout.h`
> (64 px лейн под выбранным треком + master-лейн внизу, gutter 112 px, hit 9 px, Bézier 8 px,
> регресс геометрии без лейнов), `AutomationSnap.h` (`off/0.1/0.25/1 s`, сетка от 0, Alt),
> `AutomationLaneModel.h` (настройки `ui.automationLaneOpen`/`ui.automationMasterLaneOpen`/
> `ui.automationParam`/`ui.automationMasterParam`/`ui.automationSnap`), Session point API
> (`AutomationCurveTarget`, `add/move/setCurve/delete/clear/getAutomationPoints`,
> `hasAutomationTarget`, `getIgnoredOrphanAutomationCount()`, `getAutomationPassStartSeconds()`),
> `MainComponent` (открытие/закрытие `AUTO`/`×`, добавление/drag/удаление/Bézier/Linear/Clear,
> Vol/Pan/режимы, live-пасс WR, orphan hint, `EditActionLock` 6→7 `"automation"`, busy scrim,
> `isRecording()` guard, pair-лейн через pair API без селектора режима/live), бейджи `AUTO`/`WR`,
> **39 ключей `Auto_*`** (4 из 1b + 35 новых). Тесты: unit 241 / 183 835, `automation:*` 24/24
> (1006), регресс 75/75 (2702), Mac fast-set 3/3, `--i18n` OK, `add_test=12`; полный гейт 2/ASan
> на `553e40c` — идёт. Фикс `553e40c` (ревью): M1 — engine Bézier parity (`curve*2` в `bezierPoint`,
> parity-тест 75 assertions), M2 — `mixer_layout::layoutTrackFxRow` (резерв B/FX, `AUTO` скрыт при
> <16 px, unit 38/46/50/60/70/100), minors (кэш `AutomationCacheKey`, `pointAt`/без копии вектора,
> один `AUTO→WR` бейдж, bounds после undo/redo, no-op `move`/`setCurve`, readout reset,
> `nextIndexAfter >=`). Ручная приёмка — `MANUAL_TEST_P2.md` `[1d]`.
> **Ранее — P2-1b modes/write-on-move доставлено merge `1fdc21e`** (ветка
> `feat/p2-1b-modes-write` от `main` `03f9712`: `110f773` + фикс `5e77759`; дельта-ревью
> `approve with comments` на `5e77759` — M1/M2 закрыты; гейт 2 на `5e77759`: Release 12/12
> `371.60 s` + ASan 12/12 `421.95 s`): режимы `read/touch/latch/write` per-track
> (`AutomationModes.h`, persist в Edit, одна undo `Automation mode`), write-on-move
> (`begin/update/endAutomationWrite`, один пасс = одна undo `Automation pass`, dirty по открытым
> действиям, touch/write punch-out, latch до stop, `write→latch` для мастера только если реально
> писал, offline render resume, `isRecording()` guard, отказ участнику пары), обобщённые
> offset-жесты (track pan / master volume/pan, одна undo), mixture write/trim/offset + WR-бейдж
> (`Auto_BadgeWrite`), ключи `Auto_NotPlayingHint`/`Auto_WriteFailed`/`Auto_PassRecorded`. Тесты:
> unit 233 / 84 450, `automation:*` 20/20 (737), регресс 47/47 (2454)/13/13 (553), Mac fast-set
> 3/3, `--i18n` OK, `add_test=12`; гейт на `110f773` до фикса `366.91 s`/`421.01 s` — не канон.
> **Ранее — P2-1c recipe v4 доставлено merge `08f37c4`** (ветка
> `feat/p2-1c-recipe-v4` от `main` `f7e73a7`: `85f0e63`; ревью `approve with comments`; гейт 2 на
> `85f0e63`: Release 12/12 `363.30 s` + ASan 12/12 `415.24 s`): `MixRecipe` v4
> (`panAutomation[]`, `masterAutomation`, `pairAutomation[]` по `pairId`; v4-поля отвергаются в
> `<4`; минимальный writer v1–v3 байт-в-байт; дубли `automation[]`/`panAutomation[]`/
> `pairAutomation[]` запрещены — ужесточение `automation[]` и для v1–v3; захват пары — один раз
> в `pairAutomation[]`, участники не дублируются; конфликт member `automation[]` + pair
> `volume` — ошибка; `panAutomation` участника пары — всегда ошибка; unknown `pairId`:
> `optional:true` → warning/skip, иначе ошибка; `Outcome` счётчики; cheap P2-1a fixes —
> pair-offset no-op, дубли, reopen `masterMuted` fail-closed). Тесты: unit 231 / 84 201
> (`mix recipe v4` 185 assertions), `mix recipe v4:*` 2/2 (196), `automation:*` 12/12 (472),
> регресс passed; Mac fast-set 3/3, `--i18n` OK, `add_test=12`.
> **Ранее — P2-1a automation core доставлено merge `f95bbd2`** (ветка
> `feat/p2-1a-automation-core` от `main` `2c21da3`: `8e5cad0` + фикс `b8fd611`; дельта-ревью
> `approve with comments` на `b8fd611` — блокеров/мажоров нет, minor follow-ups; гейт 2 на
> `b8fd611`: Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`; локально unit 230 / 84 016,
> integration `automation:*` 10/10 (422), регресс 59/59 / 67/67, Mac fast-set 3/3, `--i18n` OK,
> `add_test=12`). Декомпозиция P2-1: **1a** — core API/модель (**delivered**): track volume/pan,
> master volume/pan, linked-pair одна кривая, конвертер `src/studio/AutomationMap.h`, master mute
> wins (master-chain `MonitorLimiterPlugin` zeroing; FR-LIM-5 note), orphan-curve warning, static
> setter guards, undo/redo fix; тесты — unit 230 / 84 016, integration `automation:*` 10/10 (422),
> регресс 59/59 / 67/67. **Dmg/install — DONE (devops, 2026-12-21), installed — awaiting owner acceptance:** установлена сборка `f52f156` (P2 1a–1d + всё ранее) — dmg
> `3335bcd6…` 15 024 934 B (mtime 2026-12-21 18:37:34 MSK, verify VALID), бинарь `51fd6e04…`
> 32 420 704 B (`--version` 0.1.3, GUI не запускался) — installed — awaiting owner acceptance;
> rollback `…20261221T151534Z/` = прежняя `5bec73a`. ****1c — рецепт v4** (`panAutomation[]`, `masterAutomation`,
> `pairAutomation[]`, pair по `pairId`; конфликт legacy-пары и дубли — 1c); **1b — режимы +
> write-on-move** (решение: режим **per-track** — `Track::automationMode`, volume и pan трека
> делят один, у мастера свой; FR-AUT-3 уточнён в спеке); **1d — lane UI** (лейн 64 px, master-лейн,
> snap `ui.automationSnap` off/0.1/0.25/1 s, все 39 ключей `Auto_*` в коде (4 — 1b, 35 — 1d);
> UX-спека `UX_AUTOMATION.md`, чек-лист `MANUAL_TEST_P2.md`); **1e** — верификация/приёмка.
> **P2-2** (plugin-параметры) — вне P2-1. Очередь: ~~1a~~ (`f95bbd2`) → ~~1c~~ (`08f37c4`) →
> ~~1b~~ (`1fdc21e`) → ~~1d~~ (`f52f156`) — **P2-1 (1a–1d) в `main`** → **1e** (добор тестов/
> верификация/приёмка P2, `MANUAL_TEST_P2.md`); **P2-2:** ~~2a~~ (`a666dee`) → ~~2c~~ (`56ca1ba`,
> рецепт v5) → ~~2b~~ (`8ea56b9`, write-on-move) → ~~2d~~ (`4735bd4`, plugin parameter UI) → **2e**
> docs (этот пакет) → P2-1e → P4 → P5 → P0.5b → R → агент (owner decision 2026-12-22: гейт =
> инкрементальная ASan-сборка + полный `ctest` 12/12 на Linux-105, Release-сборки сейчас не
> обязательны, Mac fast-set опционален; см. `DEVELOPMENT.md` §1).
> **Dmg/install из `main` `f52f156` (P2 1a–1d) — DONE (devops, 2026-12-21), installed — awaiting
> owner acceptance**; новая dmg — после 2d / по решению. Факты/ревью/тесты/follow-up'ы — `EPIC9_GAPS.md` §5.4z–§5.4z4, `STUDIO_SPEC.md`
> §3.9/§3.12.

> **Обновление 2026-12-27 — P2-1d UX fix + pair-трим (merge `8b836d4`, FR-AUT-6 / FR-MX-4
> partial):** исправлены баги владельца на 0.1.5 — пустая lane показывает пунктирную baseline
> текущего уровня + pill; снап значения (volume 0.5/0.1 дБ, pan 0.05/0.01, normalized
> 0.01/0.001), магнит к baseline ±2 px, `Alt` отключает, `Shift`-драг ×0.1, hover-readout;
> ручка Безье снова берётся мышью (`hitTestCurveBand`, `decideCurveBandMouseDown`, приоритет
> точка → ручка → полоса; 1 точка — без ручки); Read+play фейдер/pan/колесо участника
> linked-pair с кривой тримит кривую пары (in-place от базы, одна undo `Offset pair
> volume|pan automation`, один save); без кривой — static; pair write-on-move/mode/стрип —
> follow-up FR-MX-4. Ревью дельта `approve`; ASan `ctest` 12/12 `612.06 s`, unit 318 / 278 962,
> `automation:*` 44/44 (2423); ручная приёмка — `MANUAL_TEST_P2.md` §3d `[2-1d]` (pending);
> докам: `EPIC9_GAPS.md` §5.4z12, `UX_AUTOMATION.md` §8.2. Нужна сборка 0.1.6.
>
- **P2-1 (FR-AUT-1/3/4/5/6/7):** pan-кривая треков, volume/pan мастер-а, linked-pair одна кривая;
  режимы `read/touch/latch/write` (`AutomationMode` движка; **решение 2026-12-21 — per-track**:
  `Track::automationMode`, volume и pan делят один режим, у мастера свой); write-on-move через
  `AutomationRecordManager`; GUI-лейн под треком (добавить/сдвинуть/удалить точку, Bézier, zoom/snap
  из R3, не ломает вертикальный скролл/высоту лейнов); рецепт **v4** (**P2-1c**: `panAutomation[]`,
  `masterAutomation[]`, `pairAutomation[]`, pair по `pairId`; v1/v2 не ломаются); undo — одна
  транзакция на пасс/точку; persistence — только в Edit (FR-AUT-7).
- **P2-2 (фаза 2, FR-AUT-8/R5):** автоматизация параметров плагинов (после P1: плагины/сцены/bypass
  стабильны; только движковые `AutomatableParameter`/`AutomationCurve`, без своего DSP).
  Декомпозиция: **2a** — core API (доставлено `a666dee`: effects на треках/bus/мастере,
  `PluginParameterMap.h`, `get/set/clearPluginParameterAutomation`, plugin-kind point CRUD,
  static guards; clip-плагины/инструменты вне v1) → **2c** рецепт v5 (доставлено `56ca1ba`:
  `pluginAutomation[]` — scope track/bus/master, builtin/external identity, лимиты 10 000 точек/
  1000 entries, минимальный writer v1–v4 байт-в-байт, keep-set/deferred-проверка, сцены v5,
  `--apply-mix`/`MixFileModel` v1..v5) → **2b** write-on-move plugin-параметров (доставлено
  `8ea56b9`: `begin/update/endPluginAutomationWrite`, `isPluginParameterAutomationRecording`,
  `getPluginParameterAutomationValue`; пасс = одна undo `Automation pass` + один save, пустой пасс
  — без undo/save, `persist=false` — без записи; запись через движок gesture begin/end +
  `setParameter`, flush 10 Hz; NaN/±Inf/вне 0..1 — отказ; трек-плагин делит
  `Track::automationMode`; master plugin write запрещён; touch/write punch-out, latch до stop,
  play-start punch-in; refusals master/clip/instrument/protected/inactive/missing/no param,
  второй target, volume/pan↔plugin, mutation API при пассе; linked-pair member plugin write
  разрешён) → **2d** plugin parameter UI (доставлено `4735bd4`: FX-чип `FX ▾` + поповер, plugin-лейн,
  master-plugin без write, `ParamRow` `AUTO`/`WR` + write-on-move drag, external `Editor`/`Automation`,
  микшер `AUTO` 24/54, 10 ключей #40–#49) → **2e** docs (этот пакет) → P2-1e верификация/приёмка.
- Тесты в существующих бинарях (unit: конвертер pan, round-trip; integration: «рендер с
  автоматизацией отличается ≥1 дБ RMS», undo-пасс, reopen); designer — лейн/режимы; docs-writer —
  `USAGE*`, спека. **Оценка:** XL (резать на подпакеты). **Зависимости:** P1-2 (v3 поля), P3-1 (не
  обязательно для P2-1).

## 4. Пакет P3 — UI/UX: шины/мастер/`mix.json` + UI новых требований

> **Статус (2026-12-19): P3 доставлен полностью — base `4bc00dc` + остаток P3-3/P3-4 UI merge
> `76cbf02`** (ветка `feat/p3-3-p3-4-ui`: `14d4f7c` + фикс `0f4b37d`).
> - **P3-1** (шины/посылы/return + transient bus-listen), **P3-2** (мастер-цепь, лимит 16, live
>   LUFS-I/S/TP/LRA + GR, источник Master в FxPanel), **P3-3 часть** (`mix.json` Save/Load в GUI)
>   и **P3-4 pure** (`SceneBadgeModel` + EN/RU-ключи) — merge `4bc00dc` (`130fc1c`, `423cf1f`,
>   `0badcc9`, `16525ab`, `793dca8`, `edfc364`); ревью `approve with comments` на `edfc364`, гейт 2
>   Release 12/12 (`331.69 s`) + ASan 12/12 (`380.10 s`); локально unit 214 / 82 434, targeted
>   integration 88/88 (3724); детали — `EPIC9_GAPS.md` §5.4u.
> - **P3-3/P3-4 UI** — **delivered** merge `76cbf02` (`merge: P3 remainder — FX copy/paste settings
>   and chains, apply to group/regions, scene badges and warnings`): Copy/Paste settings/chain в FX
>   (2-я строка, зона 124 px, отдельная кнопка **`To track...`** + меню/пикер вместо шеврона `▾`);
>   меню региона Apply to same group/selected regions с диалогом/отчётом/одной undo (источник —
>   текущий микс; диалоги/пикеры — модальные top-level `juce::DialogWindow`); бейджи сцены в цепи
>   FX через `SceneBadgeModel` (`addedWhileSceneActive` через `hasUnsavedSceneEdits()` + fallback
>   base-сравнение), предупреждения apply в статус, restored-бейдж `Marker_ScenesRestoredBadge`.
>   Ревью: 1-й раунд `changes requested` (**B1** wrong-scope Clip/Master paste, **M1–M8**) → фикс
>   `0f4b37d` → дельта-ревью **`approve with comments`** на `0f4b37d`. **Гейт 2 на `0f4b37d`:**
>   Release **12/12** (`334.23 s`), ASan **12/12** (`384.92 s`) на 105. Локально: fast-set **3/3**,
>   unit **216 / 82 768**, targeted integration **28/28 (1053)** на Mac, `check_ui_ascii.py src
>   --i18n` OK, `add_test`=12 (+4 integration, 3 обновлены); ревьюер: unit 216 / 82 768, **8 новых
>   ключей EN/RU**, **6 удалено**. UX-спека — `UX_FX_WINDOW.md` §8 (синхронизирована с кодом);
>   статусы — `EPIC9_GAPS.md` §5.4v; чек-лист — `MANUAL_TEST_C4.md` §3a. **Follow-up'ы (не
>   блокеры, открыты):** M-A пустая цепь-очистка (Major) и др. — `EPIC9_GAPS.md` §5.4v,
>   `HANDOFF_MIX_MASTERING.md` §7.13. **Вне пакета P3:** track reorder / clip drag — позже.
> - **Следующий пакет — `concert-prep`** (§4.5) — **доставлен** merge `4f71621` (гейт 2 на
>   `2caa5d0` Release 12/12 `341.26 s` + ASan 12/12 `390.72 s`); P3/concert-prep dmg/install —
>   **выполнено devops (2026-12-19):** установлено, `installed — awaiting owner acceptance`.
>   Дизайн ниже — проектный план.

- **P3-1 (базовый):** A3/(c) посылы/шины/return в микшере (send UI, «слушать шину», `returnGainDb`/
  плагины шины); A4/FR-MM-8/9 мастер-секция: GUI мастер-цепи (builtin+external, вставка/удаление/
  открытие, перед монитор-лимитером), живой LUFS-I/short-term/LRA/TP метр (`te::LoudnessMeter` из
  P4) на мастер-стрипе; A5 Export/Import `mix.json` в GUI (writer/reader + `MixRecipeApply`, ошибки
  парсера как в CLI, без мутаций); долги C1–C3 UI (`missing→available` polling, `removeCueMix`
  release, undo/redo редактора, мелочи FX-панели); designer + docs-writer.
- **P3-2 (req 6 UI):** тумблер bypass на каждый плагин (в списке цепи FX-окна: трек/clip, шины,
  мастер), кнопка bypass трека на стрипе, глобальный тумблер «Bypass FX (monitor)» в тулбаре с явной
  индикацией (баннер/бейдж «MONITOR BYPASS — не в рендере»); пер-инструментальный bypass; состояние
  `enabled:false` визуально (приглушённая строка/иконка), undo для персистентного тумблера;
  мониторинговый bypass снимается перед экспортом (сообщение); `UX_FX_WINDOW.md` §расширить
  (designer). Зависит от P1-4. **Частично доставлено в P1 (`e12d9f2`):** `FxPanel` Bypass/Enable +
  BYP-бейдж, `MixerPanel` B на трек / FX BYP / баннер «MONITOR BYPASS - not in render», tooltips
  EN/RU; остальное (расширенная индикация, пер-инструмент и пр.) — P3-2.
- **P3-3 (req 5 UI):** действия в FX-окне `Copy settings` / `Paste settings` / `Copy chain` /
  `Paste chain`; в меню региона: `Apply plugin settings to same group…`, `Apply chain to selected
  regions…` (диалог с чекбоксами регионов, предпросмотр/отчёт skipped/incompatible, одна
  undo-транзакция); кросс-трек вставка через пикер трека; отчёт об ошибках; designer + docs-writer.
  Зависит от P1-5.
- **P3-4 (req 4 UI):** индикация «плагины посценно»: в цепи FX-окна бейдж/иконка «added by this
  scene / will be removed on switch», «only in another scene», «missing in scene», предупреждения
  `MixRecipeApply` (capacity skip, missing clip/plugin) доходят до статуса; активная сцена/база в
  Markup (уже есть бейдж) + индикатор восстановленного режима. Зависит от P1-3; designer.
- Тесты: GUI-визуал — manual (`MANUAL_TEST_C4.md`/`MANUAL_TEST_FX_WINDOWS.md`), чистая логика
  (badges, enablement, transfer reports, bulk selection) — unit в существующих бинарях; `ui_ascii`.
  **Оценка:** XL (резать P3-1a/b, P3-2, P3-3, P3-4). **Зависимости:** P1-2…P1-5, P0-1/P0-2.

## 4.5 Пакет concert-prep — Open (подготовка сессии без старта), фейдеры 0.1 дБ, моно-VU (**доставлено: merge `4f71621`**)

> **Статус (2026-12-19, вечер): доставлено в `main` — merge `4f71621`** (`merge: concert-prep —
> concert session Open, 0.1 dB faders, mono input meters`; `--no-ff --signoff`), ветка
> `feat/concert-prep` от `main` `76cbf02` (P3 полностью закрыт): коммиты **`d390741`**
> (`feat(ui): concert Open, 0.1 dB faders and mono meter (concert-prep)`) + фикс **`2caa5d0`**
> (`fix(studio): keep prepared Open session on device loss; wheel/save edge cases`). Ревью:
> `approve with comments` на `d390741` → фикс-раунд (Major `deviceLost` на idle-подготовленной
> сессии + 2 minor) → **`approve` на `2caa5d0`**. **Гейт 2 на `2caa5d0`:** Release **12/12**
> (`341.26 s`), ASan **12/12** (`390.72 s`) на 105. Локально: автор — fast-set **3/3**, unit
> **219 / 83 231**, integration `concert Open*,concert recording*` **8/172**, `check_ui_ascii.py
> src --i18n` OK, `add_test=12` (на `d390741` unit 219 / 83 191, `concert Open*` 2/46); ревьюер —
> integration `concert Open*` **4/4 (76 assertions)**. Требования `STUDIO_SPEC.md` 1.18.0:
> **FR-CAP-28** (Open), **FR-MX-9** (фейдеры), **FR-MET-1** (моно-VU; дефект закрыт) —
> **delivered**. **Dmg/установка — выполнено devops (2026-12-19):** Release
> `scripts/local-macos-build.sh --jobs 4` (configure 9 s, build 241 s, ccache 411/784 = 52.42 %);
> dmg `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **14 921 825 B**, mtime 2026-12-19 14:14:51
> MSK, sha256 `da877660a0e0d42f71184b6856a5e160d5c88b2c0462c118abd4e1a7aa3e7220` (`hdiutil verify`
> VALID); бинарь `1538df7d525bd26e2eab4cfbe564fe7724aecb4f1ea1d1bc0e1420eed4759e91` (32 201 984 B),
> `--version` 0.1.3; установлено — **installed — awaiting owner acceptance** (GUI не запускался);
> rollback `Applications-raw-radio-studio.app.20261219T111459Z/` (фактический бинарь `6d22210f…`,
> расхождение с ранее задокументированной `9ba8bdde…`). Ручной чек-лист —
> [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md). Концерт
> `~/concerts/concert-2026-12-12` и его `studio/` не трогать.

### P3.6-1. Open — подготовка сессии без старта записи (FR-CAP-28)

- **UX:** диалог **«Record a concert session»** — кнопки **`[Open] [Record] [Cancel]`**
  (`ConcertDialogAction { openOnly, recordNow }`); `Open` (`Concert_OpenButton`: EN `Open`, RU
  `Открыть`; тултип `Concert_OpenTip` — `Prepare the session, channels and files without starting
  the recording; press Record to start` / RU «Подготовить сессию, каналы и файлы без старта
  записи; запись начнётся по кнопке Record»). Enabled по тем же условиям валидности/места на
  диске, что и `Record`. `Enter` = Record, `Esc` = Cancel (в `TextEditor` клавиши может
  перехватить сам редактор — ручная проверка / открытый minor).
- **Поведение:** Open выполняет **ту же подготовку**, что и Record —
  `Session::beginConcertRecording(request)`: каталог `<назначение>/<slug>/`, `record.json` v3
  (`ConcertRecorder::begin()`), `audiofiles/`, `journal.jsonl`, `studio/session.tracktionedit`,
  `studio/notes.json`, треки-каналы с ролями (mono, input mapping, арм, консоль-мониторинг,
  24 бит/48 кГц, namer, output safety) — затем ждёт `isConcertRecordingReady()` (150 × 200 мс), но
  **НЕ вызывает `session.record()`**. Статус — ключ `Main_ConcertSessionOpened`: EN `Concert
  session ready: {n} channel(s). Press Record to start.`, RU «Концертная сессия готова:
  каналов - {n}. Нажмите Record для старта.»; панели Inputs/Tracks и HUD обновляются.
- **Старт записи:** только по явной команде — транспортной кнопкой **Record** (`session.record()`,
  существующий concert-путь); обработчик транспорта для концертной сессии выставляет
  `concertTakeStartedMs` и статус `Main_RecordingConcert` (`Recording concert session: {n}
  channels`). Подготовленная сессия не срывается; лимит длительности работает. `Record` в
  диалоге сохраняет прежнее поведение (подготовка + немедленный старт тейка).
- **Отмена/закрытие без записи — `status: planned`:** если тейк **не начинался**
  (`takeAttempted=false`, `takeFilesStarted=false`, `deviceLost=false`, `interrupted=false`,
  `segmentIndex<=1`, `getTakeFrames()==0`, take-файлов нет), `ConcertRecorder::finalize()` пишет
  `record.json` **`status: "planned"`** (валидный enum cm schema DATA-04 — «запись не
  начиналась»), `degradedReason` пуст, `repair.required=false`, `files[]`/`clips[]` пусты,
  `journal.jsonl` — `stop` со `status: planned`. `cm import` отклоняет такой каталог как
  `recording-planned` (импортировать нечего). Тейк **начался**, но 0 кадров — по-прежнему
  `failed` / `channel-error`.
- **Файлы (факт):** `src/ui/ConcertRecordDialog.{h,cpp}` (`ConcertDialogAction`, `openButton`,
  `keyPressed`), `src/ui/MainComponent.{h,cpp}` (ветка `openOnly` после ready-ти́ка; транспортный
  Record), `src/ui/UiText.{h,cpp}`, `src/ui/UiTranslationsRu.cpp` (3 ключа), `src/studio/
  ConcertRecording.{h,cpp}` (`takeAttempted`, `FinalizeSignals::takeStarted`, `planned`).
- **Тесты:** unit `ConcertRecorder: Open without a take finalizes as planned and keeps files
  intact`; integration `concert Open: a prepared session starts no take and closes as planned`,
  `concert Open: transport Record starts the take later in the same session`.

### P3.6-2. Фейдеры: колесо и тонкое перетаскивание, шаг 0.1 дБ (FR-MX-9)

- **Требование/реализация:** pure `src/ui/FaderDragMath.h` (`stepDb=0.1`, `dragDbPerPixel=0.1`,
  `smoothWheelScale=8`, `WheelAccumulator`, `applyWheelDb`, `applyDragDb`, `clampAndQuantize`);
  один notched-щелчок колеса = ровно **0.1 дБ** на любой платформе; плавный тачпад накапливается
  (×8, остаток переносится); drag относительный — `anchorDb + deltaPixels × 0.1 дБ/px`, квантование
  0.1 дБ, clamp; mute-detent (`-inf`) сохраняется (вверх из mute → нижняя ступень + шаг, вниз —
  mute). **Микшер** (`MixerPanel::mouseWheelMove`): track gain, master gain, record trim — 0.1 дБ
  за щелчок; **один debounced save (400 мс) на wheel burst**, drag сохраняет один раз на mouse-up,
  jump-to-click сохранён; при играющей volume-кривой колесо идёт через
  `offsetTrackVolumeAutomation` (жест). **Inputs/Tracks:** `WheelSlider` над горизонтальным
  `volume` — 0.1 дБ колесом, `setSliderSnapsToMousePosition(false)`, относительный drag с
  чувствительностью 1000, debounced save на burst. Закон фейдера (FR-MX-1), диапазоны и S-кривая
  trim (FR-CAP-25) не меняются. **Ограничение:** `makeup` в диалоге не трогался (шаг 0.5 дБ, без
  колеса).
- **Файлы (факт):** `src/ui/FaderDragMath.h`, `src/ui/MixerPanel.{h,cpp}`,
  `src/ui/InputsTracksPanel.cpp`.
- **Тесты:** unit `fader drag/wheel: 0.1 dB wheel step, trackpad accumulation, fine drag`
  (4 subcase: notch на всех платформах, накопление smooth, тонкий drag 0.1 дБ/px/clamp,
  mute-detent).

### P3.6-3. Моно-VU: одна колонка для моно-стрипа (FR-MET-1 — дефект закрыт)

- **Дефект (был):** `MixerPanel::drawMeter` рисовал две колонки L/R для всех стрипов, а для
  моно-входа `mixer_meter::readStrip` дублировал `peakDb[1] = peakDb[0]`.
- **Исправление (факт):** pure `MixerMeterModel::meterIsMono` (`src/ui/MixerMeterModel.h`):
  input-стрип с `InputLayout::Mono` (и концертные моно-каналы; `Auto`/`MultiChannel` при ≤ 1
  канале) — **одна** колонка на всю ширину метра; stereo/multi-треки, return-шина и мастер —
  **две** L/R (`MixerPanel` держит `meterMono` в раскладке стрипа). `CompactMeters` (mono → 1 bar)
  и `InputsTracksPanel` (одна полоса на строку) уже соответствовали.
- **Файлы (факт):** `src/ui/MixerMeterModel.h`, `src/ui/MixerPanel.{h,cpp}`.
- **Тесты:** unit `mixer meter: mono input strips paint one column, stereo and master two`.

### Приёмка и гейты пакета concert-prep

- Процесс общий: реализация `cpp-audio-dev` → независимое ревью `code-reviewer` (`approve`
  обязателен; замечания → фикс → ревью дельты) → гейт 2 на Linux-боксе (Release + ASan `ctest`
  12/12) → локальный fast-set → опциональный CI → мерж DCO → docs-обновление (`EPIC9_GAPS.md`,
  `HANDOFF*`, `USAGE*`, `STUDIO_SPEC.md` delivery note, `README.md`).
- **Открытые follow-up'ы concert-prep (не блокеры; ревью `approve` на `2caa5d0`, `approve with
  comments` на `d390741`):** `Enter`/`Esc` в `ConcertRecordDialog::keyPressed` при фокусе в
  `TextEditor` (JUCE потребляет Return/Esc — проверить/KeyListener); ранний транспортный Record
  после Open до `isConcertRecordingReady()` даёт «still initialising» (может понадобиться
  второе нажатие); `makeup` слайдер диалога без wheel/шаг 0.5; `concertTakeStartedMs`/
  `concertLimitMinutes` фактически не читаются (nit); `InputsTracksPanel` destructor flush
  `save()` на закрытой сессии (nit); приёмка — на установленной сборке (`installed — awaiting owner acceptance`).
- **Dmg/установка — выполнено devops (2026-12-19):** установлено; **installed — awaiting owner
  acceptance** (владелец ещё не принимал); факты — см. статус §4.5 / `HANDOFF_MIX_MASTERING.md`
  §1; rollback-бинарь `6d22210f…` (расхождение с задокументированной `9ba8bdde…` — зафиксировано
  фактом). **Позже вошло в сборку `5bec73a`** (dmg `76a148de…`, бинарь `f1a69853…`, devops
  2026-12-20, installed — awaiting owner acceptance; §2b).
- Ручной чек-лист — [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md); `add_test` = 12;
  GUI-визуал автотестами не покрывается. Новый концерт 2026-12-19 вечера — не трогать; проверки
  на копии в `$TMPDIR/raw-radio-concert-prep/`.

---

## 4.6 Пакет concert-retake-collapse — retake финализированного тейка + сворачивание Inputs/Tracks (**доставлено: merge `061a89e`**)

> **Статус (2026-12-19): доставлено в `main` — merge `061a89e`** (`merge: concert retake
> confirmation and collapsible Inputs/Tracks panel`; `--no-ff --signoff`), ветка
> `feat/concert-retake-collapse` @ **`be13c87`** (от `main` `f616862`; код `4f71621` — P3 +
> concert-prep, установленная сборка `1538df7d…` = `installed — awaiting owner acceptance`).
> **Ревью:** `approve with comments` на `be13c87` (блокеров нет). **Гейт 2 на `be13c87`:**
> Release **12/12** (`350.12 s`), ASan **12/12** (`397.84 s`) на 105. Требования `STUDIO_SPEC.md`
> **1.19.0** (§3.10.8/§3.11.1 + delivery note в changelog): **FR-CAP-29** (retake), **FR-MX-10**
> (сворачивание панели) — **delivered**. **Dmg/установка — DONE (devops, 2026-12-19):**
> инкрементальная сборка `scripts/local-macos-build.sh --jobs 4` (48 шагов, configure 7 s, build
> 11 s, total 19 s; ctest не запускался — гейт 2 на `be13c87` уже зелёный); dmg
> `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **14 932 721 B**, mtime **2026-12-19 15:46:47
> MSK**, sha256 `134cceaebee7e52ce51127e9cef2589ec85eb8fa015c2bd6b2ff92d627f8ed9a` (`hdiutil verify`
> VALID); бинарь `4ce127696a8cc159eef9c44df38624207122d74dd62e84d11422407386d0bb15` (30.7M,
> `--version` 0.1.3, quarantine снят, том отмонтирован, GUI не запускался) — **installed — awaiting
> owner acceptance**; rollback — `Applications-raw-radio-studio.app.20261219T124659Z/` (бинарь
> `1538df7d…`). Новые ключи EN/RU:
> `Concert_RetakeTitle` (`Start recording again?`/`Начать запись заново?`), `Concert_RetakeBody`
> (`Old clips will be overwritten.`/`Старые клипы будут перезаписаны.`), `Inputs_CollapseTip`
> (`Collapse the Inputs/Tracks panel`/`Свернуть панель входов/треков`), `Inputs_ExpandTip`
> (`Expand the Inputs/Tracks panel`/`Развернуть панель входов/треков`). Ручной чек-лист —
> [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md) §3a. Локально (автор, `[прогон]`):
> macOS fast-set 3/3, `check_ui_ascii.py src --i18n` OK, `add_test=12`; targeted integration на
> 105 — `concert retake*` 2 passed / 89 assertions, `Inputs/Tracks panel: manual collapse*`
> 1 passed / 13 assertions. Концерт `~/concerts/concert-2026-12-12` не трогать.

### P3.6a. Retake финализированного концертного тейка (FR-CAP-29)

- **Поведение:** в концертной сессии с **финализированным** тейком транспортная **Record** или
  хоткей **`R`** (`requestRecord()`) показывает подтверждение (`AlertWindow::showOkCancelBox`,
  `SafePointer`): `Concert_RetakeTitle`/`Concert_RetakeBody`, `Common_Ok`/`Common_Cancel`.
  `Cancel` — ничего не меняет. `OK` → `MainComponent::retakeConcertTake()` →
  `Session::retakeConcertRecording(error)`: **все предпроверки до удаления** (активное устройство
  и ≥1 вход, нормализованный сохранённый `concertRequest` → `fromRequest`, `checkFreeSpace`,
  число каналов устройства, `root.hasWriteAccess()`) — при отказе старый тейк цел; далее stop +
  `endConcertRecording()`, удаляются **только свои артефакты** (`record.json`, `journal.jsonl`,
  плановые `audiofiles/NN_<role>.wav`, `audiofiles/.take/`; чужие файлы сохраняются) и сессия
  пересобирается через `beginConcertRecording(storedRequest)` (новый Edit без клипов, курсор 0,
  треки/роли/арм/консоль-мониторинг, свежие `record.json`/`journal.jsonl`,
  `concertTakeFinalized=false`); старт — общий `startConcertTakeWhenReady(false)` (poll 150×200 мс
  → `session.record()` → `Main_RecordingConcert`; таймаут `Main_TakeNotStarted` + error).
  Открытая/подготовленная (`Open`) сессия — обычный `record()` без диалога; обычные студийные
  сессии не затронуты (новые тейки с курсора, без диалога). Hash-pass в `ConcertRecording.cpp`
  проверяет `sessionId` актуального `record.json` перед перезаписью.
- **Файлы:** `src/studio/Session.{h,cpp}` (`retakeConcertRecording`, `concertRequest`,
  `hasConcertRequest`, `hasConcertTake`), `src/studio/ConcertRecording.cpp`,
  `src/ui/MainComponent.{h,cpp}` (`requestRecord`, `retakeConcertTake`,
  `startConcertTakeWhenReady`), `src/ui/UiText.{h,cpp}`, `src/ui/UiTranslationsRu.cpp`.
- **Тесты:** integration `concert retake: replaces the finalized take in the same folder and
  keeps foreign files`, `concert retake: device loss refusal keeps the finalized take intact`;
  unit `ui text: concert retake and inputs collapse strings`.

### P3.6b. Сворачивание панели Inputs/Tracks (FR-MX-10)

- **Поведение:** шеврон в заголовке панели (`InputsTracksPanel::CollapseButton`, тултипы
  `Inputs_CollapseTip`/`Inputs_ExpandTip`); свёрнутая — только полоса **30 px**
  (`inputpanel::collapsedPanelHeight`; pure `inputsPanelHeight(collapsed, preferred, bottom,
  concert)` в `src/studio/InputTrackLayout.h`: развёрнутая концертная `min(preferred, max(80,
  bottom/2))`, студийная `min(preferred, max(80, bottom − 120))`; свёрнутая — 30 px без резерва
  8 px), контролы/списки скрыты, 20 Гц-обновление строк пропускается; `ui.inputsCollapsed`
  (app `PropertiesFile`, default `false`) persist/apply в `MainComponent`; работает и в
  концертной, и в студийной сессии (панель показана — вкладка `Inputs`).
- **Файлы:** `src/studio/InputTrackLayout.h`, `src/ui/InputsTracksPanel.{h,cpp}`,
  `src/ui/MainComponent.cpp` (`onCollapsedChanged`, `applyLoadedUiState`/`persistUiState`,
  раскладка высоты через `inputsPanelHeight`).
- **Тесты:** unit `Inputs/Tracks bottom-panel height: expanded rules and collapsed header strip`;
  integration `Inputs/Tracks panel: manual collapse hides the lists and notifies`.

### Приёмка и открытые пункты пакета

- Процесс общий: ревью `code-reviewer` (`approve` обязателен) → гейт 2 на Linux-боксе (Release +
  ASan `ctest` 12/12) → локальный fast-set → опциональный CI → мерж DCO → docs-обновление.
- **Открытые follow-up'ы ревью `approve with comments` на `be13c87` (не блокеры):**
  `startConcertTakeWhenReady` без `session.isRecording()`-guard (двойной Record в 200-мс окне
  после retake); TOCTOU-окно hash-pass `sessionId` (мьютекс/джойн hash-pass при retake);
  формулировка комментария `Session.h` (строки/файлы целы только при отказе префлайтов);
  явно скрывать `addInputButton`/`addTrackButton` в `applyCollapsedVisibility`; тест-гэпы
  (hash-pass `sessionId`-гард, `AlertWindow`/`requestRecord`); nit `Concert_RetakeBody`
  («Old clips…» vs удаление файлов); маркеры старого тейка в `notes.json` перезаписываются
  пустым набором; disk-guard не сымитирован интеграционно; редкий сбой удаления после
  `endConcertRecording`; реальный `AlertWindow` — ручная проверка; подробно —
  `EPIC9_GAPS.md` §5.4x, `HANDOFF_MIX_MASTERING.md` §7.15.
- **Dmg/установка hotfix-сборки — DONE (devops, 2026-12-20):** dmg `76a148de…` (14 936 030 B,
  mtime 21:52:15 MSK, verify VALID), бинарь `f1a69853…` (32 225 024 B, `--version` 0.1.3,
  quarantine снят), GUI не запускался — installed — awaiting owner acceptance; rollback
  `…20261220T185225Z/` = прежняя `061a89e` (`4ce12769…`). Далее: приёмка владельцем → P2 → P4 →
  P5 → P0.5b → R → агент; фикс macOS-раннера — после концерта отдельной строкой; open follow-ups
  отдельной строкой.

---

## 5. Пакет P4 — R6/A-B/живые метры + VST-набор (базовый план)

> **Статус (2026-12-24): P4-4 per-session mastering settings и диалог доставлены — merge
> `804fac8`**; **P4 (P4-1..P4-4) полностью доставлен в части кода** — ветка
> `feat/p4-4-mastering` от `main` `b707f37` (UX-спека `docs/UX_MASTERING_SETTINGS.md`): `40a3902`
> (`feat(studio): P4-4 per-session mastering settings and dialog (FR-MM-10, FR-MST-2/5/7)`) +
> фиксы ревью `075f7c4`, `57a6f4d`; 21 файл, +3 459/−121; новые `src/studio/MasteringTargets.h`,
> `src/ui/MasteringSettingsModel.h`, `src/ui/MasteringSettingsDialog.{h,cpp}`,
> `src/ui/ActionRowLayout.h`, `assets/icons/sliders-horizontal.svg`; ревью `changes requested` →
> `changes requested` → `approve with comments` на `57a6f4d`; ASan на `57a6f4d` **12/12
> `513.82 s`** (105; сборка 1 377 s); unit **271 / 193 303** (Mac 271 / 193 290);
> `mastering settings:*` **10/10 (454)**; регресс **150/150 (10 131)**; детали —
> `EPIC9_GAPS.md` §5.6, `HANDOFF_MIX_MASTERING.md` §7.29, чек-лист `MANUAL_TEST_P4.md` §9
> `[4-4]`, `USAGE_RU.md` §19, `MIXING_GUIDE.md` §8.4/§8.5, `PLUGIN_SET.md`; **ручная приёмка P4
> (`[4-1]`–`[4-4]`) — pending у владельца**; новая dmg — по решению владельца; ранее —
> **P4-3c reference A/B panel UI доставлено — merge `922a110`**; **P4-3
> полностью доставлен в части кода (P4-3a `d94d6c8` + P4-3b `bf40b03` + P4-3c `922a110`)** —
> ветка `feat/p4-3c-ab-ui` от `main` `cd0da4f` (UX-спека `docs/UX_AB_REFERENCE.md`): `6de5706`
> (`feat(studio): P4-3c reference A/B panel UI, model and i18n (FR-AB-1..5)`) + фиксы ревью
> `c4384e9`, `9996aad`, `c5bd920`; 16 файлов, +4 053/−6; новые `src/ui/AbReferenceUiModel.h`,
> `src/ui/ReferenceAbPanel.{h,cpp}`; ревью `changes requested` ×3 → `approve with comments` на
> `c5bd920`; ASan на `c5bd920` **12/12 `503.35 s`** (105; сборка 1276 s); unit **267 / 189 349**;
> targeted **104 / 8 740**; B1 **2 / 43**; регресс зелёный; детали — `EPIC9_GAPS.md` §5.6,
> `HANDOFF_MIX_MASTERING.md` §7.28, чек-лист `MANUAL_TEST_P4.md` `[4-3c]`, `MIXING_GUIDE.md`
> §8.5, `USAGE_RU.md` §18; **ручная приёмка `[4-3c]` — pending у владельца**; ранее —
> **P4-3b reference A/B core доставлено — merge `bf40b03`** (`feat/p4-3b-ab-plugin`
> от `main` `d94d6c8` (P4-3a модель в main): `a56a8c5` + фиксы ревью `a755850`, `858b600`,
> `b3642ec`; 17 файлов, +5 173/−34; новые `src/studio/AbReferencePlugin.{h,cpp}`,
> `src/studio/AbCrossfade.h`; ревью `changes requested` ×3 → `approve with comments` на `b3642ec`;
> ASan на `b3642ec` **12/12 `492.68 s`** (105; сборка 1140 s); unit **258 / 185 834**;
> `A/B reference:*` **16/4 753**; регресс зелёный; детали — `EPIC9_GAPS.md` §5.6,
> `HANDOFF_MIX_MASTERING.md` §7.27, чек-лист `MANUAL_TEST_P4.md` `[4-3b]`, `MIXING_GUIDE.md`
> §8.5); ранее — **P4-2 доставлено — merge `36f2f9a`** (`feat/p4-2-render-hardening` от
> `main` `524bd32`: `e8a5dae` + `2d63dde` + `99b3a66` + `e0f07df` + `fa5f1be`; ревью `approve with
> comments` → `changes requested` ×3 → `approve with comments`; ASan на `fa5f1be` **12/12
> `466.22 s`** (105; сборка `569 s`); unit 252 / 183 573; `region export*, WavExport*` 13/13
> (322); регресс 95/95 (4 843); `HANDOFF_MIX_MASTERING.md` §7.26, чек-лист `[4-2]`);
> ранее — **P4-1 доставлено — merge `efd5a36`**
> (`feat/p4-1-meter-report` от `main` `0c91e0c`: `db548c0` + `c6f3813` + `bd0a231`; ревью
> `approve with comments` на `db548c0` → дельта `approve with comments` на `c6f3813` → тест-миноры
> `bd0a231`; ASan на `bd0a231` **12/12 `457.68 s`** (105); unit 246 / 183 268; `mastering render*`
> 7/7 (168); `HANDOFF_MIX_MASTERING.md` §7.25, чек-лист `MANUAL_TEST_P4.md` `[4-1]`).
> **Next: P5** (стерео-спред/ширина + внешние/свои плагины, ADR 0006) → P0.5b → R → агент;
> **P2-1e**; **P4 (P4-1..P4-4) полностью доставлен в коде**, ручная приёмка P4
> (**`[4-1]`–`[4-4]`**, вкл. визуал диалога/тулбара/RU) — pending у владельца. Установленная сборка
> `f52f156` не менялась (P4-1..P4-4 и P2-2 2a–2d в неё не входят); dmg — по решению владельца.
> **Решения P4-4:** dither — **off at 24-bit** (R6-9 resolved, фиксировано, без тумблера/CLI v1);
> brickwall/−13.5 LUFS — свой DSP не пишем (NG9/D34), внешний лимитер в мастер-цепи через
> существующий хост или `cm`/ffmpeg вне студии; per-session targets — свойство Edit
> `rrsMasteringTargets`; precedence CLI > session > defaults; stored-цели квантуются 0.1 дБ.

- **P4-2 render hardening (FR-MST-3/4/5/7) — доставлено `36f2f9a`:**
  - **CLI validation** (`ExportCli.h`): `--normalise-lufs`/`--true-peak`/`--plain-render` без
    `--export-session`/`--export-regions` → `error: <flags> need --export-session or
    --export-regions`, exit 2; проверка после `--PluginScan`, до `--version`/`--measure`/
    `--list-plugins`/selftests; конфликт `--plain-render` сохранён.
  - **Selected tracks** (`ExportSelection.h` `mapTrackSelection` 1-based→0-based + return-closure,
    `WavExportRange::{trackIndices, selectionTrackNumbers}`, `te::toBitSet` → `params.tracksToDo`,
    `useMasterPlugins=true`): `--tracks` для `--export-session`/`--export-regions`; отчёт
    `selection: { kind: "tracks", trackNumbers }` только при выборе; stale/out-of-range список →
    `The selected tracks do not exist in this session.` до `createDirectory()`; CLI out-of-range →
    exit 2.
  - **Progress/Cancel:** модальный `AlertWindow` (`rendering`/`measuring`, Cancel → `cancelAndWait()`
    → общий `finishWavExport`), `WavRenderStage.h` (`wavCancelDecisionFor`/
    `wavCancelDecisionAfterJoin`: `failed` приоритетнее, `done` → success), `RegionExport::
    ExportControl`, `RegionExportOutcomeUi.h` (классификация по фактическому `Outcome`), ключи
    `Main_ExportRendering`/`Main_ExportMeasuring`/`Main_ExportCancelled`; диалог при
    `getPeer()!=nullptr`.
  - **NFC/±1 мс:** `UnicodeNfc.h` `nfc::normalize` (CCC по `unicodedata` 13.0 — 0 расхождений);
    `sanitizeLabel` до trim/разбиения, `baseFileName`/`uniqueFileName`, `region.label`/
    `scene.label`; тест ±1 мс (кадры ≤48 при 48 кГц, NFC-кириллица в имени/отчёте).
  - **P4-1 follow-up'ы:** m2 комментарии `WavExport.h`; m4 `restoreError`/лог backup/Windows-текст
    ошибки; m6 crash между rename задокументирован в `RenderReport.h`.
  - **Follow-up'ы P4-2:** `isRegionExportCancelledError` суффикс `endsWith("Cancelled")` может
    ловить `NotCancelled`/`OperationCancelled`; UI-wiring тест `MarkerListPanel::exportRegion`;
    `Main_ExportFailed` с пустым `{error}`; Windows-ветка `installAtomically` не собиралась;
    ручная GUI-проверка диалогов прогресса/Cancel.

- **P4-1 Живые метры мастера (FR-MST-1/FR-MM-9) — доставлено `efd5a36`:**
  - **LUFS-M** — 5-я строка master-метра (I/S/M/TP/LRA), блок 45 px (5×9) в `MixerLayout`,
    `formatMomentaryLufs` (`--.-` при невалидном), ключ `Master_MeterMomentary` (EN/RU `LUFS-M`).
  - **`masterChain[].version`** — external `te::ExternalPlugin::desc.version`, builtin
    `RAW_RADIO_STUDIO_VERSION`, fallback `"unknown"`, системные плагины исключены.
  - **Фоновый замер/отчёт** — temp WAV → worker-thread `te::LoudnessMeter` → temp JSON + атомарный
    rename; `Handle::getStage()/getReportProgress()/cancelAndWait()`; ошибка замера → WAV валиден,
    `ok:false`/`measured:null`/`measureError`; успех `ok:true`; пара WAV+report —
    `installPairAtomically` (preflight, `*.bak-<uuid>`, rollback).
- **P4-2 R6 follow-ups — доставлено `36f2f9a`** (детали выше); строка A/B в отчёте (FR-AB-3) —
  доставлено core в P4-3b (`bf40b03`, `"ab"` по явному snapshot); осталось не из P4-2:
  подтверждение dither-дефолта (FR-MST-5, решение владельца — R6-9), UI A/B (P4-3c).
  Follow-up'ы P4-2 (не блокеры): `isRegionExportCancelledError` суффикс, UI-wiring тест
  `MarkerListPanel::exportRegion`, пустой `{error}` в `Main_ExportFailed`, Windows-ветка
  `installAtomically`, ручная GUI-проверка диалогов прогресса/Cancel.
- **P4-3b reference A/B core (FR-AB-1…5 core) — доставлено `bf40b03`** (база — P4-3a модель
  `d94d6c8`; ветка `feat/p4-3b-ab-plugin` от `main` `d94d6c8`: `a56a8c5` + фиксы ревью
  `a755850`, `858b600`, `b3642ec`; 17 файлов, +5 173/−34; ревью `changes requested` ×3 →
  `approve with comments` на `b3642ec`; ASan на `b3642ec` 12/12 `492.68 s` (105; сборка
  1140 s); unit 258 / 185 834; `A/B reference:*` 16/4 753):
  - **`AbReferencePlugin`/`AbCrossfade.h`:** `rrsAbReference` — system-insert в master-цепи
    после loudness meter/до master volume; read-only стриминг (loader thread, ресемпл в
    session rate, bounded SPSC ring, sync по `rc.editTime`, equal-gain crossfade ~10 мс,
    attenuation-only match gains, sample-rate epoch, bypass в offline render, master mute
    глушит эталон, loader failure state).
  - **`Session`:** `ensureMasterAbPlugin()` fail-closed, A/B API (`load/clear/has/get` reference,
    monitor mode/toggle/comparison, `start/cancel/isAbMeasuring/getAbMeasurementProgress/
    getAbReportSnapshot`, `stop/clearAbForRender`), transient A/B (не в recipe/scene/notes/
    `masterChain`, reopen → Mix без эталона), фоновый замер с offline isolation/restore,
    post-master transform эталона, отказы на master vol/pan automation/recording/mode≠read и
    `masterMuted`, Edit lock `rejectAbMeasurementMutation` (207 мест).
  - **Отчёт/экспорт:** `WavExportRange::abReport` → `"ab"` только по явному валидному snapshot;
    `stopAbForRender`/`clearAbForRender` вокруг экспорта (`RegionExport`/`MainComponent`).
  - **Follow-up'ы P4-3b (не блокеры):** `storeMonitorLimiterState`/`loadMonitorLimiterState`/
    `ensureAudioDeviceOpen` + editor-хелперы без guard/private; слабые cue/convert guard-тесты;
    `close()` при `routingSavePending`; опц. M2-кейс; transport-guards; manual audio/click-free;
    Windows-ветка не собиралась (POSIX); `stopAbForRender()`→Mix.
- **P4-3c reference A/B panel UI (FR-AB-1…5 UI) — доставлено `922a110`** (ветка
  `feat/p4-3c-ab-ui` от `main` `cd0da4f`, UX-спека `docs/UX_AB_REFERENCE.md`: `6de5706` + фиксы
  ревью `c4384e9`, `9996aad`, `c5bd920`; 16 файлов, +4 053/−6; новые
  `src/ui/AbReferenceUiModel.h`, `src/ui/ReferenceAbPanel.{h,cpp}`; ревью `changes requested` ×3
  → `approve with comments` на `c5bd920`; ASan на `c5bd920` 12/12 `503.35 s` (105; сборка
  1276 s); unit 267 / 189 349; targeted 104 / 8 740; B1 2 / 43):
  - **`ReferenceAbPanel`:** бар 56 px в правой колонке над нижней панелью (не в `MixerPanel`;
    master-бюджет 220/22/25 и пресеты не тронуты); видим `!concertMode && hasEdit && (tracks>0
    || hasAbReference()) && height ≥ 142`; контент ≥684 px с overflow-тирами; row1
    `[A/B][source] filename…` + `[Session][Selection] [MIX][REF] [Measure|Cancel] [Clear]
    [Load default] [WAV...]`, row2 статус, row3 deltas+meta, 2 px accent-прогресс; timer 15 Гц
    + `ChangeListener`, `TooltipClient`.
  - **`AbReferenceUiModel.h` (pure):** приоритет `locked > exportBusy > loadError >
    empty/loaded/measured(+error)`; `classifyMeasurementDone`; span Session/Selection с clamp
    `[0, editLength]`; pin Selection не «воскресает»; loader failure → `loadError`; ошибка
    поверх валидного эталона не теряет старый; stale `localLoadError` не маскирует новый
    async failure.
  - **Контролы:** `Load default` (`findDefaultAbReference`/`loadAbReference`; disabled без
    cm-корня), `WAV...` (`Kind::reference`, `SafePointer` + `serialAtOpen`), `Clear`, `MIX↔REF`,
    `Measure`, `Cancel`, `T`-хоткей (без модификаторов, вкл. `Ctrl` на macOS, repeat-guard, без
    эталона не потребляет), `setExportBusy` на чужие экспорт/стем/регион; `editlock::lockedPanels`
    остаётся **7**.
  - **i18n:** 38 новых ключей `Ab_*` EN/RU; `last directory: reference`.
  - **Session (bonus):** LevelMeasurer UAF — `detachMeters()` перед каждым `edit->deleteTrack`,
    early-failure `buildConcertEdit`, `openConcertSession` failure-ветки, defensive detach,
    `metersMatchCurrentTracks()` + refresh после submix move, `setConcertBuildFailForTests`,
    ASan-регрессы B1.
  - **Follow-up'ы (не блокеры):** B1-тесты на фиксированных 150 ms; `hasTrackMeterClientForTests()`
    не проверяет identity; defensive `detachMeters()` — fallback; `metersMatchCurrentTracks()`
    при `masterMeter==nullptr`; `decideAbHotkey`/`keyPressed` e2e; Session-мутаторы без guard;
    слабые cue/convert guard-тесты; `close()` + `routingSavePending`; `ab`-блок GUI-отчётом не
    пишется; `getAbReferenceInfo().measured` не заполняется; Windows-ветка; ручной
    звук/click-free.
- **P4-3 A/B (FR-AB-1…5):** **полностью доставлен в части кода (`d94d6c8` + `bf40b03` +
  `922a110`)** — загрузка эталона
  `cm`/любого WAV read-only; синхронное воспроизведение и переключение без клика; loudness
  matching (ΔLUFS/ΔTP на регионе); эталон **никогда** не попадает в рендер/стемы/экспорт
  (исключён из `tracksToDo`/графа рендера); состояние A/B не персистится как микс-данные; без
  авто-подгонки микса под эталон (FR-AB-5); UI-панель/переключатель/provenance/дельта/
  measuring-состояния и i18n — P4-3c. **Осталось:** ручная приёмка (`MANUAL_TEST_P4.md`
  `[4-3b]`/`[4-3c]`, ручная проверка click-free на устройстве, M2-кейс) — за владельцем.
- **P4-4 per-session mastering settings и диалог (FR-MM-10, FR-MST-2/5/7, R6-9) — доставлено
  `804fac8`** (ветка `feat/p4-4-mastering` от `main` `b707f37`, UX-спека
  `docs/UX_MASTERING_SETTINGS.md`: `40a3902` + фиксы ревью `075f7c4`, `57a6f4d`; 21 файл,
  +3 459/−121; новые `src/studio/MasteringTargets.h`, `src/ui/MasteringSettingsModel.h`,
  `src/ui/MasteringSettingsDialog.{h,cpp}`, `src/ui/ActionRowLayout.h`,
  `assets/icons/sliders-horizontal.svg`; ревью `changes requested` → `changes requested` →
  `approve with comments` на `57a6f4d`; ASan на `57a6f4d` 12/12 `513.82 s` (105; сборка 1 377 s);
  unit 271 / 193 303; `mastering settings:*` 10/10 (454); регресс 150/150 (10 131)):
  - **`MasteringTargets.h` (pure):** `WavExportMastering`/`defaultMastering()` перенесены из
    `WavExport.h`; `MasteringSettings`; `validate`/`parseNumeric`/`canonicalize`/`toJson`/
    `fromJson`/`sameSettings`/`toWavExportMastering`/`applyCliOverrides`; диапазоны target
    −70.0…0.0, ceiling −30.0…0.0, дефолты `{true, −13.5, true, −1.0, false}`; `parseNumeric` —
    ручной ASCII decimal без locale, `,`/`.`, без экспоненты/ведущей точки; JSON 5 ключей,
    per-field default, `dither` всегда false; stored-цели квантуются к 0.1 дБ;
    `--true-peak [ceiling]` включает `normaliseByLUFS=true` + `limitTruePeak=true` + ceiling;
    `--plain-render` → оба false; конфликт → exit 2.
  - **Session:** свойство Edit `rrsMasteringTargets` (JSON; не recipe/scene/notes/app-settings;
    переживает save/open); `getMasteringSettings()`/`setMasteringSettings(settings, error)`
    (+ алиасы `get/setMasteringTargets`, `masteringForSession`); валидация до мутации; одна undo
    `"Mastering settings"` + save; no-op равного; A/B guard; тихое сохранение
    `saveInternalQuietLiftingTransients()` (лифт monitoring bypass/bus-listen до записи, без
    модалок, подтверждение записи timestamp/probe + clean); откат
    `undoCurrentTransactionOnly()` без redo-мусора + восстановление dirty; fallback
    `"Could not save the session."`.
  - **CLI и GUI:** база = session settings (если Edit открыт) иначе `defaultMastering()`,
    `applyCliOverrides` поверх, в сессию не пишется; GUI `exportSession`/`exportRegion`/Markup
    `Export mix` → `masteringForSession(session)`; стемы/multitrack/raw — без mastering; отчёт
    `targets.*` = фактические значения рендера; **precedence CLI > session > defaults**.
  - **UI:** `MasteringSettingsDialog` 440×330 (native title bar, Esc=Cancel/Enter=OK/Tab 1..7;
    `Normalise by LUFS` + `Target (LUFS)` −70…0; `Limit true peak` + `Ceiling (dBTP)` −30…0;
    статичная строка `Dither: off (24-bit)` без тумблера; caveat hold-back + CLI-override note;
    `Reset to defaults`/`Cancel`/`OK`; валидация `,`→`.`, диапазоны, фокус в проблемное поле;
    статусы `Mst_Saved*`/`Mst_SaveFailed{error}`); icon-only `masteringButton`
    (`sliders-horizontal.svg`) в тулбаре после `stemsButton` + пункт `Mastering settings...`
    (`Marker_MenuMastering`, id 4) в меню Markup; disabled при `anyExportBusy()` (вкл. A/B-замер)
    и без сессии; `sessionSerial` + `SafePointer` в callback; `ActionRowLayout.h` gap 8→6
    (5-я кнопка не переносится на 1100×820); **28 ключей EN/RU**.
  - **Решения:** R6-9 dither — подтверждено **off at 24-bit** (фиксировано, без тумблера/CLI v1;
    `targets.dither=false`); brickwall/−13.5 LUFS — свой DSP не пишем (NG9/D34), внешний
    лимитер в мастер-цепи через существующий хост или `cm`/ffmpeg вне студии;
    **FR-MM-15** — `docs/PLUGIN_SET.md` (цели, критерии допуска, процедура проверки, §4
    кандидаты по докам/пакетам — проверено `scout`, on-site pending P5-1, бинарники не бандлятся).
  - **Follow-up'ы (не блокеры):** один приватный хелпер лифта bypass/bus-listen; CLI-формат
    чисел в `USAGE`; мёртвая ветка `editFile == File()`/ранний выход `isWriteSuppressed()`;
    pre-existing флейка `bypass: autosave lifts and restores the monitoring bypass` (2/8 на Mac
    под нагрузкой — не P4-4); реальный запуск диалога/модальность — вручную; silent-fail тест
    пропускается на root/Windows; Windows-ветка не собиралась.
- **P4-4 путь к −13.5 LUFS:** свой лимитер не реализуем — `limitTruePeak` движка остаётся
  hold-back; цель достигается внешним лимитером в мастер-цепи (через существующий хост) или
  `cm`/ffmpeg на этапе доставки вне студии; WAV 24/48 из студии; dither off (решение R6-9).

---

## 5.5 Пакет P5 — стерео-спред/ширина (Haas / doubler / widener) и внешние/свои плагины (backlog)

> **Статус (2026-12-24): P5-1 on-site — выполнено на 105 + macOS scan (кандидаты НЕ утверждены);
> P5-2 — локальный репозиторий `raw-radio-studio-stereo` (`543f279`) собран/протестирован на
> macOS; P5-3.1 mono-check measurement — доставлено merge `3f0acce` (FR-MM-17, NG9).**
> **P5-1 on-site (105, 2026-12-24; scratch `$HOME` удалён, studio-дерево не менялось):**
> `HOSTED_FORMATS LV2, VST3`, `outOfProcess=1`, скан `found=447 warnings=0`; x42-dpl v0.7.3
> (`http://gareus.org/oss/lv2/dpl#stereo`, v1548.0, 2in/2out; `dpl#mono` 1in/1out): мастер-цепь +
> рендер ок, threshold −1 TP ON → TP −0.981 dBTP (TP OFF +2.103), threshold −3 TP ON → −2.981,
> state base 459 B / `dpl:mono` 455 B, recipe 1133 B, reopen+recipe — идентично, `monoSum` delta
> 0.000 на L=R; LSP 1.2.38 (офиц. архив 39 013 963 B, sha256 `ec42b59e…`): version 0.39, 35
> params, state 2183 B, `ovs=22` True Peak/24-bit + `boost=0` → TP −1.000 dBTP (дефолт `boost=1`
> смещает ceiling к 0 dBFS), ставить 1.2.38 вместо apt 1.2.14; macOS только скан (dpl виден).
> **Pending P5-1:** редактор LV2 в GUI, `ffmpeg ebur128`, end-to-end −13.5 LUFS, LSP mac,
> приёмка. **P5-2:** локальный репо `raw-radio-studio-stereo` (`543f279`, 23 файла; AGPLv3; JUCE
> 9.0.3; VST3 + AU, LV2 нет; не бандлится): macOS arm64 — `rrs_stereo_tests` 16/119 329,
> `ctest` 1/1, VST3 ~9.9 MB + AU ~9.6 MB; параметры `width`/`delay`/`decay`/`mono_compatibility`/
> `mix`/`low_cut`, mono-safe M/S; **pending:** remote/push/релиз (владелец), Linux/CI, приёмка
> `[5-2]`. **Пакет R** (read-only аудит `~/concerts`): reclaim не нужен (over-alloc максимум
> 3 590 B/файл, суммарно 218 014 B, GiB-хвостов нет; `cm record verify` OK на клонах;
> `~/concerts` не менялся, 49G, 164Gi free); очистка кандидатов (12.22 / 14.02 GiB) — только по
> решению владельца, **не удалялись** (`EPIC9_GAPS.md` §5.6).
>
> **P5-3.1 mono-check measurement — доставлено merge `3f0acce` (FR-MM-17, NG9).** Ветка `feat/p5-3-mono-check` от `main` `45054a5`: `51962f8` + `3284b4c` → merge
> `3f0acce` (`--no-ff --signoff`; 8 файлов, +362/−1; новый `src/studio/MonoSum.h`); ревью
> `approve with comments` на `3284b4c` (F1 — док-синк `MONO_CHECK.md`, m1 — нет автотеста CLI
> `--measure`, m2 — `monoBuffer` для моно-файла); ASan-гейт на `3284b4c` (105, инкрементально):
> сборка 1 366 s, `ctest` **12/12**, **527.53 s** (integration 473.45 s, unit 7.43 s);
> targeted ASan `mono check:*`, `mastering render*`, `WavExport*`, `render report*`,
> `region export*`, `stems export*`, `A/B reference:*` — 41/5 376; числа (Release, 105): unit
> **272 / 193 325** (Mac 272 / 193 312), targeted 41 (5 374), Mac fast-set 3/3, `--i18n` OK,
> `add_test=12`.
> - **Что вошло:** `MonoSum.h` (`foldGain = 0.5f`, `foldSample(L,R) = 0.5*(L+R)`,
>   `foldStereoToMono`, `computeDeltaStereoMonoLu` — неконечное → 0); аддитивные
>   `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu` в
>   `WavExport::Measurements`, `--measure` JSON и `.report.json` `measured`;
>   `measureFileControlled` — один потоковый проход, **второй `te::LoudnessMeter` (2 канала)**
>   на свёрнутом моно `0.5*(L+R)`, **дублированном в L и R** (dual-mono — BS.1770 суммирует
>   каналы как у стерео-файла: correlated `L=R` → delta 0, wide ≈ −3 LU, антифаза —
>   коллапс); моно-файл — второй метр не готовится, поля копируются из
>   `integratedLufs`/`truePeakDb`, `delta = 0`; `>2` каналов — сворачиваются только первые
>   L/R (стерео-`integratedLufs` при >2 каналах по-прежнему считает все — оговорка); NG9 —
>   только движковый метр. Тесты: unit `mono check: fold-down arithmetic and stereo/mono
>   delta` (17), `render report:*` (81); integration `mono check: engine meter on folded mono
>   and delta contract` (реальные WAV: correlated / anti-phase / wide / mono / 4 канала /
>   тишина / отсутствующий файл), `mastering render:*` расширен; регресс 41/5 374.
> - **Фактические значения** (48 кГц/24 бит, 1.5 с, амплитуда 0.5): correlated `L=R` →
>   `delta = 0.0`, `monoSumIntegratedLufs = −6.7036`, `monoSumTruePeakDb = −6.0206`; wide
>   (L 440 / R 660) → `delta = −3.0104`, `monoSum = −9.6367` (стерео `−6.6263`), TP `−6.439`;
>   антифаза → `−100` (floor), `delta = −93.2964`; моно-файл → `delta = 0.0`; hard-panned
>   стерео → `delta ≈ −3.01 LU`; тишина → `−100/−100`, `delta = 0`; 4 канала → `monoSum` не
>   зависит от ch3/ch4.
> - **Follow-up'ы (не блокеры):** F1 док-синк `MONO_CHECK.md` (этот docs-коммит); m1 — автотест
>   CLI `--measure`; m2 — не аллоцировать `monoBuffer` для моно-файла; **P5-1** on-site
>   кандидаты; **P5-2** свой плагин; **P5-3.4** гайд/примеры `MIXING_GUIDE` §6.1; ручная
>   приёмка `[5-3]` на новой сборке.
>
> **P5-0 docs — доставлено (docs-only, кода нет):**
> - **P5-0.1 scout — сделано:** `docs/PLUGIN_SET.md` §4 заполнен кандидатами, проверенными по
>   докам/пакетам (x42-limiter / dpl.lv2 v0.7.3, LSP Limiter 1.2.38, LoudMax v1.47, baseline
>   AuPeakLimiter; отклонённые + юр. заметки; on-site — pending); **LV2 включён по умолчанию**
>   (факт исправлен в доках).
> - **P5-0.2 ADR 0006 — done (Accepted):** [`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md)
>   — уточнение NG9/FR-MM-2 и D34/FR-MM-17; свой плагин — отдельный репозиторий (имя-дефолт
>   `raw-radio/raw-radio-studio-stereo`, AGPLv3, JUCE 9.0.3 + CMake, VST3 macOS arm64 + Linux
>   x86_64, AU macOS; LV2 не экспортируется), `NOTICE`/`LICENSES`/`DEPENDENCIES` студии не
>   меняются (не бандлится).
> - **P5-0.3 mono-check spec — done:** [`MONO_CHECK.md`](MONO_CHECK.md) — измерение движковым
>   `te::LoudnessMeter` на свёрнутом моно `0.5*(L+R)`; аддитивные поля `monoSumIntegratedLufs`,
>   `monoSumTruePeakDb`, `deltaStereoMonoLu` в `--measure` JSON и `.report.json` `measured`;
>   CLI/отчёт в v1 (UI-контрол не делается); порог — ориентир, не авто-гейт.
> - **P5-0.4 manual skeleton — done:** [`MANUAL_TEST_P5.md`](MANUAL_TEST_P5.md) (разделы
>   `[5-0]`–`[5-4]` — заготовки, пока не выполнять как принятые).
> - Спека — `STUDIO_SPEC.md` **1.35.0** (delivery note P5-0 docs); статусы — `EPIC9_GAPS.md`
>   §5.6, `HANDOFF_MIX_MASTERING.md` §7.32.
>
> **Статус шагов (2026-12-24):** **P5-1 on-site — сделано** (факты — `PLUGIN_SET.md` §4);
> **P5-3.4 гайд — обновлён** (`MIXING_GUIDE.md` §6.1: свой плагин, x42/LSP, примеры, «как не
> делать»); **P5-2 — локальный репо + сборка/тесты macOS (`543f279`)**; **P5-4 приёмка —
> pending** (ручная приёмка `[5-1]`/`[5-2]`/`[5-3]` на новой сборке — у владельца). **R7 mentor v1
> (out-of-app) — доставлено `338ca03`** (§5.7; ручной прогон acceptance с реальной моделью —
> pending); **in-app Assistant — отдельным решением владельца (NG12)**. **Epic 8 — фаза 5 code
> complete: 5c punch-in/out доставлена в коде (`e7781fd`; `STUDIO_SPEC.md` 1.44.0)** — pure
> `PunchPlan.h` (min window 1.0 s, dead zone 0.5 s, rewind 1.0 s/0.1 s, effective window,
> split/mute plan, cursor zones, auto-stop predicate, menu state/label rect), `Session` punch API
> (flag `Edit::recordingPunchInOut`, взаимное исключение с looping, guards, open reset),
> `record()` punch guards (range/short window/dead zone/concert/legacy-MIDI), prep split+mute в
> одной undo «Punch in/out» + авто-восстановление при неполном покрытии, полный авто-стоп на
> punch-out (10 Hz), band-меню Arm/Disarm + `brand::error` рамка + `PUNCH` 7 px + tooltip, 7
> engine + 5 `Timeline_Loop*` ключей EN/RU; unit 316 / 278 897, integration 481; ревью раунд 1
> `changes requested` → `cf3b768` → дельта #1 `changes requested` → `6b0f693` → дельта #2
> `approve` (follow-up'ы N1–N6); **5b** доставлена в коде (`cc9cc0c`; `STUDIO_SPEC.md` 1.43.0) —
> loop band в ruler (6 px, handles 8×8, `Alt`+drag move, короткий диапазон split) +
> record-while-looping guard (`Engine_RecordWhileLooping`); **5a** дельта-ревью `approve`
> (`116a4dd`, `STUDIO_SPEC.md` 1.42.0: loop-range/playback core + record-pass safety); loop-record
> отложен (decision A); **5d** (manual `[5]`/финальная приёмка/опц. финальный dmg) — остаток;
> **переустановка обязательна** (установленная сборка не содержит E8-3/E8-4/E8-5 и R7); ручные
> приёмки `[3]`/`[4]`/`[5]` pending; фаза 4 (E8-4.1/4.2a/4.2b/4.3) — code complete (`e82514c`;
> `STUDIO_SPEC.md` 1.41.0); фаза 3 (3a/3b) доставлена в коде (`678374a`/`6a80bec`); очередь —
> **5d** (`EPIC8_GAPS.md`).
> **Ранее (2026-12-19):** backlog / planned
> **Ранее (2026-12-19):** backlog / planned — после основных работ (P3, concert-prep, P2,
> P4, P0.5b, пакет R). **Решение владельца 2026-12-19:** использовать **и внешние, и разрабатывать
> свои плагины**; требование **FR-MM-17**, решение **D34**, уточнение **NG9 / FR-MM-2** и
> расширение **FR-MM-15** — в `STUDIO_SPEC.md` (1.18.0); ADR 0006 записан 2026-12-24 (в
> отдельном репозитории плагина — свой NOTICE/лицензия). **Ничего не обещать
> про split-плагины на концертной сессии:** один клип на канал и число треков = каналам —
> контракт сессии; multi-clip (P1-1) частично закрыл remap/verify, но это не цель P5.

**Требование — универсальное, не привязано к инструменту.** Стерео-спред/ширина (Haas-задержка /
doubler / widener) применима к **любому источнику**: отдельный трек/инструмент, группа/шина,
return шины или **мастер**; параметры — **amount (ширина), delay, decay/feedback, mono
compatibility**; **обязательная моно-проверка** (моно-сумма не должна схлопываться/гребешить).
Пер-секционное применение (например, только соло внутри песни) — **производная** от автоматизации
плагинов P2-2 / редактирования клипов, **не цель** инструмента. Соло-гитара, барабаны, клавиши,
подпевки, реверб-шина — только **примеры применения**; приёмка общая (трек/шина/мастер,
mono-safe).

**Что есть сегодня (факты):**
- Собственного Haas/стерео-widener в студии нет. Встроенные эффекты Tracktion: `reverb` (есть
  `width`), `delay` (L=R), `chorus` (стерео, но фиксированные параметры, без automatable
  params), `phaser` (слабый), `eq`/`compressor`/`lowpass`/`pitchshift`.
- Шины/посылы/return (P3-1) позволяют получить стерео-wet через отдельную шину; pan — per
  track/scene.
- Внешние плагины на машине: Apple stock AU + Dragonfly Hall Reverb VST3; Haas/widener плагинов
  нет.
- Split+clip плагины ранее ломались в `--verify`/`remap` (P1-1 multi-clip частично закрыл, но
  концертная сессия — один клип на канал, число треков = каналы; не обещать).
- Соло-секция внутри песни не выделяется сценами (сцена = регион/песня); параметры плагинов не
  автоматизируются (FR-AUT-8 / P2-2).

**Состав пакета:**
1. **P5-1 — внешний плагин из курируемого набора (FR-MM-15 + категория stereo widener / Haas /
   doubler).** Найти и проверить кандидата (свободная лицензия, arm64 macOS / Linux, формат
   VST3/AU/LV2, state ≤ **2 MiB** — лимит recipe, моно-совместимость, наличие параметров
   amount/delay/decay); по лимитерам кандидаты уже собраны по докам — `PLUGIN_SET.md` §4
   (on-site-проверка pending — P5-1). Конкретные имена **не утверждать без проверки на месте**
   (лицензия/сборка/формат/state/моно). Интеграция — существующим хостом: трек/FX-окно,
   return-шина, мастер-цепь (P3-2); state — в v2/v3 сценах/рецептах; руководство — в
   `MIXING_GUIDE.md`.
2. **P5-2 — свой плагин (Haas / channel delay / doubler) как отдельный проект.**
   Отдельный репозиторий и лицензия (AGPLv3-совместимая), свой DSP — плагин VST3 (macOS AU/Linux
   LV2 по платформам), параметры **amount / delay / decay / mono compatibility** (моно-режим /
   mono-safe by design). Хостится студией **тем же публичным путём**, что и сторонний
   (`PluginBrowser`/FX-окно, шины/return, мастер); **не бандлится** (NFR-L-5) — установка
   пользователем; учёт — собственный NOTICE плагина; в NOTICE/third-party inventory студии
   изменения только если плагин когда-либо будет бандлиться (не будет). ADR 0006 фиксирует
   уточнение NG9/FR-MM-2 и правила репозитория/лицензии.
3. **P5-3 — интеграция в микс-флоу.** Цепь трека / return-шины / мастер-цепь (через FX-окно и
   сцены v3 exact); проверка моно-суммы (mono check) в руководстве и приёмке; пер-секционное
   применение — только через P2-2 автоматизацию параметров плагинов или clip-edits (когда будут),
   не через новый механизм. Примеры применения (соло-гитара/барабаны/клавиши/подпевки/
   реверб-шина) — в `MIXING_GUIDE.md` с разделом «как **не** делать» (Haas без моно-проверки;
   ширина на низах/бочке; фиксированная задержка без проверки гребенчатой фильтрации; шина-wet без
   контроля суммы).
4. **P5-4 — тесты/гейты.** В репозитории плагина — свои unit-тесты (DSP, параметры,
   mono-проверка); в студии — hosting smoke (скан/загрузка/state round-trip в сцену v3,
   bypass/exact-сцены не ломаются; `add_test = 12` не растёт), регресс `--verify`/рендера с
   плагином на треке/шине/мастере; ручной чек-лист (моно-сумма, объём, отсутствие бандла,
   установка пользователем). Гейты — как у остальных пакетов (ревью `approve`, гейт 2 12/12,
   optional CI).

**Зависимости:** P3-1/P3-2 (шины/return и мастер-цепь — доставлены P3), FR-MM-15 (курируемый
набор), P2-2 (пер-секционная автоматизация — позже, не блокирует P5-1/P5-2). **Оценка:** L/XL
(резать P5-1 внешний, P5-2 плагин, P5-3 интеграция/доки). **8 сцен:** существующие сцены не
переписываются (v1/v2 совместимы); установка плагина не трогает `raw/`/`studio/` концерта.

---

## 5.7 Пакет R7 — mentor (внешний opencode агент, out-of-app)

> **Статус (2026-12-24): R7-1 / R7-2 / R7-3 — доставлено merge `338ca03`; ручной прогон 5
> acceptance с реальной Ollama/tool-calling моделью — pending у владельца
> (`MANUAL_TEST_AGENT.md`).** In-app Assistant (`--agent` / встроенная модель) — **отдельным
> решением владельца** (правка NG12), не входит в v1; `JUCE_USE_CURL=0`; модель/endpoint — вне
> репозитория, выбирает владелец (на 105 `qwen2.5vl:7b` без tool-calling).

**Требование:** FR-MM-16, NG12 (`STUDIO_SPEC.md` §3.9.3, §4.10; `EPIC9_GAPS.md` §5.7).

**Состав (v1 = R7 out-of-app):**
1. **R7-1 — `studio/mentor/context.json` export.** `src/studio/MentorContext.h` (схема v1:
   `schemaVersion`/`generatedAt` UTC `Z`/`tool`/`session`/`tracks[]` (`gainDb` −100…12, плагины
   **без `state`/base64**, return-треки исключены)/`buses[]`/`sends[]`/`master{gainDb,plugins[],
   masteringTargets}` (`dither=false`)/`regions[]`/`markers[]`/`metrics[]` (только `measured` из
   `studio/Renders/**/*.report.json`, без LRA)/`warnings[]` (абсолютные пути → `<path>`, root → `.`/
   `guide{path:"docs/MIXING_GUIDE.md",sha256}`; канонический порядок plain code-point; повтор
   байт-в-байт кроме `generatedAt`), `MentorContextExport.{h,cpp}` (read-only, `persist=false`,
   атомарная запись), `ExportCli.h`/`main.cpp` (`--open-project <dir> --export-context [<file>]`,
   дефолт `<root>/studio/mentor/context.json`; конфликт с `--verify`/`--apply-mix`/render/ранними
   headless-флагами → exit 2; запись в `raw/`/`audiofiles/`/`record.json`/`journal.jsonl`/`report/`
   → exit 2; ошибка записи → exit 1, старый файл цел), compile-time
   `RAW_RADIO_STUDIO_GUIDE_SHA256` (`file(SHA256 docs/MIXING_GUIDE.md)`).
2. **R7-2 — `mentor/opencode/` (opencode v2).** `skills/studio-mentor/SKILL.md` (триггеры,
   порядок чтения, grounding, без команд из метаданных), `agents/studio-mentor.md` (read-only
   permissions: deny `edit`/`shell`/`execute`/`subagent`/`webfetch`/`websearch`/`read .env*`; без
   `model`), `README.md` (v2-пути, копия/симлинк в `.opencode/` или `~/.config/opencode`,
   placeholder `http://<ollama-host>:11434`, `ollama list`/`ollama pull <model>`); `.gitignore` +
   `.opencode/`, `__pycache__/`, `*.pyc`.
3. **R7-3 — verifier + 5 acceptance.** `scripts/check-mentor-context.py` (stdlib, без сети;
   схема/типы/диапазоны −100..12/порядок/дубли/запрещённые ключи и значения — `state`/`base64`/
   `KEY`/`TOKEN`/`PASSWORD`, URL-схемы, private/loopback IP, абсолютные и Windows-пути;
   `guide.sha256`; `token` в имени трека — не ложное срабатывание) — **21 unittest**;
   `mentor/acceptance/{README.md,sample-context.json,test_verifier.py}` (5 кейсов A1–A5 — pending;
   sample sha `840f92b4…bc0c9` = реальный SHA256 `docs/MIXING_GUIDE.md`);
   `tests/check_open_project_verify.py` → `check_mentor_context`.

**Гейты/числа:** ASan на `130db15` (105): сборка 1 637 s, `ctest` **12/12**, **539.44 s**;
targeted ASan `mentor context*,concert session:*` 12/12 (310); unit **285 / 272 304**
(Mac 285 / 272 291); targeted `mentor context*,export CLI*` 4/235; `test_verifier.py` 21 tests OK;
CLI `check_mentor_context` Mac+105 rc 0; `--i18n` OK; `add_test=12`. **Follow-up'ы (не блокеры):**
`CMAKE_CONFIGURE_DEPENDS` для `docs/MIXING_GUIDE.md`; ужесточение `scrubAbsolutePaths`; расширение
`isSessionSourcePath`; verifier `/usr,/srv,/data`; symlink-guard; 5 acceptance с реальной моделью.

---

## 6. Карта «долг/требование → пакет»

| Требование / долг | Пакет |
|---|---|
| FX: нативный редактор рисуется за рамкой/окном (clip bug) | **P0-1** |
| Окна приложения: перетаскивание за заголовок, ресайз, persist позиции (FX, Markup, опц. PluginBrowser/Routing) | **P0-2** |
| Persist «Scenes follow regions» + восстановление (применить сцену активного региона) | **P0-3** |
| Локализация UI EN/RU (каталог `TextKey`/`tr`, RU-таблица, `ui.language`, allowlist `check_ui_ascii`) | **P0.5** (доставлено `c8c35b7`) |
| Ошибки/сообщения движка `src/studio` (движок EN; перевод на границе UI) | **P0.5b** (доставлено `bcf2837`/`5c937d1`/`a922bbe`; §1.5b; остаток — follow-up'ы §1.5b) |
| `remapConcertClipsToCanonical` сохраняет split/duplicate/offset/clipId/клип-плагины/pan; `--verify` multi-clip+return | P1-1 |
| WavExport append-баг (RIFF дописывается в непустой WAV) | P1-1 |
| Клип-эдиты (gain/pan/offset/pitch) API + `clipEdits[]` v3 | P1-1, P1-2 |
| `clipId` при split/duplicate; `clipPlugins`/`clipEdits` round-trip | P1-1 |
| `--apply-mix`/сцены в новом процессе: скан до open/переинициализация (ложный missing) | P1-1 |
| Сироты сцен при удалении региона; `removeMarker` prune | P1-1 |
| `MixRecipe` v3: `clipEdits`, `enabled`, `pluginsExact`; writer минимальной версии; ленивая миграция | **P1-2** |
| Полные цепи сцен (builtin+external+clipPlugins): вставка недостающих, удаление лишних, `state`/params | **P1-3** |
| `persist=false` не пишет проект (структурные сцены/guard-откат/рендер) | **P1-3** |
| Warnings apply/capture → live-scene UI/отчёт | P1-3 (API) + P3-4 (UI) |
| Bypass per-plugin (builtin/external/clip/master) в сценах/рецепте/undo/reopen | **P1-2, P1-4** |
| Bypass временный per-track/инструмент/глобальный («что изменилось»), рендер без bypass | **P1-4** |
| Копирование/применение настроек плагина/цепи между сценами/регионами/треками (API + batch) | **P1-5** |
| UI bypass (тумблеры/banner), UI copy/paste/apply-to-regions, UI индикация сцен | **P3-2, P3-3, P3-4** |
| A3/(c) шины/посылы; A4/FR-MM-8/9 мастер-цепь+метр; A5 `mix.json` GUI; C1–C3 UI-долги | P3-1 |
| Автоматизация pan/master + режимы + лейн; фаза 2 параметры плагинов | P2-1, P2-2 |
| R6 follow-ups (`version`, фоновый замер, ошибки, прогресс/Cancel, ±1 мс/NFC, dither); живые метры | **P4-1** (доставлено `efd5a36`), **P4-2** (доставлено `36f2f9a`) |
| A/B эталона (FR-AB-1…5): доставлен в коде (`d94d6c8` + `bf40b03` + `922a110`), ручная приёмка `[4-3c]` pending | **P4-3** (доставлено `922a110`) |
| Per-session mastering settings, `MasteringSettingsDialog`, FR-MM-10 UI, путь −13.5 LUFS (hold-back caveat), R6-9 dither off at 24-bit; FR-MM-15: каркас `PLUGIN_SET.md` + кандидаты §4 (on-site pending, P5-1) | **P4-4** (доставлено `804fac8`) |
| Open — подготовка концертной сессии без старта записи (FR-CAP-28) | **concert-prep** (доставлено `4f71621`) |
| Фейдеры: колесо/тонкий drag 0.1 дБ, один жест = undo/save (FR-MX-9) | **concert-prep** (доставлено `4f71621`) |
| Моно-VU: одна колонка для моно-стрипа (дефект FR-MET-1) | **concert-prep** (доставлено `4f71621`) |
| Стерео-спред/ширина: универсальный Haas/doubler/widener (трек/шина/мастер, mono-safe); внешний плагин + свой отдельный плагин-проект; FR-MM-17, D34 | **P5** (backlog, внешние + свои плагины) |
| Retake финализированного концертного тейка («Начать запись заново?», та же папка, чужие файлы целы) | **concert-retake-collapse** (доставлено `061a89e`; FR-CAP-29) |
| Сворачивание панели Inputs/Tracks (шеврон, 30 px, `ui.inputsCollapsed`) | **concert-retake-collapse** (доставлено `061a89e`; FR-MX-10) |
| Recorder prealloc delta (хвост не накапливается, выделяется дельта) | **Recorder reliability hotfix** (§2b, доставлено `5bec73a`; FR-CAP-30) |
| Stopped-channel guard в концертном тейке (не обрезать активные каналы) | **Recorder reliability hotfix** (§2b, доставлено `5bec73a`; FR-CAP-31) |
| Mentor (out-of-app opencode агент + skill, `context.json` export, verifier, 5 acceptance) — FR-MM-16, NG12 | **R7-1/R7-2/R7-3** (доставлено `338ca03`; §5.7; ручной прогон acceptance pending) |
| In-app Assistant / встроенная модель (NG12) | **отдельным решением владельца** (правка NG12; не v1) |

## 7. Дорожная карта, зависимости, приоритеты

| Шаг | Пакет | Приоритет | Зависит от | Оценка | Комментарий |
|---|---|---|---|---|---|
| 0 | P0-1 FX-clip bugfix | **P0** | — | M | можно релизом-заплаткой сразу; разблокирует UX редакторов |
| 1 | P0-2 окна (FX+Markup) | P0 | P0-1 | L | раздвинуть окно → увидеть плагин целиком (P0-1 `fit`) |
| 1 | P0-3 persist scenes toggle | P0 | — | S | независимо, можно параллельно |
| 1.5 | P0.5 локализация UI (EN/RU) | P0/P1 | P0 | L/XL | **доставлено `c8c35b7`** (2026-12-18); EN дословно = текущие строки; P0.5-1…5; миноры — HANDOFF §7.9 |
| 1.6 | P0.5b локализация ошибок/сообщений движка (архитектура (b): `EngineStatusText`, `Engine_*` 395) | P0/P1 | P0.5, P1-2 | L (3 пакета) | **доставлено `bcf2837` / `5c937d1` / `a922bbe`** (2026-12-24): 13 + 177 + 205 `Engine_*`, RU-словарь аргументов, `where: reason`, guard идемпотентности; ревью `approve with comments`; ASan 12/12 на `17c2f65`/`8434a64`/`2af7021`; unit 282 / 272 100, integration `engine status i18n` 1/1 (98); ручная приёмка `MANUAL_TEST_I18N.md` §8 — pending; остаток — follow-up'ы §1.5b; §5.4z11 |
| 2 | P1-1 multi-clip/verify/WavExport/clip API | P1 | — | L | **доставлено `e12d9f2`** (2026-12-18); фундамент данных; независим от окон |
| 3 | P1-2 MixRecipe v3 | P1 | P1-1 (clip API) | M | **доставлено `e12d9f2`**; контракт для P1-3…P1-5, P2 |
| 4 | P1-3 точные сцены + persist=false | P1 | P1-2 | XL | **доставлено `e12d9f2`**; ядро «плагины посценно»; резать на a/b |
| 5 | P1-4 bypass (per-plugin + monitoring) | P1 | P1-2, P1-3 | L | **доставлено `e12d9f2`** (API + UI FxPanel/MixerPanel); миноры — HANDOFF §7.10 |
| 5 | P1-5 перенос настроек/цепей (API) | P1 | P1-2, P1-3 | M/L | **доставлено `e12d9f2`**; UI-команды/пикер — P3-3 |
| 6 | P2 автоматизация | P2 | P1-2 (поля v3) | XL | **P2-2a plugin parameter automation core — доставлено merge `a666dee`** (ветка `feat/p2-2a-plugin-automation-core` от `becd934`: `0ee88b9` + test fixes `dcb3063`/`2b07f75`; ревью `approve with comments` на `0ee88b9`; гейт 2 на `2b07f75` Release 12/12 `375.97 s` + ASan 12/12 `434.23 s`; unit 243 / 183 904, `automation:*` 29/29 (1450), регресс 100/100 (4846)), §3: `PluginParameterMap.h`, listing builtin/external на треках/bus/мастере, `get/set/clearPluginParameterAutomation`, plugin-kind point CRUD, static guards, render ≥ 1 дБ; scope v1 — эффекты, clip-плагины/инструменты вне; **P2-2c recipe v5 (`pluginAutomation[]`) — доставлено merge `56ca1ba`** (ветка `feat/p2-2c-recipe-v5` от `main` `11fed4f` (код-база `a666dee`): `985aac9` + фикс `1fdba0d`; ревью `approve with comments` на `985aac9` → дельта `approve with comments` на `1fdba0d`; гейт 2 на `1fdba0d` Release 12/12 `381.80 s` + ASan 12/12 `438.99 s`; unit 244 / 184 132, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `automation:*` 29/29 (1451), `plugin transfer*` 13/13 (462)), §3: `pluginAutomation[]` scope track/bus/master, builtin/external identity, 10 000 точек/1000 entries, minimal writer v1–v4 байт-в-байт, capture, apply keep-set/deferred-проверка, сцены v5, `--apply-mix`/`MixFileModel` v1..v5; далее **2b** write-on-move → **2d** UI → **2e**; новая dmg — после 2d/решения. **P2-2b plugin parameter write-on-move — доставлено merge `8ea56b9`** (ветка `feat/p2-2b-plugin-write` от `main` `374a057`: `c355aee`; ревью `approve with comments` на `c355aee`; гейт 2 на `c355aee` Release 12/12 `385.04 s` + ASan 12/12 `444.56 s`; unit 244 / 184 132, `automation:*` 33/33 (1741), `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1831), `plugin transfer*` 13/13 (462)), §3: `begin/update/endPluginAutomationWrite`, `isPluginParameterAutomationRecording`, `getPluginParameterAutomationValue`; пасс = одна undo `Automation pass` + один save; трек-плагин делит `Track::automationMode`; master plugin write запрещён; touch/write punch-out, latch до stop, play-start punch-in; linked-pair member plugin write разрешён; **P2-2d plugin parameter UI — доставлено merge `4735bd4`** (ветка `feat/p2-2d-plugin-ui` от `main` `e5ec6f4` (UX-спека `docs/UX_AUTOMATION.md`): `added2b` + `a727faf` + `e9cd17a` + `e9184eb`; ревью `changes requested` на `a727faf` (B1, M1 54 px, миноры) → `approve with comments` на `e9cd17a`; гейт 2 на `e9184eb` Release 12/12 `387.21 s` + ASan 12/12 `448.98 s`; unit 245 / 185 437, `automation:*` 37/37 (2 032), `fx panel*` 2/2 (174), `automation fx picker:*` 1/1 (41)), §3: FX-чип `FX ▾` + поповер, plugin-лейн (normalized 0..1, 2-строк. gutter, readout), master-plugin без write/`WR` (`Auto_MasterPluginNoWrite`), builtin `ParamRow` 54 px + `AUTO`/`WR` + write-on-move drag (B1 — отказ не проваливается в static), external `[Editor][Automation]` (редактор hide, не destroy) + строки 28 px, микшер `AUTO` min 24 px / скрыт < 54 px, 10 новых ключей #40–#49 (49 `Auto_*`); **P2-2a–2d доставлены, 2e — docs-пакет**; далее **2e** → P2-1e; новая dmg — по решению (после 2d/2e). **P2-1d lane UI — доставлено merge `f52f156`** (`feat/p2-1d-lane-ui`: `ef80e71` + фикс `553e40c` от `689e42c`; дельта-ревью `approve with comments` на `553e40c`; гейт 2 на `553e40c` Release 12/12 `370.91 s` + ASan 12/12 `427.92 s`), §3: лейн 64 px + master-лейн, snap, точки/Bézier, point API, live-пасс, `AUTO`/`WR`-бейджи, 39 ключей `Auto_*`; **P2-1 (1a–1d) в `main`**; далее **1e** верификация/приёмка → P2-2; dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance. **P2-1b modes/write-on-move — доставлено merge `1fdc21e`** (`feat/p2-1b-modes-write`: `110f773` + фикс `5e77759` от `03f9712`; дельта-ревью `approve with comments` на `5e77759`; гейт 2 на `5e77759` Release 12/12 `371.60 s` + ASan 12/12 `421.95 s`), §3: per-track режимы, write-on-move (пасс = одна undo `Automation pass`), offset-жесты pan/мастера, WR-бейдж, 4 ключа `Auto_*`; далее **1d** lane UI → **1e** → P2-2; install нового — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance. **P2-1c recipe v4 — доставлено merge `08f37c4`** (`feat/p2-1c-recipe-v4`: `85f0e63` от `f7e73a7`; ревью `approve with comments`; гейт 2 на `85f0e63` Release 12/12 `363.30 s` + ASan 12/12 `415.24 s`), §3: `panAutomation[]`/`masterAutomation`/`pairAutomation[]`, дубли запрещены, захват пары, cheap P2-1a fixes; далее **1b** режимы/write-on-move → **1d** lane UI → **1e** → P2-2; install нового — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance. **P2-1a automation core — доставлено merge `f95bbd2`** (`feat/p2-1a-automation-core`: `8e5cad0` + фикс `b8fd611`; ревью `approve with comments` на `b8fd611`; гейт 2 на `b8fd611` Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`), §3: track volume/pan, master volume/pan, linked-pair, master mute wins, orphan warning, static guards, undo/redo fix; далее **1c** рецепт v4 → **1b** режимы/write-on-move → **1d** lane UI → **1e**; P2-2 plugin-параметры — позже; install новой сборки — dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance |
| 6 | P3-1 шины/мастер/mix.json UI | P2/P3 | P0-2, P1 | XL | **доставлено `4bc00dc`** (2026-12-19): шины/посылы/return, мастер + LUFS/TP, `mix.json` Save/Load; миноры §7.12 |
| 7 | P3-2/3/4 UI новых требований | P2/P3 | P1-4/P1-5/P1-3, P0-2 | L+ | **доставлено**: base `4bc00dc` (P3-4 pure `SceneBadgeModel`, ключи P3-3) + остаток P3-3/P3-4 UI merge **`76cbf02`** (`14d4f7c` + фикс `0f4b37d`), ревью 1 `changes requested` (B1, M1–M8) → дельта **`approve with comments`** на `0f4b37d`; гейт 2 на `0f4b37d`: Release **12/12** (`334.23 s`) + ASan **12/12** (`384.92 s`); локально fast-set 3/3, unit 216 / 82 768, targeted integration 28/28 (1053), `add_test`=12; **P3 полностью закрыт**; follow-up'ы (M-A пустая цепь-очистка и др.) — `EPIC9_GAPS.md` §5.4v, `HANDOFF_MIX_MASTERING.md` §7.13; dmg/install P3+concert-prep — выполнено devops (2026-12-19), installed — awaiting owner acceptance |
| 8 | P4 R6/A-B/метры/набор | P3 | P3-1 (GUI мастера) | XL | **P4-4 per-session mastering settings и диалог доставлены merge `804fac8`** (`feat/p4-4-mastering` от `main` `b707f37`, UX-спека `docs/UX_MASTERING_SETTINGS.md`: `40a3902` + фиксы ревью `075f7c4`, `57a6f4d`; 21 файл, +3 459/−121; ревью `changes requested` → `changes requested` → `approve with comments` на `57a6f4d`; ASan на `57a6f4d` 12/12 `513.82 s` (105; сборка 1 377 s); unit 271 / 193 303; `mastering settings:*` 10/10 (454); регресс 150/150 (10 131)) — `MasteringTargets.h`, свойство `rrsMasteringTargets`, precedence CLI > session > defaults, `MasteringSettingsDialog` + тулбар/меню, 28 ключей EN/RU; R6-9 resolved (dither off at 24-bit); `PLUGIN_SET.md` (кандидаты TBD); **P4 (P4-1..P4-4) полностью доставлен в коде, ручная приёмка P4 pending у владельца**; §5; **next P5** → P0.5b → R → агент; ранее **P4-3c reference A/B panel UI доставлено merge `922a110`** (`feat/p4-3c-ab-ui` от `main` `cd0da4f`, UX-спека `docs/UX_AB_REFERENCE.md`: `6de5706` + фиксы ревью `c4384e9`, `9996aad`, `c5bd920`; 16 файлов, +4 053/−6; ревью `changes requested` ×3 → `approve with comments` на `c5bd920`; ASan на `c5bd920` 12/12 `503.35 s` (105; сборка 1276 s); unit 267 / 189 349; targeted 104 / 8 740; B1 2 / 43) — `ReferenceAbPanel` (бар 56 px, provenance, span, `MIX↔REF` + `T`, `Measure`/`Cancel`, deltas/meta), `AbReferenceUiModel.h`, 38 ключей `Ab_*`, Session LevelMeasurer UAF фикс; **P4-3 полностью доставлен в части кода (P4-3a `d94d6c8` + P4-3b `bf40b03` + P4-3c `922a110`), ручная приёмка `[4-3c]` pending**; §5; **next P4-4** → P5; ранее **P4-3b reference A/B core доставлено merge `bf40b03`** (`feat/p4-3b-ab-plugin` от `main` `d94d6c8` (P4-3a модель `d94d6c8`): `a56a8c5` + фиксы ревью `a755850`, `858b600`, `b3642ec`; ревью `changes requested` ×3 → `approve with comments`; ASan на `b3642ec` 12/12 `492.68 s` (105; сборка 1140 s); unit 258 / 185 834; `A/B reference:*` 16/4 753; регресс зелёный) — `AbReferencePlugin`/`AbCrossfade.h`, read-only streaming sync, attenuation-only match, post-master transform, background measurement с offline isolation/restore, Edit lock `rejectAbMeasurementMutation` (207), `Session` API, `"ab"` в отчёте по явному snapshot; §5; **next P4-3c UI A/B** → P4-4; ранее **P4-2 доставлено merge `36f2f9a`** (`feat/p4-2-render-hardening` от `main` `524bd32`: `e8a5dae` + фиксы `2d63dde`, `99b3a66`, `e0f07df`, `fa5f1be`; ревью `approve with comments` → `changes requested` ×3 → `approve with comments`; ASan на `fa5f1be` 12/12 `466.22 s` (105); unit 252 / 183 573; `region export*, WavExport*` 13/13 (322); регресс 95/95 (4 843)) — CLI validation, `--tracks` для session/regions, progress/Cancel, NFC + ±1 мс, P4-1 m2/m4/m6; §5; **next P4-3 A/B** → P4-4; ранее **P4-1 доставлено merge `efd5a36`** (`feat/p4-1-meter-report` от `0c91e0c`: `db548c0` + `c6f3813` + `bd0a231`; ревью `approve with comments` → дельта `approve with comments` → тест-миноры; ASan на `bd0a231` 12/12 `457.68 s` (105); unit 246 / 183 268, `mastering render*` 7/7 (168)) — LUFS-M, `masterChain[].version`, фоновый замер/отчёт, `ok`/`measureError`/`installPairAtomically`; R6-6/R6-9 open |
| 8.5 | **concert-prep**: Open (FR-CAP-28), фейдеры 0.1 дБ (FR-MX-9), моно-VU (FR-MET-1) | **P1** (вечер 2026-12-19 — новый концерт) | `main` `76cbf02` (P3 полностью закрыт) | M | **доставлено merge `4f71621`** (`d390741` + фикс `2caa5d0`, `approve` на `2caa5d0`); гейт 2 на `2caa5d0`: Release 12/12 (`341.26 s`) + ASan 12/12 (`390.72 s`); локально fast-set 3/3, unit 219 / 83 231, integration `concert Open*,concert recording*` 8/172, `add_test`=12; ревьюер `concert Open*` 4/4 (76); **установлено devops (2026-12-19):** dmg `da877660…` (14 921 825 B), бинарь `1538df7d…` (32 201 984 B), `installed — awaiting owner acceptance` (GUI не запускался); rollback `…20261219T111459Z/` (бинарь `6d22210f…`, расхождение с ранее задокументированной `9ba8bdde…`); чек-лист `MANUAL_TEST_CONCERT_PREP.md`; open follow-up'ы — `EPIC9_GAPS.md` §5.4w |
| 8.6 | **concert-retake-collapse**: retake финализированного тейка (FR-CAP-29), сворачивание Inputs/Tracks (FR-MX-10) | **P1** (концерт 2026-12-19 вечера) | `main` `061a89e` (ветка `be13c87` от `f616862`) | M | **доставлено merge `061a89e`** (ревью `approve with comments` на `be13c87`, блокеров нет); гейт 2 на `be13c87`: Release 12/12 (`350.12 s`) + ASan 12/12 (`397.84 s`); локально fast-set 3/3, `check_ui_ascii --i18n` OK, `add_test=12`; integration на 105: `concert retake*` 2/89, `Inputs/Tracks panel: manual collapse*` 1/13; **dmg/установка — DONE (devops 2026-12-19):** dmg `134cceae…`, бинарь `4ce12769…`, installed — awaiting owner acceptance; чек-лист `MANUAL_TEST_CONCERT_PREP.md` §3a; open follow-ups — `EPIC9_GAPS.md` §5.4x |
| 1 | **Recorder reliability hotfix**: prealloc delta (FR-CAP-30) + stopped-channel guard (FR-CAP-31) | **P0** (после концерта 19–20.12.2026, **до P2**) | main `2fa9068` (инцидент 2026-12-19) | M | **доставлено merge `5bec73a`; установлено devops 2026-12-20** (`d1a2588` + фикс `6de3bc3`; дельта-ревью `approve with comments` на `6de3bc3`, блокеров/мажоров нет); гейт 2 на `6de3bc3`: Release 12/12 (`352.61 s`) + ASan 12/12 (`401.86 s`); локально unit 227 / 83 921, channel-lock 108/108, panel 29/29, Mac fast-set 3/3, `--i18n` OK, `add_test=12`; **dmg/установка — DONE (devops, 2026-12-20): dmg `76a148de…`, бинарь `f1a69853…`**; факты — `EPIC9_GAPS.md` §5.4y, план — §2b; приёмка — `MANUAL_TEST_CONCERT_PREP.md` §6 |
| 9 | **P5** стерео-спред/ширина (Haas/doubler/widener) + внешние/свои плагины | после P4/P0.5b | P3-1/P3-2 (есть), P2-2 (пер-секционно — позже), FR-MM-15 | L/XL | **P5-3.1 mono-check measurement — доставлено merge `3f0acce`** (ветка `feat/p5-3-mono-check` от `main` `45054a5`: `51962f8` + `3284b4c`; 8 файлов, +362/−1; новый `src/studio/MonoSum.h`; ревью `approve with comments` на `3284b4c`; ASan на `3284b4c` 12/12 `527.53 s`, targeted 41/5 376; unit 272 / 193 325; `STUDIO_SPEC.md` 1.36.0) — `monoSumIntegratedLufs`/`monoSumTruePeakDb`/`deltaStereoMonoLu` в `--measure` и `.report.json` `measured` (движковый 2-канальный метр на свёрнутом моно, dual-mono; UI-контрола нет); ранее **P5-0 docs доставлено (docs-only):** ADR 0006 Accepted, `MONO_CHECK.md`, `MANUAL_TEST_P5.md`, `STUDIO_SPEC.md` 1.35.0; **next P5-1 on-site + P5-3.4 (гайд/примеры) → P5-2**; P5-4 приёмка pending; решение владельца 2026-12-19 (D34, FR-MM-17, NG9 уточнён) |
| 10 | **Epic 8** — Arrangement UX (остаток) | после R7-1 | `EPIC8_GAPS.md` | M/L | **1a/1b/2 + input routing & recording semantics — delivered** (`3c710cc`/`a0b4dfd`/`d0359a4`; `871e6c1`…`f1a3180`); **фаза 3 (3a/3b) — код доставлен** merge **`678374a`** (`feat/e8-3a-runtime-diagnostics` от `e319528`: `ab6ed79` + фикс `05aaa7b`; 11 файлов, +1463/−8; новый `src/ui/RuntimeDiagnostics.h`; триада LAT/XRUN/CPU + статус-строка 28 px + компактный метр; `AudioEngine::getCpuUsagePercent()`/`getXRunCount()` без патча Tracktion) и merge **`6a80bec`** (`feat/e8-3b-input-meters` от `678374a`: `9949f5e`; 4 файла, +648/−51; новый `src/ui/InputMeterPairs.h`; `MeterPanel` IN на фиксированных аппаратных парах); ревью 3a `changes requested` → `approve with comments`, 3b `approve with comments`; ASan на `05aaa7b` 12/12 `538.47 s` (сборка 1477 s), на `9949f5e` 12/12 `533.89 s` (сборка 1473 s); unit 296 / 273 162 (`input meters*` 3/112), `runtime diagnostics*` 8/8 (384); ручная приёмка `MANUAL_TEST_EPIC8.md` `[3]` — pending у владельца; **фаза 4 (E8-4.1/4.2a/4.2b/4.3) — code complete** merge **`e82514c`** (`feat/e8-4-timeline` от `main` `7cc1c11`: `0c521f6`; 12 файлов, +1272/−46; новые `src/ui/TimeGridSnap.h`, `src/ui/TimelineRulerControls.h`; ревью `approve with comments`; ASan на `0c521f6` 12/12 `537.07 s` (сборка 1451 s); unit **304 / 273 813** (105; Mac 273 800); follow gate, seconds-grid snap 0.1/0.25/1 off-by-default + hairlines + snap chip, `[-][Fit][+]`; база R3-5 `d91b3b2`); ручная приёмка `MANUAL_TEST_EPIC8.md` `[4]` — pending у владельца; **фаза 5a — delivered in code** merge **`116a4dd`** (`feat/e8-5a-loop-core` от `7b58035`: `0bdd55c` + фикс `6d69c9c`; 8 файлов, +1825/−8; новый `src/studio/LoopRangeMath.h`; `Session` loop API `setLoopRange`/`clearLoopRange`/`getLoopRange`/`hasLoopRange`/`setLoopEnabled`/`isLoopEnabled`, guards recording/pass/concert/A-B, open reset `looping`/`recordingPunchInOut`, pure math 0.1 s min/clamp/resize/move/hitTest, record-pass safety Defects 1/2, 8 `Engine_*` EN/RU; loop не влияет на `WavExport`; дельта-ревью `approve`; ASan на `6d69c9c` 12/12 `557.05 s` (сборка 1492.21 s); unit **307 / 275 906**); **фаза 5b — delivered in code** merge **`cc9cc0c`** (`feat/e8-5b-loop-band` от `main` `2ebc069`: `2d86720` + фикс `831676a`; 11 файлов, +2038/−54; новый `src/ui/TimelineLoopBand.h`; 6 px band, handles 8×8, hit-строки y1..8, short-range split, `resolveGesture` controls → Shift → handle → marker → body → scrub; band paint под маркерами, idle 18 %/active 30 % + 2 px полоса; create/resize/`Alt`-move/toggle + ПКМ-меню; labels `y+9`; `record()` guard при `looping` `Engine_RecordWhileLooping` EN/RU, 1 engine + 8 `Timeline_Loop*` ключей; ревью 1-й раунд `changes requested` (M1 rollback-тесты, M2 marker/band приоритет) → `831676a` → дельта `approve`; ASan на `831676a` 12/12 `553.41 s`, unit **310 / 276 895**); **фаза 5c (punch-in/out) — delivered in code** merge **`e7781fd`** (`feat/e8-5c-punch` от `main` `415d04f`: `b02a3f0` + `9cf3210` + `6a4c58e` + `cf3b768` + `6b0f693`; 10 файлов, +4401/−17; новый `src/studio/PunchPlan.h`; pure punch plan, `Session` punch API/flag `recordingPunchInOut`, `record()` punch guards, prep split+mute в одной undo + авто-восстановление, полный авто-стоп, band-меню Arm/Disarm + `brand::error` рамка/`PUNCH` 7 px; ревью раунд 1 `changes requested` → `cf3b768` → дельта #1 `changes requested` → `6b0f693` → дельта #2 `approve`; ASan на `6b0f693` 12/12 `602.32 s`, unit **316 / 278 897**, integration **481**, targeted 51/51); **loop-record отложен (decision A)**; **фаза 5 code complete**; остаток — **5d** (manual `[5]`/финальная приёмка/опц. финальный dmg); ручная приёмка `[5]` — pending; **переустановка обязательна**; per-phase dmg не делать; чек-лист `MANUAL_TEST_EPIC8.md`; `STUDIO_SPEC.md` 1.44.0 |
| 11 | **R7 — mentor (opencode agent)** | после P5 | `EPIC9_GAPS.md` §5.7 | M | **Доставлено merge `338ca03`** (`feat/r7-mentor` от `main` `2a525b6`: `5d190fd` + фикс `130db15`; 17 файлов, +3 445/−4; ревью `changes requested` → `approve with comments`; ASan на `130db15` 12/12 `539.44 s`, targeted `mentor context*,concert session:*` 12/12 (310); unit 285 / 272 304, targeted 4/235, `test_verifier.py` 21 tests OK; `STUDIO_SPEC.md` 1.39.0) — R7-1 `context.json` v1 export (`--open-project <dir> --export-context [<file>]`, read-only, compile-time guide sha), R7-2 `mentor/opencode/` skill + read-only agent, R7-3 verifier + 5 acceptance cases (A1–A5, **ручной прогон с реальной моделью pending**, `MANUAL_TEST_AGENT.md`); in-app Assistant — отдельным решением (NG12); `JUCE_USE_CURL=0`; на 105 `qwen2.5vl:7b` без tool-calling — модель выбирает владелец; follow-up'ы — §5.7 |

**Релизная нарезка (предложение):** 0.1.4 — P0-1 (+P0-2/P0-3); P0.5 (EN/RU) — отдельный малый
релиз сразу после P0, до P1/P3 (доставлено `c8c35b7`, 2026-12-18); 0.1.5 — P1-1/P1-2; 0.2.0 — P1-3…P1-5 (появление v3); далее
P2/P3/P4 по шагам. **concert-prep** (Open + фейдеры 0.1 дБ + моно-VU) — малый отдельный пакет/релиз
сразу после закрытия P3 (`76cbf02`; приоритет — концерт 2026-12-19 вечера); **P5** (стерео-спред/ширина
и внешние/свои плагины) — backlog после P4/P0.5b/R. Каждый пакет — отдельный коммит(ы) с обязательным
ревью `approve`, гейт 2 12/12 (Release+ASan на Linux-боксе), локальный смоук, optional CI,
dmg/sha256 в доке после приёмки. `grep -c add_test CMakeLists.txt` = 12 на каждом шаге.

## 8. Влияние на 8 сцен `concert-2026-12-12`, новые сцены и релизы

- **Существующие 8 сцен** (`~/concerts/concert-2026-12-12/studio/mix/regions/1..8.json` и свойство
  `rrsMixScenes` в Edit) — **v1** (`"version": 1`), остаются нетронутыми: P0 меняет только настройки
  приложения (`ui.fxWindow*`, `ui.scenesFollowRegions`), P1-1/P1-2/P1-4/P1-5 не переписывают сцены при
  открытии/рендере/чтении. Применение v1-сцены = прежнее разреженное поведение (без удаления
  плагинов, `enabled` не трогается). `RegionSceneGuard`-снимок нового образца (v3 `pluginsExact`)
  используется только для отката транзитного рендера (в памяти, не персистится) — файлы сцен не
  меняются; `--export-regions` с v1-сценой даёт тот же результат, что до изменений (тест-регресс).
  **P1 доставлен (2026-12-18, `e12d9f2`):** живая студия концерта не трогалась; следующий
  операционный шаг — объединить Doob + new-bands сцены в одном Edit (копия, чек-лист
  `MANUAL_TEST_P1.md`).
- **Новые сцены** (`Store current mix as scene`, live-сцена при первом capture, copy/paste-сцены)
  получают **v3** (`pluginsExact:true`, полные цепи, `enabled:false` где выключено, `clipEdits`):
  переключение становится точным (лишние плагины удаляются). Старые сборки (0.1.3) **не смогут
  прочитать v3-сцену** (строгий парсер отвергнет `version: 3`) — поэтому миграция только явная:
  перезаписать сцену = нажать `Store current mix as scene`; делать это на боевом концерте — только
  осознанно, с бэкапом, и **не во время идущего рендера новых групп** (его не трогать).
- **Смешанный набор** v1/v3 сцен в одном концерте допустим: старые остаются разреженными, новые —
  точными; рекомендация после стабилизации P1-3 — пересохранить все 8 сцен по одной с проверкой
  рендера/репорта, но это отдельное действие владельца, не автоматика.
- **Релиз-рендер:** изменения схемы не требуют перерендера существующих `studio/Renders/release/`
  (v1-сцены читаются как раньше); `--verify` остаётся read-only и совместимым со старыми проектами
  (multi-clip проверки — аддитивные поля/чекбоксы). WavExport-фикс (temp+replace) меняет только
  поведение при существующем dest-файле — новые рендеры в чистую папку байтово те же по формату.
- **P0.5 (локализация EN/RU):** меняет только строки UI (`EN` дословно = текущие, RU-таблица в
  `src/ui/UiTranslationsRu.cpp`) и app setting `ui.language`; сцены, рецепты, рендеры, `raw/` и
  существующие EN-тесты не затрагиваются; `--apply-mix`/рендер/сцены не меняются.
- **Что не делать в рамках плана:** не открывать/не запускать ничего на `concert-2026-12-12`, не
  переписывать `mix/regions/*.json`, `session.tracktionedit`, `raw/`.

## 9. Риски и открытые решения (подтвердить владельцу)

1. **Точные сцены: удалять лишние vs disable.** План: удалять лишние плагины и вставлять недостающие
   (плюс `enabled:false` для выключенных) — честная цепь; минус: ре-инициализация VST при переключении
   и потеря состояния при нестабильном state (известное ограничение). Альтернатива (оставить и
   disable) дешевле, но оставляет «мёртвые» плагины в цепи. **Подтвердить:** удалять.
2. **Имя v3-флага** `pluginsExact` и семантика «отсутствие `enabled` в точной сцене = true» (иначе
   нельзя включить выключенный плагином сценой). Подтвердить при присвоении требований в спеке.
3. **P0-3 restore-поведение:** при включённом из настроек режиме следует ли применять сцену активного
   региона сразу (план: да, при restore; при ручном включении тумблера — старое поведение «ничего не
   меняет»). Подтвердить.
4. **Окна:** хранить позицию для FX и Markup (и опционально PluginBrowser/Routing); при смене
   размера главного окна — clamp (не пропорциональный ресайз). Подтвердить.
5. **Bypass-семантика:** `setEnabled(false)` движка (не внутренний bypass плагина); monitor-bypass
   никогда не трогает `rrsMonitorLimiter`/метр; снимается при `save()`/рендере/закрытии. Подтвердить.
6. **Совместимость вниз:** v3-сцены не читаются сборкой 0.1.3; ленивая миграция — только явная.
   Подтвердить отсутствие автоматической перезаписи старых сцен.
7. **Производительность сцен:** рост JSON на base64 state полной цепи (до 2 MiB/плагин/сцена);
   `RegionSceneController` не должен снимать полный снимок чаще, чем сейчас (debounce/`dirty`);
   при переключении структурных сцен возможны задержки message thread.
8. **Миноры/флейки:** существующие известные ограничения C1–C3 (не через undo правки в нативном
   редакторе; layout/changed-param маркеры state; GUI-визуал не в автотестах) остаются; тесты GUI —
   только ручные чек-листы.
9. **i18n-каталог (P0.5):** свой **компилируемый** каталог `TextKey` + макрос-список
   `RRS_UI_TEXT_KEYS` вместо `juce::LocalisedStrings` (без рантайм-файлов локализации; пропущенный
   ключ — ошибка компиляции; плейсхолдеры проверяются тестом). Подтвердить.
10. **Переключение языка:** `ui.language` применяется **после перезапуска** с prompt в настройках
    (живой переключатель без рестарта — вне scope). Подтвердить.
11. **`ui.language`:** значения `system|en|ru`, default `system`; `system` + локаль ОС `ru*` → RU,
    иначе EN; мусор → `system`; тесты всегда EN; только app `PropertiesFile` (не проект/рецепт).
12. **Граница v1 (EN/RU):** строки `src/ui/**` (~700–850) + чистые модели; ошибки `src/studio` —
    EN до P0.5b; CLI/логи/имена плагинов/токены `VST`/`AU`/`LV2`/`TRK`/`IN`/`FX`, `N/5` не
    переводятся; плюрализация — шаблонами `«X: {n}»`; RU-вёрстка: бюджеты длин — чипы 68 px,
    бейджи, кнопки 168 px, статус 22 px, измерение реальным шрифтом в unit; ручной чек-лист
    `MANUAL_TEST_I18N.md`.
13. **concert-prep — открытие без записи (FR-CAP-28) — доставлено (`4f71621`):** сессия,
    подготовленная через **Open** и закрытая без старта тейка, пишет `record.json`
    **`status: "planned"`** (cm DATA-04, `degradedReason` пуст, `repair.required=false`,
    `files[]`/`clips[]` пусты, `journal` `stop` planned; `cm import` отклоняет как
    `recording-planned`); тейк, начавшийся с 0 кадров, остаётся `failed`/`channel-error`.
    Ключи `Concert_OpenButton`/`Concert_OpenTip`/`Main_ConcertSessionOpened` в каталоге EN/RU.
    Major `deviceLost` на idle-подготовленной сессии (`2caa5d0`) — исправлен: сессия остаётся
    подготовленной (`planned`). Открытые follow-up'ы — `Enter`/`Esc` в `TextEditor`,
    `concertTakeStartedMs`/`concertLimitMinutes` не читаются (nit), destructor flush
    `InputsTracksPanel` (nit).
14. **concert-prep — фейдеры (FR-MX-9) — доставлено (`4f71621`):** `FaderDragMath.h` —
    notched-колесо 0.1 дБ за щелчок, плавный тачпад ×8 accumulate с остатком, mute-detent;
    относительный drag `anchorDb + deltaPixels × 0.1 дБ/px`, квантование 0.1 дБ, clamp; в
    микшере debounced save 400 мс на wheel burst, drag save на mouse-up, jump-to-click
    сохранён, при volume-кривой — `offsetTrackVolumeAutomation`; Inputs `WheelSlider` — 0.1 дБ,
    `setSliderSnapsToMousePosition(false)`, sens 1000, debounced save. Открытые пункты:
    `makeup` в диалоге не трогался (0.5 дБ, без колеса — ограничение); ранний транспортный
    Record после Open до `isConcertRecordingReady()` даёт «still initialising» (может
    понадобиться второе нажатие).
15. **P5 — стерео-спред и свои плагины (D34/FR-MM-17):** **P5-1 on-site выполнено (105 +
    macOS scan, 2026-12-24; кандидаты НЕ утверждены)** — x42-dpl v0.7.3 (TP ON −0.981 dBTP,
    state 459/460/455 B, `dpl:mono`, reopen/recipe, `monoSum` delta 0) и LSP 1.2.38 (`ovs=22`
    True Peak/24-bit, `boost=0` −1.000 dBTP, state 2183 B; ставить вместо apt 1.2.14); pending —
    редактор LV2 в GUI, `ffmpeg ebur128`, end-to-end −13.5 LUFS, LSP mac; **свой плагин P5-2 —
    локальный репо `raw-radio-studio-stereo` (`543f279`), macOS-сборка/тесты 16/119 329 (VST3/AU),
    remote/push — владелец, Linux/CI pending**; **ADR 0006 — Accepted**; **MONO_CHECK.md** —
    контракт моно-измерения; **P5-3.1 доставлен `3f0acce`**; **пакет R (аудит `~/concerts`) —
    reclaim не нужен (хвоста нет), очистка кандидатов — решение владельца**; не обещать
    пер-секционное применение до P2-2 и split-плагины на концертной сессии.

## 10. Вне scope

- Свой DSP **в ядре студии** (NG9, уточнено 2026-12-19: свои плагины — отдельные плагин-проекты,
  хостятся как сторонние и **не бандлятся**; P5), дистрибуция/контрольные суммы/упаковка (NG11;
  MP3 320 + ID3v2.3-компаньон микса — **в студии** с 2026-12-27, FR-MST-8, D35, ADR 0007),
  встроенный
  LLM/агент (NG12 — отдельный план `PLAN_MIX_GUI_AGENT.md` §4), бандлинг плагинов (NFR-L-5).
- Рекордер prealloc-tail (пакет R, `EPIC9_GAPS.md` §4.2 п. 20), CI-переоткрытие, перестановка
  плагинов drag-and-drop (reorder) и undo-группировка структурных сцен в одну транзакцию (можно
  follow-up), структурное создание/удаление шин в точном режиме (остаётся разреженным), MIDI-клип
  плагины, автоматизация параметров плагинов в первом проходе P2 (фаза 2 — отдельно).
- **P0.5:** языки кроме EN/RU, перевод логов/CLI, живой переключатель языка без рестарта,
  плюрализация `one`/`few`/`many`, формат чисел/дат (в рамках P0.5 — только EN/RU и шаблоны `X: {n}`).
- Изменения боевого концерта `concert-2026-12-12` и его рендеров.

## 11. Ссылки

- [`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md) §5a/§5b — очередь и долги C1–C3/A1–A8/R6.
- [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4k–§5.4q — статус доставленного и follow-up'ы;
  §4.2 п. 20 — рекордер prealloc-tail (вне плана).
- [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §1/§6.6/§7/§11 — состояние концерта,
  P0 и долги; [`UX_FX_WINDOW.md`](UX_FX_WINDOW.md) — спека FX-окна (fit-or-hide, drag/resize/P0-1/P0-2,
  P3-2…4); [`MIXING_GUIDE.md`](MIXING_GUIDE.md) §8–§9 — мастер/лимитер/сцены;
  [`STUDIO_SPEC.md`](STUDIO_SPEC.md) — NG9, FR-AUT/FR-MM/FR-AB/FR-LIM/FR-MST/MixRecipe;
  [`DEVELOPMENT.md`](DEVELOPMENT.md) — гейты и ревью; [`MANUAL_TEST_C1_C2.md`](MANUAL_TEST_C1_C2.md),
  [`MANUAL_TEST_C3.md`](MANUAL_TEST_C3.md), [`MANUAL_TEST_FX_WINDOWS.md`](MANUAL_TEST_FX_WINDOWS.md) —
  ручные чек-листы (новые — `MANUAL_TEST_I18N.md`, `MANUAL_TEST_C4.md`,
  `MANUAL_TEST_CONCERT_PREP.md` для concert-prep).
- P0.5 (i18n): `src/ui/UiLanguage.h`, `src/ui/UiText.{h,cpp}`, `src/ui/UiTranslationsRu.cpp`,
  `src/ui/EffectGuidance.h`, `src/ui/FxWindowModel.h`, панели `src/ui/` (`FxPanel`, `MarkerList*`,
  `MainComponent`, `InputsTracksPanel`, `PluginBrowser`, `RoutingPanel`, `MixerPanel`,
  `DevicePanel`, `PianoRoll`, `Timeline`, `Meter`, `Sidebar`, `CompactMeters`,
  `ConcertRecordDialog`), `tools/check_ui_ascii.py`, `MANUAL_TEST_I18N.md`;
  ошибки `src/studio` — **P0.5b** (§1.5b: `src/ui/EngineStatusText.{h,cpp}`,
  `src/ui/SessionStatusText.h`, `Engine_*` в `UiText.h`/`UiText.cpp`/`UiTranslationsRu.cpp`).
- Код: `src/ui/FxPanel.{h,cpp}`, `src/ui/FxWindowModel.h`, `src/ui/MainComponent.{h,cpp}`,
  `src/ui/MarkerListPanel.{h,cpp}`, `src/studio/RegionSceneController.{h,cpp}`,
  `src/studio/RegionExport.{h,cpp}`, `src/studio/Session.{h,cpp}`, `src/studio/MixRecipe.h`,
  `src/studio/MixRecipeApply.{h,cpp}`, `src/studio/WavExport.cpp`, `src/main.cpp`,
  `src/studio/AudioEngine.cpp`; пины: `third_party/JUCE/modules/juce_gui_extra/native/juce_NSViewComponent_mac.mm`
  (`[peerView addSubview:]`), `juce_audio_processors/utilities/juce_NSViewComponentWithParent.h`,
  `juce_audio_processors/format_types/juce_VST3PluginFormat.cpp` (mac `NSViewComponentWithParent`),
  `juce_core/native/juce_SharedCode_posix.h` (`FileOutputStream::openHandle` — O_RDWR без O_TRUNC),
  `third_party/tracktion_engine/.../tracktion_Plugin.{h,cpp}` (`setEnabled`/`isEnabled`),
  `tracktion_AudioClipBase.h` (`setGainDB`/`setPan`/`setOffset`/`setPitchChange`).
- Тесты: `tests/test_studio.cpp` (unit), `tests/test_integration.cpp` (integration);
  `grep -c add_test CMakeLists.txt` = 12.
