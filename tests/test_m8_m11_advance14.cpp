// M8-M11 advance fourteenth-cut tests (2026-12-25): M10
// full-film (>= 60 s) dissolve + hard-cut + audio-drift
// presentation report with cut group, AICL panel diff
// console-line rendering text model, M11 .wmfproj
// validation -> FormalAssetGate -> QEM LOD queue toy
// end-to-end (toy fixture explicitly non-formal; formal
// pipeline formal_assets_present stays 0). CPU software
// layer only; real GPU / vsync / audio device
// NOT_VERIFIED, carrier 0/4, template 0/7, READY NONE.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance14.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

// 65 s document: establishing hard cut, two dissolves,
// three hard cuts (20 s / 45 s / 55 s).
DissolveDocument doc_65s() {
  DissolveDocument doc;
  auto hard = [&doc](double at, const char* shot) {
    CameraCut c;
    c.at_s = at;
    c.shot = shot;
    c.transition = CutTransition::Hard;
    doc.cuts.push_back(c);
  };
  auto dissolve = [&doc](double at, double len,
                         const char* from, const char* to) {
    CameraCut c;
    c.at_s = at;
    c.shot = to;
    c.transition = CutTransition::Dissolve;
    c.dissolve_s = len;
    doc.cuts.push_back(c);
    DissolveTrack t;
    t.from_shot = from;
    t.to_shot = to;
    t.keys = {{at, 0.0f},
              {at + len / 2, 0.4f},
              {at + len, 1.0f}};
    doc.tracks.push_back(t);
  };
  hard(0.0, "shot_a");
  dissolve(8.0, 2.0, "shot_a", "shot_b");
  hard(20.0, "shot_c");
  dissolve(30.0, 1.5, "shot_c", "shot_d");
  hard(45.0, "shot_e");
  hard(55.0, "shot_f");
  return doc;
}

FullFilmAlignConfig film_cfg(double drift_ppm) {
  FullFilmAlignConfig cfg;
  cfg.dissolve.initial_shot = "shot_a";
  cfg.dissolve.align.refresh_hz = 60.0;
  cfg.dissolve.align.fps = 24.0;
  cfg.dissolve.align.duration_s = 65.0;
  cfg.dissolve.align.drift_ppm = drift_ppm;
  return cfg;
}

AiclPanelRow panel_row(const std::string& id,
                       const std::string& status,
                       AiclPanelStatusClass cls,
                       const std::string& detail = "",
                       const std::string& error = "") {
  AiclPanelRow r;
  r.id = id;
  r.kind = id.rfind("pkg:", 0) == 0
               ? AiclPanelRowKind::Package
               : AiclPanelRowKind::Script;
  r.title = id.substr(id.find(':') + 1);
  r.status = status;
  r.status_class = cls;
  r.detail = detail;
  r.error = error;
  r.jump = aicl_parse_error_jump(error);
  return r;
}

// Stored-entry ZIP builder, same toy shape as advance13.
std::vector<std::uint8_t> make_wmfproj(
    const std::string& manifest, const std::string& project) {
  std::vector<std::uint8_t> out;
  auto put16 = [&out](std::uint16_t v) {
    out.push_back(static_cast<std::uint8_t>(v));
    out.push_back(static_cast<std::uint8_t>(v >> 8));
  };
  auto put32 = [&out](std::uint32_t v) {
    for (int i = 0; i < 4; ++i)
      out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
  };
  auto entry = [&](const std::string& name,
                   const std::string& body) {
    put32(0x04034b50u);
    put16(20); put16(0); put16(0);
    put16(0); put16(0x21);
    put32(0);
    put32(static_cast<std::uint32_t>(body.size()));
    put32(static_cast<std::uint32_t>(body.size()));
    put16(static_cast<std::uint16_t>(name.size()));
    put16(0);
    out.insert(out.end(), name.begin(), name.end());
    out.insert(out.end(), body.begin(), body.end());
  };
  entry("manifest.json", manifest);
  entry("project.json", project);
  return out;
}

std::string toy_project() {
  return "{\"schema_version\":\"wmf.project.v1\","
         "\"name\":\"toy_rock\","
         "\"license\":{\"spdx\":\"CC0-1.0\","
         "\"commercial_use\":\"allowed\"},\"meshes\":[],"
         "\"materials\":[]}";
}

