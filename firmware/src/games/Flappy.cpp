#include "../Game.h"
#include "../Display.h"
#include "../Input.h"
#include "../Sound.h"

static const uint8_t BIRD_X = 20, PIPE_W = 12, SPACING = 72, GROUND = 62;

namespace {
struct Pipe { int16_t x; uint8_t gapY, gap; };
struct State {
  int16_t birdY; // 1/16 pixel
  int8_t vel;    // 1/16 pixel per frame
  bool flying;   // the round starts with the first flap
  Pipe pipes[2];
};
}
static State& s = gameState<State>();

static void newPipe(Pipe& p, int16_t x) {
  uint8_t narrower = min(Play::points() / 4, (uint16_t)8);
  p.x = x;
  p.gap = 26 - narrower;
  p.gapY = 5 + rand() % (GROUND - 10 - p.gap);
}

static void flappy_init() {
  s.birdY = 26*16;
  newPipe(s.pipes[0], 140);
  newPipe(s.pipes[1], 140 + SPACING);
}

static void flappy_update() {
  if (Input::pressed(Input::Button::A) || Input::pressed(Input::Button::UP)) {
    s.vel = -30;
    s.flying = true;
    Sound::beep(700, 20);
  }
  if (!s.flying) return;

  if (s.vel < 60) s.vel += 3;
  s.birdY += s.vel;
  if (s.birdY < 0) { s.birdY = 0; s.vel = 0; }
  uint8_t y = s.birdY / 16;

  bool crashed = y + 7 > GROUND;
  for (Pipe& p : s.pipes) {
    if (--p.x <= -PIPE_W) newPipe(p, p.x + 2*SPACING);
    if (p.x == BIRD_X - PIPE_W) {
      Play::score(1);
      Sound::beep(1200, 40);
    }
    // the hit box is a pixel smaller than the bird
    if (p.x < BIRD_X + 8 && p.x + PIPE_W > BIRD_X + 1 && (y + 1 < p.gapY || y + 6 > p.gapY + p.gap)) crashed = true;
  }
  if (crashed) Play::over();
}

static void flappy_draw() {
  static const uint8_t WINGS_UP[] PROGMEM = { 0x0C, 0x12, 0x15, 0x25, 0x22, 0x22, 0x25, 0x3E, 0x08 };
  static const uint8_t WINGS_DOWN[] PROGMEM = { 0x1C, 0x22, 0x29, 0x39, 0x31, 0x21, 0x25, 0x3E, 0x08 };
  for (const Pipe& p : s.pipes) {
    uint8_t below = p.gapY + p.gap;
    Display::box(p.x + 1, 0, PIPE_W - 2, p.gapY - 3);
    Display::box(p.x, p.gapY - 3, PIPE_W, 3);
    Display::box(p.x, below, PIPE_W, 3);
    Display::box(p.x + 1, below + 3, PIPE_W - 2, GROUND - 3 - below);
  }
  Display::box(0, GROUND, 128, 1);
  Display::sprite(BIRD_X, s.birdY / 16, s.vel < 0 ? WINGS_UP : WINGS_DOWN, 9);
  if (s.flying) Display::number(2, 0, Play::points());
  else Display::text(37, 6, F("A TO FLAP"));
}

extern const Game GAME_FLAPPY PROGMEM = { "Flappy", flappy_init, flappy_update, flappy_draw };
