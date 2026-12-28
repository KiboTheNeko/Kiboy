#include "../Game.h"
#include "../Display.h"
#include "../Input.h"
#include "../Sound.h"

// LEFT/RIGHT move, A rotates, DOWN falls faster, UP drops.

static const uint8_t W = 10, H = 16;
static const uint8_t LEFT_EDGE = 44; // board position in pixels
static const uint8_t CLEAR_FRAMES = 20, LOCK_FRAMES = 30;

// 4x4 cells per rotation, highest bit is the top left cell
static const uint16_t SHAPES[7][4] PROGMEM = {
  { 0x0F00, 0x2222, 0x00F0, 0x4444 }, // I
  { 0x44C0, 0x8E00, 0x6440, 0x0E20 }, // J
  { 0x4460, 0x0E80, 0xC440, 0x2E00 }, // L
  { 0x6600, 0x6600, 0x6600, 0x6600 }, // O
  { 0x06C0, 0x8C40, 0x6C00, 0x4620 }, // S
  { 0x0E40, 0x4C40, 0x4E00, 0x4640 }, // T
  { 0x0C60, 0x4C80, 0xC600, 0x2640 }, // Z
};
static const uint8_t FALL_FRAMES[] PROGMEM = { 45, 38, 32, 27, 22, 18, 14, 11, 9, 7, 5, 4 };

namespace {
struct State {
  uint16_t grid[H]; // bit per column
  uint16_t lines;
  uint16_t full;    // rows being cleared
  uint8_t clearing; // frames left of the clear animation
  uint8_t bag;      // pieces already dealt from the current set of 7
  uint8_t piece, next, rot;
  int8_t x, y;
  uint8_t fall, lock, repeat;
};
}
static State& s = gameState<State>();

static uint8_t level() { return min(s.lines / 8, (uint16_t)11); }

// Columns covered by row r of the piece at x, or 0xFFFF if it sticks out at the side
static uint16_t rowBits(uint16_t shape, uint8_t r, int8_t x) {
  uint16_t bits = 0;
  for (uint8_t c = 0; c < 4; c++) {
    if (!(shape & (0x8000 >> (r*4 + c)))) continue;
    if (x + c < 0 || x + c >= W) return 0xFFFF;
    bits |= 1 << (x + c);
  }
  return bits;
}

static bool fits(uint8_t rot, int8_t x, int8_t y) {
  uint16_t shape = pgm_read_word(&SHAPES[s.piece][rot]);
  for (uint8_t r = 0; r < 4; r++) {
    uint16_t bits = rowBits(shape, r, x);
    if (bits && (bits == 0xFFFF || y + r >= H || (s.grid[y + r] & bits))) return false;
  }
  return true;
}

static uint8_t deal() {
  if (s.bag == 0x7F) s.bag = 0;
  uint8_t p;
  do p = rand() % 7; while (s.bag & (1 << p));
  s.bag |= 1 << p;
  return p;
}

static void spawn() {
  s.piece = s.next;
  s.next = deal();
  s.rot = s.y = s.fall = s.lock = 0;
  s.x = 3;
  if (!fits(0, s.x, 0)) Play::over();
}

static void tetris_init() {
  s.next = deal();
  spawn();
}

static void settle() {
  uint16_t shape = pgm_read_word(&SHAPES[s.piece][s.rot]);
  uint8_t rows = 0;
  for (uint8_t r = 0; r < 4; r++) {
    uint16_t bits = rowBits(shape, r, s.x);
    if (!bits) continue;
    s.grid[s.y + r] |= bits;
    if (s.grid[s.y + r] == (1 << W) - 1) {
      s.full |= 1 << (s.y + r);
      rows++;
    }
  }
  if (!rows) {
    Sound::beep(200, 20);
    return spawn();
  }
  static const uint8_t POINTS[] PROGMEM = { 10, 30, 50, 80 };
  Play::score(pgm_read_byte(&POINTS[rows - 1]) * (level() + 1));
  uint8_t before = level();
  s.lines += rows;
  if (level() != before || rows == 4) Sound::play(Sound::LEVEL);
  else Sound::beep(1000, 80);
  s.clearing = CLEAR_FRAMES;
}

