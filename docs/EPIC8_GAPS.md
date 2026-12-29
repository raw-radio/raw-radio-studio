# Epic 8 — open gaps (explicit)

> Status (**Epic 8 phase 5c sync, 2026-12-25**): **Epic 8 in progress — phases 1a, 1b, 2, the
> input-routing & recording-semantics package, phase 3 (3a/3b, code), phase 4
> (E8-4.1/4.2a/4.2b/4.3, code), phase 5a (loop-range/playback core + record-pass safety, code),
> phase 5b (loop-band UI/gestures in the ruler + record-while-looping guard, code) and phase 5c
> (punch-in/out, code) are delivered; phase 5d (docs/manual `[5]`/final acceptance/optional final
> dmg) is next.** Phase 1a (device panel
> → left collapsible sidebar; manual mixer collapse; lane-height floor 56 px + vertical scroll +
> 56/72/96 preset) and phase 1b (in-lane arm/mute/solo + input selector + mini level indicator,
> hotkeys) are implemented on `main`; phase 2 (waves) — **delivered** (`3c710cc`, `a0b4dfd`,
> `d0359a4`); input routing & recording semantics package — **delivered** (`871e6c1` … `f1a3180`,
> `a0b4dfd`, `d0359a4`; deferred limitations: shared-span trim and engine-switch); phase 4 —
> **delivered in code** (`e82514c`, merge of `0c521f6`; E8-4.1 follow gate, E8-4.2a/b seconds-grid
> snap, E8-4.3 ruler zoom controls; base R3-5 `d91b3b2` `TimelineViewState`; **remaining: E8-4.4
> manual `[4]` acceptance/visual**); **phase 3 (runtime diagnostics LAT/XRUN/CPU + active-channel
> L/R meter pairs) — code delivered** (`ab6ed79` + fix `05aaa7b` → merge `678374a`; `9949f5e` →
> merge `6a80bec`; manual acceptance `MANUAL_TEST_EPIC8.md` `[3]` pending with the owner); **phase
> 5a (E8-5.1 model/playback + E8-5.0 probe safety) — delivered in code** (merge `116a4dd`;
> `feat/e8-5a-loop-core` from `7b58035`: `0bdd55c` + fix `6d69c9c`; 8 files, +1825/−8; new
> `src/studio/LoopRangeMath.h`; delta review `approve`); **phase 5b (loop band in the ruler +
> record-while-looping guard) — delivered in code** (merge `cc9cc0c`;
> `feat/e8-5b-loop-band` from `main` `2ebc069`: `2d86720` + review fix `831676a`; 11 files,
> +2038/−54; new `src/ui/TimelineLoopBand.h`; review round 1 `changes requested` → `831676a` →
> delta review `approve`); **phase 5c (punch-in/out) — delivered in code** (merge `e7781fd`;
> `feat/e8-5c-punch` from `main` `415d04f`: `b02a3f0` (probe E8-5c.0) + `9cf3210` (feat) +
> `6a4c58e` (tests/probe adaptation) + `cf3b768` (review fix) + `6b0f693` (delta review fix);
> **10 files, +4401/−17**; new `src/studio/PunchPlan.h`; review round 1 `changes requested` →
> `cf3b768` → delta #1 `changes requested` → `6b0f693` → delta #2 `approve`). **0.1.9 polish
> (merge `d12f43c`, 2026-12-29, `EPIC9_GAPS.md` §5.4z15): 5c N1–N6 closed** — `Session::close()`
> on a rolling punch saves the take (`pollModelRecording` + `finishPunchPrep` before
> `edit.reset()`, `modelTakeActive=false`), per-track take coverage (`PunchTakeSpan::trackItemID`),
> punch junk threshold `max(1e-6, minClipSeconds)`, zero-length non-punch dropped / tiny non-zero
> non-punch kept, pending transaction reset on failed punch-clip insert, `stopRecording` teardown
> on a playing transport covered by a test; **5a/5b m1/m2 and the `Alt`-hover handle cursor
> closed** (no-op loop test no dirty/no undo; `!(abs(...) <= eps)` → NaN is a change; `Alt`-hover
> move cursor on a loop handle). **Remaining phase 5:
> E8-5d docs (this sync) / manual `[5]` / final acceptance / optional final dmg; loop-record
> deferred — decision A; loop-record guard decision A implemented (`Engine_RecordWhileLooping`);
> no per-phase dmg; follow-ups: playback continues at punch-out, punch hotkey/button, MIDI punch,
> pre-roll, disabled marker cursors (UX §3.3).** This file records the owner-agreed, phase-ordered plan and what is still open in
> each phase, so the epic is not silently marked done as it is implemented. It is not a substitute
> for the epic definition in [`STUDIO_SPEC.md`](STUDIO_SPEC.md) §9 (Epic 8 — Arrangement UX).
> Manual checklist for phases 1a–5: [`MANUAL_TEST_EPIC8.md`](MANUAL_TEST_EPIC8.md) (phases
> 1a/1b/2/input/3/4/5a/5b/5c statuses filled; manual runs pending).
>
> The detailed interaction design is being authored separately in **`docs/EPIC8_UX_SPEC.md`**
> (a companion plan — it may not exist yet when this file was written). Where this file says
> "see the UX spec", it points at that companion document.

## E8-0.1 — Status sync & remaining plan (2026-12-24)

**Delivered commits (verified `git log`):**

- **Phase 1a / 1b** — delivered (see phase sections).
- **Phase 2 (waves)** — `3c710cc` (`feat(ui): Epic 8 phase 2 — clip waveforms`),
  `a0b4dfd` (`feat(ui): waveform amplitude scale (dB/linear), view normalisation and stereo band
  layout`), `d0359a4` (`feat(ui): draw the live take while recording`). **Delivered.**
- **Input routing & recording semantics** — `871e6c1` (`feat(input): Tracktion-free input grouping
  and channel-occupancy helpers`) … `f1a3180` (`feat(input): re-apply the input layout when the
  audio device changes`), plus `a0b4dfd`, `d0359a4`; **delivered**. Deferred limitations remain:
  shared-span trim (one device gain) and engine-switch — see the "Known limitations (documented,
  deferred)" block below.
- **Phase 4 (E8-4.1/4.2a/4.2b/4.3)** — **delivered in code** (2026-12-25; see «Phase 4» below):
  `feat/e8-4-timeline` from `main` `7cc1c11`: `0c521f6` (`feat(ui): Epic 8 phase 4 remainder —
  follow gate, seconds-grid snap, ruler zoom controls`) → **merge `e82514c`** (`--no-ff
  --signoff`; 12 files, +1272/−46; new `src/ui/TimeGridSnap.h`, `src/ui/TimelineRulerControls.h`).
  Base R3-5 `d91b3b2` (`ui/TimelineViewState.h`, zoom/pan/fit/follow, `persist ui.timelineView`).
  **Remaining (phase 4):** E8-4.4 manual acceptance `MANUAL_TEST_EPIC8.md` `[4]` (pending with
  the owner); review follow-ups (see below).
- **Phase 5a (E8-5.1 model + E8-5.0 probe safety)** — **delivered in code** (2026-12-25; see
  «Phase 5» below): `feat/e8-5a-loop-core` from `main` `7b58035`: `0bdd55c` (`feat(studio): loop
  range/playback core + record-pass safety (E8-5a)`) + review fix `6d69c9c` (`fix(studio): E8-5a
  review — mark loop edits dirty, sanitise loop maths, guards/tests`) → **merge `116a4dd`**
  (`--no-ff --signoff`; 8 files, +1825/−8; new `src/studio/LoopRangeMath.h`). Review round 1
  `changes requested` (M1 dirty) → `6d69c9c` (M1 dirty + minors); **delta review `approve`**
  (nit-ы m1–m3 — необязательные, см. «Phase 5»). **Remaining (phase 5):**
  E8-5d docs/acceptance/final dmg; **loop-record deferred — decision A** (see «Phase 5»).
- **Phase 5b (E8-5b loop band/gestures in the ruler + record-while-looping guard)** —
  **delivered in code** (2026-12-25; see «Phase 5» below): `feat/e8-5b-loop-band` from `main`
  `2ebc069`: `2d86720` (`feat(studio): Epic 8 phase 5b — loop band in ruler + record guard while
  looping`) + review fix `831676a` (`fix(studio): Epic 8 phase 5b review — rollback tests,
  band/marker priority, minors`) → **merge `cc9cc0c`** (`--no-ff --signoff`; 11 files,
  +2038/−54; new `src/ui/TimelineLoopBand.h`). Review round 1 `changes requested` (M1 lost
  rollback coverage for Defect 1 after the guard; M2 marker conflict with the band in the 6 px
  strip; minors) → `831676a` → **delta review `approve`** (cosmetic nits only). Gate 2 ASan on
  `831676a`: build rc=0, full `ctest` **12/12**, **553.41 s** (integration 495.64 s, unit
  7.69 s); unit **310 / 276 895**; integration **448** cases; targeted new/touched **11/283**.
  Mac fast-set **3/3**; `python3 tools/check_ui_ascii.py src --i18n` → `ui-ascii: OK`,
  `ui-i18n: OK`; `add_test=12`. **Remaining (phase 5):** E8-5d docs/acceptance/final dmg;
  **loop-record deferred — decision A**.
- **Phase 5c (E8-5c punch-in/out — plan, Session API, recording, auto-stop, loop-band UI)** —
  **delivered in code** (2026-12-25; see «Phase 5» below): `feat/e8-5c-punch` from `main`
  `415d04f`: `b02a3f0` (probe E8-5c.0) + `9cf3210`
  (`feat(studio): E8-5c punch-in/out plan, Session API, recording, auto-stop and loop-band UI`) +
  `6a4c58e` (tests/probe adaptation) + review fix `cf3b768` + delta review fix `6b0f693` →
  **merge `e7781fd`** (`merge: Epic 8 phase 5c — punch-in/out (plan, Session API, recording,
  auto-stop, loop-band UI)`; `--no-ff --signoff`; **10 files, +4401/−17**; new
  `src/studio/PunchPlan.h`). Review round 1 `changes requested` (B1–B4) → `cf3b768` → delta #1
  `changes requested` (R1, M1–M6) → `6b0f693` → **delta #2 `approve`** (N1–N6 non-blocking
  follow-ups). Gate 2 ASan on `6b0f693`: build `rc=0`; full `ctest` **12/12**, **602.32 s**
  (integration 543.69 s, unit 7.59 s); unit **316 / 278 897**; integration **481** cases;
  targeted `punch*,loop band*,loop range*,record refused*,WavExport*` **51/51 (1380 asserts)**;
  Release targeted **51/51**, regress `timeline:*,engine self-stop*,loop points survive*,WavExport*`
  **21/21 (477)**. Mac fast-set **3/3**; `python3 tools/check_ui_ascii.py src --i18n` → OK;
  `add_test=12`; 5a/5b tests unchanged (additive diff). **Remaining (phase 5):** E8-5d docs/manual
  `[5]`/final acceptance/optional final dmg; **no per-phase dmg**; **reinstall required** — the
  installed build does not contain E8-3/E8-4/E8-5 and R7.
- **Phase 3 (3a/3b)** — **delivered** (2026-12-25; see «Phase 3» below):
  `feat/e8-3a-runtime-diagnostics` from `e319528`: `ab6ed79` + fix `05aaa7b` → merge `678374a`
  (11 files, +1463/−8; new `src/ui/RuntimeDiagnostics.h`); `feat/e8-3b-input-meters` from
  `678374a`: `9949f5e` → merge `6a80bec` (4 files, +648/−51; new `src/ui/InputMeterPairs.h`).
  **Remaining (phase 3):** E8-3.5 — manual acceptance `MANUAL_TEST_EPIC8.md` `[3]` (pending with
  the owner); follow-ups of the reviews (see below); live XRUN under load is unverified headless.

**Phase 4 / 5 plans (short; order stays 4 → 5; phase 4 delivered in code):**

| Phase | Tasks | Notes / orchestrator defaults |
|---|---|---|
| **3 — runtime diagnostics** | **E8-3.1** `AudioEngine` counters (RT-safe `std::atomic`: xrun via wrapped `getXRunCount()`, CPU via `te::DeviceManager::getCpuUsage()`; read on message thread 30 Hz) · **E8-3.2** status-line 28 px (message + LAT/XRUN/CPU triad + compact meter) · **E8-3.3** active-channel input meters in L/R pairs (status-line compact + `MeterPanel` pairs) · **E8-3.4** tests (pure formatting/gating) + manual `MANUAL_TEST_EPIC8.md` `[3]` | **Delivered (3a `678374a`, 3b `6a80bec`)**: 3.1/3.2/3.3 (status-line compact + `MeterPanel` IN pairs) and 3.4 (pure tests) in code; manual `[3]` pending; **no per-phase dmg**. XRUN = `--`/unavailable when not exposed (LAT+CPU now; **no Tracktion patch** — JUCE `getXRunCount()` is wrapped directly) |
| **4 — timeline zoom/snap** | **E8-4.1** follow gate (follow only while playing/recording) · **E8-4.2a** seconds-grid pure math (`TimeGridSnap.h`) · **E8-4.2b** snap UI/settings/grid hairlines + snap chip (off by default; 0.1 / 0.25 / 1 s) on the Phase 1b edit paths · **E8-4.3** ruler zoom controls `[-][Fit][+]` + snap chip · **E8-4.4** pure-math tests + manual `[4]` | **Delivered in code (4.1/4.2a/4.2b/4.3 = `e82514c`; base R3-5 `d91b3b2`)**; manual `[4]` pending; reviews `approve with comments`; **deviations from UX §7:** no 4–400 px/s clamp (R3 span model kept; min span 1 s ≈ 1000 px/s, max `min(6h, 1.05×session)`; on Fit `[-]` still active to 1.05× length, `[+]` stops at 1 s), hairline readability threshold **6 px** (spec 8), alpha **0.55** (spec @60 %), split snaps to grid only, button step 1.25× (keyboard 1.5×), zoom anchor = playhead if in window else centre, ruler cluster overlaps edge ticks, grid painted over clips; default `timeSnapEnabled=false` = no whole-second snap (edges/0/playhead only); **no per-phase dmg** |
| **5 — loop/punch (5a/5b/5c delivered; 5d next)** | **E8-5.0** mandatory probe of Tracktion 3.5 loop/punch semantics → **E8-5.1** model-side **loop range** (`TransportControl::setLoopIn/Out/Range`) + loop playback core → **E8-5b** loop-band gesture/UI **only in the 6 px ruler band** (not on clips, R-C) — 8×8 handles, `Alt`+drag move, don't break scrub/Shift-export/markers/zoom controls · **E8-5c** **punch-in/out** (`recordingPunchInOut = true` + same loop range; `looping=false` on punch; split old clips at in/out + mute window; optional auto-stop; concert/legacy refused) · **E8-5d** docs/acceptance/final dmg | **5a delivered (`116a4dd`)** — model/playback core + record-pass safety (`LoopRangeMath.h`, `Session` loop API, guards, open reset, Defect1/2 rollbacks; `6d69c9c` M1 dirty + minors; delta review `approve`); **5b delivered (`cc9cc0c`)** — `TimelineLoopBand.h` (6 px band, `▼` 8×8 handles, hit rows y 1..8, short-range split, `resolveGesture` priority controls → Shift → handle → marker → body → scrub), band paint (idle 18 % / active 30 % + 2 px bar, under markers), create/resize/`Alt`-move/toggle, ПКМ-меню, labels `y+9`, `record()` guard while looping (`Engine_RecordWhileLooping`, both paths), 1 engine + 8 `Timeline_Loop*` keys EN/RU; review round 1 `changes requested` (M1 rollback tests, M2 marker/band priority) → `831676a` → delta `approve`; ASan on `831676a` 12/12 `553.41 s`, unit **310 / 276 895**; **5c delivered (`e7781fd`)** — `PunchPlan.h` pure (min window 1.0 s, engine dead zone 0.5 s, rewind 1.0 s / threshold 0.1 s, effective window, split/mute plan, usable/cursor zone, auto-stop predicate, menu state/label rect), `Session` punch API (`setPunchInOutEnabled`/`isPunchInOutEnabled`, flag `Edit::recordingPunchInOut`, mutual exclusion with looping, guards, open reset), `record()` punch guards (concert/range/short window/dead zone/legacy-MIDI refused), prep (split + mute window in one undo "Punch in/out", no pass mutes, prep auto-restore on partial coverage), full auto-stop at punch-out (10 Hz, eps 1e-6), loop-band UI (menu Arm/Disarm, `brand::error` frame + `PUNCH` 7 px + tooltip, click body → error), 7 `Engine_Punch*`/`Engine_LoopWhilePunch` + 5 `Timeline_Loop*` keys EN/RU; review: round 1 `changes requested` (B1–B4) → `cf3b768` → delta #1 `changes requested` (R1, M1–M6) → `6b0f693` → delta #2 `approve` (N1–N6 follow-ups); ASan on `6b0f693` 12/12 `602.32 s`, unit **316 / 278 897**, integration **481**, targeted **51/51**; **loop-record deferred — decision A**; **next: 5d** (docs/manual `[5]`/final acceptance/optional final dmg); defaults: loop/punch **model-driven only** — concert/legacy refused; loop gesture only in the 6 px band; **no per-phase dmg**; **0.1.9 polish closed N1–N6 + 5a/5b m1/m2/Alt-hover (`d12f43c`, `EPIC9_GAPS.md` §5.4z15)** |

