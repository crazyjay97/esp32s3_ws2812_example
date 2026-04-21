#include "wifi_ap.h"
#include <WiFi.h>

void wifi_ap_start() {
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(IPAddress(192, 168, 4, 1),
                      IPAddress(192, 168, 4, 1),
                      IPAddress(255, 255, 255, 0));
    WiFi.softAP("ws2812-matrix");
    Serial.printf("softAP started ssid=ws2812-matrix ip=%s\n",
                  WiFi.softAPIP().toString().c_str());
}
