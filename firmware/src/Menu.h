#pragma once
#include <Arduino.h>
#include "Game.h"

namespace Menu {
  void begin(Game** games, uint8_t count);
  void update();
  void draw();
  void moveUp();
  void moveDown();
  uint8_t selected();
}
