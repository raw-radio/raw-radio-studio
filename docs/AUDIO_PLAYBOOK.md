# AUDIO_PLAYBOOK — audio processing in raw-radio-studio (session playbook, one screen)

> Language: EN (token economy). User-facing docs (USAGE_RU, HANDOFF, reports) stay RU.

Compact cross-session memory: workflow, verified numbers, pitfalls. Numbers from sessions 2026-12-26/27 and `scripts/ops-audio/` (moved from `$TMPDIR/opencode/*-analysis`). Method canon — `MIXING_GUIDE.md`; here — what actually worked. Tags: `[FACT]` verified · `[GUIDE]` rule/range, not dogma · `[VERIFY]` unconfirmed on our hardware.

**Knowledge map:** audio/processing → this file · sources/research → `SOURCES.md` · code/build/process → `DEV_PLAYBOOK.md` · params → `presets/` · scripts → `scripts/ops-audio/` · skills → `docs/skills/` (`audio-playbook`, `studio-dev`).

## 1. TL;DR — workflow

```bash
BIN=/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio
S=~/concerts/<slug>                       # ~/concerts — ONLY with explicit owner permission
cp -R "$S/studio" "$S/studio.before-mix"  # 0. backup MANDATORY before --apply-mix (GUI session closed)
# 1. analysis (read-only): analyze*.py -> metrics/reports into analysis dir
# 2. plan: MixRecipe v5 (JSON, per-region scenes) + validate_recipe.py
"$BIN" --open-project "$S" --apply-mix plan.json       # 3. apply (single writer!)
"$BIN" --open-project "$S" --verify                    # 4. verify -> {"ok":true,...}
"$BIN" --open-project "$S" --export-regions "$PROBE" --normalise-lufs -13.5 --true-peak -1.0  # 5. probe render to temp
# 6. measure: <wav>.report.json (measured) + ffmpeg -hide_banner -nostats -i f.wav -af ebur128=peak=true -f null -
# 7. Pre-Gain calibration (hold-back: R6 falls short of LUFS) -> repeat 3–5
# 8. final render (0.1.7+: MP3 320 + <name>.report.json next to WAV; --no-mp3 disables)
# 9. delivery: files + tracklist.md/.txt + report.md + checksums.sha256 (shasum -c)
```

Where things live: canon — `docs/MIXING_GUIDE.md`, `MONO_CHECK.md`, `PLUGIN_SET.md`, `USAGE_RU.md` §21 (MP3), `MANUAL_TEST_MP3.md`; presets — `docs/presets/*.json` (+ `README.md`); scripts — `scripts/ops-audio/` (+ `README.md`); temp analysis dirs — `$TMPDIR/opencode/concert-19-12-2026-full-analysis/`, `$TMPDIR/opencode/rap-061226-analysis/` (**temporary**, clean; essentials already in `docs/presets`, `scripts/ops-audio`); XR18 — `~/concerts/_acceptance/ROUTING_XR18.md` + `~/concerts/_acceptance/loopback/` (`osc_probe.py`, `osc_set.py` — dry-run/snapshot/rollback).

Rules: one writer per session (GUI closed before CLI); `--apply-mix` writes to `studio/`, raw (`record.json`, `audiofiles/`) untouched (compare fingerprint); `~/concerts` only with explicit owner permission; delete temp WAVs after delivery; `playback_selftest` — known ASan flake.

## 2. Concert pipeline (`concert-19-12-2026-full`: 10 ch, 3:18:44, 29 regions)

Session: `~/concerts/concert-19-12-2026-full`, 10 ch (9 active + `efir_mic` mute), 48 kHz/24 bit, 29 regions = tracks (markers `kind:"region"` in `studio/notes.json`: `Region N` / labels; regions 1–14 «Бандана+», 15–29 «Бесполезные Ископаемые»; gap 4204–6403 s unmarked).

Steps: (1) `analyze.py` — per-region metrics (RMS/peak/TP-est/LUFS/bleed/clips) → `regions-metrics.json`; (2) `analyze_drums2.py` — hat spill/tom balance; (3) MixRecipe v5 draft (`make_plan_v2.py`): per-region scenes, gain staging, HPF/EQ/comp, master; (4) `--apply-mix` + `--verify`; (5) probe render of all 29 to temp → measure → **recalibrate limiter Pre-Gain**; (6) final `--export-regions` (0.1.7: WAV 24/48 + MP3 320 + `.report.json` by default); (7) delivery `delivery/{wav,mp3}/`, tracklist, report.md, checksums.

