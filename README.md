# raw-radio-studio

A free, open-source (**AGPLv3**) **tracking-first DAW** for macOS and Linux —
built for a small studio that records friends' music.

`raw-radio-studio` pairs the **Tracktion Engine** with **JUCE** in **C++20**
(CMake ≥ 3.22). It is operated by a sound engineer during in-person sessions,
so its center of gravity is the tracking loop — **arm → monitor → record →
overdub → rough mix → export** — not beat-making. It is a **standalone,
local-only** application: no accounts, no cloud, no integration with any web
service (finished recordings are uploaded by hand, outside the app).

> **Direction: the concert pipeline — record, mix, master** (in progress: stage R1 — read-only
> import — is delivered and accepted; stage R2-A — the native recorder — and the owner's R2b
> overdub stage are delivered; the soak gate is not passed; R3 is in progress (time zoom and the
> benchmark harness are in, the SLA is not measured); **R4 and R4b have their first slices in the
> tree** — per-track stereo meters, the **master-plugin** output protection, stems selection with
> export progress/cancel, gain staging, and the routing model / Edit-state persistence / presets /
> input `MON` bus — while the rest of R4/R4b and R5–R7 are **open**; the R4b package
> `7691d63..660b3fa` was **`changes requested`**; `915bb86` → `94d5906` followed (**`approve` on
> `94d5906`**) and the cleanup package `55de332`/`3c2e925` is **`approve`d on `3c2e925`**
> ([`docs/EPIC9_GAPS.md`](docs/EPIC9_GAPS.md) §7.2). **R4/R5/R6 and R4b have a written contract** —
> mixer, metering and master limiter ([§3.11](docs/STUDIO_SPEC.md#311-mixer--strips-metering-and-the-master-limiter-stage-r4-planned)),
> fader/pan automation ([§3.12](docs/STUDIO_SPEC.md#312-automation--fader-and-pan-stage-r5-planned)),
> mastering + reference A/B ([§3.13](docs/STUDIO_SPEC.md#313-mastering-delivery-and-reference-ab-stage-r6-planned)),
> the studio-side routing matrix — lists first ([§3.15](docs/STUDIO_SPEC.md#315-routing-matrix--destinations--sources--tap-points-stage-r4b-planned)),
> bounds in [§4.10](docs/STUDIO_SPEC.md#410-mixer-metering-and-mastering-accuracy-nfr-mx-nfr-mst--planned)).
> The studio is being extended into the studio's single application for concert
> sessions recorded by the sibling **`concert-master`** pipeline: it **records**
> 18–32 channels into a `cm`-compatible session directory (`record.json` v3 + `journal.jsonl` +
> `audiofiles/`, preallocation, disk guard, device-loss auto-stop, RF64 repair), opens that session —
> or one recorded by `cm-record` — **read-only** with its markers and regions, mixes it with
> third-party plugins, masters it to a LUFS / true-peak target and delivers 24-bit WAV. No DSP of our
> own, no external DAW, no bit-exact reproducibility promise, no in-app distribution/upload
> (a mix render may carry an opt-out verified 320 kbps MP3 + ID3v2.3 companion next to the WAV
> since 0.1.7 — vendored LAME 3.100 as a separate LGPL shared library, ADR 0007 / D35), and no
> live-concert switch until soak parity passes.
> See [`docs/STUDIO_SPEC.md` §3.10](docs/STUDIO_SPEC.md#310-concert-recording--native-recorder-r2-a-delivered-soak-gate-open)
> (recording) and [§3.9](docs/STUDIO_SPEC.md#39-mixing--mastering-the-studio-as-the-mixmaster-host)
> (mixing/mastering), plus [ADR 0001](docs/adr/0001-mixing-mastering-in-studio.md) …
> [ADR 0005](docs/adr/0005-recorder-switch-gate.md).
>
> **Current work (2026-12-19, evening):** **P3 is fully closed** — the **P3 remainder
> (P3-3/P3-4 UI)** is **delivered** in `main` as merge **`76cbf02`** (branch
> **`feat/p3-3-p3-4-ui`**: `14d4f7c` + fix `0f4b37d`; delta review **`approve with comments` on
> `0f4b37d`**; gate 2 on `0f4b37d`: Release 12/12 `334.23 s`, ASan 12/12 `384.92 s`): FX
> `Copy/Paste settings`/`chain`, dedicated `To track...` menu + track picker, region-menu apply
> dialogs from the current mix, scene badges in the FX chain, apply warnings in the status line,
> restored-scene badge — UX spec [`docs/UX_FX_WINDOW.md`](docs/UX_FX_WINDOW.md) §8 is synchronised
> with the code; open follow-ups (M-A empty-chain cleanup is Major, etc.) — `EPIC9_GAPS.md`
> §5.4v / `HANDOFF_MIX_MASTERING.md` §7.13. **concert-prep is delivered too** — merge
> **`4f71621`** (`merge: concert-prep — concert session Open, 0.1 dB faders, mono input meters`;
> branch `feat/concert-prep` from `76cbf02`: `d390741` + fix `2caa5d0`; review `approve with
> comments` on `d390741` → **`approve` on `2caa5d0`**; gate 2 on `2caa5d0`: Release 12/12
> `341.26 s`, ASan 12/12 `390.72 s`): **Open** (prepare a concert session without starting the
> take, FR-CAP-28; `[Open][Record][Cancel]`, `beginConcertRecording`, start only from the
> transport Record, close without a take → `record.json` `status: planned`, cm DATA-04), fader
> wheel / fine drag at 0.1 dB (FR-MX-9: `FaderDragMath.h`, debounced save, Inputs `WheelSlider`,
> `makeup` untouched) and the **mono-VU** fix (FR-MET-1: `MixerMeterModel::meterIsMono`) — open
> follow-ups — `EPIC9_GAPS.md` §5.4w / `HANDOFF_MIX_MASTERING.md` §7.14; manual checklist
> [`docs/MANUAL_TEST_CONCERT_PREP.md`](docs/MANUAL_TEST_CONCERT_PREP.md). **Dmg/install DONE
> (devops, 2026-12-19):** Release build `scripts/local-macos-build.sh --jobs 4` (configure 9 s,
> build 241 s, ccache 411/784 = 52.42 %), `--version` `raw-radio-studio 0.1.3 (JUCE 9.0.3,
> Tracktion Engine 3.5.0)`; **dmg** `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **14 921 825 B**,
> mtime **2026-12-19 14:14:51 MSK**, sha256
> `da877660a0e0d42f71184b6856a5e160d5c88b2c0462c118abd4e1a7aa3e7220` (`hdiutil verify` VALID);
> **binary** `1538df7d525bd26e2eab4cfbe564fe7724aecb4f1ea1d1bc0e1420eed4759e91` (32 201 984 B),
> quarantine removed, GUI not launched — **installed — awaiting owner acceptance** (owner has not
> accepted yet). Rollback: prior installed build at
> `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261219T111459Z/` — its
> actual binary sha256 is `6d22210f7d25a79517e17b240391deb29383dfd9ada3ef849b6cc8ebb053cef1` (a
> discrepancy with the previously documented `9ba8bdde…`, recorded as fact). **Delivered
> (`061a89e`) and installed (devops, 2026-12-19):** branch **`feat/concert-retake-collapse`** @
> **`be13c87`** (from `main` `f616862`) — **concert retake** (FR-CAP-29: Record / `R` on a
> finalized concert take asks `Start recording again?` / `Old clips will be overwritten.`; OK
> runs all preflights before deleting, replaces the take's own files in the same folder — foreign
> files kept — rebuilds the session with no clips at cursor 0 and rolls; `Open` and ordinary
> studio sessions unchanged) and the **collapsible Inputs/Tracks panel** (FR-MX-10: header
> chevron, 30 px header strip, `ui.inputsCollapsed`; studio and concert modes): review
> **`approve with comments` on `be13c87`** (no blockers; open follow-ups — `EPIC9_GAPS.md` §5.4x),
> gate 2 on `be13c87`: Release 12/12 `350.12 s`, ASan 12/12 `397.84 s`; merged **`061a89e`**.
> Local author facts — fast-set 3/3, `check_ui_ascii --i18n` OK, `add_test=12`; targeted
> integration on 105: `concert retake*` 2 passed / 89 assertions, `Inputs/Tracks panel: manual
> collapse*` 1 passed / 13 assertions. **The installed build was then `061a89e`** (incremental mac
> build, 48 steps, configure 7 s, build 11 s, total 19 s; **dmg**
> `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **14 932 721 B**, mtime **2026-12-19 15:46:47
> MSK**, sha256 `134cceaebee7e52ce51127e9cef2589ec85eb8fa015c2bd6b2ff92d627f8ed9a`, `hdiutil
> verify` VALID; **binary** `4ce127696a8cc159eef9c44df38624207122d74dd62e84d11422407386d0bb15`,
> 30.7M, `--version` 0.1.3, quarantine removed, volume unmounted, GUI not launched — **installed
> — awaiting owner acceptance**; rollback:
> `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261219T124659Z/` — prior
> P3+concert-prep binary `1538df7d…`). **The installed build is now `5bec73a`** (devops, 2026-12-20: P3 `76cbf02` + concert-prep
> `4f71621` + retake/collapse `061a89e` + recorder hotfix `5bec73a` — incremental mac build,
> `scripts/local-macos-build.sh --jobs 4`, configure 7 s, build 7 s, 48 steps, tests skipped,
> ccache 509/1003 = 50.75 %, cache 0.7/5.0 GB; **dmg**
> `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **14 936 030 B**, mtime **2026-12-20 21:52:15
> MSK**, sha256 `76a148dea11c65d4b5f7a8507d0388e5891178635c68c170d58bd477486686f3`, `hdiutil
> verify` VALID; **binary** `32 225 024 B`, mtime 2026-12-20 21:52:08, sha256
> `f1a698533bd114c16cc541a7b6516df92ea68172b73774ce98fd415fc918d05e` (= build = inside dmg),
> `--version` 0.1.3, Info.plist 0.1.3, quarantine removed, volume unmounted, GUI not launched —
> **installed — awaiting owner acceptance**; rollback:
> `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261220T185225Z/` — prior
> `061a89e` binary `4ce12769…`, 32 224 704 B, mtime 2026-12-19 15:47:02; 12 backups total, older
> untouched). **Recorder reliability hotfix — delivered in `main` (merge `5bec73a`, 2026-12-20;
> branch `feat/recorder-hotfix`: `d1a2588` + fix `6de3bc3`, from `main` `2fa9068`; delta review
> `approve with comments` on `6de3bc3`, no blockers/majors — Nit/Info + follow-up
> `setRoutingModel`/submix under lock; gate 2 on `6de3bc3`: Release 12/12 `352.61 s`, ASan 12/12
> `401.86 s`; the first ASan run failed on a stale `test_studio.cpp.o` built against the removed
> enum — not a code defect):** **FR-CAP-30** —
> preallocation growth reserves only the delta (macOS `F_PREALLOCATE`+`F_PEOFPOSMODE`
> `fst_length = delta`, `F_ALLOCATEALL`; Linux `fallocate(FALLOC_FL_KEEP_SIZE, 0, reservedBefore
> + delta)` idempotent total; low-water `step/4` + top-up to `written + step` (5 min); measured
> max tail 15 min/channel, 13 channels ≈ 1.569 GiB; `reclaimFilePrealloc()` at finalisation —
> `ftruncate(size+1)`→`ftruncate(size)`, SHA unchanged; best-effort — a failure only warns, the
> channel stays completed) and **FR-CAP-31** — a channel lock for the active concert recorder
> (`begin`/Open → finalize): stopping/remapping channels is refused with localised status
> (`Concert_ChannelLockedStatus`; Stop, trim, mute/solo, pan/gain, markers, MON/MAIN, rename
> allowed); `Session::undo()/redo()` are refused under the lock and `beginConcertRecording`
> clears the undo history (the plan is not undoable). Local/105: Mac fast-set 3/3, unit
> prealloc/guard 5/183, channel-lock 108/108, panel 29/29; Linux Release unit 227 / 83 921,
> `--i18n` OK, `add_test=12`. **Dmg/install — DONE (devops, 2026-12-20):** dmg `76a148de…`
> (14 936 030 B), binary `f1a69853…` (32 225 024 B, `--version` 0.1.3) — installed — awaiting
> owner acceptance; rollback `…20261220T185225Z/` = prior `061a89e` (`4ce12769…`). The installed
> build has P3-3/P3-4 UI, concert-prep, retake/collapse and the recorder hotfix.
> Incident + full session `~/concerts/concert-19-12-2026-full/` (10 channels, 3:18:43.94,
> `--verify` ok true) — `EPIC9_GAPS.md` §5.4y, plan — `PLAN_STUDIO_LEVEL.md` §2b, spec —
> `STUDIO_SPEC.md` 1.23.0 (delivered), lessons — `RECORDING_CONCERT_RUNBOOK.md`
> §6.5, hotfix regression — `MANUAL_TEST_CONCERT_PREP.md` §6. Then: owner acceptance
> (`MANUAL_TEST_CONCERT_PREP.md` §3a + base, `MANUAL_TEST_C4.md` §3a,
> `MANUAL_TEST_P1.md`/`MANUAL_TEST_C3.md`, `MANUAL_TEST_I18N.md`, `MANUAL_TEST_FX_WINDOWS.md`);
> **P2-1a automation core — delivered in `main` (merge `f95bbd2`, 2026-12-21)** (branch
> `feat/p2-1a-automation-core` from `main` `2c21da3`: `8e5cad0` core + fix `b8fd611`; delta review
> **`approve with comments`** on `b8fd611`, no blockers/majors — minor follow-ups; gate 2 on
> `b8fd611`: Release **12/12** `361.49 s`, ASan **12/12** `413.34 s` — gate on `8e5cad0` before
> the fix `359.71 s`/`410.05 s` is not canonical): track **pan**, **master volume/pan** and
> **linked-pair** curves
> through the generic Session API (`set/clear/offset/get Track`/`Master`/`PairAutomation`; legacy
> track-volume wrappers kept), one converter `src/studio/AutomationMap.h`, **master mute wins**
> over a master-volume curve (master-chain `MonitorLimiterPlugin` `rrsMasterMuted` zeroing in
> monitoring and offline render; FR-LIM-5 unchanged; fail-closed without the node), static setter
> curve guards (`setTrackPan`/`setMasterPan`/`setTrackGainDb` keep a live curve; `MixRecipeApply`
> pre-pass), orphan-curve warning on open (`warning: ignored orphan automation curve for missing
> parameter '<paramID>'`), undo/redo stack fix. Corrections: FR-AUT-2 — curve via
> `AutomatableParameter::getCurve()` (one curve per parameter; `AutomationCurveList::addCurve` is
> clip modifiers); FR-AUT-3 — mode per track (`Track::automationMode`, volume+pan share).
> Local facts: unit 230 / 84 016, integration `automation:*` 10/10 (422), regression 59/59
> (2 088) / 67/67 (2 421), Mac fast-set 3/3, `--i18n` OK, `add_test=12`. **P2-1c recipe v4 — delivered in `main` (merge `08f37c4`, 2026-12-21)** (branch
> `feat/p2-1c-recipe-v4` from `main` `f7e73a7`: `85f0e63`; review `approve with comments`, no
> blockers/majors; gate 2 on `85f0e63`: Release **12/12** `363.30 s`, ASan **12/12** `415.24 s`):
> `MixRecipe` **v4** — `panAutomation[]`, `masterAutomation` (volume/pan),
> `pairAutomation[]` by `pairId`; v4 fields rejected in `<4`; minimal writer (v1–v3
> byte-identical); **duplicates of `automation[]`/`panAutomation[]`/`pairAutomation[]` rejected**
> (`automation[]` tightening for v1–v3 too — was last-wins); capture writes a pair's curves once
> in `pairAutomation[]` (`optional: true`, members not duplicated); apply conflicts (`panAutomation`
> of a pair member is an error; member `automation[]` + pair `volume` is a conflict; unknown
> `pairId`: optional → warning/skip, else error); cheap P2-1a fixes (pair-offset no-op, reopen
> master-mute fail-closed, `Session.h:3024`). Facts: unit 231 / 84 201 (`mix recipe v4` unit 185
> assertions), `mix recipe v4:*` 2/2 (196), `automation:*` 12/12 (472), regression passed, Mac
> fast-set 3/3, `--i18n` OK, `add_test=12`. **P2-1b modes/write-on-move — delivered in `main`
> (merge `1fdc21e`, 2026-12-21)** (branch `feat/p2-1b-modes-write` from `main` `03f9712`:
> `110f773` + fix `5e77759`; delta review **`approve with comments`** on `5e77759` — M1/M2
> closed; gate 2 on `5e77759`: Release **12/12** `371.60 s`, ASan **12/12** `421.95 s`):
> per-track modes
> `read/touch/latch/write` (`AutomationModes.h`, persist in Edit, one undo `Automation mode`),
> write-on-move (one pass = one undo transaction `Automation pass`, dirty by open actions,
> touch/write punch-out, latch to stop, `write→latch` for the master only when actually recorded,
> offline render resume, `isRecording()` guard, pair refusal), generalized offset gestures for
> track pan / master volume/pan, mixer write/trim/offset routing, `WR` badge, keys
> `Auto_BadgeWrite`/`Auto_NotPlayingHint`/`Auto_WriteFailed`/`Auto_PassRecorded`. Facts: unit 233 /
> 84 450, `automation:*` 20/20 (737), regression 47/47 (2 454)/13/13 (553), Mac fast-set 3/3,
> `--i18n` OK, `add_test=12`; gate on `110f773` before the fix `366.91 s`/`421.01 s` — not
> canonical. **P2-1d lane UI — delivered in `main` (merge `f52f156`, 2026-12-21)** (branch
> `feat/p2-1d-lane-ui` from `main` `689e42c`: `ef80e71` + fix `553e40c`; delta review **`approve
> with comments`** on `553e40c` — M1/M2 closed, engine-parity test 75 assertions; gate 2 on
> `553e40c`: Release **12/12** `370.91 s`, ASan **12/12** `427.92 s`; gate on `ef80e71` before the
> fix: Release 12/12 `370.24 s`, ASan 11/12 — `playback_selftest` flake, passed on `553e40c` — not
> canonical): `AutomationLaneLayout.h`
> (64 px lane = header 22 + curveBand 38 + 4 under the selected track, master lane, gutter
> 112 px, 9 px point hit, 8 px Bézier handle, engine-compatible Bézier/`getValueAt`/
> `getBezierHandle`, no regressions of the lane geometry), `AutomationSnap.h` (off/0.1/0.25/1 s,
> Alt bypass), `AutomationLaneModel.h` (settings `ui.automation*`), Session point API
> (`AutomationCurveTarget`, `add/move/setCurve/delete/clear/get`, `getIgnoredOrphanAutomationCount()`,
> `getAutomationPassStartSeconds()`), lane in `MainComponent` (open/close via `AUTO`/`×`, points/
> Bézier, Vol/Pan/modes, snap, live pass `WR`, orphan hint, `EditActionLock` `"automation"`
> 6→7, busy scrim, `isRecording()` guard, pair lane via pair API — no mode selector/live),
> `AUTO`/`WR` badges, **39 `Auto_*` keys** (4 from 1b + 35 new). Facts: unit 241 / 183 835 (+8),
> `automation:*` 24/24 (1006) (+4), regression 75/75 (2 702), Mac fast-set 3/3, `--i18n` OK,
> `add_test=12`. **P2-1 (1a+1b+1c+1d) is in `main`.** **Dmg/install DONE (devops, 2026-12-21):** build `f52f156` — dmg `3335bcd6…`
> (15 024 934 B, mtime 2026-12-21 18:37:34 MSK, verify VALID), binary `51fd6e04…` (32 420 704 B,
> `--version` 0.1.3, GUI not launched) — **installed — awaiting owner acceptance**; rollback
> `…20261221T151534Z/` = prior `5bec73a`. **P2-2a plugin parameter automation core — delivered
> in `main` (merge `a666dee`, 2026-12-21)** (branch `feat/p2-2a-plugin-automation-core` from
> `main` `becd934`: `0ee88b9` core + test fixes `dcb3063`/`2b07f75` — UAF in test only; review
> **`approve with comments`** on `0ee88b9`, no blockers/majors; gate 2 on `2b07f75`: Release
> **12/12** `375.97 s`, ASan **12/12** `434.23 s`; ASan on `0ee88b9`/`dcb3063` failed on the test
> UAF): FR-AUT-8 phase 2 core — `PluginParameterMap.h` (normalized ↔ native via
> `NormalisableRange`, `validatePoints`, max 10 000 points), listing builtin/external effect
> parameters on tracks (incl. return/bus) and master
> (`getTrackPluginAutomatableParameters`/`getMasterPluginAutomatableParameters`; protected
> `VolumeAndPan`/`LevelMeter`/`rrsMonitorLimiter`/`rrsLoudnessMeter`, instruments and clip
> plugins excluded), `get/set/clearPluginParameterAutomation` (normalized 0..1; `persist=false`;
> `bypass=false`; `updateToFollowCurve`; `restartPlayback`; save), point CRUD via plugin-kind
> `AutomationCurveTarget`, static guards (`setPluginParameterValue`,
> `ExternalPluginParameterUndoAction`), render ≥ 1 dB RMS (~8.5/8.5/9.54 dB), state+curve/reopen.
> Scope v1: effects on tracks/bus/master; **clip plugins and instruments are out**; write-on-move
> (**2b**), recipe v5 (**2c**), UI lane picker / FX ParamRow (**2d**) are next. Facts: unit 243 /
> 183 904, `automation:*` 29/29 (1 450), regression 100/100 (4 846), Mac fast-set 3/3, `--i18n`
> OK, `add_test=12`. Installed build `f52f156` is unchanged — awaiting owner acceptance; a new
> dmg is built after 2b–2d / by decision. Spec 1.25.0 (delivery note), `EPIC9_GAPS.md`
> §5.4z–§5.4z5, `HANDOFF_MIX_MASTERING.md` §7.17–§7.21; UX spec `docs/UX_AUTOMATION.md`,
> checklist `docs/MANUAL_TEST_P2.md` (1a–1d delivered; 2a core delivered; 2b/2c/2d pending;
> acceptance on the installed `f52f156`).
> Owner acceptance of the installed build `f52f156` is still pending
> (`MANUAL_TEST_CONCERT_PREP.md` §3a + base, `MANUAL_TEST_C4.md` §3a,
> `MANUAL_TEST_P1.md`/`MANUAL_TEST_C3.md`, `MANUAL_TEST_I18N.md`, `MANUAL_TEST_FX_WINDOWS.md`).
> Then: P4 → **P5** (backlog): stereo spread /
> width (Haas / doubler / widener) for any source — track/instrument, group/bus, bus-return,
> master — plus **own plugins developed as separate plugin projects** (hosted like third-party
> plugins, never bundled; owner decision 2026-12-19, FR-MM-17 / D34, NG9 clarified, ADR 0006
> planned) → P0.5b → package R → agent; the macOS runner fix — after the concert as a separate
> line; P3-3/P3-4 UI, concert-prep and retake/collapse open follow-ups stay open (`EPIC9_GAPS.md`
> §5.4v / §5.4w / §5.4x).

> **Status: pre-alpha (v0.1.7).** Epics 0–5 are **delivered**: capture/monitor/export,
> multitrack device-agnostic I/O with software cue mixes, a mixer with routing and
> **VST3 / LV2 / AU** plugin hosting, clip editing (fades, comping,
> time-stretch), and MIDI with a piano roll and virtual instruments. **Epics 6–7**
> (auto-update + packaging polish, and hardening/hardware acceptance) are **open**;
> **Epic 8** (Arrangement UX) is **defined but not started**; **Epic 9** (concert
> pipeline) has stage **R1 — read-only concert-master session import — delivered and
> accepted on the real `lissa-day-041226` session (macOS, 2026-12-06: 4 channels → 4
> tracks, 1 region, 1 link pair, JSON `--verify` `ok: true`, nothing written into the
> session)**, stage **R2-A — the native concert recorder** and the owner's **R2b**
> overdub stage (Inputs/Tracks, takes from the cursor, monitor modes, input trim)
> **delivered** on `feat/mix-mastering` (2026-12-06 … 2026-12-08, not yet merged or
> tagged), **R3 in progress** (user zoom + follow scroll + `--bench-project` landed 2026-12-08;
> the 18-channel 56-minute SLA is not measured), **R4 partly delivered** (per-track stereo meters,
> master-plugin output protection, stems selection with progress/cancel, gain staging) and **R4b's
> model half delivered** (routing model, Edit-state persistence, presets, input `MON` bus; review
> `changes requested` on `660b3fa` → `915bb86` → `94d5906` and `3c2e925`, both **`approve`d**,
> `EPIC9_GAPS.md` §7.2), with the routing UI, `TRK→MON` audio, R5–R7 and
> the recorder's **soak gate** still open
> (see [`EPIC9_GAPS.md`](docs/EPIC9_GAPS.md)). The living per-epic status is in
> the `docs/EPIC*_GAPS.md` files (see the
> [docs index](docs/README.md)); the canonical roadmap is
> [`docs/STUDIO_SPEC.md §9`](docs/STUDIO_SPEC.md#9-roadmap-epics-09).

## Features

| Epic | Delivered | Status |
|------|-----------|--------|
| **0 — Bootstrap** | Licensed (AGPLv3) CI-driven repo; C++20 + pinned JUCE/Tracktion submodules; macOS + Ubuntu CI producing unsigned `.dmg` / `.deb` / `AppImage`. | ✅ |
| **1 — Walking skeleton** | Capture → software monitor → 24-bit WAV export on one stereo track; CoreAudio / ALSA `hw` device selection (buffer + sample rate); Tracktion-native save/open, autosave and crash recovery. | ✅ |
| **2 — Multitrack + device-agnostic I/O** | 1..N-channel input mapping and multitrack recording/overdub (up to 16 tracks); basic mixer (fader/pan/mute per track and master, solo per track) with peak/clip metering; count-in/metronome. Punch-in/out and loop-recording remain open. | ✅ (targets open) |
| **3 — Mixer + routing + plugin hosting** | Per-track output assignment, submix folder tracks and aux sends; **VST3** (default), **LV2** (on by default), **AU** (macOS); out-of-process scan, in-process hosting; plugin state + named presets; software cue mixes; stems and region export. | ✅ (basic UI) |
| **4 — Editing** | Move/trim/split/duplicate/loop/delete/mute clips; per-clip fades and equal-power crossfades; non-destructive comping; undo/redo; time-stretch/pitch (Signalsmith Stretch, MIT). Snap/grid/markers/tempo and automation are deferred. | ✅ (targets open) |
| **5 — MIDI + virtual instruments** | MIDI input + routing, MIDI recording, piano-roll editing, and virtual-instrument hosting (instrument slot separate from the effect chain); MIDI and audio coexist and export together. | ✅ |
| **6 — Auto-update + packaging polish** | Sparkle (macOS) / AppImageUpdate (Linux); release automation. | ⏳ open |
| **7 — Hardening** | Crash-recovery UX, performance validation (16 tracks, ~32 plugins, < 10 ms), scanner-crash isolation, soak testing; on-hardware acceptance. | ⏳ open |
| **8 — Arrangement UX** | Device sidebar, in-lane track controls, waveforms, runtime diagnostics (28 px LAT/XRUN/CPU strip + active-channel input meters), timeline zoom/snap, loop/punch recording (see [`EPIC8_GAPS.md`](docs/EPIC8_GAPS.md)). | ⏳ in progress — phases 1a/1b/2/input/3a/3b delivered; phase 4 partial; phase 5 open |
| **9 — Concert pipeline** | *Delivered so far:* (R2-A) **record** 18–32 channels into a `cm`-compatible session (`record.json` v3 + `journal.jsonl` + `audiofiles/`, preallocation, disk guard, ≤ 2 s flush, device-loss auto-stop, RF64 repair, per-channel meters, role presets, record dialog) — **training sessions only** until the soak gate passes; (R2b, owner stage) Inputs/Tracks model, takes recorded from the cursor with unique names, duplicate takes, Monitor `Console`/`Studio` + gate, digital input trim, always-live meters; (R1, **delivered & accepted**, macOS 2026-12-06 on the real `lissa-day-041226`) open a session **read-only** (markers → named regions); (markup stage, **`approve`d on `7d2bf2a`**, owner acceptance pending) **author** markers/regions in the `Markup` list panel — add at the playhead, make a region from the selection, inline name/time edit, delete from a row, click a row → playhead — **and by a drag on the ruler** (point flag, region edges and body; one drag = one undo step = one write, `Esc` cancels), with the Edit as the source of truth and `studio/notes.json` as the audit copy (FR-CM-8); **(2026-12-14) headless mixing tooling in `main`** — region export (`--export-regions`), strict JSON mix recipe (`--apply-mix`), 8 built-in Tracktion effects, track volume automation, export lock — and the real `concert-2026-12-12` was mixed with it ([`HANDOFF_MIX_MASTERING.md`](docs/HANDOFF_MIX_MASTERING.md) §6); next stage — GUI tools, R6, assistant agent: [`PLAN_MIX_GUI_AGENT.md`](docs/PLAN_MIX_GUI_AGENT.md). *Open:* (R2 remainder) journal runtime recovery, `cm-record verify\|repair` wrapper, soak parity; (R3) responsiveness + time zoom — **in progress** (view + `--bench-project` in; SLA pending); (R4 — **partly delivered**) stereo meters, master-plugin output protection, stems selection + progress/cancel and gain staging are in; open: master chain UI for user plugins, region scope, link-pair UI; (R4b — **model half delivered**: routing model, Edit-state persistence, presets, input `MON` bus; review `changes requested` on `660b3fa` → `915bb86` → `94d5906` and `3c2e925`, both **`approve`d**) open: the routing lists / Monitor panel / Routing tab, `TRK→MON` audio, console-free acceptance on the XR18; (R5–R6) automate fader/pan, LUFS + true-peak mastering, reference A/B, deliver 24-bit WAV. Requirements: FR-CAP-*, FR-CM-*, FR-MM-*, **FR-MX-\*, FR-MET-\*, FR-LIM-\*, FR-AUT-\*, FR-MST-\*, FR-AB-\*, FR-RTM-\***, NFR-CAP-*, NFR-MM-*, **NFR-MX-\*, NFR-MST-\*** in [`STUDIO_SPEC.md §3.9/§3.10/§3.11–3.13/§3.15/§4.8–4.10`](docs/STUDIO_SPEC.md#39-mixing--mastering-the-studio-as-the-mixmaster-host). | ✅ **R1 accepted, R2-A + R2b delivered, markup stage + headless mixing tooling delivered** (owner acceptance pending); R3 in progress; R4/R4b partly delivered; R5/R6 partial slices, R7 open; soak gate not passed |

## Known limitations

- **One audio device at a time.** The engine opens a single input device and a
  single output device (no multi-interface aggregation); all I/O therefore shares
  one clock, with no cross-device drift compensation or resampling.
- **Track/master metering is stereo L/R** — stereo/multi tracks and the master draw two bars (per-channel
  peak hold and clip, `MixerPanel.cpp`, `a0e89e8`; FR-MET-1/2); a mono track draws one bar
  (FR-MET-1, `MixerMeterModel::meterIsMono` — **delivered** `4f71621` and installed: one full-width bar for an
  input track with `InputLayout::Mono` / concert mono channels, two for stereo/multi and the
  master; `CompactMeters` and `InputsTracksPanel` conform; `EPIC9_GAPS.md` §5.4w). The
  **recording input meters** (up to 32 physical channels, Epic 9 R2/R2b) are a separate subsystem
  and are also per-channel.
- **Output protection is the master plugin, not a device-callback clamp.** The former
  «unconditional −1 dBFS clamp in the last device callback» could not work (Tracktion writes the real
  output buffer; our callbacks receive a temporary one) and is **withdrawn** (FR-CAP-27, revised
  2026-12-10). Protection is a **master-plugin** component ([§3.11.3](docs/STUDIO_SPEC.md#3113-master-limiter-fr-lim-16)):
  `LIM off` = always-on hard ceiling **0 dBFS**, `LIM on` = user ceiling (default **−1.0 dBFS**,
  range **0…−6**), **bypassed in offline render** (level is set by the R6 normalisation).
  **Implemented** as a real master plugin (`b18653b`, `2e05e6c`, `07d6bcf`); still open: the
  «heavily limited» warning (GR > 6 dB for 2 s) and keeping the state in `notes.json` as
  FR-LIM-6 words it (it lives in the Edit state today).
- **The master bus has a plugin-chain UI for built-in and external user plugins** (P3-2, merged
  `4bc00dc`: `Master` source in the FX window, insert/remove/move Up-Down/editor/bypass, budget 16,
  protected system inserts, live LUFS-I/S/TP/LRA + limiter GR; FR-MM-8/FR-MX-5) and the P3-3/P3-4
  UI is delivered (`76cbf02`: FX copy/paste settings/chain, `To track...` picker, region apply
  dialogs, scene badges, apply warnings; `EPIC9_GAPS.md` §5.4v). Still open: region-as-scope
  (FR-MM-4/FR-MX-7), link-pair strips (FR-MX-4), track reorder/clip drag, and the P3-3/P3-4 UI
  follow-ups (M-A empty-chain cleanup is Major, etc. — HANDOFF §7.13).
- **The monitor is silent in builds before the R4b routing lists, except with `Overdub 1 mic`.** With
  the input device monitor off, the `MON` bus is the only monitor path, and this build's UI cannot
  create `MON` cells yet: the `Monitor` button is audible only with the `Overdub 1 mic` preset (which
  creates `IN 1 → MON`). Build limitation, not a defect; the cells come with the `Rec`/`Track`/`Mon`
  lists.
- **Input monitoring is the `MON` bus only (v1, owner decision 2026-12-10).** An input is monitored
  post-trim through the routing `MON` bus — not through the FX chain or fader of the track being
  recorded. The Tracktion device monitor is set `off` **inside the `configureTracks` pass** since
  `94d5906` (`monitoringEnabled` is not involved there; a test hook reads the device mode during the
  pass). Per-source level/mute exist in the model but have **no UI yet**, and there is **no overall
  monitor level** (FR-RTM-4/11) ([`EPIC9_GAPS.md`](docs/EPIC9_GAPS.md) §7.2).
- **Zoom is user-controlled now, but the SLA is unproven.** The arrangement window is a persisted
  user view (Cmd/Ctrl+wheel zoom at the pointer, Shift+wheel pan, `F` Fit, `Shift+F` follow) and is no
  longer re-fitted when the session grows (Epic 9 R3, `d91b3b2`); peak caching and the 18-channel
  56-minute SLA numbers are still open (FR-MM-14, NFR-MM-1…4).
- **Markers and regions are drawn and authored; region-as-scope and automation are not.** Epic 9 R1
  imports a concert-master session's markers/regions into the Edit (FR-CM-2) and `87aa730` draws them on
  the ruler and the lanes (a click within 5 px of a flag moves the playhead). The **markup stage** adds
  authoring (FR-CM-8): a `Markup` list panel — *Add marker* at the playhead, *Make region* from the
  selection, inline name/time edit, delete from a row, click a row to move the playhead — with the Edit
  as the source of truth and `studio/notes.json` as the audit copy, **and a drag on the ruler**
  (`a90782e`/`a1e4077`: a point flag, a region's edges and its body; one drag = one undo step = one
  write; seek/scrub by click/drag, the `Shift`+drag export selection and the 5 px flag click unchanged).
  Still open: region as **scope** (focus/solo/zoom-to-region/render, FR-MM-4 / FR-MX-7) and fader/pan
  **automation** (`AutomatableParameter` exists upstream but is not wired, FR-ED-7 / FR-MM-6, Epic 9
  R4/R5).
- **The mastering render, live master loudness and reference A/B** — the mastering render (LUFS
  normalisation / true-peak hold-back, `.report.json`, `--measure`) and the live master meter
  (LUFS-I/S/TP/LRA + limiter GR, P3-2) are in the tree; **reference A/B** against the `cm` master
  (FR-AB-1…5) is still open
  ([§3.13](docs/STUDIO_SPEC.md#313-mastering-delivery-and-reference-ab-stage-r6-planned); see
  [`docs/EPIC9_GAPS.md`](docs/EPIC9_GAPS.md)).
- **No stereo spread / width (Haas / doubler / widener) yet, no own DSP in the core.** Stock
  Tracktion effects have no Haas/widener (`reverb` has a width control, `chorus` is fixed-parameter,
  `delay` is L=R); buses/sends/return can carry a stereo wet path. The universal stereo-width tool
  for any source and **own plugins as separate plugin projects** (not bundled) are the **backlog
  P5** package (owner decision 2026-12-19, FR-MM-17 / D34; mono-safe acceptance).
- **The concert recorder has no runtime recovery from its journal.** R2-A writes and flushes
  `journal.jsonl` (≤ 2 s) and keeps every growing take readable, but re-opening a crashed session does
  **not** finalise channels from the last valid line, and there is no in-app `cm-record verify|repair`
  wrapper: verify with the CLI ([`docs/EPIC9_GAPS.md`](docs/EPIC9_GAPS.md) §4.2).
- **A restart-assembled take is a plain WAV.** When a take had to be restarted after an engine
  rebuild, the segments are concatenated into a fresh canonical WAV; there is no RF64 writer for that
  merged file, so an assembled take above 4 GiB (≈ 8.28 h of 24-bit/48 kHz mono) is out of contract.
  Single-segment takes keep JUCE's own automatic RF64 switch, and `WavRepair` now checks RF64 `ds64`
  headers instead of reporting them `consistent` unexamined.
- **XRUN counter in the status line** — the status row shows the open audio device's stream-gap
  counter (`juce::AudioIODevice::getXRunCount()`, CoreAudio/ALSA) over a 2 s activity window; a
  backend that does not expose a counter shows `--` (unavailable, not 0). Live xrun under load
  has not been verified headless — pending manual check. The concert recorder still journals its
  own `xrun` events for headless reports.
- **Open (prepare the concert session without starting the take) is delivered in `main`**
  (`4f71621`, FR-CAP-28, `PLAN_STUDIO_LEVEL.md` §4.5): the dialog gets `[Open][Record][Cancel]`;
  Open prepares via `beginConcertRecording` and waits for the transport Record (status
  `Concert session ready: {n} channel(s). Press Record to start.`), dialog Record keeps prepare +
  immediate start; closing without a started take finalises `record.json` as **`status:
  planned`** (cm schema DATA-04; `cm import` rejects it as `recording-planned`; a take that
  started with 0 frames stays `failed`/`channel-error`). Fader wheel / fine drag at 0.1 dB
  (FR-MX-9; `FaderDragMath.h`, debounced save, Inputs `WheelSlider`; the dialog's `makeup` trim is
  not changed — open follow-up) and the mono-VU fix (FR-MET-1) are delivered too and in the
  installed build (dmg `da877660…`, binary `1538df7d…`, installed — awaiting owner acceptance).
  Open follow-ups — `EPIC9_GAPS.md` §5.4w.
- **Recorder defect fixed and delivered (`5bec73a`: FR-CAP-30/FR-CAP-31; in the installed build
  `5bec73a`, awaiting owner acceptance):** on macOS the prealloc growth path
  reserved `grown` on top of the already allocated blocks (~170 GiB of tail for ~13 GB of data on
  the 2026-12-19 concert), and stopping an individual channel in a concert take made
  finalisation trim every channel to the shortest (13 WAV → 1:42:15; the active 9 channels lost
  1:36:32). The hotfix reserves only the delta, releases the tail at finalisation (best-effort)
  and locks the channels for the active concert recorder. A rescue clone and a full 10-channel session
  `~/concerts/concert-19-12-2026-full/` (3:18:43.94, `--verify` ok true) were built from the
  incident; see `EPIC9_GAPS.md` §5.4y and the runbook lessons in
  `docs/RECORDING_CONCERT_RUNBOOK.md`.
- **A duplicate take is a copy of the primary take.** Two armed tracks on one input are allowed, but
  the engine records an input once, so the second track receives a byte copy of the first take.
- **Record channel presets are built in** (`band-18`, `band-8`, `board-2`; roles → channel N); there
  is no JSON import/export of a channel map yet.
- **Live concerts are still recorded with `cm-record`.** The studio's recorder replaces it only after
  soak parity (2 h × 18 ch, 3 h × 32 ch, `cm-record verify` green, `kill -9` drill) — **neither soak
  has been run**, so the studio records training sessions only; see
  [`docs/RECORDING_SOAK.md`](docs/RECORDING_SOAK.md).
- **P2-1 (automation core, recipe v4, modes/write-on-move, lane UI) is delivered in `main` and
  installed in `f52f156` (devops 2026-12-21; dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…`
  32 420 704 B, `--version` 0.1.3; installed — awaiting owner acceptance; rollback `5bec73a`).
  **P2-2a plugin-parameter automation core** is **delivered in `main`** (merge `a666dee`) — not in
  the installed build `f52f156`; **still open:** plugin-parameter
  write-on-move (**2b**), recipe v5 (**2c**), UI lane picker / FX ParamRow (**2d**); clip plugins
  and instruments are out of v1; linked-pair live write/pair mode and the pair strip are follow-ups
  (FR-MX-4); `AUTO` threshold 16–23 px may clip text / strips < 54 px hide the badge; GUI
  visuals/status after drag/undo are manual-check items.
- **Monitoring is manual and headphones-only by design.** Soft monitoring is off by default and is
  never enabled automatically; it is refused while any input trim is above 0 dB, an in = out device
  shows an acoustic-loop warning, and the studio output is protected by the master-plugin limiter
  (`LIM off` = hard 0 dBFS ceiling, `LIM on` = the user ceiling; bypassed in offline renders).
  Speakers with an open microphone are how you get feedback.
- **Per-track output routing to arbitrary output pairs is out of scope** — the mix plays through the
  studio master (Out 1/2); master and submix-folder (bus) outputs still cannot be routed to a
  specific physical output pair.
- **No punch-in/out and no loop-recording** (FR-REC-7, a `[target]`).
- **Plugin hosting is in-process** (only *scanning* is out-of-process), so a
  crashing plugin can take down the host (decision D23).
- **CLAP is not supported** (NG4); **LV2 hosting is on by default** (opt out with
  `-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF`); **VST2 is not shipped** (D24); **AU** is
  macOS-only.
- **Linux uses ALSA `hw` directly with no fallback** — if PipeWire/PulseAudio holds
  the device, the open fails with `EBUSY` and a clear error is surfaced (no silent
  fallback to another backend).
- **Real MIDI hardware and third-party VST3/LV2/AU instruments have not been
  exercised yet** — MIDI verification is synthetic (the built-in `4osc`/sampler
  stand-in instruments) and the piano roll is basic.

## Requirements

- **macOS 12+** (CoreAudio) or **Ubuntu 24.04+** / compatible Linux (ALSA `hw`).
- A **C++20** compiler (Apple Clang / Clang / GCC) and **CMake ≥ 3.22**.
- Engine dependencies (pinned git submodules):
  **JUCE 9.0.3**, **Tracktion Engine 3.5.0**, and **Signalsmith Stretch 1.1.0** —
  exact commits and the verified compatibility verdict are in
  [`DEPENDENCIES.md`](DEPENDENCIES.md).

## Build

Clone the pinned dependencies (non-recursive on purpose — see
[`DEPENDENCIES.md`](DEPENDENCIES.md)), then configure and build:

```bash
git submodule update --init
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

**Linux build dependencies** (Ubuntu 24.04), as used in CI
([`.github/workflows/ci.yml`](.github/workflows/ci.yml)):

```bash
sudo apt-get update
sudo apt-get install -y --no-install-recommends \
    build-essential libasound2-dev libfreetype6-dev libfontconfig1-dev \
    libgl1-mesa-dev libx11-dev libx11-xcb-dev libxext-dev libxinerama-dev \
    libxrandr-dev libxcursor-dev libxcomposite-dev libxi-dev libxfixes-dev \
    libwebkit2gtk-4.1-dev dpkg-dev fakeroot
```

## Run

```bash
# macOS (app bundle)
build/raw_radio_studio_artefacts/Release/raw-radio-studio.app/Contents/MacOS/raw-radio-studio

# Linux (executable)
build/raw_radio_studio_artefacts/Release/raw-radio-studio
```

Launched without arguments, the app opens the session window: select the audio
device, add/map tracks, arm, record, monitor, edit, mix and export. Sessions are
saved as `.tracktionedit`; autosaved versions (`.tmp_<name>`) and recorded takes
under `Recordings/` are offered for recovery if the previous run ended
unexpectedly.

### Headless / diagnostic flags

Handled before the single-instance gate, so they run without opening a window
(see [`src/main.cpp`](src/main.cpp)):

```bash
raw-radio-studio --version                          # banner: 0.1.7  (JUCE 9.0.3, Tracktion Engine 3.5.0)
raw-radio-studio --list-devices                     # audio backends + MIDI inputs/outputs
raw-radio-studio --selftest-record <s> <out.wav>    # capture the input to a 24-bit WAV [--device "<substr>"]
raw-radio-studio --selftest-multitrack <s> <out>    # per-input-channel WAVs + per-channel stats
raw-radio-studio --selftest-plugin-scan [--rescan]  # out-of-process scan, print hosted formats + count
raw-radio-studio --selftest-time-stretch <s>        # Signalsmith Stretch smoke path
raw-radio-studio --selftest-midi [<out.wav>]        # render a MIDI clip through the stand-in instrument
# Epic 9 (concert pipeline):
raw-radio-studio --open-project <dir> [--verify]    # open a cm project / recording root; --verify = read-only JSON report
raw-radio-studio --selftest-concert-session <dir>   # write a cm-compatible session from synthetic audio (no device)
raw-radio-studio --record-session <dir>             # record a cm-compatible session from the real device
        [--roles a,b,c] [--concert "Name"] [--slug folder] [--preset band-18] [--seconds N]
        [--churn-after N] [--simulate-device-loss-after N]   # diagnostics: engine rebuild / unplug
raw-radio-studio --selftest-playback <dir|file.wav> [--seconds N]   # does the graph pull the device?
raw-radio-studio --selftest-inputs <session|edit> [--seconds N] [--device "<substr>"] [--allow-monitor]
                                                     # input meters / Monitor / trim; monitoring stays OFF
                                                     # unless --allow-monitor (headphones only)
raw-radio-studio --bench-project <session|edit> [--seconds N]
                                                     # R3: openMs, firstSoundMs, spanStableWhileGrowing,
                                                     # scrollFps, zoomOpsPerSec as JSON
```

## Tests

Unit tests (`raw_radio_studio_tests`, 144 cases) and headless integration tests
(`raw_radio_studio_integration_tests`, 165 cases; linked against the real engine with no
audio device) run via CTest — case counts as of `3c2e925`, taken from the agent's run, not
re-measured for this file — together with the headless helpers
(`raw_radio_studio_open_project_verify`, `…_concert_churn`, `…_concert_check_helpers`,
`…_concert_churn_skip`, `…_concert_device_loss`, `…_concert_device_loss_skip`,
`…_playback_selftest`, `…_inputs_selftest`, `…_rebuild_from_record`, `…_ui_ascii` — **12 CTests in
total**: 2 test binaries + 10 headless helpers; the device-dependent ones skip with exit 0 when
the machine cannot run them — no input device, or fewer input channels than the take needs):

```bash
ctest --test-dir build -C Release --output-on-failure
```

Hardware-dependent behaviour (recording, monitoring, cue separation on a real
multi-out interface) is verified manually.

## CI (optional, recommended)

CI is **optional evidence, not a merge or acceptance gate** (owner decision, 2026-12-15 —
[`docs/DEVELOPMENT.md`](docs/DEVELOPMENT.md) §1): the canonical gate is the local Release + ASan
`ctest` on the Linux build machine. It is **recommended**: one `gh workflow run ci.yml --ref main`
(`workflow_dispatch`) run per candidate — on the self-hosted runners it is fast and free (~6 min
warm: macOS 1m47s, ubuntu 5m17s, ASan 5m36s) and gives Linux + macOS + packaging + ASan on clean
environments; a red optional run is a finding, not an automatic block. [`.github/workflows/ci.yml`](.github/workflows/ci.yml) runs on
**self-hosted runners** — the project's own machines, with GitHub only as the orchestrator:

- **Linux jobs** (`build` + package, `asan`, `release`) — the **105 box**, labels
  `self-hosted, linux, x64` (x86_64, Ubuntu 24.04, 12 cores / 62 GB RAM; a user systemd service,
  runner in `~/actions-runner`; the runner user has no `sudo`, the toolchain and the JUCE dev
  packages are pre-installed and the jobs verify them);
- **macOS job** (`build` + unsigned `.dmg`) — the **Mac**, labels `self-hosted, macos` (arm64, a
  LaunchAgent, runner in `~/actions-runner`; `nice -n 10 --parallel 8`; **no `Xcode.app`** — Command
  Line Tools only, cmake + Apple clang; signing/notarisation stay deferred).

It is triggered only by **`workflow_dispatch`** or a **`v*` release tag** — never by a pull request or
a push to `main` (the runners execute repository code, so PR triggers are deliberately absent). No
static IP, domain or open ports are needed: the runners connect out over HTTPS. There is no fallback
to GitHub-hosted runners — returning temporarily is a one-line `runs-on` change. ccache lives on the
runner disk (`$HOME/.cache/ccache`: 10G cap on the Mac, 5G on Linux; the ASan leg has its own
`~/.cache/ccache-asan`, 5G), no `actions/cache`; `apt-get`/`brew install` are not run by the jobs.
The macOS job runs the **fast, device-free test set only** (`raw_radio_studio_tests`,
`raw_radio_studio_concert_check_helpers`, `raw_radio_studio_ui_ascii`, `--timeout 600`); the full
`ctest` runs on the Linux leg, ASan is Linux-only. Run one with
`gh workflow run ci.yml --ref main` (recommended: one per candidate), watch it with `gh run watch
<id>`, read it with `gh run view <id> --log`, fetch artifacts with `gh run download <id>`. Watch the 105 disk (~42 GiB free on `/home`) and the ccache caps. A
warm-ccache run (`49495080809`) took macOS **1m47s**, Linux **5m17s**, ASan **5m36s**.

## Documentation

- **[`docs/STUDIO_SPEC.md`](docs/STUDIO_SPEC.md)** — the canonical specification:
  vision, requirements, architecture, licensing, build/CI/release plan, and the
  Epic 0–8 roadmap.
- **[`docs/USAGE.md`](docs/USAGE.md)** — task-oriented usage guide (plugins,
  presets, routing, cue mixes, editing, MIDI, stems/region export) using the
  actual UI names; **[`docs/USAGE_RU.md`](docs/USAGE_RU.md)** is the Russian
  translation (the English guide is authoritative if they diverge).
- **`docs/EPIC2_GAPS.md` … `docs/EPIC5_GAPS.md`** — the **living per-epic status**:
  what is delivered and exactly which items remain open.
- [`DEPENDENCIES.md`](DEPENDENCIES.md) — pinned submodules and the JUCE ↔
  Tracktion compatibility verdict.
- **[`docs/adr/`](docs/adr/README.md)** — Architecture Decision Records (0001:
  mixing & mastering in the studio / determinism trade-off; 0002: the
  concert-master session-import contract; 0003: native recorder vs supervisor;
  0004: cm-compatible recording format + delegated verify/repair; 0005: the
  recorder switch gate).
- **[`docs/RECORDING_SOAK.md`](docs/RECORDING_SOAK.md)** — the two soak protocols
  (2 h × 18 ch, 3 h × 32 ch), what to measure, the `kill -9` and RF64 drills, and
  the gate sign-off table.
- Agent/knowledge playbooks: docs/AUDIO_PLAYBOOK.md, docs/DEV_PLAYBOOK.md, docs/SOURCES.md (EN)
- [`docs/README.md`](docs/README.md) — documentation index.

## Contributing

Contributions use the **Developer Certificate of Origin (DCO)** — sign off your
commits with `git commit -s`. No CLA. See [`CONTRIBUTING.md`](CONTRIBUTING.md)
and the [`DCO`](DCO) text.

Every change package — a commit or a series — must pass a **code review with an
`approve`** before a build is installed or the next stage starts. The gate order
(local Release + ASan `ctest` → review → owner acceptance → commit/merge; CI is optional but
recommended — see the CI section above) and the definition-of-done checklist are in
[`docs/DEVELOPMENT.md`](docs/DEVELOPMENT.md).

## License

Licensed under the **GNU Affero General Public License, version 3 (AGPLv3)** —
see [`LICENSE`](LICENSE).

This project combines Tracktion Engine (GPLv3-or-later, free tier) and JUCE
(AGPLv3, free tier); the combined work is distributed under **AGPLv3** via GPLv3
§13 / AGPLv3 §13. MP3 export uses the vendored **LAME 3.100** encoder
(LGPL-2.0-or-later; `gain_analysis` LGPL-2.1-or-later) shipped as a **separate
shared library** (`libmp3lame.0.dylib` / `libmp3lame.so.0`) linked dynamically;
its texts are in [`LICENSES/`](LICENSES/) and the relink/replace guide is
[`docs/REBUILD_WITH_LAME.md`](docs/REBUILD_WITH_LAME.md). Third-party licensing
composition and the pinned inventory are documented in [`NOTICE`](NOTICE) and
[`LICENSES/`](LICENSES/).

## Links

- **Repository:** <https://github.com/raw-radio/raw-radio-studio>
- **Specification:** [`docs/STUDIO_SPEC.md`](docs/STUDIO_SPEC.md)
- **Issues:** <https://github.com/raw-radio/raw-radio-studio/issues>
