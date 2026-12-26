// Seventy-fifth cut B group: editor step 24 real-
// window preparation data layer (editor_window75) --
// panel visibility state over the 65-panel registry
// (default visible set = the five implemented
// windows), View menu model (14 categories, check
// state), docking seed model (all 65 panels pre-
// docked by zone, default visible set in the
// established zones), visibility serialization, and
// the headless frame self-check (near-neutral mid-
// gray antialiased text pixel count over raw RGBA,
// shown-vs-visible panel assertion). Own main,
// single TU, header-only. The VM has no DISPLAY:
// real-window GUI rendering NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor75.cpp -o ~/.cache/wf75/t75editor
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/editor/editor_registry73.h"
#include "weftforge/editor/editor_window75.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}
std::string replaced(std::string text, const std::string& from,
                     const std::string& to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos) text.replace(at, from.size(), to);
  return text;
}

namespace reg = wf::editor::registry73;
namespace win = wf::editor::window75;

reg::PanelRegistry registry() { return reg::default_registry(); }

void test_defaults() {
  check(!win::kRealWindowVerified, "window75 caliber flag false");
  check(win::kExpectedPanels == 65, "window75 expects 65 panels");
  check(win::kExpectedCategories == 14,
        "window75 expects 14 categories");
  check(win::kImplementedCount == 5,
        "window75 five implemented windows");
  const reg::PanelRegistry panels = registry();
  check(panels.panels.size() == 65, "registry holds 65 panels");
  const win::PanelVisibility visibility =
      win::default_visibility();
  check(!visibility.window_open, "default window_open false");
  check(win::validate_visibility(panels, visibility).empty(),
        "default visibility valid");
  check(win::visible_count(visibility) == 5,
        "default visible set is five");
  check(visibility.visible_ids == win::default_visible_ids(),
        "default visible ids canonical");
  // Canonical form is sorted ascending.
  for (std::size_t i = 1; i < visibility.visible_ids.size(); ++i)
    check(visibility.visible_ids[i - 1] <
              visibility.visible_ids[i],
          "default visible ids sorted");
  const char* implemented_ids[5] = {"outliner_drag",
                                    "details_extract",
                                    "viewport_panel",
                                    "content_thumb", "script_vm"};
  const char* window_names[5] = {"Hierarchy", "Inspector",
                                 "Viewport", "Asset Browser",
                                 "AICL"};
  for (int i = 0; i < 5; ++i) {
    check(reg::find_panel(panels, implemented_ids[i]) != nullptr,
          "implemented id exists in registry");
    check(win::is_implemented(implemented_ids[i]),
          "implemented id flagged");
    check(win::is_visible(visibility, implemented_ids[i]),
          "implemented id visible by default");
    const char* name =
        win::implemented_window_name(implemented_ids[i]);
    check(name != nullptr && std::string(name) == window_names[i],
          "implemented window name exact");
    const reg::PanelEntry* entry =
        reg::find_panel(panels, implemented_ids[i]);
    check(entry != nullptr &&
              win::window_title(*entry) == window_names[i],
          "implemented window title is plain name");
  }
  check(!win::is_implemented("material_graph"),
        "material graph not implemented");
  check(win::implemented_window_name("material_graph") == nullptr,
        "stub panel has no implemented window name");
  check(!win::is_visible(visibility, "material_graph"),
        "stub panel hidden by default");
  const reg::PanelEntry* stub =
      reg::find_panel(panels, "material_graph");
  check(stub != nullptr &&
            win::window_title(*stub) ==
                "Material graph###material_graph",
        "stub window title carries stable id");
  check(win::stub_panels(panels, visibility).empty(),
        "no stubs shown by default");
  check(win::implemented_visible(panels, visibility).size() == 5,
        "five implemented visible by default");
}

