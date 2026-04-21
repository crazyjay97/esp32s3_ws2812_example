#pragma once
#include <stdint.h>

// Initialize HZK16 loader. Opens /hzk16.bin and /gb2312_utf8.bin from LittleFS.
// Safe to call even if files are missing — subsequent lookups will just fail.
void hzk16_init();

// Look up a 16x16 glyph by Unicode codepoint (BMP only, typically GB2312 range).
// Fills out[32] with row-major bitmap data: 2 bytes per row, 16 rows,
// bit 7 of byte 0 is top-left pixel.
// Returns true on success, false if not in font (caller should fall back).
bool hzk16_get_glyph(uint32_t codepoint, uint8_t out[32]);
