// Seventy-sixth cut B group: editor step 25 first
// batch of real ImGui panel rendering
// (editor_panels76) -- Outliner / Details / Content
// Browser / Console / Sequencer drawn from their
// data layers (selection54, shell rows, console58,
// sequencer56) in a headless ImGui context: each
// panel submits real vertices/draw commands for real
// rows, filters/selection/transport state changes
// change what is drawn, empty and stale states draw
// their named empty/error text, and the stub count
// drops from 60 to 55 (implemented 5 -> 10 of 65).
// Shown-vs-visible assertion via window75. Own main,
// single TU. The VM has no DISPLAY: real-window GUI
// rendering NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party/imgui
//   -O0 -Wall -Wextra -Wpedantic tests/test_editor76.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
//   src/editor/id.cpp -o ~/.cache/wf76/t76editor
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_panels76.h"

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

namespace reg = wf::editor::registry73;
namespace win = wf::editor::window75;
namespace p76 = wf::editor::panels76;
namespace shell = wf::editor::shell;
namespace sel54 = wf::editor::selection54;
namespace con58 = wf::editor::console58;
namespace seq56 = wf::editor::sequencer56;

// One headless frame: position/size the next window
// so layout is deterministic, run the draw callable,
// render and collect vertex/command statistics.
template <typename Draw>
p76::FrameStats frame(Draw&& draw) {
  ImGuiIO& io = ImGui::GetIO();
  io.DeltaTime = 1.0f / 60.0f;
  ImGui::NewFrame();
  ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(560.0f, 420.0f),
                           ImGuiCond_Always);
  draw();
  ImGui::Render();
  return p76::collect_frame_stats();
}

std::string title_of(const reg::PanelRegistry& registry,
                     const char* panel_id) {
  const reg::PanelEntry* entry =
      reg::find_panel(registry, panel_id);
  return entry ? win::window_title(*entry) : "";
}

void test_registry_counts() {
  const reg::PanelRegistry registry =
      reg::default_registry();
  check(!p76::kRealWindowVerified,
        "panels76 caliber flag false");
  check(p76::kRenderedCount == 5, "five rendered panels");
  check(p76::kImplementedTotal == 10,
        "implemented total 5+5=10");
  check(registry.panels.size() == 65, "registry 65 panels");
  check(p76::validate_rendered(registry).empty(),
        "rendered ids exist, no window75 collision");
  check(p76::stub_remaining_count(registry) == 55,
        "stub remaining 65-10=55");
  for (const p76::RenderedPanel& panel :
       p76::kRenderedPanels) {
    check(p76::is_rendered76(panel.panel_id),
          "rendered id recognised");
    check(!win::is_implemented(panel.panel_id),
          "rendered id was a stub in window75");
  }
  check(!p76::is_rendered76("profiler"),
        "profiler still a stub");
  check(!p76::is_rendered76("outliner_drag"),
        "hierarchy not double counted");

  // Default visibility: nothing rendered, no stubs.
  win::PanelVisibility visibility =
      win::default_visibility();
  check(p76::rendered_visible(registry, visibility).empty(),
        "default visible renders none of the five");
  check(p76::stub_panels76(registry, visibility).empty(),
        "default visible shows no stubs");

  // Open the five plus one true stub (profiler).
  for (const p76::RenderedPanel& panel :
       p76::kRenderedPanels)
    check(win::set_visible(registry, &visibility,
                           panel.panel_id, true)
              .empty(),
          "open rendered panel");
  check(win::set_visible(registry, &visibility, "profiler",
                         true)
            .empty(),
        "open profiler stub");
  check(win::visible_count(visibility) == 11,
        "visible 5+5+1=11");
  check(win::stub_panels(registry, visibility).size() == 6,
        "window75 stub set still counts six");
  check(p76::stub_panels76(registry, visibility).size() == 1,
        "panels76 stub set drops to profiler only");
  check(p76::stub_panels76(registry, visibility)[0]
                .panel_id == "profiler",
        "remaining shown stub is profiler");
  check(p76::rendered_visible(registry, visibility).size() ==
            5,
        "five rendered panels visible");

  const std::string description =
      p76::describe_panels76(registry, visibility);
  check(contains(description, "panels=65") &&
            contains(description, "implemented=10") &&
            contains(description, "rendered76=5") &&
            contains(description, "stubs_remaining=55") &&
            contains(description, "stubs_shown=1") &&
            contains(description, "rendered_shown=5") &&
            contains(description, "window_open=false") &&
            contains(description, "real_window=NOT_VERIFIED"),
        "describe line plain caliber");

  // Shown-vs-visible: the frame submits exactly the
  // visible set (five window75 windows + five rendered
  // + profiler stub).
  const win::VisibilityCheck shown = win::check_shown_panels(
      registry, visibility, visibility.visible_ids);
  check(shown.ok() && shown.expected_visible == 11 &&
            shown.shown == 11,
        "shown equals visible");
  std::vector<std::string> missing = visibility.visible_ids;
  missing.pop_back();
  const win::VisibilityCheck short_frame =
      win::check_shown_panels(registry, visibility, missing);
  check(!short_frame.ok() &&
            short_frame.missing_ids.size() == 1,
        "missing shown panel refused by name");
}

