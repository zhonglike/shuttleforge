#pragma once

// Shuttleforge editor step 23 (seventy-third cut,
// 2026-12-26): full panel registry, data layer.
// One registry summarises every editor panel data
// layer landed in cuts 51-72 (editor steps 1-22);
// the one-hundred-eleventh cut registers the first
// panel landed after that range (the settings
// panel, editor_settings111.h) on top of this
// 65-panel historical registry, and the
// one-hundred-seventeenth cut registers the undo
// history panel (editor_undohistory117.h) on top
// of that, and the one-hundred-eighteenth cut
// registers the recent files / project browser
// panel (editor_recent118.h) on top of that, so
// the accepted introduced-cut range now runs to
// 118 while
// default_registry() below stays the 65 panels of
// cuts 51-72:
// stable id, title, category, the cut that landed
// it, its header file and search keywords. Listing
// is deterministically sorted (category, cut, id),
// category filtering and keyword search return the
// same order every time, and registering a panel
// whose id (or header) already exists is refused
// by name, transactionally.
//
// Caliber, in plain fields: window_open=false
// everywhere. This registry describes panels; it
// opens none of them. open_panel is refused by
// name and real-window panel rendering is
// NOT_VERIFIED. Header-only.

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

namespace wf::editor::registry73 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr int kFirstCut = 51;
// Last accepted introduced_cut. 72 through the
// one-hundred-tenth cut; 111 since the settings
// panel registered on top of the historical
// registry (editor_settings111.h); 117 since the
// undo history panel registered on top of the
// 66-panel app registry
// (editor_undohistory117.h); 118 since the recent
// files / project browser panel registered on top
// of the 67-panel app registry
// (editor_recent118.h). default_registry() below
// stays the historical 65 throughout.
inline constexpr int kLastCut = 118;
inline constexpr std::size_t kMaxPanels = 256;
inline constexpr std::size_t kMaxTitleLength = 96;
inline constexpr std::size_t kMaxKeywordsLength = 160;

enum class PanelCategory {
  Core,
  Scene,
  Viewport,
  Content,
  Rendering,
  Animation,
  World,
  Gameplay,
  Systems,
  Scripting,
  Ai,
  Interface,
  Platform,
  Tools
};

inline const char* panel_category_name(PanelCategory category) {
  switch (category) {
    case PanelCategory::Core: return "core";
    case PanelCategory::Scene: return "scene";
    case PanelCategory::Viewport: return "viewport";
    case PanelCategory::Content: return "content";
    case PanelCategory::Rendering: return "rendering";
    case PanelCategory::Animation: return "animation";
    case PanelCategory::World: return "world";
    case PanelCategory::Gameplay: return "gameplay";
    case PanelCategory::Systems: return "systems";
    case PanelCategory::Scripting: return "scripting";
    case PanelCategory::Ai: return "ai";
    case PanelCategory::Interface: return "interface";
    case PanelCategory::Platform: return "platform";
    case PanelCategory::Tools: return "tools";
  }
  return "unknown";
}

inline constexpr PanelCategory kAllCategories[] = {
    PanelCategory::Core,      PanelCategory::Scene,
    PanelCategory::Viewport,  PanelCategory::Content,
    PanelCategory::Rendering, PanelCategory::Animation,
    PanelCategory::World,     PanelCategory::Gameplay,
    PanelCategory::Systems,   PanelCategory::Scripting,
    PanelCategory::Ai,        PanelCategory::Interface,
    PanelCategory::Platform,  PanelCategory::Tools};

struct PanelEntry {
  std::string panel_id;
  std::string title;
  PanelCategory category = PanelCategory::Core;
  // The cut that landed this panel's data layer
  // (51-72 for the historical registry, 111 for
  // the settings panel, 117 for the undo history
  // panel, 118 for the recent files panel);
  // editor step = cut - 50
  // only inside the historical range.
  int introduced_cut = 0;
  std::string header_file;
  // Space-separated lowercase search keywords.
  std::string keywords;
  bool operator==(const PanelEntry& other) const {
    return panel_id == other.panel_id && title == other.title &&
           category == other.category &&
           introduced_cut == other.introduced_cut &&
           header_file == other.header_file &&
           keywords == other.keywords;
  }
};

