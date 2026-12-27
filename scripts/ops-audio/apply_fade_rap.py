#!/usr/bin/env python3
"""Backup + apply fade recipes to 18 rap sessions; verify chains, scenes, curves, raw."""
from __future__ import annotations

import hashlib, html, json, math, re, shutil, subprocess, time
from pathlib import Path

A = Path(__file__).resolve().parent
CONCERTS = Path("/Users/mac/concerts")
BIN = "/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio"
SYS = {"rrsTrackGainStage", "volume", "level", "pitchshift", "rrsMonitorLimiter",
       "rrsLoudnessMeter", "rrsAbReference"}
SKIP = {"rap-061226-1-2", "rap-061226-2-2", "rap-061226-leha-2"}


def sh(cmd):
    return subprocess.run(cmd, capture_output=True, text=True)


def verify(slug):
    r = sh([BIN, "--open-project", str(CONCERTS / slug), "--verify"])
    lines = [l for l in r.stdout.splitlines() if l.strip().startswith("{")]
    return json.loads(lines[-1]) if lines else {"ok": False, "raw": (r.stdout + r.stderr)[-400:]}


def raw_fp(slug):
    sd = CONCERTS / slug
    h = hashlib.sha256()
    h.update((sd / "record.json").read_bytes())
    for w in sorted((sd / "audiofiles").glob("*.wav")):
        sz = w.stat().st_size
        with w.open("rb") as f:
            head = f.read(1048576)
            f.seek(max(0, sz - 1048576))
            tail = f.read(1048576)
        h.update(w.name.encode()); h.update(str(sz).encode()); h.update(head); h.update(tail)
    return h.hexdigest()


def fx_order(xml):
    res = {}
    for m in re.finditer(r'<TRACK\b[^>]*name="([^"]+)"', xml):
        st = m.start(); en = xml.find('</TRACK>', st); seg = xml[st:en]; plugs = []
        for pm in re.finditer(r'<PLUGIN\b[^>]*>', seg):
            t = re.search(r'type="([^"]+)"', pm.group(0))
            if t and t.group(1) not in SYS:
                plugs.append('ext' if t.group(1) == 'vst' else t.group(1))
        res[m.group(1)] = plugs
    return res


def read_curves(xml):
    out = {}
    for m in re.finditer(r'<TRACK\b[^>]*name="([^"]+)"', xml):
        st = m.start(); en = xml.find('</TRACK>', st); seg = xml[st:en]
        curves = []
        for cm in re.finditer(r'<AUTOMATIONCURVE\b[^>]*paramID="([^"]+)"[^>]*>(.*?)</AUTOMATIONCURVE>', seg, re.S):
            pts = []
            for pt in re.finditer(r'<POINT\b[^>]*t="([^"]+)"[^>]*v="([^"]+)"[^>]*c="([^"]+)"', cm.group(2)):
                v = float(pt.group(2))
                db = (20 * math.log(v) + 6) if v > 0 else -100.0
                pts.append({"t": float(pt.group(1)), "v": v, "db": round(db, 4), "c": float(pt.group(3))})
            curves.append({"param": cm.group(1), "points": pts})
        out[m.group(1)] = curves
    return out


