---
name: studio-dev
description: Development workflow for raw-radio-studio — build, tests, ASan gate, code review, branches/commits, docs, release bump/tag, dmg build and install. Use when the user mentions сборка, тест, ASan, ctest, ревью, ветка, коммит, merge, релиз, bump, тег, dmg, devops, локальная сборка, 105, fast-set, check_ui_ascii.
---

# studio-dev — how to work in this repo

> Language: EN (token economy). User-facing docs (USAGE_RU, HANDOFF, reports) stay RU.

1. Read `docs/DEV_PLAYBOOK.md` (digest) + `docs/DEVELOPMENT.md` (gate/DoD canon) + `AGENTS.md` (repo map, iron rules). Living status — `docs/HANDOFF_MIX_MASTERING.md`.
2. Mac smoke: `scripts/local-macos-build.sh --test` (incremental — `--jobs 4`); full `ctest` and ASan — Linux machine (105) only, those are the canonical numbers (ASan 12/12 — gate 2).
3. Process: branch from `main` → `git commit -s` (DCO) → `code-reviewer` **approve** (not the author) → delta review of fixes → ASan 12/12 → merge `--no-ff --signoff` → docs (`docs-writer`) → release bump/tag/push → `devops` dmg/build/install → owner acceptance (never declare accepted).
4. Pitfalls: version bump = full Mac build (~1.5–1.7 h); never share the work tree across parallel sessions (`git archive <sha>` snapshot + `third_party/*` symlinks, or worktree); `playback_selftest` is an ASan flake (rerun); LAME without ASan/LSan, guard `scripts/check-lame-bundle.sh`; `~/concerts` with explicit owner permission only; temp in `$TMPDIR/opencode` and clean up; no secrets committed.
5. CAPTURE: process lessons — 1–3 lines in `docs/DEV_PLAYBOOK.md` §3; package facts — in HANDOFF/GAPS.
