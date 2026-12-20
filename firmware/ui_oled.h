#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "pins.h"
#include "storage.h"
#include "battery.h"
#include "audio_rx.h"
#include "bt_tx.h"

namespace UiOled {

constexpr int      SCREEN_W           = 128;
constexpr int      SCREEN_H           = 64;
constexpr uint8_t  OLED_ADDR          = 0x3C;
constexpr uint32_t SLEEP_TIMEOUT_MS   = 25000;
constexpr uint32_t REDRAW_INTERVAL_MS = 200;
constexpr uint32_t DEBOUNCE_MS        = 35;
constexpr uint32_t HOLD_START_MS      = 450;
constexpr uint32_t HOLD_REPEAT_MS     = 110;

enum class Screen {
    HOME,
    MENU,
    SCAN_LIST,
    VOL_SET,
    SYNC_SET,
    DELAY_SET,
    SYS_INFO
};

inline Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
inline Screen currentScreen = Screen::HOME;
inline int menuIndex = 0;
inline int scanIndex = 0;
inline uint8_t activeVolCh = 1;
inline BtTx::Transmitter* activeTx = &BtTx::ch1;

inline bool displayAsleep = false;
inline uint32_t lastActivityMs = 0;
inline uint32_t lastRedrawMs = 0;
inline uint16_t scrollTick = 0;

struct Button {
    int pin;
    bool stableState = HIGH;
    bool lastReading = HIGH;
    uint32_t lastEdgeMs = 0;
    uint32_t pressMs = 0;
    uint32_t lastRepMs = 0;

    explicit Button(int buttonPin) : pin(buttonPin) {}

    void begin() const { pinMode(pin, INPUT_PULLUP); }

