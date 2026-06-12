#include "Input.h"
#include "Pins.h"

static uint8_t pinMap[Input::COUNT] = {
  Pins::UP, Pins::DOWN, Pins::LEFT, Pins::RIGHT, Pins::A, Pins::B
};

static uint8_t lastState = 0;
static uint8_t curState = 0;
static uint8_t latched = 0;
static unsigned long lastDebounceTime[Input::COUNT];

void Input::begin() {
  for (uint8_t i = 0; i < Input::COUNT; ++i) {
    pinMode(pinMap[i], INPUT); // external pull-down assumed
    lastDebounceTime[i] = 0;
  }
  lastState = 0;
  curState = 0;
  latched = 0;
}

void Input::update() {
  for (uint8_t i = 0; i < Input::COUNT; ++i) {
    bool v = digitalRead(pinMap[i]);
    if (v) curState |= (1<<i); else curState &= ~(1<<i);
    if ((curState & (1<<i)) && !(lastState & (1<<i))) {
      // edge press
      unsigned long t = millis();
      if (t - lastDebounceTime[i] > 30) { // debounce
        latched |= (1<<i);
        lastDebounceTime[i] = t;
      }
    }
  }
  lastState = curState;
}

bool Input::pressed(Button b) {
  uint8_t mask = (1<<b);
  if (latched & mask) {
    latched &= ~mask;
    return true;
  }
  return false;
}

bool Input::down(Button b) {
  return (curState & (1<<b)) != 0;
}
