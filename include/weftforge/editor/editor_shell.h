#pragma once

// Shuttleforge editor GUI shell: UE-style layout data model
// (fifty-first cut, 2026-12-26; docking wired fifty-second cut).
// Header-only, no ImGui/GPU dependency: EditorApp
// (src/editor/editor_app.cpp, Dear ImGui 1.91.9b-docking vendored
// in third_party/imgui, DockSpace present) builds its initial
// dock layout from this zone model and panels dock/drag for
// real; this layer stays the testable layout + panel-model
// contract. Real-window GUI remains NOT_VERIFIED on the
// headless VM (no DISPLAY); headless llvmpipe screenshot proves
// panel layout only, software rendering labelled as such.
// Owner target: editor UX benchmarked against Unreal Editor,
// long-term functional completeness goal beyond UE4/UE5/Unity 6.
// That is a goal, NOT a claim of current parity (see
// docs/design/EDITOR_GUI_SPEC.md gap list).

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace wf::editor::shell {

// ---- vendored UI toolkit facts (checked in-tree) ----------------
inline constexpr const char* kImGuiVendoredVersion = "1.91.9b-docking";
inline constexpr bool kImGuiVendored = true;
inline constexpr bool kImGuiDockingBranch = true;  // DockSpace present
inline constexpr bool kImGuiTables = true;          // imgui_tables.cpp
inline constexpr bool kImGuiWidgets = true;         // imgui_widgets.cpp

struct Rect {
  float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
  float right() const { return x + w; }
  float bottom() const { return y + h; }
  float area() const { return w > 0.0f && h > 0.0f ? w * h : 0.0f; }
  bool contains(float px, float py) const {
    return px >= x && px < right() && py >= y && py < bottom();
  }
  bool overlaps(const Rect& o) const {
    constexpr float kEps = 0.01f;  // shared edges / float rounding
    return x < o.right() - kEps && o.x < right() - kEps &&
           y < o.bottom() - kEps && o.y < bottom() - kEps;
  }
};

enum class PanelId {
  MenuBar, Toolbar, Viewport, Outliner, Details,
  ContentBrowser, AiclPanel, History, Minimap, Physics, StatusBar
};
inline const char* panel_name(PanelId p) {
  switch (p) {
    case PanelId::MenuBar: return "MenuBar";
    case PanelId::Toolbar: return "Toolbar";
    case PanelId::Viewport: return "Viewport";
    case PanelId::Outliner: return "Outliner";        // UE name
    case PanelId::Details: return "Details";          // UE name
    case PanelId::ContentBrowser: return "ContentBrowser";
    case PanelId::AiclPanel: return "AiclPanel";
    case PanelId::History: return "History";
    case PanelId::Minimap: return "Minimap";
    case PanelId::Physics: return "Physics";
    case PanelId::StatusBar: return "StatusBar";
  }
  return "?";
}
inline std::optional<PanelId> panel_from_name(const std::string& s) {
  for (int i = 0; i <= static_cast<int>(PanelId::StatusBar); ++i) {
    const auto p = static_cast<PanelId>(i);
    if (s == panel_name(p)) return p;
  }
  return std::nullopt;
}

enum class DockZone { Top, Left, Right, Bottom, Center, Floating };
inline const char* dock_zone_name(DockZone z) {
  switch (z) {
    case DockZone::Top: return "Top";
    case DockZone::Left: return "Left";
    case DockZone::Right: return "Right";
    case DockZone::Bottom: return "Bottom";
    case DockZone::Center: return "Center";
    case DockZone::Floating: return "Floating";
  }
  return "?";
}

struct PanelDesc {
  PanelId id = PanelId::Viewport;
  DockZone zone = DockZone::Center;
  bool visible = true;
  float min_w = 120.0f;
  float min_h = 80.0f;
};

// Ratios are fractions of the window; heights in px at dpi=1.
struct LayoutParams {
  float menu_h = 24.0f;
  float toolbar_h = 36.0f;
  float status_h = 24.0f;
  float left_ratio = 0.20f;    // Outliner (current) / unused (UE)
  float right_ratio = 0.24f;   // Details (+Outliner stacked, UE)
  float bottom_ratio = 0.26f;  // Content Browser (+AICL tab)
  float right_split = 0.45f;   // UE: Outliner share of right column
  float bottom_split = 0.72f;  // Content share of bottom row
};

struct DockLayout {
  std::vector<PanelDesc> panels;
  LayoutParams params;
  const PanelDesc* find(PanelId id) const {
    for (const auto& p : panels)
      if (p.id == id) return &p;
    return nullptr;
  }
  bool set_visible(PanelId id, bool v) {
    for (auto& p : panels)
      if (p.id == id) { p.visible = v; return true; }
    return false;
  }
  bool move_panel(PanelId id, DockZone z) {
    if (id == PanelId::MenuBar || id == PanelId::StatusBar) return false;
    for (auto& p : panels)
      if (p.id == id) { p.zone = z; return true; }
    return false;
  }
};

// UE5 default-ish: viewport centre, Outliner+Details right column,
// Content Browser bottom, AICL panel bottom-right tab area.
inline DockLayout ue_default_layout() {
  DockLayout l;
  l.panels = {
      {PanelId::MenuBar, DockZone::Top, true, 200, 24},
      {PanelId::Toolbar, DockZone::Top, true, 200, 32},
      {PanelId::Viewport, DockZone::Center, true, 320, 240},
      {PanelId::Outliner, DockZone::Right, true, 220, 160},
      {PanelId::Details, DockZone::Right, true, 240, 200},
      {PanelId::ContentBrowser, DockZone::Bottom, true, 320, 140},
      {PanelId::AiclPanel, DockZone::Bottom, true, 260, 140},
      {PanelId::History, DockZone::Floating, false, 220, 140},
      {PanelId::Minimap, DockZone::Floating, false, 200, 200},
      {PanelId::Physics, DockZone::Floating, false, 260, 200},
      {PanelId::StatusBar, DockZone::Bottom, true, 200, 24},
  };
  return l;
}
// What EditorApp docks initially (fifty-second cut): Hierarchy
// left, Inspector right, Asset Browser + AICL panel bottom row,
// Viewport centre. Names map 1:1 to EditorApp window titles.
inline DockLayout shuttleforge_current_layout() {
  DockLayout l = ue_default_layout();
  l.move_panel(PanelId::Outliner, DockZone::Left);
  l.set_visible(PanelId::Toolbar, false);
  return l;
}

struct LayoutResult {
  std::map<PanelId, Rect> rects;  // visible, non-floating panels
  std::vector<std::string> errors;
  bool ok() const { return errors.empty(); }
};

// Deterministic zone solver: Top/Bottom bars full width, then
// Left/Right columns, Center takes the remainder. Panels sharing
// a column/row split it by params (right_split/bottom_split),
// extra panels divide the remainder equally. Floating panels are
// not placed (window manager owns them; NOT_VERIFIED headless).
inline LayoutResult solve_layout(const DockLayout& l, float win_w,
                                 float win_h, float dpi = 1.0f) {
  LayoutResult r;
  if (!(win_w >= 640.0f) || !(win_h >= 480.0f) || !(dpi > 0.0f)) {
    r.errors.push_back("window_too_small_or_bad_dpi");
    return r;
  }
  const LayoutParams& p = l.params;
  auto vis = [&](PanelId id) {
    const PanelDesc* d = l.find(id);
    return d != nullptr && d->visible;
  };
  float top = 0.0f;
  if (vis(PanelId::MenuBar)) {
    r.rects[PanelId::MenuBar] = {0, top, win_w, p.menu_h * dpi};
    top += p.menu_h * dpi;
  }
  if (vis(PanelId::Toolbar)) {
    r.rects[PanelId::Toolbar] = {0, top, win_w, p.toolbar_h * dpi};
    top += p.toolbar_h * dpi;
  }
  float bottom = win_h;
  if (vis(PanelId::StatusBar)) {
    bottom -= p.status_h * dpi;
    r.rects[PanelId::StatusBar] = {0, bottom, win_w, p.status_h * dpi};
  }
  const float mid_h = bottom - top;
  float left_w = 0.0f, right_w = 0.0f;
  std::vector<PanelId> left, right, bottom_row;
  for (const auto& d : l.panels) {
    if (!d.visible || d.id == PanelId::MenuBar ||
        d.id == PanelId::Toolbar || d.id == PanelId::StatusBar ||
        d.id == PanelId::Viewport)
      continue;
    if (d.zone == DockZone::Left) left.push_back(d.id);
    else if (d.zone == DockZone::Right) right.push_back(d.id);
    else if (d.zone == DockZone::Bottom) bottom_row.push_back(d.id);
  }
  if (!left.empty()) left_w = win_w * p.left_ratio;
  if (!right.empty()) right_w = win_w * p.right_ratio;
  float bottom_h = bottom_row.empty() ? 0.0f : mid_h * p.bottom_ratio;
  const float col_h = mid_h - bottom_h;
  auto place_column = [&](const std::vector<PanelId>& ids, float x,
                          float w) {
    if (ids.empty()) return;
    float y = top;
    for (std::size_t i = 0; i < ids.size(); ++i) {
      float h;
      if (ids.size() == 2 && ids[0] == PanelId::Outliner)
        h = (i == 0 ? col_h * p.right_split
                    : col_h * (1.0f - p.right_split));
      else
        h = col_h / static_cast<float>(ids.size());
      r.rects[ids[i]] = {x, y, w, h};
      y += h;
    }
  };
  place_column(left, 0.0f, left_w);
  place_column(right, win_w - right_w, right_w);
  if (!bottom_row.empty()) {
    float x = 0.0f;
    for (std::size_t i = 0; i < bottom_row.size(); ++i) {
      float w;
      if (bottom_row.size() == 2 && bottom_row[0] == PanelId::ContentBrowser)
        w = (i == 0 ? win_w * p.bottom_split
                    : win_w * (1.0f - p.bottom_split));
      else
        w = win_w / static_cast<float>(bottom_row.size());
      r.rects[bottom_row[i]] = {x, top + col_h, w, bottom_h};
      x += w;
    }
  }
  if (vis(PanelId::Viewport)) {
    r.rects[PanelId::Viewport] = {left_w, top, win_w - left_w - right_w,
                                  col_h};
  }
  for (const auto& [id, rect] : r.rects) {
    const PanelDesc* d = l.find(id);
    if (d != nullptr && (rect.w < d->min_w * dpi - 0.5f ||
                         rect.h < d->min_h * dpi - 0.5f))
      r.errors.push_back(std::string("below_min_size:") + panel_name(id));
  }
  // No two placed panels may overlap (shared edges are fine).
  for (auto a = r.rects.begin(); a != r.rects.end(); ++a)
    for (auto b = std::next(a); b != r.rects.end(); ++b)
      if (a->second.overlaps(b->second))
        r.errors.push_back(std::string("overlap:") + panel_name(a->first) +
                           "/" + panel_name(b->first));
  return r;
}

// Text round-trip: one "Panel Zone visible" line per panel plus a
// params line. Strict: unknown names/zones are named errors.
inline std::string serialize_layout(const DockLayout& l) {
  std::string out = "wf-editor-layout v1\n";
  char buf[256];
  std::snprintf(buf, sizeof(buf),
                "params %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f\n",
                static_cast<double>(l.params.menu_h),
                static_cast<double>(l.params.toolbar_h),
                static_cast<double>(l.params.status_h),
                static_cast<double>(l.params.left_ratio),
                static_cast<double>(l.params.right_ratio),
                static_cast<double>(l.params.bottom_ratio),
                static_cast<double>(l.params.right_split),
                static_cast<double>(l.params.bottom_split));
  out += buf;
  for (const auto& d : l.panels) {
    out += panel_name(d.id);
    out += ' ';
    out += dock_zone_name(d.zone);
    out += d.visible ? " 1\n" : " 0\n";
  }
  return out;
}
inline std::optional<DockLayout> deserialize_layout(
    const std::string& text, std::string* error = nullptr) {
  auto fail = [&](const std::string& e) -> std::optional<DockLayout> {
    if (error != nullptr) *error = e;
    return std::nullopt;
  };
  DockLayout l = ue_default_layout();
  std::set<PanelId> seen;
  std::size_t pos = 0;
  bool header = false;
  while (pos < text.size()) {
    const std::size_t nl = text.find('\n', pos);
    const std::string line =
        text.substr(pos, nl == std::string::npos ? std::string::npos
                                                 : nl - pos);
    pos = nl == std::string::npos ? text.size() : nl + 1;
    if (line.empty()) continue;
    if (!header) {
      if (line != "wf-editor-layout v1") return fail("bad_header");
      header = true;
      continue;
    }
    if (line.rfind("params ", 0) == 0) {
      float v[8];
      if (std::sscanf(line.c_str(), "params %f %f %f %f %f %f %f %f",
                      &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6],
                      &v[7]) != 8)
        return fail("bad_params");
      for (float x : v)
        if (!std::isfinite(x) || x <= 0.0f) return fail("bad_params_value");
      l.params = {v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]};
      continue;
    }
    char name[64], zone[64];
    int vis = -1;
    if (std::sscanf(line.c_str(), "%63s %63s %d", name, zone, &vis) != 3)
      return fail("bad_line:" + line);
    const auto id = panel_from_name(name);
    if (!id) return fail(std::string("unknown_panel:") + name);
    std::optional<DockZone> z;
    for (int i = 0; i <= static_cast<int>(DockZone::Floating); ++i)
      if (zone == std::string(dock_zone_name(static_cast<DockZone>(i))))
        z = static_cast<DockZone>(i);
    if (!z) return fail(std::string("unknown_zone:") + zone);
    if (vis != 0 && vis != 1) return fail("bad_visible");
    if (!seen.insert(*id).second)
      return fail(std::string("duplicate_panel:") + name);
    l.move_panel(*id, *z);
    l.set_visible(*id, vis == 1);
  }
  if (!header) return fail("missing_header");
  return l;
}