**Orchestrator defaults (decisions of record for the remaining phases):** XRUN =
`--`/`unavailable` when the backend exposes no counter (LAT+CPU now, no Tracktion patch; JUCE
`getXRunCount()` wrapped directly — delivered 3a); compact meter in the status line + channel
pairs in `MeterPanel` (delivered 3b); loop gesture only in the 6 px band; loop/punch model-driven
only (concert/legacy refused); **no per-phase dmg** (dmg only at the end of the epic / by owner
decision). Manual acceptance skeleton — [`MANUAL_TEST_EPIC8.md`](MANUAL_TEST_EPIC8.md).

## Scope (from the spec)

[`STUDIO_SPEC.md`](STUDIO_SPEC.md) §9 «Epic 8 — Arrangement UX» defines **five phases with a
mandatory order** (1a → 1b → 2 → 3 → 4 → 5):

- **1a** — device panel → left collapsible sidebar (accordion Device / Channels / Status;
  resizable width; remembered collapse state); manual mixer-collapse button (auto-hide kept as a
  fallback); minimum lane height 56 px + vertical scroll + global lane-height preset
  (56 / 72 / 96).
- **1b** — in-lane controls: arm / mute / solo + input selector + mini level indicator; hotkeys;
  click-to-arm retained.
- **2** — waveforms: live take from the engine's `RecordingThumbnailManager`, clips via
  `te::SmartThumbnail`; drawn instead of the solid accent fill.
- **3** — status-bar diagnostics: latency + xrun + CPU%; input meters show only active channels
  in L/R pairs.
- **4** — timeline: pixels-per-second zoom (4–400 px/s), Ctrl+wheel + buttons; page auto-scroll
  only while playing; seconds-snap (off by default; 0.1 / 0.25 / 1 s).
- **5** — recording: loop-record first (transport loop in/out + `record()`), then punch-in/out
  (`edit->recordingPunchInOut = true`); pre-roll = existing count-in. *(Superseded in part by
  decision A of the E8-5.0 probe: v1 = loop playback + punch; loop-record deferred — see
  «Phase 5» below; punch delivered in 5c `e7781fd`.)*

Related requirements: **FR-ED-1** (arrangement view), **FR-ED-7** (snap/grid `[target]`, deferred
in Epic 4), **FR-REC-7** (punch-in/out + loop-recording `[target]`, deferred in Epic 2/4),
**FR-REC-4** (per-track input meter), **FR-MIX-3** (per-track metering), **FR-MON-2 / NFR-P-3**
(latency read-out), **NFR-P-4** (xrun), **NFR-P-6** (UI responsive under load).

## Delivery / verification rules (epic decisions, owner-agreed)

- **No per-phase tags.** After **each phase**: push to `main`. The release (**`v0.1.4-alpha`**) is
  cut **at the end** of the epic; that release also **verifies, live, that
  `release.needs: [build, asan]`** holds ([`EPIC7_GAPS.md`](EPIC7_GAPS.md) — the ASan gate blocks
  publication).
- **Build + `ctest` on the remote Linux machine** (the fast cycle; GUI is run on its `X0`
  display). On **each phase**, a **CI `.dmg` artifact** is produced for the owner's **manual**
  check on macOS. **E8-0.1 default (2026-12-24): no per-phase dmg** — a dmg only at the end of the
  epic or by an explicit owner decision (manual checks — `MANUAL_TEST_EPIC8.md` on a build from
  `main`).
- **New unit tests only for pure math** — scroll offset, zoom mapping, lane geometry — no
  UI-automation tests.
- **Do not build on macOS** (the standing project prohibition; full JUCE/Tracktion builds paralyse
  the working Mac). The integration suite has a **historical flake** (root-caused and fixed once,
  see [`EPIC7_GAPS.md`](EPIC7_GAPS.md) §«Integration-test flake»); treat occasional red as
  pre-existing flake, not an Epic 8 regression, and re-check before blaming a phase.

## Design decisions (owner-agreed — R-A…R-F)

These close the questions the designer raised (see [`EPIC8_UX_SPEC.md`](EPIC8_UX_SPEC.md) §10
«Открытые вопросы»). They are **decisions, not options**. Where the UX spec still shows its
pre-decision draft (e.g. a compact preset of **40** px, or the height switcher living only in the
sidebar «Channels» section), **these decisions supersede it** — the UX spec is the design draft,
this file is the record of what was agreed.

- **R-A — Lane height.** The height presets are **56 / 72 / 96 px**, and the floor is **56**
  («compact» = 56, **not** 40). The «min 56 vs preset 40» conflict is resolved: values below 56
  are never used; when the window is too short, **vertical scrolling** kicks in instead of further
  compression.
- **R-B — Where the height switcher lives.** In the **right edge of the edit-row** (next to
  Undo/Redo/Split/…), as a **compact icon-dropdown**.
- **R-C — Loop region.** Defined by **dragging on the timeline ruler** (the top strip, 28 px),
  **not** on clips — the export region stays **`Shift`+drag on the lanes**, so the gestures do not
  collide.
- **R-D — Right `InputMeter` column (180 px)** stays **as is**; it shows **only active channels, in
  L/R pairs**.
- **R-E — CPU / xrun source.** Atomic counters in `AudioEngine` (RT-safe: `std::atomic<uint32_t>`;
  xrun from `juce::AudioIODevice::getXRunCount()` (wrapped), CPU from
  `te::DeviceManager::getCpuUsage()`), read on the **message thread**, with the status line updated
  at **30 Hz**.
- **R-F — Multichannel metering.** **Yes** — **only active channels, in L/R pairs**.

## Input routing & recording semantics — agreement & task graph

> Status (**E8-0.1 sync, 2026-12-24**): **delivered** (`871e6c1` … `f1a3180`, `a0b4dfd`,
> `d0359a4`); deferred limitations: shared-span trim (one device gain) and engine-switch (see
> below). Frozen after the live retest of phases 1a / 1b / 2 (input mapping, track removal, waveform). It **extends R-A…R-F** and is the basis for the
> routing-and-recording-semantics work: changing the input invariant is the **largest intrusion into
> the audio core** of this whole effort, so it is done first, deliberately, and behind unit tests.
> The graph is ordered head-first: **routing + deletion blockers → waveform view → LV2 → live wave
> growth.** Every live-audio check uses the ALSA loopback runbook in
> [`DEV_AUDIO_LINUX.md`](DEV_AUDIO_LINUX.md); all builds/tests run on the remote Linux machine
> (`~/projects/raw-radio/`, screenshot display `Xvfb :99`) per [`EPIC7_GAPS.md`](EPIC7_GAPS.md).

### What is wrong (verified `file:line`)

1. **Cross-track target clobbering.** `configureTracks()` calls
   `setTarget(track->itemID, /*move=*/true, …)` (`src/studio/Session.cpp:1038`); with `move=true` the
   engine **removes every other target** on that instance
   (`third_party/tracktion_engine/modules/tracktion_engine/playback/devices/tracktion_InputDevice.cpp:108-112`),
   so a wave input backing several tracks keeps only the last-assigned one.
2. **Silent device fallback.** `resolveInputDeviceFor` (`src/studio/Session.cpp:528`) clamps to a
   device index when no device carries the requested channel — a channel that is not on the map is
   still assigned. Callers assume non-`nullptr` (`:758`, `:1280`, `:590`, `:4804`).
3. **Unbounded track creation.** `addAudioTrack` (`src/studio/Session.cpp:1059`) never refuses when
   the device has fewer channels than the tracks requested.
4. **Channel menu lists positions, not the device.** Both menus enumerate `0..getNumInputChannels()-1`
   with no occupancy marking (`src/ui/MainComponent.cpp:3134`, `src/ui/MixerPanel.cpp:651`).
5. **Grouping is incidental.** The one-device-per-channel split is a side effect of
   `maybeSplitInputGrouping` (`src/studio/Session.cpp:909`), driven by a "duplicate device" heuristic,
   not by the track layouts.
6. **No per-track removal UI.** `Session::removeAudioTrack` (`src/studio/Session.cpp:1126`) removes
   **any** track, but the UI offers only the action-row button (selected/last) and has no right-click
   menu (`MainComponent.cpp:358`, `:2642`).
7. **Device rebuild re-applies only the channel config.** `timerCallback`
   (`src/studio/Session.cpp:4793-4824`) re-applies the `ChannelConfiguration` but not the
   grouping/targets after a device-config change.
8. **The take clip appears only at stop.** The engine inserts the clip on `stopRecording`
   (`third_party/tracktion_engine/.../playback/devices/tracktion_WaveInputDevice.cpp:886-903`), so
   `getClips()` returns nothing while the take rolls — the wave cannot grow.

### Agreed decisions (I1…I12)

- **I1 — One track = one `WaveInputDevice`/channel or one stereo pair.** A device backs a track 1:1;
  targets are never clobbered. The grouping is **derived from the track layouts**, not incidental.
- **I2 — No silent fallback.** A channel the device does not expose is not assigned (no clamped
  substitute device).
- **I3 — Do not create tracks beyond the device's channels.** Refuse with a clear message.
- **I4 — The Channel menu shows the device's real channels and marks/disables occupied ones.**
- **I5 — `Mono` / `Stereo` are working layouts; defaults are 2 channels → stereo, ≥4 channels → mono
  per channel.** A `Mono` track writes a **1-channel file**. The default rule lives in **one place** —
  `InputMapping::defaultLayoutForDevice` (canonical owner; `resolveInputLayout` and
  `InputGrouping::planLayoutFor` both delegate to it). The **3-channel** case resolves to **Mono**
  (conservative completion between 2 → stereo and ≥4 → mono).
- **I6 — `mono→stereo` over a neighbour owned by another track is refused with an explanation.**
- **I7 — Track removal is available for any track via a right-click menu (gutter/lane) and a hotkey**,
  not only the last/selected one.
- **I8 — After a device rebuild, mappings and targets are re-applied** (not only the channel config).
- **I9 — Waveform normalisation by the clip's own peak + a linear/dB scale toggle** (pure, testable
  math in `src/ui/ClipWaveform.h`).
- **I10 — Stereo = two strips, mono = one; overlaid into a single strip when the lane is too short.**
- **I11 — A live take grows during recording** via a **synthetic live clip** built by `Session`
  (`start` = punch-in/record start, `end` = transport position, `sourceFile` = the active recording
  file), drawn through the existing `drawClip(..., live=true)` path with the engine's
  `RecordingThumbnailManager` thumbnail.
- **I12 — LV2 hosting is on by default** (`CMakeLists.txt:49-50`); the answer is not "opt-in".
  Test LV2 packages are installed on the build box and the scan is proven with a **plugin-browser
  screenshot**.

### Task graph

Legend: **Est** ∈ {S, M, L}; `depends on` lists hard prerequisites. `RT-*` = routing/removal,
`WV-*` = waveform view, `LV-*` = LV2, `LW-*` = live wave growth.

| ID | Task | Goal | Files (primary) | Est | depends on |
|----|------|------|-----------------|-----|------------|
| **RT-1** | Tracktion-free grouping + occupancy helpers | Pure helpers: given `{track, InputMapping}[]` + device channel count, derive (a) the desired wave-device grouping (1 device per channel or per stereo pair), (b) `channel → owning track` occupancy, (c) the per-device target list (no clobber). Unit-tested. | `src/studio/InputMapping.h` (or new `src/studio/InputGrouping.h`), `tests/test_studio.cpp` | **M** | — |
| **RT-2** | Drop the silent device fallback | `resolveInputDeviceFor` returns `nullptr` when no device carries the channel; audit + null-harden every call site. | `src/studio/Session.cpp`, `src/studio/Session.h` | **M** | RT-1 |
| **RT-3** | One device per channel/pair; no target clobbering | **Core change.** Replace incidental `maybeSplitInputGrouping` with layout-derived grouping; assign with `setTarget(..., /*move=*/false, index)` so a shared device keeps every track's target; **never regroup while recording**. | `src/studio/Session.cpp` (`configureTracks`, `maybeSplitInputGrouping`, `applyInputChannelConfiguration`), `src/studio/InputRouting.h` | **L** | RT-1, RT-2 |
| **RT-4** | Block tracks beyond the channel count | `addAudioTrack` refuses (clear message) when no free hardware channel remains. | `src/studio/Session.cpp`, `src/studio/Session.h` | **S** | RT-1 |
| **RT-5** | Mono/Stereo layouts + 1-channel mono takes | Working `Mono`/`Stereo`; defaults 2 ch → stereo, ≥4 ch → mono-per-channel; a `Mono` track writes a **1-channel** WAV. | `src/studio/InputMapping.h`, `src/studio/Session.cpp`, `src/studio/InputRouting.h`, tests | **M** | RT-3 |
| **RT-6** | Refuse mono→stereo over an occupied neighbour | Pure conflict check + refusal with an explanation (no silent overwrite); surface the message in the UI. | `src/studio/Session.cpp` (`setTrackInputMapping`), `InputMapping.h`/`InputGrouping.h`, `MainComponent.cpp`, `MixerPanel.cpp` | **S/M** | RT-1, RT-5 |
| **RT-7** | Re-apply mappings **and** targets after a device rebuild | `timerCallback` re-runs the full assignment (grouping + config + targets) when the device changed — change-gated, never mid-take. | `src/studio/Session.cpp` (`timerCallback`, `configureTracks`) | **M** | RT-3 |
| **RT-8** | Channel menu: real channels, occupied marked/disabled | Shared occupancy provider feeds the gutter popup and the mixer popup; occupied channels are disowned or labelled with the owning track. | `src/ui/MainComponent.cpp` (`showLaneInputMenu:3130`), `src/ui/MixerPanel.cpp` (`showInputMenu:650`), `MainComponent.h`, `MixerPanel.h` | **M** | RT-1 |
| **RT-9** | Right-click track menu + any-track removal | Right-click on gutter/lane opens `Remove track` + the input-mapping submenu; a hotkey mirrors it; keep the action-row button. | `src/ui/MainComponent.cpp` (`mouseDown:2642`, `keyPressed:2912`, new `showTrackContextMenu`), `MainComponent.h` | **M** | RT-8 |
| **WV-1** | Waveform scale math (normalise + linear/dB) | Pure `ClipWaveform.h`: scale bins by the clip's own peak; linear↔dB mapping; unit-tested. | `src/ui/ClipWaveform.h`, `tests/test_studio.cpp` | **M** | — |
| **WV-2** | Wire normalisation + linear/dB toggle | `drawClip`/`paint` use the helpers; a compact persistent toggle in the edit row. | `src/ui/MainComponent.cpp` (`drawClip:3455`, `paint`), `MainComponent.h` | **M** | WV-1 |
| **WV-3** | Stereo = 2 strips, mono = 1 | Two strips for stereo, one for mono; overlay into one strip when the lane is too short. | `src/ui/MainComponent.cpp` (`drawClip`), `ClipWaveform.h`, `TrackLaneLayout.h` | **M** | WV-1, WV-2 |
| **LV-1** | LV2 default-on | Flip `RAW_RADIO_STUDIO_ENABLE_LV2` to `ON`, keep the opt-out, document it. | `CMakeLists.txt:49-50`, `README.md` / `DEPENDENCIES.md` | **S** | — |
| **LV-2** | Prove the LV2 scan (evidence) | Install test LV2 packages on the build box; scan; attach a **plugin-browser screenshot** (`Xvfb :99`). | evidence (screenshot + note); `EPIC3_GAPS.md`/`DEV_AUDIO_LINUX.md` if recorded | **S** | LV-1 |
| **LW-1** | Synthetic live clip from `Session` | While recording, expose a `ClipInfo` (`start` = record/punch start, `end` = transport position, `sourceFile` = active file) so `getClips()` returns the growing take. | `src/studio/Session.cpp` (`getClips` / new `getLiveClip`), `Session.h`, tests | **S/M** | — |
| **LW-2** | Draw the growing live take | Render the synthetic clip via `drawClip(..., live=true)` with the live thumbnail; de-dupe against the engine's clip once it is inserted at stop. | `src/ui/MainComponent.cpp` (`paint`, `drawClip`), `MainComponent.h` | **S** | LW-1, WV-2 |

