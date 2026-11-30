#include "face.h"
#include <string.h>

namespace {

// Eye geometry (128x64 screen)
constexpr uint8_t EYE_W = 36;
constexpr uint8_t EYE_H = 40;
constexpr uint8_t EYE_R = 8;       // corner radius
constexpr uint8_t PUPIL_R = 7;
constexpr uint8_t EYE_CX[2] = {36, 92};
constexpr uint8_t EYE_CY = 32;

// Animation keyframes. `ms` = time to move from the previous key to this one.
// look: pupil offset in px (-10..10), open: 0..100 %.
struct Key {
  int8_t look;
  uint8_t open;
  uint16_t ms;
};

const Key WAKE_ANIM[] PROGMEM = {
    {0, 0, 0},       // closed
    {0, 100, 200},   // open
    {0, 100, 400},   // hold
    {-10, 100, 160}, // look left
    {-10, 100, 350},
    {10, 100, 280},  // look right
    {10, 100, 350},
    {0, 100, 160},   // center
    {0, 10, 80},     // blink
    {0, 100, 80},
    {0, 100, 300},
};
constexpr uint8_t WAKE_ANIM_LEN = sizeof(WAKE_ANIM) / sizeof(WAKE_ANIM[0]);
constexpr uint8_t FRAME_MS = 40;

constexpr uint8_t MAX_LINES = 3;
constexpr uint8_t MAX_TEXT = 64;

}  // namespace

void Face::begin(uint8_t i2cAddress, uint32_t busClockHz) {
  d_.setI2CAddress(i2cAddress << 1);  // U8g2 wants the 8-bit form
  d_.setBusClock(busClockHz);
  d_.begin();
  d_.setFontMode(1);
}

void Face::sleep() { d_.setPowerSave(1); }
void Face::wake() { d_.setPowerSave(0); }

void Face::drawEyes(int8_t look, uint8_t openPct) {
  uint8_t h = (uint16_t)EYE_H * openPct / 100;
  if (h < 2) h = 2;

  for (uint8_t i = 0; i < 2; i++) {
    const int16_t cx = EYE_CX[i];
    const int16_t x = cx - EYE_W / 2 + look / 3;  // whole eye shifts a little
    const int16_t y = EYE_CY - h / 2;

    d_.setDrawColor(1);
    const uint8_t maxR = (h - 1) / 2;
    const uint8_t r = maxR < EYE_R ? maxR : EYE_R;
    if (r >= 2) d_.drawRBox(x, y, EYE_W, h, r);
    else        d_.drawBox(x, y, EYE_W, h);

    if (h > 2 * PUPIL_R + 4) {  // pupil only when the eye is open enough
      d_.setDrawColor(0);
      d_.drawDisc(cx + look, EYE_CY, PUPIL_R);
      d_.setDrawColor(1);
    }
  }
}

void Face::renderEyes(int8_t look, uint8_t openPct) {
  d_.firstPage();
  do {
    drawEyes(look, openPct);
  } while (d_.nextPage());
}

void Face::playWakeAnimation() {
  int8_t look = 0;
  uint8_t open = 0;

  for (uint8_t k = 0; k < WAKE_ANIM_LEN; k++) {
    Key key;
    memcpy_P(&key, &WAKE_ANIM[k], sizeof key);

    if (k > 0 && key.look == look && key.open == open) {  // pure hold
      delay(key.ms);
      continue;
    }

    uint8_t steps = key.ms / FRAME_MS;
    if (steps == 0) steps = 1;

    for (uint8_t s = 1; s <= steps; s++) {
      const uint32_t t0 = millis();
      const int8_t l = look + (int16_t)(key.look - look) * s / steps;
      const uint8_t o = open + (int16_t)(key.open - open) * s / steps;
      renderEyes(l, o);
      const uint32_t dt = millis() - t0;
      if (dt < FRAME_MS) delay(FRAME_MS - dt);
    }
    look = key.look;
    open = key.open;
  }
}

void Face::showMessage(PGM_P textP) {
  char buf[MAX_TEXT];
  strncpy_P(buf, textP, sizeof buf - 1);
  buf[sizeof buf - 1] = '\0';

  // Split into lines in place.
  const char* lines[MAX_LINES];
  uint8_t n = 0;
  lines[n++] = buf;
  for (char* p = buf; *p; p++) {
    if (*p == '\n') {
      *p = '\0';
      if (n == MAX_LINES) break;
      lines[n++] = p + 1;
    }
  }

  d_.setFont(u8g2_font_helvB12_tf);  // _tf = includes Latin-1 (ä, ö, å)
  const int8_t ascent = d_.getAscent();
  const int8_t descent = d_.getDescent();  // negative
  const uint8_t lineH = ascent - descent + 2;
  const int16_t y0 = (64 - n * lineH) / 2 + ascent;

  d_.firstPage();
  do {
    for (uint8_t i = 0; i < n; i++) {
      const int16_t w = d_.getUTF8Width(lines[i]);
      d_.drawUTF8((128 - w) / 2, y0 + i * lineH, lines[i]);
    }
  } while (d_.nextPage());
}
