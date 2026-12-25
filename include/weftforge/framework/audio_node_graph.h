#pragma once

// Shuttleforge procedural audio node graph, CPU reference
// layer (2026-12-25, UE5 capability gap follow-up:
// MetaSounds-style concept, clean-room self-developed;
// generic DSP only, no UE code/assets/format).
//
// Scope honesty: offline deterministic rendering to PCM
// buffers only. Not wired into a real-time device
// callback, no editor graph UI, real audio device output
// NOT_VERIFIED. Rendered clips plug into the existing
// bus/voice mixer (framework/audio.h) as AudioClipData;
// NullAudioBackend remains the only backend here.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/framework/audio.h"

namespace wf::framework {

// ---- Parameter automation ----------------------------------------------
// Piecewise-linear curve over seconds; ends clamp. Values
// are multipliers applied to the target parameter.
struct AutomationCurve {
  std::vector<std::pair<float, float>> points;  // (time_s, value)
  bool valid() const {
    if (points.empty()) return false;
    float prev = -std::numeric_limits<float>::infinity();
    for (const auto& p : points) {
      if (!std::isfinite(p.first) || !std::isfinite(p.second)) return false;
      if (p.first < 0.0f || p.first <= prev) return false;
      prev = p.first;
    }
    return true;
  }
  float at(float t) const {
    if (points.empty()) return 1.0f;
    if (t <= points.front().first) return points.front().second;
    if (t >= points.back().first) return points.back().second;
    for (std::size_t i = 1; i < points.size(); ++i) {
      if (t <= points[i].first) {
        const float t0 = points[i - 1].first, t1 = points[i].first;
        const float v0 = points[i - 1].second, v1 = points[i].second;
        return v0 + (v1 - v0) * (t - t0) / (t1 - t0);
      }
    }
    return points.back().second;
  }
};

enum class AudioNodeType : std::uint32_t {
  Oscillator = 0,  // 0 inputs
  Noise = 1,       // 0 inputs
  BiquadFilter = 2,// 1 input
  Envelope = 3,    // 1 input, ADSR multiplier
  Gain = 4,        // 1 input
  Mixer = 5,       // >=1 inputs, per-input gains
  Delay = 6,       // 1 input, feedback delay line
};
enum class Waveform : std::uint32_t { Sine = 0, Saw = 1, Square = 2, Triangle = 3 };
enum class NoiseColor : std::uint32_t { White = 0, Pink = 1, Brown = 2 };
enum class FilterMode : std::uint32_t { Lowpass = 0, Highpass = 1, Bandpass = 2 };
enum class AutomationTarget : std::uint32_t {
  None = 0, Gain = 1, Frequency = 2, Cutoff = 3
};

struct AudioNode {
  std::string id;
  AudioNodeType type = AudioNodeType::Oscillator;
  std::vector<std::string> inputs;
  std::uint32_t channels = 1;  // 1 or 2; inputs must match
  // Oscillator / noise
  Waveform waveform = Waveform::Sine;
  NoiseColor noise_color = NoiseColor::White;
  float frequency_hz = 440.0f;
  float amplitude = 1.0f;
  std::uint64_t seed = 1;
  // Filter (RBJ biquad)
  FilterMode filter_mode = FilterMode::Lowpass;
  float cutoff_hz = 1000.0f;
  float q = 0.70710678f;
  // Envelope (trigger at trigger_time_s, gate held gate_s,
  // then release; sustain level in [0,1])
  float attack_s = 0.01f, decay_s = 0.1f, sustain = 0.7f, release_s = 0.2f;
  float trigger_time_s = 0.0f, gate_s = 1.0f;
  // Gain / mixer
  float gain = 1.0f;
  std::vector<float> input_gains;  // mixer; empty = all 1
  // Delay
  float delay_s = 0.25f;
  float feedback = 0.3f;  // |feedback| < 1 required
  float wet = 0.5f;
  // Automation (multiplier curve)
  AutomationTarget automation_target = AutomationTarget::None;
  AutomationCurve automation;
};

class AudioNodeGraph {
 public:
  explicit AudioNodeGraph(std::uint32_t sample_rate = 48000)
      : sample_rate_(sample_rate) {}

  Status add_node(AudioNode node) {
    if (node.id.empty())
      return make_error(ErrorCode::InvalidArgument, "audio node id empty");
    if (index_.count(node.id))
      return make_error(ErrorCode::AlreadyExists,
                        "duplicate audio node id: " + node.id);
    index_[node.id] = nodes_.size();
    nodes_.push_back(std::move(node));
    return ok_status();
  }
  Status set_output(const std::string& id) {
    if (!index_.count(id))
      return make_error(ErrorCode::NotFound, "output node not found: " + id);
    output_ = id;
    return ok_status();
  }
  std::uint32_t sample_rate() const { return sample_rate_; }
  std::size_t node_count() const { return nodes_.size(); }

