#pragma once

// Shuttleforge editor step 19 (sixty-ninth cut,
// 2026-12-26): accessibility panel, data layer.
// Colour-vision mode and strength, contrast target,
// UI / subtitle text scale, reduce-motion with a
// motion-intensity cap, screen-shake scale, flash
// reduction, and subtitle switches are authored
// with range checks and cross-field contradictions
// refused by name (a colour-vision mode with zero
// strength or strength with no mode, high contrast
// below the WCAG AA 4.5:1 floor, reduce-motion with
// motion intensity still high, flash reduction with
// flash intensity uncapped, subtitles enabled with
// a near-transparent background or disabled with a
// background opacity still authored). Input
// remapping entries (action, primary / secondary
// key, context) are conflict-checked: the same key
// bound to two actions in one context, or a global
// binding colliding with any context, is refused by
// name; the same key in disjoint contexts is legal.
// Reserved keys and primary equal to secondary are
// refused by name. Edits are transactional: a
// refused edit leaves the panel untouched.
// Serialisation is deterministic (fixed field order,
// exact float round-trip) and deserialise is strict
// and transactional.
//
// Caliber, in plain fields: applied=false
// everywhere. Nothing here recolours a frame,
// rescales a UI, captures a real key press or
// writes a settings file; apply is refused by name.
// Header-only; real-window panel rendering, real
// accessibility application and real input capture
// NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::accessibility69 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealAccessibilityVerified = false;
inline constexpr bool kRealInputVerified = false;
inline constexpr std::size_t kMaxBindings = 256;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr float kMinContrastRatio = 1.0f;
inline constexpr float kMaxContrastRatio = 21.0f;
// WCAG AA floor for normal text; AAA is 7:1.
inline constexpr float kContrastAaFloor = 4.5f;
inline constexpr float kContrastAaaFloor = 7.0f;
inline constexpr float kMinTextScale = 0.5f;
inline constexpr float kMaxTextScale = 3.0f;
// With reduce-motion on, authored motion intensity
// must stay at or below this cap.
inline constexpr float kReduceMotionIntensityCap = 0.25f;
// With flash reduction on, authored flash intensity
// must stay at or below this cap.
inline constexpr float kFlashReductionIntensityCap = 0.25f;
// Subtitle background must be at least this opaque
// to count as a readable backing.
inline constexpr float kMinSubtitleBackgroundOpacity = 0.3f;
inline constexpr int kMaxSubtitleLines = 4;

enum class ColorVisionMode {
  None,
  Protanopia,    // red-blind
  Deuteranopia,  // green-blind
  Tritanopia,    // blue-blind
  Achromatopsia  // total colour blindness
};
enum class BindingContext { Gameplay, Menu, Global };

inline const char* color_vision_mode_name(ColorVisionMode mode) {
  switch (mode) {
    case ColorVisionMode::None: return "none";
    case ColorVisionMode::Protanopia: return "protanopia";
    case ColorVisionMode::Deuteranopia: return "deuteranopia";
    case ColorVisionMode::Tritanopia: return "tritanopia";
    case ColorVisionMode::Achromatopsia: return "achromatopsia";
  }
  return "unknown";
}
inline const char* binding_context_name(BindingContext context) {
  switch (context) {
    case BindingContext::Gameplay: return "gameplay";
    case BindingContext::Menu: return "menu";
    case BindingContext::Global: return "global";
  }
  return "unknown";
}

// Keys the shell keeps for itself; remapping onto
// one is refused by name.
inline bool key_reserved(const std::string& key) {
  return key == "escape" || key == "f1" || key == "print_screen" ||
         key == "pause";
}

