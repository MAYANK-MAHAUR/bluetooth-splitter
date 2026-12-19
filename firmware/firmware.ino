#include <Arduino.h>
#include "pins.h"
#include "audio_rx.h"
#include "bt_tx.h"
#include "ui_oled.h"

void setup() {
  Serial.begin(115200);
  AudioRx::begin("BT-Splitter");
  BtTx::begin();
  UiOled::begin();
  Serial.println("BT-Splitter audio RX and dual TX");
}

void loop() {
    BtTx::update();
    UiOled::update();
}