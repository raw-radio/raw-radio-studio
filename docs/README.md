# Documentation

This directory holds the project documentation for `raw-radio-studio`.

## Specification

The canonical specification is **`STUDIO_SPEC.md`** (document version 1.47.1). It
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
- [`../DEPENDENCIES.md`](../DEPENDENCIES.md) — pinned submodules, exact SHAs, the
  JUCE 9 ↔ Tracktion Engine compatibility verdict, and the vendored LAME 3.100 encoder
  (MP3 export, LGPL-2.0-or-later, separate shared library).
- [`REBUILD_WITH_LAME.md`](REBUILD_WITH_LAME.md) — rebuilding / replacing the bundled
  `libmp3lame` shared library (macOS `.app`, `.deb`, AppImage), the licence texts it
  carries, the bundle guard `scripts/check-lame-bundle.sh`.
- [`adr/0007-mp3-encoding-lame.md`](adr/0007-mp3-encoding-lame.md) — ADR 0007 (D35,
  FR-MST-8): MP3 companion of mix renders — LAME 3.100 as a separate shared lib, own
  ID3v2.3 writer, verified 320 kbps CBR, default on.
- [`MANUAL_TEST_MP3.md`](MANUAL_TEST_MP3.md) — manual acceptance checklist for the MP3
  export (settings dialog, GUI/CLI renders, tags, duration, true-peak warning, library in
  the artifacts).
- [`AUDIO_PLAYBOOK.md`](AUDIO_PLAYBOOK.md) — audio processing playbook (EN): workflows, chains, XR18, pitfalls, verified numbers.
- [`DEV_PLAYBOOK.md`](DEV_PLAYBOOK.md) — repo work playbook (EN): build/tests/process/repo gotchas.
- [`SOURCES.md`](SOURCES.md) — registry of external sources and research behind audio decisions (EN).
- [`presets/`](presets/README.md) — machine-readable presets (concert mix, rap vocal, XR18 chains).
- [`../scripts/ops-audio/`](../scripts/ops-audio/README.md) — audio-pipeline ops scripts (analysis, recipes, measurement, release).
- [`skills/`](skills/) — agent skills `audio-playbook` and `studio-dev` (mirrored in `.opencode/skills/`).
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
  status; **0.1.9 polish (2026-12-29, merge `d12f43c`) closed 5c N1–N6** (close during a rolling
punch keeps the take, per-track coverage, punch junk policy; `stopRecording` teardown test)
and the 5a/5b m1/m2 + `Alt`-hover cursor; **phase 5c sync (2026-12-25)**: phases 1a/1b/2 delivered (2: `3c710cc`, `a0b4dfd`,
  `d0359a4`), input routing & recording semantics delivered (`871e6c1`…`f1a3180`, `a0b4dfd`,
  `d0359a4`; deferred shared-span trim/engine-switch), **phase 3 (3a/3b) delivered in code**
  (3a merge `678374a` — `ab6ed79` + fix `05aaa7b`, 28 px status strip LAT/XRUN/CPU + compact
  meter, `AudioEngine::getXRunCount()` without a Tracktion patch; 3b merge `6a80bec` — `9949f5e`,
  active input channels in fixed L/R pairs in `MeterPanel` IN; manual `[3]` pending; no per-phase
  dmg), **phase 4 code complete** (merge `e82514c`: `feat/e8-4-timeline` from `7cc1c11`:
  `0c521f6`; 12 files, +1272/−46; new `src/ui/TimeGridSnap.h`, `src/ui/TimelineRulerControls.h`;
  E8-4.1 follow gate, E8-4.2a/b seconds-grid snap + snap chip + hairlines, E8-4.3 ruler zoom
  controls `[-][Fit][+]`; base R3-5 `d91b3b2`; review `approve with comments`; ASan on `0c521f6`
  12/12 `537.07 s`; manual `[4]` pending; deviations from UX §7: no 4–400 px/s clamp, hairlines
  6 px / 0.55 alpha, split grid-only), **phase 5a delivered** (merge `116a4dd`:
  `feat/e8-5a-loop-core` from `7b58035`: `0bdd55c` + fix `6d69c9c`; 8 files, +1825/−8; new
  `src/studio/LoopRangeMath.h`; `Session` loop API `setLoopRange`/`clearLoopRange`/`getLoopRange`/
  `hasLoopRange`/`setLoopEnabled`/`isLoopEnabled`, guards recording/pass/concert recording/A-B,
  open reset `looping`/`recordingPunchInOut`, pure loop math 0.1 s min/clamp/resize/move/hitTest,
  record-pass safety Defects 1/2, 8 `Engine_*` keys EN/RU; loop does not affect `WavExport`;
  review round 1 `changes requested` (M1 dirty) → `6d69c9c`, delta review `approve`; ASan on
  `6d69c9c` 12/12 `557.05 s`; unit 307 / 275 906; manual `[5]` pending), **phase 5b delivered**
  (merge `cc9cc0c`: `feat/e8-5b-loop-band` from `main` `2ebc069`: `2d86720` + fix `831676a`;
  11 files, +2038/−54; new `src/ui/TimelineLoopBand.h`; 6 px band, `▼` 8×8 handles, hit rows
  y1..8, short-range split, `resolveGesture` controls → Shift → handle → marker → body → scrub;
  band paint under markers, idle 18 % / active 30 % + 2 px bar; create/resize/`Alt`-move/toggle
  + right-click menu; labels `y+9`; `record()` guard while looping (`Engine_RecordWhileLooping`
  EN/RU), 1 engine + 8 `Timeline_Loop*` keys; review round 1 `changes requested` (M1 rollback
  tests, M2 marker/band priority) → `831676a` → delta `approve`; ASan on `831676a` 12/12
  `553.41 s`, unit 310 / 276 895; manual `[5]` pending), **phase 5c delivered** (merge `e7781fd`:
  `feat/e8-5c-punch` from `main` `415d04f`: `b02a3f0` (probe E8-5c.0) + `9cf3210` + `6a4c58e` +
  `cf3b768` + `6b0f693`; 10 files, +4401/−17; new `src/studio/PunchPlan.h`; pure punch plan
  (min window 1.0 s, dead zone 0.5 s, rewind 1.0 s/threshold 0.1 s, eps 1e-6, effective window,
  split/mute plan, cursor zones, menu state/label rect), `Session` punch API (`Edit::recordingPunchInOut`
  flag, mutual exclusion with looping, guards, open reset), `record()` punch guards
  (range/short window/dead zone/concert/legacy-MIDI refused), prep split+mute in one undo
  "Punch in/out" with auto-restore on incomplete coverage, full auto-stop at punch-out (10 Hz),
  loop-band menu Arm/Disarm + `brand::error` frame/`PUNCH` 7 px + tooltip, 7 engine + 5
  `Timeline_Loop*` keys EN/RU; review round 1 `changes requested` (B1–B4) → `cf3b768` → delta #1
  `changes requested` (R1, M1–M6) → `6b0f693` → delta #2 `approve` (N1–N6 follow-ups); ASan on
  `6b0f693` 12/12 `602.32 s`, unit 316 / 278 897, integration 481, targeted 51/51; manual `[5]`
  pending; **reinstall required**), **loop-record deferred**
  (decision A: TE 3.5.0 gives 1 clip + hidden `_take_`/dupes/`<Deleted>`), phase 5 (5a/5b/5c)
  code complete, remaining phase 5: 5d docs/manual `[5]`/final acceptance/optional final dmg;
  plans E8-5.x; defaults: XRUN
  `--/unavailable`, compact status-line meter + `MeterPanel` pairs, loop gesture only in 6 px
  band, loop/punch model-driven only, **no per-phase dmg**. Manual checklist —
  [`MANUAL_TEST_EPIC8.md`](MANUAL_TEST_EPIC8.md). UX status block —
  `EPIC8_UX_SPEC.md`.
