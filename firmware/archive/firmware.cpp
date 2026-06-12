#include <Arduino.h>
#include "Pins.h"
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

static Game* GAMES[] = {
  &GAME_PONG, &GAME_SNAKE, &GAME_FLAPPY, &GAME_TETRIS,
  &GAME_SPACE, &GAME_FROGGER, &GAME_TICTACTOE, &GAME_BATTLECITY,
  &GAME_RHYTHM
};
static const uint8_t GAME_COUNT = sizeof(GAMES)/sizeof(GAMES[0]);

enum State { MENU, GAME };
static State state = MENU;
static Game* currentGame = nullptr;
static uint8_t menuIndex = 0;

void setup() {
  Display::begin();
  Input::begin();
  Sound::begin();
  Menu::begin(GAMES, GAME_COUNT);
}

void enterGame(uint8_t idx) {
  currentGame = GAMES[idx];
  if (currentGame && currentGame->init) currentGame->init();
  state = GAME;
}

const unsigned long FRAME_TIME = 40; // ~25 FPS cap (safe for 2-page buffer)
static unsigned long lastFrameTime = 0;

void loop() {
  unsigned long currentTime = millis();
  if (currentTime - lastFrameTime < FRAME_TIME) return;
  lastFrameTime = currentTime;

  Input::update();
  Sound::update();

  if (state == MENU) {
    // Handle menu inputs
    if (Input::pressed(Input::Button::UP)) {
      Menu::moveUp();
      Sound::beep(1000, 40);
    }
    if (Input::pressed(Input::Button::DOWN)) {
      Menu::moveDown();
      Sound::beep(1200, 40);
    }
    if (Input::pressed(Input::Button::A)) {
      menuIndex = Menu::selected();
      enterGame(menuIndex);
      Sound::beep(1500, 60);
    }
    Menu::update();
    Display::u8g2.firstPage();
    do { Menu::draw(); } while (Display::u8g2.nextPage());
    
  } else if (state == GAME) {
    if (Input::pressed(Input::Button::B)) {
      // quick return to menu
      state = MENU;
      currentGame = nullptr;
      return;
    }
    // per-game loop
    if (currentGame) {
      if (currentGame->update) currentGame->update();
      Display::u8g2.firstPage();
      do { if (currentGame->draw) currentGame->draw(); } while (Display::u8g2.nextPage());
    } else {
      state = MENU;
    }
  }
}
