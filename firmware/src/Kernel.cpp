#include "Kernel.h"
#include "Input.h"
#include "Sound.h"
#include <avr/sleep.h>

static volatile uint8_t tickCount = 0;

ISR(TIMER0_COMPA_vect) {
  ++tickCount;
  Input::tick();
  Sound::tick();
}

void Kernel::begin() {
  set_sleep_mode(SLEEP_MODE_IDLE);
  OCR0A = 128; // halfway between the overflows that drive millis()
  TIMSK0 |= _BV(OCIE0A);
}

uint8_t Kernel::ticks() {
  return tickCount;
}

void Kernel::dispatch(Task* tasks, uint8_t count) {
  for (Task* t = tasks; t < tasks + count; ++t) {
    if ((int8_t)(tickCount - t->due) >= 0) {
      t->due += t->period;
      t->run();
      return;
    }
  }
  sleep_mode(); // the next tick wakes the CPU
}
