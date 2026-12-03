#pragma once
#include <stdint.h>

// Minimal ADXL345 driver over I2C (raw registers, no sensor library).
// The robot firmware polls it (activityThreshold = 0, no interrupt).
// With activityThreshold > 0 the "activity" interrupt is set up on INT1,
// active-low and latched until INT_SOURCE is read (used by hwtest/accel_test).
class Motion {
public:
  // Returns false if no ADXL345 answers at `address`.
  // activityThreshold: 62.5 mg/LSB; 0 = no interrupt (polled use).
  bool begin(uint8_t address, uint8_t activityThreshold = 0);

  // Restart measurement so the activity reference is the current
  // (resting) orientation, then clear any pending interrupt.
  // Needs interrupts enabled (uses Wire).
  void arm();

  // Read INT_SOURCE, which releases the INT1 line. Returns its value
  // (bit 4 = Activity, bit 7 = DATA_READY) for debugging.
  uint8_t clearInterrupt();

  void readRaw(int16_t& x, int16_t& y, int16_t& z);

  // Read all axes in milli-g (FULL_RES, 3.9 mg/LSB).
  void readMg(int16_t& x, int16_t& y, int16_t& z);

private:
  void write(uint8_t reg, uint8_t value);
  uint8_t read(uint8_t reg);

  uint8_t addr_ = 0x53;
};
