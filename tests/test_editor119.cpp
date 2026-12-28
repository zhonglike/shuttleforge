// 119th cut B group: recent-list ini persistence
// host wiring (editor_recent119.h over the 118th
// cut's recent files / project browser panel,
// registered 68th and mounted in EditorApp).
// Covers:
//   - fifth versioned ini sibling path policy:
//     shuttleforge_editor_recent.v1.ini under the
//     opt-in host directory, version gate and
//     directory refusals by name (dotdot /
//     backslash / looks-like-file), trailing slash
//     normalised;
//   - ini body is the 118 strict serialization:
//     round-trip byte-canonical (pinned / missing
//     / space-escaped paths), malformed bodies
//     refused by name with the target untouched
//     (empty, carriage return, version mismatch,
//     bad header, unknown kind, duplicate path,
//     over capacity, blank line, bad escape);
//   - startup four-state decision mirroring the
//     layout/theme/settings siblings: Disabled /
//     SeedDefault / LoadExisting / RefusedNamed,
//     malformed file named + preserved, prepare-
//     save only on a clean seed/load (disabled /
//     refused never produce a write, no silent
//     overwrite), save text re-parsed before it
//     may land;
//   - real-file lifecycle over a temp fixture
//     through the same fs::write_text_file_atomic
//     EditorApp uses: seed write, reload restores,
//     record write, reload sees it, malformed file
//     byte-identical after a refused startup;
//   - session merge at startup (project opened
//     before init): pins union, missing marks
//     honoured, capacity-pinned refusal
//     transactional with the restored list kept;
//   - describe/footer persistence surface:
//     persisted=true only on seed/load, decision
//     named, no host directory printed;
//   - headless whole-window en + zh frames
//     CPU-rasterized to PNG evidence (restored
//     list open, pinned + missing rows, browser
//     listing, persisted footer), injected row
//     click reports the open request.
// Fixture paths are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO only);
// EditorApp::frame needs an RHI device, so the
// evidence mirrors the chrome around the real
// panel body (editor_app.cpp is syntax-checked
// separately; its init/record/pin/shutdown host
// wiring drives exactly the decision/prepare/
// atomic-write path exercised here). Persistence
// is opt-in: disabled runs write no file. A3
// unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext, core
// filesystem and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Wshadow -Werror
//   tests/test_editor119.cpp
//   src/editor/ui_context.cpp
//   src/core/filesystem.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance119-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/core/filesystem.h"
#include "weftforge/editor/editor_recent119.h"
#include "weftforge/editor/editor_settings111.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/ui_context.h"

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

namespace rc = wf::editor::recent118;
namespace rc119 = wf::editor::recent119;
namespace s110 = wf::editor::settings110;
namespace s111 = wf::editor::settings111;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;
using Decision = rc119::RecentStartupDecision119;

rc::RecentList118 fixture_list() {
  rc::RecentList118 list;
  (void)rc::record_recent118(&list, "projects/beta",
                             rc::EntryKind118::Project, 100);
  (void)rc::record_recent118(
      &list, "projects/alpha/scenes/main.wfscene",
      rc::EntryKind118::Scene, 300);
  (void)rc::record_recent118(&list, "projects/alpha",
                             rc::EntryKind118::Project, 200);
  (void)rc::record_recent118(&list, "projects/gone",
                             rc::EntryKind118::Project, 50);
  (void)rc::set_pinned118(&list, "projects/alpha", true);
  (void)rc::refresh_missing118(
      &list, [](const std::string& path) {
        return path != "projects/gone";
      });
  return list;
}

rc::ProjectBrowser118 fixture_browser() {
  std::vector<rc::ProjectFile118> listing;
  const char* paths[] = {"notes.txt",
                         "assets/textures/ground.png",
                         "scripts/intro.wfscript",
                         "project.wfproj",
                         "scenes/main.wfscene",
                         "scenes/level2.wfscene",
                         "assets/meshes/rock.glb"};
  for (const char* path : paths) {
    rc::ProjectFile118 file;
    file.rel_path = path;
    file.size_bytes = 128;
    listing.push_back(file);
  }
  return rc::browse_project118("projects/alpha", listing);
}

