// M8-M11 advance seventeenth-cut tests (2026-12-26):
// M9 encode-profile recommendation from the measured
// complexity/PSNR table (default_2m vs tight_2p5m, tight
// 3.36Mbps bound explicitly not guaranteeing the 3.0Mbps
// window cap, named refusals), AICL editor GUI prototype
// data binding (panel rows -> list/label/button widget
// tree, selection, colour levels, named select/jump
// actions, poll-diff markers, named refusals), M11
// thread-pool batch cancellation + per-job timeout
// (not-started jobs CANCELLED and never run, cooperative
// checkpoints, TIMEOUT outcomes, deterministic summary,
// toy fixture formal_assets_present == 0). Self-contained
// main (single TU, no Catch) so the same file also runs
// under ThreadSanitizer. CPU software layer only; real
// GPU / hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance17.cpp -pthread -o /tmp/t17
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance17.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool cond, const char* expr, int line) {
  ++g_checks;
  if (!cond) {
    ++g_failures;
    std::printf("FAIL line %d: %s\n", line, expr);
  }
}
#define CHECK(cond) check(static_cast<bool>(cond), #cond, __LINE__)

bool approx(double a, double b, double eps = 1e-9) {
  return std::abs(a - b) <= eps;
}
bool contains(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos;
}

// ---- toy import fixtures (same shape as advance15) ----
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

std::vector<std::uint8_t> toy_wmfproj() {
  const std::string project =
      "{\"schema_version\":\"wmf.project.v1\","
      "\"name\":\"toy_rock\","
      "\"license\":{\"spdx\":\"CC0-1.0\","
      "\"commercial_use\":\"allowed\"},\"meshes\":[],"
      "\"materials\":[]}";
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
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    std::ofstream(dir / "toy.glb", std::ios::binary)
        << asset_bytes;
    std::ofstream(dir / "toy.LICENCE.txt")
        << "CC0 toy fixture licence (not a formal asset)\n";
  }
  ~ToyFiles() {
    std::error_code ec;
    fs::remove_all(dir, ec);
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
    c.triangles = 256;
    c.texture_px = 256;
    c.lod_levels = 3;
    c.route = AssetLicenceRoute::DownloadCc0;
    c.synthetic = false;  // toy requirement, not formal
    return c;
  }
};

std::vector<FormalAssetRequirement> toy_requirements(
    const std::vector<std::string>& ids) {
  std::vector<FormalAssetRequirement> out;
  for (const std::string& id : ids)
    out.push_back({id, "pipeline fixture (not formal)",
                   "glb", 1000, 512, 3,
                   AssetLicenceRoute::DownloadCc0, true,
                   "REQUIRED_NOT_PRESENT",
                   "test fixture only"});
  return out;
}

ImportBatchItem make_item(const ToyFiles& files,
                          const std::string& item_id,
                          const std::string& requirement_id,
                          int priority,
                          std::vector<LodLevelStats>* sink,
                          bool toy = true) {
  ImportBatchItem item;
  item.item_id = item_id;
  item.input.wmfproj_bytes = toy_wmfproj();
  item.input.task.task_id = item_id;
  item.input.task.candidate = files.candidate(requirement_id);
  item.input.qem_source_mesh = make_sphere(8, 16, 1.0);
  if (sink != nullptr)
    item.input.qem_stats_sink =
        [sink](const LodGenerationJob&,
               const std::vector<LodLevelStats>& levels) {
          *sink = levels;
        };
  item.input.toy_fixture_not_formal = toy;
  item.input.priority = priority;
  return item;
}

const ImportBatchCancellableItemResult* find_item(
    const ImportBatchCancellableReport& r,
    const std::string& id) {
  for (const ImportBatchCancellableItemResult& item : r.items)
    if (item.base.item_id == id) return &item;
  return nullptr;
}

// ---- M9 profile recommendation ----
VbvProfileRecommendInput recommend_input(double mean,
                                        double peak) {
  VbvProfileRecommendInput in;
  in.complexity.mean = mean;
  in.complexity.peak = peak;
  in.complexity.frame_pairs = 239;
  return in;
}

