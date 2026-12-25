// Advanced spatial audio offline evidence renderer
// (2026-12-25, owner request after listening to
// spatial_circle.wav: channel check, "8D", 360, Dolby).
//
// Honest caliber: everything here is Shuttleforge's own
// approximation -- equal-power pan + Woodworth ITD /
// analytic ILD procedural HRTF + head-shadow / pinna
// spectral-coloring approximations + Schroeder reverb.
// It is NOT "8D" branded processing, NOT Dolby / Dolby
// Atmos certified, and NOT a measured HRTF dataset.
// "Object" rendering is a simplified VBAP-style speaker
// gain law over a 7.1.4 layout with a binaural downmix.
// Listening verdict = owner; real device NOT_VERIFIED.
//
// Sources are node-graph synthesized (oscillators / pink
// noise). No voice: left/right are distinguished by pitch
// (left 660 Hz, right 880 Hz, center 550 Hz).
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/framework/spatial_audio.h"

using namespace wf::framework;

namespace {
constexpr std::uint32_t kSr = 48000;
int g_failures = 0;
int g_checks = 0;
void check(bool ok, const std::string& what) {
  ++g_checks;
  if (!ok) {
    ++g_failures;
    std::printf("FAIL %s\n", what.c_str());
  }
}

bool write_wav16(const std::string& path, const std::vector<float>& samples,
                 std::uint16_t channels) {
  std::FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  const std::uint32_t data_bytes =
      static_cast<std::uint32_t>(samples.size()) * 2;
  auto w32 = [&](std::uint32_t v) { std::fwrite(&v, 4, 1, f); };
  auto w16 = [&](std::uint16_t v) { std::fwrite(&v, 2, 1, f); };
  std::fwrite("RIFF", 1, 4, f); w32(36 + data_bytes);
  std::fwrite("WAVEfmt ", 1, 8, f); w32(16); w16(1); w16(channels);
  w32(kSr); w32(kSr * channels * 2); w16(channels * 2); w16(16);
  std::fwrite("data", 1, 4, f); w32(data_bytes);
  for (float s : samples) {
    const float c = std::clamp(s, -1.0f, 1.0f);
    auto v = static_cast<std::int16_t>(c * 32767.0f);
    std::fwrite(&v, 2, 1, f);
  }
  std::fclose(f);
  return true;
}

// Peak-normalize down to 0.89 only when needed; returns
// the peak after scaling. Never boosts quiet renders.
float limit_peak(std::vector<float>* samples) {
  float peak = 0;
  for (float s : *samples) peak = std::max(peak, std::abs(s));
  if (peak > 0.89f) {
    const float g = 0.89f / peak;
    for (float& s : *samples) s *= g;
    peak = 0.89f;
  }
  return peak;
}

// Node-graph tone: fundamental + soft harmonic, 1 s.
std::vector<float> node_tone(float freq_hz, float amp = 0.5f) {
  AudioNodeGraph graph(kSr);
  AudioNode osc;
  osc.id = "fund";
  osc.type = AudioNodeType::Oscillator;
  osc.channels = 1;
  osc.frequency_hz = freq_hz;
  osc.amplitude = amp;
  AudioNode harm = osc;
  harm.id = "harm";
  harm.frequency_hz = freq_hz * 2.0f;
  harm.amplitude = amp * 0.35f;
  AudioNode mix;
  mix.id = "mix";
  mix.type = AudioNodeType::Mixer;
  mix.channels = 1;
  mix.inputs = {"fund", "harm"};
  if (!graph.add_node(osc).ok() || !graph.add_node(harm).ok() ||
      !graph.add_node(mix).ok() || !graph.set_output("mix").ok())
    return {};
  auto clip = graph.render(kSr);
  if (!clip.ok()) return {};
  return clip.value().samples;
}

// Node-graph pink noise, `seconds` long.
std::vector<float> node_pink(float seconds, std::uint64_t seed,
                             float amp = 0.6f) {
  AudioNodeGraph graph(kSr);
  AudioNode noise;
  noise.id = "noise";
  noise.type = AudioNodeType::Noise;
  noise.channels = 1;
  noise.noise_color = NoiseColor::Pink;
  noise.amplitude = amp;
  noise.seed = seed;
  if (!graph.add_node(noise).ok() || !graph.set_output("noise").ok())
    return {};
  auto clip = graph.render(static_cast<std::size_t>(seconds * kSr));
  if (!clip.ok()) return {};
  return clip.value().samples;
}

void add_tone_burst(std::vector<float>* stereo, float t0, float dur,
                    const std::vector<float>& tone, float gain_l,
                    float gain_r) {
  const std::size_t begin = static_cast<std::size_t>(t0 * kSr);
  const std::size_t frames = static_cast<std::size_t>(dur * kSr);
  const std::size_t fade = kSr / 50;  // 20 ms
  for (std::size_t i = 0; i < frames; ++i) {
    const std::size_t f = begin + i;
    if (f * 2 + 1 >= stereo->size() || tone.empty()) break;
    float env = 1.0f;
    if (i < fade) env = float(i) / float(fade);
    if (i + fade > frames) env = float(frames - i) / float(fade);
    const float s = tone[i % tone.size()] * env;
    (*stereo)[f * 2] += s * gain_l;
    (*stereo)[f * 2 + 1] += s * gain_r;
  }
}

double channel_energy(const std::vector<float>& interleaved, int channels,
                      int channel, float t0, float t1) {
  const std::size_t b = static_cast<std::size_t>(t0 * kSr);
  const std::size_t e = static_cast<std::size_t>(t1 * kSr);
  double acc = 0;
  for (std::size_t f = b; f < e && f * channels + channel < interleaved.size();
       ++f) {
    const double s = interleaved[f * channels + channel];
    acc += s * s;
  }
  return acc;
}
double ratio_db(double a, double b) {  // 10log10(a/b), capped
  if (a <= 0) return -99.0;
  if (b <= 0) return 99.0;
  return std::clamp(10.0 * std::log10(a / b), -99.0, 99.0);
}

// Spectral centroid of a mono mixdown window (4096 FFT).
double spectral_centroid_hz(const std::vector<float>& stereo, float t0,
                            float t1) {
  constexpr std::size_t kN = 4096;
  std::vector<std::complex<double>> x(kN);
  const std::size_t begin = static_cast<std::size_t>(t0 * kSr);
  const std::size_t avail =
      std::min<std::size_t>(static_cast<std::size_t>((t1 - t0) * kSr), kN);
  for (std::size_t i = 0; i < avail; ++i) {
    const std::size_t f = begin + i;
    if (f * 2 + 1 >= stereo.size()) break;
    const double w = 0.5 - 0.5 * std::cos(2.0 * M_PI * i / (kN - 1));
    x[i] = 0.5 * (stereo[f * 2] + stereo[f * 2 + 1]) * w;
  }
  for (std::size_t i = 1, j = 0; i < kN; ++i) {  // bit reversal
    std::size_t bit = kN >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) std::swap(x[i], x[j]);
  }
  for (std::size_t len = 2; len <= kN; len <<= 1) {
    const double ang = -2.0 * M_PI / double(len);
    const std::complex<double> wn(std::cos(ang), std::sin(ang));
    for (std::size_t i = 0; i < kN; i += len) {
      std::complex<double> w(1, 0);
      for (std::size_t j = 0; j < len / 2; ++j) {
        const auto u = x[i + j];
        const auto v = x[i + j + len / 2] * w;
        x[i + j] = u + v;
        x[i + j + len / 2] = u - v;
        w *= wn;
      }
    }
  }
  double num = 0, den = 0;
  for (std::size_t i = 1; i < kN / 2; ++i) {
    const double mag = std::abs(x[i]);
    num += mag * double(i) * kSr / kN;
    den += mag;
  }
  return den > 0 ? num / den : 0.0;
}