  // Named rejects: unknown input, cycle, arity, channel
  // mismatch, out-of-range parameters, bad automation.
  Status validate() const {
    if (sample_rate_ == 0)
      return make_error(ErrorCode::InvalidArgument, "sample_rate is 0");
    if (output_.empty() || !index_.count(output_))
      return make_error(ErrorCode::NotFound, "audio graph output not set");
    const float nyquist = 0.5f * static_cast<float>(sample_rate_);
    for (const AudioNode& n : nodes_) {
      auto bad = [&](const std::string& m) {
        return make_error(ErrorCode::InvalidArgument,
                          "node '" + n.id + "': " + m);
      };
      if (n.channels != 1 && n.channels != 2)
        return bad("channels must be 1 or 2");
      const std::size_t want_min =
          (n.type == AudioNodeType::Oscillator ||
           n.type == AudioNodeType::Noise)
              ? 0
              : 1;
      const std::size_t want_max =
          (n.type == AudioNodeType::Mixer) ? nodes_.size() : want_min;
      if (n.inputs.size() < want_min || n.inputs.size() > want_max)
        return bad("input arity mismatch for node type");
      for (const std::string& in : n.inputs) {
        auto it = index_.find(in);
        if (it == index_.end()) return bad("unknown input: " + in);
        if (nodes_[it->second].channels != n.channels)
          return bad("channel mismatch on input: " + in);
      }
      if (!std::isfinite(n.gain) || !std::isfinite(n.amplitude))
        return bad("non-finite gain/amplitude");
      if (n.type == AudioNodeType::Oscillator &&
          !(n.frequency_hz > 0.0f && n.frequency_hz < nyquist))
        return bad("frequency_hz out of (0, nyquist)");
      if (n.type == AudioNodeType::BiquadFilter &&
          !(n.cutoff_hz > 0.0f && n.cutoff_hz < nyquist && n.q > 0.0f))
        return bad("cutoff_hz/q out of range");
      if (n.type == AudioNodeType::Envelope &&
          (n.attack_s < 0 || n.decay_s < 0 || n.release_s < 0 ||
           n.gate_s < 0 || n.trigger_time_s < 0 || n.sustain < 0.0f ||
           n.sustain > 1.0f))
        return bad("envelope parameter out of range");
      if (n.type == AudioNodeType::Delay &&
          !(n.delay_s > 0.0f && std::abs(n.feedback) < 1.0f &&
            n.wet >= 0.0f && n.wet <= 1.0f))
        return bad("delay parameter out of range (|feedback| must be < 1)");
      if (n.type == AudioNodeType::Mixer && !n.input_gains.empty() &&
          n.input_gains.size() != n.inputs.size())
        return bad("input_gains size must match inputs");
      if (n.automation_target != AutomationTarget::None &&
          !n.automation.valid())
        return bad("automation curve invalid");
    }
    // Cycle check (iterative DFS colors) over whole graph.
    std::vector<int> color(nodes_.size(), 0);
    for (std::size_t s = 0; s < nodes_.size(); ++s) {
      if (color[s]) continue;
      std::vector<std::pair<std::size_t, std::size_t>> stack{{s, 0}};
      color[s] = 1;
      while (!stack.empty()) {
        auto& top = stack.back();
        const AudioNode& n = nodes_[top.first];
        if (top.second < n.inputs.size()) {
          const std::size_t child = index_.at(n.inputs[top.second++]);
          if (color[child] == 1)
            return make_error(ErrorCode::InvalidArgument,
                              "audio graph cycle through node: " +
                                  nodes_[child].id);
          if (color[child] == 0) {
            color[child] = 1;
            stack.emplace_back(child, 0);
          }
        } else {
          color[top.first] = 2;
          stack.pop_back();
        }
      }
    }
    return ok_status();
  }

  // Deterministic offline render: same graph + frames =>
  // bit-identical PCM. Output node channel count decides
  // clip channels (1 or 2, interleaved).
  Result<AudioClipData> render(std::size_t frames) const {
    if (Status s = validate(); !s.ok()) return s.error();
    std::vector<std::size_t> order;
    topo_order(order);
    // buffers[node][channel][frame]
    std::vector<std::vector<std::vector<float>>> buf(nodes_.size());
    for (std::size_t idx : order) render_node(nodes_[idx], frames, buf);
    const std::size_t out_idx = index_.at(output_);
    AudioClipData clip;
    clip.format.sample_rate = sample_rate_;
    clip.format.channels = nodes_[out_idx].channels;
    clip.samples.resize(frames * clip.format.channels);
    for (std::size_t f = 0; f < frames; ++f)
      for (std::uint32_t c = 0; c < clip.format.channels; ++c)
        clip.samples[f * clip.format.channels + c] = buf[out_idx][c][f];
    return clip;
  }