void test_m9_measured_table_and_stats() {
  const std::vector<VbvMeasuredPoint> table =
      vbv_measured_table();
  CHECK(table.size() == 4);
  CHECK(table[0].scene == "static_camera_rerender");
  CHECK(table[0].profile_name == "default_2m");
  CHECK(approx(table[0].psnr_avg_db, 43.41));
  CHECK(table[0].complexity_anchor_usable);
  CHECK(table[1].scene == "beach_pan_crop");
  CHECK(approx(table[1].psnr_avg_db, 43.02));
  CHECK(!table[1].complexity_anchor_usable);
  CHECK(table[2].profile_name == "default_2m");
  CHECK(approx(table[2].psnr_avg_db, 33.79));
  CHECK(approx(table[2].complexity_lo, 3.3466, 1e-4));
  CHECK(approx(table[2].complexity_hi, 6.7906, 1e-4));
  CHECK(table[3].profile_name == "tight_2p5m");
  CHECK(approx(table[3].psnr_avg_db, 35.10));
  CHECK(table[3].observed_worst_window_bps == 2'830'000);
  for (const VbvMeasuredPoint& p : table)
    CHECK(!p.source.empty());
  CHECK(contains(kVbvMeasuredTableSource,
                 "M8_M11_ADVANCE_20261225.md"));

  const FrameDiffComplexityStats stats =
      frame_diff_complexity_stats({1.0, 2.0, 6.0});
  CHECK(stats.ok());
  CHECK(approx(stats.mean, 3.0));
  CHECK(approx(stats.peak, 6.0));
  CHECK(stats.frame_pairs == 3);
  CHECK(frame_diff_complexity_stats({}).error ==
        "VBV_COMPLEXITY_SAMPLES_EMPTY");
  CHECK(frame_diff_complexity_stats(
            {1.0, std::numeric_limits<double>::quiet_NaN()})
            .error == "VBV_COMPLEXITY_SAMPLE_NONFINITE:1");
  CHECK(frame_diff_complexity_stats({1.0, -0.5}).error ==
        "VBV_COMPLEXITY_SAMPLE_NEGATIVE:1");
}

void test_m9_recommendation_bands() {
  // Static-camera-like complexity -> default, guaranteed.
  const VbvProfileRecommendation low =
      recommend_vbv_profile(recommend_input(1.0, 1.042));
  CHECK(low.ok());
  CHECK(low.profile_name == "default_2m");
  CHECK(low.complexity_band == "LOW_MEASURED");
  CHECK(low.guarantees_window_cap);
  CHECK(low.window_bound_bps == 3'000'000);
  CHECK(low.expected_psnr_low_db <= 43.02);
  CHECK(low.expected_psnr_high_db >= 43.41);
  CHECK(approx(low.expected_psnr_anchor_db, 43.41));
  CHECK(!low.extrapolated);
  CHECK(contains(low.estimate_note, "not a guarantee"));
  CHECK(contains(low.table_source, "advance16"));

  // Camera-motion complexity -> tight, bound NOT
  // guaranteeing the cap, spelled out with numbers.
  const VbvProfileRecommendation high =
      recommend_vbv_profile(recommend_input(5.0, 6.79));
  CHECK(high.ok());
  CHECK(high.profile_name == "tight_2p5m");
  CHECK(high.complexity_band == "HIGH_MEASURED");
  CHECK(!high.guarantees_window_cap);
  CHECK(high.window_bound_bps == 3'360'000);
  CHECK(high.observed_worst_window_bps == 2'830'000);
  CHECK(high.expected_psnr_low_db <= 35.10);
  CHECK(high.expected_psnr_high_db >= 35.10);
  CHECK(contains(high.guarantee_note, "3360000"));
  CHECK(contains(high.guarantee_note, "NOT guaranteed"));
  CHECK(contains(high.guarantee_note, "2830000"));
  CHECK(high.entry.profile.bitrate_bps == 2'500'000);

  // Same content, guarantee required -> default stays.
  VbvProfileRecommendInput req = recommend_input(5.0, 6.79);
  req.require_window_guarantee = true;
  const VbvProfileRecommendation guaranteed =
      recommend_vbv_profile(req);
  CHECK(guaranteed.ok());
  CHECK(guaranteed.profile_name == "default_2m");
  CHECK(guaranteed.guarantees_window_cap);
  CHECK(guaranteed.expected_psnr_low_db <= 33.79);
  CHECK(guaranteed.expected_psnr_high_db >= 33.79);

  // A cap at/above the tight bound makes tight guaranteed.
  VbvProfileRecommendInput wide = recommend_input(5.0, 6.79);
  wide.window_cap_bps = 3'360'000;
  wide.require_window_guarantee = true;
  const VbvProfileRecommendation wide_rec =
      recommend_vbv_profile(wide);
  CHECK(wide_rec.ok());
  CHECK(wide_rec.profile_name == "tight_2p5m");
  CHECK(wide_rec.guarantees_window_cap);
  VbvProfileRecommendInput wide_open =
      recommend_input(5.0, 6.79);
  wide_open.window_cap_bps = 4'000'000;
  const VbvProfileRecommendation wide_tight =
      recommend_vbv_profile(wide_open);
  CHECK(wide_tight.profile_name == "tight_2p5m");
  CHECK(wide_tight.guarantees_window_cap);

  // Transition band: interpolated, wide interval.
  const VbvProfileRecommendation mid =
      recommend_vbv_profile(recommend_input(2.5, 4.0));
  CHECK(mid.ok());
  CHECK(mid.complexity_band == "TRANSITION_INTERPOLATED");
  CHECK(mid.profile_name == "tight_2p5m");
  CHECK(mid.expected_psnr_high_db -
            mid.expected_psnr_low_db >=
        7.0);
  CHECK(contains(mid.basis, "interpolated"));

  // Past the measured band: extrapolated, widened down.
  const VbvProfileRecommendation extra =
      recommend_vbv_profile(recommend_input(9.0, 12.0));
  CHECK(extra.ok());
  CHECK(extra.extrapolated);
  CHECK(extra.complexity_band == "HIGH_EXTRAPOLATED");
  CHECK(extra.expected_psnr_low_db < 34.1);
  CHECK(contains(extra.basis, "EXTRAPOLATED"));

  // Determinism.
  CHECK(recommend_vbv_profile(recommend_input(5.0, 6.79))
            .hash == high.hash);
  CHECK(low.hash != high.hash);
  CHECK(high.hash != 0);
}

