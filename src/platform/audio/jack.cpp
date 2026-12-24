#include "audio_backend.h"

#include <jack/jack.h>

#include <cstdint>
#include <vector>

namespace
{
class JackBackend final : public audio::Backend
{
public:
  ~JackBackend() override
  {
    stop();
    close();
  }

  bool open(audio::RenderCallback callback, void* user) override
  {
    callback_ = callback;
    user_ = user;

    jack_status_t status{};
    client_ = jack_client_open("oregontrail", JackNoStartServer, &status);
    if (!client_)
      return false;

    rate_ = static_cast<int>(jack_get_sample_rate(client_));
    port_ = jack_port_register(client_, "out", JACK_DEFAULT_AUDIO_TYPE,
                               JackPortIsOutput, 0);
    if (!port_)
      return false;

    if (jack_set_process_callback(client_, &JackBackend::process, this) != 0)
      return false;

    temp_.resize(8192);
    return true;
  }

  bool start() override
  {
    return client_ && jack_activate(client_) == 0;
  }

  void stop() override
  {
    if (client_)
      jack_deactivate(client_);
  }

  void close() override
  {
    if (client_)
    {
      jack_client_close(client_);
      client_ = nullptr;
      port_ = nullptr;
    }
  }

  int sampleRate() const override
  {
    return rate_;
  }

private:
  static int process(jack_nframes_t nframes, void* arg)
  {
    auto* self = static_cast<JackBackend*>(arg);
    if (nframes > self->temp_.size())
      self->temp_.resize(nframes);

    self->callback_(self->user_, reinterpret_cast<uint8_t*>(self->temp_.data()),
                    static_cast<int>(nframes * sizeof(int16_t)));

    auto* out = static_cast<float*>(jack_port_get_buffer(self->port_, nframes));
    for (jack_nframes_t i = 0; i < nframes; ++i)
      out[i] = self->temp_[i] / 32768.0f;
    return 0;
  }

  jack_client_t* client_ = nullptr;
  jack_port_t* port_ = nullptr;
  int rate_ = 48000;
  std::vector<int16_t> temp_;
  audio::RenderCallback callback_ = nullptr;
  void* user_ = nullptr;
};
} // namespace

namespace audio
{
Backend* createBackend()
{
  return new JackBackend();
}
} // namespace audio
