#include <Arduino.h>
#include "pins.h"
#include "audio_rx.h"
#include "bt_tx.h"

void setup() {
  Serial.begin(115200);
  AudioRx::begin("BT-Splitter");
  BtTx::begin();
  Serial.println("BT-splitter audio rx and dual tx");
}

void loop() {
    BtTx::update();
}