std::vector<shell::OutlinerNode> sample_nodes() {
  return {
      {1, 0, "Level", "Folder", false, false},
      {2, 1, "Hero", "StaticMesh", false, false},
      {3, 1, "MainCamera", "Camera", false, false},
      {4, 1, "SecretLight", "Light", true, true},
      {5, 0, "Sky", "Actor", false, false},
  };
}

void test_outliner(const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "selection_details");
  check(contains(title, "###selection_details"),
        "outliner keeps dock-seed window title");
  p76::OutlinerState state;
  const std::vector<shell::OutlinerNode> nodes =
      sample_nodes();
  const std::set<std::uint64_t> selection = {2};
  p76::OutlinerResult result;
  frame([&] {
    result = p76::draw_outliner(title.c_str(), &state, nodes,
                                selection);
  });
  const p76::FrameStats stats = frame([&] {
    result = p76::draw_outliner(title.c_str(), &state, nodes,
                                selection);
  });
  check(result.draw.visible && result.draw.open,
        "outliner window submitted");
  check(result.draw.rows_shown == 5,
        "outliner draws all five nodes expanded");
  check(result.clicked_id == 0, "no click without input");
  check(stats.vertices > 500 && stats.draw_commands > 0 &&
            stats.indices > stats.vertices,
        "outliner submits real geometry");

  // Filter narrows to the match plus its ancestor.
  std::strncpy(state.filter, "camera",
               sizeof(state.filter) - 1);
  frame([&] {
    result = p76::draw_outliner(title.c_str(), &state, nodes,
                                selection);
  });
  check(result.draw.rows_shown == 2,
        "outliner filter keeps match plus ancestor");
  state.filter[0] = '\0';

  // Collapse hides children.
  state.expanded.clear();
  frame([&] {
    result = p76::draw_outliner(title.c_str(), &state, nodes,
                                selection);
  });
  check(result.draw.rows_shown == 2,
        "collapsed outliner draws roots only");

  // Empty document still draws its empty state.
  const std::vector<shell::OutlinerNode> none;
  const p76::FrameStats empty_stats = frame([&] {
    result = p76::draw_outliner(title.c_str(), &state, none,
                                {});
  });
  check(result.draw.rows_shown == 0 &&
            empty_stats.vertices > 100,
        "empty outliner draws empty state");

  p76::OutlinerResult null_result =
      p76::draw_outliner(title.c_str(), nullptr, nodes, {});
  check(contains(null_result.draw.error, "NullRefused"),
        "outliner null state refused by name");
}

