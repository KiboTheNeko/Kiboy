#include "Sound.h"
#include "Pins.h"
#include <Arduino.h>

static unsigned long toneEnd = 0;
static uint16_t currentFreq = 0;

void Sound::begin() {
  noTone(Pins::BUZZER);
  toneEnd = 0;
  currentFreq = 0;
}

void Sound::beep(uint16_t freq, uint16_t duration_ms) {
  tone(Pins::BUZZER, freq);
  toneEnd = millis() + duration_ms;
  currentFreq = freq;
}

void Sound::update() {
  unsigned long now = millis();
  if (currentFreq && now >= toneEnd) {
    noTone(Pins::BUZZER);
    currentFreq = 0;
    toneEnd = 0;
  }
}
