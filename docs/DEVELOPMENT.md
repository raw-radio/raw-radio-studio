# Development process and definition of done

> Applies to **every change package** — one commit or a series — in this repository. It defines the
> order of the gates and what «done» means; it complements [`../CONTRIBUTING.md`](../CONTRIBUTING.md)
> (DCO sign-off, PR flow) and does not replace it. Delivered/open state lives in
> `docs/EPIC*_GAPS.md`; the requirements live in [`STUDIO_SPEC.md`](STUDIO_SPEC.md).

## 1. The gate order

A change package travels through the gates **in order**. Since **2026-12-15** CI is **not a required
gate** (owner decision): the loop is local — gate 1 (the change), a local build/smoke
(`scripts/local-macos-build.sh --test`), gate 2 (Release + ASan `ctest` on the Linux build machine),
gate 3 (`approve`) and the owner's acceptance — then the merge. CI runs only on demand
(`workflow_dispatch`) or on a release tag (`v*`); it does not run on pushes to `main` or on pull
requests, and it does not block a merge.

**This question is closed (owner decision, 2026-12-15). Do not re-open it and do not add CI as a
merge/acceptance gate again; CI is optional evidence only.**

| # | Gate | Who | Evidence |
|---|------|-----|----------|
| 1 | The change is made and self-checked — scoped, one logical change, RT-safety kept | author | diff |
| 2 | **Local gates**: full `ctest` on the dedicated Linux build machine in **Release** *and* **ASan** (`-DRAW_RADIO_STUDIO_ENABLE_ASAN=ON`) — the canonical numbers | author | CTest output (12 CTests green in both builds; see `README.md` §Tests) |
| 3 | **Code review — `approve`** by an independent reviewer (`code-reviewer`), never the author of the change | reviewer | review verdict naming the reviewed commit |
| 4 | **CI — optional** — jobs `build` (macOS + Ubuntu 24.04) and `asan` in [`.github/workflows/ci.yml`](../.github/workflows/ci.yml). Runs only on `workflow_dispatch` or a `v*` release tag (**never** on pushes to `main` or on PRs); **not required** for the owner's acceptance or for the merge (owner decision, 2026-12-15). Run one when the package goes to a release or a cross-platform confirmation is wanted | pipeline (optional) | CI run of the candidate, if one was run |
| 5 | **Owner acceptance** on the Mac / real hardware with the packaged build | owner | recorded in `docs/EPIC*_GAPS.md` |
| 6 | **Commit / merge** (DCO `-s` on every commit); a tag only at the end of the plan's stage sequence | author | git |

Notes:

- **Local macOS builds are allowed — throttled, and only as a smoke check.** A full JUCE + Tracktion
  build used to paralyse the working Mac; it is now run with CPU/IO throttling by
  `scripts/local-macos-build.sh` (Ninja, `build-macos/`, `taskpolicy -b` + `nice -n 20`, `-j 2` by
  default with `--jobs N`, `--test` | `--test-all`, `--clean`, `--help`, ccache). Its purpose is a fast
  compile/link/`ctest` smoke loop **while writing code**. It does **not** replace gate 2: the macOS
  build is one platform in one configuration, its run is not evidence for an NFR, and the canonical
  Release + ASan `ctest` numbers come only from the Linux build machine.
- **Measured timings of one machine — not a norm.** Apple Silicon, 10 cores, 16 GB, at `-j 2`:
  cold run — configure **105 s**, build of 264 targets **49 min 13 s**, `build-macos/` 225–227 MB,
  ccache 276 calls / 65 hits (23.55 %, all preprocessed); warm run — configure 8–9 s, **336 s** for
  an incremental change touching 15 targets, **2 s** with nothing to do. The machine stayed usable:
  load 6.0–6.7 at peak, swap 566–574 MB of 2048 and flat, `ps -A` latency 36–41 ms, no thermal
  warnings. Treat these as a data point for this Mac, never as an acceptance number or a budget.
- **Parallelism.** `--jobs 4` is recommended for **incremental** runs (≈2× faster, 4 of 10 cores on
  that machine); keep the cold build at the default `-j 2`. Above 4 the gain was < 10 % — the build
  becomes link/memory bound. Re-check `--jobs 4` on a second incremental run before treating it as
  settled.
- **CMake 4.5.1 is fine for this tree.** The repo minimums are 3.10 / 3.15–3.20 / 3.22, and a real
  configure on 4.5.1 succeeded: the `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` fallback baked into the
  script was not needed, and a `cmake@3` install is not required. Keep the fallback as a safety net.
