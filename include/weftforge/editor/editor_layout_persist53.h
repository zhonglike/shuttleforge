#pragma once

// Shuttleforge editor step 3 (fifty-third cut, 2026-12-26):
// ini layout persistence data layer. Step 2 seeded the
// DockSpace from editor_shell and left ini persistence
// disabled (io.IniFilename = nullptr, layout lost on
// restart -- named limit). This header is the testable
// contract for enabling it: a versioned ini text form of
// shell::DockLayout (params + per-panel zone/visible/min
// size), strict parsing with named refusals (version
// mismatch, corrupt line, unknown panel/zone/key,
// duplicate), and the enable/filename policy EditorApp
// applies when it sets io.IniFilename. Header-only, no
// ImGui/GPU/file IO: the caller owns reading/writing the
// file. Real-window GUI remains NOT_VERIFIED headless.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "weftforge/editor/editor_shell.h"

namespace wf::editor::layout53 {

inline constexpr int kLayoutIniVersion = 1;
inline constexpr const char* kLayoutIniDefaultFilename =
    "shuttleforge_editor_layout.ini";

// Enable policy: persistence is on by default this cut;
// the filename must stay a plain relative *.ini name so a
// layout file can never escape the project/user dir.
struct LayoutPersistConfig {
  bool enabled = true;
  std::string filename = kLayoutIniDefaultFilename;
  int version = kLayoutIniVersion;
};

// "" when the config may be applied, else a named refusal.
inline std::string validate_persist_config(
    const LayoutPersistConfig& cfg) {
  if (cfg.version != kLayoutIniVersion)
    return "LayoutIniVersionMismatch:config_version=" +
           std::to_string(cfg.version) + ":expected=" +
           std::to_string(kLayoutIniVersion);
  if (cfg.filename.empty())
    return "LayoutIniFilenameEmpty";
  if (cfg.filename.find('/') != std::string::npos ||
      cfg.filename.find('\\') != std::string::npos ||
      cfg.filename.find("..") != std::string::npos)
    return "LayoutIniFilenameNotPlain:filename=" + cfg.filename;
  const std::string suffix = ".ini";
  if (cfg.filename.size() <= suffix.size() ||
      cfg.filename.compare(cfg.filename.size() - suffix.size(),
                           suffix.size(), suffix) != 0)
    return "LayoutIniFilenameNotIni:filename=" + cfg.filename;
  return "";
}

// What EditorApp hands ImGui: the filename when enabled
// and valid, nullptr-equivalent (empty) when disabled.
// A bad config is a named refusal, never silently applied.
inline std::optional<std::string> ini_filename_for_imgui(
    const LayoutPersistConfig& cfg, std::string* error = nullptr) {
  const std::string bad = validate_persist_config(cfg);
  if (!bad.empty()) {
    if (error != nullptr) *error = bad;
    return std::nullopt;
  }
  if (!cfg.enabled) return std::string{};
  return cfg.filename;
}

inline std::string serialize_layout_ini(
    const shell::DockLayout& layout) {
  std::string out = "; shuttleforge editor layout (ini)\n";
  out += "[Layout]\n";
  out += "version=" + std::to_string(kLayoutIniVersion) + "\n";
  char buf[256];
  const shell::LayoutParams& p = layout.params;
  std::snprintf(buf, sizeof(buf),
                "menu_h=%.3f\ntoolbar_h=%.3f\nstatus_h=%.3f\n"
                "left_ratio=%.3f\nright_ratio=%.3f\n"
                "bottom_ratio=%.3f\nright_split=%.3f\n"
                "bottom_split=%.3f\n",
                static_cast<double>(p.menu_h),
                static_cast<double>(p.toolbar_h),
                static_cast<double>(p.status_h),
                static_cast<double>(p.left_ratio),
                static_cast<double>(p.right_ratio),
                static_cast<double>(p.bottom_ratio),
                static_cast<double>(p.right_split),
                static_cast<double>(p.bottom_split));
  out += buf;
  for (const shell::PanelDesc& d : layout.panels) {
    out += "[Panel.";
    out += shell::panel_name(d.id);
    out += "]\nzone=";
    out += shell::dock_zone_name(d.zone);
    out += d.visible ? "\nvisible=1\n" : "\nvisible=0\n";
    std::snprintf(buf, sizeof(buf), "min_w=%.1f\nmin_h=%.1f\n",
                  static_cast<double>(d.min_w),
                  static_cast<double>(d.min_h));
    out += buf;
  }
  return out;
}

namespace detail53 {
inline std::string trim(const std::string& s) {
  const std::size_t b = s.find_first_not_of(" \t\r");
  if (b == std::string::npos) return "";
  const std::size_t e = s.find_last_not_of(" \t\r");
  return s.substr(b, e - b + 1);
}
inline bool parse_float_strict(const std::string& s, float& out) {
  if (s.empty()) return false;
  char* end = nullptr;
  const double v = std::strtod(s.c_str(), &end);
  if (end == s.c_str() || *end != '\0' || !std::isfinite(v))
    return false;
  out = static_cast<float>(v);
  return true;
}
}  // namespace detail53

// Strict parse. Every panel of the default layout must be
// present exactly once; params must be in range (bar
// heights > 0, ratios/splits in (0,1)). Any deviation is
// a named refusal and no partial layout is returned, so
// the caller falls back to the seeded default explicitly.
inline std::optional<shell::DockLayout> parse_layout_ini(
    const std::string& text, std::string* error = nullptr) {
  auto fail = [&](const std::string& e)
      -> std::optional<shell::DockLayout> {
    if (error != nullptr) *error = e;
    return std::nullopt;
  };
  shell::DockLayout layout = shell::ue_default_layout();
  bool saw_layout_section = false;
  bool saw_version = false;
  std::set<std::string> seen_keys;   // section.key
  std::set<shell::PanelId> seen_panels;
  std::string section;
  std::size_t pos = 0;
  int line_no = 0;
  while (pos <= text.size()) {
    const std::size_t nl = text.find('\n', pos);
    const std::string raw =
        text.substr(pos, nl == std::string::npos
                             ? std::string::npos
                             : nl - pos);
    pos = nl == std::string::npos ? text.size() + 1 : nl + 1;
    ++line_no;
    const std::string line = detail53::trim(raw);
    if (line.empty() || line[0] == ';' || line[0] == '#')
      continue;
    auto corrupt = [&](const std::string& why) {
      return fail("LayoutIniCorruptLine:line=" +
                  std::to_string(line_no) + ":" + why + ":\"" +
                  line + "\"");
    };
    if (line.front() == '[') {
      if (line.back() != ']' || line.size() < 3)
        return corrupt("bad_section");
      section = line.substr(1, line.size() - 2);
      if (section == "Layout") {
        if (saw_layout_section)
          return corrupt("duplicate_section:Layout");
        saw_layout_section = true;
      } else if (section.rfind("Panel.", 0) == 0) {
        const std::string name = section.substr(6);
        const auto id = shell::panel_from_name(name);
        if (!id)
          return fail("LayoutIniUnknownPanel:line=" +
                      std::to_string(line_no) + ":panel=" + name);
        if (!seen_panels.insert(*id).second)
          return corrupt("duplicate_panel:" + name);
      } else {
        return fail("LayoutIniUnknownSection:line=" +
                    std::to_string(line_no) + ":section=" +
                    section);
      }
      continue;
    }
    const std::size_t eq = line.find('=');
    if (eq == std::string::npos || section.empty())
      return corrupt("expected_key_value_in_section");
    const std::string key = detail53::trim(line.substr(0, eq));
    const std::string value = detail53::trim(line.substr(eq + 1));
    if (key.empty() || value.empty())
      return corrupt("empty_key_or_value");
    if (!seen_keys.insert(section + "." + key).second)
      return corrupt("duplicate_key:" + section + "." + key);
    if (section == "Layout") {
      if (key == "version") {
        char* end = nullptr;
        const long v = std::strtol(value.c_str(), &end, 10);
        if (end == value.c_str() || *end != '\0')
          return corrupt("bad_version_value");
        if (v != kLayoutIniVersion)
          return fail("LayoutIniVersionMismatch:found=" +
                      std::to_string(v) + ":expected=" +
                      std::to_string(kLayoutIniVersion));
        saw_version = true;
        continue;
      }
      float* target = nullptr;
      bool ratio = false;
      shell::LayoutParams& p = layout.params;
      if (key == "menu_h") target = &p.menu_h;
      else if (key == "toolbar_h") target = &p.toolbar_h;
      else if (key == "status_h") target = &p.status_h;
      else if (key == "left_ratio") { target = &p.left_ratio; ratio = true; }
      else if (key == "right_ratio") { target = &p.right_ratio; ratio = true; }
      else if (key == "bottom_ratio") { target = &p.bottom_ratio; ratio = true; }
      else if (key == "right_split") { target = &p.right_split; ratio = true; }
      else if (key == "bottom_split") { target = &p.bottom_split; ratio = true; }
      else
        return fail("LayoutIniUnknownKey:line=" +
                    std::to_string(line_no) + ":key=Layout." + key);
      float v = 0.0f;
      if (!detail53::parse_float_strict(value, v))
        return corrupt("bad_number:" + key);
      if (ratio ? !(v > 0.0f && v < 1.0f) : !(v > 0.0f))
        return corrupt("value_out_of_range:" + key + "=" + value);
      *target = v;
      continue;
    }
    // Panel.<Name> section.
    const auto id = shell::panel_from_name(section.substr(6));
    shell::PanelDesc* desc = nullptr;
    for (shell::PanelDesc& d : layout.panels)
      if (d.id == *id) desc = &d;
    if (key == "zone") {
      std::optional<shell::DockZone> zone;
      for (int i = 0;
           i <= static_cast<int>(shell::DockZone::Floating); ++i)
        if (value == shell::dock_zone_name(
                         static_cast<shell::DockZone>(i)))
          zone = static_cast<shell::DockZone>(i);
      if (!zone)
        return fail("LayoutIniUnknownZone:line=" +
                    std::to_string(line_no) + ":zone=" + value);
      if (!layout.move_panel(*id, *zone) &&
          desc->zone != *zone)
        return corrupt("panel_zone_fixed:" + section);
      desc->zone = *zone;
    } else if (key == "visible") {
      if (value != "0" && value != "1")
        return corrupt("bad_visible:" + value);
      desc->visible = value == "1";
    } else if (key == "min_w" || key == "min_h") {
      float v = 0.0f;
      if (!detail53::parse_float_strict(value, v) || !(v > 0.0f))
        return corrupt("bad_min_size:" + key + "=" + value);
      if (key == "min_w") desc->min_w = v; else desc->min_h = v;
    } else {
      return fail("LayoutIniUnknownKey:line=" +
                  std::to_string(line_no) + ":key=" + section +
                  "." + key);
    }
  }
  if (!saw_layout_section)
    return fail("LayoutIniMissingSection:Layout");
  if (!saw_version)
    return fail("LayoutIniMissingVersion:expected=" +
                std::to_string(kLayoutIniVersion));
  for (const shell::PanelDesc& d : shell::ue_default_layout().panels)
    if (!seen_panels.count(d.id))
      return fail(std::string("LayoutIniMissingPanel:panel=") +
                  shell::panel_name(d.id));
  return layout;
}

}  // namespace wf::editor::layout53
