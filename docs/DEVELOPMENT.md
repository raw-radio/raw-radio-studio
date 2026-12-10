# Development process and definition of done

> Applies to **every change package** — one commit or a series — in this repository. It defines the
> order of the gates and what «done» means; it complements [`../CONTRIBUTING.md`](../CONTRIBUTING.md)
> (DCO sign-off, PR flow) and does not replace it. Delivered/open state lives in
> `docs/EPIC*_GAPS.md`; the requirements live in [`STUDIO_SPEC.md`](STUDIO_SPEC.md).

## 1. The gate order

A change package travels through the gates **in order**. Each one is a hard stop: the next gate is
not started, and **no build is installed and no stage is accepted**, until the previous one passes.
An `approve` from the code review (§3) is a precondition for installation — not a formality after it.

| # | Gate | Who | Evidence |
|---|------|-----|----------|
| 1 | The change is made and self-checked — scoped, one logical change, RT-safety kept | author | diff |
| 2 | **Local gates**: full `ctest` on the dedicated Linux build box in **Release** *and* **ASan** (`-DRAW_RADIO_STUDIO_ENABLE_ASAN=ON`) | author | CTest output (10 CTests green in both builds; see `README.md` §Tests) |
| 3 | **CI green** — jobs `build` (macOS + Ubuntu 24.04) and `asan` in [`.github/workflows/ci.yml`](../.github/workflows/ci.yml) | pipeline | CI run |
| 4 | **Code review — `approve`** by an independent reviewer (`code-reviewer`), never the author of the change | reviewer | review verdict naming the reviewed commit |
| 5 | **Owner acceptance** on the Mac / real hardware with the packaged build | owner | recorded in `docs/EPIC*_GAPS.md` |
| 6 | **Commit / merge** (DCO `-s` on every commit); a tag only at the end of the plan's stage sequence | author | git |

Notes:

- **Never build on macOS.** A full JUCE + Tracktion build paralyses the working machine; builds,
  CTests and packaging run on the dedicated Linux box (its canonical directories and commands are in
  the repo-level `AGENTS.md`, not here — the address is private and must not be committed).
- A green CI is **not** a review. Gates 2–3 prove that the code compiles and the suite passes; they
  do not see contract regressions, missing guards or wrong-by-design behaviour.
- The owner's acceptance is on **real material and real hardware** — spec §9 «Acceptance evidence»
  and, for stage R1, [`EPIC9_GAPS.md`](EPIC9_GAPS.md) §1.6; a synthetic fixture or a headless
  `--verify` is not an acceptance.
- Tagging: no `v*` tag until the plan's stage sequence for the release is complete (C16 of
  [`PLAN_MIX_MASTERING.md`](PLAN_MIX_MASTERING.md)).

## 2. Definition of done — the checklist

A task is done only when **every** box below is ticked. A stage is done when all of its tasks are.

**Code and tests**

- [ ] The package is scoped and contains one logical change; commits are DCO-signed (`git commit -s`).
- [ ] Full `ctest` green on the Linux box in **Release** *and* **ASan**; no test silently turned off
      or weakened to make it pass (skips that require a device keep exit 0, see `README.md` §Tests).
- [ ] **RT-safety**: nothing allocates, locks, logs or `fsync`s on the audio callback — work is
      handed to the message thread (`AGENTS.md` iron rule 3).
- [ ] New pure computation (frames↔seconds, zoom/snap, fader/pan law, link pairs, loudness
      tolerances, channel lengths) is covered by unit tests; a fixed bug has a test that fails
      before it.
- [ ] **CI green** (`build` + `asan`).
- [ ] **Code review: `approve`** (§3) — the verdict names the reviewed commit.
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
   review; the green CI of the approved commit is what gets installed.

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