// ---- Outliner (UE) / Hierarchy (current) model ------------------
struct OutlinerNode {
  std::uint64_t id = 0;
  std::uint64_t parent = 0;  // 0 = root
  std::string name;
  std::string kind;  // e.g. StaticMesh, Light, Camera, Folder
  bool hidden = false;
  bool locked = false;
};
struct OutlinerRow {
  std::uint64_t id = 0;
  int depth = 0;
  bool has_children = false;
  bool expanded = false;
  bool selected = false;
};
inline std::string lower_ascii(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(
      static_cast<unsigned char>(c)));
  return s;
}
// DFS rows honouring expansion; a text filter keeps matches plus
// their ancestors (UE Outliner search behaviour) and force-expands.
inline std::vector<OutlinerRow> build_outliner_rows(
    const std::vector<OutlinerNode>& nodes,
    const std::set<std::uint64_t>& expanded,
    const std::set<std::uint64_t>& selection,
    const std::string& filter = "") {
  std::map<std::uint64_t, const OutlinerNode*> by_id;
  std::map<std::uint64_t, std::vector<const OutlinerNode*>> kids;
  for (const auto& n : nodes) by_id[n.id] = &n;
  for (const auto& n : nodes)
    kids[by_id.count(n.parent) ? n.parent : 0].push_back(&n);
  const std::string f = lower_ascii(filter);
  std::set<std::uint64_t> keep;
  if (!f.empty()) {
    for (const auto& n : nodes) {
      if (lower_ascii(n.name).find(f) == std::string::npos &&
          lower_ascii(n.kind).find(f) == std::string::npos)
        continue;
      std::uint64_t cur = n.id;
      while (cur != 0 && by_id.count(cur)) {
        keep.insert(cur);
        cur = by_id[cur]->parent;
      }
    }
  }
  std::vector<OutlinerRow> rows;
  std::function<void(std::uint64_t, int)> walk =
      [&](std::uint64_t parent, int depth) {
        auto it = kids.find(parent);
        if (it == kids.end()) return;
        for (const OutlinerNode* n : it->second) {
          if (!f.empty() && !keep.count(n->id)) continue;
          const bool has = kids.count(n->id) && !kids[n->id].empty();
          const bool exp = !f.empty() || expanded.count(n->id) > 0;
          rows.push_back({n->id, depth, has, exp,
                          selection.count(n->id) > 0});
          if (has && exp) walk(n->id, depth + 1);
        }
      };
  walk(0, 0);
  return rows;
}