Targets: **−13.5 LUFS** / **−1.0 dBTP** (ceiling beats target: better −15 LUFS + TP −1.0 than clipping).

v8 numbers (final; ranges in `docs/presets/concert-mix-v8.json`):
- **Trims: base −12 dBFS** (peak → −12 from regional max-peak), then owner edits: `bd −9`, `dro` −11 (№1–5) / −10 (№6–14) / −8 (BI), `tom1 −18`, `tom2 −10`, `tom3 −10`, `aux_l` −13.5 (B1) / −11.5 (BI), `aux_r = −13.5 + balance(L−R)` per-region (BI: +2.0 dB), `hat_l` −15 (B1) / −21 (BI), `hat_r` −12, `efir_mic` 0.
- **HPF (`AUHipass`, Resonance 0):** bd 30 · dro 80 · tom1/2/3 80 (tom1 100 from v6+) · hat_l/hat_r 250 · aux 35 · `efir_mic` mute.
- **EQ:** cuts only (v2); `tom1`: HS 6k −6 + `lowpass` 8000 Hz; `tom3`: HS 6k 0; in BI `dro` Mid2 3k +1.5, HS 6k 0, `bd` LS 80 +1.5.
- **Compressors (builtin `compressor`, raw ratio = 1/N):** bd `0.1123`, 3:1, att 25, rel 70 (from v6; in v2 2.5:1 att 15 rel 80) · dro `0.089`, 2.5:1, att 20, rel 120 · aux_l/aux_r `0.1413`, 2:1, att 20, rel 150. Toms/hats — no compressor. Thresholds = v1 threshold × 0.63096 (−4 dB for the trim shift).
- **Master:** glue `compressor` 2:1 (`0.5`), att 20, rel 180, thr `0.2398`; then **`AUPeakLimiter`** (att 1 ms, rel 40 ms) with **per-scene Pre-Gain** (state `AUPeakLimiter-pg<N>.json`); `masterGainDb −1.0`; R6 `--normalise-lufs -13.5 --true-peak -1.0` (dither off). No master EQ.
- **Pan:** B1 as v5 (`tom1 −0.45`, `tom3 +0.45`, `aux_l −1`, `aux_r +1`, `hat_l −0.35`, `hat_r +0.35`); **BI (15–29): all pan = 0.0** (center; mono block). Scene 7 — owner edit `tom1 pan −0.423`.
- **Mute:** `hat_r` everywhere (dead/clicking; spike 20:08–25:15 in №3–4); `tom2` in BI (dead in B2); `efir_mic` everywhere.
- **Pre-Gain calibration (hold-back):** `limitTruePeak` = gain hold-back, not a limiter → if LUFS < target raise Pre-Gain by `(C − 12.3)/0.5` dB (step 0.25, C = TP−LUFS); priority TP ≤ −1.0. Maps: v2 `7.25…14.75`, v7 `9.0…17.0` (25 scenes changed), v8-BI `10.0…14.25` (2 rounds from v7 map: −2 dB all → spot −0.25…−2.0).
- **Mono check:** `--measure` → `deltaStereoMonoLu` in `.report.json` (`MONO_CHECK.md`); v7: B1 −0.16…−0.31, B2 0.00; v8-BI 0.00.
- **v8-BI measurements (15 tracks):** WAV LUFS −13.50 all, TP studio −1.71…−1.39 (precise −1.713…−1.34), SP max −1.91, LRA 3.5–10.4; MP3 LUFS −13.5, TP precise −1.863…−1.351, bitrate 320.0–320.1 kbps, durations = WAV. 0 issues.
- **MP3 320 + ID3v2.3** (0.1.7; v7/v8 built with ffmpeg `libmp3lame -id3v2_version 3 -write_id3v1 0`): `title`=region label (+ suffix ` (Doob Live 191226)` in v7), `artist`=band, `album` `Concert 19 12 2026 full`, `track N/15`, `disc 2/2`, `album_artist RAW Radio`, `date 2026-12-19`, `comment Modern Mix · RAW Radio`; names `NN_<label>.wav/.mp3/.report.json` (NFC).
- **Raw clipping** not fixable by trim (tom1 14 183 samples/29 reg., tom3 6 103/29, bd 21 reg., hat_r 199 450; `dro` clips only №1–5). External declip — optional, outside studio.

