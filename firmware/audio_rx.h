#pragma once

#include <Arduino.h>
#include "BluetoothA2DPSink.h"
#include "storage.h"
#include "pins.h"

namespace AudioRx{

constexpr int16_t MAX_SYNC_MS = 200;
constexpr uint32_t MAX_SAMPLE_RATE = 48000;
constexpr uint32_t MAX_DELAY_FRAMES = (MAX_SAMPLE_RATE * MAX_SYNC_MS) / 1000; // 9600 frames (-37.5 KB)
constexpr size_t CHUNK_FRAMES = 256;

inline BluetoothA2DPSink a2dpSink;

inline volatile bool phoneConnected = false;
inline volatile bool isPlaying = false;
inline volatile uint16_t currentSampleRate = 44100;
inline volatile uint16_t delayReportMs = 300;
inline volatile int16_t syncOffsetMs = 0; 
inline volatile uint8_t volCh1 = 100;
inline volatile uint8_t volCh2 = 100; 
inline volatile bool muteCh1 = false;
inline volatile bool muteCh2 = false;
inline volatile bool monoMode = false;

inline portMUX_TYPE metaMux = portMUX_INITIALIZER_UNLOCKED;
inline char trackbuf[64] = "watching...";
inline char artistBuf[64] = "";

inline int16_t* delayRing = nullptr;
inline uint32_t writePos = 0;
inline int16_t outBuf1[CHUNK_FRAMES * 2];
inline int16_t outBuf2[CHUNK_FRAMES * 2];

inline String getTrack() {
    char copy[64];
    portENTER_CRITICAL(&metaMux);
    strncpy(copy, trackbuf, sizeof(copy));
    copy[sizeof(copy) - 1] = '\0';
    portEXIT_CRITICAL(&metaMux);
    return String(copy);
}

inline String getArtist() {
    char copy[64];
    portENTER_CRITICAL(&metaMux);
    strncpy(copy, artistBuf, sizeof(copy));
    copy[sizeof(copy) - 1] = '\0';
    portEXIT_CRITICAL(&metaMux);
    return String(copy);
}

inline void setTrackText(const char* txt) {
    portENTER_CRITICAL(&metaMux);
    strncpy(trackbuf, txt ? txt : "", sizeof(trackbuf) - 1);
    trackbuf[sizeof(trackbuf) - 1] = '\0';
    portEXIT_CRITICAL(&metaMux);
}

inline void setArtistText(const char* txt) {
    portENTER_CRITICAL(&metaMux);
    strncpy(artistBuf, txt ? txt : "", sizeof(artistBuf) - 1);
    artistBuf[sizeof(artistBuf) - 1] = '\0';
    portEXIT_CRITICAL(&metaMux);
}
 
// Quadratic perceptual volume curve -> Q15 gain
inline int32_t calcGainQ15(uint8_t vol, bool muted) {
    if (muted || vol == 0) return 0;
    if (vol >= 100) return 32767;
    return (static_cast<int32_t>(vol) * static_cast<int32_t>(vol) * 32768) / 10000;
}

inline int16_t applyGain(int16_t sample, int32_t gainQ15) {
    int32_t v = (static_cast<int32_t>(sample)* gainQ15) >> 15;
    if (v > 32767) return  32767;
    if (v < -32768) return -32768;
    return static_cast<int16_t>(v);
}

inline void clearBuffers() {
    if (delayRing != nullptr) {
        memset(delayRing, 0, MAX_DELAY_FRAMES* 2* sizeof(int16_t));
    }
    i2s_zero_dma_buffer(I2S_NUM_0);
    i2s_zero_dma_buffer(I2S_NUM_1);
}

inline void setupI2SPort(i2s_port_t port, int bck, int lck, int din) {
    i2s_config_t cfg = {};
    cfg.mode                    = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX);
    cfg.sample_rate             = currentSampleRate;
    cfg.bits_per_sample         = I2S_BITS_PER_SAMPLE_16BIT;
    cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    cfg.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
    cfg.dma_buf_count = 8;
    cfg.dma_buf_len = 256;
    cfg.use_apll = false;
    cfg.tx_desc_auto_clear = true;

    i2s_pin_config_t pins = {};
    pins.mck_io_num = I2S_PIN_NO_CHANGE;
    pins.ws_io_num = lck;
    pins.bck_io_num = bck;
    pins.data_out_num = din;
    pins.data_in_num = I2S_PIN_NO_CHANGE;

    i2s_driver_install(port, &cfg, 0, nullptr);
    i2s_set_pin(port, &pins);
    i2s_zero_dma_buffer(port);
}