void test_visibility_toggles() {
  const reg::PanelRegistry panels = registry();
  win::PanelVisibility visibility = win::default_visibility();
  check(win::set_visible(panels, &visibility, "material_graph",
                         true)
            .empty(),
        "toggle stub panel on");
  check(win::is_visible(visibility, "material_graph"),
        "stub panel visible after toggle on");
  check(win::visible_count(visibility) == 6,
        "visible count six after toggle on");
  const std::vector<reg::PanelEntry> stubs =
      win::stub_panels(panels, visibility);
  check(stubs.size() == 1 &&
            stubs[0].panel_id == "material_graph",
        "one stub submitted after toggle on");
  check(win::set_visible(panels, &visibility, "material_graph",
                         true)
            .empty() &&
            win::visible_count(visibility) == 6,
        "set visible idempotent");
  check(win::toggle_visible(panels, &visibility, "material_graph")
            .empty() &&
            !win::is_visible(visibility, "material_graph"),
        "toggle stub panel back off");
  check(visibility == win::default_visibility(),
        "state returns to default exactly");
  // Implemented panels toggle through the same state.
  check(win::set_visible(panels, &visibility, "viewport_panel",
                         false)
            .empty() &&
            win::implemented_visible(panels, visibility).size() ==
                4,
        "implemented panel hides through state");
  check(win::set_visible(panels, &visibility, "viewport_panel",
                         true)
            .empty(),
        "implemented panel shows again");
  // Refusals are named and transactional.
  const win::PanelVisibility before = visibility;
  const std::string unknown =
      win::set_visible(panels, &visibility, "nope", true);
  check(contains(unknown, "Window75UnknownPanelRefused") &&
            contains(unknown, "id=nope"),
        "unknown panel refused by name");
  check(visibility == before, "refusal leaves state untouched");
  check(contains(win::toggle_visible(panels, &visibility, "nope"),
                 "Window75UnknownPanelRefused"),
        "toggle unknown refused by name");
  check(contains(win::set_visible(panels, nullptr, "shell", true),
                 "Window75NullRefused"),
        "null state refused by name");
  win::PanelVisibility bad = visibility;
  bad.visible_ids.push_back("nope");
  check(contains(win::validate_visibility(panels, bad),
                 "Window75UnknownPanelRefused"),
        "validate unknown id refused");
  bad = visibility;
  bad.visible_ids.push_back(bad.visible_ids.front());
  check(contains(win::validate_visibility(panels, bad),
                 "Window75VisibilityNotCanonical"),
        "validate duplicate refused");
  bad = visibility;
  bad.window_open = true;
  check(contains(win::validate_visibility(panels, bad),
                 "Window75VisibilityWindowOpenRefused") &&
            contains(win::validate_visibility(panels, bad),
                     "NOT_VERIFIED"),
        "window_open true refused with caliber");
  // Every panel on, then every panel off.
  for (const reg::PanelEntry& entry : panels.panels)
    check(win::set_visible(panels, &visibility, entry.panel_id,
                           true)
              .empty(),
          "every panel can be shown");
  check(win::visible_count(visibility) == 65,
        "all 65 visible");
  check(win::stub_panels(panels, visibility).size() == 60,
        "60 stubs when all shown");
  for (const reg::PanelEntry& entry : panels.panels)
    check(win::set_visible(panels, &visibility, entry.panel_id,
                           false)
              .empty(),
          "every panel can be hidden");
  check(win::visible_count(visibility) == 0, "none visible");
  check(win::stub_panels(panels, visibility).empty(),
        "no stubs when none shown");
}

