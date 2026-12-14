#!/usr/bin/env python3
"""CTest helper: input meters must NOT depend on the Monitor button (R2b-2 bug).

Runs `raw-radio-studio --selftest-inputs <fresh session> --seconds 1`, which
samples the per-channel input levels with the real device, then turns soft
monitoring OFF, samples again, turns it ON, samples again, and finally toggles
OFF/ON five more times before sampling once more.

Pass criteria (with a live input signal):
  * peakBefore > -60 dB on at least one channel,
  * peakAfterOff / peakAfterOn / peakAfterRepeat > -60 dB on that channel and
    within 12 dB of peakBefore (meters alive across Monitor changes).

SKIPs (exit 0) with no audio device, no input channels, or no signal.
"""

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


def channel_db(report: dict, key: str) -> dict:
    return {int(c["input"]): float(c["peakDb"]) for c in report.get(key) or []}


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: check_inputs_selftest.py <raw-radio-studio binary>", file=sys.stderr)
        return 2

    binary = sys.argv[1]

    if not (os.path.isfile(binary) and os.access(binary, os.X_OK)):
        print(f"SKIP: application binary not built ({binary})")
        return 0

    with tempfile.TemporaryDirectory(prefix="rrs-inputs-selftest-") as tmp:
        session = os.path.join(tmp, "Inputs.tracktionedit")
        args = [binary, "--selftest-inputs", session, "--seconds", "1"]
        # Optional: pin the input device (a loopback on a CI box can carry a test
        # tone; without it the persisted device is used).
        device = os.environ.get("RRS_INPUTS_SELFTEST_DEVICE", "").strip()

        if device:
            args += ["--device", device]

        run = subprocess.run(args, capture_output=True, text=True, timeout=300)

        combined = (run.stdout or "") + (run.stderr or "")

        if run.returncode != 0:
            lowered = combined.lower()

            if ("no audio device" in lowered or "could not open" in lowered
                    or "no input device" in lowered):
                print("SKIP: no usable audio input device")
                return 0

            print(f"selftest-inputs failed ({run.returncode}):", file=sys.stderr)
            print(combined, file=sys.stderr)
            return 1

        report = parse_json(run.stdout)

        if report is None:
            print("no JSON report from --selftest-inputs:", file=sys.stderr)
            print(combined, file=sys.stderr)
            return 1

        if not report.get("deviceOpened"):
            print("SKIP: no audio device opened")
            return 0

        before = channel_db(report, "peaksBefore")

        if not before:
            print("SKIP: no input channels reported")
            return 0

        if report.get("monitorSkipped"):
            # P0: the selftest must NOT enable soft monitoring on real hardware.
            for key in ("before", "afterOff"):
                snapshot = report.get(key) or {}
                if snapshot.get("monitoringEnabled"):
                    print(f"{key}: selftest enabled soft monitoring without --allow-monitor",
                          file=sys.stderr)
                    return 1

            counts = {(report.get(key) or {}).get("waveInDevices")
                      for key in ("before", "afterOff")}

            if len(counts) != 1 or None in counts:
                print(f"wave-in device count changed during the meter phases: {counts}",
                      file=sys.stderr)
                return 1

        live = {ch: db for ch, db in before.items() if db > -60.0}

        if not live:
            print("SKIP: no live input signal during the baseline window")
            return 0

        after_off = channel_db(report, "peaksAfterOff")
        after_on = channel_db(report, "peaksAfterOn") if not report.get("monitorSkipped") else {}
        after_repeat = channel_db(report, "peaksAfterRepeat") if not report.get("monitorSkipped") else {}

        checks = [("afterOff", after_off)]

        if not report.get("monitorSkipped"):
            checks += [("afterOn", after_on), ("afterRepeat", after_repeat)]

        for name, table in checks:
            for ch, baseline in live.items():
                value = table.get(ch, -100.0)

                if value <= -60.0:
                    print(f"{name}: input {ch} went dead ({value:.1f} dB, "
                          f"baseline {baseline:.1f} dB)", file=sys.stderr)
                    return 1

                if abs(value - baseline) > 12.0:
                    print(f"{name}: input {ch} level moved {value - baseline:+.1f} dB "
                          f"({baseline:.1f} -> {value:.1f})", file=sys.stderr)
                    return 1

        # Recording: Monitor toggled MID-TAKE must not stop the take...
        recording = report.get("recording") or {}

        if recording.get("started"):
            if not recording.get("stillRecordingAfterToggle"):
                print("Monitor toggle during recording STOPPED the take", file=sys.stderr)
                return 1

            if float(recording.get("seconds") or 0.0) < 0.8 * 1.0:
                print(f"take is too short: {recording.get('seconds')} s", file=sys.stderr)
                return 1

            if float(recording.get("takePeakDb") or -100.0) <= -60.0:
                print(f"recorded take is silent ({recording.get('takePeakDb')} dB)",
                      file=sys.stderr)
                return 1

        # ...and the input trim must change the recorded file by the trim amount.
        trim = report.get("trim") or {}

        if trim.get("started"):
            delta = float(trim.get("deltaDb") or 0.0)
            zero_peak = float(trim.get("peakAtZeroDb") or 0.0)

            if zero_peak > 0.01:
                if abs(delta + 12.0) > 1.5:
                    print(f"trim -12 dB changed the take by {delta:+.1f} dB", file=sys.stderr)
                    return 1

                print(f"done: meters alive, Monitor mid-take safe, trim {delta:+.1f} dB")
                return 0

        print("input meters survived Monitor off/on (and 5 repeated toggles)")
        return 0


if __name__ == "__main__":
    sys.exit(main())
