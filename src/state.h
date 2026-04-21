#pragma once

#include <stdint.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "xy.h"

enum class Mode : uint8_t { Scene = 0, Text = 1, Emoji = 2, Paint = 3 };
enum class Scene : uint8_t { Rainbow = 0, Comet = 1, Ripple = 2, Confetti = 3, Auto = 4 };
enum class PaintStyle : uint8_t { Solid = 0, Breathing = 1, Rainbow = 2, Twinkle = 3 };

constexpr size_t kTextMaxLen = 128;

struct EffectState {
    Mode mode;
    uint8_t brightness;

    Scene scene;

    char text[kTextMaxLen];
    uint32_t text_color;
    uint32_t text_bg;
    uint8_t text_speed;

    uint8_t emoji_id;
    uint8_t emoji_speed;

    uint32_t pixels[kNumLeds];
    PaintStyle paint_style;
    uint8_t paint_speed;
};

void state_init();
void state_load();
void state_save();

// Lock/unlock for direct access. Prefer snapshot() when possible.
void state_lock();
void state_unlock();

// Read-only global; access under state_lock()/state_unlock() or via snapshot().
extern EffectState g_state;

// Copy current state into `out` atomically.
void state_snapshot(EffectState& out);
