#pragma once
#include <Arduino.h>

// Best score of each game, kept in EEPROM
namespace Scores {
  uint16_t best(uint8_t game);
  bool submit(uint8_t game, uint16_t score); // true for a new best
}