- [`EPIC9_GAPS.md`](EPIC9_GAPS.md) — Epic 9 (concert pipeline: record → mix →
  master) live status; **P0.5b engine error/message localisation (UI boundary, architecture (b),
  395 `Engine_*`, merges `bcf2837`/`5c937d1`/`a922bbe`) delivered** — engine stays canonical EN,
  RU UI localises at display time through `EngineStatusText`; manual acceptance per
  `MANUAL_TEST_I18N.md` §8 pending with the owner (§5.4z11); **P2-1 (1a–1e) fully delivered in
  code** (P2-1e verification/extra tests
  merge `fdf16e6`; `EPIC9_GAPS.md` §5.4z10) and **P4 (P4-1..P4-4) fully delivered in code**
  (P4-4 `804fac8`; manual acceptance owner-pending); **FR-MM-15 partial** — doc-verified candidate
  list in `PLUGIN_SET.md` §4 (on-site checks pending, P5-1); **P5-0 docs delivered** (ADR 0006
  Accepted, `MONO_CHECK.md` mono-check contract, `MANUAL_TEST_P5.md` skeleton) and **P5-3.1
  mono-check measurement delivered** (merge `3f0acce`: additive `monoSumIntegratedLufs`,
  `monoSumTruePeakDb`, `deltaStereoMonoLu` in `--measure` JSON and `.report.json` `measured`,
  engine 2-channel meter on the folded mono duplicated to L/R; FR-MM-17 partial); **P5-1 on-site
  done 2026-12-24** (105 + macOS scan: x42-dpl v0.7.3 master chain TP ON −0.981 dBTP, state
  459/460/455 B, `dpl:mono`, reopen/recipe, `monoSum` delta 0; LSP 1.2.38 `ovs=22` + `boost=0`
  −1.000 dBTP, state 2183 B; candidates still NOT approved — pending LV2 editor/GUI, `ffmpeg
  ebur128`, end-to-end −13.5 LUFS, LSP mac); **P5-2 own plugin — local repo
  `raw-radio-studio-stereo` (`543f279`)** (mono-safe M/S widener, macOS VST3/AU built, tests
  16/119 329; remote/Linux/CI/acceptance pending; not bundled); P5-3.4 guide updated
  (`MIXING_GUIDE.md` §6.1); P5-4 manual acceptance pending; **package R (audit `~/concerts`) —
  reclaim no-op, cleanup candidates pending owner**; **R7 mentor v1 (out-of-app) — delivered merge
  `338ca03`** (R7-1 `context.json` export, R7-2 `mentor/opencode/` skill + read-only agent, R7-3
  verifier `scripts/check-mentor-context.py` + 5 acceptance cases; FR-MM-16 partial; manual run
  with a real model pending — `MANUAL_TEST_AGENT.md`; in-app Assistant — separate owner decision,
  NG12; §5.7); **new dmg install 2026-12-30 (0.1.9, build `d27e1e4`/tag `v0.1.9-alpha`; 0.1.9 polish merge `d12f43c` — punch close/coverage safety N1–N6, reopen B1–B4, automation nits C1–C8, loop m1/m2/Alt-hover, MP3/CI LAME guard; dmg `dist/raw-radio-studio-0.1.9-macos-arm64.dmg` — 15 646 771 B, mtime 2026-12-30 02:12:01 MSK, sha256 `5fae52d4c812984a2c08fed810df0ebfb665c2088c8998b5e0b1ac758622cd94`, `hdiutil verify` VALID, guard `check-lame-bundle.sh` OK, `LICENSES/` (LAME) + `REBUILD_WITH_LAME.md` in dmg; binary `2e384078…` 33 559 936 B, `--version` 0.1.9; clean `git archive` snapshot, fast-set 3/3, build 6279 s, ccache 37.61 %; atomic swap, quarantine removed (`xattr -lr` empty), GUI not launched; rollback `…20261229T231213Z/` = 0.1.8 `11eca61e…`; two most recent rollbacks kept (0.1.7 + 0.1.8), oldest 0.1.6 removed; AppImage 0.1.9 (105) `raw-radio-studio-0.1.9-x86_64.AppImage` 17 422 840 B sha256 `402ea15b…`, `--version` 0.1.9, `.deb` 14 042 278 B sha256 `25f39d42…`)** — installed, **awaiting owner acceptance**; previous dmg install 2026-12-28 (0.1.8, build `b3591b5`/tag `v0.1.8-alpha`; automation lane Bézier handles fix merge `3b8f2a5` — two in/out handles per selected point; dmg `dist/raw-radio-studio-0.1.8-macos-arm64.dmg` — 15 642 590 B, mtime 2026-12-28 15:25:12 MSK, sha256 `68d9ba10000d900cf816f481ef6f08dc34725ff68783cd2444db27aacf621485`, `hdiutil verify` VALID, guard `check-lame-bundle.sh` OK, `LICENSES/` (LAME) + `REBUILD_WITH_LAME.md` in dmg; binary `11eca61e…` 33 559 104 B, `--version` 0.1.8; clean `git archive` snapshot, fast-set 3/3, build 3668 s, ccache 37.12 %; atomic swap, quarantine removed (`xattr -lr` empty), GUI not launched; rollback `…20261228T122533Z/` = 0.1.7 `cc27772a…`; AppImage 0.1.8 (105) `raw-radio-studio-0.1.8-x86_64.AppImage` 17 426 936 B sha256 `d2614771…`, `--version` 0.1.8, `.deb` 14 014 464 B sha256 `4865a6d4…`)** — installed, **accepted by the owner 2026-12-29**; previous dmg install 2026-12-27 (0.1.7, build `bdafaf5`/tag `v0.1.7-alpha`; MP3 export merge
  `fe4632f` — LAME 3.100 shared lib `libmp3lame.0.dylib` in `Contents/Frameworks`, ID3v2.3,
  320 kbps CBR; dmg `dist/raw-radio-studio-0.1.7-macos-arm64.dmg` — 15 641 339 B, mtime
  2026-12-27 21:08:14 MSK, sha256 `d56a348a817b3b02e1db8373667e07c6e88dbd4fe96ccaeec70ce7c0cdf15b25`,
  `hdiutil verify` VALID, guard `check-lame-bundle.sh` OK, `LICENSES/` (LAME-LGPL-2.0/LGPL-2.1/
  LAME-LICENSE-NOTE) + `REBUILD_WITH_LAME.md`; binary `cc27772a…` 33 559 104 B, `--version`
  0.1.7; clean `git archive` snapshot, fast-set 3/3, build 2417 s, ccache 36.18 %; atomic swap,
  quarantine removed (`xattr -lr` empty), GUI not launched; rollback `…20261227T180830Z/` =
  0.1.6 `83e48d44…`; headless MP3 smoke on the installed binary: `mix.mp3` 9 257 445 B, mp3
  48 kHz stereo 320 kbps 231.432 s, ID3v2.3 tags, LUFS −14.1 / TP −1.0 dBFS)** — installed,
  accepted; **0.1.6, 0.1.7 and 0.1.8 accepted by the owner on the installed builds;
  automation lane Bézier handles fix (0.1.8, merge `3b8f2a5` — two in/out handles per selected
  point, TE single-scalar segment limitation) accepted; 0.1.9 polish (merge `d12f43c`, 2026-12-29
  — punch close/coverage safety N1–N6, reopen B1–B4, automation nits C1–C8, loop m1/m2/Alt-hover,
  MP3/CI LAME guard; review `approve with comments` → `6826b2f` → delta `approve`; Mac fast-set
  3/3 unit 324, Linux Release 12/12 `534.29 s` + ASan 12/12 `649.07 s`, integration 513,
  `punch*` 37/1052, `recording session reopen*` 7/493, `automation:*` 46/2509, `*MP3*` 6/312)
  merged in `main` — installed 0.1.9 (devops 2026-12-30), **awaiting owner acceptance** (`MANUAL_TEST_P2.md` §3d `[2-1d]`,
  `MANUAL_TEST_EPIC8.md` `[5]`, `EPIC9_GAPS.md` §5.4z14/§5.4z15, `EPIC8_GAPS.md` phase 5;
  spec **1.47.1**); **owner decisions (2026-12-27/28/29): Epic 10 / external devices postponed
  (FR-RTM-15 stays cancelled), loop-record deferred, XR18 two-pass scheme, knowledge hub stays
  EN markdown** (`AUDIO_PLAYBOOK.md`); **AppImage 0.1.9 (105)** — `raw-radio-studio-0.1.9-x86_64.AppImage` 17 422 840 B, mtime 2026-12-30 02:12:40 MSK, sha256 `402ea15b4d8889f5b928d7b42495cbffb95d8ca364ff7ab828c1f66605f011e9`, `--version` 0.1.9, `usr/bin/raw-radio-studio` 39 672 504 B sha `c9a31e7f…`, `usr/lib/libmp3lame.so.0` 333 688 B sha `7d992169…` + `usr/share/doc/raw-radio-studio/LICENSES/` (LAME) + `REBUILD_WITH_LAME.md` inside, NEEDED `libmp3lame.so.0`, RUNPATH `$ORIGIN/../lib`, `nm` без `mpg123_*`, built with guard; `.deb` 14 042 278 B, mtime 2026-12-30 02:12:49 MSK, sha256 `25f39d425d8743858ed91d5ef0bbcfd3d89f969c93f4b79eae8c3ae8b03f0743` (`usr/lib/raw-radio-studio/libmp3lame.so.0` 344 632 B sha `3c1120ad…`, `LICENSES/LAME-*` + `REBUILD_WITH_LAME.md` + `NOTICE`) (both in `~/projects/raw-radio/artifacts/`); previous **AppImage 0.1.8 (105)** — `raw-radio-studio-0.1.8-x86_64.AppImage` 17 426 936 B sha256 `d2614771…`, `--version` 0.1.8, `usr/lib/libmp3lame.so.0` + `LICENSES/` (LAME) + `REBUILD_WITH_LAME.md` inside, built with guard; `.deb` 14 014 464 B sha256 `4865a6d4…` (both in `~/projects/raw-radio/artifacts/`); previous **AppImage 0.1.7 (105)** —
  `raw-radio-studio-0.1.7-x86_64.AppImage` 17 418 744 B sha256 `dc71aee7…`, `--version` 0.1.7,
  `usr/lib/libmp3lame.so.0` + `LICENSES/` (LAME) + `REBUILD_WITH_LAME.md` inside, built with
  guard; `.deb` 14 023 146 B sha256 `52660c9a…` (both in `~/projects/raw-radio/artifacts/`);
  previous install 2026-12-27 (0.1.6, build `a9415cd`/tag `v0.1.6-alpha`; dmg `5a59c327…`
  15 423 291 B, binary `83e48d44…`; automation lane UX fix + linked-pair fader/pan/wheel trim
  `8b836d4`) — history; earlier install 2026-12-26 (0.1.5, build `c0e30bd`/tag `v0.1.5-alpha`;
  dmg `3ee00f4b…`, binary `17c660aa…`, recording-session reopen fix `7577cca`; owner concerts
  `concert-19-12-2026` and `concert-19-12-2026-full` recovered headless, verify `ok:true`
  tracks 13/10, clips 13/13 and 10/10) — history; earlier 2026-12-25 (0.1.4, build
  `aed06c0`/code `v0.1.4-alpha`, dmg `c42ec699…`, binary `b90c55e0…`, contained the
  recording-session reopen bug) — history; earlier 2026-12-24 (0.1.3, build
  `a1dbdf4`/code `a922bbe`) — history;
  **stage R1 (read-only concert-master session import)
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
  discrepancy (§6). **Automation lane UX fix + linked-pair fader/pan/wheel trim (FR-MX-4
  partial) delivered (merge `8b836d4`, 2026-12-27; review delta `approve`; ASan gate `ctest`
  12/12 `612.06 s`, unit 318 / 278 962, `automation:*` 44/44; §5.4z12)** — owner bugs on
  0.1.5: empty-lane dashed baseline + value pill, value snap/magnet/hover readout, Bézier
  handle drag, pair member fader/pan/wheel trim of the pair curve; installed **0.1.7**
  (`bdafaf5`/`v0.1.7-alpha`, 2026-12-27) contains the fix + MP3 export — awaiting owner
  acceptance; manual check `MANUAL_TEST_P2.md` §3d `[2-1d]` (pending).
