#include <Arduino.h>
#include "pins.h"
#include "audio_rx.h"
#include "bt_tx.h"
#include "ui_oled.h"
#include "storage.h"
#include "battery.h"

void setup() {
  Serial.begin(115200);
  Storage::begin();
  Battery::begin();
  AudioRx::begin("BT-Splitter");
  BtTx::begin();
  UiOled::begin();
  Serial.println("BT-Splitter audio RX and dual TX");
}

void loop() {
    BtTx::update();
    UiOled::update();
    Battery::update();
    Storage::update();
}