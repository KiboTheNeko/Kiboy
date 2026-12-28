// Plays the real game code on the PC: bots that play well, bots that play badly, and bots that
// mash buttons. Checks that every game can be scored in, can be lost, and never breaks its memory.
#include "Arduino.h"
#include "../../src/Game.h"
#include "../../src/Display.h"
#include "../../src/Input.h"
#include "../../src/Mic.h"
#include "../../src/Sound.h"
#include <stdio.h>
#include <functional>

// ---- fakes ----
alignas(8) uint8_t gameMemory[GAME_MEMORY];
static uint16_t score;
static int ended; // 1 lost, 2 won
void Play::score(uint16_t p) { ::score += p; }
uint16_t Play::points() { return ::score; }
void Play::over(bool won) { ended = won ? 2 : 1; }

static uint8_t held, fresh;
bool Input::pressed(Button b) { return fresh >> b & 1; }
bool Input::down(Button b) { return held >> b & 1; }
bool Mic::blow() { return false; }
void Mic::begin() {}
const uint16_t Sound::WIN[] = {0}, Sound::LOSE[] = {0}, Sound::HURT[] = {0}, Sound::LEVEL[] = {0};
void Sound::beep(uint16_t f, uint16_t) { if (f < 31) { puts("beep too low"); exit(1); } }
void Sound::play(const uint16_t*) {}

static uint8_t screen[64][128];
static void put(int x, int y, bool on) { if (x >= 0 && x < 128 && y >= 0 && y < 64) screen[y][x] = on; }
void Display::box(int16_t x, int16_t y, int16_t w, int16_t h, bool on) {
  for (int i = 0; i < w; i++) for (int j = 0; j < h; j++) put(x + i, y + j, on);
}
void Display::frame(int16_t x, int16_t y, uint8_t w, uint8_t h) { box(x,y,w,1); box(x,y+h-1,w,1); box(x,y,1,h); box(x+w-1,y,1,h); }
void Display::sprite(int16_t x, int8_t y, const uint8_t* c, uint8_t w) {
  for (int i = 0; i < w; i++) for (int j = 0; j < 8; j++) if (c[i] >> j & 1) put(x + i, y + j, true);
}
static uint8_t chars(uint8_t x, uint8_t row, const char* s) {
  size_t end = x + strlen(s) * 6;
  if (end > 129 || row > 7) { printf("text \"%s\" does not fit at %d\n", s, x); exit(1); }
  return end;
}
uint8_t Display::text(uint8_t x, uint8_t row, const __FlashStringHelper* s, bool) { return chars(x, row, (const char*)s); }
uint8_t Display::number(uint8_t x, uint8_t row, uint16_t v, bool) { char b[8]; sprintf(b, "%d", v); return chars(x, row, b); }

// ---- the games, with access to their state ----
namespace pong {
#include "../../src/games/Pong.cpp"
}
namespace snake {
#include "../../src/games/Snake.cpp"
}
namespace flappy {
#include "../../src/games/Flappy.cpp"
}
namespace tetris {
#include "../../src/games/Tetris.cpp"
}
namespace space {
#include "../../src/games/SpaceInvaders.cpp"
}
namespace frogger {
#include "../../src/games/Frogger.cpp"
}
namespace ttt {
#include "../../src/games/TicTacToe.cpp"
}
namespace city {
#include "../../src/games/BattleCity.cpp"
}
namespace rhythm {
#include "../../src/games/Rhythm.cpp"
}

enum { U = 1, DN = 2, L = 4, R = 8, BA = 16 };
struct Result { double score; int lost, won, open; double seconds; };

// Plays rounds of up to 10 minutes. The bot returns the buttons to hold; `check` runs every step.
static Result play(const Game& g, int rounds, std::function<uint8_t(int)> bot, std::function<void()> check = [] {}) {
  Result r = {};
  for (int i = 0; i < rounds; i++) {
    srand(i + 1);
    memset(gameMemory, 0, sizeof gameMemory);
    score = 0; ended = 0; held = 0;
    g.init();
    int t = 0;
    for (; t < 61*600 && !ended; t++) {
      uint8_t now = bot(t);
      fresh = now & ~held;
      held = now;
      g.update();
      check();
      if (t % 7 == 0) g.draw();
    }
    r.score += score / (double)rounds;
    r.seconds += t / 61.0 / rounds;
    r.lost += ended == 1; r.won += ended == 2; r.open += !ended;
  }
  return r;
}

static int failures;
static void expect(bool ok, const char* what) { if (!ok) { printf("  FAIL: %s\n", what); failures++; } }
static Result report(const char* name, Result r) {
  printf("%-22s score %7.1f  lost %3d  won %3d  still playing %3d  %5.0f s per round\n", name, r.score, r.lost, r.won, r.open, r.seconds);
  return r;
}

static uint8_t mash(int t) { static uint8_t b; if (t % 9 == 0) b = t % 18 ? 0 : rand() & 31; return b; }
static uint8_t idle(int) { return 0; }

