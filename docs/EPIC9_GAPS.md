# Epic 9 — Concert pipeline: record, mix, master — gaps and live status

> **Status: stage R1 (concert-master session import) delivered and accepted on the real session
> (macOS, 2026-12-06) on `feat/mix-mastering`, not yet merged or tagged; stages R2–R7 not started.**
> Live status of the whole epic lives here; the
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

After those three, review fixes landed on the same branch: `975c2bf` (manifest parser hardening),
`0093aa5` (relative source resolution, concert identity), `e3e501f` (toolbar group table, warning
style, JSON `--verify`) — **`e3e501f` is the build that passed acceptance** (§1.6) — and `8fa9b9b`
(ASan-CI guard for the verify test, §2.13).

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
  `editFile`, `warnings[]`, `checks{…}`).
- `--verify` is a **structural** check only: track count equals `channels[]` count, no track armed,
  exactly one clip per track, marker count equals `edits.markers` count, every link group has as
  many tracks as roles. It does not hash the source (that is the integration test's job) and does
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
| G0: canonical acceptance fixture confirmed and recorded | **resolved** — `lissa-day-041226` is **4 mono channels × 55:45**; 18 channels are the XR18 inputs and the synthetic test fixture (§4) |
| One track per `channels[]`, names = `role`/`name`, order = `index` | delivered |
| One clip per track from `raw/tracks/`, length = file (±1 sample); `edits.clips` not re-applied | delivered (tested at ±1 % of a 0.4 s fixture) |
| Stereo: 2 channels, L≠R | **partial** — a stereo source is imported as a stereo clip and is not downmixed, but the test only asserts a *warning* on a stereo source; no rendering assertion yet |
| All `point` markers visible; `region` named and clickable; Cyrillic OK | **partial** — markers/regions exist in the engine with correct times and labels (tested), but they are **not drawn** in the timeline and **not clickable** (§2.1); deferred to R4-5, R1 is accepted with this limitation |
| Link pairs `room_*`/`board_*`; lead fader → both, gain once, undo = 1 step | **partial** — model + `setLinkGroupGainDb/Pan` + default pan delivered; no UI, no undo grouping, no render assertion (R4-2) |
| `raw/recording.json`, `raw/tracks/*`, `session.json` sha256 unchanged | delivered (integration snapshot) |
| `studio/session.tracktionedit` + `notes.json`; re-open without re-import; relocation OK | **partial** — file + sidecar + re-open tested; **relocation (moved directory) is not covered by any test** |
| FR-CM-5: changed source → offer a markers-only update | **not implemented** (§3.5) |
| Provenance read-only | delivered (title + status line + `--open-project` output) |
| `--open-project --verify`: JSON + exit 0; broken → exit 1 | **delivered** — one JSON object (`ok`, `source`, `sampleRate`, `channels`, `tracks`, `markers`, `regions`, `linkGroups`, `studioDir`, `editFile`, `warnings[]`, `checks{…}`) and exit 0/1; covered by CTest `raw_radio_studio_open_project_verify` (`tests/check_open_project_verify.py`) |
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

What was imported (read from the data, §4): 4 mono channels `mic_1, mic_2, room_l, room_r` at
48 kHz/24-bit, 55:45; 1 region «Нико - трек 1» (frames 52 102 776 … 56 912 432); 1 import-default
link pair `room_l` + `room_r`; no point markers.

**R1 is accepted for what it contracts** — read-only open, one playback track per channel, markers
and regions in the model, link pairs in the model, `<root>/studio/` persistence, JSON `--verify`.
The limitations of §2 stay open on their own schedule (markers not drawn → R4-5; zoom/peaks → R3;
meters → R4-1; link-group UI → R4-2; `Renders/` → R6-7; relocation test → R1 follow-up/R3); they are
deferred scope, not re-opened R1 defects.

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
9. **~~The real acceptance fixture was never opened by this code.~~ Resolved 2026-12-06 (§1.6).**
   The real session `lissa-day-041226` — 4 channels × 55:45 (`mic_1, mic_2, room_l, room_r`,
   48 kHz/24-bit, one region) — now passes `--open-project --verify` (`ok: true`, exit 0) and opens
   in the UI with all four tracks playing. The «18 channels» figure stays corrected in the spec
   (§4); 18 is the XR18 input count, not the size of `lissa`.
10. **~~`--verify` is not JSON and has no test.~~ Resolved 2026-12-06.** `--verify` prints a single
    JSON object (`ok`, `source`, `sampleRate`, `channels`, `tracks`, `markers`, `regions`,
    `linkGroups`, `studioDir`, `editFile`, `warnings[]`, `checks{…}`) and exits 0/1; CTest
    `raw_radio_studio_open_project_verify` (`tests/check_open_project_verify.py`) asserts the JSON,
    the exit codes, a broken manifest → non-zero, and that nothing is written into the project.
11. **No `record.json`-change detection (FR-CM-5).** Reopening an existing `studio/` never notices
    that `raw/recording.json` gained markers; there is no «update markers only» offer and no
    `origin: studio` policy for hand-made markers.
12. **`cm` fallback path (clips, no `raw/tracks/`) is not implemented** — `[target]` in §3.9.2 and
    still open; a project whose audio was imported with `--audio`/`--audio-dir` is rejected
    (missing timeline WAVs).
13. **ASan job: the new `raw_radio_studio_open_project_verify` CTest failed on `e3e501f`** with a
    missing application binary (the ASan configuration built only the two console test targets, so
    the helper hit `FileNotFoundError`). CI wiring, **not** an R1 code defect and **not** a reason to
    withhold acceptance — the acceptance run above is a Release artifact. Fix landed in `8fa9b9b`:
    the helper prints `SKIP: application binary not built` and exits 0 when the binary is absent, and
    the ASan job now also builds `raw_radio_studio` so `--verify` is actually instrumented.
    **Status: fix in the tree, green ASan CI run still pending.**

## 3. Open items by stage (R2–R7)

Task IDs are the plan's (`PLAN_MIX_MASTERING.md` §3); every item below is **not started** unless
stated otherwise. Requirement IDs point at `STUDIO_SPEC.md`.

### 3.1 R2 — concert recording (18–32 channels, gate)

The whole stage is open, except the measurement base measured on 2026-12-06 (§3.1.1: 18-channel
capture, equal lengths, 1:1 input→file mapping). No writer thread, no `record.json` v3 writer, no
`journal.jsonl`, no
preallocation/disk guard/fsync, no per-channel meters/arming, no presets, no device-loss auto-stop,
no `CmVerify` wrapper.

| Task | Requirement | Status |
|------|-------------|--------|
| R2-0 — freeze the `record.json` v3 contract + journal gate-minimum vs full parity (R2-A/R2-B) | FR-CAP-1, FR-CAP-12, R8 | open — blocks R2 |
| R2-1 — measurement base: 18/32 channels, CPU/RT, RF64 fact | FR-CAP-16, NFR-CAP-3 | **partial** — 18-channel capture, equal lengths and 1:1 mapping measured 2026-12-06 (§3.1.1); 32 channels, CPU/RT and the RF64 fact still open |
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

#### 3.1.1 Baseline recording — the 18-channel capture path (2026-12-06, entry to R2)

First measured evidence that the *existing* tracking path can carry concert-sized takes, taken
before any R2 code exists. Run on macOS with `raw-radio-studio` **v0.1.3**, XR18 over USB loopback
(1 → 18 inputs) and an 18-channel tone file (ch *K* = *K*·100 Hz, −18 dBFS):
**18 mono channels were written — 18 files, `pcm_s24le` / 48 kHz / 1 channel, duration
111.516333 s in all 18 (spread 0)**, i.e. equal channel lengths and a sample-aligned start/stop.
The input→file mapping is identical, **no shift**: every direct channel carries exactly its expected
tone of the 100…1600 Hz grid (proven one-to-one on channels 3…16 = 300…1600 Hz, −18 dBFS spectrum /
−21 dBFS RMS). Channels 1/2 carried a real external source in this take (laptop audio) and 17/18 are
aux inputs outside the loop, so those four are excluded from the mapping check, as expected.
Report: `~/concerts/_acceptance/baseline-xr18-2026-12-06/report.md` (raw verifier output
`verify.txt`, checker `_acceptance/loopback/verify_loopback.py`).

What this does **not** show: no `record.json`/`journal.jsonl` was written (the take is a
`.tracktionedit` session with 18 WAVs in `~/Downloads/Recordings/`), no preallocation/disk guard, no
per-channel meters or presets, no RF64, no xrun accounting, no device-loss handling. It is the
`R2-1` measurement base and the input to the gate work, not R2 delivered.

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
| ~~`--verify` output as JSON + a test for exit codes~~ — shipped 2026-12-06 (§1.6, `tests/check_open_project_verify.py`) | R1-7 | **closed** |
| ASan CI: the verify CTest must skip without the application binary (fix `8fa9b9b`), green run pending | — | CI follow-up |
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
**has now been opened** by the studio code and passed R1 acceptance (§1.6); R4/R6 still have to be
accepted on it. Soak A/B, the RF64 drill and the `kill -9` drill (R2) are untouched by G0; the
18-channel capture baseline of §3.1.1 is measurement input for R2, not a soak.

## 5. Verification performed so far

- **Source of truth for this file:** the repository at `feat/mix-mastering` (`aa82b99`, `3e31907`,
  `e54ab58`, plus the review fixes `975c2bf`, `0093aa5`, `e3e501f`, `8fa9b9b`), read directly
  (`StudioProject.h/cpp`, `Session.h/cpp` concert-session paths, `src/main.cpp`
  `runOpenConcertProject` — the JSON report fields, `tests/check_open_project_verify.py`,
  `CMakeLists.txt` CTest registration, `src/ui/MainComponent` open action, `MixerPanel` metering) and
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
- **Acceptance run (§1.6), reported by the owner, 2026-12-06:** macOS build from the CI artifact of
  run `47644052759` at `e3e501f`; commands and JSON above; read-only confirmed by the absence of
  `studio/` in `~/concerts/projects/lissa-day-041226` after `--verify`; UI acceptance by the owner.
- **Baseline recording (§3.1.1), 2026-12-06:** `raw-radio-studio` v0.1.3, 18-channel XR18 loopback,
  report and `ffprobe`/spectrum output in
  `~/concerts/_acceptance/baseline-xr18-2026-12-06/`.
- **Not run at all:** the generated 18-channel 56-min SLA fixture (never generated, never
  benchmarked), Soak A/B, the RF64 drill and the `kill -9` drill (R2, gate D31), and a relocation
  test for `<cm-project>/`.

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
