#include "font_hzk16.h"
#include <LittleFS.h>

static bool s_ready = false;
// UTF-8 -> GB2312 offset table. For each BMP Unicode codepoint 0..0xFFFF,
// stores 2 bytes: GB2312 hi/lo (0,0 if unmapped).
// Total 128KB; read on demand in small chunks, not loaded into RAM.
static File s_map;
static File s_font;

void hzk16_init() {
    if (!LittleFS.begin(false)) {
        Serial.println("LittleFS mount failed");
        return;
    }
    s_map = LittleFS.open("/gb2312_utf8.bin", "r");
    s_font = LittleFS.open("/hzk16.bin", "r");
    if (!s_map || !s_font) {
        Serial.println("hzk16: font files missing; Chinese text disabled");
        if (s_map) s_map.close();
        if (s_font) s_font.close();
        return;
    }
    s_ready = true;
    Serial.printf("hzk16 ready: map=%u bytes font=%u bytes\n",
                  (unsigned)s_map.size(), (unsigned)s_font.size());
}

bool hzk16_get_glyph(uint32_t codepoint, uint8_t out[32]) {
    if (!s_ready) return false;
    if (codepoint > 0xFFFF) return false;

    uint8_t pair[2];
    if (!s_map.seek(codepoint * 2)) return false;
    if (s_map.read(pair, 2) != 2) return false;
    if (pair[0] == 0 && pair[1] == 0) return false;

    // HZK16 offset: ((section - 0xA1) * 94 + (position - 0xA1)) * 32
    const int section = pair[0] - 0xA1;
    const int position = pair[1] - 0xA1;
    if (section < 0 || section > 93 || position < 0 || position > 93) return false;
    const size_t offset = (size_t)(section * 94 + position) * 32;

    if (!s_font.seek(offset)) return false;
    return s_font.read(out, 32) == 32;
}
