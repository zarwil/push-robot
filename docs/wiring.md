# Wiring

## Pin map

| From | Pin | To (Nano) | Notes |
|---|---|---|---|
| SSD1306 OLED | VCC | 5V | Module has its own 3.3 V regulator |
| SSD1306 OLED | GND | GND | |
| SSD1306 OLED | SDA | A4 | I2C data (shared) |
| SSD1306 OLED | SCL | A5 | I2C clock (shared) |
| ADXL345 (GY-291) | VCC | 5V | Module has its own 3.3 V regulator |
| ADXL345 (GY-291) | GND | GND | |
| ADXL345 (GY-291) | SDA | A4 | I2C data (shared) |
| ADXL345 (GY-291) | SCL | A5 | I2C clock (shared) |
| ADXL345 (GY-291) | INT1 | D2 | Optional. Unused by the robot firmware (sensor is polled); used by `acceltest` only. D2 has the internal pull-up on |
| ADXL345 (GY-291) | CS | VCC on module | High = I2C mode |
| ADXL345 (GY-291) | SDO | GND | I2C address 0x53 |
| 3×AAA | + | 5V (through slide switch) | **Not VIN** – VIN needs ~7 V |
| 3×AAA | − | GND | |

## I2C addresses

| Device | Address |
|---|---|
| SSD1306 | 0x3C (some boards 0x3D) |
| ADXL345 | 0x53 (SDO → GND) / 0x1D (SDO → VCC) |

## Notes

- **Check OLED pin order** on your board: both `VCC GND SCL SDA` and `GND VCC SCL SDA` exist.
- **Battery range:** 4.8 V fresh → ~3.3 V empty. Below ~3.8 V the 16 MHz ATmega328P is
  out of spec; expect glitches with nearly flat cells.
- **USB + battery:** switch the battery off when USB is plugged in, so USB doesn't push
  current back into alkaline cells.
- **Sleep current:** the MCU itself averages only ~0.05 mA (power-down, waking once a
  second for a few ms), but the Nano's power LED and USB-serial chip draw a few mA even
  in sleep. Removing the power LED helps a lot.
