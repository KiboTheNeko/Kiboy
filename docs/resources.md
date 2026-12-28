# KiboyLite Resources & Dependencies

This file details the libraries, environments, and external resources used to build the KiboyLite project.

## Development Environment
- **Build System**: [PlatformIO](https://platformio.org/)
- **Framework**: Arduino
- **Board Target**: `nanoatmega328new` (Arduino Nano with ATmega328)

## Libraries and Dependencies

### Core Dependencies
1. **[olikraus/U8g2](https://github.com/olikraus/u8g2)**
   - **Purpose**: Monochrome graphics library used to drive the SSD1306 128x64 I2C OLED display.
   - **Why it's used**: Extremely optimized for AVR chips, supports many fonts, and has a flexible page-buffer mode which is crucial for the limited RAM (2KB) of the ATmega328.

### Hardware References
- **Arduino Nano**: Standard ATmega328P based microcontroller board.
- **OLED Display**: 0.96" I2C OLED (SSD1306 controller).

## GitHub Access

*This project is maintained by Kiboy. Below are the related GitHub resources:*

- **Author's GitHub Profile**: [Your GitHub Profile URL Here]
- **Project Repository**: [Your Project Repository URL Here]

*(Note: Please update the placeholder URLs above with your actual GitHub links).*

## Architecture Fix: Rendering & Input Latency (Added 2026-06-02)

> Superseded: a full buffer does not fit in RAM. See "Real-Time Kernel" in [project.md](project.md) for the current design.

### Problem Context
1. **Low FPS:** U8g2 `_1_` (Page Buffer) mode executes the `draw()` loop 8 times per frame.
2. **Input Delay:** The CPU is blocked during the 8-pass rendering loop, dropping the input polling rate to ~10Hz.

### Solution Architecture
1. **Full Buffer Mode:** Switch U8g2 constructor from `_1_` to `_F_`. This uses 1024 bytes of RAM but only calls `draw()` once per frame.
2. **Single Pass Rendering:** Replace `firstPage()/nextPage()` loop with `clearBuffer()/sendBuffer()`.
3. **Frame Rate Limiter:** Add a `millis()` based timer in `main.cpp` `loop()` to cap the frame rate at ~30 FPS. Without this, switching to full buffer will make games run 6x faster than intended.
4. **Syntax Fix:** Remove extra closing brace `}` at the end of `Display::begin()` in `Display.cpp`.
