#pragma once

// Shuttleforge editor step 18 (sixty-eighth cut,
// 2026-12-26): post-processing panel, data layer.
// Bloom (threshold, intensity, radius, scatter,
// tint), tone mapping (mode, exposure in EV, gamma,
// white point) and vignette (intensity, smoothness,
// roundness, centre) are authored per panel and per
// named preset, with one active preset. Every field
// is range-checked and cross-field contradictions
// are refused by name (bloom radius over half the
// frame, bloom threshold over the white point, a
// display gamma authored on top of a filmic tone
// mapper that already includes the display transform
// -- double gamma, extended Reinhard with a white
// point at or below one, bloom or vignette enabled
// with zero intensity or disabled with intensity
// still authored, a vignette centre too far from
// frame centre, a preset authored for a different
// render resolution than the panel, an active preset
// that does not exist, removing the active preset).
// Edits are transactional: a refused edit leaves the
// panel untouched. Serialisation is deterministic
// (fixed field order, exact float round-trip) and
// deserialise is strict and transactional.
//
// Caliber, in plain fields: applied=false
// everywhere. Nothing here renders a frame, blooms
// a pixel or writes files; apply is refused by name.
// Header-only; real-window panel rendering and real
// post-processing NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::postfx68 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealPostFxVerified = false;
inline constexpr std::size_t kMaxPresets = 64;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr int kMinRenderPx = 16;
inline constexpr int kMaxRenderPx = 16384;
inline constexpr float kMaxBloomThreshold = 16.0f;
inline constexpr float kMaxBloomIntensity = 10.0f;
inline constexpr float kMaxBloomRadiusPx = 512.0f;
inline constexpr float kMinExposureEv = -12.0f;
inline constexpr float kMaxExposureEv = 12.0f;
inline constexpr float kMinGamma = 0.5f;
inline constexpr float kMaxGamma = 3.0f;
inline constexpr float kMaxWhitePoint = 64.0f;
inline constexpr float kMaxVignetteCentreOffset = 0.5f;

enum class TonemapMode {
  None, Reinhard, Aces, Agx, Neutral, Hable
};

inline const char* tonemap_mode_name(TonemapMode mode) {
  switch (mode) {
    case TonemapMode::None: return "none";
    case TonemapMode::Reinhard: return "reinhard";
    case TonemapMode::Aces: return "aces";
    case TonemapMode::Agx: return "agx";
    case TonemapMode::Neutral: return "neutral";
    case TonemapMode::Hable: return "hable";
  }
  return "unknown";
}

// Filmic curves whose authored form already ends in
// the display transform, so an extra gamma on top
// would double-apply it.
inline bool tonemap_includes_display_transform(
    TonemapMode mode) {
  return mode == TonemapMode::Aces || mode == TonemapMode::Agx;
}

struct PostFxSettings {
  int render_width_px = 1920;
  int render_height_px = 1080;
  bool bloom_enabled = true;
  // HDR luminance above which bloom picks up.
  float bloom_threshold = 1.0f;
  float bloom_intensity = 0.6f;
  float bloom_radius_px = 32.0f;
  float bloom_scatter = 0.7f;
  float bloom_tint_r = 1.0f;
  float bloom_tint_g = 1.0f;
  float bloom_tint_b = 1.0f;
  TonemapMode tonemap_mode = TonemapMode::Aces;
  float exposure_ev = 0.0f;
  // 1.0 with a filmic mode (see double-gamma rule);
  // about 2.2 with none / reinhard / hable.
  float gamma = 1.0f;
  float white_point = 4.0f;
  bool vignette_enabled = true;
  float vignette_intensity = 0.35f;
  float vignette_smoothness = 0.6f;
  float vignette_roundness = 0.5f;
  float vignette_center_x = 0.5f;
  float vignette_center_y = 0.5f;
  bool operator==(const PostFxSettings& o) const {
    return render_width_px == o.render_width_px &&
           render_height_px == o.render_height_px &&
           bloom_enabled == o.bloom_enabled &&
           bloom_threshold == o.bloom_threshold &&
           bloom_intensity == o.bloom_intensity &&
           bloom_radius_px == o.bloom_radius_px &&
           bloom_scatter == o.bloom_scatter &&
           bloom_tint_r == o.bloom_tint_r &&
           bloom_tint_g == o.bloom_tint_g &&
           bloom_tint_b == o.bloom_tint_b &&
           tonemap_mode == o.tonemap_mode &&
           exposure_ev == o.exposure_ev && gamma == o.gamma &&
           white_point == o.white_point &&
           vignette_enabled == o.vignette_enabled &&
           vignette_intensity == o.vignette_intensity &&
           vignette_smoothness == o.vignette_smoothness &&
           vignette_roundness == o.vignette_roundness &&
           vignette_center_x == o.vignette_center_x &&
           vignette_center_y == o.vignette_center_y;
  }
};

