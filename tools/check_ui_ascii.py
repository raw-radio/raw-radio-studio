#!/usr/bin/env python3
"""UI string guards (P0.5).

1) ASCII guard (default): scans `.cpp/.h` under `src/` and reports non-ASCII
   characters INSIDE string literals (double quotes), ignoring comments and
   character literals. The ONE allowlisted file is `ui/UiTranslationsRu.cpp`
   (relative to the scanned root): there raw UTF-8 Cyrillic U+0400-U+04FF is
   allowed (plus ASCII), while typographic punctuation, emoji and any other
   non-ASCII code point are rejected. Non-ASCII `\\uXXXX`-style escapes are
   rejected everywhere (ASCII in the file, non-ASCII on screen).

2) `--i18n` scan (same CTest, no new add_test): verifies the compile-time
   catalog (`UiText.h` key list + EN/RU tables) and forbids hard-coded
   "word" literals in UI calls (`setText`, `setTooltip`, `setButtonText`,
   `showStatus`, `addItem`, `AlertWindow`, `NativeMessageBox`, `drawText`,
   model `return "..."`) outside a narrow technical allowlist (settings keys,
   JSON/placeholder names, icon names, technical tokens, units, extensions).

Usage: check_ui_ascii.py [--i18n] [root]   (default root: ../src)
Exit code 0 = clean, 1 = offenders.
"""

import os
import re
import sys

ESCAPE_NON_ASCII = re.compile (r'\\u([0-9a-fA-F]{4})'
                               r'|\\u\{([0-9a-fA-F]{1,6})\}'
                               r'|\\x([0-9a-fA-F]{2})')

ALLOWED_CYRILLIC_RELPATH = os.path.join ("ui", "UiTranslationsRu.cpp")
PLACEHOLDER_RE = re.compile (r'\{([A-Za-z0-9_]+)\}')
CASE_RE = re.compile (r'case\s+TextKey::(\w+)\s*:\s*return\s+("(?:[^"\\]|\\.)*")\s*;')
KEY_MACRO_RE = re.compile (r'^\s*X\((\w+)\)\s*\\?\s*$')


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
            end = line.find ("*/", i + 2)

            if end < 0:
                return out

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

            i += 1

        i += 1


def code_only (line: str) -> str:
    """Line with string-literal contents blanked (for parenthesis balance)."""
    result = ""
    in_string = False
    escaped = False

    for ch in line:
        if in_string:
            if escaped:
                escaped = False
            elif ch == "\\":
                escaped = True
            elif ch == '"':
                in_string = False
                result += '"'
        elif ch == '"':
            in_string = True
            result += '"'
        else:
            result += ch

    return result


def escaped_non_ascii(literal: str):
    for match in ESCAPE_NON_ASCII.finditer (literal):
        hex_digits = match.group (1) or match.group (2) or match.group (3)
        code = int (hex_digits, 16)
        if code > 0x7F:
            yield code


def is_allowed_cyrillic (code: int) -> bool:
    return 0x0400 <= code <= 0x04FF


def scan(root: str):
    offenders = []

    for directory, _, files in os.walk(root):
        for name in sorted(files):
            if not name.endswith((".cpp", ".h")):
                continue

            path = os.path.join(directory, name)
            rel = os.path.relpath(path, root)
            allowed = rel == ALLOWED_CYRILLIC_RELPATH or (
                os.path.basename (os.path.normpath (root)) == "ui"
                and rel == os.path.basename (ALLOWED_CYRILLIC_RELPATH))

            try:
                with open(path, "rb") as handle:
                    data = handle.read()
                text = data.decode ("utf-8")
            except UnicodeDecodeError as error:
                offenders.append((path, 1, 0, f"invalid UTF-8: {error}"))
                continue

            if allowed:
                # Whole-file rule for the single RU table: ASCII (printable,
                # newline/tab/CR) + Cyrillic U+0400-U+04FF only.
                for number, line in enumerate(text.splitlines(), start=1):
                    for ch in line:
                        code = ord (ch)
                        if code > 0x7F and not is_allowed_cyrillic (code):
                            offenders.append((path, number, code, "non-Cyrillic outside ASCII"))
                # Escapes must not hide non-ASCII either.
                in_block = False
                for number, raw in enumerate(text.splitlines(), start=1):
                    line = raw
                    if in_block:
                        if "*/" in line:
                            in_block = False
                            line = line.split ("*/", 1)[1]
                        else:
                            continue
                    if "/*" in line and "*/" not in line:
                        in_block = True
                        line = line.split ("/*", 1)[0]
                    line = strip_comment (strip_block_comments (line))
                    for _, literal in string_literals (line):
                        for code in escaped_non_ascii (literal):
                            offenders.append((path, number, code, "escape"))
                continue

            in_block = False

            for number, raw in enumerate(text.splitlines(), start=1):
                line = raw

                if in_block:
                    if "*/" in line:
                        in_block = False
                        line = line.split ("*/", 1)[1]
                    else:
                        continue

                if "/*" in line and "*/" not in line:
                    in_block = True
                    line = line.split ("/*", 1)[0]

                line = strip_comment (strip_block_comments (line))

                for _, literal in string_literals (line):
                    for char in literal:
                        if ord (char) > 127:
                            offenders.append((path, number, ord (char), "non-ASCII"))

                    for code in escaped_non_ascii (literal):
                        offenders.append((path, number, code, "escape"))

    return offenders


