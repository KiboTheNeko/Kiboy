#include "Mic.h"
#include "Pins.h"

static uint8_t samples = 0;
static uint16_t baseline = 0; // sum while calibrating, then the average
static bool loud = false;

void Mic::begin() {
  samples = 0;
  baseline = 0;
  loud = false;
}

bool Mic::blow() {
  uint16_t level = analogRead(Pins::MIC);
  if (samples < 16) {
    baseline += level;
    if (++samples == 16) baseline /= 16;
    return false;
  }
  bool was = loud;
  loud = level > baseline + 220;
  return loud && !was;
}