std::string fixture_text() {
  std::string text;
  (void)rc119::serialize_recent_ini119(fixture_list(),
                                       &text);
  return text;
}

void test_path_policy() {
  check(rc119::recent_ini_filename119(1) ==
            "shuttleforge_editor_recent.v1.ini" &&
            rc119::kRecentIniVersion == 1,
        "ini filename versioned sibling");
  const rc119::RecentIniPath119 path =
      rc119::recent_ini_path119("work119");
  check(path.ok() &&
            path.path ==
                "work119/shuttleforge_editor_recent.v1.ini",
        "ini path under opt-in directory");
  check(rc119::recent_ini_path119("work119/").path ==
            path.path,
        "ini path trailing slash normalised");
  check(rc119::recent_ini_path119("").path ==
            "shuttleforge_editor_recent.v1.ini",
        "ini path empty directory is cwd sibling");
  check(contains(rc119::recent_ini_path119("work119", 2)
                     .error,
                 "RecentIniVersionMismatch"),
        "ini config version mismatch refused named");
  check(contains(rc119::recent_ini_path119("work119/../x")
                     .error,
                 "DirectoryRefused"),
        "ini directory dotdot refused named");
  check(rc119::recent_ini_path119("work119\\x").path ==
            "work119/x/shuttleforge_editor_recent.v1.ini",
        "ini directory native separators folded");
  check(contains(rc119::recent_ini_path119("..\\x").error,
                 "DirectoryRefused"),
        "ini directory backslash dotdot refused named");
  check(contains(rc119::recent_ini_path119("recent.ini")
                     .error,
                 "DirectoryRefused"),
        "ini directory looks-like-file refused named");
  check(rc119::kRecentPersistenceWired &&
            !rc119::kRealWindowVerified &&
            !rc119::kRealClickVerified &&
            !rc119::kGpuUploadVerified &&
            !rc119::kA3Authorized,
        "119 flags wired real window click gpu not verified");
}

void test_serialize_parse() {
  rc::RecentList118 list = fixture_list();
  (void)rc::record_recent118(&list, "projects/my proj",
                             rc::EntryKind118::Project, 400);
  std::string text;
  check(rc119::serialize_recent_ini119(list, &text)
                .empty() &&
            text.compare(0, 38,
                         "shuttleforge-recent118 v1 "
                         "capacity=24\n") == 0 &&
            contains(text, "projects/my%20proj"),
        "ini serialize header space escaped");
  rc::RecentList118 parsed;
  check(rc119::parse_recent_ini119(text, &parsed).empty() &&
            parsed == list,
        "ini parse round trip equal");
  std::string reserialized;
  check(rc119::serialize_recent_ini119(parsed,
                                       &reserialized)
                .empty() &&
            reserialized == text,
        "ini reserialize byte canonical");
  check(contains(rc119::serialize_recent_ini119(list,
                                                nullptr),
                 "NullTarget"),
        "ini serialize null target refused");
  rc::RecentList118 invalid;
  invalid.capacity = 0;
  std::string untouched = "keep";
  check(!rc119::serialize_recent_ini119(invalid,
                                        &untouched)
             .empty() &&
            untouched == "keep",
        "ini serialize invalid list refused untouched");

  // Malformed bodies: named refusal, target kept.
  const rc::RecentList118 sentinel = fixture_list();
  const auto refused = [&](const std::string& body,
                           const char* needle,
                           const char* what) {
    rc::RecentList118 target = sentinel;
    const std::string error =
        rc119::parse_recent_ini119(body, &target);
    check(!error.empty() && contains(error, needle) &&
              target == sentinel,
          what);
  };
  refused("", "EmptyDocumentRefused",
          "ini empty body refused untouched");
  refused("shuttleforge-recent118 v1 capacity=24\r\n",
          "carriage_return",
          "ini carriage return refused untouched");
  refused("shuttleforge-recent118 v2 capacity=24\n",
          "RecentIniVersionMismatch",
          "ini version mismatch refused untouched");
  refused("not-a-recent-file\n", "BadHeaderRefused",
          "ini bad header refused untouched");
  refused("shuttleforge-recent118 v1 capacity=24\n"
          "entry kind=bogus pinned=0 missing=0 ts=1 "
          "path=projects/alpha\n",
          "UnknownKindRefused",
          "ini unknown kind refused untouched");
  refused("shuttleforge-recent118 v1 capacity=24\n"
          "entry kind=project pinned=0 missing=0 ts=1 "
          "path=projects/alpha\n"
          "entry kind=project pinned=0 missing=0 ts=2 "
          "path=projects/alpha\n",
          "DuplicatePathRefused",
          "ini duplicate path refused untouched");
  refused("shuttleforge-recent118 v1 capacity=1\n"
          "entry kind=project pinned=0 missing=0 ts=1 "
          "path=projects/alpha\n"
          "entry kind=project pinned=0 missing=0 ts=2 "
          "path=projects/beta\n",
          "OverCapacityRefused",
          "ini over capacity refused untouched");
  refused("shuttleforge-recent118 v1 capacity=24\n\n",
          "BlankLineRefused",
          "ini blank line refused untouched");
  refused("shuttleforge-recent118 v1 capacity=24\n"
          "entry kind=project pinned=0 missing=0 ts=1 "
          "path=projects/%zz\n",
          "BadEscapeRefused",
          "ini bad escape refused untouched");
  refused("shuttleforge-recent118 v1 capacity=24\n"
          "entry kind=project pinned=0 missing=0 ts=1 "
          "path=projects//alpha\n",
          "PathNotNormalizedRefused",
          "ini unnormalized path refused untouched");
}

