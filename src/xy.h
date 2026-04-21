#pragma once

#include <stdint.h>

constexpr uint8_t kMatrixWidth = 16;
constexpr uint8_t kMatrixHeight = 16;
constexpr uint16_t kNumLeds = kMatrixWidth * kMatrixHeight;
constexpr bool kSerpentineLayout = true;
constexpr uint8_t kDataPin = 40;

inline uint16_t xy_to_index(uint8_t x, uint8_t y) {
    if (x >= kMatrixWidth || y >= kMatrixHeight) {
        return 0;
    }
    const uint16_t row_start = static_cast<uint16_t>(y) * kMatrixWidth;
    if (!kSerpentineLayout || (y % 2 == 0)) {
        return row_start + x;
    }
    return row_start + (kMatrixWidth - 1 - x);
}
