#pragma once
#include <stdint.h>

struct Game {
  const char* name;
  void (*init)();
  void (*update)();
  void (*draw)();
};