void test_m9_recommendation_refusals() {
  VbvProfileRecommendInput in = recommend_input(1.0, 1.0);
  in.complexity.error = "VBV_COMPLEXITY_SAMPLES_EMPTY";
  CHECK(recommend_vbv_profile(in).error ==
        "VBV_RECOMMEND_COMPLEXITY_INVALID:"
        "VBV_COMPLEXITY_SAMPLES_EMPTY");
  in = recommend_input(
      std::numeric_limits<double>::quiet_NaN(), 1.0);
  CHECK(recommend_vbv_profile(in).error ==
        "VBV_RECOMMEND_COMPLEXITY_NONFINITE");
  in = recommend_input(1.0, 1.0);
  in.complexity.frame_pairs = 0;
  CHECK(contains(recommend_vbv_profile(in).error,
                 "VBV_RECOMMEND_FRAME_PAIRS_INVALID:0"));
  in = recommend_input(-1.0, 1.0);
  CHECK(recommend_vbv_profile(in).error ==
        "VBV_RECOMMEND_COMPLEXITY_NEGATIVE");
  in = recommend_input(3.0, 2.0);
  CHECK(recommend_vbv_profile(in).error ==
        "VBV_RECOMMEND_PEAK_BELOW_MEAN");
  in = recommend_input(2000.0, 2000.0);
  CHECK(recommend_vbv_profile(in).error ==
        "VBV_RECOMMEND_COMPLEXITY_OUT_OF_RANGE");
  in = recommend_input(1.0, 1.0);
  in.window_cap_bps = 0;
  CHECK(contains(recommend_vbv_profile(in).error,
                 "VBV_RECOMMEND_CAP_INVALID:0"));
  in.window_cap_bps = 1'000'000;
  CHECK(contains(recommend_vbv_profile(in).error,
                 "VBV_RECOMMEND_CAP_INVALID:1000000"));
  // Cap below every bound + guarantee required: refusal,
  // no profile silently recommended.
  in = recommend_input(1.0, 1.0);
  in.window_cap_bps = 2'500'000;
  in.require_window_guarantee = true;
  const VbvProfileRecommendation refused =
      recommend_vbv_profile(in);
  CHECK(!refused.ok());
  CHECK(contains(refused.error,
                 "VBV_RECOMMEND_NO_GUARANTEED_PROFILE_"
                 "UNDER_CAP:2500000"));
  CHECK(refused.profile_name.empty());
  // Same cap without the requirement: default, honestly
  // not guaranteed under this cap.
  in.require_window_guarantee = false;
  const VbvProfileRecommendation open =
      recommend_vbv_profile(in);
  CHECK(open.ok());
  CHECK(!open.guarantees_window_cap);
  CHECK(contains(open.guarantee_note, "NOT guaranteed"));
}

// ---- AICL widget binding ----
AiclPanelRow panel_row(const std::string& id,
                       AiclPanelRowKind kind,
                       const std::string& title,
                       const std::string& status,
                       AiclPanelStatusClass cls,
                       const std::string& detail,
                       const std::string& error) {
  AiclPanelRow r;
  r.id = id;
  r.kind = kind;
  r.title = title;
  r.status = status;
  r.status_class = cls;
  r.detail = detail;
  r.error = error;
  r.jump = aicl_parse_error_jump(error);
  return r;
}

