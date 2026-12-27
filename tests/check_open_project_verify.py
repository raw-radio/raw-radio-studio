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

import glob
import hashlib
import json
import math
import os
import struct
import subprocess
import sys
import tempfile
import wave


def write_mono_wav(path: str, seconds: float = 0.1, sample_rate: int = 48000,
                   sine: bool = False) -> None:
    os.makedirs(os.path.dirname(path), exist_ok=True)
    frames = int(seconds * sample_rate)
    with wave.open(path, "wb") as handle:
        handle.setnchannels(1)
        handle.setsampwidth(3)  # 24-bit, the cm format
        handle.setframerate(sample_rate)

        if not sine:
            handle.writeframes(struct.pack("<i", 0)[:3] * frames)
            return

        data = bytearray()
        for index in range(frames):
            sample = int(0.25 * 8388607 * math.sin(2.0 * math.pi * 440.0 * index / sample_rate))
            data += struct.pack("<i", sample)[:3]
        handle.writeframes(bytes(data))


def write_project(root: str, roles, frames: int = 4800, sine: bool = False) -> str:
    tracks = os.path.join(root, "raw", "tracks")
    os.makedirs(tracks, exist_ok=True)

    channels = []
    files = []

    for index, role in enumerate(roles, start=1):
        filename = f"{index:02d}_{role}.wav"
        write_mono_wav(os.path.join(tracks, filename), seconds=frames / 48000.0, sine=sine)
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
                "frames": frames,
                "bytes": frames * 3,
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


def wav_rms(path: str) -> float:
    with wave.open(path, "rb") as handle:
        frames = handle.getnframes()
        data = handle.readframes(frames)

    count = len(data) // 3
    total = 0.0

    for index in range(count):
        value = int.from_bytes(data[index * 3:index * 3 + 3], "little", signed=True)
        total += float(value) * float(value)

    return math.sqrt(total / max(1, count))


