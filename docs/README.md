# Documentation

This directory holds the project documentation for `raw-radio-studio`.

## Specification

The canonical specification is **`STUDIO_SPEC.md`** (document version 1.23.0). It
defines the product vision, functional and non-functional requirements,
architecture, licensing, build/CI/release plan, and the Epic 0–9 roadmap with
acceptance criteria.

It is a living document, versioned in git and changed via PR only. It lives in
this repository at [`STUDIO_SPEC.md`](STUDIO_SPEC.md) so that the Corresponding
Source for each released tag is self-contained (see the spec's
licensing/corresponding-source section).

## Other documentation

- [`../README.md`](../README.md) — project overview, build, run, and license.
- [`USAGE.md`](USAGE.md) — step-by-step usage guide (plugins, presets, routing,
  cue mixes, stems/region export, concert recording, overdub takes, Monitor/trim/meters)
  using the actual UI names.
- [`USAGE_RU.md`](USAGE_RU.md) — Russian translation of the usage guide (the
  English [`USAGE.md`](USAGE.md) is authoritative if they diverge).
- [`../DEPENDENCIES.md`](../DEPENDENCIES.md) — pinned submodules, exact SHAs, and
  the JUCE 9 ↔ Tracktion Engine compatibility verdict.
- [`../CONTRIBUTING.md`](../CONTRIBUTING.md) — DCO sign-off and PR flow.
- [`DEVELOPMENT.md`](DEVELOPMENT.md) — the gate order for any change package (local
  Release + ASan `ctest` → CI → **mandatory code review `approve`** → owner
  acceptance on the Mac/hardware → commit/merge) and the definition-of-done
  checklist. Review is mandatory for code, tests and build/CI configuration;
  documentation is reviewed selectively.
- [`../NOTICE`](../NOTICE) — third-party inventory and licensing composition.
- [`EPIC2_GAPS.md`](EPIC2_GAPS.md) — Epic 2 deferrals and rationale, kept as
  history. The hard gap (**software cue mixes**, FR-MON-3/4) is marked
  **CLOSED in Epic 3**; the remaining Epic 2 *targets* are still tracked.
- [`EPIC3_GAPS.md`](EPIC3_GAPS.md) — Epic 3 items still open (basic cue-mix UI,
  on-hardware multi-output verification, real crashing-plugin scan test, basic
  preset management, transient region selection), so the epic is not silently
  marked complete.
- [`EPIC4_GAPS.md`](EPIC4_GAPS.md) — Epic 4 items still open (snap/grid/markers/
  tempo, automation, engine-CompManager comping, limited time-stretch UI, fade
  curve choice), and the OQ-2 time-stretch licence resolution.
- [`EPIC5_GAPS.md`](EPIC5_GAPS.md) — Epic 5 items still open (real MIDI
  controller / real VST3 instrument manual verification, basic piano-roll UX,
  asynchronous MIDI device list).
- [`EPIC6_GAPS.md`](EPIC6_GAPS.md) — Epic 6 (auto-update + packaging) still open.
- [`EPIC7_GAPS.md`](EPIC7_GAPS.md) — Epic 7 hardening / hardware acceptance; the
  ASan-before-release gate and the integration-suite flake.
- [`EPIC8_GAPS.md`](EPIC8_GAPS.md) — Epic 8 (Arrangement UX) phase plan and live
  status; **phase 1a delivered**, phases 1b/2/3/4/5 open.
