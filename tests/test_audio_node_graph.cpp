// Procedural audio node graph CPU reference tests
// (2026-12-25). Offline deterministic render only; real
// audio device output NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <vector>

#include "weftforge/framework/audio_node_graph.h"

using namespace wf;
using namespace wf::framework;

namespace {
AudioNode osc(const char* id, float freq, float amp = 1.0f) {
  AudioNode n;
  n.id = id;
  n.type = AudioNodeType::Oscillator;
  n.frequency_hz = freq;
  n.amplitude = amp;
  return n;
}
double rms(const std::vector<float>& s, std::size_t begin = 0) {
  double acc = 0;
  for (std::size_t i = begin; i < s.size(); ++i) acc += double(s[i]) * s[i];
  return std::sqrt(acc / double(s.size() - begin));
}
}  // namespace

TEST_CASE("node graph sine frequency and amplitude analytic", "[audionode]") {
  AudioNodeGraph g(48000);
  REQUIRE(g.add_node(osc("sine", 480.0f, 0.5f)).ok());
  REQUIRE(g.set_output("sine").ok());
  auto clip = g.render(4800);  // 0.1 s = exactly 48 cycles
  REQUIRE(clip.ok());
  REQUIRE(clip.value().format.channels == 1);
  // Analytic: peak = amplitude, RMS = amplitude/sqrt(2),
  // zero crossings = 2 per cycle.
  float peak = 0;
  int crossings = 0;
  const auto& s = clip.value().samples;
  for (std::size_t i = 0; i < s.size(); ++i) {
    peak = std::max(peak, std::abs(s[i]));
    if (i && ((s[i - 1] < 0 && s[i] >= 0) || (s[i - 1] >= 0 && s[i] < 0)))
      ++crossings;
  }
  REQUIRE(std::abs(peak - 0.5f) < 0.01f);
  REQUIRE(std::abs(rms(s) - 0.5 / std::sqrt(2.0)) < 0.005);
  REQUIRE(crossings >= 94);
  REQUIRE(crossings <= 98);
}

TEST_CASE("node graph filter attenuation and envelope shape", "[audionode]") {
  // 8 kHz sine through 500 Hz lowpass: strong attenuation.
  AudioNodeGraph g(48000);
  REQUIRE(g.add_node(osc("hi", 8000.0f)).ok());
  AudioNode lp;
  lp.id = "lp";
  lp.type = AudioNodeType::BiquadFilter;
  lp.inputs = {"hi"};
  lp.cutoff_hz = 500.0f;
  REQUIRE(g.add_node(lp).ok());
  REQUIRE(g.set_output("lp").ok());
  auto clip = g.render(48000);
  REQUIRE(clip.ok());
  // Skip filter transient (first 0.1 s).
  REQUIRE(rms(clip.value().samples, 4800) < 0.02);  // input RMS 0.707

  // Envelope: attack 0.1 to peak, sustain 0.5, release to 0.
  AudioNodeGraph g2(48000);
  AudioNode dc = osc("dc", 10.0f);
  dc.waveform = Waveform::Square;  // +1 for first half cycle (0.05 s)...
  dc.frequency_hz = 1.0f;          // +1 for 0.5 s, enough for probe
  REQUIRE(g2.add_node(dc).ok());
  AudioNode env;
  env.id = "env";
  env.type = AudioNodeType::Envelope;
  env.inputs = {"dc"};
  env.attack_s = 0.1f;
  env.decay_s = 0.1f;
  env.sustain = 0.5f;
  env.gate_s = 0.1f;
  env.release_s = 0.1f;
  REQUIRE(g2.add_node(env).ok());
  REQUIRE(g2.set_output("env").ok());
  auto c2 = g2.render(48000);
  REQUIRE(c2.ok());
  const auto& s = c2.value().samples;
  auto at = [&](float t) { return s[std::size_t(t * 48000)]; };
  REQUIRE(std::abs(at(0.05f) - 0.5f) < 0.02f);   // mid-attack
  REQUIRE(std::abs(at(0.1f) - 1.0f) < 0.02f);    // attack peak
  REQUIRE(std::abs(at(0.25f) - 0.5f) < 0.02f);   // sustain
  REQUIRE(std::abs(at(0.35f) - 0.25f) < 0.02f);  // mid-release
  REQUIRE(std::abs(at(0.45f)) < 0.02f);          // released
}

