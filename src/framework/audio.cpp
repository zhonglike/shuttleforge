#include "weftforge/framework/audio.h"

#include <algorithm>
#include <cmath>

namespace wf::framework {

Status AudioFormat::validate() const {
  if (sample_rate < 8000 || sample_rate > 192000) {
    return make_error(ErrorCode::InvalidArgument, "audio sample rate out of range");
  }
  if (channels != 1 && channels != 2) {
    return make_error(ErrorCode::InvalidArgument,
                      "audio channels must be 1 or 2 in minimal set");
  }
  return Status{};
}

Status AudioClipData::validate() const {
  Status valid = format.validate();
  if (!valid.ok()) return valid;
  if (samples.empty() || samples.size() % format.channels != 0) {
    return make_error(ErrorCode::InvalidArgument,
                      "audio clip samples empty or not frame-aligned");
  }
  for (float sample : samples) {
    if (!std::isfinite(sample)) {
      return make_error(ErrorCode::InvalidArgument, "audio clip non-finite sample");
    }
  }
  return Status{};
}

Status AudioStreamSource::validate() const {
  if (uri.empty()) {
    return make_error(ErrorCode::InvalidArgument, "stream source uri empty");
  }
  Status valid = format.validate();
  if (!valid.ok()) return valid;
  if (ring_frames == 0) {
    return make_error(ErrorCode::InvalidArgument, "stream ring_frames is zero");
  }
  return Status{};
}

void AudioStreamSource::produce(std::uint64_t frames) {
  frames_produced += frames;
}

std::uint64_t AudioStreamSource::consume(std::uint64_t frames) {
  const std::uint64_t available =
      frames_produced > frames_consumed ? frames_produced - frames_consumed : 0;
  const std::uint64_t delivered = std::min(frames, available);
  underrun_frames += frames - delivered;
  frames_consumed += delivered;
  return delivered;
}

Status SpatialParams::validate() const {
  if (min_distance_m <= 0 || max_distance_m <= min_distance_m) {
    return make_error(ErrorCode::InvalidArgument,
                      "spatial distance range invalid");
  }
  if (distance_m < 0 || pan < -1.0f || pan > 1.0f) {
    return make_error(ErrorCode::InvalidArgument, "spatial distance/pan invalid");
  }
  return Status{};
}

float spatial_attenuation(const SpatialParams& params) {
  if (params.distance_m <= params.min_distance_m) return 1.0f;
  if (params.distance_m >= params.max_distance_m) return 0.0f;
  return params.min_distance_m / params.distance_m;
}

void stereo_pan_gains(float pan, float* left, float* right) {
  const float angle = (std::clamp(pan, -1.0f, 1.0f) + 1.0f) * 0.25f *
                      3.14159265358979323846f;
  *left = std::cos(angle);
  *right = std::sin(angle);
}

AudioVoice* AudioMixer::find_voice_mut(const std::string& voice_id) {
  for (AudioVoice& voice : voices_) {
    if (voice.id == voice_id) return &voice;
  }
  return nullptr;
}

const AudioVoice* AudioMixer::find_voice(const std::string& voice_id) const {
  for (const AudioVoice& voice : voices_) {
    if (voice.id == voice_id) return &voice;
  }
  return nullptr;
}

Status AudioMixer::add_bus(AudioBus bus) {
  if (bus.name.empty() || bus.gain < 0) {
    return make_error(ErrorCode::InvalidArgument, "audio bus name/gain invalid");
  }
  for (const AudioBus& existing : buses_) {
    if (existing.name == bus.name) {
      return make_error(ErrorCode::AlreadyExists, "duplicate audio bus: " + bus.name);
    }
  }
  buses_.push_back(std::move(bus));
  return Status{};
}

Status AudioMixer::set_bus_gain(const std::string& name, float gain) {
  if (gain < 0) {
    return make_error(ErrorCode::InvalidArgument, "audio bus gain negative");
  }
  for (AudioBus& bus : buses_) {
    if (bus.name == name) {
      bus.gain = gain;
      return Status{};
    }
  }
  return make_error(ErrorCode::NotFound, "unknown audio bus: " + name);
}

Status AudioMixer::set_bus_muted(const std::string& name, bool muted) {
  for (AudioBus& bus : buses_) {
    if (bus.name == name) {
      bus.muted = muted;
      return Status{};
    }
  }
  return make_error(ErrorCode::NotFound, "unknown audio bus: " + name);
}

Status AudioMixer::add_voice(AudioVoice voice) {
  if (voice.id.empty() || voice.clip == nullptr || voice.gain < 0) {
    return make_error(ErrorCode::InvalidArgument, "audio voice id/clip/gain invalid");
  }
  Status valid = voice.clip->validate();
  if (!valid.ok()) return valid;
  if (voice.spatialized) {
    valid = voice.spatial.validate();
    if (!valid.ok()) return valid;
  }
  bool bus_known = false;
  for (const AudioBus& bus : buses_) {
    if (bus.name == voice.bus) bus_known = true;
  }
  if (!bus_known) {
    return make_error(ErrorCode::NotFound, "voice bus unknown: " + voice.bus);
  }
  if (find_voice(voice.id)) {
    return make_error(ErrorCode::AlreadyExists, "duplicate voice: " + voice.id);
  }
  voices_.push_back(std::move(voice));
  return Status{};
}

Status AudioMixer::play(const std::string& voice_id) {
  AudioVoice* voice = find_voice_mut(voice_id);
  if (!voice) return make_error(ErrorCode::NotFound, "unknown voice: " + voice_id);
  if (voice->state == VoiceState::Stopped) voice->position_frames = 0;
  voice->state = VoiceState::Playing;
  return Status{};
}

Status AudioMixer::pause(const std::string& voice_id) {
  AudioVoice* voice = find_voice_mut(voice_id);
  if (!voice) return make_error(ErrorCode::NotFound, "unknown voice: " + voice_id);
  if (voice->state == VoiceState::Playing) voice->state = VoiceState::Paused;
  return Status{};
}

Status AudioMixer::stop(const std::string& voice_id) {
  AudioVoice* voice = find_voice_mut(voice_id);
  if (!voice) return make_error(ErrorCode::NotFound, "unknown voice: " + voice_id);
  voice->state = VoiceState::Stopped;
  voice->position_frames = 0;
  return Status{};
}

Result<std::size_t> AudioMixer::render(float* out, std::size_t frames,
                                       std::uint32_t sample_rate) {
  if (out == nullptr) {
    return make_error(ErrorCode::InvalidArgument, "render output is null");
  }
  bool any_solo = false;
  for (const AudioBus& bus : buses_) any_solo = any_solo || bus.solo;
  for (AudioVoice& voice : voices_) {
    if (voice.state != VoiceState::Playing) continue;
    if (voice.clip->format.sample_rate != sample_rate) {
      return make_error(ErrorCode::InvalidArgument,
                        "voice " + voice.id +
                            " sample rate mismatch (resampling is backend work)");
    }
    const AudioBus* bus = nullptr;
    for (const AudioBus& candidate : buses_) {
      if (candidate.name == voice.bus) bus = &candidate;
    }
    const bool audible = bus && !bus->muted && (!any_solo || bus->solo);
    float pan_left = 1.0f, pan_right = 1.0f;
    float attenuation = 1.0f;
    if (voice.spatialized) {
      attenuation = spatial_attenuation(voice.spatial);
      stereo_pan_gains(voice.spatial.pan, &pan_left, &pan_right);
    }
    const float gain = voice.gain * (bus ? bus->gain : 0.0f) * attenuation;
    const std::size_t clip_frames = voice.clip->frame_count();
    for (std::size_t frame = 0; frame < frames; ++frame) {
      if (voice.position_frames >= clip_frames) {
        if (voice.loop) {
          voice.position_frames = 0;
        } else {
          voice.state = VoiceState::Stopped;
          break;
        }
      }
      if (audible) {
        const std::size_t base =
            voice.position_frames * voice.clip->format.channels;
        const float left = voice.clip->samples[base];
        const float right = voice.clip->format.channels == 2
                                ? voice.clip->samples[base + 1]
                                : left;
        out[frame * 2] += left * gain * pan_left;
        out[frame * 2 + 1] += right * gain * pan_right;
      }
      voice.position_frames += 1;
    }
  }
  return frames;
}

Status NullAudioBackend::open(const AudioFormat& format) {
  Status valid = format.validate();
  if (!valid.ok()) return valid;
  format_ = format;
  open_ = true;
  return Status{};
}

Status NullAudioBackend::submit(const float* interleaved, std::size_t frames) {
  if (!open_) {
    return make_error(ErrorCode::NotInitialized, "null backend not open");
  }
  if (interleaved == nullptr && frames > 0) {
    return make_error(ErrorCode::InvalidArgument, "submit buffer is null");
  }
  for (std::size_t i = 0; i < frames * format_.channels; ++i) {
    peak_level_ = std::max(peak_level_,
                           static_cast<double>(std::fabs(interleaved[i])));
  }
  submitted_frames_ += frames;
  return Status{};
}

void NullAudioBackend::close() { open_ = false; }

}  // namespace wf::framework