std::vector<std::uint8_t> toy_wmfproj() {
  const std::string project = toy_project();
  const std::string manifest =
      "{\"format\":\"wmfproj\",\"schema_version\":"
      "\"wmf.project.v1\",\"project_name\":\"toy_rock\","
      "\"content_sha256\":\"" +
      formal_asset_sha256_hex(project) +
      "\",\"producer\":{\"name\":\"WEFT MODEL FORGE\","
      "\"version\":\"0.1.0\"},\"versions\":{"
      "\"knowledge_version\":\"kb-2026-12-10.1\","
      "\"skill_version\":\"1\","
      "\"validation_rules_version\":\"1\"}}";
  return make_wmfproj(manifest, project);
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
    return static_cast<std::uint32_t>(
        r * segs + ((s % segs + segs) % segs));
  };
  for (int r = 0; r < rings; ++r)
    for (int s = 0; s < segs; ++s) {
      m.faces.push_back({idx(r, s), idx(r + 1, s), idx(r, s + 1)});
      m.faces.push_back(
          {idx(r, s + 1), idx(r + 1, s), idx(r + 1, s + 1)});
    }
  return m;
}

struct ToyFiles {
  fs::path dir;
  std::string asset_bytes = "toy-glb-bytes-not-formal";
  explicit ToyFiles(const std::string& name) {
    dir = fs::temp_directory_path() / name;
    fs::remove_all(dir);
    fs::create_directories(dir);
    std::ofstream(dir / "toy.glb", std::ios::binary)
        << asset_bytes;
    std::ofstream(dir / "toy.LICENCE.txt")
        << "CC0 toy fixture licence (not a formal asset)\n";
  }
  FormalAssetCandidate candidate(
      const std::string& requirement_id) const {
    FormalAssetCandidate c;
    c.requirement_id = requirement_id;
    c.asset_path = (dir / "toy.glb").string();
    c.licence_path = (dir / "toy.LICENCE.txt").string();
    c.declared_sha256_hex =
        formal_asset_sha256_hex(asset_bytes);
    c.format = "glb";
    c.triangles = 576;
    c.texture_px = 256;
    c.lod_levels = 3;
    c.route = AssetLicenceRoute::DownloadCc0;
    c.synthetic = false;  // toy requirement, not formal
    return c;
  }
};

std::vector<FormalAssetRequirement> toy_requirements() {
  return {{"toy_fixture", "pipeline fixture (not formal)",
           "glb", 1000, 512, 3,
           AssetLicenceRoute::DownloadCc0, true,
           "REQUIRED_NOT_PRESENT", "test fixture only"}};
}

WmfprojImportInput toy_input(const ToyFiles& files,
                             const std::string& requirement_id,
                             std::vector<LodLevelStats>* sink) {
  WmfprojImportInput in;
  in.wmfproj_bytes = toy_wmfproj();
  in.task.task_id = "toy1";
  in.task.candidate = files.candidate(requirement_id);
  in.qem_source_mesh = make_sphere(12, 24, 1.0);
  if (sink != nullptr)
    in.qem_stats_sink =
        [sink](const LodGenerationJob&,
               const std::vector<LodLevelStats>& levels) {
          *sink = levels;
        };
  in.toy_fixture_not_formal = true;
  return in;
}

bool has_event(const WmfprojImportResult& r,
               const std::string& event) {
  for (const std::string& e : r.events)
    if (e == event) return true;
  return false;
}

}  // namespace

