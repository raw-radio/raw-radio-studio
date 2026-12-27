# Vendored LAME 3.100 encoder (studio provenance)

This directory contains the **encoder-only** sources of LAME 3.100 used by
raw-radio-studio for MP3 mix exports (320 kbps CBR).

- **Project:** LAME (LAME Ain't an MP3 Encoder)
- **Version:** 3.100 (released 2017-10-13)
- **Upstream:** https://sourceforge.net/projects/lame/files/lame/3.100/
- **Tarball:** `lame-3.100.tar.gz`
- **SHA-256:** `ddfe36cab873794038ae2c1210557ad34857a4b6bdc515785d1da9e175b1da1e`

## Vendored contents

- `libmp3lame/*.c`, `libmp3lame/*.h` — the encoder sources from the tarball
  (`lame-3.100/libmp3lame/`), unmodified.
- `libmp3lame/vector/lame_intrin.h` — declaration header only, kept because
  `fft.c` includes it unconditionally (its SSE symbols are only *called* under
  `HAVE_XMMINTRIN_H`, which is intentionally undefined).
- `include/lame.h` — public encoder API (`lame-3.100/include/lame.h`).
- `config.h` — **hand-written portable** configuration for macOS (libSystem)
  and Linux (glibc). Not part of upstream (upstream generates it with
  autoconf at build time).
- `COPYING`, `LICENSE` — upstream LGPL / Q&A texts. The repository copies them
  to `LICENSES/LAME-LGPL-2.0.txt` and `LICENSES/LAME-LICENSE-NOTE.txt`;
  `LICENSES/LGPL-2.1.txt` covers `libmp3lame/gain_analysis.c`/`.h`
  (LGPL-2.1-or-later).

## Deliberately NOT vendored

- `mpglib/` — the GPL MP3 **decoder** is not part of this encoder build.
  `HAVE_MPGLIB` is **not** defined in `config.h`, so
  `libmp3lame/mpglib_interface.c` compiles to an empty object; the library
  references no `mpg123_*` symbols.
- `frontend/` — the `lame` command-line tool (GPL).
- `i386/` — NASM/assembly fast paths.
- `vector/*.c` — x86 SSE intrinsic implementation bodies (portable C fallbacks
  are used on every platform).

## License and linking

LAME is licensed under the GNU Library General Public License v2 or later
(**LGPL-2.0-or-later**); `gain_analysis.c/.h` are **LGPL-2.1-or-later**. The
studio builds it as a **separate shared library** (`raw_radio_lame`, output
`libmp3lame`, SONAME 0) and links the application and test binaries dynamically
— macOS: `raw-radio-studio.app/Contents/Frameworks/libmp3lame.0.dylib`
(`install_name @rpath/libmp3lame.0.dylib`); Linux: private
`/usr/lib/raw-radio-studio/libmp3lame.so.0` with rpath
`$ORIGIN/../lib/raw-radio-studio` (AppImage: `usr/lib/`). The relink/replace
procedure is in `docs/REBUILD_WITH_LAME.md`; the packaging integrity guard is
`scripts/check-lame-bundle.sh`.

## Building

Built by the top-level `CMakeLists.txt` (target `raw_radio_lame`, C99, PIC, no
extra flags); no autotools/NDK step is involved. See
`docs/REBUILD_WITH_LAME.md` for rebuilding and replacing the library.
