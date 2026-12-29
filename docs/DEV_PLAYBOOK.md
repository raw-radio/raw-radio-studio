# DEV_PLAYBOOK — how to work in this repo (build, tests, process, pitfalls)

> Language: EN (token economy). User-facing docs (USAGE_RU, HANDOFF, reports) stay RU.

Short digest for agents/sessions. Canon — `docs/DEVELOPMENT.md` (gates, DoD, review), `AGENTS.md` (repo map, iron rules), `docs/HANDOFF_MIX_MASTERING.md` (living state). Here — the minimal set so you don't reread everything. Tags: `[FACT]` · `[GUIDE]` · `[VERIFY]`.

## 1. Build and tests

```bash
git submodule update --init          # JUCE, Tracktion Engine, Signalsmith Stretch (pins — DEPENDENCIES.md)
# Mac (throttled smoke; --test = fast set: unit + concert_check_helpers + ui_ascii, ~3–14 s):
scripts/local-macos-build.sh --test                 # cold: --jobs 2 (default)
scripts/local-macos-build.sh --jobs 4 --test        # incremental: --jobs 4 (~2×)
# Linux machine (105) — CANONICAL numbers (gate 2):
cmake -S . -B ../build-asan -DCMAKE_BUILD_TYPE=RelWithDebInfo -DRAW_RADIO_STUDIO_ENABLE_ASAN=ON
cmake --build ../build-asan --parallel 12
ctest --test-dir ../build-asan --output-on-failure          # expect 12/12
```

- **12 CTests**: `grep -c add_test CMakeLists.txt` → `12`; Mac `--test` runs **fast set 3/3** (unit + `concert_check_helpers` + `ui_ascii`). Mac `--test-all` hangs on integration (no CoreAudio context) — full `ctest` on Linux only.
- **Canonical gate-2 (decision 2026-12-22):** incremental ASan build + full `ctest` **12/12** on 105; Release 12/12 optional (before release/dmg). CI is **not a gate** (only `workflow_dispatch` or tag `v*`; `gh workflow run ci.yml --ref main`, ~6 min warm; red optional run = finding, not a block).
- `python3 tools/check_ui_ascii.py src --i18n` — UI ASCII/EN-keys check (must be OK).
- `git submodule update --init` — non-recursive; nested Tracktion→JUCE over SSH breaks `--recurse-submodules`.
- Sync to 105: `rsync -a` keeps old mtimes → `rsync --no-times` / `touch` / delete objects, else `cmake --build` silently skips the file (rebuild must be visible in the log).

## 2. Change-package process

1. **Branch from `main`** (one logical change); commits **DCO**: `git commit -s` (no CLA).
2. **Self-check** (diff, RT-safety: no alloc/lock/logs in audio callback, see `AGENTS.md`).
3. **Code review** — separate agent `code-reviewer`, not the author: `approve` on that exact commit is mandatory; remarks → fixes as **new commits** → review the **delta** (history not rewritten). Blocker/major closed before merge (major — or follow-up with a requirement ID).
4. **Gate 2**: ASan `ctest` 12/12 on 105 (may run in parallel with delta review of the final sha).
5. **Merge** `--no-ff --signoff` (in practice `merge: …` + `-s`); then docs commit (`docs-writer`).
6. **Release**: bump version (`CMakeLists.txt` VERSION + CHANGELOG) → tag `vX.Y.Z-alpha` → push.
7. **devops**: snapshot build → `make-dmg.sh` → atomic install → write sha256/`--version` to HANDOFF → **owner acceptance** (manual checklists `MANUAL_TEST_*.md`) — **never report as accepted** before actual acceptance.

Gate/DoD details — `DEVELOPMENT.md` §1–§3; living state/queue — `HANDOFF_MIX_MASTERING.md` (top snapshot) and `EPIC*_GAPS.md`; requirements — `STUDIO_SPEC.md`.

## 3. Pitfalls (verified) `[FACT]`

- **Version bump in `CMakeLists.txt` = full Mac rebuild** (compile defs change every TU): measured 0.1.5 — 5636 s (~1:34), 0.1.6 — 5959 s (~1:41:39) on throttled Mac (default `--test`). Plan ahead; incremental packages without bump take minutes.
- **Parallel branch/build in the same tree breaks the build** (0.1.6: integration link failed due to a neighbouring session's WIP). Working trick: `git archive <sha>` to `$TMPDIR/opencode/rrs-<NN>-clean` + symlinks `third_party/*` (or separate `git worktree`); never share the tree across sessions.
- `playback_selftest` — known ASan flake (11/12 → rerun gives 12/12); recorded in `EPIC7_GAPS.md`. Other known flake — `Epic 5: MIDI input…`.
- **LAME** (`third_party/lame/`, shared `libmp3lame`) is **not** wrapped with sanitizers (`raw_radio_studio_apply_sanitizers` only on main/tests/integration) — ASan/LSan on it is no gate; LGPL invariants checked by `scripts/check-lame-bundle.sh` (texts, no mpglib/frontend, no `mpg123_*`, dynamic linking `DT_NEEDED`/`@rpath`). Since 0.1.9 the guard also runs in **CI** (`.github/workflows/ci.yml`, build mac/linux + asan; `grep -c`, `find` empty → exit 1) — not yet observed in a real Actions run (locally/YAML verified).
- `~/concerts` (owner sessions) — **read-only / explicit permission**; before any `--apply-mix`/open — backup `studio.before-*`.
- Temp artifacts in `$TMPDIR/opencode` (`rrs-*-clean`, `*-analysis`, WAV probes) clean after delivery; `$TMPDIR` is not storage.
- Secrets/tokens and private addresses (105, logins) **never commit** (public repo); docs get variable names/placeholders only.
- Docs via `docs-writer`, in the same package or a separate docs commit: `USAGE*`, `STUDIO_SPEC.md`, `EPIC*_GAPS.md`, `HANDOFF*` (don't rewrite someone's living text without reason).
- `.opencode/` is gitignored: local skills/agents (`docs/skills/*` + copy in `.opencode/skills/`).

## 4. Knowledge map

| Topic | Where |
|---|---|
| Audio/processing/sessions | `docs/AUDIO_PLAYBOOK.md`, `docs/presets/`, `scripts/ops-audio/` |
| External research/plugins/XR18 | `docs/SOURCES.md`, `docs/PLUGIN_SET.md` |
| Code/process/build | this file, `docs/DEVELOPMENT.md`, `AGENTS.md` |
| Requirements/decisions | `docs/STUDIO_SPEC.md`, `docs/adr/` |
| Living status | `docs/EPIC*_GAPS.md`, `docs/HANDOFF_MIX_MASTERING.md` |
| Skills | `docs/skills/` (`audio-playbook`, `studio-dev`) |

## 5. CAPTURE (rule)

After a package: code/build/release → facts in `HANDOFF_MIX_MASTERING.md`/`EPIC*_GAPS.md`; operational lessons → 1–3 lines in `docs/DEV_PLAYBOOK.md` §3 (if a new pitfall); audio session → 1–2 lines in `docs/AUDIO_PLAYBOOK.md` §7; research/sources → 3–10 lines in `docs/SOURCES.md`.
