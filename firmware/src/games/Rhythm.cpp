#include "../Game.h"
#include "../Display.h"
#include "../Input.h"
#include "../Pins.h"
#include <Arduino.h>

static unsigned long tick = 0;
static uint8_t beat = 0;
static uint8_t score = 0;

// Non-blocking LED timing
static unsigned long redLedOnTime = 0;
static unsigned long blueLedOnTime = 0;
static const unsigned long LED_DURATION = 30;

static uint16_t micBaseline = 0;

static void calibrateMic() {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < 16; ++i) {
    sum += analogRead(Pins::MIC);
    delay(2);
  }
  micBaseline = sum / 16;
}

static bool isBlow() {
  uint16_t v = analogRead(Pins::MIC);
  return v > (micBaseline + 220);
}

static void r_init() { 
  tick = millis(); 
  beat = 0; 
  score = 0;
  redLedOnTime = 0;
  blueLedOnTime = 0;
  digitalWrite(Pins::RED_LED, LOW);
  digitalWrite(Pins::BLUE_LED, LOW);
  calibrateMic();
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
  
  // non-blocking LED handling for BLUE
  if (Input::pressed(Input::Button::B)) {
    digitalWrite(Pins::BLUE_LED, HIGH);
    blueLedOnTime = now;
  }
  if (blueLedOnTime && (now - blueLedOnTime > LED_DURATION)) {
    digitalWrite(Pins::BLUE_LED, LOW);
    blueLedOnTime = 0;
  }
  
  if (isBlow()) score++;
}

static void r_draw() {
  Display::u8g2.setFont(u8g2_font_6x10_tr);
  char buf[16];
  sprintf(buf, "Beat:%d Score:%d", beat, score);
  Display::u8g2.drawStr(2, 12, buf);
  Display::u8g2.drawBox(10, 24, (score%10)*10, 8);
}

Game GAME_RHYTHM = { "Rhythm", r_init, r_update, r_draw };
