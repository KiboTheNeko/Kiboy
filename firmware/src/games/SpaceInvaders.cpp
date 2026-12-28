#include "../Game.h"
#include "../Display.h"
#include "../Input.h"
#include "../Sound.h"

// The fewer invaders are left, the faster they march. Every wave starts faster than the last.

static const uint8_t ROWS = 3, COLS = 8, PITCH = 12;
static const uint8_t SHIP_Y = 57, SHIELD_Y = 48, SHIELD_W = 12, SHIELDS = 3, BOMBS = 3;

namespace {
struct Bomb { uint8_t x, y; }; // y = 0: not in use
struct State {
  uint8_t alive[ROWS]; // bit per column
  uint8_t count;
  uint8_t x, y;        // top left invader
  int8_t dir;
  uint8_t wait, frame;
  uint8_t shipX, lives, wave;
  Bomb shot, bombs[BOMBS];
  uint8_t shields[SHIELDS][SHIELD_W]; // 6 pixels per column
  int16_t ufoX;        // -16: not flying
  uint16_t ufoWait;
  uint8_t dying;       // frames until the next ship
  uint8_t boomX, boomY, boom;
};
}
static State& s = gameState<State>();

static uint8_t shieldX(uint8_t i) { return 18 + i*40; }

static void newWave() {
  memset(s.alive, 0xFF, sizeof s.alive);
  s.count = ROWS * COLS;
  s.x = 16;
  s.y = 16;
  s.dir = 2;
  s.wait = 60;
  s.shot.y = 0;
  memset(s.bombs, 0, sizeof s.bombs);
  for (uint8_t i = 0; i < SHIELDS; i++)
    for (uint8_t c = 0; c < SHIELD_W; c++)
      s.shields[i][c] = c == 0 || c == SHIELD_W-1 ? 0x3E : c > 3 && c < 8 ? 0x0F : 0x3F;
  s.ufoX = -16;
  s.ufoWait = 500 + rand() % 500;
}

static void space_init() {
  s.shipX = 59;
  s.lives = 3;
  newWave();
}

static void explode(uint8_t x, uint8_t y) {
  s.boomX = x;
  s.boomY = y;
  s.boom = 12;
}

// True if something 4 pixels tall hits a shield; it takes a bite out of it
static bool hitShield(uint8_t x, uint8_t y) {
  for (uint8_t i = 0; i < SHIELDS; i++) {
    uint8_t c = x - shieldX(i);
    if (c >= SHIELD_W) continue;
    for (uint8_t r = 0; r < 6; r++) {
      uint8_t py = SHIELD_Y + r;
      if (py < y || py > y + 3 || !(s.shields[i][c] & (1 << r))) continue;
      uint8_t bite = (7 << r) >> 1;
      s.shields[i][c] &= ~bite;
      if (c > 0) s.shields[i][c-1] &= ~bite;
      if (c < SHIELD_W-1) s.shields[i][c+1] &= ~bite;
      return true;
    }
  }
  return false;
}

static void moveShot() {
  if (!s.shot.y) return;
  if (s.shot.y < 11) { s.shot.y = 0; return; }
  s.shot.y -= 3;
  if (hitShield(s.shot.x, s.shot.y)) { s.shot.y = 0; return; }

  if (s.shot.y < 16 && s.shot.x >= s.ufoX && s.shot.x < s.ufoX + 12) {
    explode(max(s.ufoX, (int16_t)0) + 2, 8);
    s.ufoX = -16;
    s.shot.y = 0;
    Play::score(50);
    Sound::play(Sound::LEVEL);
    return;
  }

  uint8_t col = (uint8_t)(s.shot.x - s.x) / PITCH, row = (uint8_t)(s.shot.y - s.y) / 8;
  if (s.shot.x < s.x || s.shot.y < s.y || col >= COLS || row >= ROWS) return;
  if ((uint8_t)(s.shot.x - s.x) % PITCH > 7 || !(s.alive[row] & (1 << col))) return;
  s.alive[row] &= ~(1 << col);
  s.count--;
  s.shot.y = 0;
  explode(s.x + col*PITCH, s.y + row*8);
  Play::score((ROWS - row) * 10);
  Sound::beep(300, 40);
}

static void loseShip() {
  s.dying = 80;
  s.shot.y = 0;
  memset(s.bombs, 0, sizeof s.bombs);
  explode(s.shipX, SHIP_Y - 1);
  Sound::play(Sound::HURT);
}

static void moveBombs() {
  for (Bomb& b : s.bombs) {
    if (!b.y) {
      // a random column drops one from its lowest invader
      uint8_t col = rand() % COLS;
      if (rand() % 128 > 1 + min(s.wave, (uint8_t)4)) continue;
      for (int8_t row = ROWS - 1; row >= 0; row--) {
        if (!(s.alive[row] & (1 << col))) continue;
        b.x = s.x + col*PITCH + 3;
        b.y = s.y + row*8 + 8;
        break;
      }
      continue;
    }
    b.y++;
    if (hitShield(b.x, b.y) || b.y > 60) { b.y = 0; continue; }
    if (b.y + 3 >= SHIP_Y && b.x >= s.shipX && b.x < s.shipX + 9) return loseShip();
  }
}

