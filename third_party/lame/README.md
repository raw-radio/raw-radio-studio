# Vendored LAME (libmp3lame)

This directory contains the **unmodified** libmp3lame encoder sources from:

- **Project:** LAME (LAME Ain't an MP3 Encoder)
- **Version:** 3.100 (released 2017-10-13)
- **Upstream:** https://sourceforge.net/projects/lame/files/lame/3.100/
- **Tarball:** `lame-3.100.tar.gz`
- **SHA-256:** `ddfe36cab873794038ae2c1210557ad34857a4b6bdc515785d1da9e175b1da1e`

Vendored contents:

- `libmp3lame/` — encoder `.c`/`.h` sources. The `i386/` (NASM asm),
  `vector/*.c` (SSE implementation bodies) and `mpglib/` (MP3 decoder) sources
  are excluded — the portable C paths are used on every ABI. The declaration
  header `libmp3lame/vector/lame_intrin.h` is kept because `fft.c`/`quantize.c`
  include it unconditionally (its symbols are only *called* under
  `HAVE_XMMINTRIN_H`, which is intentionally undefined).
- `include/lame.h` — public encoder API.
- `config.h` — **hand-written** Android/NDK configuration (see header comment).
  Not part of upstream; upstream generates it with autoconf at build time.
- `COPYING`, `LICENSE` — upstream LGPL-2.1 license texts.

## License

LAME is licensed under the **GNU Library General Public License v2** or later
(**LGPL-2.0-or-later**), see `COPYING` / `LICENSE` in this directory.

RAW Radio builds libmp3lame as its own shared library **`libmp3lame.so`** and
links the JNI wrapper `librawradio_mp3.so` against it dynamically
(`DT_NEEDED libmp3lame.so`). This relink-friendly layout satisfies the LGPL §6
obligation; the vendored sources in this directory satisfy source availability.
See `client_app/THIRD_PARTY_NOTICES.md` and `client_app/docs/REBUILD_WITH_LAME.md`
(plan tasks T6.6 / T12.5).

## Building

Compiled as a **shared** library by `app/src/main/cpp/CMakeLists.txt` (see that
file). Requires NDK r27+; no autotools step is involved.
