#pragma once

// Shuttleforge editor step 24 (seventy-fifth cut B
// group, 2026-12-26): real-window preparation over
// the sixty-five panel registry (editor_registry73).
// This header is the data layer EditorApp wires its
// View menu, docking seed and headless frame
// self-check to:
//
//   * panel visibility state over the registry
//     (default visible set = the five panels that
//     have a real ImGui window today; every other
//     panel starts hidden and toggling it records
//     intent in this state only),
//   * the View menu model (fourteen categories in
//     registry order, items sorted by cut then id,
//     check state from the visibility state),
//   * the docking layout seed (every registry panel
//     pre-docked as a tab in its zone, so a panel
//     toggled on later lands in its zone; the
//     default visible set occupies the five zones
//     exactly like the previous hand-written seed),
//   * a headless frame self-check over raw RGBA
//     pixels (near-neutral mid-gray antialiased text
//     pixel count, non-clear count) plus a shown-vs-
//     visible panel assertion, so a screenshot can
//     be checked without a display.
//
// Caliber, in plain fields: window_open=false
// everywhere in this layer and
// kRealWindowVerified=false. The VM has no DISPLAY;
// real-window GUI rendering is NOT_VERIFIED and
// nothing here claims otherwise. Panels without a
// real window implementation are shown by EditorApp
// as explicitly labelled data-layer stubs, never as
// finished panels. Header-only.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <string>
#include <vector>

#include "weftforge/editor/editor_registry73.h"