struct AccessibilitySettings {
  ColorVisionMode color_vision_mode = ColorVisionMode::None;
  // 0..1 correction strength; must be 0 with mode
  // none and above 0 with any mode authored.
  float color_vision_strength = 0.0f;
  bool high_contrast = false;
  float contrast_ratio_target = 4.5f;
  float ui_text_scale = 1.0f;
  float subtitle_text_scale = 1.0f;
  bool reduce_motion = false;
  float motion_intensity = 1.0f;
  float screen_shake_scale = 1.0f;
  bool flash_reduction = false;
  float flash_intensity = 1.0f;
  bool subtitles_enabled = true;
  // 0 when subtitles are disabled; at least
  // kMinSubtitleBackgroundOpacity when enabled.
  float subtitle_background_opacity = 0.6f;
  int subtitle_max_lines = 2;
  bool hold_to_toggle = false;
  bool operator==(const AccessibilitySettings& o) const {
    return color_vision_mode == o.color_vision_mode &&
           color_vision_strength == o.color_vision_strength &&
           high_contrast == o.high_contrast &&
           contrast_ratio_target == o.contrast_ratio_target &&
           ui_text_scale == o.ui_text_scale &&
           subtitle_text_scale == o.subtitle_text_scale &&
           reduce_motion == o.reduce_motion &&
           motion_intensity == o.motion_intensity &&
           screen_shake_scale == o.screen_shake_scale &&
           flash_reduction == o.flash_reduction &&
           flash_intensity == o.flash_intensity &&
           subtitles_enabled == o.subtitles_enabled &&
           subtitle_background_opacity ==
               o.subtitle_background_opacity &&
           subtitle_max_lines == o.subtitle_max_lines &&
           hold_to_toggle == o.hold_to_toggle;
  }
};

struct InputBinding {
  std::string action_id;
  std::string primary_key;
  // Empty means no secondary key authored.
  std::string secondary_key;
  BindingContext context = BindingContext::Gameplay;
  bool operator==(const InputBinding& o) const {
    return action_id == o.action_id &&
           primary_key == o.primary_key &&
           secondary_key == o.secondary_key &&
           context == o.context;
  }
};

struct AccessibilityPanel {
  AccessibilitySettings settings;
  std::vector<InputBinding> bindings;
  // Plain caliber: authoring data only, never
  // applied to a running game by this layer.
  bool applied = false;
  const InputBinding* find_binding(
      const std::string& action_id,
      BindingContext context) const {
    for (const InputBinding& entry : bindings)
      if (entry.action_id == action_id &&
          entry.context == context)
        return &entry;
    return nullptr;
  }
  bool operator==(const AccessibilityPanel& o) const {
    return settings == o.settings && bindings == o.bindings &&
           applied == o.applied;
  }
};

inline float effective_ui_font_px(
    const AccessibilitySettings& settings, float base_px) {
  return base_px * settings.ui_text_scale;
}
inline bool contrast_meets_aa(
    const AccessibilitySettings& settings) {
  return settings.contrast_ratio_target >= kContrastAaFloor;
}
inline bool contrast_meets_aaa(
    const AccessibilitySettings& settings) {
  return settings.contrast_ratio_target >= kContrastAaaFloor;
}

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
inline std::string range_error(const char* name, float value,
                               float lo, float hi) {
  const bool bad = !std::isfinite(value) || value < lo ||
                   value > hi;
  if (!bad) return "";
  return std::string("AccessibilityFieldOutOfRange:settings:") +
         name + "=" + fmt(value) + ":range=" + fmt(lo) + ".." +
         fmt(hi);
}
inline bool contexts_collide(BindingContext a, BindingContext b) {
  return a == b || a == BindingContext::Global ||
         b == BindingContext::Global;
}
}  // namespace detail