- [`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md) — Epic 9 task decomposition
  (stages R1…R7 + R2b/R4b, acceptance checklists, gates G0–G14 (+ G11a/G11b), risks).
- [`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md) — **the next stage's plan (not started)**:
  GUI mixing tools (FX chain, `EffectGuidance` hints, sends/buses, master section, `mix.json` in the
  GUI, automation editing), R6 (LUFS/TP meter, render normalisation, limiter in the offline render,
  delivery) and an in-app assistant agent with an external OpenAI-compatible LLM — packages,
  dependencies, acceptance criteria. **No requirement IDs yet** (a separate spec package).
- [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md) — план расширения студии до студийного уровня
  (P0, P0.5, P1–P5, включая новые требования владельца): **P0 доставлен**; **P0.5 i18n EN/RU
  доставлен** (`c8c35b7`); **P0.5b engine error localisation — доставлено**
  (`bcf2837`/`5c937d1`/`a922bbe`, §1.5b; 395 `Engine_*`, `EngineStatusText`, архитектура (b);
  ручная приёмка `MANUAL_TEST_I18N.md` §8 pending; установленная сборка `f52f156` не менялась); **P1 доставлен** (`e12d9f2`); **FX-фикс** (`833cf2f`); **P3 частично**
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
  2026-12-19, FR-MM-17/D34, ADR 0006 Accepted 2026-12-24); **P5-0 docs доставлено** (`ADR 0006`,
  `MONO_CHECK.md`, `MANUAL_TEST_P5.md`, `STUDIO_SPEC.md` 1.35.0; P5-1..P5-4 pending); **P5-3.1
  mono-check measurement — доставлено merge `3f0acce`** (ветка `feat/p5-3-mono-check` от `main`
  `45054a5`: `51962f8` + `3284b4c`; 8 файлов, +362/−1; новый `src/studio/MonoSum.h`; ревью
  `approve with comments`; ASan 12/12 `527.53 s`, targeted 41/5 376; unit 272 / 193 325;
  `STUDIO_SPEC.md` 1.36.0; next P5-1 on-site + P5-3.4 → P5-2); **доставлено merge `061a89e`** (`be13c87`, от `f616862`; ревью `approve with comments` на
  `be13c87`, блокеров нет; гейт 2 на `be13c87` Release 12/12 `350.12 s` + ASan 12/12 `397.84 s`) —
  FR-CAP-29 retake финализированного концертного тейка + FR-MX-10 сворачивание Inputs/Tracks
  (`§4.6`); установлено devops 2026-12-19, позже вошло в сборку `5bec73a` (2026-12-20: dmg
  `76a148de…`, бинарь `f1a69853…`, `installed — awaiting owner acceptance`); **P2-1a automation core — доставлено `f95bbd2`** (`8e5cad0` + фикс `b8fd611`; гейт 2 на
  `b8fd611` 12/12; unit 230 / 84 016, `automation:*` 10/10 (422)); **P2-1c recipe v4 — доставлено
  `08f37c4`** (`85f0e63`; гейт 2 12/12 `363.30 s`/`415.24 s`; unit 231 / 84 201); **P2-1b
  modes/write-on-move — доставлено `1fdc21e`** (`110f773` + фикс `5e77759`; гейт 2 12/12; unit
  233 / 84 450, `automation:*` 20/20 (737)); **P2-1d lane UI — доставлено `f52f156`** (`ef80e71`
  + фикс `553e40c`; гейт 2 12/12 `370.91 s`/`427.92 s`; unit 241 / 183 835, `automation:*` 24/24
  (1006), регресс 75/75 (2702)); **P2-1 (1a–1d) в `main`; установлено devops 2026-12-21** —
  сборка `f52f156` (P2 1a–1d + всё ранее): dmg `3335bcd6…` 15 024 934 B, бинарь `51fd6e04…`
  32 420 704 B, `--version` 0.1.3, GUI не запускался — **installed — awaiting owner acceptance**;
  rollback `…20261221T151534Z/` = прежняя `5bec73a` (`f1a69853…`); **P2-2a plugin parameter
  automation core — доставлено `a666dee`** (`0ee88b9` + test fixes `dcb3063`/`2b07f75`; ревью
  `approve with comments` на `0ee88b9`; гейт 2 на `2b07f75` 12/12 `375.97 s`/`434.23 s`; FR-AUT-8
  фаза 2 core — эффекты на треках/bus/мастере; clip-плагины/инструменты вне v1; unit 243 /
  183 904, `automation:*` 29/29 (1450), регресс 100/100 (4846)); далее **2c** рецепт v5 → **2b**
  write-on-move → **2d** UI lane picker/FX ParamRow → **2e**; P4 → P5 → P0.5b после P2; спека
  **1.25.0**: FR-CAP-28, FR-MX-9, FR-MET-1 — delivered (`4f71621`); FR-CAP-29, FR-MX-10 —
  delivered (`061a89e`); FR-CAP-30/31 — delivered (`5bec73a`); P2-1a–1d и P2-2a — delivered
  (`f95bbd2`, `08f37c4`, `1fdc21e`, `f52f156`, `a666dee`); P5 (FR-MM-17, D34) — backlog; инцидент
  2026-12-19 `concert-19-12-2026` — `EPIC9_GAPS.md` §5.4y, `PLAN_STUDIO_LEVEL.md` §2b; полная
  сессия `~/concerts/concert-19-12-2026-full/` 10 ch 3:18:44 verify ok.