def check_mix_scenes(binary: str, tmp: str) -> int:
    """CLI smoke for region mix scenes: `--apply-mix` saves `scenes[]` (Edit +
    audit copy, base untouched), `--export-regions` applies the scene, `--no-scenes`
    ignores it."""
    root = os.path.join(tmp, "mix-scenes-project")
    write_project(root, ["mic_1"], frames=24000, sine=True)
    raw_before = sha256_tree(os.path.join(root, "raw"))

    mix_path = os.path.join(tmp, "mix-scenes.json")
    with open(mix_path, "w", encoding="utf-8") as handle:
        json.dump({
            "version": 1,
            "tracks": [{"index": 1, "gainDb": 0.0}],
            "scenes": [{
                "region": 1,
                "scene": {"version": 1, "tracks": [{"index": 1, "gainDb": -12.0}]},
            }],
        }, handle)

    applied = subprocess.run(
        [binary, "--open-project", root, "--apply-mix", mix_path],
        capture_output=True,
        text=True,
        timeout=120,
    )
    if applied.returncode != 0:
        print(f"mix scenes: --apply-mix expected exit 0, got {applied.returncode}", file=sys.stderr)
        print(applied.stdout, applied.stderr, file=sys.stderr)
        return 1
    if "mix scenes saved: 1" not in applied.stdout:
        print("mix scenes: --apply-mix did not save the scene", file=sys.stderr)
        print(applied.stdout, applied.stderr, file=sys.stderr)
        return 1

    studio = os.path.join(root, "studio")
    edit_path = os.path.join(studio, "session.tracktionedit")
    audit_dir = os.path.join(studio, "mix", "regions")

    if not os.path.isfile(edit_path):
        print("mix scenes: no studio edit after --apply-mix", file=sys.stderr)
        return 1

    with open(edit_path, encoding="utf-8") as handle:
        edit_text = handle.read()

    if "rrsMixScenes" not in edit_text or "-12" not in edit_text:
        print("mix scenes: scene not stored in the Edit", file=sys.stderr)
        return 1

    audit_files = sorted(glob.glob(os.path.join(audit_dir, "*.json")))

    if len(audit_files) != 1:
        print(f"mix scenes: expected 1 audit file, got {audit_files}", file=sys.stderr)
        return 1

    with open(audit_files[0], encoding="utf-8") as handle:
        audit_scene = json.load(handle)

    if audit_scene.get("version") != 1 or not audit_scene.get("tracks"):
        print(f"mix scenes: unexpected audit recipe {audit_scene}", file=sys.stderr)
        return 1

    if sha256_tree(os.path.join(root, "raw")) != raw_before:
        print("mix scenes: --apply-mix changed the raw cm project", file=sys.stderr)
        return 1

    with_scene = subprocess.run(
        [binary, "--open-project", root, "--export-regions", "out-with-scene",
         "--plain-render"],
        capture_output=True,
        text=True,
        timeout=120,
        cwd=tmp,
    )
    if with_scene.returncode != 0:
        print(f"mix scenes: --export-regions expected exit 0, got {with_scene.returncode}",
              file=sys.stderr)
        print(with_scene.stdout, with_scene.stderr, file=sys.stderr)
        return 1
    if "scene:" not in with_scene.stdout:
        print("mix scenes: --export-regions did not report the applied scene", file=sys.stderr)
        print(with_scene.stdout, with_scene.stderr, file=sys.stderr)
        return 1

    reports_with = sorted(glob.glob(os.path.join(tmp, "out-with-scene", "*.report.json")))
    wavs_with = sorted(glob.glob(os.path.join(tmp, "out-with-scene", "*.wav")))

    if len(reports_with) != 1 or len(wavs_with) != 1:
        print(f"mix scenes: expected one rendered region, got {wavs_with} / {reports_with}",
              file=sys.stderr)
        return 1

    with open(reports_with[0], encoding="utf-8") as handle:
        report_with = json.load(handle)

    scene = report_with.get("scene") or {}

    if not scene.get("id") or scene.get("label") != "Song A":
        print(f"mix scenes: report missing scene id/label: {report_with}", file=sys.stderr)
        return 1

    without_scene = subprocess.run(
        [binary, "--open-project", root, "--export-regions", "out-no-scene",
         "--plain-render", "--no-scenes"],
        capture_output=True,
        text=True,
        timeout=120,
        cwd=tmp,
    )
    if without_scene.returncode != 0:
        print(f"mix scenes: --no-scenes expected exit 0, got {without_scene.returncode}",
              file=sys.stderr)
        print(without_scene.stdout, without_scene.stderr, file=sys.stderr)
        return 1
    if "scene:" in without_scene.stdout:
        print("mix scenes: --no-scenes still reported a scene", file=sys.stderr)
        print(without_scene.stdout, file=sys.stderr)
        return 1

    reports_without = sorted(glob.glob(os.path.join(tmp, "out-no-scene", "*.report.json")))
    wavs_without = sorted(glob.glob(os.path.join(tmp, "out-no-scene", "*.wav")))

    if len(reports_without) != 1 or len(wavs_without) != 1:
        print(f"mix scenes: expected one --no-scenes render, got {wavs_without}",
              file=sys.stderr)
        return 1

    with open(reports_without[0], encoding="utf-8") as handle:
        report_without = json.load(handle)

    if "scene" in report_without:
        print(f"mix scenes: --no-scenes report carried a scene: {report_without}", file=sys.stderr)
        return 1

    rms_with = wav_rms(wavs_with[0])
    rms_without = wav_rms(wavs_without[0])

    if rms_without <= 0.0 or rms_with >= rms_without * 0.5:
        print(f"mix scenes: scene did not lower the render (with={rms_with}, without={rms_without})",
              file=sys.stderr)
        return 1

    # `--export-stems --region` applies the scene too (and prints it), while
    # `--no-scenes` ignores it.
    stems_with = subprocess.run(
        [binary, "--open-project", root, "--export-stems", "stems-with", "--region", "1"],
        capture_output=True,
        text=True,
        timeout=180,
        cwd=tmp,
    )
    if stems_with.returncode != 0 or "scene:" not in stems_with.stdout:
        print(f"mix scenes: --export-stems with scene failed ({stems_with.returncode})",
              file=sys.stderr)
        print(stems_with.stdout, stems_with.stderr, file=sys.stderr)
        return 1

    stems_without = subprocess.run(
        [binary, "--open-project", root, "--export-stems", "stems-without", "--region", "1",
         "--no-scenes"],
        capture_output=True,
        text=True,
        timeout=180,
        cwd=tmp,
    )
    if stems_without.returncode != 0 or "scene:" in stems_without.stdout:
        print(f"mix scenes: --export-stems --no-scenes failed ({stems_without.returncode})",
              file=sys.stderr)
        print(stems_without.stdout, stems_without.stderr, file=sys.stderr)
        return 1

    stem_with = sorted(glob.glob(os.path.join(tmp, "stems-with", "*.wav")))
    stem_without = sorted(glob.glob(os.path.join(tmp, "stems-without", "*.wav")))

    if len(stem_with) != 1 or len(stem_without) != 1:
        print(f"mix scenes: unexpected stems files {stem_with} / {stem_without}",
              file=sys.stderr)
        return 1

    if wav_rms(stem_with[0]) >= wav_rms(stem_without[0]) * 0.5:
        print("mix scenes: stems scene did not lower the stem",
              file=sys.stderr)
        return 1

    return 0


