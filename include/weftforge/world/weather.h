#pragma once

// Shuttleforge weather system, CPU data layer
// (2026-12-25, clean-room; serves natural scenes).
//
// Scope honesty: deterministic parameter state machine
// only. No cloud rendering, no rain particles, no GPU
// anything, no measured meteorology -- presets are
// plausible game values, not data. Coupling to the M8
// day cycle takes the environment values as an input
// struct (M8 keyframes live in tools/m8_day_cycle.py,
// not duplicated here) and returns adjusted values;
// wiring into a renderer is NOT done. Audio output is
// gain parameters for the audio node graph, not sound.
// Lightning is event data (time/intensity/distance),
// not a flash render. Snowpack is a depth/coverage
// data layer, not snow rendering or deformation.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace wf::world {

enum class WeatherKind : std::uint8_t {
  Clear,
  PartlyCloudy,
  Overcast,
  LightRain,
  HeavyRain,
  Thunderstorm,
  Snow,
  Fog,
};

enum class WeatherError : std::uint8_t {
  None,
  InvalidDt,
  InvalidDuration,
  InvalidParams,
  InvalidHour,
};

struct WeatherParams {
  float cloud_cover = 0.0f;       // 0..1
  float precip_mm_h = 0.0f;       // water-equivalent rate
  float snow_fraction = 0.0f;     // 0 rain .. 1 snow
  float visibility_m = 20000.0f;  // meteorological range
  float wind_speed_ms = 0.0f;
  float wind_dir_rad = 0.0f;  // direction wind blows toward
  float temperature_c = 15.0f;
  float lightning_per_min = 0.0f;

  bool valid() const {
    return std::isfinite(cloud_cover) && cloud_cover >= 0.0f &&
           cloud_cover <= 1.0f && std::isfinite(precip_mm_h) &&
           precip_mm_h >= 0.0f && std::isfinite(snow_fraction) &&
           snow_fraction >= 0.0f && snow_fraction <= 1.0f &&
           std::isfinite(visibility_m) && visibility_m > 0.0f &&
           std::isfinite(wind_speed_ms) && wind_speed_ms >= 0.0f &&
           std::isfinite(wind_dir_rad) &&
           std::isfinite(temperature_c) &&
           std::isfinite(lightning_per_min) &&
           lightning_per_min >= 0.0f;
  }
};

// Plausible game presets, not measured data. Wind
// direction/temperature are left to the caller/schedule
// (presets carry mild defaults the director overrides).
inline WeatherParams weather_preset(WeatherKind kind) {
  WeatherParams p;
  switch (kind) {
    case WeatherKind::Clear:
      p = {0.05f, 0.0f, 0.0f, 30000.0f, 2.0f, 0.0f, 18.0f, 0.0f};
      break;
    case WeatherKind::PartlyCloudy:
      p = {0.45f, 0.0f, 0.0f, 20000.0f, 4.0f, 0.0f, 16.0f, 0.0f};
      break;
    case WeatherKind::Overcast:
      p = {0.95f, 0.0f, 0.0f, 12000.0f, 5.0f, 0.0f, 13.0f, 0.0f};
      break;
    case WeatherKind::LightRain:
      p = {0.9f, 2.0f, 0.0f, 6000.0f, 5.0f, 0.0f, 12.0f, 0.0f};
      break;
    case WeatherKind::HeavyRain:
      p = {1.0f, 18.0f, 0.0f, 2500.0f, 10.0f, 0.0f, 11.0f, 0.0f};
      break;
    case WeatherKind::Thunderstorm:
      p = {1.0f, 25.0f, 0.0f, 2000.0f, 14.0f, 0.0f, 17.0f, 6.0f};
      break;
    case WeatherKind::Snow:
      p = {0.9f, 3.0f, 1.0f, 3000.0f, 4.0f, 0.0f, -3.0f, 0.0f};
      break;
    case WeatherKind::Fog:
      p = {0.7f, 0.0f, 0.0f, 220.0f, 0.6f, 0.0f, 8.0f, 0.0f};
      break;
  }
  return p;
}

