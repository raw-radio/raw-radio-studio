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

1. **No usable input device.** The binary reports `no audio input device` /
   `no input device`, or the engine could not settle the device
   (`did not settle`). Pre-existing behaviour, unchanged.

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

SKIP = "skip"
FAIL = "fail"

# Markers the binary and the session use when no input device is usable at all.
_NO_DEVICE_MARKERS = (
    "no audio input device",
    "no input device",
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
