# raw-radio-studio — Technical & Product Specification

> **Status:** Living document — versioned in git, changes via Pull Request only. This is the frozen
> baseline of settled product decisions; the ADRs in [§12](#12-decisions-baseline-adr-style-table) are the
> authoritative record of *what* was decided and *why*. Anything not marked as a hard requirement is a
> target and may move.
>
> **Document version:** 1.47.1
> **Last updated:** 2026-12-29 (**delivery note: 0.1.9 polish — punch close/coverage safety
> (N1–N6), reopen minors, automation nits, CI LAME guard; patch-level, no requirement text
> amended, no requirement IDs added — status notes only**): merge **`d12f43c`** (`merge: 0.1.9
> polish — punch close/coverage safety (N1–N6), reopen minors, automation nits, CI LAME guard`;
> branch `fix/post-0.1.8-polish` from `main` `5dad2f9`: `1c43257` + `f83da62` + `4d89396` +
> `6826b2f`; **14 files, +1634/−164**). Owner-facing behaviour:
> (1) **punch close saves the take** — `Session::close()` on a rolling punch calls
> `pollModelRecording()` + `finishPunchPrep()` before `edit.reset()`, keeps the take record and
> the take clip, and clears `modelTakeActive` (no muted window on disk without a replacement,
> no take clip without a recording); Discard in `confirmUnsavedChanges` during a recording keeps
> the take (data priority, documented in `MainComponent.cpp`);
> (2) **per-track coverage** — `PunchTakeSpan::trackItemID`; a take of one track no longer
> restores the mutes of another track's window (a full take on a track keeps the mutes, a
> partial take restores only that track's uncovered tail/prefix); the duplicate path writes the
> span;
> (3) **junk policy** — punch junk threshold `max(1e-6, minClipSeconds)`; a zero-length
> non-punch take (`≤1e-6`) is still dropped, a tiny non-zero non-punch take is kept;
> (4) **reopen of recording sessions** — matched manifest rows keep per-track fields
> (`volumeDb/pan/armed/takes/nextTake/engineItemID/name`, except `index/inputHardware`); on a
> hardware-only match the manifest name stays the manifest role (a user rename is reset),
> `armed` is not carried, `engineItemID` only binds a live engine track with the same hardware
> not already claimed by another row; `enabled/armed/role` from a stale model are applied only
> to non-manifest inputs; the seed name becomes stale only when it matches the stale model's
> row (hardware fallback for `Track N` kept — Tracktion resets the name);
> (5) **automation nits closed** (C1–C8: single `getPairAutomation` in the gesture begin,
> readout-cache reset on parameter/fx-target/track change, single hit-test per click
> (`decideCurveBandMouseDown(const CurveBandHit&)`), pair fallback compares with each member's
> current curve and clears `bypass=false` on the matched member, dead `shapeHandleSideName`
> removed, in/out tie-break documented + unit-tested (incoming), hover highlight compares
> `selectedPoint`, pure `shapeHandleDragSelectedPoint`/`shapeDragPreviewPoint` + unit);
> loop m1 (no-op loop test: no dirty/no undo), m2 (`!(abs(...) <= eps)` → NaN is a change),
> `Alt`-hover handle cursor (move) in the loop band;
> (6) **MP3/CI** — `make-deb.sh` single `REPO_ROOT`; the MP3 true-peak warning shows only after
> a successful render start (race documented); `setMp3TruePeakCeilingOverrideForTests` under
> `RRS_STUDIO_TEST_HOOKS` makes forced-warning/no-warning/real branches deterministic;
> `scripts/check-lame-bundle.sh` runs in CI (build on mac/linux + asan; `grep -c` instead of
> `grep -q` — no SIGPIPE false negative under `pipefail`; empty `find` → exit 1).
> **Review:** round 1 `approve with comments` (no blockers/majors) → `6826b2f` → delta
> **`approve`** (residual nits: `bd.engineItemID` test check weaker; manifest-row rename resets
> to the manifest role on a hardware-only match — reflected here/changelog; `check-lame-bundle.sh`
> «tool missing» indistinguishable from «no matches» — pre-existing; B4 name branch; C7
> cosmetics). **Gates on `6826b2f`:** Mac fast-set **3/3** (unit **324**); `check_ui_ascii.py
> src --i18n` OK; `add_test=12`; Linux 105 Release **12/12** (534.29 s; unit 324, integration
> **513**); ASan **12/12** (649.07 s; 0 ASan/LSan); targeted Release: `punch*` 37/1052,
> `recording session reopen*` 7/493, `automation:*` 46/2509, `*MP3*` 6/312. **Owner decisions
> (2026-12-29):** 0.1.6/0.1.7/0.1.8 accepted on the installed builds; Epic 10 (devices)
> postponed; loop-record deferred; XR18 two-pass; knowledge hub stays on EN markdown files;
> temp cleanup done (~170 GiB free; rollback 0.1.6/0.1.7 kept). Docs: `EPIC8_GAPS.md` phase 5,
> `EPIC9_GAPS.md` §5.4z15, `MANUAL_TEST_EPIC8.md`/`MANUAL_TEST_P2.md`, `HANDOFF_MIX_MASTERING.md`
> §7.48/§1/§11, `HANDOFF_NEXT_SESSION.md` §0, `AUDIO_PLAYBOOK.md`, `DEV_PLAYBOOK.md`,
> `docs/README.md`, `CHANGELOG.md` `[0.1.9-alpha]`; spec changelog `[1.47.1]`.
>
> **Last updated (previous),** 2026-12-28 (**delivery note: automation lane — two Bézier handles (incoming +
> outgoing) per selected point; no requirement text amended, no requirement IDs added — FR-AUT-6
> note**): merge **`3b8f2a5`** (`merge: automation lane Bezier handles — incoming + outgoing per
> point (TE single-scalar segment shape)`; branch `fix/automation-bezier-handles` from `main`
> `97e0e59`: `53bac24` `fix(ui): two Bezier handles (in/out) per selected automation point`; **6
> files, +691/−58**: `src/ui/AutomationLaneLayout.h`, `AutomationLaneModel.h`,
> `MainComponent.{h,cpp}`, `tests/test_studio.cpp`, `tests/test_integration.cpp`). Owner bug on
> 0.1.7: an automation lane showed only one whisker on the selected point and the right point's
> curve could not be edited — "basic Bézier curve functionality". Root cause: Tracktion's
> `AutomationCurve` stores **one** scalar `curve` (−1…+1) per point (the shape of the segment to
> the next point); the UI drew and hit-tested only the selected point's outgoing handle
> (`index+1 < size`), so the right end of a segment had no handle. Fix: `ShapeHandleSide
> {incoming, outgoing}` + `shapeHandleReferences`/`shapeHandleCurvePointIndex`; an in-handle
> edits the **previous** point's `curve` (segment left), an out-handle edits its own (segment
> right); both ends of one segment map to the same engine scalar and are drawn in sync (TE keeps
> no independent in/out tangents — engine limitation); a selected interior point shows 2 diamond
> handles, the first only out, the last only in, a single point none; positions come from the
> engine `getBezierHandle` of the segment; `shapeHandleHitInfoAxis` returns the nearest handle
> (in/out); `hitTestCurveBand`/`decideCurveBandMouseDown` carry `shapeSelectedPoint`/`shapeSide`
> and keep the point → handle → band priority shared by hover/mouse-down/double-click/cursor/
> tooltip; `curveForShapeHandleDrag` (sign/scale/clamp as before: 50 px = 1.0, −1…+1); paint
> draws up to 2 handles of the selected point; drag takes owner/side from the hit test (in →
> owner = prev.curve, preview in sync with the curve); **one undo `Curve shape`**; double-click
> on an in-handle → Linear (owner = previous point); `Esc`/outside click/selection change/lane
> switch clear the drag state; pair/plugin/master lanes go through the common path. **Review
> (`code-reviewer`): `approve with comments`** (no blockers/majors; minors — not blockers: dead
> `shapeHandleSideName`; the "1 point → no handles" integration check uses stale coordinates
> (vacuous, covered by the unit test); the `MainComponent` wiring (selectedPoint = dragPoint+1
> for in, preview) is not covered by tests; hover highlight does not compare selectedPoint
> (cosmetic); the in/out tie-break at coincident positions is always incoming (undocumented)).
> **Gates on `53bac24`:** Mac fast-set **3/3** (unit **323 / 280 851**); Linux 105 Release
> **12/12** (501.98 s); ASan **12/12** (635.41 s), targeted `automation:*` 45/2480, new
> integration ASan 56/56; `add_test=12`; `check_ui_ascii.py src --i18n` OK (no new strings — uses
> `Auto_ShapeHandleTip`). Docs: `UX_AUTOMATION.md` §8.3, `MANUAL_TEST_P2.md` §3d `[2-1d]`,
> `EPIC9_GAPS.md` §5.4z14, `HANDOFF_MIX_MASTERING.md` §7.47/§1/§11, `HANDOFF_NEXT_SESSION.md` §0,
> `docs/README.md`, `USAGE.md`/`USAGE_RU.md` §13; changelog `[1.47.0]`. **Owner decisions
> (2026-12-27/28):** 0.1.6 (auto-lane UX fix + pair trim) and 0.1.7 (MP3 export) accepted on the
> installed builds; 0.1.8 installed — awaiting acceptance; **Epic 10 / external devices (XR18
> devices) postponed** (FR-RTM-15 stays cancelled; spec to be updated on Epic 10 start: D36/ADR
> 0008, `xr18_wet_pass.py` TODO, curated plugin set + closed freeware postponed with Epic 10);
> **loop-record deferred** (owner records takes as clips: `Record` from the cursor = new clip-take
> `<session>_<track>_Take_<n>.wav`, previous ones kept; `dupe` track from the same input);
> **XR18 scheme: two-pass — 4 FX on record + 4 FX on track work/export**, multi-pass reamping
> optional later (`docs/AUDIO_PLAYBOOK.md`, `docs/presets/xr18-master-chain.json`).
>
> **Last updated (previous),** 2026-12-27 (**delivery note: MP3 export in the studio — LAME 3.100 (LGPL,
> shared lib), ID3v2.3, verified 320 kbps CBR companion for mix renders; NG11 rewritten, FR-MM-13
> and FR-MST-7 revised, new FR-MST-8 and D35, NFR-L-6**): merge **`fe4632f`** (`merge: MP3 export
> in the studio — LAME 3.100 (LGPL, shared lib), ID3v2.3, verified 320 kbps companion for mix
> renders`; branch `feat/mp3-export` from `a9415cd`: `25f56aa` (build: vendor LAME + licences +
> packaging + REBUILD guide) + `f13d01a` (feat: ID3v2.3, `LameEncoder`, `Mp3Export`,
> `ExportSettings`) + `ac9902d` (feat: `RegionExport`/CLI/GUI) + `ef4bff4` (review fix); **90
> files, +33122/−118**). **(1) LAME 3.100 vendored** in `third_party/lame/` (LGPL-2.0-or-later;
> encoder only — `libmp3lame/`, `include/lame.h`, portable `config.h`; `mpglib/`/`frontend/`/
> `i386/`/`vector/*.c` excluded, `HAVE_MPGLIB` undefined) as a separate shared library target
> `raw_radio_lame` (`libmp3lame.0.dylib` in `.app/Contents/Frameworks` with `@rpath`; `.deb`
> `/usr/lib/raw-radio-studio/libmp3lame.so.0`; AppImage `usr/lib/`), guard
> `scripts/check-lame-bundle.sh` in make-dmg/deb/appimage; licence texts `LICENSES/LAME-LGPL-2.0.txt`,
> `LICENSES/LGPL-2.1.txt` (`gain_analysis`), `LICENSES/LAME-LICENSE-NOTE.txt`; `NOTICE`,
> `DEPENDENCIES.md`, `docs/REBUILD_WITH_LAME.md`; About EN/RU line; lawyer verdict GO with
> conditions — all conditions closed. **(2) ID3v2.3** writer/reader (`Id3Tags`): allowlist
> `TIT2, TPE1, TPE2, TALB, TRCK, TYER, TCON, COMM`, Latin-1 (enc 0) for ASCII, UTF-16LE+BOM (enc 1)
> otherwise; **tag header synchsafe, frame sizes plain uint32 BE (v2.3)**; no padding/TSSE/time;
> validation (empty skipped, control chars, ≤255, year 4 digits, track ≤ total). **(3)
> `LameEncoder`/`Mp3Export`:** 320 kbps CBR (`vbr_off`), joint stereo (mono → mono), quality 2,
> `bWriteVbrTag=0`, auto-ID3 off; rate follows the WAV for 32/44.1/48 kHz, >48 kHz resampled to
> 48, <32 kHz refused; encoding from the **mastered temp WAV** (after `masterPlugins[]`/`masterGainDb`,
> master bus and R6 `normaliseByLUFS`/`limitTruePeak`; monitor limiter not in the render);
> verification — `juce::MP3AudioFormat` decode, full MPEG-1 Layer III frame scan (CBR 320 / rate /
> channels), duration window `[WAV, WAV + 2 frames]` + exact LAME formula (576 + endPadding ∈
> [576,1727] ⇒ excess ∈ [1152,2303]) — and engine-meter measurement for the report; any
> codec/decode/verify failure → nothing installed. **(4) `ExportSettings` + `Session`:** root
> property `rrsExportSettings` `{mp3Enabled, tags{title,artist,albumArtist,album,genre,year,comment}}`
> in `.tracktionedit`; **missing property → `mp3Enabled=true`** (MP3 on by default for mix
> renders — owner decision); one undo `Export settings` + save; not in recipe/scenes/notes; tags
> validated only when enabled. **(5) Report/names:** optional `mp3 {file, bitrateKbps:320, cbr:true,
> sampleRate, channels, tagVersion:"ID3v2.3", sizeBytes, durationSeconds, measured{…},
> truePeakOverCeilingDb, warning?}`; TP warning only when the ceiling is active
> (`normaliseByLUFS && limitTruePeak`); WAV-only report byte-compatible; atomic WAV+report+MP3
> install with rollback; `<name>.wav` + `<name>.mp3`; regions `<NN>_<label>.wav/.mp3` (single GUI
> region N → `TRCK N/N`). **(6) CLI:** `--mp3`/`--no-mp3`/`--mp3-tags <json>` (`title` forbidden
> with `--export-regions` → exit 2; not with `--verify`; bad JSON/year → exit 2 before render;
> conflict → exit 2); precedence CLI > session > default(true); stems/multitrack/`--selftest-midi`
> and A/B measurement stay WAV only. **(7) GUI:** `Export settings…` dialog (Markup menu; 440×384;
> toggle `Also write MP3 (320 kbps) with mix exports` default ON + 7 tag fields; Reset/Cancel/OK;
> validation; disabled while busy/no Edit); `Export mix`/`Export WAV`/`Export region` write
> WAV+MP3+report; status `Encoding MP3...`; invalid tags → warning `MP3 skipped: invalid export
> tags: …` (never a silent drop). **Review (`code-reviewer`):** round 1 `changes requested` (B1
> synchsafe frame size instead of plain v2.3; B2 GUI single region №2+ failed `trackTotal`; M1
> `--mp3-tags title` ignored with `--export-regions`; minors) → `ef4bff4` → delta **`approve`**
> (residual minors: USAGE/CHANGELOG — this commit; AppImage rebuild before release). **Gates:**
> Mac fast-set **3/3** (build 1120 s), dmg smoke OK; `check_ui_ascii.py src --i18n` OK;
> `add_test=12`; Linux 105 Release full `ctest` **12/12** (529.46 s), unit **322 / 280 794**,
> integration **500**; ASan full `ctest` **12/12** (637.80 s, 0 ASan/LSan), targeted 6/6+6/6; deb
> + guard OK; AppImage smoke predates guard wiring (rebuild before release — `devops`). Docs:
> `USAGE.md`/`USAGE_RU.md` §21, `MANUAL_TEST_MP3.md`, `PLUGIN_SET.md` §6, `EPIC9_GAPS.md` §5.4z13,
> `HANDOFF_MIX_MASTERING.md` §7.46/§1/§11, `HANDOFF_NEXT_SESSION.md` §0, `docs/README.md`,
> `adr/0007-mp3-encoding-lame.md`; changelog `[1.46.0]`.
>
> **Last updated (previous),** 2026-12-27 (**delivery note: automation lane UX fix (baseline/readout, value
> snap, Bezier handle drag) and linked-pair fader/pan/wheel automation trim (FR-MX-4 partial);
> no requirement text amended, no requirement IDs added — FR/NFR unchanged**): merge
> **`8b836d4`** (`merge: automation lane UX fix (baseline/readout, value snap, Bezier handle
> drag, linked-pair fader trim)`; `--no-ff --signoff`; branch `fix/automation-lane-ux` from
> `main` `bf29413`: `53f274e` `fix(ui): automation lane baseline, value snap/readout and Bezier
> handle drag` + `0dce37b` `fix(mixer): trim linked-pair curve from member fader/pan/wheel
> (FR-MX-4)` + `44ef266` `fix(review): pair gesture in-place from base, lane hover/readout and
> hit-test cleanups`; **10 files, +1480/−165**). Owner bug reports on 0.1.5 (`c0e30bd`): (1) an
> empty volume-automation lane showed no curve/level → dashed current-level baseline + value
> pill for track/master/pair/plugin (cached by `refreshAutomationLaneCaches`, invalidated by
> change messages; not shown while busy or when the target is missing; `Auto_EmptyLane` kept);
> (2) coarse value placement → value snap: volume 0.5 dB (`Shift` 0.1 dB), pan 0.05 (`Shift`
> 0.01), normalised 0.01 (`Shift` 0.001); magnet to the baseline ±2 px; `Alt` disables grid,
> value snap and magnet; `Shift` drag scales the pointer delta ×0.1 (was ×0.25); a purely
> horizontal drag keeps the value (snap only when Y changes); cached hover readout `time
> value` (re-evaluated on `Shift`/`Alt` without mouse movement, clamped to the band, cleared on
> `mouseExit`); no new i18n keys (49 `Auto_*`); (3) the Bézier handle was not draggable — the
> mouse-down ran `selectTrack` (`clearAutomationSelection`) and an unconditional
> `clearAutomationSelection` before the hit test → `selectTrack` only on a real track change,
> hit test against `selectedBefore`, shared `autolane::hitTestCurveBand`/`automationCurveHitAt`
> (priority point → handle → band) for hover/mousedown/double-click/cursor/tooltip, pure
> `decideCurveBandMouseDown`; handle drag moves `c` (−1…+1), one undo `Curve shape`,
> double-click = Linear, `Esc` cancels; a single point has no handle (straight line);
> (4) `Track belongs to a linked pair; use the pair automation API.` on a pair member's fader
> in Read+play → **pair trim by fader/pan/wheel (FR-MX-4 partial)**: Session
> `getLinkGroupIndexForTrack`, `beginPairAutomationOffsetGesture`/`offsetPairAutomation`/
> `endPairAutomationOffsetGesture`/`isPairOffsetGestureActiveFor` with `AutomationOffsetGesture`
> `pairBasePoints` + `pairRequestedDelta` — in-place `setPointValue` from the base (no clear+add
> per move, no clamp drift; clear+add fallback only on mismatched point counts), one undo
> `Offset pair volume|pan automation`, one save on release, empty gesture no undo/save;
> refusals recording/rendering/active write pass/no group/no curve; `MixerPanel`
> `hasStripAutomationCurve` inspects the pair curve (member fader/pan/wheel → pair gesture,
> without a curve the static path is unchanged); the generic track API still refuses a member;
> write-on-move for a pair member stays refused (P2-1b); recording/render guards only in the
> pair API (track/master offset unchanged, documented in `Session.h`); minor: `refreshEditButtons`
> when clicking a lane clears the clip selection; `haveBase` only for an existing target and not
> busy; `formatPluginParameterValue` not called during offline render/recording. **Review
> (`code-reviewer`):** round 1 `changes requested` (M1 pair gesture clear+add per move →
> in-place; minors) → `44ef266` → delta **`approve`** (residual nits: double `getPairAutomation`
> in begin; readout cache key without lane/parameter identity; double hit-test per click;
> fallback edge at clamped pan; docs — this commit). **Gate 2 ASan on `44ef266` (105):** build
> rc=0; full `ctest` **12/12**, **612.06 s**; unit **318 / 278 962**; `automation:*` **44/44
> (2423 assertions)** ×3; unit `automation*` 13/13; new pair gesture 118/118, lane mouse flow
> 33/33; Mac fast-set **3/3** (build 569 s); `python3 tools/check_ui_ascii.py src --i18n` → OK;
> `add_test=12`. One `automation:*` run gave 43/44 (case name not recovered, log truncated),
> three reruns 44/44 and full runs green — recorded as a non-reproduced flake; known
> `playback_selftest` flake (11/12 → rerun 12/12). **Installed 0.1.5 (`c0e30bd`) does not contain
> the fix — a 0.1.6 build and reinstall are required.** Docs: `USAGE.md`/`USAGE_RU.md`,
> `UX_AUTOMATION.md` §8.2, `MANUAL_TEST_P2.md` §3d `[2-1d]`, `EPIC9_GAPS.md` §5.4z12,
> `HANDOFF_MIX_MASTERING.md` §7.45/§1/§11, `HANDOFF_NEXT_SESSION.md` §0; changelog `[1.45.0]`.
>
> **Last updated (previous),** 2026-12-25 (**delivery note: Epic 8 phase 5c — punch-in/out; no requirement
> text amended, no requirement IDs added — FR/NFR unchanged**): **E8-5c** — merge **`e7781fd`**
> (`merge: Epic 8 phase 5c — punch-in/out (plan, Session API, recording, auto-stop, loop-band
> UI)`; `--no-ff --signoff`; branch `feat/e8-5c-punch` from `main` `415d04f`: `b02a3f0` (probe
> E8-5c.0) + `9cf3210` `feat(studio): E8-5c punch-in/out plan, Session API, recording, auto-stop
> and loop-band UI` + `6a4c58e` (tests/probe adaptation) + `cf3b768` `fix(studio): E8-5c review —
> effective punch window, prep auto-restore, overlapping clips, raw engine probes` + `6b0f693`
> `fix(studio): E8-5c delta review — partial-take punch restore, plan cleanup, test stability`;
> **10 files, +4401/−17**; new `src/studio/PunchPlan.h`). **Review (`code-reviewer`):** round 1
> `changes requested` (B1 partial punch left a silent hole `[in,cursor)`; B2 a stop/refusal
> before capture left the window muted; B3 two overlapping clips on an armed track — the second
> muted whole; B4 lost raw probe facts P5/P6/P10b/P11b; minors) → `cf3b768` → delta #1 `changes
> requested` (R1 a manual stop inside the window left the silent tail; M1–M6) → `6b0f693` →
> **delta #2 `approve`** (N1–N6 non-blocking follow-ups). **Gate 2 ASan on `6b0f693` (105):**
> build `rc=0`; full `ctest` **12/12**, **602.32 s** (integration 543.69 s, unit 7.59 s); unit
> **316 / 278 897**; integration **481** cases; targeted `punch*,loop band*,loop range*,record
> refused*,WavExport*` **51/51 (1380 asserts)**; Release targeted **51/51**, regress
> `timeline:*,engine self-stop*,loop points survive*,WavExport*` **21/21 (477)**; Mac fast-set
> **3/3**; `python3 tools/check_ui_ascii.py src --i18n` → OK; `add_test=12`; 5a/5b tests
> unchanged (additive diff). **Probe E8-5c.0 (Tracktion 3.5.0, raw cases + fact block):** no
> engine auto-stop at punch-out (the pass waits for a transport stop); `stopRecording(false)` on
> a playing transport inserts a clip synchronously, Session capture waits for the stop; overlay
> (`mergeMode=0`), take-stack mutes the old overlapping clip **whole** → mandatory pre-split at
> in/out + mute window; take file = 0.5 s pre-roll + window + 0.8 s guard, clip offset 0.5,
> clamped to `[in,out]`, partial from a cursor inside → `[cursor,out]`; count-in (−0.75 s/beat,
> −2.25 s/bar at 120 BPM) does not eat the window; dead zone `playStart < loopEnd − 0.5` →
> punch-out ignored, `(loopEnd, loopEnd+0.1)` → zero-length clip, `≥ loopEnd+0.1` → rewind to
> `loopStart−1.0`; 0.5 s window with cursor on in ignored, 1.0 s applied; MIDI legacy punch — no
> take stack/mute; `WavExport` with the flag matches without; `save` writes `recordPunchInOut`,
> `open` resets the flag (points survive). **`PunchPlan.h` (pure, `juce_core`):**
> `minWindowSeconds=1.0`, `engineDeadZoneSeconds=0.5`, `engineRewindSeconds=1.0`,
> `engineRewindThresholdSeconds=0.1`, `autoStopEpsilonSeconds=1e-6`; `ClipSpan`,
> `SplitPoint{clipIndex,time}`, `Plan{splitPoints, muteClipIndices}` (per clip);
> `effectivePunchWindow(cursor, window)` = `[max(window.start, punchResolvedStart(cursor,window)),
> window.end]`; `planPunchWindow` (cuts strictly inside a clip with margin, touching is not an
> overlap, already-muted excluded, all overlapping clips); `punchWindowUsable(range, min=1.0)`;
> `punchCursorZone`/`punchDeadZone`/`punchResolvedStart`; `shouldAutoStopPunchRecording`;
> `clipOverlapsWindow`; `loopband::LoopMenuState` extended (`punchArmed`,
> `punchToggleEnabled`), `loopMenuState(hasRange, looping, punchArmed, punchUsable)`,
> `punchLabelMinWidth=32`, `punchLabelRect`. **Session API:** `setPunchInOutEnabled(bool,
> String& error)` / `isPunchInOutEnabled()`; flag `Edit::recordingPunchInOut` (TRANSPORT state,
> persists, `markAsChanged()` only on an actual change, no undo); guards: no session / recording
> or record pass / A-B measurement (action `"change punch in/out"` + RU) / concert RECORDING;
> `setPunchInOutEnabled(true)` turns `looping` off; `setLoopEnabled(true)` under armed punch
> refused (`Engine_LoopWhilePunch`); `clearLoopRange` disarms punch; `setLoopRange` under armed
> punch allowed (`<1 s` refused at `record()`); open resets the flag. **`record()` with punch
> armed** (guards before any pass-state mutation; 5b guard `Engine_RecordWhileLooping` first):
> concert → `Engine_PunchRangeRequired` → window `<1 s` → `Engine_PunchRangeTooShort` → dead
> zone → `Engine_PunchBeforePunchOut` → legacy/MIDI-armed → `Engine_PunchLegacyUnsupported`;
> prep `preparePunchTracks` on the effective window — split at in/out + mute window in **one
> undo transaction "Punch in/out"** (lazy, one `commitStructural` before the roll), no pass
> mutes (`beginRecordPassMutes` not called — pre/post audible), own-mute tracking
> (`punchPrepMutedClips`); at `≥ loopEnd+0.1` `setPosition(loopStart−1.0)`; engine refusal after
> prep → pass-state rollback + prep mute restore; `finishPunchPrep`: full take coverage → mutes
> stay, otherwise restore uncovered pieces (whole clip or split at take edges with
> `minClipSeconds`, covered piece stays muted, user mutes untouched); zero-length take
> (`≤1e-6`) dropped; `close()` restores/keeps via `finishPunchPrep`; `createOrOpenEdit` resets
> prep state; live clip and `getActiveTake()` clamped to `[max(punchIn,loopStart),
> min(pos,loopEnd)]`. **Auto-stop:** `pollPunchRecording()` in `timerCallback` (10 Hz) before
> `pollModelRecording()`: armed && recording && !rendering && `livePosition ≥ loopEnd` (eps
> 1e-6) → full `Session::stop()` (idempotent, silent); v1 deviation: the transport stops (no
> playback continues — follow-up). **UI:** band right-click menu — loop toggle (disabled while
> punch armed) / `Arm punch in/out` (disabled if window `<1 s`) / `Disarm punch in/out` / Clear;
> armed indication — active-strength fill + `brand::error` 1 px frame/end posts + `PUNCH`
> caption (7 px mono, min width 32 px) + tooltip; click on band body while armed → error via
> `onLoopStatus`; no transport-row button and no hotkey (follow-up). **i18n:** Engine
> `Engine_PunchWhileRecording`, `Engine_PunchInConcertTake`, `Engine_PunchRangeRequired`,
> `Engine_PunchRangeTooShort`, `Engine_LoopWhilePunch`, `Engine_PunchBeforePunchOut`,
> `Engine_PunchLegacyUnsupported`; Timeline `Timeline_LoopMenuPunchEnable`/`Disable`,
> `Timeline_LoopStatusPunchOn`/`Off`, `Timeline_LoopBandPunchTooltip` EN/RU. **FR-REC-7: v1
> punch-in/out delivered; loop-record deferred (decision A).** **Phase 5 status: 5a/5b/5c
> delivered in code (code complete); remaining — E8-5d docs (this sync)/manual `[5]`/final
> owner acceptance/optional final dmg; no per-phase dmg; reinstall required** — the installed
> build (`c167ee3d…`/`d0d09ea9…`, build `a1dbdf4`/code `a922bbe`, `--version 0.1.3`) does not
> contain E8-3/E8-4/E8-5 and R7; rollback
> `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261224T165747Z/` (prior
> `f52f156`); `main` HEAD `e7781fd` + this docs commit. Follow-ups N1–N6 (non-blocking, see
> `EPIC8_GAPS.md`). Docs: `EPIC8_GAPS.md`, `MANUAL_TEST_EPIC8.md`, `EPIC8_UX_SPEC.md`,
> `PLAN_STUDIO_LEVEL.md`, `HANDOFF_MIX_MASTERING.md` §7.42/§1/§11, `HANDOFF_NEXT_SESSION.md`,
> `docs/README.md`, `USAGE.md`/`USAGE_RU.md`; changelog `[1.44.0]`.
>
> **Last updated (previous),** 2026-12-25 (**delivery note: Epic 8 phase 5b — loop band in the ruler and
> record-while-looping guard; no requirement text amended, no requirement IDs added — FR/NFR
> unchanged**): **E8-5b** — merge **`cc9cc0c`** (`merge: Epic 8 phase 5b — loop band gestures/UI
> and record-while-looping guard (E8-5b)`; `--no-ff --signoff`; branch `feat/e8-5b-loop-band`
> from `main` `2ebc069`: `2d86720` `feat(studio): Epic 8 phase 5b — loop band in ruler + record
> guard while looping` + review fix `831676a` `fix(studio): Epic 8 phase 5b review — rollback
> tests, band/marker priority, minors`; **11 files, +2038/−54**; new `src/ui/TimelineLoopBand.h`
> 341 lines). Review round 1 `changes requested` (M1 lost rollback coverage for Defect 1 after
> the guard; M2 marker conflict with the band in the 6 px strip; minors) → `831676a` → **delta
> review `approve`** (cosmetic nits only). Gate 2 ASan on `831676a` (105): build `rc=0`; full
> `ctest` **12/12**, **553.41 s** (integration 495.64 s, unit 7.69 s); unit **310 / 276 895**;
> integration **448** cases; targeted new/touched **11/283** passed; Mac fast-set 3/3;
> `python3 tools/check_ui_ascii.py src --i18n` → `ui-ascii: OK`, `ui-i18n: OK`; `add_test=12`.
> **`TimelineLoopBand.h` (pure, `juce_graphics`):** band geometry **6 px** tall, **2 px** inset
> from the top, only in the ruler's 6 px strip (rows y 2..7); handles `▼` **8×8**, hit zones ±8
> px in x from the range edge, handle hit rows **y 1..8** (`inHandleRows()`); `resolveGesture()`
> priority: controls (`[-][Fit][+]` / snap chip) → `Shift` selection → loop handle zones (resize;
> `Alt` = move) → marker → band body (toggle / `Alt` move / create on an empty strip) → scrub;
> disabled/no-edit → `none`; `Alt` outside the strip leaves prior behaviour; `loopMenuState()`;
> shared `loopband::dragThresholdPx = 3` (duplicate removed from `Timeline.h`). **Short range:**
> width `< 2×handleHitHalfWidth` (16 px) → split in half (left = `resizeStart`, right =
> `resizeEnd`), no toggle; width exactly 16 px — normal nearest-edge branch. **`Timeline.{h,cpp}`:**
> band paint — idle `accent`@18 %, active loop playback `accent`@30 % + **2 px** accent bar at
> the band bottom; handles `accent` full; **band painted under markers**; tick/marker labels
> shifted to `y+9` (labels y 9..21, ticks y 21..25); gestures: handle drag → resize
> (`LoopRangeMath`, `Session::setLoopRange`), `Alt`+drag band/handle → `move`, drag on empty
> strip → new range, click on range body → toggle loop playback (`setLoopEnabled`), right-click
> → menu «Turn loop playback on/off» + «Clear loop range» (`clearLoopRange`; hidden when
> `!hasRange && !looping`, items enabled when `hasRange || looping`); `Esc` cancels an
> unfinished press (already-applied live changes are not rolled back); cursors/tooltip; hover
> uses the same `resolveGesture` as mouseDown; errors/statuses via `onLoopStatus` →
> `showStatus` (EN engine errors localised); `MainComponent.cpp` subscribes `onLoopStatus` and
> calls `timeline.repaint()` after open. **`Session.{h,cpp}` — `record()` guard:** refusal
> **before** any pass-state change (mutes/gate/automation write/model flag/`pendingTakeFiles`/
> `recordSerial`), common for model and legacy paths; EN `"Stop loop playback before recording.
> Loop recording is not available yet."` (`Engine_RecordWhileLooping`), RU «Остановите
> воспроизведение по кругу перед записью. Запись в loop-режиме пока недоступна.»; decision A
> (loop-record deferred); `describeEngineRecordRefusal()` looping branches kept as
> defensive/diagnostic mirror with a comment (unreachable via `record()` now); new public test
> hooks `getRecordSerialForTest()` / `hasPendingTakeFilesForTest()`. **i18n:** 1 engine key
> (`Engine_RecordWhileLooping`) + 8 `Timeline_Loop*` keys EN/RU. **Tests:** unit — band/handle
> geometry, all-owner priority, short-range split, `loopMenuState`, EN/RU keys; integration —
> create/resize/Alt-move/clamp/toggle + «Set a loop range first.» → callback; priority outside
> the strip (scrub/Shift/marker/zoom/snap/Alt); saved range open → band visible; marker wins
> over band body, handle wins over marker; hover/Esc/disabled mid-drag/empty menu; M1-fix —
> reachable engine-refusal rollback tests (model merge mode, legacy MIDI) + recovery; three 5a
> guard tests retuned to the studio guard; model engine self-stop switched to seek. **Deviations
> from `EPIC8_UX_SPEC.md` §7:** active fill 30 % + 2 px accent bar (idle 18 %); click on body =
> toggle (Esc cancels); right-click menu (toggle/clear; hidden when `!hasRange && !looping`);
> labels at `y+9`; no text `loop-in`/`loop-out` (only `▼` 8×8); priority handle → marker → body
> (marker wins over body/create/toggle, handle over marker; band under markers); handle hit rows
> y 1..8; short range (<16 px) split without toggle; horizontal hit zone ±8 px; Esc cancels an
> unfinished press without rollback. **Phase 5 status: 5a/5b delivered in code; remaining —
> E8-5c punch-in/out (UI `recordingPunchInOut`, `looping=false` on punch, split old clips at
> in/out + mute window, optional auto-stop, concert/legacy refusals), E8-5d
> docs/acceptance/final dmg; loop-record deferred (decision A); per-phase dmg no.** Installed
> build `c167ee3d…`/`d0d09ea9…` (from `a1dbdf4`/`a922bbe`) does not contain E8-3/E8-4/E8-5 and
> R7 — awaiting owner acceptance; `main` HEAD `cc9cc0c`. Docs: `EPIC8_GAPS.md`,
> `MANUAL_TEST_EPIC8.md`, `EPIC8_UX_SPEC.md`, `PLAN_STUDIO_LEVEL.md`,
> `HANDOFF_MIX_MASTERING.md` §7.41, `HANDOFF_NEXT_SESSION.md`, `docs/README.md`,
> `USAGE.md`/`USAGE_RU.md`; changelog `[1.43.0]`.
>
> **Last updated (previous),** 2026-12-25 (**delivery note: Epic 8 phase 5a — loop-range/loop-playback core
> and record-pass safety; no requirement text amended, no requirement IDs added — FR/NFR
> unchanged**): **E8-5.1 (model side) + E8-5.0 probe safety** — merge **`116a4dd`**
> (`merge: Epic 8 phase 5a — loop range/playback core and record-pass safety (E8-5.1/safety)`;
> `--no-ff --signoff`; branch `feat/e8-5a-loop-core` from `main` `7b58035`: `0bdd55c`
> `feat(studio): loop range/playback core + record-pass safety (E8-5a)` + review fix `6d69c9c`
> `fix(studio): E8-5a review — mark loop edits dirty, sanitise loop maths, guards/tests`;
> **8 files, +1825/−8**; new `src/studio/LoopRangeMath.h`). Review round 1 `changes requested`
> (M1 dirty) → `6d69c9c` (M1 dirty + minors); **delta review `approve`**. Gate 2 ASan on `6d69c9c`:
> build 1492.21 s, `ctest` **12/12**, **557.05 s** (integration 494.31 s); unit **307 / 275 906**;
> targeted **13/13 (301)**, regress **41/41 (5266)**, **12/12 (280)**; Mac fast-set 3/3;
> `--i18n` OK; `add_test=12`. **Session loop API:** `setLoopRange(start, end, error)` /
> `clearLoopRange(error)` / `getLoopRange()` / `hasLoopRange()` / `setLoopEnabled(bool, error)` /
> `isLoopEnabled()`; range lives in the Edit's TRANSPORT state (`loopPoint1`/`loopPoint2`,
> persists with the session, not undo), `looping` is the playback flag; `edit->markAsChanged()`
> on actual stored-state change (no undo step; unchanged values do not dirty); **guards** — no
> session, recording / record pass, concert RECORDING session (ordinary concert studio session
> allowed), A/B measurement; enabling without a range → `"Set a loop range first."`; clear resets
> points and `looping` (idempotent); non-finite / entirely-outside input refused. **Open reset:**
> loop points survive save/reopen, transient `looping` and `recordingPunchInOut` reset on open
> (open reset stays clean). **`LoopRangeMath.h` (pure, `juce_core`):** ordered range, minimum
> **0.1 s** (UX floor, separate from the engine's 2 s loop-record limit), clamp to
> `[0, maxEnd]`, non-inverting `resizeStart`/`resizeEnd`, clamped `move`, band `hitTest`
> (`none`/`start`/`end`/`move`), non-finite sanitising (NaN never propagates; timeline shorter
> than the minimum keeps the range inside `[0, maxEnd]`). **Defect 1:** `record()` checks
> `isRecording()` after the engine; a silent refusal rolls back clip mutes / monitor gate /
> automation write / `modelTakeActive`, returns false with a canonical EN error from the public
> `describeEngineRecordRefusal()`: `Engine_LoopNoRange`, `Engine_LoopRangeNotFinite`,
> `Engine_LoopRangeOutside`, `Engine_LoopWhileRecording`, `Engine_LoopInConcertTake`,
> `Engine_RecordLoopTooShort`, `Engine_RecordLoopPunchConflict`, `Engine_RecordRefused` + RU.
> **Defect 2:** engine self-stop (looping toggle → `stopIfRecording`, seek, `stopRecording`)
> tears the record pass down in `pollModelRecording` before capture/save; `withRecordPassMutesLifted`
> re-mutes only while recording; `beginRecordPassMutes` skips `pendingTakeFiles`; pendingTakeFiles
> hygiene; loop does **not** affect `WavExport` (rendered file matches loop-off). **Decision A:**
> v1 = **loop playback + punch**; **loop-record deferred** (TE 3.5.0 probe: `record()` on a looped
> transport gives 1 clip + hidden `_take_` files / duplicates / `<Deleted>` — recovery risks); in
> 5b, when the loop UI lands, add a guard/decision for `record()` while `looping` (no studio gate
> now; self-stop tests use loop). **Phase 5 status: 5a delivered in code; remaining — E8-5b loop
> band/gestures in the ruler (6 px band, 8×8 handles, `Alt`+drag move; don't break scrub /
> Shift-export / markers / zoom controls), E8-5c punch UI (`recordingPunchInOut`, `looping=false`
> on punch, split old clips at in/out + mute window, optional auto-stop, concert/legacy refusals),
> E8-5d docs/acceptance/final dmg; per-phase dmg no.** Installed dmg `c167ee3d…`/`d0d09ea9…` does
> not contain E8-3/E8-4/E8-5/R7; `main` HEAD `116a4dd`. Docs: `EPIC8_GAPS.md`,
> `MANUAL_TEST_EPIC8.md`, `EPIC8_UX_SPEC.md`, `PLAN_STUDIO_LEVEL.md`,
> `HANDOFF_MIX_MASTERING.md` §7.40, `HANDOFF_NEXT_SESSION.md`, `docs/README.md`; changelog
> `[1.42.0]`.
>
> **Last updated (previous),** 2026-12-25 (**delivery note: Epic 8 phase 4 — follow gate, seconds-grid snap
> and ruler zoom controls; no requirement text amended, no requirement IDs added — FR/NFR
> unchanged**): **E8-4.1** — `src/ui/TimelineViewState.h` `shouldFollowTransport(isPlaying,
> isRecording, followFlag)` + `followPlayheadIfRolling(...)`; `MainComponent::refreshTimelineWindow`
> uses the gate — follow only while the transport plays/records; a stopped seek or playhead drag
> does not move the window; the take-tracker is unchanged. **E8-4.2a** — new
> `src/ui/TimeGridSnap.h` (pure): `nearestGrid` O(1) (`floor(t/step + 0.5 + 1e-9) * step` from 0;
> half tie up), steps 0.1 / 0.25 / 1 s (default 0.25, `enabled=false`), `snapTime(candidate,
> gridStep, edges, threshold)` (grid quantises when enabled; an edge within the threshold wins if
> closer or equal, tie → edge, edges tie → earlier time; grid off = historical edge-snap),
> `hairlinesReadable(pxPerSecond, step, minSpacingPx=6)`, `stepFromSetting` strictly
> `"0.1"/"0.25"/"1"` (off/garbage → 0.25), `stepForSetting`. **E8-4.2b** — persist
> `ui.timeSnapEnabled=false`, `ui.timeSnapSeconds=0.25` (validated on read; `persistTimeSnap` +
> `persistUiState`); `snapEdgesFor` no longer generates every whole second O(length) — clip edges
> + `0` + playhead only; move/trim use `snapTime`, split uses `nearestGrid` (grid only; raw
> playhead at a clip edge), `Alt` bypasses everything; hairline grid in `paint` over
> `trackLaneArea` (alpha 0.55 `brand::border`) when `hairlinesReadable`, hidden only during an
> Alt-drag; snap chip in the ruler `Snap off/0.1/0.25/1` (left click cycles off→0.1→0.25→1→off,
> right click opens the menu, status message on change); 16 `Timeline_*` keys EN/RU (+ unit
> budgets). **E8-4.3** — new `src/ui/TimelineRulerControls.h`: `[-] 24×20 · [Fit] 32×20 · [+] 24×20`
> + snap chip 76×20 in the ruler's right cluster (gaps 4/8/8, inset 8; chip dropped on a narrow
> ruler; cluster valid from 104 px), paint/hover/disabled/tooltips/hit-test, control clicks never
> seek/scrub/select, a disabled button consumes the click with no callback, right click on the
> chip opens the menu; `TimelineViewState`: `zoomButtonStep=1.25`, `fitSpanSeconds` (floor 10 s /
> cap 6 h), `maxSpanSeconds = min(6 h, 1.05×session)`, `canZoomIn/Out`, `isFitView`,
> `pixelsPerSecond`; shared `zoomTimelineBy`/`timelineZoomIn/Out`/`timelineFit`; `pushTimelineControls`
> from `refreshTimelineWindow`; zoom anchor = playhead if in the window else the centre; keyboard
> `Cmd/Ctrl+wheel`, `+/-` (1.5× step), `F/Home`, `Z` kept; Fit of a 56-minute session works.
> Merge **`e82514c`** (`merge: Epic 8 phase 4 remainder — follow gate, seconds-grid snap, ruler
> zoom controls (E8-4.1/4.2/4.3)`; `--no-ff --signoff`; branch `feat/e8-4-timeline` from `main`
> `7cc1c11`: `0c521f6`; 12 files, +1272/−46; new `src/ui/TimeGridSnap.h`,
> `src/ui/TimelineRulerControls.h`); review `code-reviewer` **`approve with comments`** (no
> blockers/majors). Gate 2 ASan (105, incremental) on `0c521f6`: build 1451 s, `ctest` **12/12**,
> **537.07 s** (unit 8.53 s, integration 478.34 s); targeted ASan `timeline*,clip snap*,Epic 4
> clip editing*` — unit 15/21 (431), integration 5/111. Numbers: Mac fast-set 3/3; `--i18n` OK;
> `add_test=12`; unit **304 / 273 813** (105; Mac 273 800); targeted integration `timeline*,Epic 4
> clip editing*,clip edits:*` 6/6 (167); `automation:*,markup:*,timeline seek*` 66/66 (2 894);
> targeted unit 8/134; integration `timeline: ruler zoom buttons…` 1/16. **Deviations from
> `EPIC8_UX_SPEC.md` §7:** the 4–400 px/s clamp was **not** introduced (R3 span model kept; min
> span 1 s ≈ 1000 px/s; max `min(6 h, 1.05×session)`; on Fit `[-]` is active until 1.05× length,
> `[+]` stops at 1 s); hairline readability threshold **6 px** (spec 8 px); hairline alpha **0.55**
> (spec @60 %); split snaps to the grid only; button step **1.25×** vs keyboard 1.5×; zoom anchor
> = playhead if in the window else centre; ruler cluster overlaps edge ticks/markers; the grid is
> painted over the clips (0.55); with `timeSnapEnabled=false` (default) the previous whole-second
> snap is gone (edges/0/playhead only; 1 s grid explicit only). **Phase 4 status: code complete
> (E8-4.1/4.2a/4.2b/4.3); manual acceptance `MANUAL_TEST_EPIC8.md` `[4]` pending with the owner;
> no per-phase dmg.** Installed dmg `c167ee3d…`/`d0d09ea9…` does not contain E8-3/E8-4/R7; `main`
> HEAD `e82514c`. Docs: `EPIC8_GAPS.md`, `MANUAL_TEST_EPIC8.md`, `EPIC8_UX_SPEC.md`,
> `PLAN_STUDIO_LEVEL.md`, `HANDOFF_MIX_MASTERING.md` §7.39, `HANDOFF_NEXT_SESSION.md`,
> `docs/README.md`, `USAGE.md`/`USAGE_RU.md`; changelog `[1.41.0]`.
>
> **Last updated (previous),** 2026-12-25 (**delivery note: Epic 8 phase 3a/3b — runtime diagnostics, 28 px
> status strip and active-channel input meters; no requirement text amended, no requirement IDs
> added — FR/NFR unchanged**): **E8-3a** — `src/ui/RuntimeDiagnostics.h` (pure model: CPU
> thresholds on the quantised integer percent `<70 ok / 70–90 warn / >90 overload`; XRUN `0 / 1–9 /
> ≥10` in a **2 s** activity window on monotonic clocks with re-baseline and cap 9999; offline ≠ 0
> → `--`; `xrunAvailable=false` → `--`; overload blink 1 Hz 50 %; LAT/CPU/XRUN formatting;
> `worstCaseState` 9999.9/100/9999), `AudioEngine::getCpuUsagePercent()` (Tracktion
> `DeviceManager::getCpuUsage()`×100, clamp 0..100) and **`AudioEngine::getXRunCount()`** —
> `getCurrentAudioDevice()` → `isOpen()` → `device->getXRunCount()` (JUCE public API, CoreAudio
> `getNumOverloads`/ALSA; **no Tracktion patch**; `<0`/no device → `-1`), pure
> `diagnostics::xrunReading(deviceOpen, raw)`; message-thread poll at 30 Hz, audio callback
> untouched; UI: status strip **28 px** (was 22) `message | triad LAT·XRUN·CPU | compact meter`,
> 1 px separators inset 8, `minMessageWidth=140`, narrow-window drop order (triad first, then
> meter), tooltips ≤ 360 px EN/RU, export dims to 60 %, compact meter stereo L/R 2×6×16 or mono
> `Mono`, `--` for 0 active/offline; 9 i18n keys `Diag_*` (EN ASCII, RU). **E8-3b** —
> `src/ui/InputMeterPairs.h` (pure: active = `enabled + (track-bound || armed)` within
> `activeChannelCount`, fallback to `enabledInputs()` when nothing in use; fixed hardware pairs
> 1+2, 3+4, … with stable id `(h-1)/2`, both active → stereo L/R, one → mono, inactive hidden;
> `pairCaption` `"15/16"`/`"14"`), `MeterPanel` IN on pairs via `session.peekInputMeter(slot)`
> (stereo group + `L`/`R`, mono + `Mono`, 0/offline quiet `--`; MASTER/`MeterPanelSource::decide`/
> `getPreferredWidth`/collapse/ballistics and legacy fallback unchanged; no new i18n keys). Merge
> **`678374a`** (`feat/e8-3a-runtime-diagnostics` from `e319528`: `ab6ed79` + review fix `05aaa7b`;
> 11 files, +1463/−8; review `changes requested` → `approve with comments`, no blockers/majors)
> and merge **`6a80bec`** (`feat/e8-3b-input-meters` from `678374a`: `9949f5e`; 4 files,
> +648/−51; review `approve with comments`, no blockers/majors). Gate 2 ASan (105): on `05aaa7b`
> build 1477 s, `ctest` **12/12**, **538.47 s**; on `9949f5e` build 1473 s, `ctest` **12/12**,
> **533.89 s** (unit 7.53 s, integration 476.21 s). Numbers: Mac fast-set 3/3; `--i18n` OK;
> `add_test=12`; unit Mac 293 / 273 037, 105 293 / 273 050 (3a), 105 **296 / 273 162** (3b;
> `input meters*` 3/112); `runtime diagnostics*` 8/8 (384); 105 integration targeted 1/15 and
> `compact meters*,master meter*,runtime diagnostics*` 3/3 (88) (3a), 4/4 (95) + 5/5 (107) (3b);
> targeted ASan unit 11/496, integration 4/95. Deviations: `--` instead of `—` and ` | ` instead
> of ` · ` (ASCII guard), `worstCase` 9999.9/100/9999. **Phase 3 status: code delivered (3a/3b);
> manual acceptance `MANUAL_TEST_EPIC8.md` `[3]` pending with the owner; live XRUN under load
> unverified headless; no per-phase dmg.** Installed dmg `c167ee3d…`/`d0d09ea9…` does not contain
> E8-3a/3b or R7; `main` HEAD `6a80bec`. Docs: `EPIC8_GAPS.md`, `MANUAL_TEST_EPIC8.md`,
> `EPIC8_UX_SPEC.md`, `PLAN_STUDIO_LEVEL.md`, `HANDOFF_MIX_MASTERING.md` §7.38,
> `HANDOFF_NEXT_SESSION.md`, `docs/README.md`, root `README.md`; changelog `[1.40.0]`.
>
> **Last updated (previous),** 2026-12-24 (**delivery note: Epic 9 R7 — mentor v1 (out-of-app) delivered; no
> requirement text amended, no requirement IDs added — FR/NFR unchanged**): **R7-1** — `studio/mentor/context.json`
> export (schema v1, read-only from `Session`/`StudioProject`, `persist=false`; `--open-project <dir>
> --export-context [<file>]`, default `<root>/studio/mentor/context.json`; schema:
> `schemaVersion`/`generatedAt` UTC Z/`tool`/`session`/`tracks[]` (`gainDb` −100…12, plugins without
> `state`/base64, return tracks excluded)/`buses[]`/`sends[]`/`master{…,dither=false}`/`regions[]`/
> `markers[]`/`metrics[]` (only `measured` from `studio/Renders/**/*.report.json`, no LRA)/
> `warnings[]` (absolute paths scrubbed to `<path>`, root → `.`)/`guide{path:"docs/MIXING_GUIDE.md",
> sha256}`; canonical plain code-point order; repeat byte-identical except `generatedAt`; conflicts
> with `--verify`/`--apply-mix`/render/early headless flags → exit 2; forbidden destinations
> `raw/`/`audiofiles/`/`record.json`/`journal.jsonl`/`report/` → exit 2; write error → exit 1, old
> file intact; compile-time `RAW_RADIO_STUDIO_GUIDE_SHA256` (`file(SHA256 docs/MIXING_GUIDE.md)`, no
> build-machine absolute path)). **R7-2** — `mentor/opencode/` (opencode v2): skill
> `skills/studio-mentor/SKILL.md` (triggers, read order `context.json` → `docs/MIXING_GUIDE.md`/
> USAGE, grounding rules, no metadata commands) and read-only agent `agents/studio-mentor.md`
> (permissions deny `edit`/`shell`/`execute`/`subagent`/`webfetch`/`websearch`/read `.env*`; no
> model pinned), `README.md` (v2 layout, copy/symlink into `.opencode/` or `~/.config/opencode`,
> Ollama placeholder `http://<ollama-host>:11434`, `ollama list`/`ollama pull <model>`); `.gitignore`
> adds `.opencode/`, `__pycache__/`, `*.pyc`. **R7-3** — `scripts/check-mentor-context.py`
> (stdlib, no network: schema/types/ranges −100…12/code-point order/duplicates/forbidden keys and
> values: `state`/`base64`/`KEY`/`TOKEN`/`PASSWORD`, `ftp`/`ws`/`wss`/`s3`/`file://` URLs, private/
> loopback IPv4/IPv6, absolute and Windows paths; `guide.sha256` empty only with a guide warning) +
> `mentor/acceptance/` (`README.md` 5 cases A1–A5 — pending, no claimed results; `sample-context.json`
> with real guide sha `840f92b4…bc0c9`; `test_verifier.py`, 21 tests) + `check_mentor_context` in
> `tests/check_open_project_verify.py`. **v1 = R7 out-of-app** (in-app Assistant/`--agent` — a
> separate owner decision amending NG12; `JUCE_USE_CURL=0`; on 105 `qwen2.5vl:7b` lacks
> tool-calling — model/endpoint chosen by the owner, outside the repo). Merge **`338ca03`**
> (`feat/r7-mentor` from `main` `2a525b6`: `5d190fd` + review fix `130db15`; 17 files, +3 445/−4;
> review `changes requested` → `approve with comments`, no blockers/majors). Gate 2 ASan on
> `130db15` (105, incremental): build 1 637 s, `ctest` **12/12**, **539.44 s** (unit 11.49 s,
> integration 477.93 s); targeted ASan `mentor context*,concert session:*` 12/12 (310). Numbers:
> Mac fast-set 3/3; unit 285 / 272 291 (Mac), 285 / 272 304 (105); targeted
> `mentor context*,export CLI*` 4/235; integration 105 `mentor context*,concert session:*` 12/12
> (310); `test_verifier.py` 21 tests OK; CLI `check_mentor_context` rc 0 (Mac+105); `--i18n` OK;
> `add_test=12`. **R7 status partial**: code delivered, manual 5-case acceptance with a real model
> pending (`MANUAL_TEST_AGENT.md`); installed build `c167ee3d…`/`d0d09ea9…` does not contain R7.
> Docs: `MANUAL_TEST_AGENT.md`, `EPIC9_GAPS.md` §5.7, `PLAN_STUDIO_LEVEL.md` §5.7/§6/§7,
> `HANDOFF_MIX_MASTERING.md` §7.37, `HANDOFF_NEXT_SESSION.md`, `USAGE_RU.md`/`USAGE.md` §20,
> `docs/README.md`; changelog `[1.39.0]`.
>
> **Last updated (previous),** 2026-12-24 (**delivery note: P5-1 on-site, P5-2 own-plugin repository, package
> R audit, new dmg install and Epic 8 status sync (E8-0.1) + R7 agent plan; no requirement text
> amended, no requirement IDs added — FR/NFR unchanged**): **P5-1 on-site** (105 fresh scratch
> `$HOME`, removed; studio tree unchanged; macOS scan only) — `HOSTED_FORMATS LV2, VST3`,
> `outOfProcess=1`, scan `completed found=447 warnings=0`; **x42-dpl v0.7.3** master chain +
> plain render OK: threshold −1 TP OFF → TP +2.103 / LUFS 5.362; TP ON → TP **−0.981** / LUFS
> 2.351; threshold −3 TP ON → TP **−2.981** / LUFS 0.351; recipe re-apply identical; `dpl:mono`
> mono clip 1in/1out, state 455 B, TP −0.981 / LUFS 2.351 / SP −4.011; `monoSum` on L=R render:
> `monoSumIntegratedLufs == integratedLufs`, `monoSumTruePeakDb == truePeakDb`,
> `deltaStereoMonoLu = 0.000`; state base 459 B (threshold −3 — 460 B), recipe JSON 1133 B; reopen
> `.tracktionedit` (`masterPlugins=1, missing=0, enabled=1`) + recipe → identical render;
> **LSP 1.2.38** (official GitHub `lsp-plugins-1.2.38-Linux-x86_64.7z`, 39 013 963 B, sha256
> `ec42b59e…`; only `LV2/lsp-plugins.lv2` into isolated `$HOME/.lv2`; scan `found=470`,
> duplicate-URI warning alongside apt): version 0.39, 35 params, state base 2183 B, recipe
> 3409 B; render (`th=0.891251`=−1 dB, `alr=0`, `boost=0`, lookahead 5 ms): `ovs=0` → TP +2.010,
> `ovs=22` (True Peak/24 bit) → TP **−1.000 dBTP**, SP −4.010; **caveat** `boost=1` (default)
> shifts ceiling to 0 dBFS (`th=−1, boost=1` → TP 0.000) — use `boost=0`; install 1.2.38
> **instead of** apt 1.2.14. macOS scan only: official `x42-limiter-v0.7.3.pkg`, `dpl.dylib`
> universal, `--list-plugins` sees dpl Mono/Stereo (44 plugins, 42 without; lilv noise in stderr).
> **Candidates NOT approved**; pending: LV2 editor/GUI scan/insert, `ffmpeg ebur128` cross-check
> (no ffmpeg on 105 — engine `measureFile` used), end-to-end −13.5 LUFS, LSP mac, live callback.
> **P5-2 own plugin:** separate LOCAL repo `raw-radio-studio-stereo` (commit `543f279`, 23 files,
> AGPLv3, JUCE 9.0.3 gitlink `be29c814…`, CMake ≥ 3.22; VST3 + AU, no LV2; no remote/push/tag —
> owner); parameters `width` 0…2, `delay` 0…30 ms, `decay` 0…0.95, `mono_compatibility` 0…1,
> `mix` 0…1, `low_cut` 0…500 Hz, `bypass` (stable IDs), mono-safe M/S; macOS arm64 `rrs_stereo_tests`
> **16 cases / 119 329 assertions**, `ctest` 1/1, VST3 (~9.9 MB) + AU (~9.6 MB,
> `aufx/Rrst/Rraw`); pending: remote/release (owner), Linux/CI, manual `[5-2]`; never bundled
> (NFR-L-5). **Package R** read-only audit of `~/concerts`: reclaim NOT needed — over-allocation
> max 3 590 B/file, total 218 014 B (~213 KiB), no GiB tails; `cm record verify` OK on temporary
> clones; `~/concerts` unchanged (49G, Avail 164Gi); cleanup candidates (NOT deleted, owner
> decision): `concert-19-12-2026` 10.714 GiB + `rap-061226-*` 1.508 GiB = 12.22 GiB; +
> `lissa-day-041226` 1.796 GiB = 14.02 GiB; do not touch `concert-2026-12-12` 18.888 GiB /
> `concert-19-12-2026-full` 15.991 GiB (open in GUI PID 38724); no glob `concert-19-12-2026*`.
> **New dmg install (0.1.3, build `a1dbdf4`/code `a922bbe`):** binary sha256
> `d0d09ea98a50cd29b6a99f3e20d312f0e314be2fef84d658669f78f33baeb2d6` 33 118 144 B; dmg
> `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` sha256
> `c167ee3de5d57e8cbe794fc82ff81072d62311677325430fd70329c1058919c7` 15 295 314 B, `hdiutil verify`
> VALID; Mac fast-set 3/3 (incremental 30.8 s); installed — **awaiting owner acceptance**; rollback
> `…20261224T165747Z/` = prior `f52f156` (`51fd6e04…`). **Epic 8 E8-0.1 sync:** 1a/1b/2 delivered
> (2: `3c710cc`, `a0b4dfd`, `d0359a4`); input routing & recording semantics delivered (`871e6c1`…
> `f1a3180`, `a0b4dfd`, `d0359a4`; deferred shared-span trim/engine-switch); phase 4 partial via
> Epic 9 R3-5 `d91b3b2` (`TimelineViewState`, zoom/pan/fit/follow, persist `ui.timelineView`;
> remaining seconds-snap off/0.1/0.25/1 + grid/indicator, follow only while playing/recording,
> `[-][Fit][+]`, range check); phases 3 and 5 not started; orchestrator defaults: XRUN
> `—`/`unavailable` (LAT+CPU now, no Tracktion patch), compact meter in status line + pairs in
> `MeterPanel`, loop gesture only in 6 px band, loop/punch model-driven only (concert/legacy
> refused), no per-phase dmg. **R7 agent plan ready, implementation pending** (v1 = R7:
> `context.json` + opencode skill/agent + 5 acceptance; in-app Assistant — separate NG12
> decision; `JUCE_USE_CURL=0`; on 105 `qwen2.5vl:7b` lacks tool-calling — owner chooses). Docs:
> `PLUGIN_SET.md` §4/§4.5, `MIXING_GUIDE.md` §6.1/§8.3/§8.4, `MANUAL_TEST_P5.md`,
> `EPIC9_GAPS.md` §5.6/§5.7, `EPIC8_GAPS.md`, `EPIC8_UX_SPEC.md`, new `MANUAL_TEST_EPIC8.md`,
> `PLAN_STUDIO_LEVEL.md` §5.5, `HANDOFF_MIX_MASTERING.md` §7.35/§7.36, `HANDOFF_NEXT_SESSION.md`,
> `docs/README.md`; changelog `[1.38.0]`.
>
> **Last updated (previous),** 2026-12-24 (Epic 9 — **delivery note: P0.5b engine error localisation
> delivered** (architecture (b); no requirement text amended, no requirement IDs added — FR/NFR
> unchanged): **P0.5b-1** (`feat/p0-5b-engine-i18n` from `main` `1dc1682`: `17c2f65` → merge
> **`bcf2837`**), **P0.5b-2** (`feat/p0-5b-engine-coverage` from `bcf2837`: `8434a64` → merge
> **`5c937d1`**; 17 files, +1 202/−85), **P0.5b-3** (`feat/p0-5b-engine-rest` from `5c937d1`:
> `e78bde0` + review-minor fix `2af7021` → merge **`a922bbe`**; 14 files, +1 354/−29).
> **Architecture (b):** `src/studio` stays canonical **EN** (`Session::getLastError()`,
> out-`error`, warning lists — CLI, logs and `RenderReport` JSON are never translated and the
> ~706 existing EN checks stay green); the UI localises **at display time** through the new
> `src/ui/EngineStatusText.{h,cpp}` (`localizeEngineMessage`/`localizeEngineMessages`/
> `sessionStatusText(String)`; inline `sessionStatusText(Session)` in `SessionStatusText.h`,
> `sessionRefusalText` alias) using the `Engine_*` keys of the existing `UiText` catalogue —
> `RRS_ENGINE_TEXT_KEYS` first inside `RRS_UI_TEXT_KEYS`, EN table = verbatim engine strings,
> RU in `UiTranslationsRu.cpp`, fallback EN, EN mode a no-op. **395 `Engine_*` keys** (13 pilot
> in P0.5b-1 + 177 in P0.5b-2 + 205 in P0.5b-3; total `RRS_UI_TEXT_KEYS` **1 347** = 952 + 395):
> Session common guards/inputs/MIDI/clips/submix/cue/insert/presets/warnings, A/B (all refusals/
> load/measure/…), mastering, automation, export/render (`WavExport`/`StemsExport`/
> `RegionExport`/`RenderReport`/region scenes + `Cancelled` → «Отменено» classified by EN),
> plugins/FX, trim templates, device errors (`AudioEngine`/`DeviceError.h`),
> `ConcertRecordDialog`, `MixRecipe` ~55 common reason fragments + `where: reason`,
> `PluginSettingsTransfer`, `StudioProject` errors + 15 warnings, `AudioImport`,
> `ConcertRecordSetup`, `ConcertRecording` UI warnings, `InputTrackModel`/`InputGrouping`, A/B
> measure, WAV export. Wiring: `MainComponent` (`applyStatus`/`showStickyStatus`/`AlertWindow`/
> `Main_ExportFailed`/`Main_StemsFailed`/`Main_SessionClosedBut`/`Main_SessionOpenedButPrevious`/
> `Main_AddedTrackProblem`/`Main_TakeNotStarted`/warning lists), `FxPanel`, `MarkerListPanel`,
> `MixerPanel`, `InputsTracksPanel`, `PluginBrowser`, `RoutingPanel`, `AbReferenceUiModel`,
> `MasteringSettingsDialog`, `DevicePanel`, `ConcertRecordDialog`, `MixFileModel.h`,
> `PluginTransferUiModel.h`; classifiers compare EN before localisation; `lastError`/out-`error`/
> report/CLI/logs stay EN. **Boundary rules:** templates with placeholders; arguments (names,
> paths, paramIDs, numbers, JSON paths) verbatim, only `{error}`/`{reason}` localised
> recursively (depth ≤ 3); RU argument dictionary `localizeEngineArgument`/
> `russianEngineArgument` — `{parameter}`/`{label}` volume/pan → RU, `{action}` (23/23
> `rejectAbMeasurementMutation` phrases), `{owner}` (`track …` → «трек …»), `{inputs}`
> (`N input(s)` → «N вх»), `{limit}` (`of N min`/`reserving N min`, incl. 1..9 min — fixed in
> `2af7021`), `{scope}` (`track N`/`bus "X"`/`clip "X" on track N`/`master`), unknown values
> verbatim; `warning: `/`error: ` prefixes → «предупреждение: »/«ошибка: »; `where: reason`
> keeps the prefix verbatim and localises a known reason; idempotency guard — a where-prefix
> already containing non-ASCII is not touched; `applyPlaceholders` single-pass;
> `tools/check_ui_ascii.py` expands nested key macros; `EngineStatusText.cpp` compiled into
> app/unit/integration (`add_test=12`). **Not translated (by design):** CLI (`main.cpp`), JSON
> report (`measureError`/`warnings`/`ok:false`), logs/diagnostics, undo names, raw Tracktion/
> JUCE/ALSA/plugin texts, technical codes/paths/names; uncovered `MixRecipe` reasons (~190
> total; composite `(skipped)` → EN fallback); `rollback incomplete:`/`unknown restore error`,
> recorder log lines, composite xrun warning; where-prefix with Cyrillic. No live language
> switch (as P0.5); no case/plural forms (neutral wording). **Reviews `code-reviewer`:**
> P0.5b-1/2/3 each **`approve with comments`** (m1..m5 in 1; m1 `{limit}` bug, m2 `{scope}`,
> m3 idempotency guard, m4 grammar, m5 cache, m6 tests in 3 — m1/m2/m4/m6 closed by `2af7021`;
> m3/m5 and engine EN-string constants/catalog drift check are follow-ups). **Gates 2 (ASan,
> 105, incremental):** P0.5b-1 on `17c2f65` — build 1 394 s, `ctest` **12/12**, `526.00 s`;
> P0.5b-2 on `8434a64` — build 1 386 s, `ctest` **12/12**, `526.64 s` (targeted
> `ui engine text*,ui text*` 16/98 062; `engine status i18n*,automation:*` 43/2 329); P0.5b-3
> on `2af7021` — build 1 403 s, `ctest` **12/12**, `531.32 s` (integration 476.40 s; targeted
> ASan `ui engine text*,ui text*` 17/17 (141 422), integration `engine status i18n*` 1/1 (98)).
> **Numbers (Release, 105):** unit **282 / 272 100**; integration `engine status i18n: UI
> surfaces localise engine errors under RU and stay canonical under EN` 1/1 (98); targeted
> 63/63 (2 543) after `2af7021`; Mac fast-set 3/3; `--i18n` OK; `add_test=12`. **Status:**
> P0.5b (1/2/3) delivered in code; manual acceptance per `MANUAL_TEST_I18N.md` §8 — pending with
> the owner (installed `f52f156` unchanged; new dmg by owner decision). Next: P5-1 on-site +
> P5-3.4 → P5-2 → package R → agent. changelog 1.37.0.)
> Previously — 1.36.0 (Epic 9 — **delivery note: P5-3.1 mono-check measurement
> delivered** (FR-MM-17, NG9; no requirement text amended, no ID added): merge **`3f0acce`**
> (`merge: P5-3.1 mono-check measurement — folded mono meter fields in --measure and report
> (FR-MM-17, NG9)`; `--no-ff --signoff`; branch `feat/p5-3-mono-check` from `main` `45054a5`:
> `51962f8` (`feat(studio): P5-3.1 mono-check measurement via engine meter (FR-MM-17)`) +
> `3284b4c` (`fix(studio): feed folded mono duplicated to 2ch LoudnessMeter`); **8 files,
> +362/−1**; new `src/studio/MonoSum.h`). Review `code-reviewer`: **`approve with comments`**
> on `3284b4c` (no blockers/majors; F1 — `MONO_CHECK.md` doc desync, closed by this docs
> commit; m1 — no CLI `--measure` auto-test; m2 — `monoBuffer` allocated for a mono file too).
> **ASan gate on `3284b4c` (105, incremental):** build `1 366 s`, `ctest` **12/12**,
> **`527.53 s`** (integration `473.45 s`, unit `7.43 s`); targeted ASan `mono check:*`,
> `mastering render*`, `WavExport*`, `render report*`, `region export*`, `stems export*`,
> `A/B reference:*` — **41/5 376**. Numbers (Release, 105): unit **272 / 193 325** (Mac
> 272 / 193 312); targeted 41 cases (5 374 assertions); Mac fast-set 3/3; `--i18n` OK;
> `add_test=12`. **Delivered:** `MonoSum.h` (pure inline: `foldGain = 0.5f`,
> `foldSample(L,R) = 0.5*(L+R)`, `foldStereoToMono`, `computeDeltaStereoMonoLu` — non-finite
> → 0); `WavFileMeasurements` (`Measurements`) additive `monoSumIntegratedLufs`,
> `monoSumTruePeakDb`, `deltaStereoMonoLu` (`= monoSumIntegratedLufs − integratedLufs`);
> `measureFileControlled` (same path for `--measure` and the background report measurement):
> one streaming pass (`blockSize = 16384`, no full-file load), a **second 2-channel
> `te::LoudnessMeter`** on the folded mono `mono = 0.5*(L+R)` **duplicated to L and R**
> (dual-mono, so BS.1770 sums channels like the stereo file's meter: correlated `L=R` → delta
> 0, uncorrelated ≈ −3 LU, anti-phase collapses); mono file — no second meter, fields copied
> from `integratedLufs`/`truePeakDb`, `delta = 0`; `>2` channels — only the first L/R are
> folded (the existing stereo `integratedLufs` still counts all channels); `monoSumTruePeakDb`
> — TP of the folded signal (duplication does not change TP); existing fields/`valid`/`error`/
> cancel untouched; NG9 — engine `LoudnessMeter` only; `RenderReport` writes the same 3 fields
> into `measured` additively (`measureError` → `measured:null`, `ok:false`, no new keys);
> `main.cpp` `--measure` JSON prints the 3 fields additively (no per-field `--help`; the usage
> header comment only). Tests: unit `mono check: fold-down arithmetic and stereo/mono delta`
> (17), `render report:*` (81, incl. failure with no new keys); integration `mono check:
> engine meter on folded mono and delta contract` (real WAVs + engine meter, correlated /
> anti-phase / wide / mono / 4-channel / silence / missing), `mastering render:*` extended;
> regress 41/5 374. **Facts (48 kHz/24-bit, 1.5 s, amplitude 0.5, engine meter):** correlated
> `L=R` (440 Hz) → `delta = 0.0`, `monoSumIntegratedLufs = −6.7036` (=
> `integratedLufs`), `monoSumTruePeakDb = −6.0206` (= TP); wide (L 440 / R 660) →
> `delta = −3.0104`, `monoSum = −9.6367` (stereo `−6.6263`), `monoSumTruePeakDb = −6.439`;
> anti-phase (`L=−R`) → `monoSum = −100 LUFS` (floor), `monoSumTruePeakDb = −100`,
> `delta = −93.2964`; mono file → fields = existing, `delta = 0.0`; hard-panned/one-sided
> stereo → `delta ≈ −3.01 LU` (interpretation note); 4 channels → `monoSum` independent of
> ch3/ch4 (equals the correlated stereo reading); silence → `−100/−100`, `delta = 0`;
> missing file → invalid (as before). **Follow-ups (not blockers):** F1 docs sync (this
> commit); m1 — CLI `--measure` auto-test/smoke; m2 — do not allocate `monoBuffer` for a mono
> file; P5-1 on-site external plugins; P5-2 own plugin; P5-3.4 guide/examples
> `MIXING_GUIDE §6.1`; manual acceptance `[5-3]` on a new build.
> Statuses updated in `PLAN_STUDIO_LEVEL.md` §5.5, `EPIC9_GAPS.md` §5.6,
> `HANDOFF_MIX_MASTERING.md` §7.33, `MANUAL_TEST_P5.md`, `MONO_CHECK.md` (contract §2/§3/§4/§5/§7
> synced to dual-mono measurement).
> Previously — 1.35.0 (Epic 9 — **delivery note: P5-0 docs delivered** (docs-only, no
> requirement change, no ID added; P5-1..P5-4 pending): **ADR 0006** Accepted
> ([`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md),
> D34/FR-MM-17/NG9/FR-MM-2/NFR-L-5; recorded 2026-12-24 for the owner decisions of 2026-12-19);
> **mono-check contract** [`MONO_CHECK.md`](MONO_CHECK.md) (measurement via the engine
> `te::LoudnessMeter` on the folded mono sum `0.5*(L+R)`, additive fields
> `monoSumIntegratedLufs`/`monoSumTruePeakDb`/`deltaStereoMonoLu` in `--measure` JSON and
> `.report.json` `measured`; CLI/report in v1, no UI control); **P5 manual checklist skeleton**
> [`MANUAL_TEST_P5.md`](MANUAL_TEST_P5.md); `PLUGIN_SET.md` §4
> candidates remain unapproved (on-site pending, P5-1); `NOTICE`/`LICENSES`/`DEPENDENCIES` of
> the studio unchanged (plugins are never bundled, NFR-L-5); statuses updated in
> `PLAN_STUDIO_LEVEL.md` §5.5, `EPIC9_GAPS.md` §5.6, `HANDOFF_MIX_MASTERING.md` §7.32).
> Previously — **delivery note: P2-1e verification/extra tests delivered**
> in `main` — merge `fdf16e6` (`merge: P2-1e verification — render, relocation, orphan and mute/solo
> audio tests (FR-AUT-7)`; `--no-ff --signoff`; branch `feat/p2-1e-verification` from `main`
> `762f4da`: `e9672f3`
> (`test(studio): P2-1e verification — track/pair renders, reopen/relocation, master/pair orphan,
> master mute pan…`) + review-minor fix `2c9a180`; only `tests/test_integration.cpp`, +655).
> Review `code-reviewer`: **`approve with comments`** on `e9672f3` (no blockers/majors; minors
> m1–m4 closed by `2c9a180` — structural `notes.json` audit, repeated orphan reopen, pair-pan
> margin comment ~7.2 dB, pair volume `Approx(12.0).epsilon(0.15)`). ASan gate on `2c9a180` (105,
> incremental): `ctest` **12/12**, **`521.51 s`** (integration `471.41 s`, unit `3.50 s`);
> targeted ASan `automation:*` **42/42 (2 272)**. Numbers (Release, 105): unit **271 / 193 303**;
> new P2-1e **5/5 (262 assertions)**; `automation:*` **42/42 (2 273)**; regress **80/80 (7 497)**;
> Mac fast-set 3/3; `--i18n` OK; `add_test=12`. Five new integration tests (`automation:*`,
> FR-AUT-7): (1) track volume / pair volume / pair pan curves change the render (track volume
> **12.00 dB**, pair volume **12.00 dB**, pair pan ±1 shift **7.23 dB**); (2) curves and modes
> survive reopen and a moved session directory (`sourceFile.existsAsFile()` re-points audiofiles;
> `notes.json` without a second copy of curves); (3) orphan curves on the master and a linked
> pair still open, warn (`ignored orphan automation curve for missing parameter '…'`),
> `getIgnoredOrphanAutomationCount()==2`, are preserved and survive a third reopen; (4) master
> mute silences the render even with a master pan curve (peak < 0.001, curve untouched);
> (5) a muted track with a volume curve renders silent, solo keeps the explicit mute/curve,
> un-solo restores. **P2-1 (1a–1e) fully delivered in code**; manual acceptance of P2 on the
> installed `f52f156` stays owner-pending; a new dmg — by owner decision.
> **FR-MM-15 curated set (P5-0 scout research, docs-only; on-site checks pending):**
> `docs/PLUGIN_SET.md` §4 lists doc-verified candidates (no binaries bundled) — #1
> **x42-limiter / dpl.lv2 v0.7.3** (GPL-3.0, LV2, true-peak toggle, ceiling −10…0 dB step 0.1,
> macOS universal pkg, Linux tar.gz/apt; on-site check pending), #2 **LSP Limiter `lsp-plugins`
> 1.2.38** (LGPL-3.0, True Peak modes since 1.2.24, Linux official archive, macOS source-only;
> apt 1.2.14 lacks True Peak), **LoudMax v1.47** (closed freeware, macOS-only, owner decision),
> baseline **Apple AUPeakLimiter**; plugin-free path `cm master`/ffmpeg. **LV2 hosting is on by
> default** (`RAW_RADIO_STUDIO_ENABLE_LV2=ON`, opt-out `-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF`);
> on-site verification (state ≤ 2 MiB, scan/load, render −13.5/TP) — P5-1; **ADR 0006 Accepted**
> (2026-12-24, [`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md));
> mono-check contract [`MONO_CHECK.md`](MONO_CHECK.md) (P5-0 docs; **P5-3.1 measurement delivered `3f0acce`**).
> Previously — **delivery note: P4-4 per-session mastering settings and
> dialog is delivered** in `main` — merge `804fac8` (`merge: P4-4 per-session mastering settings
> and dialog (FR-MM-10, FR-MST-2/5/7)`; `--no-ff --signoff`; branch `feat/p4-4-mastering` from
> `main` `b707f37` (UX spec `docs/UX_MASTERING_SETTINGS.md`): `40a3902`
> (`feat(studio): P4-4 per-session mastering settings and dialog (FR-MM-10, FR-MST-2/5/7)`) +
> review fixes `075f7c4` (M1 + m1–m4), `57a6f4d` (M-new + m-a–m-e); **21 files, +3 459/−121**;
> new `src/studio/MasteringTargets.h`, `src/ui/MasteringSettingsModel.h`,
> `src/ui/MasteringSettingsDialog.{h,cpp}`, `src/ui/ActionRowLayout.h`,
> `assets/icons/sliders-horizontal.svg`). Review `code-reviewer`: round 1 **`changes requested`**
> (M1 — `--true-peak` on a plain session did not enable `normaliseByLUFS`, the flag was inert;
> m1 — rollback on a `save()` error left a failed transaction in redo; m2 — dialog callback
> without `sessionSerial`; m3 — test gaps/precision/CLI binary; m4 — locale-dependent `strtod` in
> `parseNumeric`) → `075f7c4` → delta `changes requested` (M-new — `saveInternal(false)` without
> lifting monitoring bypass/bus-listen leaked the temporary state into `.tracktionedit` and the
> bypass stayed; m-a — callback check order; m-b — silent-rename-fail test; m-c — error text
> fallback; m-d — CLI parser `strtod`; m-e — nits) → `57a6f4d` → delta **`approve with
> comments`** (no blockers/majors). Gate: ASan on `57a6f4d` (105, incremental build `1 377 s`)
> **12/12 `513.82 s`** (integration `463.77 s`); targeted ASan `mastering settings:*`,
> `mastering render*`, `WavExport*`, `A/B reference:*` — 40/40 (5 513). Numbers (Release, 105):
> unit **271 / 193 303** (Mac 271 / 193 290); `mastering settings:*` **10/10 (454)**; regress
> **150/150 (10 131)**; Mac fast-set 3/3; `--i18n` OK; `add_test=12`. **Delivered (FR-MM-10,
> FR-MST-2/5/7, R6-9):** `MasteringTargets.h` (pure: `WavExportMastering`/`defaultMastering()`
> moved from `WavExport.h`, `MasteringSettings`, `validate`/`parseNumeric`/`canonicalize`/
> `toJson`/`fromJson`/`sameSettings`/`toWavExportMastering`/`applyCliOverrides`; target
> −70.0…0.0, ceiling −30.0…0.0, defaults `{true, −13.5, true, −1.0, false}`; locale-independent
> `parseNumeric` accepts `,`/`.`, rejects exponent/leading dot; JSON 5 keys, per-field default,
> `dither` always false; stored targets quantised to 0.1 dB; `--true-peak [ceiling]` enables
> `normaliseByLUFS` + `limitTruePeak`; `--plain-render` turns both off; conflict → exit 2);
> per-session targets in the Edit property `rrsMasteringTargets`
> (`getMasteringSettings()`/`setMasteringSettings(settings, error)`, aliases, one undo
> `"Mastering settings"` + save, equal value no-op, A/B guard, quiet save lifting monitoring
> bypass/bus-listen, rollback via `undoCurrentTransactionOnly()` without redo debris, stored
> targets quantised to 0.1 dB); precedence **CLI > session > defaults**; GUI
> `exportSession`/`exportRegion`/Markup `Export mix` use `masteringForSession(session)` and the
> report `targets.*` states the actual render values; `MasteringSettingsDialog` (modal 440×330,
> Esc=Cancel/Enter=OK/Tab 1..7, `Normalise by LUFS` + `Target (LUFS)` −70…0, `Limit true peak` +
> `Ceiling (dBTP)` −30…0, validation `,`→`.`, static `Dither: off (24-bit)` without a toggle,
> hold-back caveat + CLI-override note, `Reset to defaults`/`Cancel`/`OK`, statuses
> `Mst_Saved*`/`Mst_SaveFailed{error}`); icon-only `masteringButton` in the toolbar after
> `stemsButton` + `Mastering settings...` (`Marker_MenuMastering`) in the Markup export menu,
> disabled while `anyExportBusy()` (incl. A/B measurement) and without a session,
> `sessionSerial` + `SafePointer` in the callback, `ActionRowLayout.h` gap 8→6 (5th button does
> not wrap at 1100×820); **28 new keys** EN/RU (`Main_BtnMastering`, `Main_MasteringTip`,
> `Marker_MenuMastering`, `Mst_*`). **Decisions:** **R6-9 dither — off at 24-bit confirmed**
> (fixed, no toggle/CLI v1; `targets.dither=false`); brickwall/−13.5 LUFS — no own DSP
> (NG9/D34), external limiter via the existing host or `cm`/ffmpeg outside the studio; docs
> `docs/PLUGIN_SET.md` (FR-MM-15 framework; concrete VST candidates **not approved** — research
> in progress, binaries never bundled). **P4 (P4-1..P4-4) fully delivered in code; manual
> acceptance of P4 (`[4-1]`–`[4-4]`, incl. dialog/toolbar/RU visuals) and new dmg —
> owner-pending; next P5 → P0.5b → R → agent; P2-1e.** Installed build `f52f156` unchanged.
> Follow-ups (not blockers): one private bypass/bus-listen lift helper; CLI number format in
> `USAGE`; dead `editFile == File()` branch / early `isWriteSuppressed()` exit; pre-existing
> `bypass: autosave lifts and restores the monitoring bypass` flake (2/8 Mac runs under load);
> real dialog launch/modality manual; silent-fail test skipped on root/Windows; Windows branch
> not built. Previously — **delivery note: P4-3c reference A/B panel UI is
> delivered** in `main` — merge `922a110` (`merge: P4-3c reference A/B panel UI, model and i18n
> (FR-AB-1…5)`; `--no-ff --signoff`; branch `feat/p4-3c-ab-ui` from `main` `cd0da4f` (UX spec
> `docs/UX_AB_REFERENCE.md`): `6de5706` (`feat(studio): P4-3c reference A/B panel UI, model and
> i18n (FR-AB-1..5)`) + review fixes `c4384e9`, `9996aad`, `c5bd920`; **16 files, +4 053/−6**;
> new `src/ui/AbReferenceUiModel.h`, `src/ui/ReferenceAbPanel.{h,cpp}`). Review `code-reviewer`:
> round 1 **`changes requested`** (M1 selection pin not reset; M2 `composeRows` lost meta in
> measuring/cancelling; M3 raw `this` in the async `FileChooser` callback `chooseAbReference`;
> M4 selection span not clamped to the Edit length; m1 `Ctrl+T` on Mac; m2 repaint when only the
> reference name/path changes; m3 loader failure without `onStatus`; m4 direct load methods
> without the lock/`exportBusy` check) → `c4384e9` (also found and fixed a LevelMeasurer UAF in
> `buildConcertEdit`) → delta `changes requested` (B1 UAF still in `beginConcertRecording`/
> `removeAudioTrack`/`removeCueMix`/`discardNewInstrumentTrack`; M1 `pinned` change without
> repaint; m1 stale `localLoadError`; m2 hotkey test) → `9996aad` → delta `changes requested`
> (B1 early-failure `buildConcertEdit` + `openConcertSession` `edit.reset()` without detach; M1
> meter attach test before removal; m1 submix move; m2 master-meter identity) → `c5bd920` →
> delta **`approve with comments`** (no blockers/majors). Gate: ASan on `c5bd920` (105,
> incremental build `1276 s`) **12/12 `503.35 s`** (integration `453.07 s`); targeted ASan
> `meters:*`, `concert session:*`, `A/B reference:*`, `reference A/B UI panel:*` — 30/5 221.
> Numbers (Release, 105): unit **267 / 189 349** (Mac 267 / 189 336); targeted **104 / 8 740**;
> B1 tests **2 / 43**; `concert session:*` 10/181; Mac fast-set 3/3; `--i18n` OK; `add_test=12`.
> **Delivered (FR-AB-1…5 UI; P4-3 fully delivered in code — P4-3a `d94d6c8` + P4-3b `bf40b03` +
> P4-3c `922a110`):** `ReferenceAbPanel` — compact **56 px** bar (3 rows 22+14+14, padding
> 10×3) in the right column above the bottom panel (not inside `MixerPanel`; master budget
> 220/22/25 and presets untouched), visible `!concertMode && hasEdit && (tracks>0 ||
> hasAbReference()) && height ≥ 142 (56+6+80)`; row1 `[A/B] [source] filename…` +
> `[Session][Selection] [MIX][REF] [Measure|Cancel] [Clear] [Load default] [WAV...]` (painted
> chips 22 px, hover/disabled/active/pressed, hit = rect, tooltips), row2 status (hint/
> notMeasured/measuring NN%/measuredLine/cancelling/error/loadError), row3 deltas + meta (rate
> kHz / ch / dur / UTC date), 2 px accent progress; 15 Hz timer + `ChangeListener` (row cache,
> paint without reading `Session`), `TooltipClient`; pure `AbReferenceUiModel.h` (`abrefui`
> state priority `locked > exportBusy > loadError > empty/loaded/measured(+error)`,
> `classifyMeasurementDone`, span `Selection`/`Session` with clamp `[0, editLength]`, selection
> pin reset and no resurrection, scope label frozen on success, loader failure → `loadError`,
> error over a valid reference keeps the old one, stale `localLoadError` never masks a new async
> loader failure); controls `Load default` (`rrs::ab_reference::findDefaultAbReference` +
> `loadAbReference`; disabled without a cm root + `Ab_NoProjectTip`), `WAV...` (`FileChooser`
> `*.wav`/`Kind::reference`, `LastDirectoryStore::Kind::reference`, `SafePointer<MainComponent>`
> + `serialAtOpen` + `actionEnabled(chooseFile)`), `Clear` → `clearAbReference()` (not saved),
> `MIX↔REF`, `Measure` → `startAbMeasurement`, `Cancel` → `cancelAbMeasurement()` +
> `Ab_Cancelling`, `T` hotkey (after `anyExportBusy()`, transport gate, no modifiers incl.
> `Ctrl` on macOS, repeat guard, no reference → not consumed), `setExportBusy` on foreign
> export/stems/region, own lock (only `Cancel` active), `editlock::lockedPanels` stays **7**,
> engine errors EN under `Ab_Failed`/`Ab_LoadFailed`; **38 new `Ab_*` keys** EN/RU (budgets);
> `last directory: reference`. **Session bonus (LevelMeasurer UAF):** `detachMeters()` before
> each `edit->deleteTrack` (`removeAudioTrack`, `buildConcertEdit`, `beginConcertRecording`,
> `discardNewInstrumentTrack`, `removeCueMix`), early-failure `buildConcertEdit` never attaches
> meters, `openConcertSession` failure branches and `beginConcertRecording` `track==nullptr`
> detach defensively, `refreshMetersIfNeeded()` checks `metersMatchCurrentTracks()` (incl. master
> identity) and refreshes after `addTrackToSubmix`/`removeTrackFromSubmix`, test hook
> `setConcertBuildFailForTests`, ASan B1 regressions. **Manual acceptance `[4-3c]` and new dmg —
> owner-pending; next P4-4.** Installed build `f52f156` unchanged. Follow-ups (not blockers):
> B1 tests on fixed 150 ms; `hasTrackMeterClientForTests()` does not check identity; defensive
> `detachMeters()` is a fallback; `metersMatchCurrentTracks()` when `masterMeter==nullptr`;
> `decideAbHotkey`/`keyPressed` e2e test; unguarded Session mutators / weak cue-convert guard
> tests; `close()` + `routingSavePending`; the `ab` block is not written by the GUI v1 report;
> `getAbReferenceInfo().measured` not filled; Windows branch not built; manual audio/click-free.
> Previously — **delivery note: P4-3b reference A/B plugin, streaming
> sync, session API and report is delivered** in `main` — merge `bf40b03` (`merge: P4-3b
> reference A/B plugin, streaming sync, session API and report (FR-AB-1…5)`; `--no-ff
> --signoff`; branch `feat/p4-3b-ab-plugin` from `main` `d94d6c8`: `a56a8c5` + review fixes
> `a755850`, `858b600`, `b3642ec`; 17 files, +5 173/−34; new
> `src/studio/AbReferencePlugin.{h,cpp}`, `src/studio/AbCrossfade.h`). Base: P4-3a reference A/B
> model — merge `d94d6c8` (`feat/p4-3a-ab-model`: `4af07a3` + `8888fd8`). Review `code-reviewer`:
> round 1 **`changes requested`** (M1 offline isolation/restore; M2 master gain/pan; M3
> sample-rate race; M4 Edit not guarded) → `a755850` → delta `changes requested` (M2 blocker:
> master automation/side effects of `setParameter`; M4 incomplete; `error` out-param;
> false-positive `mutError`) → `858b600` → delta `changes requested` (`setMonitoringBypass`/
> `removeInstrument`/`convertTrackToMidi`/cue/submix/send/`setTrackMakeupDb`/metronome/presets/
> routing persist; `&error`) → `b3642ec` → delta **`approve with comments`** (no blockers/majors).
> Gate: ASan on `b3642ec` (105, incremental build 1140 s) **12/12 `492.68 s`** (integration
> `442.46 s`, unit `3.45 s`). Numbers: unit **258 / 185 834**; `A/B reference:*` **16 / 4 753**;
> regress green (incl. `master loudness*` 1/549, `master chain*` 3/111, `automation:*` 37/2 011);
> Mac fast-set 3/3; `--i18n` OK; `add_test=12`. **Delivered (FR-AB-1…5 core):**
> `AbReferencePlugin` (`xmlTypeName="rrsAbReference"`, system-insert in the master chain after the
> loudness meter / before master volume; read-only streaming with loader thread, resample to the
> session rate, bounded SPSC ring, `rc.editTime` sync, equal-gain crossfade ~10 ms,
> attenuation-only match gains, sample-rate epoch, bypass in offline render, master mute also
> silences the reference, loader failure state); `AbCrossfade.h`; `Session` A/B API
> (`loadAbReference`/`clearAbReference`/`hasAbReference`/`getAbReferenceInfo`/`setAbMonitorMode`/
> `getAbMonitorMode`/`toggleAbReference`/`getAbComparison`/`startAbMeasurement`/
> `cancelAbMeasurement`/`isAbMeasuring`/`getAbMeasurementProgress`/`getAbReportSnapshot`/
> `stopAbForRender`/`clearAbForRender`, `ensureMasterAbPlugin` fail-closed); transient A/B
> excluded from render/stems/recipe/scene/notes/`masterChain`; background measurement with
> offline isolation/restore, temp mix without the monitor limiter, post-master reference
> transform, refusals on master vol/pan automation/recording/mode≠read and on `masterMuted`;
> Edit lock `rejectAbMeasurementMutation` (207 places) / `isEditLockedByAbMeasurement()`;
> report `ab` only when an explicit valid snapshot is passed. **UI (panel/switch/provenance/
> delta/measuring states, i18n, manual checklist) — P4-3c pending; next P4-3c → P4-4; R6-9
> dither — owner decision.** Installed build `f52f156` unchanged; new dmg by owner decision.
> Previously — **delivery note: P4-2 render hardening is delivered** in `main` — merge `36f2f9a` (`merge: P4-2 render hardening — CLI validation, selected tracks,
> progress/Cancel, NFC and ±1 ms (FR-MST-3/4/5)`; branch `feat/p4-2-render-hardening` from `main`
> `524bd32`: `e8a5dae` + review fixes `2d63dde`, `99b3a66`, `e0f07df`, `fa5f1be`; 22 files; new
> `src/studio/{ExportCli,UnicodeNfc,WavRenderStage}.h`, `src/ui/RegionExportOutcomeUi.h`;
> `src/studio/ExportSelection.h` changed, not new). Review `code-reviewer`: 1st round `approve with
> comments` → `changes requested` ×3 (NFC CCC not per `UnicodeData`; post-join `failed` race in
> `MainComponent`; region-cancel classification in `MarkerListPanel` by a flag instead of the
> actual `Outcome`) → final **`approve with comments`** on `fa5f1be`. Gate: ASan on `fa5f1be`
> **12/12 `466.22 s`** (105; incremental build `569 s`; integration `416.24 s`, unit `3.42 s`).
> Numbers: unit Mac 252 / 183 560, 105 Release 252 / 183 573; targeted `region export*,
> WavExport*` **13/13 (322)**; regress **95/95 (4 843)**; Mac fast-set 3/3, `--i18n` OK,
> `add_test=12`. **Delivered (FR-MST-3/4/5/7):** CLI validation (`ExportCli.h`: `--normalise-lufs`/
> `--true-peak`/`--plain-render` without `--export-session`/`--export-regions` → exit 2 before
> `--version`/`--measure`/`--list-plugins`/selftests); selected tracks for `--export-session`/
> `--export-regions` (`ExportSelection.h` `mapTrackSelection`, `params.tracksToDo`, report
> `selection: { kind: "tracks", trackNumbers }`, stale list fails before `createDirectory()`);
> progress/Cancel for a single session export and a region (modal `AlertWindow`, stages
> `rendering`/`measuring`, `cancelAndWait()`, `WavRenderStage.h` post-join race decision,
> `RegionExport::ExportControl`, `RegionExportOutcomeUi.h`, keys `Main_ExportRendering`/
> `Main_ExportMeasuring`/`Main_ExportCancelled`); `UnicodeNfc.h` (`nfc::normalize`, CCC table per
> `unicodedata` 13.0) for region/scene labels and names; ±1 ms test; P4-1 follow-ups m2/m4/m6.
> **P4-2 delivered; next P4-3 → P4-4; R6-6 A/B open (P4-3), R6-9 dither — owner decision.**
> Installed build `f52f156` unchanged. Previously — **delivery note: P4-1 master meter LUFS-M and
> background render report is delivered** in `main` — merge `efd5a36` (`merge: P4-1 master meter LUFS-M and
> background render report`; branch `feat/p4-1-meter-report` from `main` `0c91e0c`: `db548c0` +
> `c6f3813` + `bd0a231`; 13 files, new `src/studio/RenderReport.{h,cpp}`). Review: round 1
> `approve with comments` on `db548c0` → fix `c6f3813` → delta review `approve with comments` →
> test minors `bd0a231`. Gate: ASan on `c6f3813` 12/12 `454.67 s`; on the final `bd0a231` **12/12
> `457.68 s`** (105; incremental build). Numbers: unit **246 / 183 268**; Release targeted
> **103/103 (5 043)**, incl. `mastering render*` **7/7 (168)**; Mac fast-set 3/3, `--i18n` OK,
> `add_test=12`. **Delivered (FR-MST-1/6/7):** master meter **LUFS-M** (5th row, block 45 px, key
> `Master_MeterMomentary`); `masterChain[].version` (external `desc.version`, builtin studio
> version, fallback `"unknown"`); background measurement/report (temp WAV → worker thread
> `te::LoudnessMeter` → temp JSON + atomic rename; `Handle::getStage()/getReportProgress()/
> cancelAndWait()`; `ok`; on measurement failure WAV valid, `ok:false`, `measured:null`,
> `measureError`); WAV+report installed transactionally (`installPairAtomically`). **P4-1
> delivered; next P4-2 → P4-3 → P4-4; R6-6 A/B open (P4-3), R6-9 dither — owner decision.**
> Installed build `f52f156` unchanged. Also delivered (refactor, no behaviour change): **P2-2
> review dedup** — merge `0c91e0c` (branch `refactor/p2-2-dedup` from `main` `584ca0c`: `26c772c`
> + fix `330ea2e`; 14 files, new `src/studio/AutomationCurveMatch.h`; review `approve with
> comments`, minors m1–m5 closed by `330ea2e`; ASan on `330ea2e` 12/12 `449.78 s`; unit 244 /
> 183 172); no requirement change. Previously — **delivery note: P2-2d plugin parameter UI is
> delivered**
> in `main` — merge `4735bd4` (`merge: P2-2d plugin parameter UI — lane FX picker, FX ParamRow,
> AUTO/WR badges (FR-AUT-6/8)`; `--no-ff --signoff`; UX spec `e5ec6f4`; branch
> `feat/p2-2d-plugin-ui` from `main` `e5ec6f4`: `added2b` + `a727faf` + `e9cd17a` + `e9184eb`).
> Review: round 1 **`changes requested`** on `a727faf` (blocker B1 — a refused
> `beginPluginAutomationWrite` in an FX row fell through to the static path / broke an `Automation
> pass`; major M1 — `AUTO` threshold 62 px vs canon 54; minors) → fix `e9cd17a` → delta review
> **`approve with comments`** (B1/M1 closed; minors in follow-ups) → on the ASan gate an
> over-constrained B1 test was found (`getUndoDescription` after `save()` with an external curve:
> `ExternalPlugin::flushPluginStateToValueTree` adds an empty undo action — pre-existing) → test
> fix `e9184eb` (separate builtin/external sessions) → gate 2 on `e9184eb` (Linux-105): Release
> **12/12** `387.21 s`, ASan **12/12** `448.98 s` (full ASan build `1309 s`; Release build
> `146 s`). Local facts (Release): unit **245 / 185 437**, integration `automation:*` **37/37
> (2 032)**, `fx panel*` **2/2 (174)**, `automation fx picker:*` **1/1 (41)**, `mix recipe v5:*`
> 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831),
> `plugin transfer*` 13/13 (462); Mac fast-set 3/3, `check_ui_ascii.py src --i18n` OK,
> `add_test=12`. **Plugin parameter UI (FR-AUT-6/8 phase 2, P2-2d; 19 files):** new
> `src/studio/PluginAutomationTarget.h`, `src/ui/AutomationFxPicker.h`; changed
> `src/studio/Session.{h,cpp}`, `src/ui/{AutomationLaneLayout,AutomationLaneModel,MixerLayout,
> FxWindowModel}.h`, `src/ui/MainComponent.{h,cpp}`, `src/ui/FxPanel.{h,cpp}`,
> `src/ui/MixerPanel.{h,cpp}`, `src/ui/UiText.{h,cpp}`, `src/ui/UiTranslationsRu.cpp`,
> `tests/test_studio.cpp`, `tests/test_integration.cpp`. FX chip `FX ▾` + popover (builtin/external
> groups, `(k)` disambiguation, check mark, scroll, keyboard, Esc/click-out, empty state;
> bypassed/inactive/missing/instrument filtered out), plugin lane (normalised axis 0..1, grid
> 0/0.5/1, 2-line gutter, readout from `formatPluginParameterValue` with cache, gestures/undo
> plugin-kind, live `WR`/30 Hz poll only while recording/in a pass), persist
> `ui.automationFxTarget`/`ui.automationMasterFxTarget` (old `ui.automationParam`/
> `ui.automationMasterParam` compatible; unresolvable → fallback `Vol` without rewriting keys);
> master plugin — curves/points allowed, mode disabled + `Auto_MasterPluginNoWrite`, no `WR`;
> track plugin shares `Track::automationMode`; builtin `ParamRow` 54 px + `AUTO`/`WR` badges under
> the label + write-on-move drag via `begin/update/endPluginAutomationWrite` (refusal B1 never
> falls into the static path), otherwise static + `Auto_NotPlayingHint` (master — static +
> tooltip); external — view toggle `[Editor][Automation]` in the right header (editor hidden, not
> destroyed), 28 px rows (normalised slider/readout, `AUTO`/`WR`, `Auto_FxParamsEmpty`); mixer
> `AUTO` min **24 px**, hidden on strips **< 54 px** (`autoBadgeMinStripWidth = 24+2+12+2+14`),
> armed on a plugin curve/track mode, `WR` on track plugin recording (master — volume/pan only);
> **10 new keys #40–#49** (`Auto_ParamFx`, `Auto_FxChipTip`, `Auto_FxPickerTitle`,
> `Auto_FxPickerEmpty`, `Auto_FxRowAutoTip`, `Auto_FxRowWriteTip`, `Auto_MasterPluginNoWrite`,
> `Auto_FxViewEditor`, `Auto_FxViewAutomation`, `Auto_FxParamsEmpty`) — **49 `Auto_*` in total**,
> existing 39 untouched. Backend/follow-ups: no-op set/clear (ε time 1e-9/value,curve 1e-6)
> without undo/save/restart; ε `valuesClose` (Inf/NaN → false) in `setPluginParameterValue`/
> builtin/master setter; external identity trim + case-insensitive; `ExternalPluginParameterUndoAction::perform
> == false` → error without save/notify; `formatPluginParameterValue(target, normalized)`;
> `serializePluginParameterTarget`/`resolvePersistedPluginParameterTarget` (strict percent codec:
> `%FF`/`%00`/invalid UTF-8 refused); `curveTargetForLane`; mixer helpers; `!isRendering()` guard
> in `pause()/stop()/suspendAutomationWriteForRecording()` (+ timer); double-toast throttle 300 ms
> (`shouldReportPassRecorded`); `sceneChangeInvalidatesLaneCache`. **P2-2a–2d delivered
> (`a666dee`/`56ca1ba`/`8ea56b9`/`4735bd4`), 2e — this docs package.** Installed build `f52f156`
> (`51fd6e04…`/dmg `3335bcd6…`) is unchanged — P2-2 (2a–2d) is not in it; awaiting owner
> acceptance; a new dmg is built by owner decision (after 2d/2e). Open follow-ups (2d) —
> `EPIC9_GAPS.md` §5.4z8: n1, n3, n4, n5, m10, tests.
>
> Previously, 2026-12-22 — **delivery note: P2-2b plugin parameter write-on-move
> is delivered** in `main` — merge `8ea56b9` (`merge: P2-2b plugin parameter write-on-move
> (FR-AUT-8)`; `--no-ff --signoff`; branch `feat/p2-2b-plugin-write` from `main` `374a057`:
> `c355aee` (`feat(studio): plugin parameter write-on-move (P2-2b, FR-AUT-8)`)). Review
> **`approve with comments`** on `c355aee` (no blockers/majors; minors in follow-ups). Gate 2 on
> `c355aee` (Linux-105): Release **12/12** `385.04 s` (build 132 s), ASan **12/12** `444.56 s`
> (configure→build ~1046 s; the first local ssh dropped at the 900-second tool limit during the
> ASan build, the remote process continued and the `ctest` log confirmed 12/12, exit 0 — not a
> gate failure). Local facts: unit **244 / 184 132**, integration `automation:*` **33/33 (1 741)**,
> `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*`
> 40/40 (1 831), `plugin transfer*` 13/13 (462); Mac fast-set 3/3, `check_ui_ascii.py src --i18n`
> OK, `add_test=12`. **Plugin-parameter write-on-move (FR-AUT-8 phase 2, P2-2b):** `Session` API
> `beginPluginAutomationWrite(target, error, persist=true)` /
> `updatePluginAutomationWrite(target, normalisedValue, error)` /
> `endPluginAutomationWrite(target, error)`, `isPluginParameterAutomationRecording(target)`,
> `getPluginParameterAutomationValue(target)` (normalised 0..1); one pass = one undo transaction
> `Automation pass`, one save at the end, an empty pass (the engine wrote nothing) leaves no
> undo/save, `persist=false` writes nothing; writing through the engine
> (`parameterChangeGestureBegin/End` + `setParameter(pluginparam::normalisedToNative(valueRange,
> v), sendNotification)`, 10 Hz engine flush); NaN/±Inf and values outside 0..1 are refused with
> an EN error (no clamp). A track plugin shares `Track::automationMode` with volume/pan; `read` /
> not-playing / `isRecording` / `isRendering` refused; a mode change keeps points; **master plugin
> write is refused** (`Master plugin parameters do not support write-on-move.`), master curves
> read/recipe work without write. Touch/write punch-out at gesture end (`write→latch` by the
> engine), latch until stop, plugin-carrying play-start punch-in in
> `beginAutomationPassForPlayStart`; offline-render resume; `!edit->isRendering()` in the finish
> timer and the begin/update guards. Refusals: master / clip (`clipIndex >= 0`) / instrument /
> protected / inactive / missing / no param, a second target while a pass is open,
> volume/pan↔plugin pass mutual exclusion, mutation API (`set/clearPluginParameterAutomation`,
> point CRUD) during an open pass; **linked-pair member plugin write allowed** (the pair API
> covers only volume/pan; separate test), the volume/pan pair refusal is kept. 4 new integration
> cases (33 `automation:*` in total; old tests unchanged — 0 deleted lines). Next: **P2-2d** UI
> lane picker / FX ParamRow → **P2-2e**. Installed build `f52f156` (`51fd6e04…`/dmg `3335bcd6…`)
> is unchanged — P2-2b is not in it; awaiting owner acceptance; a new dmg is built after 2d / by
> decision.
>
> Previously, 2026-12-22 — **delivery note: P2-2c recipe v5 (`pluginAutomation[]`)
> is delivered** in `main` — merge `56ca1ba` (`merge: P2-2c recipe v5 — pluginAutomation[]
> (FR-AUT-7/8)`; `--no-ff --signoff`; branch `feat/p2-2c-recipe-v5` from `main` `11fed4f` (code
> base `a666dee`): `985aac9` (`feat(studio): recipe v5 plugin automation (P2-2c, FR-AUT-7/8)`) +
> fix `1fdba0d` (`fix(studio): recipe v5 review — deferred planned external param check, keep-set
> reachability (P2-2c)`)). Review round 1 **`approve with comments`** on `985aac9` (no blockers;
> 2 majors — M1 contract/test of the deferred `paramId` of a planned external, M2 keep-set for
> skipped-optional in `pluginsExact` — plus minors) → fix `1fdba0d` → delta review **`approve
> with comments`** (no blockers/majors; M1/M2 closed, minors in follow-ups). Gate 2 on `1fdba0d`
> (Linux-105): Release **12/12** `381.80 s`, ASan **12/12** `438.99 s`. Local facts: unit **244 /
> 184 132**, integration `mix recipe v5:*` **5/5 (368)**, `mix recipe v4:*` 2/2 (196),
> `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `automation:*` 29/29 (1 451),
> `plugin transfer*` 13/13 (462), Mac fast-set 3/3, `check_ui_ascii.py src --i18n` OK,
> `add_test=12`. **`MixRecipe` schema v5** (`src/studio/MixRecipe.h`): `pluginAutomation[]` in the
> root and in scene bodies — `scope` `track`/`bus`/`master` with `trackIndex` (1-based, return
> track allowed as a track) / exact cue-mix `bus` / neither; plugin identity is exactly one branch
> — builtin (`builtin` + 0-based `index`, default 0) or external (`vendor`+`name` trimmed +
> 0-based `ordinal`, default 0); `params`/`state`/`enabled` refused; non-empty `paramId`; required
> `points` (empty = clear): `time` ≥ 0 non-decreasing, `value` normalised 0..1, `curve` −1..1;
> limits 10 000 points / 1000 entries; unknown keys and duplicate key `(scope, trackIndex|bus,
> identity, paramId)` refused; `version < 5` → `requires version 5`, version 6 → `expected 1 ..
> 5`. Minimal writer (v1–v4 byte-identical; `pluginAutomation` only when non-empty). Capture:
> only non-empty curves, cue-return as `scope:"bus"`, `optional:true`, empty vendor/name warning +
> skip, protected/instrument/clip not listed. Apply: phase 1 validation/resolve against planned
> inserts and exact removals with keep-set (`pluginsExact`), cap 1000 for hand-built recipes;
> missing plugin/parameter optional → warning + skip, required → error; protected/instrument/clip
> refused; a planned external `paramId` is checked deferred right after the plugin-insertion
> block with structural writes suppressed (`writesSuppressed`) until success (a failure leaves the
> project file unchanged; in-memory form fields and the plugin insert are applied before the
> check — exception documented in `MixRecipeApply.h`); phase 2 clear/set with `persist=false`,
> `++Outcome::pluginAutomation`, `sameCurve` skip only with `pluginsExact`, sparse repeat applies
> as a form record, `pluginAutomationChanged` in `anythingChanged`, `onlyExternalRecipe` accounts
> for `pluginAutomation`; sparse all-optional skips saves once; `persist=false`/no-op writes
> nothing. Scenes v5 and region snapshot/restore use the same parse/apply; `--apply-mix` accepts
> v1..v5; `MixFileModel` parses v5 — §3.9/§3.12. Next: **P2-2b** write-on-move plugin parameters →
> **P2-2d** UI lane picker / FX ParamRow → **P2-2e**. Installed build `f52f156` (`51fd6e04…`/dmg
> `3335bcd6…`) is unchanged — P2-2c is not in it; awaiting owner acceptance; a new dmg is built
> after 2b–2d / by decision.
>
> Previously, 2026-12-21 — **delivery note: P2-2a plugin parameter automation core
> is delivered** in `main` — merge `a666dee` (`merge: P2-2a plugin parameter automation core`;
> `--no-ff --signoff`; branch `feat/p2-2a-plugin-automation-core` from `main` `becd934`: `0ee88b9`
> core + test fixes `dcb3063`/`2b07f75` — UAF in test only, parameter pointers reset before the
> first `session.close()`, not production code). Review **`approve with comments`** on `0ee88b9`
> (no blockers/majors; minor follow-ups below). Gate 2 on `2b07f75`: Release **12/12** `375.97 s`,
> ASan **12/12** `434.23 s` (ASan runs of `0ee88b9`/`dcb3063` failed on the test UAF — not
> production code). Local facts: unit **243 / 183 904**, integration `automation:*` **29/29
> (1 450)**, regression **100/100 (4 846)**, Mac fast-set 3/3, `--i18n` OK, `add_test = 12`.
> **FR-AUT-8 phase 2 core (plugin-parameter automation, effects on tracks/bus/master):**
> `PluginParameterMap.h` (normalized ↔ native through `NormalisableRange`, `validatePoints`,
> 10 000-point limit), `Session::PluginParameterTarget`/`PluginParameterInfo`, listing builtin/
> external effect parameters on tracks (incl. return/bus) and master
> (`getTrackPluginAutomatableParameters`/`getMasterPluginAutomatableParameters`; inactive/duplicates
> skipped; protected `VolumeAndPan`/`LevelMeter`/`rrsMonitorLimiter`/`rrsLoudnessMeter` and
> instruments/clip plugins excluded), `get/set/clearPluginParameterAutomation` (normalized 0..1;
> undo `Plugin parameter automation` / `Clear plugin parameter automation`; `persist=false`;
> `bypass=false`; `updateToFollowCurve`; `restartPlayback`; save), point CRUD through the plugin
> kind of `AutomationCurveTarget`, static guards for builtin/master/generic
> `setPluginParameterValue` + `ExternalPluginParameterUndoAction`, track plugin shares
> `Track::automationMode` with volume/pan while master plugin curves/read/recipe work without
> write/mode (**P2-2b**), orphan tests, render ≥ 1 dB RMS (measured ~8.5/8.5/9.54 dB), state+curve/
> reopen/relocation. **Scope v1:** effects on tracks/bus/master; clip plugins and instruments are
> out of v1; write-on-move plugin parameters (**P2-2b**), recipe v5 (**P2-2c**), UI lane picker /
> FX ParamRow (**P2-2d**) are next. Installed build `f52f156` (`51fd6e04…`/dmg `3335bcd6…`) is
> unchanged — awaiting owner acceptance; a new dmg is built after 2b–2d / by decision.
> Previously, 2026-12-21 — **delivery note: P2-1b modes/write-on-move is delivered**
> in `main` — merge `1fdc21e` (`merge: P2-1b automation modes and write-on-move`; `--no-ff
> --signoff`; branch `feat/p2-1b-modes-write` from `main` `03f9712`: `110f773` + fix `5e77759`).
> Delta review **`approve with comments`** on `5e77759` (M1/M2 closed; minors/nits; open
> follow-ups below); gate 2 on `5e77759`: Release **12/12** `371.60 s`, ASan **12/12** `421.95 s`
> (gate on `110f773` before the fix: `366.91 s`/`421.01 s` — not canonical); local unit **233 /
> 84 450**, integration `automation:*` **20/20 (737)**, regression 47/47 (2 454)/13/13 (553), Mac
> fast-set 3/3, `--i18n` OK, `add_test = 12`. Per-track automation modes `read/touch/latch/write`
> (`AutomationModes.h`, persist in Edit, FR-AUT-3), write-on-move (one pass = one undo transaction
> `Automation pass`, dirty by open actions, touch/write punch-out, latch to stop, `write→latch`
> for master only when actually recorded, offline render resume, `isRecording()` guard, pair
> refusal, FR-AUT-4/5), generalized offset gestures for track pan / master volume/pan, `WR` badge
> and `Auto_BadgeWrite`/`Auto_NotPlayingHint`/`Auto_WriteFailed`/`Auto_PassRecorded` — §3.11/§3.12,
> `EPIC9_GAPS.md` §5.4z3, §7.19. Next P2 sub-package: **1d** lane UI (`Auto_*` keys, mode
> selectors, live pass area, pair strip FR-MX-4) → **1e** verification → **P2-2** plugin
> parameters. Install of a new build — dmg/install DONE (devops, 2026-12-21): build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI not launched — installed — awaiting owner acceptance (installed build
> `5bec73a` unchanged; owner acceptance pending). Previously, 2026-12-21 — **delivery note: P2-1c recipe v4 is delivered** in
> `main` — merge `08f37c4` (`merge: P2-1c recipe v4 — pan, master and pair automation`;
> `--no-ff --signoff`; branch `feat/p2-1c-recipe-v4` from `main` `f7e73a7`: `85f0e63`). Review
> `approve with comments` (no blockers/majors — minor follow-ups); gate 2 on `85f0e63`: Release
> **12/12** `363.30 s`, ASan **12/12** `415.24 s`; local unit **231 / 84 201** (`mix recipe v4`
> unit 185 assertions), `mix recipe v4:*` 2/2 (196), `automation:*` 12/12 (472), regression
> recipe v1–v3/scenes/`clipEdits`/plugin transfer passed, Mac fast-set 3/3, `--i18n` OK,
> `add_test = 12`. `MixRecipe` **v4** (`panAutomation[]`, `masterAutomation`, `pairAutomation[]` by
> `pairId`; capture writes a pair's curves once in `pairAutomation[]`), v4 fields rejected in
> `<4`, **duplicates of `automation[]` now rejected for all versions** (was last-wins —
> tightening), cheap P2-1a fixes (pair offset no-op, reopen master-mute fail-closed) —
> §3.9/§3.12, `EPIC9_GAPS.md` §5.4z2, §7.18. Next P2 sub-packages: **1b** modes/write-on-move →
> **1d** lane UI → **1e** verification; P2-2 plugin parameters later. Install of a new build —
> dmg/install DONE (devops, 2026-12-21): build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI not launched — installed — awaiting owner acceptance (the installed build `5bec73a` is unchanged; owner
> acceptance pending). Previously, 2026-12-21 — **P2-1a automation core is delivered** in
> `main` — merge `f95bbd2` (`merge: P2-1a automation core — track pan, master volume/pan,
> linked-pair curves, master mute, orphan warning`; `--no-ff --signoff`; branch
> `feat/p2-1a-automation-core` from `main` `2c21da3`: `8e5cad0` + fix `b8fd611`). Delta review
> `approve with comments` on `b8fd611` (no blockers/majors — minor follow-ups); gate 2 on
> `b8fd611`: Release 12/12 `361.49 s`, ASan 12/12 `413.34 s` (gate on `8e5cad0` before the fix:
> `359.71 s`/`410.05 s` — not canonical); local unit 230 / 84 016, integration `automation:*`
> 10/10 (422), regression 59/59 (2 088) / 67/67 (2 421), Mac fast-set 3/3, `--i18n` OK,
> `add_test = 12`. **FR-AUT-1/2/5/7 extended/partial** (track pan, master volume/pan, linked-pair
> curves, one converter `src/studio/AutomationMap.h`, master mute wins via the master-chain mute
> node, orphan-curve warning, static-setter curve guards, undo/redo stack fix); correction to
> **FR-AUT-2** (`AutomatableParameter::getCurve()`, not `AutomationCurveList::addCurve`);
> **FR-AUT-3** per-track mode decision recorded (implements in P2-1b). Next P2 sub-packages:
> **1c** recipe v4 → **1b** modes/write-on-move → **1d** lane UI → **1e** verification; P2-2
> plugin parameters later. Install of a new build — **dmg/install DONE (devops, 2026-12-21): build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI not launched — installed — awaiting owner acceptance** (the
> installed build `5bec73a` is unchanged; owner acceptance of `5bec73a` still pending). No new
> requirement IDs. Previously, 2026-12-20 (Epic 9 — **delivery note: FR-CAP-30** recorder prealloc delta /
> tail reclaim and **FR-CAP-31** concert channel lock are **delivered** in `main` — merge
> `5bec73a` (branch `feat/recorder-hotfix`: `d1a2588` + fix `6de3bc3`; delta review `approve with
> comments` on `6de3bc3`, no blockers/majors — Nit/Info + follow-up `setRoutingModel`/submix
> under lock; gate 2 on `6de3bc3`: Release 12/12 `352.61 s`, ASan 12/12 `401.86 s`; first ASan
> run failed on a stale `test_studio.cpp.o` built against the removed `Concert_ChannelLocked`
> enum — not a code defect, after rebuild 12/12); dmg/install of the new build — **DONE (devops,
> 2026-12-20)**: dmg `76a148de…` (14 936 030 B, mtime 2026-12-20 21:52:15 MSK, sha256
> `76a148dea11c65d4b5f7a8507d0388e5891178635c68c170d58bd477486686f3`, `hdiutil verify` VALID),
> binary `f1a69853…` (32 225 024 B, mtime 2026-12-20 21:52:08, sha256
> `f1a698533bd114c16cc541a7b6516df92ea68172b73774ce98fd415fc918d05e`, `--version` 0.1.3,
> quarantine removed, GUI not launched) — **installed — awaiting owner acceptance**; rollback
> `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261220T185225Z/` = prior
> `061a89e` (binary `4ce12769…`, 32 224 704 B); no code delivered by the earlier docs package;
> decision 2026-12-19**; **FR-CAP-29** concert retake and **FR-MX-10** collapsible Inputs/Tracks
> panel are **delivered** in `main` — merge `061a89e` (branch `feat/concert-retake-collapse`,
> `be13c87`; review `approve with comments` on `be13c87`, no blockers; gate 2 on `be13c87`:
> Release 12/12 `350.12 s`, ASan 12/12 `397.84 s`); **installed devops 2026-12-19** — dmg
> `134cceae…` (14 932 721 B, mtime 2026-12-19 15:46:47 MSK, sha256
> `134cceaebee7e52ce51127e9cef2589ec85eb8fa015c2bd6b2ff92d627f8ed9a`, verify VALID), binary
> `4ce127696a8cc159eef9c44df38624207122d74dd62e84d11422407386d0bb15` (30.7M, `--version` 0.1.3,
> quarantine removed, GUI not launched) — installed — awaiting owner acceptance; rollback
> `…20261219T124659Z/` (prior P3+concert-prep binary `1538df7d…`);
> no code delivered by the earlier docs package; **P3-3/P3-4 UI** is **delivered** in `main` — merge
> `76cbf02` (branch `feat/p3-3-p3-4-ui`, commits `14d4f7c` + fix `0f4b37d`; delta review
> **`approve with comments` on `0f4b37d`**; gate 2 on `0f4b37d`: Release 12/12 `334.23 s`,
> ASan 12/12 `384.92 s`), **P3 is fully closed**; **concert-prep** (**delivered** merge
> `4f71621`: `d390741` + fix `2caa5d0`, `approve` on `2caa5d0`, gate 2 on `2caa5d0` Release 12/12
> `341.26 s` + ASan 12/12 `390.72 s`): **FR-CAP-28** — Open (prepare a concert session without
> starting a take; closed without a take → `status: planned`, cm DATA-04), **FR-MX-9** — fader
> wheel / fine drag at 0.1 dB; **FR-MET-1** — mono-VU fix (`MixerMeterModel::meterIsMono`; defect
> closed) — installed 2026-12-19 (dmg `da877660…`, binary `1538df7d…`,
> installed — awaiting owner acceptance); **stereo spread / width (Haas / doubler / widener)** — **FR-MM-17**, package **P5**
> (owner decision 2026-12-19: **both external and own plugins**); **NG9 / FR-MM-2** clarified — the
> studio core still contains no DSP, own plugins are developed as separate plugin projects
> (separate repository / licence), hosted the same way as third-party plugins and **never bundled**
> (NFR-L-5); **FR-MM-15** curated set gains a stereo widener / Haas / doubler category; ADR 0006
> is **Accepted** (2026-12-24, [`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md)).
> Previously, 1.17.0 (Epic 9 — **delivery note, no requirement
> change**: **P3**
> (`130fc1c`…`edfc364`, merge `4bc00dc`) — **mixer buses/sends/returns**: send rows
> (chip/bar/dB, drag/double-click), return strip listen/FX, Buses panel create/remove
> (undoable), transient **bus-listen** (return → default output, other tracks → NONE, never a
> mix mute; restored by save/saveAs/close/New/Open/autosave and every export); **master section**:
> master gain, built-in + external chain (insert/remove/move Up-Down/editor/bypass), master
> plugin budget **16** (`AudioEngine::getEditLimits`), `Master` source in the FX window; **live
> master loudness** (`LoudnessMeterPlugin` pass-through over the engine `te::LoudnessMeter`:
> LUFS-I/LUFS-S/TP/LRA + limiter GR, lock-free snapshot, inserted at open without undo, excluded
> from recipes/scenes/report and bypassed in offline renders); **`mix.json` Save/Load in the
> GUI** (`Mix file` menu, strict v1/v2/v3 parser identical to `--apply-mix`, plugin scan, confirm,
> batch scene store, no mutation on error); **pure `SceneBadgeModel`** + EN/RU labels (UI wiring
> remains the next P3 step); P3-3 UI copy/paste/apply-to-regions and P3-4 badge painting are not
> wired yet. Previously, 2026-12-18 (Epic 9 — **delivery note, no requirement change**: **P1**
> (`864029c`…`24e326e`, merge `e12d9f2`) — **MixRecipe v3**: `clipEdits[]` (per-audio-clip
> `gainDb`/`pan`/`offsetSeconds`/`pitchSemitones`, addressed like `clipPlugins`), per-plugin
> `enabled` (builtin/external/clip/master), `pluginsExact` (full-chain snapshot: extra plugins
> removed, missing inserted, state/params/enabled applied; sparse v1/v2 unchanged); **exact
> structural scenes**: `ScopedWriteSuppression` — `persist=false` writes no `.tracktionedit`,
> scene rollback removes scene-added plugins / restores removed ones, idempotent switching,
> monitor limiter/`LevelMeterPlugin` never removed; **bypass**: persistent `enabled` API + transient
> monitoring bypass (`trackFx`/`trackInstrument`/`masterFx`/`allFx`; never disables monitor
> limiter/meter; lifted by save/export/close, autosave skipped during bypass+playback; UI FxPanel
> Bypass/Enable + BYP, MixerPanel B / FX BYP / banner); **multi-clip**: `remapConcertClipsToCanonical`
> keeps split/duplicate/offset/fades/gain/pan/pitch/clip plugins/`clipId`, `clipEdits` Session API,
> `WavExport` temp+atomic replace (single RIFF), `--verify` multi-clip/return-aware (`relativeSources`
> / `noRelativeSources` informational, missing still fails), headless reopen recovers external
> plugins after a scan, split/duplicate copy clip plugins with a new `clipId`; **plugin settings /
> chain transfer** (`PluginSettingsTransfer.h`, `setMixScenes`, `applyPluginSettingsToScenes`/
> `applyChainToScenes`/`applyPluginSettingsToTrack`/`applyChainToTrack`, one undo, sparse→exact
> guard; UI commands deferred to P3-3). Previously, P0 and P0.5
> — **P0** (`ce31589`→`2827807`, merge `c877ab9`): FX editor fit-or-hide (`Editor WxH does not fit`,
> `Enlarge the FX window or use Open in window.`), draggable/resizable FX and Markup windows with
> persisted geometry (`ui.fxWindowX/Y/Width/Height`, `ui.markupWindowX/Y/Width/Height`, `Esc`
> cancels), persisted `ui.scenesFollowRegions` whose restore applies the active region's scene with
> `persist=false`; **P0.5** (`9a3dea4`, `5716431`, merge `c8c35b7`) — **UI localization EN/RU**:
> compile-time `TextKey` catalogue (`RRS_UI_TEXT_KEYS`, **713 keys**; EN table ASCII = previous
> strings, RU UTF-8 table in `src/ui/UiTranslationsRu.cpp` — the only Cyrillic allowlist),
> `UiLanguage.h`, `UiText.{h,cpp}`, app setting `ui.language` (`system|en|ru`, default `system`,
> applied after restart), `check_ui_ascii.py --i18n`; engine messages (`src/studio`) remain EN
> (P0.5b). **i18n rule:** UI source strings stay ASCII **except** the single allowlisted
> `src/ui/UiTranslationsRu.cpp`. changelog 1.16.0.) Previously,
> 2026-12-16 (Epic 9 — **delivery note, no requirement change**: **C3 of package
> (a) — unified FX window (Track/Clip, embedded plugin editor, built-in picker)** — the per-track
> `FxPanel` becomes one Track/Clip FX window (source always `Track` on open): built-in sliders +
> guidance and the external plugin chain, a `Clip` source for an audio clip's own plugin list
> (built-in + hosted, limit 5, `getClipPluginListSize`), an embedded native
> `AudioProcessorEditor` host (scroll/constrainer), `Open in window` / `Embed` / `Bring to front`,
> an embedded modal plugin picker, missing / no-editor / error / empty states, busy scrim + blocker
> during an offline render, and size persistence between launches (`ui.fxWindowWidth` /
> `ui.fxWindowHeight` — size only, the window is centred) in the app `PropertiesFile`; `Session`
> editor slot (`acquire`/`release` track and clip editors, window helpers) and
> `HeadlessPluginWindow` for tests. changelog 1.14.9.) Previously,
> 2026-12-16 (Epic 9 — **delivery note, no requirement change**: **C2 of package
> (a) — clip plugin instances (external VST and built-in effects)** — hosted VST and studio built-in
> effects live on an audio clip's own `AudioClipBase::pluginList` (total `maxPluginsOnClip = 5`),
> addressed by `trackIndex` + `clipId` (`EditItemID`, stable across save/reopen/move/trim, not across
> split/duplicate/recreate or a track move); `MixRecipe` v2 `clipPlugins[]` (built-in + params /
> external + ordinal + state cap 2 MiB); capture marks clip entries `optional: true` with warnings;
> `MixRecipeApply` phase 1 simulates the exact clip inserts against the actual plugin-list size
> (required over the limit → error, optional → warning + skip) and phase 2 inserts/updates with
> `persist = false`; scenes and CLI pre-scans include clip plugins. changelog 1.14.8.) Previously,
> 2026-12-16 (Epic 9 — **delivery note, no requirement change**: **C1 of package (a) — external
> plugin state in mix recipe v2, scenes and renders** — `MixRecipe` schema v2 carries `ordinal` and
> base64 `state` (decoded cap 2 MiB) for external plugins on tracks, bus returns and the master;
> capture emits warnings for an oversized state, an empty vendor/name and a state read failure;
> `Session` get/set external/master plugin state (one undo transaction) and `insertMasterPlugin`;
> `MixRecipeApply` phase 1 read-only / phase 2 positional insert, idempotent re-apply; `--apply-mix`
> accepts v1/v2 and `--export-regions`/`--export-stems --region` pre-scan scenes with external
> plugins; scenes stay v1 until an explicit store. changelog 1.14.7.) Previously,
> 2026-12-15 (Epic 9 — **delivery note, no requirement change**: **live region
> scenes** (the active region follows the playhead; switching regions auto-saves the previous region's
> edits and applies the new scene or the base mix; 800 ms debounce autosave), the **fader trims the
> track volume automation** (`offsetTrackVolumeAutomation`; one drag = one gesture/undo/save, during
> playback) and `automation: [{trackIndex, points: []}]` clears the curve; the release render of
> `concert-2026-12-12` was made (`studio/Renders/release/` — 8 WAV + `.report.json` + `mp3/` +
> `checksums.txt`; measured −18.2…−22.2 LUFS, TP −1.0 dBTP — the true-peak hold-back cannot reach
> −13.5 LUFS without a limiter). changelog 1.14.6.) Previously, 2026-12-15 (Epic 9 — **delivery note,
> no requirement change**: the **R6
> mastering render** (`WavExport::Mastering` → `Renderer::Parameters`, `.report.json`, `--measure`,
> `--export-session`, `--normalise-lufs`/`--true-peak`/`--plain-render`, master built-in effects via
> `masterPlugins[]`), **range / stems / multitrack export** (`--export-multitrack`, `--export-stems`,
> `--region`/`--range`, `--tracks`, Markup row menu, `TrackSelectDialog`), **region mix scenes**
> (per-region recipe in the Edit + audit copy, `scenes[]`, applied and reported by a region render)
> and the **per-track FX panel with `EffectGuidance`** (`src/ui/FxPanel.*`,
> `src/ui/EffectGuidance.h`) are in `main`. FR-MM-6/8/9, FR-MST-1/3/4/5/6, FR-AUT-1/2/7 are now
> **partial** and FR-MM-10, FR-MST-2/7, FR-LIM-5 are **delivered**; A/B (FR-AB-1…5) is delivered
> in code in P4-3a/3b/3c (`d94d6c8`/`bf40b03`/`922a110`; manual acceptance pending) — see §3.13.
> changelog 1.14.5.) Previously, 2026-12-14 (Epic 9 — **delivery note, no requirement change**: the
> headless mixing tooling is in `main` — region export `--export-regions`, strict JSON mix recipe
> `--apply-mix` (`MixRecipe` v1), the 8 built-in Tracktion effects, track volume automation and the
> export lock `EditActionLock`; the real `concert-2026-12-12` was mixed with them; the plan for the
> GUI tools, R6 and an assistant agent is [`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md) and carries
> **no requirement IDs yet** — a separate spec package comes with the text. changelog 1.14.4.)
> Previously, 2026-12-14 (Epic 9 markup stage — **FR-CM-8 revised, a requirement change**: the
> authoring set now includes a **drag on the ruler** (a point flag, a region's edges and a region's
> body) next to the `Markup` list panel; seek/scrub, `Shift`+drag and the 5 px flag click are
> unchanged, one drag is one undo step and one write, `Esc` cancels it; owner decision 2026-12-14.
> changelog 1.14.3.) Previously, 2026-12-13 (Epic 9 markup stage — **FR-CM-8 added**: the studio
> authored markers/regions from a `Markup` **list panel**, the Edit state the source of truth and
> `<cm-project>/studio/notes.json` the audit copy (D27/D33); changelog 1.14.2.) Previously, 2026-12-11
> (Epic 9 R4b Inputs panel — **FR-RTM-10 revised, a requirement change**:
> the duplicate `→ Track ▾` selector is **gone** from the Inputs row, which now shows a read-only
> `IN NN`; the `IN → TRK` relation is edited in **one place** — the track row's `Input ▾` (owner
> decision 2026-12-11); changelog 1.14.1.) Previously, 2026-12-10 (Epic 9 R4b — **v1 delivery facts, no requirement change beyond FR-RTM-4**:
> the **`MON` bus is the intended only input-monitoring path**; the Tracktion device monitor is not to be
> used for inputs (implementation: `off` **inside the `configureTracks` pass** since `94d5906`, checked
> by a test hook during the pass — see [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §7.2), `enforceDeviceMonitorOff()`
> staying a backstop outside `configureTracks`; and an input has a **single `post-trim` tap** in v1 — `post-fader`
> arrives together with an input fader / FX stage (FR-RTM-4, FR-RTM-7 unchanged); §3.15.4 fixes the **surfaces** (the compact
> «Monitor» panel is a **non-modal overlay** opened by the `Monitor` button) and the **naming** (the
> Epic 3 output/submix/cue panel is renamed **`Outputs`**; the name **`Routing`** belongs to the matrix
> tab); changelog 1.14.0.) Previously, 2026-12-10, the **output-protection contract was corrected** — the old
> «unconditional −1 dBFS clamp in the last device callback» could not exist (Tracktion writes the real
> output buffer; our callbacks get a temporary one), so protection moves to a **master plugin in the
> Edit graph**: limiter **on** = user ceiling (default **−1.0 dBFS**, 0…−6 dBFS), **off** = an
> always-active **0 dBFS hard limit**, and it is **bypassed in every offline render**. FR-CAP-27,
> FR-LIM-1/4/5/6 rewritten; changelog 1.13.0.) Previously, 2026-12-09, the **R4b routing-matrix
> contract** was specified —
> sources × receivers × tap points, **lists first** with the matrix as the overview tab
> ([§3.15](#315-routing-matrix--destinations--sources--tap-points-stage-r4b-planned)),
> **FR-RTM-1…17**, owner decision D32; the studio routes only what the console already delivered to
> the Mac and never writes to the console. Previously, 2026-12-08, the **R4/R5/R6 contract** was specified — mixer strips,
> per-track stereo metering, master limiter ([§3.11](#311-mixer--strips-metering-and-the-master-limiter-stage-r4-planned)),
> fader/pan automation ([§3.12](#312-automation--fader-and-pan-stage-r5-planned)) and mastering +
> reference A/B ([§3.13](#313-mastering-delivery-and-reference-ab-stage-r6-planned)), with
> **NFR-MX / NFR-MST** in [§4.10](#410-mixer-metering-and-mastering-accuracy-nfr-mx-nfr-mst--planned).
> Delivery status: **stage R1 delivered & accepted** on the real session
> (macOS, 2026-12-06) and **stage R2-A — the native concert recorder — delivered** on
> `feat/mix-mastering` (2026-12-06 … 2026-12-08), together with the owner's **R2b** overdub stage
> (Inputs/Tracks model, takes from the cursor, Monitor modes) and its monitoring/meter/trim safety
> rules; the soak gate (D31) is **not run**, so live concerts stay on `cm-record`; **R3 is in
> progress** (user zoom/follow + `--bench-project` landed 2026-12-08, the SLA is not measured);
> **R4 and R4b have their first slices in the tree** (per-track stereo meters, the master-plugin
> output protection, stems selection with export progress/cancel, gain staging; the routing model,
> its Edit-state persistence, the presets and the input `MON` bus), while the rest of R4/R4b — the
> master-chain UI for user plugins, region scope, the routing lists / Monitor panel / Routing tab and
> `TRK→MON` audio — and **R5–R7 are not started**; the R4b package `7691d63..660b3fa` was
> **`changes requested`**, its fix packages `915bb86`/`94d5906` are **`approve`d** on `94d5906`
> ([`docs/EPIC9_GAPS.md`](EPIC9_GAPS.md) §7.2): the code is accepted, the **stage** acceptance
> (R4b-6, owner on the XR18) is still open — see
> [§3.10](#310-concert-recording--native-recorder-r2-a-delivered-soak-gate-open),
> [§3.9](#39-mixing--mastering-the-studio-as-the-mixmaster-host),
> [§3.11](#311-mixer--strips-metering-and-the-master-limiter-stage-r4-planned)–[§3.14](#314-boundaries-shared-by-stages-r4r6),
> [§3.15](#315-routing-matrix--destinations--sources--tap-points-stage-r4b-planned),
> [§4.9](#49-recording-soak-parity--gate), [§4.10](#410-mixer-metering-and-mastering-accuracy-nfr-mx-nfr-mst--planned),
> [§9](#9-roadmap-epics-09),
> [`docs/EPIC9_GAPS.md`](EPIC9_GAPS.md) and [`docs/adr/`](adr/README.md).
> Epic 8 (Arrangement UX) — code complete (phase 5c sync 2026-12-25: 1a/1b/2 + input package +
> phase 3 3a/3b + phase 4 `e82514c` + phase 5a `116a4dd` + phase 5b `cc9cc0c` + phase 5c
> `e7781fd` delivered in code; 5d docs/manual `[5]`/final acceptance/optional final dmg next) —
> [`docs/EPIC8_GAPS.md`](EPIC8_GAPS.md)
> **Owner:** raw-radio project owner
> **Repository:** https://github.com/raw-radio/raw-radio-studio
> **Local project dir:** the repository root (`raw-radio-studio/`)
> **License:** AGPLv3 (top-level) — see [§7](#7-licensing--legal)

---

## Table of Contents

1. [Overview / Vision](#1-overview--vision)
2. [Target Users & Scenarios](#2-target-users--scenarios)
3. [Functional Requirements](#3-functional-requirements)
4. [Non-Functional Requirements](#4-non-functional-requirements)
5. [Architecture](#5-architecture)
6. [UI / UX](#6-ui--ux)
7. [Licensing & Legal](#7-licensing--legal)
8. [Build / CI / Release](#8-build--ci--release)
9. [Roadmap (Epics 0–9)](#9-roadmap-epics-09)
10. [Risks & Open Questions](#10-risks--open-questions)
11. [Glossary](#11-glossary)
12. [Decisions Baseline (ADR-style table)](#12-decisions-baseline-adr-style-table)
13. [Changelog](#13-changelog)

---

## 1. Overview / Vision

### 1.1 One-line summary

`raw-radio-studio` is a **free, open-source (AGPLv3) digital audio workstation (DAW)** for a small
recording studio that records friends' music. It is built on the **Tracktion Engine** + **JUCE**
stack in **C++20**, targets **macOS 12+** and **Ubuntu 24.04+**, and is operated by a
**sound engineer** during in-person sessions.

### 1.2 The problem

A small, non-commercial studio records music by friends and acquaintances across all genres
(universal, not genre-specific). Today the studio has no purpose-built recording application that:

- runs natively on both the engineer's macOS machine and a Linux workstation,
- works with **whatever class-compliant audio interface is on hand** (from a stereo USB
  mixer-quality device up to a multichannel interface),
- stays fully open-source and auditable, with no per-seat or commercial license encumbrance,
- is optimized for the **tracking** workflow (arm → record → overdub → rough mix → export) rather
  than for electronic-music production.

The engineer needs a dependable capture tool, not a beat-making environment.

### 1.3 Goals

- **G1 — Reliable capture.** Record audio takes without dropouts on the blessed hardware, with
  crash-safe results (every recorded take is persisted and recoverable).
- **G2 — Universal I/O.** Work with any channel count from 1..N channels, device-agnostic, on both
  macOS (CoreAudio) and Linux.
- **G3 — Tracking-first UX.** A clear, engineer-oriented workflow: arm tracks, set monitoring/cue
  mixes, hit record, comp, export. No production-first friction.
- **G4 — Open and honest.** Entirely AGPLv3, public Corresponding Source per released tag, DCO
  contributions, no closed-source builds of this project.
- **G5 — Free dependencies only.** Engine, UI toolkit, and time-stretch/pitch components must be
  free/libre libraries compatible with AGPLv3 (see [§7](#7-licensing--legal)).
- **G6 — Predictable performance.** Up to **16 tracks**, ~**32 plugins**, monitoring latency
  **< 10 ms** (targets; see [§4.1](#41-performance)).
- **G7 — Standard, portable project format.** Use the Tracktion native project format plus autosave
  and crash recovery.
- **G8 — Reproducible builds.** Pin exact dependency commits (JUCE, Tracktion Engine) and build the
  same way locally and in CI.
- **G9 — Single mix/master host.** Mixing and mastering of concert recordings happen **in this
  application**, not in an external DAW (no Reaper / FL Studio / Logic hand-off). See [§3.9](#39-mixing--mastering-the-studio-as-the-mixmaster-host).
- **G10 — Session continuity from the recorders.** A session recorded and imported by the
  **concert-master** pipeline (markers, regions, channel roles) opens here with its musical
  structure intact, so editing and mixing start from the timeline the engineer already marked up
  ([§3.9.2](#392-concert-master-session-import-contract)).
- **G11 — Concert capture in the studio.** Multichannel concert recording (18–32 mono channels)
  happens in this application too, writing a session that the `concert-master` tooling can read and
  verify unchanged ([§3.10](#310-concert-recording--native-recorder-r2-a-delivered-soak-gate-open)).

### 1.4 Non-goals (explicit)

- **NG1 — No integration with `raw-radio.ru`.** This is a **standalone product**. There is no API,
  sync, upload, or account integration with raw-radio.ru. The engineer uploads finished recordings
  to raw-radio.ru **manually** and out-of-band; that is not a feature of this application.
- **NG2 — No remote / networked sessions in v1.** Sessions are **local only** — the artist is
  physically present. No remote collaboration, no cloud project storage, no live networked sessions.
- **NG3 — No closed-source builds.** This project is not offered in a proprietary/closed build.
  Downstream users may not use the free-tier Tracktion Engine or JUCE in closed-source paid builds;
  see [§7.5](#75-commercial--closed-source-build-constraints).
- **NG4 — No CLAP plugin support.** CLAP is explicitly out of scope. (VST3, LV2 — on by default in
  the build, opt-out `-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF` — and AU on
  macOS are in scope; VST2 is not shipped — see decision D24.)
- **NG5 — No commercial time-stretch/pitch libraries.** No Elastique (commercial), no RubberBand
  (GPLv2+ — avoided for AGPL compatibility). Free libraries only (Signalsmith Stretch / SoundTouch).
- **NG6 — No MIDI / virtual instruments in the v1 audio core.** MIDI and virtual instruments are
  deferred to a separate epic *after* the audio path is solid (Epic 5).
- **NG7 — No music-production feature creep.** Beat sequencing/pattern workflows are not a
  first-class goal; tracking is.
- **NG8 — No mobile (Android/iOS) target.** Desktop only (macOS + Linux).
- **NG9 — No bespoke DSP for mixing/mastering.** The studio core does **not** implement its own EQ,
  compressor, gate, reverb, saturation or limiter algorithms. Processing comes from built-in
  Tracktion effects or third-party **VST3/LV2/AU** plugins in the existing host through public APIs
  (FR-MM-2). Two deliberate exceptions, both *library* features rather than project DSP: the
  *render-time* LUFS normalisation / true-peak ceiling is the engine's own `Renderer` feature
  (FR-MM-10), and the master limiter is a library/engine component — `juce::dsp::Limiter` or the
  engine's limiter — never an algorithm written here (FR-LIM-2). **Clarified by owner decision
  2026-12-19:** **own plugins** (e.g. a Haas / doubler / stereo widener) are **allowed** as
  **separate plugin projects** — their own repository and licence, built as VST3/AU/LV2 with their
  own DSP outside this repository — hosted by the studio through the **same** plugin-host path as
  third-party plugins and **never bundled** with the application (NFR-L-5, FR-MM-15). Such DSP is
  therefore not "studio core DSP"; hosting it stays in-process (D23) like any other plugin. The
  wording of NG9/FR-MM-2 and the licence inventory (NOTICE/third-party inventory) are recorded in
  **ADR 0006** (Accepted, 2026-12-24 — FR-MM-17;
  [`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md)):
  `NOTICE`/`LICENSES`/`DEPENDENCIES` of this repository are unchanged (own plugins are never
  bundled); mono compatibility is a measurement (engine `te::LoudnessMeter` on the folded mono
  sum, [`MONO_CHECK.md`](MONO_CHECK.md)), not a processor.
- **NG10 — No bit-exact mix reproducibility contract.** Mixes are "data, best effort"
  (`.tracktionedit` + plugin states + sidecar JSON); sample-identical null-test reproduction across
  plugin versions or CPUs is **not** promised (FR-MM-3). This is a deliberate departure from
  `concert-master`'s strict determinism, which stays there as the reference renderer.
- **NG11 — No distribution / upload / checksums / packaging in-app; WAV is the canon, MP3 is a
  companion.** The studio delivers **24-bit WAV** as the reference and may also write a **320 kbps
  CBR MP3 with ID3v2.3 tags** next to mix renders (session, region; default on, opt-out; FR-MM-13,
  FR-MST-8, D35); stems and multitrack export stay **WAV only**. Checksums, packaging, upload and
  any distribution path are produced **outside** the application (`cm`/ffmpeg, FR-MM-13).
- **NG12 — No embedded mentor or model.** The step-by-step mixing mentor is an **out-of-app**
  opencode agent + skill that reads project files and reports; no LLM/ML runs inside the
  application (FR-MM-16).
- **NG13 — No supervision of an external recorder.** The studio records with its **own** capture
  path ([§3.10](#310-concert-recording--native-recorder-r2-a-delivered-soak-gate-open)); it does not spawn, wrap or
  orchestrate `cm-record` as a child process (no "supervisor" architecture).
- **NG14 — No punch-in/out or loop-recording, and no overdub *of a concert session*.** Concert
  capture is straight-line capture of N channels: loop-record and punch-in/out stay the
  tracking-workflow gap (FR-REC-7). Extra takes recorded under playback in an ordinary studio
  session are the separate owner stage **R2b** (§3.10.8), not a change of the concert-capture model.
- **NG15 — No in-app `verify` / `repair`.** The on-disk format is shared with `concert-master`, so
  verification and repair are delegated to the existing `cm-record verify` / `cm-record repair`
  CLIs; the studio does not reimplement them (FR-CAP-14).

---

## 2. Target Users & Scenarios

### 2.1 Primary user — the sound engineer

- **Who:** The operator of the small studio. Technically competent, comfortable with audio
  interfaces, gain staging, cue mixes, and DAW conventions (Reaper / Ardour / Waveform).
- **Needs:** Fast session setup, dependable recording, clear metering, flexible input selection,
  easy comping, and dead-simple export.
- **Environment:** macOS 12+ primary; Ubuntu 24.04+ secondary. Varies by day.

### 2.2 Secondary user — the artist / musician

- **Who:** A friend recording their music in the studio, across any genre.
- **Needs:** To hear themselves while performing (monitoring/cue mix), to record multiple takes,
  and to leave with recorded material.
- **Note:** The artist does not operate the software; the engineer does. The artist's experience is
  mediated through monitoring quality and session flow.

### 2.3 Representative scenarios

- **S1 — Single stereo take (MVP / Epic 1).** Engineer connects the **Fifine Ampli1** USB audio
  interface — the studio's **Epic 1 test device** ([§2.5](#25-hardware-notes)): a condenser mic on its
  XLR input (with 48 V phantom) while the backing "minus" plays from the DAW out to main/headphones —
  arms one stereo track, sets monitoring, records a voice take, and exports a WAV. This is the walking
  skeleton. The **Maonocaster E2 Gen2** remains an alternative stereo-mixdown device; a true
  multichannel interface (≥4-in, 24-bit) is still to be purchased (decision D21).
- **S2 — Multitrack tracking (Epic 2).** With a 4-in or 8-in class-compliant interface (e.g.
  Behringer UMC404HD, Focusrite Scarlett 4i4 4th Gen, MOTU M4, NI Komplete Audio 6 MK2, Audient
  EVO 8), the engineer maps separate inputs to separate tracks and records a live ensemble.
- **S3 — Overdub with click and cue mix.** Engineer plays back existing tracks and records an
  overdub; the artist hears a software cue mix (since vendor mixers are unavailable on Linux).
- **S4 — Mix, process, and export (Epic 3).** Engineer applies plugins (VST3/LV2/AU), mixes, and
  exports WAV / stems.
- **S5 — Comp and edit (Epic 4).** Engineer comps multiple takes, trims clips, applies fades, and
  uses time-stretch/pitch on free libraries.
- **S6 — MIDI & virtual instruments (Epic 5, later).** Engineer records MIDI and runs virtual
  instruments.

### 2.4 Studio workflow (end-to-end)

```
Setup        →  Connect interface → select device/channels → set buffer/latency
Pre-roll     →  Create tracks → assign inputs → set gains → arm tracks
Monitor      →  Configure monitoring + cue mix (per-performer) → check < 10 ms
Record       →  Roll → capture takes (crash-safe) → multiple passes
Review       →  Comp/edit/clip → fades → time-stretch if needed
Process      →  Insert plugins (VST3/LV2/AU) → mix → automation
Deliver      →  Export WAV/stems → engineer uploads manually to raw-radio.ru
```

> The final "upload" arrow is **manual and out of scope** for this software (NG1).

### 2.5 Hardware notes

The studio owns two class-compliant USB audio devices:

- **Fifine Ampli1 (= Fifine SC1) — Epic 1 test device.** A **2-in/2-out** USB audio interface:
  **USB Audio Class 1**, **class-compliant (driverless on macOS + Linux)**, **16-bit / 48 kHz**.
  Inputs: one **XLR/TRS combo** (mic/line, **48 V phantom**) + one **1/4" instrument** input; a
  **Mic/Inst** toggle splits them into **2 discrete USB channels** (mic mode: mono→stereo; inst mode:
  ch1 = mic, ch2 = instrument). Outputs: main out + headphone, with **hardware direct monitor**. It
  has **no loopback and no ASIO**. It is **not** a true multichannel (≥4-in, 24-bit) interface.
- **Maonocaster E2 Gen2.** A stereo-mixdown device (2-in/2-out, 48 kHz/16-bit, class-compliant);
  stays a stereo-mixdown option — **not** the Epic 1 test device.

**Caveat — 16-bit/48 kHz source.** The Ampli1 captures at **16-bit / 48 kHz**, so it validates the
capture→monitor→export **pipeline** but **not 24-bit capture**. WAV **export** remains **24-bit** at
the session sample rate (FR-EXP-1): the engine converts the 16-bit source into its float32 internal
format and renders 24-bit files. The Ampli1 also **cannot provide ≥4 simultaneous tracks** — the
Epic 2 multitrack acceptance still requires a true multichannel interface (D21).

**Epic 1 test workflow (Ampli1).** Play the backing track ("minus") from the DAW out to the interface's
**main out / headphones**, and record a **voice take** from a **condenser mic on the XLR input** with
**48 V phantom** engaged. This exercises the full walking-skeleton loop (arm → monitor → record →
export) on real hardware without a true multichannel interface.

---

## 3. Functional Requirements

Requirements are tagged:
**[v1]** = in the audio-core MVP path (Epics 1–4, audio-focused), **[later]** = Epic 5+ or post-v1,
**[hard]** = hard requirement, **[target]** = goal/aspirational with acceptable slack.

### 3.1 Recording

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-REC-1 | Record audio to disk, one or more tracks, in real time. | [hard] | v1 (Epic 1: 1 stereo track) |
| FR-REC-2 | Arm/disarm recording per track; global transport record. | [hard] | v1 |
| FR-REC-3 | Input assignment per track: select device, channel(s), mono/stereo. | [hard] | v1 (stereo), Epic 2 (N ch) |
| FR-REC-4 | Per-track input gain / trim and record-enable metering. | [hard] | v1 |
| FR-REC-5 | Take management: multiple takes per track; non-destructive. | [hard] | v1 |
| FR-REC-6 | Overdub playback + record against existing material. | [hard] | v1 |
| FR-REC-7 | Punch-in/out and loop-recording of takes. | [target] | Epic 2/4; **v1 punch-in/out delivered in code (Epic 8 phase 5c, merge `e7781fd`): loop-range window, prep split+mute in one undo, full auto-stop at punch-out, legacy/MIDI and concert RECORDING refused; loop-record deferred (decision A — TE 3.5.0 recovery risks); 0.1.9 polish (merge `d12f43c`, §5.4z15): `Session::close()` during a rolling punch saves the take (`pollModelRecording` + `finishPunchPrep` before `edit.reset()`, unconditional `modelTakeActive=false`), per-track take coverage (`PunchTakeSpan::trackItemID`; a full take keeps that track's mutes, a partial take restores only that track's uncovered tail/prefix), punch junk threshold `max(1e-6, minClipSeconds)`, zero-length non-punch (`≤1e-6`) dropped / tiny non-zero non-punch kept, duplicate path writes the span, `stopRecording(false)` teardown covered by a follow-up test; still open: playback continues at punch-out, punch hotkey/button, MIDI punch, pre-roll** |
| FR-REC-8 | Crash-safe capture: each recorded take survives an app crash and is recoverable. | [hard] | v1 (Epic 1 basics, Epic 7 hardening) |
| FR-REC-9 | Sample rate + bit depth selection for the session (24-bit; 44.1/48 default, up to 96 kHz). | [hard] | v1 |
| FR-REC-10 | Count-in / metronome for overdubs. | [target] | Epic 2 |

### 3.2 Monitoring

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-MON-1 | Direct/software monitoring of armed tracks while recording. | [hard] | v1 |
| FR-MON-2 | Monitoring latency < 10 ms (see [§4.1](#41-performance)). | [target] | v1 / Epic 2 |
| FR-MON-3 | Per-performer **cue mixes**, implemented **in software** (vendor mixers unavailable on Linux). | [hard] | Epic 2 → **✅ Epic 3** |
| FR-MON-4 | Monitor mute/solo, monitor level, and per-channel routing. | [hard] | v1 (basic), Epic 2 → **✅ Epic 3** |
| FR-MON-5 | Clear, actionable error when the audio device is unavailable/busy (ALSA `EBUSY`; see [§5.3](#53-audio-io-abstraction), [§10](#10-risks--open-questions)). | [hard] | v1 |

> **FR-MON-3 / FR-MON-4 — delivered in Epic 3.** Per-performer **software cue mixes** are
> implemented as an aux-send → aux-return bus → **independent hardware output pair** path (each
> source track carries a post-fader aux send with independent enable + level; the control-room/main
> mix stays independent). Monitor level and per-channel routing are provided. This **closes the Epic 2
> hard gap** recorded in [`docs/EPIC2_GAPS.md`](EPIC2_GAPS.md). The cue-mix UI is **basic** (a single
> send control per cue, no send matrix) and physical multi-output separation still needs on-hardware
> verification — both tracked in [`docs/EPIC3_GAPS.md`](EPIC3_GAPS.md).

### 3.3 Mixing, Routing & Plugins

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-MIX-1 | Multitrack mixer: fader, pan, mute per track **and master**; solo per track (master solo **N/A**). | [hard] | Epic 2/3 |
| FR-MIX-2 | Flexible routing: track → bus/group → master; sends (at least one aux/cue send). | [hard] | **✅ Epic 3** |
| FR-MIX-3 | Metring per track and master (peak/RMS), clip indication. | [hard] | Epic 2/3 |
| FR-MIX-4 | Plugin hosting: **VST3** (default), **LV2** (on by default; opt-out `-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF`), **AU on macOS only**. | [hard] | **✅ Epic 3** |
| FR-MIX-5 | VST2 support. | **EXCLUDED** (decision D24 — no VST2 hosting in releases) | — |
| FR-MIX-6 | Plugin state save/restore with the project; plugin preset management. | [hard] | **✅ Epic 3** |
| FR-MIX-7 | **Out-of-process plugin scanning** (crash isolation during scan). | [hard] | **✅ Epic 3**, hardened Epic 7 |
| FR-MIX-8 | CLAP support. | **EXCLUDED** (NG4) | — |
| FR-MIX-9 | Automation of mixer/plugin parameters. | [target] | Epic 4 |

> **FR-MIX-1 note — master solo is intentionally N/A.** Solo isolates a channel against its sibling
> tracks; the **master bus has no sibling to isolate against**, so a master solo control would be a
> no-op. Master **fader, pan, and mute** are provided, and **solo is per track**. This is the
> delivered behaviour, recorded as a deliberate qualification of FR-MIX-1 (see
> [`docs/EPIC2_GAPS.md`](EPIC2_GAPS.md)).

> **FR-MIX-2 / FR-MIX-4 / FR-MIX-6 / FR-MIX-7 — delivered in Epic 3.** Flexible routing is
> implemented (per-track output assignment, submix folder tracks, and aux sends — FR-MIX-2). Plugin
> hosting covers **VST3 (default), LV2 (on by default since Epic 8/LV-1, opt-out), and AU (macOS
> only)** with no VST2 (FR-MIX-4);
> plugin state round-trips with the project and **named user presets** are supported (FR-MIX-6);
> plugin **scanning is out-of-process** (FR-MIX-7). The task shorthand **“FR-PLG-1/2/3”** corresponds
> to these FR-MIX IDs. Preset management is **basic** and crash-during-scan has not been exercised
> with a real crashing plugin — both tracked in [`docs/EPIC3_GAPS.md`](EPIC3_GAPS.md).

### 3.4 Editing

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-ED-1 | Arrangement view: tracks as lanes, clips on a timeline. | [hard] | Epic 1 (minimal) → Epic 4 |
| FR-ED-2 | Clip operations: move, trim, split, duplicate, delete, loop. | [hard] | Epic 4 |
| FR-ED-3 | Fades: fade-in/out, crossfades. | [hard] | Epic 4 |
| FR-ED-4 | Comping: assemble a master take from multiple takes. | [hard] | Epic 4 |
| FR-ED-5 | Time-stretch and pitch-shift using **free libraries only** (Signalsmith Stretch / SoundTouch). | [hard] | Epic 4 |
| FR-ED-6 | Undo/redo across edit operations. | [hard] | Epic 4 (basic earlier) |
| FR-ED-7 | Snap/grid, markers, tempo map. | [target] | Epic 4 |

### 3.5 MIDI & Virtual Instruments (later — Epic 5)

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-MIDI-1 | MIDI input capture (hardware controllers). | [target] | **✅ Epic 5** |
| FR-MIDI-2 | MIDI note editing (piano roll). | [target] | **✅ Epic 5** |
| FR-MIDI-3 | Virtual instrument hosting (VST3/LV2/AU instruments). | [target] | **✅ Epic 5** |
| FR-MIDI-4 | MIDI routing (in → track → instrument → mixer). | [target] | **✅ Epic 5** |

> MIDI/virtual instruments are **explicitly separate** from the v1 audio core (NG6) and must not be
> pulled into Epics 1–4. **Delivered in Epic 5** — see §9 and [`EPIC5_GAPS.md`](EPIC5_GAPS.md).

### 3.6 Export

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-EXP-1 | Export session to **WAV** (24-bit; session sample rate). | [hard] | v1 (Epic 1) |
| FR-EXP-2 | Export range: full session and/or selected region. | [hard] | Epic 2/3 → **✅ Epic 3** |
| FR-EXP-3 | Export stems (per-track/bus WAV). | [target] | Epic 3/4 → **✅ Epic 3** |
| FR-EXP-4 | Offline (faster-than-realtime) render where feasible. | [target] | Epic 3 |
| FR-EXP-5 | Any upload/publish to raw-radio.ru. | **EXCLUDED** (NG1) | — |

> **FR-EXP-2 / FR-EXP-3 — delivered in Epic 3.** **Region export** renders a selected timeline range
> (the full-session default is unchanged); **stems export** renders one 24-bit WAV per clip-bearing
> track plus a master mix, offline via `RenderSpecification` + `RenderQueue`. Both are recorded in the
> Epic 3 commit history. Region selection is **transient UI state** (not persisted with the project) —
> tracked in [`docs/EPIC3_GAPS.md`](EPIC3_GAPS.md).

### 3.7 Project / Session

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-PRJ-1 | Use the **Tracktion native project format**. | [hard] | Epic 1 |
| FR-PRJ-2 | **Autosave** (periodic, non-destructive) with configurable interval. | [hard] | Epic 1 (basic), Epic 7 |
| FR-PRJ-3 | **Crash recovery**: on restart, detect an unclean shutdown and offer recovery. | [hard] | Epic 7 |
| FR-PRJ-4 | Save-as / project templates. | [target] | Epic 3 |
| FR-PRJ-5 | No cloud/remote project storage. | **EXCLUDED** (NG2) | — |

### 3.8 What v1 is — and is not

**MVP / Epic 1 (walking skeleton) — the narrowest end-to-end slice:**
record **1 stereo track** (from the **Fifine Ampli1** test device; [§2.5](#25-hardware-notes)) +
**monitoring** + **export WAV**. **No plugins. No mixing beyond the bare minimum.** The goal is a
working capture→monitor→export loop.

**v1 audio core (through Epic 4):** multitrack + device-agnostic I/O, mixer + routing + plugin
hosting, and editing/comping/fades/time-stretch.

**Later (Epic 5+):** MIDI + virtual instruments, auto-update/packaging polish, hardening beyond the
MVP bar.

### 3.9 Mixing & Mastering (the studio as the mix/master host)

> **Status: the import contract is delivered and accepted, recording is delivered (R2-A), mixing/
> mastering is planned.** Epic 9, [§9](#9-roadmap-epics-09). Stage **R1** — read-only `record.json` v3
> import (tracks and roles, markers → named regions, link pairs, `<cm-project>/studio/` persistence) —
> **is delivered and accepted on the real `lissa-day-041226` session** (macOS, 2026-12-06: 4 channels →
> 4 tracks, one region, one link pair, `--verify` JSON `ok: true`, nothing written into the session)
> (FR-CM-1…4, FR-CM-6, FR-CM-7). Stage **R2-A** (the native recorder, §3.10) and the owner's
> **R2b** overdub stage are delivered on `feat/mix-mastering` but **not** covered by the soak gate.
> The live status, the acceptance evidence and the known limitations of every delivered stage are in
> [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §1.6/§2/§3/§4. The mixing/mastering requirements of §3.9.3 are
> still `planned`.
> It records the owner decision that `raw-radio-studio` — **not an external DAW** — is where concert
> recordings are mixed and mastered, and freezes the contract with the deterministic reference
> renderer of the **concert-master** pipeline (`cm-record` → `cm mix` → `cm master` → `cm deliver`,
> a sibling repository, AGPLv3, local-only). The integration is **file-based**, so NG1 (no
> `raw-radio.ru` API integration) is unaffected. Decisions D26–D28; ADRs
> [`docs/adr/0001-mixing-mastering-in-studio.md`](adr/0001-mixing-mastering-in-studio.md) and
> [`docs/adr/0002-cm-session-import.md`](adr/0002-cm-session-import.md).

#### 3.9.1 Role split — who does what

| Stage | Owner | Notes |
|-------|-------|-------|
| Capture (`cm-record`), clip/marker edit, **deterministic reference** mix/master (`cm mix` / `cm master`), delivery packaging (checksums, optional external re-encode) | **concert-master** | **Frozen as the reference.** No new DSP features are added to `cm`; it exists to produce the A/B reference render and the delivery chain. The studio writes its own MP3 320 + ID3v2.3 companion for mix renders (FR-MST-8, D35); packaging/checksums/distribution stay here. |
| Mixing, mastering, region-driven A/B, final WAV delivery | **raw-radio-studio** (this project) | The studio's only mix/master tool. |

#### 3.9.2 concert-master session import (contract)

Source of truth for the import is a **concert-master project** (`<cm-project>/`), which the
`cm import --recording` step has already populated (see that project's `docs/PROJECT_LAYOUT.md`):

| Artefact | Path inside the cm project | Use here |
|----------|---------------------------|----------|
| `record.json` v3 snapshot | `raw/recording.json` | channels/roles, format, `edits.markers`, `edits.clips` (provenance) |
| Timeline audio | `raw/tracks/<NN>_<role>.wav` | one **mono** WAV per channel, **already timeline-flattened** by `cm import` |
| Project metadata | `session.json` | slug, concert title, provenance (read-only display) |

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-CM-1 | Open a concert-master session **read-only** and build one Tracktion `Edit`: one **mono track per `channels[]` entry** (track name = `role`/`name`, source = `raw/tracks/<NN>_<role>.wav`). Because `cm` already rendered the timeline into `raw/tracks`, the studio does **not** re-apply `edits.clips`. `record.json` **v3** only; v2/v1 are out of scope for this contract. | [hard] | delivered (R1) |
| FR-CM-2 | Map `edits.markers` onto engine markers: `kind=point` → a marker at `frame / 48000` s; `kind=region` → a **named region** spanning `frame`..`endFrame` with its `label` preserved. No drift: cm sessions are 48 kHz and frames are integer, so the mapping is exact at integer sample positions. | [hard] | delivered (R1, model; UI in R4) |
| FR-CM-3 | **Read-only guarantee.** The studio never writes into the recording root (`record.json`, `audiofiles/`, `journal.jsonl`) nor into the concert-master project (`session.json`, `raw/`, `mix/`, `master/`, `delivery/`, `report/`, `state/`). All studio state lives in `<cm-project>/studio/` (FR-CM-4). Violations are a bug, not a preference. | [hard] | delivered (R1) |
| FR-CM-4 | Persist the studio project as `<cm-project>/studio/session.tracktionedit` (mix state, plugin states, markers/regions) + `<cm-project>/studio/notes.json` (sidecar: per-region notes/status) + `<cm-project>/studio/Renders/` (studio renders). Re-opening the same session opens the existing studio project instead of re-importing. | [hard] | delivered (R1; `Renders/` created in R6) |
| FR-CM-5 | Detect a changed source session (marker set / `record.json` mtime) and offer a **markers-only re-import**; never silently rewrite the mix. | [target] | open (R1 follow-up) |
| FR-CM-6 | A stereo pair of channel roles (`room_l` + `room_r`, `board_l` + `board_r`) imports as a **linked mono pair** (FR-MM-5) with one fader/pan/automation set. The name convention is the *import default only* — the pairing itself is explicit metadata. | [hard] | delivered (R1 model; pair UI in R4) |
| FR-CM-7 | Show the source provenance read-only in the UI (slug, concert title, sample rate, channel count, recording start). Never editable. | [target] | delivered (R1) |
| FR-CM-8 | **Authoring markup in the studio.** Markers and regions are authored in a **`Markup` list panel** — *Add marker* places a point at the playhead, *Make region* turns the current selection into a region, a row edits its name/time inline (Enter applies, Esc/focus loss cancels), a row deletes its marker, a click on a row moves the playhead — **and on the ruler**: a point marker's **flag** is dragged, a **region's edges** resize it and its **body** moves it (move keeps the length, a point stays exactly one sample, clamps ≥ 0 and ≥ 1 sample of span). Lanes keep their clip gestures. A press that never passes the drag threshold is still a **seek** (the 5 px flag zone, resolved on release); click/drag on empty ruler stay **seek/scrub**, `Shift`+drag stays the `FR-EXP-2` export selection. One drag is **one `UndoManager` transaction**, **one save and one audit write at the end** (nothing on disk while the drag is live); `Esc` cancels it by rolling that one step back — no new undo step, and the cancelled drag stays on the redo stack (known behaviour). The **Edit state is the source of truth** (`edit->getMarkerManager()`); the audit copy is `<cm-project>/studio/notes.json` — `markers` is the Edit's set, `importMarkers` the import snapshot, `markersWrittenAt` a UTC stamp (D27/D33) — and `record.json`/`journal.jsonl`/`audiofiles/` stay read-only (FR-CM-3). | [hard] | delivered (Epic 9 markup stage + ruler drag; owner acceptance pending) |

> **FR-CM-8 — delivered in the Epic 9 markup stage; owner acceptance pending.** `Session` gains
> `addMarker`/`addRegion`/`setMarkerName`/`setMarkerTime`/`removeMarker` (one undo step each, refused
> edits set `getLastError()` and change nothing; a point stays exactly one sample long, a region owns
> the `rrsStudioRegion` property, and "region ≥ 1 sample" is one gate for the API and the panel), the
> panel is `src/ui/MarkerListPanel.{h,cpp}` over the pure `src/ui/MarkerListModel.h`, and the audit
> copy is written from the Edit. `getMarkerRevision()` is separate from the session identity
> (`sessionSerial` no longer moves on authoring). Headless: `--open-project <dir> --add-marker
> <seconds>` / `--add-region <start:end>` (seconds only; refused together with `--verify`, exit 2), and
> `--verify` accepts a marked-up session — every *import* marker must still be present with the same
> kind and bounds ±1 frame (label not compared), so shifting or deleting an imported marker makes
> `--verify` legitimately red. Commits `9a11826`, `43af003`, `03fb4dd`, `b4fd30a`, `c255fa5`,
> `7d2bf2a`; review `approve` on `7d2bf2a`; tests in the existing binaries
> (`grep -c add_test CMakeLists.txt` stays **12**); [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4h.
>
> **FR-CM-8 — ruler drag (owner decision 2026-12-14; commits `a90782e`, `a1e4077`).** The pure
> `ui/MarkerLayout.h` gained the hit-test the gesture needs (`flag` / `regionStart` / `regionEnd` /
> `regionBody`, nearest wins, edges outside the window are not hittable) while staying **rendering +
> hit-testing only**; the gesture itself is `ui/Timeline.cpp` over `Session::beginMarkerDrag` /
> `updateMarkerDrag` / `endMarkerDrag` — the session holds the **marker id and the press-time geometry,
> never the clip**, so undo/redo/close drop an unfinished drag. A press keeps the **grab offset**
> (5 px capture, 3 px drag threshold), so the object never jumps under the cursor; `updateMarkerDrag`
> writes no disk, no audit entry and posts no change message (the ruler and the lanes repaint off
> `getMarkerRevision()` — a change message would rebuild the mixer and the `Markup` rows at mouse-move
> rate, which is why the panel shows the new time on release). Known limits: a region moves only from a
> body at least 10 px wide (a narrower one is grabbed by its edges), a region that starts left of the
> window cannot be grabbed by its left edge, a drag past the window edge stops at the edge (no
> auto-scroll), and `Esc` leaves the rolled-back step on the redo stack.

> **FR-CM-1…4 / FR-CM-6 / FR-CM-7 — delivered in Epic 9 stage R1 and accepted on the real session.**
> `StudioProject` parses the
> v3 manifest read-only (v2/v1 rejected, fixed 48 kHz without silent resampling) and
> `Session::openConcertSession` builds one playback-only track per channel with a whole-file clip,
> imports markers/regions at exact frame times, derives the `*_l`/`*_r` link pairs and persists
> `<cm-project>/studio/{session.tracktionedit,notes.json}`; re-opening opens the studio project
> instead of re-importing. Acceptance on `lissa-day-041226` (macOS, 2026-12-06, §9 «Acceptance
> evidence»): 4 channels → 4 tracks, region «Нико - трек 1», link pair `room_l`+`room_r`,
> `--open-project --verify` → JSON `ok: true`, exit 0, and **no `studio/` created** (read-only path
> proven). Gaps of that stage — markers were not drawn/clickable then (**rendering delivered in
> `87aa730`, authoring in FR-CM-8 above**, [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4h), no link-pair UI,
> no `Renders/`, `notes.json` rewritten on every open, stereo sources accepted as a stereo clip,
> relocation untested — are tracked in
> [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §2; FR-CM-5 (markers-only re-import) is still open.

> **Fallback path (open).** For cm projects whose audio was imported without a timeline render
> (`--audio` / `--audio-dir`, so `raw/tracks/` is absent and `channels[].source_file` points at the
> capture WAVs), a clip-aware import (`edits.clips` → Tracktion clips) is `[target]` and **not** part
> of the M1 acceptance. Tracked in [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §2.12.

#### 3.9.3 Mixing & mastering requirements

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-MM-1 | This application is the studio's **only** mixing/mastering host; no "export to an external DAW" step exists in the workflow. | [hard] | planned (M2) |
| FR-MM-2 | **No bespoke DSP in the studio core.** EQ/compressor/gate/reverb/etc. are Tracktion built-in effects or third-party **VST3 / LV2 (on by default, opt-out) / AU (macOS)** plugins in the existing host (§5.5) through public APIs; the studio core implements no processors of its own. **Clarified 2026-12-19 (owner decision, NG9):** **own plugins** are developed as **separate plugin projects** (own repository and licence, VST3/AU/LV2), hosted through the same public host path as third-party plugins and **never bundled** (NFR-L-5) — they are not studio-core DSP. ADR 0006 is **Accepted** (2026-12-24 — [`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md), `FR-MM-17`). | [hard] | planned M2 |
| FR-MM-3 | **"Mix as data", best effort.** Mix state round-trips via `.tracktionedit` (including plugin states) + the sidecar JSON. Bit-exact / null-test reproducibility across plugin versions or CPUs is **not** guaranteed and is not a requirement (NG10). | [hard] | planned M2 |
| FR-MM-4 | **Region = scope.** A named region is the unit of **focus/solo, metering, A/B and render**: a region can be focused (others dimmed), soloed, and rendered; metering and the A/B reference evaluate over the region. Navigation is marker-based (next/prev marker, zoom to region). | [hard] | planned M2 |
| FR-MM-5 | Track model: **mono**, **stereo** (first-class, for board feeds and mastering), and **linked mono pair** (two mono tracks driven by one control set: fader, pan, mute, solo, automation). | [hard] | planned M2 |
| FR-MM-6 | **Automation of fader and pan** on every track and on the master: points on the timeline, write-on-move ("touch") recording, and undo — via the engine's `AutomatableParameter` / `AutomationCurve` API (present upstream, **not yet wired** in the studio UI). | [hard] | **partial (2026-12-15)** — track **volume** automation via `Session::setTrackVolumeAutomation` + `automation[]` in the recipe (one undo transaction per curve); no pan curve, no read/touch/latch/write, no lane UI (EPIC9_GAPS §5.4j C11, §5.5) |
| FR-MM-7 | **Stereo metering** per track and master (separate L/R), replacing today's single `max(L,R)` bar; peak hold and clip indication retained. The **per-input** recording meters (32 channels, FR-CAP-23) are a separate, already delivered subsystem — they do not turn the track/master bar into L/R. | [hard] | planned M2 |
| FR-MM-8 | **Master plugin chain** editable in the UI (insert / reorder / open / remove plugins on the master bus). Today's `PluginBrowser` targets tracks only. | [hard] | **partial (2026-12-15)** — master **built-in** effects via `masterPlugins[]` / `Session::insertMasterBuiltinPlugin` (inserted before the monitor limiter); no GUI master chain, no external master plugins, no reorder/open (EPIC9_GAPS §5.4k) |
| FR-MM-9 | **Loudness metering** on the master: EBU R128 integrated + short-term + true peak, via the engine's `te::LoudnessMeter`. | [target] | **partial (2026-12-15)** — offline measure of a rendered file with the engine's `te::LoudnessMeter` (`WavExport::measureFile`, `--measure <file.wav>`, `.report.json` `measured`); no live meter on the master strip (EPIC9_GAPS §5.4k) |
| FR-MM-10 | **Mastering render** uses the engine's `Renderer::Parameters`: `shouldNormaliseByLUFS = true`, `normaliseToLevelDb` (default **−13.5**), `limitTruePeak = true`, `truePeakCeilingDb` (default **−1.0 dBTP**); all three overridable per session and per render. | [hard] | **delivered (2026-12-15; per-session targets + UI 2026-12-24, P4-4 `804fac8`)** — `WavExport::Mastering` → `Renderer::Parameters` (`shouldNormaliseByLUFS`, `normaliseToLevelDb` −13.5, `limitTruePeak`, `truePeakCeilingDb` −1.0, `ditheringEnabled`); per-session targets in the Edit property `rrsMasteringTargets` (`MasteringTargets.h`, `getMasteringSettings()`/`setMasteringSettings(settings, error)`, stored targets quantised to 0.1 dB), per-render override via CLI (`--normalise-lufs`, `--true-peak`, `--plain-render`; `--true-peak` enables LUFS normalisation), precedence CLI > session > defaults; `MasteringSettingsDialog` + toolbar button / Markup menu; report `targets.*` = actual render values (EPIC9_GAPS §5.6) |
| FR-MM-11 | **Reference A/B**: load the finished `cm` master (or any WAV) as a reference track and switch between mix and reference at matched loudness. | [target] | planned M4 |
| FR-MM-12 | **Export scope** — full session, named region, or **selected tracks only** (stems) via `Renderer::Parameters::tracksToDo`; the export UI shows **progress** (`Handle::getProgress()`) and a working **Cancel** (`Handle::cancel()`). Neither is surfaced today. | [hard] | planned M2 |
| FR-MM-13 | **Delivery format**: **24-bit WAV at the session rate (48 kHz)** is the canon — session mix, region mix, per-track stems. **Revised 2026-12-27 (owner decision, D35):** a mix render (session or region) may also write a **320 kbps CBR MP3 companion with ID3v2.3** next to the WAV (default on, opt-out via export settings/`--no-mp3`; FR-MST-8); stems and multitrack export stay **WAV only**. Checksums, packaging and distribution stay **outside** the studio (`cm`/ffmpeg; NG11). | [hard] | **delivered in code (2026-12-27, merge `fe4632f`)** — WAV 24/48 + `<name>.report.json` (+ optional `mp3` block) + verified `<name>.mp3` for `Export mix`/`Export WAV`/`Export region`, `--export-session`, `--export-regions`; MP3 on by default (`rrsExportSettings.mp3Enabled=true` when absent); `--mp3`/`--no-mp3`/`--mp3-tags`; GUI `Export settings…`; `Id3Tags`, `LameEncoder`, `Mp3Export` (FR-MST-8); stems/multitrack WAV only; manual acceptance `MANUAL_TEST_MP3.md` pending |
| FR-MM-14 | **Horizontal time zoom** on the arrangement (pixels-per-second), independent of the auto-fit window, plus zoom-to-region / zoom-to-selection. | [hard] | **partial (R3, 2026-12-08)** — user zoom/pan/fit and follow are delivered and persisted (`src/ui/TimelineViewState.h`, `zoomToRange` exists); the window is expressed as `originSeconds` + `spanSeconds` rather than pixels-per-second, zoom-to-region is not wired to a UI action; snap/grid (Epic 8 phase 4) — **delivered in code** (`e82514c`: E8-4.2a `TimeGridSnap.h`, E8-4.2b snap chip/grid, E8-4.3 `[-][Fit][+]`; manual `[4]` pending) |
| FR-MM-15 | A **curated free plugin set** (starting recommendation: **Calf, LSP, x42, TDR Nova**) with an install guide and a scan check. Plugin binaries are **never bundled** (NFR-L-5). **Extended 2026-12-19 (owner decision, FR-MM-17):** the curated set also covers a **stereo widener / Haas / doubler** category — candidates are verified for licence, arm64 build, plugin format, state size (≤ 2 MiB, the recipe cap) and mono compatibility before being recommended. | [target] | **partial (2026-12-24, P4-4/P5-0/P5-1 on-site)** — framework `docs/PLUGIN_SET.md` (goals, admission criteria, verification procedure, install/scan, plugin-free path via `cm`/ffmpeg); **candidates in §4** (research `scout` + **on-site P5-1 2026-12-24** on 105 + macOS scan: x42-dpl v0.7.3 master chain OK, TP ON −0.981 dBTP at −1, state 459/460/455 B, `dpl:mono`, reopen/recipe, `monoSum` delta 0; LSP 1.2.38 `ovs=22` + `boost=0` −1.000 dBTP, state 2183 B; install 1.2.38 instead of apt 1.2.14), **still NOT approved** (pending LV2 editor/GUI, `ffmpeg ebur128`, end-to-end −13.5 LUFS, LSP mac, owner approval); stereo widener/Haas/doubler category — own plugin P5-2 (`raw-radio-studio-stereo`, local repo `543f279`), external candidates not chosen; ADR 0006 Accepted |
| FR-MM-16 | The **mentor** is an out-of-app opencode agent + skill: it reads `session.json`, studio notes and metrics and walks the engineer through the mix step by step. Nothing mentor-related is embedded in the application (NG12). | [target] | **partial (2026-12-24, R7-1/R7-2/R7-3 delivered merge `338ca03`)** — v1 = R7 out-of-app: `studio/mentor/context.json` export (schema v1, read-only, `--open-project <dir> --export-context [<file>]`, compile-time guide sha256; `R7-1`), opencode skill + read-only agent in `mentor/opencode/` (`R7-2`), verifier `scripts/check-mentor-context.py` (21 unittests) + 5 acceptance cases prepared (`R7-3`, manual run with a real model pending — `MANUAL_TEST_AGENT.md`); in-app Assistant — separate owner decision (NG12 amendment); `JUCE_USE_CURL=0`; on 105 `qwen2.5vl:7b` lacks tool-calling — owner chooses the model (`EPIC9_GAPS.md` §5.7) |
| FR-MM-17 | **Stereo spread / width (Haas / doubler / widener) — universal, not tied to one instrument.** Any studio source can be widened: a single track or instrument, a group/bus, a bus-return or the master. The tool is a stereo width / Haas-style delay / doubler / widener with explicit parameters — **amount (width), delay, decay/feedback and mono compatibility** — and is realized only as Tracktion built-in effects or plugins (third-party VST3/AU/LV2 **or own plugins built as separate plugin projects**, FR-MM-2 / NG9; never bundled, NFR-L-5; never studio-core DSP). A mono source stays mono-safe: a mono check (mono sum) is part of acceptance — a widening effect that collapses or comb-filters the mono sum is not accepted. **Per-section application** (e.g. only a solo inside a song) is **not** a goal of this requirement: it is derived later from P2-2 plugin-parameter automation / clip editing. Examples (solo guitar, drums, keys, backing vocals, reverb bus) are usage examples only — the requirement and acceptance are common. Package **P5** ([`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md)), owner decision **2026-12-19**; ADR 0006 Accepted (2026-12-24, [`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md)); mono check contract [`MONO_CHECK.md`](MONO_CHECK.md) (P5-0 docs; **mono-check measurement delivered 2026-12-24, merge `3f0acce`, P5-3.1** — `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu` in `WavExport::Measurements`, `--measure` JSON and `.report.json` `measured`; UI control not in v1). | [target] | **partial** — mono-check measurement delivered (`3f0acce`, FR-MM-17/NG9); own plugin P5-2 — local repo `raw-radio-studio-stereo` (`543f279`, mono-safe M/S widener `width`/`delay`/`decay`/`mono_compatibility`/`mix`/`low_cut`, macOS VST3/AU built, tests 16/119 329; remote/Linux/CI/acceptance pending; not bundled); external on-site P5-1 done on 105 + macOS scan (candidates not approved); P5-3.4 guide updated (`MIXING_GUIDE.md` §6.1); P5-4 manual acceptance pending |

> **Relationship to previously deferred targets.** FR-MM-6 delivers the **fader/pan slice** of the
> Epic 4 `[target]` **FR-MIX-9** (plugin-parameter automation stays out of scope); FR-CM-2 / FR-MM-4
> close the **markers** half of the Epic 4 `[target]` **FR-ED-7** (tempo map remains open); FR-MM-14
> is the Epic 8 phase 4 zoom applied to this workflow. No existing requirement is renumbered.

#### 3.9.4 Boundaries of this role

- **No own DSP in the core** (FR-MM-2 / NG9) — the only normalization built into the render path is the
  engine's LUFS / true-peak stage (FR-MM-10). Own plugins (if any — e.g. a stereo widener,
  FR-MM-17) are **separate plugin projects** hosted like third-party plugins and never bundled.
- **No strict determinism** (FR-MM-3 / NG10) — `concert-master` keeps the frozen reference render;
  the studio's mixes are reproducible "well enough to reopen and continue", not sample-identical.
- **No distribution / checksums / upload in-app** (FR-MM-13 / NG11) — the studio may write a
  verified 320 kbps MP3 companion (ID3v2.3) next to a mix render (FR-MST-8, D35); WAV stays the
  reference, stems/multitrack stay WAV only.
- **No embedded model** (FR-MM-16 / NG12) and **no plugin bundling** (FR-MM-15 / NFR-L-5).
- **No external DAW** is part of the workflow (FR-MM-1); the A/B target is the `cm` reference master.

> **MixRecipe v4 — delivered (merge `08f37c4`, 2026-12-21; branch `feat/p2-1c-recipe-v4` from
> `main` `f7e73a7`: `85f0e63`; review `approve with comments`; gate 2 on `85f0e63`: Release 12/12
> `363.30 s`, ASan 12/12 `415.24 s`).** `schemaVersion = 4`; parser accepts
> 1..4, v4-only fields in `<4` are rejected (`requires version 4`, `expected 1 .. 4`); the writer
> stays minimal (v1/v2/v3 byte-identical; v4 written only when a v4 field is present —
> `needsVersion4`/`effectiveVersion`). New fields: `panAutomation[]`
> `{trackIndex, points[{time, pan −1..+1, curve −1..+1}]}` (empty points = clear);
> `masterAutomation { volume: {points[{time, db, curve}]}, pan: {points[{time, pan, curve}]} }`
> (empty `{}` rejected; an absent sub-object = leave untouched; `points: []` = clear);
> `pairAutomation[]` `{pairId, optional?, volume?: {points db}, pan?: {points pan}}` (`pairId`
> non-empty trimmed, duplicates rejected, `optional` strictly bool, at least one of
> `volume`/`pan`; common point validation — finite, `time >= 0`, non-decreasing, ranges; strict
> unknown keys). **Duplicates of `automation[]` (trackIndex), `panAutomation[]` (trackIndex) and
> `pairAutomation[]` (pairId) are rejected** — for `automation[]` this is a tightening for
> v1–v3 too (previously last-wins; no fixtures had duplicates). **Capture**
> (`Session::captureMixStateAsRecipeJson`): a linked pair writes its curves once in
> `pairAutomation[]` (`pairId`, `optional: true`), members are not duplicated in
> `automation[]`/`panAutomation[]`; legacy per-member volume stays in `automation[]` when the
> pair has no volume curve; non-pair tracks: volume → `automation[]`, pan → `panAutomation[]`;
> master → `masterAutomation` (only non-empty curves); pairs without curves are not written;
> old scenes / `mix.json` without new curves stay v3 (not rewritten). **Apply**
> (`MixRecipeApply`): phase 1 before any mutation — `panAutomation[]` for a linked-pair member is
> always an error; `automation[]` of a member plus `pairAutomation[].volume` of its pair is a
> conflict (FR-AUT-1; legacy volume without pair volume allowed for v3 compatibility); unknown
> `pairId`: `optional: true` → warning + skip, otherwise error; duplicates → error; phase 2
> after volume automation through the P2-1a API (`setTrackAutomation`, `setMasterAutomation`,
> `setPairAutomation`, `persist=false`), one save at the end when changed; exact same-curve
> no-op; `automationChanged`/`anythingChanged`/`exactFormChanged`/`onlyExternalRecipe` account
> for the new fields; `Outcome` counters `panAutomation`/`masterAutomation`/`pairAutomation` (not
> printed in `mix applied:`/toast — optional follow-up); re-apply idempotent; `--apply-mix`/
> `MixFileModel.h` accept v1..v4; scenes work. Cheap P2-1a fixes in the same branch:
> `offsetPairAutomation` no-op at clamped shift (no undo/save/notify); duplicate `automation[]`
> rejected (parser + apply); reopen/`loadMonitorLimiterState` fail-closed when
> `masterMuted == true` without the mute node (`masterMuted` reset + studio warning — no
> fail-open); `Session.h:3024` comment. Details — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4z2,
> [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §7.18.

> **MixRecipe v5 — delivered (merge `56ca1ba`, 2026-12-22; branch `feat/p2-2c-recipe-v5` from
> `main` `11fed4f` (code base `a666dee`): `985aac9` + fix `1fdba0d`; review `approve with comments`
> on `985aac9` → delta `approve with comments` on `1fdba0d`; gate 2 on `1fdba0d` (Linux-105):
> Release 12/12 `381.80 s`, ASan 12/12 `438.99 s`).** `schemaVersion = 5`; the parser accepts
> 1..5, `pluginAutomation` in a `version < 5` is rejected (`requires version 5`, `expected 1 .. 5`
> for version 6); the writer stays minimal (v1..v4 byte-identical; version 5 emitted only when
> `pluginAutomation` is non-empty — `needsVersion5`/`effectiveVersion`). New field
> `pluginAutomation[]` (root and scene bodies): `scope` `track` / `bus` / `master` — `track` →
> `trackIndex` (1-based, valid; a return track is allowed as a track) and no `bus`; `bus` → `bus`
> (cue-mix name, exact) and no `trackIndex`; `master` → both forbidden. Plugin identity is
> exactly ONE branch: **builtin** (`builtin` catalogue id + `index` ≥ 0, 0-based occurrence among
> the same `typeId`, default 0) **or** **external** (`vendor`+`name` trimmed non-empty +
> `ordinal` ≥ 0, 0-based among hosted externals, default 0); `params`/`state`/`enabled` are
> forbidden. `paramId` non-empty; `points` required (an empty list = clear): `time` ≥ 0 finite
> non-decreasing, `value` normalised 0..1 finite, `curve` −1..1 finite default 0; limits
> **10 000 points / 1000 entries**; unknown keys and a duplicate key `(scope, trackIndex|bus,
> identity, paramId)` → error; `scope` is not trimmed; `optional` bool default false. **Capture**
> (`Session::captureMixStateAsRecipeJson`): only non-empty curves; track builtin/external (not a
> return), cue-return → `scope:"bus"` (no duplicate as track), master; `optional:true`; empty
> vendor/name → warning + skip; protected/instrument/clip are not listed. **Apply**
> (`MixRecipeApply`): phase 1 (before mutations) — validation/resolve, accounting for planned
> inserts (`plugins[]`/`buses[].plugins`/`masterPlugins`) and exact removals, keep-set for
> `pluginsExact` only for reachable targets with an existing parameter, cap 1000 for a hand-built
> `Recipe` too; missing plugin/parameter: `optional` → warning + skip, required → error;
> protected/instrument/clip → error (instrument even when optional). For a **planned external**
> `paramId` is checked deferred immediately after the plugin-insertion block; structural writes
> are suppressed (`writesSuppressed`) until success — on failure of that check no file/audit is
> written; in memory form fields and the plugin insert are applied before the check (exception
> documented in `MixRecipeApply.h`). Phase 2: `sameCurve`-skip only with `pluginsExact` (a sparse
> repeat of an identical curve applies as a form record), clear/set with `persist=false`,
> `++Outcome::pluginAutomation`, `pluginAutomationChanged` in `anythingChanged`,
> `onlyExternalRecipe` accounts for `pluginAutomation`; a sparse recipe with only optional skips
> saves once; `persist=false`/no-op writes nothing. Scenes v5 and region snapshot/restore
> (`RegionSceneGuard`) use the same parse/apply; `--apply-mix` accepts v1..v5; `MixFileModel`
> parses v5. Open follow-ups (not blockers): m2 caching of the builtin listing/scratch in phase
> 1; observation on external undo/redo (`ExternalPlugin::flushPluginStateToValueTree()` writes a
> `state` chunk through `UndoManager` and adds empty undo actions — pre-existing, not P2-2c);
> delta-review minors (`MixRecipeApply.h:64-77` contract wording, `deferredPluginAutomationFailed`,
> external keep-set integration test, possible duplicate warning). Details —
> [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4z6, [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md)
> §7.22.

### 3.10 Concert recording — native recorder (R2-A delivered; soak gate open)

> **Status: R2-A delivered, the switch gate is not passed.** Epic 9 stage **R2**
> ([§9](#9-roadmap-epics-09)), executed as the mandatory stream **R2-A** of
> [`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md) (§0.2 «Два потока»). The studio **records** a
> concert into a session directory that the `concert-master` tooling reads: `record.json` v3,
> `journal.jsonl`, `audiofiles/NN_<role>.wav`, preallocation + disk guard, device-loss auto-stop,
> channel-length equality, per-channel meters and the role/preset record UI. What is **not** done is
> listed in §3.10.7 and [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §4.2/§5.1 — most importantly runtime
> recovery from the journal, the delegated `cm-record verify|repair` wrapper, the `xrun` counter in
> the UI and the two soak runs. Until the gate is passed ([§4.9](#49-recording-soak-parity--gate)),
> live concerts are still recorded with `cm-record` and the studio records training sessions (D31).
> Decisions **D29–D31**; ADRs [`0003`](adr/0003-native-recorder.md), [`0004`](adr/0004-cm-compatible-recording-format.md),
> [`0005`](adr/0005-recorder-switch-gate.md). Live status and evidence:
> [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §2.

#### 3.10.1 Baseline — what the capture path already does

Verified in the tree at the start of R2 (so the requirements below described **gaps**, not
greenfield) — the third column says what R2-A changed:

| Already in place | Where | R2-A |
|------------------|-------|------|
| One device opens **all** of its input channels; per-track input mapping with layouts (mono/stereo/multi) and occupancy marks | `src/studio/AudioEngine.cpp` (`useDefaultInputChannels`), `src/studio/InputMapping.h`, `src/studio/InputGrouping.h` | reused (a concert session records **mono** inputs only) |
| No hard track-count limit; an N-channel **interleaved** file per take is expressible | `Session`, `src/ui/InputMenuModel.h` | reused |
| Multitrack take recording via the engine writer (WAV, TE flushes every **6 s** — `numSamplesPerFlush = 48000 * 6`) | `third_party/tracktion_engine/.../tracktion_AudioFile.cpp` | kept, plus a ≤ 2 s journal flush and an explicit `fsync` on stop/device loss |
| Orphaned-take recovery + `RecordingRecoveryReport`; autosave 30 s; lock/`uncleanShutdown` | `src/studio/Session.cpp` | reused |
| Header finalisation ~1 Hz on the message thread | `src/studio/Session.cpp` | reused (keeps a growing take readable at any instant) |
| Take repair/finalisation helper (32-bit only; **RF64 was not handled** and was reported as `consistent`) | `src/studio/WavRepair.cpp` | **fixed** — RF64 `ds64` is parsed and checked (FR-CAP-8) |

| Was missing (this section's requirements) | Now |
|-------------------------------------------|-----|
| 18–32-channel capture **UI** and **per-channel meters** (levels were `std::atomic<float> peak[2] / rms[2]`) | **delivered** — `InputLevels` (32 slots), `MeterPanel`, the record dialog (§3.10.5) |
| **Preallocation**, **disk guard**, **fsync policy**, **channel-length equality check** | **delivered** (FR-CAP-9/10/11) |
| **Device-loss detection + auto-stop** | **delivered** (FR-CAP-20) |
| cm-compatible **session layout**, **presets**, session metadata | **delivered** (FR-CAP-1…4; presets are built-in, JSON import is open) |
| Silent truncation on writer failure | mitigated — disk guard + pre-flight refusal + `degraded` status in `record.json` |

#### 3.10.2 Session format on disk (cm-compatible)

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-CAP-1 | A concert session is written to `<root>/<slug>/` with exactly the `cm-record` layout: `record.json` **v3**, `journal.jsonl`, `audiofiles/NN_<role>.wav`, `logs/`. The same directory opens in the studio **and** passes `cm-record status` / `verify` / `cm import --recording` **unchanged** — one format, two writers. | [hard] | **partial** (R2-A1) — `record.json` v3 + `journal.jsonl` + `audiofiles/`; `logs/` is not created |
| FR-CAP-2 | `record.json` written by the studio validates against `concert-master`'s `record.schema.json` (v3), with `additionalProperties: false` honoured. Schema conformance is checked in CI against the pinned cm schema revision, so a format drift fails the build, not a concert. | [hard] | **partial** — conformance by construction + `--selftest-concert-session` round trip; **no CI schema check** |
| FR-CAP-3 | File naming and sanitising follow the cm data rules: NFC everywhere, `sanitize_role()` → `NN_<role>.wav` for channel index 1..32, and a case-insensitive name collision (APFS/NTFS) is a **session error**, never an overwrite. | [hard] | **partial** — NFC + `NN_<role>.wav` + role sanitising delivered; a case-insensitive name collision is **not** detected |
| FR-CAP-4 | Capture is **append-only** audio: one growing WAV/RF64 per channel, no clip files, no rewriting of recorded audio. Montage (clips/markers) lives only in `record.json`, exactly as in `cm`. | [hard] | **delivered** (R2-A1) — one growing file per channel; segments are assembled only when the engine discards a take |

#### 3.10.3 Capture path, RT safety, RF64

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-CAP-5 | Recording runs on a **dedicated writer thread** per session, fed by a lock-free ring per channel, and is **independent of the player and of waveform/thumbnail generation** — neither playback nor a UI scan may stall or truncate the capture. | [hard] | **partial** — the engine's own audio-file writer; the studio adds no I/O to the capture path (message-thread bookkeeping only) |
| FR-CAP-6 | The audio callback only fills rings: **no allocation, no lock, no file I/O, no logging** on the RT thread (NFR-P-5 / NFR-CAP-3). | [hard] | **delivered** (R2-A1/A3) — the input tap does atomic stores only; nothing was added to the callback |
| FR-CAP-7 | **RF64 is provided by JUCE, not reimplemented.** `WavAudioFormatWriter` switches the container to RF64 automatically once `bytesWritten >= 0x100000000` (verified: `juce_WavAudioFormat.cpp`), padding the header with a `JUNK`/`ds64` placeholder so the payload never shifts; the reader side already accepts RF64. The studio writes **no** container code of its own. At 24-bit/48 kHz mono the threshold is **≈ 8.28 h per channel** (≈ 0.46 GiB per channel-hour), so a 3-hour concert stays plain WAV; the requirement is that RF64 files open, play and finish correctly. | [hard] | **partial** — JUCE's RF64 path; an assembled (multi-segment) take is written as a plain WAV, so > 4 GiB merged takes are out of contract |
| FR-CAP-8 | **`WavRepair` must handle RF64.** Today it returns `status = consistent` with `detail = "RF64 not handled"` — i.e. it *claims* a long file is fine without checking it. Required: verify 64-bit `ds64` sizes and the actual data length, and **never** report a file as consistent when it was not examined. | [hard] | **delivered** (R2-A2) — `ds64` parsed and checked, never «consistent» without examination |
| FR-CAP-9 | **Durability policy**: preallocate channel files at session start; flush audio **and** the journal together at least every **2 s** (cm parity), with an explicit `fsync`/`fdatasync` policy — the engine's 6 s flush and ~1 Hz header finalisation alone are not a crash-safety contract. | [hard] | **delivered** (R2-A2) — extents reserved, journal ≤ 2 s, explicit `fsync` on stop/device loss |
| FR-CAP-10 | **Disk guard**: a session start is refused below the free-space threshold (with an ETA), and a mid-session free-space drop stops capture gracefully. Capture must never continue into a JUCE `writeFailed`/truncated file without a loud, recorded failure. | [hard] | **partial** — start refused below the threshold with the free/required/head-room line; a **mid-session** free-space drop is not polled |
| FR-CAP-11 | **Channel-length equality**: at finalisation every channel must hold the same frame count; a mismatch is surfaced as an error, recorded in the journal as a `warning`/`xrun` event, and offered to `cm-record repair` — never papered over. | [hard] | **delivered** (R2-A1) — every channel is capped at the shortest one (trim, never zero-pad); a missing channel makes the status `degraded`/`failed` |

#### 3.10.4 Journal, crash recovery, verify/repair delegation

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-CAP-12 | `journal.jsonl` is **byte-compatible with cm**: one JSON object per line, `\n`, UTF-8, EN messages — `{v:1, seq, kind, at (RFC3339 UTC), …}` with `kind ∈ header \| frames \| xrun \| warning \| rf64.begin \| rf64.commit \| stop` and `ch[].{i, frames, writtenBytes, crc32}` (cumulative counters, not deltas). Written append-only and flushed **with** the audio. | [hard] | **partial** — the minimal (gate) journal is written; the full cm parity is R2-B and open |
| FR-CAP-13 | **Dropout accounting**: every detected underrun/overload writes an `xrun` event with `lostFrames` (+ `estimated`, `source ∈ coreaudio-overload \| timestamp-gap \| alsa-epipe \| unknown`) and feeds a session counter shown in the UI. Zero silently-lost frames is the gate criterion ([§4.9](#49-recording-soak-parity--gate)). | [hard] | **partial** — `xrun` events with `lostFrames`/`source: timestamp-gap` are journalled and counted in the headless report; **no UI counter** |
| FR-CAP-14 | **Runtime recovery, external repair.** Opening a crashed session finalises every channel from the journal (last valid `frames` per channel), discards only a torn tail line, and reports recovered/estimated-lost frames — **without** external tools. Deep `verify`/`repair` is **not** implemented here: the studio invokes the existing `cm-record verify <session>` / `cm-record repair <session>` and shows the result; a missing CLI is an explicit error, never a silent substitute. | [hard] | **partial** — the journal is written but never replayed; **no runtime recovery on open**, and no `cm-record verify\|repair` wrapper |
| FR-CAP-15 | Journal write failure is critical (retry, then a clean stop) — it is the only record of `writtenBytes`/lengths; losing it makes repair guesswork (cm parity). | [hard] | **partial** — an unopenable journal aborts the start; a mid-session write failure is not retried or reported |

#### 3.10.5 Channels, presets, meters, arming, monitoring

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-CAP-16 | **18–32 mono channels** in one session: one track per channel, one device channel each, with the existing per-track input mapping used to place them (and `None` as a valid "unassigned" state). | [hard] | **delivered** (R2-A1/A3) — one mono channel per input via the record dialog; 32 channels are supported but **not measured** |
| FR-CAP-17 | **Per-channel meters and arming**: peak + clip per channel (not the current 2-channel accumulator), arm/disarm per channel, a "record all" action, and no dropped frames while the UI repaints at 32 channels. | [hard] | **partial** — per-channel peak/clip meters, `Arm` per input and `All/None/Invert` are delivered; a single «record all» action is not |
| FR-CAP-18 | **Channel presets**: a named layout = ordered `{role, name, hardwareInput}` list, importable/exportable as JSON and compatible with the `cm` preset names (e.g. `band-18`), so a preset built in one product is usable in the other. Role names drive `NN_<role>.wav` (FR-CAP-3). | [hard] | **partial** — three built-in role presets (`band-18`, `band-8`, `board-2`, input *N* → channel *N*); JSON import/export is open |
| FR-CAP-19 | **Monitoring is a manual, explicit choice — never automatic.** The engineer *can* hear the inputs while recording (monitor level control, software cue mixes of Epic 3 still apply), but soft monitoring is **off** by default, is never enabled by the app on open, on record or on a device change, and is **headphones-only**: enabling it is blocked while any input trim is above 0 dB, and an in = out device (built-in mic + speakers) shows an explicit acoustic-loop warning first. The studio output is protected by the **master-plugin limiter** of FR-CAP-27 (on = user ceiling, off = a hard 0 dBFS limit), never by a device-callback clamp. Concert capture is **straight-line** (no punch-in/out, no loop-recording; concert overdub is out of scope — NG14), while the R2b studio workflows (§3.10.8) may record additional takes under playback. **Revised 2026-12-08** after an acoustic-feedback incident (owner, XR18 + speakers). | [hard] | **delivered** (R2-A3/R2b/P0) |

#### 3.10.6 Device loss and the one-clock constraint

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-CAP-20 | **Device loss is detected and acted on**: if the input device disappears or the device becomes unavailable (`EBUSY`, format change), capture **stops cleanly** (files finalised, `stop` event with a degraded/aborted status), the session stays openable, and a blocking alert is shown. The transport must never keep "recording" into a dead device, and frames must not be silently zero-filled. | [hard] | **delivered** (R2-A2) — 250 ms debounce, clean stop, `degraded`/`device-lost` in `record.json`, no auto-resume; the operator sees a status-line warning, **not** a modal alert |
| FR-CAP-21 | **One device, one clock**: all channels share one input device and one clock; no aggregation, no drift compensation, no channel-count change mid-session (matching the standing limitation). A channel-count change requires a new session. | [hard] | **partial** — one device/one clock holds by construction (the engine opens one device); a channel-count change mid-session is **not** detected |
| FR-CAP-22 | **Preflight before arming**: fixed **48 kHz** (cm compatibility), device exposes all requested channels, target directory writable, free-space guard satisfied (FR-CAP-10) — refuse the start instead of discovering a problem at hour two. | [hard] | **delivered** (R2-A2/A3) — 48 kHz/24-bit only, device channel count, writable folder, free-space gate in the dialog |

#### 3.10.7 Boundaries of this role

- **No process supervision** of `cm-record` (NG13) and **no in-app verify/repair** (NG15 / FR-CAP-14).
- **No own RF64/container writer** — JUCE's writer is used and its RF64 path is covered by tests
  (FR-CAP-7/8); what we own is the *session* (layout, journal, durability policy), not the codec.
- **No punch-in/out and no loop-recording** for concert capture (NG14); concert capture is
  straight-line. Studio takes under playback are the separate R2b stage (§3.10.8).
- **No cloud / multi-device** capture (NG2/NG8): one machine, one device, local disk.
- **Per-track output routing to arbitrary XR18 output pairs** is out of scope (`later`).

#### 3.10.8 Meters, monitoring and input trim (delivered behaviour, R2/R2b)

These requirements were not in the original R2 contract; they grew out of the owner's on-hardware
sessions (2026-12-08) and are now hard rules of the recording/monitoring path. They are numbered
after FR-CAP-22 so no existing requirement is renumbered.

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-CAP-23 | **Input meters are always live.** Per-channel input levels are measured from the raw hardware buffers (a session-lifetime `AudioIODeviceCallback` writing atomics) and are **independent of the monitor mode, the monitor gate, Console/Studio and playback-context rebuilds**. Device-recreation re-attaches the second (per-device measurer) source; a dead meter is a defect. | [hard] | **delivered** (R2b-2 fix / R2b-3) |
| FR-CAP-24 | **Monitor never interrupts a take.** Enabling/disabling soft monitoring while recording must not restart the transport, must not stop the take and must not truncate the file: the intent is applied after the pass (the pinned engine's `InputDevice::setMonitorMode` → `restartAllTransports` → `stopIfRecording` must not be reachable mid-take). | [hard] | **delivered** (R2b-3) |
| FR-CAP-25 | **Digital input trim before the record tap.** A per-input trim (**−24 … +6 dB**, default 0) is applied as the device input gain *before* the record tap and the monitor bus, so it changes the recorded file, the monitor and the (post-trim) meters identically; the console shows a `CLIP` indicator when the trimmed signal reaches 0 dBFS. A trim above 0 dB requires an explicit confirmation naming headphones, and the model clamps at +6 dB. | [hard] | **delivered** (R2b-3/P0) |
| FR-CAP-26 | **Monitoring is never auto-enabled; loop guards are mandatory.** A persisted «studio monitoring» state is ignored on open; no code path enables soft monitoring on record, on device change or in a self-test without an explicit flag. Enabling monitoring is refused while any trim is above 0 dB, and an in = out device shows an explicit «use headphones, speakers will feed back» warning. Self-tests default to monitoring off (`--allow-monitor` opts in). | [hard] | **delivered** (P0, 2026-12-08 incident) |
| FR-CAP-27 | **Studio output protection lives in the master plugin — the device callback does not clamp.** **Revised 2026-12-10** after the old contract was found physically unworkable: Tracktion renders into its own real output buffer while our `AudioIODeviceCallback`s receive a **temporary** one, so a callback-level clamp could never sit on the real output path (the previous «unconditional −1 dBFS clamp» is **withdrawn**). The protection is a **master plugin inside the Edit graph**, where the real output exists. With the limiter **on**, the ceiling is the user value (default **−1.0 dBFS**, range **0.0 … −6.0 dBFS**, FR-LIM-1); with the limiter **off**, a **hard limit at 0 dBFS is always active** — an overload stays audible but the output never exceeds full scale. The limiter is a monitoring/mix-path component: it is **bypassed in every offline render** (session / region / stems), where the delivered level is set by the R6 normalisation (FR-LIM-5, FR-MST-2). | [hard] | **revised 2026-12-10 — planned (R4-8)**; the old callback clamp is superseded |
| FR-CAP-28 | **Prepare a concert session without starting the take ("Open").** The *Record a concert session* dialog shows three buttons — `[Open] [Record] [Cancel]` (`ConcertDialogAction { openOnly, recordNow }`); `Open` (`Concert_OpenButton`: EN `Open`, RU `Открыть`, tooltip `Concert_OpenTip` — `Prepare the session, channels and files without starting the recording; press Record to start` / RU) is enabled under the same validity and free-space conditions as Record. `Enter` = Record, `Esc` = Cancel (noted: inside a `TextEditor` these keys may be consumed first — verified by the manual check). Open performs the **same preparation** as Record — `Session::beginConcertRecording(request)`: `<destination>/<slug>/`, `record.json` v3 (`ConcertRecorder::begin()`), `audiofiles/`, `journal.jsonl`, `studio/session.tracktionedit`, `studio/notes.json`, channel tracks with their roles (mono, input mapping, arm, console monitoring, 24-bit / 48 kHz, recorder namer, output safety) — then waits for `isConcertRecordingReady()` (150 × 200 ms), but **does not call `session.record()`**. The status line reads `Main_ConcertSessionOpened`: `Concert session ready: {n} channel(s). Press Record to start.` / `Концертная сессия готова: каналов - {n}. Нажмите Record для старта.`; Inputs/Tracks panel and the HUD refresh. The take starts **only** on the transport **Record** button (`session.record()`, the existing concert path): the transport handler sets `concertTakeStartedMs` and the status `Main_RecordingConcert` (`Recording concert session: {n} channels`) for a concert session; the prepared session must not be disturbed. **Record in the dialog keeps its current behaviour** (prepare + immediately start the take). **Cancel/close without recording:** a session whose take **never started** (`takeAttempted=false`, `takeFilesStarted=false`, `deviceLost=false`, `interrupted=false`, `segmentIndex<=1`, `getTakeFrames()==0`, no take files) finalises through `ConcertRecorder::finalize()` as **`record.json` `status: "planned"`** — a valid cm schema enum value (DATA-04, "recording was never started; nothing to import"); `degradedReason` is empty, `repair.required=false`, `files[]`/`clips[]` are empty, the journal gets `stop` with `status: planned`. `cm import` rejects `planned` as `recording-planned` (nothing to import). A take that **did** start but produced 0 frames remains `failed` / `channel-error`. | [hard] | **delivered (2026-12-19)** — merge `4f71621` (`d390741` + fix `2caa5d0`, `approve` on `2caa5d0`; gate 2 on `2caa5d0`: Release 12/12 `341.26 s` + ASan 12/12 `390.72 s`; local unit `219 / 83 231`, integration `concert Open*,concert recording*` `8/172`; reviewer `concert Open*` `4/4 (76)`); open follow-ups (`EPIC9_GAPS.md` §5.4w) |
| FR-CAP-29 | **Concert retake — replace a finalized take in the same folder (retake).** When a **finalized** concert take is present (`isConcertRecordingSession()` + `hasConcertTake()` i.e. `concertTakeFinalized`), pressing transport **Record** (button or `R` hotkey) asks for explicit confirmation (`juce::AlertWindow::showOkCancelBox`, `SafePointer`): `Concert_RetakeTitle` — `Start recording again?` / `Начать запись заново?`, `Concert_RetakeBody` — `Old clips will be overwritten.` / `Старые клипы будут перезаписаны.`, buttons `Common_Ok` / `Common_Cancel`. **Cancel** changes nothing. **OK** calls `Session::retakeConcertRecording(error)`: all **preflights run before any old file is touched** (active input device with ≥1 channel, the stored normalized `concertRequest` → `ConcertSessionPlan::fromRequest`, `checkFreeSpace`, device channel count for the plan, `root.hasWriteAccess()`) — a refusal leaves the finished take intact; then transport stop + `endConcertRecording()`, removes **only the take's own artifacts** (`record.json`, `journal.jsonl`, the planned `audiofiles/NN_<role>.wav`, `audiofiles/.take/`) — foreign/unknown files in the folder are preserved; rebuilds the session through `beginConcertRecording(storedRequest)` (new Edit with **no clips**, cursor at 0, tracks/roles/arming/console monitoring, fresh `record.json`/`journal.jsonl`, `concertTakeFinalized=false`). `MainComponent` starts the new take through the shared `startConcertTakeWhenReady(false)` (poll 150 × 200 ms → `session.record()` → `Main_RecordingConcert`; timeout `Main_TakeNotStarted` + error), the same helper used by the Record/Open dialog flow (`requestRecord()` serves the Record button and `R`). A prepared-but-not-finalized (`Open`) session and ordinary studio sessions keep their behaviour (Record just records; studio sessions create new takes from the cursor — the confirmation is concert-only). The background hash pass in `ConcertRecording.cpp` checks the `sessionId` of the current `record.json` before overwriting so a stale pass cannot clobber a retaken take. While recording, Stop behaves as before. | [hard] | **delivered (2026-12-19)** — merge `061a89e` (`be13c87`; review `approve with comments`, no blockers; gate 2 on `be13c87`: Release 12/12 `350.12 s` + ASan 12/12 `397.84 s`); local fast-set 3/3, `check_ui_ascii --i18n` OK, `add_test = 12`, integration `concert retake*` `2/89`; open follow-ups (`EPIC9_GAPS.md` §5.4x); dmg/install — DONE (devops, 2026-12-19): dmg `134cceae…`, binary `4ce12769…`, installed — awaiting owner acceptance; rollback `…20261219T124659Z/` (binary `1538df7d…`) |

| FR-CAP-30 | **Preallocation growth reserves the DELTA, never accumulates a tail (delivered `5bec73a`).** `ConcertRecorder::reserveFileSpace` (`src/studio/ConcertRecording.cpp:305-340`) with the growth path (`grown = reservedBytes + 300 s`, `:1207-1234`) must reserve only the additional bytes; on macOS `fcntl(F_PREALLOCATE)` with `F_PEOFPOSMODE` adds `grown` **on top of** the already allocated space (found on the 2026-12-19 concert: 13 channels accumulated ~170 GiB of tail over ~2 h for ~13 GB of data and filled the disk to 330–390 MiB free, HUD `LOW DISK`); Linux `fallocate(0, KEEP_SIZE, bytes)` does not accumulate (to verify/cover by a test). Contract: a growing channel file's allocated size (`st_blocks × 512`) stays within the reserve head-room of its logical size; finalisation/reclaim releases the tail so that `st_blocks × 512 ≈ size` (`du ≈ size`); both finalisation paths (single-segment rename and the multi-segment assembly) and the hash pass must not be fooled by a reserved tail. Tests: unit/integration on the delta arithmetic + a headless record/finalise `st_blocks` check on macOS and Linux, plus a real tail measurement; the optional one-off reclaim for existing sessions stays manual per the owner's say-so. See `EPIC9_GAPS.md` §5.4y / §4.2 п. 20, `PLAN_STUDIO_LEVEL.md` §2b. | [hard] | **delivered (2026-12-20)** — merge `5bec73a` (branch `feat/recorder-hotfix`, `d1a2588` + fix `6de3bc3`; delta review `approve with comments` on `6de3bc3`, no blockers/majors — Nit/Info + follow-up `setRoutingModel`/submix under lock; gate 2 on `6de3bc3`: Release 12/12 `352.61 s` + ASan 12/12 `401.86 s`; local unit 227 / 83 921, channel-lock 108/108, panel 29/29, Mac fast-set 3/3, `--i18n` OK, `add_test = 12`); dmg/install — DONE (devops, 2026-12-20: dmg `76a148de…` 14 936 030 B, binary `f1a69853…` 32 225 024 B, installed — awaiting owner acceptance). `reserveFileSpace(file, reservedBefore, deltaBytes)` reserves the **delta** only (macOS `F_PREALLOCATE`+`F_PEOFPOSMODE` with `fst_length = delta`, `F_ALLOCATEALL` instead of `F_ALLOCATECONTIG`; Linux `fallocate(FALLOC_FL_KEEP_SIZE, 0, reservedBefore + delta)` idempotent total); `segment.reservedBytes` grows only on success; the growth planner keeps a low-water `step/4` and tops up to `written + step` (5 min) — no `reserved += step` at 75 % (4/3 overshoot); `reclaimFilePrealloc()` best-effort on every channel in `assembleChannel` (single rename/trim + multi-segment): plain `ftruncate(size)` does not free the tail, `ftruncate(size+1)`→`ftruncate(size)` does (SHA unchanged; APFS/Linux; Windows no-op); a failure to open/stat/first-truncate only adds a warning (channel stays completed, bytes intact), fail-closed only if the size is left at `size + 1`; pure `concertguard::planPreallocStep` in `src/studio/ConcertGuards.h`. |
| FR-CAP-31 | **Stopping an individual channel in a concert take must never silently lose other channels' audio (delivered `5bec73a`).** The 2026-12-19 incident: the operator stopped 4 of 13 channels mid-take; on finalisation `ConcertRecorder::finalize()` trims **every** channel to the shortest one (`minTotal`, `trimWavInPlace` in-place truncate, `ConcertRecording.cpp:2062-2100, 2240+`), so the active channels lost the audio after the stopped channel's end (13 WAVs equalised to 1:42:15, `take.trimmed` 278 008 832 frames = 1:36:32 cut from the active channels). The contract with `concert-master` still requires equal channel lengths; the design (to agree): either **forbid / require explicit confirmation** for stopping an individual channel in a concert take, or **explicitly exclude** the stopped channel from the session with a recorded warning while keeping the other channels' full lengths — never a silent truncation of active channels. The design and the `cm` contract alignment are open; the fix goes together with FR-CAP-30 as the recorder reliability hotfix. Manual regression — `MANUAL_TEST_CONCERT_PREP.md` (hotfix section). | [hard] | **delivered (2026-12-20)** — merge `5bec73a` (`d1a2588` + fix `6de3bc3`; delta review `approve with comments` on `6de3bc3`; gate 2 on `6de3bc3`: Release 12/12 `352.61 s` + ASan 12/12 `401.86 s`; local unit 227 / 83 921, channel-lock 108/108, panel 29/29); dmg/install — DONE (devops, 2026-12-20: dmg `76a148de…` 14 936 030 B, binary `f1a69853…` 32 225 024 B, installed — awaiting owner acceptance). The lock is active for the whole lifetime of an active `concertRecorder` (`beginConcertRecording`/Open → finalize) and lifted after finalize; `Session::isConcertChannelLocked()` / `concertChannelLockedMessage()` (`src/studio/ConcertGuards.h`); guards refuse channel-affecting changes (`setInputTrackModel` diff on enabled/armed/role/hardwareInput, add/remove input/track, `track.inputHardware`/`armed`, `setTrackArmed(index,false)` [re-arm true is the internal setup path], `setTrackInputMapping`, `removeInput`, `removeUnusedInputs`, `removeAudioTrack`, `addAudioTrack`, `createTrackFromInput`, `convertTrackToMidi`, `updateRoutingSend(REC)`); `adoptConcertInputModel` in `begin` is the internal bypass; allowed: transport Stop, trim, mute/solo, pan/gain, markers, MON/MAIN routing, track rename, model volume/pan, take history. **Undo/redo under the lock:** `Session::undo()/redo()` return false with the locked error while locked (the undo stack is not touched); `beginConcertRecording` after setup calls `clearUndoHistory()` + `beginNewTransaction()` (the concert plan is not undoable, so after finalize an undo of a marker edit cannot remove tracks/mapping); `MainComponent::undoEdit()/redoEdit()` show the localised `Concert_ChannelLockedStatus`. UI: `InputsTracksPanel` reloads/rebuilds the model and shows the localised status, `MixerPanel`/`MainComponent` use `src/ui/SessionStatusText.h`; the only new key is `Concert_ChannelLockedStatus` (`During a concert take every channel records until Stop; stopping one channel would trim the others.` / «Во время концертной записи все каналы пишутся до Stop; остановить отдельный канал нельзя - это обрежет остальные.»). Open follow-up: `setRoutingModel` (matrix preset) is not blocked (REC cells audit only; add diff-guard if REC becomes functional). |

> **Incident that produced FR-CAP-25…27 (2026-12-08).** `--selftest-inputs` on a Mac with a live XR18
> enabled soft monitoring, the studio output fed the microphones and the PA howled. The rules above —
> monitoring is manual and headphones-only, a positive trim plus monitoring is refused, in = out is
> called out, self-tests are safe by default and the output is bounded — are the durable mitigation.
> The bound itself is the master-plugin limiter of FR-CAP-27 (**revised 2026-12-10**: the original
> device-callback clamp could not sit on the real output path and is withdrawn). Details:
> [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §3.6.

> **Concert-prep package — delivered (2026-12-19, merge `4f71621`).** Branch `feat/concert-prep`
> from `main` `76cbf02`: **`d390741`** (`feat(ui): concert Open, 0.1 dB faders and mono meter
> (concert-prep)`) + fix **`2caa5d0`** (`fix(studio): keep prepared Open session on device loss;
> wheel/save edge cases`), merged **`4f71621`** (`merge: concert-prep — concert session Open,
> 0.1 dB faders, mono input meters`; `--no-ff --signoff`). Review: `approve with comments` on
> `d390741` (Major `deviceLost` on an idle prepared session + 2 minors) → fix `2caa5d0` →
> **`approve` on `2caa5d0`**. Gate 2 on `2caa5d0`: Release **12/12** (`341.26 s`), ASan **12/12**
> (`390.72 s`) on the 105 box. Local: author fast-set `3/3`, unit **219 / 83 231**, integration
> `concert Open*,concert recording*` **8/172**, `check_ui_ascii.py src --i18n` OK, `add_test = 12`;
> reviewer integration `concert Open*` **4/4 (76 assertions)**. **FR-CAP-28** (Open),
> **FR-MX-9** (faders) and **FR-MET-1** (mono VU) are **delivered**; the three EN/RU keys
> (`Concert_OpenButton`, `Concert_OpenTip`, `Main_ConcertSessionOpened`) are in the catalogue.
> Open follow-ups (`EPIC9_GAPS.md` §5.4w) are not blockers. Dmg/install — **done by devops
> (2026-12-19)**: dmg `da877660…` (14 921 825 B), binary `1538df7d…`, installed — awaiting owner
> acceptance.

> **Retake + panel-collapse package — delivered (2026-12-19, merge `061a89e`).** Branch
> `feat/concert-retake-collapse` @ `be13c87` (from `main` `f616862`); review **`approve with
> comments` on `be13c87`** (no blockers) → **merged `061a89e`** (`merge: concert retake confirmation
> and collapsible Inputs/Tracks panel`, `--no-ff --signoff`). Gate 2 on `be13c87`: Release
> **12/12** (`350.12 s`), ASan **12/12** (`397.84 s`) on the 105 box. **Installed devops
> 2026-12-19:** dmg `134cceae…` (14 932 721 B, mtime 15:46:47 MSK), binary `4ce12769…` (30.7M,
> `--version` 0.1.3, quarantine removed, GUI not launched) — installed — awaiting owner
> acceptance; rollback `…20261219T124659Z/` (binary `1538df7d…`). **FR-CAP-29** (concert retake:
> confirm → rebuild the finalized concert session in the same folder, old clips/files overwritten,
> foreign files kept) and **FR-MX-10** (collapsible Inputs/Tracks panel, 30 px header,
> `ui.inputsCollapsed`) are **delivered**; new EN/RU keys `Concert_RetakeTitle`,
> `Concert_RetakeBody`, `Inputs_CollapseTip`, `Inputs_ExpandTip`. Local tests (author): fast-set
> 3/3, `check_ui_ascii.py src --i18n` OK, `add_test = 12`; unit `Inputs/Tracks bottom-panel height:
> expanded rules and collapsed header strip`, `ui text: concert retake and inputs collapse
> strings`; integration (targeted on 105) `concert retake*` 2 passed / 89 assertions,
> `Inputs/Tracks panel: manual collapse*` 1 passed / 13 assertions. Open follow-ups
> (`EPIC9_GAPS.md` §5.4x) are not blockers. **Dmg/install — DONE (devops, 2026-12-19):** dmg
> `134cceae…`, binary `4ce12769…`, installed — awaiting owner acceptance.

> **Incident 2026-12-19 (`concert-19-12-2026`) — recorder reliability hotfix, open.** A live
> concert recording (`concert-19-12-2026`, 13 channels, 19:00–22:19) exposed two recorder defects:
> (1) **preallocation growth accumulated an allocated tail past EOF** on macOS
> (`F_PREALLOCATE`/`F_PEOFPOSMODE` adds `grown` over the already reserved blocks) — ~170 GiB of
> tail for ~13 GB of data, disk down to 330–390 MiB free (operator workaround: `chmod 400` on
> `.take/*.wav` so `reserveFileSpace` could not re-open them; `finalize` released the tail at
> Stop — 172 GiB free); (2) **stopping 4 of 13 channels mid-take** made `finalize()` trim all
> channels to the shortest (`trimWavInPlace`), cutting 1:36:32 from the 9 active channels. The
> official session `concert-19-12-2026` is `status: completed`, 13 WAV × 1:42:15 (294 478 672
> frames); a rescue clone captured the 9 active channels up to Stop (572 349 264 frames =
> 3:18:43.94) and a **full 10-channel session** `~/concerts/concert-19-12-2026-full/` was built
> (3:18:43.94, `record.json` v3 `completed`, `--verify` ok true). Requirements **FR-CAP-30**
> (prealloc delta + tail release) and **FR-CAP-31** (stopped-channel guard) are **delivered**
> — merge `5bec73a` (`feat/recorder-hotfix`: `d1a2588` + fix `6de3bc3`; review `approve with
> comments` on `6de3bc3`; gate 2 on `6de3bc3`: Release 12/12 `352.61 s`, ASan 12/12 `401.86 s`);
> **dmg/install of the new build — DONE (devops, 2026-12-20):** dmg `76a148de…` (14 936 030 B),
> binary `f1a69853…` (32 225 024 B, `--version` 0.1.3), installed — awaiting owner acceptance;
> rollback `…20261220T185225Z/` = prior `061a89e`; facts — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4y / §4.2 п. 20,
> [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §7.16, plan —
> [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md) §2b.

### 3.11 Mixer — strips, metering and the master limiter (stage R4, planned)

> **Status (2026-12-10): partly delivered** (the heading keeps its historical anchor). In the tree:
> per-track **L/R stereo meters** (`a0e89e8`),
> the **master limiter as a real master plugin** with `LIM`/ceiling controls, GR read-out and render
> bypass (`b18653b`, `2e05e6c`, `cab5889`, `07d6bcf`), per-track gain staging (`87fbea5`, `d00d027`,
> `8fce810`) and stems selection with **export progress/cancel** (`8fab97a`, `b59c00c`). Open: the
> **master chain UI for user plugins** (FR-MX-5, R4-3 — `insertPlugin`/`PluginBrowser` are track-only),
> link-pair strips (FR-MX-4), region scope (FR-MX-7), the FR-LIM-3 indication items (a single text GR
> with a 0.5 s max-hold decay, no «active» lamp, no separate current/max-hold), the «heavily limited»
> warning (FR-LIM-4) and the limiter state in `notes.json` as FR-LIM-6 words it
> (it lives in the Edit state today). The rest of this section is the implementation contract
> of stage **R4** ([§9](#9-roadmap-epics-09), [`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md) §3
> «Стадия R4»). It does **not** replace the coarse requirements — FR-MM-4 / 5 / 7 / 8 / 12 are the
> *what*, §3.11.1–§3.11.3 are the *how*, numbered **FR-MX-1…8**, **FR-MET-1…5** and **FR-LIM-1…6**;
> performance is **NFR-MX-1…3** in [§4.10](#410-mixer-metering-and-mastering-accuracy-nfr-mx-nfr-mst--planned).
> No existing requirement is renumbered, and the delivered Epic 2/3 mixer (fader/pan/mute/solo,
> per-track plugin chain, peak/clip meters) stays as built — R4 changes the metering surface, adds the
> link-pair strip, the master chain, the limiter and the region scope, and freezes the strip semantics
> below.
>
> **P2-1d lane UI — delivered (merge `f52f156`, 2026-12-21; `feat/p2-1d-lane-ui` from `main`
> `689e42c`: `ef80e71` + fix `553e40c`; review `approve with comments` on `553e40c`; gate 2 on
> `553e40c`: Release 12/12 `370.91 s`, ASan 12/12 `427.92 s`).** The strips carry the `AUTO` badge (`Auto_Badge`, click opens the
> lane, tooltip `Auto_BadgeTip`) and the `WR` badge from 1b; narrow strips — fixed by `553e40c`
> (M2: `mixer_layout::layoutTrackFxRow` in `src/ui/MixerLayout.h` reserves `bypassMin 12 + fxMin 14
> + gaps`, `autoWidth = jmin(jlimit(24,34,width/3), width - reserve)`, `AUTO` is hidden/not
> clickable below 16 px, B/FX minimums kept on 38/46/50/60/70/100 — unit test, P3-2 regression
> closed); master strip gets its `AUTO` row above pan; the lane itself is
> described in §3.12. Details — `EPIC9_GAPS.md` §5.4z4.
>
> **P2-1b modes/write-on-move — delivered (merge `1fdc21e`, 2026-12-21; `feat/p2-1b-modes-write`
> from `main` `03f9712`: `110f773` + fix `5e77759`; review `approve with comments`; gate 2 on
> `5e77759`: Release 12/12 `371.60 s`, ASan 12/12 `421.95 s`).** The mixer fader/pan of a
> track and of the master goes through the automation write gesture when `playing && mode != read`
> (`touch`/`latch`/`write`), through the trim/offset gesture when `read` with a curve (track
> volume — the existing trim path; track pan / master volume/pan — the generalized
> `beginAutomationOffsetGesture`/`offsetAutomation`/`endAutomationOffsetGesture`), and through the
> static setter when not playing or `isRecording()` (+ `Auto_NotPlayingHint`); the strip shows the
> `WR` badge (`Auto_BadgeWrite`) while writing; stop during a drag closes the pass as success (no
> false `Auto_WriteFailed`); master mute/limiter/ceiling/send/trim/pan are untouched. Details —
> §3.12, `EPIC9_GAPS.md` §5.4z3. (Linked-pair write/offset and the pair strip — FR-MX-4 — remain
> open: 1d/later.)
>
> Requirement → contract map: FR-MM-5 ↔ FR-MX-4, FR-MM-7 ↔ FR-MET-1/2, FR-MM-8 ↔ FR-MX-5,
> FR-MM-4 ↔ FR-MX-7, FR-MM-12 ↔ FR-MX-8, FR-MM-2/NG9 ↔ FR-LIM-2.

#### 3.11.1 Channel strips (FR-MX-1…8)

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-MX-1 | **Level fader law (frozen).** Track, master and linked-pair level faders are **linear-in-dB over −40 dB … +6 dB**, unity (0 dB) at ≈ 0.87 of the travel, and the bottom of the travel is a **mute detent** (−∞ dB, not −40 dB). The dB read-out above the travel shows dB (or «−inf») and the same law drives drawing *and* dragging (`src/ui/FaderTaper.h`, `rrs::fader::level`) so a value round-trips through a repaint. The model clamp is deliberately wider (**−100 … +12 dB** in `Session::setTrackGainDb` / `setMasterGainDb`) and must never narrow the UI travel; R4 introduces **no second level-fader taper** (the record trim keeps its own S-curve, FR-CAP-25). | [hard] | planned (R4; law already delivered) |
| FR-MX-2 | **Pan law (frozen).** Pan is `−1.0` (hard L) … `0` (centre) … `+1.0` (hard R) on every track and on the master, applied by the engine's `VolumeAndPanPlugin::setPan`. The law is the engine default (`PanLawLinear`, `te::getDefaultPanLaw()`); R4 exposes **no law selector**. If a law is ever exposed, it becomes a session property recorded in the Edit *and* in the render report (FR-MST-6) — a silent global default is not acceptable. | [hard] | planned (R4; pan already delivered) |
| FR-MX-3 | **Mute / solo semantics.** Explicit mute is the track's own mute (`Track::setMute`); «muted by solo» (`isMuted(true)`) is **derived and never stored as a mute**, and the UI reads the explicit state (`isMuted(false)`). Solo is **additive** — several soloed tracks are all audible; **solo-isolate is not exposed** in v1; master solo stays **N/A** (the FR-MIX-1 note in [§3.3](#33-mixing-routing--plugins)). The strip control and the lane control are **one state**, not two. A mute never stops the transport and never silences a running take's recorded file. | [hard] | planned (R4; semantics already delivered) |
| FR-MX-4 | **Linked-pair strip** (contract for FR-MM-5 / FR-CM-6). A linked pair is **one strip**: one fader, one pan, one mute, one solo and **two meters** (one per member), with the members expandable for inspection. Pairs can be created and broken; membership persists in `<cm-project>/studio/notes.json`. A pair fader move applies **gain once** (not once per member), a pair gesture is **one undo transaction**, and a pair has **one automation curve set** (FR-AUT-1), not two independent curves. | [hard] | **partial — delivered (2026-12-27, merge `8b836d4`):** one pair volume curve and one pair pan curve are read/edited via the pair API (pair lane, FR-AUT-1); a pair member's fader/pan/fader wheel in Read+play trims the pair curve via `beginPairAutomationOffsetGesture`/`offsetPairAutomation`/`endPairAutomationOffsetGesture` (one undo `Offset pair volume|pan automation`, one save, no error; without a curve the static path stays; refusals recording/rendering/open pass/no group/no curve — `EPIC9_GAPS.md` §5.4z12). **Open:** pair write-on-move/mode (forbidden for a member, P2-1b), single pair strip with create/break + pair meters. Pair offset fallback closed in 0.1.9 (merge `d12f43c`, §5.4z15): the fallback branch compares against each member's current curve (expanded pan), writes only when different and clears `bypass=false` on the matched member; gesture begin reads `getPairAutomation` once. |
| FR-MX-5 | **Master plugin chain in the UI** (contract for FR-MM-8). Insert / reorder / open / remove / bypass plugins on the **master bus**, with the target «Master» distinct from a track target (today `Session::insertPlugin` accepts a `trackIndex` only and `PluginBrowser` targets tracks). Plugin state round-trips with the project and the chain is included in the offline render (`useMasterPlugins = true` already). The engine's `LevelMeterPlugin` on the master chain is a **system insert**: inserted once, kept at the end, not listed as a user insert, and never removed or reordered by the chain UI (FR-MET-4). | [hard] | planned (R4) |
| FR-MX-6 | **«Mute in monitor» ≠ «mute in the mix».** A control that silences a track **for monitoring only** (the record-monitor path — `monitorGateEnabled`, FR-CAP-24) is separate, labelled as monitoring, and **never** persisted into the mix state; conversely a **mix mute never gates the record monitor** and never changes a recorded take. R4 must not implement a monitor-only mute by reusing the mix mute (the existing `monitorGateEnabled` is the precedent: a monitoring-path parameter, not a mix parameter). | [hard] | planned (R4) |
| FR-MX-7 | **Region as scope** (contract for FR-MM-4, closes the UI half of FR-CM-2). The active region can be **focused** (the rest dimmed), **soloed by region**, navigated to (next/prev marker) and **zoomed to** (`TimelineViewState::zoomToRange` already exists; R4 wires the action). Focus and region-solo are **transient view state**: they are never persisted as mutes, never mute clips, and leaving the region restores the mix exactly. Metering and the A/B reference (FR-AB-2) evaluate over the region. | [hard] | planned (R4) |
| FR-MX-8 | **Export scope + progress + cancel** (contract for FR-MM-12). Export covers the full session, the active region, or **only the selected tracks** (`Renderer::Parameters::tracksToDo`), through the one render path (`WavExport`). The UI shows progress from `Handle::getProgress()` and a working **Cancel** (`Handle::cancel()`); a cancelled or failed render leaves **no partial file** and no `.part` in `<cm-project>/studio/Renders/` (render to a temp name, then rename). | [hard] | planned (R4) |
| FR-MX-9 | **Fader gesture resolution — wheel and fine drag at 0.1 dB.** Pure `src/ui/FaderDragMath.h` (`stepDb = 0.1`, `dragDbPerPixel = 0.1`, `smoothWheelScale = 8`, `WheelAccumulator`, `applyWheelDb`, `applyDragDb`, `clampAndQuantize`): one notched wheel event = **one 0.1 dB step** on every platform; a smooth (trackpad) delta is scaled (×8) and accumulated, never losing sub-step motion; relative drag = `anchorDb + deltaPixels × 0.1 dB/px`, quantized to 0.1 dB and clamped; the mute detent (`−inf`) survives (wheel up from mute lands on the bottom of the travel + one step, wheel down keeps mute). Mixer: `MixerPanel::mouseWheelMove` over a fader/trim (`track gain`, `master gain`, `record trim`) — one **debounced save** per wheel burst (400 ms), drag saves once on mouse-up, jump-to-click kept; when playing with a track volume curve the wheel goes through `offsetTrackVolumeAutomation` (gesture). Inputs/Tracks: `WheelSlider` over the horizontal `volume` slider — 0.1 dB wheel step via the same accumulator, finer relative drag (`setSliderSnapsToMousePosition(false)`, `setMouseDragSensitivity(1000)`, value quantized to 0.1 dB) and a debounced save per wheel burst. The fader law (FR-MX-1), ranges and the trim S-curve (FR-CAP-25) are unchanged; the dialog's `makeup` trim is **not** changed (0.5 dB step, no wheel) — known limitation. | [hard] | **delivered (2026-12-19)** — merge `4f71621` (`d390741` + fix `2caa5d0`, `approve` on `2caa5d0`; gate 2 on `2caa5d0`: Release 12/12 `341.26 s` + ASan 12/12 `390.72 s`; local unit `219 / 83 231`, integration `concert Open*,concert recording*` `8/172`; reviewer `concert Open*` `4/4 (76)`); open follow-ups (`EPIC9_GAPS.md` §5.4w) |
| FR-MX-10 | **Collapsible Inputs/Tracks panel (manual collapse, persisted).** The Inputs/Tracks panel header carries a chevron button (`InputsTracksPanel::CollapseButton`, tooltip `Inputs_CollapseTip` — `Collapse the Inputs/Tracks panel` / `Свернуть панель входов/треков`; collapsed state tooltip `Inputs_ExpandTip` — `Expand the Inputs/Tracks panel` / `Развернуть панель входов/треков`). Collapsed shows only the compact header strip (**30 px** — `inputpanel::collapsedPanelHeight`; pure rule `inputpanel::inputsPanelHeight(collapsed, preferredHeight, bottomHeight, concert)` in `src/studio/InputTrackLayout.h`): the controls and both lists are hidden, the 20 Hz timer skips row updates (header only), and the arrangement gets the bottom-panel area back. Expanded keeps the old rules: concert `min(preferred, max(80, bottom/2))`, studio `min(preferred, max(80, bottom − 120))` (the arrangement's 120 px floor); a collapsed panel reserves the 30 px header with no extra 8 px reservation. Works both in a concert session and in studio mode (whenever Inputs/Tracks is shown, via the `Mixer | Inputs` tabs). The choice persists as the app setting `ui.inputsCollapsed` (`PropertiesFile`, default `false`, applied in `MainComponent` layout; not in the project/Edit) and fires `onCollapsedChanged` → relayout + persist. | [hard] | **delivered (2026-12-19)** — merge `061a89e` (`be13c87`; review `approve with comments`, no blockers; gate 2 on `be13c87`: Release 12/12 `350.12 s` + ASan 12/12 `397.84 s`); local fast-set 3/3, `check_ui_ascii --i18n` OK, `add_test = 12`, integration `Inputs/Tracks panel: manual collapse*` `1/13`; open follow-ups (`EPIC9_GAPS.md` §5.4x); dmg/install — DONE (devops, 2026-12-19): dmg `134cceae…`, binary `4ce12769…`, installed — awaiting owner acceptance; rollback `…20261219T124659Z/` (binary `1538df7d…`) |

> **Scheduling note (documentation drift).** FR-MM-15 (curated free-plugin set + install/scan guide) is
> scheduled in **stage R5** by the stage table in [§9](#9-roadmap-epics-09), while
> [`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md) still carries it as task **R4-6**. The requirement
> is unchanged; the plan task has to be re-pointed to R5 ([`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4).

#### 3.11.2 Metering (FR-MET-1…5)

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-MET-1 | **Per-track and master stereo meters (L/R).** A **stereo** track draws **two bars** (L and R) with independent peak hold and **per-channel** clip indication; a **mono** track draws one bar; the master draws L/R. Today every surface collapses the reading to a single `max(L,R)` bar even though the engine already returns both channels (`Session::MeterReading::peakDb[2]`, `setNumChannelsUsed(2)`). R4 is a **reading/drawing contract**, not a metering rewrite: FR-MM-7. **Implementation defect (recorded 2026-12-19; fixed in concert-prep):** `MixerPanel::drawMeter` draws **two columns (L/R) for every strip**, and for a mono input `mixer_meter::readStrip` duplicates the single reading into `peakDb[1] = peakDb[0]`; a mono input track (`InputLayout::Mono`) and a concert session's mono channels must draw **one bar across the full meter width**, while stereo/multi tracks and the master draw two. `CompactMeters` (mono → one bar) and `InputsTracksPanel` (one bar per row) already conform; the fix is `MixerMeterModel::meterIsMono` (`src/ui/MixerMeterModel.h`): a mono input/concert strip (input strip with `InputLayout::Mono`, or `Auto`/`MultiChannel` resolving to ≤ 1 channel) paints **one** full-width column, stereo/multi and the master stay L/R — **fixed in concert-prep, delivered** (merge `4f71621`: `d390741` + fix `2caa5d0`, gate 2 on `2caa5d0` 12/12); tracked in [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4w and [`PLAN_STUDIO_LEVEL.md`](PLAN_STUDIO_LEVEL.md) §4.5. | [hard] | planned (R4) — **fix delivered (2026-12-19, merge `4f71621`, `2caa5d0`)** |
| FR-MET-2 | **One source of truth.** Exactly **one** consumer reads the engine's read-and-clear meter per frame. Track meters: the 30 Hz pump (`MainComponent::pumpMeters` → `Session::readTrackMeter(i)`). Master: **`Session::timerCallback`** (the session's own always-on 10 Hz tick → `Session::readMasterMeter()`), so the master bus meter can never depend on a GUI component being visible or on its timer running; a failed master-client attach is retried on that tick. Both store the **full stereo reading** in `rrs::MeterCache`; the mixer strips, the lane mini-meters, the compact top meters and the right-hand **`IN`/`MASTER`** panel (`MeterPanel`) **peek** it without clearing. Consequences that are part of the requirement: a collapsed/hidden mixer never freezes a meter; metering works while nothing is visible; two surfaces can never show different values for the same bus in the same frame. | [hard] | delivered (pump/cache + stereo drawing), master publisher moved off the UI tick |
| FR-MET-3 | **Refresh and ballistics.** Meter refresh is **20–30 Hz** (today 30 Hz), falling at a fixed dB/s independent of the frame rate (`MeterBallistics`), with peak hold and a clip hold of ~2 s. The tick performs **no allocation** per frame and never touches the audio thread (NFR-MX-2, NFR-P-5). | [hard] | planned (R4) |
| FR-MET-4 | **The master meter is a pinned insert.** The master reading comes from the engine `LevelMeterPlugin` on the master chain — reused if the project already has one, otherwise inserted **once** — and the chain UI keeps it **last** (FR-MX-5). Removing it (or reordering a user plugin past it) would silently change what «master level» means, so it is not a user-removable insert. | [hard] | planned (R4; insert logic delivered) |
| FR-MET-5 | **Input metering is not regressed.** The `IN` side of the panel stays the **raw per-channel** subsystem (up to 32 slots, FR-CAP-17/23) and is **not** reduced to an L/R pair or to a single bar — the Epic 8 phase 3 wording «active channels, in L/R pairs» is **superseded for the input/record view** by the per-channel record meters that R2 delivered; the L/R pairing applies to track/master buses, not inputs. The panel's `IN`↔`MASTER` switch keeps its documented rule (`MeterPanelSource::decide` — recording/monitoring ⇒ IN, playback ⇒ MASTER, idle ⇒ the quiet bus, never hidden), and it must never show a stale bus after the transport stops. | [hard] | planned (R4) |

#### 3.11.3 Master limiter (FR-LIM-1…6)

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-LIM-1 | **Master limiter with a user ceiling, in the master plugin.** The monitored mix path has a master **plugin** limiter whose ceiling is **−1.0 dBFS** by default (sample peak, library limiter — FR-LIM-2), adjustable per session over **0.0 … −6.0 dBFS** and persisted (FR-LIM-6). Its job is to keep the monitored mix under the ceiling — not to raise loudness. It is **on by default** and can be bypassed for comparison, with the state visible on the master strip. *True-peak measurement and the −1.0 dBTP mastering ceiling are the render stage's job (R6, FR-MST-2), not this monitor limiter.* | [hard] | planned (R4) |
| FR-LIM-2 | **No bespoke DSP — library components only** (qualifies NG9, does not weaken it). Permitted implementations are the **engine's** limiter (a `te` plugin / its gain-reduction parameter) or **`juce::dsp::Limiter`** from the pinned JUCE — both are existing dependencies, so `NOTICE` / `DEPENDENCIES.md` do not change. A limiter algorithm written in this repository (own look-ahead buffer, own envelope/oversampling maths) is **forbidden**; the same rule as FR-MM-2 for EQ/compressor/reverb. | [hard] | planned (R4) |
| FR-LIM-3 | **Gain-reduction indication.** The master strip shows the **current GR in dB**, a **max-hold** value and an «active» lamp; the number is readable at a glance and never claims 0 dB while the signal is being attenuated. The GR meter is a message-thread read of an atomic, never a UI-thread lock on the audio path. | [hard] | planned (R4) |
| FR-LIM-4 | **Overload behaviour — on = ceiling, off = 0 dBFS hard limit.** With the limiter **on**, the limited output stays at or below the user ceiling within the measurement tolerance of NFR-MST-1 — **no clipping past it and no silent ceiling drift**. With the limiter **off**, the output is **not unprotected**: an always-active hard limit at **0 dBFS** keeps the signal inside full scale, so overload is audible (and visible on the meters) but cannot exceed 0 dBFS. Sustained heavy limiting (**GR > 6 dB for more than 2 s**) raises a visible «heavily limited — turn the mix down» warning instead of quietly squashing the master; the engineer sees the condition before the render. Turning the limiter off is an explicit action, never automatic, and it changes the ceiling (ceiling → 0 dBFS), not the presence of protection. | [hard] | planned (R4) |
| FR-LIM-5 | **The protection never enters an offline render and never sets the delivered level.** The limiter / 0 dBFS hard limit is a **master-plugin component of the monitoring mix path**: every offline render — full session, region and stems (`WavExport`/`StemsExport`) — runs with the **master limiter bypassed**, so neither an aggressive ceiling nor an «off» state can change a delivered file, and the delivered loudness is set by the mastering render stage alone (FR-MST-2). The former «unconditional −1 dBFS device-callback clamp» (FR-CAP-27, pre-2026-12-10) is **withdrawn** and must not be reintroduced as a third, hidden gain stage: exactly one protection exists, in the master plugin. | [hard] | **delivered (2026-12-15)** — bypassed in every offline render; verified by tests `limiter is bypassed during offline render (identical stem masters)` and `stems export: selected tracks only, monitor limiter not in the render`; the mastering ceiling is the engine's true-peak hold-back (FR-MST-2), not the monitor limiter (EPIC9_GAPS §5.4k). **Note (2026-12-21, in branch `feat/p2-1a-automation-core`, not delivered):** master **mute** is mix state and zeroes the master bus in monitoring **and** offline render through the master-chain `MonitorLimiterPlugin` (`rrsMasterMuted`), before the render bypass; without mute the limiter stays bypassed in every offline render (FR-LIM-5 unchanged). |
| FR-LIM-6 | **State and persistence.** Enabled/disabled and the ceiling (0.0 … −6.0 dBFS) live in `<cm-project>/studio/notes.json` (studio state that is not audio-graph state), default **on / −1.0 dBFS**, and are restored on open; the **off-state 0 dBFS hard limit is a fixed invariant, not configurable state**. They are **not** written into `record.json`, the recording root or the concert-master project (FR-CM-3). | [hard] | planned (R4) |

#### 3.11.4 Performance

The mixer's own envelope — 18 strips of a concert session at 48 kHz with L/R meters, the master
chain and the limiter, with no xrun and no UI stall — is **NFR-MX-1…3** in
[§4.10](#410-mixer-metering-and-mastering-accuracy-nfr-mx-nfr-mst--planned). It is measured on the
synthetic 18-channel fixture, not on the 4-channel real session ([§4.8](#48-mixing--mastering-responsiveness-sla)).

### 3.12 Automation — fader and pan (stage R5, planned)

> **Status: partially implemented — P2-1a automation core is delivered** (merge `f95bbd2`;
> branch `feat/p2-1a-automation-core` from `main` `2c21da3`: `8e5cad0` core + fix `b8fd611`; delta
> review **`approve with comments`** on `b8fd611`, no blockers/majors — minor follow-ups; gate 2 on
> `b8fd611`: Release 12/12 `361.49 s`, ASan 12/12 `413.34 s`; local unit 230 / 84 016, integration
> `automation:*` 10/10 (422), Mac fast-set 3/3, `--i18n` OK, `add_test = 12`). **P2-1c recipe v4
> is delivered** (merge `08f37c4`; branch `feat/p2-1c-recipe-v4` from `main` `f7e73a7`:
> `85f0e63`; review `approve with comments`, no blockers/majors; gate 2 on `85f0e63`: Release
> 12/12 `363.30 s`, ASan 12/12 `415.24 s`: unit 231 / 84 201, `mix recipe v4:*` 2/2 (196),
> `automation:*` 12/12 (472), Mac fast-set 3/3, `--i18n` OK, `add_test = 12`). **P2-1b
> modes/write-on-move is delivered** (merge `1fdc21e`; `feat/p2-1b-modes-write` from
> `main` `03f9712`; delta review `approve with comments` on `5e77759`, M1/M2 closed; gate 2 on
> `5e77759`: Release 12/12 `371.60 s`, ASan 12/12 `421.95 s`; unit 233 / 84 450, `automation:*`
> 20/20 (737), regression 47/47 (2 454)/13/13 (553), Mac fast-set 3/3, `--i18n` OK, `add_test =
> 12`). **P2-1d lane UI is delivered** (merge `f52f156`; `feat/p2-1d-lane-ui` from `main`
> `689e42c`: `ef80e71` + fix `553e40c`; review `approve with comments` on `553e40c`; gate 2 on
> `553e40c`: Release 12/12 `370.91 s`, ASan 12/12 `427.92 s`; unit 241 / 183 835, integration
> `automation:*` 24/24 (1006), regression 75/75 (2 702), Mac fast-set 3/3, `--i18n` OK,
> `add_test = 12`). **P2-2a plugin parameter automation core is delivered** (merge `a666dee`;
> `feat/p2-2a-plugin-automation-core` from `main` `becd934`: `0ee88b9` + test fixes
> `dcb3063`/`2b07f75`; review `approve with comments` on `0ee88b9`; gate 2 on `2b07f75`: Release
> 12/12 `375.97 s`, ASan 12/12 `434.23 s`; unit 243 / 183 904, `automation:*` 29/29 (1 450),
> regression 100/100 (4 846); ASan on `0ee88b9`/`dcb3063` failed on a test UAF — not production
> code). What is delivered:
> track **volume** and **pan**, **master** volume and pan, and **linked-pair** curves (one curve per
> pair: volume is the same dB curve on every member, pan is a shift/balance expanded per member);
> the generic Session API (`setTrackAutomation` / `clearTrackAutomation` /
> `offsetTrackAutomation` / `getTrackAutomation`, `setMasterAutomation` / `clear` / `offset` /
> `getMasterAutomation`, `setPairAutomation` / `clear` / `offset` / `getPairAutomation`) and the
> legacy track-volume wrappers; one converter `src/studio/AutomationMap.h`; **master mute wins**
> over a master-volume curve (the master-chain mute node zeroes the bus in monitoring and offline
> render); orphan-curve scan on open (warning, never fatal); static setters keep a live curve
> untouched; undo/redo stack fix; **plugin-parameter automation core (FR-AUT-8 phase 2) —
> delivered `a666dee`**: effects on tracks/bus/master via `PluginParameterTarget` +
> `PluginParameterMap.h`, curves normalized 0..1, static guards, render ≥ 1 dB RMS; clip plugins and
> instruments are out of v1. **P2-2c recipe v5 (`pluginAutomation[]`) — delivered `56ca1ba`**
> (`985aac9` + fix `1fdba0d`; review `approve with comments` on `985aac9` → delta `approve with
> comments` on `1fdba0d`; gate 2 on `1fdba0d` Release 12/12 `381.80 s` + ASan 12/12 `438.99 s`;
> unit 244 / 184 132, `mix recipe v5:*` 5/5 (368), `automation:*` 29/29 (1 451)): `scope`
> track/bus/master, builtin/external identity, 10 000 points / 1000 entries, minimal writer
> (v1–v4 byte-identical), capture, apply phase 1 + deferred planned-external `paramId` check,
> keep-set, scenes v5, `--apply-mix`/`MixFileModel` v1..v5. **P2-2b plugin parameter
> write-on-move — delivered `8ea56b9`** (branch `feat/p2-2b-plugin-write` from `main` `374a057`:
> `c355aee`; review `approve with comments` on `c355aee`; gate 2 on `c355aee` Release 12/12
> `385.04 s` + ASan 12/12 `444.56 s`; unit 244 / 184 132, `automation:*` 33/33 (1 741)): `Session`
> plugin write API (`begin/update/endPluginAutomationWrite`, `isPluginParameterAutomationRecording`,
> `getPluginParameterAutomationValue`), pass = one undo `Automation pass` + one save, empty pass no
> undo/save, `persist=false` no write, track plugin shares `Track::automationMode`, master plugin
> write refused (`Master plugin parameters do not support write-on-move.`), touch/write punch-out,
> latch to stop, play-start punch-in, refusals (master/clip/instrument/protected/inactive/missing/
> no param, second target, volume/pan↔plugin, mutation API during a pass), linked-pair member
> plugin write allowed. **P2-2d plugin parameter UI — delivered `4735bd4`** (branch
> `feat/p2-2d-plugin-ui` from `main` `e5ec6f4`: `added2b` + `a727faf` + `e9cd17a` + `e9184eb`;
> review round 1 `changes requested` on `a727faf` (B1, M1 54 px, minors) → fix `e9cd17a` →
> delta `approve with comments` → test fix `e9184eb`; gate 2 on `e9184eb` Release 12/12
> `387.21 s` + ASan 12/12 `448.98 s`; unit 245 / 185 437, `automation:*` 37/37 (2 032),
> `fx panel*` 2/2 (174), `automation fx picker:*` 1/1 (41)): FX chip `FX ▾` + popover, plugin
> lane (normalised 0..1, 2-line gutter, readout cache), master plugin read/points only
> (mode disabled + `Auto_MasterPluginNoWrite`, no `WR`), builtin `ParamRow` `AUTO`/`WR` +
> write-on-move drag (B1 refusal never falls into static), external `Editor`/`Automation`
> view with preserved editor + 28 px rows, mixer `AUTO` min 24 px / hidden < 54 px, 10 new
> keys #40–#49 (49 `Auto_*` total). **P2-2a–2d delivered, 2e — docs package. P2-1e verification
> delivered (2026-12-24, merge `fdf16e6`: `e9672f3` + fix `2c9a180`; review `approve with
> comments`; ASan gate on `2c9a180` 12/12 `521.51 s`; `automation:*` 42/42 (2 273), unit 271 /
> 193 303; five new render/reopen/relocation/orphan/mute/solo tests).** Still open:
> manual acceptance of P2 on the installed `f52f156` (owner-pending) and install of a new build
> (P2-2 is not in `f52f156`). Contract of stage
> **R5** ([`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md) §3 «Стадия R5»), implementing the
> fader/pan slice of **FR-MM-6**. The engine API is present upstream in the pinned Tracktion
> Engine (`AutomatableParameter`, `AutomationCurve` — one curve per parameter, obtained through
> `AutomatableParameter::getCurve()`; `AutomationCurveList::addCurve` is for clip modifiers and is
> **not** the mechanism here — correction 2026-12-21; `AutomationRecordManager`,
> `AutomationMode`). Numbered **FR-AUT-1…8**; no existing requirement is renumbered.

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-AUT-1 | **Scope.** Automation exists for exactly two parameters: **volume** and **pan**, on every track and on the **master**. A **linked pair** (FR-MX-4) has **one** curve set applied once to both members — never two curves that can drift apart. No other parameter is automatable in this release (FR-AUT-8). | [hard] | **partial — delivered (2026-12-21)** — merge `f95bbd2` (`feat/p2-1a-automation-core`: `8e5cad0` + fix `b8fd611`; delta review `approve with comments` on `b8fd611`; gate 2 on `b8fd611`: Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`; local unit 230 / 84 016, integration `automation:*` 10/10 (422), Mac fast-set 3/3, `--i18n` OK, `add_test = 12`; install of a new build — dmg/install DONE (devops, 2026-12-21): build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI not launched — installed — awaiting owner acceptance):** volume and pan curves on a track, master volume and pan (parameters `Edit::getMasterSliderPosParameter()` / `getMasterPanParameter()`), linked pair via `setPairAutomation` / `clearPairAutomation` / `offsetPairAutomation` / `getPairAutomation` (volume — one dB curve on every member; pan — shift/balance `clamp(base_i + shift)`, base −1 first member / +1 the rest / 0 single, collapse reads a non-saturated member, lead `LinkedTrackGroup::leadTrackIndex`); the generic track API refuses a pair member (`Track belongs to a linked pair; use the pair automation API.`); legacy `*TrackVolumeAutomation` wrappers stay for compatibility (the per-member recipe conflict is closed by recipe v4, P2-1c). Modes/write-on-move/lane remain open (FR-AUT-3/4/6). Earlier: track volume only (2026-12-15). **P2-1c recipe v4 — delivered (merge `08f37c4`, `85f0e63`; review `approve with comments`; gate 2 on `85f0e63` 12/12):** `panAutomation[]`, `masterAutomation`, `pairAutomation[]` by `pairId`; capture writes a pair's curves once; `panAutomation[]` of a pair member is an error, member `automation[]` + pair `volume` is a conflict — §3.9/§3.12. |
| FR-AUT-2 | **Model = the engine's.** Curves are the engine's `AutomationCurve`s on the parameter's `AutomatableParameter` (points of `{time, value, curve}`), obtained through `AutomatableParameter::getCurve()` — **one curve per parameter** (**correction 2026-12-21**: the earlier wording named `AutomationCurveList::addCurve`, which is the clip-modifier list, not this model); the studio does not keep a parallel automation model. One **single converter** maps parameter units (pan `−1…+1`, gain dB) to the value the curve stores, with unit tests at the extremes (FR-MX-2). | [hard] | **delivered (2026-12-21)** — merge `f95bbd2` (`feat/p2-1a-automation-core`: `8e5cad0` + fix `b8fd611`; delta review `approve with comments` on `b8fd611`; gate 2 on `b8fd611`: Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`; local unit 230 / 84 016, integration `automation:*` 10/10 (422), Mac fast-set 3/3, `--i18n` OK, `add_test = 12`; install of a new build — dmg/install DONE (devops, 2026-12-21): build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI not launched — installed — awaiting owner acceptance):** one converter `src/studio/AutomationMap.h` — `decibelsToFaderPosition` / `faderPositionToDecibels` (bit-exact with `AudioUtilities`, `volScaleFactor = 20`), `valueToCurveValue` / `curveValueToValue`, `valueToNormalised` / `normalisedToValue` (pan −1..+1 ↔ 0..1; volume fader position), `clampValue` / `clampCurve`, `validatePoints`, `pairPanBase` / `expandPairPan` / `collapsePairPan`; unit tests at extremes and round-trips. No `AutomationCurveList::addCurve` surface (correction). **P2-1c recipe v4 — delivered (merge `08f37c4`, `85f0e63`; review `approve with comments`; gate 2 on `85f0e63` 12/12):** `MixRecipe` v4 (`panAutomation[]`, `masterAutomation`, `pairAutomation[]`) uses the same converter/validation (pan −1..+1, dB −60..+12; duplicates rejected; v4 fields rejected in `<4`) — §3.9. |
| FR-AUT-3 | **Modes.** Per **target** (**decision 2026-12-21** — the engine stores the mode on the track, `Track::automationMode`, persisted in the Edit: a track's volume and pan share one mode; the master has its own on the master track; a pair has its own; the earlier «per parameter» wording is superseded): **read**, **touch**, **latch**, **write**, i.e. the engine's `AutomationMode`; default **read**. Mode changes are session state and are persisted with the Edit. `read` never writes while playing back; `touch` punches out at gesture end; `latch` punches out at transport stop; `write` starts at play start and punches out at gesture end. Changing a mode never destroys recorded points. | [hard] | **delivered (2026-12-21)** — merge `1fdc21e` (`feat/p2-1b-modes-write`: `110f773` + fix `5e77759`; review `approve with comments` on `5e77759`; gate 2 on `5e77759` Release 12/12 `371.60 s` + ASan 12/12 `421.95 s`; install of a new build — dmg/install DONE (devops, 2026-12-21): build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI not launched — installed — awaiting owner acceptance): `src/studio/AutomationModes.h` (pure; `Mode{read,touch,latch,write}` 1:1 `te::AutomationMode`, `modeName`/`modeFromString`, `writesOnValueChange(playing, mode, isRecording)`), `AutomationScope{track,master}`, Session API `getAutomationMode(track)`/`setAutomationMode`, `get/setMasterAutomationMode`, `isAutomationRecording(...)`, `getAutomationValue(...)`, `isAutomationWriteActive()`; default `read`; persisted in the Edit (`Track::automationMode` / `getMasterTrack()->automationMode`), `persist=false`, equal value no-op, one undo `Automation mode`; changing the mode never destroys points; change refused during a pass; on open `setReadingAutomation(true)` + `setWritingAutomation(true)` (a foreign Edit with `automationRead=false` does not disable reading). Pair-level mode and pair strip — FR-MX-4, 1d/later. **P2-2b — delivered (merge `8ea56b9`, 2026-12-22; `feat/p2-2b-plugin-write` from `main` `374a057`: `c355aee`; review `approve with comments` on `c355aee`; gate 2 on `c355aee` Release 12/12 `385.04 s` + ASan 12/12 `444.56 s`):** a track plugin shares `Track::automationMode` with volume/pan; `read` / not-playing / `isRecording` / `isRendering` refused; mode change keeps points; the master plugin write is refused (`Master plugin parameters do not support write-on-move.`). |
| FR-AUT-4 | **Write-on-move.** Moving a fader/pan while the transport rolls in a writing mode records points through `AutomationRecordManager`; the audio callback only publishes the parameter value (no allocation, no lock, no I/O — NFR-P-5), and points are committed on the message thread in batches. A **pass** (press → release / stop) is **one undo transaction**, never one per point. | [hard] | **delivered (2026-12-21)** — merge `1fdc21e` (`feat/p2-1b-modes-write`: `110f773` + fix `5e77759`; review `approve with comments` on `5e77759`; gate 2 on `5e77759` Release 12/12 `371.60 s` + ASan 12/12 `421.95 s`; install of a new build — dmg/install DONE (devops, 2026-12-21): build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI not launched — installed — awaiting owner acceptance): `beginAutomationWrite(scope, track, param, error, persist=true)` / `updateAutomationWrite` / `endAutomationWrite`; one pass = one undo transaction `Automation pass`, one save at the end when `persist=true` and actual actions happened (`dirty` = `um.getNumActionsInCurrentTransaction() > 0`), an empty pass leaves no undo/save; writing goes through the engine (`AutomatableParameter::parameterChangeGestureBegin/End` + `setParameter`, commit/flush 10 Hz; `AutomationRecordManager::setParameter` does not exist in Tracktion 3.5 — fact). Punch-out: `touch`/`write` at gesture end, `latch` until transport stop (pass closed in `stop()`/`pause()` and the 10 Hz timer); `write→latch` for a track is done by the engine, for the master mirrored by Session only when the master actually wrote (`masterPunchedIn`), otherwise the mode stays and the empty pass is not dirty. undo/redo/close/createOrOpenEdit reset the pass; calls outside a pass / after stop are safe; `restoreTransportAfterOfflineRender` opens the pass before `transport.play` (guard moved into `Session::play()`); while `isRecording()` (concert/studio take) the write API is refused and `writingAutomation` is suspended/restored; after a pass `refreshAutomationAfterUndoRedo`. Pair member write/offset refused (`Track belongs to a linked pair; use the pair automation API.`), legacy `offsetTrackVolumeAutomation` untouched; mixer fader/pan (drag + wheel debounce 400 ms) uses write gesture in `playing && mode != read`, trim/offset gesture in `read` + curve (track volume — old trim path; track pan/master volume/pan — generalized `beginAutomationOffsetGesture`/`offsetAutomation`/`endAutomationOffsetGesture`, one undo `Offset <scope> <param> automation`, one save per drag; legacy `begin/endTrackVolumeAutomationGesture` wrappers), static setter otherwise (+ `Auto_NotPlayingHint`); WR badge `Auto_BadgeWrite`; stop during a drag = already closed pass, success (no false `Auto_WriteFailed`). Open follow-ups (review, not blockers): pair write/offset + pair strip (FR-MX-4, 1d/later); offset gesture pan/master is relative from the press point (no jump-to-click; track volume keeps the old jump-trim); playback bypassing `Session::play()` can start Write punch-in outside a pass (documented in `Session.h`); GUI WR/live pass area and pair-mode/strip auto-tests — 1d; `performSingleAutomationWrite` double toast on stop; stale comment; conditional offline test; `!edit->isRendering()` guard in the finish timer; M1/M2 nits (`punchesOutOnGestureEnd`/`modeAfterGesturePunchOut` test-only; double-click in write mode handles the result). **P2-2b — delivered (merge `8ea56b9`, 2026-12-22; branch `feat/p2-2b-plugin-write` from `main` `374a057`: `c355aee`; review `approve with comments` on `c355aee`; gate 2 on `c355aee` Release 12/12 `385.04 s` + ASan 12/12 `444.56 s`):** plugin write-on-move API `beginPluginAutomationWrite(target, error, persist=true)` / `updatePluginAutomationWrite(target, normalisedValue, error)` / `endPluginAutomationWrite(target, error)`, `isPluginParameterAutomationRecording(target)`, `getPluginParameterAutomationValue(target)` (normalised 0..1); one pass = one undo transaction `Automation pass`, one save, empty pass (the engine wrote nothing) no undo/save, `persist=false` no write; writing through the engine (`parameterChangeGestureBegin/End` + `setParameter(pluginparam::normalisedToNative(valueRange, v), sendNotification)`, 10 Hz flush); NaN/±Inf and outside 0..1 refused with an EN error (no clamp); track plugin shares `Track::automationMode` with volume/pan, `read` / not-playing / `isRecording` / `isRendering` refused, mode change keeps points, **master plugin write refused** (`Master plugin parameters do not support write-on-move.`); touch/write punch-out at gesture end (`write→latch` by the engine), latch until stop, plugin-carrying play-start punch-in in `beginAutomationPassForPlayStart`, offline-render resume, `!edit->isRendering()` in the finish timer and the begin/update guards; refusals: master / clip (`clipIndex >= 0`) / instrument / protected / inactive / missing / no param, a second target while a pass is open, volume/pan↔plugin pass mutual exclusion, mutation API (`set/clearPluginParameterAutomation`, point CRUD) during an open pass; linked-pair member plugin write allowed (the pair API covers only volume/pan; separate test), volume/pan pair refusal kept. 4 new integration cases (33 `automation:*` total; old tests unchanged — 0 deleted lines). |
| FR-AUT-5 | **Undo/redo.** Writing a pass, adding a point, moving a point and deleting a point are each **one** `UndoManager` transaction; undo restores the previous curve state for the affected parameter only. A written pass is removable as a whole. | [hard] | **delivered (2026-12-21)** — merge `f95bbd2` (`feat/p2-1a-automation-core`: `8e5cad0` + fix `b8fd611`; delta review `approve with comments` on `b8fd611`; gate 2 on `b8fd611`: Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`; local unit 230 / 84 016, integration `automation:*` 10/10 (422), Mac fast-set 3/3, `--i18n` OK, `add_test = 12`; install of a new build — dmg/install DONE (devops, 2026-12-21): build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI not launched — installed — awaiting owner acceptance) — **partial:** every `set`/`clear`/`offset` on track volume/pan, master volume/pan and pair is one undo transaction (`Track pan automation`, `Clear track pan automation`, `Offset track pan automation`, `Master volume automation`, `Master pan automation`, `Pair volume automation`, `Pair pan automation`; legacy `Track volume automation` / `Clear track volume automation` / `Offset track volume automation` kept), validation before mutation, one `save()` when `persist=true`, `persist=false` writes nothing; `refreshAutomationAfterUndoRedo()` on undo/redo refreshes parameters and pre-syncs the `parameters` property without UM so Tracktion's flush does not record a stray explicit-value transaction and wipe redo (test `automation: undo and redo keep the full stack when the explicit value differs`). Pass/point undo — P2-1b/1d. **Delivered (2026-12-21, merge `1fdc21e`):** a write pass = one undo transaction `Automation pass` (empty pass — no undo/save; dirty by open actions), generalized offset gestures (one undo per gesture), mode change = one undo `Automation mode`. **Delivered (merge `f52f156`):** point CRUD API (`add/move/setCurve/delete/clear/get`) — one undo transaction per action with the UX names, item-to-item, pair target; `getAutomationPassStartSeconds()` for the live pass area. **P2-2b — delivered (merge `8ea56b9`, 2026-12-22):** a plugin write pass is one undo transaction `Automation pass` (empty pass — no undo/save; `persist=false` writes nothing), covered by 4 new integration cases (33 `automation:*` total) — FR-AUT-8. |
| FR-AUT-6 | **Lane UI.** The active parameter's curve is drawn in a lane under its track (per-lane, not a modal editor): add / move / delete points with the mouse, snapping from R3 (off by default; 0.1 / 0.25 / 1 s), correct at every zoom level (`TimelineViewState`), and it must not break vertical scrolling or the lane-height presets. Editing a point = one transaction (FR-AUT-5). | [hard] | **delivered (2026-12-21)** — merge `f52f156` (`feat/p2-1d-lane-ui` from `689e42c`: `ef80e71` + fix `553e40c`; review `approve with comments` on `553e40c`; gate 2 on `553e40c` Release 12/12 `370.91 s` + ASan 12/12 `427.92 s`; gate on `ef80e71`: ASan 11/12 `playback_selftest` flake — not canonical; unit 241 / 183 835, `automation:*` 24/24 (1006), регресс 75/75 (2702); dmg/install DONE (devops, 2026-12-21: dmg `3335bcd6…`, бинарь `51fd6e04…`, awaiting owner acceptance)): `src/ui/AutomationLaneLayout.h` (pure — 64 px lane = header 22 + curveBand 38 + 4 padding under the selected track, master lane at the bottom of the stack, gutter 112 px, header controls/hit zones, time↔x via `TimelineMapping`, value↔y by the fader law / pan, 9 px point hit zone, 8 px Bézier handle, engine-compatible Bézier/`getValueAt`/`getBezierHandle`, regression: `computeLaneRects`/`laneIndexAtY`/`maxScrollOffset`/`scrollOffsetY`/`visibleLaneRange` unchanged without lanes); `src/ui/AutomationSnap.h` (off / 0.1 / 0.25 / 1 s, grid from 0, Alt bypasses); `src/ui/AutomationLaneModel.h` (settings keys `ui.automationLaneOpen`, `ui.automationMasterLaneOpen`, `ui.automationParam`, `ui.automationMasterParam`, `ui.automationSnap`; `LaneState`/enablement; add/move/delete/curve helpers; readout formatters; shape drag); Session point API — `AutomationCurveTarget`, `addAutomationPoint`, `moveAutomationPoint`, `setAutomationPointCurve`, `deleteAutomationPoint`, `clearAutomationCurve`, `getAutomationPoints`, `hasAutomationTarget` (one undo transaction per action with the UX names, item-to-item, pair target), `getIgnoredOrphanAutomationCount()`, `getAutomationPassStartSeconds()` (live pass area); `MainComponent` — open/close via the `AUTO` badge / `×`, lane follows the selected track + master lane, presets/scroll/zoom untouched, paint without reading `Session` in the frame (cache; 30 Hz live poll; local `Path`/points copy for the drag preview), add (click/double-click), point drag (snap/Alt, Shift/readout/Esc, **one Session call / one undo on mouse-up**), delete (Delete/context menu), Bézier handle/Linear/Clear (one undo), Vol/Pan and mode switching (via `Session::setAutomationMode`/master), snap persists, live pass `WR`/area, orphan hint/status (`Auto_OrphanIgnored`/`Auto_OrphanLane`), empty state, `EditActionLock::lockedPanels` **6→7** (`"automation"`, unit test), busy scrim `Fx_BusyText`/`anyExportBusy`, `isRecording()` concert guard (write API refused, lane still edits points); pair lane shows/edits the single pair curve via the pair API with the **mode selector disabled / no live pair write** (FR-MX-4 follow-up); `MixerPanel` `AUTO`/`WR` badges (`Auto_Badge`, `Auto_BadgeTip`); **39 `Auto_*` EN/RU keys** (4 from 1b + 35 new, RU budgets unit). **Fix `553e40c` (review):** M1 — engine Bézier parity (`curve*2` in `bezierPoint`; parity test `autocurve::valueAt` vs `te::AutomationCurve::getValueAt`, `shapeHandle` vs `getBezierHandle`, ±0.25/±0.5/±0.75/±1 — 75 assertions); M2 — `mixer_layout::layoutTrackFxRow` (`src/ui/MixerLayout.h`), `AUTO` hidden < 16 px, B/FX minimums kept (unit 38/46/50/60/70/100); minors — bounds `selectedTrackIndex` after undo/redo, no-op move/setCurve, cache `AutomationCacheKey`/`automationCacheDirty`, no vector copy in paint (`pointAt`), one `AUTO→WR` badge, `Auto_PointReadout` reset after `mouseUp`, `nextIndexAfter >=`, removed stale helpers, tooltips not on disabled/orphan, hover without `refreshTimelineWindow`. Manual visual checks — `MANUAL_TEST_P2.md` `[1d]`. Follow-ups: pair lane mode/live (FR-MX-4/pair strip); threshold `AUTO` 16–23 px may clip text — simpler 24/hide (strips <54 px hide the badge — no lane entry); `automationCacheDirty` after a scene change with automation only — low risk; status/hover cosmetics; `curveValueAt` wrapper unused in src; `paint` still builds `juce::Path` (like the existing one); GUI visuals/status after drag/undo — manual check. **P2-2d plugin parameter lane — delivered
`4735bd4`** (`feat/p2-2d-plugin-ui` from `main` `e5ec6f4`: `added2b` + `a727faf` + `e9cd17a` +
`e9184eb`; gate 2 on `e9184eb` Release 12/12 `387.21 s` + ASan 12/12 `448.98 s`; unit 245 /
185 437, `automation:*` 37/37 (2 032), `fx panel*` 2/2 (174), `automation fx picker:*` 1/1
(41)): the track/master lane gains the `FX ▾` chip + popover (builtin/external groups, `(k)`,
check mark, scroll, keyboard, Esc, empty), a plugin parameter lane (normalised axis 0..1,
grid 0/0.5/1, 2-line gutter `AUTO TRK n` / `FX <param>`, readout from
`formatPluginParameterValue` with cache, gestures/undo plugin-kind), persist
`ui.automationFxTarget`/`ui.automationMasterFxTarget` (fallback `Vol`), master plugin —
curves/points only (mode disabled + `Auto_MasterPluginNoWrite`, no `WR`), and the mixer
`AUTO` badge min 24 px / hidden on strips < 54 px (`autoBadgeMinStripWidth = 54`) with
`WR` on any track plugin recording — §5.4z8. **UX fix (2026-12-27, merge `8b836d4`; FR-AUT-6):** empty lane baseline + value pill (cached, hidden while busy/target missing; `Auto_EmptyLane` kept), value snap (volume 0.5/0.1 dB, pan 0.05/0.01, normalised 0.01/0.001), baseline magnet ±2 px, `Alt` disables grid+magnet, `Shift` drag ×0.1, horizontal-only drag keeps value, cached hover readout, shared hit test (`hitTestCurveBand`/`automationCurveHitAt`/`decideCurveBandMouseDown`), Bézier handle drag fixed (selection before the click; double-click Linear, `Esc` cancels; one point — no handle); no new keys (49 `Auto_*`); review delta `approve`; ASan gate `ctest` 12/12 (`612.06 s`), unit 318 / 278 962, `automation:*` 44/44 (2423); installed 0.1.5 lacks the fix — 0.1.6 build required (`EPIC9_GAPS.md` §5.4z12). **Bézier handles fix (2026-12-28, merge `3b8f2a5`; FR-AUT-6):** a selected point shows up to **two** Bézier handles — in (edits the previous point's `curve`, segment left) and out (own `curve`, segment right); first point only out, last only in, a single point none; both ends of one segment edit the same TE scalar `curve` (the engine keeps one shape value per segment → they are drawn in sync, no independent in/out tangents); one undo `Curve shape`, double-click on either handle = Linear, `Esc` cancels; limit: tie-break at coincident in/out positions = incoming. Tests: unit (1/2/3 points, hit priority, drag mapping, clamp, sync, Linear) + integration (right/middle point drag bends the adjacent segment, `valueAt`, Linear, undo/redo, 1 point no handles). Review `approve with comments` (nits only); Mac fast-set 3/3 (unit 323 / 280 851), Linux Release/ASan `ctest` 12/12, `automation:*` 45/2480; `EPIC9_GAPS.md` §5.4z14. **Polish 0.1.9 (merge `d12f43c`, §5.4z15):** the 0.1.8 review nits are closed — single `getPairAutomation` in the gesture begin, readout-cache reset on parameter/fx-target/track change, one hit-test per click (`decideCurveBandMouseDown(const CurveBandHit&)`), pair fallback compares each member's current curve (expanded pan) and clears `bypass=false` on the matched member, dead `shapeHandleSideName` removed, in/out tie-break documented + unit-tested (incoming), hover highlight compares `selectedPoint`, pure `shapeHandleDragSelectedPoint`/`shapeDragPreviewPoint` + unit; `Alt`-hover handle (move cursor) in the loop band; review `approve with comments` → delta `approve`; Linux Release/ASan `ctest` 12/12 on `6826b2f`, `automation:*` 46/2509. Remaining: pair write-on-move/mode/pair strip (FR-MX-4), cursors UX §3.3. |
| FR-AUT-7 | **Persistence and format compatibility.** Curves live **inside** `.tracktionedit` (the engine-native, documented place) and round-trip on save / open / relocation; R5 writes **no second copy** into `notes.json`. A project whose curve references a parameter that no longer exists (renamed track, removed plugin) must still **open**: the orphan curve is ignored and reported, not fatal, and playback falls back to the static value. | [hard] | **delivered (2026-12-21)** — merge `f95bbd2` (`feat/p2-1a-automation-core`: `8e5cad0` + fix `b8fd611`; delta review `approve with comments` on `b8fd611`; gate 2 on `b8fd611`: Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`; local unit 230 / 84 016, integration `automation:*` 10/10 (422), Mac fast-set 3/3, `--i18n` OK, `add_test = 12`; install of a new build — dmg/install DONE (devops, 2026-12-21): build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI not launched — installed — awaiting owner acceptance) — **partial:** curves in `.tracktionedit` round-trip on save/open/relocation (tests); `warnAboutOrphanAutomationCurves()` at open scans `AUTOMATIONCURVE` in `edit->state` (including clip-plugin parameters and the legacy `name` property fallback) and adds the studio warning `warning: ignored orphan automation curve for missing parameter '<paramID>'` — never fatal, never deletes (the ghost state survives save); UI key `Auto_OrphanIgnored` — P2-1d (delivered merge `f52f156` (`ef80e71` + fix `553e40c`): `getIgnoredOrphanAutomationCount()` + lane hint/status `Auto_OrphanIgnored`/`Auto_OrphanLane`); no second copy in `notes.json`. Earlier: open/reopen round-trip only (2026-12-15). **P2-1c recipe v4 — delivered (merge `08f37c4`, `85f0e63`; review `approve with comments`; gate 2 on `85f0e63` 12/12):** v4 fields in `MixRecipe`/scenes, strict parser (v1..v4), minimal writer (old files stay v3), duplicate `automation[]` now rejected for all versions (was last-wins); reopen master-mute fail-closed — §3.9. **P2-2c recipe v5 — delivered (merge `56ca1ba`, 2026-12-22; `feat/p2-2c-recipe-v5` from `main` `11fed4f`: `985aac9` + fix `1fdba0d`; review `approve with comments` on `985aac9` → delta `approve with comments` on `1fdba0d`; gate 2 on `1fdba0d` Release 12/12 `381.80 s` + ASan 12/12 `438.99 s`; unit 244 / 184 132, `mix recipe v5:*` 5/5 (368)):** `MixRecipe` v5 adds `pluginAutomation[]` (root and scenes; builtin or external identity; `paramId`; normalised 0..1 `value`; 10 000 points / 1000 entries), the parser accepts v1..v5 and keeps v1–v4 byte-identical on write; scenes v5 use the same parse/apply; `--apply-mix`/`MixFileModel` accept v1..v5 — §3.9. **P2-1e verification — delivered (2026-12-24, merge `fdf16e6`; `feat/p2-1e-verification` from `main` `762f4da`: `e9672f3` + fix `2c9a180`; review `approve with comments` on `e9672f3`; ASan gate on `2c9a180` (105, incremental) 12/12 `521.51 s`, targeted `automation:*` 42/42 (2 272); Release unit 271 / 193 303, new P2-1e 5/5 (262 assertions), `automation:*` 42/42 (2 273), regress 80/80 (7 497), `add_test=12`):** five new integration tests — track/pair volumes and pair pan change the render (12.00 dB / 12.00 dB / 7.23 dB RMS); curves and modes survive reopen and a moved session directory with no second copy of curves in `notes.json`; ghost curves on the master and a linked pair open, warn, keep `getIgnoredOrphanAutomationCount()==2` and survive a third reopen; master mute silences the render with a master pan curve; a muted track with a volume curve renders silent and solo keeps the mute/curve. |
| FR-AUT-8 | **Boundaries.** **No plugin-parameter automation** in v1 (the FR-MM-6 note; plan §9 п.13), no trim/relative mode (the engine exposes none), no MIDI-learn / control-surface automation arming, no tempo-mapped curves, and no automation of the monitoring limiter or any monitoring-path control (FR-MX-6). | [hard] | **partial — P2-2a core delivered (2026-12-21, merge `a666dee`)** (`0ee88b9` + test fixes `dcb3063`/`2b07f75`; review `approve with comments` on `0ee88b9`; gate 2 on `2b07f75` Release 12/12 `375.97 s` + ASan 12/12 `434.23 s`; unit 243 / 183 904, `automation:*` 29/29 (1 450), regression 100/100 (4 846); ASan on `0ee88b9`/`dcb3063` failed on a test UAF — not production code): effects on tracks (incl. return/bus) and master via `getTrackPluginAutomatableParameters`/`getMasterPluginAutomatableParameters`, `get/set/clearPluginParameterAutomation` (normalized 0..1, undo `Plugin parameter automation`/`Clear plugin parameter automation`, `persist=false`, `bypass=false`, `updateToFollowCurve`, `restartPlayback`, save), point CRUD through the plugin kind of `AutomationCurveTarget`, static guards (`setPluginParameterValue`, `ExternalPluginParameterUndoAction`); `PluginParameterMap.h` (normalized ↔ native via `NormalisableRange`, `validatePoints`, max 10 000 points); protected `VolumeAndPan`/`LevelMeter`/`rrsMonitorLimiter`/`rrsLoudnessMeter` and instruments/clip plugins excluded; track plugin shares `Track::automationMode` with volume/pan; master plugin curves/read/recipe without write/mode (**P2-2b**); orphan tests (paramID gone/plugin removed/clip-plugin ghost); render builtin/external/master ≥ 1 dB RMS (measured ~8.5/8.5/9.54 dB); state+curve/reopen/relocation. **Out of v1:** clip plugins and instruments. **P2-2c recipe v5 — delivered (2026-12-22, merge `56ca1ba`; `985aac9` + fix `1fdba0d`; review `approve with comments` on `985aac9` → delta `approve with comments` on `1fdba0d`; gate 2 on `1fdba0d` Release 12/12 `381.80 s` + ASan 12/12 `438.99 s`; unit 244 / 184 132, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `automation:*` 29/29 (1 451), `plugin transfer*` 13/13 (462)):** `pluginAutomation[]` in the recipe (root and scenes) — `scope` track/bus/master, one plugin identity branch (builtin `builtin`+`index`, or external `vendor`+`name`+`ordinal`), `paramId`, required `points` (empty = clear; `value` normalised 0..1, `curve` −1..1, 10 000 points / 1000 entries), unknown keys/duplicates refused; phase-1 validation/resolve against planned inserts and exact removals, keep-set for `pluginsExact`, deferred `paramId` check for a planned external (structural writes suppressed until success), missing plugin/parameter `optional` → warning + skip / required → error, protected/instrument/clip refused; phase 2 `persist=false`, `sameCurve` skip only with `pluginsExact`, sparse repeat as a form record, `pluginAutomationChanged` in `anythingChanged`, `onlyExternalRecipe` accounts for it; scenes v5; `--apply-mix`/`MixFileModel` v1..v5. **P2-2b plugin parameter write-on-move — delivered (2026-12-22, merge `8ea56b9`; `feat/p2-2b-plugin-write` from `main` `374a057`: `c355aee`; review `approve with comments` on `c355aee`; gate 2 on `c355aee` Release 12/12 `385.04 s` + ASan 12/12 `444.56 s`; unit 244 / 184 132, `automation:*` 33/33 (1 741), `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `plugin transfer*` 13/13 (462)):** `begin/update/endPluginAutomationWrite`, `isPluginParameterAutomationRecording`, `getPluginParameterAutomationValue` (normalised 0..1); pass = one undo `Automation pass`, one save, empty pass no undo/save, `persist=false` no write; engine gesture begin/end + `setParameter(pluginparam::normalisedToNative(...), sendNotification)`, 10 Hz flush; NaN/±Inf / outside 0..1 refused (EN error, no clamp); track plugin shares `Track::automationMode`, `read`/not-playing/`isRecording`/`isRendering` refused, mode change keeps points; **master plugin write refused**; touch/write punch-out, latch until stop, plugin-carrying play-start punch-in; refusals master/clip/instrument/protected/inactive/missing/no param, second target, volume/pan↔plugin pass, mutation API during an open pass; linked-pair member plugin write allowed (pair API only volume/pan; separate test), volume/pan pair refusal kept. **P2-2d plugin parameter UI — delivered (2026-12-22, merge `4735bd4`; `feat/p2-2d-plugin-ui` from `main` `e5ec6f4`: `added2b` + `a727faf` + `e9cd17a` + `e9184eb`; review `changes requested` on `a727faf` (B1, M1 54 px, minors) → delta `approve with comments` on `e9cd17a`; gate 2 on `e9184eb` Release 12/12 `387.21 s` + ASan 12/12 `448.98 s`; unit 245 / 185 437, `automation:*` 37/37 (2 032), `fx panel*` 2/2 (174), `automation fx picker:*` 1/1 (41)):** FX chip `FX ▾` + popover, plugin lane (normalised 0..1, 2-line gutter, readout cache), master plugin read/points only (mode disabled + `Auto_MasterPluginNoWrite`, no `WR`), builtin `ParamRow` `AUTO`/`WR` + write-on-move drag (B1 refusal never falls into static), external `Editor`/`Automation` view (editor hidden, not destroyed) + 28 px rows, mixer `AUTO` min 24 px / hidden < 54 px, 10 new keys #40–#49 (49 `Auto_*` total); clip plugins/instruments remain out of v1, pair lane has no `FX` chip — §5.4z8. **P2-2a–2d delivered, 2e docs; next — P2-1e + owner acceptance.** |

> **Delivery note (2026-12-21 — P2-1a automation core DELIVERED; branch
> `feat/p2-1a-automation-core` from `main` `2c21da3`, `8e5cad0` + fix `b8fd611` → merge `f95bbd2`;
> delta review `approve with comments` on `b8fd611` — no blockers/majors, minor follow-ups; gate 2
> on `b8fd611`: Release 12/12 `361.49 s`, ASan 12/12 `413.34 s`; local unit 230 / 84 016,
> integration `automation:*` 10/10 (422), regression 59/59 / 67/67, Mac fast-set 3/3, `--i18n` OK,
> `add_test = 12`).**
> - **Model/API:** `AutomationParameter` / `AutomationPoint` (aliases `automation::Parameter` /
>   `automation::Point`) and generic `setTrackAutomation` / `clearTrackAutomation` /
>   `offsetTrackAutomation` / `getTrackAutomation`, `setMasterAutomation` / `clearMasterAutomation`
>   / `offsetMasterAutomation` / `getMasterAutomation`, `setPairAutomation` / `clearPairAutomation`
>   / `offsetPairAutomation` / `getPairAutomation`; legacy `set/clear/offset/getTrackVolumeAutomation`
>   and the fader gesture methods are wrappers with the previous undo wording and errors. Track
>   parameters: `volParam` (fader position 0..1) and `panParam` (−1..+1); master:
>   `Edit::getMasterSliderPosParameter()` and `getMasterPanParameter()`. One undo transaction per
>   set/clear/offset, one `save()` at `persist=true` (`persist=false` writes no file),
>   `notifyChanged`, `restartPlayback`/`updateToFollowCurve`.
> - **Linked pair (FR-AUT-1):** one curve per pair. Volume — one dB curve applied to every member.
>   Pan — a shift/balance: `expandPairPan` gives each member `clamp(base_i + shift)` (base −1 first,
>   +1 the rest, 0 single); `collapsePairPan` reads a member that is not saturated at its clamp edge,
>   so the shift round-trips for every `s ∈ [−1, 1]` (fallback 0 at the edges); timing/curve come
>   from the lead `LinkedTrackGroup::leadTrackIndex` (works with the second member as lead).
>   `offsetPairAutomation` works in shift space (pan shift clamped −1..+1, volume dB −60..+12) and
>   re-expands all members. `set/clear/offsetTrackAutomation` on a pair member is refused with
>   `Track belongs to a linked pair; use the pair automation API.`; the legacy
>   `*TrackVolumeAutomation` wrappers stay available to members for compatibility (the per-member
>   recipe conflict is closed by recipe **v4** in **P2-1c**). `setLinkGroupGainDb` /
>   `setLinkGroupPan` are no-ops for a parameter that has an active curve (trim via pair offset).
> - **Master mute wins:** `masterMuted` is the source of truth (`idMasterGain` / `idMasterMuted`
>   in the Edit state); `applyMasterGain` no longer writes −100 dB into the volume plugin — mute is
>   implemented by zeroing the master buffer in the master-chain `MonitorLimiterPlugin`
>   (`rrsMasterMuted`, `setMasterMuted`/`isMasterMuted`, `FloatVectorOperations::clear` before the
>   render/enabled checks, RT-safe), working in monitoring and offline render; FR-LIM-5 is not
>   violated (without mute the limiter / 0 dBFS clamp is still bypassed in render; mute was already
>   reaching render via −100 dB). `setMasterMute(true)` is fail-closed: if the limiter node cannot
>   be created (insert limit 16 / insert failure) it returns false with `lastError = "Could not
>   create the master mute node in the master chain."` and `masterMuted` stays false.
>   `syncMasterMuteToPlugin` / `loadMonitorLimiterState` sync on open/save.
> - **Static setter guards:** `setTrackPan`, `setMasterPan`, `setTrackGainDb` do not call
>   `setParameter` while `hasAutomationPoints()` (the engine would move a single-point curve's
>   point); they call `updateToFollowCurve(playhead)` without undo/save, otherwise unchanged.
>   `MixRecipeApply` clears empty `automation[]` entries in a pre-pass before applying
>   `tracks[].gainDb` (so «clear the curve + set the fader» scenes work again). Open follow-up:
>   document the changed trim behaviour in `USAGE`/`MIXING_GUIDE` (done in this docs pass).
> - **Orphan curves (FR-AUT-7):** `warnAboutOrphanAutomationCurves()` on `createOrOpenEdit` — see
>   the row above; the ghost state is preserved after save (`Auto_OrphanIgnored` aggregate/key is
>   a P2-1d follow-up).
> - **Undo/redo fix:** `refreshAutomationAfterUndoRedo()` after undo/redo refreshes the parameters
>   and pre-syncs the `parameters` property without UM (Tracktion `flushState` otherwise creates an
>   empty explicit-value transaction and wipes redo; test for the stray undo); the internal
>   Tracktion format must be re-checked when the pin is updated.
> - **Decisions:** automation mode is **per target** (track volume and pan share
>   `Track::automationMode`, master track separately) — FR-AUT-3 wording corrected above and
>   implemented in **P2-1b**; recipe **v4** — **P2-1c** (`panAutomation[]`, `masterAutomation`,
>   `pairAutomation[]`, pair by `pairId`); lane fixed **64 px**, master lane, snap app-setting
>   `ui.automationSnap` (off / 0.1 / 0.25 / 1 s) — **P2-1d**; write-on-move/modes — **P2-1b**;
>   P2-2 plugin parameters — outside P2-1.
> - **Tests (author, `[прогон]`):** unit 230 / 84 016 (new `automation map: volume…`,
>   `…pan…`, `…validation and linked-pair pan expansion…`); integration `automation:*` 10/10
>   (422 assertions), regression 59/59 (2 088) / 67/67 (2 421); master mute render + reopen/unmute
>   + fail-closed; orphan (legacy `name` / clip plugin); static setters preserve curves; stray
>   undo; pan/master renders ≥ 1 dB RMS; legacy volume/recipe/scenes green; `check_ui_ascii
>   --i18n` OK; `add_test = 12`; Mac fast-set 3/3. **Gate 2 on `b8fd611`:** Release 12/12
>   `361.49 s`, ASan 12/12 `413.34 s` on 105 (gate on `8e5cad0` before the fix: `359.71 s` /
>   `410.05 s` — not canonical). Manual checklist — `MANUAL_TEST_P2.md` (1a part); UX spec —
>   `UX_AUTOMATION.md`. **Install:** no new dmg for 1a (core API only) — **dmg/install DONE (devops, 2026-12-21): build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI not launched — installed — awaiting owner acceptance**; the installed build `5bec73a` is unchanged (owner acceptance of `5bec73a`
>   still pending).
> - **Open follow-ups (review `approve with comments`):** `offsetPairAutomation` no-op still
>   writes undo/save (compare shifted == canonical before the transaction); duplicate
>   `automation[]` per track (late empty pre-pass skip — compare with the current curve / reject
>   duplicates); static gain under a curve is not stored, so capture/exactFormChanged must use the
>   curve-driven `getTrackGainDb` (decide in recipe v4 / P2-1c: do not store or keep static
>   separately); legacy volume divergence on a pair (canonical with the lead; offset on a non-lead
>   errors — P2-1c); reopening `idMasterMuted=true` without the limiter is fail-open (reset /
>   warning); `Session.h:3024` wording; pan-collapse by member index without time comparison;
>   orphan aggregate/`Auto_OrphanIgnored` (P2-1d); `MixRecipeApply` pre-pass duplicates.
>
> **Delivery note (2026-12-21 — P2-1c recipe v4 DELIVERED; branch `feat/p2-1c-recipe-v4` from
> `main` `f7e73a7`: `85f0e63` → merge `08f37c4`; review `approve with comments`; gate 2 on
> `85f0e63`: Release 12/12 `363.30 s`, ASan 12/12 `415.24 s`).** `MixRecipe` v4 fields/semantics/
> capture/apply see §3.9 above. Tests/numbers (author, `[прогон]`): unit **231 / 84 201** (new
> `mix recipe v4` unit: 185 assertions — parse/write/reject in `<4`/minimal version/NaN/
> `MixFileModel` v4); integration `mix recipe v4:*` **2/2 (196)**, `automation:*` **12/12
> (472)**, regression recipe v1–v3/scenes/`clipEdits`/plugin transfer passed; Mac fast-set 3/3,
> `--i18n` OK, `add_test = 12`. Pre-existing Mac failure `bypass: autosave lifts and restores the
> monitoring bypass` (`test_integration.cpp:27295`) is not a regression (failed on the base and
> old 105 too). **Open follow-ups (review, not blockers):** pair capture canonical with the lead —
> when legacy per-member volume / non-lead pan differs from the curve it is silently dropped
> without a warning (legacy fader-trim on a pair member still moves only its curve; guard/warning —
> 1b/next); tolerance mismatch `sameAutomationPoints` 1e-4 vs `MixRecipeApply` 1e-6; `Outcome`
> counters not in `mix applied:`/toast; sparse optional unknown pair still saves (like clip
> fields — ok); `pairAutomation` before the cue-return filter (exotic); `MixRecipeApply.h` style;
> stale «v1/v2 recipe» comments in `MixRecipe.h`. **Install of a new build — dmg/install DONE (devops, 2026-12-21): build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI not launched — installed — awaiting owner acceptance** (`5bec73a` unchanged; owner acceptance pending).
>
> **Delivery note (2026-12-21 — P2-1b modes/write-on-move DELIVERED; branch
> `feat/p2-1b-modes-write` from `main` `03f9712`: `110f773` + fix `5e77759` → merge `1fdc21e`;
> delta review `approve with comments` on `5e77759` — M1/M2 closed, minors/nits; gate 2 on
> `5e77759`: Release 12/12 `371.60 s`, ASan 12/12 `421.95 s`).** Mode/write-on-move/offset details are in the FR-AUT-3/4/5
> rows above. New EN/RU keys (4, matching `UX_AUTOMATION.md` §5.1 #2/32/34/35): `Auto_BadgeWrite`
> (`WR` / `ЗАП`), `Auto_NotPlayingHint`, `Auto_WriteFailed`, `Auto_PassRecorded` (the remaining
> `Auto_*` keys stay projected for 1d). Tests/numbers (author, `[прогон]`): unit **233 / 84 450**
> (`automation modes:*`, `ui text: automation write*`); integration `automation:*` **20/20 (737
> assertions)**, regression 47/47 (2 454) / 13/13 (553); covered: modes/reopen/persist/undo, force
> read/write flags, touch/write pass + one undo + undo the whole pass + redo, `write→latch`
> (track/master), latch until stop, read does not write, offset pan/master one undo, `persist=false`,
> `isRecording` guard, pair refusal write/offset, M1/M2 regressions, offline render resume, second
> undo, update outside a pass/stop. Mac fast-set 3/3, `check_ui_ascii --i18n` OK, `add_test = 12`.
> Gate on `110f773` before the fix: `366.91 s`/`421.01 s` — not canonical. **Install of a new
> build — dmg/install DONE (devops, 2026-12-21): build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI not launched — installed — awaiting owner acceptance** (`5bec73a` unchanged; owner acceptance pending).
> **Open follow-ups (review, not blockers):** `performSingleAutomationWrite` double toast on stop;
> stale comment; conditional offline test; `!edit->isRendering()` guard in the finish timer; pair
> write-on-move/offset gesture + pair strip (FR-MX-4, 1d/later); offset gesture pan/master
> relative from the press point (no jump-to-click; track volume — old jump-trim); playback
> bypassing `Session::play()` can start Write punch-in outside a pass (documented in
> `Session.h`); GUI WR/live pass area and pair-mode/strip auto-tests — 1d; M1/M2 nits
> (`punchesOutOnGestureEnd`/`modeAfterGesturePunchOut` test-only; double-click in write mode
> handles the result).
>
> **Delivery note (2026-12-21 — P2-1d lane UI DELIVERED; branch `feat/p2-1d-lane-ui` from `main`
> `689e42c`: `ef80e71` + fix `553e40c` → merge `f52f156`; review `approve with comments` on
> `553e40c` — M1/M2 closed, minors/nits; gate 2 on `553e40c`: Release 12/12 `370.91 s`, ASan 12/12
> `427.92 s`; gate on `ef80e71` before the fix: Release 12/12 `370.24 s`, ASan 11/12 — `playback_selftest`
> flake, passed on `553e40c` — not canonical).**
> **Fix `553e40c` (review):** M1 — Bézier parity with the engine (`curve*2` in `bezierPoint` of both
> `curveValueAtCore`/`shapeHandleFor` branches; `bezierEnds` raw `curve`) + integration parity test
> `autocurve::valueAt` vs `te::AutomationCurve::getValueAt`, `shapeHandle` vs `getBezierHandle` for
> curve ±0.25/±0.5/±0.75/±1 (75 assertions); M2 — `mixer_layout::layoutTrackFxRow`
> (`src/ui/MixerLayout.h`, reserve `bypassMin 12 + fxMin 14 + gaps`, `AUTO` hidden < 16 px, B/FX
> minimums kept, unit 38/46/50/60/70/100); minors — `selectedTrackIndex` bounds after undo/redo
> with open lane, no-op `moveAutomationPoint`/`setAutomationPointCurve` without undo/save, cache
> `AutomationCacheKey`/`automationCacheDirty` (10 Hz refresh without copies when the key is
> unchanged; 30 Hz live poll copies only when `writeActive/recording`), paint without a vector
> copy (single preview point `pointAt`, flat branches), one `AUTO→WR` badge (old WR in the name row
> removed), `Auto_PointReadout` reset after `mouseUp`, `nextIndexAfter >=` (duplicate times),
> removed `laneEmpty`/`isValidGrid`/duplicate, tooltips not on disabled/orphan, hover without
> `refreshTimelineWindow` per move, pair-lane comment. Lane layout, snap,
> settings keys, point API, `MainComponent`/`MixerPanel` integration and the 35 new EN/RU keys are
> in the FR-AUT-6 row and `EPIC9_GAPS.md` §5.4z4. Tests/numbers (author, `[прогон]`): unit **241 /
> 183 835** (+8 cases: pure layout/snap/hit/mapping/scroll/snap/pair/keys/i18n budgets/EditActionLock);
> integration `automation:*` **24/24 (1006 assertions)** (+4 cases), regression set 75/75 (2 702);
> Mac fast-set 3/3, `check_ui_ascii --i18n` OK, `add_test = 12`. Manual (not covered by autotests): lane/badge visuals, drag, scroll/presets, context
> menu, live pass area, busy scrim, RU strings — `MANUAL_TEST_P2.md` `[1d]`.
> **Dmg/install DONE (devops, 2026-12-21):** build `f52f156` — dmg `3335bcd6…` 15 024 934 B, бинарь
> `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI не запускался — installed — awaiting owner
> acceptance; rollback `…20261221T151534Z/` = prior `5bec73a`. **Open follow-ups
> (review, not blockers):** pair lane — mode selector disabled / no live pair write (FR-MX-4 /
> pair strip); threshold `AUTO` 16–23 px may clip text (simpler 24/hide) and strips <54 px hide the
> badge (no lane entry); `automationCacheDirty` after a scene change with automation only — low
> risk; status/hover cosmetics; `curveValueAt` wrapper unused in src; `paint` still builds
> `juce::Path` (like the existing one); GUI visuals/status after drag/undo — manual check; pair
> write/offset/pair strip — FR-MX-4; offset gesture pan/master relative from the press point;
> playback bypassing `Session::play()`; open follow-ups of 1a/1c/1b.
>
> **Delivery note (2026-12-21 — P2-2a plugin parameter automation core DELIVERED; branch
> `feat/p2-2a-plugin-automation-core` from `main` `becd934`: `0ee88b9` core + test fixes
> `dcb3063`/`2b07f75` → merge `a666dee`; review `approve with comments` on `0ee88b9`; gate 2 on
> `2b07f75`: Release 12/12 `375.97 s`, ASan 12/12 `434.23 s`; ASan on `0ee88b9`/`dcb3063` failed
> on a test UAF — not production code).** Details are in the FR-AUT-8 row and §3.12 status.
> Tests/numbers (author, `[прогон]`): unit **243 / 183 904**; integration `automation:*` **29/29
> (1 450 assertions)**, regression **100/100 (4 846)**; Mac fast-set 3/3, `check_ui_ascii --i18n`
> OK, `add_test = 12`. Scope v1: effects on tracks/bus/master; clip plugins and instruments are
> out; write-on-move plugin parameters (**P2-2b**), recipe v5 (**P2-2c**), UI lane picker / FX
> ParamRow (**P2-2d**) — next. **Open follow-ups (review, not blockers):** no-op set/clear of an
> empty curve still creates undo/save; ε-comparison in the static setter; case/trim identity for
> external plugins; checking the result of `ExternalPluginParameterUndoAction::perform`; nit
> active/converter for the 2b lane. **Install:** installed build `f52f156` (`51fd6e04…`/dmg
> `3335bcd6…`) is unchanged — awaiting owner acceptance; a new dmg is built after 2b–2d / by
> decision.
>
> **Delivery note (2026-12-22 — P2-2c recipe v5 `pluginAutomation[]` DELIVERED; branch
> `feat/p2-2c-recipe-v5` from `main` `11fed4f` (code base `a666dee`): `985aac9` + fix `1fdba0d` →
> merge `56ca1ba`; review `approve with comments` on `985aac9` → delta `approve with comments` on
> `1fdba0d`; gate 2 on `1fdba0d` (Linux-105): Release 12/12 `381.80 s`, ASan 12/12 `438.99 s`).**
> Details are in the FR-AUT-7/8 rows and §3.9/§3.12. Tests/numbers (author, `[прогон]`): unit
> **244 / 184 132**; integration `mix recipe v5:*` **5/5 (368)**, `mix recipe v4:*` 2/2 (196),
> `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `automation:*` 29/29 (1 451),
> `plugin transfer*` 13/13 (462); Mac fast-set 3/3, `check_ui_ascii.py src --i18n` OK,
> `add_test=12`. Schema v5: `pluginAutomation[]` (root and scenes; `scope` track/bus/master;
> builtin or external identity as one branch; `params`/`state`/`enabled` refused; `paramId`
> non-empty; required `points`, empty = clear; `value` normalised 0..1, `curve` −1..1; 10 000
> points / 1000 entries; `optional` default false; `version < 5` → `requires version 5`, version
> 6 → `expected 1 .. 5`); minimal writer (v1–v4 byte-identical; `index`/`ordinal` only > 0). Apply:
> phase 1 + keep-set for `pluginsExact` + deferred planned-external `paramId` check with
> `writesSuppressed` until success (a failure leaves the file unchanged; in-memory forms/plugin
> insert applied before the check — exception in `MixRecipeApply.h`); `sameCurve` skip only with
> `pluginsExact`; clear/set `persist=false`; sparse repeat as a form record; sparse all-optional
> skips saves once; `persist=false`/no-op writes nothing. Scenes v5; `--apply-mix`/`MixFileModel`
> v1..v5. **Open follow-ups (review, not blockers):** m2 caching of the builtin listing/scratch in
> phase 1; observation on external undo/redo (`ExternalPlugin::flushPluginStateToValueTree()`
> writes a `state` chunk through `UndoManager` and adds empty undo actions — pre-existing, not
> P2-2c); delta-review minors (`MixRecipeApply.h:64-77` wording, `deferredPluginAutomationFailed`,
> external keep-set integration test, possible duplicate warning); CLI/GUI `pluginAutomation`
> counter not added. **Next:** **P2-2b** write-on-move plugin parameters → **P2-2d** UI lane
> picker / FX ParamRow → **P2-2e**. **Install:** installed build `f52f156` (`51fd6e04…`/dmg
> `3335bcd6…`) is unchanged — P2-2c is not in it; a new dmg is built after 2b–2d / by decision.
>
> **Delivery note (2026-12-22 — P2-2b plugin parameter write-on-move DELIVERED; branch
> `feat/p2-2b-plugin-write` from `main` `374a057`: `c355aee` → merge `8ea56b9`; review `approve
> with comments` on `c355aee` (no blockers/majors; minors in follow-ups); gate 2 on `c355aee`
> (Linux-105): Release 12/12 `385.04 s` (build 132 s), ASan 12/12 `444.56 s` (configure→build
> ~1046 s; the first local ssh dropped at the 900-second tool limit during the ASan build, the
> remote process continued and the `ctest` log confirmed 12/12, exit 0 — not a gate failure)).**
> Details are in the FR-AUT-3/4/5/8 rows and §3.12 status. Tests/numbers (author, `[прогон]`):
> unit **244 / 184 132**; integration `automation:*` **33/33 (1 741)**, `mix recipe v5:*` 5/5
> (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831),
> `plugin transfer*` 13/13 (462); Mac fast-set 3/3, `python3 tools/check_ui_ascii.py src --i18n`
> OK, `add_test=12`. API: `beginPluginAutomationWrite(target, error, persist=true)`,
> `updatePluginAutomationWrite(target, normalisedValue, error)`,
> `endPluginAutomationWrite(target, error)`, `isPluginParameterAutomationRecording(target)`,
> `getPluginParameterAutomationValue(target)` (normalised 0..1). One pass = one undo transaction
> `Automation pass`, one save at the end, empty pass no undo/save, `persist=false` writes nothing;
> writing through the engine (`parameterChangeGestureBegin/End` + `setParameter(...,
> sendNotification)`, 10 Hz flush); NaN/±Inf and outside 0..1 refused with an EN error (no clamp).
> Track plugin shares `Track::automationMode` with volume/pan; `read` / not-playing /
> `isRecording` / `isRendering` refused; mode change keeps points; **master plugin write refused**
> (`Master plugin parameters do not support write-on-move.`), master curves read/recipe work
> without write. Touch/write punch-out at gesture end (`write→latch` by the engine), latch until
> stop, plugin-carrying play-start punch-in in `beginAutomationPassForPlayStart`, offline-render
> resume, `!edit->isRendering()` in the finish timer and the begin/update guards. Refusals:
> master / clip (`clipIndex >= 0`) / instrument / protected / inactive / missing / no param, a
> second target while a pass is open, volume/pan↔plugin pass mutual exclusion, mutation API
> (`set/clearPluginParameterAutomation`, point CRUD) during an open pass; linked-pair member
> plugin write allowed (the pair API covers only volume/pan; separate test), the volume/pan pair
> refusal is kept. 4 new integration cases (33 `automation:*` total; old tests unchanged — 0
> deleted lines). **Open follow-ups (review, not blockers):** m1 mirror play-start punch-in
> detection with the engine (engine `punchInWriteParams` can write any `hasAutomationPoints()` on a
> Write track, incl. instrument/clip/protected curves in a foreign Edit; Session detection does
> not see them → document/mirror; discuss banning structural plugin operations during an open
> pass); m2 `samePluginWriteTarget` ignores `typeId`/`vendor`/`name` (include and/or resolve
> update/end by the saved `pluginTarget`); m3 the "protected" test checks absence of the parameter
> — make a meaningful check; m4 clarify the "empty pass" wording (engine posts the first point on
> gesture begin); m5 test gaps: latch re-arm (`end → begin → update → end`), adoption of an
> auto-punch pass by a plugin gesture; m6 nit `isRendering()` guard for direct stop/pause/suspend;
> m7 test fragility on error substrings. **Next:** **P2-2d** UI lane picker / FX ParamRow →
> **P2-2e**. **Install:** installed build `f52f156` (`51fd6e04…`/dmg `3335bcd6…`) is unchanged —
> P2-2b is not in it; a new dmg is built after 2d / by decision.
>
> **Delivery note (2026-12-15, delivery only — no wording changed).** Track **volume** automation is
> in the tree as a `Session` API and a recipe field — `setTrackVolumeAutomation` /
> `clearTrackVolumeAutomation` / `getTrackVolumeAutomation`, `automation[]` in `MixRecipe` v1/v2
> (v2 since 1.14.7; the field is unchanged), one
> undo transaction per curve, the curve live in the Edit (FR-AUT-1/2/5/7 in part; `EPIC9_GAPS.md`
> §5.4j C11). Still open: pan, master/pair curves, `read/touch/latch/write`, write-on-move, the lane
> UI (FR-AUT-3/4/6).

> **Delivery note (2026-12-16, delivery only — no wording changed).** **Clip plugin instances** are
> in the tree: hosted VST and the studio's built-in effects on an audio clip's own
> `AudioClipBase::pluginList` (`maxPluginsOnClip = 5` total; `AudioClipBase` only, not MIDI clips),
> addressed by `trackIndex` + `clipId` (`EditItemID`, stable across save/reopen/move/trim, not
> across split/duplicate/recreate or a cross-track move). `MixRecipe` v2 gains `clipPlugins[]`
> (`trackIndex` + `clipId` + built-in + `params` or external `vendor`/`name`/`ordinal`/`optional`/
> `state`, cap 2 MiB; mutual exclusion; v1 refuses the array; implicit ordinals are assigned
> sequentially per clip). The `Session` clip-plugin API (insert/remove, state with one undo
> transaction addressed by clip + plugin `EditItemID`, built-in params with gesture undo, editor
> window), `captureMixStateAsRecipeJson` (clip entries are `optional: true` with warnings),
> `MixRecipeApply` phase 1/2 (exact capacity simulation against the actual clip plugin-list size;
> required over the limit → error, optional → warning + skip; phase 2 `persist = false`) and the
> `--apply-mix` / `--export-regions` / `--export-stems --region` pre-scan cover clip plugins. No new
> requirement IDs; statuses are unchanged — details and known limitations in `EPIC9_GAPS.md` §5.4n.

> **Acceptance hook.** «Render with automation differs from render without» (RMS ≥ 1 dB on the
> automated parameter), one pass = one undo step, and save/open preserves track *and* master curves —
> the checklist lives in [`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md) §6 «R5» and
> [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.5.
>
> **Also in R5, but not automation:** FR-MM-15 — the curated free-plugin set (Calf, LSP, x42,
> TDR Nova) with an install/scan guide, documented but **never bundled** (NFR-L-5). It is scheduled
> in R5 by [§9](#9-roadmap-epics-09) even though the plan still numbers its task R4-6.

### 3.13 Mastering, delivery and reference A/B (stage R6, planned)

> **Status (2026-12-24): delivered in code — P4-1..P4-4 (FR-MST-1…7) and P4-3a/3b/3c
> (FR-AB-1…5); manual acceptance open. Added 2026-12-27: FR-MST-8 (MP3 companion, merge
> `fe4632f`, D35, ADR 0007) — delivered in code; manual acceptance `MANUAL_TEST_MP3.md` pending.** The per-requirement delivery columns below are
> authoritative; the contract text stays as frozen. **P4 (P4-1..P4-4) fully delivered in code**
> (P4-4 `804fac8`: per-session mastering targets, dialog, CLI precedence, R6-9 resolved —
> dither off at 24-bit). Remaining: manual acceptance (`MANUAL_TEST_P4.md`
> `[4-1]`/`[4-2]`/`[4-3b]`/`[4-3c]`/`[4-4]`) and the FR-MM-15 candidate research (framework —
> `docs/PLUGIN_SET.md`; candidates TBD). Contract of stage **R6**
> ([`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md) §3 «Стадия R6»), implementing **FR-MM-9**,
> **FR-MM-10**, **FR-MM-11** and the mastering half of **FR-MM-13**; accuracy limits are
> **NFR-MST-1…2** in [§4.10](#410-mixer-metering-and-mastering-accuracy-nfr-mx-nfr-mst--planned).
> Numbered **FR-MST-1…7** (plus **FR-MST-8** — MP3 companion, added 2026-12-27) and
> **FR-AB-1…5**. No existing requirement is renumbered; the cut rule
> still puts R6 first in line if the schedule slips ([§9](#9-roadmap-epics-09)).
>
> Requirement → contract map: FR-MM-9 ↔ FR-MST-1, FR-MM-10 ↔ FR-MST-2/3, FR-MM-12 ↔ FR-MX-8/FR-MST-4,
> FR-MM-11 ↔ FR-AB-1…4, FR-MM-13 ↔ FR-MST-5/7/8. **Status 2026-12-27:** **FR-MST-8** (MP3
> companion, D35, merge `fe4632f`) **delivered in code** — manual acceptance `MANUAL_TEST_MP3.md`
> pending; the FR-MST-7 / NG11 wording below is revised accordingly (WAV canon + opt-out MP3).

#### 3.13.1 Loudness metering and the mastering render (FR-MST-1…8)

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-MST-1 | **EBU R128 meter on the master.** Integrated (gated) loudness, short-term and momentary loudness and **true peak**, measured with the engine's `te::LoudnessMeter` (EBU R128 / ITU-R BS.1770-4: 400 ms momentary, 3 s short-term, gated integrated, 4× oversampled TP) — no analyser of our own (FR-MM-2). Readings are pulled on the message thread from `getReadings()` (a lock-free, internally consistent seqlock snapshot), and the reset is the meter's own `requestReset()` — applied at the start of the next block, so a reset never blocks or clicks, and the meter never mixes two passes. The read-out is shown on the master strip next to the limiter GR (FR-LIM-3). Accuracy is bounded by NFR-MST-1. | [target] | **delivered — live meter P3-2 + P4-1** — the live `LoudnessMeterPlugin` on the master strip reads I/S/**M**/TP/LRA from the engine's `te::LoudnessMeter` (EPIC9_GAPS §5.4u); **P4-1** adds the momentary **LUFS-M** 5th row (`Master_MeterMomentary`, `formatMomentaryLufs`, 45 px block in `MixerLayout`); rendered-file measurement (`WavExport::measureFile`, `--measure`, report `measured`) — §5.4k; accuracy acceptance (NFR-MST-1) not yet recorded |
| FR-MST-2 | **Mastering render settings** (contract for FR-MM-10). The mastering render is the engine's `Renderer::Parameters` with **`shouldNormaliseByLUFS = true`**, **`normaliseToLevelDb = −13.5`** (LUFS), **`limitTruePeak = true`**, **`truePeakCeilingDb = −1.0`** (dBTP), and `usePlugins` / `useMasterPlugins = true`. All three targets are overridable **per session and per render**, and the values actually used are what the report states (FR-MST-6) — a default that silently differs from the report is a bug. | [hard] | **delivered (2026-12-15; per-session targets and UI 2026-12-24, P4-4 `804fac8`)** — `WavExport::Mastering` maps 1:1 onto `Renderer::Parameters`; defaults −13.5 LUFS / −1.0 dBTP, no dither; **P4-4:** `MasteringTargets.h` (`MasteringSettings`, ranges target −70.0…0.0 / ceiling −30.0…0.0, JSON 5 keys, per-field default, stored targets quantised to 0.1 dB, locale-independent `parseNumeric` `,`/`.` without exponent); per-session targets in the Edit property `rrsMasteringTargets` (`getMasteringSettings()`/`setMasteringSettings(settings, error)`, one undo `"Mastering settings"` + save, equal value no-op, A/B guard, quiet save lifting monitoring bypass/bus-listen, rollback without redo debris); **precedence CLI > session > defaults** — GUI `exportSession`/`exportRegion`/Markup `Export mix` use `masteringForSession(session)`, `--normalise-lufs [target]`, `--true-peak [ceiling]` (enables `normaliseByLUFS` + `limitTruePeak`), `--plain-render` (both off), conflict → exit 2; report `targets.*` = actual render values (CLI override and report exact, stored quantised); `limitTruePeak` is the engine's gain hold-back, not a brickwall limiter (EPIC9_GAPS §5.4k, §5.6); dialog `MasteringSettingsDialog` (28 keys EN/RU, toolbar `masteringButton` + Markup item `Marker_MenuMastering`, disabled while `anyExportBusy()`/no session) |
| FR-MST-3 | **Render scope.** The same render path serves: **full session**, **the active named region**, **selected tracks only** (`tracksToDo` / `allowedClips`), and **stems** (existing `StemsExport`, pre-master). A region render's duration matches the region to **±1 ms** against `record.json` frames; file names come from the region `label` in **NFC** and survive Cyrillic on both macOS and Linux. | [hard] | **delivered (2026-12-23, P4-2; render path 2026-12-15)** — full session (`--export-session`), region (`RegionExport`), range/stems/multitrack (`--export-stems --tracks`, `--export-multitrack`); **P4-2:** `--tracks` also applies to `--export-session`/`--export-regions` (`ExportSelection.h` `mapTrackSelection` 1-based → 0-based + return-closure, `WavExportRange::{trackIndices, selectionTrackNumbers}` → `params.tracksToDo`; stale/out-of-range non-empty list fails with `The selected tracks do not exist in this session.` before `createDirectory()`; out-of-range CLI → exit 2); report `selection: { kind: "tracks", trackNumbers }` only when selected; NFC normalisation (`UnicodeNfc.h` `nfc::normalize`, CCC table verified against `unicodedata` 13.0) in `RegionExportNaming::sanitizeLabel`/`baseFileName`/`uniqueFileName` and in report `region.label`/`scene.label`; ±1 ms test recorded (frames ≤48 at 48 kHz) (EPIC9_GAPS §5.6) |
| FR-MST-4 | **Progress and cancel.** The render surfaces `Handle::getProgress()` and a working **Cancel** (`Handle::cancel()`, FR-MX-8); cancel takes effect in ≤ 1 s, removes the temporary output and leaves `studio/Renders/` without partial files. The metronome is suppressed for the duration of the render and restored on every exit path (already the delivered `WavExport` behaviour). | [hard] | **delivered (2026-12-23, P4-2; base 2026-12-15, P4-1)** — one render owns the Edit (locks, serialisation), a timed-out region render fails alone, the stems batch reports progress; **P4-1:** measurement + report run on a worker thread (`Handle::getStage()` — `rendering/measuring/done/cancelled/failed`, `getReportProgress()`, `cancelAndWait()`), cancel during measuring/rendering removes the temp and leaves the previous destination/report untouched, the metronome is restored on every exit path; **P4-2:** modal progress/Cancel dialog for the single session export (`MainComponent::beginWavExport`: stages `rendering`/`measuring`, progress from `getProgress()`/`getReportProgress()`, Cancel → `cancelAndWait()` → shared `finishWavExport`, no success toast on a real cancel) and for a region (`MarkerListPanel::exportRegion`); `RegionExport::ExportControl {shouldCancel, onProgress}` cancels the batch and removes temps while leaving the old destination/report; `WavRenderStage.h` decides the post-join cancel race (`failed` wins → real error, `done` → success, else cancelled); `RegionExportOutcomeUi.h` classifies the outcome from the actual result (not the cancel flag); keys `Main_ExportRendering`/`Main_ExportMeasuring`/`Main_ExportCancelled`; dialog gated by `getPeer()!=nullptr` (headless); the ≤ 1 s cancel timing is a manual check (`MANUAL_TEST_P4.md` `[4-2]`) (EPIC9_GAPS §5.6) |
| FR-MST-5 | **Dither — engine only, explicit, recorded.** The delivery target is **24-bit** (`WavExport::bitDepth`), where the quantisation floor is far below the analogue floor, so dithering is **off by default** (`Renderer::Parameters::ditheringEnabled = false`). If it is exposed as an option it is the **engine's** dither (no own noise-shaping code, FR-MM-2), it is **recorded in the report** (the `dither` flag, `on` / `off`) and it never changes silently between two renders of the same settings. *(Owner confirmation of the 24-bit default is an open item — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.6.)* | [hard] | **delivered — R6-9 resolved (2026-12-24, owner decision, P4-4 `804fac8`)** — dither is **off at 24-bit**, fixed (no toggle in the dialog, no dither CLI flag in v1); `targets.dither` is reported and always `false`; the dialog shows a static line `Dither: off (24-bit)` |
| FR-MST-6 | **Render report.** Every mastering render writes a sidecar JSON next to the WAV: measured **integrated LUFS and true peak**, sample peak, duration, the render scope and targets (`shouldNormaliseByLUFS`, `normaliseToLevelDb`, `limitTruePeak`, `truePeakCeilingDb`, `ditheringEnabled`), the master chain (plugin names + versions), the studio version and the UTC date, plus — when an A/B was made — the reference's measured values and the deltas (FR-AB-3). The numbers are measured by the same meter the UI shows (FR-MST-1), and must agree with an independent measurement within NFR-MST-1. | [hard] | **partial (2026-12-15), extended by P4-1 (2026-12-23) and P4-2 (2026-12-23)** — `<name>.report.json` next to every successful render: `scope`, `region`, `scene`, `measured`, `targets`, `masterChain` (without the monitor-only plugins; **`version`** per entry — external `desc.version`, builtin studio version, fallback `"unknown"`), `studioVersion`, `utcDate`, **`ok`** (additive; `true` on a good measurement), **`selection: { kind: "tracks", trackNumbers }`** only when tracks were selected (P4-2), NFC `region`/`scene` labels (P4-2); **measurement failure is explicit** — the WAV is valid and the report carries `ok:false`, `measured:null`, `measureError:<text>` (never silently skipped); measurement/report run off the message thread and the WAV+report pair is installed transactionally (`installPairAtomically`: preflight, `*.bak-<uuid>` backup, rollback; a crash between the two renames leaves `.bak-*` — known limitation); an **`ab` block is written only when an explicit valid A/B snapshot is passed** (P4-3b: reference measured values and deltas; otherwise the field is absent — never from global state); P4-1 follow-ups m2/m4/m6 closed in P4-2 (crash documented in `RenderReport.h`) (EPIC9_GAPS §5.6) |
| FR-MST-7 | **Delivery is WAV canon (+ optional MP3 companion).** The studio writes **24-bit WAV at the session rate (48 kHz)** into `<cm-project>/studio/Renders/`; **revised 2026-12-27 (D35, ADR 0007):** a mix render (session or region) also writes a verified **320 kbps CBR MP3 with ID3v2.3** next to the WAV by default (opt-out via export settings / `--no-mp3`, FR-MST-8); **stems and multitrack stay WAV only**; **checksums, packaging and any distribution stay outside** the application (`cm`/ffmpeg, NG11); no upload path ships here. | [hard] | **delivered (2026-12-15), extended by P4-1 (2026-12-23) and P4-2 (2026-12-23); revised by MP3 export (2026-12-27, merge `fe4632f`)** — 24-bit WAV at the session rate into `studio/Renders/`; the exporter creates the folder; the WAV+report pair replaces the destination atomically only after the report is ready, and a measurement error still delivers the valid WAV with an `ok:false` report; MP3 companion + atomic WAV+report+MP3 install with rollback — FR-MST-8; CLI: `--normalise-lufs`/`--true-peak`/`--plain-render` require `--export-session` or `--export-regions` (exit 2 otherwise, checked before `--version`/`--measure`/`--list-plugins`/selftests); `--plain-render` + mastering flags conflict kept (P4-2); `--true-peak` enables LUFS normalisation, precedence CLI > session > defaults, report `targets.*` = actual render values, `dither` always false (P4-4 `804fac8`) |
| FR-MST-8 | **MP3 companion of a mix render** (contract for D35 / ADR 0007). A mix render (whole session or region; GUI `Export mix`/`Export WAV`/`Export region`, CLI `--export-session`/`--export-regions`) writes a **320 kbps CBR MP3** next to the WAV, encoded from the **mastered** signal (after the master chain and the R6 LUFS/true-peak stage; the monitor limiter is never in the render), with a deterministic **ID3v2.3** tag. **Default on**; opt-out via session setting (`Export settings…`, `rrsExportSettings.mp3Enabled`) or `--no-mp3`; CLI precedence `--mp3`/`--no-mp3`/`--mp3-tags <json>` > session > default. **Encoder:** vendored **LAME 3.100** (LGPL-2.0-or-later, encoder only) as a **separate shared library** dynamically linked (NFR-L-6, ADR 0007) — no JUCE-stub/external LAME, no static linking. **Tags:** `TIT2, TPE1, TPE2, TALB, TRCK, TYER, TCON, COMM` (allowlist, fixed order; Latin-1 for ASCII, UTF-16LE+BOM otherwise; empty skipped; ≤255 chars, no control chars, year 4 digits, track ≤ total); title for a region = NFC label, whole session = tag title or WAV stem, track `NN/Total` / `1/1`; `--mp3-tags title` is refused with `--export-regions` (exit 2). **Rate:** follows the WAV at 32/44.1/48 kHz, >48 kHz resampled to 48, <32 kHz refused. **Verification (fail-closed):** the written file is decoded (`juce::MP3AudioFormat`), every frame must be MPEG-1 Layer III CBR 320 at the same rate, duration within the LAME formula (excess 1..2 frames), the tag must parse back — otherwise **no artifact is installed** (WAV+report keep their atomic transaction with the MP3 as the third file, rollback on failure). **Report:** optional `mp3` block (`file`, `bitrateKbps:320`, `cbr:true`, `sampleRate`, `channels`, `tagVersion:"ID3v2.3"`, `sizeBytes`, `durationSeconds`, `measured{…}`, `truePeakOverCeilingDb`, `warning?`); WAV-only report stays byte-compatible. **True-peak warning** (not an error): when the ceiling is active (`normaliseByLUFS && limitTruePeak`) and the measured MP3 TP exceeds it, the report carries `warning` + `truePeakOverCeilingDb` — the WAV stays the reference. **Stems, multitrack and A/B measurement stay WAV only.** | [hard] | **delivered in code (2026-12-27, merge `fe4632f`)** — `third_party/lame` + `raw_radio_lame` shared lib (dmg/deb/AppImage, guard `scripts/check-lame-bundle.sh`), `LICENSES/LAME-LGPL-2.0.txt` + `LGPL-2.1.txt` + `LAME-LICENSE-NOTE.txt`, `NOTICE`, `DEPENDENCIES.md`, `docs/REBUILD_WITH_LAME.md`; `src/studio/Id3Tags.{h,cpp}`, `LameEncoder.{h,cpp}`, `Mp3Export.{h,cpp}`, `ExportSettings.{h,cpp}`, `Session` (`rrsExportSettings`, one undo `Export settings`), `WavExport`, `RegionExport`, `RenderReport` (`mp3` block), `main.cpp` CLI, `ExportSettingsDialog` + Markup `Export settings...`; tests: unit (`Id3Tags`, `ExportSettings`, `ExportCli`, `Mp3Export`, `evaluateMp3TruePeak`) + integration (mastered WAV+MP3, WAV-only report, rollback 3rd file, cancel, collisions, single region №2 `TRCK 2/2`, batch default, `--no-mp3`, `--mp3-tags`, exit 2/`--verify`, GUI dialog/menu/broken tags); review `changes requested` → `ef4bff4` → delta `approve`; Linux Release/ASan `ctest` 12/12, unit 322 / 280 794, integration 500; manual acceptance `MANUAL_TEST_MP3.md` pending; AppImage smoke predates guard wiring (rebuild before release). **Polish 0.1.9 (merge `d12f43c`, §5.4z15):** `make-deb.sh` uses one `REPO_ROOT`; the MP3 true-peak warning is shown only after a successful render start (race documented); `setMp3TruePeakCeilingOverrideForTests` under `RRS_STUDIO_TEST_HOOKS` makes the forced-warning / no-warning / real branches deterministic; `scripts/check-lame-bundle.sh` runs in CI (build on mac/linux + asan; `grep -c` instead of `grep -q` — no SIGPIPE false negative under `pipefail`; empty `find` → exit 1) |

#### 3.13.2 Reference A/B against the `cm` master (FR-AB-1…5)

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-AB-1 | **Load the frozen reference.** The reference is the finished **`cm` master** of the session — `<cm-project>/master/*.wav`, falling back to `mix/*.wav` — or any user-picked WAV. It is opened **read-only** and never copied into the recording root or the concert-master project (FR-CM-3). The reference's provenance (file name, date, measured LUFS/TP) is shown in the UI, so "the reference" cannot be mistaken for the mix. | [target] | **delivered (2026-12-24, P4-3a `d94d6c8` + P4-3b `bf40b03` + P4-3c `922a110`)** — read-only discovery/metadata (`master/*.wav` → fallback `mix/*.wav`, or a user WAV) and `AbReferencePlugin` streams it read-only (never copied into the recording root or the `cm` project; `loadAbReference` validates the file); **P4-3c UI:** `ReferenceAbPanel` — `Load default` (`findDefaultAbReference`), `WAV...` (`FileChooser` + `LastDirectoryStore::Kind::reference`), `Clear`, source chip (`master`/`mix`/`WAV`), file name, row3 meta (rate / channels / duration / UTC date) and `Ab_ProvTip` (path + date, read-only); loader failure → `loadError` row; manual acceptance `[4-3c]` pending (EPIC9_GAPS §5.6) |
| FR-AB-2 | **Playback and switching.** The reference plays **in sync with the playhead** (same transport, sample-aligned start at the current position) and switching between **mix** and **reference** is a gesture, not a re-render: **no click** at the switch (a short equal-gain crossfade or a matched-loudness gain stage — measurable by meter and by ear) and the switch point is the same musical position. A/B is meaningful **over a region** (FR-MX-7): the comparison evaluates the active region by default. | [target] | **delivered in code (2026-12-24; P4-3b `bf40b03` + P4-3c `922a110`); manual click-free check pending** — `AbReferencePlugin` streams the reference read-only in sync by `rc.editTime` (`t→t`; shorter → silence, longer → truncation); monitor mode mix/reference via `setAbMonitorMode`/`toggleAbReference`; equal-gain crossfade ~10 ms, fade-out→resync→fade-in on seek/loop/stop-start/underrun; sample-rate epoch; bypass in offline render; **P4-3c UI:** `[MIX][REF]` toggle chips + `T` hotkey (after `anyExportBusy()`, transport gate, no modifiers incl. `Ctrl` on macOS, repeat guard, not consumed without a reference), switch is a gesture, not a re-render; manual click-free acceptance on a real device — `MANUAL_TEST_P4.md` `[4-3c]` (EPIC9_GAPS §5.6) |
| FR-AB-3 | **Matched loudness and deltas.** Switching applies **loudness matching** so the comparison is not won by the louder file, and the UI shows the metrics: **ΔLUFS** (mix − reference, integrated, over the evaluated span) and **ΔTP** (true peak vs the reference ceiling), next to the reference's own measured values. The target is within **±0.3 LU** integrated and TP **≤ the reference ceiling** (NFR-MM-5: reference measured at **−13.6 LUFS / −1.9 dBTP** on `lissa-day-041226`). | [target] | **delivered in code (2026-12-24; P4-3a `d94d6c8` + P4-3b `bf40b03` + P4-3c `922a110`); acceptance within ±0.3 LU / TP ≤ ceiling pending** — attenuation-only matched loudness (P4-3a model); background A/B measurement (`startAbMeasurement`) measures the mix (offline plain render without the monitor limiter) and the reference (streaming `te::LoudnessMeter` with a post-master transform of the static master vol/pan) over the span; `getAbComparison`/`getAbReportSnapshot`/`getAbMeasurementProgress`/`cancelAbMeasurement`; refusals on master vol/pan automation/recording/mode≠read and on `masterMuted`; **P4-3c UI:** `[Session][Selection]` span chips (Selection clamped to `[0, editLength]`, pinned Selection resets and never resurrects), `Measure`/`Cancel` with progress `N%` and `Ab_Cancelling`, row2 `Reference … LUFS / … dBTP   Mix … LUFS / … dBTP   Span … (scope)`, row3 `Mix - Reference: … LUFS … dBTP   Matched gain … dB` (gain ≤ 0), error rows `Ab_Failed`/`Ab_LoadFailed`, status keys `Ab_MeasuredStatus`/`Ab_CancelledStatus` (EPIC9_GAPS §5.6) |
| FR-AB-4 | **The reference never leaks into a deliverable.** The reference is a monitoring source: it is excluded from the mix render, from stems, from exports and from `tracksToDo`; it is not a track in the Edit (or, if implemented as one, it is explicitly excluded from every render path and cannot be soloed into a bounce). A/B state is **not** persisted as mix state. | [hard] | **delivered (2026-12-24; P4-3b `bf40b03`, UI in P4-3c `922a110`)** — a system-insert `rrsAbReference` excluded from render/stems/exports/`tracksToDo`, recipe/scene/notes, `getMasterPlugins`/`getMasterBuiltinPlugins`/`isProtectedPluginForAutomation`/`pluginsExact`/master move/remove/automation/bypass/`masterChain` report; A/B is transient (neutral ValueTree, reopen → Mix without the reference; not persisted; `Clear` is not saved; only `lastDir.reference` is stored); `stopAbForRender`/`clearAbForRender` around export and the panel's foreign-export busy state (`setExportBusy`); report `ab` only for an explicit valid snapshot (the GUI v1 report does not pass one — follow-up); tests: never enters render/stems/recipe/scene; not persisted across save/open (EPIC9_GAPS §5.6) |
| FR-AB-5 | **A/B is a comparison, not a target-chaser.** The tool reports the delta; it does not auto-EQ, auto-limit or «match» the mix to the reference beyond the matched-loudness gain of FR-AB-3 (FR-MM-2 / NG9). Any automatic loudness *normalisation* is the mastering render's LUFS stage (FR-MST-2), and it is applied to the delivered file, never to the monitored A/B. | [hard] | **delivered (2026-12-24; P4-3b `bf40b03`, UI in P4-3c `922a110`)** — A/B reports the delta only: the reference plugin never processes the mix, matched loudness is an attenuation-only gain stage on the reference side (P4-3a), no auto-EQ/auto-limit/target-chasing; the P4-3c UI shows the deltas/gain read-out and offers no auto-match action; mastering LUFS normalisation stays the render stage (FR-MST-2) and is never applied to the monitored A/B; report `ab` is a measurement snapshot only (EPIC9_GAPS §5.6) |

> **Acceptance evidence for R6** is the A/B of the region «Нико - трек 1» of the real
> `lissa-day-041226` session against its `cm` render (−13.6 LUFS / −1.9 dBTP) — see
> [§9](#9-roadmap-epics-09) «Acceptance evidence» and [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.6. Scale
> runs (18-channel synthetic project) are reported separately and never as evidence for the real
> session. `Renders/` created in R6 also completes the FR-CM-4 sub-path.

### 3.14 Boundaries shared by stages R4–R6

These are the standing limits the three stages above must respect. They are **not** new decisions —
each line points at the rule that already owns it — and a stage that violates one is a bug, not a
design choice. Stage **R4b** (§3.15) is bound by the same list: its `MON` path may not enable soft
monitoring, raise the ceiling or bypass the clamp (FR-RTM-13), and it introduces no per-track output
routing.

| Boundary | Owner | Consequence for R4–R6 |
|----------|-------|-----------------------|
| **No bespoke DSP** — EQ/compressor/gate/reverb/saturation/limiter algorithms are not written here; only VST3/LV2/AU plugins, the engine's render-time LUFS/TP stage, and **library components** (`juce::dsp::Limiter`, `te::LoudnessMeter`) are used. | NG9 / FR-MM-2, qualified by FR-LIM-2 (engineering clarification, §12.1) | The limiter is a library/engine component; the loudness meter is the engine's; nothing in R4–R6 adds a DSP module, a dependency or a `NOTICE` entry. |
| **Soft monitoring is manual, headphones-only, never auto-enabled**; the studio output is protected by the **master-plugin limiter** (on = user ceiling, off = hard 0 dBFS; FR-CAP-27, revised 2026-12-10). | FR-CAP-19 / 26 / 27 (P0 incident, 2026-12-08) | No mixer/automation/mastering default may enable soft monitoring, raise the ceiling, disable the off-state 0 dBFS hard limit or leak the limiter into an offline render (FR-LIM-5); there is **one** protection, in the master plugin. |
| **Per-track output routing to arbitrary output pairs is `later`.** | §3.10.7, `R9 записи` (narrowed), plan §9 п.7 | R4 changes the **mix bus**, not the output map: the mix still plays through the studio master (Out 1/2); no per-track device routing is introduced. |
| **No punch-in/out and no loop-recording.** | NG14, FR-REC-7 `[target]`, Epic 8 phase 5 | R4–R6 add no recording feature; takes stay straight-line (concert) or cursor-based (R2b). |
| **A restarted (assembled) take is a plain WAV — no RF64 for merged files > 4 GiB.** | FR-CAP-7 «partial», README «Known limitations» | Mastering reads whatever the session holds; a merged take above ≈ 8.28 h per channel is out of contract and must be reported, not silently resampled or truncated. |
| **Mix reproducibility is best effort, never bit-exact.** | NG10 / FR-MM-3 | R6 promises target **values** (LUFS/TP within NFR-MST-1/2) and a recorded chain, not a sample-identical re-render. |
| **No distribution/checksums/upload in-app; no bundled plugins; no embedded model.** | NG11 / NFR-L-5 / NG12 | Delivery is WAV + report, plus an opt-out verified 320 kbps MP3 companion + ID3v2.3 on mix renders (FR-MST-7/8, D35, ADR 0007); stems/multitrack WAV only; the curated set is documented, never bundled (FR-MM-15, R5); the mentor stays out of the app (R7). |
| **Plugin-parameter automation is limited to effects on tracks/bus/master** (FR-AUT-8 phase 2, P2-2a–2d delivered): clip plugins and instruments are out of v1, the master plugin is read/points/recipe only (no write/`WR`), the pair lane has no `FX` chip, and none of the monitoring limiter or monitoring-path controls is automatable. | FR-AUT-8, FR-MM-6, plan §9 п.13 | R5 fader/pan lanes remain volume/pan only (plus plugin-parameter lanes for track/master effects in P2-2); a clip plugin or instrument whose own automation matters is used with its internal presets. |

### 3.15 Routing matrix — destinations × sources × tap points (stage R4b, planned)

> **Status (2026-12-11): the model half is delivered and the Inputs-row lists have shipped (S1).** In the
> tree: `RoutingModel` (the rules of §3.15.2, `rejected: duplicate-send`), Edit-state persistence, the
> three presets and the input `MON` bus (`7691d63`, `c25ebf8`, `660b3fa`), reviewed through
> `94d5906`/`3c2e925`/`0832ac5` ([`EPIC9_GAPS.md`](EPIC9_GAPS.md) §7.2); and **S1 delivered** —
> `Rec` / `Mon` (+ level) in the Inputs rows with a read-only `IN NN` and the single `Input ▾` on the
> `TRK` row with a thin live routing API (`5a5a04c`, `52dc88a`; the duplicate input-row `-> Track`
> selector was removed in `cb97db9` — FR-RTM-10), whose delta review is still running. **`REC` cells do not feed the take writer yet**
> (recording follows `Arm`/`IN→TRK`; FR-RTM-3, next package). Open: the Monitor panel (S2), the
> overall monitor level (S3), `Monitor` in the track strip (S4), the Routing tab and the `Outputs`
> rename (S5), presets/undo (S6), `TRK→MON` audio and the XR18 acceptance.
> Contract of stage **R4b**
> ([`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md) §3 «Стадия R4b»), inserted **after R4 and before
> R5** with no renumbering of R5–R7 in [§9](#9-roadmap-epics-09). Numbered **FR-RTM-1…17**; no
> existing requirement is renumbered. Owner decisions **D32** (routing) and **D33** (storage)
> ([§12](#12-decisions-baseline-adr-style-table)).
> The stage builds on the delivered per-input machinery (digital trim FR-CAP-25, always-live input
> meters FR-CAP-23, monitor safety FR-CAP-19/26, the output protection FR-CAP-27 — master plugin,
> off = 0 dBFS / on = ceiling), on the
> Inputs/Tracks model of R2b (one input per track, duplicate takes allowed) and on the Epic 3
> routing surface (per-track output assignment, submix folders, cue sends —
> `src/ui/RoutingPanel.{h,cpp}`, labelled **`Outputs`** from the R4b UI package on (earlier
> builds: `Routing`); files and classes keep their names), which it **does not replace**.

#### 3.15.1 Why a matrix — and why it is not the console

The console (Behringer XR18, [§2.5](#25-hardware-notes)) has its own routing surface — In/Out with
the tabs **Input / USB Returns / USB Sends / Ultranet / Aux Out / Main Out** — and *every* send
there picks a **source** plus a **tap point**: `Analog`, `Input`, `Pre EQ`, `Post EQ`, `Pre Fader`,
`Post Fader`. That console matrix decides **what arrives on the 18 USB channels of the Mac**, and
the studio cannot change it: the console is configured on the console (or by whoever runs it), and
the studio must never pretend otherwise.

What the studio *does* own is **what it does with what arrived**: three layers —

- **sources** — `IN 1..N` (a hardware input: name/role + digital trim; N = the device's channel count, 18 on the XR18) and `TRK 1..N` (a track:
  clip + fader/pan); `BUS` (groups) is later;
- **receivers** — `REC` (a file per record channel), `MON` (the performer's monitor bus), `MAIN`
  (the master sum); `EXPORT` is later;
- **rules** — which source may reach which receiver, from which tap point, with which level
  (§3.15.2).

The vocabulary deliberately mirrors the console's so the engineer reasons about both with one
mental model, **but the values are not shared**: the studio never writes to the console
(FR-RTM-15). A silent input is therefore debugged in two steps — first the console's USB Sends
(what got sent to the Mac), then the studio's routing (where the studio took it). The UI says this
once, so nobody hunts for a missing channel in the wrong place.

The matrix is **not** a console emulator and **not** a second mixer: no XR18 In/Out, no Ultranet /
Aux Out / Main Out sends from inside the studio, and faders, pan, mute, solo, plugins and the master
chain stay where they are (§3.11).

#### 3.15.2 Model — sources, receivers, rules

| Rule | Allowed combination | Tap point | Level | Duplicates |
|------|---------------------|-----------|-------|------------|
| **`IN → REC`** | any enabled input → any record channel; **one source per record channel** | `post-trim` only | none — gain is the input **trim** (FR-CAP-25) | an input cannot feed two record channels; a record channel cannot take two inputs |
| **`IN → MON`** | any enabled input → the monitor bus, **any combination** | `post-trim` (input fader **not** applied) / `post-fader` (input fader applied) — **v1: `post-trim` only**, there is no input fader yet (FR-RTM-4) | per source, applied **once** (−60…+6 dB, step 0.5) | the same input appears once in MON (one cell) |
| **`TRK → MON`** | any track → the monitor bus, any combination | `post-fader` | per source | one cell per track |
| **`TRK → MAIN`** | **all** tracks, post-fader/pan, into the master sum + master limiter | `post-fader` | the track fader/pan itself (FR-MX-1/2) | implicit and unique — MAIN is the sum, not a send list |

A source may legitimately feed **different receivers at once** (one input → `REC` and `MON`; one track → `MON` and `MAIN` — headphones and mix are different destinations and hearing both is intended, FR-RTM-4); what
is forbidden is the **same source twice into the same receiver** (FR-RTM-6). Track **input
assignment** (`IN → TRK`, the R2b model) is a different relation and is *not* a send: one input may
be assigned to two tracks (duplicate take), which the rules above do not touch.

#### 3.15.3 Requirements (FR-RTM-1…17)

| ID | Requirement | Priority | Phase |
|----|-------------|----------|-------|
| FR-RTM-1 | **Sources: `IN 1..N` (scaled to the device) and `TRK 1..N`.** `IN n` is a hardware input — its name/role and its digital trim (FR-CAP-25); **N is the device's channel count**: 18 on the XR18, the capture path supports up to 32 (FR-CAP-16), so **18 is the XR18, not a limit** — the list grows with the device and shrinks with it. `TRK n` is a track — a clip plus its fader and pan (FR-MM-5, linked pair as one source). `BUS` (groups) is **not** a source in v1. | [hard] | planned (R4b) |
| FR-RTM-2 | **Receivers: `REC`, `MON`, `MAIN`.** `REC` writes **one file per record channel** (the take writer of §3.10); `MON` is the performer's monitor bus (the software monitor path of FR-CAP-19/26; the Epic 3 cue mixes still apply on top); `MAIN` is the master sum with the master limiter (FR-LIM-1…6). `EXPORT` is a **later** receiver (R6, FR-MST-3), never a hidden v1 cell. | [hard] | planned (R4b) |
| FR-RTM-3 | **Rule `IN → REC`: any input → any record channel, one source per channel, tap `post-trim`.** Every record channel takes exactly one input, and no input feeds two record channels (FR-RTM-6); the tap is `post-trim` — the point after the digital trim and before every fader, pan and mute (FR-CAP-25). The file therefore depends on the trim and on nothing else. | [hard] | planned (R4b) |
| FR-RTM-4 | **Rule `IN / TRK → MON`: any combination, a level per source, one application of gain.** Both inputs and tracks may be monitored together; each monitored source carries its **own level** (−60…+6 dB, step 0.5, FR-RTM-11) and there is one **overall monitor level**. For an input the offered taps are `post-trim` (the input fader is **not** applied; the signal is the trimmed input) and `post-fader` (the input fader **is** applied); for a track it is `post-fader` (FR-RTM-7). In **both** cases the cell's `MON` level is applied **exactly once** on top (FR-RTM-17). **A track may feed `MON` and `MAIN` at the same time — this is intended**: `MON` is the headphones, `MAIN` is the mix, and hearing a backing track while it also plays in the master is a normal monitoring decision, not a bug. **v1 delivery facts (owner decision 2026-12-10):** the input path has **no fader and no FX stage yet**, so an input offers the **single tap `post-trim`** — `post-fader` for an input appears only together with the input fader / FX stage (FR-RTM-7 is unchanged: no two identical choices, no placeholders); and the **`MON` bus is the only path that monitors an input** — the Tracktion **device monitor is not to be used for inputs** (`monitoringEnabled` switches the `MON` bus only, and the take gate mutes it too; since `94d5906` the `configureTracks` pass sets it off unconditionally and a test hook reads the device mode during the pass — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §7.2). The accepted consequence: an input heard in the headphones does **not** pass the FX chain or the fader of the track being recorded. | [hard] | planned (R4b) |
| FR-RTM-5 | **Rule `TRK → MAIN`: all tracks post-fader/pan + master limiter.** MAIN is the sum of every track after its fader and pan (`post-fader`, FR-MX-1/2 laws) through the master chain and the master limiter (FR-LIM-1…6); it is implicit and unique, not a list of sends. The matrix shows it as a read-out; the faders stay in the mixer (§3.11). | [hard] | planned (R4b) |
| FR-RTM-6 | **Duplicates are rejected by the model, not by the UI.** A (receiver, source) pair exists **at most once**: adding an input to a second `REC` channel, or the same source twice into `MON`, is refused by the routing model and reported (`rejected: duplicate-send`), so a script or a headless path cannot bypass it. Track **input assignment** is a different relation: one input on two tracks is allowed (duplicate take, R2b; the UI already carries the `dupe` badge) and is **not** a duplicate send. Two **armed** tracks sharing one input therefore record **two files** and that is **not** a `REC` violation — `REC` is counted per record channel, not per input — so the situation is surfaced as a **warning/badge**, never as an error that blocks the take. | [hard] | planned (R4b) |
| FR-RTM-7 | **Tap points: `post-trim`, `pre-fader`, `post-fader`; `pre-FX`/`post-FX` only with input FX.** `post-trim` — after the trim, before any fader/pan/mute (the `REC` tap). `pre-fader` — immediately before the source path's fader; `post-fader` — immediately after it (for an input that fader *is* the monitor send level). **While the input path has no FX chain, `pre-fader` is the same point as `post-trim`, so the UI offers a single item `post-trim`** — never two identical choices; `pre-fader` appears as its own item only when an input FX stage exists (then it means post-FX / pre-fader). `pre-FX` / `post-FX` are **not offered in v1** — there is no input FX stage; they appear with it, and then as **real** taps, never as placeholders. | [hard] | planned (R4b) |
| FR-RTM-8 | **Level semantics (frozen).** `trim` = **digital record gain** — it changes the recorded file and the (post-trim) input meter (FR-CAP-25). `input fader` = the **Monitor** send level on that input — it never changes the file. `track fader/pan` = the track's contribution to **MAIN**. `master fader` = the overall studio output. One control name never means two things on two paths, and no routing cell silently re-scales a path that already has a fader. | [hard] | planned (R4b) |
| FR-RTM-9 | **Recording is pre-fader and monitor-independent — verifiable.** With `IN → REC` at `post-trim`, **mute/solo, the track faders/pan and the monitor level never change a recorded sample**: a take recorded with monitoring off, the track muted and the monitor at −∞ is **byte-identical** to one recorded with monitoring on and the fader at unity from the same input. This is an acceptance test (sha256 of the WAV or a bit-compare of decoded samples), not an aspiration; the UI states that a recording cannot be «ridden» with a fader — level is set by trim. | [hard] | planned (R4b) |
| FR-RTM-10 | **Lists are the primary UI.** In the **Inputs** row: a **read-only `IN NN`** (the physical device channel this row *is* — it chooses nothing), the role, `Rec` (checkbox), `Mon` (toggle + level), plus `Arm`, trim, meter and `CLIP`. In the **track row**: `TRK N` + the editable name and the **single `Input ▾`** (any enabled input, `None` to unbind; **the same input on two tracks is allowed** — duplicate take), plus `New track from this input`, the track fader/pan and `Arm`. *(The arrows and `▾` are documentation shorthand for placement and drop-downs; UI strings go through the EN/RU catalogue — EN labels are ASCII `Rec`/`Mon`, RU translations live in `src/ui/UiTranslationsRu.cpp`; the input drop-down renders the current input as `IN NN <role>` / `None`; `tools/check_ui_ascii.py --i18n`.)* **Duplicate selector removed (owner decision 2026-12-11):** the Inputs row used to carry its own `→ Track ▾`, which duplicated `Input ▾` and let one relation be edited from two sides; it is gone — the IN→TRK relation is edited in **one place**. Every routing action of v1 is reachable from a list control; no action requires the matrix tab. | [hard] | planned (R4b) |
| FR-RTM-11 | **A compact «Monitor» panel (Audacity-like).** A list of everything in the headphones — monitored **inputs and tracks** — with **level and a separate mute per source** plus one **overall level**, so the cue mix is built without leaving the working view. Ranges are fixed: per-source level and the overall level are **−60 … +6 dB, step 0.5** (the bottom is a mute detent; the per-source **mute** is a separate control, not the level detent). The panel is a view of the `MON` sends, not a third state: values edited here and in the lists/matrix are the same values. | [hard] | planned (R4b) |
| FR-RTM-12 | **The «Routing» tab is the matrix — for overview and bulk edits.** Three tables — **`Record` / `Monitor` / `Master`** (the human labels of `REC` / `MON` / `MAIN`) — with rows = sources, **coloured tap dots** (`post-trim` **green**, `pre-fader` **yellow**, `post-fader` **blue** — the XR18 colour language) **+ a legend at the bottom of the panel**, a **default tap** field, and **presets** (`Concert 18ch`, `Overdub 1 mic`, `Board L/R`) that can be saved and loaded (FR-RTM-14). The tab is for seeing the whole map at once, switching presets and making bulk changes; it never replaces the lists (FR-RTM-10) and draws nothing on the timeline. | [hard] | planned (R4b) |
| FR-RTM-13 | **Monitor is never automatic; speaker output is confirmed; a take is never interrupted.** Enabling a `MON` cell or raising its level configures the graph but does **not** turn monitoring on: the monitor path stays off until the engineer turns it on explicitly, and on open no persisted state re-enables it (FR-CAP-19/26). Routing `MON` to the built-in speakers requires the explicit confirmation with the acoustic-loop warning (the existing in = out guard); Monitor stays **headphones-only** by default. Applying a routing change never restarts the transport, stops a take or truncates a file (FR-CAP-24) — during a pass the intent is queued and applied after it. | [hard] | planned (R4b) |
| FR-RTM-14 | **State, persistence, presets — the Edit is the source of truth.** The sends are **`routing.sends[]`** — a list of `{receiver, source, tap, levelDb, enabled}` — persisted **as an Edit-state custom ValueTree property** inside `session.tracktionedit` (FR-CM-4); `<cm-project>/studio/notes.json` holds a human-readable **audit copy** (sends, preset used, timestamp) and is **never** the source of truth — if the two disagree, the Edit wins and the audit copy is rewritten (no sidecar-driven state, D33). A missing audit copy never blocks opening. A **preset** is a named set of sends only — `Concert 18ch`, `Overdub 1 mic`, `Board L/R` built in (user presets stored with the studio state), applied as data, one undoable action. `Board L/R` is **two mono tracks plus a link pair** (`board_l`/`board_r`), **not** a stereo track: the cm contract is one file per channel and a preset never re-shapes tracks — **pairs are a separate entity** the preset does not create. Nothing is written into `record.json`, `audiofiles/`, the journal or the cm project (FR-CM-3). | [hard] | planned (R4b) |
| FR-RTM-15 | **The studio never writes to the console.** The routing layer has **no** OSC/MIDI/network output: it never changes XR18 In/Out, never sets Ultranet / Aux Out / Main Out sends, never touches remote gain or phantom power and never rewrites the console's scene. The console's **USB Sends tap** decides *what reaches the Mac*; the studio decides only *what it does with what arrived*. This is stated in the UI (one line through the EN/RU catalogue, e.g. "Console sends set what reaches the Mac; this panel sets what the studio does with it"; UI source stays ASCII except `src/ui/UiTranslationsRu.cpp`, `tools/check_ui_ascii.py --i18n`). | [hard] | planned (R4b) |
| FR-RTM-16 | **Defaults, validation, cost.** Fresh session: `IN → REC` — every enabled input on its own record channel, `post-trim`; `MON` — all cells off / −∞; `MAIN` — all tracks, `post-fader`. A receiver with no sources is **legal** (silence) and never an error; `REC` on a track-only session is empty rather than invalid. Routing edits and preset applications run on the message thread with **no allocation, lock or I/O on the audio callback** (NFR-P-5), and the routing layer introduces **no per-track routing to arbitrary XR18 output pairs** (§3.10.7, `later`). | [hard] | planned (R4b) |
| FR-RTM-17 | **One application of gain (invariant, tested).** The path from source to `MON` applies **exactly one** level: with tap `post-trim` the signal is the trimmed input and the input fader is **not** applied; with tap `post-fader` the input fader **is** applied; in both cases the cell's `MON` level is applied **once** on top — never twice, never zero times. The same rule holds for a track source: `post-fader` uses the track fader once, and the cell level is the monitor send on top. A headless test measures the `MON` output at unity and at −6 dB for each tap and asserts the expected gain (no double gain, no silent bypass); the `REC` path is unaffected (FR-RTM-9). | [hard] | planned (R4b) |

#### 3.15.4 UI surfaces — lists first, matrix for overview

| Surface | Purpose | Must have |
|---------|---------|-----------|
| **Inputs rows / track strips (lists)** | the everyday workflow: assign an input to a record channel, to a track, to the monitor | Inputs row: read-only `IN NN`, `Rec`, `Mon` (+ level); track row: `TRK N`, the single `Input ▾`, `New track from this input`, fader/pan, `Arm` (FR-RTM-10). The `IN → TRK` choice exists **only** in the track row (duplicate `→ Track ▾` removed, owner decision 2026-12-11) |
| **Compact «Monitor» panel** | build the headphone mix while working | every monitored input and track, level + mute per source, overall level (FR-RTM-11). **Surface (owner decision 2026-12-10): a non-modal overlay opened by the `Monitor` button** — not a column and not a tab; the working view stays on screen |
| **«Routing» tab (matrix)** | see the whole map, bulk edits, presets | `Record` / `Monitor` / `Master` tables, coloured tap dots + legend, default tap, presets `Concert 18ch` / `Overdub 1 mic` / `Board L/R`, save/load (FR-RTM-12, FR-RTM-14) |

**Naming (owner decision 2026-12-10).** The name **`Routing`** belongs to the matrix tab above. The
existing Epic 3 overlay — `src/ui/RoutingPanel.{h,cpp}`, heading «Routing & Cue Mixes», action-row
button `Routing` — is renamed **`Outputs`** (heading **«Outputs, Submixes & Cues»**), a change that
ships with the **R4b UI package**; until it lands, every build still shows `Routing`. It keeps its
content (per-track hardware output, submix folders, cue mixes) and only the visible label changes;
**files and classes are not renamed**. UI strings live in the EN/RU catalogue (`TextKey`/`tr`); UI
source stays ASCII except the single allowlisted `src/ui/UiTranslationsRu.cpp` (`tools/check_ui_ascii.py --i18n`).

A cell in the matrix carries the enable toggle, the tap selector (where more than one tap is
offered) and the level (`MON` only). Illegal cells are **absent** (an input never appears under
`Master`), and the `Master` table is a read-out of the mix routing, not a second set of faders. The
default view fits 18 inputs × 3 receivers without horizontal scrolling at the minimum supported
window.

> **Acceptance hook (R4b).** «The file does not depend on the monitor or the faders»: the same input
> recorded twice — monitor off + track muted + fader at −∞, and monitor on + fader at unity —
> produces byte-identical WAVs (FR-RTM-9); the same source twice into one receiver is refused by
> the model (`duplicate-send`, FR-RTM-6); a routing change during a pass does not stop or truncate
> the take (FR-RTM-13); `routing.sends[]` round-trips through save/open, presets apply and the audit
> copy appears in `studio/notes.json` (FR-RTM-14); the console is untouched — no OSC traffic leaves
> the studio (FR-RTM-15). Checklist: [`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md) §6 «R4b»,
> [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4b.

#### 3.15.5 Boundaries of stage R4b

- **Out of v1:** `Ultranet`, `Aux Out` and `Main Out` sends **from the studio**, `BUS`/group
  sources, FX returns, and `pre-FX`/`post-FX` taps (they arrive with an input FX stage,
  FR-RTM-7).
- **Not in R4b:** loudness metering and LUFS/true-peak targets (R6, FR-MST-1/2); per-track routing
  to arbitrary **XR18 output pairs** (§3.10.7, `later`); MIDI/OSC control of the routing (FR-RTM-15).
- **Unchanged:** the Epic 3 `RoutingPanel` (track output, submix, cue sends — labelled
  **`Outputs`** from the R4b UI package, `Routing` before that, §3.15.4) and the mixer of
  [§3.11](#311-mixer--strips-metering-and-the-master-limiter-stage-r4-planned); the routing layer
  composes with them and does not duplicate their controls.

---

## 4. Non-Functional Requirements

### 4.1 Performance

| ID | Requirement | Type |
|----|-------------|------|
| NFR-P-1 | Support up to **16 tracks** in a session. | [target] (hard top-end for v1 design) |
| NFR-P-2 | Run up to **~32 plugins** simultaneously within the performance target hardware. | [target] |
| NFR-P-3 | Monitoring (round-trip) latency **< 10 ms** on blessed hardware at 48 kHz with a small, stable buffer. | [target] |
| NFR-P-4 | No audio dropouts (xruns) during recording under the specified load on blessed hardware. | [hard] |
| NFR-P-5 | Deterministic real-time audio thread — no allocations/locks on the audio callback path. | [hard] (engineering rule) |
| NFR-P-6 | UI remains responsive during recording; UI work never blocks the audio thread. | [hard] |

> **Target vs hard:** NFR-P-1/P-2/P-3 are *targets* over agreed thresholds. NFR-P-4/P-5/P-6 are
> engineering hard requirements and are testable. The reference machines are **resolved** (decision
> D21): an Apple Silicon Mac with 16 GB RAM and an Ubuntu x86_64 machine with 16 GB RAM, using a 4-in
> class-compliant USB interface ([§10.9](#109-decisions--open-questions)).

> **Mixing & mastering envelope (planned).** The mix/master role is measured on a **synthetic
> 18-channel, 56-minute** concert session generated as a load fixture (above NFR-P-1's 16-track
> *tracking* figure); the **real** acceptance session is `lissa-day-041226` — **4 mono channels ×
> 55:45** at 48 kHz, used for correctness and usability. Responsiveness targets are in
> [§4.8](#48-mixing--mastering-responsiveness-sla) (NFR-MM-1…4); the mixer/metering and mastering
> bounds are **NFR-MX-1…3** / **NFR-MST-1…2** in
> [§4.10](#410-mixer-metering-and-mastering-accuracy-nfr-mx-nfr-mst--planned). NFR-P-1 is unchanged as
> the recording-era target.

### 4.2 Audio format

| ID | Requirement |
|----|-------------|
| NFR-A-1 | Record/export at **24-bit**. |
| NFR-A-2 | Sample rate: **44.1 kHz or 48 kHz default; up to 96 kHz** supported. |
| NFR-A-3 | Internal processing in **float32**, regardless of file bit depth. |
| NFR-A-4 | Default session: **48 kHz / 24-bit** (matches Maonocaster and typical interfaces). |

### 4.3 Platform support

| ID | Requirement |
|----|-------------|
| NFR-OS-1 | **macOS 12+** (Monterey and newer). Audio backend: **CoreAudio**. |
| NFR-OS-2 | **Ubuntu 24.04+** (and compatible). Audio backend: **ALSA `hw` directly** (see [§5.3](#53-audio-io-abstraction)). |
| NFR-OS-3 | Windows: **not a v1 target**; possible support **after v1** (low-priority future consideration, not permanently excluded; see [§10.9](#109-decisions--open-questions)). |

### 4.4 Reliability

| ID | Requirement |
|----|-------------|
| NFR-REL-1 | Crash-safe capture: recorded audio already written to disk remains usable after a crash. |
| NFR-REL-2 | Crash recovery on restart (see FR-PRJ-3). |
| NFR-REL-3 | Plugin crashes during **scan** must not crash the host (out-of-process scan). |
| NFR-REL-4 | Plugin crashes at **runtime** should not take down the whole app if avoidable; hosting runs **in-process** (no sandboxing), so this is best-effort (see [§10.6](#106-risk--plugin-scan--runtime-crashes), decision D23). |

### 4.5 Device-agnostic I/O

| ID | Requirement |
|----|-------------|
| NFR-IO-1 | Operate with **1..N input channels** and any supported output count; never assume a fixed channel count. |
| NFR-IO-2 | Enumerate devices and channels; let the engineer map any input to any track. |
| NFR-IO-3 | Handle hot-plug / device disappearance gracefully; surface clear errors (see FR-MON-5). |
| NFR-IO-4 | **Linux: ALSA `hw` directly, no fallback** — if the device is busy (e.g. held by PipeWire), surface a clear error; do not silently fall back to another backend. |
| NFR-IO-5 | Do not assume vendor control panels/mixers exist (they often do not on Linux); cue mixes are **software**. |

### 4.6 Maintainability & reproducibility

| ID | Requirement |
|----|-------------|
| NFR-M-1 | C++20, CMake (**≥ 3.22**). |
| NFR-M-2 | Dependencies pinned to **exact commits** (JUCE, Tracktion Engine) as git submodules. |
| NFR-M-3 | Single-command local build and identical CI build. |
| NFR-M-4 | Build artifacts reproducible enough to satisfy AGPL Corresponding Source obligations. |

### 4.7 Licensing compliance

| ID | Requirement |
|----|-------------|
| NFR-L-1 | Top-level license is **AGPLv3**. |
| NFR-L-2 | Every release tag ships Corresponding Source (the tag itself) + license texts + NOTICE. |
| NFR-L-3 | Contributions require **DCO sign-off** (no CLA). |
| NFR-L-4 | Third-party inventory maintained; no GPLv2+-only or commercial-only components pulled in (RubberBand, Elastique, etc. excluded). |
| NFR-L-5 | Ship the **host only** — do not bundle proprietary or GPL plugins in the installer. |
| NFR-L-6 | An **LGPL** component (LAME 3.100, LGPL-2.0-or-later / `gain_analysis` LGPL-2.1-or-later) is shipped **only as a separate shared library linked dynamically** (`libmp3lame.0.dylib` / `libmp3lame.so.0`), never statically or embedded; the artifact carries the licence texts + `NOTICE` entry, and the repository ships a **relink/replace guide** (`docs/REBUILD_WITH_LAME.md`) and a bundle check (`scripts/check-lame-bundle.sh`). Verbatim texts: `LICENSES/LAME-LGPL-2.0.txt`, `LICENSES/LGPL-2.1.txt`, `LICENSES/LAME-LICENSE-NOTE.txt`; the decoder (`mpglib/`, GPL) and `frontend/` are **excluded** (`HAVE_MPGLIB` undefined). The bundle check runs in **CI** since 0.1.9 (`.github/workflows/ci.yml`, build on macOS/Linux + asan job; merge `d12f43c`, `EPIC9_GAPS.md` §5.4z15); the CI step itself has not yet been observed in a real Actions run (locally/YAML verified). |

### 4.8 Mixing & mastering responsiveness (SLA)

> **Status: stage R3 is in progress — the zoom/view work and the benchmark harness are in, the SLA
> numbers are not.** The numbers below are measured on a **synthetic 18-channel, 56-minute project at
> 48 kHz** generated by the integration harness — a **load fixture**, not the real concert (18 is the
> XR18's input count and the size of the stress test). The **real** session is `lissa-day-041226` —
> **4 mono channels × 55:45 at 48 kHz** (`mic_1, mic_2, room_l, room_r`, one region «Нико - трек 1»);
> it is the fixture for correctness and usability, never for the 18-channel SLA. The envelope below is
> the acceptance target of stage R3, **not** current behaviour. `--bench-project` exists since
> 2026-12-08 and measured, on a **generated 18-channel project** on the Linux box: open **216 ms**,
> first sound **19.9 ms**, the view span stable while the session grows, 1000 zoom operations in
> **0.041 ms** (view-function maths, not rendering). The **56-minute fixture has not been generated**,
> so NFR-MM-1…4 are **not accepted** — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.3.

| ID | Requirement | Type |
|----|-------------|------|
| NFR-MM-1 | Opening that session to a **playable** state (audio graph ready, transport can roll) takes **≤ 10 s**. | [hard] |
| NFR-MM-2 | **First audio** after the open command takes **≤ 2 s**. | [hard] |
| NFR-MM-3 | **Zoom and scroll** keep **60 fps** at that session size. | [hard] |
| NFR-MM-4 | Waveform/peak scanning **never blocks the UI thread** and shows a **visible progress** indication until the visible material is ready. | [hard] |
| NFR-MM-5 | **A/B acceptance** against the frozen `cm` reference master: integrated loudness within **±0.3 LU** and true peak **≤ the reference ceiling** (reference render measured at **−13.6 LUFS / −1.9 dBTP**). | [target] |

> NFR-MM-3/NFR-MM-4 depend on the Epic 8 waveform (phase 2) and timeline-zoom (phase 4) work, see
> [§9](#9-roadmap-epics-09). The numbers are **not yet measured** on the 18-channel load fixture.

### 4.9 Recording soak parity & gate

> **Status: R2-A delivered; the gate is not passed and neither soak has been run.** These are the
> **switch-gate** criteria for making the studio the production concert recorder. Until both runs
> pass, live concerts stay on `cm-record` (D31, [ADR 0005](adr/0005-recorder-switch-gate.md)). The
> recorder side of the criteria is implemented (journal flush ≤ 2 s, preallocation, disk guard,
> device-loss stop, equal channel lengths) — what is missing is **evidence**: Soak A/B, the RF64
> drill and the `kill -9` drill are **not run** ([`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.1). Sizes are
> computed from **0.46 GiB per channel-hour** at 24-bit/48 kHz mono and must be confirmed by the run.

| ID | Requirement | Type |
|----|-------------|------|
| NFR-CAP-1 | **Soak A — 2 h × 18 channels** at 48 kHz/24-bit: **0** xruns, **0** lost frames, all 18 channels with equal frame counts, `cm-record verify` exit 0, `cm-record repair` (dry run) clean. | [hard] |
| NFR-CAP-2 | **Soak B — 3 h × 32 channels**, same conditions (≈ 44 GiB written). | [hard] |
| NFR-CAP-3 | RT rule on the capture path: no allocation/lock/I-O/logging on the audio callback; the writer thread never blocks the audio thread (same rule as NFR-P-5). | [hard] |
| NFR-CAP-4 | Audio **and** journal are flushed at least every **2 s**, so the worst-case data loss window is bounded by one flush (cm parity). | [hard] |
| NFR-CAP-5 | After `kill -9` mid-session, re-opening restores **all** channels with no loss beyond the last flush window, **without** external tools (FR-CAP-14); `cm-record verify` then reports the same lengths. | [hard] |

**Gate (D31):** both soaks green **and** a `kill -9` + runtime-recovery drill green ⇒ stage R2 may
be used for live concerts. Before that, the studio records **training** sessions only ("double
path": the studio writes in parallel, `cm-record` remains the production capture).

> **Not part of the gate:** the RF64 path. A 3-hour session at 24-bit/48 kHz never reaches the
> 4 GiB per-file threshold (≈ **8.28 h per channel**), so RF64 is exercised by a separate long-run
> drill (≥ 9 h on one looped channel pair), not by the two soak protocols. `WavRepair`'s RF64 gap
> (FR-CAP-8) must be closed before *any* long session is trusted.
>
> Protocol, metrics and the sign-off table: [`docs/RECORDING_SOAK.md`](RECORDING_SOAK.md).

### 4.10 Mixer, metering and mastering accuracy (NFR-MX, NFR-MST) — planned

> **Status: planned — no number in this section has been measured.** These are the non-functional
> bounds of stages **R4** ([§3.11](#311-mixer--strips-metering-and-the-master-limiter-stage-r4-planned))
> and **R6** ([§3.13](#313-mastering-delivery-and-reference-ab-stage-r6-planned)). They are measured
> on the **synthetic 18-channel, 56-minute** load fixture at 48 kHz — the same fixture as
> [§4.8](#48-mixing--mastering-responsiveness-sla) — never on the 4-channel `lissa-day-041226`
> session, which is the correctness/usability fixture. A number from the 4-channel copy may not be
> presented as 18-channel evidence.

| ID | Requirement | Type |
|----|-------------|------|
| NFR-MX-1 | With **18 stereo-capable strips + master** at 48 kHz (512-sample block), the mix graph runs for **10 minutes without an xrun**, and UI frame time stays **p95 ≤ 16.7 ms** while all meters are live, the master chain has up to **4** inserts and the limiter is engaged. | [hard] |
| NFR-MX-2 | Metering never allocates on the audio thread and never blocks it: the pump runs at **20–30 Hz** on the message thread, reads a fixed number of atomic readings per tick, and a repaint of 18 strips + 18 lane mini-meters + the `IN`/`MASTER` panel stays inside the NFR-MX-1 frame budget (NFR-P-5, NFR-P-6). | [hard] |
| NFR-MX-3 | Mixer/limiter state (fader, pan, mute, solo, chain order, limiter on/ceiling) survives save → open → relocation with **no audible level change** (±0.1 dB on a fader round-trip) and no re-ordering of the master chain. | [hard] |
| NFR-MST-1 | **Loudness accuracy.** The master meter's integrated LUFS agrees with `ffmpeg -af ebur128` within **±0.2 LU**, and true peak within **±0.3 dB**, at **44.1 and 48 kHz**. The delivered master hits the render target within **±0.3 LU** of `normaliseToLevelDb` and its true peak stays **≤ `truePeakCeilingDb`**. | [hard] |
| NFR-MST-2 | **Settings reproducibility.** Two renders of the same session with the same settings and the same plugin versions land within **±0.3 LU** / **±0.3 dB TP** of each other (bit-exactness is explicitly *not* required — NG10); a render with different targets differs measurably, proving the targets are actually applied. | [target] |

> NFR-MST-1/MST-2 subsume nothing: NFR-MM-5 remains the **A/B acceptance** against the frozen `cm`
> reference, and the A/B deltas of FR-AB-3 are reported against it.

---

## 5. Architecture

### 5.1 Stack summary

| Layer | Choice | Notes |
|-------|--------|-------|
| Language | **C++20** | Required by Tracktion Engine. |
| Build system | **CMake ≥ 3.22** | Single top-level build; submodule deps. |
| Engine | **Tracktion Engine** | Multitrack audio, clips, comping, MIDI, automation, render/export, plugin hosting. **No UI.** |
| Framework / UI toolkit | **JUCE 9** | `juce_gui_basics` components; audio device I/O; plugin hosting. |
| UI | **JUCE GUI** (from scratch) | Tracktion provides no UI — this is the main project cost. |
| Plugin formats | VST3, LV2 (on by default, opt-out), AU (macOS) | No CLAP (NG4); no VST2 (D24). |
| Time-stretch/pitch | Signalsmith Stretch / SoundTouch | Free libraries only (NG5). |
| Project format | Tracktion native | + autosave + crash recovery. |

### 5.2 High-level data flow

```
                         ┌────────────────────────────────────────────┐
                         │                 JUCE GUI                    │
                         │  (arrangement / mixer / transport / dialogs)│
                         └───────────────┬────────────────────────────┘
                                         │ commands (message thread)
                                         ▼
              ┌──────────────────────────────────────────────────────┐
              │                  Edit / Engine model                   │
              │         (Tracktion Engine: Edit, Tracks, Clips)        │
              └───────────────┬───────────────────────┬──────────────┘
                              │                        │
                    audio graph changes         plugin graph
                              │                        │
                              ▼                        ▼
              ┌────────────────────────┐   ┌──────────────────────────┐
              │   Audio Graph (RT)      │   │  Plugin Host              │
              │  tracks→buses→master    │   │    VST3 / LV2 / AU        │
              └───────────┬─────────────┘   └──────────────────────────┘
                          │
                          ▼
              ┌────────────────────────┐
              │  DeviceManager / I/O    │
              │  CoreAudio | ALSA hw    │
              └───────────┬─────────────┘
                          │
                          ▼
                 ┌──────────────────┐
                 │  Audio Hardware   │
                 └──────────────────┘
```

### 5.3 Audio I/O abstraction

- **macOS:** JUCE **CoreAudio** backend. JUCE 9 rewrote macOS CoreAudio to use Apple's aggregate
  device API (multi-device), which is relevant for multi-interface setups.
- **Linux:** **ALSA `hw` directly**. There is **no native PipeWire backend in JUCE** (JUCE 9 offers
  ALSA + JACK only). This is a settled decision (NG/decision 7): open the ALSA `hw` device directly
  with **no fallback**. Consequence: if PipeWire (or another client) already holds the device, the
  open fails with `EBUSY`, and the app must **surface a clear error** (FR-MON-5) rather than falling
  back. The owner accepts this tradeoff. JACK is not the default path.
- **I/O model:** enumerate devices → user selects device + input/output channel ranges → engine binds
  any 1..N channels. No assumption of stereo.
- **Latency:** engineer selects buffer size; the app displays estimated round-trip latency. Target
  < 10 ms monitoring on blessed hardware (NFR-P-3).

> **Design note:** Because the whole I/O layer is channel-count-agnostic, the Maonocaster's stereo
> mixdown is simply the 2-channel case, and a 4/8-in interface is the N-channel case — no separate
> code path.

### 5.4 Audio graph

- Built and owned by Tracktion Engine's `Edit` / track hierarchy.
- **Node types (conceptual):** input node → track (with plugin chain) → bus/group → master →
  output.
- **Threading:** control changes from the message thread are applied to the graph without blocking
  the audio thread (RT-safe handoff). No allocations/locks on the audio callback (NFR-P-5).
- **Monitoring path:** armed input tracks are summed into software cue/monitor mixes (Epic 2 basic;
  per-performer software cue mixes via aux-send → aux-return → output-to-device in Epic 3); latency
  budget is tracked end-to-end.

### 5.5 Plugin host

- Hosting is provided through JUCE's plugin facilities, surfaced by Tracktion Engine.
- **Formats:** VST3 (default), LV2 (**on by default** — `RAW_RADIO_STUDIO_ENABLE_LV2=ON` maps to `JUCE_PLUGINHOST_LV2=1`; opt out with `-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF`), AU (macOS only).
  **No CLAP.** **No VST2** — VST2 hosting is not shipped in releases (decision D24).
- **Scanning:** must be **out-of-process** to survive crashes
  (`PluginScanHelpers::PluginScanChildProcess`). A crashed scanner must not crash the host.
- **Hosting:** runs **in-process** — no out-of-process sandboxing of hosted plugins (decision D23).
  A plugin that crashes at runtime may therefore affect the host; this is accepted.
- **State:** plugin states serialized into the Tracktion project.
- **Legal:** hosting via public APIs (VST3/LV2/AU) is not a derivative work (see [§7.4](#74-plugin-hosting-position)).
  Ship the **host only**; do not bundle plugins.

### 5.6 Project format & persistence

- **Tracktion native format** is the canonical project representation.
- **Autosave:** periodic, non-destructive snapshots (configurable interval) in addition to manual
  saves.
- **Crash recovery:** on launch, detect unclean shutdown (lock/sentinel file) and offer to recover
  the most recent autosave (Epic 7; basic safeguards from Epic 1).
- **Audio files:** takes written incrementally (crash-safe); project references them
  non-destructively.

### 5.7 Module layout (proposed)

> This is a proposed structure for Epic 0; it is a *plan*, refined as implementation proceeds.

```
raw-radio-studio/
├── CMakeLists.txt                 # top-level build
├── cmake/                         # toolchain, options, helper modules
├── modules/                       # in-repo C++ modules (JUCE-style)
│   ├── studio_core/               # app model, session, project persistence
│   ├── studio_audio/              # device I/O, graph setup, monitoring, cue mixes
│   ├── studio_recording/          # arm/record, take mgmt, crash-safe writers
│   ├── studio_mixer/              # mixer model, routing, meters
│   ├── studio_plugins/            # plugin host, scanning (out-of-process)
│   ├── studio_editing/            # clips, comping, fades, time-stretch
│   └── studio_ui/                 # JUCE GUI: arrangement, mixer, transport
├── app/                           # application target(s), main entry point
├── third_party/
│   ├── tracktion_engine/          # git submodule (pinned commit)
│   └── JUCE/                      # git submodule (pinned commit)
├── docs/                          # this spec + other docs
├── .github/workflows/             # CI
├── LICENSES/                      # AGPLv3 + dependency license texts
├── NOTICE                         # third-party inventory + attribution
├── DCO                            # Developer Certificate of Origin text
└── CONTRIBUTING.md                # DCO sign-off process
```

### 5.8 Pinned dependency strategy

Resolved in Epic 0. Both dependencies are git submodules pinned to **exact commits**; no floating
branch is used in CI or release builds.

- **JUCE**: git submodule → upstream `juce-framework/JUCE`, pinned to the **release tag `9.0.3`**
  (commit `be29c81492b6151c8ea8d14c840e1311963b3a83`) — **not** the `develop` branch.
- **Tracktion Engine**: git submodule → upstream `Tracktion/tracktion_engine`, pinned to an exact
  `develop` commit `2d2d452fd0336805cadb78268436e83b4a9f68e6` (`VERSION.md` = `3.5.0`; latest tagged
  GitHub release is still `v3.2.0`). Integrated as JUCE modules compiled against *our* pinned JUCE.
- **Non-recursive submodules:** submodules are initialised **non-recursively**
  (`git submodule update --init`, not `--recursive`). Tracktion Engine's nested `modules/juce`
  submodule is intentionally **not** initialised: its URL is an SSH URL (`git@github.com:…`),
  unusable on CI runners, and its pin is fixed by Tracktion's tree. We pin JUCE independently
  (see the studio repo's `DEPENDENCIES.md`).
- **Compatibility:** JUCE 9.0.3 + Tracktion Engine 3.5.0 verified compatible in Epic 0
  ([§10.3](#103-risk--open-question--juce-9--tracktion-engine-compatibility)); documented fallback
  is JUCE **8.0.13** (upstream's own nested pin).
- Time-stretch libraries pinned similarly when adopted: **Signalsmith Stretch**
  is a git submodule pinned to tag `1.1.0` (commit `44c8f865`); see
  [`DEPENDENCIES.md`](../DEPENDENCIES.md) / OQ-2.

### 5.9 concert-master session import (delivered, Epic 9 R1)

- **File-based, read-only, one-way.** The studio reads a **concert-master project directory**; it
  never writes into it except under `<cm-project>/studio/`. There is no service, socket or API
  between the two products (NG1 unaffected).
- **What is read** (paths verified against the `cm` project layout, its `docs/PROJECT_LAYOUT.md`):
  - `raw/recording.json` — the `record.json` **v3** snapshot (`channels[]`, `format`, `edits.markers`,
    `edits.clips`). v2/v1 are out of scope.
  - `raw/tracks/<NN>_<role>.wav` — one **mono** WAV per channel, **already timeline-flattened** by
    `cm import --recording`; this is the audio the studio opens (so clips are not re-applied).
  - `session.json` — slug / concert title / provenance, displayed read-only.
- **What is written**: `<cm-project>/studio/session.tracktionedit`,
  `<cm-project>/studio/notes.json` (per-region notes/status sidecar), `<cm-project>/studio/Renders/`.
- **Mapping**: `channels[]` → mono tracks; `edits.markers[kind=point]` → markers;
  `edits.markers[kind=region]` → named regions (`frame`..`endFrame` ÷ 48 000 s);
  a `*_l`/`*_r` role pair → a linked mono pair (FR-CM-6).
- **Change detection**: a newer marker set is offered as a markers-only re-import (FR-CM-5); the mix
  is never rewritten implicitly.
- **Contract owner**: requirements **FR-CM-1…7** in [§3.9.2](#392-concert-master-session-import-contract);
  ADR [`docs/adr/0002-cm-session-import.md`](adr/0002-cm-session-import.md).

### 5.10 Concert capture path (delivered, Epic 9 R2-A)

> **As built (R2-A1/A2), which differs from the original plan.** The studio does **not** add its own
> writer thread or its own containers: the take audio is written by the engine's existing audio-file
> writer, and the studio's module (`src/studio/ConcertRecording.{h,cpp}`) steers the file name and
> does message-thread bookkeeping only — nothing is added to the audio callback. The journal is
> written and flushed (≤ 2 s) but **not replayed**: runtime recovery from the journal is still open
> ([`EPIC9_GAPS.md`](EPIC9_GAPS.md) §4.2 п. 1).

- **Threads.** The audio thread stays untouched by this feature: the engine writes the take files as
  before, and a session-lifetime `AudioIODeviceCallback` (`Session::InputTap`) only stores atomics
  for the per-channel meters (FR-CAP-6/23). All concert bookkeeping — segment tracking, journal
  ticks, hashes, assembly — runs on the message thread (10 Hz timer), and the whole-file digests are
  computed either in a background pass after the take or synchronously when a headless run asks for
  it.
- **Container is JUCE's.** `juce::WavAudioFormatWriter` writes the files and performs the automatic
  RIFF → RF64 switch above 4 GiB. The studio owns the *session contract* — layout, journal,
  durability policy, segment assembly — not a muxer (FR-CAP-7/8). A take that had to be restarted
  after an engine rebuild is assembled into a fresh canonical **WAV** (plain 32-bit header): there is
  no RF64 path for the assembled file (FR-CAP-7 «partial»).
- **Session directory** mirrors `cm-record`: `<root>/<slug>/{record.json, journal.jsonl,
  audiofiles/NN_<role>.wav}`; `logs/` is not created (FR-CAP-1 «partial»), everything else is what
  `cm-record status|verify|repair` and `cm import --recording` expect.
- **Durability.** The journal (`header`, `frames` every ≤ 2 s, `xrun`, `take.restarted`,
  `take.gap`, `device.lost`, `stop`) is flushed every tick; `flushAndSync()` fsyncs the take inodes
  on stop and on device loss; the engine's ~1 Hz header finalisation keeps a growing take a readable
  WAV at any instant (FR-CAP-9/12/15).
- **Segments and equal lengths.** A mid-take engine rebuild is detected, the take is restarted into a
  new segment, the lost window is journalled and the already-written audio is kept through a
  hard-link twin. At finalisation every channel is capped at the **shortest** channel's frame count
  (trim, never zero-pad) so the session has one length (FR-CAP-11).
- **Verification is external**: no analyser is linked in; `cm-record verify|repair` is run by the
  operator (the in-app wrapper is not implemented, FR-CAP-14 «partial»).
- **Device binding** is unchanged from §5.3: one input device, all of its channels, one clock; a
  device that disappears triggers a clean stop with `degraded`/`device-lost` (FR-CAP-20/21).

---

## 6. UI / UX

### 6.1 Paradigm — tracking-first

The UI follows a **Reaper/Ardour-style tracking DAW** paradigm: a single arrangement timeline is the
center of gravity, with a mixer alongside and a transport always accessible. The engineer's loop
(arm → monitor → record → review → export) is the primary flow. Everything is built from **JUCE GUI**
components; Tracktion Engine supplies no UI.

### 6.2 Screen inventory

| Screen / area | Purpose | Phase |
|---------------|---------|-------|
| **Transport bar** | Play/stop/record, position, tempo, metronome, latency/buffer indicator. | Epic 1 |
| **Arrangement view** | Tracks as lanes; clips on a timeline; playhead; arm/solo/mute per track. | Epic 1 (minimal) → Epic 4 |
| **Input / device panel** | Select audio device, buffer size, sample rate, channel mapping per track. | Epic 1 |
| **Monitor / cue panel** | Configure monitoring and per-performer cue mixes (software). | Epic 1 basic → Epic 3 (basic UI — the panel is labelled `Outputs` from the R4b UI package, `Routing` in earlier builds; send matrix pending) |
| **Mixer view** | Faders, pans, mutes, solos, sends, meters, plugin slots. | Epic 2/3 → Epic 9 **R4** (stereo L/R meters, link-pair strips — §3.11) |
| **Plugin browser** | Scan/browse/insert VST3/LV2/AU; presets. | Epic 3 |
| **Editor (clip/comp)** | Trim/split/fade/comp/time-stretch. | Epic 4 |
| **MIDI editor (piano roll)** | MIDI note editing. | Epic 5 |
| **Export dialog** | WAV / stems, range, format options. | Epic 1 (WAV) → Epic 3 (stems) → Epic 9 **R4/R6** (selected tracks, region, LUFS targets, progress + Cancel — §3.11.1 FR-MX-8, §3.13) |
| **Automation lane** | Per-track curve for volume or pan: points, read/touch/latch/write, snapping. | Epic 9 **R5** (§3.12) |
| **Settings** | Autosave interval, paths, plugin folders, recovery behavior. | Epic 1 |
| **Recovery dialog** | Offered on unclean-shutdown detection. | Epic 7 |
| **Marker / region bar** | Named regions from the imported concert-master session; next/prev marker; zoom to region; region = focus/solo/meter/A/B scope. | Epic 9 (R1 imports them into the Edit; drawing + scope UI in **R4**, §3.11.1 FR-MX-7) |
| **Record panel (concert)** | 18–32 channel strips: arm, per-channel meter, input mapping, preset selector, free-space/ETA, journal/dropped-frame counters. | Epic 9 R2 — **delivered** (dialog + strips + meters; no dropped-frame counter in the UI) |
| **Channel presets** | Named role/input layouts (`band-18`), import/export, shared with the cm preset names. | Epic 9 R2 — **partial** (three built-in presets; no JSON import/export) |
| **Inputs / Tracks panel** | Enabled inputs (On/role/meter/Arm/trim/CLIP) and unbounded tracks (input, fader/pan, Arm, dupe, New). | Epic 9 R2b — **delivered** |
| **Master bus panel** | Master plugin chain, stereo master meter, master limiter (ceiling + GR), EBU R128 loudness / true-peak read-out. | Epic 9 **R4** (chain + limiter, §3.11) → **R6** (LUFS/TP, §3.13) |
| **Routing — lists (primary)** | Inputs row: read-only `IN NN`, `Rec`, `Mon` (+ level); track row: `TRK N`, the single `Input ▾` (the only `IN → TRK` editor), `New track from this input`, fader/pan, `Arm`. Every routing action of v1 is reachable here. | Epic 9 **R4b** (§3.15.4, FR-RTM-10) |
| **Monitor panel (compact)** | Audacity-like list of everything in the headphones: monitored inputs and tracks, level (−60…+6 dB, step 0.5) + separate mute per source, one overall level. **Non-modal overlay** opened by the `Monitor` button (FR-RTM-11). | Epic 9 **R4b** (§3.15.4, FR-RTM-11) |
| **Routing tab (matrix)** | `Record` / `Monitor` / `Master` tables with coloured tap dots (`post-trim` green, `pre-fader` yellow, `post-fader` blue) + legend at the panel bottom, default tap, presets `Concert 18ch` / `Overdub 1 mic` / `Board L/R` (save/load). Overview and bulk edits only. The name `Routing` moves here from the Epic 3 overlay, which is now `Outputs` (§3.15.4). | Epic 9 **R4b** (§3.15.4, FR-RTM-12/14) |
| **About / licenses** | Version, AGPLv3 notice, third-party NOTICE. | Epic 1 |

### 6.3 Core workflow (arm / record / overdub / monitor / export)

```
1. Select device   → Device panel: pick CoreAudio/ALSA device, buffer, sample rate.
2. Create/map      → Add tracks; map inputs (1..N ch) → tracks; set mono/stereo.
3. Set gain        → Adjust input trim; watch input meters.
4. Arm + monitor   → Arm tracks; configure monitor/cue mix; verify latency.
5. Roll            → Transport: record. Loop/punch as needed.
6. Overdub         → Play back; arm new tracks; record new takes.
7. Review/comp     → Takes list; comp a master take; trim/fade.
8. Process/mix     → Insert plugins; balance; automation.
9. Export          → WAV (and stems later).
10. (manual)       → Engineer uploads to raw-radio.ru outside the app.
```

### 6.4 MVP UI scope (Epic 1) vs later

- **Epic 1 (MVP):** device selection, one stereo track, arm/record/stop, basic monitoring,
  transport, input level meter, WAV export. **No** mixer beyond a master level, **no** plugins,
  **no** editing beyond clip playback.
- **Later:** mixer, plugins, editing/comping, MIDI, auto-update UX, recovery UI.

### 6.5 UX principles

- **Clear state:** armed tracks, recording, monitoring, and device status must be unmistakable.
- **Fail loudly, not silently:** device-busy (ALSA `EBUSY`) and scan failures must produce explicit,
  actionable messages (FR-MON-5, NFR-REL-3).
- **Engineer-first density:** information-rich, low-click, keyboard-friendly; not a consumer
  beatmaker UI.
- **Non-destructive by default:** takes, comps, and edits never destroy source audio.
- **Accessibility:** keyboard navigation for core transport/record actions (target).

---

## 7. Licensing & Legal

> **Important:** The factual statements below reflect prior legal research. A qualified lawyer must
> sign off on the linking model and third-party inventory **before public v1** (see
> [§7.6](#76-lawyer-sign-off-gate)).

### 7.1 Top-level license — AGPLv3

- The project is licensed **AGPLv3** at the top level.
- **Why AGPLv3 and not GPLv3:** The engine (Tracktion Engine, GPLv3-or-later) and the framework
  (JUCE, AGPLv3) are combined. GPLv3 + AGPLv3 combine validly **via GPLv3 §13** (which permits
  linking with AGPLv3-covered works and requires the combined work to offer Corresponding Source
  under AGPLv3 terms). The top-level license **must therefore be AGPLv3, not GPLv3**.

### 7.2 Corresponding Source obligations

- For **each released tag**, the Corresponding Source must be available from the **public GitHub
  repository** (the tag *is* the release). This includes:
  - license texts,
  - the **NOTICE** file and third-party inventory,
  - **pinned submodule commits** (JUCE, Tracktion Engine, and any other deps),
  - **build scripts** sufficient to reproduce the build.
- CI/release process must guarantee the tag points at the exact source that produced the binaries.

### 7.3 Contributions — DCO, no CLA

- Contributions are accepted via **Developer Certificate of Origin sign-off** (`git commit -s`,
  `Signed-off-by:` trailer).
- **No CLA** is required. This keeps the project easy to contribute to and consistent with the
  free-software posture.
- `CONTRIBUTING.md` + `DCO` file must document the process.

### 7.4 Plugin hosting position

- Hosting third-party plugins through their **public APIs** (VST3/LV2/AU) is **not** a derivative
  work of the plugins and does not impose their licenses on this host. This follows the reasoned
  precedent of the **Ardour Plugin Clarification**.
- **Bundling** proprietary or GPL plugins inside the installer is **risky** (distribution/linking
  implications). Therefore: **ship the host only** (NFR-L-5). Do not bundle plugin binaries.

### 7.5 Commercial / closed-source build constraints

- The **free tier** of Tracktion Engine and JUCE **cannot be used** in closed-source paid builds.
- Accordingly, this project is **not** offered as a closed-source build (NG3). Any downstream party
  wishing to ship a closed-source product must obtain **commercial licenses** from the respective
  vendors (Tracktion, JUCE) and cannot use this project's free-tier combination as-is.
- AGPLv3's network-copyleft (§13) means anyone operating a modified version as a network service
  must offer Corresponding Source.

### 7.6 Lawyer sign-off gate

- A **qualified lawyer must review and sign off** on:
  - the Tracktion Engine + JUCE **linking model** under GPLv3 §13 → AGPLv3,
  - the **third-party inventory** (including the time-stretch library choice and any future deps),
  - the plugin-hosting position and installer contents.
- **Gate:** no **public v1** release until this sign-off is recorded. This should be captured as a
  checked item in the release checklist.

### 7.7 Third-party inventory (initial)

| Component | License | Role | Notes |
|-----------|---------|------|-------|
| Tracktion Engine | GPLv3-or-later / commercial dual | Core DAW engine | Free tier only valid for GPLv3(+) projects. |
| JUCE | AGPLv3 / commercial dual | Framework, GUI, device I/O, plugin hosting | Combined via GPLv3 §13. |
| Signalsmith Stretch | MIT (verified — `LICENSES/SignalsmithStretch.txt`) | Time-stretch/pitch (Epic 4) | **ADOPTED** — pinned tag `1.1.0` (self-contained; bundles its MIT `dsp/`). AGPLv3-compatible. |
| SoundTouch | LGPL-2.1 | Time-stretch alternative | **Not adopted** — LGPL relink obligation avoided; Signalsmith (MIT) selected. |
| **RubberBand** | GPLv2+ | — | **EXCLUDED** (AGPL compatibility concern). |
| **Elastique** | Commercial | — | **EXCLUDED** (NG5). |
| LAME 3.100 | LGPL-2.0-or-later (`libmp3lame/gain_analysis.{c,h}`: LGPL-2.1-or-later) | MP3 320 kbps CBR companion of mix renders (FR-MST-8, D35, ADR 0007) | **Vendored** encoder-only in `third_party/lame/` (`libmp3lame/`, `include/lame.h`, portable `config.h`; `mpglib/`/`frontend/`/`i386/`/`vector/*.c` excluded, `HAVE_MPGLIB` undefined). Built as separate shared lib `raw_radio_lame` (SONAME 0), linked dynamically (NFR-L-6); dmg/deb/AppImage ship the lib + `LICENSES/`; relink guide `docs/REBUILD_WITH_LAME.md`. |

> Inventory is a living list; every dependency addition requires a license review and a NOTICE update.

---

## 8. Build / CI / Release

### 8.1 Build system

- **CMake ≥ 3.22**, top-level `CMakeLists.txt`.
- **C++20**.
- Dependencies via **git submodules pinned to exact commits** (JUCE release tag `9.0.3`, Tracktion
  Engine exact `develop` commit `2d2d452f`), initialised **non-recursively** — Tracktion's nested
  `modules/juce` SSH submodule is not used ([§5.8](#58-pinned-dependency-strategy)).
- Single-command local build (e.g. `cmake -B build && cmake --build build`) that mirrors CI.
- LV2 hosting is **on by default** (`RAW_RADIO_STUDIO_ENABLE_LV2=ON` → `JUCE_PLUGINHOST_LV2=1` on all targets, macOS included; opt out with `-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF`).

### 8.2 CI — GitHub Actions

**Matrix: macOS + Ubuntu.**

| Job | Runner | What it does |
|-----|--------|--------------|
| `build-macos` | `macos-*` | Configure + build (C++20, pinned deps); run tests; produce `.dmg`/app bundle. |
| `build-linux` | `ubuntu-24.04` | Install ALSA/JUCE build deps; configure + build; run tests; produce `AppImage` + `deb`. |

CI must:
- initialize submodules at the **pinned** commits,
- cache build outputs where safe,
- fail on license/NOTICE drift if we add a check (recommended).

### 8.3 Release artifacts

| Platform | Artifact | Status | Notes |
|----------|----------|--------|-------|
| macOS | **unsigned `.dmg` + install instructions** | v1 | Notarization **deferred** ([§8.5](#85-code-signing--notarization)). |
| Linux | **`.deb`** | v1 | Ubuntu 24.04+. Shipped as a standalone package; **apt repo deferred** (D22). |
| Linux | **`AppImage`** | v1 | Primary portable artifact. |

Published to **GitHub Releases** on the project repo. A release tag = the Corresponding Source release
([§7.2](#72-corresponding-source-obligations)). A hosted **apt repository is deferred** (revisit on
demand), and **Flatpak is not adopted** for v1 (decision D22).

### 8.4 Auto-update (Epic 6)

| Platform | Mechanism | Notes |
|----------|-----------|-------|
| macOS | **Sparkle 2** | MIT. Uses EdDSA signatures + Apple code signing; supports delta updates. EdDSA key can ship before notarization. |
| Linux | **AppImageUpdate** (zsync, `gh-releases-zsync`) | Updates AppImage from GitHub Releases. |
| Linux (alt) | Flatpak / deb + apt repo | **Deferred** (D22) — not adopted for v1; revisit on demand. |

Auto-update is **Epic 6**, not v1.

### 8.5 Code signing / notarization

- **Current decision:** macOS builds are **unsigned `.dmg`** with clear **install instructions**
  (Gatekeeper bypass guidance). **Notarization is deferred.**
- Distributing signed/notarized macOS apps outside the App Store requires an **Apple Developer
  account ($99/yr)**, a **Developer ID**, **Hardened Runtime**, and **notarization** — deferred.
- **Note for later:** Hardened Runtime **inherits entitlements** for hosted plugins; this will need
  attention when signing is enabled.
- Linux: no code signing; AppImage/deb integrity via release hashes (+ EdDSA-style signature for
  Sparkle only applies to macOS).

### 8.6 Reproducibility & AGPL

- Pinned submodules + CMake + committed build scripts ensure the Corresponding Source per tag is
  buildable.
- Release checklist must verify: tag → submodule SHAs → NOTICE + license texts present → artifacts
  attached.

---

## 9. Roadmap (Epics 0–9)

The epic order below is **agreed and frozen**. Dependencies are explicit.

### Epic 0 — Bootstrap

**Goal:** A buildable, licensed, CI-driven skeleton repo.

**Deliverables**
- Repo `raw-radio-studio` scaffolded as a standalone git repository.
- Top-level CMake (≥ 3.22) + C++20; app target that opens an empty JUCE window.
- Pinned git submodules (non-recursive): JUCE release tag `9.0.3` + Tracktion Engine exact `develop`
  commit `2d2d452f`.
- **Verify JUCE 9 / Tracktion Engine compatibility** by building — **done** (resolved
  [OQ-3](#103-risk--open-question--juce-9--tracktion-engine-compatibility)).
- License: AGPLv3 text, `NOTICE`, `DCO`, `CONTRIBUTING.md` (sign-off process).
- GitHub Actions matrix: macOS + Ubuntu build; produce **unsigned `.dmg`**, **`AppImage`**, **`deb`**.

**Acceptance criteria**
- [ ] Fresh clone → `cmake` configure + build succeeds on macOS 12+ and Ubuntu 24.04 CI runners.
- [ ] CI produces `.dmg` (macOS), `AppImage` + `deb` (Linux) as artifacts.
- [ ] `LICENSE` = AGPLv3; `NOTICE`, `DCO`, `CONTRIBUTING.md` present.
- [ ] Submodules pinned to exact SHAs; SHAs recorded in repo.
- [ ] Documented JUCE9/Tracktion compatibility result.

**Depends on:** nothing.

### Epic 1 — Walking Skeleton (MVP)

**Goal:** Record 1 stereo track (from the **Fifine Ampli1** test device;
[§2.5](#25-hardware-notes)) + monitoring + export WAV. **No plugins, no mixing.**

**Deliverables**
- Audio device selection (CoreAudio / ALSA `hw`), buffer + sample rate (48 kHz / 24-bit).
- One stereo track; arm/record/stop; take written to disk (crash-safe).
- Monitoring of the armed track.
- Minimal transport + input meter.
- Export session to WAV.
- Tracktion native project save/open (basic autosave).

**Acceptance criteria**
- [ ] On the **Fifine Ampli1** test device ([§2.5](#25-hardware-notes)), record a stereo take and hear it during monitoring.
- [ ] Take survives an app crash and is present after restart.
- [ ] Export WAV is 24-bit at session sample rate and plays back identically.
- [ ] Project reopens with the take intact.
- [ ] Clear error is shown if the device is missing/busy (no silent fallback).

**Depends on:** Epic 0.

### Epic 2 — Multitrack + Device-Agnostic I/O

**Status: ✅ delivered (the one hard gap — software cue mixes — was closed in Epic 3).** Every
deliverable below is implemented. The previously deferred **software cue mixes** (FR-MON-3/FR-MON-4)
landed on the Epic 3 routing foundation and are now **CLOSED in Epic 3**; the history and rationale
remain in [`docs/EPIC2_GAPS.md`](EPIC2_GAPS.md). Residual Epic 2 *targets* (punch-in/out, RMS
metering, on-hardware acceptance, latency/16-track measurement) are tracked there and in
[`docs/EPIC3_GAPS.md`](EPIC3_GAPS.md).

**Goal:** 1..N channels; multiple tracks; software cue mixes.

**Deliverables**
- ✅ **Input mapping** for arbitrary channel counts (mono/stereo/N) — **FR-REC-3** (device-agnostic
  per-track input mapping; mixer-strip UI + persistence).
- ✅ **Multitrack recording + overdub** — **FR-REC-1/7 (partial)**: multitrack + overdub landed;
  **punch-in/out and loop-recording remain open** (FR-REC-7 [target], see gaps doc) — *updated
  (Epic 8 phase 5c, `e7781fd`): v1 punch-in/out delivered in code; loop-record deferred (decision
  A)*.
- ✅ **Basic mixer** (fader/pan/mute per track **and master**; **solo per track** — master solo N/A,
  per the FR-MIX-1 note in [§3.3](#33-mixing-routing--plugins)), metering (peak + clip) —
  **FR-MIX-1/3** (**RMS metering** still open).
- ✅ **Software cue mixes** per performer (vendor mixers unavailable on Linux) — **FR-MON-3 / FR-MON-4
  [hard]** — **delivered in Epic 3** (routing: AuxSend → AuxReturn → independent output-to-device;
  see [§3.2](#32-monitoring) and [`docs/EPIC2_GAPS.md`](EPIC2_GAPS.md)).
- ✅ **Count-in/metronome** (target) — **FR-REC-10** (measured; excluded from WAV export).

**Acceptance criteria** — ✅ **the hard criteria are met**; target criteria pending measurement, see
[`docs/EPIC2_GAPS.md`](EPIC2_GAPS.md).
- [x] Record on a 4-in interface with 4 separate tracks mapped to 4 inputs. *(verified against a
      hosted device; on-hardware run pending a true multichannel interface — D21)*
- [x] Two independent cue mixes are audible and distinct. *(**delivered in Epic 3** — two sources
      sent to two cue returns at different levels; per-device output measured as distinct and
      independent. On-hardware multi-output separation still pending — see
      [`docs/EPIC3_GAPS.md`](EPIC3_GAPS.md).)*
- [ ] 16-track playback target not exceeded; no xruns under defined load (target). *(needs the
      reference machines/interface — Epic 7)*
- [ ] Monitoring latency < 10 ms on blessed hardware (target). *(needs the reference machines —
      Epic 7)*

**Depends on:** Epic 1.

### Epic 3 — Mixer + Routing + Plugin Hosting

**Status: ✅ delivered.** Plugin hosting, flexible routing, software cue mixes (closing the Epic 2
hard gap), stems/region export, and plugin preset management have landed. The remaining open items
(cue-mix UI depth, on-hardware multi-output verification, real crashing-plugin scan test, basic
preset management, transient region selection) are tracked in
[`docs/EPIC3_GAPS.md`](EPIC3_GAPS.md).

**Goal:** Buses/groups/sends + VST3/LV2/AU hosting + stems.

**Deliverables**
- ✅ **Routing:** track → bus/group → master; per-track output assignment, submix folder tracks, and
  aux sends (at least one aux/cue send) — **FR-MIX-2**.
- ✅ **Plugin hosting:** VST3 (default), LV2 (on by default via `RAW_RADIO_STUDIO_ENABLE_LV2=ON` → `JUCE_PLUGINHOST_LV2=1`; opt-out `OFF`), AU (macOS).
  **No VST2** (decision D24); no CLAP (NG4) — **FR-MIX-4**.
- ✅ **Plugin state save/restore; named user preset management** — **FR-MIX-6**.
- ✅ **Out-of-process plugin scan** (`PluginScanHelpers::PluginScanChildProcess`); hosting in-process
  (D23) — **FR-MIX-7**.
- ✅ **Software cue mixes** (FR-MON-3/FR-MON-4) — aux-return bus per cue, routed to an independent
  hardware output pair when the interface exposes one; per-source post-fader sends. Closes the Epic 2
  hard gap.
- ✅ **Export stems** (one 24-bit WAV per clip-bearing track + master) — **FR-EXP-3** — and **region
  export** — **FR-EXP-2** — via offline render.

**Acceptance criteria** — ✅ met, with the noted exceptions in
[`docs/EPIC3_GAPS.md`](EPIC3_GAPS.md).
- [x] Insert a VST3 plugin, process audio, save project, reopen → plugin state restored. *(verified
      headlessly with a deterministic stand-in plugin through a fresh save/reopen; no VST3 required
      on the machine)*
- [x] LV2 hosting works on the default build (`RAW_RADIO_STUDIO_ENABLE_LV2=ON` → `JUCE_PLUGINHOST_LV2=1`; opt-out flag verified; on the 105 box the default build scans 447 LV2 plugins with an empty `$HOME`;
      runtime hosting is exercised when a system LV2 host is available)*
- [x] AU hosting works on macOS only; absence on Linux is graceful. *(macOS scan found AU plugins with
      out-of-process scanning enabled; other platforms report the format absent)*
- [ ] A deliberately crashing plugin during scan does **not** crash the host. *(out-of-process scan is
      implemented and verified to isolate a probe; **not yet exercised with a real crashing plugin** —
      see [`docs/EPIC3_GAPS.md`](EPIC3_GAPS.md))*
- [x] Export stems produce per-track/bus WAV files. *(measured: 2 stems + master, 24-bit / 48 kHz,
      per-stem levels correct and master = sum)*
- [x] Region export renders exactly the selected range. *(measured: output length and in-region level
      match the selection while the full-session default still renders the whole file)*

**Depends on:** Epic 2.

### Epic 4 — Editing

**Goal:** Clips, comping, fades, time-stretch/pitch.

**Deliverables**
- [x] Arrangement editing: move/trim/split/duplicate/loop/delete clips. *(interactive
      arrangement: clips on track lanes; drag to move, drag edges to trim, top-corner fade
      handles; split-at-playhead, duplicate, loop, delete, mute.)*
- [x] Fades and crossfades. *(per-clip fade-in/out + equal-power crossfade between adjacent
      clips; measured: junction step drops from 0.496 to 0.029 — the source's own slope.)*
- [x] Comping from multiple takes. *(non-destructive master take on a new track from stacked
      takes; measured 220|330|440 Hz per region. Engine `CompManager` take lanes are a
      documented follow-up — see [`EPIC4_GAPS.md`](EPIC4_GAPS.md).)*
- [x] Time-stretch/pitch via **free libraries only** — **Signalsmith Stretch (MIT)** selected
      (OQ-2 resolved), pinned as a git submodule at tag `1.1.0`. *(stretch-to-target-duration
      plus independent pitch shift; measured exact target lengths.)*
- [x] Undo/redo across edit operations. *(every edit is one `UndoManager` transaction.)*
- [~] Snap/grid/markers/tempo (target); automation (target). **Deferred** — see
      [`EPIC4_GAPS.md`](EPIC4_GAPS.md).

**Acceptance criteria**
- [x] Comp a master take from 3+ takes non-destructively. *(measured: 3 takes unchanged on
      disk, comp renders 220|330|440 Hz by region.)*
- [x] Apply a crossfade between adjacent clips without artifacts. *(measured: no junction
      discontinuity in the offline render.)*
- [x] Time-stretch a clip to a target duration using the chosen free library. *(measured: a
      1.000 s clip renders to exactly 0.500 s; DSP unit test hits the target length and
      preserves pitch.)*
- [x] Undo/redo restores edit state consistently. *(measured: trim/split/duplicate/delete and
      clip time-stretch all restore their previous state.)*

**Depends on:** Epic 3 (mixer/plugin context helpful; core edit can proceed in parallel).

### Epic 5 — MIDI + Virtual Instruments

**Goal:** MIDI recording/editing and instrument hosting. **Separate epic after audio.**

**Deliverables**
- [x] MIDI input capture; MIDI routing. *(enumerate/select/enable a MIDI input
      device, route it to the armed MIDI track; capture uses the engine transport
      like audio. Persisted on the Edit state.)*
- [x] Piano-roll MIDI editor. *(themed overlay: add / move / resize / delete
      notes on a beat×pitch grid, one undoable `UndoManager` transaction each.)*
- [x] Virtual instrument hosting (VST3/LV2/AU instruments). *(dedicated
      instrument slot on a MIDI track, separate from the effect insert chain; the
      built-in Tracktion synths `4osc`/`sampler` act as deterministic stand-ins
      for headless tests. VST2 still excluded — D24/NG4.)*

**Acceptance criteria**
- [x] Record MIDI from a hardware controller to a track. *(verified headlessly
      with a synthetic/hosted MIDI input, injected block-by-block while the
      transport records → MIDI clip with notes; a real controller is the same
      code path and is tracked as a manual step in [`EPIC5_GAPS.md`](EPIC5_GAPS.md).)*
- [x] Edit notes in a piano roll; play back via a VST3 instrument. *(note edits
      measured through the Session API; playback through the hosted instrument
      renders non-silent. A real VST3 instrument beyond the built-in stand-in is
      tracked in [`EPIC5_GAPS.md`](EPIC5_GAPS.md).)*
- [x] MIDI + audio coexist in one session and export correctly. *(measured:
      combined render RMS > MIDI-only render RMS > 0 in one session with an audio
      track and a MIDI track through the instrument.)*

**Depends on:** Epic 3 (plugin host), Epic 4 (editor patterns).

> **Epic 5 — delivered.** MIDI is intentionally **separate from the audio core**
> (NG6) and does not alter Epics 1–4 behaviour. Instrument hosting is a distinct
> slot (`Session::insertInstrumentPlugin`), the effect insert still rejects
> instruments, and MIDI and audio tracks share one `Edit` and the normal export
> path. See [`EPIC5_GAPS.md`](EPIC5_GAPS.md) for the explicit open items.


### Epic 6 — Auto-Update + Packaging Polish

**Goal:** Sparkle (macOS) / AppImageUpdate (Linux); distribution polish.

**Deliverables**
- **Sparkle 2** integration (macOS): appcast, EdDSA signatures, delta updates (code signing deferred).
- **AppImageUpdate** (zsync, `gh-releases-zsync`) integration (Linux).
- Packaging polish: **AppImage + deb**, install instructions. **apt repo and Flatpak deferred**
  (D22; revisit on demand).

**Acceptance criteria**
- [ ] macOS app checks for and installs an update from a hosted appcast.
- [ ] AppImage self-updates from GitHub Releases via AppImageUpdate.
- [ ] Release artifacts attach cleanly to GitHub Releases with checksums.

**Depends on:** Epics 0–4 (stable artifacts).

### Epic 7 — Hardening

**Goal:** Reliability and performance at the agreed envelope.

**Deliverables**
- Crash recovery UX (detect unclean shutdown, offer autosave recovery).
- Performance validation: **16 tracks**, **~32 plugins**, monitoring **< 10 ms** on blessed hardware;
  eliminate xruns.
- Out-of-process plugin **scan** hardening (hosting runs in-process — no sandboxing; decision D23).
- QA pass: device hot-plug, error surfacing, long-session soak.

**Acceptance criteria**
- [ ] 16-track session with ~32 plugins records/plays without xruns on the reference machines
      (Apple Silicon Mac 16 GB RAM / Ubuntu x86_64 16 GB RAM, 4-in class-compliant USB interface;
      decision D21).
- [ ] Monitoring latency < 10 ms verified with measurement on the reference machines.
- [ ] Crash during recording → restart → recovery offered → captured audio usable.
- [ ] Plugin scanner crash is fully isolated; host unaffected (scan only; hosting is in-process).

**Depends on:** Epics 0–6.

### Epic 8 — Arrangement UX

**Status: code complete** — phases 1a, 1b, 2, the input-routing & recording-semantics package,
phase 3 (3a/3b, code), phase 4 (E8-4.1/4.2a/4.2b/4.3, code), phase 5a (loop-range/playback core +
record-pass safety, code), phase 5b (loop band in the ruler + record-while-looping guard, code)
and phase 5c (punch-in/out, code, `e7781fd`) are delivered; remaining — phase 5d docs (synced)/
manual `[5]`/final owner acceptance/optional final dmg (see the status
note at the end of this section and [`docs/EPIC8_GAPS.md`](EPIC8_GAPS.md)). This epic records the
**owner-agreed** arrangement/UX
rework as a frozen, phase-ordered plan. It is an *interface/ergonomics* epic: it does not
change the engine pins, the audio-core behaviour of Epics 1–5, or the licensing posture.
Live per-phase status (delivered / open) lives in [`docs/EPIC8_GAPS.md`](EPIC8_GAPS.md); the
detailed interaction design is being authored in **`docs/EPIC8_UX_SPEC.md`** (a companion
plan; may not exist yet at the time of this entry).

**Goal:** make the tracking workflow materially faster to operate — a place for every
control, a readable arrangement that scrolls instead of collapsing, live waveform feedback,
runtime health read-outs, a zoomable/snapping timeline, and loop/punch recording.

**Phases (order is mandatory):**

| Phase | Scope |
|-------|-------|
| **1a** | **Device panel → left collapsible sidebar column.** The device panel moves from its own top region into a left sidebar that holds **accordion sections: Device / Channels / Status** (resizable width; the collapse state is remembered across runs). Add a **manual mixer-collapse** button; the existing **auto-hide-the-mixer-by-window-height** behaviour is **retained as a fallback**. Track lanes: **minimum lane height 56 px** + **vertical scrolling** instead of the current compress-to-1–3 px behaviour, plus a global **lane-height preset (compact 56 / normal 72 / large 96)**. |
| **1b** | **In-lane track controls**, at the left of each lane: **arm / mute / solo + input selector + mini level indicator**. Keyboard shortcuts for arm/record; **clicking the lane arms/disarms** (retained). |
| **2** | **Waveform.** Live take drawn from `Engine::getRecordingThumbnailManager()->getThumbnailFor(file)` (the engine writes peaks on the audio thread — RT-safe); ordinary clips drawn via `te::SmartThumbnail`. The waveform is drawn **instead of** the current solid `brand::accent` fill (background dimmed, waveform in the brand colour). |
| **3** | **Status-bar diagnostics**: latency (round-trip) + **xrun** + **CPU%**. Input meters show **only active channels, in L/R pairs** (today they are hard-wired to 2 channels). *(The «L/R pairs» shorthand predates the concert recorder; for the record/input view it is superseded by the per-channel meters of R2 — FR-CAP-17/23, FR-MET-5. L/R applies to track/master buses, Epic 9 R4.)* **Delivered in code 2026-12-25 (3a `678374a`, 3b `6a80bec`)**: 28 px status strip with LAT·XRUN·CPU triad + compact meter, `AudioEngine::getXRunCount()` (no Tracktion patch), `MeterPanel` IN on fixed hardware pairs; manual `[3]` pending. |
| **4** | **Timeline**: **pixels-per-second zoom (4–400 px/s)** via Ctrl+wheel and buttons; **page auto-scroll only while playing**; **snap by seconds, off by default**, steps **0.1 / 0.25 / 1 s**. **Delivered in code 2026-12-25 (`e82514c`: E8-4.1 follow gate, E8-4.2a/b seconds-grid snap, E8-4.3 ruler zoom controls `[-][Fit][+]` + snap chip; base R3-5 `d91b3b2`)**: span model kept instead of the 4–400 px/s clamp (min span 1 s, max `min(6 h, 1.05×session)`), hairlines 6 px / alpha 0.55, split grid-only; manual `[4]` pending. |
| **5** | **Recording**: **loop range + loop playback** core and **punch-in/out** on the same loop range (`edit->recordingPunchInOut = true`). **Pre-roll = the existing count-in** (FR-REC-10). **Delivered 5a 2026-12-25 (`116a4dd`: `feat/e8-5a-loop-core` from `7b58035`: `0bdd55c` + `6d69c9c`; 8 files, +1825/−8; new `src/studio/LoopRangeMath.h`)**: `Session` loop API (`setLoopRange`/`clearLoopRange`/`getLoopRange`/`hasLoopRange`/`setLoopEnabled`/`isLoopEnabled`), guards (recording/pass/concert recording/A-B), open reset of `looping`/`recordingPunchInOut`, pure `LoopRangeMath.h` (0.1 s min, clamp/resize/move/hitTest, non-finite sanitising), record-pass safety Defects 1/2, 8 `Engine_*` keys EN/RU; loop does not affect `WavExport`. **Delivered 5b 2026-12-25 (`cc9cc0c`: `feat/e8-5b-loop-band` from `main` `2ebc069`: `2d86720` + `831676a`; 11 files, +2038/−54; new `src/ui/TimelineLoopBand.h`)**: pure band geometry/gesture priority (6 px band, `▼` 8×8 handles, hit rows y 1..8, short-range split, controls → Shift → handle → marker → body → scrub), band paint under markers (idle 18 % / active 30 % + 2 px bar), create/resize/`Alt`-move/toggle + right-click menu, labels at `y+9`, `record()` refused while loop playback is active (`Engine_RecordWhileLooping` EN/RU) on both paths; 1 engine key + 8 `Timeline_Loop*` keys; review round 1 `changes requested` → `831676a` → delta `approve`; ASan on `831676a` 12/12 `553.41 s`, unit 310 / 276 895. **Delivered 5c 2026-12-25 (`e7781fd`: `feat/e8-5c-punch` from `main` `415d04f`: `b02a3f0` + `9cf3210` + `6a4c58e` + `cf3b768` + `6b0f693`; 10 files, +4401/−17; new `src/studio/PunchPlan.h`)**: pure punch plan (min window 1.0 s, dead zone 0.5 s, rewind 1.0 s/0.1 s, effective window, split/mute plan, usable/cursor zones, auto-stop predicate, menu state/label rect), `Session` punch API (flag `Edit::recordingPunchInOut`, mutual exclusion with looping, guards, open reset), `record()` punch guards (range/short window/dead zone/concert/legacy-MIDI refused), prep split+mute in one undo "Punch in/out" with auto-restore on incomplete coverage, full auto-stop at punch-out (10 Hz, eps 1e-6), band menu Arm/Disarm + `brand::error` frame + `PUNCH` 7 px + tooltip, 7 engine + 5 `Timeline_Loop*` keys EN/RU; review round 1 `changes requested` (B1–B4) → `cf3b768` → delta #1 `changes requested` (R1, M1–M6) → `6b0f693` → delta #2 `approve`; ASan on `6b0f693` 12/12 `602.32 s`, unit **316 / 278 897**, integration **481**, targeted 51/51. **Remaining: 5d docs (this sync)/manual `[5]`/final owner acceptance/optional final dmg. Loop-record deferred (decision A).** |

**Related requirements:** FR-ED-1 (arrangement view), FR-ED-7 (snap/grid — `[target]`,
previously deferred in Epic 4), FR-REC-7 (punch-in/out and loop-recording — `[target]`,
previously deferred in Epic 2/4), FR-REC-4 (per-track input meter), FR-MIX-3 (per-track
metering), FR-MON-2 / NFR-P-3 (latency read-out), NFR-P-4 (xrun), NFR-P-6 (UI responsive).
Epic 8 closes the Epic 4 snap/grid `[target]` for the *seconds* case and the Epic 2/4
punch/loop-record `[target]` for **punch-in/out** (delivered in code, phase 5c `e7781fd`);
**loop-record stays deferred** (decision A); both are annotated in their gaps docs.

**Epic decisions (agreed with the owner):**

- **Delivery.** **No per-phase git tags** — after **each phase** push to `main`. The release
  (**`v0.1.4-alpha`**) happens **at the end**; that release also **verifies, live, that
  `release.needs: [build, asan]`** holds (the ASan-gate-before-release rule, see
  [`docs/EPIC7_GAPS.md`](EPIC7_GAPS.md)).
- **Verification.** Build + `ctest` on the **remote Linux machine** (fast cycle; GUI run on its
  `X0`). On **each phase**, a **CI `.dmg` artifact** is produced for the owner's manual check on
  macOS (**E8-0.1 default 2026-12-24: no per-phase dmg** — dmg only at the end of the epic or by
  owner decision; manual checks per `MANUAL_TEST_EPIC8.md`). **New unit tests only for pure
  math** (scroll offset, zoom mapping, lane geometry) — no UI-automation tests.
- **Environment constraints.** **Do not build on macOS** (the standing prohibition); the
  integration suite has a **historical flake** (see [`docs/EPIC7_GAPS.md`](EPIC7_GAPS.md)).
- **Arrangement-UX resolutions (R-A…R-F).** Lane-height presets **56 / 72 / 96** (floor **56**);
  the height switcher sits in the **edit-row** right edge as a compact icon-dropdown; the loop
  region is dragged on the **ruler** (28 px) while the export region stays `Shift`+drag on the
  lanes; the right `InputMeter` (180 px) is kept and shows active channels in L/R pairs;
  xrun/CPU come from atomic counters in `AudioEngine`, read on the message thread at **30 Hz**;
  multichannel metering is limited to active L/R pairs. Recorded in
  [`docs/EPIC8_GAPS.md`](EPIC8_GAPS.md) §«Design decisions».

> **Epic 8 — code complete (phase 5c sync, 2026-12-25).** Phases 1a/1b/2 and the input-routing &
> recording-semantics package are delivered; phase 3 (3a/3b) is delivered in code
> (`678374a`/`6a80bec`; manual `[3]` pending); phase 4 is delivered in code (`e82514c`:
> E8-4.1/4.2a/4.2b/4.3; base R3-5 `d91b3b2`; manual `[4]` pending); phase 5a is delivered in code
> (`116a4dd`: loop range/playback core + record-pass safety; delta review `approve`); phase 5b
> is delivered in code (`cc9cc0c`: loop band/gestures in the ruler + record-while-looping guard;
> review round 1 `changes requested` → `831676a` → delta `approve`); phase 5c is delivered in
> code (`e7781fd`: punch-in/out — pure `PunchPlan.h`, Session punch API, `record()` punch guards,
> prep split+mute in one undo "Punch in/out" with auto-restore, full auto-stop at punch-out,
> band menu Arm/Disarm + `brand::error` frame/`PUNCH` 7 px; review round 1 `changes requested` →
> `cf3b768` → delta #1 `changes requested` → `6b0f693` → delta #2 `approve`; N1–N6 follow-ups);
> loop-record deferred — decision A; manual `[5]` pending; remaining phase 5 — 5d
> docs (synced)/manual `[5]`/final owner acceptance/optional final dmg (reinstall required); live
> status, plans and defaults (XRUN `--/unavailable`, no Tracktion
> patch; compact meter + `MeterPanel` pairs; loop gesture only in 6 px band; loop/punch
> model-driven only; **no per-phase dmg**) —
> [`docs/EPIC8_GAPS.md`](EPIC8_GAPS.md), manual checklist
> [`docs/MANUAL_TEST_EPIC8.md`](docs/MANUAL_TEST_EPIC8.md). This entry freezes the scope, the
> phase order, and the delivery/verification rules so the work is not re-litigated phase by
> phase.

**Depends on:** Epic 4 (arrangement editor) and Epic 5 (delivered baseline); build/verification
uses the Epic 7 CI/ASan infrastructure.

### Epic 9 — Concert pipeline: record, mix, master (R1 & R2-A delivered, R3 in progress)

**Status: stage R1 delivered and accepted on the real session (macOS, 2026-12-06); stage R2-A (the
native concert recorder) and the owner's R2b overdub stage delivered on `feat/mix-mastering`
(2026-12-06 … 2026-12-08); R3 in progress; **R4 and R4b have their first slices in the tree** (stereo
meters, the master-plugin output protection, stems selection + export progress/cancel, gain staging;
the routing model, its Edit-state persistence, the presets and the input `MON` bus — the R4b package
was **`changes requested`**, fix packages `915bb86`/`94d5906` — **`approve` on `94d5906`**, then
`3c2e925`/`0832ac5`; **S1 (Inputs rows) delivered** — `5a5a04c`/`52dc88a`, delta review running, `REC`
does not feed the writer yet), while the rest of R4/R4b and **R5–R7 are not started** —
R4/R5/R6 and **R4b** carry a written implementation contract
([§3.11](#311-mixer--strips-metering-and-the-master-limiter-stage-r4-planned),
[§3.12](#312-automation--fader-and-pan-stage-r5-planned),
[§3.13](#313-mastering-delivery-and-reference-ab-stage-r6-planned),
[§3.15](#315-routing-matrix--destinations--sources--tap-points-stage-r4b-planned); spec **1.14.0**);
the R2 soak gate is not passed; the **markup stage** — authoring markers/regions, **FR-CM-8** — is
**delivered** (`9a11826` … `7d2bf2a`, review `approve` on `7d2bf2a`, owner acceptance pending), and
since 2026-12-14 it includes a **drag on the ruler** (`a90782e`, `a1e4077`); the **headless mixing
tooling** is in `main` as well — region export, the JSON mix recipe, 8 built-in Tracktion effects,
track volume automation and the export lock (delivery note, no new requirement; see
[`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md) for the unstarted GUI / R6 / agent plan, whose
requirement IDs are a separate package).**
Live status, limitations and the
open items by stage are tracked in [`EPIC9_GAPS.md`](EPIC9_GAPS.md). This epic turns the studio
into the end-to-end host for concert sessions: capture ([§3.10](#310-concert-recording--native-recorder-r2-a-delivered-soak-gate-open)) and mixing/mastering
([§3.9](#39-mixing--mastering-the-studio-as-the-mixmaster-host)). It adds **no DSP of its own**
(NG9), does **not** promise bit-exact mixes (NG10), ships **no distribution/checksums/upload**
(NG11) — a mix render may carry an opt-out verified 320 kbps MP3 companion with ID3v2.3 next to
the WAV (FR-MST-8, D35), stems/multitrack stay WAV only — does **not**
supervise an external recorder (NG13) and does **not** implement `verify`/`repair` (NG15).
Decisions D26–D31 (plus D34/D35).

**Goal:** a concert can be recorded here into a `cm`-compatible session, and that session — or one
recorded by `cm-record` — opens with its musical structure, is mixed with third-party plugins, is
mastered to a LUFS/true-peak target and is delivered as 24-bit WAV, with a usable A/B against the
frozen `cm` reference render.

**Delivery: one release, staged acceptance** (no per-stage tags). Stage order is the agreed one and
is **not** re-orderable: import first (it is what makes every later stage testable on real material),
recording second.

| Stage | Scope | Requirements |
|-------|-------|--------------|
| **R1 — Import** | read-only `record.json` v3 → mono tracks + markers/named regions; `<cm-project>/studio/` persistence; linked `*_l`/`*_r` pairs. **Delivered & accepted** on `lissa-day-041226` ([`EPIC9_GAPS.md`](EPIC9_GAPS.md) §1.6). | FR-CM-1…7 |
| **Markup — authoring** | markers/regions authored in a `Markup` **list panel** (add at the playhead, make a region from the selection, inline name/time edit, delete, row click → playhead) **and by a drag on the ruler** (point flag, region edges, region body; seek/scrub, `Shift`+drag and the 5 px flag click unchanged); the **Edit is the source of truth**, `studio/notes.json` the audit copy (D27/D33); one drag = one undo step = one write, `Esc` cancels; one undo step per panel action. **Delivered** — `9a11826` … `7d2bf2a` plus the ruler drag `a90782e`/`a1e4077`, `approve` on `7d2bf2a`, owner acceptance pending ([`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4h). | **FR-CM-8** |
| **R2 — Record** | native 18–32 channel capture into a cm-compatible session: `record.json` v3 + `journal.jsonl` + `audiofiles/`, preallocation/disk-guard/fsync, channel-length equality, device-loss auto-stop, RF64 repair, per-channel meters/arming, role presets, record UI. **R2-A delivered** ([`EPIC9_GAPS.md`](EPIC9_GAPS.md) §2); open: runtime recovery from the journal, `cm-record verify\|repair` wrapper, `xrun` UI counter, schema check in CI and the soak gate ([§4.9](#49-recording-soak-parity--gate)). | FR-CAP-1…27, NFR-CAP-1…5 |
| **R2b — Overdub (owner stage)** | Inputs/Tracks model (enabled inputs, unbounded tracks, track→input, duplicate takes), two panels, takes recorded from the cursor with unique names, Monitor `Console`/`Studio` + input gate, digital input trim, always-live meters, monitoring safety. **Delivered** ([`EPIC9_GAPS.md`](EPIC9_GAPS.md) §3). | FR-CAP-19, FR-CAP-23…27, FR-MM-5 (model) |
| **R3 — Performance & zoom (SLA)** | session sizes of stage-R2/R1 material open and stay responsive: open ≤ 10 s, first audio ≤ 2 s, 60 fps zoom/scroll, non-blocking peak scan with progress. **In progress** — user zoom/follow view (`TimelineViewState`, persisted, never re-fitted on growth) and `--bench-project` delivered 2026-12-08; peak cache, scan progress and the 56-minute SLA numbers open. | NFR-MM-1…4, FR-MM-14, FR-EXP reuse |
| **R4 — Mixer** | strips and their frozen semantics (fader dB law, pan law, mute/solo, monitor mute ≠ mix mute); **per-track/master L/R meters** from one peek source; **master limiter** (−1.0 dBTP, GR, library-only DSP); link-pair strip; master plugin chain UI; region scope (focus/solo/navigation); export of selected tracks with progress + cancel. Contract: [§3.11](#311-mixer--strips-metering-and-the-master-limiter-stage-r4-planned). | FR-MM-5, 7, 8, 12; **FR-MX-1…8, FR-MET-1…5, FR-LIM-1…6, NFR-MX-1…3** |
| **R4b — Routing matrix** | studio-side routing, **lists first**: `IN 1..N` (scaled to the device; XR18 = 18) / `TRK 1..N` → `REC` / `MON` / `MAIN`; rules `IN→REC` (one source per channel, `post-trim`), `IN/TRK→MON` (any combination, per-source level, input `post-trim`/`post-fader`, track `post-fader`), `TRK→MAIN` (all tracks post-fader/pan + limiter); duplicate sends refused by the model; lists in the Inputs rows and track strips, a compact Audacity-like Monitor panel, and a «Routing» tab (three tables, coloured tap dots + legend, default tap, presets `Concert 18ch`/`Overdub 1 mic`/`Board L/R`); `routing.sends[]` in `.tracktionedit` + audit in `studio/notes.json`; fixed level semantics; Monitor never auto-enabled; hard rule «no console writes» (no OSC/MIDI/network). Contract: [§3.15](#315-routing-matrix--destinations--sources--tap-points-stage-r4b-planned). | FR-CAP-25/26; FR-MX-4, FR-MX-6; **FR-RTM-1…17** |
| **R5 — Automation** | fader/pan automation (track, master, linked pair) with points, read/touch/latch/write, write-on-move and one-pass-one-undo, in `.tracktionedit`; curated free-plugin set + install/scan check. Contract: [§3.12](#312-automation--fader-and-pan-stage-r5-planned). | FR-MM-6, 15; **FR-AUT-1…8** |
| **R6 — Mastering + A/B** | EBU R128 / true-peak master meter, LUFS + true-peak render (−13.5 LUFS / −1.0 dBTP, overridable), region/selected-track render with progress + cancel, dither policy, sidecar report, reference A/B with matched loudness and ΔLUFS/ΔTP; **MP3 companion** (320 kbps CBR + ID3v2.3, default on, verified — FR-MST-8, merge `fe4632f`). Contract: [§3.13](#313-mastering-delivery-and-reference-ab-stage-r6-planned). | FR-MM-9, 10, 11, 12, 13; **FR-MST-1…8, FR-AB-1…5, NFR-MST-1…2** |
| **R7 — Mentor** | out-of-app opencode agent + skill over `session.json`, notes and metrics. **Mentor v1 delivered (`338ca03`)**: `studio/mentor/context.json` export (schema v1, read-only, `--open-project <dir> --export-context [<file>]`), `mentor/opencode/` skill + read-only agent, `scripts/check-mentor-context.py` + 5 acceptance cases (manual run with a real model pending; `MANUAL_TEST_AGENT.md`). In-app Assistant — separate owner decision (NG12). | FR-MM-16 |

**Cut rule (agreed):** if the schedule slips, **mastering and A/B (R6) are cut first** — then R7;
R1–R5 (including **R4b**) must land. Stage R2 has an independent, non-negotiable **gate** ([§4.9](#49-recording-soak-parity--gate)):
until both soaks pass, live concerts remain on `cm-record` and the studio records training sessions
only (D31).

**Acceptance evidence.** Three distinct fixtures — they must not be confused with each other:

- **Real session (R1, R4, R6 and the usability half of R3):** `lissa-day-041226` — **4 mono channels
  × 55:45** at 48 kHz/24-bit (`mic_1, mic_2, room_l, room_r`), with the region «Нико - трек 1»
  (frames 52 102 776 … 56 912 432). **R1 is accepted on it** (macOS, 2026-12-06): `--open-project
  --verify` → JSON `ok: true`, 4 channels → 4 tracks, 1 region, 1 link pair (`room_l`+`room_r`),
  exit 0, **no `studio/` written**; the owner opened the same session in the UI and all 4 tracks
  play back. R6 is accepted by an **A/B against the finished `cm` reference
  master** of that region — measured **−13.6 LUFS / −1.9 dBTP** — within NFR-MM-5
  ([§4.8](#48-mixing--mastering-responsiveness-sla)).
- **Scale / SLA fixture (the perf half of R3):** a **synthetic 18-channel, 56-minute** project
  generated by the integration harness. 18 is the XR18 input count and a load-test size, **not** the
  size of `lissa`.
- **Recording (R2):** the two soak protocols in [`docs/RECORDING_SOAK.md`](RECORDING_SOAK.md) —
  2 h × 18 channels and 3 h × 32 channels, i.e. recorder physics, unrelated to the mix session.

> **Epic 9 — R1 delivered and accepted; R2-A and R2b delivered; R3 partially delivered (zoom view +
> benchmark; SLA unmeasured); R4 partly delivered (stereo meters, master-plugin output protection,
> stems selection + export progress/cancel, gain staging), R4b's model half delivered (routing model,
> persistence, presets, input `MON` bus — review `changes requested`, fix packages `915bb86`/`94d5906`
> are **`approve`d** on `94d5906`), the rest of R4/R4b and R5–R6
> open, **R7 mentor v1 delivered (`338ca03`; manual acceptance pending)** (contracts in §3.11–§3.13/§3.15);
> the
> soak gate is not passed.** Delivered: read-only `record.json` v3 import (one playback-only track per
> channel, markers → named regions, `*_l`/`*_r` link pairs, `<cm-project>/studio/` persistence);
> the cm-compatible recorder (`record.json` v3, `journal.jsonl`, `audiofiles/NN_<role>.wav`,
> preallocation/disk guard, ≤ 2 s flush, device-loss auto-stop, equal channel lengths, RF64 repair,
> per-channel meters, role/preset record dialog, absolute canonical clip paths); and the owner's
> R2b Inputs/Tracks model with takes from the cursor, duplicate takes and the Monitor/trim safety
> rules (FR-CAP-23…27). Their limitations are listed in
> [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §4 — notably **no runtime recovery from the journal**, **no
> `cm-record verify|repair` wrapper**, **no `xrun` counter in the UI**, no schema check in CI, and
> **no soak evidence**. Of the mixing/mastering contract, **delivered so far:** per-track **L/R stereo
> meters**, the **master-plugin output protection** (limiter on = ceiling, off = 0 dBFS, bypassed in
> offline render; the «heavily limited» warning is still missing), stems selection with **export
> progress/cancel**, and per-track gain staging; plus the R4b **model** (routing sends, Edit-state
> persistence, presets, input `MON` bus — reviewed `changes requested`, fix packages
> `915bb86`/`94d5906` — **`approve` on `94d5906`**). Still absent: region scope,
> automation, loudness metering, a **master-chain UI for user plugins** (`PluginBrowser` targets
> tracks only), the routing **lists / Monitor panel / Routing tab**, `TRK→MON` audio. Markers and regions
> are **drawn** since `87aa730` (ruler band/flag/label, lane line/underlay, flag click → playhead) and
> **authored** since the markup stage (`9a11826` … `7d2bf2a`, **FR-CM-8** — the `Markup` list panel, one
> undo step per action, the Edit as the source of truth and `studio/notes.json` as the audit copy;
> review `approve` on `7d2bf2a`, owner acceptance pending), plus the **ruler drag** since
> `a90782e`/`a1e4077` (owner decision 2026-12-14: a point flag, a region's edges and its body, one
> drag = one undo step = one write, `Esc` cancels; the panel updates its rows on release), while
> region **scope** is open
> ([`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4h). What *does* not exist yet has its written
> contract —
> [§3.11](#311-mixer--strips-metering-and-the-master-limiter-stage-r4-planned) (R4),
> [§3.12](#312-automation--fader-and-pan-stage-r5-planned) (R5),
> [§3.13](#313-mastering-delivery-and-reference-ab-stage-r6-planned) (R6),
> [§3.15](#315-routing-matrix--destinations--sources--tap-points-stage-r4b-planned) (R4b).

**Depends on:** Epic 3 (plugin host, cue mixes), Epic 4 (editing, undo), Epic 5 (delivered
baseline) and Epic 8 phase 2 (waveforms) + phase 4 (timeline zoom) for stage R3; verification reuses
the Epic 7 CI/ASan/remote-Linux infrastructure, and the recorder gate reuses the `cm-record` Rust
CLI for `verify`/`repair`.

### Epic dependency graph

```
Epic 0 ──► Epic 1 ──► Epic 2 ──► Epic 3 ──► Epic 4 ──► Epic 5
                                     │           │
                                     └───────────┴──► Epic 6 ──► Epic 7
                                                          │
                                                          └──► Epic 8 ──► Epic 9
```

- Epic 5 (MIDI) depends on the plugin host (Epic 3) and editor patterns (Epic 4).
- Epic 6 depends on stable artifacts (through Epic 4).
- Epic 7 depends on everything; it is the final hardening gate.
- Epic 8 (Arrangement UX) builds on the Epic 4 arrangement editor and uses the Epic 7
  CI/ASan/`.dmg` infrastructure for its per-phase verification.
- Epic 9 (Concert pipeline, R1 import delivered) builds on Epic 3 (plugins, cue mixes), Epic 4
  (editing/undo) and the Epic 8 waveform + zoom phases; stage R2 (recording) also depends on the
  existing device/I-O layer (§5.3) and on the `cm-record` CLI only for verification. It is
  *independent of the Epic 6 release-polish track* and can be developed once Epics 1–5 are
  delivered.

---

## 10. Risks & Open Questions

### 10.1 Risk — ALSA `hw` without fallback (`EBUSY`)

- **Risk:** On Linux with PipeWire/PulseAudio holding the device, opening ALSA `hw` fails with
  `EBUSY`. There is no fallback by design, so the app is unusable until the device is freed.
- **Impact:** Engineer must stop/route PipeWire or use a direct ALSA path; source of user friction.
- **Mitigation:** surface a **clear, actionable error** (FR-MON-5); document the setup; consider a
  helper doc (not a fallback backend).
- **Residual:** accepted by the owner.

### 10.2 Risk — Tracktion Engine provides NO UI (main project cost)

- **Risk:** Every arrangement, piano-roll, mixer, and automation UI element must be written from
  scratch on JUCE. This is the **largest development-cost item**.
- **Impact:** Timeline/scope risk across Epics 1–5.
- **Mitigation:** incremental UI; reuse JUCE components; prioritize the tracking loop first.

### 10.3 Risk / Open Question — JUCE 9 ↔ Tracktion Engine compatibility

- **Status:** **RESOLVED (Epic 0).** JUCE **9.0.3** (pinned release tag) builds, links, and runs with
  Tracktion Engine **3.5.0** (pinned `develop` commit `2d2d452f`). Verified by a full configure +
  build + link + run on:
  - **macOS arm64** (AppleClang, local) — ✅
  - **Ubuntu 24.04** (GCC, container) — ✅

  The engine is genuinely linked (public symbol `tracktion::engine::Engine::getVersion()` present;
  `raw-radio-studio --version` prints `JUCE 9.0.3, Tracktion Engine 3.5.0`). Exact pinned SHAs and
  evidence are recorded in the studio repo's `DEPENDENCIES.md` and `NOTICE`.
- **Residual risk:** Tracktion's own nested submodule still pins JUCE **8.0.13**, so JUCE 9 is ahead
  of the combination upstream tests; upstream may not officially claim JUCE 9 support yet.
- **Documented fallback:** if a JUCE 9 / Tracktion regression appears, pin JUCE **8.0.13**
  (`37c894f83d379179b2070d437ccd0f1cd9af9576`) — the revision Tracktion ships.

### 10.4 Risk — unsigned macOS builds

- **Risk:** Unsigned, un-notarized `.dmg` triggers Gatekeeper warnings and requires manual bypass.
- **Impact:** Friction for users; perceived trustworthiness.
- **Mitigation:** clear install instructions for now; defer notarization (Apple Developer $99/yr +
  Developer ID + Hardened Runtime + notarization). Track entitlements-inheritance for plugins when
  enabled.

### 10.5 Risk — AGPL obligations / dependency licensing

- **Risk:** Missing Corresponding Source, NOTICE drift, or an incompatible dependency breaks
  license compliance.
- **Mitigation:** per-tag release checklist; pinned submodules; third-party inventory in NOTICE;
  license review gate for every new dep; **lawyer sign-off before public v1** ([§7.6](#76-lawyer-sign-off-gate)).

### 10.6 Risk — plugin scan / runtime crashes

- **Risk:** Malformed plugins can crash during scan or at runtime.
- **Mitigation:** **out-of-process scanning** (Epic 3, hardened Epic 7). Hosted plugins run
  **in-process** — no sandboxing (decision D23) — so runtime plugin crashes are a **residual,
  accepted** risk; the host should degrade gracefully where feasible (NFR-REL-4) but is not
  guaranteed to survive.

### 10.7 Risk — Tracktion API churn

- **Risk:** Upstream `develop` APIs change; pulling updates can break the build.
- **Mitigation:** **pin exact commits**; update deliberately and re-run CI; never track `develop`
  floating in release builds.

### 10.8 Risk — time-stretch library licensing

- **Risk:** The "free" choice must be confirmed AGPL-compatible; exact license text of Signalsmith
  Stretch needs verification.
- **Resolution (OQ-2 closed):** Signalsmith Stretch is **MIT** (library and its bundled `dsp/`
  copy); SoundTouch is LGPL-2.1. MIT was selected — permissive, no copyleft or relink obligation.
  Pinned as a git submodule at tag `1.1.0` (`44c8f865`); that revision is self-contained (later
  revisions pull `signalsmith-linear` via FetchContent, which this project avoids). The decision
  remains behind an abstraction (`rrs::TimeStretch`) so it is still reversible.

### 10.9 Decisions & open questions

#### 10.9.1 Resolved decisions (owner)

The following previously-open questions are now **settled by the owner**. They are recorded here and
mirrored as ADRs in [§12](#12-decisions-baseline-adr-style-table).

| OQ | Question | Resolution | ADR |
|----|----------|------------|-----|
| OQ-1 | "Blessed hardware" reference machine | **RESOLVED.** Reference machines: **Apple Silicon Mac, 16 GB RAM** and **Ubuntu x86_64, 16 GB RAM**, both using a **4-in class-compliant USB interface**. Defines the 16 tracks / ~32 plugins / <10 ms acceptance targets. | D21 |
| OQ-4 | Linux packaging channels | **RESOLVED.** Ship **AppImage + deb**. Hosted **apt repo and Flatpak are deferred** (revisit on demand). | D22 |
| OQ-5 | Windows support | **DECIDED.** **Not a v1 target**; possible support **after v1** (low-priority future consideration, not permanently excluded). | D25 |
| OQ-6 | Plugin isolation scope | **RESOLVED.** **Out-of-process plugin scanning only**; plugin **hosting runs in-process** (no sandboxing). Runtime plugin crashes are a residual, accepted risk. | D23 |
| OQ-8 | VST2 support | **RESOLVED.** **Do NOT ship VST2 support** — no VST2 hosting in releases. | D24 |

#### 10.9.2 Open questions (technical — to be resolved by agents)

These are tracked as open and are expected to be resolved by engineering agents during the
indicated epics (OQ-3 was resolved during Epic 0).

- **OQ-2 — Time-stretch library (Epic 4):** **RESOLVED.** **Signalsmith Stretch (MIT)** selected
  over SoundTouch (LGPL-2.1); pinned as a git submodule at tag **1.1.0**
  (`44c8f865`). MIT is AGPLv3-compatible with no relink obligation. See
  [`DEPENDENCIES.md`](../DEPENDENCIES.md#oq-2--time-stretch-library-licence-verdict) and §10.8.
- **OQ-3 — JUCE 9 / Tracktion compatibility (Epic 0):** **RESOLVED.** JUCE **9.0.3** + Tracktion
  Engine **3.5.0** verified compatible by building on macOS arm64 + Ubuntu 24.04; documented
  fallback JUCE **8.0.13**
  ([§10.3](#103-risk--open-question--juce-9--tracktion-engine-compatibility)).
- **OQ-9 — Project file portability (Epic 1/2):** does the Tracktion native format round-trip
  cleanly across macOS/Linux (paths, case sensitivity)?

#### 10.9.3 Deferred follow-ups (not blocking v1)

- **OQ-7 — Code-signing / notarization timeline:** **remains deferred/open.** Revisit **after MVP /
  user growth**. Apple Developer enrollment ($99/yr), Developer ID, Hardened Runtime, and
  notarization are documented follow-ups ([§8.5](#85-code-signing--notarization)).

### 10.10 Open items (consolidated)

See [§10.9](#109-decisions--open-questions): resolved decisions in §10.9.1, open technical items in
§10.9.2, and deferred follow-ups in §10.9.3.

### 10.11 Risk — mixes are not bit-exactly reproducible

- **Risk:** Because mixing relies on **third-party plugins** (FR-MM-2), a mix cannot be re-rendered
  sample-identically across plugin versions, CPUs or rounding modes. A "same session, different
  render" surprise is possible, and a null test against an old render will not be zero.
- **Impact:** No strict archive determinism for mixes; regression testing of the *audio result* is
  impossible — only of the *project state*.
- **Mitigation:** accepted by design (NG10). `concert-master`'s frozen `cm mix/master` reference
  render remains the deterministic artefact for A/B and for anything that must be reproducible; the
  studio keeps its own attrs in `.tracktionedit` + the sidecar JSON, and records the plugin
  inventory/versions alongside a delivery (outside the app).
- **Residual:** accepted.

### 10.12 Risk — plugin availability and licensing on the mix/master path

- **Risk:** The mix/master role depends on finding good **free** plugins on both macOS and Linux;
  bundling proprietary ones is forbidden (NFR-L-5, AGPL), and an AGPL-incompatible plugin cannot be
  shipped either.
- **Impact:** A machine without the curated set opens a session with missing plugins; the mix degrades
  (silent or bypassed inserts) rather than failing loudly.
- **Mitigation:** curated free set + install guide + scan check (FR-MM-15); a missing-plugin state
  must be surfaced per insert, not silently bypassed (the plugin host already records what failed to
  load); no bundling, ever.

### 10.13 Risk — the native recorder is less proven than `cm-record`

- **Risk:** `cm-record` (Rust) already carries preallocation, disk guard, journal-driven
  finalisation, `verify`/`repair` and months of concert use. A new C++ capture path can lose frames
  in ways the tracking path never exercised (18–32 simultaneous channels, multi-hour sessions).
- **Impact:** a lost concert is unrecoverable — the highest-severity failure mode in the studio.
- **Mitigation:** the **switch gate** (D31, [§4.9](#49-recording-soak-parity--gate)): live concerts
  stay on `cm-record` until both soak protocols and the `kill -9` drill pass; until then the studio
  records training sessions only. Durability mechanisms (prealloc, disk guard, fsync cadence,
  channel-length equality, device-loss auto-stop) are hard requirements, not targets
  (FR-CAP-9…11, 20), and the shared format lets `cm-record repair` be the backstop.
- **Residual:** accepted until the gate is green; afterwards the risk transfers to the studio and
  `cm-record` becomes the fallback.

### 10.14 Risk — two writers of one session format drift apart

- **Risk:** `record.json` v3 and `journal.jsonl` are now written by two implementations (Rust
  `cm-record`, C++ studio). A field added on one side, an ordering assumption, or a numeric detail
  can make one product's session unreadable by the other.
- **Impact:** the whole point of the shared format — "record here, verify there" — fails at the
  moment it is needed.
- **Mitigation:** one schema (`record.schema.json`, `additionalProperties: false`) validated in CI
  against a pinned cm revision (FR-CAP-2); journal kinds/fields frozen as a shared contract
  (FR-CAP-12); `cm-record verify` run as part of the studio's soak acceptance, i.e. the *other*
  implementation is the judge. Session-format changes ship in both repositories together.

### 10.15 Risk — the limiter and the A/B reference create false confidence

- **Risk:** A master limiter with a fixed ceiling makes any mix «fit» the meter, and an A/B against a
  single `cm` render can be read as «the reference is the truth». Both invite shipping a mix that is
  quiet-and-squashed or that merely copies one engineer's earlier taste.
- **Impact:** the engineer stops hearing the problem; the delivered master is technically inside
  −13.5 LUFS / −1.0 dBTP yet musically worse than the reference it was compared to.
- **Mitigation:** the limiter is a **monitoring/mix-path** component that never sets the delivered
  level (FR-LIM-5), sustained GR raises a visible warning (FR-LIM-4), and the A/B reports **deltas**
  with the reference's provenance shown and never chases the target automatically (FR-AB-3/AB-5); the
  render report records the chain so a «loud master» can be traced back to a limiter left on.
- **Residual:** accepted — the tool measures and shows; it does not judge.

---

## 11. Glossary

| Term | Meaning |
|------|---------|
| **AGPLv3** | GNU Affero General Public License v3 — strong copyleft with network-use source obligation. |
| **ALSA** | Advanced Linux Sound Architecture; here used via `hw` devices directly. |
| **AppImage / AppImageUpdate** | Portable Linux app format / its zsync-based updater. |
| **AU** | Audio Units — Apple's plugin format, macOS only. |
| **Automation mode** | How fader/pan curves are written: **read** (no writing), **touch** (punches out at gesture end), **latch** (punches out at transport stop), **write** (starts at play start) — the engine's `AutomationMode` (FR-AUT-3). |
| **bext (BWF)** | Broadcast Wave metadata chunk (EBU Tech 3285 v2); concert session files carry it, as `cm-record`'s do. |
| **Cue mix** | A separate monitor mix sent to a performer (software-implemented here). |
| **CLAP** | CLever Audio Plugin — an open plugin standard. **Not supported** by this project. |
| **CoreAudio** | Apple's audio subsystem (macOS backend). |
| **Corresponding Source** | AGPL term for the source needed to build/install the released binary. |
| **concert-master (`cm`)** | The sibling AGPLv3, local-only recording + deterministic reference-render pipeline (`cm-record` → `cm mix`/`cm master`/`cm deliver`). Source of the imported sessions; **frozen** as the A/B reference ([§3.9.1](#391-role-split--who-does-what)). |
| **cm-record** | The Rust **reference recorder** of that pipeline (capture, `journal.jsonl`, `verify`, `repair`). Remains the production recorder until the studio passes the switch gate ([§4.9](#49-recording-soak-parity--gate)). |
| **DAW** | Digital Audio Workstation. |
| **DCO** | Developer Certificate of Origin — sign-off process used instead of a CLA. |
| **Destination (routing matrix)** | A fixed receiver a source can be routed to: `REC` (one file per record channel), `MON` (performer's monitor bus), `MAIN` (master sum). `EXPORT` is a later receiver (FR-RTM-2). |
| **Dropped frame** | A sample frame that never reached disk (underrun/overload); counted per channel-hour and journaled as an `xrun` event. |
| **EBU R128** | Broadcast loudness standard; the basis of the master loudness meter and the LUFS render target. |
| **EdDSA** | Edwards-curve signature scheme used by Sparkle for update signing. |
| **`EBUSY`** | POSIX "device or resource busy" error; expected when ALSA `hw` is held by PipeWire. |
| **Fader taper** | The position↔dB law of a fader: level faders are linear-in-dB over −40…+6 dB with a mute detent at the bottom; the record trim is a symmetric tanh S-curve (FR-MX-1, FR-CAP-25). One header owns both directions (`src/ui/FaderTaper.h`). |
| **float32** | 32-bit floating-point internal audio sample format. |
| **Gain reduction (GR)** | How much the master limiter is pulling the signal down, in dB; shown with a max-hold on the master strip (FR-LIM-3). |
| **Hardened Runtime** | macOS security mode required for notarization. |
| **HLS / HLS** | (Context: streaming; not a core DAW feature.) |
| **JUCE** | C++ framework for audio apps/plugins (GUI, device I/O, plugin hosting). |
| **Journal (`journal.jsonl`)** | Append-only capture log — one JSON object per line (`header`/`frames`/`xrun`/`warning`/`rf64.begin`/`rf64.commit`/`stop`); the source of truth for channel lengths after a crash. |
| **Linked pair** | Two mono tracks driven by **one** fader/pan/mute/solo/automation set — how a cm stereo role pair (`room_l`+`room_r`) is mixed (FR-MM-5). |
| **LUFS** | Loudness Units relative to Full Scale (EBU R128). The master render normalises to it (default **−13.5**). |
| **LV2** | LADSPA version 2 — open Linux plugin format (hosted on by default since Epic 8 / LV-1). |
| **Maonocaster E2 Gen2** | Maono USB audio device; exposes **only a stereo mixdown** (2-in/2-out, 48 kHz/16-bit, class-compliant). |
| **Fifine Ampli1** | Fifine SC1 USB audio interface — the **Epic 1 test device**: 2-in/2-out, UAC1 class-compliant, 16-bit/48 kHz; 1 mic (XLR/TRS, 48 V) + 1 instrument input, direct monitor; no loopback/ASIO; not ≥4-in/24-bit. |
| **Monitoring latency** | Round-trip time from input to monitored output. |
| **MVP** | Minimum Viable Product — here, Epic 1 walking skeleton. |
| **Pinned commit** | An exact git SHA recorded for deterministic builds. |
| **PipeWire** | Linux multimedia server; may hold the device, causing ALSA `EBUSY`. |
| **Reference A/B** | Comparing the mix against a finished reference — here the frozen `cm` master — at matched loudness, with ΔLUFS / ΔTP reported; the reference never enters a render (FR-AB-1…5). |
| **Region** | A **named time range** of the session. Imported from `record.json` `edits.markers[kind=region]`; here it is also the **scope** unit for focus/solo, metering, A/B and render (FR-MM-4). |
| **RF64** | 64-bit-size WAV variant used above 4 GiB; written automatically by JUCE's WAV writer (with a `JUNK`/`ds64` placeholder) and accepted by its reader. At 24-bit/48 kHz mono the threshold is ≈ 8.28 h per channel. |
| **Routing matrix** | The studio's own source × receiver routing (`IN 1..N` / `TRK 1..N` → `REC` / `MON` / `MAIN`), mirroring the *vocabulary* of the console's In/Out sends but never writing to the console. **Lists are the primary UI** (Inputs rows, track strips, compact Monitor panel); the «Routing» tab is the overview/bulk matrix with tap dots and presets (FR-RTM-1…17). It is not a second mixer and not a console emulator. |
| **Send (`routing.sends[]`)** | One routing entry — `{receiver, source, tap, levelDb, enabled}` — persisted in the **Edit state** (the source of truth; `studio/notes.json` is only an audit copy, D33); a **preset** (`Concert 18ch`, `Overdub 1 mic`, `Board L/R`) is a named set of sends (FR-RTM-14). |
| **Plugin scan** | Discovering/validating plugins; done out-of-process here. |
| **Preset (channel layout)** | A named role/name/input list for a capture session (`band-18`), importable/exportable as JSON and shared with the `cm` preset names. |
| **Sidecar** | `<cm-project>/studio/notes.json` — studio state that does not belong inside the engine project (per-region notes and status). |
| **Soak** | A multi-hour capture rehearsal (2 h × 18 ch and 3 h × 32 ch) that must run clean before live concerts may switch to the studio recorder. |
| **Sparkle 2** | macOS auto-update framework (MIT), EdDSA-signed updates. |
| **Stems** | Per-track/bus rendered WAV files. |
| **Tap point (routing matrix)** | Where on a source's chain the routing takes the signal: `post-trim` (after the digital input trim, before any fader — the `REC` tap), `pre-fader`, `post-fader`. `pre-FX`/`post-FX` exist only once an input FX stage does — never as placeholders (FR-RTM-7). |
| **Switch gate** | The soak-parity + `kill -9` acceptance that must pass before the studio's recorder replaces `cm-record` for live concerts (D31). |
| **Take** | A single recorded pass on a track. |
| **Time-stretch / pitch-shift** | Changing a clip's duration/pitch independently (free libs only here). |
| **Tracktion Engine** | Open/C++ audio engine powering the DAW; provides no UI. |
| **True peak** | Inter-sample peak estimate; the master render keeps it under `truePeakCeilingDb` (default **−1.0 dBTP**). |
| **VST2 / VST3** | Steinberg plugin formats (VST3 default/supported; VST2 legacy — **not supported here**, D24). |
| **Walking skeleton** | Thinnest end-to-end implementation that exercises the full pipeline. |
| **Writer thread** | The capture thread that drains per-channel rings into files and the journal; separate from the audio, player and UI threads, so playback or a waveform scan cannot stall a recording. |
| **xrun** | Audio buffer over/underrun causing a dropout. |

---

## 12. Decisions Baseline (ADR-style table)

These decisions are **settled by the owner** and are the frozen baseline. Each row states the
decision and the rationale.

| # | Decision | Value | Rationale |
|---|----------|-------|-----------|
| D1 | License | **AGPLv3** top-level | Tracktion (GPLv3-or-later) + JUCE (AGPLv3) combine via GPLv3 §13; top level must be AGPLv3. |
| D2 | Contributions | **DCO sign-off, no CLA** | Low-friction, free-software-aligned contributions. |
| D3 | Product class | **Full DAW, tracking-first** | Engineer needs capture-and-mix, not a beatmaker. |
| D4 | Engine/stack | **Tracktion Engine + JUCE, C++20, CMake** | Mature multitrack engine + proven audio framework; no UI provided. |
| D5 | UI toolkit | **JUCE GUI** | Same framework; no separate UI toolkit. |
| D6 | Platforms | **macOS 12+, Ubuntu 24.04+** | Covers the engineer's two environments. |
| D7 | Distribution | **GitHub Releases: unsigned .dmg + instructions; deb + AppImage** | Ship now; notarization deferred (cost). |
| D8 | Auto-update | **Sparkle (macOS) / AppImageUpdate (Linux)** — Epic 6 | Standard free updaters per platform. |
| D9 | Audio I/O | **Device-agnostic; CoreAudio / ALSA `hw` no-fallback** | Universal channel counts; JUCE lacks PipeWire. Owner accepts EBUSY. |
| D10 | Audio format | **24-bit; 44.1/48 default, up to 96 kHz; float32 internal** | Standard studio quality with headroom. |
| D11 | Plugin hosting | **VST3 + LV2 (on by default, opt-out) + AU (macOS); NO CLAP; NO VST2** | Covers Linux/macOS ecosystems; CLAP and VST2 out of scope (D24). |
| D12 | Time-stretch/pitch | **Free libs only (Signalsmith Stretch / SoundTouch)** | Avoid commercial (Elastique) and GPLv2+ (RubberBand) AGPL issues. |
| D13 | Project format | **Tracktion native + autosave/crash recovery** | Engine-native round-trip; reliability. |
| D14 | Performance | **16 tracks, ~32 plugins, < 10 ms monitoring** | Realistic small-studio envelope. |
| D15 | Sessions | **Local only** | Artist physically present; no remote in v1. |
| D16 | MIDI/VI | **Separate epic after audio (Epic 5)** | Keep v1 audio core focused. |
| D17 | MVP (Epic 1) | **1 stereo track + monitoring + WAV export** | Walking skeleton; no plugins/mixing. |
| D18 | Epic order | **0→7 as listed** | Bootstrap → capture → I/O → mixing → editing → MIDI → packaging → hardening. |
| D19 | No integration | **No raw-radio.ru integration** | Standalone product; manual upload. |
| D20 | Ship host only | **No bundled plugins** | Avoid distribution/linking legal risk. |
| D21 | Reference hardware | **Apple Silicon Mac 16 GB RAM + Ubuntu x86_64 16 GB RAM, 4-in class-compliant USB interface** | Resolves OQ-1; concrete acceptance target for Epic 7. |
| D22 | Linux packaging | **AppImage + deb only; apt repo + Flatpak deferred** | Resolves OQ-4; keep distribution surface small for v1. |
| D23 | Plugin isolation | **Out-of-process scanning only; hosting in-process** | Resolves OQ-6; scanning crash isolation without sandboxing cost. |
| D24 | VST2 | **Not shipped** | Resolves OQ-8; deprecated/legacy format with licensing history. |
| D25 | Windows | **Not a v1 target; possible after v1** | Resolves OQ-5; keep v1 focused on macOS + Ubuntu. |
| D26 | Mix/master host & determinism | **The studio is the only mix/master tool; no external DAW; third-party plugins only (no own DSP); mixes are best-effort reproducible (no bit-exact contract)** | Owner decision: one tool, one project format, no DSP stack to maintain. Determinism stays in `cm` as the frozen reference (ADR [0001](adr/0001-mixing-mastering-in-studio.md)). |
| D27 | concert-master session import | **Read-only, file-based import of `record.json` v3; markers → markers/named regions; studio state in `<cm-project>/studio/`** | Musical structure arrives with the session; the recording artefacts stay untouched (ADR [0002](adr/0002-cm-session-import.md)). |
| D28 | Mix/master delivery format | **24-bit WAV at session rate is the canon** (session / region / stems); **revised 2026-12-27 by D35**: a mix render also writes a verified 320 kbps MP3 + ID3v2.3 companion by default (opt-out); stems/multitrack WAV only; checksums/packaging/distribution stay outside the app (`cm`/ffmpeg) | One honest reference output from the studio; distribution stays in the existing `cm`/ffmpeg CLI (NG11). |
| D35 | MP3 companion in the studio | **Vendored LAME 3.100 (LGPL-2.0-or-later), encoder only, as a separate shared library dynamically linked; 320 kbps CBR joint stereo; deterministic ID3v2.3 writer of our own (`TIT2,TPE1,TPE2,TALB,TRCK,TYER,TCON,COMM`); encoded from the mastered signal; decoded + frame-scanned + duration-verified before install (fail-closed); TP-over-ceiling is a report warning, not an error; default ON for mix renders** (FR-MST-8, ADR [0007](adr/0007-mp3-encoding-lame.md)) | Owner decision 2026-12-27: a 320 kbps MP3 next to every mix export without a second tool, while WAV stays the reference and the LGPL stays a replaceable shared library (NFR-L-6); delivery/distribution unchanged. |
| D29 | Concert capture | **Native recorder inside the studio** — own writer thread, 18–32 mono channels, per-channel meters/arming, presets; **not** a supervisor over `cm-record` | One application for record → mix → master; no process orchestration, no second UI. Own writer gives journal/durability/device-loss control the engine's take writer does not (ADR [0003](adr/0003-native-recorder.md)). |
| D30 | Recording format & verify/repair | **cm-compatible session on disk** (`record.json` v3 + `journal.jsonl` + `audiofiles/*.wav`); RF64 via JUCE's writer (no own muxer); `verify`/`repair` delegated to the existing `cm-record` CLI | One format, two writers: a session opens in either product, and the mature Rust verifier/repairer is the judge instead of a second implementation (ADR [0004](adr/0004-cm-compatible-recording-format.md)). |
| D31 | Recorder switch gate | **Live concerts stay on `cm-record` until soak parity passes**: 2 h × 18 ch and 3 h × 32 ch with 0 xruns, 0 lost frames, equal channel lengths, `verify`/`repair` green, plus a `kill -9` recovery drill | A lost concert is unrecoverable; the gate makes the new path earn the job instead of inheriting it (ADR [0005](adr/0005-recorder-switch-gate.md)). |
| D32 | Routing (studio side) | **Studio routing with three receivers (`REC` / `MON` / `MAIN`), typed sources (`IN 1..N` = device channels, `TRK 1..N`) and three tap points (`post-trim`, `pre-fader`, `post-fader`); lists are the primary UI and the «Routing» tab is the overview matrix with presets; duplicate sends are refused by the model.** It mirrors the console's In/Out vocabulary but **never writes to the console** (no OSC/MIDI/network), and `trim`/`input fader`/`track fader`/`master fader` keep fixed meanings. Stage **R4b** ([§3.15](#315-routing-matrix--destinations--sources--tap-points-stage-r4b-planned)) | Owner decision after the XR18 In/Out review: the console matrix decides what reaches the Mac and the studio cannot change it; the studio needs an explicit, checkable answer to «where does what arrived go next?» — without becoming a console emulator or a second mixer. |
| D33 | Routing state storage | **The routing sends live in the Edit state (a custom ValueTree property inside `session.tracktionedit`) and are the single source of truth; `<cm-project>/studio/notes.json` is only a human-readable audit copy** — if they disagree, the Edit wins and the audit copy is rewritten. `Board L/R` is two mono tracks + a link pair, never a stereo track; presets set sends only, pairs stay a separate entity. | The engine project is what reopens; a sidecar that can silently disagree with it would be a second truth (and a support case). Presets must not re-shape the track model — the cm contract is one file per channel (D27/D30). |
| D34 | Stereo spread / width (Haas, doubler, widener) and own plugins | **Use both third-party and own plugins; own plugins are separate plugin projects** (own repository and licence, VST3/AU/LV2), hosted through the public plugin path and **not bundled** with the studio (NFR-L-5). Stereo width is a **universal** tool for any source — track/instrument, group/bus, bus-return, master — with parameters **amount, delay, decay, mono compatibility** and a mandatory **mono check**; no binding to one instrument. Per-section use (a solo inside a song) is derived later from P2-2 automation / clip editing, not a goal of the tool. | Owner decision **2026-12-19**: the stock Tracktion effects offer no Haas/widener (chorus has fixed parameters, delay is L=R, reverb has only a width control) and no suitable third-party Haas/widener plugin is installed on the studio Mac; a universal width tool must work on any source and stay mono-safe. Separate plugin projects keep the studio core free of DSP (NG9/FR-MM-2); ADR 0006 **Accepted** (2026-12-24; [`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md); FR-MM-17). |

### 12.1 Settled vs derived

- **Settled (owner):** D1–D35 above, the epic order (D18), the MVP (D17), and the non-goals (NG1–NG15).
  D21–D25 resolve OQ-1/4/5/6/8 (see [§10.9.1](#1091-resolved-decisions-owner)); D26–D28 define the
  mixing & mastering role ([§3.9](#39-mixing--mastering-the-studio-as-the-mixmaster-host)) and are
  spelled out as ADRs [0001](adr/0001-mixing-mastering-in-studio.md)/[0002](adr/0002-cm-session-import.md);
  D29–D31 define concert recording ([§3.10](#310-concert-recording--native-recorder-r2-a-delivered-soak-gate-open)) and its
  switch gate ([§4.9](#49-recording-soak-parity--gate)) — ADRs
  [0003](adr/0003-native-recorder.md)/[0004](adr/0004-cm-compatible-recording-format.md)/[0005](adr/0005-recorder-switch-gate.md);
  **D32** fixes the studio-side routing matrix and its three destinations ([§3.15](#315-routing-matrix--destinations--sources--tap-points-stage-r4b-planned));
  **D33** makes the Edit state the single source of truth for the sends (the `notes.json` copy is an audit trail only);
  **D34** settles stereo spread / width and own plugins (2026-12-19) — separate plugin projects,
  hosted like third-party plugins, never bundled; **ADR 0006** is **Accepted** (2026-12-24,
  [`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md));
  **D35** (2026-12-27) adds the **MP3 companion** of mix renders — vendored LAME 3.100 as a
  separate shared library, own deterministic ID3v2.3 writer, verified 320 kbps CBR, default on —
  revising D28/NG11's "no MP3 in-app" and recorded in **ADR 0007** (Accepted,
  [`adr/0007-mp3-encoding-lame.md`](adr/0007-mp3-encoding-lame.md); FR-MM-13, FR-MST-7/8, NFR-L-6).
- **Derived (engineering):** module layout ([§5.7](#57-module-layout-proposed)), proposed UI screens
  ([§6.2](#62-screen-inventory)), and suggested CI jobs ([§8.2](#82-ci--github-actions)) — these are
  implementation proposals, not owner decisions, and may be revised by PR. The R4/R5/R6 contract
  ([§3.11](#311-mixer--strips-metering-and-the-master-limiter-stage-r4-planned)–[§3.14](#314-boundaries-shared-by-stages-r4r6))
  is engineering detail under the already-settled D26–D28: it names *how* FR-MM-4/5/6/7/8/9/10/11/12/13
  are met. **FR-LIM-2** is an engineering **clarification** of NG9 (a `juce::dsp`/engine limiter is a
  library component, not project DSP), not a new owner decision — if the owner disagrees, NG9 wins.
  The R4b routing-matrix contract ([§3.15](#315-routing-matrix--destinations--sources--tap-points-stage-r4b-planned))
  is engineering detail of the settled **D32** and **D33**: it names *how* the three receivers, typed
  sources, the three tap points and the single-source-of-truth storage are realised, not *whether* the
  routing and its persistence exist.
- **Open:** technical items in [§10.9.2](#1092-open-questions-technical--to-be-resolved-by-agents) and
  deferred follow-ups in [§10.9.3](#1093-deferred-follow-ups-not-blocking-v1).

---

## 13. Changelog

This section is maintained by hand and updated on every merged PR that changes decisions or
requirements. Format follows [Keep a Changelog](https://keepachangelog.com/) loosely.

### [Unreleased]

### [1.47.1] — 2026-12-29 — 0.1.9 polish: punch close/coverage safety (N1–N6), reopen minors, automation nits, CI LAME guard (patch-level, status notes only)

- **Delivery note — no requirement text amended, no requirement IDs added** (status notes on
  FR-REC-7, FR-MX-4, FR-AUT-6, FR-MST-8, NFR-L-6 only). Merge **`d12f43c`** (`merge: 0.1.9
  polish — punch close/coverage safety (N1–N6), reopen minors, automation nits, CI LAME guard`;
  branch `fix/post-0.1.8-polish` from `main` `5dad2f9`: `1c43257` + `f83da62` + `4d89396` +
  `6826b2f`; **14 files, +1634/−164**: `Session.{h,cpp}`, `WavExport.{h,cpp}`,
  `AutomationLaneLayout.h`, `MainComponent.{h,cpp}`, `Timeline.{h,cpp}`, `packaging/linux/make-deb.sh`,
  `scripts/check-lame-bundle.sh`, `.github/workflows/ci.yml`, `tests/test_integration.cpp`,
  `tests/test_studio.cpp`). Review: round 1 `approve with comments` (no blockers/majors) →
  `6826b2f` → delta **`approve`**. Gates on `6826b2f`: Mac fast-set **3/3** (unit **324**);
  `check_ui_ascii.py src --i18n` OK; `add_test=12`; Linux 105 Release **12/12** (534.29 s; unit
  324, integration **513**); ASan **12/12** (649.07 s; 0 ASan/LSan); targeted Release `punch*`
  37/1052, `recording session reopen*` 7/493, `automation:*` 46/2509, `*MP3*` 6/312.
- **Punch safety (5c N1–N6):** `Session::close()` on a rolling punch runs `pollModelRecording()`
  + `finishPunchPrep()` before `edit.reset()` and clears `modelTakeActive` unconditionally — the
  take record and take clip are kept (no muted window on disk without a replacement, no take
  clip without a recording); Discard in `confirmUnsavedChanges` during a recording keeps the
  take (data priority, documented); `PunchTakeSpan::trackItemID` gives per-track coverage (a
  full take keeps that track's mutes, a partial take restores only that track's uncovered
  tail/prefix; duplicate path writes the span); junk threshold `max(1e-6, minClipSeconds)`;
  drop only on the punch path — a zero-length non-punch take (`≤1e-6`) is still dropped, a
  tiny non-zero non-punch take is kept; `insertPunchClipCopy` resets a pending transaction on
  a failed insert/`!changed`; `stopRecording` teardown on a playing transport is covered by a
  follow-up test. Not done: playback continues at punch-out, MIDI punch, hotkey/button.
- **Reopen minors (B1–B4):** a matched manifest row keeps per-track fields (`volumeDb/pan/
  armed/takes/nextTake/engineItemID/name`, except `index/inputHardware`); on a hardware-only
  match the manifest name stays the manifest role (a user rename is reset — reflected in the
  changelog), `armed` is not carried, `engineItemID` only binds a live engine track with that
  hardware not claimed by another row; `enabled/armed/role` from a stale model apply only to
  non-manifest inputs (manifest keeps `enabled=true`, trim kept); fail-closed scope documented;
  the seed name is stale only when it matches the stale model's row (hardware fallback for
  `Track N` kept — Tracktion resets the name).
- **Automation nits (C1–C8), loop m1/m2/Alt, MP3/CI:** see FR-AUT-6, FR-MX-4, FR-MST-8,
  NFR-L-6 status notes.
- **Owner decisions (2026-12-29):** 0.1.6/0.1.7/0.1.8 accepted on the installed builds; Epic 10
  (devices) postponed; loop-record deferred; XR18 two-pass; knowledge hub stays on EN markdown
  files; temp cleanup done (rollback 0.1.6/0.1.7 kept).

### [1.47.0] — 2026-12-28 — Automation lane: two Bézier handles (incoming + outgoing) per selected point (FR-AUT-6)

- **Delivery note — no requirement text amended, no requirement IDs added** (FR-AUT-6 status note
  only). Merge **`3b8f2a5`** (`fix/automation-bezier-handles` from `main` `97e0e59`: `53bac24`;
  **6 files, +691/−58**: `AutomationLaneLayout.h`, `AutomationLaneModel.h`, `MainComponent.{h,cpp}`,
  `tests/test_studio.cpp`, `tests/test_integration.cpp`); review `approve with comments` (nits
  only: dead `shapeHandleSideName`, vacuous 1-point integration coordinates, MainComponent
  wiring not covered, hover highlight cosmetics, in/out tie-break); gates on `53bac24`: Mac
  fast-set **3/3** (unit **323 / 280 851**), Linux Release **12/12** (501.98 s), ASan **12/12**
  (635.41 s), targeted `automation:*` 45/2480, `add_test=12`, `check_ui_ascii.py src --i18n` OK.
- **Fix (owner bug on 0.1.7):** a selected automation point shows **two** Bézier handles — an
  in-handle that edits the **previous** point's `curve` (segment left) and an out-handle that
  edits its own `curve` (segment right). First point — out only, last — in only, a single point
  — none. Handles sit at the engine `getBezierHandle` of their segment; hit test returns the
  nearest in/out handle with the shared point → handle → band priority; drag maps to
  `curveForShapeHandleDrag` (sign/scale/clamp unchanged, 50 px = 1.0, −1…+1); one undo `Curve
  shape`; double-click on either handle = Linear; `Esc`/outside click/selection change/lane
  switch clear the drag; pair/plugin/master lanes use the common path.
- **Engine limitation (documented):** Tracktion's `AutomationCurve` stores **one** scalar `curve`
  per point (shape of the segment to the next point) — the out-handle of the left point and the
  in-handle of the right point are the same value and move in sync; no independent in/out
  tangents.
- **Owner decisions (2026-12-27/28):** 0.1.6 accepted (auto-lane baseline/snap/handles/readout +
  pair fader/pan/wheel), 0.1.7 accepted (MP3 export); 0.1.8 installed — awaiting acceptance;
  **Epic 10 / external devices postponed**; **loop-record deferred**; XR18 **two-pass** (4 FX on
  record + 4 FX on work/export).

### [1.46.0] — 2026-12-27 — MP3 export in the studio: LAME 3.100 (LGPL shared lib), ID3v2.3, verified 320 kbps companion (FR-MST-8, D35)

- **Delivery note — NG11 rewritten; FR-MM-13 and FR-MST-7 revised; new FR-MST-8, NFR-L-6, D35;
  ADR 0007 Accepted.** Merge **`fe4632f`** (`feat/mp3-export` from `a9415cd`: `25f56aa` +
  `f13d01a` + `ac9902d` + `ef4bff4`; **90 files, +33122/−118**); review round 1 `changes
  requested` (B1 synchsafe frame size vs plain v2.3; B2 single GUI region №2+ `trackTotal`; M1
  `--mp3-tags title` with `--export-regions`; minors) → `ef4bff4` → delta `approve`; gates: Mac
  fast-set 3/3, Linux Release & ASan `ctest` **12/12**, unit **322 / 280 794**, integration
  **500**, deb+guard OK; AppImage rebuild before release pending (`devops`); manual acceptance
  `MANUAL_TEST_MP3.md` pending.
- **Licensing:** LAME 3.100 vendored encoder-only (`third_party/lame/`, LGPL-2.0-or-later;
  `gain_analysis` LGPL-2.1-or-later), built as separate shared lib `raw_radio_lame`
  (`libmp3lame.0.dylib` / `libmp3lame.so.0`), dynamic link only, `mpglib/`/`frontend/` excluded;
  texts `LICENSES/LAME-LGPL-2.0.txt` + `LGPL-2.1.txt` + `LAME-LICENSE-NOTE.txt`; `NOTICE`,
  `DEPENDENCIES.md`, `docs/REBUILD_WITH_LAME.md`, guard `scripts/check-lame-bundle.sh`, About
  line; lawyer GO with conditions — all closed (NFR-L-6, ADR 0007).
- **MP3 companion (FR-MST-8):** 320 kbps CBR joint stereo (mono → mono), quality 2, no VBR tag,
  auto-ID3 off; encoded from the **mastered** temp WAV (master chain + R6 LUFS/TP; monitor
  limiter excluded); rate follows WAV at 32/44.1/48 kHz, >48 → 48, <32 refused; ID3v2.3 writer
  of our own (`TIT2,TPE1,TPE2,TALB,TRCK,TYER,TCON,COMM`; Latin-1/UTF-16LE+BOM; header synchsafe,
  frame sizes plain BE); verify = decode + all-frame scan + duration window + tag round-trip,
  fail-closed (WAV+report+MP3 installed atomically with rollback); report `mp3` block +
  TP-over-ceiling warning only when ceiling active; WAV-only report byte-compatible; default ON
  (`rrsExportSettings`, missing → on), `Export settings…` dialog (7 tag fields), CLI
  `--mp3`/`--no-mp3`/`--mp3-tags` (title only session); stems/multitrack/`--selftest-midi`/A/B
  stay WAV only; regions `<NN>_<label>.wav/.mp3`, `TRCK NN/Total`.
- **Known limits:** MP3 duration = WAV + 1..2 MPEG frames (LAME 576-sample delay + POSTDELAY
  padding); TP warning is not an error; stems/multitrack no MP3; distribution/checksums outside
  (NG11); AppImage rebuild before release pending.

### [1.45.0] — 2026-12-27 — Automation lane UX fix + linked-pair fader/pan/wheel trim (FR-MX-4 partial)

- **Delivery note — no requirement text amended, no requirement IDs added** (FR-AUT-6 and
  FR-MX-4 clarified in status only). Merge **`8b836d4`** (`fix/automation-lane-ux` from `main`
  `bf29413`: `53f274e` + `0dce37b` + `44ef266`; **10 files, +1480/−165**); review round 1
  `changes requested` → `44ef266` → delta `approve`; ASan gate on `44ef266` `ctest` **12/12**
  (`612.06 s`), unit **318 / 278 962**, `automation:*` **44/44 (2423)**; installed 0.1.5 does
  not contain the fix — 0.1.6 build/reinstall required.
- **Lane (`FR-AUT-6`):** empty lane baseline + value pill (track/master/pair/plugin, cached,
  hidden while busy / target missing, `Auto_EmptyLane` kept); value snap (volume 0.5/0.1 dB,
  pan 0.05/0.01, normalised 0.01/0.001), baseline magnet ±2 px, `Alt` disables grid + magnet,
  `Shift` drag ×0.1, horizontal-only drag keeps the value; cached hover readout `time  value`;
  shared `hitTestCurveBand`/`automationCurveHitAt`/`decideCurveBandMouseDown`; Bézier handle
  drag fixed (selection captured before the click), double-click Linear, `Esc` cancels, one
  point — no handle; no new keys (49 `Auto_*`).
- **Pair (`FR-MX-4` partial):** a member's fader/pan/fader wheel in Read+play trims the pair
  curve via the pair offset gesture (`beginPairAutomationOffsetGesture`/`offsetPairAutomation`/
  `endPairAutomationOffsetGesture`, in-place `setPointValue` from the base, one undo `Offset
  pair volume|pan automation`, one save, empty gesture no-op; refusals
  recording/rendering/open pass/no group/no curve); without a curve the static path stays;
  generic track API still refuses a member; write-on-move for a pair member still refused;
  pair write/mode/strip remain open.
- **Tests/known:** one `automation:*` run 43/44 (not reproduced; three reruns 44/44) —
  recorded; `playback_selftest` known flake.

### [1.44.0] — 2026-12-25 — Epic 8: phase 5c punch-in/out

- **Delivery note — no requirement text amended, no requirement IDs added.** Epic 8 phase 5c
  delivered (E8-5c: punch-in/out on the existing loop range — plan, Session API, recording prep
  + auto-restore, auto-stop, loop-band UI); phase 5 code complete; remaining 5d docs (this
  sync)/manual `[5]`/final owner acceptance/optional final dmg; loop-record deferred (decision
  A); no per-phase dmg; reinstall required.
- **Merge `e7781fd`** (`merge: Epic 8 phase 5c — punch-in/out (plan, Session API, recording,
  auto-stop, loop-band UI)`; `--no-ff --signoff`; branch `feat/e8-5c-punch` from `main`
  `415d04f`: `b02a3f0` (probe E8-5c.0) + `9cf3210` + `6a4c58e` + `cf3b768` + `6b0f693`; **10
  files, +4401/−17**; new `src/studio/PunchPlan.h`).
- **Review (`code-reviewer`):** round 1 `changes requested` (B1 partial punch left a silent hole
  `[in,cursor)`; B2 a stop/refusal before capture left the window muted; B3 two overlapping clips
  on an armed track — the second muted whole; B4 lost raw probe facts; minors) → `cf3b768` →
  delta #1 `changes requested` (R1 a manual stop inside the window left the silent tail; M1–M6)
  → `6b0f693` → **delta #2 `approve`** (N1–N6 non-blocking follow-ups).
- **Probe E8-5c.0 (Tracktion 3.5.0; raw cases + fact block):** no engine auto-stop at punch-out;
  `stopRecording(false)` on a playing transport inserts a clip synchronously, Session capture
  waits for the stop; overlay (`mergeMode=0`), take-stack mutes the old overlapping clip whole →
  pre-split at in/out + mute window; take file = 0.5 s pre-roll + window + 0.8 s guard, clip
  offset 0.5, clamped to `[in,out]`, partial from a cursor inside → `[cursor,out]`; count-in
  does not eat the window; dead zone `playStart < loopEnd − 0.5` → punch-out ignored,
  `(loopEnd, loopEnd+0.1)` → zero-length clip, `≥ loopEnd+0.1` → rewind to `loopStart−1.0`;
  0.5 s window with cursor on in ignored, 1.0 s applied; MIDI legacy punch — no take
  stack/mute; `WavExport` with the flag matches without; `save` writes `recordPunchInOut`,
  `open` resets the flag (points kept).
- **`PunchPlan.h` (pure, `juce_core`):** `minWindowSeconds=1.0`, `engineDeadZoneSeconds=0.5`,
  `engineRewindSeconds=1.0`, `engineRewindThresholdSeconds=0.1`, `autoStopEpsilonSeconds=1e-6`;
  `ClipSpan`, `SplitPoint{clipIndex, time}`, `Plan{splitPoints, muteClipIndices}`;
  `effectivePunchWindow(cursor, window)` = `[max(window.start, punchResolvedStart(cursor,window)),
  window.end]`; `planPunchWindow` (cuts strictly inside a clip with margin, touching not an
  overlap, already-muted excluded, all overlapping clips); `punchWindowUsable(range, min=1.0)`;
  `punchCursorZone`/`punchDeadZone`/`punchResolvedStart`; `shouldAutoStopPunchRecording`;
  `clipOverlapsWindow`; `loopband::LoopMenuState` extended (`punchArmed`, `punchToggleEnabled`),
  `loopMenuState(hasRange, looping, punchArmed, punchUsable)`, `punchLabelMinWidth=32`,
  `punchLabelRect`.
- **`Session.{h,cpp}`:** `setPunchInOutEnabled(bool, String& error)` / `isPunchInOutEnabled()`;
  flag `Edit::recordingPunchInOut` (TRANSPORT state, persists, `markAsChanged()` on actual
  change only, no undo); guards (no session / recording or pass / A-B with action `"change punch
  in/out"` + RU / concert RECORDING); `setPunchInOutEnabled(true)` turns `looping` off;
  `setLoopEnabled(true)` under armed punch refused `Engine_LoopWhilePunch`; `clearLoopRange`
  disarms punch; `setLoopRange` under armed punch allowed (`<1 s` refused at `record()`); open
  resets the flag (points survive). **`record()` with punch armed** (guards before any pass
  mutation; 5b guard first): concert → `Engine_PunchRangeRequired` → window `<1 s` →
  `Engine_PunchRangeTooShort` → dead zone → `Engine_PunchBeforePunchOut` → legacy/MIDI-armed →
  `Engine_PunchLegacyUnsupported`; prep `preparePunchTracks` on the effective window — split at
  in/out + mute window in one undo transaction "Punch in/out" (lazy, one `commitStructural`
  before the roll), no pass mutes (`beginRecordPassMutes` not called), own-mute tracking
  (`punchPrepMutedClips`); at `≥ loopEnd+0.1` `setPosition(loopStart−1.0)`; engine refusal after
  prep → pass-state rollback + prep mute restore; `finishPunchPrep`: full coverage → mutes stay,
  otherwise restore uncovered pieces (split at take edges with `minClipSeconds`; covered piece
  stays muted; user mutes untouched); zero-length take (`≤1e-6`) dropped; `close()` restores via
  `finishPunchPrep`; `createOrOpenEdit` resets prep state; live clip and `getActiveTake()`
  clamped to `[max(punchIn,loopStart), min(pos,loopEnd)]`.
- **Auto-stop:** `pollPunchRecording()` in `timerCallback` (10 Hz, message thread) before
  `pollModelRecording()`: armed && recording && !rendering && `livePosition ≥ loopEnd` (eps
  1e-6) → full `Session::stop()` (idempotent, silent, no status key); v1 deviation: the
  transport stops at punch-out (playback-continues — follow-up); no user toggle.
- **UI (`Timeline.{h,cpp}`, `TimelineLoopBand.h`):** band right-click menu — loop toggle
  (disabled while punch armed) / `Arm punch in/out` (disabled if the window is `<1 s`) / `Disarm
  punch in/out` / Clear; indication while armed: active-strength fill + `brand::error` 1 px
  frame and end posts + `PUNCH` caption (7 px mono, min width 32 px, technical all-caps token
  like `REC`) + tooltip; click on band body while armed → error via `onLoopStatus`; 5b gestures
  untouched; no transport-row button and no hotkey (follow-up).
- **i18n:** Engine `Engine_PunchWhileRecording`, `Engine_PunchInConcertTake`,
  `Engine_PunchRangeRequired`, `Engine_PunchRangeTooShort`, `Engine_LoopWhilePunch`,
  `Engine_PunchBeforePunchOut`, `Engine_PunchLegacyUnsupported`; Timeline
  `Timeline_LoopMenuPunchEnable`/`Disable`, `Timeline_LoopStatusPunchOn`/`Off`,
  `Timeline_LoopBandPunchTooltip` EN/RU.
- **Tests:** unit **316** (was 310), integration **481** (was 448); new unit (punch plan
  splits/mute/effective window/overlapping clips, cursor zones, menu state, label rect, EN/RU);
  integration 13+ cases (set/guards/mutual exclusion/clear/dirty/open reset; writes only the
  window + undo/redo; partial from inside; cursor beyond → rewind; count-in; multi-track;
  legacy/MIDI/concert refusals; engine refusal rollback + restore; manual stop mid-window tail
  audible + `WavExport`; stop at punch-in without zero-length; already-muted no empty
  transaction; overlapping clips both split; auto-stop at punch-out; stopping before punch-in no
  clip; second tick no double-insert; punch+`WavExport`); raw probe cases 5 + Session-path
  P1–P11; 5a/5b tests unchanged (additive diff).
- **Gate 2 ASan on `6b0f693` (105):** build `rc=0`; full `ctest` **12/12**, **602.32 s**
  (integration 543.69 s, unit 7.59 s); unit **316 / 278 897**; integration **481** cases;
  targeted `punch*,loop band*,loop range*,record refused*,WavExport*` **51/51 (1380 asserts)**;
  Release targeted **51/51**, regress `timeline:*,engine self-stop*,loop points survive*,WavExport*`
  **21/21 (477)**. Mac fast-set **3/3**; `check_ui_ascii.py src --i18n` → OK; `add_test=12`.
- **Follow-ups (not blockers):** N1 `close()` with an active punch roll leaves the muted window
  on disk (no capture/save); N2 `close()` between `stop()` and the `pollModelRecording` tick →
  possible old+take duplicate at save; N3 global `fullCoverage` (any take) instead of per-track
  on multi-track; N4 junk threshold `1e-6` vs margin `1e-3`; N5 junk-drop for all model takes
  (outside 5c) + orphan file; N6 `ensureTransaction` before insert; earlier: playback continues
  at punch-out, punch hotkey/button, MIDI punch, pre-roll separate from count-in, undo-transaction
  boundaries (350 ms), 5a/5b nits, `pendingTakeFiles`, `stopRecording` teardown on a playing
  transport.
- **Status:** Epic 8 phase 5c delivered in code; phase 5 code complete; remaining 5d docs (this
  sync)/manual `[5]`/final owner acceptance/optional final dmg; manual `[5]` pending; `main`
  HEAD `e7781fd`. Docs synced: `EPIC8_GAPS.md`, `MANUAL_TEST_EPIC8.md`, `EPIC8_UX_SPEC.md`,
  `PLAN_STUDIO_LEVEL.md`, `HANDOFF_MIX_MASTERING.md` §7.42/§1/§11, `HANDOFF_NEXT_SESSION.md`,
  `docs/README.md`, `USAGE.md`/`USAGE_RU.md`.

### [1.43.0] — 2026-12-25 — Epic 8: phase 5b loop band in the ruler and record-while-looping guard

- **Delivery note — no requirement text amended, no requirement IDs added.** Epic 8 phase 5b
  delivered (E8-5b: loop-band UI/gestures in the 6 px ruler strip + `record()` guard while loop
  playback is active); remaining phase 5: 5c punch UI, 5d docs/acceptance/final dmg;
  loop-record deferred (decision A); no per-phase dmg.
- **Merge `cc9cc0c`** (`merge: Epic 8 phase 5b — loop band gestures/UI and record-while-looping
  guard (E8-5b)`; `--no-ff --signoff`; branch `feat/e8-5b-loop-band` from `main` `2ebc069`:
  `2d86720` `feat(studio): Epic 8 phase 5b — loop band in ruler + record guard while looping` +
  review fix `831676a` `fix(studio): Epic 8 phase 5b review — rollback tests, band/marker
  priority, minors`; **11 files, +2038/−54**; new `src/ui/TimelineLoopBand.h` 341 lines).
- **Review (`code-reviewer`):** round 1 `changes requested` (M1 lost rollback coverage for
  Defect 1 after the guard; M2 marker conflict with the band in the 6 px strip; minors) →
  `831676a` → **delta review `approve`** (cosmetic nits only).
- **`TimelineLoopBand.h` (pure, `juce_graphics`):** band 6 px tall, 2 px inset from the top
  (rows y 2..7) only in the ruler strip; handles `▼` 8×8, hit zones ±8 px in x from the range
  edge, handle hit rows y 1..8; `resolveGesture()` priority controls (`[-][Fit][+]`/snap chip) →
  `Shift` selection → loop handle zones (resize; `Alt` = move) → marker → band body (toggle /
  `Alt` move / create on empty strip) → scrub; disabled/no-edit → `none`; `Alt` outside the
  strip unchanged; `loopMenuState()`; shared `loopband::dragThresholdPx = 3` (duplicate removed
  from `Timeline.h`). **Short range** (< 16 px) split in half (left `resizeStart`, right
  `resizeEnd`, no toggle); exactly 16 px — nearest-edge branch.
- **`Timeline.{h,cpp}`:** band paint — idle `accent`@18 %, active loop playback `accent`@30 % +
  2 px accent bar at the bottom; handles `accent` full; band painted under markers; tick/marker
  labels shifted to `y+9` (labels y 9..21, ticks y 21..25); gestures: handle drag → resize
  (`LoopRangeMath`, `Session::setLoopRange`), `Alt`+drag band/handle → move, drag empty strip →
  create, click range body → toggle loop playback (`setLoopEnabled`), right-click menu (toggle
  / `clearLoopRange`; hidden when `!hasRange && !looping`, items enabled when
  `hasRange || looping`); `Esc` cancels an unfinished press (applied live changes not rolled
  back); cursors/tooltip; hover uses the same `resolveGesture`; errors/statuses via
  `onLoopStatus` → `showStatus` (EN engine errors localised); `MainComponent` subscribes
  `onLoopStatus`, `timeline.repaint()` after open.
- **`Session.{h,cpp}` — `record()` guard while looping:** refusal before any pass-state change
  (mutes/gate/automation write/model flag/`pendingTakeFiles`/`recordSerial`), both model and
  legacy paths; EN `"Stop loop playback before recording. Loop recording is not available
  yet."` (`Engine_RecordWhileLooping`), RU «Остановите воспроизведение по кругу перед записью.
  Запись в loop-режиме пока недоступна.»; `describeEngineRecordRefusal()` looping branches kept
  as defensive/diagnostic mirror; new test hooks `getRecordSerialForTest()` /
  `hasPendingTakeFilesForTest()`.
- **i18n:** 1 engine key (`Engine_RecordWhileLooping`) + 8 `Timeline_Loop*` keys EN/RU.
- **Tests:** unit — band/handle geometry, all-owner priority, short-range split, `loopMenuState`,
  EN/RU keys; integration — create/resize/`Alt`-move/clamp/toggle + errors → callback; priority
  outside the strip; saved range open → band visible; marker flag wins over band body, loop
  handle wins over marker; hover/Esc/disabled mid-drag/empty menu; M1-fix reachable
  engine-refusal rollback tests (model merge mode, legacy MIDI) + recovery; three 5a guard tests
  retuned; model engine self-stop switched to seek.
- **Gate 2 ASan on `831676a` (105):** build `rc=0`; full `ctest` **12/12**, **553.41 s**
  (integration 495.64 s, unit 7.69 s); unit **310 / 276 895**; integration **448** cases;
  targeted new/touched **11/283** passed. Mac fast-set **3/3**; `check_ui_ascii.py src --i18n` →
  `ui-ascii: OK`, `ui-i18n: OK`; `add_test=12`.
- **Status:** Epic 8 phase 5b delivered in code; remaining 5c punch UI / 5d docs/acceptance/final
  dmg; manual `[5]` pending; `main` HEAD `cc9cc0c`. Docs synced: `EPIC8_GAPS.md`,
  `MANUAL_TEST_EPIC8.md`, `EPIC8_UX_SPEC.md`, `PLAN_STUDIO_LEVEL.md`,
  `HANDOFF_MIX_MASTERING.md` §7.41/§1/§11, `HANDOFF_NEXT_SESSION.md`, `docs/README.md`,
  `USAGE.md`/`USAGE_RU.md`.

### [1.42.0] — 2026-12-25 — Epic 8: phase 5a loop-range/playback core and record-pass safety

- **Delivery note — no requirement text amended, no requirement IDs added.** Epic 8 phase 5a
  delivered (E8-5.1 model side + E8-5.0 probe safety); remaining phase 5: 5b loop-band UI, 5c
  punch UI, 5d docs/acceptance/final dmg; loop-record deferred (decision A); no per-phase dmg.
- **Merge `116a4dd`** (`merge: Epic 8 phase 5a — loop range/playback core and record-pass safety
  (E8-5.1/safety)`; `--no-ff --signoff`; branch `feat/e8-5a-loop-core` from `main` `7b58035`:
  `0bdd55c` + review fix `6d69c9c`; **8 files, +1825/−8**; new `src/studio/LoopRangeMath.h`).
- **Session loop API:** `setLoopRange` / `clearLoopRange` / `getLoopRange` / `hasLoopRange` /
  `setLoopEnabled` / `isLoopEnabled`; range stored in the Edit's TRANSPORT state (persists, not
  undo), `looping` is the playback flag; `markAsChanged()` on actual stored-state change (no undo;
  unchanged values do not dirty). **Guards:** no session, recording / record pass, concert
  RECORDING session, A/B measurement; enabling without a range refused (`"Set a loop range
  first."`); clear resets points and `looping` (idempotent). **Open reset:** loop points survive
  reopen; transient `looping` and `recordingPunchInOut` reset on open.
- **`LoopRangeMath.h` (pure):** ordered range, minimum 0.1 s, clamp to `[0, maxEnd]`,
  non-inverting `resizeStart`/`resizeEnd`, clamped `move`, `hitTest` (`none`/`start`/`end`/`move`),
  non-finite sanitising.
- **Record-pass safety (Defects 1/2):** `record()` verifies `isRecording()` after the engine and
  rolls back mutes / monitor gate / automation write / `modelTakeActive` with canonical errors
  `Engine_LoopNoRange`, `Engine_LoopRangeNotFinite`, `Engine_LoopRangeOutside`,
  `Engine_LoopWhileRecording`, `Engine_LoopInConcertTake`, `Engine_RecordLoopTooShort`,
  `Engine_RecordLoopPunchConflict`, `Engine_RecordRefused` (+ RU); `pollModelRecording` tears the
  pass down on engine self-stop, `withRecordPassMutesLifted` re-mutes only while recording,
  `beginRecordPassMutes` skips `pendingTakeFiles`; loop does not affect `WavExport`.
- **Review (`code-reviewer`):** round 1 `changes requested` (M1 dirty) → `6d69c9c` (M1 dirty +
  minors); **delta review `approve`** (5b sync).
- **Gate 2 ASan on `6d69c9c`:** build 1492.21 s, `ctest` **12/12**, **557.05 s** (integration
  494.31 s); unit **307 / 275 906**; targeted **13/13 (301)**, regress **41/41 (5266)**,
  **12/12 (280)**; Mac fast-set 3/3; `--i18n` OK; `add_test=12`.
- **Decision A:** v1 = loop playback + punch; loop-record deferred (TE 3.5.0 probe gives 1 clip +
  hidden `_take_`/duplicates/`<Deleted>` — recovery risks); 5b adds a guard/decision for
  `record()` while `looping`.
- **Status:** Epic 8 phase 5a delivered in code; remaining 5b/5c/5d; manual `[5]` pending;
  `main` HEAD `116a4dd`. Docs synced: `EPIC8_GAPS.md`, `MANUAL_TEST_EPIC8.md`,
  `EPIC8_UX_SPEC.md`, `PLAN_STUDIO_LEVEL.md`, `HANDOFF_MIX_MASTERING.md` §7.40/§1/§11,
  `HANDOFF_NEXT_SESSION.md`, `docs/README.md`.

### [1.41.0] — 2026-12-25 — Epic 8: phase 4 follow gate, seconds-grid snap and ruler zoom controls

- **Delivery note — no requirement text amended, no requirement IDs added.** Epic 8 phase 4 code
  complete (E8-4.1/4.2a/4.2b/4.3); manual acceptance `[4]` pending; no per-phase dmg.
- **E8-4.1 — follow gate (merge `e82514c`; branch `feat/e8-4-timeline` from `main` `7cc1c11`:
  `0c521f6`; `--no-ff --signoff`; 12 files, +1272/−46; new `src/ui/TimeGridSnap.h`,
  `src/ui/TimelineRulerControls.h`).** `TimelineViewState.h` `shouldFollowTransport(isPlaying,
  isRecording, followFlag)` + `followPlayheadIfRolling(...)`; `MainComponent::refreshTimelineWindow`
  uses the gate — follow only while playing/recording; a stopped seek / playhead drag does not
  move the window; the take-tracker is unchanged. Tests: `timeline view: follow only runs while
  transport rolls`, `timeline view: stopped seek does not pan`.
- **E8-4.2a — `TimeGridSnap.h` (pure).** `nearestGrid` O(1) (`floor(t/step + 0.5 + 1e-9) * step`
  from 0; half tie → up); steps 0.1 / 0.25 / 1 s (default 0.25, `enabled=false`); `snapTime(
  candidate, gridStep, edges, threshold)` — grid quantises when the step is enabled; an edge within
  the threshold wins if closer or equal (tie → edge; ties among edges → earlier time); grid off =
  historical edge-snap; `hairlinesReadable(pxPerSecond, step, minSpacingPx=6)`; `stepFromSetting`
  strictly `"0.1"/"0.25"/"1"` (off/garbage → 0.25); `stepForSetting`. Tests: `clip snap: grid is off
  by default and steps are validated`, `clip snap: 0.25 s snaps to nearest with deterministic
  ties`, `clip snap: edge wins when closer than grid`, `clip snap: hairlines hidden below readable
  spacing`.
- **E8-4.2b — snap UI/settings.** Persist `ui.timeSnapEnabled=false`, `ui.timeSnapSeconds=0.25`
  (validated on read; `persistTimeSnap` + `persistUiState`); `snapEdgesFor` no longer generates
  every whole second O(length) — clip edges + `0` + playhead only; move/trim use `snapTime`, split
  uses `nearestGrid` (grid only; raw playhead at a clip edge), `Alt` bypasses everything; hairline
  grid in `paint` over `trackLaneArea` (alpha 0.55 `brand::border`) when `hairlinesReadable`,
  hidden only during an Alt-drag; snap chip in the ruler `Snap off/0.1/0.25/1` (left click cycles
  off→0.1→0.25→1→off, right click opens the menu, status message on change); 16 `Timeline_*` keys
  EN/RU (+ unit budgets).
- **E8-4.3 — `TimelineRulerControls.h`.** `[-] 24×20 · [Fit] 32×20 · [+] 24×20` + snap chip 76×20
  in the ruler's right cluster (gaps 4/8/8, inset 8; chip dropped on a narrow ruler; cluster valid
  from 104 px); paint/hover/disabled/tooltips/hit-test; control clicks never seek/scrub/select; a
  disabled button consumes the click with no callback; right click on the chip opens the menu;
  `TimelineViewState`: `zoomButtonStep=1.25`, `fitSpanSeconds` (floor 10 s / cap 6 h),
  `maxSpanSeconds = min(6 h, 1.05×session)`, `canZoomIn/Out`, `isFitView`, `pixelsPerSecond`;
  shared `zoomTimelineBy`/`timelineZoomIn/Out`/`timelineFit`; `pushTimelineControls` from
  `refreshTimelineWindow`; zoom anchor = playhead if in the window else centre; keyboard
  `Cmd/Ctrl+wheel`, `+/-` (1.5× step), `F/Home`, `Z` kept; Fit of a 56-minute session works.
  Tests: `Timeline view: ruler zoom buttons stop at the view limits and detect fit`, `timeline
  ruler: zoom buttons and snap chip fit inside the ruler`; integration `timeline: ruler zoom
  buttons invoke callbacks and never seek` (16 assertions).
- **Review (`code-reviewer`):** **`approve with comments`** (no blockers/majors; follow-ups:
  cluster-gap clicks fall through to scrub/seek; hairlines over the name overlay; disabled
  look/hover; `tr()` in `Timeline::paint` every frame; unused `pixelsPerSecond` helper; test gaps
  `snapTime` negative/NaN/edge boundary, chip cycle/persist, Alt-drag hairline hide, follow
  integration).
- **Gate 2 ASan (105, incremental) on `0c521f6`:** build 1451 s, `ctest` **12/12**, **537.07 s**
  (unit 8.53 s, integration 478.34 s); targeted ASan `timeline*,clip snap*,Epic 4 clip editing*` —
  unit 15/21 (431), integration 5/111. Numbers: Mac fast-set 3/3; `--i18n` OK; `add_test=12`; unit
  **304 / 273 813** (105; Mac 273 800); targeted integration `timeline*,Epic 4 clip editing*,clip
  edits:*` 6/6 (167); `automation:*,markup:*,timeline seek*` 66/66 (2 894); targeted unit 8/134;
  integration `timeline: ruler zoom buttons…` 1/16.
- **Deviations from `EPIC8_UX_SPEC.md` §7:** no 4–400 px/s clamp (R3 span model kept; min span 1 s
  ≈ 1000 px/s; max `min(6 h, 1.05×session)`; on Fit `[-]` still active to 1.05× length, `[+]`
  stops at 1 s); hairline readability threshold **6 px** (spec 8 px); alpha **0.55** (spec @60 %);
  split snaps to the grid only; button step 1.25× vs keyboard 1.5×; zoom anchor = playhead if in
  the window else centre; ruler cluster overlaps edge ticks/markers; grid painted over clips
  (0.55); with `timeSnapEnabled=false` (default) the previous whole-second snap is gone
  (edges/0/playhead only; 1 s grid explicit only).
- **Status:** Epic 8 phase 4 — code complete (E8-4.1/4.2a/4.2b/4.3); manual acceptance
  `MANUAL_TEST_EPIC8.md` `[4]` pending with the owner; installed dmg `c167ee3d…`/`d0d09ea9…` does
  not contain E8-3/E8-4/R7; `main` HEAD `e82514c`. Queue: phase 5 (E8-5.0 mandatory probe of
  Tracktion 3.5 loop/punch semantics → E8-5.1 loop-range + loop playback → 5.2 loop band/gestures →
  5.3 loop-record → 5.4 punch-in/out → 5.5 guards/i18n/acceptance) → final acceptance / optional
  dmg.
- **Docs synced:** `EPIC8_GAPS.md`, `MANUAL_TEST_EPIC8.md`, `EPIC8_UX_SPEC.md`,
  `PLAN_STUDIO_LEVEL.md`, `HANDOFF_MIX_MASTERING.md` §7.39/§1/§11, `HANDOFF_NEXT_SESSION.md`,
  `USAGE.md`/`USAGE_RU.md`, `docs/README.md`.

### [1.40.0] — 2026-12-25 — Epic 8: phase 3 runtime diagnostics, 28 px status strip and active-channel meters

- **Delivery note — no requirement text amended, no requirement IDs added.** Epic 8 phase 3 code
  delivered (E8-3a + E8-3b; E8-3.1/3.2/3.3 partial, E8-3.4 tests); manual acceptance `[3]`
  pending; no per-phase dmg.
- **E8-3a — runtime diagnostics triad + 28 px status strip (merge `678374a`; branch
  `feat/e8-3a-runtime-diagnostics` from `e319528`: `ab6ed79` + review fix `05aaa7b`; 11 files,
  +1463/−8; new `src/ui/RuntimeDiagnostics.h`).** Pure model: CPU thresholds on the quantised
  integer percent `<70 ok / 70–90 warn / >90 overload` (69.6→70 warn, 90.2→90 warn, 90.6→91
  overload — value and colour from the same integer); XRUN `0 / 1–9 / ≥10` in a **2 s** activity
  window (monotonic `getMillisecondCounterHiRes`, re-baseline off→on / counter decrease / device
  change, overflow cap 9999); offline ≠ 0 (`--`); `xrunAvailable=false` → `--` (never a fake 0);
  overload blink 1 Hz 50 %; LAT/CPU/XRUN formatting; `worstCaseState` 9999.9/100/9999. Engine:
  `AudioEngine::getCpuUsagePercent()` (Tracktion `DeviceManager::getCpuUsage()`×100, clamp 0..100,
  0 without device) and **`AudioEngine::getXRunCount()`** (`getCurrentAudioDevice()` → `isOpen()`
  → `device->getXRunCount()`; JUCE public API, CoreAudio `getNumOverloads`/ALSA underrun+overrun,
  **no Tracktion patch**; `<0`/no device → `-1`), pure `diagnostics::xrunReading(deviceOpen, raw)`;
  message-thread poll at 30 Hz, `diagState` synced each tick, early-out by displayed-value change
  (CPU int, latency tenth, xrun count/available, deviceOpen, activeChannels); audio callback
  untouched. UI: status strip **28 px** (was 22) `message | triad LAT·XRUN·CPU | compact meter`,
  1 px separators inset 8, `minMessageWidth=140`, narrow-window drop order (meter reserved first
  from the right; triad dropped first, then meter), `statusLabel` = message zone (policy/sticky/
  error-wins/hotkey gate Space/+/−/F untouched), `recordHudLabel` 18 px / action row unchanged;
  triad/meter tooltips (shortened, composite ≤ 360 px EN/RU, work during export before
  `anyExportBusy()`); export dims triad/bars/labels/trough to 60 %; overload blinks 1 Hz; compact
  meter only active channels — stereo L/R 2×6×16, mono one bar `Mono`, 0 active/offline `--`;
  `Session::peekInputMeter` + ballistics in `pumpMeters` (30 Hz); cached labels; `MeterPanel`/
  `InputMeter`/`RecordHud` not reworked. i18n: 9 keys `Diag_Latency/Xrun/Cpu/Separator/
  ValueUnavailable/Tooltip/OfflineTooltip/XrunUnavailableTooltip/MeterTooltip` (EN ASCII, RU;
  `--` instead of `—` and ` | ` instead of ` · ` because of the ASCII guard).
- **E8-3b — active input channels in stable L/R pairs (merge `6a80bec`; branch
  `feat/e8-3b-input-meters` from `678374a`: `9949f5e`; 4 files, +648/−51; new
  `src/ui/InputMeterPairs.h`).** Pure model: active = `enabled + (track-bound || armed)` within
  `activeChannelCount`; fallback to `enabledInputs()` when the in-use set is empty (setup
  metering); `0` → empty; fixed hardware pairs (1+2, 3+4, …; odd → L, even → R; `id=(h-1)/2`,
  `slot = h-1` matching `InputLevels`/`peekInputMeter`); both active → stereo L/R, one → mono
  (never half a pair), inactive hidden; stable ids/order (no flicker); `pairCaption`
  `"15/16"`/`"14"`; `levels` peak/rms; XR18 14/15/16 → mono `14` + stereo `15/16`. UI:
  `MeterPanel` IN mode on pairs — stereo: group with pair caption + `L`/`R` bars (`PairReadout`
  via `session.peekInputMeter(slot)`), mono: caption `14` + `Mono` bar; 0/offline → quiet `--`;
  `MASTER`/`MeterPanelSource::decide`/`getPreferredWidth`/collapse/ballistics unchanged; legacy
  fallback (model without inputs) kept with device clamping; no new i18n keys
  (`InputMeter_Mono`, `Diag_ValueUnavailable`). `InputMeter`/`MixerStripMeter`/status strip/
  `MainComponent`/Sidebar untouched.
- **Review:** 3a 1st round `changes requested` (M1 CPU level from raw float / stale `diagState`;
  M2 XRUN not wired despite available `getXRunCount()`; minors m1–m10) → `05aaa7b` → delta
  `approve with comments`; 3b `approve with comments` (no blockers/majors).
- **Gate 2 ASan (105):** `05aaa7b` — build 1477 s, `ctest` **12/12**, **538.47 s**; `9949f5e` —
  build 1473 s, `ctest` **12/12**, **533.89 s** (unit 7.53 s, integration 476.21 s). Numbers: Mac
  fast-set 3/3; `--i18n` OK; `add_test=12`; unit Mac 293 / 273 037, 105 293 / 273 050 (3a),
  **296 / 273 162** (3b; `input meters*` 3/112); `runtime diagnostics*` 8/8 (384); 105 integration
  targeted 1/15 and `compact meters*,master meter*,runtime diagnostics*` 3/3 (88) (3a), 4/4 (95) +
  5/5 (107) (3b); targeted ASan unit 11/496, integration 4/95.
- **Risks / follow-ups (not blockers):** live XRUN on real dropouts unverified headless; 28 px /
  tooltip / micro-meter visual manual; Tracktion CPU smoothed, not per-core; no per-phase dmg;
  README wording; `inputSlotsForHardware` stale/test-only; `==` ignores peak/rms; fallback when
  all disabled; pair rebuild at 30 Hz in MASTER/collapsed; out-of-range helper tests.
- **Status:** Epic 8 phase 3 — code delivered; manual acceptance `MANUAL_TEST_EPIC8.md` `[3]`
  pending with the owner; installed dmg `c167ee3d…`/`d0d09ea9…` does not contain E8-3a/3b or R7;
  `main` HEAD `6a80bec`. Queue: phase 4 remainder (E8-4.1 follow-gate, E8-4.2a/b seconds-snap,
  E8-4.3 zoom buttons/verification) → phase 5 (probe Tracktion loop/punch → loop-range/playback →
  loop-record/punch-in/out) → final acceptance / optional dmg.
- **Docs synced:** `EPIC8_GAPS.md`, `MANUAL_TEST_EPIC8.md`, `EPIC8_UX_SPEC.md`,
  `PLAN_STUDIO_LEVEL.md`, `HANDOFF_MIX_MASTERING.md` §7.38/§1/§11, `HANDOFF_NEXT_SESSION.md`,
  `docs/README.md`, root `README.md`.

### [1.39.0] — 2026-12-24 — Epic 9: R7 mentor v1 (context.json export, opencode skill/agent, verifier)

- **Delivery note — no requirement text amended, no requirement IDs added.** FR-MM-16 **partial**:
  R7-1/R7-2/R7-3 delivered (out-of-app); in-app Assistant — separate owner decision (NG12
  amendment), not in v1; `JUCE_USE_CURL=0`. **R7** merge **`338ca03`** (`feat/r7-mentor` from
  `main` `2a525b6`: `5d190fd` `feat(studio): R7-1/R7-2/R7-3 mentor v1 — context.json export,
  opencode skill/agent, verifier` + fix `130db15` → merge `338ca03`; `--no-ff --signoff`; 17
  files, +3 445/−4). Review `code-reviewer`: 1st round `changes requested` (M1 verifier/exporter
  canonical ordering `compareNatural` + ignore-case vs Python code-point — `Bus 2/Bus 10`,
  `Song 2/Song 10`, mixed-case warnings; M2 verifier `-60..12` vs engine `-100` mute-detent; M3
  `guide.sha256` empty for an installed build / absolute docs path in the binary + sample sha of an
  empty string; minors: conflicts with headless flags, scrubbing of all absolute paths, verifier
  patterns, tests for buses/sends/return/warnings, deny `execute`/`.env*` + `.opencode/` in
  `.gitignore`, README v2 paths, CLI errors) → `130db15` → delta **`approve with comments`** (no
  blockers/majors). Gate 2 ASan on `130db15` (105, incremental): build 1 637 s, `ctest` **12/12**,
  **539.44 s** (unit 11.49 s, integration 477.93 s); targeted ASan `mentor context*,concert
  session:*` 12/12 (310). Numbers: Mac fast-set 3/3; unit Mac **285 / 272 291**, 105
  **285 / 272 304**; targeted `mentor context*,export CLI*` 4/235; integration 105
  `mentor context*,concert session:*` 12/12 (310); `mentor/acceptance/test_verifier.py`
  **21 tests OK**; CLI `check_mentor_context` Mac+105 rc 0; `--i18n` OK; `add_test=12`.
- **R7-1 — `studio/mentor/context.json` export (`src/studio/MentorContext.h`,
  `MentorContextExport.{h,cpp}`, `ExportCli.h`, `src/main.cpp`, `CMakeLists.txt`).** Schema v1:
  `schemaVersion`, `generatedAt` UTC `Z`, `tool`, `session{slug,name,root:".",editFile,studioDir,
  sampleRate,channels,editLengthSeconds,source}`, `tracks[]` (`index,name,role?,gainDb` −100…12,
  `pan`, `muted`, `linkedGroup?`, `plugins[]` builtin `{kind,builtin,name,enabled,params}` /
  external `{kind,format,vendor,name,enabled,missing}` — **no `state`/base64**, `clipsCount`;
  return tracks excluded), `buses[]`, `sends[]`, `master{gainDb,plugins[],masteringTargets}`
  (`dither=false`), `regions[]` (+`hasScene`), `markers[]`, `metrics[]` (only `measured` from
  `studio/Renders/**/*.report.json`, LRA dropped), `warnings[]` (all absolute paths scrubbed to
  `<path>`, root → `.`), `guide{path:"docs/MIXING_GUIDE.md",sha256}`. Canonical plain code-point
  order (buses/sends/regions/markers/metrics/params/warnings; warnings exact-dedupe); repeat
  byte-identical except `generatedAt`. Read-only from `Session`/`StudioProject` (`persist=false`;
  `raw/`, `studio/session.tracktionedit`, `notes.json`, `record.json` unchanged); atomic write
  (tmp+rename, mkdir). CLI `--open-project <dir> --export-context [<file>]` (default
  `<root>/studio/mentor/context.json`); without `--open-project` / with `--verify` / `--apply-mix` /
  render flags / early headless flags (`--version`, `--list-devices`, `--list-plugins`, `--measure`,
  `--selftest-*`, `--record-session`, `--rebuild-from-record`, `--bench-project`) → exit 2 before
  `--version`; destinations inside `raw/`/`audiofiles/`/`record.json`/`journal.jsonl`/`report/` →
  exit 2; write error → exit 1, old file intact. Compile-time `RAW_RADIO_STUDIO_GUIDE_SHA256`
  (`file(SHA256 docs/MIXING_GUIDE.md)` in app+integration; absolute `RAW_RADIO_STUDIO_DOCS_DIR`
  removed; empty sha only with a guide warning).
- **R7-2 — `mentor/opencode/` (v2 layout):** `skills/studio-mentor/SKILL.md` (triggers mentor/
  mixing/mastering; read `context.json` → `docs/MIXING_GUIDE.md`/USAGE; quote numbers/plugins from
  context/guide, do not invent; do not touch `raw/`, do not run metadata commands; read-only; answer
  in the request language; NG12 — no in-app, no hearing, no mutations);
  `agents/studio-mentor.md` (v2 permissions deny `edit`/`shell`/`execute`/`subagent`/`webfetch`/
  `websearch`/read `.env*` and `*.env*`; no `model`; read-only); `README.md` (v2 paths, copy or
  symlink into `.opencode/` or `~/.config/opencode`, placeholder `http://<ollama-host>:11434`,
  `ollama list` / `ollama pull <model>`, no real addresses/models/secrets). `.gitignore` adds
  `.opencode/`, `__pycache__/`, `*.pyc`.
- **R7-3 — verifier + acceptance:** `scripts/check-mentor-context.py` (stdlib, no network: schema/
  types/ranges −100…12/code-point order/duplicates/forbidden keys and values — `state`/`base64`,
  `KEY`/`TOKEN`/`PASSWORD`, `ftp`/`ws`/`wss`/`s3`/`file://` URLs, private/loopback IPv4, IPv6
  `::1`/`fc`/`fd`/`fe80`, absolute `/Users,/home,/root,/tmp,/private,/var,/etc,/opt,/Volumes,/mnt,
  /Applications` and Windows paths; `guide.sha256` empty only with a guide warning, invalid → FAIL;
  `token` in a track name is not a false positive) — **21 unittest**; `mentor/acceptance/README.md`
  (5 acceptance cases A1–A5 — **pending**, no results claimed), `sample-context.json` (valid;
  sha `840f92b4…bc0c9` = real SHA256 `docs/MIXING_GUIDE.md`), `test_verifier.py`;
  `tests/check_open_project_verify.py` adds `check_mentor_context` (fresh/repeat/custom/write-fail/
  raw-guard/early-flag/buses+sends+verifier/compiled guide hash vs current `docs/MIXING_GUIDE.md`).
- **Decisions:** v1 = R7 out-of-app; in-app Assistant/`--agent` — separate owner decision (NG12
  amendment); `JUCE_USE_CURL=0`; on 105 `qwen2.5vl:7b` has no tool-calling — model/address outside
  the repo, chosen by the owner; 5 acceptance cases A1–A5 — **manual owner run with a real
  Ollama/tool-calling model pending**.
- **Follow-ups (not blockers):** `CMAKE_CONFIGURE_DEPENDS` for `docs/MIXING_GUIDE.md` (manual
  incremental build without reconfigure would keep the old sha); tighten `scrubAbsolutePaths`
  (boundary-aware root, spaces in paths, lowercase Windows drives); extend `isSessionSourcePath`
  with `session.json`, `studio/session.tracktionedit`, `studio/notes.json` (and optionally `mix/`,
  `master/`, `delivery/`) or document; verifier `/usr,/srv,/data`; comments («refused before
  opening» — guard after `openConcertSession(persist=false)`); symlink-guard; 5 acceptance cases
  with a real model.
- **Docs synced:** new `MANUAL_TEST_AGENT.md`, `EPIC9_GAPS.md` §5.7, `PLAN_STUDIO_LEVEL.md`
  §5.7/§6/§7, `HANDOFF_MIX_MASTERING.md` §7.37/§1/§11, `HANDOFF_NEXT_SESSION.md`,
  `USAGE_RU.md`/`USAGE.md` §20, `docs/README.md`.

### [1.38.0] — 2026-12-24 — Epic 9: P5-1 on-site, P5-2 plugin repository, package R audit, new dmg + Epic 8 E8-0.1 sync

- **Delivery note — no requirement text amended, no requirement IDs added.** FR-MM-15 partial
  (on-site P5-1 facts, candidates not approved), FR-MM-17 partial (mono-check delivered `3f0acce`;
  own plugin repo `543f279`; external on-site done, pending editor/GUI/ffmpeg cross-check/LSP mac/
  owner approval), FR-MM-16 (R7 plan ready, implementation pending).
- **P5-1 on-site (105 + macOS scan, 2026-12-24):** x42-dpl v0.7.3 (master chain, TP ON −0.981
  dBTP at threshold −1, threshold −3 → −2.981, state base 459/460 B, `dpl:mono` 455 B, recipe
  1133 B, reopen+recipe identical, `monoSum` delta 0.000 on L=R); LSP 1.2.38 (official archive
  39 013 963 B sha256 `ec42b59e…`, version 0.39, 35 params, state 2183 B, `ovs=22` True Peak/
  24-bit + `boost=0` → TP −1.000 dBTP, caveat `boost=1` shifts ceiling to 0 dBFS; install instead
  of apt 1.2.14); macOS scan only (`dpl` visible via `--list-plugins`); pending: LV2 editor/GUI,
  `ffmpeg ebur128`, end-to-end −13.5 LUFS, LSP mac, live callback. Facts — `PLUGIN_SET.md` §4;
  manual — `MANUAL_TEST_P5.md` `[5-1]`; guide — `MIXING_GUIDE.md` §6.1/§8.3/§8.4; epic —
  `EPIC9_GAPS.md` §5.6.
- **P5-2 own plugin — local repo `raw-radio-studio-stereo` (`543f279`, local, no remote):** mono-safe
  M/S widener, parameters `width` 0…2 / `delay` 0…30 ms / `decay` 0…0.95 / `mono_compatibility`
  0…1 / `mix` 0…1 / `low_cut` 0…500 Hz / `bypass`; AGPLv3; JUCE 9.0.3 gitlink; macOS arm64
  `rrs_stereo_tests` 16 / 119 329, `ctest` 1/1, VST3 + AU built; Linux/CI and remote pending;
  not bundled (NFR-L-5) — `PLUGIN_SET.md` §4.5, `MANUAL_TEST_P5.md` `[5-2]`.
- **Package R — read-only audit of `~/concerts`:** reclaim NOT needed (over-allocation max
  3 590 B/file, total 218 014 B, no GiB tails; `cm record verify` OK on temporary clones; `~/concerts`
  unchanged, 49G, Avail 164Gi); cleanup candidates 12.22 / 14.02 GiB — owner decision only, NOT
  deleted (do not touch `concert-2026-12-12`, `concert-19-12-2026-full`; no glob
  `concert-19-12-2026*`) — `EPIC9_GAPS.md` §5.6 / §4.2 п.20.
- **New dmg install (0.1.3, build `a1dbdf4`/code `a922bbe`):** binary `d0d09ea9…` 33 118 144 B;
  dmg `c167ee3d…` 15 295 314 B, `hdiutil verify` VALID; fast-set 3/3; installed — awaiting owner
  acceptance; rollback `…20261224T165747Z/` = prior `f52f156` (`51fd6e04…`) — `HANDOFF_MIX_MASTERING.md`
  §7.35/§1.
- **Epic 8 E8-0.1 sync:** 1a/1b/2 delivered (`3c710cc`, `a0b4dfd`, `d0359a4`); input routing &
  recording semantics delivered (`871e6c1`…`f1a3180`, `a0b4dfd`, `d0359a4`; deferred shared-span
  trim/engine-switch); phase 4 partial via R3-5 `d91b3b2` (`TimelineViewState`, zoom/pan/fit/follow,
  persist `ui.timelineView`; remaining seconds-snap off/0.1/0.25/1 + grid/indicator, follow only
  while playing/recording, `[-][Fit][+]`, range check); phase 3 and phase 5 not started; plans
  E8-3.x/4.x/5.x; orchestrator defaults: XRUN `—/unavailable` (LAT+CPU now, no Tracktion patch),
  compact meter in status line + pairs in `MeterPanel`, loop gesture only in 6 px band, loop/punch
  model-driven only (concert/legacy refused), no per-phase dmg; new `MANUAL_TEST_EPIC8.md`
  skeleton — `EPIC8_GAPS.md`, `EPIC8_UX_SPEC.md`, `MANUAL_TEST_EPIC8.md`.
- **R7 agent plan:** v1 = R7 (`studio/mentor/context.json` + opencode skill/agent + 5 acceptance);
  in-app Assistant — separate owner decision (NG12 amendment); `JUCE_USE_CURL=0`; on 105
  `qwen2.5vl:7b` lacks tool-calling — owner chooses; plan ready, implementation pending —
  `EPIC9_GAPS.md` §5.7.
- **Docs synced:** `PLUGIN_SET.md`, `MIXING_GUIDE.md`, `MANUAL_TEST_P5.md`, `EPIC9_GAPS.md`,
  `EPIC8_GAPS.md`, `EPIC8_UX_SPEC.md`, `MANUAL_TEST_EPIC8.md`, `PLAN_STUDIO_LEVEL.md`,
  `HANDOFF_MIX_MASTERING.md`, `HANDOFF_NEXT_SESSION.md`, `docs/README.md`.

### [1.37.0] — 2026-12-24 — Epic 9: P0.5b engine error localisation (UI-boundary Engine_* catalog)

- **Delivery note — P0.5b engine error localisation delivered (architecture (b); no requirement
  text amended, no requirement IDs added).** Three packages on `main`:
  - **P0.5b-1** — branch `feat/p0-5b-engine-i18n` from `main` `1dc1682`: `17c2f65` → **merge
    `bcf2837`** (`merge: P0.5b-1 engine error i18n infrastructure (EngineStatusText, Engine_*
    catalog)`). Delivered: `src/ui/EngineStatusText.{h,cpp}` (`localizeEngineMessage`/
    `localizeEngineMessages`/`sessionStatusText(String)`; inline `sessionStatusText(Session)` in
    `SessionStatusText.h`, `sessionRefusalText` alias, `isConcertChannelLockRefusal` compared by
    EN, `Concert_ChannelLockedStatus` kept), `RRS_ENGINE_TEXT_KEYS` first inside
    `RRS_UI_TEXT_KEYS`, 13 pilot `Engine_*` (verbatim from the engine) + RU, `applyPlaceholders`
    single-pass, `tools/check_ui_ascii.py` expands nested key macros, `EngineStatusText.cpp` in
    CMake app/unit/integration, 7 unit tests. Review `approve with comments` (m1 where-edge,
    m2 integration, m3 drift constants, m4 comments, m5 nits). ASan gate on `17c2f65`: build
    1 394 s, `ctest` **12/12**, `526.00 s`.
  - **P0.5b-2** — branch `feat/p0-5b-engine-coverage` from `bcf2837`: `8434a64` → **merge
    `5c937d1`** (`merge: P0.5b-2 engine error localisation — catalog coverage and UI boundary
    wiring`; 17 files, +1 202/−85): **+177 `Engine_*`** (190 total) — Session common guards/
    inputs/MIDI/clips/submix/cue/insert/presets/warnings, A/B (all refusals/load/measure/…),
    mastering, automation, export/render (`WavExport`/`StemsExport`/`RegionExport`/
    `RenderReport`/region scenes + `Cancelled` → «Отменено» classified by EN), plugins/FX;
    wiring `localizeEngineMessage(s)` in `MainComponent`, `FxPanel`, `MarkerListPanel`,
    `MixerPanel`, `InputsTracksPanel`, `PluginBrowser`, `RoutingPanel`, `AbReferenceUiModel`,
    `MasteringSettingsDialog`, `MixFileModel.h`, `PluginTransferUiModel.h`; classifiers before
    localisation; `lastError`/out-errors/report JSON/CLI/logs EN. Tests: unit 281 / 228 727
    (`ui engine text:*` 8/8); integration `engine status i18n: UI surfaces localise engine
    errors under RU and stay canonical under EN` (57). ASan gate on `8434a64`: build 1 386 s,
    `ctest` **12/12**, `526.64 s`; targeted ASan `ui engine text*,ui text*` 16/98 062,
    `engine status i18n*,automation:*` 43/2 329.
  - **P0.5b-3** — branch `feat/p0-5b-engine-rest` from `5c937d1`: `e78bde0` + review-minor fix
    `2af7021` → **merge `a922bbe`** (`merge: P0.5b-3 engine error localisation — residual
    coverage, argument dictionary and device/open/recipe/concert surfaces`; 14 files,
    +1 354/−29): **+205 `Engine_*`** (395 total) — trim templates, `No mix scene for this
    region.`, `No input assigned…`/`No input device is open…`/`Arm a track before recording.`,
    `RenderReport`/`WavExport`/`Stems` (`Could not remove the new destination file: {path}`,
    `Backup is missing: {path}`, …), `\n`-templates (export/studio/destination/session dir/
    `Failed to save the session:\n{path}`/writable/journal …), `Engine_CouldNotStartOfflineRender`,
    Device (`AudioEngine`/`DeviceError.h` busy/not found/failed + `DevicePanel`),
    `ConcertRecordDialog` (`result.error`/`space.message`), `MixRecipe` ~55 common reason
    fragments + where-path verbatim + `MixRecipeApply`, `PluginSettingsTransfer`,
    `StudioProject` (errors + 15 warnings), `AudioImport`, `ConcertRecordSetup`,
    `ConcertRecording` UI warnings, `InputTrackModel`/`InputGrouping`, A/B measure, WAV export.
    RU argument dictionary `localizeEngineArgument`/`russianEngineArgument`: `{parameter}`/
    `{label}` volume/pan, `{action}` (23/23 `rejectAbMeasurementMutation` phrases), `{owner}`
    (`track …` → «трек …»), `{inputs}` (`N input(s)` → «N вх»), `{limit}` (`of N min`/`reserving
    N min`, incl. 1..9 min — fixed in `2af7021`), `{scope}` (`track N`/`bus "X"`/`clip "X" on
    track N`/`master`), unknown values verbatim; RU strings via `fromUTF8`; where-prefix guard —
    a prefix already containing non-ASCII is not translated; neutral wording
    `Engine_NotEnoughDiskForTake` «({n} кан.)». Review `approve with comments` (m1 `{limit}`
    bug, m2 `{scope}`, m3 guard, m4 grammar, m5 cache, m6 tests) → `2af7021` closed m1/m2/m4/m6;
    m3/m5 follow-ups. Numbers: unit **282 / 272 100**; `engine status i18n` 1/1 (98); targeted
    63/63 (2 543) after the fix (172/172 / 11 230 on `e78bde0`); Mac fast-set 3/3; `--i18n` OK;
    `add_test=12`. ASan gate on `2af7021`: build 1 403 s, `ctest` **12/12**, `531.32 s`
    (integration 476.40 s); targeted ASan `ui engine text*,ui text*` 17/17 (141 422),
    integration `engine status i18n*` 1/1 (98).
  - **Architecture / contract:** engine (`src/studio/**`) remains canonically **EN**
    (`lastError`/out-`error`/warnings) — ~706 existing EN checks stay green; the UI translates
    at display time through `EngineStatusText` by the `Engine_*` table in the existing `UiText`
    catalog (EN table = canon, RU in `UiTranslationsRu.cpp`, fallback EN, EN mode no-op,
    idempotent; arguments — names/paths/paramIDs/numbers/JSON paths — verbatim; recursion only
    `{error}`/`{reason}` to depth 3; `where: reason`; `warning:`/`error:` prefixes). **Not
    translated:** CLI (`main.cpp`), JSON report (`RenderReport` `measureError`/`warnings`/
    `ok:false`), logs/diagnostics, undo names, raw Tracktion/JUCE/ALSA/plugin texts, technical
    codes/paths/names; not all ~190 `MixRecipe` reasons (common fragments + where-path verbatim;
    uncovered/composite ` (skipped)` fallback EN); `rollback incomplete:`/`unknown restore
    error`; recorder log lines/composite xrun warning; where-prefix with Cyrillic (guard). No
    live switch (like P0.5); no case/pluralisation (neutral wording). New `Engine_*` keys must
    be appended to the catalog when new engine messages appear; moving canonical EN strings to
    engine constants (drift protection) is an optional follow-up.
  - **Follow-ups (not blockers):** m3 — replace the character-heuristic guard with an explicit
    "already localised" flag; m5 — cache/index of parsed templates (395 keys / 164 templates;
    message-thread only, not in `paint`); drift constants + catalog auto-check; dictionary for
    new `{action}`/`{limit}`/`{inputs}` values (unknown verbatim); remaining recipe reasons/
    composite `(skipped)`; Device/HUD/ConcertRecordDialog RU visuals manually; old RU terms
    («армить/тейк») — optional.
  - **Status:** P0.5b (1/2/3) delivered in code; manual acceptance per `MANUAL_TEST_I18N.md`
    §8 — pending with the owner; installed `f52f156` unchanged; new dmg — by owner decision.
    Docs synced: `MANUAL_TEST_I18N.md`, `USAGE_RU.md`/`USAGE.md` §16, `PLAN_STUDIO_LEVEL.md`
    §1.5b, `EPIC9_GAPS.md` §5.4z11, `HANDOFF_MIX_MASTERING.md` §7.34, `HANDOFF_NEXT_SESSION.md`,
    `docs/README.md`, `PLUGIN_SET.md` §4 on-site identity (105).

### [1.36.0] — 2026-12-24 — Epic 9: P5-3.1 mono-check measurement

- **Delivery note — P5-3.1 mono-check measurement delivered (FR-MM-17, NG9; no requirement text
  amended, no ID added; P5-1/P5-2/P5-3.4 pending).** Branch `feat/p5-3-mono-check` from `main`
  `45054a5` (P5-0 docs): `51962f8`
  (`feat(studio): P5-3.1 mono-check measurement via engine meter (FR-MM-17)`) + `3284b4c`
  (`fix(studio): feed folded mono duplicated to 2ch LoudnessMeter`) → **merge `3f0acce`**
  (`merge: P5-3.1 mono-check measurement — folded mono meter fields in --measure and report
  (FR-MM-17, NG9)`; `--no-ff --signoff`; **8 files, +362/−1**; new `src/studio/MonoSum.h`).
  Review `code-reviewer`: **`approve with comments`** on `3284b4c` (no blockers/majors; F1 —
  `MONO_CHECK.md` §2/§3/§4/§5/§7 described a 1-channel meter while the code is 2-channel
  dual-mono; m1 — no CLI `--measure` auto-test (manual check ok); m2 — `monoBuffer` allocated
  for a mono file too). **ASan gate on `3284b4c` (105, incremental):** build `1 366 s`,
  `ctest` **12/12**, **`527.53 s`** (integration `473.45 s`, unit `7.43 s`); targeted ASan
  `mono check:*`, `mastering render*`, `WavExport*`, `render report*`, `region export*`,
  `stems export*`, `A/B reference:*` — **41/5 376**. Numbers (Release, 105): unit
  **272 / 193 325** (Mac 272 / 193 312); targeted 41 cases (5 374 assertions); Mac fast-set
  3/3; `--i18n` OK; `add_test=12`.
  - **`src/studio/MonoSum.h`** (pure inline): `foldGain = 0.5f`, `foldSample(L,R) =
    0.5*(L+R)`, `foldStereoToMono`, `computeDeltaStereoMonoLu` (non-finite → 0).
  - **`WavExport.h/.cpp`:** `WavFileMeasurements` (alias `Measurements`) additive
    `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu`
    (`= monoSumIntegratedLufs − integratedLufs`). `measureFileControlled` (common path for
    `--measure` and the background report measurement): one streaming pass
    (`blockSize = 16384`, no full-file load), a **second `te::LoudnessMeter` (2 channels)** on
    the folded mono: `mono = 0.5*(L+R)` **duplicated to L and R** (dual-mono) so BS.1770 sums
    channels like the stereo file's meter; mono file — no second meter, fields copied from
    `integratedLufs`/`truePeakDb`, `delta = 0`; `>2` channels — only the first L/R are folded
    (the existing stereo `integratedLufs` still counts all channels); `monoSumTruePeakDb` —
    TP of the folded signal (duplication does not change TP); existing fields/`valid`/`error`/
    cancel untouched; NG9 — engine `LoudnessMeter` only.
  - **`RenderReport.h/.cpp`:** the same 3 fields in the JSON `measured` additively; on
    `measureError` — `measured:null`, `ok:false`, `measureError`, no new keys; `ok`/`targets`/
    `masterChain`/`selection`/`ab` unchanged.
  - **`src/main.cpp`:** `--measure` JSON prints the 3 fields additively (usage header comment
    only; no per-field `--help`).
  - **Tests:** unit `mono check: fold-down arithmetic and stereo/mono delta` (17),
    `render report:*` (81, incl. failure with no new keys); integration `mono check: engine
    meter on folded mono and delta contract` (real WAVs + engine meter: correlated, anti-phase,
    wide, mono, 4-channel, silence, missing file), `mastering render:*` extended (`measured`
    fields); regress 41/5 374; existing tests not weakened.
  - **Measured values** (48 kHz/24-bit, 1.5 s, amplitude 0.5; engine meter): correlated `L=R`
    (440 Hz) → `delta = 0.0`, `monoSumIntegratedLufs = −6.7036` (= `integratedLufs`),
    `monoSumTruePeakDb = −6.0206` (= TP); wide (L 440 / R 660) → `delta = −3.0104`,
    `monoSum = −9.6367` (stereo `−6.6263`), `monoSumTruePeakDb = −6.439`; anti-phase (`L=−R`)
    → `monoSum = −100 LUFS` (floor), `monoSumTruePeakDb = −100`, `delta = −93.2964`; mono file
    → fields = existing, `delta = 0.0`; hard-panned/one-sided stereo → `delta ≈ −3.01 LU`
    (interpretation note); 4 channels → `monoSum` independent of ch3/ch4 (equals the
    correlated stereo reading); silence → `−100/−100`, `delta = 0`; missing file → invalid (as
    before).
  - **Docs synced (review F1):** [`MONO_CHECK.md`](MONO_CHECK.md) §2 (dual-mono feed + the
    BS.1770 reason + `>2` channels caveat), §3 (dual-mono reading; mono file 1-channel reading
    not comparable in absolute LUFS with dual-mono), §4/§7 (facts and interpretation: `delta ≈
    0`, ≈ −3 LU for wide/uncorrelated or hard-panned, anti-phase collapse to floor; −1…−2 LU a
    guide, not a gate), §5 (surface: `--measure` JSON and `.report.json` `measured`; no
    per-field `--help`), §7 (tests/gates); `MANUAL_TEST_P5.md` (`[5-3]` filled, fact block),
    `MIXING_GUIDE.md` §6.1/§10.2, `USAGE_RU.md`/`USAGE.md`, `PLAN_STUDIO_LEVEL.md` §5.5,
    `EPIC9_GAPS.md` §5.6, `HANDOFF_MIX_MASTERING.md` §1/§7.33/§11, `HANDOFF_NEXT_SESSION.md`,
    `docs/README.md`.
  - **Follow-ups (not blockers):** m1 — CLI `--measure` auto-test/smoke; m2 — do not allocate
    `monoBuffer` for a mono file; P5-1 on-site external plugins; P5-2 own plugin; P5-3.4
    guide/examples `MIXING_GUIDE §6.1`; manual acceptance `[5-3]` on a new build.

### [1.35.0] — 2026-12-24 — Epic 9: P5-0 docs — ADR 0006 Accepted, mono-check contract (MONO_CHECK), P5 manual skeleton

- **Delivery note — P5-0 docs delivered (docs-only; no requirement text amended, no ID added;
  P5-1..P5-4 pending).** Commit `docs: P5-0 — ADR 0006, mono-check spec and P5 manual skeleton`
  on `main` (local, not pushed).
  - **ADR 0006 Accepted** — [`adr/0006-stereo-spread-and-own-plugins.md`](adr/0006-stereo-spread-and-own-plugins.md)
    (recorded 2026-12-24 for the owner decisions **D34 / FR-MM-17** of 2026-12-19): no bespoke
    width DSP in the studio core (NG9 / FR-MM-2); external plugins through the existing public
    host (VST3/LV2/AU, in-process per D23, out-of-process scan, `PLUGIN_SET.md`); own plugin
    (Haas / channel delay / doubler) as a **separate plugin project** (default repository name
    `raw-radio/raw-radio-studio-stereo`, AGPLv3, JUCE 9.0.3 pinned + CMake, VST3 macOS arm64 +
    Linux x86_64, AU macOS, LV2 not exported — out of v1; parameters amount/width, delay,
    decay/feedback, mono compatibility + mix/optional low-cut; stable parameter IDs; mono-safe by
    design; state ≪ 2 MiB; hosted as a third-party plugin; never bundled, NFR-L-5); mono check
    is a **measurement** with the engine `te::LoudnessMeter` on the folded mono sum, not a
    processor; `NOTICE`/`LICENSES`/`DEPENDENCIES` of the studio unchanged; out of scope — split
    plugins on a concert session, clip/instrument automation, LV2 export, bundling, own brickwall
    limiter; row 0006 in `docs/adr/README.md` — Accepted.
  - **Mono-check contract** — [`MONO_CHECK.md`](MONO_CHECK.md) (P5-3.1 spec, implementation
    pending): fold-down canon `mono = 0.5 * (L + R)`, additive `float` fields
    `monoSumIntegratedLufs`, `monoSumTruePeakDb`, `deltaStereoMonoLu` (`monoSumIntegratedLufs −
    integratedLufs`; mono file → `0.0`) in `WavExport::Measurements` (`WavFileMeasurements`),
    `--measure` JSON and `.report.json` `measured`; existing fields/`ok`/`measureError`/report
    blocks unchanged; invalid/silent follow the existing measurement contract; interpretation is
    a guide (≈ −1…−2 LU or rising mono TP → reduce width/delay, check mono compatibility), not an
    automatic gate; CLI/report only in v1 — no UI control (decision 2026-12-24); unit/integration
    tests in the two existing binaries (`add_test = 12` does not grow) + manual checklist.
  - **P5 manual checklist skeleton** — [`MANUAL_TEST_P5.md`](MANUAL_TEST_P5.md) (sections
    `[5-0]`–`[5-4]` are placeholders until the packages are implemented).
  - **Statuses:** `PLAN_STUDIO_LEVEL.md` §5.5 (P5-0.2/P5-0.3 done; next P5-3.1 / P5-1),
    `EPIC9_GAPS.md` §5.6 (FR-MM-15/FR-MM-17/NG9: ADR 0006 accepted, MONO_CHECK spec ready;
    P5-1..P5-4 pending), `HANDOFF_MIX_MASTERING.md` §7.32/§11, `docs/README.md`;
    `PLUGIN_SET.md` §4.2 (stereo spread/width candidates TBD) and `MIXING_GUIDE.md` §6.1.

### [1.34.0] — 2026-12-24 — Epic 9: P2-1e verification delivered; FR-MM-15 candidates (PLUGIN_SET §4)

- **Delivered (FR-AUT-7 verification/extra tests; P2-1 complete in code — no requirement text
  amended, no ID added).** Branch `feat/p2-1e-verification` from `main` `762f4da`: `e9672f3`
  (`test(studio): P2-1e verification — track/pair renders, reopen/relocation, master/pair orphan,
  master mute pan…`) + review-minor fix `2c9a180` → **merged `fdf16e6`** (`merge: P2-1e
  verification — render, relocation, orphan and mute/solo audio tests (FR-AUT-7)`; `--no-ff
  --signoff`; only `tests/test_integration.cpp`, +655). Review `code-reviewer`: **`approve with
  comments`** on `e9672f3` (no blockers/majors; m1–m4 closed by `2c9a180`: structural `notes.json`
  audit — rewritten via marker, `REQUIRE` existence/non-empty, JSON `routing`/`markers`/
  `linkGroups`, no `points`/`paramID`/`paramId` recursively; repeated reopen of orphan ghosts —
  third open, both ghosts + `count==2` + valid curves; pair-pan margin comment ~7.2 dB; pair
  volume `Approx(12.0).epsilon(0.15)`). **ASan gate on `2c9a180` (105, incremental):** `ctest`
  **12/12**, **`521.51 s`** (integration `471.41 s`, unit `3.50 s`); targeted ASan `automation:*`
  **42/42 (2 272)**. **Numbers (Release, 105):** unit **271 / 193 303**; new P2-1e **5/5 (262
  assertions)**; `automation:*` **42/42 (2 273)**; regress **80/80 (7 497)** (`mix recipe*`,
  `mix scenes*`, `clipEdits:*`/`clip edits:*`, `plugin transfer*`, `WavExport*`, `A/B
  reference:*`, `reference A/B UI panel:*`); Mac fast-set 3/3; `--i18n` OK; `add_test=12`.
- **Delivered — five new integration tests (`automation:*`, P2-1e):**
  1. `automation: track volume and linked pair curves change the render (measured >= 1 dB RMS,
     P2-1e)` — real render + RMS: track volume **12.00 dB** (`Approx(12.0).epsilon(0.15)`), pair
     volume **12.00 dB**, pair pan ±1 shift **7.23 dB** (members at different levels).
  2. `automation: curves and modes survive reopen and a moved session directory (FR-AUT-7,
     P2-1e)` — vocal volume/pan, pair volume/pan, master volume/pan, track `touch`/master `latch`;
     save → reopen; copy the whole project folder → delete the original → open from the new path
     (`sourceFile.existsAsFile()` re-points audiofiles) → change master pan + `write` → save →
     reopen again; `notes.json` without a second copy of the curves (structural check).
  3. `automation: orphan curves on the master and a linked pair still open, warn and are
     preserved (FR-AUT-7, P2-1e)` — ghosts written straight into the ValueTree (pair member +
     master), both warnings `ignored orphan automation curve for missing parameter '…'`,
     `getIgnoredOrphanAutomationCount()==2`, valid curves alive; after save + a third reopen both
     ghosts on disk + `count==2`.
  4. `automation: master mute silences the render with a master pan curve (P2-1e)` — audible →
     mute → peak < 0.001 → unmute → audible; the curve is untouched.
  5. `automation: a muted track renders silent with a volume curve and solo keeps the curve
     (P2-1e)` — explicit mute + volume curve → silent render, curve intact; solo of another track
     does not touch the explicit mute/curve; un-solo restores the level.
  Audit: no production bugs found; the new test first crashed with SIGSEGV because a
  `VolumeAndPanPlugin::Ptr` was held across `session.close()` — fixed by the test scope (like
  P2-2a). Existing tests not weakened (0 deleted lines).
- **P2-1 (1a–1e) fully delivered in code.** Manual acceptance of P2 on the installed build
  `f52f156` — owner-pending; a new dmg — by owner decision.
- **FR-MM-15 curated plugin set — partial (P5-0 scout research, docs-only; on-site checks
  pending).** `docs/PLUGIN_SET.md` §4 now carries doc-verified candidates with licences/formats
  (no binaries bundled, NFR-L-5): **#1 x42-limiter / dpl.lv2 v0.7.3** (x42 / Robin Gareus,
  GPL-3.0, LV2 mono+stereo, true-peak toggle 4×, ceiling = threshold −10…0 dB step 0.1 dB default
  −1.0, release 1 ms…1 s, input gain, GR meter, latency 1.2 ms at 48 kHz, no lookahead/attack
  control; macOS universal pkg → `/Library/Audio/Plug-Ins/LV2/dpl.lv2`; Linux official tar.gz +
  apt `x42-plugins`; on-site check pending — state ≤ 2 MiB, scan/load, LV2 editor, identity,
  render −13.5/TP, mono `dpl:mono`); **#2 LSP Limiter (lsp-plugins 1.2.38)** (Vladimir Sadovnikov,
  LGPL-3.0, CLAP/LADSPA/LV2/VST2/VST3/standalone; Linux official archive; macOS source-only
  (`gmake config FEATURES="lv2 ui"`, experimental platform); True Peak oversampling modes since
  1.2.24 — apt 1.2.14 lacks them; lookahead 0.1…20 ms, 12 modes, stereo link, mono/stereo/
  sidechain/multiband; the manual warns some settings can exceed the threshold); **LoudMax v1.47**
  (Thomas Mundt, closed freeware, redistribution/modification forbidden without permission;
  macOS universal AU/VST3, Linux LADSPA only — not hosted by the studio; macOS-only, owner
  decision, no binaries in the repo); **Apple AUPeakLimiter** (stock macOS AU — current
  baseline: sample-peak, ceiling fixed 0 dBFS, TP not guaranteed, measured +0.057 dBTP at
  Pre-Gain +20 dB); rejected candidates listed with the reason (Calf, MDA, TDR Nova, D16
  Frontier, Kilohearts, Melda MFreeFXBundle, ReaPlugs, Airwindows, calfNXT, zam-plugins
  GPL-2.0-only incompatible with AGPLv3, zita-dpl1 standalone). **LV2 hosting is on by default**
  (`RAW_RADIO_STUDIO_ENABLE_LV2=ON`, `JUCE_PLUGINHOST_LV2=1` on all targets incl. macOS; opt out
  with `-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF`; VST3 always, AU macOS only; VST2/CLAP unsupported)
  — the "opt-in / default OFF" wording is corrected in `AGENTS.md`, `PLUGIN_SET.md`, `README.md`,
  `USAGE*.md`, `PLAN_MIX_MASTERING.md`, `STUDIO_SPEC.md`. Plugin-free path via `cm master`/ffmpeg
  detailed in `PLUGIN_SET.md` §6. On-site verification and integration — P5-1; ADR 0006 planned.

### [1.33.0] — 2026-12-24 — Epic 9: P4-4 per-session mastering settings, mastering dialog and P4 completion

- **Delivered (FR-MM-10, FR-MST-2/5/7, R6-9 resolved; statuses advanced — P4 (P4-1..P4-4) fully
  delivered in code; no requirement text amended, no ID added).** Branch `feat/p4-4-mastering` from
  `main` `b707f37` (UX spec `docs/UX_MASTERING_SETTINGS.md`): `40a3902`
  (`feat(studio): P4-4 per-session mastering settings and dialog (FR-MM-10, FR-MST-2/5/7)`) +
  review fixes `075f7c4` (M1 + m1–m4), `57a6f4d` (M-new + m-a–m-e) → **merged `804fac8`**
  (`merge: P4-4 per-session mastering settings and dialog (FR-MM-10, FR-MST-2/5/7)`; `--no-ff
  --signoff`; **21 files, +3 459/−121**; new `src/studio/MasteringTargets.h`,
  `src/ui/MasteringSettingsModel.h`, `src/ui/MasteringSettingsDialog.{h,cpp}`,
  `src/ui/ActionRowLayout.h`, `assets/icons/sliders-horizontal.svg`). Review `code-reviewer`:
  round 1 **`changes requested`** (M1 — `--true-peak` on a plain session did not enable
  `normaliseByLUFS`, the flag was inert; m1 — rollback on a `save()` error left a failed
  transaction in redo; m2 — dialog callback without `sessionSerial`; m3 — test gaps/precision/CLI
  binary; m4 — locale-dependent `strtod` in `parseNumeric`) → `075f7c4` → delta **`changes
  requested`** (M-new — `saveInternal(false)` without lifting monitoring bypass/bus-listen leaked
  the temporary state into `.tracktionedit` and the bypass stayed; m-a — callback check order;
  m-b — silent-rename-fail test; m-c — error text fallback; m-d — CLI parser `strtod`; m-e —
  nits) → `57a6f4d` → delta **`approve with comments`** (no blockers/majors). Gate: ASan on
  `57a6f4d` (105, incremental build `1 377 s`) **12/12 `513.82 s`** (integration `463.77 s`);
  targeted ASan `mastering settings:*`, `mastering render*`, `WavExport*`, `A/B reference:*` —
  40/40 (5 513). Numbers (Release, 105): unit **271 / 193 303** (Mac 271 / 193 290);
  `mastering settings:*` **10/10 (454)**; regress **150/150 (10 131)**; Mac fast-set 3/3;
  `--i18n` OK; `add_test=12`.
- **Delivered:**
  - **`MasteringTargets.h` (pure)** — `WavExportMastering`/`defaultMastering()` moved from
    `WavExport.h` (names kept); `MasteringSettings`;
    `masteringtargets::{validate, parseNumeric, canonicalize, toJson, fromJson, sameSettings,
    toWavExportMastering, applyCliOverrides, CliOverrides}`; ranges target **−70.0…0.0**, ceiling
    **−30.0…0.0**; defaults `{true, −13.5, true, −1.0, false}`; `parseNumeric` — manual ASCII
    decimal parser without locale (`strtod`), accepts `,`/`.`, rejects exponent/leading
    dot/garbage; JSON 5 keys (`normaliseByLUFS`, `normaliseToLevelDb`, `limitTruePeak`,
    `truePeakCeilingDb`, `dither`), per-field default when absent/broken, `dither` always false;
    **canonicalize** quantises stored targets to **0.1 dB**; `applyCliOverrides`:
    `--normalise-lufs [target]` → `normaliseByLUFS=true` + target; **`--true-peak [ceiling]` →
    `normaliseByLUFS=true` + `limitTruePeak=true` + ceiling**; `--plain-render` → both false;
    `--plain-render` + mastering flags conflict — exit 2.
  - **Session** — root property of `.tracktionedit` **`rrsMasteringTargets`** (JSON; not
    recipe/scene/notes/app-settings; per-field default/dither false on read; survives save/open);
    `getMasteringSettings()` / `setMasteringSettings(settings, error)` (+ aliases
    `get/setMasteringTargets`, `masteringForSession`); validation before mutation; one undo
    transaction `"Mastering settings"` + save; equal value — no-op; A/B guard
    (`rejectAbMeasurementMutation("change mastering targets", &error)`); **quiet save**
    `saveInternalQuietLiftingTransients()` lifts monitoring bypass and bus-listen before writing
    without modal dialogs, confirms the actual write (timestamp/probe + clean); rollback on error
    via `undoCurrentTransactionOnly()` (no redo debris) + dirty restore (`resetChangedStatus` if
    it was clean); fallback error `"Could not save the session."`; stored targets quantised to
    0.1 dB.
  - **CLI (`main.cpp`)** — base = `session.getMasteringSettings()` if an Edit is open, else
    `defaultMastering()`; `applyCliOverrides` on top; flags are not written into the session;
    values via `parseNumeric` (`,`/`.`; no exponent); previous ranges/error texts/exit 2 kept.
    Verified with the binary on 105: plain session (`false/-15/false/-2`) + `--true-peak -0,5` →
    report `normaliseByLUFS:true, normaliseToLevelDb:-15.0, limitTruePeak:true,
    truePeakCeilingDb:-0.5, dither:false`; `--plain-render` → both false; `--normalise-lufs
    -14,5` → `-14.5`; `.tracktionedit` md5 unchanged.
  - **GUI** — `MainComponent::exportSession`/`exportRegion`/Markup `Export mix` use
    `masteringForSession(session)`; `beginWavExport` no longer substitutes `defaultMastering()`;
    stems/multitrack/raw — no mastering (as before); report `targets.*` = actual render values;
    `dither` always false.
  - **UI** — `MasteringSettingsDialog` modal 440×330 (`DialogWindow::LaunchOptions`, native title
    bar, Esc=Cancel, Enter=OK, root-focus, explicit Tab 1..7): `[x] Normalise by LUFS` (slot 190)
    + `Target (LUFS)` (96) + TextEditor 72×22 + hint −70…0; `[x] Limit true peak` +
    `Ceiling (dBTP)` + TextEditor + hint −30…0; static line `Dither: off (24-bit)` without a
    toggle + tooltip; hold-back caveat + CLI-override note; `Reset to defaults` | `Cancel` | `OK`;
    states default/dirty/plain/invalid/saving-failed/no-change; validation (`,`→`.`, strict
    parsing, range, focus on the offending field); OK → `setMasteringSettings` → Close + statuses
    (`Mst_SavedStatus`/`Mst_SavedNoCeilingStatus`/`Mst_SavedPlainStatus`/`Mst_SaveFailed{error}`);
    Reset — fields only; Cancel/Esc — nothing. Entry points: icon-only `masteringButton`
    (`sliders-horizontal.svg`) after `stemsButton`, tooltip `Main_MasteringTip`; item
    `Mastering settings...` (`Marker_MenuMastering`, id 4) in `MarkerListPanel::showExportMenu`;
    disabled while `anyExportBusy()` (incl. A/B measurement) and without a session; session
    serial + `SafePointer` guard; `ActionRowLayout.h` adaptive gap 8→6 (5th button does not wrap
    at 1100×820).
  - **i18n** — 28 new keys EN/RU (`Main_BtnMastering`, `Main_MasteringTip`,
    `Marker_MenuMastering`, `Mst_*`); `Common_Ok`/`Common_Cancel` reused.
  - **Tests** — unit 271 / 193 303 (+4 cases: model, UI model, 28-key budgets, action-row
    1100×820); integration `mastering settings:*` 10/10 (454); regress 150/150 (10 131).
  - **Decisions** — **R6-9 resolved: dither off at 24-bit** (fixed, no toggle/CLI v1;
    `targets.dither=false`); brickwall/−13.5 LUFS — no own DSP (NG9/D34), external limiter via
    the existing host or `cm`/ffmpeg outside the studio; per-session targets in the Edit property
    `rrsMasteringTargets`; precedence **CLI > session > defaults**.
  - **FR-MM-15 framework** — `docs/PLUGIN_SET.md` (goals, admission criteria, verification
    procedure, «verified candidates — TBD», install/scan, plugin-free path via `cm`/ffmpeg;
    binaries never bundled). Concrete VST candidates are **not approved** (research in progress).
- **P4 (P4-1..P4-4) fully delivered in code**; manual acceptance of P4 (`MANUAL_TEST_P4.md`
  `[4-1]`–`[4-4]`, incl. dialog/toolbar/RU visuals) — owner-pending; new dmg — owner decision;
  installed build `f52f156` unchanged.

### [1.32.0] — 2026-12-24 — Epic 9: P4-3c reference A/B panel UI

- **Delivered (FR-AB-1…5 UI; statuses advanced — P4-3 fully delivered in code: P4-3a `d94d6c8` +
  P4-3b `bf40b03` + P4-3c `922a110`; no requirement text amended, no ID added).** Branch
  `feat/p4-3c-ab-ui` from `main` `cd0da4f` (UX spec `docs/UX_AB_REFERENCE.md`): `6de5706`
  (`feat(studio): P4-3c reference A/B panel UI, model and i18n (FR-AB-1..5)`) + review fixes
  `c4384e9`, `9996aad`, `c5bd920` → **merged `922a110`** (`merge: P4-3c reference A/B panel UI,
  model and i18n (FR-AB-1…5)`; `--no-ff --signoff`; **16 files, +4 053/−6**; new
  `src/ui/AbReferenceUiModel.h`, `src/ui/ReferenceAbPanel.{h,cpp}`). Review `code-reviewer`:
  round 1 **`changes requested`** (M1 selection pin not reset; M2 `composeRows` lost meta in
  measuring/cancelling; M3 raw `this` in the async `FileChooser` callback `chooseAbReference`;
  M4 selection span not clamped to the Edit length; m1 `Ctrl+T` on Mac; m2 repaint when only
  the reference name/path changes; m3 loader failure without `onStatus`; m4 direct load methods
  without the lock/`exportBusy` check) → `c4384e9` (also found and fixed a LevelMeasurer UAF in
  `buildConcertEdit`) → delta `changes requested` (B1 UAF still in `beginConcertRecording`/
  `removeAudioTrack`/`removeCueMix`/`discardNewInstrumentTrack`; M1 `pinned` change without
  repaint; m1 stale `localLoadError`; m2 hotkey test) → `9996aad` → delta `changes requested`
  (B1 early-failure `buildConcertEdit` + `openConcertSession` `edit.reset()` without detach; M1
  meter attach test before removal; m1 submix move; m2 master-meter identity) → `c5bd920` →
  delta **`approve with comments`** (no blockers/majors). Gate: ASan on `c5bd920` (105,
  incremental build `1276 s`) **12/12 `503.35 s`** (integration `453.07 s`); targeted ASan
  `meters:*`, `concert session:*`, `A/B reference:*`, `reference A/B UI panel:*` — 30/5 221 (on
  `9996aad` `501.68 s` — not canon). Numbers (Release, 105): unit **267 / 189 349** (Mac
  267 / 189 336); targeted **104 / 8 740** (`meters:*`, `concert session:*`, `A/B reference:*`,
  `reference A/B UI panel:*`, `master loudness:*`, `master chain:*`, `WavExport*`,
  `automation:*`, `clipEdits:*`, `markup:*`); B1 tests **2 / 43**; `concert session:*` 10/181;
  Mac fast-set 3/3; `--i18n` OK; `add_test=12`.
- **Delivered:**
  - **`ReferenceAbPanel`** — a compact **56 px** bar (3 rows 22+14+14, padding 10×3) in the right
    column above the bottom panel (not inside `MixerPanel`; the master budget 220/22/25 and the
    presets are untouched); visible `!concertMode && hasEdit && (tracks>0 ||
    hasAbReference()) && height ≥ 142 (56+6+80)`; hidden in concert recording / without tracks /
    at low height; content ≥684 px with overflow tiers (name ellipsis → scope group hidden →
    icon-only load → clipping); row1 `[A/B] [source] filename…` + `[Session][Selection]
    [MIX][REF] [Measure|Cancel] [Clear] [Load default] [WAV...]` (painted chips 22 px,
    hover/disabled/active/pressed, hit = rect, tooltips), row2 status (hint/notMeasured/
    measuring NN%/measuredLine/cancelling/error/loadError), row3 deltas + meta (rate kHz / ch /
    dur / UTC date), 2 px accent progress; 15 Hz timer + `ChangeListener` (row cache, paint
    without reading `Session`), `TooltipClient`.
  - **`abrefui` (pure `AbReferenceUiModel.h`)** — state priority `locked > exportBusy >
    loadError > empty/loaded/measured(+error)`; `classifyMeasurementDone` (`ok==true` → success;
    else exact `err=="Cancelled"` → cancelled; else error); measuring/cancelling by
    `isEditLockedByAbMeasurement()` + local `cancelRequested`; span `Selection` if
    `hasSelection()`, else `Session` (0..Edit length) with clamp `[0, editLength]`,
    normalisation; selection pin reset when the selection disappears and never "resurrects";
    scope label frozen on success; empty `comparison.evaluated.label` → panel scope label; loader
    failure (`!hasAbReference() && info.error`) → `loadError` (not empty); an error on top of a
    valid reference keeps the old one and puts the error in row2; stale `localLoadError` never
    masks a new async loader failure (`info.error` priority, `onStatus` once, no spam).
  - **Controls** — `Load default` (`getStudioProject()->getRoot()` +
    `rrs::ab_reference::findDefaultAbReference` + `loadAbReference`; disabled without a cm root +
    `Ab_NoProjectTip`); `WAV...` (`FileChooser` `*.wav`/`Kind::reference` +
    `LastDirectoryStore::Kind::reference`, callback with `SafePointer<MainComponent>` +
    `serialAtOpen` + `actionEnabled(chooseFile)`); `Clear` → `clearAbReference()` (not saved);
    `MIX↔REF` → `setAbMonitorMode`/`toggleAbReference`; `Measure` →
    `startAbMeasurement(start,end,error,done)`; `Cancel` → `cancelAbMeasurement()` +
    `Ab_Cancelling`; `T` hotkey MIX↔REF (after `anyExportBusy()`, under the transport gate, no
    modifiers — `abHotkeyModifiersClear` incl. `Ctrl` on macOS, repeat guard, not consumed without
    a reference); `setExportBusy` on foreign export/stems/region; own lock — only the panel is
    active (`Cancel`), other panels/transport are blocked by `anyExportBusy()`;
    `editlock::lockedPanels` stays **7**; engine errors EN under `Ab_Failed`/`Ab_LoadFailed`.
  - **i18n** — 38 new `Ab_*` keys EN/RU (EN ASCII, RU in `UiTranslationsRu.cpp`, budgets;
    `Common_Cancel`/`Fx_BusyText` reused); `last directory: reference`.
  - **Session bonus (LevelMeasurer UAF)** — the cause of the `LevelMeasurer::removeClient`
    "spine" in `Session::close()`: dangling meter clients on track deletion/rebuild —
    `detachMeters()` before every `edit->deleteTrack` (`removeAudioTrack`, `buildConcertEdit`,
    `beginConcertRecording`, `discardNewInstrumentTrack`, `removeCueMix`); early-failure
    `buildConcertEdit` no longer attaches meters (detached, `metersTrackCount==-1`);
    `openConcertSession` failure branches (`persist=false && !reopen` — `detachMeters()` +
    partial Edit; `persist=true` — `detachMeters()` before reset); `beginConcertRecording`
    failure `track==nullptr` — defensive detach before reset; `refreshMetersIfNeeded()` checks
    `metersMatchCurrentTracks()` (size/order/`measurer ==
    &track->getLevelMeterPlugin()->measurer` + master identity `masterMeterPlugin` in the master
    list) and refreshes after `addTrackToSubmix`/`removeTrackFromSubmix`; defensive
    `detachMeters()`; test hook `setConcertBuildFailForTests`; ASan regressions (`meters: track
    deletion paths detach and re-attach meter clients (P4-3c B1)` 1/10, `concert session: build
    failure leaves meters detached and close is safe (P4-3c B1)`).
  - **Tests** — unit `A/B UI model:*` (8 `TEST_CASE`), i18n budgets for the 38 keys, `last
    directory: reference`, `mixer layout` regression; integration `reference A/B UI panel:*`
    (3 `TEST_CASE`), `A/B reference:*` 16/4 753, `meters:*`, `concert session:*`; regression
    `master loudness*`, `master chain*`, `WavExport*`, `region export*`, `mastering render*`,
    `automation:*`, `clipEdits:*`, `markup:*` — green.
- **Status:** FR-AB-1…5 delivered in code (P4-3a/3b/3c); manual acceptance `[4-3c]` (visual/RU/
  click-free MIX↔REF/T on a real device, `lissa-day-041226` session read-only) — owner-pending;
  new dmg — owner decision; installed build `f52f156` unchanged. **P4-3 fully delivered in code;
  next P4-4** (−13.5 LUFS/mastering UI/VST/docs) → P5 → P0.5b → R → agent; P2-1e.
- **Follow-ups (not blockers):** B1 tests on fixed 150 ms (poll until a condition/deadline or a
  refresh hook); `hasTrackMeterClientForTests()` checks a non-empty measurer, not identity with
  a live plugin; defensive `detachMeters()` is a fallback, not a strict guarantee;
  `metersMatchCurrentTracks()` does not check the master when `masterMeter==nullptr`;
  `decideAbHotkey`/`keyPressed` e2e test; Session mutators without guard
  (`storeMonitorLimiterState`/`loadMonitorLimiterState`/`ensureAudioDeviceOpen`, editor helpers
  `showPluginEditor`/`acquire*PluginEditor`); weak cue/convert guard tests; `close()` during an
  active measurement + `routingSavePending`; the `ab` block is not written by the GUI v1 report
  (`WavExportRange::abReport` not passed); `getAbReferenceInfo().measured` not filled (UI takes
  `comparison.referenceMeasured`); Windows branch not built; manual audio/click-free — by hand.
- Statuses — `EPIC9_GAPS.md` §5.6 (R6-6/8), `HANDOFF_MIX_MASTERING.md` §7.28,
  `MANUAL_TEST_P4.md` `[4-3c]`, `MIXING_GUIDE.md` §8.5, `USAGE_RU.md` §18, `USAGE.md` §18.

### [1.31.0] — 2026-12-23 — Epic 9: P4-3b reference A/B plugin, streaming sync and report

- **Delivered (FR-AB-1…5 core; no requirement text amended, no ID added; UI P4-3c pending).**
  Base: P4-3a reference A/B model — merge `d94d6c8` (branch `feat/p4-3a-ab-model` from `main`
  `71bbe68`: `4af07a3` + `8888fd8`). P4-3b: branch `feat/p4-3b-ab-plugin` from `main` `d94d6c8`:
  `a56a8c5` (`feat(studio): P4-3b reference A/B plugin, streaming sync, session API and report`)
  + review fixes `a755850`, `858b600`, `b3642ec` → **merged `bf40b03`** (`merge: P4-3b reference
  A/B plugin, streaming sync, session API and report (FR-AB-1…5)`; `--no-ff --signoff`; **17
  files, +5 173/−34**; new `src/studio/AbReferencePlugin.{h,cpp}`, `src/studio/AbCrossfade.h`).
  Review `code-reviewer`: round 1 **`changes requested`** (M1 offline isolation/restore; M2
  master gain/pan; M3 sample-rate race; M4 Edit not guarded; minors) → `a755850` → delta
  **`changes requested`** (M2 blocker: master automation/side effects of `setParameter`; M4
  incomplete; `error` out-param; false-positive `mutError`; tests) → `858b600` → delta
  **`changes requested`** (M4: still unguarded `setMonitoringBypass`/`removeInstrument`/
  `convertTrackToMidi`/cue/submix/send/`setTrackMakeupDb`/metronome/presets/routing persist;
  `&error`; tests) → `b3642ec` → delta **`approve with comments`** (no blockers/majors;
  follow-ups below). Gate: ASan on `b3642ec` (105, incremental build 1140 s) **12/12**,
  **`492.68 s`** (integration `442.46 s`, unit `3.45 s`; on `858b600` 490 s — not canon).
  Targeted ASan: `A/B reference:*` 16/4 753, `master chain*` 3/111, `master loudness*` 1/549,
  unit `A/B *` 6/2 258. Numbers (Release, 105): unit **258 / 185 834**; `A/B reference:*`
  **16 / 4 753**; regress green (`master loudness*` 1/549, `master chain*` 3/111,
  `bypass: monitoring bypass*` 2/58, `WavExport*` 7/138, `mastering render*` 7/168,
  `region export*` 6/184, `mix recipe*` 24/1 292, `mix scenes*` 13/441, `automation:*`
  37/2 011, `markup:*` 23/612, `clip plugins*` 8/597, `Epic 4*` 6/169, `offline export
  restores*` 1/15); Mac fast-set 3/3; `--i18n` OK; `add_test=12`.
  - **`AbReferencePlugin`:** `te::Plugin` `xmlTypeName="rrsAbReference"`, system-insert in the
    master chain after the loudness meter / before master volume (like the loudness meter; no
    undo); read-only streaming — loader thread (joined in the destructor/`stop`),
    `AudioFormatReader`, linear resample to the session rate, mono→L/R / first two channels,
    bounded SPSC ring 65536 (backpressure); sync by `rc.editTime` (`t→t`; shorter → silence,
    longer → truncation), equal-gain crossfade ~10 ms, fade-out→resync→fade-in on
    seek/loop/stop-start/underrun; bypass in `rc.isRendering || edit.isRendering()`; master mute
    also silences the reference; attenuation-only match gains (`<=0`); atomic counters;
    sample-rate epoch/`streamRate`; loader failure state (`hasReferenceLoadError()`/
    `getAbReferenceInfo().error`). `AbCrossfade.h` — pure equal-gain math (unit `A/B crossfade
    math…`). `AudioEngine.cpp` — `createCustomPlugin` for `rrsAbReference`.
  - **`Session`:** `ensureMasterAbPlugin()` on open (fail-closed «master chain is full…»; an old
    16-plugin project opens with a warning; A/B is a permanent system slot → 12 user slots); API
    `loadAbReference`/`clearAbReference`/`hasAbReference`/`getAbReferenceInfo`/`setAbMonitorMode`/
    `getAbMonitorMode`/`toggleAbReference`/`getAbComparison`/`startAbMeasurement`/
    `cancelAbMeasurement`/`isAbMeasuring`/`getAbMeasurementProgress`/`getAbReportSnapshot(range)`/
    `stopAbForRender`/`clearAbForRender`; A/B transient (plugin ValueTree neutral / no path / no
    measurements; reopen → Mix without reference; not in recipe/scene/notes); excluded from
    `getMasterPlugins`/`getMasterBuiltinPlugins`/`isProtectedPluginForAutomation`/recipe/scene/
    `pluginsExact`/master move/remove/automation/bypass/`masterChain` report; late-install
    receives `setMasterMuted`; master mute sync silences the reference.
  - **Background measurement (`startAbMeasurement`):** offline isolation like the export
    (`captureTransportForOfflineRender`, `clearCueMixListening`, `clearMonitoringBypass`,
    `setSoloBypassForRender(true)`, `stopAbForRender`) + restore on success/cancel/start error
    (shutdown — the Edit is replaced, no restore); temp mix — offline plain render without the
    monitor limiter into an OS temp file (not `studio/Renders`, not deliverable) + `measureFile`;
    reference — streaming `te::LoudnessMeter` over the span (`t→t`, shorter → silence) with a
    **post-master transform** of the static master volume/pan
    (`te::getGainsFromVolumeFaderPositionAndPan`, gainL/gainR to the reference channels —
    without mutating live master parameters); refusal before mutations on master vol/pan
    automation points/recording/mode≠read (`"Disable master volume/pan automation before an A/B
    measurement."`) and on `masterMuted` (`"The master is muted: unmute it before an A/B
    measurement."`); `getAbReportSnapshot` non-finite range → invalid, `label` NFC;
    `loadAbReference` validates the file before `cancelAbMeasurement()`; cancel/progress ≤1 s
    (except a long `measureFile` pass); temp cleanup; `callAsync` (shared state); autosave/save
    skipped; Edit lock: `isEditLockedByAbMeasurement()`, `anyExportBusy()`/
    `editlock::editActionsLocked` (4-arg overload), a single `rejectAbMeasurementMutation` in
    **207** places (save/saveAs/createNew/open/undo/redo/clips/markers/scenes/automation/
    plugins/MIDI/routing/input/cues/submix/metronome/transport/presets/service mutators; out-
    `error` passed as `&error`; `lastError` matches; `"Cannot modify the session while an A/B
    measurement is running."`); deliberately allowed: `cancelAbMeasurement`/`close`/A-B
    control/const getters/`setSelectionSeconds`/`clearSelection`/
    `setAutosaveIntervalSeconds`/`setPresetDirectory`.
  - **Report / export:** `WavExportRange::abReport` (optional) → `RenderReport` writes `"ab"`
    only when an explicit valid snapshot was passed (otherwise the field is absent; not from
    global state); `RegionExport`/`MainComponent` — `stopAbForRender()`/`clearAbForRender()`
    before/after export (+ plugin bypass).
  - **Tests:** unit +1 (`A/B crossfade math`); integration +8 base +8 review: `A/B reference:
    load is read-only and leaves cm root untouched`, `…switching mix/reference is sample-aligned
    and click-free`, `…matched loudness equalises integrated readings and reports deltas`,
    `…never enters render, stems, recipe or scene`, `…state is not persisted across save/open`,
    `…render report includes ab block only for matching scope`, `…master chain full refuses A/B
    loading cleanly`, `…cancel/timeout of measurement leaves no temporary deliverable` + review
    (offline playback/Solo/bypass isolation, ±6 dB/pan/asymmetric stereo/mono + automation/mute
    refusals, sample-rate 44.1/96 + reverse order, edit lock guard sweep incl. clip/marker/
    automation/undo/cue/submix/setMonitoringBypass/setTrackMakeupDb/metronome, late mute, loader
    failure, NaN range/NFC).
  - **Follow-ups (not blockers):** `storeMonitorLimiterState`/`loadMonitorLimiterState`/
    `ensureAudioDeviceOpen` (+ editor helpers `showPluginEditor`/`acquire*PluginEditor`) still
    unguarded or private; some cue/convert guard tests are weak (create cue/input before the
    lock + check `lastError`); `close()` during an active measurement with `routingSavePending`
    can lose the deferred routing; optional M2 case with different mix/ref levels; guard on
    transport mutators (play/pause/stop/…) fail-closed — P4-3c UI to account for; manual
    audio/click-free check on a real device — P4-3c; Windows branch not built (POSIX);
    `stopAbForRender()`→Mix (Reference is not restored after export).
  - **Status:** FR-AB-1…3 partial (core delivered, UI pending), FR-AB-4/5 delivered core; **P4-3c**
    (UI A/B: panel/switch/provenance/delta/measuring states, i18n, manual checklist) — pending;
    next **P4-3c → P4-4**; R6-9 dither — owner decision; installed build `f52f156` unchanged.
    Statuses — `EPIC9_GAPS.md` §5.6, `HANDOFF_MIX_MASTERING.md` §7.27, `MANUAL_TEST_P4.md`
    `[4-3b]`, `MIXING_GUIDE.md` §8.5.

### [1.30.0] — 2026-12-23 — Epic 9: P4-2 render scope, progress/Cancel, NFC and ±1 ms

- **Delivered (FR-MST-3/4/5/7 statuses advanced; no requirement text amended, no ID added).**
  Branch `feat/p4-2-render-hardening` from `main` `524bd32`: `e8a5dae` (`feat(studio): P4-2
  render scope, CLI validation, progress+cancel, NFC and ±1 ms (FR-MST-3/4)`) + review fixes
  `2d63dde`, `99b3a66`, `e0f07df`, `fa5f1be` → **merged `36f2f9a`** (`merge: P4-2 render
  hardening — CLI validation, selected tracks, progress/Cancel, NFC and ±1 ms (FR-MST-3/4/5)`;
  `--no-ff --signoff`; 22 files; new `src/studio/ExportCli.h`, `src/studio/UnicodeNfc.h`,
  `src/studio/WavRenderStage.h`, `src/ui/RegionExportOutcomeUi.h`; `src/studio/ExportSelection.h`
  was changed, not new). Review `code-reviewer`: 1st round `approve with comments` →
  `changes requested` ×3 (NFC CCC not per `UnicodeData`; post-join `failed` race in
  `MainComponent`; region-cancel classification in `MarkerListPanel` by a flag instead of the
  actual `Outcome`) → final **`approve with comments`** on `fa5f1be`. Gate: ASan on `fa5f1be`
  **12/12**, `466.22 s` (105; incremental build `569 s`; integration `416.24 s`, unit `3.42 s`).
  Numbers: unit Mac **252 / 183 560**, 105 Release **252 / 183 573**; targeted `region export*,
  WavExport*` **13/13 (322)**; regress **95/95 (4 843)**; Mac fast-set 3/3; `--i18n` OK;
  `add_test=12`.
  - **CLI validation (`ExportCli.h`):** `validateRenderFlags()`/`validateRenderFlagsFromArgs()`;
    `--normalise-lufs`/`--true-peak`/`--plain-render` without `--export-session`/
    `--export-regions` → `error: <flags> need --export-session or --export-regions`, exit 2; runs
    after `--PluginScan` and before `--version`/`--measure`/`--list-plugins`/selftests; the
    `--plain-render` + mastering flags conflict is kept.
  - **Selected tracks (FR-MST-3):** `ExportSelection.h` `mapTrackSelection` (1-based → 0-based
    plus return-closure, validated); `WavExportRange::{trackIndices, selectionTrackNumbers}`;
    `WavExport::start` → `te::toBitSet` selected `AudioTrack*` → `params.tracksToDo`,
    `useMasterPlugins=true`; works for `--export-session`/`--export-regions`; `--tracks` also
    valid for stems/multitrack; a stale/out-of-range non-empty list →
    `fail("The selected tracks do not exist in this session.")` **before** `createDirectory()`;
    report `selection: { kind: "tracks", trackNumbers: [...] }` only when a selection was given;
    out-of-range CLI → exit 2 (`error: --tracks: track 99 does not exist (1..2)`).
  - **Progress/Cancel (FR-MST-4):** `MainComponent::beginWavExport` modal `AlertWindow` (stages
    `rendering`/`measuring`, progress from `getProgress()`/`getReportProgress()`, Cancel →
    `cancelAndWait()` → shared `finishWavExport`, no success toast on a real cancel), `requestId`
    guard; `WavRenderStage.h` (`WavCancelDecision`/`wavCancelDecisionFor`/
    `wavCancelDecisionAfterJoin`): `failed` wins → wait for the queued completion with the real
    error, `done` → success, else cancelled; stage re-read after join; `RegionExport::ExportControl
    {shouldCancel, onProgress}` in `exportPlanned`/`renderOne`/`exportMarkedRegions` (cancel
    removes temps, leaves the old destination/report untouched, stops the batch);
    `MarkerListPanel::exportRegion` progress/Cancel dialog; `RegionExportOutcomeUi.h`
    (`classifyRegionExportOutcome`/`isRegionExportCancelledError`) classifies from the actual
    `Outcome`; new keys `Main_ExportRendering`/`Main_ExportMeasuring`/`Main_ExportCancelled`
    (EN/RU); dialog gated by `getPeer()!=nullptr` (headless).
  - **NFC and ±1 ms (FR-MST-3/4):** `UnicodeNfc.h` `nfc::normalize` (Cyrillic canonical pairs
    incl. 0476/0477, Latin-1/Ext-A, Hangul algorithmically, CCC table 0300–036F + 0483–0489 +
    1AB0–1ABF + 1DC0–1DFF + 20D0–20F0 + FE20–FE2F verified against `unicodedata` 13.0 — 0
    mismatches; unknown marks outside the blocks = starter; invalid UTF-8 → input unchanged);
    applied in `RegionExportNaming::sanitizeLabel` before trim/split,
    `baseFileName`/`uniqueFileName` (collisions compared in NFC), `region.label` and
    `scene.label`; ±1 ms test (frames ≤48 at 48 kHz, `region.start/end`, `durationSeconds`,
    NFC Cyrillic in name/report).
  - **P4-1 follow-ups closed:** m2 `WavExport.h` comments; m4
    `installPairAtomically`/`installAtomically` propagate `restoreError`, log an undeleted
    backup, Windows branch builds a fresh error text; m6 crash between renames documented in
    `RenderReport.h`.
- **Statuses:** **FR-MST-3 — delivered** (render scope: full/region/selected tracks/stems; ±1 ms
  and NFC tests recorded); **FR-MST-4 — delivered** for a single session export, a single region
  and a region batch (modal progress/Cancel; the ≤ 1 s timing is a manual check,
  `MANUAL_TEST_P4.md` `[4-2]`); **FR-MST-6/7 — extended** (report `selection` only when tracks
  were selected, NFC `region`/`scene` labels; CLI validation before early headless modes; WAV
  only); **FR-MST-5 / R6-9 dither** — unchanged (off by default at 24-bit; owner confirmation
  open). **P4 status:** P4-1 and P4-2 delivered; next **P4-3** A/B → **P4-4** −13.5
  LUFS/mastering UI/VST/docs. Installed build `f52f156` unchanged; a new dmg is built after P4 /
  by owner decision. Details — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.6,
  [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §7.26,
  [`MANUAL_TEST_P4.md`](MANUAL_TEST_P4.md) §`[4-2]`.
- **Open follow-ups (not blockers):** `isRegionExportCancelledError` suffix `endsWith("Cancelled")`
  may catch `NotCancelled`/`OperationCancelled` (narrow to `== "Cancelled"`/`endsWith(" Cancelled")`
  or document; pin the forms `"Export Cancelled"`/`"Cancelled: ..."` in tests); UI-wiring test of
  `MarkerListPanel::exportRegion` (success/cancelled/error) — only the pure classifier is tested
  now; fallback `Main_ExportFailed` with an empty `{error}` (meaningful text `"unknown error"`/
  `"no output produced"`); Windows branch of `installAtomically` not built/tested (POSIX only);
  manual GUI check of the progress/Cancel dialogs (headless creates none).

### [1.29.0] — 2026-12-23 — Epic 9: P4-1 master meter LUFS-M and background render report

- **Delivered (no requirement text amended; FR-MST-1/6/7 statuses extended).** Branch
  `feat/p4-1-meter-report` from `main` `0c91e0c`: `db548c0` (`feat(studio): P4-1 master LUFS-M
  meter, report plugin versions and background render measurement`) + `c6f3813` (review fixes) +
  `bd0a231` (test minors) → **merged `efd5a36`** (`merge: P4-1 master meter LUFS-M and background
  render report`; 13 files; new `src/studio/RenderReport.{h,cpp}`). Review: round 1 `approve with
  comments` on `db548c0` → fix `c6f3813` → delta review `approve with comments` → test minors
  `bd0a231` (no blockers/majors). Gate: ASan on `c6f3813` **12/12 `454.67 s`**; on the final
  `bd0a231` **12/12 `457.68 s`** (105; incremental build). Numbers: unit **246 / 183 268**;
  Release targeted **103/103 (5 043)**, incl. `mastering render*` **7/7 (168)**; Mac fast-set 3/3,
  `--i18n` OK, `add_test=12`.
  - **LUFS-M (FR-MST-1):** 5th row of the master meter (I/S/**M**/TP/LRA), a **45 px** block (5×9)
    in `MixerLayout`, `formatMomentaryLufs` (`--.-` when invalid), new key `Master_MeterMomentary`
    (EN/RU `LUFS-M`).
  - **`masterChain[].version` (FR-MST-6):** external — `te::ExternalPlugin::desc.version`, builtin
    — `RAW_RADIO_STUDIO_VERSION` (studio version), fallback `"unknown"`; system plugins
    (`rrsMonitorLimiter`/`rrsLoudnessMeter`/`level`) stay excluded; versions passed into CMake
    targets.
  - **Background measurement/report (FR-MST-4/6/7):** render to a temp WAV → worker thread (not
    detached; joined in `~Handle`/`cancelAndWait`) reads the WAV through `te::LoudnessMeter`,
    report to a temp JSON + atomic rename; the WAV replaces the destination atomically only after
    the report is ready; `Handle::getStage()` (`rendering/measuring/done/cancelled/failed`),
    `getReportProgress()`, `cancelAndWait()`; **measurement error** — WAV valid, report `ok:false`,
    `measured:null`, `measureError:<text>`, callback `success=false`; success — `ok:true`
    (additive). WAV+report installed transactionally (`render_report::installPairAtomically`:
    preflight, `*.bak-<uuid>` backup, rollback, backups removed on success; Windows fallback
    backup/move/restore); test hooks only under `RRS_STUDIO_TEST_HOOKS`.
  - **Review fixes / tests:** liveness (`alive` only in `~Handle`, `cancel()` → `cancelRequested`;
    cancel while the Handle is alive delivers completion and restores the metronome),
    `RenderTestHooksCleanup` (RAII), cancel in engine-render, repeated `cancelAndWait`, report
    install rollback, raw `"measured": null`, preflight/rollback unit tests, UI budget 220 px;
    `WavExport.h` comments on `cancel()`/`getReportProgress()`.
  - **Follow-ups (not blockers):** m2 stale `WavExport.h` comment (P4-2), m4 error paths of
    `installAtomically` (P4-2/next package), m6 crash between the two renames (`.bak-*` remains —
    known limitation); Windows branch not built/tested (POSIX only).
- **Statuses:** **FR-MST-1 — delivered (live meter P3-2 + P4-1 LUFS-M)**; **FR-MST-6 — extended**
  (`version`, `ok`, explicit `measureError`, background measurement, transactional install); no
  A/B reference fields yet (FR-AB-1…5 open, P4-3); **FR-MST-7 — extended** (atomic WAV+report
  delivery, measurement error still delivers the valid WAV). **FR-MST-5 / R6-9 dither** — unchanged
  (off by default at 24-bit, recorded as `targets.dither`; owner confirmation still open).
  **P4 status:** P4-1 delivered; next **P4-2** (render scope/CLI flags/progress+Cancel/±1 ms/NFC),
  **P4-3** A/B, **P4-4** −13.5 LUFS/mastering UI/VST/docs. Installed build `f52f156` unchanged; a
  new dmg is built after P4 / by owner decision. Details — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.6,
  [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §7.25, [`MANUAL_TEST_P4.md`](MANUAL_TEST_P4.md)
  §`[4-1]`.
- **Also in `main` (refactor, no requirement change): P2-2 review dedup** — merge `0c91e0c`
  (branch `refactor/p2-2-dedup` from `main` `584ca0c`: `26c772c` + fix `330ea2e`; 14 files, new
  `src/studio/AutomationCurveMatch.h`; review `approve with comments`, minors m1–m5 closed by
  `330ea2e`; ASan on `330ea2e` 12/12 `449.78 s`; unit 244 / 183 172; `automation:*` 37/2 012, `fx
  panel*` 2/174, `automation fx picker:*` 1/39, `mix recipe v5:*` 5/368, `plugin transfer*`
  13/462). **Behaviour unchanged** (shared `curvesMatch`/identity/readout helpers, dead code and
  test fixtures). Details — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4z9.

### [1.28.0] — 2026-12-22 — Epic 9: P2-2d plugin parameter UI delivered (FR-AUT-6/8 phase 2)

- **Delivered.** UX spec `e5ec6f4` (`docs/UX_AUTOMATION.md` — §1.4, §2.6, §4.7 etc.; 10 new keys
  #40–#49). Branch `feat/p2-2d-plugin-ui` from `main` `e5ec6f4`: `added2b` (`backend follow-ups
  and lane target model`) + `a727faf` (`FX parameter lane picker, FX ParamRow AUTO/WR badges and
  mixer plugin badges`) + `e9cd17a` (`P2-2d review — refuse FX-row gesture fallback, mixer AUTO
  54 px threshold, minors`) + `e9184eb` (`test(studio): isolate P2-2d FX-row refusal test from
  external plugin state-flush undo stray`) → **merged `4735bd4`** (`merge: P2-2d plugin parameter
  UI — lane FX picker, FX ParamRow, AUTO/WR badges (FR-AUT-6/8)`; `--no-ff --signoff`). **Review:**
  round 1 `changes requested` on `a727faf` (blocker B1 — a refused `beginPluginAutomationWrite` in
  an FX row fell through to the static path / broke an `Automation pass`; major M1 — `AUTO`
  threshold 62 px vs canon 54; minors) → fix `e9cd17a` → delta `approve with comments` (B1/M1
  closed; minors in follow-ups) → on the ASan gate an over-constrained B1 test was found
  (`getUndoDescription` after `save()` with an external curve: `ExternalPlugin::flushPluginStateToValueTree`
  adds an empty undo action — pre-existing) → test fix `e9184eb` (separate builtin/external
  sessions) → **gate 2 on `e9184eb` (Linux-105):** Release **12/12** (`387.21 s`), ASan **12/12**
  (`448.98 s`) (full ASan build `1309 s`; Release build `146 s`). **Local facts (Release):** unit
  **245 / 185 437**, integration `automation:*` **37/37 (2 032)**, `fx panel*` **2/2 (174)**,
  `automation fx picker:*` **1/1 (41)**, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2
  (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `plugin transfer*` 13/13 (462);
  Mac fast-set 3/3, `check_ui_ascii.py src --i18n` OK, `add_test=12`.
- **What landed (19 files):** new `src/studio/PluginAutomationTarget.h`,
  `src/ui/AutomationFxPicker.h`; changed `src/studio/Session.{h,cpp}`,
  `src/ui/{AutomationLaneLayout,AutomationLaneModel,MixerLayout,FxWindowModel}.h`,
  `src/ui/MainComponent.{h,cpp}`, `src/ui/FxPanel.{h,cpp}`, `src/ui/MixerPanel.{h,cpp}`,
  `src/ui/UiText.{h,cpp}`, `src/ui/UiTranslationsRu.cpp`, `tests/test_studio.cpp`,
  `tests/test_integration.cpp`.
- **Backend/follow-ups:** no-op `set/clearPluginParameterAutomation` (ε time 1e-9/value,curve
  1e-6) without undo/save/restart; ε `valuesClose` (Inf/NaN → false) in `setPluginParameterValue`/
  builtin/master setter; external identity in `resolvePluginForAutomation` trim +
  case-insensitive; `ExternalPluginParameterUndoAction::perform == false` → error without
  save/notify; `formatPluginParameterValue(target, normalized)` (native `valueToString` via
  `NormalisableRange`, fallback `0.37`); `serializePluginParameterTarget`/
  `resolvePersistedPluginParameterTarget` (strict percent codec: `%FF`/`%00`/invalid UTF-8
  refused; builtin occurrence ↔ index; external trim/ignore-case + ordinal); `curveTargetForLane`;
  mixer helpers `hasTrackPluginAutomationCurve`/`hasMasterPluginAutomationCurve`/
  `isAnyTrackPluginParameterRecording`; `!isRendering()` guard in
  `pause()/stop()/suspendAutomationWriteForRecording()` (+ timer); double-toast throttle 300 ms
  (`shouldReportPassRecorded`); `sceneChangeInvalidatesLaneCache`.
- **UI:** FX chip `FX ▾` (track/master; pair — none; overflow `FX→Pan→Vol`), popover 280 × ≤320
  (builtin/external groups, `(k)` disambiguation, check mark, scroll, keyboard, Esc/click-out,
  empty state; bypassed/inactive/missing/instrument filtered out); normalised axis 0..1 (grid
  0/0.5/1), 2-line gutter, readout cache; gestures/undo plugin-kind; live `WR`/30 Hz poll only
  while recording/in a pass; persist `ui.automationFxTarget`/`ui.automationMasterFxTarget` (old
  `ui.automationParam`/`ui.automationMasterParam` compatible; unresolvable → fallback `Vol`
  without rewriting keys); master plugin — curves/points allowed, mode disabled + tooltip
  `Auto_MasterPluginNoWrite`, no `WR`; track plugin shares `Track::automationMode`. FX window:
  builtin `ParamRow` 54 px + `AUTO`/`WR` badges under the label (click opens the lane; write-on-
  move drag via `begin/update/endPluginAutomationWrite`, otherwise static + `Auto_NotPlayingHint`;
  master — static + tooltip); external view toggle `[Editor][Automation]` in the right header
  (editor hidden, not destroyed), 28 px rows, `Auto_FxParamsEmpty`; mixer `AUTO` min 24 px,
  hidden on strips < 54 px (`autoBadgeMinStripWidth = 24+2+12+2+14`), armed on a plugin curve/
  track mode, `WR` on track plugin recording (master — volume/pan only); 10 new keys #40–#49 —
  49 `Auto_*` total, existing 39 untouched.
- **Fix `e9cd17a`:** B1 — `RowGestureStart { write, staticPath, refused }`: on refusal (open pass
  / `locked` / resolve) static is not opened, no save/undo/value change, pass A stays alive; M1 —
  `autoBadgeMinStripWidth = 54`; minors m1–m9, m11; tests (B1 70 assertions, picker 41).
- **Next:** **P2-2e** (docs/sync — this package) → **P2-1e** (verification/acceptance);
  **P2-2a–2d delivered.** Installed build `f52f156` (`51fd6e04…`/dmg `3335bcd6…`) is unchanged —
  P2-2 is not in it; a new dmg is built by owner decision (after 2d/2e).
- **Open follow-ups (review, not blockers):** n1 error status for a `locked` refusal; n3 dead
  declaration `endRowGestureFor`; n4 tighten the static branch of `applyParameterLive`; n5 nit
  `fxPluginParamLabel`; m10 cache walks in `MixerPanel::paint` / `FxPanel` 5 Hz; tests — keeping
  `embeddedEditor` across Editor↔Automation, mixer `WR` through the panel, end-to-end double-
  toast, UI test of the m1 reticle; observation: `ExternalPlugin::flushPluginStateToValueTree`
  adds empty undo actions (pre-existing, accounted for in `e9184eb`). Previously opened 2a/2b/2c
  follow-ups remain.
- **Docs:** `EPIC9_GAPS.md` §5.4z8 / §5.5 (R5-10), `HANDOFF_MIX_MASTERING.md` §7.24,
  `MANUAL_TEST_P2.md` §4e `[2-2d]`, `UX_AUTOMATION.md` (P2-2d delivered; 49 `Auto_*` keys; §2.3
  canon `AUTO` min 24 px / hidden < 54 px), `USAGE.md`/`USAGE_RU.md` §13, `MIXING_GUIDE.md` §7,
  `PLAN_STUDIO_LEVEL.md` §3, `DEVELOPMENT.md` §1 (owner decision 2026-12-22 on the gate).
- Bumped document version to **1.28.0**.

### [1.27.0] — 2026-12-22 — Epic 9: P2-2b plugin parameter write-on-move delivered (FR-AUT-8 phase 2)

- **Delivered.** Branch `feat/p2-2b-plugin-write` from `main` `374a057`: `c355aee`
  (`feat(studio): plugin parameter write-on-move (P2-2b, FR-AUT-8)`) → **merged `8ea56b9`**
  (`merge: P2-2b plugin parameter write-on-move (FR-AUT-8)`; `--no-ff --signoff`). **Review:**
  `approve with comments` on `c355aee` (no blockers/majors; minors in follow-ups). **Gate 2 on
  `c355aee` (Linux-105):** Release **12/12** (`385.04 s`, build 132 s), ASan **12/12**
  (`444.56 s`) (configure→build ~1046 s; the first local ssh dropped at the 900-second tool limit
  during the ASan build, the remote process continued and the `ctest` log confirmed 12/12, exit 0
  — not a gate failure). **Local facts:** unit **244 / 184 132**, integration `automation:*`
  **33/33 (1 741)**, `mix recipe v5:*` 5/5 (368), `mix recipe v4:*` 2/2 (196), `mix recipe*,mix
  scenes*,clipEdits:*` 40/40 (1 831), `plugin transfer*` 13/13 (462), Mac fast-set 3/3,
  `check_ui_ascii.py src --i18n` OK, `add_test=12`.
- **What landed (`src/studio/Session.h`, `src/studio/Session.cpp`, `tests/test_integration.cpp`):**
  `Session` API `beginPluginAutomationWrite(target, error, persist=true)`,
  `updatePluginAutomationWrite(target, normalisedValue, error)`,
  `endPluginAutomationWrite(target, error)`, `isPluginParameterAutomationRecording(target)`,
  `getPluginParameterAutomationValue(target)` (normalised 0..1). `AutomationWritePass` is extended
  with a plugin target; one pass = one undo transaction `Automation pass`; dirty by
  `getNumActionsInCurrentTransaction() > 0` + `sawRecording`; an empty pass (the engine wrote
  nothing) leaves no undo/save; `persist=false` writes nothing; one save at the end; writing goes
  through the engine (`parameterChangeGestureBegin/End` +
  `setParameter(pluginparam::normalisedToNative(valueRange, v), sendNotification)`, 10 Hz engine
  flush). Validation: NaN/±Inf and values outside 0..1 are refused with an EN error (no clamp).
  Mode: a track plugin shares `Track::automationMode` with volume/pan; `read` / not-playing /
  `isRecording` / `isRendering` refused; a mode change keeps points; **master plugin write is
  refused** (`Master plugin parameters do not support write-on-move.`), master curves
  read/recipe work without write. Punch-in/out: touch/write — punch-out on gesture end
  (`write→latch` by the engine); latch — pass until stop; plugin-carrying play-start punch-in in
  `beginAutomationPassForPlayStart`; extended `recordAutomationPassActivity`,
  `endAutomationPassEngineGestures`, `finishAutomationPassAfterTransportStop`,
  `abortAutomationPassForUndoRedo`/`EditReplacement`, `suspend/restoreAutomationWriteForRecording`,
  offline-render resume; `!edit->isRendering()` in the finish timer and the begin/update guards.
  Refusals: master / clip (`clipIndex >= 0`) / instrument / protected / inactive / missing / no
  param (2a resolve errors), a second target while a pass is open, volume/pan↔plugin pass mutual
  exclusion, mutation API (`set/clearPluginParameterAutomation`, point CRUD) during an open pass;
  **linked-pair member plugin write allowed** (the pair API covers only volume/pan, plugin curves
  are per-track; separate test), the volume/pan pair refusal is kept. 4 new integration cases (33
  `automation:*` in total; old tests unchanged — 0 deleted lines).
- **Next:** **P2-2d** UI lane picker / FX ParamRow → **P2-2e**. Installed build `f52f156`
  (`51fd6e04…`/dmg `3335bcd6…`) is unchanged — P2-2b is not in it; a new dmg is built after 2d /
  by decision. Full sync of `UX_AUTOMATION`/`USAGE*`/`MANUAL_TEST` is in 2e.
- **Open follow-ups (review, not blockers):** m1 mirror play-start punch-in detection with the
  engine (engine `punchInWriteParams` may write any `hasAutomationPoints()` on a Write track,
  incl. instrument/clip/protected curves in a foreign Edit; Session detection does not see them →
  document/mirror; discuss banning structural plugin operations during an open pass); m2
  `samePluginWriteTarget` ignores `typeId`/`vendor`/`name` (include and/or resolve update/end by
  the saved `pluginTarget`); m3 the "protected" test checks absence of the parameter — make a
  meaningful check; m4 clarify the "empty pass" wording (the engine posts the first point on
  gesture begin); m5 test gaps: latch re-arm (`end → begin → update → end`), adoption of an
  auto-punch pass by a plugin gesture; m6 nit `isRendering()` guard for direct stop/pause/suspend;
  m7 test fragility on error substrings. Previously opened 2a/2c follow-ups remain.
- **Docs:** `EPIC9_GAPS.md` §5.4z7 / §5.5 (R5-9), `HANDOFF_MIX_MASTERING.md` §7.23,
  `MANUAL_TEST_P2.md` `[2-2b]`, `UX_AUTOMATION.md`, `MIXING_GUIDE.md`.
- Bumped document version to **1.27.0**.

### [1.26.0] — 2026-12-22 — Epic 9: P2-2c recipe v5 (`pluginAutomation[]`) delivered (FR-AUT-7/8 phase 2)

- **Delivered.** Branch `feat/p2-2c-recipe-v5` from `main` `11fed4f` (code base `a666dee`):
  `985aac9` (`feat(studio): recipe v5 plugin automation (P2-2c, FR-AUT-7/8)`) + fix `1fdba0d`
  (`fix(studio): recipe v5 review — deferred planned external param check, keep-set reachability
  (P2-2c)`) → **merged `56ca1ba`** (`merge: P2-2c recipe v5 — pluginAutomation[] (FR-AUT-7/8)`;
  `--no-ff --signoff`). **Review:** round 1 `approve with comments` on `985aac9` (no blockers;
  2 majors — M1 contract/test of the deferred `paramId` of a planned external, M2 keep-set for
  skipped-optional in `pluginsExact` — plus minors) → fix `1fdba0d` → delta `approve with
  comments` (no blockers/majors; M1/M2 closed, minors in follow-ups). **Gate 2 on `1fdba0d`
  (Linux-105):** Release **12/12** (`381.80 s`), ASan **12/12** (`438.99 s`). **Local facts:**
  unit **244 / 184 132**, integration `mix recipe v5:*` **5/5 (368)**, `mix recipe v4:*` 2/2
  (196), `mix recipe*,mix scenes*,clipEdits:*` 40/40 (1 831), `automation:*` 29/29 (1 451),
  `plugin transfer*` 13/13 (462), Mac fast-set 3/3, `check_ui_ascii.py src --i18n` OK,
  `add_test=12`.
- **What landed (`MixRecipe` schema v5; FR-AUT-7/8 phase 2):** `src/studio/MixRecipe.h`,
  `MixRecipeApply.h/.cpp`, `Session.h/.cpp`, `src/ui/MixFileModel.h`, `src/main.cpp`,
  `tests/test_studio.cpp`, `tests/test_integration.cpp`. Field `pluginAutomation[]` (root and
  scenes): `scope` `track`/`bus`/`master` (`trackIndex` 1-based, a return track allowed as a
  track; `bus` exact cue-mix name; `master` neither); plugin identity is exactly one branch —
  builtin (`builtin` + `index` ≥ 0, 0-based among the same `typeId`, default 0) or external
  (`vendor`+`name` trimmed non-empty + `ordinal` ≥ 0, 0-based among hosted externals, default 0);
  `params`/`state`/`enabled` refused; `paramId` non-empty; `points` required (empty = clear):
  `time` ≥ 0 non-decreasing, `value` normalised 0..1, `curve` −1..1 default 0; limits 10 000
  points / 1000 entries; unknown keys and duplicate key `(scope, trackIndex|bus, identity,
  paramId)` refused; `optional` bool default false; `pluginAutomation` in `version < 5` →
  `requires version 5`, version 6 → `expected 1 .. 5`. Minimal writer (v1–v4 byte-identical;
  `pluginAutomation` only when non-empty; empty `points` → `[]`; `index`/`ordinal` only > 0;
  `needsVersion5`/`effectiveVersion`). Capture: non-empty curves only, cue-return as
  `scope:"bus"` (not duplicated as track), `optional:true`, empty vendor/name → warning + skip,
  protected/instrument/clip not listed. Apply: phase 1 validation/resolve against planned inserts
  (`plugins[]`/`buses[].plugins`/`masterPlugins`) and exact removals, keep-set for `pluginsExact`
  (reachable targets with an existing parameter), cap 1000 for hand-built recipes; missing plugin/
  parameter optional → warning + skip, required → error; protected/instrument/clip → error
  (instrument even when optional); a planned external `paramId` is checked deferred right after
  the plugin-insertion block with structural writes suppressed (`writesSuppressed`) until success
  (a failure leaves the project file unchanged; in-memory form fields and the plugin insert are
  applied before the check — exception documented in `MixRecipeApply.h`); phase 2 clear/set with
  `persist=false`, `++Outcome::pluginAutomation`, `sameCurve` skip only with `pluginsExact`,
  sparse repeat applies as a form record, `pluginAutomationChanged` in `anythingChanged`,
  `onlyExternalRecipe` accounts for `pluginAutomation`; a sparse recipe with only optional skips
  saves once; `persist=false`/no-op writes nothing. Scenes v5 and region snapshot/restore use the
  same parse/apply; `--apply-mix` accepts v1..v5; `MixFileModel` parses v5.
- **Next:** **P2-2b** write-on-move plugin parameters → **P2-2d** UI lane picker / FX ParamRow →
  **P2-2e**. Installed build `f52f156` (`51fd6e04…`/dmg `3335bcd6…`) is unchanged — P2-2c is not
  in it; a new dmg is built after 2b–2d / by decision.
- **Open follow-ups (review, not blockers):** m2 caching of the builtin listing/scratch in phase
  1; observation on external undo/redo (`ExternalPlugin::flushPluginStateToValueTree()` writes a
  `state` chunk through `UndoManager` and adds empty undo actions — pre-existing, not P2-2c);
  delta-review minors (narrow wording of the contract in `MixRecipeApply.h:64-77` about the
  no-save scope + early `automation[]` clear in the mutation list; on a required failed resolve at
  the deferred step set `deferredPluginAutomationFailed`; integration test of the external
  keep-set with a missing parameter; possible duplicate warning); CLI/GUI `pluginAutomation`
  counter was not added.
- **Docs:** `EPIC9_GAPS.md` §5.4z6 / §5.5 (R5-8), `HANDOFF_MIX_MASTERING.md` §7.22,
  `MANUAL_TEST_P2.md` `[2-2c]`, `UX_AUTOMATION.md`, `MIXING_GUIDE.md`.
- Bumped document version to **1.26.0**.

### [1.25.0] — 2026-12-21 — Epic 9: P2-2a plugin parameter automation core delivered (FR-AUT-8 phase 2)

- **Delivered.** Branch `feat/p2-2a-plugin-automation-core` from `main` `becd934`: `0ee88b9`
  (`feat(studio): plugin parameter automation core (P2-2a, FR-AUT-8)`) + test fixes `dcb3063` /
  `2b07f75` (UAF in a test only — parameter pointers reset before the first `session.close()`; not
  production code) → **merged `a666dee`** (`merge: P2-2a plugin parameter automation core`;
  `--no-ff --signoff`). **Review:** `approve with comments` on `0ee88b9` (no blockers/majors;
  minor follow-ups below). **Gate 2 on `2b07f75`:** Release **12/12** (`375.97 s`), ASan **12/12**
  (`434.23 s`); ASan runs of `0ee88b9`/`dcb3063` failed on the test UAF — not production code.
  **Local facts:** unit **243 / 183 904**, integration `automation:*` **29/29 (1 450)**, regression
  **100/100 (4 846)**, Mac fast-set 3/3, `check_ui_ascii.py src --i18n` OK, `add_test = 12`.
- **What landed (FR-AUT-8 phase 2 core, partial):** `src/studio/PluginParameterMap.h`
  (normalized ↔ native through `NormalisableRange`, `validatePoints`, 10 000-point limit);
  `Session::PluginParameterTarget` / `PluginParameterInfo`; listing builtin and external effect
  parameters on tracks (incl. return/bus) and the master
  (`getTrackPluginAutomatableParameters` / `getMasterPluginAutomatableParameters`; inactive and
  duplicate plugins skipped; protected `VolumeAndPan`/`LevelMeter`/`rrsMonitorLimiter`/
  `rrsLoudnessMeter` and instruments / clip plugins excluded);
  `get/set/clearPluginParameterAutomation` (normalized 0..1; undo `Plugin parameter automation` /
  `Clear plugin parameter automation`; `persist=false`; `bypass=false`; `updateToFollowCurve`;
  `restartPlayback`; save); point CRUD through the plugin kind of `AutomationCurveTarget` (same
  undo names); static guards for builtin/master/generic `setPluginParameterValue` +
  `ExternalPluginParameterUndoAction`; a track plugin shares `Track::automationMode` with
  volume/pan, a master plugin curve/read/recipe works without write/mode (**P2-2b**); orphan tests
  (missing paramID / removed plugin / clip-plugin ghost); EN errors (`No such plugin parameter.`,
  clip/instrument/protected not supported); render with builtin/external/master curves differs
  ≥ 1 dB RMS (measured ~8.5/8.5/9.54 dB); state + curve / reopen / relocation.
- **Scope v1:** effects on tracks / bus / master; **clip plugins and instruments are out of v1**;
  write-on-move plugin parameters (**P2-2b**), recipe v5 (**P2-2c**), UI lane picker / FX ParamRow
  (**P2-2d**) are next.
- **Open follow-ups (review, not blockers):** no-op set/clear of an empty curve still creates
  undo/save; ε-comparison in the static setter; case/trim identity for external plugins; checking
  the result of `ExternalPluginParameterUndoAction::perform`; nit active/converter for the 2b
  lane.
- **Install:** installed build `f52f156` (`51fd6e04…`/dmg `3335bcd6…`) is unchanged — awaiting
  owner acceptance; a new dmg is built after 2b–2d / by decision.
- **Docs:** `UX_AUTOMATION.md`, `MANUAL_TEST_P2.md`; details — `EPIC9_GAPS.md` §5.4z5 / §5.5.
- Bumped document version to **1.25.0**.

### [1.24.0] — 2026-12-21 — Epic 9: P2-1d lane UI delivered (FR-AUT-6; P2-1 1a+1b+1c+1d in main)

- **Delivered (no new requirement IDs).** Branch `feat/p2-1d-lane-ui` from `main` `689e42c`:
  `ef80e71` (`feat(studio): automation lane UI — layout, points, snap, badges, Auto_* keys (P2-1d,
  FR-AUT-6)`) + fix `553e40c` (`fix(studio): P2-1d review fixes — engine bezier parity, badge
  reserves B/FX, idle cache gating`) → **merged `f52f156`** (`merge: P2-1d automation lane UI —
  lane, point editing, snap, Auto_* keys`; `--no-ff --signoff`). **Review:** delta review
  **`approve with comments`** on `553e40c` (M1/M2 closed — engine Bézier parity test 75 assertions;
  minors/nits; open follow-ups below). **Gate 2 on `553e40c`:** Release **12/12** (`370.91 s`),
  ASan **12/12** (`427.92 s`) on 105 (gate on `ef80e71` before the fix: Release 12/12 `370.24 s`,
  ASan 11/12 — `playback_selftest` flake, passed on `553e40c` — not canonical). **Local facts:**
  unit **241 / 183 835**, integration `automation:*` **24/24 (1006)** (incl. engine-parity 75
  assertions), regression **75/75 (2 702)**, Mac fast-set 3/3, `check_ui_ascii.py src --i18n` OK,
  `add_test = 12`.
- **What landed (FR-AUT-6 delivered; FR-AUT-1/2/5/7 extended):** see §3.11/§3.12 — pure
  `AutomationLaneLayout.h` (64 px lane = header 22 + curveBand 38 + 4 under the selected track,
  master lane at the bottom, gutter 112 px, 9 px point hit, 8 px Bézier handle, engine-compatible
  Bézier/`getValueAt`/`getBezierHandle`, no regressions of the lane geometry), `AutomationSnap.h`
  (off/0.1/0.25/1 s, grid from 0, Alt bypass), `AutomationLaneModel.h` (settings keys
  `ui.automationLaneOpen`/`ui.automationMasterLaneOpen`/`ui.automationParam`/
  `ui.automationMasterParam`/`ui.automationSnap`); Session point API (`AutomationCurveTarget`,
  `addAutomationPoint`, `moveAutomationPoint`, `setAutomationPointCurve`, `deleteAutomationPoint`,
  `clearAutomationCurve`, `getAutomationPoints`, `hasAutomationTarget` — one undo per action with
  the UX names, item-to-item, pair target; `getIgnoredOrphanAutomationCount()`,
  `getAutomationPassStartSeconds()`); lane in `MainComponent` (open/close via `AUTO`/`×`,
  selection follow, master lane, add/drag/delete/Bézier/Linear/Clear, Vol/Pan/mode switching, snap
  persist, live pass `WR`/area, orphan hint/status `Auto_OrphanIgnored`/`Auto_OrphanLane`, empty
  state, `EditActionLock::lockedPanels` 6→7 `"automation"`, busy scrim `Fx_BusyText`, `isRecording()`
  concert guard, pair lane via pair API — mode selector disabled / no live pair write, FR-MX-4);
  `AUTO`/`WR` badges in `MixerPanel`; **39 `Auto_*` EN/RU keys** (4 from 1b + 35 new; RU budgets
  unit). **Fix `553e40c`:** M1 — engine Bézier parity (`curve*2` in `bezierPoint`; parity test
  `autocurve::valueAt` vs `te::AutomationCurve::getValueAt`, `shapeHandle` vs `getBezierHandle`
  for ±0.25/±0.5/±0.75/±1 — 75 assertions); M2 — `mixer_layout::layoutTrackFxRow`
  (`src/ui/MixerLayout.h`): reserve `bypassMin 12 + fxMin 14 + gaps`, `AUTO` hidden/not clickable
  below 16 px, B/FX minimums kept on 38/46/50/60/70/100 (unit; P3-2 regression closed); minors —
  bounds `selectedTrackIndex` after undo/redo, no-op `moveAutomationPoint`/`setAutomationPointCurve`
  without undo/save, cache `AutomationCacheKey`/`automationCacheDirty` (10 Hz refresh without
  copies when the key is unchanged; 30 Hz live poll copies only when `writeActive/recording`),
  paint without vector copy (single preview point `pointAt`, flat branches), one `AUTO→WR` badge
  (old WR in the name row removed), `Auto_PointReadout` reset after `mouseUp`, `nextIndexAfter >=`
  (duplicate times), removed `laneEmpty`/`isValidGrid`/duplicate, tooltips not on disabled/orphan,
  hover without `refreshTimelineWindow`. **P2-1 (1a+1b+1c+1d) is in `main`.**
- **Open follow-ups (review, not blockers):** threshold `AUTO` 16–23 px may clip text — simpler
  24/hide; strips < 54 px hide the badge (no lane entry); `automationCacheDirty` after a scene
  change with automation only — low risk; status/hover cosmetics; `curveValueAt` wrapper unused in
  `src`; pair lane — mode selector disabled / no live pair write (FR-MX-4 / pair strip); `paint`
  still builds `juce::Path` (like the existing one); GUI visuals/status after drag/undo — manual
  check; pair write/offset/pair strip — FR-MX-4; offset gesture pan/master relative from the press
  point; playback bypassing `Session::play()`; open follow-ups 1a/1c/1b.
- **Next:** **P2-1e** (extra tests / verification / acceptance of P2 — manual checklist
  `MANUAL_TEST_P2.md`) → **P2-2** plugin-parameter automation later → P4 → P5 → P0.5b → R →
  agent. **Install:** dmg/install DONE (devops, 2026-12-21): build `f52f156` — dmg `3335bcd6…`
  15 024 934 B, binary `51fd6e04…` 32 420 704 B, `--version` 0.1.3, GUI not launched — installed —
  awaiting owner acceptance; rollback `…20261221T151534Z/` = prior `5bec73a` (`f1a69853…`, dmg
  `76a148de…`).
- **Docs:** `UX_AUTOMATION.md` (all 39 keys in code), `MANUAL_TEST_P2.md` §3c; details —
  `EPIC9_GAPS.md` §5.4z4 / §5.5.
- Bumped document version to **1.24.0**.

### [1.23.0] — 2026-12-21 — Epic 9: P2-1b automation modes and write-on-move delivered (FR-AUT-3/4/5)

- **Delivered (no new requirement IDs).** Branch `feat/p2-1b-modes-write` from `main` `03f9712`:
  `110f773` (`feat(studio): automation modes and write-on-move (P2-1b, FR-AUT-3/4/5)`) + fix
  `5e77759` (`fix(studio): P2-1b review fixes — master latch only when recorded, pass dirty by
  open actions`) → **merged `1fdc21e`** (`merge: P2-1b automation modes and write-on-move`;
  `--no-ff --signoff`). **Review:** delta review **`approve with comments`** on `5e77759` (M1/M2
  closed; open minor follow-ups below). **Gate 2 on `5e77759`:** Release **12/12** (`371.60 s`),
  ASan **12/12** (`421.95 s`) on 105 (gate on `110f773` before the fix: `366.91 s`/`421.01 s` —
  not canonical). **Local facts:** unit **233 / 84 450** (`automation modes:*`, `ui text:
  automation write*`); integration `automation:*` **20/20 (737 assertions)**, regression 47/47
  (2 454)/13/13 (553); Mac fast-set 3/3, `check_ui_ascii.py src --i18n` OK, `add_test = 12`.
- **What landed:** **FR-AUT-3 — modes** per target (`src/studio/AutomationModes.h` pure:
  `Mode{read,touch,latch,write}` 1:1 `te::AutomationMode`, `AutomationScope{track,master}`;
  Session API `getAutomationMode(track)`/`setAutomationMode`, `get/setMasterAutomationMode`,
  `isAutomationRecording(...)`, `getAutomationValue(...)`, `isAutomationWriteActive()`; default
  `read`; persisted in the Edit `Track::automationMode` / master track, `persist=false`, equal
  value no-op, one undo `Automation mode`; changing the mode never destroys points; refused
  during a pass; on open `setReadingAutomation(true)` + `setWritingAutomation(true)`, a foreign
  Edit with `automationRead=false` does not disable reading). **FR-AUT-4 — write-on-move**
  (`beginAutomationWrite`/`updateAutomationWrite`/`endAutomationWrite`; one pass = one undo
  transaction `Automation pass`, one save at the end when `persist=true` and actual actions
  happened (`dirty` by `um.getNumActionsInCurrentTransaction() > 0`), empty pass — no undo/save;
  engine `parameterChangeGestureBegin/End` + `setParameter`, flush 10 Hz; `AutomationRecordManager::setParameter`
  does not exist in Tracktion 3.5 — fact; `touch`/`write` punch out at gesture end, `latch` until
  transport stop; `write→latch` for a track by the engine, for the master mirrored by Session only
  when the master actually wrote (`masterPunchedIn`); undo/redo/close/createOrOpenEdit reset the
  pass; `restoreTransportAfterOfflineRender` opens the pass before `transport.play` (guard moved
  into `Session::play()`); while `isRecording()` the write API is refused and `writingAutomation`
  is suspended/restored; after a pass `refreshAutomationAfterUndoRedo`). **Read + play + curve:**
  track volume — the existing trim; track pan / master volume/pan — generalized offset gesture
  `beginAutomationOffsetGesture`/`offsetAutomation`/`endAutomationOffsetGesture` (one undo
  `Offset <scope> <param> automation`, one save per drag; legacy wrappers); no curve/outside
  playback — static setter (+ `Auto_NotPlayingHint`). **Pair:** write/offset for a linked-pair
  member refused (`Track belongs to a linked pair; use the pair automation API.`), legacy
  `offsetTrackVolumeAutomation` untouched; pair strip/mode — FR-MX-4 (1d/later). **MixerPanel:**
  fader/pan of a track and of the master (drag + wheel, debounce 400 ms): `playing && mode !=
  read` → write gesture; `read + curve` → trim/offset; otherwise static setter (+ hint);
  double-click in a write mode via the gesture; WR badge `Auto_BadgeWrite`; stop during a drag —
  the already closed pass counts as success (no false `Auto_WriteFailed`); master
  mute/limiter/ceiling/send/trim/pan untouched.
- **New EN/RU keys (4):** `Auto_BadgeWrite` (`WR`/`ЗАП`), `Auto_NotPlayingHint`,
  `Auto_WriteFailed`, `Auto_PassRecorded` (match `UX_AUTOMATION.md` §5.1 #2/32/34/35; the rest of
  `Auto_*` stay projected for 1d).
- **Open follow-ups (review, not blockers):** `performSingleAutomationWrite` double toast on
  stop; stale comment; conditional offline test; `!edit->isRendering()` guard in the finish timer;
  pair write-on-move/offset gesture + pair strip (FR-MX-4, 1d/later); offset gesture pan/master
  relative from the press point (no jump-to-click; track volume — old jump-trim); playback
  bypassing `Session::play()` can start Write punch-in outside a pass (documented in
  `Session.h`); GUI WR/live pass area and pair-mode/strip auto-tests — 1d; M1/M2 nits
  (`punchesOutOnGestureEnd`/`modeAfterGesturePunchOut` test-only; double-click in write mode
  handles the result).
- **Next P2 sub-package:** **1d** lane UI (fixed 64 px lane, master lane, `ui.automationSnap`,
  mode selectors, live pass area, remaining `Auto_*` keys, pair strip FR-MX-4; FR-AUT-6) → **1e**
  verification/acceptance; **P2-2** plugin-parameter automation later. **Install:** **DONE (devops, 2026-12-21):** build `f52f156` (includes P2 1a–1d) — dmg
  `3335bcd6…` 15 024 934 B (mtime 2026-12-21 18:37:34 MSK, verify VALID), binary `51fd6e04…`
  32 420 704 B, `--version` 0.1.3, GUI not launched — installed — awaiting owner acceptance;
  rollback `…20261221T151534Z/` = prior `5bec73a`.
- **Docs:** `UX_AUTOMATION.md`, `MANUAL_TEST_P2.md` §3b; details — `EPIC9_GAPS.md` §5.4z3 / §5.5.
- Bumped document version to **1.23.0**.

### [1.22.0] — 2026-12-21 — Epic 9: P2-1c recipe v4 delivered (pan, master and pair automation; duplicates tightening)

- **Delivered (no new requirement IDs).** Branch `feat/p2-1c-recipe-v4` from `main` `f7e73a7`:
  `85f0e63` (`feat(studio): recipe v4 — pan, master and pair automation (P2-1c, FR-AUT-1/7)`) →
  **merged `08f37c4`** (`merge: P2-1c recipe v4 — pan, master and pair automation`; `--no-ff
  --signoff`). **Review:** `approve with comments` (no blockers/majors; open minor follow-ups
  below). **Gate 2 on `85f0e63`:** Release **12/12** (`363.30 s`), ASan **12/12** (`415.24 s`).
  **Local facts:** unit **231 / 84 201** (`mix recipe v4` unit 185 assertions); integration
  `mix recipe v4:*` **2/2 (196)**, `automation:*` **12/12 (472)**, regression recipe v1–v3/
  scenes/`clipEdits`/plugin transfer passed; Mac fast-set 3/3, `check_ui_ascii.py src --i18n` OK,
  `add_test = 12`. Pre-existing Mac failure `bypass: autosave lifts and restores the monitoring
  bypass` (`test_integration.cpp:27295`) is not a regression (fails on the base/old 105 too).
- **What landed (FR-AUT-1/2/7 extended; `MixRecipe` v4):** see §3.9 — `panAutomation[]`,
  `masterAutomation` (volume/pan), `pairAutomation[]` by `pairId`; parser 1..4, v4 fields
  rejected in `<4` (`requires version 4`, `expected 1 .. 4`); minimal writer (v1–v3 byte-identical;
  `needsVersion4`/`effectiveVersion`); **duplicates of `automation[]` (trackIndex),
  `panAutomation[]` (trackIndex) and `pairAutomation[]` (pairId) rejected** — a **tightening for
  `automation[]` in v1–v3 too** (was last-wins; no fixtures had duplicates); capture writes a
  pair's curves once in `pairAutomation[]` (`pairId`, `optional: true`), members not duplicated;
  apply phase 1 conflicts (`panAutomation` of a link-group member always an error; member
  `automation[]` + pair `volume` is an error, FR-AUT-1; legacy member volume without pair volume
  allowed), unknown `pairId` (`optional: true` → warning + skip, else error); phase 2 via the
  P2-1a API (`persist = false`), one save at the end, same-curve no-op, idempotent;
  `automationChanged`/`anythingChanged`/`exactFormChanged`/`onlyExternalRecipe` account for the
  new fields; `Outcome` counters `panAutomation`/`masterAutomation`/`pairAutomation` (not printed
  in `mix applied:`/toast — optional follow-up); `--apply-mix`/`MixFileModel.h` accept v1..v4;
  scenes work. Cheap P2-1a fixes: `offsetPairAutomation` no-op at a clamped shift (no undo/save/
  notify); duplicate `automation[]` rejected (parser + apply); reopen/`loadMonitorLimiterState`
  fail-closed when `masterMuted == true` without the mute node (`masterMuted` reset + studio
  warning); `Session.h:3024` comment fixed.
- **Open follow-ups (review, not blockers):** pair capture canonical with the lead — when legacy
  per-member volume / non-lead pan differs from the curve it is silently dropped without a
  warning (legacy fader-trim on a pair member still moves only its curve; guard/warning —
  1b/next); tolerance `sameAutomationPoints` 1e-4 vs `MixRecipeApply` 1e-6; `Outcome` counters
  not in `mix applied:`/toast; sparse optional unknown pair still saves (like clip fields — ok);
  `pairAutomation` before the cue-return filter (exotic); `MixRecipeApply.h` style; stale
  «v1/v2 recipe» comments in `MixRecipe.h`.
- **Next P2 sub-packages:** **1b** modes `read/touch/latch/write` + write-on-move (per-track
  `Track::automationMode`; FR-AUT-3/4) → **1d** lane UI (`Auto_*` keys; FR-AUT-6) → **1e**
  verification/acceptance; **P2-2** plugin-parameter automation later. **Install:** **DONE (devops, 2026-12-21):** build `f52f156` (includes P2 1a–1d) — dmg
  `3335bcd6…` 15 024 934 B (mtime 2026-12-21 18:37:34 MSK, verify VALID), binary `51fd6e04…`
  32 420 704 B, `--version` 0.1.3, GUI not launched — installed — awaiting owner acceptance;
  rollback `…20261221T151534Z/` = prior `5bec73a`.
- **Docs:** `MANUAL_TEST_P2.md` §4a; details — `EPIC9_GAPS.md` §5.4z2 / §5.5.
- Bumped document version to **1.22.0**.

### [1.21.0] — 2026-12-21 — Epic 9: P2-1a automation core delivered (FR-AUT-1/2/5/7 partial; FR-AUT-2 correction, FR-AUT-3 per-track decision)

- **Delivered (no new requirements).** Branch `feat/p2-1a-automation-core` from `main` `2c21da3`:
  `8e5cad0` (`feat(studio): automation core — track pan, master volume/pan, linked-pair curves,
  master mute wins, orphan curve warning (P2-1a)`) + fix `b8fd611` (`fix(studio): P2-1a review
  fixes — invertible pair pan, shift-space pair offset, static setter curve guards, pair member
  rejection`) → **merged `f95bbd2`** (`merge: P2-1a automation core — track pan, master
  volume/pan, linked-pair curves, master mute, orphan warning`; `--no-ff --signoff`). **Review:**
  delta review **`approve with comments`** on `b8fd611` (no blockers/majors; open minor
  follow-ups below). **Gate 2 on `b8fd611`:** Release **12/12** (`361.49 s`), ASan **12/12**
  (`413.34 s`) on 105 (gate on `8e5cad0` before the fix: `359.71 s` / `410.05 s` — not canonical).
  **Local facts:** unit **230 / 84 016**; integration `automation:*` **10/10 (422 assertions)**,
  regression 59/59 (2 088) / 67/67 (2 421); Mac fast-set 3/3, `check_ui_ascii.py src --i18n` OK,
  `add_test = 12`.
- **What landed (FR-AUT-1/2/5/7 extended/partial):** `src/studio/AutomationMap.h` — the single
  converter (`decibelsToFaderPosition`/`faderPositionToDecibels` bit-exact with `AudioUtilities`
  (`volScaleFactor = 20`), `valueToCurveValue`/`curveValueToValue`,
  `valueToNormalised`/`normalisedToValue`, `clampValue`/`clampCurve`, `validatePoints`,
  `pairPanBase`/`expandPairPan`/`collapsePairPan`); generic Session API
  `setTrackAutomation`/`clearTrackAutomation`/`offsetTrackAutomation`/`getTrackAutomation`,
  `setMasterAutomation`/`clearMasterAutomation`/`offsetMasterAutomation`/`getMasterAutomation`,
  `setPairAutomation`/`clearPairAutomation`/`offsetPairAutomation`/`getPairAutomation` (track
  volume/pan, master volume/pan, one linked-pair curve — volume same dB curve, pan shift/balance
  `clamp(base_i + shift)` with collapse from a non-saturated member, lead `leadTrackIndex`); legacy
  `*TrackVolumeAutomation` wrappers kept; generic track API refuses a pair member (`Track belongs
  to a linked pair; use the pair automation API.`), legacy volume stays for compatibility (recipe
  v4 closes in P2-1c); one undo transaction per set/clear/offset (`Track pan automation`, `Clear
  track pan automation`, `Offset track pan automation`, `Master volume automation`, `Master pan
  automation`, `Pair volume automation`, `Pair pan automation`), `persist=false` writes nothing;
  **master mute wins** (`idMasterGain`/`idMasterMuted` source of truth; `MonitorLimiterPlugin`
  `rrsMasterMuted` zeroing before the render/enabled check — monitoring and offline render;
  FR-LIM-5 unchanged; `setMasterMute(true)` fail-closed without the node); static setter curve
  guards (`setTrackPan`/`setMasterPan`/`setTrackGainDb` → `updateToFollowCurve` without undo/save
  while `hasAutomationPoints()`; `MixRecipeApply` pre-pass for empty `automation[]`);
  `warnAboutOrphanAutomationCurves()` at open → `warning: ignored orphan automation curve for
  missing parameter '<paramID>'` (legacy `name` and clip-plugin params included; never fatal,
  never deletes); `refreshAutomationAfterUndoRedo()` (no stray explicit-value transaction, redo
  kept).
- **Corrections (no requirement change of scope):** **FR-AUT-2** — the curve is
  `AutomatableParameter::getCurve()` (one curve per parameter), not `AutomationCurveList::addCurve`
  (that is the clip-modifier list). **FR-AUT-3** — decision: mode is **per target**
  (`Track::automationMode`; a track's volume and pan share one mode; the master has its own on
  the master track; a pair has its own); implementation/test — **P2-1b**.
- **Next P2 sub-packages:** **1c** recipe v4 (`panAutomation[]`, `masterAutomation`,
  `pairAutomation[]`, pair by `pairId`) → **1b** modes `read/touch/latch/write` + write-on-move →
  **1d** lane UI (fixed 64 px lane, master lane, `ui.automationSnap` off/0.1/0.25/1 s, keys
  `Auto_*` — projected, not in code yet) → **1e** verification/acceptance; **P2-2**
  plugin-parameter automation later. **Install:** **DONE (devops, 2026-12-21):** build `f52f156` (includes P2 1a–1d) — dmg
  `3335bcd6…` 15 024 934 B (mtime 2026-12-21 18:37:34 MSK, verify VALID), binary `51fd6e04…`
  32 420 704 B, `--version` 0.1.3, GUI not launched — installed — awaiting owner acceptance;
  rollback `…20261221T151534Z/` = prior `5bec73a`.
- **Open follow-ups (review, not blockers):** `offsetPairAutomation` no-op still writes
  undo/save; duplicate `automation[]` pre-pass; static gain under a curve / `exactFormChanged`
  (decide in v4/1c); legacy volume divergence on a pair (constant with the lead; non-lead offset
  error — 1c); reopen `idMasterMuted=true` without the limiter is fail-open; pan-collapse by
  index without time comparison; orphan aggregate/`Auto_OrphanIgnored` (1b/1d); `Session.h:3024`
  wording; static-setter guard changes trim behaviour under a curve (documented in `USAGE` /
  `MIXING_GUIDE`).
- **Docs:** `UX_AUTOMATION.md` and `MANUAL_TEST_P2.md` added; details — `EPIC9_GAPS.md` §5.4z /
  §5.5.
- Bumped document version to **1.21.0**.

### [1.20.0] — 2026-12-20 — Epic 9: recorder reliability hotfix — prealloc delta + tail reclaim (FR-CAP-30) and concert channel lock (FR-CAP-31) — delivery note (new IDs)

- **Contract additions (new FR IDs, delivered).** **FR-CAP-30 — prealloc delta + tail reclaim:**
  `reserveFileSpace(file, reservedBefore, deltaBytes)` reserves only the **delta** (macOS
  `F_PREALLOCATE`+`F_PEOFPOSMODE` with `fst_length = delta`, `F_ALLOCATEALL` instead of
  `F_ALLOCATECONTIG`; Linux `fallocate(FALLOC_FL_KEEP_SIZE, 0, reservedBefore + delta)` idempotent
  total; Windows no-op); `segment.reservedBytes` grows only on success; growth planner
  (`concertguard::planPreallocStep`, `src/studio/ConcertGuards.h`) keeps a low-water `step/4` and
  tops up to `written + step` (5 min); `reclaimFilePrealloc()` is **best-effort** on every channel
  in `assembleChannel` (single rename/trim + multi-segment assembly): `ftruncate(size + 1)` →
  `ftruncate(size)` releases the tail past EOF (plain `ftruncate(size)` does not; SHA-256
  unchanged; APFS/Linux; Windows no-op), and a failure of `open()`/`fstat()`/first `ftruncate`
  only adds a warning (channel stays `completed`, bytes intact) — fail-closed only if the size is
  left at `size + 1`. **FR-CAP-31 — concert channel lock:** a lock is active for the whole
  lifetime of an active `concertRecorder` (`beginConcertRecording`/Open → finalize); it refuses
  channel-affecting edits (`setInputTrackModel` diff on enabled/armed/role/hardwareInput,
  add/remove input/track, `setTrackArmed(index, false)`, `setTrackInputMapping`, `removeInput`,
  `removeUnusedInputs`, `removeAudioTrack`, `addAudioTrack`, `createTrackFromInput`,
  `convertTrackToMidi`, `updateRoutingSend(REC)`), and `Session::undo()/redo()` return false with
  the locked error while the undo stack stays untouched; `beginConcertRecording` after setup
  calls `clearUndoHistory()` + `beginNewTransaction()` (the plan is not undoable — an undo of a
  marker edit after finalize cannot remove tracks/mapping); `MainComponent::undoEdit()/redoEdit()`
  show the localised `Concert_ChannelLockedStatus`. Allowed during the lock: transport Stop,
  trim, mute/solo, pan/gain, markers, MON/MAIN routing, track rename, model volume/pan, take
  history. UI: `InputsTracksPanel` reloads/rebuilds the model and reports the localised status;
  `src/ui/SessionStatusText.h`; **one new EN/RU key** — `Concert_ChannelLockedStatus` (`During a
  concert take every channel records until Stop; stopping one channel would trim the others.` /
  «Во время концертной записи все каналы пишутся до Stop; остановить отдельный канал нельзя -
  это обрежет остальные.»).
- **Delivery note (no requirement amended).** Branch `feat/recorder-hotfix` from `main`
  `2fa9068`: `d1a2588` (`recorder: reserve prealloc delta, release tail, lock concert channels
  (FR-CAP-30/31)`) + fix `6de3bc3` (`recorder: lock undo/redo under concert lock, best-effort
  tail reclaim`) → **merged `5bec73a`** (`merge: recorder hotfix — prealloc delta, tail reclaim,
  concert channel lock (FR-CAP-30/31)`; `--no-ff --signoff`). **Review:** delta review
  **`approve with comments`** on `6de3bc3` (no blockers/majors; Nit/Info + follow-up
  `setRoutingModel`/submix under lock). **Gate 2 on `6de3bc3`:** Release **12/12** (`352.61 s`),
  ASan **12/12** (`401.86 s`) on the 105 box (the first ASan run failed on a stale
  `test_studio.cpp.o` compiled against the removed `Concert_ChannelLocked` enum — not a code
  defect; after touch/rebuild 12/12). Local/105 Release: unit **227 / 83 921**, channel-lock
  **108/108**, panel **29/29**, Mac fast-set 3/3, `check_ui_ascii.py src --i18n` OK,
  `add_test = 12`. Measurements: mac 2×60 s before finalize `size =14 504`, `allocated =8 658 944`
  → after `16 384`; Linux after `16 384`; growth mac `written =32 400 301`, `reserved =75 600 301`,
  `allocated =75 612 160` (Linux `75 603 968`); 2 h simulation max tail **15 min/channel**
  (`129 600 000 B`), 13 channels ≈ **1.569 GiB**. Tests: unit `concert prealloc planning reserves
  only the delta and keeps a bounded tail (FR-CAP-30)`, `concert finalize releases the
  preallocated tail on every channel (FR-CAP-30 / FR-FILE-08)`, `concert finalize releases
  preallocated tails on the multi-segment path (FR-CAP-30)`, `concert prealloc growth reserves
  only the delta on a real file (FR-CAP-30)`, `concert guards: lock lifetime and
  channel-affecting model diffs (FR-CAP-31)`, `concert finalize keeps the channel when the
  prealloc tail cannot be reclaimed (best effort)`; integration `concert recording: the channel
  lock refuses stopping or remapping channels until finalize (FR-CAP-31)` (108 assertions), UI
  integration `Inputs/Tracks panel: a concert lock refusal restores the controls and reports the
  locked status` (29 assertions). **Open follow-ups (not blockers):** `setRoutingModel` /
  `RoutingPanel` sub-mix are not blocked under the lock (REC cells audit-only — add diff-guard if
  REC becomes functional); `reclaimFilePrealloc` changes the size `size → size + 1 → size`
  (APFS/Linux ok, SHA unaffected; Windows no-op); full integration cannot run on a Mac (CoreAudio
  headless) — new tests ran on the Linux 105 box. **Dmg/install of the new build — DONE (devops,
  2026-12-20):** build `scripts/local-macos-build.sh --jobs 4` (configure 7 s, build 7 s, 48 steps
  incremental, tests skipped, ccache 509/1003 = 50.75 %, cache 0.7/5.0 GB); dmg
  `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **14 936 030 B**, mtime **2026-12-20 21:52:15
  MSK**, sha256 `76a148dea11c65d4b5f7a8507d0388e5891178635c68c170d58bd477486686f3` (`hdiutil
  verify` exit 0 VALID); binary `/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio`
  — **32 225 024 B**, mtime 2026-12-20 21:52:08, sha256
  `f1a698533bd114c16cc541a7b6516df92ea68172b73774ce98fd415fc918d05e` (= build = inside dmg =
  installed), `--version` 0.1.3, Info.plist 0.1.3, quarantine removed, volume unmounted, GUI not
  launched — **installed — awaiting owner acceptance**; rollback
  `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261220T185225Z/` — prior
  `061a89e` (binary `4ce12769…`, 32 224 704 B, mtime 2026-12-19 15:47:02; 12 backups total,
  older untouched). **Installed build `5bec73a` includes:** P3 + concert-prep + retake/collapse +
  recorder hotfix. Manual checklist — [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md)
  §6. Details — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4y.
- Bumped document version to **1.20.0**.

### [1.19.0] — 2026-12-19 — Epic 9: concert retake (FR-CAP-29) and collapsible Inputs/Tracks panel (FR-MX-10) — delivery note (new IDs)

- **Contract additions (new FR IDs, delivered).** **FR-CAP-29 — concert retake:** in a concert
  session with a finalized take, transport **Record** (button or **`R`**; `requestRecord()`) asks
  (`AlertWindow::showOkCancelBox`, `SafePointer`): `Concert_RetakeTitle` `Start recording again?` /
  «Начать запись заново?», `Concert_RetakeBody` `Old clips will be overwritten.` / «Старые клипы
  будут перезаписаны.», `Common_Ok`/`Common_Cancel`. Cancel — nothing changes; OK →
  `Session::retakeConcertRecording(error)`: all preflights before any old file is touched (active
  input device with ≥1 channel, stored normalized `concertRequest` → `fromRequest`,
  `checkFreeSpace`, device channel count, `root.hasWriteAccess()`), then stop +
  `endConcertRecording()`, removes only the take's own artifacts (`record.json`, `journal.jsonl`,
  planned `audiofiles/NN_<role>.wav`, `audiofiles/.take/`; foreign files kept), rebuilds through
  `beginConcertRecording(storedRequest)` (new Edit, no clips, cursor 0, tracks/roles/arming/console,
  fresh `record.json`/`journal.jsonl`, `concertTakeFinalized=false`) and rolls via the shared
  `startConcertTakeWhenReady(false)` (poll 150 × 200 ms → `session.record()` → `Main_RecordingConcert`;
  timeout `Main_TakeNotStarted`). `Open` and ordinary studio sessions unchanged; hash-pass
  `ConcertRecording.cpp` guards `record.json` by `sessionId`. **FR-MX-10 — collapsible
  Inputs/Tracks panel:** header chevron (`Inputs_CollapseTip` / `Inputs_ExpandTip`), collapsed =
  **30 px** header strip (`inputpanel::collapsedPanelHeight`; pure `inputsPanelHeight()` in
  `src/studio/InputTrackLayout.h`), controls/lists hidden, 20 Hz row refresh skipped;
  `ui.inputsCollapsed` (app `PropertiesFile`, default `false`); works in studio and concert modes.
- **Delivery note (no requirement amended).** Branch `feat/concert-retake-collapse` @ `be13c87`
  (from `main` `f616862`), review **`approve with comments` on `be13c87`** (no blockers) →
  **merged `061a89e`** (`merge: concert retake confirmation and collapsible Inputs/Tracks panel`;
  `--no-ff --signoff`). Gate 2 on `be13c87`: Release **12/12** (`350.12 s`), ASan **12/12**
  (`397.84 s`) on the 105 box. Local: fast-set 3/3, `check_ui_ascii.py src --i18n` OK,
  `add_test = 12`; unit `Inputs/Tracks bottom-panel height: expanded rules and collapsed header
  strip`, `ui text: concert retake and inputs collapse strings`; integration (targeted on 105)
  `concert retake*` 2 passed / 89 assertions, `Inputs/Tracks panel: manual collapse*` 1 passed /
  13 assertions. New EN/RU keys: `Concert_RetakeTitle`, `Concert_RetakeBody`, `Inputs_CollapseTip`,
  `Inputs_ExpandTip`. Open follow-ups (`EPIC9_GAPS.md` §5.4x; review `approve with comments`):
  `startConcertTakeWhenReady` lacks an `isRecording()` guard (double Record in the 200-ms window),
  hash-pass `sessionId` TOCTOU window (mutex/join on retake), `Session.h` comment wording,
  `addInputButton`/`addTrackButton` explicit hide, test gaps (hash-pass guard,
  `AlertWindow`/`requestRecord`), nit `Concert_RetakeBody`, old-take markers in `notes.json`
  overwritten by the new Edit; disk-guard not integration-simulated; rare delete failure after
  `endConcertRecording`. **Dmg/install — DONE (devops, 2026-12-19):** dmg `134cceae…`, binary `4ce12769…`, installed — awaiting owner acceptance. Manual checklist —
  [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md) §3a; dmg/install **DONE** (devops,
  2026-12-19) — incremental build (48 steps, configure 7 s, build 11 s, total 19 s; ctest not run
  — gate 2 on `be13c87` already green), dmg `134cceae…` / binary `4ce12769…`, installed — awaiting
  owner acceptance. Details — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4x.
- Bumped document version to **1.19.0**.

### [1.18.0] — 2026-12-19 — Epic 9: FR-CAP-28 Open, FR-MX-9 faders 0.1 dB, FR-MET-1 mono VU (concert-prep delivered `4f71621`), FR-MM-17 stereo spread + own plugins, D34, P3-3/P3-4 UI delivered `76cbf02`

- **Contract additions — delivered (concert-prep, merge `4f71621`: `d390741` + fix `2caa5d0`;
  see the delivery note below).**
  - **FR-CAP-28 — Open (concert-prep, delivered):** the *Record a concert session* dialog shows
    `[Open] [Record] [Cancel]` (`ConcertDialogAction { openOnly, recordNow }`); `Open`
    (`Concert_OpenButton` EN `Open` / RU `Открыть`, tooltip `Concert_OpenTip`) performs the same
    `Session::beginConcertRecording(request)` preparation as Record but waits for
    `isConcertRecordingReady()` (150 × 200 ms) **without** calling `session.record()`; status
    `Main_ConcertSessionOpened` (`Concert session ready: {n} channel(s). Press Record to start.` /
    RU); the take starts only from the transport Record (`session.record()`, status
    `Main_RecordingConcert`, `concertTakeStartedMs`); dialog-Record keeps prepare + immediate
    start; `Enter` = Record, `Esc` = Cancel (TextEditor may consume the keys — manual check).
    Cancel/close without a started take finalises as `record.json` **`status: "planned"`** (cm
    schema DATA-04; `degradedReason` empty, `repair.required=false`, empty `files[]`/`clips[]`,
    journal `stop` with status `planned`; `cm import` rejects it as `recording-planned`); a take
    that started with 0 frames stays `failed` / `channel-error`.
  - **FR-MX-9 — fader gesture resolution (concert-prep, delivered):** pure
    `src/ui/FaderDragMath.h` (`stepDb = 0.1`, `dragDbPerPixel = 0.1`, smooth wheel ×8 accumulate,
    mute detent kept); mixer wheel over track gain / master gain / record trim = 0.1 dB per notch,
    trackpad accumulation, **one debounced save (400 ms) per wheel burst**, drag saves once on
    mouse-up, jump-to-click kept, during playback the curve goes through
    `offsetTrackVolumeAutomation`; Inputs/Tracks `volume` = `WheelSlider` (0.1 dB wheel,
    `setSliderSnapsToMousePosition(false)`, relative drag sensitivity 1000, debounced save).
    Fader law (FR-MX-1), ranges and trim S-curve unchanged; the dialog's `makeup` trim is not
    changed (0.5 dB step, no wheel) — known limitation.
  - **FR-MET-1 — mono-VU fix (concert-prep, delivered):** `MixerMeterModel::meterIsMono` — a
    mono input/concert strip (`InputLayout::Mono`, or `Auto`/`MultiChannel` with ≤ 1 channel)
    paints **one** full-width column; stereo/multi tracks and the master stay L/R;
    `CompactMeters` and `InputsTracksPanel` already conform. The earlier defect (two L/R columns
    for every strip, `readStrip` duplicating `peakDb[1]`) is closed on the branch.
  - **FR-MM-17 — stereo spread / width (Haas / doubler / widener), universal, P5 (owner decision
    2026-12-19):** applies to any source — track/instrument, group/bus, bus-return or master — with
    parameters amount, delay, decay, mono compatibility and a mandatory mono check; per-section use
    is a derivative of P2-2 automation/clip editing, not a goal of the tool. **NG9 / FR-MM-2
    clarified:** the studio core stays DSP-free; **own plugins** are separate plugin projects (own
    repository/licence, VST3/AU/LV2), hosted through the public plugin path and never bundled
    (NFR-L-5). **FR-MM-15** curated set extended with a stereo widener / Haas / doubler category
    (candidates unverified until P5).
  - **D34** added to the decisions baseline (§12); **ADR 0006** is planned with package P5.
- **Delivery note (no requirement change; no FR ID added by P3-3/P3-4 UI).** **P3-3/P3-4 UI** —
  branch `feat/p3-3-p3-4-ui` (`14d4f7c` + fix `0f4b37d`), **merged `76cbf02`** (`merge: P3
  remainder — FX copy/paste settings and chains, apply to group/regions, scene badges and
  warnings`, `--no-ff --signoff`): FX `Copy/Paste settings`/`chain` (second row, lower zone
  **124 px**; in-process recipe-JSON snapshot clipboard; `To track...` menu + `TrackPickDialog`
  and `RegionApplyDialog` as modal top-level `juce::DialogWindow`); region menu apply to same
  group / selected regions from the **current mix**; FX scene badges via `SceneBadgeModel`
  (`addedWhileSceneActive` = `hasUnsavedSceneEdits()`, fallback base comparison); apply warnings
  in the status line; restored badge `Marker_ScenesRestoredBadge`; **8 new EN/RU keys**, 6 removed.
  Review: round 1 `changes requested` (B1 wrong-scope Clip/Master paste, M1–M8) → fix `0f4b37d` →
  delta **`approve with comments`** on `0f4b37d`; open follow-ups (M-A empty-chain cleanup is
  Major, etc.) — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4v, [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md)
  §7.13. Gate 2: on `14d4f7c` Release 12/12 (`331.46 s`) + ASan 12/12 (`380.09 s`); on **`0f4b37d`**
  Release **12/12** (`334.23 s`) + ASan **12/12** (`384.92 s`). Local: author fast-set 3/3, unit
  **216 / 82 768**, targeted integration **28/28 (1053)** on the Mac, `check_ui_ascii.py src
  --i18n` OK, `add_test = 12`; reviewer unit 216 / 82 768, 8 new keys, 6 removed. UX spec
  [`UX_FX_WINDOW.md`](UX_FX_WINDOW.md) §8 synchronised with the code; manual checklist —
  [`MANUAL_TEST_C4.md`](MANUAL_TEST_C4.md) §3a. **P3 is now fully closed** (base `4bc00dc` + this
  merge); P3 + concert-prep dmg/install — done by devops (2026-12-19), installed — awaiting
  owner acceptance. Details — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4v, §5.4w.
- **Delivery note — concert-prep (no requirement amended, no ID added).** **FR-CAP-28 / FR-MX-9 /
  FR-MET-1 delivered** — merge **`4f71621`** (`merge: concert-prep — concert session Open, 0.1 dB
  faders, mono input meters`; `--no-ff --signoff`), branch `feat/concert-prep` from `main`
  `76cbf02`: `d390741` + fix `2caa5d0`. Review: `approve with comments` on `d390741` (Major
  `deviceLost` on an idle prepared session + 2 minors) → **`approve` on `2caa5d0`**. Gate 2 on
  `2caa5d0`: Release **12/12** (`341.26 s`), ASan **12/12** (`390.72 s`). Local: author fast-set
  3/3, unit **219 / 83 231**, integration `concert Open*,concert recording*` **8/172**,
  `check_ui_ascii.py src --i18n` OK, `add_test = 12`; reviewer integration `concert Open*`
  **4/4 (76 assertions)**. **Delivered:** Open (FR-CAP-28: `[Open][Record][Cancel]`,
  `beginConcertRecording` without `session.record()`, `Main_ConcertSessionOpened`, transport
  Record starts the take; closing without a started take → `record.json` `status: "planned"`, cm
  DATA-04, `cm import` rejects as `recording-planned`; a started take with 0 frames stays
  `failed`/`channel-error`); faders 0.1 dB (FR-MX-9: `FaderDragMath.h` — 0.1 dB notch, trackpad
  accumulation, relative drag 0.1 dB/px, debounced save 400 ms per wheel burst, mouse-up save,
  jump-to-click kept in the mixer, `offsetTrackVolumeAutomation` during a playing curve; Inputs
  `WheelSlider` with jump-to-click off, sensitivity 1000; `makeup` untouched); mono VU (FR-MET-1:
  `MixerMeterModel::meterIsMono` — mono input/concert strip one full-width column, stereo/multi
  and master two). **Open follow-ups (not blockers, `EPIC9_GAPS.md` §5.4w):** `Enter`/`Esc` in
  `TextEditor`, early transport Record after Open before `isConcertRecordingReady()`, `makeup`
  without wheel/0.5 dB step, `concertTakeStartedMs`/`concertLimitMinutes` not read (nit),
  `InputsTracksPanel` destructor flush `save()` on a closed session (nit). Manual checklist —
  [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md). **Dmg/install — done by devops
  (2026-12-19):** Release build `scripts/local-macos-build.sh --jobs 4` (configure 9 s, build
  241 s, ccache 411/784 = 52.42 %), `--version` `raw-radio-studio 0.1.3 (JUCE 9.0.3, Tracktion
  Engine 3.5.0)`; dmg `dist/raw-radio-studio-0.1.3-macos-arm64.dmg` — **14 921 825 B**, mtime
  **2026-12-19 14:14:51 MSK**, sha256
  `da877660a0e0d42f71184b6856a5e160d5c88b2c0462c118abd4e1a7aa3e7220` (`hdiutil verify` VALID);
  binary `/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio` — **32 201 984 B**,
  sha256 `1538df7d525bd26e2eab4cfbe564fe7724aecb4f1ea1d1bc0e1420eed4759e91`, `--version` 0.1.3,
  quarantine removed, GUI not launched — **installed — awaiting owner acceptance**. Rollback:
  prior installed build at `$TMPDIR/raw-radio-studio-rollback/Applications-raw-radio-studio.app.20261219T111459Z/`
  (actual binary sha256 `6d22210f7d25a79517e17b240391deb29383dfd9ada3ef849b6cc8ebb053cef1` — a
  discrepancy with the documented `9ba8bdde…`, recorded as fact). Details —
  [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4w.
- Bumped document version to **1.18.0**.

### [1.17.0] — 2026-12-19 — Epic 9: P3 mixer buses/sends/return, master section + live LUFS/TP, mix.json GUI, pure scene badges (delivery note; no requirement change)

- **Delivery note (no requirement amended, no ID added).** **P3** (`130fc1c`, `423cf1f`, `0badcc9`,
  `16525ab`, `793dca8`, `edfc364`, merge `4bc00dc`): **P3-1 — mixer buses/sends/return**
  (`src/ui/BusModel.h`; send rows chip/level bar/dB, drag = one undo gesture, double-click;
  return strip B slot = listen chip; `RoutingPanel` create/remove bus one undo, listen, return
  gain, FX of the return; transient bus-listen: return → default output, other tracks' direct
  output → NONE so their chains/sends keep feeding the return, mix mute/flags untouched, output
  devices saved by `EditItemID` and restored by save/saveAs/close/New/Open/autosave and every
  export). **P3-2 — master section**: master gain, built-in + external master chain
  insert/remove/move Up-Down/editor/bypass, master plugin budget **16**
  (`AudioEngine::getEditLimits().maxNumMasterPlugins = 16`, with protected system inserts: monitor
  limiter, master level meter, live loudness meter), `Master` source in `FxPanel` (`FX - Master`,
  `Master FX` chip/button); live EBU R128 meter as pass-through master plugin
  (`LoudnessMeterPlugin`, `rrsLoudnessMeter`, engine `te::LoudnessMeter`): LUFS-I/LUFS-S/TP/LRA +
  limiter GR, lock-free reading snapshot, reset, inserted at session open without undo, never
  persisted in recipes/scenes, excluded from report, bypassed in offline renders (FR-LIM-5).
  **P3-3 (part) — `mix.json` Save/Load in the GUI**: `Mix file` menu → Save/Load through a
  FileChooser; save captures v3 (`fullChains=true`); load uses the strict v1/v2/v3 parser
  (`MixFileModel.h`, same as `--apply-mix`), scans plugins, asks confirmation, reparses safely
  after the scan, stores scenes as a batch (`setMixScenes`, one undo), no mutation on error.
  **P3-4 (pure)** — `SceneBadgeModel.h` (added by this scene / only in another scene / missing in
  scene over MixRecipe v3 for track/bus/master/clip) + EN/RU labels; UI wiring remains open.
  **Also:** library switches (`setCueSendEnabled`/`setCueSendLevelDb`/`beginCueSendGesture`/
  `endCueSendGesture`, `setCueMixListening`/`clearCueMixListening`), master chain APIs and
  master-editor slot, `LastDirectoryStore::Kind::mixFile`, EN/RU catalogue additions.
  **Not delivered in P3 yet:** P3-3 UI `Copy settings`/`Paste settings`/`Copy chain`/`Paste
  chain`, region-menu Apply to same group / selected regions dialogs, cross-track live paste;
  P3-4 badge painting in the FX chain and apply warnings in the status line; track reorder/clip
  drag. Review: round 1 `changes requested` → fix `edfc364` → `approve with comments`; gate 2
  Release 12/12 (`331.69 s`) + ASan 12/12 (`380.10 s`); local fast 3/3, unit 214 / 82 434
  assertions, targeted integration 88/88 (3724 assertions), `check_ui_ascii.py src --i18n` OK.
  Statuses and requirement wording unchanged; details — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4u,
  [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §7.12, manual checklist —
  [`MANUAL_TEST_C4.md`](MANUAL_TEST_C4.md).
- Bumped document version to **1.17.0**.

### [1.16.0] — 2026-12-18 — Epic 9: P1 MixRecipe v3, exact structural scenes, bypass, multi-clip remap, plugin transfer (delivery note; no requirement change)

- **Delivery note (no requirement amended, no ID added).** **P1** (`864029c`, `f2f8a80`, `57b64dc`,
  `af4e2f8`, `6b915e3`, `d2bb7ea`, `df441ea`, `76cf77b`, `24e326e`, merge `e12d9f2`):
  **MixRecipe v3** — `schemaVersion = 3`, parser accepts 1..3, v1/v2 stay strict; `clipEdits[]`
  (per-audio-clip `gainDb` [-60..+12], `pan` [-1..+1], `offsetSeconds` ≥0 finite, `pitchSemitones`
  [-24..+24], addressed `(trackIndex, clipId)` like `clipPlugins`, optional semantics, unknown key =
  error); `enabled` on every `PluginRef` (builtin/external, track/bus/master/clip; default `true`;
  absence = «do not touch» in sparse mode and `enabled` in exact mode; capture writes `enabled`
  only when `false`); `pluginsExact` (v3 only; full snapshot — extra plugins removed, missing
  inserted, state/params/enabled applied; bus creation remains sparse); writer emits minimal
  version (3 only with v3 data; v1/v2 captures byte-identical). **Exact structural scenes** —
  phase 1 read-only diff, phase 2 structural edits under `ScopedWriteSuppression` so
  `persist=false` writes no `.tracktionedit`; clip cap 5 enforced after removals; monitor
  limiter/`LevelMeterPlugin` never removed/recreated; rollback (guard) removes scene-added plugins
  and restores removed ones; idempotent switching; scene chains stored as full base64 state
  (`pluginsExact:true`), old v1/v2 scenes applied sparsely (lazy migration). **Bypass** —
  persistent per-plugin `enabled` API (`setPluginEnabled`, `setBuiltinPluginEnabled`,
  `setMasterPluginEnabled`, `setMasterBuiltinPluginEnabled`, `setClipPluginEnabled`,
  `setClipBuiltinPluginEnabled`; one undo, `persist=false`, equal value no-op); transient
  monitoring bypass (`setMonitoringBypass(scope)`/`clearMonitoringBypass()`; scopes `trackFx`,
  `trackInstrument`, `masterFx`, `allFx`; never disables the monitor limiter/meter; lifted by
  `save()`, export/render and `close()`; autosave skipped while bypass + playback); UI: `FxPanel`
  Bypass/Enable + BYP badge, `MixerPanel` per-track **B**, global **FX BYP**, banner
  «MONITOR BYPASS - not in render» (EN/RU catalogue keys). **Multi-clip & debts** —
  `remapConcertClipsToCanonical` updates each clip in place (split/duplicate/offset/fades/gain/pan/
  pitch/clip plugins/`clipId` survive); `clipEdits` Session API (`setClipGainDb`, `setClipPan`,
  `setClipOffsetSeconds`, `setClipPitchSemitones`); split/duplicate copy clip plugins with a new
  `clipId`; `WavExport` renders to a temp neighbour and atomically replaces the destination;
  `--verify` is multi-clip/return-aware (`checks.everyChannelHasClips`/`nonReturnTracks`/
  `returnTracks`/`totalClips`; `clips.relativeSources` and `checks.noRelativeSources` are
  **informational**, not part of `ok`; missing files/channels still fail); headless reopen
  recovers missing external plugins after a scan. **Plugin transfer (P1-5)** —
  `PluginSettingsTransfer.h` single/chain transfer by identity (builtin params / external state +
  effective `enabled`; `optional` never transferred; sparse→exact guard, skipped/incompatible
  reported), `setMixScenes` (one undo + audits), `applyPluginSettingsToScenes`/
  `applyChainToScenes`/`applyPluginSettingsToTrack`/`applyChainToTrack` (exact reconciliation, one
  undo/save, rollback on failure); UI commands/picker deferred to P3-3. Review: several
  `changes requested` rounds → **`approve`** on `24e326e`; gate 2 Release 12/12 (`327.69 s`) +
  ASan 12/12 (`369.75 s`) on the 105 box; local fast 3/3, unit 210 / 77 791 assertions, targeted
  integration green, `check_ui_ascii.py src --i18n` OK. Statuses and requirement wording unchanged;
  details — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4s, [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md)
  §7.10, manual checklist — [`MANUAL_TEST_P1.md`](MANUAL_TEST_P1.md).
- Bumped document version to **1.16.0**.

### [1.15.0] — 2026-12-18 — Epic 9: P0 FX fit-or-hide / overlay windows / persisted scenes; P0.5 UI localization EN/RU (delivery note; no requirement change)

- **Delivery note (no requirement amended, no ID added).** **P0** (`ce31589`→`2827807`, merge
  `c877ab9`): FX editor fit-or-hide (`fxwin::EditorHostLayout.fit`/`presentEditorHost`, card
  `Editor WxH does not fit` / `Enlarge the FX window or use Open in window.`, hidden when `!fit`,
  returned on enlarge without recreate, self-resize rechecked with `editorBoundsFitViewport`);
  draggable/resizable FX and Markup windows (`OverlayWindowGeometry.h`: header drag 3 px, edge/corner
  6/12 px, anchored opposite edge, overlay clamp, `Esc` cancels; persisted `ui.fxWindowX/Y/Width/Height`
  and `ui.markupWindowX/Y/Width/Height` in the app `PropertiesFile`, old files without X/Y centred);
  persisted `ui.scenesFollowRegions` (restore applies the active region's scene with `persist=false`,
  manual toggle keeps old behaviour, busy defer, failure turns the setting off). **P0.5**
  (`9a3dea4`, `5716431`, merge `c8c35b7`): UI localization **EN/RU** — compile-time `TextKey`
  catalogue (`RRS_UI_TEXT_KEYS`, **713 keys**; EN table ASCII = previous strings; RU UTF-8 table in
  `src/ui/UiTranslationsRu.cpp`, the only Cyrillic allowlist; `UiLanguage.h`, `UiText.{h,cpp}`);
  `ui.language` app setting (`system|en|ru`, default `system`, explicit wins, `system`+`ru*`→RU
  else EN, applied after restart with prompt); all user-facing UI/model strings migrated through
  `tr()`, tokens (`VST`/`AU`/`LV2`/`TRK`/`IN`/`FX`/`M`/`S`/`N`/`A`/`L`/`R`/`P`/`F`), formats, paths
  and CLI/logs are not translated; engine errors (`src/studio`) remain EN until P0.5b;
  `tools/check_ui_ascii.py` allowlists exactly `src/ui/UiTranslationsRu.cpp` (ASCII + U+0400–U+04FF)
  and adds `--i18n` scan. **i18n rule:** UI source strings stay ASCII except
  `src/ui/UiTranslationsRu.cpp`. Review: P0 `changes requested` → `approve with comments` on
  `2827807`; P0.5 `approve with comments` on `5716431`; gate 2 Release/ASan 12/12 on the 105 box;
  local fast 3/3, unit 204 / 77 026 assertions, integration `ui language` + 33/33 targeted,
  `check_ui_ascii.py src --i18n` OK. Statuses and requirement wording are unchanged; details —
  [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4q/§5.4r, [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md)
  §6.6/§7, manual checklists — [`MANUAL_TEST_FX_WINDOWS.md`](MANUAL_TEST_FX_WINDOWS.md),
  [`MANUAL_TEST_I18N.md`](MANUAL_TEST_I18N.md).
- Bumped document version to **1.15.0**.

### [1.14.9] — 2026-12-16 — Epic 9: unified FX window (Track/Clip, embedded plugin editor, built-in picker) — C3 of package (a) (delivery note; no requirement change)

- **Delivery note (no requirement amended, no ID added).** **C3 «внешние плагины как встроенные»,
  часть 3/3** (`60bf875`, `0917fb7`, merge `160867c`): `FxPanel` redesigned into one FX window with
  Track/Clip sources (source always Track on open), clip combo (audio clips only; MIDI rows
  disabled), chain badges (`Built-in`/`VST`/`AU`/`LV2`/`Missing`), built-in sliders + guidance, an
  embedded native `AudioProcessorEditor` host (fixed centred at the top with scroll / resizable
  within its constrainer), `Open in window` / `Embed` / `Bring to front`, an embedded modal plugin
  picker, missing/no-editor/error/empty states, clip limit 5, busy scrim/blocker during an offline
  render, and persisted window size (`ui.fxWindowWidth`/`ui.fxWindowHeight`, size only; window
  centred) via the app `PropertiesFile`. `FxWindowModel.h` (pure geometry, chain view, state machine,
  editor host layout, title-row layout, strings); `Session` editor slot (`acquire`/`release` track
  and clip editors, window helpers, `show*PluginEditor` releases the embedded editor first,
  release on removal/undo/redo/close/open/deleteClip/loop/stretch/remap/removeTrack/
  removeInstrument/removeCueMix/`~Session`); `insertPlugin`/`removePlugin` own undo transaction;
  `AudioEngine(false)` uses `HeadlessPluginWindow` for tests. Review `changes requested` on `60bf875`
  → `approve with comments` on `0917fb7`; gate 2 Release/ASan 12/12 on the 105 box. Statuses and
  requirement wording are unchanged; follow-ups and live state — [`EPIC9_GAPS.md`](EPIC9_GAPS.md)
  §5.4o, [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §6.6, manual checklist —
  [`MANUAL_TEST_C3.md`](MANUAL_TEST_C3.md).
- Bumped document version to **1.14.9**.

### [1.14.8] — 2026-12-16 — Epic 9: clip plugin instances (external VST and built-in effects) — C2 of package (a) (delivery note; no requirement change)

- **Delivery note (no requirement amended, no ID added).** **C2 «внешние плагины как встроенные»,
  часть 2/3** (`4cad291`, `189fded`, `5f0e029`, `a70936e`, `f413652`, merge `b6ed2b8`): hosted VST
  and studio built-ins (`reverb`, `delay`, `chorus`, `phaser`, `eq`, `compressor`, `lowpass`,
  `pitchshift`) on `AudioClipBase::pluginList`, limit `maxPluginsOnClip = 5` total (built-in +
  external), addressed by `trackIndex` + `clipId` (`EditItemID`: stable across save/reopen/move/trim;
  split/duplicate/recreate or a track move changes the address). `Session` clip plugin API
  (`getClipPlugins`, `insertClipPlugin`, `insertClipPluginAtExternalOrdinal`, `removeClipPlugin`,
  `get/setClipPluginState`, `showClipPluginEditor`, clip built-in insert/remove/params + gesture,
  `getClipPluginListSize`). `MixRecipe` v2 `clipPlugins[]` (built-in + `params` / external + `ordinal`
  + `optional` + `state` cap 2 MiB; mutual exclusion; v1 refuses `clipPlugins`; implicit ordinals
  normalised). Capture emits deterministic `clipPlugins[]` with `optional: true` for both kinds and
  contextual warnings; `MixRecipeApply` phase 1 read-only validates and simulates the exact capacity
  against the actual clip plugin-list size (required over the limit → error, optional → warning +
  `capacitySkip`), phase 2 inserts/updates with `persist = false`. Scenes/renders
  (`RegionSceneGuard`/`RegionSceneController`, `--export-regions`, `--export-stems --region`) and the
  CLI pre-scan cover clip plugins. Review `approve with comments` on `5f0e029`, `approve` on
  `f413652`; gate 2 Release/ASan 12/12 on the 105 box. Statuses and requirement wording are
  unchanged; follow-ups and live state — [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4n,
  [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §6.6.
- Bumped document version to **1.14.8**.

### [1.14.7] — 2026-12-16 — Epic 9: external plugin state in MixRecipe v2, scenes and renders — C1 of package (a) (delivery note; no requirement change)

- **Delivery note (no requirement amended, no ID added).** **C1 «внешние плагины как встроенные»,
  часть 1/3** (`403a195`, `a0f95d0`, `2ad48e3`, merge `4a82e98`): `MixRecipe` schema **v2** —
  external entries in `plugins[]` / `buses[].plugins[]` / `masterPlugins[]` carry `ordinal` (int ≥ 0,
  0-based among the scope's external plugins) and `state` (non-empty canonical base64, decoded cap
  2 MiB); `params` remain built-in only; v1 stays strict (no `ordinal`/`state`, no external master
  plugins); `toJson` writes version 2 only for external state or explicit `ordinal > 0`. Capture
  (`captureMixStateAsRecipeJson`) takes external state on tracks/bus returns/master and reports
  oversized state, empty vendor/name and read failures through the new `warnings` sink.
  `Session`: `get/setExternalPluginState` (one undo transaction, undo/redo restore the state,
  `persist=false` writes nothing), `getMasterPlugins`, `insertMasterPlugin` (before the monitor
  limiter), `get/setMasterPluginState`. `MixRecipeApply`: read-only phase 1 (missing required → error
  before any mutation, optional → warning + state skipped), positional insert phase 2 (occupied slot
  → warning, no duplicate; hole → clamp + warning), idempotent re-apply. CLI: `--apply-mix` v1/v2;
  pre-scan for `--export-regions` / `--export-stems --region` when a scene names an external plugin.
  Review `approve with comments` on `2ad48e3`; gate 2 Release/ASan 12/12 on the 105 box. Statuses and
  requirement wording are unchanged; follow-ups and live state — [`EPIC9_GAPS.md`](EPIC9_GAPS.md)
  §5.4m, [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §6.6.
- Bumped document version to **1.14.7**.

### [1.14.6] — 2026-12-15 — Epic 9: live region scenes, the automation fader trim, the release render (delivery note; no requirement change)

- **Delivery note (no requirement amended, no ID added).** **Live region scenes** (`58f0a49`,
  `ea6a72a`, merge `e354ccc`): the active region follows the playhead (`regionAt`, half-open
  `[start, end)`) or the `Markup` click; switching regions auto-saves the previous region's edits
  (when the mix differs) and applies the new region's scene — or the captured base mix — and edits
  auto-save after an 800 ms debounce. **Fader trims the track volume automation** (`e368593`,
  `bec17cf`, merge `5ef016a`): `Session::offsetTrackVolumeAutomation`; a fader drag over a curve is
  one gesture (one undo transaction, one save on mouse-up, no graph rebuild per move — works during
  playback); `persist=false` is honoured by clear/set/offset automation; recipe
  `automation: [{trackIndex, points: []}]` **clears** the curve. **Release render** of
  `concert-2026-12-12`: `studio/Renders/release/` — 8 WAV 24/48 + `<name>.report.json` (R6 defaults
  −13.5 / TP −1.0, `scene` recorded) + `mp3/` (MP3 320 + ID3) + `checksums.txt`; measured −18.2…−22.2
  LUFS, **TP −1.0 dBTP** on all eight — the true-peak limit is a gain hold-back, not a limiter, so
  −13.5 LUFS is not reached at peaks near the ceiling (known). Statuses are unchanged from 1.14.5;
  follow-ups and the next-session queue — [`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md) §5b,
  [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4l.
- Bumped document version to **1.14.6**.

### [1.14.5] — 2026-12-15 — Epic 9: R6 mastering render, range/stems export, region mix scenes, FX panel (delivery note; no requirement change)

- **Delivery note (no requirement amended, no ID added).** Four packages landed in `main` after
  §5.4j: **R6 mastering render** (`adb74ea`, `8ea9a25` — `WavExport::Mastering` mapped 1:1 onto the
  engine's `Renderer::Parameters`: `shouldNormaliseByLUFS`, `normaliseToLevelDb` −13.5,
  `limitTruePeak` as the engine's gain hold-back, `truePeakCeilingDb` −1.0, `ditheringEnabled`; a
  sidecar `<name>.report.json` with the engine-measured `measured{integratedLufs, truePeakDb,
  samplePeakDb}`, `targets`, `masterChain` (monitor-only plugins excluded), `studioVersion`, `utcDate`;
  `--export-session`, `--normalise-lufs`, `--true-peak`, `--plain-render`, `--measure <file.wav>`;
  master built-in effects by `masterPlugins[]` / `Session::insertMasterBuiltinPlugin`), **range /
  stems / multitrack export** (`b06c660`, `f3ea9fb` — `--export-multitrack`, `--export-stems`,
  `--include-master`, `--region`/`--range`, `--tracks`, Markup row menu, `TrackSelectDialog`),
  **region mix scenes** (`be29fa0`, `b22a2af` — a `MixRecipe` JSON per region keyed by `markerId`, in
  the Edit (`rrsMixScenes`) + audit `<studio>/mix/regions/<markerId>.json`, `scenes[]`, applied by a
  region render and reported as `scene`) and the **per-track FX panel with `EffectGuidance`**
  (`dca0e55`, `3fd93f3` — `src/ui/FxPanel.*`, `src/ui/EffectGuidance.h`, human-unit sliders with a
  typical/red-zone guidance bar, undo per change, one save per drag gesture, six locked panels).
  **Statuses:** FR-MM-6/8/9, FR-MST-1/3/4/5/6 and FR-AUT-1/2/7 are **partial**; FR-MM-10,
  FR-MST-2/7 and FR-LIM-5 are **delivered**; A/B (FR-AB-1…5) and the live LUFS/TP master meter stay
  open. Review follow-ups are recorded in [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4k. No new requirement
  IDs are introduced.
- Bumped document version to **1.14.5**.

### [1.14.4] — 2026-12-14 — Epic 9: headless mixing tooling delivered (delivery note; no requirement change)

- **Delivery note (no requirement amended, no ID added).** The studio can now **render the marked
  regions** (`--export-regions [<dir>]` and a per-row action in the `Markup` panel) and **apply a JSON
  mix recipe headlessly** (`--apply-mix <file.json>`, `MixRecipe` v1: `tracks`, `buses`, `sends`,
  `plugins`, `masterGainDb`, `automation`, strict parser, validation before any mutation, idempotent
  re-apply), with **8 built-in Tracktion effects** (`BuiltinEffects.h`), **track volume automation**
  (`Session::setTrackVolumeAutomation` and friends) and an **export lock** (`EditActionLock.h`).
  `--list-plugins` prints the plugin identities a recipe is written against. Status and limits —
  [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4j; what it produced on the real session —
  [`HANDOFF_MIX_MASTERING.md`](HANDOFF_MIX_MASTERING.md) §6.1–6.2.
- **No requirement IDs for the next stage.** GUI mixing tools, R6 and an in-app assistant agent are
  planned in [`PLAN_MIX_GUI_AGENT.md`](PLAN_MIX_GUI_AGENT.md); their requirements (with IDs) are a
  **separate spec package** and are deliberately not invented here.
- Bumped document version to **1.14.4**.

### [1.14.3] — 2026-12-14 — FR-CM-8 revised: markup is also authored by a drag on the ruler

- **Changed [FR-CM-8](#392-concert-master-session-import-contract) — a requirement change, owner
  decision 2026-12-14.** The authoring set of the markup stage no longer stops at the `Markup` list
  panel: a **point marker's flag** is dragged on the ruler, a **region's edges** resize it and a
  **region's body** moves it. A press that never passes the drag threshold is still a **seek** (the
  same 5 px flag zone, resolved on release), click/drag on empty ruler stay **seek/scrub**, `Shift`+drag
  stays the `FR-EXP-2` export selection, and the lanes keep their clip gestures. One drag is **one
  `UndoManager` transaction, one save and one audit write at its end** — nothing is written to disk
  while the drag is live, and `Esc` rolls that one step back without creating a new undo step (the
  cancelled drag stays on the redo stack — known behaviour). The grab offset is preserved, so the
  object never jumps under the cursor; clamps are ≥ 0 and ≥ 1 sample of span, a region move keeps its
  length, a point stays one sample. The earlier wording "ruler gestures do not change" now covers only
  seek/scrub, the export selection and the 5 px flag click.
- **Delivery note (ruler drag).** `a90782e` — the hit-test (`ui/MarkerLayout.h`: flag / region start /
  region end / region body, nearest wins, an edge outside the window is not hittable, a region thinner
  than 10 px offers no body), `Session::beginMarkerDrag` / `updateMarkerDrag` / `endMarkerDrag`
  (marker id + press-time geometry, never the clip; close/open/undo/redo drop an unfinished drag);
  `a1e4077` — the drag repaints through `getMarkerRevision()` instead of a change message (a change
  message rebuilt the mixer and the `Markup` rows at mouse-move rate, so the panel now shows the new
  time on release), the grab offset, and no phantom "no marker drag is in progress" from a press that
  never moved. Review verdict not recorded in the docs yet; **owner acceptance on a packaged build is
  pending**. No new CTest (`grep -c add_test CMakeLists.txt` stays 12).
- **Known limits of the gesture:** a drag past the window edge stops at the edge (no auto-scroll), a
  region that starts left of the visible window cannot be grabbed by its left edge, and the `Markup`
  rows follow on release only.
- **No code, dependency or licensing change in this document update; no other requirement amended.**
  Bumped document version to **1.14.3**.

### [1.14.2] — 2026-12-13 — Epic 9 markup stage: FR-CM-8, marker/region authoring in the studio

- **Added [FR-CM-8](#392-concert-master-session-import-contract) — a new requirement, not a wording
  fix.** Authoring moves into the studio: a **`Markup` list panel** (`src/ui/MarkerListPanel.{h,cpp}`
  over the pure `src/ui/MarkerListModel.h`) creates a point marker at the playhead, makes a region of
  the current selection, edits a row's name/time inline (Enter applies, Esc/focus loss cancels),
  deletes from a row, and a click on a row moves the playhead. The **Edit state is the source of
  truth** and `studio/notes.json` is the audit copy (D27/D33, same rule as the routing sends); the
  recording root stays read-only (FR-CM-3). **Ruler gestures are unchanged** — the panel replaced the
  earlier "click the ruler to create a marker" sketch.
- **Delivery note (markup stage).** `9a11826` (Session authoring API, one undo step per action, pure
  row model), `43af003` (`getMarkerRevision()` split off the session identity, one region gate, total
  row order), `03fb4dd` (`Markup` panel), `b4fd30a` (scroll to the new row, `std::isfinite` hardening,
  Delete gate as a pure predicate), `c255fa5` (audit copy written from the **Edit**, `importMarkers`
  snapshot + `markersWrittenAt`, `--verify` accepts authored sessions, headless `--add-marker` /
  `--add-region`), `7d2bf2a` (real UTC stamp, strict CLI time validation before opening, region end
  compared by `--verify`). Review `approve` on `7d2bf2a`; **owner acceptance on a packaged build is
  pending**. No new CTest (`grep -c add_test CMakeLists.txt` stays 12).
- **Still open, deliberately not covered by FR-CM-8:** region-as-scope (FR-MM-4, FR-MX-7), the
  markers-only re-import offer (FR-CM-5), snap/grid (Epic 8 phase 4).
- **No code, dependency or licensing change in this document update; no other requirement amended.**
  Bumped document version to **1.14.2**.

### [1.14.1] — 2026-12-11 — R4b Inputs panel: one selector for `IN→TRK` (FR-RTM-10 rewritten)

- **Changed [FR-RTM-10](#3153-requirements-fr-rtm-117) — a requirement change, not a wording fix.**
  The **Inputs row no longer chooses a track**: it carries a **read-only `IN NN`** (the physical
  device channel that row *is*), the role, `Rec`, `Mon` (+ level), `Arm`, trim, meter and `CLIP`. The
  **track row** (`TRK N` + name) keeps the **single `Input ▾`** — the only editor of the `IN → TRK`
  relation; one input on two tracks stays legal (duplicate take). **Duplicate selector removed
  (owner decision 2026-12-11): the IN→TRK relation is edited in one place** — the removed input-row
  `→ Track ▾` duplicated `Input ▾` and let the same link be changed from two sides. Labels `Rec`/`Mon` stay the same in EN (RU via the EN/RU catalogue); the input drop-down renders the current input as `IN NN <role>` / `None`.
- **§3.15.4 (surface table) and §6.2 (`Routing — lists` inventory row)** describe the same surface:
  read-only `IN NN` + `Rec`/`Mon` in the input row, one `Input ▾` in the track row.
- **Delivery note (S1 + P0 package).** The lists landed in `5a5a04c`/`52dc88a`; the duplicate selector
  was removed in `cb97db9` together with the Inputs/Tracks P0 package (panel rebuild on
  open/close and after a track is removed, emptied model persisted, edit saved on mouse-up/discrete
  action instead of every slider step, `engineItemID`-based pruning of phantom rows). **`REC` still
  does not feed the take writer** — recording follows `Arm`/`IN→TRK` (FR-RTM-3, next package).
- **No code, dependency or licensing change in this document update; no other requirement amended.**
  Bumped document version to **1.14.1**.

### [1.14.0] — 2026-12-10 — R4b v1 facts: `MON` bus is the intended only input monitoring path; one input tap; surfaces and naming

- **Amended [FR-RTM-4](#3153-requirements-fr-rtm-117)** with the two v1 delivery facts of the owner's
  decision (2026-12-10): an input offers the **single tap `post-trim`** (the input path has no fader and
  no FX stage yet; `post-fader` for an input appears only with them, so **FR-RTM-7 is not rewritten**),
  and the **`MON` bus is the only path that monitors an input** — the Tracktion device monitor is not to
  be used for inputs (`monitoringEnabled` switches the `MON` bus only and the take gate mutes it too;
  since `94d5906` the `configureTracks` pass sets it **off unconditionally** — `monitoringEnabled` does
  not participate in that line — a test hook reads the device mode during the pass, and
  `enforceDeviceMonitorOff()` stays a backstop outside it; `EPIC9_GAPS.md` §7.2). The accepted
  consequence is stated: an input heard in the headphones does not pass the FX chain or the fader of
  the track being recorded. The `IN → MON` row of the §3.15.2 rule table carries the same v1
  note.
- **§3.15.4 — surfaces and naming.** The compact **«Monitor» panel** (FR-RTM-11) is a **non-modal
  overlay opened by the `Monitor` button** (not a column, not a tab; the working view stays on screen).
  The name **`Routing`** belongs to the matrix tab; the existing Epic 3 overlay
  (`src/ui/RoutingPanel.{h,cpp}`, «Routing & Cue Mixes») is renamed **`Outputs`** («Outputs, Submixes &
  Cues») — labels only, **files and classes are not renamed**. The label change ships with the **R4b
  UI package**; until then the build still shows `Routing`. The shared boundaries (§3.15.5) and the
  §6.2 screen inventory say so.
- **Status of §3.15 restated:** the model half — `RoutingModel`, its Edit-state persistence, the
  presets and the input `MON` bus (`7691d63`, `c25ebf8`, `660b3fa`) — is **in the tree** and was
  reviewed **`changes requested`** ([`EPIC9_GAPS.md`](EPIC9_GAPS.md) §7.2); the fix packages
  `915bb86` (B1 + four majors) and `94d5906` (both delta majors + five minors) are **approved** on
  `94d5906` — the code is accepted, stage acceptance (R4b-6, owner) is still open; any later commit
  invalidates that `approve`; the routing lists, the Monitor panel, the Routing tab, `TRK→MON` audio and the XR18 acceptance are open.
  Every FR-RTM row keeps phase `planned (R4b)`.
- **Corrected wording after the delta review (`660b3fa..915bb86`, then `915bb86..94d5906` — `approve`
  on `94d5906`):** the routing audit copy covers a concert **project** and, since `94d5906`,
  a **live recording** session too — `writeConcertRecordingNotes()` merges routing + channel map +
  `pair_*` + `inputTrackModel` and is also called from `writeRoutingAuditCopy()` (FR-RTM-14). No
  requirement or phase changed; see [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4b (R4b-8) and §7.2.
- **No new requirement, no code, dependency or licensing change.** Bumped document version to
  **1.14.0** (a delivery/vocabulary correction: the v1 behaviour of a v1 requirement is now stated as
  fact instead of as an option).

### [1.13.0] — 2026-12-10 — Output protection: master plugin (off = 0 dBFS, on = ceiling); bypass in render

- **Corrected [FR-CAP-27](#3108-meters-monitoring-and-input-trim-delivered-behaviour-r2r2b)** (studio
  output protection). The previous contract — a hard **−1 dBFS** clamp in the last
  `AudioIODeviceCallback`, marked *delivered (P0)* — was **architecturally impossible**:
  Tracktion renders into its own **real** output buffer, while our device callbacks receive a
  **temporary** one, so a callback-level clamp never sat on the real output path. The claim is
  **withdrawn**; the requirement now places the protection in a **master plugin inside the Edit
  graph**, where the real output exists. New behaviour: **limiter on** → user ceiling (default
  **−1.0 dBFS**, range **0.0 … −6.0 dBFS**); **limiter off** → an **always-active hard limit at
  0 dBFS** (overload is audible and metered, but the output never exceeds full scale); the limiter is
  a **monitoring/mix-path** component and is **bypassed in every offline render** (session / region /
  stems), where the delivered level is set by the R6 normalisation. Phase: **revised — planned
  (R4-8)**; the old «delivered» state is retired, not silently kept.
- **Rewritten [FR-LIM-1, FR-LIM-4, FR-LIM-5, FR-LIM-6](#3113-master-limiter-fr-lim-16)**: the
  ceiling is a **dBFS** sample-peak value (true peak stays the R6 render target, FR-MST-2), the
  off-state 0 dBFS limit is a **fixed invariant** (not configurable state), and FR-LIM-5 now says
  explicitly that the protection **never enters an offline render** and that the withdrawn callback
  clamp must **not** be reintroduced as a third gain stage — there is exactly one protection, in the
  master plugin.
- **Updated for consistency:** FR-CAP-19 (monitoring row now points at the master-plugin
  protection), the P0 incident note (§3.10.8), the shared boundaries of [§3.14](#314-boundaries-shared-by-stages-r4r6)
  and the R4b intro (§3.15) that quoted the old clamp.
- **No code, dependency or licensing change.** Bumped document version to **1.13.0** (a requirement
  correction, not a narrative fix: a hard safety guarantee changes mechanism and phase).

### [1.12.0] — 2026-12-09 — Epic 9: R4b routing-matrix contract specified (lists first); no code

- **Added [§3.15 Routing matrix — destinations × sources × tap points](#315-routing-matrix--destinations--sources--tap-points-stage-r4b-planned)**
  (stage **R4b**, **planned**; inserted between R4 and R5, **R5–R7 not renumbered**), the
  implementation contract of the owner's routing decisions **D32** (routing) and **D33** (storage):
  **FR-RTM-1…17** — three layers (**sources** `IN 1..N`, scaled to the device — XR18 = 18, not a limit — with name/role + trim, and `TRK 1..N` with
  clip + fader/pan, `BUS` later; **receivers** `REC` / `MON` / `MAIN`, `EXPORT` later;
  **rules** `IN→REC` (any input → any record channel, **one source per channel**, `post-trim`),
  `IN/TRK→MON` (any combination, per-source level, input `post-trim`/`post-fader`, track `post-fader`),
  `TRK→MAIN` (all tracks post-fader/pan + master limiter)); **duplicate sends refused by the
  model** (`rejected: duplicate-send`) while `IN→TRK` may legitimately feed two tracks (duplicate
  take, R2b; two armed tracks = two files, warning not error); three tap points (`post-trim`, `pre-fader`, `post-fader`) with `pre-FX`/`post-FX`
  **reserved until an input FX stage exists** and never shown as placeholders; frozen level
  semantics (`trim` = record gain, `input fader` = Monitor send only, `track fader/pan` = contribution
  to MAIN, `master fader` = output) and a **verifiable** pre-fader record guarantee (mute/solo/faders/
  monitor level never change a recorded sample — byte-identical WAV test); **lists are the primary
  UI** (`→ Rec`, `→ Track ▾`, `→ Mon` + level in the Inputs rows; `Input ▾`, `New track from this
  input`, `Monitor on/off + level` in the track strip), a **compact Audacity-like «Monitor» panel**
  (monitored inputs and tracks with level + mute per source and one overall level), and a
  **«Routing» tab** as the overview matrix (three tables, coloured tap dots + legend, default tap,
  presets `Concert 18ch` / `Overdub 1 mic` / `Board L/R`, save/load); state as **`routing.sends[]`**
  in `.tracktionedit` (Edit-state custom ValueTree property — the source of truth) plus an audit copy in `studio/notes.json` (presets = named send sets, applied
  as one undoable action); Monitor never auto-enabled, speaker output confirmed, a take never
  interrupted (FR-CAP-19/24/26/27); and the hard boundary **«the studio never writes to the
  console»** (no OSC/MIDI/network, no XR18 In/Out, Ultranet/Aux/Main sends, remote gain or phantom) —
  the console's USB Sends tap decides what reaches the Mac.
- **Added §3.15.2** (the rule table), **§3.15.4** (UI surfaces: lists, Monitor panel, Routing tab +
  presets), **§3.15.5** (v1 boundaries: no Ultranet/Aux Out/Main Out from the studio, no `BUS`/
  FX returns, no `pre/post FX`, no LUFS — R6) and the R4b acceptance hook.
- **Added decisions D32 and D33** ([§12](#12-decisions-baseline-adr-style-table)) and their
  engineering-detail note in §12.1: the console decides *what reaches the Mac*, the studio decides *what the studio does
  with it*; the vocabulary is mirrored, the values are not shared.
- **Updated for consistency:** §6.2 screen inventory (lists, compact Monitor panel, Routing tab),
  §11 glossary (destination, routing matrix, send/`routing.sends[]`, tap point), §9 Epic 9 stage
  table (R4b row with requirement IDs) and the Epic 9 status/summary notes.
- **Requirement count:** no existing ID touched (FR-CAP-1…27 / FR-CM-1…7 / FR-MM-1…16 / FR-MIX-1…9 /
  FR-MX / FR-MET / FR-LIM / FR-AUT / FR-MST / FR-AB unchanged, NFR unchanged); **new family
  FR-RTM-1…17**. The stage implements the existing FR-CAP-25/26 and FR-MX-4/6 rules — no DSP,
  dependency or licensing change.
- **Owner answers folded into §3.15 (same 1.12.0, before the first commit of this entry):**
  the input list is **`IN 1..N` scaled to the device** (18 = XR18, not a ceiling — FR-RTM-1);
  `pre-fader` ≡ `post-trim` until input FX exist, the UI offers **one** item, and the monitor gain is
  applied **exactly once** (new **FR-RTM-17**, tested; for `post-trim` the input fader is not applied,
  for `post-fader` it is); duplicate takes stay legal — `IN→TRK` may feed two tracks and two armed
  tracks produce two files, surfaced as a **warning/badge**, never a blocking error (FR-RTM-6);
  `TRK→MON` + `TRK→MAIN` at once is **intended** (FR-RTM-4); MON levels are **−60…+6 dB, step 0.5**
  with a separate per-source **mute** (FR-RTM-11); tap colours `post-trim` **green**, `pre-fader`
  **yellow**, `post-fader` **blue** with the legend at the panel bottom (FR-RTM-12); the Edit state
  is the **single source of truth** and `notes.json` only an audit copy (**D33**, FR-RTM-14);
  `Board L/R` is **two mono tracks + a link pair**, not a stereo track, and presets set sends only
  (D33, FR-RTM-14).
- **No code, dependency or licensing change.** Bumped document version to **1.12.0**.

### [1.11.0] — 2026-12-08 — Epic 9: R4/R5/R6 contract specified (mixer, automation, mastering + A/B); no code

- **Added [§3.11 Mixer — strips, metering and the master limiter](#311-mixer--strips-metering-and-the-master-limiter-stage-r4-planned)**
  (stage R4, **planned**), the implementation contract of FR-MM-4/5/7/8/12:
  **FR-MX-1…8** — frozen level-fader law (linear-in-dB **−40…+6 dB**, unity ≈ 0.87, mute detent;
  model clamp −100…+12 dB stays wider, no second taper), frozen pan range/law (`−1…+1`,
  engine `PanLawLinear`, no selector), mute/solo semantics (explicit mute vs derived mute-by-solo,
  additive solo, no solo-isolate, master solo N/A), linked-pair strip (one control set, **two**
  meters, gain once, one undo step, one curve set), master plugin-chain UI with the `LevelMeterPlugin`
  pinned last, **monitor mute ≠ mix mute**, region-as-scope (focus/solo/next-prev/zoom-to-region,
  transient), export of selected tracks with progress + cancel and no partial files;
  **FR-MET-1…5** — **per-track and master L/R meters** replacing the single `max(L,R)` bar (engine
  already returns both channels), **one peek source** for mixer strips, lane mini-meters and the
  `IN`/`MASTER` panel (30 Hz pump → `MeterCache`, read-and-clear consumed once), 20–30 Hz refresh,
  pinned master meter insert, input metering not regressed;
  **FR-LIM-1…6** — **master limiter** with a **−1.0 dBTP** default ceiling (0.0…−6.0 dBTP,
  overridable), **library-only DSP** (`juce::dsp::Limiter` or the engine's limiter — no algorithm
  written here), GR + max-hold indication, overload behaviour («heavily limited» above 6 dB GR for
  2 s), it sits **before** the unconditional −1 dBFS clamp (FR-CAP-27) and never sets the delivered
  level, state in `studio/notes.json`.
- **Added [§3.12 Automation — fader and pan](#312-automation--fader-and-pan-stage-r5-planned)**
  (stage R5, **planned**) — **FR-AUT-1…8**: fader + pan only (track, master, linked pair as one curve
  set), the engine's `AutomatableParameter`/`AutomationCurve` as the model with one unit converter,
  `read/touch/latch/write` modes persisted with the Edit, write-on-move via
  `AutomationRecordManager`, **one pass = one undo transaction**, a per-lane curve UI that respects
  the R3 zoom/snap, curves stored only in `.tracktionedit` (orphan curves open, don't fail), and the
  explicit boundaries (no plugin-parameter automation, no trim mode, no MIDI-learn).
- **Added [§3.13 Mastering, delivery and reference A/B](#313-mastering-delivery-and-reference-ab-stage-r6-planned)**
  (stage R6, **planned**) — **FR-MST-1…7**: EBU R128 + true-peak meter via `te::LoudnessMeter`;
  mastering render via `Renderer::Parameters` (`shouldNormaliseByLUFS`, `normaliseToLevelDb = −13.5`,
  `limitTruePeak`, `truePeakCeilingDb = −1.0`, all overridable and all stated in the report); render
  scope full/region/selected tracks/stems with ±1 ms region length and NFC/Cyrillic names;
  `getProgress()`/`cancel()` surfaced (≤ 1 s, no partial files); **dither engine-only, off by default
  at 24-bit, recorded in the report** (owner confirmation open); a sidecar render report (LUFS, TP,
  targets, chain + versions, version, date); delivery is WAV 24/48 only — MP3/ID3/checksums stay in
  `cm`/ffmpeg. **FR-AB-1…5**: reference from `<cm-project>/master/*.wav` (fallback `mix/`) read-only
  with provenance shown, in-sync click-free switching at **matched loudness**, **ΔLUFS/ΔTP** metrics
  against the −13.6 LUFS / −1.9 dBTP reference, the reference excluded from every render path, and
  A/B as a comparison (no auto-matching, FR-MM-2).
- **Added [§3.14 Boundaries shared by stages R4–R6](#314-boundaries-shared-by-stages-r4r6)** — one
  table tying the new stages to the standing limits: no bespoke DSP (NG9, qualified by FR-LIM-2),
  soft monitoring manual/headphones-only with the −1 dBFS clamp (FR-CAP-19/26/27), per-track output
  routing `later`, no punch-in/out or loop-record (NG14), a merged > 4 GiB take has no RF64 writer
  (FR-CAP-7 «partial»), best-effort mix reproducibility (NG10), WAV-only delivery / no bundling / no
  embedded model (NG11, NFR-L-5, NG12), no plugin-parameter automation (FR-AUT-8).
- **Added [§4.10 Mixer, metering and mastering accuracy](#410-mixer-metering-and-mastering-accuracy-nfr-mx-nfr-mst--planned)**
  (**planned**, nothing measured): **NFR-MX-1…3** — 18 strips + master at 48 kHz for 10 min without
  an xrun and frame p95 ≤ 16.7 ms, allocation-free 20–30 Hz metering, state round-trip within
  ±0.1 dB; **NFR-MST-1…2** — integrated LUFS within ±0.2 LU of `ffmpeg ebur128` and TP within
  ±0.3 dB at 44.1/48 kHz, target within ±0.3 LU with TP ≤ ceiling, and two renders of the same
  settings within ±0.3 LU (±0.3 dB TP) — no bit-exactness.
- **Amended NG9**: the master limiter is a **library** component (`juce::dsp::Limiter` / engine), not
  project DSP — the exception is spelled out so «no bespoke DSP» stays true (FR-LIM-2). Recorded in
  §12.1 as an engineering clarification, not a new owner decision.
- **Updated for consistency:** §1.4 (NG9), §4.1 (pointer to §4.10), §6.2 screen inventory (mixer,
  export dialog, master bus panel, marker/region bar, new automation lane), §9 Epic 9 stage table
  (R4/R5/R6 scope + requirement IDs) and status notes, §11 glossary (automation mode, fader taper,
  gain reduction, reference A/B), §12.1 (derived vs settled), new **§10.15** risk (limiter/A-B false
  confidence).
- **Requirement count:** the existing IDs are untouched (FR-CAP-1…27 / FR-CM-1…7 / FR-MM-1…16,
  NFR-CAP/NFR-MM unchanged); **new families: FR-MX-1…8, FR-MET-1…5, FR-LIM-1…6, FR-AUT-1…8,
  FR-MST-1…7, FR-AB-1…5** and **NFR-MX-1…3, NFR-MST-1…2** — the new stages implement existing
  FR-MM targets, they start no requirement of their own. **No existing requirement was renumbered.**
- **No code, dependency or licensing change** (`juce::dsp` and `te::LoudnessMeter` are already pinned;
  `NOTICE` / `DEPENDENCIES.md` untouched). Bumped document version to **1.11.0**.

### [1.10.0] — 2026-12-08 — Epic 9: R2-A (native recorder) and R2b (overdub) delivered

- **§3.10 §3.9 §4.8 §4.9 §9 statuses updated to the delivered state**: stage **R1** (import)
  delivered & accepted on the real session (2026-12-06); stage **R2-A** (native concert recorder)
  delivered on `feat/mix-mastering` (2026-12-06 … 2026-12-08); the owner's **R2b** overdub stage
  delivered (2026-12-08); **R3 in progress**, R4–R7 open; the **soak gate (D31) is not passed**, so
  live concerts stay on `cm-record`.
- **FR-CAP-1…22 phase columns** rewritten from `planned` to `delivered` / `partial` / `open` with
  the concrete remainder named per requirement (`logs/` not created, no CI schema check, no
  case-insensitive collision detection, no journal replay on open, no `xrun` UI counter, no
  `cm-record verify|repair` wrapper, no JSON preset import, 32 channels unmeasured).
- **FR-CAP-19 revised** (was «monitoring is mandatory»): monitoring is a **manual, headphones-only**
  choice, never auto-enabled, refused while an input trim is above 0 dB, warned when input = output.
- **Added §3.10.8 with FR-CAP-23…27** (R2/R2b delivered behaviour): input meters are always live and
  monitor-independent; Monitor never interrupts a take; digital input trim **−24…+6 dB** before the
  record tap with a `CLIP` indicator; monitoring is never auto-enabled and loop guards are mandatory;
  the studio output is hard-limited at **−1 dBFS**. No existing requirement was renumbered.
- **New §3.10.7 boundary**: per-track output routing to arbitrary XR18 output pairs is out of scope
  (`later`).
- **Requirements count:** FR-CAP-1…27 (was 1…22), NFR unchanged.
- **R3 progress recorded**: the arrangement window is a persisted user view (zoom at the pointer or
  the playhead, pan, explicit Fit, follow that pans only at the edge) and is no longer re-fitted when
  a session grows — `src/ui/TimelineViewState.h` (`d91b3b2`); `--bench-project` reports
  `openMs`/`firstSoundMs`/`spanStableWhileGrowing`/`scrollFps`/`zoomOpsPerSec`. No SLA number is
  accepted: the 18-channel 56-minute fixture is not generated ([`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.3).
- **No code, dependency or licensing change.** Bumped document version to **1.10.0**.

### [1.9.1] — 2026-12-06 — R1 accepted on the real session (documentation only)

- Recorded the R1 acceptance evidence (real session `lissa-day-041226`, 4 channels × 55:45, macOS
  2026-12-06) and the known limitations of the import stage in
  [`EPIC9_GAPS.md`](EPIC9_GAPS.md); no requirement changed.

### [1.9.0] — 2026 — Epic 9 extended: concert **recording** moves into the studio (not implemented)

- **Added [§3.10 Concert recording — native recorder](#310-concert-recording--native-recorder-r2-a-delivered-soak-gate-open)**
  with **FR-CAP-1…22**: cm-compatible session layout (`record.json` v3 + `journal.jsonl` +
  `audiofiles/NN_<role>.wav`), schema validity checked in CI, own **writer thread** independent of
  the player and waveforms, RT-safe capture, **RF64 via JUCE's WAV writer** (no own muxer; threshold
  ≈ 8.28 h per channel at 24-bit/48 kHz), `WavRepair` RF64 gap, preallocation / disk guard /
  fsync cadence / channel-length equality, journal-driven runtime recovery, delegated
  `cm-record verify|repair`, 18–32 channels with per-channel meters/arming, cm-compatible channel
  presets, mandatory monitoring, device-loss auto-stop, one-device/one-clock preflight.
- **Added [§4.9 Recording soak parity & gate](#49-recording-soak-parity--gate)** — **NFR-CAP-1…5**:
  2 h × 18 ch and 3 h × 32 ch soaks at 48 kHz/24-bit with 0 xruns / 0 lost frames and
  `cm-record verify`/`repair` green, ≤ 2 s flush window, and `kill -9` runtime recovery. The RF64
  path is explicitly **not** covered by these runs (needs a ≥ 9 h drill).
- **Added [§5.10](#510-concert-capture-path-delivered-epic-9-r2-a)** — the capture architecture
  (audio → rings → writer thread; JUCE container; cm session directory; external verification).
- **New non-goals NG13–NG15** (no supervision of an external recorder, no overdub/punch-in for
  concert capture in this release, no in-app verify/repair) and **goal G11** (concert capture in the
  studio). New risks **§10.13** (recorder less proven than `cm-record`) and **§10.14** (two writers
  of one session format). New decisions **D29–D31**; glossary additions (bext, `cm-record`, dropped
  frame, journal, preset, RF64, soak, switch gate, writer thread).
- **Restructured [Epic 9](#epic-9--concert-pipeline-record-mix-master-r1--r2-a-delivered-r3-in-progress)** into the agreed
  seven-stage pipeline — **R1 import → R2 record → R3 performance & zoom → R4 mixer → R5 automation
  → R6 mastering + A/B → R7 mentor** — with the recorder's independent switch gate and the unchanged
  cut rule (mastering + A/B first, then the mentor).
- **Added [`docs/RECORDING_SOAK.md`](RECORDING_SOAK.md)** — the two soak protocols, the metrics to
  capture, the `kill -9` drill and the sign-off table for the gate.
- **Fact correction recorded:** JUCE **does** write RF64 (`WavAudioFormatWriter`, automatic switch at
  4 GiB with a `JUNK`/`ds64` placeholder), so an own RF64 writer is **not** required — the earlier
  assumption is withdrawn; the studio's own work is the session/journal/durability layer, and
  `src/studio/WavRepair.cpp` must stop reporting unchecked RF64 files as `consistent`.
- **No code, dependency or licensing change.** Bumped document version to **1.9.0**.

### [1.8.0] — 2026 — Epic 9 defined: the studio becomes the mixing & mastering host (not implemented)

- **Added [§3.9 Mixing & Mastering](#39-mixing--mastering-the-studio-as-the-mixmaster-host)** with a
  new requirement family: **FR-CM-1…7** (read-only **concert-master** `record.json` v3 import,
  markers → markers/named regions, `<cm-project>/studio/` persistence, linked `*_l`/`*_r` mono pairs)
  and **FR-MM-1…16** (single mix/master host, **no bespoke DSP**, best-effort "mix as data", region =
  scope, mono/stereo/linked-pair track model, fader+pan automation, stereo meters, master plugin
  chain, EBU R128 meter, LUFS/true-peak mastering render, reference A/B, selected-track export with
  progress/cancel, WAV-only delivery, curated free plugin set, out-of-app mentor, horizontal zoom).
- **Added [§4.8 Mixing & mastering responsiveness](#48-mixing--mastering-responsiveness-sla)** —
  **NFR-MM-1…5** measured on a **synthetic 18-channel, 56-minute load project** at 48 kHz (the real
  session `lissa-day-041226` is **4 channels × 55:45**): open to playable ≤ 10 s, first audio ≤ 2 s,
  60 fps zoom/scroll, non-blocking peak scan with progress, and A/B within ±0.3 LU of the `cm`
  reference (−13.6 LUFS / −1.9 dBTP).
- **Added [§5.9](#59-concert-master-session-import-delivered-epic-9-r1)** — the file-based, read-only
  import path (verified against the `cm` project layout: `raw/recording.json`,
  `raw/tracks/<NN>_<role>.wav`, `session.json`).
- **New non-goals NG9–NG12:** no bespoke DSP, no bit-exact mix reproducibility, no MP3/ID3/distribution
  in-app, no embedded mentor/model. **New goals G9/G10** (single mix/master host; session continuity
  from the recorders). New risks **§10.11** (non-reproducible mixes) and **§10.12** (plugin
  availability/licensing). New decisions **D26–D28**; new glossary terms (concert-master, region,
  linked pair, LUFS, true peak, sidecar, EBU R128).
- **Added [Epic 9](#epic-9--concert-pipeline-record-mix-master-r1--r2-a-delivered-r3-in-progress)** to §9 as **defined, not
  started**, with **one release / staged acceptance** (M1 import → M2 mix → M3 automation & plugins → M4 mastering →
  M5 delivery) and the agreed cut rule: **mastering + A/B are cut first** on slippage. §9 heading and
  the dependency graph now extend to **Epics 0–9**.
- **Added [`docs/adr/`](adr/README.md)** — ADR **0001** (mixing & mastering in the studio; giving up
  strict determinism for plugin-based processing) and **0002** (the concert-master session import
  contract).
- **No code, dependency or licensing change.** Bumped document version to **1.8.0**.

### [1.7.0] — 2026 — Epic 8 defined: Arrangement UX (owner-agreed phase plan; not implemented)

- **Added Epic 8 — «Arrangement UX» to §9** as a **defined, not started** epic with a **mandatory
  phase order** (1a → 1b → 2 → 3 → 4 → 5) and the owner-agreed scope: left collapsible sidebar
  (Device / Channels / Status) + manual mixer collapse (auto-hide retained as fallback), minimum
  56 px lane height + vertical scroll + global lane-height preset (56 / 72 / 96), in-lane
  arm/mute/solo + input selector + mini meter; waveform drawing (live take via the engine's
  `RecordingThumbnailManager`, clips via `te::SmartThumbnail`) replacing the solid accent fill;
  status-bar latency + xrun + CPU% and active-channel L/R-paired input meters; timeline
  pixels-per-second zoom (4–400 px/s) with page auto-scroll only while playing and seconds-snap
  (off by default; 0.1 / 0.25 / 1 s); loop-record then punch-in/out (pre-roll = existing count-in).
  Related FRs: FR-ED-7 (Epic 4 snap/grid `[target]`), FR-REC-7 (Epic 2/4 punch + loop-record
  `[target]`), FR-REC-4, FR-MIX-3, FR-MON-2 / NFR-P-3, NFR-P-4, NFR-P-6.
- **Recorded the Epic 8 delivery/verification rules** as epic decisions: no per-phase tags (push to
  `main` after each phase); release **`v0.1.4-alpha`** at the end, which also verifies live that
  `release.needs: [build, asan]`; build + `ctest` on the remote Linux machine (GUI on its `X0`);
  a CI `.dmg` artifact per phase for the owner's macOS check; new unit tests **only for pure math**
  (scroll offset, zoom mapping, lane geometry); **no macOS build** and the known integration-suite
  flake ([`docs/EPIC7_GAPS.md`](EPIC7_GAPS.md)).
- **Added [`docs/EPIC8_GAPS.md`](EPIC8_GAPS.md)** — a per-phase gaps file in the
  `EPIC7_GAPS.md` format, with the integration points / `file:line` implementation notes, S/M/L
  estimates, links to the companion **`docs/EPIC8_UX_SPEC.md`** plan, and an
  **«Open questions / verify live»** list.
- **No code, dependency, or licensing change.** §9 roadmap heading and the dependency graph now
  extend to **Epics 0–8**. Bumped document version to **1.7.0**.

### [1.6.0] — 2026 — Epic 5 implemented: MIDI recording/editing, piano-roll editor, virtual-instrument hosting

- **Epic 5 (§9) marked as delivered** (real-controller / real-instrument verification and a richer
  piano-roll UX are deferred as explicit open items; see [`docs/EPIC5_GAPS.md`](EPIC5_GAPS.md)):
  - MIDI input + routing — enumerate/select/enable a MIDI input device and route it to the armed
    MIDI track (persisted on the Edit state) — FR-MIDI-1/FR-MIDI-4;
  - MIDI recording — arm a MIDI track and Record; the engine captures the incoming messages into a
    MIDI clip — FR-MIDI-1;
  - piano-roll MIDI editor — add / move / resize / delete notes on a beat×pitch grid, each one an
    undoable `UndoManager` transaction — FR-MIDI-2;
  - virtual instrument hosting — a dedicated instrument slot on a MIDI track, separate from the
    effect insert chain (VST3 default, LV2 on by default with opt-out, AU on macOS only); the built-in `4osc`/`sampler`
    act as deterministic stand-ins for headless tests — FR-MIDI-3;
  - MIDI + audio coexist in one `Edit` and export together — FR-EXP-1.
- **Added [`docs/EPIC5_GAPS.md`](EPIC5_GAPS.md)** for the still-open Epic 5 items (real MIDI
  controller / real VST3-instrument manual verification, basic piano-roll UX, asynchronous MIDI
  device list).
- **No new dependencies:** MIDI I/O and instrument hosting use the already-pinned JUCE / Tracktion
  Engine, so `NOTICE` / `DEPENDENCIES.md` are unchanged.
- Bumped document version to **1.6.0**.

### [1.5.0] — 2026 — Epic 4 implemented: arrangement editing, fades, comping, undo/redo, time-stretch

- **Epic 4 (§9) marked as delivered** (snap/grid/markers/tempo and automation deferred as
  `[target]`; see [`docs/EPIC4_GAPS.md`](EPIC4_GAPS.md)):
  - arrangement editing — move / trim / split / duplicate / loop / delete / mute clips on the
    timeline, with an interactive arrangement view (clip rectangles, drag to move, edge drags to
    trim, top-corner fade handles) — FR-ED-1/FR-ED-2;
  - fades and equal-power crossfades between adjacent clips — FR-ED-3;
  - non-destructive comping from multiple stacked takes onto a new track — FR-ED-4;
  - undo/redo across edit operations (one `UndoManager` transaction per edit) — FR-ED-6;
  - time-stretch / pitch-shift — FR-ED-5.
- **Resolved OQ-2** (time-stretch library): **Signalsmith Stretch (MIT)** selected over SoundTouch
  (LGPL-2.1), pinned as a git submodule at tag **1.1.0** (self-contained; later revisions use
  FetchContent for `signalsmith-linear`, avoided here). Updated §7.7, §10.8, §10.9.2, and the
  dependency inventory in `NOTICE` / `DEPENDENCIES.md` / `LICENSES/`.
- Added [`docs/EPIC4_GAPS.md`](EPIC4_GAPS.md) for the still-open Epic 4 items (snap/grid/markers/
  tempo, automation, engine-`CompManager` take lanes, limited time-stretch UI, fade-curve choice).
- Bumped document version to **1.5.0**.

### [1.4.0] — 2026 — Epic 3 implemented: plugin hosting, routing, software cue mixes, stems, region export, presets

- **Epic 3 (§9) marked as delivered.** Recorded as implemented: plugin hosting (VST3 default, LV2
  on by default with opt-out, AU on macOS only — **FR-MIX-4**; the task shorthand “FR-PLG-1/2/3” maps to these FR-MIX
  IDs), out-of-process plugin scanning (FR-MIX-7), flexible routing with per-track output assignment,
  submix folders, and aux sends (FR-MIX-2), and plugin preset management (FR-MIX-6).
- **Software cue mixes delivered (FR-MON-3/FR-MON-4 [hard])**, closing the Epic 2 hard gap: aux-return
  bus per cue routed to an independent hardware output pair, with per-source post-fader sends. The
  Epic 2 status note and acceptance criteria were updated accordingly.
- **Export:** per-track + master **stems** (FR-EXP-3) and **region export** (FR-EXP-2) recorded as
  delivered (offline render).
- **Added [`docs/EPIC3_GAPS.md`](EPIC3_GAPS.md)** for the still-open Epic 3 items (basic cue-mix UI,
  on-hardware multi-output verification, real crashing-plugin scan test, basic preset management,
  transient region selection); marked the software cue-mix gap **CLOSED in Epic 3** in
  [`docs/EPIC2_GAPS.md`](EPIC2_GAPS.md).
- **Licensing:** recorded the bundled **VST3 SDK as MIT** (Steinberg; in JUCE's pinned tree) and the
  bundled **LV2 SDK as permissive (ISC)** — added `LICENSES/VST3-SDK.txt` and
  `LICENSES/LV2-SDK.txt`; corrected `NOTICE` / `DEPENDENCIES.md`.
- Bumped document version to **1.4.0**.

### [1.3.0] — 2026 — Epic 2 progress recorded; FR-MIX-1 master-solo qualified

- **Epic 2 (§9) marked as substantially delivered but not complete.** Marked as implemented the
  device-agnostic per-track input mapping (FR-REC-3), multitrack + overdub (FR-REC-1/7-partial),
  the basic mixer (FR-MIX-1/3), and count-in/metronome (FR-REC-10); annotated acceptance criteria.
- **Software cue mixes (FR-MON-3/FR-MON-4 [hard]) recorded as an explicit open gap**, deferred to
  the Epic 3 routing foundation (FR-MIX-2 sends); Epic 2 is **not** marked fully complete. Points to
  [`docs/EPIC2_GAPS.md`](EPIC2_GAPS.md).
- **Amended FR-MIX-1 (§3.3):** fader/pan/mute per track **and master**; **solo per track** —
  **master solo is N/A** (a master bus has no sibling to isolate against). Added a rationale note.
- Bumped document version to **1.3.0**.

### [1.2.1] — 2026 — Clarified hardware: Fifine Ampli1 as Epic 1 test device

- **Recorded the Fifine Ampli1** (= Fifine SC1) as the **Epic 1 test device** (2-in/2-out, UAC1
  class-compliant, 16-bit/48 kHz, 1 mic + 1 instrument input, hardware direct monitor, no
  loopback/ASIO). Added §2.5 "Hardware notes"; updated §2.3 S1, §3.8, and the Epic 1 goal/acceptance;
  added a glossary entry.
- **Caveat:** the Ampli1 is a **16-bit/48 kHz source** — it validates the pipeline but **not 24-bit
  capture** (WAV **export** stays 24-bit, engine-converted) and cannot provide **≥4 simultaneous
  tracks** (Epic 2 still needs a true multichannel interface, D21).
- Documented the **Epic 1 test workflow**: DAW "minus" → main out/headphones; **condenser mic → XLR +
  48 V phantom** → recorded voice take.

### [1.2.0] — 2026 — Epic 0 executed: engine wired, OQ-3 resolved

- **Resolved OQ-3** (JUCE ↔ Tracktion compatibility): JUCE **9.0.3** + Tracktion Engine **3.5.0**
  verified compatible by building on macOS arm64 + Ubuntu 24.04; documented fallback JUCE
  **8.0.13**. Updated §10.3 status and the OQ-3 entry in §10.9.2.
- Recorded Epic 0 dependency pins: JUCE pinned to release tag **9.0.3** (not the `develop` branch),
  Tracktion Engine pinned to exact `develop` commit **2d2d452f**; submodules initialised
  **non-recursively** (Tracktion's nested `modules/juce` SSH submodule is unused). Updated §5.8,
  §8.1, and the Epic 0 deliverables.

### [1.1.0] — 2026 — Resolved OQ-1/4/5/6/8 per owner

- **Resolved OQ-1** (reference hardware → D21): Apple Silicon Mac 16 GB RAM + Ubuntu x86_64 16 GB
  RAM, 4-in class-compliant USB interface. Updated NFR-P note, Epic 7 acceptance criteria, §10.9.1.
- **Resolved OQ-4** (Linux packaging → D22): ship AppImage + deb; apt repo + Flatpak deferred.
  Updated §8.3, §8.4, Epic 6 deliverables.
- **Decided OQ-5** (Windows → D25): not a v1 target; possible after v1. Updated NFR-OS-3.
- **Resolved OQ-6** (plugin isolation → D23): out-of-process scanning only; hosting in-process.
  Updated NFR-REL-4, §5.5, §10.6, Epic 7 deliverables/acceptance.
- **Resolved OQ-8** (VST2 → D24): do not ship VST2 support. Updated NG4, FR-MIX-5, §5.1, §5.2,
  §5.5, §12 D11.
- **OQ-7** (code-signing/notarization) remains deferred — revisit after MVP/user growth.
- **OQ-2/3/9** remain open technical items for agents in Epic 4/0/1 respectively.
- Restructured §10.9 into §10.9.1 resolved / §10.9.2 open / §10.9.3 deferred; added D21–D25 to the
  decisions baseline; bumped document version to 1.1.0.

### [1.0.0] — 2026 — Initial specification

- Initial authoring of the `raw-radio-studio` technical/product specification.
- Documented settled baseline decisions (D1–D20), non-goals (NG1–NG8), architecture, licensing,
  build/CI/release plan, Epics 0–7 with acceptance criteria, risks, and open questions.
- Status: **living document**; changes via PR.

---

*End of specification.*
