#!/usr/bin/env bash
# -----------------------------------------------------------------------------
# local-macos-build.sh — throttled local macOS build for raw-radio-studio
#
# Why this script exists
#   A full JUCE + Tracktion build used to paralyse the working Mac. This wrapper
#   keeps the machine usable: it always runs under `taskpolicy -b` (background
#   QoS: efficiency cores + throttled I/O) and `nice -n 20`, and it caps the
#   parallelism at -j 2 by default.
#
# What it does NOT do
#   * never launches the app (the built .app is not started),
#   * never touches dist/, never packages, never commits,
#   * never edits src/ or tests/.
#
# Usage
#   scripts/local-macos-build.sh [--jobs N] [--test | --test-all] [--clean] [--help]
#
#   --jobs N    parallelism (default 2). Also exported as
#               CMAKE_BUILD_PARALLEL_LEVEL so `cmake --build` cannot spin up
#               more jobs than asked.
#   --test      the FAST smoke set (default for this flag):
#                 ctest -R '^(raw_radio_studio_tests
#                          |raw_radio_studio_concert_check_helpers
#                          |raw_radio_studio_ui_ascii)$'
#               i.e. the doctest unit binary plus the two device-free checks
#               (the concert failure classifier and the ASCII-only UI strings
#               scan). No Tracktion device context is created, so it finishes
#               in seconds. Per-test timeout CTEST_FAST_TIMEOUT (default 300 s).
#   --test-all  the FULL suite: ctest with no filter and a per-test timeout
#               CTEST_TIMEOUT (default 900 s). On a Mac the headless
#               integration binary cannot create a CoreAudio context and blocks
#               in DeviceManager::addContext until the timeout, so this run is
#               slow and may end red for environmental reasons. Use it on the
#               Linux build machine, not here.
#   --clean     remove build-macos/ before configuring (ccache is kept)
#   --help      this text
#
# Requirements: cmake, ninja, ccache (brew install ninja ccache).
# Build tree: build-macos/ (NOT build/ — that is the canonical Linux box tree).
# -----------------------------------------------------------------------------
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd -- "$SCRIPT_DIR/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build-macos"

JOBS=2
TESTS_MODE=none
DO_CLEAN=0
CTEST_TIMEOUT="${CTEST_TIMEOUT:-900}"
CTEST_FAST_TIMEOUT="${CTEST_FAST_TIMEOUT:-300}"

# Device-free smoke set: the doctest unit binary plus the checks that provably
# need neither a binary-with-audio-device nor a Tracktion context
# (`concert_check_helpers` is pure stdlib unittest on string fixtures,
# `ui_ascii` greps the sources). The integration binary is deliberately absent:
# on a Mac it blocks in DeviceManager::addContext without an Info.plist/permission.
FAST_CTEST_REGEX='^(raw_radio_studio_tests|raw_radio_studio_concert_check_helpers|raw_radio_studio_ui_ascii)$'

CONFIG_SECONDS=0
BUILD_SECONDS=0
BUILD_STARTED=0
BUILD_FINISHED=0
TESTS_SECONDS=0
TESTS_STARTED=0
TESTS_FINISHED=0
SUMMARY_PRINTED=0

# ccache: ~/.cache/ccache, 5 GiB cap (see task/owner decision).
export CCACHE_DIR="${CCACHE_DIR:-$HOME/.cache/ccache}"
export CCACHE_MAXSIZE="${CCACHE_MAXSIZE:-5G}"

usage() {
    # Print the header comment block (everything after the shebang, up to the
    # first non-comment line).
    awk 'NR > 1 { if ($0 !~ /^#/) exit; sub(/^# ?/, ""); print }' "${BASH_SOURCE[0]}"
}

die() {
    printf 'ERROR: %s\n' "$*" >&2
    exit 1
}

log() {
    printf '[%s] %s\n' "$(date +%H:%M:%S)" "$*"
}