#=============================================================================
# --i18n scan
#=============================================================================
UI_CALL_RE = re.compile (
    r'\b(setText|setTooltip|setButtonText|showStatus|showStickyStatus|showWarning'
    r'|report|addItem|addItemList|addSectionHeader|addSubMenu|AlertWindow'
    r'|showOkCancelBox|showMessageBoxAsync|NativeMessageBox|withTitle'
    r'|withMessage|withButton|setTextToShowWhenEmpty|setValueSuffix|setValue'
    r'|addTextEditor|addComboBox|drawText|drawFittedText)\s*\(')

KEY_MACRO_DEFINE_RE = re.compile (
    r'^\s*#define\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(\s*X\s*\)\s*\\?\s*$')
KEY_MACRO_REF_RE = re.compile (
    r'^\s*([A-Za-z_][A-Za-z0-9_]*)\s*\(\s*X\s*\)\s*\\?\s*$')


def collect_key_macros (header_text: str, errors: list) -> dict:
    """Collects `#define NAME(X) ...` key lists under UiText.h.

    Entries are `("key", name)` for `X(name)` rows or `("ref", macro)` for a
    nested key-list macro such as `RRS_ENGINE_TEXT_KEYS(X)`."""
    macros = {}
    current = None

    for line in header_text.splitlines():
        if current is None:
            match = KEY_MACRO_DEFINE_RE.match (line)
            if match and match.group (1).endswith ("_KEYS"):
                current = match.group (1)
                if current in macros:
                    errors.append ("UiText.h: duplicate key macro " + current)
                    current = None
                else:
                    macros[current] = []
            continue

        match = KEY_MACRO_RE.match (line)
        if match:
            macros[current].append (("key", match.group (1)))
        else:
            ref = KEY_MACRO_REF_RE.match (line)
            if ref:
                macros[current].append (("ref", ref.group (1)))
            elif line.strip():
                errors.append ("UiText.h: unexpected line in " + current + ": " + line.strip())
                current = None
                continue
            else:
                current = None
                continue

        if not line.rstrip().endswith ("\\"):
            current = None

    return macros


def expand_key_macro (macros: dict, name: str, errors: list, stack=None) -> list:
    stack = [] if stack is None else stack

    if name in stack:
        errors.append ("UiText.h: recursive key macro " + name)
        return []

    if name not in macros:
        errors.append ("UiText.h: missing key macro " + name)
        return []

    keys = []

    for kind, value in macros[name]:
        if kind == "key":
            keys.append (value)
        else:
            keys.extend (expand_key_macro (macros, value, errors, stack + [name]))

    return keys

