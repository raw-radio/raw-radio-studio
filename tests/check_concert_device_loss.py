#!/usr/bin/env python3
"""CTest helper: device loss auto-stops and finalizes the take (R2-A2, FR-CAP-20/21).

Runs the real recording path with a simulated unplug:

    raw-radio-studio --record-session <tmp> --roles r01,r02 --seconds 6 \
                     --simulate-device-loss-after 2

`--simulate-device-loss-after` closes the audio device mid-take (what an unplug or
a driver drop looks like). The session must:

  * stop the take immediately and finalize it (`finalized: true`, no auto-resume),
  * be `degraded` with `degradedReason: "device-lost"`,
  * journal a `device.lost` event as the LAST warning (no restart after it),
  * keep every channel file complete, equal-length and self-consistent
    (size == dataOffset + bytes, header frames == `frames`, sha256 present),
  * leave no `.take/` staging directory behind,
  * flush the journal at least every 2 s while recording (FR-CAP-9/12) — checked
    from the event timestamps.

Skips (exit 0) with no usable input device, with a device that exposes fewer
input channels than the two-channel take needs (a built-in laptop microphone
exposes 1 — see `concert_check_helpers.classify_failure`), with zero captured
frames, or when the loss could not be injected.

Exit code 0 = passed or skipped; 1 = a check failed; 2 = usage error. With
`--expect-skip` (the CMake `*_skip` cases with a stub binary) only a REAL skip
exits 0 — a pass or a failure exits 3.
"""

import json
import os
import subprocess
import sys
import tempfile
import wave

from concert_check_helpers import (EXIT_SKIPPED, EXIT_USAGE, FAIL,
                                   classify_failure, finish)

MAX_JOURNAL_GAP_SECONDS = 2.5


def parse_json_report(stdout: str):
    start = stdout.find("{")

    if start < 0:
        return None

    try:
        return json.loads(stdout[start:])
    except json.JSONDecodeError:
        return None


def parse_rfc3339(text: str):
    from datetime import datetime

    return datetime.fromisoformat(text.replace("Z", "+00:00"))


def main() -> int:
    args = [arg for arg in sys.argv[1:] if arg != "--expect-skip"]

    if len(args) != 1:
        print("usage: check_concert_device_loss.py <raw-radio-studio binary> [--expect-skip]",
              file=sys.stderr)
        return EXIT_USAGE

    binary = args[0]

    def skipped(reason: str) -> int:
        print(f"SKIP: {reason}")
        return EXIT_SKIPPED

    if not (os.path.isfile(binary) and os.access(binary, os.X_OK)):
        return skipped(f"application binary not built ({binary})")

    with tempfile.TemporaryDirectory(prefix="rrs-device-loss-") as tmp:
        run = subprocess.run(
            [binary, "--record-session", tmp, "--concert", "Loss", "--roles", "r01,r02",
             "--seconds", "6", "--simulate-device-loss-after", "2"],
            capture_output=True,
            text=True,
            timeout=240,
        )

        combined = (run.stdout or "") + (run.stderr or "")

        if run.returncode != 0:
            verdict, reason = classify_failure(combined)

            if verdict != FAIL:
                return skipped(reason)

            print(f"record-session failed ({run.returncode}):", file=sys.stderr)
            print(combined, file=sys.stderr)
            return 1

        report = parse_json_report(run.stdout)

        if report is None:
            print("no JSON report from --record-session:", file=sys.stderr)
            print(combined, file=sys.stderr)
            return 1

        if int(report.get("frames") or 0) == 0:
            return skipped("the input device delivered no audio frames")

        if "simulating a device loss" not in combined:
            return skipped("the device loss could not be injected")

        root = report.get("root") or ""
        record_path = os.path.join(root, "record.json")

        if not os.path.isfile(record_path):
            print(f"missing {record_path}", file=sys.stderr)
            return 1

        with open(record_path, encoding="utf-8") as handle:
            record = json.load(handle)

        if record.get("status") != "degraded":
            print(f"expected status degraded, got {record.get('status')!r}", file=sys.stderr)
            return 1

        reason = (record.get("summary") or {}).get("degradedReason")

        if reason != "device-lost":
            print(f"expected degradedReason device-lost, got {reason!r}", file=sys.stderr)
            return 1

        if not report.get("finalized"):
            print("the session was not finalized after the device loss", file=sys.stderr)
            return 1

        journal_path = os.path.join(root, "journal.jsonl")
        journal = []

        if os.path.isfile(journal_path):
            with open(journal_path, encoding="utf-8") as handle:
                for line in handle:
                    line = line.strip()

                    if line:
                        journal.append(json.loads(line))

        warnings = [e for e in journal if e.get("kind") == "warning"]
        codes = [e.get("code") for e in warnings]

        if "device.lost" not in codes:
            print(f"no device.lost journal event (codes: {codes})", file=sys.stderr)
            return 1

        # No auto-resume: nothing but the loss may follow it.
        if codes[-1] != "device.lost":
            print(f"events after device.lost: {codes}", file=sys.stderr)
            return 1

        # Flush cadence: consecutive journal events must be <= 2 s apart (+ grace).
        stamps = [parse_rfc3339(e["at"]) for e in journal if "at" in e]

        if len(stamps) >= 2:
            worst = max((b - a).total_seconds() for a, b in zip(stamps, stamps[1:]))

            if worst > MAX_JOURNAL_GAP_SECONDS:
                print(f"journal gap {worst:.2f}s exceeds {MAX_JOURNAL_GAP_SECONDS}s",
                      file=sys.stderr)
                return 1

        files = record.get("files") or []

        if len(files) != 2:
            print(f"expected 2 channel files, got {len(files)}", file=sys.stderr)
            return 1

        channel_frames = []

        for entry in files:
            path = os.path.join(root, entry["path"])

            if not os.path.isfile(path):
                print(f"missing take file: {path}", file=sys.stderr)
                return 1

            size = os.path.getsize(path)
            expected = int(entry["dataOffset"]) + int(entry["bytes"])

            if not (expected <= size <= expected + 1):
                print(f"{path}: size {size}, expected {expected} (+<=1 pad)", file=sys.stderr)
                return 1

            with wave.open(path, "rb") as handle:
                if handle.getnchannels() != 1 or handle.getframerate() != 48000 \
                        or handle.getsampwidth() != 3:
                    print(f"{path}: not mono 24-bit/48 kHz", file=sys.stderr)
                    return 1

                if handle.getnframes() != int(entry["frames"]):
                    print(f"{path}: header frames {handle.getnframes()} != {entry['frames']}",
                          file=sys.stderr)
                    return 1

                channel_frames.append(int(entry["frames"]))

            if len(entry.get("sha256", "")) != 64:
                print(f"{path}: missing sha256", file=sys.stderr)
                return 1

        if len(set(channel_frames)) != 1:
            print(f"channel lengths differ: {channel_frames}", file=sys.stderr)
            return 1

        if os.path.isdir(os.path.join(root, "audiofiles", ".take")):
            print("audiofiles/.take/ was left behind", file=sys.stderr)
            return 1

        print(f"concert device loss: OK (frames={channel_frames[0]}, "
              f"events={len(journal)}, loss=journal)")
        return 0


if __name__ == "__main__":
    # `--expect-skip` (the CMake `*_skip` cases, driven by a stub binary) asserts a
    # REAL skip: a pass or a failure exits 3 instead of staying green.
    sys.exit(finish(main(), "--expect-skip" in sys.argv[1:],
                    "check_concert_device_loss.py"))