# --- throttling: taskpolicy -b + nice -n 20 (always, non-negotiable) ---------
# Runs BEFORE argument parsing on purpose: the re-exec below must forward the
# untouched "$@", and a parse loop would have already consumed it.
if [ "${RRS_LOCAL_BUILD_THROTTLED:-}" != "1" ]; then
    [ "$(uname -s)" = "Darwin" ] || die "this script is macOS-only (taskpolicy)"
    command -v taskpolicy >/dev/null 2>&1 || die "taskpolicy not found (macOS 10.10+ required)"
    command -v nice >/dev/null 2>&1 || die "nice not found"
    export RRS_LOCAL_BUILD_THROTTLED=1
    # Re-exec ourselves under background QoS + lowest scheduling priority; the
    # whole process tree inherits both.
    exec taskpolicy -b nice -n 20 -- "$0" "$@"
fi

_ni="$(ps -o ni= -p $$ 2>/dev/null | tr -d ' ' || true)"
if [ -n "$_ni" ] && [ "$_ni" -lt 10 ] 2>/dev/null; then
    printf 'WARNING: niceness is %s, expected 20 (throttling may not be active)\n' "$_ni" >&2
fi

# --- argument parsing --------------------------------------------------------
while [ "$#" -gt 0 ]; do
    case "$1" in
        --help | -h)
            usage
            exit 0
            ;;
        --test)
            [ "$TESTS_MODE" != "all" ] || die "--test and --test-all are mutually exclusive"
            TESTS_MODE=fast
            ;;
        --test-all)
            [ "$TESTS_MODE" != "fast" ] || die "--test and --test-all are mutually exclusive"
            TESTS_MODE=all
            ;;
        --clean)
            DO_CLEAN=1
            ;;
        --jobs)
            [ "$#" -ge 2 ] || die "--jobs requires a value"
            JOBS="$2"
            shift
            ;;
        --jobs=*)
            JOBS="${1#*=}"
            ;;
        *)
            die "unknown argument: $1 (see --help)"
            ;;
    esac
    shift
done

case "$JOBS" in
    '' | *[!0-9]*) die "--jobs expects a positive integer, got: $JOBS" ;;
esac
if [ "$JOBS" -lt 1 ] || [ "$JOBS" -gt 64 ]; then
    die "--jobs out of range (1..64): $JOBS"
fi

# --- summary (printed on success and on failure) -----------------------------
print_summary() {
    [ "$SUMMARY_PRINTED" -eq 0 ] || return 0
    SUMMARY_PRINTED=1

    printf '\n=== build summary ===\n'
    printf '%-22s %s\n' "tree:" "$BUILD_DIR"
    printf '%-22s %s\n' "jobs:" "$JOBS"
    if [ "$CONFIG_SECONDS" -gt 0 ]; then
        printf '%-22s %ss\n' "configure:" "$CONFIG_SECONDS"
    else
        printf '%-22s %s\n' "configure:" "not run"
    fi
    if [ "$BUILD_FINISHED" -eq 1 ]; then
        printf '%-22s %ss\n' "build:" "$BUILD_SECONDS"
    elif [ "$BUILD_STARTED" -eq 1 ]; then
        printf '%-22s %s\n' "build:" "FAILED after $(( $(date +%s) - BUILD_STARTED ))s"
    else
        printf '%-22s %s\n' "build:" "not run"
    fi
    case "$TESTS_MODE" in
        none) printf '%-22s %s\n' "tests:" "skipped (pass --test or --test-all)" ;;
        fast) _tests_label="fast: unit + concert_check_helpers + ui_ascii" ;;
        all) _tests_label="all: unfiltered ctest (Mac: integration may block)" ;;
    esac
    if [ "$TESTS_MODE" != "none" ]; then
        if [ "$TESTS_FINISHED" -eq 1 ]; then
            printf '%-22s %ss\n' "tests:" "$TESTS_SECONDS"
            printf '%-22s %s\n' "tests set:" "$_tests_label"
        elif [ "$TESTS_STARTED" -eq 1 ]; then
            printf '%-22s %s\n' "tests:" "FAILED after $(( $(date +%s) - TESTS_STARTED ))s"
            printf '%-22s %s\n' "tests set:" "$_tests_label"
        else
            printf '%-22s %s\n' "tests:" "not run"
            printf '%-22s %s\n' "tests set:" "$_tests_label"
        fi
    fi
    if [ -d "$BUILD_DIR" ]; then
        printf '%-22s %s\n' "size:" "$(du -sh "$BUILD_DIR" 2>/dev/null | awk '{print $1}')"
    fi

    printf '\n--- ccache ---\n'
    if command -v ccache >/dev/null 2>&1; then
        ccache --show-stats 2>/dev/null || ccache -s 2>/dev/null || printf '(ccache stats unavailable)\n'
    else
        printf '(ccache not installed)\n'
    fi

    printf '\n--- thermal / power ---\n'
    pmset -g therm 2>/dev/null || printf '(pmset -g therm unavailable)\n'

    printf '\n--- load / memory ---\n'
    printf 'load average: %s\n' "$(sysctl -n vm.loadavg 2>/dev/null || uptime)"
    printf 'swap: %s\n' "$(sysctl -n vm.swapusage 2>/dev/null || printf 'n/a')"
    printf 'phys_footprint-free pages: %s\n' \
        "$(vm_stat 2>/dev/null | awk '/Pages free/ {print $3}' | tr -d '.')"
    printf '=== end summary ===\n'
}

