// ADXL345 bring-up test: ADXL345 connected, SSD1306 OLED NOT connected.
// Reads the accelerometer and streams values over UART. Uses the robot's own
// Motion driver (motion.cpp), so it also checks the real register setup and
// the INT1 -> D2 wiring.
//
// At start-up the I2C bus is scanned. Expected: 0x53 (ADXL345) found,
// 0x3C (OLED) missing. With the OLED gone, the bus pull-ups come only from the
// GY-291 module (it has its own 4.7k on SDA/SCL), which is enough.
// If the ADXL345 is not found, detection is retried every second, so you can
// fix the wiring without resetting the board.
//
// Output (115200 baud), 10 lines/s:
//   x:  -4 y:  12 z: 251   mg x:  -15 y:   46 z:  978   |a| 980 mg   INT1:high
// Raw counts are 3.9 mg/LSB (full resolution, +-2 g). Lying flat, z should be
// ~256 counts (~1000 mg) and x, y near 0.
// When you tap/push the board, INT1 goes low and a "*** ACTIVITY ***" line is
// printed; the test then clears the latched interrupt.
// On-board LED: slow blink = OK, fast blink = ADXL345 not found,
//               short flash = activity interrupt seen.
//
// Serial commands (type a letter + Enter in the monitor):
//   s  sleep test: arm + power-down exactly like the robot firmware; wakes on
//      push and prints INT_SOURCE. If it wakes without a push, that is the bug.
//   p  pause / resume the value stream (to read the event lines)
//   +  raise / -  lower the activity threshold (62.5 mg per step)
//
// Build/upload:  pio run -e acceltest -t upload
// Monitor:       pio device monitor -e acceltest

#include <Arduino.h>
#include <Wire.h>
#include <avr/sleep.h>
#include "pins.h"
#include "config.h"
#include "motion.h"

static Motion motion;
static bool accelOk = false;
static uint16_t activityCount = 0;
static uint8_t threshold = 8;  // 62.5 mg/LSB -> 0.5 g change from rest
static bool streaming = true;

static bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;  // timeout returns 5, so never "present"
}

// Checks SDA/SCL idle levels before Wire is started. Both must read HIGH
// (pulled up). A LOW line means a short to GND, a swapped/miswired pin, or an
// unpowered module clamping the bus - and would make Wire hang.
static bool checkBusLines() {
  pinMode(SDA, INPUT);  // no internal pull-up: only external pull-ups count
  pinMode(SCL, INPUT);
  delay(2);
  bool sdaExt = digitalRead(SDA), sclExt = digitalRead(SCL);
  pinMode(SDA, INPUT_PULLUP);
  pinMode(SCL, INPUT_PULLUP);
  delay(2);
  bool sdaInt = digitalRead(SDA), sclInt = digitalRead(SCL);

  Serial.print(F("Bus lines: SDA(A4) "));
  Serial.print(sdaExt ? F("HIGH") : sdaInt ? F("high only w/ internal pull-up") : F("LOW!"));
  Serial.print(F(", SCL(A5) "));
  Serial.println(sclExt ? F("HIGH") : sclInt ? F("high only w/ internal pull-up") : F("LOW!"));

  if (!sdaInt || !sclInt) {
    Serial.println(F("A bus line is stuck LOW. Check for a short to GND, SDA/SCL"));
    Serial.println(F("swapped with another pin, and that the GY-291 has power."));
    return false;
  }
  if (!sdaExt || !sclExt)
    Serial.println(F("No external pull-ups (the OLED used to provide them). Add 4.7k to 3.3V."));
  return true;
}

