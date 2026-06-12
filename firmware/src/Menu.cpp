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
  Display::u8g2.setFont(u8g2_font_6x10_tr);
  Display::u8g2.drawStr(2, 10, "KiBOYLite Menu");
  
  for (uint8_t i = 0; i < VISIBLE; ++i) {
    uint8_t idx = top + i;
    if (idx >= gameCount) break;
    const char* name = gamesList[idx]->name;
    uint8_t y = 20 + i*10;
    if (idx == sel) {
      Display::u8g2.drawBox(2, y-8, 124, 10);
      Display::u8g2.setDrawColor(0);
      Display::u8g2.drawStr(6, y, name);
      Display::u8g2.setDrawColor(1);
    } else {
      Display::u8g2.drawStr(6, y, name);
    }
  }
  
  Display::u8g2.setFont(u8g2_font_4x6_tr);
  Display::u8g2.drawStr(2, 62, "UP/DOWN A=SELECT B=BACK");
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