trap print_summary EXIT

# --- toolchain checks --------------------------------------------------------
command -v cmake >/dev/null 2>&1 || die "cmake not found (brew install cmake)"
command -v ninja >/dev/null 2>&1 || die "ninja not found (brew install ninja)"
command -v ccache >/dev/null 2>&1 || die "ccache not found (brew install ccache)"

# Persist ccache settings (idempotent); env vars above cover per-invocation use.
mkdir -p "$CCACHE_DIR"
ccache --set-config="cache_dir=$CCACHE_DIR" >/dev/null 2>&1 || true
ccache --set-config="max_size=$CCACHE_MAXSIZE" >/dev/null 2>&1 || true

log "cmake  $(cmake --version | head -1)"
log "ninja  $(ninja --version)"
log "ccache $(ccache --version | head -1)"
log "ccache dir=$CCACHE_DIR max=$CCACHE_MAXSIZE"
log "throttle: taskpolicy -b, nice $(ps -o ni= -p $$ | tr -d ' '), jobs=$JOBS"

# --- clean -------------------------------------------------------------------
if [ "$DO_CLEAN" -eq 1 ]; then
    if [ -d "$BUILD_DIR" ]; then
        log "--clean: removing $BUILD_DIR (ccache is kept)"
        rm -rf "$BUILD_DIR"
    else
        log "--clean: $BUILD_DIR already absent"
    fi
fi

# --- configure ---------------------------------------------------------------
CONFIGURE_ARGS=(
    -S "$ROOT_DIR"
    -B "$BUILD_DIR"
    -G Ninja
    -DCMAKE_BUILD_TYPE=Release
    -DCMAKE_C_COMPILER_LAUNCHER=ccache
    -DCMAKE_CXX_COMPILER_LAUNCHER=ccache
)