inline std::string validate_settings(
    const AccessibilitySettings& s) {
  std::string err;
  if (!(err = detail::range_error("color_vision_strength",
                                  s.color_vision_strength,
                                  0.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error("contrast_ratio_target",
                                  s.contrast_ratio_target,
                                  kMinContrastRatio,
                                  kMaxContrastRatio))
           .empty())
    return err;
  if (!(err = detail::range_error("ui_text_scale",
                                  s.ui_text_scale, kMinTextScale,
                                  kMaxTextScale))
           .empty())
    return err;
  if (!(err = detail::range_error("subtitle_text_scale",
                                  s.subtitle_text_scale,
                                  kMinTextScale, kMaxTextScale))
           .empty())
    return err;
  if (!(err = detail::range_error("motion_intensity",
                                  s.motion_intensity, 0.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error("screen_shake_scale",
                                  s.screen_shake_scale, 0.0f,
                                  1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error("flash_intensity",
                                  s.flash_intensity, 0.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(
            "subtitle_background_opacity",
            s.subtitle_background_opacity, 0.0f, 1.0f))
           .empty())
    return err;
  if (s.subtitle_max_lines < 1 ||
      s.subtitle_max_lines > kMaxSubtitleLines)
    return "AccessibilityFieldOutOfRange:settings"
           ":subtitle_max_lines=" +
           std::to_string(s.subtitle_max_lines) + ":range=1.." +
           std::to_string(kMaxSubtitleLines);
  if (s.color_vision_mode == ColorVisionMode::None &&
      s.color_vision_strength > 0.0f)
    return "AccessibilityColorVisionStrengthWithoutMode"
           ":color_vision_mode=none:color_vision_strength=" +
           detail::fmt(s.color_vision_strength);
  if (s.color_vision_mode != ColorVisionMode::None &&
      s.color_vision_strength <= 0.0f)
    return "AccessibilityColorVisionModeZeroStrength"
           ":color_vision_mode=" +
           std::string(color_vision_mode_name(s.color_vision_mode)) +
           ":color_vision_strength=" +
           detail::fmt(s.color_vision_strength);
  if (s.high_contrast &&
      s.contrast_ratio_target < kContrastAaFloor)
    return "AccessibilityHighContrastBelowAa"
           ":high_contrast=true:contrast_ratio_target=" +
           detail::fmt(s.contrast_ratio_target) +
           ":aa_floor=" + detail::fmt(kContrastAaFloor);
  if (s.reduce_motion &&
      s.motion_intensity > kReduceMotionIntensityCap)
    return "AccessibilityReduceMotionIntensityTooHigh"
           ":reduce_motion=true:motion_intensity=" +
           detail::fmt(s.motion_intensity) + ":cap=" +
           detail::fmt(kReduceMotionIntensityCap);
  if (s.reduce_motion && s.screen_shake_scale > 0.0f)
    return "AccessibilityReduceMotionWithScreenShake"
           ":reduce_motion=true:screen_shake_scale=" +
           detail::fmt(s.screen_shake_scale) +
           ":expected=0";
  if (s.flash_reduction &&
      s.flash_intensity > kFlashReductionIntensityCap)
    return "AccessibilityFlashReductionIntensityTooHigh"
           ":flash_reduction=true:flash_intensity=" +
           detail::fmt(s.flash_intensity) + ":cap=" +
           detail::fmt(kFlashReductionIntensityCap);
  if (s.subtitles_enabled &&
      s.subtitle_background_opacity <
          kMinSubtitleBackgroundOpacity)
    return "AccessibilitySubtitleBackgroundTooTransparent"
           ":subtitles_enabled=true"
           ":subtitle_background_opacity=" +
           detail::fmt(s.subtitle_background_opacity) +
           ":floor=" +
           detail::fmt(kMinSubtitleBackgroundOpacity);
  if (!s.subtitles_enabled &&
      s.subtitle_background_opacity > 0.0f)
    return "AccessibilitySubtitlesDisabledButOpacitySet"
           ":subtitles_enabled=false"
           ":subtitle_background_opacity=" +
           detail::fmt(s.subtitle_background_opacity);
  return "";
}

inline std::string validate_binding(const InputBinding& binding) {
  if (!detail::valid_id(binding.action_id))
    return "AccessibilityBindingActionIdInvalid:action_id=" +
           binding.action_id;
  if (!detail::valid_id(binding.primary_key))
    return "AccessibilityBindingPrimaryKeyInvalid:action_id=" +
           binding.action_id +
           ":primary_key=" + binding.primary_key;
  if (!binding.secondary_key.empty() &&
      !detail::valid_id(binding.secondary_key))
    return "AccessibilityBindingSecondaryKeyInvalid:action_id=" +
           binding.action_id +
           ":secondary_key=" + binding.secondary_key;
  if (key_reserved(binding.primary_key))
    return "AccessibilityBindingKeyReserved:action_id=" +
           binding.action_id +
           ":primary_key=" + binding.primary_key;
  if (!binding.secondary_key.empty() &&
      key_reserved(binding.secondary_key))
    return "AccessibilityBindingKeyReserved:action_id=" +
           binding.action_id +
           ":secondary_key=" + binding.secondary_key;
  if (!binding.secondary_key.empty() &&
      binding.secondary_key == binding.primary_key)
    return "AccessibilityBindingPrimaryEqualsSecondary"
           ":action_id=" +
           binding.action_id +
           ":primary_key=" + binding.primary_key;
  return "";
}

// Whole-panel validation: settings, every binding,
// duplicate action+context pairs, and key conflicts
// across colliding contexts (global collides with
// everything; gameplay and menu may reuse a key).
inline std::string validate_panel(
    const AccessibilityPanel& panel) {
  if (panel.applied)
    return "AccessibilityAppliedInDataLayer:applied=true"
           ":expected=false";
  std::string err = validate_settings(panel.settings);
  if (!err.empty()) return err;
  if (panel.bindings.size() > kMaxBindings)
    return "AccessibilityBindingCountInvalid:count=" +
           std::to_string(panel.bindings.size()) + ":max=" +
           std::to_string(kMaxBindings);
  for (std::size_t i = 0; i < panel.bindings.size(); ++i) {
    const InputBinding& binding = panel.bindings[i];
    err = validate_binding(binding);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.bindings.size(); ++j) {
      const InputBinding& other = panel.bindings[j];
      if (other.action_id == binding.action_id &&
          other.context == binding.context)
        return "AccessibilityBindingDuplicate:action_id=" +
               binding.action_id + ":context=" +
               binding_context_name(binding.context);
      if (!detail::contexts_collide(binding.context,
                                    other.context))
        continue;
      const std::string keys_a[2] = {binding.primary_key,
                                     binding.secondary_key};
      const std::string keys_b[2] = {other.primary_key,
                                     other.secondary_key};
      for (const std::string& key_a : keys_a) {
        if (key_a.empty()) continue;
        for (const std::string& key_b : keys_b) {
          if (key_a != key_b) continue;
          return "AccessibilityBindingKeyConflict:key=" + key_a +
                 ":action_id=" + binding.action_id +
                 ":context=" +
                 binding_context_name(binding.context) +
                 ":other_action_id=" + other.action_id +
                 ":other_context=" +
                 binding_context_name(other.context);
        }
      }
    }
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_settings(
    AccessibilityPanel* panel,
    const AccessibilitySettings& settings) {
  AccessibilityPanel next = *panel;
  next.settings = settings;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_binding(AccessibilityPanel* panel,
                               const InputBinding& binding) {
  AccessibilityPanel next = *panel;
  next.bindings.push_back(binding);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_binding(AccessibilityPanel* panel,
                                  const InputBinding& binding) {
  AccessibilityPanel next = *panel;
  bool found = false;
  for (InputBinding& entry : next.bindings)
    if (entry.action_id == binding.action_id &&
        entry.context == binding.context) {
      entry = binding;
      found = true;
    }
  if (!found)
    return "AccessibilityBindingUnknown:action_id=" +
           binding.action_id + ":context=" +
           binding_context_name(binding.context);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_binding(AccessibilityPanel* panel,
                                  const std::string& action_id,
                                  BindingContext context) {
  if (panel->find_binding(action_id, context) == nullptr)
    return "AccessibilityBindingUnknown:action_id=" + action_id +
           ":context=" + binding_context_name(context);
  AccessibilityPanel next = *panel;
  std::vector<InputBinding> kept;
  for (const InputBinding& entry : next.bindings)
    if (!(entry.action_id == action_id &&
          entry.context == context))
      kept.push_back(entry);
  next.bindings = kept;
  *panel = next;
  return "";
}

struct AccessibilityReport {
  std::string error;
  std::string color_vision_mode;
  bool contrast_meets_aa = false;
  bool contrast_meets_aaa = false;
  float ui_text_scale = 1.0f;
  bool reduce_motion = false;
  bool subtitles_enabled = false;
  std::size_t binding_count = 0;
  // Conflicts are validation refusals, so a valid
  // panel always reports zero here.
  std::size_t key_conflicts = 0;
  // Report only: nothing is applied.
  bool applied = false;
  bool ok() const { return error.empty(); }
};

inline AccessibilityReport report_accessibility(
    const AccessibilityPanel& panel) {
  AccessibilityReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.color_vision_mode =
      color_vision_mode_name(panel.settings.color_vision_mode);
  report.contrast_meets_aa = contrast_meets_aa(panel.settings);
  report.contrast_meets_aaa =
      contrast_meets_aaa(panel.settings);
  report.ui_text_scale = panel.settings.ui_text_scale;
  report.reduce_motion = panel.settings.reduce_motion;
  report.subtitles_enabled = panel.settings.subtitles_enabled;
  report.binding_count = panel.bindings.size();
  return report;
}

// Applying accessibility settings to a running game
// is outside the data layer and is refused by name.
inline std::string apply(const AccessibilityPanel& panel) {
  return "AccessibilityApplyRefused:applied=" +
         std::string(panel.applied ? "true" : "false") +
         ":color_vision_mode=" +
         color_vision_mode_name(
             panel.settings.color_vision_mode) +
         ":bindings=" + std::to_string(panel.bindings.size()) +
         ":real_accessibility=NOT_VERIFIED";
}

inline std::string describe_panel(
    const AccessibilityPanel& panel) {
  const AccessibilityReport report =
      report_accessibility(panel);
  return "AccessibilityPanel color_vision_mode=" +
         std::string(color_vision_mode_name(
             panel.settings.color_vision_mode)) +
         " contrast_ratio_target=" +
         detail::fmt(panel.settings.contrast_ratio_target) +
         " contrast_meets_aa=" +
         (report.contrast_meets_aa ? "true" : "false") +
         " ui_text_scale=" +
         detail::fmt(panel.settings.ui_text_scale) +
         " reduce_motion=" +
         (panel.settings.reduce_motion ? "true" : "false") +
         " subtitles_enabled=" +
         (panel.settings.subtitles_enabled ? "true" : "false") +
         " bindings=" + std::to_string(panel.bindings.size()) +
         " applied=false"
         " real_window=NOT_VERIFIED"
         " real_accessibility=NOT_VERIFIED"
         " real_input=NOT_VERIFIED";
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
  if (errno != 0 || end == text.c_str() || *end != '\0' ||
      !std::isfinite(parsed))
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
inline bool color_vision_from(const std::string& name,
                              ColorVisionMode* out) {
  if (name == "none") *out = ColorVisionMode::None;
  else if (name == "protanopia")
    *out = ColorVisionMode::Protanopia;
  else if (name == "deuteranopia")
    *out = ColorVisionMode::Deuteranopia;
  else if (name == "tritanopia")
    *out = ColorVisionMode::Tritanopia;
  else if (name == "achromatopsia")
    *out = ColorVisionMode::Achromatopsia;
  else return false;
  return true;
}
inline bool context_from(const std::string& name,
                         BindingContext* out) {
  if (name == "gameplay") *out = BindingContext::Gameplay;
  else if (name == "menu") *out = BindingContext::Menu;
  else if (name == "global") *out = BindingContext::Global;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool applied = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(
    const AccessibilityPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  const AccessibilitySettings& s = panel.settings;
  out += "accessibility69-panel v1\n";
  out += "applied=false\n";
  out += "settings color_vision_mode=" +
         std::string(color_vision_mode_name(s.color_vision_mode)) +
         " color_vision_strength=" +
         detail::fmt_f32(s.color_vision_strength) +
         " high_contrast=" +
         std::string(detail::bool_text(s.high_contrast)) +
         " contrast_ratio_target=" +
         detail::fmt_f32(s.contrast_ratio_target) +
         " ui_text_scale=" + detail::fmt_f32(s.ui_text_scale) +
         " subtitle_text_scale=" +
         detail::fmt_f32(s.subtitle_text_scale) +
         " reduce_motion=" +
         std::string(detail::bool_text(s.reduce_motion)) +
         " motion_intensity=" +
         detail::fmt_f32(s.motion_intensity) +
         " screen_shake_scale=" +
         detail::fmt_f32(s.screen_shake_scale) +
         " flash_reduction=" +
         std::string(detail::bool_text(s.flash_reduction)) +
         " flash_intensity=" +
         detail::fmt_f32(s.flash_intensity) +
         " subtitles_enabled=" +
         std::string(detail::bool_text(s.subtitles_enabled)) +
         " subtitle_background_opacity=" +
         detail::fmt_f32(s.subtitle_background_opacity) +
         " subtitle_max_lines=" +
         std::to_string(s.subtitle_max_lines) +
         " hold_to_toggle=" +
         std::string(detail::bool_text(s.hold_to_toggle)) + "\n";
  out += "bindings=" + std::to_string(panel.bindings.size()) +
         "\n";
  for (const InputBinding& binding : panel.bindings)
    out += "binding action_id=" +
           detail::escape(binding.action_id) +
           " primary_key=" + detail::escape(binding.primary_key) +
           " secondary_key=" +
           detail::escape(binding.secondary_key) +
           " context=" + binding_context_name(binding.context) +
           "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(
    const std::string& text, AccessibilityPanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string(
               "AccessibilityDeserializeInvalid:line=") +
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
  if (lines.size() < 2 ||
      lines[0] != "accessibility69-panel v1")
    return "AccessibilityDeserializeInvalid:line=1:reason="
           "header";
  if (lines[1] != "applied=false")
    return "AccessibilityDeserializeInvalid:line=2:reason="
           "applied_not_false";
  cursor = 2;
  AccessibilityPanel next;
  AccessibilitySettings& s = next.settings;
  std::vector<std::string> fields;
  std::string value;
  std::uint64_t count = 0;
  std::int64_t i64 = 0;
  const auto float_field = [&fields, &value](std::size_t index,
                                             const char* key,
                                             float* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::parse_f32(value, out);
  };
  const auto bool_field = [&fields, &value](std::size_t index,
                                            const char* key,
                                            bool* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::parse_bool(value, out);
  };
  if (!next_fields("settings", 15, &fields) ||
      !detail::field_value(fields, 1, "color_vision_mode",
                           &value) ||
      !detail::color_vision_from(value, &s.color_vision_mode) ||
      !float_field(2, "color_vision_strength",
                   &s.color_vision_strength) ||
      !bool_field(3, "high_contrast", &s.high_contrast) ||
      !float_field(4, "contrast_ratio_target",
                   &s.contrast_ratio_target) ||
      !float_field(5, "ui_text_scale", &s.ui_text_scale) ||
      !float_field(6, "subtitle_text_scale",
                   &s.subtitle_text_scale) ||
      !bool_field(7, "reduce_motion", &s.reduce_motion) ||
      !float_field(8, "motion_intensity", &s.motion_intensity) ||
      !float_field(9, "screen_shake_scale",
                   &s.screen_shake_scale) ||
      !bool_field(10, "flash_reduction", &s.flash_reduction) ||
      !float_field(11, "flash_intensity", &s.flash_intensity) ||
      !bool_field(12, "subtitles_enabled",
                  &s.subtitles_enabled) ||
      !float_field(13, "subtitle_background_opacity",
                   &s.subtitle_background_opacity) ||
      !detail::field_value(fields, 14, "subtitle_max_lines",
                           &value) ||
      !detail::parse_i64(value, &i64) ||
      i64 < -2147483648ll || i64 > 2147483647ll ||
      !bool_field(15, "hold_to_toggle", &s.hold_to_toggle))
    return fail("settings_line");
  s.subtitle_max_lines = static_cast<int>(i64);
  if (!count_line("bindings", kMaxBindings, &count))
    return fail("bindings_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    InputBinding binding;
    const auto str_field = [&fields, &value](std::size_t index,
                                             const char* key,
                                             std::string* out) {
      return detail::field_value(fields, index, key, &value) &&
             detail::unescape(value, out);
    };
    if (!next_fields("binding", 4, &fields) ||
        !str_field(1, "action_id", &binding.action_id) ||
        !str_field(2, "primary_key", &binding.primary_key) ||
        !str_field(3, "secondary_key", &binding.secondary_key) ||
        !detail::field_value(fields, 4, "context", &value) ||
        !detail::context_from(value, &binding.context))
      return fail("binding_line");
    next.bindings.push_back(binding);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::accessibility69
