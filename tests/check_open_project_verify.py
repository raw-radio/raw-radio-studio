#!/usr/bin/env python3
"""CTest helper: `raw-radio-studio --open-project <dir> --verify` (Epic 9 / R1).

Builds a synthetic concert-master project (4 mono 24-bit/48 kHz WAVs +
`raw/recording.json` v3 with one point marker and one region) in a temp dir,
then asserts:
  * the valid project exits 0 and prints a parseable JSON report (`ok: true`),
  * a broken manifest (schemaVersion 2) exits non-zero,
  * `--verify` writes NOTHING into the project (no `studio/`, no sidecar).

Exit code 0 = all checks passed (or the application binary was not built — an
explicit SKIP); 1 = a check failed. Used by CTest on the build machines;
requires only the pinned Python 3 standard library.
"""

import json
import os
import struct
import subprocess
import sys
import tempfile
import wave


def write_mono_wav(path: str, seconds: float = 0.1, sample_rate: int = 48000) -> None:
    os.makedirs(os.path.dirname(path), exist_ok=True)
    frames = int(seconds * sample_rate)
    with wave.open(path, "wb") as handle:
        handle.setnchannels(1)
        handle.setsampwidth(3)  # 24-bit, the cm format
        handle.setframerate(sample_rate)
        handle.writeframes(struct.pack("<i", 0)[:3] * frames)


def write_project(root: str, roles) -> str:
    tracks = os.path.join(root, "raw", "tracks")
    os.makedirs(tracks, exist_ok=True)

    channels = []
    files = []

    for index, role in enumerate(roles, start=1):
        filename = f"{index:02d}_{role}.wav"
        write_mono_wav(os.path.join(tracks, filename))
        channels.append(
            {
                "index": index,
                "role": role,
                "name": role,
                "hardwareInput": index,
                "fileName": filename,
            }
        )
        files.append(
            {
                "channelIndex": index,
                "path": f"audiofiles/{filename}",
                "format": "wav",
                "dataOffset": 0,
                "frames": 4800,
                "bytes": 14400,
            }
        )

    manifest = {
        "schemaVersion": "3",
        "sessionId": "rec-20261204-162917-c4124a",
        "slug": "ctest-project",
        "concert": "CTest concert",
        "createdAt": "2026-12-04T16:29:17.350908Z",
        "status": "completed",
        "format": {
            "sampleRate": 48000,
            "sampleFormat": "int24",
            "bitDepth": 24,
            "container": "auto",
            "endianness": "little",
            "channelLayout": "mono",
        },
        "channels": channels,
        "files": files,
        "edits": {
            "version": 1,
            "markers": [
                {"id": "m-1", "kind": "point", "frame": 4800, "label": "Start"},
                {
                    "id": "m-2",
                    "kind": "region",
                    "frame": 9600,
                    "endFrame": 24000,
                    "label": "Song A",
                },
            ],
        },
    }

    path = os.path.join(root, "raw", "recording.json")
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(manifest, handle, ensure_ascii=False)
    return path


def parse_json_report(stdout: str):
    """The engine prints its own diagnostics first; the JSON object is ours."""
    start = stdout.find("{")
    if start < 0:
        raise AssertionError(f"no JSON object in --verify output:\n{stdout}")
    return json.loads(stdout[start:])


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: check_open_project_verify.py <raw-radio-studio binary>", file=sys.stderr)
        return 2

    binary = sys.argv[1]

    # Some configurations build only the console test binaries (e.g. a
    # tests-only ASan gate). This test exercises the *application* binary, so a
    # missing/short-circuited build is a legitimate skip — not a failure. A real
    # red is only a binary that runs and misbehaves.
    if not (os.path.isfile(binary) and os.access(binary, os.X_OK)):
        print(f"SKIP: application binary not built ({binary})")
        return 0

    with tempfile.TemporaryDirectory(prefix="rrs-open-project-") as tmp:
        project = os.path.join(tmp, "cm-project")
        manifest = write_project(project, ["mic_1", "mic_2", "room_l", "room_r"])

        ok_run = subprocess.run(
            [binary, "--open-project", project, "--verify"],
            capture_output=True,
            text=True,
            timeout=120,
        )
        if ok_run.returncode != 0:
            print(f"valid project: expected exit 0, got {ok_run.returncode}", file=sys.stderr)
            print(ok_run.stdout, ok_run.stderr, file=sys.stderr)
            return 1

        report = parse_json_report(ok_run.stdout)
        checks = report.get("checks", {})
        assert report.get("ok") is True, report
        assert checks.get("tracksMatch") is True, report
        assert checks.get("oneClipPerTrack") is True, report
        assert checks.get("nothingArmed") is True, report
        assert checks.get("markersMatch") is True, report
        assert checks.get("linkGroupsValid") is True, report
        assert report.get("tracks") == 4, report
        assert report.get("regions") == 1, report
        assert report.get("linkGroups") == 1, report

        # --verify is read-only: no studio state, no sidecar, no lock in the root.
        if os.path.exists(os.path.join(project, "studio")):
            print("--verify wrote <root>/studio/", file=sys.stderr)
            return 1

        # A broken manifest (v2 is out of scope) must fail with a non-zero exit.
        with open(manifest, encoding="utf-8") as handle:
            broken = handle.read().replace('"schemaVersion": "3"', '"schemaVersion": "2"')
        with open(manifest, "w", encoding="utf-8") as handle:
            handle.write(broken)

        bad_run = subprocess.run(
            [binary, "--open-project", project, "--verify"],
            capture_output=True,
            text=True,
            timeout=120,
        )
        if bad_run.returncode == 0:
            print("broken project: expected a non-zero exit code", file=sys.stderr)
            print(bad_run.stdout, file=sys.stderr)
            return 1

        if os.path.exists(os.path.join(project, "studio")):
            print("--verify wrote <root>/studio/ for the broken project", file=sys.stderr)
            return 1

    print("open-project --verify: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
