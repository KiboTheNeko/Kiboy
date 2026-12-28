# KiboyLite — Wiring & Hardware Reference

> **MCU**: Arduino Nano (ATmega328P)  
> **Source of truth**: [`src/Pins.h`](../firmware/src/Pins.h) · [`src/Display.cpp`](../firmware/src/Display.cpp) · [`src/Input.cpp`](../firmware/src/Input.cpp) · [`src/Sound.cpp`](../firmware/src/Sound.cpp) · [`src/games/Rhythm.cpp`](../firmware/src/games/Rhythm.cpp)

---

## 1. Pin Assignment Table

| Arduino Nano Pin | ATmega328 Port | Direction | Peripheral / Signal     | Code Symbol       |
|------------------|----------------|-----------|-------------------------|-------------------|
| **D2**           | PD2            | INPUT     | Button — UP             | `Pins::UP`        |
| **D3**           | PD3            | INPUT     | Button — DOWN           | `Pins::DOWN`      |
| **D4**           | PD4            | INPUT     | Button — LEFT           | `Pins::LEFT`      |
| **D5**           | PD5            | INPUT     | Button — RIGHT          | `Pins::RIGHT`     |
| **D6**           | PD6            | INPUT     | Button — A (select)     | `Pins::A`         |
| **D7**           | PD7            | INPUT     | Button — B (back)       | `Pins::B`         |
| **D9**           | PB1 (OC1A)     | OUTPUT    | Piezo Buzzer (tone)     | `Pins::BUZZER`    |
| **D10**          | PB2 (OC1B)     | OUTPUT    | Red LED                 | `Pins::RED_LED`   |
| **D11**          | PB3 (OC2A)     | OUTPUT    | Blue LED                | `Pins::BLUE_LED`  |
| **A0**           | PC0 (ADC0)     | INPUT     | Microphone module (ADC) | `Pins::MIC`       |
| **D12**          | PB4            | INPUT     | IR module (active LOW)  | `Pins::IR`        |
| **A4 (SDA)**     | PC4            | I²C       | OLED SDA (I²C data)     | *(Wire default)*  |
| **A5 (SCL)**     | PC5            | I²C       | OLED SCL (I²C clock)    | *(Wire default)*  |
| **5V**           | —              | Power     | VCC rail                | —                 |
| **GND**          | —              | Power     | Ground rail             | —                 |

---

## 2. Peripheral Wiring Details

### 2.1 OLED Display — SSD1306 128×64 (I²C)

The display is driven by the **U8g2** library using hardware I²C.  
U8g2 does the drawing into a half-screen buffer (512 bytes of RAM). `Display.cpp` has its own 400 kHz I²C code that sends only the 8×8 tiles that changed. The reset pin is unused.

| OLED Pin | Connects To          | Notes                                 |
|----------|----------------------|---------------------------------------|
| VCC      | Arduino 3.3 V or 5 V | Most 0.96″ modules are 3.3 V–5 V tolerant |
| GND      | Arduino GND          | —                                     |
| SDA      | Arduino **A4**       | Hardware I²C, 4.7 kΩ pull-up to VCC  |
| SCL      | Arduino **A5**       | Hardware I²C, 4.7 kΩ pull-up to VCC  |

> **Note**: If the display does not start, add 4.7 kΩ pull-up resistors on both SDA and SCL lines to 3.3 V or 5 V (many modules include them on-board).

---

### 2.2 Buttons — 6× Tactile Push-Buttons (External Pull-Down)

All six buttons use **external pull-down resistors** (confirmed by `Input.cpp`: `pinMode(pinMap[i], INPUT)` — no `INPUT_PULLUP`).

**Wiring per button (repeat for all 6):**

```
Arduino Pin (D2–D7)
        │
        ├────── One leg of button ──── 5V
        │
       [10kΩ pull-down]
        │
       GND
```

When the button is **open** → pin reads LOW (0).  
When the button is **pressed** → pin reads HIGH (1).

Software debounce: the 1 kHz kernel tick accepts a change after ~8 ms of stable level (`Input::tick()`).

| Button | Arduino Pin | Pull-down Resistor | 5 V leg |
|--------|-------------|--------------------|---------|
| UP     | D2          | 10 kΩ to GND       | Yes     |
| DOWN   | D3          | 10 kΩ to GND       | Yes     |
| LEFT   | D4          | 10 kΩ to GND       | Yes     |
| RIGHT  | D5          | 10 kΩ to GND       | Yes     |
| A      | D6          | 10 kΩ to GND       | Yes     |
| B      | D7          | 10 kΩ to GND       | Yes     |

---

### 2.3 Piezo Buzzer

The buzzer is driven by Timer 1 directly on **D9** (OC1A). Do not use Arduino's `Servo` library or `analogWrite()` on D9/D10, they need the same timer.

```
Arduino D9 ──[100 Ω]──┬── Buzzer (+)
                       │
                      GND ── Buzzer (–)
```

> The 100 Ω series resistor is optional but recommended to limit current. A passive piezo is required (active buzzers with built-in oscillators will produce only a single pitch).

Initialized in `Display::begin()`:
```cpp
pinMode(Pins::BUZZER, OUTPUT);
digitalWrite(Pins::BUZZER, LOW);
```

---

### 2.4 Red LED

Driven digitally HIGH/LOW on **D10**. Flashes on button-A press in the Rhythm game.

```
Arduino D10 ──[220 Ω]──── LED (+) ──── LED (–) ──── GND
```

| Parameter | Value  |
|-----------|--------|
| Pin       | D10    |
| Resistor  | 220 Ω  |
| Active    | HIGH   |
| Idle      | LOW    |

---

### 2.5 Blue LED

