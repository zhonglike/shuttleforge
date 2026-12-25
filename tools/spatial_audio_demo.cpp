// Spatial audio offline evidence renderer (2026-12-25):
// node-graph synthesized source circling the listener,
// receding, then occluded; plus Schroeder reverb tails
// per preset with Schroeder RT60 measurement. Structural
// evidence only; listening verdict = owner, real device
// NOT_VERIFIED.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/framework/spatial_audio.h"

using namespace wf::framework;

namespace {
bool write_wav16(const std::string& path, const AudioClipData& clip) {
  std::FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  const std::uint32_t sr = clip.format.sample_rate;
  const std::uint16_t ch = static_cast<std::uint16_t>(clip.format.channels);
  const std::uint32_t data_bytes =
      static_cast<std::uint32_t>(clip.samples.size()) * 2;
  auto w32 = [&](std::uint32_t v) { std::fwrite(&v, 4, 1, f); };
  auto w16 = [&](std::uint16_t v) { std::fwrite(&v, 2, 1, f); };
  std::fwrite("RIFF", 1, 4, f); w32(36 + data_bytes);
  std::fwrite("WAVEfmt ", 1, 8, f); w32(16); w16(1); w16(ch);
  w32(sr); w32(sr * ch * 2); w16(ch * 2); w16(16);
  std::fwrite("data", 1, 4, f); w32(data_bytes);
  for (float s : clip.samples) {
    const float c = std::clamp(s, -1.0f, 1.0f);
    auto v = static_cast<std::int16_t>(c * 32767.0f);
    std::fwrite(&v, 2, 1, f);
  }
  std::fclose(f);
  return true;
}
double channel_energy(const std::vector<float>& interleaved, int channel,
                      std::size_t begin_frame, std::size_t end_frame) {
  double acc = 0;
  for (std::size_t f = begin_frame; f < end_frame; ++f) {
    const double s = interleaved[f * 2 + channel];
    acc += s * s;
  }
  return acc;
}
}  // namespace

