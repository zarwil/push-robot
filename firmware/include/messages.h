#pragma once
#include <avr/pgmspace.h>
#include <stdint.h>

// Texts shown after the eye animation; one is picked at random.
// Stored in flash (PROGMEM). Edit them in src/messages.cpp.
constexpr uint8_t MESSAGE_COUNT = 3;
extern const char* const MESSAGES[MESSAGE_COUNT] PROGMEM;
