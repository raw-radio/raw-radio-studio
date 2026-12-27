# SOURCES — registry of external sources and research

> Language: EN (token economy). User-facing docs (USAGE_RU, HANDOFF, reports) stay RU.

Short registry of **where the numbers and decisions come from** in the audio/studio part (sources are not duplicated — long texts/notes live behind links). Rule: `scout` appends **3–10 lines** after any research (topic/source/what we took/status/date+who); details — in HANDOFF/report. Status: `[FACT]` verified by code/device/measurement · `[GUIDE]` rule/range, not dogma · `[STANDARD]` standard/spec · `[VERIFY]` unconfirmed on our hardware · `[REJECTED]` considered and dropped (with reason).

## 1. Standards and loudness
| Topic | Source / URL | Taken | Status | Date + who |
|---|---|---|---|---|
| Streaming loudness/TP | Spotify for Artists — "Loudness normalization" | normalize to −14 LUFS, master ≤ −1 dBTP (≤ −2 above −14); hence project target −13.5 LUFS | `[FACT]` | 2026-12-26 `docs-writer`/`MIXING_GUIDE` |
| Broadcast loudness | EBU R128 (v5.0) + EBU Tech 3342 (LRA) | −23 LUFS / TP ≤ −1 dBTP for broadcast; LRA guide 6–10 LU (rock/semi-acoustic), rock&pop 4–9 LU | `[STANDARD]` | 2026-12-26 |
| Measurement | ITU-R BS.1770 (-4) | K-weighting, gating −70 LUFS abs / −10 LU rel, 400 ms blocks, TP 4× oversampling | `[STANDARD]` | 2026-12-26 |
| LRA/metrics | AES TD1008 | loudness/peak terminology | reference | 2026-12-26 |
| Measurement (tool) | ffmpeg `ebur128=peak=true`, `adeclip` docs | independent measure: `I/LRA/True peak` (ffmpeg label "dBFS" = dBTP); ±0.1–0.3 dB vs `te::LoudnessMeter` | `[FACT]` | 2026-12-26 (sessions) |
| Loudness acceptance | `docs/MIXING_GUIDE.md` §2, §8.4; `MONO_CHECK.md` | `--measure`/`.report.json` + ffmpeg on WAV and MP3; ceiling beats target | `[FACT]` | 2026-12-27 |

## 2. Mixing practice (guides, not dogma)
| Topic | Source | Taken | Status | Date + who |
|---|---|---|---|---|
| EQ frequency hints | SOS — "Mixing Essentials" (EQ cookbook), "Mixing A Live Recording"; iZotope — EQ/compression guides | characteristic role frequencies (bd/dro/tom/hat/aux/mic), starting cuts | `[GUIDE]` | 2026-12-26 |
| Compression | SOS "Drum Compression", "The SOS Guide To Mix Compression"; iZotope Ultimate Drum Compression, Essential Bass Compression; FOH "Manic Compression Part 2" | ratio/attack/release ranges per role (bd 2.5–3:1, dro 2.5:1, aux 2:1; glue 2:1) | `[GUIDE]` | 2026-12-26 |
| Gain before mix | SOS "Should I gain-stage to −6 or −18 dBFS?"; Audient "The Beginner's Guide to Headroom"; Rise Up Mastering "Gain staging before you mix" | trim target −18…−10 dBFS (took −12 from channel max-peak) | `[GUIDE]` | 2026-12-26 |
| Vocal | SOS "Vocal Production", "Techniques For Vocal De-essing", "Managing Sibilance"; iZotope "De-essing dos and don'ts", "How to EQ vocals" | HPF by register, presence ~3.5–4k, de-ess 6.5k (static cut) | `[GUIDE]` | 2026-12-27 (`rap-061226`) |
| Master/limiter | iZotope "An introduction to limiters", "Mastering Guide"; Rise Up Mastering "Mix-bus glue", "Intersample peaks"; SOS "10 Essential Mix Checks" | glue 1–3 dB GR, limiter last, GR 1–3 dB, sample peak ≤ −1.2…−1.5 dBFS | `[GUIDE]` | 2026-12-26 |
| Bleed/phase | Tapetown "Room and Ambient Mics"; AudioTechnology "Comb Filtering 3"; Waves "14 Tips to Mix a Better Live Recording" | check bleed/pairs/mono sum; `MONO_CHECK.md` (measurement, not processing) | `[GUIDE]` | 2026-12-26 |
| Raw clipping | Wikipedia "Clipping (audio)", iZotope RX De-clip, Audition DeClipper; `MIXING_GUIDE.md` §1.1 | hard clip is irreversible, trim/EQ don't fix it; external declip outside studio | `[FACT]` | 2026-12-26 |
| Reverb | Dragonfly Hall Reverb manual (Michael Willis & Rob van den Berg) | Size/Predelay/Decay/Dry/Low/High Cut ranges for a concert hall | `[GUIDE]` | 2026-12-26 |
| Apple AU | Apple "Dynamics Processor" / System Audio Units / `AudioUnitParameters.h`; AudioKit DynamicsProcessor | `AUPeakLimiter` params (sample-peak, ceiling 0 dBFS), `AUDynamicsProcessor` | `[FACT]` (probe) / `[VERIFY]` (expander) | 2026-12-26 |