**Order note.** Head order is RT → WV → LV → LW. `LV-1` is dependency-free and may be done in
parallel from the start (it is sequenced after WV only to keep the commit train linear); `LV-2` needs
the remote box. `LW-1`'s pure span math can be written before WV-2 but `LW-2` needs WV-2's drawing.

**RT-4 model (owner-agreed).** Track creation is **never blocked**: input is an
attribute assigned later. A track with no free hardware channel is created in the valid
**`InputLayout::None`** state ("No input", name `Track N`) — not with an off-device channel. Two
states are distinct: **unassigned** (`None`; no error; assign later) vs **invalid** (a channel/pair
beyond the device, or a *different* span overlapping an owned one → `Session::getTrackInputProblem`
with a concrete reason). **Sharing an identical span** (same `firstChannel` + same `need`) is allowed:
several tracks on one channel/pair is valid (the device channel config is identical); the device is
allocated per **span**, so sharing tracks share one `WaveInputDevice`.

**Known limitations (documented, deferred).**

- **Shared span = one device gain.** The record trim (FR-REC-4) is a property of the
  `WaveInputDevice` (applied on the audio thread before monitoring/recording), so when several
  tracks share one span the trim of the *representative* track wins — a second sharing track's trim
  has no effect. Per-track gain would need a per-track gain stage before the input node (a semantic
  change), so it is knowingly deferred.
- **Channel-menu occupancy marking** — **delivered (RT-8)**: both popups (gutter + mixer) are built
  from one occupancy source (`Session::getInputChannelMenu` → `rrs::input_menu::buildChannelMenu`),
  listing every real device channel and marking it free / shared (identical span, RT-4) / used
  (another span, disabled, named owner) / off-device (hinted). The mixer chips are unchanged — they
  read the planner's per-track problem (`getTrackInputProblem`), which now shares the **one** span
  rule with the menu (`checkSpanOccupancy`), so a mark and a chip can never disagree. Occupancy follows
  the tracks' **saved (intended)** mappings, not only the applied layouts (documented + tested).
- **`Stereo` on a device too small for a pair** degrades to a 2-channel centred `L == R` config in
  `mappedChannelsFor`. This is **unreachable via `configureTracks`** (the planner flags the span as
  off-device and the track gets no input/config), but is documented so the fallback is not mistaken
  for the RT-5 mono path.
- **A failing input pass retries at the timer rate (RT-7, pre-existing, accepted).** When
  `configureTracks` cannot succeed — no device open, or every input track unassigned (`None`) — it
  returns false, so `inputsConfigured` stays false and the 10 Hz timer calls it again on every tick.
  Nothing is mutated, saved or restarted in that state (the work lives behind the success path, which
  the `getInputApplyCount()` diagnostic gates and a test pins), so the cost is a planner run on the
  message thread; left as-is rather than adding a back-off.

**Delivered (RT-6 / RT-8 / RT-9).**

- **RT-6 — refuse `mono→stereo` over an occupied neighbour.** `Session::canSetTrackInputMapping`
  rejects a **2-channel** span (a pair) whose channels are owned by a *different* span, with the
  owner named (the wording comes from `describeInputProblem`, so the refusal and the per-track
  problem read the same). `setTrackInputMapping` calls it **before** writing, so a refusal leaves the
  mapping untouched (no silent overwrite). Two deliberate non-refusals: an identical span is shared
  (RT-4), and a mono/multi span overlapping an owned channel stays writable so the planner reports it
  as a per-track problem (RT-2b pin-invalid — that behaviour is preserved).
- **RT-8 — the Channel menu.** One pure model (`rrs::channelMenuModel`) + one builder
  (`src/ui/InputMenu.h`) used by both popups; the mark is the same `checkSpanOccupancy` decision as
  the write guard, so the menu and the guard can never disagree. `Free` / `Shared "…"` (selectable) /
  `Used "…"` (disabled, owner named) / off-device (hint). A `None` track still ticks nothing.
  The **result decoding lives in `src/ui/InputMenuModel.h`** (`decodeResult` → `MenuSelection` →
  `applySelection`): one decoder, one mapping update for both popups, with `static_assert`s keeping
  the channel ids (100..199) and layout ids (200..203) disjoint — the B1 bug was a hand-rolled
  `id >= channelItemBase` test that read a Layout id as a channel (`firstChannel = 101..103`).
  The single span rule is `checkSpanOccupancy`: the planner (`planInputLayout`), the RT-6 guard and
  the menu all decide through it (the M3 invariant test pins planner ↔ occupancy agreement).
- **RT-9 — right-click track menu + any-track removal.** Right-click on a lane/gutter opens
  *Remove track (Cmd/Ctrl+Delete)* + *Assign input* + *Layout*; the same removal is on the hotkey
  **Cmd/Ctrl+Delete** (plain Delete stays "delete clip"; only Cmd+Z was taken on the command
  modifier, so there is no clash) and on the existing action-row button — all through one
  `MainComponent::deleteTrackAt`. Any track may be removed (middle, unarmed, …) except the last and
  the one whose take is rolling (`Session::removeAudioTrack` guards `isTrackRecording`).
- **RT-7 — full, change-gated re-apply after a device change.** The timer compares a two-part input
  **signature** — the wave-device count **and** the active input-channel count
  (`appliedWaveDeviceCount` / `appliedInputChannelCount` via the pure
  `rrs::inputSignatureChanged()`, `Session::timerCallback`). A real change drops `inputsConfigured`,
  so the next tick re-runs the whole pass (planner + channel configs + targets) in `configureTracks`,
  which records the new signature on success and bumps the `getInputApplyCount()` diagnostic. Both
  halves are needed and both are pinned by a unit test: a card can keep the same number of
  `WaveInputDevice`s while exposing a different number of active channels (2 → 8 → 2), which the
  device count alone would miss. When the signature is unchanged the gate stays shut: no planner run,
  no `setAllWaveInputsToNumChannels`, no `save`/`restartPlayback` (`getInputApplyCount()` is flat over
  ~15 steady ticks; one switch = one re-apply; several switches during one take collapse into one
  apply after the stop). While a take is rolling `configureTracks` returns early, so the change stays
  pending and lands right after the transport stops.
- **RT-7 guard family.** `setTrackInputMapping` no longer calls `restartPlayback()` while a take is
  rolling (the mapping is written and the apply is deferred like any other device change);
  `configureTracks` itself already refuses mid-take. **Known gap (documented, deferred):** other
  mutation paths (`addMidiTrack`, `convertTrackToMidi`, `importAudioFile`, `normaliseTake`, clip
  edits, plugin inserts) still call `restartPlayback()` unconditionally, so a take will not be
  protected if one of those is invoked mid-record — outside RT-7's scope, to be covered by the
  hardening pass (Epic 7).
- **Reproduce the live device-switch check.** The env-gated integration case `input routing: LIVE
  card switch FiFine <-> Loopback (RT-7, RRS_RT7_LIVE=1)` performs exactly the owner scenario on real
  hardware: it opens a narrow card (default `RRS_RT7_NARROW=fifine`, falling back to the built-in
  2-in codec), switches to a wide one (`RRS_RT7_WIDE=Loopback`), and prints the
  `track / layout / first / need / applied device / problem` table after each switch (run the
  integration test binary with `RRS_RT7_LIVE=1`). Measured: on the wide card the two off-device monos
  gained channels 2/3 while the stereo pair kept its pair config; back on the narrow card they became
  off-device again with a concrete reason and the unassigned track stayed unassigned. Known
  limitation (engine-level, not this code): opening a physically different card mid-take tears the
  audio device down, which aborts the take; the app's startup recovery still finds the orphaned file.

**Delivered (WV-1 / WV-2 / WV-3 — clip waveform view).**

- **Owner decision on the default (recorded here).** A fresh profile shows the clip wave on the
  **dB curve with peak normalisation OFF**. The dB scale alone answers the original complaint
  ("a quiet take is a flat strip": −24 dBFS draws ~12 px of a 40 px half-height instead of ~1 px),
  while normalising every take to full scale would hide its **absolute level** (a −30 dBFS take would
  look like a 0 dBFS one). Normalisation stays one click away (edit-row toggle, persisted) for the
  extreme case. The default lives in **one place** — `rrs::clipwave::defaultWaveformScale` /
  `defaultWaveformNormalise` in `src/ui/ClipWaveform.h` — and a missing key and an unreadable one
  both fall back to it (they used to disagree).
- **WV-1 — pure scale/normalisation math** (`src/ui/ClipWaveform.h`): `WaveformScale { linear,
  decibel }`; the dB curve maps −60…0 dBFS onto 0…1, and −60 dB is exactly `silencePeak` so the curve
  is continuous with `isSilent()` (and matches the usual DAW window: Ardour ships a dB waveform
  scale, Reaper offers "scale peaks by dB"); `viewGain` peak-normalises the DRAWING only, identity
  for silence/invalid, capped at +40 dB, and scales a >1.0 peak **down** (never amplifies a clipped
  take). `bandLayout`/`bandExtent` own the band split.
- **WV-2 — wiring + toggle** (`src/ui/MainComponent.{h,cpp}`): `drawClip` calls the shared
  `clipwave::drawClipWaveform`; a compact icon button next to the track-height switcher opens
  *Scale: linear / dB* and *Normalise peaks*; both persist as `ui.waveformScale` /
  `ui.waveformNormalise`. The drawing is allocation-free (scalars + an already-cached thumbnail).
- **WV-3 — bands** (`src/ui/ClipWaveformDraw.h`): stereo/wider → two bands (L above, R below) with
  their own centre lines and an L/R separator; mono (incl. the 1-channel RT-5 takes) → one band; a
  band under `2 × 10 px` overlays into one using the per-bin max across **all** channels (a
  deliberate, documented compromise: the two-band case shows only channels 0/1 because the app's
  metering is 2-channel). Fades, selection/live borders, names and loop hairlines are drawn after the
  wave, so readability is unchanged.
- **JIT — the timeline no longer re-scales while a take records.** The arrangement draws the whole
  session fitted across the viewport, and the timeline length grows with the transport, so re-fitting
  it every frame re-scaled every x on screen: the already-recorded wave slid left (measured on the old
  code: the take's left edge moved −11 px in 0.47 s ≈ 1 px per frame at 30 Hz). `ui/TimelineWindowTracker.h`
  (pure, unit-tested) now FREEZES the span for the duration of a take and advances the window in WHOLE
  PAGES — one discrete jump per page, the scale never changes. The freeze is rebuilt when a NEW take
  appears (`Session::getActiveTake()` returns its identity — the engine's recording file — plus the
  earliest start and the latest head), which is what keeps a take that starts LEFT of an already-paged
  window visible (rewind / "go to start" between takes: without it the page loop could only push the
  origin right and the new take would be invisible). It is released as soon as the transport stops
  recording (stop **or** pause) and held if the range is momentarily unavailable while still recording
  (a device change in progress), so the recorded part is never re-scaled. The price is ONE unavoidable
  jump at the stop, and that material lying entirely left of a paged window (old clips, a rewound
  playhead) is **culled** rather than pinned to the left edge as a 3 px sliver.
  `MainComponent::refreshTimelineWindow()` computes the window ONCE per frame/event and pushes it to
  the ruler (`Timeline::setWindow`), which also uses it for its own mouse events, so painting and
  hit-testing can never disagree. `drawClip` receives it as a parameter (no per-clip lookup).
- **LW-1 / LW-2 — the take grows while it is recorded.** The engine inserts a clip into the Edit only
  when the recording STOPS (`WaveInputDevice::applyLastRecording`), so during a take `getClips()` is
  empty and the arrangement had nothing to draw. `Session::getLiveRecordingClip(track)` returns the
  missing geometry — `start` = the device's punch-in time (the value the real clip is stamped with at
  stop), `end` = the CURRENT transport position, `sourceFile` = the file being written, `clipIndex`
  = -1 — and `paint` draws it through the same `drawClip`/`clipwave::drawClipWaveform` path (so the
  WV scale, normalisation and L/R bands apply to a live take). De-duplication by `sourceFile` is
  defensive (the engine drops the recording context *before* inserting the clip, so a frame never
  sees both); the live-take thumbnail cache keeps one `Ptr` PER take file (`ui/LiveTakeThumbnails.h`)
  so two simultaneous takes never re-fetch/create a `Thumbnail` per frame; and a click inside the
  growing rectangle is swallowed by the shared `clipwave::liveTakeRect` geometry — it selects the
  track but never toggles arm, so it cannot abort the take the user clicked on.

- **Tests.** 5 assert-level render cases draw through the real function into an off-screen image with
  a deterministic stub thumbnail: the bands carry the right channels, the overlay folds in every
  channel, the silence floor draws exactly the 1 px tick, the persisted settings round-trip (missing
  / valid / **garbled**) and `viewGain` is `1/max(peak)` on a real file. `RRS_WV_FIXTURE=<dir>`
  additionally renders the comparison PNGs; `RRS_WV_FIXTURE_INSTALL_TO=<abs>` can place the fixture
  session at an explicit new path — the fixture never touches the app profile.

### Commit & review sequence

Each unit = **review (`code-reviewer`) → fixes → one commit** (conventional message, **DCO `-s`**,
direct push to `main`; leak-scan before commit — the repo is public). A commit lands only when
`ctest` is green (remote Linux); no per-phase tags (R-decision above).

1. `feat(input): Tracktion-free input grouping + occupancy helpers` — **RT-1** (+ tests). **Carries
   this document section** (the planner does not commit it; the first task does).
