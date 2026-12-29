cmake_minimum_required(VERSION 3.22)

# -----------------------------------------------------------------------------
# raw-radio-studio — free, open-source (AGPLv3) tracking-first DAW
#
# Stack: JUCE + Tracktion Engine, C++20, CMake >= 3.22.
# Platforms: macOS 12+ (CoreAudio), Ubuntu 24.04+ (ALSA hw directly).
#
# Epic 0 (part 2) — engine wiring:
#   * Pinned git submodules under third_party/ (see .gitmodules + DEPENDENCIES.md).
#   * `raw_radio_studio` is a JUCE GUI app that opens an empty DocumentWindow.
#   * JUCE + Tracktion Engine compile and link (Tracktion::Engine::getVersion()).
#
# Dependency pinning / OQ-3 (JUCE <-> Tracktion compatibility):
#   Tracktion Engine only adds its own bundled JUCE (modules/juce) when the
#   `juce::juce_core` target does NOT already exist (see its top-level
#   CMakeLists.txt). We therefore register our own pinned JUCE *first*, so
#   Tracktion compiles against that exact JUCE revision and we fully control the
#   JUCE pin. See DEPENDENCIES.md for the verified commit pair.
# -----------------------------------------------------------------------------

project(raw_radio_studio
    VERSION 0.1.9
    DESCRIPTION "raw-radio-studio — open-source (AGPLv3) tracking-first DAW"
    HOMEPAGE_URL "https://github.com/raw-radio/raw-radio-studio"
    LANGUAGES C CXX)

# --- Language standard -------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- Sensible default build type for single-config generators ----------------
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
        Debug Release RelWithDebInfo MinSizeRel)
endif()