def strip_generated_at(document: dict) -> dict:
    copy = dict(document)
    copy["generatedAt"] = "X"
    return copy


def check_mentor_context(binary: str, tmp: str) -> int:
    """R7-1 (FR-MM-16): `--open-project <dir> --export-context [<file>]`.

    Read-only export of `studio/mentor/context.json`: valid schema v1, no studio
    edit/notes written, `raw/` and `record.json` untouched, repeatable except
    `generatedAt`, custom destination honoured, and the standalone-mode usage
    errors exit 2.
    """
    root = os.path.join(tmp, "mentor-project")
    write_project(root, ["mic_1", "room_l"], frames=4800)
    raw_before = sha256_tree(os.path.join(root, "raw"))
    record_path = os.path.join(root, "raw", "recording.json")
    record_before = stat_pair(record_path)

    exported = subprocess.run(
        [binary, "--open-project", root, "--export-context"],
        capture_output=True,
        text=True,
        timeout=120,
    )
    if exported.returncode != 0:
        print(f"mentor context: expected exit 0, got {exported.returncode}", file=sys.stderr)
        print(exported.stdout, exported.stderr, file=sys.stderr)
        return 1
    if "context exported:" not in exported.stdout:
        print("mentor context: no 'context exported:' line", file=sys.stderr)
        print(exported.stdout, exported.stderr, file=sys.stderr)
        return 1

    studio = os.path.join(root, "studio")
    context_path = os.path.join(studio, "mentor", "context.json")
    if not os.path.isfile(context_path):
        print(f"mentor context: missing {context_path}", file=sys.stderr)
        return 1

    # Read-only like --verify: no studio edit and no notes sidecar are created.
    for unexpected in ("session.tracktionedit", "notes.json"):
        if os.path.exists(os.path.join(studio, unexpected)):
            print(f"mentor context: --export-context wrote studio/{unexpected}", file=sys.stderr)
            return 1

    with open(context_path, encoding="utf-8") as handle:
        first = json.load(handle)

    checks = []
    if first.get("schemaVersion") != 1:
        checks.append(f"schemaVersion={first.get('schemaVersion')!r}")
    if not isinstance(first.get("generatedAt"), str) or not first["generatedAt"].endswith("Z"):
        checks.append(f"generatedAt={first.get('generatedAt')!r}")
    if (first.get("tool") or {}).get("name") != "raw-radio-studio":
        checks.append("tool.name")
    session = first.get("session") or {}
    for key, expected in (
        ("slug", "ctest-project"),
        ("root", "."),
        ("editFile", "studio/session.tracktionedit"),
        ("studioDir", "studio"),
        ("sampleRate", 48000),
        ("channels", 2),
        ("source", "concert-project"),
    ):
        if session.get(key) != expected:
            checks.append(f"session.{key}={session.get(key)!r} (expected {expected!r})")
    tracks = first.get("tracks") or []
    if len(tracks) != 2 or [t.get("index") for t in tracks] != [1, 2]:
        checks.append(f"tracks={tracks}")
    elif not all(isinstance(t.get("plugins"), list) for t in tracks):
        checks.append("tracks[].plugins missing")
    master = first.get("master") or {}
    if not isinstance(master.get("plugins"), list) or "masteringTargets" not in master:
        checks.append("master block incomplete")
    regions = first.get("regions") or []
    if len(regions) != 1 or regions[0].get("label") != "Song A":
        checks.append(f"regions={regions}")
    markers = first.get("markers") or []
    if len(markers) != 1 or markers[0].get("label") != "Start":
        checks.append(f"markers={markers}")
    if first.get("metrics") != []:
        checks.append(f"metrics={first.get('metrics')!r}")
    guide = first.get("guide") or {}
    if guide.get("path") != "docs/MIXING_GUIDE.md" or len(str(guide.get("sha256", ""))) != 64:
        checks.append(f"guide={guide}")
    if checks:
        print(f"mentor context: unexpected content: {'; '.join(checks)}", file=sys.stderr)
        return 1

    verifier = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "scripts",
                            "check-mentor-context.py")
    if not os.path.isfile(verifier):
        print(f"mentor context: verifier missing: {verifier}", file=sys.stderr)
        return 1
    verified = subprocess.run([sys.executable, verifier, context_path],
                              capture_output=True, text=True, timeout=60)
    if verified.returncode != 0:
        print("mentor context: verifier failed", file=sys.stderr)
        print(verified.stdout, verified.stderr, file=sys.stderr)
        return 1

    # Repeat: identical except `generatedAt`.
    again = subprocess.run(
        [binary, "--open-project", root, "--export-context"],
        capture_output=True,
        text=True,
        timeout=120,
    )
    if again.returncode != 0:
        print(f"mentor context: repeat expected exit 0, got {again.returncode}", file=sys.stderr)
        print(again.stdout, again.stderr, file=sys.stderr)
        return 1
    with open(context_path, encoding="utf-8") as handle:
        second = json.load(handle)
    if strip_generated_at(first) != strip_generated_at(second):
        print("mentor context: repeat run changed the context (except generatedAt)",
              file=sys.stderr)
        return 1

    # Custom destination (relative to the working directory) is honoured.
    custom = subprocess.run(
        [binary, "--open-project", root, "--export-context", "mentor-custom/ctx.json"],
        capture_output=True,
        text=True,
        timeout=120,
        cwd=tmp,
    )
    custom_path = os.path.join(tmp, "mentor-custom", "ctx.json")
    if custom.returncode != 0 or not os.path.isfile(custom_path):
        print(f"mentor context: custom destination failed ({custom.returncode})",
              file=sys.stderr)
        print(custom.stdout, custom.stderr, file=sys.stderr)
        return 1
    with open(custom_path, encoding="utf-8") as handle:
        custom_doc = json.load(handle)
    if strip_generated_at(custom_doc) != strip_generated_at(first):
        print("mentor context: custom destination differs from the default export",
              file=sys.stderr)
        return 1

    # M3: the guide hash is baked in at configure time and matches the repo doc.
    guide_file = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "docs",
                              "MIXING_GUIDE.md")
    with open(guide_file, "rb") as handle:
        expected_sha = hashlib.sha256(handle.read()).hexdigest()
    if guide["sha256"] != expected_sha:
        print(f"mentor context: guide sha {guide['sha256']!r} != docs {expected_sha!r}",
              file=sys.stderr)
        return 1

    # m7: write error (destination is an existing directory) → exit 1 and the
    # previous context file is left intact.
    with open(context_path, "rb") as handle:
        context_before_failure = handle.read()
    dir_destination = os.path.join(tmp, "mentor-dir-as-file")
    os.makedirs(dir_destination, exist_ok=True)
    failed_write = subprocess.run(
        [binary, "--open-project", root, "--export-context", "mentor-dir-as-file"],
        capture_output=True,
        text=True,
        timeout=120,
        cwd=tmp,
    )
    if failed_write.returncode != 1:
        print(f"mentor context: unwritable destination expected exit 1, got "
              f"{failed_write.returncode}", file=sys.stderr)
        print(failed_write.stdout, failed_write.stderr, file=sys.stderr)
        return 1
    with open(context_path, "rb") as handle:
        if handle.read() != context_before_failure:
            print("mentor context: failed write corrupted the previous context",
                  file=sys.stderr)
            return 1

    # m7: writing into the read-only source (raw/) is refused before opening.
    into_raw = subprocess.run(
        [binary, "--open-project", root, "--export-context",
         os.path.join(root, "raw", "ctx.json")],
        capture_output=True,
        text=True,
        timeout=120,
    )
    if into_raw.returncode != 2:
        print(f"mentor context: --export-context raw/... expected exit 2, got "
              f"{into_raw.returncode}", file=sys.stderr)
        print(into_raw.stdout, into_raw.stderr, file=sys.stderr)
        return 1
    if os.path.exists(os.path.join(root, "raw", "ctx.json")):
        print("mentor context: wrote into raw/", file=sys.stderr)
        return 1

    # Read-only: raw/ and record.json are unchanged; nothing else appeared outside studio/.
    if sha256_tree(os.path.join(root, "raw")) != raw_before:
        print("mentor context: --export-context changed raw/", file=sys.stderr)
        return 1
    if stat_pair(record_path) != record_before:
        print("mentor context: --export-context changed record.json", file=sys.stderr)
        return 1

    # Standalone mode: without --open-project, mixed with another mode or an early
    # headless flag (`--list-plugins`, `--measure`, `--version`, …) → exit 2.
    for bad_args, label in (
        (["--export-context"], "no --open-project"),
        (["--open-project", root, "--verify", "--export-context"], "--verify"),
        (["--open-project", root, "--export-context", "--apply-mix", "mix.json"], "--apply-mix"),
        (["--open-project", root, "--export-context", "--plain-render"], "render flag"),
        (["--open-project", root, "--export-context", "--list-plugins"], "--list-plugins"),
        (["--open-project", root, "--export-context", "--measure", "x.wav"], "--measure"),
        (["--open-project", root, "--export-context", "--list-devices"], "--list-devices"),
        (["--open-project", root, "--export-context", "--selftest-concert-session", "x"],
         "--selftest-concert-session"),
        (["--open-project", root, "--export-context", "--version"], "--version"),
    ):
        bad = subprocess.run([binary] + bad_args, capture_output=True, text=True, timeout=120)
        if bad.returncode != 2:
            print(f"mentor context: {label} expected exit 2, got {bad.returncode}",
                  file=sys.stderr)
            print(bad.stdout, bad.stderr, file=sys.stderr)
            return 1

    # M1/M4: buses/sends exported after a mix recipe (cue returns excluded from
    # tracks[], canonical code-point order "Bus 10" < "Bus 2"); re-export over the
    # existing saved edit stays read-only, and the verifier accepts the document.
    mix_path = os.path.join(tmp, "mentor-buses.json")
    with open(mix_path, "w", encoding="utf-8") as handle:
        json.dump({
            "version": 1,
            "buses": [
                {"name": "Bus 2", "returnGainDb": -6.0},
                {"name": "Bus 10", "returnGainDb": -6.0},
            ],
            "sends": [
                {"trackIndex": 1, "bus": "Bus 10", "levelDb": -10.0, "enabled": True},
            ],
        }, handle)

    applied = subprocess.run(
        [binary, "--open-project", root, "--apply-mix", mix_path],
        capture_output=True,
        text=True,
        timeout=120,
    )
    if applied.returncode != 0:
        print(f"mentor context: --apply-mix buses failed ({applied.returncode})",
              file=sys.stderr)
        print(applied.stdout, applied.stderr, file=sys.stderr)
        return 1

    edit_path = os.path.join(studio, "session.tracktionedit")
    notes_path = os.path.join(studio, "notes.json")
    edit_before = stat_pair(edit_path)
    notes_before = stat_pair(notes_path) if os.path.exists(notes_path) else None

    reexported = subprocess.run(
        [binary, "--open-project", root, "--export-context"],
        capture_output=True,
        text=True,
        timeout=120,
    )
    if reexported.returncode != 0:
        print(f"mentor context: re-export over saved edit failed ({reexported.returncode})",
              file=sys.stderr)
        print(reexported.stdout, reexported.stderr, file=sys.stderr)
        return 1

    if stat_pair(edit_path) != edit_before or (
            (stat_pair(notes_path) if os.path.exists(notes_path) else None) != notes_before):
        print("mentor context: re-export changed the studio edit/notes", file=sys.stderr)
        return 1

    with open(context_path, encoding="utf-8") as handle:
        with_buses = json.load(handle)

    bus_names = [bus.get("name") for bus in with_buses.get("buses", [])]
    if bus_names != ["Bus 10", "Bus 2"]:
        print(f"mentor context: buses order/content unexpected: {bus_names}", file=sys.stderr)
        return 1
    if len(with_buses.get("tracks", [])) != 2:
        print(f"mentor context: cue return tracks leaked into tracks[]: "
              f"{with_buses.get('tracks')}", file=sys.stderr)
        return 1
    sends_out = with_buses.get("sends", [])
    if len(sends_out) != 1 or sends_out[0].get("bus") != "Bus 10" \
            or sends_out[0].get("trackIndex") != 1:
        print(f"mentor context: sends unexpected: {sends_out}", file=sys.stderr)
        return 1

    verified_again = subprocess.run([sys.executable, verifier, context_path],
                                    capture_output=True, text=True, timeout=60)
    if verified_again.returncode != 0:
        print("mentor context: verifier rejected the buses/sends export", file=sys.stderr)
        print(verified_again.stdout, verified_again.stderr, file=sys.stderr)
        return 1

    if sha256_tree(os.path.join(root, "raw")) != raw_before:
        print("mentor context: buses export changed raw/", file=sys.stderr)
        return 1
    if stat_pair(record_path) != record_before:
        print("mentor context: buses export changed record.json", file=sys.stderr)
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



