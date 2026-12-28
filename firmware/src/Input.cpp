#include "Input.h"
#include "Pins.h"
#include <util/atomic.h>

static_assert(Pins::UP == 2 && Pins::DOWN == 3 && Pins::LEFT == 4 &&
              Pins::RIGHT == 5 && Pins::A == 6 && Pins::B == 7,
              "Input::tick() reads all buttons at once from PD2..PD7");

static volatile uint8_t stable = 0; // debounced state, one bit per button
static volatile uint8_t edges = 0;  // presses not yet taken by update()
static uint8_t held = 0;
static uint8_t fresh = 0;

void Input::begin() {
  DDRD &= ~0xFC; // inputs, external pull-downs
  PORTD &= ~0xFC;
}

// A button changes state after 4 equal samples 2 ticks apart (~8 ms).
void Input::tick() {
  static uint8_t skip, c0, c1; // c1:c0 is a 2-bit counter per button
  if (++skip & 1) return;
  uint8_t diff = (PIND >> 2) ^ stable;
  c1 = (c1 ^ c0) & diff;
  c0 = ~c0 & diff;
  uint8_t flipped = diff & ~(c0 | c1);
  uint8_t now = stable ^ flipped;
  stable = now;
  edges |= flipped & now;
}

void Input::update() {
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    fresh = edges;
    edges = 0;
    held = stable;
  }
}

bool Input::pressed(Button b) {
  return fresh & (1 << b);
}

bool Input::down(Button b) {
  return held & (1 << b);
}
