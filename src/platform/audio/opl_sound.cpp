#include "sound.h"

#include <cstring>
#include <mutex>

#include "audio_backend.h"
#include "platform.h"

extern "C"
{
#include "opl_emu.h"
}

namespace
{
std::mutex g_audioLock;

void renderThunk(void* user, uint8_t* stream, int len)
{
  static_cast<OplSound*>(user)->renderAudio(stream, len);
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

  audio::Backend* backend = audio::createBackend();
  if (!backend)
    return false;

  if (!backend->open(renderThunk, this))
  {
    delete backend;
    return false;
  }

  int rate = backend->sampleRate();
  if (rate <= 0)
    rate = 48000;
  nm_opl_reset_at_rate(m_chip, static_cast<uint32_t>(rate));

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

  if (!backend->start())
  {
    backend->close();
    delete backend;
    return false;
  }

  m_audioDevice = backend;
  return true;
}

void OplSound::shutdown()
{
  if (m_audioDevice)
  {
    auto* backend = static_cast<audio::Backend*>(m_audioDevice);
    backend->stop();
    backend->close();
    delete backend;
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
  std::lock_guard<std::mutex> guard(g_audioLock);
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
  std::lock_guard<std::mutex> guard(g_audioLock);
  setFrequency(freqHz);
}

void OplSound::noteOff()
{
  if (!m_chip)
    return;
  std::lock_guard<std::mutex> guard(g_audioLock);
  writeReg(0xB0, 0x00);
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
