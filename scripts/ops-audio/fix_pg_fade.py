#!/usr/bin/env python3
"""Apply Pre-Gain correction to 3 retained-region sessions preserving all current state/automation."""
from __future__ import annotations
import json, re, shutil, subprocess, hashlib
from pathlib import Path

A = Path(__file__).resolve().parent
S = Path("/Users/mac/concerts")
BIN = "/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio"
FIX = {"rap-061226-1-2": 5.5, "rap-061226-lisa-1-2": 4.5, "rap-061226-lisa-5": 3.5}


def pg_state(pg):
    stem = f"AUPeakLimiter-pg{pg:.2f}".rstrip("0").rstrip(".") + ".json"
    return json.loads((A / "au-states" / stem).read_text())["state"]["base64"]


def verify(slug):
    r = subprocess.run([BIN, "--open-project", str(S / slug), "--verify"], capture_output=True, text=True)
    lines = [l for l in r.stdout.splitlines() if l.strip().startswith("{")]
    return json.loads(lines[-1]) if lines else {"ok": False}


def snap_rev(x):
    return {k: v for k, v in re.findall(r'(\w+)="([^"]+)"', re.search(r'<PLUGIN type="reverb"[^>]*>', x).group(0))
            if k in ("roomSize", "damp", "wet", "dry", "width", "mode")}


def main():
    pgmap = json.loads((A / "pg-map-rap-v2.json").read_text())
    for slug, pg in FIX.items():
        sd = S / slug
        studio = sd / "studio"
        bak = sd / "studio.before-fade-pg"
        if not bak.exists():
            shutil.copytree(studio, bak)
        x0 = (studio / "session.tracktionedit").read_text(encoding="utf-8", errors="replace")
        rev0 = snap_rev(x0)
        scene = json.loads((studio / "mix/regions/1.json").read_text())
        ns = json.loads(json.dumps(scene))
        found = False
        for mp in ns["masterPlugins"]:
            if mp.get("name") == "AUPeakLimiter":
                mp["state"] = pg_state(pg); found = True
        assert found
        doc = {"version": 5, "masterPlugins": ns["masterPlugins"], "scenes": [{"region": 1, "scene": ns}]}
        rp = A / "fade" / f"pgfix-{slug}.json"
        rp.write_text(json.dumps(doc, ensure_ascii=False, indent=1))
        r = subprocess.run([BIN, "--open-project", str(sd), "--apply-mix", str(rp)], capture_output=True, text=True)
        (A / "fade" / f"pgfix-{slug}.log").write_text(r.stdout + r.stderr)
        assert r.returncode == 0, (slug, (r.stdout + r.stderr)[-600:])
        x1 = (studio / "session.tracktionedit").read_text(encoding="utf-8", errors="replace")
        assert snap_rev(x1) == rev0, (slug, "reverb changed", snap_rev(x1), rev0)
        # nothing but master limiter state changed in scene
        sc1 = json.loads((studio / "mix/regions/1.json").read_text())
        assert sc1 == ns, (slug, "scene mismatch")
        d = {k: (scene.get(k), sc1.get(k)) for k in set(scene) | set(sc1) if scene.get(k) != sc1.get(k)}
        assert set(d) == {"masterPlugins"}, (slug, list(d))
        # XML curves reverb same, limiter changed
        for trk in ("mic", "room_l", "room_r"):
            def curve(x):
                m = re.search(r'<TRACK\b[^>]*name="' + trk + r'"[^>]*>(.*?)</TRACK>', x, re.S)
                c = re.search(r'<AUTOMATIONCURVE\b[^>]*paramID="volume"[^>]*>(.*?)</AUTOMATIONCURVE>', m.group(1), re.S)
                return re.findall(r'<POINT[^>]*>', c.group(1)) if c else None
            assert curve(x1) == curve(x0), (slug, trk, "curve changed")
        v = verify(slug)
        assert v.get("ok"), (slug, v)
        pgmap["regions"][f"{slug}|R1"] = pg
        print(slug, "pg ->", pg, "verify", v.get("ok"), "reverb/curves ok", flush=True)
    (A / "pg-map-rap-fade.json").write_text(json.dumps(pgmap, ensure_ascii=False, indent=1))
    print("pg-map-rap-fade written")

if __name__ == "__main__":
    main()
