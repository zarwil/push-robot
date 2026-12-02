// OLED bring-up test: SSD1306 connected, ADXL345 NOT connected yet.
//  1. Scans the I2C bus and prints every device found over UART (115200).
//     Expected: 0x3C (OLED) found, 0x53 (accelerometer) missing.
//  2. Cycles through test screens every 2 s:
//       a) info: address, I2C clock, uptime, last redraw time
//       b) all pixels on        (dead pixel / brightness check)
//       c) checkerboard         (stuck row/column check)
//       d) UTF-8 text in helvB12, 3 lines (same font as the robot texts)
//       e) bouncing ball        (animation speed, prints ms/frame)
//  On-board LED: slow blink = OK, fast blink = OLED not found.
//
// Build/upload:  pio run -e oledtest -t upload
// Monitor:       pio device monitor -e oledtest

#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include "pins.h"
#include "config.h"

U8G2_SSD1306_128X64_NONAME_1_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);

static uint8_t oledAddr = 0;      // 0 = not found
static uint16_t lastDrawMs = 0;   // duration of the previous full redraw

static bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

static void scanBus() {
  Serial.println(F("I2C scan:"));
  uint8_t found = 0;
  for (uint8_t a = 1; a < 127; a++) {
    if (i2cPresent(a)) {
      Serial.print(F("  0x"));
      if (a < 16) Serial.print('0');
      Serial.print(a, HEX);
      if (a == 0x3C || a == 0x3D) Serial.print(F("  <- SSD1306 OLED"));
      else if (a == I2C_ADDR_ACCEL) Serial.print(F("  <- ADXL345"));
      Serial.println();
      found++;
    }
  }
  if (!found) Serial.println(F("  no devices! check SDA=A4, SCL=A5, VCC, GND"));

  if (i2cPresent(I2C_ADDR_OLED)) oledAddr = I2C_ADDR_OLED;
  else if (i2cPresent(0x3D)) oledAddr = 0x3D;

  Serial.print(F("OLED: "));
  if (oledAddr) { Serial.print(F("OK at 0x")); Serial.println(oledAddr, HEX); }
  else Serial.println(F("NOT FOUND"));
  Serial.print(F("ADXL345 at 0x53: "));
  Serial.println(i2cPresent(I2C_ADDR_ACCEL) ? F("present") : F("absent (expected)"));
}

static void drawInfo() {
  display.setFont(u8g2_font_6x10_tf);
  display.drawFrame(0, 0, 128, 64);
  display.drawStr(4, 12, "OLED test OK");
  display.setCursor(4, 26);
  display.print(F("addr 0x")); display.print(oledAddr, HEX);
  display.print(F("  ")); display.print(I2C_CLOCK_HZ / 1000); display.print(F("kHz"));
  display.setCursor(4, 40);
  display.print(F("uptime ")); display.print(millis() / 1000); display.print(F(" s"));
  display.setCursor(4, 54);
  display.print(F("redraw ")); display.print(lastDrawMs); display.print(F(" ms"));
}

static void drawAllOn() { display.drawBox(0, 0, 128, 64); }

static void drawChecker() {
  for (uint8_t y = 0; y < 64; y += 8)
    for (uint8_t x = ((y >> 3) & 1) * 8; x < 128; x += 16)
      display.drawBox(x, y, 8, 8);
}

static void drawUtf8() {
  display.setFont(u8g2_font_helvB12_tf);  // same font as the robot texts
  display.drawUTF8(0, 16, "Hyvää päivää");
  display.drawUTF8(0, 36, "ÅÄÖ åäö 0123");
  display.drawUTF8(0, 56, "123456789012");  // 12 chars = line width check
}

static void drawBall(int8_t x, int8_t y) {
  display.drawFrame(0, 0, 128, 64);
  display.drawDisc(x, y, 6);
}

// Draws one full frame with the page-buffer loop and records how long it took.
template <typename F>
static void render(F fn) {
  uint32_t t0 = millis();
  display.firstPage();
  do { fn(); } while (display.nextPage());
  lastDrawMs = millis() - t0;
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  Serial.println(F("\n=== push-robot hwtest: OLED ==="));

  Wire.begin();
  Wire.setClock(I2C_CLOCK_HZ);
  scanBus();
  if (!oledAddr) return;  // loop() will fast-blink

  display.setI2CAddress(oledAddr << 1);  // U8g2 wants the 8-bit address
  display.setBusClock(I2C_CLOCK_HZ);
  display.begin();
  display.setContrast(255);
}

void loop() {
  static uint32_t lastBlink = 0;
  uint32_t now = millis();
  uint16_t blinkMs = oledAddr ? 500 : 100;
  if (now - lastBlink >= blinkMs) {
    lastBlink = now;
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
  }
  if (!oledAddr) return;

  static uint8_t screen = 0xFF;
  static uint32_t screenStart = 0;
  if (screen == 0xFF || now - screenStart >= 2000) {
    screen = (screen + 1) % 5;
    screenStart = now;
    static const char* const names[] = {"info", "all on", "checker", "utf8", "ball"};
    Serial.print(F("screen: ")); Serial.println(names[screen]);
  }

  switch (screen) {
    case 0: render(drawInfo); delay(100); break;
    case 1: render(drawAllOn); break;
    case 2: render(drawChecker); break;
    case 3: render(drawUtf8); break;
    case 4: {
      static int8_t x = 20, y = 20, dx = 3, dy = 2;
      x += dx; y += dy;
      if (x <= 7 || x >= 120) dx = -dx;
      if (y <= 7 || y >= 56) dy = -dy;
      render([] { drawBall(x, y); });
      static uint8_t frames = 0;
      if (++frames == 20) {
        frames = 0;
        Serial.print(F("ball frame: ")); Serial.print(lastDrawMs); Serial.println(F(" ms"));
      }
      break;
    }
  }
}
