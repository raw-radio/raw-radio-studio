#!/usr/bin/env python3
"""Stdlib unittest for `scripts/check-mentor-context.py` (R7-3).

Runs the verifier on the synthetic `sample-context.json` fixture (must pass) and
on a set of mutated copies (each must fail): plugin state, secret assignment,
private address, absolute path, unknown key, bad schema version, bad timestamp.
A track name that merely contains the word "token" must still PASS (no false
positive on ordinary names).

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

    def test_sample_fixture_passes(self):
        result = run_verifier(SAMPLE)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("OK: mentor context v1", result.stdout)

    def test_plugin_state_key_is_rejected(self):
        document = copy.deepcopy(self.sample)
        document["master"]["plugins"].append({
            "kind": "external", "format": "VST3", "vendor": "V", "name": "P",
            "enabled": True, "missing": False, "state": "QUJDRA==",
        })
        self.assertNotEqual(self.check_document(document).returncode, 0)

    def test_secret_assignment_is_rejected(self):
        document = copy.deepcopy(self.sample)
        document["warnings"] = ["note: api_key=abc123"]
        self.assertNotEqual(self.check_document(document).returncode, 0)

    def test_private_address_is_rejected(self):
        document = copy.deepcopy(self.sample)
        document["warnings"] = ["endpoint lives at 192.168.1.50"]
        self.assertNotEqual(self.check_document(document).returncode, 0)

    def test_url_is_rejected(self):
        document = copy.deepcopy(self.sample)
        document["warnings"] = ["see http://example.invalid/docs"]
        self.assertNotEqual(self.check_document(document).returncode, 0)

    def test_absolute_path_is_rejected(self):
        document = copy.deepcopy(self.sample)
        document["session"]["editFile"] = "/Users/someone/session/studio/session.tracktionedit"
        self.assertNotEqual(self.check_document(document).returncode, 0)

    def test_unknown_key_is_rejected(self):
        document = copy.deepcopy(self.sample)
        document["ollamaHost"] = "box"
        self.assertNotEqual(self.check_document(document).returncode, 0)

    def test_bad_schema_and_timestamp_are_rejected(self):
        document = copy.deepcopy(self.sample)
        document["schemaVersion"] = 2
        self.assertNotEqual(self.check_document(document).returncode, 0)
        document = copy.deepcopy(self.sample)
        document["generatedAt"] = "2026-12-24 12:00:00"
        self.assertNotEqual(self.check_document(document).returncode, 0)

    def test_track_name_token_is_not_a_false_positive(self):
        document = copy.deepcopy(self.sample)
        document["tracks"][0]["name"] = "token"
        result = self.check_document(document)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_unsorted_tracks_are_rejected(self):
        document = copy.deepcopy(self.sample)
        document["tracks"] = list(reversed(document["tracks"]))
        self.assertNotEqual(self.check_document(document).returncode, 0)


if __name__ == "__main__":
    unittest.main()
