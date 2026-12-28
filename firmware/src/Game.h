#pragma once
#include <Arduino.h>

// Lives in flash. B pauses, so games never see it.
struct Game {
  char name[11];
  void (*init)();   // start a new round; the game's state is all zero
  void (*update)(); // one game step, 61 times per second
  void (*draw)();   // draws the whole frame into a cleared buffer; must not change game state
};

// Only one game runs at a time, so all games keep their state in the same memory.
#ifndef GAME_MEMORY
#define GAME_MEMORY 144
#endif
extern uint8_t gameMemory[GAME_MEMORY];

template <class T> T& gameState() {
  static_assert(sizeof(T) <= GAME_MEMORY, "game state too big, raise GAME_MEMORY");
  return *reinterpret_cast<T*>(gameMemory);
}

// The current round: score, and how it ends
namespace Play {
  void score(uint16_t points);     // add points
  uint16_t points();
  void over(bool won = false);     // show the result; update() is not called until a new round
}
