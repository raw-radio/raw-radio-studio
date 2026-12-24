#!/usr/bin/env python3
"""Verifier for a raw-radio-studio mentor context (`studio/mentor/context.json`).

R7-3 (FR-MM-16 / NG12): the out-of-app mentor reads this one exported JSON
document. This script checks the v1 schema, deterministic ordering and the
safety contract — no plugin state chunks, no secrets/env values, no endpoints or
private addresses, no absolute paths — using only the Python 3 standard library
(no network, no reads outside the given file).

Usage:
    check-mentor-context.py <context.json>
Exit code 0 = clean ("OK: ..."), 1 = violations listed on stderr.
"""

import json
import math
import os
import re
import sys

SCHEMA_VERSION = 1
GUIDE_PATH = "docs/MIXING_GUIDE.md"
SOURCES = {"concert-project", "recording-root"}
ISO_UTC_RE = re.compile(r"\A\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}Z\Z")
SHA256_RE = re.compile(r"\A[0-9a-f]{64}\Z")

TOP_KEYS = {
    "schemaVersion", "generatedAt", "tool", "session", "tracks", "buses",
    "sends", "master", "regions", "markers", "metrics", "warnings", "guide",
}
SESSION_KEYS = {
    "slug", "name", "root", "editFile", "studioDir", "sampleRate", "channels",
    "editLengthSeconds", "source",
}
TRACK_REQUIRED = {"index", "name", "gainDb", "pan", "muted", "plugins", "clipsCount"}
TRACK_OPTIONAL = {"role", "linkedGroup"}
PLUGIN_BUILTIN_KEYS = {"kind", "builtin", "name", "enabled", "params"}
PLUGIN_EXTERNAL_KEYS = {"kind", "format", "vendor", "name", "enabled", "missing"}
BUS_KEYS = {"name", "returnGainDb", "plugins"}
SEND_KEYS = {"trackIndex", "bus", "levelDb", "enabled"}
MASTER_KEYS = {"gainDb", "plugins", "masteringTargets"}
TARGET_KEYS = {
    "normaliseByLUFS", "normaliseToLevelDb", "limitTruePeak", "truePeakCeilingDb",
    "dither",
}
REGION_KEYS = {"label", "startSeconds", "endSeconds", "markerId", "hasScene"}
MARKER_KEYS = {"label", "seconds", "markerId"}
METRIC_KEYS = {"file", "measured"}
MEASURED_REQUIRED = {"integratedLufs", "truePeakDb", "samplePeakDb"}
MEASURED_OPTIONAL = {
    "monoSumIntegratedLufs", "monoSumTruePeakDb", "deltaStereoMonoLu",
}
GUIDE_KEYS = {"path", "sha256"}

# Keys that must never appear anywhere in the document (plugin state / secrets).
FORBIDDEN_KEY_RE = re.compile(
    r"^(state|state[_-]?base64|base64|api[_-]?key|token|password|passwd|secret|"
    r"env|environment|endpoint|ollama|ollama[_-]?host|authorization)$",
    re.IGNORECASE,
)

# Value patterns: URLs, private/loopback IPv4, explicit assignment of a secret,
# bearer tokens, absolute host paths and long base64 blobs. A bare word like
# "token" inside a track name is deliberately NOT matched.
VALUE_PATTERNS = [
    ("URL", re.compile(r"\b(?:https?|ftp|ws|wss|s3|file)://", re.IGNORECASE)),
    ("private IPv4 (10/8)", re.compile(r"\b10\.\d{1,3}\.\d{1,3}\.\d{1,3}\b")),
    ("private IPv4 (192.168/16)", re.compile(r"\b192\.168\.\d{1,3}\.\d{1,3}\b")),
    ("private IPv4 (172.16/12)",
     re.compile(r"\b172\.(?:1[6-9]|2\d|3[01])\.\d{1,3}\.\d{1,3}\b")),
    ("loopback IPv4", re.compile(r"\b127\.\d{1,3}\.\d{1,3}\.\d{1,3}\b")),
    ("IPv6 loopback", re.compile(r"(?:^|[^0-9A-Fa-f:])::1(?:[^0-9A-Fa-f:]|$)")),
    ("IPv6 private", re.compile(r"\b(?:fc|fd)[0-9a-f]{2}:[0-9a-f:]{2,}\b", re.IGNORECASE)),
    ("IPv6 link-local", re.compile(r"\bfe80:[0-9a-f:]{2,}\b", re.IGNORECASE)),
    ("ollama host", re.compile(r"\bollama[_-]?host\b", re.IGNORECASE)),
    ("secret assignment",
     re.compile(r"\b(?:api[_-]?key|secret|password|passwd|token)\s*[:=]\s*\S+",
                re.IGNORECASE)),
    ("bearer token", re.compile(r"\bbearer\s+[A-Za-z0-9._\-]{8,}", re.IGNORECASE)),
    ("absolute path",
     re.compile(r"(?:^|[\s\"'(])/(?:Users|home|root|tmp|private|var|etc|opt|Volumes|"
                r"mnt|Applications)/")),
    ("windows absolute path",
     re.compile(r"(?:^|[^A-Za-z0-9])[A-Za-z]:[\\/]")),
    ("base64 blob", re.compile(r"^[A-Za-z0-9+/]{512,}={0,2}$")),
]