namespace wf::editor::window75 {

namespace reg = registry73;

inline constexpr bool kRealWindowVerified = false;
inline constexpr std::size_t kExpectedPanels = 65;
inline constexpr std::size_t kExpectedCategories = 14;

// ---- Implemented windows ---------------------------
// The five registry panels that already have a real
// ImGui window in EditorApp, with the exact window
// name the docking seed and the panel builder use.
// Every other registry panel is data-layer only.
struct ImplementedWindow {
  const char* panel_id;
  const char* window_name;
};

inline constexpr ImplementedWindow kImplementedWindows[] = {
    {"outliner_drag", "Hierarchy"},
    {"details_extract", "Inspector"},
    {"viewport_panel", "Viewport"},
    {"content_thumb", "Asset Browser"},
    {"script_vm", "AICL"}};

inline constexpr std::size_t kImplementedCount =
    sizeof(kImplementedWindows) / sizeof(kImplementedWindows[0]);

inline const char* implemented_window_name(
    const std::string& panel_id) {
  for (const ImplementedWindow& window : kImplementedWindows)
    if (panel_id == window.panel_id) return window.window_name;
  return nullptr;
}

inline bool is_implemented(const std::string& panel_id) {
  return implemented_window_name(panel_id) != nullptr;
}

// Default visible set: exactly the implemented
// windows, sorted by panel id (canonical form).
inline std::vector<std::string> default_visible_ids() {
  std::vector<std::string> ids;
  for (const ImplementedWindow& window : kImplementedWindows)
    ids.push_back(window.panel_id);
  std::sort(ids.begin(), ids.end());
  return ids;
}

// ImGui window title for a registry panel: the real
// window name for implemented panels, otherwise
// "Title###panel_id" so the visible title stays the
// registry title while the ImGui id is stable and
// unique even if two titles ever collide.
inline std::string window_title(const reg::PanelEntry& entry) {
  const char* implemented =
      implemented_window_name(entry.panel_id);
  if (implemented != nullptr) return implemented;
  return entry.title + "###" + entry.panel_id;
}

// ---- Dock zones ------------------------------------
enum class DockZone {
  Left,
  Right,
  Center,
  BottomLeft,
  BottomRight
};

inline const char* dock_zone_name(DockZone zone) {
  switch (zone) {
    case DockZone::Left: return "left";
    case DockZone::Right: return "right";
    case DockZone::Center: return "center";
    case DockZone::BottomLeft: return "bottom_left";
    case DockZone::BottomRight: return "bottom_right";
  }
  return "unknown";
}

inline constexpr DockZone kAllZones[] = {
    DockZone::Left, DockZone::Right, DockZone::Center,
    DockZone::BottomLeft, DockZone::BottomRight};

// Zone by category; implemented windows keep the
// zone the previous hand-written seed gave them
// (Hierarchy left, Inspector right, Viewport center,
// Asset Browser bottom-left, AICL bottom-right),
// which the category mapping alone would not
// reproduce for script_vm (scripting -> bottom-left).
inline DockZone zone_for_category(reg::PanelCategory category) {
  using C = reg::PanelCategory;
  switch (category) {
    case C::Core: return DockZone::Left;
    case C::Scene: return DockZone::Left;
    case C::Viewport: return DockZone::Center;
    case C::Content: return DockZone::BottomLeft;
    case C::Rendering: return DockZone::Center;
    case C::Animation: return DockZone::Right;
    case C::World: return DockZone::Center;
    case C::Gameplay: return DockZone::Right;
    case C::Systems: return DockZone::Right;
    case C::Scripting: return DockZone::BottomLeft;
    case C::Ai: return DockZone::BottomRight;
    case C::Interface: return DockZone::Right;
    case C::Platform: return DockZone::Right;
    case C::Tools: return DockZone::BottomRight;
  }
  return DockZone::Center;
}

inline DockZone zone_for_panel(const reg::PanelEntry& entry) {
  if (entry.panel_id == "outliner_drag") return DockZone::Left;
  if (entry.panel_id == "details_extract")
    return DockZone::Right;
  if (entry.panel_id == "viewport_panel")
    return DockZone::Center;
  if (entry.panel_id == "content_thumb")
    return DockZone::BottomLeft;
  if (entry.panel_id == "script_vm")
    return DockZone::BottomRight;
  return zone_for_category(entry.category);
}

inline const char* category_display_name(
    reg::PanelCategory category) {
  using C = reg::PanelCategory;
  switch (category) {
    case C::Core: return "Core";
    case C::Scene: return "Scene";
    case C::Viewport: return "Viewport";
    case C::Content: return "Content";
    case C::Rendering: return "Rendering";
    case C::Animation: return "Animation";
    case C::World: return "World";
    case C::Gameplay: return "Gameplay";
    case C::Systems: return "Systems";
    case C::Scripting: return "Scripting";
    case C::Ai: return "AI";
    case C::Interface: return "Interface";
    case C::Platform: return "Platform";
    case C::Tools: return "Tools";
  }
  return "Unknown";
}

// ---- Visibility state ------------------------------
// Canonical form: visible_ids sorted ascending, no
// duplicates, every id present in the registry.
// window_open is report-only and must stay false:
// this layer opens no window.
struct PanelVisibility {
  std::vector<std::string> visible_ids;
  bool window_open = false;
  bool operator==(const PanelVisibility& other) const {
    return visible_ids == other.visible_ids &&
           window_open == other.window_open;
  }
};

inline PanelVisibility default_visibility() {
  PanelVisibility visibility;
  visibility.visible_ids = default_visible_ids();
  visibility.window_open = false;
  return visibility;
}

inline std::string validate_visibility(
    const reg::PanelRegistry& registry,
    const PanelVisibility& visibility) {
  const std::string registry_error =
      reg::validate_registry(registry);
  if (!registry_error.empty()) return registry_error;
  if (visibility.window_open)
    return "Window75VisibilityWindowOpenRefused"
           ":window_open=true:real_window=NOT_VERIFIED";
  for (std::size_t i = 0; i < visibility.visible_ids.size();
       ++i) {
    const std::string& id = visibility.visible_ids[i];
    if (reg::find_panel(registry, id) == nullptr)
      return "Window75UnknownPanelRefused:id=" + id;
    if (i > 0 && visibility.visible_ids[i - 1] >= id)
      return "Window75VisibilityNotCanonical:id=" + id +
             ":reason=unsorted_or_duplicate";
  }
  return "";
}

inline bool is_visible(const PanelVisibility& visibility,
                       const std::string& panel_id) {
  return std::binary_search(visibility.visible_ids.begin(),
                            visibility.visible_ids.end(),
                            panel_id);
}

inline std::size_t visible_count(
    const PanelVisibility& visibility) {
  return visibility.visible_ids.size();
}

// Transactional: on any refusal the state is left
// untouched. Unknown ids are refused by name.
inline std::string set_visible(
    const reg::PanelRegistry& registry,
    PanelVisibility* visibility, const std::string& panel_id,
    bool visible) {
  if (visibility == nullptr)
    return "Window75NullRefused:set_visible";
  const std::string error =
      validate_visibility(registry, *visibility);
  if (!error.empty()) return error;
  if (reg::find_panel(registry, panel_id) == nullptr)
    return "Window75UnknownPanelRefused:id=" + panel_id;
  PanelVisibility candidate = *visibility;
  const auto at = std::lower_bound(
      candidate.visible_ids.begin(),
      candidate.visible_ids.end(), panel_id);
  const bool present =
      at != candidate.visible_ids.end() && *at == panel_id;
  if (visible && !present)
    candidate.visible_ids.insert(at, panel_id);
  if (!visible && present) candidate.visible_ids.erase(at);
  const std::string candidate_error =
      validate_visibility(registry, candidate);
  if (!candidate_error.empty()) return candidate_error;
  *visibility = candidate;
  return "";
}

inline std::string toggle_visible(
    const reg::PanelRegistry& registry,
    PanelVisibility* visibility, const std::string& panel_id) {
  if (visibility == nullptr)
    return "Window75NullRefused:toggle_visible";
  return set_visible(registry, visibility, panel_id,
                     !is_visible(*visibility, panel_id));
}

// Visible panels without a real window: EditorApp
// submits an explicitly labelled data-layer stub
// window for each, in registry sorted order.
inline std::vector<reg::PanelEntry> stub_panels(
    const reg::PanelRegistry& registry,
    const PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       reg::sorted_panels(registry))
    if (is_visible(visibility, entry.panel_id) &&
        !is_implemented(entry.panel_id))
      out.push_back(entry);
  return out;
}