void test_view_menu() {
  const reg::PanelRegistry panels = registry();
  win::PanelVisibility visibility = win::default_visibility();
  const win::ViewMenu menu = win::build_view_menu(panels, visibility);
  check(menu.ok(), "view menu builds");
  check(!menu.window_open, "view menu window_open false");
  check(menu.categories.size() == 14, "view menu 14 categories");
  check(menu.item_count == 65, "view menu 65 items");
  check(menu.visible_count == 5, "view menu five checked");
  const char* names[14] = {"Core",     "Scene",   "Viewport",
                           "Content",  "Rendering", "Animation",
                           "World",    "Gameplay",  "Systems",
                           "Scripting", "AI",      "Interface",
                           "Platform", "Tools"};
  std::size_t summed = 0;
  std::vector<std::string> seen_ids;
  for (std::size_t i = 0; i < menu.categories.size(); ++i) {
    const win::ViewMenuCategory& group = menu.categories[i];
    check(group.display_name == names[i],
          "view menu category order and display name");
    check(!group.items.empty(), "view menu category nonempty");
    summed += group.items.size();
    std::size_t checked = 0;
    for (std::size_t j = 0; j < group.items.size(); ++j) {
      const win::ViewMenuItem& item = group.items[j];
      seen_ids.push_back(item.panel_id);
      if (item.visible) ++checked;
      check(item.visible ==
                win::is_visible(visibility, item.panel_id),
            "menu check state matches visibility");
      check(item.implemented == win::is_implemented(item.panel_id),
            "menu implemented flag matches");
      if (j > 0) {
        const win::ViewMenuItem& prev = group.items[j - 1];
        check(prev.introduced_cut < item.introduced_cut ||
                  (prev.introduced_cut == item.introduced_cut &&
                   prev.panel_id < item.panel_id),
              "menu items sorted by cut then id");
      }
    }
    check(checked == group.visible_count,
          "category checked count matches items");
  }
  check(summed == 65, "category items sum to 65");
  std::sort(seen_ids.begin(), seen_ids.end());
  bool unique = seen_ids.size() == 65;
  for (std::size_t i = 1; i < seen_ids.size(); ++i)
    unique = unique && seen_ids[i - 1] < seen_ids[i];
  check(unique, "every panel exactly once in menu");
  // Default checks land in Scene x2, Viewport, Content,
  // Scripting; every other category starts unchecked.
  const auto group_visible = [&menu](const char* name) {
    for (const win::ViewMenuCategory& group : menu.categories)
      if (group.display_name == name) return group.visible_count;
    return static_cast<std::size_t>(999);
  };
  check(group_visible("Scene") == 2, "scene two checked default");
  check(group_visible("Viewport") == 1,
        "viewport one checked default");
  check(group_visible("Content") == 1,
        "content one checked default");
  check(group_visible("Scripting") == 1,
        "scripting one checked default");
  check(group_visible("Core") == 0 && group_visible("AI") == 0 &&
            group_visible("Tools") == 0 &&
            group_visible("World") == 0,
        "other categories unchecked default");
  // Toggling moves the check in the rebuilt menu.
  check(win::set_visible(panels, &visibility, "console_log", true)
            .empty(),
        "toggle console log on");
  const win::ViewMenu after =
      win::build_view_menu(panels, visibility);
  check(after.visible_count == 6, "menu six checked after toggle");
  bool console_checked = false;
  for (const win::ViewMenuCategory& group : after.categories)
    for (const win::ViewMenuItem& item : group.items)
      if (item.panel_id == "console_log")
        console_checked = item.visible && !item.implemented &&
                          group.display_name == "Tools";
  check(console_checked, "console log checked under Tools as stub");
  // Invalid state refuses the whole menu by name.
  win::PanelVisibility bad = visibility;
  bad.window_open = true;
  const win::ViewMenu refused = win::build_view_menu(panels, bad);
  check(!refused.ok() &&
            contains(refused.error,
                     "Window75VisibilityWindowOpenRefused"),
        "menu refuses window_open state");
}

