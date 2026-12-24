#pragma once

#include <cstdint>

namespace audio
{

using RenderCallback = void (*)(void* user, uint8_t* stream, int len);

class Backend
{
public:
  virtual ~Backend() = default;

  // Prepare the device but do not start delivering audio yet.  The caller
  // resets and patches the OPL chip before start().
  virtual bool open(RenderCallback callback, void* user) = 0;
  virtual bool start() = 0;
  virtual void stop() = 0;
  virtual void close() = 0;

  // Rate the backend will feed to the render callback.
  virtual int sampleRate() const = 0;
};

// Implemented by the selected backend translation unit.
Backend* createBackend();

} // namespace audio