static void scanBus() {
  Serial.println(F("I2C scan:"));
  uint8_t found = 0;
  for (uint8_t a = 1; a < 127; a++) {
    if (i2cPresent(a)) {
      Serial.print(F("  0x"));
      if (a < 16) Serial.print('0');
      Serial.print(a, HEX);
      if (a == I2C_ADDR_ACCEL) Serial.print(F("  <- ADXL345"));
      else if (a == 0x1D) Serial.print(F("  <- ADXL345 with SDO high? (want SDO->GND)"));
      else if (a == 0x3C || a == 0x3D) Serial.print(F("  <- SSD1306 OLED"));
      Serial.println();
      found++;
    }
  }
  if (!found) Serial.println(F("  no devices! check SDA=A4, SCL=A5, VCC, GND"));
  Serial.print(F("OLED at 0x3C: "));
  Serial.println(i2cPresent(I2C_ADDR_OLED) ? F("present") : F("absent (expected)"));
}

static void regWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(I2C_ADDR_ACCEL);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

// Proves INT1 is really wired to D2: flips the ADXL345 INT_INVERT bit so the
// idle INT1 level goes LOW then HIGH, and checks that D2 follows. D2 has its
// pull-up on during the check, so a disconnected wire reads HIGH both times.
static void checkInt1Wiring() {
  constexpr uint8_t REG_DATA_FORMAT = 0x31;
  motion.clearInterrupt();  // D2 already has its pull-up on (set in setup)
  regWrite(REG_DATA_FORMAT, 0x08);  // active-high: idle INT1 = LOW
  delay(5);
  bool idleLow = digitalRead(PIN_ACCEL_INT) == LOW;
  regWrite(REG_DATA_FORMAT, 0x28);  // back to active-low: idle INT1 = HIGH
  delay(5);
  bool idleHigh = digitalRead(PIN_ACCEL_INT) == HIGH;
  motion.clearInterrupt();

  Serial.print(F("INT1 -> D2 wiring: "));
  if (idleLow && idleHigh) Serial.println(F("OK (D2 follows INT1)"));
  else if (!idleLow && idleHigh) Serial.println(F("FAIL: D2 stays HIGH - INT1 not connected (or wired to INT2?)"));
  else if (idleLow && !idleHigh) Serial.println(F("FAIL: D2 stays LOW - shorted to GND?"));
  else Serial.println(F("FAIL: D2 inverted?!"));
}

static bool startAccel() {
  if (!motion.begin(I2C_ADDR_ACCEL, threshold)) return false;
  Serial.print(F("ADXL345 OK at 0x53, activity threshold "));
  Serial.print(threshold);
  Serial.print(F(" (= "));
  Serial.print(threshold * 625UL / 10);
  Serial.println(F(" mg)"));
  checkInt1Wiring();
  Serial.println(F("Tap or push the board to trigger INT1. Commands: s p + -"));
  delay(100);
  motion.clearInterrupt();  // drop anything latched during power-up
  return true;
}

static void onWake() {
  sleep_disable();
  detachInterrupt(digitalPinToInterrupt(PIN_ACCEL_INT));
}

// Same sequence as goToSleep() in main.cpp.
static void sleepTest() {
  motion.arm();
  Serial.print(F("Sleep test: armed, INT1="));
  Serial.println(digitalRead(PIN_ACCEL_INT) ? F("high") : F("LOW (will wake at once!)"));
  Serial.println(F("Sleeping - leave it still for a few seconds, then push."));
  Serial.flush();

  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  noInterrupts();
  sleep_enable();
  EIFR = bit(INTF0);
  attachInterrupt(digitalPinToInterrupt(PIN_ACCEL_INT), onWake, LOW);
  interrupts();
  sleep_cpu();
  sleep_disable();

  // millis() is frozen in power-down, so instead check INT_SOURCE: the
  // activity bit (0x10) must be set, otherwise the wake was not a push.
  uint8_t src = motion.clearInterrupt();
  Serial.print(F("Woke up! INT_SOURCE=0x"));
  Serial.print(src, HEX);
  Serial.println((src & 0x10) ? F(" (activity - OK)") : F(" (NO activity bit: D2 glitch/floating?)"));
}

static void handleCommand(char c) {
  switch (c) {
    case 's': sleepTest(); break;
    case 'p':
      streaming = !streaming;
      Serial.println(streaming ? F("stream on") : F("stream paused"));
      break;
    case '+': case '-':
      if (c == '+' && threshold < 255) threshold++;
      if (c == '-' && threshold > 1) threshold--;
      startAccel();
      break;
  }
}

