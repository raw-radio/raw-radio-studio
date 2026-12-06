# ADR 0004 — cm-compatible recording format; RF64 from JUCE; verify/repair delegated

- **Status:** Accepted (owner decision)
- **Date:** 2026
- **Decision register:** [`STUDIO_SPEC.md` §12](../STUDIO_SPEC.md#12-decisions-baseline-adr-style-table), row **D30**
- **Requirements:** [FR-CAP-1…4](../STUDIO_SPEC.md#3102-session-format-on-disk-cm-compatible), [FR-CAP-7…15](../STUDIO_SPEC.md#3104-journal-crash-recovery-verifyrepair-delegation), NG15
- **Related:** [ADR 0002](0002-cm-session-import.md) (read side of the same contract), [ADR 0003](0003-native-recorder.md), [ADR 0005](0005-recorder-switch-gate.md)

## Context

`cm-record` writes a recording session as:

```
<root>/<slug>/
  record.json                 # v3 contract (channels, format, edits, journal summary…)
  journal.jsonl               # append-only, one JSON object per line
  audiofiles/NN_<role>.wav    # mono, one per channel, append-only
  logs/recorder-<UTC>.jsonl
```

The journal is the durability primitive: `header` (per-channel `file`, `dataOffset`, `frameBytes`),
periodic `frames` (cumulative frames/writtenBytes per channel plus a CRC32 of the block since the
last `frames`), `xrun` (with `lostFrames`/`estimated`/`source`), `warning`, `rf64.begin`/`rf64.commit`,
`stop`. `cm-record repair` derives lengths **only** from it.

If the studio is to record, it must either (a) invent its own format, or (b) write *this* format.

A related fact drove the container decision: **JUCE already implements RF64 writing**.
`WavAudioFormatWriter` writes a fixed-size header (`JUNK`/`ds64` placeholder) and rewrites it as
`RF64` once `bytesWritten >= 0x100000000`; the reader accepts RF64 as well
(`third_party/JUCE/modules/juce_audio_formats/codecs/juce_WavAudioFormat.cpp`). At 24-bit/48 kHz mono
the threshold is **≈ 8.28 h per channel**, so a 3-hour concert is plain WAV and a very long session
crosses over transparently.

The remaining studio-specific gap is `src/studio/WavRepair.cpp`: it detects RF64 and returns
`status = consistent` with `detail = "RF64 not handled"` — a file it did **not** examine is reported
as fine.

## Decision

- **One format, two writers** (D30): the studio writes exactly the `cm` layout — `record.json` **v3**,
  `journal.jsonl`, `audiofiles/NN_<role>.wav` — with cm's naming/sanitising rules (NFC,
  `sanitize_role`, 1..32, case-insensitive collision = session error). A session directory opens in
  either product (FR-CAP-1…4).
- **Schema conformance is enforced in CI** against a pinned `concert-master` `record.schema.json`
  revision (`additionalProperties: false`), so format drift fails a build, not a concert (FR-CAP-2).
- **Journal is byte-compatible**: same line-per-object JSON, same `kind` set
  (`header|frames|xrun|warning|rf64.begin|rf64.commit|stop`), same cumulative per-channel counters and
  CRC32, EN messages (FR-CAP-12). Audio **and** journal are flushed together every ≤ 2 s
  (FR-CAP-9).
- **RF64 is JUCE's job.** No custom muxer, no custom RF64 code (FR-CAP-7). Our requirement is that
  RF64 files are *written, reopened, finished and repaired* correctly — including in `WavRepair`,
  which must examine the 64-bit sizes and must never report an unexamined file as `consistent`
  (FR-CAP-8).
- **`verify`/`repair` are not reimplemented** (NG15, FR-CAP-14): the studio invokes the existing
  `cm-record verify <session>` / `cm-record repair <session>` and renders the JSON. Runtime crash
  *recovery* (finalise from the journal on open) is in-app, because it must work without extra
  tooling; deep verification and repair belong to the implementation that owns those semantics.
  A missing CLI is an explicit error, never a silent substitute.

## Consequences

**Positive**

- A session can be recorded in one product, verified in the other and mixed in either — the shared
  format is the integration, not an API.
- The mature Rust `verify`/`repair` (and its journal semantics) judge the new writer; we do not
  bootstrap a second correctness story for the most dangerous file path.
- No container code to maintain: RF64, `bext`, `fmt `-extensible layout come from JUCE/TE.

**Negative / accepted**

- **Coordination cost:** a format change is a two-repository change, with a pinned schema revision and
  a CI check that must be updated in lockstep (§10.14).
- The studio is bound to `cm`'s on-disk grammar, including its naming rules and its journal version —
  we cannot "improve" the format unilaterally.
- Invoking an external CLI means the studio has a **runtime dependency** on a `cm-record` binary for
  verify/repair; the gate (ADR 0005) makes that dependency deliberate.
- Until `WavRepair` handles RF64, long sessions are only as trustworthy as an external verify run.

## Alternatives considered

| Alternative | Why rejected |
|-------------|--------------|
| Own studio session format | Kills the "record here, verify/mix there" property, needs its own verifier, and leaves two archives of one concert. |
| Own RF64 writer | Redundant — JUCE writes RF64 already; a second muxer is pure risk. |
| Reimplement `verify`/`repair` in C++ | Duplicates frozen, tested semantics (`dataFrames` from the journal, tail-truncation rules) and creates two judges that will disagree. |
| Convert cm sessions instead of writing them | Conversion is a lossy, one-way step and doubles disk use during a concert. |