inline std::vector<reg::PanelEntry> implemented_visible(
    const reg::PanelRegistry& registry,
    const PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       reg::sorted_panels(registry))
    if (is_visible(visibility, entry.panel_id) &&
        is_implemented(entry.panel_id))
      out.push_back(entry);
  return out;
}

// ---- View menu model -------------------------------
struct ViewMenuItem {
  std::string panel_id;
  std::string title;
  std::string window_title;
  int introduced_cut = 0;
  bool visible = false;
  bool implemented = false;
};

struct ViewMenuCategory {
  reg::PanelCategory category = reg::PanelCategory::Core;
  std::string display_name;
  std::vector<ViewMenuItem> items;
  std::size_t visible_count = 0;
};

struct ViewMenu {
  std::string error;
  std::vector<ViewMenuCategory> categories;
  std::size_t item_count = 0;
  std::size_t visible_count = 0;
  bool window_open = false;
  bool ok() const { return error.empty(); }
};

// Fourteen categories in registry enum order (the
// order a user scans the View menu in), items inside
// a category in registry sorted order (cut, then id).
inline ViewMenu build_view_menu(
    const reg::PanelRegistry& registry,
    const PanelVisibility& visibility) {
  ViewMenu menu;
  menu.error = validate_visibility(registry, visibility);
  if (!menu.error.empty()) return menu;
  const std::vector<reg::PanelEntry> sorted =
      reg::sorted_panels(registry);
  for (reg::PanelCategory category : reg::kAllCategories) {
    ViewMenuCategory group;
    group.category = category;
    group.display_name = category_display_name(category);
    for (const reg::PanelEntry& entry : sorted) {
      if (entry.category != category) continue;
      ViewMenuItem item;
      item.panel_id = entry.panel_id;
      item.title = entry.title;
      item.window_title = window_title(entry);
      item.introduced_cut = entry.introduced_cut;
      item.visible = is_visible(visibility, entry.panel_id);
      item.implemented = is_implemented(entry.panel_id);
      if (item.visible) ++group.visible_count;
      group.items.push_back(item);
    }
    menu.item_count += group.items.size();
    menu.visible_count += group.visible_count;
    menu.categories.push_back(group);
  }
  return menu;
}

// ---- Docking seed model ----------------------------
struct DockSeedEntry {
  std::string panel_id;
  std::string window_title;
  DockZone zone = DockZone::Center;
  bool visible_by_default = false;
  bool implemented = false;
};

struct DockSeed {
  std::string error;
  std::vector<DockSeedEntry> entries;
  std::size_t visible_by_default = 0;
  bool window_open = false;
  bool ok() const { return error.empty(); }
  std::size_t count_in_zone(DockZone zone) const {
    std::size_t count = 0;
    for (const DockSeedEntry& entry : entries)
      if (entry.zone == zone) ++count;
    return count;
  }
};

// Every registry panel appears exactly once, in
// registry sorted order, pre-docked into its zone.
// Hidden panels are docked too: DockBuilder records
// the assignment by window title, so toggling a
// panel on later opens it as a tab in its zone
// instead of floating. visible_by_default mirrors
// the visibility state the seed was built from.
inline DockSeed build_dock_seed(
    const reg::PanelRegistry& registry,
    const PanelVisibility& visibility) {
  DockSeed seed;
  seed.error = validate_visibility(registry, visibility);
  if (!seed.error.empty()) return seed;
  for (const reg::PanelEntry& entry :
       reg::sorted_panels(registry)) {
    DockSeedEntry seed_entry;
    seed_entry.panel_id = entry.panel_id;
    seed_entry.window_title = window_title(entry);
    seed_entry.zone = zone_for_panel(entry);
    seed_entry.visible_by_default =
        is_visible(visibility, entry.panel_id);
    seed_entry.implemented = is_implemented(entry.panel_id);
    if (seed_entry.visible_by_default)
      ++seed.visible_by_default;
    seed.entries.push_back(seed_entry);
  }
  return seed;
}