// Linear exposure multiplier 2^EV.
inline float exposure_multiplier(const PostFxSettings& s) {
  return std::pow(2.0f, s.exposure_ev);
}

// Bloom threshold expressed in pre-exposure scene
// luminance: raising exposure lowers the scene
// luminance that starts to bloom.
inline float bloom_scene_threshold(const PostFxSettings& s) {
  const float multiplier = exposure_multiplier(s);
  if (multiplier <= 0.0f) return s.bloom_threshold;
  return s.bloom_threshold / multiplier;
}

struct PostFxPreset {
  std::string id;
  PostFxSettings settings;
  bool operator==(const PostFxPreset& o) const {
    return id == o.id && settings == o.settings;
  }
};

struct PostFxPanel {
  PostFxSettings settings;
  std::vector<PostFxPreset> presets;
  // Empty means no preset is active; a non-empty id
  // must name an authored preset.
  std::string active_preset_id;
  // Plain caliber: authoring data only, never
  // applied to a frame by this layer.
  bool applied = false;
  const PostFxPreset* find_preset(const std::string& id) const {
    for (const PostFxPreset& entry : presets)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const PostFxPanel& o) const {
    return settings == o.settings && presets == o.presets &&
           active_preset_id == o.active_preset_id &&
           applied == o.applied;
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
inline std::string range_error(const std::string& where,
                               const char* name, float value,
                               float lo, float hi,
                               bool exclusive_lo = false) {
  const bool bad =
      !std::isfinite(value) ||
      (exclusive_lo ? value <= lo : value < lo) || value > hi;
  if (!bad) return "";
  return std::string("PostFxFieldOutOfRange:") + where + ":" +
         name + "=" + fmt(value) + ":range=" + fmt(lo) + ".." +
         fmt(hi) + (exclusive_lo ? ":exclusive_low=true" : "");
}
}  // namespace detail

inline std::string validate_settings(const PostFxSettings& s,
                                     const std::string& where) {
  if (s.render_width_px < kMinRenderPx ||
      s.render_width_px > kMaxRenderPx)
    return "PostFxFieldOutOfRange:" + where +
           ":render_width_px=" +
           std::to_string(s.render_width_px) + ":range=" +
           std::to_string(kMinRenderPx) + ".." +
           std::to_string(kMaxRenderPx);
  if (s.render_height_px < kMinRenderPx ||
      s.render_height_px > kMaxRenderPx)
    return "PostFxFieldOutOfRange:" + where +
           ":render_height_px=" +
           std::to_string(s.render_height_px) + ":range=" +
           std::to_string(kMinRenderPx) + ".." +
           std::to_string(kMaxRenderPx);
  std::string err;
  if (!(err = detail::range_error(where, "bloom_threshold",
                                  s.bloom_threshold, 0.0f,
                                  kMaxBloomThreshold))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "bloom_intensity",
                                  s.bloom_intensity, 0.0f,
                                  kMaxBloomIntensity))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "bloom_radius_px",
                                  s.bloom_radius_px, 0.0f,
                                  kMaxBloomRadiusPx, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "bloom_scatter",
                                  s.bloom_scatter, 0.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "bloom_tint_r",
                                  s.bloom_tint_r, 0.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "bloom_tint_g",
                                  s.bloom_tint_g, 0.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "bloom_tint_b",
                                  s.bloom_tint_b, 0.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "exposure_ev",
                                  s.exposure_ev, kMinExposureEv,
                                  kMaxExposureEv))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "gamma", s.gamma,
                                  kMinGamma, kMaxGamma))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "white_point",
                                  s.white_point, 0.0f,
                                  kMaxWhitePoint, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "vignette_intensity",
                                  s.vignette_intensity, 0.0f,
                                  1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "vignette_smoothness",
                                  s.vignette_smoothness, 0.0f,
                                  1.0f, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "vignette_roundness",
                                  s.vignette_roundness, 0.0f,
                                  1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "vignette_center_x",
                                  s.vignette_center_x, 0.0f,
                                  1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "vignette_center_y",
                                  s.vignette_center_y, 0.0f,
                                  1.0f))
           .empty())
    return err;
  const int min_edge = s.render_width_px < s.render_height_px
                           ? s.render_width_px
                           : s.render_height_px;
  if (s.bloom_radius_px > 0.5f * static_cast<float>(min_edge))
    return "PostFxBloomRadiusOverHalfFrame:" + where +
           ":bloom_radius_px=" +
           detail::fmt(s.bloom_radius_px) +
           ":render_width_px=" +
           std::to_string(s.render_width_px) +
           ":render_height_px=" +
           std::to_string(s.render_height_px);
  if (s.bloom_threshold > s.white_point)
    return "PostFxBloomThresholdOverWhitePoint:" + where +
           ":bloom_threshold=" +
           detail::fmt(s.bloom_threshold) + ":white_point=" +
           detail::fmt(s.white_point);
  if (tonemap_includes_display_transform(s.tonemap_mode) &&
      std::fabs(s.gamma - 1.0f) > 0.0001f)
    return "PostFxDoubleGamma:" + where + ":tonemap_mode=" +
           tonemap_mode_name(s.tonemap_mode) +
           ":gamma=" + detail::fmt(s.gamma) +
           ":expected=1_with_filmic_mode";
  if (s.tonemap_mode == TonemapMode::Reinhard &&
      s.white_point <= 1.0f)
    return "PostFxReinhardWhitePointTooLow:" + where +
           ":tonemap_mode=reinhard:white_point=" +
           detail::fmt(s.white_point) + ":expected>1";
  if (s.bloom_enabled && s.bloom_intensity <= 0.0f)
    return "PostFxBloomEnabledZeroIntensity:" + where +
           ":bloom_enabled=true:bloom_intensity=" +
           detail::fmt(s.bloom_intensity);
  if (!s.bloom_enabled && s.bloom_intensity > 0.0f)
    return "PostFxBloomDisabledButIntensitySet:" + where +
           ":bloom_enabled=false:bloom_intensity=" +
           detail::fmt(s.bloom_intensity);
  if (s.vignette_enabled && s.vignette_intensity <= 0.0f)
    return "PostFxVignetteEnabledZeroIntensity:" + where +
           ":vignette_enabled=true:vignette_intensity=" +
           detail::fmt(s.vignette_intensity);
  if (!s.vignette_enabled && s.vignette_intensity > 0.0f)
    return "PostFxVignetteDisabledButIntensitySet:" + where +
           ":vignette_enabled=false:vignette_intensity=" +
           detail::fmt(s.vignette_intensity);
  const float dx = s.vignette_center_x - 0.5f;
  const float dy = s.vignette_center_y - 0.5f;
  const float offset = std::sqrt(dx * dx + dy * dy);
  if (offset > kMaxVignetteCentreOffset)
    return "PostFxVignetteCenterTooFar:" + where +
           ":vignette_center_x=" +
           detail::fmt(s.vignette_center_x) +
           ":vignette_center_y=" +
           detail::fmt(s.vignette_center_y) +
           ":offset=" + detail::fmt(offset) + ":cap=" +
           detail::fmt(kMaxVignetteCentreOffset);
  return "";
}

