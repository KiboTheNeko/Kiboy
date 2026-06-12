#include "Display.h"
#include <Arduino.h>
#include "Pins.h"

U8G2_SSD1306_128X64_NONAME_2_HW_I2C Display::u8g2(U8G2_R0, U8X8_PIN_NONE);

void Display::begin() {
  u8g2.begin();
  
  // Init sound and LED pins
  pinMode(Pins::BUZZER, OUTPUT);
  digitalWrite(Pins::BUZZER, LOW);
  pinMode(Pins::RED_LED, OUTPUT);
  pinMode(Pins::BLUE_LED, OUTPUT);
  digitalWrite(Pins::RED_LED, LOW);
  digitalWrite(Pins::BLUE_LED, LOW);
  
  // Serial for monitor
  Serial.begin(115200);
}
