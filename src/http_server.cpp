#include "http_server.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <string.h>
#include "state.h"
#include "emoji.h"
#include "emoji_data.h"

static WebServer s_server(80);

static const char* mode_to_str(Mode m) {
    switch (m) {
        case Mode::Scene: return "scene";
        case Mode::Text:  return "text";
        case Mode::Emoji: return "emoji";
        case Mode::Paint: return "paint";
    }
    return "scene";
}

static Mode parse_mode(const char* s) {
    if (!s) return Mode::Scene;
    if (!strcmp(s, "text"))  return Mode::Text;
    if (!strcmp(s, "emoji")) return Mode::Emoji;
    if (!strcmp(s, "paint")) return Mode::Paint;
    return Mode::Scene;
}

static const char* scene_to_str(Scene s) {
    switch (s) {
        case Scene::Rainbow:  return "rainbow";
        case Scene::Comet:    return "comet";
        case Scene::Ripple:   return "ripple";
        case Scene::Confetti: return "confetti";
        case Scene::Auto:     return "auto";
    }
    return "auto";
}

static Scene parse_scene(const char* s) {
    if (!s) return Scene::Auto;
    if (!strcmp(s, "rainbow"))  return Scene::Rainbow;
    if (!strcmp(s, "comet"))    return Scene::Comet;
    if (!strcmp(s, "ripple"))   return Scene::Ripple;
    if (!strcmp(s, "confetti")) return Scene::Confetti;
    return Scene::Auto;
}

static const char* paint_style_to_str(PaintStyle p) {
    switch (p) {
        case PaintStyle::Solid:     return "solid";
        case PaintStyle::Breathing: return "breathing";
        case PaintStyle::Rainbow:   return "rainbow";
        case PaintStyle::Twinkle:   return "twinkle";
    }
    return "solid";
}

static PaintStyle parse_paint_style(const char* s) {
    if (!s) return PaintStyle::Solid;
    if (!strcmp(s, "breathing")) return PaintStyle::Breathing;
    if (!strcmp(s, "rainbow"))   return PaintStyle::Rainbow;
    if (!strcmp(s, "twinkle"))   return PaintStyle::Twinkle;
    return PaintStyle::Solid;
}

static uint32_t parse_color(const char* s) {
    if (!s) return 0;
    if (*s == '#') ++s;
    uint32_t v = 0;
    for (int i = 0; i < 6 && s[i]; ++i) {
        char c = s[i];
        uint8_t n = 0;
        if (c >= '0' && c <= '9') n = c - '0';
        else if (c >= 'a' && c <= 'f') n = 10 + c - 'a';
        else if (c >= 'A' && c <= 'F') n = 10 + c - 'A';
        v = (v << 4) | n;
    }
    return v & 0xFFFFFF;
}

static String color_to_hex(uint32_t c) {
    char buf[8];
    snprintf(buf, sizeof(buf), "#%06X", (unsigned)(c & 0xFFFFFF));
    return String(buf);
}

static uint8_t clamp_u8(int v, int lo, int hi) {
    if (v < lo) v = lo;
    if (v > hi) v = hi;
    return (uint8_t)v;
}

static void write_state_json(JsonObject root) {
    EffectState s;
    state_snapshot(s);
    root["mode"] = mode_to_str(s.mode);
    root["brightness"] = s.brightness;
    root["scene"] = scene_to_str(s.scene);
    root["text"] = s.text;
    root["text_color"] = color_to_hex(s.text_color);
    root["text_bg"] = color_to_hex(s.text_bg);
    root["text_speed"] = s.text_speed;
    root["emoji_id"] = s.emoji_id;
    root["emoji_speed"] = s.emoji_speed;
    root["paint_style"] = paint_style_to_str(s.paint_style);
    root["paint_speed"] = s.paint_speed;
    JsonArray pixels = root["pixels"].to<JsonArray>();
    for (uint16_t i = 0; i < kNumLeds; ++i) {
        pixels.add(color_to_hex(s.pixels[i]));
    }
}

static void send_json(JsonDocument& doc) {
    String out;
    serializeJson(doc, out);
    s_server.send(200, "application/json", out);
}

static bool read_json(JsonDocument& doc) {
    if (!s_server.hasArg("plain")) {
        s_server.send(400, "text/plain", "missing json body");
        return false;
    }
    DeserializationError err = deserializeJson(doc, s_server.arg("plain"));
    if (err) {
        s_server.send(400, "text/plain", "invalid json");
        return false;
    }
    return true;
}

static void handle_get_state() {
    JsonDocument doc;
    write_state_json(doc.to<JsonObject>());
    send_json(doc);
}

static void handle_get_emojis() {
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (size_t i = 0; i < kEmojiCount; ++i) {
        JsonObject o = arr.add<JsonObject>();
        o["id"] = (int)i;
        o["name"] = emoji_name(i);
        JsonArray p = o["preview"].to<JsonArray>();
        const uint32_t* px = emoji_preview(i);
        for (int j = 0; j < 256; ++j) {
            p.add(color_to_hex(px[j]));
        }
    }
    send_json(doc);
}