- [`UX_AUTOMATION.md`](UX_AUTOMATION.md) — P2 automation UX spec (lane 64 px, modes, write-on-move,
  snap; status: P2-1a core delivered in `main` (merge `f95bbd2`); P2-1c recipe v4 delivered in
  `main` (merge `08f37c4`); P2-1b modes/write-on-move delivered in `main` (merge `1fdc21e`;
  `110f773` + fix `5e77759`; review `approve with comments`; gate 2 on `5e77759` 12/12); 4 keys
  `Auto_BadgeWrite`/`Auto_NotPlayingHint`/`Auto_WriteFailed`/`Auto_PassRecorded` landed in 1b; P2-1d
  lane UI delivered in `main` (merge `f52f156`; `ef80e71` + fix `553e40c`; review `approve with
  comments` on `553e40c`; gate 2 on `553e40c` 12/12) with all 39 `Auto_*` keys; P2-2a plugin
  parameter automation core delivered in `main` (merge `a666dee`; `0ee88b9` + test fixes
  `dcb3063`/`2b07f75`; gate 2 on `2b07f75` 12/12); 2b/2c/2d delivered (`8ea56b9`/`56ca1ba`/
  `4735bd4`, 49 `Auto_*` total); **0.1.6 lane UX fix delivered (merge `8b836d4`, §8.2 —
  baseline + pill in an empty lane, value snap/magnet/hover readout, Bézier handle drag, pair
  fader/pan/wheel trim; cursors §3.3 still not implemented)**; dmg/install `f52f156` DONE
  (devops 2026-12-21: dmg `3335bcd6…`, binary `51fd6e04…`) — installed — awaiting owner
  acceptance; 0.1.6 build pending).
