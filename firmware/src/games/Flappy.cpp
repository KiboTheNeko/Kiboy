#include "../Game.h"
#include "../Display.h"
#include "../Input.h"

static int16_t birdY; // in 1/16 pixel, for smooth motion at 61 Hz
static int8_t vel;
static int16_t pipeX;
static uint8_t gapY;

static void flappy_init() {
  birdY = 20*16; vel = 0; pipeX = 128; gapY = 24;
}

static void flappy_update() {
  if (Input::pressed(Input::Button::A)) vel = -30;
  if (vel < 64) vel += 3;
  birdY += vel;
  pipeX--;
  if (pipeX <= -8) { pipeX = 128; gapY = (rand()%36)+8; }
  if (birdY<0) { birdY=0; vel=0; }
  if (birdY>60*16) { birdY=60*16; vel=0; }
}

static void flappy_draw() {
  // bird
  Display::u8g2.drawBox(20, birdY/16, 6, 4);
  // pipe
  Display::u8g2.drawBox(pipeX, 0, 8, gapY);
  Display::u8g2.drawBox(pipeX, gapY+12, 8, 64 - (gapY+12));
}

Game GAME_FLAPPY = { "Flappy", flappy_init, flappy_update, flappy_draw };