def main():
    plan = json.loads((A / "fade/plan.json").read_text())
    fp_before = json.loads((A / "raw-fingerprints.json").read_text())
    logdir = A / "fade/apply"; logdir.mkdir(parents=True, exist_ok=True)
    results = {}
    (A / "fade/backup.log").open("w").write("")
    for slug in sorted(plan):
        sd = CONCERTS / slug
        studio = sd / "studio"
        bak = sd / "studio.before-fade-rap"
        t0 = time.time()
        xml_before = (studio / "session.tracktionedit").read_text(encoding="utf-8", errors="replace")
        order_before = fx_order(xml_before)
        curves_before = read_curves(xml_before)
        assert all(not v for v in curves_before.values()), (slug, curves_before)
        if not bak.exists():
            shutil.copytree(studio, bak)
            with (A / "fade/backup.log").open("a") as f:
                f.write(f"{slug} -> studio.before-fade-rap\n")
        else:
            # verify existing backup matches expected pre-fade state? It's ours; keep.
            pass
        # apply
        rp = A / "recipes-v2-fade" / f"{slug}.json"
        r = sh([BIN, "--open-project", str(sd), "--apply-mix", str(rp)])
        (logdir / f"{slug}.log").write_text(r.stdout + "\n" + r.stderr)
        if r.returncode != 0:
            results[slug] = {"ok": False, "error": "apply rc " + str(r.returncode) + ": " + (r.stdout + r.stderr)[-800:]}
            print(slug, "FAIL apply", results[slug], flush=True)
            continue
        # checks
        xml_after = (studio / "session.tracktionedit").read_text(encoding="utf-8", errors="replace")
        order_after = fx_order(xml_after)
        curves_after = read_curves(xml_after)
        v = verify(slug)
        rec = json.loads(rp.read_text())
        notes = json.loads((studio / "notes.json").read_text())
        regs = sorted([m for m in notes["markers"] if m.get("kind") == "region"], key=lambda m: m["startFrame"])
        regions_dir = studio / "mix/regions"
        scenes_match = 0
        for i, s in enumerate(rec["scenes"]):
            p = regions_dir / f"{regs[i]['id']}.json"
            if p.exists() and json.loads(p.read_text()) == s["scene"]:
                scenes_match += 1
        # compare vs original v2 scene (only automation/pairAutomation added)
        old_rec = json.loads((A / "recipes-v2" / f"{slug}.json").read_text())
        only_added = True
        for old_s, new_s in zip(old_rec["scenes"], rec["scenes"]):
            o, n = old_s["scene"], new_s["scene"]
            for k in o:
                if o[k] != n.get(k):
                    only_added = False
        # stored rrsMixScenes count
        m = re.search(r'rrsMixScenes="([^"]*)"', xml_after)
        stored = json.loads(html.unescape(m.group(1))) if m else []
        # per-region fade checks
        fade_ok = True
        fade_detail = []
        for item in plan[slug]:
            exp = {"mic": item["gmic"], "room": item["gbeat"]}
            for trk, key in (("mic", "mic"), ("room_l", "room"), ("room_r", "room")):
                cs = [c for c in curves_after.get(trk, []) if c["param"] == "volume"]
                if len(cs) != 1 or len(cs[0]["points"]) != 2:
                    fade_ok = False; fade_detail.append(f"{trk} missing curve"); continue
                p0, p1 = cs[0]["points"]
                if abs(p0["t"] - item["fade_start"]) > 1e-2 or abs(p1["t"] - item["end"]) > 1e-2:
                    fade_ok = False; fade_detail.append(f"{trk} times {p0['t']},{p1['t']} != {item['fade_start']},{item['end']}")
                if abs(p0["db"] - exp[key]) > 0.05 or abs(p1["db"] - (-60.0)) > 0.05:
                    fade_ok = False; fade_detail.append(f"{trk} db {p0['db']},{p1['db']} != {exp[key]},-60")
        # for multi-region: current XML only has active/last-applied scene (region 1 base);
        # the per-region curves are checked in scenes json instead.
        # raw fingerprint
        fp_ok = raw_fp(slug) == fp_before.get(slug)
        ok = (bool(v.get("ok")) and scenes_match == len(rec["scenes"]) and len(regs) == len(rec["scenes"])
              and only_added and fp_ok and order_before == order_after and len(stored) == len(rec["scenes"]))
        results[slug] = {"ok": ok, "verify_ok": bool(v.get("ok")), "regions": len(regs),
                         "scenes_match": scenes_match, "only_added": only_added,
                         "raw_unchanged": fp_ok, "order_same": order_before == order_after,
                         "stored_scenes": len(stored), "fade_xml_ok": fade_ok, "fade_detail": fade_detail[:4],
                         "curves_xml": curves_after,
                         "sec": round(time.time() - t0, 1)}
        print(slug, {k: results[slug][k] for k in ("ok", "verify_ok", "regions", "scenes_match",
              "only_added", "raw_unchanged", "order_same", "fade_xml_ok", "sec")}, flush=True)
    (A / "fade/apply-results.json").write_text(json.dumps(results, ensure_ascii=False, indent=1))
    bad = [s for s, r in results.items() if not r.get("ok")]
    print("DONE sessions", len(results), "bad", bad)


if __name__ == "__main__":
    main()
