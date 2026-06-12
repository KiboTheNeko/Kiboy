#pragma once
#include <Arduino.h>

namespace Sound {
  void begin();
  void update();
  void beep(uint16_t freq, uint16_t duration_ms);
}