std::vector<AiclPanelRow> sample_rows() {
  return {
      panel_row("pkg:core", AiclPanelRowKind::Package,
                "core", "ALL_LOADED", AiclPanelStatusClass::Ok,
                "loaded=3/3 failed=0", ""),
      panel_row("script:main", AiclPanelRowKind::Script,
                "main", "RUNNING", AiclPanelStatusClass::Warn,
                "scripts/main.aicl v2 active", ""),
      panel_row("script:broken", AiclPanelRowKind::Script,
                "broken", "ERROR",
                AiclPanelStatusClass::Error,
                "scripts/broken.aicl v1 inactive",
                "scripts/broken.aicl:12:3 unexpected token"),
      panel_row("script:lost", AiclPanelRowKind::Script,
                "lost", "ERROR", AiclPanelStatusClass::Error,
                "scripts/lost.aicl v1 inactive",
                "runtime exploded without location"),
  };
}

void test_aicl_widget_tree() {
  const std::vector<AiclPanelRow> rows = sample_rows();
  const AiclWidgetTree tree =
      bind_aicl_panel_widgets(rows, "script:broken");
  CHECK(tree.ok());
  CHECK(!tree.empty);
  CHECK(tree.row_count == 4);
  CHECK(tree.jumpable_rows == 1);
  CHECK(tree.button_count == 2);  // jump + unavailable
  CHECK(tree.root.id == "aicl_panel");
  CHECK(tree.root.kind == AiclWidgetKind::List);
  CHECK(std::string(aicl_widget_kind_name(tree.root.kind)) ==
        "list");
  const AiclWidgetNode* summary =
      find_aicl_widget(tree.root, "aicl_panel:summary");
  CHECK(summary != nullptr);
  CHECK(summary->kind == AiclWidgetKind::Label);
  CHECK(contains(summary->text, "packages=1"));
  CHECK(contains(summary->text, "scripts=3"));
  CHECK(contains(summary->text, "error=2"));
  CHECK(summary->color == AiclWidgetColorLevel::Error);

  const AiclWidgetNode* pkg =
      find_aicl_widget(tree.root, "row:pkg:core");
  CHECK(pkg != nullptr);
  CHECK(pkg->kind == AiclWidgetKind::List);
  CHECK(pkg->color == AiclWidgetColorLevel::Ok);
  CHECK(!pkg->selected);
  CHECK(pkg->action == "AICL_WIDGET_ACTION_SELECT:pkg:core");
  const AiclWidgetNode* pkg_title =
      find_aicl_widget(tree.root, "row:pkg:core:title");
  CHECK(pkg_title != nullptr);
  CHECK(pkg_title->text == "[pkg] core");
  const AiclWidgetNode* pkg_status =
      find_aicl_widget(tree.root, "row:pkg:core:status");
  CHECK(pkg_status != nullptr);
  CHECK(pkg_status->text == "OK ALL_LOADED");

  const AiclWidgetNode* broken =
      find_aicl_widget(tree.root, "row:script:broken");
  CHECK(broken != nullptr);
  CHECK(broken->selected);
  CHECK(broken->color == AiclWidgetColorLevel::Error);
  const AiclWidgetNode* jump =
      find_aicl_widget(tree.root, "row:script:broken:jump");
  CHECK(jump != nullptr);
  CHECK(jump->kind == AiclWidgetKind::Button);
  CHECK(std::string(aicl_widget_kind_name(jump->kind)) ==
        "button");
  CHECK(jump->enabled);
  CHECK(jump->action ==
        "AICL_WIDGET_ACTION_JUMP_TO_ERROR:"
        "scripts/broken.aicl:12:3");
  CHECK(jump->jump_file == "scripts/broken.aicl");
  CHECK(jump->jump_line == 12);
  CHECK(jump->jump_column == 3);
  const AiclWidgetNode* broken_error =
      find_aicl_widget(tree.root, "row:script:broken:error");
  CHECK(broken_error != nullptr);
  CHECK(contains(broken_error->text, "unexpected token"));

  // Error without a location: disabled named button.
  const AiclWidgetNode* lost_jump =
      find_aicl_widget(tree.root, "row:script:lost:jump");
  CHECK(lost_jump != nullptr);
  CHECK(!lost_jump->enabled);
  CHECK(lost_jump->action ==
        "AICL_WIDGET_ACTION_JUMP_UNAVAILABLE:script:lost");
  // Healthy row binds no button.
  CHECK(find_aicl_widget(tree.root, "row:pkg:core:jump") ==
        nullptr);
  CHECK(find_aicl_widget(tree.root, "row:nope") == nullptr);

  // Determinism; selection changes the hash.
  CHECK(bind_aicl_panel_widgets(rows, "script:broken")
            .hash == tree.hash);
  CHECK(bind_aicl_panel_widgets(rows, "pkg:core").hash !=
        tree.hash);
  CHECK(tree.hash != 0);
  CHECK(tree.node_count > tree.row_count);
}