## 3. Rap pipeline (`rap-061226-*`: 21 sessions / 25 regions; Quality V2 + fade-out)

- **`room_l/room_r` = stereo beat (instrumental)**, not room (coherence with `mic` 0.001–0.003, continuous in pauses, tempo/808). `mic` (track 1) — vocal. Beat: pan −1/+1, `AUHipass` 30 Hz, gain = **−23.0 − room_LUFS** (both channels).
- **Vocal:** `mic` speech RMS → **−22.5 dBFS** (scene gain = −22.5 − rms_active_dbfs); one preset for all (A/B/C, `AUDistortion`, delay/chorus removed): `AUHipass 90–115` (115 — bleed `lisa-1-2/2/3/3-1/5`; 90 f0<160; 95 f0<200; 100 otherwise) → `eq`: Mid1 **325 Hz −2.0**, Mid2 **3750 Hz +1.0…+1.5** (0 for `lisa-2/3/3-1`) → `compressor`: **3:1 (0.333)**, att 10, rel 90, thr **0.158**, out **+2.5 dB** (GR 3–5) → `AUHighShelfFilter` **10k +1.0** (f0<200 only) → `AUParametricEQ` de-ess **6500 Q3 −2.0…−3.0** → `reverb`: room **0.32**, damp **0.55**, wet **0.03**, dry 0.5, width 0.9, mode 0.
- **Master:** `AUPeakLimiter` (per-region Pre-Gain **2.0–5.5 dB**; after fade 4 regions higher: 1-2 → 5.5, lisa-1-2 → 4.5, lisa-5 → 3.5, leha-1 → 2.5) → `masterGainDb −1.0` → R6 **−14.0 LUFS / −1.0 dBTP**.
- **Chain order in 0.1.5:** fresh `--apply-mix` places builtin before external → **staged apply with `pluginsExact` snapshots** (`stage_apply.py` / `apply_all.py`), then full recipe.
- **Fade-out:** `automation[]` on `mic` + `pairAutomation[]` `pair_room` (2 points, `curve 0`, from `regionEnd − 4.0 s` at scene level to `regionEnd` **−60 dB**); applied to 18 sessions / 22 regions, 3 authored ones (`1-2`, `2-2`, `leha-2`) untouched. Pre-Gain fixed by sparse recipe (`fix_pg_fade.py`, keeps curves).
- **V2+fade measurements (final):** WAV LUFS −14.00…−13.99, TP −2.82…−1.14; MP3 LUFS −14.0, TP precise −2.58…−1.11; 320 kbps, 25 files (92.7 MiB), 0 issues. (V2 without fade: WAV TP −2.08…−1.35, MP3 −2.05…−1.32.)
- **Tags:** `title=Песня N`, `artist=<slug>`, `album=Rap 061226`, `track N/total`, `disc 1/1`, `date=2026-12-06`, `comment=Modern Mix · RAW Radio`; delivery `~/concerts/rap-061226-delivery/`.
- Not done: gate on noisy tracks (`nik-5`, `leha-1/3`, `lisa-5`, `nik-1`), raw clip declip, 50/60 Hz notch.

## 4. XR18 (console; NOT controlled by the studio)

Access: `192.168.2.70:10024` OSC/UDP, fw **1.26**, 18×18 USB @ 48 kHz. Tools in `~/concerts/_acceptance/loopback/`: `osc_probe.py` (read-only), `osc_set.py` (**dry-run by default**, `--apply` → takes snapshot itself and prints rollback). Rules/OSC table — `_acceptance/ROUTING_XR18.md`: `/routing/usb/NN/pos` (`0`=AIN, **`2`=IN**, `6`=POSTEQ, `10`=POST), `/routing/usb/NN/src` (0–15=Ch01–16, 16–17=AuxL/R, 18–25=Fx1L…Fx4R). **Snapshot before any edit; rollback = `--restore <snap> --apply`.**

USB recording: tap **PreEQ = dry** (console processing does not affect the recorded file); wet — only via offline pass (USB return → channel → FX → USB send POST → record → align → verify).

