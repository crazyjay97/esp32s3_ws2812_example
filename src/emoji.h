#pragma once
#include <FastLED.h>
#include "state.h"

void emoji_init();
void draw_emoji(CRGB* leds, const EffectState& state, uint8_t t);

// Access the base pixel table for a given emoji (256 RGB values, 0 == off).
// Returned pointer is owned by the module; do not modify.
const uint32_t* emoji_preview(uint8_t id);
const char* emoji_name(uint8_t id);