void test_aicl_widget_diff_and_empty() {
  AiclPanelPollDiffer differ;
  const std::vector<AiclPanelRow> before = sample_rows();
  const AiclPanelPollDiff first = differ.poll(before);
  CHECK(first.ok());
  std::vector<AiclPanelRow> after = before;
  after[1].status = "IDLE";
  after.erase(after.begin() + 3);  // script:lost removed
  after.push_back(panel_row(
      "script:new", AiclPanelRowKind::Script, "new",
      "NOT_POLLED", AiclPanelStatusClass::Warn,
      "scripts/new.aicl v1 inactive", ""));
  const AiclPanelPollDiff diff = differ.poll(after);
  CHECK(diff.ok());
  const AiclWidgetTree tree =
      bind_aicl_panel_widgets(after, "", &diff);
  CHECK(tree.ok());
  const AiclWidgetNode* added =
      find_aicl_widget(tree.root, "row:script:new");
  CHECK((added != nullptr && added->change_marker == "+"));
  const AiclWidgetNode* changed =
      find_aicl_widget(tree.root, "row:script:main");
  CHECK((changed != nullptr && changed->change_marker == "*"));
  const AiclWidgetNode* removed =
      find_aicl_widget(tree.root, "row:script:lost");
  CHECK((removed != nullptr && removed->change_marker == "-"));
  CHECK((removed != nullptr && !removed->enabled));
  CHECK((removed != nullptr &&
        contains(removed->text, "(removed)")));

  const AiclWidgetTree empty = bind_aicl_panel_widgets({});
  CHECK(empty.ok());
  CHECK(empty.empty);
  CHECK(empty.row_count == 0);
  const AiclWidgetNode* empty_node =
      find_aicl_widget(empty.root, "aicl_panel:empty");
  CHECK(empty_node != nullptr);
  CHECK((empty_node != nullptr && !empty_node->enabled));
}

void test_aicl_widget_refusals() {
  std::vector<AiclPanelRow> rows = sample_rows();
  rows.push_back(rows[0]);
  CHECK(bind_aicl_panel_widgets(rows).error ==
        "AICL_WIDGET_DUPLICATE_ROW:pkg:core");
  rows = sample_rows();
  rows[0].id.clear();
  CHECK(bind_aicl_panel_widgets(rows).error ==
        "AICL_WIDGET_ROW_ID_EMPTY");
  rows = sample_rows();
  rows[0].title.clear();
  CHECK(bind_aicl_panel_widgets(rows).error ==
        "AICL_WIDGET_ROW_TITLE_EMPTY:pkg:core");
  rows = sample_rows();
  rows[0].status.clear();
  CHECK(bind_aicl_panel_widgets(rows).error ==
        "AICL_WIDGET_ROW_STATUS_EMPTY:pkg:core");
  rows = sample_rows();
  rows[0].status_class =
      static_cast<AiclPanelStatusClass>(99);
  CHECK(bind_aicl_panel_widgets(rows).error ==
        "AICL_WIDGET_STATUS_CLASS_INVALID:pkg:core");
  rows = sample_rows();
  rows[2].jump.line = 0;  // valid flag with broken target
  CHECK(bind_aicl_panel_widgets(rows).error ==
        "AICL_WIDGET_JUMP_TARGET_INVALID:script:broken");
  CHECK(bind_aicl_panel_widgets(sample_rows(), "script:nope")
            .error ==
        "AICL_WIDGET_UNKNOWN_SELECTION:script:nope");
  AiclPanelPollDiff bad_diff;
  bad_diff.error = "AICL_PANEL_DIFF_DUPLICATE_ROW:x";
  CHECK(bind_aicl_panel_widgets(sample_rows(), "", &bad_diff)
            .error ==
        "AICL_WIDGET_DIFF_ERROR:"
        "AICL_PANEL_DIFF_DUPLICATE_ROW:x");
  // A refusal binds no partial tree.
  CHECK(bind_aicl_panel_widgets(rows).root.children.empty());
}

