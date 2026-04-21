#include "pixel_paint.h"
#include "xy.h"

static CRGB u32_to_crgb(uint32_t c) {
    return CRGB((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF);
}

static CRGB scale(CRGB c, uint8_t s) {
    return CRGB(((uint16_t)c.r * s) >> 8,
                ((uint16_t)c.g * s) >> 8,
                ((uint16_t)c.b * s) >> 8);
}

void draw_pixel_paint(CRGB* leds, const EffectState& state, uint8_t t) {
    const uint8_t speed = state.paint_speed == 0 ? 1 : state.paint_speed;

    switch (state.paint_style) {
        case PaintStyle::Solid: {
            for (int y = 0; y < 16; ++y) {
                for (int x = 0; x < 16; ++x) {
                    leds[xy_to_index(x, y)] = u32_to_crgb(state.pixels[y * 16 + x]);
                }
            }
            break;
        }
        case PaintStyle::Breathing: {
            const uint8_t b = 96 + (sin8(t * speed) >> 1);
            for (int y = 0; y < 16; ++y) {
                for (int x = 0; x < 16; ++x) {
                    const uint32_t c = state.pixels[y * 16 + x];
                    leds[xy_to_index(x, y)] = c ? scale(u32_to_crgb(c), b) : CRGB::Black;
                }
            }
            break;
        }
        case PaintStyle::Rainbow: {
            const uint8_t shift = t * (1 + speed / 2);
            for (int y = 0; y < 16; ++y) {
                for (int x = 0; x < 16; ++x) {
                    const uint32_t c = state.pixels[y * 16 + x];
                    if (!c) { leds[xy_to_index(x, y)] = CRGB::Black; continue; }
                    CHSV hsv = rgb2hsv_approximate(u32_to_crgb(c));
                    hsv.hue += shift;
                    leds[xy_to_index(x, y)] = CRGB(hsv);
                }
            }
            break;
        }
        case PaintStyle::Twinkle: {
            for (int y = 0; y < 16; ++y) {
                for (int x = 0; x < 16; ++x) {
                    const uint32_t c = state.pixels[y * 16 + x];
                    leds[xy_to_index(x, y)] = c ? scale(u32_to_crgb(c), 180) : CRGB::Black;
                }
            }
            const uint8_t sparks = 1 + speed / 3;
            for (uint8_t i = 0; i < sparks; ++i) {
                const uint8_t x = random8(16);
                const uint8_t y = random8(16);
                if (state.pixels[y * 16 + x] == 0) continue;
                leds[xy_to_index(x, y)] = CRGB::White;
            }
            break;
        }
    }
}
