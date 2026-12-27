#!/usr/bin/env bash
# -----------------------------------------------------------------------------
# make-appimage.sh — build an UNSIGNED x86_64 AppImage for raw-radio-studio
#
# Epic 0. Uses `linuxdeploy`, which deploys the executable together with its
# non-core shared-library dependencies, generates AppRun, and produces the
# AppImage in one step (appimagetool support is bundled in linuxdeploy, so no
# second download is needed). The AppDir also carries the AGPLv3 compliance set
# (LICENSE + NOTICE + LICENSES/) under usr/share/doc/raw-radio-studio/.
#
# linuxdeploy is pinned to an exact release for reproducibility. It is itself an
# AppImage; `APPIMAGE_EXTRACT_AND_RUN=1` lets it run on runners without FUSE
# (ubuntu-24.04 ships no libfuse2 by default).
#
# Usage:
#   packaging/linux/make-appimage.sh <binary|build-root> <version> <output-dir>
#
# The first argument is the built executable. A CMake build root
# (e.g. `build`, as produced by `cmake -B build`) is also accepted and resolved
# to the standard artefact path (see packaging/linux/lib.sh).
#
# Output:
#   <output-dir>/raw-radio-studio-<version>-x86_64.AppImage
#
# Env overrides:
#   LINUXDEPLOY_VERSION  (default: 1-alpha-20251107-1)
#   LINUXDEPLOY_URL      (default: derived from the pinned version)
#   LINUXDEPLOY_SHA256   (default: pinned checksum for the version/arch above;
#                         only override together with VERSION/URL)
# -----------------------------------------------------------------------------
set -euo pipefail

BIN_ARG="${1:?usage: make-appimage.sh <binary|build-root> <version> <output-dir>}"
VERSION="${2:?usage: make-appimage.sh <binary|build-root> <version> <output-dir>}"
OUTDIR="${3:?usage: make-appimage.sh <binary|build-root> <version> <output-dir>}"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=packaging/linux/lib.sh
source "${SCRIPT_DIR}/lib.sh"

BIN="$(rrs_resolve_binary "${BIN_ARG}")" || exit 1
BIN="$(cd "$(dirname "${BIN}")" && pwd)/$(basename "${BIN}")"

if [[ ! -x "${BIN}" ]]; then
    echo "error: executable not found: ${BIN}" >&2
    exit 1
fi

ARCH="$(uname -m)"
case "${ARCH}" in
    x86_64)
        LD_ASSET="linuxdeploy-x86_64.AppImage"
        # sha256 of linuxdeploy-x86_64.AppImage @ 1-alpha-20251107-1
        LD_SHA256="c20cd71e3a4e3b80c3483cef793cda3f4e990aca14014d23c544ca3ce1270b4d"
        ;;
    aarch64|arm64)
        LD_ASSET="linuxdeploy-aarch64.AppImage"
        # sha256 of linuxdeploy-aarch64.AppImage @ 1-alpha-20251107-1
        LD_SHA256="620095110d693282b8ebeb244a95b5e911cf8f65f76c88b4b47d16ae6346fcff"
        ;;
    *) echo "error: unsupported architecture: ${ARCH}" >&2; exit 1 ;;
esac

LINUXDEPLOY_VERSION="${LINUXDEPLOY_VERSION:-1-alpha-20251107-1}"
LINUXDEPLOY_URL="${LINUXDEPLOY_URL:-https://github.com/linuxdeploy/linuxdeploy/releases/download/${LINUXDEPLOY_VERSION}/${LD_ASSET}}"
# Pinned integrity checksum. If you override LINUXDEPLOY_VERSION/URL you MUST
# also supply a matching LINUXDEPLOY_SHA256, otherwise verification fails.
LINUXDEPLOY_SHA256="${LINUXDEPLOY_SHA256:-${LD_SHA256}}"

WORK="$(mktemp -d)"
cleanup() { rm -rf "${WORK}"; }
trap cleanup EXIT

TOOLS="${WORK}/tools"
APPDIR="${WORK}/raw-radio-studio.AppDir"
mkdir -p "${TOOLS}" "${APPDIR}" "${OUTDIR}"
OUTDIR="$(cd "${OUTDIR}" && pwd)"

# AGPLv3 compliance: embed the license texts in the AppImage by staging them in
# the AppDir. Placed under usr/share/doc/<app>/ — the FHS location for package
# documentation, mirroring the .deb layout — so both Linux artifacts carry the
# same AGPLv3 + NOTICE + LICENSES/ set. Staged *before* linuxdeploy runs: its
# final appimagetool step packs the whole AppDir verbatim.
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
DOC_DIR="${APPDIR}/usr/share/doc/raw-radio-studio"
mkdir -p "${DOC_DIR}/LICENSES"
for f in LICENSE NOTICE; do
    if [[ -f "${REPO_ROOT}/${f}" ]]; then
        cp "${REPO_ROOT}/${f}" "${DOC_DIR}/${f}"
    else
        echo "error: required license file missing: ${REPO_ROOT}/${f}" >&2
        exit 1
    fi
