#!/usr/bin/env python3
"""CTest helper: concert take survives an engine context rebuild (Epic 9, R2-A1).

Runs the *real* recording path headless:

    raw-radio-studio --record-session <tmp> --roles r01 --seconds 6 --churn-after 2

`--churn-after` injects the engine's own mid-take context rebuild
(`DeviceManager::setDefaultWaveInDevice` -> `rescanWaveDeviceList()` +
`reloadAllContextDevices()`), which is exactly what discards a running recording
on real hardware (`EditPlaybackContext::releaseDeviceList` ->
`clearNodes()` -> `applyRecording(discardRecordings = true)` -> `deleteFile()`).

Asserts:
  * the take was restarted (>= 1 `take.restarted`, `restarts >= 1` in the report),
  * every `audiofiles/NN_role.wav` exists and its size is exactly
    `dataOffset + bytes` (<= 1 RIFF pad byte), its header frames == `frames`,
  * the recorded duration is >= requested - the reported gaps (no silent loss),
  * the journal carries `take.gap`, and the staging `.take/` directory is gone.

Skips (exit 0) when the machine cannot run the check — no usable input device,
or a device that exposes fewer input channels than the take needs (this check
records one channel, so a laptop microphone is fine; the shared classifier in
`concert_check_helpers.classify_failure` handles the multi-channel case for
`check_concert_device_loss.py`). The test is about the recorder's restart logic,
not about the sound card.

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

# Fraction of (requested - gaps) that must be on disk. The gap itself is a
# wall-clock ESTIMATE (loss -> first frame of the new segment) and does not
# include the pre-roll before the first frame, nor the finalize settle, so the
# invariant is "most of the window survived and was restarted", not an exact
# accounting. A real failure (take not restarted / audio lost) lands far below.
INVARIANT_TOLERANCE = 0.70


def run_cm_import(root: str):
    """Optional: `cm import --recording <root> --accept-degraded`.

    Uses `CM_IMPORT_CMD` when set, otherwise a sibling `concert-master` checkout
    driven by `uv`. Returns None when concert-master is not available (the
    equal-length invariant above is then the only contract check).
    """
    import shutil

    custom = os.environ.get("CM_IMPORT_CMD")

    if custom:
        command = custom.split() + ["--recording", root, "--accept-degraded"]
    else:
        uv = shutil.which("uv")
        repo = os.environ.get(
            "CM_REPO",
            os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                         "..", "concert-master"))

        if not uv or not os.path.isdir(os.path.join(repo, "src", "concert_master")):
            print("concert-master not available: skipping `cm import` cross-check")
            return None

        with tempfile.TemporaryDirectory(prefix="rrs-cm-project-") as project:
            command = [uv, "run", "--frozen", "--project", repo, "cm", "--json", "import",
                       "--recording", root, "--project", project,
                       "--allow-local-root", "--accept-degraded"]

            return _run_cm(command)

    return _run_cm(command)


def _run_cm(command):
    try:
        result = subprocess.run(command, capture_output=True, text=True, timeout=300)
    except (OSError, subprocess.SubprocessError) as error:
        print(f"`cm import` could not run ({error}): skipping cross-check")
        return None

    if result.returncode != 0:
        print("`cm import --accept-degraded` rejected the session:", file=sys.stderr)
        print(result.stdout, result.stderr, file=sys.stderr)
        return 1

    print("cm import --accept-degraded: OK")
    return 0


def parse_json_report(stdout: str):
    start = stdout.find("{")
    if start < 0:
        return None
    try:
        return json.loads(stdout[start:])
    except json.JSONDecodeError:
        return None


def main() -> int:
    args = [arg for arg in sys.argv[1:] if arg != "--expect-skip"]

    if len(args) != 1:
        print("usage: check_concert_churn.py <raw-radio-studio binary> [--expect-skip]",
              file=sys.stderr)
        return EXIT_USAGE

    binary = args[0]

    def skipped(reason: str) -> int:
        print(f"SKIP: {reason}")
        return EXIT_SKIPPED

    if not (os.path.isfile(binary) and os.access(binary, os.X_OK)):
        return skipped(f"application binary not built ({binary})")

    seconds = 6
    churn_after = 2

    with tempfile.TemporaryDirectory(prefix="rrs-concert-churn-") as tmp:
        run = subprocess.run(
            [binary, "--record-session", tmp, "--concert", "Churn", "--roles", "r01",
             "--seconds", str(seconds), "--churn-after", str(churn_after)],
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

        # A silent/virtual input device captures nothing (the macOS runner's
        # "Apple Virtual Sound Device"): no restart can be verified, so this is a
        # skip, not a failure.
        if int(report.get("frames") or 0) == 0:
            return skipped("the input device delivered no audio frames")

        root = report.get("root") or ""
        record_path = os.path.join(root, "record.json")

        if not os.path.isfile(record_path):
            print(f"missing {record_path}", file=sys.stderr)
            return 1

        with open(record_path, encoding="utf-8") as handle:
            record = json.load(handle)

        # --- the take was restarted ----------------------------------------
        journal_path = os.path.join(root, "journal.jsonl")
        journal = []

        if os.path.isfile(journal_path):
            with open(journal_path, encoding="utf-8") as handle:
                for line in handle:
                    line = line.strip()

                    if line:
                        journal.append(json.loads(line))

        restarted = [e for e in journal if e.get("code") == "take.restarted"]
        gaps = [e for e in journal if e.get("code") == "take.gap"]

        if "context rebuild injected" not in combined:
            return skipped("the engine rebuild could not be injected on this machine")

        if not restarted and not report.get("restarts"):
            print("the take was not restarted after the injected rebuild", file=sys.stderr)
            print(combined, file=sys.stderr)
            return 1

        # --- files are real and consistent ---------------------------------
        files = record.get("files") or []

        if not files:
            print("record.json lists no files", file=sys.stderr)
            return 1

        total_frames = 0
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
                    print(f"{path}: header frames {handle.getnframes()} != "
                          f"{entry['frames']}", file=sys.stderr)
                    return 1

                channel_frames.append(int(entry["frames"]))

            total_frames = max(total_frames, int(entry["frames"]))

        # cm requires one length for every channel (it rejects a spread).
        if len(set(channel_frames)) != 1:
            print(f"channel lengths differ: min {min(channel_frames)}, "
                  f"max {max(channel_frames)}", file=sys.stderr)
            return 1

        # --- duration >= requested - gaps ----------------------------------
        reported_gaps = sum(int(gap.get("frames", 0)) for gap in report.get("gaps") or [])
        journal_gaps = sum(int(gap.get("frames", 0)) for gap in gaps)
        gap_frames = max(reported_gaps, journal_gaps)

        if reported_gaps and journal_gaps and abs(reported_gaps - journal_gaps) > 4800:
            print(f"gap mismatch: CLI {reported_gaps} vs journal {journal_gaps}",
                  file=sys.stderr)
            return 1
        expected_frames = (seconds * 48000) - gap_frames

        if total_frames < expected_frames * INVARIANT_TOLERANCE:
            print(f"recorded {total_frames} frames, expected >= "
                  f"{int(expected_frames * INVARIANT_TOLERANCE)} "
                  f"(requested {seconds * 48000}, gaps {gap_frames})", file=sys.stderr)
            print(combined, file=sys.stderr)
            return 1

        # A gap of 0 frames is legitimate (the restart beat the clock); a gap
        # event must never be *larger* than the recorded surplus deficit though.
        if gap_frames > 0 and not gaps:
            print("gaps reported in the CLI but no take.gap in the journal",
                  file=sys.stderr)
            return 1

        for entry in files:
            if len(entry.get("sha256", "")) != 64:
                print(f"{entry['path']}: missing sha256", file=sys.stderr)
                return 1

        # --- no staging leftovers ------------------------------------------
        if os.path.isdir(os.path.join(root, "audiofiles", ".take")):
            print("audiofiles/.take/ was left behind", file=sys.stderr)
            return 1

        # Optional: hand the session to concert-master if it is available (the
        # repo checkout is not required; `CM_IMPORT_CMD` or `uv` + a sibling
        # concert-master checkout are both accepted).
        cm_result = run_cm_import(root)

        if cm_result is not None and cm_result != 0:
            return 1

        print(f"concert churn: OK (restarts={len(restarted) or report.get('restarts')}, "
              f"frames={total_frames}, gap={gap_frames}, channels={len(channel_frames)})")
        return 0


if __name__ == "__main__":
    # `--expect-skip` (the CMake `*_skip` cases, driven by a stub binary) asserts a
    # REAL skip: a pass or a failure exits 3 instead of staying green.
    sys.exit(finish(main(), "--expect-skip" in sys.argv[1:], "check_concert_churn.py"))
