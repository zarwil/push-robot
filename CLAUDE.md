# Push robot – project context

A 3D-printed robot that sleeps until it is pushed, then shows an eye animation
and one of three random texts on an OLED, and goes back to sleep.

## Hardware (fixed)

- MCU: Arduino Nano v3 clone, ATmega328P @ 16 MHz, **2 KB RAM, 32 KB flash (30 KB usable)**
- Display: 0.96" 128×64 SSD1306 OLED, white, I2C @ 0x3C
- Accelerometer: ADXL345 (GY-291 module), I2C @ 0x53, INT1 → D2
- I2C: A4 = SDA, A5 = SCL, 400 kHz
- Power: 3×AAA (4.8 V → ~3.3 V) into the **5V pin** (not VIN), slide switch
- Full pin table: `docs/wiring.md`

## Repo layout

- `platformio.ini` – at repo root; sources live under `firmware/` (see `[platformio]` section)
- `firmware/src/main.cpp` – setup, state flow, sleep/wake
- `firmware/src/face.cpp`, `firmware/include/face.h` – eyes + text drawing (U8g2)
- `firmware/src/motion.cpp`, `firmware/include/motion.h` – raw-register ADXL345 driver
- `firmware/src/messages.cpp` – the random texts (PROGMEM, UTF-8)
- `firmware/include/pins.h`, `config.h` – pins, addresses, tunables
- `docs/` – wiring and notes

## Commands

- Build: `pio run`
- Upload: `pio run -t upload` (Nano must be plugged in)
- Serial monitor: `pio device monitor` (set `DEBUG_SERIAL 1` in `config.h` first)
- After every change, build and report the RAM/flash usage line.

## Constraints and conventions

- **RAM is the main constraint.** Keep global RAM use under ~1.2 KB so the stack has room.
  - U8g2 must use a page-buffer constructor (`_1_` or `_2_`), never `_F_`.
  - Constant data (texts, bitmaps, keyframes) goes in PROGMEM.
  - Use `F("...")` / `PSTR("...")` for string literals.
  - No `String`, no dynamic allocation.
- No Adafruit sensor/display libraries; ADXL345 is driven by raw registers.
- No accelerometer interrupt: the main app sleeps in power-down, the watchdog (interrupt
  mode, no reset) wakes it every `SLEEP_WDTO` for one ADXL345 reading, and it runs the
  sequence when total acceleration exceeds `WAKE_THRESHOLD_MG` (both in `config.h`).
  INT1 → D2 is still wired but unused (only `acceltest` uses it).
- Anything that uses Wire must run with interrupts enabled.
- Texts: UTF-8, `\n` = line break, max 3 lines, ~12 characters per line with `helvB12`.
- Keep commits small and focused; one feature per commit.
