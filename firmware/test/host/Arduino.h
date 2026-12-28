// Just enough Arduino to run the games on a PC
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
template <class X, class Y> auto min(X a, Y b) { return a < b ? a : b; }
template <class X, class Y> auto max(X a, Y b) { return a > b ? a : b; }
#define PROGMEM
#define F(s) ((const __FlashStringHelper*)(s))
class __FlashStringHelper;
#define pgm_read_byte(p) (*(const uint8_t*)(p))
#define pgm_read_word(p) (*(const uint16_t*)(p))
#define pgm_read_ptr(p) (*(void* const*)(p))
#define memcpy_P memcpy
enum { LOW, HIGH, INPUT, OUTPUT, A0 = 14 };
inline void digitalWrite(int, int) {}
