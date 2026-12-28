#include "Display.h"
#include <U8x8lib.h>
#include <util/crc16.h>
#include "Kernel.h"
#include "Pins.h"

static u8x8_t panel; // U8g2 only sets up the panel and provides the font
static uint8_t buffer[1024]; // 8 pages of 128 columns, 8 pixels per byte, lowest bit on top

// ---- I2C, 400 kHz ----
// Each byte waits for the previous one, so the CPU prepares the next byte while the bus works.
// The wait is bounded: a loose display wire must not freeze the console.
static void twiWait() {
  uint8_t n = 0;
  while (!(TWCR & _BV(TWINT))) {
    if (--n == 0) { TWCR = 0; return; } // ~100 us, a byte takes 23 us
  }
}

static void twiWrite(uint8_t b) {
  twiWait();
  TWDR = b;
  TWCR = _BV(TWINT) | _BV(TWEN);
}

static void twiStop() {
  twiWait();
  TWCR = _BV(TWINT) | _BV(TWEN) | _BV(TWSTO);
}

static void twiStart(uint8_t address) {
  for (uint8_t n = 0; (TWCR & _BV(TWSTO)) && --n; ) {}
  TWCR = _BV(TWINT) | _BV(TWEN) | _BV(TWSTA);
  twiWrite(address);
}

static uint8_t twiCallback(u8x8_t* u8x8, uint8_t msg, uint8_t count, void* data) {
  switch (msg) {
    case U8X8_MSG_BYTE_INIT:
      pinMode(SDA, INPUT_PULLUP);
      pinMode(SCL, INPUT_PULLUP);
      TWSR = 0;
      TWBR = (F_CPU / 400000UL - 16) / 2;
      break;
    case U8X8_MSG_BYTE_START_TRANSFER:
      twiStart(u8x8_GetI2CAddress(u8x8));
      break;
    case U8X8_MSG_BYTE_SEND:
      for (const uint8_t* p = (const uint8_t*)data; count; --count) twiWrite(*p++);
      break;
    case U8X8_MSG_BYTE_END_TRANSFER:
      twiStop();
      break;
    default:
      return 0;
  }
  return 1;
}

static void startTiles(uint8_t page, uint8_t tile) {
  uint8_t address = u8x8_GetI2CAddress(&panel);
  twiStart(address);
  twiWrite(0x00);               // commands follow
  twiWrite(0x10 | (tile >> 1)); // column, high nibble
  twiWrite((tile & 1) << 3);    // column, low nibble
  twiWrite(0xB0 | page);
  twiStop();
  twiStart(address);
  twiWrite(0x40);               // pixel data follows
}

void Display::begin() {
  u8x8_Setup(&panel, u8x8_d_ssd1306_128x64_noname, u8x8_cad_ssd13xx_fast_i2c, twiCallback, u8x8_gpio_and_delay_arduino);
  u8x8_InitDisplay(&panel);
  u8x8_ClearDisplay(&panel); // matches the all-zero checksums below
  u8x8_SetPowerSave(&panel, 0);

  // startTiles() positions the cursor with commands that only work in page addressing mode
  u8x8_cad_StartTransfer(&panel);
  u8x8_cad_SendCmd(&panel, 0x20);
  u8x8_cad_SendArg(&panel, 0x02);
  u8x8_cad_EndTransfer(&panel);

  pinMode(Pins::BUZZER, OUTPUT);
  digitalWrite(Pins::BUZZER, LOW);
  pinMode(Pins::RED_LED, OUTPUT);
  pinMode(Pins::BLUE_LED, OUTPUT);
  digitalWrite(Pins::RED_LED, LOW);
  digitalWrite(Pins::BLUE_LED, LOW);
}

