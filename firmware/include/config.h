#pragma once
#include <stdint.h>
#include <avr/wdt.h>

// Push detection (polled). The robot runs its sequence when the total
// acceleration sqrt(x^2 + y^2 + z^2) exceeds this, in mg. Note: at rest the
// total is ~1000 mg (gravity), so values near 1000 trigger on sensor noise.
constexpr uint16_t WAKE_THRESHOLD_MG = 1000;

// Sleep time between accelerometer checks (power-down, woken by the
// watchdog timer). Must be one of the avr/wdt.h WDTO_* values:
// WDTO_250MS, WDTO_500MS, WDTO_1S, WDTO_2S, WDTO_4S, WDTO_8S.
constexpr uint8_t SLEEP_WDTO = WDTO_1S;

// How long the message stays on screen before going back to sleep.
constexpr uint16_t TEXT_HOLD_MS = 4000;

// I2C clock. 400 kHz makes a full-screen redraw ~25 ms instead of ~100 ms.
constexpr uint32_t I2C_CLOCK_HZ = 400000;

// Serial debug output. Costs ~200 B of RAM when enabled.
#define DEBUG_SERIAL 0

#if DEBUG_SERIAL
  #define DBG(x)      Serial.println(x)
  #define DBG_FLUSH() Serial.flush()
#else
  #define DBG(x)
  #define DBG_FLUSH()
#endif