namespace weather_detail {
inline std::uint64_t splitmix64(std::uint64_t& state) {
  std::uint64_t z = (state += 0x9E3779B97F4A7C15ull);
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
  return z ^ (z >> 31);
}
inline float unit_float(std::uint64_t& state) {
  return static_cast<float>(splitmix64(state) >> 40) /
         static_cast<float>(1u << 24);
}
inline float lerp(float a, float b, float u) {
  return a + (b - a) * u;
}
inline float lerp_angle(float a, float b, float u) {
  constexpr float kPi = 3.14159265358979323846f;
  float d = std::fmod(b - a + kPi, 2.0f * kPi);
  if (d < 0.0f) d += 2.0f * kPi;
  d -= kPi;  // shortest arc in [-pi, pi)
  return a + d * u;
}
inline WeatherParams lerp_params(const WeatherParams& a,
                                 const WeatherParams& b, float u) {
  WeatherParams p;
  p.cloud_cover = lerp(a.cloud_cover, b.cloud_cover, u);
  p.precip_mm_h = lerp(a.precip_mm_h, b.precip_mm_h, u);
  p.snow_fraction = lerp(a.snow_fraction, b.snow_fraction, u);
  // Visibility interpolates in log space: 220m fog to
  // 30km clear must not spend most of the transition
  // above 15km.
  p.visibility_m =
      std::exp(lerp(std::log(a.visibility_m),
                    std::log(b.visibility_m), u));
  p.wind_speed_ms = lerp(a.wind_speed_ms, b.wind_speed_ms, u);
  p.wind_dir_rad = lerp_angle(a.wind_dir_rad, b.wind_dir_rad, u);
  p.temperature_c = lerp(a.temperature_c, b.temperature_c, u);
  p.lightning_per_min =
      lerp(a.lightning_per_min, b.lightning_per_min, u);
  return p;
}
}  // namespace weather_detail

// State machine with smoothstep transitions. Params are
// continuous at every instant: starting a new transition
// snapshots the current (possibly mid-transition) params
// as the new start, so retargeting never jumps.
class WeatherSystem {
 public:
  explicit WeatherSystem(WeatherKind initial = WeatherKind::Clear)
      : kind_(initial),
        from_(weather_preset(initial)),
        to_(from_),
        current_(from_) {}

  WeatherKind kind() const { return kind_; }
  const WeatherParams& params() const { return current_; }
  bool transitioning() const { return elapsed_ < duration_; }

  WeatherError transition_to(WeatherKind kind,
                             float duration_s,
                             const WeatherParams* custom = nullptr) {
    if (!std::isfinite(duration_s) || duration_s <= 0.0f)
      return WeatherError::InvalidDuration;
    WeatherParams target =
        custom ? *custom : weather_preset(kind);
    if (!target.valid()) return WeatherError::InvalidParams;
    kind_ = kind;
    from_ = current_;
    to_ = target;
    elapsed_ = 0.0f;
    duration_ = duration_s;
    return WeatherError::None;
  }

  WeatherError update(float dt_s) {
    if (!std::isfinite(dt_s) || dt_s < 0.0f)
      return WeatherError::InvalidDt;
    if (!transitioning()) return WeatherError::None;
    elapsed_ += dt_s;
    float u = std::clamp(elapsed_ / duration_, 0.0f, 1.0f);
    float s = u * u * (3.0f - 2.0f * u);  // smoothstep
    current_ = weather_detail::lerp_params(from_, to_, s);
    if (u >= 1.0f) current_ = to_;  // exact landing
    return WeatherError::None;
  }

 private:
  WeatherKind kind_;
  WeatherParams from_, to_, current_;
  float elapsed_ = 1.0f;
  float duration_ = 1.0f;
};

// ---- Deterministic daily schedule ------------------------------

struct WeatherSegment {
  float start_hour = 0.0f;   // [0,24)
  float duration_h = 0.0f;
  WeatherKind kind = WeatherKind::Clear;
  float wind_dir_rad = 0.0f;
  float temperature_c = 15.0f;
};

