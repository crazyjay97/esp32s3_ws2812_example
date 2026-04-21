#include <Arduino.h>
#include <LittleFS.h>
#include "state.h"
#include "wifi_ap.h"
#include "http_server.h"
#include "led_task.h"
#include "emoji.h"
#include "fonts/font_hzk16.h"

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println();
    Serial.println("ws2812 matrix boot");

    if (!LittleFS.begin(false)) {
        Serial.println("LittleFS mount failed; run: pio run -t uploadfs");
    }

    state_init();
    state_load();

    hzk16_init();
    emoji_init();

    wifi_ap_start();
    http_server_start();
    led_task_start();

    Serial.println("boot done");
}

void loop() {
    http_server_loop();
    delay(2);
}