// RBJ notch, used as pinna-notch approximation behind.
struct Notch {
  double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
  double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  void set(double freq_hz, double q) {
    const double w = 2.0 * M_PI * freq_hz / kSr;
    const double alpha = std::sin(w) / (2.0 * q);
    const double a0 = 1.0 + alpha;
    b0 = 1.0 / a0;
    b1 = -2.0 * std::cos(w) / a0;
    b2 = 1.0 / a0;
    a1 = -2.0 * std::cos(w) / a0;
    a2 = (1.0 - alpha) / a0;
  }
  float process(float x) {
    const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
    x2 = x1; x1 = x; y2 = y1; y1 = y;
    return float(y);
  }
};

SpatialRenderParams params_at(float azimuth_rad, float elevation_rad,
                              float distance_m) {
  SpatialRenderParams p;
  p.listener.position = {0, 0, 0};
  p.listener.forward = {0, 0, -1};
  p.listener.up = {0, 1, 0};
  const float ce = std::cos(elevation_rad);
  p.source.position = {distance_m * ce * std::sin(azimuth_rad),
                       distance_m * std::sin(elevation_rad),
                       -distance_m * ce * std::cos(azimuth_rad)};
  p.attenuation.min_distance_m = 3.0f;  // unity at demo distance
  p.gain = 1.4f;
  return p;
}
}  // namespace

