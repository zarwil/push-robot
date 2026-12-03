# Push robot

A 3D-printed robot with an Arduino Nano brain. It sleeps until pushed, then
opens its eyes on a 128×64 OLED, looks around, blinks and shows one of three
random messages before going back to sleep.

## How push detection works

The Nano sleeps in power-down mode with the display off. Every second the
watchdog timer wakes it for a few milliseconds to read the ADXL345 once. If
the total acceleration √(x² + y² + z²) is above `WAKE_THRESHOLD_MG`, the robot
runs its sequence; otherwise it goes straight back to sleep. No accelerometer
interrupt is used.

- Reaction time is up to 1 s, and a very short tap that happens between two
  readings can be missed.
- At rest the total is about 1000 mg (gravity), so set the threshold clearly
  above that, or the robot will trigger on sensor noise.
- Sleep interval and threshold are in `firmware/include/config.h`.

## Parts

- Arduino Nano v3 (ATmega328P, 16 MHz)
- 0.96" 128×64 SSD1306 OLED (I2C)
- ADXL345 accelerometer (GY-291 module)
- 3×AAA battery holder + slide switch

## Wiring

Both modules share the I2C bus on A4/A5. The ADXL345 INT1 → D2 wire is not
used by the robot firmware (it polls the sensor); it is only needed for the
`acceltest` INT1 checks and can be left in place.

```
                 Arduino Nano
               ┌─────────────┐
 3×AAA + ──sw──┤ 5V          │
 3×AAA − ──────┤ GND         │
               │             │
               │ A4 (SDA) ───┼──┬── OLED SDA
               │             │  └── ADXL345 SDA
               │ A5 (SCL) ───┼──┬── OLED SCL
               │             │  └── ADXL345 SCL
               │ D2 (INT0) ──┼───── ADXL345 INT1 (optional, unused)
               └─────────────┘
 OLED + ADXL345 VCC → 5V, GND → GND
 ADXL345 CS → VCC (I2C mode), SDO → GND (address 0x53)
```

| From | Pin | To (Nano) | Notes |
|---|---|---|---|
| SSD1306 OLED | VCC | 5V | Module has its own 3.3 V regulator |
| SSD1306 OLED | GND | GND | |
| SSD1306 OLED | SDA | A4 | I2C data (shared) |
| SSD1306 OLED | SCL | A5 | I2C clock (shared) |
| ADXL345 (GY-291) | VCC | 5V | Module has its own 3.3 V regulator |
| ADXL345 (GY-291) | GND | GND | |
| ADXL345 (GY-291) | SDA | A4 | I2C data (shared) |
| ADXL345 (GY-291) | SCL | A5 | I2C clock (shared) |
| ADXL345 (GY-291) | INT1 | D2 | Optional. Unused by the robot firmware (sensor is polled); used by `acceltest` only |
| ADXL345 (GY-291) | CS | VCC on module | High = I2C mode |
| ADXL345 (GY-291) | SDO | GND | I2C address 0x53 |
| 3×AAA | + | 5V (through slide switch) | **Not VIN**: VIN needs ~7 V |
| 3×AAA | − | GND | |

I2C addresses: OLED **0x3C** (some boards 0x3D), ADXL345 **0x53**
(0x1D if SDO is tied high). Bus speed is 400 kHz.

Things to watch:

- **OLED pin order varies:** both `VCC GND SCL SDA` and `GND VCC SCL SDA` exist.
  Check the labels on your board.
- **I2C pull-ups:** the OLED and GY-291 modules each normally have 4.7 kΩ
  pull-ups on SDA/SCL. If a module without them is used alone, add 4.7 kΩ
  from SDA and SCL to 3.3 V.
- **USB + battery:** switch the battery off while USB is plugged in.

More detail (battery range, sleep current): [docs/wiring.md](docs/wiring.md)

## Build and upload

1. Open the repo root in VS Code with the PlatformIO extension.
2. Build: `pio run`
3. Upload: `pio run -t upload`

If upload fails with "not in sync", change `board` in `platformio.ini` to
`nanoatmega328new`.

For serial debug output, set `DEBUG_SERIAL 1` in `firmware/include/config.h`,
then run `pio device monitor` (115200 baud). Each wake-up prints one line:

```
x=-15 y=46 z=978 total=980 mg
```

Turn it off again for battery use.

## Hardware tests

Standalone test sketches in `firmware/hwtest/` are useful for bringing up the
hardware one part at a time. Each has its own PlatformIO environment. Output
is at 115200 baud.

| Env | What's connected | What it checks |
|---|---|---|
| `hwtest` | Nano only | LED blink, UART heartbeat and echo |
| `oledtest` | Nano + OLED | I2C scan, test screens, UTF-8 font, redraw speed |
| `acceltest` | Nano + ADXL345 (no OLED needed) | Bus line levels, I2C scan, X/Y/Z readings, INT1 activity events |

Run one with:

```
pio run -e acceltest -t upload
pio device monitor -e acceltest
```

On-board LED in the tests: slow blink = OK, fast blink = device not found.

`acceltest` also checks that INT1 really reaches D2, and takes serial
commands: `s` = interrupt sleep test (wakes on an INT1 activity interrupt;
the robot firmware no longer sleeps this way), `p` = pause/resume the value
stream, `+`/`-` = change the activity threshold.

### Robot runs its sequence without being pushed

The robot should only run its sequence once at power-on and then once per
push. If it repeats on its own, the total acceleration at rest is above
`WAKE_THRESHOLD_MG`. Set `DEBUG_SERIAL 1` in `config.h`, watch the `total=`
values with the robot standing still, and raise the threshold well above
them (e.g. 1200–1300 mg).

### Troubleshooting I2C

- **Output stops after `I2C scan:`** (older test builds) or the test reports
  `LOW!` / `I2C TIMEOUT`: SDA or SCL is held low. Check for a short to GND,
  swapped wires, and that the module has power.
- **`high only w/ internal pull-up`:** no external pull-ups on the bus. Add
  4.7 kΩ resistors to 3.3 V.
- **ADXL345 found at 0x1D instead of 0x53:** SDO is high; tie it to GND.

## Customise

- Messages: `firmware/src/messages.cpp` (UTF-8, `\n` = line break, max 3
  lines, about 12 characters per line)
- Push threshold (`WAKE_THRESHOLD_MG`), sleep interval (`SLEEP_WDTO`), text
  duration: `firmware/include/config.h`
- Eye animation keyframes: `WAKE_ANIM` in `firmware/src/face.cpp`
