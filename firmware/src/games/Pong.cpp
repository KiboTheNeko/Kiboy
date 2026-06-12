#include "../Game.h"
#include "../Display.h"
#include "../Input.h"

static int8_t leftY = 24;
static int8_t rightY = 24;
static int8_t ballX = 64, ballY = 32;
static int8_t vx = 1, vy = 1;
static uint8_t scoreL = 0, scoreR = 0;

static void pong_init() {
  leftY = rightY = 24;
  ballX = 64; ballY = 32;
  vx = 1; vy = 1;
  scoreL = scoreR = 0;
}

static void pong_update() {
  if (Input::down(Input::Button::UP) && leftY > 0) leftY--;
  if (Input::down(Input::Button::DOWN) && leftY < 48) leftY++;
  // simple AI for right paddle
  if (ballY < rightY) rightY--;
  else if (ballY > rightY) rightY++;
  ballX += vx; ballY += vy;
  if (ballY < 2 || ballY > 62) vy = -vy;
  // collisions
  if (ballX <= 8 && ballY >= leftY && ballY <= leftY+16) vx = -vx;
  if (ballX >= 120 && ballY >= rightY && ballY <= rightY+16) vx = -vx;
  if (ballX < 0) { scoreR++; ballX = 64; }
  if (ballX > 127) { scoreL++; ballX = 64; }
}

static void pong_draw() {
  Display::u8g2.drawVLine(64, 0, 64);
  Display::u8g2.drawBox(2, leftY, 4, 16);
  Display::u8g2.drawBox(122, rightY, 4, 16);
  Display::u8g2.drawBox(ballX, ballY, 2, 2);
  Display::u8g2.setFont(u8g2_font_6x10_tr);
  char buf[8];
  sprintf(buf, "%d:%d", scoreL, scoreR);
  Display::u8g2.drawStr(56, 10, buf);
}

Game GAME_PONG = { "Pong", pong_init, pong_update, pong_draw };
