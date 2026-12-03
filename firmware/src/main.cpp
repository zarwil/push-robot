// Push robot: sleeps until pushed, then shows an eye animation
// and one of three random texts on a 128x64 SSD1306 OLED.
//
// Flow:  power-on -> sequence -> sleep -> (push) -> sequence -> sleep ...
// Sleep = display off, MCU in power-down. The watchdog timer wakes it every
// SLEEP_WDTO for one accelerometer reading; no external interrupt is used.

#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <avr/sleep.h>
#include <avr/wdt.h>
#include <math.h>

#include "config.h"
#include "face.h"
#include "messages.h"
#include "motion.h"
#include "pins.h"

// _1_ = one-page (128 B) buffer; keeps RAM free on the 2 KB ATmega328P.
U8G2_SSD1306_128X64_NONAME_1_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
Face face(display);
Motion motion;

// ---------------------------------------------------------------------------

static uint32_t makeSeed() {
  uint32_t s = 0;
  for (uint8_t i = 0; i < 8; i++) {
    int16_t x, y, z;
    motion.readRaw(x, y, z);
    s = (s << 5) ^ (s >> 27) ^ (uint16_t)x ^ ((uint32_t)(uint16_t)y << 8) ^
        ((uint32_t)(uint16_t)z << 16) ^ analogRead(PIN_SEED_ADC);
    delay(41);  // new accelerometer sample at 25 Hz
  }
  return s ^ micros();
}

static void runSequence() {
  face.playWakeAnimation();
  const uint8_t i = random(MESSAGE_COUNT);
  DBG(i);
  face.showMessage((PGM_P)pgm_read_word(&MESSAGES[i]));
  delay(TEXT_HOLD_MS);
}

// Poll the accelerometer once; true if total acceleration exceeds the threshold.
static bool pushDetected() {
  int16_t x, y, z;
  motion.readMg(x, y, z);
  const uint16_t total =
      (uint16_t)sqrt((float)x * x + (float)y * y + (float)z * z);
#if DEBUG_SERIAL
  Serial.print(F("x="));
  Serial.print(x);
  Serial.print(F(" y="));
  Serial.print(y);
  Serial.print(F(" z="));
  Serial.print(z);
  Serial.print(F(" total="));
  Serial.print(total);
  Serial.println(F(" mg"));
#endif
  return total > WAKE_THRESHOLD_MG;
}

// Watchdog in interrupt-only mode: just wakes the MCU, never resets it.
ISR(WDT_vect) {
  wdt_disable();
}

// Power-down for SLEEP_WDTO. millis() does not advance while asleep.
static void sleepOneInterval() {
  DBG_FLUSH();  // finish sending debug output before the UART stops

  const uint8_t adcsra = ADCSRA;
  ADCSRA = 0;  // ADC off
  set_sleep_mode(SLEEP_MODE_PWR_DOWN);

  // WDTO_* encodes WDP3 in bit 3; in WDTCSR it lives at bit 5.
  const uint8_t prescaler = (SLEEP_WDTO & 0x07) | ((SLEEP_WDTO & 0x08) ? bit(WDP3) : 0);

  noInterrupts();
  MCUSR &= ~bit(WDRF);
  WDTCSR = bit(WDCE) | bit(WDE);     // timed sequence to change the WDT
  WDTCSR = bit(WDIE) | prescaler;    // interrupt mode, no reset
  wdt_reset();
  sleep_enable();
  // Disable brown-out detector during sleep (timed sequence).
  MCUCR = bit(BODS) | bit(BODSE);
  MCUCR = bit(BODS);
  interrupts();  // the next instruction always runs before any ISR
  sleep_cpu();

  // --- woken by the watchdog ---
  sleep_disable();
  ADCSRA = adcsra;
}

// ---------------------------------------------------------------------------

void setup() {
#if DEBUG_SERIAL
  Serial.begin(115200);
#endif
  // D2 (ADXL345 INT1) is unused; pull-up keeps it from floating if not wired.
  pinMode(PIN_ACCEL_INT, INPUT_PULLUP);

  Wire.begin();
  Wire.setClock(I2C_CLOCK_HZ);
  face.begin(I2C_ADDR_OLED, I2C_CLOCK_HZ);

  if (!motion.begin(I2C_ADDR_ACCEL)) {
    face.showMessage(PSTR("ADXL345\nnot found"));
    for (;;) {}
  }

  randomSeed(makeSeed());
  runSequence();  // sign of life on power-up
  face.sleep();
}

void loop() {
  if (pushDetected()) {
    face.wake();
    runSequence();
    face.sleep();
  }
  sleepOneInterval();
}
