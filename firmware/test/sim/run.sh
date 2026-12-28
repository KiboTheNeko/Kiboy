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
buffer=$("$TOOLS/avr-nm" -S $ELF | awk '$2 == "00000200" { print $1; exit }') # the only 512-byte object
row=$(printf %x $((0x$(addr Display::u8g2) + $("$TOOLS/avr-gcc" -mmcu=atmega328p -DARDUINO=10808 -S -o - -x c - \
  -I.pio/libdeps/nanoatmega328/U8g2/src/clib <<<'#include <u8g2.h>
int offset = 4 + __builtin_offsetof(u8g2_t, tile_curr_row);' | awk '/^offset:/ { getline; print $2 }'))))

pids=(); i=0
for draw in $(sed -n 's/^Game GAME_.*= { *"\([^"]*\)", *[a-z0-9_]*, *[a-z0-9_]*, *\([a-z0-9_]*\).*/\1:\2/p' \
    $(sed -n '/^extern Game/s/.*\(GAME_[A-Z0-9]*\);/\1/p' src/main.cpp | while read -r g; do grep -l "^Game $g " src/games/*.cpp; done)); do
  (set -o pipefail; "$BIN/kibosim" $ELF "$(addr "${draw#*:}")" "$buffer" "$row" $i "${1:-5}" | grep -v '^Loaded\|^SSD1306:' | sed "1s/^/$(printf %-11s "${draw%:*}")/") &
  pids+=($!); i=$((i+1))
done
status=0; for p in "${pids[@]}"; do wait "$p" || status=1; done
exit $status
