// M8-M11 advance twelfth-cut tests (2026-12-25): M10
// dissolve-frame presentation offset over AvAlignSim,
// AICL merged editor panel data layer (package console +
// script console, selection/filter/error jump), M11 QEM
// LOD over a real glTF-parsed synthetic mesh with glb
// export round-trip (formal_assets_present stays 0).
// CPU software layer only; real GPU / vsync / audio
// device NOT_VERIFIED, carrier 0/4, template 0/7,
// READY NONE.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "weftforge/framework/aicl_package.h"
#include "weftforge/render/m8_m11_advance12.h"

using namespace wf::framework;
using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

DissolveDocument doc_ab() {
  DissolveDocument doc;
  CameraCut hard0;
  hard0.at_s = 0.0;
  hard0.shot = "saltflat_wide";
  hard0.transition = CutTransition::Hard;
  doc.cuts = {hard0};
  CameraCut dis;
  dis.at_s = 2.0;
  dis.shot = "beach_anchor";
  dis.transition = CutTransition::Dissolve;
  dis.dissolve_s = 1.0;
  doc.cuts.push_back(dis);
  CameraCut hard5;
  hard5.at_s = 5.0;
  hard5.shot = "diamond";
  hard5.transition = CutTransition::Hard;
  doc.cuts.push_back(hard5);
  DissolveTrack t;
  t.from_shot = "saltflat_wide";
  t.to_shot = "beach_anchor";
  t.keys = {{2.0, 0.0f}, {2.5, 0.35f}, {3.0, 1.0f}};
  doc.tracks = {t};
  return doc;
}

LodMesh make_sphere(int rings, int segs, double radius) {
  LodMesh m;
  for (int r = 0; r <= rings; ++r) {
    const double phi = 3.141592653589793 * r / rings;
    for (int s = 0; s < segs; ++s) {
      const double th = 2 * 3.141592653589793 * s / segs;
      m.positions.push_back(
          {radius * std::sin(phi) * std::cos(th),
           radius * std::cos(phi),
           radius * std::sin(phi) * std::sin(th)});
    }
  }
  auto idx = [&](int r, int s) {
    return static_cast<std::uint32_t>(r * segs +
                                      ((s % segs + segs) % segs));
  };
  for (int r = 0; r < rings; ++r)
    for (int s = 0; s < segs; ++s) {
      m.faces.push_back({idx(r, s), idx(r + 1, s), idx(r, s + 1)});
      m.faces.push_back(
          {idx(r, s + 1), idx(r + 1, s), idx(r + 1, s + 1)});
    }
  return m;
}

struct FakeLoader {
  std::map<std::string, std::string> contents;
  AiclBatchLoader loader() {
    AiclBatchLoader l;
    l.load = [this](const AiclBatchScript& s) {
      AiclScriptLoadResult r;
      const auto it = contents.find(s.path);
      if (it == contents.end()) {
        r.error = "FAKE_MISSING:" + s.path;
        return r;
      }
      if (it->second.find("BAD") != std::string::npos) {
        // Named error carrying a jump location, the shape
        // a real script error report uses.
        r.error = "FAKE_SCRIPT_BAD:" + s.path + ":12:3";
        return r;
      }
      r.actual_content_hash =
          formal_asset_sha256_hex(it->second);
      return r;
    };
    l.unload = [](const AiclBatchScript&) {
      return std::string("");
    };
    return l;
  }
};

AiclPackageManifest make_pkg(
    const std::string& name,
    const std::vector<std::string>& paths,
    const FakeLoader& fake,
    const std::vector<AiclPackageDependency>& deps = {}) {
  AiclPackageManifest m;
  m.name = name;
  m.version = "1.0.0";
  for (const std::string& p : paths)
    m.scripts.push_back(
        {p, formal_asset_sha256_hex(fake.contents.at(p))});
  m.dependencies = deps;
  return m;
}

}  // namespace

