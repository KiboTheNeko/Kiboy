// ============================================================
// KiboyLite — Input & Peripheral Debug Firmware
// ============================================================
// Reads all buttons, mic, and tests LEDs/buzzer.
// Outputs live status to Serial Monitor (115200 baud).
//
// To use it, copy this file over src/main.cpp and rebuild.
// To restore the real firmware: git checkout src/main.cpp
// ============================================================

#include <Arduino.h>
#include "Pins.h"

// Button labels matching pin order
struct ButtonInfo {
  uint8_t pin;
  const char* name;
};

static const ButtonInfo buttons[] = {
  { Pins::UP,    "UP   " },
  { Pins::DOWN,  "DOWN " },
  { Pins::LEFT,  "LEFT " },
  { Pins::RIGHT, "RIGHT" },
  { Pins::A,     "A    " },
  { Pins::B,     "B    " },
};
static const uint8_t NUM_BUTTONS = sizeof(buttons) / sizeof(buttons[0]);

// Track previous button states for edge detection
static bool prevState[NUM_BUTTONS];

// Print interval (ms) for continuous status line
static const unsigned long PRINT_INTERVAL = 200;
static unsigned long lastPrint = 0;

// Buzzer test: short beep on any new press
static unsigned long buzzerOffTime = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial) { ; } // wait for serial on USB-native boards (safe no-op on Nano)

  // Configure button pins as INPUT (external pull-down)
  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    pinMode(buttons[i].pin, INPUT);
    prevState[i] = false;
  }

  // Configure outputs
  pinMode(Pins::BUZZER,   OUTPUT);
  pinMode(Pins::RED_LED,  OUTPUT);
  pinMode(Pins::BLUE_LED, OUTPUT);

  digitalWrite(Pins::BUZZER,   LOW);
  digitalWrite(Pins::RED_LED,  LOW);
  digitalWrite(Pins::BLUE_LED, LOW);

  Serial.println(F(""));
  Serial.println(F("========================================"));
  Serial.println(F("  KiboyLite  —  Input Debug Monitor"));
  Serial.println(F("========================================"));
  Serial.println(F("Pins configured (active-HIGH, external pull-down):"));
  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    Serial.print(F("  "));
    Serial.print(buttons[i].name);
    Serial.print(F(" -> D"));
    Serial.println(buttons[i].pin);
  }
  Serial.print(F("  BUZZER  -> D")); Serial.println(Pins::BUZZER);
  Serial.print(F("  RED_LED -> D")); Serial.println(Pins::RED_LED);
  Serial.print(F("  BLU_LED -> D")); Serial.println(Pins::BLUE_LED);
  Serial.print(F("  MIC     -> A")); Serial.println(Pins::MIC - A0);
  Serial.println(F("----------------------------------------"));
  Serial.println(F("Press any button to test. Status prints every 200ms."));
  Serial.println(F("LEDs mirror: RED = A held, BLUE = B held."));
  Serial.println(F("Buzzer beeps on any new button press."));
  Serial.println(F("========================================"));
  Serial.println();
}

void loop() {
  unsigned long now = millis();

  // --- Read all button states ---
  bool curState[NUM_BUTTONS];
  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    curState[i] = digitalRead(buttons[i].pin);
  }

  // --- Edge detection: log individual presses ---
  bool anyNewPress = false;
  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    if (curState[i] && !prevState[i]) {
      // Rising edge — new press
      Serial.print(F("[PRESS]  "));
      Serial.print(buttons[i].name);
      Serial.print(F("  (D"));
      Serial.print(buttons[i].pin);
      Serial.print(F(")  @ "));
      Serial.print(now);
      Serial.println(F(" ms"));
      anyNewPress = true;
    } else if (!curState[i] && prevState[i]) {
      // Falling edge — release
      Serial.print(F("[RELEASE] "));
      Serial.print(buttons[i].name);
      Serial.print(F("  (D"));
      Serial.print(buttons[i].pin);
      Serial.print(F(")  @ "));
      Serial.print(now);
      Serial.println(F(" ms"));
    }
  }

  // Save states for next iteration
  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    prevState[i] = curState[i];
  }

  // --- Mirror LEDs to A and B buttons ---
  digitalWrite(Pins::RED_LED,  curState[4] ? HIGH : LOW);  // A button
  digitalWrite(Pins::BLUE_LED, curState[5] ? HIGH : LOW);  // B button

  // --- Buzzer: short beep on any new press ---
  if (anyNewPress) {
    tone(Pins::BUZZER, 1500);
    buzzerOffTime = now + 50; // 50ms beep
  }
  if (buzzerOffTime && now >= buzzerOffTime) {
    noTone(Pins::BUZZER);
    buzzerOffTime = 0;
  }

  // --- Read mic ---
  int micVal = analogRead(Pins::MIC);

  // --- Periodic status line ---
  if (now - lastPrint >= PRINT_INTERVAL) {
    lastPrint = now;

    Serial.print(F("BTN[ "));
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
      Serial.print(buttons[i].name);
      Serial.print(F(":"));
      Serial.print(curState[i] ? F("ON ") : F("-- "));
    }
    Serial.print(F("]  MIC:"));
    Serial.print(micVal);
    Serial.print(F("  RED:"));
    Serial.print(curState[4] ? F("ON") : F("--"));
    Serial.print(F("  BLU:"));
    Serial.print(curState[5] ? F("ON") : F("--"));
    Serial.print(F("  t="));
    Serial.print(now);
    Serial.println(F("ms"));
  }
}
