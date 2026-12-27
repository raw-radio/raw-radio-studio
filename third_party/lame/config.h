/*
 * config.h — hand-written portable configuration header for the vendored
 * LAME 3.100 encoder sources (libmp3lame/ only; no mpglib/frontend/i386).
 *
 * Upstream generates this file with autoconf on the build host. macOS
 * (libSystem) and Linux (glibc) provide every header LAME needs, so this is a
 * portable subset.
 *
 * x86-only fast paths (NASM assembly, MMX/SSE intrinsics) and the optional
 * x86 vector module (libmp3lame/vector/*.c) are deliberately left out so every
 * platform uses LAME's portable C fallbacks. HAVE_MPGLIB is intentionally NOT
 * defined: the decoder (mpglib, GPL) is not part of this vendored encoder
 * (mpglib_interface.c compiles to an empty object).
 */
#ifndef LAME_CONFIG_H
#define LAME_CONFIG_H

/* Standard C99/POSIX headers available on macOS and Linux. */
#define STDC_HEADERS 1
#define HAVE_ERRNO_H 1
#define HAVE_FCNTL_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_LIMITS_H 1
#define HAVE_MEMORY_H 1
#define HAVE_STDINT_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_STRINGS_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_UNISTD_H 1

/*
 * The ieee754/ieee854 helper typedefs are normally emitted by autoheader
 * (config.h.in). No libc ships them, so define them here. The HAVE_*_T
 * variants are intentionally left undefined — LAME's int16_t/... types come
 * from <inttypes.h> (see machine.h / gain_analysis.h).
 */
typedef float ieee754_float32_t;
typedef double ieee754_float64_t;
typedef long double ieee854_float80_t;

#define PACKAGE "lame"
#define PACKAGE_NAME "lame"
#define PACKAGE_TARNAME "lame"
#define PACKAGE_VERSION "3.100"
#define PACKAGE_STRING "lame 3.100"
#define PACKAGE_URL ""
#define PACKAGE_BUGREPORT ""
#define VERSION "3.100"

#define LAME_LIBRARY_BUILD 1

/* Faster log approximation with enough precision (upstream default on). */
#define USE_FAST_LOG 1
/* IEEE-754 compatible machines (macOS/Linux) may use the takehiro hack. */
#define TAKEHIRO_IEEE754_HACK 1

#endif /* LAME_CONFIG_H */