int main(int argc, char** argv) {
  const std::string outdir = argc > 1 ? argv[1] : ".";
  const std::uint32_t sr = 48000;

  // Source: node graph two-oscillator tone (440 + 1320 Hz),
  // mono, looped by the spatializer feed below.
  AudioNodeGraph graph(sr);
  AudioNode osc1;
  osc1.id = "fund";
  osc1.type = AudioNodeType::Oscillator;
  osc1.channels = 1;
  osc1.frequency_hz = 440.0f;
  osc1.amplitude = 0.45f;
  AudioNode osc2 = osc1;
  osc2.id = "harm";
  osc2.frequency_hz = 1320.0f;
  osc2.amplitude = 0.2f;
  AudioNode mix;
  mix.id = "mix";
  mix.type = AudioNodeType::Mixer;
  mix.channels = 1;
  mix.inputs = {"fund", "harm"};
  if (!graph.add_node(osc1).ok() || !graph.add_node(osc2).ok() ||
      !graph.add_node(mix).ok() || !graph.set_output("mix").ok())
    return 1;
  auto source_clip = graph.render(sr);  // 1 s loop
  if (!source_clip.ok()) return 1;
  const std::vector<float>& loop = source_clip.value().samples;

  // 8 s trajectory, updated per 10 ms block:
  //  0-4 s circle radius 3 m (front -> right -> behind -> left)
  //  4-6 s front, recede 3 -> 15 m
  //  6-8 s front-left 3 m, occlusion ramps 0 -> 1 (opaque)
  const std::size_t total_frames = sr * 8;
  const std::size_t block = sr / 100;
  std::vector<float> out(total_frames * 2, 0.0f);
  SpatialVoiceProcessor proc(sr);
  for (std::size_t base = 0; base < total_frames; base += block) {
    const float t = float(base) / float(sr);
    SpatialRenderParams p;
    p.listener.position = {0, 0, 0};
    p.listener.forward = {0, 0, -1};
    p.listener.up = {0, 1, 0};
    if (t < 4.0f) {
      const float az = 2.0f * kPiF * t / 4.0f;  // +right first
      p.source.position = {3.0f * std::sin(az), 0, -3.0f * std::cos(az)};
    } else if (t < 6.0f) {
      const float d = 3.0f + 12.0f * (t - 4.0f) / 2.0f;
      p.source.position = {0, 0, -d};
    } else {
      p.source.position = {-2.12f, 0, -2.12f};  // front-left, 3 m
      p.occlusion.fraction = std::min(1.0f, (t - 6.0f) / 1.0f);
      p.occlusion.transmission = 0.0f;
    }
    std::vector<float> mono(block);
    for (std::size_t i = 0; i < block; ++i)
      mono[i] = loop[(base + i) % loop.size()];
    if (!proc.process(mono.data(), block, p, out.data() + base * 2).ok())
      return 1;
  }
  AudioClipData clip;
  clip.format = {sr, 2};
  clip.samples = out;
  if (!write_wav16(outdir + "/spatial_circle.wav", clip)) return 1;

  // Segment energy report (0.5 s windows at cardinal points).
  auto report = [&](const char* name, float t0, float t1) {
    const std::size_t b = static_cast<std::size_t>(t0 * sr);
    const std::size_t e = static_cast<std::size_t>(t1 * sr);
    const double l = channel_energy(out, 0, b, e);
    const double r = channel_energy(out, 1, b, e);
    std::printf("%-28s L=%.4f R=%.4f R/L=%.3f\n", name, l, r,
                l > 0 ? r / l : 0.0);
  };
  report("front 0.0-0.5s", 0.0f, 0.5f);
  report("right 0.75-1.25s", 0.75f, 1.25f);
  report("behind 1.75-2.25s", 1.75f, 2.25f);
  report("left 2.75-3.25s", 2.75f, 3.25f);
  report("front near 4.0-4.5s", 4.0f, 4.5f);
  report("front far 5.5-6.0s", 5.5f, 6.0f);
  report("front-left clear 6.0-6.3", 6.0f, 6.3f);
  report("front-left occluded 7.5-8", 7.5f, 8.0f);

  // Reverb tails: 50 ms noise burst, wet only, per preset.
  for (auto [preset, name] :
       {std::pair{ReverbPreset::Cabin, "cabin"},
        std::pair{ReverbPreset::Forest, "forest"},
        std::pair{ReverbPreset::Cave, "cave"},
        std::pair{ReverbPreset::Seaside, "seaside"}}) {
    ReverbProcessor reverb;
    ReverbParams params = reverb_preset(preset);
    const float preset_rt60 = params.rt60_s;
    params.dry = 0.0f;
    params.wet = 0.7f;  // headroom: wet-only burst peak stays < 1
    if (!reverb.configure(sr, params).ok()) return 1;
    const std::size_t frames = sr * 5;
    std::vector<float> in(frames, 0.0f);
    std::uint32_t state = 12345;
    for (std::size_t i = 0; i < sr / 20; ++i) {
      state = state * 1664525u + 1013904223u;
      in[i] = float(int32_t(state >> 9) & 0x7FFFFF) / 4194304.0f - 1.0f;
    }
    AudioClipData tail;
    tail.format = {sr, 2};
    tail.samples.assign(frames * 2, 0.0f);
    if (!reverb.process(in.data(), frames, tail.samples.data()).ok())
      return 1;
    if (!write_wav16(outdir + "/reverb_tail_" + name + ".wav", tail))
      return 1;
    std::vector<float> mono(frames);
    float peak = 0;
    for (std::size_t i = 0; i < frames; ++i) {
      mono[i] = 0.5f * (tail.samples[i * 2] + tail.samples[i * 2 + 1]);
      peak = std::max(peak, std::abs(tail.samples[i * 2]));
    }
    std::printf("reverb %-8s preset_rt60=%.2fs measured_rt60=%.2fs peak=%.4f\n",
                name, preset_rt60, estimate_rt60_schroeder_s(mono, sr), peak);
  }
  return 0;
}
