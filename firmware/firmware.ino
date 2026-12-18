#include <Arduino.h>
#include "pins.h"
#include"audio_rx.h"

void setup() {
  Serial.begin(115200);
  AudioRx::begin("BT-Splitter");
  Serial.println("A2DP receiver started");
}

void loop() {
}