void test_dock_seed() {
  const reg::PanelRegistry panels = registry();
  const win::PanelVisibility visibility =
      win::default_visibility();
  const win::DockSeed seed = win::build_dock_seed(panels, visibility);
  check(seed.ok(), "dock seed builds");
  check(!seed.window_open, "dock seed window_open false");
  check(seed.entries.size() == 65, "dock seed 65 entries");
  check(seed.visible_by_default == 5,
        "dock seed five visible by default");
  std::size_t zoned = 0;
  for (win::DockZone zone : win::kAllZones) {
    check(seed.count_in_zone(zone) > 0, "every zone populated");
    zoned += seed.count_in_zone(zone);
  }
  check(zoned == 65, "zone counts sum to 65");
  const auto find_seed = [&seed](const char* id) {
    for (const win::DockSeedEntry& entry : seed.entries)
      if (entry.panel_id == id) return &entry;
    return static_cast<const win::DockSeedEntry*>(nullptr);
  };
  const struct {
    const char* id;
    win::DockZone zone;
    const char* title;
  } established[5] = {
      {"outliner_drag", win::DockZone::Left, "Hierarchy"},
      {"details_extract", win::DockZone::Right, "Inspector"},
      {"viewport_panel", win::DockZone::Center, "Viewport"},
      {"content_thumb", win::DockZone::BottomLeft,
       "Asset Browser"},
      {"script_vm", win::DockZone::BottomRight, "AICL"}};
  for (const auto& want : established) {
    const win::DockSeedEntry* entry = find_seed(want.id);
    check(entry != nullptr && entry->zone == want.zone &&
              entry->window_title == want.title &&
              entry->visible_by_default && entry->implemented,
          "established window keeps zone and title");
  }
  const struct {
    const char* id;
    win::DockZone zone;
  } by_category[6] = {
      {"console_log", win::DockZone::BottomRight},
      {"terrain_brush", win::DockZone::Center},
      {"material_graph", win::DockZone::Center},
      {"node_graph", win::DockZone::BottomLeft},
      {"navmesh", win::DockZone::BottomRight},
      {"ui_editor", win::DockZone::Right}};
  for (const auto& want : by_category) {
    const win::DockSeedEntry* entry = find_seed(want.id);
    check(entry != nullptr && entry->zone == want.zone &&
              !entry->visible_by_default && !entry->implemented,
          "stub panel pre-docked hidden in category zone");
  }
  std::vector<std::string> titles;
  for (const win::DockSeedEntry& entry : seed.entries)
    titles.push_back(entry.window_title);
  std::sort(titles.begin(), titles.end());
  bool unique_titles = titles.size() == 65;
  for (std::size_t i = 1; i < titles.size(); ++i)
    unique_titles = unique_titles && titles[i - 1] < titles[i];
  check(unique_titles, "dock seed window titles unique");
  check(std::string(win::dock_zone_name(win::DockZone::Left)) ==
                "left" &&
            std::string(win::dock_zone_name(
                win::DockZone::BottomRight)) == "bottom_right",
        "zone names stable");
  // Seed mirrors the visibility it was built from.
  win::PanelVisibility toggled = visibility;
  check(win::set_visible(panels, &toggled, "material_graph", true)
            .empty(),
        "toggle for seed mirror");
  const win::DockSeed mirrored =
      win::build_dock_seed(panels, toggled);
  check(mirrored.visible_by_default == 6,
        "seed visible count mirrors state");
}

void test_serialization() {
  const reg::PanelRegistry panels = registry();
  win::PanelVisibility visibility = win::default_visibility();
  check(win::set_visible(panels, &visibility, "material_graph",
                         true)
            .empty(),
        "toggle before serialize");
  const win::SerializeResult first =
      win::serialize_visibility(panels, visibility);
  check(first.ok() && !first.window_open, "serialize ok");
  check(contains(first.text, "window75-visibility v1\n") &&
            contains(first.text, "window_open=false\n") &&
            contains(first.text, "count=6\n") &&
            contains(first.text, "visible id=material_graph\n"),
        "serialized form plain");
  const win::SerializeResult second =
      win::serialize_visibility(panels, visibility);
  check(second.text == first.text, "serialize deterministic");
  win::PanelVisibility restored;
  check(win::deserialize_visibility(panels, first.text, &restored)
            .empty() &&
            restored == visibility,
        "roundtrip restores state exactly");
  const win::PanelVisibility before = restored;
  const auto refused = [&panels, &restored, &before](
                           const std::string& text,
                           const char* what) {
    const std::string error =
        win::deserialize_visibility(panels, text, &restored);
    check(!error.empty() &&
              contains(error, "Window75DeserializeInvalid"),
          what);
    check(restored == before, "deserialize refusal transactional");
  };
  refused(replaced(first.text, "window75-visibility v1",
                   "window75-visibility v9"),
          "bad header refused");
  refused(replaced(first.text, "window_open=false",
                   "window_open=true"),
          "window_open true refused");
  refused(replaced(first.text, "count=6", "count=5"),
          "count mismatch refused");
  refused(first.text + "visible id=shell\n",
          "trailing line refused");
  refused(replaced(first.text, "visible id=material_graph",
                   "visible id=nope"),
          "unknown id refused");
  refused(replaced(first.text, "count=6", "count=six"),
          "non-numeric count refused");
  // Unsorted ids are not canonical and refused.
  refused("window75-visibility v1\nwindow_open=false\ncount=2\n"
          "visible id=script_vm\nvisible id=content_thumb\n",
          "unsorted ids refused");
  check(contains(win::deserialize_visibility(panels, first.text,
                                             nullptr),
                 "null_target"),
        "null target refused");
  // Empty visibility roundtrips too.
  const win::PanelVisibility empty;
  const win::SerializeResult empty_text =
      win::serialize_visibility(panels, empty);
  win::PanelVisibility empty_restored =
      win::default_visibility();
  check(empty_text.ok() && contains(empty_text.text, "count=0\n") &&
            win::deserialize_visibility(panels, empty_text.text,
                                        &empty_restored)
                .empty() &&
            empty_restored.visible_ids.empty(),
        "empty visibility roundtrips");
}