void Display::box(int16_t x, int16_t y, int16_t w, int16_t h, bool on) {
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (w > 128 - x) w = 128 - x;
  if (h > 64 - y) h = 64 - y;
  if (w <= 0 || h <= 0) return;
  uint8_t top = y, bottom = y + h - 1;
  for (uint8_t page = top / 8; page <= bottom / 8; ++page) {
    uint8_t mask = 0xFF;
    if (page == top / 8) mask &= 0xFF << (top & 7);
    if (page == bottom / 8) mask &= 0xFF >> (7 - (bottom & 7));
    uint8_t* p = buffer + page * 128 + x;
    if (on) for (uint8_t n = w; n; --n) *p++ |= mask;
    else for (uint8_t n = w; n; --n) *p++ &= ~mask;
  }
}

void Display::frame(int16_t x, int16_t y, uint8_t w, uint8_t h) {
  box(x, y, w, 1);
  box(x, y + h - 1, w, 1);
  box(x, y, 1, h);
  box(x + w - 1, y, 1, h);
}

static uint8_t putChar(uint8_t x, uint8_t row, char c, bool inverted) {
  if (x > 122) return x;
  uint8_t* out = buffer + row * 128 + x;
  // font data: 4 header bytes, then 8 columns per character starting at the space
  const uint8_t* glyph = u8x8_font_5x7_r + 4 + (c - ' ') * 8;
  for (uint8_t i = 0; i < 6; ++i) *out++ = pgm_read_byte(glyph++) ^ (inverted ? 0xFF : 0);
  return x + 6;
}

uint8_t Display::text(uint8_t x, uint8_t row, const __FlashStringHelper* s, bool inverted) {
  const char* p = (const char*)s;
  while (char c = pgm_read_byte(p++)) x = putChar(x, row, c, inverted);
  return x;
}

uint8_t Display::number(uint8_t x, uint8_t row, uint16_t value, bool inverted) {
  char digits[6];
  utoa(value, digits, 10);
  for (const char* p = digits; *p; ++p) x = putChar(x, row, *p, inverted);
  return x;
}

void Display::sprite(int16_t x, int8_t y, const uint8_t* columns, uint8_t width) {
  if (y <= -8 || y >= 64) return;
  int8_t page = y >> 3;
  uint8_t scale = 1 << (y & 7);
  uint8_t* out = buffer + page * 128 + x;
  for (; width; --width, ++x, ++out) {
    uint16_t bits = pgm_read_byte(columns++) * scale; // a multiply is faster than a shift here
    if (x < 0 || x > 127) continue;
    if (page >= 0) out[0] |= bits;
    if (page < 7) out[128] |= bits >> 8;
  }
}

static uint16_t sent[128]; // CRC of each 8x8 tile as the panel shows it

// Sends the tiles of one page (8 pixel rows) that differ from the panel.
static void sendPage(uint8_t page) {
  const uint8_t* pixels = buffer + page * 128;
  uint16_t* crcs = sent + page * 16;
  bool open = false;
  for (uint8_t tile = 0; tile < 16; ++tile, pixels += 8) {
    uint16_t crc = 0;
    for (uint8_t i = 0; i < 8; ++i) crc = _crc_ccitt_update(crc, pixels[i]);
    if (crc != crcs[tile]) {
      crcs[tile] = crc;
      if (!open) startTiles(page, tile);
      open = true;
      for (uint8_t i = 0; i < 8; ++i) twiWrite(pixels[i]);
    } else if (open) {
      twiStop();
      open = false;
    }
  }
  if (open) twiStop();
}

// The bus needs 25 ms for a full screen, more than a frame. So only changed tiles are sent, and
// what does not fit in the budget goes out with the next frame. The page order rotates, so no
// part of the screen can starve.
void Display::render(void (*draw)()) {
  constexpr uint8_t BUDGET = Kernel::FRAME_TICKS - 6; // leaves room for one more page
  static uint8_t frame;
  const uint8_t start = Kernel::ticks();
  ++frame;

  // Resend one tile per frame, so a CRC collision or a bus glitch disappears within ~2 s.
  sent[frame & 127] ^= 0xFF;

  memset(buffer, 0, sizeof buffer);
  draw();
  for (uint8_t n = 0; n < 8; ++n) {
    sendPage((frame + n) & 7);
    if ((uint8_t)(Kernel::ticks() - start) >= BUDGET) return;
  }
}
