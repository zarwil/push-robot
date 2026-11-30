#pragma once
#include <stdint.h>

// Push sensitivity. ADXL345 THRESH_ACT units are 62.5 mg/LSB.
// 8 = 0.5 g change from rest. Lower = more sensitive.
constexpr uint8_t ACTIVITY_THRESHOLD = 8;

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