// ---- M11 cancellation + timeout pool ----
std::vector<ImportBatchItem> make_batch(
    const ToyFiles& files, int n,
    std::vector<LodLevelStats>* sink = nullptr) {
  std::vector<ImportBatchItem> items;
  for (int i = 0; i < n; ++i) {
    const std::string id = "item" + std::to_string(i);
    // Descending priority: schedule order == item order.
    ImportBatchItem item = make_item(files, id, "req_" + id,
                                     100 - i, sink);
    if (sink == nullptr) {
      // A present (discarding) stats sink: a missing sink
      // is the named LOD_STATS_SINK_MISSING failure.
      item.input.qem_stats_sink =
          [](const LodGenerationJob&,
             const std::vector<LodLevelStats>&) {};
    }
    items.push_back(std::move(item));
  }
  return items;
}
std::vector<std::string> toy_req_ids(int n) {
  std::vector<std::string> ids;
  for (int i = 0; i < n; ++i)
    ids.push_back("req_item" + std::to_string(i));
  return ids;
}

void test_pool_normal_and_deterministic() {
  ToyFiles files("wf_adv17_normal");
  std::vector<LodLevelStats> sink_levels;
  const std::vector<ImportBatchItem> items =
      make_batch(files, 6, &sink_levels);
  ImportBatchCancellableConfig cfg;
  cfg.workers = 4;
  const ImportBatchCancellableReport r =
      run_import_batch_cancellable(
          items, cfg, toy_requirements(toy_req_ids(6)));
  CHECK(r.ok());
  CHECK(r.all_succeeded());
  CHECK((r.total == 6 && r.succeeded == 6));
  CHECK((r.failed == 0 && r.cancelled == 0));
  CHECK(r.timed_out == 0);
  CHECK(r.outcome_counts.at("COMPLETED") == 6);
  CHECK(r.formal_assets_present == 0);
  CHECK(r.toy_fixture_not_formal);
  CHECK(r.pipeline_present_count == 6);
  CHECK(!sink_levels.empty());  // sink replayed post-join
  CHECK(r.schedule_order.size() == 6);
  CHECK(r.schedule_order[0] == "item0");
  for (const ImportBatchCancellableItemResult& item :
       r.items) {
    CHECK(item.outcome == ImportBatchJobOutcome::Completed);
    CHECK((item.started && item.import_ran));
    CHECK(item.outcome_error.empty());
  }
  // Items sorted by item_id; hash worker-count invariant.
  CHECK(r.items[0].base.item_id == "item0");
  CHECK(r.items[5].base.item_id == "item5");
  ImportBatchCancellableConfig one;
  one.workers = 1;
  const ImportBatchCancellableReport r1 =
      run_import_batch_cancellable(
          items, one, toy_requirements(toy_req_ids(6)));
  CHECK(r1.hash == r.hash);
  CHECK(r.hash != 0);
}

void test_pool_pre_cancelled_never_runs() {
  ToyFiles files("wf_adv17_precancel");
  std::vector<LodLevelStats> sink_levels;
  const std::vector<ImportBatchItem> items =
      make_batch(files, 5, &sink_levels);
  std::atomic<int> observer_calls{0};
  ImportBatchCancellableConfig cfg;
  cfg.workers = 3;
  cfg.cancel_token.cancel();
  cfg.job_start_observer =
      [&observer_calls](const std::string&) {
        observer_calls.fetch_add(1);
      };
  const ImportBatchCancellableReport r =
      run_import_batch_cancellable(
          items, cfg, toy_requirements(toy_req_ids(5)));
  CHECK(r.ok());
  CHECK(!r.all_succeeded());
  CHECK(r.cancelled == 5);
  CHECK((r.succeeded == 0 && r.failed == 0));
  CHECK(r.outcome_counts.at("CANCELLED") == 5);
  CHECK(r.cancel_requested);
  CHECK(observer_calls.load() == 0);  // never started
  CHECK(sink_levels.empty());         // import never ran
  CHECK(r.formal_assets_present == 0);
  CHECK(r.pipeline_present_count == 0);
  for (const ImportBatchCancellableItemResult& item :
       r.items) {
    CHECK(item.outcome == ImportBatchJobOutcome::Cancelled);
    CHECK((!item.started && !item.import_ran));
    CHECK(contains(item.outcome_error,
                   "IMPORT_BATCH_JOB_CANCELLED:"));
    CHECK(contains(item.outcome_error, ":NOT_STARTED"));
    CHECK(item.base.result.error == item.outcome_error);
  }
  // Same cancelled batch, one worker: identical hash.
  cfg.workers = 1;
  const ImportBatchCancellableReport r1 =
      run_import_batch_cancellable(
          items, cfg, toy_requirements(toy_req_ids(5)));
  CHECK(r1.hash == r.hash);
  CHECK(r.schedule_order == r1.schedule_order);
}