- [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md) — manual acceptance checklist for P2 automation
  (1a core — delivered merge `f95bbd2`; 1c recipe v4 — delivered merge `08f37c4`; 1b
  modes/write-on-move — delivered merge `1fdc21e`; 1d lane UI — delivered merge `f52f156`;
  2a plugin-parameter core — delivered merge `a666dee`; 2b/2c/2d — `8ea56b9`/`56ca1ba`/`4735bd4`;
  **1e verification — delivered in code merge `fdf16e6`** (`e9672f3` + fix `2c9a180`;
  `automation:*` 42/42; manual acceptance on the installed build pending); **0.1.6 UX fix
  §3d `[2-1d]` (merge `8b836d4`: baseline/pill, value snap, hover readout, Bézier handle,
  pair fader/pan/wheel trim) — pending on the 0.1.6 build**; dmg/install DONE
  (devops, 2026-12-21): build `f52f156` (P2 1a–1d installed) — dmg `3335bcd6…` 15 024 934 B,
  binary `51fd6e04…` 32 420 704 B — installed — awaiting owner acceptance).
- [`MANUAL_TEST_P4.md`](MANUAL_TEST_P4.md) — manual acceptance checklist for P4 (P4-1 master
  meter LUFS-M and background render report — delivered merge `efd5a36`; P4-2 render hardening —
  `36f2f9a`; P4-3a/3b reference A/B model + core — `d94d6c8` / `bf40b03`; **P4-3c reference A/B
  panel UI — `922a110` (§8 `[4-3c]` manual checklist — owner pending)**; **P4-4 per-session
  mastering settings and dialog — `804fac8` (§9 `[4-4]` manual checklist — owner pending;
  P4 (P4-1..P4-4) fully delivered in code)**; not in the installed build `f52f156`).
