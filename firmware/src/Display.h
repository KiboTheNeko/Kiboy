#pragma once
#include <Arduino.h>

namespace Display {
  void begin();
  void render(void (*draw)()); // show one frame

  // Fast 6x8 text on one of the 8 text rows; returns the x after the last character.
  uint8_t text(uint8_t x, uint8_t row, const __FlashStringHelper* s, bool inverted = false);
  uint8_t number(uint8_t x, uint8_t row, uint16_t value, bool inverted = false);

  // Draws a sprite of up to 8 rows: one byte per column in flash, lowest bit on top.
  // Pixels are added to the picture; parts outside the screen are cut off.
  void sprite(int16_t x, int8_t y, const uint8_t* columns, uint8_t width);

  // Fills (or clears) a rectangle; parts outside the screen are cut off.
  void box(int16_t x, int16_t y, int16_t w, int16_t h, bool on = true);
  void frame(int16_t x, int16_t y, uint8_t w, uint8_t h);
}
