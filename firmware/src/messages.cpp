#include "messages.h"

// UTF-8 is fine (ä, ö, å). Use '\n' for a line break, max 3 lines.
// With the default font (helvB12) about 12 characters fit on one line.
static const char MSG_0[] PROGMEM = "Hei!\nMitä kuuluu?";
static const char MSG_1[] PROGMEM = "Älä tönäise!";
static const char MSG_2[] PROGMEM = "Hyvää\npäivää!";

const char* const MESSAGES[MESSAGE_COUNT] PROGMEM = { MSG_0, MSG_1, MSG_2 };