- [`UX_MASTERING_SETTINGS.md`](UX_MASTERING_SETTINGS.md) — **mastering settings dialog — UX spec
  (implemented, P4-4 `804fac8`)**: 440×330 dialog layout, fields/ranges/validation, states
  (default/dirty/plain/invalid/saving-failed/no-change), 28 EN/RU keys, manual checks (§9).
- [`PLUGIN_SET.md`](PLUGIN_SET.md) — **curated free plugin set (FR-MM-15) — framework + candidates;
  on-site P5-1 executed on 105 + macOS scan (2026-12-24), candidates still NOT approved**:
  §4 «On-site факты P5-1» — x42-dpl v0.7.3 (master chain, TP ON −0.981 dBTP at −1, state
  459/460/455 B, `dpl:mono` 1in/1out, reopen/recipe identical, `monoSum` delta 0.000), LSP 1.2.38
  (official archive 39 013 963 B sha256 `ec42b59e…`, version 0.39, 35 params, state 2183 B,
  `ovs=22` True Peak/24-bit + `boost=0` −1.000 dBTP, caveat `boost=1`; install 1.2.38 instead of
  apt 1.2.14), macOS scan only (`--list-plugins` sees dpl; lilv noise); pending: LV2 editor/GUI,
  `ffmpeg ebur128`, end-to-end −13.5 LUFS, LSP mac. **§4.5 own plugin P5-2** — local repo
  `raw-radio-studio-stereo` (`543f279`): params `width`/`delay`/`decay`/`mono_compatibility`/
  `mix`/`low_cut`, mono-safe M/S, macOS VST3/AU, tests 16/119 329; remote/Linux/CI pending; never
  bundled. Goals (NG9/D34, NFR-L-5), admission criteria, verification procedure + on-site
  checklist, §4 candidates (#1 x42-limiter / dpl.lv2 v0.7.3, #2 LSP Limiter 1.2.38, LoudMax
  v1.47 owner-only, baseline AUPeakLimiter; rejected list and legal notes), install/scan,
  plugin-free path via `cm`/ffmpeg; **LV2 hosting is on by default** (opt-out
  `-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF`); §4.2 stereo spread/width (FR-MM-17); stereo spread / width
  and own plugins — **ADR 0006** (Accepted).
- [`MONO_CHECK.md`](MONO_CHECK.md) — **mono-check contract (P5-3.1 delivered merge `3f0acce`;
  contract synced to the code after review F1)**: mono compatibility is a **measurement** (engine
  `te::LoudnessMeter` on the folded mono sum `0.5*(L+R)` **duplicated to L/R** into a 2-channel
  meter — dual-mono, so BS.1770 sums channels like the stereo meter of the same file), not a
  processor; additive fields `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu` in
  `WavExport::Measurements`, `--measure` JSON and `.report.json` `measured`; existing
  fields/report unchanged; facts (`delta ≈ 0` correlated, ≈ −3 LU wide **or hard-panned**,
  anti-phase collapses to the −100 floor) and interpretation guide (≈ −1…−2 LU or rising mono TP
  → reduce width/delay), not an automatic gate; CLI/report only in v1 (no UI control; no
  per-field `--help`); per-file caveats (mono file values copied, `>2` channels fold only the
  first L/R); unit/integration tests (`add_test = 12`); NG9 rationale.
