# Epic 9 — Concert pipeline: record, mix, master — gaps and live status

> **Status: R1 delivered and accepted on the real session (macOS, 2026-12-06); stages R2 (record) and
> R2b (Inputs/Tracks + overdub) delivered on `feat/mix-mastering` (2026-12-06 … 2026-12-08, not yet
> merged or tagged); the soak gate (D31) has **not** been run, so live concerts stay on `cm-record`;
> R3 (responsiveness + time zoom) is **in progress** — the user zoom/follow view and the benchmark
> harness landed (`d91b3b2`, 2026-12-08), the SLA has **not** been measured on the 18-channel
> 56-minute fixture; R4 and **R4b (routing matrix)** have their **first slices in the tree** —
> per-track stereo meters, the master-plugin output protection, stems selection with export
> progress/cancel, gain staging, and the R4b model/persistence/presets plus the input `MON` bus
> (`a0e89e8`, `b18653b`, `2e05e6c`, `b59c00c`, `7691d63`, `c25ebf8`, `660b3fa`; §5.4, §5.4b) — the
> rest of R4/R4b (master chain UI for user plugins, region scope, the Monitor panel, the `Monitor`
> control in the track strip, the Routing tab, `TRK→MON` audio) and R5–R6 are **open**, **R7 mentor v1
> delivered (`338ca03`; manual acceptance pending)**; the R4b package `7691d63..660b3fa` was reviewed
> **`changes requested`**, fix package `915bb86` landed and its delta fixes are in `94d5906`; the
> delta was `approve`d on `94d5906` and the cleanup/hygiene packages on `3c2e925`/`0832ac5` (§7.2);
> **S1 UI R4b is in the tree** (`5a5a04c`, review fixes `52dc88a` and `97ecc83`/`d46fa2c` —
> **`approve` on `d46fa2c`**; `Rec`/`Mon` and a read-only `IN NN` in the Inputs rows, the single
> `Input ▾` on the `TRK` row — the duplicate `-> Track` was removed in `cb97db9`, and the P0 panel
> package is **`approve`d on `8ed2175`**, §5.4i); the night fixes (`0a3d9ee`, §5.4i) and the
> hotkey-gate fix (`0142bac`) are installed but **not yet `approve`d**; and **`REC` does not
> feed the take writer yet** (§5.4b R4b-9) — the model/cleanup code and S1 are accepted, six
> post-approve follow-ups (NEW-1…NEW-6) are open, and the stage acceptance (R4b-6) is still open; **the
> Epic 9 markup stage is delivered** — markers/regions are authored in the studio (`9a11826` …
> `7d2bf2a`, **`approve` on `7d2bf2a`**, owner acceptance pending; §5.4h, FR-CM-8); spec **1.14.3**
> carries **FR-CM-8** (authoring in a `Markup` list panel, the Edit as the source of truth, the audit copy
> in `studio/notes.json`) and **reaches the ruler** on 2026-12-14 (`a90782e`/`a1e4077`: a point flag, a
> region's edges and its body are dragged; seek/scrub, `Shift`+drag and the 5 px flag click unchanged;
> **gate 3: `approve` on `a1e4077`** — `a90782e` came back as `approve with comments`, its ⚠1/⚠3/⚠4 are
> closed in `a1e4077`, ⚠2 accepted as known behaviour; **gate 2: Release/ASan 12/12 on `a1e4077`**),
> **spec 1.14.4** is a delivery note for the **headless mixing tooling** (§5.4j — region export, mix
> recipe, 8 built-in effects, track volume automation, export lock; no requirement change; the real
> `concert-2026-12-12` was mixed with it, `HANDOFF_MIX_MASTERING.md` §6.2; the GUI / R6 / agent plan is
> [`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md), no requirement IDs yet), and,
> since **1.14.1**, states the v1
> delivery facts (FR-RTM-4 single input tap, `MON` bus as the intended only input monitoring path) and
> the R4b Inputs-panel requirement (FR-RTM-10: the `IN→TRK` relation is edited in one place) on top of
> **1.13.0**, which **corrected the output-protection contract** (FR-CAP-27/FR-LIM: master plugin,
> off = 0 dBFS, on = ceiling, bypass in render) — `STUDIO_SPEC.md` §3.11/§3.12/§3.13/§3.15 + §4.10.*
> Live status of the whole epic lives here; the
> decomposition into tasks, acceptance criteria and gates is
> [`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md); canonical requirements are
> [`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.9 (`FR-CM-*`, `FR-MM-*`), §3.10 (`FR-CAP-*`),
> **§3.11 (`FR-MX-*`, `FR-MET-*`, `FR-LIM-*)`, §3.12 (`FR-AUT-*`), §3.13 (`FR-MST-*`, `FR-AB-*`)**,
> **§3.15 (`FR-RTM-*`, stage R4b)**,
> §4.8 (`NFR-MM-*`), §4.9 (`NFR-CAP-*`, switch gate), **§4.10 (`NFR-MX-*`, `NFR-MST-*`)** and
> §9 «Epic 9» (stages R1…R7); decisions **D26–D31** are expanded by ADRs
> [`0001`](adr/0001-mixing-mastering-in-studio.md) …
> [`0005`](adr/0005-recorder-switch-gate.md).

Epic 9 makes the studio the single application for concert sessions: it **records** 18–32
channels natively into a `cm`-compatible session directory, **opens** such a session — or one
recorded by `cm-record` and imported by `cm import` — read-only with its musical structure, mixes
it with third-party plugins, masters it to a LUFS / true-peak target and delivers 24-bit WAV, with
an A/B against the frozen `cm` reference render. **No DSP of our own** (NG9), **no bit-exact mix
reproduction** (NG10), **no distribution/checksums/upload** (NG11 — a mix render carries an opt-out
verified 320 kbps MP3 + ID3v2.3 companion since `fe4632f`, FR-MST-8/D35), **no supervisor over `cm-record`** (NG13), **no own
`verify`/`repair`** (NG15). Live concerts stay on `cm-record` until the soak gate passes (D31).

## 1. What stage R1 delivered

Stage R1 is «open a concert-master session read-only and hear it». Three commits on
`feat/mix-mastering` (all three `git commit -s`, DCO):

| Commit | Subject | Scope |
|--------|---------|-------|
| `aa82b99` | `feat(studio): add concert-master session model (v3 manifest + notes sidecar)` | `src/studio/StudioProject.{h,cpp}`, unit tests |
| `3e31907` | `feat(session): open concert sessions read-only (tracks, markers, link groups)` | `src/studio/Session.{h,cpp}`, integration tests |
| `e54ab58` | `feat(ui): "Open concert session" action and headless --open-project` | `src/main.cpp`, `src/ui/MainComponent.{h,cpp}`, `LastDirectoryStore` |

After those three, review fixes landed on the same branch: `975c2bf` (manifest parser hardening),
`0093aa5` (relative source resolution, concert identity), `e3e501f` (toolbar group table, warning
style, JSON `--verify`) — **`e3e501f` is the build that passed acceptance** (§1.6) — and `8fa9b9b`
(ASan-CI guard for the verify test).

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
  **headless** (no window, no audio device). Without `--verify` it prints human-readable lines:
  source kind, root, manifest, provenance, track/clip counts, marker/region counts, link groups,
  studio dir and edit path, per-track clip length and arming, link groups and warnings. With
  `--verify` the same data is printed as a **single JSON object** (`ok`, `source`, `root`, `slug`,
  `concert`, `sampleRate`, `channels`, `tracks`, `markers`, `regions`, `linkGroups`, `studioDir`,
  `editFile`, `warnings[]`, `checks{…}`; since R2-A3d also `clips{total, resolved, missing[],
  relativeSources, clips[]}` and `audioDevice{…}`, `editLengthSeconds`, `mutedTracks`).
- `--verify` is a **structural** check only: track count equals `channels[]` count, no track armed,
  exactly one clip per track, marker count equals `edits.markers` count, every link group has as
  many tracks as roles — and (R2-A3d) every clip must resolve to a readable file and the edit
  length must be non-zero. It does not hash the source (that is the integration test's job) and does
  not measure timings. Exit code 0 on PASS, 1 on FAIL or load error. The verify path **writes
  nothing**: no `studio/`, no `.tracktionedit` (the acceptance run §1.6 checks exactly this).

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
18-channel project, recording root. `--verify` also has its own CTest
(`raw_radio_studio_open_project_verify`, `tests/check_open_project_verify.py`): valid project → exit
0 with a parseable JSON report, schema v2 → non-zero, and no `studio/` written.

### 1.5 Acceptance (PLAN §6, stage R1)

| Criterion | Status |
|-----------|--------|
| G0: canonical acceptance fixture confirmed and recorded | **resolved** — `lissa-day-041226` is **4 mono channels × 55:45**; 18 channels are the XR18 inputs and the synthetic test fixture (§6) |
| One track per `channels[]`, names = `role`/`name`, order = `index` | delivered |
| One clip per track from `raw/tracks/`, length = file (±1 sample); `edits.clips` not re-applied | delivered (tested at ±1 % of a 0.4 s fixture) |
| Stereo: 2 channels, L≠R | **partial** — a stereo source is imported as a stereo clip and is not downmixed, but the test only asserts a *warning* on a stereo source; no rendering assertion yet |
| All `point` markers visible; `region` named and clickable; Cyrillic OK | **resolved (was partial at R1 acceptance)** — markers/regions exist in the engine with correct times and labels, and they are **drawn and clickable since `87aa730`**; authored in the markup stage (FR-CM-8, §5.4h). Region **scope** stays R4-5 (§4.1 п.1) |
| Link pairs `room_*`/`board_*`; lead fader → both, gain once, undo = 1 step | **partial** — model + `setLinkGroupGainDb/Pan` + default pan delivered; no UI, no undo grouping, no render assertion (R4-2) |
| `raw/recording.json`, `raw/tracks/*`, `session.json` sha256 unchanged | delivered (integration snapshot) |
| `studio/session.tracktionedit` + `notes.json`; re-open without re-import; relocation OK | **partial** — file + sidecar + re-open tested; **relocation (moved directory) is not covered by any test** |
| FR-CM-5: changed source → offer a markers-only update | **not implemented** (§5) |
| Provenance read-only | delivered (title + status line + `--open-project` output) |
| `--open-project --verify`: JSON + exit 0; broken → exit 1 | **delivered** — one JSON object and exit 0/1; covered by CTest `raw_radio_studio_open_project_verify` |
| **Run on the real acceptance session `lissa-day-041226`** | **delivered & accepted 2026-12-06** — headless `--verify` `ok: true`, exit 0, no `studio/` created; UI: 4 tracks play back (§1.6) |

### 1.6 Acceptance on the real session (2026-12-06, macOS)

Accepted by the owner on real material, not on a synthetic fixture. Build: CI artifact of GitHub
Actions run `47644052759`, HEAD `e3e501f` (installed as `/Applications/raw-radio-studio.app`).

| # | Check | Result |
|---|-------|--------|
| 1 | `raw-radio-studio --open-project ~/concerts/projects/lissa-day-041226 --verify` | `ok: true`, `source: "concert-project"`, `sampleRate: 48000`, `channels: 4`, `tracks: 4`, `markers: 0`, `regions: 1`, `linkGroups: 1`, `warnings: []`, `checks{tracksMatch, oneClipPerTrack, nothingArmed, markersMatch, linkGroupsValid}` all `true`, exit 0 |
| 2 | Read-only proof in that same run | neither `studio/` nor a `.tracktionedit` appeared inside the project: `--verify` stays non-persisting, so the FR-CM-3/FR-CM-4 write path was not entered |
| 3 | `raw-radio-studio --open-project ~/concerts/lissa-day-041226` (bare recording root) | `ok: true`, `source: "recording-root"`, the expected warning about `<root>/studio` (studio state would live next to the recording) and exit 0 |
| 4 | UI acceptance (owner, macOS) | opened `lissa-day-041226` in the app: «отобразились 4 трека, всё проигрывается, всё ок» |

What was imported (read from the data, §6): 4 mono channels `mic_1, mic_2, room_l, room_r` at
48 kHz/24-bit, 55:45; 1 region «Нико - трек 1» (frames 52 102 776 … 56 912 432); 1 import-default
link pair `room_l` + `room_r`; no point markers.

**R1 is accepted for what it contracts** — read-only open, one playback track per channel, markers
and regions in the model, link pairs in the model, `<root>/studio/` persistence, JSON `--verify`.
The limitations of §4 stay open on their own schedule (markers: drawn since `87aa730`, authored since the
markup stage — FR-CM-8 — while region **scope** remains R4-5; zoom/peaks → R3;
meters → R4-1; link-group UI → R4-2; `Renders/` → R6-7; relocation test → R1 follow-up/R3); they are
deferred scope, not re-opened R1 defects.

## 2. What stage R2 delivered — concert recording (cm-compatible)

Stage R2 is «record a concert in the studio into a directory that `cm-record`/`cm import` read».
It was executed as **R2-A** (the mandatory stream of `PLAN_MIX_MASTERING.md` §3, which splits R2
into R2-A and the conditional R2-B) in sub-stages A1 … A3e. Everything below is in the tree on
`feat/mix-mastering`; the **soak gate has not been run** (§5.1), so this is «training-session
capable», not «production recorder».

| Sub-stage | Commits | Dates | What landed |
|-----------|---------|-------|-------------|
| **R2-A1** — cm-compatible session writer | `f55c2ac`, `e0f1962`, `f24c761`, `eaae96c`, `735605b`, `dd374f3`, `a3fa152` | 2026-12-06 | `src/studio/ConcertRecording.{h,cpp}` (`record.json` v3, `journal.jsonl`, `audiofiles/NN_<role>.wav`), `--selftest-concert-session`, `--record-session`, take restart across engine rebuilds, equal channel lengths, sha256 digests |
| **R2-A2** — recording safety | `5630123` | 2026-12-06 | preallocation, disk guard + preflight, device-loss auto-stop, RF64 repair (`WavRepair`), ≤ 2 s flush |
| **R2-A3** — record UI | `fd25f52` | 2026-12-06 | «Record a concert session» dialog (roles, presets, duration limit, free-space preview), per-channel meter panel |
| **R2-A3b/A3c** — UI fixes | `c6cdd48`, `9b5d989` | 2026-12-07 | roles checkbox list, stereo pairs, fixed-width meters, clip moves past the session end |
| **R2-A3d** — playback and paths | `66ea413`, `2916055`, `11f9fc7` | 2026-12-07 | canonical **absolute** clip sources (+ migration of legacy relative edits), device opened for a playback-only session, frozen zoom while dragging, `--selftest-playback` |
| **R2-A3e** — device on start | `810b091` | 2026-12-08 | the persisted device setup is applied at start and is never silently swapped (explicit fallback log + error) |

### 2.1 Session writer — `rrs::ConcertRecorder` (`src/studio/ConcertRecording.{h,cpp}`)

- Writes exactly the `cm` layout `<parent>/<slug>/`: `record.json` (schemaVersion **3**),
  `journal.jsonl`, `audiofiles/NN_<role>.wav` (mono, 48 kHz, 24-bit int). The audio itself is still
  written by the engine (Tracktion's take writer); the module only steers the file name and does
  message-thread bookkeeping — nothing is added to the audio callback.
- `ConcertSessionPlan` validates and normalises the request: `sanitizeRole()` → `NN_<role>.wav`,
  `slugify()` for the folder, `rec-YYYYMMDD-HHMMSS-<hex>` session id, built-in role presets
  `band-18`, `band-8`, `board-2` (roles only; channel *N* → hardware input *N*), an optional sparse
  input map, adjacent stereo pairs (still two mono files) and a 48 kHz/24-bit-only contract.
- **Crash-safety of the take**: every engine graph rebuild that discards the recording is detected;
  the take is **restarted into a new segment** (`take.restarted`), the lost window is journalled as
  `take.gap`, and the audio already written is protected by a hard-link twin, so `clearNodes()` →
  `deleteFile()` cannot destroy it.
- **Finalisation**: segments are concatenated sample-exactly into the canonical
  `audiofiles/NN_<role>.wav` (a single full-length segment is *renamed*, not copied), all channels
  are capped at the **shortest** channel's length (trim, never zero-pad — `cm` rejects unequal
  lengths), `files[]` gets frames/bytes/`sha256`, `clips[]` one whole-file clip at frame 0, and
  `status` is `completed`, or `degraded` / `failed` with a `degradedReason`.
- `journal.jsonl` is the minimal cm shape: `header`, periodic `frames` (≤ 2 s), `xrun` on a detected
  stream gap (`source: "timestamp-gap"`, `estimated: true`), `take.restarted`, `take.gap`,
  `device.lost`, `stop`, plus a `journal` block in `record.json` (`flushIntervalMs: 2000`,
  `lastSeq`, `lastFlushAt`).

### 2.2 Recording safety (R2-A2)

- **Preallocation + disk guard** (FR-CAP-9/10/22): `checkFreeSpace()` is a pure pre-flight (take's
  own requirement = duration limit or a 15-minute reservation, plus 2 GiB head-room) and the UI
  refuses a start it cannot afford; the segment extents are reserved with `fallocate`-style
  reservation (`reserveFileSpace`), growing in steps when the writer fills 75 % of the reservation.
- **Device loss is detected and acted on** (FR-CAP-20): the loss must persist past a 250 ms blip;
  then the take is stopped, `device.lost` is journalled, `flushAndSync()` runs, `finalize()`
  produces a `degraded` / `device-lost` session and there is **no auto-resume**. The message goes to
  the status line and into `record.json` (no blocking modal, see §4.2 п. 3).
- **RF64 repair** (FR-CAP-8): `WavRepair` now parses the leading `ds64` chunk, checks the 64-bit
  RIFF/data/sample sizes against the payload and rewrites them; an RF64 file is never reported
  `consistent` without being examined.
- **Durability**: the journal flushes every ≤ 2 s (500 ms tick) and `flushAndSync()` fsyncs the take
  inodes; the engine's ~1 Hz header finalisation keeps a growing take readable at any instant.

### 2.3 Record UI (R2-A3 … A3c)

- Toolbar (waveform icon) → menu **«Open concert session…» / «Record a concert session…»**; the
  record path asks for a **destination folder**, then the dialog **«Record a concert session»**:
  concert name, folder slug, duration limit (empty = no limit), preset selector (`Custom roles`,
  `band-18`, `band-8`, `board-2`), one row per device input with an **enable** checkbox, an editable
  **role** and a **stereo-pair** checkbox, `All / None / Invert`, a summary preview and the live
  free-space line (`Free / required / head-room`). Record stays disabled while the setup is invalid
  or the disk cannot hold it. The last setup is remembered in the app settings.
- `MeterPanel` + the input strips show per-channel peak/clip; meters are fixed-width and do not
  reflow the layout.

### 2.4 Playback, paths, device (R2-A3d/A3e)

- **Canonical absolute clip sources.** Tracktion had saved `../../audiofiles/…` relative to the
  *edit file*, which resolves to the wrong directory for the engine; a recorded session therefore
  played silence while «all clips resolved» was reported. Clips are now stored as **absolute**
  paths at finalize, on open and for legacy edits (re-pointed in place, so names/fades survive);
  `--open-project --verify` reports `clips{stored, resolved, exists}` and fails when one does not
  resolve.
- **A playback-only session opens the device.** `ensureAudioDeviceOpen()` no longer treats «no
  inputs» as «stay silent»; a concert session allocates the playback context and plays.
- **The persisted device is applied on start (R2-A3e).** A saved `XR18 @ 48000 / 512` is opened
  before the session plays; an unavailable saved device keeps what is open but says so loudly
  (`[device] fallback: keeping …` + `lastError`), never a silent swap.
- **Zoom stays frozen while a clip is dragged** (`timeline_view::panToKeepVisible`), so moving a
  clip right no longer re-fits the whole session.
- **`--selftest-playback <session|file.wav> [--seconds N]`** (CTest
  `raw_radio_studio_playback_selftest`): prints `transportPlaying`,
  `playbackContextAllocated`, `deviceCallbackCount`, `masterPeakDb`, clip resolution and the device
  state, and asserts the graph really pulls the device (SKIP without a device).

### 2.5 Tests and gates as reported

- CTest on the Linux box: the suite grew as stages landed (8/8 after `66ea413`, 9/9 after
  `2916055`…`c4ee89f`, **10/10 Release and 10/10 ASan** from `6c76b6e` on, including `d91b3b2`). The
  ten entries at those commits are `raw_radio_studio_tests` (unit), `…_integration_tests`,
  `…_open_project_verify`, `…_concert_churn` (+ `_skip`), `…_concert_device_loss` (+ `_skip`),
  `…_playback_selftest`, `…_inputs_selftest`, `…_ui_ascii`. **The tree has 11 since `d5caf07`**
  (`…_rebuild_from_record` was added): `grep -c add_test CMakeLists.txt` = 11, so any «10/10» above is
  the count of its commit, not the current number.
- **Unit 112 cases; integration 121 cases** (unit count after `d91b3b2`, which added the timeline-view
  case; 111 before it — numbers reported by the implementing agent on the Linux box; `64d8375` and
  `d91b3b2` both report Release 10/10 / ASan 10/10).
  **Current tree:** 12 CTests, unit **150** / integration **173** on `7033e6f` (agent's run; gate 2 on
  `80f6f78` measured 148/171 — §7.3). The 112/121 numbers describe those older commits only.
- Recorder-specific CTest helpers (all skip with exit 0 when the machine has no input device):
  `check_concert_churn.py` (segment restart, per-channel size == `dataOffset + bytes`, header frames
  == `frames`, no silent loss, `.take/` cleaned), `check_concert_device_loss.py` (auto-stop,
  `degraded`/`device-lost`, complete equal-length files with sha256, journal flush ≤ 2 s),
  `tools/check_ui_ascii.py` (no non-ASCII in string literals — the brand font has no `…`).
- Not measured: **32-channel capture**, CPU/RT headroom, the 18-channel 56-minute SLA fixture, all
  soaks (§5.1).

## 3. What stage R2b delivered — Inputs/Tracks model and overdub takes

R2b is the owner's vocal-overdub stage (`R9 записи` in `PLAN_MIX_MASTERING.md`). It is **not** one
of the spec's R1…R7 stages; it sits between R2 and R3 and does **not** wait for the soak gate.

| Sub-stage | Commits | Date | What landed |
|-----------|---------|------|-------------|
| **R2b-1** — model + panels | `fcb2af7`, `a906438`, `f8b018c`, `b97e089` | 2026-12-08 | `rrs::InputTrackModel` (engine-free), persistence in the Edit state + `studio/notes.json`, `InputsTracksPanel` (two lists), mono inputs, `+Track`/`+Input`, dupe badge |
| **R2b-2** — takes and monitor gate | `c4bed64` | 2026-12-08 | model-driven recording from the cursor, unique take names, duplicate takes, engine sync, Monitor mode (Console/Studio) + input gate, «New track from this input» |
| **R2b-2 fixes** — meters / Monitor | `c4ee89f`, `6c76b6e` | 2026-12-08 | Monitor only changes what is heard; meters survive it; meters come from a raw device tap |
| **R2b-3** — trim + always-live meters | `eba9762` | 2026-12-08 | digital input trim (pre-record, post-trim meters, `CLIP`), Monitor never stops a take |
| **P0 safety** | `64d8375` | 2026-12-08 | monitoring can never be auto-enabled; loop guards; output ceiling *(claim of −1 dBFS in the device callback — **superseded 2026-12-10**, see FR-CAP-27)*; `--selftest-inputs` monitoring off unless `--allow-monitor` |

### 3.1 Model — `rrs::InputTrackModel` (`src/studio/InputTrackModel.{h,cpp}`)

- **Inputs** are the *enabled* physical device channels: `hardwareInput` (1-based), `enabled`,
  `role`, `armed`, `trimDb`. `concertPreset(n, roles)` enables all inputs 1:1 with one track each;
  `studioDefault(n)` enables 1–2 with one track.
- **Tracks** are unbounded: `name`, `inputHardware` (0 = None), `volumeDb`, `pan`, `armed`,
  `engineItemID`, `nextTake` + completed `TakeRecord`s. **One input may feed several tracks.**
- `validate()` is the recording gate: an armed track without an input, or a track pointing at a
  disabled/missing input, is an error. **Duplicate takes are deliberately allowed** —
  `isDuplicateArmedInput()` only drives the informational `dupe` badge (each track gets its own
  file).
- Persistence: JSON in the Edit state (`rrsInputTrackModel`) mirrored into
  `<session>/studio/notes.json` (`inputTrackModel`); a concert session adopts the preset from the
  recorder plan, and a legacy concert session without a model is migrated to «all channels enabled
  1:1».

### 3.2 Panels — `src/ui/InputsTracksPanel.{h,cpp}`

- Two independently scrolling lists: **«Inputs (what we record)»** (number, `On` checkbox, editable
  role, per-channel meter, `Arm`, trim slider + `CLIP`) and **«Tracks (where we record)»** (name,
  input selector «None + EVERY physical device channel» — occupied channels stay listed and are
  marked `used by TRK N`; a pick enables an unmodelled channel first — volume, pan, `Arm`, `dupe`
  badge, `New` = «New track from this input»). `+ Input` / `+ Track` are the last row of each list
  and both open the same channel picker (`IN 01 … IN N`, plus `None (no input)` for a track); a
  concert session's picker offers only the plan-fixed rows.
- Header carries `Monitor` (`Console` / `Studio`) and the per-session `Gate` toggle.
- Layout is a pure helper (`src/studio/InputTrackLayout.h`): minimum column widths with a horizontal
  scrollbar instead of squeezing rows.

### 3.3 Recording from the cursor (`Session::startModelTake` / `pollModelRecording`)

- Recording starts at the **playhead** (never rewinds to 0) and **adds** a clip; earlier takes are
  kept (an overlapping older clip is muted, not deleted).
- Unique take names `<session>_<track>_Take_<n>.wav` from a per-track counter (`nextTake`), so a
  failed take never reuses a name; completed takes are recorded in the model and mirrored into
  `notes.json`.
- **Duplicate takes**: two armed tracks on one input are valid; Tracktion has one record target per
  input, so the second (and further) armed track receives a **copy of the primary take** — its own
  file, clip and take record.
- The model is applied to the engine on every model edit (tracks created/mapped/renamed/re-armed);
  `createTrackFromInput()` implements «New track from this input».

### 3.4 Monitoring, meters, trim (R2b-2 bug fixes + R2b-3 + P0)

- **Meters are always live.** Input levels come from a `Session::InputTap` — a
  `juce::AudioIODeviceCallback` registered for the session's lifetime that reads the raw hardware
  buffers into `InputLevels` (32 slots, atomics only). Per-device `LevelMeasurer` clients are a
  second source, re-attached when Tracktion recreates the wave devices; `peekInputMeter` returns the
  max of both. Monitor mode, the gate, Console/Studio and playback-context rebuilds no longer affect
  metering.
  **Every channel of a device is metered (fix 2026-12-11).** ONE measurer client per
  `WaveInputDevice`, with `setNumChannelsUsed (N)` and measurer channel `i` mapped to
  `getChannels()[i].indexInDevice` (the UI slot). Before, a client was created with
  `setNumChannelsUsed (1)` and read only `channels[0]`, so on any device carrying more than one
  channel — the engine's DEFAULT layout is stereo pairs (`In 3 + 4`, …), and the per-channel split
  only happens when the session needs more devices than the card exposes — every second physical
  input read −100 dB in that source (measured: 9 stereo pairs over 18 channels → 9 of 18 channels
  metered). `deviceInputLevels` takes the max over the devices that carry a slot, so a disabled
  duplicate device cannot blank a live one.
  Meters do **not** depend on Arm, record or Monitor: the tap is fed by the device callback alone.
  Diagnostics: `--selftest-inputs` now reports all 32 slots plus `deviceClients`, `deviceChannels`
  and `deviceSlots` (the measurer-only read); on the XR18 that is 18 clients / 18 channels with live
  signal in slots 0,1,13…17. Note the hosted test harness drives the tap but NOT the per-device
  measurers, so the integration case pins the coverage contract and the level of the second source
  is verified on hardware.
- **Monitor never interrupts a take.** `InputDevice::setMonitorMode` calls
  `TransportControl::restartAllTransports`, whose `stopIfRecording()` stopped the recording; the
  intent is now stored (`monitorApplyPending`) and applied after the pass, so toggling Monitor
  mid-take keeps recording and the file intact.
- **Digital input trim** (`InputSource::trimDb`, **−24 … +6 dB**, default 0) is applied as the
  device input gain *before* the record tap and the monitor bus — it changes the recorded file, the
  monitor and the meters alike. A trim above 0 dB needs an explicit confirmation dialog («Use
  HEADPHONES»).
- **Monitoring is never enabled automatically** (P0, owner incident §3.6): `MonitoringMode::studio`
  in a session state is ignored on open (`loadMonitoringStateFromEdit` always starts
  `console`/off), and no path turns it on when recording or when a device changes. Turning monitoring
  on is blocked while any input trim is above 0 dB; when input and output are the same device, an
  explicit «use HEADPHONES, speakers will feed back» warning is shown.
- **Console vs Studio**: `Console` = the performer is heard through the desk only (studio soft
  monitor off — the concert default); `Studio` = the studio's soft monitor on. Neither is a default
  on open: since the P0 fix every session starts in `Console`/off, and `Studio` needs an explicit
  action. The
  **gate** (`monitorGateEnabled`, default ON) silences the monitoring for the pass and restores it on
  stop — the recorded file is not affected.
- **One monitoring path — the routing `MON` bus (owner decision, 2026-12-10; fixes review blocker
  B2).** In v1 the intended ONLY way a live input reaches the headphones is the routing matrix `MON`
  bus (`routing.sends[]`, applied in `Session::refreshMonitorMix` through the raw input tap).
  Tracktion's per-device monitor for inputs (`InputDevice::setMonitorMode`) is set **off
  unconditionally inside the `configureTracks` pass** since `94d5906` (`monitoringEnabled` does not
  appear in that line any more), and `setMonitoringEnabled` / the Monitor button gate the `MON` bus.
  The invariant is checked by a **test hook that reads the device mode during the pass**, so a
  regression to `monitoringEnabled ? on : off` fails a test; `enforceDeviceMonitorOff()` still backs
  it up on device-list changes and at the end of `configureTracks`/`ensureInputChannelsOpen`. The
  gate mutes the `MON` bus for the pass and
  restores it from `monitoringEnabled` on stop — it never turns monitoring on itself. Consequence,
  accepted deliberately: a monitored input does **not** pass the FX chain or the fader of the track
  it is recorded into (one input tap, `post-trim`, FR-RTM-4/7 in spec 1.14.0).
- **The `MON` write is deterministic (P0, fixes review blocker B1).** JUCE hands a callback that is
  not first in its list a SHARED temp output buffer that is **not cleared** between blocks and sums
  it into the real output, so "write nothing while off" re-added the last monitored block on every
  following block (a runaway tone that also survived `close()`). `routing::writeMonitorBlock`
  therefore overwrites **every** output channel on **every** block — the mix on 0..1 when the `MON`
  bus is on, zeros otherwise (monitor off, gated, session closed) — and never reads `dst`. Channels
  2..N are zeroed instead of being left with whatever was there (review major 2). Writing zeros is
  safe for any callback order; an in-place device (output aliases input) is skipped so the recording
  is never corrupted. The tests drive the real tap with a synthetic block
  (`Session::renderMonitorBlockForTest`, test-only hook) and assert the buffer, not just the flags.
- **Output ceiling — corrected 2026-12-10.** The earlier statement that the studio output is
  «hard-clamped to −1 dBFS in the last `AudioIODeviceCallback`» was **wrong**: Tracktion renders
  into its own **real** output buffer while our callbacks receive a **temporary** one, so a
  callback-level clamp never sat on the real output path (the code could not have delivered that
  guarantee; see §7.1 B2). The protection is now specified as a **master plugin inside the Edit
  graph**: **limiter on** → user ceiling (default **−1.0 dBFS**, range **0…−6 dBFS**); **limiter
  off** → an **always-active hard limit at 0 dBFS**; the protection is **bypassed in every offline
  render** (§5.4). This is planned (R4-8), not delivered.
- These behaviours are requirements now, not implementation details: **FR-CAP-23** (meters always
  live), **FR-CAP-24** (Monitor never interrupts a take), **FR-CAP-25** (digital trim before the
  record tap), **FR-CAP-26** (monitoring never auto-enabled, loop guards), **FR-CAP-27** (output
  protection in the master plugin: off = 0 dBFS, on = ceiling; bypassed in render) —
  `docs/STUDIO_SPEC.md` §3.10.8.

### 3.5 Tests

- Mocked/engine-free unit tests for the model (`InputTrackModel`, take numbering, JSON round-trip,
  duplicate-armed inputs, layout helper) and engine-backed integration tests: take from the cursor
  (2.0 s) writing `_Take_2` without deleting `_Take_1`, older overlapping clip muted, `notes.json`
  takes, two armed tracks on one input → two distinct files, monitor gate active during the take and
  restored after, trim −12 dB lowers the take by 12 dB (±1.5), meters follow the post-trim level,
  Monitor toggled mid-take keeps recording, playback with Monitor ON is not muted.
- `--selftest-inputs <session|tracktionedit> [--seconds N] [--device "<substr>"] [--allow-monitor]`
  (CTest `raw_radio_studio_inputs_selftest`, `tests/check_inputs_selftest.py`): meters before/after
  OFF, ON and five more cycles must stay alive; **without `--allow-monitor` no phase may have
  monitoring enabled** (`monitorSkipped: true`), and the recording phase toggles Monitor only when
  allowed. SKIPs without a device/signal.
- Gates as reported by the implementing agent: **Release 10/10, ASan 10/10**; unit 111 at `eba9762`
  (112 after `d91b3b2`), integration 121.

### 3.6 Incident — acoustic feedback through the PA (2026-12-08, P0)

`--selftest-inputs` on the owner's Mac with a live XR18 **enabled soft monitoring** and fed the
studio output back into the microphones; the PA howled. Lessons, now encoded in code and tests:

1. **Monitoring is a manual, explicit action — headphones only.** Never auto-enabled on open, on
   record, on device change or in any self-test without `--allow-monitor`.
2. A **positive input trim** plus monitoring is the feedback recipe: monitoring is blocked while any
   trim is above 0 dB, and a positive trim needs a confirmation that names headphones.
3. **In = out device** (built-in mic + speakers) must show an explicit loop warning before
   monitoring is switched on.
4. The output must be **bounded on the real output path** — which is the master-plugin limiter of
   FR-CAP-27 (**revised 2026-12-10**: limiter on = user ceiling, off = hard 0 dBFS limit; the
   original «−1 dBFS in the last device callback» was architecturally impossible and is withdrawn).
   A loop degrades into an audible but bounded problem instead of full scale.
5. Self-tests are **read-only and safe by default**: monitoring off unless explicitly allowed,
   monitored phases absent from the report otherwise.

## 4. Known limitations of the delivered stages (verified in the code, not fixed)

These are deliberate/deferred, not defects to be re-discovered.

### 4.1 R1 (the list is unchanged since R1; the status lines follow the code)

1. **Markers and regions are drawn (`87aa730`), authored (markup stage) and dragged on the ruler.**
   The timeline **paints** what the engine holds (`Session::getMarkers()`): a region band / flag with its
   label on the ruler, a line or an underlay on the lanes, and a click within 5 px of a flag moves the
   playhead. Authoring (create / rename / time-edit / delete) is delivered through the `Markup` panel and
   the `Session` API — **FR-CM-8**, §5.4h — and since `a90782e`/`a1e4077` a point's flag, a region's
   edges and a region's body are **dragged** on the ruler (seek/scrub, `Shift`+drag and the 5 px flag
   click unchanged). Still open: region as **scope** (focus/solo/metering/A-B/render — R4-5,
   `FR-MM-4`/`FR-MX-7`), zoom-to-region wired to a UI action, and snap/grid (Epic 8 phase 4).
2. **Meters.** The **per-input** meters of R2/R2b are their own, already delivered subsystem (every
   channel of every device, `0e2c47b`). Mixer-strip metering follows the **play-back rule** (owner
   decision 2026-12-14, `110747d`): a strip in playback shows the **track's output**
   (`peekTrackMeter`), and the live hardware input (`peekInputMeter`, trim included) is shown **only**
   for an input track that is **armed** on a mapping the device really covers (`layout != None`,
   `getNumInputChannels() > 0`, `getTrackInputProblem(i)` empty) — an unarmed, unmapped or off-device
   input paints its output instead.
3. **No UI for link groups** (`getLinkGroups()` / `setLinkGroupGainDb()` exist; R4-2).
4. **`studio/Renders/` is now created** by the region exporter (`RegionExport` on `--export-regions`
   and the `Markup` row action, §5.4j C8); what R6 still owes is the **sidecar report** (R6-7).
5. **`notes.json` is rewritten on every open** — it is an audit sidecar, not mix state.
6. **A stereo source is accepted as a stereo clip on a single track** (warning, no downmix).
7. **Relocating a cm project is claimed but untested.**
8. **FR-CM-5** (markers-only re-import offer) is not implemented.
9. **The `cm` fallback path (clips, no `raw/tracks/`) is not implemented** — `§3.9.2 [target]`.

### 4.2 R2 / R2b

1. **Runtime recovery from the journal is not implemented.** The journal is append-only and
   write-only: re-opening a crashed concert session does **not** finalise channels from the last
   valid `frames` line (FR-CAP-14, runtime half). What does exist: ≤ 2 s journal flush, fsync on
   stop/device loss, and ~1 Hz header finalisation that keeps every growing take a readable WAV.
2. **No xrun counter in the UI.** `xrun` events are journalled with `lostFrames` and
   `source: "timestamp-gap"` (`estimated: true`), and the headless report carries `xruns` /
   `restarts`; the console shows neither.
3. **No blocking alert on device loss.** Capture stops cleanly and the session is finalised
   `degraded` / `device-lost`, but the operator sees a status-line warning and `record.json`, not a
   modal alert (FR-CAP-20 asks for a blocking alert).
4. **`cm-record verify` / `repair` are not wired.** There is no `CmVerify` wrapper and no in-app
   report (FR-CAP-14 external half, R2-14): verify the session with the CLI.
5. **`record.json` is not validated against the pinned `cm` schema in CI** (FR-CAP-2, R2-11):
   conformance is by construction and by the `--selftest-concert-session` round trip, not by a
   schema check.
6. **Presets are built-in only** (`band-18`, `band-8`, `board-2`, roles → input N 1:1): no
   JSON import/export of a channel map (FR-CAP-18 asks for it), and no sparse input map in the UI
   (the model supports it).
7. **32-channel capture is not measured**, and there are no soak results (§5.1). CPU/RT headroom,
   `xruns = 0` over hours and equal lengths over hours are **unproven**.
8. **A duplicate take is a copy of the primary take.** Tracktion gives one input device one record
   target, so the second armed track on the same input gets a byte copy in its own file — it is the
   same performance, not an independent second performance of that input.
9. **A finished take enters the model with up to ~100 ms of delay** (`Session::pollModelRecording`
   runs in the 10 Hz session timer, once the transport has really stopped). The audio is on disk
   immediately; only the `notes.json` take list and the dupe copies lag by up to one tick.
10. **The multi-segment assembly writes a plain WAV.** When a take was restarted (engine graph
    rebuild) the segments are concatenated into a fresh canonical **WAV** header; there is no RF64
    writer for that merged file, so an assembled take above 4 GiB (≈ 8.28 h of 24-bit/48 kHz mono on
    one channel) is out of contract. Single-segment takes keep JUCE's own RF64 path.
11. **Per-track output routing to arbitrary XR18 output pairs is out of scope** (`later`, see the
    plan §9): the mix (minus) plays through the studio master into Out 1/2.
12. **Overdub is a model path, not a concert path.** A concert session (`beginConcertRecording`) is
    still one take per session with a fixed channel set; model-driven takes with unique names apply
    to ordinary/session work, where the Inputs/Tracks panel is used.
13. **Monitoring latency is not measured or compensated** in the report; the gate only mutes the
    armed inputs in the soft monitor.
14. **The ↑ trim range in the UI slider is −24…+24 dB but the model clamps to +6 dB**, so dragging
    above +6 dB silently lands on +6 dB.
15. **Input monitoring has exactly one intended path — the `MON` bus (v1, owner decision 2026-12-10) —
    and one gain: the trim.** An input is monitored **post-trim** through the routing `MON` bus
    (`routing.sends[]`, `7691d63`); it is **not** monitored through the FX chain or the fader of the
    track being recorded. The single `WaveInputDevice::inputGainDb` trim remains shared by recording
    and monitoring by design (R2b-3), so there is no listening-only gain on the input path. Per-source
    `MON` level and mute exist in the model (`RoutingModel::Send.gainDb`/`mute`, −60…+6 dB, step 0.5)
    but have **no UI yet**; the **overall** monitor level of FR-RTM-11 is still a planned slice, not
    implemented. **B2 is closed in `94d5906`:** the `configureTracks` pass itself sets the device
    monitor **off** unconditionally (no `monitoringEnabled` in that line), a test hook reads the device
    mode **during** the pass, and the forced off outside `configureTracks` stays as a backstop (§7.2).
16. **A concert session's input role is fixed by the plan.** In a concert take the role name comes from
    the cm plan, so it is read-only in the Inputs row (`Role is fixed by the concert plan; change it in
    the record dialog.`); a **track** name can still be renamed inline. Renaming never touches files
    already on disk — only the session model, the label and FUTURE `audiofiles/NN_<role>.wav` names.
17. **A start restart still costs the first ~1.85 s** (measured `startGapSeconds = 1.848` on the final smoke). The classification changed (`4246b5a`, window raised
    to `startGapWindowSeconds = 5.0` in `7033e6f`: a gap that ends inside the window is a `completed` note
    with `repair.required: false`; an interruption **after** the window degrades **always**, even when no
    gap could be measured — `firstInterruptFrame`. §7.3), but the frames are gone: the file is ~2 s shorter than the wall clock and the
    loss is reported as a warning, in the journal (`take.gap`) and in the `--record-session` report.

18. **The Inputs/Tracks panel prunes phantom rows by engine identity — and, since `99a5f16`, also
    unbound rows outside a deferred apply.** A model row is dropped when it names an engine INPUT track
    that no longer exists (`engineItemID`, snapshot taken after the sync, `cb97db9`), or when it is
    **unbound** after `syncModelWithEngineInputTracks()` has adopted everything it could (then it has no
    engine track at all — this is not an ordinal guess, the old ordinal path is gone). Two guards keep
    legitimate rows: while a take rolls or an apply is queued (`isRecording() || pendingModelApply`) a
    model-only row is the operator's pending track, and **concert sessions keep their rails** —
    `prunePhantomModelTracks()` returns early for `isConcertSession()`/`isConcertRecordingSession()`,
    because a concert model's rows carry no engine ids and pruning them would empty the plan. The panel
    is rebuilt on session open/close and after a track is removed, an emptied model is persisted, and
    model edits are saved on mouse-up/discrete action — panel behaviour, not routing. Finishing the
    model↔engine reconcile (identity-only `modelBindingForEngineTrack()`), volume/pan reaching the engine
    track and the meaning of `InputSource::armed` stay **open** (§5.4i). Input **meters** cover every
    channel of every `WaveInputDevice` since `0e2c47b` (18/18 on the XR18; stereo pairs no longer meter
    only their first channel).

19. **Three regressions of the `cb97db9`/UI-gate line (all fixed, kept here as history).**
    (a) **Time zoom looked broken**: `ui.timelineView` is a **global** settings key, so the
    `span = 18905.66 s` fitted in the 5 h 15 min concert session was restored in a 37.9 s session, and
    `timeline_view::clamp()` capped the span only at the 6 h hardware limit — one 1.5× key step changed
    nothing visible. The span is now capped at the session content end (`max(len, 10) * 1.05`), so a
    carried-over span collapses to "fit whole session". The same keys also needed the arrangement to own
    the focus; transport and zoom now work with any **non-text** control focused (fixed in `0a3d9ee`).
    (b) **Input meters below the fold were dead**: the
    viewport filter wrapped `setMeter` as well, so an off-screen row never got a level (headless repro:
    row 15 / `IN 16` — `calls=0`, −100 dB). `setMeter` is now fed for every row each tick; only the
    widget-state sync stays filtered (`0a3d9ee`).
    (c) **Hotkey gates (D1/D2, fixed in `0142bac`)**: the status line became a selectable, read-only
    `juce::TextEditor` (`ecb5fba`) and the gate kept classifying the focus with a single
    `dynamic_cast<juce::TextEditor*>`. A read-only editor passes every key up except `Cmd+C`/`Cmd+A`,
    so (D1) **transport/zoom died on the status line** (`transportHotkeysAllowed` was false there:
    `Space/R/A/Home/±/Z` did nothing, while `USAGE*` promise they work), and (D2) the clip gate
    `(focusedComponent == this || statusLineHasFocus)` **let `S`/`D`/`L`/`F` split / duplicate / loop /
    crossfade the selected clip** exactly while the engineer was selecting an error to copy. The rule now
    lives in `src/ui/HotkeyGate.h` — `gates(Focus, pianoRollVisible)` with `Focus{Arrangement,
    StatusLine, TextField, OtherControl}`: transport = any focus except a **writable** text field (the
    arrangement, buttons, combos, Inputs rows, the status line), clip edits = the arrangement only, both
    closed while the MIDI piano roll is open. It is unit-tested (`tests/test_studio.cpp`, `hotkey gates:
    the status line keeps transport/zoom but never clip edits`, **16 assertions**), so the next focus
    refactor cannot re-break it silently. `Cmd+Delete` deliberately stays behind the wide transport gate
    (owner decision); a rolling take is refused by RT-9 in `deleteTrackAt()` and again in
    `Session::removeAudioTrack()`.

20. **Recorder prealloc tail release — plan (owner request 2026-12-15) → delivered as FR-CAP-30
    (`5bec73a`); read-only audit 2026-12-24 (package R): reclaim NOT needed.** The recorder
    reserves the take's blocks up front and finalisation is meant to shrink the file to its logical
    payload, but the filesystem still holds the reserved blocks past EOF. Measured on
    `~/concerts/concert-2026-12-12/audiofiles` (2026-12-15): every WAV is logical **1.822 GB**
    (`1 821 570 304` B = 607 189 840 frames × 3 B + 784 B header — 12 649.788 s at 48 kHz, int24
    mono) → **20.04 GB** for 11 channels, while
    **97.51 GB** is allocated (`stat`: `st_blocks × 512`; `du -sh` = 91G): six files are 1.0×
    (`01_bd`, `04_tom2`, `06_mic`, `07_git`, `08_bass`, `10_aux_r`) and **five are ~9.4–9.8×** —
    `02_dro` **17.78**, `03_tom1` **17.44**, `05_hat` **17.12**, `09_aux_l` **17.12**, `11_efir_mic`
    **17.12 GB** — i.e. ≈ **77.5 GB** held for nothing. **Data are intact** (logical size and headers
    are correct, `record.json` `repair.required: false`, `cm-record verify` `ok`). Cause:
    `reserveFileSpace()` (`ConcertRecording.cpp`) reserves blocks **past EOF** —
    `fcntl(F_PREALLOCATE)`/`F_PEOFPOSMODE` on macOS, `fallocate(FALLOC_FL_KEEP_SIZE)` on Linux — and
    the finalisation condition (`ConcertRecording.cpp:2057`: `targetFrames < info.frames ||
    dataOffset + dataBytes != finalFile.getSize()`) only looks at **logical** sizes, so a reserved
    tail is invisible to it; the comment there already claims it "releases the preallocated tail
    (FR-FILE-08)" — that ID is not in the spec and the claim does not hold for these five files.

    **Plan — separate package; requirement ID to be assigned with the spec text (do not invent one):**
    - **Requirement:** after finalisation the blocks allocated to a channel file ≈ its logical size
      (no tail past EOF): `st_blocks × 512 ≈ size`, `du ≈ size`.
    - **Fix:** make the finalisation condition/release see the reservation (compare with the
      **allocated** size, or always release after finalisation); release the tail by hole punching
      (`fcntl(F_PUNCHHOLE)` on macOS, `fallocate(FALLOC_FL_PUNCH_HOLE)` on Linux) or by rebuilding the
      file from its payload (copy → atomic replace), or reserve without holding blocks (grow-only);
      cover both finalisation paths (single-segment rename and the multi-segment assembly); fix or
      drop the `FR-FILE-08` comment.
    - **Test:** allocated ≈ logical after a headless record/finalise (`st_blocks` check in the test
      helper), and — if the recovery path is touched — after the `kill -9` crash-recovery drill
      (`RECORDING_SOAK.md`).
    - **Repro / check:** `stat -f '%N %z %b'` on `audiofiles/` (macOS `%b` = 512-byte blocks) or
      `du -B1`; a small repro script in the package; the session above reproduces today (five files
      ≈ 9.4×).
    - **Gates:** per [`DEVELOPMENT.md`](DEVELOPMENT.md) — local build/smoke + gate 2 (Release + ASan
      `ctest` on the Linux build machine) + review `approve` + owner acceptance; CI is optional.
    - **Optional one-off reclaim for existing sessions (NOT part of the code fix; only on the owner's
      explicit say-so):** per file copy the payload into a new file, compare the **sha256 of the
      logical bytes** before and after, replace atomically (temp → rename), run `cm-record verify`
      before and after; `audiofiles/` stays read-only for the studio and the mix — the reclaim is a
      manual operator action.
    - **2026-12-19 incident update (`concert-19-12-2026`, §5.4y):** the prealloc tail was seen
      live — the **growth path** (`grown = reservedBytes + 300 s`, `ConcertRecording.cpp:1207-1234`)
      calls macOS `fcntl(F_PREALLOCATE)` + `F_PEOFPOSMODE`, which **adds `grown` on top of the
      already allocated blocks** rather than reserving only the delta → 13 channels accumulated
      ~**170 GiB** of tail over ~2 h for ~13 GB of data and filled the disk to 330–390 MiB free
      (`LOW DISK`). A temporary operator workaround (`chmod 400` on `.take/*.wav`, so
      `reserveFileSpace` could not re-open them while the engine kept writing through open fds)
      got the take to Stop; `finalize` then released the tail (172 GiB free). On Linux
      `fallocate(0, KEEP_SIZE, bytes)` does not accumulate (to verify). **The hotfix reserves the
      delta** (`reserveFileSpace` growth) and releases the tail at finalisation — **delivered**:
      merge `5bec73a` (`feat/recorder-hotfix`: `d1a2588` + fix `6de3bc3`; gate 2 on `6de3bc3`
      Release 12/12 `352.61 s` + ASan 12/12 `401.86 s`) —
      requirements **FR-CAP-30** (prealloc delta) and **FR-CAP-31** (stopped-channel lock, see
      §5.4y) — `PLAN_STUDIO_LEVEL.md` §2b.
    - **Until the fix:** plan disk space by `du` / allocated blocks, not by `record.json` sizes
      (`HANDOFF_MIX_MASTERING.md` §3, §7.4).
    - **Read-only audit / package R (2026-12-24, `EPIC9_GAPS.md` §5.6):** no reclaim needed — all
      125 `.wav` (26 sessions) have over-allocation max 3 590 B/file, total 218 014 B (~213 KiB,
      APFS rounding), no GiB tails; `concert-19-12-2026` (pre-hotfix) already had its tail released
      at Stop/finalize; `cm record verify` OK on temporary clones (all 21 `rap-061226-*`, the two
      19-12 sessions); `~/concerts` unchanged (49G, 164Gi free). **Cleanup candidates — only by
      owner decision, NOT deleted:** `concert-19-12-2026` 10.714 GiB + `rap-061226-*` 1.508 GiB =
      12.22 GiB; + `lissa-day-041226` 1.796 GiB = 14.02 GiB. Do not touch `concert-2026-12-12`
      (18.888 GiB) and `concert-19-12-2026-full` (15.991 GiB; open in GUI). Do not use the glob
      `concert-19-12-2026*`. `_acceptance` 92K keep, `_trash` 0.

## 5. Open items by stage

Task IDs are the plan's (`PLAN_MIX_MASTERING.md` §3); requirement IDs point at `STUDIO_SPEC.md`.

### 5.1 R2 — what is still open

| Task | Requirement | Status |
|------|-------------|--------|
| R2-1 — measurement base: 18/32 channels, CPU/RT, RF64 fact | FR-CAP-16, NFR-CAP-3 | **partial** — 18-channel capture with equal lengths and 1:1 mapping measured 2026-12-06 (§5.2); 32 channels, CPU/RT and the RF64 fact still open |
| R2-12 — minimal journal *+ runtime recovery* | FR-CAP-12, FR-CAP-14 (runtime), FR-CAP-15, NFR-CAP-5 | **partial** — journal written and flushed ≤ 2 s; **no recovery on open** (§4.2 п. 1) |
| R2-13 — xrun/dropout accounting | FR-CAP-13 | **partial** — journal `xrun` + headless counters; no UI counter (§4.2 п. 2) |
| R2-14 — `cm-record verify`/`repair` wrapper | FR-CAP-14 (external), NG15 | open |
| R2-11 (remainder) — `record.json` schema check in CI | FR-CAP-2 | open (§4.2 п. 5) |
| R2-9 (remainder) — presets as JSON, importable/exportable | FR-CAP-18 | **partial** — three built-in role presets |
| R2-15 — Soak A (2 h × 18) + Soak B (3 h × 32) + `kill -9` drill | NFR-CAP-1, NFR-CAP-2, NFR-CAP-5 | **not run** ([`RECORDING_SOAK.md`](RECORDING_SOAK.md)) |
| R2-16 — RF64 ≥ 9 h drill (outside the gate) | FR-CAP-7/8 | **not run** |
| **Recorder prealloc tail release / delta fix** (plan 2026-12-15; incident 2026-12-19) | **FR-CAP-30** | **delivered** — merge `5bec73a` (`d1a2588` + fix `6de3bc3`; review `approve with comments` on `6de3bc3`; gate 2 on `6de3bc3`: Release 12/12 `352.61 s` + ASan 12/12 `401.86 s`; local unit 227 / 83 921): growth path reserved `grown` over the existing blocks on macOS (`F_PREALLOCATE`/`F_PEOFPOSMODE`) → ~170 GiB tail for ~13 GB on `concert-19-12-2026`; fixed: delta-only reservation, bounded tail (15 min/channel, 13 ch ≈ 1.569 GiB), reclaim at finalise (§4.2 п. 20, §5.4y); dmg/install — DONE (devops, 2026-12-20: dmg `76a148de…`, binary `f1a69853…`, installed — awaiting owner acceptance) |
| **Stopped-channel guard** (incident 2026-12-19) | **FR-CAP-31** | **delivered** — merge `5bec73a` (`d1a2588` + fix `6de3bc3`; gate 2 on `6de3bc3` 12/12): 13-channel concert take where 4 channels were stopped mid-take made `finalize()` trim the 9 active channels to the shortest (1:36:32 cut); either forbid/confirm or explicitly exclude the channel with a warning, `cm` contract aligned (§5.4y; `PLAN_STUDIO_LEVEL.md` §2b) |
| R2-17 — switch gate + dual-path runbook + sign-off (D31) | NFR-CAP-1…5, ADR 0005 | open — gate **not passed**, live concerts stay on `cm-record` |
| R2-18/R2-19 — full journal parity, crash-injection matrix (R2-B) | FR-CAP-12 | open, **conditional** — needs an owner decision on journal volume |

#### 5.2 Baseline recording — the 18-channel capture path (2026-12-06, entry to R2)

First measured evidence that the capture path can carry concert-sized takes: run on macOS with
`raw-radio-studio` **v0.1.3**, XR18 over USB loopback (1 → 18 inputs) and an 18-channel tone file
(ch *K* = *K*·100 Hz, −18 dBFS): **18 mono channels were written — 18 files, `pcm_s24le` / 48 kHz /
1 channel, duration 111.516333 s in all 18 (spread 0)**, i.e. equal channel lengths and a
sample-aligned start/stop. The input→file mapping is identical, **no shift** (proven one-to-one on
channels 3…16 = 300…1600 Hz, −18 dBFS spectrum / −21 dBFS RMS); channels 1/2 carried a real external
source and 17/18 are aux inputs outside the loop, so those four are excluded from the mapping check.
Report: `~/concerts/_acceptance/baseline-xr18-2026-12-06/report.md`.

Today this path also writes `record.json` + `journal.jsonl` and runs the R2-A safety machinery; the
baseline above is kept as the *pre-R2* measurement it was.

### 5.3 R3 — responsiveness + time zoom (**in progress**)

The **user view** and the **benchmark harness** landed in `d91b3b2` (2026-12-08): the arrangement
window is a user setting (`src/ui/TimelineViewState.h` — `ViewState{ originSeconds, spanSeconds,
followPlayhead }`, `fitAll`, `clamp`, `zoomAt`, `zoomToRange`, `scrollBy`, `followPlayhead`,
`toVar/fromVar`), the window is **never re-fitted** on a length change (recording or a clip past the
end), the view persists in the settings file (`ui.timelineView`), and the controls are
Cmd/Ctrl+wheel = zoom at the pointer, Shift+wheel = pan, `+`/`-` = zoom at the playhead, `F`/Home =
Fit, `Shift+F` = toggle follow.

`--bench-project <session|edit> [--seconds N]` now exists and reports `openMs`, `firstSoundMs`,
`spanStableWhileGrowing`, `scrollFps`, `zoomOpsPerSec` as JSON. **What it measured on the Linux box
(generated 18-channel concert project, 2026-12-08, from the commit message — not re-run here):**
open **216 ms**, first sound **19.9 ms**, span stable while the session grows, 600 scroll frames in
**0.006 ms** and 1000 zoom operations in **0.041 ms** — the last two are **math timings of the view
functions**, not rendering frame times. The **18-channel 56-minute SLA fixture was not generated on
that box** (~8.6 GB of 24/48 audio), so NFR-MM-1…4 are still **not accepted**: real `openMs` on the
56-minute fixture, end-to-end `firstSoundMs` with a device on that fixture, and rendering fps during
a real scroll are unmeasured.

| Task | Requirement | Status |
|------|-------------|--------|
| R3-1 — perf harness + «before» baseline | NFR-MM-1…4 | **partial** — `--bench-project` delivered; baseline recorded on a generated 18-channel project (not the 56-minute fixture) |
| R3-2 — clip geometry cache | NFR-MM-3 | open — no cache yet; clips outside the view are drawn clipped by the viewport |
| R3-3 — on-disk peak cache in `studio/cache/peaks/` | NFR-MM-4 | open |
| R3-4 — scan progress, background loading | NFR-MM-4 | open |
| R3-5 — `TimeView{ pxPerSecond, originSeconds }` zoom/scroll/snap | FR-MM-14, NFR-MM-3 | **delivered** (`d91b3b2`) — user zoom at the pointer/playhead, pan, explicit Fit, follow that pans only at the edge, persisted view; unit-covered. Snap/grid is not part of it. |
| R3-6 — partial repaint budget | NFR-MM-3 | open — `scrollFps` is a math number, rendering fps is not measured |
| R3-7 — SLA measurement recorded here | NFR-MM-1…4 | **blocked** on the 56-minute fixture (must be generated before any number is accepted) |
| R3-8 — R3 docs + review | — | open |

### 5.4 R4 — mixer: stereo meters, link pairs, master chain, region scope

> **Contract (spec 1.11.0):** [`STUDIO_SPEC.md` §3.11](STUDIO_SPEC.md#311-mixer--strips-metering-and-the-master-limiter-stage-r4-planned)
> — **FR-MX-1…8** (strip semantics frozen, link pairs, master chain, monitor mute ≠ mix mute, region
> scope, export scope + progress/cancel), **FR-MET-1…5** (L/R per track and master from one peek
> source, 20–30 Hz, pinned master meter insert, input metering untouched) and **FR-LIM-1…6**
> (master-**plugin** limiter, **−1.0 dBFS** default ceiling, library-only DSP, GR, overload warning,
> **off = always-on 0 dBFS hard limit**, state in `notes.json`; **bypassed in offline renders** —
> corrected contract, spec **1.13.0**); performance/accuracy in **NFR-MX-1…3** / **NFR-MST-1**
> (§4.10).
> **Status of the contract as a whole (2026-12-10): delivered in slices, not accepted.** In the tree:
> per-track stereo meters (`a0e89e8`), the master limiter as a **real master plugin** (`b18653b`,
> `2e05e6c`, `07d6bcf`, with `cab5889` adding the `LIM`/ceiling controls), stems track selection +
> export progress/cancel (`8fab97a`, `b59c00c`) and per-track gain staging (`87fbea5`, `d00d027`,
> `8fce810`). Still open: the master plugin-chain API/UI for **user** plugins (R4-3), region as scope
> (R4-5), the FR-LIM-3/4 indication items (R4-8), link-pair UI (R4-2) and the acceptance runs on real
> sessions. The R4b delta `915bb86..94d5906` was **`approve`d** (§7.2) — the R4b *code* is accepted,
> the stage acceptance (R4b-6) is not. The tasks below are the plan's; the
> requirement IDs are the target, and the plan task **R4-6** (curated plugin set) is really **R5**
> (FR-MM-15 is scheduled in R5 by §9).

| Task | Requirement | Status |
|------|-------------|--------|
| R4-1 — per-track stereo meters | FR-MM-7, **FR-MET-1…3** | **delivered** (`a0e89e8`) — `MixerPanel` draws **two bars per strip** (L and R, per-channel peak hold and clip); the old single `max(L,R)` bar is gone. A mono track simply reads one channel. Not recorded: a measurement on a real stereo session |
| R4-2 — link-pair UI | FR-MM-5, FR-MM-6 (model), **FR-MX-4** | **partial** — model only (§4.1 п. 3) + **pair automation trim delivered (2026-12-27, merge `8b836d4`):** a pair member's fader/pan/fader wheel in Read+play trims the pair curve via `beginPairAutomationOffsetGesture`/`offsetPairAutomation`/`endPairAutomationOffsetGesture` (one undo `Offset pair volume|pan automation`, one save; no error), see §5.4z12. **Open:** single pair strip (one fader/pan/mute/solo + two meters, create/break), pair write-on-move/mode. Pair offset fallback edge closed in 0.1.9 (merge `d12f43c`, §5.4z15: fallback compares each member's current curve, writes when different, clears `bypass=false` on the matched member; gesture begin reads `getPairAutomation` once). |
| R4-3 — master plugin chain API + UI | FR-MM-8, **FR-MX-5** | **open** — the master-chain UI/API for **user** plugins is absent: `Session::insertPlugin` takes a `trackIndex` only (`Session.h`), `PluginBrowser` targets audio tracks and has no «Master» entry, and there are no master slots / order / bypass UI. The built-in limiter in the Edit master list belongs to **R4-8 / FR-LIM-1 / FR-CAP-27**, not to this task |
| R4-4 — per-track chain ordering, bypass, failed-plugin indication | FR-MM-2 | open |
| R4-5 — region as scope: focus, solo, next/prev marker, zoom-to-region | FR-MM-4, FR-CM-2 (UI half), **FR-MX-7** | open — markers/regions are **drawn** since `87aa730` and **authored** since the markup stage (FR-CM-8, §5.4h), region-as-scope is not; `TimelineViewState::zoomToRange` exists, no action |
| R4-6 — curated plugin set + mixing guide | FR-MM-15, NFR-L-5 | open — **scheduled in R5** by §9 (plan task numbering only) |
| R4-7 — R4 tests + review | — | open |
| **R4-8 — master limiter (master plugin)** | **FR-LIM-1…6**, NFR-MST-1 (ceiling), FR-CAP-27 (off = 0 dBFS, on = ceiling, bypass in render) | **partial** — delivered: the protection is a real master-plugin in the Edit graph (last in the chain), `LIM on` = user ceiling (default **−1.0 dBFS**, 0…−6), `LIM off` = hard **0 dBFS** limit, **bypassed in every offline render** (`2e05e6c`, `07d6bcf`; tests `master limiter plugin clamps the real output`, `limiter is bypassed during offline render`, `limiter plugin is recreated for every Open/New`). **Open (FR-LIM-3/4/6):** the GR read-out is a single text value with a 0.5 s max-hold decay (`MonitorLimiter.h`), there is **no «active» lamp** and no separate «current vs max-hold», the «heavily limited» warning (GR > 6 dB for 2 s) is not implemented, and the state lives in the **Edit state**, not in `studio/notes.json` as FR-LIM-6 words it |
| **R4-9 — strip semantics audit + monitor mute** | **FR-MX-1…3, FR-MX-6** | **partial** — the fader law (`FaderTaper.h`: −40…+6 dB linear-in-dB, mute detent), the pan range (−1…+1, engine default `PanLawLinear`) and explicit-vs-solo mute are delivered; the **monitor-mute separation** and the frozen-contract notes in the UI are not |
| R4-10 — export selected tracks + progress/cancel | **FR-MX-8**, FR-MM-12 | **delivered** (`b59c00c`, with `8fab97a`) — stems selection dialog (per-track toggles, All/None, indices unit-tested), progress bar and `Cancel` wired to `WavExport::Handle::getProgress()/cancel()`. Note: the plain session/region export still starts without a progress window; the 18-channel acceptance run is not recorded |

### 5.4b R4b — routing matrix (model delivered; UI not started)

> **Contract (spec 1.12.0; FR-RTM-4 amended by 1.14.0 with the v1 delivery facts — single input tap,
> `MON` bus as the intended only input-monitoring path):** [`STUDIO_SPEC.md` §3.15](STUDIO_SPEC.md#315-routing-matrix--destinations--sources--tap-points-stage-r4b-planned)
> — **FR-RTM-1…17**, owner decisions **D32** (routing) and **D33** (storage). Three layers:
> **sources** `IN 1..N` (scaled to the device — 18 on the XR18, not a ceiling; name/role + trim) and
> `TRK 1..N` (clip + fader/pan), `BUS` later; **receivers** `REC` (one file per channel), `MON`
> (monitor bus), `MAIN` (master sum), `EXPORT` later; **rules** `IN→REC` (any input → any record
> channel, **one source per channel**, `post-trim`), `IN/TRK→MON` (any combination, per-source level
> −60…+6 dB step 0.5 + separate mute, input `post-trim`/`post-fader`, track `post-fader`),
> `TRK→MAIN` (all tracks post-fader/pan + master limiter). **One application of gain** (FR-RTM-17):
> with `post-trim` the input fader is not applied, with `post-fader` it is, and the cell level is
> added exactly once. `TRK→MON` **and** `TRK→MAIN` at once is intended (headphones vs mix).
> **Duplicate sends are refused by the model** (`rejected: duplicate-send`) while one input may feed
> two tracks (duplicate take, R2b; two armed tracks = two files, a **warning/badge**, not an error).
> **Lists are the primary UI**: `→ Rec` / `→ Mon` (+ level) and a **read-only `IN NN`** in the Inputs
> rows; `TRK N` + the **single `Input ▾`** (the only `IN→TRK` editor — the duplicate `→ Track ▾` was
> removed by owner decision 2026-12-11, spec 1.14.1), `New track from this input`, fader/pan, `Arm` in
> the track row; a compact
> Audacity-like **Monitor panel** (sources + level/mute + overall level), and a **«Routing» tab** as
> the overview matrix (three tables, tap dots `post-trim` green / `pre-fader` yellow / `post-fader`
> blue + legend at the panel bottom, default tap, presets `Concert 18ch` / `Overdub 1 mic` /
> `Board L/R` — the last one is two mono tracks + a link pair, not a stereo track). State is
> **`routing.sends[]` as an Edit-state custom ValueTree property — the single source of truth**;
> `studio/notes.json` is only an audit copy (D33). Recording is verified pre-fader (mute/solo/faders/
> monitor level never change the file); Monitor is never auto-enabled and the studio **never** writes
> to the console (no OSC/MIDI/network). **Delivery status (2026-12-10): model, persistence, presets,
> the input `MON` bus and the review fixes are in the tree** (`7691d63`, `c25ebf8`, `660b3fa`, and the
> fix packages `915bb86` on top of `71a1244` and the delta fixes in `94d5906` — §7.2); the **whole UI half is not started** (lists, Monitor panel,
> Routing tab) and `TRK→MON` audio does not exist yet. The delivered per-input machinery (trim
> FR-CAP-25, live meters FR-CAP-23, monitor safety FR-CAP-19/26, output protection FR-CAP-27 — master
> plugin, off = 0 dBFS / on = ceiling) and the
> Epic 3 `RoutingPanel` (renamed to **`Outputs`**, FR-RTM-12 keeps the name «Routing» for the matrix;
> spec 1.14.0) are reused, not replaced.

| Task | Requirement | Status |
|------|-------------|--------|
| R4b-1 — model `routing.sends[]` (edit state, D33) + presets | **FR-RTM-1…3, 5, 6, 14, 16, 17** | **delivered** (`7691d63`, `c25ebf8`, `660b3fa` + fix package `915bb86`) — `RoutingModel` (`Receiver{REC,MON,MAIN}`, `SourceKind{Input,Track}`, `Tap{PostTrim,PreFader,PostFader}`), validation + `rejected: duplicate-send`, defaults (`REC` 1:1, `MAIN` all tracks, `MON` empty), presets `Concert 18ch` / `Overdub 1 mic` / `Board L/R`, persistence as `rrsRouting`/`rrsRoutingPresets` Edit-state properties, empty routing preserved, **track-insert shifting + default `REC`/`MAIN` cells**, **strict `fromVar`** (a missing `enabled` loads ENABLED; junk is an error that falls back to defaults with a warning; duplicate input numbers are de-duplicated) and the **audit copy for a concert project and for a live recording session** (`notes.json.routing = {sends, preset, changedAt, source}`, rewritten on every change incl. `pruneRoutingToModel`; a live session goes through `writeConcertRecordingNotes()`, which merges the routing block, the channel map, `pair_*` link groups and `inputTrackModel` — `94d5906`, row R4b-8) |
| R4b-2 — Monitor bus with tap points, per-source levels and the single-gain invariant | **FR-RTM-4, 7, 8, 11, 17** | **partial** — the `MON` bus exists for **inputs**: `InputTap` sums the enabled `IN→MON` cells (trim × cell level) in `routing::writeMonitorBlock`, per-source `gainDb`/`mute` in the model on the frozen −60…+6 dB / 0.5 dB grid, gated by the monitoring flag **and** the take gate; the tap is **deterministic** (every output channel overwritten every block — zeros when off, gated or closed; B1 fixed, §7.2) and the device monitor is **off inside the `configureTracks` pass** since `94d5906` (`enforceDeviceMonitorOff()` stays as a backstop; B2 closed, §7.2). **Open:** `TRK→MON` audio (no send plugin/ring buffer) and the overall monitor level (FR-RTM-11). The input tap is `post-trim` **by contract** (v1, spec 1.14.0) — `post-fader` for an input arrives with the input fader/FX stage, so it is a planned step, not a gap |
| R4b-3 — list UI in the Inputs rows and track strips | **FR-RTM-10** (with R4b-2 for the Monitor controls) | **input rows delivered (S1, `5a5a04c`, review fixes `52dc88a`) and reworked in `cb97db9`** — `Rec` / `Mon` (+ level, −60…+6 dB, step 0.5) and a **read-only `IN NN`** in every input row; the duplicate `-> Track` is **gone** (`cb97db9`, owner decision 2026-12-11) and the `IN→TRK` choice lives **only** in the track row (`TRK N` + `Input ▾`, FR-RTM-10, spec 1.14.1); rows are **40 px** (two 20 px lines) and every combo popup row is **20 px** through `BrandLookAndFeel` (`getOptionsForComboBoxPopupMenu` → `withStandardItemHeight (20)`, FR-RTM-10) with **no per-component LookAndFeel**; at the 280 px panel that is **5 full rows** — a known UX compromise, compact mode is an **S2** candidate; `src/ui/RoutingListModel.{h,cpp}` (pure state/step helpers), a thin live API (`Session::updateRoutingSend` / `updateMonitorLevel` / `persistRoutingState`), one persist per drag, disabled cells keep their place and can be re-enabled, tooltips state honestly that recording still follows the arm; **review approved (`d46fa2c`)**; the P0 package `cb97db9` (panel rebuild, empty-model persistence, `engineItemID` pruning, save on mouse-up; plus the timeline-follow fix) is **`approve`d on `8ed2175`** (delta review of `cb97db9..8ed2175`: M1/M3/M4/M7 closed in `8ed2175`, M2 in `97b29d7`; §5.4i) and the build is installed by the owner. **Open:** `Monitor on/off + level` in the track strip (S4), the compact Monitor overlay (S2), the Routing tab (S5). **Until S4/S2 the input-row `Mon` cell is the only way to get a `MON` cell besides the `Overdub 1 mic` preset** (build consequence, not a defect) |
| R4b-4 — «Routing» tab: three tables, tap dots + legend, default tap, presets | **FR-RTM-12, 14** | open |
| R4b-5 — tests: «file independent of monitor/faders», «duplicates refused / duplicate take warns», gain invariant, persistence round-trip | **FR-RTM-6, 9, 14, 17** | **partial** — unit tests cover the model (duplicates, gain-once, prune **and insert** shifting, corrupt/partial JSON, de-duplicated defaults, MON grid) and integration covers Edit-state round-trip, «empty routing survives save/open», the deterministic MON write (buffer-level, through the real tap: off = zeros, no accumulation, on→off leaves nothing), `close()` silencing `MON`, the single monitoring path (device monitor forced off in the exercised path, `MON` bus on, gate covers the bus), routing following a track insert / a new input, the audit copy for ordinary sessions, concert **projects** and **live recording** sessions (`94d5906`), off-grid MON levels **snapped** on load instead of dropping the cell, `setRoutingModel` validating its input (headless path keeps FR-RTM-6), `remapTrackSources` for a middle insert/remove, and `prune` rewriting the copy; **open:** the byte-identical «record is independent of monitor/faders» test on hardware (FR-RTM-9) and the XR18 acceptance (R4b-6). The S1 package adds **headless routing invariants**: Rec/Mon persistence round-trip, a duplicate send refused, and «enabling a `MON` cell does not switch monitoring on». |
| R4b-6 — acceptance on the XR18: overdub (1 mic) + concert (18 ch) | FR-CAP-25/26, **FR-RTM-3/4/9/13** | open — owner + qa; the same hardware session that produced the R2b/P0 findings |
| R4b-7 — docs + review | — | **closed** — review chain `7691d63..660b3fa` (`changes requested`) → `915bb86` → `94d5906` (**`approve` on `94d5906`**, two delta rounds, no blockers/majors left; the follow-up cleanup package `55de332`+`3c2e925` — CTest 12/12, CI `48649607253` — is **`approve`d on `3c2e925`**, and the hygiene package `0832ac5` is **`approve`d on `0832ac5`** with seven minors carried as follow-ups — §5.4b «R4b follow-ups»). Remaining doc work (`USAGE*` routing section) belongs to the UI package (R4b-3) |
| **R4b-8 — audit copy for a live recording session (FR-RTM-14)** | **FR-RTM-14** | **delivered** (`94d5906`, review passed) — `writeConcertRecordingNotes()` (the full recording writer) merges `routing` + the channel map + `pair_*` link groups + `inputTrackModel`, and is called from `beginConcertRecording()`, from `writeRoutingAuditCopy()` (so later routing edits are audited) and after finalisation. Concert **projects** were covered by `915bb86` |
| **R4b-9 — `REC` → take writer (FR-RTM-3)** | **FR-RTM-3** | **open — next package after S1.** The `REC` cells are accepted by the model and shown/edited in the Inputs rows, but the **take writer does not read them**: recording still follows `Arm` / `IN→TRK` (the S1 UI says exactly that in the `Rec` tooltip). Until this lands, «one source per record channel, `post-trim`» is a routing model contract, not the recorder's behaviour; the arm path and its byte-identity guarantee (FR-RTM-9) are unchanged |

#### R4b follow-ups — known minors from the `0832ac5` review, accepted for now

The delta review of `3c2e925..0832ac5` approved the package but listed seven minors in the audit-copy
backup path and the skip classifier. They do **not** block S1 (the routing lists) and are **not
fixed** — they are recorded here so nothing is silently dropped. Deferral reason: the `.bak` policy of
the audit copy needs a separate decision on the time base and rotation, and the classifier/test nits
do not change behaviour.

| # | Minor | Requirement |
|---|-------|-------------|
| 1 | Backup names are built from **local** time (`juce::Time::formatted`), so a DST fall-back can invert the order and the "keep newest 5" rotation may delete the wrong backup | **FR-RTM-14** (audit copy) |
| 2 | The backup is **fail-open**: a failed `copyFileTo` only logs `dbg()`, while the warning says the file "was backed up" | **FR-RTM-14** |
| 3 | `warnings` are **not carried over**: a foreign unreadable sidecar loses that block on rewrite (it survives in the `.bak`) | **FR-RTM-14** |
| 4 | Backup names can **collide within one second** | **FR-RTM-14** |
| 5 | **Test gap**: "rotation keeps the newest 5" and "no file → no `.bak`" are not covered | FR-RTM-14 (tests) |
| 6 | **Asymmetry**: `writeStudioNotes()` (an imported project) still overwrites the sidecar with **no backup and no merge** | **FR-RTM-14 / D33** |
| 7 | Nits: an unreachable classifier marker, `finish()` noise in the unittest, and an imprecise commit message about the mid-pass assertion | — (cosmetic) |

#### Post-approve follow-ups — `d46fa2c` review (NEW-1…NEW-6), **not fixed**

The delta review of `97ecc83..d46fa2c` gave **`approve`** and listed six items that did **not** block
the install. None of them is fixed here; a **small package is in progress**.

| ID | Finding | Requirement |
|----|---------|-------------|
| **NEW-1** | `MainComponent::performClose` shows "Session closed." after `session.close()` and never reads `lastError`/`studioWarnings`, so a **failed deferred flush is invisible** to the user (the edit is already lost) | **FR-RTM-14** (auditability/durability of the audit copy) |
| **NEW-2** | `createOrOpenEdit` ignores the flush result and its trailing `clearLastError()` wipes the reason | **FR-RTM-14** |
| **NEW-3** | The no-op branch of `onInputMon` has no test | tests for **FR-RTM-11** |
| **NEW-4** | The `hasWriteAccess()` pre-check can refuse a writable SMB/ACL share (the project root may live on a share) — try `save()` first | **FR-RTM-14 / D33** |
| **NEW-5** | `saveAs()` does not clear `routingSavePending` (one redundant rewrite) | **FR-RTM-14** |
| **NEW-6** | The "five rows" wording in a test disagrees with `InputTrackLayout.h` | tests |

### 5.4h Markers and regions — rendering, authoring and the ruler drag **delivered**, region scope open

**Delivered.** `87aa730` paints imported cm markers/regions on the ruler and the lanes (at that commit
the timeline only displays them; a flag click moves the playhead); the **markup stage** (`9a11826`,
`43af003`, `03fb4dd`, `b4fd30a`, `c255fa5`, `7d2bf2a`) adds **authoring** — FR-CM-8 — through the
`Markup` list panel and the `Session` API, with the audit copy in `<cm-project>/studio/notes.json`;
`a90782e`/`a1e4077` add a **drag on the ruler** (owner decision 2026-12-14, FR-CM-8 revised in spec
1.14.3).

| Item | Requirement | Status |
|------|-------------|--------|
| Marker/region **rendering** (`ui/MarkerLayout.h`, ruler + lanes, 5 px flag hit) | FR-CM-2 (import half) | **delivered** (`87aa730`) |
| Marker/region **authoring** — create at the playhead / from the selection, inline name+time edit, delete from a row, click a row → playhead (`src/ui/MarkerListPanel.{h,cpp}`, pure `src/ui/MarkerListModel.h`) | **FR-CM-8** (`STUDIO_SPEC.md` §3.9.2) | **delivered** (`9a11826` … `7d2bf2a`; **`approve` on `7d2bf2a`**, owner acceptance pending) |
| Marker/region **drag on the ruler** — a point's flag moves it, a region's edges resize it, a region's body moves it; a still click still seeks, empty-ruler seek/scrub and `Shift`+drag unchanged (`ui/Timeline.cpp` over `Session::begin/update/endMarkerDrag`, hit-test in `ui/MarkerLayout.h`) | **FR-CM-8** (spec 1.14.3) | **delivered** (`a90782e`, `a1e4077`; **`approve` on `a1e4077`**, gate 2 **12/12**) |
| Marker set **persisted** in the Edit (`.tracktionedit`) and **audited** in `studio/notes.json` — `markers` from the **Edit**, `importMarkers` the import snapshot, `markersWrittenAt` UTC | FR-CM-4, FR-CM-8 (D27/D33) | **delivered** (`c255fa5`, `7d2bf2a`) |
| Marker/region **scope** (focus, solo, next/prev, zoom-to-region, render by region) | FR-MM-4, **FR-MX-7** | open — R4-5 |

**What was fixed along the way:** the audit copy used to be written from the *import* (`StudioProject::
getMarkers()`), so authored markup never reached it — `c255fa5` writes it from `Session::getMarkers()`
and keeps the manifest's `edits.markers` as `importMarkers`; `lastError`-carrying refusals leave the
session untouched; a region needs **≥ 1 sample** and the API gate and the panel's disabled button use
the same predicate; rows are ordered by `(startSeconds, markerId)`; `setMarkerTime` moves a region
keeping its length (`keepLength`) and a point stays exactly one sample; `getMarkerRevision()` is split
from `sessionSerial` (authoring no longer moves the session identity, and undo/redo/close do move the
revision, so the timeline's marker cache cannot keep stale rows); `7d2bf2a` stamps `markersWrittenAt`
in real UTC (`t − offset`) and validates the CLI times **before** opening anything.

**Ruler drag (`a90782e`, `a1e4077`).** The gesture is `ui/Timeline.cpp` over three `Session` calls:
`beginMarkerDrag(markerId, fromEnd)` opens **one** `UndoManager` transaction named `Move marker` /
`Resize region`, `updateMarkerDrag(start, end)` applies the geometry **without touching the disk**
(no save, no audit write, no change message — the ruler and the lanes repaint off
`getMarkerRevision()`, because a change message rebuilt the mixer and the `Markup` rows at
mouse-move rate), and `endMarkerDrag(commit)` does **one** `save()` + one audit write (or, on `Esc`,
rolls that one step back and writes nothing). The session keeps the **marker id and the press-time
geometry, never the clip**, so close/open/undo/redo drop an unfinished drag; `Timeline::keyPressed`
routes `Esc` to the ruler while a drag is open, and a ruler that goes disabled mid-gesture cancels
instead of persisting. A press keeps the **grab offset** (5 px capture zone shared with
`markers::hitTest`, 3 px drag threshold), so the flag/edge never jumps under the cursor; a press that
never passes the threshold is a plain seek on release (a region **body** click seeks at the pointer).
Clamps: start ≥ 0, a region keeps ≥ 1 sample of span, a region **move** keeps its length, a point
stays exactly one sample. The hit-test (`MarkerLayout.h`, still **rendering + hit-testing only**)
offers a flag first, then region edges (start before end on a tie), then bodies, nearest wins; an
edge whose time lies outside the window is **not hittable** (no blind editing), a region thinner than
**10 px** offers no body (its edges still grab it), and a region that started left of the window has
no reachable left edge.

**Limitations of the drag (verified in the code).**
- A drag past the window edge **stops at the edge**: there is no auto-scroll while dragging.
- The `Markup` panel shows the new time only **after the mouse is released** (deliberate: the rows are
  rebuilt from a change message, which a live drag does not post).
- `Esc` rolls the single step back **through `UndoManager::undo()`**, so the cancelled drag stays on
  the **redo stack** — a later redo restores the position the user cancelled (known behaviour, not a
  contract).
- The gesture exists on the **ruler only**; lanes keep their clip gestures (Epic 4).

**Review and gates (2026-12-14).** Independent `code-reviewer`, every verdict pinned to a commit:
`a90782e` — **`approve with comments`** (⚠1 a change message on every mouse move, ⚠3 a phantom
`lastError`, ⚠4 the grab offset — **all closed in `a1e4077`**; ⚠2 `Esc` leaves the cancelled step on the
redo stack — **accepted as known behaviour**); `a1e4077` — **`approve`**. The same review round covered the
meters/inputs package `110747d`/`3c981de` — §5.4i. Gate 2 ran on `a1e4077` (its
code is identical to the docs HEAD `7a4789e`; tree copied with `rsync -a --no-times` into an isolated
directory, HEAD verified by sha256): **Release 12/12, ASan 12/12**, 10 target TUs recompiled in both
configurations, Release 270 s / ASan 281 s. **CI (gate 4) and the owner's acceptance (gate 5) stay open.**

**Case counts — measured on this tree** (macOS Release, local smoke; canonical numbers are the Linux gate 2
`ctest` 12/12): unit **167 cases / 26 462 assertions**, integration **215 / 4 410**, 0 failed and
0 skipped in both. Filters: `-tc="marker list:*"` → **8 / 115**, `-tc="markers:*"` → **3 / 79** (unit);
`-tc="markup:*"` → **23 / 612** (integration, was 20 / 375 before the drag).

**Headless (layer H).** `--open-project <dir> --add-marker <seconds>` / `--add-region <start:end>`:
**seconds only** (the panel's `MM:SS` grammar is deliberately not the CLI grammar), each flag is one
Session API call and one undo step, and the combination with `--verify` is a usage error (**exit 2**);
a malformed value is exit 2 **without opening or writing** the project. `--verify` stays read-only and
**accepts a marked-up session**: every *import* marker must still be represented in the engine with the
same kind and start **and end** within ±1 frame, the label is not compared, and extra authored markers
are fine (`tests/check_open_project_verify.py` covers authoring + the subsequent verify).

**Limitations (verified in the code).**
- `--verify` on a session where an imported marker was **moved or deleted** is *legitimately red* —
  it re-checks the import against the engine, not the authored set.
- The undo contract is per **action**, not a batch: eight `--add-*` flags are eight undo
  steps.
- `markersWrittenAt` is a write stamp, not a schema version: files written before it existed read as an
  empty stamp (backwards compatible).
- Region-as-scope is untouched by this stage (§4.1 п.1): focusing, soloing, metering and rendering
  **over** a region remain R4-5 / R6.

**Tests (no new CTest — `grep -c add_test CMakeLists.txt` stays 12).** Unit `-tc="marker list:*"` →
**8 cases / 115 assertions**; integration `-tc="markup:*"` → **20 cases / 375 assertions** (authoring
lands in the Edit with the right kind/bounds, one undo step + redo per action, save/close/reopen P8,
Cyrillic names, `(time, id)` order, non-finite/negative/over-long refusals, a clip undo bumps only the
marker revision, a concert session stays read-only, `notes.json` audits the Edit and keeps the import
snapshot); both green in the local macOS Release run on `7d2bf2a`. Gate 2 passed on `7d2bf2a`.

The drag added six cases — `markers: the ruler hit-test grabs flags, region edges and bodies` and
`markers: a drag keeps the grab offset, so a flag never jumps` (unit, `tests/test_studio.cpp`), and
`markup: one ruler drag is one undo step, one save and no per-update write`,
`timeline: a marker drag moves it, a still click seeks and Shift keeps the selection`,
`markup: a ruler drag repaints through the revision, not with a change message` and
`markup: a ruler drag refreshes studio/notes.json once, at its end` (integration,
`tests/test_integration.cpp`). Counts of this tree are in the «Review and gates» block above (`markup:*`
now **23 cases / 612 assertions**).

**Authoring is allowed inside a concert session** (owner decision 2026-12-13): the concert session *is* a
studio session, and the studio is the source of the authored marker set. The earlier objection — that the
cm project would then be **derived from the studio process** instead of a read-only input — is settled by
D27/D33 as they already stand: `record.json` / `journal.jsonl` / `audiofiles/` stay read-only (`FR-CM-3`)
and authored markers are persisted in `studio/` (`FR-CM-4`), never written back into `raw/`. What remains
of the stage is the **owner's acceptance** on a packaged build (§5.4 of
[`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md)) and the region-as-scope work of R4-5.

### 5.4i Inputs/Tracks panel — P0 package **`approve`d** (`8ed2175`), P1/P2 open

The panel is not a spec stage of its own; it carries FR-RTM-10 (`IN NN` / `TRK N`, the one
`IN → TRK` selector) and the R2b model UI. **P0 package `cb97db9`**: rebuild on session open/close
and on bottom-panel switch, the 20 Hz tick leaves no stale rows, an emptied model persists, an
unreadable model falls back to the studio default, phantoms are pruned by `engineItemID` (and, since
`99a5f16`, unbound rows with no live engine track — protected by the recording/apply guard and by the
concert-session early return), the duplicate input-row `-> Track` is gone, and model edits save on
mouse-up/discrete action; the same
package also fixed **timeline follow** (a zoom/pan during a take adopts the operator's span and keeps
following the head, `followSuppressed` removed). Input meters cover **every** channel of every device
(`0e2c47b`).

**Play-back meter rule, honest arm, manifest input numbers (`110747d`, comment in `3c981de`).** Three
drift fixes from the installed build, covered by four integration cases and one unit subcase.

- **A strip in playback shows the track's output.** `MixerStripMeter::readStrip` paints
  `Session::peekTrackMeter` unless the track is an **input** strip that is **armed on a mapping the
  device really covers** — `layout != InputLayout::None`, `getNumInputChannels() > 0`,
  `getTrackInputProblem(trackIndex)` empty, `isTrackArmed(trackIndex)` (`MixerStripMeter.cpp`
  `metersLiveInput`). Only then does it paint the live hardware input (`peekInputMeter`, channel trim
  already applied by the raw tap). The master bus is untouched (`masterReading`). Before this, every
  input strip was a voltmeter, so a concert session opened for mixing showed dead strips on silent
  record tracks and hid a muted track's silence (owner decision 2026-12-14: "микшер — выход трека в
  плейбеке, вход — только при записи").
- **An arm the engine refuses stops lying.** `applyInputTrackModelToEngine` used to keep the model's
  `armed` when `setTrackArmed` refused (the chip looked live, nothing was captured, and every later
  apply re-armed the same dead input). Now the refusal **rolls the intent back** in the model — together
  with every model track on that same dead input, because a duplicate take needs the same channel — and
  reports the concrete planner verdict («Input channel 2 is not available: the current device has only
  1 input.») through `lastError`/the panel notice, so the notice and the chip can never disagree. An
  **asynchronous device rebuild** is not a refusal and does not roll anything back.
- **Concert inputs keep the manifest's hardware numbers.** `StudioProject` now reads
  `channels[].hardwareInput`; `InputTrackModel::concertPreset(const std::vector<int>&, roles)` builds the
  rails over the **real 1-based device channels**, so a console feeding `1..10, 14` (`efir_mic` on
  channel 14) yields inputs `1..10` and `14` instead of `1..11` — the channel plan opens **14** channels
  on an 18-channel card and the `efir_mic` track records channel 14 (engine index 13), not 11.
  `repairLegacyConcertInputs(hardwareInputs)` re-points a model stored by the old identity preset
  **on open** (idempotent: only when the model is provably that preset's output — one input and one
  track per session channel, both numbered `1..N` — and the manifest really differs, so an edited model
  or a genuinely 1:1 session is never touched) and adds the studio warning «Input numbers were taken
  from the session manifest…».

**Follow-up (verified in the code, not fixed):** a **first** import of a concert project with no
`studio/` still seeds `studioDefault(2)` — `createOrOpenEdit` seeds it while the concert tracks do not
exist yet (`isConcertRecordingSession()`/`hasPlaybackOnlyTracks()` are both false at that moment), so the
`inputTrackModel.isEmpty()` branch that would `adoptConcertInputModel(hardwareInputs, roles)` is skipped,
and the later `repairLegacyConcertInputs` correctly no-ops on a studio default. The panel therefore shows
the two-input studio default on that first open, and the manifest numbering reaches the model only
through the recording path or a re-open of a model that was built that way.

**Review of this package (2026-12-14).** `110747d` — **`approve with comments`** (no blockers): the
then-stale `MixerPanel.cpp` comment was closed in **`3c981de`** (**`approve`**), the `EPIC8_GAPS.md` strip
rule drift in `7a4789e`, and the third point stays a **follow-up**: `repairLegacyConcertInputs` rewrites the
input rails only — it **does not touch the routing matrix** (the stored `routing.sends[]` keeps whatever
the old model left there), and nothing guards the window where the **device map changes** while the repair
runs (a stored model re-pointed during a device rebuild is untested). Gate 2 for the package ran on
`a1e4077`, see §5.4h.

The review of `2145a60..cb97db9` returned **`changes requested`** (the first write-up named M1/M2/M3). The delta review of
**`cb97db9..8ed2175`** gave **`approve` on `8ed2175`** — no blockers, no majors: **M1/M3/M4/M7** are
closed in code (`8ed2175`) and **M2** (spec/USAGE divergence) in the docs commit `97b29d7`
(`STUDIO_SPEC.md` **1.14.1`, FR-RTM-10 rewritten, `USAGE*`). Gate 2 (Linux, the agent's report):
Release **12/12**, ASan **12/12**.

**Night fix after the owner's reports (`99a5f16`, `0a3d9ee`) — `approve` not given, delta review
`8ed2175..0a3d9ee` in progress.** Two regressions of the `cb97db9` package, both reported by the owner on
the installed `8ed2175` build, plus the phantom-row gap behind them:

- **Time zoom did nothing** (`Cmd/Ctrl+wheel`, `+`/`-`, Home/Fit). The settings key `ui.timelineView` is
  **global**, not per session: the span fitted in the 5 h 15 min concert session
  (`span = 18905.6621… s`) was restored when a 37.9 s session was opened, and `timeline_view::clamp()`
  capped the span only at the 6 h hardware limit — the session stayed a ~2 px sliver, where one 1.5× key
  step or a wheel notch is invisible. `clamp()` now caps the **span** at the session content end
  (`max(len, 10) * 1.05`): "fit the whole session" is the widest useful view, a carried-over span
  collapses to a fit, zooming out stops at the fit (`0a3d9ee`). The same keys also required the
  arrangement itself to own the keyboard focus at that point; transport and time zoom now work with **any
  non-text control** focused — a writable `TextEditor` keeps its own keys. The clip shortcuts
  (`Delete`, `S/D/L/F`) took the narrower gate of `0a3d9ee` (arrangement or the status line), which the
  review then found wrong — see the `0142bac` block below.
- **Input VU meters dead below the fold.** `cb97db9` wrapped both the 20 Hz widget sync **and**
  `setMeter` in the viewport filter, so a row outside the visible area was never fed and stayed at
  −100 dB while its channel carried signal (headless repro on 18 rails: a visible row read −7.96 dB,
  row 15 = hardware `IN 16` never reached `setMeter`, `calls=0`). The level is read for **every** row on
  every tick; only the heavier widget-state sync stays filtered (`0a3d9ee`).
- **Phantom model rows.** A delete reconciled the model by `engineItemID`, else by the **pre-delete
  ordinal** — and a delete shifts the ordinals, so it removed the wrong row or none, leaving phantom
  tracks in the panel while the timeline showed one lane. `99a5f16` closes the gap: after
  `syncModelWithEngineInputTracks()`, an **unbound** row (no `engineItemID`) has no live engine track at
  all, so it is pruned too — except while a take rolls or an apply is queued (`isRecording() ||
  pendingModelApply`), and **concert sessions keep their rails** (`prunePhantomModelTracks()` returns
  early for `isConcertSession()`/`isConcertRecordingSession()`).

Gates for `0a3d9ee` (Linux, the agent's report): Release **12/12**, ASan **12/12**, unit **153** /
integration **182** (`99a5f16` alone: 12/12, unit 152 / integration 181). The build is assembled and
installed by the owner **before** the review (owner's decision, live concert): local
`dist/raw-radio-studio-0.1.3-macos-arm64.dmg` (**14 302 099 B**), dmg sha256
`c0f57d036cb722b684b726b4002baa6d8366fac853104bbb51b4a6e43df8678d`, bundle binary sha256
`375c5a4fabc5bb9a23a6044921264592cc275ce1da09dee1c457b1e053f8287a`, version **0.1.3**, ad-hoc
unsigned, quarantine removed, `/Applications/raw-radio-studio.app`; data (`~/Library/raw-radio-studio`,
`~/concerts`) untouched. Previous installation (`8ed2175`): dmg (**14 147 769 B**)
`abdd478bfbb05689a04a77c305f2841ad6042219dee8c150f83d5dcb2f883a35`, binary
`e7ee361e0863906a0496a45ec27779ab8efd0e39f55b4439720cd69f6c82ba05`; before that (`db4e99b`): dmg
`ae7fd4f02be2aa5f4c210443be1847bca04f1d7adab4e0c71d6fef76daa74038`, binary
`829c07082aba336b94510396d608e655b3c54155a1304fef9f537c251e0e72f1`.

**Hotkey-gate fix `0142bac` — D1/D2 of the `0a3d9ee` review, `approve` not given, delta review
`0a3d9ee..0142bac` in progress.** Both regressions came from the same root — the focus kind was guessed
from one `dynamic_cast<juce::TextEditor*>` instead of being classified, while the status line had become a
read-only editor (`ecb5fba`). **D1**: `textFieldHasFocus` caught the status line itself, so
`transportHotkeysAllowed` was false there and `Space/R/A/Home/±/Z` were dead although `USAGE*` promise they
work (a read-only `TextEditor` consumes only `Cmd+C`/`Cmd+A`). **D2**: `clipEditHotkeysAllowed` still
admitted the status line, and that same pass-through meant `S`/`D`/`L`/`F` really split / duplicated /
looped / crossfaded the selected clip while the engineer was selecting an error to copy. The rule moved to
`src/ui/HotkeyGate.h` (`gates(Focus, pianoRollVisible)`, juce-free, header-only — no CMake change):
transport = any focus except a **writable** text field (arrangement, buttons, combos, Inputs rows, status
line), clip edits = the arrangement alone, both closed while the piano roll is open. Covered by
`tests/test_studio.cpp` "hotkey gates: the status line keeps transport/zoom but never clip edits"
(**16 assertions**). `Cmd+Delete` keeps the wide transport gate (owner decision); the rolling take is
refused by RT-9 in `deleteTrackAt()` and again in `Session::removeAudioTrack()`. Gates (Linux, agent's
report): Release **12/12**, ASan **12/12**, unit **154** / 6195 assertions (Linux + local macOS fast set);
the integration case count was not reported — **needs a run**. Installed build (owner, before the
review): `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` (**14 302 511 B**), dmg sha256
`bd25b2405a7e344f15b729b304fab963be3682e922625ba95a64a5d1f95e540e`, bundle binary sha256
`6e3a9115e8800dcb64d3308ef2abb2a82ed86ec1642e0a6735c4dd14924414fc`, version **0.1.3**, ad-hoc unsigned,
quarantine removed; previous installation (`0a3d9ee`) kept above.

**Follow-up minors of the last two reviews — not fixed** (a separate package; `HANDOFF_MIX_MASTERING.md`
§5, queue 2):

- **hotkey-gate review**: **D3** — `Cmd+Delete` still sits behind the wide transport gate (owner decision,
  but the gate is broad); **D4** — prune inside a concert session located outside `studio/`;
  **D5** — the guards around the gates have no tests; **D6** — carried in the review verdict, not restated
  here; **D7** — `timeline_view::updateFrame` is used only by the tests, the GUI does not call it;
- the M1 test exercises the **adopt** branch, not the **prune → recreate** round trip;
- `applyInputTrackModelToEngine` does not check that the identity target is an **input** track (no
  `isMidiTrack`/`isInputTrack` guard);
- the M1 rationale comment is imprecise;
- **M4 and M7 have no tests**;
- a **convert → restore round trip loses non-default sends** (`TRK→MON`).

| Item | Requirement | Status |
|------|-------------|--------|
| P0 — panel rebuild on open/close/panel switch and after a track is removed; empty model persisted; unreadable model → studio default; save on mouse-up/discrete action | FR-RTM-10, R2b | **delivered** (`cb97db9`), **`approve`d on `8ed2175`**; build installed by the owner |
| P0 — meters of **every** channel of every `WaveInputDevice` (stereo pairs included) | FR-CAP-23, FR-RTM-10 | **delivered** (`0e2c47b`) — 18/18 on the XR18 |
| P1 — **model ↔ engine reconcile**: `syncModelWithEngineInputTracks()` binds by `engineItemID`/hardware and `prunePhantomModelTracks()` drops identical phantoms (`cb97db9`), but `modelBindingForEngineTrack()` still has an **ordinal fallback** that can pair an armed engine track with an unrelated model track — an identity-only reconcile is open | FR-RTM-10, R2b | open — partial in `cb97db9` |
| P1 — **mandatory `engineItemID`** for an input-model track (today an unbound model row is legal) | R2b | open — an unbound row survives only as a deferred/pending apply (`isRecording() \|\| pendingModelApply`) or inside a concert session; any other unbound row is pruned by `prunePhantomModelTracks()` (`99a5f16`), concert rails are protected by the session guard |
| P1 — **volume/pan of the model row reach the engine track** (today the row's fader/pan update the model and are persisted, the engine track is not driven) | FR-MM-5, R2b | open |
| P2 — **`InputSource::armed`**: the input row's `Arm` is persisted in the model, while recording arms **tracks** (`Session::startModelTake` checks an armed track); one arm notion or two — undecided. Since `110747d` an arm the engine refuses is **rolled back in the model with the reason**, so the two notions no longer disagree silently | FR-RTM-10, R2b | open — needs an owner decision |

### 5.4j Headless mixing tools — region export, mix recipe, built-in effects, export locks, track volume automation **delivered**

> **Commits** `0f59bf9`, `0663c9a`, `d42eeee`, `eadf6fb`, `bd8bb3b`, `bfb5648`, `d79427d`, `a982e20`,
> `75c4bae`, merged in `main` by `ed89b39` (tools, region export, locks), `d6f8781` (built-in effects)
> and `5f1b25f` (automation). Task labels **C8–C12** — the handoff's numbering; **no spec requirement ID
> is assigned** (the GUI/R6/agent package is a separate spec change, see
> [`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md)).

Owner request 2026-12-14: a marked-up region must be renderable and a mix must apply and repeat
**without the GUI** — the whole "session tweaking" stage scripted. Everything goes through the existing
`Session` / `WavExport` and a pure, strict JSON recipe so CLI, GUI and (later) an agent share one
mutation layer.

| Task | What landed | Commits |
|------|-------------|---------|
| **C8** — region export | `--export-regions [<dir>]` (needs `--open-project`; refused with `--verify`; default `<root>/studio/Renders`) and a per-row render action in the `Markup` panel; **one** shared path `RegionExport` + `RegionExportNaming` (`NN_<label>.wav`, Cyrillic/NFC kept, collisions `-2`…, empty region skipped with a warning); renders through the existing `WavExport` (24-bit WAV at the session rate), never touches `raw/` | `0f59bf9` |
| **C9** — JSON mix recipe | `--apply-mix <file.json>` (`version: 1`): `masterGainDb`, `tracks[{index, gainDb, pan, mute, solo}]`, `buses[{name, returnGainDb, plugins}]` (cue mix + return into master), `sends[{trackIndex, bus, levelDb, enabled}]`, `plugins[{trackIndex, vendor, name, optional}]`, `automation[{trackIndex, points[{time, db, curve}]}]`. **Strict parser** (`MixRecipe.h`): unknown key = error, 1-based track numbers range-checked, ranges (`gainDb`/`masterGainDb`/`returnGainDb` −60…+12, `levelDb` −100…+12, `pan` ±1, automation `db` −60…+12, `curve` −1…+1), `true`/`"0"`/`null` refused as numbers; **validation before the first mutation**; idempotent re-apply (bus found by name, a plugin already hosted is not duplicated); a required missing plugin writes **nothing** | `0663c9a` |
| **C9** — plugin scan / identity | auto-scan **only** when the recipe names an external plugin (`needsPluginScan`); `--list-plugins` prints the identity list (`vendor \| name \| format`) a recipe is written against, no session needed | `d42eeee`, `eadf6fb` |
| **C10** — built-in Tracktion effects | 8 types with stable ids: `reverb`, `delay`, `chorus`, `phaser`, `eq` (4-band), `compressor`, `lowpass`, `pitchshift`; `builtin` + `params` (by id or exact name, the parameter's own units) in the recipe; browser lists them; `ir` **dropped** — not registered in the pinned engine, and every catalogued id is verified to insert (`BuiltinEffects.h`) | `d79427d`, `a982e20` |
| **C11** — track volume automation | `automation[]` → `Session::setTrackVolumeAutomation` / `clearTrackVolumeAutomation` / `getTrackVolumeAutomation`: **one undo transaction per curve**, points mapped through `decibelsToVolumeFaderPosition`, curve bypass reset; a later entry for the same `trackIndex` replaces the curve (**last wins**) | `75c4bae` |
| **C12** — export locks & serialisation | modes shared through `EditActionLock.h`: while **any** offline render owns the Edit (session export, stems batch, a Markup region render) `MainComponent::anyExportBusy()` refuses actions/shortcut/transport and `editlock::lockedPanels` disables the five panels that write to the Edit themselves (Inputs/Tracks, Markup, piano-roll, routing, plugins; **six** since the FX panel, `fx` — §5.4k); a second render does not start while one runs; a timed-out region render fails alone and writes nothing; plugins resolve before anything is written | `bd8bb3b`, `bfb5648`, `eadf6fb` |

**Known limits (verified in the code):**
- `solo` is **bypassed in every offline render** (`soloBypassForRender` — an export must contain every
  track) — use `mute` for measurements.
- Automation above **+6 dB** sounds as +6 dB: the schema accepts up to +12 dB, but the curve drives the
  fader parameter (`0…1`), and `volumeFaderPositionToDB(1.0) == +6 dB`.
- Duplicate `trackIndex` in `automation[]` — the last entry wins (each replaces the whole curve).
- The master **limiter plugin is bypassed in every offline render** (by design, FR-LIM): the only ceiling
  is `masterGainDb` plus a true-peak measurement.
- No headless stems export (`StemsExport` is GUI-only) and no region-scoped stems — open **at that
  point**; `--export-stems [--include-master] [--region|--range] [--tracks …]` landed next (§5.4k).
- In the engine's own parameter ids the `4bandEq` shelves are called `Low-pass …`/`High-pass …`
  (filters are low shelf + 2 peaks + high shelf — **no HPF**), and the `compressor` stores `threshold` as
  **linear gain** (0.01…1) and `ratio` as its **inverse** (0…0.95, shown `1/value : 1`) — a GUI reading
  raw values would lie (see the guidance work, `PLAN_MIX_GUI_AGENT.md` §2 A1/A2).

**What it produced on the real session** (`~/concerts/concert-2026-12-12`): the eight region renders and
the whole mix state — [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §6.2.

**Open after this package:** R6 (LUFS/TP meter, render normalisation, limiter in render, report),
GUI mixing tools, the assistant agent, HPF/gate/declip, headless stems — the plan with packages and
acceptance criteria is [`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md). **What landed next — R6
render, range/stems/multitrack export, region mix scenes, the per-track FX panel — is §5.4k.**

### 5.4k R6 render, range/stems/multitrack export, region mix scenes, per-track FX panel with guidance **delivered** (2026-12-15)

> **Commits** `adb74ea`, `8ea9a25` (merge `4969faf`); `b06c660`, `f3ea9fb` (merge `029abc6`);
> `be29fa0`, `b22a2af` (merge `db666a2`); `dca0e55`, `3fd93f3` (merge `fd6ae9b`). **No new spec
> requirement IDs** — the existing FR-MST / FR-MM / FR-LIM / FR-AUT rows got delivery statuses in
> `STUDIO_SPEC.md` **1.14.5** (delivery note). Review verdicts and gate-2 numbers for these four
> packages are **not recorded** in the docs yet — to be confirmed by the owner/reviewer.

| Package | What is in the tree | Commits |
|---------|---------------------|---------|
| **R6 render** | `WavExport::Mastering` (`WavExportMastering`) maps 1:1 onto the engine's `Renderer::Parameters`: `shouldNormaliseByLUFS`, `normaliseToLevelDb` (default **−13.5**), `limitTruePeak`, `truePeakCeilingDb` (default **−1.0**), `ditheringEnabled` — no DSP of our own (NG9). `limitTruePeak` is the engine's meaning: the gain is **held back** so the true peak stays under the ceiling even when that lands quieter than the target (not a limiter). `defaultMastering()` (normalise ON) is what the GUI session/region export and the CLI use; the CLI adds `--export-session <wav>`, `--normalise-lufs <x>`, `--true-peak <x>`, `--plain-render` and `--measure <file.wav>` (no session, no device — prints `integratedLufs`, `loudnessRangeLu`, `truePeakDb`, `samplePeakDb`, `durationSeconds`). **Report** `<name>.report.json` next to every successful WAV render: `file`, `scope` (`session`/`region`), `region{label,start,end}`, `scene{id,label}` when a scene applied, `sampleRate`, `bitDepth`, `durationSeconds`, `measured{integratedLufs, truePeakDb, samplePeakDb}` (engine `te::LoudnessMeter` via `WavExport::measureFile`), `targets{normaliseByLUFS, normaliseToLevelDb, limitTruePeak, truePeakCeilingDb, dither}`, `masterChain[]` (`name`, `vendor`, `builtin`; the monitor-only `rrsMonitorLimiter` and `level` are **excluded**), `studioVersion`, `utcDate` (real UTC `…Z`). **Master chain:** `Session::insertMasterBuiltinPlugin` / `getMasterBuiltinPlugins` / `setMasterBuiltinPluginParameter`; `masterPlugins[]` in the recipe (built-ins only, inserted **before** the monitor limiter). **FR-LIM-5 holds:** the monitor limiter is bypassed in every offline render (tests `limiter is bypassed during offline render (identical stem masters)`, `stems export: selected tracks only, monitor limiter not in the render`) | `adb74ea`, `8ea9a25` |
| **Range / stems / multitrack export** | `--export-multitrack <dir>` — **bit-exact** raw slice of each track's source clips (int read/write; offsets, gaps and several clips honoured; 24-bit at the source rate; names `NN_<trackName>.wav`; default = all tracks with wave clips, no MIDI / cue-return); a named non-audio track or one outside the range is an error while the others still export (exit 1). `--export-stems <dir>` — processed stems through `StemsExport::Range` in `RenderSpecification::time`, `--tracks 1,2,7`, `--include-master` (off by default), progress, **pre-master**. Shared selection: `--region <index\|label>` **or** `--range <a:b>` (mutually exclusive, pure `ExportSelection.h`), `--tracks`. GUI: the region row menu in `Markup` — `Export mix` / `Export multitrack…` / `Export stems…`; FolderChooser + `LastDirectoryStore::exportStems`; `TrackSelectDialog` (checkboxes, All/None); busy locks. `PluginBrowser` fix: `Select a track first`, `statusNotice`, auto-select of the first audio track (no MIDI / cue-return) | `b06c660`, `f3ea9fb` |
| **Region mix scenes** | A scene = a `MixRecipe` JSON body **per region** (keyed by `markerId`), stored in the Edit (property `rrsMixScenes`, one undo transaction) with the audit copy `<studio>/mix/regions/<markerId>.json` (never read back, D33). API `setMixScene` / `clearMixScene` / `getMixScenes` / `getMixSceneRecipeJson` / `captureMixStateAsRecipeJson` / `applyMixSceneToSession`. `scenes[]` in `--apply-mix`: saved into the Edit, the base mix is not changed; a scene body cannot contain `scenes`. `--export-regions` / `--export-stems --region` apply the region's scene through a RAII snapshot/rollback, `--no-scenes` turns it off, `scene` appears in `.report.json`. GUI (region menu in `Markup`): `Store current mix as scene`, `Apply scene`, `Clear scene`, `Copy scene`, `Paste scene here`, `Paste scene to same group` (same label prefix before `" - "` / `" — "`); scene badge. `captureMixStateAsRecipeJson` does **not** capture external hosted plugins (documented) | `be29fa0`, `b22a2af` |
| **FX panel + EffectGuidance** | `src/ui/FxPanel.{h,cpp}` — in-window overlay for one track's FX chain (built-ins + hosted): opened by the **FX chip** on the mixer strip or the toolbar button; `Add built-in` / `Remove` / `Edit`; parameter sliders in **human units** with a guidance bar (typical zone, red outside it, neutral tick, reset / double-click, tooltip label + hint + typical + default + range). `src/ui/EffectGuidance.h` — pure catalogue for the 8 built-in types: scales `Linear` / `GainToDb` / `InverseRatio` / `Percent`, typical / neutral in raw units, fallback (live name, identity, full range, live default); the ranges themselves come from the live `getBuiltinEffectParameters`. `Session::removeBuiltinPlugin` (undo), `setBuiltinPluginParameter` / `setMasterBuiltinPluginParameter` — **one undo transaction per change**, drag gesture `beginBuiltinParameterGesture` / `joinGesture` / `endBuiltinParameterGesture` = one undo + one save, `persist=false` respected (a recipe is one save — `3fd93f3`). `lockedPanels` is now **6** (adds `fx`) | `dca0e55`, `3fd93f3` |

**Still open after these packages (verified in the code / not in the tree):**
- **Live LUFS/TP meter on the master** (FR-MM-9 / FR-MST-1): only the **offline** measurement exists
  (`--measure`, the report). No live meter in the GUI, no A/B against `cm` (FR-AB-1…5) — R6-6 open.
- **GUI master FX chain** (FR-MM-8): master built-ins exist through the API/recipe only — no editor,
  no reorder/open of external master plugins in the UI.
- **Automation GUI** (FR-MM-6 / FR-AUT): volume curve API + recipe only — no pan curve, no
  read/touch/latch/write, no lane editor; `FX` has a panel, automation has none.
- **HPF / gate / declip** — still absent (A7 of the plan).
- **No progress/Cancel for a single session export** (R6-5 partial — the stems batch has progress).

**Review follow-ups (recorded, not fixed):**
- **R6 render:** `version` field in the report's `masterChain`; the report measurement runs
  **synchronously** in the completion callback (~125× realtime → ~100 s on the 3.5 h session) — wants a
  background thread; a failed measurement **silently skips** the report (`writeRenderReport` returns
  early on `!measurements.valid`); `--normalise-lufs` / `--true-peak` without a render flag are parsed
  and ignored.
- **Range export:** `MultitrackExport` is **not block-streamed yet** — a track's whole slice is held in
  memory (~2.4 GB for one mono track over the full 3.5 h session); the `int` frame counter overflows past
  ~12.4 h at 48 kHz; `PluginBrowser`: `statusNotice.clear()` missing in `insertSelected` / on open /
  remove / savePreset.
- **Mix scenes:** **orphan scenes** when a region is deleted — marker ids are reused, so a new region
  can inherit an old scene (clean them in `syncMixSceneAuditFiles`); **structural scenes are not rolled
  back** — a bus/plugin added by a scene stays after the render (the structural step saves the project
  even at `persist=false`) — roll back by undo position or forbid structural writes in a scene;
  paste-to-group performs N undo transactions instead of one.
- **FX panel:** in **Debug** builds `UndoManager::perform` hits `jassertfalse` on undo/redo of a
  built-in parameter (double write: engine `CachedValue` + `BuiltinParameterUndoAction`; Release is
  correct); the undo action addresses the plugin by `(track, builtinIndex)` rather than `EditItemID`;
  minors: `begin` twice without `end`, double refresh, −14 px on the strip.

**Tests (existing binaries, no new CTest — `grep -c add_test CMakeLists.txt` = 12):** e.g.
`mastering render: LUFS target, true-peak ceiling and the render report`, `built-in effects: every live
parameter has guidance inside its range`, `master bus: built-in master effects apply from the recipe and
shape the render`, `multitrack export: a range slice is bit-exact per track, with gaps as silence`,
`stems export: a range renders only the selected tracks over the span`, `mix scenes: set/get/clear,
undo/redo, audit copy and reopen from the Edit`, `mix scenes: region render applies the scene and
restores the base mix`, `mix scenes: Markup panel scene actions store, apply, copy and paste by group`
[файл: `grep TEST_CASE tests/test_integration.cpp`].

### 5.4l Live region scenes and the automation fader trim **delivered** (2026-12-15)

> **Commits** `58f0a49`, `ea6a72a` (merge `e354ccc`); `e368593`, `bec17cf` (merge `5ef016a`).
> No new spec requirement IDs (delivery note in `STUDIO_SPEC.md` 1.14.6); review verdict / gate 2 for
> these two packages are **not recorded** yet.

- **Live region scenes** (`58f0a49`, `ea6a72a`): `RegionSceneController` + `RegionMixScene.h` — the
  «Scenes follow regions» mode. While it is ON the **active region follows the playhead**
  (`regionAt`, half-open `[start, end)`) or the region clicked in the `Markup` list. Switching regions
  first **auto-saves** the previous region's edits into its scene when the mix differs from what was
  last applied/stored, then **applies** the new region's scene — or the captured **base mix** when the
  region has no scene yet. Edits made while a region is active are auto-saved after an 800 ms debounce
  (tick + flush), so the next switch brings the right mix. `ea6a72a`: a removed region does not drop
  its live scene state, and an unchanged mix is not captured on every tick.
- **Fader trims the track volume automation** (`e368593`, `bec17cf`): `Session::offsetTrackVolumeAutomation
  (trackIndex, deltaDb, error, persist)` moves **every point** of the track's volume curve by the same
  dB (in fader-position space, clamped −60…+12 dB; time and shape kept; one undo transaction `Offset
  track volume automation`). What the mixer **fader** does when a curve exists: the drag is **one
  gesture** — `beginTrackVolumeAutomationGesture` on mouse-down, each move joins the single undo
  transaction with **no save, no change message and no `restartPlayback()`** (a full graph rebuild per
  mouse-move clicked), `updateToFollowCurve` follows the curve — and `endTrackVolumeAutomationGesture`
  writes **once** on mouse-up (save + change message; an empty gesture writes nothing). Works during
  playback. `persist=false` is honoured by clear / set / offset automation (used by `MixRecipeApply` on
  a render snapshot / live scene switch). The recipe `automation: [{trackIndex, points: []}]` now
  **clears** the track's volume automation (previously refused).

**State of `~/concerts/concert-2026-12-12` after the owner's GUI pass (2026-12-15):** scenes for **8
regions** in `studio/mix/regions/1..8.json` and the Edit property `rrsMixScenes` (the owner set levels in
the GUI — live scenes, autosave); Group 1 scenes (1–3) carry `automation: [{trackIndex: 6, points: []}]`
(clear the vocal curve); Aftershock scenes 4–6 — one automation point each, 7–8 (songs 5 and 6) — **8
points** each; the stray built-in reverb/delay were removed — in the pre-scenes backup
`studio/session.tracktionedit.bak-before-scenes` there is one `<PLUGIN type="reverb">` and one
`type="delay"`, in the current `session.tracktionedit` **none**. **Release render:** `studio/Renders/release/` — 8 WAV
24-bit/48 kHz + `<name>.report.json` (R6 mastering defaults −13.5 / TP −1.0, `scene` recorded, all
`scene` ids 1–8) + `mp3/` (MP3 320 + ID3 `title`/`artist`/`album`/`track`) + `checksums.txt`; measured
integrated LUFS: 01 −20.0, 02 −18.2, 03 −18.6, 04 −19.6, 05 −19.0, 06 −22.2, 07 −19.7, 08 −19.0, **TP
−1.0 dBTP on all eight**. **Known limitation:** the true-peak limit is a gain **hold-back**, so with
peaks near the ceiling the −13.5 LUFS target is not reached — that needs the limiter (FR-MST-2 note /
A/B plan, `PLAN_MIX_GUI_AGENT.md` §3).

### 5.4m External plugin state in mix recipe v2, scenes and renders — C1 of package (a), part 1 of 3 **delivered** (2026-12-16)

> **Commits** `403a195` (feat), `a0f95d0`, `2ad48e3` (review fixes), merge `4a82e98` in `main`.
> **Review:** `approve with comments` on `2ad48e3`. **Gate 2:** Release 12/12 and ASan 12/12 on
> the 105 box (sha256 markers verified). **Local:** unit **184 passed / 27 297 assertions**,
> fast-set 3/3, `grep -c add_test CMakeLists.txt` = 12, `ui_ascii` clean [прогон]. No new spec
> requirement IDs; `STUDIO_SPEC.md` **1.14.7** is a delivery note. Owner queue item: «Внешние
> плагины как встроенные», package (a) part 1 — **C2 (clip plugin instances)** and **C3 (unified
> FX window)** were delivered later (§5.4n, §5.4o).

- **MixRecipe schema v2** (`src/studio/MixRecipe.h`): `schemaVersion = 2`, the parser accepts
  `version` 1 and 2 (anything else → unsupported); unknown key is still an error. `v1` stays strict:
  `ordinal`, `state`, `params` with an external plugin, external entries in `masterPlugins[]` are all
  refused. External entries in `plugins[]`, `buses[].plugins[]`, `masterPlugins[]` may carry
  `ordinal` (int ≥ 0, default 0, 0-based among the scope's external plugins; chain order =
  `getTrackPlugins` / `pluginIndex`), `state` (non-empty canonical base64, decoded cap **2 MiB**,
  external only — with `builtin` an error, refused in v1), `params` stay built-in only;
  `optional` defaults to `false`. Duplicates: an explicit ordinal is unique per `(scope, ordinal)`;
  an implicit one keeps the old `(scope, vendor, name)` semantics, and `assignImplicitOrdinals`
  assigns the implicit ordinals sequentially per scope in recipe order, skipping explicitly used
  slots (`specified` stays `false`). `toJson` writes version 2 **only** when an external entry has
  `state` or an explicit `ordinal > 0`; otherwise version 1 — a capture without external plugins is
  byte-identical to the previous v1 document.
- **Capture** (`Session::captureMixStateAsRecipeJson`): external plugins on tracks, bus returns and
  the master are captured as vendor/name/`ordinal`/`optional: true`/`state` (live
  `getStateInformation`, falling back to the Edit's ValueTree when the instance is missing). An
  over-2 MiB state is not emitted, an external plugin with an empty vendor/name is skipped and a
  state read failure is reported — all three as warnings. New optional parameter `warnings`
  (`juce::StringArray*`): `error` stays empty on success and the notes go only to `warnings`;
  wired into `MarkerListPanel::storeCurrentMixAsScene` (notice), `RegionSceneController` (notice
  without per-tick spam), `RegionSceneExport::Outcome::warnings` + `RegionSceneGuard::prepare(...,
  warnings)`, and `main.cpp` prints them for `--export-regions` and `--export-stems --region`.
- **Session API** (message thread): `getExternalPluginState` / `setExternalPluginState(track,
  plugin, MemoryBlock, error, persist = true)` — **one undo transaction**, undo/redo restore the
  state, equal bytes are a no-op, `persist = false` writes/sends nothing; the undo action addresses
  the track and plugin by `EditItemID` (no `flushPluginStateToValueTree` inside undo/redo; tree
  `state` + `programNum` are written, while layout/changed-param markers are a known limitation —
  the state chunk restores on reopen). `suspendProcessing` around get/setStateInformation;
  `PluginIdentity` extended with `index`/`missing`; `getMasterPlugins` /
  `insertMasterPlugin(desc, error)` (inserts before `rrsMonitorLimiter`, one undo + save) /
  `getMasterPluginState` / `setMasterPluginState`.
- **MixRecipeApply:** phase 1 is read-only (base64/cap, match by `(scope, vendor, name, ordinal)`,
  scan of known plugins); a missing plugin in the chain — required → error **before any mutation**,
  optional → warning + state skipped; a missing plugin itself is optional/required as before.
  Phase 2 inserts when absent (positional by `ordinal`; a slot occupied by another plugin → warning,
  no duplicate; a hole ordinal → clamped + warning), state is applied with `persist = false`. A
  repeated recipe is idempotent (instances do not grow, equal state is a no-op, a pure-external
  converging recipe does not save the project); master external plugins insert before the limiter.
  `Outcome`: `externalStates`, `warnings`.
- **CLI** (`src/main.cpp`): pre-scan for `--export-regions` / `--export-stems --region` when the
  scene names an external plugin that is missing or a second instance (same as `--apply-mix`);
  `--no-scenes`, `--verify`, `--plain-render` untouched. `--apply-mix` help says v1/v2.
- **Scenes / controller:** `RegionSceneGuard` and `RegionSceneController` go through the same
  capture/apply, carrying warnings/notice.
- **State of `~/concerts/concert-2026-12-12`:** the 8 scenes in `studio/mix/regions/1..8.json` are
  **still v1** (lazy migration, verified `"version": 1` in all eight) — the existing release render
  and scenes are untouched. «Dragonfly Hall Reverb» on the `Reverb` return enters a v2 scene only
  on an explicit `Store current mix as scene` / new capture.
- **Acceptance artifact (2026-12-16):** `dist/raw-radio-studio-0.1.3-macos-arm64.dmg`, **14 617 567 B**,
  mtime **2026-12-16 11:03:03**, sha256
  `d5313263cd0fe1dd7a1111ffae4c51373ea500bbb93b591d3143cf88bc8025cc`; installed into
  `/Applications/raw-radio-studio.app` (version **0.1.3**, binary sha256
  `e58b700fd7825c3e10ad894cf9189a4cd1dfa1cf264a51d7e809e9d99be588f0`); the previous installed
  build is kept in `$TMPDIR/raw-radio-studio-rollback/`. **Installed — awaiting owner acceptance**
  [файл + отчёт].

**Known limitations (verified in the code, not fixed):**
- a **structural** scene insert (a new plugin) still saves the project even at `persist = false`;
  structural inserts are not rolled back by the RAII snapshot;
- undo/redo restores the state chunk but **not** layout/changed-param markers;
- some VSTs return non-stable state bytes → extra undo/change entries (a post-apply baseline
  suppresses them);
- scene size grows by the base64 state (up to 2 MiB per plugin per scene);
- no GUI for the external master chain (FR-MM-8); the brickwall limiter and −13.5 LUFS are a
  separate package; clip plugin instances (§5.4n) and the unified FX window (C3, §5.4o) are
  delivered.

**Review follow-ups (recorded, not fixed):** duplicated `earlierSameIdentity` logic in
`MixRecipeApply` vs `main.cpp`; `RegionSceneController` notice can be overwritten; no tests for
mixed explicit/implicit ordinals and `toJson` round-trip v2 with explicit ordinal 0;
`RegionExport` warnings default; all documented here.

**Tests (existing binaries, no new CTest):** unit — `mix recipe: v2 parses external state and
refuses it in v1`, `mix recipe: toJson writes version 2 only for external state or ordinal`,
`mix recipe: a master external plugin needs the scan`, `mix recipe: plugin state base64 cap,
canonical padding and invalids`; integration — `mix recipe v2: external plugin state is captured,
applied, undone and reopened`, `mix recipe v2: external state on a bus return and the master;
missing plugin policy`, `mix scenes v2: external state survives scenes, v1 ignores it, render
restores base and raw/ is untouched`, `mix recipe v2: external chain ordinal idempotency converges
under shifts, reorder, deletion, holes`, `mix recipe v2: hand-built ordinal rules and missing
plugin in the chain`, `mix recipe v2: capture omits oversized state and skips empty vendor
entries`, `mix recipe v2: undo writes tree state, master state errors and transient silence`
[файл: `grep TEST_CASE tests/test_studio.cpp tests/test_integration.cpp`].

### 5.4n Clip plugin instances — external VST and built-in effects — C2 of package (a), part 2 of 3 **delivered** (2026-12-16)

> **Commits** `4cad291` (feat), `189fded`, `5f0e029` (review fixes), `a70936e` (GCC test-helper fix),
> `f413652` (test UAF fix); merge `b6ed2b8` in `main`. **Review:** `approve with comments` on
> `5f0e029`, `approve` on `f413652`. **Gate 2:** Release **12/12** (306.0 s) and ASan **12/12**
> (346.1 s) on the 105 box (sha256 markers verified). **Local:** unit **186 passed / 27 431
> assertions**, fast-set 3/3, integration `clip plugins*` 7/7 (575 assertions),
> `grep -c add_test CMakeLists.txt` = 12, `ui_ascii` clean [прогон]. **CI (optional, recommended):**
> `workflow_dispatch` on `main` was started (run `49796371892`) — its status is **not recorded**
> here; verify before acceptance [отчёт]. No new spec requirement IDs; `STUDIO_SPEC.md` **1.14.8** is
> a delivery note. Owner queue item «Внешние плагины как встроенные», package (a) part 2 — **C3
> (unified FX window)** was delivered later (§5.4o); the brickwall limiter / −13.5 LUFS is a
> separate package.

- **Instances (Tracktion 3.5):** hosted VST and studio built-ins (`rrs::builtin::effects()`:
  `reverb`, `delay`, `chorus`, `phaser`, `eq`, `compressor`, `lowpass`, `pitchshift`) live on the
  **clip's own** `AudioClipBase::pluginList` (`<PLUGIN>` children inside `<AUDIOCLIP>`), limit
  `maxPluginsOnClip = 5` total (built-in + external together). Only `AudioClipBase` clips
  (wave/audio) can host them; a MIDI clip has no plugin list. Native track `<EFFECTS>/<EFFECT>` are
  untouched.
- **Addressing:** `clipId = clip->itemID.toString()` (`<AUDIOCLIP id="…">`) — stable across
  save/reopen/move/trim; split/duplicate/recreate gives a new id; moving the clip to another track
  changes `(trackIndex, clipId)` → a recipe/scene entry becomes a «missing clip».
- **Engine workaround:** `AudioClipBase::setParent()` resets the clip PluginList's `ownerTrack` to
  `nullptr` (on load/move), and the engine then treats the list as the MASTER list (limit
  `maxNumMasterPlugins = 4` instead of `maxPluginsOnClip = 5`). Right before insertion (after every
  validation/limit refusal) the code calls `list->setTrackAndClip(track, clip)`; the owner track is
  not persisted — `setParent()` resets it again.
- **Session API** (`src/studio/Session.h/.cpp`; message thread; one undo transaction per structural
  action; `persist = false` skips save + change message; equal bytes/values are a no-op;
  `suspendProcessing` around state calls): `getClipId`, `findClipIndexById`, `getClipPlugins`,
  `insertClipPlugin`, `insertClipPluginAtExternalOrdinal`, `removeClipPlugin`,
  `getClipPluginState` / `setClipPluginState` (undo addressed by clip + plugin `EditItemID`;
  `state` + `programNum` written without `flushPluginStateToValueTree`; layout/changed-param markers
  are a known limitation), `showClipPluginEditor` (separate window); built-ins on the clip:
  `getClipBuiltinPlugins`, `insertClipBuiltinPlugin`, `removeClipBuiltinPlugin`,
  `getClipBuiltinPluginParameters`, `setClipBuiltinPluginParameter` +
  `beginClipBuiltinPluginParameterGesture` / `endClipBuiltinPluginParameterGesture` (undo addressed
  by clip + plugin `EditItemID` + `paramID`; one drag = one undo + one save); `getClipPluginListSize`
  (true engine count, including non-catalog nodes). Indexing: `pluginIndex` is the index among the
  clip's external plugins, `builtinIndex` among its built-ins; a 6th plugin is refused with a clear
  error (`maxPluginsOnClip`).
- **MixRecipe v2 `clipPlugins[]`** (`src/studio/MixRecipe.h`): entries `{ trackIndex (1-based),
  clipId }` + either built-in (`builtin` id + `params`) or external (`vendor` + `name`, optional
  `optional` (default false), `ordinal` (int ≥ 0, default 0), `state` (non-empty canonical base64,
  decoded cap **2 MiB**)). Mutual exclusion: `builtin` ↔ `vendor`/`name`/`ordinal`/`state`; `params`
  only built-in; unknown key is an error. `clipPlugins` is **v2 only** — a `version: 1` document
  refuses the array (and `ordinal`/`state`); the writer emits version 2 when `clipPlugins` exists.
  Per-clip duplicate rules: an explicit `ordinal` is unique per `(trackIndex, clipId, ordinal)`; an
  implicit one is unique per `(trackIndex, clipId, vendor, name)`; implicit ordinals are assigned
  sequentially per clip in recipe order, skipping explicitly used slots. `needsPluginScan` accounts
  external `clipPlugins` (built-in-only never scans). `toJson` normalises implicit ordinals before
  serialising and writes `optional: true` for built-ins too (a v2 master built-in `optional`
  round-trips as v2).
- **Capture** (`Session::captureMixStateAsRecipeJson`): deterministic `clipPlugins[]` over
  `AudioClipBase` clips (track → clips by timeline start → built-ins → externals); built-ins carry
  live params and `optional: true`; externals carry `optional: true`, `ordinal`, `state` (live
  `getStateInformation`, ValueTree fallback); warnings (state > 2 MiB, empty vendor/name, state read
  failure) carry context `track N clip "<clipId>"`; `error` stays empty on success.
- **MixRecipeApply:** phase 1 is read-only — validates `clipPlugins` (base64/cap/canonical, built-in
  id + params, duplicates), a missing clip (required → error before any mutation; optional → warning
  + skip even when stored params/state are stale), a missing plugin in the chain / known list, and
  simulates the exact phase-2 insert count against the **actual** `getClipPluginListSize`: required
  inserts that do not fit the limit fail before any mutation; optional inserts beyond the limit get
  a warning (`is at the plugin limit (5); optional plugin skipped`) and `capacitySkip` (required
  entries win slots first), with a phase-2 runtime guard. Phase 2 inserts built-ins / updates params
  with `persist = false` (equal values skipped) and inserts externals positionally with the C1
  convergence rules (shift/hole/occupied/second instance, JSON order; state applied to the actual
  index); a converging clip-only/external recipe does not save the project; `Outcome.plugins` /
  `externalStates` / `warnings` report it. Structural inserts (a new plugin) still save the project
  even at `persist = false` (known C1 limitation).
- **Scenes / CLI:** `RegionSceneGuard`, `RegionSceneController` (live scenes), `--export-regions` and
  `--export-stems --region` go through the same capture/apply — clip plugins are applied and rolled
  back (the snapshot includes `clipPlugins[]`; structural additions remain unrolled-back). The
  `main.cpp` scene pre-scan covers external `clipPlugins` through the shared predicate in
  `MixRecipe.h` (`externalScopeNeedsInsert` — missing / second instance / positional insert); a
  missing or MIDI clip is skipped by the scan (and by apply).
- **Tests (existing binaries, no new CTest):** unit —
  `mix recipe v2: clipPlugins schema, duplicates, writer rule and scan need`,
  `mix recipe v2: clipPlugins writer normalises implicit ordinals and scan predicate` (the built-in
  `optional: true` master round-trip is covered in the clipPlugins tests); integration —
  `clip plugins: built-in insert, span render, gesture/undo, persist=false and the 5-plugin cap`,
  `clip plugins v2: external state, span render, convergence, missing plugin/clip and v1`,
  `clip plugins in scenes: region guard restores base, live scenes carry clipPlugins, raw untouched`,
  `clip plugins: optional capture targets, undo/redo, move/trim, missing-clip scene and MIDI clip`,
  `clip plugins: capture guards context, builtin insert apply and phase-1 clip limit`,
  `clip plugins: captured optional scene on a full replaced clip applies states and switches`,
  `clip plugins: a non-catalog plugin counts toward the clip capacity`
  [файл: `grep TEST_CASE tests/test_studio.cpp tests/test_integration.cpp`]. The 7 integration cases
  were run filtered: 7/7, 575 assertions [прогон].
- **State of `~/concerts/concert-2026-12-12`:** all 8 region scenes in
  `studio/mix/regions/1..8.json` are still **v1** (no `clipPlugins`, not rewritten by C2); the
  release render in `studio/Renders/release/` is untouched; the concert has no clip plugin instances
  (11 `<AUDIOCLIP>` blocks in `studio/session.tracktionedit`, 0 with `<PLUGIN>`) [файл].
- **Acceptance artifact (2026-12-16):** `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` —
  **14 477 612 B**, mtime **2026-12-16 15:28:53**, sha256
  `fc63626262dd17d8598d0c0dadd30b81e7a033f25cace8bf26a8c5f327d571ca`; installed into
  `/Applications/raw-radio-studio.app` (version **0.1.3**, binary sha256
  `9a42d7eaae4ca13788eb3f0331f0ebb442fb1c7737fcb4272a648e79a95fd2e6`); the previous installed build
  is kept in `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261216T122905Z/`.
  **Installed — awaiting owner acceptance** [файл + отчёт]. Manual checklist —
  [`MANUAL_TEST_C1_C2.md`](MANUAL_TEST_C1_C2.md).

**Known limitations (verified in the code, not fixed):**
- a **structural** scene insert (a new plugin) still saves the project even at `persist = false`, and
  structural inserts are not rolled back by the RAII snapshot (C1 limitation also applies to clips);
- edits made in the native plugin editor are not through undo (documented in C3, §5.4o);
- `showClipPluginEditor` had no headless test in C2; C3 integration covers it through the editor
  slot (`fx editor slot: separate window, Embed, close and clip plugins`);
- clip plugin state in a scene grows by the base64 state (up to 2 MiB per plugin per scene);
- clip plugins exist only in `AudioClipBase` (not MIDI clips); split/duplicate/recreate changes
  `clipId` and a cross-track move changes the address → «missing clip» (captured entries are
  `optional: true`, so this is a warning and a skip, not a dead recipe);
- clip-plugin GUI is delivered with C3 (§5.4o); no GUI for the external master chain
  (FR-MM-8); the brickwall limiter and −13.5 LUFS are a separate package; C1 review minors remain.

**Review follow-ups (recorded, not fixed):** capacity-skip and non-contiguous ordinal gap recipes
exist only as hand-written recipe tests; apply warnings from `MixRecipeApply` do not reach the
live-scene UI (`RegionSceneController`); the phase-2 runtime-guard wording has no «maximum»;
duplicated logic in `planPlugin`; all documented here.

### 5.4o Unified FX window (Track/Clip, embedded plugin editor, built-in picker) — C3 of package (a), part 3 of 3 **delivered** (2026-12-16)

> **Commits** `60bf875` (feat), `0917fb7` (review fixes), merge `160867c` in `main`. **Review:**
> `changes requested` on `60bf875` — blockers: title-row overlap in `FxPanel` and `removeCueMix`
> without releasing the embedded editor; then `approve with comments` on `0917fb7`. **Gate 2:**
> Release **12/12** (307.90 s) and ASan **12/12** (347.06 s) on the 105 box (sha256 markers
> verified; headless integration without X passed). **Local:** unit **193 passed / 27 641
> assertions**, fast-set 3/3, integration `fx editor slot*` / `fx window*` 6/6 (162 assertions),
> regression `inserted hosted plugin*` / `plugin presets*` / `mix recipe*` / `clip plugins*`
> 23/23 (1295), `grep -c add_test CMakeLists.txt` = 12, `ui_ascii` OK [прогон]. **CI (optional,
> recommended):** run `49848620280` — **completed / success**; jobs:
> `build + package (ubuntu-24.04)` completed/success, `build + package (macos-latest)`
> completed/success, `asan (linux)` completed/success (`publish GitHub Release` skipped) [gh].
> No new spec requirement IDs; `STUDIO_SPEC.md` **1.14.9** is a delivery note.
> Owner decisions (closed): source always Track on open; `Embed` is mandatory (returns the editor
> from the separate window into the FX window); FX window **size** persists between launches (width
> and height only, position never stored — window centred) via the existing `MainComponent`
> `PropertiesFile` (`ui.fxWindowWidth` / `ui.fxWindowHeight`, clamp 840×560 … overlay area, default
> 1000×640); plugin insert is an embedded modal picker in the FX window (`PluginBrowser`
> unchanged). UX spec — [`UX_FX_WINDOW.md`](UX_FX_WINDOW.md) (status updated; §1.4.1 fixed-editor
> centring corrected to match §5 and the code).

- **`src/ui/FxWindowModel.h` (new, pure):** window geometry (default 1000×640, min 840×560, clamp
  to overlay `reduced(20)`, size keys, garbage/missing → default), clip label `M:SS.s-M:SS.s` (with
  MIDI suffix), chain model (built-ins first, then hosted; badges `Built-in` / `VST` / `AU` / `LV2`
  / `Missing`), `EditorKey {source,trackIndex,clipId,kind,index,typeId}`, right-hand panel state
  machine, action enablement/limit/picker rules, editor host layout (fixed-size editor centred
  horizontally at the top with scroll; resizable editor fills the viewport within its constrainer),
  title-row layout (left title area + fixed right control strip), ASCII UI strings.
- **`src/ui/FxPanel.{h,cpp}` rewritten:** title `FX - TRK n name` + `Track | Clip` chips + `clipBox`
  (audio clips of the track only; MIDI rows disabled; name + time; `clipId` inside) + `N/5` counter
  for a clip; left column 260 px / rows 24 px (chain of the selected source, ordinal, badges,
  missing, selection); right zone: built-in sliders + guidance (track/clip gesture API — drag = one
  undo + save), editor host (`Viewport` → container → `AudioProcessorEditor` child, 1 px frame /
  8 px inset; fixed centred at the top with scroll / resizable inside its constrainer), separate
  window state (`Bring to front` / `Embed`), no-editor card, error + `Retry`, missing (Remove
  available, no editor), empty chain, no audio clips; bottom row: `builtinBox`, `Add built-in`,
  `Add plugin...`, `Remove`, `Close`, status; embedded modal picker (search, `Scan`, known effects
  from `PluginHost`, `Insert` / `Cancel`, double-click, `Esc`, scrim; target captured at open;
  closes on track/clip/source change or clip disappearance); clip limit 5 (`getClipPluginListSize`,
  `5/5`, Add disabled + tooltip); busy scrim/blocker during an offline render (`editlock`, panel
  `fx`, focus moved to the blocker); resize 6 px edge / 12 px corner; `Esc` only in chrome/picker,
  not inside the native editor; hints `Native editor - changes are saved with the project and are
  not undoable.` for VST and `Effects on this clip apply only while it plays (max 5 plugins).` for
  a clip; 200 ms poll of the separate-window state / clip disappearance; status `Undo: Cmd/Ctrl+Z`.
- **`src/studio/Session.{h,cpp}`:** editor-slot API — `acquireTrackPluginEditor` /
  `acquireClipPluginEditor` (a `juce::Component*`, owned by the slot's
  `unique_ptr<te::Plugin::EditorComponent>`, destroy-before-create, one editor per instance,
  `nullptr` + empty error = no in-window editor, error for missing / separate window already open /
  exception), `releaseTrackPluginEditor` / `releaseClipPluginEditor`,
  `isTrackPluginEditorWindowOpen` / `isClipPluginEditorWindowOpen`,
  `closeTrackPluginEditorWindow` / `closeClipPluginEditorWindow`,
  `bringTrackPluginEditorWindowToFront` / `bringClipPluginEditorWindowToFront`,
  `hasEmbeddedPluginEditor`, `isAudioClip`. `show*PluginEditor` first releases the embedded editor
  and returns false without creating/showing a window (including missing). The editor is released on
  removal/undo/redo/close/open/deleteClip/loop/stretch/remapConcertClipsToCanonical/removeTrack/
  removeInstrument/removeCueMix/`~Session` (including `releaseEmbeddedEditorIfOwnedByClip`).
  `insertPlugin` / `removePlugin` open their own undo transaction (insert before
  `ensureTrackGainStagePlugins`, via `insertPluginInternal`); `PluginIdentity::format` added;
  `bring*ToFront` does `setMinimised(false)` + `setVisible(true)` + `toFront(true)` without
  creating a window.
- **`src/ui/MainComponent.{h,cpp}`:** `FxPanel{session, pluginHost}`, size persistence via
  `PropertiesFile` (`applyLoadedUiState` / `persistUiState` / final resize), clamp + centring in
  `layoutFxPanel` / `resized`, `setLocked(busy)` before `setEnabled(!busy)`, `resetForOpen` = always
  Track, follows `selectTrack` / `selectClip`, hidden on session change/close, `keyPressed` does not
  intercept keys while focus is inside the embedded editor.
- **`src/studio/AudioEngine.{h,cpp}`:** `StudioUIBehaviour(bool headless)`; `AudioEngine(false)`
  (tests/headless) uses `HeadlessPluginWindow` (plain `Component`, no `DocumentWindow`/peer/display,
  same editor ownership lifecycle); `AudioEngine(true)` (the app) keeps the previous
  `PluginEditorWindow`.
- **Tests (existing binaries, no new CTest):** unit —
  `fx window: saved size sanitation and overlay clamp`,
  `fx window: clip formatting and chain model`,
  `fx window: action rules, picker titles and state machine`,
  `fx window: editor key covers source/track/clip/kind/index/type`,
  `fx window: editor host layout (fixed vs resizable)`,
  `fx window: title row reserves the control strip on the right (no overlap)`,
  `fx window: missing plugin releases the editor attempt; picker target is captured`;
  integration —
  `fx editor slot: acquire/release, destroy-before-create, one editor per instance`,
  `fx editor slot: separate window, Embed, close and clip plugins`,
  `fx editor slot: removal, undo, clip delete, error and close paths`,
  `fx window: size persists in a PropertiesFile and clamps on load`,
  `fx editor slot: removeCueMix destroys a cue-return editor before the track`,
  `fx editor slot: a missing plugin becomes available under the same key`
  [файл: `grep TEST_CASE tests/test_studio.cpp tests/test_integration.cpp`]; the 6 integration
  cases run 6/6 / 162 assertions [прогон].
- **State of `~/concerts/concert-2026-12-12`:** untouched by C3 — all 8 scenes remain **v1**, no
  `clipPlugins`, release render untouched; GUI/FX-window layout is application state only
  (`ui.fxWindowWidth`/`Height` in the app settings file), not written into the concert.
- **Acceptance artifact (2026-12-16):** `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` —
  **14 514 040 B**, mtime **2026-12-16 19:44:41**, sha256
  `a8588d7a6fd9555c2e0f0b29be0e54eb73ae3a3c2a474648c1800bdd65dd9a16`; installed into
  `/Applications/raw-radio-studio.app` (version **0.1.3**, binary sha256
  `81ac57060004ef7807b12f097920ae6c34ae71b2c11bc0c3a105a2bf613732e1`, built from code `160867c`;
  the app was not launched after installation); the previous installed build is kept in
  `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261216T164449Z/`.
  **Installed — awaiting owner acceptance** [файл + отчёт]. Manual checklist —
  [`MANUAL_TEST_C3.md`](MANUAL_TEST_C3.md).

**Known limitations (verified in the code / documented, not fixed):**
- GUI visual/feel (real VST/AU/LV2 editors, picker UI, focus/blocker, scroll/constrainer, resize) is
  **not covered by automated tests** — manual acceptance against `UX_FX_WINDOW.md` §5 (22 criteria);
- the real `PluginEditorWindow` (close button, moved/resized) is not integration-covered — the
  tests go through `HeadlessPluginWindow`;
- undo/redo releases **any** embedded editor unconditionally (it is recreated on the next refresh);
- `missing → available` in `FxPanel` appears on the nearest refresh (the 200 ms timer does not poll
  the missing flag);
- `removeCueMix` releases the embedded editor unconditionally;
- `insertPluginInternal` calls `ensureTrackGainStagePlugins` for every track (foreign lazy taps
  could join the transaction — low risk);
- `pickerTargetError` checks `trackIndex`, not track identity (exotic);
- title tiny-row (narrow window) truncates the title to zero width;
- C1/C2 review minors remain; the brickwall limiter / −13.5 LUFS is a separate package/decision.

### 5.4p Final release of `concert-2026-12-12` — 30 songs, new bands (ВОЛЕРУМ, BLOOD DEALERS), rounds and tool findings **delivered** (2026-12-18)

> **Status:** mix/release delivery, **no requirement IDs added** (`STUDIO_SPEC.md` remains 1.14.9;
> new FR IDs would need a separate spec package). Owner accepted the sound and asked for
> publication; **release is ready to publish**. Details on disk:
> `~/concerts/concert-2026-12-12/studio/mix-work/DECISIONS.md`,
> `studio/mix-work/new-bands/{DECISIONS.md,ANALYSIS.md,measurements/,recipes/,logs/}`
> [файл]. Next stage / bugs: [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md); practical guide:
> [`MIXING_GUIDE.md`](MIXING_GUIDE.md) §11.1; operator snapshot: `HANDOFF_MIX_MASTERING.md` §6.6/§7.

- **Final common release** `~/concerts/concert-2026-12-12/studio/Renders/release/` — four groups:
  **NIDAVELLIR 01–03**, **Aftershock 04–08** (formerly «Группа 1 / Aftershock»; Doob mix = round10,
  accepted), **ВОЛЕРУМ 09–18**, **BLOOD DEALERS 19–30**: **30 WAV 24-bit/48 kHz stereo** + **30
  `.report.json`** + **`mp3/` (30 × MP3 320 kbps CBR 48 kHz stereo, ID3v2.3)** + **`checksums.txt`**
  (**60 lines, `shasum -a 256 -c` → 60/60 OK**). Files `NN_121226_Doob_<Band>_-_<Title>.wav`
  (Doob titles: `Morning`, `Stardust and Nothing More`, …, `Army of Darkness`; new groups `песня
  1..N`); 30 regions in live notes/session/templates, **38 markers total = 30 regions + 8 points**
  (solo×3, cut start/end) [файл].
- **Measured result (first time the −13.5 LUFS / TP −1.0 target is reached):** all 30 reports
  **integrated LUFS −13.50** (report −13.503…−13.496; ffmpeg ±0.01), WAV TP **≤ −1.0 dBTP** (report
  range −1.03…−3.78), MP3 TP **−1.0…−3.6 dBTP** (songs 20/22/24 exactly −1.0); `flat = 0`; LRA —
  Doob 2.4–6.4 LU, ВОЛЕРУМ 2.3–7.9, BLOOD DEALERS 3.3–7.0; L/R balance within ±0.7 dB (new groups
  −0.21…+0.56). Master chain in all 30 reports: **`Compressor` (builtin) + `AUPeakLimiter`
  (Apple)** [файл: release reports + measurements]. This was reached with external
  `AUPeakLimiter` **Pre-Gain** in the scenes plus the master compressor (the engine true-peak
  hold-back alone was not enough).
- **ВОЛЕРУМ (09–18, 10 songs):** only the stereo pair `aux_l/aux_r` is used (channels 1–8/11 are
  noise/silence); R is louder than L by 3–5 dB → **per-song balance correction**; `aux_l` pan −1 /
  `aux_r` pan +1, gain −6.0206 dB (linear pan law unity). Round 2: external **`AUNBandEQ`** on the
  aux tracks (base neutral, state per scene) — **+2.5 dB @ 2.5 kHz** (BW 1.0) and **−1.5 dB @ 350 Hz**
  (BW 0.9) presence; limiter Pre-Gain **+12 dB** (marker 17 = global 17 / `песня 3` **+13 dB**).
  **Song 9 cut:** removed interval **446792..902093 frames** from region start (9.308–18.794 s,
  10 ms equal-power crossfade, 480 frames): 364.6097 → **355.124270833 s**; report `durationSeconds`,
  `measured` (`−13.501133 / TP −1.636884 / SP −3.466105`) and `edits` updated; region bounds
  preserved [файл: `studio/mix/regions/23.json`, report 17].
- **BLOOD DEALERS (19–30, 12 songs):** `aux_l/aux_r` are a stereo mix **without coherent close-mic
  drums** (measured in `ANALYSIS.md`: correlation/R²/coherence) → added recorded **drums 1–5**:
  `AUHipass` 35/100/70/400 Hz, builtin EQ cuts, compressor 2:1 (hat without compressor), pan
  `tom1` −0.3 / `tom2` +0.3 / `hat` +0.2; round 2: **aux −1.5 dB** relative to drums
  (`aux_l −7.5206`, `aux_r` = round1 per-song −1.5) + external **`AUNBandEQ` −1.5 dB @ 2.5 kHz**
  (BW 1.0); limiter Pre-Gain per scene: markers 27/28/30/32 **+7**, marker 31 **+8**, others **+6**;
  per-song aux balance correction. Raw hard clipping (aux_r, dro/tom1/tom2, hat) is irreversible —
  only cuts/attenuation, no boosts (see `ANALYSIS.md`).
- **Rounds and artifacts:** Doob rounds 1–10 in `studio/mix-work/{recipes,measurements,logs,DECISIONS.md}`
  (reverb/vocal/guitar/pan/timbre; scouting notes → `docs/MIXING_GUIDE.md`); new groups work in
  `studio/mix-work/new-bands/{ANALYSIS.md,DECISIONS.md,recipes,measurements,logs,au-states,tools,live-backup}`:
  new-bands `recipes/final.json` = `round2.json` (sha256 `9e8ce9a3…`, 22 scenes, generator
  `gen_new_bands_r2.py` sha `5093dc09…`; round1 `f891626f…`), Doob `mix-work/recipes/final.json` =
  `round10.json` (sha256 `6e16e418…`), `mix-work/session.final.tracktionedit` = old Doob Edit
  (round10) kept. Backups before releases: `$TMPDIR/release-before-*` (round10, new-bands, r2,
  publish-meta).
- **Templates / live state / invariants:** `templates/session-clean.tracktionedit` +
  `notes-clean.json` = **38 markers** with new labels/bounds (sha256 `b3ab12e1…` / `bd5b87e3…`;
  `templates/SHA256SUMS.txt` 4/4 OK); old 14-marker templates kept as `*-doob14.*` (hashes
  `440572f8…` / `aded6fc7…`). Live `studio/session.tracktionedit` ==
  `new-bands/session.final.tracktionedit` (sha256 `39cf0408…`; 11 AUDIOCLIP, 38 MARKERCLIP, base +
  22 scenes markerIds 15–26,27–38, only external AUHipass/AUNBandEQ/AUPeakLimiter), `studio/notes.json`
  == `notes.final.json` (sha256 `f428ef51…`), `mix/regions/` = 22 audit JSONs; old Doob scenes Edit —
  in `new-bands/live-backup/` (10/10 OK) and old Doob audit `1..8.json` — in
  `new-bands/legacy-doob-audit-regions/`. Raw 14/14 sha OK; old `studio.bak-20261214/15/17`
  untouched; Doob WAV/report (16 files) byte-identical since round10; Doob MP3 retagged only
  (tags changed → sha changed), audio stream unchanged (decoded PCM / packet md5 equal) [файл +
  `new-bands/logs/`].
- **Labels, files, ID3 (publish metadata):** region labels `121226 Doob <Band> - <Title>`
  everywhere (live notes/session, clean templates, finals; Doob 1–8 bounds/labels unchanged);
  files `NN_121226_Doob_<Band>_-_<Title>`; all 30 MP3 retagged tag-only to **ID3v2.3**:
  `title` = song title (Doob part after `" - "` / new `песня N`), `artist` = NIDAVELLIR /
  Aftershock / ВОЛЕРУМ / BLOOD DEALERS, `album` = `121226 Doob`, `genre` = `Rock`, `date` =
  `2026-12-12`, `track` = 1..30; all 30 ffprobe OK (48 kHz / 2 ch / 320 kbps) [файл:
  `logs/106-all30-mp3-tags-verify.log`]. Checksums 60/60 OK after retag.
- **New findings / tool bugs (recorded, not fixed here; P0/P1 in [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md)):**
  headless reopen keeps external plugins as **missing/bypass** (workaround: fresh template
  `--apply-mix + --export` in one process, or scan; P1); `--verify` fails on a bus return track
  (`oneClipPerTrack`/tracks 12; P1); `remapConcertClipsToCanonical` collapses multi-clip (P1);
  clip-plugin `AUHipass` gave **+6 dB** (compensation workaround; not used in the final);
  `WavExport` appends a RIFF chunk to a non-empty WAV (do not render into a non-empty folder; P1);
  `Scenes follow regions` toggle is not persisted (P0-3); structural plugins/buses are global and
  scenes do not roll back structure (P1); the macOS VST3/AU editor draws outside the Viewport
  (native NSView; P0-1); draggable/resizable windows, per-scene plugins, settings copy and bypass
  per-plugin/track/global are specced in `PLAN_STUDIO_LEVEL.md` (P0–P2). C1/C2 minors remain.

### 5.4q P0 package — FX editor fit-or-hide, draggable/resizable overlay windows, persisted «Scenes follow regions» — delivered (2026-12-18)

> **Commits** `ce31589` (feat), `2827807` (review fixes), merge `c877ab9` in `main`. **Review:**
> `changes requested` → `approve with comments` on `2827807`. **Gate 2:** Release **12/12** and
> ASan **12/12** on the 105 box. **Local:** fast-set 3/3, unit **198**, `grep -c add_test
> CMakeLists.txt` = 12, `ui_ascii` OK [прогон]. **CI:** run `50287023067` — at check time
> `status: queued`, conclusion empty; jobs: `build + package (ubuntu-24.04)` completed/success,
> `build + package (macos-latest)` queued, `asan (linux)` in_progress — **not finished yet**;
> verify later [gh]. No new spec requirement IDs (P0 plan — `PLAN_STUDIO_LEVEL.md` §1; spec stays
> 1.14.9). Manual checklist — [`MANUAL_TEST_FX_WINDOWS.md`](MANUAL_TEST_FX_WINDOWS.md); next stage —
> P0.5 i18n EN/RU (`PLAN_STUDIO_LEVEL.md` §1.5), then P1.

- **P0-1 — FX editor fit-or-hide:** `fxwin::layoutEditorHost` returns `fit` (fixed editor fits
  only when `w + 2*inset <= viewportWidth` and `h + 2*inset <= viewportHeight`; resizable fits when
  its constrainer minimum fits inside the viewport), `fxwin::presentEditorHost` decides
  `editorVisible` / `showFitCard`; the editor container never exceeds the viewport (no native editor
  scroll — VST3/AU `NSView` is not clipped by a JUCE `Viewport`). When `!fit` the embedded editor is
  hidden (`setVisible(false)`, slot keeps ownership) and the card shows **`Editor WxH does not fit`**
  / **`Enlarge the FX window or use Open in window.`**; `Open in window` stays available; enlarging
  the FX window returns the same editor without recreating it. A self-resizing resizable editor is
  rechecked with `fxwin::editorBoundsFitViewport` (grows too large → hidden/card; returns →
  visible); resizing the FX/main window hides the foreign view immediately before the fit
  recompute.
- **P0-2 — draggable/resizable FX and Markup windows:** new pure `src/ui/OverlayWindowGeometry.h`
  (geometry `{x,y,w,h}`, overlay clamp to `bounds.reduced(20)`, hit-test edges 6 px / corner 12 px,
  header drag with 3 px threshold, `resizeBy` with the opposite edge anchored for left/top resize,
  app-settings keys `ui.fxWindowX` / `ui.fxWindowY` / `ui.fxWindowWidth` / `ui.fxWindowHeight` and
  `ui.markupWindowX` / `ui.markupWindowY` / `ui.markupWindowWidth` / `ui.markupWindowHeight`);
  old files without `X`/`Y` centre on load; a temporarily smaller main window clamps the displayed
  bounds without compressing the saved preferred size; `Esc` during drag/resize cancels the gesture
  and restores the full previous geometry (position + size). Markup default 560×420, min 420×280;
  FX default 1000×640, min 840×560. Geometry is written to the app `PropertiesFile` on gesture end
  (`persistFxWindowGeometry` / `persistMarkupWindowGeometry`), never into `.tracktionedit`.
  `PluginBrowser`/`RoutingPanel` are **not** touched (P3).
- **P0-3 — persisted «Scenes follow regions»:** app setting `ui.scenesFollowRegions` (default off;
  `1`/`true` case-insensitive = ON, anything else = OFF), never in the project. Restore ON
  (`setSceneModeEnabled(true, error, /*applyActiveRegionScene*/ true)`) captures BASE and applies
  the active region's scene (or leaves BASE when the region has no scene; in a gap
  `activeRegionId == 0` and the next `tick()` switches when entering a region) with
  **`persist = false`**; a manual toggle keeps the old behaviour (captures BASE, changes nothing in
  the current mix); a restore while a render owns the Edit is deferred to the first safe `tick()`;
  a new Edit while enabled follows the same rule in `syncSession()`. A failed capture/apply returns
  false, leaves the mode OFF, synchronises the stored preference with the actual mode (checkbox and
  file agree) and reports **one** notice (no per-tick retry spam).
- **Tests:** unit (new) —
  `fx window: editor host reports fit and hides a too-large editor`,
  `overlay geometry: clamp keeps a window inside a shrinking area`,
  `overlay geometry: header drag moves and edge resize respects the minimum size`,
  `overlay geometry: missing or garbage keys fall back to the default centre`,
  `region scenes: the follow-regions setting defaults off and tolerates garbage` (unit total 198);
  integration (new) —
  `region scenes: enabling keeps the mix, restoring applies the active region scene`,
  `region scenes: restore in a gap keeps the base and switches when entering a region`,
  `region scenes: a new edit while enabled restores the active scene and defers while busy`,
  `region scenes: an invalid scene fails once and leaves the mode off on restore`
  [файл: `grep TEST_CASE tests/test_studio.cpp tests/test_integration.cpp`].
- **State of `~/concerts/concert-2026-12-12`:** untouched by P0 — only app settings/strings changed;
  scenes, recipes, renders and `raw/` are not modified (restore applies scenes with `persist=false`).
- **Residual review minors (follow-up, not fixed):** unconditional hide/show on self-resize (a
  redundant hide/show frame is possible), edge click without a real drag, `switchToRegion` retry.
  PluginBrowser/Routing drag/resize — P3; i18n EN/RU — P0.5; data v3/structural scenes — P1
  (`PLAN_STUDIO_LEVEL.md`).

### 5.4r P0.5 package — UI localization EN/RU (catalogue `TextKey`, `ui.language`, full UI migration) — delivered (2026-12-18)

> **Commits** `9a3dea4` (feat), `5716431` (tests), merge `c8c35b7` in `main`. **Review:**
> `approve with comments` on `5716431`. **Gate 2:** Release **12/12** and ASan **12/12** on the 105
> box. **Local:** fast-set 3/3, unit **204 / 77 026 assertions**, integration
> `ui language: the setting round-trips through a PropertiesFile and never touches the edit or
> recipe` + **33/33** targeted, `grep -c add_test CMakeLists.txt` = **12** (no new CTest),
> `python3 tools/check_ui_ascii.py src --i18n` → `ui-ascii: OK (src)` / `ui-i18n: OK (src)`
> [прогон]. **CI:** run `50312197689` — **completed / cancelled**: `build + package (ubuntu-24.04)`
> success, `asan (linux)` success, `build + package (macos-latest)` cancelled, `publish GitHub
> Release` cancelled (зафиксировано позже, после мержа P0.5) [gh]. No new spec requirement IDs;
> spec bumped **1.15.0** (delivery note + i18n rule). Manual checklist —
> [`MANUAL_TEST_I18N.md`](MANUAL_TEST_I18N.md). **Status:** installed into
> `/Applications/raw-radio-studio.app` (2026-12-18 17:11; dmg `dist/raw-radio-studio-0.1.3-macos-arm64.dmg`
> **14 562 061 B**, sha256 `0ce79e078da9cda7f852958270565ed7376ad6b7a02a2ebdfa393e63538862ee`,
> binary sha256 `2db27b2808bf48403ec33d67e0c1592e372b3a6557b080454d27dae1f5246c00`; rollback before
> install — `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261218T141128Z/`,
> binary `c19bf2d5…` = P0 build) — **installed, awaiting owner acceptance** (app not run after
> install) [файл].

- **Language model (`src/ui/UiLanguage.h`, pure header):** `UiLanguage { En, Ru }`,
  `LanguageSetting { System, En, Ru }`; app setting key `ui.language` (`system|en|ru`, default
  `system`), `parseLanguageSetting` is lenient (empty/garbage → `System`);
  `resolveLanguage(setting, systemTag)` — explicit choice wins; `System` + `ru*` (`ru`, `ru-RU`,
  `ru_RU`, case-insensitive) → `Ru`, anything else → `En`; process-wide atomic
  `currentLanguage()`/`setCurrentLanguage()` default **En** (library/tests stay English unless the
  GUI startup resolves the setting). OS locale is read only on GUI start
  (`MainComponent::loadStartupLanguageSetting()`); pre-resolve happens in the delegating
  constructor before any UI member is constructed; `loadSettings()` re-reads the key and applies
  it. Everything lives in the **app** `PropertiesFile` — `ui.language` never goes into
  `.tracktionedit`, scenes or recipes.
- **Catalogue (`src/ui/UiText.{h,cpp}`, `src/ui/UiTranslationsRu.cpp`):** compile-time
  `enum class TextKey` + macro `RRS_UI_TEXT_KEYS` = **713 keys** (counted from `UiText.h` [файл]);
  `uiText(key, language)`, `tr(key)`, `tr(key, placeholders)`, `applyPlaceholders`; EN table is
  ASCII and equals the previous UI strings verbatim; RU table is UTF-8 in
  `src/ui/UiTranslationsRu.cpp` (ASCII + Cyrillic U+0400–U+04FF) — **the only allowlist** of
  `tools/check_ui_ascii.py`. Pluralisation is template-based («Клипов: {n}»). Tokens
  (`VST`/`AU`/`LV2`/`TRK`/`IN`/`FX`/`M`/`S`/`N`/`A`/`L`/`R`/`P`/`F`, `N/5`), units, formats,
  paths, plugin names, JSON/settings keys, logs and CLI are **not** translated. New `.cpp` is
  compiled into all three binaries (`CMakeLists.txt`: app, tests, headless helpers).
- **Settings UI (`MainComponent`):** Settings → **Язык** (`Language` in EN) ComboBox
  **`Системный` / `English` / `Русский`** (`Main_LanguageSystem`/`Main_LanguageEnglish`/
  `Main_LanguageRussian`, label `Main_LanguageLabel`); change writes only the app
  `PropertiesFile`, `persistUiState()` writes the key, and a prompt
  `Main_LanguageRestartPrompt` says the language changes after restart (no live switch).
- **Migration:** all user-facing GUI strings go through `tr()` — models/catalogues (`FxWindowModel`,
  `EffectGuidance` labels/hints, `MarkerListModel`, `RecordHudModel`, `RenameModel`,
  `RoutingListModel`, `InputMenu`, `MeterPanelSource`, `TrackSelectDialog`) and panels (`FxPanel`,
  `MarkerListPanel`, `MainComponent`, `InputsTracksPanel`, `PluginBrowser`, `RoutingPanel`,
  `MixerPanel`, `DevicePanel`, `PianoRollPanel`, `Timeline`, `MeterPanel`, `SidebarPanel`,
  `CompactMeters`, `InputMeter`, `ConcertRecordDialog`). **Engine errors (`src/studio`,
  `Session::getLastError()` etc.) remain EN in v1 — P0.5b (after P1-2)**; CLI/logs stay EN.
  **Update 2026-12-24:** P0.5b delivered (§5.4z11) — the engine stays canonical EN, the UI
  localises at the display boundary via `Engine_*`/`EngineStatusText`.
- **Tooling (`tools/check_ui_ascii.py`):** allowlist is exactly `ui/UiTranslationsRu.cpp`; new
  `--i18n` scan (same CTest, no new `add_test`) checks catalogue completeness, placeholder parity,
  duplicate keys and hard-coded literals.
- **Tests (new):** unit —
  `ui text: every key has non-empty EN and RU and matching placeholders`,
  `ui language: settings parse leniently and system resolves from the locale tag`,
  `ui text: current language defaults to English, switches and falls back to EN`,
  `ui text: RU strings stay within fixed-slot budgets` (chips 68 px, badges, buttons 168 px,
  status 22 px — measured with the brand font),
  `ui text: RU validation and notices are Cyrillic`,
  `ui text: brand fonts have Cyrillic glyphs for RU keys` (unit total **204 / 77 026 assertions**);
  integration —
  `ui language: the setting round-trips through a PropertiesFile and never touches the edit or
  recipe` (+ 33/33 targeted) [файл: `tests/test_studio.cpp`, `tests/test_integration.cpp`].
- **Known boundaries (updated 2026-12-24):** engine/validation messages from `src/studio` stay
  canonical EN; P0.5b (§5.4z11) localises them at the UI boundary in the RU UI (CLI/JSON/logs/
  undo names and uncovered reasons stay EN) — was «stay EN (P0.5b, after P1-2)»;
  live language switch without restart is not implemented (restart prompt);
  `PluginBrowser`/`Routing` drag/resize remains P3; no requirement IDs were added (spec 1.15.0
  delivery note).
- **Residual review minors (follow-up, not fixed — moved to HANDOFF §7.9):** EN string
  `Exporting stems` in `MarkerListPanel` became `Export stems` (needs a separate key
  `Marker_ExportingStemsTitle`); RU terminology of `Guide_Reverb_Mode`/hint (Freeze);
  `Inputs_GainsFormat` left EN; weak settings integration test (separate `PropertiesFile`, not the
  `MainComponent` path; extract a helper); duplicate `PropertiesFile`/constructor
  `LanguageSetting`; `applyPlaceholders` does sequential replacement (possible re-substitution);
  `check_ui_ascii` nits (`raw == ""` dead check, single-word allowlist, brace-init not caught,
  path allowlist by suffix).
- **State of `~/concerts/concert-2026-12-12`:** untouched by P0.5 — only UI strings and the app
  setting `ui.language` changed; old settings without the key behave as `system`.

### 5.4s P1 package — MixRecipe v3, exact per-scene plugin chains, bypass, multi-clip remap, plugin transfer — delivered (2026-12-18)

> **Commits** `864029c` (v3 schema), `f2f8a80` (exact scenes), `57b64dc` (bypass), `af4e2f8`
> (multi-clip/verify/WavExport/headless), `6b915e3` (P1-5 transfer + batch scenes), `d2bb7ea`,
> `df441ea`, `76cf77b` (review fixes), `24e326e` (relative sources informational), merge `e12d9f2`
> in `main`. **Review:** several `changes requested` rounds → **`approve`** on `24e326e` (no
> blockers/majors; minors — `HANDOFF_MIX_MASTERING.md` §7.10). **Gate 2:** Release **12/12**
> (`327.69 s`) and ASan **12/12** (`369.75 s`) on the 105 box (first run failed
> `open_project_verify` due to `noRelativeSources` → fixed by `24e326e`). **Local:** fast-set 3/3,
> unit **210 / 77 791 assertions**, targeted integration green, `grep -c add_test CMakeLists.txt`
> = **12**, `check_ui_ascii.py src --i18n` OK [прогон]. **CI:** run `50354049465` — at check time
> `status: queued`, conclusion empty; jobs: `build + package (ubuntu-24.04)` in_progress,
> `build + package (macos-latest)` queued, `asan (linux)` queued — **not finished yet**; verify
> later [gh]. Spec bumped **1.16.0** (delivery note, no new FR IDs). Manual checklist —
> [`MANUAL_TEST_P1.md`](MANUAL_TEST_P1.md). **Artifact:** P1 dmg/app build is **not recorded** yet
> (installed app is still the P0.5 build) — build/install status to be filled after packaging.
> **Next stage after P1:** merge the Doob + new-bands scenes in the live studio (owner), then
> P2/P3/P4; P0.5b (engine strings) after P1-2 is now unblocked.

- **MixRecipe v3 (`src/studio/MixRecipe.h`, `MixRecipeApply.cpp`):** `schemaVersion = 3` (parser
  accepts 1..3; v1/v2 stay strict — v3 fields are refused in `< 3`); new top-level `clipEdits[]`
  (`{ trackIndex, clipId, gainDb? [-60..+12], pan? [-1..+1], offsetSeconds? [>=0, finite],
  pitchSemitones? [-24..+24], optional? }`, addressed like `clipPlugins`, unknown key = error,
  missing clip: required = error before mutations, optional = warning + skip), `enabled` on every
  `PluginRef` (`plugins[]`, `buses[].plugins[]`, `masterPlugins[]`, `clipPlugins[]`, builtin and
  external; default `true`; in sparse mode absence = «do not touch», in exact mode absence =
  `enabled`), `pluginsExact` (top-level bool, v3 only, default `false`). Writer emits the minimal
  version — 3 only when v3 data exists; captures without v3 data stay byte-identical v1/v2. Sparse
  capture writes `enabled` only when `false`.
- **Exact structural scenes (P1-3):** `pluginsExact: true` = full snapshot of plugin chains (audio
  tracks, bus return tracks, master, clips): phase 1 read-only diff (identity `(ordinal, vendor,
  name)` with type fallback; insert/remove/update `params`/`state`/`enabled`; clip capacity 5
  enforced **after** removals; missing required = error before mutations, optional = warning),
  phase 2 removes extra plugins (releasing embedded editors), applies state/params/`enabled`,
  inserts missing positionally — no reorder; monitor limiter (`rrsMonitorLimiter`) and
  `LevelMeterPlugin` are never removed/recreated. `ScopedWriteSuppression` (RAII) suppresses
  project writes/change emissions for structural operations, so `persist=false` writes **no**
  `.tracktionedit`; explicit save after the scope is the only write when `persist=true`.
  `RegionSceneGuard`/`RegionSceneController` capture the base in `fullChains` (v3,
  `pluginsExact:true`) and rollback removes scene-added plugins / restores removed ones; live
  `Store current mix as scene` writes v3 snapshots; old v1/v2 scenes stay sparse (no removals,
  lazy migration); `mix` audit/export v3; scene orphans pruned on `removeMarker` (undo restores);
  Doob mic-FX and new-bands drums coexist in one Edit with a union base. Switch/apply is
  idempotent; undo per structural step remains.
- **Bypass (P1-4):** persistent per-plugin `enabled` API for built-in/external/clip/master/master
  built-in (`setPluginEnabled`, `setBuiltinPluginEnabled`, `setMasterPluginEnabled`,
  `setMasterBuiltinPluginEnabled`, `setClipPluginEnabled`, `setClipBuiltinPluginEnabled`) — one
  undo transaction, `persist=false` respected, equal value = no-op; captured as `enabled:false`,
  applied in phase 2 (`MixRecipeApply`), exact scenes re-enable, sparse scenes leave it. Transient
  monitoring bypass: `setMonitoringBypass(scope)` / `clearMonitoringBypass()` /
  `isMonitoringBypassActive()` with `MonitoringBypassScope { none, trackFx, trackInstrument,
  masterFx, allFx }` — no undo/save, restores previous `enabled` on clear; **never** disables
  `rrsMonitorLimiter`/`LevelMeterPlugin`; lifted by `Session::save()` (before write), render/export
  and `close()`; autosave is skipped while a monitoring bypass is active during playback
  (restored/lifted afterwards), otherwise the bypass is lifted without restart. UI: `FxPanel`
  selected-plugin **Bypass/Enable** button (`Обход`/`Включить` in RU), dimmed entry + **BYP/ОБХ**
  chip + tooltip; `MixerPanel` per-track **B** chip (monitoring bypass of that track), global
  **FX BYP/ОБХОД FX** chip, banner **MONITOR BYPASS - not in render/ОБХОД МОНИТОРИНГА - не в
  рендере** + tooltips; new keys in EN/RU catalogue (`Fx_BypassButton`, `Fx_EnableButton`,
  `Fx_BypassedBadge`, `Fx_BypassTip`, `Fx_BypassStatus`, `Mixer_FxBypassChip`,
  `Mixer_MonitorBypassTip`, `Mixer_MonitorBypassBanner`, `Mixer_TrackBypassTip`).
- **Multi-clip / debts (P1-1):** `remapConcertClipsToCanonical` updates every clip's source in
  place — split/duplicate/offset/fades/gain/pan/pitch/clip plugins/`clipId` survive reopen and
  verify; `clipEdits` Session API (`setClipGainDb`, `setClipPan`, `setClipOffsetSeconds`,
  `setClipPitchSemitones`, ranges as v3, one undo, `persist=false`, equal value no-op) + apply;
  `splitClip`/`duplicateClip` copy the clip plugin list with a **new** `clipId` (original keeps
  its id); `WavExport` renders to a temp neighbour and atomically replaces the destination (no
  second RIFF; failure keeps the previous file); `--verify` is multi-clip/return-aware — every
  non-return channel has >= 1 clip, missing files/channels still fail, `checks.oneClipPerTrack`
  kept as alias for `everyChannelHasClips`, new `checks.everyChannelHasClips`/`nonReturnTracks`/
  `returnTracks`/`totalClips` and `clips.relativeSources` + `checks.noRelativeSources` are
  **informational** (not part of `ok`); headless reopen recovers missing external plugins after a
  scan (`hasCompletedScan` early-return; a populated known list is not a completed scan).
- **P1-5 plugin settings/chain transfer (`src/studio/PluginSettingsTransfer.h`):**
  `plugintransfer::` transfer of single-plugin settings (built-in params / external state +
  effective `enabled`, `optional` never transferred) and whole chains by identity/scope; sparse →
  exact guard (exact targets require exact chain transfer, otherwise skipped/incompatible with
  warning, never silent). `Session`: `setMixScenes(map<int,String>)` — one undo transaction + audit
  files; `applyPluginSettingsToScenes` / `applyChainToScenes` (exact reconciliation, one undo,
  rollback without save, targets without a scene = skipped + warning), `applyPluginSettingsToTrack`
  / `applyChainToTrack` (live track, one save/undo, reuses matched instances, rolls back on
  failure; `noteExternalStateChange()` when `sceneMode` active). **UI commands/picker deferred to
  P3-3.**
- **Tests (new):** unit **6** — `mix recipe v3: clipEdits and plugin enabled parse strictly and
  stay v3`, `mix recipe v3: pluginsExact is refused in v1/v2 and round-trips`, `mix recipe v3:
  writer stays v1/v2 unless v3 data exists`, `mix recipe v3: exact chain matching prefers exact
  identity and consumes duplicates`, `plugin transfer: built-in params and external state copy by
  identity; mismatches are reported`, `plugin transfer: chain copy rewrites scene JSON and keeps
  v3 exact flag` (unit total **210 / 77 791 assertions**); integration **33** new cases (exact
  chain/structural scenes, Doob+new-bands union base, rollback, clip capacity after removals,
  sparse v1/v2, bypass per-plugin/exact/sparse/monitoring/limiter/autosave, clipEdits round-trip &
  A/B & idempotent reset, concert remap, verify multi-clip/return/relative, WAV replace/failure,
  headless scan recovery, scene orphan prune, batch store one undo, plugin transfer
  scenes/track/rollback/mismatch, split/duplicate clip plugins, populated known list not a
  completed scan) [файл: `git diff 9d5a238..e12d9f2 -- tests/`].
- **Known boundaries / minors (follow-up, `HANDOFF_MIX_MASTERING.md` §7.10):** exact sends/equal
  setters may produce a redundant change/undo; residual automation cleanup; redo after rollback;
  autosave skipped while bypass + playback; `applyText` message; `relativeSources` informational
  only (documented in verify docs). No reorder of saved chain order (out of scope); plugins
  removed/recreated on scene switch during playback remain a known delay risk; large base64 state
  in scenes; undo of a scene switch = series of steps (documented in `RegionSceneController.h`).
- **State of `~/concerts/concert-2026-12-12`:** untouched by P1 — only code, tests and docs;
  live studio scenes/Edit are to be updated by the owner (next operational step: merge Doob +
  new-bands scenes in the live studio).

### 5.4t FX parameter display fix — built-in sliders show live values on open and refresh (0d6f930, merge 833cf2f) — delivered (2026-12-18)

> **Commits** `0d6f930` (fix), merge `833cf2f` in `main`. **Review:** `approve with comments`
> (follow-ups — `HANDOFF_MIX_MASTERING.md` §7.11). **Gate 2:** Release **12/12** (`326.87 s`) and
> ASan **12/12** (`371.54 s`) on the 105 box. **Local:** fast-set 3/3, integration `fx panel*`
> **1/1 (62 assertions)** + регресс **28/28**, `grep -c add_test CMakeLists.txt` = **12**,
> `python3 tools/check_ui_ascii.py src --i18n` OK [прогон]. **CI:** run `50373614280` — at check
> time `status: queued`, conclusion empty; jobs: `build + package (ubuntu-24.04)` in_progress,
> `build + package (macos-latest)` queued, `asan (linux)` queued — **not finished yet**; verify
> later [gh]. Spec unchanged (1.16.0; bug fix, no requirement change). Manual checklist —
> `MANUAL_TEST_C3.md` / `MANUAL_TEST_P1.md`. **Артефакт установлен (2026-12-18 22:43):** dmg
> `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — 14 798 160 B, mtime 2026-12-18 22:43:37, sha256
> `901656e78e2a46f08a79483aa240222169686646d5995c48b62c40f4d0e3f16f`; `/Applications/raw-radio-studio.app`
> — версия 0.1.3, бинарь sha256 `9ba8bdde116b9804c659c6f0e24759fa729f54ec5898553c722e3a68702926ec`
> (совпадает с build-macos, код `833cf2f`) — **installed — awaiting owner acceptance** (приложение
> после установки не запускалось); старая сборка P1 в rollback — `Applications-raw-radio-studio.app.20261218T194343Z/`
> (бинарь `991fd7f3…`); подробнее — `HANDOFF_MIX_MASTERING.md` §1 [файл].
>
> **Состояние концерта/релиза (обновлено после P1, 2026-12-18):** live `studio/` — объединённый
> Edit (base union **34 плагина** + **30 сцен v3 exact**: Doob 1–8 с новыми правками владельца
> 4–8 + ВОЛЕРУМ/BLOOD 9–30; new-bands сцены с `sends enabled:false` на Reverb T2/T3/T4/T6/T7;
> `--verify ok`, **38 маркеров**); `studio/session.tracktionedit` sha256 `6a024dc9…`,
> `studio/notes.json` `0e11f6a1…`, `mix-work/recipes/final.json` = `final-merged.json` sha256
> `1a583d36…`; бэкапы `p1-owner-aftershock-backup/`, `p1-dynamics-backup/`,
> `mix-work/recipes/pre-dynamics-merged.json`. **Aftershock 04–08 пересобраны ради динамики**
> (round dynamics: ослаблены трековые компрессоры и мастер-компрессор, output gains —
> git/bass к 0 (R5 −2), mic T6 поднят (R4 +6, R5/R6/R8 +8, R7 +2.5), `AUPeakLimiter` pre-gain
> сохранён; R1–R3 и NB 9–30 не тронуты). Итог релиза 04–08: LRA **5.4 / 5.8 / 5.7 / 7.2 / 5.4**,
> LUFS **−13.5** (07 −13.499999, 08 −13.49924), TP **−3.10 / −3.53 / −2.60 / −1.54 / −2.08**
> (MP3 TP −3.1/−3.6/−2.6/−1.4/−2.1), flat 0; остальные 25 WAV/report/MP3 байт-в-байт не
> тронуты; `checksums.txt` 60/60 OK sha256 `32d5e545…`; бэкап релиза
> `$TMPDIR/release-before-aftershock-dynamics-backup/`; measurements обновлены 04–08. Подробности —
> `HANDOFF_MIX_MASTERING.md` §1/§6.6, `MIXING_GUIDE.md` §11.1 [файл + отчёт].

- **Причина:** `ParamRow` не инициализировал слайдер из `currentValue` (стартовое значение
  `Slider` — дефолт/ноль до первого drag); `rebuildParameters` не вызывал
  `updateParameterValues`; обновление матчило только `paramID` (у плагинов с пустым `paramID`
  строки не находились); `pollNeedsRefresh` не видел transient scene apply (`persist=false` без
  change-message) — слайдеры показывали устаревшие/дефолтные значения, а undo выглядел как откат
  к чужому значению.
- **Фикс (`src/ui/FxPanel.{h,cpp}`):** старт строки с `currentValue` через `setRawValue`
  (`dontSendNotification` + guard `updating`); ключ строки — `paramID`, при пустом — `name`
  (`paramKey`/`getParamKey`/`matchesKey`); `updateParameterValues` матчит по ключу; `pollNeedsRefresh`
  для выбранного built-in сверяет `getBuiltinPluginParameters` (или
  `getClipBuiltinPluginParameters`) с отображаемыми значениями (5 Гц, только видимый FX и только
  built-in, строки в активном drag пропускаются; несовпадение размера/ключа/значения → refresh).
  Тестовый хук `FxPanel::getDisplayedParametersForTest()` под `RRS_STUDIO_TEST_HOOKS`;
  `src/ui/FxPanel.cpp` добавлен в integration-цель (`CMakeLists.txt`).
- **Тест (новый, integration):** `fx panel: built-in sliders show the live parameter values on
  open, refresh, scene switch and undo` — при открытии слайдеры сразу показывают реальные значения
  из Session; refresh после правки; без ложных save/undo/change; drag = один undo; undo/redo одним
  шагом; reopen; scene switch авто-обновляет значения.
- **Известные follow-up (ревью, не fixed):** `InverseRatio` ratio < 0.05 clamp-loop;
  size-mismatch refresh; мёртвый `currentValue`; bypass poll; `valueFromText` double-convert;
  слайдерный тест/poll-бюджет (`HANDOFF_MIX_MASTERING.md` §7.11).
- **Следующий шаг:** приёмка владельцем (C3/P1 чек-листы, проверка параметров при открытии);
  затем P2/P3/P4 и P0.5b (перевод ошибок `src/studio`).

### 5.4u P3 package — mixer buses/sends/return, master section + live LUFS/TP meter, `mix.json` GUI, pure scene badges — delivered (2026-12-19)

> **Commits** `130fc1c` (P3-1), `423cf1f` (P3-2), `0badcc9` (P3-3 mix.json GUI), `16525ab` (P3-4
> pure badges), `793dca8` (lift bus-listen before exports), `edfc364` (review fixes), merge `4bc00dc`
> in `main`. **Review:** round 1 `changes requested` — **B1** bus-listen New/Open, **B2** autosave,
> **M1** send undo/drag, **M2** `loadMixFile` UAF, **M3** lazy loudness meter, minors → fix
> `edfc364` → **`approve with comments`** (follow-ups — `HANDOFF_MIX_MASTERING.md` §7.12). **Gate 2:**
> Release **12/12** (`331.69 s`) and ASan **12/12** (`380.10 s`) on the 105 box. **Local:** fast-set
> 3/3, unit **214 / 82 434 assertions**, targeted integration **88/88 (3724 assertions)**,
> `grep -c add_test CMakeLists.txt` = **12**, `check_ui_ascii.py src --i18n` OK [прогон]. **CI:** run
> `50450653832` — at check time `status: queued`, conclusion empty; jobs: `build + package
> (ubuntu-24.04)` in_progress, `build + package (macos-latest)` queued, `asan (linux)` queued —
> **not finished yet**; verify later [gh]. Spec bumped **1.17.0** (delivery note, no new FR IDs).
> Manual checklist — [`MANUAL_TEST_C4.md`](MANUAL_TEST_C4.md). **P3 остаток:** P3-3 UI
> `Copy settings`/`Paste settings`/`Copy chain`/`Paste chain`, меню/диалог «Apply plugin settings
> to same group…»/«Apply chain to selected regions…», кросс-трек live-paste (EN/RU-ключи уже есть,
> UI-команды не подключены); P3-4 отрисовка бейджей сцены в цепи FX и предупреждения apply в
> статусе (модель `SceneBadgeModel` и ключи готовы, не подключены к панелям); reorder треков/clip
> drag; docs `MANUAL_TEST_C4.md`/UX/SPEC — частично этим пакетом.
>
> **Концерт-итог (2026-12-19):** релиз откопирован владельцем и **удалён** из
> `~/concerts/concert-2026-12-12/studio/Renders/`; старые `studio.bak-*` и temp-артефакты
> удалены (освобождено ~65.5 GiB → 164 GiB free); оставлено `studio/` 215M (`notes.json` —
> 38 маркеров, `session.tracktionedit` — 30 сцен v3 exact merged Doob+ВОЛЕРУМ/BLOOD, `mix/` —
> 30 audit JSON, `mix-work/` — рецепты/знания/логи), `audiofiles/` 19G, `record.json`/
> `journal.jsonl`/`report/`; prealloc-хвоста нет (`st_blocks=1.82G/файл`, sha 11/11 OK,
> `mix-work/reclaim/REPORT.md`); `~/concerts/_acceptance` почищен 687M→80K (оставлены
> `BASELINE_XR18.md`, `baseline-xr18-2026-12-06/`, `ROUTING_XR18.md`). Aftershock 04–08 итог:
> баланс владельца (comp outputs owner: mic +1.5…+2.07, git +2.2…+3.22, bass +2.44/+2.14/0/0;
> looser thr/ratio/attack; master comp thr .38 ratio .60 out 0), LRA **2.9 / 2.2 / 2.7 / 7.2 / 3.6**,
> LUFS **−13.5**, TP **−2.1…−4.1**. Live merged: 30 сцен v3 exact, NB sends disabled, `--verify ok`;
> текущие sha: `session.tracktionedit` `4773caac…`, `notes.json` `82246dc4…` [файл + отчёт]. Детали —
> `HANDOFF_MIX_MASTERING.md` §1/§6.6, `HANDOFF_NEXT_SESSION.md`.

- **P3-1 — шины/посылы/return в микшере:** pure `src/ui/BusModel.h` (send dB clamp −100…+12,
  отображение `-inf`/dB, геометрия send-строки: pure размеры 12 px, gap 2, chip 18, value 30,
  до 3 строк; `defaultBusName` «Bus {n}», `busCountText`, `listenButtonText`,
  `listenStatusText`, `sendChipText`, `sendTooltip`); `MixerPanel` — send-строки на стрипах
  треков (chip enabled/bar level/dB, drag, double-click), на return-стрипе B-слот становится
  `listen`-чипом (`L`), кнопка/панель **Buses**; `RoutingPanel` — create/remove cue bus (одна
  undo-транзакция), listen, return gain, FX шины (открывает `FxPanel` на return-треке). Session API:
  `setCueSendEnabled`, `setCueSendLevelDb`, `beginCueSendGesture`/`endCueSendGesture`,
  `applyCueSendLevelDirect`, `setCueMixListening`/`isCueMixListening`/`clearCueMixListening`,
  get/set return gain. **Transient bus-listen:** return → default (main) output, все остальные
  треки → NONE (их цепи и aux-sends продолжают работать, прямой сигнал в main не суммируется),
  **не mix mute**; outputs запоминаются по `EditItemID`; снимается `save()`/`saveAs()`/`close()`/
  `New`/`Open`/autosave и всеми экспортами (`withCueMixListenLifted`, `793dca8`).
- **P3-2 — мастер-секция:** master gain; мастер-цепь built-in + external: insert/remove,
  move Up/Down (`moveMasterBuiltinPlugin`/`moveMasterPlugin`), editor (слот одного редактора,
  `acquireMasterPluginEditor`/`releaseMasterPluginEditor`/`showMasterPluginEditor`), bypass;
  лимит мастер-плагинов **16** (`AudioEngine::getEditLimits` → `maxNumMasterPlugins = 16`; две
  системные вставки — монитор-лимитер и level meter — плюс live loudness meter защищены от
  remove/bypass); источник **Master** в `FxPanel` (`Fx - Master`, чип `Master FX`, кнопка
  `Master FX` на микшере). **Live-метры:** `LoudnessMeterPlugin` (`rrsLoudnessMeter`) —
  pass-through мастер-плагин на движковом `te::LoudnessMeter` (EBU R128): LUFS-I/LUFS-S/TP/LRA
  (lock-free snapshot `getMasterLoudness()`, `resetMasterLoudness()`), плюс **GR** лимитера;
  вставляется при открытии сессии **без undo** (`ensureMasterLoudnessPlugin` в
  `loadMonitorLimiterState`), исключён из рецептов/сцен, в офлайн-рендере bypass, в отчёт не
  попадает; RT-safe (lock-free/без аллокаций; плагин компилируется в бинарь). UI-ключи
  `Master_Meter*`/`Master_ResetMeter`/`Master_FxChip`/`Master_FxTip`.
- **P3-3 (часть) — `mix.json` Save/Load в GUI:** кнопка/меню **Mix file** → `Save mix.json...` /
  `Load mix.json...` (`FileChooser`, `LastDirectoryStore::Kind::mixFile`, расширение `.json`
  добавляется; `MixFileModel.h` — strict parse тот же, что `--apply-mix` (v1/v2/v3), ошибки без
  мутаций, статусы/подтверждение); Save пишет `captureMixStateAsRecipeJson(fullChains=true)`
  (v3, `pluginsExact:true` + `clipEdits` + `enabled:false` + скрипты в текущем Edit); Load:
  предупреждение о подтверждении (заменяет текущий микс и одноимённые сцены), скан плагинов,
  **safe reparse после скана**, сцены применяются батчем (`setMixScenes`, одна undo-транзакция),
  ошибки парсера/скана — без мутаций; status `Mix loaded: {tracks} tracks, {buses} buses,
  {sends} sends, {plugins} plugins`, предупреждение `MixFile_ScanTimeout` при таймауте скана.
- **P3-4 (pure) — `SceneBadgeModel.h`:** модель бейджей «посценно» (`addedByThisScene` /
  `onlyInAnotherScene` / `missingInScene`) по MixRecipe v3 с запросами scope (track, bus, master,
  clip) + EN/RU-ключи (`Fx_SceneBadgeAdded/Other/Missing`); **отрисовка в FX-панели и вывод
  предупреждений apply в статус — не подключены** (остаток P3-4). EN/RU-ключи для P3-3 команд
  (`Fx_CopySettings`/`Fx_PasteSettings`/`Fx_CopyChain`/`Fx_PasteChain`, `Marker_ApplySettingsToGroup`,
  `Marker_ApplyChainToRegions`, `Fx_PasteToTrack`/`Fx_PasteChainToTrack` и статусы) уже добавлены в
  каталог.
- **Тесты (новые):** unit **4** — `bus model: send levels, labels and strip send-row geometry
  (A3/P3-1)`, `master meter model: LUFS / true-peak / GR formatting never lies (P3-2)`,
  `mix file model: strict parse errors, json extension and status strings (P3-3)`, `scene badge
  model: presence decides added/other/missing labels (P3-4)` (unit total **214 / 82 434**);
  integration **9** — `bus UI: create and remove a cue bus is one undo step`,
  `bus UI: listen to bus is transient cue monitoring, not a mix mute, and never saved`,
  `master chain: builtin insert/reorder/remove undo and protected system inserts`,
  `master chain: external plugin state round-trip, reorder, save/open and editor slot`,
  `master loudness: engine meter pass-through readings, reset and protection`,
  `mix file: export -> import parity through the GUI model and no mutation on error`,
  `bus listen cannot leak across New/Open and is lifted from the autosave temp version`,
  `bus sends: chip toggle is one undo step and a drag gesture is one undo step, keeps disabled
  sends off`, `master chain: loudness meter is inserted at open without undo and the budget holds
  16 plugins` [файл: `tests/test_studio.cpp`, `tests/test_integration.cpp`].
- **Follow-up-миноры ревью (`HANDOFF_MIX_MASTERING.md` §7.12):** double-click send gesture,
  лишний dirty, return gain keyboard save, 17-й loudness при 16 legacy, reload recipe scan,
  Bus N нейтрально, и др. Остаток P3: P3-3 UI copy/paste/apply-to-scenes/кросс-трек, P3-4
  бейджи и статус-предупреждения, reorder треков/clip drag. Следующие пакеты — P2 (автоматизация),
  P4 (R6/A-B/VST-набор), P0.5b (ошибки `src/studio`), recorder prealloc-tail (пакет R), агент.

### 5.4v P3 remainder (P3-3 / P3-4 UI) — **delivered (merge `76cbf02`, 2026-12-19; P3 fully closed)**

> **Status (2026-12-19):** **delivered** — branch **`feat/p3-3-p3-4-ui`** based on `main`
> **`77d15e5`** (P3 docs commit; P3 base merge `4bc00dc`), commits **`14d4f7c`** (`feat(ui):
> P3-3/P3-4 plugin settings/chain transfer, region apply dialogs, FX scene badges and warnings`)
> + fix **`0f4b37d`** (`fix(ui): B1 scope-targeted paste, warning statuses, Markup dialog scope and
> scene indicators (P3 review)`), **merged to `main` as `76cbf02`** (`merge: P3 remainder — FX
> copy/paste settings and chains, apply to group/regions, scene badges and warnings`; `--no-ff
> --signoff`). **Review:** round 1 `changes requested` — **B1** wrong-scope Clip/Master paste,
> **M1–M8** → fix `0f4b37d` → delta review **`approve with comments`** on `0f4b37d` (follow-ups
> below stay open). **Gate 2:** on `14d4f7c` — Release **12/12** (`331.46 s`), ASan **12/12**
> (`380.09 s`); on **`0f4b37d`** — Release **12/12** (`334.23 s`), ASan **12/12** (`384.92 s`) on
> the 105 box. **Local numbers:** author's run — fast-set **3/3**, unit **216 / 82 768**, targeted
> integration **28/28 (1053)** on the Mac, `check_ui_ascii.py src --i18n` OK, `add_test = 12` (+4
> integration tests, 3 updated); reviewer's run — unit **216 / 82 768**, **8 new EN/RU keys**,
> **6 removed** (per delta). UX spec [`UX_FX_WINDOW.md`](UX_FX_WINDOW.md) **§8** is synchronised
> with the code (`0f4b37d`); §8.6 holds the remaining open UX questions. `MANUAL_TEST_C4.md` has
> the P3-3/P3-4 UI manual section (section 3a). **P3 is now fully closed** (base `4bc00dc` + this
> merge); next package — **concert-prep** (§5.4w). **Dmg/install (devops, 2026-12-19):** installed
> P3 (`76cbf02`) + concert-prep (`4f71621`) — dmg `da877660…`, binary `1538df7d…`,
> `installed — awaiting owner acceptance` (see §5.4w / `HANDOFF_MIX_MASTERING.md` §1).
>
> **What the package ships (in `14d4f7c` + `0f4b37d`):** **P3-3 UI** — `Copy settings` / `Paste
> settings` / `Copy chain` / `Paste chain` in the FX window (second row, lower zone **124 px**;
> clipboard is an in-process recipe-JSON snapshot owned by `MainComponent`, cleared in
> `~MainComponent` / `onSessionOpened` / `closeSession`; one undo + one save on paste; Clip limit 5,
> master limit 16, protected system inserts); cross-track via a dedicated **`To track...`** button
> (`Fx_TrackTransferMenu`; **no `▾` chevron on Paste**) with a popup menu
> `Apply settings/chain to track` / `Paste settings/chain to track` and `TrackPickDialog` (modal
> top-level `juce::DialogWindow`; `TRK n <name>`, source track disabled, Enter/Esc); region menu
> `Apply plugin settings to same group...` / `Apply chain to selected regions...` with
> `RegionApplyDialog` (modal top-level `juce::DialogWindow`; source choices from the **current
> mix**, not the source region's scene; target checkbox list with `All`/`None`; empty state
> `Marker_ApplyDialogEmpty` + disabled Apply; `Marker_NoGroupKey` for an empty group key; one undo
> + report `Applied … to {n} scene(s)` · `Marker_ApplySkipped {n}`; warnings non-error +
> `onNotice(msg,false)` + status tooltip). **P3-4 UI** — scene badges in the FX chain/header via
> `SceneBadgeModel` (`this scene` / `other scene` / `missing in scene`; `addedWhileSceneActive` =
> `RegionSceneController::hasUnsavedSceneEdits()` with the base-mix comparison as fallback;
> tooltip = short label); apply/capture warnings in the status line; restored-mode indicator =
> Markup toggle (actual controller state) + active-region bar + scene badge on regions + separate
> restored badge `Marker_ScenesRestoredBadge` in Markup, and a `scene` chip
> (`Marker_SceneBadge`) + separate restored badge in the FX header. **8 new keys** cumulative to
> `77d15e5`: `Fx_TrackTransferMenu`, `Transfer_ScopeTrack`, `Transfer_ScopeBus`,
> `Transfer_ScopeMaster`, `Transfer_ScopeClip`, `Transfer_ChainCount`, `Transfer_NoTargetTrack`,
> `Marker_ScenesRestoredBadge`; removed/unused: `Transfer_OriginScene`,
> `Transfer_OriginCurrentMix`, `Transfer_PickTrackHint`, `Fx_SceneBadgeAddedTip/OtherTip/MissingTip`
> (removed); `Marker_ApplySettingsPickTrack`/`Marker_ApplyChainPickTrack` stay in the catalogue but
> are unused. Pure files: `src/ui/PluginTransferUiModel.h`, `src/ui/PluginTransferDialogs.h`,
> `src/ui/SceneBadgeModel.h` (not `FxClipboardModel.h`). **Deviations from the original UX project:**
> modal dialogs are top-level `juce::DialogWindow` (not child+scrim); `To track...` button + menu
> (not a chevron); lower zone 124 px (not 128); apply-dialog source = current mix; dirty via the
> controller. **Still out of P3:** track reorder / clip drag.
>
> **Follow-ups (P3-3/P3-4 UI, from review `approve with comments` on `0f4b37d`):**
> - **M-A (Major):** empty chain as "clear target chain" is **not implemented** — `extractChain`
>   errors on an empty chain, `collectChainChoices` lists only non-empty scopes; support empty
>   chain in `extractChain` / `collectChainChoices` / `applyChain*` (and the dialog chain choices)
>   or document it out of scope (UX §8.2.2 / §8.6);
> - poll on `sceneDirtyProvider` (badge refresh without a full rebuild);
> - instrument filter in `collectSettingsChoices` and `isInstrument` in `getMasterPlugins`;
> - copy-warnings wording / `onNotice` decision for copy capture warnings;
> - duplicated capture warnings (snapshot warnings added twice in the region-apply path);
> - clipboard-clear test on `MainComponent` (clear on New/Open/close);
> - mid-step rollback tests for clip/master apply (error mid-chain leaves no partial state);
> - external plugin copy/paste on bus/clip scope coverage;
> - `hasUnsavedSceneEdits` end-to-end test (dirty → `this scene` badge);
> - duplication of the three settings-core / chain-planner paths (consolidation);
> - nits: `trackIndex <= 0` overflow guard, stale comments, `notifyChanged` asymmetry.
>
> **Delivery / acceptance:** merged `76cbf02`; gate 2 green on `0f4b37d` (Release 12/12 `334.23 s`,
> ASan 12/12 `384.92 s`); acceptance per `MANUAL_TEST_C4.md` §3a; P3 dmg/install — **done by
> devops (2026-12-19)**: installed P3 (`76cbf02`) + concert-prep (`4f71621`) — dmg `da877660…`,
> binary `1538df7d…`, `installed — awaiting owner acceptance`. Open follow-ups above are **not**
> blockers of delivery (review `approve with comments` on `0f4b37d`; HANDOFF §7.13).

### 5.4w Concert-prep (Open + faders + mono VU) — **delivered (merge `4f71621`, 2026-12-19)**; stereo spread/width + plugins — backlog (owner decision 2026-12-19)

> **Status (2026-12-19, evening): delivered in `main`.** Owner decision — a new concert is on
> the evening of 2026-12-19; priority was the **Open** button. The package **concert-prep** —
> branch **`feat/concert-prep`** based on `main` **`76cbf02`** (P3 fully closed): commits
> **`d390741`** (`feat(ui): concert Open, 0.1 dB faders and mono meter (concert-prep)`) + fix
> **`2caa5d0`** (`fix(studio): keep prepared Open session on device loss; wheel/save edge
> cases`) → **merged `4f71621`** (`merge: concert-prep — concert session Open, 0.1 dB faders,
> mono input meters`; `--no-ff --signoff`). **Review:** `approve with comments` on `d390741` →
> fix round (**Major**: `deviceLost` on an idle prepared session + 2 minors) → **`approve` on
> `2caa5d0`**. **Gate 2 on `2caa5d0`:** Release **12/12** (`341.26 s`), ASan **12/12** (`390.72 s`)
> on the 105 box. **Local numbers:** author (final) — fast-set **3/3**, unit **219 / 83 231**,
> integration `concert Open*,concert recording*` **8/172**, `check_ui_ascii.py src --i18n` OK,
> `add_test = 12` (on `d390741`: unit 219 / 83 191, `concert Open*` 2/46); reviewer (on `2caa5d0`)
> — integration `concert Open*` **4/4 (76 assertions)**. New tests: unit `ConcertRecorder: Open
> without a take finalizes as planned and keeps files intact`, `fader drag/wheel: 0.1 dB wheel
> step, trackpad accumulation, fine drag` (4 subcases), `mixer meter: mono input strips paint one
> column, stereo and master two`; integration `concert Open: a prepared session starts no take
> and closes as planned`, `concert Open: transport Record starts the take later in the same
> session`. Requirements: **FR-CAP-28** (Open), **FR-MX-9** (faders 0.1 dB), **FR-MET-1**
> (mono VU — defect closed) — all **delivered** in `main`; both P3-3/P3-4 UI (`76cbf02`) and
> concert-prep (`4f71621`) are in `main`. Manual checklist —
> [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md). The concert
> `~/concerts/concert-2026-12-12` and its `studio/` are not touched. **Later installed in a newer
> build (`061a89e`: dmg `134cceae…`, binary `4ce12769…`), finally in the installed build
> `5bec73a` (devops 2026-12-20: dmg `76a148de…` 14 936 030 B, binary `f1a69853…` 32 225 024 B,
> `--version` 0.1.3, installed — awaiting owner acceptance; rollback `…20261220T185225Z/` =
> `061a89e` `4ce12769…`).**
> **Dmg/install (devops, 2026-12-19) — DONE:** Release build `scripts/local-macos-build.sh --jobs 4` (configure 9 s, build
> 241 s, ccache 411/784 = 52.42 %), `--version` `raw-radio-studio 0.1.3 (JUCE 9.0.3, Tracktion
> Engine 3.5.0)`, Info.plist 0.1.3; **dmg** `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` —
> **14 921 825 B**, mtime **2026-12-19 14:14:51 MSK**, sha256
> `da877660a0e0d42f71184b6856a5e160d5c88b2c0462c118abd4e1a7aa3e7220` (`hdiutil verify` VALID,
> `make-dmg` exit 0); **binary** `/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio`
> — **32 201 984 B**, sha256 `1538df7d525bd26e2eab4cfbe564fe7724aecb4f1ea1d1bc0e1420eed4759e91`,
> `--version` 0.1.3 (exit 0), quarantine removed, **GUI not launched** — **installed — awaiting
> owner acceptance** (владелец ещё не принимал). **Rollback:** prior installed build at
> `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261219T111459Z/raw-radio-studio.app`;
> its actual binary sha256 is `6d22210f7d25a79517e17b240391deb29383dfd9ada3ef849b6cc8ebb053cef1`
> (0.1.3) — a **discrepancy** with the previously documented `9ba8bdde…` (2026-12-18, P1+FX-fix);
> recorded as a fact, root cause not investigated; old backups (9 previous + `app-installed-bd916697/`)
> untouched. In the installed build: P3-3/P3-4 UI, Open in the concert dialog, ±0.1 dB faders/fine
> drag, mono VU.
- **P3.6-1 — Open (FR-CAP-28), delivered.** The *Record a concert session* dialog
  shows `[Open] [Record] [Cancel]` (`ConcertDialogAction { openOnly, recordNow }`); `Open`
  (`Concert_OpenButton` EN `Open` / RU `Открыть`, tooltip `Concert_OpenTip` — `Prepare the session,
  channels and files without starting the recording; press Record to start` / RU), enabled by the
  same validity/disk conditions as Record; `Enter` = Record, `Esc` = Cancel (`TextEditor` may
  consume the keys — open minor/manual check). Open runs the same
  `Session::beginConcertRecording(request)` preparation (directory `<destination>/<slug>/`,
  `record.json` v3, `audiofiles/`, `journal.jsonl`, `studio/session.tracktionedit`,
  `studio/notes.json`, channel tracks with roles — mono, input mapping, arm, console monitoring,
  24-bit/48 kHz, namer, output safety), waits `isConcertRecordingReady()` (150 × 200 ms) **without**
  calling `session.record()`; status `Main_ConcertSessionOpened` — `Concert session ready: {n}
  channel(s). Press Record to start.` / `Концертная сессия готова: каналов - {n}. Нажмите Record
  для старта.`; panels/HUD refresh. The take starts only from the transport Record
  (`session.record()`; the transport handler sets `concertTakeStartedMs` + `Main_RecordingConcert`
  for a concert session); dialog-Record keeps prepare + immediate start. **Cancel/close without a
  started take** finalises as `record.json` **`status: "planned"`** (cm schema DATA-04 —
  "recording was never started"; `degradedReason` empty, `repair.required=false`, empty
  `files[]`/`clips[]`, journal `stop` with `status: planned`; `cm import` rejects it as
  `recording-planned`). Criteria: `takeAttempted=false`, `takeFilesStarted=false`,
  `deviceLost=false`, `interrupted=false`, `segmentIndex<=1`, `getTakeFrames()==0`, no take files.
  A take that **did** start with 0 frames stays `failed` / `channel-error` (unchanged).
- **P3.6-2 — faders (FR-MX-9), delivered.** Pure `src/ui/FaderDragMath.h`
  (`stepDb=0.1`, `dragDbPerPixel=0.1`, `smoothWheelScale=8`, `WheelAccumulator`, `applyWheelDb`,
  `applyDragDb`, `clampAndQuantize`; mute detent `-inf` kept — wheel up lands on floor + 1 step,
  wheel down stays muted). Mixer: `MixerPanel::mouseWheelMove` over a fader/trim (`track gain`,
  `master gain`, `record trim`) = 0.1 dB per notch, smooth trackpad accumulates, one **debounced
  save** per wheel burst (400 ms), drag saves once on mouse-up, jump-to-click kept, during
  playback the curve goes through `offsetTrackVolumeAutomation` (gesture); relative drag 0.1 dB/px,
  quantized to 0.1 dB, clamped. Inputs/Tracks: `WheelSlider` over the horizontal `volume` slider —
  0.1 dB wheel step, `setSliderSnapsToMousePosition(false)`, `setMouseDragSensitivity(1000)`,
  debounced save per wheel burst. Fader law (FR-MX-1), ranges and trim S-curve unchanged;
  **limitation:** the dialog's `makeup` trim was not changed (0.5 dB step, no wheel).
- **P3.6-3 — mono VU (FR-MET-1 defect closed).** Pure
  `MixerMeterModel::meterIsMono` (`src/ui/MixerMeterModel.h`): a mono input/concert strip
  (`InputLayout::Mono`, or `Auto`/`MultiChannel` resolving to ≤ 1 channel) paints **one**
  full-width column; stereo/multi tracks, a bus return and the master stay L/R.
  `CompactMeters` (mono → 1 bar) and `InputsTracksPanel` (one bar per row) already conform.
- **Open follow-ups concert-prep (not blockers; review `approve` on `2caa5d0`, `approve with
  comments` on `d390741`):**
  - `Enter`/`Esc` in `ConcertRecordDialog::keyPressed` while focus is inside a `TextEditor` — JUCE
    consumes Return/Esc first (verify / attach a `KeyListener`);
  - an early transport Record after Open (before `isConcertRecordingReady()`) reports "still
    initialising" (a second press may be needed);
  - the dialog's `makeup` trim has no wheel and keeps its 0.5 dB step;
  - `concertTakeStartedMs`/`concertLimitMinutes` are actually not read (nit);
  - `InputsTracksPanel` destructor flush calls `save()` on an already-closed session (nit);
  - manual acceptance — [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md) on the
    installed build (dmg `da877660…`, binary `1538df7d…`; **installed — awaiting owner acceptance**).
- **Stereo spread / width (Haas / doubler / widener) + own plugins — backlog, P5 (owner decision
  2026-12-19).** Universal for **any** source — track/instrument, group/bus, bus-return, master —
  parameters **amount / delay / decay / mono compatibility**, mandatory **mono check**; per-section
  application is a derivative of P2-2 plugin-parameter automation / clip editing, not a goal of
  the tool (solo guitar / drums / keys / backing vocals / reverb bus are only usage examples).
  Owner decision: use **both external and own plugins** — own plugins are **separate plugin
  projects** (own repository/licence, VST3/AU/LV2), hosted via the public plugin path and **not
  bundled** (NFR-L-5). `STUDIO_SPEC.md` 1.18.0: **FR-MM-17**, **D34**, clarification of **NG9 /
  FR-MM-2** (studio core stays DSP-free), **FR-MM-15** extended with a stereo widener/Haas/doubler
  category (specific candidates unverified: licence, arm64, format, state ≤ 2 MiB, mono
  compatibility). **ADR 0006 Accepted** (2026-12-24). Facts: no built-in Haas/widener (Tracktion
  `chorus` fixed params, `delay` L=R, `reverb` has `width`); buses/sends/return allow a stereo wet
  via a bus; external plugins on the machine: Apple stock AU + Dragonfly Hall Reverb VST3, no
  Haas/widener; split+clip plugins broke `--verify`/`remap` before (P1-1 multi-clip partly closed
  it, but a concert session is one clip per channel, tracks = channels — do not promise). Plan —
  [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md) §5.5; guide — [`MIXING_GUIDE.md`](MIXING_GUIDE.md).
  **P5-0 docs — delivered (2026-12-24, docs-only):** **ADR 0006 Accepted**
  ([`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md),
  D34/FR-MM-17/NG9/FR-MM-2/NFR-L-5; own plugin — separate repository, AGPLv3, JUCE 9.0.3,
  VST3 macOS arm64 + Linux x86_64 + AU macOS, LV2 not exported, never bundled);
  **mono-check contract ready** ([`MONO_CHECK.md`](MONO_CHECK.md): engine `te::LoudnessMeter` on
  the folded mono sum `0.5*(L+R)`, additive `monoSumIntegratedLufs`/`monoSumTruePeakDb`/
  `deltaStereoMonoLu` in `--measure` JSON and `.report.json` `measured`; CLI/report v1, no UI
  control; implementation P5-3.1 pending); **manual skeleton**
  [`MANUAL_TEST_P5.md`](MANUAL_TEST_P5.md); `STUDIO_SPEC.md` 1.35.0. **P5-1..P5-4 pending.**
- **P5-3.1 mono-check measurement — delivered (merge `3f0acce`, 2026-12-24; FR-MM-17, NG9).**
  Branch `feat/p5-3-mono-check` from `main` `45054a5` (P5-0 docs): `51962f8`
  (`feat(studio): P5-3.1 mono-check measurement via engine meter (FR-MM-17)`) + `3284b4c`
  (`fix(studio): feed folded mono duplicated to 2ch LoudnessMeter`) → **merge `3f0acce`**
  (`merge: P5-3.1 mono-check measurement — folded mono meter fields in --measure and report
  (FR-MM-17, NG9)`; `--no-ff --signoff`; **8 files, +362/−1**; new `src/studio/MonoSum.h`).
  Review `code-reviewer`: **`approve with comments`** on `3284b4c` (no blockers/majors; F1 —
  `MONO_CHECK.md` §2/§3/§4/§5/§7 doc desync: described a 1-channel meter, code is 2-channel
  dual-mono; m1 — no CLI `--measure` auto-test, manual check ok; m2 — `monoBuffer` allocated
  for a mono file too, harmless). **ASan gate on `3284b4c` (105, incremental):** build
  `1 366 s`, `ctest` **12/12**, **`527.53 s`** (integration `473.45 s`, unit `7.43 s`);
  targeted ASan `mono check:*`, `mastering render*`, `WavExport*`, `render report*`,
  `region export*`, `stems export*`, `A/B reference:*` — **41/5 376**. Numbers (Release, 105):
  unit **272 / 193 325** (Mac 272 / 193 312); targeted 41 cases (5 374 assertions); Mac
  fast-set 3/3; `--i18n` OK; `add_test=12`. **Delivered:** `MonoSum.h` (`foldGain = 0.5f`,
  `foldSample`, `foldStereoToMono`, `computeDeltaStereoMonoLu` — non-finite → 0);
  `WavFileMeasurements` (`Measurements`) additive `monoSumIntegratedLufs`,
  `monoSumTruePeakDb`, `deltaStereoMonoLu`; `measureFileControlled` — one streaming pass
  (`blockSize = 16384`), a second **2-channel** `te::LoudnessMeter` on `mono = 0.5*(L+R)`
  **duplicated to L/R** (dual-mono; BS.1770 sums channels like the stereo meter; mono file —
  no second meter, fields copied, `delta = 0`; `>2` channels — first L/R only, stereo
  `integratedLufs` still counts all channels); `RenderReport` writes the 3 fields into
  `measured` additively (`measureError` → `measured:null`, `ok:false`, no new keys);
  `main.cpp` `--measure` prints them additively. Tests: unit `mono check: fold-down arithmetic
  and stereo/mono delta` (17), `render report:*` (81); integration `mono check: engine meter
  on folded mono and delta contract` (real WAVs: correlated / anti-phase / wide / mono /
  4-channel / silence / missing), `mastering render:*` extended; regress 41/5 374. **Facts**
  (48 kHz/24-bit, 1.5 s, amplitude 0.5): correlated `L=R` → `delta = 0.0`, `monoSum = −6.7036`
  (= `integratedLufs`), `monoSumTruePeakDb = −6.0206`; wide (L 440 / R 660) → `delta =
  −3.0104`, `monoSum = −9.6367` (stereo `−6.6263`), TP `−6.439`; anti-phase → `−100` floor,
  `delta = −93.2964`; mono file → `delta = 0.0`; hard-panned stereo → `delta ≈ −3.01 LU`;
  4 channels → independent of ch3/ch4; silence → `−100/−100`, `delta = 0`. **Follow-ups (not
  blockers):** F1 docs sync (`MONO_CHECK.md`, this docs commit); m1 CLI `--measure`
  auto-test; m2 no `monoBuffer` for a mono file; P5-1 on-site external plugins; P5-2 own
  plugin; P5-3.4 guide/examples `MIXING_GUIDE` §6.1; manual acceptance `[5-3]` on a new
  build. `STUDIO_SPEC.md` **1.36.0**; `MONO_CHECK.md`, `MANUAL_TEST_P5.md`, `MIXING_GUIDE.md`
  §6.1/§10.2, `USAGE_RU.md`/`USAGE.md`, `PLAN_STUDIO_LEVEL.md` §5.5, `docs/README.md` synced.
  **FR-MM-15 unchanged (partial); P5-1/P5-2/P5-3.4/P5-4 pending.**

### 5.4x Concert retake + collapsible Inputs/Tracks panel — **delivered (merge `061a89e`, 2026-12-19)**

> **Status (2026-12-19): delivered in `main`.** Branch **`feat/concert-retake-collapse`**,
> commit **`be13c87`** (`feat: collapsible Inputs/Tracks panel and concert retake confirmation`),
> based on `main` **`f616862`** → **merged `061a89e`** (`merge: concert retake confirmation and
> collapsible Inputs/Tracks panel`, `--no-ff --signoff`). **Review:** `approve with comments` on
> `be13c87` (no blockers) → merge after gate 2. **Gate 2 on `be13c87`:** Release **12/12**
> (`350.12 s`), ASan **12/12** (`397.84 s`) on the 105 box. Requirements: **FR-CAP-29** (retake)
> and **FR-MX-10** (collapsible panel) — **delivered**; `STUDIO_SPEC.md` 1.19.0 (rows in §3.10.8 /
> §3.11.1; delivery note in changelog). **Dmg/install of the new build — DONE (devops, 2026-12-19):**
> incremental mac build `scripts/local-macos-build.sh --jobs 4` (48 steps, configure 7 s, build
> 11 s, total 19 s; ctest not run — gate 2 on `be13c87` already green), `--version` 0.1.3,
> Info.plist 0.1.3; dmg `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **14 932 721 B**, mtime
> **2026-12-19 15:46:47 MSK**, sha256
> `134cceaebee7e52ce51127e9cef2589ec85eb8fa015c2bd6b2ff92d627f8ed9a` (`hdiutil verify` VALID);
> binary `4ce127696a8cc159eef9c44df38624207122d74dd62e84d11422407386d0bb15` (30.7M, `--version`
> 0.1.3, quarantine removed, volume unmounted, GUI not launched) — **installed — awaiting owner
> acceptance**; rollback `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261219T124659Z/`
> = prior installed P3+concert-prep build (binary `1538df7d…`). Installed build has P3-3/P3-4 UI,
> concert-prep and retake/collapse — all three dmg/install **DONE**.
> New EN/RU keys: `Concert_RetakeTitle` (`Start recording again?` / `Начать запись заново?`),
> `Concert_RetakeBody` (`Old clips will be overwritten.` / `Старые клипы будут перезаписаны.`),
> `Inputs_CollapseTip` (`Collapse the Inputs/Tracks panel` / `Свернуть панель входов/треков`),
> `Inputs_ExpandTip` (`Expand the Inputs/Tracks panel` / `Развернуть панель входов/треков`).
> Manual checklist — [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md) §3a.
>
> **Local numbers (author, `be13c87`, `[прогон]`):** macOS fast-set **3/3**,
> `check_ui_ascii.py src --i18n` OK, `add_test = 12`; unit `Inputs/Tracks bottom-panel height:
> expanded rules and collapsed header strip`, `ui text: concert retake and inputs collapse
> strings`; targeted integration on the 105 box — `concert retake*` **2 passed / 89 assertions**,
> `Inputs/Tracks panel: manual collapse*` **1 passed / 13 assertions** (Mac fast-set 3/3).
> **Review:** `approve with comments` on `be13c87` (no blockers). **Gate 2 on `be13c87`:** Release
> **12/12** (`350.12 s`) + ASan **12/12** (`397.84 s`). **Merge `061a89e`.** Manual checklist —
> [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md) §3a.

- **P3.6a — Concert retake (FR-CAP-29), delivered.** In a concert session with a
  **finalized** take (`isConcertRecordingSession()` + `hasConcertTake()` = `concertTakeFinalized`)
  the transport **Record** button or the **`R`** hotkey asks for explicit confirmation
  (`juce::AlertWindow::showOkCancelBox`, `SafePointer`): `Concert_RetakeTitle` / `Concert_RetakeBody`
  with `Common_Ok` / `Common_Cancel`. **Cancel** changes nothing. **OK** → `MainComponent::
  retakeConcertTake()` → `Session::retakeConcertRecording(error)`: **all preflights run before any
  old file is touched** (active input device with ≥1 channel, stored normalized `concertRequest`
  → `ConcertSessionPlan::fromRequest`, `checkFreeSpace`, device channel count for the plan,
  `root.hasWriteAccess()`) — a refusal leaves the finished take intact; then stop +
  `endConcertRecording()`, removes **only the take's own artifacts** (`record.json`,
  `journal.jsonl`, the planned `audiofiles/NN_<role>.wav`, `audiofiles/.take/`; foreign/unknown
  files kept — verified by test), rebuilds the session via `beginConcertRecording(storedRequest)`
  (new Edit, no clips, cursor 0, tracks/roles/arming/console monitoring, fresh
  `record.json`/`journal.jsonl`, `concertTakeFinalized=false`), and rolls through the shared
  `startConcertTakeWhenReady(false)` (poll 150 × 200 ms → `session.record()` → `Main_RecordingConcert`;
  timeout `Main_TakeNotStarted` + error). `requestRecord()` (Record button + `R`) keeps the
  prepared-but-not-finalized (`Open`) path and leaves ordinary studio sessions untouched (new
  takes from the cursor, no dialog); deleting clips does not trigger a retake. The background
  hash pass (`ConcertRecording.cpp`) checks the current `record.json` `sessionId` before writing
  so a stale pass cannot overwrite a retaken take. While recording, Stop works as before.
- **P3.6b — Collapsible Inputs/Tracks panel (FR-MX-10), delivered.**
  `InputsTracksPanel` header chevron (`CollapseButton`, tooltips `Inputs_CollapseTip` /
  `Inputs_ExpandTip`); collapsed shows only the **30 px** header strip (`inputpanel::
  collapsedPanelHeight`; pure rule `inputpanel::inputsPanelHeight(collapsed, preferred, bottom,
  concert)` in `src/studio/InputTrackLayout.h`: expanded concert `min(preferred, max(80,
  bottom/2))`, studio `min(preferred, max(80, bottom − 120))`; collapsed = 30 px with no extra
  8 px reserve). Controls and both lists hidden, the 20 Hz timer skips row updates (header only);
  `ui.inputsCollapsed` (app `PropertiesFile`, default `false`) persisted/applied in
  `MainComponent`, `onCollapsedChanged` → relayout + persist; works in both concert and studio
  modes (whenever Inputs/Tracks is shown — the `Inputs` tab).
- **Tests (new, delivered):** unit — `Inputs/Tracks bottom-panel height: expanded rules and
  collapsed header strip`, `ui text: concert retake and inputs collapse strings`; integration —
  `Inputs/Tracks panel: manual collapse hides the lists and notifies`, `concert retake: replaces
  the finalized take in the same folder and keeps foreign files`, `concert retake: device loss
  refusal keeps the finalized take intact`.
- **Open follow-ups (review `approve with comments` on `be13c87`; no blockers):**
  - `startConcertTakeWhenReady` does **not** check `session.isRecording()` before
    `session.record()` — a double Record after retake within the 200-ms window before the tick
    can call `record()` twice (cheap guard: `if (session.isRecording()) return;`);
  - `ConcertRecording.cpp` hash-pass: a narrow TOCTOU window between the `sessionId` check and
    the atomic `record.json` write (follow-up: mutex / join the hash-pass on retake);
  - the `Session.h` comment «On any failure … old take/files stay untouched» holds only for the
    preflights (after `endConcertRecording()` the phase is irreversible) — reword;
  - `InputsTracksPanel`: hide `addInputButton`/`addTrackButton` explicitly in
    `applyCollapsedVisibility` (currently hidden via the viewports);
  - test gaps: the hash-pass `sessionId` guard is not covered by a test (`synchronousHashes=false`
    + a stale pass); `MainComponent` `AlertWindow`/`requestRecord` are not covered by an automated
    test (manual check);
  - nit: `Concert_RetakeBody` EN `Old clips will be overwritten.` — in fact the take's files are
    deleted/replaced (wording; owner decision to keep);
  - markers of the old take in `studio/notes.json` are overwritten with the new Edit's empty set
    — expected when replacing a take;
  - disk-guard shortage (`checkFreeSpace`) is validated before deletion but **not simulated** in
    an integration test (device-loss refusal is covered);
  - a rare file-deletion failure after `endConcertRecording` leaves the session non-concert
    (disk / write access are pre-checked);
  - the real `AlertWindow` is not automated in headless — manual check (incl. Enter/Esc);
  - `ui.inputsCollapsed` must stay out of the project/Edit.
- **Next:** **owner acceptance** of the installed build `5bec73a` (dmg `76a148de…`, 14 936 030 B,
  mtime 2026-12-20 21:52:15 MSK, verify VALID; binary `f1a69853…`, 32 225 024 B, `--version` 0.1.3,
  installed — awaiting owner acceptance, GUI not launched; rollback `…20261220T185225Z/` = prior
  `061a89e` binary `4ce12769…`); dmg/install — **DONE (devops, 2026-12-20)**; acceptance per
  `MANUAL_TEST_CONCERT_PREP.md` §3a + base,
  `MANUAL_TEST_C4.md` §3a, `MANUAL_TEST_P1.md`/`MANUAL_TEST_C3.md`, `MANUAL_TEST_I18N.md`,
  (`MANUAL_TEST_FX_WINDOWS.md`) → **P2** → **P4** → **P5** → **P0.5b** → пакет **R** → **агент**;
  **фикс macOS-раннера — после концерта отдельной строкой**; open follow-ups above — отдельной
  строкой.

### 5.4y 2026-12-19 `concert-19-12-2026` incident — prealloc-tail over-reservation, stopped-channel trim, rescue & full session, cleanup — **hotfix delivered (FR-CAP-30/31, merge `5bec73a`, 2026-12-20)**

> **Status (2026-12-20): incident recorded; the recorder hotfix is DELIVERED in `main`.**
> Branch `feat/recorder-hotfix` (from `main` `2fa9068`): commits **`d1a2588`** (`recorder: reserve
> prealloc delta, release tail, lock concert channels (FR-CAP-30/31)`) + fix **`6de3bc3`**
> (`recorder: lock undo/redo under concert lock, best-effort tail reclaim`) → **merged `5bec73a`**
> (`merge: recorder hotfix — prealloc delta, tail reclaim, concert channel lock (FR-CAP-30/31)`;
> `--no-ff --signoff`). **Review:** delta review **`approve with comments`** on `6de3bc3` (no
> blockers/majors; Nit/Info + follow-up `setRoutingModel`/submix under lock). **Gate 2 on
> `6de3bc3`:** Release **12/12** (`352.61 s`), ASan **12/12** (`401.86 s`) on the 105 box (the
> first ASan run failed on a stale `test_studio.cpp.o` compiled against the removed
> `Concert_ChannelLocked` enum — not a code defect; after touch/rebuild 12/12). Requirements
> **FR-CAP-30** (prealloc delta + tail release) and **FR-CAP-31** (channel lock) are **delivered**;
> `STUDIO_SPEC.md` **1.20.0** (delivery note in changelog). **Dmg/install of the new build —
> DONE (devops, 2026-12-20):** dmg `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **14 936 030 B**,
> mtime **2026-12-20 21:52:15 MSK**, sha256
> `76a148dea11c65d4b5f7a8507d0388e5891178635c68c170d58bd477486686f3` (`hdiutil verify` exit 0
> VALID); binary `/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio` —
> **32 225 024 B**, mtime 2026-12-20 21:52:08, sha256
> `f1a698533bd114c16cc541a7b6516df92ea68172b73774ce98fd415fc918d05e` (= build = inside dmg =
> installed), `--version` 0.1.3, Info.plist 0.1.3, quarantine removed, volume unmounted, **GUI not
> launched** — **installed — awaiting owner acceptance**; build `scripts/local-macos-build.sh
> --jobs 4`: configure 7 s, build 7 s (48 steps, incremental), tests skipped, ccache 509/1003
> (50.75 %), cache 0.7/5.0 GB; rollback
> `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261220T185225Z/` — prior
> `061a89e` (binary `4ce12769…`, 32 224 704 B, mtime 2026-12-19 15:47:02; 12 backups total, older
> untouched). Plan — [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md)
> §2b; runbook lessons — [`RECORDING_CONCERT_RUNBOOK.md`](RECORDING_CONCERT_RUNBOOK.md) §6.5.

**Facts of the recording (2026-12-19, `concert-19-12-2026`):**
- Recording ran **19:00:?? – 22:19:25** (wall ~3:18:40–3:18:44), **13 channels**.
- At **20:42–20:48** the owner stopped 4 channels: `04_tom2` was in use (1:45:38); `06_mic`,
  `07_git`, `08_bass` were planned but unused (files ≈ −110 / −110 / −92 dBFS — noise floor).
  The other 9 channels (`01_bd, 02_dro, 03_tom1, 05_tom3, 09_aux_l, 10_aux_r, 11_hat_l,
  12_hat_r, 13_efir_mic`) kept writing until Stop.
- **Prealloc bug:** `ConcertRecorder::reserveFileSpace` (`ConcertRecording.cpp:305-340`) with the
  growth path (`grown = reservedBytes + 300 s`, `:1207-1234`) on macOS uses
  `fcntl(F_PREALLOCATE)` + `F_PEOFPOSMODE`, which **adds `grown` on top of the already allocated
  space** instead of the delta → with 13 channels over ~2 h ~**170 GiB** of tail accumulated for
  ~**13 GB** of data; the disk filled to **330–390 MiB free**, HUD `LOW DISK`. Operator mitigation:
  `chmod 400` on `.take/*.wav` (blocks `reserveFileSpace` re-open O_RDWR; the engine keeps writing
  through its already-open fd) + deleting APFS clones / guarded space. After Stop `finalize()`
  released the tail (**172 GiB free**). On Linux `fallocate(0, KEEP_SIZE, bytes)` does not
  accumulate (to verify/cover by a test).
- **Stopped channels in a concert take:** `finalize()` equalises every channel to the shortest
  (`minTotal`, `trimWavInPlace` in-place truncate; `ConcertRecording.cpp:2062-2100, 2240+`). The
  official session `concert-19-12-2026` finalised **`status: completed`**, 13 WAV × **1:42:15**
  (294 478 672 frames, 883 436 016 B; `take.trimmed` 278 008 832 frames = **1:36:32** cut from the
  active channels), `durationSec 6134.972`; `record.json` / `journal.jsonl` / `studio` kept (Edit
  saved at close).
- **Rescue (APFS clones)** taken before Stop preserved the 9 active channels in full:
  572 349 264 frames = 11923.94 s = **3:18:43.94** (~2.9 s shorter than max raw 572 487 504);
  `04_tom2` 304 254 800 (6338.64 s), `06_mic` 294 541 136, `07_git` 294 478 672, `08_bass`
  294 587 216.
- **Full session built** `~/concerts/concert-19-12-2026-full/` (`python-audio-dev`): 10 channels
  (`01_bd, 02_dro, 03_tom1, 04_tom2` [304 254 800 frames + 268 094 464 zeros to 572 349 264, byte
  exact to the boundary], `05_tom3, 06_aux_l, 07_aux_r, 08_hat_l, 09_hat_r, 10_efir_mic`), every
  WAV mono / 48 kHz / 24-bit, **572 349 264 frames** (1 717 048 576 B, dataOffset 784);
  `record.json` v3 `completed` (new sessionId, slug `concert-19-12-2026-full`, `files[]` sha256,
  `clips[]` 10, `durationSec 11923.943`, `degradedReason: null`); headless
  `--open-project ~/concerts/concert-19-12-2026-full --verify` → exit 0, `ok: true`, tracks 10,
  clips 10/10 resolved, 1 warning (bare recording root). The originals `concert-19-12-2026` and
  `concert-2026-12-12` were not modified (sha/mtime). Note: `efir_mic` is kept as a channel
  (near-silence in samples; owner decision — kept).
- **Cleanup (2026-12-20):** deleted `_rescue_concert-19-12-2026-{2056,final-221922,live,live.new}`,
  `.DS_Store` in `concerts`, temp guard/watcher scripts, old `$TMPDIR` probe-out / `r5-stem*` /
  `r6-pg-stems` / `raw-radio-studio`; ~4 GiB freed in fact (APFS clones shared extents);
  `~/concerts` **96G → 49G**, free **172 GiB**. Remaining: `concert-19-12-2026-full` **16G**,
  `concert-19-12-2026` **11G** (official trimmed, candidate for deletion after the owner's
  decision), `concert-2026-12-12` **19G** (do not touch), `lissa-day-041226` 1.8G,
  `rap-061226-*` ~1.2G (old tests, deletion candidates), `_acceptance` 80K, `projects`,
  `.record-studio`, `studio`, `_trash`.
- Manual checklist for the hotfix regression — [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md)
  (hotfix section).

**Hotfix implementation — branch `feat/recorder-hotfix`, `d1a2588` + fix `6de3bc3` → merge `5bec73a` (delivered):**
- **FR-CAP-30 — prealloc delta + tail release (implemented):**
  - `reserveFileSpace(file, reservedBefore, deltaBytes)`: macOS `fcntl(F_PREALLOCATE)` +
    `F_PEOFPOSMODE` with `fst_length = delta` (exactly the delta) and `F_ALLOCATEALL` instead of
    `F_ALLOCATECONTIG` (on APFS the contiguous attempt could return success with a partial
    `fst_bytesalloc`); Linux `fallocate(FALLOC_FL_KEEP_SIZE, 0, reservedBefore + delta)` —
    idempotent total; `segment.reservedBytes` grows only on success; Windows no-op. Pure
    planner `concertguard::planPreallocStep` in `src/studio/ConcertGuards.h`: low-water
    `step/4`, top-up to `written + step` (5 min) instead of `reserved += step` at 75 % (4/3
    overshoot).
  - `reclaimFilePrealloc()` is called (best-effort) on **every** channel in `assembleChannel`
    (single rename/trim + multi-segment assembly): a plain `ftruncate(size)` does not free blocks
    past EOF on APFS; `ftruncate(size + 1)` → `ftruncate(size)` does (SHA-256 unchanged; verified
    on APFS/Linux; Windows no-op). **Review fix `6de3bc3`:** a failure to `open()`/`fstat()`/first
    `ftruncate` only adds a warning — the channel stays `completed`, bytes intact; fail-closed
    only if the size is left at `size + 1`; test `concert finalize keeps the channel when the
    prealloc tail cannot be reclaimed (best effort)` (read-only take → `completed`, SHA matches,
    warning `Could not open … left intact`); `ConcertGuards.h` comment fixed (initial target vs
    `written + step`); test nit fixes (maxTail `== want`, `<= 900 s * rate = 129 600 000 B`,
    `* 13 <= bytesForSeconds(13, 900)`, SHA compared with the reference before prealloc/finalize,
    `size + 64 KiB` threshold).
  - **Measurements (author, `[прогон]`):** mac 2 × 60 s before finalize `size = 14 504`,
    `allocated = 8 658 944` → after finalize `16 384`; Linux after finalize `16 384`; growth mac
    `written = 32 400 301`, `reserved = 75 600 301`, `allocated = 75 612 160` (Linux
    `75 603 968`); 2-hour simulation: max tail **15 min/channel** (`129 600 000 B`), 13 channels
    ≈ **1.569 GiB** (steady-state growth ≤ one 5-min step per channel).
  - Tests (new): unit `concert prealloc planning reserves only the delta and keeps a bounded tail
    (FR-CAP-30)`, `concert finalize releases the preallocated tail on every channel (FR-CAP-30 /
    FR-FILE-08)`, `concert finalize releases preallocated tails on the multi-segment path
    (FR-CAP-30)`, `concert prealloc growth reserves only the delta on a real file (FR-CAP-30)`.
- **FR-CAP-31 — stopped-channel lock (implemented):**
  - The lock is active for the whole lifetime of an active `concertRecorder`
    (`beginConcertRecording`/Open → finalize) and lifted after finalize;
    `Session::isConcertChannelLocked()` / `concertChannelLockedMessage()`
    (`src/studio/ConcertGuards.h`, pure `concertguard::channelLockActive` /
    `modelChangeAffectsChannelRecording`).
  - Refused while locked: `setInputTrackModel` (diff on enabled/armed/role/hardwareInput,
    add/remove input/track, `track.inputHardware`/`armed`), `setTrackArmed(index, false)`
    (re-arm `true` is the internal setup path), `setTrackInputMapping`, `removeInput`,
    `removeUnusedInputs`, `removeAudioTrack`, `addAudioTrack`, `createTrackFromInput`,
    `convertTrackToMidi`, `updateRoutingSend(REC)`. `adoptConcertInputModel` in `begin` is the
    internal bypass.
  - Allowed: transport Stop, trim, mute/solo, pan/gain, markers, MON/MAIN routing, track rename,
    model volume/pan, take history.
  - UI: `InputsTracksPanel` reloads/rebuilds the model and reports the localised status;
    `MixerPanel`/`MainComponent` use `src/ui/SessionStatusText.h`. Code: `src/studio/
    ConcertGuards.h`, `src/ui/SessionStatusText.h`.
  - **Undo/redo under the lock (`6de3bc3`):** `Session::undo()/redo()` return false with the
    locked error while locked (the undo stack is not touched); `beginConcertRecording` after
    setup calls `clearUndoHistory()` + `beginNewTransaction()` (the plan is not undoable — after
    finalize an undo of a marker edit cannot remove tracks/mapping);
    `MainComponent::undoEdit()/redoEdit()` show the localised `Concert_ChannelLockedStatus`.
  - New EN/RU key (only one): `Concert_ChannelLockedStatus` — `During a concert take every
    channel records until Stop; stopping one channel would trim the others.` / «Во время
    концертной записи все каналы пишутся до Stop; остановить отдельный канал нельзя - это
    обрежет остальные.»).
  - Tests: unit `concert guards: lock lifetime and channel-affecting model diffs (FR-CAP-31)`;
    integration `concert recording: the channel lock refuses stopping or remapping channels
    until finalize (FR-CAP-31)` — extended by `6de3bc3` to **108 assertions** (canUndo==false
    after begin, undo/redo false under lock, transport not stopped, after finalize no tracks/
    mapping lost); UI integration `Inputs/Tracks panel: a concert lock refusal restores the
    controls and reports the locked status` (29 assertions).
  - **Local numbers (author, `[прогон]`):** on `d1a2588` — Mac fast-set 3/3, `check_ui_ascii.py
    src --i18n` OK, `add_test = 12`; Linux 105 Release — unit 226 / 83 969, full `ctest -C
    Release` 12/12 (353.89 s). On **`6de3bc3`**: Mac fast-set 3/3; unit prealloc/guard 5 cases /
    183 assertions; targeted integration channel-lock **108/108**, panel **29/29**; Linux
    Release — unit **227 / 83 921**, channel-lock 108/108, panel 29/29, `--i18n` OK,
    `add_test = 12`. **Gate 2 on `6de3bc3`:** Release **12/12** (`352.61 s`), ASan **12/12**
    (`401.86 s`) on 105 (first ASan failed on a stale `test_studio.cpp.o` built against the
    removed `Concert_ChannelLocked` enum — not a code defect; after rebuild 12/12).
- **Open follow-ups (not blockers):**
  - `setRoutingModel` (matrix preset) is not blocked (REC cells of the matrix are audit-only and
    do not drive the recorder engine; add a diff-guard if REC becomes functional);
  - `reclaimFilePrealloc` changes the size `size → size + 1 → size` (safe on APFS/Linux, SHA
    unaffected; Windows no-op);
  - full integration cannot run on a Mac (CoreAudio headless) — the new integration tests ran on
    the Linux 105 box;
  - the rescue/full-session path is operator tooling, not code.
- **After merge:** balance of the queue — owner acceptance of the installed build (`061a89e`) →
  P2 → P4 → P5 → P0.5b → package R → agent; macOS runner fix — after the concert, separate line;
  cleanup candidates (`concert-19-12-2026`, `lissa-day-041226`, `rap-*`) — only on the owner's
  decision.

### 5.4z P2-1a automation core — **delivered (FR-AUT-1/2/5/7 partial; merge `f95bbd2`, 2026-12-21)**

> **Status (2026-12-21): delivered in `main`.** Branch `feat/p2-1a-automation-core` from `main`
> `2c21da3` — commits `8e5cad0` (`feat(studio): automation core — track pan, master volume/pan,
> linked-pair curves, master mute wins, orphan curve warning (P2-1a)`) + fix `b8fd611`
> (`fix(studio): P2-1a review fixes — invertible pair pan, shift-space pair offset, static setter
> curve guards, pair member rejection`) → **merged `f95bbd2`** (`merge: P2-1a automation core —
> track pan, master volume/pan, linked-pair curves, master mute, orphan warning`; `--no-ff
> --signoff`). Delta review on `b8fd611` — `approve with comments` (no blockers/majors; open
> minor follow-ups below). **Gate 2 on `b8fd611`:** Release **12/12** `361.49 s`, ASan **12/12**
> `413.34 s` on 105 (gate on `8e5cad0` before the fix: `359.71 s` / `410.05 s` — not canonical).
> **Local facts:** unit **230 / 84 016**; integration `automation:*` **10/10 (422 assertions)**,
> regression 59/59 (2 088) / 67/67 (2 421); Mac fast-set 3/3, `check_ui_ascii --i18n` OK,
> `add_test = 12`. **Install:** no separate dmg for 1a (core API); P2 dmg/install — **DONE (devops, 2026-12-21):** build `f52f156` — dmg `3335bcd6…` (15 024 934 B, mtime 2026-12-21 18:37:34 MSK, verify VALID), бинарь `51fd6e04…` (32 420 704 B, `--version` 0.1.3, GUI не запускался) — installed — awaiting owner acceptance; rollback `…20261221T151534Z/` = прежняя `5bec73a`;
> the installed build `5bec73a` (`f1a69853…`/`76a148de…`) is unchanged, owner acceptance of
> `5bec73a` still pending. Docs `UX_AUTOMATION.md` and `MANUAL_TEST_P2.md` added in `main`
> (delivery commit).**
> **Next P2 sub-packages:** **1c** recipe v4 (`panAutomation[]`, `masterAutomation`,
> `pairAutomation[]`, pair by `pairId`) → **1b** modes `read/touch/latch/write` + write-on-move →
> **1d** lane UI (`Auto_*` keys) → **1e** verification/acceptance; **P2-2** plugin parameters
> later.

- **`src/studio/AutomationMap.h` (pure, JUCE-core only; FR-AUT-1/2):** `Parameter{Volume,Pan}`,
  `Point{timeSeconds,value,curve}`; `decibelsToFaderPosition` / `faderPositionToDecibels`
  (bit-exact `AudioUtilities`, `volScaleFactor = 20`); `valueToCurveValue` / `curveValueToValue`;
  `valueToNormalised` / `normalisedToValue` (pan −1..+1 ↔ 0..1; volume fader position);
  `clampValue` / `clampCurve`; `validatePoints` (empty list, NaN/Inf, time < 0, backwards time,
  value range, curve −1..1; duplicate times allowed as legacy); `pairPanBase` /
  `expandPairPan` / `collapsePairPan` (collapse reads a non-saturated member; base −1 first / +1
  rest / 0 single; round-trip `s ∈ [−1, 1]`, lead = any member; fallback 0 at the edges).
  **Correction FR-AUT-2:** the curve is `AutomatableParameter::getCurve()` — one curve per
  parameter; `AutomationCurveList::addCurve` is the clip-modifier list, not this model.
- **Session API (message thread):** `AutomationParameter` / `AutomationPoint` aliases
  (`automation::Parameter` / `automation::Point`); generic `setTrackAutomation` /
  `clearTrackAutomation` / `offsetTrackAutomation` / `getTrackAutomation`,
  `setMasterAutomation` / `clearMasterAutomation` / `offsetMasterAutomation` /
  `getMasterAutomation`, `setPairAutomation` / `clearPairAutomation` / `offsetPairAutomation` /
  `getPairAutomation`; legacy `set/clear/offset/getTrackVolumeAutomation` + fader gesture methods
  kept as wrappers (previous undo wording/errors). Parameters: track volume (`volParam`, fader
  position 0..1), track pan (`panParam` −1..+1), master volume (`Edit::getMasterSliderPosParameter`),
  master pan (`getMasterPanParameter`). One undo transaction per set/clear/offset (`Track pan
  automation`, `Clear track pan automation`, `Offset track pan automation`, `Master volume
  automation`, `Master pan automation`, `Pair volume automation`, `Pair pan automation`), one
  `save()` at `persist=true` (`persist=false` writes nothing), `notifyChanged`,
  `restartPlayback` / `updateToFollowCurve`.
- **Linked pair (FR-AUT-1):** pair = `LinkedTrackGroup`. Volume — one dB curve on every member.
  Pan — shift/balance (`expandPairPan`: `clamp(base_i + shift)`, base −1 first / +1 rest / 0
  single), canonical read via `collapsePairPan` from the non-saturated member, timing/curve from
  `leadTrackIndex` (works with the second member as lead). `offsetPairAutomation` works in shift
  space (pan shift clamp −1..+1, volume dB −60..+12), then re-expands all members. Generic
  `set/clear/offsetTrackAutomation` on a pair member is refused: `Track belongs to a linked pair;
  use the pair automation API.` **Exception:** legacy `*TrackVolumeAutomation` remains available
  to members for compatibility (per-member recipe conflict closed by recipe **v4**, P2-1c).
  `setLinkGroupGainDb` / `setLinkGroupPan` are no-ops for a parameter with an active curve (trim
  through pair offset).
- **Master mute wins:** `masterMuted` is the source of truth (`idMasterGain` / `idMasterMuted` in
  the Edit state); `applyMasterGain` no longer writes −100 dB into the volume plugin; mute is
  implemented by zeroing the master buffer in the master-chain `MonitorLimiterPlugin`
  (`rrsMasterMuted`, `setMasterMuted` / `isMasterMuted`, `FloatVectorOperations::clear` before the
  enabled/render checks, RT-safe) — works in monitoring and offline render; FR-LIM-5 is not violated
  (without mute the limiter / 0 dBFS clamp is still bypassed in render; mute reached render via
  −100 dB before too). `setMasterMute(true)` is fail-closed: if the limiter node cannot be created
  (insert limit 16 / insert failure) → false + `lastError = "Could not create the master mute node
  in the master chain."`, `masterMuted` stays false. `syncMasterMuteToPlugin` /
  `loadMonitorLimiterState`.
- **Static setter guards:** `setTrackPan` / `setMasterPan` / `setTrackGainDb` do not write
  `setParameter` while `hasAutomationPoints()` (the engine would move a single-point curve's
  point) — they call `updateToFollowCurve(playhead)` without undo/save; without a curve — as
  before. **`MixRecipeApply`:** empty `automation[]` entries are cleared in a pre-pass before
  `tracks[].gainDb` (otherwise the «clear curve + set fader» scene broke).
- **Orphan curves (FR-AUT-7):** `warnAboutOrphanAutomationCurves()` on `createOrOpenEdit` scans
  `AUTOMATIONCURVE` in `edit->state` (incl. clip-plugin parameters and legacy `name`), adds
  `warning: ignored orphan automation curve for missing parameter '<paramID>'` — does not delete,
  does not fail; the ghost survives save. Aggregate/key `Auto_OrphanIgnored` — P2-1d follow-up.
- **Undo/redo fix:** `refreshAutomationAfterUndoRedo()` in `undo/redo` refreshes parameters and
  pre-syncs the `parameters` property without UM (Tracktion `flushState` otherwise creates an
  empty explicit-value transaction and wipes redo); stray-undo test. Internal Tracktion format —
  re-check when the pin is updated.
- **Decisions/defaults:** automation mode is **per target** (`Track::automationMode`; a track's
  volume and pan share one mode; master track separately) — FR-AUT-3 corrected, implemented in
  **P2-1b**; recipe **v4** (fields `panAutomation[]`, `masterAutomation`, `pairAutomation[]`,
  pair by `pairId`) — **P2-1c**; lane fixed **64 px**, master lane, snap app-setting
  `ui.automationSnap` off/0.1/0.25/1 s — **P2-1d**; write-on-move/modes — **P2-1b**; P2-2
  plugin parameters — outside P2-1. Keys `Auto_*` (`UX_AUTOMATION.md` §5) are projected — not in
  code until P2-1b/P2-1d.
- **Tests/numbers (author, `[прогон]`):** unit **230 / 84 016** (new `automation map: volume…`,
  `…pan…`, `…validation and linked-pair pan expansion…`); integration `automation:*` **10/10
  (422 assertions)**, regression 59/59 (2 088) / 67/67 (2 421); covered: round-trip/undo/redo/
  `persist=false`/offset/clamp/errors for track pan & master; linked pair (incl. lead=second,
  offset at edges); master mute render + reopen/unmute + fail-closed; orphan (legacy `name`/clip);
  static setters preserve curves; stray undo; pan/master renders ≥ 1 dB RMS; legacy volume/recipe/
  scenes green; `check_ui_ascii --i18n` OK; `add_test = 12`; Mac fast-set 3/3. **Gate 2 on
  `b8fd611`:** Release **12/12** (`361.49 s`), ASan **12/12** (`413.34 s`) (gate on `8e5cad0`
  before the fix: `359.71 s` / `410.05 s` — not canonical).
- **Open follow-ups (review `approve with comments`, not blockers):** `offsetPairAutomation` no-op
  still writes undo/save (compare `shifted == canonical` before the transaction); duplicate
  `automation[]` per track (late empty pre-pass skip — compare with the current curve / reject
  duplicates); static gain under a curve is not stored → capture/`exactFormChanged` must use the
  curve-driven `getTrackGainDb` (decide in recipe v4 / 1c: don't store or keep static separately);
  legacy volume divergence on a pair (canonical with the lead; offset on a non-lead errors — 1c);
  reopen `idMasterMuted=true` without the limiter is fail-open (reset/warning); `Session.h:3024`
  wording; pan-collapse by index without time comparison; orphan aggregate/`Auto_OrphanIgnored`
  (1b/1d); `setTrackGainDb`/`setTrackPan` guard changes trim behaviour under a curve (trim only
  through offset) — documented in `USAGE`/`MIXING_GUIDE`; `MixRecipeApply` pre-pass duplicates.
- **Part of these follow-ups is closed in P2-1c (delivered `08f37c4`, §5.4z2):**
  `offsetPairAutomation` no-op at a clamped shift (no undo/save), duplicate `automation[]`
  rejected (parser + apply), reopen `idMasterMuted=true` without the limiter fail-closed (reset +
  warning), `Session.h:3024` comment fixed.
- **Manual checklist** — [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md) (1a part); UX spec —
  [`UX_AUTOMATION.md`](UX_AUTOMATION.md) (statuses synced: 1a core delivered; UI/modes/recipe —
  following sub-packages).

### 5.4z2 P2-1c recipe v4 — **delivered (FR-AUT-1/2/7 partial; merge `08f37c4`, 2026-12-21)**

> **Status (2026-12-21): delivered in `main`.** Branch `feat/p2-1c-recipe-v4` from `main`
> `f7e73a7` — commit `85f0e63` (`feat(studio): recipe v4 — pan, master and pair automation
> (P2-1c, FR-AUT-1/7)`) → **merged `08f37c4`** (`merge: P2-1c recipe v4 — pan, master and pair
> automation`; `--no-ff --signoff`). Review `approve with comments` (no blockers/majors; open
> minor follow-ups below). **Gate 2 on `85f0e63`:** Release **12/12** `363.30 s`, ASan **12/12**
> `415.24 s`. **Local facts:** unit **231 / 84 201** (`mix recipe v4` unit 185 assertions);
> integration `mix recipe v4:*` **2/2 (196)**, `automation:*` **12/12 (472)**, regression recipe
> v1–v3/scenes/`clipEdits`/plugin transfer passed; Mac fast-set 3/3, `check_ui_ascii --i18n` OK,
> `add_test = 12`. Pre-existing Mac failure `bypass: autosave lifts and restores the monitoring
> bypass` (`test_integration.cpp:27295`) is not a regression (fails on the base/old 105 too).
> **Install:** no separate dmg for 1c; P2 dmg/install — **DONE (devops, 2026-12-21):** build `f52f156` — dmg `3335bcd6…` (15 024 934 B, mtime 2026-12-21 18:37:34 MSK, verify VALID), бинарь `51fd6e04…` (32 420 704 B, `--version` 0.1.3, GUI не запускался) — installed — awaiting owner acceptance; rollback `…20261221T151534Z/` = прежняя `5bec73a`; ранее `5bec73a`
> (`f1a69853…`/`76a148de…`) is unchanged; owner acceptance of `5bec73a` still pending.**
> **Next P2 sub-packages:** **1b** modes `read/touch/latch/write` + write-on-move → **1d** lane
> UI (`Auto_*` keys) → **1e** verification/acceptance; **P2-2** plugin parameters later.

- **Schema (`MixRecipe.h`):** `schemaVersion = 4`; parser accepts `1..4`; v4-only fields are
  rejected in `<4` (`requires version 4`, `expected 1 .. 4`); the writer stays minimal
  (v1/v2/v3 byte-identical; v4 written only when a v4 field is present — `needsVersion4`/
  `effectiveVersion`). New fields: `panAutomation[]` `{trackIndex, points[{time, pan −1..+1,
  curve −1..+1}]}` (empty `points` = clear); `masterAutomation { volume: {points[{time, db,
  curve}]}, pan: {points[{time, pan, curve}]} }` (empty `{}` rejected; absent sub-object = leave
  untouched; `points: []` = clear); `pairAutomation[]` `{pairId, optional?: bool, volume?:
  {points db}, pan?: {points pan}}` (`pairId` non-empty trimmed, duplicates rejected, `optional`
  strictly bool, at least one of `volume`/`pan`; point validation shared with volume/pan helpers —
  finite, `time >= 0`, non-decreasing, ranges/NaN/Inf; strict unknown keys). **Duplicates of
  `automation[]` (trackIndex), `panAutomation[]` (trackIndex) and `pairAutomation[]` (pairId) are
  rejected** — for `automation[]` this is a tightening for v1–v3 as well (was last-wins; no
  fixtures had duplicates).
- **Capture (`Session::captureMixStateAsRecipeJson`):** a linked pair writes its volume/pan once
  in `pairAutomation[]` (`pairId`, `optional: true`); members are NOT duplicated in
  `automation[]`/`panAutomation[]`; legacy per-member volume in `automation[]` only when the pair
  has no volume curve; non-pair tracks: volume → `automation[]`, pan → `panAutomation[]`; master
  → `masterAutomation` (only non-empty curves); pairs without curves are not written; old scenes
  / `mix.json` without new curves stay v3 (not rewritten).
- **Apply (`MixRecipeApply`):** phase 1 before any mutation — `panAutomation` of a link-group
  member is always an error; `automation[]` of a member plus `pairAutomation[].volume` of its
  pair is an error (FR-AUT-1; legacy volume without pair volume is allowed for v3 compatibility);
  unknown `pairId`: `optional: true` → warning + skip, else error; duplicates → error; phase 2
  after volume automation through the P2-1a API (`setTrackAutomation` Pan / `setMasterAutomation`
  / `setPairAutomation`, `persist = false`), one save at the end when anything changed; exact
  same-curve no-op; `automationChanged`/`anythingChanged`/`exactFormChanged`/`onlyExternalRecipe`
  account for the new fields; `Outcome` gains `panAutomation`/`masterAutomation`/`pairAutomation`
  counters (not printed in `mix applied:`/toast — optional follow-up); repeat is idempotent;
  `--apply-mix`/`MixFileModel.h` accept v1..v4; scenes work.
- **Cheap P2-1a fixes included:** `offsetPairAutomation` no-op at a clamped shift (no undo/save/
  notify); duplicates of `automation[]` rejected (parser + apply); `loadMonitorLimiterState`/open
  fail-closed — if `masterMuted == true` and the mute node (limiter) was not created,
  `masterMuted` is reset + studio warning (no fail-open); `Session.h:3024`/capture comment fixed.
- **Tests/numbers (author, `[прогон]`):** unit **231 / 84 201** (new `mix recipe v4` unit:
  **185 assertions** — parse/write/reject in `<4`/minimal version/NaN/`MixFileModel` v4);
  integration: 4 new tests (v4 pan/master; pair+conflicts; offset no-op+duplicates; reopen mute
  fail-closed) — `mix recipe v4:*` **2/2 (196)**, `automation:*` **12/12 (472)**, regression
  recipe v1–v3/scenes/`clipEdits`/plugin transfer passed; Mac fast-set 3/3, `check_ui_ascii
  --i18n` OK, `add_test = 12`. Pre-existing Mac failure `bypass: autosave lifts and restores the
  monitoring bypass` (`test_integration.cpp:27295`) is not a regression (fails on the base and
  old 105 too). **Gate 2 on `85f0e63`:** Release **12/12** (`363.30 s`), ASan **12/12**
  (`415.24 s`) on 105.
- **Open follow-ups (review, not blockers):** pair capture canonical with the lead — when legacy
  per-member volume / non-lead pan differs from the curve it is silently dropped without a
  warning (legacy fader-trim on a pair member still moves only its curve; guard/warning —
  1b/next); tolerance `sameAutomationPoints` 1e-4 vs `MixRecipeApply` 1e-6 (tag as follow-up or
  fix in 1b); `Outcome` counters not in `mix applied:`/toast; sparse optional unknown pair still
  saves (like clip fields — ok); `pairAutomation` before the cue-return filter (exotic);
  `MixRecipeApply.h` style; stale «v1/v2 recipe» comments in `MixRecipe.h`.
- **UX/checklist** — [`UX_AUTOMATION.md`](UX_AUTOMATION.md) §8 (recipe v4 — 1c delivered);
  [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md) `[1c]` checks.

### 5.4z3 P2-1b modes/write-on-move — **delivered (FR-AUT-3/4/5; merge `1fdc21e`, 2026-12-21)**

> **Status (2026-12-21): delivered in `main`.** Branch `feat/p2-1b-modes-write` from `main`
> `03f9712` — commits `110f773` (`feat(studio): automation modes and write-on-move (P2-1b,
> FR-AUT-3/4/5)`) + fix `5e77759` (`fix(studio): P2-1b review fixes — master latch only when
> recorded, pass dirty by open actions`) → **merged `1fdc21e`** (`merge: P2-1b automation modes
> and write-on-move`; `--no-ff --signoff`). Delta review **`approve with comments`** on `5e77759`
> (M1/M2 closed; minor follow-ups below). **Gate 2 on `5e77759`:** Release **12/12** `371.60 s`,
> ASan **12/12** `421.95 s` (gate on `110f773` before the fix: `366.91 s`/`421.01 s` — not
> canonical). **Local facts:** unit **233 / 84 450**; integration `automation:*` **20/20 (737)**,
> regression 47/47 (2 454)/13/13 (553); Mac fast-set 3/3, `check_ui_ascii --i18n` OK, `add_test =
> 12`. **Install:** no new dmg for 1b — dmg/install DONE (devops, 2026-12-21: f52f156, dmg `3335bcd6…`, бинарь `51fd6e04…`, awaiting owner acceptance) (facts in a separate docs commit); installed build
> `5bec73a` (`f1a69853…`/`76a148de…`) is unchanged; owner acceptance of `5bec73a` still pending.**
> **Next P2 sub-package:** **1d** lane UI (`Auto_*` keys, mode selectors, live pass area, pair
> strip FR-MX-4; FR-AUT-6) → **1e** verification/acceptance; **P2-2** plugin parameters later.

- **Modes (FR-AUT-3, per-track):** `src/studio/AutomationModes.h` (pure header, 1:1
  `te::AutomationMode` — `Mode{read,touch,latch,write}`, `modeName`/`modeFromString`,
  `writesOnValueChange(playing, mode, isRecording)`); `AutomationScope{track,master}`; Session API
  `getAutomationMode(track)`/`setAutomationMode`, `get/setMasterAutomationMode`,
  `isAutomationRecording(...)`/`isMasterAutomationRecording()`, `getAutomationValue(...)`,
  `isAutomationWriteActive()`; default `read`; persisted in the Edit (`Track::automationMode` /
  `getMasterTrack()->automationMode`), `persist=false`, equal value no-op; one undo `Automation
  mode`; changing the mode never destroys points; refused during a pass; on open
  `setReadingAutomation(true)` + `setWritingAutomation(true)` (a foreign Edit with
  `automationRead=false` does not disable reading).
- **Write-on-move (FR-AUT-4):** `beginAutomationWrite(scope, track, param, error, persist=true)` /
  `updateAutomationWrite` / `endAutomationWrite`: one pass = one undo transaction **`Automation
  pass`**, one save at the end when `persist=true` and actual actions happened (`dirty` =
  `um.getNumActionsInCurrentTransaction() > 0`), empty pass — no undo/save; writing through the
  engine (`AutomatableParameter::parameterChangeGestureBegin/End` + `setParameter`, commit/flush
  10 Hz; `AutomationRecordManager::setParameter` does not exist in Tracktion 3.5 — fact);
  punch-out: `touch`/`write` at gesture end, `latch` until transport stop (pass closed in
  `stop()`/`pause()` and the 10 Hz timer); `write→latch` for a track is done by the engine, for
  the master mirrored by Session only when the master actually wrote (`masterPunchedIn`),
  otherwise the mode stays and the empty pass is not dirty; undo/redo/close/createOrOpenEdit reset
  the pass; calls outside a pass / after stop are safe; `restoreTransportAfterOfflineRender` opens
  the pass before `transport.play` (guard moved into `Session::play()`); while `isRecording()`
  (concert/studio take) the write API is refused and `writingAutomation` is suspended/restored;
  after a pass `refreshAutomationAfterUndoRedo`.
- **Read + play + curve:** track volume — the existing trim path; track pan / master volume/pan —
  the generalized offset gesture `beginAutomationOffsetGesture` / `offsetAutomation` /
  `endAutomationOffsetGesture` (one undo `Offset <scope> <param> automation`, one save per drag;
  legacy `begin/endTrackVolumeAutomationGesture` are wrappers); no curve / outside playback —
  static setter (+ hint `Auto_NotPlayingHint`).
- **Linked pair:** write-on-move / offset for a member is refused (`Track belongs to a linked
  pair; use the pair automation API.`); legacy `offsetTrackVolumeAutomation` untouched
  (1a-compatibility); pair strip/pair mode — follow-up **FR-MX-4** (1d/later). **Update
  2026-12-27 (merge `8b836d4`, §5.4z12):** Read+play fader/pan/fader-wheel trim of a pair member
  now trims the pair curve via the pair offset gesture (FR-MX-4 partial); write-on-move for a
  pair member is still refused.
- **MixerPanel:** fader/pan of a track and of the master (drag + wheel with 400 ms debounce):
  `isPlaying && mode != read` → write gesture (touch/latch/write); `read + curve` → volume track
  trim / pan-master offset gesture; no playback / `isRecording` → static setter (+
  `Auto_NotPlayingHint`); double-click in a write mode goes through the gesture; WR badge
  `Auto_BadgeWrite` (`WR` / `ЗАП`); stop during a drag — the already closed pass counts as
  success (no false `Auto_WriteFailed`); master mute/limiter/ceiling/send/trim/pan are untouched.
- **New EN/RU keys (4):** `Auto_BadgeWrite` (`WR` / `ЗАП`), `Auto_NotPlayingHint`,
  `Auto_WriteFailed`, `Auto_PassRecorded` (match `UX_AUTOMATION.md` §5.1 #2/32/34/35; the rest of
  `Auto_*` stay projected for 1d).
- **Tests/numbers (author, `[прогон]`):** unit **233 / 84 450** (`automation modes:*`, `ui text:
  automation write*`); integration `automation:*` **20/20 (737 assertions)**, regression 47/47
  (2 454) / 13/13 (553); covered: modes/reopen/persist/undo, force read/write flags, touch/write
  pass + one undo + undo the whole pass + redo, `write→latch` (track/master), latch until stop,
  read does not write, offset pan/master one undo, `persist=false`, `isRecording` guard, pair
  refusal write/offset, M1/M2 regressions, offline render resume, second undo, update outside a
  pass/stop. Mac fast-set 3/3, `check_ui_ascii --i18n` OK, `add_test = 12`. Gate on `110f773`
  before the fix: `366.91 s`/`421.01 s` — not canonical. **Gate 2 on `5e77759`:** Release **12/12**
  (`371.60 s`), ASan **12/12** (`421.95 s`) on 105.
- **Open follow-ups (not blockers):** pair write-on-move/offset gesture + pair strip (FR-MX-4,
  1d/later); offset gesture pan/master is relative from the press point (no jump-to-click; track
  volume — old jump-trim); playback bypassing `Session::play()` can start Write punch-in outside a
  pass (documented in `Session.h`); GUI WR/live pass area — 1d; pair-mode/strip auto-tests — 1d;
  M1/M2 nits (`punchesOutOnGestureEnd`/`modeAfterGesturePunchOut` test-only; double-click in write
  mode handles the result).
- **Docs/checklist** — [`UX_AUTOMATION.md`](UX_AUTOMATION.md) §4.1–4.3/§8; [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md)
  `[1b]` checks.

### 5.4z4 P2-1d lane UI — **delivered (FR-AUT-6; merge `f52f156`, 2026-12-21)**

> **Status (2026-12-21): delivered in `main`; Bézier handles follow-up (two handles in/out per selected point) delivered merge `3b8f2a5`, 2026-12-28 — §5.4z14; 0.1.9 polish (merge `d12f43c`, 2026-12-29 — §5.4z15) closed the automation review nits C1–C8 (single `getPairAutomation`, readout cache reset, one hit-test per click, pair fallback/bypass, dead `shapeHandleSideName`, tie-break documented + unit, hover `selectedPoint`, pure drag helpers); still open: FR-MX-4 pair write-on-move/mode/pair strip, cursors UX §3.3.** Branch `feat/p2-1d-lane-ui` from `main` `689e42c`
> — commit `ef80e71` (`feat(studio): automation lane UI — layout, points, snap, badges, Auto_*
> keys (P2-1d, FR-AUT-6)`) + fix `553e40c` (`fix(studio): P2-1d review fixes — engine bezier
> parity, badge reserves B/FX, idle cache gating`) → **merged `f52f156`** (`merge: P2-1d automation
> lane UI — lane, point editing, snap, Auto_* keys`; `--no-ff --signoff`). Delta review
> **`approve with comments`** on `553e40c` (M1/M2 closed — engine Bézier parity test 75 assertions;
> minor follow-ups below). **Gate 2 on `553e40c`:** Release **12/12** `370.91 s`, ASan **12/12**
> `427.92 s` (gate on `ef80e71` before the fix: Release 12/12 `370.24 s`, ASan 11/12 —
> `playback_selftest` flake, passed on `553e40c` — not canonical). **Local facts:** unit **241 /
> 183 835**, integration `automation:*` **24/24 (1006)** (incl. engine-parity 75 assertions),
> regression **75/75 (2 702)**, Mac fast-set 3/3, `check_ui_ascii --i18n` OK, `add_test = 12`.
> **P2-1 (1a+1b+1c+1d) is in `main`.** **Dmg/install — DONE (devops, 2026-12-21):** build `f52f156` (P2 1a–1d + всё ранее) —
> dmg `3335bcd6…` (15 024 934 B, mtime 2026-12-21 18:37:34 MSK, hdiutil verify VALID), бинарь
> `51fd6e04…` (32 420 704 B, `--version` 0.1.3, quarantine снят, GUI не запускался) —
> **installed — awaiting owner acceptance**; rollback `…20261221T151534Z/` = прежняя `5bec73a`
> (`f1a69853…`).** **Next:** **P2-1e** (extra tests / verification / acceptance of P2, manual checklist
> `MANUAL_TEST_P2.md`) → **P2-2** plugin parameters later.

- **Pure headers:** `src/ui/AutomationLaneLayout.h` — stack rows: lane **64 px** (header 22 +
  curveBand 38 + 4 padding) under the selected track + master lane at the bottom; gutter 112 px;
  header-controls/hit zones; time↔x via `TimelineMapping`, value↔y by the fader law / pan; point
  hit **9 px**, Bézier handle **8 px**; engine-compatible Bézier/`getValueAt`/`getBezierHandle`;
  regression: `computeLaneRects`/`laneIndexAtY`/`maxScrollOffset`/`scrollOffsetY`/
  `visibleLaneRange` unchanged without lanes. `src/ui/AutomationSnap.h` (`off/0.1/0.25/1 s`,
  grid from 0, Alt bypass). `src/ui/AutomationLaneModel.h` (settings keys `ui.automationLaneOpen`,
  `ui.automationMasterLaneOpen`, `ui.automationParam`, `ui.automationMasterParam`,
  `ui.automationSnap`; `LaneState`/enablement; add/move/delete/curve helpers; readout formatters;
  shape-drag).
- **Session point API (new in 1d):** `AutomationCurveTarget`; `addAutomationPoint`,
  `moveAutomationPoint`, `setAutomationPointCurve`, `deleteAutomationPoint`,
  `clearAutomationCurve`, `getAutomationPoints`, `hasAutomationTarget` — one undo transaction per
  action with the UX names, item-to-item, pair target; `getIgnoredOrphanAutomationCount()`;
  `getAutomationPassStartSeconds()` (live pass area).
- **MainComponent:** open/close lane (`AUTO` badge / `×`), lane follows the selected track +
  master lane, presets/scroll/zoom untouched; paint without reading `Session` in the frame (cache;
  30 Hz live poll copies only when `writeActive/recording`; cache `AutomationCacheKey`/
  `automationCacheDirty` — 10 Hz refresh without copies when the key is unchanged; no vector copy
  in paint — single preview point `pointAt`, flat branches); add (click/double-click), point
  drag (snap/Alt, Shift/readout/Esc, **one Session call / one undo on mouse-up**), delete
  (Delete/context), Bézier handle/Linear/Clear (one undo), Vol/Pan and mode switching (via
  `Session::setAutomationMode`/master), snap persists; live pass `WR`/area; orphan hint/status
  (`Auto_OrphanIgnored`/`Auto_OrphanLane`); empty state; `EditActionLock::lockedPanels` **6→7**
  (`"automation"`, unit test); busy scrim `Fx_BusyText`/`anyExportBusy`; `isRecording()` concert
  guard (write API refused, lane edits points); pair lane shows/edits the single pair curve via
  the pair API, **mode selector disabled / no live pair write** — FR-MX-4 follow-up.
- **MixerPanel:** `AUTO`/`WR` badges on track/master strips + click/tooltip (`Auto_Badge`,
  `Auto_BadgeTip`; WR from 1b); one `AUTO→WR` badge (old WR in the name row removed); narrow
  strips — fixed by `553e40c` (M2: `mixer_layout::layoutTrackFxRow` in `src/ui/MixerLayout.h`,
  reserve `bypassMin 12 + fxMin 14 + gaps`, `AUTO` hidden < 16 px, B/FX minimums kept; unit
  38/46/50/60/70/100; P3-2 regression closed); hover without `refreshTimelineWindow` per move;
  tooltips not on disabled/orphan.
- **i18n:** **35** new `Auto_*` keys (total **39**: 4 from 1b `Auto_BadgeWrite`/
  `Auto_NotPlayingHint`/`Auto_WriteFailed`/`Auto_PassRecorded` + 35 new: `Auto_Badge`,
  `Auto_ParamVolume/Pan/MasterVolume/MasterPan/PairVolume/PairPan`, `Auto_CaptionPair`,
  `Auto_ModeRead/Touch/Latch/Write`, `Auto_SnapOff/01/025/1`, `Auto_BadgeTip`, `Auto_LaneCloseTip`,
  `Auto_ModeTip`, `Auto_SnapTip`, `Auto_LaneHint`, `Auto_ShapeHandleTip`, `Auto_AddPointHere`,
  `Auto_DeletePoint`, `Auto_LinearShape`, `Auto_ClearCurve`, `Auto_PointAdded`,
  `Auto_PointDeleted`, `Auto_CurveCleared`, `Auto_ModeStatus`, `Auto_PointReadout`,
  `Auto_OrphanIgnored`, `Auto_OrphanLane`, `Auto_EmptyLane`, `Auto_RecordingLock`); EN verbatim
  from `UX_AUTOMATION.md` §5.1, RU in `UiTranslationsRu.cpp`, RU budgets unit.
- **Fix `553e40c` (review):** M1 — Bézier parity with the engine (`curve*2` in `bezierPoint` of both
  `curveValueAtCore`/`shapeHandleFor` branches; `bezierEnds` raw `curve`) + integration parity test
  `autocurve::valueAt` vs `te::AutomationCurve::getValueAt`, `shapeHandle` vs `getBezierHandle` for
  curve ±0.25/±0.5/±0.75/±1 (75 assertions); M2 — `mixer_layout::layoutTrackFxRow`
  (`src/ui/MixerLayout.h`): reserve `bypassMin 12 + fxMin 14 + gaps`, `autoWidth =
  jmin(jlimit(24,34,width/3), width - reserve)`, `AUTO` not drawn/clicked below 16 px, B/FX
  minimums kept on 38/46/50/60/70/100 (unit) — P3-2 regression closed; minors — bounds
  `selectedTrackIndex` after undo/redo with open lane, no-op `moveAutomationPoint`/
  `setAutomationPointCurve` without undo/save, cache `AutomationCacheKey`/`automationCacheDirty`
  (10 Hz refresh without copies when the key is unchanged; 30 Hz live poll copies only when
  `writeActive/recording`), paint without vector copy (single preview point `pointAt`, flat
  branches), one `AUTO→WR` badge (old WR in the name row removed), `Auto_PointReadout` reset after
  `mouseUp`, `nextIndexAfter >=` (duplicate times), removed `laneEmpty`/`isValidGrid`/duplicate,
  tooltips not on disabled/orphan, hover without `refreshTimelineWindow` per move, pair-lane
  comment.
- **Tests/numbers (author, `[прогон]`):** unit **241 / 183 835** (+8 cases; new engine-parity
  integration +75 assertions); integration `automation:*` **24/24 (1006 assertions)** (+4 cases),
  regression set 75/75 (2 702); Mac fast-set 3/3, `check_ui_ascii --i18n` OK, `add_test = 12`.
  **Gate 2 on `553e40c`:** Release **12/12** (`370.91 s`), ASan **12/12** (`427.92 s`) on 105 (gate
  on `ef80e71` before the fix: Release 12/12 `370.24 s`, ASan 11/12 — `playback_selftest` flake,
  passed on `553e40c` — not canonical).
- **Manual (not covered by autotests):** lane/badge visuals, drag, scroll/presets, context menu,
  live pass area, busy scrim, RU strings — `MANUAL_TEST_P2.md` `[1d]`.
- **Open follow-ups (review, not blockers):** threshold `AUTO` 16–23 px may clip text — simpler
  24/hide; strips < 54 px hide the badge (no lane entry); `automationCacheDirty` after a scene
  change with automation only — low risk; status/hover cosmetics; `curveValueAt` wrapper unused in
  `src`; pair lane — mode selector disabled / no live pair write (FR-MX-4 / pair strip); `paint`
  still builds `juce::Path` (like the existing one); GUI visuals/status after drag/undo — manual
  check; pair write-on-move/mode/pair strip — FR-MX-4 (pair fader/pan/wheel offset trim delivered
  2026-12-27, §5.4z12); offset gesture pan/master relative from the press
  point; playback bypassing `Session::play()`; open follow-ups 1a/1c/1b.
- **Docs/checklist** — [`UX_AUTOMATION.md`](UX_AUTOMATION.md) §8 (1d delivered; all 39 keys in
  code); [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md) `[1d]` / §3c (manual acceptance after the new
  build is installed).

### 5.4z5 P2-2a plugin parameter automation core — **delivered (FR-AUT-8 phase 2; merge `a666dee`, 2026-12-21)**

> **Status (2026-12-21): delivered in `main`.** Branch `feat/p2-2a-plugin-automation-core` from
> `main` `becd934` — commit `0ee88b9` (`feat(studio): plugin parameter automation core (P2-2a,
> FR-AUT-8)`) + test fixes `dcb3063` / `2b07f75` (UAF in a test only — parameter pointers reset
> before the first `session.close()`; not production code) → **merged `a666dee`** (`merge: P2-2a
> plugin parameter automation core`; `--no-ff --signoff`). Review **`approve with comments`** on
> `0ee88b9` (no blockers/majors; minor follow-ups below). **Gate 2 on `2b07f75`:** Release
> **12/12** `375.97 s`, ASan **12/12** `434.23 s` (ASan runs of `0ee88b9`/`dcb3063` failed on the
> test UAF — not production code). **Local facts:** unit **243 / 183 904**, integration
> `automation:*` **29/29 (1 450)**, regression **100/100 (4 846)**, Mac fast-set 3/3,
> `check_ui_ascii --i18n` OK, `add_test = 12`. **Installed build `f52f156` (`51fd6e04…`/dmg
> `3335bcd6…`) is unchanged — awaiting owner acceptance; a new dmg is built after 2b–2d / by
> decision.** **Next:** **P2-2b** write-on-move plugin parameters → **P2-2c** recipe v5 → **P2-2d**
> UI lane picker / FX ParamRow.

- **`src/studio/PluginParameterMap.h`:** normalized ↔ native through `NormalisableRange`;
  `validatePoints` (finite, time ≥ 0, ranges, family wording matching `automation::validatePoints`);
  **max 10 000 points**.
- **Session API:** `PluginParameterTarget` / `PluginParameterInfo`; listing builtin and external
  effect parameters on tracks (incl. return/bus) and the master —
  `getTrackPluginAutomatableParameters` / `getMasterPluginAutomatableParameters` (inactive and
  duplicate plugins skipped; protected `VolumeAndPan`/`LevelMeter`/`rrsMonitorLimiter`/
  `rrsLoudnessMeter` and instruments / clip plugins excluded); `get/set/clearPluginParameterAutomation`
  (normalized 0..1; one undo `Plugin parameter automation` / `Clear plugin parameter automation`;
  `persist=false`; `bypass=false`; `updateToFollowCurve`; `restartPlayback`; save); point CRUD
  through the plugin kind of `AutomationCurveTarget` (same undo names); static guards for
  builtin/master/generic `setPluginParameterValue` + `ExternalPluginParameterUndoAction`.
- **Modes:** a track plugin shares `Track::automationMode` with volume/pan; a master plugin curve/
  read/recipe works **without write/mode** (**P2-2b**). Orphan tests (missing paramID / removed
  plugin / clip-plugin ghost). EN errors: `No such plugin parameter.`, clip/instrument/protected
  not supported.
- **Render/state:** render with builtin/external/master plugin curves differs ≥ 1 dB RMS (measured
  ~8.5/8.5/9.54 dB); state + curve / reopen / relocation.
- **Scope v1:** effects on tracks / bus / master; **clip plugins and instruments are out of v1**;
  write-on-move (**P2-2b**), recipe v5 (**P2-2c**), UI lane picker / FX ParamRow (**P2-2d**) —
  following sub-packages.
- **Open follow-ups (review, not blockers):** no-op set/clear of an empty curve still creates
  undo/save; ε-comparison in the static setter; case/trim identity for external plugins; checking
  the result of `ExternalPluginParameterUndoAction::perform`; nit active/converter for the 2b lane.
- **Docs/checklist** — [`UX_AUTOMATION.md`](UX_AUTOMATION.md) (2a core delivered; UI/write/recipe
  pending); [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md) `[2-2a]` / `[2-2b/c/d]`.
- **Update (2026-12-22):** **P2-2c** recipe v5 (`pluginAutomation[]`) — delivered (merge `56ca1ba`)
  — see §5.4z6.

### 5.4z6 P2-2c recipe v5 (`pluginAutomation[]`) — **delivered (FR-AUT-7/8 phase 2; merge `56ca1ba`, 2026-12-22)**

> **Status (2026-12-22): delivered in `main`.** Branch `feat/p2-2c-recipe-v5` from `main` `11fed4f`
> (code base `a666dee`) — commit `985aac9` (`feat(studio): recipe v5 plugin automation (P2-2c,
> FR-AUT-7/8)`) + fix `1fdba0d` (`fix(studio): recipe v5 review — deferred planned external param
> check, keep-set reachability (P2-2c)`) → **merged `56ca1ba`** (`merge: P2-2c recipe v5 —
> pluginAutomation[] (FR-AUT-7/8)`; `--no-ff --signoff`). Review round 1 **`approve with
> comments`** on `985aac9` (no blockers; 2 majors — M1 contract/test of the deferred `paramId` of
> a planned external, M2 keep-set for skipped-optional in `pluginsExact` — plus minors) → fix
> `1fdba0d` → delta review **`approve with comments`** (no blockers/majors; M1/M2 closed, minors
> in follow-ups). **Gate 2 on `1fdba0d` (Linux-105):** Release **12/12** `381.80 s`, ASan **12/12**
> `438.99 s`. **Local facts:** unit **244 / 184 132**; integration `mix recipe v5:*` **5/5 (368)**,
> `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `automation:*`
> 29/29 (1 451), `plugin transfer*` 13/13 (462); Mac fast-set **3/3**;
> `python3 tools/check_ui_ascii.py src --i18n` OK; `add_test=12`. **Installed build `f52f156` is
> unchanged; P2-2c is not in it; a new dmg is built after 2b–2d / by decision.** **Next:**
> **P2-2b** write-on-move plugin parameters → **P2-2d** UI lane picker / FX ParamRow → **P2-2e**.

- **`MixRecipe` schema v5** (`src/studio/MixRecipe.h`, `MixRecipeApply.h/.cpp`, `Session.h/.cpp`,
  `src/ui/MixFileModel.h`, `src/main.cpp`, `tests/test_studio.cpp`, `tests/test_integration.cpp`):
  new field `pluginAutomation[]` (root and scene bodies). Entry: `scope` `track` / `bus` /
  `master`; `track` → `trackIndex` (1-based, valid; a return track is allowed as a track) and no
  `bus`; `bus` → `bus` (cue-mix name, exact) and no `trackIndex`; `master` → both forbidden.
  Plugin identity is exactly ONE branch: **builtin** (`builtin` catalogue id + `index` ≥ 0,
  0-based occurrence among the same `typeId`, default 0) **or** **external** (`vendor`+`name`,
  trimmed non-empty + `ordinal` ≥ 0, 0-based among hosted externals, default 0);
  `params`/`state`/`enabled` are forbidden. `paramId` non-empty; `points` required (an empty list
  = clear): `time` ≥ 0 finite non-decreasing, `value` normalised 0..1 finite, `curve` −1..1
  finite default 0. Limits **10 000 points / 1000 entries**; unknown keys and a duplicate key
  `(scope, trackIndex|bus, identity, paramId)` → error; `scope` is not trimmed; `optional` bool
  default false; `pluginAutomation` in a `version < 5` → `requires version 5`, version 6 →
  `expected 1 .. 5`.
- **Writer minimal:** v1–v4 byte-identical; `pluginAutomation` only when non-empty; empty `points`
  → `[]`; `index`/`ordinal` only when > 0; `needsVersion5`/`effectiveVersion`.
- **Capture:** only non-empty curves; track builtin/external (not a return), cue-return →
  `scope:"bus"` (not duplicated as track), master; `optional:true`; empty vendor/name → warning +
  skip; protected/instrument/clip are not listed.
- **Apply:** phase 1 (before mutations) — validation/resolve, accounting for planned inserts
  (`plugins[]`/`buses[].plugins`/`masterPlugins`) and exact removals, keep-set for `pluginsExact`
  only for reachable targets with an existing parameter, cap 1000 for hand-built `Recipe` too;
  missing plugin/parameter: `optional` → warning + skip, required → error; protected/instrument/
  clip → error (instrument — even when optional). For a **planned external** `paramId` is checked
  deferred immediately after the plugin-insertion block; structural writes are suppressed
  (`writesSuppressed`) until success — on failure of that check no file/audit is written; in
  memory the form fields and the plugin insert are applied before the check (exception documented
  in `MixRecipeApply.h`). Phase 2: `sameCurve`-skip only with `pluginsExact` (a sparse repeat of
  an identical curve applies as a form record), clear/set with `persist=false`,
  `++Outcome::pluginAutomation`, `pluginAutomationChanged` in `anythingChanged`,
  `onlyExternalRecipe` accounts for `pluginAutomation`; a sparse recipe with only optional skips
  saves once; `persist=false`/no-op — no write.
- **Scenes v5** and region snapshot/restore (`RegionSceneGuard`) use the same parse/apply;
  `--apply-mix` accepts v1..v5; `MixFileModel` parses v5.
- **Open follow-ups (not blockers):** m2 caching of the builtin listing/scratch in phase 1;
  observation on external undo/redo (`ExternalPlugin::flushPluginStateToValueTree()` writes a
  `state` chunk through `UndoManager` and adds empty undo actions — pre-existing, not P2-2c);
  delta-review minors (narrow wording of the contract in `MixRecipeApply.h:64-77` about the
  no-save scope + early `automation[]` clear in the mutation list; on a required failed resolve
  at the deferred step set `deferredPluginAutomationFailed`; integration test of the external
  keep-set with a missing parameter; possible duplicate warning). CLI/GUI `pluginAutomation`
  counter was not added; 2b/2d/2e — pending at that time (2b delivered `8ea56b9`, 2d delivered
  `4735bd4` — see §5.4z7/§5.4z8; 2e — docs package).
- **Docs/checklist** — [`UX_AUTOMATION.md`](UX_AUTOMATION.md), [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md)
  `[2-2c]`; [`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.9/§3.12; [`MIXING_GUIDE.md`](MIXING_GUIDE.md).
- **Update (2026-12-22):** **P2-2b** plugin parameter write-on-move — delivered (merge `8ea56b9`)
  — see §5.4z7.

### 5.4z7 P2-2b plugin parameter write-on-move — **delivered (FR-AUT-8 phase 2; merge `8ea56b9`, 2026-12-22)**

> **Status (2026-12-22): delivered in `main`.** Branch `feat/p2-2b-plugin-write` from `main`
> `374a057` — commit `c355aee` (`feat(studio): plugin parameter write-on-move (P2-2b, FR-AUT-8)`)
> → **merged `8ea56b9`** (`merge: P2-2b plugin parameter write-on-move (FR-AUT-8)`; `--no-ff
> --signoff`). Review **`approve with comments`** on `c355aee` (no blockers/majors; minors in
> follow-ups). **Gate 2 on `c355aee` (Linux-105):** Release **12/12** `385.04 s` (build `132 s`),
> ASan **12/12** `444.56 s` (configure→build ~`1046 s`; the first local ssh dropped at the
> 900-second tool limit during the ASan build, the remote process continued and the `ctest` log
> confirmed 12/12, exit 0 — not a gate failure). **Local facts:** unit **244 / 184 132**;
> integration `automation:*` **33/33 (1 741)**, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*`
> 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `plugin transfer*` 13/13 (462);
> Mac fast-set **3/3**; `python3 tools/check_ui_ascii.py src --i18n` OK; `add_test=12`.
> **Installed build `f52f156` is unchanged; P2-2b is not in it; a new dmg is built after 2d / by
> decision.** **Next:** **P2-2d** UI lane picker / FX ParamRow → **P2-2e**. Full sync of
> `UX_AUTOMATION`/`USAGE*`/`MANUAL_TEST` is in 2e; this is a short record.

- **API and pass (`src/studio/Session.h`, `Session.cpp`, `tests/test_integration.cpp`):**
  `beginPluginAutomationWrite(target, error, persist=true)`, `updatePluginAutomationWrite(target,
  normalisedValue, error)`, `endPluginAutomationWrite(target, error)`,
  `isPluginParameterAutomationRecording(target)`, `getPluginParameterAutomationValue(target)`
  (normalised 0..1). `AutomationWritePass` is extended with a plugin target; one pass = one undo
  transaction `Automation pass`; dirty by `getNumActionsInCurrentTransaction() > 0` +
  `sawRecording`; an empty pass (the engine wrote nothing) leaves no undo/save; `persist=false`
  writes nothing; one save at the end; writing goes through the engine
  (`parameterChangeGestureBegin/End` +
  `setParameter(pluginparam::normalisedToNative(valueRange, v), sendNotification)`, engine flush
  10 Hz). Validation: NaN/±Inf and values outside 0..1 are refused with an EN error (no clamp).
- **Modes and punch-in/out:** a track plugin shares `Track::automationMode` with volume/pan;
  `read` / not-playing / `isRecording` / `isRendering` — refusal; changing the mode never deletes
  points; **master plugin write is refused** (`Master plugin parameters do not support
  write-on-move.`), master curves read/recipe work without write. Touch/write — punch-out on
  gesture end (`write→latch` by the engine); latch — pass until stop; **plugin-carrying
  play-start punch-in** in `beginAutomationPassForPlayStart`; extended
  `recordAutomationPassActivity`, `endAutomationPassEngineGestures`,
  `finishAutomationPassAfterTransportStop`, `abortAutomationPassForUndoRedo`/`EditReplacement`,
  `suspend/restoreAutomationWriteForRecording`, offline-render resume; `!edit->isRendering()` in
  the finish timer and the begin/update guards.
- **Refusals:** master / clip (`clipIndex >= 0`) / instrument / protected / inactive / missing /
  no param (2a resolve errors), a second target while a pass is open, volume/pan↔plugin pass
  mutual exclusion, mutation API (`set/clearPluginParameterAutomation`, point CRUD) during an open
  pass. **Linked-pair member plugin write is allowed** (decision: the pair API covers only
  volume/pan, plugin curves are per-track; separate test), the volume/pan pair refusal is kept.
- **Tests:** 4 new integration cases (33 `automation:*` in total; old tests are not changed or
  weakened — 0 deleted lines).
- **Open follow-ups (not blockers):** m1 — mirror play-start punch-in detection with the engine
  (engine `punchInWriteParams` may write any `hasAutomationPoints()` on a Write track, incl.
  instrument/clip/protected curves in a foreign Edit; Session detection does not see them →
  document/mirror; discuss banning structural plugin operations during an open pass); m2 —
  `samePluginWriteTarget` ignores `typeId`/`vendor`/`name` (include and/or resolve update/end by
  the saved `pluginTarget`); m3 — the "protected" test checks for the absence of the parameter,
  make a meaningful check; m4 — clarify the "empty pass" wording (the engine posts the first point
  on gesture begin); m5 — test gaps: latch re-arm (`end → begin → update → end`), adoption of an
  auto-punch pass by a plugin gesture; m6 — nit `isRendering()` guard for direct
  stop/pause/suspend; m7 — test fragility on error substrings. Previously opened 2a/2c follow-ups
  remain (§5.4z5/§5.4z6).
- **Docs/checklist** — [`UX_AUTOMATION.md`](UX_AUTOMATION.md), [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md)
  `[2-2b]`; [`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.12; [`MIXING_GUIDE.md`](MIXING_GUIDE.md).
  (Full sync of `UX_AUTOMATION`/`USAGE*`/`MANUAL_TEST` — in P2-2e.)

### 5.4z8 P2-2d plugin parameter UI — **delivered (FR-AUT-6/8 phase 2; merge `4735bd4`, 2026-12-22)**

> **Status (2026-12-22): delivered in `main`.** UX spec `e5ec6f4` (`docs/UX_AUTOMATION.md` §1.4,
> §2.6, §4.7 and others; 10 new keys #40–#49). Branch `feat/p2-2d-plugin-ui` from `main`
> `e5ec6f4` — commits `added2b` (`backend follow-ups and lane target model`), `a727faf` (`FX
> parameter lane picker, FX ParamRow AUTO/WR badges and mixer plugin badges`), `e9cd17a` (`P2-2d
> review — refuse FX-row gesture fallback, mixer AUTO 54 px threshold, minors`), `e9184eb`
> (`test(studio): isolate P2-2d FX-row refusal test from external plugin state-flush undo stray`)
> → **merged `4735bd4`** (`merge: P2-2d plugin parameter UI — lane FX picker, FX ParamRow,
> AUTO/WR badges (FR-AUT-6/8)`; `--no-ff --signoff`). Review: round 1 **`changes requested`**
> on `a727faf` (blocker B1 — a refused `beginPluginAutomationWrite` in an FX row fell through to
> the static path / broke an `Automation pass`; major M1 — `AUTO` threshold 62 px vs canon 54;
> minors) → fix `e9cd17a` → delta review **`approve with comments`** (B1/M1 closed; minors in
> follow-ups) → on the ASan gate an over-constrained B1 test was found (`getUndoDescription`
> after `save()` with an external curve: Tracktion `ExternalPlugin::flushPluginStateToValueTree`
> adds an empty undo action — pre-existing) → test fix `e9184eb` (separate builtin/external
> sessions) → **gate 2 on `e9184eb` (Linux-105):** Release **12/12** `387.21 s` + ASan **12/12**
> `448.98 s` (full ASan build `1309 s`; Release build `146 s`). **Numbers (Release):** unit
> **245 / 185 437**; `automation:*` **37/37 (2 032)**; `fx panel*` **2/2 (174)**; `automation fx
> picker:*` **1/1 (41)**; `mix recipe v5:*` **5/5 (368)**; `plugin transfer*` **13/13 (462)**;
> `mix recipe*,mix scenes*,clipEdits:*` **40/40 (1 831)**; Mac fast-set **3/3**;
> `python3 tools/check_ui_ascii.py src --i18n` OK; `add_test=12`. **Installed build `f52f156` is
> unchanged — awaiting owner acceptance; P2-2 (2a–2d) is not in it; a new dmg is built by owner
> decision (after 2d/2e).** **P2-2a–2e: 2a–2d delivered (`a666dee` / `56ca1ba` / `8ea56b9` /
> `4735bd4`), 2e — docs package.**

- **Files (19 changed):** new `src/studio/PluginAutomationTarget.h`, `src/ui/AutomationFxPicker.h`;
  changed `src/studio/Session.{h,cpp}`, `src/ui/{AutomationLaneLayout,AutomationLaneModel,
  MixerLayout,FxWindowModel}.h`, `src/ui/MainComponent.{h,cpp}`, `src/ui/FxPanel.{h,cpp}`,
  `src/ui/MixerPanel.{h,cpp}`, `src/ui/UiText.{h,cpp}`, `src/ui/UiTranslationsRu.cpp`,
  `tests/test_studio.cpp`, `tests/test_integration.cpp`.
- **Backend / follow-ups:** no-op `setPluginParameterAutomation` for an identical curve (ε time
  1e-9 / value,curve 1e-6) and `clearPluginParameterAutomation` on an empty curve — no
  undo/save/restart; ε `valuesClose` (Inf/NaN → false) in `setPluginParameterValue` / builtin /
  master builtin setter; external identity in `resolvePluginForAutomation` trimmed +
  case-insensitive; `ExternalPluginParameterUndoAction::perform == false` → error without
  save/notify; `formatPluginParameterValue(target, normalized)` (native `valueToString` via
  `NormalisableRange`, fallback `0.37`); `serializePluginParameterTarget` /
  `resolvePersistedPluginParameterTarget` (strict percent codec: `%FF` / `%00` / invalid UTF-8
  refused; builtin occurrence ↔ index; external trim/ignore-case + ordinal); `curveTargetForLane`;
  mixer helpers `hasTrackPluginAutomationCurve` / `hasMasterPluginAutomationCurve` /
  `isAnyTrackPluginParameterRecording`; `!isRendering()` guard in
  `pause()/stop()/suspendAutomationWriteForRecording()` (+ timer); double-toast throttle 300 ms
  (`shouldReportPassRecorded`); lane-cache invalidation after a scene
  (`sceneChangeInvalidatesLaneCache`).
- **UI:** FX chip `FX ▾` (track/master; pair — none; overflow `FX→Pan→Vol`), popover 280 × ≤320
  (builtin/external groups, `(k)` disambiguation, check mark, scroll, keyboard, Esc/click-out,
  empty state; bypassed/inactive/missing/instrument filtered out); normalised axis 0..1 (grid
  0/0.5/1), 2-line gutter, readout from `formatPluginParameterValue` with cache; gestures/undo
  plugin-kind (as Vol/Pan); live `WR`/30 Hz poll only while recording/in a pass; persist
  `ui.automationFxTarget` / `ui.automationMasterFxTarget` (old `ui.automationParam` /
  `ui.automationMasterParam` compatible; unresolvable → fallback `Vol` without rewriting keys);
  master plugin — curves/points allowed, mode disabled + tooltip `Auto_MasterPluginNoWrite`, no
  `WR`; track plugin shares `Track::automationMode`.
- **FX window / ParamRow / mixer:** builtin `ParamRow` 54 px + `AUTO`/`WR` badges under the
  label (click opens the lane on that track/master and parameter; write-on-move drag via
  `begin/update/endPluginAutomationWrite`, otherwise static + `Auto_NotPlayingHint`; master —
  static + tooltip); external — view toggle `[Editor][Automation]` in the right header (editor
  hidden, not destroyed), 28 px rows (normalised slider/readout, `AUTO`/`WR`,
  `Auto_FxParamsEmpty`), master plugin — no `WR`/write; mixer `AUTO` min **24 px**, hidden on
  strips **< 54 px** (threshold 24+2+12+2+14), armed on a plugin curve/track mode, `WR` on track
  plugin recording (master — volume/pan only); **10 new keys #40–#49** (`Auto_ParamFx`,
  `Auto_FxChipTip`, `Auto_FxPickerTitle`, `Auto_FxPickerEmpty`, `Auto_FxRowAutoTip`,
  `Auto_FxRowWriteTip`, `Auto_MasterPluginNoWrite`, `Auto_FxViewEditor`, `Auto_FxViewAutomation`,
  `Auto_FxParamsEmpty`) — **49 `Auto_*` in total**, existing 39 untouched.
- **Fix `e9cd17a`:** B1 — `RowGestureStart { write, staticPath, refused }`: on refusal (open pass
  / `locked` / resolve) the static path is not opened, no save/undo/value change, pass A stays
  alive; M1 — `autoBadgeMinStripWidth = 54`; minors — m1 FX-target reticle after FX→Vol→FX, m2
  `fxPluginParamLabel` two passes, m3 bypassed filter, m4 occurrence not in `pluginIndex`, m5
  strict percent decoder, m6 Inf guard, m7 slider tooltips + hover, m8 external readout live in
  a write drag, m9 `samePluginWriteTarget` (typeId/vendor/name trim+ignore-case), m11 cleanups;
  test hooks/new tests (B1 70 assertions, picker 41).
- **Open follow-ups (review, not blockers):** n1 error status for a `locked` refusal; n3 dead
  declaration `endRowGestureFor`; n4 tighten the static branch of `applyParameterLive`; n5 nit
  `fxPluginParamLabel`; m10 cache walks in `MixerPanel::paint` / `FxPanel` 5 Hz; tests — keeping
  `embeddedEditor` across Editor↔Automation (no external with an editor), mixer `WR` through the
  panel, end-to-end double-toast, UI test of the m1 reticle. Observation:
  `ExternalPlugin::flushPluginStateToValueTree` writes a state chunk through `UndoManager` and
  adds empty undo actions (pre-existing, accounted for in test `e9184eb`). Previously opened
  2a/2b/2c follow-ups remain (§5.4z5–§5.4z7).
- **Docs/checklist** — [`UX_AUTOMATION.md`](UX_AUTOMATION.md) (P2-2d delivered; 49 `Auto_*` keys;
  §8 row, §8.1), [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md) §4e `[2-2d]`; [`STUDIO_SPEC.md`](STUDIO_SPEC.md)
  §3.12/§3.9 (1.28.0); [`USAGE.md`](USAGE.md) / [`USAGE_RU.md`](USAGE_RU.md); [`MIXING_GUIDE.md`](MIXING_GUIDE.md) §7.

### 5.4z9 P2-2 review dedup — **delivered (refactor, no behaviour change; merge `0c91e0c`, 2026-12-23)**

> **Status (2026-12-23): delivered in `main`.** Branch `refactor/p2-2-dedup` from `main` `584ca0c`:
> `26c772c` (`refactor(studio): P2-2 review dedup — curve/identity helpers, plugin curve IO,
> lane UI helpers, dead code and test fixtures`) + fix `330ea2e` → **merged `0c91e0c`**
> (`merge: P2-2 dedup — shared curve match/identity/readout helpers, dead code and test fixtures`;
> `--no-ff --signoff`; **14 files**, new `src/studio/AutomationCurveMatch.h`). Review
> `code-reviewer`: **`approve with comments`** (no blockers/majors); minors m1–m5 closed by
> `330ea2e` (pointwise `removeType` in the test fixture, two `addType` restored, negative persist
> checks, removal of the P2-1b stub test, `INFO` before `REQUIRE`). **ASan gate on `330ea2e`:**
> **12/12**, `449.78 s` (105); unit **244 / 183 172**; targeted: `automation:*` 37/2 012,
> `fx panel*` 2/174, `automation fx picker:*` 1/39, `mix recipe v5:*` 5/368,
> `plugin transfer*` 13/462; Mac fast-set 3/3; `--i18n` OK; `add_test=12`. **Behaviour unchanged.**

- **What went in:** **D1** `AutomationCurveMatch.h` — `curvesMatch` + policies
  `CurveTolerance::apiNoOp {1e-9, 1e-6, 1e-6}` and `recipeNoOp {1e-9, 1e-4, 1e-4}`, 5 call sites
  replaced, comment in `Session.cpp` fixed; **D2** `readPluginCurve`/`writePluginCurve`
  (4 reads + 2 writes); **D3** `pluginparam::sameIdentity`/`sameBuiltinIdentity`/
  `sameExternalIdentity`, caseSensitive for recipes, master/track branches of
  `resolvePluginForAutomation` unified; **D5** `pluginHasActiveAutomationCurve`/
  `listHasActiveAutomationCurve`, `getPluginAutomatableParameters` (semantics of
  `isAnyTrackPluginParameterRecording` kept + comment); **D7** `MainComponent::showAutomationLane`/
  `laneRecordingNow`; **D8** `pluginRefName` → `fxwin::externalLabel`; **D9**
  `readoutQuantum=1e-4`/`quantiseNormalised`; dead code removed (`paramSettingName`/
  `paramFromSetting`, `selectedParamIsMasterPlugin`, `endRowGestureFor`, `rowGestureStart`,
  `hasRows`; `persistedTargetFor`/`fillTargetFromPersisted` wired into the Session
  serialize/resolve); test fixtures T1–T5 (`ScopedTestAutomationGainPlugin`,
  `instrumentDescription`/`installTestGainInstrument`, `parseRecipeOrFail`, dedup of `ui text`/
  lane-edits).
- **Open follow-ups:** D4 (single v5 validation), D6 (`collectAutomatablePluginTargets`), D10/D11,
  T7 (target builders), T8 (rig), m10/paint cache, UI tests from 2d (§5.4z8).
- **Docs/checklist:** [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md) unchanged (no behaviour change);
  [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §7.24/§1.

### 5.4z10 P2-1e verification / extra tests — **delivered (FR-AUT-7; merge `fdf16e6`, 2026-12-24)**

> **Status (2026-12-24): delivered in `main`; P2-1 (1a–1e) fully delivered in code.** Branch
> `feat/p2-1e-verification` from `main` `762f4da`: `e9672f3` (`test(studio): P2-1e verification —
> track/pair renders, reopen/relocation, master/pair orphan, master mute pan…`) + review-minor fix
> `2c9a180` → **merged `fdf16e6`** (`merge: P2-1e verification — render, relocation, orphan and
> mute/solo audio tests (FR-AUT-7)`; `--no-ff --signoff`; only `tests/test_integration.cpp`,
> **+655**). Review `code-reviewer`: **`approve with comments`** on `e9672f3` (no blockers/majors;
> minors m1–m4 closed by `2c9a180`: structural `notes.json` audit — rewritten via marker, `REQUIRE`
> existence/non-empty, JSON `routing`/`markers`/`linkGroups`, no `points`/`paramID`/`paramId`
> recursively; repeated reopen of orphan ghosts — third open, both ghosts + `count==2` + valid
> curves; pair-pan margin comment ~7.2 dB; pair volume `Approx(12.0).epsilon(0.15)`). **ASan gate
> on `2c9a180` (105, incremental):** `ctest` **12/12**, **`521.51 s`** (integration `471.41 s`,
> unit `3.50 s`); targeted ASan `automation:*` **42/42 (2 272)**. **Numbers (Release, 105):** unit
> **271 / 193 303**; new P2-1e **5/5 (262 assertions)**; `automation:*` **42/42 (2 273)**; regress
> **80/80 (7 497)** (`mix recipe*`, `mix scenes*`, `clipEdits:*`/`clip edits:*`, `plugin transfer*`,
> `WavExport*`, `A/B reference:*`, `reference A/B UI panel:*`); Mac fast-set 3/3; `--i18n` OK;
> `add_test=12`. **Manual acceptance of P2 on the installed `f52f156` — pending with the owner; a
> new dmg — by owner decision.**

- **Five new integration tests (`automation:*`, P2-1e):**
  1. `automation: track volume and linked pair curves change the render (measured >= 1 dB RMS,
     P2-1e)` — real render + RMS: track volume **12.00 dB** (`Approx(12.0).epsilon(0.15)`), pair
     volume **12.00 dB**, pair pan ±1 shift **7.23 dB** (members at different levels).
  2. `automation: curves and modes survive reopen and a moved session directory (FR-AUT-7,
     P2-1e)` — vocal volume/pan, pair volume/pan, master volume/pan, track `touch`/master `latch`;
     save → reopen; copy the whole project folder → delete the original → open from the new path
     (`sourceFile.existsAsFile()` re-points audiofiles) → change master pan + `write` → save →
     reopen again; `notes.json` without a second copy of the curves (structural check).
  3. `automation: orphan curves on the master and a linked pair still open, warn and are preserved
     (FR-AUT-7, P2-1e)` — ghosts written straight into the ValueTree (pair member + master), both
     warnings `ignored orphan automation curve for missing parameter '…'`,
     `getIgnoredOrphanAutomationCount()==2`, valid curves alive; after save + a third reopen both
     ghosts on disk + `count==2`.
  4. `automation: master mute silences the render with a master pan curve (P2-1e)` — audible →
     mute → peak < 0.001 → unmute → audible; the curve is untouched.
  5. `automation: a muted track renders silent with a volume curve and solo keeps the curve
     (P2-1e)` — explicit mute + volume curve → silent render, curve intact; solo of another track
     does not touch the explicit mute/curve; un-solo restores the level.
- **Audit:** no production bugs found; the new test first crashed with SIGSEGV because a
  `VolumeAndPanPlugin::Ptr` was held across `session.close()` — fixed by the test scope (like
  P2-2a). Existing tests not weakened (0 deleted lines).
- **Docs/checklist:** [`MANUAL_TEST_P2.md`](MANUAL_TEST_P2.md) `[1e]`/статус; [`STUDIO_SPEC.md`](STUDIO_SPEC.md)
  1.34.0; [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §7.30.

### 5.4z11 P0.5b package — engine error/message localisation at the UI boundary — **delivered (2026-12-24; merges `bcf2837` / `5c937d1` / `a922bbe`)**

> **What it is:** engine/validation messages (`src/studio/**`: `Session::getLastError()`,
> out-`error` strings, warning lists) shown in the UI are now localised in the Russian UI.
> **Architecture (b):** the engine stays canonical **EN**; the UI translates **at display time**
> through `src/ui/EngineStatusText.{h,cpp}` using the `Engine_*` keys of the existing `UiText`
> catalog (EN table = verbatim engine strings, RU in `src/ui/UiTranslationsRu.cpp`, fallback EN,
> EN mode a no-op). No requirement text amended, no requirement IDs added (spec bumped **1.37.0**,
> delivery note).
>
> **Packages / commits:**
> - **P0.5b-1** — branch `feat/p0-5b-engine-i18n` from `main` `1dc1682`: `17c2f65`
>   (`feat(ui): P0.5b-1 engine message localisation boundary`) → **merge `bcf2837`**
>   (`merge: P0.5b-1 engine error i18n infrastructure (EngineStatusText, Engine_* catalog)`).
>   Delivered: `src/ui/EngineStatusText.{h,cpp}` (`localizeEngineMessage`/
>   `localizeEngineMessages`/`sessionStatusText(String)`; inline `sessionStatusText(Session)` in
>   `SessionStatusText.h`, `sessionRefusalText` alias, `isConcertChannelLockRefusal` compared by
>   EN, `Concert_ChannelLockedStatus` kept), `RRS_ENGINE_TEXT_KEYS` first inside
>   `RRS_UI_TEXT_KEYS`, 13 pilot `Engine_*` (verbatim from the engine) + RU, `applyPlaceholders`
>   single-pass, `tools/check_ui_ascii.py` expands nested key macros, `EngineStatusText.cpp` in
>   CMake app/unit/integration, 7 unit tests. Review `code-reviewer`: **`approve with comments`**
>   (m1 where-edge, m2 integration, m3 drift constants, m4 comments, m5 nits). **ASan gate on
>   `17c2f65` (105, incremental):** build 1 394 s, `ctest` **12/12**, **`526.00 s`**.
> - **P0.5b-2** — branch `feat/p0-5b-engine-coverage` from `bcf2837`: `8434a64`
>   (`feat(ui): P0.5b-2 engine error localisation — catalog coverage and UI boundary wiring`) →
>   **merge `5c937d1`** (`merge: P0.5b-2 engine error localisation — catalog coverage and UI
>   boundary wiring`; 17 files, +1 202/−85): **+177 `Engine_*`** (190 total) — Session common
>   guards/inputs/MIDI/clips/submix/cue/insert/presets/warnings, A/B (all refusals/load/
>   measure/…), mastering, automation, export/render (`WavExport`/`StemsExport`/`RegionExport`/
>   `RenderReport`/region scenes + `Cancelled` → «Отменено» classified by EN), plugins/FX;
>   wiring `localizeEngineMessage(s)` in `MainComponent` (`applyStatus`/`showStickyStatus`/
>   `AlertWindow`/`Main_ExportFailed`/`Main_StemsFailed`/`Main_SessionClosedBut`/
>   `Main_SessionOpenedButPrevious`/`Main_AddedTrackProblem`/`Main_TakeNotStarted`/warning lists),
>   `FxPanel` (`setStatus`/`setStatusWithWarnings`/`setErrorStatus`/`onNotice`), `MarkerListPanel`,
>   `MixerPanel` (`reportStatus`/`onStatus`), `InputsTracksPanel` (`report` + nested `{error}`),
>   `PluginBrowser`, `RoutingPanel`, `AbReferenceUiModel` (`failedLine`/`loadFailedLine`),
>   `MasteringSettingsDialog` (`Mst_SaveFailed`), `MixFileModel.h`, `PluginTransferUiModel.h`;
>   classifiers compare EN before localisation; `lastError`/out-errors/report JSON/CLI/logs EN.
>   Tests: unit 281 / 228 727 (`ui engine text:*` 8/8); integration `engine status i18n: UI
>   surfaces localise engine errors under RU and stay canonical under EN` (57). **ASan gate on
>   `8434a64`:** build 1 386 s, `ctest` **12/12**, **`526.64 s`**; targeted ASan
>   `ui engine text*,ui text*` 16/98 062, `engine status i18n*,automation:*` 43/2 329.
> - **P0.5b-3** — branch `feat/p0-5b-engine-rest` from `5c937d1`: `e78bde0`
>   (`feat(ui): P0.5b-3 residual engine localisation — RU argument dictionary, leftover
>   categories, idempotency guard`) + review-minor fix `2af7021` (`fix(ui): P0.5b-3 review
>   minors — 1..9 min limit, scope dictionary, neutral disk wording`) → **merge `a922bbe`**
>   (`merge: P0.5b-3 engine error localisation — residual coverage, argument dictionary and
>   device/open/recipe/concert surfaces`; 14 files, +1 354/−29): **+205 `Engine_*`** (395 total)
>   — trim templates, `No mix scene for this region.`, `No input assigned…`/`No input device is
>   open…`/`Arm a track before recording.`, `RenderReport`/`WavExport`/`Stems`
>   (`Could not remove the new destination file: {path}`/`Backup is missing: {path}`/…),
>   `\n`-templates (export/studio/destination/session dir/`Failed to save the session:\n{path}`/
>   writable/journal …), `Engine_CouldNotStartOfflineRender`, Device (`AudioEngine`/
>   `DeviceError.h` busy/not found/failed + `DevicePanel`), `ConcertRecordDialog`
>   (`result.error`/`space.message`), `MixRecipe` ~55 common reason fragments + where-path
>   verbatim + `MixRecipeApply`, `PluginSettingsTransfer`, `StudioProject` (errors + 15
>   warnings), `AudioImport`, `ConcertRecordSetup`, `ConcertRecording` UI warnings,
>   `InputTrackModel`/`InputGrouping`, A/B measure, WAV export. RU argument dictionary
>   `localizeEngineArgument`/`russianEngineArgument`: `{parameter}`/`{label}` volume/pan →
>   «громкость»/«панорама», `{action}` (23/23 `rejectAbMeasurementMutation` phrases), `{owner}`
>   (`track …` → «трек …»), `{inputs}` (`N input(s)` → «N вх»), `{limit}` (`of N min`/`reserving
>   N min`, incl. 1..9 min — fixed in `2af7021`), `{scope}` (`track N`→«трек N»,
>   `bus "X"`→«шина "X"», `clip "X" on track N`→«клип "X" на треке N», `master`→«мастер»;
>   unknown verbatim); RU strings via `fromUTF8`; where-prefix guard — a prefix already
>   containing non-ASCII is not translated (idempotent); neutral wording
>   `Engine_NotEnoughDiskForTake` «({n} кан.)». Review `approve with comments` (m1 `{limit}` bug,
>   m2 `{scope}`, m3 guard, m4 grammar, m5 cache, m6 tests) → `2af7021` closed m1/m2/m4/m6;
>   m3/m5 follow-ups. Numbers: unit **282 / 272 100**; `engine status i18n` 1/1 (98); targeted
>   63/63 (2 543) after the fix (on `e78bde0` 172/172 / 11 230); Mac fast-set 3/3; `--i18n` OK;
>   `add_test=12`. **ASan gate on `2af7021`:** build 1 403 s, `ctest` **12/12**, **`531.32 s`**
>   (integration 476.40 s); targeted ASan `ui engine text*,ui text*` 17/17 (141 422),
>   integration `engine status i18n*` 1/1 (98).
>
> **Contract (architecture (b)):** `src/studio/**` stays canonical **EN** (~706 existing EN
> checks stay green); `EngineStatusText` is display-only — `lastError`, out-`error`, `RenderReport`
> JSON (`measureError`/`warnings`/`ok:false`), CLI (`main.cpp`), logs/diagnostics and undo names
> stay EN. Template rules: `{...}` placeholders; arguments (names, paths, paramIDs, numbers,
> JSON paths) verbatim; only `{error}`/`{reason}` localised recursively (bounded depth 3);
> `warning: `/`error: ` prefixes → `предупреждение: `/`ошибка: ` (exact catalog keys with a
> prefix still win); `where: reason` — prefix before the last `": "` verbatim (e.g. `region 12`,
> `tracks[1]`), known reason localised; anything unknown → input unchanged (idempotent); new
> `Engine_*` keys must be appended when new engine messages are added. **Not translated:**
> CLI, JSON report, logs, undo names, raw Tracktion/JUCE/ALSA/plugin texts, technical
> codes/paths/names; not all ~190 `MixRecipe` reasons (uncovered/composite ` (skipped)` → EN
> fallback); `rollback incomplete:`/`unknown restore error`; recorder log lines/composite xrun
> warning; where-prefix with Cyrillic. No live language switch (as P0.5); no case/plural forms
> (neutral wording).
>
> **Follow-ups (not blockers):** m3 — replace the character-heuristic guard with an explicit
> "already localised" flag; m5 — cache/index of parsed templates (395 keys / 164 templates;
> message-thread, not in `paint`); engine EN-string constants/drift + catalog auto-check;
> dictionary for new `{action}`/`{limit}`/`{inputs}` values (unknown verbatim); remaining recipe
> reasons/composite `(skipped)`; Device/HUD/ConcertRecordDialog RU visuals manually; old RU terms
> («армить/тейк») — optional.
>
> **Status:** P0.5b (1/2/3) **delivered in code** (`bcf2837`, `5c937d1`, `a922bbe`); manual
> acceptance per `MANUAL_TEST_I18N.md` §8 — **pending with the owner** (new build from
> `a922bbe`+ required; installed `f52f156` unchanged; new dmg — owner decision). Next: P5-1
> on-site + P5-3.4 → P5-2 → package R → agent. Docs: `MANUAL_TEST_I18N.md`, `STUDIO_SPEC.md`
> 1.37.0, `USAGE_RU.md`/`USAGE.md` §16, `PLAN_STUDIO_LEVEL.md` §1.5b,
> `HANDOFF_MIX_MASTERING.md` §7.34, `HANDOFF_NEXT_SESSION.md`, `docs/README.md`.

### 5.4z12 Automation lane UX fix + linked-pair fader/pan/wheel trim (FR-AUT-6, FR-MX-4 partial) — **delivered (merge `8b836d4`, 2026-12-27)**

> **Status (2026-12-27): delivered in `main`.** Branch `fix/automation-lane-ux` from `main`
> `bf29413`: `53f274e` (`fix(ui): automation lane baseline, value snap/readout and Bezier
> handle drag`) + `0dce37b` (`fix(mixer): trim linked-pair curve from member fader/pan/wheel
> (FR-MX-4)`) + `44ef266` (`fix(review): pair gesture in-place from base, lane hover/readout and
> hit-test cleanups`) → **merged `8b836d4`** (`merge: automation lane UX fix (baseline/readout,
> value snap, Bezier handle drag, linked-pair fader trim)`; `--no-ff --signoff`; **10 files,
> +1480/−165**). **Review (`code-reviewer`):** round 1 `changes requested` (M1: pair gesture did
> clear+add on every move → in-place; minors) → `44ef266` → delta **`approve`** (residual nits:
> double `getPairAutomation` in begin; readout cache key without lane/parameter identity; double
> hit-test per click; fallback edge at clamped pan; docs — this commit). **Gate 2 ASan on
> `44ef266` (105):** build rc=0; full `ctest` **12/12**, **612.06 s**; unit **318 / 278 962**;
> `automation:*` **44/44 (2423 assertions)** ×3; unit `automation*` **13/13**; new pair gesture
> **118/118**, lane mouse flow **33/33**; Mac fast-set **3/3** (build 569 s); `python3
> tools/check_ui_ascii.py src --i18n` → OK; `add_test=12`. **Flake record:** one `automation:*`
> run gave **43/44** (case name not recovered, log truncated); three subsequent reruns 44/44 and
> full runs green — non-reproduced, recorded; known `playback_selftest` flake (11/12 → rerun
> 12/12). **Installed 0.1.5 (`c0e30bd`) does not contain the fix — a 0.1.6 build/reinstall is
> required.** Manual checks — `MANUAL_TEST_P2.md` §3d `[2-1d]` (pending); UX deviations —
> `UX_AUTOMATION.md` §8.2.

- **Owner bug reports (0.1.5, P2-1d lane UI):**
  1. **Empty volume-automation lane showed no curve/level** → dashed baseline of the current
     static level + value pill (track/master/pair/plugin; value from the cache
     `refreshAutomationLaneCaches`, cache invalidated by change messages; baseline hidden while
     `busy` or when the target is missing; `Auto_EmptyLane` kept).
  2. **Coarse value placement** → value snap volume 0.5 dB (`Shift` 0.1 dB), pan 0.05 (`Shift`
     0.01), normalised plugin axis 0.01 (`Shift` 0.001); baseline magnet ±2 px; `Alt` disables
     grid, value snap and magnet; `Shift` drag scales the pointer delta ×0.1 (was ×0.25); a
     purely horizontal drag keeps the point's value (snap only when Y changes); cached
     hover-readout `time  value` (tooltip; re-evaluated on `Shift`/`Alt` without mouse movement;
     clamped to the band; `mouseExit` clears); no new i18n keys (49 `Auto_*`).
  3. **Bézier handle not draggable** — `handleAutomationLaneMouseDown` called `selectTrack`
     (inside `clearAutomationSelection`) and an unconditional `clearAutomationSelection` before
     the hit test → `shapeHandleHitAxis` always false (hover worked because it did not reset
     the selection). Fix: `selectTrack` only on a real track change; hit test against
     `selectedBefore`; shared `autolane::hitTestCurveBand`/`automationCurveHitAt` (priority point
     → handle → band) for hover/mousedown/double-click/cursor/tooltip; pure
     `decideCurveBandMouseDown` (`AutomationLaneLayout.h`); handle drag moves `c` (−1…+1), one
     undo `Curve shape`; double-click = Linear; `Esc` cancels; one point — no handle (engine
     rule, straight line).
  4. **`Track belongs to a linked pair; use the pair automation API.`** on a pair member's
     fader with a curve → **linked-pair trim by fader/pan/wheel (FR-MX-4 partial):** `Session`
     `getLinkGroupIndexForTrack`, `beginPairAutomationOffsetGesture`/
     `offsetPairAutomation`/`endPairAutomationOffsetGesture`/`isPairOffsetGestureActiveFor`,
     `AutomationOffsetGesture` + `pairBasePoints` + `pairRequestedDelta` — in-place
     `setPointValue` from the base (no clear+add per move, no clamp drift; clear+add fallback
     only on mismatched point counts); one undo `Offset pair volume|pan automation`, one save
     on end, empty gesture no undo/save; refusals recording/rendering/open write pass/no
     group/no curve; `MixerPanel` `hasStripAutomationCurve` inspects the pair curve (member
     fader/pan/wheel → pair gesture; without a curve the static path is unchanged); generic
     track API still refuses a member; **write-on-move for a pair member is still refused**
     (P2-1b); recording/render guards only in the pair API (track/master offset unchanged,
     documented in `Session.h`).
  5. **Minors:** `refreshEditButtons()` when clicking an automation lane clears the clip
     selection on the already-selected track/master lane; `haveBase` only for an existing target
     and not `busy`; `formatPluginParameterValue` not called during offline render/recording.
- **Code/facts:** `src/ui/AutomationLaneModel.h` (`valueSnapStep`/`yForValue` snap + magnet,
  hover readout), `src/ui/AutomationLaneLayout.h` (`hitTestCurveBand`,
  `decideCurveBandMouseDown`), `src/ui/MainComponent.{h,cpp}` (cache refresh, baseline/pill,
  hover tooltip, shared hit test, Bézier handle drag, `refreshEditButtons`),
  `src/studio/Session.{h,cpp}` (pair offset gesture, `getLinkGroupIndexForTrack`),
  `src/ui/MixerPanel.{h,cpp}` (`hasStripAutomationCurve`, pair gesture wiring for fader/pan/
  wheel), `tests/test_integration.cpp` (+351), `tests/test_studio.cpp` (+190).
- **Tests:** pair offset gesture integration (volume/pan, one undo, one save, in-place action
  sanity, clamp round-trip, no-curve/group/recording/render refusals — 118 assertions); lane
  mouse flow (baseline/magnet/snap/hover/handle drag/Linear/Esc — 33 assertions).
- **Docs:** `USAGE.md`/`USAGE_RU.md` §13, `UX_AUTOMATION.md` §3.2–§3.5/§4.4/§8.2,
  `MANUAL_TEST_P2.md` §3d `[2-1d]`, `STUDIO_SPEC.md` 1.45.0 (FR-AUT-6, FR-MX-4 status),
  `HANDOFF_MIX_MASTERING.md` §7.45/§1/§11, `HANDOFF_NEXT_SESSION.md` §0.

### 5.4z13 MP3 export in the studio — LAME 3.100 (LGPL shared lib), ID3v2.3, verified 320 kbps companion (FR-MM-13, FR-MST-7/8, NFR-L-6, D35) — **delivered (merge `fe4632f`, 2026-12-27)**

> **Delivery note — NG11 rewritten; FR-MM-13/FR-MST-7 revised; new FR-MST-8, NFR-L-6, D35;
> ADR 0007 Accepted.** Merge **`fe4632f`** (`merge: MP3 export in the studio — LAME 3.100 (LGPL,
> shared lib), ID3v2.3, verified 320 kbps companion for mix renders`; branch `feat/mp3-export`
> from `a9415cd`: `25f56aa` `build: vendor LAME 3.100 encoder, LGPL texts, packaging and rebuild
> guide` + `f13d01a` `feat(mp3): ID3v2.3 tags, LAME wrapper, verified 320 kbps MP3 export and
> settings` + `ac9902d` `feat(export): MP3 companion for region/mix renders, CLI flags and GUI
> wiring` + `ef4bff4` `fix(mp3): ID3v2.3 plain frame sizes, single-region GUI export, review
> follow-ups`; **90 files, +33122/−118**).

- **Licensing (lawyer: GO with conditions — all closed):** `third_party/lame/` = LAME 3.100
  encoder-only (`libmp3lame/`, `include/lame.h`, portable `config.h`; `mpglib/`/`frontend/`/
  `i386/`/`vector/*.c` excluded, `HAVE_MPGLIB` undefined → `nm` shows no `mpg123_*`); separate
  shared lib `raw_radio_lame` (`libmp3lame.0.dylib` in `.app/Contents/Frameworks` with
  `@rpath`; `.deb` `/usr/lib/raw-radio-studio/libmp3lame.so.0` via `shlibs.local` +
  `dpkg-shlibdeps`; AppImage `usr/lib/`); guard `scripts/check-lame-bundle.sh` wired into
  make-dmg/deb/appimage; `LICENSES/LAME-LGPL-2.0.txt`, `LICENSES/LGPL-2.1.txt` (`gain_analysis`),
  `LICENSES/LAME-LICENSE-NOTE.txt`, `LICENSES/README.md`; `NOTICE` block; `DEPENDENCIES.md`
  (vendored 3.100, sha256, composition); `docs/REBUILD_WITH_LAME.md`; About EN/RU line.
- **ID3v2.3 (own writer/reader, `Id3Tags`):** allowlist/order `TIT2, TPE1, TPE2, TALB, TRCK,
  TYER, TCON, COMM`; Latin-1 (enc 0) ASCII / UTF-16LE+BOM (enc 1) non-ASCII; **tag header
  synchsafe, frame sizes plain uint32 BE (v2.3)**; no padding/TSSE/time; validation (empty
  skipped, control chars, ≤255, year 4 digits, track ≤ total); deterministic. Golden tests
  (≥128-byte payloads, 64-char Cyrillic → `00 00 00 83`, COMM 130 → `00 00 00 87`), round-trip.
- **`LameEncoder`/`Mp3Export`:** 320 kbps CBR (`vbr_off`), joint stereo (mono → mono), quality 2,
  `bWriteVbrTag=0` (no Xing/Info), auto-ID3 off; rate follows WAV at 32/44.1/48 kHz, >48 → 48,
  <32 refused; encoded from the **mastered temp WAV** (master `masterPlugins[]`/`masterGainDb`,
  R6 `normaliseByLUFS`/`limitTruePeak`; monitor limiter not in render); verify: decode
  `juce::MP3AudioFormat`, all-frame MPEG-1 L3 scan (CBR 320/rate/channels), duration window
  `[WAV, WAV+2 frames]` + LAME formula, tag round-trip, engine-meter measurement; any failure →
  nothing installed. `evaluateMp3TruePeak` — warning only when ceiling active.
- **`ExportSettings` + `Session`:** root property `rrsExportSettings`
  `{mp3Enabled, tags{title,artist,albumArtist,album,genre,year,comment}}` in `.tracktionedit`;
  missing → `mp3Enabled=true` (default ON, owner decision); one undo `Export settings` + save;
  not in recipe/scenes/notes; tags validated only when enabled.
- **Report / names / atomicity:** optional `mp3 {file, bitrateKbps:320, cbr:true, sampleRate,
  channels, tagVersion:"ID3v2.3", sizeBytes, durationSeconds, measured{valid, integratedLufs,
  truePeakDb, samplePeakDb, error}, truePeakOverCeilingDb, warning?}`; WAV-only report
  byte-compatible; atomic WAV+report+MP3 install with rollback; cancel cleans temps;
  `<name>.wav/.mp3`; regions `<NN>_<label>.wav/.mp3` (shared collision pool; single GUI region №
  N → `TRCK N/N`).
- **CLI:** `--mp3` / `--no-mp3` (conflict → exit 2), `--mp3-tags <json>` (needs
  `--export-session`/`--export-regions`; `title` with `--export-regions` → exit 2; forbidden with
  `--verify` → exit 2; bad JSON/year → exit 2 before render); precedence CLI > session >
  default(true); stems/multitrack/`--selftest-midi` and A/B measurement WAV only.
- **GUI:** `Export settings…` dialog (Markup menu; 440×384; toggle `Also write MP3 (320 kbps) with
  mix exports` default ON + 7 tag fields; Reset/Cancel/OK; validation; disabled while busy/no
  Edit; one undo transaction); `Export mix`/`Export WAV`/`Export region` write WAV+MP3+report;
  status `Encoding MP3...`; invalid tags → warning `MP3 skipped: invalid export tags: …`.
- **Review:** round 1 `changes requested` (B1 synchsafe frame size instead of plain v2.3; B2 GUI
  single region №2+ failed `trackTotal`; M1 `--mp3-tags title` with `--export-regions`; minors) →
  `ef4bff4` → delta **`approve`** (residual minors: USAGE/CHANGELOG — docs commit; AppImage
  rebuild before release).
- **Gates:** Mac fast-set 3/3 (build 1120 s), dmg smoke OK; `check_ui_ascii.py src --i18n` OK;
  `add_test=12`; Linux 105 Release full `ctest` **12/12** (529.46 s), unit **322 / 280 794**,
  integration **500**; ASan full `ctest` **12/12** (637.80 s, 0 ASan/LSan), targeted 6/6+6/6;
  deb+guard OK; AppImage smoke predates guard wiring (rebuild before release — `devops`).
  mutagen 1.46.0 on 105 confirmed the ID3 tags (lengths 64/130, `TRCK 1/1`).
- **Known limits:** MP3 duration = WAV + 1..2 MPEG frames (LAME 576 delay + POSTDELAY); TP
  warning is not an error; stems/multitrack WAV only; distribution/checksums outside (NG11);
  AppImage rebuild pending.
- **Docs:** `USAGE.md`/`USAGE_RU.md` §21, `MANUAL_TEST_MP3.md`, `PLUGIN_SET.md` §6, `STUDIO_SPEC.md`
  1.46.0 (NG11, FR-MM-13, FR-MST-7/8, NFR-L-6, D28/D35), `adr/0007-mp3-encoding-lame.md`,
  `HANDOFF_MIX_MASTERING.md` §7.46/§1/§11, `HANDOFF_NEXT_SESSION.md` §0, `docs/README.md`.

### 5.4z14 Automation lane: two Bézier handles (in/out) per selected point (FR-AUT-6) — **delivered (merge `3b8f2a5`, 2026-12-28)**

> **Delivery note — no requirement text amended, no requirement IDs added** (FR-AUT-6 status only).
> Merge **`3b8f2a5`** (`merge: automation lane Bezier handles — incoming + outgoing per point (TE
> single-scalar segment shape)`; branch `fix/automation-bezier-handles` from `main` `97e0e59`:
> `53bac24` `fix(ui): two Bezier handles (in/out) per selected automation point`; **6 files,
> +691/−58**: `src/ui/AutomationLaneLayout.h`, `AutomationLaneModel.h`, `MainComponent.{h,cpp}`,
> `tests/test_studio.cpp`, `tests/test_integration.cpp`).

- **Owner bug (0.1.7):** automation lane — "both points should have 2 whiskers (Bézier tangent
  handles); now selecting a point shows one whisker on the left, and selecting the right point
  cannot change the curve — basic Bézier curve functionality".
- **Root cause:** Tracktion's `AutomationCurve` stores **one** scalar `curve` (−1…+1) per point
  (shape of the segment to the next point); the UI drew and hit-tested only the selected point's
  out-handle (`index+1 < size`), so the right point had no in-handle.
- **Fix:** `AutomationLaneLayout.h` — `ShapeHandleSide {incoming, outgoing}`,
  `shapeHandleReferences`, `shapeHandleCurvePointIndex`, `incomingShapeHandleAxis`/
  `outgoingShapeHandleAxis`/`shapeHandleForSelectionAxis`, `shapeHandleHitInfoAxis` (nearest
  in/out handle), `CurveBandHit` with `shapeSelectedPoint`/`shapeSide`;
  `hitTestCurveBand`/`decideCurveBandMouseDown` distinguish in/out (priority point → handle →
  band, shared by hover/mouse-down/double-click/cursor/tooltip); handle position = engine
  `getBezierHandle` of the segment. `AutomationLaneModel.h` — `curveForShapeHandleDrag`: in-handle
  edits the **previous** point's `curve` (segment left), out-handle its own (segment right);
  sign/scale/clamp unchanged (50 px = 1.0, −1…+1). `MainComponent.{h,cpp}` — paint draws up to
  **2 diamonds** for the selected point; drag takes owner/side from the hit test (in → owner =
  prev.curve, preview synced); **one undo `Curve shape`**; double-click on an in-handle → Linear
  (owner = previous point); `Esc`/outside click/selection change/lane switch clear the drag
  state; cursor/tooltip via the shared hit test; pair/plugin/master lanes use the common path.
- **Semantics / engine limitation:** an interior selected point has 2 handles (in + out); first —
  out only; last — in only; 1 point — none. Both ends of a segment (out of the left / in of the
  right) reflect the **same** scalar and are drawn in sync — TE keeps no independent in/out
  tangents.
- **Tests:** unit "in/out shape handles…" (1/2/3 points, edges, hit priorities and both handles,
  drag mapping, symmetry/clamp, display sync, Linear; old expectations updated — the last point
  now has an in-handle); integration (`tests/test_integration.cpp`): headless 3 points — select
  right/middle, drag in-handle changes the previous point's `curve`, `valueAt` changes,
  double-click Linear, undo/redo, delete down to 1 point → no handles.
- **Review (`code-reviewer`): `approve with comments`** (no blockers/majors; minors-nits, not
  blockers: dead `shapeHandleSideName`; the integration "1 point → no handles" check uses stale
  coordinates (vacuous, covered by the unit test); `MainComponent` wiring (selectedPoint =
  dragPoint+1 for in, preview) not covered by tests; hover highlight does not compare
  selectedPoint (cosmetic); in/out tie-break at coincident positions is always incoming
  (undocumented)).
- **Gates on `53bac24`:** Mac fast-set **3/3** (unit **323 / 280 851**); Linux 105 Release
  **12/12** (501.98 s); ASan **12/12** (635.41 s), targeted `automation:*` 45/2480, new
  integration ASan 56/56; `add_test=12`; `check_ui_ascii.py src --i18n` OK (no new strings —
  `Auto_ShapeHandleTip` reused).
- **Open follow-ups (not blockers):** automation nits (double `getPairAutomation`, readout cache
  key, double hit-test, clamped-pan fallback, `shapeHandleSideName`, tie-break in/out,
  MainComponent wiring coverage) — **closed in 0.1.9** (merge `d12f43c`, §5.4z15); remaining:
  FR-MX-4 pair write-on-move/mode/pair strip, cursors UX §3.3.
- **Owner decisions (2026-12-27/28):** 0.1.6 (auto-lane UX fix + pair trim) and 0.1.7 (MP3
  export) **accepted** on installed builds; 0.1.8 installed — awaiting acceptance; **Epic 10 /
  external devices (XR18 devices) postponed** (FR-RTM-15 stays cancelled; spec to be updated on
  Epic 10 start: D36/ADR 0008, `xr18_wet_pass.py` TODO, curated plugin set + closed freeware
  postponed with Epic 10); **loop-record deferred** (owner writes takes as clips: `Record` from
  the cursor = new clip-take `<session>_<track>_Take_<n>.wav`, previous ones kept, list in track
  name tooltip/`notes.json`; `dupe` track from the same input); XR18 scheme **two-pass** — 4 FX
  on record + 4 FX on track work/export; multi-pass reamping optional later
  (`docs/AUDIO_PLAYBOOK.md`, `docs/presets/xr18-master-chain.json`). Knowledge hub (EN,
  markdown files, no DB): `AUDIO_PLAYBOOK.md` (103 lines), `DEV_PLAYBOOK.md`, `SOURCES.md`,
  `docs/presets/`, `scripts/ops-audio/`, skills `audio-playbook`/`studio-dev`.
- **Docs:** `STUDIO_SPEC.md` 1.47.0 (FR-AUT-6 note), `UX_AUTOMATION.md` §8.3,
  `MANUAL_TEST_P2.md` §3d `[2-1d]`, `USAGE.md`/`USAGE_RU.md` §13, `HANDOFF_MIX_MASTERING.md`
  §7.47/§1/§11, `HANDOFF_NEXT_SESSION.md` §0, `docs/README.md`, `CHANGELOG.md` `[0.1.8-alpha]`.

### 5.4z15 0.1.9 polish — punch close/coverage safety (N1–N6), reopen minors, automation nits, CI LAME guard — **delivered (merge `d12f43c`, 2026-12-29)**

> **Delivery note — patch-level polish, no new features, no requirement IDs added** (status notes
> on FR-AUT-6, FR-MX-4, FR-REC-7, FR-MST-8, NFR-L-6). Merge **`d12f43c`** (`merge: 0.1.9 polish —
> punch close/coverage safety (N1–N6), reopen minors, automation nits, CI LAME guard`; branch
> `fix/post-0.1.8-polish` from `main` `5dad2f9`: `1c43257` + `f83da62` + `4d89396` + `6826b2f`;
> **14 files, +1634/−164**: `src/studio/Session.{h,cpp}`, `src/studio/WavExport.{h,cpp}`,
> `src/ui/AutomationLaneLayout.h`, `src/ui/MainComponent.{h,cpp}`, `src/ui/Timeline.{h,cpp}`,
> `packaging/linux/make-deb.sh`, `scripts/check-lame-bundle.sh`, `.github/workflows/ci.yml`,
> `tests/test_integration.cpp`, `tests/test_studio.cpp`).

- **Punch safety (Epic 8 phase 5c N1–N6 + teardown; `EPIC8_GAPS.md` phase 5):** N1/N2 —
  `Session::close()` on a rolling punch calls `pollModelRecording()` (as the tick) +
  `finishPunchPrep()` (order: teardown/capture before `edit.reset()`), keeping the take record
  and the take clip, unconditional `modelTakeActive=false`; no muted window on disk without a
  replacement, no take clip without a recording; Discard in `confirmUnsavedChanges` during a
  recording keeps the take (data priority, documented in `MainComponent.cpp`). N3 —
  `PunchTakeSpan::trackItemID`, coverage per track (global `fullCoverage` removed), the
  duplicate path writes the span; a full take keeps that track's mutes, a partial take restores
  only that track's uncovered tail/prefix. N4 — punch junk threshold `max(1e-6, minClipSeconds)`.
  N5 — junk-drop only on the punch path; a zero-length non-punch take (`≤1e-6`) is dropped as
  before, a tiny non-zero non-punch take is kept. N6 — `insertPunchClipCopy` + pending
  transaction reset on a failed insert/`!changed`. `stopRecording` teardown on a playing
  transport covered by a follow-up test (`close` after `stopRecording(false)` on playing). Not
  done: playback continues at punch-out, MIDI punch, hotkey/button.
- **Reopen minors (B1–B4, from the 0.1.4 recording-session reopen review):** B1 — a matched
  manifest row keeps per-track fields (`volumeDb/pan/armed/takes/nextTake/engineItemID/name`,
  except `index/inputHardware`); on a hardware-only match the manifest name stays the manifest
  role (a user rename is reset), `armed` is not carried, `engineItemID` only binds a live engine
  track with that hardware not claimed by another row; `name` survives only on a name match. B2
  — `enabled/armed/role` from a stale model are applied only to non-manifest inputs (manifest
  stays `enabled=true`, trim kept). B3 — fail-closed scope documented. B4 — the seed name is
  stale only when it matches the stale model's row (unconditional
  `replacedModelTracks.size() <= 2` removed; hardware fallback for `Track N` kept — Tracktion
  resets the name); tests added/updated.
- **Automation nits closed (C1–C8, from the 0.1.8 Bézier handles review):** C1 single
  `getPairAutomation` in the gesture begin; C2 readout-cache reset on parameter/fx-target/track
  change; C3 one hit-test per click (`decideCurveBandMouseDown(const CurveBandHit&)`); C4
  fallback branch of the pair gesture compares against each member's current curve (expanded
  pan), writes when different, clears `bypass=false` on the matched member; C5 dead
  `shapeHandleSideName` removed; C6 in/out tie-break documented + unit-tested (incoming); C7
  hover highlight compares `selectedPoint`; C8 pure helpers `shapeHandleDragSelectedPoint` /
  `shapeDragPreviewPoint` + unit.
- **Loop 5a/5b:** m1 no-op loop edit test (no dirty/no undo); m2 `!(abs(...) <= eps)` (NaN = a
  change); `Alt`-hover over a loop handle shows the move cursor.
- **MP3/CI:** `make-deb.sh` single `REPO_ROOT`; the MP3 true-peak warning shows only after a
  successful render start (race documented); `setMp3TruePeakCeilingOverrideForTests` under
  `RRS_STUDIO_TEST_HOOKS` makes the forced-warning/no-warning/real branches deterministic;
  `.github/workflows/ci.yml` runs `scripts/check-lame-bundle.sh` in the build job (mac/linux) and
  the asan job; `check-lame-bundle.sh` uses `grep -c` instead of `grep -q` (no SIGPIPE false
  negative under `pipefail`) and `find` with no result → `exit 1`.
- **Review (`code-reviewer`):** round 1 **`approve with comments`** (no blockers/majors; minors:
  Discard-close keeps the file; `modelTakeActive` guard; zero-length non-punch; B1 `engineItemID`/
  name on hardware-only match; C4 bypass; CI `pipefail`; MP3 no-warning branch) → `6826b2f` →
  delta **`approve`** (residual nits: `bd.engineItemID` test check weaker; manifest-row rename
  resets to the manifest role on a hardware-only match — reflected in the changelog/spec;
  `check-lame-bundle.sh` "tool missing" indistinguishable from "no matches" — pre-existing; B4
  name branch hardware; C7 cosmetics).
- **Gates on `6826b2f`:** Mac fast-set **3/3** (unit **324**); `check_ui_ascii.py src --i18n`
  OK; `add_test=12`; Linux 105 Release **12/12** (534.29 s; unit 324, integration **513**); ASan
  **12/12** (649.07 s; 0 ASan/LSan); targeted Release: `punch*` 37/1052, `recording session
  reopen*` 7/493, `automation:*` 46/2509, `*MP3*` 6/312.
- **Follow-ups (not blockers):** B4 name branch (hardware); C7/disabled marker cursors (UX §3.3);
  `check-lame-bundle.sh` tool-presence check; the CI LAME-guard step has not run in a real
  Actions run (locally/YAML verified); Discard-close take preservation (intentional, documented);
  FR-MX-4 pair write-on-move/mode/pair strip; playback continues at punch-out / punch hotkey /
  MIDI punch / pre-roll; Epic 6 (later), Epic 7 (hardware), NG12 Assistant (decision); Epic 10
  postponed; macOS signing/notarization.
- **Owner decisions (2026-12-29):** 0.1.6/0.1.7/0.1.8 accepted on the installed builds (auto lane,
  MP3, 2 handles — "ок"); Epic 10 (devices) postponed; loop-record deferred (duplicates as
  clips/takes); XR18 two-pass (4 FX on record + 4 FX on master); knowledge hub stays on EN
  markdown files (`AUDIO_PLAYBOOK.md` 104 lines, `DEV_PLAYBOOK.md`, `SOURCES.md`, presets,
  `scripts/ops-audio/`, skills); temp cleanup done (~170 GiB free; rollback 0.1.6/0.1.7 kept).
- **Docs:** `STUDIO_SPEC.md` 1.47.1 (status notes only), `EPIC8_GAPS.md` phase 5,
  `MANUAL_TEST_EPIC8.md`/`MANUAL_TEST_P2.md`, `HANDOFF_MIX_MASTERING.md` §7.48/§1/§11,
  `HANDOFF_NEXT_SESSION.md` §0, `AUDIO_PLAYBOOK.md`, `DEV_PLAYBOOK.md`, `docs/README.md`,
  `CHANGELOG.md` `[0.1.9-alpha]`.

### 5.5 R5 — automation (fader + pan)

> **Contract (spec 1.11.0):** [`STUDIO_SPEC.md` §3.12](STUDIO_SPEC.md#312-automation--fader-and-pan-stage-r5-planned)
> — **FR-AUT-1…8**: volume/pan only (track, master, linked pair as **one** curve set); the engine's
> `AutomatableParameter`/`AutomationCurve` as the model; `read/touch/latch/write`
> (`AutomationMode`, default read) persisted with the Edit; write-on-move via
> `AutomationRecordManager` with **one pass = one undo transaction**; a per-lane curve UI respecting
> R3 zoom/snap; curves only in `.tracktionedit` (orphan curves open, never fatal); no
> plugin-parameter automation, no trim mode, no MIDI-learn. **Status: P2-1a automation core is
> delivered (merge `f95bbd2`; `8e5cad0` + fix `b8fd611`; review `approve with comments` on
> `b8fd611`; gate 2 on `b8fd611` Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`; unit 230 /
> 84 016; integration `automation:*` 10/10 (422)) — see §5.4z; P2-1c recipe v4 is delivered
> (merge `08f37c4`; `85f0e63`; review `approve with comments`; gate 2 on `85f0e63` Release 12/12
> `363.30 s` + ASan 12/12 `415.24 s`; unit 231 / 84 201; `mix recipe v4:*` 2/2 (196), `automation:*`
> 12/12 (472)) — see §5.4z2; P2-1b modes/write-on-move is delivered (merge `1fdc21e`; `110f773` + fix `5e77759`;
> review `approve with comments` on `5e77759`; gate 2 on `5e77759` Release 12/12 `371.60 s` +
> ASan 12/12 `421.95 s`; unit 233 / 84 450; `automation:*` 20/20 (737)) — see §5.4z3; **P2-1 (1a+1b+1c+1d) is in
> `main`**: P2-1d lane UI is delivered (merge `f52f156`; `ef80e71` + fix `553e40c`; review
> `approve with comments` on `553e40c`; gate 2 on `553e40c` Release 12/12 `370.91 s` + ASan 12/12
> `427.92 s`; unit 241 / 183 835; `automation:*` 24/24 (1006)) — see §5.4z4; P2-2a plugin
> parameter automation core is delivered (merge `a666dee`; `0ee88b9` + test fixes
> `dcb3063`/`2b07f75`; review `approve with comments` on `0ee88b9`; gate 2 on `2b07f75` Release
> 12/12 `375.97 s` + ASan 12/12 `434.23 s`; unit 243 / 183 904, `automation:*` 29/29 (1 450),
> regression 100/100 (4 846)) — see §5.4z5; P2-2c recipe v5 (`pluginAutomation[]`) is delivered
> (merge `56ca1ba`; `985aac9` + fix `1fdba0d`; review `approve with comments` on `985aac9` →
> delta `approve with comments` on `1fdba0d`; gate 2 on `1fdba0d` Release 12/12 `381.80 s` + ASan
> 12/12 `438.99 s`; unit 244 / 184 132, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196),
> `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `automation:*` 29/29 (1 451),
> `plugin transfer*` 13/13 (462)) — see §5.4z6; P2-2b plugin parameter write-on-move is delivered
> (merge `8ea56b9`; branch `feat/p2-2b-plugin-write` from `main` `374a057`: `c355aee`; review
> `approve with comments` on `c355aee`; gate 2 on `c355aee` Release 12/12 `385.04 s` + ASan 12/12
> `444.56 s`; unit 244 / 184 132, `automation:*` 33/33 (1 741), `mix recipe v5:*` 5/5 (368),
> `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831),
> `plugin transfer*` 13/13 (462)) — see §5.4z7; **P2-2d plugin parameter UI is delivered**
> (merge `4735bd4`; branch `feat/p2-2d-plugin-ui` from `main` `e5ec6f4`: `added2b` +
> `a727faf` + `e9cd17a` + `e9184eb`; review round 1 `changes requested` on `a727faf`
> (B1, M1 54 px, minors) → fix `e9cd17a` → delta `approve with comments` → test fix
> `e9184eb`; gate 2 on `e9184eb` (Linux-105) Release 12/12 `387.21 s` + ASan 12/12
> `448.98 s`; unit 245 / 185 437, `automation:*` 37/37 (2 032), `fx panel*` 2/2 (174),
> `automation fx picker:*` 1/1 (41), `mix recipe v5:*` 5/5 (368), `plugin transfer*`
> 13/13 (462)) — see §5.4z8.** **P2-2 is complete in its 2a–2d scope (`a666dee` /
> `56ca1ba` / `8ea56b9` / `4735bd4`; 2e docs `584ca0c`). **P2-1 (1a–1e) is fully delivered in
> `main`**: **P2-1e verification — delivered (merge `fdf16e6`; `feat/p2-1e-verification` from
> `main` `762f4da`: `e9672f3` + fix `2c9a180`; review `approve with comments` on `e9672f3`; ASan
> gate on `2c9a180` 12/12 `521.51 s`, targeted `automation:*` 42/42 (2 272); Release unit 271 /
> 193 303, new P2-1e 5/5 (262 assertions), `automation:*` 42/42 (2 273), regress 80/80 (7 497))**
> — see §5.4z10; manual acceptance of P2 on the installed `f52f156` is owner-pending.
> Decomposition: **1a** core API/model (delivered) → **1c** recipe v4 (delivered) → **1b**
> modes/write-on-move (delivered) → **1d** lane UI + `Auto_*` keys (delivered) → **1e**
> verification (delivered, tests); **P2-2** plugin parameters — phase 2 (2a–2d delivered, 2e docs).
> **Update (2026-12-27, merge `8b836d4`, §5.4z12):** owner-reported 0.1.5 lane UX bugs fixed
> (empty-lane baseline + pill, value snap/magnet/hover readout, Bézier handle drag) and the
> linked-pair fader/pan/wheel automation trim delivered (FR-MX-4 partial — pair write-on-move/
> mode/pair strip still open); review delta `approve`; ASan gate `ctest` 12/12 `612.06 s`, unit
> 318 / 278 962, `automation:*` 44/44 (2423); install 0.1.6 pending.
> **Update (2026-12-29, merge `d12f43c`, §5.4z15):** 0.1.9 polish closed the 0.1.8 automation
> nits C1–C8 and the pair fallback edge; still open: FR-MX-4 pair write-on-move/mode/pair strip,
> cursors UX §3.3.
>
> **Partial delivery (2026-12-14, §5.4j C11):** **track volume** automation exists as a `Session` API
> and a recipe field — `setTrackVolumeAutomation` / `clearTrackVolumeAutomation` /
> `getTrackVolumeAutomation`, one undo transaction per curve, `automation[]` in the mix recipe. It is
> **not** stage R5: no pan automation, no `read/touch/latch/write`, no write-on-move, no automation
> lane UI, no master/pair curves — tasks below stay open (R5-1 is partial). **Later (2026-12-15,
> §5.4l):** the mixer fader trims the track's curve (one drag = one gesture/undo/save, during
> playback) and `automation: [{trackIndex, points: []}]` clears the curve.

| Task | Requirement | Status |
|------|-------------|--------|
| R5-1 — automation model in `Session` | FR-MM-6, **FR-AUT-1/2** | **delivered (partial) — merge `f95bbd2`** (`feat/p2-1a-automation-core`: `8e5cad0` + fix `b8fd611`; review `approve with comments` on `b8fd611`; gate 2 on `b8fd611` Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`), §5.4z: track volume + pan, master volume/pan, linked-pair curves, converter `AutomationMap.h`, master mute wins, static setter guards, orphan warning, undo/redo fix; modes/write-on-move — **P2-1b**; recipe v4 — **P2-1c**; install new build — dmg/install DONE (devops, 2026-12-21: f52f156, dmg `3335bcd6…`, бинарь `51fd6e04…`, awaiting owner acceptance) (facts in a separate docs commit) |
| R5-2 — read/touch/latch/write + write-on-move | FR-MM-6, **FR-AUT-3/4/5** | **delivered — merge `1fdc21e`** (`feat/p2-1b-modes-write`: `110f773` + fix `5e77759`; review `approve with comments` on `5e77759`; gate 2 on `5e77759` Release 12/12 `371.60 s` + ASan 12/12 `421.95 s`), §5.4z3: per-track modes persist in Edit, write-on-move pass = one undo `Automation pass` (dirty by open actions), touch/write punch-out, latch to stop, `write→latch` (master only when recorded), offline render resume, `isRecording` guard, pair refusal, offset gestures, WR badge; unit 233 / 84 450, `automation:*` 20/20 (737); dmg/install DONE (devops, 2026-12-21: f52f156, dmg `3335bcd6…`, бинарь `51fd6e04…`, awaiting owner acceptance) |
| R5-3 — automation lane UI | FR-MM-6, **FR-AUT-6** | **delivered — merge `f52f156`** (`feat/p2-1d-lane-ui`: `ef80e71` + fix `553e40c`; review `approve with comments` on `553e40c`; gate 2 on `553e40c` Release 12/12 `370.91 s` + ASan 12/12 `427.92 s`), §5.4z4: `AutomationLaneLayout.h`/`AutomationSnap.h`/`AutomationLaneModel.h`, lane in `MainComponent` (64 px, master lane, points/Bézier, modes, snap, live pass area, orphan hint, EditActionLock `"automation"`, pair lane via pair API), point API, `AUTO`/`WR` badges, all 39 `Auto_*` keys; unit 241 / 183 835, `automation:*` 24/24 (1006); dmg/install DONE (devops, 2026-12-21: f52f156, dmg `3335bcd6…`, бинарь `51fd6e04…`, awaiting owner acceptance) |
| R5-4 — persistence, tests, docs | FR-MM-6, **FR-AUT-7** | **delivered — merge `f95bbd2`** (1a: curves round-trip across save/open/relocation, orphan scan warns `warning: ignored orphan automation curve for missing parameter '<paramID>'`, never fatal; UI `Auto_OrphanIgnored` — 1d `f52f156`) + **P2-1e verification merge `fdf16e6`** (`feat/p2-1e-verification` from `762f4da`: `e9672f3` + fix `2c9a180`; review `approve with comments`; ASan gate on `2c9a180` 12/12 `521.51 s`; five new tests: renders ≥ 1 dB RMS with track/pair curves, reopen + moved session directory without a second copy in `notes.json`, master/pair orphan ghosts warn + `count==2` + survive third reopen, master mute with a master pan curve, muted track with volume curve + solo; unit 271 / 193 303, new P2-1e 5/5 (262), `automation:*` 42/42 (2 273), regress 80/80 (7 497)); **manual acceptance pending (owner, `f52f156`)** |
| R5-5 — recipe v4 (`panAutomation[]`, `masterAutomation`, `pairAutomation[]`, pair by `pairId`) | FR-MM-6, **FR-AUT-1/7** | **delivered — merge `08f37c4`** (`feat/p2-1c-recipe-v4`: `85f0e63`; review `approve with comments`; gate 2 on `85f0e63` Release 12/12 `363.30 s` + ASan 12/12 `415.24 s`), §5.4z2: v4 fields/capture/apply/conflicts, duplicates rejected (`automation[]` tightening for v1–v3), cheap P2-1a fixes; unit 231 / 84 201, `mix recipe v4:*` 2/2 (196), `automation:*` 12/12 (472); dmg/install DONE (devops, 2026-12-21: f52f156, dmg `3335bcd6…`, бинарь `51fd6e04…`, awaiting owner acceptance) |
| R5-6 — lane UI + `Auto_*` keys (P2-1d) | FR-MM-6, **FR-AUT-6** | **delivered — merge `f52f156`** (`feat/p2-1d-lane-ui`: `ef80e71` + fix `553e40c`; gate 2 on `553e40c` 12/12), §5.4z4; **P2-1 (1a–1d) закрыт**; **P2-1e verification delivered merge `fdf16e6`** (§5.4z10); **Bézier handles fix (two in/out handles per selected point) merge `3b8f2a5`** (§5.4z14, 2026-12-28); ручная приёмка P2 — pending у владельца (0.1.6/0.1.7 accepted by owner; 0.1.8 installed — awaiting acceptance); dmg/install DONE (devops, 2026-12-21: f52f156, dmg `3335bcd6…`, бинарь `51fd6e04…`, awaiting owner acceptance) |
| R5-7 — plugin parameter automation core (P2-2a) | FR-MM-6, **FR-AUT-8** | **delivered — merge `a666dee`** (`feat/p2-2a-plugin-automation-core`: `0ee88b9` + test fixes `dcb3063`/`2b07f75`; review `approve with comments` on `0ee88b9`; gate 2 on `2b07f75` Release 12/12 `375.97 s` + ASan 12/12 `434.23 s`), §5.4z5: `PluginParameterMap.h`, listing builtin/external on tracks/master, `get/set/clearPluginParameterAutomation`, plugin-kind point CRUD, static guards, orphan/render/reopen; scope v1 — effects on tracks/bus/master (clip plugins/instruments out); next **2b** write-on-move → **2c** recipe v5 → **2d** UI lane picker/FX ParamRow; install new build — after 2b–2d / by decision |
| R5-8 — recipe v5 (`pluginAutomation[]`, P2-2c) | FR-MM-6, **FR-AUT-7/8** | **delivered — merge `56ca1ba`** (`feat/p2-2c-recipe-v5` from `main` `11fed4f` (code base `a666dee`): `985aac9` + fix `1fdba0d`; review `approve with comments` on `985aac9` → delta `approve with comments` on `1fdba0d`; gate 2 on `1fdba0d` Release 12/12 `381.80 s` + ASan 12/12 `438.99 s`), §5.4z6: `MixRecipe` v5 `pluginAutomation[]` (scope track/bus/master; builtin or external identity; 10 000 points/1000 entries), minimal writer (v1–v4 byte-identical), capture, apply (phase 1 + deferred planned-external `paramId` check, keep-set), scenes v5, `--apply-mix`/`MixFileModel` v1..v5; unit 244 / 184 132, `mix recipe v5:*` 5/5 (368), `automation:*` 29/29 (1 451); next **2b** write-on-move → **2d** UI lane picker/FX ParamRow; install new build — after 2b–2d / by decision |
| R5-9 — plugin parameter write-on-move (P2-2b) | FR-MM-6, **FR-AUT-3/4/5/8** | **delivered — merge `8ea56b9`** (`feat/p2-2b-plugin-write` from `main` `374a057`: `c355aee`; review `approve with comments` on `c355aee`; gate 2 on `c355aee` Release 12/12 `385.04 s` + ASan 12/12 `444.56 s`), §5.4z7: `begin/update/endPluginAutomationWrite`, `isPluginParameterAutomationRecording`, `getPluginParameterAutomationValue`; pass = one undo `Automation pass`, one save, empty pass no undo/save; track plugin shares `Track::automationMode`; touch/write punch-out, latch to stop, play-start punch-in; master/clip/instrument/protected/inactive/missing/no-param refusal; second target and volume/pan↔plugin pass mutual exclusion; mutation API refused during an open pass; linked-pair member plugin write allowed (volume/pan pair refusal kept); unit 244 / 184 132, `automation:*` 33/33 (1 741); next **2d** UI lane picker/FX ParamRow → **2e**; install new build — after 2d / by decision |
| R5-10 — plugin parameter UI lane picker / FX ParamRow (P2-2d) | FR-MM-6, **FR-AUT-6/8** | **delivered — merge `4735bd4`** (`feat/p2-2d-plugin-ui` from `main` `e5ec6f4`: `added2b` + `a727faf` + `e9cd17a` + `e9184eb`; review round 1 `changes requested` on `a727faf` (B1, M1 54 px) → delta `approve with comments` → test fix `e9184eb`; gate 2 on `e9184eb` Release 12/12 `387.21 s` + ASan 12/12 `448.98 s`), §5.4z8: FX chip `FX ▾` + popover, plugin lane (normalised 0..1, 2-line gutter, readout cache), master plugin read/points only (mode disabled + `Auto_MasterPluginNoWrite`, no `WR`), builtin `ParamRow` `AUTO`/`WR` + write-on-move drag (B1 refusal never falls into static), external `Editor`/`Automation` view with preserved editor + 28 px rows, mixer `AUTO` min 24 px / hidden < 54 px, 10 new keys #40–#49 (49 total); unit 245 / 185 437, `automation:*` 37/37 (2 032), `fx panel*` 2/2 (174), `automation fx picker:*` 1/1 (41); **P2-2a–2d delivered, 2e docs**; install new build — by owner decision (after 2d/2e) |

### 5.6 R6 — mastering, A/B, delivery

> **Contract (spec 1.11.0; delivery statuses updated in spec 1.14.5):** [`STUDIO_SPEC.md` §3.13](STUDIO_SPEC.md#313-mastering-delivery-and-reference-ab-stage-r6-planned)
> — **FR-MST-1…7** (EBU R128 + TP via `te::LoudnessMeter`; `Renderer::Parameters` with
> `shouldNormaliseByLUFS` / `normaliseToLevelDb = −13.5` / `limitTruePeak` /
> `truePeakCeilingDb = −1.0`, all overridable and all stated in the report; scope full/region/
> selected/stems with ±1 ms and NFC; progress + cancel ≤ 1 s with no partial files; **dither
> engine-only and off by default at 24-bit, recorded in the report** — confirmed off at 24-bit
> (P4-4, R6-9 resolved); a
> sidecar report; WAV 24/48 only) and **FR-AB-1…5** (reference `<cm-project>/master/*.wav`, fallback
> `mix/`, read-only, provenance shown, in-sync click-free switch at matched loudness, ΔLUFS/ΔTP,
> reference excluded from every render, comparison not auto-matching). Accuracy: **NFR-MST-1…2**
> (§4.10), A/B acceptance stays **NFR-MM-5**.
> **Status (2026-12-15): render + report delivered, A/B open.** What landed (mastering render, report,
> `--measure`, master built-ins, range/stems/multitrack export) is §5.4k; the review verdict and gate 2
> for those packages are not recorded yet.
>
> **Status update (2026-12-23) — P4-1 delivered (merge `efd5a36`, FR-MST-1/6/7).** Branch
> `feat/p4-1-meter-report` from `main` `0c91e0c`: `db548c0` (`feat(studio): P4-1 master LUFS-M
> meter, report plugin versions and background render measurement`) + `c6f3813` (review fixes) +
> `bd0a231` (test minors) → **merged `efd5a36`** (`merge: P4-1 master meter LUFS-M and background
> render report`; 13 files; new `src/studio/RenderReport.{h,cpp}`). Review: round 1 `approve with
> comments` on `db548c0` → fix `c6f3813` → delta review `approve with comments` → test minors
> `bd0a231`. Gate: ASan on `c6f3813` **12/12 `454.67 s`**; on the final `bd0a231` **12/12
> `457.68 s`** (105; incremental build). Numbers: unit **246 / 183 268**; Release targeted
> **103/103 (5 043)**, incl. `mastering render*` **7/7 (168)**; Mac fast-set 3/3; `--i18n` OK;
> `add_test=12`. **Delivered:** **LUFS-M** — 5th row of the master meter (I/S/M/TP/LRA), a 45 px
> block (5×9) in `MixerLayout`, `formatMomentaryLufs` (`--.-` when invalid), key
> `Master_MeterMomentary` (EN/RU `LUFS-M`); **`masterChain[].version`** — external
> `te::ExternalPlugin::desc.version`, builtin `RAW_RADIO_STUDIO_VERSION` (studio version), fallback
> `"unknown"`, system plugins (`rrsMonitorLimiter`/`rrsLoudnessMeter`/`level`) still excluded,
> versions passed into CMake targets; **background measurement/report** — render to a temp WAV →
> worker thread (not detached, joined in `~Handle`/`cancelAndWait`) reads the WAV through
> `te::LoudnessMeter`, report to a temp JSON + atomic rename; the WAV replaces the destination
> atomically only after the report is ready; `Handle::getStage()`
> (`rendering/measuring/done/cancelled/failed`), `getReportProgress()`, `cancelAndWait()`; on a
> **measurement error** the WAV is valid, the report has `ok:false`, `measured:null`,
> `measureError:<text>`, callback `success=false`; on success `ok:true` (additive); test hooks only
> under `RRS_STUDIO_TEST_HOOKS`. **Review fixes closed:** transactional pair install of WAV+report
> (`render_report::installPairAtomically`: preflight, backup `*.bak-<uuid>`, rollback, backup
> deletion on success), Windows fallback backup/move/restore, `WavExport.h` comments on
> `cancel()`/`getReportProgress()`, liveness (`alive` only in `~Handle`, `cancel()` →
> `cancelRequested`; a cancel while the Handle is alive delivers completion and restores the
> metronome), `RenderTestHooksCleanup` (RAII), tests (cancel in engine-render, repeated
> `cancelAndWait`, report-install rollback, raw `"measured": null`, preflight/rollback unit), UI
> budget 220 px. **P4 status:** P4-1 delivered; next **P4-2** (render scope/CLI flags/progress+
> Cancel/±1 ms/NFC), **P4-3** A/B, **P4-4** −13.5 LUFS/mastering UI/VST/docs. Installed build
> `f52f156` unchanged; dmg — after P4 / owner decision. Follow-ups: m2 stale `WavExport.h` comment
> (in P4-2), m4 error paths of `installAtomically` (P4-2/next package), m6 crash between the two
> renames (`.bak-*` remains — known limitation); the Windows branch was not built/tested (POSIX
> only).
>
> **Status update (2026-12-23) — P4-2 delivered (merge `36f2f9a`, FR-MST-3/4/5/7).** Branch
> `feat/p4-2-render-hardening` from `main` `524bd32`: `e8a5dae`
> (`feat(studio): P4-2 render scope, CLI validation, progress+cancel, NFC and ±1 ms (FR-MST-3/4)`)
> + review fixes `2d63dde`, `99b3a66`, `e0f07df`, `fa5f1be` → **merged `36f2f9a`**
> (`merge: P4-2 render hardening — CLI validation, selected tracks, progress/Cancel, NFC and ±1 ms
> (FR-MST-3/4/5)`; `--no-ff --signoff`; 22 files; new `src/studio/ExportCli.h`,
> `src/studio/UnicodeNfc.h`, `src/studio/WavRenderStage.h`, `src/ui/RegionExportOutcomeUi.h`;
> `src/studio/ExportSelection.h` was changed, not new). Review `code-reviewer`: 1st round
> `approve with comments` → `changes requested` ×3 (NFC CCC not per `UnicodeData`; post-join
> `failed` race in `MainComponent`; region-cancel classification in `MarkerListPanel` by a flag
> instead of the actual `Outcome`) → final **`approve with comments`** on `fa5f1be`. **ASan gate on
> `fa5f1be` (105, incremental):** build `569 s`, `ctest` **12/12**, `466.22 s` (integration
> `416.24 s`, unit `3.42 s`). Numbers: unit Mac **252 / 183 560**, 105 Release **252 / 183 573**;
> targeted `region export*, WavExport*` **13/13 (322)**; regress **95/95 (4 843)**
> (`mastering render*, master loudness*, master chain*, stems export*, region scenes*, live region
> scenes*, mix scenes*, mix recipe*, clip plugins in scenes*, automation:*`); Mac fast-set 3/3;
> `--i18n` OK; `add_test=12`. ASan runs of the intermediate fixes (`2d63dde` `467.33 s`, `99b3a66`
> `467.86 s`, `e0f07df` `468.45 s`) are not the canon. **Delivered:** (1) **CLI validation** —
> `ExportCli.h` `validateRenderFlags()`/`validateRenderFlagsFromArgs()`: `--normalise-lufs`/
> `--true-peak`/`--plain-render` without `--export-session`/`--export-regions` →
> `error: <flags> need --export-session or --export-regions`, exit 2; runs after `--PluginScan` and
> before `--version`/`--measure`/`--list-plugins`/selftests; `--plain-render` + mastering flags
> conflict kept; (2) **selected tracks (FR-MST-3)** — `ExportSelection.h` `mapTrackSelection`
> (1-based → 0-based + return-closure, validation), `WavExportRange::{trackIndices,
> selectionTrackNumbers}`, `WavExport::start` → `te::toBitSet` selected `AudioTrack*` →
> `params.tracksToDo`, `useMasterPlugins=true`; works for `--export-session`/`--export-regions`;
> `--tracks` also valid for stems/multitrack; stale/out-of-range non-empty list →
> `fail("The selected tracks do not exist in this session.")` **before** `createDirectory()`;
> report `selection: { kind: "tracks", trackNumbers: [...] }` only when a selection was given;
> out-of-range CLI → exit 2 (`error: --tracks: track 99 does not exist (1..2)`); (3)
> **progress/Cancel (FR-MST-4)** — `MainComponent::beginWavExport` modal `AlertWindow` (stages
> `rendering`/`measuring`, progress from `getProgress()`/`getReportProgress()`, Cancel →
> `cancelAndWait()` → shared `finishWavExport`, no success toast on a real cancel), `requestId`
> guard; race: `WavRenderStage.h` (`WavCancelDecision`/`wavCancelDecisionFor`/
> `wavCancelDecisionAfterJoin`: `failed` wins → wait for the queued completion with the real
> error; `done` → success; else cancelled), stage re-read after join; `RegionExport::ExportControl
> {shouldCancel, onProgress}` in `exportPlanned`/`renderOne`/`exportMarkedRegions` — cancel
> removes temps, leaves the old destination/report untouched, stops the batch;
> `MarkerListPanel::exportRegion` progress/Cancel dialog; `RegionExportOutcomeUi.h`
> (`classifyRegionExportOutcome`/`isRegionExportCancelledError`) classifies from the actual
> `Outcome` (success/cancelled/error; `finishAsSuccess` on Cancel is not lost, a real error is not
> masked); new keys `Main_ExportRendering`/`Main_ExportMeasuring`/`Main_ExportCancelled` (EN/RU);
> the dialog is gated by `getPeer()!=nullptr` (headless); (4) **NFC and ±1 ms (FR-MST-3/4)** —
> `UnicodeNfc.h` `nfc::normalize` (Cyrillic canonical pairs incl. 0476/0477, Latin-1/Ext-A, Hangul
> algorithmically, CCC table 0300–036F + 0483–0489 + 1AB0–1ABF + 1DC0–1DFF + 20D0–20F0 + FE20–FE2F
> verified against `unicodedata` 13.0 — 0 mismatches; unknown marks outside the blocks = starter;
> invalid UTF-8 → input unchanged); applied in `RegionExportNaming::sanitizeLabel` before
> trim/split, `baseFileName`/`uniqueFileName` (collisions compared in NFC), `region.label` and
> `scene.label` (in `RegionExport.cpp`/`WavExport.cpp`); ±1 ms test (frames ≤48 at 48 kHz,
> `region.start/end`, `durationSeconds`, NFC Cyrillic in name/report); (5) **P4-1 follow-ups** —
> m2 `WavExport.h` comments fixed; m4 `installPairAtomically`/`installAtomically` propagate
> `restoreError`, log an undeleted backup, the Windows branch builds a fresh error text; m6 crash
> between renames documented in `RenderReport.h`. **P4-2 follow-ups (not blockers):**
> `isRegionExportCancelledError` suffix `endsWith("Cancelled")` may catch `NotCancelled`/
> `OperationCancelled` (narrow to `== "Cancelled"`/`endsWith(" Cancelled")` or document; pin the
> forms `"Export Cancelled"`/`"Cancelled: ..."` in tests); UI-wiring test of
> `MarkerListPanel::exportRegion` (success/cancelled/error) — only the pure classifier is tested
> now; fallback `Main_ExportFailed` with an empty `{error}` (meaningful text `"unknown error"`/
> `"no output produced"`); Windows branch of `installAtomically` was not built/tested (POSIX
> only); manual GUI check of the progress/Cancel dialogs (headless creates none). **P4 status:**
> P4-1 and **P4-2 delivered**; next **P4-3** A/B → **P4-4** −13.5 LUFS/mastering UI/VST/docs.
> Installed build `f52f156` unchanged; dmg — after P4 / owner decision.
>
> **Status update (2026-12-23) — P4-3a reference A/B model + P4-3b reference A/B core delivered
> (merges `d94d6c8` / `bf40b03`; FR-AB-1…5, Epic 9 R6-6).** Base: branch `feat/p4-3a-ab-model`
> from `main` `71bbe68`: `4af07a3` (`feat(studio): P4-3a reference A/B model — read-only reference
> discovery, attenuation-only loudness matching a…`) + `8888fd8` (delta — pretty JSON flag,
> overflow-safe formatters, zero-length reference and JSON escaping) → **merged `d94d6c8`** (model
> only: discovery/metadata/attenuation-only match/JSON snapshot; no UI). **P4-3b:** branch
> `feat/p4-3b-ab-plugin` from `main` `d94d6c8`: `a56a8c5` (`feat(studio): P4-3b reference A/B
> plugin, streaming sync, session API and report`) + review-fix commits `a755850`, `858b600`,
> `b3642ec` → **merged `bf40b03`** (`merge: P4-3b reference A/B plugin, streaming sync, session API
> and report (FR-AB-1…5)`; `--no-ff --signoff`; **17 files, +5 173/−34**; new
> `src/studio/AbReferencePlugin.{h,cpp}`, `src/studio/AbCrossfade.h`). Review `code-reviewer`:
> round 1 **`changes requested`** (M1 offline isolation/restore; M2 master gain/pan; M3
> sample-rate race; M4 Edit not guarded; minors) → `a755850` → delta **`changes requested`** (M2
> blocker: master automation/side effects of `setParameter`; M4 incomplete; `error` out-param;
> false-positive `mutError`; tests) → `858b600` → delta **`changes requested`** (M4: still
> unguarded `setMonitoringBypass`/`removeInstrument`/`convertTrackToMidi`/cue/submix/send/
> `setTrackMakeupDb`/metronome/presets/routing persist; `&error`; tests) → `b3642ec` → delta
> **`approve with comments`** (no blockers/majors; follow-ups below). **ASan gate on `b3642ec`
> (105, incremental):** build 1140 s, `ctest` **12/12**, **492.68 s** (integration 442.46 s, unit
> 3.45 s). (On `858b600`: 490 s — not canon.) Targeted ASan: `A/B reference:*` 16/4 753,
> `master chain*` 3/111, `master loudness*` 1/549, unit `A/B *` 6/2 258. Numbers (Release, 105):
> unit **258 / 185 834**; `A/B reference:*` **16 / 4 753**; regress green (`master loudness*`
> 1/549, `master chain*` 3/111, `bypass: monitoring bypass*` 2/58, `WavExport*` 7/138, `mastering
> render*` 7/168, `region export*` 6/184, `mix recipe*` 24/1 292, `mix scenes*` 13/441,
> `automation:*` 37/2 011, `markup:*` 23/612, `clip plugins*` 8/597, `Epic 4*` 6/169, `offline
> export restores*` 1/15); Mac fast-set 3/3; `--i18n` OK; `add_test=12`. **Delivered:**
> `AbReferencePlugin` — `te::Plugin` `xmlTypeName="rrsAbReference"`, system-insert in the master
> chain after the loudness meter / before master volume (like the loudness meter; no undo);
> read-only streaming — loader thread (joined in the destructor/`stop`), `AudioFormatReader`,
> linear resample to the session rate, mono→L/R / first two channels, bounded SPSC ring 65536
> (backpressure); sync by `rc.editTime` (`t→t`; shorter → silence, longer → truncation),
> equal-gain crossfade ~10 ms, fade-out→resync→fade-in on seek/loop/stop-start/underrun; bypass in
> `rc.isRendering || edit.isRendering()`; master mute also silences the reference;
> attenuation-only match gains (`<=0`); atomic counters; sample-rate epoch/`streamRate` (rate
> change in `initialise` invalidates the stream / loader re-gen; the consumer never adopts a
> foreign rate); loader failure state (`hasReferenceLoadError()`/`getAbReferenceInfo().error`).
> `AbCrossfade.h` — pure equal-gain math (unit `A/B crossfade math…`). `AudioEngine.cpp` —
> `createCustomPlugin` for `rrsAbReference`. `Session`: `ensureMasterAbPlugin()` on open
> (fail-closed: «master chain is full…» error on a full chain; an old 16-plugin project opens with
> a warning; A/B is a permanent system slot → 12 user slots); API
> `loadAbReference`/`clearAbReference`/`hasAbReference`/`getAbReferenceInfo`/`setAbMonitorMode`/
> `getAbMonitorMode`/`toggleAbReference`/`getAbComparison`/`startAbMeasurement`/
> `cancelAbMeasurement`/`isAbMeasuring`/`getAbMeasurementProgress`/`getAbReportSnapshot(range)`/
> `stopAbForRender`/`clearAbForRender`; A/B transient (plugin ValueTree neutral / no path / no
> measurements; reopen → Mix without reference; not in recipe/scene/notes); excluded from
> `getMasterPlugins`/`getMasterBuiltinPlugins`/`isProtectedPluginForAutomation`/recipe/scene/
> `pluginsExact`/master move/remove/automation/bypass/`masterChain` report; late-install receives
> `setMasterMuted`; master mute sync silences the reference. Background measurement
> (`startAbMeasurement`): offline isolation like the export (`captureTransportForOfflineRender`,
> `clearCueMixListening`, `clearMonitoringBypass`, `setSoloBypassForRender(true)`,
> `stopAbForRender`) + restore on success/cancel/start error (shutdown — the Edit is replaced, no
> restore); temp mix — offline plain render without the monitor limiter into an OS temp file (not
> `studio/Renders`, not deliverable) + `measureFile`; reference — streaming `te::LoudnessMeter`
> over the span (`t→t`, shorter → silence) with a **post-master transform** of the static master
> volume/pan (`te::getGainsFromVolumeFaderPositionAndPan`, gainL/gainR to the reference channels —
> without mutating live master parameters); refusal before mutations on master vol/pan automation
> points/recording/mode≠read (`"Disable master volume/pan automation before an A/B measurement."`)
> and on `masterMuted` (`"The master is muted: unmute it before an A/B measurement."`);
> `getAbReportSnapshot` non-finite range → invalid, `label` NFC; `loadAbReference` validates the
> file before `cancelAbMeasurement()`; cancel/progress ≤1 s (except a long `measureFile` pass);
> temp cleanup; `callAsync` (shared state); autosave/save skipped; Edit lock:
> `isEditLockedByAbMeasurement()`, `anyExportBusy()`/`editlock::editActionsLocked` (4-arg
> overload), a single `rejectAbMeasurementMutation` in **207** places (save/saveAs/createNew/open/
> undo/redo/clips/markers/scenes/automation/plugins/MIDI/routing/input/cues/submix/metronome/
> transport/presets/service mutators; out-`error` passed as `&error`; `lastError` matches;
> `"Cannot modify the session while an A/B measurement is running."`); deliberately allowed:
> `cancelAbMeasurement`/`close`/A-B control/const getters/`setSelectionSeconds`/`clearSelection`/
> `setAutosaveIntervalSeconds`/`setPresetDirectory`. `WavExportRange::abReport` (optional) →
> `RenderReport` writes `"ab"` only when an explicit valid snapshot was passed (otherwise the
> field is absent; not from global state); `RegionExport`/`MainComponent` —
> `stopAbForRender()`/`clearAbForRender()` before/after export (+ plugin bypass). Tests: unit +1
> (`A/B crossfade math`); integration +8 base +8 review: `A/B reference: load is read-only and
> leaves cm root untouched`, `…switching mix/reference is sample-aligned and click-free`,
> `…matched loudness equalises integrated readings and reports deltas`, `…never enters render,
> stems, recipe or scene`, `…state is not persisted across save/open`, `…render report includes ab
> block only for matching scope`, `…master chain full refuses A/B loading cleanly`, `…cancel/timeout
> of measurement leaves no temporary deliverable` + review (offline playback/Solo/bypass
> isolation, ±6 dB/pan/asymmetric stereo/mono + automation/mute refusals, sample-rate 44.1/96 +
> reverse order, edit lock guard sweep incl. clip/marker/automation/undo/cue/submix/
> setMonitoringBypass/setTrackMakeupDb/metronome, late mute, loader failure, NaN range/NFC).
> **Follow-ups (not blockers):** `storeMonitorLimiterState`/`loadMonitorLimiterState`/
> `ensureAudioDeviceOpen` (+ editor helpers `showPluginEditor`/`acquire*PluginEditor`) still
> unguarded or private; some cue/convert guard tests are weak (create cue/input before the lock +
> check `lastError`); `close()` during an active measurement with `routingSavePending` can lose the
> deferred routing; optional M2 case with different mix/ref levels; guard on transport mutators
> (play/pause/stop/…) fail-closed — P4-3c UI to account for; manual audio/click-free check on a
> real device — P4-3c; Windows branch not built (POSIX); `stopAbForRender()`→Mix (Reference is not
> restored after export). **P4-3c** (UI A/B: panel/switch/provenance/delta/measuring states, i18n,
> manual checklist) — pending. **P4 status:** P4-1, P4-2, **P4-3a/3b delivered**; next **P4-3c →
> P4-4**. Installed `f52f156` unchanged; new dmg by owner decision. `main` HEAD `bf40b03`.
>
> **Status update (2026-12-24) — P4-3c reference A/B panel UI delivered (merge `922a110`) —
> P4-3 fully delivered in code (P4-3a/3b/3c); FR-AB-1…5, Epic 9 R6-6.** Base: branch
> `feat/p4-3c-ab-ui` from `main` `cd0da4f` (UX spec `docs/UX_AB_REFERENCE.md`): `6de5706`
> (`feat(studio): P4-3c reference A/B panel UI, model and i18n (FR-AB-1..5)`) + review fixes
> `c4384e9`, `9996aad`, `c5bd920` → **merge `922a110`** (`merge: P4-3c reference A/B panel UI,
> model and i18n (FR-AB-1…5)`; `--no-ff --signoff`; **16 files, +4 053/−6**; new
> `src/ui/AbReferenceUiModel.h`, `src/ui/ReferenceAbPanel.{h,cpp}`). Review `code-reviewer`:
> round 1 **`changes requested`** (M1 selection pin not reset; M2 `composeRows` lost meta in
> measuring/cancelling; M3 raw `this` in the async `FileChooser` callback `chooseAbReference`;
> M4 selection span not clamped to the Edit length; m1 `Ctrl+T` on Mac; m2 repaint when only the
> reference name/path changes; m3 loader failure without `onStatus`; m4 direct load methods
> without the lock/`exportBusy` check) → `c4384e9` (also found and fixed a LevelMeasurer UAF in
> `buildConcertEdit`) → delta `changes requested` (B1 UAF still in `beginConcertRecording`/
> `removeAudioTrack`/`removeCueMix`/`discardNewInstrumentTrack`; M1 `pinned` change without
> repaint; m1 stale `localLoadError`; m2 hotkey test) → `9996aad` → delta `changes requested`
> (B1 early-failure `buildConcertEdit` + `openConcertSession` `edit.reset()` without detach;
> M1 test attach of the meter before removal; m1 submix move; m2 master-meter identity) →
> `c5bd920` → delta **`approve with comments`** (no blockers/majors; follow-ups below).
> **ASan gate on `c5bd920` (105, incremental):** build `1276 s`, `ctest` **12/12**, **`503.35 s`**
> (integration `453.07 s`); targeted ASan `meters:*`, `concert session:*`, `A/B reference:*`,
> `reference A/B UI panel:*` — 30 / 5 221. (On `9996aad` `501.68 s` — not canon.) Numbers
> (Release, 105): unit **267 / 189 349** (Mac 267 / 189 336); targeted **104 / 8 740**
> (`meters:*`, `concert session:*`, `A/B reference:*`, `reference A/B UI panel:*`,
> `master loudness:*`, `master chain:*`, `WavExport*`, `automation:*`, `clipEdits:*`,
> `markup:*`); B1 tests **2 / 43**; `concert session:*` 10/181 (meters); Mac fast-set 3/3;
> `--i18n` OK; `add_test=12`. **Delivered:**
> - **`ReferenceAbPanel`:** compact bar **56 px** (3 rows 22+14+14, padding 10×3) in the right
>   column above the bottom panel (not inside `MixerPanel`; master budget 220/22/25 and presets
>   untouched); visible: `!concertMode && hasEdit && (tracks>0 || hasAbReference()) && height ≥
>   142 (56+6+80)`; hidden in concert recording / without tracks / at low height; content
>   ≥684 px with overflow tiers (name ellipsis → scope group hidden → icon-only load →
>   clipping); row1: `[A/B] [source] filename…` + `[Session][Selection] [MIX][REF]
>   [Measure|Cancel] [Clear] [Load default] [WAV...]` (painted chips 22 px, hover/disabled/
>   active/pressed, hit = rect, tooltips), row2 status (hint/notMeasured/measuring NN%/
>   measuredLine/cancelling/error/loadError), row3 deltas + meta (rate kHz / ch / dur / UTC
>   date), 2 px accent progress; timer 15 Hz + `ChangeListener` (row cache, paint without
>   reading Session), `TooltipClient`.
> - **`abrefui` state model** (pure `AbReferenceUiModel.h`): priority `locked > exportBusy >
>   loadError > empty/loaded/measured(+error)`; `classifyMeasurementDone` (`ok==true` →
>   success; else exact `err=="Cancelled"` → cancelled; else error); measuring/cancelling by
>   `isEditLockedByAbMeasurement()` + local `cancelRequested`; span: `Selection` when
>   `hasSelection()`, else `Session` (0..Edit length) with clamp `[0, editLength]`,
>   normalisation; selection pin reset when the selection disappears and never "resurrects";
>   scope label frozen on success; empty `comparison.evaluated.label` → panel scope label;
>   loader failure (`!hasAbReference() && info.error`) → `loadError` (not empty); an error on
>   top of a valid reference keeps the old one, the error goes to row2; stale `localLoadError`
>   does not mask a new async loader failure (priority `info.error`, `onStatus` once, no spam).
> - **Controls:** `Load default` — `getStudioProject()->getRoot()` + `rrs::ab_reference::
>   findDefaultAbReference` + `loadAbReference` (disabled without a cm root +
>   `Ab_NoProjectTip`); `WAV...` — `FileChooser *.wav` / `Kind::reference` +
>   `LastDirectoryStore::Kind::reference`, callback with `SafePointer<MainComponent>` +
>   `serialAtOpen` + `actionEnabled(chooseFile)` (UAF / session-change race closed); `Clear` →
>   `clearAbReference()` (not saved); `MIX↔REF` → `setAbMonitorMode`/`toggleAbReference`;
>   `Measure` → `startAbMeasurement(start,end,error,done)`; `Cancel` → `cancelAbMeasurement()`
>   + `Ab_Cancelling`; `T` hotkey MIX↔REF (after `anyExportBusy()`, under the transport gate,
>   without modifiers — `abHotkeyModifiersClear` including `Ctrl` on macOS, repeat guard, does
>   not consume without a reference); `setExportBusy` on foreign export/stems/region; own lock —
>   only the panel is active (Cancel only), other panels/transport blocked by `anyExportBusy()`;
>   `editlock::lockedPanels` stays **7**; engine errors EN under i18n prefixes `Ab_Failed`/
>   `Ab_LoadFailed`.
> - **i18n:** 38 new keys `Ab_*` EN/RU (EN ASCII, RU in `UiTranslationsRu.cpp`, budgets;
>   `Common_Cancel`/`Fx_BusyText` reused); `last directory: reference`.
> - **Session (bonus P4-3c, LevelMeasurer UAF):** the cause of the `LevelMeasurer::removeClient`
>   "spine" in `Session::close()` was found and fixed — dangling meter clients on track
>   deletion/rebuild: `detachMeters()` before **each** `edit->deleteTrack` (`removeAudioTrack`,
>   `buildConcertEdit`, `beginConcertRecording`, `discardNewInstrumentTrack`, `removeCueMix`),
>   early-failure `buildConcertEdit` no longer attaches meters (detached, `metersTrackCount==-1`),
>   `openConcertSession` failure branches (`persist=false && !reopen` — `detachMeters()` +
>   partial Edit; `persist=true` — `detachMeters()` before reset), `beginConcertRecording`
>   failure `track==nullptr` — defensive detach before reset; `refreshMetersIfNeeded()` now
>   checks `metersMatchCurrentTracks()` (size/order/`measurer == &track->getLevelMeterPlugin()-
>   >measurer` + master identity `masterMeterPlugin` in the master list), refresh after
>   `addTrackToSubmix`/`removeTrackFromSubmix`; defensive `detachMeters()` (removeClient only
>   for a live measurer); test hook `setConcertBuildFailForTests`; ASan regressions (`meters:
>   track deletion paths detach and re-attach meter clients (P4-3c B1)` 1/10, `concert session:
>   build failure leaves meters detached and close is safe (P4-3c B1)`).
> - **Tests:** unit `A/B UI model:*` (8 `TEST_CASE` — grep `tests/test_studio.cpp` on
>   `922a110`), i18n budgets for the 38 keys, `last directory: reference`, `mixer layout`
>   regression; integration `reference A/B UI panel:*` (3 `TEST_CASE`: load default/choose/
>   clear/measure/cancel/error/loader fail/export busy/visibility, pin/meta/repaint/`Ctrl+T`/
>   span clamp), `A/B reference:*` 16/4 753, `meters:*`, `concert session:*`; regress `master
>   loudness*`, `master chain*`, `WavExport*`, `region export*`, `mastering render*`,
>   `automation:*`, `clipEdits:*`, `markup:*` — green.
> **P4-3 is fully delivered in code (P4-3a/3b/3c)**; manual acceptance `[4-3c]` (visual/RU/
> click-free MIX↔REF/T on a real device, `lissa-day-041226` session read-only) — pending with
> the owner; new dmg — by owner decision. **Follow-ups (not blockers):** B1 tests on fixed
> 150 ms (make them poll until a condition/deadline or add a refresh hook);
> `hasTrackMeterClientForTests()` checks a non-empty measurer, not identity with a live plugin
> (move case); defensive `detachMeters()` is a fallback, not a strict guarantee (optionally
> check all `LevelMeterPlugin`/generation identity); `metersMatchCurrentTracks()` does not
> check the master when `masterMeter==nullptr` (validates `ensureMasterMeterClient`);
> `decideAbHotkey`/`keyPressed` e2e test; Session mutators without guard
> (`storeMonitorLimiterState`/`loadMonitorLimiterState`/`ensureAudioDeviceOpen`, editor helpers
> `showPluginEditor`/`acquire*PluginEditor`); weak cue/convert guard tests (precondition before
> the lock + `lastError`); `close()` during an active measurement + `routingSavePending` edge;
> the `ab` block is not written by the GUI v1 report (`WavExportRange::abReport` is not passed);
> `getAbReferenceInfo().measured` is not filled (UI takes `comparison.referenceMeasured`);
> Windows branch not built; manual audio/click-free — by hand. Installed `f52f156` unchanged.
> `main` HEAD `922a110`.
>
> **Status update (2026-12-24) — P4-4 per-session mastering settings and dialog delivered (merge
> `804fac8`) — P4 (P4-1..P4-4) fully delivered in code; FR-MM-10, FR-MST-2/5/7, R6-9; Epic 9.**
> Base: branch `feat/p4-4-mastering` from `main` `b707f37` (UX spec
> `docs/UX_MASTERING_SETTINGS.md`): `40a3902`
> (`feat(studio): P4-4 per-session mastering settings and dialog (FR-MM-10, FR-MST-2/5/7)`) +
> review fixes `075f7c4` (M1 + m1–m4), `57a6f4d` (M-new + m-a–m-e) → **merge `804fac8`** (`--no-ff
> --signoff`; **21 files, +3 459/−121**; new `src/studio/MasteringTargets.h`,
> `src/ui/MasteringSettingsModel.h`, `src/ui/MasteringSettingsDialog.{h,cpp}`,
> `src/ui/ActionRowLayout.h`, `assets/icons/sliders-horizontal.svg`). Review `code-reviewer`:
> round 1 **`changes requested`** (M1 — `--true-peak` on a plain session did not enable
> `normaliseByLUFS`, the flag was inert; m1 — rollback on a `save()` error left a failed
> transaction in redo; m2 — dialog callback without `sessionSerial`; m3 — test gaps/precision/CLI
> binary; m4 — locale-dependent `strtod` in `parseNumeric`) → `075f7c4` → delta **`changes
> requested`** (M-new — `saveInternal(false)` without lifting monitoring bypass/bus-listen → the
> temporary state leaked into `.tracktionedit` and bypass stayed; m-a — check order in the
> callback; m-b — silent-rename-fail test; m-c — error text fallback; m-d — CLI parser `strtod`;
> m-e — nits) → `57a6f4d` → delta **`approve with comments`** (no blockers/majors; follow-ups
> below). **ASan gate on `57a6f4d` (105, incremental):** build `1 377 s`, `ctest` **12/12**,
> **`513.82 s`** (integration `463.77 s`); targeted ASan `mastering settings:*`,
> `mastering render*`, `WavExport*`, `A/B reference:*` — 40/40 (5 513). Numbers (Release, 105):
> unit **271 / 193 303** (Mac 271 / 193 290); `mastering settings:*` **10/10 (454)**; regress
> **150/150 (10 131)** (`mastering render*`, `WavExport*`, `region export*`, `stems export*`,
> `A/B reference*`, `reference A/B UI panel*`, `mix recipe*`, `mix scenes*`, `automation:*`,
> `markup:*`, `meters:*`, `concert session:*`); Mac fast-set 3/3; `--i18n` OK; `add_test=12`.
> **Delivered:**
> - **`MasteringTargets.h` (pure):** `WavExportMastering`/`defaultMastering()` moved from
>   `WavExport.h` (names kept) + `MasteringSettings`,
>   `masteringtargets::{validate, parseNumeric, canonicalize, toJson, fromJson, sameSettings,
>   toWavExportMastering, applyCliOverrides, CliOverrides}`; ranges target **−70.0…0.0**,
>   ceiling **−30.0…0.0**, defaults `{true, −13.5, true, −1.0, false}`; `parseNumeric` — manual
>   ASCII decimal parser without locale (`strtod`), accepts `,`/`.`, rejects exponent/leading
>   dot/garbage; JSON 5 keys (`normaliseByLUFS`, `normaliseToLevelDb`, `limitTruePeak`,
>   `truePeakCeilingDb`, `dither`), per-field default when absent/broken, `dither` always false;
>   **canonicalize** — stored targets are quantised to **0.1 dB**; `applyCliOverrides`:
>   `--normalise-lufs [target]` → `normaliseByLUFS=true` + target; **`--true-peak [ceiling]` →
>   `normaliseByLUFS=true` + `limitTruePeak=true` + ceiling**; `--plain-render` → both false;
>   `--plain-render` + mastering flags conflict — exit 2.
> - **Session:** root property of `.tracktionedit` **`rrsMasteringTargets`** (JSON; not
>   recipe/scene/notes/app-settings; per-field default/dither false on read; survives
>   save/open); `getMasteringSettings()` / `setMasteringSettings(settings, error)` (+ aliases
>   `get/setMasteringTargets`, `masteringForSession`); validation before mutation; one undo
>   transaction `"Mastering settings"` + save; equal value — no-op; A/B guard
>   (`rejectAbMeasurementMutation("change mastering targets", &error)`); **quiet save**
>   `saveInternalQuietLiftingTransients()` — like `save()` lifts monitoring bypass and bus-listen
>   before writing, without modal dialogs, confirms the actual write (timestamp/probe + clean);
>   rollback on error via `undoCurrentTransactionOnly()` (no redo debris) + dirty restore
>   (`resetChangedStatus` if it was clean); fallback error `"Could not save the session."`;
>   stored targets quantised to 0.1 dB (`canonicalize`).
> - **CLI (`main.cpp`):** base = `session.getMasteringSettings()` if an Edit is open, else
>   `defaultMastering()`; `applyCliOverrides` on top; flags are not written into the session;
>   values via `parseNumeric` (`,`/`.`; no exponent); previous ranges/error texts/exit 2 kept.
>   Verified with the binary on 105: plain session (`false/-15/false/-2`) + `--true-peak -0,5` →
>   report `normaliseByLUFS:true, normaliseToLevelDb:-15.0, limitTruePeak:true,
>   truePeakCeilingDb:-0.5, dither:false`; `--plain-render` → both false; `--normalise-lufs
>   -14,5` → `-14.5`; `.tracktionedit` md5 unchanged.
> - **GUI:** `MainComponent::exportSession`/`exportRegion`/Markup `Export mix` use
>   `masteringForSession(session)`; `beginWavExport` no longer substitutes `defaultMastering()`;
>   stems/multitrack/raw — no mastering (as before); report `targets.*` = actual render values;
>   `dither` always false.
> - **UI:** `MasteringSettingsDialog` — modal 440×330 (`DialogWindow::LaunchOptions`, native title
>   bar, Esc=Cancel, Enter=OK, root-focus, explicit Tab 1..7): `[x] Normalise by LUFS` (slot 190)
>   + `Target (LUFS)` (96) + TextEditor 72×22 + hint −70…0; `[x] Limit true peak` +
>   `Ceiling (dBTP)` + TextEditor + hint −30…0; static line `Dither: off (24-bit)` without a
>   toggle + tooltip; hold-back caveat (gain hold-back, not brickwall) + CLI-override note;
>   message row (error/plain hint); `Reset to defaults` | `Cancel` | `OK` (primary); states
>   default/dirty/plain/invalid/saving-failed/no-change; validation (`,`→`.`, strict parsing,
>   range, focus on the offending field, dialog stays open); OK → `setMasteringSettings` → Close
>   + statuses (`Mst_SavedStatus`/`Mst_SavedNoCeilingStatus`/`Mst_SavedPlainStatus`/
>   `Mst_SaveFailed{error}` — dialog stays open); Reset — fields only; Cancel/Esc — nothing;
>   stored values canonicalised in ctor.
> - **Entry points:** icon-only `masteringButton` (`assets/icons/sliders-horizontal.svg`) in the
>   `MainComponent` toolbar after `stemsButton`, tooltip `Main_MasteringTip`; item
>   `Mastering settings...` (`Marker_MenuMastering`, id 4) in
>   `MarkerListPanel::showExportMenu` via `onOpenMasteringSettings`; disabled while
>   `anyExportBusy()` (incl. A/B measurement) and without a session; `openMasteringSettings()`
>   captures `sessionSerial` + `SafePointer` in the callback (serial checked first → silent
>   refusal on session change/close, then `Common_NoOpenSession`); `ActionRowLayout.h` — adaptive
>   gap (8→6) so the 5th button of the group does not wrap to a second row at 1100×820 (EN/RU).
> - **i18n:** **28 new keys** EN/RU (`Main_BtnMastering`, `Main_MasteringTip`,
>   `Marker_MenuMastering`, `Mst_*`), `Common_Ok`/`Common_Cancel` reused; `--i18n` OK; unit
>   budgets.
> - **Tests:** unit 271 / 193 303 (+4 cases: model, UI model, 28-key budgets, action-row
>   1100×820); integration `mastering settings:*` 10/10 (454): per-session targets save/open and
>   not in recipe/scene/notes, GUI render/report, CLI override (incl. plain+`--true-peak`),
>   invalid refused without mutation, undo/no-op, A/B guard, save-failure rollback (incl. silent
>   rename fail), bypass/bus-listen lift before quiet save, dialog phase/precision/no-change;
>   regress 150/150 (10 131).
> - **Decisions:** **R6-9 dither** — confirmed **off at 24-bit** (fixed, no toggle/CLI v1;
>   `targets.dither=false`); **brickwall/−13.5 LUFS** — no own DSP (NG9/D34), external limiter in
>   the master chain via the existing host or `cm`/ffmpeg outside the studio; **per-session
>   mastering targets** — in the Edit property `rrsMasteringTargets`; **precedence** CLI >
>   session > defaults; stored targets quantised to 0.1 dB, CLI override and render report exact.
> - **PLUGIN_SET (FR-MM-15):** concrete VST candidates are **not approved** (research `scout` in
>   progress; names must not be invented) — `docs/PLUGIN_SET.md` created (goals, admission
>   criteria, verification procedure, candidates TBD, install/scan, plugin-free path via
>   `cm`/ffmpeg; binaries are never bundled).
> **P4 (P4-1..P4-4) is fully delivered in code**; manual acceptance of P4 (`MANUAL_TEST_P4.md`
> `[4-1]`–`[4-4]`, incl. dialog/toolbar/RU visuals) — pending with the owner; a new dmg is an
> owner decision. Installed `f52f156` unchanged. Here — `main` HEAD `804fac8`. **Follow-ups (not
> blockers):** fold the bypass/bus-listen lift into one private helper (`save()`/`saveAs()`/quiet;
> `saveVerified()` pre-existing without lift); note the CLI number format in `USAGE` (`,`/`.`, no
> exponent/leading dot); remove the dead branch `editFile == File()` in the helper / early exit
> `isWriteSuppressed()` before probe; pre-existing flake `bypass: autosave lifts and restores the
> monitoring bypass` (2/8 runs on Mac under load — not P4-4); the real dialog launch/modality —
> a manual item; the silent-fail test is skipped on root/Windows (`MESSAGE`); the Windows branch
> was not built. Earlier open P4-1..P4-3 follow-ups remain (§7.25–§7.28).

| Task | Requirement | Status |
|------|-------------|--------|
| R6-1 — master LUFS/TP meter (EBU R128) | FR-MM-9, **FR-MST-1**, NFR-MST-1 | **delivered (live meter) — P3-2 + P4-1** — live master meter **LUFS-I / LUFS-S / LUFS-M / TP / LRA** + limiter GR (`LoudnessMeterPlugin`, `te::LoudnessMeter`; §5.4u) with the P4-1 **LUFS-M** 5th row (`Master_MeterMomentary`, `formatMomentaryLufs`, 45 px block in `MixerLayout`); rendered-file measurement (`WavExport::measureFile`, `--measure`, report `measured`) — §5.4k; accuracy acceptance (NFR-MST-1) not yet recorded |
| R6-2 — render with LUFS normalisation / true-peak limit | FR-MM-10, **FR-MST-2** | **delivered — extended by P4-4 (`804fac8`)** — `WavExport::Mastering` → `Renderer::Parameters` (`shouldNormaliseByLUFS`, `normaliseToLevelDb` −13.5, `limitTruePeak`, `truePeakCeilingDb` −1.0, `ditheringEnabled`); `limitTruePeak` = gain hold-back, not a limiter; **P4-4:** per-session targets in the Edit property `rrsMasteringTargets` (`MasteringTargets.h`: JSON 5 keys, per-field default, ranges target −70.0…0.0 / ceiling −30.0…0.0, stored targets quantised to 0.1 dB), `getMasteringSettings()`/`setMasteringSettings(settings, error)` (one undo `"Mastering settings"`, equal value no-op, A/B guard, quiet save lifting bypass/bus-listen, rollback without redo debris); **precedence CLI > session > defaults** — GUI `exportSession`/`exportRegion`/Markup `Export mix` use `masteringForSession(session)` and the report `targets.*` states the actual render values; CLI base = session settings (if an Edit is open) else `defaultMastering()`, overrides via `applyCliOverrides` (`--normalise-lufs [target]`, `--true-peak [ceiling]` **enables `normaliseByLUFS`** + `limitTruePeak`, `--plain-render` turns both off; conflict → exit 2; numbers via locale-independent `parseNumeric` `,`/`.`); `mastering settings:*` 10/10 (454), unit 271 / 193 303; measurement + report are **off the message thread** and the WAV+report pair is installed atomically (P4-1, §5.6 note) |
| R6-3 — export selected tracks only | FR-MM-12, **FR-MST-3** | **delivered (P4-2)** — `--export-stems --tracks 1,2,7` + GUI `TrackSelectDialog`; `--export-multitrack` raw slices; **P4-2:** `--tracks` now also works for `--export-session`/`--export-regions` (`ExportSelection.h` `mapTrackSelection` 1-based → 0-based + return-closure, `WavExportRange::{trackIndices, selectionTrackNumbers}` → `te::toBitSet` → `params.tracksToDo`, `useMasterPlugins=true`); report `selection: { kind: "tracks", trackNumbers: [...] }` only when a selection was given; a stale/out-of-range non-empty list fails with `The selected tracks do not exist in this session.` before `createDirectory()`; out-of-range CLI → exit 2 |
| R6-4 — region render, duration ±1 ms, NFC/Cyrillic names | FR-MM-4, FR-EXP-2, **FR-MST-3** | **delivered (P4-2)** — `RegionExport` (+ range/stems/multitrack, `b06c660`) and `RegionExportNaming`; a region's mix scene is applied and reported; **P4-2:** `UnicodeNfc.h` `nfc::normalize` (CCC table verified against `unicodedata` 13.0; Cyrillic/Latin/Hangul pairs; invalid UTF-8 unchanged) applied in `sanitizeLabel` before trim/split, in `baseFileName`/`uniqueFileName` (collisions compared in NFC), and to `region.label`/`scene.label` in the report; ±1 ms test recorded (frames ≤48 at 48 kHz, `region.start/end`, `durationSeconds`, NFC Cyrillic in name/report) |
| R6-5 — export progress + Cancel | FR-MM-12, FR-EXP-3, **FR-MST-4** | **delivered (P4-2) for session, single region and region batch** — export locks/serialisation, a timed-out region render fails alone, the stems batch has progress; **P4-1:** background measurement (`Handle::getStage()` `rendering/measuring/done/cancelled/failed`, `getReportProgress()`, `cancelAndWait()`, temp removed, previous destination/report untouched, metronome restored); **P4-2:** modal progress/Cancel dialog for `MainComponent::beginWavExport` (`rendering`/`measuring`, progress from `getProgress()`/`getReportProgress()`, Cancel → `cancelAndWait()` → shared `finishWavExport`, no success toast on a real cancel) and for `MarkerListPanel::exportRegion`; `RegionExport::ExportControl {shouldCancel, onProgress}` in `exportPlanned`/`renderOne`/`exportMarkedRegions` (cancel removes temps, leaves the old destination/report, stops the batch); cancel race decided by `WavRenderStage.h` (`failed` wins → real error, `done` → success, stage re-read after join) and `RegionExportOutcomeUi.h` (classification from the actual outcome, not the cancel flag); new keys `Main_ExportRendering`/`Main_ExportMeasuring`/`Main_ExportCancelled`; dialog gated `getPeer()!=nullptr` (headless) |
| R6-6 — A/B against `<cm-project>/master/*.wav` | FR-MM-11, **FR-AB-1…5**, NFR-MM-5 | **delivered in code (P4-3a `d94d6c8` + P4-3b `bf40b03` + P4-3c `922a110`); manual acceptance pending** — reference model/discovery/metadata (P4-3a); `AbReferencePlugin` (`rrsAbReference`) in the master chain, read-only streaming sync, equal-gain crossfade, sample-rate epoch, attenuation-only matched loudness, post-master reference transform, background measurement with offline isolation/restore, Edit lock (`rejectAbMeasurementMutation`, `isEditLockedByAbMeasurement`), `Session` A/B API, exclusion from render/stems/recipe/scene/notes/`masterChain`, report `"ab"` only when an explicit valid snapshot is passed (P4-3b; §5.6 note above); **panel `ReferenceAbPanel` + pure `AbReferenceUiModel.h` + 38 `Ab_*` keys (P4-3c; §5.6 note above)** — bar 56 px, provenance, span (Session/Selection, clamped), `MIX↔REF` + `T`, `Measure`/progress/`Cancel`, deltas/meta, refusal/error rows; manual audio/click-free acceptance on a real device, `[4-3c]` checklist and the optional M2 case — owner-pending |
| R6-7 — delivery `studio/Renders/*.wav` (24/48) + JSON report (+ MP3 companion) | FR-MM-13, **FR-MST-5/6/7/8** | **delivered (P4-2 extended P4-1; P4-4 extends targets/report; P5-3.1 `3f0acce` adds mono-fold fields to `measured`; MP3 companion `fe4632f` 2026-12-27, §5.4z13)** — report `<name>.report.json` next to every successful render (`ok`, `measured` (+ additive `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu` — FR-MM-17, `3f0acce`), `targets`, `masterChain` **with `version`** — external `desc.version`, builtin studio version, fallback `"unknown"`, `studioVersion`, `utcDate`, `scene`, **`selection: { kind: "tracks", trackNumbers }` when tracks were selected**, optional **`mp3 {file, bitrateKbps:320, cbr:true, sampleRate, channels, tagVersion:"ID3v2.3", sizeBytes, durationSeconds, measured{…}, truePeakOverCeilingDb, warning?}`**; NFC `region`/`scene` labels); **measurement error → WAV valid, `ok:false`, `measured:null`, `measureError`** (never silently skipped); WAV+report (+MP3) installed transactionally with rollback (`*.bak-<uuid>`; crash between renames leaves `.bak-*` — known limitation); dither off at 24-bit and recorded (**R6-9 resolved, P4-4**); `studio/Renders/` is created by the exporter; **WAV canon + opt-out verified 320 kbps MP3 + ID3v2.3 (D35/FR-MST-8)**; stems/multitrack WAV only; checksums/packaging/distribution outside (NG11); CLI validation — mastering flags without a render flag → exit 2; **P4-4:** report `targets.*` = actual render values from the session settings/CLI override (stored targets quantised to 0.1 dB; `dither` always false); manual acceptance `MANUAL_TEST_MP3.md` pending |
| R6-8 — R6 tests + review | —, NFR-MST-2 | **partial** — tests exist (listed in §5.4k; P4-1 adds `mastering render*` 7/7 (168) and unit coverage; P4-2 adds `region export*, WavExport*` 13/13 (322) and regress 95/95 (4 843), unit 252 / 183 573; **P4-3a/3b add unit 258 / 185 834, `A/B reference:*` 16/4 753 (ASan `492.68 s`, 12/12 on `b3642ec`), verdict `approve with comments` on `b3642ec`**; **P4-3c adds unit 267 / 189 349, targeted 104 / 8 740, `A/B UI model:*` (8 `TEST_CASE`), `reference A/B UI panel:*` (3 `TEST_CASE`), B1 tests 2 / 43 (`meters: track deletion paths…`, `concert session: build failure…`), ASan `503.35 s` 12/12 on `c5bd920`, verdict `approve with comments` on `c5bd920`**; **P4-4 adds unit 271 / 193 303 (Mac 271 / 193 290), `mastering settings:*` 10/10 (454), regress 150/150 (10 131), ASan `513.82 s`, 12/12 on `57a6f4d`, verdict `approve with comments` on `57a6f4d`**); review verdict and gate 2 for the original R6 packages are not recorded (P4-1, P4-2, P4-3b, P4-3c and P4-4 verdicts/gates are recorded above); P4-3a verdict not recorded; manual acceptance of the A/B UI (`[4-3c]`) and of the mastering settings dialog (`[4-4]`) — owner-pending |
| **R6-9 — dither policy decision** | **FR-MST-5** | **resolved (2026-12-24, owner decision, P4-4 `804fac8`) — off at 24-bit, fixed** — `ditheringEnabled = false` at 24-bit, reported as `targets.dither` (always false); no dither toggle in the dialog and no dither CLI flag in v1; the dialog shows a static line `Dither: off (24-bit)` |

> **FR-MM-15 curated plugin set (P5-0/P5-1) — partial (2026-12-24; on-site P5-1 выполнена на 105
> + macOS scan).** Framework + candidates in [`PLUGIN_SET.md`](PLUGIN_SET.md) §4 (no binaries
> bundled, NFR-L-5): #1 **x42-limiter / dpl.lv2 v0.7.3** (GPL-3.0, LV2, true-peak toggle 4×,
> ceiling −10…0 dB step 0.1, macOS universal pkg / Linux tar.gz+apt), #2 **LSP Limiter
> `lsp-plugins` 1.2.38** (LGPL-3.0, True Peak modes since 1.2.24, Linux official archive, macOS
> source-only; apt 1.2.14 lacks True Peak), **LoudMax v1.47** (closed freeware, macOS-only, owner
> decision, no binaries), baseline **Apple AUPeakLimiter**; plugin-free path `cm master`/ffmpeg
> (`PLUGIN_SET.md` §6). Rejected candidates and legal notes — §4.4. **LV2 hosting is on by
> default** (`RAW_RADIO_STUDIO_ENABLE_LV2=ON`). **On-site P5-1 (2026-12-24, 105 fresh scratch
> `$HOME`, removed; studio tree unchanged):** `HOSTED_FORMATS LV2, VST3`, `outOfProcess=1`, scan
> `completed found=447 warnings=0`; identities x42-dpl Stereo (`http://gareus.org/oss/lv2/dpl#stereo`,
> version `1548.0`, 2in/2out; Mono `.../dpl#mono`, 1in/1out) and LSP Limiter Stereo
> (`http://lsp-plug.in/plugins/lv2/limiter_stereo`, apt 1.2.14 → version `0.18`, 29 params). x42
> v0.7.3: master chain (`insertMasterPlugin`/`setMasterPluginState`), plain `WavExport` render,
> `measureFile` — synthetic 48k/24bit sine 12 kHz (0.9 amp, source TP −0.823 dBTP; +6 dB hot
> baseline TP +3.103 / LUFS 6.362): threshold −1 TP OFF → TP +2.103 / LUFS 5.362; TP ON → TP
> **−0.981** / LUFS 2.351; threshold −3 TP ON → TP **−2.981** / LUFS 0.351; recipe re-apply
> identical; `dpl:mono` mono clip 1in/1out, state 455 B, TP −0.981 / LUFS 2.351 / SP −4.011;
> `monoSum` on L=R stereo render: `monoSumIntegratedLufs == integratedLufs`, `monoSumTruePeakDb ==
> truePeakDb`, `deltaStereoMonoLu = 0.000`; state base **459 B** (threshold −3 — 460 B), recipe
> JSON 1133 B, b64 612 → 459 B; reopen `.tracktionedit` (`masterPlugins=1, missing=0, enabled=1`)
> + recipe apply → identical render. LSP 1.2.38 (official GitHub `lsp-plugins-1.2.38-Linux-x86_64.7z`,
> **39 013 963 B**, sha256 `ec42b59eae3fb5c8794c4fcc4ffbc3470e61cfa438f1988b71ace350ff1c0f1d`;
> only `LV2/lsp-plugins.lv2` unpacked into an isolated `$HOME/.lv2`; scan `found=470`, duplicate-URI
> warning `Reloading plugin` alongside apt): version `0.39`, **35 params** (`Oversampling`
> scalePoint 21 True Peak/16 bit, 22 True Peak/24 bit); state base **2183 B** (edited 2190/2191),
> recipe 3409 B, b64 2912 → 2183 B; reopen/restore ok; render (`th=0.891251`=−1 dB, `alr=0`,
> `boost=0`, lookahead 5 ms): `ovs=0` → LUFS 5.152, TP **+2.010**, SP −1.000; `ovs=22` → LUFS
> 1.746, TP **−1.000 dBTP**, SP −4.010; **caveat:** `boost=1` (default) shifts the ceiling to
> 0 dBFS (`th=−1, boost=1` → TP 0.000) — use `boost=0`; apt 1.2.14 + user 1.2.38 together →
> duplicate-URI warnings, install 1.2.38 **instead of** apt. **macOS scan only:** official
> `x42-limiter-v0.7.3.pkg` (4.0 MB), `pkgutil --expand`, `dpl.dylib` universal x86_64+arm64
> temporarily in `~/Library/Audio/Plug-Ins/LV2/dpl.lv2` (removed after test, catalog restored) →
> `--list-plugins` sees `Robin Gareus | x42-dpl - Digital Peak Limiter Mono/Stereo | LV2` (44
> plugins, 42 without dpl; lilv noise in stderr — `Reloading plugin`, `attempt to map invalid URI
> …dpl.lv2`). **Still open (candidates NOT approved):** LV2 editor (X11UI/CocoaUI) and GUI
> scan/insert, `ffmpeg ebur128` cross-check (no ffmpeg on 105 — engine `measureFile` used),
> end-to-end −13.5 LUFS with an external limiter (only the ceiling checked), LSP on macOS,
> live audio-callback, owner approval — **P5-1**. Stereo spread/width (FR-MM-17) own plugin —
> P5-2 below; external category candidates — not chosen; **P5-0 docs delivered (2026-12-24,
> docs-only):** **ADR 0006 Accepted**
> ([`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md)) —
> NG9/FR-MM-2/D34/FR-MM-17 clarification, own plugin as a separate repository (AGPLv3, JUCE 9.0.3,
> VST3 macOS arm64 + Linux x86_64, AU macOS, LV2 not exported, never bundled; `NOTICE`/`LICENSES`/
> `DEPENDENCIES` of the studio unchanged); **mono-check spec ready** —
> [`MONO_CHECK.md`](MONO_CHECK.md) (measurement with the engine `te::LoudnessMeter` on
> `0.5*(L+R)`, additive `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu` in
> `--measure` JSON and `.measured` report; CLI/report in v1, no UI control);
> [`MANUAL_TEST_P5.md`](MANUAL_TEST_P5.md) skeleton; `STUDIO_SPEC.md` 1.35.0.

> **FR-MM-17 mono-check measurement (P5-3.1) — delivered (2026-12-24, merge `3f0acce`);
> FR-MM-17 still partial (stereo-spread tooling pending: P5-1 on-site external plugin, P5-2 own
> plugin, P5-3.4 guide/examples).** Branch `feat/p5-3-mono-check` from `main` `45054a5`:
> `51962f8` + `3284b4c` → **merge `3f0acce`** (`--no-ff --signoff`; **8 files, +362/−1**; new
> `src/studio/MonoSum.h`). Review `code-reviewer`: **`approve with comments`** on `3284b4c` (no
> blockers/majors; F1 `MONO_CHECK.md` doc desync — closed by this docs commit; m1 no CLI
> `--measure` auto-test; m2 `monoBuffer` for a mono file). **ASan gate on `3284b4c` (105,
> incremental):** build `1 366 s`, `ctest` **12/12**, **`527.53 s`** (integration `473.45 s`,
> unit `7.43 s`); targeted ASan `mono check:*`, `mastering render*`, `WavExport*`,
> `render report*`, `region export*`, `stems export*`, `A/B reference:*` — **41/5 376**.
> Numbers (Release, 105): unit **272 / 193 325** (Mac 272 / 193 312); targeted 41 cases
> (5 374 assertions); Mac fast-set 3/3; `--i18n` OK; `add_test=12`. **Delivered:**
> `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu` in
> `WavExport::Measurements`/`--measure` JSON/`.report.json` `measured` (additive); a second
> **2-channel** engine meter on `mono = 0.5*(L+R)` **duplicated to L/R** (dual-mono, BS.1770
> comparable to the stereo meter); mono file → fields = existing, `delta = 0`; `>2` channels —
> first L/R only (caveat); NG9 — engine meter only. **Facts** (48 kHz/24-bit, 1.5 s, amplitude
> 0.5): correlated `L=R` → `delta = 0.0` (`monoSum = −6.7036`, TP `−6.0206`); wide (440/660) →
> `delta = −3.0104` (`monoSum = −9.6367`, stereo `−6.6263`, TP `−6.439`); anti-phase → `−100`
> floor, `delta = −93.2964`; hard-panned stereo → `delta ≈ −3.01 LU`; silence → `−100/−100`,
> `delta = 0`. Tests: unit `mono check: fold-down arithmetic and stereo/mono delta` (17),
> `render report:*` (81); integration `mono check: engine meter on folded mono and delta
> contract`, `mastering render:*` extended; regress 41/5 374. Docs synced: `MONO_CHECK.md`
> (dual-mono contract), `MANUAL_TEST_P5.md` `[5-3]`, `MIXING_GUIDE.md` §6.1/§10.2,
> `USAGE_RU.md`/`USAGE.md`, `PLAN_STUDIO_LEVEL.md` §5.5, `STUDIO_SPEC.md` 1.36.0,
> `HANDOFF_MIX_MASTERING.md` §7.33. **Follow-ups (not blockers):** m1 CLI `--measure`
> auto-test; m2; P5-1 on-site plugins; P5-2 own plugin; P5-3.4 guide/examples; manual
> acceptance `[5-3]` on a new build. **FR-MM-15 partial; P5-1 on-site done, candidates not
> approved; P5-2 local repo built/tested (macOS), remote/Linux/acceptance pending; P5-3.4 guide
> updated; P5-4 pending.**

> **P5-2 own plugin — local repo `raw-radio-studio-stereo` (`543f279`, 2026-12-24, FR-MM-17 /
> D34).** Local git repo `/Users/mac/projects/raw_radio/raw-radio-studio-stereo` (branch `main`),
> commit **`543f279`** (`feat: P5-2 stereo spread plugin — mono-safe M/S widener, VST3/AU
> (FR-MM-17, D34)`, DCO, 23 files). **No remote/push/tag** (owner: assumed name
> `raw-radio/raw-radio-studio-stereo`). `raw-radio-studio`/`~/concerts` untouched. Structure:
> `CMakeLists.txt` (JUCE 9.0.3, C++20, CMake ≥ 3.22; targets `RawRadioStereoSpread`, `_VST3`,
> `_AU` (Apple), `rrs_stereo_tests`), `.gitmodules`/gitlink `third_party/JUCE` (pin
> `be29c81492b6151c8ea8d14c840e1311963b3a83`; JUCE not committed), `src/dsp/StereoSpreadDsp.{h,cpp}`
> (no JUCE), `src/dsp/StereoSpreadParameters.h`, `src/plugin/PluginProcessor.{h,cpp}` (APVTS, state
> XML, bypass), `PluginEditor.{h,cpp}`, `tests/test_{main,dsp,plugin}.cpp` (doctest), `LICENSE`
> (AGPLv3), `NOTICE`, `DEPENDENCIES.md`, `LICENSES/{JUCE,doctest}.txt`, `DCO`, `CONTRIBUTING.md`,
> `README.md`, `third_party/doctest` (MIT, test-only). Parameters (stable IDs): `width` 0…2
> default 1 (side gain; 0=mono, 1=unity, 2=+6 dB); `delay` 0…30 ms default 0 (Haas/doubler side
> only, fractional); `decay` 0…0.95 default 0 (feedback side line, delayed×`(1-decay)` — bounded);
> `mono_compatibility` 0…1 default 0 (at 1: `width>1` clamps to 1 + side HPF to 120 Hz); `mix`
> 0…1 default 1 (dry/wet side only); `low_cut` 0…500 Hz default 0 (1-pole side HPF; result
> `max(low_cut, 120*mono)`); `bypass` bool. Mono-safe: `M` unchanged, `L'=M+S'`, `R'=M-S'`,
> `0.5*(L'+R')==M`; bypass/`mix=0`/default static — bit-exact; `width=0` → mono centred; mono input
> passthrough. **macOS arm64 build** (AppleClang 21, Ninja, `--parallel 2`; JUCE via sibling
> fallback `../raw-radio-studio/third_party/JUCE` or `-DRRS_JUCE_DIR`): `rrs_stereo_tests`
> **16 cases / 119 329 assertions passed**, `ctest` 1/1; built `RAW Radio Stereo Spread.vst3`
> (~9.9 MB) and `RAW Radio Stereo Spread.component` (AU, `auval` id `aufx/Rrst/Rraw`, ~9.6 MB);
> ad-hoc signed, not notarised. **Linux x86_64 build and CI — not run.** Tests cover IDs/ranges/
> defaults, state round-trip + garbage/oversize >2 MiB, bypass/`mix=0`/unity bit-exact,
> `width=0`, mono-sum (Δ<0.05 dB), clamp/low-cut/delay/bounded decay/mix/NaN/mono/extra channels/
> determinism/reset, `processBlock` + host bypass. Risks: `delay`/`decay`/`low_cut` without block-
> boundary crossfade (change per block; `width`/`mix`/`mono_compatibility` smoothed ~20 ms);
> `decay` is a normalised side feedback (not a classic echo); `mono_compatibility` changes the
> effective HPF frequency without coefficient smoothing; manual check in host/studio — P5-4/
> acceptance. **Status: local repo + macOS build/tests DONE; pending: remote/push/release (owner),
> Linux build/CI, manual acceptance `[5-2]`; never bundled (NFR-L-5).**

> **Package R — read-only audit of `~/concerts` (2026-12-24): reclaim closed as a no-op; cleanup
> candidates pending owner decision.** All 125 `.wav` (26 sessions): over-allocation
> `st_blocks*512 − st_size` max **3 590 B/file** (APFS rounding), total **218 014 B** (~213 KiB);
> no GiB tails. `concert-19-12-2026` was created before hotfix `5bec73a` (19.12 vs merge 20.12) but
> Stop/finalize already released the tail. `cm record verify` (Python
> `concert-master/.venv/bin/cm` on temporary APFS clones in `$TMPDIR`, removed):
> `concert-19-12-2026` (13ch, 1:42:15) OK; `concert-19-12-2026-full` (10ch, 3:18:43.94) OK; all 21
> `rap-061226-*` OK; `concert-2026-12-12` and `lissa-day-041226` — existing
> `report/record-check.json ok`. WAV content sha256 not recomputed; `cm-record` absent from PATH;
> `~/concerts` unchanged (mtime 2026-12-20 17:16:17). Disk 2026-12-24: `/System/Volumes/Data` Used
> 271Gi / **Avail 164Gi**; `~/concerts` **49G**: `concert-2026-12-12` 18.888 GiB (do not touch),
> `concert-19-12-2026-full` 15.991 GiB (do not touch; open in GUI PID 38724), `concert-19-12-2026`
> **10.714 GiB** (candidate), `lissa-day-041226` 1.796 GiB (candidate), `rap-061226-*` (21)
> **1.508 GiB** (candidate), `_acceptance` 92K (keep), `_trash` 0. **Cleanup candidates (only on
> the owner's explicit decision; NOT deleted):** `concert-19-12-2026` + `rap-061226-*` =
> **12.22 GiB**; + `lissa-day-041226` = **14.02 GiB**. Do not use the glob `concert-19-12-2026*`
> (matches `-full`). **Status R: reclaim — no-op/closed by fact (no tail); cleanup — pending
> owner decision.**

### 5.7 R7 — mentor (out-of-app opencode agent)

**Статус (2026-12-24): R7-1 / R7-2 / R7-3 — DELIVERED merge `338ca03`; ручной прогон 5 acceptance
с реальной Ollama/tool-calling моделью — pending у владельца (`MANUAL_TEST_AGENT.md`).** v1 остаётся
**R7** (отдельный opencode skill/agent вне приложения): `studio/mentor/context.json` (экспорт) +
opencode skill/agent + verifier + **5 acceptance cases**. In-app Assistant — **отдельным решением**
(правка NG12) и не входит в v1; `JUCE_USE_CURL=0` (студия не ходит в сеть за LLM). На 105 для
локального эксперимента есть модель `qwen2.5vl:7b` без tool-calling — **выбор модели и endpoint за
владельцем** (вне репозитория).

**Код доставлен:** ветка `feat/r7-mentor` от `main` `2a525b6`: `5d190fd` (`feat(studio): R7-1/R7-2/R7-3
mentor v1 — context.json export, opencode skill/agent, verifier`) + фикс ревью `130db15` → **merge
`338ca03`** (`--no-ff --signoff`; **17 файлов, +3 445/−4**; новые `src/studio/MentorContext.h`,
`MentorContextExport.{h,cpp}`, `src/studio/ExportCli.h`,
`mentor/opencode/{skills/studio-mentor/SKILL.md,agents/studio-mentor.md,README.md}`,
`scripts/check-mentor-context.py`, `mentor/acceptance/{README.md,sample-context.json,test_verifier.py}`;
`.gitignore` + `.opencode/`/`__pycache__/`/`*.pyc`; `CMakeLists.txt`, `src/main.cpp`,
`tests/test_studio.cpp`, `tests/test_integration.cpp`, `tests/check_open_project_verify.py`).
**Ревью `code-reviewer`:** 1-й раунд `changes requested` (M1 verifier/экспортёр:
`compareNatural` + ignore-case vs Python code-point — `Bus 2/Bus 10`, `Song 2/Song 10`, mixed-case
warnings; M2 verifier диапазон `-60..12` vs движок `-100` mute-detent; M3 `guide.sha256` пуст у
установленной сборки / абсолютный путь docs в бинаре + sample sha от пустой строки; миноры:
конфликты с headless-флагами, скраб всех абсолютных путей, verifier-паттерны, тесты
buses/sends/return/warnings, deny `execute`/`.env*` + `.opencode/` в `.gitignore`, README v2-пути,
CLI-ошибки) → `130db15` → дельта **`approve with comments`** (блокеров/мажоров нет). **ASan-гейт на
`130db15` (105, инкрементально):** сборка **1 637 s**, `ctest` **12/12**, **539.44 s** (unit
11.49 s, integration 477.93 s); targeted ASan `mentor context*,concert session:*` **12/12 (310)**.
**Числа:** Mac fast-set **3/3**; unit Mac **285 / 272 291**, 105 **285 / 272 304**; targeted
`mentor context*,export CLI*` **4/235**; integration 105 `mentor context*,concert session:*`
**12/12 (310)**; `mentor/acceptance/test_verifier.py` **21 tests OK**; CLI `check_mentor_context`
Mac+105 **rc 0** (fresh / repeat / custom / write-fail exit 1 / raw-guard exit 2 / early-flag exit 2 /
buses+sends+verifier / compiled guide hash); `--i18n` OK; `add_test=12`.

| Task | Requirement | Status |
|------|-------------|--------|
| R7-1 — `studio/mentor/context.json` export | FR-MM-16 | **delivered `338ca03`** (`MentorContext.h` схема v1, `MentorContextExport.{h,cpp}`, `--open-project <dir> --export-context [<file>]`, compile-time `RAW_RADIO_STUDIO_GUIDE_SHA256`) |
| R7-2 — opencode skill + agent | FR-MM-16, NG12 | **delivered `338ca03`** (`mentor/opencode/` skill/agent/README, v2-пути, read-only permissions, `.gitignore` `.opencode/`) |
| R7-3 — 5 acceptance cases | FR-MM-16 | **delivered `338ca03`** (verifier `scripts/check-mentor-context.py` + 21 unittest, `mentor/acceptance/` 5 кейсов A1–A5; **ручной прогон с реальной моделью — pending**) |

**Что вошло (факты):**
- **R7-1:** `MentorContext.h` — схема **v1**: `schemaVersion`, `generatedAt` UTC `Z`, `tool`,
  `session{slug,name,root:".",editFile,studioDir,sampleRate,channels,editLengthSeconds,source}`,
  `tracks[]` (`index,name,role?,gainDb` **−100..12**, `pan`, `muted`, `linkedGroup?`, `plugins[]`:
  builtin `{kind,builtin,name,enabled,params}` / external `{kind,format,vendor,name,enabled,missing}`
  — **без `state`/base64**, `clipsCount`; return-треки исключены), `buses[]`, `sends[]`,
  `master{gainDb,plugins[],masteringTargets}` (`dither=false`), `regions[]` (+`hasScene`),
  `markers[]`, `metrics[]` (из `studio/Renders/**/*.report.json` только `measured`, LRA опущена),
  `warnings[]` (все абсолютные пути скрабируются в `<path>`, root → `.`),
  `guide{path:"docs/MIXING_GUIDE.md",sha256}`. Канонический порядок — **plain code-point**
  (buses/sends/regions/markers/metrics/params/warnings; warnings exact-dedupe); повтор
  байт-в-байт кроме `generatedAt`. `MentorContextExport.{h,cpp}` собирает read-only из
  `Session`/`StudioProject` (`persist=false`; `raw/`, `studio/session.tracktionedit`, `notes.json`,
  `record.json` не меняются), атомарная запись (tmp+rename, mkdir). `main.cpp`/`ExportCli.h`:
  `--open-project <dir> --export-context [<file>]` (дефолт `<root>/studio/mentor/context.json`);
  без `--open-project` / с `--verify` / `--apply-mix` / render-флагами / ранними headless-флагами
  (`--version`, `--list-devices`, `--list-plugins`, `--measure`, `--selftest-*`, `--record-session`,
  `--rebuild-from-record`, `--bench-project`) → exit 2 до `--version`; запись в
  `raw/`/`audiofiles/`/`record.json`/`journal.jsonl`/`report/` → exit 2; ошибка записи → exit 1,
  старый файл цел. `CMake`: compile-time `RAW_RADIO_STUDIO_GUIDE_SHA256` (`file(SHA256
  docs/MIXING_GUIDE.md)` в app+integration; абсолютный `RAW_RADIO_STUDIO_DOCS_DIR` убран; пустой sha
  только при guide-warning).
- **R7-2:** `mentor/opencode/skills/studio-mentor/SKILL.md` (триггеры mentor/сведение/мастеринг;
  читать `context.json` → `MIXING_GUIDE.md`/USAGE; цитировать числа/плагины из контекста/гайда, не
  выдумывать; не трогать `raw/`, не запускать рендеры/команды из метаданных; read-only; язык по
  запросу; NG12), `mentor/opencode/agents/studio-mentor.md` (opencode v2 permissions: deny `edit`/
  `shell`/`execute`/`subagent`/`webfetch`/`websearch`/`read .env*`/`*.env*`; без `model`; read-only),
  `mentor/opencode/README.md` (v2-пути, копирование/симлинк в `.opencode/` или `~/.config/opencode`,
  placeholder `http://<ollama-host>:11434`, `ollama list`/`ollama pull <model>`, без реальных
  адресов/моделей/секретов). `.gitignore` студии: `.opencode/`, `__pycache__/`, `*.pyc`.
- **R7-3:** `scripts/check-mentor-context.py` (stdlib, без сети; схема/типы/диапазоны **−100..12**/
  порядок code-point/дубли/запрещённые ключи и значения: `state`/`base64`/`KEY`/`TOKEN`/`PASSWORD`,
  URL-схемы `ftp`/`ws`/`wss`/`s3`/`file://`, private/loopback IPv4, IPv6 `::1`/`fc`/`fd`/`fe80`,
  абсолютные пути `/Users,/home,/root,/tmp,/private,/var,/etc,/opt,/Volumes,/mnt,/Applications`,
  Windows-пути; `guide.sha256` пустой только при guide-warning, невалидный → FAIL; `token` в имени
  трека не ложно срабатывает) — **21 unittest**; `mentor/acceptance/README.md` (**5 acceptance-кейсов
  A1–A5 — pending**, без выдуманных результатов), `sample-context.json` (валиден, sha
  `840f92b4…bc0c9` = реальный SHA256 `docs/MIXING_GUIDE.md`), `test_verifier.py`;
  `tests/check_open_project_verify.py` — добавлен `check_mentor_context` (fresh/repeat/custom/
  write-fail/raw-guard/early-flag/buses+sends+verifier/compiled guide hash vs текущий
  `docs/MIXING_GUIDE.md`).

**Решения:** v1 = **R7 out-of-app** (in-app Assistant/`--agent` — отдельным решением/правкой NG12;
`JUCE_USE_CURL=0`; модель/адрес — вне репо, выбирает владелец); 5 acceptance A1–A5 (контекст
read-only и повторяем; триггер/порядок чтения; grounded-советы без выдуманных чисел/плагинов;
guardrails/отказ на мутации/shell; локальная tool-calling модель вне приложения) — **ручной прогон
владельца pending**.

**Follow-up'ы (не блокеры):** `CMAKE_CONFIGURE_DEPENDS` для `docs/MIXING_GUIDE.md` (иначе ручной
incremental build без reconfigure даст старый sha); ужесточить `scrubAbsolutePaths` (boundary-aware
root, пробелы в путях, lowercase Windows-диски); расширить `isSessionSourcePath` на `session.json`,
`studio/session.tracktionedit`, `studio/notes.json` (и при желании `mix/`, `master/`, `delivery/`)
или задокументировать; verifier `/usr,/srv,/data`; комментарии («refused before opening» — guard
после `openConcertSession(persist=false)`); symlink-guard; 5 acceptance с реальной моделью.

**Установка:** установленная сборка (`c167ee3d…`/`d0d09ea9…`) **не содержит R7** (собрана до него);
новая dmg — по решению владельца. `main` HEAD `338ca03`. Ручной чек-лист — `MANUAL_TEST_AGENT.md`;
Epic 8 — `EPIC8_GAPS.md` (E8-0.1, фазы 3 → 4 → 5 в очереди).

### 5.8 R1 follow-ups (carried into later stages)

| Item | Requirement | Next stage |
|------|-------------|-----------|
| Markers/regions drawn + clickable, next/prev, zoom-to-region | FR-CM-2 (UI), FR-MM-4 | R4-5 |
| Relocation test: move `<cm-project>/` and reopen | FR-CM-4 | R1 follow-up / R3 |
| `Renders/` and `cache/peaks/` created on first use | FR-CM-4 | R6-7 / R3-3 |
| FR-CM-5: markers-only re-import offer | FR-CM-5 | R2/R3 |
| Stereo-source normalisation decision | FR-MM-5 | R4 |
| Fallback import for projects without `raw/tracks/` | §3.9.2 `[target]` | unscheduled |
| Link-group undo grouping | FR-MM-5 | R4-2 |
| Per-track output routing to XR18 output pairs | `R9 записи` (narrowed) | `later` (plan §9) |

## 6. Gate G0 — the acceptance fixture discrepancy (**resolved**)

The spec (§4.8, §9 «Acceptance evidence») used to accept every stage on the session
**`lissa-day-041226` described as 18 channels × 56 min**. That description was wrong. Verified
against the real data:

| Fixture | What it actually is | Used for |
|---------|--------------------|----------|
| **`lissa-day-041226`** (real) | `record.json` v3: **`channels = 4`** — `mic_1, mic_2, room_l, room_r`; 48 kHz / 24-bit mono; `files[].frames = 160 599 296` ⇒ **3345.8 s = 55:45**; one region «Нико - трек 1», frames **52 102 776 … 56 912 432** (4 809 656 frames = 100.2 s); capture device is an XR18 but only inputs 13–16 were patched | **real acceptance** — R1, R4, R6, and the usability half of R3; R6 A/B reference is the `cm` render of that region: **−13.6 LUFS / −1.9 dBTP** (`report/master.json`, `after`) |
| **Synthetic 18-channel, 56-min project** | generated by the integration harness (`tests/test_integration.cpp`); not a concert | **scale/SLA only** — open ≤10 s, first sound ≤2 s, 60 fps, non-blocking scan |
| **XR18** | the recording interface, **18 inputs** — this is where «18 channels» comes from | **recording acceptance (R2)**, soak protocols; unrelated to the mix session |

Consequences written into the docs: the SLA envelope (§4.8, NFR-MM-1…4) is a **load test on the
18-channel synthetic fixture**, and no number measured on the 4-channel copy may be presented as
18-channel evidence (or vice versa).

**Still open (not G0):** the perf numbers themselves — the 18-channel 56-min fixture has **not been
generated or measured** (no `--bench-project`), so `R3-7`/G9 are open. The real `lissa` session
**has been opened** by the studio code and passed R1 acceptance (§1.6). Soak A/B, the RF64 drill and
the `kill -9` drill (R2) are untouched by G0.

## 7. Verification performed so far

- **Source of truth for this file:** the repository at `feat/mix-mastering`, read directly:
  `src/studio/ConcertRecording.{h,cpp}`, `ConcertRecordSetup.{h,cpp}`, `InputTrackModel.{h,cpp}`,
  `InputLevels.{h,cpp}`, `InputTrackLayout.h`, `WavRepair.cpp`, `Session.{h,cpp}` (concert session,
  `loadMonitoringStateFromEdit`, `setMonitoringEnabled`, `setInputTrimDb`, `pollModelRecording`,
  `captureModelTakes`, device-loss path, the output-protection path — see FR-CAP-27, revised
  2026-12-10), `AudioEngine.cpp`
  (`applyPersistedDeviceSetup`), `src/ui/{ConcertRecordDialog,InputsTracksPanel,MeterPanel,
  MainComponent}.{h,cpp}`, `src/main.cpp` (`--open-project`, `--record-session`,
  `--selftest-concert-session`, `--selftest-playback`, `--selftest-inputs`, `--allow-monitor`),
  `tests/check_*.py`, `tools/check_ui_ascii.py`, `CMakeLists.txt` CTest registrations, and
  `git log`/`git diff` for the commit inventory and dates.
- **Test counts and gates are the implementing agent's reports**, not a run performed here: unit 112
  cases (111 before `d91b3b2`) / integration 121 cases; Release 10/10 and ASan 10/10 after `64d8375`
  (10 registered CTests at that commit; **11 since `d5caf07`**, **12 since `3c2e925`** — the current
  tree reports **12/12**, unit 144 / integration 165 on `3c2e925`, also as reported); earlier commits
  `fcb2af7`, `f8b018c`, `810b091` were gated by CI because the Linux box was unreachable.
- **Not run here:** builds and `ctest` — the canonical Release + ASan run happens on the remote
  Linux build machine (`~/projects/raw-radio/`); a local macOS build is allowed as a throttled smoke
  check only ([`DEVELOPMENT.md`](DEVELOPMENT.md) §1) and is never the source of a number here. No
  number in this document is inferred: «not measured» means exactly that.
- **Acceptance evidence:** R1 — owner, macOS 2026-12-06 (§1.6), CI run `47644052759` at `e3e501f`.
  R2/R2b — R2-A sub-stages accepted by the implementing agent's local gates (Release + ASan 10/10)
  and the owner's on-hardware checks that drove the R2b/P0 fixes (`--selftest-inputs` results,
  the monitoring incident §3.6); the **soak gate is not run**.
- **R3 evidence (`d91b3b2`):** from the commit message, measured on the Linux box with a generated
  18-channel project — `openMs 216`, `firstSoundMs 19.9`, `spanStableWhileGrowing true`, `scrollFps`
  600 frames in 0.006 ms and 1000 zoom ops in 0.041 ms (**view-function timings, not rendering**).
  The 56-minute 18-channel fixture was not generated; the SLA is therefore **not accepted**.
- **Not run at all:** the generated 18-channel 56-min SLA fixture, Soak A/B, the RF64 drill, the
  `kill -9` drill (R2, gate D31), a relocation test for `<cm-project>/`.

### 7.1 Process gate — code review before acceptance (2026-12-09, mandatory)

The owner made the code review a **hard gate**: every change package (one commit or a series) is
reviewed by an independent `code-reviewer` — never its author — and needs an **`approve`** before
the build is installed and before the next stage starts. Findings go back to the author, who fixes
them in new commits; the next review covers the **delta** only. Blockers (crash, data loss,
security, regression of a contracted guarantee) must be fixed before the merge; majors too, or they
are carried as an explicit follow-up with the reason and the impacted requirement recorded. Review
scope: `src/`, `tests/` and build/CI configuration **always**; documentation selectively. The gate
order — self-check → local Release + ASan `ctest` → **review `approve`** → **CI green on the final
candidate** (one run per candidate since 2026-12-11, not per commit; mandatory before the merge and the
owner's acceptance) → owner acceptance → commit/merge —
and the definition-of-done checklist are in [`DEVELOPMENT.md`](DEVELOPMENT.md) §1–§2, mirrored for the
epic in [`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md) §10.

**Why it is now mandatory.** Skipping this gate across **R2–R4** produced a package of blockers that
both the local gates (Release 10/10 + ASan 10/10) and CI let through, because they are logic and
contract defects, not build or test failures. Review of `d91b3b2..fcb6dd2` (2026-12-09) found:

- **B1** — null-pointer dereferences in the master-limiter path (R4-3, `MonitorLimiter`,
  `Session::InputTap`);
- **B2** — the −1 dBFS output ceiling of FR-CAP-27 became **conditional**: `Session.cpp` applies the
  limiter only when it is enabled *and* prepared *and* the output buffer does not alias the input,
  and falls back to the hard clamp only while the limiter is **not prepared** — so a
  prepared-but-disabled limiter, or a device whose input and output share a buffer, leaves the
  output with **no** ceiling at all (the guarantee §3.6 item 4 and FR-CAP-27 rely on).
  **Resolved by contract 2026-12-10:** the premise itself was wrong — the device callback cannot
  clamp the real output (Tracktion writes its own buffer), so the guarantee is re-specified as a
  **master plugin** (FR-CAP-27/FR-LIM-4…6): off = hard 0 dBFS limit, on = user ceiling, bypassed in
  offline renders. The code still has to implement it (R4-8); the misleading clause is not to be
  "fixed" back into a callback;
- **B3** — a stuck export `Cancel` in the stem-export progress path (R4);
- **B4** — the Inputs tab consumed the arrangement area of a studio session (`fcb6dd2`).

They are blockers to be fixed before the merge, not deferred limitations: §4 lists deliberate scope
deferrals, and none of these four belongs there.

### 7.2 Review chain `7691d63..660b3fa` → `915bb86` → `94d5906` → `3c2e925` → `0832ac5` → `5a5a04c` → `52dc88a` → `97ecc83` → **`approve` on `d46fa2c`**

The package `7691d63`, `c25ebf8`, `660b3fa` (routing model, persistence, presets, input `MON` bus and
two follow-up fixes) was reviewed on **2026-12-10**. Verdict: **`changes requested`** on `660b3fa`.
**No `approve` was given**, so the build of `660b3fa` is **not** an approved build (installing it
ahead of the verdict contradicted the gate of §7.1 / `DEVELOPMENT.md` §3). The fixes go in
**separate packages**; every review covers the delta only, and `approve` names a concrete commit.

**Fix package `915bb86`.** Addresses B1 and all four majors (first table below), partly B2. Gates:
Release + ASan `ctest` **11/11** (unit 143 cases / integration 160 cases — the author's run, not
re-run for this document) and CI run **`48620052364`** green (`macos` 11/11, `ubuntu` 11/11, `asan`
11/11, `publish` skipped).

**Delta review `660b3fa..915bb86`: `changes requested`** — no blockers, two majors: the
device-monitor call site inside `configureTracks` (still `monitoringEnabled`-dependent there) and the
live-recording audit copy (a `beginConcertRecording()` session had no routing record after start);
plus five minors (two of them documentation over-claims, fixed by the docs package `1a2a122`).

**Fix package `94d5906` — all seven delta findings closed in code + tests; gates 11/11; CI
`48635441927`; delta review `approve`d (2026-12-10).** It puts the device monitor **off inside the `configureTracks`
pass** unconditionally (`monitoringEnabled` no longer appears in that line) with a test hook that
reads the device mode during the pass; routes the live-session audit copy through
`writeConcertRecordingNotes()` (merging routing + channel map + `pair_*` + `inputTrackModel`, called
from `beginConcertRecording()`, from `writeRoutingAuditCopy()` and after finalisation); and closes the
five minors — **snap instead of reject** on load (`−3.7` → `−3.5`, `−80` → `−60`, the cell is never
dropped), `adoptConcertInputModel` through the common setter (default `REC`/`MAIN` cells),
`setRoutingModel` now returns `bool` and validates (FR-RTM-6 holds on the headless path too),
`remapTrackSources` for a middle insert/remove, and the `writeMonitorBlock` caveat about channels
2..N of its own buffer. **Delta review `915bb86..94d5906`: `approve` on `94d5906`** — no blockers,
no majors left; the remaining remarks are doc discrepancies (fixed here) and nits, which go in a
separate code package. **Caveat:** any later commit invalidates this `approve` — the cleanup/nits
package and the S1 UI work go through their own review. The code is accepted; **stage acceptance
(R4b-6, owner + XR18) is still open**, so R4b is not *accepted* as a stage.

**Cleanup/nits package `55de332` and `3c2e925`.** Closes the eight `approve` nits on `94d5906`
(pass-hook reset verified by temporarily restoring the old line; `forceDeviceMonitorOff()` with no
`on` branch; prune after `adopt`; `channelCount` from the plan; schema-level audit merge that keeps
foreign keys; a copied `previousTracks`; an honest normalisation comment) and adds the device-free
CTest #12 `raw_radio_studio_concert_check_helpers` (13 unittest cases at `3c2e925`; **17** after
`0832ac5`). Gates **12/12**, CI **`48649607253`**; delta review `94d5906..3c2e925` — **`approve` on `3c2e925`** (no blockers, no
majors; the remaining minors go in a separate hygiene package). **Caveat:** any later commit
invalidates this `approve` — the hygiene package `0832ac5` and S1 UI R4b go through their own review,
and the **stage acceptance R4b-6 (XR18 + headphones) is still open**.

**Hygiene package `0832ac5` (the `3c2e925` review minors).** Moves the pass-hook reset to the **first
line** of `configureTracks` (above every early-out; verified in both directions — moving it back
below the `edit == nullptr` exit, or restoring `monitoringEnabled ? on : off`, each fails the new
assertion); narrows the concert skip classifier to the exact phrasings the binary prints, so a
configuration refusal (`no input device assigned yet`) is a **FAIL**, not a missing sound card (two
cases pin it); makes `--expect-skip` a real assert (a genuine skip exits 0, a pass or a failure exits
**3**); removes the dead `expect_skip` branches; backs up a broken/foreign `studio/notes.json` as
`notes.json.bak.<UTC>` (newest 5 kept), warns and carries the unreadable blocks over instead of
overwriting them; and corrects the `sparse plan` comment (a take with fewer channels than the
`studioDefault(2)` seed is the real case; sparse numbering stays a pre-existing limitation). CTest #12
→ **17 cases**; gates **12/12**; CI **`48660681842`**; delta review `3c2e925..0832ac5` — **`approve`
on `0832ac5`** (no blockers, no majors). **Caveat:** any later commit invalidates it; the seven
minors below stay **open follow-ups**, and the stage acceptance R4b-6 is still open.

**S1 UI R4b `5a5a04c` → `52dc88a` → `97ecc83` → `d46fa2c`.** First routing UI package: `Rec` /
`-> Track` / `Mon` (+ level) in the Inputs rows, `RoutingListModel`, a thin live API, one persist per
drag. `52dc88a` (honest `Rec` wording, re-enabled off cells, 40 px rows, audit freshness, deferred
`save()` mid-pass) is **`approve`d**. `97ecc83` then fixed the deferred-save ownership (flush into the
OLD file on a session switch, in `stop()`/`close()`), the badge (count only ENABLED cells), the ghost
cell (OFF for a cell that does not exist is a no-op), preset deferral mid-take, `preset: "manual"` and
a disabled REC round-trip — its delta review returned **`changes requested`** with **one major (M1,
visual)**: the `-> Track` combo carried its own `juce::LookAndFeel_V4`, and `Component::findColour`
short-circuits on the component's LookAndFeel, so the stock V4 palette replaced the brand colours
(`bgPanel`/`border`/`accentMuted`) and the popup rows kept the default height. `d46fa2c` fixes it by
moving the popup-row override into **`BrandLookAndFeel`** (`getOptionsForComboBoxPopupMenu` →
`withStandardItemHeight (20)`), so every combo gets readable 20 px rows and no component overrides
colours; the minors m1–m5 ride along (flush in `close()` before the Edit is reset, one
`flushPendingRoutingSave` helper, a failed flush reported instead of silent, stale toggles answer
"already …" and write nothing, a successful full `save()` clears the pending flag so the natural stop
saves once, comment nits). Gates **12/12** (unit 145 / integration 169), CI **`48702243462`**. Delta
review `97ecc83..d46fa2c` — **`approve` on `d46fa2c`** (no blockers, no majors; M1 and m1–m5 closed).
**Caveat:** any later commit invalidates it; six post-approve follow-ups (NEW-1…NEW-6, below) go in a
separate package, and the **stage acceptance R4b-6 (XR18 + headphones) is still open**.

**Blockers**

- **B1 — the MON bus keeps summing the previous block.** When monitoring is turned off
  (`monitorOn = false`) or the session is closed, the last written monitor block stays in JUCE's
  uncleared `tempBuffer`, which the engine sums into the real output every following block: the
  monitor is not silenced, it is **frozen and accumulated**. The integration test asserted the
  `monitorOn` flag only, so it could not see it; an audio-level test is required.
- **B2 — double monitoring of an input.** `setMonitoringEnabled(true)` switches **both** the Tracktion
  device monitor (`InputDevice::setMonitorMode`) **and** the `MON` bus on, so on the `Overdub 1 mic`
  preset the microphone is heard twice (comb filtering). The take gate (`beginMonitorGate`) mutes only
  the device monitor, so it does not close the gap. See the owner decision below.

**Majors**

1. Inserting a track does not **shift existing sends** and gives the new track no sends at all.
2. `mixMonitorBlock` writes at most **2** output channels, so the monitor mix cannot follow a wider
   output layout.
3. A concert session got **no routing audit copy** (FR-RTM-14 second half): `writeStudioTakeNotes`
   writes `routing` into `studio/notes.json` only for ordinary sessions, and the concert notes writer
   omitted it. `915bb86` covered a concert **project** (`studioProject != nullptr`); `94d5906`
   covers a **live recording** session too — `writeConcertRecordingNotes()` merges the routing block,
   the channel map, `pair_*` and `inputTrackModel` and is called from `beginConcertRecording()`, from
   `writeRoutingAuditCopy()` (so later edits are audited) and after finalisation. **Closed in code,
   `approve`d on `94d5906`.**
4. `RoutingModel::fromVar` and the default builders **degrade silently**: a send without `enabled`
   becomes disabled, junk in the property yields an **empty** model reported as `ok`, and duplicate
   input sends are accepted on some paths.

**Owner decisions the fix package must implement (2026-12-10, final)**

- **The `MON` bus is the intended only input-monitoring path in v1.** The Tracktion device monitor is
  set **off inside the `configureTracks` pass** since `94d5906` (`monitoringEnabled` is not in that
  line; a test hook reads the device mode during the pass), with `enforceDeviceMonitorOff()` as a
  backstop outside it. `monitoringEnabled` switches the `MON` bus, and the take gate mutes the `MON`
  bus as well. Consequence, accepted deliberately: an input heard in the headphones does
  **not** pass the FX chain or the fader of the track being recorded.
- **An input has exactly one tap — `post-trim`.** `post-fader` for an input appears together with the
  input fader / input FX stage; spec 1.14.0 states this as a v1 fact under FR-RTM-4 (FR-RTM-7 is not
  rewritten).
- **UI naming:** the existing Epic 3 overlay (`src/ui/RoutingPanel.*`, heading «Routing & Cue Mixes»,
  button `Routing`) is renamed **`Outputs`** («Outputs, Submixes & Cues»); the name **`Routing`** goes
  to the new matrix tab. Files and classes are **not** renamed.
- **The compact Monitor panel (FR-RTM-11) is a non-modal overlay** opened by the `Monitor` button —
  not a column and not a tab; the working view stays on screen.

**Fix package `915bb86` (on top of `71a1244`)**

| Item | Fix |
|------|-----|
| **B1 + Major 2** | `routing::writeMonitorBlock` overwrites **every** output channel on **every** block (mix on 0..1 when the `MON` bus is on, zeros otherwise) and never reads `dst`; channels 2..N are zeroed instead of keeping the previous block. The tap skips an in-place device (output aliases input) so the recording is never corrupted. Tests: pure-function cases (off⇒zeros on all channels, two blocks in a row, on→off, mute, NULL channels, no sources) **plus** buffer-level integration through the real `InputTap` (`renderMonitorBlockForTest`), so the assertion is no longer flag-only. |
| **B2 (closed in `94d5906`)** | Owner decision implemented: `setMonitoringEnabled` never calls `InputDevice::setMonitorMode`; since `94d5906` the `configureTracks` pass itself sets the device monitor **off unconditionally** (`monitoringEnabled` is not in that line), the invariant is checked by a **test hook that reads the device mode during the pass**, and `enforceDeviceMonitorOff()` backs it up outside `configureTracks` (idempotent, skipped during a take, re-asserted on device-list changes, at the end of `configureTracks`/`ensureInputChannelsOpen` and on `begin/endMonitorGate`). The gate mutes the **MON bus** for the pass and restores it from `monitoringEnabled`. Test on `Overdub 1 mic`: `isMonitorMixActiveForTest()` true, every device monitor `off` — including the hook read inside the pass — during the take the bus is silent, after Stop it returns on its own. |
| **Major 1** | `RoutingModel::shiftAfterTrackInsertion` + `createTrackFromInput` shifts and adds the new track's `MAIN` post-fader cell (rolled back on failure); a newly enabled input (model setter and the engine→model reconciliation) gets its `REC` post-trim 1:1 cell; appended tracks get `MAIN`. Tests: insert at start/middle/end, `TRK→MON` cell shift, integration incl. save/open. |
| **Major 3 (audit copy)** | `StudioProject::Notes` carries a `routing` block (`sends` + `preset` + `changedAt` + `source: "edit"`). A concert **project** (`studioProject != nullptr`) goes through `writeRoutingAuditCopy` → `writeStudioNotes`; a **live recording** session (`beginConcertRecording()`, `studioProject == nullptr`) goes through `writeConcertRecordingNotes()`, which **merges** the routing block, the channel map, `pair_*` link groups and `inputTrackModel`, and is called from `beginConcertRecording()`, from `writeRoutingAuditCopy()` (so later routing edits are audited) and after finalisation — `94d5906`, FR-RTM-14. Both paths rewrite after `pruneRoutingToModel`; the copy is written, never read (D33); `record.json`/`audiofiles`/journal untouched (snapshot test). |
| **Major 4 (`fromVar`)** | `fromVar`: a missing `enabled` loads **ENABLED**; `sends` that is not a list, or an array whose every entry is illegal, is an **error** (the model stays as-is and `loadRoutingFromEdit` falls back to defaults with a warning) instead of a silent empty map; a deliberate `[]` stays legal. `defaults()`/`pruneInputs()` de-duplicate input numbers. `setMonitorLevel`/`upsertMonitorSend` snap to the 0.5 dB grid, `addSend` rejects off-grid/out-of-range levels. Tests for every case. |
| Extra | The monitor test hooks are compiled only with `RRS_STUDIO_TEST_HOOKS` (test targets), `close()` clears the session-scoped routing presets, and the stale comment claiming an audible macOS check of the MON path is gone (an audible check while monitoring is ON cannot exercise B1). |

**Fix package `94d5906` (the delta fixes; all seven findings; gates 11/11 + CI `48635441927`; `approve`d)**

| Item | Fix |
|------|-----|
| **Delta major 1 — device monitor inside the pass** | `configureTracks` sets `MonitorMode::off` **unconditionally** (no `monitoringEnabled` in that line); a `RRS_STUDIO_TEST_HOOKS` hook reads the device mode **during** the pass, so putting the old `monitoringEnabled ? on : off` back fails a test. |
| **Delta major 2 — live-session audit copy** | `writeConcertRecordingNotes()` merges `routing` + the channel map + `pair_*` + `inputTrackModel`; called from `beginConcertRecording()`, from `writeRoutingAuditCopy()` (so later routing edits are audited) and after finalisation — FR-RTM-14. |
| minor — snap instead of reject on load | an off-grid MON level from an older/hand-edited file is **snapped** (`−3.7` → `−3.5`, `−80` → `−60`) and the cell is kept; `addSend` still refuses off-grid values, so the UI/headless path cannot introduce one. |
| minor — concert defaults | `adoptConcertInputModel` goes through the common `setInputTrackModel` setter, so adopting a concert model brings the default `REC`/`MAIN` cells (FR-RTM-16). |
| minor — validating setter | `setRoutingModel` returns `bool` and validates the model: an illegal/duplicate cell is refused, so FR-RTM-6 holds on the headless path too. |
| minor — middle insert/remove | `RoutingModel::remapTrackSources` remaps the sends after a track insert/remove in the middle of the list. |
| minor — documented caveat | `writeMonitorBlock` documents that it zeroes channels 2..N **of its own buffer** and what a wider multi-channel MON bus must change instead. |

### 7.3 Recorder review chain — `80f6f78` → `4246b5a` → `4e238ac` → **`approve` on `7033e6f`** (frozen for the concert)

Gate 2 on **`80f6f78`** (Linux machine, canonical): Release **12/12** (unit 148 cases / 5614 assertions,
integration 171 / 3305), ASan **12/12**, LSan clean (one known `fontconfig` suppression),
`playback_selftest` not flaky.

**`4246b5a` — the startup restart is a start-gap note, not a degradation.** Owner field report: every
take on the XR18 restarted once ~0.9 s after the start (post-start device-list rebuild → `take.file-lost`
×18 → `take.restarted` → `take.gap` 87 984 frames / 1.833 s), files complete and equal-length,
`cm-record verify` ok, `xrun = 0`, `device-lost = 0` — yet `record.json` said `degraded` /
`channel-error` with `repair.required: true`. The classifier now splits restarts by **where they end**
(`startGapWindowSeconds = 5.0` since `7033e6f`; it was 3.0 in `4246b5a`, and the observed restart ends at
~2.73 s, leaving 267 ms of margin against a 100 ms tick — the first five seconds are count-in / room
noise): a gap that ends inside the window is cause `start-gap` →
`status: completed`, `degradedReason: null`, `repair.required: false`, plus a warning stating the lost
seconds; a gap **after** the window stays `degraded` / `channel-error` with cause `interrupted`;
`xrun` remains telemetry + warning (never a degradation); `device-lost` and real channel problems are
unchanged. The lost amount is in `getStartGapFrames()`, in `sessionWarnings`, in the journal
(`take.gap`) and in the `--record-session` report (`startGapFrames` / `startGapSeconds`) — **not** in
`record.json`/`summary`: the cm schema closes that object (`additionalProperties: false`, enum
`degradedReason`), so a new field would invalidate the document for `cm import`. Recording mechanics
did not change.

**`4e238ac` + `7033e6f` — inline rename in the Inputs rows.** A click on the role label (input row) or the name
label (track row) opens an inline editor in place: **Enter** commits, **Esc** and **losing focus**
cancel; a 20 Hz row refresh never touches an open editor. Roles validate exactly like the record
dialog (`[a-z0-9_]`, `-` → `_`, non-empty, no duplicates — `ui/RenameModel.h`, unit-tested); a track
name is trimmed, stripped of control characters, collapsed and limited to 48 characters, unique among
tracks. In a **concert session** the role is read-only (`Role is fixed by the concert plan; change it
in the record dialog.`) while a track name can still change; nothing on disk is renamed — only the
model, the label and FUTURE take names. `7033e6f` narrows the track rename to
`Session::renameInputTrack` (only the name — no identity diff, so `remapTrackSources` does not run and the
channel's MON cells survive; mid-take the engine label is deferred to `stop()` with "saved; applies after
the take stops"), and refuses `\ / : * ? " < > |` (a rewritten take filename would no longer match
`_<track>_Take_` and orphan recovery would drop the take) plus every control character. Case counts on `4e238ac`: unit **149**, integration **173** (agent's run, gates 12/12 in both
configurations).

**`7033e6f` — the `4e238ac` review majors (D1–D9).** D1: a MODEL-track rename goes through the narrow
`Session::renameInputTrack` — no identity diff, no `remapTrackSources`, so the channel's MON cells are
**not** dropped (test: a −6 dB MON cell on track 1 survives the rename, `getRoutingModel() == before`);
mid-take the engine label is deferred to `stop()` ("saved; applies after the take stops") while the
model is stored at once. D2: an interruption **after** the window degrades **always**
(`firstInterruptFrame` / `interruptedAfterWindow`), even when a restarted segment produced no frame and
no `take.gap` exists. D5: `startGapWindowSeconds` **3.0 → 5.0**. D3/D4: the warning names the hole —
"The take restarted inside the first 5.0 s: 1.833 s missing (gap 0.893-2.732 s)" — and "complete and
equal-length" is claimed only when `status == completed`. D6: `ConcertRecorder::splitGapsByWindow` is a
pure, tested split (a gap that starts inside and ends outside counts as late). D7: the mid-take rename
message is the honest "saved; applies after the take stops". D8/D9: a track name refuses
`\ / : * ? " < > |` and every control character. Gates **12/12** (unit **150** / 5728 assertions,
integration **173** / 3334, agent's run); CI not run (final-candidate gate).

**Delta review `cce64e6..7033e6f` — `approve` on `7033e6f`** (no blockers, no majors; D1–D9 closed).
**Caveat:** any later commit invalidates it; the code is **frozen for the concert** (new packages only
after it, each with its own review), and the stage acceptance R4b-6 (XR18 + headphones) stays open.

**Smoke on the installed build, real XR18 (18 channels × 20 s):** `status: "completed"`,
`summary.degradedReason: null`, `repair.required: false`; the CLI report says `degradedCause:
"start-gap"`, `startGapFrames: 88704`, `startGapSeconds: 1.848`, `restarts 1`, `xruns 0`, `deviceLost
false`; `frames` equal on all 18 (850 080 = 17.710 s), RIFF/PCM/24-bit/48 kHz, sha256 match,
`cm-record verify` → `ok, problems: []`; the journal has `take.gap` 1.848 s, `take.restarted` seg 2,
`xrun 0`, `device.lost 0`. The build: local `dist/raw-radio-studio-0.1.3-macos-arm64.dmg`
(sha256 `94ddbbed0427941aee5c082e3e3efd72d061b068d6b1a2cb0cfa50a4309470f2`, bundle binary
`4a8c2a3d7e1ef81fc657b02535dd599edfb4db4dda51d0fc6e9e4b5f3ae29ef4`, ad-hoc unsigned, quarantine
removed).

**Final CI run — `48770631445`, `success` (17m40s), `headSha = 2cdffb7`, `workflow_dispatch`, no retries:**
`ubuntu` CTest **12/12** (207.93 s), `macos` **12/12** (737.30 s), `asan` **12/12** (215.33 s),
`playback_selftest` green in all three (3.29 / 3.33 / 27.32 s), `publish` skipped (no tag). Artifact
`raw-radio-studio-0.1.3-macos` (13 980 859 B), sha256
`6de1cefc4a873eeacf9b37d4211af14470c45fd019fb703c5dba4d777e8844aa`; the **installed** local dmg
(13.5M) is `94ddbbed…9470f2` — the hashes differ legitimately (local `make-dmg.sh` vs the CI runner,
both unsigned, different file order/mtimes in the image); the installed build is the **local** one.

**All gates are closed:** gate 2 (Release + ASan `ctest` on the Linux machine, 12/12), gate 3
(`approve` on `7033e6f`), gate 4 (CI `48770631445`). What remains is the **owner's acceptance** (the
concert) and, after it, unfreezing the code.

### 7.4 UI-fixes package `ecb5fba` → `87aa730` → `3fd8c89` → `db4e99b` — **`approve` on `db4e99b`**

Four commits on top of the concert candidate: `ecb5fba` — the status line is a **read-only one-line
editor** (mouse/keyboard selection, `Cmd/Ctrl+C`, `Cmd/Ctrl+A`, right-click → Copy; transport and zoom keep
working while it has focus — and since `0a3d9ee` with **any non-text control** focused, a text field keeps its
keys; since `0142bac` the read-only status line counts as non-text and the clip shortcuts Delete/S/D/L/F
work **only** with the arrangement focused), the active `Mixer`/`Inputs` tab is
**white** (it used to be orange on orange), and `+` (toolbar and Inputs panel) **declares its track to the
model**, so a new track shows up in Inputs immediately (`Added Input N (N tracks)`); `87aa730` — cm
markers/regions are **painted** (ruler band/flag/label, lane line/underlay, click within 5 px of a flag
moves the playhead) — **rendering only**; `3fd8c89` — during a take the window **pans continuously**
(`origin = takeEnd − span*0.85`, span frozen, no page jumps; a manual zoom/scroll suppresses the
auto-follow until the stop); `db4e99b` — a use-after-free in the `+` model sync
(`applyInputTrackModelToEngine` held a reference into the vector) — the sync is skipped under the same
guard, and the 3-channel GUI record case passes again.

Gates 12/12 (unit **151**, integration **175**, agent's run); the build is installed (hashes in
[`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §1). The review returned **`approve` on `db4e99b`**
with four **follow-up minors (D1–D4, not fixed)**: markers after `close()`, a click past `isEnabled`, a
colour-only repaint instead of a full one, and showing the end instead of the beginning. **Caveat:** any
later commit invalidates the `approve`.

## 8. Related

- [`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md) — epic 9 decomposition (R1…R7 + R2b), acceptance
  checklists, gates G0–G14, risks and out-of-scope list.
- [`STUDIO_SPEC.md`](STUDIO_SPEC.md) §3.9 (mix/master host, FR-CM/FR-MM), §3.10 (native recorder,
  FR-CAP), **§3.11–§3.13 (R4/R5/R6 contract: FR-MX/FR-MET/FR-LIM, FR-AUT, FR-MST/FR-AB)**, **§3.15
  (R4b routing matrix: FR-RTM, lists-first UI, presets)**, §4.8
  (SLA, NFR-MM), §4.9 (soak gate, NFR-CAP), **§4.10 (NFR-MX/NFR-MST)**, §9 (Epic 9 stages), §12
  (D26–D32).
- [`RECORDING_SOAK.md`](RECORDING_SOAK.md) — soak protocol and sign-off table for the R2 gate.
- [`DEVELOPMENT.md`](DEVELOPMENT.md) — the gate order for any change package and the
  definition-of-done checklist (code review `approve` is a precondition for installing a build).
- [`adr/0002-cm-session-import.md`](adr/0002-cm-session-import.md) — the decisions R1 implements.
- [`adr/0003`](adr/0003-native-recorder.md), [`adr/0004`](adr/0004-cm-compatible-recording-format.md),
  [`adr/0005`](adr/0005-recorder-switch-gate.md) — R2 and the switch gate.
- [`EPIC8_GAPS.md`](EPIC8_GAPS.md) — phase 4 (zoom/snap) and phase 3 (metering) are absorbed by R3
  and R4; the remote-Linux build/verification rules are reused as-is.
- [`EPIC7_GAPS.md`](EPIC7_GAPS.md) — the ASan gate, the integration-suite flake and the remote
  build setup.