// Same (seed, day) -> identical schedule, always. Segments
// tile [0,24) with no gaps. Kinds are weighted toward
// fair weather; snow only when the day's base temperature
// is cold, thunderstorm only when warm. This is a game
// schedule generator, not a forecast.
inline std::vector<WeatherSegment> weather_schedule_for_day(
    std::uint64_t seed, std::int64_t day_index,
    float base_temperature_c = 15.0f) {
  std::uint64_t rng = seed ^ (static_cast<std::uint64_t>(
                                  day_index + 0x9E3779B9ll) *
                              0xBF58476D1CE4E5B9ull);
  weather_detail::splitmix64(rng);
  std::vector<WeatherSegment> out;
  float hour = 0.0f;
  float wind_dir =
      weather_detail::unit_float(rng) * 6.283185307f;
  while (hour < 24.0f) {
    float r = weather_detail::unit_float(rng);
    WeatherKind kind;
    if (r < 0.34f)
      kind = WeatherKind::Clear;
    else if (r < 0.55f)
      kind = WeatherKind::PartlyCloudy;
    else if (r < 0.68f)
      kind = WeatherKind::Overcast;
    else if (r < 0.79f)
      kind = base_temperature_c <= 2.0f ? WeatherKind::Snow
                                         : WeatherKind::LightRain;
    else if (r < 0.87f)
      kind = WeatherKind::HeavyRain;
    else if (r < 0.93f)
      kind = base_temperature_c >= 14.0f
                 ? WeatherKind::Thunderstorm
                 : WeatherKind::HeavyRain;
    else
      kind = WeatherKind::Fog;
    float dur = 2.0f + weather_detail::unit_float(rng) * 5.0f;
    dur = std::min(dur, 24.0f - hour);
    // Wind veers slowly; temperature follows a diurnal
    // swing around the base plus a per-segment offset.
    wind_dir += (weather_detail::unit_float(rng) - 0.5f) * 0.9f;
    float mid = hour + dur * 0.5f;
    float diurnal =
        4.5f * std::sin((mid - 9.0f) / 24.0f * 6.283185307f);
    float temp = base_temperature_c + diurnal +
                 (weather_detail::unit_float(rng) - 0.5f) * 3.0f;
    if (kind == WeatherKind::Snow) temp = std::min(temp, -0.5f);
    out.push_back({hour, dur, kind, wind_dir, temp});
    hour += dur;
  }
  return out;
}

inline const WeatherSegment* weather_segment_at(
    const std::vector<WeatherSegment>& schedule, float hour) {
  if (schedule.empty() || !std::isfinite(hour)) return nullptr;
  float h = std::fmod(hour, 24.0f);
  if (h < 0.0f) h += 24.0f;
  for (const auto& s : schedule)
    if (h >= s.start_hour && h < s.start_hour + s.duration_h)
      return &s;
  return &schedule.back();
}

// ---- Coupling to the M8 day-cycle environment ------------------

// Subset of the M8 environment_at() output the weather
// adjusts. Caller fills from the day cycle; weather never
// invents sun/fog baselines of its own.
struct DayEnvInput {
  float exposure_ev = 0.0f;
  float fog_start_m = 100.0f;
  float fog_end_m = 600.0f;
  float sun_elevation_deg = 30.0f;
};

struct CoupledEnv {
  float exposure_ev = 0.0f;
  float fog_start_m = 0.0f;
  float fog_end_m = 0.0f;
  float sun_direct_factor = 1.0f;  // 0 overcast .. 1 clear
  float wetness = 0.0f;            // 0 dry .. 1 soaked ground
};

inline CoupledEnv couple_weather_env(const DayEnvInput& env,
                                     const WeatherParams& w) {
  CoupledEnv c;
  // Cloud cover eats direct sun and exposure, but only
  // matters while the sun is up; at night exposure is
  // already at the floor and clouds change little.
  float day_factor =
      std::clamp((env.sun_elevation_deg + 2.0f) / 12.0f, 0.0f,
                 1.0f);
  c.sun_direct_factor =
      std::pow(1.0f - w.cloud_cover, 1.6f);
  c.exposure_ev =
      env.exposure_ev - 1.8f * w.cloud_cover * day_factor;
  // Rain/fog shrink the fog band toward meteorological
  // visibility; never widen beyond the day-cycle band.
  float vis_end = std::min(env.fog_end_m, w.visibility_m);
  float vis_start =
      std::min(env.fog_start_m, vis_end * 0.35f);
  c.fog_end_m = std::max(vis_end, 30.0f);
  c.fog_start_m =
      std::clamp(vis_start, 5.0f, c.fog_end_m * 0.9f);
  // Ground wetness from liquid precip only (snow is
  // tracked by Snowpack, not as wetness).
  float liquid = w.precip_mm_h * (1.0f - w.snow_fraction);
  c.wetness = std::clamp(liquid / 12.0f, 0.0f, 1.0f);
  return c;
}

// ---- Snowpack data layer ---------------------------------------

class Snowpack {
 public:
  float depth_m() const { return depth_m_; }
  // Visual coverage saturates well before depth does.
  float coverage() const {
    return std::clamp(depth_m_ / 0.04f, 0.0f, 1.0f);
  }

