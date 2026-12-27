# scripts/ops-audio — audio-pipeline ops scripts (NOT part of CMake or the studio)

> Language: EN (token economy). User-facing docs (USAGE_RU, HANDOFF, reports) stay RU.

Moved from temp session dirs 2026-12-26/27 (`$TMPDIR/opencode/concert-19-12-2026-full-analysis/`, `$TMPDIR/opencode/rap-061226-analysis/`) where working data sat beside them (`au-states/`, `regions-metrics.json`, `metrics.json`, `room-analysis.json`, `plan-draft.json`, `recipes-v2/`, `pg-map-*.json`, `v8-final-wav/`, `final-fade-wav/`). Scripts use `A = Path(__file__).resolve().parent` — run from the data dir (copy the script there) or edit the path. **Absolute paths in code (don't move to another host without edits):** `~/concerts/*`, `/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio`, `/opt/homebrew/bin/ffmpeg|ffprobe`, `.../concert-master/.venv/bin/python` (`render_fade_check`-class scripts are outside this set). Syntax checked with `python3 -m py_compile`; runtime deps: Python 3.12, `numpy`/`scipy`/`soundfile` (venv `concert-master`), `ffmpeg`/`ffprobe`, installed `raw-radio-studio`.

| File | What it does |
|---|---|
| `analyze.py` | streaming per-region concert raw analysis (RMS/peak/TP-est/LUFS/bleed/clips) → `regions-metrics.json` + CSV |
| `analyze_drums2.py` | second pass: hat spill and tom balance per region (read-only) |
| `make_plan_v2.py` | MixRecipe v5 draft generator (gain staging −12 dBFS, HPF/EQ/comp/master) from `regions-metrics.json` + `notes.json` (+ owner edits in code: bd +3, hat_l −3) |
| `make_v8bi_recipe.py` | builds BI v8 recipe from current session scenes (keeps owner edits) + new Pre-Gain map |
| `validate_recipe.py` | strict v5 recipe check (keys, types, allowlist) before `--apply-mix` |
| `measure_final.py` | re-measure `delivery/` (WAV + MP3): `raw-radio-studio --measure` + `ffmpeg ebur128=peak=true` |
| `measure_v8bi.py` | measure WAV NN 15..29 from the render dir: `report.json` + ffmpeg |
| `finalize_v8bi.py` | final BI v8 release build (regions 15–29): MP3 320 + ID3v2.3 + tracklist/report/checksums + checks |
| `release_v7_docs.py` | v7 release docs: tracklist, `checksums.sha256`, `report.md` from `measure.json` |
| `retag_release_suffix.py` | append a title suffix without re-render (WAV `LIST/INFO INAM`, ID3v2.3 `TIT2`, file names) |
| `analyze_rap.py` | per-region rap session diagnostics (`mic`, `room_l/r`: LUFS, RMS, f0, clips, noise, pauses) |
| `analyze_room.py` | `room_l/room_r` diagnostics: instrumental or room (coherence with mic, rhythm, spectrum) |
| `make_rap_recipes_v2.py` | generator of 25 Quality V2 recipes (HPF/EQ/comp/air/de-ess/reverb, scene gain, Pre-Gain) |
| `stage_apply.py` | staged apply: chain of `pluginsExact` snapshots (builtin/AU order as in recipe) + final apply |
| `apply_all.py` | apply staged recipes to all `rap-061226-*` sessions, verify, scene check, raw fingerprint |
| `add_fade_rap.py` | fade-out recipe generator: `automation[]` on mic + `pairAutomation[]` pair_room (4.0 s → −60 dB) |
| `apply_fade_rap.py` | backup + apply fade recipes to 18 sessions; check chains/scenes/curves/raw |
| `finalize_v2.py` | Quality V2 delivery build: WAV render to temp, MP3 320, tags, reports, checksums |
| `finalize_fade.py` | V2 + fade delivery build: MP3 + docs + checksums, WAV/MP3/fade measurements |
| `fix_pg_fade.py` | spot Pre-Gain fix for 3 sessions via sparse recipe (keeps automation/curves) |
| `rap_release_docs.py` | `rap-061226` release docs (tracklist/checksums/report from measurements) |
| `probe_all_v2.py` | probe render of all 21 rap sessions to temp + `ebur128` measurement |
| `xr18_wet_pass.py` | **planned / TODO (not built)** — multi-pass / multi-round wet-pass orchestrator: N rounds (file play → OSC reconfigure XR18 FX per round → capture tap POST), snapshot/rollback, per-round align + LUFS/TP measurement |

Assumptions: XR18 is **not** controlled by the studio (OSC tools — `~/concerts/_acceptance/loopback/`, routing — `~/concerts/_acceptance/ROUTING_XR18.md`); `~/concerts` — read-only, writes only with explicit owner permission; `--apply-mix` writes to `<slug>/studio/` — backup `studio.before-*` first, GUI session closed (one writer). Not part of CI/CMake.

**CAPTURE:** after an audio session — 1–2 lines in `docs/AUDIO_PLAYBOOK.md` §7 (what worked/not); numbers — to `docs/presets/*.json` (+ `docs/presets/README.md`); new ops scripts — here, with a table row above.
