#include "sound.h"

#include <alsa/asoundlib.h>

#include <atomic>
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
// Period/buffer and software-parameter setup follows miniaudio's ALSA
// backend: a 5 ms period, four periods of buffering, avail_min at one period
// and a start threshold of two periods.  The old code left the start
// threshold at ALSA's default, which could start playback on an empty buffer
// and produce periodic crackle.
struct AlsaAudio
{
  snd_pcm_t* pcm = nullptr;
  snd_pcm_uframes_t periodFrames = 256;
  std::mutex lock;
  std::thread thread;
  std::atomic<bool> running{false};
  OplSound* owner = nullptr;
};

void audioLoop(AlsaAudio* audio)
{
  std::vector<int16_t> buffer(audio->periodFrames);
  while (audio->running.load())
  {
    {
      std::lock_guard<std::mutex> guard(audio->lock);
      audio->owner->renderAudio((uint8_t*)buffer.data(),
                                (int)(buffer.size() * sizeof(int16_t)));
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
  unsigned int rate = 48000;
  snd_pcm_uframes_t period = 0;
  snd_pcm_uframes_t buffer = 0;

  configured = configured && snd_pcm_hw_params_any(audio->pcm, params) >= 0;
  configured = configured && snd_pcm_hw_params_set_access(audio->pcm, params, SND_PCM_ACCESS_RW_INTERLEAVED) >= 0;
  configured = configured && snd_pcm_hw_params_set_format(audio->pcm, params, SND_PCM_FORMAT_S16_LE) >= 0;
  configured = configured && snd_pcm_hw_params_set_channels(audio->pcm, params, 1) >= 0;
  configured = configured && snd_pcm_hw_params_set_rate_near(audio->pcm, params, &rate, nullptr) >= 0;

  period = static_cast<snd_pcm_uframes_t>((rate + 100) / 200); // 5 ms
  if (period < 32)
    period = 32;
  buffer = period * 4;

  configured = configured && snd_pcm_hw_params_set_period_size_near(audio->pcm, params, &period, nullptr) >= 0;
  if (snd_pcm_hw_params_set_buffer_size_near(audio->pcm, params, &buffer) < 0)
  {
    unsigned int bufferTime = static_cast<unsigned int>(period * 4 * 1000000ULL / rate);
    snd_pcm_hw_params_set_buffer_time_near(audio->pcm, params, &bufferTime, nullptr);
  }
  configured = configured && snd_pcm_hw_params(audio->pcm, params) >= 0;

  if (configured)
  {
    snd_pcm_hw_params_get_period_size(params, &period, nullptr);
    snd_pcm_hw_params_get_buffer_size(params, &buffer);
    audio->periodFrames = period;
  }

  snd_pcm_hw_params_free(params);

  if (!configured)
  {
    snd_pcm_close(audio->pcm);
    delete audio;
    return false;
  }

  snd_pcm_sw_params_t* swParams = nullptr;
  if (snd_pcm_sw_params_malloc(&swParams) < 0 ||
      snd_pcm_sw_params_current(audio->pcm, swParams) < 0 ||
      snd_pcm_sw_params_set_avail_min(audio->pcm, swParams, period) < 0 ||
      snd_pcm_sw_params_set_start_threshold(audio->pcm, swParams, period * 2) < 0 ||
      snd_pcm_sw_params_set_stop_threshold(audio->pcm, swParams, buffer) < 0 ||
      snd_pcm_sw_params(audio->pcm, swParams) < 0)
  {
    if (swParams)
      snd_pcm_sw_params_free(swParams);
    snd_pcm_close(audio->pcm);
    delete audio;
    return false;
  }
  snd_pcm_sw_params_free(swParams);

  if (snd_pcm_prepare(audio->pcm) < 0)
  {
    snd_pcm_close(audio->pcm);
    delete audio;
    return false;
  }

  // Generate OPL samples at the rate ALSA actually selected.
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

  m_audioDevice = audio;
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
