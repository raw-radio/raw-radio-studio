# Changelog

All notable changes to **raw-radio-studio** are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/)
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

Pre-`1.0` versions are published as GitHub **pre-releases** with an `-alpha`
suffix (`v0.1.x-alpha`). Entries below for `v0.1.0-alpha` … `v0.1.2-alpha` are
reconstructed from the corresponding GitHub Releases; the product roadmap and
the "what is delivered / still open" status live in
[`docs/STUDIO_SPEC.md`](docs/STUDIO_SPEC.md) and the `docs/EPIC*_GAPS.md` files.

## [0.1.9-alpha] - 2026-12-29

Tenth alpha — **0.1.9 polish**: closes the review tails of 0.1.8 without new features — punch
close/coverage safety (Epic 8 phase 5c N1–N6), recording-session reopen minors (B1–B4), the
automation lane review nits (C1–C8), loop-band polish (`m1`/`m2`/`Alt`-hover) and the LAME bundle
guard in CI. `docs/STUDIO_SPEC.md` is **1.47.1** (patch-level status notes on FR-REC-7, FR-MX-4,
FR-AUT-6, FR-MST-8, NFR-L-6 only); live status in `docs/EPIC9_GAPS.md` §5.4z15 and
`docs/EPIC8_GAPS.md` phase 5.

### Fixed

- **Punch close/coverage safety — Epic 8 phase 5c N1–N6 (`d12f43c`, FR-REC-7)** — merge
  `d12f43c` (`merge: 0.1.9 polish — punch close/coverage safety (N1–N6), reopen minors,
  automation nits, CI LAME guard`; branch `fix/post-0.1.8-polish` from `main` `5dad2f9`:
  `1c43257` + `f83da62` + `4d89396` + `6826b2f`; **14 files, +1634/−164**):
  - **N1/N2 — closing a session during a punch keeps the take.** `Session::close()` on a rolling
    punch calls `pollModelRecording()` (as the tick) + `finishPunchPrep()` (order:
    teardown/capture before `edit.reset()`), keeps the take record and the take clip, and clears
    `modelTakeActive` unconditionally — no muted window on disk without a replacement and no take
    clip without a recording. Discard in `confirmUnsavedChanges` during a recording keeps the
    take (data priority, documented in `MainComponent.cpp`).
  - **N3 — per-track coverage.** `PunchTakeSpan::trackItemID`; the global `fullCoverage` is gone,
    the duplicate path writes the span; a full take on a track keeps that track's mutes, a
    partial take restores only that track's uncovered tail/prefix (another track's take no
    longer restores the mutes of a track that has none).
  - **N4 — punch junk threshold** `max(1e-6, minClipSeconds)`.
  - **N5 — junk-drop stays punch-only:** a zero-length non-punch take (`≤1e-6`) is still
    dropped, a tiny non-zero non-punch take is kept.
  - **N6 — `insertPunchClipCopy`** resets a pending transaction on a failed insert/`!changed`.
  - `stopRecording` teardown on a playing transport is covered by a follow-up test (`close`
    after `stopRecording(false)` on a playing transport). Not done: playback continues at
    punch-out, MIDI punch, hotkey/button.
- **Recording-session reopen minors — B1–B4 (`d12f43c`)** — B1: a matched manifest row keeps
  per-track fields (`volumeDb/pan/armed/takes/nextTake/engineItemID/name`, except
  `index/inputHardware`); on a hardware-only match the manifest name stays the manifest role (a
  user rename is reset), `armed` is not carried, `engineItemID` only binds a live engine track
  with that hardware not already claimed by another row; `name` survives only on a name match.
  B2: `enabled/armed/role` from a stale model are applied only to non-manifest inputs
  (manifest keeps `enabled=true`, trim kept). B3: fail-closed scope documented. B4: the seed
  name is stale only when it matches the stale model's row (unconditional
  `replacedModelTracks.size() <= 2` removed; hardware fallback for `Track N` kept — Tracktion
  resets the name); tests added/updated.
- **Automation lane nits — C1–C8 (`d12f43c`, FR-AUT-6/FR-MX-4)** — single `getPairAutomation`
  in the gesture begin; readout-cache reset on parameter/fx-target/track change; one hit-test
  per click (`decideCurveBandMouseDown(const CurveBandHit&)`); pair fallback compares each
  member's current curve (expanded pan), writes only when different and clears `bypass=false`
  on the matched member; dead `shapeHandleSideName` removed; in/out tie-break documented and
  unit-tested (incoming); hover highlight compares `selectedPoint`; pure
  `shapeHandleDragSelectedPoint`/`shapeDragPreviewPoint` + unit.
- **Loop band polish (`d12f43c`)** — `m1`: a no-op loop edit neither dirties the session nor
  creates undo; `m2`: `!(abs(...) <= eps)` so a non-finite value counts as a change; `Alt`-hover
  over a loop handle shows the move cursor.
- **MP3 true-peak warning ordering (`d12f43c`, FR-MST-8)** — the warning is shown only after a
  successful render start (race documented); `setMp3TruePeakCeilingOverrideForTests` under
  `RRS_STUDIO_TEST_HOOKS` makes the forced-warning / no-warning / real branches deterministic.

### CI

- **LAME bundle guard in CI (`d12f43c`, NFR-L-6, FR-MST-8)** — `.github/workflows/ci.yml` runs
  `scripts/check-lame-bundle.sh` in the build job (macOS/Linux) and the ASan job;
  `check-lame-bundle.sh` uses `grep -c` instead of `grep -q` (no SIGPIPE false negative under
  `pipefail`) and exits 1 when `find` returns nothing. The CI step has not yet been observed in
  a real GitHub Actions run (locally/YAML verified).

### Changed

