#include "audio_backend.h"

#include <pulse/error.h>
#include <pulse/simple.h>

#include <atomic>
#include <thread>
#include <vector>

namespace
{
class PulseAudioBackend final : public audio::Backend
{
public:
  ~PulseAudioBackend() override
  {
    stop();
    close();
  }

  bool open(audio::RenderCallback callback, void* user) override
  {
    callback_ = callback;
    user_ = user;

    pa_sample_spec spec{};
    spec.format = PA_SAMPLE_S16LE;
    spec.rate = 48000;
    spec.channels = 1;

    int error = 0;
    stream_ = pa_simple_new(nullptr, "Oregon Trail", PA_STREAM_PLAYBACK, nullptr,
                            "game", &spec, nullptr, nullptr, &error);
    if (!stream_)
      return false;

    rate_ = 48000;
    return true;
  }

  bool start() override
  {
    if (!stream_)
      return false;
    running_.store(true);
    thread_ = std::thread(&PulseAudioBackend::loop, this);
    return true;
  }

  void stop() override
  {
    running_.store(false);
    if (thread_.joinable())
      thread_.join();
  }

  void close() override
  {
    if (stream_)
    {
      pa_simple_free(stream_);
      stream_ = nullptr;
    }
  }

  int sampleRate() const override
  {
    return rate_;
  }

private:
  void loop()
  {
    // 5 ms at 48 kHz.
    std::vector<int16_t> buffer(240);
    while (running_.load())
    {
      callback_(user_, reinterpret_cast<uint8_t*>(buffer.data()),
                static_cast<int>(buffer.size() * sizeof(int16_t)));

      int error = 0;
      if (pa_simple_write(stream_, buffer.data(),
                          buffer.size() * sizeof(int16_t), &error) < 0)
        break;
    }
  }

  pa_simple* stream_ = nullptr;
  int rate_ = 48000;
  std::atomic<bool> running_{false};
  std::thread thread_;
  audio::RenderCallback callback_ = nullptr;
  void* user_ = nullptr;
};
} // namespace

namespace audio
{
Backend* createBackend()
{
  return new PulseAudioBackend();
}
} // namespace audio
