#include "emoji.h"
#include <string.h>
#include "xy.h"
#include "emoji_data.h"

static uint32_t s_pixels[16][kNumLeds];  // decoded base images
static uint8_t s_count = 0;

static uint32_t color_of(char c) {
    switch (c) {
        case 'R': return 0xFF3030u;
        case 'O': return 0xFF7000u;
        case 'Y': return 0xFFD000u;
        case 'E': return 0xFFC000u;
        case 'L': return 0xFFA040u;
        case 'G': return 0x30D030u;
        case 'B': return 0x3080F0u;
        case 'C': return 0x60E0FFu;
        case 'P': return 0xD040E0u;
        case 'M': return 0xFF70B0u;
        case 'W': return 0xFFFFFFu;
        case 'K': return 0x181818u;
        case 'N': return 0x8B4513u;
        case 'T': return 0xB0B0B0u;
        case 'S': return 0x606060u;
        default:  return 0u;
    }
}

void emoji_init() {
    s_count = (kEmojiCount < 16) ? (uint8_t)kEmojiCount : 16;
    for (uint8_t i = 0; i < s_count; ++i) {
        for (uint8_t y = 0; y < 16; ++y) {
            const char* row = kEmojiArt[i].rows[y];
            for (uint8_t x = 0; x < 16; ++x) {
                const char ch = row[x] ? row[x] : ' ';
                s_pixels[i][y * 16 + x] = color_of(ch);
            }
        }
    }
}

const uint32_t* emoji_preview(uint8_t id) {
    if (id >= s_count) id = 0;
    return s_pixels[id];
}

const char* emoji_name(uint8_t id) {
    if (id >= s_count) id = 0;
    return kEmojiArt[id].name;
}

static CRGB scale(const CRGB& c, uint8_t s) {
    return CRGB(((uint16_t)c.r * s) >> 8,
                ((uint16_t)c.g * s) >> 8,
                ((uint16_t)c.b * s) >> 8);
}