    // Returns true on clean press, and optionally repeats while held
    bool poll(bool allowRepeat = false) {
        bool reading = digitalRead(pin);
        uint32_t now = millis();

        if (reading != lastReading) {
            lastEdgeMs = now;
            lastReading = reading;
        }

        if ((now - lastEdgeMs) >= DEBOUNCE_MS) {
            if (reading != stableState) {
                stableState = reading;
                if (stableState == LOW) {
                    pressMs = now;
                    lastRepMs = now;
                    return true;
                }
            } else if (allowRepeat && stableState == LOW &&
                       (now - pressMs) >= HOLD_START_MS &&
                       (now - lastRepMs) >= HOLD_REPEAT_MS) {
                lastRepMs = now;
                return true;
            }
        }
        return false;
    }
};

inline Button btnUp{PIN_BTN_UP};
inline Button btnDown{PIN_BTN_DOWN};
inline Button btnSelect{PIN_BTN_SELECT};
inline Button btnBack{PIN_BTN_BACK};

inline const char* MENU_ITEMS[] = {
    "Play / Pause",
    "CH1 Volume",
    "CH2 Volume",
    "Earbud Sync",
    "Video Delay",
    "Pair CH1",
    "Pair CH2",
    "Disconnect CH1",
    "Disconnect CH2",
    "Clear Paired CH1",
    "Clear Paired CH2",
    "Stereo / Mono",
    "System Info"
};
constexpr int MENU_COUNT = sizeof(MENU_ITEMS) / sizeof(MENU_ITEMS[0]);

inline String clipText(const String& s, size_t maxChars) {
    return (s.length() <= maxChars) ? s : s.substring(0, maxChars);
}

inline String scrollText(const String& s, size_t width) {
    if (s.length() <= width) return s;
    String padded = s + "   ";
    size_t offset = (scrollTick / 2) % padded.length();
    String doubled = padded + padded;
    return doubled.substring(offset, offset + width);
}

inline void drawBatteryIcon(int x, int y, uint8_t pct) {
    display.drawRect(x, y, 14, 7, SSD1306_WHITE);
    display.fillRect(x + 14, y + 2, 2, 3, SSD1306_WHITE);
    int fillW = (pct * 10 + 50) / 100;
    if (fillW > 10) fillW = 10;
    if (fillW > 0) display.fillRect(x + 2, y + 2, fillW, 3, SSD1306_WHITE);
}

inline void wakeDisplay() {
    lastActivityMs = millis();
    if (displayAsleep) {
        display.ssd1306_command(SSD1306_DISPLAYON);
        displayAsleep = false;
    }
}

inline void begin() {
    btnUp.begin();
    btnDown.begin();
    btnSelect.begin();
    btnBack.begin();

    Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
    display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
    display.setTextWrap(false);
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(16, 22);
    display.println("BT-SPLITTER V2");
    display.setCursor(22, 36);
    display.println("Dual DAC Ready");
    display.display();
    delay(900);

    lastActivityMs = millis();
}

inline void drawHome() {
    // Top bar: playback state + mode + battery
    display.setCursor(0, 0);
    if (!AudioRx::phoneConnected) {
        display.print("WAIT");
    } else {
        display.print(AudioRx::isPlaying ? "PLAY" : "PAUS");
    }

    display.setCursor(34, 0);
    display.print(AudioRx::monoMode ? "MN" : "ST");

    drawBatteryIcon(82, 0, Battery::percent);
    display.setCursor(101, 0);
    display.print(Battery::percent);
    display.print("%");

    display.drawFastHLine(0, 10, SCREEN_W, SSD1306_WHITE);

    // Track title (auto-scrolls if > 21 chars)
    display.setCursor(0, 13);
    display.print(scrollText(AudioRx::getTrack(), 21));

    display.drawFastHLine(0, 23, SCREEN_W, SSD1306_WHITE);

    // CH1 row
    display.setCursor(0, 27);
    display.print("1:");
    display.print(clipText(BtTx::ch1.connectedName, 13));
    display.setCursor(98, 27);
    if (AudioRx::muteCh1) display.print("MUTE");
    else { display.print(AudioRx::volCh1); display.print("%"); }

    // CH2 row
    display.setCursor(0, 39);
    display.print("2:");
    display.print(clipText(BtTx::ch2.connectedName, 13));
    display.setCursor(98, 39);
    if (AudioRx::muteCh2) display.print("MUTE");
    else { display.print(AudioRx::volCh2); display.print("%"); }

    display.drawFastHLine(0, 51, SCREEN_W, SSD1306_WHITE);

    // Bottom status / low-battery alert
    display.setCursor(0, 55);
    if (Battery::isLow() && ((scrollTick / 3) % 2 == 0)) {
        display.print("!! LOW BATTERY !!");
    } else {
        display.print("SEL:Menu  S:");
        if (AudioRx::syncOffsetMs > 0) display.print("+");
        display.print(AudioRx::syncOffsetMs);
        display.print("ms");
    }
}
inline void drawMenu() {
    display.setCursor(0, 0);
    display.print("-- SETTINGS (");
    display.print(menuIndex + 1);
    display.print("/");
    display.print(MENU_COUNT);
    display.print(") --");

    int startIdx = (menuIndex >= 4) ? (menuIndex - 3) : 0;
    for (int i = 0; i < 4 && (startIdx + i) < MENU_COUNT; i++) {
      int idx = startIdx + i;
      display.setCursor(0, 14 + i * 12);
      display.print(idx == menuIndex ? "> " : "  ");
      display.print(MENU_ITEMS[idx]);
    }
}

inline void drawScanList() {
    display.setCursor(0, 0);
    display.print("PAIR CH");
    display.print(activeTx->channelId);
    display.print(activeTx->scanning ? " (Scan...)" : " (Done)");

    if (activeTx->ScanCount == 0) {
        display.setCursor(0, 22);
        display.print(activeTx->scanning ? "Searching earbuds..." : "No devices found");
        display.setCursor(0, 55);
        display.print("[SEL]Retry [BK]Back");
        return;
    }

    int startIdx = (scanIndex >= 4) ? (scanIndex - 3) : 0;
    for (int i = 0; i < 4 && (startIdx + i) < activeTx->ScanCount; i++) {
        int idx = startIdx + i;
        display.setCursor(0, 14 + i * 12);
        display.print(idx == scanIndex ? "> " : "  ");
        display.print(clipText(activeTx->scanResults[idx].name, 18));
    }
}

inline void drawVolSet() {
    uint8_t vol = (activeVolCh == 1) ? AudioRx::volCh1 : AudioRx::volCh2;
    bool muted = (activeVolCh == 1) ? AudioRx::muteCh1 : AudioRx::muteCh2;

    display.setCursor(0, 0);
    display.print("CH");
    display.print(activeVolCh);
    display.print(" VOLUME");

    display.setTextSize(2);
    display.setCursor(26, 18);
    if (muted) {
        display.print("MUTED");
    } else {
        display.print(vol);
        display.print(" %");
    }

    display.setTextSize(1);
    display.drawRect(8, 40, 112, 8, SSD1306_WHITE);
    if (!muted && vol > 0) {
        int fillW = (vol * 108) / 100;
        display.fillRect(10, 42, fillW, 4, SSD1306_WHITE);
    }

    display.setCursor(0, 55);
    display.print("[UP/DN]+/-5 [SEL]Mute");
}

inline void drawSyncSet() {
    int16_t off = AudioRx::syncOffsetMs;
    display.setCursor(0, 0);
    display.print("EARBUD SYNC OFFSET");

    display.setTextSize(2);
    display.setCursor(16, 18);
    if (off > 0) display.print("+");
    display.print(off);
    display.print(" ms");

    display.setTextSize(1);
    display.setCursor(0, 40);
    if (off > 0)      display.print("Delaying CH2 -> CH1");
    else if (off < 0) display.print("Delaying CH1 -> CH2");
    else              display.print("Both channels aligned");

    display.setCursor(0, 55);
    display.print("[UP/DN]+/-5 [SEL]Zero");
}

inline void drawDelaySet() {
    display.setCursor(0, 0);
    display.print("VIDEO LIP-SYNC DELAY");
    display.setTextSize(2);
    display.setCursor(20, 22);
    display.print(AudioRx::delayReportMs);
    display.print(" ms");
    display.setTextSize(1);
    display.setCursor(0, 55);
    display.print("[UP/DN]+/-25 [BK]Done");
}

inline void drawSysInfo() {
    display.setCursor(0, 0);
    display.print("SYSTEM INFO (V2)");
    display.drawFastHLine(0, 10, SCREEN_W, SSD1306_WHITE);

    display.setCursor(0, 14);
    display.print("Bat: ");
    display.print(Battery::voltage, 2);
    display.print("V (");
    display.print(Battery::percent);
    display.print("%)");

    display.setCursor(0, 26);
    display.print("Rate: ");
    display.print(AudioRx::currentSampleRate);
    display.print(" Hz");

    display.setCursor(0, 38);
    display.print("Mode: ");
    display.print(AudioRx::monoMode ? "Mono" : "Stereo");
    display.print("  Dly:");
    display.print(AudioRx::delayReportMs);

    display.setCursor(0, 50);
    display.print("Heap: ");
    display.print(ESP.getFreeHeap() / 1024);
    display.print(" KB");
}

