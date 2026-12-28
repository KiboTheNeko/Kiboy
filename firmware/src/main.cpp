#include <Arduino.h>
#include "Pins.h"
#include "Kernel.h"
#include "Display.h"
#include "Input.h"
#include "Sound.h"
#include "Menu.h"
#include "Game.h"

// External game instances
extern Game GAME_PONG;
extern Game GAME_SNAKE;
extern Game GAME_FLAPPY;
extern Game GAME_TETRIS;
extern Game GAME_SPACE;
extern Game GAME_FROGGER;
extern Game GAME_TICTACTOE;
extern Game GAME_BATTLECITY;
extern Game GAME_RHYTHM;
extern Game GAME_F1R;
extern Game GAME_IRHELLO;
extern Game GAME_MICDICE;

static Game* GAMES[] = {
  &GAME_PONG, &GAME_SNAKE, &GAME_FLAPPY, &GAME_TETRIS,
  &GAME_SPACE, &GAME_FROGGER, &GAME_TICTACTOE, &GAME_BATTLECITY,
  &GAME_RHYTHM, &GAME_F1R, &GAME_IRHELLO, &GAME_MICDICE
};
static const uint8_t GAME_COUNT = sizeof(GAMES)/sizeof(GAMES[0]);

static Game* currentGame = nullptr; // nullptr = menu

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
    currentGame = GAMES[Menu::selected()];
    srand(micros()); // the moment of the press is the random seed
    currentGame->init();
    Sound::beep(1500, 60);
  }
  Menu::update();
}

static void logicTask() {
  Input::update();
  if (!currentGame) {
    menuStep();
  } else if (Input::pressed(Input::Button::B)) {
    currentGame = nullptr;
    digitalWrite(Pins::RED_LED, LOW); // the game can no longer turn them off
    digitalWrite(Pins::BLUE_LED, LOW);
  } else {
    currentGame->update();
  }
}

static void renderTask() {
  Display::render(currentGame ? currentGame->draw : Menu::draw);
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
