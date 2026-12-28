#pragma once
#include <Arduino.h>

namespace Sound {
  void begin();
  void tick(); // called by the kernel tick interrupt
  void beep(uint16_t freq, uint16_t duration_ms); // freq >= 16 Hz
  void play(const uint16_t* tune); // flash: frequency, ms, frequency, ms, ... 0
  void stop();

  extern const uint16_t WIN[], LOSE[], HURT[], LEVEL[];
}
