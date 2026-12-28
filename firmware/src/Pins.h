#pragma once
#include <Arduino.h>

namespace Pins {
  // Buttons (pull-down external)
  constexpr uint8_t UP = 2;
  constexpr uint8_t DOWN = 3;
  constexpr uint8_t LEFT = 4;
  constexpr uint8_t RIGHT = 5;
  constexpr uint8_t A = 6;
  constexpr uint8_t B = 7;

  // I2C (OLED) SDA/A4, SCL/A5 default for Wire

  // Sound & LEDs
  constexpr uint8_t BUZZER = 9;
  constexpr uint8_t RED_LED = 10;
  constexpr uint8_t BLUE_LED = 11;

  // Sensors
  constexpr uint8_t MIC = A0;
  constexpr uint8_t IR = 12; // PCB connector J4. Never drive D8 (as KiBOY did): it is the touch sensor's output.
}