// ---- Visibility serialization ----------------------
// Deterministic line format, ids in canonical sorted
// order. Deserialize is strict and transactional.
struct SerializeResult {
  std::string error;
  std::string text;
  bool window_open = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_visibility(
    const reg::PanelRegistry& registry,
    const PanelVisibility& visibility) {
  SerializeResult result;
  result.error = validate_visibility(registry, visibility);
  if (!result.error.empty()) return result;
  result.text += "window75-visibility v1\n";
  result.text += "window_open=false\n";
  result.text += "count=" +
                 std::to_string(visibility.visible_ids.size()) +
                 "\n";
  for (const std::string& id : visibility.visible_ids)
    result.text += "visible id=" + id + "\n";
  return result;
}

inline std::string deserialize_visibility(
    const reg::PanelRegistry& registry,
    const std::string& text, PanelVisibility* visibility) {
  const auto fail = [](const char* reason) {
    return std::string("Window75DeserializeInvalid:reason=") +
           reason;
  };
  if (visibility == nullptr) return fail("null_target");
  const std::string registry_error =
      reg::validate_registry(registry);
  if (!registry_error.empty()) return registry_error;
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
  if (lines.size() < 3 || lines[0] != "window75-visibility v1")
    return fail("header");
  if (lines[1] != "window_open=false") return fail("window_open");
  if (lines[2].compare(0, 6, "count=") != 0)
    return fail("count");
  const std::string count_text = lines[2].substr(6);
  if (count_text.empty() || count_text.size() > 6)
    return fail("count_range");
  long long count = 0;
  for (char c : count_text) {
    if (c < '0' || c > '9') return fail("count_range");
    count = count * 10 + (c - '0');
  }
  if (count < 0 ||
      count > static_cast<long long>(reg::kMaxPanels))
    return fail("count_range");
  if (lines.size() != 3 + static_cast<std::size_t>(count))
    return fail(lines.size() >
                        3 + static_cast<std::size_t>(count)
                    ? "trailing_lines"
                    : "truncated");
  PanelVisibility candidate;
  for (long long i = 0; i < count; ++i) {
    const std::string& line =
        lines[3 + static_cast<std::size_t>(i)];
    if (line.compare(0, 11, "visible id=") != 0)
      return fail("visible_line");
    candidate.visible_ids.push_back(line.substr(11));
  }
  const std::string error =
      validate_visibility(registry, candidate);
  if (!error.empty()) return fail("validation") + ":" + error;
  *visibility = candidate;
  return "";
}

// ---- Headless frame self-check ---------------------
// Raw RGBA analysis for a screenshot captured without
// a display (software Vulkan offscreen target). The
// antialiasing signal is near-neutral mid-gray pixels
// at a luminance transition: text edges blend the
// glyph colour toward the panel background, producing
// intermediate grays next to a clearly darker or
// brighter neighbour. Flat panel fills are mid-gray
// too but have no such neighbour, and a flat clear or
// an unrendered frame has neither.
struct FrameCheck {
  std::string error;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::size_t total_pixels = 0;
  std::size_t non_clear_pixels = 0;
  std::size_t mid_gray_aa_pixels = 0;
  std::size_t bright_pixels = 0;
  std::size_t dark_pixels = 0;
  bool window_open = false;
  bool ok() const { return error.empty(); }
};

// Clear colour the editor renders behind the panels
// (EditorApp kClearColor 0.10/0.11/0.13 -> bytes).
inline constexpr std::uint8_t kClearR = 26;
inline constexpr std::uint8_t kClearG = 28;
inline constexpr std::uint8_t kClearB = 33;

inline FrameCheck analyze_rgba(const std::uint8_t* pixels,
                               std::uint32_t width,
                               std::uint32_t height,
                               std::size_t stride_bytes) {
  FrameCheck check;
  check.width = width;
  check.height = height;
  if (pixels == nullptr) {
    check.error = "Window75FrameNullRefused:pixels=null";
    return check;
  }
  if (width == 0 || height == 0) {
    check.error = "Window75FrameEmptyRefused:width=" +
                  std::to_string(width) +
                  ":height=" + std::to_string(height);
    return check;
  }
  if (stride_bytes < static_cast<std::size_t>(width) * 4) {
    check.error = "Window75FrameStrideRefused:stride=" +
                  std::to_string(stride_bytes) + ":width=" +
                  std::to_string(width);
    return check;
  }
  for (std::uint32_t y = 0; y < height; ++y) {
    const std::uint8_t* row =
        pixels + static_cast<std::size_t>(y) * stride_bytes;
    for (std::uint32_t x = 0; x < width; ++x) {
      const std::uint8_t* p =
          row + static_cast<std::size_t>(x) * 4;
      const int r = p[0];
      const int g = p[1];
      const int b = p[2];
      ++check.total_pixels;
      const int clear_delta =
          std::max({std::abs(r - kClearR),
                    std::abs(g - kClearG),
                    std::abs(b - kClearB)});
      if (clear_delta > 12) ++check.non_clear_pixels;
      const int luminance = (r + g + b) / 3;
      const int spread =
          std::max({r, g, b}) - std::min({r, g, b});
      if (spread <= 24 && luminance >= 48 &&
          luminance <= 208 && clear_delta > 12) {
        const auto neighbour_luminance =
            [&row](std::uint32_t nx) {
              const std::uint8_t* q =
                  row + static_cast<std::size_t>(nx) * 4;
              return (static_cast<int>(q[0]) + q[1] + q[2]) /
                     3;
            };
        const bool transition =
            (x > 0 && std::abs(luminance -
                               neighbour_luminance(x - 1)) >=
                          16) ||
            (x + 1 < width &&
             std::abs(luminance -
                      neighbour_luminance(x + 1)) >= 16);
        if (transition) ++check.mid_gray_aa_pixels;
      }
      if (luminance > 208) ++check.bright_pixels;
      // Dark counts non-clear pixels only: the clear
      // colour itself is dark (luminance 29) and would
      // otherwise swamp the count.
      if (luminance < 48 && clear_delta > 12)
        ++check.dark_pixels;
    }
  }
  return check;
}

// Shown-vs-visible assertion: the set of panel ids a
// frame actually submitted must equal the visibility
// state exactly. Missing, unexpected, duplicate and
// unknown ids are each refused by name.
struct VisibilityCheck {
  std::string error;
  std::size_t expected_visible = 0;
  std::size_t shown = 0;
  std::vector<std::string> missing_ids;
  std::vector<std::string> unexpected_ids;
  bool window_open = false;
  bool ok() const { return error.empty(); }
};

inline VisibilityCheck check_shown_panels(
    const reg::PanelRegistry& registry,
    const PanelVisibility& visibility,
    const std::vector<std::string>& shown_ids) {
  VisibilityCheck check;
  check.expected_visible = visibility.visible_ids.size();
  check.shown = shown_ids.size();
  check.error = validate_visibility(registry, visibility);
  if (!check.error.empty()) return check;
  std::vector<std::string> shown = shown_ids;
  std::sort(shown.begin(), shown.end());
  for (std::size_t i = 0; i < shown.size(); ++i) {
    if (reg::find_panel(registry, shown[i]) == nullptr) {
      check.error =
          "Window75ShownUnknownRefused:id=" + shown[i];
      return check;
    }
    if (i > 0 && shown[i - 1] == shown[i]) {
      check.error =
          "Window75ShownDuplicateRefused:id=" + shown[i];
      return check;
    }
  }
  for (const std::string& id : visibility.visible_ids)
    if (!std::binary_search(shown.begin(), shown.end(), id))
      check.missing_ids.push_back(id);
  for (const std::string& id : shown)
    if (!is_visible(visibility, id))
      check.unexpected_ids.push_back(id);
  if (!check.missing_ids.empty() ||
      !check.unexpected_ids.empty()) {
    check.error = "Window75ShownMismatch:missing=" +
                  std::to_string(check.missing_ids.size()) +
                  ":unexpected=" +
                  std::to_string(check.unexpected_ids.size());
  }
  return check;
}

inline std::string describe_window75(
    const reg::PanelRegistry& registry,
    const PanelVisibility& visibility) {
  const ViewMenu menu = build_view_menu(registry, visibility);
  return "EditorWindow75 panels=" +
         std::to_string(registry.panels.size()) +
         " categories=" + std::to_string(menu.categories.size()) +
         " visible=" + std::to_string(menu.visible_count) +
         " implemented=" + std::to_string(kImplementedCount) +
         " stubs_shown=" +
         std::to_string(stub_panels(registry, visibility).size()) +
         " window_open=false"
         " real_window=NOT_VERIFIED";
}

}  // namespace wf::editor::window75
