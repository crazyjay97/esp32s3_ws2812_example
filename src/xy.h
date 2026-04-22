#pragma once

#include <stdint.h>

constexpr uint8_t kMatrixWidth = 16;
constexpr uint8_t kMatrixHeight = 16;
constexpr uint16_t kNumLeds = kMatrixWidth * kMatrixHeight;
constexpr bool kSerpentineLayout = true;
constexpr uint8_t kDataPin = 40;
constexpr bool kFlipX = false;
constexpr bool kFlipY = true;

inline uint16_t xy_to_index(uint8_t x, uint8_t y) {
    if (x >= kMatrixWidth || y >= kMatrixHeight) {
        return 0;
    }

    const uint8_t px = kFlipX ? (kMatrixWidth - 1 - x) : x;
    const uint8_t py = kFlipY ? (kMatrixHeight - 1 - y) : y;

    const uint16_t row_start = static_cast<uint16_t>(py) * kMatrixWidth;
    if (!kSerpentineLayout || (py % 2 == 0)) {
        return row_start + px;
    }
    return row_start + (kMatrixWidth - 1 - px);
}
