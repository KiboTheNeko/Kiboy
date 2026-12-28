#include "../Game.h"
#include "../Display.h"
#include "../Input.h"
#include "../Sound.h"

// Defend the base at the bottom. Bullets break bricks, steel stops them.
// The field is 14x8 tiles of 8 pixels; bricks break in 4x4 pixel cells.

static const uint8_t FIELD_W = 112, FIELD_H = 64, SIZE = 8;
static const uint8_t BASE_X = 48, BASE_Y = 56;
static const uint8_t TANKS = 4; // the player is tank 0
static const uint8_t NO_BULLET = 0xFF;

// One row per tile row: bricks, then steel. The highest of the 14 bits is the left tile.
static const uint16_t LEVELS[][8][2] PROGMEM = {
  { { 0b00000000000000, 0 },
    { 0b01101100110110, 0 },
    { 0b01101100110110, 0 },
    { 0b00000011000000, 0b11000000000011 },
    { 0b01100000000110, 0b00001000010000 },
    { 0b01101100110110, 0 },
    { 0b00001111000000, 0 },
    { 0b00000101000000, 0 } },
  { { 0b00010000001000, 0 },
    { 0b01010110101010, 0b00000000000000 },
    { 0b01000110000010, 0b00011000011000 },
    { 0b00110000001100, 0 },
    { 0b11100011000111, 0b00000100100000 },
    { 0b00001100110000, 0b01000000000010 },
    { 0b01101111011010, 0 },
    { 0b00000101000000, 0 } },
  { { 0b00000110000000, 0 },
    { 0b01111000011110, 0 },
    { 0b00001011010000, 0b01000000000010 },
    { 0b11001000010011, 0b00000011000000 },
    { 0b00111000011100, 0 },
    { 0b01000110010010, 0b00100000000100 },
    { 0b01001111010010, 0 },
    { 0b00100101000100, 0 } },
};
static const uint8_t LEVEL_COUNT = sizeof LEVELS / sizeof LEVELS[0];

namespace {
struct Tank {
  uint8_t x, y, dir;      // dir is an Input::Button
  uint8_t alive;
  uint8_t bulletX, bulletY, bulletDir;
};
struct State {
  uint32_t bricks[16];    // bit per 4x4 cell, bit 0 is the left one
  Tank tanks[TANKS];
  uint8_t lives, level;
  uint8_t toSpawn, enemies; // still to come, on the field
  uint8_t spawnWait;
  uint8_t shield;         // frames the new player tank cannot be hit, or until it appears
  uint8_t clock;
  uint8_t boomX, boomY, boom;
};
}
static State& s = gameState<State>();

static uint8_t mapRow() { return s.level % LEVEL_COUNT; }

static void step(uint8_t& x, uint8_t& y, uint8_t dir, uint8_t distance) {
  switch (dir) {
    case Input::UP:    y -= distance; break;
    case Input::DOWN:  y += distance; break;
    case Input::LEFT:  x -= distance; break;
    case Input::RIGHT: x += distance; break;
  }
}

static bool steelAt(uint8_t x, uint8_t y) {
  return pgm_read_word(&LEVELS[mapRow()][y/8][1]) & (0x2000 >> (x/8));
}
static bool brickAt(uint8_t x, uint8_t y) { return s.bricks[y/4] & (1UL << (x/4)); }
static bool baseAt(uint8_t x, uint8_t y) { return y >= BASE_Y && (uint8_t)(x - BASE_X) < SIZE; }

static bool overlap(uint8_t x, uint8_t y, const Tank& t) {
  return t.alive && abs(x - t.x) < SIZE && abs(y - t.y) < SIZE;
}

static bool blocked(const Tank& t, uint8_t x, uint8_t y) {
  if (x > FIELD_W - SIZE || y > FIELD_H - SIZE) return true; // also below 0, which wraps around
  for (uint8_t py = y; ; py = min(py + 4, y + SIZE - 1)) {
    for (uint8_t px = x; ; px = min(px + 4, x + SIZE - 1)) {
      if (brickAt(px, py) || steelAt(px, py) || baseAt(px, py)) return true;
      if (px == x + SIZE - 1) break;
    }
    if (py == y + SIZE - 1) break;
  }
  // tanks that already touch may move apart
  for (const Tank& other : s.tanks)
    if (&other != &t && overlap(x, y, other) && !overlap(t.x, t.y, other)) return true;
  return false;
}

// Turns, or drives one pixel. False if something is in the way.
static bool drive(Tank& t, uint8_t dir) {
  if (dir != t.dir) {
    if ((dir ^ t.dir) > 1) { // a quarter turn: line up with the 4 pixel cells to fit through gaps
      if (dir < Input::LEFT) t.x = (t.x + 2) & ~3;
      else t.y = (t.y + 2) & ~3;
    }
    t.dir = dir;
  }
  uint8_t x = t.x, y = t.y;
  step(x, y, dir, 1);
  if (blocked(t, x, y)) return false;
  t.x = x;
  t.y = y;
  return true;
}

