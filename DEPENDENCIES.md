# Dependencies

`raw-radio-studio` pins all third-party build dependencies to **exact git
commits** as git submodules (STUDIO_SPEC §5.8 / §8.1). Nothing tracks a floating
branch in CI or release builds.

> **License summary:** JUCE is AGPLv3 (free tier) and Tracktion Engine is
> GPLv3-or-later (free tier). The combined work is distributed under AGPLv3 via
> GPLv3 §13 / AGPLv3 §13. See [`NOTICE`](NOTICE) for the full inventory and the
> licensing composition.

## Pinned git submodules

| Component | Submodule path | Upstream repository | Pinned ref | Pinned commit SHA |
|-----------|----------------|---------------------|------------|-------------------|
| **JUCE** | `third_party/JUCE` | <https://github.com/juce-framework/JUCE.git> | tag `9.0.3` | `be29c81492b6151c8ea8d14c840e1311963b3a83` |
| **Tracktion Engine** | `third_party/tracktion_engine` | <https://github.com/Tracktion/tracktion_engine.git> | `develop` (`VERSION.md` = **3.5.0**) | `2d2d452fd0336805cadb78268436e83b4a9f68e6` |
| **Signalsmith Stretch** | `third_party/signalsmith-stretch` | <https://github.com/Signalsmith-Audio/signalsmith-stretch.git> | tag `1.1.0` | `44c8f865af9da8c29cc4a70a2d5a3ec83639c711` |

Initialise them with:

```bash
git submodule update --init
```

`shallow = true` is set for all of them in `.gitmodules`, so the checkout is
shallow at the pinned commit.

## Vendored LAME 3.100 (MP3 export)

| Component | Vendored path | Upstream | Version | License |
|-----------|---------------|----------|---------|---------|
| **LAME** | `third_party/lame/` | <https://lame.sourceforge.io/> | 3.100 | LGPL-2.0-or-later (`gain_analysis.c/.h`: LGPL-2.1-or-later) |

Vendored files: `libmp3lame/*.c`, `libmp3lame/*.h`, `include/lame.h`, a portable
`config.h`, `COPYING`, `LICENSE`, `README.md`. Not vendored (deliberately):
`mpglib/` (GPL decoder), `frontend/`, `i386/`, `vector/*.c`; `HAVE_MPGLIB` is
not defined (`mpglib_interface.c` compiles to an empty object). Built as the
separate shared library target `raw_radio_lame` (SONAME 0) and linked
dynamically by the app and test binaries; see `docs/REBUILD_WITH_LAME.md`.
License texts: `LICENSES/LAME-LGPL-2.0.txt`, `LICENSES/LGPL-2.1.txt`,
`LICENSES/LAME-LICENSE-NOTE.txt`.

## OQ-2 — Time-stretch library licence verdict

**Status: RESOLVED — Signalsmith Stretch (MIT) selected; SoundTouch not needed.**

FR-ED-5 requires a **free** time-stretch/pitch-shift library that is
AGPLv3-compatible. Two candidates were on the table:

| Candidate | License | Verdict |
|-----------|---------|---------|
| **Signalsmith Stretch** | **MIT** | **SELECTED** — permissive, AGPLv3-compatible, no copyleft/relink obligation. |
| SoundTouch | LGPL-2.1 | Acceptable via dynamic linking, but imposes relink/notice obligations; not needed. |

Signalsmith Stretch is MIT (Copyright (c) 2022 Geraint Luff / Signalsmith Audio
Ltd.); the copy of the Signalsmith DSP library bundled in its `dsp/` folder is
also MIT (Copyright (c) 2021). MIT is one-way compatible into an AGPLv3 combined
work: the MIT terms reduce to attribution + notice preservation, with no
copyleft on the combined binary.

**Why tag `1.1.0`, not a later revision:** from around `1.2.0` upstream
delegates its FFT/DSP layer to the separate `signalsmith-linear` repository via
`FetchContent`, which would require **configure-time network access** and a
second pinned dependency. `1.1.0` is **self-contained** (it bundles `dsp/`), so
it fits this project's "no configure-time download" rule with a single submodule.
Only the header-only `signalsmith-stretch.h` + `dsp/` are compiled; the library's
own `CMakeLists.txt` (which would use FetchContent) is **not** used.


## How JUCE is wired into Tracktion Engine

