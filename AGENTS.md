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
  `grep -c add_test CMakeLists.txt` = 12. Case counts **as of `4e238ac`**: unit **149**,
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
- **CI is the final gate, not a per-commit one (owner decision 2026-12-11).** During development the
  loop is local: `--test` (~3 s fast set) as a smoke, `packaging/macos/make-dmg.sh` for an unsigned dmg
  of the same kind CI builds, and gate 2 on the Linux machine for the canonical numbers. CI
  (`ubuntu`/`macos`/`asan`) runs **once on the final candidate**, before the owner's acceptance and the
  merge — that green run stays mandatory. Record the local dmg's `sha256` when the candidate is built
  locally.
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
- **VST2 / CLAP unsupported**; LV2 opt-in (`-DRAW_RADIO_STUDIO_ENABLE_LV2=ON`).

## Contributing & licence — [`CONTRIBUTING.md`](CONTRIBUTING.md): **DCO sign-off** (`git commit -s`), no CLA. **AGPLv3**: [`LICENSE`](LICENSE), [`NOTICE`](NOTICE), [`LICENSES/`](LICENSES/).
