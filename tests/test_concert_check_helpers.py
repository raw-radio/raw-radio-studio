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

NOTE: not registered in CMakeLists.txt yet — that file is outside this change's
scope. Add, next to the other `check_concert_*` entries:

    add_test(NAME raw_radio_studio_concert_check_helpers
        COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_concert_check_helpers.py")
"""

import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from concert_check_helpers import FAIL, SKIP, classify_failure  # noqa: E402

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


if __name__ == "__main__":
    unittest.main()
