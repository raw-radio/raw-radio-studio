# ADR 0005 — Recorder switch gate: soak parity before live concerts

- **Status:** Accepted (owner decision)
- **Date:** 2026
- **Decision register:** [`STUDIO_SPEC.md` §12](../STUDIO_SPEC.md#12-decisions-baseline-adr-style-table), row **D31**
- **Requirements:** [NFR-CAP-1…5](../STUDIO_SPEC.md#49-recording-soak-parity--gate)
- **Protocol:** [`docs/RECORDING_SOAK.md`](../RECORDING_SOAK.md)
- **Related:** [ADR 0003](0003-native-recorder.md), [ADR 0004](0004-cm-compatible-recording-format.md)

## Context

From [ADR 0003](0003-native-recorder.md) the studio gains a native recorder. It is new code on the
most dangerous path in the product: a multi-hour, 18–32-channel capture whose failure cannot be
undone. `cm-record` has that path already hardened (preallocation, disk guard, journal-driven
finalisation, `verify`/`repair`, concert mileage).

The tempting default — "ship it and use it, it's probably fine" — trades a rehearsal for a concert.
The alternative default — "never switch" — wastes the work the whole Epic 9 depends on.

## Decision

- **Live concerts are recorded with `cm-record` until the studio passes a soak-parity gate** (D31).
  Until then the studio recorder runs **training** sessions only — a deliberate *double path*: the
  studio writes in parallel, `cm-record` stays the production capture.
- **The gate is a fixed protocol, not a judgement call** (NFR-CAP-1…5):
  - **Soak A:** 2 h × 18 channels at 48 kHz/24-bit.
  - **Soak B:** 3 h × 32 channels (≈ 44 GiB written).
  - Both: **0 xruns**, **0 lost frames**, equal frame counts across channels, `cm-record verify`
    **exit 0**, `cm-record repair` (dry run) clean.
  - Plus a **`kill -9` drill**: re-open restores all channels with no loss beyond the last ≤ 2 s
    flush window, without external tools; `cm-record verify` then agrees.
- **RF64 is outside the gate:** a 3-hour session at 24-bit/48 kHz never crosses 4 GiB per file
  (≈ 8.28 h per channel). A separate **≥ 9 h drill** (one looped channel pair) covers the RF64 path
  and must be green before any long session is trusted.
- **After the gate:** the studio becomes the production recorder, `cm-record` the fallback;
  `cm-record`'s development is then limited to **reliability and diagnostics**, and its replacement
  happens gradually (per-concert decision, not a flag flip in one day).
- **Gate evidence is kept**: the signed-off `docs/RECORDING_SOAK.md` table plus the run artefacts
  (journal, `record-check.json`, logs) live with the release notes.

## Consequences

**Positive**

- No concert is the first real test of the new path.
- "Parity" is defined against the *other* implementation (`cm-record verify` is the judge), not
  against our own assumptions.
- A failed gate costs a rehearsal weekend, not a career's recordings.

**Negative / accepted**

- **Slower adoption:** the studio records training sessions it cannot yet rely on, and the team
  carries two capture paths until the gate is green.
- **Two long runs must be scheduled** on the reference machine with the real interface (2 h and 3 h,
  plus the 9 h RF64 drill) — machine time and engineer attention.
- **The gate can fail** on hardware we do not own yet (e.g. a 32-channel interface); the fallback is
  to keep `cm-record` in production, which is a perfectly acceptable outcome, just slower.

## Alternatives considered

| Alternative | Why rejected |
|-------------|--------------|
| Switch on feature completion | Feature-complete ≠ concert-proven; the first failure would be unrecoverable. |
| Switch on a short smoke test (e.g. 15 min) | A 15-minute run exercises none of the long-run failure modes (disk growth, fsync cadence, thermal, memory). |
| Never switch | Leaves recording in a separate product and keeps the hand-off seam Epic 9 exists to remove. |
| Gate on code review only | The failure mode is empirical (xruns, dropped frames, device loss), not reviewable. |
