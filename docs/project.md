# KiboyLite Project Details

## Overview
KiboyLite is a retro-style, handheld gaming console based on the Arduino Nano (ATmega328). It features a monochrome OLED display, a simple button interface, and piezospeaker sound, all orchestrated through a lightweight state machine. The console provides a unified menu to select and play various classic minigames.

## Hardware Architecture
- **Microcontroller**: Arduino Nano (ATmega328)
- **Display**: SSD1306 128x64 I2C OLED (using the U8g2 library)
- **Inputs**: 6 discrete tactile buttons (UP, DOWN, LEFT, RIGHT, A, B) with external pull-down resistors.
- **Audio**: Piezo buzzer for basic beeps and tones.
- **Visual Indicators**: Red and Blue LEDs.
- **Sensors**: Microphone module connected to analog input (A0).

### Pin Mapping (from `Pins.h`)
- **Buttons**: UP (D2), DOWN (D3), LEFT (D4), RIGHT (D5), A (D6), B (D7)
- **Display**: I2C standard pins (SDA/A4, SCL/A5)
- **Outputs**: BUZZER (D9), RED_LED (D10), BLUE_LED (D11)
- **Input**: MIC (A0)

## Software Architecture
The software is built using PlatformIO with the Arduino framework. It uses a lightweight cooperative multitasking loop.

### State Machine
The core `main.cpp` implements a simple state machine with two primary states:
1. `MENU`: Displays the game selection screen and handles menu navigation.
2. `GAME`: Relays `update` and `draw` calls to the currently active game. Pressing the `B` button forces a return to the `MENU`.

### Hardware Abstraction Layer
The hardware components are decoupled into static namespaces to keep memory overhead low and provide a clean API across all games:
- `Display::`: Wraps the U8g2 display library.
- `Input::`: Polls button states and provides edge-detection (`pressed()`) and continuous polling (`down()`).
- `Sound::`: Non-blocking buzzer tone management (`beep()`).
- `Menu::`: Manages the list of games and draws the selection UI.

### Game Interface
Each game inherits from a simple `Game` struct defined in `Game.h`. This ensures that all games have a uniform entry point without heavy C++ inheritance overhead.
```cpp
struct Game {
  const char* name;
  void (*init)();
  void (*update)();
  void (*draw)();
};
```

## Feature Set
The console currently supports 9 fully playable games:
1. Pong
2. Snake
3. Flappy (Flappy Bird clone)
4. Tetris
5. Space Invaders
6. Frogger
7. TicTacToe
8. BattleCity
9. Rhythm (A rhythm-based game)