done
if [[ -d "${REPO_ROOT}/LICENSES" ]]; then
    cp -R "${REPO_ROOT}/LICENSES/." "${DOC_DIR}/LICENSES/"
else
    echo "error: required license directory missing: ${REPO_ROOT}/LICENSES" >&2
    exit 1
fi
# Install notes (AppImage + the libfuse2 caveat on Ubuntu 24.04).
[[ -f "${SCRIPT_DIR}/INSTALL.txt" ]] && cp "${SCRIPT_DIR}/INSTALL.txt" \
    "${DOC_DIR}/INSTALL.txt"
# LAME rebuild/replace instructions (LGPL relink obligation).
if [[ -f "${REPO_ROOT}/docs/REBUILD_WITH_LAME.md" ]]; then
    cp "${REPO_ROOT}/docs/REBUILD_WITH_LAME.md" "${DOC_DIR}/REBUILD_WITH_LAME.md"
fi

# LGPL: libmp3lame is a SEPARATE shared library. Stage it in the AppDir's
# usr/lib BEFORE linuxdeploy builds the image (so the AppImage contains it even
# if linuxdeploy does not resolve the build-tree rpath) and verify the binary
# carries a DT_NEEDED for it (dynamic link, never a static embed).
LAME_LIB="$(rrs_resolve_lame_library "${BIN}")" || exit 1
mkdir -p "${APPDIR}/usr/lib"
cp -L "${LAME_LIB}" "${APPDIR}/usr/lib/libmp3lame.so.0"
if command -v readelf >/dev/null 2>&1; then
    if ! readelf -d "${BIN}" | grep -q 'NEEDED.*libmp3lame'; then
        echo "error: ${BIN} does not dynamically link libmp3lame (DT_NEEDED missing)" >&2
        exit 1
    fi
fi
if command -v nm >/dev/null 2>&1; then
    if nm -D --undefined-only "${APPDIR}/usr/lib/libmp3lame.so.0" 2>/dev/null | grep -q 'mpg123_'; then
        echo "error: libmp3lame references mpg123_* (GPL decoder must not be present)" >&2
        exit 1
    fi
fi

LINUXDEPLOY="${TOOLS}/linuxdeploy"
curl -fsSL -o "${LINUXDEPLOY}" "${LINUXDEPLOY_URL}"

# Verify integrity BEFORE making it executable or running it. `sha256sum -c -`
# reads "<hash>  <file>" pairs; a mismatch exits non-zero and (with `set -e`)
# aborts the build. This guards against a tampered/spoofed release asset.
if ! echo "${LINUXDEPLOY_SHA256}  ${LINUXDEPLOY}" | sha256sum -c -; then
    echo "error: linuxdeploy checksum verification FAILED" >&2
    echo "       url:      ${LINUXDEPLOY_URL}" >&2
    echo "       expected: ${LINUXDEPLOY_SHA256}" >&2
    echo "       actual:   $(sha256sum "${LINUXDEPLOY}" | awk '{print $1}')" >&2
    exit 1
fi

chmod +x "${LINUXDEPLOY}"

# Run the linuxdeploy AppImage without FUSE.
export APPIMAGE_EXTRACT_AND_RUN=1

# Populate the AppDir and produce the AppImage. linuxdeploy writes the output
# into the current working directory, so run from OUTDIR and use absolute paths.
rm -f "${OUTDIR}"/*.AppImage
(
    cd "${OUTDIR}"
    ARCH="${ARCH}" "${LINUXDEPLOY}" \
        --appdir "${APPDIR}" \
        --executable "${BIN}" \
        --desktop-file "${SCRIPT_DIR}/raw-radio-studio.desktop" \
        --icon-file "${SCRIPT_DIR}/raw-radio-studio.png" \
        --output appimage
)

# Post-deploy sanity: the AppDir must still carry the separate libmp3lame.
if ! find "${APPDIR}" -name 'libmp3lame.so*' -print -quit | grep -q .; then
    echo "error: linuxdeploy dropped libmp3lame from the AppDir" >&2
    exit 1
fi

PRODUCED="$(find "${OUTDIR}" -maxdepth 1 -name '*.AppImage' -print -quit)"
if [[ -z "${PRODUCED}" ]]; then
    echo "error: linuxdeploy did not produce an AppImage" >&2
    exit 1
fi

TARGET="${OUTDIR}/raw-radio-studio-${VERSION}-${ARCH}.AppImage"
if [[ "${PRODUCED}" != "${TARGET}" ]]; then
    mv -f "${PRODUCED}" "${TARGET}"
fi
chmod +x "${TARGET}"

# Smoke check: the AppImage runtime executes usr/bin/raw-radio-studio; the app
# supports a headless --version path.
"${TARGET}" --version || echo "warning: AppImage --version smoke check failed (continuing)"

echo "created: ${TARGET}"
ls -lh "${TARGET}"
