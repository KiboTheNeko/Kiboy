#include "../Game.h"
#include "../Display.h"
#include "../Input.h"

static int8_t birdY;
static int8_t vel;
static uint8_t pipeX;
static uint8_t gapY;

static void flappy_init() {
  birdY = 20; vel = 0; pipeX = 127; gapY = 24;
}

static void flappy_update() {
  if (Input::pressed(Input::Button::A)) vel = -4;
  vel += 1;
  birdY += vel;
  pipeX -= 2;
  if (pipeX > 200) { pipeX = 127; gapY = (rand()%36)+8; }
  if (birdY<0) birdY=0;
  if (birdY>60) birdY=60;
}

static void flappy_draw() {
  // bird
  Display::u8g2.drawBox(20, birdY, 6, 4);
  // pipe
  Display::u8g2.drawBox(pipeX, 0, 8, gapY);
  Display::u8g2.drawBox(pipeX, gapY+12, 8, 64 - (gapY+12));
}

Game GAME_FLAPPY = { "Flappy", flappy_init, flappy_update, flappy_draw };