- **On a Mac use `--test`; the integration suite belongs to the Linux machine.** `--test` runs the
  fast, device-free set — the doctest unit binary plus the two non-audio checks
  (`raw_radio_studio_concert_check_helpers`, `raw_radio_studio_ui_ascii`), per-test timeout
  `CTEST_FAST_TIMEOUT` (default **300 s**); no Tracktion device context is created, so it finishes in
  seconds. `--test-all` runs the **full** `ctest` with `CTEST_TIMEOUT` (default **900 s**) — on a Mac
  the headless integration binary cannot bring up a CoreAudio context (no `Info.plist` / permission)
  and blocks in `tracktion::engine::DeviceManager::addContext` until the timeout, so that run is slow
  and may end red for environmental reasons. The full suite is a Linux-machine job.
- **A machine with too few input channels skips, it does not fail** (`1930de3`): the shared
  classifier in `tests/concert_check_helpers.py` recognises a genuine channel shortage and skips
  with the reason (`needs 2 input channels, device exposes 1`), while a real failure stays `FAIL`.
  The CMake `*_skip` cases now actually assert that a skip happens — `--expect-skip` exits **3**
  when the check does *not* skip, so a regression in the classifier cannot stay green.
- **Syncing to the build machine: `rsync -a` preserves the local mtimes.** After a rollback or a
  branch switch a file can therefore be *older* than its object file, and `cmake --build` silently
  skips it — the gate would "verify" a stale binary (seen once in practice). Procedure before
  gate 2: sync with `rsync --no-times` (the receiver stamps the transfer time), or `touch` the
  affected sources, or drop the matching objects/`build` tree — then confirm in the log that the
  build really recompiled and relinked. This is how mtime-based incremental builds behave; it is
  not a defect in the build machine or the script.
- **A green CI is not a review.** Gate 2 (and gate 4, when it is run) prove that the code compiles and
  the suite passes; they do not see contract regressions, missing guards or wrong-by-design behaviour.
- **Why CI is local-first (owner decision, 2026-12-15; supersedes the final-only decision of
  2026-12-11).** The gate that gives the signal is gate 2 on the Linux build machine; a CI run added
  waiting time (and repeated macOS-runner capacity failures) without adding evidence. The loop is:
  `scripts/local-macos-build.sh --test` (the ~3 s fast set) as a smoke, `packaging/macos/make-dmg.sh`
  for an **unsigned dmg of the same kind CI builds**, and gate 2 for the canonical numbers. CI
  (`workflow_dispatch`, or a `v*` tag for a release) is run on demand, not per candidate.
- **Install artefacts.** If the candidate is built by CI, install its artefact; if it is built
  locally, install the local dmg and record its `sha256` in the docs/handoff, so the acceptance names
  exactly what was installed. Unsigned either way (notarisation is deferred).
- **The merge condition (owner decision, 2026-12-15):** CI is not a gate. A package is merged when
  gate 2 is green on the Linux machine, the review says `approve` (gate 3) and the owner has accepted
  it (gate 5) — a CI run is optional evidence, not a prerequisite, and a red optional CI run is a
  finding to look at, not an automatic block.