Tracktion Engine's top-level `CMakeLists.txt` only adds its own bundled JUCE when
the `juce::juce_core` target does **not** already exist:

```cmake
if(NOT TARGET juce::juce_core)
    add_subdirectory(modules/juce)   # or CPM with JUCE_CPM_DEVELOP
endif()
```

Our top-level `CMakeLists.txt` therefore registers the pinned
`third_party/JUCE` **first**, then adds `third_party/tracktion_engine`. Tracktion
compiles against *our* pinned JUCE revision, and we fully control the JUCE pin.

### Tracktion's nested `modules/juce` submodule is intentionally NOT initialised

Tracktion Engine itself carries a nested `modules/juce` submodule. Our build does
**not** use it, for two reasons:

1. We need to pin an exact JUCE revision independently of Tracktion's pointer;
   the nested submodule's SHA is fixed by Tracktion's tree and cannot be changed
   without forking Tracktion.
2. Upstream's nested submodule URL is an SSH URL (`git@github.com:...`), which is
   not usable on CI runners without keys.

Because of (1) and (2), submodule initialisation is deliberately **non-recursive**
(`submodules: true`, not `recursive`). The nested submodule is never needed.

For reference, at the pinned Tracktion commit the nested pointer is JUCE
**8.0.13** (`37c894f83d379179b2070d437ccd0f1cd9af9576`) — i.e. upstream's own
tested combination. Our pin (JUCE 9.0.3) is ahead of that; see the OQ-3 verdict
below.

## OQ-3 — JUCE ↔ Tracktion Engine compatibility verdict

**Status: RESOLVED — JUCE 9.0.3 builds and links with Tracktion Engine 3.5.0.**

The exact pinned pair above was verified by a full `configure` + `build` on:

| Platform | Toolchain | Result |
|----------|-----------|--------|
| macOS (local) | AppleClang 21.0.0 (arm64), CMake 4.4.3 | ✅ configure + build + link + run |
| Ubuntu 24.04 (container) | GCC 13.3.0 (arm64), CMake 3.28.3 | ✅ configure + build + link + run |

Evidence:

- the Tracktion Engine translation units compile against JUCE 9.0.3
  (`juce_audio_processors_headless`, `juce_dsp`, `juce_gui_basics`, …),
- the public symbol `tracktion::engine::Engine::getVersion()` is present in the
  linked binary (the app references it, so the engine is genuinely linked),
- `raw_radio-studio --version` runs and prints
  `raw-radio-studio 0.1.6  (JUCE 9.0.3, Tracktion Engine 3.5.0)`.

**Caveat / risk:** Tracktion's own submodule pins JUCE **8.0.13**, so JUCE 9 is
ahead of the combination upstream tests. It builds cleanly here, but upstream may
not officially claim JUCE 9 support yet.

**Fallback:** if a future JUCE 9 / Tracktion regression appears, pin JUCE
**8.0.13** (`37c894f83d379179b2070d437ccd0f1cd9af9576`) — the revision Tracktion
ships — and record the deviation here.

**Upgrade path:** when upstream updates its `modules/juce` submodule to JUCE 9,
re-verify, update both pins deliberately, and re-run CI. Never auto-bump.

## Plugin hosting (Epic 3 — host only)

Plugin hosting uses JUCE's facilities (surfaced by Tracktion Engine); **no new
third-party SDK is vendored or downloaded** — the format SDKs are compiled from
JUCE's pinned tree. The hosted formats are selected by compile-time JUCE flags,
set in `CMakeLists.txt`:

| Flag | Value | Notes |
|------|-------|-------|
| `JUCE_PLUGINHOST_VST3` | `1` | Default format (D11). VST3 bindings ship inside JUCE's pinned tree; the **VST3 SDK is MIT** (Steinberg) — see [`LICENSES/VST3-SDK.txt`](LICENSES/VST3-SDK.txt). |
| `JUCE_PLUGINHOST_LV2` | `RAW_RADIO_STUDIO_ENABLE_LV2` (default `1` = ON) | **On by default** (Epic 8, LV-1); opt out with `-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF`. The **LV2 SDK** (lv2, lilv, serd, sord, sratom) is bundled inside JUCE's tree and is permissive **ISC**-style — see [`LICENSES/LV2-SDK.txt`](LICENSES/LV2-SDK.txt). |
| `JUCE_PLUGINHOST_AU` | `1` on Apple only | macOS Audio Units; empty elsewhere (graceful absence). |
| `JUCE_PLUGINHOST_VST` | **never set** | VST2 is not shipped (D24). |