// ============================ M10 ==========================
TEST_CASE("M10 dissolve presentation offset zero drift",
          "[m10][advance12]") {
  DissolveAlignConfig cfg;
  cfg.align.refresh_hz = 60.0;
  cfg.align.fps = 24.0;
  cfg.align.drift_ppm = 0.0;
  cfg.align.duration_s = 7.0;
  cfg.initial_shot = "saltflat_wide";
  const DissolveAlignResult r =
      simulate_dissolve_align(doc_ab(), cfg);
  REQUIRE(r.ok());
  REQUIRE(r.ticks.size() == 420);
  // 1s dissolve at 24fps: blend frames are those with
  // 0<weight<1 (endpoints are pure shots).
  REQUIRE(r.dissolve_frames >= 15);
  REQUIRE(r.dissolve_frames <= 24);
  // Pulldown shows each blend frame on >1 vsync tick.
  REQUIRE(r.dissolve_ticks > r.dissolve_frames);
  REQUIRE(r.dissolve_frames_skipped == 0);
  REQUIRE(r.dissolve_offset_max_ms <= 1000.0 / 24.0 + 1.0);
  REQUIRE(r.dissolve_offset_p95_ms <=
          r.dissolve_offset_max_ms);
  REQUIRE(std::abs(r.dissolve_offset_mean_ms) <=
          r.dissolve_offset_max_ms);
  // Every blend frame gets a first presentation (none
  // skipped), its offset within one frame.
  REQUIRE(r.dissolve_first_presentations ==
          r.dissolve_frames);
  REQUIRE(r.dissolve_first_offset_max_ms <=
          1000.0 / 24.0 + 1.0);
  REQUIRE(r.dissolve_present + r.dissolve_drop +
              r.dissolve_repeat + r.dissolve_trim ==
          r.dissolve_ticks);
  // Deterministic; drift changes the hash.
  REQUIRE(simulate_dissolve_align(doc_ab(), cfg).hash ==
          r.hash);
  DissolveAlignConfig drift = cfg;
  drift.align.drift_ppm = 500.0;
  drift.align.duration_s = 60.0;
  const DissolveAlignResult rd =
      simulate_dissolve_align(doc_ab(), drift);
  REQUIRE(rd.ok());
  REQUIRE(rd.hash != r.hash);
  REQUIRE(rd.dissolve_offset_max_ms <= 1000.0 / 24.0 + 1.0);
  REQUIRE(rd.plain_trim + rd.plain_drop + rd.plain_repeat +
              rd.dissolve_trim + rd.dissolve_drop +
              rd.dissolve_repeat >
          0);
}

TEST_CASE("M10 dissolve offset corrections and refusals",
          "[m10][advance12]") {
  // Strong drift so corrections fire during the dissolve
  // window itself (2-3s): 5000ppm accumulates 12.5ms by
  // 2.5s, past the 0.1-frame trim threshold.
  DissolveAlignConfig cfg;
  cfg.align.refresh_hz = 60.0;
  cfg.align.fps = 24.0;
  cfg.align.drift_ppm = 5000.0;
  cfg.align.duration_s = 7.0;
  cfg.initial_shot = "saltflat_wide";
  const DissolveAlignResult r =
      simulate_dissolve_align(doc_ab(), cfg);
  REQUIRE(r.ok());
  REQUIRE(r.dissolve_trim + r.dissolve_drop +
              r.dissolve_repeat >
          0);
  REQUIRE(r.dissolve_offset_max_ms <= 1000.0 / 24.0 + 1.0);
  // Illegal configs named, never clamped.
  DissolveAlignConfig bad = cfg;
  bad.initial_shot = "";
  REQUIRE(simulate_dissolve_align(doc_ab(), bad).error ==
          "DISSOLVE_ALIGN_INITIAL_SHOT_EMPTY");
  bad = cfg;
  bad.align.fps = 0.0;
  REQUIRE(simulate_dissolve_align(doc_ab(), bad).error ==
          "DISSOLVE_ALIGN_FPS_INVALID");
  bad = cfg;
  bad.align.duration_s = -1.0;
  REQUIRE(simulate_dissolve_align(doc_ab(), bad).error ==
          "DISSOLVE_ALIGN_DURATION_INVALID");
  bad = cfg;
  bad.align.refresh_hz = 0.0;
  REQUIRE(simulate_dissolve_align(doc_ab(), bad).error ==
          "AV_ALIGN_REFRESH_INVALID");
  // Off-grid dissolve begin: document evaluation refuses
  // by name and the refusal propagates.
  DissolveDocument off = doc_ab();
  off.cuts[1].at_s = 2.03;
  off.tracks[0].keys = {{2.03, 0.0f}, {3.03, 1.0f}};
  const DissolveAlignResult ro =
      simulate_dissolve_align(off, cfg);
  REQUIRE_FALSE(ro.ok());
  REQUIRE_FALSE(ro.error.empty());
  REQUIRE(ro.ticks.empty());
}

