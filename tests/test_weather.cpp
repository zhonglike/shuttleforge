// Weather system tests (2026-12-25). Parameter layer
// only; rendering/particles/audio playback NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>

#include "weftforge/world/weather.h"

using namespace wf::world;

namespace {
bool near(float a, float b, float eps = 1e-4f) {
  return std::fabs(a - b) <= eps;
}
}  // namespace

TEST_CASE("weather transition continuity and exact landing",
          "[weather]") {
  WeatherSystem w(WeatherKind::Clear);
  REQUIRE(w.transition_to(WeatherKind::Thunderstorm, 600.0f) ==
          WeatherError::None);
  WeatherParams prev = w.params();
  for (int i = 0; i < 600; ++i) {
    REQUIRE(w.update(1.0f) == WeatherError::None);
    const WeatherParams& p = w.params();
    // Per-second steps bounded: no jumps anywhere.
    REQUIRE(std::fabs(p.cloud_cover - prev.cloud_cover) < 0.01f);
    REQUIRE(std::fabs(p.precip_mm_h - prev.precip_mm_h) < 0.2f);
    REQUIRE(std::fabs(p.wind_speed_ms - prev.wind_speed_ms) <
            0.1f);
    REQUIRE(p.visibility_m > 0.0f);
    REQUIRE(p.valid());
    prev = p;
  }
  REQUIRE(!w.transitioning());
  WeatherParams storm = weather_preset(WeatherKind::Thunderstorm);
  REQUIRE(near(w.params().cloud_cover, storm.cloud_cover));
  REQUIRE(near(w.params().precip_mm_h, storm.precip_mm_h));
  REQUIRE(near(w.params().visibility_m, storm.visibility_m, 1.0f));

  // Retarget mid-transition: params must not jump.
  REQUIRE(w.transition_to(WeatherKind::Fog, 300.0f) ==
          WeatherError::None);
  for (int i = 0; i < 100; ++i) w.update(1.0f);
  WeatherParams before = w.params();
  REQUIRE(w.transition_to(WeatherKind::Clear, 300.0f) ==
          WeatherError::None);
  REQUIRE(near(w.params().cloud_cover, before.cloud_cover));
  REQUIRE(near(w.params().visibility_m, before.visibility_m,
               0.01f));
  w.update(1.0f);
  REQUIRE(std::fabs(w.params().cloud_cover - before.cloud_cover) <
          0.01f);

  // Named rejects.
  REQUIRE(w.transition_to(WeatherKind::Clear, 0.0f) ==
          WeatherError::InvalidDuration);
  REQUIRE(w.transition_to(WeatherKind::Clear, -5.0f) ==
          WeatherError::InvalidDuration);
  WeatherParams bad = weather_preset(WeatherKind::Clear);
  bad.cloud_cover = 1.5f;
  REQUIRE(w.transition_to(WeatherKind::Clear, 10.0f, &bad) ==
          WeatherError::InvalidParams);
  REQUIRE(w.update(-1.0f) == WeatherError::InvalidDt);
}

TEST_CASE("weather schedule deterministic and tiles the day",
          "[weather]") {
  auto a = weather_schedule_for_day(42, 7, 16.0f);
  auto b = weather_schedule_for_day(42, 7, 16.0f);
  REQUIRE(a.size() == b.size());
  REQUIRE(a.size() >= 3);
  float covered = 0.0f;
  for (std::size_t i = 0; i < a.size(); ++i) {
    REQUIRE(a[i].kind == b[i].kind);
    REQUIRE(near(a[i].start_hour, b[i].start_hour));
    REQUIRE(near(a[i].duration_h, b[i].duration_h));
    REQUIRE(near(a[i].start_hour, covered, 1e-3f));
    covered += a[i].duration_h;
    // Warm day: no snow segments.
    REQUIRE(a[i].kind != WeatherKind::Snow);
  }
  REQUIRE(near(covered, 24.0f, 1e-3f));
  // Different day/seed: schedule differs somewhere over
  // a week (not every single day need differ).
  bool any_diff = false;
  for (int d = 0; d < 7; ++d) {
    auto c = weather_schedule_for_day(42, 100 + d, 16.0f);
    auto e = weather_schedule_for_day(43, 100 + d, 16.0f);
    if (c.size() != e.size()) any_diff = true;
    for (std::size_t i = 0;
         i < std::min(c.size(), e.size()); ++i)
      if (c[i].kind != e[i].kind) any_diff = true;
  }
  REQUIRE(any_diff);
  // Cold base: snow possible, thunderstorm impossible.
  bool saw_snow = false;
  for (int d = 0; d < 30; ++d)
    for (const auto& s : weather_schedule_for_day(9, d, -4.0f)) {
      REQUIRE(s.kind != WeatherKind::Thunderstorm);
      if (s.kind == WeatherKind::Snow) {
        saw_snow = true;
        REQUIRE(s.temperature_c <= -0.5f);
      }
    }
  REQUIRE(saw_snow);
  // Segment lookup wraps and lands inside its segment.
  const auto* seg = weather_segment_at(a, 25.5f);
  REQUIRE(seg != nullptr);
  REQUIRE(seg->start_hour <= 1.5f);
  REQUIRE(1.5f < seg->start_hour + seg->duration_h);
  REQUIRE(weather_segment_at(a, NAN) == nullptr);
}

