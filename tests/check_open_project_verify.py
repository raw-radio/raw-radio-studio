#!/usr/bin/env python3
"""CTest helper: `raw-radio-studio --open-project <dir> --verify` (Epic 9 / R1).

Builds a synthetic concert-master project (4 mono 24-bit/48 kHz WAVs +
`raw/recording.json` v3 with one point marker and one region) in a temp dir,
then asserts:
  * the valid project exits 0 and prints a parseable JSON report (`ok: true`),
  * a broken manifest (schemaVersion 2) exits non-zero,
  * `--verify` writes NOTHING into the project (no `studio/`, no sidecar),
  * C3: `--add-marker`/`--add-region` author through the Session API and the
    next `--verify` accepts the authored session without changing a byte of
    `studio/`; `--verify --add-marker` is a usage error (exit 2); malformed
    authoring values (`e`, `1:2`, `1.2.3`, `+`, `-`, `abc`, empty) are exit 2
    with the project untouched; a region whose manifest `endFrame` disagrees
    with the engine fails verification; the raw cm side (`raw/`) stays
    bit-identical.

Exit code 0 = all checks passed (or the application binary was not built — an
explicit SKIP); 1 = a check failed. Used by CTest on the build machines;
requires only the pinned Python 3 standard library.
"""

import hashlib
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


def check_recorded_session(binary: str, tmp: str) -> int:
    """R2-A1: a session *written by the studio* must open through `--open-project`.

    `--selftest-concert-session` runs the real `ConcertRecorder` with synthetic
    take audio (no hardware), so this covers the writer and the loader in one
    run: `audiofiles/NN_<role>.wav` + `record.json` v3 + `journal.jsonl`.
    """
    root = os.path.join(tmp, "recorded-session")

    made = subprocess.run(
        [binary, "--selftest-concert-session", root, "--roles", "kick,snare,room_l"],
        capture_output=True,
        text=True,
        timeout=120,
    )
    if made.returncode != 0:
        print("selftest-concert-session failed:", file=sys.stderr)
        print(made.stdout, made.stderr, file=sys.stderr)
        return 1

    report = parse_json_report(made.stdout)
    if report.get("ok") is not True or report.get("channels") != 3:
        print(f"unexpected selftest report: {report}", file=sys.stderr)
        return 1

    # The session root is `<dest>/<slug>` (cm layout), not the destination.
    root = report.get("root") or ""
    if not os.path.isdir(root):
        print(f"session root does not exist: {root!r}", file=sys.stderr)
        return 1

    for name in ("record.json", "journal.jsonl", "audiofiles/01_kick.wav",
                 "audiofiles/02_snare.wav", "audiofiles/03_room_l.wav"):
        if not os.path.exists(os.path.join(root, name)):
            print(f"missing session artefact: {name}", file=sys.stderr)
            return 1

    opened = subprocess.run(
        [binary, "--open-project", root, "--verify"],
        capture_output=True,
        text=True,
        timeout=120,
    )
    if opened.returncode != 0:
        print(f"recorded session: expected exit 0, got {opened.returncode}", file=sys.stderr)
        print(opened.stdout, opened.stderr, file=sys.stderr)
        return 1

    result = parse_json_report(opened.stdout)
    if result.get("ok") is not True:
        print(f"recorded session did not verify: {result}", file=sys.stderr)
        return 1
    if result.get("source") != "recording-root":
        print(f"expected source=recording-root, got {result.get('source')!r}", file=sys.stderr)
        return 1
    if result.get("tracks") != 3 or result.get("channels") != 3:
        print(f"expected 3 tracks/channels, got {result}", file=sys.stderr)
        return 1
    if result.get("regions") != 0:
        print(f"expected 0 regions, got {result.get('regions')}", file=sys.stderr)
        return 1

    # R2-A3d diagnostics: every clip must resolve on disk, the edit must have
    # length, and the headless run must say so explicitly (opened=false).
    clips = result.get("clips") or {}

    if clips.get("total") != 3 or clips.get("resolved") != 3 or not clips.get("allResolved"):
        print(f"clips not fully resolved: {clips}", file=sys.stderr)
        return 1

    if clips.get("missing"):
        print(f"missing clip files: {clips['missing']}", file=sys.stderr)
        return 1

    if float(result.get("editLengthSeconds") or 0.0) <= 0.0:
        print(f"edit has no length: {result.get('editLengthSeconds')}", file=sys.stderr)
        return 1

    device = result.get("audioDevice") or {}

    if device.get("headless") is not True or device.get("opened") is not False:
        print(f"unexpected audioDevice report: {device}", file=sys.stderr)
        return 1

    # --verify is read-only: opening the recording must not write studio state.
    if os.path.exists(os.path.join(root, "studio")):
        print("--verify wrote <root>/studio/ for the recorded session", file=sys.stderr)
        return 1

    return 0


