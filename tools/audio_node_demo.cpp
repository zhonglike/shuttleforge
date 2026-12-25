// Node-graph procedural ambience demo renderer
// (2026-12-25): wind + campfire crackle synthesized
// purely from AudioNodeGraph nodes, offline WAV out.
// Structural evidence only; listening verdict = owner.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/framework/audio_node_graph.h"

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
void stats(const char* name, const AudioClipData& clip) {
  double acc = 0;
  float peak = 0;
  for (float s : clip.samples) {
    acc += double(s) * s;
    peak = std::max(peak, std::abs(s));
  }
  const double rms = std::sqrt(acc / clip.samples.size());
  std::printf("%s frames=%zu ch=%u peak=%.4f rms=%.4f (%.1f dBFS)\n", name,
              clip.frame_count(), clip.format.channels, peak, rms,
              20.0 * std::log10(rms));
}
AudioNode node(const char* id, AudioNodeType type,
               std::vector<std::string> inputs, std::uint32_t ch = 2) {
  AudioNode n;
  n.id = id;
  n.type = type;
  n.inputs = std::move(inputs);
  n.channels = ch;
  return n;
}
}  // namespace

int main(int argc, char** argv) {
  const std::string outdir = argc > 1 ? argv[1] : ".";
  constexpr std::uint32_t kSr = 48000;
  constexpr std::size_t kFrames = kSr * 6;  // 6 s

  // Wind: pink noise -> lowpass (cutoff automation swell)
  // -> gain automation gusts.
  {
    AudioNodeGraph g(kSr);
    AudioNode noise = node("noise", AudioNodeType::Noise, {});
    noise.noise_color = NoiseColor::Pink;
    noise.seed = 20261225;
    noise.amplitude = 1.6f;
    g.add_node(noise);
    AudioNode lp = node("lp", AudioNodeType::BiquadFilter, {"noise"});
    lp.cutoff_hz = 420.0f;
    lp.q = 0.9f;
    lp.automation_target = AutomationTarget::Cutoff;
    lp.automation.points = {{0, 0.6f}, {1.8f, 1.7f}, {3.4f, 0.8f},
                            {4.8f, 2.0f}, {6.0f, 0.7f}};
    g.add_node(lp);
    AudioNode gain = node("gain", AudioNodeType::Gain, {"lp"});
    gain.gain = 0.38f;
    gain.automation_target = AutomationTarget::Gain;
    gain.automation.points = {{0, 0.35f}, {1.8f, 1.0f}, {3.4f, 0.5f},
                              {4.8f, 1.0f}, {6.0f, 0.4f}};
    g.add_node(gain);
    g.set_output("gain");
    auto clip = g.render(kFrames);
    if (!clip.ok()) { std::printf("wind render failed\n"); return 1; }
    stats("wind", clip.value());
    if (!write_wav16(outdir + "/wind_nodegraph.wav", clip.value())) return 1;
  }

  // Campfire: brown-noise rumble lowpass + white-noise
  // crackle highpass gated by a deterministic spike
  // automation curve, mixed.
  {
    AudioNodeGraph g(kSr);
    AudioNode brown = node("brown", AudioNodeType::Noise, {});
    brown.noise_color = NoiseColor::Brown;
    brown.seed = 777;
    brown.amplitude = 0.9f;
    g.add_node(brown);
    AudioNode rumble = node("rumble", AudioNodeType::BiquadFilter, {"brown"});
    rumble.cutoff_hz = 240.0f;
    g.add_node(rumble);
    AudioNode white = node("white", AudioNodeType::Noise, {});
    white.noise_color = NoiseColor::White;
    white.seed = 31337;
    white.amplitude = 1.0f;
    g.add_node(white);
    AudioNode hp = node("hp", AudioNodeType::BiquadFilter, {"white"});
    hp.filter_mode = FilterMode::Highpass;
    hp.cutoff_hz = 1800.0f;
    g.add_node(hp);
    AudioNode crackle = node("crackle", AudioNodeType::Gain, {"hp"});
    crackle.gain = 0.9f;
    crackle.automation_target = AutomationTarget::Gain;
    // Deterministic pseudo-random spike train (splitmix).
    std::uint64_t state = 0xC0FFEE;
    auto rnd = [&] {
      std::uint64_t z = (state += 0x9E3779B97F4A7C15ull);
      z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
      z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
      return double((z ^ (z >> 31)) >> 40) / 16777216.0;
    };
    crackle.automation.points.push_back({0.0f, 0.02f});
    float t = 0.05f;
    while (t < 5.9f) {
      const float amp = 0.25f + 0.75f * static_cast<float>(rnd() * rnd());
      crackle.automation.points.push_back({t, 0.02f});
      crackle.automation.points.push_back({t + 0.004f, amp});
      crackle.automation.points.push_back({t + 0.03f, 0.02f});
      t += 0.04f + 0.22f * static_cast<float>(rnd());
    }
    crackle.automation.points.push_back({6.0f, 0.02f});
    g.add_node(crackle);
    AudioNode mix = node("mix", AudioNodeType::Mixer, {"rumble", "crackle"});
    mix.input_gains = {0.8f, 0.7f};
    mix.gain = 0.8f;
    g.add_node(mix);
    g.set_output("mix");
    auto clip = g.render(kFrames);
    if (!clip.ok()) { std::printf("campfire render failed\n"); return 1; }
    stats("campfire", clip.value());
    if (!write_wav16(outdir + "/campfire_nodegraph.wav", clip.value()))
      return 1;
  }
  std::printf("AUDIO_NODE_DEMO_OK\n");
  return 0;
}