struct PanelRegistry {
  std::vector<PanelEntry> panels;
  // Report only: no panel window is ever opened.
  bool window_open = false;
  bool operator==(const PanelRegistry& other) const {
    return panels == other.panels &&
           window_open == other.window_open;
  }
};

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
inline bool parse_int(const std::string& text, int* value) {
  if (text.empty() || text.size() > 10) return false;
  std::size_t i = 0;
  bool negative = false;
  if (text[0] == '-') {
    negative = true;
    i = 1;
    if (text.size() == 1) return false;
  }
  long long result = 0;
  for (; i < text.size(); ++i) {
    if (text[i] < '0' || text[i] > '9') return false;
    result = result * 10 + (text[i] - '0');
    if (result > 2000000000ll) return false;
  }
  *value = static_cast<int>(negative ? -result : result);
  return true;
}
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > 64) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return id.front() >= 'a' && id.front() <= 'z';
}
inline std::string lower(const std::string& text) {
  std::string out = text;
  for (char& c : out)
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
  return out;
}
}  // namespace detail

inline std::string validate_entry(const PanelEntry& entry) {
  if (!detail::valid_id(entry.panel_id))
    return "RegistryPanelIdInvalid:id=" + entry.panel_id;
  if (entry.title.empty() ||
      entry.title.size() > kMaxTitleLength)
    return "RegistryPanelTitleInvalid:id=" + entry.panel_id;
  if (entry.introduced_cut < kFirstCut ||
      entry.introduced_cut > kLastCut)
    return "RegistryPanelCutOutOfRange:id=" + entry.panel_id +
           ":cut=" + std::to_string(entry.introduced_cut) +
           ":range=" + std::to_string(kFirstCut) + "-" +
           std::to_string(kLastCut);
  const std::string& header = entry.header_file;
  const bool header_ok =
      header.size() > 9 &&
      header.compare(0, 7, "editor_") == 0 &&
      header.compare(header.size() - 2, 2, ".h") == 0 &&
      header.find('/') == std::string::npos &&
      header.find('\\') == std::string::npos;
  if (!header_ok)
    return "RegistryPanelHeaderInvalid:id=" + entry.panel_id +
           ":header=" + header;
  if (entry.keywords.empty() ||
      entry.keywords.size() > kMaxKeywordsLength ||
      entry.keywords != detail::lower(entry.keywords) ||
      entry.keywords.front() == ' ' ||
      entry.keywords.back() == ' ' ||
      entry.keywords.find("  ") != std::string::npos)
    return "RegistryPanelKeywordsInvalid:id=" + entry.panel_id;
  return "";
}

inline std::string validate_registry(
    const PanelRegistry& registry) {
  if (registry.window_open)
    return "RegistryWindowOpenRefused:window_open=true"
           ":real_window=NOT_VERIFIED";
  if (registry.panels.empty())
    return "RegistryEmptyRefused:panels=0";
  if (registry.panels.size() > kMaxPanels)
    return "RegistryTooManyPanels:panels=" +
           std::to_string(registry.panels.size()) +
           ":max=" + std::to_string(kMaxPanels);
  for (const PanelEntry& entry : registry.panels) {
    const std::string error = validate_entry(entry);
    if (!error.empty()) return error;
  }
  for (std::size_t i = 0; i < registry.panels.size(); ++i) {
    for (std::size_t j = i + 1; j < registry.panels.size();
         ++j) {
      if (registry.panels[i].panel_id ==
          registry.panels[j].panel_id)
        return "RegistryDuplicatePanelIdRefused:id=" +
               registry.panels[i].panel_id;
      if (registry.panels[i].header_file ==
          registry.panels[j].header_file)
        return "RegistryDuplicateHeaderRefused:header=" +
               registry.panels[i].header_file +
               ":ids=" + registry.panels[i].panel_id + "," +
               registry.panels[j].panel_id;
    }
  }
  return "";
}

// Deterministic listing order: category name, then
// the cut that landed the panel, then panel id.
inline bool entry_less(const PanelEntry& a, const PanelEntry& b) {
  const std::string ca = panel_category_name(a.category);
  const std::string cb = panel_category_name(b.category);
  if (ca != cb) return ca < cb;
  if (a.introduced_cut != b.introduced_cut)
    return a.introduced_cut < b.introduced_cut;
  return a.panel_id < b.panel_id;
}