// ============================ AICL panel ===================
TEST_CASE("AICL panel merges package and script consoles",
          "[aicl][advance12]") {
  // Real batch result (fake loader seam, same as
  // advance11) + real script console over the vendored
  // runtime with real files on disk.
  FakeLoader fake;
  fake.contents = {{"base.aicl", "LET a = 1\n"},
                   {"game.aicl", "LET g = 1\n"},
                   {"hud.aicl", "BAD hud\n"},
                   {"solo.aicl", "LET s = 1\n"}};
  const std::vector<AiclPackageManifest> manifests = {
      make_pkg("game", {"game.aicl", "hud.aicl"}, fake,
               {{"base-lib", "^1.0.0"}}),
      make_pkg("solo-lib", {"solo.aicl"}, fake),
      make_pkg("base-lib", {"base.aicl"}, fake),
  };
  const AiclBatchLoadResult batch = aicl_batch_load_packages(
      manifests, {}, AiclBatchRollbackPolicy::KeepGood,
      fake.loader());
  REQUIRE(batch.ok());
  const AiclPackageConsoleSummary pkgs =
      aicl_package_console_rows(batch);

  const fs::path dir =
      fs::temp_directory_path() / "wf_advance12_panel";
  fs::remove_all(dir);
  fs::create_directories(dir);
  {
    std::ofstream(dir / "good.aicl")
        << "ENGINE_LOG(\"panel hello\")\nLET a = 1\n";
    std::ofstream(dir / "bad.aicl") << "LET = 3\n";
  }
  wf::aicl_host::AiclConsoleModel console;
  REQUIRE(console.add_script("good",
                             (dir / "good.aicl").string())
              .empty());
  REQUIRE(console.add_script("bad", (dir / "bad.aicl").string())
              .empty());
  REQUIRE(console.add_script("missing",
                             (dir / "missing.aicl").string())
              .empty());
  const auto script_rows = console.poll_all();
  REQUIRE(script_rows.size() == 3);

  AiclEditorPanelModel panel;
  panel.rebuild(pkgs, script_rows);
  const AiclPanelSummary s = panel.summary();
  REQUIRE(s.rows == 6);
  REQUIRE(s.packages == 3);
  REQUIRE(s.scripts == 3);
  // ok: base-lib, solo-lib, good. warn: game PARTIAL.
  // error: bad, missing.
  REQUIRE(s.ok == 3);
  REQUIRE(s.warn == 1);
  REQUIRE(s.error == 2);
  REQUIRE_FALSE(s.all_healthy());
  // game row carries the jumpable named error.
  const AiclPanelRow* game = panel.find_row("pkg:game");
  REQUIRE(game != nullptr);
  REQUIRE(game->status == "PARTIAL");
  REQUIRE(game->jump.valid);
  REQUIRE(game->jump.file == "hud.aicl");
  REQUIRE(game->jump.line == 12);
  REQUIRE(game->jump.column == 3);
  REQUIRE(s.jumpable >= 1);
  // Selection + jump through the panel.
  REQUIRE(panel.select("pkg:game").empty());
  REQUIRE(panel.selected_jump().valid);
  REQUIRE(panel.selected_jump().line == 12);
  REQUIRE(panel.select("pkg:ghost") ==
          "AICL_PANEL_UNKNOWN_ROW:pkg:ghost");
  REQUIRE(panel.selected_id() == "pkg:game");
  // Next-error walk visits error rows and wraps.
  REQUIRE(panel.select_next_error().empty());
  REQUIRE(panel.selected_row()->status_class ==
          AiclPanelStatusClass::Error);
  const std::string first_err = panel.selected_id();
  REQUIRE(panel.select_next_error().empty());
  REQUIRE(panel.selected_id() != first_err);
  REQUIRE(panel.select_next_error().empty());
  REQUIRE(panel.selected_id() == first_err);
  // Filters: status class and keyword (case-insensitive).
  AiclPanelFilter only_error;
  only_error.show_ok = false;
  only_error.show_warn = false;
  REQUIRE(panel.visible_rows(only_error).size() == 2);
  AiclPanelFilter kw;
  kw.keyword = "HUD";
  const auto hud_rows = panel.visible_rows(kw);
  REQUIRE(hud_rows.size() == 1);
  REQUIRE(hud_rows[0]->id == "pkg:game");
  AiclPanelFilter kw_none;
  kw_none.keyword = "no-such-thing";
  REQUIRE(panel.visible_rows(kw_none).empty());
  // Text rendering is stable and marks selection.
  REQUIRE(panel.select("script:good").empty());
  const auto lines = panel.lines();
  REQUIRE(lines.size() == 6);
  bool marked = false;
  for (const std::string& l : lines)
    if (l.rfind("> SCRIPT good", 0) == 0) marked = true;
  REQUIRE(marked);
  // Selection survives rebuild; vanished row clears it.
  panel.rebuild(pkgs, script_rows);
  REQUIRE(panel.selected_id() == "script:good");
  panel.rebuild(pkgs, {});
  REQUIRE(panel.selected_id().empty());
  REQUIRE(panel.selection_cleared());
  REQUIRE(panel.summary().rows == 3);
  // Deterministic summary hash for identical inputs.
  AiclEditorPanelModel again;
  again.rebuild(pkgs, script_rows);
  REQUIRE(again.summary().hash == s.hash);
  fs::remove_all(dir);
}

