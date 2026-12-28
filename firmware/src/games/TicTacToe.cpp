#include "../Game.h"
#include "../Display.h"
#include "../Input.h"
#include "../Sound.h"

// Beat the CPU as many rounds as possible; the first lost round ends the game.
// The CPU sometimes overlooks a threat, less often the more rounds you have won.

enum { NONE, YOU, CPU, DRAW };

static const uint8_t LINES[8][3] PROGMEM = {
  {0,1,2}, {3,4,5}, {6,7,8}, {0,3,6}, {1,4,7}, {2,5,8}, {0,4,8}, {2,4,6}
};

namespace {
struct State {
  uint8_t grid[9];
  uint8_t cursorX, cursorY;
  uint8_t turn;    // YOU or CPU
  uint8_t starter;
  uint8_t result;  // NONE while playing
  uint8_t wait;    // CPU thinking time, or pause after a round
  uint8_t wins;
};
}
static State& s = gameState<State>();

static void newRound() {
  memset(s.grid, 0, sizeof s.grid);
  s.result = NONE;
  s.starter = s.starter == YOU ? CPU : YOU;
  s.turn = s.starter;
  s.wait = 40;
  s.cursorX = s.cursorY = 1;
}

static void ttt_init() { newRound(); }

// The free cell that completes a line of three for this player, or -1
static int8_t winningCell(uint8_t player) {
  for (uint8_t l = 0; l < 8; l++) {
    uint8_t count = 0;
    int8_t freeCell = -1;
    for (uint8_t i = 0; i < 3; i++) {
      uint8_t cell = pgm_read_byte(&LINES[l][i]);
      if (s.grid[cell] == player) count++;
      else if (s.grid[cell] == NONE) freeCell = cell;
    }
    if (count == 2 && freeCell >= 0) return freeCell;
  }
  return -1;
}

static bool fullLine(uint8_t l) {
  uint8_t a = s.grid[pgm_read_byte(&LINES[l][0])];
  return a && a == s.grid[pgm_read_byte(&LINES[l][1])] && a == s.grid[pgm_read_byte(&LINES[l][2])];
}

static uint8_t outcome() {
  for (uint8_t l = 0; l < 8; l++)
    if (fullLine(l)) return s.grid[pgm_read_byte(&LINES[l][0])];
  for (uint8_t i = 0; i < 9; i++)
    if (!s.grid[i]) return NONE;
  return DRAW;
}

static uint8_t cpuMove() {
  int8_t cell = winningCell(CPU);
  bool careless = rand() % 10 < 4 - min(s.wins, (uint8_t)4);
  if (cell < 0 && !careless) cell = winningCell(YOU);
  if (cell < 0 && !careless && !s.grid[4]) cell = 4;
  while (cell < 0 || s.grid[cell]) cell = rand() % 9;
  return cell;
}

static void place(uint8_t cell) {
  s.grid[cell] = s.turn;
  Sound::beep(s.turn == YOU ? 900 : 600, 40);
  s.turn = s.turn == YOU ? CPU : YOU;
  s.wait = 40;
  s.result = outcome();
  if (!s.result) return;
  s.wait = 110;
  if (s.result == YOU) {
    s.wins++;
    Play::score(1);
    Sound::play(Sound::WIN);
  } else if (s.result == CPU) {
    Sound::play(Sound::HURT);
  }
}

static void ttt_update() {
  if (s.result) {
    if (--s.wait) return;
    if (s.result == CPU) return Play::over();
    return newRound();
  }
  if (s.turn == CPU) {
    if (--s.wait == 0) place(cpuMove());
    return;
  }
  if (Input::pressed(Input::Button::LEFT)) s.cursorX = (s.cursorX+2)%3;
  if (Input::pressed(Input::Button::RIGHT)) s.cursorX = (s.cursorX+1)%3;
  if (Input::pressed(Input::Button::UP)) s.cursorY = (s.cursorY+2)%3;
  if (Input::pressed(Input::Button::DOWN)) s.cursorY = (s.cursorY+1)%3;
  if (Input::pressed(Input::Button::A)) {
    uint8_t cell = s.cursorY*3 + s.cursorX;
    if (s.grid[cell]) Sound::beep(150, 60);
    else place(cell);
  }
}

static void ttt_draw() {
  static const uint8_t X[] PROGMEM = { 0xC3, 0xE7, 0x7E, 0x3C, 0x3C, 0x7E, 0xE7, 0xC3 };
  static const uint8_t O[] PROGMEM = { 0x3C, 0x7E, 0xE7, 0xC3, 0xC3, 0xE7, 0x7E, 0x3C };
  for (uint8_t i = 1; i < 3; i++) {
    Display::box(1 + i*21, 1, 1, 62);
    Display::box(1, i*21, 63, 1);
  }

  uint16_t hidden = 0; // the winning line blinks
  if (s.result && (s.wait & 8))
    for (uint8_t l = 0; l < 8; l++)
      if (fullLine(l))
        for (uint8_t i = 0; i < 3; i++) hidden |= 1 << pgm_read_byte(&LINES[l][i]);

  for (uint8_t i = 0; i < 9; i++)
    if (s.grid[i] && !(hidden & (1 << i)))
      Display::sprite(8 + i%3*21, 7 + i/3*21, s.grid[i] == YOU ? X : O, 8);

  if (!s.result && s.turn == YOU)
    Display::frame(4 + s.cursorX*21, 3 + s.cursorY*21, 16, 16);

  Display::sprite(74, 0, X, 8);
  Display::text(88, 0, F("YOU"));
  Display::sprite(74, 10, O, 8);
  Display::text(88, 1, F("CPU"));
  Display::number(Display::text(74, 3, F("WINS ")), 3, s.wins);
  const __FlashStringHelper* message =
    s.result == YOU ? F("YOU WIN!") : s.result == CPU ? F("CPU WINS") : s.result == DRAW ? F("DRAW") :
    s.turn == YOU ? F("YOUR TURN") : F("THINKING");
  Display::text(72, 6, message);
}

extern const Game GAME_TICTACTOE PROGMEM = { "TicTacToe", ttt_init, ttt_update, ttt_draw };