 private:
  void topo_order(std::vector<std::size_t>& order) const {
    std::vector<bool> done(nodes_.size(), false);
    std::vector<std::pair<std::size_t, bool>> stack{
        {index_.at(output_), false}};
    while (!stack.empty()) {
      auto [idx, expanded] = stack.back();
      stack.pop_back();
      if (expanded) {
        if (!done[idx]) { done[idx] = true; order.push_back(idx); }
        continue;
      }
      if (done[idx]) continue;
      stack.emplace_back(idx, true);
      for (const std::string& in : nodes_[idx].inputs)
        stack.emplace_back(index_.at(in), false);
    }
  }

  static std::uint64_t splitmix64(std::uint64_t& state) {
    std::uint64_t z = (state += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
  }

  float automation_mul(const AudioNode& n, AutomationTarget target,
                       float t) const {
    if (n.automation_target != target) return 1.0f;
    return n.automation.at(t);
  }

  void render_node(
      const AudioNode& n, std::size_t frames,
      std::vector<std::vector<std::vector<float>>>& buf) const {
    const std::size_t self = index_.at(n.id);
    buf[self].assign(n.channels, std::vector<float>(frames, 0.0f));
    const float sr = static_cast<float>(sample_rate_);
    auto input_buf = [&](std::size_t i) -> const std::vector<std::vector<float>>& {
      return buf[index_.at(n.inputs[i])];
    };
    switch (n.type) {
      case AudioNodeType::Oscillator: {
        double phase = 0.0;  // cycles
        for (std::size_t f = 0; f < frames; ++f) {
          const float t = static_cast<float>(f) / sr;
          const float freq = n.frequency_hz *
              automation_mul(n, AutomationTarget::Frequency, t);
          const double p = phase - std::floor(phase);
          float v = 0.0f;
          switch (n.waveform) {
            case Waveform::Sine:
              v = static_cast<float>(std::sin(2.0 * 3.141592653589793 * p));
              break;
            case Waveform::Saw: v = static_cast<float>(2.0 * p - 1.0); break;
            case Waveform::Square: v = p < 0.5 ? 1.0f : -1.0f; break;
            case Waveform::Triangle:
              v = static_cast<float>(p < 0.5 ? 4.0 * p - 1.0 : 3.0 - 4.0 * p);
              break;
          }
          v *= n.amplitude *
               automation_mul(n, AutomationTarget::Gain, t);
          for (std::uint32_t c = 0; c < n.channels; ++c) buf[self][c][f] = v;
          phase += static_cast<double>(freq) / sr;
        }
        break;
      }
      case AudioNodeType::Noise: {
        for (std::uint32_t c = 0; c < n.channels; ++c) {
          std::uint64_t state = n.seed + 0x100000001B3ull * (c + 1);
          // Pink: Paul Kellet-style 3-pole approximation;
          // Brown: leaky integrator. Both deterministic.
          float b0 = 0, b1 = 0, b2 = 0, brown = 0;
          for (std::size_t f = 0; f < frames; ++f) {
            const std::uint64_t r = splitmix64(state);
            const float white =
                static_cast<float>(static_cast<double>(r >> 40) /
                                       8388608.0 - 1.0);
            float v = white;
            if (n.noise_color == NoiseColor::Pink) {
              b0 = 0.99765f * b0 + white * 0.0990460f;
              b1 = 0.96300f * b1 + white * 0.2965164f;
              b2 = 0.57000f * b2 + white * 1.0526913f;
              v = (b0 + b1 + b2 + white * 0.1848f) * 0.25f;
            } else if (n.noise_color == NoiseColor::Brown) {
              brown = (brown + 0.02f * white) / 1.02f;
              v = brown * 3.5f;
            }
            const float t = static_cast<float>(f) / sr;
            buf[self][c][f] = v * n.amplitude *
                automation_mul(n, AutomationTarget::Gain, t);
          }
        }
        break;
      }
      case AudioNodeType::BiquadFilter: {
        // RBJ cookbook coefficients; cutoff automation
        // recomputes coefficients per sample (offline OK).
        for (std::uint32_t c = 0; c < n.channels; ++c) {
          float x1 = 0, x2 = 0, y1 = 0, y2 = 0;
          for (std::size_t f = 0; f < frames; ++f) {
            const float t = static_cast<float>(f) / sr;
            float cutoff = n.cutoff_hz *
                automation_mul(n, AutomationTarget::Cutoff, t);
            cutoff = std::clamp(cutoff, 10.0f, 0.49f * sr);
            const double w = 2.0 * 3.141592653589793 * cutoff / sr;
            const double alpha = std::sin(w) / (2.0 * n.q);
            const double cw = std::cos(w);
            double b0, b1, b2, a0, a1, a2;
            if (n.filter_mode == FilterMode::Lowpass) {
              b0 = (1 - cw) / 2; b1 = 1 - cw; b2 = (1 - cw) / 2;
            } else if (n.filter_mode == FilterMode::Highpass) {
              b0 = (1 + cw) / 2; b1 = -(1 + cw); b2 = (1 + cw) / 2;
            } else {  // Bandpass, constant 0 dB peak gain
              b0 = alpha; b1 = 0; b2 = -alpha;
            }
            a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha;
            const float x = input_buf(0)[c][f];
            const float y = static_cast<float>(
                (b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2) / a0);
            x2 = x1; x1 = x; y2 = y1; y1 = y;
            buf[self][c][f] = y *
                automation_mul(n, AutomationTarget::Gain, t);
          }
        }
        break;
      }
      case AudioNodeType::Envelope: {
        for (std::size_t f = 0; f < frames; ++f) {
          const float t = static_cast<float>(f) / sr - n.trigger_time_s;
          float env = 0.0f;
          if (t >= 0.0f) {
            if (t < n.attack_s)
              env = n.attack_s > 0 ? t / n.attack_s : 1.0f;
            else if (t < n.attack_s + n.decay_s) {
              const float u = n.decay_s > 0
                  ? (t - n.attack_s) / n.decay_s : 1.0f;
              env = 1.0f + (n.sustain - 1.0f) * u;
            } else if (t < n.attack_s + n.decay_s + n.gate_s)
              env = n.sustain;
            else {
              const float u = n.release_s > 0
                  ? (t - n.attack_s - n.decay_s - n.gate_s) / n.release_s
                  : 1.0f;
              env = u >= 1.0f ? 0.0f : n.sustain * (1.0f - u);
            }
          }
          for (std::uint32_t c = 0; c < n.channels; ++c)
            buf[self][c][f] = input_buf(0)[c][f] * env;
        }
        break;
      }
      case AudioNodeType::Gain: {
        for (std::size_t f = 0; f < frames; ++f) {
          const float t = static_cast<float>(f) / sr;
          const float g = n.gain *
              automation_mul(n, AutomationTarget::Gain, t);
          for (std::uint32_t c = 0; c < n.channels; ++c)
            buf[self][c][f] = input_buf(0)[c][f] * g;
        }
        break;
      }
      case AudioNodeType::Mixer: {
        for (std::size_t i = 0; i < n.inputs.size(); ++i) {
          const float ig = n.input_gains.empty() ? 1.0f : n.input_gains[i];
          for (std::uint32_t c = 0; c < n.channels; ++c)
            for (std::size_t f = 0; f < frames; ++f) {
              const float t = static_cast<float>(f) / sr;
              buf[self][c][f] += input_buf(i)[c][f] * ig * n.gain *
                  automation_mul(n, AutomationTarget::Gain, t);
            }
        }
        break;
      }
      case AudioNodeType::Delay: {
        const std::size_t delay_frames = std::max<std::size_t>(
            1, static_cast<std::size_t>(n.delay_s * sr + 0.5f));
        for (std::uint32_t c = 0; c < n.channels; ++c) {
          std::vector<float> line(delay_frames, 0.0f);
          std::size_t pos = 0;
          for (std::size_t f = 0; f < frames; ++f) {
            const float x = input_buf(0)[c][f];
            const float delayed = line[pos];
            line[pos] = x + delayed * n.feedback;
            pos = (pos + 1) % delay_frames;
            buf[self][c][f] = x * (1.0f - n.wet) + delayed * n.wet;
          }
        }
        break;
      }
    }
  }

  std::uint32_t sample_rate_;
  std::vector<AudioNode> nodes_;
  std::unordered_map<std::string, std::size_t> index_;
  std::string output_;
};

// Bridge to existing bus/voice mixer: caller owns clip
// storage (voice holds a non-owning pointer, same
// contract as AudioVoice everywhere else).
inline AudioVoice make_graph_voice(const std::string& id,
                                   const std::string& bus,
                                   const AudioClipData& clip, float gain,
                                   bool loop) {
  AudioVoice v;
  v.id = id;
  v.bus = bus;
  v.clip = &clip;
  v.gain = gain;
  v.loop = loop;
  return v;
}

}  // namespace wf::framework