// ---- Details (UE) / Inspector (current) model -------------------
enum class PropertyType { Bool, Float, Int, String, Vec3, Color, AssetRef };
struct PropertyRow {
  std::string category;
  std::string name;
  PropertyType type = PropertyType::String;
  std::string value;  // display/edit text; Vec3/Color "x,y,z[,w]"
  bool editable = true;
};
struct ObjectSnapshot {
  std::string name;
  std::string kind;
  float position[3] = {0, 0, 0};
  float rotation_deg[3] = {0, 0, 0};
  float scale[3] = {1, 1, 1};
  bool hidden = false;
  bool locked = false;
  bool has_mesh = false;
  std::string mesh_asset;
  bool has_material = false;
  float base_color[4] = {1, 1, 1, 1};
  float metallic = 0.0f;
  float roughness = 1.0f;
};
inline std::string fmt_vec(const float* v, int n) {
  std::string s;
  char buf[64];
  for (int i = 0; i < n; ++i) {
    std::snprintf(buf, sizeof(buf), "%s%.4g", i ? "," : "",
                  static_cast<double>(v[i]));
    s += buf;
  }
  return s;
}
inline std::vector<PropertyRow> build_details_rows(
    const ObjectSnapshot& o) {
  std::vector<PropertyRow> rows = {
      {"Actor", "Name", PropertyType::String, o.name, true},
      {"Actor", "Kind", PropertyType::String, o.kind, false},
      {"Actor", "Hidden", PropertyType::Bool, o.hidden ? "true" : "false",
       true},
      {"Actor", "Locked", PropertyType::Bool, o.locked ? "true" : "false",
       true},
      {"Transform", "Location", PropertyType::Vec3, fmt_vec(o.position, 3),
       true},
      {"Transform", "Rotation", PropertyType::Vec3,
       fmt_vec(o.rotation_deg, 3), true},
      {"Transform", "Scale", PropertyType::Vec3, fmt_vec(o.scale, 3), true},
  };
  if (o.has_mesh)
    rows.push_back({"Rendering", "Mesh", PropertyType::AssetRef,
                    o.mesh_asset, true});
  if (o.has_material) {
    rows.push_back({"Material", "BaseColor", PropertyType::Color,
                    fmt_vec(o.base_color, 4), true});
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.4g",
                  static_cast<double>(o.metallic));
    rows.push_back({"Material", "Metallic", PropertyType::Float, buf, true});
    std::snprintf(buf, sizeof(buf), "%.4g",
                  static_cast<double>(o.roughness));
    rows.push_back(
        {"Material", "Roughness", PropertyType::Float, buf, true});
  }
  return rows;
}
// Validates an edited value for its type; returns error or "".
inline std::string validate_property_edit(const PropertyRow& row,
                                          const std::string& v) {
  if (!row.editable) return "read_only";
  if (v.empty() && row.type != PropertyType::String) return "empty";
  auto parse_floats = [&](int want) {
    int count = 0;
    std::size_t pos = 0;
    while (pos <= v.size()) {
      const std::size_t comma = v.find(',', pos);
      const std::string part = v.substr(
          pos, comma == std::string::npos ? std::string::npos : comma - pos);
      char* end = nullptr;
      const double d = std::strtod(part.c_str(), &end);
      if (end == part.c_str() || *end != '\0' || !std::isfinite(d))
        return false;
      ++count;
      if (comma == std::string::npos) break;
      pos = comma + 1;
    }
    return count == want;
  };
  switch (row.type) {
    case PropertyType::Bool:
      return (v == "true" || v == "false") ? "" : "not_bool";
    case PropertyType::Float: return parse_floats(1) ? "" : "not_float";
    case PropertyType::Int: {
      char* end = nullptr;
      std::strtoll(v.c_str(), &end, 10);
      return (end != v.c_str() && *end == '\0') ? "" : "not_int";
    }
    case PropertyType::Vec3: return parse_floats(3) ? "" : "not_vec3";
    case PropertyType::Color: return parse_floats(4) ? "" : "not_color";
    case PropertyType::String:
    case PropertyType::AssetRef: return "";
  }
  return "unknown_type";
}