**Recording/mastering chain through the console (owner-approved, path «A»)** — full JSON: `docs/presets/xr18-vocal-chain.json`. Channel: HPF 90–100 → Gate EXP2 thr −50…−45, range −15…−10, key HPF 150 → PEQ 110, **300 −2.5**, **4k +2.5**, HS 9–10k +1.5…2 → Comp 3:1 att 10–15 rel 80–120, GR 3–5, makeup +2…4. FX: **1 Tube Stage** (DRIVE 18–22, EVEN 20, ODD 25, GAIN −2, LO/HI CUT 90/13k) → **2 DeEsser** (Male, Lo-Band 2, Hi-Band 4) → **3 Fair Compressor** (INPUT +10, THRESH 3–4, TIME 3, OUTPUT +4…6, BIAS/BALANCE center) → **4 Plate Reverb** (LEVEL −12…−9, PRE DELAY 25, DECAY 1.1, SIZE 40, DAMP 6k, DIFF 65, LO/HI CUT 200/7.5k, BASS MULT 1.0, XOVER 250, MOD DEP 10, MOD SPD 25). Tap **POST**, fader **0**, peaks **−3…−6 dBFS**, dry copy from Input/Pre EQ for safety. FX order matters (de-ess after saturation/comp, reverb last). **No limiter per channel** — master stage only. Wet pass offline — separate pilot/script (`[VERIFY]` / planned). Owner decision (2026-12-27): **FR-RTM-15 cancelled** (own console; what matters is snapshot/rollback).

**Two-pass schemes (owner decision):**

- **Rap** — *pass 1:* record wet (USB Sends tap **POST**): strip HPF 90–100 / Gate EXP2 / PEQ / Comp 3:1 + **FX1 Tube Stage → FX2 DeEsser → FX3 Fair Comp → FX4 Plate (light)** — bake tone; *pass 2:* light master wet-pass (JSON `docs/presets/xr18-master-chain.json`): L/R linked, strip HPF 25 / PEQ ±1–2 dB / Comp 2:1 + **FX1 Combinator** (glue) → **FX2 Fair** (light) → **FX3 Exciter** → **FX4 reserve** (no second reverb / de-ess if already baked).
- **Concert** — record **dry** (tap PreEQ) → single master/track wet-pass (4 FX). Always keep a **dry duplicate** when recording wet; don't bake what you may regret (limiter / final reverb → later pass or R6).

**Multi-pass reamping (N rounds):** feasible — each round = file play → XR18 channel/FX (**4 engines reconfigured per round via OSC**) → capture tap POST → next round; N rounds × 4 FX (e.g. 6 rounds = up to 24 sequential FX stages, same engines reused). Constraints: realtime per round (3-min track = 3 min/round), re-align each round, headroom peaks **−6…−3 dBFS**, measure LUFS/TP every round, digital USB loop = no A/D loss. Avoid stacking heavy non-linear (comp/saturation) or reverb every round (diminishing returns) — default cap **2–3 purposeful passes**, keep dry reference. Orchestration script `scripts/ops-audio/xr18_wet_pass.py` — **TODO / follow-up (not built)**.

## 5. Pitfalls (verified facts) `[FACT]`

