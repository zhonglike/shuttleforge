#pragma once

// Shuttleforge editor step 7 (fifty-seventh cut,
// 2026-12-26): particle system panel, data layer.
// Emitter parameters (rate / lifetime / speed / size /
// colour curve) are validated by name against fixed
// ranges, and the preview is a deterministic software
// frame descriptor: particle count capped with a clamp
// report, positions derived from an explicit seed
// (splitmix64, no wall clock, no rand()), labelled
// software_preview. Any claim of a real GPU preview is
// refused by name, always. Header-only; real-window
// panel and real GPU particles NOT_VERIFIED.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace wf::editor::particles57 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealGpuVerified = false;
inline constexpr std::size_t kMaxPreviewParticles = 4096;
inline constexpr double kMaxEmissionRate = 10000.0;   // /s
inline constexpr double kMinLifetimeS = 0.01;
inline constexpr double kMaxLifetimeS = 60.0;
inline constexpr double kMaxSpeed = 100.0;            // units/s
inline constexpr double kMinSize = 0.001;
inline constexpr double kMaxSize = 10.0;
inline constexpr double kMaxGravity = 100.0;          // units/s^2
inline constexpr std::size_t kMaxColorKeys = 32;

struct ColorKey {
  double t = 0.0;  // normalised lifetime [0,1]
  double r = 1.0;
  double g = 1.0;
  double b = 1.0;
  double a = 1.0;
};
struct Rgba {
  double r = 1.0;
  double g = 1.0;
  double b = 1.0;
  double a = 1.0;
  bool operator==(const Rgba& o) const {
    return r == o.r && g == o.g && b == o.b && a == o.a;
  }
};

struct EmitterParams {
  double emission_rate = 100.0;   // [0, kMaxEmissionRate]
  double lifetime_s = 2.0;        // [kMinLifetimeS, kMaxLifetimeS]
  double speed = 5.0;             // [0, kMaxSpeed]
  double speed_variance = 0.25;   // [0,1] fraction of speed
  double size_start = 0.2;        // [kMinSize, kMaxSize]
  double size_end = 0.05;         // [kMinSize, kMaxSize]
  double gravity = -9.8;          // [-kMaxGravity, kMaxGravity]
  double spread_degrees = 25.0;   // [0,180] cone half-angle
  std::vector<ColorKey> color_curve{{0.0, 1.0, 1.0, 1.0, 1.0},
                                    {1.0, 1.0, 1.0, 1.0, 0.0}};
};

inline std::string validate_params(const EmitterParams& p) {
  auto range = [](double v, double lo, double hi,
                  const char* field) -> std::string {
    if (!std::isfinite(v) || v < lo || v > hi)
      return std::string("ParticlePanelParamOutOfRange:field=") +
             field;
    return "";
  };
  std::string e;
  if (!(e = range(p.emission_rate, 0.0, kMaxEmissionRate,
                  "emission_rate")).empty())
    return e;
  if (!(e = range(p.lifetime_s, kMinLifetimeS, kMaxLifetimeS,
                  "lifetime_s")).empty())
    return e;
  if (!(e = range(p.speed, 0.0, kMaxSpeed, "speed")).empty())
    return e;
  if (!(e = range(p.speed_variance, 0.0, 1.0,
                  "speed_variance")).empty())
    return e;
  if (!(e = range(p.size_start, kMinSize, kMaxSize,
                  "size_start")).empty())
    return e;
  if (!(e = range(p.size_end, kMinSize, kMaxSize,
                  "size_end")).empty())
    return e;
  if (!(e = range(p.gravity, -kMaxGravity, kMaxGravity,
                  "gravity")).empty())
    return e;
  if (!(e = range(p.spread_degrees, 0.0, 180.0,
                  "spread_degrees")).empty())
    return e;
  if (p.color_curve.empty())
    return "ParticlePanelColorCurveEmpty";
  if (p.color_curve.size() > kMaxColorKeys)
    return "ParticlePanelColorCurveTooManyKeys:keys=" +
           std::to_string(p.color_curve.size());
  double prev_t = -1.0;
  for (const ColorKey& k : p.color_curve) {
    if (!std::isfinite(k.t) || k.t < 0.0 || k.t > 1.0)
      return "ParticlePanelColorKeyTimeOutOfRange:t=" +
             std::to_string(k.t);
    if (k.t <= prev_t)
      return "ParticlePanelColorKeyTimeNotIncreasing:t=" +
             std::to_string(k.t);
    prev_t = k.t;
    for (double c : {k.r, k.g, k.b, k.a}) {
      if (!std::isfinite(c) || c < 0.0 || c > 1.0)
        return "ParticlePanelColorChannelOutOfRange";
    }
  }
  return "";
}

// Colour at normalised lifetime t (clamped to the curve
// ends). Empty curve yields opaque white; panel params
// never hold one (validate_params refuses it).
inline Rgba evaluate_color(const std::vector<ColorKey>& curve,
                           double t) {
  if (curve.empty()) return Rgba{};
  if (!std::isfinite(t) || t <= curve.front().t)
    return {curve.front().r, curve.front().g, curve.front().b,
            curve.front().a};
  if (t >= curve.back().t)
    return {curve.back().r, curve.back().g, curve.back().b,
            curve.back().a};
  for (std::size_t i = 1; i < curve.size(); ++i) {
    if (t > curve[i].t) continue;
    const ColorKey& a = curve[i - 1];
    const ColorKey& b = curve[i];
    const double f = (t - a.t) / (b.t - a.t);
    return {a.r + (b.r - a.r) * f, a.g + (b.g - a.g) * f,
            a.b + (b.b - a.b) * f, a.a + (b.a - a.a) * f};
  }
  return Rgba{};
}