// ---- Content Browser model --------------------------------------
enum class AssetKind2 { Mesh, Material, Texture, Script, Scene, Audio,
                        Other };
inline const char* asset_kind_name(AssetKind2 k) {
  switch (k) {
    case AssetKind2::Mesh: return "Mesh";
    case AssetKind2::Material: return "Material";
    case AssetKind2::Texture: return "Texture";
    case AssetKind2::Script: return "Script";
    case AssetKind2::Scene: return "Scene";
    case AssetKind2::Audio: return "Audio";
    case AssetKind2::Other: return "Other";
  }
  return "?";
}
inline AssetKind2 classify_asset(const std::string& path) {
  const std::string p = lower_ascii(path);
  auto ends = [&](const char* suf) {
    const std::string s = suf;
    return p.size() >= s.size() &&
           p.compare(p.size() - s.size(), s.size(), s) == 0;
  };
  if (ends(".gltf") || ends(".glb") || ends(".obj") || ends(".fbx"))
    return AssetKind2::Mesh;
  if (ends(".png") || ends(".jpg") || ends(".jpeg") || ends(".tga") ||
      ends(".exr") || ends(".hdr"))
    return AssetKind2::Texture;
  if (ends(".aicl") || ends(".aijs")) return AssetKind2::Script;
  if (ends(".wfscene") || ends(".json")) return AssetKind2::Scene;
  if (ends(".wav") || ends(".ogg") || ends(".mp3")) return AssetKind2::Audio;
  if (ends(".wfmat") || ends(".material")) return AssetKind2::Material;
  return AssetKind2::Other;
}
struct ContentEntry {
  std::string path;  // project-relative, forward slashes
  AssetKind2 kind = AssetKind2::Other;
  std::uint64_t size_bytes = 0;
  bool registered = false;
};
inline std::string parent_folder(const std::string& path) {
  const std::size_t slash = path.rfind('/');
  return slash == std::string::npos ? "" : path.substr(0, slash);
}
inline std::vector<std::string> content_folders(
    const std::vector<ContentEntry>& entries) {
  std::set<std::string> folders{""};
  for (const auto& e : entries) {
    std::string f = parent_folder(e.path);
    while (!f.empty()) {
      folders.insert(f);
      f = parent_folder(f);
    }
  }
  return {folders.begin(), folders.end()};
}
// UE Content Browser: current folder (non-recursive unless search
// text present), kind filter, name sort.
inline std::vector<ContentEntry> browse_content(
    const std::vector<ContentEntry>& entries, const std::string& folder,
    const std::string& search = "",
    std::optional<AssetKind2> kind = std::nullopt) {
  std::vector<ContentEntry> out;
  const std::string s = lower_ascii(search);
  for (const auto& e : entries) {
    if (kind && e.kind != *kind) continue;
    if (!s.empty()) {
      if (lower_ascii(e.path).find(s) == std::string::npos) continue;
    } else if (parent_folder(e.path) != folder) {
      continue;
    }
    out.push_back(e);
  }
  std::sort(out.begin(), out.end(),
            [](const ContentEntry& a, const ContentEntry& b) {
              return a.path < b.path;
            });
  return out;
}
inline std::vector<std::string> breadcrumb(const std::string& folder) {
  std::vector<std::string> parts{""};
  std::size_t pos = 0;
  while (pos < folder.size()) {
    const std::size_t slash = folder.find('/', pos);
    parts.push_back(folder.substr(
        0, slash == std::string::npos ? std::string::npos : slash));
    if (slash == std::string::npos) break;
    pos = slash + 1;
  }
  return parts;
}

