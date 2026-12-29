#!/usr/bin/env bash
# -----------------------------------------------------------------------------
# check-lame-bundle.sh — verify the LAME MP3 export legal/packaging invariants.
#
# Checks (lawyer conditions for shipping LAME 3.100 in the studio):
#   1. LICENSES/LAME-LGPL-2.0.txt and LICENSES/LGPL-2.1.txt exist;
#   2. NOTICE mentions LAME and the LGPL;
#   3. the vendored tree does NOT contain mpglib/frontend/i386/vector sources;
#   4. a libmp3lame shared library has NO mpg123_* symbols (GPL decoder);
#   5. a binary dynamically links libmp3lame (LC_LOAD_DYLIB @rpath on macOS or
#      DT_NEEDED on Linux) — never a static embed.
#
# Usage:
#   scripts/check-lame-bundle.sh [--lib <libmp3lame path>] [--binary <executable>]
# Exit code 0 = OK.
# -----------------------------------------------------------------------------
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

LIB=""
BIN=""
while [[ $# -gt 0 ]]; do
    case "$1" in
        --lib) LIB="${2:?}"; shift 2 ;;
        --binary) BIN="${2:?}"; shift 2 ;;
        *) echo "error: unknown argument: $1" >&2; exit 2 ;;
    esac
done

fail() { echo "error: $*" >&2; exit 1; }

for f in LICENSES/LAME-LGPL-2.0.txt LICENSES/LGPL-2.1.txt LICENSES/LAME-LICENSE-NOTE.txt; do
    [[ -s "${REPO_ROOT}/${f}" ]] || fail "missing license text: ${f}"
done
[[ -f "${REPO_ROOT}/docs/REBUILD_WITH_LAME.md" ]] || fail "missing docs/REBUILD_WITH_LAME.md"
grep -q "LAME" "${REPO_ROOT}/NOTICE" || fail "NOTICE has no LAME entry"
grep -q "LGPL" "${REPO_ROOT}/NOTICE" || fail "NOTICE has no LGPL entry"

# NOTE: piped checks use `grep -c ... >/dev/null` (never `grep -q`): with
# `set -o pipefail`, `grep -q` closes the pipe on the first match and the
# upstream `nm`/`otool`/`readelf`/`find` dies from SIGPIPE (exit 141), which
# would turn a real match into a false negative. `grep -c` consumes all output.
for banned in mpglib frontend i386; do
    if find "${REPO_ROOT}/third_party/lame" -maxdepth 3 -iname "*${banned}*" \
        ! -name "mpglib_interface.c" -print -quit | grep -c . >/dev/null; then
        fail "vendored LAME contains a banned directory/file: ${banned}"
    fi
done
if find "${REPO_ROOT}/third_party/lame/libmp3lame/vector" -name "*.c" -print -quit 2>/dev/null \
    | grep -c . >/dev/null; then
    fail "vendored LAME contains vector/*.c (x86 intrinsics must be excluded)"
fi
if grep -Eq "^#define HAVE_MPGLIB" "${REPO_ROOT}/third_party/lame/config.h"; then
    fail "config.h defines HAVE_MPGLIB (GPL decoder would be compiled)"
fi

if [[ -n "${LIB}" ]]; then
    [[ -f "${LIB}" ]] || fail "lib not found: ${LIB}"
    if [[ "${LIB}" == *.dylib ]]; then
        if nm -gU "${LIB}" 2>/dev/null | grep -c "mpg123_" >/dev/null; then
            fail "mpg123_* symbols present in ${LIB}"
        fi
    else
        if nm -D --undefined-only "${LIB}" 2>/dev/null | grep -c "mpg123_" >/dev/null; then
            fail "mpg123_* references present in ${LIB}"
        fi
        if nm -D "${LIB}" 2>/dev/null | grep -c "mpg123_" >/dev/null; then
            fail "mpg123_* symbols present in ${LIB}"
        fi
    fi
fi

if [[ -n "${BIN}" ]]; then
    [[ -x "${BIN}" ]] || fail "binary not executable: ${BIN}"
    if [[ "${BIN}" == *.app/Contents/MacOS/* ]]; then
        otool -L "${BIN}" | grep -c "@rpath/libmp3lame" >/dev/null \
            || fail "no @rpath/libmp3lame load command in ${BIN}"
    elif command -v readelf >/dev/null 2>&1; then
        readelf -d "${BIN}" | grep -c "NEEDED.*libmp3lame" >/dev/null \
            || fail "no DT_NEEDED libmp3lame in ${BIN}"
    elif command -v otool >/dev/null 2>&1; then
        otool -L "${BIN}" | grep -c "libmp3lame" >/dev/null \
            || fail "no libmp3lame load command in ${BIN}"
    fi
fi

echo "OK: LAME licensing/packaging invariants hold"
