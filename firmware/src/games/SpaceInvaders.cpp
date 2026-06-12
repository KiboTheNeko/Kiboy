#include "../Game.h"
#include "../Display.h"
#include "../Input.h"

static uint8_t shipX = 60;
static uint8_t bulletX = 255;
static uint8_t bulletY = 0;

static void space_init() { shipX = 60; bulletX = 255; }

static void space_update() {
  if (Input::down(Input::Button::LEFT) && shipX >= 2) shipX -= 2;
  if (Input::down(Input::Button::RIGHT) && shipX <= 118) shipX += 2;
  if (Input::pressed(Input::Button::A)) { bulletX = shipX+3; bulletY = 48; }
  if (bulletX < 200) bulletY -= 4;
  if (bulletY > 63) bulletX = 255;
}

static void space_draw() {
  // draw ship
  Display::u8g2.drawBox(shipX, 56, 12, 6);
  // bullet
  if (bulletX < 200) Display::u8g2.drawBox(bulletX, bulletY, 2, 4);
  // simple invaders
  for (int i=0;i<6;i++) Display::u8g2.drawFrame(8+i*18, 12, 12, 6);
}

Game GAME_SPACE = { "SpaceInv", space_init, space_update, space_draw };