2. `fix(input): drop the silent device fallback in resolveInputDeviceFor` — RT-2.
3. `refactor(input): derive wave-device grouping from track layout` — RT-3a (grouping only).
4. `fix(input): never clobber another track's input target` — RT-3b (targets). RT-3 is split because
   it is the risky core; each half is independently revertible and green.
5. `feat(input): block input tracks beyond the device channels` — RT-4.
6. `feat(input): mono/stereo layouts and 1-channel mono takes` — RT-5.
7. `fix(input): refuse mono→stereo over an occupied neighbour` — RT-6.
8. `fix(input): re-apply mapping and targets after a device rebuild` — RT-7.
9. `feat(ui): channel menu shows real channels and marks occupied` — RT-8.
10. `feat(ui): right-click track menu and remove any track` — RT-9.
11. `feat(ui): clip-waveform normalisation and linear/dB scale` — WV-1 + WV-2 (split if the diff is
    large: math-only commit, then wiring).
12. `feat(ui): stereo/mono waveform strips` — WV-3.
13. `build(plugins): enable LV2 hosting by default` — LV-1 (+ the LV-2 evidence note/screenshot).
14. `feat(ui): the live take grows during recording` — LW-1 + LW-2.

**Review emphasis.** Commits 2–4 (RT-2/RT-3) get an **audio-core review**: the reviewer must check
every `resolveInputDeviceFor` caller for null and confirm `configureTracks` can never leave a track
without a target or regroup during a take. Commit 6 (RT-5, mono file format) gets a **data-format
review** (recovery/import path). The rest are ordinary UI reviews.

### Risks & rollback points

| Risk | Impact | Detection | Rollback |
|---|---|---|---|
| **Target/move semantics (RT-3)** | A track silently loses its input, or recording writes to the wrong/no track → "track without input", unusable takes | Unit: grouping yields the expected targets; live: arm 2 tracks, record, each file non-empty and on its own channel; the lane input chip shows a device for every armed track | `git revert` 4 (and 3 if grouping is implicated) |
| **`nullptr` fallback removal (RT-2)** | A caller that assumed a device now dereferences null → crash / no monitoring | Compile + unit + null-audit of the four call sites; live monitoring still works | Revert 2 (with 3) |
| **1-channel mono WAV (RT-5)** | Engine/recovery/import mishandle a mono take; old stereo mappings change meaning | Live mono record → file channel count == 1; recovery/import integration | Revert 6 (keep the mapping change, drop the file-format change) |
| **Regrouping mid-take (RT-3/RT-7)** | A device-list rebuild during recording stops/skips the take (the EPIC 7 flake's failure mode) | Guard: configure/timer never regroup while `isRecording()`; live: start a take, change nothing, confirm the file is complete | Revert 3/8 |
| **Timer re-apply thrash (RT-7)** | `restartPlayback()` every tick → dropouts | **Closed**: the gate compares the device-count + active-channel signature, so a steady state does no work at all (`getInputApplyCount()` is flat over ~15 ticks; one switch = one apply) — pinned by the `input signature` unit test and the no-storm integration test | Revert 8 |
| **Normalisation hides level (WV-1/2)** | A loud-looking near-silent take; dB confusion | **Closed by the owner decision**: the shipped default is the dB curve with normalisation **off**, so the drawn height still tracks the absolute level; the toggle is persisted and the math is unit-tested | Revert 11 |
| **Live synthetic clip duplication (LW)** | Two clips drawn for one take at stop | De-dupe by `sourceFile`; live check: the take appears once when the transport stops | Revert 14 |
| **LV2 default-on (LV-1)** | Wider scan surface; `.dmg`/`.deb` format set changes; a broken bundle affects the scan | Live scan + browser screenshot; CI build (formats present in `getHostedFormatNames`) | Revert 13 |

### Verification plan

**Unit tests (add to `tests/test_studio.cpp`; names indicative).**

- Grouping/occupancy (RT-1): `"input grouping: one device per channel on a 4-in interface"`,
  `"input grouping: a stereo pair keeps two channels on one device"`,
  `"input grouping: default is stereo for 2 channels and mono-per-channel for >=4"`,
  `"input grouping: occupancy reports each channel's owning track"`.
- Fallback (RT-2): `"input mapping: no device is resolved when the channel is off the map"`.
- Layouts (RT-5): `"input mapping: a Mono track requests a one-channel configuration"`.
- Conflict (RT-6): `"input mapping: mono->stereo is refused over an occupied neighbour"`.
- Waveform (WV-1): `"clipwave: normalise scales bins by the clip peak"`,
  `"clipwave: the linear and dB mappings agree at unity"`,
  `"clipwave: stereo splits into two strips, mono one, and collapses below the height floor"`.
- Live clip (LW-1): `"session: the live clip spans record start to the transport position"`.

**Live checks (remote Linux, ALSA loopback — `scripts/dev/alsa-loopback.sh`).**

- `--tone 60` + record **one mono track** → non-empty **1-channel** file; **two tracks** → two files,
  each on its own channel, neither clobbered.
- **Default layout**: a 2-ch device → stereo; a ≥4-ch device → mono per channel.
- **Occupancy**: the Channel menu marks the channels already used.
- **RT-6**: attempt `mono→stereo` over an occupied neighbour → refusal message.
- **RT-7/I8**: change the input device (or replug) → mappings/targets re-applied, no "track without
  input".
- Whole suite green: `ctest` unit and integration counts grow, **ASan gate green**
  (`ctest --test-dir build-asan`), plus the pre-existing MIDI/count-in flake recognised as unrelated.

**Screenshots (`Xvfb :99`).**

- Plugin browser listing installed LV2 plugins (**LV-2 evidence**).
- Waveform states: idle / selected / loop / **live-growing**; **linear vs dB**.
- Channel menu with occupied channels disabled; right-click track menu (Remove track).

### Open questions (verify live — do not assume)

- **Real 2-channel interface grouping.** Does JUCE/Tracktion present one stereo `WaveInputDevice` or
  two mono devices for a physical 2-in interface? This decides the I5 default mapping.
- **`setTarget` for a shared device.** Whether `move=false` **plus** an explicit `index` is the
  correct call to keep several targets on one instance (and what `index` must be).
- **1-channel capture — RESOLVED (RT-5).** A `Mono` mapping now uses a distinct single-channel
  `ChannelConfiguration` (`mappedChannelsFor` returns one `centre` channel; Tracktion sizes the
  recorded file from the config's channel count), so a mono track writes a **true 1-channel WAV**.
  The mono→stereo centring on playback/monitor is done by the engine's channel conversion
  (`ChannelMap::conversion (1, 2)` = duplicate to L+R, used by `ChannelRemappingNode`), not by
  duplicating to L+R at the config; it is guarded deterministically by
  *"a mono source is upmixed centred (measured L == R) on a stereo track (RT-5)"* (a headless
  host-device render of the live monitor proved order-dependent/unreliable, so the guard exercises
  the conversion rule itself). Recovery/import accept 1-channel takes (covered by the mono
  `WavRepair` and orphan-import tests). The old "duplicate to L+R" `centredMono` survives only as
  the (planner-unreachable) fallback for a `Stereo` request on a device too small for a pair.
- **Loopback as a stand-in.** The `snd-aloop` card exposes two full-duplex PCM devices with eight
  subdevices each — confirm the "active input channels" count it presents, so the grouping tests use
  a valid configuration.
- **Back-compat migration.** Opening a pre-change session (single `Auto` track) after the I5 default
  change — does the stored mapping migrate cleanly, or does it need a migration step?
- **Layout-refusal surface (RT-6) — RESOLVED.** The refusal is shown on the shared **status line**
  (both popups) and the refused layout is greyed out in the Layout submenu with "— taken by another
  track" (probed via `Session::canSetTrackInputMapping`), so the user sees the reason before choosing.
- **LV2 packages.** Which LV2 test packages exist on Ubuntu 24.04, their names, and what the plugin
  browser actually lists (for the evidence screenshot).

## Phase 1a — device panel → left collapsible sidebar; lane height + scroll

**Delivered** (Epic 8 phase 1a — `src/ui/SidebarPanel.{h,cpp}`, `src/ui/SidebarLayout.h`,
`src/ui/TrackLaneLayout.h`, `src/ui/MixerPanel.{h,cpp}`, `src/ui/MainComponent.{h,cpp}`,
`src/ui/DevicePanelLayout.h`).

**What was done.** The device panel moved from its dedicated top region into a **left collapsible
sidebar column** holding **accordion sections: Device / Channels / Status**; the column width is
resizable (default 320 / min 240 / max 420, rail 44) and its **collapse state + width + open sections
are remembered** across runs (`ui.sidebar*` in the existing `juce::PropertiesFile`). A **manual
mixer collapse** was added (header 22 px; the existing **auto-hide-the-mixer-by-window-height**
behaviour is retained as the fallback/priority). The device panel now reclaims the empty
`errorLabel` space when there is no error (320 → 224 px). Track lanes have a **minimum height of
56 px** with **vertical scrolling** (offset + one `ScrollBar` + `mouseWheelMove`; no `Viewport`) and
a global **lane-height preset** (compact **56** / normal **72** / large **96**, switcher at the right
edge of the edit row per **R-B**).

**Wheel/trackpad navigation on the time axis (`46f2549`, owner request 2026-12-14).** A **plain
horizontal two-finger swipe** over the time axis — the ruler or the lanes, **no modifier** — now
**pans the timeline**: the trackpad's `deltaX` used to be ignored without a modifier, so the time axis
only moved with `Shift`+wheel. The decision is one pure function (`timeline_view::wheelIntent` in
`src/ui/TimelineViewState.h`) and `MainComponent::mouseWheelMove` is a switch on its result:

- `Cmd`/`Ctrl`+wheel → zoom (unchanged); `Shift`+wheel → pan on **either** axis (unchanged);
- a **vertical** gesture over the lanes → lane scroll (unchanged); over the ruler → nothing;
- a plain horizontal swipe over the time axis → pan (new);
- everything else — the mixer, the panels, the scrollbar, outside both areas — → `ignore`, so the child
  component keeps the event.

Details: the dominant axis wins by **absolute value**, and a **tie counts as vertical** (the old
behaviour), so an ambiguous gesture scrolls lanes instead of panning time by accident; a plain swipe must
clear `minWheelDelta = 1.0e-4`, so trackpad sub-pixel drift and a momentum tail do not pan; the pan itself
is the existing `panByWheel` (a smooth/momentum gesture is the same maths, no second implementation), and
it turns follow **OFF** — the handler then says so **once** and **not during a take**: `Timeline follow:
OFF (manual pan) - press F to re-enable.` Unit case `Timeline view: a plain horizontal swipe pans time,
vertical keeps the lanes` covers the swipe, the axis tie, the drift threshold, the unchanged modifiers and
the direction (`swipe right = later`). Review — **`approve with comments`**; gate 2 on the Linux box —
Release **12/12**, ASan **12/12**.

**Follow-ups of that change (open):** (1) `minWheelDelta` is **not** applied to the modifier gestures
**over the time axis** — `Cmd`/`Shift` still act on any delta, as before; (2) the sign of `deltaX` /
`isReversed` (**natural scrolling**) is **not verified on hardware**: the code maps `deltaX > 0` to later
material and only the unit test pins that direction; (3) there is **no lane-scroll fallback** for a small
but above-threshold `deltaX` over the lanes — that gesture pans time instead of scrolling the tracks.

**Open / deferred (1a):**

- **Sidebar content scroll** (UX spec §3.3, wheel over the sidebar) is **not** implemented: the
  three sections fit inside the minimum 820 px window, so it was not needed for 1a.
- **Transport-row relayout / wrapping** is **not** done (deliberately — a separate task for **1b/4**).
  To avoid clipping the fixed ~700 px transport row at the 1100 px minimum window, the sidebar width
  is now capped by `sidebar::effectiveMaxWidth(windowWidth)` (= 360 px at 1100, instead of 420).
- The **device-panel compact path** (224 px with no error) is covered by a unit test only — the
  capture environment always surfaces an ALSA "no hardware device" error, so the 320 px path is what
  is exercised live.

**Integration points (as implemented).**

- Layout is no longer a single linear `MainComponent::resized()`: it is title (full width) →
  status + action rows (full width, bottom-anchored) → `mainRow` = sidebar + right work column.
- Device panel geometry/height: `src/ui/DevicePanelLayout.h` — `devicePanelHeight = 320` with an
  error, `devicePanelHeightCompact = 224` without (`devicePanelHeightFor`); the error label only gets
  space while an error exists.
- Mixer height: `MixerPanel::preferredHeight = 220`, `headerHeight = 22` (manual collapse).
- Lane geometry: `src/ui/TrackLaneLayout.h` — `uniformLaneHeight` floors at `minHeight = 56`,
  `computeLaneRects(area, numTracks, scrollOffsetY, preset)`, plus the pure scroll helpers
  (`maxScrollOffset`, `clampScrollOffset`, `visibleLaneRange`, `laneIndexAtY`).
- Still **no `Viewport`** in `src/ui/`: scrolling is a `scrollOffsetY` baked into the lane rects.

**Estimate:** **M** (as planned).

**UX spec:** `docs/EPIC8_UX_SPEC.md` (sidebar + presets design).

## Phase 1b — in-lane track controls

**Delivered** (Epic 8 phase 1b — `src/ui/TrackLaneLayout.h` control geometry,
`src/ui/MainComponent.{h,cpp}` paint/hit-test/paint-controls, `src/studio/Session.{h,cpp}`
`peekTrackMeter`).

**What was done.** A **control band ("gutter")** — the left `gutterWidth` (112) px of every lane —
holds **arm / mute / solo / input selector / mini level indicator**. The band is a *column* (every
lane shares the same x/width), **not** a per-lane offset inside the timeline: the x<->time map runs
over `track_lane::timelineAreaFor(trackLaneArea)` (the lane area with the gutter carved off the
left); its `hInset` (== `track_lane::laneInset` == `hMargin`) puts `0 s` exactly on
`track_lane::laneContentX(area)` (the gutter's right edge), and the ruler is trimmed the same way
so ticks and clips stay aligned. The band scrolls with the lanes (same `laneScrollOffsetY`, baked
into `trackLaneRects`) and is clipped to `trackLaneArea`. arm/mute/solo write the existing `Session`
state (single source of truth — the mixer reads the same state and both repaint via the Session
change message); the input selector reuses `Session::getTrackInputMapping` / `setTrackInputMapping`
with the same popup as `MixerPanel`.

**Metering (pump ownership, 1b follow-up).** The engine's level meters are **read-and-clear**, so a
single owner pumps them: **`MainComponent::pumpMeters()`** runs on the always-on ~30 Hz tick and calls
`Session::readTrackMeter(i)`, publishing per-track readings. The **master** reading is published by
**`Session::timerCallback`** (its own always-on 10 Hz tick): a GUI component must never gate a bus
meter, and a failed master-client attach is retried on that tick instead of leaving `OUT L/R` dead for
the session. The mixer strips, the lane mini-meters and the compact top meters only **peek** the
caches (`Session::peekTrackMeter` / `peekMasterMeter`).
This makes metering independent of the mixer's state (expanded / manually collapsed / auto-hidden /
`ui.mixerCollapsed=true` at startup) — collapsing the mixer no longer freezes the meters.

**What a strip shows (owner decision 2026-12-14, supersedes the 2026-12-12 clarification — `110747d`).**
A strip in **playback** paints the **track's output** (`Session::peekTrackMeter`) — that is what the
engineer hears, and folding it into an input strip was what made a concert session's record tracks look
dead and hid a muted track's silence. The live hardware input (`Session::peekInputMeter`, channel trim
already applied by the raw input tap — what is actually recorded) is painted **only** for an input strip
that is **armed on a mapping the device really covers**: `layout != InputLayout::None`,
`getNumInputChannels() > 0`, `getTrackInputProblem(trackIndex)` empty and `isTrackArmed(trackIndex)`
(`MixerStripMeter::metersLiveInput`); an unarmed, unmapped or off-device input shows its output. The
**master** reading is measured **pre-fader** (the master `LevelMeterPlugin` renders before
`getMasterVolumePlugin()`), so the strip, the right-hand `MASTER` panel
and the compact `OUT L/R` bars add `getMasterGainDb()` (mute floors it) — lowering the master fader now
moves the VU, and both stereo channels stay live (`MixerStripMeter::masterReading`).

**Hotkeys:** **Space** (play/stop), **R** (toggle record), **A** (arm/disarm the track under the
cursor). They only act when `MainComponent` itself owns the keyboard focus (never when a
`juce::Button` is focused — the button already reacts to Space itself) and never while the piano-roll
overlay is open (so Space/R cannot start the transport/record mid-MIDI-edit). Auto-repeat is guarded
(a held key is ignored until released).

**MIDI / playback-only tracks (deliberate):** a MIDI/instrument track and an imported playback-only
track show **no input chip and no mini level meter** — they have no audio hardware input (MIDI tracks
still **arm** via their MIDI input; playback-only tracks show a disabled arm glyph). Their slot is
reserved so every lane's clip zone starts at the same x.

**Open / deferred (1b):**

- **Track selection concept** — the lane is still not a first-class "selected track"; `A` arms the
  track **under the cursor** (deterministic without it). Introducing a selected-track model is a
  later decision.
- **Right-click context menu** on the band (spec §4.7: Remove track / input mapping) is **not**
  implemented.
- The **96 px large preset** shows the full control set but does not yet use the reserved space for
  future `fx`/`send` buttons (that is a later epilogue, not 1b).

**Estimate:** **S/M** (as planned).

**UX spec:** `docs/EPIC8_UX_SPEC.md` (lane control strip).

## Phase 2 — waveforms

**Delivered** (Epic 8 phase 2 — commits `3c710cc` (`feat(ui): Epic 8 phase 2 — clip waveforms`),
`a0b4dfd` (waveform amplitude scale dB/linear, view normalisation, stereo band layout),
`d0359a4` (draw the live take while recording); `src/ui/ClipWaveform.h` (binning math),
`src/ui/MainComponent.{h,cpp}` `drawClip`/thumbnail cache, `src/studio/Session.{h,cpp}`
`ClipInfo::sourceFile`, `src/ui/BrandColours.h` `waveformIdle`).

**What was done.** The solid `brand::accent` clip fill is replaced by a **dimmed background
(`brand::clip` / `clipSelected`) + waveform**: the live take from
`Engine::getRecordingThumbnailManager()->getThumbnailFor(file)` (the engine writes peaks on the
audio thread — RT-safe), ordinary clips from a cached `te::SmartThumbnail` per source file. Files
come from `Session::ClipInfo::sourceFile` (filled from `WaveAudioClip::getOriginalFile()`).
**Live detection is clip-level**: a clip is the take only when its `sourceFile` equals the recording
file the input device instance is writing (LW-1 exposes it as part of
`Session::getLiveRecordingClip(track)`, which also carries the take's geometry; the earlier
`getActiveRecordingFileForTrack` helper was folded into it and removed) — a pre-existing clip on an
armed track is never mistaken for the take. Thumbnails are created/cached
off the paint path (message thread, LRU-evicted, pruned on session change); `paint()` only reads
pre-computed peaks (no rebuild, no allocation proportional to pixels).
Bins are 2 px, the wave is `brand::waveformIdle` (accent @55%) / `accent` when selected or live /
`accent` @80% for loops, with a `textTertiary`@30% centre line; a ≤ −60 dBFS window draws only the
centre line.

**Open / deferred (2):**

- **Clip hover outline** (spec §5.4 hover = `borderHover` contour) is **not** drawn: the
  arrangement tracks hover only for the lane gutter controls, not for individual clips.
- **Fine (1 px) hi-res waveforms** — we bin at the spec's 2 px step; no sub-pixel/hi-res mode.
- Live/hardware waveform verification (a real take growing) needs an audio device — not possible
  in the headless ALSA-broken CI environment.

**Estimate:** **S/M** (as planned).

**UX spec:** `docs/EPIC8_UX_SPEC.md` (waveform styling).

## Phase 3 — runtime diagnostics (latency / xrun / CPU%) + active-channel meters

**In progress: 3a/3b delivered (E8-3.1/3.2/3.3 partially, E8-3.4); manual `[3]` pending**
(2026-12-25). Plan was: **E8-3.1** engine counters (RT-safe atomics; xrun via wrapped
`getXRunCount()`, CPU via `te::DeviceManager::getCpuUsage()`; status line 30 Hz), **E8-3.2** status
line 28 px (message + LAT/XRUN/CPU triad + compact meter), **E8-3.3** active-channel input meters
in L/R pairs (compact status-line meter + `MeterPanel` pairs), **E8-3.4** pure-math tests + manual
`MANUAL_TEST_EPIC8.md` `[3]`. **Default kept:** XRUN shows `--`/`unavailable` when not exposed
(LAT+CPU now, no Tracktion patch).

**Delivered — E8-3a (runtime diagnostics triad + 28 px status strip)** — branch
`feat/e8-3a-runtime-diagnostics` from `e319528`: `ab6ed79`
(`feat(ui): Epic 8 phase 3a — runtime diagnostics triad + compact status meter`) + review fix
`05aaa7b` (`fix(ui): Epic 8 phase 3a review fixes — quantised CPU, device XRUN, strip polish`) →
merge **`678374a`** (`--no-ff --signoff`; **11 files, +1463/−8**; new `src/ui/RuntimeDiagnostics.h`).
- **Model (`src/ui/RuntimeDiagnostics.h`, pure, juce_core only):** CPU thresholds on the **quantised**
  integer percent `< 70 ok / 70–90 warn / > 90 overload` (69.6 → 70 warn, 90.2 → 90 warn, 90.6 → 91
  overload — the shown number and the colour come from the same integer); XRUN `0 / 1–9 / ≥ 10`
  overload; **2 s activity window** on monotonic clocks (`getMillisecondCounterHiRes`), re-baseline
  on off→on, on a counter decrease and on device change, overflow cap (9999); offline ≠ 0 (LAT/CPU
  show `--`), `xrunAvailable=false` → `--` (never a fake 0); overload text blinks 1 Hz (50 % duty);
  LAT/CPU/XRUN formatting; `worstCaseState()` = 9999.9 ms / 100 % / 9999 for layout tests.
- **Engine (`src/studio/AudioEngine.{h,cpp}`):** `getCpuUsagePercent()` (Tracktion
  `DeviceManager::getCpuUsage()` × 100, clamped 0..100, 0 without a device; doc clarified) and new
  **`getXRunCount()`** — `deviceManager().deviceManager.getCurrentAudioDevice()` → `isOpen()` →
  `device->getXRunCount()` (JUCE public API; CoreAudio `getNumOverloads` / ALSA underrun+overrun;
  **no Tracktion patch**), `< 0` / no device → `-1` (unavailable); pure
  `diagnostics::xrunReading(deviceOpen, raw)`. Polled on the **message thread** in the 30 Hz timer;
  `diagState` synchronised every tick; early-out only for the string/repaint work by comparing the
  displayed values (CPU int, latency tenth, xrun count/available, deviceOpen, activeChannels); the
  audio callback is untouched.
- **UI (`src/ui/MainComponent.{h,cpp}`):** status strip **28 px** (was 22) =
  `message | triad LAT·XRUN·CPU | compact meter`; 1 px separators inset 8 px; `minMessageWidth=140`;
  narrow-window degradation (the meter is reserved first from the right; the triad is dropped
  first, then the meter); `statusLabel` is the message zone (policy/sticky/error-wins/hotkey gate
  Space/+/−/F untouched); `recordHudLabel` 18 px / action row unchanged; triad/meter tooltips
  (shortened, composite ≤ 360 px EN/RU, still work during export — before `anyExportBusy()`); at
  export the triad/bars/labels/trough dim to 60 %; overload blinks 1 Hz; compact meter shows only
  active channels — stereo L/R (2×6×16), mono one bar `Mono`, 0 active / offline `--`;
  `Session::peekInputMeter` + ballistics in `pumpMeters` (30 Hz); labels cached; `MeterPanel`/
  `InputMeter`/`RecordHud` not reworked.
- **i18n:** 9 keys `Diag_Latency/Xrun/Cpu/Separator/ValueUnavailable/Tooltip/OfflineTooltip/
  XrunUnavailableTooltip/MeterTooltip` (EN ASCII, RU; `--` instead of `—` because of the ASCII
  guard; separator ` | `); unit budgets.
- **Deviations (recorded):** `--` instead of the spec's `—` and ` | ` instead of ` · ` (ASCII
  guard); `worstCaseState` caps 9999.9 / 100 / 9999.