    inline void render(){
        display.clearDisplay();
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);

        switch(currentScreen){
            case Screen::HOME:      drawHome(); break;
            case Screen::MENU:      drawMenu(); break;
            case Screen::SCAN_LIST: drawScanList(); break;
            case Screen::VOL_SET:   drawVolSet(); break;
            case Screen::SYNC_SET:  drawSyncSet(); break;
            case Screen::DELAY_SET: drawDelaySet(); break;
            case Screen::SYS_INFO:  drawSysInfo(); break;
        }
        display.display();
    }

    inline void handleInput(){
        bool repeatAllowed = (currentScreen == Screen::VOL_SET ||
                              currentScreen == Screen::SYNC_SET ||
                              currentScreen == Screen::DELAY_SET ||
                              currentScreen == Screen::MENU);

        bool up = btnUp.poll(repeatAllowed);
        bool down = btnDown.poll(repeatAllowed);
        bool sel = btnSelect.poll(false);
        bool back = btnBack.poll(false);

        if(!up && !down && !sel && !back) return;

        if(displayAsleep){
            wakeDisplay();
            render();
            return;
        }

        wakeDisplay();

        if(currentScreen == Screen::HOME){
            if(sel){
                menuIndex = 0;
                currentScreen = Screen::MENU;
            } else if (back){
                AudioRx::togglePlayPause();
            } else if (up) {
                AudioRx::nextTrack();
            } else if (down) {
                AudioRx::prevTrack();
            }
        } else if (currentScreen == Screen::MENU){
            if(up) menuIndex = (menuIndex - 1 + MENU_COUNT) % MENU_COUNT;
            if (down) menuIndex = (menuIndex + 1) % MENU_COUNT;
            if (back) currentScreen = Screen::HOME;
            if (sel){
                switch (menuIndex) {
                    case 0: AudioRx::togglePlayPause(); currentScreen = Screen::HOME; break;
                    case 1: activeVolCh = 1; currentScreen = Screen::VOL_SET; break;
                    case 2: activeVolCh = 2; currentScreen = Screen::VOL_SET; break;
                    case 3: currentScreen = Screen::SYNC_SET; break;
                    case 4: currentScreen = Screen::DELAY_SET; break;
                    case 5: activeTx = &BtTx::ch1; scanIndex = 0; activeTx->startScan(); currentScreen = Screen::SCAN_LIST; break;
                    case 6: activeTx = &BtTx::ch2; scanIndex = 0; activeTx->startScan(); currentScreen = Screen::SCAN_LIST; break;
                    case 7: BtTx::ch1.disconnect(); currentScreen = Screen::HOME; break;
                    case 8: BtTx::ch2.disconnect(); currentScreen = Screen::HOME; break;
                    case 9: BtTx::ch1.clearPaired(); currentScreen = Screen::HOME; break;
                    case 10: BtTx::ch2.clearPaired(); currentScreen = Screen::HOME; break;
                    case 11: AudioRx::setMonoMode(!AudioRx::monoMode); currentScreen = Screen::HOME; break;
                    case 12: currentScreen = Screen::SYS_INFO; break;
                }
            }   
        } else if (currentScreen == Screen::SCAN_LIST){
            if(up && activeTx->ScanCount > 0){
                scanIndex = (scanIndex - 1 + activeTx->ScanCount) % activeTx->ScanCount;
            }
            if(down && activeTx->ScanCount > 0){
                scanIndex = (scanIndex + 1) % activeTx->ScanCount;
            }
            if(back){
                activeTx->stopScan();
                currentScreen = Screen::MENU;
            }
            if(sel) {
                if (activeTx->ScanCount > 0) {
                    activeTx->connectDevice(scanIndex);
                    currentScreen = Screen::HOME;
                } else if (!activeTx->scanning) {
                    activeTx->startScan();
                }
            }
        } else if (currentScreen == Screen::VOL_SET) {
            uint8_t cur = (activeVolCh == 1) ? AudioRx::volCh1 : AudioRx::volCh2;
            if (up) {
                uint8_t next = (cur <= 95) ? (cur + 5) : 100;
                if (activeVolCh == 1) AudioRx::setVolumeCh1(next);
                else                  AudioRx::setVolumeCh2(next);
            }
            if (down) {
                uint8_t next = (cur >= 5) ? (cur - 5) : 0;
                if (activeVolCh == 1) AudioRx::setVolumeCh1(next);
                else                  AudioRx::setVolumeCh2(next);
            }
            if (sel) {
                if (activeVolCh == 1) AudioRx::muteCh1 = !AudioRx::muteCh1;
                else                  AudioRx::muteCh2 = !AudioRx::muteCh2;
            }
            if (back) currentScreen = Screen::MENU;
        } else if (currentScreen == Screen::SYNC_SET) {
            if (up)   AudioRx::setSyncOffset(AudioRx::syncOffsetMs + 5);
            if (down) AudioRx::setSyncOffset(AudioRx::syncOffsetMs - 5);
            if (sel)  AudioRx::setSyncOffset(0);
            if (back) currentScreen = Screen::MENU;
        } else if (currentScreen == Screen::DELAY_SET){
            if (up && AudioRx::delayReportMs <= 575){
                AudioRx::applyDelayReport(AudioRx::delayReportMs + 25);
            }
            if (down && AudioRx::delayReportMs >= 25){
                AudioRx::applyDelayReport(AudioRx::delayReportMs - 25);
            }
            if (back || sel){
                currentScreen = Screen::MENU;
            }
        } else if (currentScreen == Screen::SYS_INFO) {
            if (back || sel) currentScreen = Screen::MENU;
        }
    render();
    }

    inline void update(){
        handleInput();


        if (!displayAsleep && (millis() - lastActivityMs) > SLEEP_TIMEOUT_MS){
            display.ssd1306_command(SSD1306_DISPLAYOFF);
            displayAsleep = true;
            return;
        }

        if (!displayAsleep && (millis() - lastRedrawMs) >= REDRAW_INTERVAL_MS){
            lastRedrawMs = millis();
            scrollTick++;
            render();
        }
    }

}