#include "sound.h"

#include <alsa/asoundlib.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

#include "platform.h"

extern "C"
{
#include "opl_emu.h"
}

namespace
{
// Keep the ALSA buffer small.  Without an explicit buffer size the default
// device can hand back a multi-second buffer; the audio thread then runs far
// ahead of real time and short game tones are never heard when they happen.
constexpr snd_pcm_uframes_t kPeriodFrames = 128;
constexpr snd_pcm_uframes_t kBufferFrames = 512;

struct AlsaAudio
{
  snd_pcm_t* pcm = nullptr;
  std::mutex lock;
  std::thread thread;
  std::atomic<bool> running{false};
  OplSound* owner = nullptr;
};

void audioLoop(AlsaAudio* audio)
{
  std::vector<int16_t> buffer(kPeriodFrames);
  while (audio->running.load())
  {
    {
      std::lock_guard<std::mutex> guard(audio->lock);
      audio->owner->renderAudio((uint8_t*)buffer.data(), (int)(buffer.size() * sizeof(int16_t)));
    }

    size_t remaining = buffer.size();
    const int16_t* p = buffer.data();
    while (remaining > 0 && audio->running.load())
    {
      snd_pcm_sframes_t written = snd_pcm_writei(audio->pcm, p, remaining);
      if (written == -EPIPE)
      {
        snd_pcm_prepare(audio->pcm);
        continue;
      }
      if (written < 0)
      {
        if (snd_pcm_recover(audio->pcm, (int)written, 1) < 0)
          return;
        continue;
      }
      if (written == 0)
        continue;
      p += written;
      remaining -= (size_t)written;
    }
  }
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

  auto* audio = new AlsaAudio();
  audio->owner = this;

  if (snd_pcm_open(&audio->pcm, "default", SND_PCM_STREAM_PLAYBACK, 0) < 0)
  {
    delete audio;
    return false;
  }

  snd_pcm_hw_params_t* params = nullptr;
  if (snd_pcm_hw_params_malloc(&params) < 0)
  {
    snd_pcm_close(audio->pcm);
    delete audio;
    return false;
  }

  bool configured = true;
  unsigned int rate = nm_opl_sample_rate(m_chip);
  snd_pcm_uframes_t period = kPeriodFrames;
  snd_pcm_uframes_t buffer = kBufferFrames;

  configured = configured && snd_pcm_hw_params_any(audio->pcm, params) >= 0;
  configured = configured && snd_pcm_hw_params_set_access(audio->pcm, params, SND_PCM_ACCESS_RW_INTERLEAVED) >= 0;
  configured = configured && snd_pcm_hw_params_set_format(audio->pcm, params, SND_PCM_FORMAT_S16_LE) >= 0;
  configured = configured && snd_pcm_hw_params_set_channels(audio->pcm, params, 1) >= 0;
  configured = configured && snd_pcm_hw_params_set_rate_near(audio->pcm, params, &rate, nullptr) >= 0;
  configured = configured && snd_pcm_hw_params_set_period_size_near(audio->pcm, params, &period, nullptr) >= 0;
  if (snd_pcm_hw_params_set_buffer_size_near(audio->pcm, params, &buffer) < 0)
  {
    // Some devices reject an explicit frame count; ask for a short buffer
    // time instead.  If that also fails, keep the device default.
    unsigned int bufferTime = 20000; // microseconds
    snd_pcm_hw_params_set_buffer_time_near(audio->pcm, params, &bufferTime, nullptr);
  }
  configured = configured && snd_pcm_hw_params(audio->pcm, params) >= 0;

  snd_pcm_hw_params_free(params);

  if (!configured || snd_pcm_prepare(audio->pcm) < 0)
  {
    snd_pcm_close(audio->pcm);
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

  audio->running.store(true);
  audio->thread = std::thread(audioLoop, audio);
  return true;
}

void OplSound::shutdown()
{
  if (m_audioDevice)
  {
    auto* audio = static_cast<AlsaAudio*>(m_audioDevice);
    audio->running.store(false);
    if (audio->pcm)
      snd_pcm_drop(audio->pcm);
    if (audio->thread.joinable())
      audio->thread.join();
    if (audio->pcm)
      snd_pcm_close(audio->pcm);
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
  auto* audio = static_cast<AlsaAudio*>(m_audioDevice);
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
  auto* audio = static_cast<AlsaAudio*>(m_audioDevice);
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
