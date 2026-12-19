"""Test hook for games/santasleigh.

TH_PROBE=1 runs the deterministic logic & layout probe (hooks/santasleigh_probe.inc)
and logs to C:/santasleighlog.txt. Lines starting with ? fail the run.
"""
from __future__ import annotations

import os


def apply(game_dir: str, extra: str = "") -> None:
    tokens = set((extra or "").split())
    if "TH_PROBE=1" not in tokens:
        return
    src_inc = os.path.join(os.path.dirname(os.path.abspath(__file__)), "santasleigh_probe.inc")
    dst_inc = os.path.join(game_dir, "includes", "santasleigh_probe.inc")
    with open(src_inc, encoding="utf-8") as fh:
        inc_text = fh.read()
    with open(dst_inc, "w", encoding="utf-8") as fh:
        fh.write(inc_text)

    main_path = os.path.join(game_dir, "main.bas")
    with open(main_path, encoding="utf-8") as fh:
        text = fh.read()
    marker = '#include "includes/intro.inc"\n'
    if marker not in text:
        raise SystemExit(f"santasleigh hook: marker not found in {main_path}")
    text = text.replace(marker, marker + '#include "includes/santasleigh_probe.inc"\n', 1)

    loop_marker = "do\n  menuPick = intro.run()\n"
    if loop_marker not in text:
        raise SystemExit(f"santasleigh hook: menu loop not found in {main_path}")
    text = text.replace(loop_marker, "pb.run()\nscr.restore()\nend\n" + loop_marker, 1)
    with open(main_path, "w", encoding="utf-8") as fh:
        fh.write(text)