inline std::vector<PanelEntry> sorted_panels(
    const PanelRegistry& registry) {
  std::vector<PanelEntry> out = registry.panels;
  std::sort(out.begin(), out.end(), entry_less);
  return out;
}

struct QueryResult {
  std::string error;
  std::vector<PanelEntry> panels;
  bool window_open = false;
  bool ok() const { return error.empty(); }
};

inline QueryResult filter_by_category(
    const PanelRegistry& registry, PanelCategory category) {
  QueryResult result;
  result.error = validate_registry(registry);
  if (!result.error.empty()) return result;
  for (const PanelEntry& entry : sorted_panels(registry))
    if (entry.category == category) result.panels.push_back(entry);
  return result;
}

inline QueryResult filter_by_cut(const PanelRegistry& registry,
                                 int cut) {
  QueryResult result;
  if (cut < kFirstCut || cut > kLastCut) {
    result.error = "RegistryCutOutOfRange:cut=" +
                   std::to_string(cut) + ":range=" +
                   std::to_string(kFirstCut) + "-" +
                   std::to_string(kLastCut);
    return result;
  }
  result.error = validate_registry(registry);
  if (!result.error.empty()) return result;
  for (const PanelEntry& entry : sorted_panels(registry))
    if (entry.introduced_cut == cut)
      result.panels.push_back(entry);
  return result;
}

// Case-insensitive substring search over id, title,
// header file and keywords. An empty query is
// refused by name rather than matching everything.
inline QueryResult search_panels(const PanelRegistry& registry,
                                 const std::string& query) {
  QueryResult result;
  if (query.empty()) {
    result.error = "RegistrySearchEmptyRefused:query=";
    return result;
  }
  result.error = validate_registry(registry);
  if (!result.error.empty()) return result;
  const std::string needle = detail::lower(query);
  for (const PanelEntry& entry : sorted_panels(registry)) {
    const std::string haystack =
        detail::lower(entry.panel_id + " " + entry.title + " " +
                      entry.header_file + " " + entry.keywords);
    if (haystack.find(needle) != std::string::npos)
      result.panels.push_back(entry);
  }
  return result;
}

inline const PanelEntry* find_panel(const PanelRegistry& registry,
                                    const std::string& panel_id) {
  for (const PanelEntry& entry : registry.panels)
    if (entry.panel_id == panel_id) return &entry;
  return nullptr;
}

// Transactional: on any refusal the registry is
// left untouched. Duplicate ids are refused by
// name, never silently overwritten.
inline std::string register_panel(PanelRegistry* registry,
                                  const PanelEntry& entry) {
  if (registry == nullptr)
    return "RegistryNullRefused:register_panel";
  PanelRegistry candidate = *registry;
  candidate.panels.push_back(entry);
  const std::string error = validate_registry(candidate);
  if (!error.empty()) return error;
  *registry = candidate;
  return "";
}

