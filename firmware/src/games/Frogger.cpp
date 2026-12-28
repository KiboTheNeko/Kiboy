#include "../Game.h"
#include "../Display.h"
#include "../Input.h"

static uint8_t frogX, frogY;

static void frog_init() { frogX=60; frogY=56; }

static void frog_update() {
  if (Input::pressed(Input::Button::UP) && frogY>=16) frogY -= 16;
  if (Input::pressed(Input::Button::DOWN) && frogY<56) frogY += 16;
  if (Input::pressed(Input::Button::LEFT) && frogX>=16) frogX -= 16;
  if (Input::pressed(Input::Button::RIGHT) && frogX<=104) frogX += 16;
}

static void frog_draw() {
  Display::u8g2.drawBox(frogX, frogY, 8, 8);
  // cars/logs lanes (visual only)
  for (int y=8;y<56;y+=16) Display::u8g2.drawHLine(0,y,128);
}

Game GAME_FROGGER = { "Frogger", frog_init, frog_update, frog_draw };