void test_pool_cancel_mid_batch() {
  ToyFiles files("wf_adv17_midcancel");
  const std::vector<ImportBatchItem> items =
      make_batch(files, 4);
  // Cancel from the first job's POST_IMPORT checkpoint:
  // job0 completes (flagged), the rest never start.
  ImportBatchCancellableConfig cfg;
  cfg.workers = 1;
  ImportBatchCancelToken token = cfg.cancel_token;
  cfg.checkpoint_observer =
      [token](const std::string& id, const char* phase) {
        if (id == "item0" &&
            std::string(phase) == "POST_IMPORT")
          token.cancel();
      };
  const ImportBatchCancellableReport r =
      run_import_batch_cancellable(
          items, cfg, toy_requirements(toy_req_ids(4)));
  CHECK(r.ok());
  CHECK(r.succeeded == 1);
  CHECK(r.cancelled == 3);
  const ImportBatchCancellableItemResult* first =
      find_item(r, "item0");
  CHECK(first != nullptr);
  CHECK(first->outcome == ImportBatchJobOutcome::Completed);
  CHECK(first->import_ran);
  CHECK(first->cancel_observed_after_completion);
  const ImportBatchCancellableItemResult* second =
      find_item(r, "item1");
  CHECK(second != nullptr);
  CHECK(second->outcome == ImportBatchJobOutcome::Cancelled);
  CHECK((!second->started && !second->import_ran));
  CHECK(r.formal_assets_present == 0);
  CHECK(r.pipeline_present_count == 1);

  // Cancel at a running job's PRE_IMPORT checkpoint: the
  // job started, the import stage never runs.
  ImportBatchCancellableConfig cfg2;
  cfg2.workers = 1;
  ImportBatchCancelToken token2 = cfg2.cancel_token;
  std::atomic<int> starts{0};
  cfg2.job_start_observer =
      [&starts](const std::string&) {
        starts.fetch_add(1);
      };
  cfg2.checkpoint_observer =
      [token2](const std::string& id, const char* phase) {
        if (id == "item1" &&
            std::string(phase) == "PRE_IMPORT")
          token2.cancel();
      };
  const ImportBatchCancellableReport r2 =
      run_import_batch_cancellable(
          items, cfg2, toy_requirements(toy_req_ids(4)));
  CHECK(r2.succeeded == 1);
  CHECK(r2.cancelled == 3);
  const ImportBatchCancellableItemResult* stopped =
      find_item(r2, "item1");
  CHECK(stopped != nullptr);
  CHECK(stopped->outcome ==
        ImportBatchJobOutcome::Cancelled);
  CHECK((stopped->started && !stopped->import_ran));
  CHECK(contains(stopped->outcome_error,
                 ":CHECKPOINT_PRE_IMPORT"));
  CHECK(starts.load() == 2);  // item2/item3 never started
  CHECK(r2.formal_assets_present == 0);
}

void test_pool_timeout() {
  ToyFiles files("wf_adv17_timeout");
  const std::vector<ImportBatchItem> items =
      make_batch(files, 4);
  // Every job overruns before the import stage.
  ImportBatchCancellableConfig cfg;
  cfg.workers = 2;
  cfg.per_job_timeout_ms = 5;
  cfg.checkpoint_observer =
      [](const std::string&, const char* phase) {
        if (std::string(phase) == "JOB_START")
          std::this_thread::sleep_for(
              std::chrono::milliseconds(30));
      };
  const ImportBatchCancellableReport r =
      run_import_batch_cancellable(
          items, cfg, toy_requirements(toy_req_ids(4)));
  CHECK(r.ok());
  CHECK(r.timed_out == 4);
  CHECK((r.succeeded == 0 && r.cancelled == 0));
  CHECK(r.outcome_counts.at("TIMEOUT") == 4);
  CHECK(r.per_job_timeout_ms == 5);
  CHECK(r.formal_assets_present == 0);
  CHECK(r.pipeline_present_count == 0);
  for (const ImportBatchCancellableItemResult& item :
       r.items) {
    CHECK(item.outcome == ImportBatchJobOutcome::TimedOut);
    CHECK((item.started && !item.import_ran));
    CHECK(contains(item.outcome_error,
                   "IMPORT_BATCH_JOB_TIMEOUT:"));
    CHECK(contains(item.outcome_error, ":limit_ms=5"));
  }
  // Deterministic hash across a repeat run.
  const ImportBatchCancellableReport again =
      run_import_batch_cancellable(
          items, cfg, toy_requirements(toy_req_ids(4)));
  CHECK(again.hash == r.hash);

  // Overrun only after the import: TIMEOUT outcome, the
  // produced result retained, nothing counted as passed.
  const std::vector<ImportBatchItem> single =
      make_batch(files, 1);
  ImportBatchCancellableConfig cfg2;
  cfg2.workers = 1;
  cfg2.per_job_timeout_ms = 5;
  cfg2.checkpoint_observer =
      [](const std::string&, const char* phase) {
        if (std::string(phase) == "POST_IMPORT")
          std::this_thread::sleep_for(
              std::chrono::milliseconds(30));
      };
  const ImportBatchCancellableReport r2 =
      run_import_batch_cancellable(
          single, cfg2, toy_requirements(toy_req_ids(1)));
  CHECK(r2.timed_out == 1);
  CHECK(r2.succeeded == 0);
  const ImportBatchCancellableItemResult* item =
      find_item(r2, "item0");
  CHECK(item != nullptr);
  CHECK(item->import_ran);
  CHECK(item->base.result.ok());  // retained for diagnosis
  CHECK(contains(item->outcome_error,
                 ":CHECKPOINT_POST_IMPORT"));
  CHECK(r2.pipeline_present_count == 0);
  CHECK(r2.formal_assets_present == 0);

  // Generous timeout: no job times out.
  ImportBatchCancellableConfig cfg3;
  cfg3.workers = 2;
  cfg3.per_job_timeout_ms = 60000;
  const ImportBatchCancellableReport r3 =
      run_import_batch_cancellable(
          items, cfg3, toy_requirements(toy_req_ids(4)));
  CHECK(r3.all_succeeded());
  CHECK(r3.timed_out == 0);
}