inline PanelRegistry default_registry() {
  PanelRegistry registry;
  const auto add = [&registry](const char* id, const char* title,
                               PanelCategory category, int cut,
                               const char* header,
                               const char* keywords) {
    PanelEntry entry;
    entry.panel_id = id;
    entry.title = title;
    entry.category = category;
    entry.introduced_cut = cut;
    entry.header_file = header;
    entry.keywords = keywords;
    registry.panels.push_back(entry);
  };
  using C = PanelCategory;
  add("shell", "Editor shell layout", C::Core, 51,
      "editor_shell.h", "layout docking outliner details ue");
  add("panels_data", "Panel data adapters", C::Core, 52,
      "editor_panels_data.h", "ecs binding adapters data");
  add("cjk_font", "CJK font gap plan", C::Interface, 53,
      "editor_cjk_font53.h", "font cjk glyph text chinese");
  add("details_extract", "Details field extractor", C::Scene, 53,
      "editor_details_extract53.h", "details inspector fields");
  add("layout_persist", "Layout persistence", C::Core, 53,
      "editor_layout_persist53.h", "ini layout dockspace save");
  add("viewport_scene", "Viewport scene wiring", C::Viewport, 53,
      "editor_viewport_scene53.h", "viewport render scene frame");
  add("actions", "Menu toolbar actions", C::Core, 54,
      "editor_actions54.h", "menu toolbar action registry");
  add("content_thumb", "Content thumbnails", C::Content, 54,
      "editor_content_thumb54.h",
      "content browser thumbnail placeholder");
  add("selection_details", "Selection details link", C::Scene,
      54, "editor_selection_details54.h",
      "selection outliner details linkage");
  add("viewport_panel", "Viewport panel texture", C::Viewport, 54,
      "editor_viewport_panel54.h", "viewport vulkan texture panel");
  add("content_import", "Content import queue", C::Content, 55,
      "editor_content_import55.h", "import content browser pack");
  add("details_writeback", "Details writeback undo", C::Scene, 55,
      "editor_details_writeback55.h", "details edit undo redo");
  add("outliner_drag", "Outliner drag reorder", C::Scene, 55,
      "editor_outliner_drag55.h", "outliner drag reorder tree");
  add("viewport_camera", "Viewport camera", C::Viewport, 55,
      "editor_viewport_camera55.h", "camera orbit pan zoom");
  add("material_graph", "Material graph", C::Rendering, 56,
      "editor_material_graph56.h", "material node graph shader");
  add("node_graph", "Blueprint node graph", C::Scripting, 56,
      "editor_node_graph56.h", "blueprint node graph pins");
  add("sequencer", "Sequencer timeline", C::Animation, 56,
      "editor_sequencer_panel56.h", "sequencer timeline tracks");
  add("anim_blueprint", "Animation blueprint", C::Animation, 57,
      "editor_anim_blueprint57.h",
      "animation state machine blend");
  add("particle", "Particle system", C::Rendering, 57,
      "editor_particle_panel57.h", "particle emitter niagara vfx");
  add("terrain_brush", "Terrain brush", C::World, 57,
      "editor_terrain_brush57.h", "terrain brush height paint");
  add("console_log", "Output log console", C::Tools, 58,
      "editor_console_log58.h", "console log output debug");
  add("multi_viewport", "Multi viewport layout", C::Viewport, 58,
      "editor_multi_viewport58.h",
      "viewport split orthographic quad");
  add("plugin", "Plugin manifests", C::Tools, 58,
      "editor_plugin58.h", "plugin extension manifest");
  add("lighting", "Lighting", C::Rendering, 59,
      "editor_lighting59.h", "light shadow directional spot");
  add("prefab", "Prefab", C::Content, 59, "editor_prefab59.h",
      "prefab template node tree");
  add("scene_doc", "Scene document", C::Scene, 59,
      "editor_scene_doc59.h", "level scene save load document");
  add("audio", "Audio mixer", C::Systems, 60,
      "editor_audio60.h", "audio mixer bus sound");
  add("input", "Input mapping", C::Systems, 60,
      "editor_input60.h", "input action axis deadzone");
  add("physics", "Physics colliders", C::Systems, 60,
      "editor_physics60.h", "physics collider trigger rigidbody");
  add("build", "Build packaging", C::Platform, 61,
      "editor_build61.h", "build package platform release");
  add("profiler", "Profiler", C::Tools, 61,
      "editor_profiler61.h", "profiler frame performance");
  add("vcs", "Version control", C::Tools, 61,
      "editor_vcs61.h", "vcs git source control");
  add("ai_assist", "AI assistant", C::Ai, 62,
      "editor_ai_assist62.h", "ai assistant offline scene edit");
  add("localization", "Localization", C::Interface, 62,
      "editor_localization62.h", "localization locale strings");
  add("ui_editor", "UI editor canvas", C::Interface, 62,
      "editor_ui62.h", "ui canvas widget hud");
  add("navmesh", "Navmesh bake", C::Ai, 63,
      "editor_navmesh63.h", "navmesh navigation bake agent");
  add("network", "Network session", C::Platform, 63,
      "editor_network63.h", "network session host client");
  add("save", "Save slots", C::Systems, 63, "editor_save63.h",
      "save slot schema checksum");
  add("quest", "Quest dialogue", C::Gameplay, 64,
      "editor_quest64.h", "quest dialogue objectives");
  add("vehicle", "Vehicle", C::Gameplay, 64,
      "editor_vehicle64.h", "vehicle wheeled boat aircraft");
  add("weather", "Weather environment", C::World, 64,
      "editor_weather64.h", "weather environment sky rain");
  add("building", "Building components", C::World, 65,
      "editor_building65.h", "building wall roof foundation");
  add("ecology", "Ecology vegetation", C::World, 65,
      "editor_ecology65.h", "ecology vegetation species scatter");
  add("replay", "Replay photo mode", C::Tools, 65,
      "editor_replay65.h", "replay photo timeline capture");
  add("character_skeleton", "Character skeleton", C::Animation,
      66, "editor_character66.h", "character skeleton bones");
  add("cloth", "Cloth rope", C::Systems, 66,
      "editor_cloth66.h", "cloth rope particles pinned");
  add("destruction", "Destruction fragments", C::Systems, 66,
      "editor_destruction66.h", "destruction fragments fracture");
  add("pcg", "PCG scatter", C::World, 67, "editor_pcg67.h",
      "pcg procedural scatter rules");
  add("script_vm", "Script VM", C::Scripting, 67,
      "editor_scriptvm67.h", "script vm aicl language");
  add("streaming", "World streaming", C::World, 67,
      "editor_streaming67.h", "streaming chunks world partition");
  add("postfx", "Post processing", C::Rendering, 68,
      "editor_postfx68.h", "postfx bloom tonemap exposure");
  add("terrain", "Terrain erosion", C::World, 68,
      "editor_terrain68.h", "terrain erosion heightmap");
  add("water", "Water bodies", C::World, 68,
      "editor_water68.h", "water river lake surface");
  add("accessibility", "Accessibility", C::Interface, 69,
      "editor_accessibility69.h",
      "accessibility colour vision contrast");
  add("achievement", "Achievements profile", C::Gameplay, 69,
      "editor_achievement69.h", "achievement profile unlock");
  add("text_font", "Font text", C::Interface, 69,
      "editor_text69.h", "font text fallback family");
  add("cloud_save", "Cloud save", C::Platform, 70,
      "editor_cloudsave70.h", "cloud save sync quota");
  add("mobile", "Mobile touch layout", C::Platform, 70,
      "editor_mobile70.h", "mobile touch joystick safe area");
  add("xr", "XR comfort display", C::Platform, 70,
      "editor_xr70.h", "xr headset comfort foveated");
  add("hot_reload", "Hot update packages", C::Platform, 71,
      "editor_hotreload71.h", "hot update delta rollback");
  add("mod", "Mod manifests", C::Content, 71,
      "editor_mod71.h", "mod manifest dependencies load order");
  add("telemetry", "Telemetry crash", C::Tools, 71,
      "editor_telemetry71.h", "telemetry crash consent sampling");
  add("adnl", "ADNL character", C::Ai, 72, "editor_adnl72.h",
      "adnl perception action memory private");
  add("behaviour_tree", "Behaviour tree", C::Ai, 72,
      "editor_behaviortree72.h",
      "behaviour tree blackboard selector");
  add("character_asset", "Character assets VRM", C::Content, 72,
      "editor_character72.h", "character asset vrm licence");
  return registry;
}