# Technical literal allowlist (exact strings / patterns). Lowercase identifiers
# below cover settings keys (`ui.fxWindowWidth`), JSON/placeholder names,
# Phosphor icon names and file extensions (`wav`).
EXACT_TECH_ALLOWED = {
    "IN", "IN -", "IN ", "IN / TRK", "FX", "FX - TRK ", "TRK ", "VST", "VST3",
    "AU", "LV2", "MIDI", "REC", "LIM", "GR", "M", "S", "N", "A", "L", "R",
    "P", "F", "Cmd+Z", "Ctrl+Z", "INF:1", "-inf dB", " dB", " Hz", " ms",
    " GB", " MB", "<1 MB", " dBFS", " st", " samples", "?", "  audiofiles/",
    "region", "  |  IN ", "  |  TRK ", "  |  concert",
    "raw-radio-studio", "settings", "Application Support",
    "Untitled Session.tracktionedit", "*.wav", "*.tracktionedit", "wav",
    "tracktionedit", "autosave", "language", "maximum",
    ".wav", "_svg", "-inf",
}
TECH_PATTERNS = [
    re.compile (r'^[a-z][A-Za-z0-9_.-]*$'),          # identifiers/keys/icons
    re.compile (r'^[A-Z][A-Z0-9_]*$'),               # technical tokens
    re.compile (r'^[ -]*(?:dB|dBFS|Hz|kHz|ms|GB|MB|st|s|px)$'),
    re.compile (r'%[-+0-9.#]*[a-zA-Z]'),             # printf formats (if contains %)
    re.compile (r'^[A-Za-z0-9 _.*-]+\.(?:wav|tracktionedit)$'),
    re.compile (r'^[^A-Za-zА-Яа-я]*$'),              # punctuation/digits only
]

LETTER_RE = re.compile (r'[A-Za-zА-Яа-яЁё]')


def is_technical_literal (raw: str) -> bool:
    text = raw[1:-1] if len (raw) >= 2 and raw[0] == '"' and raw[-1] == '"' else raw
    text = (text.replace (r'\n', '\n').replace (r'\t', '\t')
                .replace (r'\r', '\r').replace (r'\"', '"')
                .replace (r'\\', '\\'))

    if not LETTER_RE.search (text):
        return True

    if text in EXACT_TECH_ALLOWED:
        return True

    for pattern in TECH_PATTERNS:
        if pattern.search (text):
            # printf formats: require a '%' when letters appear with punctuation
            if pattern.pattern.startswith ('%'):
                return '%' in text
            return True

    return False


def unescape_literal_body (literal: str) -> str:
    body = literal[1:-1] if len (literal) >= 2 else literal
    return body.replace (r'\"', '"').replace (r'\\', '\\')


def scan_catalog (root: str):
    errors = []
    header = os.path.join (root, "ui", "UiText.h")
    en_file = os.path.join (root, "ui", "UiText.cpp")
    ru_file = os.path.join (root, "ui", "UiTranslationsRu.cpp")

    try:
        header_text = open (header, encoding="utf-8").read()
    except OSError as error:
        return ["cannot read " + header + ": " + str (error)]

    # Macro list keys (`RRS_UI_TEXT_KEYS`, including nested engine sublists).
    macro_errors = []
    macros = collect_key_macros (header_text, macro_errors)
    errors.extend (macro_errors)
    keys = expand_key_macro (macros, "RRS_UI_TEXT_KEYS", errors) \
        if "RRS_UI_TEXT_KEYS" in macros else []

    if not keys:
        errors.append ("UiText.h: RRS_UI_TEXT_KEYS key list is empty or missing")
        return errors

    seen_keys = set()
    for key in keys:
        if key in seen_keys:
            errors.append ("UiText.h: duplicate key " + key)
        seen_keys.add (key)

    def read_table (path: str, label: str):
        try:
            text = open (path, encoding="utf-8").read()
        except OSError as error:
            errors.append ("cannot read " + path + ": " + str (error))
            return {}

        table = {}
        for match in CASE_RE.finditer (text):
            name, raw = match.group (1), match.group (2)
            if name in table:
                errors.append (label + ": duplicate entry " + name)
            table[name] = raw
            if raw == "":
                errors.append (label + ": empty string for " + name)
        return table

    en_table = read_table (en_file, "EN table")
    ru_table = read_table (ru_file, "RU table")

    for key in keys:
        for label, table in (("EN", en_table), ("RU", ru_table)):
            if key not in table:
                errors.append (label + " table: missing key " + key)
        if key in en_table and key in ru_table:
            en = unescape_literal_body (en_table[key])
            ru = unescape_literal_body (ru_table[key])
            if not en.strip() or not en:
                errors.append ("EN table: empty text for " + key)
            if not ru.strip() or not ru:
                errors.append ("RU table: empty text for " + key)
            en_ph = sorted (PLACEHOLDER_RE.findall (en))
            ru_ph = sorted (PLACEHOLDER_RE.findall (ru))
            if en_ph != ru_ph:
                errors.append (f"placeholder mismatch for {key}: EN={en_ph} RU={ru_ph}")
            for ch in en:
                if ord (ch) > 0x7F:
                    errors.append (f"EN table: non-ASCII in {key}")
                    break
            for ch in ru:
                code = ord (ch)
                if code > 0x7F and not is_allowed_cyrillic (code):
                    errors.append (f"RU table: disallowed char U+{code:04X} in {key}")
                    break

    for key in en_table:
        if key not in seen_keys:
            errors.append ("EN table has a key not in RRS_UI_TEXT_KEYS: " + key)
    for key in ru_table:
        if key not in seen_keys:
            errors.append ("RU table has a key not in RRS_UI_TEXT_KEYS: " + key)

    return errors