# macOS 12+ per STUDIO_SPEC NFR-OS-1.
if(APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS version" FORCE)
endif()

find_package(Threads REQUIRED)

# --- Options (some are consumed in later epics) ------------------------------
# Epic 3 / Epic 8 (LV-1): LV2 plugin hosting is ON by default and maps to
# JUCE_PLUGINHOST_LV2=1 for every target. It can still be turned off explicitly
# (opt-out preserved) with `-DRAW_RADIO_STUDIO_ENABLE_LV2=OFF`; that only drops
# LV2 and never changes VST3/AU hosting.
option(RAW_RADIO_STUDIO_ENABLE_LV2
    "Enable LV2 plugin hosting (Epic 3/Epic 8, default ON; opt out with -DRAW_RADIO_STUDIO_ENABLE_LV2=OFF)" ON)

# Epic 7 (NFR-P-5): build our own targets with AddressSanitizer for the
# RT-safety / QA gate. Off by default. This instruments only raw-radio-studio's
# own sources (not the pinned JUCE/Tracktion submodules), which is enough to
# catch memory errors on the audio-callback and handoff paths that this project
# owns. Enable with
#   cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=RelWithDebInfo \
#         -DRAW_RADIO_STUDIO_ENABLE_ASAN=ON
# ASan only on purpose: UBSan trips on a pre-existing Tracktion Engine issue
# (`tracktion_graph/.../tracktion_Utility.h:27`, NaN -> long long) long before it
# reaches our code, so a combined gate cannot pass. UBSan over *our* sources is a
# separate follow-up (see docs/EPIC7_GAPS.md). CI wiring lives outside this
# repository's build files (the CI workflow is owned by another change); build
# and run locally for now.
#
# The gate keeps *all* ASan detectors (including `alloc-dealloc-mismatch` and
# leak detection) at their defaults — nothing is weakened via ASAN_OPTIONS. The
# single upstream one-shot leak (fontconfig, see tests/lsan.supp) is silenced
# through a narrow LSan suppression file applied to the test environment below,
# so LSan still fails the gate on real leaks in our code.
option(RAW_RADIO_STUDIO_ENABLE_ASAN
    "Build raw-radio-studio targets with AddressSanitizer (Epic 7 QA gate)" OFF)

function(raw_radio_studio_apply_sanitizers target)
    if(RAW_RADIO_STUDIO_ENABLE_ASAN)
        if(MSVC)
            message(WARNING
                "RAW_RADIO_STUDIO_ENABLE_ASAN is only wired for GCC/Clang; "
                "ignoring on MSVC for target ${target}.")
            return()
        endif()

        target_compile_options(${target} PRIVATE
            -fsanitize=address
            -fno-omit-frame-pointer
            -g)
        target_link_options(${target} PRIVATE
            -fsanitize=address)
    endif()
endfunction()

# -----------------------------------------------------------------------------
# Pinned dependencies (git submodules — exact commits recorded in DEPENDENCIES.md)
#
# Both submodules are pinned gitlinks (mode 160000). Initialise with:
#     git submodule update --init
# (non-recursive on purpose: Tracktion's own `modules/juce` nested submodule uses
#  an SSH URL and is deliberately NOT used — we pin JUCE ourselves.)
# -----------------------------------------------------------------------------
set(RAW_RADIO_STUDIO_JUCE_DIR     "${CMAKE_CURRENT_SOURCE_DIR}/third_party/JUCE")
set(RAW_RADIO_STUDIO_TRACKTION_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/tracktion_engine")
set(RAW_RADIO_STUDIO_SIGNALSMITH_STRETCH_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/signalsmith-stretch")

foreach(_raw_radio_dep IN ITEMS
        "${RAW_RADIO_STUDIO_JUCE_DIR}"
        "${RAW_RADIO_STUDIO_TRACKTION_DIR}")
    if(NOT EXISTS "${_raw_radio_dep}/CMakeLists.txt")
        message(FATAL_ERROR
            "Dependency submodule is not initialised: ${_raw_radio_dep}\n"
            "Run:  git submodule update --init")
    endif()
endforeach()

# Signalsmith Stretch is header-only and, at the pinned tag 1.1.0, its
# submodule ships no CMakeLists at all (the README's FetchContent-based
# signalsmith-linear delegation lives on later revisions, not this tag). We
# therefore do NOT add its subdirectory; we expose the headers through a plain
# INTERFACE target and rely on the self-contained `dsp/` copy bundled at the
# pinned tag 1.1.0.
if(NOT EXISTS "${RAW_RADIO_STUDIO_SIGNALSMITH_STRETCH_DIR}/signalsmith-stretch.h")
    message(FATAL_ERROR
        "Dependency submodule is not initialised: "
        "${RAW_RADIO_STUDIO_SIGNALSMITH_STRETCH_DIR}\n"
        "Run:  git submodule update --init")
endif()

add_library(rrs_signalsmith_stretch INTERFACE)
target_include_directories(rrs_signalsmith_stretch INTERFACE
    "${RAW_RADIO_STUDIO_SIGNALSMITH_STRETCH_DIR}")

# -----------------------------------------------------------------------------
# Vendored LAME 3.100 encoder (LGPL-2.0-or-later; gain_analysis.c is
# LGPL-2.1-or-later) — `third_party/lame/` (libmp3lame/ + include/lame.h + a
# portable config.h). Only the MP3 ENCODER sources are vendored: no mpglib/
# (GPL decoder), no frontend/, no i386/, no vector/*.c; HAVE_MPGLIB is NOT
# defined (mpglib_interface.c compiles to an empty object).
#
# Built as its OWN SHARED library (`libmp3lame`, SONAME 0, as upstream) and
# linked DYNAMICALLY by the app and the test binaries — never statically, never
# through juce_add_binary_data. macOS: installed in the .app bundle's
# Contents/Frameworks with install_name `@rpath/libmp3lame.0.dylib`; Linux:
# a private library under /usr/lib/raw-radio-studio (rpath
# `$ORIGIN/../lib/raw-radio-studio`). See docs/REBUILD_WITH_LAME.md.
# -----------------------------------------------------------------------------
set(RAW_RADIO_STUDIO_LAME_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lame")
if(NOT EXISTS "${RAW_RADIO_STUDIO_LAME_DIR}/libmp3lame/lame.c")
    message(FATAL_ERROR
        "Vendored LAME sources are missing: ${RAW_RADIO_STUDIO_LAME_DIR}")
endif()

file(GLOB RAW_RADIO_LAME_SOURCES CONFIGURE_DEPENDS
    "${RAW_RADIO_STUDIO_LAME_DIR}/libmp3lame/*.c")

add_library(raw_radio_lame SHARED ${RAW_RADIO_LAME_SOURCES})
set_target_properties(raw_radio_lame PROPERTIES
    OUTPUT_NAME mp3lame
    VERSION 0.0.0
    SOVERSION 0
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 99
    C_STANDARD_REQUIRED ON)
target_include_directories(raw_radio_lame
    PUBLIC "${RAW_RADIO_STUDIO_LAME_DIR}/include"
    PRIVATE "${RAW_RADIO_STUDIO_LAME_DIR}" "${RAW_RADIO_STUDIO_LAME_DIR}/libmp3lame")
target_compile_definitions(raw_radio_lame PRIVATE HAVE_CONFIG_H=1 LAME_LIBRARY_BUILD=1)
target_compile_options(raw_radio_lame PRIVATE -w)

if(APPLE)
    # Upstream SONAME-style name: @rpath/libmp3lame.0.dylib.
    set_target_properties(raw_radio_lame PROPERTIES
        INSTALL_NAME_DIR "@rpath"
        MACOSX_RPATH ON)
elseif(UNIX)
    set_target_properties(raw_radio_lame PROPERTIES
        INSTALL_RPATH "$ORIGIN")
endif()

# Tracktion Engine: skip its examples/tests; we only need the module targets.
set(TE_ADD_EXAMPLES OFF CACHE BOOL "Add the Tracktion Engine example targets" FORCE)

# Tracktion Engine's runtime Engine::getVersion() string is stale upstream, so
# read the authoritative module version from its VERSION.md for the banner.
set(RAW_RADIO_STUDIO_TRACKTION_VERSION_FILE
    "${RAW_RADIO_STUDIO_TRACKTION_DIR}/VERSION.md")
if(EXISTS "${RAW_RADIO_STUDIO_TRACKTION_VERSION_FILE}")
    file(READ "${RAW_RADIO_STUDIO_TRACKTION_VERSION_FILE}"
        RAW_RADIO_STUDIO_TRACKTION_VERSION)
    string(STRIP "${RAW_RADIO_STUDIO_TRACKTION_VERSION}"
        RAW_RADIO_STUDIO_TRACKTION_VERSION)
else()
    message(FATAL_ERROR
        "Tracktion Engine version file not found: "
        "${RAW_RADIO_STUDIO_TRACKTION_VERSION_FILE}\n"
        "The submodule looks incomplete — run:  git submodule update --init")
endif()

# R7-1 (FR-MM-16): the mentor context carries `guide.sha256` for
# docs/MIXING_GUIDE.md. It is baked in at CONFIGURE time so installed builds
# (dmg/AppImage) have the real hash without shipping or locating the source tree;
# if the doc is missing the define is empty and the exporter adds a warning.
set(RAW_RADIO_STUDIO_GUIDE_FILE "${CMAKE_CURRENT_SOURCE_DIR}/docs/MIXING_GUIDE.md")
if(EXISTS "${RAW_RADIO_STUDIO_GUIDE_FILE}")
    file(SHA256 "${RAW_RADIO_STUDIO_GUIDE_FILE}" RAW_RADIO_STUDIO_GUIDE_SHA256)
else()
    set(RAW_RADIO_STUDIO_GUIDE_SHA256 "")
    message(WARNING
        "docs/MIXING_GUIDE.md is missing: the mentor context guide.sha256 will be empty")
endif()

# 1) Register the pinned JUCE first (defines juce::juce_core, so Tracktion uses it).
add_subdirectory("${RAW_RADIO_STUDIO_JUCE_DIR}"     "${CMAKE_BINARY_DIR}/_deps/JUCE")
# 2) Register the Tracktion Engine modules (tracktion::tracktion_engine, ...).
add_subdirectory("${RAW_RADIO_STUDIO_TRACKTION_DIR}" "${CMAKE_BINARY_DIR}/_deps/tracktion_engine")

# -----------------------------------------------------------------------------
# Brand assets — vendored, compiled into the binary (no runtime file I/O).
#
#   * assets/icons/*.svg — Phosphor Icons (regular, MIT); every fill-capable
#     element pinned to fill="#FFFFFF" because JUCE does not resolve SVG
#     `currentColor`.
#     Tinted at runtime by IconCache via Drawable::replaceColour.
#   * assets/fonts/*.ttf — Inter + JetBrains Mono (OFL-1.1), registered at
#     startup by BrandFonts via Typeface::createSystemTypefaceFor.
# -----------------------------------------------------------------------------
file(GLOB RAW_RADIO_STUDIO_ICON_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/icons/*.svg")
file(GLOB RAW_RADIO_STUDIO_FONT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/*.ttf")

juce_add_binary_data(RawRadioStudioAssets
    HEADER_NAME RawRadioStudioAssets.h
    NAMESPACE RawRadioStudioAssets
    SOURCES ${RAW_RADIO_STUDIO_ICON_SOURCES} ${RAW_RADIO_STUDIO_FONT_SOURCES})

# -----------------------------------------------------------------------------
# Application target: opens an empty JUCE window; links JUCE + Tracktion Engine.
# -----------------------------------------------------------------------------
# AU hosting is macOS-only. Pass PLUGINHOST_AU with an explicit value only on
# Apple: an empty `${APPLE}` expansion on Linux would leave a bare
# `PLUGINHOST_AU` keyword, which JUCE parses as TRUE.
set(_raw_radio_juce_app_options)
if(APPLE)
    list(APPEND _raw_radio_juce_app_options PLUGINHOST_AU 1)
endif()

juce_add_gui_app(raw_radio_studio
    PRODUCT_NAME "raw-radio-studio"
    COMPANY_NAME "raw-radio"
    BUNDLE_ID "ru.rawradio.studio"
    VERSION "${PROJECT_VERSION}"
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "raw-radio-studio requires audio input access to record."
    NEEDS_CURL FALSE
    NEEDS_WEB_BROWSER FALSE
    ${_raw_radio_juce_app_options})

target_sources(raw_radio_studio PRIVATE
    src/main.cpp
    src/studio/AudioEngine.cpp
    src/studio/AudioImport.cpp
    src/studio/ConcertRecordSetup.cpp
    src/studio/ConcertRecording.cpp
    src/studio/InputLevels.cpp
    src/studio/LoudnessMeterPlugin.cpp
    src/studio/MonitorLimiter.cpp
    src/studio/MonitorLimiterPlugin.cpp
    src/studio/TrackGainStagePlugin.cpp
    src/studio/InputTrackModel.cpp
    src/studio/RoutingModel.cpp
    src/studio/LastDirectoryStore.cpp
    src/studio/MentorContextExport.cpp
    src/studio/PluginHost.cpp
    src/studio/PluginPresets.cpp
    src/studio/MixRecipeApply.cpp
    src/studio/MultitrackExport.cpp
    src/studio/RegionSceneController.cpp
    src/studio/AbReference.cpp
    src/studio/AbReferencePlugin.cpp
    src/studio/ExportSettings.cpp
    src/studio/Id3Tags.cpp
    src/studio/LameEncoder.cpp
    src/studio/Mp3Export.cpp
    src/studio/RenderReport.cpp
    src/studio/RegionExport.cpp
    src/studio/Session.cpp
    src/studio/StemsExport.cpp
    src/studio/StudioProject.cpp
    src/studio/TimeStretch.cpp
    src/studio/WavExport.cpp
    src/studio/WavRepair.cpp
    src/ui/ConcertRecordDialog.cpp
    src/ui/ExportSettingsDialog.cpp
    src/ui/InputsTracksPanel.cpp
    src/ui/MeterPanel.cpp
    src/ui/DevicePanel.cpp
    src/ui/InputMeter.cpp
    src/ui/MixerPanel.cpp
    src/ui/MixerStripMeter.cpp
    src/ui/ReferenceAbPanel.cpp
    src/ui/PianoRollPanel.cpp
    src/ui/PluginBrowser.cpp
    src/ui/MarkerListPanel.cpp
    src/ui/MasteringSettingsDialog.cpp
    src/ui/RoutingPanel.cpp
    src/ui/FxPanel.cpp
    src/ui/Timeline.cpp
    src/ui/BrandButton.cpp
    src/ui/BrandLookAndFeel.cpp
    src/ui/BrandFonts.cpp
    src/ui/IconCache.cpp
    src/ui/SidebarPanel.cpp
    src/ui/CompactMeters.cpp
    src/ui/UiText.cpp
    src/ui/UiTranslationsRu.cpp
    src/ui/EngineStatusText.cpp
    src/ui/MainComponent.cpp)

# macOS app icon: the raster `.icns` generated from assets/brand/app-icon.svg by
# assets/brand/generate-icons.sh (committed so CI bundles are reproducible). It
# is copied into the bundle's Resources and referenced from Info.plist, so
# Finder/Dock show the RAW Radio icon rather than a generic app glyph. The SVG
# itself lives under assets/brand/ (not assets/icons/) so the RawRadioStudioAssets
# BinaryData glob does not pull it in — it is not a runtime icon.
#
# Note: JUCE generates its own Info.plist through `juceaide` and ignores CMake's
# MACOSX_BUNDLE_ICON_FILE property, so we also patch `CFBundleIconFile` into the
# copied plist after the bundle is assembled. MACOSX_BUNDLE_ICON_FILE is still
# set for tooling that reads it.
if(APPLE)
    set(_rrs_app_icon "${CMAKE_CURRENT_SOURCE_DIR}/assets/brand/AppIcon.icns")

    target_sources(raw_radio_studio PRIVATE "${_rrs_app_icon}")
    set_source_files_properties("${_rrs_app_icon}" PROPERTIES
        MACOSX_PACKAGE_LOCATION "Resources")
    set_target_properties(raw_radio_studio PROPERTIES
        MACOSX_BUNDLE_ICON_FILE AppIcon.icns)

    add_custom_command(TARGET raw_radio_studio POST_BUILD
        COMMAND /usr/libexec/PlistBuddy -c
                "Set :CFBundleIconFile AppIcon.icns"
                "$<TARGET_BUNDLE_CONTENT_DIR:raw_radio_studio>/Info.plist"
        VERBATIM)

    # LAME is a SEPARATE shared library inside the app bundle's Frameworks
    # directory (LGPL dynamic-link / relink obligation): copy the SONAME file
    # (`libmp3lame.0.dylib`) next to the executable's bundle.
    add_custom_command(TARGET raw_radio_studio POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_BUNDLE_CONTENT_DIR:raw_radio_studio>/Frameworks"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_SONAME_FILE:raw_radio_lame>"
                "$<TARGET_BUNDLE_CONTENT_DIR:raw_radio_studio>/Frameworks/libmp3lame.0.dylib"
        VERBATIM)

    # The bundle finds libmp3lame via @executable_path/../Frameworks in the
    # build tree too (post-build copies it there); no absolute build path leaks
    # into the shipped RUNPATH.
    set_target_properties(raw_radio_studio PROPERTIES
        BUILD_WITH_INSTALL_RPATH TRUE
        BUILD_RPATH "@executable_path/../Frameworks"
        INSTALL_RPATH "@executable_path/../Frameworks")
elseif(UNIX)
    # Debian ships libmp3lame in the PRIVATE /usr/lib/raw-radio-studio directory
    # (rpath $ORIGIN/../lib/raw-radio-studio); AppImage's linuxdeploy rewrites
    # rpath for its bundled usr/lib. $ORIGIN/../.. resolves the library in the
    # CMake build tree (artefacts/Release -> build root).
    set_target_properties(raw_radio_studio PROPERTIES
        BUILD_WITH_INSTALL_RPATH TRUE
        BUILD_RPATH "$ORIGIN:$ORIGIN/../lib/raw-radio-studio:$ORIGIN/../lib:$ORIGIN/../.."
        INSTALL_RPATH "$ORIGIN:$ORIGIN/../lib/raw-radio-studio:$ORIGIN/../lib:$ORIGIN/../..")
endif()

juce_generate_juce_header(raw_radio_studio)

target_include_directories(raw_radio_studio PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_compile_features(raw_radio_studio PRIVATE cxx_std_20)

target_compile_definitions(raw_radio_studio PRIVATE
    # JUCE module configuration (mirrors Tracktion Engine's DemoRunner).
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_LV2=$<BOOL:${RAW_RADIO_STUDIO_ENABLE_LV2}>
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:raw_radio_studio,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:raw_radio_studio,JUCE_VERSION>"
    # Version banner (see src/main.cpp).
    RAW_RADIO_STUDIO_VERSION="${PROJECT_VERSION}"
    RAW_RADIO_STUDIO_TRACKTION_VERSION="${RAW_RADIO_STUDIO_TRACKTION_VERSION}"
    # R7-1 (FR-MM-16): SHA-256 of docs/MIXING_GUIDE.md computed by CMake at
    # configure time (empty + runtime warning when the doc is absent); no absolute
    # build-machine path is embedded or needed at runtime.
    RAW_RADIO_STUDIO_GUIDE_SHA256="${RAW_RADIO_STUDIO_GUIDE_SHA256}")

if(APPLE)
    target_compile_definitions(raw_radio_studio PRIVATE JUCE_PLUGINHOST_AU=1)
endif()

target_link_libraries(raw_radio_studio PRIVATE
    RawRadioStudioAssets
    raw_radio_lame
    rrs_signalsmith_stretch
    tracktion::tracktion_engine
    tracktion::tracktion_graph
    juce::juce_audio_devices
    juce::juce_audio_utils
    juce::juce_cryptography
    juce::juce_dsp
    juce::juce_gui_extra
    juce::juce_recommended_warning_flags
    Threads::Threads)

if(APPLE)
    # Tracktion Engine's own examples use this on Darwin.
    target_compile_options(raw_radio_studio PRIVATE "-fno-aligned-allocation")
elseif(UNIX)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        target_link_libraries(raw_radio_studio PRIVATE atomic)
    endif()
endif()

# -----------------------------------------------------------------------------
# Tests (Epic 1)
#
# Small unit tests for pure/testable logic:
#   * audio-device error classification (FR-MON-5 / NFR-IO-4),
#   * ALSA `hw` device-name policy,
#   * device-panel layout (status/error labels must stay visible),
#   * 24-bit WAV writer round-trip (FR-EXP-1 / NFR-A-1).
#
# doctest is vendored (pinned by content) under third_party/doctest/ — no
# configure-time network access is required. See NOTICE for the inventory entry.
# -----------------------------------------------------------------------------
enable_testing()

add_library(raw_radio_studio_doctest INTERFACE)
target_include_directories(raw_radio_studio_doctest INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/doctest")

juce_add_console_app(raw_radio_studio_tests
    PRODUCT_NAME "raw-radio-studio-tests")

target_sources(raw_radio_studio_tests PRIVATE
    tests/test_studio.cpp
    src/studio/ExportSettings.cpp
    src/studio/Id3Tags.cpp
    src/studio/ConcertRecordSetup.cpp
    src/studio/ConcertRecording.cpp
    src/studio/InputLevels.cpp
    src/studio/MonitorLimiter.cpp
    src/studio/InputTrackModel.cpp
    src/studio/RoutingModel.cpp
    src/studio/LastDirectoryStore.cpp
    src/studio/PluginPresets.cpp
    src/studio/TimeStretch.cpp
    src/studio/AbReference.cpp
    src/studio/RenderReport.cpp
    src/studio/WavRepair.cpp
    src/ui/BrandFonts.cpp
    src/ui/IconCache.cpp
    src/ui/UiText.cpp
    src/ui/UiTranslationsRu.cpp
    src/ui/EngineStatusText.cpp
    src/studio/StudioProject.cpp)

target_include_directories(raw_radio_studio_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_compile_features(raw_radio_studio_tests PRIVATE cxx_std_20)

target_compile_definitions(raw_radio_studio_tests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    RAW_RADIO_STUDIO_VERSION="${PROJECT_VERSION}"
    RAW_RADIO_STUDIO_TRACKTION_VERSION="${RAW_RADIO_STUDIO_TRACKTION_VERSION}")

target_link_libraries(raw_radio_studio_tests PRIVATE
    raw_radio_studio_doctest
    RawRadioStudioAssets
    raw_radio_lame
    rrs_signalsmith_stretch
    juce::juce_audio_formats
    juce::juce_cryptography
    juce::juce_dsp
    juce::juce_graphics
    juce::juce_core
    juce::juce_recommended_warning_flags)

juce_generate_juce_header(raw_radio_studio_tests)

add_test(NAME raw_radio_studio_tests COMMAND raw_radio_studio_tests)

# -----------------------------------------------------------------------------
# Headless integration tests (Epic 1 QA)
#
# Same doctest framework, but linked against the real Tracktion Engine so the
# acceptance-critical paths can run without hardware:
#   * WavExport offline render (FR-EXP-1 / NFR-A-1),
#   * project save/open round-trip (FR-PRJ-1),
#   * autosave `.tmp_` naming + crash-recovery scan (FR-PRJ-2 / FR-REC-8).
# The engine is created with device auto-initialisation disabled (see
# tests/test_integration.cpp), so no audio device is required.
# -----------------------------------------------------------------------------
juce_add_console_app(raw_radio_studio_integration_tests
    PRODUCT_NAME "raw-radio-studio-integration-tests")

target_sources(raw_radio_studio_integration_tests PRIVATE
    tests/test_integration.cpp
    src/studio/AudioEngine.cpp
    src/studio/AudioImport.cpp
    src/studio/ConcertRecordSetup.cpp
    src/studio/ConcertRecording.cpp
    src/studio/InputLevels.cpp
    src/studio/LoudnessMeterPlugin.cpp
    src/studio/MonitorLimiter.cpp
    src/studio/MonitorLimiterPlugin.cpp
    src/studio/TrackGainStagePlugin.cpp
    src/studio/InputTrackModel.cpp
    src/studio/RoutingModel.cpp
    src/studio/PluginHost.cpp
    src/studio/PluginPresets.cpp
    src/studio/MixRecipeApply.cpp
    src/studio/MentorContextExport.cpp
    src/studio/MultitrackExport.cpp
    src/studio/RegionSceneController.cpp
    src/studio/AbReference.cpp
    src/studio/AbReferencePlugin.cpp
    src/studio/ExportSettings.cpp
    src/studio/Id3Tags.cpp
    src/studio/LameEncoder.cpp
    src/studio/Mp3Export.cpp
    src/studio/RenderReport.cpp
    src/studio/RegionExport.cpp
    src/studio/Session.cpp
    src/studio/StemsExport.cpp
    src/studio/StudioProject.cpp
    src/studio/TimeStretch.cpp
    src/studio/WavExport.cpp
    src/studio/WavRepair.cpp
    # UI sources needed by the plugin-browser layout regression test (BUG 2): the
    # browser is a real component laid out at the minimum window size.
    src/ui/PluginBrowser.cpp
    src/ui/BrandButton.cpp
    src/ui/IconCache.cpp
    src/ui/BrandFonts.cpp
    src/ui/FxPanel.cpp
    src/ui/InputsTracksPanel.cpp
    src/ui/DevicePanel.cpp
    src/ui/ConcertRecordDialog.cpp
    src/ui/MixerStripMeter.cpp
    src/ui/ReferenceAbPanel.cpp
    src/ui/MasteringSettingsDialog.cpp
    src/ui/ExportSettingsDialog.cpp
    # The ruler is rendered offscreen by the marker test (a cm import must actually
    # light its markers up — a pixel assertion, not just the pure placement maths).
    src/ui/Timeline.cpp
    # The Markup panel is constructed by the P5 test (Delete is declined without
    # focus — a real component, not a pure helper).
    src/ui/MarkerListPanel.cpp
    src/ui/UiText.cpp
    src/ui/UiTranslationsRu.cpp
    src/ui/EngineStatusText.cpp)

target_include_directories(raw_radio_studio_integration_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_compile_features(raw_radio_studio_integration_tests PRIVATE cxx_std_20)

# Mirror the app's JUCE module configuration so the shared engine/JUCE modules
# are compiled consistently across targets.
target_compile_definitions(raw_radio_studio_integration_tests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_LV2=$<BOOL:${RAW_RADIO_STUDIO_ENABLE_LV2}>
    JUCE_STANDALONE_APPLICATION=1
    # Session exposes a few buffer-level hooks (the deterministic MON write) to the
    # tests only; the shipping binary does not carry them.
    RRS_STUDIO_TEST_HOOKS=1
    # Session::writeStudioNotes stamps the sidecar; keep it in step with the app.
    RAW_RADIO_STUDIO_VERSION="${PROJECT_VERSION}"
    RAW_RADIO_STUDIO_TRACKTION_VERSION="${RAW_RADIO_STUDIO_TRACKTION_VERSION}"
    # R7-1: the mentor context export's guide hash (see the app).
    RAW_RADIO_STUDIO_GUIDE_SHA256="${RAW_RADIO_STUDIO_GUIDE_SHA256}")

if(APPLE)
    target_compile_definitions(raw_radio_studio_integration_tests PRIVATE JUCE_PLUGINHOST_AU=1)
endif()

target_link_libraries(raw_radio_studio_integration_tests PRIVATE
    raw_radio_studio_doctest
    RawRadioStudioAssets
    raw_radio_lame
    rrs_signalsmith_stretch
    tracktion::tracktion_engine
    tracktion::tracktion_graph
    juce::juce_audio_utils
    juce::juce_cryptography
    juce::juce_dsp
    juce::juce_gui_extra
    juce::juce_recommended_warning_flags
    Threads::Threads)

if(APPLE)
    target_compile_options(raw_radio_studio_integration_tests PRIVATE "-fno-aligned-allocation")
elseif(UNIX AND CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    target_link_libraries(raw_radio_studio_integration_tests PRIVATE atomic)
endif()

juce_generate_juce_header(raw_radio_studio_integration_tests)

add_test(NAME raw_radio_studio_integration_tests COMMAND raw_radio_studio_integration_tests)

# Epic 9 (FR-CM-1/3): the headless `--open-project --verify` contract — a JSON
# report, exit 0/1 and NO writes into the source session. Needs only the Python
# standard library; the GUI binary is invoked in its headless diagnostic mode.
# If a configuration builds only the console test targets (no application
# binary), the helper prints "SKIP: application binary not built" and exits 0.
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND AND NOT WIN32)
    add_test(NAME raw_radio_studio_open_project_verify
        COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_open_project_verify.py"
                $<TARGET_FILE:raw_radio_studio>)

    # Epic 9 (R2-A1): a concert take must survive the engine's mid-take context
    # rebuild (and the restart must be reported honestly). `--churn-after`
    # injects the engine's own rebuild; the check skips when the machine has no
    # input device (it is about the restart logic, not the sound card).
    add_test(NAME raw_radio_studio_concert_churn
        COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_concert_churn.py"
                $<TARGET_FILE:raw_radio_studio>)

    # The shared `classify_failure()` of the concert helpers is what decides
    # SKIP (this machine cannot run the check) vs FAIL (a real regression). Pin it:
    # a classifier that excuses too much would turn every red run green. Pure
    # stdlib `unittest` on string fixtures — no binary, no audio device, so it runs
    # everywhere Python is found (including the macOS/ubuntu CI runners).
    add_test(NAME raw_radio_studio_concert_check_helpers
        COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_concert_check_helpers.py")

    # The churn check must SKIP (not fail) on a machine without a usable input:
    # assert that classifier against a stub binary that reports "no device".
    set(_rrs_fake_no_device "${CMAKE_CURRENT_BINARY_DIR}/fake-no-input-device.sh")
    file(WRITE "${_rrs_fake_no_device}"
        "#!/bin/sh\necho 'error: no audio input device is open ()' >&2\nexit 1\n")
    file(CHMOD "${_rrs_fake_no_device}"
        PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE
                    WORLD_READ WORLD_EXECUTE)
    add_test(NAME raw_radio_studio_concert_churn_skip
        COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_concert_churn.py"
                "${_rrs_fake_no_device}" --expect-skip)

    # Epic 9 (R2-A2): a lost device must auto-stop and finalize `degraded`
    # (`device.lost`), with consistent, equal-length files and no auto-resume.
    add_test(NAME raw_radio_studio_concert_device_loss
        COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_concert_device_loss.py"
                $<TARGET_FILE:raw_radio_studio>)

    add_test(NAME raw_radio_studio_concert_device_loss_skip
        COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_concert_device_loss.py"
                "${_rrs_fake_no_device}" --expect-skip)

    # R2-A3d: the playback graph must reach the device — transport, playback
    # context, device callbacks and a non-silent master meter. Skips without a
    # device, so CI runners without audio stay green.
    add_test(NAME raw_radio_studio_playback_selftest
        COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_playback_selftest.py"
                $<TARGET_FILE:raw_radio_studio>)

    # Input meters must not depend on the Monitor button (owner bug): the level
    # tap is the raw audio-device input, sampled before/after OFF/ON toggles.
    # SKIPs without a live input signal.
    add_test(NAME raw_radio_studio_inputs_selftest
        COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_inputs_selftest.py"
                $<TARGET_FILE:raw_radio_studio>)

    # R3-6: rebuild from record.json creates a backup and restores the tracks.
    add_test(NAME raw_radio_studio_rebuild_from_record
        COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_rebuild.py"
                $<TARGET_FILE:raw_radio_studio>)

    # The UI strings must stay ASCII: the app's LookAndFeel font has no glyph for
    # typographic punctuation (U+2026 renders as "tofu" in the menus).
    add_test(NAME raw_radio_studio_ui_ascii
        COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_ui_ascii.py"
                "${CMAKE_CURRENT_SOURCE_DIR}/src"
                --i18n)
endif()

# --- Epic 7 (NFR-P-5) sanitizer gate ----------------------------------------
# Independent of the CI runner: enable RAW_RADIO_STUDIO_ENABLE_ASAN (above) to
# instrument our own targets for the RT-safety / crash-path QA pass. Tests that
# are meaningful under ASan (the RT-safety allocation probe, the WAV-recovery
# round trip, the plugin-host save/restore) are executed by ctest either way.
raw_radio_studio_apply_sanitizers(raw_radio_studio)
raw_radio_studio_apply_sanitizers(raw_radio_studio_tests)
raw_radio_studio_apply_sanitizers(raw_radio_studio_integration_tests)

# LSan suppressions for the ASan gate: applied to the test environment so `ctest`
# runs the sanitized binaries with the one-shot fontconfig allocation silenced
# (fontconfig never frees its process-global caches — full rationale in
# tests/lsan.supp). Only wired when the gate is on, so a plain Release `ctest` is
# untouched.
#
# Reproduce the gate with a single command:
#   cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=RelWithDebInfo \
#         -DRAW_RADIO_STUDIO_ENABLE_ASAN=ON \
#   && cmake --build build-asan --parallel \
#   && ctest --test-dir build-asan --output-on-failure
if(RAW_RADIO_STUDIO_ENABLE_ASAN AND NOT MSVC)
    set(RAW_RADIO_STUDIO_LSAN_SUPPRESSIONS
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/lsan.supp")
    set(_rrs_sanitized_tests raw_radio_studio_tests raw_radio_studio_integration_tests)

    # The headless `--verify` test runs the (sanitized) GUI binary; it needs the
    # same one-shot fontconfig suppression as the console test binaries.
    if(Python3_Interpreter_FOUND AND NOT WIN32)
        list(APPEND _rrs_sanitized_tests raw_radio_studio_open_project_verify)
        list(APPEND _rrs_sanitized_tests raw_radio_studio_concert_churn)
        list(APPEND _rrs_sanitized_tests raw_radio_studio_concert_device_loss)
        list(APPEND _rrs_sanitized_tests raw_radio_studio_playback_selftest)
        list(APPEND _rrs_sanitized_tests raw_radio_studio_inputs_selftest)
    endif()

    set_tests_properties(${_rrs_sanitized_tests}
        PROPERTIES ENVIRONMENT
            "LSAN_OPTIONS=suppressions=${RAW_RADIO_STUDIO_LSAN_SUPPRESSIONS}")
endif()