Scanning is **out-of-process** (FR-MIX-7): `PluginHost` drives JUCE's
`PluginDirectoryScanner` over Tracktion's `knownPluginList`, whose
`PluginScanHelpers::CustomScanner` performs each VST3/LADSPA probe in a child
process. `StudioEngineBehaviour::canScanPluginsOutOfProcess()` opts in. Hosting
itself runs in-process (D23). See [`NOTICE`](NOTICE) for the licensing position.

`raw-radio-studio --selftest-plugin-scan` runs a scan headlessly and prints the
hosted formats and the number of plugins found.

## Build

Prerequisites: CMake ≥ 3.22 and a C++20 compiler. See
[`README.md`](README.md) for platform packages.

```bash
git submodule update --init
cmake -B build
cmake --build build
```

Run (macOS app bundle / Linux executable):

```bash
# macOS
build/raw_radio_studio_artefacts/Release/raw-radio-studio.app/Contents/MacOS/raw-radio-studio
# Linux
build/raw_radio_studio_artefacts/Release/raw-radio-studio
```

Headless smoke check (no window created):

```bash
raw-radio-studio --version
```

## Tests

Epic 1 adds unit tests for pure/testable logic (device-error classification,
ALSA `hw` name policy, 24-bit WAV round-trip). The test framework is
**doctest 2.4.11**, vendored (pinned by content, no configure-time download) as
`third_party/doctest/doctest.h` — see [`NOTICE`](NOTICE).

```bash
ctest --test-dir build --output-on-failure
```

The test target (`raw_radio_studio_tests`) links `juce_core` + `juce_graphics` +
`juce_audio_formats` and the vendored `RawRadioStudioAssets` (icons/fonts, for
the icon-parse and font-registration tests); hardware-dependent behaviour
(recording, monitoring) is verified manually.

## Vendored UI assets

The brand theme ships a small set of vendored, licence-reviewed UI assets that
are compiled into the application binary (no runtime or build-time download):

| Component | Location | Pinned revision | License (SPDX) | Role |
|-----------|----------|-----------------|----------------|------|
| **Phosphor Icons** | `assets/icons/*.svg` | `phosphor-icons/core` tag `v2.0.8` | MIT | UI icon set (regular, 24x24) |
| **Inter** | `assets/fonts/Inter-*.ttf` | tag `v4.1` | OFL-1.1 | UI typeface (400/500/600/700) |
| **JetBrains Mono** | `assets/fonts/JetBrainsMono-*.ttf` | tag `v2.304` | OFL-1.1 | Monospace (timecodes / dB) |

* Phosphor Icons (upstream <https://github.com/phosphor-icons/core>) are
  vendored from the `regular` (24x24) asset set at tag `v2.0.8`. Phosphor ships
  `fill="currentColor"` (which JUCE does not resolve) and no per-element fill, so
  at vendor time the root `fill` and every fill-capable element are normalised to
  `fill="#FFFFFF"`; the icons are tinted at runtime by `src/ui/IconCache`. The
  vendored names use Phosphor's dashed file names (`file-plus` →
  `file-plus.svg`); the cache's resource lookup drops the dash to match JUCE's
  `makeBinaryDataIdentifierName()` (which retains only `[A-Za-z0-9_]`).
* Inter (<https://github.com/rsms/inter>) and JetBrains Mono
  (<https://github.com/JetBrains/JetBrainsMono>) static TTFs are registered at
  startup by `src/ui/BrandFonts` via `Typeface::createSystemTypefaceFor`. Fonts
  are built from the registered `Typeface::Ptr` rather than by family name,
  because the static Inter Medium/SemiBold files report the family
  `Inter Medium`/`Inter SemiBold`.
* Full licence texts: [`LICENSES/Phosphor.txt`](LICENSES/Phosphor.txt),
  [`LICENSES/Inter-OFL.txt`](LICENSES/Inter-OFL.txt),
  [`LICENSES/JetBrainsMono-OFL.txt`](LICENSES/JetBrainsMono-OFL.txt). Provenance
  and refresh instructions: `assets/icons/README.md`, `assets/fonts/README.md`.

