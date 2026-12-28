#include "../Game.h"
#include "../Display.h"
#include "../Input.h"

static const uint8_t SPAN = 66; // 11 road marks, 6 px apart
static uint8_t roadOffset = 0;

static void f1_init() { roadOffset = 0; }

static void f1_update() {
  uint8_t speed = 1;
  if (Input::down(Input::Button::LEFT)) speed--;
  if (Input::down(Input::Button::RIGHT)) speed++;
  roadOffset = (roadOffset + speed) % SPAN;
}

static void f1_draw() {
  // center line
  for (uint8_t y=0;y<SPAN;y+=6) Display::u8g2.drawBox(62, (y+roadOffset)%SPAN, 4, 2);
  // car
  Display::u8g2.drawBox(58, 48, 12, 8);
}

Game GAME_F1R = { "F1Racing", f1_init, f1_update, f1_draw };
