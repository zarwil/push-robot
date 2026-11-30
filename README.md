# Push robot

A 3D-printed robot with an Arduino Nano brain. It sleeps until pushed, then
opens its eyes on a 128×64 OLED, looks around, blinks and shows one of three
random messages.

## Parts

- Arduino Nano v3 (ATmega328P)
- 0.96" 128×64 SSD1306 OLED (I2C)
- ADXL345 accelerometer (GY-291)
- 3×AAA battery holder + slide switch

Wiring: [docs/wiring.md](docs/wiring.md)

## Build and upload

1. Open the repo root in VS Code with the PlatformIO extension.
2. Build: `pio run`
3. Upload: `pio run -t upload`

If upload fails with "not in sync", change `board` in `platformio.ini` to
`nanoatmega328new`.

## Customise

- Messages: `firmware/src/messages.cpp`
- Push sensitivity, text duration: `firmware/include/config.h`
- Eye animation keyframes: `WAKE_ANIM` in `firmware/src/face.cpp`
