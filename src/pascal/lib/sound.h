#pragma once
#include <cstdint>

class OplSound
{
public:
  OplSound();
  ~OplSound();
  bool init();
  void shutdown();
  void setEnabled(bool on)
  {
    m_enabled = on;
  }
  bool enabled() const
  {
    return m_enabled;
  }
  void playTone(int freqHz, int ms);
  void playJingle();
  void noteOn(int freqHz);
  void noteOff();
  // Backend audio callback: fill len bytes of signed 16-bit mono samples.
  void renderAudio(uint8_t* stream, int len);

private:
  void* m_chip = nullptr;
  void* m_audioDevice = nullptr;
  bool m_enabled = true;
  static void audioCallback(void* userdata, uint8_t* stream, int len);
  void writeReg(uint8_t reg, uint8_t val);
  void setFrequency(int freqHz);
};