void test_details(const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "details_writeback");
  // Real selection54 path over a document snapshot.
  std::map<wf::editor::ObjectId, wf::editor::SceneObject>
      objects;
  wf::editor::SceneObject hero;
  hero.id = wf::editor::ObjectId{7, 1};
  hero.name = "Hero";
  wf::editor::SceneObject sky;
  sky.id = wf::editor::ObjectId{7, 2};
  sky.name = "Sky";
  sky.hidden = true;
  objects[hero.id] = hero;
  objects[sky.id] = sky;

  sel54::SelectionState selection;
  check(sel54::set_selection(selection, {hero.id}).empty(),
        "selection set");
  sel54::SelectionDetailsLink link;
  const sel54::DetailsRefresh single =
      link.refresh(selection, objects, 3);
  check(single.ok() && !single.rows.empty() &&
            single.primary_name == "Hero",
        "single selection refresh rows");
  p76::DrawResult result;
  frame([&] {
    result = p76::draw_details(title.c_str(), single, true,
                               false);
  });
  const p76::FrameStats stats = frame([&] {
    result = p76::draw_details(title.c_str(), single, true,
                               false);
  });
  check(result.visible &&
            result.rows_shown == single.rows.size(),
        "details draws every refresh row");
  check(stats.vertices > 500 && stats.draw_commands > 0,
        "details submits real geometry");

  // Multi-selection: differing fields are <mixed>.
  check(sel54::set_selection(selection, {hero.id, sky.id})
            .empty(),
        "multi selection set");
  const sel54::DetailsRefresh multi =
      link.refresh(selection, objects, 3);
  check(multi.ok() && multi.mixed_values,
        "multi selection has mixed values");
  frame([&] {
    result = p76::draw_details(title.c_str(), multi, false,
                               false);
  });
  check(result.rows_shown == multi.rows.size() &&
            result.rows_shown > 0,
        "details draws mixed rows");

  // Empty selection and stale selection states.
  check(sel54::clear_selection(selection).empty(),
        "selection cleared");
  const sel54::DetailsRefresh empty =
      link.refresh(selection, objects, 3);
  const p76::FrameStats empty_stats = frame([&] {
    result = p76::draw_details(title.c_str(), empty, false,
                               false);
  });
  check(result.rows_shown == 0 && empty_stats.vertices > 100,
        "empty selection draws empty state");
  check(sel54::set_selection(
            selection, {wf::editor::ObjectId{7, 99}})
            .empty(),
        "stale selection set");
  const sel54::DetailsRefresh stale =
      link.refresh(selection, objects, 3);
  check(!stale.ok() &&
            contains(stale.error, "SelectionStaleObjectDeleted"),
        "stale selection refused by name");
  const p76::FrameStats stale_stats = frame([&] {
    result = p76::draw_details(title.c_str(), stale, false,
                               false);
  });
  check(result.rows_shown == 0 && stale_stats.vertices > 100,
        "stale details draws refusal, no rows");
}

void test_content(const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "content_import");
  const std::vector<shell::ContentEntry> entries = {
      {"meshes/hero.glb", shell::AssetKind2::Mesh, 4096,
       true},
      {"meshes/sky.obj", shell::AssetKind2::Mesh, 2048,
       false},
      {"scripts/door.aicl", shell::AssetKind2::Script, 512,
       true},
      {"readme.txt", shell::AssetKind2::Other, 128, false},
  };
  p76::ContentState state;
  p76::ContentResult result;
  frame([&] {
    result = p76::draw_content_browser(title.c_str(), &state,
                                       entries);
  });
  const p76::FrameStats stats = frame([&] {
    result = p76::draw_content_browser(title.c_str(), &state,
                                       entries);
  });
  // Root: two subfolders + readme.txt.
  check(result.draw.visible && result.draw.rows_shown == 3,
        "content root draws subfolders plus root file");
  check(stats.vertices > 500 && stats.draw_commands > 0,
        "content submits real geometry");

  state.folder = "meshes";
  frame([&] {
    result = p76::draw_content_browser(title.c_str(), &state,
                                       entries);
  });
  check(result.draw.rows_shown == 2,
        "content folder draws its two meshes");

  std::strncpy(state.search, "door",
               sizeof(state.search) - 1);
  frame([&] {
    result = p76::draw_content_browser(title.c_str(), &state,
                                       entries);
  });
  check(result.draw.rows_shown == 1,
        "content search narrows across folders");
  state.search[0] = '\0';
  state.folder.clear();
  state.kind_filter = 4;  // Script
  frame([&] {
    result = p76::draw_content_browser(title.c_str(), &state,
                                       entries);
  });
  // No Script entry at root; the two subfolder rows
  // still draw so navigation stays available.
  check(result.draw.rows_shown == 2,
        "kind filter scopes entries to current folder");

  const std::vector<shell::ContentEntry> none;
  const p76::FrameStats empty_stats = frame([&] {
    result = p76::draw_content_browser(title.c_str(), &state,
                                       none);
  });
  check(result.draw.rows_shown == 0 &&
            empty_stats.vertices > 100,
        "empty content draws empty state");
  p76::ContentResult null_result =
      p76::draw_content_browser(title.c_str(), nullptr,
                                entries);
  check(contains(null_result.draw.error, "NullRefused"),
        "content null state refused by name");
}

