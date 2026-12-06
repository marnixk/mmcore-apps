"""Drive-copy hook for Ricochet smoke shots.

The headless harness drains its script during the fire frame, so a shot taken
on the first present is still the launcher. Stepping the real swarm forward
before that present records a mid-volley frame. Published sources are untouched.

TH_NAME=1 instead ends the round immediately so the name-entry dialog can be shot.

TH_PROBE=1 runs the ball physics probe (hooks/ricochet_probe.inc) as soon as play
starts and logs to C:/balllog.txt: launch vector and time of every ball, first
contact against the aim arc, block hits against HP decrements, balls landed, and
a physics timing. Lines starting with ? fail the run.
"""
from __future__ import annotations

import os


def _patch_physics(game_dir: str) -> None:
    """Probe taps in phy.spawn and phy.kill (launch vector and first event per ball)."""
    path = os.path.join(game_dir, "includes", "physics.inc")
    with open(path, encoding="utf-8") as fh:
        text = fh.read()
    taps = [
        ("  if i < GHOST then bal.n = bal.n + 1\nend sub\n",
         "  if i < GHOST then bal.n = bal.n + 1\n  if i < GHOST then pb.spawned(i)\nend sub\n"),
        ("sub phy.kill(i)\n  if not bal.on(i) then exit sub\n",
         "sub phy.kill(i)\n  if not bal.on(i) then exit sub\n  pb.killed(i)\n"),
    ]
    for old, new in taps:
        if old not in text:
            raise SystemExit(f"ricochet hook: physics tap not found in {path}")
        text = text.replace(old, new, 1)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)


def _skip_title(game_dir: str) -> None:
    path = os.path.join(game_dir, "main.bas")
    with open(path, encoding="utf-8") as fh:
        text = fh.read()
    old = "  menuPick = intro.run()\n"
    if old not in text:
        raise SystemExit(f"ricochet hook: menu pattern not found in {path}")
    text = text.replace(old, "  menuPick = MENU_START\n", 1)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)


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
        if flags.get("TH_PROBE") == "1":
            # ball physics probe (tools/gametest/probe.sh, run per mode by smoke.sh). Straight
            # from boot into the game, probe, END: no harness, so no script-step budget.
            new = "sub gm.play()\n  local pk\n  gm.ballProbe()\n  end\n  gm.handlers(TRUE)\n"
            _skip_title(game_dir)
        else:
            new = "sub gm.play()\n  local pk\n  gm.aimProbe()\n  gm.handlers(TRUE)\n"
        if old not in text:
            raise SystemExit(f"ricochet hook: play pattern not found in {path}")
        text = text.replace(old, new, 1)
        probe = os.path.join(os.path.dirname(os.path.abspath(__file__)), "ricochet_probe.inc")
        with open(probe, encoding="utf-8") as fh:
            text += "\n" + fh.read()
        _patch_physics(game_dir)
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
