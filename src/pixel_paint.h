#pragma once
#include <FastLED.h>
#include "state.h"

void draw_pixel_paint(CRGB* leds, const EffectState& state, uint8_t t);