// ---- good players ----
static uint8_t pongBot(int) {
  using pong::s;
  int target = s.vx < 0 ? s.ballY/16 - 7 + (s.goalsL + s.goalsR) % 3 * 5 - 5 : 24;
  return target < s.leftY - 1 ? U : target > s.leftY + 1 ? DN : 0;
}
static uint8_t snakeBot(int t) {
  using namespace snake;
  if (t & 1) return 0;
  uint8_t best = s.dir; int bestCost = 1 << 20;
  for (uint8_t d = 0; d < 4; d++) {
    if (d == (s.dir ^ 1)) continue;
    uint8_t x = s.headX, y = s.headY;
    step(x, y, d);
    int cost = abs(x - s.foodX) + abs(y - s.foodY) + (occupied(x, y) ? 10000 : 0);
    if (cost < bestCost) { bestCost = cost; best = d; }
  }
  return 1 << best;
}
static uint8_t flappyBot(int t) {
  using namespace flappy;
  if (!s.flying) return BA;
  const Pipe* next = nullptr;
  for (const Pipe& p : s.pipes) if (p.x + PIPE_W > BIRD_X && (!next || p.x < next->x)) next = &p;
  return (t & 1) && s.birdY/16 + 6 + s.vel/16 > next->gapY + next->gap - 3 ? BA : 0;
}
static uint8_t tetrisBot(int t) {
  using namespace tetris;
  static uint8_t wantRot; static int8_t wantX; static uint16_t planned = 0xFFFF;
  if (t == 0) planned = 0xFFFF;
  if (s.clearing || (t & 1)) return 0;
  uint16_t id = s.lines * 64 + s.bag;
  if (s.y == 0 && s.x == 3 && s.rot == 0 && (planned != id || s.fall == 0)) {
    int best = 1 << 30;
    for (uint8_t r = 0; r < 4; r++) for (int8_t x = -2; x < W; x++) {
      if (!fits(r, x, 0)) continue;
      int8_t y = 0; while (fits(r, x, y + 1)) y++;
      uint16_t g[H]; memcpy(g, s.grid, sizeof g);
      for (int i = 0; i < 4; i++) { uint16_t b = rowBits(SHAPES[s.piece][r], i, x); if (b) g[y + i] |= b; }
      int cost = 0, last = -1;
      for (int i = 0; i < H; i++) if (g[i] == 1023) cost -= 76;
      for (int c = 0; c < W; c++) {
        int h = 0;
        for (int i = 0; i < H; i++) { bool on = g[i] >> c & 1; if (on && !h) h = H - i; if (!on && h) cost += 36; }
        cost += h * 51 / 10; if (last >= 0) cost += abs(h - last) * 18 / 10; last = h;
      }
      if (cost < best) { best = cost; wantRot = r; wantX = x; }
    }
    planned = id;
  }
  if (s.rot != wantRot) return BA;
  if (s.x < wantX) return R;
  if (s.x > wantX) return L;
  return U;
}
static uint8_t spaceBot(int t) {
  using namespace space;
  for (const Bomb& b : s.bombs) // dodge
    if (b.y > 36 && b.x + 3 >= s.shipX && b.x <= s.shipX + 11) return b.x < s.shipX + 4 ? (s.shipX < 118 ? R : L) : (s.shipX > 1 ? L : R);
  int target = 0, bestRow = -1, distance = 999;
  for (int r = 0; r < ROWS; r++) for (int c = 0; c < COLS; c++) if (s.alive[r] >> c & 1) {
    int x = (uint8_t)(s.x + c*PITCH), d = abs(x - s.shipX);
    if (d < distance) { distance = d; bestRow = r; target = x + (s.dir > 0 ? 3 : -3); }
  }
  (void)bestRow;
  return (target < s.shipX ? L : target > s.shipX ? R : 0) | BA;
}
static bool frogSafe(int row, int x16, int ahead) {
  using namespace frogger;
  if (row == 0 || row == START_ROW || row == 4) return true;
  Lane l = lane(row);
  int m = ((x16 + FROG_W/2*16 - s.offset[row]) / 16) & (l.period - 1);
  if (row < 4) return m > 3 && m < l.width - 4;
  for (int k = 0; k <= ahead; k++) {
    int q = ((x16 + FROG_W/2*16 - s.offset[row] - l.speed * k) / 16) & (l.period - 1);
    if (q < l.width + 3 || q > l.period - 4) return false;
  }
  return true;
}
static uint8_t frogBot(int t) {
  using namespace frogger;
  if (s.dying || t % 4) return 0;
  int x = s.x / 16 + FROG_W/2;
  if (s.row == 1) { // wait for a free home
    for (int i = 0; i < HOMES; i++) if (!(s.homes >> i & 1) && x > homeX(i) + 1 && x < homeX(i) + HOME_W - 2) return U;
    int m = ((s.x + FROG_W/2*16 - s.offset[1]) / 16) & 63;
    if (x > 110 && m > 12) return L;
    return 0;
  }
  if (frogSafe(s.row - 1, s.x, 22)) return U;
  if (s.row >= 5 && s.row < START_ROW && !frogSafe(s.row, s.x, 12)) return s.row < 7 && frogSafe(s.row + 1, s.x, 8) ? DN : L;
  if (s.row < 4 && x > 104) return L;
  if (s.row < 4 && x < 20) return R;
  return 0;
}
static uint8_t tttBot(int t) {
  using namespace ttt;
  if (s.result || s.turn != YOU || (t & 1)) return 0;
  int8_t c = winningCell(YOU);
  if (c < 0) c = winningCell(CPU);
  static const uint8_t ORDER[] = { 0, 8, 2, 6, 4, 1, 3, 5, 7 };
  for (int i = 0; c < 0; i++) if (!s.grid[ORDER[i]]) c = ORDER[i];
  if (s.cursorX != c % 3) return R;
  if (s.cursorY != c / 3) return DN;
  return BA;
}
static uint8_t cityBot(int t) {
  using namespace city;
  static uint8_t dir; static int until;
  if (t == 0) until = 0;
  const Tank& p = s.tanks[0];
  for (int i = 1; i < TANKS; i++) { // face an enemy in the same row or column
    const Tank& e = s.tanks[i];
    if (!e.alive) continue;
    if (abs(e.x - p.x) < 5) return (e.y < p.y ? U : DN) | (abs(e.y - p.y) < 90 ? BA : 0);
    if (abs(e.y - p.y) < 5) return (e.x < p.x ? L : R) | BA;
  }
  if (t >= until) { dir = rand() % 3 ? (p.x < 52 ? R : L) : 1 << rand() % 4; until = t + 20 + rand() % 40; }
  return dir | BA;
}
static uint8_t rhythmBot(int) {
  using namespace rhythm;
  static const uint8_t KEYS[] = { L, DN, U, R, BA };
  uint8_t keys = 0;
  for (const Note& n : s.notes) if (n.y == HIT_Y - 1) keys |= KEYS[n.lane];
  return keys;
}