void test_frame_check() {
  const std::uint32_t width = 64;
  const std::uint32_t height = 32;
  std::vector<std::uint8_t> pixels(
      static_cast<std::size_t>(width) * height * 4, 0);
  const auto set_pixel = [&pixels, width](std::uint32_t x,
                                          std::uint32_t y,
                                          std::uint8_t r,
                                          std::uint8_t g,
                                          std::uint8_t b) {
    std::uint8_t* p =
        &pixels[(static_cast<std::size_t>(y) * width + x) * 4];
    p[0] = r;
    p[1] = g;
    p[2] = b;
    p[3] = 255;
  };
  for (std::uint32_t y = 0; y < height; ++y)
    for (std::uint32_t x = 0; x < width; ++x)
      set_pixel(x, y, win::kClearR, win::kClearG, win::kClearB);
  const win::FrameCheck blank = win::analyze_rgba(
      pixels.data(), width, height, width * 4);
  check(blank.ok() && !blank.window_open, "blank frame analyzes");
  check(blank.total_pixels == width * height,
        "blank frame total pixels");
  check(blank.non_clear_pixels == 0 && blank.mid_gray_aa_pixels == 0,
        "flat clear has no AA signal");
  // Text-like glyph: white core, mid-gray AA edge
  // ramp, one saturated pixel, one near-clear pixel.
  set_pixel(10, 10, 255, 255, 255);
  set_pixel(11, 10, 240, 240, 240);
  const std::uint8_t ramp[5] = {64, 96, 128, 160, 192};
  for (int i = 0; i < 5; ++i)
    set_pixel(12 + i, 10, ramp[i], ramp[i], ramp[i]);
  set_pixel(20, 10, 200, 30, 30);   // saturated, not AA gray
  set_pixel(21, 10, 30, 32, 37);    // near clear, ignored
  set_pixel(22, 10, 0, 0, 0);       // dark
  set_pixel(23, 10, 120, 110, 100); // near-neutral mid gray
  // Flat mid-gray panel fill: only its left/right
  // border columns sit at a horizontal luminance
  // transition; the interior must not count as AA.
  for (std::uint32_t y = 20; y < 25; ++y)
    for (std::uint32_t x = 30; x < 40; ++x)
      set_pixel(x, y, 128, 128, 128);
  const win::FrameCheck frame = win::analyze_rgba(
      pixels.data(), width, height, width * 4);
  check(frame.ok(), "text frame analyzes");
  check(frame.mid_gray_aa_pixels == 16,
        "mid-gray AA pixels counted exactly");
  check(frame.bright_pixels == 2, "bright core counted");
  check(frame.dark_pixels == 1, "dark pixel counted");
  check(frame.non_clear_pixels == 60,
        "non-clear pixels counted exactly");
  // Padded stride reads the same image.
  const std::size_t stride = width * 4 + 16;
  std::vector<std::uint8_t> padded(stride * height, 0);
  for (std::uint32_t y = 0; y < height; ++y)
    for (std::uint32_t x = 0; x < width; ++x) {
      const std::uint8_t* src =
          &pixels[(static_cast<std::size_t>(y) * width + x) * 4];
      std::uint8_t* dst = &padded[y * stride + x * 4];
      dst[0] = src[0];
      dst[1] = src[1];
      dst[2] = src[2];
      dst[3] = src[3];
    }
  const win::FrameCheck padded_frame =
      win::analyze_rgba(padded.data(), width, height, stride);
  check(padded_frame.ok() &&
            padded_frame.mid_gray_aa_pixels ==
                frame.mid_gray_aa_pixels &&
            padded_frame.non_clear_pixels ==
                frame.non_clear_pixels,
        "padded stride same counts");
  check(contains(win::analyze_rgba(nullptr, width, height,
                                   width * 4)
                     .error,
                 "Window75FrameNullRefused"),
        "null pixels refused");
  check(contains(win::analyze_rgba(pixels.data(), 0, height, 0)
                     .error,
                 "Window75FrameEmptyRefused"),
        "zero width refused");
  check(contains(win::analyze_rgba(pixels.data(), width, height,
                                   width * 4 - 4)
                     .error,
                 "Window75FrameStrideRefused"),
        "short stride refused");
}