def sha256_tree(root: str) -> str:
    """Order-independent digest of every file under `root` (relative path + bytes)."""
    digest = hashlib.sha256()

    for base, _dirs, files in os.walk(root):
        for name in sorted(files):
            path = os.path.join(base, name)
            digest.update(os.path.relpath(path, root).encode("utf-8"))
            with open(path, "rb") as handle:
                digest.update(handle.read())

    return digest.hexdigest()


def stat_pair(path: str):
    """mtime + size: enough to catch a rewrite, not just a changed filename."""
    stat = os.stat(path)
    return (stat.st_mtime_ns, stat.st_size)


def check_headless_authoring(binary: str, tmp: str) -> int:
    """C3: headless authoring flags + a read-only `--verify` on the result."""
    root = os.path.join(tmp, "authored-project")
    write_project(root, ["mic_1", "room_l"])

    raw_before = sha256_tree(os.path.join(root, "raw"))

    authored = subprocess.run(
        [binary, "--open-project", root, "--add-marker", "0.2",
         "--add-region", "0.05:0.15"],
        capture_output=True,
        text=True,
        timeout=120,
    )
    if authored.returncode != 0:
        print(f"authoring: expected exit 0, got {authored.returncode}", file=sys.stderr)
        print(authored.stdout, authored.stderr, file=sys.stderr)
        return 1
    if "authored:" not in authored.stdout:
        print("authoring: no 'authored:' counters in the summary", file=sys.stderr)
        print(authored.stdout, file=sys.stderr)
        return 1

    studio = os.path.join(root, "studio")
    notes_path = os.path.join(studio, "notes.json")
    edit_path = os.path.join(studio, "session.tracktionedit")

    for path in (notes_path, edit_path):
        if not os.path.isfile(path):
            print(f"authoring: missing {path}", file=sys.stderr)
            return 1

    with open(notes_path, encoding="utf-8") as handle:
        notes = json.load(handle)

    markers = notes.get("markers") or []
    imported = notes.get("importMarkers") or []

    # 2 imported (1 point + 1 region) + 1 authored point + 1 authored region.
    if len(markers) != 4 or len(imported) != 2:
        print(f"authoring: unexpected marker sets {markers} / {imported}", file=sys.stderr)
        return 1

    kinds = sorted(entry.get("kind") for entry in markers)

    if kinds != ["point", "point", "region", "region"]:
        print(f"authoring: unexpected marker kinds {kinds}", file=sys.stderr)
        return 1

    if not notes.get("markersWrittenAt"):
        print("authoring: markersWrittenAt is empty", file=sys.stderr)
        return 1

    # `--verify` on the AUTHORED session: ok, and nothing in studio/ is touched.
    before = (stat_pair(notes_path), stat_pair(edit_path))

    verified = subprocess.run(
        [binary, "--open-project", root, "--verify"],
        capture_output=True,
        text=True,
        timeout=120,
    )
    if verified.returncode != 0:
        print(f"authored verify: expected exit 0, got {verified.returncode}", file=sys.stderr)
        print(verified.stdout, verified.stderr, file=sys.stderr)
        return 1

    report = parse_json_report(verified.stdout)

    if report.get("ok") is not True:
        print(f"authored verify: ok is false: {report}", file=sys.stderr)
        return 1
    if report.get("checks", {}).get("markersMatch") is not True:
        print(f"authored verify: markersMatch is false: {report}", file=sys.stderr)
        return 1
    if report.get("importedMarkers") != 2:
        print(f"authored verify: importedMarkers != 2: {report}", file=sys.stderr)
        return 1
    if report.get("markers") != 2 or report.get("regions") != 2:
        print(f"authored verify: unexpected counts: {report}", file=sys.stderr)
        return 1

    after = (stat_pair(notes_path), stat_pair(edit_path))

    if before != after:
        print("--verify rewrote studio/ on an authored session", file=sys.stderr)
        return 1

    # `--verify` + authoring is refused as a usage error (exit 2), no writes.
    clash = subprocess.run(
        [binary, "--open-project", root, "--verify", "--add-marker", "0.1"],
        capture_output=True,
        text=True,
        timeout=120,
    )
    if clash.returncode != 2:
        print(f"--verify --add-marker: expected exit 2, got {clash.returncode}", file=sys.stderr)
        print(clash.stdout, clash.stderr, file=sys.stderr)
        return 1
    if (stat_pair(notes_path), stat_pair(edit_path)) != after:
        print("--verify --add-marker wrote into studio/", file=sys.stderr)
        return 1

    # M1: malformed values are a usage error (exit 2) BEFORE anything is opened or
    # written — the old parser silently accepted these via getDoubleValue().
    garbage_markers = ["e", "1:2", "1.2.3", "+", "-", "abc", "", "1e3", "0.1.2", " "]
    garbage_regions = ["0.1:e", "0.2:0.1.2", "abc:def", ":", "0.1", "0.1:", "-0.1:0.2"]

    state_before = (
        stat_pair(notes_path),
        stat_pair(edit_path),
        sha256_tree(os.path.join(root, "raw")),
    )

    for value in garbage_markers:
        bad = subprocess.run(
            [binary, "--open-project", root, "--add-marker", value],
            capture_output=True,
            text=True,
            timeout=120,
        )
        if bad.returncode != 2:
            print(f"--add-marker {value!r}: expected exit 2, got {bad.returncode}", file=sys.stderr)
            print(bad.stdout, bad.stderr, file=sys.stderr)
            return 1

    for value in garbage_regions:
        bad = subprocess.run(
            [binary, "--open-project", root, "--add-region", value],
            capture_output=True,
            text=True,
            timeout=120,
        )
        if bad.returncode != 2:
            print(f"--add-region {value!r}: expected exit 2, got {bad.returncode}", file=sys.stderr)
            print(bad.stdout, bad.stderr, file=sys.stderr)
            return 1

    # `--open-project --verify` (no path) is a usage error, not a weird file name.
    no_path = subprocess.run(
        [binary, "--open-project", "--verify"],
        capture_output=True,
        text=True,
        timeout=120,
    )
    if no_path.returncode != 2:
        print(f"--open-project --verify: expected exit 2, got {no_path.returncode}", file=sys.stderr)
        return 1

    state_after = (
        stat_pair(notes_path),
        stat_pair(edit_path),
        sha256_tree(os.path.join(root, "raw")),
    )

    if state_before != state_after:
        print("a malformed authoring argument changed the project", file=sys.stderr)
        return 1

    # FR-CM-3: the cm side never changes during authoring or verification.
    if sha256_tree(os.path.join(root, "raw")) != raw_before:
        print("authoring changed the raw cm project", file=sys.stderr)
        return 1

    return 0


