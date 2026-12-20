#pragma once
#include <Arduino.h>
#include "pins.h"

namespace Battery {

constexpr float DIVIDER_RATIO = 2.0f;
constexpr float CALIBRATION_FACTOR = 1.00f;
constexpr uint32_t SAMPLE_MS = 2000;
constexpr uint8_t LOW_BAT_PCT = 15;

inline float voltage = 3.70f;
inline uint8_t percent = 50;
inline bool initialized = false;
inline uint32_t lastSampleMs = 0;

inline uint8_t voltageToPercent(float v) {
    struct Point { float v; uint8_t pct; };
    static constexpr Point table[] = {
        {4.20f, 100}, {4.10f, 92}, {4.00f, 82}, {3.90f, 70},
        {3.82f, 55}, {3.75f, 40}, {3.68f, 25}, {3.58f, 12},
        {3.45f, 5}, {3.25f, 0}
    };
    constexpr size_t N = sizeof(table) / sizeof(table[0]);
    if (v >= table[0].v) return 100;
    if (v <= table[N - 1].v) return 0;

    for (size_t i = 0; i < N - 1; i++) {
       if (v <= table[i].v && v >= table[i + 1].v) {
           float frac = (v - table[i + 1].v) / (table[i].v - table[i + 1].v);
           return static_cast<uint8_t>(table[i + 1].pct + frac * (table[i].pct - table[i + 1].pct));
        }
    }
    return 0;
}

inline float readRawVoltage() {
    uint32_t mvSum = 0;
    constexpr int SAMPLES = 8;
    for (int i = 0; i < SAMPLES; i++) {
        mvSum += analogReadMilliVolts(PIN_VBAT_ADC);
    }
    float pinV = (mvSum / static_cast<float>(SAMPLES)) / 1000.0f;
    return pinV * DIVIDER_RATIO * CALIBRATION_FACTOR;
}

inline void begin() {
    analogReadResolution(12);
    analogSetPinAttenuation(PIN_VBAT_ADC, ADC_11db);
    voltage = readRawVoltage();
    percent = voltageToPercent(voltage);
    initialized = true;
    lastSampleMs = millis();
}

inline void update() {
    if ((millis() - lastSampleMs) < SAMPLE_MS) return;
    lastSampleMs = millis();

    float v = readRawVoltage();
    voltage = initialized ? (voltage * 0.85f + v * 0.15f) : v;
    percent = voltageToPercent(voltage);
}

inline bool isLow() {
    return percent <= LOW_BAT_PCT;
}

} 