- [`EPIC9_GAPS.md`](EPIC9_GAPS.md) — Epic 9 (concert pipeline: record → mix →
  master) live status; **stage R1 (read-only concert-master session import)
  delivered and accepted on the real `lissa-day-041226` (macOS, 2026-12-06)**,
  **stage R2-A (native cm-compatible recorder) and the owner's R2b overdub stage
  delivered (2026-12-06 … 2026-12-08)**, **the markup stage — authoring markers/regions
  (FR-CM-8) — delivered** (`9a11826` … `7d2bf2a`, `approve` on `7d2bf2a`, owner acceptance
  pending; **plus the ruler drag `a90782e`/`a1e4077`** on 2026-12-14), **R3 in progress** (user zoom/follow +
  `--bench-project` in, the SLA unmeasured), **R4 partly delivered** and **R4b's
  model half delivered** (routing model, persistence, presets, input `MON` bus;
  review chain `660b3fa` (`changes requested`) → `915bb86` → `94d5906` (**`approve`**) → cleanup
  `55de332`/`3c2e925` (**`approve` on `3c2e925`**),
  `EPIC9_GAPS.md` §7.2), the rest of R4/R4b and R5–R7
  open (R5/R6 have a first slice only — track volume automation, region render + export lock; and the
  headless mixing tools C8–C12 made the first real mix — `EPIC9_GAPS.md` §5.4j) — **R4/R5/R6 and R4b
  (routing matrix) have a written contract**
  (§3.11–§3.13, §3.15 + §4.10 of the spec) — the
  **soak gate not passed**; with the known limitations of every delivered stage
  (§4), the R1 acceptance evidence (§1.6), the R2/R2b test evidence (§2.5/§3.5),
  the monitoring incident (§3.6) and the resolved acceptance-fixture (G0)
  discrepancy (§6).
- [`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md) — Epic 9 task decomposition
  (stages R1…R7 + R2b/R4b, acceptance checklists, gates G0–G14 (+ G11a/G11b), risks).
- [`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md) — **the next stage's plan (not started)**:
  GUI mixing tools (FX chain, `EffectGuidance` hints, sends/buses, master section, `mix.json` in the
  GUI, automation editing), R6 (LUFS/TP meter, render normalisation, limiter in the offline render,
  delivery) and an in-app assistant agent with an external OpenAI-compatible LLM — packages,
  dependencies, acceptance criteria. **No requirement IDs yet** (a separate spec package).
