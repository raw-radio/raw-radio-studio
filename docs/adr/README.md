# Architecture Decision Records

Each ADR here records **one** decision that is expensive to reverse, with its context, the rejected
alternatives and the consequences we accept.

- The **canonical decision register** is [`STUDIO_SPEC.md` §12](../STUDIO_SPEC.md#12-decisions-baseline-adr-style-table)
  (rows **D1…D35**). An ADR expands one or more D-rows; it never contradicts them. If they diverge,
  §12 wins and the ADR is corrected.
- Status values: **Proposed** / **Accepted** / **Superseded by ADR-nnnn**.
- File name: `NNNN-kebab-title.md`, numbered sequentially; numbers are never reused.

| ADR | Title | D-row | Status |
|-----|-------|-------|--------|
| [0001](0001-mixing-mastering-in-studio.md) | Mixing & mastering in the studio; giving up strict determinism for plugin-based processing | D26 | Accepted (owner) |
| [0002](0002-cm-session-import.md) | concert-master session import: read-only, file-based, markers → regions | D27 | Accepted (owner) |
| [0003](0003-native-recorder.md) | A native recorder inside the studio (not a supervisor over `cm-record`) | D29 | Accepted (owner) |
| [0004](0004-cm-compatible-recording-format.md) | cm-compatible recording format; RF64 from JUCE; verify/repair delegated | D30 | Accepted (owner) |
| [0005](0005-recorder-switch-gate.md) | Recorder switch gate: soak parity before live concerts | D31 | Accepted (owner) |
| [0006](0006-stereo-spread-and-own-plugins.md) | Stereo spread / width (Haas / doubler / widener) and own plugins as separate plugin projects | D34 | Accepted (owner) |
| [0007](0007-mp3-encoding-lame.md) | MP3 companion of mix renders: vendored LAME 3.100 as a separate shared lib, own ID3v2.3 writer, verified 320 kbps CBR | D35 (revises D28/NG11) | Accepted (owner) |

**ADR 0006** (Accepted, recorded 2026-12-24 for the owner decisions **D34 / FR-MM-17** of
2026-12-19): stereo spread / width and own plugins as separate plugin projects — the clarification
of NG9 / FR-MM-2 under **D34** ([`STUDIO_SPEC.md`](../STUDIO_SPEC.md) §12,
[`PLAN_STUDIO_LEVEL.md`](../PLAN_STUDIO_LEVEL.md) §5.5, [`MONO_CHECK.md`](../MONO_CHECK.md),
[`PLUGIN_SET.md`](../PLUGIN_SET.md)).

**ADR 0007** (Accepted, recorded 2026-12-27 for the owner decision **D35 / FR-MST-8** of
2026-12-27): MP3 companion of mix renders — vendored **LAME 3.100** encoder-only as a **separate
shared library** dynamically linked (LGPL, NFR-L-6), own deterministic **ID3v2.3** writer,
encoded from the mastered signal, 320 kbps CBR, decoded/frame-verified before install, default
on; revises D28/NG11 ([`STUDIO_SPEC.md`](../STUDIO_SPEC.md) §3.13, §4.7, §7.7, §12;
[`REBUILD_WITH_LAME.md`](../REBUILD_WITH_LAME.md), [`MANUAL_TEST_MP3.md`](../MANUAL_TEST_MP3.md)).

Requirement IDs introduced alongside these decisions live in
[§3.9](../STUDIO_SPEC.md#39-mixing--mastering-the-studio-as-the-mixmaster-host) (`FR-CM-*`,
`FR-MM-*`), [§3.10](../STUDIO_SPEC.md#310-concert-recording--native-recorder-r2-a-delivered-soak-gate-open) (`FR-CAP-*`),
[§4.8](../STUDIO_SPEC.md#48-mixing--mastering-responsiveness-sla) (`NFR-MM-*`) and
[§4.9](../STUDIO_SPEC.md#49-recording-soak-parity--gate) (`NFR-CAP-*`).
