#include "audio_backend.h"

#include <alsa/asoundlib.h>

#include <atomic>
#include <cstring>
#include <thread>
#include <vector>

namespace
{
// Period/buffer and software-parameter setup follows miniaudio's ALSA
// backend: 5 ms periods, four periods of buffering, avail_min at one period
// and a start threshold of two periods so playback never starts on an empty
// buffer.
class AlsaBackend final : public audio::Backend
{
public:
  ~AlsaBackend() override
  {
    stop();
    close();
  }

  bool open(audio::RenderCallback callback, void* user) override
  {
    callback_ = callback;
    user_ = user;

    if (snd_pcm_open(&pcm_, "default", SND_PCM_STREAM_PLAYBACK, 0) < 0)
      return false;

    snd_pcm_hw_params_t* params = nullptr;
    if (snd_pcm_hw_params_malloc(&params) < 0)
      return false;

    bool configured = true;
    unsigned int rate = 48000;
    snd_pcm_uframes_t period = 0;
    snd_pcm_uframes_t buffer = 0;

    configured = configured && snd_pcm_hw_params_any(pcm_, params) >= 0;
    configured = configured && snd_pcm_hw_params_set_access(pcm_, params, SND_PCM_ACCESS_RW_INTERLEAVED) >= 0;
    configured = configured && snd_pcm_hw_params_set_format(pcm_, params, SND_PCM_FORMAT_S16_LE) >= 0;
    configured = configured && snd_pcm_hw_params_set_channels(pcm_, params, 1) >= 0;
    configured = configured && snd_pcm_hw_params_set_rate_near(pcm_, params, &rate, nullptr) >= 0;

    period = static_cast<snd_pcm_uframes_t>((rate + 100) / 200); // 5 ms
    if (period < 32)
      period = 32;
    buffer = period * 4;

    configured = configured && snd_pcm_hw_params_set_period_size_near(pcm_, params, &period, nullptr) >= 0;
    if (snd_pcm_hw_params_set_buffer_size_near(pcm_, params, &buffer) < 0)
    {
      unsigned int bufferTime = static_cast<unsigned int>(period * 4 * 1000000ULL / rate);
      snd_pcm_hw_params_set_buffer_time_near(pcm_, params, &bufferTime, nullptr);
    }
    configured = configured && snd_pcm_hw_params(pcm_, params) >= 0;

    if (configured)
    {
      snd_pcm_hw_params_get_period_size(params, &period, nullptr);
      snd_pcm_hw_params_get_buffer_size(params, &buffer);
      periodFrames_ = period;
      rate_ = static_cast<int>(rate);
    }

    snd_pcm_hw_params_free(params);

    if (!configured)
      return false;

    snd_pcm_sw_params_t* swParams = nullptr;
    if (snd_pcm_sw_params_malloc(&swParams) < 0 ||
        snd_pcm_sw_params_current(pcm_, swParams) < 0 ||
        snd_pcm_sw_params_set_avail_min(pcm_, swParams, period) < 0 ||
        snd_pcm_sw_params_set_start_threshold(pcm_, swParams, period * 2) < 0 ||
        snd_pcm_sw_params_set_stop_threshold(pcm_, swParams, buffer) < 0 ||
        snd_pcm_sw_params(pcm_, swParams) < 0)
    {
      if (swParams)
        snd_pcm_sw_params_free(swParams);
      return false;
    }
    snd_pcm_sw_params_free(swParams);

    return snd_pcm_prepare(pcm_) >= 0;
  }

  bool start() override
  {
    if (!pcm_)
      return false;
    running_.store(true);
    thread_ = std::thread(&AlsaBackend::loop, this);
    return true;
  }

  void stop() override
  {
    running_.store(false);
    if (pcm_)
      snd_pcm_drop(pcm_);
    if (thread_.joinable())
      thread_.join();
  }

  void close() override
  {
    if (pcm_)
    {
      snd_pcm_close(pcm_);
      pcm_ = nullptr;
    }
  }

  int sampleRate() const override
  {
    return rate_;
  }

private:
  void loop()
  {
    std::vector<int16_t> buffer(periodFrames_);
    while (running_.load())
    {
      callback_(user_, reinterpret_cast<uint8_t*>(buffer.data()),
                static_cast<int>(buffer.size() * sizeof(int16_t)));

      size_t remaining = buffer.size();
      const int16_t* p = buffer.data();
      while (remaining > 0 && running_.load())
      {
        snd_pcm_sframes_t written = snd_pcm_writei(pcm_, p, remaining);
        if (written == -EPIPE)
        {
          snd_pcm_prepare(pcm_);
          continue;
        }
        if (written < 0)
        {
          if (snd_pcm_recover(pcm_, static_cast<int>(written), 1) < 0)
            return;
          continue;
        }
        if (written == 0)
          continue;
        p += written;
        remaining -= static_cast<size_t>(written);
      }
    }
  }

  snd_pcm_t* pcm_ = nullptr;
  snd_pcm_uframes_t periodFrames_ = 240;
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
  return new AlsaBackend();
}
} // namespace audio
