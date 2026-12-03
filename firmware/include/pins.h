#pragma once
#include <Arduino.h>

// I2C bus is the ATmega328P hardware TWI: A4 = SDA, A5 = SCL (fixed).

constexpr uint8_t PIN_ACCEL_INT = 2;   // ADXL345 INT1 -> D2 (wired, unused: sensor is polled)
constexpr uint8_t PIN_SEED_ADC  = A7;  // analog-only, left floating -> noise for randomSeed()

constexpr uint8_t I2C_ADDR_OLED  = 0x3C;  // SSD1306 (some boards 0x3D)
constexpr uint8_t I2C_ADDR_ACCEL = 0x53;  // ADXL345 with SDO tied to GND
