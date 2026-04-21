#include "state.h"
#include <Preferences.h>
#include <string.h>

EffectState g_state;
static SemaphoreHandle_t s_mutex = nullptr;
static Preferences s_prefs;

static constexpr const char* kNs = "ws2812";

static void set_defaults(EffectState& s) {
    s.mode = Mode::Scene;
    s.brightness = 48;
    s.scene = Scene::Auto;

    strncpy(s.text, "Hello 2026", kTextMaxLen);
    s.text_color = 0xFF66AAu;
    s.text_bg = 0x000000u;
    s.text_speed = 4;

    s.emoji_id = 0;
    s.emoji_speed = 5;

    for (uint16_t i = 0; i < kNumLeds; ++i) {
        s.pixels[i] = 0u;
    }
    s.paint_style = PaintStyle::Solid;
    s.paint_speed = 4;
}

void state_init() {
    if (!s_mutex) {
        s_mutex = xSemaphoreCreateMutex();
    }
    set_defaults(g_state);
}

void state_lock() {
    xSemaphoreTake(s_mutex, portMAX_DELAY);
}

void state_unlock() {
    xSemaphoreGive(s_mutex);
}

void state_snapshot(EffectState& out) {
    state_lock();
    out = g_state;
    state_unlock();
}

void state_load() {
    s_prefs.begin(kNs, true);
    state_lock();
    if (s_prefs.isKey("s")) {
        s_prefs.getBytes("s", &g_state, sizeof(g_state));
    }
    state_unlock();
    s_prefs.end();
}

void state_save() {
    s_prefs.begin(kNs, false);
    state_lock();
    s_prefs.putBytes("s", &g_state, sizeof(g_state));
    state_unlock();
    s_prefs.end();
}
