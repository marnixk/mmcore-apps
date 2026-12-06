#!/usr/bin/env bash
# probe.sh RUNID GAME_DIR MODE_CMD
# Headless logic probe without the scripted harness. The harness advances one
# script step per program line and its `wait` freezes the program, so a probe
# that runs millions of lines cannot share the screenshot profile. Instead the
# game's hook (with TH, default TH_PROBE=1) makes the program run its probe at
# once and END; mmcore runs the single line `MODE ... : RUN ...` and exits.
# Outputs in out/RUNID/: serial.log (+ every C:/*log.txt appended), the logs,
# check.txt.
set -euo pipefail

TDIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$TDIR/../.." && pwd)"
if [ "$#" -lt 3 ]; then
  echo "usage: probe.sh RUNID games/<name> \"MODE 11,16\"" >&2
  exit 2
fi
name="$1"
GAME="$(cd "$ROOT" && cd "$2" && pwd)"
modecmd="$3"
MMCORE="${MMCORE:-$ROOT/.mmcore/native/mmcore}"
PY="${ROOT}/.venv/bin/python"
[ -x "$PY" ] || PY=python3

out="$TDIR/out/$name"
drv="$TDIR/drv/$name"
croot="$TDIR/croot/$name"
rm -rf "$out" "$drv" "$croot"
mkdir -p "$out" "$drv/g" "$croot/C"
gamebase="$(basename "$GAME")"
cp -r "$GAME/." "$drv/g/"
mkdir -p "$drv/.hookname"
ln -sfn "$drv/g" "$drv/.hookname/$gamebase"
"$PY" "${HOOK:-$TDIR/hook.py}" "$drv/.hookname/$gamebase" "${TH:-TH_PROBE=1}" || exit 1

main="main.bas"
[ -f "$drv/g/main.bas" ] || main="$gamebase.bas"

set +e
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy MMB_DRIVE_ROOT="$croot" MMB_SDL_SERIAL=1 \
  timeout -s KILL "${TMO:-240}" "$MMCORE" --drive "$drv" "$modecmd : RUN \"D:/g/$main\"" \
  < /dev/null > "$out/serial.log" 2>&1
rc=$?
set -e
echo "exit=$rc" >> "$out/serial.log"
for f in "$croot"/C/*log.txt; do
  [ -f "$f" ] || continue
  cp "$f" "$out/"
  printf '\n' >> "$out/serial.log"
  cat "$f" >> "$out/serial.log"
done
"$PY" "$TDIR/check_serial.py" "$out/serial.log" > "$out/check.txt" 2>&1 || true
if grep -q "serial errors" "$out/check.txt"; then
  exit 1
fi
if [ "$rc" -ne 0 ]; then
  echo "mmcore exit $rc (timeout?)" >> "$out/check.txt"
  exit 1
fi
exit 0
