#include "Menu.h"
#include "Display.h"

static Game** gamesList = nullptr;
static uint8_t gameCount = 0;
static uint8_t sel = 0;
static uint8_t top = 0;
static const uint8_t VISIBLE = 5;

void Menu::begin(Game** games, uint8_t count) {
  gamesList = games;
  gameCount = count;
  sel = 0;
  top = 0;
}

void Menu::update() {
  if (sel < top) top = sel;
  if (sel >= top + VISIBLE) top = sel - VISIBLE + 1;
}

void Menu::draw() {
  Display::text(2, 0, "KiBOYLite Menu");
  
  for (uint8_t i = 0; i < VISIBLE; ++i) {
    uint8_t idx = top + i;
    if (idx >= gameCount) break;
    uint8_t row = 2 + i;
    if (idx == sel) Display::u8g2.drawBox(0, row*8, 128, 8);
    Display::text(6, row, gamesList[idx]->name, idx == sel);
  }
  
  Display::text(2, 7, "UP/DOWN A=SEL B=BACK");
}

void Menu::moveUp() {
  if (sel == 0) sel = gameCount - 1;
  else --sel;
}

void Menu::moveDown() {
  sel = (sel + 1) % gameCount;
}

uint8_t Menu::selected() {
  return sel;
}