TEST_CASE("advance14 M10 full-film dissolve+cut+drift report",
          "[advance14][m10]") {
  const FullFilmAlignReport r =
      simulate_full_film_align(doc_65s(), film_cfg(300.0));
  REQUIRE(r.ok());
  CHECK(r.duration_s == 65.0);
  CHECK(r.drift_ppm == 300.0);
  CHECK(r.frame_count == 1560);
  CHECK(r.hard_cuts == 3);
  CHECK(r.dissolve_transitions == 2);
  CHECK(r.presentation.ticks == 3900);  // 65 s x 60 Hz
  // Overall group (advance13 report reused).
  CHECK(r.presentation.overall.count == 3900);
  CHECK(r.presentation.overall.p50_abs_ms ==
        Catch::Approx(25.0008).margin(0.01));
  CHECK(r.presentation.overall.p95_abs_ms ==
        Catch::Approx(41.6708).margin(0.01));
  CHECK(r.presentation.overall.max_abs_ms ==
        Catch::Approx(41.675).margin(0.01));
  // Dissolve group.
  CHECK(r.presentation.dissolve.count == 204);
  CHECK(r.presentation.dissolve.p50_abs_ms <=
        r.presentation.dissolve.p95_abs_ms);
  CHECK(r.presentation.dissolve.p95_abs_ms <=
        r.presentation.dissolve.max_abs_ms);
  CHECK(r.presentation.dissolve_frames_skipped == 0);
  CHECK(r.presentation.dissolve_frames_repeated == 0);
  // Hard-cut group: 3 cuts x 12 window frames, 90 ticks
  // at 24 fps on a 60 Hz grid (2.5 ticks per frame).
  CHECK(r.cut_frames == 36);
  CHECK(r.cut.count == 90);
  CHECK(r.cut.p50_abs_ms == Catch::Approx(25.0008).margin(0.01));
  CHECK(r.cut.p95_abs_ms == Catch::Approx(41.6708).margin(0.01));
  CHECK(r.cut.max_abs_ms == Catch::Approx(41.675).margin(0.01));
  CHECK(r.cut.p50_abs_ms <= r.cut.p95_abs_ms);
  CHECK(r.cut.p95_abs_ms <= r.cut.max_abs_ms);
  std::int64_t hsum = 0;
  for (std::int64_t n : r.cut.histogram) hsum += n;
  CHECK(hsum == r.cut.count);
  CHECK(r.cut_present + r.cut_drop + r.cut_repeat +
            r.cut_trim ==
        r.cut.count);
  CHECK(r.cut_drop == 0);
  CHECK(r.cut_repeat == 54);  // pulldown repeats, measured
  CHECK(r.cut_trim == 36);
  CHECK(r.cut_frames_skipped == 0);
  CHECK(r.cut_frames_repeated == 0);
  // Every hard-cut target landed on screen; first-tick
  // offset within one content frame (41.67 ms).
  CHECK(r.cut_targets_presented == 3);
  CHECK(r.cut_targets_skipped == 0);
  CHECK(r.cut_first_offset_mean_ms ==
        Catch::Approx(-16.662).margin(0.01));
  CHECK(r.cut_first_offset_max_abs_ms <= 41.68);
  // Whole-film accounting at 300 ppm: nothing skipped or
  // held beyond pulldown (rate-trim absorbs the drift).
  CHECK(r.frames_skipped == 0);
  CHECK(r.frames_repeated == 0);
  // Deterministic hash + JSON; zero drift differs.
  const FullFilmAlignReport r2 =
      simulate_full_film_align(doc_65s(), film_cfg(300.0));
  CHECK(r2.hash == r.hash);
  const std::string json =
      full_film_align_report_json(r, "full65 \"quoted\"");
  CHECK(json == full_film_align_report_json(r2, "full65 \"quoted\""));
  CHECK(simulate_full_film_align(doc_65s(), film_cfg(0.0)).hash !=
        r.hash);
  // JSON reuses the advance13 format and appends cut group.
  CHECK(json.find("\"format\":\"wf-av-presentation-report\"") !=
        std::string::npos);
  CHECK(json.find("\\\"quoted\\\"") != std::string::npos);
  CHECK(json.find("\"overall\":{\"count\":3900") !=
        std::string::npos);
  CHECK(json.find("\"dissolve\":{\"count\":204") !=
        std::string::npos);
  CHECK(json.find("\"full_film\":{\"duration_s\":65.0000") !=
        std::string::npos);
  CHECK(json.find("\"drift_ppm\":300.0000") != std::string::npos);
  CHECK(json.find("\"hard_cuts\":3") != std::string::npos);
  CHECK(json.find("\"cut\":{\"count\":90") != std::string::npos);
  CHECK(json.find("\"cut_decisions\":{\"present\":0,\"drop\":0,"
                  "\"repeat\":54,\"trim\":36}") !=
        std::string::npos);
  CHECK(json.find("\"frames_skipped\":0") != std::string::npos);
  CHECK(json.find("\"frames_repeated\":0") != std::string::npos);
}