struct RegistryReport {
  std::string error;
  std::size_t panel_count = 0;
  std::size_t category_count = 0;
  int first_cut = 0;
  int last_cut = 0;
  bool window_open = false;
  bool ok() const { return error.empty(); }
};

inline RegistryReport report_registry(
    const PanelRegistry& registry) {
  RegistryReport report;
  report.error = validate_registry(registry);
  if (!report.error.empty()) return report;
  report.panel_count = registry.panels.size();
  report.first_cut = kLastCut;
  report.last_cut = kFirstCut;
  for (PanelCategory category : kAllCategories)
    if (!filter_by_category(registry, category).panels.empty())
      ++report.category_count;
  for (const PanelEntry& entry : registry.panels) {
    if (entry.introduced_cut < report.first_cut)
      report.first_cut = entry.introduced_cut;
    if (entry.introduced_cut > report.last_cut)
      report.last_cut = entry.introduced_cut;
  }
  return report;
}

// Opening a real panel window is outside the data
// layer and is refused by name.
inline std::string open_panel(const PanelRegistry& registry,
                              const std::string& panel_id) {
  const PanelEntry* entry = find_panel(registry, panel_id);
  return "RegistryOpenPanelRefused:id=" + panel_id +
         ":known=" + (entry != nullptr ? "true" : "false") +
         ":window_open=false"
         ":real_window=NOT_VERIFIED";
}