TEST_CASE("AICL error jump parsing named shapes",
          "[aicl][advance12]") {
  const AiclErrorJump a =
      aicl_parse_error_jump("ERR:scripts/hud.aicl:12:3 boom");
  REQUIRE(a.valid);
  REQUIRE(a.file == "scripts/hud.aicl");
  REQUIRE(a.line == 12);
  REQUIRE(a.column == 3);
  const AiclErrorJump b =
      aicl_parse_error_jump("mod.aijs:7 parse failed");
  REQUIRE(b.valid);
  REQUIRE(b.file == "mod.aijs");
  REQUIRE(b.line == 7);
  REQUIRE(b.column == 0);
  const AiclErrorJump c = aicl_parse_error_jump(
      "syntax error at line 42", "scripts/main.aicl");
  REQUIRE(c.valid);
  REQUIRE(c.file == "scripts/main.aicl");
  REQUIRE(c.line == 42);
  // No location: invalid, never guessed.
  REQUIRE_FALSE(
      aicl_parse_error_jump("AICL_BATCH_NO_PACKAGES").valid);
  REQUIRE_FALSE(aicl_parse_error_jump("hud.aicl:0").valid);
  REQUIRE_FALSE(
      aicl_parse_error_jump("error at line 9").valid);
  REQUIRE_FALSE(aicl_parse_error_jump("").valid);
  // Empty panel: next-error named refusal.
  AiclEditorPanelModel empty;
  REQUIRE(empty.select_next_error() == "AICL_PANEL_EMPTY");
  REQUIRE(empty.summary().all_healthy());
}

