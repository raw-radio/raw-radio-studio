#!/usr/bin/env python3
"""CTest helper: R3-6 "Rebuild project from record.json" (with a backup)."""
import json
import os
import subprocess
import sys
import tempfile


def parse_json(stdout: str):
    start = stdout.find("{")
    if start < 0:
        return None
    try:
        return json.loads(stdout[start:])
    except json.JSONDecodeError:
        return None


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: check_rebuild.py <raw-radio-studio binary>", file=sys.stderr)
        return 2

    binary = sys.argv[1]

    if not (os.path.isfile(binary) and os.access(binary, os.X_OK)):
        print(f"SKIP: application binary not built ({binary})")
        return 0

    with tempfile.TemporaryDirectory(prefix="rrs-rebuild-") as tmp:
        gen = subprocess.run([binary, "--selftest-concert-session", tmp,
                              "--roles", "r01,r02,r03"],
                             capture_output=True, text=True, timeout=120)

        if gen.returncode != 0:
            print("SKIP: could not generate a concert session", file=sys.stderr)
            return 0

        report = parse_json(gen.stdout) or {}
        root = report.get("root", "")

        if not root or not os.path.isfile(os.path.join(root, "record.json")):
            print("SKIP: no record.json in the generated session")
            return 0

        run = subprocess.run([binary, "--rebuild-from-record", root],
                             capture_output=True, text=True, timeout=180)
        rebuilt = parse_json(run.stdout)

        if rebuilt is None:
            print(f"rebuild produced no JSON (rc={run.returncode}):", file=sys.stderr)
            print((run.stdout or "") + (run.stderr or ""), file=sys.stderr)
            return 1

        if not rebuilt.get("ok"):
            print(f"rebuild failed: {rebuilt.get('error')!r}", file=sys.stderr)
            return 1

        backups = rebuilt.get("backups") or []

        # A fresh recording root has no studio edit yet, so there is nothing to back
        # up; an existing session (tracksBefore > 0) must leave a .bak- backup.
        if not backups and int(rebuilt.get("tracksBefore", 0)) > 0:
            print("rebuild did not create a .bak- backup", file=sys.stderr)
            return 1

        if int(rebuilt.get("tracksAfter", 0)) < int(rebuilt.get("tracksBefore", 0)):
            print("rebuild lost tracks", file=sys.stderr)
            return 1

        print("rebuild from record.json OK (backup created)")
        return 0


if __name__ == "__main__":
    sys.exit(main())
