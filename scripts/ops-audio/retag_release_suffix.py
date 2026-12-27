#!/usr/bin/env python3
"""Append ' (Doob Live 191226)' to every track's title in delivery (WAV INFO, MP3 ID3v2.3, filenames).

WAV: edits only the LIST/INFO INAM sub-chunk in place (all other bytes incl. PCM data untouched).
MP3: splices the ID3v2.3 tag only (replaces TIT2 payload; audio frames untouched byte-for-byte).
report.json files: renamed only (content untouched). measure.json updated for docs regeneration.
"""
from __future__ import annotations

import hashlib
import json
import os
import struct
import subprocess
from pathlib import Path

SESSION = Path("/Users/mac/concerts/concert-19-12-2026-full")
DELIVERY = SESSION / "delivery"
A = Path(__file__).resolve().parent
FFPROBE = "/opt/homebrew/bin/ffprobe"
SUFFIX = " (Doob Live 191226)"


def probe(path: str) -> dict:
    r = subprocess.run([FFPROBE, "-v", "error", "-show_entries",
                        "format=duration,bit_rate:format_tags:stream=codec_name,sample_rate,channels,"
                        "bits_per_sample", "-of", "json", path], capture_output=True, text=True, check=True)
    return json.loads(r.stdout)


def wav_info_edit(src: Path, dst: Path, new_title: str) -> None:
    b = src.read_bytes()
    assert b[:4] == b"RIFF" and b[8:12] == b"WAVE"
    pos = 12
    out = bytearray(b[:12])
    found = False
    while pos < len(b):
        cid = b[pos:pos + 4]
        sz = struct.unpack("<I", b[pos + 4:pos + 8])[0]
        body = b[pos + 8:pos + 8 + sz]
        pad = b"\x00" if sz % 2 else b""
        if cid == b"LIST" and body[:4] == b"INFO":
            # parse INFO subchunks
            subs = []
            off = 4
            i = 0
            while off + 8 <= len(body):
                sid = body[off:off + 4]
                ssz = struct.unpack("<I", body[off + 4:off + 8])[0]
                sdata = body[off + 8:off + 8 + ssz]
                subs.append([sid, sdata])
                off += 8 + ssz + (ssz % 2)
            new_subs = []
            inam_seen = False
            for sid, sdata in subs:
                if sid == b"INAM":
                    payload = new_title.encode("utf-8") + b"\x00"
                    new_subs.append((b"INAM", payload))
                    inam_seen = True
                else:
                    new_subs.append((sid, sdata))
            assert inam_seen, f"INAM not found in {src}"
            newbody = bytearray(b"INFO")
            for sid, payload in new_subs:
                newbody += sid + struct.pack("<I", len(payload)) + payload
                if len(payload) % 2:
                    newbody += b"\x00"
            out += b"LIST" + struct.pack("<I", len(newbody)) + bytes(newbody) + (b"\x00" if len(newbody) % 2 else b"")
            found = True
        else:
            out += cid + struct.pack("<I", sz) + body + pad
        pos += 8 + sz + (sz % 2)
    assert found, f"LIST/INFO chunk not found in {src}"
    # fix RIFF size
    struct.pack_into("<I", out, 4, len(out) - 8)
    dst.write_bytes(bytes(out))


def split_id3(b: bytes) -> tuple[bytes | None, bytes]:
    if b[:3] != b"ID3":
        return None, b
    sz = ((b[6] & 0x7F) << 21) | ((b[7] & 0x7F) << 14) | ((b[8] & 0x7F) << 7) | (b[9] & 0x7F)
    total = 10 + sz + (10 if (b[5] & 0x10) else 0)  # footer for v2.4
    return b[:total], b[total:]


def syncsafe(n: int) -> bytes:
    return bytes([(n >> 21) & 0x7F, (n >> 14) & 0x7F, (n >> 7) & 0x7F, n & 0x7F])


def mp3_id3_edit(src: Path, dst: Path, new_title: str) -> dict:
    b = src.read_bytes()
    tag, audio = split_id3(b)
    assert tag is not None and tag[3] == 3, f"expected ID3v2.3 in {src}"
    flags = tag[5]
    frames_blob = tag[10:len(tag)]
    # parse frames until padding
    off = 0
    frames = []  # (id, flags2, payload)
    while off + 10 <= len(frames_blob):
        fid = frames_blob[off:off + 4]
        if fid == b"\x00\x00\x00\x00":
            break
        fsz = struct.unpack(">I", frames_blob[off + 4:off + 8])[0]
        fflags = frames_blob[off + 8:off + 10]
        payload = frames_blob[off + 10:off + 10 + fsz]
        frames.append((fid, fflags, payload))
        off += 10 + fsz
    padding = len(frames_blob) - off
    new_frames = bytearray()
    tit2_seen = False
    for fid, fflags, payload in frames:
        if fid == b"TIT2":
            enc = payload[:1]
            assert enc == b"\x01", f"unexpected TIT2 encoding {enc!r}"
            body = b"\x01\xff\xfe" + new_title.encode("utf-16-le") + b"\x00\x00"
            new_frames += b"TIT2" + struct.pack(">I", len(body)) + fflags + body
            tit2_seen = True
        else:
            new_frames += fid + struct.pack(">I", len(payload)) + fflags + payload
    assert tit2_seen, "TIT2 not found"
    # keep a 10-byte padding to stay close to the original tag layout
    new_tag_body = bytes(new_frames) + b"\x00" * max(10, padding if padding >= 10 else 10)
    header = b"ID3\x03\x00" + bytes([flags]) + syncsafe(len(new_tag_body))
    new_tag = header + new_tag_body
    dst.write_bytes(new_tag + audio)
    return {
        "old_tag_len": len(tag), "new_tag_len": len(new_tag),
        "audio_len": len(audio),
        "audio_sha256_before": hashlib.sha256(audio).hexdigest(),
        "audio_sha256_after": hashlib.sha256(split_id3(dst.read_bytes())[1]).hexdigest(),
    }