- **Review:** 1st round `changes requested` (M1 CPU level computed from raw float / stale
  `diagState`; M2 XRUN not wired despite available `getXRunCount()`; minors m1–m10) → `05aaa7b` →
  delta **`approve with comments`** (no blockers/majors; follow-ups: README section, stray blank
  line, manual/soak XRUN, status docs, spec `—` vs `--`).
- **Numbers:** Mac fast-set 3/3; `--i18n` OK; `add_test=12`; unit Mac 293 / 273 037, 105 293 /
  273 050; `runtime diagnostics*` 8/8 (384); 105 integration targeted 1/15, `compact meters*,master
  meter*,runtime diagnostics*` 3/3 (88); **ASan gate on `05aaa7b` (105):** build 1477 s, `ctest`
  **12/12**, **538.47 s**.
- **Risks:** live XRUN on real dropouts not verified headless; 28 px / tooltip / micro-meter visual
  is manual; Tracktion CPU is smoothed and not per-core; no per-phase dmg.

**Delivered — E8-3b (active input channels in stable L/R pairs)** — branch `feat/e8-3b-input-meters`
from `678374a`: `9949f5e` (`feat(ui): Epic 8 phase 3b — active input channels in stable L/R pairs
(E8-3.4)`) → merge **`6a80bec`** (`--no-ff --signoff`; **4 files, +648/−51**; new
`src/ui/InputMeterPairs.h`).
- **Pure model (`src/ui/InputMeterPairs.h`):** active = `enabled + (track-bound || armed)` within
  `activeChannelCount`; fallback to `enabledInputs()` when the in-use set is empty (setup metering);
  `0` → empty; pairs are the **fixed hardware pairs** (1+2, 3+4, …; odd → L, even → R;
  `id=(h-1)/2`, `slot = h-1` matching `InputLevels`/`peekInputMeter`); both active → stereo L/R,
  one → mono (never half a pair), inactive hidden; stable ids/order (no flicker); `pairCaption`
  `"15/16"` / `"14"`; `levels` peak/rms; XR18 14/15/16 → mono `14` + stereo `15/16`.
- **UI (`src/ui/MeterPanel.{h,cpp}`):** IN mode on pairs — stereo: group with the pair caption +
  `L`/`R` bars (`PairReadout` through `session.peekInputMeter(slot)`), mono: caption `14` + `Mono`
  bar; 0 active / offline → quiet `--`; `MASTER`/`MeterPanelSource::decide`/`getPreferredWidth`/
  collapse/ballistics unchanged; legacy fallback (model without inputs) kept with device clamping;
  no new i18n keys (`InputMeter_Mono`, `Diag_ValueUnavailable`). `InputMeter`/`MixerStripMeter`/
  status strip/`MainComponent`/Sidebar untouched.
- **Review:** **`approve with comments`** (no blockers/majors; follow-ups: `inputSlotsForHardware`
  is stale/used only by a test; edge «all in-use outside `activeChannelCount` → empty without
  fallback»; `==` ignores peak/rms; fallback when all disabled; pair rebuild at 30 Hz in
  MASTER/collapsed (perf nit); no `MeterPanel` hook — manual check; out-of-range helpers not
  covered).
- **Numbers:** Mac fast-set 3/3; `--i18n` OK; `add_test=12`; unit **296 / 273 162** (`input meters*`
  3/112); 105 targeted integration 4/4 (95) + 5/5 (107); **ASan gate on `9949f5e` (105):** build
  1473 s, `ctest` **12/12**, **533.89 s** (unit 7.53 s, integration 476.21 s); targeted ASan unit
  11/496, integration 4/95.

**Phase 3 status:** **code delivered (3a/3b)**; manual acceptance `MANUAL_TEST_EPIC8.md` `[3]`
(28 px visual/tooltips/micro-meter, `MeterPanel` IN: XR18 18 ch / 9 pairs, mono device, offline
`--`, 0→1→2 active, MASTER↔IN, collapsed; live XRUN under load) — pending with the owner; no
per-phase dmg. **Follow-ups (not blockers):** README wording (live xrun pending manual); stray
blank line; status docs/spec `—` vs `--`; `inputSlotsForHardware` cleanup / test-only; `==`
ignores peak/rms; fallback on all-disabled; pair rebuild at 30 Hz when collapsed; out-of-range
helper tests; `MeterPanel` manual hook.

**Next (order stays 4 → 5):** phase 4 remainder (**E8-4.1** follow-gate, **E8-4.2a/b**
seconds-snap, **E8-4.3** zoom buttons/verification) — **delivered in code `e82514c`** (see
«Phase 4» below) → phase 5 (probe Tracktion loop/punch → loop-range/playback →
loop-record/punch-in/out) → final acceptance / optional dmg. The installed dmg
(`c167ee3d…`/`d0d09ea9…`) does **not** contain E8-3a/3b (or E8-4/R7); `main` HEAD `e82514c`.

**What to do.** Surface **latency (round-trip) + xrun + CPU%** in the status bar. Make input
meters show **only active channels, in L/R pairs** (today: hard-wired 2).

**Integration points.**

- **xrun:** `juce::AudioIODevice::getXRunCount()` exists in the pinned JUCE 9.0.3
  (`third_party/JUCE/modules/juce_audio_devices/audio_io/juce_AudioIODevice.h:356`); CoreAudio
  counts overloads — **we do not wrap it yet**.
- **CPU:** `te::DeviceManager::getCpuUsage()`
  (`third_party/tracktion_engine/modules/tracktion_engine/playback/tracktion_DeviceManager.h:64`).
- **Latency:** already computed — `AudioEngine::getEstimatedRoundTripLatencyMs()`
  (`src/studio/AudioEngine.h:135`, `:440`), currently displayed in `src/ui/DevicePanel.cpp:184`.
- **Metering:** the engine exposes per-track **and** per-channel levels
  (`LevelMeasurer::Client::getAndClearAudioLevel(ch)`); our hard-wired **2** is spread across
  `src/studio/Session.h:30-31` (`peak[2]` / `rms[2]`), `src/studio/Session.cpp:166,181,4643,4671,4704,4721`,
  `src/ui/InputMeter.h:49` (`std::array<ChannelState, 2>`), `src/ui/MixerPanel.cpp:169`.

**Estimate:** **S/M.**

**UX spec:** `docs/EPIC8_UX_SPEC.md` (status-bar read-outs).

## Phase 4 — timeline zoom + auto-scroll + snap