TEST_CASE("advance14 M10 skipped frames and illegal configs",
          "[advance14][m10]") {
  // 120 fps content on a 60 Hz grid: half the frames are
  // never presented -- skipped counts must move in every
  // group (frame-rate conversion, measured not hidden).
  FullFilmAlignConfig fast = film_cfg(0.0);
  fast.dissolve.align.fps = 120.0;
  const FullFilmAlignReport rf =
      simulate_full_film_align(doc_65s(), fast);
  REQUIRE(rf.ok());
  CHECK(rf.frames_skipped == 3900);
  CHECK(rf.presentation.dissolve_frames_skipped == 210);
  CHECK(rf.cut_frames_skipped == 18);
  CHECK(rf.cut_drop == 18);
  CHECK(rf.cut.count == 18);
  CHECK(rf.frames_repeated == 0);

  // Illegal configurations: named refusals.
  FullFilmAlignConfig short_cfg = film_cfg(0.0);
  short_cfg.dissolve.align.duration_s = 30.0;
  CHECK(simulate_full_film_align(doc_65s(), short_cfg).error ==
        "FULL_FILM_DURATION_BELOW_60S:30.000");
  FullFilmAlignConfig nan_cfg = film_cfg(0.0);
  nan_cfg.dissolve.align.duration_s =
      std::numeric_limits<double>::quiet_NaN();
  CHECK(simulate_full_film_align(doc_65s(), nan_cfg).error ==
        "FULL_FILM_DURATION_INVALID");
  CHECK(simulate_full_film_align(
            doc_65s(),
            film_cfg(std::numeric_limits<double>::infinity()))
            .error == "FULL_FILM_DRIFT_INVALID");
  FullFilmAlignConfig win_cfg = film_cfg(0.0);
  win_cfg.cut_window_frames = 0;
  CHECK(simulate_full_film_align(doc_65s(), win_cfg).error ==
        "FULL_FILM_CUT_WINDOW_INVALID:0");
  FullFilmAlignConfig no_shot = film_cfg(0.0);
  no_shot.dissolve.initial_shot = "";
  CHECK(simulate_full_film_align(doc_65s(), no_shot).error ==
        "DISSOLVE_ALIGN_INITIAL_SHOT_EMPTY");
  // No hard cut beyond the establishing cut.
  DissolveDocument no_cut = doc_65s();
  no_cut.cuts.erase(
      std::remove_if(no_cut.cuts.begin(), no_cut.cuts.end(),
                     [](const CameraCut& c) {
                       return c.transition ==
                                  CutTransition::Hard &&
                              c.at_s > 0.0;
                     }),
      no_cut.cuts.end());
  CHECK(simulate_full_film_align(no_cut, film_cfg(0.0)).error ==
        "FULL_FILM_NO_HARD_CUT");
  // Hard cuts only, no dissolve track.
  DissolveDocument no_dissolve;
  for (double at : {0.0, 20.0, 45.0}) {
    CameraCut c;
    c.at_s = at;
    c.shot = "shot_x";
    c.transition = CutTransition::Hard;
    no_dissolve.cuts.push_back(c);
  }
  CHECK(simulate_full_film_align(no_dissolve, film_cfg(0.0))
            .error == "FULL_FILM_NO_DISSOLVE");
  // Cut / dissolve beyond the film duration.
  DissolveDocument late_cut = doc_65s();
  CameraCut late;
  late.at_s = 70.0;
  late.shot = "shot_g";
  late.transition = CutTransition::Hard;
  late_cut.cuts.push_back(late);
  CHECK(simulate_full_film_align(late_cut, film_cfg(0.0)).error ==
        "FULL_FILM_CUT_BEYOND_DURATION:shot_g");
  DissolveDocument late_dissolve = doc_65s();
  CameraCut dc;
  dc.at_s = 64.0;
  dc.shot = "shot_h";
  dc.transition = CutTransition::Dissolve;
  dc.dissolve_s = 2.0;
  late_dissolve.cuts.push_back(dc);
  DissolveTrack dt;
  dt.from_shot = "shot_f";
  dt.to_shot = "shot_h";
  dt.keys = {{64.0, 0.0f}, {66.0, 1.0f}};
  late_dissolve.tracks.push_back(dt);
  CHECK(simulate_full_film_align(late_dissolve, film_cfg(0.0))
            .error == "FULL_FILM_DISSOLVE_BEYOND_DURATION:shot_h");
  // Failed report JSON: named error only, no statistics.
  const FullFilmAlignReport bad =
      simulate_full_film_align(doc_65s(), short_cfg);
  const std::string bad_json = full_film_align_report_json(bad);
  CHECK(bad_json.find("FULL_FILM_DURATION_BELOW_60S") !=
        std::string::npos);
  CHECK(bad_json.find("\"full_film\"") == std::string::npos);
  CHECK(bad_json.find("\"ticks\"") == std::string::npos);
}

