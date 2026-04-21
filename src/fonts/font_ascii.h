#pragma once
#include <stdint.h>

// 5x7 ASCII font for printable chars 0x20-0x7E.
// Each char is 5 bytes; each byte is one column; bit 0 = top row, bit 6 = bottom row.
// Returns true and fills `out[5]` if the codepoint has a glyph.
// Returns false for unknown codepoints (caller should fall back to '?').
bool font_ascii_get(uint8_t ch, uint8_t out[5]);

constexpr uint8_t kAsciiGlyphWidth = 5;
constexpr uint8_t kAsciiGlyphHeight = 7;
