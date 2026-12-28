#include "../Game.h"
#include "../Display.h"
#include "../Input.h"

static uint8_t cursorX=0,cursorY=0;
static int8_t grid[9];

static void ttt_init() {
  for (uint8_t i=0;i<9;i++) grid[i]=0;
  cursorX=0; cursorY=0;
}

static void ttt_update() {
  if (Input::pressed(Input::Button::LEFT)) cursorX = (cursorX+2)%3;
  if (Input::pressed(Input::Button::RIGHT)) cursorX = (cursorX+1)%3;
  if (Input::pressed(Input::Button::UP)) cursorY = (cursorY+2)%3;
  if (Input::pressed(Input::Button::DOWN)) cursorY = (cursorY+1)%3;
  if (Input::pressed(Input::Button::A)) {
    uint8_t idx = cursorY*3 + cursorX;
    if (grid[idx]==0) grid[idx]=1;
  }
}

static void ttt_draw() {
  // grid
  Display::u8g2.drawFrame(20,8,88,48);
  for (uint8_t i=1;i<3;i++) {
    Display::u8g2.drawVLine(20 + i*29, 8, 48);
    Display::u8g2.drawHLine(20, 8 + i*16, 88);
  }
  // cursor
  Display::u8g2.drawFrame(20 + cursorX*29, 8 + cursorY*16, 29, 16);
  // marks
  for (uint8_t y=0;y<3;y++) for (uint8_t x=0;x<3;x++) {
    uint8_t v = grid[y*3 + x];
    if (v) {
      uint8_t px = 20 + x*29 + 10, py = 8 + y*16 + 4;
      Display::u8g2.drawLine(px, py, px + 8, py + 8);
      Display::u8g2.drawLine(px + 8, py, px, py + 8);
    }
  }
}

Game GAME_TICTACTOE = { "TicTacToe", ttt_init, ttt_update, ttt_draw };
