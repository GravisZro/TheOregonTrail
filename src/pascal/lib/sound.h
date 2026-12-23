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

private:
  void* m_chip = nullptr;
  uint32_t m_audioDevice = 0;
  bool m_enabled = true;
  static void audioCallback(void* userdata, uint8_t* stream, int len);
  void callback(uint8_t* stream, int len);
  void writeReg(uint8_t reg, uint8_t val);
  void setFrequency(int freqHz);
};