def parse_id3v23(path: str):
    """Minimal ID3v2.3 reader for the MP3 export CLI checks: returns a dict of
    frame id -> decoded text, or None when no ID3v2.3 tag is present."""
    with open(path, "rb") as handle:
        data = handle.read()

    if len(data) < 10 or data[:3] != b"ID3" or data[3] != 3:
        return None

    size = ((data[6] & 0x7F) << 21) | ((data[7] & 0x7F) << 14) | ((data[8] & 0x7F) << 7) | (data[9] & 0x7F)
    pos = 10
    end = 10 + size
    frames = {}

    def decode(enc: int, raw: bytes) -> str:
        if enc in (1, 2):
            text = raw
            if text[:2] in (b"\xff\xfe", b"\xfe\xff"):
                text = text[2:]
            return text.decode("utf-16-le" if enc == 1 else "utf-16-be", errors="replace").rstrip("\x00")

        return raw.decode("latin-1").rstrip("\x00")

    while pos + 10 <= end:
        fid = data[pos:pos + 4].decode("ascii")
        # ID3v2.3: frame sizes are plain 32-bit big-endian (only the tag
        # header size at offset 6 is synchsafe).
        length = int.from_bytes(data[pos + 4:pos + 8], "big")
        payload = data[pos + 10:pos + 10 + length]

        if fid == "COMM" and len(payload) >= 4:
            enc = payload[0]
            cursor = 4
            if enc in (0, 3):
                while cursor < len(payload) and payload[cursor] != 0:
                    cursor += 1
                cursor += 1
            else:
                while cursor + 1 < len(payload) and payload[cursor:cursor + 2] != b"\x00\x00":
                    cursor += 2
                cursor += 2
            frames[fid] = decode(enc, payload[cursor:])
        elif payload:
            frames[fid] = decode(payload[0], payload[1:])

        pos += 10 + length

    return frames


