#include "sound.h"
#include <SDL.h>
#include <cstring>
#include <cmath>
#include <algorithm>

extern "C" {
void* nm_opl_create(void);
void nm_opl_destroy(void* chip);
void nm_opl_reset(void* chip);
void nm_opl_write(void* chip, uint8_t reg, uint8_t value);
uint32_t nm_opl_sample_rate(void* chip);
void nm_opl_generate(void* chip, int16_t* out, int count);
}

OplSound::OplSound() {}
OplSound::~OplSound() { shutdown(); }

bool OplSound::init() {
    if (!SDL_WasInit(SDL_INIT_AUDIO)) {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false;
    }
    chip_ = nm_opl_create();
    if (!chip_) return false;
    nm_opl_reset(chip_);
    SDL_AudioSpec want{}, have{};
    want.freq = (int)nm_opl_sample_rate(chip_);
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 1024;
    want.callback = &OplSound::sdlCallback;
    want.userdata = this;
    device_ = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (!device_) return false;
    // Silence all operators, then set a simple 2-op sine voice on channel 0.
    writeReg(0x01, 0x20);
    writeReg(0x20, 0x01); writeReg(0x40, 0x10); writeReg(0x60, 0xf0);
    writeReg(0x80, 0x77); writeReg(0x83, 0x77);
    writeReg(0x23, 0x01); writeReg(0x43, 0x00); writeReg(0x63, 0xf0);
    writeReg(0xA0, 0); writeReg(0xB0, 0);
    SDL_PauseAudioDevice(device_, 0);
    return true;
}

void OplSound::shutdown() {
    if (device_) { SDL_CloseAudioDevice(device_); device_ = 0; }
    if (chip_) { nm_opl_destroy(chip_); chip_ = nullptr; }
}

void OplSound::writeReg(uint8_t reg, uint8_t val) {
    if (!chip_) return;
    nm_opl_write(chip_, reg, val);
}

void OplSound::sdlCallback(void* userdata, uint8_t* stream, int len) {
    static_cast<OplSound*>(userdata)->callback(stream, len);
}

void OplSound::callback(uint8_t* stream, int len) {
    int count = len / 2;
    if (!chip_ || !enabled_) {
        std::memset(stream, 0, len);
        return;
    }
    nm_opl_generate(chip_, reinterpret_cast<int16_t*>(stream), count);
}

void OplSound::setFrequency(int freqHz) {
    if (freqHz < 40) freqHz = 40;
    int block = 5;
    long fnum = (long)freqHz * (1L << (20 - block)) / 49716L;
    while (fnum > 1023 && block < 7) { ++block; fnum = (long)freqHz * (1L << (20 - block)) / 49716L; }
    if (fnum > 1023) fnum = 1023;
    if (fnum < 0) fnum = 0;
    writeReg(0xA0, (uint8_t)(fnum & 0xff));
    writeReg(0xB0, (uint8_t)(0x20 | (block << 2) | ((fnum >> 8) & 3)));
}

void OplSound::playTone(int freqHz, int ms) {
    if (!enabled_ || !chip_) return;
    if (device_) SDL_LockAudioDevice(device_);
    setFrequency(freqHz);
    if (device_) SDL_UnlockAudioDevice(device_);
    SDL_Delay((Uint32)ms);
    if (device_) SDL_LockAudioDevice(device_);
    writeReg(0xB0, 0x00);
    if (device_) SDL_UnlockAudioDevice(device_);
}

void OplSound::playJingle() {
    if (!enabled_) return;
    const int notes[] = {523, 659, 784, 1047};
    for (int n : notes) {
        playTone(n, 110);
        SDL_Delay(20);
    }
}