// ---- Viewport placeholder state ---------------------------------
enum class PlayMode { Edit, PlayInEditor, Paused, Simulate };
inline const char* play_mode_name(PlayMode m) {
  switch (m) {
    case PlayMode::Edit: return "Edit";
    case PlayMode::PlayInEditor: return "PlayInEditor";
    case PlayMode::Paused: return "Paused";
    case PlayMode::Simulate: return "Simulate";
  }
  return "?";
}
inline bool play_transition_legal(PlayMode from, PlayMode to) {
  if (from == to) return true;
  switch (from) {
    case PlayMode::Edit:
      return to == PlayMode::PlayInEditor || to == PlayMode::Simulate;
    case PlayMode::PlayInEditor:
      return to == PlayMode::Paused || to == PlayMode::Edit;
    case PlayMode::Paused:
      return to == PlayMode::PlayInEditor || to == PlayMode::Edit;
    case PlayMode::Simulate: return to == PlayMode::Edit;
  }
  return false;
}
enum class GizmoMode2 { Translate, Rotate, Scale };
struct ViewportState {
  PlayMode play = PlayMode::Edit;
  GizmoMode2 gizmo = GizmoMode2::Translate;
  bool gizmo_local_space = false;
  float camera_speed = 4.0f;
  bool show_grid = true;
  bool show_collision = false;
  bool show_wireframe = false;
  bool set_play(PlayMode to) {
    if (!play_transition_legal(play, to)) return false;
    play = to;
    return true;
  }
  bool set_camera_speed(float v) {
    if (!std::isfinite(v) || v < 0.1f || v > 100.0f) return false;
    camera_speed = v;
    return true;
  }
};