Driven digitally HIGH/LOW on **D11**. No game uses it yet.

```
Arduino D11 ──[220 Ω]──── LED (+) ──── LED (–) ──── GND
```

| Parameter | Value  |
|-----------|--------|
| Pin       | D11    |
| Resistor  | 220 Ω  |
| Active    | HIGH   |
| Idle      | LOW    |

---

### 2.6 Microphone Module (Analog)

An analog microphone/sound sensor module is connected to **A0**. The Rhythm game reads the ambient sound level via `analogRead(Pins::MIC)` and compares it against a calibrated baseline to detect blowing/clapping.

```
Mic Module VCC  ──── Arduino 5V (or 3.3 V, check module spec)
Mic Module GND  ──── Arduino GND
Mic Module AO   ──── Arduino A0
```

> Most cheap KY-038 / MAX9814 breakout boards have a VCC (5 V), GND, and AO (analog out) pin. Digital output (DO) is not used.

Calibration on game start averages 16 ADC readings, one per frame (~0.3 s, keep quiet). A trigger threshold of **+220 ADC counts** above this baseline is used to detect a sound event (`Mic.cpp`).

---

### 2.7 IR Module (Digital)

Used by the IRHello game. The module's OUT pin goes to **D12** (PCB connector J4) and must be LOW when it detects something, as on common FC-51 obstacle sensors.

```
IR Module VCC  ──── Arduino 5V
IR Module GND  ──── Arduino GND
IR Module OUT  ──── Arduino D12
```

---

## 3. Full Connection Diagram (Text Schematic)

```
                        Arduino Nano
                   ┌────────────────────┐
           USB ────┤ USB / RESET        │
                   │                    │
    BTN_UP ────────┤ D2         5V ─────┼──── VCC Rail
    BTN_DOWN ──────┤ D3        GND ─────┼──── GND Rail
    BTN_LEFT ──────┤ D4                 │
    BTN_RIGHT ─────┤ D5         A0 ─────┼──── Microphone AO
    BTN_A ─────────┤ D6                 │
    BTN_B ─────────┤ D7         A4 ─────┼──── OLED SDA
                   │            A5 ─────┼──── OLED SCL
    BUZZER ─────── ┤ D9                 │
    RED_LED ────── ┤ D10                │
    BLUE_LED ───── ┤ D11                │
                   └────────────────────┘

  VCC Rail ──┬──────────────────────────── OLED VCC
             ├── Button UP ──────── D2 ── [10kΩ] ── GND
             ├── Button DOWN ────── D3 ── [10kΩ] ── GND
             ├── Button LEFT ────── D4 ── [10kΩ] ── GND
             ├── Button RIGHT ───── D5 ── [10kΩ] ── GND
             ├── Button A ───────── D6 ── [10kΩ] ── GND
             └── Button B ───────── D7 ── [10kΩ] ── GND

  D9  ──[100Ω]──── Buzzer (+) ──── GND
  D10 ──[220Ω]──── Red LED (+) ─── Red LED (–) ─── GND
  D11 ──[220Ω]──── Blue LED (+) ── Blue LED (–) ── GND
```

---

## 4. Power Supply

| Source              | Recommended                                      |
|---------------------|--------------------------------------------------|
| USB (development)   | 5 V via USB Type-B Mini cable to Nano            |
| Battery (portable)  | 7–12 V via Nano VIN pin, or 5 V regulated to 5V |
| Current draw (est.) | ~30–50 mA (Nano) + ~20 mA (OLED) + ~20 mA (LEDs) + ~5 mA (mic) ≈ **~80–100 mA** |

---

## 5. Component Summary

| Component          | Part / Spec                    | Interface | Qty |
|--------------------|-------------------------------|-----------|-----|
| Microcontroller    | Arduino Nano (ATmega328P)     | —         | 1   |
| OLED Display       | SSD1306, 128×64, 0.96″, I²C   | I²C       | 1   |
| Tactile Buttons    | Standard 6×6 mm push-buttons  | Digital   | 6   |
| Piezo Buzzer       | Passive piezo                  | PWM/Tone  | 1   |
| Red LED            | 5 mm or SMD, any colour       | Digital   | 1   |
| Blue LED           | 5 mm or SMD, blue             | Digital   | 1   |
| Microphone Module  | KY-038 or equivalent (analog) | Analog    | 1   |
| Pull-down Resistors| 10 kΩ                         | —         | 6   |
| LED Resistors      | 220 Ω                         | —         | 2   |
| Buzzer Resistor    | 100 Ω (optional)              | —         | 1   |

---

## 6. Notes for Hardware Assembly

1. **Button wiring**: All buttons are wired active-HIGH with external 10 kΩ pull-down resistors. Do **not** use `INPUT_PULLUP` — the firmware uses `INPUT` mode.
2. **OLED I²C address**: The firmware uses `0x3C`. For a module set to `0x3D` (`SA0` pad/jumper), call `u8g2.setI2CAddress(0x7A)` before `u8g2.begin()` in `Display.cpp`.
3. **Buzzer type**: Use a **passive** piezo buzzer (no built-in oscillator). Active buzzers will not produce variable tones.
4. **LED polarity**: Connect the longer leg (anode/+) to the resistor side, shorter leg (cathode/–) to GND.
5. **Microphone module**: The module's digital output (DO) is unused; connect only the analog output (AO) to A0.
6. **Serial monitor**: Only the debug firmware (`archive/inputdebug.cpp`) uses the serial port, at 115200 baud. The game firmware leaves it off to save RAM.
7. **Upload**: Uses `/dev/ttyUSB0` at 115200 baud via `platformio.ini`. Adjust the port for your OS if needed.
