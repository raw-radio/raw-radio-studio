#!/usr/bin/env python3
"""Unit tests for the shared `classify_failure()` of the ctest helpers.

The concert helpers skip on a machine that cannot run them and fail on a real
regression; this file pins that boundary so a future edit cannot quietly turn
every red run green.

    python3 tests/test_concert_check_helpers.py -v
    python3 -m unittest discover -s tests -p 'test_concert_check_helpers.py' -v

Standard library only (the helpers themselves are stdlib-only and run from
`tests/`, so there is no extra framework to install). Exit code 0 = all cases
passed, 1 = at least one failed.

Registered as CTest `raw_radio_studio_concert_check_helpers` in `CMakeLists.txt`
(next to the other `check_concert_*` entries), so `ctest` runs it everywhere
Python is found — it needs no binary and no audio device. The cases also pin the
`--expect-skip` contract (`finish()` in `concert_check_helpers.py`): only a real
skip passes, a green run or a failure exits 3.
"""

import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from concert_check_helpers import (EXIT_EXPECTED_SKIP_MISSED, EXIT_FAIL, EXIT_OK,
                                   EXIT_SKIPPED, EXIT_USAGE, FAIL, SKIP,
                                   classify_failure, finish)  # noqa: E402

# Verbatim shape of the refusal from `Session::beginConcertRecording`
# (`src/studio/Session.cpp`), printed by `main.cpp` as `error: <lastError>`.
NO_DEVICE = (
    "error: no audio input device is open ()\n"
)

ONE_CHANNEL_DEVICE = (
    'Audio device: in="Microphone" out="Speakers"  48000 Hz / 512 samples\n'
    "error: The session needs device input 2 (2 channel(s)) but the open device "
    "exposes only 1 input(s).\n"
    "Cleaning up temp files..\n"
)


class NoDeviceTest(unittest.TestCase):
    def test_no_input_device_marker_skips(self):
        self.assertEqual(classify_failure(NO_DEVICE)[0], SKIP)

    def test_device_did_not_settle_skips(self):
        output = ("record-session: waiting for the audio device to settle...\n"
                  "error: the audio device did not settle: wave device list is empty\n")
        verdict, reason = classify_failure(output)

        self.assertEqual(verdict, SKIP)
        self.assertIn("no usable audio input device", reason)

    def test_marker_inside_a_long_log_skips(self):
        output = "\n".join(["[device] persisted: XR18", "[device] fallback: none",
                            "error: no audio input device"])

        self.assertEqual(classify_failure(output)[0], SKIP)


class ChannelShortfallTest(unittest.TestCase):
    def test_one_channel_device_for_a_two_channel_take_skips(self):
        verdict, reason = classify_failure(ONE_CHANNEL_DEVICE)

        self.assertEqual(verdict, SKIP)
        self.assertEqual(reason, "needs 2 input channels, device exposes 1")

    def test_shortfall_without_the_error_prefix_skips(self):
        output = ("The session needs device input 2 (2 channel(s)) but the open "
                  "device exposes only 1 input(s).")

        self.assertEqual(classify_failure(output)[0], SKIP)

    def test_shortfall_is_case_insensitive(self):
        output = ("the session NEEDS DEVICE INPUT 8 (8 channel(s)) but the open "
                  "device exposes only 2 INPUT(S)")

        verdict, reason = classify_failure(output)

        self.assertEqual(verdict, SKIP)
        self.assertEqual(reason, "needs 8 input channels, device exposes 2")

    def test_zero_active_inputs_skips(self):
        output = ("error: The session needs device input 1 (1 channel(s)) but the "
                  "open device exposes only 0 input(s).")

        self.assertEqual(classify_failure(output)[0], SKIP)

    def test_generous_device_is_not_a_skip(self):
        # A message that claims enough channels contradicts the binary: the run
        # must not be excused as an environment limitation.
        output = ("error: The session needs device input 1 (1 channel(s)) but the "
                  "open device exposes only 1 input(s).")
        verdict, reason = classify_failure(output)

        self.assertEqual(verdict, FAIL)
        self.assertEqual(reason, "")


class RealFailureTest(unittest.TestCase):
    def test_unopenable_channels_fail(self):
        # "[device] could not open N input channels" is a driver/hardware defect
        # worth a red run, not a "too few channels" skip.
        output = ("[device] could not open 2 input channels: Device unavailable\n"
                  "error: Could not open the input channels\n")

        self.assertEqual(classify_failure(output), (FAIL, ""))

    def test_xrun_reports_fail(self):
        output = ("concert take: 3 xruns, 41 frames dropped\n"
                  "error: the take was not restarted after the injected rebuild\n")

        self.assertEqual(classify_failure(output)[0], FAIL)

    def test_corrupt_take_file_fails(self):
        output = ("record.json lists no files\n"
                  "audiofiles/01_r01.wav: size 1024, expected 4096 (+<=1 pad)\n")

        self.assertEqual(classify_failure(output)[0], FAIL)

    def test_empty_output_fails(self):
        # A silent non-zero exit is never evidence of a missing sound card.
        self.assertEqual(classify_failure(""), (FAIL, ""))
        self.assertEqual(classify_failure("   \n\t\n"), (FAIL, ""))

    def test_partial_phrase_does_not_skip(self):
        output = "error: the open device exposes only 1 input(s)\n"

        self.assertEqual(classify_failure(output)[0], FAIL)

    def test_unassigned_input_is_a_config_error_not_a_missing_device(self):
        # `Session::armConcertTracks` -> `Could not arm "kick": no input device
        # assigned yet.` — a session CONFIGURATION mistake (a role without a device
        # input). It contains the words "no input device", so a substring rule used to
        # excuse it as "no hardware": that would hide the regression.
        output = 'error: Could not arm "kick": no input device assigned yet.\n'

        self.assertEqual(classify_failure(output), (FAIL, ""))

    def test_track_without_input_is_not_skipped(self):
        # `Session` also prints "The track has no input device assigned." — same
        # family, also a configuration error.
        output = "error: The track has no input device assigned.\n"

        self.assertEqual(classify_failure(output)[0], FAIL)


class ExitCodeTest(unittest.TestCase):
    def test_a_normal_run_treats_skip_and_pass_as_success(self):
        self.assertEqual(finish(EXIT_SKIPPED, expect_skip=False), EXIT_OK)
        self.assertEqual(finish(EXIT_OK, expect_skip=False), EXIT_OK)
        self.assertEqual(finish(EXIT_FAIL, expect_skip=False), EXIT_FAIL)
        self.assertEqual(finish(EXIT_USAGE, expect_skip=False), EXIT_USAGE)

    def test_expect_skip_passes_only_on_a_real_skip(self):
        self.assertEqual(finish(EXIT_SKIPPED, expect_skip=True), EXIT_OK)
        # A PASS (code 0) must NOT satisfy `--expect-skip`: the stub was supposed to
        # skip, so a green run means the classifier stopped skipping.
        self.assertEqual(finish(EXIT_OK, expect_skip=True), EXIT_EXPECTED_SKIP_MISSED)
        self.assertEqual(finish(EXIT_FAIL, expect_skip=True), EXIT_EXPECTED_SKIP_MISSED)
        self.assertEqual(finish(EXIT_USAGE, expect_skip=True), EXIT_EXPECTED_SKIP_MISSED)


if __name__ == "__main__":
    unittest.main()
