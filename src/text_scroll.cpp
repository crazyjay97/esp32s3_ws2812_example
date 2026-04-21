#include "text_scroll.h"
#include <string.h>
#include "xy.h"
#include "fonts/font_ascii.h"
#include "fonts/font_hzk16.h"

static constexpr int kMaxBitmapCols = 2048;
static uint16_t s_bitmap[kMaxBitmapCols];
static int s_bitmap_cols = 0;
static char s_cached[kTextMaxLen] = {0};
static uint32_t s_offset = 0;
static uint8_t s_speed_accum = 0;

static void put_col(int& col, uint16_t bits) {
    if (col < kMaxBitmapCols) {
        s_bitmap[col++] = bits;
    }
}

static void draw_ascii_col(int& col, uint8_t ch) {
    uint8_t glyph[5];
    if (!font_ascii_get(ch, glyph)) {
        font_ascii_get('?', glyph);
    }
    const int y_off = 4;  // center 7 rows in 16: (16-7)/2 = 4
    for (int c = 0; c < 5; ++c) {
        uint16_t bits = 0;
        for (int r = 0; r < 7; ++r) {
            if (glyph[c] & (1 << r)) {
                bits |= (1u << (r + y_off));
            }
        }
        put_col(col, bits);
    }
    put_col(col, 0);  // 1-col spacing
}

static void draw_cjk_col(int& col, uint32_t codepoint) {
    uint8_t glyph[32];
    if (!hzk16_get_glyph(codepoint, glyph)) {
        draw_ascii_col(col, '?');
        return;
    }
    // HZK16 is row-major: 2 bytes per row (left byte, right byte), 16 rows.
    // Convert to column-major 16-bit columns (bit 0 = row 0).
    for (int c = 0; c < 16; ++c) {
        uint16_t bits = 0;
        for (int r = 0; r < 16; ++r) {
            const uint8_t byte = glyph[r * 2 + (c / 8)];
            const uint8_t mask = 0x80 >> (c % 8);
            if (byte & mask) {
                bits |= (1u << r);
            }
        }
        put_col(col, bits);
    }
    put_col(col, 0);  // 1-col spacing
}

static void build_bitmap(const char* text) {
    int col = 0;
    const uint8_t* p = (const uint8_t*)text;

    while (*p && col < kMaxBitmapCols - 32) {
        uint32_t cp = 0;
        int bytes = 0;
        if (*p < 0x80) {
            cp = *p;
            bytes = 1;
        } else if ((*p & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) {
            cp = ((uint32_t)(*p & 0x1F) << 6) | (p[1] & 0x3F);
            bytes = 2;
        } else if ((*p & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
            cp = ((uint32_t)(*p & 0x0F) << 12) |
                 ((uint32_t)(p[1] & 0x3F) << 6) |
                 (p[2] & 0x3F);
            bytes = 3;
        } else {
            ++p;
            continue;
        }
        p += bytes;

        if (cp < 0x80) {
            draw_ascii_col(col, (uint8_t)cp);
        } else {
            draw_cjk_col(col, cp);
        }
    }

    // Trailing 16 blank cols for seamless wrap
    for (int i = 0; i < 16 && col < kMaxBitmapCols; ++i) {
        put_col(col, 0);
    }

    s_bitmap_cols = col;
}

void draw_text_scroll(CRGB* leds, const EffectState& state, uint8_t /*t*/) {
    if (strncmp(s_cached, state.text, kTextMaxLen) != 0) {
        strncpy(s_cached, state.text, kTextMaxLen);
        s_cached[kTextMaxLen - 1] = 0;
        build_bitmap(s_cached);
        s_offset = 0;
        s_speed_accum = 0;
    }

    if (s_bitmap_cols <= 0) {
        fill_solid(leds, kNumLeds, CRGB::Black);
        return;
    }

    const uint8_t speed = state.text_speed == 0 ? 1 : state.text_speed;
    s_speed_accum += speed;
    while (s_speed_accum >= 10) {
        s_speed_accum -= 10;
        s_offset = (s_offset + 1) % s_bitmap_cols;
    }

    const CRGB fg((state.text_color >> 16) & 0xFF,
                  (state.text_color >> 8) & 0xFF,
                  state.text_color & 0xFF);
    const CRGB bg((state.text_bg >> 16) & 0xFF,
                  (state.text_bg >> 8) & 0xFF,
                  state.text_bg & 0xFF);

    for (int sx = 0; sx < kMatrixWidth; ++sx) {
        const uint32_t src = (s_offset + sx) % s_bitmap_cols;
        const uint16_t bits = s_bitmap[src];
        for (int y = 0; y < kMatrixHeight; ++y) {
            leds[xy_to_index(sx, y)] = (bits & (1u << y)) ? fg : bg;
        }
    }
}
