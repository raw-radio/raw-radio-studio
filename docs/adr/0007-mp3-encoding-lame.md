# ADR 0007 — MP3 companion of mix renders: vendored LAME 3.100 (separate shared lib), own ID3v2.3 writer, verified 320 kbps CBR

- **Status:** Accepted (owner decision)
- **Date:** 2026-12-27 (owner decision **D35**; recorded when the MP3 export package was merged,
  `fe4632f`)
- **Decision register:** [`STUDIO_SPEC.md` §12](../STUDIO_SPEC.md#12-decisions-baseline-adr-style-table), row **D35** (revises **D28** and **NG11**'s "no MP3 in-app" wording)
- **Requirements:** [FR-MM-13, FR-MST-7, FR-MST-8](../STUDIO_SPEC.md#313-mastering-delivery-and-reference-ab-stage-r6-planned),
  [NFR-L-6](../STUDIO_SPEC.md#47-licensing-compliance), NG11
- **Related:** [ADR 0001](0001-mixing-mastering-in-studio.md) (mixing & mastering in the studio),
  [`docs/PLUGIN_SET.md`](../PLUGIN_SET.md) §6, [`docs/REBUILD_WITH_LAME.md`](../REBUILD_WITH_LAME.md),
  [`DEPENDENCIES.md`](../../DEPENDENCIES.md), [`NOTICE`](../../NOTICE),
  [`LICENSES/README.md`](../../LICENSES/README.md), [`docs/MANUAL_TEST_MP3.md`](../MANUAL_TEST_MP3.md)

## Context

- ADR 0001 / D28 fixed the studio's delivery as **24-bit WAV only**; MP3 320 + ID3 + checksums
  were left to the external `cm`/ffmpeg chain (NG11). A release of a concert
  (`concert-2026-12-12`) had to be encoded and retagged outside the app, in 30 files, with the
  `cm`/ffmpeg path.
- The owner decision **2026-12-27 (D35)**: a concert mix export should produce its **320 kbps MP3
  companion in the studio itself** — still with WAV as the canonical reference — and without
  turning the studio into a distribution tool (no checksums, no packaging, no upload — NG11 stays
  for those).
- Constraints from the existing project:
  - **AGPLv3** top-level works combined from GPLv3-or-later Tracktion Engine + AGPLv3 JUCE;
    adding a **GPL** MP3 encoder (e.g. LAME's `mpglib` decoder) would be a compatibility problem,
    while **LGPL** is acceptable only with a dynamic link and a relink path (NFR-L-6, lawyer
    review).
  - **No own DSP** (NG9/FR-MM-2) — an encoder is not DSP processing of the mix; it is a file
    format writer, like the WAV writer.
  - **Determinism on the delivery file**: the tags must be byte-stable for the same input and the
    file must be **verifiably** 320 kbps CBR, otherwise a broken setting silently ships a quiet
    or invalid file.
  - The studio workstations are offline during sessions — no codec download at run time.

## Decision

1. **Vendored LAME 3.100, encoder only.** `third_party/lame/` carries `libmp3lame/`,
   `include/lame.h`, `vector/lame_intrin.h` and a portable `config.h`; `mpglib/` (GPL decoder),
   `frontend/`, `i386/` and `vector/*.c` are **not** vendored and `HAVE_MPGLIB` is not defined
   (`mpglib_interface.c` compiles to an empty object — `nm` shows no `mpg123_*`). Tarball sha256
   and the file list are recorded in `third_party/lame/README.md` / `DEPENDENCIES.md`.
2. **Separate shared library, dynamically linked (NFR-L-6).** CMake target `raw_radio_lame`
   (`OUTPUT_NAME mp3lame`, SOVERSION 0, PIC). macOS: `@rpath/libmp3lame.0.dylib` copied into
   `.app/Contents/Frameworks` (`LC_RPATH @executable_path/../Frameworks`); Linux `.deb`:
   private `/usr/lib/raw-radio-studio/libmp3lame.so.0` (`shlibs.local`, `dpkg-shlibdeps`);
   AppImage: `usr/lib/`. The app and test binaries link it dynamically; `scripts/check-lame-bundle.sh`
   (wired into `make-dmg.sh` / `make-deb.sh` / `make-appimage.sh`) asserts the library is present
   in the artifact and not embedded. Licence texts (`LICENSES/LAME-LGPL-2.0.txt`,
   `LICENSES/LGPL-2.1.txt` for `gain_analysis`, `LICENSES/LAME-LICENSE-NOTE.txt`) travel with the
   release, `NOTICE`/`DEPENDENCIES.md` list LAME, and `docs/REBUILD_WITH_LAME.md` documents
   rebuilding and replacing the library (relink obligation). About text (EN/RU) shows
   `LAME 3.100 (LGPL-2.0-or-later, https://lame.sourceforge.io/)`.
3. **Own ID3v2.3 writer/reader (`Id3Tags`).** No third-party tag library. Allowlist and order:
   `TIT2, TPE1, TPE2, TALB, TRCK, TYER, TCON, COMM`; Latin-1 (encoding 0) for ASCII, UTF-16LE+BOM
   (encoding 1) for non-ASCII; **tag header size synchsafe, frame sizes plain uint32 BE (v2.3 —
   NOT synchsafe)**; no padding, no `TSSE`, no timestamps; validation: empty skipped, control
   characters refused, ≤ 255 chars, 4-digit year, track ≤ total. Output is deterministic for the
   same tags.
4. **320 kbps CBR, joint stereo, from the mastered signal.** `LameEncoder` drives LAME with
   `vbr_off` (CBR 320), joint stereo (mono source → mono), quality 2, `bWriteVbrTag = 0` (no
   Xing/Info header), LAME auto-ID3 off (our tag is prepended). Sample rate follows the WAV at
   32 / 44.1 / 48 kHz; above 48 kHz is resampled to 48 kHz by LAME; below 32 kHz is refused
   (320 kbps requires MPEG-1). Encoding reads the **mastered temp WAV** — after the master
   `masterPlugins[]` / `masterGainDb`, master bus and the R6 `normaliseByLUFS` / `limitTruePeak`
   stage; the monitoring limiter is not part of any render.
5. **Fail-closed verification.** `Mp3Export` decodes the written file with
   `juce::MP3AudioFormat`, scans **every** MPEG frame (MPEG-1 Layer III, CBR 320 kbps, same sample
   rate, same channel count), checks the duration against LAME's exact length formula (576-sample
   encoder delay + POSTDELAY flush ∈ [576, 1727] samples ⇒ excess ∈ [1152, 2303] = 1..2 MPEG
   frames, and inside the physical window `[WAV, WAV + 2 frames]`), re-parses the ID3 tag, and
   measures the decoded audio with the engine's own meter (`te::LoudnessMeter`) for the report.
   Any codec/decode/verify failure **does not install** the MP3. WAV + report + MP3 are installed
   by the existing atomic transaction, with rollback if the third file fails.
6. **Default on; opt-out.** Per-session settings in the Edit root property `rrsExportSettings`
   `{mp3Enabled, tags{title, artist, albumArtist, album, genre, year, comment}}`; a session without
   the property reads `mp3Enabled = true`. GUI dialog `Export settings…` (Markup menu) and CLI
   `--mp3` / `--no-mp3` / `--mp3-tags <json>` with precedence **CLI > session > default(true)**.
   `--mp3-tags title` is refused with `--export-regions` (exit 2 — regions use the region label).
   Stems, multitrack export, `--selftest-midi` and A/B measurement stay **WAV only**. Checksums,
   packaging and distribution remain outside (NG11).
7. **True-peak warning, not an error.** The report carries an optional `mp3` block (file,
   bitrate 320, cbr, sampleRate, channels, `tagVersion:"ID3v2.3"`, sizeBytes, durationSeconds,
   `measured`, `truePeakOverCeilingDb`, `warning?`). When the ceiling is active
   (`normaliseByLUFS && limitTruePeak`) and the MP3's measured true peak exceeds it, the report
   gets a `warning` — the WAV is the reference and the export still succeeds. A WAV-only report
   carries no `mp3` key and stays byte-compatible.
8. **Requirement/decision wording fixed by this ADR:**
   - **NG11:** no distribution/checksums/upload/packaging in-app; WAV is the canon, a mix render
     may write a 320 kbps MP3 + ID3v2.3 companion; stems/multitrack WAV only.
   - **FR-MM-13 / FR-MST-7** revised; **FR-MST-8** added (contract of the MP3 companion);
     **NFR-L-6** added (LGPL only as a separate shared library + relink guide + texts);
     **D28** revised by **D35**.

## Consequences

**Positive**

- One export gesture produces the delivery pair (WAV + report + MP3) from the same mastered
  signal; no second tool, no retagging loop.
- The MP3 cannot silently ship with a wrong bitrate/sample rate/truncation — the file is decoded
  and frame-scanned before it is installed.
- LGPL compliance is structural: the library is separate, replaceable, documented and checked at
  packaging time.
- Tags are deterministic and the ID3v2.3 frame-size quirk (plain BE sizes) is covered by golden
  tests (≥ 128-byte payloads, Cyrillic via UTF-16LE).

**Negative / accepted**

- MP3 duration is **WAV + 1..2 MPEG frames** (LAME encoder delay 576 samples + flush padding);
  players and tools that report duration would see +24..48 ms at 48 kHz — documented, not hidden.
- The encoder adds ~0.1–0.2 s per minute of audio plus a full decode pass for verification —
  acceptable for mix exports, not for real-time paths.
- `libmp3lame` is a binary artifact to package and sign (macOS bundle, `.deb`, AppImage); its
  replacement requires re-signing on macOS (`REBUILD_WITH_LAME.md`).
- The AppImage smoke must be re-run after the guard wiring (`devops`, before the release).
- A 320 kbps MP3 true peak can exceed the WAV ceiling after lossy encoding; that is reported as a
  warning, not repaired — the WAV stays the reference (no second limiter, NG9).

## Alternatives considered

| Alternative | Why rejected |
|-------------|--------------|
| JUCE `LAMEEncoderAudioFormat` / external `lame` binary or system LAME | Requires a system dependency or an external executable at run time (offline session machines), and JUCE's wrapper is not a controlled LAME pin; no deterministic vendored build, no licence-text bundle. |
| Static linking of LAME into the app/tests | LGPL §6 relink obligation would be practically unfulfillable for a statically linked binary; NFR-L-6 requires a replaceable shared library. |
| Ship LAME's `mpglib` decoder / `frontend` | `mpglib` is GPL and not needed (we verify with JUCE's own MP3 reader); `frontend` is a CLI we do not ship. |
| Encode with ffmpeg / `cm` as a child process | External tool path, second encoder/version surface, no fail-closed verify from the mastered temp WAV, contradicts the standalone local-only app posture. |
| Keep MP3 strictly outside the studio (old D28/NG11) | The release already had to be retagged externally in 30 files; the owner decided (D35) that the studio should produce its own companion. |
| Own MP3 encoder or a permissive alternative | No viable non-LGPL encoder of comparable quality; writing one is out of scope (NG9) and worse. |
| Third-party tag library (taglib etc.) | Extra dependency and licence for a 20-field allowlist; a small deterministic writer is testable byte-for-byte. |
| Write MP3 from the pre-master mix or from the pre-limiter signal | The deliverable must be the same mastered signal as the WAV; the WAV is the reference and the companion is its lossy copy. |
| VBR / lower bitrate default | Owner decision: 320 kbps CBR is the only fixed contract (simple verification, predictable size). |