static void fire(Tank& t) {
  if (t.bulletX != NO_BULLET) return;
  t.bulletX = t.x + 3;
  t.bulletY = t.y + 3;
  t.bulletDir = t.dir;
}

static void spawnPlayer() {
  Tank& p = s.tanks[0];
  p.x = 24;
  p.y = 56;
  p.dir = Input::UP;
  p.alive = true;
  s.shield = 120;
}

static void newLevel() {
  for (uint8_t y = 0; y < 16; y++) {
    uint16_t row = pgm_read_word(&LEVELS[mapRow()][y/2][0]);
    s.bricks[y] = 0;
    for (uint8_t x = 0; x < 14; x++)
      if (row & (0x2000 >> x)) s.bricks[y] |= 3UL << (x*2);
  }
  for (Tank& t : s.tanks) {
    t.alive = false;
    t.bulletX = NO_BULLET;
  }
  s.enemies = 0;
  s.toSpawn = min(6 + s.level*2, 20);
  s.spawnWait = 30;
  spawnPlayer();
}

static void bc_init() {
  s.lives = 3;
  newLevel();
}

static void explode(uint8_t x, uint8_t y) {
  s.boomX = x;
  s.boomY = y;
  s.boom = 15;
}

static void spawnEnemy() {
  if (!s.toSpawn || s.enemies >= (s.level ? 3 : 2)) return;
  if (s.spawnWait) { s.spawnWait--; return; }
  s.spawnWait = 100;
  uint8_t x = rand() % 3 * 52; // left, middle or right
  for (const Tank& t : s.tanks) if (overlap(x, 0, t)) return;
  for (uint8_t i = 1; i < TANKS; i++) {
    Tank& t = s.tanks[i];
    if (t.alive || t.bulletX != NO_BULLET) continue;
    t.x = x;
    t.y = 0;
    t.dir = Input::DOWN;
    t.alive = true;
    s.toSpawn--;
    s.enemies++;
    // starting positions are always free
    for (uint8_t y = 0; y < 2; y++) s.bricks[y] &= ~(7UL << (x/4));
    return;
  }
}

static void moveEnemy(Tank& t) {
  bool stuck = !drive(t, t.dir);
  if (stuck || rand() % 64 == 0) {
    uint8_t dir = rand() % 4;
    if (rand() % 8 < 2 + min(s.level, (uint8_t)3)) dir = t.y < BASE_Y - 8 ? Input::DOWN : t.x < BASE_X ? Input::RIGHT : Input::LEFT;
    drive(t, dir);
  }
  // shoot more often when a wall is in the way
  if (rand() % 128 < (stuck ? 8 : 2) + min(s.level, (uint8_t)5)) fire(t);
}

static void hitTank(uint8_t i) {
  Tank& t = s.tanks[i];
  if (i == 0 && s.shield) return;
  t.alive = false;
  explode(t.x, t.y);
  if (i) {
    s.enemies--;
    Play::score(10);
    Sound::beep(250, 80);
  } else {
    s.lives--;
    s.shield = 60; // until the next tank appears
    Sound::play(Sound::HURT);
  }
}

// Moves a bullet by one pixel; false when it is gone
static bool moveBullet(uint8_t owner) {
  Tank& t = s.tanks[owner];
  uint8_t x = t.bulletX, y = t.bulletY;
  step(x, y, t.bulletDir, 1);
  if (x > FIELD_W - 2 || y > FIELD_H - 2) return false;
  t.bulletX = x;
  t.bulletY = y;

  bool stopped = false;
  // 2x2 pixels in the middle of the tank, so it breaks a gap as wide as a tank
  for (uint8_t i = 0; i < 4; i++) {
    uint8_t px = x + i%2, py = y + i/2;
    if (steelAt(px, py)) stopped = true;
    if (brickAt(px, py)) {
      s.bricks[py/4] &= ~(1UL << (px/4));
      stopped = true;
    }
  }
  if (stopped) return false;

  if (baseAt(x, y)) {
    if (owner) {
      explode(BASE_X, BASE_Y);
      Play::over();
    }
    return false;
  }
  for (uint8_t i = 0; i < TANKS; i++) {
    Tank& other = s.tanks[i];
    if ((i == 0) == (owner == 0)) continue; // no friendly fire
    if (other.alive && (uint8_t)(x + 1 - other.x) < SIZE + 1 && (uint8_t)(y + 1 - other.y) < SIZE + 1) {
      hitTank(i);
      return false;
    }
    // two bullets cancel each other out
    if (other.bulletX != NO_BULLET && abs(other.bulletX - x) < 3 && abs(other.bulletY - y) < 3) {
      other.bulletX = NO_BULLET;
      return false;
    }
  }
  return true;
}

