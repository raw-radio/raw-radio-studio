# ADR 0003 — A native recorder inside the studio (not a supervisor over `cm-record`)

- **Status:** Accepted (owner decision)
- **Date:** 2026
- **Decision register:** [`STUDIO_SPEC.md` §12](../STUDIO_SPEC.md#12-decisions-baseline-adr-style-table), row **D29**
- **Requirements:** [FR-CAP-1…27](../STUDIO_SPEC.md#310-concert-recording--native-recorder-r2-a-delivered-soak-gate-open), [NFR-CAP-1…5](../STUDIO_SPEC.md#49-recording-soak-parity--gate)
- **Related:** [ADR 0004](0004-cm-compatible-recording-format.md) (format), [ADR 0005](0005-recorder-switch-gate.md) (gate), NG13, NG14, D23

## Context

`cm-record` (Rust, in the `concert-master` repository) is today's concert recorder: it opens all 18–32
channels of one device, writes append-only mono WAV/RF64 files, keeps an append-only
`journal.jsonl`, and ships `verify` / `repair`. It is proven in live use.

At the same time the studio already has the capture primitives it needs for 18–32 channels:

- one device opens **all** of its input channels (`AudioEngine`, `useDefaultInputChannels`);
- per-track **input mapping** with layouts and occupancy marks (`InputMapping.h`, `InputGrouping.h`);
- **no track-count limit**, and an N-channel interleaved writer is expressible;
- multitrack take recording and orphaned-take recovery already exist.

What it does **not** have is concert-grade durability: no preallocation, no disk guard, no fsync
policy tied to a journal, no channel-length equality check, and **no device-loss detection** — a
device change during a take is refused, but nothing notices a device that disappears, so the transport
keeps "recording" into nothing.

So the question was not "who can capture audio" (both can) but "how do we get a single application
for record → mix → master".

Three shapes were possible:

1. **Supervisor**: the studio spawns and watches `cm-record`, shows its status, and hands the finished
   directory to its own importer. Cheapest to build — the durability work is already done.
2. **Native recorder**: the studio owns the capture path in C++, writing the *same* on-disk format.
3. **Keep recording in `cm-record` forever** and never bring capture into the studio.

## Decision

- **The studio gets a native recorder** (D29, FR-CAP-*): its **own writer thread**, per-channel rings,
  18–32 mono channels, per-channel meters and arming, presets, a journal, and honest device-loss
  handling. It is **not** a supervisor: no child process, no orchestration, no second UI (NG13).
- The recorder is a **pipeline stage**, not a separate product: the session it writes is the session
  it later imports and mixes (one directory, one project, no hand-off step).
- Container work is **not** ours: JUCE's `WavAudioFormatWriter` already performs the RIFF → RF64
  switch (verified in the pinned tree), so there is no custom muxer ([ADR 0004](0004-cm-compatible-recording-format.md)).
- Durability is specified as **hard requirements**, not aspirations: preallocation, disk guard,
  journal + audio flushed together every ≤ 2 s, channel-length equality, device-loss auto-stop
  (FR-CAP-9…11, 20).
- Concert capture in this release is **straight-line**: no overdub, no punch-in, no loop-record (NG14).

## Consequences

**Positive**

- One application for the whole concert: arm on 18–32 channels, record, then keep working on the same
  session — no "record in product A, open in product B".
- The engineer's UI is the one they will mix in: same meters, same device handling, same presets.
- The format stays shared, so the mature Rust verifier remains the safety net
  ([ADR 0004](0004-cm-compatible-recording-format.md)).

**Negative / accepted price**

- **We own the durability path now** — and it is the highest-severity part of the product (risk
  [§10.13](../STUDIO_SPEC.md#1013-risk--the-native-recorder-is-less-proven-than-cm-record)). Hence the gate.
- **Two capture implementations exist** until `cm-record` is retired; format drift is a real risk
  (§10.14) and demands one pinned schema and joint releases.
- Real-time engineering budget moves from features to capture: rings, flush cadence, prealloc, error
  paths, and a hardware acceptance matrix.
- The recording workflow inherits the studio's constraints: **one device, one clock**, no aggregation
  (NFR-IO-1, FR-CAP-21).

## Alternatives considered

| Alternative | Why rejected |
|-------------|--------------|
| Supervisor over `cm-record` | Requires shipping/locating a Rust binary with the app, couples release cadence and process lifetime, duplicates the UI (two status models), and leaves the mix workflow tied to an external artefact. A crashed supervisor loses a live concert just as effectively. |
| Keep capture out of the studio | Perpetuates the export/hand-off seam the whole Epic 9 exists to remove, and keeps two device/arm UIs. |
| Own RF64 muxer | Unnecessary: JUCE already writes RF64 (see [ADR 0004](0004-cm-compatible-recording-format.md)); writing our own would add a second container implementation for zero gain. |
| Reuse the engine's take writer unchanged | TE flushes every 6 s and finalises headers ~1 Hz on the message thread; there is no journal, no preallocation and no device-loss stop — not a concert contract (FR-CAP-5/9/20). |
