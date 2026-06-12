#include "../Game.h"
#include "../Display.h"
#include "../Input.h"

// Reduced from 10x16 to 10x12 to comply with <128 byte static object limit
static const uint8_t W = 10, H = 12;
static uint8_t grid[10*12];

static void tetris_init() {
  for (uint8_t i=0;i<W*H;i++) grid[i]=0;
}

static void tetris_update() {
  if (Input::pressed(Input::Button::A)) {
    grid[rand() % (W*H)] = 1;
  }
}

static void tetris_draw() {
  for (uint8_t y=0;y<H;y++) {
    for (uint8_t x=0;x<W;x++) {
      if (grid[y*W + x]) Display::u8g2.drawBox(x*8, y*4, 8, 4);
    }
  }
}

Game GAME_TETRIS = { "Tetris", tetris_init, tetris_update, tetris_draw };