int main(int argc, char** argv) {
  const std::string outdir = argc > 1 ? argv[1] : ".";

  // ---------- 1. Left/right channel check ----------
  // Left 660 Hz x2, right 880 Hz x2, center 550 Hz x1,
  // then L/R/L/R alternation. Direct channel placement:
  // this verifies the playback chain, not spatialization.
  {
    std::vector<float> out(std::size_t(7.2f * kSr) * 2, 0.0f);
    const auto left_tone = node_tone(660.0f);
    const auto right_tone = node_tone(880.0f);
    const auto center_tone = node_tone(550.0f);
    check(!left_tone.empty() && !right_tone.empty() && !center_tone.empty(),
          "channel-check sources rendered");
    add_tone_burst(&out, 0.0f, 0.8f, left_tone, 1, 0);
    add_tone_burst(&out, 1.0f, 0.8f, left_tone, 1, 0);
    add_tone_burst(&out, 2.0f, 0.8f, right_tone, 0, 1);
    add_tone_burst(&out, 3.0f, 0.8f, right_tone, 0, 1);
    add_tone_burst(&out, 4.0f, 0.8f, center_tone, 0.7071f, 0.7071f);
    add_tone_burst(&out, 5.0f, 0.4f, left_tone, 1, 0);
    add_tone_burst(&out, 5.5f, 0.4f, right_tone, 0, 1);
    add_tone_burst(&out, 6.0f, 0.4f, left_tone, 1, 0);
    add_tone_burst(&out, 6.5f, 0.4f, right_tone, 0, 1);
    const float peak = limit_peak(&out);
    const double l_iso = ratio_db(channel_energy(out, 2, 0, 0.1f, 0.7f),
                                  channel_energy(out, 2, 1, 0.1f, 0.7f));
    const double r_iso = ratio_db(channel_energy(out, 2, 1, 2.1f, 2.7f),
                                  channel_energy(out, 2, 0, 2.1f, 2.7f));
    const double center = ratio_db(channel_energy(out, 2, 0, 4.1f, 4.7f),
                                   channel_energy(out, 2, 1, 4.1f, 4.7f));
    std::printf("[channel] left isolation %.1f dB, right isolation %.1f dB, "
                "center L/R %.2f dB, peak %.3f\n",
                l_iso, r_iso, center, peak);
    check(l_iso > 20.0, "left isolation > 20 dB");
    check(r_iso > 20.0, "right isolation > 20 dB");
    check(std::abs(center) < 0.5, "center balanced");
    check(peak <= 0.891f && peak > 0.3f, "channel peak sane");
    check(write_wav16(outdir + "/channel_check.wav", out, 2),
          "write channel_check.wav");
  }

  // ---------- 2. 8D-style rotation ----------
  // Pentatonic phrase circling the head twice in 12 s.
  // ITD/ILD/head-shadow from the procedural HRTF approx;
  // reverb send rises while the source is behind.
  {
    const float seconds = 12.0f;
    std::vector<float> out(std::size_t(seconds * kSr) * 2, 0.0f);
    const float notes[] = {523.25f, 587.33f, 659.25f, 783.99f,
                           880.0f,  783.99f, 659.25f, 587.33f};
    std::vector<std::vector<float>> tones;
    for (float n : notes) tones.push_back(node_tone(n, 0.42f));
    SpatialVoiceProcessor proc(kSr);
    ReverbProcessor reverb;
    ReverbParams rp = reverb_preset(ReverbPreset::Forest);
    rp.dry = 0.0f;
    rp.wet = 0.5f;
    check(reverb.configure(kSr, rp).ok(), "8d reverb configure");
    const std::size_t block = kSr / 100;  // 10 ms
    const std::size_t total = std::size_t(seconds * kSr);
    for (std::size_t base = 0; base < total; base += block) {
      const float t = float(base) / kSr;
      const float az = 2.0f * kPiF * t / 6.0f;  // 2 circles / 12 s
      std::vector<float> mono(block);
      const auto& tone = tones[std::size_t(t / 0.5f) % tones.size()];
      const float note_pos = std::fmod(t, 0.5f);
      const float env = std::min(1.0f, note_pos / 0.03f) *
                        std::min(1.0f, (0.5f - note_pos) / 0.08f);
      for (std::size_t i = 0; i < block; ++i)
        mono[i] = tone[(base + i) % tone.size()] * env;
      auto p = params_at(az, 0.12f * std::sin(az * 2.0f), 2.5f);
      check(proc.process(mono.data(), block, p, out.data() + base * 2).ok(),
            "8d spatial process");
      const float behind = 0.5f - 0.5f * std::cos(az);  // 0 front, 1 back
      std::vector<float> send(block);
      for (std::size_t i = 0; i < block; ++i)
        send[i] = mono[i] * (0.10f + 0.45f * behind);
      check(reverb.process(send.data(), block, out.data() + base * 2).ok(),
            "8d reverb process");
    }
    const float peak = limit_peak(&out);
    auto rl = [&](float t0, float t1) {
      return channel_energy(out, 2, 1, t0, t1) /
             std::max(1e-12, channel_energy(out, 2, 0, t0, t1));
    };
    // Right crossings at 1.5 s / 7.5 s, left at 4.5 / 10.5.
    const double r1 = rl(1.1f, 1.9f), l1 = rl(4.1f, 4.9f);
    const double r2 = rl(7.1f, 7.9f), l2 = rl(10.1f, 10.9f);
    std::printf("[8d] R/L right1=%.2f left1=%.2f right2=%.2f left2=%.2f "
                "peak=%.3f\n",
                r1, l1, r2, l2, peak);
    check(r1 > 1.4 && r2 > 1.4, "8d right crossings R-dominant");
    check(l1 < 0.72 && l2 < 0.72, "8d left crossings L-dominant");
    check(peak <= 0.891f && peak > 0.3f, "8d peak sane");
    check(write_wav16(outdir + "/rotation_8d_style.wav", out, 2),
          "write rotation_8d_style.wav");
  }

  // ---------- 3. 360: six directions ----------
  // Front/right/back/left/up/down, 1.6 s each + 0.2 s
  // gaps. Front/back and elevation cues are spectral
  // coloring approximations (back: lowpass + 7 kHz pinna
  // notch; up: brighter tilt; down: darker tilt), NOT
  // true localization. Source: pink noise + soft tone so
  // the coloring is audible and measurable.
  {
    struct Dir { const char* name; float az_deg, el_deg, cutoff; };
    const Dir dirs[] = {{"front", 0, 0, 16000},   {"right", 90, 0, 16000},
                        {"back", 180, 0, 3200},   {"left", -90, 0, 16000},
                        {"up", 0, 75, 18000},     {"down", 0, -60, 2400}};
    const float seg = 1.6f, gap = 0.2f;
    const float seconds = 6 * (seg + gap);
    std::vector<float> out(std::size_t(seconds * kSr) * 2, 0.0f);
    const auto pink = node_pink(seg, 777, 0.55f);
    const auto tone = node_tone(440.0f, 0.18f);
    check(!pink.empty() && !tone.empty(), "360 sources rendered");
    for (int d = 0; d < 6; ++d) {
      const float t0 = d * (seg + gap);
      const std::size_t begin = std::size_t(t0 * kSr);
      const std::size_t frames = std::size_t(seg * kSr);
      std::vector<float> mono(frames);
      for (std::size_t i = 0; i < frames; ++i) {
        const float fade = std::min(1.0f, float(i) / (0.05f * kSr)) *
                           std::min(1.0f, float(frames - i) / (0.05f * kSr));
        mono[i] = (pink[i % pink.size()] + tone[i % tone.size()]) * fade;
      }
      SpatialVoiceProcessor proc(kSr);
      auto p = params_at(dirs[d].az_deg * kPiF / 180.0f,
                         dirs[d].el_deg * kPiF / 180.0f, 3.0f);
      const std::size_t block = kSr / 100;
      for (std::size_t base = 0; base < frames; base += block) {
        const std::size_t n = std::min(block, frames - base);
        check(proc.process(mono.data() + base, n, p,
                           out.data() + (begin + base) * 2)
                  .ok(),
              "360 spatial process");
      }
      // Direction spectral coloring, both ears.
      OnePoleLowpass lp[2];
      lp[0].set_cutoff(dirs[d].cutoff, float(kSr));
      lp[1].set_cutoff(dirs[d].cutoff, float(kSr));
      Notch notch[2];
      notch[0].set(7000.0, 2.0);
      notch[1].set(7000.0, 2.0);
      const bool is_back = d == 2;
      const bool is_up = d == 4;
      OnePoleLowpass tilt_lp[2];
      tilt_lp[0].set_cutoff(3000.0f, float(kSr));
      tilt_lp[1].set_cutoff(3000.0f, float(kSr));
      for (std::size_t i = 0; i < frames; ++i) {
        for (int ear = 0; ear < 2; ++ear) {
          float& s = out[(begin + i) * 2 + ear];
          s = lp[ear].process(s);
          if (is_back) s = notch[ear].process(s);
          if (is_up) s += 0.7f * (s - tilt_lp[ear].process(s));  // brighten
        }
      }
    }
    const float peak = limit_peak(&out);
    double centroid[6];
    for (int d = 0; d < 6; ++d) {
      const float t0 = d * (seg + gap) + 0.3f;
      centroid[d] = spectral_centroid_hz(out, t0, t0 + 0.9f);
      const double l = channel_energy(out, 2, 0, t0, t0 + 0.9f);
      const double r = channel_energy(out, 2, 1, t0, t0 + 0.9f);
      std::printf("[360] %-5s centroid=%.0f Hz R/L=%.2f\n", dirs[d].name,
                  centroid[d], r / std::max(1e-12, l));
    }
    std::printf("[360] peak=%.3f\n", peak);
    check(centroid[2] < centroid[0] * 0.75, "360 back darker than front");
    check(centroid[4] > centroid[5] * 1.3, "360 up brighter than down");
    const double right_rl =
        channel_energy(out, 2, 1, 1 * (seg + gap) + 0.3f,
                       1 * (seg + gap) + 1.2f) /
        channel_energy(out, 2, 0, 1 * (seg + gap) + 0.3f,
                       1 * (seg + gap) + 1.2f);
    const double left_rl =
        channel_energy(out, 2, 1, 3 * (seg + gap) + 0.3f,
                       3 * (seg + gap) + 1.2f) /
        channel_energy(out, 2, 0, 3 * (seg + gap) + 0.3f,
                       3 * (seg + gap) + 1.2f);
    check(right_rl > 1.4, "360 right R-dominant");
    check(left_rl < 0.72, "360 left L-dominant");
    check(peak <= 0.891f && peak > 0.3f, "360 peak sane");
    check(write_wav16(outdir + "/spatial_360.wav", out, 2),
          "write spatial_360.wav");
  }

  // ---------- 4. Object-style 7.1.4 -> binaural + 7.1 ----------
  // Simplified VBAP: speaker gain = max(0, dot)^1.5,
  // power-normalized. Binaural downmix renders each of
  // the 12 speakers as a virtual source (procedural HRTF
  // approx gains + ITD + ear lowpass). The 7.1 file folds
  // height speakers into ear-level at 0.6 gain.
  // Segments (4 s each): helicopter circling overhead,
  // enveloping rain, center dialogue tone phrase.
  {
    struct Speaker { const char* name; float az_deg, el_deg; int wav71; };
    // wav71: index in FL FR FC LFE BL BR SL SR, -1 = height (folded)
    const Speaker speakers[] = {
        {"L", -30, 0, 0},   {"R", 30, 0, 1},    {"C", 0, 0, 2},
        {"Ls", -110, 0, 6}, {"Rs", 110, 0, 7},  {"Lrs", -150, 0, 4},
        {"Rrs", 150, 0, 5}, {"Ltf", -30, 45, -1}, {"Rtf", 30, 45, -1},
        {"Ltr", -150, 45, -1}, {"Rtr", 150, 45, -1},
    };
    constexpr int kSpeakers = 11;  // + LFE handled separately
    auto speaker_dir = [&](const Speaker& s) {
      const float az = s.az_deg * kPiF / 180.0f;
      const float el = s.el_deg * kPiF / 180.0f;
      return AudioVec3{std::cos(el) * std::sin(az), std::sin(el),
                       -std::cos(el) * std::cos(az)};
    };
    auto vbap_gains = [&](float az_deg, float el_deg) {
      const float az = az_deg * kPiF / 180.0f;
      const float el = el_deg * kPiF / 180.0f;
      const AudioVec3 dir{std::cos(el) * std::sin(az), std::sin(el),
                          -std::cos(el) * std::cos(az)};
      std::array<float, kSpeakers> g{};
      float power = 0;
      for (int i = 0; i < kSpeakers; ++i) {
        const float d = std::max(0.0f, audio_dot(dir, speaker_dir(speakers[i])));
        g[i] = std::pow(d, 1.5f);
        power += g[i] * g[i];
      }
      const float norm = power > 0 ? 1.0f / std::sqrt(power) : 0.0f;
      for (float& v : g) v *= norm;
      return g;
    };

    const float seconds = 12.0f;
    const std::size_t total = std::size_t(seconds * kSr);
    std::vector<float> binaural(total * 2, 0.0f);
    std::vector<float> wav71(total * 8, 0.0f);

    // Per-speaker binaural render state.
    struct EarState {
      OnePoleLowpass lp[2];
      FractionalDelay delay[2]{FractionalDelay(256), FractionalDelay(256)};
      float gain[2] = {0, 0};
      float delay_samples[2] = {0, 0};
    };
    std::array<EarState, kSpeakers> ears;
    for (int i = 0; i < kSpeakers; ++i) {
      const auto coeffs = hrtf_approx_coeffs(
          speakers[i].az_deg * kPiF / 180.0f,
          speakers[i].el_deg * kPiF / 180.0f);
      ears[i].gain[0] = coeffs.gain_left;
      ears[i].gain[1] = coeffs.gain_right;
      ears[i].lp[0].set_cutoff(coeffs.lowpass_hz_left, float(kSr));
      ears[i].lp[1].set_cutoff(coeffs.lowpass_hz_right, float(kSr));
      ears[i].delay_samples[0] = coeffs.delay_s_left * kSr;
      ears[i].delay_samples[1] = coeffs.delay_s_right * kSr;
    }
    // Height speakers get extra brightness tilt in binaural.
    auto render_object_sample = [&](std::size_t frame, float sample,
                                    const std::array<float, kSpeakers>& g,
                                    float lfe_gain) {
      for (int i = 0; i < kSpeakers; ++i) {
        if (g[i] <= 0.0f) continue;
        const float s = sample * g[i];
        for (int ear = 0; ear < 2; ++ear) {
          float v = ears[i].lp[ear].process(s * ears[i].gain[ear]);
          v = ears[i].delay[ear].process(v, ears[i].delay_samples[ear]);
          binaural[frame * 2 + ear] += v;
        }
        if (speakers[i].wav71 >= 0) {
          wav71[frame * 8 + speakers[i].wav71] += s;
        } else {
          // Fold height into nearest ear-level pair member.
          const int fold = speakers[i].az_deg < 0
                               ? (std::abs(speakers[i].az_deg) < 90 ? 0 : 4)
                               : (std::abs(speakers[i].az_deg) < 90 ? 1 : 5);
          wav71[frame * 8 + fold] += s * 0.6f;
        }
      }
      wav71[frame * 8 + 3] += sample * lfe_gain;  // LFE
      binaural[frame * 2] += sample * lfe_gain * 0.5f;
      binaural[frame * 2 + 1] += sample * lfe_gain * 0.5f;
    };

    // Segment A 0-4 s: helicopter overhead circle.
    // Rotor: pink noise amplitude-modulated at 11 Hz +
    // 82 Hz tone, node-graph sources.
    {
      const auto pink = node_pink(4.0f, 4242, 0.8f);
      const auto tone = node_tone(82.0f, 0.35f);
      check(!pink.empty() && !tone.empty(), "object heli sources");
      for (std::size_t f = 0; f < std::size_t(4.0f * kSr); ++f) {
        const float t = float(f) / kSr;
        const float am = 0.55f + 0.45f * std::sin(2.0f * kPiF * 11.0f * t);
        const float fade = std::min(1.0f, t / 0.2f) *
                           std::min(1.0f, (4.0f - t) / 0.2f);
        const float s = (pink[f % pink.size()] * am +
                         tone[f % tone.size()]) *
                        fade * 0.8f;
        const float az = 360.0f * t / 4.0f;
        render_object_sample(f, s, vbap_gains(az, 50.0f), 0.25f);
      }
    }
    // Segment B 4-8 s: enveloping rain. Decorrelated
    // pink noise per speaker (direct gains, diffuse).
    {
      std::array<std::vector<float>, kSpeakers> rain;
      for (int i = 0; i < kSpeakers; ++i)
        rain[i] = node_pink(4.0f, 1000 + i * 131, 0.5f);
      const auto lfe_src = node_pink(4.0f, 999, 0.5f);
      OnePoleLowpass lfe_lp;
      lfe_lp.set_cutoff(120.0f, float(kSr));
      const std::size_t begin = std::size_t(4.0f * kSr);
      for (std::size_t i = 0; i < std::size_t(4.0f * kSr); ++i) {
        const float t = float(i) / kSr;
        const float fade = std::min(1.0f, t / 0.3f) *
                           std::min(1.0f, (4.0f - t) / 0.3f);
        std::array<float, kSpeakers> g{};
        g.fill(0.32f);
        // Feed each speaker its own decorrelated stream by
        // rendering one speaker at a time.
        for (int sp = 0; sp < kSpeakers; ++sp) {
          std::array<float, kSpeakers> one{};
          one.fill(0.0f);
          one[sp] = g[sp];
          render_object_sample(begin + i, rain[sp][i % rain[sp].size()] * fade,
                               one, 0.0f);
        }
        const float lfe = lfe_lp.process(lfe_src[i % lfe_src.size()]) * fade;
        wav71[(begin + i) * 8 + 3] += lfe * 0.8f;
        binaural[(begin + i) * 2] += lfe * 0.3f;
        binaural[(begin + i) * 2 + 1] += lfe * 0.3f;
      }
    }
    // Segment C 8-12 s: center dialogue phrase (tone
    // syllables at C only, VBAP at az 0 el 0).
    {
      const float notes[] = {392.0f, 440.0f, 392.0f, 330.0f,
                             392.0f, 494.0f, 440.0f, 392.0f};
      // Dialogue object anchored to C (divergence 0), as
      // in film mixes; plain VBAP at az 0 would spread
      // energy into L/R and de-anchor the voice.
      std::array<float, kSpeakers> g{};
      g.fill(0.0f);
      g[2] = 1.0f;  // C
      const std::size_t begin = std::size_t(8.0f * kSr);
      for (int n = 0; n < 8; ++n) {
        const auto tone = node_tone(notes[n], 0.55f);
        const std::size_t note_begin = begin + std::size_t(n * 0.5f * kSr);
        const std::size_t frames = std::size_t(0.42f * kSr);
        for (std::size_t i = 0; i < frames; ++i) {
          const float env =
              std::min(1.0f, float(i) / (0.03f * kSr)) *
              std::min(1.0f, float(frames - i) / (0.08f * kSr));
          render_object_sample(note_begin + i,
                               tone[i % tone.size()] * env, g, 0.0f);
        }
      }
    }

    const float peak_b = limit_peak(&binaural);
    const float peak_71 = limit_peak(&wav71);
    const char* names71[] = {"FL", "FR", "FC", "LFE",
                             "BL", "BR", "SL", "SR"};
    for (int seg = 0; seg < 3; ++seg) {
      std::printf("[object] segment %d 7.1 energies:", seg);
      for (int ch = 0; ch < 8; ++ch)
        std::printf(" %s=%.3f", names71[ch],
                    channel_energy(wav71, 8, ch, seg * 4.0f + 0.3f,
                                   seg * 4.0f + 3.7f));
      std::printf("\n");
    }
    std::printf("[object] binaural peak=%.3f 7.1 peak=%.3f\n", peak_b,
                peak_71);
    // Dialogue: FC must dominate the 7.1 mix.
    const double fc = channel_energy(wav71, 8, 2, 8.3f, 11.7f);
    double others = 0;
    for (int ch = 0; ch < 8; ++ch)
      if (ch != 2) others += channel_energy(wav71, 8, ch, 8.3f, 11.7f);
    check(fc > others, "object dialogue FC dominant");
    // Rain: surrounds + backs carry real energy.
    const double rain_surround =
        channel_energy(wav71, 8, 4, 4.3f, 7.7f) +
        channel_energy(wav71, 8, 5, 4.3f, 7.7f) +
        channel_energy(wav71, 8, 6, 4.3f, 7.7f) +
        channel_energy(wav71, 8, 7, 4.3f, 7.7f);
    const double rain_front = channel_energy(wav71, 8, 0, 4.3f, 7.7f) +
                              channel_energy(wav71, 8, 1, 4.3f, 7.7f);
    check(rain_surround > rain_front, "object rain surround enveloping");
    check(channel_energy(wav71, 8, 3, 4.3f, 7.7f) > 0.0,
          "object rain LFE present");
    // Helicopter: binaural R/L swings both ways overhead.
    auto brl = [&](float t0, float t1) {
      return channel_energy(binaural, 2, 1, t0, t1) /
             std::max(1e-12, channel_energy(binaural, 2, 0, t0, t1));
    };
    std::printf("[object] heli binaural R/L right=%.2f left=%.2f\n",
                brl(0.7f, 1.3f), brl(2.7f, 3.3f));
    check(brl(0.7f, 1.3f) > 1.15, "object heli right pass R-dominant");
    check(brl(2.7f, 3.3f) < 0.87, "object heli left pass L-dominant");
    check(peak_b <= 0.891f && peak_b > 0.3f, "object binaural peak sane");
    check(peak_71 <= 0.891f && peak_71 > 0.3f, "object 7.1 peak sane");
    check(write_wav16(outdir + "/object_binaural_downmix.wav", binaural, 2),
          "write object_binaural_downmix.wav");
    check(write_wav16(outdir + "/object_7_1.wav", wav71, 8),
          "write object_7_1.wav");
  }

  std::printf("checks=%d failures=%d\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
