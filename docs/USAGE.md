# Using raw-radio-studio

A short, task-oriented guide to the features that exist today. It uses the
**actual UI names** shown in the app (button labels, panel titles, tooltips).

All actions below are on the main window unless a panel is named. Sessions are
Tracktion Engine projects saved as `.tracktionedit` files; the default location
is the app's `Projects/` folder (see [Where things live](#where-things-live)).

> **Status: pre-alpha (v0.1.3). Epics 0–5 are delivered.** Menus and labels can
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

VST3 is always available; **LV2** is opt-in at build time; **AU** on macOS only.
VST2 is never shipped.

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

## 4. Routing

Click **Routing** in the action row (`headphones` icon) to open the
**Routing & Cue Mixes** panel. Pick the track in the track drop-down at the top;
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
appears in the routing track list marked **`(cue)`** and has its own output
drop-down so it can be routed to a separate hardware pair.

---

## 5. Cue mixes

A cue mix is a separate monitor mix for a performer (FR-MON-3/4), built as an
aux send/return.

1. Click **Routing**.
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
  clip boundaries, the playhead and the whole-second grid when it comes within
  ~6 px; a yellow line marks the boundary it will land on. **Hold `Alt`** during
  the drag to bypass snapping and place the edge freely.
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

## 10. Record a concert in the studio (planned)

> **Status: planned (Epic 9 stage R2) — not in the current build.** There is no 18–32-channel
> record panel, no per-channel meters, no presets, no `record.json`/`journal.jsonl`, no
> preallocation or disk guard, and no device-loss auto-stop. See `docs/STUDIO_SPEC.md` §3.10
> and [`adr/0003`](adr/0003-native-recorder.md)–[`0005`](adr/0005-recorder-switch-gate.md).

> **Until the soak gate passes, live concerts are recorded with `cm-record`.** The studio
> records training sessions; `cm-record` remains the production recorder. Protocol and pass
> criteria: [`RECORDING_SOAK.md`](RECORDING_SOAK.md).

The intended flow:

1. **Session.** New recording session → directory `~/concerts/<slug>/`; the studio creates
   `record.json` (v3), `journal.jsonl` and `audiofiles/NN_<role>.wav` (mono, 48 kHz/24-bit) —
   the same format `cm-record` writes, so the session opens there too.
2. **Channel preset.** Pick a preset (e.g. `band-18`): the ordered roles, names and inputs.
   Roles name the files (`NN_<role>.wav`, NFC; a case-insensitive collision is a session error).
3. **Channels and arming.** One track per channel (18–32), input mapping per track, arm per
   channel or "record all", a peak + clip meter per channel.
4. **Preflight.** 48 kHz, the device exposes every requested channel, the directory is writable,
   free space is sufficient (ETA shown). Better to refuse at the start than at hour two.
5. **Monitoring.** Inputs are audible while recording; monitor level is adjustable (the Epic 3
   cue mixes still apply). No overdub/punch-in in this release.
6. **Record.** Audio and the journal flush together at least every 2 s; overruns (`xrun`) and
   lost frames are counted and shown.
7. **Stop.** Every channel is finalised from the journal; channel lengths must agree.
8. **Verify with the external CLI:** `cm-record verify <session>` (deep check; repair via
   `cm-record repair`). The studio does not duplicate these — it shows their result.

> **No custom RF64 writer is needed:** JUCE switches a file to RF64 past 4 GiB itself
> (≈ 8.28 h per channel at 24-bit/48 kHz). The requirement is that such files open, continue
> and repair correctly.

---

## 11. Open a concert-master session and mix it (import delivered, mixing planned)

> **Status: session import is implemented (Epic 9 stage R1); the rest of the section is
> planned.** Opening a cm project or a bare recording root **read-only** works in the current
> build: toolbar action **Open concert session** (or headless
> `raw-radio-studio --open-project <dir> [--verify]`), one playback track per channel, markers and
> regions in the Edit, `*_l`/`*_r` link pairs, all state in `<project>/studio/`. **Not yet
> implemented:** drawing/hit-testing markers, the link-pair mixer UI, automation, the master plugin
> chain and the LUFS/true-peak render — see [`EPIC9_GAPS.md`](EPIC9_GAPS.md),
> `docs/STUDIO_SPEC.md` §3.9 and [`adr/0002`](adr/0002-cm-session-import.md). This section pins the
> intended workflow so it is not reinvented during implementation.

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
5. **Mix.** Processing is third-party plugins only (VST3, LV2 when built with the opt-in, AU on
   macOS): EQ, compressor, gate, reverb — no DSP of our own. Automation covers fader and pan
   with write-on-move. Meters are stereo (separate L/R).
6. **Master (planned).** Master plugin chain, then a render normalised by LUFS (default
   **−13.5 LUFS**) with a true-peak ceiling (**−1.0 dBTP**). A/B against the finished `cm`
   reference master (measured −13.6 LUFS / −1.9 dBTP on the reference session).
7. **Deliver.** The studio produces **24-bit WAV at 48 kHz**: session, region, selected-track
   stems. MP3 320 + ID3 + checksums are produced **outside** the studio by the `cm`/ffmpeg CLI.

> **Hard read-only rule.** The studio **never** writes into `record.json`, `audiofiles/`,
> `raw/`, `session.json`, `mix/`, `master/`, `delivery/` or `report/` — the recording session
> and the `cm` project stay untouched. All mix state lives only in `<project>/studio/`
> (`.tracktionedit`, `notes.json`, `Renders/`).

---

## Where things live

| Thing | Location |
| --- | --- |
| Sessions (`.tracktionedit`) | `<app data>/raw-radio-studio/Projects/` |
| Recorded takes | `Recordings/` next to the session file |
| Time-stretched clips | `Processed/` next to the session file |
| Autosave temp version | `.tmp_<session name>` next to the session file |
| Plugin presets | `<app data>/raw-radio-studio/Presets/<plugin-key>/<name>.rrspreset` |
| Concert recording session (planned) | `~/concerts/<slug>/` — `record.json`, `journal.jsonl`, `audiofiles/NN_<role>.wav` |
| concert-master mix project (planned) | `<cm-project>/studio/session.tracktionedit` |
| Per-region notes/status (planned) | `<cm-project>/studio/notes.json` |
| Studio renders (planned) | `<cm-project>/studio/Renders/` |

`<app data>` is macOS `~/Library/Application Support`, Linux `~/.config`.
`<cm-project>` is a `concert-master` project, by default `~/concerts/projects/<slug>/`.
