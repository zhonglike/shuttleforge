#pragma once

// WEFTFORGE framework: M7 audio minimal set interface
// (WF-M7-005; Q14 adjudicated WF-M7-BATCH1-REVIEW-001:
// playback / mixing / buses / basic spatialization /
// streaming music; backend selection requires separate
// dependency registration + review — no backend dependency
// is introduced here).
//
// What lands now: the backend-agnostic core templates code
// against — bus graph with gain/mute/solo, voice playback
// state over decoded PCM, distance-attenuation + stereo
// pan spatialization math, streaming source descriptor,
// and a software mixer rendering to an interleaved float
// buffer. Device output sits behind IAudioBackend; the
// only implementation here is NullAudioBackend (renders
// and discards, counts frames) for headless verification.
// Real device playback is NOT VERIFIED until a registered
// backend lands and runs on hardware.

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::framework {

struct AudioFormat {
  std::uint32_t sample_rate = 48000;
  std::uint32_t channels = 2;
  Status validate() const;
};

// Decoded PCM, interleaved float32 in [-1, 1].
struct AudioClipData {
  AudioFormat format;
  std::vector<float> samples;
  std::size_t frame_count() const {
    return format.channels ? samples.size() / format.channels : 0;
  }
  Status validate() const;
};

// Streaming source (music): descriptor + ring accounting.
// Actual decode/stream IO arrives with the backend; the
// underrun accounting contract is frozen here.
struct AudioStreamSource {
  std::string uri;
  AudioFormat format;
  std::uint32_t ring_frames = 48000;  // 1 s at 48 kHz default
  std::uint64_t frames_produced = 0;
  std::uint64_t frames_consumed = 0;
  std::uint64_t underrun_frames = 0;
  Status validate() const;
  // Producer/consumer accounting; consume beyond produced
  // counts named underrun frames, never silent zeros.
  void produce(std::uint64_t frames);
  std::uint64_t consume(std::uint64_t frames);  // returns frames delivered
};

struct AudioBus {
  std::string name;
  float gain = 1.0f;   // linear, >= 0
  bool muted = false;
  bool solo = false;
};

struct SpatialParams {
  float distance_m = 0;
  float min_distance_m = 1.0f;   // full volume inside
  float max_distance_m = 50.0f;  // silent beyond
  float pan = 0;                 // -1 left .. +1 right
  Status validate() const;
};
// Inverse-distance attenuation clamped to [0,1].
float spatial_attenuation(const SpatialParams& params);
// Equal-power stereo gains for pan in [-1,1].
void stereo_pan_gains(float pan, float* left, float* right);

enum class VoiceState : std::uint32_t { Playing = 0, Paused = 1, Stopped = 2 };

struct AudioVoice {
  std::string id;
  std::string bus;
  const AudioClipData* clip = nullptr;  // not owned
  float gain = 1.0f;
  bool loop = false;
  bool spatialized = false;
  SpatialParams spatial;
  VoiceState state = VoiceState::Stopped;
  std::size_t position_frames = 0;
};

class AudioMixer {
 public:
  Status add_bus(AudioBus bus);
  Status set_bus_gain(const std::string& name, float gain);
  Status set_bus_muted(const std::string& name, bool muted);
  Status add_voice(AudioVoice voice);
  Status play(const std::string& voice_id);
  Status pause(const std::string& voice_id);
  Status stop(const std::string& voice_id);
  const AudioVoice* find_voice(const std::string& voice_id) const;
  // Renders frames into interleaved stereo float output
  // (accumulates; caller zeroes). Bus mute/solo honored;
  // finished non-loop voices transition to Stopped.
  // Returns frames rendered. Clip sample rate must match
  // output rate (resampling is backend work, named reject).
  Result<std::size_t> render(float* out_interleaved_stereo, std::size_t frames,
                             std::uint32_t sample_rate);

 private:
  AudioVoice* find_voice_mut(const std::string& voice_id);
  std::vector<AudioBus> buses_;
  std::vector<AudioVoice> voices_;
};

// Device-output boundary. A registered backend implements
// this; until then only the null backend exists.
class IAudioBackend {
 public:
  virtual ~IAudioBackend() = default;
  virtual const char* name() const = 0;
  virtual Status open(const AudioFormat& format) = 0;
  virtual Status submit(const float* interleaved, std::size_t frames) = 0;
  virtual void close() = 0;
};

class NullAudioBackend : public IAudioBackend {
 public:
  const char* name() const override { return "null (headless, no device)"; }
  Status open(const AudioFormat& format) override;
  Status submit(const float* interleaved, std::size_t frames) override;
  void close() override;
  std::uint64_t submitted_frames() const { return submitted_frames_; }
  double peak_level() const { return peak_level_; }

 private:
  bool open_ = false;
  AudioFormat format_{};
  std::uint64_t submitted_frames_ = 0;
  double peak_level_ = 0;
};

}  // namespace wf::framework
