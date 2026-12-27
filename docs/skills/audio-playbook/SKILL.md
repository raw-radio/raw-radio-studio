---
name: audio-playbook
description: Audio processing playbook for raw-radio-studio — mixing, mastering, vocal chains, rap sessions, concert mixes, loudness/true-peak, Pre-Gain calibration, fade automation, MP3/ID3/delivery, XR18 console chain and wet-pass, audio structure/reference analysis, plugin and doc research. Use when the user mentions сведение, мастеринг, микс, вокал, рэп, концерт, XR18, wet-pass, MP3, loudness, LUFS, сцены, fade, automations, delivery, rap-061226, concert-19-12-2026, анализ структуры/референсов, плагины, research, or asks how to process audio in the studio.
---

# audio-playbook — raw-radio-studio audio sessions

> Language: EN (token economy). User-facing docs (USAGE_RU, HANDOFF, reports) stay RU.

When: audio processing/finishing in the studio (analysis, recipe, `--apply-mix`, render, LUFS/TP, Pre-Gain, fade, MP3/ID3, delivery, XR18, structure/reference analysis, plugin/doc search, research).
Read first (cheap, in this order): (1) `docs/AUDIO_PLAYBOOK.md` — workflow, verified numbers, pitfalls, log; (2) `docs/presets/*.json` — `concert-mix-v8.json`, `rap-vocal-v2.json`, `xr18-vocal-chain.json`; (3) `scripts/ops-audio/README.md` — ready pipeline scripts (don't rewrite); (4) external sources/plugin candidates — `docs/SOURCES.md` (+ `docs/PLUGIN_SET.md`; research → `scout`, result 3–10 lines in `docs/SOURCES.md`, not HANDOFF).

Key rules:
- **Backup `studio.before-*`** before `--apply-mix`; GUI session closed (one writer); `~/concerts` only with explicit owner permission.
- **Scene vs live:** CLI `--export-regions` applies the saved scene; GUI `Export mix` is the live mix (unsaved edits → `Store current mix as scene` / `Scenes follow regions`).
- Targets: concert **−13.5 LUFS / −1.0 dBTP**, rap **−14.0 / −1.0**; ceiling beats target.
- **Pre-Gain calibration:** `limitTruePeak` = hold-back → if LUFS < target raise Pre-Gain (`AUPeakLimiter-pg<N>.json`) by `(TP−LUFS − 12.3)/0.5` dB, step 0.25; probe → measure → repeat.
- Live volume automation overrides the fader (`points: []`); `solo` is off in render; `rrsMonitorLimiter` is not in render; MP3 (0.1.7) is on, `--no-mp3`; MP3 TP warning is not an error.
- XR18: snapshot/rollback only (`~/concerts/_acceptance/loopback/osc_set.py`, dry-run); no limiter per channel.
- **CAPTURE:** audio work → **1–2 lines in the log** `docs/AUDIO_PLAYBOOK.md` §7; research → `docs/SOURCES.md`; code/build/release → `docs/DEV_PLAYBOOK.md` + `HANDOFF_MIX_MASTERING.md`.
