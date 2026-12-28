#!/bin/bash
# Tests the rules of all games on the PC. Needs only g++.
set -e
cd "$(dirname "$0")"
BIN=$(mktemp); trap 'rm -f "$BIN"' EXIT
g++ -std=c++17 -O1 -g -Wall -Wno-unused-function -fsanitize=address,undefined -fno-sanitize-recover=undefined \
  -DGAME_MEMORY=256 -I. test.cpp -o "$BIN"
"$BIN"