void test_console(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "console_log");
  con58::ConsoleLog log(64);
  check(log.push(wf::LogLevel::Info, "editor",
                 "project opened")
            .ok(),
        "console push info");
  check(log.push(wf::LogLevel::Warn, "render",
                 "viewport resized")
            .ok(),
        "console push warn");
  check(log.push(wf::LogLevel::Error, "render",
                 "shader compile failed")
            .ok(),
        "console push error");
  check(!log.push(wf::LogLevel::Info, "editor",
                  "api_key leaked")
             .ok(),
        "console refuses sensitive entry at the door");
  check(log.size() == 3 && log.rejected_count() == 1,
        "console ring holds three, rejected one");

  p76::ConsoleState state;
  p76::DrawResult result;
  frame([&] {
    result = p76::draw_console(title.c_str(), &state, &log);
  });
  const p76::FrameStats stats = frame([&] {
    result = p76::draw_console(title.c_str(), &state, &log);
  });
  check(result.visible && result.rows_shown == 3,
        "console draws all entries");
  check(stats.vertices > 500 && stats.draw_commands > 0,
        "console submits real geometry");

  state.min_level = static_cast<int>(wf::LogLevel::Warn);
  frame([&] {
    result = p76::draw_console(title.c_str(), &state, &log);
  });
  check(result.rows_shown == 2,
        "console level filter keeps warn and error");
  state.min_level = 0;
  std::strncpy(state.search, "shader",
               sizeof(state.search) - 1);
  frame([&] {
    result = p76::draw_console(title.c_str(), &state, &log);
  });
  check(result.rows_shown == 1,
        "console search narrows to one entry");
  state.search[0] = '\0';

  log.clear();
  const p76::FrameStats empty_stats = frame([&] {
    result = p76::draw_console(title.c_str(), &state, &log);
  });
  check(result.rows_shown == 0 && empty_stats.vertices > 100,
        "empty console draws empty state");
  p76::DrawResult null_result =
      p76::draw_console(title.c_str(), nullptr, &log);
  check(contains(null_result.error, "NullRefused"),
        "console null state refused by name");
}

void test_sequencer(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "sequencer");
  seq56::SequencerPanel panel(10.0, 30.0);
  seq56::PanelTrack camera;
  camera.id = 1;
  camera.kind = seq56::TrackKind::Camera;
  camera.name = "Camera";
  check(panel.add_track(camera).empty(), "add camera track");
  seq56::PanelTrack audio;
  audio.id = 2;
  audio.kind = seq56::TrackKind::AudioEvent;
  audio.name = "Audio";
  check(panel.add_track(audio).empty(), "add audio track");
  seq56::PanelClip shot;
  shot.id = 11;
  shot.track_id = 1;
  shot.clip.name = "OpeningShot";
  shot.clip.kind = seq56::TrackKind::Camera;
  shot.clip.start_s = 1.0;
  shot.clip.end_s = 6.0;
  shot.clip.channels["fov_deg"] = {
      seq56::SeqKey{0.0, 50.0, 0.0, 0.0, seq56::Ease::Linear},
      seq56::SeqKey{5.0, 35.0, 0.0, 0.0, seq56::Ease::Linear}};
  check(panel.add_clip(shot).empty(), "add camera clip");
  seq56::PanelClip cue;
  cue.id = 12;
  cue.track_id = 2;
  cue.clip.name = "Cue";
  cue.clip.kind = seq56::TrackKind::AudioEvent;
  cue.clip.start_s = 2.0;
  cue.clip.end_s = 3.0;
  cue.clip.events = {seq56::SeqEvent{0.5, 0.25, "door_open"}};
  check(panel.add_clip(cue).empty(), "add audio clip");
  check(panel.seek(2.5).ok(), "seek playhead");

  p76::SequencerState state;
  state.selected_clip = 11;
  p76::DrawResult result;
  frame([&] {
    result = p76::draw_sequencer(title.c_str(), &state,
                                 &panel);
  });
  const p76::FrameStats stats = frame([&] {
    result = p76::draw_sequencer(title.c_str(), &state,
                                 &panel);
  });
  check(result.visible && result.rows_shown == 2,
        "sequencer draws both clips");
  check(stats.vertices > 500 && stats.draw_commands > 0,
        "sequencer submits real geometry");

  // Transport through the panel API moves the playhead
  // the next frame draws.
  check(panel.play().empty() && panel.playing(),
        "sequencer play");
  const seq56::AdvanceResult advanced = panel.advance(1.0);
  check(advanced.ok() && panel.playhead_s() == 3.5,
        "sequencer advance moves playhead");
  check(panel.pause().empty() && !panel.playing(),
        "sequencer pause");
  frame([&] {
    result = p76::draw_sequencer(title.c_str(), &state,
                                 &panel);
  });
  check(result.rows_shown == 2,
        "sequencer redraws after transport");

  // Empty panel: transport + empty state, no clips.
  seq56::SequencerPanel empty_panel;
  const p76::FrameStats empty_stats = frame([&] {
    result = p76::draw_sequencer(title.c_str(), &state,
                                 &empty_panel);
  });
  check(result.rows_shown == 0 && empty_stats.vertices > 100,
        "empty sequencer draws empty state");
  p76::DrawResult null_result =
      p76::draw_sequencer(title.c_str(), nullptr, &panel);
  check(contains(null_result.error, "NullRefused"),
        "sequencer null state refused by name");
}

