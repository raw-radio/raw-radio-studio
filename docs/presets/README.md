# docs/presets — machine-readable audio-pipeline presets

> Language: EN (token economy). User-facing docs (USAGE_RU, HANDOFF, reports) stay RU.

JSON snapshots of working values from sessions 2026-12-26/27 (number source of truth — session reports and `scripts/ops-audio/`; context/workflow — `docs/AUDIO_PLAYBOOK.md`).
| File | What |
|---|---|
| `concert-mix-v8.json` | `concert-19-12-2026-full` v8 mix summary: targets, trims/HPF/EQ/comp/pan/master, per-block mute, Pre-Gain maps, v8-BI measurements, delivery tags |
| `rap-vocal-v2.json` | Quality V2 for `rap-061226-*`: targets −14.0/−1.0, vocal RMS −22.5, chain (HPF→EQ→comp→air→de-ess→reverb), mastering/Pre-Gain, fade-out, tags, delivery |
| `xr18-vocal-chain.json` | owner-approved XR18 console recording chain (path A): channel strip, FX1–FX4, tap POST on USB Sends, dry copy, constraints |
| `xr18-master-chain.json` | XR18 master wet-pass chain (pass 2 / multi-pass): USB return L/R linked, HPF 25, PEQ ±1–2 dB, Comp 2:1, FX1 Combinator → FX2 Fair (light) → FX3 Exciter → FX4 reserve |

Usage: read/compare values by eye, but **apply** via a derived `MixRecipe v5` (JSON) — `raw-radio-studio --open-project <session> --apply-mix <recipe.json>` (validate — `scripts/ops-audio/validate_recipe.py`; per-region scenes; limiter Pre-Gain — via `AUPeakLimiter-pg<N>.json`). This is a **description**, not a ready recipe: full recipes with scenes come from `make_plan_v2.py` / `make_rap_recipes_v2.py` (Epic 10 / GUI presets — planned).
