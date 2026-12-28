#!/bin/bash
# Checks every game of the built firmware in the simulator: 61 fps, correct picture, stack use.
# Needs gcc, libelf and a built simavr checkout (make -C simavr/simavr config && make -C simavr/simavr libsimavr).
# Usage: SIMAVR=/path/to/simavr test/sim/run.sh [seconds]     (from firmware/, after `pio run`)
# SHOW=1 prints the last frame of each game. NO_DISPLAY=1 unplugs the display.
set -e
cd "$(dirname "$0")/../.."
ELF=.pio/build/nanoatmega328/firmware.elf
PARTS=${SIMAVR:?set SIMAVR to a built simavr checkout}/examples/parts
BIN=$(mktemp -d); trap 'rm -rf "$BIN"' EXIT
gcc -O2 -w -I"$SIMAVR/simavr" -I"$SIMAVR/simavr/sim" -I"$PARTS" test/sim/kibosim.c "$PARTS/ssd1306_virt.c" \
  "$SIMAVR"/simavr/obj-*/libsimavr.a -lelf -lm -o "$BIN/kibosim"

TOOLS=~/.platformio/packages/toolchain-atmelavr/bin
SYMS=$("$TOOLS/avr-nm" -C $ELF)
addr() { awk -v n="$1" '$3 == n || $3 == n "()" { print $1; exit }' <<<"$SYMS"; }
pids=(); i=0
for name in $(sed -n '/GAMES\[\] PROGMEM/,/};/p' src/main.cpp | grep -o 'GAME_[A-Z0-9]*'); do
  (set -o pipefail; "$BIN/kibosim" $ELF "$(addr renderTask)" "$(addr drawGame)" "$(addr buffer)" $i "${1:-5}" | grep -v '^Loaded\|^SSD1306:' | sed "1s/^/$(printf %-11s "${name#GAME_}")/") &
  pids+=($!); i=$((i+1))
done
status=0; for p in "${pids[@]}"; do wait "$p" || status=1; done
exit $status
