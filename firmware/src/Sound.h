#pragma once
#include <Arduino.h>

namespace Sound {
  void begin();
  void tick(); // called by the kernel tick interrupt
  void beep(uint16_t freq, uint16_t duration_ms); // freq >= 16 Hz
}
