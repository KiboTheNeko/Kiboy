#pragma once
#include <Arduino.h>

namespace Input {
  enum Button : uint8_t { UP=0, DOWN=1, LEFT=2, RIGHT=3, A=4, B=5, COUNT=6 };
  void begin();
  void update();
  bool pressed(Button b); // true on edge
  bool down(Button b); // current state
}