void test_four_state() {
  const std::string good = fixture_text();
  const std::string bad =
      "shuttleforge-recent118 v1 capacity=24\n"
      "entry kind=bogus pinned=0 missing=0 ts=1 "
      "path=projects/alpha\n";

  // Disabled: host did not opt in; even a
  // malformed existing text is not read into a
  // decision, nothing may write.
  const rc119::RecentStartup119 disabled =
      rc119::decide_recent_startup119(false, "work119",
                                      bad);
  check(disabled.decision == Decision::Disabled &&
            !disabled.persistence_active() &&
            disabled.path.empty() &&
            disabled.list.entries.empty() &&
            contains(disabled.status, "RecentIniDisabled"),
        "startup disabled session only");
  const rc119::RecentSave119 disabled_save =
      rc119::prepare_recent_save119(disabled,
                                    fixture_list());
  check(!disabled_save.ok() &&
            contains(disabled_save.error,
                     "RecentIniSaveRefused") &&
            contains(disabled_save.error,
                     "decision=disabled") &&
            contains(disabled_save.error,
                     "no_silent_overwrite"),
        "disabled prepare save refused named");

  // SeedDefault: enabled, no file yet.
  const rc119::RecentStartup119 seed =
      rc119::decide_recent_startup119(true, "work119",
                                      std::nullopt);
  check(seed.decision == Decision::SeedDefault &&
            seed.persistence_active() &&
            seed.path ==
                "work119/shuttleforge_editor_recent.v1.ini" &&
            seed.list.entries.empty() &&
            contains(seed.status, "RecentIniSeedDefault"),
        "startup seed default empty list");
  const rc119::RecentSave119 seed_save =
      rc119::prepare_recent_save119(seed, fixture_list());
  check(seed_save.ok() && seed_save.path == seed.path &&
            seed_save.text == good,
        "seed prepare save canonical text");

  // LoadExisting: enabled, file parsed, restored.
  const rc119::RecentStartup119 loaded =
      rc119::decide_recent_startup119(true, "work119",
                                      good);
  check(loaded.decision == Decision::LoadExisting &&
            loaded.persistence_active() &&
            loaded.list == fixture_list() &&
            contains(loaded.status, "RecentIniLoaded") &&
            contains(loaded.status, "recent=4") &&
            contains(loaded.status, "pinned=1") &&
            contains(loaded.status, "missing=1"),
        "startup load existing restores list");
  check(rc119::prepare_recent_save119(loaded, loaded.list)
                .text == good,
        "load prepare save round trips file bytes");

  // RefusedNamed: malformed body and bad
  // directory; empty session list, named status,
  // no write may be prepared.
  const rc119::RecentStartup119 refused =
      rc119::decide_recent_startup119(true, "work119",
                                      bad);
  check(refused.decision == Decision::RefusedNamed &&
            !refused.persistence_active() &&
            refused.list.entries.empty() &&
            contains(refused.status, "UnknownKindRefused") &&
            contains(refused.status,
                     "recent_persistence_disabled") &&
            contains(refused.status, "file_preserved"),
        "startup malformed refused named preserved");
  const rc119::RecentSave119 refused_save =
      rc119::prepare_recent_save119(refused,
                                    fixture_list());
  check(!refused_save.ok() &&
            contains(refused_save.error,
                     "decision=refused_named") &&
            contains(refused_save.error,
                     "no_silent_overwrite") &&
            refused_save.text.empty(),
        "refused prepare save never overwrites");
  const rc119::RecentStartup119 bad_dir =
      rc119::decide_recent_startup119(true, "work119/../x",
                                      std::nullopt);
  check(bad_dir.decision == Decision::RefusedNamed &&
            contains(bad_dir.status, "DirectoryRefused") &&
            contains(bad_dir.status, "file_preserved"),
        "startup bad directory refused named");
  const rc119::RecentStartup119 empty_file =
      rc119::decide_recent_startup119(
          true, "work119", std::string());
  check(empty_file.decision == Decision::RefusedNamed &&
            contains(empty_file.status,
                     "EmptyDocumentRefused"),
        "startup empty file refused not seeded over");

  check(std::string(rc119::recent_startup_decision_name119(
            Decision::Disabled)) == "disabled" &&
            std::string(
                rc119::recent_startup_decision_name119(
                    Decision::SeedDefault)) ==
                "seed_default" &&
            std::string(
                rc119::recent_startup_decision_name119(
                    Decision::LoadExisting)) ==
                "load_existing" &&
            std::string(
                rc119::recent_startup_decision_name119(
                    Decision::RefusedNamed)) ==
                "refused_named",
        "startup decision names four states");

  // Invalid list cannot be prepared even on a
  // clean startup.
  rc::RecentList118 invalid;
  invalid.capacity = 0;
  check(!rc119::prepare_recent_save119(seed, invalid)
             .ok(),
        "prepare save invalid list refused");
}

