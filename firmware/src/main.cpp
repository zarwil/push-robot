// Push robot: sleeps until pushed, then shows an eye animation
// and one of three random texts on a 128x64 SSD1306 OLED.
//
// Flow:  power-on -> sequence -> sleep -> (push) -> sequence -> sleep ...

#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <avr/sleep.h>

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

static void onWake() {
  // LOW-level interrupt keeps firing while INT1 is low, so detach at once.
  sleep_disable();
  detachInterrupt(digitalPinToInterrupt(PIN_ACCEL_INT));
}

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

static void goToSleep() {
  face.sleep();
  motion.arm();  // new rest reference + clear pending interrupt (needs Wire/interrupts)
#if DEBUG_SERIAL
  // INT1 must be HIGH here, or the MCU wakes again immediately.
  Serial.print(F("sleep, INT1="));
  Serial.println(digitalRead(PIN_ACCEL_INT) ? F("high") : F("LOW (will wake at once!)"));
#endif
  DBG_FLUSH();

  const uint8_t adcsra = ADCSRA;
  ADCSRA = 0;  // ADC off
  set_sleep_mode(SLEEP_MODE_PWR_DOWN);

  noInterrupts();
  sleep_enable();
  EIFR = bit(INTF0);
  // Only a LOW-level interrupt is guaranteed to wake the 328P from power-down;
  // the ADXL345 INT1 is configured active-low for this.
  attachInterrupt(digitalPinToInterrupt(PIN_ACCEL_INT), onWake, LOW);
  // Disable brown-out detector during sleep (timed sequence).
  MCUCR = bit(BODS) | bit(BODSE);
  MCUCR = bit(BODS);
  interrupts();  // the next instruction always runs before any ISR
  sleep_cpu();

  // --- woken by push ---
  sleep_disable();
  ADCSRA = adcsra;
  const uint8_t src = motion.clearInterrupt();
  face.wake();
#if DEBUG_SERIAL
  static uint16_t wakes = 0;
  Serial.print(F("wake #"));
  Serial.print(++wakes);
  Serial.print(F(" INT_SOURCE=0x"));
  Serial.print(src, HEX);
  Serial.println((src & 0x10) ? F(" (activity)") : F(" (NO activity bit: spurious/floating D2?)"));
#else
  (void)src;
#endif
}

// ---------------------------------------------------------------------------

void setup() {
#if DEBUG_SERIAL
  Serial.begin(115200);
#endif
  pinMode(PIN_ACCEL_INT, INPUT_PULLUP);  // INT1 is push-pull; pull-up keeps D2 HIGH
                                         // if the wire is broken (no random wakes)

  Wire.begin();
  Wire.setClock(I2C_CLOCK_HZ);
  face.begin(I2C_ADDR_OLED, I2C_CLOCK_HZ);

  if (!motion.begin(I2C_ADDR_ACCEL, ACTIVITY_THRESHOLD)) {
    face.showMessage(PSTR("ADXL345\nnot found"));
    for (;;) {}
  }

  randomSeed(makeSeed());
  runSequence();  // sign of life on power-up
}

void loop() {
  goToSleep();
  runSequence();
}
