#pragma once

// Shuttleforge editor, 162nd cut B group
// (2026-12-27): weather preset / day-night curve
// upgrade (weather preset definitions, a 24h
// day-night key curve and preset transitions,
// diagnostics data layer), mounted as a section
// of the existing Weather panel (panels78
// draw_weather over weather64, below the
// weather64 current settings / presets /
// transition preview), not a new panel: the
// Weather panel already authors weather64
// settings, so the upgraded preset / curve /
// transition definitions live beside them.
// Registry stays 68, the editor i18n table stays
// 114 entries and the CJK atlas merge stays 359
// (English section copy, ripple zero asserted in
// tests). editor_app.cpp unchanged.
//
// What this adds over weather64 (which authors
// one current setting plus flat presets and a
// two-settings transition preview):
//   - weather preset definitions: id / name /
//     category (clear, overcast, rain, storm,
//     snow or fog) and authored parameters with
//     stated legal domains -- cloud cover and
//     humidity and fog density in permille
//     [0, 1000], precipitation in milli mm/h
//     [0, 200000], wind speed in milli m/s
//     [0, 60000], wind direction in milli
//     degrees [0, 360000) toward which the wind
//     blows, visibility in metres [0, 100000]
//     and temperature in milli degrees C
//     [-60000, 60000]. A parameter outside its
//     legal domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an
//     edit that would author one is refused by
//     name. The category must also agree with
//     the numbers that define it (clear: no
//     precipitation and cloud at most 300
//     permille; overcast: no precipitation and
//     cloud at least 600; rain: precipitation
//     above zero and temperature at least
//     -5000; storm: precipitation above zero
//     and wind at least 15000; snow:
//     precipitation above zero and temperature
//     at most 5000; fog: visibility at most
//     1000 m and fog density at least 200),
//     else CategoryConflict;
//   - day-night curves: id / name and 24h key
//     points (minute of day in [0, 1440), sun
//     elevation in milli degrees [-90000,
//     90000], light intensity and ambient in
//     permille [0, 1000], colour temperature in
//     kelvin [1000, 12000]). Key minutes must
//     be strictly increasing (CurveKeyOrder);
//     evaluation is a pure linear interpolation
//     between the surrounding keys and wraps
//     across midnight: before the first key it
//     interpolates from the last key shifted by
//     -1440 minutes, after the last key toward
//     the first key shifted by +1440, so 23:00
//     and 01:00 blend through the night keys
//     with no seam at 00:00. The queried minute
//     itself wraps modulo 1440 (1440 is 00:00,
//     -60 is 23:00). A single key authors a
//     constant day only when the authored
//     maximum gap allows the 1440-minute wrap
//     gap; any gap (wrap gap included) above
//     the authored max_curve_gap_minutes is a
//     CurveGap diagnostic, and an empty curve
//     is EmptyCurve;
//   - preset transitions: id / name, from and
//     to preset references, duration_ms in
//     [1, 3600000] and an easing (linear,
//     ease_in, ease_out, ease_in_out or
//     smoothstep). Unknown endpoints are
//     UnknownPresetReference, a transition from
//     a preset to itself is
//     SamePresetTransition and an out-of-domain
//     duration is InvalidTransitionDuration.
//     Sampling is a pure function of elapsed
//     milliseconds: eased t interpolates every
//     numeric parameter (wind direction along
//     the shortest arc), and the discrete
//     category flips to the target at eased
//     t >= 0.5, as in weather64's preview.
//     Elapsed outside [0, duration] is withheld
//     by name, never clamped;
//   - pure-function data layer: preset, curve
//     and transition evaluation withheld by
//     name under a diagnostic that makes the
//     figure untrustworthy, never guessed. An
//     empty name does not withhold a figure;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 / buff161 paradigm),
//     15 kinds: duplicate preset / curve /
//     transition id, empty preset / curve /
//     transition name, parameter out of range,
//     category conflict, empty curve, curve key
//     order, curve gap, unknown preset
//     reference, invalid transition duration,
//     same-preset transition and authored
//     capacity exceeded. Each is named and can
//     be healed one at a time, strictly
//     reducing the count, until summary ok;
//     placeholder heals are disclosed in the
//     healed line;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize162). Pre-existing
//     diagnostics never block unrelated edits or
//     heals; preset parameters, a curve key and
//     a transition are authored atomically so no
//     intermediate diagnostic is created, and
//     renaming a preset rewrites transition
//     references in the same transaction;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime weather simulation
// NOT_DONE (nothing here simulates weather,
// advances time of day, blends a live sky or
// fog, or touches a game world; definitions are
// authored data and pure functions only, and
// weather64 applied_to_scene stays false),
// persistence NOT_DONE (serialize162 is canonical
// in-memory text, not a saved format), real
// window / real click / GPU NOT_VERIFIED. A3
// unauthorized, no AiPolicy widened, no claim of
// surpassing UE.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::weather162 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInWeatherPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeWeatherDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredWeatherOnly = true;
inline constexpr std::size_t kAppPanelCount162 = 68;
inline constexpr std::size_t kI18nEntryCount162 = 114;
inline constexpr std::size_t kCjkMergeCount162 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxPresets162 = 256;
inline constexpr std::size_t kMaxCurves162 = 128;
inline constexpr std::size_t kMaxKeysPerCurve162 = 96;
inline constexpr std::size_t kMaxTransitions162 = 256;
inline constexpr std::size_t kMaxIdLength162 = 64;
inline constexpr std::size_t kMaxNameLength162 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMaxPermille162 = 1000;
inline constexpr std::int64_t kMaxPrecipMilli162 = 200000;
inline constexpr std::int64_t kMaxWindMilli162 = 60000;
inline constexpr std::int64_t kWindDirMilliTurn162 = 360000;
inline constexpr std::int64_t kMaxVisibilityM162 = 100000;
inline constexpr std::int64_t kMinTempMilli162 = -60000;
inline constexpr std::int64_t kMaxTempMilli162 = 60000;
inline constexpr std::int64_t kMinutesPerDay162 = 1440;
inline constexpr std::int64_t kMinSunMilliDeg162 = -90000;
inline constexpr std::int64_t kMaxSunMilliDeg162 = 90000;
inline constexpr std::int64_t kMinColorTempK162 = 1000;
inline constexpr std::int64_t kMaxColorTempK162 = 12000;
inline constexpr std::int64_t kMaxTransitionMs162 = 3600000;

enum class Category162 {
  Clear,
  Overcast,
  Rain,
  Storm,
  Snow,
  Fog,
};

inline const char* category_name162(Category162 category) {
  switch (category) {
    case Category162::Clear: return "clear";
    case Category162::Overcast: return "overcast";
    case Category162::Rain: return "rain";
    case Category162::Storm: return "storm";
    case Category162::Snow: return "snow";
    case Category162::Fog: return "fog";
  }
  return "clear";
}

enum class Easing162 {
  Linear,
  EaseIn,
  EaseOut,
  EaseInOut,
  Smoothstep,
};

inline const char* easing_name162(Easing162 easing) {
  switch (easing) {
    case Easing162::Linear: return "linear";
    case Easing162::EaseIn: return "ease_in";
    case Easing162::EaseOut: return "ease_out";
    case Easing162::EaseInOut: return "ease_in_out";
    case Easing162::Smoothstep: return "smoothstep";
  }
  return "linear";
}

// Eased t for a raw t in [0, 1], pure.
inline double eased_t162(Easing162 easing, double t) {
  switch (easing) {
    case Easing162::Linear: return t;
    case Easing162::EaseIn: return t * t;
    case Easing162::EaseOut: return 1.0 - (1.0 - t) * (1.0 - t);
    case Easing162::EaseInOut:
      return t < 0.5 ? 2.0 * t * t
                     : 1.0 - ((-2.0 * t + 2.0) *
                              (-2.0 * t + 2.0)) /
                                 2.0;
    case Easing162::Smoothstep: return t * t * (3.0 - 2.0 * t);
  }
  return t;
}