def main() -> None:
    meas = json.loads((A / "measure.json").read_text())
    (A / "measure_before_suffix.json").write_text(json.dumps(meas, ensure_ascii=False, indent=1))
    failures = []
    for r in meas:
        new_title = r["title"] + SUFFIX
        new_base = f"{r['nn']}_{r['artist']} - {new_title}"
        new_wav_name = new_base + ".wav"
        new_mp3_name = new_base + ".mp3"
        new_rep_name = new_base + ".report.json"
        wav_old = DELIVERY / "wav" / r["wav"]
        mp3_old = DELIVERY / "mp3" / r["mp3"]
        rep_old = DELIVERY / "wav" / r["report"]
        wav_new = DELIVERY / "wav" / new_wav_name
        mp3_new = DELIVERY / "mp3" / new_mp3_name
        rep_new = DELIVERY / "wav" / new_rep_name
        assert wav_old.exists() and mp3_old.exists() and rep_old.exists(), r["nn"]
        # --- WAV ---
        pcm_before = wav_data_sha(wav_old)
        dur_before = probe(str(wav_old))["format"]["duration"]
        tmp_wav = wav_new.with_suffix(".wav.tmp")
        wav_info_edit(wav_old, tmp_wav, new_title)
        pcm_after = wav_data_sha(tmp_wav)
        if pcm_before != pcm_after:
            failures.append((r["nn"], "wav pcm changed"))
        p = probe(str(tmp_wav))
        tags = p["format"].get("tags", {})
        exp = dict(r["wav_tags"]); exp["title"] = new_title
        for k, v in exp.items():
            if tags.get(k) != v:
                failures.append((r["nn"], "wav tag", k, tags.get(k), v))
        if p["format"]["duration"] != dur_before:
            failures.append((r["nn"], "wav dur"))
        os.replace(tmp_wav, wav_new)
        os.unlink(wav_old)
        r["wav_old"] = r["wav"]
        r["wav"] = new_wav_name
        r["wav_pcm_sha256"] = pcm_after
        r["wav_tags"] = tags
        # --- MP3 ---
        info = mp3_id3_edit(mp3_old, mp3_new.with_suffix(".mp3.tmp"), new_title)
        if info["audio_sha256_before"] != info["audio_sha256_after"] or info["audio_len"] != info["audio_len"]:
            failures.append((r["nn"], "mp3 audio changed"))
        tmp_mp3 = mp3_new.with_suffix(".mp3.tmp")
        p = probe(str(tmp_mp3))
        mt = p["format"].get("tags", {})
        exp = dict(r["mp3_tags"]); exp["title"] = new_title
        for k, v in exp.items():
            if mt.get(k) != v:
                failures.append((r["nn"], "mp3 tag", k, mt.get(k), v))
        if p["format"]["duration"] != r["mp3_duration"] and abs(float(p["format"]["duration"]) - float(r["mp3_duration"])) > 1e-4:
            failures.append((r["nn"], "mp3 dur", p["format"]["duration"], r["mp3_duration"]))
        if not (319000 <= int(p["format"]["bit_rate"]) <= 321000):
            failures.append((r["nn"], "mp3 bitrate", p["format"]["bit_rate"]))
        os.replace(tmp_mp3, mp3_new)
        os.unlink(mp3_old)
        r["mp3_old"] = r["mp3"]
        r["mp3"] = new_mp3_name
        r["mp3_tags"] = mt
        r["mp3_bitrate"] = int(p["format"]["bit_rate"])
        # --- report.json rename only ---
        os.replace(rep_old, rep_new)
        r["report_old"] = r["report"]
        r["report"] = new_rep_name
        r["title"] = new_title
        print(f"{r['nn']}: {new_wav_name} | mp3 audio sha ok={info['audio_sha256_before']==info['audio_sha256_after']} "
              f"tag {info['old_tag_len']}->{info['new_tag_len']}", flush=True)
    if failures:
        print("FAILURES:", failures)
        raise SystemExit(1)
    (A / "measure.json").write_text(json.dumps(meas, ensure_ascii=False, indent=1))
    print("done; measure.json updated")


def wav_data_sha(path: Path) -> str:
    b = path.read_bytes()
    pos = 12
    h = hashlib.sha256()
    n = 0
    while pos < len(b):
        cid = b[pos:pos + 4]
        sz = struct.unpack("<I", b[pos + 4:pos + 8])[0]
        if cid == b"data":
            h.update(b[pos + 8:pos + 8 + sz])
            n = sz
            break
        pos += 8 + sz + (sz % 2)
    assert n > 0
    return f"{h.hexdigest()}:{n}"


if __name__ == "__main__":
    main()
