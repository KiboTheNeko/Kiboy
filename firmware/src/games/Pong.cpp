#include "../Game.h"
#include "../Display.h"
#include "../Input.h"
#include "../Sound.h"

// First to 7. The ball gets faster with every return and leaves the paddle at an angle that
// depends on where it was hit. The CPU aims a little off each time, so it can be beaten.

static const uint8_t PADDLE = 16, GOALS = 7;

namespace {
struct State {
  int16_t ballX, ballY; // 1/16 pixel
  int8_t vx, vy;        // 1/16 pixel per frame
  uint8_t leftY, rightY;
  uint8_t goalsL, goalsR;
  uint8_t wait;         // frames until the serve
  int8_t aim;
};
}
static State& s = gameState<State>();

static void serve(int8_t dir) {
  s.ballX = 63*16;
  s.ballY = 31*16;
  s.vx = dir * 20;
  s.vy = rand() % 25 - 12;
  s.wait = 50;
  s.aim = 0;
}

static void pong_init() {
  s.leftY = s.rightY = 24;
  serve(-1);
}

// The ball bounces if it touches the paddle
static bool bounce(uint8_t paddleY, int8_t dir) {
  int8_t offset = s.ballY / 16 + 1 - (paddleY + PADDLE/2);
  if (offset < -PADDLE/2 - 1 || offset > PADDLE/2 + 1) return false;
  uint8_t speed = abs(s.vx);
  if (speed < 46) speed += 2;
  s.vx = dir * speed;
  s.vy = offset * 3;
  Sound::beep(dir > 0 ? 600 : 500, 25);
  return true;
}

static void pong_update() {
  if (Input::down(Input::Button::UP) && s.leftY > 0) s.leftY -= 2;
  if (Input::down(Input::Button::DOWN) && s.leftY < 64 - PADDLE) s.leftY += 2;

  // CPU: follow an approaching ball, otherwise drift back to the middle
  int8_t target = 24;
  if (s.vx > 0) target = s.ballY / 16 + 1 - PADDLE/2 + s.aim;
  if (target > s.rightY && s.rightY < 64 - PADDLE) s.rightY++;
  else if (target < s.rightY && s.rightY > 0) s.rightY--;

  if (s.wait) { s.wait--; return; }

  s.ballX += s.vx;
  s.ballY += s.vy;
  if (s.ballY < 0) { s.ballY = 0; s.vy = -s.vy; Sound::beep(300, 15); }
  if (s.ballY > 62*16) { s.ballY = 62*16; s.vy = -s.vy; Sound::beep(300, 15); }

  int16_t x = s.ballX / 16;
  if (s.vx < 0 && x <= 5 && x >= 2) {
    if (bounce(s.leftY, 1)) {
      Play::score(1);
      s.aim = rand() % 23 - 11;
    }
  } else if (s.vx > 0 && x >= 121 && x <= 124) {
    bounce(s.rightY, -1);
  }

  if (s.ballX < 0) {
    if (++s.goalsR == GOALS) return Play::over(false);
    Sound::play(Sound::HURT);
    serve(1);
  } else if (x > 126) {
    Play::score(10);
    if (++s.goalsL == GOALS) return Play::over(true);
    Sound::play(Sound::LEVEL);
    serve(-1);
  }
}

static void pong_draw() {
  for (uint8_t y = 2; y < 64; y += 8) Display::box(63, y, 1, 4);
  Display::number(50, 0, s.goalsL);
  Display::number(72, 0, s.goalsR);
  Display::box(2, s.leftY, 4, PADDLE);
  Display::box(122, s.rightY, 4, PADDLE);
  Display::box(s.ballX / 16, s.ballY / 16, 2, 2);
}

extern const Game GAME_PONG PROGMEM = { "Pong", pong_init, pong_update, pong_draw };
