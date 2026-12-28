#include "../Game.h"
#include "../Display.h"
#include "../Input.h"
#include "../Mic.h"
#include "../Pins.h"
#include <Arduino.h>

static unsigned long tick = 0;
static uint8_t beat = 0;
static uint8_t score = 0;

// Non-blocking LED timing
static unsigned long redLedOnTime = 0;
static const unsigned long LED_DURATION = 30;

static void r_init() { 
  tick = millis(); 
  beat = 0; 
  score = 0;
  redLedOnTime = 0;
  Mic::begin();
}

static void r_update() {
  // advance beat every 700ms
  unsigned long now = millis();
  if (now - tick > 700) { tick = now; beat++; }
  
  // non-blocking LED handling for RED
  if (Input::pressed(Input::Button::A)) {
    digitalWrite(Pins::RED_LED, HIGH);
    redLedOnTime = now;
  }
  if (redLedOnTime && (now - redLedOnTime > LED_DURATION)) {
    digitalWrite(Pins::RED_LED, LOW);
    redLedOnTime = 0;
  }
  
  if (Mic::blow()) score++;
}

static void r_draw() {
  uint8_t x = Display::text(2, 1, "Beat:");
  x = Display::number(x, 1, beat);
  x = Display::text(x, 1, " Score:");
  Display::number(x, 1, score);
  Display::u8g2.drawBox(10, 24, (score%10)*10, 8);
}

Game GAME_RHYTHM = { "Rhythm", r_init, r_update, r_draw };
