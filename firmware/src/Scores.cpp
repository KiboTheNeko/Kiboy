#include "Scores.h"
#include <avr/eeprom.h>

static uint16_t* address(uint8_t game) {
  return (uint16_t*)(uintptr_t)(512 + game * 2);
}

uint16_t Scores::best(uint8_t game) {
  uint16_t v = eeprom_read_word(address(game));
  return v == 0xFFFF ? 0 : v; // erased EEPROM
}

bool Scores::submit(uint8_t game, uint16_t score) {
  if (score <= best(game)) return false;
  eeprom_update_word(address(game), score);
  return true;
}
