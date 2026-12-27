# ADR 0001 — Mixing & mastering in the studio; giving up strict determinism

- **Status:** Accepted (owner decision)
- **Date:** 2026
- **Decision register:** [`STUDIO_SPEC.md` §12](../STUDIO_SPEC.md#12-decisions-baseline-adr-style-table), rows **D26** and **D28**
- **Requirements:** [FR-MM-1…16](../STUDIO_SPEC.md#393-mixing--mastering-requirements), [NFR-MM-1…5](../STUDIO_SPEC.md#48-mixing--mastering-responsiveness-sla)
- **Related:** [ADR 0002](0002-cm-session-import.md) (session import), NG9–NG12, D20, D23, NFR-L-5

## Context

The studio records concerts as multichannel sessions and, until now, mixed them outside this
project. Two products exist side by side:

- **`concert-master`** (`cm`) — the recorder and the **deterministic** reference pipeline:
  `cm-record` captures 18 channels at 48 kHz, `cm import` renders the timeline, and
  `cm mix` / `cm master` / `cm deliver` produce a reproducible mix, master and delivery chain
  (MP3 320 + ID3 + checksums). Its whole value proposition is that the same input produces the same
  output, bit for bit.
- **`raw-radio-studio`** (this project) — a tracking-first DAW built on Tracktion Engine + JUCE,
  with a plugin host (VST3 / LV2 opt-in / AU), editing, comping and WAV export.

The mix/master job then had three possible shapes:

1. **Keep mixing in an external DAW** (Reaper, FL Studio, Logic). Rejected: it reintroduces a
   second project format, a second set of plugin assumptions, a licence question (Logic is macOS-only
   and proprietary) and a workflow break — the engineer would export stems out of the recorder and
   lose the markers/roles the session was built with.
2. **Implement our own DSP** (EQ, compressor, gate, reverb, limiter) so that mixing is fully
   deterministic and reproducible. Rejected: this is a multi-year DSP/quality effort, it is exactly
   the "production feature creep" the product avoids (NG7), and the result would be worse than
   established free plugins. It would also make the determinism contract a permanent tax on every
   algorithm change.
3. **Host third-party plugins in this application and accept that mixes are "reproducible enough".**
   Chosen.

## Decision

- **`raw-radio-studio` is the studio's only mixing/mastering tool.** There is no
  "export to an external DAW" step in the workflow (FR-MM-1).
- **The project implements no mixing DSP.** EQ, compression, gating, reverb, saturation and limiting
  come from third-party **VST3 / LV2 (opt-in) / AU (macOS)** plugins in the existing in-process host
  (FR-MM-2, NG9). The single exception is the **engine's own** render-time LUFS normalisation and
  true-peak ceiling (FR-MM-10), which is a renderer feature, not project DSP.
- **"Mix as data", best effort** (FR-MM-3, NG10): the mix round-trips via `.tracktionedit` (including
  plugin states) plus a sidecar JSON for region notes/status. **Bit-exact or null-test
  reproducibility across plugin versions or CPUs is explicitly not promised.**
- **`concert-master` stays the deterministic reference.** `cm mix` / `cm master` / `cm deliver` are
  **frozen**: no new DSP features are added there. Their output is the A/B reference
  (measured **−13.6 LUFS / −1.9 dBTP** on the reference session) and the delivery/packaging chain.
- **Delivery from the studio is WAV canon** — 24-bit at the session rate (48 kHz), for the session, a
  region or per-track stems (FR-MM-13, D28). **Revised 2026-12-27 by D35 / [ADR 0007](0007-mp3-encoding-lame.md):**
  a mix render (session or region) also writes a verified **320 kbps CBR MP3 with ID3v2.3** next to
  the WAV by default (opt-out, FR-MST-8); stems/multitrack stay WAV only; checksums and distribution
  packages are still produced outside the application by the existing `cm`/ffmpeg CLI.

## Consequences

**Positive**

- One tool, one project format, one timeline: markers, regions and channel roles survive from
  recording into the mix — no stems-export round trip.
- No DSP codebase to maintain, review or make AGPL-clean; quality follows the curated plugin set
  instead of our algorithms (FR-MM-15).
- Determinism remains available exactly where it is needed (archive/reference), and only there.

**Negative / accepted price**

- **No audio-level regression testing of mixes.** Only the *project state* can be asserted in tests;
  a plugin update can change the sound of an old session (risk [§10.11](../STUDIO_SPEC.md#1011-risk--mixes-are-not-bit-exactly-reproducible)).
- **Sessions are not self-contained artefacts.** A mix is only reconstructible on a machine with the
  same plugins installed; a missing plugin degrades the mix ([§10.12](../STUDIO_SPEC.md#1012-risk--plugin-availability-and-licensing-on-the-mixmaster-path)).
- **In-process hosting** (D23) means a crashing plugin can take down the host during mixing. Scanning
  stays out-of-process; runtime isolation is a known non-goal.
- The studio inherits the plugin platforms' limits: VST2 and CLAP remain unsupported (D24, NG4), so a
  session built around such a plugin cannot be opened faithfully.

**Neutral**

- `cm` remains an independent product with its own release cadence; the studio depends only on the
  **file contract**, not on `cm`'s internals ([ADR 0002](0002-cm-session-import.md)).

## Alternatives considered

| Alternative | Why rejected |
|-------------|--------------|
| External DAW (Reaper / FL Studio / Logic) for the mix | Second project format, second plugin story, workflow break, proprietary/macOS-only options, licence questions. |
| Own DSP stack inside the studio | Years of work, quality risk, contradicts NG7; would permanently bind the determinism contract to our algorithms. |
| Strict determinism in the studio (freeze plugin versions, pin FP behaviour) | Cannot be enforced across third-party binaries and host OS/CPU; would block plugin updates entirely. |
| Keep MP3/ID3 in the studio | Rejected at the time (duplicates the pinned `cm`/ffmpeg chain; NG11). **Superseded for the MP3 companion by the owner decision D35 (2026-12-27, [ADR 0007](0007-mp3-encoding-lame.md)):** the studio encodes its own 320 kbps CBR companion with a vendored LAME shared lib and own ID3v2.3 writer; distribution/checksums stay outside. |