- [`MANUAL_TEST_P5.md`](MANUAL_TEST_P5.md) — manual acceptance checklist for P5 (stereo spread /
  width, external/own plugin, mono check): package statuses P5-0..P5-4, sections `[5-0]` docs,
  **`[5-1]` external plugin — on-site done 2026-12-24 (105 + macOS scan; fact block, x42/LSP
  numbers, pending editor/GUI/ffmpeg cross-check/LSP mac; candidates not approved; owner
  acceptance pending)**, **`[5-2]` own plugin — local repo `raw-radio-studio-stereo` (`543f279`),
  macOS build/tests 16/119 329, VST3/AU; remote/Linux/CI/acceptance pending**, **`[5-3]` mono
  check — delivered (merge `3f0acce`), section 4 filled (fact block, measured values, limitations)
  and runnable; manual acceptance on a new build pending with the owner** (split added: `[5-3]`
  with x42 on-site monoSum delta 0), `[5-4]` acceptance/build — checklist, owner pending.
- [`MANUAL_TEST_AGENT.md`](MANUAL_TEST_AGENT.md) — manual acceptance checklist for **R7 mentor v1
  (out-of-app, delivered merge `338ca03`)**: statuses R7-1/R7-2/R7-3, safety (session copies in
  `$TMPDIR`, `~/concerts` untouched, Ollama endpoint never in docs/logs), preparation
  (`--open-project <dir> --export-context [<file>]`, `scripts/check-mentor-context.py`,
  copying `mentor/opencode/*` into `.opencode/`, `ollama list`/`ollama pull <model>`), the **5
  acceptance cases A1–A5** from `mentor/acceptance/README.md` (read-only repeatable export; skill
  triggers/read order; grounded advice without invented numbers/plugins; guardrails/no
  mutations/shell; local tool-calling model — out-of-app), verifier 21 tests, ASan gate and
  numbers, v1 limitations and follow-ups. The mentor files themselves live in
  [`../mentor/opencode/`](../mentor/opencode/) (skill/agent/README, v2 layout, read-only
  permissions) and [`../mentor/acceptance/`](../mentor/acceptance/) (5 cases, sample context,
  verifier tests).
- [`MANUAL_TEST_EPIC8.md`](MANUAL_TEST_EPIC8.md) — **Epic 8 manual acceptance checklist (phase 5c
  sync, 2026-12-25; section statuses filled, manual runs pending)**: `[1a]` sidebar/lane heights/
  scroll, `[1b]` in-lane controls, `[2]` clip waveforms (`3c710cc`/`a0b4dfd`/`d0359a4`), `[input]`
  input routing & recording semantics (`871e6c1`…`f1a3180`), `[3]` runtime diagnostics — **3a/3b
  delivered** (`678374a`/`6a80bec`; 28 px LAT/XRUN/CPU strip, compact meter, `MeterPanel` IN on
  pairs; manual pending), `[4]` timeline zoom/follow/snap — **code complete** (`e82514c`):
  follow gate, snap chip/grid, `[-][Fit][+]`, limitations; manual pending, `[5]`
  loop-range/loop playback/loop band/punch-in/out — **5a delivered** (`116a4dd`: loop-range
  model + loop playback + record-pass safety; fix `6d69c9c`; delta review `approve`; manual
  checks: loop playback/wrap, stop position, reopen flag reset, recording/A-B/concert guards,
  loop ignored by render), **5b delivered** (`cc9cc0c`: loop band in the ruler + gestures +
  record-while-looping guard; fix `831676a`; delta review `approve`; manual checks: band visual/
  handles/idle-active-indicator, resize/move/Alt, create, click-toggle, right-click menu,
  markers in strip, scrub/Shift/zoom/snap intact, short range, record refusal while looping +
  RU), **5c delivered** (`e7781fd`: punch-in/out — pure punch plan, Session punch API, prep
  split+mute in one undo "Punch in/out" + auto-restore, full auto-stop at punch-out, band menu
  Arm/Disarm + `brand::error` frame/`PUNCH` 7 px + tooltip, concert/legacy refusals; fixes
  `cf3b768`/`6b0f693`; delta #2 `approve`; manual checks: arm/disarm, PUNCH indication, partial
  punch, auto-stop, dead-zone/rewind, stop before punch-in and mid-window, count-in, 2 armed
  tracks, overlapping clips, undo/redo prep, refusals, reopen, EN/RU), **5d pending**
  (docs/manual `[5]`/final acceptance/optional final dmg); loop-record deferred (decision A);
  per-phase dmg — no.
- [`MANUAL_TEST_0.1.4.md`](MANUAL_TEST_0.1.4.md) — **полный приёмочный гайд по всем функциям
  0.1.4** (все функции 0.1.4 vs 0.1.3 + E8-3/4/5a/5b/5c + R7 + регрессия; **397 тест-кейсов**,
  ID без дублей; консолидирует `MANUAL_TEST_*`); статус — **pending у владельца**. **Внимание:**
  баг recording-session reopen был только в 0.1.4 (`aed06c0`); установленная **0.1.7** (`bdafaf5`/`v0.1.7-alpha`,
  ранее 0.1.6 `a9415cd`/`v0.1.6-alpha`, 0.1.5 `c0e30bd`/`v0.1.5-alpha`) содержит фикс `7577cca`, фикс auto-lane/pair (`8b836d4`) и MP3-экспорт (`fe4632f`), концерты
  владельца восстановлены и проверены `--verify` (`ok:true`; см. `HANDOFF_MIX_MASTERING.md` §7.44).
