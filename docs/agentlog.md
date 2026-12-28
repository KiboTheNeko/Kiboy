# KiboyLite Agent Execution Log

**Status:** [ ] Pending / [ ] In Progress / [x] Completed / [ ] Blocked
**Last Updated:** 2026-06-02 18:42:05

## Task Queue — Phase 1 (Full Buffer Attempt)
- [x] **T1:** Read `resources.md` for architectural context.
- [x] **T2:** Fix syntax error in `Display.cpp` (remove extra brace). *(No extra brace found — syntax already clean)*
- [x] **T3:** Update `Display.cpp` constructor from `_1_` to `_F_` buffer mode. *(Also updated Display.h extern)*
- [x] **T4:** Update `main.cpp` rendering logic to `clearBuffer()/sendBuffer()`.
- [x] **T5:** Implement frame-rate limiter in `main.cpp`. *(33ms / ~30 FPS)*
- [x] **T6:** Run PlatformIO build check (`pio run -t size`). *(Build SUCCESS in 18.11s)*
- [x] **T7:** Verify RAM usage is under 1800 bytes. *(FAILED — 2330 bytes, 113.8%)*
- [x] **T8:** Final log update and handover to user.

## RAM Recovery Protocol — Phase 2 (Two-Page Buffer)
- [x] **R1:** Revert `Display.cpp` constructor to `_2_` (two-page buffer). Updated `Display.h` extern to match.
- [x] **R2:** Revert `main.cpp` rendering to `firstPage()/nextPage()` page-loop. Kept `millis()` frame limiter. Changed FRAME_TIME from 33ms to 40ms (~25 FPS).
- [x] **R3:** Build check (`pio run -t size`). *(Build SUCCESS in 13.29s)*
- [x] **R4:** RAM verification. *(PASSED — 1562 bytes, 76.3%)*

## Build Output (Phase 2 — Final)
```
AVR Memory Usage
----------------
Device: atmega328p
Program:   18788 bytes (57.3% Full)   ✅
Data:       1562 bytes (76.3% Full)   ✅ UNDER 1900 LIMIT
```

## Build Output (Phase 1 — Failed)
```
AVR Memory Usage
----------------
Device: atmega328p
Program:   18750 bytes (57.2% Full)   ✅
Data:       2330 bytes (113.8% Full)   ❌ OVER LIMIT
```

## Phase 3 — Real-Time Kernel (2026-12-28)
Measured with `firmware/test/sim/run.sh` (simavr, ATmega328P at 16 MHz, SSD1306 at 400 kHz). Not yet flashed to hardware.

| | Before | After |
|---|---|---|
| Frame rate | 18-23 fps | 61 fps in every game |
| Menu press to screen | 95 ms, worst 133 ms | 17 ms, worst 26 ms |
| Flash | 18788 bytes | 13170 bytes |
| Static RAM | 1562 bytes | 1498 bytes |

## Phase 4 — Complete Games (2026-12-28)
All 9 games have full rules, scoring, rising difficulty, sound, pause and saved high scores.
Flash 23102 of 30720 bytes (75%), static RAM 1700 of 2048 bytes (83%). The deepest stack seen in the simulator is about 100 bytes, which leaves about 250 bytes free. Not yet flashed to hardware.

## Errors & Blockers Encountered
- **T2 Note:** `resources.md` mentioned an extra `}` in `Display::begin()`, but the current code has no syntax error. Skipped fix — no action needed.
- **⚠️ RESOLVED — T7 RAM OVERFLOW:** `_F_` mode used 1024-byte framebuffer causing 113.8% RAM usage. Resolved by switching to `_2_` (two-page, 256-byte buffer) in Phase 2.

## Resume Point
Phase 4 complete in simulation. Next step: flash and test on hardware.