struct PreviewParticle {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
  double age_s = 0.0;
  double size = 0.0;
  Rgba color;
  bool operator==(const PreviewParticle& o) const {
    return x == o.x && y == o.y && z == o.z &&
           age_s == o.age_s && size == o.size && color == o.color;
  }
};

struct PreviewFrame {
  std::string error;
  std::uint64_t seed = 0;
  double time_s = 0.0;
  std::size_t requested_count = 0;  // steady-state estimate
  std::size_t particle_count = 0;   // after the cap
  bool count_clamped = false;
  std::string label = "software_preview";
  bool real_gpu = false;  // never true in this layer
  std::vector<PreviewParticle> particles;
  bool ok() const { return error.empty(); }
};

inline std::uint64_t splitmix64(std::uint64_t x) {
  x += 0x9e3779b97f4a7c15ULL;
  x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
  x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
  return x ^ (x >> 31);
}
inline double unit_from_hash(std::uint64_t h) {
  return static_cast<double>(h >> 11) *
         (1.0 / 9007199254740992.0);  // [0,1)
}

class ParticlePanel {
 public:
  const EmitterParams& params() const { return params_; }
  std::uint64_t revision() const { return revision_; }

  // Refusals are named and leave the panel untouched.
  std::string set_params(EmitterParams params) {
    const std::string e = validate_params(params);
    if (!e.empty()) return e;
    params_ = std::move(params);
    ++revision_;
    return "";
  }

  // Steady-state alive estimate: rate * lifetime.
  std::size_t estimated_alive() const {
    const double alive = params_.emission_rate * params_.lifetime_s;
    if (!(alive > 0.0)) return 0;
    return static_cast<std::size_t>(std::floor(alive));
  }

  // Deterministic software preview frame at time_s.
  // requested_count is the steady-state estimate; the
  // emitted count is capped at kMaxPreviewParticles and
  // the clamp is reported, never silent. Same params +
  // seed + time always yields identical particles.
  PreviewFrame preview_frame(double time_s,
                             std::uint64_t seed) const {
    PreviewFrame out;
    out.seed = seed;
    out.time_s = time_s;
    if (!std::isfinite(time_s) || time_s < 0.0) {
      out.error = "ParticlePanelPreviewTimeInvalid:time_s=" +
                  std::to_string(time_s);
      return out;
    }
    out.requested_count = estimated_alive();
    out.particle_count =
        std::min(out.requested_count, kMaxPreviewParticles);
    out.count_clamped =
        out.requested_count > kMaxPreviewParticles;
    const double spread_rad =
        params_.spread_degrees * 3.14159265358979323846 / 180.0;
    out.particles.reserve(out.particle_count);
    for (std::size_t i = 0; i < out.particle_count; ++i) {
      const std::uint64_t base =
          seed ^ (static_cast<std::uint64_t>(i) *
                  0x9e3779b97f4a7c15ULL);
      const double u_age = unit_from_hash(splitmix64(base + 1));
      const double u_az = unit_from_hash(splitmix64(base + 2));
      const double u_pol = unit_from_hash(splitmix64(base + 3));
      const double u_spd = unit_from_hash(splitmix64(base + 4));
      // Age cycles deterministically with preview time.
      double age_frac = u_age + time_s / params_.lifetime_s;
      age_frac -= std::floor(age_frac);
      const double age = age_frac * params_.lifetime_s;
      const double azimuth = u_az * 2.0 * 3.14159265358979323846;
      const double polar = u_pol * spread_rad;
      const double speed =
          params_.speed *
          (1.0 + params_.speed_variance * (2.0 * u_spd - 1.0));
      const double vx = speed * std::sin(polar) * std::cos(azimuth);
      const double vy = speed * std::cos(polar);
      const double vz = speed * std::sin(polar) * std::sin(azimuth);
      PreviewParticle p;
      p.x = vx * age;
      p.y = vy * age + 0.5 * params_.gravity * age * age;
      p.z = vz * age;
      p.age_s = age;
      p.size = params_.size_start +
               (params_.size_end - params_.size_start) * age_frac;
      p.color = evaluate_color(params_.color_curve, age_frac);
      out.particles.push_back(p);
    }
    return out;
  }

  // The software preview must never be presented as a
  // real GPU result; the claim is refused unconditionally.
  std::string claim_real_gpu_preview() const {
    return "ParticlePanelRealGpuClaimRefused:preview="
           "software_preview:real_gpu=NOT_VERIFIED";
  }

 private:
  EmitterParams params_;
  std::uint64_t revision_ = 0;
};

inline std::string describe_panel(const ParticlePanel& p) {
  return "ParticlePanel rate=" +
         std::to_string(p.params().emission_rate) +
         " lifetime_s=" + std::to_string(p.params().lifetime_s) +
         " estimated_alive=" +
         std::to_string(p.estimated_alive()) +
         " preview_cap=" + std::to_string(kMaxPreviewParticles) +
         " revision=" + std::to_string(p.revision()) +
         " preview=software_preview real_window=NOT_VERIFIED "
         "real_gpu=NOT_VERIFIED";
}

}  // namespace wf::editor::particles57