std::string read_bytes(const std::filesystem::path& path) {
  std::ifstream in(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(in),
                     std::istreambuf_iterator<char>());
}

void test_real_file_lifecycle() {
  namespace fs = std::filesystem;
  const fs::path dir =
      fs::temp_directory_path() / "wf_recent119_fixture";
  std::error_code ec;
  fs::remove_all(dir, ec);
  fs::create_directories(dir, ec);
  const std::string directory = dir.generic_string();

  // Host flow, mirroring EditorApp::init: decide
  // from what is on disk (nothing yet -> seed),
  // record, prepare + atomic write.
  const auto host_decide = [&]() {
    std::optional<std::string> existing;
    const rc119::RecentIniPath119 path =
        rc119::recent_ini_path119(directory);
    if (path.ok() && wf::fs::file_exists(path.path)) {
      auto text = wf::fs::read_text_file(path.path);
      check(text.ok(), "host read existing ini");
      if (text.ok()) existing = text.value();
    }
    return rc119::decide_recent_startup119(
        true, directory, existing);
  };
  const auto host_write =
      [&](const rc119::RecentStartup119& startup,
          const rc::RecentList118& list) {
        const rc119::RecentSave119 save =
            rc119::prepare_recent_save119(startup, list);
        check(save.ok(), "host prepare save ok");
        if (!save.ok()) return;
        check(wf::fs::write_text_file_atomic(save.path,
                                             save.text)
                  .ok(),
              "host atomic write ok");
      };

  rc119::RecentStartup119 startup = host_decide();
  check(startup.decision == Decision::SeedDefault,
        "file lifecycle seed on empty directory");
  rc::RecentList118 list = startup.list;
  (void)rc::record_recent118(&list, "projects/alpha",
                             rc::EntryKind118::Project,
                             200);
  (void)rc::set_pinned118(&list, "projects/alpha", true);
  host_write(startup, list);  // record write
  check(read_bytes(dir /
                   "shuttleforge_editor_recent.v1.ini")
            .find("projects/alpha") != std::string::npos,
        "file lifecycle record landed on disk");

  // Restart: restored, pin intact.
  startup = host_decide();
  check(startup.decision == Decision::LoadExisting &&
            startup.list.entries.size() == 1 &&
            startup.list.entries[0].pinned,
        "file lifecycle restart restores pinned entry");
  list = startup.list;
  (void)rc::record_recent118(&list, "projects/beta",
                             rc::EntryKind118::Project,
                             300);
  host_write(startup, list);  // record write
  startup = host_decide();
  check(startup.decision == Decision::LoadExisting &&
            startup.list.entries.size() == 2 &&
            startup.list.entries[0].path ==
                "projects/alpha",
        "file lifecycle second record restored pinned first");

  // Malformed file: refused startup, prepare
  // refuses, bytes byte-identical afterwards.
  const fs::path ini =
      dir / "shuttleforge_editor_recent.v1.ini";
  const std::string malformed =
      "shuttleforge-recent118 v1 capacity=24\n"
      "entry kind=bogus pinned=0 missing=0 ts=1 "
      "path=projects/alpha\n";
  check(wf::fs::write_text_file_atomic(
            ini.generic_string(), malformed)
            .ok(),
        "file lifecycle malformed fixture written");
  startup = host_decide();
  check(startup.decision == Decision::RefusedNamed &&
            startup.list.entries.empty(),
        "file lifecycle malformed refused empty session");
  const rc119::RecentSave119 save =
      rc119::prepare_recent_save119(startup,
                                    fixture_list());
  check(!save.ok() && read_bytes(ini) == malformed,
        "file lifecycle malformed preserved byte identical");
  std::printf(
      "EVIDENCE lifecycle seed->record->load->record->load "
      "malformed_preserved=true decision=%s\n",
      rc119::recent_startup_decision_name119(
          startup.decision));
  fs::remove_all(dir, ec);
}

