#!/usr/bin/env python3
"""CTest helper: the playback graph actually reaches the device (R2-A3d).

Runs `raw-radio-studio --selftest-playback <wav> --seconds 2` with the REAL audio
device: the app opens a session, rolls the transport and reports the transport
state, the playback-context state, the number of device callbacks and the master
peak. A silent-but-"playing" session (the owner's Mac symptom) shows up here as
`deviceCallbackCount == 0` or a master peak at the floor.

Skips (exit 0) when the machine has no audio output device (headless CI).
"""

import json
import math
import os
import struct
import subprocess
import sys
import tempfile
import wave


def write_tone(path: str, seconds: float = 2.0, rate: int = 48000, frequency: float = 440.0):
    frames = int(seconds * rate)
    data = bytearray()

    for i in range(frames):
        value = int(0.3 * 8388607 * math.sin(2.0 * math.pi * frequency * i / rate))
        sample = (value & 0xFFFFFF).to_bytes(3, "little", signed=False)
        data += sample + sample          # stereo

    with wave.open(path, "wb") as handle:
        handle.setnchannels(2)
        handle.setsampwidth(3)
        handle.setframerate(rate)
        handle.writeframes(bytes(data))


def parse_json_report(stdout: str):
    start = stdout.find("{")

    if start < 0:
        return None

    try:
        return json.loads(stdout[start:])
    except json.JSONDecodeError:
        return None


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: check_playback_selftest.py <raw-radio-studio binary>", file=sys.stderr)
        return 2

    binary = sys.argv[1]

    if not (os.path.isfile(binary) and os.access(binary, os.X_OK)):
        print(f"SKIP: application binary not built ({binary})")
        return 0

    with tempfile.TemporaryDirectory(prefix="rrs-playback-") as tmp:
        tone = os.path.join(tmp, "tone-440.wav")
        write_tone(tone)

        run = subprocess.run([binary, "--selftest-playback", tone, "--seconds", "2"],
                             capture_output=True, text=True, timeout=240)

        if run.returncode != 0:
            print(f"selftest-playback failed ({run.returncode}):", file=sys.stderr)
            print(run.stdout, run.stderr, file=sys.stderr)
            return 1

        report = parse_json_report(run.stdout)

        if report is None:
            print("no JSON report from --selftest-playback:", file=sys.stderr)
            print(run.stdout, run.stderr, file=sys.stderr)
            return 1

        if not report.get("deviceOpened") or report.get("headless"):
            print("SKIP: no audio device on this machine")
            return 0

        problems = []

        if not report.get("transportPlaying"):
            problems.append("transport is not playing")

        if not report.get("playbackContextAllocated"):
            problems.append("no playback context allocated")

        if int(report.get("deviceCallbackCount") or 0) <= 0:
            problems.append("the audio device callback never ran")

        if float(report.get("masterPeakDb") or -100.0) <= -60.0:
            problems.append(f"master peak {report.get('masterPeakDb')} dB (expected > -60)")

        if int(report.get("clipsResolved") or 0) != int(report.get("clipsTotal") or -1):
            problems.append("clips do not resolve")

        if problems:
            print("playback selftest: " + "; ".join(problems), file=sys.stderr)
            print(json.dumps(report, indent=2), file=sys.stderr)
            return 1

        print(f"playback selftest: OK (callbacks={report.get('deviceCallbackCount')}, "
              f"master={report.get('masterPeakDb'):.1f} dB)")

        # Regression for the `../../audiofiles/...` ambiguity: record a session,
        # open+save it (the remap writes ABSOLUTE sources), reopen it and check the
        # transport really plays.
        session_dir = os.path.join(tmp, "recorded")

        made = subprocess.run([binary, "--selftest-concert-session", session_dir,
                               "--roles", "kick,snare"],
                              capture_output=True, text=True, timeout=240)

        if made.returncode != 0:
            print("selftest-concert-session failed:", file=sys.stderr)
            print(made.stdout, made.stderr, file=sys.stderr)
            return 1

        session_report = parse_json_report(made.stdout)
        root = (session_report or {}).get("root") or ""

        if not os.path.isdir(root):
            print(f"session root missing: {root!r}", file=sys.stderr)
            return 1

        opened = subprocess.run([binary, "--open-project", root],
                                capture_output=True, text=True, timeout=240)

        if opened.returncode != 0:
            print("opening the recorded session failed:", file=sys.stderr)
            print(opened.stdout, opened.stderr, file=sys.stderr)
            return 1

        with open(os.path.join(root, "studio", "session.tracktionedit"), encoding="utf-8") as handle:
            edit_xml = handle.read()

        stored = [part.split('"')[1] for part in edit_xml.split("source=")[1:] if '"' in part]

        if not stored or any(not os.path.isabs(path) for path in stored):
            print(f"clip sources are not absolute after save: {stored[:3]}", file=sys.stderr)
            return 1

        replay = subprocess.run([binary, "--selftest-playback", root, "--seconds", "2"],
                                capture_output=True, text=True, timeout=240)

        if replay.returncode != 0:
            print("replay selftest failed:", file=sys.stderr)
            print(replay.stdout, replay.stderr, file=sys.stderr)
            return 1

        replay_report = parse_json_report(replay.stdout) or {}

        if not replay_report.get("transportPlaying") or not replay_report.get("playbackContextAllocated"):
            print(f"reopened session does not play: {replay_report}", file=sys.stderr)
            return 1

        if float(replay_report.get("masterPeakDb") or -100.0) <= -60.0:
            print(f"reopened session is silent: {replay_report.get('masterPeakDb')} dB",
                  file=sys.stderr)
            return 1

        if int(replay_report.get("clipsResolved") or 0) != int(replay_report.get("clipsTotal") or -1):
            print(f"reopened session has unresolved clips: {replay_report}", file=sys.stderr)
            return 1

        print(f"reopen+save+replay: OK (master={replay_report.get('masterPeakDb'):.1f} dB, "
              f"callbacks={replay_report.get('deviceCallbackCount')})")
        return 0


if __name__ == "__main__":
    sys.exit(main())
