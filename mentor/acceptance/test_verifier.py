#!/usr/bin/env python3
"""Stdlib unittest for `scripts/check-mentor-context.py` (R7-3).

Runs the verifier on the synthetic `sample-context.json` fixture (must pass) and
on mutated copies (each must fail): plugin state, secret assignment, private
address, URL schemes, IPv6, absolute paths (POSIX/Volumes/mnt/Applications and
embedded Windows), empty/invalid guide hash, unknown key, bad schema/timestamp,
unsorted lists, gain detents below -100. A track name that merely contains the
word "token" must still PASS (no false positive on ordinary names).

Usage: python3 mentor/acceptance/test_verifier.py
"""

import copy
import json
import os
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SCRIPT = os.path.join(ROOT, "scripts", "check-mentor-context.py")
SAMPLE = os.path.join(HERE, "sample-context.json")


def run_verifier(path):
    return subprocess.run([sys.executable, SCRIPT, path],
                          capture_output=True, text=True, timeout=30)


class MentorContextVerifierTests(unittest.TestCase):
    def setUp(self):
        with open(SAMPLE, encoding="utf-8") as handle:
            self.sample = json.load(handle)

    def check_document(self, document):
        with tempfile.TemporaryDirectory(prefix="rrs-mentor-verifier-") as tmp:
            path = os.path.join(tmp, "context.json")
            with open(path, "w", encoding="utf-8") as handle:
                json.dump(document, handle, ensure_ascii=False)
            return run_verifier(path)

    def assertRejected(self, document):
        result = self.check_document(document)
        self.assertNotEqual(result.returncode, 0, result.stdout)
        self.assertIn("FAIL:", result.stderr)

    def assertAccepted(self, document):
        result = self.check_document(document)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("OK: mentor context v1", result.stdout)

    # -- fixture / guide hash -------------------------------------------------
    def test_sample_fixture_passes(self):
        result = run_verifier(SAMPLE)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("OK: mentor context v1", result.stdout)

    def test_empty_sha_without_guide_warning_is_rejected(self):
        document = copy.deepcopy(self.sample)
        document["guide"]["sha256"] = ""
        self.assertRejected(document)

    def test_empty_sha_with_guide_warning_passes(self):
        document = copy.deepcopy(self.sample)
        document["guide"]["sha256"] = ""
        document["warnings"] = ["The mixing guide (docs/MIXING_GUIDE.md) was not available."]
        self.assertAccepted(document)

    def test_invalid_sha_is_rejected(self):
        for bad in ("abc", "840f92b4", "G" * 64, "84" * 32 + "\n",
                    self.sample["guide"]["sha256"].upper()):
            document = copy.deepcopy(self.sample)
            document["guide"]["sha256"] = bad
            self.assertRejected(document)

    # -- safety scan ----------------------------------------------------------
    def test_plugin_state_key_is_rejected(self):
        document = copy.deepcopy(self.sample)
        document["master"]["plugins"].append({
            "kind": "external", "format": "VST3", "vendor": "V", "name": "P",
            "enabled": True, "missing": False, "state": "QUJDRA==",
        })
        self.assertRejected(document)

    def test_secret_assignment_is_rejected(self):
        document = copy.deepcopy(self.sample)
        document["warnings"] = ["note: api_key=abc123"]
        self.assertRejected(document)

    def test_private_address_is_rejected(self):
        document = copy.deepcopy(self.sample)
        document["warnings"] = ["endpoint lives at 192.168.1.50"]
        self.assertRejected(document)

    def test_url_schemes_are_rejected(self):
        for url in ("http://example.invalid/docs", "https://box/x", "ftp://host/file",
                    "ws://host/socket", "wss://host/socket", "s3://bucket/key",
                    "file:///tmp/x"):
            document = copy.deepcopy(self.sample)
            document["warnings"] = [f"see {url}"]
            self.assertRejected(document)

    def test_ipv6_loopback_and_private_are_rejected(self):
        for address in ("::1", "[::1]", "fd12:3456:789a::1", "fc00::2",
                        "fe80::1ff:fe23:4567:890a"):
            document = copy.deepcopy(self.sample)
            document["warnings"] = [f"talking to {address}"]
            self.assertRejected(document)

    def test_absolute_paths_are_rejected(self):
        for path in ("/Users/someone/session/studio/session.tracktionedit",
                     "/Volumes/Studio/session.wav", "/mnt/share/session.wav",
                     "/Applications/Tool.app/Contents/x", "/private/tmp/x"):
            document = copy.deepcopy(self.sample)
            document["session"]["editFile"] = path
            self.assertRejected(document)

    def test_embedded_windows_paths_are_rejected(self):
        for text in ("see C:\\Music\\session.wav", "saved to D:/audio/x.wav"):
            document = copy.deepcopy(self.sample)
            document["warnings"] = [text]
            self.assertRejected(document)

    def test_unknown_key_is_rejected(self):
        document = copy.deepcopy(self.sample)
        document["ollamaHost"] = "box"
        self.assertRejected(document)

    def test_bad_schema_and_timestamp_are_rejected(self):
        document = copy.deepcopy(self.sample)
        document["schemaVersion"] = 2
        self.assertRejected(document)
        document = copy.deepcopy(self.sample)
        document["generatedAt"] = "2026-12-24 12:00:00"
        self.assertRejected(document)

    def test_track_name_token_is_not_a_false_positive(self):
        document = copy.deepcopy(self.sample)
        document["tracks"][0]["name"] = "token"
        self.assertAccepted(document)

    # -- canonical code-point ordering ---------------------------------------
    def test_buses_code_point_order(self):
        document = copy.deepcopy(self.sample)
        document["buses"] = [
            {"name": "Bus 10", "returnGainDb": -6.0, "plugins": []},
            {"name": "Bus 2", "returnGainDb": -6.0, "plugins": []},
        ]
        self.assertAccepted(document)
        document["buses"].reverse()
        self.assertRejected(document)

    def test_metrics_code_point_order(self):
        document = copy.deepcopy(self.sample)
        first = copy.deepcopy(document["metrics"][0])
        second = copy.deepcopy(document["metrics"][0])
        first["file"] = "Song 10.wav"
        second["file"] = "Song 2.wav"
        document["metrics"] = [first, second]
        self.assertAccepted(document)
        document["metrics"].reverse()
        self.assertRejected(document)

    def test_sends_code_point_order(self):
        document = copy.deepcopy(self.sample)
        document["sends"] = [
            {"trackIndex": 1, "bus": "Bus 10", "levelDb": -10.0, "enabled": True},
            {"trackIndex": 1, "bus": "Bus 2", "levelDb": -10.0, "enabled": True},
            {"trackIndex": 2, "bus": "Bus 10", "levelDb": -10.0, "enabled": True},
        ]
        self.assertAccepted(document)
        document["sends"][0], document["sends"][1] = document["sends"][1], document["sends"][0]
        self.assertRejected(document)

    def test_warnings_case_sensitive_sort_and_exact_dedupe(self):
        document = copy.deepcopy(self.sample)
        document["warnings"] = ["A note", "a note", "b note"]
        self.assertAccepted(document)
        document["warnings"] = ["a note", "A note", "b note"]
        self.assertRejected(document)
        document["warnings"] = ["A note", "A note"]
        self.assertRejected(document)

    def test_unsorted_tracks_are_rejected(self):
        document = copy.deepcopy(self.sample)
        document["tracks"] = list(reversed(document["tracks"]))
        self.assertRejected(document)

    # -- gain range (-100 dB mute detent) ------------------------------------
    def test_minus_100_db_detent_is_accepted(self):
        document = copy.deepcopy(self.sample)
        document["tracks"][0]["gainDb"] = -100.0
        document["buses"][0]["returnGainDb"] = -100.0
        document["master"]["gainDb"] = -100.0
        self.assertAccepted(document)

    def test_gain_below_minus_100_is_rejected(self):
        for value in (-101.0, -100.1):
            for path in (("tracks", 0, "gainDb"), ("buses", 0, "returnGainDb"),
                         ("master", None, "gainDb")):
                document = copy.deepcopy(self.sample)
                target = document[path[0]]
                if path[1] is not None:
                    target = target[path[1]]
                target[path[2]] = value
                self.assertRejected(document)


if __name__ == "__main__":
    unittest.main()