Full practice URL lists — `~/concerts/concert-2026-12-12/studio/mix-work/knowledge/research-notes.md` §13 (local notes, **not in repo**); summary in `MIXING_GUIDE.md` §12.

## 3. Candidate plugins (PLUGIN_SET §4; binaries not bundled)
| Topic | Source | Taken | Status | Date + who |
|---|---|---|---|---|
| True-peak limiter #1 | x42-limiter / dpl.lv2 v0.7.3 (Robin Gareus), URI `http://gareus.org/oss/lv2/dpl#stereo` / `#mono` | GPL-3.0, LV2; ceiling −10…0 dB step 0.1, TP toggle (4×). On-site 105: "works as master plugin", TP ON th −1 → **−0.981 dBTP**, state 459 B, round-trip ok | `[FACT]` (105) / `[VERIFY]` (macOS hosting, LV2 editor, GUI insert) | 2026-12-24 `scout` + on-site P5-1 |
| True-peak limiter #2 | LSP Limiter `lsp-plugins` 1.2.38 (Vladimir Sadovnikov), URI `http://lsp-plug.in/plugins/lv2/limiter_stereo` | LGPL-3.0; True Peak modes since 1.2.24 (apt 1.2.14 lacks them), install 1.2.38 not apt; `ovs=22` + **`boost=0`** → −1.000 dBTP | `[FACT]` (105) / `[VERIFY]` (macOS build) | 2026-12-24 `scout` + on-site P5-1 |
| Limiter (closed) | LoudMax v1.47 (Thomas Mundt) | closed freeware, macOS-only; owner decision only, no binaries | `[REJECTED]` as default candidate | 2026-12-24 |
| Baseline limiter | Apple `AUPeakLimiter` (stock macOS AU) | sample-peak, ceiling fixed 0 dBFS, Pre-Gain/attack/release; TP not guaranteed (+0.057 dBTP at +20 dB Pre-Gain) | `[FACT]` | 2026-12-26 |
| Rejected limiters | Calf, MDA Limiter, TDR Nova (it's EQ), D16 Frontier, Kilohearts, Melda MFreeFX, ReaPlugs, Airwindows (as limiter), calfNXT, zam-plugins (GPL-2.0-only incompatible with AGPLv3), zita-dpl1 | reasons — `PLUGIN_SET.md` §4.1 | `[REJECTED]` | 2026-12-24 `scout` |
| Own plugin P5-2 | local repo `raw-radio-studio-stereo` (`feat: P5-2 stereo spread…`, `543f279`) | M/S widener, mono-safe; VST3/AU; **not bundled** (NFR-L-5) | `[FACT]` (built/tests) / `[VERIFY]` (Linux, manual acceptance) | 2026-12-24 |

## 4. XR18 (console) — analog FX equivalents and control
| Topic | Source | Taken | Status | Date + who |
|---|---|---|---|---|
| XR18 manual | "X-AIR" manual, **local**: `~/Downloads/M_BE_0605-AAA_X-AIR_EN/ru/_full_ru.md` (FX §10, lines 1566–1986; channels §5.4–5.13, §7.6–7.9; PDF `M_BE_0605-AAA_X-AIR_EN.pdf`) | FX/param list (Tube Stage, DeEsser, Fair Compressor, Plate Reverb, etc.), channel semantics | `[FACT]` (primary) / local path, not in repo | 2026-12-27 |
| Console recording chain | owner decision (2026-12-27) + manual §10 + `docs/presets/xr18-vocal-chain.json` | channel strip/FX1–4 values, tap POST on USB Sends, dry copy, no limiter per channel | `[FACT]` (decision) / `[VERIFY]` (on-site pilot) | 2026-12-27 |
| OSC access | `~/concerts/_acceptance/ROUTING_XR18.md`; `~/concerts/_acceptance/loopback/` (`osc_probe.py`, `osc_set.py`) | XR18 `192.168.2.70:10024` (LAN, not a secret), fw 1.26, `routing/usb/NN/pos` (0=AIN, 2=IN, 6=POSTEQ, 10=POST), `src` table, order snapshot→edit→rollback | `[FACT]` (device-verified) | 2026-12-06 / 2026-12-27 |
| Studio FX equivalents | `$TMPDIR/opencode/xr18-fx-equivalents.md` (research draft, read-only, outside repo) | LSP Deesser / 1.2.38 (LGPL-3.0), TDR Nova 2.2.3 (closed freeware, `tokyodawn.net/tdr-nova`), Airwindows Consolidated (MIT, `baconpaul/airwin2rack`), Surge XT Effects 1.4.1 (GPL-3.0, `surge-synth-team.org`), Dragonfly Plate/Room/Early Reflections 3.2.10 (GPL-3.0, `michaelwillis/dragonfly-reverb`), Klanghelm MJUC jr. 1.5.0 / DC1A 3.5.0 / IVGI (closed freeware, `klanghelm.com`), ChowDSP BYOD 1.3.0 (GPL-3.0, `chowdsp.com`), mda-lv2 (GPL-2.0+, Transient/DeEss/Detune) | `[VERIFY]` (candidates, not on-site tested) | 2026-12-27 `scout` |

## 5. Encoding / delivery / licences
| Topic | Source | Taken | Status | Date + who |
|---|---|---|---|---|
| MP3 encoder | LAME 3.100 (`https://lame.sourceforge.io/`), vendored in `third_party/lame/` | encoder-only, shared `libmp3lame`, LGPL-2.0-or-later (+ `gain_analysis` LGPL-2.1); texts — `LICENSES/`, guard — `scripts/check-lame-bundle.sh`, rebuild — `docs/REBUILD_WITH_LAME.md` | `[FACT]` | 2026-12-27 |
| Decision D35 / ADR 0007 | `docs/adr/0007-mp3-encoding-lame.md`, `STUDIO_SPEC.md` §3.13.1 | MP3 320 CBR + ID3v2.3 by default in studio; WAV is reference; `--no-mp3`; TP warning not an error | `[FACT]` | 2026-12-27 |
| "No plugin" path | `PLUGIN_SET.md` §6: `concert-master` (`cm master`/`deliver`, own look-ahead limiter, `--target-lufs`/`--target-tp`/`--limiter-ceiling`) and ffmpeg (`loudnorm`/`alimiter`) | hitting −13.5/TP outside studio; render `limitTruePeak` — hold-back, not brickwall | `[FACT]` (`scout` report on `cm` code) | 2026-12-27 |
| External services | — | none used (studio has no network requests, `JUCE_USE_CURL=0`) | n/a | — |

## 6. Internal working notes (outside repo, temporary)

- `$TMPDIR/opencode/xr18-fx-equivalents.md` — XR18 FX equivalents draft (see §4);
- `$TMPDIR/opencode/concert-19-12-2026-full-analysis/` and `rap-061226-analysis/` — session reports/measurements 2026-12-26/27 (numbers fixed in `docs/presets/` and `docs/AUDIO_PLAYBOOK.md`; scripts moved to `scripts/ops-audio/`);
- `~/concerts/concert-2026-12-12/studio/mix-work/knowledge/research-notes.md` §13 — full practice URLs.

## 7. Still to verify (`[VERIFY]`)

1. x42-dpl on macOS: LV2 hosting/render/editor (scan only verified).
2. LSP 1.2.38 on macOS: build from source.
3. `ffmpeg ebur128` cross-check on 105 (ffmpeg absent there).
4. End-to-end −13.5 LUFS with an external limiter (only ceiling verified).
5. XR18: FX equivalent candidates (§4) — identity/scan/state ≤ 2 MiB/round-trip on 105 and Mac; wet pass offline (pilot/script) — planned.
