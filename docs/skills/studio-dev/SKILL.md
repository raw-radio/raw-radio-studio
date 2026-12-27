---
name: studio-dev
description: Development workflow for raw-radio-studio — build, tests, ASan gate, code review, branches/commits, docs, release bump/tag, dmg build and install. Use when the user mentions сборка, тест, ASan, ctest, ревью, ветка, коммит, merge, релиз, bump, тег, dmg, devops, локальная сборка, 105, fast-set, check_ui_ascii.
---

# studio-dev — как делать в этом репо

1. Прочитать `docs/DEV_PLAYBOOK.md` (выжимка) + `docs/DEVELOPMENT.md` (канон гейтов/DoD) +
   `AGENTS.md` (карта репо, железные правила). Живой статус — `docs/HANDOFF_MIX_MASTERING.md`.
2. Mac-смоук: `scripts/local-macos-build.sh --test` (инкремент — `--jobs 4`); полный `ctest` и
   ASan — только на Linux-машине (105), это канонические числа (ASan 12/12 — gate 2).
3. Процесс: ветка от `main` → `git commit -s` (DCO) → `code-reviewer` **approve** (не сам автор) →
   дельта-ревью фиксов → ASan 12/12 → merge `--no-ff --signoff` → docs (`docs-writer`) →
   release bump/tag/push → `devops` dmg/build/install → owner acceptance (не объявлять принятым).
4. Грабли: bump версии = полная Mac-сборка (~1.5–1.7 ч); не делить рабочее дерево между
   параллельными сессиями (`git archive <sha>` снимок + симлинки `third_party/*` или worktree);
   `playback_selftest` — флейк ASan (повтор); LAME без ASan/LSan, гвард `scripts/check-lame-bundle.sh`;
   `~/concerts` только по явному разрешению; temp — в `$TMPDIR/opencode` и чистить; секреты не коммитить.
5. CAPTURE: уроки процесса — 1–3 строки в `docs/DEV_PLAYBOOK.md` §3; факты пакета — в HANDOFF/GAPS.