static void removeFullRows() {
  uint8_t to = H;
  for (uint8_t from = H; from--; )
    if (!(s.full & (1 << from))) s.grid[--to] = s.grid[from];
  while (to) s.grid[--to] = 0;
  s.full = 0;
}

static void shift(int8_t dx) {
  if (fits(s.rot, s.x + dx, s.y)) s.x += dx;
}

static void tetris_update() {
  if (s.clearing) {
    if (--s.clearing == 0) {
      removeFullRows();
      spawn();
    }
    return;
  }

  if (Input::pressed(Input::Button::A)) {
    // next to a wall or block, try a little to the side
    static const int8_t KICKS[] PROGMEM = { 0, 1, -1, 2, -2 };
    uint8_t rot = (s.rot + 1) % 4;
    for (uint8_t i = 0; i < sizeof KICKS; i++) {
      int8_t x = s.x + (int8_t)pgm_read_byte(&KICKS[i]);
      if (!fits(rot, x, s.y)) continue;
      s.rot = rot;
      s.x = x;
      Sound::beep(500, 15);
      break;
    }
  }

  // move once, then repeat while held
  bool left = Input::down(Input::Button::LEFT), right = Input::down(Input::Button::RIGHT);
  if (Input::pressed(Input::Button::LEFT)) { shift(-1); s.repeat = 0; }
  else if (Input::pressed(Input::Button::RIGHT)) { shift(1); s.repeat = 0; }
  else if (left != right && ++s.repeat >= 13) { shift(left ? -1 : 1); s.repeat = 10; }

  if (Input::pressed(Input::Button::UP)) {
    while (fits(s.rot, s.x, s.y + 1)) { s.y++; Play::score(1); }
    return settle();
  }

  if (!fits(s.rot, s.x, s.y + 1)) {
    // resting on something: a moment to slide or rotate before it locks
    if (++s.lock >= LOCK_FRAMES) settle();
    return;
  }
  uint8_t frames = pgm_read_byte(&FALL_FRAMES[level()]);
  if (Input::down(Input::Button::DOWN) && frames > 3) frames = 3;
  if (++s.fall >= frames) {
    s.fall = s.lock = 0;
    s.y++;
  }
}

static void drawPiece(uint8_t piece, uint8_t rot, uint8_t x, uint8_t y) {
  static const uint8_t BLOCK[] PROGMEM = { 7, 7, 7 };
  uint16_t shape = pgm_read_word(&SHAPES[piece][rot]);
  for (uint8_t i = 0; i < 16; i++, shape <<= 1)
    if (shape & 0x8000) Display::sprite(x + i%4*4, y + i/4*4, BLOCK, 3);
}

static void tetris_draw() {
  static const uint8_t SETTLED[] PROGMEM = { 7, 5, 7 };
  Display::box(LEFT_EDGE - 2, 0, 1, 64);
  Display::box(LEFT_EDGE + W*4, 0, 1, 64);
  for (uint8_t y = 0; y < H; y++) {
    if ((s.full & (1 << y)) && (s.clearing & 4)) continue; // blink
    uint8_t x = LEFT_EDGE;
    for (uint16_t bits = s.grid[y]; bits; bits >>= 1, x += 4)
      if (bits & 1) Display::sprite(x, y*4, SETTLED, 3);
  }
  if (!s.clearing) drawPiece(s.piece, s.rot, LEFT_EDGE + s.x*4, s.y*4);

  Display::text(2, 0, F("SCORE"));
  Display::number(2, 1, Play::points());
  Display::text(2, 3, F("LINES"));
  Display::number(2, 4, s.lines);
  Display::text(2, 6, F("LEVEL"));
  Display::number(2, 7, level() + 1);
  Display::text(94, 0, F("NEXT"));
  drawPiece(s.next, 0, 98, 12);
}

extern const Game GAME_TETRIS PROGMEM = { "Tetris", tetris_init, tetris_update, tetris_draw };
