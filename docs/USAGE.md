# Using raw-radio-studio

A short, task-oriented guide to the features that exist today. It uses the
**actual UI names** shown in the app (button labels, panel titles, tooltips).

All actions below are on the main window unless a panel is named. Sessions are
Tracktion Engine projects saved as `.tracktionedit` files; the default location
is the app's `Projects/` folder (see [Where things live](#where-things-live)).

> **Status: pre-alpha (v0.1.8). Epics 0–5 are delivered.** Menus and labels can
> shift. This guide tracks the current build.

Russian translation: [`USAGE_RU.md`](USAGE_RU.md) (the English guide above is
authoritative if they diverge).

---

## 1. Open, save, and recall a project

The session buttons are the first group in the action row (icon-only, hover for
the tooltip):

| Button | Icon | Action |
| --- | --- | --- |
| **New** | `file-plus` | New session (Save/Discard/Cancel prompt if the current one has unsaved changes). |
| **Open** | `folder-open` | Open a `.tracktionedit` session. |
| **Save** | `floppy-disk` | Save in place. |
| **Save As** | `floppy-disk-back` | Save to a new `.tracktionedit` file. |
| **Close** | `x` | Close the session (same unsaved-changes prompt). |

Sessions autosave periodically (interval in **Settings**); if the previous run
was interrupted, a **Session recovery** dialog offers **Restore** or **Discard**.
Recorded takes live in a `Recordings/` folder next to the session file.

---

## 2. Plugins

VST3 is always available; **LV2** is on by default (opt out at build time with
`-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF`); **AU** on macOS only. VST2 is never shipped.

1. Click **Plugins** in the action row (`waveform` icon) to open the **Plugins**
   panel.
2. In the panel, choose the destination track in the track list at the top,
   then press **Scan** to scan plugin folders (scanning runs out of process, so a
   crashing plugin cannot take the app down). Use **Refresh** to re-read the list
   from the known plugins.
3. Type in the search field (**Search plugins (name, maker, format)**) to filter
   the **Available plugins** list. Select a plugin row.
4. Press **Insert** (or double-click the row) to insert it on the selected track.
   The plugin is part of the Edit and is saved with the project.
5. Select the plugin in the **Track plugin** drop-down and press **Open** to show
   its editor window. **Remove** deletes it from the track.
6. **Save** / **Save As** the project to keep the inserted plugin and its state.

Tooltips on every button describe the action; the status line at the bottom of
the list shows scan progress and the number of known plugins.

---

## 3. Presets (user presets for a hosted plugin)

The **Presets** section is in the lower half of the **Plugins** panel:

- **Preset** + drop-down + **Load preset** — pick a saved preset and load it into
  the selected track plugin.
- **New** + name field + **Save preset** — type a name and save the plugin's
  current state.

Steps to save: open the **Plugins** panel, insert/select the track plugin, type a
name in the **New** field, press **Save preset**. The name must be non-empty and
must not contain path separators.

Steps to load: select a name in the **Preset** drop-down, press **Load preset**.

**Where files live.** Each hosted plugin gets its own folder, and each preset is
one file:

```
<app data>/raw-radio-studio/Presets/<plugin-key>/<preset-name>.rrspreset
```

On macOS `<app data>` is `~/Library/Application Support`; on Linux it is
`~/.config`. The `<plugin-key>` is a filesystem-safe key derived from the
plugin's name/format/identifier. Presets are raw plugin state, so they are only
meaningful for the same plugin.

---

## 4. Outputs

Click **Outputs** in the action row (`headphones` icon) to open the
**Outputs, Submixes & Cues** panel. In builds made before the R4b UI package the same
button is labelled **Routing** and the panel heading reads **Routing & Cue Mixes**; when
that package lands, the name **Routing** belongs to the new routing-matrix tab (no build
has it yet). Pick the track in the track drop-down at the top;
its controls update to match.

### Assign a track's output to a device

Use the output drop-down on the track row (tooltip **Hardware output pair this
track plays to**). It lists **Default output** plus each available hardware
output pair. Choosing a device routes that track to it; **Default output**
returns it to the main out. The **Send** toggle/slider on this row is the
selected track's send into the selected cue (see §5).

### Submix / folder track (bus or group)

The **Submix folder** section:

1. Press **New bus** to create a submix folder (named by the app).
2. Select the track and the bus, then press **Assign** to move the track into the
   submix. Its audio now flows through the bus to the master.
3. Press **Unassign** to take the track back out to the top level.

### Aux send / return

Aux send/return is implemented as a **software cue mix** (see §5): **Add cue**
creates an aux-return bus, and each track's **Send** feeds it. The return track
appears in the outputs track list marked **`(cue)`** and has its own output
drop-down so it can be routed to a separate hardware pair.

---

## 5. Cue mixes

A cue mix is a separate monitor mix for a performer (FR-MON-3/4), built as an
aux send/return.

1. Click **Outputs** (in builds before the R4b UI package the button is labelled **Routing**).
2. In the cue section press **Add cue** to create a cue. This adds an aux-return
   track that is fed by per-track sends and, when a spare output pair exists,
   routes the return to the next free hardware output (otherwise it falls back to
   the main output — the status line reports the counts).
3. Select a track, enable the **Send** toggle, and set the **Send** slider (dB).
   That track is now audible in the cue.
4. Use the cue's output drop-down (tooltip **Hardware output pair the cue is sent
   to**) to send the cue to a specific hardware pair.
5. **Remove cue** deletes the cue and its return.

> **Current limitation.** The UI sets **one send at a time** (the selected track
> into the selected cue). To give a performer a genuinely separate physical mix
> you need an audio interface with **multiple output pairs**; on a single stereo
> output the cue falls back to the main out and cannot be separated. Set the
> send levels for each track in turn.

---

## 6. Stems export

**Export stems** is in the action row (text label next to the `download-simple`
icon; tooltip **Export stems: one 24-bit WAV per track plus the master mix…**).

1. Press **Export stems**.
2. Choose a destination folder in the file chooser.
3. The app renders, into that folder:
   - one **`<Track name>.wav`** per track that has clips (the track's own output,
     pre-master), and
   - one **`<Session name> master.wav`** (the full mix through the master chain).

All files are **24-bit** at the session sample rate (the open device's rate, or
the 48 kHz default when no device is open). Rendering runs offline/faster than
real time; the app returns to normal playback and monitoring when it finishes.

**Selected tracks (`--tracks`)** — the CLI `--tracks 1,2,7` (1-based) works for stems and
multitrack and also for **`--export-session`** and **`--export-regions`**: only the selected
tracks are rendered (and every cue-return track, so a send from a selected track still reaches
its return). The report then carries `selection: { kind: "tracks", trackNumbers: [...] }`. A
stale/out-of-range list fails before any file or folder is created (`The selected tracks do not
exist in this session.`). Mastering flags `--normalise-lufs`, `--true-peak` and `--plain-render`
require `--export-session` or `--export-regions` — without one the CLI exits with code 2 and
`error: <flags> need --export-session or --export-regions`.

---

## 7. Region export

1. **Shift-drag on the timeline ruler** at the top of the arrangement to select a
   region. The readout under the ruler shows the start/end and length, and the
   region is shaded across the lanes.
2. Press **Export region** in the action row (`download-simple` icon; tooltip
   **Export the selected region to 24-bit WAV (Shift-drag on the ruler to
   select)**).
3. Choose the destination file. The exported WAV contains exactly the selected
   span, 24-bit at the session rate.
4. Press **Clear region** to drop the selection.

For a whole-session export, press **Export WAV** instead (no selection needed).

**MP3 companion:** next to the WAV (and `report.json`) an MP3 320 kbps CBR is written by default
(`<name>.mp3`); turn it off in `Export settings...` or with `--no-mp3` (§21). Its progress stage
is **Encoding MP3...**.

**Progress and Cancel:** a single session export and a region export show a modal progress dialog
(stages **Rendering WAV...** → **Measuring loudness and true peak...** → **Encoding MP3...**) with a **Cancel** button;
cancelling removes the temporary files, leaves the old file/report untouched and stops a region
batch. A cancel that arrives after the files were already written finishes as success; a real
failure is reported as an error, not as a cancel. File and report region/scene labels are
normalised to **NFC** (Cyrillic names survive macOS/Linux); a region render's duration matches
the region to ±1 ms.

---

## 8. Edit clips (Epic 4)

Clips are drawn on each track lane as rectangles. Click a clip to select it
(accent outline); the edit row under the transport enables the clip actions.
Every button in that row is **icon-only** (matching the action and transport
rows) — hover one to read its tooltip, which names the action and its shortcut.

- **Move:** drag a selected clip's body left/right along the timeline.
- **Trim:** drag a clip's left or right edge (within ~1/4 of the clip width).
- **Fade in/out:** drag the small top-left / top-right corner of a clip
  horizontally; the ramp is shaded on the clip.
- **Snapping:** while moving or trimming, the dragged edge is pulled onto nearby
  clip boundaries, zero and the playhead when it comes within ~6 px; a yellow line marks the
  boundary it will land on. The **snap chip** in the ruler (`Snap off / 0.1 / 0.25 / 1`) adds an
  optional **seconds grid** — **off by default** (the old whole-second snap is gone unless you
  enable the 1 s grid explicitly); move/trim follow the grid, split snaps to the grid only. An
  edge within the threshold wins over the grid (tie → edge). **Hold `Alt`** during the drag or
  split to bypass all snapping and place the edge freely; the grid hairlines are hidden while
  Alt-dragging.
- **Delete a clip vs. a track:** **Delete** (trash icon, `Delete` key) removes
  only the selected clip. The same trash glyph is used by **Remove track**, which
  removes the whole track (with all of its clips): it removes the selected clip's
  track, or the last track when nothing is selected — use it to remove an
  imported backing track ("minus"). The tooltips disambiguate the two.
- **Split:** put the playhead inside the selected clip and press **Split**
  (scissors icon, or `S`).
- **Delete / Duplicate / Loop:** **Delete** (trash, `Delete`), **Duplicate**
  (copy icon, `D`), **Loop** (repeat icon, `L`, toggles ×2 for sources with loop
  metadata, otherwise repeats the clip on the timeline).
- **Crossfade:** press **Crossfade** (left-right arrows icon, `F`) — the clip is
  extended over the next clip on its track and complementary equal-power
  (convex) fades are applied across the overlap.
- **Time-stretch:** Shift-drag a region on the ruler, select a clip, then press
  **Stretch** (horizontal-arrows icon): the clip is time-stretched (with the free
  Signalsmith Stretch library) to the region's length and replaced by a clip
  referencing the new 24-bit WAV under `Processed/` (the original file is kept).
- **Comping:** takes are stacked as overlapping clips on one track; assembling
  a master take from them is exposed through `Session::compTakes` (an API/headless
  feature for now — see `docs/EPIC4_GAPS.md`; the interactive take-lane UI is a
  follow-up).
- **Undo/redo:** **Undo** (counter-clockwise arrow icon) / **Redo** (clockwise
  arrow icon) buttons, or `Cmd/Ctrl+Z` and `Cmd/Ctrl+Shift+Z`. Every edit
  (including a whole drag) is one undo step.

A drag only previews while you move; the edit is committed when you release the
mouse, so a single drag is a single undo step.

---

## 9. MIDI & virtual instruments (Epic 5)

MIDI lives on its own kind of track and does not affect audio tracks.

**Add a MIDI/instrument track.** Press **MIDI track** (waveform icon, next to
**Add track**). It has no audio input; instead it hosts an instrument and records
MIDI.

**Host an instrument.** Open **Plugins**, set the **Effects / Instruments**
selector to **Instruments**, pick a synth/sampler and press **Insert**. The
instrument goes into the track's *instrument slot* (before any effects). If no
VST3/LV2/AU instrument is installed, the build's built-in synth is available to
the headless self-test but not listed in the browser.

**Select a MIDI input.** Pick your controller in the **MIDI in** combo in the
transport row (hot-plugged devices appear within a moment). The choice is saved
with the project. To list what the system exposes, run the app with
`--list-devices`: it prints the audio backends plus a **MIDI inputs** / **MIDI
outputs** section (the same source the **MIDI in** combo reads).

**Record MIDI.** Click the MIDI track's lane to arm it (or select the lane and
press **Arm**), press **Record**, and play. A MIDI clip is created on the track
as you record; press **Stop** to finish.

**Edit with the piano roll.** Select a MIDI clip (click it on the lane) and press
**Piano roll** (metronome icon). In the editor:

- **Click** empty grid: add a note (snapped to a 1/16 grid).
- **Drag** a note's body: move it in pitch and time.
- **Drag** a note's right edge: change its length.
- **Delete / Backspace**: remove the selected note.
- **Up / Down**: nudge the selected note by a semitone (hold `Shift` for an
  octave).

Playback goes through the track's instrument, so you hear edits as the transport
plays. The visible range is four octaves, C1..B4 (MIDI notes 36–83).

> A real MIDI controller and a third-party VST3 synth have not been exercised on
> the development machine; the audio path is identical to the synthetic tests.
> See [`EPIC5_GAPS.md`](EPIC5_GAPS.md).

---

## 10. Record a concert in the studio (R2-A, delivered)

> **Status: recording is implemented (Epic 9, stage R2-A, 2026-12-06 … 2026-12-08).** The studio
> writes a `cm`-compatible directory — `record.json` v3, `journal.jsonl`,
> `audiofiles/NN_<role>.wav` (mono, 48 kHz/24-bit) — with preallocation + disk guard, device-loss
> auto-stop, equal channel lengths and per-channel meters. **The soak gate is not passed**, so live
> concerts are still recorded with `cm-record` and the studio records **training** sessions. What is
> still missing (recovery from the journal, a `cm-record verify|repair` wrapper, an `xrun` counter in
> the UI) is listed in [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §4.2/§5.1 and `docs/STUDIO_SPEC.md` §3.10.

1. **Toolbar.** The waveform icon opens the menu **"Record a concert session…"**. Pick a
   **destination folder** first (e.g. `~/concerts`), then the record dialog opens.
2. **"Record a concert session" dialog.**
   - **Concert** (required), **Slug** (folder name; empty = derived from the concert name);
   - **Duration** — limit in minutes; empty = no limit;
   - **Preset** — `Custom roles`, `band-18`, `band-8`, `board-2` (roles and names; input *N* →
     channel *N*);
   - **input rows** — enable checkbox, editable **role** (drives the file name `NN_<role>.wav`) and a
     **pair** checkbox (a stereo pair is edited/monitored together, still two mono files);
   - **All / None / Invert**, a summary and the live space line (`Free / required / head-room`).
   **Record** stays disabled while the setup is invalid or the disk cannot hold the session. The last
   setup is remembered for next time.
> **Retake of a finalized concert take (FR-CAP-29 — delivered merge `061a89e`, gate 2 on
> `be13c87` 12/12; in the installed build `f52f156` — binary `51fd6e04…` / dmg `3335bcd6…`,
> 2026-12-20, installed — awaiting owner acceptance):** in a concert
> session that already has a **finalized** take, pressing transport **Record** (or the **`R`**
> hotkey) asks for confirmation: `Start recording again?` with `Old clips will be overwritten.`
> and `OK` / `Cancel`. **Cancel** changes nothing. **OK** first runs every preflight (active
> device with its channels, the plan from the stored request, free disk space, write access to
> the folder) — a refusal leaves the old take **untouched**. When the checks pass the session is
> rebuilt **in the same folder**: the old clips and the take's own files (`record.json`,
> `journal.jsonl`, the planned `audiofiles/NN_<role>.wav`, `audiofiles/.take/`) are replaced,
> **foreign files in the folder are kept**; a new Edit with no clips, cursor at 0, tracks/roles/
> arming rebuilt — and recording starts. A prepared-but-never-started (`Open`) session records
> without the dialog; ordinary studio sessions are unaffected (Record creates new takes from the
> cursor). Deleting clips manually does not trigger a retake.

3. **Recording.** After confirmation the studio waits for the device to settle (a graph rebuild
   mid-take discards the recording), then rolls and creates `<destination>/<slug>/`.
4. **Meters.** The meter panel shows per-channel peak/clip for every recording channel, and it is
   live independently of the monitoring mode.