void test_merge() {
  rc::RecentList118 base = fixture_list();
  rc::RecentList118 overlay;
  (void)rc::record_recent118(&overlay, "projects/gone",
                             rc::EntryKind118::Project,
                             500);
  (void)rc::record_recent118(&overlay, "projects/delta",
                             rc::EntryKind118::Project,
                             600);
  (void)rc::set_pinned118(&overlay, "projects/delta",
                          true);
  (void)rc::refresh_missing118(
      &overlay, [](const std::string& path) {
        return path != "projects/delta";
      });
  const rc119::MergeResult119 merged =
      rc119::merge_recent119(&base, overlay);
  check(merged.ok() && merged.merged == 2 &&
            base.entries.size() == 5,
        "merge folds session entries over restored");
  bool gone_ok = false;
  bool delta_ok = false;
  for (const rc::RecentEntry118& entry : base.entries) {
    if (entry.path == "projects/gone")
      gone_ok = !entry.missing &&
                entry.last_opened_unix == 500;
    if (entry.path == "projects/delta")
      delta_ok = entry.pinned && entry.missing;
  }
  check(gone_ok && delta_ok &&
            rc::pinned_count118(base) == 2,
        "merge missing cleared for held kept for new pin union");

  // Capacity-pinned refusal is transactional.
  rc::RecentList118 small;
  small.capacity = 1;
  (void)rc::record_recent118(&small, "projects/alpha",
                             rc::EntryKind118::Project,
                             100);
  (void)rc::set_pinned118(&small, "projects/alpha", true);
  const rc::RecentList118 before = small;
  rc::RecentList118 other;
  (void)rc::record_recent118(&other, "projects/beta",
                             rc::EntryKind118::Project,
                             200);
  const rc119::MergeResult119 refused =
      rc119::merge_recent119(&small, other);
  check(!refused.ok() &&
            contains(refused.error,
                     "CapacityPinnedRefused") &&
            small == before,
        "merge capacity pinned refused restored kept");
  check(contains(rc119::merge_recent119(nullptr, other)
                     .error,
                 "NullTarget"),
        "merge null base refused named");
}