inline void onAudioData(const uint8_t* data, uint32_t len) {
    if(data == nullptr || len < 4) return;
    uint16_t sr = a2dpSink.sample_rate();
    if (sr >= 8000 && sr <= MAX_SAMPLE_RATE && sr != currentSampleRate){
        currentSampleRate = sr;
        i2s_set_sample_rates(I2S_NUM_0, sr);
        i2s_set_sample_rates(I2S_NUM_1, sr);
    }


    const int16_t* src = reinterpret_cast<const int16_t*>(data);
    size_t totalFrames = len / 4;
    int32_t g1 = calcGainQ15(volCh1, muteCh1);
    int32_t g2 = calcGainQ15(volCh2, muteCh2);
    int16_t offset = syncOffsetMs;
    bool mono = monoMode;

    uint32_t delayFrames = 0;
    if(delayRing != nullptr && offset != 0){
        uint32_t absMs = static_cast<uint32_t>(offset < 0 ? -offset : offset);
        delayFrames = (absMs * currentSampleRate) / 1000;
        if(delayFrames >= MAX_DELAY_FRAMES) delayFrames = MAX_DELAY_FRAMES - 1;
    }


    size_t processed = 0;
    while(processed < totalFrames){
        size_t n = totalFrames - processed;
        if(n > CHUNK_FRAMES) n = CHUNK_FRAMES;

        for (size_t i = 0; i < n; i++){
            int16_t inL = src[(processed + i) * 2];
            int16_t inR = src[(processed + i) * 2 + 1];

            if (mono){
                int16_t m = static_cast<int16_t>((static_cast<int32_t>(inL) + inR) >> 1);
                inL = m;
                inR = m;
            }

            int16_t delL = inL;
            int16_t delR = inR;

            if(delayRing != nullptr) {
                delayRing[writePos * 2] = inL;
                delayRing[writePos * 2 + 1] = inR;

                uint32_t readPos = (writePos + MAX_DELAY_FRAMES - delayFrames) % MAX_DELAY_FRAMES;
                delL = delayRing[readPos * 2];
                delR = delayRing[readPos * 2 + 1];
                writePos++;
                if(writePos >= MAX_DELAY_FRAMES) writePos = 0;
            }

            int16_t c1L = (offset < 0) ? delL : inL;
            int16_t c1R = (offset < 0) ? delR : inR;
            int16_t c2L = (offset > 0) ? delL : inL;
            int16_t c2R = (offset > 0) ? delR : inR;

            outBuf1[i * 2] = applyGain(c1L, g1);
            outBuf1[i * 2 + 1] = applyGain(c1R, g1);
            outBuf2[i * 2] = applyGain(c2L, g2);
            outBuf2[i * 2 + 1] = applyGain(c2R, g2);
        }

        size_t bytesToWrite = n * 4;
        size_t written = 0;
        i2s_write(I2S_NUM_0, outBuf1, bytesToWrite, &written, pdMS_TO_TICKS(20));
        i2s_write(I2S_NUM_1, outBuf2, bytesToWrite, &written, pdMS_TO_TICKS(20));

        processed += n;
    }
}

inline void applyDelayReport(uint16_t ms, bool persist = true) {
    if(ms > 600) ms = 600;
    delayReportMs = ms;
    if(persist){
        Storage::data.delayReportMs = ms;
        Storage::markDirty();
    }
    #if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
        esp_a2d_sink_send_delay_value(delayReportMs * 10);
    #endif
}

inline void setVolumeCh1(uint8_t v) {
    if(v > 100) v = 100;
    volCh1 = v;
    muteCh1 = false;
    Storage::data.volCh1 = v;
    Storage::markDirty();
}


inline void setVolumeCh2(uint8_t v) {
    if(v > 100) v = 100;
    volCh2 = v;
    muteCh2 = false;
    Storage::data.volCh2 = v;
    Storage::markDirty();
}

inline void setSyncOffset(int16_t ms){
    if(ms < - MAX_SYNC_MS) ms = -MAX_SYNC_MS;
    if(ms > MAX_SYNC_MS) ms = MAX_SYNC_MS;
    syncOffsetMs = ms;
    Storage::data.syncOffsetMs = ms;
    Storage::markDirty();
}

inline void setMonoMode(bool enable){
    monoMode = enable;
    Storage::data.monoMode = enable;
    Storage::markDirty();
}

inline void onConnectionState(esp_a2d_connection_state_t state, void* ptr){
    phoneConnected = (state == ESP_A2D_CONNECTION_STATE_CONNECTED);
    if(phoneConnected){
        applyDelayReport(delayReportMs, false);
        setTrackText("Connected");
        setArtistText("");
        clearBuffers();
    }
}


inline void onAudioState(esp_a2d_audio_state_t state, void* ptr) {
    isPlaying = (state == ESP_A2D_AUDIO_STATE_STARTED);
    if (!isPlaying){
        clearBuffers();
    }
}

inline void onMetadata(uint8_t id, const uint8_t* text) {
    if(text == nullptr) return;
    if(id == 0x01){
        setTrackText(reinterpret_cast<const char*>(text));
    } else if(id == 0x02){
        setArtistText(reinterpret_cast<const char*>(text));
    }
}

inline void begin(const char* deviceName = "BT-Splitter V2"){
    volCh1 = Storage::data.volCh1;
    volCh2 = Storage::data.volCh2;
    syncOffsetMs = Storage::data.syncOffsetMs;
    delayReportMs = Storage::data.delayReportMs;
    monoMode = Storage::data.monoMode;

    delayRing = static_cast<int16_t*>(calloc(MAX_DELAY_FRAMES * 2, sizeof(int16_t)));

    setupI2SPort(I2S_NUM_0, PIN_I2S1_BCK, PIN_I2S1_LCK, PIN_I2S1_DIN);
    setupI2SPort(I2S_NUM_1, PIN_I2S2_BCK, PIN_I2S2_LCK, PIN_I2S2_DIN);

    a2dpSink.set_stream_reader(onAudioData, false);
    a2dpSink.set_on_connection_state_changed(onConnectionState);
    a2dpSink.set_on_audio_state_changed(onAudioState);
    a2dpSink.set_avrc_metadata_callback(onMetadata);
    a2dpSink.start(deviceName);
}

inline void togglePlayPause(){
    if(!phoneConnected) return;
    if(isPlaying) a2dpSink.pause();
    else a2dpSink.play();
}

inline void nextTrack(){
    if(phoneConnected) a2dpSink.next();
}
inline void prevTrack(){
    if(phoneConnected)  a2dpSink.previous();
}
}