- [`MANUAL_TEST_MP3.md`](MANUAL_TEST_MP3.md) — **MP3 export manual acceptance checklist**
  (`fe4632f`, 0.1.7): `Export settings…` dialog, GUI/CLI renders (regions 1 and №2+, `TRCK NN/Total`),
  MP3 320 kbps CBR 48k stereo, ID3v2.3 (Cyrillic, ≥128-byte tags), duration +1..2 frames,
  true-peak warning, `--no-mp3`/`--mp3-tags`, broken-tags warning, cancel/overwrite, stems WAV
  only, `libmp3lame` + `LICENSES/` in dmg/deb/AppImage. **Приёмка на установленной 0.1.7**
  (`bdafaf5`/`v0.1.7-alpha`, 2026-12-27; AppImage 0.1.7 на 105 пересобран с guard) — pending у владельца.
- [`UX_AB_REFERENCE.md`](UX_AB_REFERENCE.md) — **reference A/B panel — UX spec (implemented, P4-3c
  `922a110`)**: 56 px bar geometry and overflow tiers, states and flows, span semantics, the 38
  `Ab_*` EN/RU keys with layout budgets, manual checks (§9).
- [`USAGE.md`](USAGE.md) / [`USAGE_RU.md`](USAGE_RU.md) — §18 describes the reference A/B panel
  (controls, span, Measure/Cancel, refusals, v1 limitations); §19 describes mastering settings
  (toolbar/Markup entry points, dialog fields/ranges/validation, per-session `rrsMasteringTargets`,
  CLI override and number format, dither off at 24-bit, hold-back caveat, plugin-free path);
  §21 describes the MP3 export (LAME 3.100 shared lib, ID3v2.3, default on, `Export settings…`,
  CLI `--mp3`/`--no-mp3`/`--mp3-tags`, report `mp3` block, TP warning).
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
  System/English/Russian, restart prompt, locale resolution, old settings) **+ §8 P0.5b engine
  error localisation checklist** (RU engine errors via `Engine_*`/`EngineStatusText`, verbatim
  arguments, `Cancelled` → «Отменено», EN regression, what stays EN, known fallbacks);
  [`MANUAL_TEST_P1.md`](MANUAL_TEST_P1.md) — P1 manual checklist (exact plugin scenes v3, bypass
  per-plugin/monitoring, clipEdits, split/duplicate clip plugins, `--verify` multi-clip/return/
  relativeSources, WavExport replace, P1-5 API);
  [`MANUAL_TEST_C4.md`](MANUAL_TEST_C4.md) — P3 manual checklist (buses/sends/return/listen,
  master chain + live LUFS/TP/GR, limit 16, mix.json Save/Load, merged-scenes regression);
  [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md) — concert-prep manual checklist
  (planned/in progress: Open without starting the take, faders 0.1 dB wheel/fine drag, mono VU
  bars, stereo-width via an external plugin once P5 lands);
  [`HANDOFF_NEXT_SESSION.md`](HANDOFF_NEXT_SESSION.md) — compact handoff + orchestrator starter
  prompt for a new session (updated 2026-12-28: automation lane Bézier handles fix delivered
  merge `3b8f2a5`, spec 1.47.0, 0.1.8 installed — awaiting owner acceptance; 0.1.6/0.1.7
  accepted; Epic 10 postponed; loop-record deferred; earlier 2026-12-27: automation lane UX fix
  + pair fader/pan/wheel trim `8b836d4` / MP3 export `fe4632f`; earlier 2026-12-25: Epic 8
  phase 5c delivered `e7781fd`
  (`feat/e8-5c-punch` from `main` `415d04f`: `b02a3f0` + `9cf3210` + `6a4c58e` + `cf3b768` +
  `6b0f693`; `PunchPlan.h`, Session punch API, prep split+mute in one undo, full auto-stop,
  band menu Arm/Disarm + `PUNCH`; delta #2 `approve`); phase 5 code complete; reinstall required
  (installed build does not contain E8-3/E8-4/E8-5/R7); manual `[5]`/`[4]`/`[3]` pending; P5-1
  on-site, P5-2 repo `543f279`, R audit, R7 delivered; queue Epic 8 phase 5d docs/manual
  `[5]`/final acceptance/optional final dmg); C1/C2 checklist —
  [`MANUAL_TEST_C1_C2.md`](MANUAL_TEST_C1_C2.md).
- [`adr/`](adr/README.md) — Architecture Decision Records. **0001** mixing &
  mastering in the studio (no own DSP, best-effort mix reproducibility, `cm`
  stays the deterministic reference); **0002** concert-master session import
  (read-only, file-based, markers → named regions, `<cm-project>/studio/`);
  **0003** native recorder instead of a supervisor over `cm-record`; **0004**
  cm-compatible recording format (RF64 from JUCE, `verify`/`repair` delegated);
  **0005** the recorder switch gate (soak parity before live concerts); **0006** stereo spread /
  width (Haas / doubler / widener) and own plugins as separate plugin projects (D34/FR-MM-17,
  clarification of NG9/FR-MM-2, NFR-L-5 — never bundled; mono check is a measurement —
  `MONO_CHECK.md`); **0007** MP3 companion of mix renders — vendored LAME 3.100 (LGPL-2.0-or-later,
  separate shared lib, dynamic link), own ID3v2.3 writer, verified 320 kbps CBR, default on,
  TP warning (D35/FR-MST-8/NFR-L-6, revises D28/NG11). They expand decisions D26–D31/D34/D35 in
  `STUDIO_SPEC.md` §12 (D32 fixes the routing matrix);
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