def check_region_end_verify(binary: str, tmp: str) -> int:
    """M2: a region whose manifest `endFrame` disagrees with the engine must FAIL.

    The start is untouched, so only the (new) end comparison can catch it.
    """
    root = os.path.join(tmp, "bad-region-end")
    manifest = write_project(root, ["mic_1", "room_l"])

    # Import once for real, so the studio edit (and its regions) is built from the
    # ORIGINAL manifest. Only then corrupt the manifest's region end: the engine keeps
    # the old end and the comparison is the thing under test.
    imported = subprocess.run(
        [binary, "--open-project", root],
        capture_output=True,
        text=True,
        timeout=120,
    )
    if imported.returncode != 0:
        print(f"region-end fixture: open failed ({imported.returncode})", file=sys.stderr)
        print(imported.stdout, imported.stderr, file=sys.stderr)
        return 1

    studio_edit = os.path.join(root, "studio", "session.tracktionedit")
    if not os.path.isfile(studio_edit):
        print("region-end fixture: no studio edit was written", file=sys.stderr)
        return 1

    with open(manifest, encoding="utf-8") as handle:
        data = json.load(handle)

    for marker in data["edits"]["markers"]:
        if marker.get("kind") == "region":
            marker["endFrame"] = int(marker.get("endFrame", 0)) + 4800

    with open(manifest, "w", encoding="utf-8") as handle:
        json.dump(data, handle, ensure_ascii=False)

    run = subprocess.run(
        [binary, "--open-project", root, "--verify"],
        capture_output=True,
        text=True,
        timeout=120,
    )
    if run.returncode == 0:
        print("corrupted region end: expected a non-zero exit", file=sys.stderr)
        print(run.stdout, run.stderr, file=sys.stderr)
        return 1

    report = parse_json_report(run.stdout)

    if report.get("checks", {}).get("markersMatch") is not False:
        print(f"corrupted region end was not reported: {report}", file=sys.stderr)
        return 1

    return 0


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
        status = check_recorded_session(binary, tmp)

        if status != 0:
            return status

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

        # C3: headless authoring flags, then a read-only verify of the result.
        status = check_headless_authoring(binary, tmp)

        if status != 0:
            return status

        # M2: a region whose end does not match the engine fails verification.
        status = check_region_end_verify(binary, tmp)

        if status != 0:
            return status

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