- **Fader ignored while volume automation is active** (`setTrackGainDb` does not overwrite the curve): clear curve `"automation":[{"trackIndex":N,"points":[]}]` or use UI (v7: tom1 "unchanged" while curve alive).
- **pair-member fader/pan/wheel with a curve** works via pair gesture only in **0.1.6+** (`0.1.5` fails with `Track belongs to a linked pair…`).
- **GUI vs CLI:** GUI `Export mix` renders the current live mix; CLI `--export-regions` applies the **saved scene** of the region — unsaved edits lost → `Store current mix as scene` or `Scenes follow regions` mode.
- `rrsMonitorLimiter` (LIM) is **not part of** offline render (FR-LIM-5) — headphone protection, not mastering.
- **MP3 duration = WAV + 1–2 MPEG frames** (LAME delay 576 + POSTDELAY); **MP3 TP warning is not an error** (WAV stays the reference; TP may rise — measure with `ffmpeg ebur128=peak=true`).
- `report.json` is `<name>.report.json` next to WAV (no `.wav` in name: `NN_label.report.json`).
- **MP3 on by default** (0.1.7); disable via `--no-mp3` or toggle in `Export settings…` (stored in `.trackedit` `rrsExportSettings`); `--mp3-tags` with `--export-regions` forbids `title`.
- `solo` is disabled in offline render (`soloBypassForRender`) — per-track measurements via `mute`.
- `playback_selftest` — known ASan flake (rerun).
- Mac dmg build after version bump is full and long (operator's 0.1.7 session — ~1.5 h; HANDOFF records 569–1120 s builds without dmg — `[VERIFY]`).
- Temp WAV probes in `$TMPDIR` (tens of GB) — clean after delivery; `measure-links/` — ASCII symlinks for `--measure` (Cyrillic in paths).

## 6. Refs

`MIXING_GUIDE.md` (method, §2 targets, §3 gain staging, §4 roles, §8 master/Pre-Gain, §10 workflow) · `MONO_CHECK.md` · `PLUGIN_SET.md` · `USAGE_RU.md` §21 / `USAGE.md` §21 (MP3, `Export settings`) · `MANUAL_TEST_MP3.md` · `docs/presets/README.md` · `scripts/ops-audio/README.md` · `~/concerts/_acceptance/ROUTING_XR18.md` · `PLAN_MIX_MASTERING.md` · `PLAN_STUDIO_LEVEL.md` · `~/concerts/rap-061226-delivery/report.md`, `~/concerts/concert-19-12-2026-full/delivery/report.md` · `$TMPDIR/opencode/concert-19-12-2026-full-analysis/` (`plan-v2-changes.md`, `release-v7.md`, `drums-report.md`, `regions-report.md`) · `$TMPDIR/opencode/rap-061226-analysis/` (`report-v2.md`, `report-fade.md`, `design-proposal.md`).

## 7. Audio session log (append-only)

Rule: at the end of each audio session append **1–2 lines** here (date / what / what worked / what not) — not in HANDOFF.

- **2026-12-26 `concert-19-12-2026-full` v2–v7** — 29-region analysis, MixRecipe v5 (trims −12, HPF/EQ/comp, glue+AUPeakLimiter). Worked: per-scene Pre-Gain from probe (v2 7.25…14.75); owner edits (bd −9, hat_l −15, BI pan 0) via `--apply-mix` + `--verify`. Not: `tom1` edit ignored with live volume automation (cleared `points: []`); after v6/v7 crest grew → hold-back → Pre-Gain recompute (v7 9.0…17.0). v7 delivered: 29 WAV+MP3+report, suffix ` (Doob Live 191226)`, `shasum -c` 87/87.
- **2026-12-27 `concert-19-12-2026-full` v8 (BI)** — hat_l −21, aux +2 in scenes 15–29; 2 Pre-Gain rounds (10.0…14.25); BI-only delivery (15 MP3), 0 issues. Worked: owner edits kept via `make_v8bi_recipe.py` (scene 7 pan, scene 18 aux_r). Not done: raw clipping (declip outside studio).
- **2026-12-27 `rap-061226-*` Quality V2 + fade** — one calm vocal chain over 25 regions (vocal RMS −22.5, beat −23, −14.0/−1.0). Worked: staged apply `pluginsExact` for builtin/AU order; Pre-Gain calibration; fade `automation + pairAutomation` 4 s → −60 dB; 25/25 MP3, 0 issues. Not: A/B/C presets v1 (cancelled), noisy gate, declip.
- **2026-12-27 XR18** — OSC recon (`ROUTING_XR18.md`), studio FX equivalents (`$TMPDIR/opencode/xr18-fx-equivalents.md`), console recording chain approved by owner (`docs/presets/xr18-vocal-chain.json`), FR-RTM-15 cancelled. Wet pass offline — planned. Two-pass schemes (Rap wet→master wet; Concert dry→wet) and multi-pass reamping protocol documented; master wet-pass preset `docs/presets/xr18-master-chain.json`; `scripts/ops-audio/xr18_wet_pass.py` TODO.
- **2026-12-28 studio 0.1.8 (Bézier in/out handles)** — automation lane shows two handles per selected point (in edits previous point's `curve` / left segment, out its own / right segment; first out only, last in only, 1 point none); TE stores one `curve` scalar per segment -> same-segment handles sync (engine limit); double-click either handle = Linear, one undo `Curve shape`. Owner **accepted 0.1.6 and 0.1.7**; **Epic 10 postponed**, **loop-record deferred**; XR18 **two-pass** (4 FX on record + 4 FX on work/export; `docs/presets/xr18-master-chain.json`).
- **2026-12-29 studio 0.1.9 (polish)** — no audio-path/feature change: punch close keeps the take (no muted window without a replacement, per-track coverage), reopen minors, automation review nits, LAME guard in CI; owner **accepted 0.1.8**; **Epic 10 postponed**, **loop-record deferred** (duplicates as clips/takes); temp cleanup (~170 GiB free).