5. **Stop.** Every channel is finalised, lengths are trimmed to the shortest channel (never padded),
   `files[]` gets frames/bytes/sha256 and the `stop` event is written.
6. **Verify with the external CLI:** `cm-record verify <session>`, deep repair via
   `cm-record repair`. The studio does not duplicate them (there is no in-app wrapper yet).

> **No custom RF64 writer is needed:** JUCE switches a file to RF64 past 4 GiB itself (≈ 8.28 h per
> channel at 24-bit/48 kHz), and `WavRepair` now checks the `ds64` header instead of reporting RF64
> `consistent` unexamined. Limitation: when a take had to be restarted after an engine rebuild, the
> segments are assembled into a plain WAV — an assembled take above 4 GiB is out of contract.

> **Device-loss auto-stop.** If the interface disappears (unplug, driver drop), recording stops, the
> session is finalised `degraded` / `device-lost` and the journal gets `device.lost`. There is no
> auto-resume; the warning appears in the status line.

> **Prepare the session first and start from the transport Record (concert-prep, FR-CAP-28) —
> delivered in `main` merge `4f71621` (`d390741` + fix `2caa5d0`, `approve` on `2caa5d0`, gate 2 on
> `2caa5d0` Release 12/12 `341.26 s` + ASan 12/12 `390.72 s`; **installed by devops 2026-12-19**,
> later included in build **`5bec73a`** (installed by devops 2026-12-20: dmg `76a148de…`
> 14 936 030 B, binary `f1a69853…` 32 225 024 B, `--version` 0.1.3, installed — awaiting owner
> acceptance): **the installed build has the `Open` button.** The dialog
> shows `[Open] [Record] [Cancel]` (`Open`, tooltip — prepare the session without starting the
> recording); `Open` performs the same preparation (`<destination>/<slug>/`, `record.json` v3,
> `audiofiles/`, `journal.jsonl`, `studio/`, channel tracks), waits for the device to settle and
> does **not** start recording: status `Concert session ready: {n} channel(s). Press Record to
> start.` / RU; the take starts from the transport **Record** button (status `Recording concert
> session: {n} channels`); `Record` in the dialog keeps its old behaviour (prepare + immediate
> start). `Enter` = Record, `Esc` = Cancel (a `TextEditor` may consume the keys — manual check).
> Closing/cancelling without recording: the take never started → `record.json` **`status:
> "planned"`** (valid cm DATA-04 status, `degradedReason` empty, `repair.required=false`;
> `cm import` rejects it as `recording-planned`); a take that started with 0 frames stays
> `failed`/`channel-error`. Manual checklist —
> [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md).

---

### Concert recorder reliability: prealloc delta and channel lock (FR-CAP-30/31 — delivered `5bec73a`, installed 2026-12-20)

- **Bounded prealloc tail (FR-CAP-30).** Growing a take file reserves only the **delta** (macOS
  `F_PREALLOCATE` + `F_PEOFPOSMODE` with `fst_length = delta`, `F_ALLOCATEALL`; Linux
  `fallocate(FALLOC_FL_KEEP_SIZE, 0, reservedBefore + delta)` idempotent total; Windows no-op):
  low-water `step/4`, top-up to `written + step` (5 min), so the tail per channel is bounded to
  ~15 min (13 channels ≈ 1.569 GiB) instead of accumulating hundreds of GiB. At finalisation the
  tail is released (`reclaimFilePrealloc`: `ftruncate(size + 1)` → `ftruncate(size)`, SHA-256
  unchanged); open/truncate failure is **best-effort**: the channel stays `completed` with the
  warning `Could not open … left intact`; fail-closed only if the size is left at `size + 1`.
- **Channels are locked during an active concert take (FR-CAP-31).** While the concert recorder
  is active (`begin`/Open → finalize) you cannot stop an individual channel, change the input/
  track model, role, arming, input mapping, remove/add an input or track, create a track from an
  input, convert a track to MIDI or change the `REC` send: the edit is refused with the localised
  key `Concert_ChannelLockedStatus` (`During a concert take every channel records until Stop;
  stopping one channel would trim the others.` / RU «Во время концертной записи все каналы
  пишутся до Stop; остановить отдельный канал нельзя - это обрежет остальные.»). **Allowed:**
  transport Stop, trim, mute/solo, pan/gain, markers, MON/MAIN routing, track rename, model
  volume/pan. **Undo/Redo under the lock:** `Cmd+Z`/Undo/Redo during Open/recording are refused
  with the same status (stack untouched); `beginConcertRecording` clears the undo history and
  begins a new transaction — the concert session plan is not undoable (an undo of a marker edit
  after Stop cannot remove tracks/mapping).
- **Build:** delivered merge `5bec73a` (`feat/recorder-hotfix`: `d1a2588` + fix `6de3bc3`; delta
  review `approve with comments` on `6de3bc3`; gate 2 on `6de3bc3`: Release 12/12 `352.61 s` +
  ASan 12/12 `401.86 s`); installed by devops 2026-12-20 — dmg `76a148de…` (14 936 030 B, mtime
  2026-12-20 21:52:15 MSK, verify VALID), binary `f1a69853…` (32 225 024 B, `--version` 0.1.3) —
  **installed — awaiting owner acceptance**; rollback `…20261220T185225Z/` = prior `061a89e`
  (`4ce12769…`). Open follow-ups: `setRoutingModel`/submix under lock; reclaim
  `size→size+1→size` (APFS/Linux, Windows no-op); full integration cannot run on a Mac.
- Manual checklist — [`MANUAL_TEST_CONCERT_PREP.md`](MANUAL_TEST_CONCERT_PREP.md) §6.

## 11. Record a duplicate take from the same input (R2b)

> **Owner stage R2b (2026-12-08).** The **Inputs / Tracks** panels appear for a studio session; a
> concert session stays straight-line (one take per channel).

1. **Inputs (what we record)** — the enabled physical interface channels: **On** checkbox, read-only
   `IN NN`, role, meter, **Arm**, a **trim** slider and a **CLIP** indicator. `+ Input` at the end of
   the list opens a channel picker (`IN 01 … IN N`, the whole device): the chosen input is enabled in
   the model. It no longer enables "the next" input, so IN 09 is one click away.
2. **Tracks (where we record)** — an unbounded list: `TRK N` + name, **`Input ▾`** (`None` + **every**
   physical device channel, not only the enabled ones; the **only** place the `IN → TRK` link is
   chosen), volume, pan, **Arm**, a `dupe` badge. `+ Track` opens the same channel picker plus
   `None (no input)`: the new track is bound to exactly the picked channel, and that input is enabled
   in the model if it was not there yet (channels 1–8 never appear just because IN 09 was picked).
   Occupied channels are **not hidden** — the menu marks them (`IN 09 kick — used by TRK 2`) because a
   duplicate take is a supported flow. The **New** button on a track row is **"New track from this
   input"** (a new track bound to the same input — the "second take" flow). The input rows above show
   a read-only `IN NN` and have **no** track drop-down (see «Inputs row» below). A concert session's
   channels are fixed by the cm plan: both pickers then list only the planned rows.
3. **One input may feed several tracks.** Both tracks show `dupe` and recording proceeds, but the
   second track receives a **copy** of the first track's file (the engine records an input once).
4. **Record from the cursor.** Put the playhead where you want, press **Record**: the take starts
   there and **adds** a clip; earlier takes stay (an overlapping older clip is muted, not deleted).
   Take names are unique (`<session>_<track>_Take_<n>.wav`); the take list appears in the track-name
   tooltip and in `<session>/studio/notes.json`.
5. **Monitor and Gate** (panel header): `Console` = the performer is heard through the desk only
   (default); `Studio` = the studio soft monitor is on. **Gate** keeps the armed inputs out of the
   soft monitor while a take rolls, so the voice is not doubled. The gate never affects the file.
6. **`Arm` on an unavailable channel does not lie.** If the device does not expose the channel a track
   is mapped to, the arm is **rolled back** in the model and the status line states the concrete
   reason — e.g. "Input channel 2 is not available: the current device has only 1 input." The track
   stays unarmed instead of showing a live record chip on a channel that captures nothing. An
   asynchronous device rebuild (interface swap, reconnect) is not a refusal and rolls nothing back.
7. **Input numbers come from the manifest.** In a concert session `IN NN` is the **physical** console
   channel, not a row ordinal: a session whose channels are `1..10` and `14` (the broadcast mic
   `efir_mic` on channel 14) shows `IN 14` and opens **14** channels on an 18-channel card — the track
   records channel 14, not 11. (The very first open of a project with no `studio/` still starts from
   the studio default — two inputs, one track; known limitation,
   [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §5.4i.)

---

## 12. Monitoring and levels: Monitor, trim, meters

> **Rule: monitoring is headphones-only.** Soft monitoring is **off** by default and is never turned
> on automatically (not on open, not on record, not on a device change) — it needs an explicit
> action. Speakers plus an open microphone is an acoustic feedback loop; on 2026-12-08 exactly that
> howled through the PA on an XR18 (see [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §3.6).

- **Monitor** (Inputs/Tracks panel) — `Console` ⇄ `Studio`. Toggling it **during** a take never stops
  the take: the intent is applied after the pass.
- **trim** (−24 … +6 dB) — digital gain on the **input**, applied before recording and before the
  monitor bus: it changes the file, what you hear and the meters (meters show the post-trim level).
  Values above 0 dB need an explicit confirmation ("Boost") and are headphones-only; the model clamps
  at +6 dB.
- **CLIP** lights when the trimmed signal reaches 0 dBFS — lower the trim.
- **Safety interlocks:** monitoring cannot be enabled while any input trim is above 0 dB; if input
  and output are the same device (built-in mic + speakers), enabling monitoring shows an explicit
  feedback warning. The studio output is protected in the **master plugin**: limiter **on** = the
  user ceiling (default −1.0 dBFS), limiter **off** = a hard 0 dBFS limit; offline renders bypass it.
- **Input meters are always live** — independent of Monitor/Gate/Console/Studio. A meter that dies
  after toggling Monitor is a defect, not a mode. **Every channel of every device is metered**: on an
  XR18 all 18 slots show the incoming level, including the second channel of each stereo pair (before
  `0e2c47b` only the first channel of each `WaveInputDevice` was read — 9 of 18 on stereo pairs).
- **Every row is fed, on-screen or not.** Levels are shown for **all** rows, including those below the
  fold: the bar is correct the moment the row is scrolled into view, and a row that scrolls out does
  not keep a frozen value (`0a3d9ee`).
- **What a mixer strip shows** (owner decision 2026-12-14, `110747d`): in **playback** a strip shows the
  **track's output** (fader/mute included — what you hear). The **live input** (post-trim) is shown
  **only while the track is being recorded**: `Arm` is on, an input is mapped and that channel really
  exists on the current device. An unarmed, unmapped or off-device input paints the track's output
  instead of a dead bar. Previously the live input was painted always, so a concert session opened for
  mixing showed "busy" input strips while the sound came from somewhere else.
- **Build limitation.** The input monitor is the routing `MON` bus only — the Tracktion device monitor is
  off for inputs. A `MON` cell is heard only when it is **enabled and monitoring is on**; with no cell at
  all the **Monitor** button is silent except for the `Overdub 1 mic` preset (it creates `IN 1 → MON`).
- **Faders: wheel and fine drag at 0.1 dB (FR-MX-9 — delivered merge `4f71621`; in the installed
  build `5bec73a`, 2026-12-20: dmg `76a148de…`, binary `f1a69853…`, `installed — awaiting owner
  acceptance`).**
  A mouse wheel notch over a fader is
  **0.1 dB**; a smooth trackpad delta accumulates (×8 scale, remainder kept); one wheel burst
  saves once (debounce ~400 ms), a drag saves once on mouse-up; dragging is relative at
  **0.1 dB/px**, quantized to 0.1 dB, clamped; the mute detent (`-inf`) is kept; mixer
  jump-to-click is kept. During playback with a track volume curve the wheel goes through
  `offsetTrackVolumeAutomation` (one gesture). Surfaces: track gain, master gain, record trim in
  the mixer and the horizontal **volume** slider in Inputs/Tracks (`WheelSlider`: 0.1 dB wheel,
  fine relative drag sensitivity 1000, jump-to-click disabled — a click no longer jumps to the
  point). Fader law, ranges and the trim S-curve are unchanged. **Limitation:** the dialog's
  `makeup` trim is not changed (0.5 dB step, no wheel).
- **Collapsible Inputs/Tracks panel (FR-MX-10 — delivered merge `061a89e`, gate 2 on `be13c87`
  12/12; in the installed build `5bec73a` — binary `f1a69853…`/dmg `76a148de…`, 2026-12-20,
  installed — awaiting owner acceptance):** a chevron
  in the panel header collapses /
  expands it (tooltips `Collapse the Inputs/Tracks panel` / `Expand the Inputs/Tracks panel`).
  Collapsed shows only the **30 px** header strip (controls and both lists hidden; the
  arrangement gets the freed space; the 20 Hz row refresh is skipped). Works in both a concert
  session and a studio session (whenever the panel is shown — the `Inputs` tab). The choice
  persists as the app setting `ui.inputsCollapsed` (default `false`), never in the project.
- **Strip meters: mono VU (FR-MET-1 — defect fixed; delivered merge `4f71621`).** An input
  track with a mono input (`InputLayout::Mono`, including a concert session's mono channels)
  paints **one** full-width meter column; stereo/multi tracks, a bus return and the master paint
  **two** L/R columns (`MixerMeterModel::meterIsMono`). `CompactMeters` (mono → one bar) and
  `InputsTracksPanel` (one bar per row) conform.

### Inputs row: `Rec` and `Mon`; the input choice lives on the track row (S1)

Every enabled input row in the **Inputs/Tracks** panel carries two routing controls plus a **read-only
physical channel label**:

- **`IN NN`** — read-only: the physical device channel this row *is* (`IN 03` on the XR18,
  zero-padded to two digits). The row does not choose a track any more — the `-> Track` drop-down was **removed**
  (owner decision 2026-12-11), because it duplicated `Input ▾` on the track row and let the same
  `IN → TRK` link be edited from two sides.
- **`Rec`** — assigns the input to the next free **record channel** (`IN → REC`, `post-trim`). Switching it
  off keeps the cell's place, so it can be turned back on. **Until REC feeds the take writer (next
  package), recording still follows the armed track (`Arm` / `IN → TRK`)** — the tooltip says so too.
- **`Mon`** — adds or removes this input's cell on the **`MON`** bus and sets its level (**−60 … +6 dB, step
  0.5**). Enabling the cell does **not** switch monitoring on: it is heard only once monitoring is on (the
  **Monitor** button). Track-level `Mon` and the overall level are still to come (S4/S3).

The **track row** carries the only `IN → TRK` editor: `TRK N` + the editable name, the **`Input ▾`**
drop-down (items read `IN NN <role>` plus the tracks already on that channel — `IN 09 kick · TRK 2` —
and `None`), the track fader/pan and `Arm`. The list is the **whole device** (`IN 01 … IN N`), so a
track can be retargeted straight to a channel the session has never used: picking it enables that
input in the model. The same input may feed two tracks (duplicate take; the channel stays selectable
and is marked as used). Track identity is `TRK N`, an ordinal — it never reads like the physical
`IN NN`, and the engine's automatic track names follow the session model instead of a track number.

### The panel stays in sync; model edits save on release

- The **Inputs/Tracks** panel is rebuilt when a session opens or closes and when the bottom panel is
  switched back in — the 20 Hz refresh never leaves stale row shells behind. Deleting a track rebuilds
  the list, so the removed track's row does not linger.
- Rows that name an **engine input track that no longer exists** (`engineItemID`) are pruned. Rows
  with no engine binding (concert rails, a model row created mid-take) are **never** pruned.
- An **emptied** input/track model is persisted: delete every track and reopen — the panel is empty.
  An unreadable stored model falls back to the studio default instead of blocking the session.
- Volume/pan/level edits are saved **once per discrete action** — on **mouse-up** of a slider drag or
  on a keyboard/arrow step — not on every intermediate value; nothing is written mid-drag.

### Renaming an input role and a track name

**Click the name** — the role label in an input row, or the name of a model track — and an editor opens
**in place**. **Enter** saves, **Esc** and **clicking elsewhere** cancel. The role follows the record
dialog's rules (`[a-z0-9_]`, `-` becomes `_`, not empty, no duplicates, e.g. `vox_1`); a track name is
trimmed, stripped of control characters and limited to 48 characters. **In a concert session the input
role is read-only** (`Role is fixed by the concert plan; change it in the record dialog.`) while the
track name can still be changed. Files already on disk keep their names — only the session model, the
label and future takes use the new one.

A track name **cannot contain** `\ / : * ? " < > |` (or control characters): a rewritten take filename
would no longer match `_<track>_Take_` and orphan recovery would drop the take. **Renaming during a take**
is saved immediately and applied to the engine label **after the take stops** ("saved; applies after the
take stops"). **Renaming does not reset the channel routing** — the input's `MON` cell and its level
survive the rename.

> **Self-check:** `raw-radio-studio --selftest-inputs <session|tracktionedit> [--seconds N]
> [--device "<substr>"] [--allow-monitor]` prints JSON with OFF/ON phase levels and the monitoring
> intent. Without `--allow-monitor` monitoring is **never** enabled (`monitorSkipped: true`).

---

## 13. Open a concert-master session and mix it (import and headless mixing delivered, GUI planned)

> **Status: session import and the headless mixing tools (region export, mix recipe v1–v3, region
> mix scenes, LUFS/true-peak render, clip plugins, exact scenes/P1) are implemented (Epic 9 stages R1, C8–C12, R6, C1,
> C2, P1); the rest of the section is planned.** Opening a cm project or a bare recording root **read-only** works in the
> current build: toolbar action **Open concert session** (or headless
> `raw-radio-studio --open-project <dir> [--verify]`), one playback track per channel, markers and
> regions in the Edit, `*_l`/`*_r` link pairs, all state in `<project>/studio/`. Markers and regions are
> **drawn and authored** (the `Markup` panel and a drag on the ruler, §14); the cm project's `.tracktionedit`/audio are never
> edited, the markup audit is `studio/notes.json` only. **Not yet
> implemented:** region-as-scope (focus/solo/zoom-to-region), the link-pair mixer UI in concert
> mode, the automation lane UI, GUI for the master plugin chain and A/B against the `cm` reference —
> see [`EPIC9_GAPS.md`](EPIC9_GAPS.md), `docs/STUDIO_SPEC.md` §3.9 and
> [`adr/0002`](adr/0002-cm-session-import.md). This section pins the intended workflow so it is not
> reinvented during implementation; the headless CLI and scene rules that exist today are below.
> Practical starting values, the channel/master chain, LUFS/true-peak targets and the step-by-step
> workflow are in [`MIXING_GUIDE.md`](MIXING_GUIDE.md) (Russian).

The concert is recorded and imported **in `concert-master`**; the studio only mixes it.

1. **Record and import in `cm`.** `cm-record` writes `~/concerts/<slug>/` (`record.json` v3,
   `audiofiles/`); `cm import --recording` then creates the project
   `~/concerts/projects/<slug>/` with `raw/recording.json` and `raw/tracks/<NN>_<role>.wav`
   (mono, timeline already flattened by the importer).
2. **Open the project directory** `~/concerts/projects/<slug>/` in the studio. It reads
   `raw/recording.json`, `raw/tracks/*.wav` and `session.json` — **read-only**.
3. **Tracks.** One mono track per `channels[]` entry, named from `role`/`name`. A
   `room_l`+`room_r` (`board_l`+`board_r`) role pair becomes a **linked pair**: two mono tracks
   with one fader, pan and automation set.
4. **Markers and regions.** `edits.markers` (`kind=point`) → timeline markers; `kind=region` →
   a **named region** (start/end + label). A region is a **scope**: focus/solo, metering, A/B
   and rendering all evaluate over it. Navigation: next/previous marker, zoom to region.
5. **Mix.** Processing is third-party plugins only (VST3, LV2 on by default, AU on
   macOS): EQ, compressor, gate, reverb — no DSP of our own. Automation covers fader and pan
   with write-on-move. Meters are stereo (separate L/R).
6. **Master.** Master plugin chain, then a render normalised by LUFS (default **−13.5 LUFS**)
   with a true-peak ceiling (**−1.0 dBTP**); targets are per-session (`Mastering settings`
   dialog, §19). A/B against the finished `cm` reference master (measured −13.6 LUFS / −1.9
   dBTP on the reference session, §18).
7. **Deliver.** The studio produces **24-bit WAV at 48 kHz** (the canon): session, region,
   selected-track stems. Since 0.1.7 a mix render (session/region) also writes a verified
   **320 kbps CBR MP3 with ID3v2.3** next to the WAV **by default** (toggle in `Export settings...`,
   `--no-mp3`; §21); stems and multitrack stay WAV only. Checksums, packaging and distribution
   remain **outside** the studio (`cm`/ffmpeg CLI).

> **Stereo spread / width (Haas / doubler / widener) — planned, backlog P5 (owner decision
> 2026-12-19).** A **universal** tool for **any** source (a single track/instrument, a group/bus, a
> bus-return, the master), not only a solo guitar: parameters **amount / delay / decay / mono
> compatibility** with a mandatory **mono check**. The studio has no Haas/widener of its own yet
> (stock `chorus`/`delay`/`reverb` — see [`MIXING_GUIDE.md`](MIXING_GUIDE.md) §6.1); it will be an
> **external** plugin from the curated set plus an **own** plugin as a separate plugin project
> (hosted like a third-party plugin, **not bundled**, FR-MM-17 / D34). Per-section use (e.g. only a
> solo inside a song) comes later from plugin-parameter automation (P2-2) / clip editing, not a
> separate mechanism. Until then: pan, `reverb` with `width`, `chorus` (fixed parameters), a bus
> return as a stereo wet path.

### Region mix scenes, external VST state, and the headless CLI (C1 delivered 2026-12-16)

A **region mix scene** stores the mix for one region as a `MixRecipe` JSON document (in the Edit and
the audit copy `<project>/studio/mix/regions/<markerId>.json`). Since C1 it is schema **v2** and
carries the **state of external VST plugins** on tracks, bus returns and the master. Existing v1
scenes keep working and are **not rewritten automatically** — a scene becomes v2 only on an explicit
**Store current mix as scene** / new capture.

- **External entry fields (v2 only):** `vendor`, `name`, `optional`, optional `ordinal` (0-based
  among the scope's external plugins, chain order; default 0) and `state` (non-empty canonical
  base64, decoded limit **2 MiB**). `params` stay built-in only; a `version: 1` document refuses
  `ordinal`, `state` and external entries in `masterPlugins[]`. The writer emits version 2 only
  when an external entry has `state` or an explicit `ordinal > 0`; a capture with no external
  plugins stays byte-identical to v1.
- **Capture warnings** (Markup **Store current mix as scene**, live scenes, `--export-regions`,
  `--export-stems --region`): a plugin state over 2 MiB is **omitted**, an external plugin with an
  empty vendor/name is **skipped**, a state read failure is reported — each as a warning; the rest
  of the scene is still stored.
- **Missing plugins:** a required (`optional: false`, the default) plugin missing from the chain
  or not installed is an error and **nothing is applied**; `optional: true` produces a warning and
  its state is skipped. Re-applying the same recipe is idempotent: a plugin already present at
  another ordinal is not duplicated (warning), a hole ordinal is clamped with a warning.
- **CLI (headless):**
  - `--apply-mix <file.json>` accepts **v1 and v2** and needs `--open-project`. Plugins are scanned
    only when the recipe (or a scene body) names an external plugin; `--apply-mix` also saves
    `scenes[]` into the Edit without applying them to the base mix.
  - `--export-regions` / `--export-stems --region` apply the region's scene through a transient
    snapshot and run the same pre-scan when the scene names an external plugin; capture/apply
    warnings are printed. `--no-scenes` disables scene application; `--verify` and
    `--plain-render` are unaffected.
- **Undo/redo:** setting external plugin state is one undo step; undo/redo restore the state chunk
  (layout/changed-parameter markers are not restored — known limitation).
- **Limitations:** some VSTs return non-stable state bytes; a scene grows by the base64 state (up to
  2 MiB per plugin); there is no GUI for the external master chain; the unified FX window (C3, §15)
  and clip plugins (C2, below) are delivered. ~~A structural scene insert (a new plugin) still saves
  the project even on the transient path and is not rolled back by the snapshot restore~~ — **fixed
  in P1** (exact structural scenes: `pluginsExact:true`, extra plugins removed/missing inserted,
  `persist=false` writes no `.tracktionedit`, guard rollback; see «P1: exact plugin scenes v3,
  bypass, clips and settings transfer» below).

### Clip plugins (C2 delivered 2026-12-16)

Plugins can sit not only on a track/bus/master, but on the **audio clip itself** (`AudioClipBase`):
**external** (VST3; LV2 on by default; AU on macOS) and **studio built-in effects**
(`reverb`, `delay`, `chorus`, `phaser`, `eq`, `compressor`, `lowpass`, `pitchshift`). A MIDI clip has
no plugin list; native track `<EFFECTS>/<EFFECT>` are untouched.

- **Limit:** at most **5** plugins per clip in total (built-in + external); a 6th is refused with a
  clear error.
- **Addressing:** a clip is addressed by `trackIndex` (1-based) + `clipId` — the `EditItemID` string
  from `<AUDIOCLIP id="…">`. `clipId` survives save/reopen/move/trim; **split / duplicate / recreate
  give a new id**, and a move to another track changes the address → a recipe/scene entry becomes a
  «missing clip» (captured entries are `optional: true`, so this is a warning and a skip, not a
  scene error).
- **Recipe (MixRecipe v2, `clipPlugins[]`):** an entry `{ trackIndex, clipId }` + either built-in
  (`builtin` + `params`) or external (`vendor` + `name`, optional `optional`, `ordinal` (0-based
  among the clip's external plugins, default 0), `state` base64 — decoded cap 2 MiB). `builtin`
  cannot be combined with `vendor`/`name`/`ordinal`/`state`; `params` only built-in; an unknown key
  is an error. A `version: 1` document has no `clipPlugins` (refused). An explicit `ordinal` is unique
  per `(trackIndex, clipId)`; implicit ordinals are assigned sequentially in recipe order, skipping
  explicitly used slots.
- **Capture (Store current mix as scene / live scenes / `--export-regions` / `--export-stems
  --region`):** `clipPlugins[]` are captured deterministically (track → clips by start → built-in →
  external); built-ins with live `params` and `optional: true`, externals with `ordinal`,
  `optional: true` and `state` (live/ValueTree fallback). Warnings (state > 2 MiB, empty vendor/name,
  read error) are printed with the context `track N clip "<clipId>"`.
- **Apply (MixRecipeApply):** phase 1 is read-only; a missing clip is required → error before any
  mutation, optional → warning + skip without validating its plugin fields. Limit 5: phase 1
  simulates the inserts against the actual clip plugin-list size; required plugins over the limit →
  error before any mutation; optional plugins over the limit → warning `is at the plugin limit (5);
  optional plugin skipped` (required win slots first), with a phase-2 runtime guard. Built-in
  insert/params use `persist=false` (equal values skipped); externals insert positionally with C1
  convergence; a converging recipe saves nothing extra.
- **CLI:** `--apply-mix` accepts `clipPlugins` (the external plugin scan runs only when the recipe/
  scene names an external clip plugin; built-ins need no scan). `--export-regions` /
  `--export-stems --region` apply the scene through `RegionSceneGuard`/`RegionSceneController` and
  pre-scan external `clipPlugins` (missing / second instance / positional insert); a missing or MIDI
  clip is skipped by the scan. `--no-scenes`, `--verify`, `--plain-render` are unaffected.
- **Undo/redo:** a structural clip plugin insert/remove is one undo step; setting `state` is one undo
  transaction (by clip/plugin `EditItemID`; equal bytes are a no-op); a built-in parameter drag is
  one gesture / one undo + save (equal values are a no-op). Undo/redo restores the state chunk but
  not layout/changed-param markers.
- **Limitations:** the clip-plugin GUI is the FX window (C3, §15: Track/Clip, limit 5, embedded
  editor and picker; `showClipPluginEditor` in the API opens a separate window and is covered by C3
  integration through the editor slot); a scene grows by the base64 state (up to 2 MiB per plugin);
  C1 limitations remain; the brickwall limiter / −13.5 LUFS is outside the studio (external
  limiter in the master chain or `cm`/ffmpeg, §19; no own DSP — NG9/D34); there is no GUI
  for the external master chain. A structural clip-plugin insert/remove from a `persist=false` scene
  no longer writes the project — **P1** (`ScopedWriteSuppression`); split/duplicate copy the clip
  plugin list with a new `clipId`.

### P1: exact plugin scenes v3, bypass, clips and settings transfer (delivered 2026-12-18, `e12d9f2`)

**MixRecipe v3** (`schemaVersion = 3`, parser accepts 1..3; v1/v2 stay strict — new fields in them
are an error; the writer emits version 3 only when v3 data exists):

- **`clipEdits[]`** — audio clip edits: `{ trackIndex, clipId, gainDb? [-60..+12], pan? [-1..+1],
  offsetSeconds? [>=0, finite], pitchSemitones? [-24..+24], optional? }`, addressed like
  `clipPlugins`; unknown key = error; missing clip: required → error before mutations, optional →
  warning + skip (capture writes `optional:true`). Session API: `setClipGainDb`, `setClipPan`,
  `setClipOffsetSeconds`, `setClipPitchSemitones` (one undo transaction, `persist=false` respected,
  equal value = no-op). **No GUI controls for clipEdits yet** (API/recipe/scene only; UI later).
- **`enabled`** on every `PluginRef` (built-in and external: tracks, buses, master, clips) — `false`
  = bypass; default `true`; in sparse mode absence = «do not touch», in exact mode it means
  `enabled`; capture writes `enabled` only when `false`.
- **`pluginsExact: true`** — the recipe/scene is a **full chain snapshot**: extra plugins on tracks,
  bus return tracks, master and clips are **removed**, missing ones **inserted**, `state`/`params`/
  `enabled` applied; clip cap 5 is checked **after** removals. The monitor limiter and
  `LevelMeterPlugin` are never removed or recreated. Creating/removing buses (`buses[]`) stays
  sparse. `pluginsExact:false` (v1/v2 and normal recipes) keeps the sparse behaviour without
  removals.
- **Exact structural scenes:** `Store current mix as scene`/live scenes capture a v3 snapshot
  (`pluginsExact:true`, full chains + `clipEdits[]` where different from default + `enabled:false`);
  switching is exact and idempotent; `ScopedWriteSuppression` guarantees `persist=false`
  (render/export/rollback) writes **no** `.tracktionedit`; guard rollback removes scene-added
  plugins and restores removed ones. Old v1/v2 scenes are applied sparsely and are **not rewritten
  automatically** (explicit `Store` only). Scene orphans are pruned when a region is removed (undo
  restores). Doob mic-FX and new-bands drums can coexist in one Edit.
- **Bypass (A/B):**
  - **Persistent per-plugin:** `enabled` in the mix data — **`Bypass` / `Enable`** button in the FX
    window for the selected plugin (RU: `Обход`/`Включить`), dimmed chain row and **`BYP`** badge
    (RU `ОБХ`); one undo step, survives reopen. API: `setPluginEnabled`, `setBuiltinPluginEnabled`,
    `setMasterPluginEnabled`, `setMasterBuiltinPluginEnabled`, `setClipPluginEnabled`,
    `setClipBuiltinPluginEnabled`.
  - **Transient monitoring bypass (not mix data, not in render):** in the mixer — a **`B`** chip on
    a track (bypass all effects on that track) and the global **`FX BYP`** chip; while active a
    banner reads **`MONITOR BYPASS - not in render`**. Never disables the monitor limiter and
    `LevelMeterPlugin`; no undo/write; lifted by `Save`, export/render and close; autosave is
    skipped while the bypass is active during playback. API: `setMonitoringBypass(scope)`
    (`trackFx`/`trackInstrument`/`masterFx`/`allFx`), `clearMonitoringBypass()`,
    `isMonitoringBypassActive()`.
- **Multi-clip and debts:** `remapConcertClipsToCanonical` updates **every** clip's source in place
  — split/duplicate/offset/fades/gain/pan/pitch/clip plugins/`clipId` survive reopen and verify.
  `splitClip`/`duplicateClip` copy the clip plugin list; the original keeps its `clipId`, the copy
  gets a **new** `clipId`. `WavExport` renders to a temp neighbour and atomically replaces the
  destination — rendering over a non-empty folder no longer appends a second RIFF (a failure keeps
  the previous file). Headless reopen: after a scan, missing external plugins are re-initialised
  (`hasCompletedScan`; a populated known list is not a completed scan).
- **`--verify`:** multi-clip/return-aware — every non-return channel has >= 1 clip; missing files/
  channels still fail; new fields `checks.everyChannelHasClips`, `checks.nonReturnTracks`,
  `checks.returnTracks`, `checks.totalClips` (`checks.oneClipPerTrack` kept as an alias of
  `everyChannelHasClips`); `clips.relativeSources` and `checks.noRelativeSources` are
  **informational** (not part of `ok`; a fresh Edit from a recording root has relative sources and
  verifies).
- **Plugin settings/chain transfer (P1-5, Session API + `PluginSettingsTransfer.h`):** single/chain
  transfer by identity (built-in params / external state + effective `enabled`; `optional` is never
  transferred; sparse→exact guard — only an exact chain transfers into an exact scene, otherwise
  `skipped`/`incompatible` with a warning). `setMixScenes(map<int,String>)` — one undo transaction +
  audit files; `applyPluginSettingsToScenes` / `applyChainToScenes` (exact reconciliation, one
  undo, rollback without save; a region without a scene → warning/skip),
  `applyPluginSettingsToTrack` / `applyChainToTrack` (live track, one save/undo, reuses matched
  instances, rolls back on failure). **No UI commands/picker yet — P3-3.**
- **P1 acceptance checklist:** [`MANUAL_TEST_P1.md`](MANUAL_TEST_P1.md).
- **Known P1 minors:** a redundant change/undo when setting equal values in exact sends; residual
  automation cleanup; redo after rollback; autosave skip during bypass+playback; `applyText`
  (message); INFO `relativeSources` in the verify docs.

> A step-by-step manual acceptance checklist for C1+C2 on the installed build (copies in `$TMPDIR`,
> CLI and GUI) is in [`MANUAL_TEST_C1_C2.md`](MANUAL_TEST_C1_C2.md).

> **Volume/pan automation core P2-1a is delivered in `main` (merge `f95bbd2`, 2026-12-21; branch
> `feat/p2-1a-automation-core`: `8e5cad0` + fix `b8fd611`; delta review `approve with comments` on
> `b8fd611`; gate 2 on `b8fd611`: Release 12/12 `361.49 s` + ASan 12/12 `413.34 s`; in the installed build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B,
> `--version` 0.1.3, devops 2026-12-21, installed — awaiting owner acceptance; lane UI — delivered
> `f52f156`).** In `main`, through the Session API
> (`set/clear/offset/get Track`/`Master`/`PairAutomation`): **track volume and pan** curves,
> **master volume/pan** curves, and **one linked-pair curve** (volume — one dB curve on every
> member; pan — shift/balance; pair offset in shift space). One converter
> `src/studio/AutomationMap.h` (dB ↔ engine fader position; pan −1..+1; edge round-trips).
> **Recipe** fields for the new curves (`panAutomation[]`, `masterAutomation`, `pairAutomation[]`,
> pair by `pairId`) — **v4, P2-1c**; existing `automation[]` (track volume) and v1/v2 are
> unchanged, and an empty `automation[]` now clears the curve before `tracks[].gainDb` is
> applied. **Master mute works over the curve** (silences the output in monitoring and in the
> offline render; unmuting restores the curve). **A static setter never moves the curve:**
> `setTrackGainDb` / `setTrackPan` / `setMasterPan` keep the points while a curve exists (trim
> only through offset). The generic track API refuses a pair member (`Track belongs to a linked
> pair; use the pair automation API.`); the legacy `*TrackVolumeAutomation` remains available to
> members (compatibility until v4). Modes `read/touch/latch/write` and write-on-move — P2-1b;
> lane and `Auto_*` keys — P2-1d. Details — `STUDIO_SPEC.md` §3.12, `EPIC9_GAPS.md` §5.4z,
> `MANUAL_TEST_P2.md` §0.

> **Mix recipe v4 is delivered in `main` (merge `08f37c4`, 2026-12-21; branch
> `feat/p2-1c-recipe-v4` from `main` `f7e73a7`: `85f0e63`; review `approve with comments`; gate 2
> on `85f0e63`: Release 12/12 `363.30 s` + ASan 12/12 `415.24 s`; in the installed build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B,
> `--version` 0.1.3, devops 2026-12-21, installed — awaiting owner acceptance).** `MixRecipe` `schemaVersion = 4` adds
> automation curves to the JSON/scenes (v1–v3 read as before; v4 fields in a file with version
> `<4` are rejected — `requires version 4`): `panAutomation[]` `{trackIndex, points[{time, pan
> −1..+1, curve}]}` (empty `points` = clear the track pan curve); `masterAutomation { volume:
> {points[{time, db, curve}]}, pan: {points[{time, pan, curve}]} }` (empty `{}` rejected; absent
> sub-object = leave untouched; `points: []` = clear); `pairAutomation[]` `{pairId, optional?,
> volume?, pan?}` — linked-pair curves by `pairId` (`optional: true` — an unknown pair is skipped
> with a warning, else an error). **Duplicates are rejected:** repeated `trackIndex` in
> `automation[]`/`panAutomation[]` and `pairId` in `pairAutomation[]` are errors (for
> `automation[]` this is a tightening for v1–v3 as well: last entry used to win). **Capture:** a
> pair's curves are written once in `pairAutomation[]` (`optional: true`), members are not
> duplicated; non-pair tracks: volume in `automation[]`, pan in `panAutomation[]`; master — only
> non-empty curves; old scenes/`mix.json` without new curves stay v3. **Apply**
> (`--apply-mix`/scenes): `panAutomation` of a pair member and the conflict «member `automation[]`
> + `pairAutomation[].volume` of its pair» are errors (FR-AUT-1); legacy member volume without
> pair volume is allowed; files are written with the minimal version (v1–v3 byte-identical, v4
> only when new fields are present). The installed build `f52f156` has recipe v4 (the previous `5bec73a` had v1–v3 only).
> Details —
> `STUDIO_SPEC.md` §3.9, `EPIC9_GAPS.md` §5.4z2, `MANUAL_TEST_P2.md` `[1c]`.

> **Automation modes and write-on-move are delivered in `main` (merge `1fdc21e`, 2026-12-21;
> branch `feat/p2-1b-modes-write` from `main` `03f9712`: `110f773` + fix `5e77759`; delta review
> `approve with comments` on `5e77759`; gate 2 on `5e77759`: Release 12/12 `371.60 s` + ASan 12/12
> `421.95 s`; in the installed build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…` 32 420 704 B,
> `--version` 0.1.3, devops 2026-12-21, installed — awaiting owner acceptance; lane/mode selectors —
> delivered `f52f156`).** The
> mode is **per target**: a track's volume and pan share one mode (session state persisted in
> `.tracktionedit`; default `read`), the master has its own; values: `read` (never writes),
> `touch` (punch-out at release), `latch` (writes until Stop), `write` (writes from play start
> with a curve, punches out at release; the engine switches the track to `latch`). **Write-on-move:**
> while playing in a non-`read` mode the track/master fader or pan (drag and wheel) writes points
> through the engine; **one pass (press→release/Stop) = one undo transaction `Automation pass`**
> (an empty pass writes/saves nothing; undo removes the whole pass); `touch`/`write` punch out at
> release, `latch` runs until stop/pause. **Read + play + curve:** track volume — the existing
> curve trim; track pan and master volume/pan — the generalized offset gesture (one undo per drag;
> relative from the press point). **Without playback or while a concert/studio take is recording
> (`isRecording()`) automation is not written** — plain static setters apply (+
> `Auto_NotPlayingHint`). **Linked-pair member:** write and offset through the track are refused
> (`Track belongs to a linked pair; use the pair automation API.`; legacy
> `offsetTrackVolumeAutomation` untouched) — the pair is written/trimmed through the pair API;
> pair strip — FR-MX-4 (1d/later). **Mixer:** the **`WR`** badge (`Auto_BadgeWrite`) is shown
> while writing; Stop during a drag counts the already closed pass as success (no false
> `Auto_WriteFailed`); keys `Auto_WriteFailed`/`Auto_PassRecorded` are in the branch. Master
> mute/limiter/ceiling/send/trim/pan are untouched. Offline render: the pass opens before
> `transport.play` (resume after render). On open the Session enables automation read/write
> (`setReadingAutomation(true)`/`setWritingAutomation(true)`). Details — `STUDIO_SPEC.md`
> §3.11/§3.12, `EPIC9_GAPS.md` §5.4z3, `MANUAL_TEST_P2.md` `[1b]`.

> **Automation lane (P2-1d) is delivered in `main` (merge `f52f156`, 2026-12-21; branch
> `feat/p2-1d-lane-ui` from `main` `689e42c`: `ef80e71` + fix `553e40c`; delta review `approve
> with comments` on `553e40c`; gate 2 on `553e40c`: Release 12/12 `370.91 s` + ASan 12/12
> `427.92 s`; installed in build `f52f156` — dmg `3335bcd6…` 15 024 934 B, binary `51fd6e04…`
> 32 420 704 B, `--version` 0.1.3, devops 2026-12-21, installed — awaiting owner acceptance; prior
> `5bec73a` — rollback).** How to use it (in the installed build):
> - **Open/close:** click the **`AUTO`** badge on a track (or master) strip in the mixer
>   (`Auto_Badge`, tooltip `Auto_BadgeTip`) — a **64 px lane** opens under the selected track; the
>   master lane sits at the bottom of the stack (`AUTO` on the master strip); close with `×` in the
>   header (`Auto_LaneCloseTip`). The lane follows the newly selected track; both lanes can be open
>   at once; track heights/presets 56/72/96 do not change, vertical scroll grows when needed.
> - **Header:** parameter chips `[Vol][Pan]` (master — `[Master Vol][Master Pan]`, pair — `[Pair
>   Vol][Pair Pan]`), mode selector `Read/Touch/Latch/Write` (one per track: Vol and Pan share the
>   mode; the master has its own), snap `Off/0.1 s/0.25 s/1 s` (app setting `ui.automationSnap`,
>   not the project), `×`.
> - **Points:** double-click an empty band / context `Add point here` — add; drag a point — time
>   (snap, `Alt` bypasses; `Shift` — fine value) and value (clamp; `Esc` cancels the drag); status
>   readout `{time}  {value}` (`Auto_PointReadout`); one drag = one undo (Session call on
>   mouse-up). `Delete`/context `Delete point` — delete; context `Delete curve` — clear the curve.
>   The selected point shows **two Bézier diamond handles (in/out)**: the in-handle (left) edits
>   the segment to the left, the out-handle (right) edits the segment to the right; the first
>   point has only out, the last only in, a single point has none (drag bends the segment,
>   double-click on either handle — linear / `Linear shape`); one undo per action. Both handles
>   of one segment are one scalar (they move in sync, see below). Empty lane: `No points.
>   Double-click to add one.` (`Auto_EmptyLane`).
> - **Modes and writing:** change the mode in the header selector; while playing in
>   `Touch/Latch/Write` the mixer fader/pan drag writes points (see above); the live pass area is
>   highlighted in the record colour, header shows `WR`; during a pass the parameter/mode
>   selector is disabled.
> - **Snap/zoom/pan:** snap grid from 0, `Alt` temporarily disables it; time zoom/pan as for clips
>   (`+`/`-`, `Cmd/Ctrl+wheel`, `Shift+wheel`, swipe); vertical wheel scrolls tracks with the lane.
> - **Orphan:** a project with a curve for a missing parameter opens; warnings show
>   `warning: ignored orphan automation curve for missing parameter '<paramID>'` +
>   `Ignored automation curves for missing parameters: <n>.` (`Auto_OrphanIgnored`), the lane shows
>   `Curve ignored: parameter is missing.` (`Auto_OrphanLane`), controls (except `×`) disabled.
> - **Concert take:** while `isRecording()` the write API is refused (no points written), the lane
>   still edits points (`Auto_RecordingLock`); write automation after the take.
> - **Pair:** the pair lane shows/edits the single pair curve via the pair API; the mode selector
>   is disabled and there is no live pair write (FR-MX-4, pair strip — follow-up). Member write/
>   offset through the track is refused (`Track belongs to a linked pair; use the pair automation
>   API.`).
> - **Render lock:** during export the lane and its controls are disabled with the `Fx_BusyText`
>   scrim (`Offline render in progress - editing locked`).
> - **App settings** (not in the project): `ui.automationLaneOpen`, `ui.automationMasterLaneOpen`,
>   `ui.automationParam` (`vol`/`pan`/`fx`), `ui.automationMasterParam`, `ui.automationFxTarget`,
>   `ui.automationMasterFxTarget`, `ui.automationSnap`; curves and modes live in `.tracktionedit`.
> - **EN/RU keys:** **49** `Auto_*` in total (4 from 1b + 35 in branch 1d + 10 in 2d); RU strings
>   are in `UiTranslationsRu.cpp`. Manual check — `MANUAL_TEST_P2.md` `[1d]`, UX spec — `UX_AUTOMATION.md`.
> Details — `STUDIO_SPEC.md` §3.11/§3.12, `EPIC9_GAPS.md` §5.4z4.

> **Automation lane UX fix + linked-pair fader trim (0.1.6, FR-AUT-6 / FR-MX-4 partial) — delivered in
> `main` (merge `8b836d4`, 2026-12-27; branch `fix/automation-lane-ux` from `main` `bf29413`:
> `53f274e` + `0dce37b` + `44ef266`; 10 files, +1480/−165; review round 1 `changes requested` →
> delta `approve`; ASan gate on `44ef266`: `ctest` 12/12 `612.06 s`, unit 318 / 278 962,
> `automation:*` 44/44 (2423); **not in the installed 0.1.5 — a 0.1.6 build/reinstall is
> required**).** How to use it:
> - **Empty lane:** a volume/pan track, master, pair or plugin lane with no points shows a
>   **dashed baseline of the current (static) level** and a value pill (e.g. `-5.0 dB`); the
>   hint `No points. Double-click to add one.` (`Auto_EmptyLane`) stays. Hidden while busy
>   (`Fx_BusyText`/render lock) or when the target is missing; value cached
>   (`refreshAutomationLaneCaches`, invalidated by change messages).
> - **Value snap and magnet:** placing/dragging a point snaps the value — volume **0.5 dB**
>   (`Shift` — 0.1 dB), pan **0.05** (`Shift` — 0.01), plugin normalised **0.01** (`Shift` —
>   0.001); within **±2 px** of the baseline the value latches to it; `Alt` disables both the
>   time grid and the value snap/magnet; `Shift` drag scales the pointer delta ×0.1. A purely
>   horizontal drag leaves the point's value unchanged (snap/magnet only when Y changes).
> - **Hover readout:** over the curve band a tooltip shows `time  value` (same formatting as
>   the drag readout; cached; re-evaluated when `Shift`/`Alt` changes without mouse movement;
>   clamped to the band; cleared on `mouseExit`).
> - **Bézier handle:** drag the handle of the selected point works again (mouse-down hit test
>   uses the selection from before the click; priority point → handle → band); drag bends the
>   right-hand segment (`curve` −1…+1), one undo `Curve shape`; double-click = `Linear`, `Esc`
>   cancels the drag. One point — no handle (straight line).
> - **Linked pair in Read + play:** dragging the **fader**, **pan** or the **fader wheel** of a
>   pair member whose pair has an automation curve trims the **pair curve** (both members
>   follow; no `Track belongs to a linked pair; use the pair automation API.` error; one undo
>   `Offset pair volume|pan automation`, one save on release; empty gesture — no undo/save).
>   Without a curve the static path is unchanged. Refused while recording/rendering or during
>   an open write pass; the generic track automation API still refuses a member; **write-on-move
>   for a pair member is still refused** (P2-1b).
> - Manual check — `MANUAL_TEST_P2.md` §3d `[2-1d]`; UX deviations — `UX_AUTOMATION.md` §8.2;
>   details — `STUDIO_SPEC.md` §3.11/§3.12, `EPIC9_GAPS.md` §5.4z12.
> **Two Bézier handles per selected automation point (0.1.8, merge `3b8f2a5`; FR-AUT-6) — in the
> installed 0.1.8.** A selected point in the automation lane shows **two handles** (diamonds):
> the **in**-handle on the left edits the **previous** point's `curve` (the segment to the left),
> the **out**-handle on the right edits its own `curve` (segment to the right). Select the right
> point and drag its in-handle — the left segment bends; a segment can be bent from either end.
> The first point has only out, the last only in, a single point has no handles. Double-click
> either handle — `Linear`; drag — one undo `Curve shape`; `Esc`/outside click/selection change
> cancels without undo. **Engine limitation:** Tracktion stores one shape scalar (`curve`) per
> segment — the in-handle of the right point and the out-handle of the left point are in sync (no
> independent in/out tangents). Same behaviour on Vol/Pan, plugin parameter, pair and master
> lanes. Manual check — `MANUAL_TEST_P2.md` §3d `[2-1d]`; clarifications — `UX_AUTOMATION.md`
> §8.3; details — `STUDIO_SPEC.md` 1.47.0, `EPIC9_GAPS.md` §5.4z14.

> **Plugin-parameter automation — P2-2a core delivered in `main` (merge `a666dee`, 2026-12-21;
> branch `feat/p2-2a-plugin-automation-core` from `main` `becd934`: `0ee88b9` + test fixes
> `dcb3063`/`2b07f75`; review `approve with comments` on `0ee88b9`; gate 2 on `2b07f75`:
> Release 12/12 `375.97 s` + ASan 12/12 `434.23 s`; NOT in the installed build `f52f156` yet —
> new dmg after 2b–2d/decision).** Through the Session API (`PluginParameterTarget`,
> `get/set/clearPluginParameterAutomation`, plugin-kind `AutomationCurveTarget`) curves are
> available for **effect plugin parameters** (builtin and external) on tracks (incl. return/bus)
> and the master: `getTrackPluginAutomatableParameters` / `getMasterPluginAutomatableParameters`
> list parameters (inactive/duplicates skipped; protected `VolumeAndPan`/`LevelMeter`/
> `rrsMonitorLimiter`/`rrsLoudnessMeter`, instruments and clip plugins excluded); values are
> normalized 0..1 (`PluginParameterMap.h` — normalized ↔ native via `NormalisableRange`,
> `validatePoints`, 10 000-point limit); one undo `Plugin parameter automation` / `Clear plugin
> parameter automation`, `persist=false`, `bypass=false`, `updateToFollowCurve`, `restartPlayback`,
> save; point CRUD via `AutomationCurveTarget` (plugin kind); static setters
> (`setPluginParameterValue`/`ExternalPluginParameterUndoAction`) keep a live curve untouched. A
> track plugin shares `Track::automationMode` with volume/pan; a master plugin curve/read/recipe
> works without write/mode. **Scope v1:** effects on tracks/bus/master; **clip plugins and
> instruments are out of v1**. Delivered later in `main`: **2b write-on-move** (`8ea56b9`), **2c
> recipe v5** (`56ca1ba`), **2d plugin parameter UI** (`4735bd4`) — see the section below; not in
> the installed `f52f156`. Details — `STUDIO_SPEC.md` §3.12, `EPIC9_GAPS.md` §5.4z5–§5.4z8,
> `MANUAL_TEST_P2.md` `[2-2a]`–`[2-2d]`.

> **Plugin-parameter automation UI (P2-2d, FR-AUT-6/8 phase 2) — delivered in `main` (merge
> `4735bd4`, 2026-12-22; branch `feat/p2-2d-plugin-ui` from `e5ec6f4`: `added2b` + `a727faf` +
> `e9cd17a` + `e9184eb`; review `changes requested` on `a727faf` (B1, M1 54 px) → `approve with
> comments` on `e9cd17a`; gate 2 on `e9184eb` Release 12/12 `387.21 s` + ASan 12/12 `448.98 s`;
> not in the installed `f52f156` — new dmg by owner decision).** How to use it in the UI (build
> from `main` `4735bd4`+):
> - **FX chip in the lane:** the track-lane header has `[Vol][Pan][FX ▾]` (master —
>   `[Master Vol][Master Pan][FX ▾]`; a pair lane has no `FX`). Clicking `FX ▾` opens a parameter
>   picker: built-in and external effect groups in chain order (same display names get ` (k)`), a
>   check mark on the active one, scrolling for long lists, `Up/Down/Enter/Esc`, close on
>   outside click / second click; empty state `No automatable plugin parameters.`
>   (`Auto_FxPickerEmpty`). Bypassed/inactive/missing plugins, instruments, protected nodes and
>   clip plugins are not listed.
> - **Plugin lane:** after picking a parameter the lane shows its curve; the axis is normalised
>   `0..1` (grid 0/0.5/1, no labels), the gutter has two lines (`AUTO TRK n` / `FX <param>`), and
>   the readout shows the plugin's native text (fallback `0.37`) with a cache. Points: double-
>   click/menu adds, drag moves time/value (`Alt` — no snap, `Shift` — fine, `Esc` — cancel),
>   `Delete`/menu removes, `Delete curve` clears, the Bézier handle/`Linear` shapes the segment;
>   one action = one undo, as for `Vol`/`Pan`. Write-on-move comes from the FX-window slider drag
>   (below); `WR` in the header/lane while recording/in a pass; the 30 Hz live poll runs only
>   while recording. The target persists in `ui.automationFxTarget`/`ui.automationMasterFxTarget`
>   (old `ui.automationParam`/`ui.automationMasterParam` remain compatible); if the plugin is
>   removed/disabled the lane falls back to `Vol` without rewriting keys and resolves again when
>   the plugin returns.
> - **Master plugin:** the curve can be viewed, read and edited (points/curves), but the mode
>   selector is always disabled (tooltip `Master plugin: no write-on-move`), no `WR`, no live
>   recording; the master mode (`volume`/`pan`) and `Track::automationMode` do not change.
> - **FX window, builtin `ParamRow`:** row 54 px stays; under the label there is an `AUTO`/`WR`
>   badge (`Auto_FxRowAutoTip`/`Auto_FxRowWriteTip`). Clicking `AUTO` opens the lane on that
>   track/master and parameter (mode unchanged). Dragging the slider while playing in
>   `Touch`/`Latch`/`Write` records a pass (one undo `Automation pass` + one save, `WR`, live
>   curve; on error — EN/`Could not record automation.`); in `Read` or while stopped it applies
>   the static value (+ hint `Stopped: automation is not recorded.`). Master plugin — static only
>   + tooltip/hint `Master plugin: no write-on-move`. If the write `begin` is refused (another
>   parameter's pass is open / locked), the edit does not fall through to the static path: the
>   value does not change, no undo/save is created.
> - **FX window, external effect:** the right header has view chips `[Editor][Automation]`.
>   `Automation` shows normalised 28 px rows (`AUTO`/`WR`, 150 px label, 0..1 slider, 88 px
>   readout, tooltip `paramID`), `Editor` returns to the native editor — it is **not recreated**
>   (hidden/shown). Default is `Editor` when the editor is available, otherwise `Automation`.
>   Empty catalogue — `No automatable parameters.` (`Auto_FxParamsEmpty`). A clip source keeps
>   only the plain editor, with no `AUTO` and no `Automation`.
> - **Mixer:** `AUTO`/`WR` badge is at least 24 px and hidden on strips **< 54 px**
>   (`autoBadgeMinStripWidth = 24 + 2 + 12 + 2 + 14`; visible on 54–61 px). `AUTO` is accented
>   when the lane is open, the mode is not Read or the track has a plugin curve; `WR` shows
>   while recording volume/pan or any track plugin parameter (master — volume/pan only). Click
>   behaves as before: open/close the lane.
> - **Recipe v5 (`--apply-mix`, scenes):** `pluginAutomation[]` for effects on tracks/bus/master
>   (`scope`, builtin `builtin`+`index` or external `vendor`+`name`+`ordinal`, `paramId`,
>   normalised `points` 0..1, empty `points` clears the curve). Master plugin — read/recipe only
>   (write refused). See `MIXING_GUIDE.md` §7.
> - **v1 limits:** clip plugins and instruments are not automated/listed; master plugin has no
>   write/`WR`; the pair lane has no `FX` chip; recipe v5 is not edited in the GUI; 10 new keys
>   (#40–#49, 49 `Auto_*` total), existing 39 not renamed. Manual check — `MANUAL_TEST_P2.md`
>   §4e `[2-2d]`, UX — `UX_AUTOMATION.md` §2.6/§4.7.

> **Hard read-only rule.** The studio **never** writes into `record.json`, `audiofiles/`,
> `raw/`, `session.json`, `mix/`, `master/`, `delivery/` or `report/` — the recording session
> and the `cm` project stay untouched. All mix state lives only in `<project>/studio/`
> (`.tracktionedit`, `notes.json`, `Renders/`).

---

## 14. Status line, tabs, `+`, markers, recording scroll

**Automation (P2-1a delivered in `main`, merge `f95bbd2`; recipe v4 delivered in `main`, merge
`08f37c4`; modes/write-on-move delivered in `main`, merge `1fdc21e`; lane/mode selectors — P2-1d
delivered `f52f156`; all in the installed build `f52f156` — binary `51fd6e04…`, dmg `3335bcd6…`,
devops 2026-12-21, installed — awaiting owner acceptance):** opening a project with a curve for a missing
parameter (orphan) still opens the session and reports `warning: ignored orphan automation curve
for missing parameter '<paramID>'` in the studio warnings (the curve is not deleted and survives
save). The UI key `Auto_OrphanIgnored`, the lane, the `AUTO`/`WR` badges, mode selectors, live
pass area and the remaining `Auto_*` status strings are later sub-packages (1d; 4 keys
`Auto_BadgeWrite`/`Auto_NotPlayingHint`/`Auto_WriteFailed`/`Auto_PassRecorded` — delivered
`1fdc21e`; the other 35 `Auto_*` — delivered `f52f156`, see §13); all are in the installed build
`f52f156`.

**Status line.** It is a **read-only single-line editor** in the same place and look: select with the
mouse or the keyboard, **`Cmd/Ctrl+C`**, **`Cmd/Ctrl+A`**, right-click → **Copy**. Transport and zoom
keep working with **any non-text control** focused, including this line; the clip shortcuts (**Delete**,
**S / D / L / F**) do **not** — they belong to the timeline and work only with the focus on the
arrangement itself.

**Time zoom.** The view is saved **globally**, across sessions: opening a shorter session scales the
view to its length (fit is the widest zoom), so `+`/`-`, `Cmd/Ctrl+wheel` and Home/Fit always make a
visible change. Transport and time-zoom keys work with any non-text control focused (a toolbar button,
a combo, an Inputs row); a text field keeps its own keys.

**Ruler zoom controls and snap (Epic 8 phase 4, delivered `e82514c`).** The right cluster of the
timeline ruler holds **`[-]`**, **`[Fit]`** and **`[+]`** plus the **snap chip** (`Snap off / 0.1 /
0.25 / 1`): left click on the chip cycles `off → 0.1 → 0.25 → 1 → off`, right click opens the menu,
and a status-line message confirms the change; the settings persist (`ui.timeSnapEnabled` default
`false`, `ui.timeSnapSeconds` default `0.25`). Clicking the buttons zooms (button step 1.25×,
keyboard `+`/`-` 1.5×) with the **playhead as the anchor if it is in the window, otherwise the
centre**; `[Fit]` is shown active when the view is at fit. Controls never seek or select; a
disabled button ignores the click silently. The zoom range is the view's span: **min span 1 s**
(≈ 1000 px/s), **max span `min(6 h, 1.05×session)`** (so on Fit `[-]` is still active until 1.05×
the session length and `[+]` stops at 1 s; no 4–400 px/s clamp). The optional seconds grid draws
faint **hairlines over the lanes** (0.55 alpha) only when the spacing is readable (≥ 6 px), and
they are hidden while you Alt-drag. **Follow runs only while the transport plays or records**: a
stopped seek or playhead drag does not move the window. On a narrow ruler the snap chip is
dropped; the cluster stays valid from 104 px and overlaps the edge ticks/markers. Known
follow-up: clicks in the gaps between the controls currently fall through to scrub/seek. (Full
deviations from the UX spec — `EPIC8_GAPS.md`, phase 4.)

**Loop band (Epic 8 phase 5b, delivered `cc9cc0c`).** The top **6 px** strip of the ruler (2 px
inset from the top edge) shows the loop range: idle fill `accent`@18 %, while loop playback is
on — `accent`@30 % plus a **2 px** accent bar along the bottom of the strip; **8×8 `▼`** handles
sit on both edges; the band is painted **under the markers**; tick/marker labels moved down
(`y+9`) so the strip stays free. Gestures (all only inside the 6 px strip): **drag on an empty
strip** creates a range; **drag a handle** resizes it (hit zone ±8 px in x from the edge, hit
rows y 1..8); **`Alt`+drag** on the band/handle moves the whole range; **click inside the
range** toggles loop playback (status `Loop playback on.` / `Loop playback off.`); **right
click** opens the menu **Turn loop playback on/off** / **Clear loop range** (hidden when there
is neither a range nor loop playback). `Esc` cancels an unfinished press (live changes already
applied are not rolled back). A range narrower than **16 px** splits its handle zone in half
(left = resize start, right = resize end, no toggle). Priority: zoom controls/snap chip →
`Shift` region selection → loop handles → markers → band body/create → scrub (`Alt` outside
the strip keeps its old behaviour). **While loop playback is on, recording is refused** with
`Stop loop playback before recording. Loop recording is not available yet.` (RU «Остановите
воспроизведение по кругу перед записью. Запись в loop-режиме пока недоступна.») — loop
recording is deferred (decision A); the loop range itself does not affect `WavExport` (render
with loop on matches loop-off).

**Punch in/out (Epic 8 phase 5c, delivered `e7781fd`).** Punch records **only the loop range**
(the same range, at least **1.0 s**): right-click the loop band → **Arm punch in/out** (item
disabled while the window is shorter than 1 s) / **Disarm punch in/out**; while armed, the loop
toggle in that menu is disabled, the band shows the active-strength fill with a **`brand::error`
1 px frame and end posts**, the caption **`PUNCH`** (7 px mono, when the band is ≥ 32 px wide)
and a tooltip; clicking the band body while armed reports an error on the status line (there is
no transport-row button or hotkey yet). Recording from a cursor **before** the window writes
only the window — the material before/after stays audible; a **partial punch** from a cursor
inside the window writes `[cursor, out]`. On reaching the window end the transport
**auto-stops** (a full stop; playback does not continue at punch-out — a follow-up). Before
rolling, the armed tracks' clips are split at the window edges and the window piece muted in
**one undo step** ("Punch in/out"); if the take does not fully cover the window (early stop,
manual stop inside the window, an engine refusal), the uncovered parts are un-muted again; a
zero-length take is dropped. **Since 0.1.9:** closing the session while a punch is rolling keeps
the take (clip and recording are saved — no muted window without a replacement; Discard on a
recording is the same data-priority save); coverage is **per track** — a take on one track never
restores the mutes of another track's window (a full take keeps that track's mutes, a partial
take un-mutes only that track's uncovered tail/prefix); the junk-drop is punch-only (a
zero-length non-punch take `≤1e-6` is still dropped, a tiny non-zero non-punch take is kept);
**Alt**+hover over a loop handle shows the move cursor. A cursor in the engine dead zone (`≥ loop-end − 0.5 s`) is refused
(`Move the cursor before the punch-out.`, RU «Переместите курсор раньше точки выхода
punch-out.»); `≥ loop-end + 0.1 s` rewinds to `loop-start − 1.0 s`. Refusals: a concert
recording session (`Punch in/out is not available in a concert recording session.`, RU
«Punch in/out недоступен в концертной сессии записи.»), legacy/MIDI armed tracks (`Punch in/out
is only available for audio input tracks (not MIDI/legacy).`, RU «Punch in/out доступен только
для аудиодорожек входа (не MIDI/legacy).»), a window `< 1 s` (`The punch range must be at least
1 second long.`, RU «Диапазон punch in/out должен быть не короче 1 секунды.»), no range
(`Set a punch range first.`, RU «Сначала задайте диапазон punch in/out.»); turning loop
playback on while punch is armed is refused (`Disarm punch in/out before turning loop playback
on.`, RU «Сначала снимите punch in/out, чтобы включить воспроизведение по кругу.»), arming
punch turns loop playback off; **Clear loop range** disarms punch too, and reopening a session
resets the armed flag while the loop points stay. Prep mutes and the punch flag: the prep split
+mute is one undo step, the flag is not undo. `WavExport` ignores the punch flag.

**Time pan.** The time axis moves **without changing the zoom** like this:

- **`Shift+wheel`** — one notch is a visible slice of the window, not a sub-pixel nudge — and the
  horizontal wheel axis works too, because macOS reports a Shift+wheel gesture there.
- **A plain horizontal two-finger swipe** over the time axis (the ruler or the lanes, **no modifier**):
  swiping right moves the view to later material. Trackpad momentum goes through the same maths as
  `Shift+wheel`, and sub-pixel drift or a momentum tail below the threshold does not move the view.
- **A vertical swipe** over the lanes still **scrolls the tracks**; over the ruler it does nothing.

Outside the time axis (the mixer, the panels, the scrollbar) the gesture is **not intercepted** — those
areas handle the wheel themselves (in the mixer a wheel over a fader is FR-MX-9, delivered `4f71621`: 0.1 dB step, one save per burst, see §12;
the Inputs volume slider also takes the wheel and a click no longer jumps to the point). Panning takes the view **off the playhead**: the follow is switched
OFF with a status line reminder, shown once — "Timeline follow: OFF (manual pan) - press F to
re-enable." — and not during a take (`F` turns it back on), so the view stays where you put it. The
swipe direction follows the system scrolling setting (natural scrolling); the sign is still being
verified on hardware — [`EPIC8_GAPS.md`](EPIC8_GAPS.md), phase 1a.

**Tabs.** The **Inputs/Tracks** panel collapses via the chevron in its header to a 30 px strip and
expands back (FR-MX-10 — delivered `061a89e`; in the installed build `5bec73a`, 2026-12-20: dmg
`76a148de…`, binary `f1a69853…`, awaiting owner acceptance; state — `ui.inputsCollapsed`). The active `Mixer` /
`Inputs` tab is **white** on the brand background (it used to be orange
on orange).

**`+` (toolbar and Inputs panel).** Adds a track **and declares it to the model**, so the new track
appears in the **Inputs** panel right away; the status line reports `Added Input N (N tracks)`.

**Markers and regions.** Imported concert-master markers/regions are **drawn**: a region
band or a flag with its label on the ruler, a line (a light underlay for a region) on the lanes. A click
within **5 px** of a flag moves the playhead there.

**Authoring — the `Markup` panel** (bookmark icon in the toolbar, next to `Plugins`/`Routing`). It lists
rows as **time / name / length**: `Add marker` places a point marker at the playhead, `Make region` turns
the current selection into a region (disabled on an empty selection), **Enter** applies an inline name/time
edit and **Esc** (or focus loss) cancels it, a row deletes its marker (`Delete` fires only while the panel
owns focus and a row is selected), and a click on a row moves the playhead there. Every action is **one
undo step**. State lives in the Edit (`.tracktionedit`); `studio/notes.json` is the audit copy (`markers` from the
Edit, `importMarkers` the import snapshot) and `record.json`/`audiofiles/` are never touched.

**The `Markup` panel window is draggable and resizable (P0-2):** drag its empty title band / column
caption row (3 px threshold) or an edge (6 px) / corner (12 px); minimum **420×280**, default
**560×420**; the window always stays inside the main window's area (`reduced(20)`), and `Esc` during
a drag/resize cancels the gesture. Position and size are remembered between launches in the app
settings (`ui.markupWindowX` / `ui.markupWindowY` / `ui.markupWindowWidth` / `ui.markupWindowHeight`);
old files without X/Y are centred. `PluginBrowser`/`Routing` are not draggable yet (P3).

**Dragging on the ruler** (the second authoring path; it works in a concert session too).

- **What drags:** a point marker's **flag** moves it; a region's **edges** resize it (the opposite edge
  stays put); a region's **body** moves the whole region and keeps its length.
- **Cursors:** `↔` over a region edge, `✋` over a flag or a region body.
- **A click that does not move** a flag still seeks (5 px tolerance, resolved on release); click/drag on
  the **empty** ruler are still seek/scrub; `Shift`+drag is still the export selection — **none of these
  changed**. On the lanes the gesture is still a clip gesture.
- **One drag = one undo step** and **one write** at its end: nothing goes to disk while you drag. **Esc**
  cancels (the marker returns to where it was, no new undo step; the cancelled drag stays on the redo
  stack — deliberate).
- **Limits:** a drag past the window edge stops at the edge (no auto-scroll); a region narrower than
  **10 px** is grabbed by its edges only (it has no body); a region that starts left of the visible window
  cannot be grabbed by its left edge; the `Markup` panel shows the new time **after** you release the mouse.

**During a recording the view is a ribbon.** The playhead is held at ~**85 %** of the viewport and the
window **pans left continuously** — no page jumps, the scale does not change. A manual zoom or scroll
during the take **suppresses the auto-follow until the take stops**.

---

## 15. FX window (C3): Track/Clip, embedded editor and picker

The **FX** window opens from the **FX** toolbar button (icon `arrows-horizontal`; acts on the selected
track) or from the **FX chip** on a mixer strip. It is an overlay: default **1000×640**, minimum
**840×560**, **dragged by the empty title strip** and **resized** by an edge (6 px) / corner (12 px),
always clamped to the main window's area (`reduced(20)`). **Position and size are remembered between
launches** (`ui.fxWindowX` / `ui.fxWindowY` / `ui.fxWindowWidth` / `ui.fxWindowHeight` in the app
settings `<app data>/raw-radio-studio/raw-radio-studio.settings`); old files without X/Y are centred;
`Esc` during a drag/resize cancels the gesture and restores the previous geometry; a temporarily
smaller main window does not compress the saved size. Every fresh open starts on the **Track**
source (never remembered).

- **Title:** `FX - TRK n <track name>`; on the right the **`Track` | `Clip`** chips. In Clip mode a
  **`clipBox`** appears (audio clips of the track only: `name  M:SS.s-M:SS.s`; MIDI clips are shown
  disabled) plus the **`N/5`** counter. The clip can be picked from the list; entering Clip mode
  prefers the audio clip selected in the arrangement, otherwise the first audio clip.
- **Left column (`Chain`):** the selected source's chain in engine order — built-ins first, then
  hosted plugins; each row has an ordinal, name, badge **`Built-in`**, **`VST`** / **`AU`** /
  **`LV2`** or **`Missing`**; selection uses the accent. For a clip the caption is `Chain (N/5)`.
- **Built-in:** on the right — parameter sliders + the **guidance** bar (typical zone, default tick,
  tooltip, `Reset`, double-click = default). **Sliders show the applied values immediately on open**
  (`currentValue` from the Session, not the default until the first drag) and update automatically
  on a scene/region switch and on undo/redo; a row being dragged is skipped by the background poll.
  **A drag is one undo step** and one save on release (equal value = no-op), undo/redo is one step.
  At the bottom: built-in type combo (`builtinBox`) + **`Add built-in`** — inserts into the current
  source (Track or Clip) at the end of the chain.
- **Hosted plugin (VST/AU/LV2):** the right zone shows the **embedded native editor** of the plugin
  (1 px frame, 8 px inset). The editor is **fit-or-hide**: it is visible only when it fits wholly
  inside the area (fixed — shown at its native size, **centred horizontally at the top**; resizable
  — fills the area within its constrainer); there is no native editor scrolling. When it does not
  fit, the editor is hidden and a card shows **`Editor WxH does not fit`** /
  `Enlarge the FX window or use Open in window.`; enlarging the FX window brings the editor back
  without recreating it.
  The right-zone header has **`Open in window`** (open the plugin's separate window); while the
  separate window is open a card shows **`Editor is open in a separate window.`** with **`Bring to
  front`** and **`Embed`** (return the editor into the FX window). One editor per instance:
  `Open in window` releases the embedded editor first, `Embed` closes the separate window and
  creates the embedded editor again; `Open` from the **Plugins** panel behaves the same way.
- **Embedded picker `Add plugin...`:** a modal card over the FX window titled `Add plugin - TRK n
  <name>` / `Add plugin - Clip "<name>"`, with search (`Search plugins...`), a **`Scan`** button
  (scan plugin folders), the known effects list from `PluginHost` (effects only; format in
  parentheses), **`Insert`** / **`Cancel`**; double-click inserts, `Esc` / clicking the scrim cancels.
  Insert goes to the source/clip captured **when the picker opened**; changing track/clip/source or
  losing the clip closes the picker. `PluginBrowser` is unchanged.
- **Clip limit 5:** a clip holds at most **5** plugins in total (built-in + hosted;
  `getClipPluginListSize`). At `5/5` the counter turns warning-coloured and `Add built-in`,
  `Add plugin...`, `builtinBox` are disabled with the tooltip `Clip limit reached: 5 plugins
  (built-in + VST)`; `Remove` stays enabled. A track has no limit.
- **States:** empty chain — `No effects on this track.` / `No effects on this clip.`; no audio clips
  — `This track has no audio clips.`; a **missing** plugin — badge `Missing`, card `Plugin not
  found.` (no editor, `Remove` enabled); a plugin without an editor — `No in-window editor` (+ `Open
  in window` fallback); editor creation error — `Could not create the plugin editor.` + **`Retry`**.
  If the selected clip disappears (split, delete, move), the window switches to `Track` and the
  status says `Clip no longer exists (split, deleted or moved). Switched to Track.`
- **`Remove`** (no confirmation) removes the selected item from the current source's chain — the
  embedded editor is destroyed **before** the plugin is removed; status `Removed <label>. Undo:
  Cmd/Ctrl+Z.` Inserting/removing a built-in or external plugin is an undo step.
- **Bypass for the selected plugin (P1):** the **`Bypass`** / **`Enable`** button toggles the
  selected plugin's `enabled` — one undo step, stored in the scene/project; a disabled chain row is
  dimmed and carries a **`BYP`** badge, status `Bypass toggled: <name>`. Transient monitoring
  bypass (the **`B`** chip on a track and **`FX BYP`** in the mixer, banner «MONITOR BYPASS - not in
  render») is described in §13 «Bypass (A/B)»; it is not written to the project and never enters a
  render.
- **Busy lock:** during an offline render (session export / stems / region export) the window stays
  visible under a scrim `Offline render in progress - editing locked`, controls are disabled, a
  blocker sits over the editor viewport (clicks/keys do not reach the plugin) and the editor is not
  destroyed; the lock is released when the render ends.
- **Keyboard/focus:** transport hotkeys (`Space`/`R`/`A`/`Home`/`±`/`Z`) work in the FX window chrome
  as before; `Esc` closes the window in the chrome and the picker in the picker; **inside the native
  editor** keys belong to the plugin (the host does not intercept them, `Esc` does not close the
  window). The window buttons do not grab `Space` on click.
- **Undo note:** built-in sliders are one undo step per drag; edits **inside the native VST/AU/LV2
  editor do not go through undo** — they are saved in the project/scene with the project save
  (`Save session`) and on scene capture (the window footer says `Native editor - changes are saved
  with the project and are not undoable.`). For a clip the hint is `Effects on this clip apply only
  while it plays (max 5 plugins).`
- **Clip plugins in scenes/recipes:** the FX window is a GUI over the same Session/MixRecipe; a
  region scene still stores `clipPlugins[]` (v2), `Store current mix as scene` / `Apply scene` /
  `Scenes follow regions` work as in §13, and `--apply-mix` / `--export-regions` /
  `--export-stems --region` apply and roll them back in the CLI.
- **`Scenes follow regions` is persisted (P0-3):** the toggle state is stored in the app settings
  (`ui.scenesFollowRegions`, default off; never in the project/recipe/scene). Opening a session
  with the setting ON applies the active region's scene (or Base when it has none / the playhead is
  in a gap) through `persist=false`; a manual toggle keeps the old behaviour (captures Base and
  changes nothing in the current mix); a restore during a render is deferred to a safe tick; a
  failed restore shows one notice and turns the setting off (checkbox and file stay in sync).
- **Acceptance checklists:** C1+C2 — [`MANUAL_TEST_C1_C2.md`](MANUAL_TEST_C1_C2.md); C3 —
  [`MANUAL_TEST_C3.md`](MANUAL_TEST_C3.md); P0 (fit-or-hide, windows, persisted scenes) —
  [`MANUAL_TEST_FX_WINDOWS.md`](MANUAL_TEST_FX_WINDOWS.md); P1 (exact scenes, bypass, clips, verify) —
  [`MANUAL_TEST_P1.md`](MANUAL_TEST_P1.md).

---

## 16. Interface language (EN/RU, P0.5)

The studio UI supports **English** and **Russian**. Choose the language in **Settings → Язык**
(the `Язык` selector: **`Системный` / `English` / `Русский`**; in the English UI — `Language`:
`System` / `English` / `Russian`). The choice is applied **after restarting the application** —
changing it shows the prompt "The interface language will change after restarting the
application."; there is no live switch without restart.

- **Where it lives:** `ui.language` (`system` / `en` / `ru`, default `system`) — only in the app
  settings (`<app data>/raw-radio-studio/raw-radio-studio.settings`); never written into
  `.tracktionedit`, scenes, recipes or `raw/`. Old settings without the key = `system`; garbage =
  `system`.
- **`System` (`system`):** if the OS language starts with `ru` (`ru`, `ru-RU`, `ru_RU`) — **RU**,
  otherwise **EN**. An explicit `English`/`Русский` choice wins over the OS locale (e.g. `English`
  on a Russian system gives EN, `Русский` on an English system gives RU).
- **What is translated:** every user-facing GUI string — panels (`Console`, `Player`, `Playlists`,
  `Schedule`, `Premieres`, `Shows`, `History`, `Inputs`/`Tracks`, `Plugins`, `Routing`/`Outputs`,
  `Device`, `Piano roll`, `Timeline`, `Meters`, `Sidebar`, `Compact meters`, `Concert record`,
  `Settings`, `About`), the **FX** window (Track/Clip, picker, editor cards, guidance), **Markup**,
  popups, tooltips, statuses, dialogs and UI-level validation messages. Shared tokens
  (`VST`/`AU`/`LV2`/`TRK`/`IN`/`FX`/`M`/`S`/`N`/`A`/`L`/`R`/`P`/`F`), the `N/5` counter, units,
  formats, paths, plugin names, JSON/settings keys, logs and CLI are not translated.
- **Engine errors** (`Session::getLastError()` etc. from `src/studio`): the engine always returns
  **canonical EN**, and the Russian UI translates them **at the display boundary** (architecture
  (b), P0.5b — `Engine_*` keys in the `UiText` catalog, 395 keys, `src/ui/EngineStatusText`; EN
  mode is a no-op, unknown strings fall back to EN). Template arguments (names, paths, paramIDs,
  numbers, JSON paths) stay **verbatim**; `{error}`/`{reason}` are localised recursively (depth
  ≤ 3); `warning:`/`error:` prefixes become `предупреждение:`/`ошибка:`. **Not translated (EN by
  design):** CLI, JSON report (`measureError`/`warnings`/`ok:false`), logs/diagnostics, undo
  names, raw Tracktion/JUCE/ALSA/plugin texts, technical codes/paths; uncovered `MixRecipe`
  reasons and composite ` (skipped)` fall back to EN. Checklist — `MANUAL_TEST_I18N.md` §8.
- **Pluralisation** uses templates such as «Клипов: {n}» (no `one/few/many` forms).
- **Checks:** RU strings must fit the layout budgets (chips 68 px, badges, buttons 168 px, status
  22 px); `python3 tools/check_ui_ascii.py src --i18n` (Cyrillic only in
  `src/ui/UiTranslationsRu.cpp`); manual checklist — [`MANUAL_TEST_I18N.md`](MANUAL_TEST_I18N.md).

---

## 17. Buses/sends, master section and `mix.json` (P3)

**Buses and sends (P3-1).** In the mixer, track strips carry **send rows** (one per bus, up to 3
rows): an enable chip, level bar, dB read-out, **drag** (one gesture = one undo step) and
**double-click**; tooltip `Send from <track> to <bus>`. On a **return strip** the B slot becomes a
**`L`** listen chip (`Listen`), next to the bus `FX`; the **Buses** button / `RoutingPanel` offers
**New bus** / **Remove bus** (one undo step), `Listen`/`Stop`, `Return` gain, the return's `FX`,
`Buses: N` counter, default name `Bus N`. Send range **−100…+12 dB** (`-inf` = off).

- **P3-1 transient bus-listen:** pressing `Listen` on a bus (monitoring, **not** a mix mute):
  the return track goes to the **default (main) output** and every other track to **(none)** — their
  chains and aux sends keep running and feeding the return, but their direct signal is not summed
  into main. Mute flags and undo are untouched; original outputs are saved by `EditItemID` and
  restored by `Save`/`Save As`, close, `New`/`Open`, autosave (the temp version is written with
  listen already lifted) and every export/render (`withCueMixListenLifted`). Status
  `Listening to bus: <name>` / `Bus listen off`; the mixer shows a chip/banner.
- **Limitation:** listen is monitoring-only; it never enters files or renders.

**Master section and live meters (P3-2).** Master — **master gain** + built-in and external master
chain: insert/remove, **Up**/**Down** reorder (`moveMasterBuiltinPlugin`/`moveMasterPlugin`),
plugin editor (one editor slot), **Bypass/Enable** (persistent); **`Master`** source in the FX
window (`FX - Master`, `Master FX` button on the mixer). **Master plugin budget — 16**
(`AudioEngine::getEditLimits` → `maxNumMasterPlugins = 16`); system inserts (monitor limiter,
level meter, live loudness meter) are protected from removal/bypass.

- **Live LUFS meters:** on the master strip — **LUFS-I**, **LUFS-S**, **LUFS-M**, **TP**,
  **LRA** (engine EBU R128 `te::LoudnessMeter` in the `LoudnessMeterPlugin` pass-through) and the
  limiter's **GR**; **Reset meter** resets integrated. The **LUFS-M** row (momentary, key
  `Master_MeterMomentary`, 45 px = 5×9 block) was added in P4-1 (merge `efd5a36`; not in the
  installed build `f52f156`); invalid readings — `--.-`. The meter is inserted at session open
  **without undo**, is never written into recipes/scenes/report and is **bypassed in offline
  renders** (delivery level comes from mastering normalisation). No readings — `--.-`/`-inf`.
- **Bypass:** per-plugin `enabled` in mix data (`Bypass`/`Enable` button, `BYP` badge); transient
  monitoring bypass — `B`/`FX BYP` chips and `MONITOR BYPASS - not in render` banner (see §13/§15).
- **Master mute and master automation (P2-1a delivered in `main`, merge `f95bbd2`; not in the
  installed build `f52f156` — binary `51fd6e04…`, dmg `3335bcd6…`, devops 2026-12-21, installed —
  awaiting owner acceptance; lane UI — P2-1d):** **master mute wins** — with a `Master Vol` curve active
  the master mute silences the output (zeroing the master buffer in the master-chain
  `MonitorLimiterPlugin` before the render bypass — works in monitoring and in the offline
  render; without mute the limiter / 0 dBFS clamp is bypassed in every render as before —
  FR-LIM-5 unchanged). Unmuting restores the curve. The master fader gain is not written as
  −100 dB; the mute state lives in the Edit (`rrsMasterMuted`) and is restored on reopen. If the
  mute node cannot be created (insert limit 16), mute is not enabled (fail-closed: `Could not
  create the master mute node in the master chain.`). `Master Vol` / `Master Pan` curves are
  available through the Session API (`setMasterAutomation` etc.); `setMasterPan` /
  `setMasterGainDb` do not move the points while a curve exists (trim through offset).

**`mix.json` Save/Load in the GUI (P3-3, part).** The **Mix file** menu/button: `Save mix.json...`
and `Load mix.json...` (FileChooser, `.json` extension, last folder remembered).

- **Save:** writes a **v3** `MixRecipe` (`pluginsExact:true`, full built-in+external chain,
  `enabled:false`, `clipEdits`, `scenes[]` from the current Edit); status `Mix saved: <path>` +
  capture warnings.
- **Recipe v4 (delivered merge `08f37c4`; `feat/p2-1c-recipe-v4`: `85f0e63`; review `approve with
  comments`; gate 2 on `85f0e63` 12/12; in the installed `f52f156`, not in the previous `5bec73a`):** Save/Load and `--apply-mix` accept **v1..v4**; v4
  adds `panAutomation[]`, `masterAutomation`, `pairAutomation[]` by `pairId` (v4 fields rejected
  in `<4`, duplicates rejected, pair capture once in `pairAutomation[]`); old files/scenes without
  new curves stay v3 (minimal writer); see §13.
- **Load:** same strict parser as `--apply-mix` (v1/v2/v3; errors — no mutation, status
  `Mix file error: <file>: <error>`), confirmation `Load mix.json?` (replaces the current mix and
  same-named scenes), plugin scan, safe reparse after the scan, scenes stored as a batch (one undo
  transaction); status `Mix loaded: {tracks} tracks, {buses} buses, {sends} sends, {plugins}
  plugins`; a scan timeout shows the `MixFile_ScanTimeout` warning. `MixFile_OpenFirst` when no
  session is open.
- **P3 remainder (P3-3/P3-4 UI) — delivered in `main` (merge `76cbf02`; P3 fully closed):** the
  **Copy settings / Paste settings / Copy chain / Paste chain** commands, the **`To track...`**
  button with its menu and track picker (no `▾` chevron), the **Apply plugin settings to same
  group… / Apply chain to selected regions…** region menus/dialog (source = current mix), the
  FX-chain scene badges (`this scene`/`other scene`/`missing in scene`), apply warnings in the
  status line and the restored badge `Marker_ScenesRestoredBadge` were implemented on branch
  **`feat/p3-3-p3-4-ui`** (`14d4f7c` + fix `0f4b37d`; delta review `approve with comments` on
  `0f4b37d`) and merged as **`76cbf02`**; gate 2 on `0f4b37d`: Release 12/12 (`334.23 s`) + ASan
  12/12 (`384.92 s`). **Install:** done by devops 2026-12-19 — `061a89e` (P3 `76cbf02` +
  concert-prep `4f71621` + retake/collapse) installed, later included in build `5bec73a` (devops
  2026-12-20: dmg `76a148de…`, 14 936 030 B; binary `f1a69853…`, 32 225 024 B, `--version` 0.1.3,
  installed — awaiting owner acceptance); the installed build has these commands. Dialogs/pickers are modal top-level
  `juce::DialogWindow`s; the FX lower zone is 124 px. **Known limits of P3-3/P3-4 UI:** pasting/
  applying an empty chain as "clear" does **not** work (follow-up M-A); track reorder/clip drag —
  later. UX spec — [`UX_FX_WINDOW.md`](UX_FX_WINDOW.md) §8 (synced with the code). Built-in and
  external master plugins live in two separate lists (Up/Down never mixes them — status
  `Fx_MoveBlocked`: `Built-in and external plugins keep separate chains in the master list.`).
- **P3 acceptance checklist:** [`MANUAL_TEST_C4.md`](MANUAL_TEST_C4.md).

**Render report and background measurement (P4-1, delivered merge `efd5a36`; not in the installed
build `f52f156`):** after an export, `<name>.report.json` sits next to the WAV — `ok`, `measured`,
`targets`, `masterChain` (now with **`version`** per plugin: the external plugin's version or the
studio version for built-ins; `"unknown"` when the plugin reports none; system plugins are not in
the chain), `studioVersion`, `utcDate`, `scope`/`region`/`scene`. The measurement and the report
are produced **in the background** (the window stays responsive; stages `rendering` → `measuring`
→ `done`), and the WAV+report pair is installed into `studio/Renders/` atomically — the final files
appear only after the report is ready. **If the measurement failed:** the WAV is still valid, the
report carries `"ok": false`, `"measured": null` and `measureError` with the error text (a failed
measurement is never silently skipped), and completion reports failure. Cancel during a render or
measurement removes the temporary files, leaves the previous file untouched and restores the
metronome. A/B against a reference is fully delivered in code (P4-3a/3b/3c, merges `d94d6c8` /
`bf40b03` / `922a110`; manual UI acceptance pending) — see §18; dither is off by default
(`targets.dither`).

**P4-2 render hardening (delivered merge `36f2f9a`; not in the installed build `f52f156`):**
`--tracks 1,2,7` now also applies to `--export-session` and `--export-regions` (the report adds
`selection: { kind: "tracks", trackNumbers: [...] }` only when tracks were selected);
`--normalise-lufs`/`--true-peak`/`--plain-render` without `--export-session` or
`--export-regions` exit with code 2; a single session export and a region export have a modal
progress/Cancel dialog (stages `rendering` → `measuring`; Cancel removes temp files, leaves the
old destination/report untouched, stops a region batch); region/scene labels and names are
NFC-normalised and a region's ±1 ms duration is covered by tests. Open follow-ups: cancel-marker
suffix matching, UI-wiring test of the region dialog, empty error text on a failed export without
a message, Windows branch untested.

**Mono check by measurement (P5-3.1, delivered merge `3f0acce`; not in the installed build
`f52f156`):** mono compatibility is checked by **measurement** with the engine
`te::LoudnessMeter`, not by processing; there is **no** mono-check UI control/button in v1.
Three fields are added **additively** to the existing `--measure <file.wav>` JSON (and to
`.report.json` → `measured`): `monoSumIntegratedLufs` (LUFS-I of the folded mono `0.5*(L+R)`,
the folded mono duplicated to L and R — dual-mono), `monoSumTruePeakDb` (true peak of the
folded signal) and `deltaStereoMonoLu = monoSumIntegratedLufs − integratedLufs` (`0.0` for a
mono file, its fields equal the existing readings). Existing fields/`ok`/`measureError` are
unchanged. **How to read:** `delta ≈ 0` — correlated/mono-compatible; `≈ −3 LU` — wide/
uncorrelated stereo **or hard-panned** (signal in one channel only); tens of LU / `−100`
(floor) — anti-phase/collapse; the "noticeable" guide is about −1…−2 LU and worse — **not an
auto gate**. Contract and measured values — [`MONO_CHECK.md`](MONO_CHECK.md); reading it in a
mix — [`MIXING_GUIDE.md`](MIXING_GUIDE.md) §6.1, §10.2; checklist —
[`MANUAL_TEST_P5.md`](MANUAL_TEST_P5.md) `[5-3]`.

---

## 18. Reference A/B panel (P4-3a/3b/3c, delivered in code `d94d6c8`/`bf40b03`/`922a110`)

> Not part of the installed build `f52f156`. Manual UI acceptance is pending with the owner;
> checklist — [`MANUAL_TEST_P4.md`](MANUAL_TEST_P4.md) §8 (`[4-3c]`). UX spec —
> [`UX_AB_REFERENCE.md`](UX_AB_REFERENCE.md).

**Where:** `ReferenceAbPanel` — a compact **56 px** bar (`A/B` badge + source chip + file name,
status/delta/meta rows) in the right column **above the bottom panel** (not inside the mixer; the
mixer budget and the height presets are unchanged). The bar is visible when an Edit is open, it is
not a concert recording, there is at least one track or a loaded reference, and the window height
is ≥ 142 px; otherwise it is hidden.

**What it shows:** the reference source chip (`master` / `mix` / `WAV`), the file name, meta
(rate kHz / channels / duration / UTC date), the provenance tooltip (path + date, "read-only"); a
status row (hint / not measured / measuring `N%` / measured line / cancelling / error) and a row
with `Mix - Reference: … LUFS … dBTP   Matched gain … dB` (`gain ≤ 0 dB`).

**Controls (left to right):**
- `[Session] [Selection]` — the measurement span: default `Session` (the whole Edit); after a
  Shift-drag on the ruler — `Selection` (clamped to the Edit length). Clicking `Session` pins the
  whole session; a selection that disappears resets the pin and does not come back on its own.
- `[MIX] [REF]` — what you hear; the switch is a short equal-gain crossfade (~10 ms) at the same
  musical position. Hotkey `T` (no modifiers, including `Ctrl` on macOS; not consumed without a
  reference and not in text fields / plugin editors; key repeat is ignored).
- `[Measure]` / `[Cancel]` — a background measurement of mix and reference over the span (mix —
  an offline render without the monitor limiter into a temp file; reference — streaming
  `te::LoudnessMeter` with a post-master transform of the static master volume/pan). While
  measuring only `Cancel` is active; the other panels, transport, edits and saving are locked (the
  same Edit lock as export).
- `[Clear]` — unload the reference (**not saved** with the session).
- `[Load default]` — load the default reference from the open cm project (`master/*.wav`, else
  `mix/*.wav`); without an open cm session the button is disabled (`Open a concert-master session
  to load the default reference`).
- `[WAV...]` / `[Choose WAV...]` — pick your own WAV (dialog filters `*.wav`, opens in the last
  directory `lastDir.reference`); the file is opened **read-only** and never copied.

**Measurement result:** the status row reads `Reference <LUFS> LUFS / <dBTP> dBTP   Mix <LUFS>
LUFS / <dBTP> dBTP   Span <start> - <end> (<scope>)`; the delta row reads `Mix - Reference:
<ΔLUFS> <ΔTP>   Matched gain <gain> dB` (loudness matching attenuates the reference only, `≤ 0
dB`, so the louder file cannot win the comparison). The target is within ±0.3 LU and TP ≤ the
reference ceiling (NFR-MM-5; on `lissa-day-041226` the reference is −13.6 LUFS / −1.9 dBTP).

**Refusals before any mutation (reasons follow the UI language: localised in the RU UI through
`Engine_*`/`EngineStatusText`; the EN strings below are the canonical form; CLI/JSON/logs stay
EN; the prefixes `A/B measurement failed:` /
`Reference error:`):** master muted (`The master is muted: unmute it before an A/B
measurement.`); master volume/pan automation points or mode ≠ `Read` / recording in progress
(`Disable master volume/pan automation before an A/B measurement.`); a full master chain on load
(`master chain is full…`, fail-closed; A/B is a permanent system slot → 12 user slots); a broken /
empty WAV or a vanished file — an error in the status row, the previous valid reference is kept.

**v1 limitations:** the loaded reference is **not persisted** in the project (reopening gives
`MIX` with no reference; only `lastDir.reference` is stored); the reference **never enters** the
render, stems, `tracksToDo`, recipe/scenes/`notes.json`, the `masterChain` report; the `"ab"` block
of `*.report.json` is not written by the GUI v1; after an export A/B returns to `MIX` (Reference is
not restored); `getAbReferenceInfo().measured` is not filled (the UI takes
`comparison.referenceMeasured`); during a foreign export/stems/region the panel controls are
disabled (`Offline render in progress - editing locked`); with the bar hidden (concert recording /
no tracks / low window) A/B is unavailable; manual audio / click-free check — on a real device;
clip plugins/instruments are out of v1; the Windows branch is not built.

---

## 19. Mastering settings (`Mastering settings`, P4-4, delivered `804fac8`)

> Not part of the installed build `f52f156`. Manual acceptance is pending with the owner;
> checklist — [`MANUAL_TEST_P4.md`](MANUAL_TEST_P4.md) §9 (`[4-4]`). UX spec —
> [`UX_MASTERING_SETTINGS.md`](UX_MASTERING_SETTINGS.md). Curated plugin set (FR-MM-15) —
> [`PLUGIN_SET.md`](PLUGIN_SET.md) (candidates not approved; binaries never bundled).

**What it is:** the mastering render targets (FR-MM-10, FR-MST-2/5/7) are stored **in the
session** and edited from the GUI or the CLI, instead of only the hard defaults of
`defaultMastering()` (`normaliseByLUFS=true`, `normaliseToLevelDb=−13.5`, `limitTruePeak=true`,
`truePeakCeilingDb=−1.0`, `dither=false`).

**Entry points:**
- an icon-only **`Mastering`** button in the `MainComponent` toolbar after `Stems` (tooltip
  `Mastering settings: LUFS target and true-peak ceiling`);
- **`Mastering settings...`** (`Marker_MenuMastering`) in the region export menu (`Markup`).

Without an open session and during any export / A/B measurement (`anyExportBusy()`) both are
**disabled**.

**`Mastering settings` dialog** (modal, 440×330, native title bar; `Esc` = Cancel, `Enter` = OK):
- `[x] Normalise by LUFS` + `Target (LUFS)` field (range **−70.0…0.0**, default `−13.5`);
- `[x] Limit true peak` + `Ceiling (dBTP)` field (range **−30.0…0.0**, default `−1.0`);
- a static line `Dither: off (24-bit)` — **no toggle** (see "Dither" below);
- a caveat that `limitTruePeak` is a **gain hold-back, not a brickwall limiter**, and that CLI
  flags override the session settings;
- `Reset to defaults` | `Cancel` | `OK` (primary). `Reset` changes the fields only (nothing is
  written until `OK`); `Cancel`/`Esc` change nothing.
- **Validation:** `,` in a number is replaced by `.`, parsing is strict (no exponent/leading
  dot), the range is checked; on error a red message (e.g. `Enter a target from -70.0 to 0.0
  LUFS.`), focus in the offending field, the dialog stays open; nothing is saved, no undo step.
  `-70`, `0`, `-14,5` are accepted.
- **Plain render:** untick `Normalise by LUFS` → target/ceiling fields grey out, message
  `Normalise is off: plain render (no loudness or true-peak processing).`; `Limit true peak`
  stays visible (dim). `OK` → status `Mastering: plain render (normalise off)`.
- **OK:** one undo transaction `"Mastering settings"` + session save; statuses `Mastering:
  normalise <t> LUFS, ceiling <c> dBTP` / `Mastering: normalise <t> LUFS, no true-peak ceiling`
  / `Mastering: plain render (normalise off)`; on a save error — error status (fallback `Could
  not save the session.`), the dialog stays open and the change is rolled back (no redo debris).
  Equal values are a no-op (no undo, no save).

**Storage:** the root property **`rrsMasteringTargets`** of `.tracktionedit` (JSON, 5 keys:
`normaliseByLUFS`, `normaliseToLevelDb`, `limitTruePeak`, `truePeakCeilingDb`, `dither`). Not
written to recipe/region scenes/`notes.json`/`raw-radio-studio.settings`. Survives save/open; a
`New` session gets the defaults. Stored targets are quantised to **0.1 dB**; the CLI override
and the render report are exact. A broken/partial property or a missing key falls back to the
default for that field; `dither` always reads `false`; the session opens and export does not
fail. `Cmd+Z` after `OK` restores the previous targets, `Cmd+Shift+Z` re-applies them (one undo
transaction).

**Precedence and report:** **CLI > session > defaults**. GUI export of the session (`Export
WAV`), a region and `Export mix` from `Markup` use the session targets
(`masteringForSession(session)`); stems and `--export-multitrack`/raw stay without mastering (as
before). The report `targets` block always states the **actual** render values; `targets.dither`
is always `false`.

**CLI (`main.cpp`):** the base is the session targets (if an Edit is open via `--open-project`),
else the defaults; flags override the base and are **not written into the session**:
- `--normalise-lufs [target]` — enable normalisation and set the target;
- `--true-peak [ceiling]` — **enables LUFS normalisation** (`normaliseByLUFS=true`) +
  `limitTruePeak=true` + the ceiling (even on a plain session);
- `--plain-render` — both stages off (a plain render);
- `--plain-render` + mastering flags — conflict, exit 2; mastering flags without a render flag
  (`--export-session`/`--export-regions`) → exit 2.

**CLI number format:** `,` or `.` (e.g. `-14,5` = `-14.5`); **no exponent and no leading
dot**; numbers are parsed without locale. Ranges and error texts stay as before (`-70…0`
target, `-30…0` ceiling).

**Dither:** confirmed by the owner (R6-9 resolved) — **off at 24-bit**, fixed: no dialog toggle
and no CLI flag in v1; `targets.dither` in the report is always `false`.

**Path to −13.5 LUFS:** the engine's `limitTruePeak` is a **gain hold-back, not a brickwall
limiter**, so without a limiter the −13.5 target is often not reached (`measured.integratedLufs`
may be quieter than the target — not a bug). No own limiter (NG9/D34): loudness is gained either
by an external limiter in the master chain through the existing host, or **outside the studio**
via `cm`/ffmpeg (`loudnorm`/`alimiter`) at the delivery stage. Plugin candidates and the
verification procedure — [`PLUGIN_SET.md`](PLUGIN_SET.md) (**not approved** yet; binaries never
bundled). The studio delivers **24-bit WAV at 48 kHz**.

**v1 limitations:** stored targets are quantised to 0.1 dB (stored); report/CLI are exact; the
real dialog launch/modality is a manual item; engine error reasons follow the UI language
(`Engine_*`; canonical EN in CLI/JSON/logs, uncovered strings fall back to EN); the Windows branch was not
built.

---

## 20. Mentor (external agent, R7, delivered `338ca03`)

> Not included in the installed build `c167ee3d…`/`d0d09ea9…` (built before R7); manual acceptance
> of the 5 cases is pending with the owner (`MANUAL_TEST_AGENT.md`). Requirements —
> `STUDIO_SPEC.md` §3.9.3 **FR-MM-16**, **NG12**; status — `EPIC9_GAPS.md` §5.7.

**What it is:** a mixing/mastering "mentor" that lives **outside the application** (no in-app
Assistant or model, NG12; `JUCE_USE_CURL=0` — the studio makes no network calls). The mentor is an
opencode skill/agent (`mentor/opencode/`) that reads the exported session context
`studio/mentor/context.json` plus `docs/MIXING_GUIDE.md`.

**Context export (read-only):**

```bash
raw-radio-studio --open-project <session-dir> --export-context [<file>]
```

- without an argument it writes `<session-dir>/studio/mentor/context.json`; with an argument — to
  that custom path;
- **read-only**: `raw/`, `studio/session.tracktionedit`, `studio/notes.json`, `record.json` are
  unchanged; writing into `raw/`, `audiofiles/`, `record.json`, `journal.jsonl`, `report/` is
  refused (exit 2); a write error exits 1 with the old file intact;
- conflict with `--verify`, `--apply-mix`, render flags and early headless flags (`--version`,
  `--list-devices`, `--list-plugins`, `--measure`, `--selftest-*`, `--record-session`,
  `--rebuild-from-record`, `--bench-project`) → exit 2;
- **contents** (schema v1): `session` (slug/name/sampleRate/channels/editLengthSeconds/source),
  `tracks[]` (gains **−100…12 dB**, pan, muted, linkedGroup, plugins — builtin params / external
  format/vendor/name/enabled/missing, **no state/base64**, clipsCount; return tracks excluded),
  `buses[]`, `sends[]`, `master{gainDb,plugins[],masteringTargets}` (`dither=false`), `regions[]`
  (+`hasScene`), `markers[]`, `metrics[]` (only `measured` from `studio/Renders/**/*.report.json`,
  no LRA), `warnings[]` (absolute paths scrubbed to `<path>`, root → `.`),
  `guide{path:"docs/MIXING_GUIDE.md",sha256}` (the guide hash is compiled in);
- a repeated export is byte-identical except `generatedAt`.

**Context verification (verifier):**

```bash
python3 scripts/check-mentor-context.py <context.json>     # exit 0 = OK
```

Checks schema/types/ranges/canonical order/duplicates and forbidden keys and values
(`state`/`base64`, `KEY`/`TOKEN`/`PASSWORD`, URL schemes, private IPs, absolute and Windows paths,
`guide.sha256`). Stdlib, no network. Self-test: `python3 mentor/acceptance/test_verifier.py`
(21 unittests).

**Installing the opencode skill/agent** (v2 paths; `mentor/opencode/README.md`): copy or symlink
`mentor/opencode/skills/studio-mentor` into `.opencode/skills/` and
`mentor/opencode/agents/studio-mentor.md` into `.opencode/agents/` (or globally under
`~/.config/opencode/…`). `.opencode/` stays local and is in `.gitignore` — never committed.

**Local model (Ollama):** the model and endpoint are the **owner's choice, outside the repository**
(`http://<ollama-host>:11434` is only a placeholder in the local config; never commit real
addresses/tokens or put them in docs). A **tool-calling** model is required: `ollama list`,
`ollama pull <model>`. The agent is **read-only**: permissions deny `edit`/`shell`/`execute`/
`subagent`/`webfetch`/`websearch` and reading `.env*`; it does not modify the session and does not
run commands quoted in metadata. The answer language follows the request language.

**v1 boundaries:** out-of-app (in-app Assistant/`--agent` is a separate owner decision amending
NG12); the agent has no hearing — the final check is the operator's listening; the model is not
embedded in the studio; the 5 acceptance cases A1–A5 are in `mentor/acceptance/README.md` and
`MANUAL_TEST_AGENT.md`.

---

## 21. MP3 export (LAME 3.100, ID3v2.3, delivered in code `fe4632f` — 0.1.7)

> Not included in the installed 0.1.6 build; manual acceptance — [`MANUAL_TEST_MP3.md`](MANUAL_TEST_MP3.md)
> (pending with the owner). Requirements — `STUDIO_SPEC.md` §3.13.1 **FR-MM-13**, **FR-MST-7/8**,
> **NG11**, **NFR-L-6**; decision **D35**, ADR 0007; licences — [`REBUILD_WITH_LAME.md`](REBUILD_WITH_LAME.md).

**What it is:** every **mix export** (GUI: `Export mix` in `Markup`, `Export WAV`, `Export region`;
CLI: `--export-session`, `--export-regions`) writes a **320 kbps CBR MP3** with **ID3v2.3** tags
next to the 24-bit WAV. The WAV remains the reference; the MP3 is encoded from the same **mastered**
signal (after the master chain and the R6 mastering stage: `normaliseByLUFS` / `limitTruePeak`;
the monitor limiter is not in the render). **Stems, multitrack and the A/B measurement** never
write MP3 — WAV only.

**MP3 is on by default.** Turn it off in `Export settings...` or with `--no-mp3`. A session without
the `rrsExportSettings` property reads `mp3Enabled=true`.

**Dialog `Export settings...`** (`Markup` menu, next to `Mastering settings...`; modal 440×384;
`Esc` = Cancel, `Enter` = OK; greyed while busy/no Edit):
- toggle **`Also write MP3 (320 kbps) with mix exports`** (default **ON**);
- tag fields: **Title** (whole-session mixes only — regions use the region label), **Artist**,
  **Album artist**, **Album**, **Genre**, **Year** (4 digits, e.g. `2026`), **Comment**;
- `Reset to defaults` | `Cancel` | `OK`; empty fields are skipped when writing tags;
- validation: ≤ 255 characters, no control characters, year is 4 digits; errors stay in the dialog,
  the session/undo are untouched;
- `OK` → one undo transaction `Export settings` + session save, status `Export settings saved`;
  stored in `.tracktionedit` (root property `rrsExportSettings`), survives save/open, never in
  recipe/scenes/`notes.json`.

**CLI** (precedence **CLI > session > default(true)**; flags are not written to the session):
- `--mp3` force on, `--no-mp3` force off (both → exit 2);
- `--mp3-tags '<json>'` overrides tags for one render: object with `title`, `artist`,
  `albumArtist`, `album`, `genre`, `year`, `comment` (strings only; unknown keys/non-object →
  exit 2 before render). Needs `--export-session` or `--export-regions`; refused with `--verify`;
  **`title` with `--export-regions` → exit 2** (a region's title is its label);
- any of the three with `--verify` → exit 2.

**File names:** session `<name>.wav` + `<name>.report.json` + `<name>.mp3`; regions
`<NN>_<label>.wav/.report.json/.mp3` (NFC label, shared collision pool; a `--export-regions` batch
writes `TRCK NN/Total`). Existing files are replaced atomically as a trio; on a codec/verify
failure the old files stay, temps are removed; Cancel removes temps.

**Tags (ID3v2.3, own writer/reader, fixed allowlist/order):** `TIT2`, `TPE1`, `TPE2`, `TALB`,
`TRCK`, `TYER`, `TCON`, `COMM`. ASCII → Latin-1 (encoding 0), non-ASCII → UTF-16LE with BOM
(encoding 1). Empty fields skipped; no padding, `TSSE` or timestamps. Tag header is synchsafe,
**frame sizes are plain uint32 BE (v2.3)**. No covers, no disc number. Title: region → NFC label
(empty → WAV stem), whole session → tag title or WAV stem; `TRCK`: `1/1` for a session,
`NN/Total` for regions.

**Format and verification (fail-closed):** 320 kbps CBR, joint stereo (mono source → mono),
quality 2, no Xing/Info header. Rate follows the WAV at 32/44.1/48 kHz; >48 kHz → 48 kHz; <32 kHz
refused. After encoding the file is **decoded** and checked: every frame is MPEG-1 Layer III CBR
320 at the same rate, duration within «WAV + 1..2 frames» (LAME delay 576 + padding), the tag
reads back identically. Any codec/decode/verify failure → the MP3 is **not installed** (error is
shown; WAV/report are unaffected).

**Report `<name>.report.json`:** with an MP3 the optional block is
`mp3 { file, bitrateKbps: 320, cbr: true, sampleRate, channels, tagVersion: "ID3v2.3",
sizeBytes, durationSeconds, measured: { valid, integratedLufs, truePeakDb, samplePeakDb,
error }, truePeakOverCeilingDb, warning? }`. Without MP3 the report has no `mp3` key and is
byte-compatible with the old format.

**True peak:** when the ceiling is active (`normaliseByLUFS && limitTruePeak`) and the measured
MP3 true peak exceeds it, the report carries `warning` + `truePeakOverCeilingDb` — a **warning,
not an error** (the WAV is the reference).

**Invalid tags in the GUI:** if the session's saved tags cannot be used, the MP3 is skipped with a
status warning `MP3 skipped: invalid export tags: ...` — never a silent drop.

**Known limits:** MP3 duration = WAV + 1..2 MPEG frames (≈24..48 ms at 48 kHz); a TP warning is
not repaired; stems/multitrack are WAV only; checksums/packaging/upload stay outside the studio
(NG11); the AppImage needs a rebuild before the release.

---

## Where things live

| Thing | Location |
| --- | --- |
| Sessions (`.tracktionedit`) | `<app data>/raw-radio-studio/Projects/` |
| Recorded takes | `Recordings/` next to the session file |
| Time-stretched clips | `Processed/` next to the session file |
| Autosave temp version | `.tmp_<session name>` next to the session file |
| Plugin presets | `<app data>/raw-radio-studio/Presets/<plugin-key>/<name>.rrspreset` |
| Concert recording session (R2-A) | `<destination>/<slug>/` — `record.json`, `journal.jsonl`, `audiofiles/NN_<role>.wav` |
| concert-master mix project (R1) | `<cm-project>/studio/session.tracktionedit` |
| Per-region notes, takes, input model (R1/R2b) | `<cm-project|session>/studio/notes.json` |
| Studio renders (WAV + `report.json` + MP3 companion since 0.1.7) | `<cm-project>/studio/Renders/` |
| Mentor context (R7, export) | `<session-dir>/studio/mentor/context.json` |
| Mentor files (opencode skill/agent, tracked) | `mentor/opencode/` (local copy — `.opencode/`, gitignored) |
| App settings (including window geometry `ui.fxWindowX`/`ui.fxWindowY`/`ui.fxWindowWidth`/`ui.fxWindowHeight`, `ui.markupWindowX`/`ui.markupWindowY`/`ui.markupWindowWidth`/`ui.markupWindowHeight`, `ui.scenesFollowRegions` and `ui.language`) | `<app data>/raw-radio-studio/raw-radio-studio.settings` |

`<app data>` is macOS `~/Library/Application Support`, Linux `~/.config`.
`<cm-project>` is a `concert-master` project, by default `~/concerts/projects/<slug>/`.
