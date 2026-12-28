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
  // simple AI for right paddle: rests every 4th step, otherwise it could never miss
  static uint8_t step;
  if (++step & 3) {
    if (ballY < rightY + 7 && rightY > 0) rightY--;
    else if (ballY > rightY + 7 && rightY < 48) rightY++;
  }
  ballX += vx; ballY += vy;
  if (ballY <= 0) vy = 1;
  if (ballY >= 62) vy = -1;
  // collisions
  if (ballX == 6 && ballY + 1 >= leftY && ballY < leftY + 16) vx = 1;
  if (ballX == 120 && ballY + 1 >= rightY && ballY < rightY + 16) vx = -1;
  if (ballX <= 0) { scoreR++; ballX = 64; }
  if (ballX >= 126) { scoreL++; ballX = 64; }
}

static void pong_draw() {
  Display::u8g2.drawVLine(64, 0, 64);
  Display::u8g2.drawBox(2, leftY, 4, 16);
  Display::u8g2.drawBox(122, rightY, 4, 16);
  Display::u8g2.drawBox(ballX, ballY, 2, 2);
  uint8_t x = Display::number(56, 0, scoreL);
  x = Display::text(x, 0, ":");
  Display::number(x, 0, scoreR);
}

Game GAME_PONG = { "Pong", pong_init, pong_update, pong_draw };