void test_describe_footer() {
  const rc::RecentList118 list = fixture_list();
  const rc::ProjectBrowser118 browser = fixture_browser();
  const rc119::RecentStartup119 loaded =
      rc119::decide_recent_startup119(true, "work119",
                                      fixture_text());
  const std::string describe =
      rc119::describe119(list, browser, loaded);
  check(contains(describe, "Recent119 panels=68") &&
            contains(describe, "stubs=0") &&
            contains(describe, "recent=4") &&
            contains(describe, "persisted=true") &&
            contains(describe, "decision=load_existing") &&
            contains(describe,
                     "ini_file=shuttleforge_editor_"
                     "recent.v1.ini") &&
            contains(describe, "real_window=NOT_VERIFIED") &&
            contains(describe, "real_click=NOT_VERIFIED") &&
            contains(describe, "gpu_upload=NOT_VERIFIED") &&
            contains(describe,
                     "a3_online_authorized=false") &&
            !contains(describe, "work119"),
        "describe persisted true no host directory printed");
  const rc119::RecentStartup119 disabled =
      rc119::decide_recent_startup119(false, "work119",
                                      std::nullopt);
  check(contains(rc119::describe119(list, browser,
                                    disabled),
                 "persisted=false") &&
            contains(rc119::footer119(disabled),
                     "persisted=false decision=disabled"),
        "describe footer disabled persisted false");
  check(contains(rc119::footer119(loaded),
                 "persisted=true decision=load_existing") &&
            rc119::copy119(i18n::Language::ZhCn, loaded)
                    .footer == rc119::footer119(loaded),
        "footer zh copy carries persistence decision");
  check(rc::app_registry118().panels.size() == 68 &&
            rc::stub_remaining118(rc::app_registry118()) ==
                0,
        "registry stays 68 stubs 0");
  std::printf("EVIDENCE %s\n", describe.c_str());
}