def scan_hardcoded_ui_literals (root: str):
    offenders = []
    ui_root = os.path.join (root, "ui")

    for directory, _, files in os.walk(ui_root):
        for name in sorted(files):
            if not name.endswith((".cpp", ".h")):
                continue
            if name in ("UiText.cpp", "UiTranslationsRu.cpp", "UiText.h"):
                continue

            path = os.path.join(directory, name)
            in_block = False
            pending = False

            try:
                lines = open (path, encoding="utf-8").read().splitlines()
            except OSError:
                continue

            for number, raw in enumerate(lines, start=1):
                line = raw

                if in_block:
                    if "*/" in line:
                        in_block = False
                        line = line.split ("*/", 1)[1]
                    else:
                        continue

                if "/*" in line and "*/" not in line:
                    in_block = True
                    line = line.split ("/*", 1)[0]

                line = strip_comment (strip_block_comments (line))
                stripped = line.strip()

                if not stripped:
                    continue

                is_call = UI_CALL_RE.search (line) is not None
                is_return = re.match (r'^return\b', stripped) is not None
                # Continuation lines of a multi-line UI call: treat lines with a
                # string literal while inside an open call conservatively only if
                # the statement continues (previous line had an unclosed call).
                if not is_call and not is_return and not pending:
                    continue

                for _, literal in string_literals (line):
                    if not is_technical_literal (literal):
                        offenders.append ((path, number,
                                           unescape_literal_body (literal)))

                # Track an open parenthesised call for the next line.
                code = code_only (line)
                bracket_balance = code.count ("(") - code.count (")")
                if is_call:
                    pending = bracket_balance > 0
                elif pending:
                    pending = bracket_balance > 0
                else:
                    pending = False

    return offenders


def scan_i18n (root: str):
    errors = []
    for error in scan_catalog (root):
        errors.append (("catalog", 0, error))
    for path, number, literal in scan_hardcoded_ui_literals (root):
        errors.append ((path, number, "hard-coded UI literal: " + repr (literal)))
    return errors


def main() -> int:
    args = [a for a in sys.argv[1:] if a != "--i18n"]
    want_i18n = "--i18n" in sys.argv[1:]
    root = args[0] if args else os.path.join (
        os.path.dirname (os.path.dirname (os.path.abspath (__file__))), "src")

    offenders = scan (root)
    failed = False

    if offenders:
        failed = True
        print (f"ui-ascii: {len(offenders)} offender(s) under {root}:")
        for path, number, code, reason in offenders:
            rel = os.path.relpath (path, root)
            print (f"  {rel}:{number}: U+{code:04X} ({reason})")
    else:
        print (f"ui-ascii: OK ({root})")

    if want_i18n:
        i18n_errors = scan_i18n (root)
        if i18n_errors:
            failed = True
            print (f"ui-i18n: {len(i18n_errors)} offender(s):")
            for where, number, message in i18n_errors:
                if where == "catalog":
                    print (f"  catalog: {message}")
                else:
                    print (f"  {os.path.relpath (where, root)}:{number}: {message}")
        else:
            print (f"ui-i18n: OK ({root})")

    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
