# KiboyLite Task Tracker

This document tracks the progress of the KiboyLite development, detailing what has been implemented and what remains to be done.

## Done So Far
### Core Architecture
- [x] Project initialization with PlatformIO.
- [x] Hardware Abstraction Layer (HAL) for Display (`Display.h/cpp`).
- [x] Input manager with edge detection and debouncing (`Input.h/cpp`).
- [x] Non-blocking sound manager for the buzzer (`Sound.h/cpp`).
- [x] Main Menu system with pagination/selection (`Menu.h/cpp`).
- [x] Core State Machine (`MENU` vs `GAME` in `main.cpp`).

### Minigames Implemented
- [x] Pong
- [x] Snake
- [x] Flappy
- [x] Tetris
- [x] Space Invaders
- [x] Frogger
- [x] TicTacToe
- [x] BattleCity
- [x] Rhythm

## What Needs To Be Done
- [x] Testing
- [x] Finding bugs and problems
- [ ] Troubleshooting
## What Problems I found that hasn't been address
- [x] Too much input delay *(95 ms -> 17 ms from press to screen, simulated)*
- [x] Games are running too slow, low fps *(18-23 fps -> 61 fps, simulated)*

### System & Framework
- [x] **EEPROM Integration**: Implement high score saving directly into the ATmega328's EEPROM so scores persist across reboots.
- [ ] **Volume Control**: Add a settings menu or a hotkey combination to mute or adjust the buzzer volume.
- [ ] **Battery Monitoring**: If running on battery, read the voltage via an analog pin and display a battery icon in the menu.
- [ ] **LED Integration**: Map game events (e.g., getting hit, scoring a point) to the Red and Blue LEDs (Pins 10, 11).
- [x] **Microphone Input** *(Rhythm)*: Implement a mechanic using the Mic sensor on A0 (e.g., blow into the mic to start a game or influence gameplay).

### Game Improvements
- [x] **Pause functionality**: Allow games to be paused using a specific button combination without exiting to the main menu.
- [x] **Global High Score UI** *(in the menu list)*: Create a dedicated screen in the main menu to view high scores for all games.
- [x] **Code Optimization**: Audit `U8g2` rendering loops in individual games to ensure a consistent frame rate.