TEST_CASE("node graph validation named rejects", "[audionode]") {
  {  // cycle
    AudioNodeGraph g;
    AudioNode a; a.id = "a"; a.type = AudioNodeType::Gain; a.inputs = {"b"};
    AudioNode b; b.id = "b"; b.type = AudioNodeType::Gain; b.inputs = {"a"};
    REQUIRE(g.add_node(a).ok());
    REQUIRE(g.add_node(b).ok());
    REQUIRE(g.set_output("a").ok());
    auto s = g.validate();
    REQUIRE(!s.ok());
    REQUIRE(s.error().message.find("cycle") != std::string::npos);
  }
  {  // unknown input
    AudioNodeGraph g;
    AudioNode a; a.id = "a"; a.type = AudioNodeType::Gain; a.inputs = {"nope"};
    REQUIRE(g.add_node(a).ok());
    REQUIRE(g.set_output("a").ok());
    REQUIRE(!g.validate().ok());
  }
  {  // channel mismatch: stereo source into mono gain
    AudioNodeGraph g;
    AudioNode src = osc("src", 440.0f);
    src.channels = 2;
    REQUIRE(g.add_node(src).ok());
    AudioNode a; a.id = "a"; a.type = AudioNodeType::Gain; a.inputs = {"src"};
    REQUIRE(g.add_node(a).ok());
    REQUIRE(g.set_output("a").ok());
    auto s = g.validate();
    REQUIRE(!s.ok());
    REQUIRE(s.error().message.find("channel mismatch") != std::string::npos);
  }
  {  // duplicate id, bad params
    AudioNodeGraph g;
    REQUIRE(g.add_node(osc("x", 440.0f)).ok());
    REQUIRE(!g.add_node(osc("x", 440.0f)).ok());
    AudioNodeGraph g2;
    REQUIRE(g2.add_node(osc("x", 30000.0f)).ok());  // above Nyquist
    REQUIRE(g2.set_output("x").ok());
    REQUIRE(!g2.validate().ok());
    AudioNodeGraph g3;
    REQUIRE(g3.add_node(osc("x", 440.0f)).ok());
    AudioNode d; d.id = "d"; d.type = AudioNodeType::Delay;
    d.inputs = {"x"}; d.feedback = 1.0f;  // unstable
    REQUIRE(g3.add_node(d).ok());
    REQUIRE(g3.set_output("d").ok());
    REQUIRE(!g3.validate().ok());
  }
}

TEST_CASE("node graph deterministic double render and automation",
          "[audionode]") {
  auto build = [] {
    AudioNodeGraph g(48000);
    AudioNode noise;
    noise.id = "noise";
    noise.type = AudioNodeType::Noise;
    noise.noise_color = NoiseColor::Pink;
    noise.seed = 42;
    noise.amplitude = 0.8f;
    noise.automation_target = AutomationTarget::Gain;
    noise.automation.points = {{0.0f, 0.0f}, {0.5f, 1.0f}, {1.0f, 0.2f}};
    g.add_node(noise);
    AudioNode lp;
    lp.id = "lp";
    lp.type = AudioNodeType::BiquadFilter;
    lp.inputs = {"noise"};
    lp.cutoff_hz = 800.0f;
    lp.automation_target = AutomationTarget::Cutoff;
    lp.automation.points = {{0.0f, 0.5f}, {1.0f, 2.0f}};
    g.add_node(lp);
    AudioNode dly;
    dly.id = "dly";
    dly.type = AudioNodeType::Delay;
    dly.inputs = {"lp"};
    dly.delay_s = 0.18f;
    dly.feedback = 0.35f;
    dly.wet = 0.3f;
    g.add_node(dly);
    g.set_output("dly");
    return g;
  };
  auto c1 = build().render(48000);
  auto c2 = build().render(48000);
  REQUIRE(c1.ok());
  REQUIRE(c2.ok());
  REQUIRE(c1.value().samples == c2.value().samples);  // bit-identical
  // Automation: starts silent, audible mid-render.
  REQUIRE(std::abs(c1.value().samples[0]) < 1e-6f);
  REQUIRE(rms(c1.value().samples, 24000) > 0.01);
  // Voice bridge carries clip pointer + bus name.
  AudioVoice v = make_graph_voice("wind", "ambience", c1.value(), 0.8f, true);
  REQUIRE(v.clip == &c1.value());
  REQUIRE(v.bus == "ambience");
  REQUIRE(v.loop);
}
