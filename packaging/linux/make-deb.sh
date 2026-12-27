#!/usr/bin/env bash
# -----------------------------------------------------------------------------
# make-deb.sh — build a Debian package for raw-radio-studio
#
# Epic 0. Produces a curated, UNSIGNED .deb for Ubuntu 24.04+.
#
# Why not `cpack -G DEB`?
#   JUCE and Tracktion Engine register their own CMake `install()` rules
#   (JUCE config files + the `juceaide` tool; Tracktion module headers). CPack's
#   monolithic install runs *all* of them, so a CPack-generated .deb is polluted
#   with ~20 MB of build tooling and headers. CPack has no reliable way to
#   exclude third-party install rules. We therefore stage exactly the runtime
#   files and build the archive with `dpkg-deb` — the same underlying tool CPack
#   uses — which is fully deterministic.
#
# Runtime dependencies are still derived automatically with `dpkg-shlibdeps`
# (run against the linked ELF binary), so we do not hard-code distro-specific
# package names (e.g. libasound2 vs libasound2t64). If dpkg-shlibdeps is
# unavailable/fails, we fall back to a static Ubuntu 24.04 dependency list.
#
# Usage:
#   packaging/linux/make-deb.sh <binary|build-root> <version> <output-dir>
#
# The first argument is the built executable. A CMake build root
# (e.g. `build`, as produced by `cmake -B build`) is also accepted and resolved
# to the standard artefact path (see packaging/linux/lib.sh).
#
# Output:
#   <output-dir>/raw-radio-studio-<version>-<arch>.deb   (arch: amd64 / arm64)
# -----------------------------------------------------------------------------
set -euo pipefail

BIN_ARG="${1:?usage: make-deb.sh <binary|build-root> <version> <output-dir>}"
VERSION="${2:?usage: make-deb.sh <binary|build-root> <version> <output-dir>}"
OUTDIR="${3:?usage: make-deb.sh <binary|build-root> <version> <output-dir>}"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=packaging/linux/lib.sh
source "${SCRIPT_DIR}/lib.sh"

BIN="$(rrs_resolve_binary "${BIN_ARG}")" || exit 1
BIN="$(cd "$(dirname "${BIN}")" && pwd)/$(basename "${BIN}")"
mkdir -p "${OUTDIR}"
OUTDIR="$(cd "${OUTDIR}" && pwd)"

if [[ ! -x "${BIN}" ]]; then
    echo "error: executable not found: ${BIN}" >&2
    exit 1
fi

# Debian architecture name (x86_64 -> amd64, aarch64 -> arm64).
case "$(uname -m)" in
    x86_64)        DEB_ARCH="amd64" ;;
    aarch64|arm64) DEB_ARCH="arm64" ;;
    *)             DEB_ARCH="$(dpkg --print-architecture)" ;;
esac

WORK="$(mktemp -d)"
cleanup() { rm -rf "${WORK}"; }
trap cleanup EXIT

PKG="${WORK}/raw-radio-studio"
mkdir -p \
    "${PKG}/DEBIAN" \
    "${PKG}/usr/bin" \
    "${PKG}/usr/lib/raw-radio-studio" \
    "${PKG}/usr/share/applications" \
    "${PKG}/usr/share/doc/raw-radio-studio"

install -m 0755 "${BIN}" "${PKG}/usr/bin/raw-radio-studio"

# LGPL: libmp3lame is a SEPARATE shared library in a PRIVATE directory (never
# the system /usr/lib). The binary's rpath ($ORIGIN/../lib/raw-radio-studio)
# finds it there. Verify the dynamic dependency (DT_NEEDED) instead of relying
# on an implicit transitive link.
LAME_LIB="$(rrs_resolve_lame_library "${BIN}")" || exit 1
install -m 0755 "${LAME_LIB}" "${PKG}/usr/lib/raw-radio-studio/libmp3lame.so.0"
if command -v readelf >/dev/null 2>&1; then
    if ! readelf -d "${BIN}" | grep -q 'NEEDED.*libmp3lame'; then
        echo "error: ${BIN} does not dynamically link libmp3lame (DT_NEEDED missing)" >&2
        exit 1
    fi
fi
if command -v nm >/dev/null 2>&1; then
    if nm -D --undefined-only "${PKG}/usr/lib/raw-radio-studio/libmp3lame.so.0" 2>/dev/null \
        | grep -q 'mpg123_'; then
        echo "error: libmp3lame references mpg123_* (GPL decoder must not be present)" >&2
        exit 1
    fi
fi
install -m 0644 "${SCRIPT_DIR}/raw-radio-studio.desktop" \
    "${PKG}/usr/share/applications/raw-radio-studio.desktop"

