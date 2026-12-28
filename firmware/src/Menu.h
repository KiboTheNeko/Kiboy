#pragma once
#include <Arduino.h>
#include "Game.h"

namespace Menu {
  void begin(const Game* const* games, uint8_t count); // list in flash
  void draw();
  void moveUp();
  void moveDown();
  uint8_t selected();
}