TEST_CASE("weather coupling to M8 env moves the right way",
          "[weather]") {
  DayEnvInput noon{1.3f, 300.0f, 900.0f, 55.0f};
  auto clear = couple_weather_env(
      noon, weather_preset(WeatherKind::Clear));
  auto overcast = couple_weather_env(
      noon, weather_preset(WeatherKind::Overcast));
  auto heavy = couple_weather_env(
      noon, weather_preset(WeatherKind::HeavyRain));
  auto fog = couple_weather_env(noon,
                                weather_preset(WeatherKind::Fog));
  // Cloud eats exposure and direct sun.
  REQUIRE(overcast.exposure_ev < clear.exposure_ev - 1.0f);
  REQUIRE(overcast.sun_direct_factor <
          clear.sun_direct_factor * 0.1f);
  REQUIRE(clear.sun_direct_factor > 0.9f);
  // Rain/fog shrink the fog band, never widen it.
  REQUIRE(heavy.fog_end_m <= noon.fog_end_m);
  REQUIRE(fog.fog_end_m <= 220.0f);
  REQUIRE(fog.fog_start_m < fog.fog_end_m);
  REQUIRE(clear.fog_end_m == noon.fog_end_m);
  // Wetness from liquid precip only.
  REQUIRE(heavy.wetness > 0.9f);
  REQUIRE(clear.wetness == 0.0f);
  auto snow = couple_weather_env(
      noon, weather_preset(WeatherKind::Snow));
  REQUIRE(snow.wetness == 0.0f);
  // Night: clouds barely move exposure.
  DayEnvInput night{-2.0f, 60.0f, 300.0f, -18.0f};
  auto night_clear = couple_weather_env(
      night, weather_preset(WeatherKind::Clear));
  auto night_over = couple_weather_env(
      night, weather_preset(WeatherKind::Overcast));
  REQUIRE(std::fabs(night_over.exposure_ev -
                    night_clear.exposure_ev) < 0.05f);
}

TEST_CASE("snowpack accumulates, melts, never negative",
          "[weather]") {
  Snowpack pack;
  WeatherParams snow = weather_preset(WeatherKind::Snow);
  // 3 mm/h w.e. for 10 h -> ~0.30 m fresh snow.
  for (int i = 0; i < 10; ++i)
    REQUIRE(pack.update(3600.0f, snow) == WeatherError::None);
  REQUIRE(near(pack.depth_m(), 0.30f, 0.01f));
  REQUIRE(pack.coverage() == 1.0f);
  // Warm clear day melts it down over time.
  WeatherParams warm = weather_preset(WeatherKind::Clear);
  warm.temperature_c = 10.0f;
  float before = pack.depth_m();
  pack.update(3600.0f, warm);
  REQUIRE(pack.depth_m() < before);
  // Rain on snow melts faster than dry warmth.
  Snowpack pack2;
  for (int i = 0; i < 10; ++i) pack2.update(3600.0f, snow);
  WeatherParams rain = weather_preset(WeatherKind::HeavyRain);
  rain.temperature_c = 10.0f;
  pack2.update(3600.0f, rain);
  REQUIRE(pack2.depth_m() < pack.depth_m());
  // Long melt floors at zero, coverage follows.
  for (int i = 0; i < 200; ++i) pack.update(3600.0f, warm);
  REQUIRE(pack.depth_m() == 0.0f);
  REQUIRE(pack.coverage() == 0.0f);
  REQUIRE(pack.update(-1.0f, warm) == WeatherError::InvalidParams);
}

TEST_CASE("lightning deterministic, rate-gated, thunder delay",
          "[weather]") {
  LightningGenerator g1(123), g2(123);
  std::vector<LightningEvent> e1, e2;
  for (int i = 0; i < 60; ++i) {
    auto a = g1.advance(10.0f, 6.0f);  // 10 min at 6/min
    auto b = g2.advance(10.0f, 6.0f);
    e1.insert(e1.end(), a.begin(), a.end());
    e2.insert(e2.end(), b.begin(), b.end());
  }
  REQUIRE(e1.size() == e2.size());
  REQUIRE(e1.size() > 20);   // mean 60, Poisson spread
  REQUIRE(e1.size() < 110);
  for (std::size_t i = 0; i < e1.size(); ++i) {
    REQUIRE(e1[i].time_s == e2[i].time_s);
    REQUIRE(e1[i].intensity == e2[i].intensity);
    REQUIRE(e1[i].intensity > 0.0f);
    REQUIRE(e1[i].intensity <= 1.0f);
    REQUIRE(near(e1[i].thunder_delay_s,
                 e1[i].distance_m / 343.0f, 1e-3f));
    if (i > 0) REQUIRE(e1[i].time_s > e1[i - 1].time_s);
  }
  // Rate 0: silence, and no time debt burst afterwards.
  LightningGenerator g3(5);
  REQUIRE(g3.advance(600.0f, 0.0f).empty());
  auto after = g3.advance(1.0f, 6.0f);
  REQUIRE(after.size() <= 1);
}

TEST_CASE("weather audio params monotonic", "[weather]") {
  auto clear = weather_audio_params(
      weather_preset(WeatherKind::Clear));
  auto light = weather_audio_params(
      weather_preset(WeatherKind::LightRain));
  auto heavy = weather_audio_params(
      weather_preset(WeatherKind::HeavyRain));
  auto storm = weather_audio_params(
      weather_preset(WeatherKind::Thunderstorm));
  REQUIRE(clear.rain_gain == 0.0f);
  REQUIRE(light.rain_gain > clear.rain_gain);
  REQUIRE(heavy.rain_gain > light.rain_gain);
  REQUIRE(storm.wind_gain > heavy.wind_gain);
  REQUIRE(storm.wind_cutoff_hz > clear.wind_cutoff_hz);
  REQUIRE(storm.rain_gain <= 1.0f);
  REQUIRE(storm.wind_gain <= 1.0f);
}