- [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md) — план расширения студии до студийного уровня
  (P0, P0.5, P1–P5, включая новые требования владельца): **P0 доставлен**; **P0.5 i18n EN/RU
  доставлен** (`c8c35b7`); **P1 доставлен** (`e12d9f2`); **FX-фикс** (`833cf2f`); **P3 частично**
  (`4bc00dc`: шины/посылы/return, мастер + live LUFS/TP, `mix.json` GUI, pure `SceneBadgeModel`);
  **остаток P3 (P3-3/P3-4 UI) — доставлен** merge `76cbf02` (`14d4f7c` + фикс `0f4b37d`),
  дельта-ревью `approve with comments` на `0f4b37d`, гейт 2 на `0f4b37d` 12/12 (P3 полностью
  закрыт); открытые follow-up'ы (M-A и др.) — `EPIC9_GAPS.md` §5.4v; **concert-prep**
  (§4.5 — Open FR-CAP-28, фейдеры
  0.1 дБ FR-MX-9, моно-VU FR-MET-1) — **доставлено** merge `4f71621` (`d390741` + фикс
  `2caa5d0`, `approve` на `2caa5d0`, гейт 2 на `2caa5d0` Release 12/12 `341.26 s` + ASan 12/12
  `390.72 s`; локально unit 219 / 83 231, integration `concert Open*,concert recording*` 8/172);
  открытые follow-up'ы — `EPIC9_GAPS.md` §5.4w; установлено devops 2026-12-19 и вошло в сборку
  **`5bec73a`** — установлено devops 2026-12-20 (dmg `76a148de…`, 14 936 030 B, бинарь `f1a69853…`,
  32 225 024 B, `installed — awaiting owner acceptance`; rollback `…20261220T185225Z/` = прежняя
  `061a89e` (`134cceae…`/`4ce12769…`), ранее `…20261219T124659Z/`, бинарь `1538df7d…`; ранее
  `…20261219T111459Z/`, бинарь `6d22210f…` — расхождение с ранее задокументированной `9ba8bdde…`); **P5** (§5.5 — стерео-спред/
  ширина Haas/doubler/widener + внешние/свои плагины) — **backlog** (решение владельца
  2026-12-19, FR-MM-17/D34/ADR 0006 planned); **доставлено merge `061a89e`** (`be13c87`, от `f616862`; ревью `approve with comments` на
  `be13c87`, блокеров нет; гейт 2 на `be13c87` Release 12/12 `350.12 s` + ASan 12/12 `397.84 s`) —
  FR-CAP-29 retake финализированного концертного тейка + FR-MX-10 сворачивание Inputs/Tracks
  (`§4.6`); установлено devops 2026-12-19, позже вошло в сборку `5bec73a` (2026-12-20: dmg
  `76a148de…`, бинарь `f1a69853…`, `installed — awaiting owner acceptance`); **P2-1a automation core —
  доставлено merge `f95bbd2`** (`feat/p2-1a-automation-core`: `8e5cad0` + фикс `b8fd611`; дельта-ревью
  `approve with comments` на `b8fd611`; гейт 2 на `b8fd611` Release 12/12 `361.49 s` + ASan 12/12
  `413.34 s`; unit 230 / 84 016, integration `automation:*` 10/10 (422)); **P2-1c recipe v4 — доставлено
  merge `08f37c4`** (`feat/p2-1c-recipe-v4`: `85f0e63`; ревью `approve with comments`; гейт 2 на
  `85f0e63` Release 12/12 `363.30 s` + ASan 12/12 `415.24 s`): `MixRecipe` v4 (`panAutomation[]`,
  `masterAutomation`, `pairAutomation[]` по `pairId`; дубли запрещены; capture пары — один раз;
  cheap P2-1a fixes; unit 231 / 84 201, `mix recipe v4:*` 2/2 (196), `automation:*` 12/12 (472));
  **P2-1b modes/write-on-move — доставлено merge `1fdc21e`** (`feat/p2-1b-modes-write`: `110f773` +
  фикс `5e77759` от `03f9712`; дельта-ревью `approve with comments` на `5e77759`; гейт 2 на
  `5e77759` Release 12/12 `371.60 s` + ASan 12/12 `421.95 s`): per-track режимы, write-on-move
  (пасс = одна undo `Automation pass`), offset-жесты pan/мастера, WR-бейдж, 4 ключа `Auto_*`;
  unit 233 / 84 450, `automation:*` 20/20 (737), регресс 47/47 (2454)/13/13 (553); **P2-1d lane UI — доставлено
  merge `f52f156`** (ветка `feat/p2-1d-lane-ui`: `ef80e71` + фикс `553e40c` от `689e42c`; дельта-ревью
  `approve with comments` на `553e40c`; гейт 2 на `553e40c` Release 12/12 `370.91 s` + ASan 12/12
  `427.92 s`; гейт на `ef80e71` до фикса: ASan 11/12 — флейк `playback_selftest`, на `553e40c`
  прошёл — не канон): `AutomationLaneLayout.h`/`AutomationSnap.h`/`AutomationLaneModel.h`, point
  API, лейн в `MainComponent` (64 px, master-лейн, точки/Bézier, режимы, snap, live-пасс, orphan,
  `EditActionLock` `"automation"`, guard `isRecording()`, pair-лейн через pair API), `AUTO`/`WR`
  бейджи, 39 ключей `Auto_*`, fix `553e40c` M1/M2 (engine-parity 75 assertions, `layoutTrackFxRow`);
  **P2-1 (1a–1d) в `main`**; unit 241 / 183 835, `automation:*` 24/24 (1006), регресс 75/75 (2702);
  далее **1e** → P2-2; dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance; install новой сборки —
  dmg/install DONE (devops, 2026-12-21): сборка `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner acceptance (`5bec73a` не менялась); приёмка `5bec73a` владельцем pending; P4 →
  P5 → P0.5b после P2; спека **1.23.0**:
  FR-CAP-28, FR-MX-9, FR-MET-1 — delivered (`4f71621`); FR-CAP-29, FR-MX-10 — delivered (`061a89e`);
  FR-MM-17, D34 — backlog P5; **1.23.0** — P2-1b modes/write-on-move **доставлено** merge `1fdc21e` (`110f773` + фикс
  `5e77759`; unit 233 / 84 450; `automation:*` 20/20 (737); 4 ключа `Auto_*`); **1.22.0** — P2-1c
  recipe v4 **доставлено** merge `08f37c4` (`85f0e63`; дубли `automation[]`
  запрещены и для v1–v3; unit 231 / 84 201); **1.21.0** — P2-1a automation core **доставлено** merge `f95bbd2`
  (FR-AUT-1/2/5/7 partial; FR-AUT-2 correction, FR-AUT-3 per-track; unit 230 / 84 016; integration
  `automation:*` 10/10 (422)); **1.20.0** — FR-CAP-30 (prealloc delta + tail reclaim) + FR-CAP-31
  (concert channel lock) **доставлены** merge `5bec73a` (`feat/recorder-hotfix`: `d1a2588` + фикс
  `6de3bc3`; дельта-ревью `approve with comments`, блокеров/мажоров нет; гейт 2 на `6de3bc3`
  Release 12/12 `352.61 s` + ASan 12/12 `401.86 s`) и **установлены devops 2026-12-20** (dmg
  `76a148de…` 14 936 030 B, бинарь `f1a69853…` 32 225 024 B, `installed — awaiting owner
  acceptance`; rollback `…20261220T185225Z/` = прежняя `061a89e`); инцидент 2026-12-19
  `concert-19-12-2026` — `EPIC9_GAPS.md` §5.4y, `PLAN_STUDIO_LEVEL.md` §2b; полная сессия
  `~/concerts/concert-19-12-2026-full/` 10 ch 3:18:44 verify ok).
- [`UX_AUTOMATION.md`](UX_AUTOMATION.md) — P2 automation UX spec (lane 64 px, modes, write-on-move,
  snap; status: P2-1a core delivered in `main` (merge `f95bbd2`); P2-1c recipe v4 delivered in
  `main` (merge `08f37c4`); P2-1b modes/write-on-move delivered in `main` (merge `1fdc21e`;
  `110f773` + fix `5e77759`; review `approve with comments`; gate 2 on `5e77759` 12/12); 4 keys
  `Auto_BadgeWrite`/`Auto_NotPlayingHint`/`Auto_WriteFailed`/`Auto_PassRecorded` landed in 1b; P2-1d
  lane UI delivered in `main` (merge `f52f156`; `ef80e71` + fix `553e40c`; review `approve with
  comments` on `553e40c`; gate 2 on `553e40c` 12/12) with all 39 `Auto_*` keys; dmg/install
  `f52f156` DONE (devops 2026-12-21: dmg `3335bcd6…`, binary `51fd6e04…`) — installed — awaiting
  owner acceptance).
- [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md) — manual acceptance checklist for P2 automation
  (1a core — delivered merge `f95bbd2`; 1c recipe v4 — delivered merge `08f37c4`; 1b
  modes/write-on-move — delivered merge `1fdc21e`; 1d lane UI — delivered merge `f52f156`;
  1e pending; dmg/install DONE (devops, 2026-12-21): build `f52f156` (P2 1a–1d installed) — dmg
  `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B — installed — awaiting owner acceptance).