static void printPadded(int16_t v, uint8_t width) {
  char buf[8];
  itoa(v, buf, 10);
  for (uint8_t n = strlen(buf); n < width; n++) Serial.print(' ');
  Serial.print(buf);
}

static int16_t toMg(int16_t raw) {
  return (int16_t)(((int32_t)raw * 39) / 10);  // 3.9 mg/LSB
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(PIN_ACCEL_INT, INPUT_PULLUP);  // INT1 is push-pull; pull-up keeps D2 HIGH
                                         // if the wire is broken (no random wakes)
  Serial.begin(115200);
  Serial.println(F("\n=== push-robot hwtest: ADXL345 ==="));

  checkBusLines();
  Wire.begin();
  Wire.setClock(I2C_CLOCK_HZ);
  Wire.setWireTimeout(25000, true);  // 25 ms: report instead of hanging on a stuck bus
  scanBus();
  if (Wire.getWireTimeoutFlag()) {
    Serial.println(F("I2C TIMEOUT during scan - bus stuck or no pull-ups."));
    Wire.clearWireTimeoutFlag();
  }

  accelOk = startAccel();
  if (!accelOk) {
    Serial.println(F("ADXL345 NOT FOUND at 0x53 (DEVID != 0xE5)."));
    Serial.println(F("Check SDA=A4, SCL=A5, VCC, GND, CS->VCC, SDO->GND."));
    Serial.println(F("Retrying every second..."));
  }
}

void loop() {
  static uint32_t lastBlink = 0, lastPrint = 0, flashUntil = 0, lastRetry = 0;
  uint32_t now = millis();

  if (!accelOk) {
    if (now - lastBlink >= 100) {
      lastBlink = now;
      digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    }
    if (now - lastRetry >= 1000) {
      lastRetry = now;
      accelOk = startAccel();
      if (!accelOk) Serial.println(F("ADXL345 still not found..."));
    }
    return;
  }

  while (Serial.available()) handleCommand(Serial.read());

  // Activity interrupt: INT1 is active-low and latched until INT_SOURCE is read.
  if (digitalRead(PIN_ACCEL_INT) == LOW) {
    activityCount++;
    uint8_t src = motion.clearInterrupt();
    Serial.print(F("*** ACTIVITY *** INT1 went low on D2 (#"));
    Serial.print(activityCount);
    Serial.print(F(") INT_SOURCE=0x"));
    Serial.println(src, HEX);
    flashUntil = now + 150;
  }

  if (now < flashUntil) {
    digitalWrite(LED_BUILTIN, HIGH);
  } else if (now - lastBlink >= 500) {
    lastBlink = now;
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
  }

  if (streaming && now - lastPrint >= 100) {
    lastPrint = now;
    if (!i2cPresent(I2C_ADDR_ACCEL)) {  // lost contact (loose wire / brown-out)
      Serial.println(F("ADXL345 stopped answering on I2C! Retrying..."));
      accelOk = false;
      return;
    }
    int16_t x, y, z;
    motion.readRaw(x, y, z);
    int16_t mx = toMg(x), my = toMg(y), mz = toMg(z);
    uint32_t mag2 = (int32_t)mx * mx + (int32_t)my * my + (int32_t)mz * mz;
    uint16_t mag = (uint16_t)sqrt((double)mag2);

    Serial.print(F("x:"));     printPadded(x, 5);
    Serial.print(F(" y:"));    printPadded(y, 5);
    Serial.print(F(" z:"));    printPadded(z, 5);
    Serial.print(F("   mg x:")); printPadded(mx, 6);
    Serial.print(F(" y:"));    printPadded(my, 6);
    Serial.print(F(" z:"));    printPadded(mz, 6);
    Serial.print(F("   |a| ")); printPadded(mag, 5);
    Serial.print(F(" mg   INT1:"));
    Serial.println(digitalRead(PIN_ACCEL_INT) ? F("high") : F("low"));
  }
}
