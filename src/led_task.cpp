#include "led_task.h"
#include <FastLED.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "xy.h"
#include "state.h"
#include "scenes.h"
#include "text_scroll.h"
#include "emoji.h"
#include "pixel_paint.h"

static CRGB s_leds[kNumLeds];

static void led_loop(void*) {
    FastLED.addLeds<WS2812, kDataPin, GRB>(s_leds, kNumLeds);
    FastLED.setCorrection(TypicalLEDStrip);
    FastLED.setMaxPowerInVoltsAndMilliamps(5, 1500);
    FastLED.clear(true);

    EffectState snap;
    uint8_t t = 0;
    const TickType_t period = pdMS_TO_TICKS(16);
    TickType_t last = xTaskGetTickCount();

    while (true) {
        state_snapshot(snap);
        FastLED.setBrightness(snap.brightness);

        switch (snap.mode) {
            case Mode::Scene:
                switch (snap.scene) {
                    case Scene::Rainbow: draw_rainbow_field(s_leds, t); break;
                    case Scene::Comet: draw_comet(s_leds, t); break;
                    case Scene::Ripple: draw_ripple(s_leds, t); break;
                    case Scene::Confetti: draw_confetti(s_leds, t); break;
                    default: draw_scene_auto(s_leds, t); break;
                }
                break;
            case Mode::Text:
                draw_text_scroll(s_leds, snap, t);
                break;
            case Mode::Emoji:
                draw_emoji(s_leds, snap, t);
                break;
            case Mode::Paint:
                draw_pixel_paint(s_leds, snap, t);
                break;
        }

        FastLED.show();
        ++t;
        vTaskDelayUntil(&last, period);
    }
}

void led_task_start() {
    xTaskCreatePinnedToCore(led_loop, "led_task", 8192, nullptr, 5, nullptr, 1);
}
