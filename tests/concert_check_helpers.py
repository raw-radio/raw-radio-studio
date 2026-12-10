#!/usr/bin/env python3
"""Shared failure classification for the `check_concert_*.py` ctest helpers.

The concert helpers (`check_concert_churn.py`, `check_concert_device_loss.py`)
drive the real recording path through `raw-radio-studio --record-session`. That
path needs hardware, so a non-zero exit is not automatically a defect: a machine
without an input device cannot run the check at all.

`classify_failure()` turns the combined stdout+stderr of a failed run into

    (SKIP, <human reason>)   the machine cannot run the check,
    (FAIL, "")               everything else — a real regression.

Two SKIP conditions are recognised, both narrow:

1. **No usable input device.** Only the phrases the binary itself prints when no
   device is open are accepted: `no audio input device` (`main.cpp`),
   `open an input device with at least one channel` (`Session::beginConcertRecording`
   refusing without a device) and `did not settle` (the engine could not settle the
   device list). A generic `no input device` substring is NOT enough: it also occurs
   in the *configuration* refusal `Could not arm "X": no input device assigned yet.`,
   which is a session mistake and must FAIL.

2. **The device has an input, but fewer channels than the take needs.** The
   session refuses before writing a byte:

       error: The session needs device input 2 (2 channel(s)) but the open
              device exposes only 1 input(s).

   Raised by `Session::beginConcertRecording` (`src/studio/Session.cpp`), so it
   is stable wording pinned by read-only inspection of the C++ source:

       "The session needs device input " + highestInput
     + " (" + channels + " channel(s)) but the open device exposes only "
     + activeInputChannels + " input(s)."

   This is what a laptop's built-in microphone looks like (1 input channel)
   when a take asks for 2 — the check is about the recorder, not the sound card.

Deliberately NOT skipped: `could not open … input channels`, xrun/underrun
complaints, missing/short/ill-formed take files, a take that was not restarted.
Those are exactly the regressions the helpers exist to catch, so they stay FAIL.
The channel rule additionally requires `needed > exposed` — a message that
claims enough channels is a contradiction in the binary, not an environment
limitation, and fails.
"""

import re
import sys

SKIP = "skip"
FAIL = "fail"

# A real skip is reported INTERNALLY as this code, so `--expect-skip` can tell a
# genuine skip from a pass (both exit 0 for a normal ctest run).
EXIT_OK = 0
EXIT_FAIL = 1
EXIT_USAGE = 2
EXIT_EXPECTED_SKIP_MISSED = 3
EXIT_SKIPPED = 10

# Phrases the binary/session use when NO input device is usable at all. Keep them
# precise: a generic "no input device" also matches the configuration refusal
# `Could not arm "X": no input device assigned yet.`, which must fail.
_NO_DEVICE_MARKERS = (
    "no audio input device",
    "open an input device with at least one channel",
    "did not settle",
)

# `Session::beginConcertRecording` -> "... needs device input <N> (<C>
# channel(s)) but the open device exposes only <M> input(s)."
# Groups: 1 = highest hardware input, 2 = channels in the take, 3 = channels the
# open device actually exposes.
_CHANNEL_SHORTFALL = re.compile(
    r"needs\s+device\s+input\s+(\d+)\s*"
    r"\("
    r"\s*(\d+)\s+channel\(s\)"
    r"\s*\)"
    r"\s*but\s+the\s+open\s+device\s+exposes\s+only\s+(\d+)\s+input\(s\)",
    re.IGNORECASE,
)


def describe_channel_shortfall(match) -> str:
    needed = max(int(match.group(1)), int(match.group(2)))
    exposed = int(match.group(3))
    return (f"needs {needed} input channel{'s' if needed != 1 else ''}, "
            f"device exposes {exposed}")


def classify_failure(output: str):
    """Classify a failed `--record-session` run from its combined output.

    Returns `(SKIP, reason)` when the machine cannot run the check and
    `(FAIL, "")` for a real failure (including an empty/blank output: a silent
    non-zero exit is never evidence of a missing sound card).
    """
    text = output or ""
    lowered = text.lower()

    if any(marker in lowered for marker in _NO_DEVICE_MARKERS):
        return SKIP, "no usable audio input device on this machine"

    match = _CHANNEL_SHORTFALL.search(text)

    if match is not None:
        needed = max(int(match.group(1)), int(match.group(2)))
        exposed = int(match.group(3))

        # Narrow by design: only a genuine shortage is an environment limit.
        if needed > exposed:
            return SKIP, describe_channel_shortfall(match)

    return FAIL, ""


def finish(code: int, expect_skip: bool, script: str = "") -> int:
    """Map a helper's internal exit code to its process exit code.

    Normal run: a skip and a pass both exit 0 (ctest stays green on a machine that
    cannot run the check), a failure 1, a usage error 2.

    `--expect-skip` (the CMake `*_skip` cases, driven by a stub binary) ASSERTS that
    the check really skipped: only `EXIT_SKIPPED` passes. A PASS or a FAILURE exits 3
    — a stub that no longer skips means the classifier stopped working, and that must
    be red, not quietly green.
    """
    if expect_skip:
        if code == EXIT_SKIPPED:
            return EXIT_OK

        print(f"expected SKIP, but {script or 'the check'} did not skip "
              f"(internal exit {code})", file=sys.stderr)
        return EXIT_EXPECTED_SKIP_MISSED

    return EXIT_OK if code == EXIT_SKIPPED else code
