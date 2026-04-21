#pragma once

#include <FastLED.h>
#include <stdint.h>

void draw_rainbow_field(CRGB* leds, uint8_t t);
void draw_comet(CRGB* leds, uint8_t t);
void draw_ripple(CRGB* leds, uint8_t t);
void draw_confetti(CRGB* leds, uint8_t t);
void draw_scene_auto(CRGB* leds, uint8_t t);