**Delivered in code** (2026-12-25) — **E8-4.1 / E8-4.2a / E8-4.2b / E8-4.3**; base R3-5 `d91b3b2`
(`ui/TimelineViewState.h`, zoom/pan/fit/follow, persisted `ui.timelineView`; the window is not
re-fitted on a length change). **Merge `e82514c`** (`merge: Epic 8 phase 4 remainder — follow
gate, seconds-grid snap, ruler zoom controls (E8-4.1/4.2/4.3)`; `--no-ff --signoff`; branch
`feat/e8-4-timeline` from `main` `7cc1c11`: `0c521f6` `feat(ui): Epic 8 phase 4 remainder —
follow gate, seconds-grid snap, ruler zoom controls`; **12 files, +1272/−46**; new
`src/ui/TimeGridSnap.h`, `src/ui/TimelineRulerControls.h`). **Remaining (phase 4):** E8-4.4 —
manual acceptance `MANUAL_TEST_EPIC8.md` `[4]` (pending with the owner); review follow-ups (see
below).

- **E8-4.1 follow gate:** `TimelineViewState.h` `shouldFollowTransport(isPlaying, isRecording,
  followFlag)` + `followPlayheadIfRolling(...)`; `MainComponent::refreshTimelineWindow` uses the
  gate — follow runs **only while the transport is playing/recording**; a stopped seek or a
  playhead drag does not move the window; the take-tracker is unchanged. Tests: unit `timeline
  view: follow only runs while transport rolls`, `timeline view: stopped seek does not pan`.
- **E8-4.2a `TimeGridSnap.h` (pure):** `nearestGrid` O(1) (`floor(t/step + 0.5 + 1e-9) * step` from
  0; half tie rounds up); steps 0.1 / 0.25 / 1 s (default 0.25 s, `enabled=false`);
  `snapTime(candidate, gridStep, edges, threshold)` — the grid quantises when the step is enabled,
  an edge within the threshold wins if closer or equal (tie → edge; ties among edges → the earlier
  time); grid off = the historical edge-snap; `hairlinesReadable(pxPerSecond, step,
  minSpacingPx=6)`; `stepFromSetting` strictly `"0.1" / "0.25" / "1"` (off/garbage → 0.25);
  `stepForSetting`. Tests: `clip snap: grid is off by default and steps are validated`, `clip
  snap: 0.25 s snaps to nearest with deterministic ties`, `clip snap: edge wins when closer than
  grid`, `clip snap: hairlines hidden below readable spacing`.
- **E8-4.2b UI/settings:** persist `ui.timeSnapEnabled=false`, `ui.timeSnapSeconds=0.25`
  (validated on read; written by `persistTimeSnap` + `persistUiState`); `snapEdgesFor` no longer
  generates every whole second O(length) — only clip edges + `0` + the playhead; move/trim use
  `snapTime`; split uses `nearestGrid` (grid only; at a clip edge the raw playhead is kept); `Alt`
  bypasses everything (drag/split); hairline grid painted in `paint` over `trackLaneArea` (alpha
  0.55 `brand::border`) when `hairlinesReadable`, hidden only during an Alt-drag; a snap chip in
  the ruler `Snap off/0.1/0.25/1` (left click cycles off→0.1→0.25→1→off, right click opens the
  menu, status message on change); **16 `Timeline_*` i18n keys** EN/RU (+ unit budgets).
- **E8-4.3 ruler controls:** `TimelineRulerControls.h` — `[-] 24×20 · [Fit] 32×20 · [+] 24×20` +
  the snap chip 76×20 in the ruler's right cluster (gaps 4/8/8, inset 8; on a narrow ruler the chip
  is dropped; the cluster is valid from 104 px); paint/hover/disabled/tooltips/hit-test; clicks on
  the controls never seek/scrub/select; a disabled button consumes the click with no callback;
  right click on the chip opens the menu; `TimelineViewState`: `zoomButtonStep=1.25`,
  `fitSpanSeconds` (floor 10 s / cap 6 h), `maxSpanSeconds = min(6h, 1.05×session)`,
  `canZoomIn/Out`, `isFitView`, `pixelsPerSecond`; shared `zoomTimelineBy` / `timelineZoomIn/Out`
  / `timelineFit`; `pushTimelineControls` from `refreshTimelineWindow`; zoom anchor — playhead if
  it is in the window, otherwise the centre; keyboard `Cmd/Ctrl+wheel`, `+/-` (step 1.5×), `F/Home`,
  `Z` are kept; Fit of a 56-minute session works. Tests: `Timeline view: ruler zoom buttons stop
  at the view limits and detect fit`, `timeline ruler: zoom buttons and snap chip fit inside the
  ruler`; integration `timeline: ruler zoom buttons invoke callbacks and never seek` (16
  assertions).
- **Review (`code-reviewer`):** **`approve with comments`** (no blockers/majors).
- **Gate 2 ASan (105, incremental) on `0c521f6`:** build 1451 s, `ctest` **12/12**, **537.07 s**
  (unit 8.53 s, integration 478.34 s); targeted ASan `timeline*,clip snap*,Epic 4 clip editing*` —
  unit 15/21 (431), integration 5/111.
- **Numbers:** Mac fast-set 3/3; `--i18n` OK; `add_test=12`; unit **304 / 273 813** (105; Mac
  273 800); targeted integration `timeline*,Epic 4 clip editing*,clip edits:*` 6/6 (167);
  `automation:*,markup:*,timeline seek*` 66/66 (2 894); targeted unit 8/134; integration `timeline:
  ruler zoom buttons…` 1/16.
- **Deviations from `EPIC8_UX_SPEC.md` §7 (recorded):** the 4–400 px/s clamp was **not**
  introduced (the R3 span model is kept: min span 1 s ≈ 1000 px/s; max `min(6h, 1.05×session)`; on
  Fit `[-]` is still active until 1.05× length and `[+]` stops at 1 s); hairline readability
  threshold **6 px** (spec 8 px); hairline alpha **0.55** (spec @60 %); split snaps to the grid
  only; button step **1.25×** vs keyboard **1.5×**; zoom anchor — playhead if in the window,
  otherwise the centre; the ruler cluster overlaps edge ticks/markers; the grid is painted over
  the clips (0.55). Behavioural note: with `timeSnapEnabled=false` (default) the previous
  whole-second snap is gone — clip edges / 0 / playhead remain; the 1 s grid is explicit only.
- **Follow-ups (not blockers):** clicks in the gaps inside `clusterBounds()` fall through to
  scrub/seek (make them consumed no-callback); hairlines over the name overlay (paint before /
  clip); disabled look/hover when `!isEnabled()`; `tr()` in `Timeline::paint` every frame (cache);
  `pixelsPerSecond` helper is unused (duplicate formula); test gaps (`snapTime`
  negative/NaN/edge boundary, chip cycle/persist settings, Alt-drag hairline hide, follow
  integration); manual visual/acceptance `[4]` pending.
- **Status:** Epic 8 phase 4 — **code complete** (E8-4.1/4.2a/4.2b/4.3 delivered `e82514c`; E8-4.4
  manual acceptance `[4]` pending with the owner; no per-phase dmg). `main` HEAD `e82514c`.
  Installed dmg (`c167ee3d…`/`d0d09ea9…`) does not contain E8-3/E8-4/R7. **Next: phase 5** (E8-5.0
  mandatory probe of Tracktion 3.5 loop/punch semantics → E8-5.1 loop-range + loop playback →
  5.2 loop band/gestures → 5.3 loop-record → 5.4 punch-in/out → 5.5 guards/i18n/acceptance) →
  final acceptance / optional dmg.

**Plan (as scoped):** **E8-4.1** `[-][Fit][+]` buttons in the ruler + 4–400 px/s zoom check;
**E8-4.2** seconds-snap (off by default; 0.1 / 0.25 / 1 s) on the Phase 1b edit paths + snap grid
hairlines & indicator; **E8-4.3** follow auto-scroll **only while playing/recording**; **E8-4.4**
pure-math tests + manual `[4]`.

**What to do.** **Pixels-per-second zoom (4–400 px/s)** via **Ctrl+wheel** and buttons;
**page auto-scroll only while playing**; **snap by seconds, off by default**, steps **0.1 / 0.25 /
1 s**.

**Integration points.**

- There is **no zoom and no scroll** anywhere in `src/ui/` today. `timeline_view::xForTime` /
  `timeForX` (`src/ui/TimelineMapping.h`) are **normalised to a window** — normally the whole
  timeline length, and frozen while a take records (see the JIT note below) — a
  zoom level requires introducing an explicit px/s scale. The audit counted **~19 call sites** to
  revisit (**7** in `src/ui/Timeline.cpp`, **12** in `src/ui/MainComponent.cpp`).
- Auto-scroll interacts with the linear `resized()` (`MainComponent.cpp:1859-1989`) and the
  painted (non-component) lane area.
- Snap applies to the same hit-test/edit paths as Phase 1b (clip drag/trim/split in
  `MainComponent`).

**Estimate:** **S/M.**

**UX spec:** `docs/EPIC8_UX_SPEC.md` (zoom/snap affordances).

## Phase 5 — loop/punch (5a/5b/5c delivered; 5d next; 0.1.9 closed N1–N6)

**Delivered in part — E8-5a** (2026-12-25; **5b/5c delivered**; loop-record
**deferred**). Merge
**`116a4dd`** (`merge: Epic 8 phase 5a — loop range/playback core and record-pass safety
(E8-5.1/safety)`; `--no-ff --signoff`; branch `feat/e8-5a-loop-core` from `main` `7b58035`:
`0bdd55c` `feat(studio): loop range/playback core + record-pass safety (E8-5a)` + review fix
`6d69c9c` `fix(studio): E8-5a review — mark loop edits dirty, sanitise loop maths, guards/tests`;
**8 files, +1825/−8**; new `src/studio/LoopRangeMath.h`). **Review:** round 1 `changes requested`
(M1 dirty) → `6d69c9c` (M1 dirty + minors); **delta review `approve`** (nit-ы m1–m3
необязательные: нет ассертов на unchanged-values-no-dirty/no-undo-step; `std::abs(after-before)
> 1e-9` при не-финитном `before`; `describeEngineRecordRefusal` EN-строки только через
`localizeEngineMessage`). **Gate 2 ASan on `6d69c9c`:**
build 1492.21 s, `ctest` **12/12**, **557.05 s** (integration 494.31 s); unit **307 / 275 906**;
targeted **13/13 (301)**, regress **41/41 (5266)**, **12/12 (280)**; Mac fast-set 3/3; `--i18n`
OK; `add_test=12`. **Status:** Epic 8 phase 5a — **delivered in code**; loop playback core +
record-pass safety; **no per-phase dmg**; `main` HEAD `116a4dd` (затем 5b/5c). **Remaining phase 5:**
E8-5d docs/manual `[5]`/final acceptance/optional final dmg (5c — delivered `e7781fd`).

- **E8-5a fact block.** `Session` loop API: `setLoopRange(double start, double end, String&
  error)`, `clearLoopRange(error)`, `getLoopRange()`, `hasLoopRange()`,
  `setLoopEnabled(bool, error)`, `isLoopEnabled()`; range lives in the Edit's TRANSPORT state
  (`loopPoint1`/`loopPoint2`, persists with the session, **not undo**), `looping` is the playback
  flag; **markAsChanged** on actual stored-state change (`setLoopRange`/`clearLoopRange`/
  `setLoopEnabled` — CachedValues have `um=nullptr` otherwise autosave/save never see them; no
  undo step; unchanged values do not dirty). **Guards:** no session; recording / record pass;
  concert RECORDING session (ordinary concert studio session may loop); A/B measurement. Enabling
  without a range is refused (`"Set a loop range first."`); `clearLoopRange` resets the points
  **and** `looping`, idempotent; non-finite / entirely-outside range refused. **Open reset:**
  loop points survive save/reopen, transient `looping` and `recordingPunchInOut` reset on open
  (the file keeps points, flags cleared; open reset stays clean). A saved loop beyond a shortened
  timeline is **not** clamped (usability only; a fresh `setLoopRange` clamps).
- **`LoopRangeMath.h` (pure, `juce_core`):** ordered `[start, end]`, `minDurationSeconds = 0.1 s`
  (UX floor, separate from the engine's 2 s loop-record limit), `clampToTimeline` (clamps to
  `[0, maxEnd]`, grows/left-shifts to satisfy minimum, refuses entirely-outside input instead of
  collapsing), `isUsable`/`isValid`, `resizeStart`/`resizeEnd` (never invert, non-finite
  sanitised), `move` (keeps length inside timeline), `hitTest` (`none`/`start`/`end`/`move` for
  the future 6 px band), non-finite sanitising throughout (NaN never propagates; `maxEnd < 0.1`
  keeps range inside `[0, maxEnd]` without inversion).
- **Safety fixes (E8-5.0 probe).** **Defect 1:** a silent engine record refusal now rolls back
  clip mutes / monitor gate / automation write / `modelTakeActive` (recordSerial not bumped) and
  returns false with a canonical EN error from `describeEngineRecordRefusal()` (now public
  diagnostic): `Engine_LoopNoRange`, `Engine_LoopRangeNotFinite`, `Engine_LoopRangeOutside`,
  `Engine_LoopWhileRecording`, `Engine_LoopInConcertTake`, `Engine_RecordLoopTooShort`,
  `Engine_RecordLoopPunchConflict`, `Engine_RecordRefused` + RU (`UiTranslationsRu.cpp`).
  **Defect 2:** engine self-stop in `pollModelRecording` (looping toggle → `stopIfRecording`,
  seek, `stopRecording`) tears the record pass down (mutes/gate/automation pass/model flag)
  before capture/save; `withRecordPassMutesLifted` only re-mutes while recording;
  `beginRecordPassMutes` skips `pendingTakeFiles`; `pendingTakeFiles` hygiene (legacy path
  start/refusal rollback, poll teardown); `stopRecording` teardown on a playing transport —
  follow-up. **Loop does not affect `WavExport`** (render with loop on matches loop-off).
- **Decision A (owner):** v1 = **loop playback + punch**, **loop-record deferred**. Probe
  E8-5.0 facts: `record()` on a looped transport gives **1 clip** plus hidden `_take_` files /
  duplicates / `<Deleted>` — recovery risks. **Open guard question for 5b:** with no studio gate
  today, `record()` while `looping` is possible; when the loop UI lands (5b) add a guard/decision
  (self-stop tests deliberately use loop, so the guard must not break them). *(Implemented in
  5b — `Engine_RecordWhileLooping`, see the E8-5b block above.)* **Follow-ups:**
  `pendingTakeFiles` hygiene, teardown at `stopRecording` on a playing transport, A/B + concert
  guard tests already added, `-Wshadow` nit (if any).
- **Tests (added):** unit — `loop range: ordered range and minimum duration`, `loop range:
  creates, resizes and moves without inversion`, `loop range: engine refusal messages have EN/RU
  catalog entries`; integration — loop range set/normalise/clear/guards, loop playback starts at
  loop start and wraps (measured), loop points survive reopen while looping/punch flags reset,
  record refused short loop / loop+punch / legacy path with rollbacks, engine self-stop model +
  legacy, `WavExport ignores loop playback`, loop refused during A/B measurement, loop refused
  in concert recording session, generic `Engine_RecordRefused`, saved loop beyond shortened
  timeline still enables.

