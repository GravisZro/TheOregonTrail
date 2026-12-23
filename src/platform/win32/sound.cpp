#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#undef pascal

#include "sound.h"

#include <algorithm>
#include <array>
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
constexpr int kBuffers = 4;
constexpr int kFrames = 1024;

struct WinAudio
{
  HWAVEOUT waveOut = nullptr;
  std::mutex lock;
  std::thread thread;
  std::atomic<bool> running{false};
  OplSound* owner = nullptr;
  std::array<WAVEHDR, kBuffers> headers{};
  std::array<std::vector<int16_t>, kBuffers> samples;
};

void audioLoop(WinAudio* audio)
{
  int next = 0;
  while (audio->running.load())
  {
    WAVEHDR& header = audio->headers[next];
    if (!(header.dwFlags & WHDR_DONE))
    {
      Sleep(1);
      continue;
    }

    if (header.dwFlags & WHDR_PREPARED)
      waveOutUnprepareHeader(audio->waveOut, &header, sizeof(header));

    {
      std::lock_guard<std::mutex> guard(audio->lock);
      audio->owner->renderAudio((uint8_t*)audio->samples[next].data(),
                                (int)(audio->samples[next].size() * sizeof(int16_t)));
    }

    header.lpData = (LPSTR)audio->samples[next].data();
    header.dwBufferLength = (DWORD)(audio->samples[next].size() * sizeof(int16_t));
    header.dwFlags = 0;
    if (waveOutPrepareHeader(audio->waveOut, &header, sizeof(header)) != MMSYSERR_NOERROR)
      break;
    if (waveOutWrite(audio->waveOut, &header, sizeof(header)) != MMSYSERR_NOERROR)
      break;

    next = (next + 1) % kBuffers;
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

  auto* audio = new WinAudio();
  audio->owner = this;
  for (auto& samples : audio->samples)
    samples.assign(kFrames, 0);

  WAVEFORMATEX format {};
  format.wFormatTag = WAVE_FORMAT_PCM;
  format.nChannels = 1;
  format.nSamplesPerSec = nm_opl_sample_rate(m_chip);
  format.wBitsPerSample = 16;
  format.nBlockAlign = (WORD)(format.nChannels * format.wBitsPerSample / 8);
  format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;

  if (waveOutOpen(&audio->waveOut, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR)
  {
    delete audio;
    return false;
  }

  for (int i = 0; i < kBuffers; ++i)
  {
    WAVEHDR& header = audio->headers[i];
    header.lpData = (LPSTR)audio->samples[i].data();
    header.dwBufferLength = (DWORD)(audio->samples[i].size() * sizeof(int16_t));
    header.dwFlags = 0;
    if (waveOutPrepareHeader(audio->waveOut, &header, sizeof(header)) != MMSYSERR_NOERROR ||
        waveOutWrite(audio->waveOut, &header, sizeof(header)) != MMSYSERR_NOERROR)
    {
      waveOutReset(audio->waveOut);
      for (int j = 0; j <= i; ++j)
      {
        if (audio->headers[j].dwFlags & WHDR_PREPARED)
          waveOutUnprepareHeader(audio->waveOut, &audio->headers[j], sizeof(WAVEHDR));
      }
      waveOutClose(audio->waveOut);
      delete audio;
      return false;
    }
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
    auto* audio = static_cast<WinAudio*>(m_audioDevice);
    audio->running.store(false);
    if (audio->waveOut)
      waveOutReset(audio->waveOut);
    if (audio->thread.joinable())
      audio->thread.join();
    if (audio->waveOut)
    {
      for (auto& header : audio->headers)
      {
        if (header.dwFlags & WHDR_PREPARED)
          waveOutUnprepareHeader(audio->waveOut, &header, sizeof(header));
      }
      waveOutClose(audio->waveOut);
    }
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
  auto* audio = static_cast<WinAudio*>(m_audioDevice);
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
  auto* audio = static_cast<WinAudio*>(m_audioDevice);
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