- [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) — the **operator handoff**: where we are
  (§1), the recorded concert `concert-2026-12-12` (§3), what was mixed and with which tools (§6.1–6.2,
  C8–C12), what is missing (§6.4), verification log (§10/§10a/§10b) and the starter prompt (§11).
- [`UX_FX_WINDOW.md`](UX_FX_WINDOW.md) — **C3 unified FX window — UX spec (implemented, C3 `160867c`)**:
  one Track/Clip FX window with built-in parameter guidance and an embedded native plugin editor,
  plugin picker and empty/missing/busy states; status/limitations — `EPIC9_GAPS.md` §5.4o.
- [`MIXING_GUIDE.md`](MIXING_GUIDE.md) — **practical mixing & mastering guide (Russian)**: delivery
  targets (−13.5 LUFS / TP ≤ −1.0 dBTP), channel chain and gain staging, raw Tracktion/AU parameter
  facts, role-by-role starting ranges, bleed/phase/room mics, reverb bus (Dragonfly), volume-only
  automation, master chain (incl. `AUPeakLimiter` and the true-peak hold-back caveat), scenes /
  recipe v2 / clip plugins / FX window, step-by-step workflow, the `concert-2026-12-12` worked
  example, sources and the "verify on our hardware" list.
- [`MANUAL_TEST_C3.md`](MANUAL_TEST_C3.md) — manual acceptance checklist for C3 (FX window Track/Clip,
  embedded editor, picker, limit 5, busy lock, size persistence, scenes/CLI); [`MANUAL_TEST_FX_WINDOWS.md`](MANUAL_TEST_FX_WINDOWS.md) —
  P0 manual checklist (fit-or-hide, draggable/resizable FX+Markup, persisted scenes);
  [`MANUAL_TEST_I18N.md`](MANUAL_TEST_I18N.md) — P0.5 manual checklist (EN/RU UI, `ui.language`,
  System/English/Russian, restart prompt, locale resolution, old settings);
  [`MANUAL_TEST_P1.md`](MANUAL_TEST_P1.md) — P1 manual checklist (exact plugin scenes v3, bypass
  per-plugin/monitoring, clipEdits, split/duplicate clip plugins, `--verify` multi-clip/return/
  relativeSources, WavExport replace, P1-5 API);
  [`MANUAL_TEST_C4.md`](MANUAL_TEST_C4.md) — P3 manual checklist (buses/sends/return/listen,
  master chain + live LUFS/TP/GR, limit 16, mix.json Save/Load, merged-scenes regression);
  [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md) — concert-prep manual checklist
  (planned/in progress: Open without starting the take, faders 0.1 dB wheel/fine drag, mono VU
  bars, stereo-width via an external plugin once P5 lands);
  [`HANDOFF_NEXT_SESSION.md`](HANDOFF_NEXT_SESSION.md) — compact handoff + orchestrator starter
  prompt for a new session; C1/C2 checklist —
  [`MANUAL_TEST_C1_C2.md`](MANUAL_TEST_C1_C2.md).