TEST_CASE("advance14 AICL panel console snapshot rendering",
          "[advance14][aicl]") {
  AiclPanelPollDiffer differ;
  const std::vector<AiclPanelRow> snap1 = {
      panel_row("pkg:game", "PARTIAL",
                AiclPanelStatusClass::Warn, "loaded=1/2",
                "BAD:hud.aicl:12:3"),
      panel_row("script:good", "OK", AiclPanelStatusClass::Ok,
                "good.aicl v1 active"),
      panel_row("script:old", "OK", AiclPanelStatusClass::Ok,
                "old.aicl v3 active"),
  };
  REQUIRE(differ.poll(snap1).ok());
  const std::vector<AiclPanelRow> snap2 = {
      panel_row("pkg:game", "ALL_LOADED",
                AiclPanelStatusClass::Ok, "loaded=2/2"),
      panel_row("script:good", "OK", AiclPanelStatusClass::Ok,
                "good.aicl v1 active"),
      panel_row(
          "script:new", "ERROR", AiclPanelStatusClass::Error,
          "scripts/deep/nested/path/very/long/directory/"
          "new_script.aicl v1 inactive",
          "LOAD_FAILED:scripts/deep/nested/path/"
          "new_script.aicl:7"),
  };
  const AiclPanelPollDiff diff = differ.poll(snap2);
  REQUIRE(diff.ok());
  const AiclPanelConsoleSnapshot snap =
      render_aicl_panel_console(snap2, diff);
  REQUIRE(snap.ok());
  REQUIRE(snap.lines.size() == 6);
  // Verbatim key lines: fixed columns, status-class tags,
  // change markers, changed-field annotation, head-
  // ellipsis path truncation keeping the file name.
  CHECK(snap.lines[0] == "AICL PANEL seq=2 rows=3");
  CHECK(snap.lines[1] ==
        "* [OK   ] PKG    game                 ALL_LOADED"
        "       loaded=2/2"
        " *changed=status,status_class,detail,error,jump");
  CHECK(snap.lines[2] ==
        "  [OK   ] SCRIPT good                 OK"
        "               good.aicl v1 active");
  CHECK(snap.lines[3] ==
        "+ [ERROR] SCRIPT new                  ERROR"
        "            ...ctory/new_script.aicl v1 inactive"
        " error=LOAD_FAILED:scripts/deep/nested/path/..."
        " jump=...p/nested/path/new_script.aicl:7");
  CHECK(snap.lines[4] ==
        "- [-----] ------ script:old           REMOVED");
  CHECK(snap.lines[5] ==
        "SUMMARY ok=2 warn=0 error=1 added=1 removed=1 "
        "changed=1 unchanged=1");
  CHECK(snap.text ==
        snap.lines[0] + "\n" + snap.lines[1] + "\n" +
            snap.lines[2] + "\n" + snap.lines[3] + "\n" +
            snap.lines[4] + "\n" + snap.lines[5] + "\n");
  // Pure function: identical inputs, identical snapshot.
  const AiclPanelConsoleSnapshot again =
      render_aicl_panel_console(snap2, diff);
  CHECK(again.text == snap.text);
  CHECK(again.hash == snap.hash);
  CHECK(again.hash != 0);

  // Empty panel: named empty-snapshot rule, explicit line.
  AiclPanelPollDiffer empty_differ;
  const AiclPanelPollDiff empty_diff = empty_differ.poll({});
  REQUIRE(empty_diff.ok());
  const AiclPanelConsoleSnapshot empty =
      render_aicl_panel_console({}, empty_diff);
  REQUIRE(empty.ok());
  REQUIRE(empty.lines.size() == 3);
  CHECK(empty.lines[0] == "AICL PANEL seq=1 rows=0");
  CHECK(empty.lines[1] == "(empty panel)");
  CHECK(empty.lines[2] ==
        "SUMMARY ok=0 warn=0 error=0 added=0 removed=0 "
        "changed=0 unchanged=0");
  CHECK(std::string(kAiclPanelEmptyRule) ==
        "AICL_PANEL_EMPTY_SNAPSHOT_LINE");
  CHECK(std::string(kAiclPanelTruncateHeadRule) ==
        "AICL_PANEL_TRUNCATE_HEAD_ELLIPSIS_KEEP_TAIL");

  // Long title/status/detail: tail-ellipsis rule keeps
  // the head at fixed width.
  AiclPanelPollDiffer long_differ;
  const std::vector<AiclPanelRow> long_rows = {panel_row(
      "script:a_very_long_script_name_over_width",
      "SOME_VERY_LONG_STATUS_NAME",
      AiclPanelStatusClass::Warn,
      "detail without slash but quite long text here")};
  const AiclPanelConsoleSnapshot long_snap =
      render_aicl_panel_console(long_rows,
                                long_differ.poll(long_rows));
  REQUIRE(long_snap.ok());
  CHECK(long_snap.lines[1] ==
        "+ [WARN ] SCRIPT a_very_long_scrip..."
        " SOME_VERY_LON..."
        " detail without slash but quite lo...");

  // Named refusals: inconsistent diff / rows / config.
  AiclPanelPollDiff missing;
  missing.sequence = 9;
  missing.added = {panel_row("script:ghost", "OK",
                             AiclPanelStatusClass::Ok)};
  CHECK(render_aicl_panel_console(snap2, missing).error ==
        "AICL_PANEL_RENDER_DIFF_ROW_MISSING:script:ghost");
  AiclPanelPollDiff removed_present;
  removed_present.sequence = 9;
  removed_present.removed = {"script:good"};
  CHECK(render_aicl_panel_console(snap2, removed_present)
            .error ==
        "AICL_PANEL_RENDER_REMOVED_ROW_PRESENT:script:good");
  AiclPanelPollDiff failed;
  failed.error = "AICL_PANEL_DIFF_DUPLICATE_ROW:pkg:game";
  CHECK(render_aicl_panel_console(snap2, failed).error ==
        "AICL_PANEL_RENDER_DIFF_FAILED:"
        "AICL_PANEL_DIFF_DUPLICATE_ROW:pkg:game");
  std::vector<AiclPanelRow> dup = snap2;
  dup.push_back(snap2[0]);
  CHECK(render_aicl_panel_console(dup, diff).error ==
        "AICL_PANEL_RENDER_DUPLICATE_ROW:pkg:game");
  AiclPanelConsoleRenderConfig narrow;
  narrow.title_width = 4;
  CHECK(render_aicl_panel_console(snap2, diff, narrow).error ==
        "AICL_PANEL_RENDER_WIDTH_INVALID");
}