inline std::string validate_preset(const PostFxPreset& preset) {
  if (!detail::valid_id(preset.id))
    return "PostFxPresetIdInvalid:id=" + preset.id;
  return validate_settings(preset.settings, "id=" + preset.id);
}

// Whole-panel validation: panel settings, every
// preset (authored for the panel render resolution),
// duplicate preset ids and the active preset
// reference.
inline std::string validate_panel(const PostFxPanel& panel) {
  if (panel.applied)
    return "PostFxAppliedInDataLayer:applied=true"
           ":expected=false";
  std::string err = validate_settings(panel.settings, "settings");
  if (!err.empty()) return err;
  if (panel.presets.size() > kMaxPresets)
    return "PostFxPresetCountInvalid:count=" +
           std::to_string(panel.presets.size()) + ":max=" +
           std::to_string(kMaxPresets);
  for (std::size_t i = 0; i < panel.presets.size(); ++i) {
    const PostFxPreset& preset = panel.presets[i];
    err = validate_preset(preset);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.presets.size(); ++j)
      if (panel.presets[j].id == preset.id)
        return "PostFxPresetIdDuplicate:id=" + preset.id;
    if (preset.settings.render_width_px !=
            panel.settings.render_width_px ||
        preset.settings.render_height_px !=
            panel.settings.render_height_px)
      return "PostFxPresetResolutionMismatch:id=" + preset.id +
             ":preset_render_width_px=" +
             std::to_string(preset.settings.render_width_px) +
             ":preset_render_height_px=" +
             std::to_string(preset.settings.render_height_px) +
             ":panel_render_width_px=" +
             std::to_string(panel.settings.render_width_px) +
             ":panel_render_height_px=" +
             std::to_string(panel.settings.render_height_px);
  }
  if (!panel.active_preset_id.empty() &&
      panel.find_preset(panel.active_preset_id) == nullptr)
    return "PostFxActivePresetUnknown:active_preset_id=" +
           panel.active_preset_id;
  return "";
}