// ---- AICL panel model (A3 online NOT authorized) ----------------
enum class AiclScriptStatus { Unloaded, Loaded, Running, Error };
inline const char* aicl_status_name(AiclScriptStatus s) {
  switch (s) {
    case AiclScriptStatus::Unloaded: return "Unloaded";
    case AiclScriptStatus::Loaded: return "Loaded";
    case AiclScriptStatus::Running: return "Running";
    case AiclScriptStatus::Error: return "Error";
  }
  return "?";
}
struct AiclScriptEntry {
  std::string path;  // .aicl/.aijs, identical format (AICL spec)
  AiclScriptStatus status = AiclScriptStatus::Unloaded;
  std::string last_error;
};
struct AiclPanelModel {
  std::vector<AiclScriptEntry> scripts;
  std::vector<std::string> log;  // ring, capped
  std::size_t log_cap = 200;
  static constexpr bool kA3OnlineAuthorized = false;
  bool add_script(const std::string& path) {
    if (classify_asset(path) != AssetKind2::Script) return false;
    for (const auto& s : scripts)
      if (s.path == path) return false;
    scripts.push_back({path, AiclScriptStatus::Unloaded, ""});
    return true;
  }
  void push_log(const std::string& line) {
    log.push_back(line);
    if (log.size() > log_cap)
      log.erase(log.begin(),
                log.begin() + static_cast<long>(log.size() - log_cap));
  }
  // Online AI calls from the panel stay denied until A3 is
  // authorized by the owner; offline panel state only.
  std::string authorize_online() const { return "AiOnlineDenied"; }
};