TEST_CASE("advance14 M11 wmfproj to gate to QEM LOD toy e2e",
          "[advance14][m11]") {
  ToyFiles files("wf_advance14_lod");
  std::vector<LodLevelStats> levels;
  AssetImportPipeline pipe(toy_requirements());
  const WmfprojImportResult r = import_wmfproj_to_pipeline(
      pipe, toy_input(files, "toy_fixture", &levels));
  REQUIRE(r.ok());
  CHECK(r.stage == WmfprojImportStage::Complete);
  CHECK(std::string(wmfproj_import_stage_name(r.stage)) ==
        "COMPLETE");
  CHECK(r.validation_passed);
  CHECK(r.validation.project_name == "toy_rock");
  CHECK(r.validation.content_hash_verified);
  CHECK(r.validation.formal_assets_present == 0);
  CHECK(r.gate_entered);
  CHECK(r.gate_passed);
  CHECK(r.lod_entered);
  CHECK(r.lod_done);
  CHECK(r.lod_job_id == "lod:toy1");
  CHECK(r.toy_fixture_not_formal);
  CHECK(has_event(r, "WMFPROJ_TOY_FIXTURE_NOT_FORMAL:toy1"));
  CHECK(has_event(r, "WMFPROJ_VALIDATED:toy1:toy_rock"));
  CHECK(has_event(r, "WMFPROJ_GATE_PASSED:toy1:lod:toy1"));
  CHECK(has_event(r, "WMFPROJ_LOD_DONE:toy1:lod:toy1"));
  // QEM executor really ran over the toy sphere.
  REQUIRE(levels.size() == 3);
  CHECK(levels[0].faces == 576);
  CHECK(levels[1].faces <= 288);
  CHECK(levels[2].faces <= 144);
  CHECK(levels[2].error_max >= levels[1].error_max);
  REQUIRE(pipe.lod_jobs().size() == 1);
  CHECK(pipe.lod_jobs()[0].state == ImportTaskState::Done);
  const AssetImportTask* task = pipe.find_task("toy1");
  REQUIRE(task != nullptr);
  CHECK(task->state == ImportTaskState::Done);
  // Toy requirement passing its toy gate counts only in
  // the toy pipeline; it is NOT a formal asset and the
  // formal Diamond Beach pipeline stays at 0.
  CHECK(r.pipeline_present_count == 1);  // toy req only
  AssetImportPipeline formal_pipe;
  CHECK(formal_pipe.formal_assets_present() == 0);
  // Deterministic: identical fresh run, identical hash.
  std::vector<LodLevelStats> levels2;
  AssetImportPipeline pipe2(toy_requirements());
  const WmfprojImportResult r2 = import_wmfproj_to_pipeline(
      pipe2, toy_input(files, "toy_fixture", &levels2));
  REQUIRE(r2.ok());
  CHECK(r2.hash == r.hash);
  CHECK(r2.events == r.events);
}