static void handle_post_mode() {
    JsonDocument doc;
    if (!read_json(doc)) return;
    JsonObject o = doc.as<JsonObject>();
    state_lock();
    if (o["mode"].is<const char*>()) {
        g_state.mode = parse_mode(o["mode"]);
    }
    if (o["brightness"].is<int>()) {
        g_state.brightness = clamp_u8(o["brightness"].as<int>(), 0, 255);
    }
    state_unlock();
    state_save();
    s_server.send(204);
}

static void handle_post_scene() {
    JsonDocument doc;
    if (!read_json(doc)) return;
    JsonObject o = doc.as<JsonObject>();
    state_lock();
    g_state.mode = Mode::Scene;
    if (o["scene"].is<const char*>()) {
        g_state.scene = parse_scene(o["scene"]);
    }
    state_unlock();
    state_save();
    s_server.send(204);
}

static void handle_post_text() {
    JsonDocument doc;
    if (!read_json(doc)) return;
    JsonObject o = doc.as<JsonObject>();
    state_lock();
    g_state.mode = Mode::Text;
    if (o["text"].is<const char*>()) {
        const char* t = o["text"];
        strncpy(g_state.text, t, kTextMaxLen - 1);
        g_state.text[kTextMaxLen - 1] = 0;
    }
    if (o["color"].is<const char*>()) g_state.text_color = parse_color(o["color"]);
    if (o["bg"].is<const char*>())    g_state.text_bg    = parse_color(o["bg"]);
    if (o["speed"].is<int>())         g_state.text_speed = clamp_u8(o["speed"].as<int>(), 1, 10);
    state_unlock();
    state_save();
    s_server.send(204);
}

static void handle_post_emoji() {
    JsonDocument doc;
    if (!read_json(doc)) return;
    JsonObject o = doc.as<JsonObject>();
    state_lock();
    g_state.mode = Mode::Emoji;
    if (o["id"].is<int>())    g_state.emoji_id    = clamp_u8(o["id"].as<int>(), 0, 15);
    if (o["speed"].is<int>()) g_state.emoji_speed = clamp_u8(o["speed"].as<int>(), 1, 10);
    state_unlock();
    state_save();
    s_server.send(204);
}

static void handle_post_paint() {
    JsonDocument doc;
    if (!read_json(doc)) return;
    JsonObject o = doc.as<JsonObject>();
    state_lock();
    g_state.mode = Mode::Paint;
    if (o["style"].is<const char*>()) g_state.paint_style = parse_paint_style(o["style"]);
    if (o["speed"].is<int>())         g_state.paint_speed = clamp_u8(o["speed"].as<int>(), 1, 10);
    if (o["pixels"].is<JsonArray>()) {
        JsonArray arr = o["pixels"].as<JsonArray>();
        uint16_t i = 0;
        for (JsonVariant v : arr) {
            if (i >= kNumLeds) break;
            g_state.pixels[i++] = parse_color(v.as<const char*>());
        }
    }
    state_unlock();
    state_save();
    s_server.send(204);
}

static const char* content_type_for(const String& path) {
    if (path.endsWith(".html")) return "text/html";
    if (path.endsWith(".css"))  return "text/css";
    if (path.endsWith(".js"))   return "application/javascript";
    if (path.endsWith(".json")) return "application/json";
    if (path.endsWith(".png"))  return "image/png";
    if (path.endsWith(".ico"))  return "image/x-icon";
    if (path.endsWith(".bin"))  return "application/octet-stream";
    return "text/plain";
}

static bool serve_file(String path) {
    if (path.endsWith("/")) path += "index.html";
    if (!LittleFS.exists(path)) return false;
    File f = LittleFS.open(path, "r");
    if (!f) return false;
    s_server.streamFile(f, content_type_for(path));
    f.close();
    return true;
}

static void handle_fallback_page() {
    s_server.send(
        200,
        "text/html; charset=utf-8",
        "<!doctype html><meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<title>WS2812 Matrix</title>"
        "<body style='font-family:sans-serif;padding:24px;line-height:1.5'>"
        "<h1>WS2812 Matrix</h1>"
        "<p>HTTP server is running, but LittleFS web files were not found.</p>"
        "<p>Run <code>pio run -t uploadfs</code>, then refresh this page.</p>"
        "</body>"
    );
}

void http_server_start() {
    s_server.on("/api/state", HTTP_GET, handle_get_state);
    s_server.on("/api/emojis", HTTP_GET, handle_get_emojis);
    s_server.on("/api/mode", HTTP_POST, handle_post_mode);
    s_server.on("/api/scene", HTTP_POST, handle_post_scene);
    s_server.on("/api/text", HTTP_POST, handle_post_text);
    s_server.on("/api/emoji", HTTP_POST, handle_post_emoji);
    s_server.on("/api/paint", HTTP_POST, handle_post_paint);

    s_server.onNotFound([]() {
        if (serve_file(s_server.uri())) return;
        if (s_server.uri() == "/" || s_server.uri() == "/index.html") {
            handle_fallback_page();
            return;
        }
        s_server.send(404, "text/plain", "not found");
    });

    s_server.begin();
    Serial.println("HTTP server started on :80");
}

void http_server_loop() {
    s_server.handleClient();
}
