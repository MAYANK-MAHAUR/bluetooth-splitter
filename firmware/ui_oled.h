#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "pins.h" 
#include "audio_rx.h"
#include "bt_tx.h"

namespace UiOled {

constexpr int SCREEN_W = 128;
constexpr int SCREEN_H = 64;
constexpr uint8_t OLED_ADDR = 0x3C;
constexpr uint32_t SLEEP_TIMEOUT_MS = 20000;
constexpr uint32_t REDRAW_INTERVAL_MS = 200;
constexpr uint32_t DEBOUNCE_MS = 50;

enum class Screen { HOME, MENU, SCAN_LIST, DELAY_SET };

inline Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
inline Screen currentScreen = Screen::HOME;
inline int menuIndex = 0;
inline int scanIndex = 0;
inline BtTx::Transmitter* activeTx = &BtTx::ch1;

inline bool displayAsleep = false;
inline uint32_t lastActivityMs = 0;
inline uint32_t lastRedrawMs = 0;

struct Button {
    int pin;
    bool lastState = HIGH;
    uint32_t lastPressMs = 0;

    explicit Button(int buttonPin) : pin(buttonPin) {}

    void begin() const {
        pinMode(pin, INPUT_PULLUP);}
    
    bool pressed() {
      bool reading = digitalRead(pin);
      bool triggered = false;
      if (lastState== HIGH && reading == LOW &&
          (millis() - lastPressMs) > DEBOUNCE_MS) {
        lastPressMs = millis();
        triggered = true;
      }
      lastState = reading;
      return triggered;
    }
};

inline Button btnUp{PIN_BTN_UP};
inline Button btnDown{PIN_BTN_DOWN};
inline Button btnSelect{PIN_BTN_SELECT};
inline Button btnBack{PIN_BTN_BACK};

inline const char* MENU_ITEMS[] ={
    "Play / Pause",
    "Pair CH1",
    "Pair CH2",
    "Disconnect CH1",
    "Disconnect CH2",
    "Video Delay"
};
constexpr int MENU_COUNT = sizeof(MENU_ITEMS) / sizeof(MENU_ITEMS[0]);

inline void wakeDisplay(){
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
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(16, 26);
    display.println("BT-SPLITTER V1");

    lastActivityMs = millis();
}

inline void drawHome(){
    display.setCursor(0,0);
    display.println(AudioRx::phoneConnected
                       ? (AudioRx::isPlaying ? "playing" : "paused")
                       : "waiting");
    display.setCursor(0,12);
    String track = AudioRx::currentTrack;
    if (track.length() > 21) track = track.substring(0,21);
    display.println(track);
    
    display.drawFastHLine(0,24, SCREEN_W, SSD1306_WHITE);

    display.setCursor(0,28);
    display.print("CH1");
    display.print(BtTx::ch1.connected ? BtTx::ch1.connectedName : "Empty");

    display.setCursor(0,40);
    display.print("CH2");
    display.println(BtTx::ch2.connected ? BtTx::ch2.connectedName : "Empty");

    display.setCursor(0,55);
    display.print("[SEL] Menu Dly:");
    display.print(AudioRx::delayReportMs);
    display.print("ms");
}
inline void drawMenu() {
    display.setCursor(0, 0);
    display.println("--SETTINGS--");
    int startIdx = (menuIndex >= 4) ? (menuIndex - 3) : 0;
    for (int i = 0; i < 4 && (startIdx + i) < MENU_COUNT; i++) {
      int idx = startIdx + i;
      display.setCursor(0, 14 + i * 12);
      display.print(idx == menuIndex ? "> " : "  ");
      display.println(MENU_ITEMS[idx]);
    }
}

inline void drawScanList(){
    display.setCursor(0, 0);
    display.print("PAIR CH");
    display.print(activeTx->channelId);
    display.println(activeTx->scanning ? "(Scan...)" : "");


    if(activeTx->ScanCount == 0){
        display.setCursor(0, 20);
        display.print("Searching Nearby");
        display.println("earbuds....");
        display.setCursor(0, 55);
        display.print("[BACK] Cancel");  
        return; 
    }

    int startIdx = (scanIndex >= 4) ? (scanIndex - 3) : 0;
    for(int i = 0; i < 4 && (startIdx + i) < activeTx->ScanCount; i++){
        int idx = startIdx + i;
        display.setCursor(0, 14 + i * 12);
        display.print(idx == scanIndex ? "> " : " ");
        String name = activeTx->scanResults[idx].name;
        if (name.length() > 18) name = name.substring(0,18);
        display.println(name);
    }
}

    inline void drawDelaySet(){
        display.setCursor(0, 0);
        display.println("VIDEO SYNC DELAY");
        display.setTextSize(2);
        display.setCursor(20, 24);
        display.print(AudioRx::delayReportMs);
        display.println(" ms");
        display.setTextSize(1);
        display.setCursor(0, 54);
        display.println("[UP/DN] +/-25 [BK]OK");
    }

    inline void render(){
        display.clearDisplay();
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);

        switch(currentScreen){
            case Screen::HOME:      drawHome(); break;
            case Screen::MENU:      drawMenu(); break;
            case Screen::SCAN_LIST:      drawScanList(); break;
            case Screen::DELAY_SET:      drawDelaySet(); break;     
        }
        display.display();
    }

    inline void handleInput(){
        bool up = btnUp.pressed();
        bool down = btnDown.pressed();
        bool sel = btnSelect.pressed();
        bool back = btnBack.pressed();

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
            }
        } else if (currentScreen == Screen::MENU){
            if(up) menuIndex = (menuIndex - 1 + MENU_COUNT) % MENU_COUNT;
            if (down) menuIndex = (menuIndex + 1) % MENU_COUNT;
            if (back) currentScreen = Screen::HOME;
            if (sel){
                if(menuIndex == 0){
                    AudioRx::togglePlayPause();
                    currentScreen = Screen::HOME;
                } else if (menuIndex == 1){
                    activeTx = &BtTx::ch1;
                    scanIndex = 0;
                    activeTx->startScan();
                    currentScreen = Screen::SCAN_LIST;
                } else if (menuIndex == 2){
                    activeTx = &BtTx::ch2;
                    scanIndex = 0;
                    activeTx->startScan();
                    currentScreen = Screen::SCAN_LIST;
                } else if (menuIndex == 3){
                    BtTx::ch1.disconnect();
                    currentScreen = Screen::HOME;
                } else if (menuIndex == 4){
                    BtTx::ch2.disconnect();
                    currentScreen = Screen::HOME;
                } else if (menuIndex == 5){
                    currentScreen = Screen::DELAY_SET;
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
                activeTx->scanning = false;
                currentScreen = Screen::MENU;
            }
            if(sel && activeTx->ScanCount > 0){
                activeTx->connectDevice(scanIndex);
                currentScreen = Screen::MENU;
            }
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

        if (!displayAsleep && (millis() - lastRedrawMs) > REDRAW_INTERVAL_MS){
            lastRedrawMs = millis();
            render();
        }
    }

}