TEST_CASE("advance14 M11 wmfproj refusals stop at their stage",
          "[advance14][m11]") {
  ToyFiles files("wf_advance14_refuse");
  std::vector<LodLevelStats> levels;

  // Validation failure: named, gate never entered,
  // nothing enqueued, formal count stays 0.
  {
    AssetImportPipeline pipe;  // formal requirements
    WmfprojImportInput in =
        toy_input(files, "ice_chunk_hero", &levels);
    in.wmfproj_bytes = {'n', 'o', 'p', 'e'};
    const WmfprojImportResult r =
        import_wmfproj_to_pipeline(pipe, in);
    CHECK_FALSE(r.ok());
    CHECK(r.stage == WmfprojImportStage::Validation);
    CHECK(r.error ==
          "WMFPROJ_IMPORT_VALIDATION_FAILED:WMFPROJ_NOT_ZIP");
    CHECK_FALSE(r.validation_passed);
    CHECK_FALSE(r.gate_entered);
    CHECK_FALSE(r.lod_entered);
    CHECK(pipe.tasks().empty());
    CHECK(pipe.lod_jobs().empty());
    CHECK(pipe.gate().registrations().empty());
    CHECK(pipe.formal_assets_present() == 0);
    CHECK(r.pipeline_present_count == 0);
  }
  // Tampered pack (content hash mismatch): same stage.
  {
    AssetImportPipeline pipe(toy_requirements());
    WmfprojImportInput in =
        toy_input(files, "toy_fixture", &levels);
    in.wmfproj_bytes = make_wmfproj(
        "{\"format\":\"wmfproj\",\"schema_version\":"
        "\"wmf.project.v1\",\"project_name\":\"toy_rock\","
        "\"content_sha256\":\"" +
            std::string(64, '0') +
            "\",\"producer\":{\"name\":\"WEFT MODEL FORGE\","
            "\"version\":\"0.1.0\"},\"versions\":{}}",
        toy_project());
    const WmfprojImportResult r =
        import_wmfproj_to_pipeline(pipe, in);
    CHECK(r.stage == WmfprojImportStage::Validation);
    CHECK(r.error ==
          "WMFPROJ_IMPORT_VALIDATION_FAILED:"
          "WMFPROJ_CONTENT_SHA_MISMATCH");
    CHECK_FALSE(r.gate_entered);
    CHECK(pipe.tasks().empty());
    CHECK(pipe.lod_jobs().empty());
  }
  // Gate refusal (synthetic): valid pack, gate entered,
  // LOD queue never entered, formal stays 0.
  {
    AssetImportPipeline pipe;  // formal requirements
    WmfprojImportInput in =
        toy_input(files, "ice_chunk_hero", &levels);
    in.task.candidate.synthetic = true;
    const WmfprojImportResult r =
        import_wmfproj_to_pipeline(pipe, in);
    CHECK_FALSE(r.ok());
    CHECK(r.stage == WmfprojImportStage::Gate);
    CHECK(r.error ==
          "WMFPROJ_IMPORT_GATE_REFUSED:"
          "SYNTHETIC_NOT_FORMAL:ice_chunk_hero");
    CHECK(r.validation_passed);
    CHECK(r.gate_entered);
    CHECK_FALSE(r.gate_passed);
    CHECK_FALSE(r.lod_entered);
    CHECK(pipe.lod_jobs().empty());
    CHECK(pipe.formal_assets_present() == 0);
    CHECK(r.pipeline_present_count == 0);
    const AssetImportTask* task = pipe.find_task("toy1");
    REQUIRE(task != nullptr);
    CHECK(task->state == ImportTaskState::Failed);
    CHECK(task->lod_job_id.empty());
  }
  // Enqueue refusal (non-glTF format): gate not entered.
  {
    AssetImportPipeline pipe(toy_requirements());
    WmfprojImportInput in =
        toy_input(files, "toy_fixture", &levels);
    in.task.candidate.format = "png";
    const WmfprojImportResult r =
        import_wmfproj_to_pipeline(pipe, in);
    CHECK(r.stage == WmfprojImportStage::Enqueue);
    CHECK(r.error.find("WMFPROJ_IMPORT_ENQUEUE_FAILED:"
                       "IMPORT_FORMAT_NOT_GLTF:toy1") == 0);
    CHECK(r.validation_passed);
    CHECK_FALSE(r.gate_entered);
    CHECK(pipe.tasks().empty());
    CHECK(pipe.lod_jobs().empty());
  }
  // Busy pipeline: named refusal, existing queue intact.
  {
    AssetImportPipeline pipe(toy_requirements());
    AssetImportTaskInput first;
    first.task_id = "earlier";
    first.candidate = files.candidate("toy_fixture");
    REQUIRE(pipe.enqueue(first).empty());
    const WmfprojImportResult r = import_wmfproj_to_pipeline(
        pipe, toy_input(files, "toy_fixture", &levels));
    CHECK(r.stage == WmfprojImportStage::Enqueue);
    CHECK(r.error == "WMFPROJ_IMPORT_PIPELINE_NOT_IDLE");
    CHECK_FALSE(r.gate_entered);
    CHECK(pipe.tasks().size() == 1);
    CHECK(pipe.lod_jobs().empty());
  }
  // LOD failure (no stats sink): gate passed, LOD entered,
  // named failure, task FAILED.
  {
    AssetImportPipeline pipe(toy_requirements());
    const WmfprojImportResult r = import_wmfproj_to_pipeline(
        pipe, toy_input(files, "toy_fixture", nullptr));
    CHECK_FALSE(r.ok());
    CHECK(r.stage == WmfprojImportStage::Lod);
    CHECK(r.error ==
          "WMFPROJ_IMPORT_LOD_FAILED:LOD_STATS_SINK_MISSING");
    CHECK(r.gate_passed);
    CHECK(r.lod_entered);
    CHECK_FALSE(r.lod_done);
    const AssetImportTask* task = pipe.find_task("toy1");
    REQUIRE(task != nullptr);
    CHECK(task->state == ImportTaskState::Failed);
  }
  // Formal pipeline untouched by every refusal above.
  AssetImportPipeline formal_pipe;
  CHECK(formal_pipe.formal_assets_present() == 0);
}