static CRGB u32_to_crgb(uint32_t c) {
    return CRGB((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF);
}

static void stamp(CRGB* leds, const uint32_t* src, int shift_y, uint8_t brightness) {
    for (int y = 0; y < 16; ++y) {
        const int sy = y + shift_y;
        for (int x = 0; x < 16; ++x) {
            CRGB out;
            if (sy < 0 || sy >= 16) {
                out = CRGB::Black;
            } else {
                const uint32_t c = src[sy * 16 + x];
                out = scale(u32_to_crgb(c), brightness);
            }
            leds[xy_to_index(x, y)] = out;
        }
    }
}

static void stamp_basic(CRGB* leds, const uint32_t* src, uint8_t brightness) {
    stamp(leds, src, 0, brightness);
}

// --- Animations ---

static void anim_static(CRGB* leds, const uint32_t* src, uint8_t /*t*/, uint8_t /*speed*/) {
    stamp_basic(leds, src, 255);
}

static void anim_beating(CRGB* leds, const uint32_t* src, uint8_t t, uint8_t speed) {
    // BPM-like pulse: scale 170..255
    const uint8_t phase = t * (1 + speed);
    const uint8_t s = 170 + (sin8(phase) >> 2);
    stamp_basic(leds, src, s);
}

static void anim_hue_shift(CRGB* leds, const uint32_t* src, uint8_t t, uint8_t speed) {
    const uint8_t shift = t * (1 + speed / 2);
    for (int y = 0; y < 16; ++y) {
        for (int x = 0; x < 16; ++x) {
            const uint32_t c = src[y * 16 + x];
            if (c == 0) {
                leds[xy_to_index(x, y)] = CRGB::Black;
                continue;
            }
            CRGB rgb = u32_to_crgb(c);
            CHSV hsv = rgb2hsv_approximate(rgb);
            hsv.hue += shift;
            leds[xy_to_index(x, y)] = CRGB(hsv);
        }
    }
}

static void anim_flicker(CRGB* leds, const uint32_t* src, uint8_t t, uint8_t speed) {
    (void)t;
    for (int y = 0; y < 16; ++y) {
        for (int x = 0; x < 16; ++x) {
            const uint32_t c = src[y * 16 + x];
            if (c == 0) {
                leds[xy_to_index(x, y)] = CRGB::Black;
                continue;
            }
            uint8_t jitter = random8(40 + speed * 10);
            CRGB rgb = u32_to_crgb(c);
            rgb.r = qsub8(rgb.r, jitter);
            rgb.g = qsub8(rgb.g, jitter);
            rgb.b = qsub8(rgb.b, jitter);
            leds[xy_to_index(x, y)] = rgb;
        }
    }
}

static void anim_blink(CRGB* leds, const uint32_t* src, uint8_t t, uint8_t speed) {
    stamp_basic(leds, src, 255);
    // Every ~2s (t rolls 0..255 roughly every 4s at 60fps), close eyes for ~8 frames
    const uint16_t mod = 256 / (1 + speed);
    const bool eyes_closed = (t % mod) < 6;
    if (!eyes_closed) return;
    // Darken any "K" eye pixels on rows 5-6 (hardcoded for smile/ghost geometry);
    // also darken everything with luminance > 200 on those rows to simulate closed eyes.
    for (int y = 5; y <= 6; ++y) {
        for (int x = 0; x < 16; ++x) {
            leds[xy_to_index(x, y)].fadeToBlackBy(128);
        }
    }
}

static void anim_twinkle(CRGB* leds, const uint32_t* src, uint8_t /*t*/, uint8_t speed) {
    stamp_basic(leds, src, 220);
    const uint8_t sparks = 2 + speed / 2;
    for (uint8_t i = 0; i < sparks; ++i) {
        const uint8_t x = random8(16);
        const uint8_t y = random8(16);
        if (src[y * 16 + x] == 0) continue;  // only sparkle on lit pixels
        leds[xy_to_index(x, y)] = CRGB::White;
    }
}

static void anim_float(CRGB* leds, const uint32_t* src, uint8_t t, uint8_t speed) {
    const int shift = (int)(sin8(t * (1 + speed / 2)) >> 6) - 2;  // -2..+1
    const uint8_t brightness = 200 + (sin8(t * 3) >> 2);
    stamp(leds, src, shift, brightness);
}

static void anim_strobe(CRGB* leds, const uint32_t* src, uint8_t t, uint8_t speed) {
    const uint16_t mod = 120 / (1 + speed / 2);
    const bool flash = (t % mod) < 4;
    if (flash) {
        for (int y = 0; y < 16; ++y) {
            for (int x = 0; x < 16; ++x) {
                leds[xy_to_index(x, y)] = src[y * 16 + x] ? CRGB::White : CRGB::Black;
            }
        }
    } else {
        stamp_basic(leds, src, 200);
    }
}

static void anim_bloom(CRGB* leds, const uint32_t* src, uint8_t t, uint8_t speed) {
    const uint8_t brightness = 128 + (sin8(t * (1 + speed)) >> 1);
    stamp_basic(leds, src, brightness);
}

static void anim_bob(CRGB* leds, const uint32_t* src, uint8_t t, uint8_t speed) {
    const int shift = (int)(sin8(t * (2 + speed)) >> 6) - 2;
    stamp(leds, src, shift, 255);
}

static void (*anim_fn(uint8_t id))(CRGB*, const uint32_t*, uint8_t, uint8_t) {
    switch (id) {
        case kAnimBeating:  return anim_beating;
        case kAnimFlicker:  return anim_flicker;
        case kAnimHueShift: return anim_hue_shift;
        case kAnimBlink:    return anim_blink;
        case kAnimTwinkle:  return anim_twinkle;
        case kAnimFloat:    return anim_float;
        case kAnimStrobe:   return anim_strobe;
        case kAnimBloom:    return anim_bloom;
        case kAnimBob:      return anim_bob;
        default:            return anim_static;
    }
}

void draw_emoji(CRGB* leds, const EffectState& state, uint8_t t) {
    const uint8_t id = state.emoji_id < s_count ? state.emoji_id : 0;
    const uint8_t speed = state.emoji_speed == 0 ? 1 : state.emoji_speed;
    anim_fn(kEmojiArt[id].animation_id)(leds, s_pixels[id], t, speed);
}
