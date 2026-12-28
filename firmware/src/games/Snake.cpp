#include "../Game.h"
#include "../Display.h"
#include "../Input.h"
#include "../Sound.h"

// The field wraps around at the edges. Every 5th meal a bonus appears for a short time.

static const uint8_t W = 32, H = 14; // 4x4 pixel cells below the score bar
static const uint8_t MAX_LENGTH = 250;
static const uint8_t BONUS_STEPS = 40;

namespace {
struct State {
  uint8_t body[H][W/8];    // one bit per cell
  uint8_t turns[64];       // 2 bits per segment: the direction towards the head
  uint8_t headX, headY, tailX, tailY;
  uint8_t head;            // index into turns, wraps at 256
  uint8_t length;
  uint8_t dir, queue[2], queued; // two quick turns within one step both count
  uint8_t foodX, foodY, eaten;
  uint8_t bonusX, bonusY, bonusLeft;
  uint8_t wait;
};
}
static State& s = gameState<State>();

static bool occupied(uint8_t x, uint8_t y) { return s.body[y][x/8] & (1 << (x%8)); }
static void flip(uint8_t x, uint8_t y) { s.body[y][x/8] ^= 1 << (x%8); }

static void setTurn(uint8_t i, uint8_t dir) {
  uint8_t shift = i % 4 * 2;
  s.turns[i/4] = (s.turns[i/4] & ~(3 << shift)) | dir << shift;
}
static uint8_t getTurn(uint8_t i) { return s.turns[i/4] >> (i % 4 * 2) & 3; }

static void step(uint8_t& x, uint8_t& y, uint8_t dir) {
  switch (dir) {
    case Input::UP:    y = (y ? y : H) - 1; break;
    case Input::DOWN:  if (++y == H) y = 0; break;
    case Input::LEFT:  x = (x ? x : W) - 1; break;
    case Input::RIGHT: if (++x == W) x = 0; break;
  }
}

// Finds a cell without snake, food or bonus
static void placeOnFreeCell(uint8_t& outX, uint8_t& outY) {
  uint8_t x, y;
  do {
    x = rand() % W;
    y = rand() % H;
  } while (occupied(x, y) || (x == s.foodX && y == s.foodY) || (s.bonusLeft && x == s.bonusX && y == s.bonusY));
  outX = x;
  outY = y;
}

static void snake_init() {
  s.dir = Input::RIGHT;
  s.length = 4;
  s.head = 3;
  s.tailX = 10;
  s.headX = 13;
  s.headY = s.tailY = H/2;
  for (uint8_t i = 0; i < 4; i++) {
    flip(10 + i, H/2);
    setTurn(i, Input::RIGHT);
  }
  placeOnFreeCell(s.foodX, s.foodY);
}

static void snake_update() {
  for (uint8_t b = Input::UP; b <= Input::RIGHT; b++) {
    if (!Input::pressed((Input::Button)b) || s.queued == 2) continue;
    uint8_t last = s.queued ? s.queue[0] : s.dir;
    if (b != last && b != (last ^ 1)) s.queue[s.queued++] = b; // ^1 is the opposite direction
  }

  uint8_t pace = s.length < 50 ? 8 - s.length/10 : 3;
  if (++s.wait < pace) return;
  s.wait = 0;

  if (s.queued) {
    s.dir = s.queue[0];
    s.queue[0] = s.queue[1];
    s.queued--;
  }
  setTurn(s.head, s.dir);
  step(s.headX, s.headY, s.dir);

  bool ate = s.headX == s.foodX && s.headY == s.foodY;
  if (!ate) { // the tail moves first, so following it closely is allowed
    flip(s.tailX, s.tailY);
    step(s.tailX, s.tailY, getTurn(s.head - s.length + 1));
  }
  s.head++;
  if (occupied(s.headX, s.headY)) return Play::over();
  flip(s.headX, s.headY);

  if (ate) {
    s.length++;
    Play::score(10);
    if (s.length == MAX_LENGTH) return Play::over(true);
    Sound::beep(900, 40);
    placeOnFreeCell(s.foodX, s.foodY);
    if (++s.eaten % 5 == 0) {
      placeOnFreeCell(s.bonusX, s.bonusY);
      s.bonusLeft = BONUS_STEPS;
    }
  }
  if (s.bonusLeft) {
    if (s.headX == s.bonusX && s.headY == s.bonusY) {
      Play::score(s.bonusLeft + 10); // faster is better
      Sound::play(Sound::LEVEL);
      s.bonusLeft = 0;
    } else {
      s.bonusLeft--;
    }
  }
}

static void snake_draw() {
  static const uint8_t SEGMENT[] PROGMEM = { 7, 7, 7 };
  static const uint8_t FOOD[] PROGMEM = { 6, 9, 9, 6 };
  static const uint8_t BONUS[] PROGMEM = { 6, 15, 15, 6 };
  Display::box(0, 0, 128, 8);
  Display::number(Display::text(2, 0, F("SCORE "), true), 0, Play::points(), true);
  if (s.bonusLeft) Display::box(84, 2, s.bonusLeft, 4, false);

  for (uint8_t y = 0; y < H; y++)
    for (uint8_t i = 0; i < W/8; i++) {
      uint8_t x = i * 32;
      for (uint8_t bits = s.body[y][i]; bits; bits >>= 1, x += 4)
        if (bits & 1) Display::sprite(x, 8 + y*4, SEGMENT, 3);
    }
  Display::sprite(s.foodX*4, 8 + s.foodY*4, FOOD, 4);
  if (s.bonusLeft) Display::sprite(s.bonusX*4, 8 + s.bonusY*4, BONUS, 4);
}

extern const Game GAME_SNAKE PROGMEM = { "Snake", snake_init, snake_update, snake_draw };