// ---- things that must always hold ----
static void snakeCheck() {
  using namespace snake;
  int cells = 0;
  for (auto& row : s.body) for (uint8_t b : row) cells += __builtin_popcount(b);
  if (!ended && cells != s.length) { printf("snake has %d cells, length %d\n", cells, s.length); exit(1); }
}
static void tetrisCheck() {
  for (uint16_t row : tetris::s.grid) if (row >> tetris::W) { puts("block outside the board"); exit(1); }
}
static void cityCheck() {
  using namespace city;
  int n = 0;
  for (int i = 1; i < TANKS; i++) n += s.tanks[i].alive;
  if (n != s.enemies) { puts("enemy count is wrong"); exit(1); }
  for (const Tank& t : s.tanks) if (t.alive && (t.x > FIELD_W - SIZE || t.y > FIELD_H - SIZE)) { puts("tank left the field"); exit(1); }
}
static void spaceCheck() {
  int n = 0;
  for (uint8_t r : space::s.alive) n += __builtin_popcount(r);
  if (n != space::s.count) { puts("invader count is wrong"); exit(1); }
}

int main() {
  struct { const char* name; const Game& g; std::function<uint8_t(int)> good; std::function<void()> check; int rounds; double minScore; } all[] = {
    { "Pong", pong::GAME_PONG, pongBot, [] {}, 60, 30 },
    { "Snake", snake::GAME_SNAKE, snakeBot, snakeCheck, 60, 200 },
    { "Flappy", flappy::GAME_FLAPPY, flappyBot, [] {}, 60, 20 },
    { "Tetris", tetris::GAME_TETRIS, tetrisBot, tetrisCheck, 20, 500 },
    { "SpaceInv", space::GAME_SPACE, spaceBot, spaceCheck, 40, 600 },
    { "Frogger", frogger::GAME_FROGGER, frogBot, [] {}, 40, 100 },
    { "TicTacToe", ttt::GAME_TICTACTOE, tttBot, [] {}, 200, 1 },
    { "BattleCity", city::GAME_BATTLECITY, cityBot, cityCheck, 60, 60 },
    { "Rhythm", rhythm::GAME_RHYTHM, rhythmBot, [] {}, 5, 300 },
  };
  for (auto& t : all) {
    Result good = report(t.name, play(t.g, t.rounds, t.good, t.check));
    Result bad = report("  mashing buttons", play(t.g, t.rounds, mash, t.check));
    Result none = report("  not playing", play(t.g, 5, idle, t.check));
    expect(good.score >= t.minScore, "a good player should score more");
    expect(good.score > bad.score, "playing well should beat mashing buttons");
    expect(bad.lost > 0, "it must be possible to lose");
    expect(none.won == 0, "doing nothing must not win");
  }
  puts(failures ? "FAILED" : "all games ok");
  return failures != 0;
}
