#pragma once
#include <Arduino.h>

// Small real-time kernel with two tiers:
//  1. a 1 kHz tick interrupt that preempts everything (button sampling, beep timing)
//  2. periodic run-to-completion tasks, highest priority first. A late task keeps its
//     schedule and catches up, so game speed does not depend on drawing time.
namespace Kernel {
  // Ticks are 1.024 ms (Timer0, shared with millis()). 16 ticks = 61 Hz.
  constexpr uint8_t FRAME_TICKS = 16;

  struct Task {
    void (*run)();
    uint8_t period; // ticks, must stay below 128
    uint8_t due;
  };

  void begin();
  uint8_t ticks();
  void dispatch(Task* tasks, uint8_t count); // run the most urgent ready task, or sleep
}
