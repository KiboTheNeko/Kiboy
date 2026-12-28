#pragma once
#include <Arduino.h>

namespace Input {
  enum Button : uint8_t { UP=0, DOWN=1, LEFT=2, RIGHT=3, A=4, B=5, COUNT=6 };
  void begin();
  void tick();            // called by the kernel tick interrupt
  void update();          // latch the buttons for one game step
  bool pressed(Button b); // went down since the previous step
  bool down(Button b);    // held during this step
}