def check_mp3_export(binary: str, tmp: str) -> int:
    """Owner request: MP3 320 kbps CBR companion next to mix exports (on by
    default; `--no-mp3`; `--mp3`; `--mp3-tags` overrides; report `mp3` block)."""
    root = os.path.join(tmp, "mp3-export-project")
    write_project(root, ["mic_1"], frames=24000, sine=True)

    def run(*args):
        return subprocess.run(
            [binary, "--open-project", root, *args],
            capture_output=True,
            text=True,
            timeout=180,
            cwd=tmp,
        )

    # 1. --export-session with --mp3-tags: WAV + MP3 + report, tags applied.
    res = run("--export-session", "mp3-out/session.wav",
              "--mp3-tags",
              json.dumps({"title": "Session Title", "artist": "CLI Band", "year": "2026"}))
    if res.returncode != 0:
        print(f"mp3 export: --export-session failed ({res.returncode})", file=sys.stderr)
        print(res.stdout, res.stderr, file=sys.stderr)
        return 1

    wav_path = os.path.join(tmp, "mp3-out", "session.wav")
    mp3_path = os.path.join(tmp, "mp3-out", "session.mp3")
    report_path = os.path.join(tmp, "mp3-out", "session.report.json")

    for path in (wav_path, mp3_path, report_path):
        if not os.path.isfile(path):
            print(f"mp3 export: missing {path}", file=sys.stderr)
            return 1

    with open(report_path, encoding="utf-8") as handle:
        report = json.load(handle)

    block = report.get("mp3") or {}
    if block.get("file") != mp3_path:
        print(f"mp3 export: report file mismatch: {block}", file=sys.stderr)
        return 1
    if block.get("bitrateKbps") != 320 or block.get("cbr") is not True:
        print(f"mp3 export: not 320 CBR: {block}", file=sys.stderr)
        return 1
    if block.get("tagVersion") != "ID3v2.3" or block.get("sampleRate") != 48000 or block.get("channels") != 2:
        print(f"mp3 export: unexpected format block: {block}", file=sys.stderr)
        return 1
    if block.get("sizeBytes") != os.path.getsize(mp3_path):
        print(f"mp3 export: size mismatch: {block}", file=sys.stderr)
        return 1
    measured = block.get("measured") or {}
    if measured.get("valid") is not True or not isinstance(measured.get("integratedLufs"), (int, float)):
        print(f"mp3 export: missing decoded measurement: {block}", file=sys.stderr)
        return 1
    if not isinstance(block.get("truePeakOverCeilingDb"), (int, float)):
        print(f"mp3 export: missing truePeakOverCeilingDb: {block}", file=sys.stderr)
        return 1

    tags = parse_id3v23(mp3_path)
    if tags is None:
        print("mp3 export: no ID3v2.3 tag in MP3", file=sys.stderr)
        return 1
    if tags.get("TIT2") != "Session Title" or tags.get("TPE1") != "CLI Band" or tags.get("TYER") != "2026":
        print(f"mp3 export: tag override mismatch: {tags}", file=sys.stderr)
        return 1
    if tags.get("TRCK") != "1/1":
        print(f"mp3 export: whole-session track must be 1/1: {tags}", file=sys.stderr)
        return 1

    # 2. Default (no flag): MP3 is written; title falls back to the WAV stem.
    res = run("--export-session", "mp3-default/default.wav")
    if res.returncode != 0:
        print("mp3 export: default session export failed", file=sys.stderr)
        return 1
    default_mp3 = os.path.join(tmp, "mp3-default", "default.mp3")
    if not os.path.isfile(default_mp3):
        print("mp3 export: default did not write the MP3 companion", file=sys.stderr)
        return 1
    default_tags = parse_id3v23(default_mp3)
    if default_tags is None or default_tags.get("TIT2") != "default":
        print(f"mp3 export: default title must be the WAV stem: {default_tags}", file=sys.stderr)
        return 1
    with open(os.path.join(tmp, "mp3-default", "default.report.json"), encoding="utf-8") as handle:
        if not (json.load(handle).get("mp3")):
            print("mp3 export: default report has no mp3 block", file=sys.stderr)
            return 1

    # 3. --no-mp3: WAV-only, report byte-compatible (no mp3 key).
    res = run("--export-session", "mp3-plain/plain.wav", "--no-mp3")
    if res.returncode != 0:
        print("mp3 export: --no-mp3 session export failed", file=sys.stderr)
        return 1
    if os.path.exists(os.path.join(tmp, "mp3-plain", "plain.mp3")):
        print("mp3 export: --no-mp3 still wrote an MP3", file=sys.stderr)
        return 1
    with open(os.path.join(tmp, "mp3-plain", "plain.report.json"), encoding="utf-8") as handle:
        plain_report = json.load(handle)
    if "mp3" in plain_report:
        print(f"mp3 export: --no-mp3 report carries an mp3 block: {plain_report}", file=sys.stderr)
        return 1

    # 4. Regions: default WAV+MP3, --no-mp3 WAV-only; region title = label, track NN/total.
    for folder, expect_mp3 in (("mp3-regions", True), ("mp3-regions-off", False)):
        args = ["--export-regions", folder]
        if not expect_mp3:
            args.append("--no-mp3")
        res = run(*args)
        if res.returncode != 0:
            print(f"mp3 export: {folder} failed ({res.returncode})", file=sys.stderr)
            print(res.stdout, res.stderr, file=sys.stderr)
            return 1
        wavs = sorted(glob.glob(os.path.join(tmp, folder, "*.wav")))
        mp3s = sorted(glob.glob(os.path.join(tmp, folder, "*.mp3")))
        if len(wavs) != 1 or len(mp3s) != (1 if expect_mp3 else 0):
            print(f"mp3 export: {folder} unexpected files {wavs} / {mp3s}", file=sys.stderr)
            return 1
        if expect_mp3:
            if os.path.basename(mp3s[0])[:-4] != os.path.basename(wavs[0])[:-4]:
                print(f"mp3 export: WAV/MP3 base names differ: {wavs} / {mp3s}", file=sys.stderr)
                return 1
            region_tags = parse_id3v23(mp3s[0])
            if region_tags is None or region_tags.get("TIT2") != "Song A" or region_tags.get("TRCK") != "1/1":
                print(f"mp3 export: region tag mismatch: {region_tags}", file=sys.stderr)
                return 1

    # 5. Stems stay WAV-only even with MP3 enabled.
    res = run("--export-stems", "mp3-stems", "--region", "1")
    if res.returncode != 0:
        print("mp3 export: --export-stems failed", file=sys.stderr)
        return 1
    if glob.glob(os.path.join(tmp, "mp3-stems", "*.mp3")):
        print("mp3 export: stems wrote an MP3", file=sys.stderr)
        return 1

    # 6. Usage errors (exit 2, before any render).
    bad_cases = [
        (["--export-session", "bad/c1.wav", "--mp3", "--no-mp3"], "conflict"),
        (["--export-session", "bad/c2.wav", "--no-mp3", "--mp3"], "conflict"),
        (["--export-session", "bad/c3.wav", "--mp3-tags", "{oops"], "bad json"),
        (["--export-session", "bad/c4.wav", "--mp3-tags", "{\"bogus\": \"x\"}"], "unknown key"),
        (["--export-regions", "bad-regions", "--mp3-tags", "{\"title\": \"Nope\"}"], "regions title"),
        (["--verify", "--no-mp3"], "verify + no-mp3"),
        (["--verify", "--mp3-tags", "{}"], "verify + tags"),
        (["--no-mp3"], "no render"),
        (["--mp3-tags", "{\"artist\": \"x\"}"], "tags without render"),
    ]

    for args, label in bad_cases:
        res = run(*args)
        if res.returncode != 2:
            print(f"mp3 export: {label} expected exit 2, got {res.returncode}", file=sys.stderr)
            print(res.stdout, res.stderr, file=sys.stderr)
            return 1

    if os.path.isdir(os.path.join(tmp, "bad")):
        print("mp3 export: usage error still created the output folder", file=sys.stderr)
        return 1

    return 0


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: check_open_project_verify.py <raw-radio-studio binary>", file=sys.stderr)
        return 2

    binary = os.path.abspath(sys.argv[1])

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

        # Region mix scenes CLI smoke: apply-mix saves, export applies, --no-scenes
        # ignores the scene.
        status = check_mix_scenes(binary, tmp)

        if status != 0:
            return status

        # R7-1: mentor context export (read-only, schema, repeatability, usage).
        status = check_mentor_context(binary, tmp)

        if status != 0:
            return status

        status = check_mp3_export(binary, tmp)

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
