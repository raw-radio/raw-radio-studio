# ADR 0002 — concert-master session import: read-only, file-based, markers → regions

- **Status:** Accepted (owner decision)
- **Date:** 2026
- **Decision register:** [`STUDIO_SPEC.md` §12](../STUDIO_SPEC.md#12-decisions-baseline-adr-style-table), row **D27**
- **Requirements:** [FR-CM-1…7](../STUDIO_SPEC.md#392-concert-master-session-import-contract), FR-MM-4, FR-MM-5
- **Related:** [ADR 0001](0001-mixing-mastering-in-studio.md) (mix/master role), [§5.9](../STUDIO_SPEC.md#59-concert-master-session-import-delivered-epic-9-r1), NG1

## Context

A concert is recorded by `cm-record` into a **recording root** (`record.json` v3, `audiofiles/`,
`journal.jsonl`). `cm import --recording` then creates a **concert-master project** layout:

```
<cm-project>/
  session.json                  # project metadata (slug, concert title, …)
  raw/
    recording.json              # record.json snapshot (v3 as written, v2 stays v2)
    inputs.sha256               # whole-file hashes of the capture files
    tracks/<NN>_<role>.wav      # mono, one per channel, timeline-flattened by cm import
  mix/ master/ delivery/ report/ state/ cache/ _trash/
```

`record.json` v3 carries the musical structure the engineer marked up:

```json
"edits": {
  "markers": [
    {"id": "m-1", "kind": "point",  "frame": 1152000, "label": "Soundcheck"},
    {"id": "m-2", "kind": "region", "frame": 4800000, "endFrame": 9600000, "label": "Track 3"}
  ],
  "clips": [ … ]
}
```

Frames are **48 kHz sample positions** (the schema pins `sampleRate` to 48000 and the channel layout
to mono). Channels carry `index`, `role`, `name`, `hardwareInput`, `fileName` — so a stereo source
appears as two channels whose roles end in `_l` / `_r` (`room_l`+`room_r`, `board_l`+`board_r`).

The studio must open that session **without becoming a second owner of the recording**: the capture
artefacts are the archive of the performance, `cm` remains the deterministic reference
(ADR 0001), and both may be operated on the same shared project root.

## Decision

- **Read-only, file-based import.** The studio reads a cm project directory and **never writes into
  it**, except inside a single dedicated subdirectory: `<cm-project>/studio/` (FR-CM-3, FR-CM-4).
  There is no service, socket or HTTP coupling — the contract is files, so NG1 (no `raw-radio.ru`
  integration) is unaffected and both products keep independent release cadences.
- **Inputs:** `raw/recording.json` (the `record.json` **v3** snapshot — v2/v1 are out of scope),
  audio from `raw/tracks/<NN>_<role>.wav`, and `session.json` for read-only provenance display.
- **Audio is taken timeline-flattened.** `cm import` already rendered the v3 timeline into
  `raw/tracks/`, so the studio does **not** re-apply `edits.clips`; clips are read as provenance
  only. A clip-aware fallback for projects without `raw/tracks/` (`--audio` imports) is `[target]`
  and outside the first acceptance stage.
- **Markers become musical structure, not decoration.** `edits.markers[kind=point]` → engine markers
  at `frame / 48000` s; `edits.markers[kind=region]` → **named regions** spanning
  `frame`..`endFrame` with the label preserved (FR-CM-2). Because the session is 48 kHz and frames
  are integers, the mapping is exact.
- **A region is a scope, not just a highlight** (FR-MM-4): focus/solo, metering, A/B and render all
  evaluate over the region — that is the main reason the import preserves them.
- **A `*_l`/`*_r` role pair becomes a linked mono pair** (FR-CM-6, FR-MM-5): two mono tracks with one
  fader/pan/mute/solo/automation set. The name convention is the import *default* only; the pairing
  is explicit metadata afterwards, so renaming a track never silently re-pairs it.
- **Studio state lives in `studio/`**: `session.tracktionedit`, `notes.json` (per-region notes and
  status), `Renders/`. Re-opening a session opens the existing studio project; a newer marker set is
  offered as a **markers-only re-import**, never applied silently (FR-CM-5).

## Consequences

**Positive**

- The engineer starts a mix with the concert already cut into songs, no re-marking.
- The recording root and the cm project remain byte-identical artefacts; `cm` can still render its
  reference master and deliver from the same tree (the studio's own MP3 companion, FR-MST-8 / D35,
  is written next to the studio render — ADR 0007 — and does not change this contract).
- The contract is debuggable with `cat`, `jq` and a diff — no protocol to version.

**Negative / accepted**

- **Two-format reality:** `.tracktionedit` next to `record.json`. Nothing keeps them in sync
  automatically beyond the marker re-import offer; a mix may reference an older marker layout until
  the engineer accepts the re-import.
- **No clip editing on import.** If `cm` later changes the timeline (clips) after the studio project
  exists, the studio does not follow it; it follows markers only. Editing clips stays a manual act in
  either tool.
- The importer must tolerate `cm` project trees it did not create (missing `raw/tracks/`, unknown
  extras) and fail loudly rather than invent audio.
- `<cm-project>/studio/` is new real estate inside a foreign project: `cm prune` and `cm` clean-up
  rules must keep ignoring it (documented on the `cm` side).

## Alternatives considered

| Alternative | Why rejected |
|-------------|--------------|
| Live link over the `cm` HTTP/Studio API | Couples release cadences, requires both to be running, and makes the mix depend on a session that may be retired. Files are stable and inspectable. |
| Copy the session into a studio-only project folder | Duplicates media ownership, drifts from the archive, and makes "where is the mix?" ambiguous. |
| Write the mix back into the cm project (`mix/`) | Gives the studio write access to the deterministic pipeline's output territory, where `cm` is the owner; breaks the reference invariant. |
| Re-import `edits.clips` into Tracktion clips | `raw/tracks/` is already timeline-flattened; applying clips twice would double-trim. Kept as a `[target]` fallback only for un-rendered imports. |
| Ignore markers, let the engineer re-mark | Discards the main advantage of the pipeline; contradicts FR-MM-4 (region as scope). |