void test_shown_check() {
  const reg::PanelRegistry panels = registry();
  win::PanelVisibility visibility = win::default_visibility();
  const win::VisibilityCheck exact = win::check_shown_panels(
      panels, visibility, visibility.visible_ids);
  check(exact.ok() && !exact.window_open &&
            exact.expected_visible == 5 && exact.shown == 5,
        "shown equals visible passes");
  std::vector<std::string> missing = visibility.visible_ids;
  missing.pop_back();
  const win::VisibilityCheck short_frame =
      win::check_shown_panels(panels, visibility, missing);
  check(!short_frame.ok() &&
            contains(short_frame.error,
                     "Window75ShownMismatch") &&
            short_frame.missing_ids.size() == 1 &&
            short_frame.unexpected_ids.empty(),
        "missing panel named in mismatch");
  std::vector<std::string> extra = visibility.visible_ids;
  extra.push_back("material_graph");
  const win::VisibilityCheck extra_frame =
      win::check_shown_panels(panels, visibility, extra);
  check(!extra_frame.ok() &&
            extra_frame.unexpected_ids.size() == 1 &&
            extra_frame.unexpected_ids[0] == "material_graph",
        "unexpected panel named in mismatch");
  std::vector<std::string> duplicate = visibility.visible_ids;
  duplicate.push_back(duplicate.front());
  check(contains(win::check_shown_panels(panels, visibility,
                                         duplicate)
                     .error,
                 "Window75ShownDuplicateRefused"),
        "duplicate shown refused");
  check(contains(win::check_shown_panels(
                     panels, visibility, {"nope"})
                     .error,
                 "Window75ShownUnknownRefused"),
        "unknown shown refused");
  // After toggling a stub on, the frame must submit it.
  check(win::set_visible(panels, &visibility, "material_graph",
                         true)
            .empty(),
        "toggle stub for shown check");
  std::vector<std::string> shown = visibility.visible_ids;
  check(win::check_shown_panels(panels, visibility, shown).ok(),
        "shown includes toggled stub passes");
  const std::string description =
      win::describe_window75(panels, visibility);
  check(contains(description, "panels=65") &&
            contains(description, "categories=14") &&
            contains(description, "visible=6") &&
            contains(description, "implemented=5") &&
            contains(description, "stubs_shown=1") &&
            contains(description, "window_open=false") &&
            contains(description, "real_window=NOT_VERIFIED"),
        "describe line plain caliber");
  const std::string default_description =
      win::describe_window75(panels, win::default_visibility());
  check(contains(default_description, "visible=5") &&
            contains(default_description, "stubs_shown=0"),
        "describe default state");
}

}  // namespace

int main() {
  test_defaults();
  test_visibility_toggles();
  test_view_menu();
  test_dock_seed();
  test_serialization();
  test_frame_check();
  test_shown_check();
  std::printf("editor75 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