static void bc_update() {
  s.clock++;
  if (s.boom) s.boom--;

  Tank& player = s.tanks[0];
  if (s.shield && --s.shield == 0 && !player.alive) {
    if (!s.lives) return Play::over();
    spawnPlayer();
  }
  if (player.alive) {
    if (s.clock & 1)
      for (uint8_t b = Input::UP; b <= Input::RIGHT; b++)
        if (Input::down((Input::Button)b)) { drive(player, b); break; }
    if (Input::down(Input::Button::A) && player.bulletX == NO_BULLET) {
      fire(player);
      Sound::beep(1000, 20);
    }
  }

  spawnEnemy();
  for (uint8_t i = 1; i < TANKS; i++)
    if (s.tanks[i].alive && (s.clock + i) % 3 == 0) moveEnemy(s.tanks[i]);

  for (uint8_t i = 0; i < TANKS; i++) {
    Tank& t = s.tanks[i];
    for (uint8_t n = 0; n < 2 && t.bulletX != NO_BULLET; n++)
      if (!moveBullet(i)) t.bulletX = NO_BULLET;
  }

  if (!s.toSpawn && !s.enemies && !s.boom) {
    s.level++;
    Play::score(50);
    Sound::play(Sound::WIN);
    newLevel();
  }
}

static void bc_draw() {
  static const uint8_t PLAYER[4][8] PROGMEM = {
    { 0xFE, 0xFE, 0x3C, 0x3F, 0x3F, 0x3C, 0xFE, 0xFE }, // up
    { 0x7F, 0x7F, 0x3C, 0xFC, 0xFC, 0x3C, 0x7F, 0x7F }, // down
    { 0x18, 0xDB, 0xFF, 0xFF, 0xFF, 0xFF, 0xC3, 0xC3 }, // left
    { 0xC3, 0xC3, 0xFF, 0xFF, 0xFF, 0xFF, 0xDB, 0x18 }, // right
  };
  static const uint8_t ENEMY[4][8] PROGMEM = {
    { 0xFE, 0xAA, 0x3C, 0x27, 0x27, 0x3C, 0xAA, 0xFE },
    { 0x7F, 0x55, 0x3C, 0xE4, 0xE4, 0x3C, 0x55, 0x7F },
    { 0x18, 0xDB, 0xBD, 0xE7, 0xA5, 0xFF, 0x81, 0xC3 },
    { 0xC3, 0x81, 0xFF, 0xA5, 0xE7, 0xBD, 0xDB, 0x18 },
  };
  static const uint8_t BRICK[] PROGMEM = { 0x0B, 0x0B, 0x0E, 0x0E };
  static const uint8_t STEEL[] PROGMEM = { 0xFF, 0x81, 0xBD, 0xBD, 0xBD, 0xBD, 0x81, 0xFF };
  static const uint8_t BASE[] PROGMEM = { 0xE0, 0xF8, 0x9C, 0x9F, 0x9F, 0x9C, 0xF8, 0xE0 };
  static const uint8_t BOOM[] PROGMEM = { 0x91, 0x52, 0x24, 0xC3, 0xC3, 0x24, 0x4A, 0x89 };

  for (uint8_t y = 0; y < 16; y++) {
    uint8_t x = 0;
    for (uint32_t row = s.bricks[y]; row; row >>= 8) // byte by byte is much faster than 32 bits
      for (uint8_t bits = row, i = 0; i < 8; i++, bits >>= 1, x += 4)
        if (bits & 1) Display::sprite(x, y*4, BRICK, 4);
  }
  for (uint8_t y = 0; y < 8; y++) {
    uint16_t row = pgm_read_word(&LEVELS[mapRow()][y][1]);
    for (uint8_t x = 0; row; x += 8, row = (row << 1) & 0x3FFF)
      if (row & 0x2000) Display::sprite(x, y*8, STEEL, 8);
  }
  Display::sprite(BASE_X, BASE_Y, BASE, 8);

  for (uint8_t i = 0; i < TANKS; i++) {
    const Tank& t = s.tanks[i];
    if (t.alive && (i || !(s.shield & 4))) // a protected player blinks
      Display::sprite(t.x, t.y, i ? ENEMY[t.dir] : PLAYER[t.dir], 8);
    if (t.bulletX != NO_BULLET) Display::box(t.bulletX, t.bulletY, 2, 2);
  }
  if (s.boom) Display::sprite(s.boomX, s.boomY, BOOM, 8);

  Display::box(FIELD_W, 0, 1, 64);
  Display::sprite(117, 0, PLAYER[0], 8);
  Display::number(118, 1, s.lives);
  Display::sprite(117, 24, ENEMY[0], 8);
  Display::number(115, 4, s.toSpawn + s.enemies);
  Display::text(115, 6, F("LV"));
  Display::number(115, 7, s.level + 1);
}

extern const Game GAME_BATTLECITY PROGMEM = { "BattleCity", bc_init, bc_update, bc_draw };
