#pragma once
#include <Arduino.h>

namespace Mic {
  void begin(); // restart calibration, which uses the first 16 calls of blow()
  bool blow();  // call once per game step; true when a new blow or clap starts
}
