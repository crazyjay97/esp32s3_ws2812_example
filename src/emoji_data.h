#pragma once
#include <stddef.h>
#include <stdint.h>

// Palette legend for emoji ASCII art:
//   ' '  off          'R' red          'O' orange        'Y' yellow (bright)
//   'E'  gold          'L' light-orng   'G' green         'B' blue
//   'C'  cyan          'P' purple       'M' pink          'W' white
//   'K'  near-black    'N' brown        'T' light-gray    'S' gray
//   '.'  off (alias)

struct EmojiArt {
    const char* name;
    const char* rows[16];
    uint8_t animation_id;   // see kAnim* in emoji.cpp
};

extern const EmojiArt kEmojiArt[];
extern const size_t kEmojiCount;

// Animation identifiers
constexpr uint8_t kAnimStatic     = 0;
constexpr uint8_t kAnimBeating    = 1;
constexpr uint8_t kAnimFlicker    = 2;
constexpr uint8_t kAnimHueShift   = 3;
constexpr uint8_t kAnimBlink      = 4;
constexpr uint8_t kAnimTwinkle    = 5;
constexpr uint8_t kAnimFloat      = 6;
constexpr uint8_t kAnimStrobe     = 7;
constexpr uint8_t kAnimBloom      = 8;
constexpr uint8_t kAnimBob        = 9;
