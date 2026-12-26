#pragma once

// Shuttleforge editor step 14 (sixty-fourth cut,
// 2026-12-26): weather / environment panel, data
// layer. A weather state (clear / cloudy / rain /
// snow / fog / storm) plus precipitation, wind speed
// and direction, fog density, temperature, humidity,
// cloud cover, time of day, sun elevation / azimuth
// and transition duration are validated field by
// field, with cross-field state rules (rain needs
// precipitation, snow needs cold air, fog needs fog,
// a storm needs wind, clear needs no precipitation).
// Every illegal value is refused by name with the
// offending field, never clamped silently. Presets
// are saved / updated / applied / removed
// transactionally: a refused edit leaves the panel
// untouched. preview_transition deterministically
// interpolates two settings (shortest-arc wind
// direction, wrapped time of day, discrete state
// switch at the midpoint) for authoring preview only.
//
// Caliber, in plain fields: applied_to_scene=false
// everywhere. Nothing here is applied to scene
// rendering, drives a sky / fog / particle system,
// or writes files; apply_to_scene is refused by
// name. Header-only; real-window panel rendering
// and real scene weather NOT_VERIFIED.

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

namespace wf::editor::weather64 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealSceneWeatherVerified = false;
inline constexpr std::size_t kMaxPresets = 128;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr float kMaxPrecipitationMmH = 200.0f;
inline constexpr float kMaxWindSpeedMps = 60.0f;
inline constexpr float kMinTemperatureC = -60.0f;
inline constexpr float kMaxTemperatureC = 60.0f;
inline constexpr float kMaxTransitionSeconds = 3600.0f;
inline constexpr float kStormMinWindMps = 15.0f;
inline constexpr float kFogMinDensity = 0.2f;
inline constexpr float kCloudyMinCover = 0.3f;
inline constexpr float kClearMaxCover = 0.3f;
inline constexpr float kSnowMaxTemperatureC = 5.0f;
inline constexpr float kRainMinTemperatureC = -5.0f;

enum class WeatherState {
  Clear,
  Cloudy,
  Rain,
  Snow,
  Fog,
  Storm,
};

inline const char* weather_state_name(WeatherState state) {
  switch (state) {
    case WeatherState::Clear: return "clear";
    case WeatherState::Cloudy: return "cloudy";
    case WeatherState::Rain: return "rain";
    case WeatherState::Snow: return "snow";
    case WeatherState::Fog: return "fog";
    case WeatherState::Storm: return "storm";
  }
  return "unknown";
}

enum class DayPeriod { Night, Dawn, Day, Dusk };

inline const char* day_period_name(DayPeriod period) {
  switch (period) {
    case DayPeriod::Night: return "night";
    case DayPeriod::Dawn: return "dawn";
    case DayPeriod::Day: return "day";
    case DayPeriod::Dusk: return "dusk";
  }
  return "unknown";
}

// Deterministic period from time of day alone; this
// is an authoring label, not an astronomical model.
inline DayPeriod day_period(float time_of_day_hours) {
  if (time_of_day_hours < 5.0f || time_of_day_hours >= 20.0f)
    return DayPeriod::Night;
  if (time_of_day_hours < 8.0f) return DayPeriod::Dawn;
  if (time_of_day_hours < 17.0f) return DayPeriod::Day;
  return DayPeriod::Dusk;
}

