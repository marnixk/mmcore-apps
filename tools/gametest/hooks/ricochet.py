"""Drive-copy hook for Ricochet smoke shots.

The headless harness drains its script during the fire frame, so a shot taken
on the first present is still the launcher. Stepping the real swarm forward
before that present records a mid-volley frame. Published sources are untouched.

TH_NAME=1 instead ends the round immediately so the name-entry dialog can be shot.
"""
from __future__ import annotations

import os


def apply(game_dir: str, extra: str) -> None:
    flags = {}
    for kv in extra.split():
        if not kv.strip():
            continue
        key, val = kv.split("=", 1)
        flags[key] = val
    path = os.path.join(game_dir, "includes", "game.inc")
    with open(path, encoding="utf-8") as fh:
        text = fh.read()
    if flags.get("TH_NAME") == "1":
        old = "sub gm.play()\n  local pk\n  gm.handlers(TRUE)\n"
        new = (
            "sub gm.play()\n  local pk\n"
            "  gm.score = 4820\n  gm.level = 4\n  gm.hits = 36\n"
            "  gm.ballsRef = 6\n  gm.over = TRUE\n  exit sub\n"
            "  gm.handlers(TRUE)\n"
        )
    else:
        old = "sub gm.play()\n  local pk\n  gm.handlers(TRUE)\n"
        new = "sub gm.play()\n  local pk\n  gm.aimProbe()\n  gm.handlers(TRUE)\n"
        if old not in text:
            raise SystemExit(f"ricochet hook: play pattern not found in {path}")
        text = text.replace(old, new, 1)
        old = "        phy.fireSwarm()\n        gm.redrawScene()\n        scr.present()\n"
        new = (
            "        phy.fireSwarm()\n"
            "        for pk = 1 to 18\n"
            "          phy.step(56)\n"
            "        next pk\n"
            "        gm.redrawScene()\n        scr.present()\n"
        )
    if old not in text:
        raise SystemExit(f"ricochet hook: pattern not found in {path}")
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text.replace(old, new, 1))
