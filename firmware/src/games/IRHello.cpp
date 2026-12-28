#include "../Game.h"
#include "../Display.h"
#include "../Pins.h"
#include <Arduino.h>

static bool waving = false;
static unsigned long waveStart = 0;

static void ir_init() {
  pinMode(Pins::IR, INPUT_PULLUP); // reads "nothing there" when no module is plugged in
  waving = false;
}

static void ir_update() {
  if (digitalRead(Pins::IR) == LOW) { // IR modules pull OUT low when they see something
    waving = true;
    waveStart = millis();
  }
  if (waving && millis() - waveStart > 800) waving = false;
}

static void ir_draw() {
  Display::text(30, 2, "Hello!");
  if (waving) Display::text(30, 4, "Waves!");
}

Game GAME_IRHELLO = { "IRHello", ir_init, ir_update, ir_draw };