enum class DiagnosticKind162 {
  DuplicatePresetId,
  DuplicateCurveId,
  DuplicateTransitionId,
  EmptyPresetName,
  EmptyCurveName,
  EmptyTransitionName,
  ParameterOutOfRange,
  CategoryConflict,
  EmptyCurve,
  CurveKeyOrder,
  CurveGap,
  UnknownPresetReference,
  InvalidTransitionDuration,
  SamePresetTransition,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name162(
    DiagnosticKind162 kind) {
  switch (kind) {
    case DiagnosticKind162::DuplicatePresetId:
      return "DuplicatePresetId";
    case DiagnosticKind162::DuplicateCurveId:
      return "DuplicateCurveId";
    case DiagnosticKind162::DuplicateTransitionId:
      return "DuplicateTransitionId";
    case DiagnosticKind162::EmptyPresetName:
      return "EmptyPresetName";
    case DiagnosticKind162::EmptyCurveName:
      return "EmptyCurveName";
    case DiagnosticKind162::EmptyTransitionName:
      return "EmptyTransitionName";
    case DiagnosticKind162::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind162::CategoryConflict:
      return "CategoryConflict";
    case DiagnosticKind162::EmptyCurve: return "EmptyCurve";
    case DiagnosticKind162::CurveKeyOrder:
      return "CurveKeyOrder";
    case DiagnosticKind162::CurveGap: return "CurveGap";
    case DiagnosticKind162::UnknownPresetReference:
      return "UnknownPresetReference";
    case DiagnosticKind162::InvalidTransitionDuration:
      return "InvalidTransitionDuration";
    case DiagnosticKind162::SamePresetTransition:
      return "SamePresetTransition";
    case DiagnosticKind162::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err162(const char* name,
                          const std::string& detail) {
  return std::string("Weather162") + name + ":" + detail;
}
inline bool valid_id162(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength162) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline bool blank162(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free162(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp162(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
inline std::int64_t lerp_round162(std::int64_t a,
                                  std::int64_t b, double t) {
  return static_cast<std::int64_t>(std::llround(
      static_cast<double>(a) +
      (static_cast<double>(b) - static_cast<double>(a)) * t));
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Preset162 {
  std::string id;
  std::string name;
  Category162 category = Category162::Clear;
  std::int64_t cloud_permille = 100;
  std::int64_t precip_milli_mm_h = 0;
  std::int64_t wind_milli_mps = 3000;
  // Direction the wind blows toward, milli degrees
  // in [0, 360000).
  std::int64_t wind_dir_milli_deg = 90000;
  std::int64_t visibility_m = 20000;
  std::int64_t temperature_milli_c = 18000;
  std::int64_t humidity_permille = 450;
  std::int64_t fog_permille = 0;
  bool operator==(const Preset162& o) const {
    return id == o.id && name == o.name &&
           category == o.category &&
           cloud_permille == o.cloud_permille &&
           precip_milli_mm_h == o.precip_milli_mm_h &&
           wind_milli_mps == o.wind_milli_mps &&
           wind_dir_milli_deg == o.wind_dir_milli_deg &&
           visibility_m == o.visibility_m &&
           temperature_milli_c == o.temperature_milli_c &&
           humidity_permille == o.humidity_permille &&
           fog_permille == o.fog_permille;
  }
};

struct CurveKey162 {
  std::int64_t minute = 0;  // [0, 1440)
  std::int64_t sun_milli_deg = 0;
  std::int64_t light_permille = 0;
  std::int64_t color_temp_k = 6500;
  std::int64_t ambient_permille = 0;
  bool operator==(const CurveKey162& o) const {
    return minute == o.minute &&
           sun_milli_deg == o.sun_milli_deg &&
           light_permille == o.light_permille &&
           color_temp_k == o.color_temp_k &&
           ambient_permille == o.ambient_permille;
  }
};

struct Curve162 {
  std::string id;
  std::string name;
  std::vector<CurveKey162> keys;
  bool operator==(const Curve162& o) const {
    return id == o.id && name == o.name && keys == o.keys;
  }
};

struct Transition162 {
  std::string id;
  std::string name;
  std::string from_preset;
  std::string to_preset;
  std::int64_t duration_ms = 60000;
  Easing162 easing = Easing162::EaseInOut;
  bool operator==(const Transition162& o) const {
    return id == o.id && name == o.name &&
           from_preset == o.from_preset &&
           to_preset == o.to_preset &&
           duration_ms == o.duration_ms && easing == o.easing;
  }
};

struct State162 {
  std::size_t capacity = 64;  // authored preset rows
  // Authored key bound per curve.
  std::size_t max_keys_per_curve = 48;
  // Authored largest allowed gap between curve
  // keys, wrap gap included, in minutes.
  std::int64_t max_curve_gap_minutes = 360;
  std::vector<Preset162> presets;
  std::vector<Curve162> curves;
  std::vector<Transition162> transitions;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // Duplicate*Id diagnostic, never silently used.
  const Preset162* find_preset(const std::string& id) const {
    for (const Preset162& preset : presets)
      if (preset.id == id) return &preset;
    return nullptr;
  }
  const Curve162* find_curve(const std::string& id) const {
    for (const Curve162& curve : curves)
      if (curve.id == id) return &curve;
    return nullptr;
  }
  const Transition162* find_transition(
      const std::string& id) const {
    for (const Transition162& transition : transitions)
      if (transition.id == id) return &transition;
    return nullptr;
  }
  bool operator==(const State162& o) const {
    return capacity == o.capacity &&
           max_keys_per_curve == o.max_keys_per_curve &&
           max_curve_gap_minutes == o.max_curve_gap_minutes &&
           presets == o.presets && curves == o.curves &&
           transitions == o.transitions &&
           authored_only == o.authored_only;
  }
};

inline State162 make_default_state162() { return State162(); }

inline Preset162 make_preset162(
    const std::string& id, const std::string& name,
    Category162 category, std::int64_t cloud_permille,
    std::int64_t precip_milli_mm_h,
    std::int64_t wind_milli_mps,
    std::int64_t wind_dir_milli_deg,
    std::int64_t visibility_m,
    std::int64_t temperature_milli_c,
    std::int64_t humidity_permille,
    std::int64_t fog_permille) {
  Preset162 preset;
  preset.id = id;
  preset.name = name;
  preset.category = category;
  preset.cloud_permille = cloud_permille;
  preset.precip_milli_mm_h = precip_milli_mm_h;
  preset.wind_milli_mps = wind_milli_mps;
  preset.wind_dir_milli_deg = wind_dir_milli_deg;
  preset.visibility_m = visibility_m;
  preset.temperature_milli_c = temperature_milli_c;
  preset.humidity_permille = humidity_permille;
  preset.fog_permille = fog_permille;
  return preset;
}

inline CurveKey162 make_key162(std::int64_t minute,
                               std::int64_t sun_milli_deg,
                               std::int64_t light_permille,
                               std::int64_t color_temp_k,
                               std::int64_t ambient_permille) {
  CurveKey162 key;
  key.minute = minute;
  key.sun_milli_deg = sun_milli_deg;
  key.light_permille = light_permille;
  key.color_temp_k = color_temp_k;
  key.ambient_permille = ambient_permille;
  return key;
}

inline Transition162 make_transition162(
    const std::string& id, const std::string& name,
    const std::string& from_preset,
    const std::string& to_preset, std::int64_t duration_ms,
    Easing162 easing) {
  Transition162 transition;
  transition.id = id;
  transition.name = name;
  transition.from_preset = from_preset;
  transition.to_preset = to_preset;
  transition.duration_ms = duration_ms;
  transition.easing = easing;
  return transition;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Curve
// sampling wraps across midnight (see header);
// transition sampling interpolates at the eased t
// with the category flipping at eased t >= 0.5 and
// wind direction along the shortest arc. The raw
// samplers below assume a usable curve / endpoints;
// the evaluate_* functions withhold by name under
// a diagnostic instead of guessing.
inline std::int64_t wrap_minute162(std::int64_t minute) {
  std::int64_t wrapped = minute % kMinutesPerDay162;
  if (wrapped < 0) wrapped += kMinutesPerDay162;
  return wrapped;
}

struct CurveSample162 {
  std::int64_t minute = 0;  // wrapped [0, 1440)
  std::int64_t sun_milli_deg = 0;
  std::int64_t light_permille = 0;
  std::int64_t color_temp_k = 0;
  std::int64_t ambient_permille = 0;
};

// Linear interpolation between surrounding keys,
// wrapping across midnight. Keys must be non-empty
// and strictly increasing; callers gate on that.
inline CurveSample162 sample_curve_keys162(
    const std::vector<CurveKey162>& keys,
    std::int64_t minute) {
  CurveSample162 sample;
  sample.minute = wrap_minute162(minute);
  if (keys.empty()) return sample;
  const CurveKey162* a = &keys.back();
  const CurveKey162* b = &keys.front();
  std::int64_t a_minute = a->minute - kMinutesPerDay162;
  std::int64_t b_minute = b->minute;
  if (sample.minute >= keys.back().minute) {
    a = &keys.back();
    b = &keys.front();
    a_minute = a->minute;
    b_minute = b->minute + kMinutesPerDay162;
  } else if (sample.minute >= keys.front().minute) {
    for (std::size_t i = 0; i + 1 < keys.size(); ++i) {
      if (sample.minute >= keys[i].minute &&
          sample.minute < keys[i + 1].minute) {
        a = &keys[i];
        b = &keys[i + 1];
        a_minute = a->minute;
        b_minute = b->minute;
        break;
      }
    }
  }
  const double span =
      static_cast<double>(b_minute - a_minute);
  const double t =
      span > 0.0
          ? static_cast<double>(sample.minute - a_minute) /
                span
          : 0.0;
  sample.sun_milli_deg =
      detail::lerp_round162(a->sun_milli_deg,
                            b->sun_milli_deg, t);
  sample.light_permille =
      detail::lerp_round162(a->light_permille,
                            b->light_permille, t);
  sample.color_temp_k =
      detail::lerp_round162(a->color_temp_k,
                            b->color_temp_k, t);
  sample.ambient_permille =
      detail::lerp_round162(a->ambient_permille,
                            b->ambient_permille, t);
  return sample;
}

struct TransitionSample162 {
  std::int64_t eased_permille = 0;
  Category162 category = Category162::Clear;
  std::int64_t cloud_permille = 0;
  std::int64_t precip_milli_mm_h = 0;
  std::int64_t wind_milli_mps = 0;
  std::int64_t wind_dir_milli_deg = 0;
  std::int64_t visibility_m = 0;
  std::int64_t temperature_milli_c = 0;
  std::int64_t humidity_permille = 0;
  std::int64_t fog_permille = 0;
};

inline TransitionSample162 sample_transition162(
    const Preset162& from, const Preset162& to,
    Easing162 easing, double raw_t) {
  const double t = eased_t162(easing, raw_t);
  TransitionSample162 sample;
  sample.eased_permille = static_cast<std::int64_t>(
      std::llround(t * 1000.0));
  sample.category = t < 0.5 ? from.category : to.category;
  sample.cloud_permille = detail::lerp_round162(
      from.cloud_permille, to.cloud_permille, t);
  sample.precip_milli_mm_h = detail::lerp_round162(
      from.precip_milli_mm_h, to.precip_milli_mm_h, t);
  sample.wind_milli_mps = detail::lerp_round162(
      from.wind_milli_mps, to.wind_milli_mps, t);
  std::int64_t delta =
      to.wind_dir_milli_deg - from.wind_dir_milli_deg;
  while (delta > kWindDirMilliTurn162 / 2)
    delta -= kWindDirMilliTurn162;
  while (delta <= -kWindDirMilliTurn162 / 2)
    delta += kWindDirMilliTurn162;
  std::int64_t dir = static_cast<std::int64_t>(std::llround(
      static_cast<double>(from.wind_dir_milli_deg) +
      static_cast<double>(delta) * t));
  dir %= kWindDirMilliTurn162;
  if (dir < 0) dir += kWindDirMilliTurn162;
  sample.wind_dir_milli_deg = dir;
  sample.visibility_m = detail::lerp_round162(
      from.visibility_m, to.visibility_m, t);
  sample.temperature_milli_c = detail::lerp_round162(
      from.temperature_milli_c, to.temperature_milli_c, t);
  sample.humidity_permille = detail::lerp_round162(
      from.humidity_permille, to.humidity_permille, t);
  sample.fog_permille = detail::lerp_round162(
      from.fog_permille, to.fog_permille, t);
  return sample;
}

// Largest key gap of an ordered non-empty curve,
// wrap gap included; zero for an empty curve.
inline std::int64_t max_key_gap162(const Curve162& curve) {
  if (curve.keys.empty()) return 0;
  std::int64_t largest = curve.keys.front().minute +
                         kMinutesPerDay162 -
                         curve.keys.back().minute;
  for (std::size_t i = 0; i + 1 < curve.keys.size(); ++i) {
    const std::int64_t gap =
        curve.keys[i + 1].minute - curve.keys[i].minute;
    if (gap > largest) largest = gap;
  }
  return largest;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state162(const State162& state) {
  if (!state.authored_only)
    return detail::err162("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxPresets162)
    return detail::err162(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_keys_per_curve < 1 ||
      state.max_keys_per_curve > kMaxKeysPerCurve162)
    return detail::err162(
        "MaxKeysInvalid",
        "max_keys_per_curve=" +
            std::to_string(state.max_keys_per_curve));
  if (state.max_curve_gap_minutes < 30 ||
      state.max_curve_gap_minutes > kMinutesPerDay162)
    return detail::err162(
        "MaxCurveGapInvalid",
        "max_curve_gap_minutes=" +
            std::to_string(state.max_curve_gap_minutes));
  if (state.presets.size() > kMaxPresets162)
    return detail::err162(
        "PresetCountOverCap",
        "count=" + std::to_string(state.presets.size()));
  if (state.curves.size() > kMaxCurves162)
    return detail::err162(
        "CurveCountOverCap",
        "count=" + std::to_string(state.curves.size()));
  if (state.transitions.size() > kMaxTransitions162)
    return detail::err162(
        "TransitionCountOverCap",
        "count=" + std::to_string(state.transitions.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -1000000000LL && value <= 1000000000LL;
  };
  for (const Preset162& preset : state.presets) {
    if (!detail::valid_id162(preset.id))
      return detail::err162("PresetIdInvalid",
                            "id=" + preset.id);
    if (preset.name.size() > kMaxNameLength162 ||
        !detail::control_free162(preset.name))
      return detail::err162("PresetNameInvalid",
                            "id=" + preset.id);
    if (!wide(preset.cloud_permille) ||
        !wide(preset.precip_milli_mm_h) ||
        !wide(preset.wind_milli_mps) ||
        !wide(preset.wind_dir_milli_deg) ||
        !wide(preset.visibility_m) ||
        !wide(preset.temperature_milli_c) ||
        !wide(preset.humidity_permille) ||
        !wide(preset.fog_permille))
      return detail::err162("PresetParameterInvalid",
                            "id=" + preset.id);
  }
  for (const Curve162& curve : state.curves) {
    if (!detail::valid_id162(curve.id))
      return detail::err162("CurveIdInvalid",
                            "id=" + curve.id);
    if (curve.name.size() > kMaxNameLength162 ||
        !detail::control_free162(curve.name))
      return detail::err162("CurveNameInvalid",
                            "id=" + curve.id);
    if (curve.keys.size() > kMaxKeysPerCurve162)
      return detail::err162(
          "KeyCountOverCap",
          "id=" + curve.id + ":count=" +
              std::to_string(curve.keys.size()));
    for (const CurveKey162& key : curve.keys) {
      if (!wide(key.minute) || !wide(key.sun_milli_deg) ||
          !wide(key.light_permille) ||
          !wide(key.color_temp_k) ||
          !wide(key.ambient_permille))
        return detail::err162("CurveKeyInvalid",
                              "id=" + curve.id);
    }
  }
  for (const Transition162& transition : state.transitions) {
    if (!detail::valid_id162(transition.id))
      return detail::err162("TransitionIdInvalid",
                            "id=" + transition.id);
    if (transition.name.size() > kMaxNameLength162 ||
        !detail::control_free162(transition.name))
      return detail::err162("TransitionNameInvalid",
                            "id=" + transition.id);
    if (!detail::valid_id162(transition.from_preset) ||
        !detail::valid_id162(transition.to_preset))
      return detail::err162(
          "TransitionReferenceInvalid",
          "id=" + transition.id +
              ":from=" + transition.from_preset +
              ":to=" + transition.to_preset);
    if (!wide(transition.duration_ms))
      return detail::err162("TransitionDurationInvalid",
                            "id=" + transition.id);
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic162 {
  DiagnosticKind162 kind =
      DiagnosticKind162::ParameterOutOfRange;
  std::string entity;     // preset / curve / transition
  std::string subject;    // entity id
  std::string reference;  // defect field / endpoint
  std::size_t index = 0;       // row in its table
  std::size_t sub_index = 0;   // key row, when relevant
  std::string detail;          // full named line
};

namespace detail {
inline Diagnostic162 make_diagnostic162(
    DiagnosticKind162 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic162 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err162(diagnostic_kind_name162(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain162 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive, unless exclusive_hi
  bool exclusive_hi;
};
inline std::vector<ParamDomain162> preset_domains162(
    const Preset162& preset) {
  std::vector<ParamDomain162> domains;
  domains.push_back(
      {"cloud_permille", preset.cloud_permille, 0,
       kMaxPermille162, false});
  domains.push_back(
      {"precip_milli_mm_h", preset.precip_milli_mm_h, 0,
       kMaxPrecipMilli162, false});
  domains.push_back(
      {"wind_milli_mps", preset.wind_milli_mps, 0,
       kMaxWindMilli162, false});
  domains.push_back(
      {"wind_dir_milli_deg", preset.wind_dir_milli_deg, 0,
       kWindDirMilliTurn162, true});
  domains.push_back(
      {"visibility_m", preset.visibility_m, 0,
       kMaxVisibilityM162, false});
  domains.push_back(
      {"temperature_milli_c", preset.temperature_milli_c,
       kMinTempMilli162, kMaxTempMilli162, false});
  domains.push_back(
      {"humidity_permille", preset.humidity_permille, 0,
       kMaxPermille162, false});
  domains.push_back(
      {"fog_permille", preset.fog_permille, 0,
       kMaxPermille162, false});
  return domains;
}
inline std::vector<ParamDomain162> key_domains162(
    const CurveKey162& key) {
  std::vector<ParamDomain162> domains;
  domains.push_back(
      {"minute", key.minute, 0, kMinutesPerDay162, true});
  domains.push_back(
      {"sun_milli_deg", key.sun_milli_deg,
       kMinSunMilliDeg162, kMaxSunMilliDeg162, false});
  domains.push_back(
      {"light_permille", key.light_permille, 0,
       kMaxPermille162, false});
  domains.push_back(
      {"color_temp_k", key.color_temp_k, kMinColorTempK162,
       kMaxColorTempK162, false});
  domains.push_back(
      {"ambient_permille", key.ambient_permille, 0,
       kMaxPermille162, false});
  return domains;
}
inline bool domain_ok162(const ParamDomain162& domain) {
  if (domain.value < domain.lo) return false;
  return domain.exclusive_hi ? domain.value < domain.hi
                             : domain.value <= domain.hi;
}
// First category rule the preset breaks, as
// field + expectation; empty when it agrees.
inline std::string category_conflict162(
    const Preset162& preset, std::string* field) {
  const auto conflict = [field](const char* name,
                                const std::string& extra) {
    *field = name;
    return extra;
  };
  switch (preset.category) {
    case Category162::Clear:
      if (preset.precip_milli_mm_h > 0)
        return conflict(
            "precip_milli_mm_h",
            "precip_milli_mm_h=" +
                std::to_string(preset.precip_milli_mm_h) +
                ":expected=0");
      if (preset.cloud_permille > 300)
        return conflict(
            "cloud_permille",
            "cloud_permille=" +
                std::to_string(preset.cloud_permille) +
                ":max=300");
      break;
    case Category162::Overcast:
      if (preset.precip_milli_mm_h > 0)
        return conflict(
            "precip_milli_mm_h",
            "precip_milli_mm_h=" +
                std::to_string(preset.precip_milli_mm_h) +
                ":expected=0");
      if (preset.cloud_permille < 600)
        return conflict(
            "cloud_permille",
            "cloud_permille=" +
                std::to_string(preset.cloud_permille) +
                ":min=600");
      break;
    case Category162::Rain:
      if (preset.precip_milli_mm_h <= 0)
        return conflict(
            "precip_milli_mm_h",
            "precip_milli_mm_h=" +
                std::to_string(preset.precip_milli_mm_h) +
                ":expected=>0");
      if (preset.temperature_milli_c < -5000)
        return conflict(
            "temperature_milli_c",
            "temperature_milli_c=" +
                std::to_string(preset.temperature_milli_c) +
                ":min=-5000:use=snow");
      break;
    case Category162::Storm:
      if (preset.precip_milli_mm_h <= 0)
        return conflict(
            "precip_milli_mm_h",
            "precip_milli_mm_h=" +
                std::to_string(preset.precip_milli_mm_h) +
                ":expected=>0");
      if (preset.wind_milli_mps < 15000)
        return conflict(
            "wind_milli_mps",
            "wind_milli_mps=" +
                std::to_string(preset.wind_milli_mps) +
                ":min=15000");
      break;
    case Category162::Snow:
      if (preset.precip_milli_mm_h <= 0)
        return conflict(
            "precip_milli_mm_h",
            "precip_milli_mm_h=" +
                std::to_string(preset.precip_milli_mm_h) +
                ":expected=>0");
      if (preset.temperature_milli_c > 5000)
        return conflict(
            "temperature_milli_c",
            "temperature_milli_c=" +
                std::to_string(preset.temperature_milli_c) +
                ":max=5000:use=rain");
      break;
    case Category162::Fog:
      if (preset.visibility_m > 1000)
        return conflict(
            "visibility_m",
            "visibility_m=" +
                std::to_string(preset.visibility_m) +
                ":max=1000");
      if (preset.fog_permille < 200)
        return conflict(
            "fog_permille",
            "fog_permille=" +
                std::to_string(preset.fog_permille) +
                ":min=200");
      break;
  }
  field->clear();
  return "";
}
inline bool keys_ordered162(const Curve162& curve) {
  for (std::size_t i = 0; i + 1 < curve.keys.size(); ++i)
    if (curve.keys[i + 1].minute <= curve.keys[i].minute)
      return false;
  return true;
}
}  // namespace detail

inline std::vector<Diagnostic162> diagnostics162(
    const State162& state) {
  std::vector<Diagnostic162> out;
  if (state.presets.size() > state.capacity) {
    out.push_back(detail::make_diagnostic162(
        DiagnosticKind162::CapacityExceeded, "preset",
        "presets", "capacity", state.presets.size(), 0,
        "presets=" + std::to_string(state.presets.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_presets;
  for (std::size_t i = 0; i < state.presets.size(); ++i) {
    const Preset162& preset = state.presets[i];
    if (!seen_presets.insert(preset.id).second) {
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::DuplicatePresetId, "preset",
          preset.id, "id", i, 0,
          "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank162(preset.name)) {
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::EmptyPresetName, "preset",
          preset.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain162& domain :
         detail::preset_domains162(preset)) {
      if (detail::domain_ok162(domain)) continue;
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::ParameterOutOfRange, "preset",
          preset.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi) +
              (domain.exclusive_hi ? ":exclusive_high=true"
                                   : "")));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::category_conflict162(preset, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::CategoryConflict, "preset",
          preset.id, conflict_field, i, 0,
          std::string("category=") +
              category_name162(preset.category) + ":" +
              conflict));
    }
  }
  std::set<std::string> seen_curves;
  for (std::size_t i = 0; i < state.curves.size(); ++i) {
    const Curve162& curve = state.curves[i];
    if (!seen_curves.insert(curve.id).second) {
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::DuplicateCurveId, "curve",
          curve.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;
    }
    if (curve.keys.size() > state.max_keys_per_curve) {
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::CapacityExceeded, "curve",
          curve.id, "keys", i, curve.keys.size(),
          "keys=" + std::to_string(curve.keys.size()) +
              ":max_keys_per_curve=" +
              std::to_string(state.max_keys_per_curve)));
    }
    if (detail::blank162(curve.name)) {
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::EmptyCurveName, "curve",
          curve.id, "name", i, 0, "name=empty"));
    }
    if (curve.keys.empty()) {
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::EmptyCurve, "curve", curve.id,
          "keys", i, 0, "keys=0"));
      continue;
    }
    for (std::size_t k = 0; k < curve.keys.size(); ++k) {
      for (const detail::ParamDomain162& domain :
           detail::key_domains162(curve.keys[k])) {
        if (detail::domain_ok162(domain)) continue;
        out.push_back(detail::make_diagnostic162(
            DiagnosticKind162::ParameterOutOfRange, "curve",
            curve.id, domain.field, i, k,
            "key=" + std::to_string(k) + ":" +
                std::string(domain.field) + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi) +
                (domain.exclusive_hi ? ":exclusive_high=true"
                                     : "")));
      }
    }
    if (!detail::keys_ordered162(curve)) {
      std::size_t at = 0;
      for (std::size_t k = 0; k + 1 < curve.keys.size(); ++k)
        if (curve.keys[k + 1].minute <= curve.keys[k].minute) {
          at = k + 1;
          break;
        }
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::CurveKeyOrder, "curve",
          curve.id, "minute", i, at,
          "key=" + std::to_string(at) + ":minute=" +
              std::to_string(curve.keys[at].minute) +
              ":previous_minute=" +
              std::to_string(curve.keys[at - 1].minute) +
              ":expected=strictly_increasing"));
    } else if (max_key_gap162(curve) >
               state.max_curve_gap_minutes) {
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::CurveGap, "curve", curve.id,
          "gap", i, 0,
          "max_gap_minutes=" +
              std::to_string(max_key_gap162(curve)) +
              ":authored_max=" +
              std::to_string(state.max_curve_gap_minutes)));
    }
  }
  std::set<std::string> seen_transitions;
  for (std::size_t i = 0; i < state.transitions.size(); ++i) {
    const Transition162& transition = state.transitions[i];
    if (!seen_transitions.insert(transition.id).second) {
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::DuplicateTransitionId,
          "transition", transition.id, "id", i, 0,
          "row=" + std::to_string(i)));
      continue;
    }
    if (detail::blank162(transition.name)) {
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::EmptyTransitionName,
          "transition", transition.id, "name", i, 0,
          "name=empty"));
    }
    if (state.find_preset(transition.from_preset) ==
        nullptr) {
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::UnknownPresetReference,
          "transition", transition.id, "from_preset", i, 0,
          "from_preset=" + transition.from_preset +
              ":unknown"));
    }
    if (state.find_preset(transition.to_preset) == nullptr) {
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::UnknownPresetReference,
          "transition", transition.id, "to_preset", i, 1,
          "to_preset=" + transition.to_preset + ":unknown"));
    }
    if (transition.from_preset == transition.to_preset &&
        state.find_preset(transition.from_preset) !=
            nullptr) {
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::SamePresetTransition,
          "transition", transition.id, "to_preset", i, 1,
          "from_preset=" + transition.from_preset +
              ":to_preset=" + transition.to_preset));
    }
    if (transition.duration_ms < 1 ||
        transition.duration_ms > kMaxTransitionMs162) {
      out.push_back(detail::make_diagnostic162(
          DiagnosticKind162::InvalidTransitionDuration,
          "transition", transition.id, "duration_ms", i, 0,
          "duration_ms=" +
              std::to_string(transition.duration_ms) +
              ":range=1.." +
              std::to_string(kMaxTransitionMs162)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count162(
    const State162& state) {
  return diagnostics162(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, category conflict, empty / unordered /
// gapped curve, unknown or same-preset transition
// endpoint, invalid duration, keys over the
// authored bound); it is never guessed. An empty
// name does not withhold a figure.
namespace detail {
inline std::string withheld_reason162(
    const State162& state, const std::string& entity,
    const std::string& subject) {
  std::size_t rows = 0;
  if (entity == "preset") {
    for (const Preset162& row : state.presets)
      if (row.id == subject) ++rows;
    if (rows > 1) return "DuplicatePresetId";
  } else if (entity == "curve") {
    for (const Curve162& row : state.curves)
      if (row.id == subject) ++rows;
    if (rows > 1) return "DuplicateCurveId";
  } else {
    for (const Transition162& row : state.transitions)
      if (row.id == subject) ++rows;
    if (rows > 1) return "DuplicateTransitionId";
  }
  for (const Diagnostic162& diagnostic :
       diagnostics162(state)) {
    if (diagnostic.entity != entity ||
        diagnostic.subject != subject)
      continue;
    switch (diagnostic.kind) {
      case DiagnosticKind162::ParameterOutOfRange:
      case DiagnosticKind162::CategoryConflict:
      case DiagnosticKind162::EmptyCurve:
      case DiagnosticKind162::CurveKeyOrder:
      case DiagnosticKind162::CurveGap:
      case DiagnosticKind162::UnknownPresetReference:
      case DiagnosticKind162::InvalidTransitionDuration:
      case DiagnosticKind162::SamePresetTransition:
      case DiagnosticKind162::CapacityExceeded:
        return diagnostic_kind_name162(diagnostic.kind);
      default:
        break;
    }
  }
  return "";
}
}  // namespace detail

struct PresetEvaluation162 {
  std::string preset_id;
  bool known = false;
  bool withheld = true;
  Category162 category = Category162::Clear;
  std::int64_t cloud_permille = 0;       // known
  std::int64_t precip_milli_mm_h = 0;    // known
  std::int64_t temperature_milli_c = 0;  // known
  std::string status;  // ok / named withheld reason
};

inline PresetEvaluation162 evaluate_preset162(
    const State162& state, const std::string& preset_id) {
  PresetEvaluation162 evaluation;
  evaluation.preset_id = preset_id;
  const Preset162* preset = state.find_preset(preset_id);
  if (preset == nullptr) {
    evaluation.status = detail::err162(
        "EvaluationWithheld",
        "preset=" + preset_id + ":reason=UnknownPreset");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.category = preset->category;
  evaluation.cloud_permille = preset->cloud_permille;
  evaluation.precip_milli_mm_h = preset->precip_milli_mm_h;
  evaluation.temperature_milli_c =
      preset->temperature_milli_c;
  const std::string reason = detail::withheld_reason162(
      state, "preset", preset_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err162(
        "EvaluationWithheld",
        "preset=" + preset_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

struct CurveEvaluation162 {
  std::string curve_id;
  bool known = false;
  bool withheld = true;
  CurveSample162 sample;
  std::string status;
};

inline CurveEvaluation162 evaluate_curve162(
    const State162& state, const std::string& curve_id,
    std::int64_t minute) {
  CurveEvaluation162 evaluation;
  evaluation.curve_id = curve_id;
  const Curve162* curve = state.find_curve(curve_id);
  if (curve == nullptr) {
    evaluation.status = detail::err162(
        "EvaluationWithheld",
        "curve=" + curve_id + ":reason=UnknownCurve");
    return evaluation;
  }
  evaluation.known = true;
  if (!curve->keys.empty() &&
      detail::keys_ordered162(*curve))
    evaluation.sample =
        sample_curve_keys162(curve->keys, minute);
  else
    evaluation.sample.minute = wrap_minute162(minute);
  const std::string reason =
      detail::withheld_reason162(state, "curve", curve_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err162(
        "EvaluationWithheld",
        "curve=" + curve_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

struct TransitionEvaluation162 {
  std::string transition_id;
  bool known = false;
  bool withheld = true;
  TransitionSample162 sample;
  std::string status;
};

inline TransitionEvaluation162 evaluate_transition162(
    const State162& state, const std::string& transition_id,
    std::int64_t elapsed_ms) {
  TransitionEvaluation162 evaluation;
  evaluation.transition_id = transition_id;
  const Transition162* transition =
      state.find_transition(transition_id);
  if (transition == nullptr) {
    evaluation.status = detail::err162(
        "EvaluationWithheld",
        "transition=" + transition_id +
            ":reason=UnknownTransition");
    return evaluation;
  }
  evaluation.known = true;
  std::string reason = detail::withheld_reason162(
      state, "transition", transition_id);
  const Preset162* from =
      state.find_preset(transition->from_preset);
  const Preset162* to =
      state.find_preset(transition->to_preset);
  if (reason.empty() && from != nullptr) {
    const std::string from_reason =
        detail::withheld_reason162(state, "preset",
                                   from->id);
    if (!from_reason.empty())
      reason = "FromPreset:" + from_reason;
  }
  if (reason.empty() && to != nullptr) {
    const std::string to_reason =
        detail::withheld_reason162(state, "preset", to->id);
    if (!to_reason.empty()) reason = "ToPreset:" + to_reason;
  }
  if (reason.empty() &&
      (elapsed_ms < 0 ||
       elapsed_ms > transition->duration_ms))
    reason = "ElapsedOutOfRange";
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err162(
        "EvaluationWithheld",
        "transition=" + transition_id + ":reason=" + reason);
    return evaluation;
  }
  evaluation.withheld = false;
  evaluation.status = "ok";
  evaluation.sample = sample_transition162(
      *from, *to, transition->easing,
      static_cast<double>(elapsed_ms) /
          static_cast<double>(transition->duration_ms));
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct PresetRow162 {
  std::string preset_id;
  std::string name;
  std::string category;
  std::int64_t cloud_permille = 0;
  std::int64_t precip_milli_mm_h = 0;
  std::int64_t wind_milli_mps = 0;
  std::int64_t visibility_m = 0;
  std::int64_t temperature_milli_c = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<PresetRow162> preset_rows162(
    const State162& state) {
  const std::vector<Diagnostic162> diagnostics =
      diagnostics162(state);
  std::vector<PresetRow162> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.presets.size(); ++i) {
    const Preset162& preset = state.presets[i];
    PresetRow162 row;
    row.preset_id = preset.id;
    row.name = preset.name;
    row.category = category_name162(preset.category);
    row.cloud_permille = preset.cloud_permille;
    row.precip_milli_mm_h = preset.precip_milli_mm_h;
    row.wind_milli_mps = preset.wind_milli_mps;
    row.visibility_m = preset.visibility_m;
    row.temperature_milli_c = preset.temperature_milli_c;
    row.status = "ok";
    for (const Diagnostic162& diagnostic : diagnostics) {
      if (diagnostic.entity == "preset" &&
          diagnostic.subject == preset.id &&
          diagnostic.index == i) {
        row.status =
            diagnostic_kind_name162(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(preset.id).second && row.status == "ok")
      row.status = "DuplicatePresetId";
    rows.push_back(row);
  }
  return rows;
}

struct CurveRow162 {
  std::string curve_id;
  std::string name;
  std::size_t key_count = 0;
  std::int64_t max_gap_minutes = 0;
  std::int64_t noon_light_permille = 0;  // known sample
  std::string status;
};

inline std::vector<CurveRow162> curve_rows162(
    const State162& state) {
  const std::vector<Diagnostic162> diagnostics =
      diagnostics162(state);
  std::vector<CurveRow162> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.curves.size(); ++i) {
    const Curve162& curve = state.curves[i];
    CurveRow162 row;
    row.curve_id = curve.id;
    row.name = curve.name;
    row.key_count = curve.keys.size();
    if (!curve.keys.empty() &&
        detail::keys_ordered162(curve)) {
      row.max_gap_minutes = max_key_gap162(curve);
      row.noon_light_permille =
          sample_curve_keys162(curve.keys, 720)
              .light_permille;
    }
    row.status = "ok";
    for (const Diagnostic162& diagnostic : diagnostics) {
      if (diagnostic.entity == "curve" &&
          diagnostic.subject == curve.id &&
          diagnostic.index == i) {
        row.status =
            diagnostic_kind_name162(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(curve.id).second && row.status == "ok")
      row.status = "DuplicateCurveId";
    rows.push_back(row);
  }
  return rows;
}

struct TransitionRow162 {
  std::string transition_id;
  std::string name;
  std::string from_preset;
  std::string to_preset;
  std::int64_t duration_ms = 0;
  std::string easing;
  std::string status;
};

inline std::vector<TransitionRow162> transition_rows162(
    const State162& state) {
  const std::vector<Diagnostic162> diagnostics =
      diagnostics162(state);
  std::vector<TransitionRow162> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.transitions.size();
       ++i) {
    const Transition162& transition = state.transitions[i];
    TransitionRow162 row;
    row.transition_id = transition.id;
    row.name = transition.name;
    row.from_preset = transition.from_preset;
    row.to_preset = transition.to_preset;
    row.duration_ms = transition.duration_ms;
    row.easing = easing_name162(transition.easing);
    row.status = "ok";
    for (const Diagnostic162& diagnostic : diagnostics) {
      if (diagnostic.entity == "transition" &&
          diagnostic.subject == transition.id &&
          diagnostic.index == i) {
        row.status =
            diagnostic_kind_name162(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(transition.id).second &&
        row.status == "ok")
      row.status = "DuplicateTransitionId";
    rows.push_back(row);
  }
  return rows;
}

struct Summary162 {
  std::size_t preset_count = 0;
  std::size_t distinct_preset_count = 0;
  std::size_t curve_count = 0;
  std::size_t distinct_curve_count = 0;
  std::size_t key_count = 0;  // distinct curves
  std::size_t transition_count = 0;
  std::size_t distinct_transition_count = 0;
  // Known contributions of distinct presets (a
  // withheld preset still contributes its authored
  // numbers here, as in loot160 / buff161; the
  // per-preset evaluation is what withholds).
  std::int64_t total_precip_milli_mm_h = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::size_t withheld_preset_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t preset_diag_count = 0;
  std::size_t curve_diag_count = 0;
  std::size_t transition_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary162 summary162(const State162& state) {
  Summary162 summary;
  summary.preset_count = state.presets.size();
  summary.curve_count = state.curves.size();
  summary.transition_count = state.transitions.size();
  std::int64_t temperature_sum = 0;
  std::set<std::string> seen_presets;
  for (const Preset162& preset : state.presets) {
    if (!seen_presets.insert(preset.id).second) continue;
    ++summary.distinct_preset_count;
    summary.total_precip_milli_mm_h +=
        preset.precip_milli_mm_h;
    temperature_sum += preset.temperature_milli_c;
    if (evaluate_preset162(state, preset.id).withheld)
      ++summary.withheld_preset_count;
  }
  if (summary.distinct_preset_count > 0)
    summary.mean_temperature_milli_c =
        temperature_sum /
        static_cast<std::int64_t>(
            summary.distinct_preset_count);
  std::set<std::string> seen_curves;
  for (const Curve162& curve : state.curves) {
    if (!seen_curves.insert(curve.id).second) continue;
    ++summary.distinct_curve_count;
    summary.key_count += curve.keys.size();
  }
  std::set<std::string> seen_transitions;
  for (const Transition162& transition : state.transitions)
    if (seen_transitions.insert(transition.id).second)
      ++summary.distinct_transition_count;
  const std::vector<Diagnostic162> diagnostics =
      diagnostics162(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic162& diagnostic : diagnostics) {
    if (diagnostic.kind ==
        DiagnosticKind162::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "preset")
      ++summary.preset_diag_count;
    else if (diagnostic.entity == "curve")
      ++summary.curve_diag_count;
    else
      ++summary.transition_diag_count;
  }
  summary.status =
      diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Nine preset rows / eight distinct, two curves
// (eight keys) and three transitions, exactly six
// diagnostics: broken_preset authors cloud 1200
// permille (ParameterOutOfRange); dry_rain is rain
// with no precipitation (CategoryConflict); a
// duplicate thick_fog row stands last
// (DuplicatePresetId); broken_curve authors its
// keys out of order (CurveKeyOrder); rain_to_nowhere
// names a missing target preset
// (UnknownPresetReference); fog_to_clear authors a
// zero duration (InvalidTransitionDuration).
// clear_morning, overcast_day, steady_rain,
// summer_storm and light_snow are clean,
// as are day_curve (keys 00:00 / 06:00 / 12:00 /
// 18:00, wrap gap 360) and clear_to_rain. Known
// total precipitation 69000 milli mm/h and mean
// temperature 12000 milli C over the eight
// distinct presets; three preset evaluations are
// withheld by name (broken_preset, dry_rain and
// the duplicated thick_fog). Healing clamps
// the cloud to the legal bound, authors a
// placeholder precipitation, drops the duplicate
// row, sorts the curve keys, reassigns the missing
// target to the first other preset and authors a
// placeholder duration (all disclosed): summary
// ok, eight presets, total precipitation 70000
// milli mm/h, mean temperature 12000 milli C.
inline State162 make_demo_state162() {
  State162 state;
  state.capacity = 64;
  state.max_keys_per_curve = 48;
  state.max_curve_gap_minutes = 360;

  const Preset162 clear = make_preset162(
      "clear_morning", "Clear morning", Category162::Clear,
      100, 0, 3000, 90000, 20000, 18000, 450, 0);
  const Preset162 overcast = make_preset162(
      "overcast_day", "Overcast day", Category162::Overcast,
      850, 0, 5000, 180000, 12000, 15000, 600, 100);
  const Preset162 rain = make_preset162(
      "steady_rain", "Steady rain", Category162::Rain, 900,
      12000, 8000, 210000, 6000, 12000, 850, 100);
  const Preset162 storm = make_preset162(
      "summer_storm", "Summer storm", Category162::Storm,
      950, 45000, 22000, 240000, 3000, 24000, 900, 200);
  const Preset162 snow = make_preset162(
      "light_snow", "Light snow", Category162::Snow, 800,
      4000, 6000, 300000, 4000, -2000, 700, 100);
  const Preset162 fog = make_preset162(
      "thick_fog", "Thick fog", Category162::Fog, 600, 0,
      1000, 45000, 400, 8000, 980, 900);
  const Preset162 broken = make_preset162(
      "broken_preset", "Broken preset", Category162::Rain,
      1200, 8000, 7000, 200000, 5000, 10000, 800, 100);
  const Preset162 dry = make_preset162(
      "dry_rain", "Dry rain", Category162::Rain, 900, 0,
      6000, 190000, 9000, 11000, 700, 50);

  state.presets.push_back(clear);
  state.presets.push_back(overcast);
  state.presets.push_back(rain);
  state.presets.push_back(storm);
  state.presets.push_back(snow);
  state.presets.push_back(fog);
  state.presets.push_back(broken);
  state.presets.push_back(dry);
  state.presets.push_back(fog);  // duplicate row

  Curve162 day;
  day.id = "day_curve";
  day.name = "Day curve";
  day.keys.push_back(make_key162(0, -30000, 50, 3000, 100));
  day.keys.push_back(
      make_key162(360, 0, 300, 3500, 250));
  day.keys.push_back(
      make_key162(720, 60000, 1000, 6500, 400));
  day.keys.push_back(
      make_key162(1080, 0, 300, 3500, 250));

  Curve162 broken_curve;
  broken_curve.id = "broken_curve";
  broken_curve.name = "Broken curve";
  broken_curve.keys.push_back(
      make_key162(0, -30000, 50, 3000, 100));
  broken_curve.keys.push_back(
      make_key162(1080, 0, 300, 3500, 250));
  broken_curve.keys.push_back(
      make_key162(720, 60000, 1000, 6500, 400));
  broken_curve.keys.push_back(
      make_key162(360, 0, 300, 3500, 250));

  state.curves.push_back(day);
  state.curves.push_back(broken_curve);

  state.transitions.push_back(make_transition162(
      "clear_to_rain", "Clear to rain", "clear_morning",
      "steady_rain", 60000, Easing162::EaseInOut));
  state.transitions.push_back(make_transition162(
      "rain_to_nowhere", "Rain to nowhere", "steady_rain",
      "missing_preset", 45000, Easing162::Linear));
  state.transitions.push_back(make_transition162(
      "fog_to_clear", "Fog to clear", "thick_fog",
      "clear_morning", 0, Easing162::Smoothstep));
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte162(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text162(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (safe_byte162(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text162(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte162(static_cast<unsigned char>(c)))
        return false;
      decoded += c;
      ++i;
      continue;
    }
    if (i + 2 >= encoded.size()) return false;
    const auto hex_value = [](char h) -> int {
      if (h >= '0' && h <= '9') return h - '0';
      if (h >= 'A' && h <= 'F') return h - 'A' + 10;
      return -1;  // lowercase escape: non-canonical
    };
    const int hi = hex_value(encoded[i + 1]);
    const int lo = hex_value(encoded[i + 2]);
    if (hi < 0 || lo < 0) return false;
    const unsigned char byte =
        static_cast<unsigned char>(hi * 16 + lo);
    if (safe_byte162(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines162(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields162(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin <= line.size()) {
    const std::size_t space = line.find(' ', begin);
    if (space == std::string::npos) {
      fields.push_back(line.substr(begin));
      break;
    }
    fields.push_back(line.substr(begin, space - begin));
    begin = space + 1;
  }
  return fields;
}
inline bool field_value162(
    const std::vector<std::string>& fields, std::size_t at,
    const char* key, std::string* value) {
  if (at >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[at].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[at].substr(prefix.size());
  return true;
}
// Canonical unsigned decimal: no sign, no leading
// zeros, bounded digits.
inline bool parse_u64_162(const std::string& text,
                          std::uint64_t* out) {
  if (text.empty() || text.size() > 19) return false;
  std::uint64_t value = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    value = value * 10 + static_cast<std::uint64_t>(c - '0');
  }
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_i64_162(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_162(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag162(const std::string& text,
                          bool* out) {
  if (text == "0") {
    *out = false;
    return true;
  }
  if (text == "1") {
    *out = true;
    return true;
  }
  return false;
}
inline std::string malformed162(const std::string& where) {
  return err162("Malformed", where);
}
inline bool category_from162(const std::string& name,
                             Category162* out) {
  if (name == "clear") {
    *out = Category162::Clear;
    return true;
  }
  if (name == "overcast") {
    *out = Category162::Overcast;
    return true;
  }
  if (name == "rain") {
    *out = Category162::Rain;
    return true;
  }
  if (name == "storm") {
    *out = Category162::Storm;
    return true;
  }
  if (name == "snow") {
    *out = Category162::Snow;
    return true;
  }
  if (name == "fog") {
    *out = Category162::Fog;
    return true;
  }
  return false;
}
inline bool easing_from162(const std::string& name,
                           Easing162* out) {
  if (name == "linear") {
    *out = Easing162::Linear;
    return true;
  }
  if (name == "ease_in") {
    *out = Easing162::EaseIn;
    return true;
  }
  if (name == "ease_out") {
    *out = Easing162::EaseOut;
    return true;
  }
  if (name == "ease_in_out") {
    *out = Easing162::EaseInOut;
    return true;
  }
  if (name == "smoothstep") {
    *out = Easing162::Smoothstep;
    return true;
  }
  return false;
}
inline bool parse_count_line162(const std::string& line,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (line.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed162(std::string(head) + "_count_line");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_162(line.substr(prefix.size()), &parsed)) {
    *error =
        malformed162(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed162(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize162(const State162& state) {
  std::string out = "weftforge-weather162 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_keys_per_curve=" +
         std::to_string(state.max_keys_per_curve);
  out += " max_curve_gap_minutes=" +
         std::to_string(state.max_curve_gap_minutes);
  out += "\n";
  out += "presets count=" +
         std::to_string(state.presets.size()) + "\n";
  for (const Preset162& preset : state.presets) {
    out += "preset id=" + preset.id;
    out += " name=" + detail::encode_text162(preset.name);
    out += " category=";
    out += category_name162(preset.category);
    out += " cloud_permille=" +
           std::to_string(preset.cloud_permille);
    out += " precip_milli_mm_h=" +
           std::to_string(preset.precip_milli_mm_h);
    out += " wind_milli_mps=" +
           std::to_string(preset.wind_milli_mps);
    out += " wind_dir_milli_deg=" +
           std::to_string(preset.wind_dir_milli_deg);
    out += " visibility_m=" +
           std::to_string(preset.visibility_m);
    out += " temperature_milli_c=" +
           std::to_string(preset.temperature_milli_c);
    out += " humidity_permille=" +
           std::to_string(preset.humidity_permille);
    out += " fog_permille=" +
           std::to_string(preset.fog_permille);
    out += "\n";
  }
  out += "curves count=" + std::to_string(state.curves.size()) +
         "\n";
  for (const Curve162& curve : state.curves) {
    out += "curve id=" + curve.id;
    out += " name=" + detail::encode_text162(curve.name);
    out += " keys=" + std::to_string(curve.keys.size());
    out += "\n";
    for (const CurveKey162& key : curve.keys) {
      out += "key minute=" + std::to_string(key.minute);
      out += " sun_milli_deg=" +
             std::to_string(key.sun_milli_deg);
      out += " light_permille=" +
             std::to_string(key.light_permille);
      out += " color_temp_k=" +
             std::to_string(key.color_temp_k);
      out += " ambient_permille=" +
             std::to_string(key.ambient_permille);
      out += "\n";
    }
  }
  out += "transitions count=" +
         std::to_string(state.transitions.size()) + "\n";
  for (const Transition162& transition : state.transitions) {
    out += "transition id=" + transition.id;
    out += " name=" + detail::encode_text162(transition.name);
    out += " from_preset=" + transition.from_preset;
    out += " to_preset=" + transition.to_preset;
    out += " duration_ms=" +
           std::to_string(transition.duration_ms);
    out += " easing=";
    out += easing_name162(transition.easing);
    out += "\n";
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, out-of-range parameters,
// unordered keys, unknown references) round-trip
// as diagnostics.
inline std::string deserialize162(const std::string& text,
                                  State162* target) {
  if (target == nullptr)
    return detail::err162("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines162(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-weather162 1")
    return detail::malformed162("header");
  State162 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields162(next());
    std::string authored;
    std::string capacity;
    std::string max_keys;
    std::string max_gap;
    if (fields.size() != 5 || fields[0] != "settings" ||
        !detail::field_value162(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value162(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value162(fields, 3,
                                "max_keys_per_curve",
                                &max_keys) ||
        !detail::field_value162(fields, 4,
                                "max_curve_gap_minutes",
                                &max_gap))
      return detail::malformed162("settings");
    bool authored_only = false;
    if (!detail::parse_flag162(authored, &authored_only))
      return detail::malformed162("settings_authored_only");
    if (!authored_only)
      return detail::err162("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_162(capacity, &parsed) ||
        parsed > kMaxPresets162)
      return detail::malformed162("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_162(max_keys, &parsed) ||
        parsed > kMaxKeysPerCurve162)
      return detail::malformed162("settings_max_keys");
    candidate.max_keys_per_curve =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_162(
            max_gap, &candidate.max_curve_gap_minutes))
      return detail::malformed162("settings_max_gap");
  }
  std::size_t preset_count = 0;
  {
    std::string error;
    if (!detail::parse_count_line162(next(), "presets",
                                     kMaxPresets162,
                                     &preset_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < preset_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields162(next());
    if (fields.size() != 12 || fields[0] != "preset")
      return detail::malformed162("preset_shape");
    Preset162 preset;
    std::string value;
    if (!detail::field_value162(fields, 1, "id", &preset.id))
      return detail::malformed162("preset_id_field");
    if (!detail::field_value162(fields, 2, "name", &value) ||
        !detail::decode_text162(value, &preset.name))
      return detail::malformed162("preset_name_escape");
    if (!detail::field_value162(fields, 3, "category",
                                &value) ||
        !detail::category_from162(value, &preset.category))
      return detail::malformed162("preset_category");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value162(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_162(value, out);
    };
    if (!number(4, "cloud_permille", &preset.cloud_permille))
      return detail::malformed162("preset_cloud_permille");
    if (!number(5, "precip_milli_mm_h",
                &preset.precip_milli_mm_h))
      return detail::malformed162("preset_precip");
    if (!number(6, "wind_milli_mps", &preset.wind_milli_mps))
      return detail::malformed162("preset_wind");
    if (!number(7, "wind_dir_milli_deg",
                &preset.wind_dir_milli_deg))
      return detail::malformed162("preset_wind_dir");
    if (!number(8, "visibility_m", &preset.visibility_m))
      return detail::malformed162("preset_visibility");
    if (!number(9, "temperature_milli_c",
                &preset.temperature_milli_c))
      return detail::malformed162("preset_temperature");
    if (!number(10, "humidity_permille",
                &preset.humidity_permille))
      return detail::malformed162("preset_humidity");
    if (!number(11, "fog_permille", &preset.fog_permille))
      return detail::malformed162("preset_fog");
    candidate.presets.push_back(preset);
  }
  std::size_t curve_count = 0;
  {
    std::string error;
    if (!detail::parse_count_line162(next(), "curves",
                                     kMaxCurves162,
                                     &curve_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < curve_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields162(next());
    if (fields.size() != 4 || fields[0] != "curve")
      return detail::malformed162("curve_shape");
    Curve162 curve;
    std::string value;
    if (!detail::field_value162(fields, 1, "id", &curve.id))
      return detail::malformed162("curve_id_field");
    if (!detail::field_value162(fields, 2, "name", &value) ||
        !detail::decode_text162(value, &curve.name))
      return detail::malformed162("curve_name_escape");
    std::uint64_t key_count = 0;
    if (!detail::field_value162(fields, 3, "keys", &value) ||
        !detail::parse_u64_162(value, &key_count) ||
        key_count > kMaxKeysPerCurve162)
      return detail::malformed162("curve_keys_count");
    for (std::uint64_t k = 0; k < key_count; ++k) {
      const std::vector<std::string> key_fields =
          detail::split_fields162(next());
      if (key_fields.size() != 6 || key_fields[0] != "key")
        return detail::malformed162("key_shape");
      CurveKey162 key;
      const auto number = [&key_fields, &value](
                              std::size_t at_field,
                              const char* name,
                              std::int64_t* out) {
        return detail::field_value162(key_fields, at_field,
                                      name, &value) &&
               detail::parse_i64_162(value, out);
      };
      if (!number(1, "minute", &key.minute))
        return detail::malformed162("key_minute");
      if (!number(2, "sun_milli_deg", &key.sun_milli_deg))
        return detail::malformed162("key_sun");
      if (!number(3, "light_permille", &key.light_permille))
        return detail::malformed162("key_light");
      if (!number(4, "color_temp_k", &key.color_temp_k))
        return detail::malformed162("key_color_temp");
      if (!number(5, "ambient_permille",
                  &key.ambient_permille))
        return detail::malformed162("key_ambient");
      curve.keys.push_back(key);
    }
    candidate.curves.push_back(curve);
  }
  std::size_t transition_count = 0;
  {
    std::string error;
    if (!detail::parse_count_line162(
            next(), "transitions", kMaxTransitions162,
            &transition_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < transition_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields162(next());
    if (fields.size() != 7 || fields[0] != "transition")
      return detail::malformed162("transition_shape");
    Transition162 transition;
    std::string value;
    if (!detail::field_value162(fields, 1, "id",
                                &transition.id))
      return detail::malformed162("transition_id_field");
    if (!detail::field_value162(fields, 2, "name", &value) ||
        !detail::decode_text162(value, &transition.name))
      return detail::malformed162("transition_name_escape");
    if (!detail::field_value162(fields, 3, "from_preset",
                                &transition.from_preset))
      return detail::malformed162("transition_from_field");
    if (!detail::field_value162(fields, 4, "to_preset",
                                &transition.to_preset))
      return detail::malformed162("transition_to_field");
    if (!detail::field_value162(fields, 5, "duration_ms",
                                &value) ||
        !detail::parse_i64_162(value,
                               &transition.duration_ms))
      return detail::malformed162("transition_duration_ms");
    if (!detail::field_value162(fields, 6, "easing", &value) ||
        !detail::easing_from162(value, &transition.easing))
      return detail::malformed162("transition_easing");
    candidate.transitions.push_back(transition);
  }
  if (next() != "end")
    return detail::malformed162("missing_end");
  if (at != lines.size())
    return detail::malformed162("trailing");
  const std::string error = validate_state162(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity162(
    const Diagnostic162& diagnostic) {
  return std::string(
             diagnostic_kind_name162(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference + "|" +
         std::to_string(diagnostic.sub_index);
}
inline std::string commit162(State162* state,
                             State162 candidate) {
  const std::string error = validate_state162(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic162& diagnostic :
       diagnostics162(*state))
    ++before[diagnostic_identity162(diagnostic)];
  for (const Diagnostic162& diagnostic :
       diagnostics162(candidate)) {
    const std::string identity =
        diagnostic_identity162(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err162("EditCreatesDiagnostic",
                    diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Preset162* mutable_preset162(State162* state,
                                    const std::string& id) {
  for (Preset162& preset : state->presets)
    if (preset.id == id) return &preset;
  return nullptr;
}
inline Curve162* mutable_curve162(State162* state,
                                  const std::string& id) {
  for (Curve162& curve : state->curves)
    if (curve.id == id) return &curve;
  return nullptr;
}
inline Transition162* mutable_transition162(
    State162* state, const std::string& id) {
  for (Transition162& transition : state->transitions)
    if (transition.id == id) return &transition;
  return nullptr;
}
inline std::string preset_unknown162(const std::string& id) {
  return err162("PresetUnknown", "preset=" + id);
}
inline std::string curve_unknown162(const std::string& id) {
  return err162("CurveUnknown", "curve=" + id);
}
inline std::string transition_unknown162(
    const std::string& id) {
  return err162("TransitionUnknown", "transition=" + id);
}
}  // namespace detail

inline std::string add_preset162(State162* state,
                                 const Preset162& preset) {
  if (state == nullptr)
    return detail::err162("NullTarget", "add_preset");
  State162 candidate = *state;
  candidate.presets.push_back(preset);
  return detail::commit162(state, std::move(candidate));
}

inline std::string remove_preset162(State162* state,
                                    const std::string& id) {
  if (state == nullptr)
    return detail::err162("NullTarget", "remove_preset");
  if (state->find_preset(id) == nullptr)
    return detail::preset_unknown162(id);
  State162 candidate = *state;
  candidate.presets.erase(
      std::remove_if(candidate.presets.begin(),
                     candidate.presets.end(),
                     [&id](const Preset162& preset) {
                       return preset.id == id;
                     }),
      candidate.presets.end());
  return detail::commit162(state, std::move(candidate));
}

// Renaming a preset rewrites transition references
// in the same transaction.
inline std::string rename_preset_id162(
    State162* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err162("NullTarget", "rename_preset_id");
  if (state->find_preset(id) == nullptr)
    return detail::preset_unknown162(id);
  State162 candidate = *state;
  for (Preset162& preset : candidate.presets)
    if (preset.id == id) preset.id = new_id;
  for (Transition162& transition : candidate.transitions) {
    if (transition.from_preset == id)
      transition.from_preset = new_id;
    if (transition.to_preset == id)
      transition.to_preset = new_id;
  }
  return detail::commit162(state, std::move(candidate));
}

inline std::string set_preset_name162(
    State162* state, const std::string& id,
    const std::string& name) {
  if (state == nullptr)
    return detail::err162("NullTarget", "set_preset_name");
  if (state->find_preset(id) == nullptr)
    return detail::preset_unknown162(id);
  State162 candidate = *state;
  detail::mutable_preset162(&candidate, id)->name = name;
  return detail::commit162(state, std::move(candidate));
}

// Author category and every parameter in one
// transaction, so moving between categories never
// creates an intermediate diagnostic.
inline std::string set_preset_params162(
    State162* state, const std::string& id,
    Category162 category, std::int64_t cloud_permille,
    std::int64_t precip_milli_mm_h,
    std::int64_t wind_milli_mps,
    std::int64_t wind_dir_milli_deg,
    std::int64_t visibility_m,
    std::int64_t temperature_milli_c,
    std::int64_t humidity_permille,
    std::int64_t fog_permille) {
  if (state == nullptr)
    return detail::err162("NullTarget", "set_preset_params");
  if (state->find_preset(id) == nullptr)
    return detail::preset_unknown162(id);
  State162 candidate = *state;
  Preset162* preset =
      detail::mutable_preset162(&candidate, id);
  preset->category = category;
  preset->cloud_permille = cloud_permille;
  preset->precip_milli_mm_h = precip_milli_mm_h;
  preset->wind_milli_mps = wind_milli_mps;
  preset->wind_dir_milli_deg = wind_dir_milli_deg;
  preset->visibility_m = visibility_m;
  preset->temperature_milli_c = temperature_milli_c;
  preset->humidity_permille = humidity_permille;
  preset->fog_permille = fog_permille;
  return detail::commit162(state, std::move(candidate));
}

inline std::string add_curve162(State162* state,
                                const Curve162& curve) {
  if (state == nullptr)
    return detail::err162("NullTarget", "add_curve");
  State162 candidate = *state;
  candidate.curves.push_back(curve);
  return detail::commit162(state, std::move(candidate));
}

inline std::string remove_curve162(State162* state,
                                   const std::string& id) {
  if (state == nullptr)
    return detail::err162("NullTarget", "remove_curve");
  if (state->find_curve(id) == nullptr)
    return detail::curve_unknown162(id);
  State162 candidate = *state;
  candidate.curves.erase(
      std::remove_if(candidate.curves.begin(),
                     candidate.curves.end(),
                     [&id](const Curve162& curve) {
                       return curve.id == id;
                     }),
      candidate.curves.end());
  return detail::commit162(state, std::move(candidate));
}

inline std::string rename_curve_id162(
    State162* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err162("NullTarget", "rename_curve_id");
  if (state->find_curve(id) == nullptr)
    return detail::curve_unknown162(id);
  State162 candidate = *state;
  for (Curve162& curve : candidate.curves)
    if (curve.id == id) curve.id = new_id;
  return detail::commit162(state, std::move(candidate));
}

inline std::string set_curve_name162(
    State162* state, const std::string& id,
    const std::string& name) {
  if (state == nullptr)
    return detail::err162("NullTarget", "set_curve_name");
  if (state->find_curve(id) == nullptr)
    return detail::curve_unknown162(id);
  State162 candidate = *state;
  detail::mutable_curve162(&candidate, id)->name = name;
  return detail::commit162(state, std::move(candidate));
}

inline std::string add_curve_key162(State162* state,
                                    const std::string& id,
                                    const CurveKey162& key) {
  if (state == nullptr)
    return detail::err162("NullTarget", "add_curve_key");
  if (state->find_curve(id) == nullptr)
    return detail::curve_unknown162(id);
  State162 candidate = *state;
  detail::mutable_curve162(&candidate, id)
      ->keys.push_back(key);
  return detail::commit162(state, std::move(candidate));
}

inline std::string remove_curve_key162(State162* state,
                                       const std::string& id,
                                       std::size_t key_index) {
  if (state == nullptr)
    return detail::err162("NullTarget", "remove_curve_key");
  const Curve162* curve = state->find_curve(id);
  if (curve == nullptr) return detail::curve_unknown162(id);
  if (key_index >= curve->keys.size())
    return detail::err162(
        "CurveKeyUnknown",
        "curve=" + id +
            ":key=" + std::to_string(key_index));
  State162 candidate = *state;
  Curve162* target = detail::mutable_curve162(&candidate, id);
  target->keys.erase(target->keys.begin() +
                     static_cast<std::ptrdiff_t>(key_index));
  return detail::commit162(state, std::move(candidate));
}

// Author one key whole, so minute and values move
// together with no intermediate diagnostic.
inline std::string set_curve_key162(State162* state,
                                    const std::string& id,
                                    std::size_t key_index,
                                    const CurveKey162& key) {
  if (state == nullptr)
    return detail::err162("NullTarget", "set_curve_key");
  const Curve162* curve = state->find_curve(id);
  if (curve == nullptr) return detail::curve_unknown162(id);
  if (key_index >= curve->keys.size())
    return detail::err162(
        "CurveKeyUnknown",
        "curve=" + id +
            ":key=" + std::to_string(key_index));
  State162 candidate = *state;
  detail::mutable_curve162(&candidate, id)
      ->keys[key_index] = key;
  return detail::commit162(state, std::move(candidate));
}

inline std::string swap_curve_keys162(State162* state,
                                      const std::string& id,
                                      std::size_t first,
                                      std::size_t second) {
  if (state == nullptr)
    return detail::err162("NullTarget", "swap_curve_keys");
  const Curve162* curve = state->find_curve(id);
  if (curve == nullptr) return detail::curve_unknown162(id);
  if (first >= curve->keys.size() ||
      second >= curve->keys.size())
    return detail::err162(
        "CurveKeyUnknown",
        "curve=" + id + ":key=" + std::to_string(first) +
            ":key=" + std::to_string(second));
  State162 candidate = *state;
  Curve162* target = detail::mutable_curve162(&candidate, id);
  std::swap(target->keys[first], target->keys[second]);
  return detail::commit162(state, std::move(candidate));
}

inline std::string add_transition162(
    State162* state, const Transition162& transition) {
  if (state == nullptr)
    return detail::err162("NullTarget", "add_transition");
  State162 candidate = *state;
  candidate.transitions.push_back(transition);
  return detail::commit162(state, std::move(candidate));
}

inline std::string remove_transition162(
    State162* state, const std::string& id) {
  if (state == nullptr)
    return detail::err162("NullTarget", "remove_transition");
  if (state->find_transition(id) == nullptr)
    return detail::transition_unknown162(id);
  State162 candidate = *state;
  candidate.transitions.erase(
      std::remove_if(candidate.transitions.begin(),
                     candidate.transitions.end(),
                     [&id](const Transition162& transition) {
                       return transition.id == id;
                     }),
      candidate.transitions.end());
  return detail::commit162(state, std::move(candidate));
}

inline std::string rename_transition_id162(
    State162* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err162("NullTarget",
                          "rename_transition_id");
  if (state->find_transition(id) == nullptr)
    return detail::transition_unknown162(id);
  State162 candidate = *state;
  for (Transition162& transition : candidate.transitions)
    if (transition.id == id) transition.id = new_id;
  return detail::commit162(state, std::move(candidate));
}

inline std::string set_transition_name162(
    State162* state, const std::string& id,
    const std::string& name) {
  if (state == nullptr)
    return detail::err162("NullTarget",
                          "set_transition_name");
  if (state->find_transition(id) == nullptr)
    return detail::transition_unknown162(id);
  State162 candidate = *state;
  detail::mutable_transition162(&candidate, id)->name = name;
  return detail::commit162(state, std::move(candidate));
}

// Author endpoints, duration and easing in one
// transaction.
inline std::string set_transition162(
    State162* state, const std::string& id,
    const std::string& from_preset,
    const std::string& to_preset, std::int64_t duration_ms,
    Easing162 easing) {
  if (state == nullptr)
    return detail::err162("NullTarget", "set_transition");
  if (state->find_transition(id) == nullptr)
    return detail::transition_unknown162(id);
  State162 candidate = *state;
  Transition162* transition =
      detail::mutable_transition162(&candidate, id);
  transition->from_preset = from_preset;
  transition->to_preset = to_preset;
  transition->duration_ms = duration_ms;
  transition->easing = easing;
  return detail::commit162(state, std::move(candidate));
}

inline std::string set_capacity162(State162* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err162("NullTarget", "set_capacity");
  State162 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit162(state, std::move(candidate));
}

inline std::string set_limits162(
    State162* state, std::size_t capacity,
    std::size_t max_keys_per_curve,
    std::int64_t max_curve_gap_minutes) {
  if (state == nullptr)
    return detail::err162("NullTarget", "set_limits");
  State162 candidate = *state;
  candidate.capacity = capacity;
  candidate.max_keys_per_curve = max_keys_per_curve;
  candidate.max_curve_gap_minutes = max_curve_gap_minutes;
  return detail::commit162(state, std::move(candidate));
}

inline std::string load_demo162(State162* state) {
  if (state == nullptr)
    return detail::err162("NullTarget", "load_demo");
  State162 candidate = make_demo_state162();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear162(State162* state) {
  if (state == nullptr)
    return detail::err162("NullTarget", "clear");
  State162 candidate;
  candidate.capacity = state->capacity;
  candidate.max_keys_per_curve = state->max_keys_per_curve;
  candidate.max_curve_gap_minutes =
      state->max_curve_gap_minutes;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic; the candidate must
// strictly reduce the diagnostic count or it is
// refused byte-identical. Placeholder names,
// clamped parameters, category fixes, sorted /
// subdivided curve keys, reassigned references,
// placeholder durations and raised limits are
// authored and disclosed through the healed line:
// an out-of-range parameter is clamped to its
// legal bound (disclosed, never silent), a curve
// gap is closed by inserting interpolated keys
// (disclosed placeholder keys), and an unknown
// transition endpoint is reassigned to the first
// other preset (disclosed placeholder), or the
// transition is removed when no other preset
// exists (disclosed removal).
namespace detail {
inline std::int64_t* preset_field162(Preset162* preset,
                                     const std::string& field) {
  if (field == "cloud_permille")
    return &preset->cloud_permille;
  if (field == "precip_milli_mm_h")
    return &preset->precip_milli_mm_h;
  if (field == "wind_milli_mps") return &preset->wind_milli_mps;
  if (field == "wind_dir_milli_deg")
    return &preset->wind_dir_milli_deg;
  if (field == "visibility_m") return &preset->visibility_m;
  if (field == "temperature_milli_c")
    return &preset->temperature_milli_c;
  if (field == "humidity_permille")
    return &preset->humidity_permille;
  if (field == "fog_permille") return &preset->fog_permille;
  return nullptr;
}
inline std::int64_t* key_field162(CurveKey162* key,
                                  const std::string& field) {
  if (field == "minute") return &key->minute;
  if (field == "sun_milli_deg") return &key->sun_milli_deg;
  if (field == "light_permille") return &key->light_permille;
  if (field == "color_temp_k") return &key->color_temp_k;
  if (field == "ambient_permille")
    return &key->ambient_permille;
  return nullptr;
}
// Insert interpolated keys so no gap (wrap gap
// included) exceeds max_gap. Keys must be ordered
// and non-empty. Returns inserted key count.
inline std::size_t subdivide_curve162(
    Curve162* curve, std::int64_t max_gap) {
  if (curve->keys.empty() || max_gap < 1) return 0;
  std::vector<CurveKey162> out;
  std::size_t inserted = 0;
  const std::size_t count = curve->keys.size();
  for (std::size_t i = 0; i < count; ++i) {
    const CurveKey162 a = curve->keys[i];
    const CurveKey162 b = curve->keys[(i + 1) % count];
    const std::int64_t b_minute =
        i + 1 < count ? b.minute
                      : b.minute + kMinutesPerDay162;
    out.push_back(a);
    const std::int64_t gap = b_minute - a.minute;
    if (gap <= max_gap) continue;
    const std::int64_t segments =
        (gap + max_gap - 1) / max_gap;
    for (std::int64_t s = 1; s < segments; ++s) {
      const double t = static_cast<double>(s) /
                       static_cast<double>(segments);
      CurveKey162 key;
      key.minute = a.minute + gap * s / segments;
      if (key.minute >= kMinutesPerDay162)
        key.minute -= kMinutesPerDay162;
      key.sun_milli_deg =
          lerp_round162(a.sun_milli_deg, b.sun_milli_deg, t);
      key.light_permille =
          lerp_round162(a.light_permille, b.light_permille, t);
      key.color_temp_k =
          lerp_round162(a.color_temp_k, b.color_temp_k, t);
      key.ambient_permille = lerp_round162(
          a.ambient_permille, b.ambient_permille, t);
      out.push_back(key);
      ++inserted;
    }
  }
  // Wrap-segment inserts land after the last key
  // with minutes still below 1440, so order holds.
  curve->keys = out;
  return inserted;
}
inline std::string first_other_preset162(
    const State162& state, const std::string& other) {
  std::set<std::string> seen;
  for (const Preset162& preset : state.presets) {
    if (!seen.insert(preset.id).second) continue;
    if (preset.id != other) return preset.id;
  }
  return "";
}
}  // namespace detail

inline std::string heal_first162(State162* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err162("NullTarget", "heal_first");
  const std::vector<Diagnostic162> diagnostics =
      diagnostics162(*state);
  if (diagnostics.empty())
    return detail::err162("NoDiagnostic", "heal_first");
  const Diagnostic162 first = diagnostics.front();
  State162 candidate = *state;
  std::string action;
  const auto raise_key_bound = [&candidate](
                                   const Curve162& curve,
                                   std::string* note) {
    if (curve.keys.size() > candidate.max_keys_per_curve) {
      candidate.max_keys_per_curve = curve.keys.size();
      *note += " (raised authored max keys per curve to " +
               std::to_string(candidate.max_keys_per_curve) +
               ", disclosed)";
    }
  };
  switch (first.kind) {
    case DiagnosticKind162::CapacityExceeded: {
      if (first.subject == "presets") {
        candidate.capacity = candidate.presets.size();
        action = "raised authored preset capacity to " +
                 std::to_string(candidate.capacity);
      } else {
        if (first.index >= candidate.curves.size()) break;
        candidate.max_keys_per_curve =
            candidate.curves[first.index].keys.size();
        action = "raised authored max keys per curve to " +
                 std::to_string(candidate.max_keys_per_curve);
      }
      action += " (disclosed)";
      break;
    }
    case DiagnosticKind162::DuplicatePresetId: {
      if (first.index >= candidate.presets.size()) break;
      candidate.presets.erase(
          candidate.presets.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate preset row " +
               first.subject +
               " (first row kept, disclosed removal)";
      break;
    }
    case DiagnosticKind162::DuplicateCurveId: {
      if (first.index >= candidate.curves.size()) break;
      candidate.curves.erase(
          candidate.curves.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate curve row " +
               first.subject +
               " (first row kept, disclosed removal)";
      break;
    }
    case DiagnosticKind162::DuplicateTransitionId: {
      if (first.index >= candidate.transitions.size())
        break;
      candidate.transitions.erase(
          candidate.transitions.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate transition row " +
               first.subject +
               " (first row kept, disclosed removal)";
      break;
    }
    case DiagnosticKind162::EmptyPresetName: {
      if (first.index >= candidate.presets.size()) break;
      Preset162& preset = candidate.presets[first.index];
      preset.name = preset.id;
      action = "authored placeholder preset name " +
               preset.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind162::EmptyCurveName: {
      if (first.index >= candidate.curves.size()) break;
      Curve162& curve = candidate.curves[first.index];
      curve.name = curve.id;
      action = "authored placeholder curve name " + curve.id +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind162::EmptyTransitionName: {
      if (first.index >= candidate.transitions.size())
        break;
      Transition162& transition =
          candidate.transitions[first.index];
      transition.name = transition.id;
      action = "authored placeholder transition name " +
               transition.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind162::ParameterOutOfRange: {
      if (first.entity == "preset") {
        if (first.index >= candidate.presets.size()) break;
        Preset162& preset = candidate.presets[first.index];
        std::int64_t* field =
            detail::preset_field162(&preset, first.reference);
        if (field == nullptr) break;
        for (const detail::ParamDomain162& domain :
             detail::preset_domains162(preset)) {
          if (first.reference != domain.field) continue;
          const std::int64_t hi = domain.exclusive_hi
                                      ? domain.hi - 1
                                      : domain.hi;
          action = "clamped " + first.reference + " from " +
                   std::to_string(*field) + " to legal bound " +
                   std::to_string(detail::clamp162(
                       *field, domain.lo, hi)) +
                   " in " + preset.id +
                   " (disclosed clamp)";
          *field = detail::clamp162(*field, domain.lo, hi);
        }
      } else {
        if (first.index >= candidate.curves.size()) break;
        Curve162& curve = candidate.curves[first.index];
        if (first.sub_index >= curve.keys.size()) break;
        CurveKey162& key = curve.keys[first.sub_index];
        std::int64_t* field =
            detail::key_field162(&key, first.reference);
        if (field == nullptr) break;
        for (const detail::ParamDomain162& domain :
             detail::key_domains162(key)) {
          if (first.reference != domain.field) continue;
          const std::int64_t hi = domain.exclusive_hi
                                      ? domain.hi - 1
                                      : domain.hi;
          action = "clamped key " + first.reference +
                   " from " + std::to_string(*field) +
                   " to legal bound " +
                   std::to_string(detail::clamp162(
                       *field, domain.lo, hi)) +
                   " in " + curve.id +
                   " (disclosed clamp)";
          *field = detail::clamp162(*field, domain.lo, hi);
        }
        // Clamping a minute can break key order;
        // sort in the same heal so no new diagnostic
        // replaces the healed one.
        if (first.reference == "minute" &&
            !detail::keys_ordered162(curve)) {
          std::stable_sort(
              curve.keys.begin(), curve.keys.end(),
              [](const CurveKey162& a, const CurveKey162& b) {
                return a.minute < b.minute;
              });
          std::vector<CurveKey162> kept;
          for (const CurveKey162& entry : curve.keys)
            if (kept.empty() ||
                kept.back().minute != entry.minute)
              kept.push_back(entry);
          curve.keys = kept;
          std::string note;
          detail::subdivide_curve162(
              &curve, candidate.max_curve_gap_minutes);
          raise_key_bound(curve, &note);
          action +=
              " and sorted keys, dropping duplicate "
              "minutes and closing gaps (disclosed)" +
              note;
        }
      }
      break;
    }
    case DiagnosticKind162::CategoryConflict: {
      if (first.index >= candidate.presets.size()) break;
      Preset162& preset = candidate.presets[first.index];
      // Author placeholders for every rule of the
      // category the preset breaks, in one heal, so
      // fixing the first named rule never surfaces
      // the second as a replacement diagnostic.
      std::string fixes;
      const auto fix = [&fixes](const char* field,
                                std::int64_t* target,
                                std::int64_t placeholder) {
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(field) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      switch (preset.category) {
        case Category162::Clear:
          if (preset.precip_milli_mm_h > 0)
            fix("precip_milli_mm_h",
                &preset.precip_milli_mm_h, 0);
          if (preset.cloud_permille > 300)
            fix("cloud_permille", &preset.cloud_permille,
                300);
          break;
        case Category162::Overcast:
          if (preset.precip_milli_mm_h > 0)
            fix("precip_milli_mm_h",
                &preset.precip_milli_mm_h, 0);
          if (preset.cloud_permille < 600)
            fix("cloud_permille", &preset.cloud_permille,
                600);
          break;
        case Category162::Rain:
          if (preset.precip_milli_mm_h <= 0)
            fix("precip_milli_mm_h",
                &preset.precip_milli_mm_h, 1000);
          if (preset.temperature_milli_c < -5000)
            fix("temperature_milli_c",
                &preset.temperature_milli_c, -5000);
          break;
        case Category162::Storm:
          if (preset.precip_milli_mm_h <= 0)
            fix("precip_milli_mm_h",
                &preset.precip_milli_mm_h, 1000);
          if (preset.wind_milli_mps < 15000)
            fix("wind_milli_mps", &preset.wind_milli_mps,
                15000);
          break;
        case Category162::Snow:
          if (preset.precip_milli_mm_h <= 0)
            fix("precip_milli_mm_h",
                &preset.precip_milli_mm_h, 1000);
          if (preset.temperature_milli_c > 5000)
            fix("temperature_milli_c",
                &preset.temperature_milli_c, 5000);
          break;
        case Category162::Fog:
          if (preset.visibility_m > 1000)
            fix("visibility_m", &preset.visibility_m, 1000);
          if (preset.fog_permille < 200)
            fix("fog_permille", &preset.fog_permille, 200);
          break;
      }
      if (fixes.empty()) break;
      action = "authored placeholder " + fixes + " for " +
               std::string(category_name162(preset.category)) +
               " preset " + preset.id +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind162::EmptyCurve: {
      if (first.index >= candidate.curves.size()) break;
      Curve162& curve = candidate.curves[first.index];
      for (std::int64_t minute = 0;
           minute < kMinutesPerDay162;
           minute += candidate.max_curve_gap_minutes)
        curve.keys.push_back(
            make_key162(minute, 0, 300, 4500, 250));
      std::string note;
      raise_key_bound(curve, &note);
      action = "added " +
               std::to_string(curve.keys.size()) +
               " placeholder keys to empty curve " +
               curve.id + " (disclosed placeholder)" + note;
      break;
    }
    case DiagnosticKind162::CurveKeyOrder: {
      if (first.index >= candidate.curves.size()) break;
      Curve162& curve = candidate.curves[first.index];
      std::stable_sort(
          curve.keys.begin(), curve.keys.end(),
          [](const CurveKey162& a, const CurveKey162& b) {
            return a.minute < b.minute;
          });
      std::vector<CurveKey162> kept;
      for (const CurveKey162& entry : curve.keys)
        if (kept.empty() || kept.back().minute != entry.minute)
          kept.push_back(entry);
      const std::size_t dropped =
          curve.keys.size() - kept.size();
      curve.keys = kept;
      const std::size_t inserted =
          detail::subdivide_curve162(
              &curve, candidate.max_curve_gap_minutes);
      std::string note;
      raise_key_bound(curve, &note);
      action = "sorted keys of " + curve.id +
               " into strictly increasing minute order";
      if (dropped > 0)
        action += ", dropping " + std::to_string(dropped) +
                  " duplicate-minute keys (first kept)";
      if (inserted > 0)
        action += ", inserting " +
                  std::to_string(inserted) +
                  " interpolated placeholder keys to "
                  "close gaps";
      action += " (disclosed)" + note;
      break;
    }
    case DiagnosticKind162::CurveGap: {
      if (first.index >= candidate.curves.size()) break;
      Curve162& curve = candidate.curves[first.index];
      const std::size_t inserted =
          detail::subdivide_curve162(
              &curve, candidate.max_curve_gap_minutes);
      std::string note;
      raise_key_bound(curve, &note);
      action = "inserted " + std::to_string(inserted) +
               " interpolated placeholder keys into " +
               curve.id +
               " so no gap exceeds the authored maximum "
               "(disclosed placeholder)" +
               note;
      break;
    }
    case DiagnosticKind162::UnknownPresetReference:
    case DiagnosticKind162::SamePresetTransition: {
      if (first.index >= candidate.transitions.size())
        break;
      Transition162& transition =
          candidate.transitions[first.index];
      const bool fix_from =
          first.kind ==
                  DiagnosticKind162::UnknownPresetReference &&
              first.reference == "from_preset";
      const std::string other = fix_from
                                    ? transition.to_preset
                                    : transition.from_preset;
      const std::string placeholder =
          detail::first_other_preset162(candidate, other);
      if (placeholder.empty()) {
        action = "removed transition " + transition.id +
                 " (no other preset to reference, "
                 "disclosed removal)";
        candidate.transitions.erase(
            candidate.transitions.begin() +
            static_cast<std::ptrdiff_t>(first.index));
      } else if (fix_from) {
        action = "reassigned unknown from_preset " +
                 transition.from_preset +
                 " to placeholder preset " + placeholder +
                 " in " + transition.id +
                 " (disclosed placeholder)";
        transition.from_preset = placeholder;
      } else {
        action = "reassigned to_preset " +
                 transition.to_preset +
                 " to placeholder preset " + placeholder +
                 " in " + transition.id +
                 " (disclosed placeholder)";
        transition.to_preset = placeholder;
      }
      break;
    }
    case DiagnosticKind162::InvalidTransitionDuration: {
      if (first.index >= candidate.transitions.size())
        break;
      Transition162& transition =
          candidate.transitions[first.index];
      const std::int64_t placeholder =
          transition.duration_ms < 1 ? 30000
                                     : kMaxTransitionMs162;
      action = "authored placeholder duration " +
               std::to_string(placeholder) + "ms for " +
               transition.id + " (was " +
               std::to_string(transition.duration_ms) +
               "ms, disclosed placeholder)";
      transition.duration_ms = placeholder;
      break;
    }
  }
  if (action.empty())
    return detail::err162("HealRefused", first.detail);
  const std::string error = validate_state162(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count162(candidate) >= diagnostics.size())
    return detail::err162(
        "HealNotReducing",
        first.detail + ":before=" +
            std::to_string(diagnostics.size()) + ":after=" +
            std::to_string(diagnostic_count162(candidate)));
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(
                  diagnostic_kind_name162(first.kind)) +
              ": " + action;
  return "";
}

// ---- Honest-gap claims -----------------------------
inline std::string claim_runtime_weather162() {
  return detail::err162(
      "RuntimeWeatherNotDone",
      "authored_data_only:no_weather_simulated:no_time_"
      "advanced:no_sky_or_fog_blended:no_world_touched");
}
inline std::string claim_persistence162() {
  return detail::err162(
      "PersistenceNotDone",
      "serialize162=canonical_in_memory_text:not_a_saved_"
      "format");
}
inline std::string claim_real_window162() {
  return detail::err162(
      "RealWindowNotVerified",
      "headless_imgui_only:real_click=NOT_VERIFIED:gpu="
      "NOT_VERIFIED");
}

inline std::string describe162(const State162& state) {
  const Summary162 summary = summary162(state);
  std::string out = "weather162";
  out += " presets=" + std::to_string(summary.preset_count);
  out += " distinct_presets=" +
         std::to_string(summary.distinct_preset_count);
  out += " curves=" + std::to_string(summary.curve_count);
  out += " keys=" + std::to_string(summary.key_count);
  out += " transitions=" +
         std::to_string(summary.transition_count);
  out += " total_precip_milli_mm_h=" +
         std::to_string(summary.total_precip_milli_mm_h);
  out += " mean_temperature_milli_c=" +
         std::to_string(summary.mean_temperature_milli_c);
  out += " withheld_presets=" +
         std::to_string(summary.withheld_preset_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " summary=" + summary.status;
  out += " capacity=" + std::to_string(state.capacity);
  out += " authored_only=";
  out += state.authored_only ? "true" : "false";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " runtime_weather=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
struct Probe162 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t preset_count = 0;
  std::size_t curve_count = 0;
  std::size_t key_count = 0;
  std::size_t transition_count = 0;
  std::int64_t total_precip_milli_mm_h = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  Summary162 summary;
  std::vector<PresetRow162> preset_rows;
  std::vector<CurveRow162> curve_rows;
  std::vector<TransitionRow162> transition_rows;
  std::vector<Diagnostic162> diagnostics;
};

struct SectionResult162 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t preset_rows_shown = 0;
  std::size_t curve_rows_shown = 0;
  std::size_t transition_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t preset_bars_shown = 0;
  std::size_t curve_strips_shown = 0;
};

namespace detail {
inline void apply_edit162(State162* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text162(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "%s", status.c_str());
  } else {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", status.c_str());
    ImGui::PopStyleColor();
  }
}
inline std::string unique_id162(const State162& state,
                                const std::string& stem,
                                const std::string& entity) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    const bool taken =
        entity == "preset"
            ? state.find_preset(buf) != nullptr
            : (entity == "curve"
                   ? state.find_curve(buf) != nullptr
                   : state.find_transition(buf) != nullptr);
    if (!taken) return buf;
  }
}
}  // namespace detail

inline SectionResult162 render_section162(
    State162* state, Probe162* probe = nullptr) {
  SectionResult162 result;
  Probe162 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe162();
  if (state == nullptr) {
    result.error =
        detail::err162("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Weather presets / day-night (162)";

  ImGui::Separator();
  ImGui::TextUnformatted("Weather presets / day-night (162)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Weather below weather64; "
      "authored_only, runtime weather NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##162"))
    detail::apply_edit162(
        state, load_demo162(state),
        "loaded authored demo (9 preset rows, 8 distinct, "
        "2 curves, 3 transitions, 6 named diagnostics; "
        "authored data only, nothing is simulated)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##162"))
    detail::apply_edit162(
        state, clear162(state),
        "cleared to no preset / curve / transition "
        "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##162")) {
    std::string healed;
    const std::string error = heal_first162(state, &healed);
    detail::apply_edit162(
        state, error,
        "healed " + healed +
            " (placeholders are disclosed)");
  }
  if (ImGui::SmallButton("Add Preset##162")) {
    const std::string id =
        detail::unique_id162(*state, "preset", "preset");
    const Preset162 preset = make_preset162(
        id, id, Category162::Clear, 100, 0, 3000, 90000,
        20000, 18000, 450, 0);
    detail::apply_edit162(
        state, add_preset162(state, preset),
        "added clear weather preset " + id);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Curve##162")) {
    const std::string id =
        detail::unique_id162(*state, "curve", "curve");
    Curve162 curve;
    curve.id = id;
    curve.name = id;
    curve.keys.push_back(
        make_key162(0, -30000, 50, 3000, 100));
    curve.keys.push_back(make_key162(360, 0, 300, 3500, 250));
    curve.keys.push_back(
        make_key162(720, 60000, 1000, 6500, 400));
    curve.keys.push_back(
        make_key162(1080, 0, 300, 3500, 250));
    detail::apply_edit162(
        state, add_curve162(state, curve),
        "added day-night curve " + id +
            " (keys 00:00 / 06:00 / 12:00 / 18:00)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Transition##162")) {
    std::vector<std::string> distinct;
    std::set<std::string> seen;
    for (const Preset162& preset : state->presets)
      if (seen.insert(preset.id).second)
        distinct.push_back(preset.id);
    if (distinct.size() < 2) {
      detail::apply_edit162(
          state,
          detail::err162(
              "TransitionNeedsTwoPresets",
              "distinct_presets=" +
                  std::to_string(distinct.size())),
          "");
    } else {
      const std::string id = detail::unique_id162(
          *state, "transition", "transition");
      const Transition162 transition = make_transition162(
          id, id, distinct[0], distinct[1], 60000,
          Easing162::EaseInOut);
      detail::apply_edit162(
          state, add_transition162(state, transition),
          "added transition " + id + " (" + distinct[0] +
              " -> " + distinct[1] + ", 60000ms ease_in_out)");
    }
  }

  const std::vector<PresetRow162> preset_rows =
      preset_rows162(*state);
  const std::vector<CurveRow162> curve_rows =
      curve_rows162(*state);
  const std::vector<TransitionRow162> transition_rows =
      transition_rows162(*state);
  const std::vector<Diagnostic162> diagnostics =
      diagnostics162(*state);
  const Summary162 summary = summary162(*state);
  probe->preset_rows = preset_rows;
  probe->curve_rows = curve_rows;
  probe->transition_rows = transition_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->preset_count = summary.preset_count;
  probe->curve_count = summary.curve_count;
  probe->key_count = summary.key_count;
  probe->transition_count = summary.transition_count;
  probe->total_precip_milli_mm_h =
      summary.total_precip_milli_mm_h;
  probe->mean_temperature_milli_c =
      summary.mean_temperature_milli_c;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu weather presets (%zu distinct, known total "
      "precipitation %lld milli mm/h, mean temperature "
      "%lld milli C, %zu withheld), %zu day-night curves "
      "(%zu keys), %zu transitions, capacity %zu, %zu "
      "diagnostics (%zu preset, %zu curve, %zu "
      "transition, %zu capacity), summary %s",
      summary.preset_count, summary.distinct_preset_count,
      static_cast<long long>(
          summary.total_precip_milli_mm_h),
      static_cast<long long>(
          summary.mean_temperature_milli_c),
      summary.withheld_preset_count, summary.curve_count,
      summary.key_count, summary.transition_count,
      state->capacity, summary.diagnostic_count,
      summary.preset_diag_count, summary.curve_diag_count,
      summary.transition_diag_count, summary.capacity_count,
      summary.status.c_str());
  ImGui::PopStyleColor();

  // Preset bars: cloud cover per authored preset
  // row, precipitation as a marker scaled to the
  // legal maximum. Withheld rows are grey and
  // named, never shown as a value.
  if (!state->presets.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->presets.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##weather162_presets", ImVec2(0.0f, canvas_h),
            true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float bar_x = origin.x + label_w;
      const float bar_w = std::max(
          80.0f, ImGui::GetContentRegionAvail().x - label_w -
                     500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "preset (category, cloud, precip, "
                    "wind)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "cloud cover permille (marker: "
                    "precipitation)");
      const ImU32 category_colors[6] = {
          IM_COL32(250, 210, 90, 255),
          IM_COL32(150, 155, 170, 255),
          IM_COL32(80, 140, 240, 255),
          IM_COL32(160, 90, 220, 255),
          IM_COL32(230, 240, 250, 255),
          IM_COL32(120, 200, 190, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->presets.size();
           ++i) {
        const Preset162& preset = state->presets[i];
        const bool duplicate = !seen.insert(preset.id).second;
        const PresetEvaluation162 evaluation =
            evaluate_preset162(*state, preset.id);
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, cloud %lld, precip %lld, "
            "wind %lld)",
            preset.id.c_str(),
            category_name162(preset.category),
            static_cast<long long>(preset.cloud_permille),
            static_cast<long long>(preset.precip_milli_mm_h),
            static_cast<long long>(preset.wind_milli_mps));
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w,
                             y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld) {
          const float fraction =
              static_cast<float>(preset.cloud_permille) /
              1000.0f;
          const int color_index =
              static_cast<int>(preset.category);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * fraction, bar_max.y),
              category_colors[color_index]);
          const float precip_x =
              bar_x + bar_w *
                          static_cast<float>(
                              preset.precip_milli_mm_h) /
                          static_cast<float>(
                              kMaxPrecipMilli162);
          draw->AddLine(ImVec2(precip_x, bar_min.y),
                        ImVec2(precip_x, bar_max.y),
                        IM_COL32(120, 200, 240, 255), 2.0f);
        }
        draw->AddRect(bar_min, bar_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        std::string note_text;
        if (duplicate) {
          note_text = "withheld: DuplicatePresetId";
        } else if (evaluation.withheld) {
          const std::size_t reason_at =
              evaluation.status.rfind(":reason=");
          note_text =
              "withheld: " +
              (reason_at == std::string::npos
                   ? evaluation.status
                   : evaluation.status.substr(reason_at + 8));
        } else {
          note_text =
              std::string(category_name162(preset.category)) +
              ", cloud " +
              std::to_string(preset.cloud_permille) +
              " permille, precip " +
              std::to_string(preset.precip_milli_mm_h) +
              " milli mm/h";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.preset_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Preset bars: authored rows only; withheld "
        "presets are grey and named, nothing is "
        "simulated.");
  }

  // Day-night curve strips: light intensity over
  // 24h sampled from the authored keys (wrap across
  // midnight), one strip per curve. Withheld curves
  // are grey and named.
  if (!state->curves.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 54.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->curves.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##weather162_curves", ImVec2(0.0f, canvas_h),
            true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float plot_x = origin.x + label_w;
      const float plot_w = std::max(
          80.0f, ImGui::GetContentRegionAvail().x - label_w -
                     500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "day-night curve (keys, max gap, noon "
                    "light)");
      draw->AddText(ImVec2(plot_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "light intensity permille over 24h "
                    "(00:00 left, wraps at midnight)");
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->curves.size();
           ++i) {
        const Curve162& curve = state->curves[i];
        const bool duplicate = !seen.insert(curve.id).second;
        const CurveEvaluation162 evaluation =
            evaluate_curve162(*state, curve.id, 720);
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu keys, max gap %lld min, noon light "
            "%lld permille)",
            curve.id.c_str(), curve.keys.size(),
            static_cast<long long>(
                curve.keys.empty() ||
                        !detail::keys_ordered162(curve)
                    ? 0
                    : max_key_gap162(curve)),
            static_cast<long long>(
                evaluation.sample.light_permille));
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 plot_min(plot_x, y + 4.0f);
        const ImVec2 plot_max(plot_x + plot_w,
                              y + strip_h - 10.0f);
        draw->AddRectFilled(plot_min, plot_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld) {
          ImVec2 previous;
          bool have_previous = false;
          for (int step = 0; step <= 48; ++step) {
            const std::int64_t minute = step * 30;
            const CurveSample162 sample =
                sample_curve_keys162(curve.keys, minute);
            const float x =
                plot_x + plot_w *
                             static_cast<float>(minute) /
                             1440.0f;
            const float yy =
                plot_max.y -
                (plot_max.y - plot_min.y) *
                    static_cast<float>(sample.light_permille) /
                    1000.0f;
            const ImVec2 point(x, yy);
            if (have_previous)
              draw->AddLine(previous, point,
                            IM_COL32(250, 210, 90, 255),
                            2.0f);
            previous = point;
            have_previous = true;
          }
          for (const CurveKey162& key : curve.keys) {
            const float x =
                plot_x + plot_w *
                             static_cast<float>(key.minute) /
                             1440.0f;
            draw->AddLine(ImVec2(x, plot_min.y),
                          ImVec2(x, plot_max.y),
                          IM_COL32(90, 95, 110, 255), 1.0f);
          }
        }
        draw->AddRect(plot_min, plot_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        std::string note_text;
        if (duplicate) {
          note_text = "withheld: DuplicateCurveId";
        } else if (evaluation.withheld) {
          const std::size_t reason_at =
              evaluation.status.rfind(":reason=");
          note_text =
              "withheld: " +
              (reason_at == std::string::npos
                   ? evaluation.status
                   : evaluation.status.substr(reason_at + 8));
        } else {
          const CurveSample162 midnight =
              sample_curve_keys162(curve.keys, 0);
          note_text =
              "noon light " +
              std::to_string(
                  evaluation.sample.light_permille) +
              " permille, midnight light " +
              std::to_string(midnight.light_permille) +
              " permille (wrap)";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(plot_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.curve_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Curve strips: authored keys only, sampled "
        "pure functions; withheld curves are grey and "
        "named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic162& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!preset_rows.empty() &&
      ImGui::BeginTable("##weather162_presets_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Preset", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Category", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Cloud", ImGuiTableColumnFlags_WidthFixed, 110.0f);
    ImGui::TableSetupColumn(
        "Precipitation", ImGuiTableColumnFlags_WidthFixed,
        170.0f);
    ImGui::TableSetupColumn(
        "Wind", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Visibility / temp", ImGuiTableColumnFlags_WidthFixed,
        210.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const PresetRow162& row : preset_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.preset_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.category.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld permille",
                  static_cast<long long>(row.cloud_permille));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli mm/h",
          static_cast<long long>(row.precip_milli_mm_h));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld milli m/s",
                  static_cast<long long>(row.wind_milli_mps));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%lld m, %lld milli C",
                  static_cast<long long>(row.visibility_m),
                  static_cast<long long>(
                      row.temperature_milli_c));
      ImGui::TableSetColumnIndex(6);
      detail::status_text162(row.status);
      ++result.preset_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!curve_rows.empty() &&
      ImGui::BeginTable("##weather162_curves_table", 5,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Curve", ImGuiTableColumnFlags_WidthFixed, 200.0f);
    ImGui::TableSetupColumn(
        "Keys", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Max gap", ImGuiTableColumnFlags_WidthFixed, 130.0f);
    ImGui::TableSetupColumn(
        "Noon light", ImGuiTableColumnFlags_WidthFixed,
        170.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const CurveRow162& row : curve_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.curve_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%zu", row.key_count);
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld min",
                  static_cast<long long>(row.max_gap_minutes));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld permille",
          static_cast<long long>(row.noon_light_permille));
      ImGui::TableSetColumnIndex(4);
      detail::status_text162(row.status);
      ++result.curve_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!transition_rows.empty() &&
      ImGui::BeginTable("##weather162_transitions_table", 6,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Transition", ImGuiTableColumnFlags_WidthFixed,
        190.0f);
    ImGui::TableSetupColumn(
        "From", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "To", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Duration", ImGuiTableColumnFlags_WidthFixed, 120.0f);
    ImGui::TableSetupColumn(
        "Easing", ImGuiTableColumnFlags_WidthFixed, 130.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const TransitionRow162& row : transition_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.transition_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.from_preset.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(row.to_preset.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%lld ms",
                  static_cast<long long>(row.duration_ms));
      ImGui::TableSetColumnIndex(4);
      ImGui::TextUnformatted(row.easing.c_str());
      ImGui::TableSetColumnIndex(5);
      detail::status_text162(row.status);
      ++result.transition_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImGui::GetStyleColorVec4(
                              ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", state->last_status.c_str());
    ImGui::PopStyleColor();
  }
  probe->footer = describe162(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::weather162
