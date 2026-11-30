#pragma once
#include <U8g2lib.h>
#include <avr/pgmspace.h>

// Everything drawn on the OLED: procedural eyes and text.
// Works with a U8g2 page-buffer display (firstPage/nextPage loop).
class Face {
public:
  explicit Face(U8G2& display) : d_(display) {}

  void begin(uint8_t i2cAddress, uint32_t busClockHz);

  // Eyes open, look left/right, blink. Blocks for ~2.5 s.
  void playWakeAnimation();

  // Centered text from flash (PROGMEM / PSTR). UTF-8, '\n' = new line, max 3 lines.
  void showMessage(PGM_P textP);

  void sleep();  // panel off (~10 uA)
  void wake();

private:
  void renderEyes(int8_t look, uint8_t openPct);
  void drawEyes(int8_t look, uint8_t openPct);

  U8G2& d_;
};