void test_pool_refusals_and_isolation() {
  ToyFiles files("wf_adv17_refusals");
  const std::vector<ImportBatchItem> items =
      make_batch(files, 3);
  ImportBatchCancellableConfig cfg;
  cfg.per_job_timeout_ms = -1;
  CHECK(run_import_batch_cancellable(
            items, cfg, toy_requirements(toy_req_ids(3)))
            .error ==
        "IMPORT_BATCH_TIMEOUT_INVALID:-1:valid=0..3600000");
  cfg.per_job_timeout_ms = 3'600'001;
  CHECK(contains(run_import_batch_cancellable(
                     items, cfg,
                     toy_requirements(toy_req_ids(3)))
                     .error,
                 "IMPORT_BATCH_TIMEOUT_INVALID:3600001"));
  cfg.per_job_timeout_ms = 0;
  cfg.workers = 0;
  CHECK(contains(run_import_batch_cancellable(
                     items, cfg,
                     toy_requirements(toy_req_ids(3)))
                     .error,
                 "IMPORT_BATCH_THREADED_WORKERS_INVALID:0"));
  cfg.workers = 2;
  CHECK(run_import_batch_cancellable({}, cfg).error ==
        "IMPORT_BATCH_EMPTY");
  std::vector<ImportBatchItem> dup_req = items;
  dup_req[1].input.task.candidate.requirement_id =
      dup_req[0].input.task.candidate.requirement_id;
  CHECK(contains(run_import_batch_cancellable(
                     dup_req, cfg,
                     toy_requirements(toy_req_ids(3)))
                     .error,
                 "IMPORT_BATCH_THREADED_DUPLICATE_"
                 "REQUIREMENT:"));

  // One throwing job is isolated; the pool survives.
  cfg.job_start_observer = [](const std::string& id) {
    if (id == "item1")
      throw std::runtime_error("observer boom");
  };
  const ImportBatchCancellableReport r =
      run_import_batch_cancellable(
          items, cfg, toy_requirements(toy_req_ids(3)));
  CHECK(r.ok());
  CHECK(r.succeeded == 2);
  CHECK(r.failed == 1);
  CHECK((r.cancelled == 0 && r.timed_out == 0));
  const ImportBatchCancellableItemResult* thrown =
      find_item(r, "item1");
  CHECK(thrown != nullptr);
  CHECK(contains(thrown->exception_error,
                 "IMPORT_BATCH_THREADED_JOB_EXCEPTION:"
                 "item1:observer boom"));
  CHECK(r.formal_assets_present == 0);
}

}  // namespace

int main() {
  test_m9_measured_table_and_stats();
  test_m9_recommendation_bands();
  test_m9_recommendation_refusals();
  test_aicl_widget_tree();
  test_aicl_widget_diff_and_empty();
  test_aicl_widget_refusals();
  test_pool_normal_and_deterministic();
  test_pool_pre_cancelled_never_runs();
  test_pool_cancel_mid_batch();
  test_pool_timeout();
  test_pool_refusals_and_isolation();
  std::printf("advance17 checks=%d failures=%d\n", g_checks,
              g_failures);
  if (g_failures != 0) return 1;
  std::printf("ADVANCE17_TESTS_OK\n");
  return 0;
}
