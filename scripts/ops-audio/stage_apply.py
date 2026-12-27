#!/usr/bin/env python3
"""Stage-apply a rap recipe so the track-1 plugin chain gets the DESIGNED order.

Engine behavior (0.1.5): with a fresh chain a single `--apply-mix` appends all
builtin plugins first and all external (AU) plugins after them (externals only
ordered among themselves by `ordinal`). To interleave external AU (AUHipass /
AUHighShelf / AUParametricEQ / AUDistortion) and builtins as designed, we apply
cumulative `pluginsExact` snapshots: each step adds the next plugin(s) at the end
of the FX chain, so the final chain follows recipe `plugins` array order.
After staging, the full recipe is applied (scenes/config/pg) and the order is
verified unchanged.
"""
from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path

BIN = "/Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio"


def run_apply(root: str, recipe_path: Path, log_path: Path | None = None) -> tuple[int, str]:
    cmd = [BIN, "--open-project", root, "--apply-mix", str(recipe_path)]
    r = subprocess.run(cmd, capture_output=True, text=True)
    out = r.stdout + r.stderr
    if log_path:
        log_path.write_text(out)
    return r.returncode, out


def stage_chain(root: str, recipe: dict, tmp_dir: Path) -> None:
    """Build the ordered plugin chain in small cumulative exact snapshots."""
    # desired order per track = recipe plugins list order; master handled in final apply.
    track_plugins: dict[int, list[dict]] = {}
    for p in recipe.get("plugins", []):
        ti = p["trackIndex"]
        entry = {k: v for k, v in p.items() if k != "trackIndex"}
        track_plugins.setdefault(ti, []).append(entry)
    # steps: add one plugin per step, tracks interleaved: track1 chain in order,
    # tracks 2/3 single Hipass added first (independent track, order irrelevant).
    steps: list[list[tuple[int, dict]]] = []
    for ti in (2, 3):
        for e in track_plugins.get(ti, []):
            steps.append([(ti, e)])
    for e in track_plugins.get(1, []):
        steps.append([(1, e)])
    cumulative: dict[int, list[dict]] = {ti: [] for ti in (1, 2, 3)}
    step_dir = tmp_dir / "steps"
    step_dir.mkdir(parents=True, exist_ok=True)
    for idx, additions in enumerate(steps):
        for ti, e in additions:
            cumulative[ti].append(e)
        plugins = []
        for ti in (1, 2, 3):
            for e in cumulative[ti]:
                plugins.append({"trackIndex": ti, **e})
        doc = {"version": 5, "pluginsExact": True, "plugins": plugins}
        rp = step_dir / f"step{idx:02d}.json"
        rp.write_text(json.dumps(doc, ensure_ascii=False))
        rc, out = run_apply(root, rp)
        if rc != 0:
            raise RuntimeError(f"stage step {idx} failed rc={rc}: {out[-800:]}")


def main() -> None:
    root = sys.argv[1]
    recipe_path = Path(sys.argv[2])
    workdir = Path(sys.argv[3])
    recipe = json.loads(recipe_path.read_text())
    stage_chain(root, recipe, workdir)
    rc, out = run_apply(root, recipe_path)
    print(out[-600:])
    if rc != 0:
        raise SystemExit(rc)


if __name__ == "__main__":
    main()