struct WeatherSettings {
  WeatherState state = WeatherState::Clear;
  float precipitation_mm_h = 0.0f;
  float wind_speed_mps = 3.0f;
  // Compass direction the wind blows toward,
  // degrees in [0, 360).
  float wind_direction_deg = 180.0f;
  // Normalised fog density in [0, 1].
  float fog_density = 0.0f;
  float temperature_c = 20.0f;
  // Relative humidity, percent in [0, 100].
  float humidity_percent = 45.0f;
  // Cloud cover fraction in [0, 1].
  float cloud_cover = 0.1f;
  // Local time of day, hours in [0, 24).
  float time_of_day_hours = 12.0f;
  float sun_elevation_deg = 55.0f;  // [-90, 90]
  float sun_azimuth_deg = 180.0f;   // [0, 360)
  float transition_seconds = 10.0f;
  bool operator==(const WeatherSettings& o) const {
    return state == o.state &&
           precipitation_mm_h == o.precipitation_mm_h &&
           wind_speed_mps == o.wind_speed_mps &&
           wind_direction_deg == o.wind_direction_deg &&
           fog_density == o.fog_density &&
           temperature_c == o.temperature_c &&
           humidity_percent == o.humidity_percent &&
           cloud_cover == o.cloud_cover &&
           time_of_day_hours == o.time_of_day_hours &&
           sun_elevation_deg == o.sun_elevation_deg &&
           sun_azimuth_deg == o.sun_azimuth_deg &&
           transition_seconds == o.transition_seconds;
  }
};

struct WeatherPreset {
  std::string id;
  WeatherSettings settings;
  bool operator==(const WeatherPreset& o) const {
    return id == o.id && settings == o.settings;
  }
};

struct WeatherPanel {
  WeatherSettings current;
  std::vector<WeatherPreset> presets;
  // Plain caliber: authoring data only, never pushed
  // into scene rendering by this layer.
  bool applied_to_scene = false;
  const WeatherPreset* find_preset(const std::string& id) const {
    for (const WeatherPreset& preset : presets)
      if (preset.id == id) return &preset;
    return nullptr;
  }
  bool operator==(const WeatherPanel& o) const {
    return current == o.current && presets == o.presets &&
           applied_to_scene == o.applied_to_scene;
  }
};

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline std::string fmt(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g",
                static_cast<double>(value));
  return buf;
}
inline std::string range(const char* name, float value,
                         float lo, float hi,
                         bool exclusive_hi = false) {
  const bool bad = !std::isfinite(value) || value < lo ||
                   (exclusive_hi ? value >= hi : value > hi);
  if (!bad) return "";
  return std::string("WeatherFieldOutOfRange:") + name + "=" +
         fmt(value) + ":range=" + fmt(lo) + ".." + fmt(hi) +
         (exclusive_hi ? ":exclusive_high=true" : "");
}
}  // namespace detail