  // Fresh snow density ~100 kg/m3: 1mm water-equivalent
  // lays ~10mm of snow. Melt is degree-day: above 0C the
  // pack loses depth proportional to temperature; rain on
  // snow accelerates it. Depth never goes negative.
  WeatherError update(float dt_s, const WeatherParams& w) {
    if (!std::isfinite(dt_s) || dt_s < 0.0f || !w.valid())
      return WeatherError::InvalidParams;
    float hours = dt_s / 3600.0f;
    float snowfall_mm =
        w.precip_mm_h * w.snow_fraction * hours;
    depth_m_ += snowfall_mm * 0.01f;  // mm w.e. -> m snow
    if (w.temperature_c > 0.0f) {
      float melt_m = 0.004f * w.temperature_c * hours;
      float rain_mm =
          w.precip_mm_h * (1.0f - w.snow_fraction) * hours;
      melt_m += rain_mm * 0.0002f;
      depth_m_ = std::max(0.0f, depth_m_ - melt_m);
    }
    return WeatherError::None;
  }

 private:
  float depth_m_ = 0.0f;
};

// ---- Lightning events ------------------------------------------

struct LightningEvent {
  double time_s = 0.0;      // simulation time of the flash
  float intensity = 0.0f;   // 0..1
  float distance_m = 0.0f;
  float thunder_delay_s = 0.0f;  // distance / 343
};

// Deterministic Poisson-ish strike stream: exponential
// gaps from a splitmix64 stream. Same seed + same rate
// history -> identical events. Rate 0 -> no events and
// the stream does not advance time debt.
class LightningGenerator {
 public:
  explicit LightningGenerator(std::uint64_t seed = 1)
      : rng_(seed) {}

  void reset(std::uint64_t seed) {
    rng_ = seed;
    time_s_ = 0.0;
    next_in_s_ = -1.0;
  }

  std::vector<LightningEvent> advance(float dt_s,
                                      float rate_per_min) {
    std::vector<LightningEvent> out;
    if (!std::isfinite(dt_s) || dt_s <= 0.0f ||
        !std::isfinite(rate_per_min) || rate_per_min <= 0.0f) {
      if (std::isfinite(dt_s) && dt_s > 0.0f) time_s_ += dt_s;
      next_in_s_ = -1.0;
      return out;
    }
    float remaining = dt_s;
    while (remaining > 0.0f) {
      if (next_in_s_ < 0.0)
        next_in_s_ = draw_gap_s(rate_per_min);
      if (next_in_s_ > remaining) {
        next_in_s_ -= remaining;
        time_s_ += remaining;
        remaining = 0.0f;
      } else {
        remaining -= static_cast<float>(next_in_s_);
        time_s_ += next_in_s_;
        LightningEvent e;
        e.time_s = time_s_;
        e.intensity =
            0.35f + 0.65f * weather_detail::unit_float(rng_);
        e.distance_m =
            300.0f + 5700.0f * weather_detail::unit_float(rng_);
        e.thunder_delay_s = e.distance_m / 343.0f;
        out.push_back(e);
        next_in_s_ = -1.0;
      }
    }
    return out;
  }

 private:
  double draw_gap_s(float rate_per_min) {
    float u = weather_detail::unit_float(rng_);
    u = std::clamp(u, 1e-6f, 1.0f - 1e-6f);
    double mean_s = 60.0 / rate_per_min;
    return -std::log(1.0 - u) * mean_s;
  }
  std::uint64_t rng_;
  double time_s_ = 0.0;
  double next_in_s_ = -1.0;
};

// ---- Audio parameters for the node graph -----------------------

struct WeatherAudioParams {
  float rain_gain = 0.0f;   // 0..1
  float wind_gain = 0.0f;   // 0..1
  float wind_cutoff_hz = 400.0f;
};

// Monotonic in precip/wind so the node-graph rain/wind
// patches track the weather without jumps (params are
// already continuous through transitions).
inline WeatherAudioParams weather_audio_params(
    const WeatherParams& w) {
  WeatherAudioParams a;
  float liquid = w.precip_mm_h * (1.0f - w.snow_fraction);
  a.rain_gain = std::clamp(liquid / 20.0f, 0.0f, 1.0f);
  a.wind_gain = std::clamp(w.wind_speed_ms / 16.0f, 0.0f, 1.0f);
  a.wind_cutoff_hz = 300.0f + 90.0f * w.wind_speed_ms;
  return a;
}

}  // namespace wf::world
