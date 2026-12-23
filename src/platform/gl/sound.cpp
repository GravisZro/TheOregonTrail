#include "sound.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "miniaudio.h"
#include "platform.h"

extern "C"
{
#include "opl_emu.h"
}

namespace
{
struct GlAudio
{
  ma_device device;
  ma_mutex lock;
  OplSound* owner = nullptr;
};

void maDataCallback(ma_device* device, void* output, const void*, ma_uint32 frameCount)
{
  auto* audio = static_cast<GlAudio*>(device->pUserData);
  if (!audio || !audio->owner)
    return;
  ma_mutex_lock(&audio->lock);
  audio->owner->renderAudio((uint8_t*)output, (int)(frameCount * sizeof(int16_t)));
  ma_mutex_unlock(&audio->lock);
}
} // namespace

OplSound::OplSound()
{
}

OplSound::~OplSound()
{
  shutdown();
}

bool OplSound::init()
{
  if (!m_chip)
  {
    m_chip = nm_opl_create();
    if (!m_chip)
      return false;
    nm_opl_reset(m_chip);
  }

  auto* audio = new GlAudio();
  audio->owner = this;
  if (ma_mutex_init(&audio->lock) != MA_SUCCESS)
  {
    delete audio;
    return false;
  }

  ma_device_config config = ma_device_config_init(ma_device_type_playback);
  config.playback.format = ma_format_s16;
  config.playback.channels = 1;
  config.sampleRate = nm_opl_sample_rate(m_chip);
  config.dataCallback = maDataCallback;
  config.pUserData = audio;

  if (ma_device_init(nullptr, &config, &audio->device) != MA_SUCCESS)
  {
    ma_mutex_uninit(&audio->lock);
    delete audio;
    return false;
  }

  if (ma_device_start(&audio->device) != MA_SUCCESS)
  {
    ma_device_uninit(&audio->device);
    ma_mutex_uninit(&audio->lock);
    delete audio;
    return false;
  }

  m_audioDevice = audio;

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
  return true;
}

void OplSound::shutdown()
{
  if (m_audioDevice)
  {
    auto* audio = static_cast<GlAudio*>(m_audioDevice);
    ma_device_uninit(&audio->device);
    ma_mutex_uninit(&audio->lock);
    delete audio;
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
  auto* audio = static_cast<GlAudio*>(m_audioDevice);
  if (audio)
    ma_mutex_lock(&audio->lock);
  setFrequency(freqHz);
  if (audio)
    ma_mutex_unlock(&audio->lock);
}

void OplSound::noteOff()
{
  if (!m_chip)
    return;
  auto* audio = static_cast<GlAudio*>(m_audioDevice);
  if (audio)
    ma_mutex_lock(&audio->lock);
  writeReg(0xB0, 0x00);
  if (audio)
    ma_mutex_unlock(&audio->lock);
}

void OplSound::playTone(int freqHz, int ms)
{
  if (!m_enabled || !m_chip)
    return;
  noteOn(freqHz);
  platform::delay(ms);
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
    platform::delay(20);
  }
}
