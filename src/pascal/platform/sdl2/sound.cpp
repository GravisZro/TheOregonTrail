#include "sound.h"
#include <SDL.h>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <algorithm>

extern "C"
{
#include "opl_emu.h"
}

OplSound::OplSound()
{
}
OplSound::~OplSound()
{
  shutdown();
}

bool OplSound::init()
{
  if (!SDL_WasInit(SDL_INIT_AUDIO))
  {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
      return false;
  }
  m_chip = nm_opl_create();
  if (!m_chip)
    return false;
  nm_opl_reset(m_chip);
  SDL_AudioSpec want {}, have {};
  want.freq = (int)nm_opl_sample_rate(m_chip);
  want.format = AUDIO_S16SYS;
  want.channels = 1;
  want.samples = 1024;
  want.callback = &OplSound::audioCallback;
  want.userdata = this;
  m_audioDevice = (void*)(uintptr_t)SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
  if (!m_audioDevice)
    return false;
  // Silence all operators, then set a simple 2-op sine voice on channel 0.
  writeReg(0x01, 0x20);
  writeReg(0x20, 0x01);
  writeReg(0x40, 0x10);
  writeReg(0x60, 0xf0);
  writeReg(0x80, 0x77);
  writeReg(0x83, 0x77);
  writeReg(0x23, 0x01);
  writeReg(0x43, 0x00);
  writeReg(0x63, 0xf0);
  writeReg(0xA0, 0);
  writeReg(0xB0, 0);
  SDL_PauseAudioDevice((SDL_AudioDeviceID)(uintptr_t)m_audioDevice, 0);
  return true;
}

void OplSound::shutdown()
{
  if (m_audioDevice)
  {
    SDL_CloseAudioDevice((SDL_AudioDeviceID)(uintptr_t)m_audioDevice);
    m_audioDevice = nullptr;
  }
  if (m_chip)
  {
    nm_opl_destroy(m_chip);
    m_chip = nullptr;
  }
}

void OplSound::writeReg(uint8_t reg, uint8_t val)
{
  if (!m_chip)
    return;
  nm_opl_write(m_chip, reg, val);
}

void OplSound::audioCallback(void* userdata, uint8_t* stream, int len)
{
  static_cast<OplSound*>(userdata)->renderAudio(stream, len);
}

void OplSound::renderAudio(uint8_t* stream, int len)
{
  int count = len / 2;
  if (!m_chip || !m_enabled)
  {
    std::memset(stream, 0, len);
    return;
  }
  nm_opl_generate(m_chip, reinterpret_cast<int16_t*>(stream), count);
}

void OplSound::setFrequency(int freqHz)
{
  if (freqHz < 40)
    freqHz = 40;
  int block = 5;
  long fnum = (long)freqHz * (1L << (20 - block)) / 49716L;
  while (fnum > 1023 && block < 7)
  {
    ++block;
    fnum = (long)freqHz * (1L << (20 - block)) / 49716L;
  }
  if (fnum > 1023)
    fnum = 1023;
  if (fnum < 0)
    fnum = 0;
  writeReg(0xA0, (uint8_t)(fnum & 0xff));
  writeReg(0xB0, (uint8_t)(0x20 | (block << 2) | ((fnum >> 8) & 3)));
}

void OplSound::noteOn(int freqHz)
{
  if (!m_enabled || !m_chip)
    return;
  if (m_audioDevice)
    SDL_LockAudioDevice((SDL_AudioDeviceID)(uintptr_t)m_audioDevice);
  setFrequency(freqHz);
  if (m_audioDevice)
    SDL_UnlockAudioDevice((SDL_AudioDeviceID)(uintptr_t)m_audioDevice);
}

void OplSound::noteOff()
{
  if (!m_chip)
    return;
  if (m_audioDevice)
    SDL_LockAudioDevice((SDL_AudioDeviceID)(uintptr_t)m_audioDevice);
  writeReg(0xB0, 0x00);
  if (m_audioDevice)
    SDL_UnlockAudioDevice((SDL_AudioDeviceID)(uintptr_t)m_audioDevice);
}

void OplSound::playTone(int freqHz, int ms)
{
  if (!m_enabled || !m_chip)
    return;
  noteOn(freqHz);
  SDL_Delay((Uint32)ms);
  noteOff();
}

void OplSound::playJingle()
{
  if (!m_enabled)
    return;
  const int notes[] = { 523, 659, 784, 1047 };
  for (int n : notes)
  {
    playTone(n, 110);
    SDL_Delay(20);
  }
}