// Settings in force: the active preset when one is
// named, otherwise the panel settings. Pure lookup;
// nothing is applied.
inline const PostFxSettings& effective_settings(
    const PostFxPanel& panel) {
  const PostFxPreset* preset =
      panel.find_preset(panel.active_preset_id);
  if (preset != nullptr) return preset->settings;
  return panel.settings;
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_settings(PostFxPanel* panel,
                                const PostFxSettings& s) {
  PostFxPanel next = *panel;
  next.settings = s;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_preset(PostFxPanel* panel,
                              const PostFxPreset& preset) {
  PostFxPanel next = *panel;
  next.presets.push_back(preset);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_preset(PostFxPanel* panel,
                                 const PostFxPreset& preset) {
  PostFxPanel next = *panel;
  bool found = false;
  for (PostFxPreset& entry : next.presets)
    if (entry.id == preset.id) {
      entry = preset;
      found = true;
    }
  if (!found) return "PostFxPresetUnknown:id=" + preset.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_preset(PostFxPanel* panel,
                                 const std::string& id) {
  if (panel->find_preset(id) == nullptr)
    return "PostFxPresetUnknown:id=" + id;
  if (panel->active_preset_id == id)
    return "PostFxRemoveActivePreset:id=" + id +
           ":expected=clear_active_preset_first";
  PostFxPanel next = *panel;
  std::vector<PostFxPreset> kept;
  for (const PostFxPreset& entry : next.presets)
    if (entry.id != id) kept.push_back(entry);
  next.presets = kept;
  *panel = next;
  return "";
}
inline std::string set_active_preset(PostFxPanel* panel,
                                     const std::string& id) {
  PostFxPanel next = *panel;
  next.active_preset_id = id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

struct PostFxReport {
  std::string error;
  std::size_t preset_count = 0;
  bool has_active_preset = false;
  std::string tonemap_mode;
  float exposure_multiplier = 1.0f;
  float bloom_scene_threshold = 0.0f;
  bool bloom_enabled = false;
  bool vignette_enabled = false;
  // Report only: nothing is applied.
  bool applied = false;
  bool ok() const { return error.empty(); }
};

inline PostFxReport report_postfx(const PostFxPanel& panel) {
  PostFxReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  const PostFxSettings& s = effective_settings(panel);
  report.preset_count = panel.presets.size();
  report.has_active_preset = !panel.active_preset_id.empty();
  report.tonemap_mode = tonemap_mode_name(s.tonemap_mode);
  report.exposure_multiplier = exposure_multiplier(s);
  report.bloom_scene_threshold = bloom_scene_threshold(s);
  report.bloom_enabled = s.bloom_enabled;
  report.vignette_enabled = s.vignette_enabled;
  return report;
}

// Applying post-processing to a real frame is
// outside the data layer and is refused by name.
inline std::string apply(const PostFxPanel& panel) {
  return "PostFxApplyRefused:applied=" +
         std::string(panel.applied ? "true" : "false") +
         ":presets=" + std::to_string(panel.presets.size()) +
         ":tonemap_mode=" +
         tonemap_mode_name(
             effective_settings(panel).tonemap_mode) +
         ":real_postfx=NOT_VERIFIED";
}

inline std::string describe_panel(const PostFxPanel& panel) {
  const PostFxSettings& s = effective_settings(panel);
  return "PostFxPanel presets=" +
         std::to_string(panel.presets.size()) +
         " active_preset_id=" +
         (panel.active_preset_id.empty()
              ? std::string("~")
              : panel.active_preset_id) +
         " tonemap_mode=" + tonemap_mode_name(s.tonemap_mode) +
         " exposure_ev=" + detail::fmt(s.exposure_ev) +
         " bloom_threshold=" + detail::fmt(s.bloom_threshold) +
         " applied=false"
         " real_window=NOT_VERIFIED"
         " real_postfx=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, strings
// percent-escaped (empty string is "~", a literal
// '~' escapes to %7E), floats with %.9g so a float
// round-trips exactly. Same panel always serializes
// to the same bytes; deserialize is strict about
// structure and transactional on the target panel.

namespace detail {
inline std::string escape(const std::string& value) {
  if (value.empty()) return "~";
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : value) {
    const bool plain = (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' ||
                       c == '-' || c == '.';
    if (plain) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}
inline bool unescape(const std::string& value,
                     std::string* out) {
  if (value == "~") {
    *out = "";
    return true;
  }
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '%') {
      result += value[i];
      continue;
    }
    if (i + 2 >= value.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    const int hi = digit(value[i + 1]);
    const int lo = digit(value[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = result;
  return true;
}
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    if (end == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start <= line.size()) {
    const std::size_t end = line.find(' ', start);
    if (end == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  return fields;
}
inline bool field_value(const std::vector<std::string>& fields,
                        std::size_t index, const char* key,
                        std::string* value) {
  if (index >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[index].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[index].substr(prefix.size());
  return true;
}
inline bool parse_u64(const std::string& text,
                      std::uint64_t* value) {
  if (text.empty() || text.size() > 18) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    result = result * 10 + static_cast<std::uint64_t>(c - '0');
  }
  *value = result;
  return true;
}
inline bool parse_i64(const std::string& text,
                      std::int64_t* value) {
  if (text.empty()) return false;
  const bool negative = text[0] == '-';
  std::uint64_t magnitude = 0;
  if (!parse_u64(text.substr(negative ? 1 : 0), &magnitude) ||
      magnitude > 0x7fffffffffffffffull)
    return false;
  *value = negative ? -static_cast<std::int64_t>(magnitude)
                    : static_cast<std::int64_t>(magnitude);
  return true;
}
inline bool parse_f32(const std::string& text, float* value) {
  if (text.empty()) return false;
  errno = 0;
  char* end = nullptr;
  const float parsed = std::strtof(text.c_str(), &end);
  if (errno != 0 || end == text.c_str() ||
      *end != '\0' || !std::isfinite(parsed))
    return false;
  *value = parsed;
  return true;
}
inline std::string fmt_f32(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.9g",
                static_cast<double>(value == 0.0f ? 0.0f
                                                   : value));
  return buf;
}
inline bool parse_bool(const std::string& text, bool* value) {
  if (text == "0") { *value = false; return true; }
  if (text == "1") { *value = true; return true; }
  return false;
}
inline const char* bool_text(bool value) {
  return value ? "1" : "0";
}
}  // namespace detail

namespace detail {
inline bool tonemap_mode_from(const std::string& name,
                              TonemapMode* mode) {
  if (name == "none") *mode = TonemapMode::None;
  else if (name == "reinhard") *mode = TonemapMode::Reinhard;
  else if (name == "aces") *mode = TonemapMode::Aces;
  else if (name == "agx") *mode = TonemapMode::Agx;
  else if (name == "neutral") *mode = TonemapMode::Neutral;
  else if (name == "hable") *mode = TonemapMode::Hable;
  else return false;
  return true;
}
inline std::string settings_fields(const PostFxSettings& s) {
  return " render_width_px=" +
         std::to_string(s.render_width_px) +
         " render_height_px=" +
         std::to_string(s.render_height_px) +
         " bloom_enabled=" +
         std::string(bool_text(s.bloom_enabled)) +
         " bloom_threshold=" + fmt_f32(s.bloom_threshold) +
         " bloom_intensity=" + fmt_f32(s.bloom_intensity) +
         " bloom_radius_px=" + fmt_f32(s.bloom_radius_px) +
         " bloom_scatter=" + fmt_f32(s.bloom_scatter) +
         " bloom_tint_r=" + fmt_f32(s.bloom_tint_r) +
         " bloom_tint_g=" + fmt_f32(s.bloom_tint_g) +
         " bloom_tint_b=" + fmt_f32(s.bloom_tint_b) +
         " tonemap_mode=" + tonemap_mode_name(s.tonemap_mode) +
         " exposure_ev=" + fmt_f32(s.exposure_ev) +
         " gamma=" + fmt_f32(s.gamma) +
         " white_point=" + fmt_f32(s.white_point) +
         " vignette_enabled=" +
         std::string(bool_text(s.vignette_enabled)) +
         " vignette_intensity=" +
         fmt_f32(s.vignette_intensity) +
         " vignette_smoothness=" +
         fmt_f32(s.vignette_smoothness) +
         " vignette_roundness=" +
         fmt_f32(s.vignette_roundness) +
         " vignette_center_x=" +
         fmt_f32(s.vignette_center_x) +
         " vignette_center_y=" +
         fmt_f32(s.vignette_center_y);
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool applied = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(const PostFxPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "postfx68-panel v1\n";
  out += "applied=false\n";
  out += "settings" + detail::settings_fields(panel.settings) +
         "\n";
  out += "active_preset_id=" +
         detail::escape(panel.active_preset_id) + "\n";
  out += "presets=" + std::to_string(panel.presets.size()) + "\n";
  for (const PostFxPreset& preset : panel.presets)
    out += "preset id=" + detail::escape(preset.id) +
           detail::settings_fields(preset.settings) + "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     PostFxPanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("PostFxDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  const auto next_fields =
      [&lines, &cursor](const char* tag,
                        std::size_t field_count,
                        std::vector<std::string>* fields) {
        if (cursor >= lines.size()) return false;
        *fields = detail::split_fields(lines[cursor]);
        if (fields->size() != field_count + 1 ||
            (*fields)[0] != tag)
          return false;
        ++cursor;
        return true;
      };
  const auto count_line =
      [&lines, &cursor](const char* key, std::size_t cap,
                        std::uint64_t* count) {
        const std::string prefix = std::string(key) + "=";
        if (cursor >= lines.size() ||
            lines[cursor].compare(0, prefix.size(), prefix) !=
                0 ||
            !detail::parse_u64(
                lines[cursor].substr(prefix.size()), count) ||
            *count > cap)
          return false;
        ++cursor;
        return true;
      };
  const auto parse_settings =
      [](const std::vector<std::string>& fields,
         std::size_t base, PostFxSettings* s) {
        std::string value;
        std::int64_t i64 = 0;
        const auto int_field = [&fields, &value, &i64](
                                   std::size_t index,
                                   const char* key, int* out) {
          if (!detail::field_value(fields, index, key, &value) ||
              !detail::parse_i64(value, &i64) ||
              i64 < -2147483648ll || i64 > 2147483647ll)
            return false;
          *out = static_cast<int>(i64);
          return true;
        };
        const auto float_field = [&fields, &value](
                                     std::size_t index,
                                     const char* key,
                                     float* out) {
          return detail::field_value(fields, index, key,
                                     &value) &&
                 detail::parse_f32(value, out);
        };
        const auto bool_field = [&fields, &value](
                                    std::size_t index,
                                    const char* key, bool* out) {
          return detail::field_value(fields, index, key,
                                     &value) &&
                 detail::parse_bool(value, out);
        };
        return int_field(base + 1, "render_width_px",
                         &s->render_width_px) &&
               int_field(base + 2, "render_height_px",
                         &s->render_height_px) &&
               bool_field(base + 3, "bloom_enabled",
                          &s->bloom_enabled) &&
               float_field(base + 4, "bloom_threshold",
                           &s->bloom_threshold) &&
               float_field(base + 5, "bloom_intensity",
                           &s->bloom_intensity) &&
               float_field(base + 6, "bloom_radius_px",
                           &s->bloom_radius_px) &&
               float_field(base + 7, "bloom_scatter",
                           &s->bloom_scatter) &&
               float_field(base + 8, "bloom_tint_r",
                           &s->bloom_tint_r) &&
               float_field(base + 9, "bloom_tint_g",
                           &s->bloom_tint_g) &&
               float_field(base + 10, "bloom_tint_b",
                           &s->bloom_tint_b) &&
               detail::field_value(fields, base + 11,
                                   "tonemap_mode", &value) &&
               detail::tonemap_mode_from(value,
                                         &s->tonemap_mode) &&
               float_field(base + 12, "exposure_ev",
                           &s->exposure_ev) &&
               float_field(base + 13, "gamma", &s->gamma) &&
               float_field(base + 14, "white_point",
                           &s->white_point) &&
               bool_field(base + 15, "vignette_enabled",
                          &s->vignette_enabled) &&
               float_field(base + 16, "vignette_intensity",
                           &s->vignette_intensity) &&
               float_field(base + 17, "vignette_smoothness",
                           &s->vignette_smoothness) &&
               float_field(base + 18, "vignette_roundness",
                           &s->vignette_roundness) &&
               float_field(base + 19, "vignette_center_x",
                           &s->vignette_center_x) &&
               float_field(base + 20, "vignette_center_y",
                           &s->vignette_center_y);
      };
  if (lines.size() < 2 || lines[0] != "postfx68-panel v1")
    return "PostFxDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "applied=false")
    return "PostFxDeserializeInvalid:line=2:reason="
           "applied_not_false";
  cursor = 2;
  PostFxPanel next;
  std::vector<std::string> fields;
  std::string value;
  std::uint64_t count = 0;
  if (!next_fields("settings", 20, &fields) ||
      !parse_settings(fields, 0, &next.settings))
    return fail("settings_line");
  {
    const std::string prefix = "active_preset_id=";
    if (cursor >= lines.size() ||
        lines[cursor].compare(0, prefix.size(), prefix) != 0 ||
        !detail::unescape(lines[cursor].substr(prefix.size()),
                          &next.active_preset_id))
      return fail("active_preset_line");
    ++cursor;
  }
  if (!count_line("presets", kMaxPresets, &count))
    return fail("presets_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    PostFxPreset preset;
    if (!next_fields("preset", 21, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &preset.id) ||
        !parse_settings(fields, 1, &preset.settings))
      return fail("preset_line");
    next.presets.push_back(preset);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::postfx68