inline std::string validate_settings(
    const WeatherSettings& s) {
  std::string err;
  if (!(err = detail::range("precipitation_mm_h",
                            s.precipitation_mm_h, 0.0f,
                            kMaxPrecipitationMmH))
           .empty())
    return err;
  if (!(err = detail::range("wind_speed_mps", s.wind_speed_mps,
                            0.0f, kMaxWindSpeedMps))
           .empty())
    return err;
  if (!(err = detail::range("wind_direction_deg",
                            s.wind_direction_deg, 0.0f, 360.0f,
                            true))
           .empty())
    return err;
  if (!(err = detail::range("fog_density", s.fog_density, 0.0f,
                            1.0f))
           .empty())
    return err;
  if (!(err = detail::range("temperature_c", s.temperature_c,
                            kMinTemperatureC, kMaxTemperatureC))
           .empty())
    return err;
  if (!(err = detail::range("humidity_percent",
                            s.humidity_percent, 0.0f, 100.0f))
           .empty())
    return err;
  if (!(err = detail::range("cloud_cover", s.cloud_cover, 0.0f,
                            1.0f))
           .empty())
    return err;
  if (!(err = detail::range("time_of_day_hours",
                            s.time_of_day_hours, 0.0f, 24.0f,
                            true))
           .empty())
    return err;
  if (!(err = detail::range("sun_elevation_deg",
                            s.sun_elevation_deg, -90.0f, 90.0f))
           .empty())
    return err;
  if (!(err = detail::range("sun_azimuth_deg",
                            s.sun_azimuth_deg, 0.0f, 360.0f,
                            true))
           .empty())
    return err;
  if (!(err = detail::range("transition_seconds",
                            s.transition_seconds, 0.0f,
                            kMaxTransitionSeconds))
           .empty())
    return err;
  // Cross-field state rules: the named state must
  // agree with the numbers that define it.
  const std::string state =
      std::string(":state=") + weather_state_name(s.state);
  switch (s.state) {
    case WeatherState::Clear:
      if (s.precipitation_mm_h > 0.0f)
        return "WeatherStateContradiction" + state +
               ":precipitation_mm_h=" +
               detail::fmt(s.precipitation_mm_h) +
               ":expected=0";
      if (s.cloud_cover > kClearMaxCover)
        return "WeatherStateContradiction" + state +
               ":cloud_cover=" + detail::fmt(s.cloud_cover) +
               ":max=" + detail::fmt(kClearMaxCover);
      break;
    case WeatherState::Cloudy:
      if (s.precipitation_mm_h > 0.0f)
        return "WeatherStateContradiction" + state +
               ":precipitation_mm_h=" +
               detail::fmt(s.precipitation_mm_h) +
               ":expected=0";
      if (s.cloud_cover < kCloudyMinCover)
        return "WeatherStateContradiction" + state +
               ":cloud_cover=" + detail::fmt(s.cloud_cover) +
               ":min=" + detail::fmt(kCloudyMinCover);
      break;
    case WeatherState::Rain:
      if (s.precipitation_mm_h <= 0.0f)
        return "WeatherStateContradiction" + state +
               ":precipitation_mm_h=" +
               detail::fmt(s.precipitation_mm_h) +
               ":expected=>0";
      if (s.temperature_c < kRainMinTemperatureC)
        return "WeatherStateContradiction" + state +
               ":temperature_c=" +
               detail::fmt(s.temperature_c) + ":min=" +
               detail::fmt(kRainMinTemperatureC) +
               ":use=snow";
      break;
    case WeatherState::Snow:
      if (s.precipitation_mm_h <= 0.0f)
        return "WeatherStateContradiction" + state +
               ":precipitation_mm_h=" +
               detail::fmt(s.precipitation_mm_h) +
               ":expected=>0";
      if (s.temperature_c > kSnowMaxTemperatureC)
        return "WeatherStateContradiction" + state +
               ":temperature_c=" +
               detail::fmt(s.temperature_c) + ":max=" +
               detail::fmt(kSnowMaxTemperatureC) +
               ":use=rain";
      break;
    case WeatherState::Fog:
      if (s.fog_density < kFogMinDensity)
        return "WeatherStateContradiction" + state +
               ":fog_density=" + detail::fmt(s.fog_density) +
               ":min=" + detail::fmt(kFogMinDensity);
      break;
    case WeatherState::Storm:
      if (s.wind_speed_mps < kStormMinWindMps)
        return "WeatherStateContradiction" + state +
               ":wind_speed_mps=" +
               detail::fmt(s.wind_speed_mps) + ":min=" +
               detail::fmt(kStormMinWindMps);
      if (s.precipitation_mm_h <= 0.0f)
        return "WeatherStateContradiction" + state +
               ":precipitation_mm_h=" +
               detail::fmt(s.precipitation_mm_h) +
               ":expected=>0";
      break;
  }
  // Sun / time sanity gate (authoring heuristic, not
  // astronomy): a high sun at deep night or a deep
  // below-horizon sun at midday is a typo, refused
  // by name rather than rendered as authored.
  const bool deep_night =
      s.time_of_day_hours < 4.0f || s.time_of_day_hours >= 21.0f;
  const bool midday = s.time_of_day_hours >= 11.0f &&
                      s.time_of_day_hours < 14.0f;
  if (deep_night && s.sun_elevation_deg > 45.0f)
    return "WeatherSunTimeMismatch:time_of_day_hours=" +
           detail::fmt(s.time_of_day_hours) +
           ":sun_elevation_deg=" +
           detail::fmt(s.sun_elevation_deg) +
           ":period=" +
           day_period_name(day_period(s.time_of_day_hours));
  if (midday && s.sun_elevation_deg < -45.0f)
    return "WeatherSunTimeMismatch:time_of_day_hours=" +
           detail::fmt(s.time_of_day_hours) +
           ":sun_elevation_deg=" +
           detail::fmt(s.sun_elevation_deg) +
           ":period=" +
           day_period_name(day_period(s.time_of_day_hours));
  return "";
}