**Delivered in part — E8-5b** (2026-12-25; **5c delivered `e7781fd`**; loop-record **deferred**). Merge
**`cc9cc0c`** (`merge: Epic 8 phase 5b — loop band gestures/UI and record-while-looping guard
(E8-5b)`; `--no-ff --signoff`; branch `feat/e8-5b-loop-band` from `main` `2ebc069`: `2d86720`
`feat(studio): Epic 8 phase 5b — loop band in ruler + record guard while looping` + review fix
`831676a` `fix(studio): Epic 8 phase 5b review — rollback tests, band/marker priority, minors`;
**11 files, +2038/−54**; new `src/ui/TimelineLoopBand.h` 341 lines). **Review:** round 1
`changes requested` (M1 lost rollback coverage for Defect 1 after the guard; M2 marker conflict
with the band in the 6 px strip; minors) → `831676a` → **delta review `approve`** (cosmetic
nits only: Alt-hover cursor on a handle shows resize; marker exactly on the boundary is drawn
over the handle; disabled cursor of marks in Normal state). **Gate 2 ASan on `831676a` (105):**
build `rc=0`; full `ctest` **12/12**, **553.41 s** (integration 495.64 s, unit 7.69 s); unit
**310 / 276 895**; integration **448** cases; targeted new/touched **11/283** passed. Mac
fast-set **3/3** (`raw_radio_studio_tests`, `concert_check_helpers`, `ui_ascii`);
`python3 tools/check_ui_ascii.py src --i18n` → `ui-ascii: OK`, `ui-i18n: OK`; `add_test=12`.
**Status:** Epic 8 phase 5b — **delivered in code** (merge `cc9cc0c`); **no per-phase dmg**.
**Remaining phase 5 (after 5c `e7781fd`):** E8-5d docs/manual `[5]`/final acceptance/optional
final dmg.

- **E8-5b fact block (loop band in the ruler).** **`src/ui/TimelineLoopBand.h`** (pure,
  `juce_graphics` + pure): band geometry **6 px** tall, inset **2 px** from the top
  (`bandInsetTop=2`, rows y 2..7), only in the ruler's 6 px strip; handles `▼` **8×8**
  (visual y 1..9), hit zones ±8 px in x from the range edge (8 px visual + slop; half-width
  8 px), handle hit rows **y 1..8** (`inHandleRows()`); `resolveGesture()` priority: **controls
  (`[-][Fit][+]` / snap chip) → Shift selection → loop handle zones (resize; `Alt` = move) →
  marker → band body (toggle / `Alt` move / create on an empty strip) → scrub**; disabled /
  no-edit → `none`; `Alt` outside the strip does not change prior behaviour;
  `loopMenuState()`; shared `loopband::dragThresholdPx = 3` (duplicate removed from
  `Timeline.h`, marker drag uses the same). **Short range:** band width
  `< 2×handleHitHalfWidth` (16 px) → the zone is split in half: left half = `resizeStart`,
  right = `resizeEnd`, toggle unavailable; width exactly 16 px — normal "nearest edge" branch.
  **`Timeline.{h,cpp}`:** band paint — idle `accent`@18 %, active loop playback `accent`@30 %
  + 2 px accent bar at the band bottom; handles `accent` full; **band is painted under
  markers**; tick/marker labels shifted to `y+9` (labels y 9..21, ticks y 21..25) to free the
  top 6 px; gestures: drag handle → resize (`LoopRangeMath`, `Session::setLoopRange`), `Alt` +
  drag on band/handle → `move`, drag on empty strip → new range, click on range body → toggle
  loop playback (`setLoopEnabled`), right-click on strip → menu «Turn loop playback on/off» +
  «Clear loop range» (`clearLoopRange`, hidden when `!hasRange && !looping`, items enabled when
  `hasRange || looping`); `Esc` cancels an unfinished press (already-applied live range changes
  are not rolled back); cursors/tooltip; hover uses the same `resolveGesture` as mouseDown;
  errors/statuses via callback `onLoopStatus` → existing `showStatus` (EN engine errors are
  localised as before, e.g. «Set a loop range first.»); `main`/`MainComponent.cpp` — subscribes
  `onLoopStatus`, `timeline.repaint()` after open.
- **`Session.{h,cpp}` — `record()` guard during loop playback:** refusal **before** any
  pass-state change (mutes/gate/automation write/model flag/`pendingTakeFiles`/`recordSerial`),
  common for the model and legacy paths; EN `"Stop loop playback before recording. Loop
  recording is not available yet."` (key `Engine_RecordWhileLooping`), RU «Остановите
  воспроизведение по кругу перед записью. Запись в loop-режиме пока недоступна.». Owner
  decision A: loop-record deferred. `describeEngineRecordRefusal()` looping branches
  (`Engine_LoopNoRange/…`) kept as defensive/diagnostic mirror with a comment — unreachable via
  `record()` now (the guard runs earlier). New public test hooks
  `Session::getRecordSerialForTest()` / `hasPendingTakeFilesForTest()` (const, message thread,
  not RT).
- **i18n:** 1 engine key (`Engine_RecordWhileLooping`) + 8 `Timeline_Loop*` keys (EN/RU):
  tooltips/menu/statuses.
- **Tests:** unit — band/handle geometry (triangle, window clipping, narrow ruler), priority of
  all owners (6 px boundary, y=1/8 for handle, body 2..7, overlapping handles, controls/snap
  over band, disabled/no-edit → none, Alt), short-range split, `loopMenuState`, EN/RU keys;
  integration — drag create/resize/Alt-move/clamp/toggle + error «Set a loop range first.» →
  callback; priority outside the strip (scrub, Shift, marker drag, zoom/snap over band, Alt
  outside strip); open with a saved range → band visible (idle/active/indicator pixels); marker
  flag wins over band body, loop handle wins over marker (`marker flag wins over band body;
  loop handle wins over marker`); hover/Esc/disabled-mid-drag/right-click menu (`loop band
  hover, Esc cancel, disabled mid-drag and empty menu`); **M1 fix:** `record refused by engine
  with an open pass rolls back (model)` and `(legacy)` — reachable engine refusal with an open
  pass-state (model: all `WaveInputDevice` in merge mode «Don't make recordings from this
  device»; legacy: MIDI `recordingEnabled=false`), check rollback
  (mutes/gate/automation/`modelTakeActive`/`recordSerial`/`pendingTakeFiles`) and recovery
  after clearing the condition. Changed 5a tests: three «record refused (short loop / loop+punch
  / legacy)» now test the studio guard while looping (rollback + RU), recovery after loop off;
  model `engine self-stop` — loop trigger replaced by seek (`setPositionSeconds(0.1)` →
  `performPositionChange` → `stop()`), Defect 2 coverage (capture/save/`modelTakeActive`/
  `pendingTakeFiles`/anti-re-mute) preserved; legacy self-stop unchanged.
- **Deviations from `EPIC8_UX_SPEC.md` §7 (recorded in the UX spec status block):** active fill
  30 % + 2 px accent bar (idle 18 %); click on the range body = toggle (with `Esc` cancel);
  right-click menu (toggle/clear; hidden when `!hasRange && !looping`); tick/marker labels at
  `y+9`; no text labels `loop-in`/`loop-out` (only `▼` 8×8); priority handle → marker → body
  (marker wins over body/create/toggle, handle zone wins over marker; band painted under
  markers); handle hit rows y 1..8 (body/create/toggle only 6 px, y 2..7); short range (<16 px)
  — split without toggle; horizontal handle hit zone ±8 px from the edge; `Esc` cancels an
  unfinished press without rollback of already-applied live changes.
- **Follow-ups (not blockers):** review nits (m1–m3 from 5a; Alt-hover cursor on a handle,
  marker exactly on the boundary drawn over the handle, disabled cursor of marks in Normal),
  earlier 5a follow-ups (`pendingTakeFiles` hygiene, teardown at `stopRecording` on a playing
  transport). **0.1.9 (merge `d12f43c`, `EPIC9_GAPS.md` §5.4z15):** 5a m1/m2 closed (no-op loop
  edits do not dirty/no undo — test; `!(abs(after-before) <= 1e-9)` so NaN counts as a change),
  5b `Alt`-hover over a loop handle shows the move cursor; still open — marker exactly on the
  boundary drawn over the handle, disabled cursor of marks in Normal (UX §3.3). Installed build NOT changed: dmg
  `c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7` (15 295 314 B), binary
  `d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6` (33 118 144 B,
  `--version 0.1.3`) from `a1dbdf4`/`a922bbe` — does not contain E8-3/E8-4/E8-5 and R7,
  awaiting owner acceptance; rollback
  `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/`
  (prior `f52f156`).

**Delivered — E8-5c** (2026-12-25; loop-record **deferred**; **5d next**). Merge **`e7781fd`**
(`merge: Epic 8 phase 5c — punch-in/out (plan, Session API, recording, auto-stop, loop-band
UI)`; `--no-ff --signoff`; branch `feat/e8-5c-punch` from `main` `415d04f`: `b02a3f0` (probe
E8-5c.0) + `9cf3210` (`feat(studio): E8-5c punch-in/out plan, Session API, recording, auto-stop
and loop-band UI`) + `6a4c58e` (tests/probe adaptation) + `cf3b768` (review fix) + `6b0f693`
(delta review fix); **10 files, +4401/−17**; new `src/studio/PunchPlan.h`). **Review
(`code-reviewer`):** round 1 **`changes requested`** (B1 partial punch left a silent hole
`[in,cursor)`; B2 a stop/refusal before capture left the window muted; B3 two overlapping clips
on an armed track — the second was muted whole; B4 lost raw engine-probe facts
P5/P6/P10b/P11b; minors) → `cf3b768` → delta #1 **`changes requested`** (R1 a manual stop inside
the window left the silent tail of the window; M1–M6) → `6b0f693` → delta #2 **`approve`**
(N1–N6 non-blocking follow-ups). **Gate 2 ASan on `6b0f693` (105):** build `rc=0`; full `ctest`
**12/12**, **602.32 s** (integration 543.69 s, unit 7.59 s); unit **316 / 278 897**; integration
**481** cases; targeted `punch*,loop band*,loop range*,record refused*,WavExport*` **51/51
(1380 asserts)**; Release targeted **51/51**, regress `timeline:*,engine self-stop*,loop points
survive*,WavExport*` **21/21 (477)**; Mac fast-set **3/3**;
`python3 tools/check_ui_ascii.py src --i18n` → OK; `add_test=12`; 5a/5b tests unchanged
(additive diff). **Status:** Epic 8 phase 5c — **delivered in code** (merge `e7781fd`);
**no per-phase dmg**; **reinstall required** — the installed build
(`c167ee3d…`/`d0d09ea9…`, build `a1dbdf4`/code `a922bbe`) does not contain E8-3/E8-4/E8-5 and
R7; rollback `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/`
(prior `f52f156`). **Remaining phase 5: E8-5d docs (this sync) / manual `[5]` / final owner
acceptance / optional final dmg.**

- **Probe E8-5c.0 (Tracktion 3.5.0 facts, `tests/test_integration.cpp` raw cases + fact block).**
  **No engine auto-stop at punch-out** (the pass waits for a transport stop); `stopRecording(false)`
  on a playing transport inserts a clip synchronously, but Session capture waits for the transport
  stop. Overlay (`mergeMode=0`); take-stack (`captureModelTakes`) mutes the old overlapping clip
  **whole** → an explicit pre-split at in/out + mute of the window is mandatory. The take file =
  0.5 s pre-roll + window + 0.8 s guard; clip offset 0.5 (pre-roll trimmed); the clip is clamped to
  `[in,out]`; a partial punch from a cursor inside the window gives a clip `[cursor,out]`.
  Count-in (−0.75 s per beat / −2.25 s per bar at 120 BPM) does not eat the window. Engine
  thresholds (pinned by raw cases): dead zone `playStart < loopEnd − 0.5` → punch-out ignored;
  `(loopEnd, loopEnd+0.1)` → zero-length clip; `≥ loopEnd+0.1` → rewind to `loopStart−1.0`; a
  0.5 s window with the cursor on in → punch-out ignored, 1.0 s → applied; MIDI legacy punch — no
  take stack / old-clip mute; no range (0,0) → zero clip; `WavExport` with the punch flag equals
  without; `save` writes `recordPunchInOut`, `open` resets the flag (points survive).
- **`src/studio/PunchPlan.h` (pure, `juce_core`):** `minWindowSeconds = 1.0`,
  `engineDeadZoneSeconds = 0.5`, `engineRewindSeconds = 1.0`, `engineRewindThresholdSeconds = 0.1`,
  `autoStopEpsilonSeconds = 1e-6`; `ClipSpan`, `SplitPoint{clipIndex, time}`,
  `Plan{splitPoints, muteClipIndices}` (per clip); `effectivePunchWindow(cursor, window)` =
  `[max(window.start, punchResolvedStart(cursor, window)), window.end]` (partial from a cursor
  inside the window → `[cursor,out]`; dead-zone cursor → clamped `[cursor,end]`);
  `planPunchWindow` (cuts strictly inside a clip with margin; touching is not an overlap; already
  muted clips excluded; all overlapping clips); `punchWindowUsable(range, min=1.0)`;
  `punchCursorZone`/`punchDeadZone`/`punchResolvedStart`; `shouldAutoStopPunchRecording`;
  `clipOverlapsWindow`. **`loopband::LoopMenuState` extended** (`punchArmed`,
  `punchToggleEnabled`), `loopMenuState(hasRange, looping, punchArmed, punchUsable)`,
  `punchLabelMinWidth = 32`, `punchLabelRect`.
- **Session API (`Session.{h,cpp}`):** `setPunchInOutEnabled(bool, String& error)` /
  `isPunchInOutEnabled()`; the flag is `Edit::recordingPunchInOut` (TRANSPORT state, persists,
  `markAsChanged()` only on an actual change, no undo); guards: no session / recording or record
  pass / A-B measurement (action `"change punch in/out"` + RU) / **concert RECORDING** session;
  mutual exclusion: `setPunchInOutEnabled(true)` while `looping` turns looping **off**;
  `setLoopEnabled(true)` under armed punch → refused `Engine_LoopWhilePunch`; `clearLoopRange`
  disarms punch too; `setLoopRange` under armed punch is allowed (a `<1 s` window fails at
  `record()`); open resets the flag (points survive).
- **`record()` with punch armed** (guards before any pass-state mutation): concert → range
  (`Engine_PunchRangeRequired`, "Set a punch range first.") → window `<1 s`
  (`Engine_PunchRangeTooShort`) → dead zone `[loopEnd−0.5, loopEnd+0.1)`
  (`Engine_PunchBeforePunchOut`) → legacy/MIDI-armed (MIDI-only → legacy path; MIDI+model → whole
  pass refused) `Engine_PunchLegacyUnsupported`; ordering: the 5b guard `Engine_RecordWhileLooping`
  comes first. **Prep** (model audio armed): `preparePunchTracks` on the effective window — split
  at in/out + mute the window, **one undo transaction "Punch in/out"** (lazy, one
  `commitStructural` before the roll), no pass mutes (`beginRecordPassMutes` is not called —
  pre/post stay audible), own-mute tracking (`punchPrepMutedClips`); at `≥ loopEnd+0.1` —
  `setPosition(loopStart−1.0)` (previous position restored on engine refusal); engine refusal
  after prep → pass-state rollback + **prep mute restore**. **Restore on incomplete coverage**
  (`finishPunchPrep`): a take fully covering the window → mutes stay; otherwise (early stop
  before/inside the window, engine refusal, self-stop/device-loss, a stop in the middle of the
  window) tracked prep clips: no overlap with the take → un-mute whole; partial → split at the
  take edges (with `minClipSeconds`) + un-mute the uncovered pieces (tail/prefix), the covered
  piece stays muted (no old+new duplicate); user mutes untouched; a zero-length take (`≤1e-6`) is
  dropped (clip removed, take record not created); coverage is per track in 0.1.9
  (`PunchTakeSpan::trackItemID`); `close()` restores/keeps via `finishPunchPrep` and since 0.1.9
  saves the take (`pollModelRecording()` first, `EPIC9_GAPS.md` §5.4z15); `createOrOpenEdit`
  resets the prep state. Live clip and `getActiveTake()` are clamped to
  `[max(punchIn,loopStart), min(pos,loopEnd)]`. Prep is undoable (deterministically 2 steps:
  restore, prep); the flag is not undo.
