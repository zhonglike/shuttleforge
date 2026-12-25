// Localization + accessibility settings model (2026-12-25).
// Clean-room CPU software layer: string tables with fallback chain
// and missing-key reporting, zh/en plural rules, placeholder
// validation, font fallback chain declaration (MiSans / 小米兰亭
// first, no font files bundled), accessibility settings with named
// validation + serialization, colorblind filter matrices.
// NOT_VERIFIED: real font rendering/shaping, platform locale
// detection, actual subtitle/colorblind presentation on screen.
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace wf::l10n {

enum class L10nError {
  None,
  MissingKey,
  PlaceholderMismatch,  // {n} set differs between locales / args
  InvalidLocale,
  InvalidValue,         // setting out of range (named by field)
  ParseError,
  DuplicateEntry,
};

inline const char* to_string(L10nError e) {
  switch (e) {
    case L10nError::None: return "None";
    case L10nError::MissingKey: return "MissingKey";
    case L10nError::PlaceholderMismatch: return "PlaceholderMismatch";
    case L10nError::InvalidLocale: return "InvalidLocale";
    case L10nError::InvalidValue: return "InvalidValue";
    case L10nError::ParseError: return "ParseError";
    case L10nError::DuplicateEntry: return "DuplicateEntry";
  }
  return "?";
}

// "zh-CN" -> {"zh-CN","zh","en"} ; "en-US" -> {"en-US","en"}.
// English is the final fallback before the raw key.
inline std::vector<std::string> fallback_chain(const std::string& locale) {
  std::vector<std::string> chain;
  if (locale.empty()) return chain;
  chain.push_back(locale);
  std::size_t dash = locale.find('-');
  if (dash != std::string::npos && dash > 0)
    chain.push_back(locale.substr(0, dash));
  if (chain.back() != "en") chain.push_back("en");
  return chain;
}

// Plural category. Chinese: single form. English: one/other.
// Unknown locales use other-only (safe, reported by caller if needed).
inline std::string plural_category(const std::string& locale,
                                   std::int64_t n) {
  std::string lang = locale.substr(0, locale.find('-'));
  if (lang == "zh" || lang == "ja" || lang == "ko") return "other";
  if (lang == "en") return n == 1 ? "one" : "other";
  return "other";
}

// Placeholder indices used in a template: "{0} 个 {1}" -> {0,1}.
// Malformed braces are ignored here and caught by format validation.
inline std::set<int> placeholders_of(const std::string& text) {
  std::set<int> out;
  for (std::size_t i = 0; i + 2 < text.size(); ++i) {
    if (text[i] != '{') continue;
    std::size_t j = i + 1;
    int v = 0;
    bool digits = false;
    while (j < text.size() && text[j] >= '0' && text[j] <= '9') {
      v = v * 10 + (text[j] - '0');
      digits = true;
      ++j;
    }
    if (digits && j < text.size() && text[j] == '}') out.insert(v);
  }
  return out;
}

class StringTable {
 public:
  // Plain entry. Duplicate locale+key is a named reject (no silent
  // overwrite of shipped text).
  L10nError add(const std::string& locale, const std::string& key,
                const std::string& text) {
    if (locale.empty() || key.empty()) return L10nError::InvalidLocale;
    auto& table = tables_[locale];
    if (table.count(key)) return L10nError::DuplicateEntry;
    table[key] = text;
    return L10nError::None;
  }
  // Plural entry: category -> text, stored under key#category.
  L10nError add_plural(const std::string& locale, const std::string& key,
                       const std::map<std::string, std::string>& forms) {
    if (forms.empty() || !forms.count("other"))
      return L10nError::InvalidValue;  // "other" is mandatory
    for (const auto& [cat, text] : forms) {
      L10nError e = add(locale, key + "#" + cat, text);
      if (e != L10nError::None) return e;
    }
    return L10nError::None;
  }

  bool has_locale(const std::string& locale) const {
    return tables_.count(locale) > 0;
  }

  // Lookup with fallback. Missing everywhere: returns the key itself
  // (visible in UI, never blank) and records it for the report.
  std::string get(const std::string& locale, const std::string& key) {
    for (const auto& loc : fallback_chain(locale)) {
      auto t = tables_.find(loc);
      if (t == tables_.end()) continue;
      auto it = t->second.find(key);
      if (it != t->second.end()) return it->second;
    }
    missing_.insert(locale + ":" + key);
    return key;
  }

  std::string get_plural(const std::string& locale, const std::string& key,
                         std::int64_t n) {
    std::string cat = plural_category(locale, n);
    std::string text = get(locale, key + "#" + cat);
    if (text == key + "#" + cat && cat != "other")
      text = get(locale, key + "#other");
    return text;
  }

  // Format {0}..{k-1}. Arg count must cover every placeholder and
  // placeholders must be contiguous from 0, else named reject.
  static std::pair<std::optional<std::string>, L10nError> format(
      const std::string& templ, const std::vector<std::string>& args) {
    std::set<int> ph = placeholders_of(templ);
    if (!ph.empty()) {
      int expect = 0;
      for (int v : ph) {
        if (v != expect++) return {std::nullopt, L10nError::PlaceholderMismatch};
      }
      if (static_cast<std::size_t>(expect) != args.size())
        return {std::nullopt, L10nError::PlaceholderMismatch};
    } else if (!args.empty()) {
      return {std::nullopt, L10nError::PlaceholderMismatch};
    }
    std::string out;
    for (std::size_t i = 0; i < templ.size();) {
      if (templ[i] == '{') {
        std::size_t close = templ.find('}', i);
        if (close != std::string::npos && close > i + 1) {
          std::string num = templ.substr(i + 1, close - i - 1);
          bool digits = true;
          for (char c : num) digits = digits && c >= '0' && c <= '9';
          if (digits) {
            out += args[static_cast<std::size_t>(std::stoi(num))];
            i = close + 1;
            continue;
          }
        }
      }
      out += templ[i++];
    }
    return {out, L10nError::None};
  }

  // Cross-locale consistency: every locale's entry for a key must
  // use the same placeholder set as the reference locale ("en").
  // Returns offending "locale:key" list (empty = consistent).
  std::vector<std::string> placeholder_violations() const {
    std::vector<std::string> bad;
    auto ref = tables_.find("en");
    if (ref == tables_.end()) return bad;
    for (const auto& [locale, table] : tables_) {
      if (locale == "en") continue;
      for (const auto& [key, text] : table) {
        auto it = ref->second.find(key);
        if (it == ref->second.end()) continue;
        if (placeholders_of(text) != placeholders_of(it->second))
          bad.push_back(locale + ":" + key);
      }
    }
    return bad;
  }

  // Keys present in reference locale but absent in `locale`
  // (exact locale only, fallback does not count as translated).
  std::vector<std::string> untranslated(const std::string& locale) const {
    std::vector<std::string> out;
    auto ref = tables_.find("en");
    if (ref == tables_.end()) return out;
    auto t = tables_.find(locale);
    for (const auto& [key, text] : ref->second) {
      (void)text;
      if (t == tables_.end() || !t->second.count(key)) out.push_back(key);
    }
    return out;
  }

  const std::set<std::string>& missing_report() const { return missing_; }
  void clear_missing() { missing_.clear(); }

 private:
  std::map<std::string, std::map<std::string, std::string>> tables_;
  std::set<std::string> missing_;
};

// Font fallback chain declaration. Names only; no font files are
// bundled by this layer, licensing of the fonts stays with whoever
// ships them. Owner standard: MiSans + 小米兰亭 first.
struct FontFallbackChain {
  std::vector<std::string> families{"MiSans", "小米兰亭", "Noto Sans CJK SC",
                                    "sans-serif"};
  L10nError validate() const {
    if (families.empty()) return L10nError::InvalidValue;
    std::set<std::string> seen;
    for (const auto& f : families) {
      if (f.empty() || seen.count(f)) return L10nError::InvalidValue;
      seen.insert(f);
    }
    return L10nError::None;
  }
  // CSS-style font-family value for UI layers that accept one.
  std::string css_value() const {
    std::string out;
    for (std::size_t i = 0; i < families.size(); ++i) {
      if (i) out += ", ";
      out += "\"" + families[i] + "\"";
    }
    return out;
  }
};

enum class ColorblindMode { None, Protanopia, Deuteranopia, Tritanopia };

inline const char* to_string(ColorblindMode m) {
  switch (m) {
    case ColorblindMode::None: return "none";
    case ColorblindMode::Protanopia: return "protanopia";
    case ColorblindMode::Deuteranopia: return "deuteranopia";
    case ColorblindMode::Tritanopia: return "tritanopia";
  }
  return "?";
}
inline std::optional<ColorblindMode> colorblind_from_string(
    const std::string& s) {
  if (s == "none") return ColorblindMode::None;
  if (s == "protanopia") return ColorblindMode::Protanopia;
  if (s == "deuteranopia") return ColorblindMode::Deuteranopia;
  if (s == "tritanopia") return ColorblindMode::Tritanopia;
  return std::nullopt;
}

// Standard simulation matrices (Machado-style, row-major RGB).
// Strength 0..1 blends identity -> full simulation.
inline std::array<float, 9> colorblind_matrix(ColorblindMode mode,
                                              float strength) {
  static const std::array<float, 9> kIdentity{1, 0, 0, 0, 1, 0, 0, 0, 1};
  static const std::array<float, 9> kProtan{
      0.567f, 0.433f, 0.0f, 0.558f, 0.442f, 0.0f, 0.0f, 0.242f, 0.758f};
  static const std::array<float, 9> kDeutan{
      0.625f, 0.375f, 0.0f, 0.700f, 0.300f, 0.0f, 0.0f, 0.300f, 0.700f};
  static const std::array<float, 9> kTritan{
      0.950f, 0.050f, 0.0f, 0.0f, 0.433f, 0.567f, 0.0f, 0.475f, 0.525f};
  const std::array<float, 9>* full = &kIdentity;
  if (mode == ColorblindMode::Protanopia) full = &kProtan;
  if (mode == ColorblindMode::Deuteranopia) full = &kDeutan;
  if (mode == ColorblindMode::Tritanopia) full = &kTritan;
  float s = std::clamp(strength, 0.0f, 1.0f);
  std::array<float, 9> out;
  for (int i = 0; i < 9; ++i)
    out[static_cast<std::size_t>(i)] =
        kIdentity[static_cast<std::size_t>(i)] * (1.0f - s) +
        (*full)[static_cast<std::size_t>(i)] * s;
  return out;
}

enum class OneHandPreset { Off, LeftHand, RightHand };

struct AccessibilitySettings {
  bool subtitles = true;
  float subtitle_scale = 1.0f;      // [0.7, 2.0]
  float subtitle_bg_opacity = 0.6f; // [0, 1]
  ColorblindMode colorblind = ColorblindMode::None;
  float colorblind_strength = 1.0f; // [0, 1]
  float screen_shake_scale = 1.0f;  // [0, 1]; 0 = off
  bool reduce_flashing = false;     // cap flash intensity/frequency
  float flash_intensity_cap = 0.35f;// [0, 1], used when reduce_flashing
  OneHandPreset one_hand = OneHandPreset::Off;
  // Actions where hold becomes toggle (e.g. "crouch", "aim").
  std::vector<std::string> hold_to_toggle;
  bool invert_look_y = false;
  float look_sensitivity_scale = 1.0f;  // [0.2, 3.0]

  // Returns "" when valid, else the offending field name.
  std::string validate() const {
    auto range = [](float v, float lo, float hi) {
      return std::isfinite(v) && v >= lo && v <= hi;
    };
    if (!range(subtitle_scale, 0.7f, 2.0f)) return "subtitle_scale";
    if (!range(subtitle_bg_opacity, 0.0f, 1.0f))
      return "subtitle_bg_opacity";
    if (!range(colorblind_strength, 0.0f, 1.0f))
      return "colorblind_strength";
    if (!range(screen_shake_scale, 0.0f, 1.0f)) return "screen_shake_scale";
    if (!range(flash_intensity_cap, 0.0f, 1.0f))
      return "flash_intensity_cap";
    if (!range(look_sensitivity_scale, 0.2f, 3.0f))
      return "look_sensitivity_scale";
    std::set<std::string> seen;
    for (const auto& a : hold_to_toggle) {
      if (a.empty() || seen.count(a)) return "hold_to_toggle";
      seen.insert(a);
    }
    return "";
  }

  // One-hand key presets: action -> suggested keyboard control.
  // Data only; applying them goes through ActionMap::rebind_source.
  static std::map<std::string, std::string> one_hand_bindings(
      OneHandPreset preset) {
    if (preset == OneHandPreset::LeftHand)
      return {{"move", "wasd"}, {"jump", "Space"}, {"interact", "E"},
              {"crouch", "C"},  {"sprint", "Shift"}};
    if (preset == OneHandPreset::RightHand)
      return {{"move", "arrows"}, {"jump", "Numpad0"},
              {"interact", "Numpad1"}, {"crouch", "Numpad2"},
              {"sprint", "NumpadEnter"}};
    return {};
  }

  std::string serialize() const {
    std::string out;
    auto kv = [&](const std::string& k, const std::string& v) {
      out += k + "=" + v + "\n";
    };
    kv("subtitles", subtitles ? "1" : "0");
    kv("subtitle_scale", std::to_string(subtitle_scale));
    kv("subtitle_bg_opacity", std::to_string(subtitle_bg_opacity));
    kv("colorblind", to_string(colorblind));
    kv("colorblind_strength", std::to_string(colorblind_strength));
    kv("screen_shake_scale", std::to_string(screen_shake_scale));
    kv("reduce_flashing", reduce_flashing ? "1" : "0");
    kv("flash_intensity_cap", std::to_string(flash_intensity_cap));
    kv("one_hand", one_hand == OneHandPreset::LeftHand    ? "left"
                   : one_hand == OneHandPreset::RightHand ? "right"
                                                          : "off");
    std::string toggles;
    for (std::size_t i = 0; i < hold_to_toggle.size(); ++i) {
      if (i) toggles += ",";
      toggles += hold_to_toggle[i];
    }
    kv("hold_to_toggle", toggles);
    kv("invert_look_y", invert_look_y ? "1" : "0");
    kv("look_sensitivity_scale", std::to_string(look_sensitivity_scale));
    return out;
  }

  // Unknown keys are a named parse error (typos must not silently
  // reset a player's accessibility choices); invalid values report
  // the field name via validate().
  static std::pair<std::optional<AccessibilitySettings>, std::string>
  deserialize(const std::string& text) {
    AccessibilitySettings s;
    std::size_t pos = 0;
    auto parse_float = [](const std::string& v, float& out) {
      try {
        std::size_t used = 0;
        out = std::stof(v, &used);
        return used == v.size();
      } catch (...) {
        return false;
      }
    };
    while (pos < text.size()) {
      std::size_t nl = text.find('\n', pos);
      std::string line = text.substr(
          pos, nl == std::string::npos ? std::string::npos : nl - pos);
      pos = nl == std::string::npos ? text.size() : nl + 1;
      if (line.empty()) continue;
      std::size_t eq = line.find('=');
      if (eq == std::string::npos) return {std::nullopt, line};
      std::string k = line.substr(0, eq), v = line.substr(eq + 1);
      bool ok = true;
      if (k == "subtitles") s.subtitles = v == "1";
      else if (k == "subtitle_scale") ok = parse_float(v, s.subtitle_scale);
      else if (k == "subtitle_bg_opacity")
        ok = parse_float(v, s.subtitle_bg_opacity);
      else if (k == "colorblind") {
        auto m = colorblind_from_string(v);
        if (!m) return {std::nullopt, k};
        s.colorblind = *m;
      } else if (k == "colorblind_strength")
        ok = parse_float(v, s.colorblind_strength);
      else if (k == "screen_shake_scale")
        ok = parse_float(v, s.screen_shake_scale);
      else if (k == "reduce_flashing") s.reduce_flashing = v == "1";
      else if (k == "flash_intensity_cap")
        ok = parse_float(v, s.flash_intensity_cap);
      else if (k == "one_hand") {
        if (v == "left") s.one_hand = OneHandPreset::LeftHand;
        else if (v == "right") s.one_hand = OneHandPreset::RightHand;
        else if (v == "off") s.one_hand = OneHandPreset::Off;
        else return {std::nullopt, k};
      } else if (k == "hold_to_toggle") {
        s.hold_to_toggle.clear();
        std::size_t p = 0;
        while (!v.empty() && p <= v.size()) {
          std::size_t comma = v.find(',', p);
          std::string item = v.substr(
              p, comma == std::string::npos ? std::string::npos : comma - p);
          if (!item.empty()) s.hold_to_toggle.push_back(item);
          if (comma == std::string::npos) break;
          p = comma + 1;
        }
      } else if (k == "invert_look_y") s.invert_look_y = v == "1";
      else if (k == "look_sensitivity_scale")
        ok = parse_float(v, s.look_sensitivity_scale);
      else
        return {std::nullopt, k};  // unknown key, named
      if (!ok) return {std::nullopt, k};
    }
    std::string bad = s.validate();
    if (!bad.empty()) return {std::nullopt, bad};
    return {s, ""};
  }
};

}  // namespace wf::l10n