inline std::string validate_preset(const WeatherPreset& preset) {
  if (!detail::valid_id(preset.id))
    return "WeatherPresetIdInvalid:id=" + preset.id;
  const std::string err = validate_settings(preset.settings);
  if (!err.empty()) return err + ":preset_id=" + preset.id;
  return "";
}

inline std::string validate_panel(const WeatherPanel& panel) {
  if (panel.applied_to_scene)
    return "WeatherAppliedToSceneInDataLayer:"
           "applied_to_scene=true:expected=false";
  const std::string err = validate_settings(panel.current);
  if (!err.empty()) return err;
  if (panel.presets.size() > kMaxPresets)
    return "WeatherPresetCountInvalid:count=" +
           std::to_string(panel.presets.size()) + ":max=" +
           std::to_string(kMaxPresets);
  for (std::size_t i = 0; i < panel.presets.size(); ++i) {
    const std::string preset_err =
        validate_preset(panel.presets[i]);
    if (!preset_err.empty()) return preset_err;
    for (std::size_t j = i + 1; j < panel.presets.size(); ++j)
      if (panel.presets[j].id == panel.presets[i].id)
        return "WeatherPresetIdDuplicate:id=" +
               panel.presets[i].id;
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_current(WeatherPanel* panel,
                               const WeatherSettings& settings) {
  WeatherPanel next = *panel;
  next.current = settings;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string save_preset(WeatherPanel* panel,
                               const WeatherPreset& preset) {
  WeatherPanel next = *panel;
  next.presets.push_back(preset);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_preset(WeatherPanel* panel,
                                 const WeatherPreset& preset) {
  WeatherPanel next = *panel;
  bool found = false;
  for (WeatherPreset& entry : next.presets)
    if (entry.id == preset.id) {
      entry = preset;
      found = true;
    }
  if (!found) return "WeatherPresetUnknown:id=" + preset.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_preset(WeatherPanel* panel,
                                 const std::string& id) {
  if (panel->find_preset(id) == nullptr)
    return "WeatherPresetUnknown:id=" + id;
  WeatherPanel next = *panel;
  std::vector<WeatherPreset> kept;
  for (const WeatherPreset& entry : next.presets)
    if (entry.id != id) kept.push_back(entry);
  next.presets = kept;
  *panel = next;
  return "";
}
// Applying a preset only replaces the authored
// current settings; applied_to_scene stays false.
inline std::string apply_preset(WeatherPanel* panel,
                                const std::string& id) {
  const WeatherPreset* preset = panel->find_preset(id);
  if (preset == nullptr)
    return "WeatherPresetUnknown:id=" + id;
  return set_current(panel, preset->settings);
}

struct TransitionPreview {
  std::string error;
  WeatherSettings sampled;
  float t = 0.0f;
  // Preview only: sampled settings are not applied
  // to any scene and may transiently break a state
  // cross-field rule mid-transition (e.g. clear ->
  // rain passes through precipitation > 0 while the
  // discrete state is still clear).
  bool applied_to_scene = false;
  bool ok() const { return error.empty(); }
};

// Deterministic interpolation preview. Linear for
// scalar fields, shortest-arc for compass angles,
// wrapped for time of day; the discrete state flips
// at t >= 0.5. Same inputs always give same output.
inline TransitionPreview preview_transition(
    const WeatherSettings& from, const WeatherSettings& to,
    float t) {
  TransitionPreview preview;
  preview.t = t;
  std::string err = validate_settings(from);
  if (!err.empty()) {
    preview.error = err + ":endpoint=from";
    return preview;
  }
  err = validate_settings(to);
  if (!err.empty()) {
    preview.error = err + ":endpoint=to";
    return preview;
  }
  if (!std::isfinite(t) || t < 0.0f || t > 1.0f) {
    preview.error = "WeatherTransitionTOutOfRange:t=" +
                    detail::fmt(t) + ":range=0..1";
    return preview;
  }
  const auto lerp = [t](float a, float b) {
    return a + (b - a) * t;
  };
  const auto lerp_angle = [t](float a, float b) {
    float delta = b - a;
    while (delta > 180.0f) delta -= 360.0f;
    while (delta <= -180.0f) delta += 360.0f;
    float value = a + delta * t;
    while (value >= 360.0f) value -= 360.0f;
    while (value < 0.0f) value += 360.0f;
    return value;
  };
  const auto lerp_time = [t](float a, float b) {
    float delta = b - a;
    while (delta > 12.0f) delta -= 24.0f;
    while (delta <= -12.0f) delta += 24.0f;
    float value = a + delta * t;
    while (value >= 24.0f) value -= 24.0f;
    while (value < 0.0f) value += 24.0f;
    return value;
  };
  WeatherSettings& s = preview.sampled;
  s.state = t < 0.5f ? from.state : to.state;
  s.precipitation_mm_h =
      lerp(from.precipitation_mm_h, to.precipitation_mm_h);
  s.wind_speed_mps = lerp(from.wind_speed_mps, to.wind_speed_mps);
  s.wind_direction_deg =
      lerp_angle(from.wind_direction_deg, to.wind_direction_deg);
  s.fog_density = lerp(from.fog_density, to.fog_density);
  s.temperature_c = lerp(from.temperature_c, to.temperature_c);
  s.humidity_percent =
      lerp(from.humidity_percent, to.humidity_percent);
  s.cloud_cover = lerp(from.cloud_cover, to.cloud_cover);
  s.time_of_day_hours =
      lerp_time(from.time_of_day_hours, to.time_of_day_hours);
  s.sun_elevation_deg =
      lerp(from.sun_elevation_deg, to.sun_elevation_deg);
  s.sun_azimuth_deg =
      lerp_angle(from.sun_azimuth_deg, to.sun_azimuth_deg);
  s.transition_seconds =
      lerp(from.transition_seconds, to.transition_seconds);
  return preview;
}

// Pushing weather into scene rendering is outside
// the data layer and is refused by name.
inline std::string apply_to_scene(const WeatherPanel& panel) {
  return "WeatherApplyToSceneRefused:applied_to_scene=" +
         std::string(panel.applied_to_scene ? "true" : "false") +
         ":real_scene_weather=NOT_VERIFIED";
}

inline std::string describe_panel(const WeatherPanel& panel) {
  return std::string("WeatherPanel state=") +
         weather_state_name(panel.current.state) +
         " precipitation_mm_h=" +
         detail::fmt(panel.current.precipitation_mm_h) +
         " wind_speed_mps=" +
         detail::fmt(panel.current.wind_speed_mps) +
         " fog_density=" +
         detail::fmt(panel.current.fog_density) +
         " temperature_c=" +
         detail::fmt(panel.current.temperature_c) +
         " time_of_day_hours=" +
         detail::fmt(panel.current.time_of_day_hours) +
         " period=" +
         day_period_name(
             day_period(panel.current.time_of_day_hours)) +
         " presets=" + std::to_string(panel.presets.size()) +
         " applied_to_scene=false"
         " real_window=NOT_VERIFIED"
         " real_scene_weather=NOT_VERIFIED";
}

}  // namespace wf::editor::weather64