// CPU rasterizer over draw data sampling the
// atlas RGBA alpha (cut-110/113/118 route).
std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height) {
  std::vector<std::uint8_t> image(
      static_cast<std::size_t>(width) *
          static_cast<std::size_t>(height) * 4,
      255);
  for (std::size_t i = 0; i + 3 < image.size(); i += 4) {
    image[i] = bg.r;
    image[i + 1] = bg.g;
    image[i + 2] = bg.b;
    image[i + 3] = 255;
  }
  const ImDrawData* draw = ImGui::GetDrawData();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "raster draw data present");
  if (draw == nullptr) return image;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          width, static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          height, static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int e = 0; e + 2 < cmd.ElemCount; e += 3) {
        const ImDrawVert& a =
            list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + e]];
        const ImDrawVert& b = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 1]];
        const ImDrawVert& c = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 2]];
        const float area = (b.pos.x - a.pos.x) *
                               (c.pos.y - a.pos.y) -
                           (b.pos.y - a.pos.y) *
                               (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(
            clip_x0,
            static_cast<int>(std::floor(std::min(
                a.pos.x, std::min(b.pos.x, c.pos.x)))));
        const int x1 = std::min(
            clip_x1,
            static_cast<int>(std::ceil(std::max(
                a.pos.x, std::max(b.pos.x, c.pos.x)))));
        const int y0 = std::max(
            clip_y0,
            static_cast<int>(std::floor(std::min(
                a.pos.y, std::min(b.pos.y, c.pos.y)))));
        const int y1 = std::min(
            clip_y1,
            static_cast<int>(std::ceil(std::max(
                a.pos.y, std::max(b.pos.y, c.pos.y)))));
        for (int y = y0; y < y1; ++y) {
          for (int x = x0; x < x1; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 = ((b.pos.x - px) * (c.pos.y - py) -
                              (b.pos.y - py) * (c.pos.x - px)) /
                             area;
            const float w1 = ((c.pos.x - px) * (a.pos.y - py) -
                              (c.pos.y - py) * (a.pos.x - px)) /
                             area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * a.uv.x + w1 * b.uv.x +
                            w2 * c.uv.x;
            const float v = w0 * a.uv.y + w1 * b.uv.y +
                            w2 * c.uv.y;
            const int tx = std::clamp(
                static_cast<int>(u * static_cast<float>(atlas_w)),
                0, atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(atlas_h)),
                0, atlas_h - 1);
            const std::size_t texel =
                (static_cast<std::size_t>(ty) *
                     static_cast<std::size_t>(atlas_w) +
                 static_cast<std::size_t>(tx)) *
                4;
            const ImDrawVert* verts[3] = {&a, &b, &c};
            const float weights[3] = {w0, w1, w2};
            float src[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k) {
              const std::uint32_t col = verts[k]->col;
              src[0] += weights[k] *
                        static_cast<float>(col & 0xffu);
              src[1] += weights[k] *
                        static_cast<float>((col >> 8) & 0xffu);
              src[2] += weights[k] *
                        static_cast<float>((col >> 16) & 0xffu);
              src[3] += weights[k] *
                        static_cast<float>((col >> 24) & 0xffu);
            }
            const float alpha =
                (src[3] / 255.0f) *
                (static_cast<float>(atlas_rgba[texel + 3]) /
                 255.0f);
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float tex = static_cast<float>(
                  atlas_rgba[texel + static_cast<std::size_t>(ch)]);
              const float shaded = src[ch] * tex / 255.0f;
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(shaded * alpha + dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  return image;
}

std::size_t count_non_clear(const std::vector<std::uint8_t>& img,
                            const th::Color& bg) {
  std::size_t count = 0;
  for (std::size_t i = 0; i + 3 < img.size(); i += 4)
    if (img[i] != bg.r || img[i + 1] != bg.g ||
        img[i + 2] != bg.b)
      ++count;
  return count;
}

bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71,
                               13,  10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[static_cast<std::size_t>(i)] != sig[i])
      return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

void write_evidence_png(const std::string& dir,
                        const char* name,
                        const std::vector<std::uint8_t>& image,
                        int width, int height) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, 4, image.data(), width * 4);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) == static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 5000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 800;
  // The frame shows the startup-restored list:
  // decide LoadExisting over the serialized
  // fixture, exactly the EditorApp::init path.
  const rc119::RecentStartup119 startup =
      rc119::decide_recent_startup119(true, "work119",
                                      fixture_text());
  check(startup.decision == Decision::LoadExisting,
        "frame startup load existing");
  rc::RecentList118 list = startup.list;
  const rc::ProjectBrowser118 browser = fixture_browser();

  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0, "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
  };
  const auto render_whole =
      [&](const s110::EditorSettings110& settings,
          rc::WholeWindowProbe118* probe) {
        i18n::I18nState state = settings.language;
        const s111::LocalizedCopy111 copy =
            s111::build_localized_copy111(
                rc::app_i18n_table118(), &state);
        check(copy.ok(), "frame copy builds");
        ui.begin_frame({}, static_cast<std::uint32_t>(width),
                       static_cast<std::uint32_t>(height), 1.0f,
                       1.0f / 60.0f);
        const std::string error =
            rc119::render_whole_window119(
                &list, browser, settings, copy, startup,
                probe);
        ImDrawData* draw = ui.end_frame();
        check(draw != nullptr && draw->TotalVtxCount > 0,
              "frame draw data");
        return error;
      };

  // EN whole window, restored recent panel open.
  s110::EditorSettings110 en_settings =
      s111::default_app_settings111();
  check(s110::set_panel_visible110(&en_settings,
                                   "recent_projects", true,
                                   rc::app_registry118())
            .empty(),
        "en settings recent visible");
  rc::WholeWindowProbe118 en_probe;
  check(render_whole(en_settings, &en_probe).empty(),
        "en whole window renders");
  check(en_probe.menu_labels == 3 &&
            en_probe.panel_titles == 8 &&
            en_probe.view_menu_items == 68 &&
            en_probe.dock_seed_entries == 68 &&
            en_probe.recent.recent_rows == 4 &&
            en_probe.recent.pinned_rows == 1 &&
            en_probe.recent.missing_rows == 1 &&
            en_probe.recent.browser_rows == 7,
        "en probe menu titles rows browser");
  capture("recent119_en_whole.png");

  // Injected click on the pinned project row.
  const rc::RowRect118 first = en_probe.recent.row_rects.front();
  check(first.path == "projects/alpha", "first row pinned alpha");
  const float cx = (first.x0 + first.x1) * 0.5f;
  const float cy = (first.y0 + first.y1) * 0.5f;
  rc::WholeWindowProbe118 click_probe;
  for (int step = 0; step < 3; ++step) {
    std::vector<wf::WindowEvent> events;
    wf::WindowEvent move;
    move.type = wf::WindowEventType::MouseMoved;
    move.mouse_x = cx;
    move.mouse_y = cy;
    events.push_back(move);
    if (step == 1) {
      wf::WindowEvent press;
      press.type = wf::WindowEventType::MouseButtonPressed;
      press.button = wf::MouseButton::Left;
      press.mouse_x = cx;
      press.mouse_y = cy;
      events.push_back(press);
    }
    if (step == 2) {
      wf::WindowEvent release;
      release.type = wf::WindowEventType::MouseButtonReleased;
      release.button = wf::MouseButton::Left;
      release.mouse_x = cx;
      release.mouse_y = cy;
      events.push_back(release);
    }
    ui.begin_frame(events, static_cast<std::uint32_t>(width),
                   static_cast<std::uint32_t>(height), 1.0f,
                   1.0f / 60.0f);
    i18n::I18nState state = en_settings.language;
    const s111::LocalizedCopy111 copy =
        s111::build_localized_copy111(rc::app_i18n_table118(),
                                      &state);
    (void)rc119::render_whole_window119(
        &list, browser, en_settings, copy, startup,
        &click_probe);
    (void)ui.end_frame();
  }
  check(click_probe.recent.clicked &&
            click_probe.recent.clicked_path == "projects/alpha" &&
            click_probe.recent.clicked_kind ==
                rc::EntryKind118::Project &&
            !click_probe.recent.clicked_missing,
        "injected row click reports project open request");
  std::printf("EVIDENCE click path=%s kind=%s\n",
              click_probe.recent.clicked_path.c_str(),
              rc::kind_name118(click_probe.recent.clicked_kind));

  // ZH whole window, zh title + body, persisted
  // footer.
  s110::EditorSettings110 zh_settings = en_settings;
  check(s110::set_language110(&zh_settings,
                              i18n::Language::ZhCn,
                              rc::app_registry118())
            .empty(),
        "zh settings");
  rc::WholeWindowProbe118 zh_probe;
  check(render_whole(zh_settings, &zh_probe).empty(),
        "zh whole window renders");
  check(zh_probe.view_menu_items == 68 &&
            zh_probe.recent.recent_rows == 4 &&
            zh_probe.recent.pinned_rows == 1 &&
            zh_probe.recent.missing_rows == 1 &&
            zh_probe.recent.browser_rows == 7,
        "zh probe rows browser");
  capture("recent119_zh_whole.png");
  ui.shutdown();
}
}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance119-20261227";
  test_path_policy();
  test_serialize_parse();
  test_four_state();
  test_real_file_lifecycle();
  test_merge();
  test_describe_footer();
  test_frames(dir);
  std::printf("editor119 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
