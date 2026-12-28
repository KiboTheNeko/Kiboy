#include "Menu.h"
#include "Display.h"
#include "Scores.h"

static const Game* const* gamesList = nullptr;
static uint8_t gameCount = 0;
static uint8_t sel = 0;
static uint8_t top = 0;
static const uint8_t VISIBLE = 5;

static void scroll() {
  if (sel < top) top = sel;
  if (sel >= top + VISIBLE) top = sel - VISIBLE + 1;
}

void Menu::begin(const Game* const* games, uint8_t count) {
  gamesList = games;
  gameCount = count;
}

void Menu::draw() {
  Display::text(2, 0, F("KiBOYLite"));
  Display::text(98, 0, F("BEST"));
  
  for (uint8_t i = 0; i < VISIBLE; ++i) {
    uint8_t idx = top + i;
    if (idx >= gameCount) break;
    uint8_t row = 2 + i;
    bool on = idx == sel;
    if (on) Display::box(0, row*8, 128, 8);
    const Game* game = (const Game*)pgm_read_ptr(&gamesList[idx]);
    Display::text(6, row, (const __FlashStringHelper*)game->name, on);
    Display::number(92, row, Scores::best(idx), on);
  }
  
  Display::text(2, 7, F("A=PLAY  B=PAUSE"));
}

void Menu::moveUp() {
  sel = (sel ? sel : gameCount) - 1;
  scroll();
}

void Menu::moveDown() {
  sel = (sel + 1) % gameCount;
  scroll();
}

uint8_t Menu::selected() {
  return sel;
}