class Checker:
    def __init__(self):
        self.errors = []

    def fail(self, path, message):
        self.errors.append(f"{path}: {message}")

    # -- primitive checks ----------------------------------------------------
    def expect(self, condition, path, message):
        if not condition:
            self.fail(path, message)
        return condition

    def is_int(self, value):
        return isinstance(value, int) and not isinstance(value, bool)

    def is_number(self, value):
        return (isinstance(value, (int, float)) and not isinstance(value, bool)
                and math.isfinite(float(value)))

    def expect_object(self, value, path, required, optional=frozenset(),
                      exact=False):
        if not isinstance(value, dict):
            self.fail(path, f"expected an object, got {type(value).__name__}")
            return False
        keys = set(value.keys())
        missing = sorted(required - keys)
        if missing:
            self.fail(path, f"missing required key(s): {', '.join(missing)}")
        if exact:
            extra = sorted(keys - (required | set(optional)))
            if extra:
                self.fail(path, f"unexpected key(s): {', '.join(extra)}")
        return True

    def expect_string(self, value, path, allow_empty=False):
        if not isinstance(value, str):
            self.fail(path, f"expected a string, got {type(value).__name__}")
            return False
        if not allow_empty and not value:
            self.fail(path, "must not be empty")
            return False
        return True

    def expect_bool(self, value, path):
        if not isinstance(value, bool):
            self.fail(path, f"expected a boolean, got {type(value).__name__}")

    def expect_number(self, value, path, low=None, high=None):
        if not self.is_number(value):
            self.fail(path, f"expected a finite number, got {value!r}")
            return
        if low is not None and value < low:
            self.fail(path, f"{value} is below {low}")
        if high is not None and value > high:
            self.fail(path, f"{value} is above {high}")

    def expect_relative_path(self, value, path):
        if not self.expect_string(value, path):
            return
        if os.path.isabs(value) or value.startswith("~") or value.startswith(".."):
            self.fail(path, f"must be a relative path inside the session, got {value!r}")
        if "\\" in value or re.match(r"^[A-Za-z]:", value):
            self.fail(path, f"must use relative '/' paths, got {value!r}")
        if "/../" in value or value.endswith("/.."):
            self.fail(path, f"must not escape the session root: {value!r}")

    # -- recursive safety scan ----------------------------------------------
    def scan_value(self, value, path):
        if isinstance(value, dict):
            for key, child in value.items():
                child_path = f"{path}.{key}" if path else key
                if FORBIDDEN_KEY_RE.match(key):
                    self.fail(child_path, f"forbidden key {key!r} (plugin state/secret/env)")
                self.scan_value(child, child_path)
        elif isinstance(value, list):
            for index, child in enumerate(value):
                self.scan_value(child, f"{path}[{index}]")
        elif isinstance(value, str):
            for label, pattern in VALUE_PATTERNS:
                if pattern.search(value):
                    self.fail(path, f"{label} in string value {value[:80]!r}")
        elif isinstance(value, float) and not math.isfinite(value):
            self.fail(path, "non-finite number")

    # -- plugin / list helpers ----------------------------------------------
    def check_plugin(self, plugin, path):
        if not self.expect_object(plugin, path, {"kind"}, exact=False):
            return
        kind = plugin.get("kind")
        if kind == "builtin":
            self.expect_object(plugin, path, PLUGIN_BUILTIN_KEYS, exact=True)
            self.expect_string(plugin.get("builtin"), f"{path}.builtin")
            self.expect_string(plugin.get("name"), f"{path}.name", allow_empty=True)
            self.expect_bool(plugin.get("enabled"), f"{path}.enabled")
            params = plugin.get("params")
            if self.expect_object(params, f"{path}.params", set(), exact=False):
                for key, value in params.items():
                    if not isinstance(key, str) or not key:
                        self.fail(f"{path}.params", "empty parameter id")
                    self.expect_number(value, f"{path}.params.{key}", -1e9, 1e9)
        elif kind == "external":
            self.expect_object(plugin, path, PLUGIN_EXTERNAL_KEYS, exact=True)
            self.expect_string(plugin.get("format"), f"{path}.format", allow_empty=True)
            self.expect_string(plugin.get("vendor"), f"{path}.vendor", allow_empty=True)
            self.expect_string(plugin.get("name"), f"{path}.name", allow_empty=True)
            self.expect_bool(plugin.get("enabled"), f"{path}.enabled")
            self.expect_bool(plugin.get("missing"), f"{path}.missing")
        else:
            self.fail(f"{path}.kind", f"expected 'builtin' or 'external', got {kind!r}")

    def check_plugins(self, plugins, path):
        if not isinstance(plugins, list):
            self.fail(path, f"expected a list, got {type(plugins).__name__}")
            return
        for index, plugin in enumerate(plugins):
            self.check_plugin(plugin, f"{path}[{index}]")

    # -- top-level sections --------------------------------------------------
    def check_session(self, session):
        if not self.expect_object(session, "session", SESSION_KEYS, exact=True):
            return
        for key in ("slug", "name", "root", "editFile", "studioDir", "source"):
            self.expect_string(session.get(key), f"session.{key}", allow_empty=(key == "name"))
        if session.get("root") != ".":
            self.fail("session.root", f"expected '.', got {session.get('root')!r}")
        self.expect_relative_path(session.get("editFile"), "session.editFile")
        self.expect_relative_path(session.get("studioDir"), "session.studioDir")
        self.expect_number(session.get("sampleRate"), "session.sampleRate")
        if self.is_number(session.get("sampleRate")) and session["sampleRate"] <= 0:
            self.fail("session.sampleRate", "must be > 0")
        if not self.is_int(session.get("channels")) or session.get("channels", -1) < 0:
            self.fail("session.channels", "expected a non-negative integer")
        self.expect_number(session.get("editLengthSeconds"), "session.editLengthSeconds", 0.0)
        if session.get("source") not in SOURCES:
            self.fail("session.source", f"expected one of {sorted(SOURCES)}, got {session.get('source')!r}")

    def check_tracks(self, tracks):
        if not isinstance(tracks, list):
            self.fail("tracks", f"expected a list, got {type(tracks).__name__}")
            return
        previous = 0
        for index, track in enumerate(tracks):
            path = f"tracks[{index}]"
            if not self.expect_object(track, path, TRACK_REQUIRED, TRACK_OPTIONAL, exact=True):
                continue
            number = track.get("index")
            if not self.is_int(number) or number < 1:
                self.fail(f"{path}.index", "expected an integer >= 1")
            else:
                if number <= previous:
                    self.fail(f"{path}.index", "tracks must be sorted ascending by index")
                previous = number
            self.expect_string(track.get("name"), f"{path}.name", allow_empty=True)
            if "role" in track:
                self.expect_string(track["role"], f"{path}.role")
            if "linkedGroup" in track:
                self.expect_string(track["linkedGroup"], f"{path}.linkedGroup")
            self.expect_number(track.get("gainDb"), f"{path}.gainDb", -100.0, 12.0)
            self.expect_number(track.get("pan"), f"{path}.pan", -1.0, 1.0)
            self.expect_bool(track.get("muted"), f"{path}.muted")
            self.check_plugins(track.get("plugins"), f"{path}.plugins")
            if not self.is_int(track.get("clipsCount")) or track.get("clipsCount", -1) < 0:
                self.fail(f"{path}.clipsCount", "expected a non-negative integer")

    def check_buses(self, buses):
        if not isinstance(buses, list):
            self.fail("buses", "expected a list")
            return
        previous = None
        for index, bus in enumerate(buses):
            path = f"buses[{index}]"
            if not self.expect_object(bus, path, BUS_KEYS, exact=True):
                continue
            name = bus.get("name")
            self.expect_string(name, f"{path}.name")
            if isinstance(name, str) and previous is not None and name < previous:
                self.fail(f"{path}.name", "buses must be sorted by name")
            if isinstance(name, str):
                previous = name
            self.expect_number(bus.get("returnGainDb"), f"{path}.returnGainDb", -100.0, 12.0)
            self.check_plugins(bus.get("plugins"), f"{path}.plugins")

    def check_sends(self, sends):
        if not isinstance(sends, list):
            self.fail("sends", "expected a list")
            return
        keys = []
        for index, send in enumerate(sends):
            path = f"sends[{index}]"
            if not self.expect_object(send, path, SEND_KEYS, exact=True):
                continue
            number = send.get("trackIndex")
            if not self.is_int(number) or number < 1:
                self.fail(f"{path}.trackIndex", "expected an integer >= 1")
            self.expect_string(send.get("bus"), f"{path}.bus")
            self.expect_number(send.get("levelDb"), f"{path}.levelDb", -100.0, 12.0)
            self.expect_bool(send.get("enabled"), f"{path}.enabled")
            keys.append((number if self.is_int(number) else 0,
                         send.get("bus") if isinstance(send.get("bus"), str) else ""))
        if keys != sorted(keys):
            self.fail("sends", "sends must be sorted by (trackIndex, bus)")

    def check_master(self, master):
        if not self.expect_object(master, "master", MASTER_KEYS, exact=True):
            return
        self.expect_number(master.get("gainDb"), "master.gainDb", -100.0, 12.0)
        self.check_plugins(master.get("plugins"), "master.plugins")
        targets = master.get("masteringTargets")
        if self.expect_object(targets, "master.masteringTargets", TARGET_KEYS, exact=True):
            self.expect_bool(targets.get("normaliseByLUFS"),
                             "master.masteringTargets.normaliseByLUFS")
            self.expect_number(targets.get("normaliseToLevelDb"),
                               "master.masteringTargets.normaliseToLevelDb", -70.0, 0.0)
            self.expect_bool(targets.get("limitTruePeak"),
                             "master.masteringTargets.limitTruePeak")
            self.expect_number(targets.get("truePeakCeilingDb"),
                               "master.masteringTargets.truePeakCeilingDb", -30.0, 0.0)
            self.expect_bool(targets.get("dither"), "master.masteringTargets.dither")
            if targets.get("dither") is not False:
                self.fail("master.masteringTargets.dither", "must be false (24-bit policy)")

    def check_regions(self, regions):
        if not isinstance(regions, list):
            self.fail("regions", "expected a list")
            return
        previous = None
        for index, region in enumerate(regions):
            path = f"regions[{index}]"
            if not self.expect_object(region, path, REGION_KEYS, exact=True):
                continue
            self.expect_string(region.get("label"), f"{path}.label", allow_empty=True)
            self.expect_number(region.get("startSeconds"), f"{path}.startSeconds", 0.0)
            self.expect_number(region.get("endSeconds"), f"{path}.endSeconds", 0.0)
            if (self.is_number(region.get("startSeconds"))
                    and self.is_number(region.get("endSeconds"))
                    and region["endSeconds"] < region["startSeconds"]):
                self.fail(path, "endSeconds must be >= startSeconds")
            if not self.is_int(region.get("markerId")):
                self.fail(f"{path}.markerId", "expected an integer")
            self.expect_bool(region.get("hasScene"), f"{path}.hasScene")
            start = region.get("startSeconds")
            if self.is_number(start):
                if previous is not None and start < previous:
                    self.fail(f"{path}.startSeconds", "regions must be sorted by startSeconds")
                previous = start

    def check_markers(self, markers):
        if not isinstance(markers, list):
            self.fail("markers", "expected a list")
            return
        previous = None
        for index, marker in enumerate(markers):
            path = f"markers[{index}]"
            if not self.expect_object(marker, path, MARKER_KEYS, exact=True):
                continue
            self.expect_string(marker.get("label"), f"{path}.label", allow_empty=True)
            self.expect_number(marker.get("seconds"), f"{path}.seconds", 0.0)
            if not self.is_int(marker.get("markerId")):
                self.fail(f"{path}.markerId", "expected an integer")
            seconds = marker.get("seconds")
            if self.is_number(seconds):
                if previous is not None and seconds < previous:
                    self.fail(f"{path}.seconds", "markers must be sorted by seconds")
                previous = seconds

    def check_metrics(self, metrics):
        if not isinstance(metrics, list):
            self.fail("metrics", "expected a list")
            return
        previous = None
        for index, metric in enumerate(metrics):
            path = f"metrics[{index}]"
            if not self.expect_object(metric, path, METRIC_KEYS, exact=True):
                continue
            self.expect_string(metric.get("file"), f"{path}.file")
            if isinstance(metric.get("file"), str):
                self.expect_relative_path(metric["file"], f"{path}.file")
                if previous is not None and metric["file"] < previous:
                    self.fail(f"{path}.file", "metrics must be sorted by file")
                previous = metric["file"]
            measured = metric.get("measured")
            if self.expect_object(measured, f"{path}.measured", MEASURED_REQUIRED,
                                  MEASURED_OPTIONAL, exact=True):
                for key in MEASURED_REQUIRED | MEASURED_OPTIONAL:
                    if key in measured:
                        self.expect_number(measured[key], f"{path}.measured.{key}")

    def check_guide(self, guide, warnings):
        if not self.expect_object(guide, "guide", GUIDE_KEYS, exact=True):
            return
        if guide.get("path") != GUIDE_PATH:
            self.fail("guide.path", f"expected {GUIDE_PATH!r}, got {guide.get('path')!r}")
        sha = guide.get("sha256")
        if self.expect_string(sha, "guide.sha256", allow_empty=True):
            if sha == "":
                informed = any(isinstance(w, str) and "guide" in w.lower()
                               for w in warnings)
                if not informed:
                    self.fail("guide.sha256", "empty without a guide warning in warnings[]")
            elif not SHA256_RE.match(sha):
                self.fail("guide.sha256", "expected 64 lowercase hex characters")

    def run(self, document):
        if not isinstance(document, dict):
            self.fail("$", "top-level value must be an object")
            return

        self.expect_object(document, "$", TOP_KEYS, exact=True)

        version = document.get("schemaVersion")
        if not self.is_int(version) or version != SCHEMA_VERSION:
            self.fail("schemaVersion", f"expected {SCHEMA_VERSION}, got {version!r}")

        generated = document.get("generatedAt")
        if not isinstance(generated, str) or not ISO_UTC_RE.match(generated):
            self.fail("generatedAt", f"expected UTC ...Z ISO stamp, got {generated!r}")

        tool = document.get("tool")
        if self.expect_object(tool, "tool", {"name", "version"}, exact=True):
            self.expect_string(tool.get("name"), "tool.name")
            self.expect_string(tool.get("version"), "tool.version")

        self.check_session(document.get("session"))
        self.check_tracks(document.get("tracks"))
        self.check_buses(document.get("buses"))
        self.check_sends(document.get("sends"))
        self.check_master(document.get("master"))
        self.check_regions(document.get("regions"))
        self.check_markers(document.get("markers"))
        self.check_metrics(document.get("metrics"))

        warnings = document.get("warnings")
        if not isinstance(warnings, list) or not all(isinstance(w, str) for w in warnings):
            self.fail("warnings", "expected a list of strings")
            warnings = []
        elif warnings != sorted(set(warnings)):
            self.fail("warnings", "must be sorted and unique")

        self.check_guide(document.get("guide"), warnings)

        # Safety scan last: it covers the whole document (keys and string values).
        self.scan_value(document, "")


def main(argv):
    if len(argv) != 2:
        print("usage: check-mentor-context.py <context.json>", file=sys.stderr)
        return 2

    path = argv[1]
    try:
        with open(path, encoding="utf-8") as handle:
            document = json.load(handle)
    except OSError as error:
        print(f"FAIL: cannot read {path}: {error}", file=sys.stderr)
        return 1
    except json.JSONDecodeError as error:
        print(f"FAIL: {path} is not valid JSON: {error}", file=sys.stderr)
        return 1

    checker = Checker()
    checker.run(document)

    if checker.errors:
        for error in checker.errors:
            print(f"FAIL: {error}", file=sys.stderr)
        return 1

    slug = document.get("session", {}).get("slug", "?")
    tracks = len(document.get("tracks", []))
    print(f"OK: mentor context v1 ({slug}, {tracks} track(s))")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
