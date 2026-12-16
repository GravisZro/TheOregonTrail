#pragma once
#include <cstdint>

class OplSound {
public:
    OplSound();
    ~OplSound();
    bool init();
    void shutdown();
    void setEnabled(bool on) { enabled_ = on; }
    bool enabled() const { return enabled_; }
    void playTone(int freqHz, int ms);
    void playJingle();
private:
    void* chip_ = nullptr;
    uint32_t device_ = 0;
    bool enabled_ = true;
    static void sdlCallback(void* userdata, uint8_t* stream, int len);
    void callback(uint8_t* stream, int len);
    void writeReg(uint8_t reg, uint8_t val);
    void setFrequency(int freqHz);
};
