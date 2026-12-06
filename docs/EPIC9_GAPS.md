# Epic 9 — Concert pipeline: record, mix, master — gaps and live status

> **Status: stage R1 (concert-master session import) delivered on `feat/mix-mastering`, not yet
> merged or tagged; stages R2–R7 not started.** Live status of the whole epic lives here; the
> decomposition into tasks, acceptance criteria and gates is
> [`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md); canonical requirements are
> [`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.9 (`FR-CM-*`, `FR-MM-*`), §3.10 (`FR-CAP-*`),
> §4.8 (`NFR-MM-*`), §4.9 (`NFR-CAP-*`, switch gate) and §9 «Epic 9» (stages R1…R7); decisions
> **D26–D31** are expanded by ADRs [`0001`](adr/0001-mixing-mastering-in-studio.md) …
> [`0005`](adr/0005-recorder-switch-gate.md).

Epic 9 makes the studio the single application for concert sessions: it **records** 18–32
channels natively into a `cm`-compatible session directory, **opens** such a session — or one
recorded by `cm-record` and imported by `cm import` — read-only with its musical structure, mixes
it with third-party plugins, masters it to a LUFS / true-peak target and delivers 24-bit WAV, with
an A/B against the frozen `cm` reference render. **No DSP of our own** (NG9), **no bit-exact mix
reproduction** (NG10), **no MP3 path** (NG11), **no supervisor over `cm-record`** (NG13), **no own
`verify`/`repair`** (NG15). Live concerts stay on `cm-record` until the soak gate passes (D31).

## 1. What stage R1 delivered

Stage R1 is «open a concert-master session read-only and hear it». Three commits on
`feat/mix-mastering` (all three `git commit -s`, DCO):

| Commit | Subject | Scope |
|--------|---------|-------|
| `aa82b99` | `feat(studio): add concert-master session model (v3 manifest + notes sidecar)` | `src/studio/StudioProject.{h,cpp}`, unit tests |
| `3e31907` | `feat(session): open concert sessions read-only (tracks, markers, link groups)` | `src/studio/Session.{h,cpp}`, integration tests |
| `e54ab58` | `feat(ui): "Open concert session" action and headless --open-project` | `src/main.cpp`, `src/ui/MainComponent.{h,cpp}`, `LastDirectoryStore` |

### 1.1 Model — `rrs::StudioProject` (`src/studio/StudioProject.h/cpp`)

- Engine-free parser (JUCE core + audio formats only), so it is unit-testable without a Tracktion
  `Edit` and without an audio device.
- Accepts **two kinds** of source, both read-only:
  - `concertProject` — `<cm-project>/` with `session.json` + `raw/recording.json` +
    `raw/tracks/<NN>_<role>.wav`; studio state goes to `<cm-project>/studio/`;
  - `recordingSession` — a bare recording root with `record.json` + `audiofiles/`; studio state goes
    to `<root>/studio/` and the UI/headless output says so explicitly instead of doing it silently.
- `record.json` **v3 only**; v2/v1 are rejected with a «re-import through `cm import`» hint. Fixed
  48 kHz with **no silent resampling** (a mismatched rate is an error, not a converted session).
- Exposes `channels[]` (index/role/name/timeline file), `edits.markers[]` with integer
  `startFrame`/`endFrame` (point vs region), and the **import-default link groups** for
  `<prefix>_l` + `<prefix>_r` role pairs.
- Channel length and channel count are taken from the **WAV header**, never from the manifest, so a
  truncated file cannot claim a longer timeline. Missing / unreadable WAVs, a channel/file count
  mismatch, an unreferenced extra WAV (warning) and a region whose `endFrame <= frame` are handled
  with user-facing errors.
- `StudioProject::Notes` is the `studio/notes.json` sidecar: version, provenance, role→track map,
  markers/regions, link groups, warnings. `writeNotesFile` / `readNotesFile` are the only
  disk-writing paths in this module.

### 1.2 Session — `Session::openConcertSession` (`src/studio/Session.cpp`)

- Builds the Edit from scratch: one **playback-only** track per `channels[]` entry, track name =
  `role` (fallback `name`), one **whole-file clip from 0** whose source is the `raw/tracks/` WAV
  (referenced, never copied). `edits.clips` is provenance and is deliberately **not** re-applied
  (the `cm` importer already flattened the timeline).
- Playback-only tracks are marked (`idPlaybackTrack`): they never own a hardware input, are never
  armed and never promoted to the Epic 1 record track; `configureTracks` does not create input
  device instances for them.
- `edits.markers` → engine `MarkerManager` markers: exact `frames / 48000`, regions carry their
  length, labels preserved (Cyrillic round-trips).
- Link groups: `LinkedTrackGroup{ id, kind, roles, trackIndices, leadTrackIndex }`; import default
  pans the pair hard left / hard right, and `setLinkGroupGainDb` / `setLinkGroupPan` drive both
  members from one control (gain applied once).
- Persistence: state goes to `<root>/studio/` only — `session.tracktionedit` (+ `notes.json`).
  Re-opening the same session opens the existing studio project instead of re-importing, so markers
  are not duplicated.
- Relative-media resolution was fixed in the same commit: Tracktion only resolves relative source
  paths through its `ProjectManager`, which this app does not use, so a saved
  `../raw/tracks/NN_role.wav` would have resolved against the process CWD and been lost on reopen.
  A `filePathResolver` now handles both conventions without disk I/O.

### 1.3 UI and headless verification

- Toolbar action **«Open concert session»** — a separate path from the `.tracktionedit` «Open»
  action (it never reuses it); a dedicated `LastDirectoryStore` kind remembers the last directory;
  the `cm` provenance (FR-CM-7) is shown in the window title, and the status line reports either
  the summary (`N track(s), M marker(s)/region(s)`) or the explicit «studio state lives next to the
  recording» warning for a bare recording root / non-empty parser warnings.
- `raw-radio-studio --open-project <project-or-recording-dir> [--verify]` runs the same import
  **headless** (no window, no audio device) and prints source kind, root, manifest, provenance,
  track/clip counts, marker/region counts, link groups, studio dir and edit path, per-track clip
  length and arming, link groups and warnings.
- `--verify` is a **structural** check only: track count equals `channels[]` count, no track armed,
  exactly one clip per track, marker count equals `edits.markers` count, every link group has as
  many tracks as roles. It does not hash the source (that is the integration test's job) and does
  not measure timings. Exit code 0 on PASS, 1 on FAIL or load error.

### 1.4 Tests

14 test cases were added across the three commits (counted in
`git diff 65631fb..e54ab58 -- tests/`):

- **10 unit** in `tests/test_studio.cpp`: v3 load (roles, markers, region, link group), unsupported
  schema version, non-48 kHz refusal, channel/file count mismatch + missing + broken WAV, bad
  region range, «neither a cm project nor a recording root», bare recording root, unreferenced extra
  WAV + stereo-source warning, `notes.json` round-trip, role→file-stem sanitising;
- **4 integration** in `tests/test_integration.cpp`: 4-channel cm project end-to-end (tracks/roles/
  clips/markers/region/Cyrillic/link pair/studio dir/**source snapshot unchanged**), 18-channel
  cm project, bare recording root, and re-open without re-import or marker duplication.

The fixtures are **synthetic** (generated in the test into a scratch directory): 4-channel project,
18-channel project, recording root. `--verify` itself is exercised by the same code path but no test
asserts on its stdout — see §3.5.

### 1.5 Acceptance (PLAN §6, stage R1)

| Criterion | Status |
|-----------|--------|
| G0: canonical acceptance fixture confirmed and recorded | **resolved** — `lissa-day-041226` is **4 mono channels × 55:45**; 18 channels are the XR18 inputs and the synthetic test fixture (§4) |
| One track per `channels[]`, names = `role`/`name`, order = `index` | delivered |
| One clip per track from `raw/tracks/`, length = file (±1 sample); `edits.clips` not re-applied | delivered (tested at ±1 % of a 0.4 s fixture) |
| Stereo: 2 channels, L≠R | **partial** — a stereo source is imported as a stereo clip and is not downmixed, but the test only asserts a *warning* on a stereo source; no rendering assertion yet |
| All `point` markers visible; `region` named and clickable; Cyrillic OK | **partial** — markers/regions exist in the engine with correct times and labels (tested), but they are **not drawn** in the timeline and **not clickable** (§2) |
| Link pairs `room_*`/`board_*`; lead fader → both, gain once, undo = 1 step | **partial** — model + `setLinkGroupGainDb/Pan` + default pan delivered; no UI, no undo grouping, no render assertion |
| `raw/recording.json`, `raw/tracks/*`, `session.json` sha256 unchanged | delivered (integration snapshot) |
| `studio/session.tracktionedit` + `notes.json`; re-open without re-import; relocation OK | **partial** — file + sidecar + re-open tested; **relocation (moved directory) is not covered by any test** |
| FR-CM-5: changed source → offer a markers-only update | **not implemented** (§3.5) |
| Provenance read-only | delivered (title + status line + `--open-project` output) |
| `--open-project --verify`: JSON + exit 0; broken → exit 1 | **partial** — exit code semantics delivered, output is **plain text, not JSON**; no automated test |

## 2. Known limitations of R1 (verified in the code, not fixed)

These are deliberate/deferred, not defects to be re-discovered:

1. **Markers and regions are not drawn in the timeline and are not clickable.** The engine holds
   them (`Session::getMarkers()`), the UI only counts them in the status line
   (`src/ui/MainComponent.cpp`, `marker(s)/region(s)`); `src/ui/` has no marker painting or hit
   testing. FR-CM-2 is therefore delivered at the model level only; navigation/zoom-to-region is
   stage R4.
2. **No time zoom and no peak cache.** The arrangement still fits the whole session; waveform peaks
   are rebuilt through the existing per-frame `SmartThumbnail` path, there is no `studio/cache/`
   on disk. Both are stage R3 (`FR-MM-14`, NFR-MM-3/4).
3. **Meters are one bar of `max(L, R)`.** `MixerPanel.cpp` still draws `jmax(peakDb[0],
   peakDb[1])` and `Session` keeps `peak[2]`/`rms[2]`; per-channel stereo meters are stage R4
   (`FR-MM-7`, needs the R2 per-channel meter subsystem).
4. **No UI for link groups.** `getLinkGroups()` / `setLinkGroupGainDb()` / `setLinkGroupPan()` exist
   in `Session`, but `MixerPanel` neither shows a pair strip nor calls them; the only user-visible
   effect today is the import-default hard pan. Stage R4-2.
5. **`studio/Renders/` is not created.** `openConcertSession` creates `<root>/studio/` and writes
   `session.tracktionedit` + `notes.json`; `Renders/` and `cache/peaks/` are created on first use by
   later stages, so FR-CM-4 is delivered except for the renders directory.
6. **`notes.json` is rewritten on every open** (`writeStudioNotes()` runs both on import and on
   reopen). It is an **audit sidecar** — provenance, role map, imported markers, link groups — not a
   mix state: fader/pan/plugin state lives in `session.tracktionedit`. Consequence: a hand edit of
   `notes.json` does not survive the next open, and nothing in `notes.json` is a source of truth for
   the mix.
7. **A stereo source is accepted as a stereo clip on a single track.** `channels[].fileName` is
   referenced as-is, so a non-mono `raw/tracks` WAV produces a stereo clip where the contract
   expects one mono channel per track. No downmix happens (data is preserved) and the parser adds a
   warning, but the model is not normalised (`FR-MM-5` «stereo is first-class» is not designed for
   this case yet).
8. **Relocating a cm project is claimed but untested.** Relative path resolution was fixed and the
   design is portable, yet no test moves `<cm-project>/` (or `studio/`) to a new path and reopens.
   Treat «перенос ок» as **not verified**.
9. **The real acceptance fixture was never opened by this code.** Only synthetic 4- and
   18-channel fixtures were. The real session `lissa-day-041226` — **4 channels × 55:45**
   (`mic_1, mic_2, room_l, room_r`, 48 kHz/24-bit, one region) — was **not run** through
   `--open-project` or `--verify`; it is the intended acceptance material for R1/R4/R6 (§4), so this
   remains the first thing to do on the build box. The «18 channels» figure in the spec was wrong
   and is fixed there (§4).
10. **`--verify` is not JSON and has no test.** It prints human-readable lines (see §1.3) and no
    test asserts the exit code; the plan's R1-7 wording («JSON») is not what shipped. Either the
    plan or the code has to move in R2.
11. **No `record.json`-change detection (FR-CM-5).** Reopening an existing `studio/` never notices
    that `raw/recording.json` gained markers; there is no «update markers only» offer and no
    `origin: studio` policy for hand-made markers.
12. **`cm` fallback path (clips, no `raw/tracks/`) is not implemented** — `[target]` in §3.9.2 and
    still open; a project whose audio was imported with `--audio`/`--audio-dir` is rejected
    (missing timeline WAVs).

## 3. Open items by stage (R2–R7)

Task IDs are the plan's (`PLAN_MIX_MASTERING.md` §3); every item below is **not started** unless
stated otherwise. Requirement IDs point at `STUDIO_SPEC.md`.

### 3.1 R2 — concert recording (18–32 channels, gate)

The whole stage is open. No writer thread, no `record.json` v3 writer, no `journal.jsonl`, no
preallocation/disk guard/fsync, no per-channel meters/arming, no presets, no device-loss auto-stop,
no `CmVerify` wrapper.

| Task | Requirement | Status |
|------|-------------|--------|
| R2-0 — freeze the `record.json` v3 contract + journal gate-minimum vs full parity (R2-A/R2-B) | FR-CAP-1, FR-CAP-12, R8 | open — blocks R2 |
| R2-1 — measurement base: 18/32 channels, CPU/RT, RF64 fact | FR-CAP-16, NFR-CAP-3 | open |
| R2-2 — `WavRepair` handles RF64 (`ds64`, no false «consistent») | FR-CAP-8 | open — today `WavRepair` reports RF64 as consistent without checking |
| R2-3 — prealloc, disk guard, preflight | FR-CAP-9, FR-CAP-10, FR-CAP-22 | open |
| R2-4/R2-5 — flush policy + channel-length equality; device-loss detection | FR-CAP-9, FR-CAP-11, FR-CAP-20 | open — device loss today writes silence silently |
| R2-6 — one device, one clock, no mid-session channel-count change | FR-CAP-21 | open (documented limitation, not enforced) |
| R2-7 — N-channel meter subsystem (shared with R4-1) | FR-CAP-17, FR-MM-7 | open — `peak[2]`/`rms[2]` / `max(L,R)` |
| R2-8 — record panel, 18–32 strips | FR-CAP-17 | open |
| R2-9/R2-10 — channel presets, monitoring | FR-CAP-18, FR-CAP-19 | open |
| R2-11 — cm-compatible session directory writer | FR-CAP-1…4 | open |
| R2-12 — minimal journal + in-app recovery | FR-CAP-12, FR-CAP-14, FR-CAP-15, NFR-CAP-5 | open — blocking for the gate |
| R2-13 — xrun/dropout accounting | FR-CAP-13 | open |
| R2-14 — `cm-record verify`/`repair` wrapper (degradation path without the CLI) | FR-CAP-14, NG15 | open |
| R2-15 — Soak A (2 h × 18) + Soak B (3 h × 32) + `kill -9` drill | NFR-CAP-1, NFR-CAP-2, NFR-CAP-5 | **not run** ([`RECORDING_SOAK.md`](RECORDING_SOAK.md)) |
| R2-16 — RF64 ≥ 9 h drill (outside the gate) | FR-CAP-7/8 | **not run** |
| R2-17 — switch gate + dual-path runbook + sign-off (D31) | NFR-CAP-1…5, ADR 0005 | open — gate **not passed**, live concerts stay on `cm-record` |
| R2-18/R2-19 — full journal parity, crash-injection matrix (conditional R2-B) | FR-CAP-12 | open, **conditional** — needs an owner decision on journal volume |

### 3.2 R3 — responsiveness + time zoom

SLA numbers are **not measured**; no benchmark exists (`--bench-project` is not implemented; only
`--open-project` shipped). They are to be measured on the **generated 18-channel, 56-minute project**
(load fixture, ≈8.7 GB — not the real session); usability is judged on the real `lissa-day-041226`
(**4 channels × 55:45**).

| Task | Requirement | Status |
|------|-------------|--------|
| R3-1 — perf harness + «before» baseline | NFR-MM-1…4 | open |
| R3-2 — clip geometry cache (no `getClips()` per visible track per frame) | NFR-MM-3 | open |
| R3-3 — on-disk peak cache in `studio/cache/peaks/` | NFR-MM-4 | open |
| R3-4 — scan progress, background loading | NFR-MM-4 | open |
| R3-5 — `TimeView{ pxPerSecond, originSeconds }` zoom/scroll/snap (~19 call sites) | FR-MM-14, NFR-MM-3 | open — also closes `EPIC8_GAPS.md` phase 4 |
| R3-6 — partial repaint budget | NFR-MM-3 | open |
| R3-7 — SLA measurement recorded here | NFR-MM-1…4 | open — needs the **generated 18-channel 56-min project** (not built/measured yet, see §4) |
| R3-8 — R3 docs + review | — | open |

### 3.3 R4 — mixer: stereo meters, link pairs, master chain, region scope

| Task | Requirement | Status |
|------|-------------|--------|
| R4-1 — per-track stereo meters (depends on R2-7) | FR-MM-7 | open |
| R4-2 — link-pair UI (one fader/pan/meters, break/create, state in `notes.json`) | FR-MM-5, FR-MM-6 (model) | open — model only (§2.4) |
| R4-3 — master plugin chain API + UI (`PluginBrowser` targets tracks only) | FR-MM-8 | open |
| R4-4 — per-track chain ordering, bypass, failed-plugin indication | FR-MM-2 | open |
| R4-5 — region as scope: focus, solo, next/prev marker, zoom-to-region | FR-MM-4, FR-CM-2 (UI half) | open — closes §2.1 |
| R4-6 — curated plugin set + mixing guide, no bundled binaries | FR-MM-15, NFR-L-5 | open |
| R4-7 — R4 tests + review | — | open |

### 3.4 R5 — automation (fader + pan)

| Task | Requirement | Status |
|------|-------------|--------|
| R5-1 — automation model in `Session` (volume/pan, track + master, undo) | FR-MM-6 | open |
| R5-2 — read/touch/latch/write + write-on-move, one pass = one transaction | FR-MM-6 | open |
| R5-3 — automation lane UI | FR-MM-6 | open |
| R5-4 — persistence, tests, docs | FR-MM-6 | open |

### 3.5 R6 — mastering, A/B, delivery

| Task | Requirement | Status |
|------|-------------|--------|
| R6-1 — master LUFS/TP meter (EBU R128, `te::LoudnessMeter`), cross-check ≤ 0.2 dB | FR-MM-9 | open |
| R6-2 — render with `shouldNormaliseByLUFS` / `normaliseToLevelDb` (−13.5) / `limitTruePeak` (−1.0) | FR-MM-10 | open |
| R6-3 — export selected tracks only | FR-MM-12 | open |
| R6-4 — region render, duration ±1 ms, NFC/cyrillic names | FR-MM-4, FR-EXP-2 | open |
| R6-5 — export progress + Cancel, no `.part` leftovers | FR-MM-12, FR-EXP-3 | open |
| R6-6 — A/B against `<cm-project>/master/*.wav` (fallback `mix/`), click-free, loudness-matched | FR-MM-11, NFR-MM-5 | open |
| R6-7 — delivery `studio/Renders/*.wav` (24/48) + JSON report | FR-MM-13 | open — also completes FR-CM-4's `Renders/` |
| R6-8 — R6 tests + review | — | open |

### 3.6 R7 — mentor (out-of-app opencode agent)

| Task | Requirement | Status |
|------|-------------|--------|
| R7-1 — `studio/mentor/context.json` export (no paths outside the project) | FR-MM-16 | open |
| R7-2 — opencode skill + agent over `context.json` and `plugins.curated.json` | FR-MM-16, NG12 | open |
| R7-3 — 5 acceptance cases | FR-MM-16 | open |

### 3.7 R1 follow-ups (carried into later stages)

| Item | Requirement | Next stage |
|------|-------------|-----------|
| Markers/regions drawn + clickable, next/prev, zoom-to-region | FR-CM-2 (UI), FR-MM-4 | R4-5 |
| `--verify` output as JSON (or plan amended to match the text output) + a test for exit codes | R1-7 | R2 (docs/plan sync) |
| Relocation test: move `<cm-project>/` and reopen | FR-CM-4 | R1 follow-up / R3 |
| `Renders/` and `cache/peaks/` created on first use | FR-CM-4 | R6-7 / R3-3 |
| FR-CM-5: markers-only re-import offer (`origin: studio`, no mix rewrite) | FR-CM-5 | R2/R3 |
| Stereo-source normalisation decision (one track per channel vs a stereo track) | FR-MM-5 | R4 |
| Fallback import for projects without `raw/tracks/` (`edits.clips`) | §3.9.2 `[target]` | unscheduled |
| Link-group undo grouping (one step per pair move) | FR-MM-5 | R4-2 |

## 4. Gate G0 — the acceptance fixture discrepancy (**resolved**)

The spec (§4.8, §9 «Acceptance evidence») used to accept every stage on the session
**`lissa-day-041226` described as 18 channels × 56 min**. That description was wrong. Verified
against the real data:

| Fixture | What it actually is | Used for |
|---------|--------------------|----------|
| **`lissa-day-041226`** (real) | `record.json` v3: **`channels = 4`** — `mic_1, mic_2, room_l, room_r`; 48 kHz / 24-bit mono; `files[].frames = 160 599 296` ⇒ **3345.8 s = 55:45**; one region «Нико - трек 1», frames **52 102 776 … 56 912 432** (4 809 656 frames = 100.2 s); capture device is an XR18 but only inputs 13–16 were patched | **real acceptance** — R1, R4, R6, and the usability half of R3; R6 A/B reference is the `cm` render of that region: **−13.6 LUFS / −1.9 dBTP** (`report/master.json`, `after`) |
| **Synthetic 18-channel, 56-min project** | generated by the integration harness (`tests/test_integration.cpp`); not a concert | **scale/SLA only** — open ≤10 s, first sound ≤2 s, 60 fps, non-blocking scan |
| **XR18** | the recording interface, **18 inputs** — this is where «18 channels» comes from | **recording acceptance (R2)**, soak protocols; unrelated to the mix session |

Consequences now written into the docs: the SLA envelope (§4.8, NFR-MM-1…4) is a **load test on the
18-channel synthetic fixture**, and no number measured on the 4-channel copy may be presented as
18-channel evidence (or vice versa).

**Still open (not G0):** the perf numbers themselves — the 18-channel 56-min fixture has **not been
generated or measured** yet (no `--bench-project`), so `R3-7`/G9 are open. The real `lissa` session
has still not been opened by the studio code (§2.9). Soak A/B, the RF64 drill and the `kill -9` drill
(R2) are untouched by this resolution.

## 5. Verification performed so far

- **Source of truth for this file:** the repository at `feat/mix-mastering` (`aa82b99`, `3e31907`,
  `e54ab58`), read directly (`StudioProject.h/cpp`, `Session.h/cpp` concert-session paths,
  `src/main.cpp` `runOpenConcertProject`, `MainComponent` open action, `MixerPanel` metering) and
  `git diff 65631fb..e54ab58 -- tests/` for the test inventory.
- **Fixture facts (§4) read from the data, not inferred:** `~/concerts/lissa-day-041226/record.json`
  (`channels[]`, `format`, `device.hardwareInputs`, `files[].frames`, `edits.markers[]`) and
  `~/concerts/projects/lissa-day-041226/report/master.json` (`after.integratedLufs`,
  `after.truePeakDb`), plus a WAV-header check of `audiofiles/01_mic_1.wav`
  (1 ch, 48 000 Hz, 160 599 296 frames).
- **Not run here:** builds and `ctest`. Project rule: no builds on macOS (a full JUCE/Tracktion
  build paralyses the working Mac); the suites run on the remote Linux box
  (`il@192.168.2.105`, `~/projects/raw-radio/`). No test count or pass/fail number is asserted in
  this document beyond the 14 added test cases counted from git.
- **Not run at all:** the real `lissa-day-041226` (4 ch × 55:45) through `--open-project`/`--verify`,
  the generated 18-channel 56-min SLA fixture (never generated, never benchmarked), Soak A/B, the
  RF64 drill and the `kill -9` drill (R2, gate D31).

## 6. Related

- [`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md) — epic 9 decomposition (R1…R7), acceptance
  checklists, gates G0–G14, risks and out-of-scope list.
- [`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.9 (mix/master host, FR-CM/FR-MM), §3.10 (native recorder,
  FR-CAP), §4.8 (SLA, NFR-MM), §4.9 (soak gate, NFR-CAP), §9 (Epic 9 stages), §12 (D26–D31).
- [`RECORDING_SOAK.md`](RECORDING_SOAK.md) — soak protocol and sign-off table for the R2 gate.
- [`adr/0002-cm-session-import.md`](adr/0002-cm-session-import.md) — the decisions R1 implements.
- [`adr/0003`](adr/0003-native-recorder.md), [`adr/0004`](adr/0004-cm-compatible-recording-format.md),
  [`adr/0005`](adr/0005-recorder-switch-gate.md) — R2 and the switch gate.
- [`EPIC8_GAPS.md`](EPIC8_GAPS.md) — phase 4 (zoom/snap) and phase 3 (metering) are absorbed by R3
  and R4; the remote-Linux build/verification rules are reused as-is.
- [`EPIC7_GAPS.md`](EPIC7_GAPS.md) — the ASan gate, the integration-suite flake and the remote
  build setup.
