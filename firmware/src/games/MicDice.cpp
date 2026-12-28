#include "../Game.h"
#include "../Display.h"
#include "../Mic.h"
#include <Arduino.h>

static uint8_t value = 1;
static bool rolling = false;
static unsigned long rollStart = 0;

static void md_init() {
  rolling = false;
  value = 1;
  Mic::begin();
}

static void md_update() {
  if (Mic::blow() && !rolling) {
    rolling = true;
    rollStart = millis();
  }
  if (rolling && millis() - rollStart > 600) {
    value = (rand()%6)+1;
    rolling = false;
  }
}

static void md_draw() {
  Display::number(60, 3, value);
  if (rolling) Display::text(37, 5, "Rolling...");
}

Game GAME_MICDICE = { "MicDice", md_init, md_update, md_draw };
