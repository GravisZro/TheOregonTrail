#pragma once
#include <cstdint>

extern "C"
{
  void* nm_opl_create(void);
  void nm_opl_destroy(void* chip);
  void nm_opl_reset(void* chip);
  void nm_opl_reset_at_rate(void* chip, uint32_t sampleRate);
  void nm_opl_write(void* chip, uint8_t reg, uint8_t value);
  uint32_t nm_opl_sample_rate(void* chip);
  void nm_opl_generate(void* chip, int16_t* out, int count);
}