- [`adr/`](adr/README.md) — Architecture Decision Records. **0001** mixing &
  mastering in the studio (no own DSP, best-effort mix reproducibility, `cm`
  stays the deterministic reference); **0002** concert-master session import
  (read-only, file-based, markers → named regions, `<cm-project>/studio/`);
  **0003** native recorder instead of a supervisor over `cm-record`; **0004**
  cm-compatible recording format (RF64 from JUCE, `verify`/`repair` delegated);
  **0005** the recorder switch gate (soak parity before live concerts). They
  expand decisions D26–D31 in `STUDIO_SPEC.md` §12 (D32 fixes the routing matrix);
  requirements are FR-CM-*, FR-MM-*, FR-CAP-*, FR-MX-*, FR-MET-*, FR-LIM-*, FR-AUT-*,
  FR-MST-*, FR-AB-*, FR-RTM-*, NFR-MM-*, NFR-CAP-*, NFR-MX-* and NFR-MST-* in
  §3.9 / §3.10 / §3.11–§3.13 / §3.15 / §4.8–§4.10.
- [`RECORDING_CONCERT_RUNBOOK.md`](RECORDING_CONCERT_RUNBOOK.md) — **operator runbook (Russian)**: recording
  a live concert with the studio's native recorder through the GUI — disk space, input checks, the `Record`
  5–8 s before the first bar (start gap ~1.8 s), HUD/status reading, device loss, `cm-record verify`, backup.
- [`RECORDING_SOAK.md`](RECORDING_SOAK.md) — concert-recorder soak protocol and
  gate: 2 h × 18 ch and 3 h × 32 ch runs, metrics (xruns, lost frames, channel
  lengths, size, `cm-record verify`), the `kill -9` recovery drill, the separate
  ≥ 9 h RF64 drill, and the sign-off table. **Not yet run.**

Build runbook, compatibility notes, and CI/release notes will be expanded as
later epics land.