static void march() {
  if (s.wait) { s.wait--; return; }
  uint8_t faster = min(s.wave * 3, 15);
  s.wait = s.count + 2 > faster ? s.count + 2 - faster : 1;
  s.frame ^= 1;
  Sound::beep(s.frame ? 90 : 110, 15);

  uint8_t columns = 0, lowest = 0;
  for (uint8_t r = 0; r < ROWS; r++)
    if (s.alive[r]) { columns |= s.alive[r]; lowest = r; }
  uint8_t left = 0, right = COLS - 1;
  while (!(columns & (1 << left))) left++;
  while (!(columns & (1 << right))) right--;

  // x may wrap below 0 when the left columns are gone, the sums below still work in 8 bits
  uint8_t l = s.x + left*PITCH, r = s.x + right*PITCH + 8;
  if ((s.dir > 0 && r >= 126) || (s.dir < 0 && l <= 2)) {
    s.dir = -s.dir;
    s.y += 3;
    uint8_t bottom = s.y + lowest*8 + 8;
    if (bottom > SHIELD_Y) memset(s.shields, 0, sizeof s.shields);
    if (bottom > SHIP_Y) Play::over();
  } else {
    s.x += s.dir;
  }
}

static void space_update() {
  if (s.boom) s.boom--;
  if (s.dying) {
    if (--s.dying == 0) {
      if (--s.lives == 0) return Play::over();
      s.shipX = 59;
    }
    return;
  }

  if (Input::down(Input::Button::LEFT) && s.shipX > 0) s.shipX--;
  if (Input::down(Input::Button::RIGHT) && s.shipX < 119) s.shipX++;
  if (Input::down(Input::Button::A) && !s.shot.y) {
    s.shot.x = s.shipX + 4;
    s.shot.y = SHIP_Y - 4;
    Sound::beep(1400, 20);
  }

  if (s.ufoX > -16) {
    if (++s.ufoX > 127) s.ufoX = -16;
  } else if (--s.ufoWait == 0) {
    s.ufoX = -12;
    s.ufoWait = 700 + rand() % 700;
  }

  moveShot();
  if (!s.count) {
    s.wave++;
    Play::score(50);
    Sound::play(Sound::LEVEL);
    return newWave();
  }
  march();
  moveBombs();
}

static void space_draw() {
  static const uint8_t INVADERS[ROWS][2][8] PROGMEM = {
    { { 0x18, 0x5C, 0x36, 0x5F, 0x5F, 0x36, 0x5C, 0x18 }, { 0x58, 0x3C, 0x16, 0x3F, 0x3F, 0x16, 0x3C, 0x58 } },
    { { 0x1E, 0x38, 0x6D, 0x3A, 0x3A, 0x6D, 0x38, 0x1E }, { 0x70, 0x18, 0x7D, 0x1A, 0x1A, 0x7D, 0x18, 0x70 } },
    { { 0x4C, 0x6E, 0x3A, 0x1B, 0x1B, 0x3A, 0x6E, 0x4C }, { 0x0C, 0x6E, 0x7A, 0x1B, 0x1B, 0x7A, 0x6E, 0x0C } },
  };
  static const uint8_t SHIP[] PROGMEM = { 0x38, 0x3C, 0x3C, 0x3E, 0x3F, 0x3E, 0x3C, 0x3C, 0x38 };
  static const uint8_t UFO[] PROGMEM = { 0x08, 0x1C, 0x3C, 0x1E, 0x36, 0x1E, 0x1E, 0x36, 0x1E, 0x3C, 0x1C, 0x08 };
  static const uint8_t BOOM[] PROGMEM = { 0x49, 0x2A, 0x00, 0x63, 0x00, 0x2A, 0x49 };
  static const uint8_t BOMB[] PROGMEM = { 0x05, 0x0A };

  Display::number(Display::text(0, 0, F("SCORE ")), 0, Play::points());
  for (uint8_t i = 1; i < s.lives; i++) Display::sprite(128 - i*12, 0, SHIP, 9);

  for (uint8_t r = 0; r < ROWS; r++)
    for (uint8_t c = 0; c < COLS; c++)
      if (s.alive[r] & (1 << c)) Display::sprite((uint8_t)(s.x + c*PITCH), s.y + r*8, INVADERS[r][s.frame], 8);

  for (uint8_t i = 0; i < SHIELDS; i++)
    for (uint8_t c = 0; c < SHIELD_W; c++)
      for (uint8_t bits = s.shields[i][c], y = SHIELD_Y; bits; bits >>= 1, y++)
        if (bits & 1) Display::box(shieldX(i) + c, y, 1, 1);

  if (!s.dying) Display::sprite(s.shipX, SHIP_Y, SHIP, 9);
  if (s.shot.y) Display::box(s.shot.x, s.shot.y, 1, 4);
  for (const Bomb& b : s.bombs)
    if (b.y) Display::sprite(b.x, b.y, BOMB, 2);
  if (s.ufoX > -16) Display::sprite(s.ufoX, 8, UFO, 12);
  if (s.boom) Display::sprite(s.boomX, s.boomY, BOOM, 7);
}

extern const Game GAME_SPACE PROGMEM = { "SpaceInv", space_init, space_update, space_draw };
