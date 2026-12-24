# ADR 0006 — Stereo spread / width and own plugins as separate plugin projects

- **Status:** Accepted (owner decision)
- **Date:** 2026-12-24 (owner decisions **D34 / FR-MM-17** of 2026-12-19; recorded as ADR when P5
  starts)
- **Decision register:** [`STUDIO_SPEC.md` §12](../STUDIO_SPEC.md#12-decisions-baseline-adr-style-table), row **D34**
- **Requirements:** [FR-MM-17, FR-MM-2 / NG9, FR-MM-15](../STUDIO_SPEC.md#393-mixing--mastering-requirements),
  [NFR-L-5](../STUDIO_SPEC.md#47-licensing-compliance) (no plugin bundling)
- **Related:** [ADR 0001](0001-mixing-mastering-in-studio.md) (mixing & mastering in the studio;
  no own DSP in the core), [`docs/PLUGIN_SET.md`](../PLUGIN_SET.md),
  [`docs/MONO_CHECK.md`](../MONO_CHECK.md), [`docs/MIXING_GUIDE.md`](../MIXING_GUIDE.md) §6.1,
  [`docs/PLAN_STUDIO_LEVEL.md`](../PLAN_STUDIO_LEVEL.md) §5.5

## Context

Stereo spread / width (Haas delay / channel delay / doubler / widener) is needed as a
**universal** tool for any studio source — a single track or instrument, a group/bus, a bus-return
or the master. It is not tied to one instrument (solo guitar, drums, keys, backing vocals and a
reverb bus are usage examples only); parameters are **amount (width), delay, decay/feedback and
mono compatibility**, and a mono check is mandatory: a widening effect that collapses or
comb-filters the mono sum is not accepted.

What is true today:

- The studio has **no own DSP** for mixing/mastering (**NG9 / FR-MM-2**): processing comes from
  Tracktion built-in effects or third-party VST3/LV2/AU plugins in the existing host. Tracktion's
  built-in effects offer no Haas/widener: `chorus` has fixed parameters, `delay` is L=R, `reverb`
  has only a `width` control.
- On the studio Mac there is no suitable third-party Haas/widener plugin installed.
- A plugin binary is **never bundled** with the studio (**NFR-L-5**, §7.4 of the spec); hosting
  third-party plugins through their public APIs is not a derivative work.
- Plugin hosting is **in-process** (D23), scanning is **out-of-process**; parameter automation is
  P2-2; a concert session is one clip per channel with tracks = channels — split plugins on a
  concert session are **not promised**.
- Owner decision **2026-12-19** (**D34 / FR-MM-17**): use **both** external plugins **and own
  plugins**, where own plugins are separate plugin projects, not studio-core DSP. That decision
  explicitly instructed the wording of NG9/FR-MM-2 to be recorded in ADR 0006.

## Decision

1. **No bespoke width DSP in the studio core.** The studio core implements no stereo-width /
   Haas / doubler processor of its own (NG9 / FR-MM-2). **Clarification recorded here:** own DSP
   lives **only** in a separate plugin project and is hosted through the public plugin host path,
   like any third-party plugin.
2. **External plugins — through the existing public host.** VST3, LV2 (on by default) and AU
   (macOS) plugins, hosted in-process (D23) with an out-of-process scan. The curated set, admission
   criteria and the on-site verification procedure are in [`PLUGIN_SET.md`](../PLUGIN_SET.md);
   binaries are not in this repository and are installed by the user (NFR-L-5).
3. **Own plugin (Haas / channel delay / doubler) — a separate plugin project.**
   - Separate repository (default name `raw-radio/raw-radio-studio-stereo`, open to change), own
     README/NOTICE and licence; licence **AGPLv3** (AGPLv3-compatible as required by FR-MM-17).
   - Stack: **JUCE pinned 9.0.3** + CMake; Tracktion Engine is **not** used; remote repository is
     created by the owner.
   - Formats v1: **VST3** (macOS arm64 + Linux x86_64) and **AU** (macOS only). **LV2 is not
     exported** by JUCE (hosting only) — out of v1, on LV2 hosting by the studio it is still
     hosted as a third-party plugin when a build exists.
   - Parameters: **amount/width, delay, decay/feedback, mono compatibility** (+ mix, optional
     low-cut); **stable parameter IDs**; **mono-safe by design**; serialized state well under
     2 MiB (the recipe/scene cap); own unit tests in the plugin repository.
   - Hosted by the studio **as a third-party plugin** — the same public path (plugin browser /
     FX window, track chain, bus/return, master chain, scenes/recipe state); no special-case
     paths, no bundled binary.
4. **Mono check is a measurement, not a processor.** Mono compatibility is measured with the
   engine's own `te::LoudnessMeter` on the folded mono sum (not new DSP, NG9), exposed additively
   in `--measure` JSON and `.report.json` `measured`, plus a manual mono-listening checklist. The
   contract, fields and acceptance are in [`MONO_CHECK.md`](../MONO_CHECK.md).
5. **Studio licence inventory is unchanged.** `NOTICE`, `LICENSES/` and `DEPENDENCIES.md` of this
   repository are **not** modified for these plugins: the plugin is not bundled (NFR-L-5); its own
   NOTICE/licence lives in the plugin repository.
6. **Requirement/decision wording fixed by this ADR:**
   - **NG9 / FR-MM-2:** the studio core stays DSP-free; own plugins are separate plugin projects
     hosted through the same plugin-host path as third-party plugins and never bundled.
   - **D34 / FR-MM-17:** use both external and own plugins; stereo width is universal for any
     source (track/instrument, group/bus, bus-return, master); per-section use (e.g. only a solo
     inside a song) is a derivative of P2-2 plugin-parameter automation / clip editing, not a new
     mechanism; the mono check is part of acceptance.
7. **Out of scope (v1):** a split plugin combined with clips on a concert session (one clip per
   channel, tracks = channels); clip/instrument automation for per-section use; LV2 export of the
   own plugin; bundling any plugin; an own brickwall limiter (P4-4 decision: no own DSP, NG9/D34);
   a UI mono-check control (measurement via CLI/report only — decision of 2026-12-24, see
   [`MONO_CHECK.md`](../MONO_CHECK.md) §6).

## Consequences

**Positive**

- The studio core remains free of bespoke DSP, and the licence inventory stays simple.
- The same width tool works on any source through the existing host; no new per-source mechanism.
- The own plugin can be released and tested on its own cadence without touching the studio's
  build or licence obligations.
- Mono compatibility is checked with the engine meter the studio already uses — reproducible,
  additive fields, no second loudness implementation.

**Negative / accepted**

- The user must install the plugin themselves (external or own); the studio can only point to it
  and scan it — a missing plugin on another machine gives the usual missing-plugin warning.
- In-process hosting (D23) keeps the known risk: a plugin crash can take the host down; the scan
  stays out-of-process.
- The measurement is a CLI/report capability in v1; there is no in-app mono-check button — the
  manual checklist (mono switch / mono fold-down in the DAW, headphones) is still required.
- A stereo widener is not "set and forget": by construction a Haas/delay width can comb-filter
  the mono sum. The measured delta is a guide (see `MONO_CHECK.md`), not an automatic gate.
- The own plugin is a separate product with its own repository, CI, release and licence
  obligations; it is not guaranteed to ship with the studio release.

## Alternatives considered

| Alternative | Why rejected |
|-------------|--------------|
| Own DSP in the studio core (Haas / widener as a built-in effect) | Direct violation of NG9 / FR-MM-2; core would own DSP to maintain and version. |
| External plugins only (no own plugin) | Rejected by the owner decision D34: a universal width tool with explicit parameters and mono-safe design is required, and no suitable plugin is installed on the studio Mac. |
| Bundle the own plugin (or an external one) with the installer | Violates NFR-L-5 and risks AGPL/GPL distribution implications; the studio ships the host only. |
| A dedicated per-section width mechanism / clip-based tool | Not a goal of FR-MM-17: per-section use is derived from P2-2 automation or clip editing, not a new mechanism. |
| Measure mono compatibility with a new analyser | NG9: the engine's `te::LoudnessMeter` is the only analyser; a second implementation would drift. |
| Promise split plugins on a concert session | The concert session is one clip per channel with tracks = channels; split+clip plugins broke `--verify`/`remap` before (P1-1 partly closed, but the concert contract still forbids it). |
