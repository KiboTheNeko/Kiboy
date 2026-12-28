#pragma once
#include <U8g2lib.h>

namespace Display {
  void begin();
  void render(void (*draw)()); // show one frame; calls draw once per half of the screen

  // Fast 6x8 text on one of the 8 text rows; returns the x after the last character.
  // u8g2.drawStr() is far slower (0.3 ms per character), too slow for 61 Hz.
  uint8_t text(uint8_t x, uint8_t row, const char* s, bool inverted = false);
  uint8_t number(uint8_t x, uint8_t row, uint8_t value);

  extern U8G2 u8g2;
}
