# AGENTS.md — raw-radio-studio

Navigation map for agents/contributors. Project: a free, open-source (AGPLv3) tracking-first
DAW on JUCE + Tracktion Engine (C++20). **[`README.md`](README.md) is the source of truth for state.**

## Repo map

- `docs/STUDIO_SPEC.md` — canonical spec + decisions (D1–D25); roadmap (Epics 0–8) is §9.
- `docs/EPIC2..EPIC5_GAPS.md` — **living per-epic status** (what's delivered / still open).
- `docs/USAGE.md` / `USAGE_RU.md` — UI guide in actual UI names.
- `DEPENDENCIES.md` — pinned commits (JUCE, Tracktion Engine, Signalsmith Stretch).
- `src/studio/` engine/session, I/O, routing, cue mixes, plugin host, MIDI, export; `src/ui/` GUI; `src/main.cpp` entry point + headless flags.
- `tests/` — doctest unit + headless integration; `third_party/` pinned submodules.
- `packaging/`, `.github/workflows/ci.yml`, `assets/`, `LICENSES/`, `NOTICE`, `DCO`.

## Iron rules

1. **Epic status ← `docs/EPIC*_GAPS.md`** — never infer/invent "done" states.
2. **Don't change engine pins** (JUCE/Tracktion/Signalsmith) without reason; exact commits in `DEPENDENCIES.md`.
3. **RT-safety:** no alloc/lock/I-O/logging on the audio callback — hand off to the message thread.

## Commands

```bash
git submodule update --init
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build -C Release --output-on-failure
build/raw_radio_studio_artefacts/Release/raw-radio-studio --version
```

## Builds and tests

- **Local macOS builds are allowed — throttled, and as a smoke check only.** `scripts/local-macos-build.sh`
  wraps the build with Ninja into `build-macos/`, `taskpolicy -b` + `nice -n 20`, `-j 2` by default
  (`--jobs N`, `--test` | `--test-all`, `--clean`, `--help`) and ccache: a fast compile/link/`ctest`
  loop while writing code. It never launches the built app and never packages.
- **Measured once on an Apple Silicon Mac (10 cores, 16 GB), not a norm:** cold `-j 2` — configure
  105 s, build 264 targets 49 min 13 s, `build-macos/` ≈225 MB, ccache 23.55 % hits; warm — configure
  8–9 s, 336 s for 15 changed targets, 2 s with nothing to do; load 6.0–6.7, swap flat at ≈570 MB of
  2048, `ps -A` latency 36–41 ms, no thermals. `--jobs 4` is recommended for **incremental** runs
  (≈2× faster, 4 of 10 cores); the cold build stays at `-j 2` (above 4 the gain is < 10 %).
- **12 CTests** (2 test binaries + 10 headless helpers; the device-free
  `raw_radio_studio_concert_check_helpers` unit test is #12 since `3c2e925`);
  `grep -c add_test CMakeLists.txt` = 12. Case counts **as of `7033e6f`**: unit **150**,
  integration **173** (agent's run; gate 2 on `80f6f78` measured 148/171).
- **A machine that cannot run a check SKIPs it with a reason, a real failure stays FAIL** (`1930de3`):
  no input device, or fewer input channels than the take needs
  (`needs 2 input channels, device exposes 1`). The CMake `*_skip` cases assert the skip —
  `--expect-skip` exits **3** when the check does *not* skip, so a classifier regression cannot stay
  green.
- **On a Mac use `--test`; the integration suite belongs to the Linux machine.** `--test` runs the
  fast, device-free set — the unit binary plus `raw_radio_studio_concert_check_helpers` and
  `raw_radio_studio_ui_ascii` (`CTEST_FAST_TIMEOUT`, default 300 s), no Tracktion device context, done
  in seconds. `--test-all` is the full `ctest` (`CTEST_TIMEOUT`, default 900 s): on a Mac the headless
  integration binary cannot create a CoreAudio context and blocks in `DeviceManager::addContext`
  until the timeout.
- **CI is optional but recommended (owner decision 2026-12-15; the earlier "final gate" rule is
  superseded).** CI runs only on `workflow_dispatch` or a `v*` tag — never on PR/push to `main` —
  and does not gate a merge (see [`docs/DEVELOPMENT.md`](docs/DEVELOPMENT.md) §1). **Recommended:**
  one dispatch run per candidate — `gh workflow run ci.yml --ref main`, then `gh run watch <id>`;
  warm ~6 min total (macOS 1m47s, ubuntu 5m17s, asan 5m36s), gives Linux + macOS + packaging + ASan
  on clean environments; a red optional run is a finding, not a block. Both legs are **self-hosted**: Linux
  (`[self-hosted, linux, x64]`) on the 105 box — user systemd service, runner in `~/actions-runner`,
  no `sudo`, 12 cores / 62 GB, ~42 GiB free on `/home` — and macOS (`[self-hosted, macos]`) on the
  Mac — LaunchAgent, runner in `~/actions-runner`. Trigger with `gh workflow run ci.yml --ref main`;
  watch `gh run watch <id>`, logs `gh run view <id> --log`, artifacts `gh run download <id>`. ccache lives on the runner disks:
  `$HOME/.cache/ccache` (mac 10G, linux 5G) and `$HOME/.cache/ccache-asan` (5G) — `CCACHE_DIR` is set
  from `$GITHUB_ENV` in a step; no `actions/cache`, no `apt-get`/`brew install`. The macOS leg builds
  with Command Line Tools (**no `Xcode.app`**, no `xcodebuild`) and runs **only the fast set**
  (`raw_radio_studio_tests`, `raw_radio_studio_concert_check_helpers`, `raw_radio_studio_ui_ascii`,
  `--timeout 600`); the full `ctest` is Linux-only. No hosted-runner fallback (a one-line `runs-on`
  change to switch temporarily). Do not re-open this policy.
- **Canonical numbers come only from the remote Linux build machine** — Release + ASan `ctest` is
  gate 2 of [`docs/DEVELOPMENT.md`](docs/DEVELOPMENT.md) §1. A macOS build is one platform in one
  configuration: it is **not** evidence for an NFR and does **not** replace that gate, nor CI.
- That machine's address and login live in a private note and must not be committed (public repo);
  its canonical directories are listed there, not here.

## Gotchas

- Linux ALSA `hw` is **exclusive**: PipeWire/PulseAudio holding it → `EBUSY`; **no fallback**.
- **CMake 4.5.1 configures this tree** (minimums 3.10/3.15–3.20/3.22); the script's
  `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` fallback was not needed — `cmake@3` is not required.
- **One audio device at a time** (single input + single output; one clock).
- Plugins host **in-process** (only scan is out-of-process); a crash can take down the host.
- **VST2 / CLAP unsupported**; **VST3 always, AU — macOS only, LV2 — on by default** (`RAW_RADIO_STUDIO_ENABLE_LV2=ON`, `JUCE_PLUGINHOST_LV2=1` on all targets incl. macOS; opt out with `-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF`).
- **The Mac has no `Xcode.app`** — only Command Line Tools (`xcode-select -p` →
  `/Library/Developer/CommandLineTools`; `xcodebuild` unavailable); cmake + Apple clang from CLT build
  the project; code signing / notarisation stay deferred.
- **The 105 runner user has no `sudo`** — `apt-get` and system-level systemd units are not available
  from CI; the pre-installed dev packages are verified, not installed (runner = user systemd service
  `actions-runner.service`, `systemctl --user`, linger on; `jq` absent, `ccache`/`gh` in `~/.local/bin`).
- **Self-hosted CI shares the machines** — the macOS job runs `nice -n 10 --parallel 8` (no
  `taskpolicy -b`); watch the 105 `/home` free space (~42 GiB) and the ccache caps
  (`$HOME/.cache/ccache` 10G mac / 5G linux, `~/.cache/ccache-asan` 5G; `ccache -s` in the job logs).

## Contributing & licence — [`CONTRIBUTING.md`](CONTRIBUTING.md): **DCO sign-off** (`git commit -s`), no CLA. **AGPLv3**: [`LICENSE`](LICENSE), [`NOTICE`](NOTICE), [`LICENSES/`](LICENSES/).