void test_combined_frame(const reg::PanelRegistry& registry) {
  // All five in one frame, each in its own window:
  // geometry exceeds any single panel and every draw
  // reports visible with rows.
  p76::OutlinerState outliner_state;
  const std::vector<shell::OutlinerNode> nodes =
      sample_nodes();
  sel54::DetailsRefresh refresh;
  refresh.primary_name = "Hero";
  refresh.selected_count = 1;
  refresh.rows = {{"Actor", "Name", shell::PropertyType::String,
                   "Hero", true}};
  const std::vector<shell::ContentEntry> entries = {
      {"meshes/hero.glb", shell::AssetKind2::Mesh, 4096,
       true}};
  con58::ConsoleLog log(64);
  log.push(wf::LogLevel::Info, "editor", "frame check");
  seq56::SequencerPanel panel(10.0, 30.0);
  p76::ContentState content_state;
  p76::ConsoleState console_state;
  p76::SequencerState sequencer_state;
  int visible_panels = 0;
  std::size_t total_rows = 0;
  const auto draw_all = [&] {
    ImGuiIO& io = ImGui::GetIO();
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    const auto place = [](float x, float y) {
      ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
      ImGui::SetNextWindowSize(ImVec2(400.0f, 300.0f),
                               ImGuiCond_Always);
    };
    visible_panels = 0;
    total_rows = 0;
    place(0.0f, 0.0f);
    const p76::OutlinerResult outliner = p76::draw_outliner(
        title_of(registry, "selection_details").c_str(),
        &outliner_state, nodes, {2});
    visible_panels += outliner.draw.visible ? 1 : 0;
    total_rows += outliner.draw.rows_shown;
    place(410.0f, 0.0f);
    const p76::DrawResult details = p76::draw_details(
        title_of(registry, "details_writeback").c_str(),
        refresh, true, true);
    visible_panels += details.visible ? 1 : 0;
    total_rows += details.rows_shown;
    place(820.0f, 0.0f);
    const p76::ContentResult content =
        p76::draw_content_browser(
            title_of(registry, "content_import").c_str(),
            &content_state, entries);
    visible_panels += content.draw.visible ? 1 : 0;
    total_rows += content.draw.rows_shown;
    place(0.0f, 310.0f);
    const p76::DrawResult console = p76::draw_console(
        title_of(registry, "console_log").c_str(),
        &console_state, &log);
    visible_panels += console.visible ? 1 : 0;
    total_rows += console.rows_shown;
    place(410.0f, 310.0f);
    const p76::DrawResult sequencer = p76::draw_sequencer(
        title_of(registry, "sequencer").c_str(),
        &sequencer_state, &panel);
    visible_panels += sequencer.visible ? 1 : 0;
    total_rows += sequencer.rows_shown;
    ImGui::Render();
    return p76::collect_frame_stats();
  };
  draw_all();
  const p76::FrameStats stats = draw_all();
  check(visible_panels == 5, "combined frame shows five");
  check(total_rows >= 8, "combined frame draws rows");
  check(stats.draw_lists >= 5 && stats.vertices > 2000 &&
            stats.draw_commands >= 5,
        "combined frame submits five windows of geometry");
  check(!stats.window_open,
        "headless frame opens no real window");
}

}  // namespace

int main() {
  const reg::PanelRegistry registry =
      reg::default_registry();
  test_registry_counts();

  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.DisplaySize = ImVec2(1280.0f, 800.0f);
  unsigned char* pixels = nullptr;
  int tex_w = 0;
  int tex_h = 0;
  io.Fonts->GetTexDataAsAlpha8(&pixels, &tex_w, &tex_h);
  check(pixels != nullptr && tex_w > 0 && tex_h > 0,
        "headless font atlas built");

  test_outliner(registry);
  test_details(registry);
  test_content(registry);
  test_console(registry);
  test_sequencer(registry);
  test_combined_frame(registry);

  ImGui::DestroyContext();
  std::printf("editor76 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
