#include <Arduino.h>
#include "Pins.h"
#include "Kernel.h"
#include "Display.h"
#include "Input.h"
#include "Scores.h"
#include "Sound.h"
#include "Menu.h"
#include "Game.h"

// External game instances
extern const Game GAME_PONG;
extern const Game GAME_SNAKE;
extern const Game GAME_FLAPPY;
extern const Game GAME_TETRIS;
extern const Game GAME_SPACE;
extern const Game GAME_FROGGER;
extern const Game GAME_TICTACTOE;
extern const Game GAME_BATTLECITY;
extern const Game GAME_RHYTHM;

// High scores are stored by position in this list, so add new games at the end.
static const Game* const GAMES[] PROGMEM = {
  &GAME_PONG, &GAME_SNAKE, &GAME_FLAPPY, &GAME_TETRIS,
  &GAME_SPACE, &GAME_FROGGER, &GAME_TICTACTOE, &GAME_BATTLECITY,
  &GAME_RHYTHM
};
static const uint8_t GAME_COUNT = sizeof(GAMES)/sizeof(GAMES[0]);

enum State : uint8_t { MENU, PLAYING, PAUSED, LOST, WON };
static State state = MENU;
static Game game;            // copy of the running game's entry
static uint16_t score;
static uint16_t best;
static bool newBest;
static uint8_t overDelay;    // ignore buttons right after the end, the player is still pressing

uint8_t gameMemory[GAME_MEMORY] __attribute__((aligned));

void Play::score(uint16_t points) { ::score = points > 65535 - ::score ? 65535 : ::score + points; }
uint16_t Play::points() { return ::score; }

static void quiet() {
  Sound::stop();
  digitalWrite(Pins::RED_LED, LOW);
  digitalWrite(Pins::BLUE_LED, LOW);
}

void Play::over(bool won) {
  quiet();
  Sound::play(won ? Sound::WIN : Sound::LOSE);
  state = won ? WON : LOST;
  newBest = Scores::submit(Menu::selected(), ::score);
  best = Scores::best(Menu::selected());
  overDelay = 45;
}

static void startRound() {
  score = 0;
  memset(gameMemory, 0, sizeof gameMemory);
  srand(micros()); // the moment of the press is the random seed
  state = PLAYING;
  game.init();
}

static void menuStep() {
  if (Input::pressed(Input::Button::UP)) {
    Menu::moveUp();
    Sound::beep(1000, 40);
  }
  if (Input::pressed(Input::Button::DOWN)) {
    Menu::moveDown();
    Sound::beep(1200, 40);
  }
  if (Input::pressed(Input::Button::A)) {
    memcpy_P(&game, pgm_read_ptr(&GAMES[Menu::selected()]), sizeof game);
    Sound::beep(1500, 60);
    startRound();
  }
}

static void logicTask() {
  Input::update();
  if (state == MENU) {
    menuStep();
  } else if (state == PLAYING) {
    if (Input::pressed(Input::Button::B)) {
      quiet();
      state = PAUSED;
    } else {
      game.update();
    }
  } else if (overDelay) {
    --overDelay;
  } else if (Input::pressed(Input::Button::B)) {
    quiet();
    state = MENU;
  } else if (Input::pressed(Input::Button::A)) {
    if (state == PAUSED) state = PLAYING;
    else startRound();
  }
}

static void drawGame() {
  game.draw();
  if (state == PLAYING) return;

  // message box over the frozen game
  Display::box(16, 13, 96, 38, false);
  Display::frame(17, 14, 94, 36);
  if (state == PAUSED) {
    Display::text(46, 2, F("PAUSED"));
    Display::text(22, 5, F("A=PLAY B=QUIT"));
  } else {
    if (state == WON) Display::text(43, 2, F("YOU WIN"));
    else Display::text(37, 2, F("GAME OVER"));
    Display::number(Display::text(22, 3, F("SCORE ")), 3, score);
    if (newBest) Display::text(22, 4, F("NEW BEST!"));
    else Display::number(Display::text(22, 4, F("BEST  ")), 4, best);
    Display::text(22, 5, F("A=AGAIN B=QUIT"));
  }
}

static void renderTask() {
  Display::render(state == MENU ? Menu::draw : drawGame);
}

// Highest priority first
static Kernel::Task TASKS[] = {
  { logicTask,  Kernel::FRAME_TICKS, 0 },
  { renderTask, Kernel::FRAME_TICKS, 0 },
};

void setup() {
  Display::begin();
  Input::begin();
  Sound::begin();
  Menu::begin(GAMES, GAME_COUNT);
  Kernel::begin();
}

void loop() {
  Kernel::dispatch(TASKS, sizeof(TASKS)/sizeof(TASKS[0]));
}