- **`packaging/linux/make-deb.sh`** — one `REPO_ROOT` instead of a duplicated definition.
- **Review / gates on `6826b2f`** — round 1 `approve with comments` (no blockers/majors) →
  `6826b2f` → delta `approve` (residual nits: `bd.engineItemID` test check weaker; manifest-row
  rename resets to the manifest role on a hardware-only match; `check-lame-bundle.sh` "tool
  missing" indistinguishable from "no matches" — pre-existing; B4 name branch; C7 cosmetics).
  Mac fast-set 3/3 (unit 324); `check_ui_ascii.py src --i18n` OK; `add_test=12`; Linux 105
  Release 12/12 (534.29 s; unit 324, integration 513); ASan 12/12 (649.07 s; 0 ASan/LSan);
  targeted Release `punch*` 37/1052, `recording session reopen*` 7/493, `automation:*` 46/2509,
  `*MP3*` 6/312.

### Notes

- **Manifest-row rename on a hardware-only match:** when a session reopens and a row matches the
  recording manifest only by hardware (no name match), the model name is reset to the manifest
  role (a user rename from the previous session is not kept). Intentional — recorded in
  `STUDIO_SPEC.md` 1.47.1 / `EPIC9_GAPS.md` §5.4z15.
- **Discard-close during a recording keeps the take** (data priority; documented in
  `MainComponent.cpp` and `MANUAL_TEST_EPIC8.md`).
- **Owner acceptance (2026-12-29):** 0.1.6, 0.1.7 and 0.1.8 are accepted on the installed
  builds; 0.1.9 is the next candidate (installation pending).
- **Deferred / postponed decisions (owner):** **Epic 10 / external devices postponed**;
  **loop-record deferred** (duplicates as clips/takes); XR18 **two-pass** (4 FX on record + 4 FX
  on master); knowledge hub stays on EN markdown files (`docs/AUDIO_PLAYBOOK.md` 104 lines,
  `docs/DEV_PLAYBOOK.md`, `docs/SOURCES.md`, presets, `scripts/ops-audio/`, skills); temp
  cleanup done (~170 GiB free; rollback 0.1.6/0.1.7 kept).
- **Follow-ups (not blockers):** B4 name branch (hardware); C7/disabled marker cursors (UX
  §3.3); `check-lame-bundle.sh` tool-presence check; FR-MX-4 pair write-on-move/mode/pair strip;
  playback continues at punch-out, punch hotkey/button, MIDI punch, pre-roll; Epic 6 (later),
  Epic 7 (hardware), NG12 Assistant (decision); macOS signing/notarization.

## [0.1.8-alpha] - 2026-12-28

Ninth alpha — **automation lane: two Bézier handles (incoming + outgoing) per selected point**.
`docs/STUDIO_SPEC.md` is **1.47.0** (FR-AUT-6 note only, no requirement text amended); live
status in `docs/EPIC9_GAPS.md` §5.4z14.

### Fixed

- **Bézier handles on a selected automation point (`3b8f2a5`, FR-AUT-6)** — merge `3b8f2a5`
  (`merge: automation lane Bezier handles — incoming + outgoing per point (TE single-scalar
  segment shape)`; branch `fix/automation-bezier-handles` from `main` `97e0e59`: `53bac24`;
  6 files, +691/−58: `AutomationLaneLayout.h`, `AutomationLaneModel.h`, `MainComponent.{h,cpp}`,
  `tests/test_studio.cpp`, `tests/test_integration.cpp`). Owner bug on 0.1.7: the selected
  point showed a single handle and the right point's curve could not be edited.
  - an **in-handle** edits the **previous** point's `curve` (the segment to the left), an
    **out-handle** edits the selected point's `curve` (the segment to the right); the first
    point has only out, the last only in, a single point has none;
  - handle positions come from the engine `getBezierHandle` of the segment; the hit test returns
    the nearest in/out handle and keeps the shared priority point → handle → band for hover,
    mouse-down, double-click, cursor and tooltip;
  - drag maps to `curveForShapeHandleDrag` (same sign/scale/clamp: 50 px = 1.0, −1…+1, live
    preview synced with the curve), **one undo `Curve shape`**; double-click on either handle
    = Linear; `Esc` / outside click / selection change / lane switch clear the drag; pair,
    plugin and master lanes use the common path;
  - tests: unit (1/2/3 points, edges, hit priorities, drag mapping, symmetry/clamp, display
    sync, Linear) + integration (right/middle point drag bends the adjacent segment, `valueAt`,
    Linear, undo/redo, delete to 1 point → no handles);
  - review `approve with comments` (no blockers/majors; nits: dead `shapeHandleSideName`,
    vacuous 1-point integration coordinates, MainComponent wiring not covered, hover highlight
    cosmetics, in/out tie-break); gates on `53bac24`: Mac fast-set 3/3 (unit 323 / 280 851),
    Linux Release `ctest` 12/12 (501.98 s), ASan 12/12 (635.41 s), `automation:*` 45/2480,
    `add_test=12`, `check_ui_ascii.py src --i18n` OK.

### Notes

- **Known limitation (engine):** Tracktion's `AutomationCurve` stores **one** scalar `curve` per
  point (shape of the segment to the next point) — both handles of a segment (out of the left
  point / in of the right point) are the same value and move in sync; no independent in/out
  tangents. When in and out handles coincide on screen, the hit test prefers incoming.
- **Owner acceptance:** 0.1.6 (automation lane UX fix + linked-pair fader/pan/wheel trim) and
  0.1.7 (MP3 export) were accepted by the owner on the installed builds; 0.1.8 is installed —
  awaiting acceptance (`docs/MANUAL_TEST_P2.md` §3d `[2-1d]`).
- **Postponed / deferred decisions (owner, 2026-12-27/28):** **Epic 10 / external devices
  (XR18 devices) postponed** (FR-RTM-15 stays cancelled); **loop-record deferred** (takes are
  recorded as clips — `Record` from the cursor creates a new clip-take, earlier takes kept);
  **XR18 two-pass scheme** — 4 FX on record + 4 FX on track work/export
  (`docs/AUDIO_PLAYBOOK.md`, `docs/presets/xr18-master-chain.json`).
- **Knowledge hub (EN, markdown files, no DB):** `docs/AUDIO_PLAYBOOK.md` (103 lines),
  `docs/DEV_PLAYBOOK.md`, `docs/SOURCES.md`, `docs/presets/`, `scripts/ops-audio/`, skills
  `audio-playbook` / `studio-dev`.

## [0.1.7-alpha] - 2026-12-27

Eighth alpha — **MP3 export in the studio**: every mix render (whole session or region) now writes
a verified **320 kbps CBR MP3 with ID3v2.3** tags next to the 24-bit WAV (on by default, opt-out).
`docs/STUDIO_SPEC.md` is **1.46.0** (NG11 rewritten, FR-MM-13/FR-MST-7 revised, new FR-MST-8,
NFR-L-6, D35, ADR 0007); live status stays in `docs/EPIC9_GAPS.md` §5.4z13.

### Added

- **MP3 companion of mix renders (`fe4632f`, FR-MST-8, D35, ADR 0007)** — merge `fe4632f`
  (`feat/mp3-export` from `a9415cd`: `25f56aa` build/vendor + `f13d01a` ID3v2.3/LAME/export +
  `ac9902d` region/CLI/GUI + `ef4bff4` review fix; 90 files, +33122/−118):
  - **320 kbps CBR** joint stereo (mono source → mono), quality 2, no Xing/Info header, LAME
    auto-ID3 off; encoded from the **mastered** temp WAV (master chain + R6 `normaliseByLUFS` /
    `limitTruePeak`; the monitor limiter is not in the render); sample rate follows the WAV at
    32/44.1/48 kHz, >48 kHz is resampled to 48 kHz, <32 kHz refused;
  - **ID3v2.3** writer/reader of our own (`Id3Tags`): `TIT2, TPE1, TPE2, TALB, TRCK, TYER, TCON,
    COMM`; Latin-1 (enc 0) for ASCII, UTF-16LE+BOM (enc 1) otherwise; tag header synchsafe,
    **frame sizes plain uint32 BE (v2.3)**; empty fields skipped, no padding/`TSSE`/time;
    validation (≤255 chars, no control chars, 4-digit year, track ≤ total); deterministic;
  - **fail-closed verification**: decode with `juce::MP3AudioFormat`, every frame must be
    MPEG-1 Layer III CBR 320 at the same rate, duration inside `[WAV, WAV + 2 frames]` + LAME
    formula (576 + padding), tag round-trip; any failure → the MP3 is not installed;
  - **default ON** — per-session `rrsExportSettings` `{mp3Enabled, tags{…}}` in `.tracktionedit`
    (missing property → on); one undo `Export settings` + save; tags validated only when enabled;
  - **`Export settings…` dialog** (Markup menu, 440×384): toggle `Also write MP3 (320 kbps) with
    mix exports` (default ON) + Title, Artist, Album artist, Album, Genre, Year, Comment; Reset /
    Cancel / OK; disabled while busy or without an Edit;
  - **CLI** `--mp3` / `--no-mp3` / `--mp3-tags <json>` (needs `--export-session` or
    `--export-regions`; `title` refused with `--export-regions`; not combinable with `--verify`;
    bad JSON/year → exit 2 before render; `--mp3` + `--no-mp3` → exit 2); precedence
    **CLI > session > default(true)**;
  - **render report**: optional `mp3 {file, bitrateKbps:320, cbr:true, sampleRate, channels,
    tagVersion:"ID3v2.3", sizeBytes, durationSeconds, measured{valid, integratedLufs,
    truePeakDb, samplePeakDb, error}, truePeakOverCeilingDb, warning?}`; a WAV-only report has
    no `mp3` key and stays byte-compatible; atomic WAV+report+MP3 install with rollback; cancel
    cleans temp files; names `<name>.wav` + `<name>.mp3`, regions `<NN>_<label>.wav/.mp3`
    (single GUI region №2+ → `TRCK N/N`);
  - **true-peak warning** (not an error): when the ceiling is active (`normaliseByLUFS &&
    limitTruePeak`) and the MP3 true peak exceeds it, the report carries
    `truePeakOverCeilingDb` + `warning` — the WAV stays the reference;
  - **stems, multitrack, `--selftest-midi` and the A/B measurement stay WAV only**;
  - tests: unit (`Id3Tags` golden plain-size payloads, round-trip, validation,
    `evaluateMp3TruePeak`, `ExportSettings`, `ExportCli`, `Mp3Export` 44.1/96/22050 kHz,
    decode/CBR/duration/mono/broken) + integration (WAV+MP3 mastered source, WAV-only report,
    rollback, cancel, collisions, single region №2 `TRCK 2/2`, batch default, `--no-mp3`,
    `--mp3-tags`, exit 2/`--verify`, GUI dialog/menu/broken tags).

### Changed

- **NG11 rewritten** (`STUDIO_SPEC.md` 1.46.0): no distribution / upload / checksums / packaging
  in-app; WAV is the canon, a mix render may write a 320 kbps MP3 + ID3v2.3 companion; stems and
  multitrack WAV only.
- **FR-MM-13 / FR-MST-7 revised**, **FR-MST-8** added (contract of the MP3 companion),
  **NFR-L-6** added (LGPL only as a separate shared library + relink guide + texts),
  **D28 revised by D35** (ADR 0007 Accepted).
- GUI `Export mix` / `Export WAV` / `Export region` write WAV + report + MP3 per the session
  setting; new status `Encoding MP3...`; invalid saved tags skip the MP3 with a status warning
  `MP3 skipped: invalid export tags: ...` (never a silent drop).
- `PLUGIN_SET.md` §6: MP3 320 + ID3 is now in the studio; the external `cm`/ffmpeg path stays
  for packaging, checksums and distribution.

### Fixed

- Review fixes (`ef4bff4`): ID3v2.3 frame sizes use **plain uint32 BE** (not synchsafe, which
  was the v2.3 bug caught in round 1); a single GUI region export for region №2+ now sets
  `TRCK N/N` from all regions (was `1/1`); `--mp3-tags title` with `--export-regions` is refused
  (exit 2) instead of being ignored.

### Licensing

- **LAME 3.100 vendored** (`third_party/lame/`, encoder only: `libmp3lame/`, `include/lame.h`,
  portable `config.h`; `mpglib/` (GPL), `frontend/`, `i386/`, `vector/*.c` excluded;
  `HAVE_MPGLIB` undefined — no `mpg123_*` symbols). Built as a **separate shared library**
  `raw_radio_lame` (SONAME 0): macOS `@rpath/libmp3lame.0.dylib` in
  `.app/Contents/Frameworks` (`LC_RPATH @executable_path/../Frameworks`), `.deb`
  `/usr/lib/raw-radio-studio/libmp3lame.so.0`, AppImage `usr/lib/`; dynamically linked only,
  bundle guard `scripts/check-lame-bundle.sh` wired into make-dmg/deb/appimage.
- Licence texts `LICENSES/LAME-LGPL-2.0.txt` (LGPL-2.0-or-later), `LICENSES/LGPL-2.1.txt`
  (`libmp3lame/gain_analysis.c/.h` — LGPL-2.1-or-later), `LICENSES/LAME-LICENSE-NOTE.txt`,
  `LICENSES/README.md`; `NOTICE` block; `DEPENDENCIES.md` (vendored 3.100, sha256, composition);
  relink/replace guide `docs/REBUILD_WITH_LAME.md`; About (EN/RU) shows
  `LAME 3.100 (LGPL-2.0-or-later, https://lame.sourceforge.io/)`. Lawyer verdict GO with
  conditions — all closed.

### Notes

- Review `code-reviewer`: round 1 `changes requested` (B1 synchsafe frame size instead of plain
  v2.3; B2 GUI single region №2+ `trackTotal`; M1 `--mp3-tags title` with `--export-regions`;
  minors) → `ef4bff4` → delta **`approve`** (residual minors: USAGE/CHANGELOG — docs commit;
  AppImage rebuild before release). Gates: Mac fast-set 3/3 (build 1120 s), dmg smoke OK;
  `python3 tools/check_ui_ascii.py src --i18n` OK; `add_test=12`; Linux 105 Release full `ctest`
  **12/12** (529.46 s), unit **322 / 280 794**, integration **500**; ASan full `ctest` **12/12**
  (637.80 s, 0 ASan/LSan), targeted 6/6+6/6; deb+guard OK; AppImage smoke predates guard wiring
  (rebuild before release); mutagen 1.46.0 on 105 confirmed the ID3 tags (lengths 64/130,
  `TRCK 1/1`).
- Known limitations: MP3 duration = WAV + 1..2 MPEG frames (LAME encoder delay 576 + POSTDELAY
  padding, ≈24..48 ms at 48 kHz); a true-peak warning is not repaired (WAV is the reference);
  stems/multitrack stay WAV only; checksums/packaging/distribution stay outside the studio
  (NG11); closed-free distribution is not part of this release; installed 0.1.6 does not
  contain MP3 export — a 0.1.7 build/reinstall is required; manual acceptance —
  `docs/MANUAL_TEST_MP3.md` (owner-pending).

## [0.1.6-alpha] - 2026-12-27

Seventh alpha — fixes the automation-lane UX bugs reported on 0.1.5 (`c0e30bd`) and lets a
linked-pair member's fader/pan/fader wheel trim the pair automation curve (FR-MX-4 partial).
`docs/STUDIO_SPEC.md` is **1.45.0**; live status per epic stays in
`docs/EPIC8_GAPS.md` / `docs/EPIC9_GAPS.md`.

### Fixed

- **Automation lane UX (`53f274e`, merge `8b836d4`, FR-AUT-6)** — an empty lane showed no
  curve/level, value placement was too coarse, and the Bézier handle could not be grabbed:
  - an empty track/master/pair/plugin lane now draws a **dashed baseline of the current static
    level + value pill** (cached via `refreshAutomationLaneCaches`, invalidated by change
    messages; hidden while busy or when the target is missing; `Auto_EmptyLane` kept);
  - **value snap**: volume 0.5 dB (`Shift` 0.1 dB), pan 0.05 (`Shift` 0.01), normalised plugin
    value 0.01 (`Shift` 0.001); magnet to the baseline within ±2 px; `Alt` disables grid and
    magnet; `Shift` drag scales the pointer delta ×0.1 (was ×0.25); a purely horizontal drag
    keeps the value; cached hover-readout `time  value` (re-evaluated on `Shift`/`Alt`,
    clamped to the band, cleared on `mouseExit`); no new i18n keys (49 `Auto_*`);
  - the **Bézier handle** works again: `selectTrack` runs only on an actual track change and
    the hit test uses the selection captured before the click; shared
    `hitTestCurveBand`/`automationCurveHitAt` (point → handle → band) and pure
    `decideCurveBandMouseDown`; handle drag moves `curve` (−1…+1), one undo `Curve shape`,
    double-click = Linear, `Esc` cancels; a single point has no handle.
- **Linked-pair automation trim (FR-MX-4 partial, `0dce37b`, merge `8b836d4`)** — dragging a
  pair member's fader during Read+playback reported `Track belongs to a linked pair; use the
  pair automation API.` The mixer now sends a member's fader/pan/fader wheel with a pair curve
  into the pair offset gesture (`beginPairAutomationOffsetGesture`/`offsetPairAutomation`/
  `endPairAutomationOffsetGesture`): in-place `setPointValue` from the base curve, one undo
  `Offset pair volume|pan automation`, one save on release, an empty gesture writes nothing;
  without a curve the static path is unchanged; refusals recording/rendering/open write
  pass/no group/no curve; the generic track API still refuses a member and write-on-move for a
  pair member stays refused.
- Review fixes (`44ef266`): pair gesture in-place from the base (`pairBasePoints` +
  `pairRequestedDelta`, clear+add fallback only on mismatched point counts),
  `refreshEditButtons` on lane click, hover-readout cache/repaint cleanup, shared hit test for
  double-click/cursor/tooltip, baseline `haveBase` only for an existing target and not busy,
  `formatPluginParameterValue` not called during offline render/recording.

### Notes

- Review `code-reviewer`: round 1 `changes requested` (M1 pair gesture clear+add per move →
  in-place; minors) → `44ef266` → delta `approve`; ASan gate on `44ef266`: `ctest` 12/12
  (`612.06 s`), unit 318 / 278 962, `automation:*` 44/44 (2423 assertions); Mac fast-set 3/3.
- Known limitations: pair write-on-move/mode and the single pair strip remain follow-ups
  (FR-MX-4); lane cursors from `UX_AUTOMATION.md` §3.3 are still not implemented; one
  `automation:*` run gave 43/44 before three clean 44/44 runs (not reproduced), and
  `playback_selftest` is a known flake.
- **The installed 0.1.5 build does not contain these fixes — a 0.1.6 build and reinstall are
  required.** Manual checks: `docs/MANUAL_TEST_P2.md` §3d `[2-1d]`.

## [0.1.5-alpha] - 2026-12-26

Sixth alpha — fixes the recording-session reopen corruption shipped in 0.1.4 (`aed06c0`):
a recorded concert session now opens with its clips on the right tracks, without a shifted
clip offset, lost channels or a stale input model. `docs/STUDIO_SPEC.md` is **1.44.0**;
live status per epic stays in `docs/EPIC8_GAPS.md` / `docs/EPIC9_GAPS.md`.

### Fixed

- **Recording-session reopen (bug shipped in 0.1.4 `aed06c0`)** — reopening a recorded concert
  session now repairs what 0.1.4 corrupted (`7577cca`, merge of `0a4f7cc` + `259d1fa` +
  `e348ba7`; 8 files, +2541/−146; review delta #2 `approve`; ASan gate `12/12` on `e348ba7`).
  Two symptoms:
  - `concert-19-12-2026` (13 channels, a channel-length-differing emergency recording): sound/
    spikes only on `tom2` — `remapConcertClipsToCanonical` trimmed long clips with
    `Clip::setEnd(..., preserveSync=false)` and Tracktion shifted `offset` by `oldLen−newLen`
    (≈5791.85 s for 9 channels; the clip read the tail/EOF). Defect present since R2-A3d
    `66ea413`, not a 0.1.4 regression (0.1.4 only rewrote `studio/`).
  - `concert-19-12-2026-full` (10 channels): `mic_1`/`Track 10` appeared, `mic_1` played `hat`,
    `Track 10` — `efir_mic`, `dro`/`efir_mic` were lost and clips doubled shifted by one — a
    positional `channels[i] → audioTracks[i]` mapping over 8 playback + 2 stale input tracks from
    a stale 2-input `inputTrackModel` (`createOrOpenEdit` seeded `studioDefault(2)`; the manifest
    model was ignored while the model was non-empty; the legacy 13-track layout with
    `rrsInputTrack`/`rrsInputFirstChannel` was never converted; `restoreLinkGroups` validated
    indices by name/position; `contains` role search confused `mic` with `efir_mic`).
  - Fix: clip ownership by `rrsStudioChannel` with exact/name/stem/role priority (`efir_mic` >
    `mic`, NFC/NFD), misplaced clips removed with a warning, geometry clamped with
    `preserveSync=true`, looped clips untouched, idempotent; `reconcileConcertTracks` converts
    legacy input rails to playback, removes only stale input tracks and inserts missing playback
    tracks in channel order with a unique `session.tracktionedit.bak-<UTC>` backup first
    (fail-closed if the backup cannot be created); the input model is adopted/repaired/replaced
    while preserving user input tracks (including the default `Track N`); link groups resolve by
    channel identity/role; `leadRole` written as the channel role; `persist=false` (`--verify`/
    `--export-context`) mutates nothing; `rebuildFromRecordingJson` takes unique edit/notes
    backups with rollback on failure, `--rebuild-from-record <concert-root>` can rebuild an
    unreadable edit without opening it first, GUI Rebuild button in the Inputs/Tracks panel.
  - Tests: unit `matchesChannelLayout` + inputs/repair (106 assertions); integration +10 (total
    **492**). Recovery steps for the owner's concerts and the read-only audit of the other
    `~/concerts` sessions — [`docs/HANDOFF_MIX_MASTERING.md`](docs/HANDOFF_MIX_MASTERING.md)
    §7.43. **The installed 0.1.4 build contains the bug — a new build with the fix and a
    reinstall are required.**

## [0.1.4-alpha] - 2026-12-25

Fifth alpha — Epic 9 (concert pipeline: record → mix → master) and Epic 8 (Arrangement UX),
EN/RU UI localisation and the out-of-app mixing mentor. `docs/STUDIO_SPEC.md` is **1.44.0**;
live status per epic stays in `docs/EPIC8_GAPS.md` / `docs/EPIC9_GAPS.md`.

Epic 9 markup stage — the studio now **authors** markers and regions (requirement FR-CM-8,
`docs/STUDIO_SPEC.md` §3.9.2, spec **1.14.4**): in the `Markup` list panel **and** by a drag on the
ruler. The headless mixing tooling is in as well (region export, JSON mix recipe, built-in effects,
track volume automation, export lock), and the first real concert was mixed with it. Owner acceptance
on a packaged build is still pending.

### Added

- **Render the marked regions** (`0f59bf9`): `--export-regions [<dir>]` (needs `--open-project`,
  refused together with `--verify`; default `<root>/studio/Renders`) and a per-row render action in the
  `Markup` panel — one shared path (`src/studio/RegionExport*`) over the existing `WavExport`, 24-bit
  WAV at the session rate. Names follow `RegionExportNaming` (`NN_<label>.wav`, Cyrillic/NFC kept,
  collisions `-2`…, an empty region is skipped with a warning); `raw/` is never touched.
- **JSON mix recipe, applied headlessly** (`0663c9a`): `--apply-mix <file.json>` — `version: 1`,
  `masterGainDb`, `tracks[{index, gainDb, pan, mute, solo}]`, `buses[{name, returnGainDb, plugins}]`
  (cue mix + return into master), `sends[{trackIndex, bus, levelDb, enabled}]`,
  `plugins[{trackIndex, vendor, name, optional}]`, `automation[{trackIndex, points[{time, db, curve}]}]`.
  Strict parser (`MixRecipe.h`): an unknown key is an error, 1-based track numbers are range-checked,
  every range is enforced, numbers must be real numbers; validation happens **before** the first
  mutation; re-applying a recipe is idempotent (bus by name, already-hosted plugin not duplicated); a
  required plugin that is missing writes nothing. The scan runs only when the recipe names an external
  plugin (`d42eeee`), and `--list-plugins` prints the plugin identities (`vendor | name | format`) a
  recipe is written against (`eadf6fb`).
- **8 built-in Tracktion effects** (`d79427d`, `a982e20`): `reverb`, `delay`, `chorus`, `phaser`,
  `eq` (4-band), `compressor`, `lowpass`, `pitchshift` — listed in the plugin browser and usable from
  the recipe as `builtin` + `params` (by id or exact name, the parameter's own units). `ir` is dropped
  — the pinned engine does not register it — and every catalogued id is verified to insert.
- **Track volume automation** (`75c4bae`): `automation[]` in the recipe and
  `Session::setTrackVolumeAutomation` / `clearTrackVolumeAutomation` / `getTrackVolumeAutomation` —
  one undo transaction per curve, points mapped through `decibelsToVolumeFaderPosition`, a later entry
  for the same track replaces the curve. Above +6 dB the fader ceiling applies (the schema accepts up
  to +12 dB).
- **Export lock** (`bd8bb3b`, `bfb5648`, `eadf6fb`): while any offline render owns the Edit (session
  export, stems batch, a Markup region render) the actions, shortcuts and transport refuse, the five
  panels that write to the Edit themselves are disabled (`EditActionLock.h` → `lockedPanels`: Inputs/
  Tracks, Markup, piano-roll, routing, plugins), a second render does not start, and a timed-out
  region render fails alone without writing anything.
- **A plain horizontal trackpad swipe pans the timeline** (`46f2549`, `src/ui/TimelineViewState.h`
  `timeline_view::wheelIntent` + `src/ui/MainComponent.cpp`): a two-finger horizontal gesture over the
  time axis (ruler or lanes) moves the view in time **without a modifier** — the trackpad's `deltaX`
  used to be ignored unless `Shift` was held. Vertical gestures keep scrolling the lanes, `Cmd`/`Ctrl`
  +wheel still zooms, `Shift`+wheel still pans on either axis, and nothing is intercepted outside the
  time axis (mixer, panels, scrollbar). The dominant axis wins and a **tie stays vertical**; a plain
  swipe must clear `1e-4`, so sub-pixel drift and a momentum tail do not pan; the pan reuses
  `panByWheel` (momentum included) and turns follow OFF with one status line note, not during a take.
- **Ruler drag for markers and regions** (`src/ui/Timeline.cpp` over `Session::beginMarkerDrag` /
  `updateMarkerDrag` / `endMarkerDrag`, hit-test in `src/ui/MarkerLayout.h`): a point marker's **flag**
  moves it, a **region's edges** resize it (the opposite edge stays put) and a **region's body** moves
  the whole region keeping its length. One drag is **one undo step, one save and one audit write at its
  end** — nothing is written while the drag is live; `Esc` rolls that single step back without creating
  a new undo step (the cancelled drag stays on the redo stack — known behaviour). The press keeps the
  **grab offset** (5 px capture zone, 3 px drag threshold), so the object never jumps under the cursor;
  a press that never moves past the drag threshold is still a **seek**, and the lanes keep their clip
  gestures. Cursors: `↔` over a region edge, `✋` over a flag or a region body.
- **`Markup` panel** (`src/ui/MarkerListPanel.{h,cpp}` over the pure `src/ui/MarkerListModel.h`):
  a list of markers/regions as **time / name / length** rows, opened from the toolbar. *Add marker*
  places a point at the playhead, *Make region* turns the current selection into a region, a row edits
  its name and time inline (**Enter** applies, **Esc**/focus loss cancels), a row deletes its marker
  (`Delete` only while the panel owns focus and a row is selected), and a click on a row moves the
  playhead. Seek/scrub on the empty ruler, the `FR-EXP-2` export selection (`Shift`+drag) and the 5 px
  flag click are unchanged.
- **Session authoring API**: `addMarker` / `addRegion` / `setMarkerName` / `setMarkerTime` /
  `removeMarker` — one `UndoManager` transaction per action, a refused edit sets `getLastError()` and
  changes nothing, a point marker is exactly one sample long, and a region needs at least one sample
  (one gate shared by the API and the panel).
- **Headless authoring flags**: `--open-project <dir> --add-marker <seconds>` and `--add-region
  <start:end>` author through the same API (seconds only). Each flag is one undo step; they are
  refused together with `--verify` (exit 2), and a malformed value exits 2 **before** the project is
  opened or written.
- **R6 mastering render and report** (`adb74ea`, `8ea9a25`): `WavExport::Mastering` maps 1:1 onto the
  engine's `Renderer::Parameters` — `shouldNormaliseByLUFS`, `normaliseToLevelDb` (default −13.5),
  `limitTruePeak`, `truePeakCeilingDb` (default −1.0), `ditheringEnabled` (off by default);
  `limitTruePeak` is the engine's gain hold-back, not a limiter. Every successful WAV render writes a
  sidecar `<name>.report.json` (`scope`, `region`, `scene`, `measured{integratedLufs, truePeakDb,
  samplePeakDb}` from the engine `te::LoudnessMeter`, `targets`, `masterChain` without the monitor-only
  plugins, `studioVersion`, `utcDate` UTC `…Z`). CLI: `--export-session <wav>`, `--normalise-lufs <x>`,
  `--true-peak <x>`, `--plain-render`, `--measure <file.wav>`. Master chain:
  `Session::insertMasterBuiltinPlugin` / `getMasterBuiltinPlugins` / `setMasterBuiltinPluginParameter`
  and `masterPlugins[]` in the recipe (inserted before the monitor limiter; FR-LIM-5 — the monitor
  limiter stays bypassed in every offline render, tested).
- **Range / stems / multitrack export** (`b06c660`, `f3ea9fb`): `--export-multitrack <dir>` (bit-exact
  raw slice of each track's source clips, `NN_<trackName>.wav`), `--export-stems <dir>` (processed
  pre-master stems, `--include-master` off by default, progress), the shared `--region <index|label>` /
  `--range <a:b>` selector (pure `ExportSelection.h`) and `--tracks 1,2,7`; GUI: the region row menu in
  `Markup` (`Export mix` / `Export multitrack…` / `Export stems…`), `TrackSelectDialog` with checkboxes,
  busy locks; `PluginBrowser` reports `Select a track first` and auto-selects the first audio track.
- **Region mix scenes** (`be29fa0`, `b22a2af`): a `MixRecipe` JSON per region (keyed by `markerId`)
  stored in the Edit (`rrsMixScenes`, one undo transaction) with the audit copy
  `<studio>/mix/regions/<markerId>.json`; `Session::setMixScene` / `clearMixScene` / `getMixScenes` /
  `getMixSceneRecipeJson` / `captureMixStateAsRecipeJson` / `applyMixSceneToSession`; `scenes[]` in
  `--apply-mix`; a region/stems render applies the region's scene through an RAII rollback
  (`--no-scenes`, `scene` in the report); `Markup` region menu: `Store current mix as scene`,
  `Apply scene`, `Clear scene`, `Copy scene`, `Paste scene here`, `Paste scene to same group`.
- **Per-track FX panel with `EffectGuidance`** (`dca0e55`, `3fd93f3`): `src/ui/FxPanel.{h,cpp}` — an
  in-window overlay for one track's chain (built-ins + hosted; `Add built-in` / `Remove` / `Edit`) with
  parameter sliders in human units and a guidance bar (typical zone, red outside it, neutral tick,
  reset, tooltip); `src/ui/EffectGuidance.h` — pure catalogue of the 8 built-in types (scales
  `Linear` / `GainToDb` / `InverseRatio` / `Percent`, typical/neutral in raw units, fallback); one undo
  transaction per change, a drag gesture is one undo + one save, `persist=false` respected.

- **Live region scenes** (`58f0a49`, `ea6a72a`): the active region follows the playhead (`regionAt`,
  half-open `[start, end)`) or the `Markup` click; switching regions auto-saves the previous region's
  edits into its scene (when the mix differs) and applies the new region's scene — or the captured base
  mix; edits auto-save after an 800 ms debounce; a removed region keeps its live scene state.
- **Fader trims the track volume automation** (`e368593`, `bec17cf`): `Session::offsetTrackVolumeAutomation`
  moves every point of a track's volume curve by the same dB (clamped −60…+12 dB, shape and time kept);
  a fader drag over a curve is **one gesture** — one undo transaction, one save on mouse-up, no
  `restartPlayback()` per move — and works during playback. `automation: [{trackIndex, points: []}]`
  in a recipe now clears the track's volume automation; `persist=false` is honoured by clear/set/offset.
- **Epic 8 — Arrangement UX** (`docs/EPIC8_GAPS.md`, `docs/MANUAL_TEST_EPIC8.md`):
  phase 1a/1b — device panel → collapsible left sidebar, manual mixer collapse, lane-height
  floor 56 px + vertical scroll + 56/72/96 preset, in-lane arm/mute/solo, input selector and
  mini level indicator; phase 2 — clip waveforms from the engine's `RecordingThumbnailManager`;
  the input-routing & recording-semantics package; phase 3a/3b — latency / XRUN / CPU runtime
  diagnostics in a compact status strip and active input channels in stable L/R meter pairs;
  phase 4 — follow gate, seconds-grid snap and ruler zoom controls; phase 5a/5b/5c — loop
  range/playback core + record-pass safety, the loop band in the ruler with gestures and a
  record-while-looping guard, and punch-in/out with auto-stop. **Loop-record is deferred**
  (decision A); manual acceptance `[3]`/`[4]`/`[5]` is pending.
- **Epic 9 — concert pipeline** (`docs/EPIC9_GAPS.md`, `docs/PLAN_MIX_MASTERING.md`): read-only
  import of `concert-master` sessions (R1, accepted on `lissa-day-041226`); the native
  `cm`-compatible 18–32-channel recorder with `record.json` v3 / `journal.jsonl` / 48 kHz
  24-bit WAVs (R2-A); the Inputs/Tracks model with overdub takes, `Monitor` and trim (R2b);
  timeline zoom/follow and `--bench-project` (R3); per-track stereo meters, the master output
  protection, stems selection, gain staging, the input `MON` bus and the routing model with
  presets (R4/R4b, partial). The recording soak gate (`docs/RECORDING_SOAK.md`) has **not**
  been passed, so live concerts stay on `cm-record`.
- **EN/RU UI and engine-error localisation** (P0.5 / P0.5b): all user-facing GUI strings go
  through a `TextKey` catalog with a Russian translation and the `ui.language` setting; engine
  messages stay canonical English and are localised at the UI boundary through
  `EngineStatusText` and the `Engine_*` catalog (395 keys, RU argument dictionary). Manual
  check — `docs/MANUAL_TEST_I18N.md` §8 (pending).
- **Mix data v3, FX windows, buses and `mix.json`** (P0 / P1 / P3, `docs/MANUAL_TEST_P1.md`,
  `docs/MANUAL_TEST_C4.md`): plugin-editor window/scroll fixes and draggable/resizable in-app
  windows; `MixRecipe` v3 scenes as exact snapshots, multi-clip / double-track `clipEdits`,
  per-plugin bypass and plugin settings/chain copy/paste; mixer buses/sends/return, the master
  section with the master chain and live LUFS/TP meter, `mix.json` Save/Load in the GUI and
  scene badges. Concert prep: `Open` a session without recording (`FR-CAP-28`), 0.1 dB faders
  (`FR-MX-9`), mono VU (`FR-MET-1`) and retake/collapse (`FR-CAP-29`, `FR-MX-10`).
- **Automation P2-1 / P2-2** (`docs/UX_AUTOMATION.md`, `docs/MANUAL_TEST_P2.md`): `MixRecipe` v4
  (`panAutomation[]`, `masterAutomation`, `pairAutomation[]`), per-track
  `read/touch/latch/write` modes and write-on-move passes (one undo `Automation pass` + one
  save), the automation lane UI (track lane + master lane, Bézier points, snap); then
  plugin-parameter automation (`MixRecipe` v5 `pluginAutomation[]`, track/bus/master scope,
  FX-panel parameter rows and plugin lane) plus the P2-2 review dedup refactor.
- **Mastering P4** (`docs/MANUAL_TEST_P4.md`, `docs/UX_AB_REFERENCE.md`,
  `docs/UX_MASTERING_SETTINGS.md`): master LUFS-M meter, background render report with
  `masterChain[].version` / `ok` / `measureError`, hardened export CLI validation, `--tracks`
  selection, progress/Cancel, NFC and ±1 ms, the reference A/B model, streaming plugin and
  `MIX↔REF` panel, and per-session mastering targets with a settings dialog.
- **P5-0 / P5-3.1 mono check** (`docs/MONO_CHECK.md`, `docs/MANUAL_TEST_P5.md`): ADR 0006 and
  the mono-check contract; folded-mono measurement (`monoSumIntegratedLufs`,
  `monoSumTruePeakDb`, `deltaStereoMonoLu`) in `--measure` JSON and `.report.json`; P5-1
  on-site plugin checks (candidates not approved) and P5-2 own mono-safe plugin in the separate
  `raw-radio-studio-stereo` repository (not bundled).
- **R7 mentor v1, out-of-app** (`docs/MANUAL_TEST_AGENT.md`): `context.json` export, the
  `opencode` skill with a read-only agent under `mentor/opencode/`, and the context verifier
  `scripts/check-mentor-context.py` (FR-MM-16 partial; an in-app Assistant remains out of
  scope, NG12).

### Changed

- **A mixer strip in playback shows the track's output** (`110747d`): `MixerStripMeter::readStrip`
  paints `peekTrackMeter` unless the strip is an input that is **armed on a mapping the device really
  covers** (`layout != None`, inputs opened, `getTrackInputProblem()` empty) — only then does it paint
  the live hardware input with its trim. Concert sessions no longer show "busy" input strips while
  playback is what you hear; the master bus is untouched.
- **An arm the engine refuses no longer lies**: the model's `armed` is rolled back together with every
  track on the same dead input, and the status line reports the planner's own reason
  ("Input channel 2 is not available: the current device has only 1 input."). An asynchronous device
  rebuild is not a refusal.
- **Concert input numbers follow the manifest**: `StudioProject` reads `channels[].hardwareInput` and
  the concert preset builds the rails over the real 1-based device channels, so a console feeding
  `1..10, 14` keeps `efir_mic` on input 14 (engine index 13) and the channel plan opens 14 channels on
  an 18-channel card. A model stored by the old identity preset is re-pointed on open (idempotent, only
  when the model is provably that preset's output).
- **`studio/notes.json` now audits the marker set of the Edit**, not the import: `markers` follows
  every authoring action, the manifest's `edits.markers` is kept as the `importMarkers` snapshot, and
  `markersWrittenAt` is a real UTC stamp.
- `Session::getMarkerRevision()` is separate from the session identity (`sessionSerial` no longer moves
  on authoring): the timeline's marker cache is keyed on the revision, which also bumps on undo/redo
  and on close. A live drag repaints through it (not through a change message), so the mixer and the
  `Markup` rows are not rebuilt at mouse-move rate.
- `--verify` accepts a marked-up session: every *import* marker must still be present with the same
  kind and start **and end** within one frame (the label is not compared), and extra authored markers
  are fine.
- **GUI session/region export uses the mastering defaults** (normalise to −13.5 LUFS, −1.0 dBTP
  ceiling, no dither) instead of the plain render; `--plain-render` keeps the old path (`adb74ea`).
- **`lockedPanels` is six now** — the FX panel (`fx`) joins the panels disabled while a render owns the
  Edit (`dca0e55`).
- **New mix scenes are stored as v3 full snapshots** (`docs/PLAN_STUDIO_LEVEL.md` P1-3): exact
  plugin chains (`pluginsExact`), per-plugin `enabled`, `clipEdits`; older 0.1.3 builds reject a
  `version: 3` scene, so migration is explicit (`Store current mix as scene`) and v1/v3 scenes can
  coexist in one concert.

### Fixed

- **Concert recorder reliability (`FR-CAP-30` / `FR-CAP-31`)**: prealloc growth reserves only the
  delta and the prealloc tail is released on finalize/reclaim (best effort with a warning); a
  concert take locks channel stop/undo/redo/routing edits while the recorder is active
  (`Concert_ChannelLockedStatus`).
- **Native plugin editor drawn outside its frame** (P0-1, `docs/MANUAL_TEST_FX_WINDOWS.md`) and
  in-app window drag/resize/persist (P0-2/P0-3).

### Infrastructure

- **CI runs on self-hosted runners and is optional** (`b92f9f3`, `651e41a`, `452d3d0`; policy
  `1060cc2`/`ba698b6`): both legs of `.github/workflows/ci.yml` run on the project's own machines —
  the Linux jobs (`build` + package, `asan`, `release`) on the 105 box (`[self-hosted, linux, x64]`,
  user systemd service, `--parallel 12`), the macOS job on the Mac (`[self-hosted, macos]`,
  LaunchAgent, `nice -n 10 --parallel 8`, **no `taskpolicy -b`**). GitHub is only the orchestrator:
  `workflow_dispatch` or a `v*` tag, never PR/push to `main`; CI is **not** a merge or acceptance gate
  (the canonical gate is the local Release + ASan `ctest`). Both jobs **verify** the pre-provisioned
  toolchain instead of `apt-get`/`brew install` (no `sudo` on the 105 runner), and there is no
  `actions/cache` — ccache lives on the runner disk (`$HOME/.cache/ccache`, 10G macOS / 5G Linux;
  `~/.cache/ccache-asan`, 5G), with `CCACHE_DIR` set from `$GITHUB_ENV` in a step. The macOS leg has
  no `Xcode.app` (Command Line Tools only) and runs the **fast, device-free test set only**
  (`raw_radio_studio_tests`, `raw_radio_studio_concert_check_helpers`, `raw_radio_studio_ui_ascii`,
  `--timeout 600`); the full `ctest` and ASan are Linux-only. A warm-ccache run (`49495080809`) took
  macOS **1m47s**, Linux **5m17s**, ASan **5m36s**.

### Known limitations

- A drag past the window edge stops at the edge (no auto-scroll); a region narrower than 10 px is
  grabbed by its edges only; a region that starts left of the visible window cannot be grabbed by its
  left edge; the `Markup` panel shows the new time after the release.
- A **first** import of a concert project without `studio/` still seeds the two-input studio default
  before the concert tracks exist, so the manifest's hardware numbering does not reach that first
  open (follow-up).
- Manual acceptance on packaged builds is pending for Epic 8 (`docs/MANUAL_TEST_EPIC8.md`
  `[3]`/`[4]`/`[5]`) and for P2/P4/P5/R7 (`docs/MANUAL_TEST_P2.md`, `docs/MANUAL_TEST_P4.md`,
  `docs/MANUAL_TEST_P5.md`, `docs/MANUAL_TEST_AGENT.md`); loop-record is deferred (decision A), the
  recording soak gate (`docs/RECORDING_SOAK.md`) is not passed, and an in-app assistant is out of
  scope (NG12).

## [0.1.3-alpha] - 2026-10-15

Fourth alpha — makes the first take crash-safe, seeds the `CHANGELOG.md`, and adds
an ASan test gate plus automated tag releases.

### Added

- **ASan gate** (`-DRAW_RADIO_STUDIO_ENABLE_ASAN=ON`): the app and both test
  binaries build with `-fsanitize=address` (the pinned JUCE/Tracktion submodules
  stay uninstrumented) and CI runs the whole suite through `ctest` with a single,
  narrow LSan suppression for an upstream one-shot fontconfig allocation; any
  real leak still fails the gate.
- **Release automation** in CI (`.github/workflows/ci.yml`): pushing a `v*` tag
  now builds, checksums (sha256 `checksums.txt`) and publishes the release
  artifacts to a GitHub Release (`-alpha`/`-beta`/`-rc` tags become pre-releases).
  Previously releases were created by hand.
- **AGPLv3 compliance set is embedded in every artifact** — `LICENSE`, `NOTICE`
  and the verbatim third-party texts under `LICENSES/` now ship in the `.dmg`
  (volume root), the `.deb` and the AppImage
  (`usr/share/doc/raw-radio-studio/`). `NOTICE` referenced `LICENSES/*` that
  were not actually shipped before.
- **Linux install notes** (`packaging/linux/INSTALL.txt`), covering the `.deb`
  and the AppImage, the FUSE 2 caveat on Ubuntu 24.04 (`libfuse2t64`) and the
  no-FUSE `APPIMAGE_EXTRACT_AND_RUN=1` bypass.

### Changed

- The macOS artifact filename now carries its architecture
  (`raw-radio-studio-<version>-macos-arm64.dmg`) instead of implying a
  universal build; only the built architecture is labelled.
- `CONTRIBUTING.md` build/test sections updated to match reality (submodules,
  build paths); the CI ASan job runs the whole suite via `ctest` with no extra
  env.

### Fixed

- **The first take is no longer lost on a crash.** A crash before Tracktion's
  first ~6 s flush left a 0-sample WAV header over real payload; the header is
  now repaired/finalised on write, shrinking the loss window from ~6 s to ~1 s.
- **Recovery keeps data**: 0-sample / broken WAVs are repaired before reading
  instead of being silently dropped, and every skip is recorded (name + reason).
- Recovered takes are routed back to their original track (by the
  `_<track>_Take_` name infix) instead of piling onto track 0 by mtime.
- A clean exit no longer leaves a parasitic "unsaved version found" recovery
  prompt.
- Quitting (Cmd+Q / window close) now runs the shared Save/Discard/Cancel guard
  instead of discarding unsaved work.

### Notes

- Remaining Epic 6 work (Sparkle 2 appcast for macOS, AppImageUpdate/zsync for
  Linux, macOS notarization) is tracked in
  [`docs/EPIC6_GAPS.md`](docs/EPIC6_GAPS.md).

## [0.1.2-alpha] - 2026-10-09

Third alpha — adds **Epic 3** (plugins, routing, cue mixes, stems) and **Epic 4**
(editing), plus a large batch of fixes and UI work.

### Added

- **Plugins**: VST3 (default) + LV2 (opt-in) + AU (macOS); out-of-process
  scanning, plugin browser, editor window, and persistence in the project. The
  insert list is effects-only (instruments/panners are rejected gracefully
  instead of silencing the session).
- **Plugin presets**: save/load a plugin's state to named user presets.
- **Routing**: aux send/return, submix folder tracks, per-track output
  assignment.
- **Software cue mixes**: independent per-performer monitor mixes.
- **Exports**: per-track + master stems (24-bit) and region export (Shift-drag
  on the ruler).
- **Editing**: move/trim/split/duplicate/loop/delete clips; fade-in/out and
  crossfades; time-stretch (MIT Signalsmith Stretch); undo/redo; clip snapping
  (Alt to bypass); resize/fade cursors; synced playhead.
- **UI**: RAW Radio theme, Phosphor icons, icon-only buttons, new vinyl app
  icon, uniform clip height, remembered last save/export directory.

### Fixed

- Export no longer interrupts playback/monitoring (playback context restored).
- Metronome/count-in are per-session and honoured at record start.
- Meter scale is −60…0 dBFS; faders reshaped; Stop keeps the playhead position.

## [0.1.1-alpha] - 2026-10-08

Second alpha — adds **Epic 3** (plugins, routing, cue mixes, stems) plus fixes
and UI work since `v0.1.0-alpha`.

### Added

- **Plugin hosting**: VST3 (default, LV2 opt-in, AU on macOS), out-of-process
  plugin scanning, plugin browser (scan/search), insert on a track, plugin
  editor window, and persistence in the project.
- **Plugin presets**: save/load a plugin's state to named user presets.
- **Routing**: aux send/return busses, submix folder tracks, per-track output
  assignment.
- **Software cue mixes** (independent per-performer monitor mixes) — closes the
  Epic 2 hard gap.
- **Stems export**: per-track stems + master (24-bit).
- **Region export**: Shift-drag on the timeline to select a range and export
  just that region.
- **Transport**: Stop keeps position; dedicated "go to start" button.
- **Recording**: per-track input TRIM + take normalize; the record track's
  previous take is muted during a new take.
- **UI**: RAW Radio theme (brand accent), Phosphor icons, icon-only buttons with
  tooltips, new app icon (vinyl record).

### Changed

- **Mixer**: per-track/master fader/pan/mute; faders reshaped; export now
  matches playback (master chain included).
- **Meters**: smoothed ballistics (no flicker), −60…0 dBFS scale.

### Fixed

- Count-in / metronome are per-session and honoured at record start.

## [0.1.0-alpha] - 2026-10-07

First alpha — **Epics 0–2** delivered. Open-source (AGPLv3), tracking-first DAW
for macOS 12+ and Ubuntu 24.04+, built on Tracktion Engine + JUCE (C++20).

### Added

- **Recording**: record 1..N tracks with device-agnostic per-track input mapping
  (mono/stereo/N, any channel count); multitrack recording + overdub; per-track
  record-arm.
- **Mixer**: per-track fader/pan/mute/solo plus master fader/pan/mute; per-track
  and master metering (peak/clip).
- **Count-in / metronome** (kept out of exports).
- **Import** backing tracks (WAV/AIFF/FLAC/MP3/OGG) — playback only.
- **Monitoring** (mono inputs centered) and 24-bit WAV export at the session
  rate.
- **Projects**: native save/open + autosave + crash recovery; Close Project with
  an unsaved-changes guard.
- **Devices**: device selection with independent Input/Output (works with
  input-only mics).
- **Build/CI** (Epic 0): C++20 + pinned JUCE/Tracktion submodules; macOS +
  Ubuntu CI producing unsigned `.dmg` / `.deb` / `AppImage`.

[Unreleased]: https://github.com/raw-radio/raw-radio-studio/compare/v0.1.9-alpha...HEAD
[0.1.9-alpha]: https://github.com/raw-radio/raw-radio-studio/compare/v0.1.8-alpha...v0.1.9-alpha
[0.1.8-alpha]: https://github.com/raw-radio/raw-radio-studio/compare/v0.1.7-alpha...v0.1.8-alpha
[0.1.7-alpha]: https://github.com/raw-radio/raw-radio-studio/compare/v0.1.6-alpha...v0.1.7-alpha
[0.1.6-alpha]: https://github.com/raw-radio/raw-radio-studio/compare/v0.1.5-alpha...v0.1.6-alpha
[0.1.5-alpha]: https://github.com/raw-radio/raw-radio-studio/compare/v0.1.4-alpha...v0.1.5-alpha
[0.1.4-alpha]: https://github.com/raw-radio/raw-radio-studio/releases/tag/v0.1.4-alpha
[0.1.3-alpha]: https://github.com/raw-radio/raw-radio-studio/releases/tag/v0.1.3-alpha
[0.1.2-alpha]: https://github.com/raw-radio/raw-radio-studio/releases/tag/v0.1.2-alpha
[0.1.1-alpha]: https://github.com/raw-radio/raw-radio-studio/releases/tag/v0.1.1-alpha
[0.1.0-alpha]: https://github.com/raw-radio/raw-radio-studio/releases/tag/v0.1.0-alpha
