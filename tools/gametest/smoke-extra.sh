#!/usr/bin/env bash
# smoke-extra.sh GAME_DIR
# Like smoke.sh, but for modes that are NOT an exact layout size of the game
# (modes-extra.txt): screenshots plus the logic probe in each. Ricochet must stay in
# the current mode and centre its art there (probe log line "PICK host ...").
set -euo pipefail
TDIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$TDIR/../.." && pwd)"
GAME="$(cd "$ROOT" && cd "$1" && pwd)"
name="$(basename "$GAME")"
profile="$TDIR/profiles/$name.body.hs"
summary="$TDIR/out/smoke-extra-$name/summary.txt"
rm -rf "$TDIR/out/smoke-extra-$name"
mkdir -p "$TDIR/out/smoke-extra-$name"
export TMO="${TMO:-120}"
fail=0
while IFS='|' read -r id mode _label; do
  [ -z "$id" ] && continue
  [[ "$id" =~ ^# ]] && continue
  echo "== $name @ $mode ($id) =="
  if bash "$TDIR/run.sh" "smoke-extra-$name-$id" "$GAME" "$profile" "$mode"; then
    echo "PASS $id" | tee -a "$summary"
  else
    echo "FAIL $id" | tee -a "$summary"; fail=1
  fi
  if TMO="${PROBE_TMO:-400}" bash "$TDIR/probe.sh" "smoke-extra-$name-$id-probe" "$GAME" "$mode"; then
    echo "PASS $id probe" | tee -a "$summary"
  else
    echo "FAIL $id probe" | tee -a "$summary"; fail=1
  fi
done < "$TDIR/modes-extra.txt"
exit $fail