// ============================ M11 glTF =====================
TEST_CASE("M11 glTF synthetic sphere QEM roundtrip",
          "[m11][advance12]") {
  const LodMesh sphere = make_sphere(12, 24, 1.0);
  REQUIRE(sphere.faces.size() == 576);
  const std::vector<std::uint8_t> glb =
      glb_write_mesh(sphere, "synthetic_sphere_not_formal");
  REQUIRE(glb.size() > 100);
  // Writer deterministic.
  REQUIRE(glb_write_mesh(sphere,
                         "synthetic_sphere_not_formal") == glb);
  const GltfLodResult r = gltf_qem_lod_roundtrip(glb, 3);
  REQUIRE(r.ok());
  REQUIRE(r.mesh_name == "synthetic_sphere_not_formal");
  REQUIRE(r.source_faces == 576);
  REQUIRE(r.source_vertices == sphere.positions.size());
  REQUIRE(r.levels.size() == 3);
  REQUIRE(r.levels[0].faces == 576);
  REQUIRE(r.levels[0].error_max == 0.0);
  REQUIRE(r.levels[1].faces <= 288);
  REQUIRE(r.levels[1].faces > 200);
  REQUIRE(r.levels[2].faces <= 144);
  REQUIRE(r.levels[2].faces < r.levels[1].faces);
  REQUIRE(r.levels[1].vertices < r.levels[0].vertices);
  REQUIRE(r.levels[2].vertices < r.levels[1].vertices);
  // Sampled error monotonic non-decreasing per level.
  REQUIRE(r.levels[1].error_max >= r.levels[0].error_max);
  REQUIRE(r.levels[2].error_max >= r.levels[1].error_max);
  REQUIRE(r.levels[2].error_mean >= r.levels[1].error_mean);
  REQUIRE(r.levels[1].error_max < 0.35);  // r=1 sphere
  for (const GltfLodLevel& lv : r.levels) {
    REQUIRE(lv.roundtrip_ok);
    REQUIRE(lv.roundtrip_faces == lv.faces);
    REQUIRE(lv.roundtrip_vertices == lv.vertices);
    REQUIRE(lv.glb_bytes > 0);
  }
  // Deterministic hash.
  REQUIRE(gltf_qem_lod_roundtrip(glb, 3).hash == r.hash);
  REQUIRE(gltf_qem_lod_roundtrip(glb, 2).hash != r.hash);
  // Synthetic mesh is not a formal asset, gate untouched.
  AssetImportPipeline formal_pipe;
  REQUIRE(formal_pipe.formal_assets_present() == 0);
}

TEST_CASE("M11 glTF LOD named refusals", "[m11][advance12]") {
  const LodMesh sphere = make_sphere(6, 12, 1.0);
  const std::vector<std::uint8_t> glb =
      glb_write_mesh(sphere, "synthetic_small");
  REQUIRE(gltf_qem_lod_roundtrip(glb, 0).error ==
          "GLTF_LOD_LEVELS_INVALID:0");
  REQUIRE(gltf_qem_lod_roundtrip(glb, 99).error ==
          "GLTF_LOD_LEVELS_INVALID:99");
  REQUIRE(gltf_qem_lod_roundtrip({}, 3).error ==
          "GLTF_LOD_INPUT_EMPTY");
  const std::vector<std::uint8_t> garbage = {
      'n', 'o', 't', ' ', 'a', ' ', 'g', 'l', 'b', '!'};
  const GltfLodResult g = gltf_qem_lod_roundtrip(garbage, 3);
  REQUIRE_FALSE(g.ok());
  REQUIRE(g.error.rfind("GLTF_LOD_PARSE_FAILED", 0) == 0);
  std::vector<std::uint8_t> truncated = glb;
  truncated.resize(glb.size() / 2);
  const GltfLodResult t =
      gltf_qem_lod_roundtrip(truncated, 3);
  REQUIRE_FALSE(t.ok());
  REQUIRE_FALSE(t.error.empty());
  REQUIRE(t.levels.empty());
}
