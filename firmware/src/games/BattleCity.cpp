#include "../Game.h"
#include "../Display.h"
#include "../Input.h"

static uint8_t tankX=60,tankY=48;

static void bc_init() { tankX=60; tankY=48; }

static void bc_update() {
  if (Input::down(Input::Button::LEFT) && tankX > 0) tankX--;
  if (Input::down(Input::Button::RIGHT) && tankX < 120) tankX++;
  if (Input::down(Input::Button::UP) && tankY > 0) tankY--;
  if (Input::down(Input::Button::DOWN) && tankY < 56) tankY++;
}

static void bc_draw() {
  Display::u8g2.drawBox(tankX, tankY, 8, 8);
  // simple obstacles
  Display::u8g2.drawFrame(30,20,20,10);
}

Game GAME_BATTLECITY = { "BattleCity", bc_init, bc_update, bc_draw };