inline std::string describe_registry(
    const PanelRegistry& registry) {
  const RegistryReport report = report_registry(registry);
  return "PanelRegistry panels=" +
         std::to_string(report.panel_count) +
         " categories=" + std::to_string(report.category_count) +
         " cuts=" + std::to_string(report.first_cut) + "-" +
         std::to_string(report.last_cut) +
         " window_open=false"
         " real_window=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, entries in sorted order, fields in
// fixed order. Same registry always serializes to
// the same bytes; deserialize is strict about
// structure and transactional on the target.

namespace detail {
inline bool category_from(const std::string& name,
                          PanelCategory* out) {
  for (PanelCategory category : kAllCategories)
    if (name == panel_category_name(category)) {
      *out = category;
      return true;
    }
  return false;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool window_open = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_registry(
    const PanelRegistry& registry) {
  SerializeResult result;
  result.error = validate_registry(registry);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "registry73-panels v1\n";
  out += "window_open=false\n";
  out += "count=" + std::to_string(registry.panels.size()) +
         "\n";
  for (const PanelEntry& entry : sorted_panels(registry)) {
    out += "panel id=" + detail::escape(entry.panel_id) +
           " title=" + detail::escape(entry.title) +
           " category=" + panel_category_name(entry.category) +
           " cut=" + std::to_string(entry.introduced_cut) +
           " header=" + detail::escape(entry.header_file) +
           " keywords=" + detail::escape(entry.keywords) + "\n";
  }
  return result;
}

// Strict, transactional parse: on any refusal the
// target registry is left untouched.
inline std::string deserialize_registry(
    const std::string& text, PanelRegistry* registry) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("RegistryDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  if (registry == nullptr) return fail("null_target");
  if (lines.size() < 3 || lines[0] != "registry73-panels v1")
    return fail("header");
  cursor = 1;
  if (lines[1] != "window_open=false")
    return fail("window_open");
  cursor = 2;
  std::string count_text;
  if (!detail::field_value(detail::split_fields(lines[2]), 0,
                           "count", &count_text))
    return fail("count");
  int count = 0;
  if (!detail::parse_int(count_text, &count) || count < 1 ||
      count > static_cast<int>(kMaxPanels))
    return fail("count_range");
  if (lines.size() != 3 + static_cast<std::size_t>(count))
    return fail(lines.size() > 3 + static_cast<std::size_t>(count)
                    ? "trailing_lines"
                    : "truncated");
  PanelRegistry candidate;
  for (int i = 0; i < count; ++i) {
    cursor = 3 + static_cast<std::size_t>(i);
    const std::vector<std::string> fields =
        detail::split_fields(lines[cursor]);
    if (fields.size() != 7 || fields[0] != "panel")
      return fail("panel_fields");
    std::string raw[6];
    const char* keys[6] = {"id",   "title",  "category",
                           "cut",  "header", "keywords"};
    for (int k = 0; k < 6; ++k)
      if (!detail::field_value(fields, k + 1, keys[k], &raw[k]))
        return fail(keys[k]);
    PanelEntry entry;
    if (!detail::unescape(raw[0], &entry.panel_id) ||
        !detail::unescape(raw[1], &entry.title) ||
        !detail::category_from(raw[2], &entry.category) ||
        !detail::parse_int(raw[3], &entry.introduced_cut) ||
        !detail::unescape(raw[4], &entry.header_file) ||
        !detail::unescape(raw[5], &entry.keywords))
      return fail("panel_values");
    candidate.panels.push_back(entry);
  }
  const std::string error = validate_registry(candidate);
  if (!error.empty()) return fail("validation") + ":" + error;
  *registry = candidate;
  return "";
}

}  // namespace wf::editor::registry73
