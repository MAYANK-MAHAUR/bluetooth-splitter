#pragma once

#include <Arduino.h>
#include "BluetoothA2DPSink.h"
#include "pins.h"

namespace AudioRx{

inline BluetoothA2DPSink a2dpSink;
inline bool phoneConnected = false;
inline bool isPlaying = false;
inline uint16_t delayReportMs = 300;
inline String currentTrack = "Waiting...";

inline void applyDelayReport(uint16_t ms){
    delayReportMs = ms;
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
    esp_a2d_sink_send_delay_value(delayReportMs * 10);
#endif
}

inline void onConnectionState(esp_a2d_connection_state_t state, void* ptr){
    phoneConnected = (state == ESP_A2D_CONNECTION_STATE_CONNECTED);
    if(phoneConnected){
        applyDelayReport(delayReportMs);
    } else{
        isPlaying = false;
        currentTrack = "Disconnected";
    }
}

inline void onAudioState(esp_a2d_audio_state_t state, void* ptr){
    isPlaying = (state == ESP_A2D_AUDIO_STATE_STARTED);
}

inline void onMetadata(uint8_t id, const uint8_t* text){
    if(id == 0x01 && text != nullptr){
        currentTrack = String(reinterpret_cast<const char*>(text));
    }
}

inline void begin(const char* deviceName = "BT-Splitter"){
    i2s_pin_config_t pinConfig = {};
    pinConfig.mck_io_num = I2S_PIN_NO_CHANGE;
    pinConfig.bck_io_num = PIN_I2S_BCK;
    pinConfig.ws_io_num = PIN_I2S_LCK;
    pinConfig.data_out_num = PIN_I2S_DIN;
    pinConfig.data_in_num = I2S_PIN_NO_CHANGE;

    a2dpSink.set_pin_config(pinConfig);
    a2dpSink.set_on_connection_state_changed(onConnectionState);
    a2dpSink.set_on_audio_state_changed(onAudioState);
    a2dpSink.set_avrc_metadata_callback(onMetadata);
    a2dpSink.start(deviceName);
}

inline void togglePlayPause(){
    if(isPlaying){
        a2dpSink.pause();
    } else{
        a2dpSink.play();
    }
}
}