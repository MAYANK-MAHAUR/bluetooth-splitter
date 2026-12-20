#pragma once

#include <Arduino.h>
#include <Preferences.h>

namespace Storage {

struct Settings {
    uint8_t volCh1          = 100; 
    uint8_t volCh2          = 100; 
    int16_t syncOffsetMs    = 0;   
    uint16_t delayReportMs  = 300; // 0..600 ms A2DP video lip-sync report
    bool     monoMode       = false; // false = stereo, true = Mono downmix
    String   ch1Name        = "empty";
    String   ch2Name        = "empty";
};

inline Preferences prefs;
inline Settings data;
inline bool dirty = false;
inline uint32_t lastDirtyMs = 0;
constexpr uint32_t SAVE_DELAY_MS = 2000; // batc rapid button presses to protect flash

inline void begin() {
    prefs.begin("btsplitter", false);
    data.volCh1        = prefs.getUChar("vol1", 100);
    data.volCh2        = prefs.getUChar("vol2", 100);
    data.syncOffsetMs  = prefs.getShort("sync",0);
    data.delayReportMs = prefs.getUShort("delay", 300);
    data.monoMode      = prefs.getBool("mono", false);
    data.ch1Name       = prefs.getString("ch1", "empty");
    data.ch2Name       = prefs.getString("ch2","empty");

    if (data.volCh1 > 100) data.volCh1 = 100;
    if (data.volCh2 > 100) data.volCh2 = 100;
    if (data.syncOffsetMs < -200 || data.syncOffsetMs > 200) data.syncOffsetMs = 0;
    if (data.delayReportMs > 600) data.delayReportMs = 300;
}

inline void markDirty() {
    dirty = true;
    lastDirtyMs = millis();
}

inline void saveNow() {
    prefs.putUChar("vol1", data.volCh1);
    prefs.putUChar("vol2", data.volCh2);
    prefs.putShort("sync", data.syncOffsetMs);
    prefs.putUShort("delay", data.delayReportMs);
    prefs.putBool("mono", data.monoMode);
    prefs.putString("ch1", data.ch1Name);
    prefs.putString("ch2", data.ch2Name);
    dirty = false;
}

inline void update() {
    if (dirty && (millis() - lastDirtyMs) >= SAVE_DELAY_MS) {
        saveNow();
    }
}
} // namespace Storage