- **Auto-stop:** `pollPunchRecording()` in `timerCallback` (10 Hz, message thread) before
  `pollModelRecording()`: `isPunchInOutEnabled && isRecording && !isRendering && livePosition ≥
  loopEnd` (eps 1e-6) → **full `Session::stop()`** (pass teardown + capture; idempotent; silent,
  no status key). **v1 deviation:** the transport does not keep playing after punch-out
  (follow-up); no user toggle.
- **UI (`Timeline.{h,cpp}`, `TimelineLoopBand.h`):** right-click menu of the band: loop toggle
  (disabled while punch armed) / **Arm punch in/out** (disabled if the window is `<1 s`) /
  **Disarm punch in/out** / Clear; indication while punch armed: active-strength fill +
  `brand::error` frame and end posts 1 px + `PUNCH` caption (7 px mono, min width 32 px,
  all-caps technical token like `REC`) + tooltip; clicking the band body while armed → error via
  `onLoopStatus`; 5b gestures/priorities, scrub/Shift/marker/zoom/snap untouched; no button in
  the transport row and no hotkey (follow-up).
- **i18n:** Engine: `Engine_PunchWhileRecording`, `Engine_PunchInConcertTake`,
  `Engine_PunchRangeRequired`, `Engine_PunchRangeTooShort`, `Engine_LoopWhilePunch`,
  `Engine_PunchBeforePunchOut`, `Engine_PunchLegacyUnsupported`; Timeline:
  `Timeline_LoopMenuPunchEnable`/`Disable`, `Timeline_LoopStatusPunchOn`/`Off`,
  `Timeline_LoopBandPunchTooltip`; RU translations + RU argument dictionary (`"change punch
  in/out"`).
- **Tests:** unit **316** (was 310), integration **481** (was 448); new unit (punch plan
  splits/mute/effective window/overlapping clips, cursor zones, menu state, label rect, EN/RU);
  integration 13+ cases (set/guards/mutual exclusion/clear/dirty/open reset; writes only the
  window + undo/redo; partial from inside; cursor beyond → rewind; count-in; multi-track;
  legacy/MIDI/concert refusals; engine refusal rollback + restore; manual stop mid-window tail
  audible + `WavExport`; stop at punch-in without zero-length; already-muted no empty
  transaction; overlapping clips both split; auto-stop at punch-out; stopping before punch-in no
  clip; second tick no double-insert; punch+`WavExport`); raw probe cases 5 + Session-path
  P1–P11.
- **Deviations/decisions (for docs):** auto-stop is always a full stop (the transport stops at
  punch-out; "playback continues" — follow-up), silent, eps 1e-6; 10 Hz tick — on tick delay the
  clip is still clamped to `[in,out]`. Minimum window 1.0 s (engine punch-out threshold 0.5 s);
  `setLoopRange` under armed punch allows `<1 s` — refusal at `record()`/menu. Prep: one undo
  transaction; the undo stack is deterministic (2 steps: restore/prep on incomplete coverage;
  prep/take on success); prep mutes are restored on a finish without full coverage (incl. a
  mid-window stop and engine refusal). Zero-length take is dropped (applies to all model takes,
  not only punch — N5); the take file stays on disk. Legacy/MIDI-armed → refused; concert
  RECORDING → refused; an ordinary concert studio session allows loop playback, not punch
  recording. `PUNCH` caption 7 px mono (band 6 px).
- **Follow-ups (not blockers):** N1–N6 **closed in 0.1.9** (merge `d12f43c`, `EPIC9_GAPS.md`
  §5.4z15) — N1/N2 `Session::close()` calls `pollModelRecording()` + `finishPunchPrep()` (order:
  teardown/capture before `edit.reset()`) and keeps the take record + take clip, unconditional
  `modelTakeActive=false`; Discard during a recording keeps the take (data priority, documented
  in `MainComponent.cpp`); N3 `PunchTakeSpan::trackItemID` — coverage per track (global
  `fullCoverage` removed; duplicate path writes the span; a full take keeps the mutes, a partial
  take restores only that track's uncovered tail/prefix); N4 punch junk threshold
  `max(1e-6, minClipSeconds)`; N5 junk-drop stays punch-only, a zero-length non-punch take
  (`≤1e-6`) is dropped as before and a tiny non-zero non-punch take is kept; N6
  `insertPunchClipCopy` + pending-transaction reset on a failed insert/`!changed`;
  `stopRecording` teardown on a playing transport covered by a follow-up test; review `approve
  with comments` → `6826b2f` → delta `approve`; Linux Release/ASan 12/12 on `6826b2f`, unit 324,
  integration 513, `punch*` 37/1052. **Still open (not blockers):** playback continues at
  punch-out, punch hotkey/button, MIDI punch, pre-roll separate from count-in, undo-transaction
  boundaries (350 ms), 5a/5b nits, `pendingTakeFiles`.
- **Installed build NOT changed:** dmg
  `c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7` (15 295 314 B), binary
  `d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6` (33 118 144 B,
  `--version 0.1.3`) from `a1dbdf4`/`a922bbe` — **does not contain E8-3/E8-4/E8-5 and R7**;
  **reinstall required**; awaiting owner acceptance; rollback
  `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/`
  (prior `f52f156`).

**Scope (original common plan; order adjusted by decision A — 5b/5c delivered, 5d below).** Order:
**E8-5.0** mandatory probe of Tracktion 3.5 loop/punch semantics → **E8-5.1** model-side loop
range (`TransportControl::setLoopIn/Out/Range`) + loop playback core (5a, delivered) →
**E8-5b** loop-band gestures/UI **only in the 6 px ruler band** (6 px band, 8×8 handles,
`Alt`+drag move; don't break scrub / Shift-export / markers / zoom controls) → **E8-5c**
punch-in/out (`recordingPunchInOut = true` + same loop range; `looping = false` on punch; split
old clips by in/out + mute window; optional auto-stop; concert/legacy refused; pre-roll =
existing count-in) + guards/i18n/tests (5c, delivered `e7781fd`) → **E8-5d** docs/manual `[5]`/
final acceptance/optional final dmg. **Loop-record** (`record()` on a looped transport) is
**deferred** (decision A). **Defaults:** loop/punch **model-driven only** — concert/legacy
sessions are **refused**; loop gesture only in the 6 px band.

**What to do next (5d).** E8-5d: manual `[5]` run on a build from `main` `e7781fd`+ (checklist in
`MANUAL_TEST_EPIC8.md`; **0.1.9 `d12f43c` closes N1–N6 — close during a punch keeps the take,
multi-track punch restores the tail per track**), owner final acceptance, optional final dmg by
owner decision (reinstall required — the installed build predates E8-3/E8-4/E8-5/R7). 5a/5b/5c are
delivered; loop-record stays deferred (decision A); remaining follow-ups: playback continues at
punch-out, punch hotkey/button, MIDI punch, pre-roll, disabled marker cursors.

**Integration points.**

- **Punch is a flag, not a range API.** Tracktion Engine has **no `Edit::setPunchIn/Out`** — only
  `Edit::recordingPunchInOut` (`third_party/tracktion_engine/modules/tracktion_engine/model/edit/tracktion_Edit.h:885`).
  The in/out positions come from the **loop** range:
  `TransportControl::setLoopIn` / `setLoopOut` / `setLoopRange`
  (`third_party/tracktion_engine/modules/tracktion_engine/playback/tracktion_TransportControl.h:186-201`).
- Count-in / metronome already exist — `src/studio/Session.cpp:4116-4175` (the FR-REC-10 surface),
  re-asserted on the engine before rolling at `src/studio/Session.cpp:2284-2290`.
- No "loop-record" helper or UI exists yet; `Session` drives the transport today.

**Estimate:** **M** (loop-record) and **M–L** (punch-in/out).

**UX spec:** `docs/EPIC8_UX_SPEC.md` (transport loop/punch UI).

## Known implementation notes (audit — verified `file:line`)

These are the checked facts the phases are built on; they are **not** new decisions.

1. **Arrangement painting is centralised.** All arrangement drawing is in one
   `MainComponent::paint()` (`src/ui/MainComponent.cpp:1638-1805`); lane geometry is in
   `src/ui/TrackLaneLayout.h` (`uniformLaneHeight` `:47-54`, `computeLaneRects` `:58-75`;
   constants `preferredHeight = 72` `:36`, `vMargin = 6` `:42`, `hMargin = 8` `:39`).
2. **Clips are not components.** The "orange block" is a **fill** of `brand::accent`
   (`src/ui/MainComponent.cpp:1739-1740`; `src/ui/BrandColours.h:31`).
3. **No `Viewport` / scroll / zoom exists in `src/ui/`.** `timeline_view::xForTime` /
   `timeForX` are normalised to a window (`src/ui/TimelineMapping.h`, `Session`-driven); a zoom level
   touches **~19 call sites** (7 in `Timeline.cpp`, 12 in `MainComponent.cpp`).
4. **Hit-testing is spread** across `clipRectFor` / `hitTestClip` / `zoneForPoint` / `mouseDown` /
   `mouseDrag` / `mouseUp` (`src/ui/MainComponent.cpp:2004,2019,2031,2243,2320,2440`).
5. **Layout is linear.** `MainComponent::resized()` (`src/ui/MainComponent.cpp:1859-1989`); device
   panel **320 px** (`src/ui/DevicePanelLayout.h:20`) with **~96 px reserved for an empty
   `errorLabel`** (`src/ui/DevicePanelLayout.h:80-85`); mixer **220 px** (`src/ui/MixerPanel.h:28`).
6. **Diagnostics sources exist but are unwrapped.** `juce::AudioIODevice::getXRunCount()` is
   present in the pinned JUCE 9.0.3 (`juce_AudioIODevice.h:356`); CPU via
   `te::DeviceManager::getCpuUsage()` (`tracktion_DeviceManager.h:64`); latency already computed
   (`AudioEngine::getEstimatedRoundTripLatencyMs`, shown in `src/ui/DevicePanel.cpp:184`).
7. **Metering is 2-channel-hard-wired on our side.** The engine offers per-track and per-channel
   levels (`LevelMeasurer::Client::getAndClearAudioLevel(ch)`); our "2" is in
   `src/studio/Session.h:30-31`, `src/studio/Session.cpp:166,181,4643,4671,4704,4721`,
   `src/ui/InputMeter.h:49`, `src/ui/MixerPanel.cpp:169`.
8. **Punch is a flag.** TE has **no `Edit::setPunchIn/Out`** — only `Edit::recordingPunchInOut`
   (`model/edit/tracktion_Edit.h:885`) plus loop in/out (`TransportControl.h:186-201`).
9. **Baseline present:** metronome / count-in already exists (`Session.cpp:4116-4175`,
   `:2284-2290`); **no** zoom logic exists; there is **no `MenuBarModel`** — hotkeys go through
   `MainComponent::keyPressed` (`src/ui/MainComponent.cpp:2445-2475`).

## Open questions / verify live

These are unanswered until the relevant phase runs on hardware/GUI; they must not be assumed.

- **Does xrun actually grow on CoreAudio?** `getXRunCount()` is now wrapped in
  `AudioEngine::getXRunCount()` (CoreAudio `getNumOverloads` / ALSA underrun+overrun, no Tracktion
  patch) and fed through `diagnostics::xrunReading`; a backend without a counter returns `< 0` →
  `--`. **Still open (manual):** confirm on the owner's Mac that the counter is non-zero/rising
  under load before treating it as proof (headless cannot produce real dropouts).
- **Does `audioDeviceError` reach us?** Verify an ALSA/CoreAudio failure actually surfaces through
  the current error path (FR-MON-5) rather than being swallowed, before wiring the status bar.
- **How many channels does a per-track `LevelMeter` expose?** Confirm the engine's per-track
  `LevelMeasurer` channel count vs our hard-wired 2, so Phase 3 meters read the right channels.
- **Input-meter gate — RESOLVED (E8-3b, `6a80bec`).** `src/ui/InputMeterPairs.h`: active =
  `enabled + (track-bound || armed)` within `activeChannelCount`, fallback to `enabledInputs()`
  when nothing is in use (setup metering); fixed hardware pairs, inactive channels hidden without
  flicker (stable pair ids `(h-1)/2`).
- **Loop-record semantics in TE 3.5.0 — RESOLVED (E8-5.0 probe + decision A).** `record()` on a
  looped transport gives **1 clip** plus hidden `_take_` files / duplicates / `<Deleted>` —
  recovery risks; **loop-record deferred** from v1 (v1 = loop playback + punch, 5a). The 5b
  guard (`Engine_RecordWhileLooping`) now refuses `record()` while loop playback is active on
  both model and legacy paths (decision A).
- **Punch behaviour — RESOLVED (E8-5c.0 probe + 5c delivery `e7781fd`).** TE 3.5.0 facts
  (pinned by raw cases): no engine auto-stop at punch-out (the pass waits for a transport stop);
  `stopRecording(false)` on a playing transport inserts a clip synchronously, Session capture
  still waits for the stop; overlay (`mergeMode=0`), take-stack mutes the old overlapping clip
  **whole** → 5c pre-splits at in/out + mutes the window; the take file = 0.5 s pre-roll +
  window + 0.8 s guard, clip offset 0.5, clamped to `[in,out]`, partial from a cursor inside →
  `[cursor,out]`; count-in (−0.75 s/beat, −2.25 s/bar at 120 BPM) does not eat the window; dead
  zone `playStart < loopEnd − 0.5` → punch-out ignored, `(loopEnd, loopEnd+0.1)` → zero-length
  clip, `≥ loopEnd+0.1` → rewind to `loopStart−1.0`; 0.5 s window with cursor on in ignored,
  1.0 s applied; MIDI legacy punch — no take stack/mute; `save` writes `recordPunchInOut`,
  `open` resets the flag (points kept); `WavExport` with the flag matches without. 5c therefore:
  min usable window 1.0 s, auto-stop by a 10 Hz Session timer (full `stop()`, eps 1e-6), prep in
  one undo "Punch in/out", prep mutes restored on incomplete coverage, legacy/MIDI and concert
  RECORDING refused; playback-continues-at-punch-out is a follow-up.
- **Snap threshold at zoom.** Decide at which px/s a 0.1 s snap step stops being usable (and
  whether the step list adapts to zoom) — drive it from the UX spec.

## Related

- [`STUDIO_SPEC.md`](STUDIO_SPEC.md) §9 (Epic 8 — Arrangement UX) and the related FRs in §3
  (FR-ED-1/FR-ED-7, FR-REC-4/FR-REC-7, FR-MIX-3) and NFRs in §4 (FR-MON-2/NFR-P-3, NFR-P-4,
  NFR-P-6).
- `docs/EPIC8_UX_SPEC.md` — companion interaction-design plan (may not exist yet).
- §«Input routing & recording semantics — agreement & task graph» (this file) — the owner-agreed
  input-invariant / waveform / LV2 fix package and its task graph.
- [`DEV_AUDIO_LINUX.md`](DEV_AUDIO_LINUX.md) — the ALSA-loopback runbook used for the live
  routing/recording checks above.
- [`EPIC7_GAPS.md`](EPIC7_GAPS.md) — the ASan-before-release gate, the integration-suite flake, and
  the remote-Linux build/verification setup this epic reuses.
- [`EPIC4_GAPS.md`](EPIC4_GAPS.md) — snap/grid `[target]` deferred from Epic 4 (Phase 4 here).
- [`EPIC2_GAPS.md`](EPIC2_GAPS.md) — punch-in/out / loop-record `[target]` deferred from Epic 2
  (Phase 5 here).
