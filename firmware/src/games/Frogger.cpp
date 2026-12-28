#include "../Game.h"
#include "../Display.h"
#include "../Input.h"
#include "../Sound.h"

// Bring five frogs home. Rows are 7 pixels high, from the homes (0) down to the start (8).

static const uint8_t ROW_H = 7, START_ROW = 8, HOMES = 5, HOME_W = 14, FROG_W = 7;
static const uint16_t TIME = 122 * 20; // 40 s; one pixel of the time bar is 20 frames

// Every lane repeats the same object with a period of 32 or 64 pixels
struct Lane { int8_t speed; uint8_t width, period; }; // speed in 1/16 pixel per frame
static const Lane LANES[] PROGMEM = {
  {  7, 34, 64 }, { -9, 26, 64 }, { 5, 38, 64 }, // logs, rows 1-3
  {  0,  0, 64 },                                // safe strip
  { -11, 10, 64 }, { 8, 20, 64 }, { -5, 10, 32 }, // cars, rows 5-7
};

namespace {
struct State {
  uint16_t offset[8]; // lane position per row, 1/16 pixel
  int16_t x;          // 1/16 pixel
  uint8_t row, bestRow;
  uint8_t homes;      // bit per filled home
  uint8_t lives, level;
  uint16_t time;
  uint8_t dying;
};
}
static State& s = gameState<State>();

static Lane lane(uint8_t row) {
  Lane l;
  memcpy_P(&l, &LANES[row - 1], sizeof l);
  l.speed += l.speed * min(s.level, (uint8_t)6) / 4;
  return l;
}

static uint8_t homeX(uint8_t i) { return 9 + i*24; }

static void newFrog() {
  s.x = 60*16;
  s.row = s.bestRow = START_ROW;
  s.time = TIME;
}

static void frog_init() {
  s.lives = 3;
  newFrog();
}

static void die() {
  s.dying = 50;
  Sound::play(Sound::HURT);
}

static void reachHome() {
  uint8_t middle = s.x / 16 + FROG_W/2;
  for (uint8_t i = 0; i < HOMES; i++) {
    if (middle < homeX(i) || middle >= homeX(i) + HOME_W || (s.homes & (1 << i))) continue;
    s.homes |= 1 << i;
    Play::score(20 + s.time / 100);
    if (s.homes == (1 << HOMES) - 1) {
      s.homes = 0;
      s.level++;
      Play::score(100);
      Sound::play(Sound::WIN);
    } else {
      Sound::play(Sound::LEVEL);
    }
    return newFrog();
  }
  die(); // hit the bank or a taken home
}

static void frog_update() {
  for (uint8_t r = 1; r < START_ROW; r++) s.offset[r] += lane(r).speed;

  if (s.dying) {
    if (--s.dying == 0) {
      if (--s.lives == 0) return Play::over();
      newFrog();
    }
    return;
  }

  bool hopped = true;
  if (Input::pressed(Input::Button::UP)) s.row--;
  else if (Input::pressed(Input::Button::DOWN) && s.row < START_ROW) s.row++;
  else if (Input::pressed(Input::Button::LEFT) && s.x >= 8*16) s.x -= 8*16;
  else if (Input::pressed(Input::Button::RIGHT) && s.x <= (120 - FROG_W)*16) s.x += 8*16;
  else hopped = false;
  if (hopped) Sound::beep(800, 15);
  if (s.row < s.bestRow) {
    s.bestRow = s.row;
    Play::score(1);
  }

  if (--s.time == 0) return die();
  if (s.row == 0) return reachHome();
  if (s.row == START_ROW) return;

  Lane l = lane(s.row);
  if (!l.width) return;
  if (s.row < 4) {
    s.x += l.speed; // the log carries the frog
    if (s.x < 0 || s.x > (128 - FROG_W)*16) return die();
  }
  // where the frog's middle is, seen from the start of the nearest object on its left
  uint8_t middle = (s.x + FROG_W/2*16 - s.offset[s.row]) / 16 & (l.period - 1);
  if (s.row < 4) {
    if (middle >= l.width) die();
  } else if (middle < l.width + 2 || middle > l.period - 3) { // the frog is 2 pixels wide on both sides
    die();
  }
}

static void frog_draw() {
  static const uint8_t FROG[] PROGMEM = { 0x36, 0x1C, 0x3F, 0x1E, 0x3F, 0x1C, 0x36 };
  static const uint8_t SPLAT[] PROGMEM = { 0x21, 0x12, 0x0C, 0x00, 0x0C, 0x12, 0x21 };
  static const uint8_t CAR[] PROGMEM = { 0x0C, 0x3E, 0x2E, 0x1A, 0x1A, 0x1E, 0x1E, 0x3E, 0x3E, 0x0C };
  static const uint8_t TRUCK[] PROGMEM = { 0x3F, 0x3F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F,
                                           0x1F, 0x3F, 0x3F, 0x00, 0x1E, 0x3E, 0x3A, 0x12, 0x1E, 0x0C };
  // the far bank with its homes
  uint8_t x = 0;
  for (uint8_t i = 0; i <= HOMES; i++) {
    uint8_t end = i < HOMES ? homeX(i) : 128;
    Display::box(x, 0, end - x, 6);
    if (s.homes & (1 << i)) Display::sprite(end + 3, 0, FROG, FROG_W);
    x = end + HOME_W;
  }

  for (uint8_t r = 1; r < START_ROW; r++) {
    Lane l = lane(r);
    uint8_t y = r * ROW_H;
    if (!l.width) {
      for (uint8_t i = 2; i < 128; i += 8) Display::box(i, y + 3, 1, 1);
      continue;
    }
    for (int16_t ox = (s.offset[r] / 16 & (l.period - 1)) - l.period; ox < 128; ox += l.period) {
      if (r < 4) {
        Display::frame(ox, y, l.width, 6);
        Display::box(ox + 4, y + 3, l.width - 10, 1);
      } else {
        Display::sprite(ox, y, r == 6 ? TRUCK : CAR, l.width);
      }
    }
  }

  for (uint8_t i = 1; i < s.lives; i++) Display::sprite(i*9 - 8, 56, FROG, FROG_W);
  Display::number(98, 7, Play::points());
  Display::box(3, 63, s.time / 20, 1);
  Display::sprite(s.x / 16, s.row * ROW_H, s.dying ? SPLAT : FROG, FROG_W);
}

extern const Game GAME_FROGGER PROGMEM = { "Frogger", frog_init, frog_update, frog_draw };
