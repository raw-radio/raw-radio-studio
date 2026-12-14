#!/usr/bin/env python3
"""GUI/CLI strings must be ASCII (the app's LookAndFeel font has no U+2026 etc.).

Scans `.cpp/.h` under `src/` and reports non-ASCII characters INSIDE string
literals (double quotes), ignoring comments (`//`, `/* */`) and character
literals. C++ string literals cannot span lines without a backslash continuation,
so one line at a time is enough for this guard.

Usage: check_ui_ascii.py [root]   (default: ../src relative to this file)
Exit code 0 = clean, 1 = offenders (printed as `path:line: U+XXXX 'char'`).
"""

import os
import re
import sys

# Non-ASCII hidden in an ESCAPE is still non-ASCII on screen. `\u2014` is pure
# ASCII in the file, so the raw-byte scan below could never see it — that is
# exactly how the compact meter's "IN 14 · mono" caption shipped with a glyph the
# UI font cannot draw. Flag the escape itself.
ESCAPE_NON_ASCII = re.compile (r'\\u([0-9a-fA-F]{4})'
                               r'|\\u\{([0-9a-fA-F]{1,6})\}'
                               r'|\\x([0-9a-fA-F]{2})')


def strip_block_comments(line: str) -> str:
    """Remove complete /* ... */ spans (and openers) outside string literals."""
    out = ""
    i = 0
    in_string = False

    while i < len(line):
        ch = line[i]

        if ch == '"':
            in_string = not in_string
            out += ch
            i += 1
            continue

        if not in_string and ch == "/" and i + 1 < len(line) and line[i + 1] == "*":
            end = line.find("*/", i + 2)

            if end < 0:
                return out          # opener only: caller switches to block mode

            i = end + 2
            continue

        out += ch
        i += 1

    return out


def strip_comment(line: str) -> str:
    """Remove a // comment that is not inside a string literal."""
    in_string = False
    escaped = False

    for i, ch in enumerate(line):
        if escaped:
            escaped = False
            continue
        if ch == "\\" and in_string:
            escaped = True
            continue
        if ch == '"':
            in_string = not in_string
            continue
        if not in_string and ch == "/" and i + 1 < len(line) and line[i + 1] == "/":
            return line[:i]

    return line


def string_literals(line: str):
    """Yield (start, text) for every complete double-quoted literal on the line."""
    i = 0
    length = len(line)

    while i < length:
        if line[i] != '"':
            i += 1
            continue

        start = i
        i += 1
        escaped = False

        while i < length:
            ch = line[i]

            if escaped:
                escaped = False
            elif ch == "\\":
                escaped = True
            elif ch == '"':
                yield start, line[start:i + 1]
                break
            elif ch == "'":
                # Char literal inside a string is just text; keep going.
                pass

            i += 1

        i += 1


def escaped_non_ascii(literal: str):
    """Code points > 0x7F written as \\uXXXX / \\u{XXXX} / \\xNN inside a literal."""
    for match in ESCAPE_NON_ASCII.finditer (literal):
        hex_digits = match.group (1) or match.group (2) or match.group (3)
        code = int (hex_digits, 16)

        if code > 0x7F:
            yield code


def scan(root: str):
    offenders = []

    for directory, _, files in os.walk(root):
        for name in sorted(files):
            if not name.endswith((".cpp", ".h")):
                continue

            path = os.path.join(directory, name)
            in_block_comment = False

            with open(path, encoding="utf-8", errors="replace") as handle:
                for number, raw in enumerate(handle, start=1):
                    line = raw.rstrip("\n")

                    if in_block_comment:
                        if "*/" in line:
                            in_block_comment = False
                            line = line.split("*/", 1)[1]
                        else:
                            continue

                    if "/*" in line and "*/" not in line:
                        in_block_comment = True
                        line = line.split("/*", 1)[0]

                    line = strip_comment (strip_block_comments (line))

                    for _, literal in string_literals(line):
                        for char in literal:
                            if ord(char) > 127:
                                offenders.append((path, number, ord(char), False))

                        for code in escaped_non_ascii(literal):
                            offenders.append((path, number, code, True))

    return offenders


def main() -> int:
    root = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
        os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "src")

    offenders = scan(root)

    if not offenders:
        print(f"ui-ascii: OK ({root})")
        return 0

    current = None

    for path, number, code, escaped in offenders:
        key = (path, number)

        if key != current:
            current = key
            print(f"{os.path.relpath(path, root)}:{number}:")

        where = " (escape: ASCII in the file, not on screen)" if escaped else ""
        print(f"    U+{code:04X} {chr(code)!r}{where}")

    print(f"\nui-ascii: {len(offenders)} non-ASCII character(s) in UI strings; "
          f"use ASCII (e.g. '...' instead of U+2026).")
    return 1


if __name__ == "__main__":
    sys.exit(main())
