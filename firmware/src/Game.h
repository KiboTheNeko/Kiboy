#pragma once
#include <stdint.h>

struct Game {
  const char* name;
  void (*init)();
  void (*update)(); // one game step, 61 times per second
  void (*draw)();   // draws the whole frame; runs twice per frame, so it must not change game state
};
