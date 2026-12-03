#include "motion.h"
#include <Arduino.h>
#include <Wire.h>

namespace {
constexpr uint8_t REG_DEVID         = 0x00;
constexpr uint8_t REG_THRESH_ACT    = 0x24;
constexpr uint8_t REG_ACT_INACT_CTL = 0x27;
constexpr uint8_t REG_BW_RATE       = 0x2C;
constexpr uint8_t REG_POWER_CTL     = 0x2D;
constexpr uint8_t REG_INT_ENABLE    = 0x2E;
constexpr uint8_t REG_INT_MAP       = 0x2F;
constexpr uint8_t REG_INT_SOURCE    = 0x30;
constexpr uint8_t REG_DATA_FORMAT   = 0x31;
constexpr uint8_t REG_DATAX0        = 0x32;

constexpr uint8_t DEVID_ADXL345 = 0xE5;

constexpr uint8_t POWER_STANDBY = 0x00;
constexpr uint8_t POWER_MEASURE = 0x08;
}  // namespace

bool Motion::begin(uint8_t address, uint8_t activityThreshold) {
  addr_ = address;
  if (read(REG_DEVID) != DEVID_ADXL345) return false;

  write(REG_POWER_CTL, POWER_STANDBY);   // configure in standby
  write(REG_DATA_FORMAT, 0x28);          // INT_INVERT (active-low) | FULL_RES | +-2 g
  write(REG_BW_RATE, 0x18);              // LOW_POWER | 25 Hz output data rate
  if (activityThreshold) {
    write(REG_THRESH_ACT, activityThreshold);
    write(REG_ACT_INACT_CTL, 0xF0);      // activity: AC-coupled, X + Y + Z
    write(REG_INT_MAP, 0x00);            // everything to INT1
    write(REG_INT_ENABLE, 0x10);         // Activity interrupt only
  } else {
    write(REG_INT_ENABLE, 0x00);         // polled: no interrupts
  }
  write(REG_POWER_CTL, POWER_MEASURE);
  delay(50);                             // first samples ready

  clearInterrupt();
  return true;
}

void Motion::arm() {
  // Standby -> measure restarts activity detection; in AC-coupled mode
  // the first sample becomes the new reference.
  write(REG_POWER_CTL, POWER_STANDBY);
  write(REG_POWER_CTL, POWER_MEASURE);
  delay(100);  // a couple of samples at 25 Hz
  clearInterrupt();
}

uint8_t Motion::clearInterrupt() {
  return read(REG_INT_SOURCE);
}

void Motion::readMg(int16_t& x, int16_t& y, int16_t& z) {
  readRaw(x, y, z);
  // FULL_RES: 3.9 mg/LSB, max +-512 LSB at +-2 g -> fits int16 after scaling.
  x = (int16_t)((int32_t)x * 39 / 10);
  y = (int16_t)((int32_t)y * 39 / 10);
  z = (int16_t)((int32_t)z * 39 / 10);
}

void Motion::readRaw(int16_t& x, int16_t& y, int16_t& z) {
  Wire.beginTransmission(addr_);
  Wire.write(REG_DATAX0);
  Wire.endTransmission(false);
  Wire.requestFrom(addr_, (uint8_t)6);
  uint8_t b[6] = {0};
  for (uint8_t i = 0; i < 6 && Wire.available(); i++) b[i] = Wire.read();
  x = (int16_t)(b[1] << 8 | b[0]);
  y = (int16_t)(b[3] << 8 | b[2]);
  z = (int16_t)(b[5] << 8 | b[4]);
}

void Motion::write(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(addr_);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

uint8_t Motion::read(uint8_t reg) {
  Wire.beginTransmission(addr_);
  Wire.write(reg);
  Wire.endTransmission(false);  // repeated start
  Wire.requestFrom(addr_, (uint8_t)1);
  return Wire.available() ? Wire.read() : 0;
}
