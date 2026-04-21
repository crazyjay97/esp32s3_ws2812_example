#include <Arduino.h>
#include <FastLED.h>

namespace {

constexpr uint8_t kMatrixWidth = 16;
constexpr uint8_t kMatrixHeight = 16;
constexpr uint16_t kNumLeds = kMatrixWidth * kMatrixHeight;
constexpr uint8_t kDataPin = 40;
constexpr uint8_t kBrightness = 48;
constexpr bool kSerpentineLayout = true;

CRGB leds[kNumLeds];

uint16_t xy_to_index(uint8_t x, uint8_t y) {
    if (x >= kMatrixWidth || y >= kMatrixHeight) {
        return 0;
    }

    const uint16_t row_start = static_cast<uint16_t>(y) * kMatrixWidth;
    if (!kSerpentineLayout || (y % 2 == 0)) {
        return row_start + x;
    }
    return row_start + (kMatrixWidth - 1 - x);
}

void draw_rainbow_field(uint8_t t) {
    for (uint8_t y = 0; y < kMatrixHeight; ++y) {
        for (uint8_t x = 0; x < kMatrixWidth; ++x) {
            const uint8_t hue = t + x * 9 + y * 5;
            const uint8_t value = 96 + sin8(t * 2 + x * 18 + y * 11) / 2;
            leds[xy_to_index(x, y)] = CHSV(hue, 220, value);
        }
    }
}

void draw_comet(uint8_t t) {
    fadeToBlackBy(leds, kNumLeds, 42);

    const uint8_t x = beatsin8(17, 0, kMatrixWidth - 1);
    const uint8_t y = beatsin8(23, 0, kMatrixHeight - 1, 0, 80);
    leds[xy_to_index(x, y)] += CHSV(t * 3, 255, 255);

    const uint8_t x2 = beatsin8(11, 0, kMatrixWidth - 1, 0, 120);
    const uint8_t y2 = beatsin8(19, 0, kMatrixHeight - 1, 0, 32);
    leds[xy_to_index(x2, y2)] += CHSV(t * 3 + 96, 255, 220);
}

uint8_t distance8(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) {
    const uint8_t dx = x0 > x1 ? x0 - x1 : x1 - x0;
    const uint8_t dy = y0 > y1 ? y0 - y1 : y1 - y0;
    return dx + dy;
}

void draw_ripple(uint8_t t) {
    const uint8_t cx = beatsin8(9, 2, kMatrixWidth - 3);
    const uint8_t cy = beatsin8(7, 2, kMatrixHeight - 3, 0, 64);

    for (uint8_t y = 0; y < kMatrixHeight; ++y) {
        for (uint8_t x = 0; x < kMatrixWidth; ++x) {
            const uint8_t d = distance8(x, y, cx, cy);
            const uint8_t wave = sin8(t * 5 - d * 28);
            leds[xy_to_index(x, y)] = CHSV(140 + d * 9 + t, 230, qsub8(wave, 80));
        }
    }
}

void draw_confetti(uint8_t t) {
    fadeToBlackBy(leds, kNumLeds, 18);
    for (uint8_t i = 0; i < 5; ++i) {
        const uint8_t x = random8(kMatrixWidth);
        const uint8_t y = random8(kMatrixHeight);
        leds[xy_to_index(x, y)] += CHSV(t + random8(96), 200, 180);
    }
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println();
    Serial.println("ws2812 matrix boot");
    Serial.printf("pin=%u leds=%u matrix=%ux%u serpentine=%s\n",
                  kDataPin,
                  kNumLeds,
                  kMatrixWidth,
                  kMatrixHeight,
                  kSerpentineLayout ? "true" : "false");

    FastLED.addLeds<WS2812, kDataPin, GRB>(leds, kNumLeds);
    FastLED.setBrightness(kBrightness);
    FastLED.setCorrection(TypicalLEDStrip);
    FastLED.setMaxPowerInVoltsAndMilliamps(5, 1200);
    FastLED.clear(true);
    Serial.println("FastLED init done");
}

void loop() {
    static uint8_t t = 0;
    const uint8_t scene = (millis() / 7000) % 4;

    switch (scene) {
        case 0:
            draw_rainbow_field(t);
            break;
        case 1:
            draw_comet(t);
            break;
        case 2:
            draw_ripple(t);
            break;
        default:
            draw_confetti(t);
            break;
    }

    FastLED.show();
    t++;
    delay(24);
}