log "configuring (Ninja, Release, ccache launcher)"
CONFIG_LOG="$(mktemp -t rrs-configure)"
CFG_START="$(date +%s)"
if ! CMAKE_BUILD_PARALLEL_LEVEL="$JOBS" cmake "${CONFIGURE_ARGS[@]}" >"$CONFIG_LOG" 2>&1; then
    # cmake >= 4.x hard-fails on cmake_minimum_required(VERSION < 3.5); some
    # pinned subprojects still declare old minimums. Retry once with the policy
    # floor instead of failing the whole build.
    if grep -qiE "Compatibility with CMake < 3\.5|cmake_minimum_required|CMAKE_POLICY_VERSION_MINIMUM" "$CONFIG_LOG"; then
        log "configure failed on the CMake < 3.5 compatibility policy; retrying with -DCMAKE_POLICY_VERSION_MINIMUM=3.5"
        CONFIG_CACHE_SAVED="$CONFIG_LOG.retry1"
        mv "$CONFIG_LOG" "$CONFIG_CACHE_SAVED"
        if ! CMAKE_BUILD_PARALLEL_LEVEL="$JOBS" cmake "${CONFIGURE_ARGS[@]}" \
            -DCMAKE_POLICY_VERSION_MINIMUM=3.5 >"$CONFIG_LOG" 2>&1; then
            printf '\n--- configure errors (first lines) ---\n' >&2
            grep -iE "error|CMake Error" "$CONFIG_LOG" | head -20 >&2 || tail -20 "$CONFIG_LOG" >&2
            die "configure failed (see $CONFIG_LOG)"
        fi
    else
        printf '\n--- configure errors (first lines) ---\n' >&2
        grep -iE "CMake Error|error:" "$CONFIG_LOG" | head -20 >&2 || tail -20 "$CONFIG_LOG" >&2
        die "configure failed (see $CONFIG_LOG)"
    fi
fi
CONFIG_SECONDS=$(( $(date +%s) - CFG_START ))
log "configure ok in ${CONFIG_SECONDS}s"
rm -f "$CONFIG_LOG" "$CONFIG_LOG.retry1" 2>/dev/null || true

# --- build -------------------------------------------------------------------
BUILD_STARTED="$(date +%s)"
log "building with -j $JOBS (CMAKE_BUILD_PARALLEL_LEVEL=$JOBS)"
if ! CMAKE_BUILD_PARALLEL_LEVEL="$JOBS" cmake --build "$BUILD_DIR" --parallel "$JOBS"; then
    die "build failed"
fi
BUILD_FINISHED=1
BUILD_SECONDS=$(( $(date +%s) - BUILD_STARTED ))
log "build ok in ${BUILD_SECONDS}s"

# --- optional tests ----------------------------------------------------------
if [ "$TESTS_MODE" = "fast" ]; then
    log "running the fast ctest set (unit binary + device-free helpers, per-test timeout ${CTEST_FAST_TIMEOUT}s)"
    log "filter: -R '${FAST_CTEST_REGEX}'"
    TESTS_STARTED="$(date +%s)"
    ctest --test-dir "$BUILD_DIR" -C Release --output-on-failure \
        --timeout "$CTEST_FAST_TIMEOUT" -R "$FAST_CTEST_REGEX"
    TESTS_FINISHED=1
    TESTS_SECONDS=$(( $(date +%s) - TESTS_STARTED ))
    log "fast ctest set finished in ${TESTS_SECONDS}s (integration suite NOT run; use --test-all on Linux for that)"
elif [ "$TESTS_MODE" = "all" ]; then
    printf '\n' >&2
    printf 'WARNING: --test-all runs the UNFILTERED ctest suite.\n' >&2
    printf 'WARNING: on macOS the headless integration binary cannot create a CoreAudio context\n' >&2
    printf 'WARNING: (no Info.plist / permission) and blocks in DeviceManager::addContext for up to\n' >&2
    printf 'WARNING: %ss, so this run is slow and can end red for environmental reasons.\n' "$CTEST_TIMEOUT" >&2
    printf 'WARNING: run the full suite on the Linux build machine; use --test for a Mac smoke check.\n' >&2
    printf '\n' >&2
    log "running the FULL ctest suite (no filter, per-test timeout ${CTEST_TIMEOUT}s)"
    TESTS_STARTED="$(date +%s)"
    ctest --test-dir "$BUILD_DIR" -C Release --output-on-failure --timeout "$CTEST_TIMEOUT"
    TESTS_FINISHED=1
    TESTS_SECONDS=$(( $(date +%s) - TESTS_STARTED ))
    log "full ctest suite finished in ${TESTS_SECONDS}s"
else
    log "skipping ctest (pass --test for the fast set, --test-all for the full suite)"
fi

log "done"