- The owner's acceptance is on **real material and real hardware** — spec §9 «Acceptance evidence»
  and, for stage R1, [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §1.6; a synthetic fixture or a headless
  `--verify` is not an acceptance.
- Tagging: no `v*` tag until the plan's stage sequence for the release is complete (C16 of
  [`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md)).

## 2. Definition of done — the checklist

A task is done only when **every** box below is ticked. A stage is done when all of its tasks are.

**Code and tests**

- [ ] The package is scoped and contains one logical change; commits are DCO-signed (`git commit -s`).
- [ ] Full `ctest` green on the Linux build machine in **Release** *and* **ASan** — the canonical
      numbers; no test silently turned off or weakened to make it pass (skips that require a device
      keep exit 0, see `README.md` §Tests). A local macOS build (`scripts/local-macos-build.sh`) is
      an optional smoke check, not evidence for this box — on a Mac use `--test` (the fast, device-free
      set: unit binary + the two non-audio checks); `--test-all` runs the full suite, whose integration
      binary blocks without a CoreAudio context (`DEVELOPMENT.md` §1).
- [ ] **RT-safety**: nothing allocates, locks, logs or `fsync`s on the audio callback — work is
      handed to the message thread (`AGENTS.md` iron rule 3).
- [ ] New pure computation (frames↔seconds, zoom/snap, fader/pan law, link pairs, loudness
      tolerances, channel lengths) is covered by unit tests; a fixed bug has a test that fails
      before it.
- [ ] **Code review: `approve`** (§3) — the verdict names the reviewed commit.
- [ ] **CI (optional)** — `workflow_dispatch` or a release tag (`v*`) only; **not required** for the
      merge or the acceptance (owner decision, 2026-12-15, §1) — tick it as N/A when no CI run was
      made. If a run is made, it is green on the final candidate (`build` + `asan`). If the candidate
      was built locally, its dmg `sha256` is recorded.
- [ ] Blockers and majors are closed, or explicitly carried as follow-ups with a written reason
      (§3.4).

**Acceptance and documentation**

- [ ] The observables of the task's «Acceptance» section are demonstrated (log, screenshot, rendered
      measurement) — not asserted.
- [ ] The result is recorded in `docs/EPIC9_GAPS.md` (recording stages also in
      [`RECORDING_SOAK.md`](RECORDING_SOAK.md)); «not measured» is stated as such.
- [ ] Docs are updated in the **same** package: `USAGE*.md`, `STUDIO_SPEC.md` §3.9–§3.14 / §9,
      the gap files, and `README.md` status lines.
- [ ] Owner acceptance on the Mac / hardware passed (stage-level gate), with the build identifier
      recorded.
- [ ] Nothing was tagged, published or announced beyond what the plan allows.

## 3. Code review — the mandatory gate

### 3.1 Who reviews

An **independent reviewer** — a separate `code-reviewer` agent/session, never the author of the
change (an author reviewing their own work is a self-check, i.e. gate 1, not a review).
`qa` may add regression evidence, `docs-writer` may check doc consistency, but neither substitutes
for the review verdict.

### 3.2 Scope of one review

The review covers the **whole package** `A..B` (not the last commit only): correctness against the
requirement text, RT-safety, data safety, contract/API regressions, and cost of the change, plus
whether the tests actually exercise the behaviour claimed in the acceptance section.

**What is always reviewed:** `src/**`, `tests/**`, `CMakeLists.txt`, `.github/workflows/**`,
`packaging/**` and any other build/CI configuration.

**What is reviewed selectively:** documentation. Spec, ADR, process files (`DEVELOPMENT.md`,
`CONTRIBUTING.md`, `AGENTS.md`) and the status lines that describe the change are reviewed together
with the code package they belong to; a typo/link/formatting fix in prose does not need a review.

### 3.3 Findings, fixes and the delta review

1. The reviewer returns findings with severity: **blocker / major / minor / nit**.
2. The author fixes them in **new commits** on the same branch — the reviewed history is not
   rewritten, so the delta stays auditable.
3. The next review covers **only the delta** (`reviewed commit..new HEAD`), unless the delta touches
   something the earlier review did not see (new files, new contract surface) — then that part is
   reviewed in full.
4. `approve` is given on a **specific commit**. Any later change invalidates it and needs a delta
   review; the artefact of the approved commit is what gets installed (local dmg or CI artefact —
   record its `sha256`).

### 3.4 Severity policy

| Severity | Examples | Rule |
|----------|----------|------|
| **Blocker** | crash / null dereference, data loss, security hole, regression of a contracted guarantee (e.g. the master-plugin output protection of FR-CAP-27 — off = 0 dBFS, on = ceiling, bypassed in render — or a `cm`-format invariant), silent change of a frozen interface | **must** be fixed before the merge — no follow-up allowed |
| **Major** | wrong behaviour in a real workflow without data loss, missing guard on an advertised requirement, test that cannot fail | fixed before the merge, **or** carried as a follow-up with the reason, the impacted requirement ID and the planned stage written into `docs/EPIC*_GAPS.md` |
| **Minor / nit** | style, naming, dead code, message wording | author's discretion; if skipped, the reason is one line in the review reply |

No build is installed and no next stage starts on a package with an open blocker or an unrecorded
major.

## 4. Relationship to the other documents

- [`../CONTRIBUTING.md`](../CONTRIBUTING.md) — DCO sign-off, PR flow, code style (unchanged; this
  file does not redefine them).
- [`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md) §10 — the epic-9 task-level definition of done;
  it points here for the gate order.
- [`EPIC7_GAPS.md`](EPIC7_GAPS.md) — the ASan gate details (build option, suppressions, CI job) and
  the known integration-suite flake.
- [`EPIC9_GAPS.md`](EPIC9_GAPS.md) — live epic status, acceptance evidence, and the record of why
  this gate became mandatory (§7.1).