// ---- Window abstraction -----------------------------------------
enum class EditorWindowBackend { Headless, X11, Win32, Cocoa };
struct WindowCaps {
  EditorWindowBackend backend = EditorWindowBackend::Headless;
  bool real_window = false;       // OS window on a display
  bool verified = false;          // exercised on that backend
  bool software_rendering = true; // llvmpipe on this VM
  std::string note;
};
struct EditorWindowEvent {
  enum class Type { Close, Resize, Key, MouseMove, MouseButton, Wheel,
                    Text } type = Type::Resize;
  std::uint32_t width = 0, height = 0;
  int key = 0;
  float x = 0.0f, y = 0.0f, wheel = 0.0f;
  char32_t text = 0;
};
class IEditorWindow {
 public:
  virtual ~IEditorWindow() = default;
  virtual WindowCaps caps() const = 0;
  virtual bool open(const std::string& title, std::uint32_t w,
                    std::uint32_t h) = 0;
  virtual std::vector<EditorWindowEvent> poll() = 0;
  virtual bool present() = 0;  // swap/present one frame
  virtual void close() = 0;
  virtual bool is_open() const = 0;
};
// Headless mock: records frames/events, never claims a real
// window. Real X11/Win32/Cocoa windows exist in platform layer
// (wf::Window) but GUI-on-display is NOT_VERIFIED this cut.
class HeadlessEditorWindow final : public IEditorWindow {
 public:
  WindowCaps caps() const override {
    return {EditorWindowBackend::Headless, false, true, true,
            "headless mock; real GUI window NOT_VERIFIED"};
  }
  bool open(const std::string& title, std::uint32_t w,
            std::uint32_t h) override {
    if (w == 0 || h == 0) return false;
    title_ = title;
    w_ = w;
    h_ = h;
    open_ = true;
    return true;
  }
  void inject(EditorWindowEvent e) { queue_.push_back(e); }
  std::vector<EditorWindowEvent> poll() override {
    std::vector<EditorWindowEvent> out;
    out.swap(queue_);
    for (const auto& e : out)
      if (e.type == EditorWindowEvent::Type::Close) open_ = false;
    return out;
  }
  bool present() override {
    if (!open_) return false;
    ++frames_presented_;
    return true;
  }
  void close() override { open_ = false; }
  bool is_open() const override { return open_; }
  std::uint64_t frames_presented() const { return frames_presented_; }
  std::uint32_t width() const { return w_; }
  std::uint32_t height() const { return h_; }
  const std::string& title() const { return title_; }

 private:
  std::string title_;
  std::uint32_t w_ = 0, h_ = 0;
  bool open_ = false;
  std::uint64_t frames_presented_ = 0;
  std::vector<EditorWindowEvent> queue_;
};

}  // namespace wf::editor::shell
