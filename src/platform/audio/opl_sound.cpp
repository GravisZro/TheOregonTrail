#include "sound.h"

#include <cstring>
#include <mutex>

#include "miniaudio_core.h"
#include "platform.h"

extern "C"
{
#include "opl_emu.h"
}

namespace
{
struct MiniAudio
{
  ma_context context {};
  ma_device device {};
  std::mutex lock;
  bool contextInitialized = false;
  bool deviceInitialized = false;
  OplSound* owner = nullptr;
};

void dataCallback(ma_device* device, void* output, const void* input, ma_uint32 frameCount)
{
  (void)input;
  auto* audio = static_cast<MiniAudio*>(device->pUserData);
  if (!audio || !audio->owner)
    return;

  std::lock_guard<std::mutex> guard(audio->lock);
  audio->owner->renderAudio(static_cast<uint8_t*>(output),
                            static_cast<int>(frameCount * sizeof(int16_t)));
}

void destroyAudio(MiniAudio* audio)
{
  if (!audio)
    return;
  if (audio->deviceInitialized)
    ma_device_uninit(&audio->device);
  if (audio->contextInitialized)
    ma_context_uninit(&audio->context);
  delete audio;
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
  }

  auto* audio = new MiniAudio();
  audio->owner = this;

  // The selected backend translation unit compiles miniaudio with exactly one
  // backend enabled, so the default context initialization picks that backend.
  ma_context_config contextConfig = ma_context_config_init();
  if (ma_context_init(nullptr, 0, &contextConfig, &audio->context) != MA_SUCCESS)
  {
    delete audio;
    return false;
  }
  audio->contextInitialized = true;

  ma_device_config config = ma_device_config_init(ma_device_type_playback);
  config.playback.format = ma_format_s16;
  config.playback.channels = 1;
  config.sampleRate = 0; // use the backend's native rate
  config.periodSizeInMilliseconds = 5;
  config.periods = 4;
  config.performanceProfile = ma_performance_profile_low_latency;
  config.dataCallback = dataCallback;
  config.pUserData = audio;

  if (ma_device_init(&audio->context, &config, &audio->device) != MA_SUCCESS)
  {
    destroyAudio(audio);
    return false;
  }
  audio->deviceInitialized = true;

  // Generate OPL samples directly at the rate the backend actually uses.
  uint32_t rate = audio->device.sampleRate;
  if (rate == 0)
    rate = nm_opl_sample_rate(m_chip);
  nm_opl_reset_at_rate(m_chip, rate);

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

  if (ma_device_start(&audio->device) != MA_SUCCESS)
  {
    destroyAudio(audio);
    return false;
  }

  m_audioDevice = audio;
  return true;
}

void OplSound::shutdown()
{
  if (m_audioDevice)
  {
    auto* audio = static_cast<MiniAudio*>(m_audioDevice);
    destroyAudio(audio);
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
  auto* audio = static_cast<MiniAudio*>(m_audioDevice);
  if (audio)
    audio->lock.lock();
  setFrequency(freqHz);
  if (audio)
    audio->lock.unlock();
}

void OplSound::noteOff()
{
  if (!m_chip)
    return;
  auto* audio = static_cast<MiniAudio*>(m_audioDevice);
  if (audio)
    audio->lock.lock();
  writeReg(0xB0, 0x00);
  if (audio)
    audio->lock.unlock();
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