# Application icons: install the full hicolor set (16..512) so launchers pick a
# crisp size. Generated from assets/brand/app-icon.svg by
# assets/brand/generate-icons.sh and committed under packaging/linux/icons/.
for size in 16 24 32 48 64 128 256 512; do
    src_icon="${SCRIPT_DIR}/icons/hicolor/${size}x${size}/apps/raw-radio-studio.png"

    if [[ ! -f "${src_icon}" ]]; then
        echo "error: missing packaged icon: ${src_icon}" >&2
        exit 1
    fi

    dest_dir="${PKG}/usr/share/icons/hicolor/${size}x${size}/apps"
    install -d "${dest_dir}"
    install -m 0644 "${src_icon}" "${dest_dir}/raw-radio-studio.png"
done

# Ship the license texts (AGPLv3 + NOTICE) in the package. NOTICE references the
# verbatim third-party texts under LICENSES/, so those must be present too —
# otherwise the package documents licenses that are not actually shipped.
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
DOC_DIR="${PKG}/usr/share/doc/raw-radio-studio"
[[ -f "${REPO_ROOT}/LICENSE" ]] && cp "${REPO_ROOT}/LICENSE" "${DOC_DIR}/copyright"
[[ -f "${REPO_ROOT}/NOTICE" ]] && cp "${REPO_ROOT}/NOTICE" "${DOC_DIR}/NOTICE"
if [[ -d "${REPO_ROOT}/LICENSES" ]]; then
    cp -R "${REPO_ROOT}/LICENSES" "${DOC_DIR}/LICENSES"
else
    echo "error: required license directory missing: ${REPO_ROOT}/LICENSES" >&2
    exit 1
fi
# Install notes (Debian + AppImage + the libfuse2 caveat on Ubuntu 24.04).
[[ -f "${SCRIPT_DIR}/INSTALL.txt" ]] && cp "${SCRIPT_DIR}/INSTALL.txt" \
    "${DOC_DIR}/INSTALL.txt"
# LAME rebuild/replace instructions (LGPL relink obligation).
if [[ -f "${REPO_ROOT}/docs/REBUILD_WITH_LAME.md" ]]; then
    cp "${REPO_ROOT}/docs/REBUILD_WITH_LAME.md" "${DOC_DIR}/REBUILD_WITH_LAME.md"
fi

INSTALLED_KB="$(du -sk "${PKG}/usr" | awk '{print $1}')"

# --- Runtime dependencies (auto) --------------------------------------------
# A minimal debian/control is required for dpkg-shlibdeps to resolve the package
# that owns the executable. `debian/shlibs.local` tells dpkg-shlibdeps that
# libmp3lame.so.0 is shipped by THIS package (private dir), so it does not
# look for a system libmp3lame package.
mkdir -p "${PKG}/debian"
echo "libmp3lame 0 raw-radio-studio" > "${PKG}/debian/shlibs.local"
cat > "${PKG}/debian/control" <<EOF
Source: raw-radio-studio
Section: sound
Priority: optional
Maintainer: raw-radio <raw-radio@users.noreply.github.com>
Standards-Version: 4.6.2

Package: raw-radio-studio
Architecture: ${DEB_ARCH}
Depends: \${shlibs:Depends}
Description: Free, open-source (AGPLv3) tracking-first DAW
 Built on JUCE and Tracktion Engine.
EOF

FALLBACK_DEPS="libasound2t64, libatomic1, libfontconfig1, libfreetype6, libc6, libgcc-s1, libstdc++6"

DEPS=""
if command -v dpkg-shlibdeps >/dev/null 2>&1; then
    DEPS="$(cd "${PKG}" && LD_LIBRARY_PATH="${PKG}/usr/lib/raw-radio-studio" \
            dpkg-shlibdeps -O --ignore-missing-info \
            -e usr/bin/raw-radio-studio -e usr/lib/raw-radio-studio/libmp3lame.so.0 \
            2>/dev/null | sed -n 's/^shlibs:Depends=//p' || true)"
fi
if [[ -z "${DEPS}" ]]; then
    echo "warning: dpkg-shlibdeps unavailable/failed; using static dependency list" >&2
    DEPS="${FALLBACK_DEPS}"
fi
rm -rf "${PKG}/debian"

cat > "${PKG}/DEBIAN/control" <<EOF
Package: raw-radio-studio
Version: ${VERSION}
Section: sound
Priority: optional
Architecture: ${DEB_ARCH}
Depends: ${DEPS}
Installed-Size: ${INSTALLED_KB}
Maintainer: raw-radio <raw-radio@users.noreply.github.com>
Homepage: https://github.com/raw-radio/raw-radio-studio
Description: Free, open-source (AGPLv3) tracking-first DAW
 raw-radio-studio is a tracking-first digital audio workstation built on
 JUCE and Tracktion Engine.
EOF

TARGET="${OUTDIR}/raw-radio-studio-${VERSION}-${DEB_ARCH}.deb"
rm -f "${TARGET}"

if command -v fakeroot >/dev/null 2>&1; then
    fakeroot dpkg-deb --build --root-owner-group "${PKG}" "${TARGET}"
else
    dpkg-deb --build --root-owner-group "${PKG}" "${TARGET}"
fi

echo "created: ${TARGET}"
dpkg-deb --info "${TARGET}"
ls -lh "${TARGET}"
