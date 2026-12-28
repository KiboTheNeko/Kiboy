#include "Display.h"
#include <Arduino.h>
#include <util/crc16.h>
#include "Kernel.h"
#include "Pins.h"

U8G2 Display::u8g2;

static constexpr uint8_t BUFFER_PAGES = 4; // 8 pixel rows each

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

// U8g2 only uses this for its init sequence.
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
  uint8_t address = u8x8_GetI2CAddress(Display::u8g2.getU8x8());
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
  // Half a screen of buffer. A full one (1 KB) would leave no safe room for the stack.
  static uint8_t buffer[BUFFER_PAGES * 128];
  u8g2_t* g = u8g2.getU8g2();
  u8g2_SetupDisplay(g, u8x8_d_ssd1306_128x64_noname, u8x8_cad_ssd13xx_fast_i2c, twiCallback, u8x8_gpio_and_delay_arduino);
  u8g2_SetupBuffer(g, buffer, BUFFER_PAGES, u8g2_ll_hvline_vertical_top_lsb, U8G2_R0);
  u8g2.begin(); // also clears the panel, which matches the all-zero checksums below

  // startTiles() positions the cursor with commands that only work in page addressing mode
  u8x8_t* panel = u8g2.getU8x8();
  u8x8_cad_StartTransfer(panel);
  u8x8_cad_SendCmd(panel, 0x20);
  u8x8_cad_SendArg(panel, 0x02);
  u8x8_cad_EndTransfer(panel);

  pinMode(Pins::BUZZER, OUTPUT);
  digitalWrite(Pins::BUZZER, LOW);
  pinMode(Pins::RED_LED, OUTPUT);
  pinMode(Pins::BLUE_LED, OUTPUT);
  digitalWrite(Pins::RED_LED, LOW);
  digitalWrite(Pins::BLUE_LED, LOW);
}

uint8_t Display::text(uint8_t x, uint8_t row, const char* s, bool inverted) {
  row -= u8g2.getBufferCurrTileRow();
  bool visible = row < BUFFER_PAGES; // also false for rows above the buffer, which wrap around
  uint8_t* out = u8g2.getBufferPtr() + (visible ? row * 128 + x : 0);
  for (; *s && x <= 122; ++s, x += 6) {
    if (!visible) continue;
    // font data: 4 header bytes, then 8 columns per character starting at the space
    const uint8_t* glyph = u8x8_font_5x7_r + 4 + (*s - ' ') * 8;
    for (uint8_t i = 0; i < 6; ++i) *out++ = pgm_read_byte(glyph++) ^ (inverted ? 0xFF : 0);
  }
  return x;
}

uint8_t Display::number(uint8_t x, uint8_t row, uint8_t value) {
  char digits[4];
  return text(x, row, utoa(value, digits, 10));
}

static uint8_t sent[128]; // CRC of each 8x8 tile as the panel shows it

// Sends the tiles of one page (8 pixel rows) that differ from the panel.
static void sendPage(uint8_t page, const uint8_t* pixels) {
  uint8_t* crcs = sent + page * 16;
  bool open = false;
  for (uint8_t tile = 0; tile < 16; ++tile, pixels += 8) {
    uint8_t crc = 0;
    for (uint8_t i = 0; i < 8; ++i) crc = _crc8_ccitt_update(crc, pixels[i]);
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

  for (uint8_t half = 0; half < 2; ++half) {
    uint8_t row = ((frame + half) & 1) * BUFFER_PAGES;
    u8g2.setBufferCurrTileRow(row);
    u8g2.clearBuffer();
    draw();
    for (uint8_t n = 0; n < BUFFER_PAGES; ++n) {
      uint8_t page = (frame / 2 + n) % BUFFER_PAGES;
      sendPage(row + page, u8g2.getBufferPtr() + page * 128);
      if ((uint8_t)(Kernel::ticks() - start) >= BUDGET) return;
    }
  }
}
