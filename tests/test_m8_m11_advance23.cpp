// M8-M11 advance twenty-third-cut tests (2026-12-26):
// M9 regression-set capture-chain dry run (three
// categories synthetic_static / camera_motion /
// beach_v17 auto-run recommender + plan_encode +
// strict-VBV realloc + apply-back on constructed dry
// complexity series -- labelled constructed, never
// measured frames; no encode runs, measured held not
// evaluated; tight_2p5m guarantees_window_cap=false
// written out with its bound-exceeds-cap validation
// error; legacy red 3031632bps legacy_retained=true /
// legacy_held=false; a mutated expectation is a named
// refusal with no lines; missing category / duplicate
// case / invalid stats refuse by name), M10 SVG batch
// index verification (advance22 batch re-read: bytes /
// FNV-1a hash / peak label vs index per document;
// tampered byte -> HASH_MISMATCH, missing document,
// extra file, index peak/hash/count/schema tampering
// all named refusals; verification writes nothing),
// AICL panel batch cursor sequence (package statuses
// bound to cursor snapshots: PARTIAL isolation step
// with focus survival, unknown status / row-count
// mismatch / status-count inconsistency / widened
// policy refuse the whole sequence; the REAL package
// batch + poll wiring is
// tools/aicl_panel_batch_cursor_demo.cpp), M11
// determinism verify+render gate (workers=1/4 verdict
// rendered fixed-width with formal_assets_present=0,
// deterministic=false verdict still renders with
// first-diff naming, formal!=0 / refused verdict /
// bad width named refusals with no text; real
// std::thread batch is
// tools/m11_verdict_thread_batch_demo.cpp).
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / hardware encode
// NOT_VERIFIED, carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance23.cpp -pthread -o /tmp/t23
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance23.h"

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

bool contains(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos;
}
bool any_contains(const std::vector<std::string>& lines,
                  const char* needle) {
  for (const std::string& l : lines)
    if (contains(l, needle)) return true;
  return false;
}
std::vector<std::string> split_lines(const std::string& s) {
  std::vector<std::string> out;
  std::size_t pos = 0;
  while (pos < s.size()) {
    const std::size_t nl = s.find('\n', pos);
    if (nl == std::string::npos) {
      out.push_back(s.substr(pos));
      break;
    }
    out.push_back(s.substr(pos, nl - pos));
    pos = nl + 1;
  }
  return out;
}
std::string read_file(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}
bool write_file(const fs::path& path, const std::string& bytes) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out << bytes;
  return out.good();
}
struct TempDir {
  fs::path dir;
  explicit TempDir(const std::string& name) {
    dir = fs::temp_directory_path() / name;
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  ~TempDir() {
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  std::size_t file_count() const {
    std::error_code ec;
    if (!fs::exists(dir, ec)) return 0;
    std::size_t n = 0;
    for (const auto& e : fs::directory_iterator(dir)) {
      (void)e;
      ++n;
    }
    return n;
  }
};

// ---- M9 regression capture-chain dry run ----
void test_m9_regression_dry_run() {
  const VbvRegressionDryRun r =
      run_vbv_regression_capture_chain_dry();
  CHECK(r.ok());
  CHECK(r.passed);
  CHECK(r.cases.size() == 3);
  CHECK(r.legacy_failure_window_bps == 3'031'632);
  CHECK(!r.legacy_held);
  CHECK(r.legacy_retained);
  CHECK(!r.tight_guarantees_window_cap);
  CHECK(r.lines.size() == 5);  // 3 cases + legacy + summary
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines, "legacy_retained=true"));
  CHECK(any_contains(r.lines, "legacy_held=false"));
  CHECK(any_contains(r.lines,
                     "tight_guarantees_window_cap=false"));
  CHECK(any_contains(r.lines, "real_encode=false"));
  CHECK(any_contains(r.lines,
                     "measured_held_not_evaluated=true"));
  CHECK(any_contains(r.lines, "not_measured_frames"));

  const VbvRegressionDryCaseResult& static_case = r.cases[0];
  CHECK(static_case.category == "synthetic_static");
  CHECK(static_case.profile_name == kVbvProfileDefaultName);
  CHECK(static_case.guarantees_window_cap);
  CHECK(static_case.vbv_validation_error.empty());
  CHECK(static_case.frames == 240);
  CHECK(static_case.series_peak == 1.0422f);
  CHECK((static_case.series_mean > 0.9169 &&
        static_case.series_mean < 1.0422));
  CHECK(static_case.plan_total_bits == 20'000'000);
  CHECK(static_case.applied_total_bits == 20'000'000);
  CHECK(static_case.gop_count == 5);
  CHECK((static_case.planned_worst_window_bps > 0 &&
        static_case.planned_worst_window_bps <= 3'000'000));
  CHECK(static_case.passed());

  const VbvRegressionDryCaseResult& camera_case = r.cases[1];
  CHECK(camera_case.category == "camera_motion");
  CHECK(camera_case.profile_name == kVbvProfileTightName);
  // Tight guarantees=false, written out, not repaired.
  CHECK(!camera_case.guarantees_window_cap);
  CHECK(contains(camera_case.vbv_validation_error,
                 "VBV_WINDOW_BOUND_EXCEEDS_CAP:bound=3360000"
                 ":cap=3000000"));
  CHECK(camera_case.series_peak == 6.9179f);
  CHECK((camera_case.series_mean > 3.4511 &&
        camera_case.series_mean < 6.9179));
  CHECK(camera_case.plan_total_bits == 25'000'000);
  CHECK(camera_case.applied_total_bits == 25'000'000);
  CHECK(camera_case.passed());
  CHECK(any_contains(r.lines, "profile=tight_2p5m"));
  CHECK(any_contains(r.lines, "guarantees_window_cap=false"));

  const VbvRegressionDryCaseResult& beach_case = r.cases[2];
  CHECK(beach_case.category == "beach_v17");
  CHECK(beach_case.recommendation.base_profile_name ==
        kVbvProfileTightName);
  CHECK(beach_case.profile_name == kVbvProfileDefaultName);
  CHECK(beach_case.recommendation.high_peak);
  CHECK(beach_case.recommendation.peak_fallback_applied);
  CHECK(beach_case.guarantees_window_cap);
  // Constructed series reproduces the reported mean/peak.
  CHECK(std::abs(beach_case.series_mean - 6.167257) < 0.001);
  CHECK(std::abs(beach_case.series_peak - 29.717791) < 0.001);
  CHECK(beach_case.plan_total_bits == 20'000'000);
  CHECK(beach_case.passed());

  // Deterministic: same table, same hash and lines.
  const VbvRegressionDryRun r2 =
      run_vbv_regression_capture_chain_dry();
  CHECK((r2.ok() && r2.hash == r.hash && r2.lines == r.lines));
}

void test_m9_regression_dry_refusals() {
  // Mutated expectation: named refusal, no lines, the
  // mismatching case kept for diagnosis.
  std::vector<VbvMultiContentRegressionCase> cases =
      vbv_multi_content_regression_cases();
  cases[1].expected_profile = kVbvProfileDefaultName;
  cases[1].observation_profile = kVbvProfileDefaultName;
  const VbvRegressionDryRun mismatch =
      run_vbv_regression_capture_chain_dry(cases);
  CHECK(!mismatch.ok());
  CHECK(contains(mismatch.error, "M9_REGRESSION_DRY_MISMATCH"));
  CHECK(contains(mismatch.error, "case=camera_motion_tight"));
  CHECK(contains(mismatch.error, "field=profile"));
  CHECK(contains(mismatch.error, "expected=default_2m"));
  CHECK(contains(mismatch.error, "actual=tight_2p5m"));
  CHECK(mismatch.lines.empty());
  CHECK(!mismatch.passed);
  CHECK(mismatch.legacy_retained);
  CHECK(mismatch.cases.size() == 2);
  CHECK(!mismatch.cases[1].mismatches.empty());

  // Mutated guarantee expectation on the tight case.
  cases = vbv_multi_content_regression_cases();
  cases[1].expected_guarantees_window_cap = true;
  const VbvRegressionDryRun guarantee_mismatch =
      run_vbv_regression_capture_chain_dry(cases);
  CHECK(!guarantee_mismatch.ok());
  CHECK(contains(guarantee_mismatch.error,
                 "field=guarantees_window_cap"));
  CHECK(contains(guarantee_mismatch.error, "expected=true"));
  CHECK(contains(guarantee_mismatch.error, "actual=false"));

  // Missing category / duplicate / empty / bad stats /
  // unknown probe kind / bad config: named refusals.
  cases = vbv_multi_content_regression_cases();
  cases.erase(cases.begin() + 2);
  CHECK(contains(run_vbv_regression_capture_chain_dry(cases)
                     .error,
                 "M9_REGRESSION_DRY_CATEGORY_MISSING:beach_v17"));
  cases = vbv_multi_content_regression_cases();
  cases.push_back(cases[0]);
  CHECK(contains(run_vbv_regression_capture_chain_dry(cases)
                     .error,
                 "M9_REGRESSION_DRY_DUPLICATE_CASE:"));
  CHECK(contains(run_vbv_regression_capture_chain_dry({}).error,
                 "M9_REGRESSION_DRY_NO_CASES"));
  cases = vbv_multi_content_regression_cases();
  cases[0].measured_complexity_max = 0.5;  // max < min
  CHECK(contains(run_vbv_regression_capture_chain_dry(cases)
                     .error,
                 "M9_REGRESSION_DRY_CASE_STATS_INVALID:"));
  cases = vbv_multi_content_regression_cases();
  cases[0].probe_kind = "invented_kind";
  CHECK(contains(run_vbv_regression_capture_chain_dry(cases)
                     .error,
                 "M9_REGRESSION_DRY_PROBE_KIND_UNKNOWN:"));
  VbvRegressionDryConfig bad_cfg;
  bad_cfg.gop_frames = 0;
  CHECK(contains(run_vbv_regression_capture_chain_dry(
                     vbv_multi_content_regression_cases(),
                     bad_cfg)
                     .error,
                 "M9_REGRESSION_DRY_CONFIG_INVALID:"));
  VbvRegressionDryConfig fps_cfg;
  fps_cfg.fps = 30.0;
  CHECK(contains(run_vbv_regression_capture_chain_dry(
                     vbv_multi_content_regression_cases(),
                     fps_cfg)
                     .error,
                 "M9_REGRESSION_DRY_FPS_MISMATCH:"));
}

// ---- M10 SVG batch index verification ----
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
AvOffsetSvgBatchItem make_item(const char* id, double drift_ppm,
                               const char* label) {
  FullFilmAlignConfig cfg;
  cfg.dissolve.initial_shot = "shot_a";
  cfg.dissolve.align.refresh_hz = 60.0;
  cfg.dissolve.align.fps = 24.0;
  cfg.dissolve.align.duration_s = 65.0;
  cfg.dissolve.align.drift_ppm = drift_ppm;
  AvOffsetSvgConfig base;
  base.width = 1280;
  base.height = 480;
  base.title = std::string("verify batch ") + id;
  AvOffsetSvgBatchItem item;
  item.id = id;
  item.file_name = std::string(id) + ".svg";
  item.document = build_full_film_multitrack_peak_annotated_svg(
      doc_65s(), cfg, 260, base, label);
  return item;
}
std::vector<AvOffsetSvgBatchItem> make_batch_items() {
  return {make_item("drift_plus300", 300.0, "peak-plus300"),
          make_item("drift_minus200", -200.0, "peak-minus200"),
          make_item("drift_zero", 0.0, "peak-zero")};
}

void test_m10_svg_batch_verify() {
  TempDir tmp("wf_adv23_svg_batch_verify");
  const std::vector<AvOffsetSvgBatchItem> items =
      make_batch_items();
  const AvOffsetSvgBatchExport exported =
      export_av_offset_svg_batch(items, tmp.dir);
  CHECK(exported.ok());
  const AvOffsetSvgBatchVerification v =
      verify_av_offset_svg_batch(tmp.dir);
  CHECK(v.ok());
  CHECK(v.documents.size() == 3);
  CHECK(v.total_bytes == exported.total_bytes);
  CHECK(v.index_bytes ==
        static_cast<std::int64_t>(exported.index_json.size()));
  for (std::size_t i = 0; i < items.size(); ++i) {
    const AvOffsetSvgBatchVerifiedDocument& d = v.documents[i];
    CHECK(d.id == exported.entries[i].id);
    CHECK(d.bytes == exported.entries[i].bytes);
    CHECK(d.hash == exported.entries[i].hash);
    // Index carries peak at 3dp; parsed value agrees
    // with the export's full-precision peak to rounding.
    CHECK(std::abs(d.peak_ms - exported.entries[i].peak_ms) <=
          0.0005);
    CHECK(std::abs(d.peak_t_s - exported.entries[i].peak_t_s) <=
          0.0005);
    CHECK(d.peak_bucket_index ==
          exported.entries[i].peak_bucket_index);
    CHECK(d.label == exported.entries[i].label);
    CHECK(std::abs(d.label_peak_ms - d.peak_ms) <= 0.0051);
    CHECK(std::abs(d.label_peak_t_s - d.peak_t_s) <= 0.0051);
  }
  for (const std::string& line : v.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(v.lines, "M10_SVG_BATCH_VERIFY_DOCUMENT "
                              "id=drift_plus300"));
  CHECK(any_contains(v.lines, "peak_bucket_index_rederived="
                              "false"));
  CHECK(any_contains(v.lines, "real_gpu=NOT_VERIFIED"));
  // Verification is read-only and deterministic.
  CHECK(tmp.file_count() == 4);
  const AvOffsetSvgBatchVerification v2 =
      verify_av_offset_svg_batch(tmp.dir);
  CHECK((v2.ok() && v2.hash == v.hash && v2.lines == v.lines));
  // Missing directory / index refuse by name.
  TempDir absent("wf_adv23_svg_batch_absent");
  CHECK(contains(verify_av_offset_svg_batch(absent.dir).error,
                 "M10_SVG_BATCH_VERIFY_DIR_MISSING:"));
  fs::create_directories(absent.dir);
  CHECK(contains(verify_av_offset_svg_batch(absent.dir).error,
                 "M10_SVG_BATCH_VERIFY_INDEX_MISSING:"));
}

void test_m10_svg_batch_verify_tampering() {
  auto fresh_batch = [](TempDir& tmp) {
    const AvOffsetSvgBatchExport exported =
        export_av_offset_svg_batch(make_batch_items(), tmp.dir);
    CHECK(exported.ok());
    return exported;
  };
  {  // Tampered document byte (same size): hash refusal.
    TempDir tmp("wf_adv23_svg_verify_tamper");
    fresh_batch(tmp);
    const fs::path doc = tmp.dir / "drift_zero.svg";
    std::string svg = read_file(doc);
    svg[svg.size() / 2] =
        svg[svg.size() / 2] == '0' ? '1' : '0';
    CHECK(write_file(doc, svg));
    const AvOffsetSvgBatchVerification v =
        verify_av_offset_svg_batch(tmp.dir);
    CHECK((!v.ok() && v.lines.empty() && v.documents.empty()));
    CHECK(contains(v.error,
                   "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:"
                   "drift_zero"));
    std::printf("tamper refusal: %s\n", v.error.c_str());
  }
  {  // Truncated document: bytes refusal.
    TempDir tmp("wf_adv23_svg_verify_truncate");
    fresh_batch(tmp);
    const fs::path doc = tmp.dir / "drift_plus300.svg";
    CHECK(write_file(doc, read_file(doc).substr(0, 100)));
    CHECK(contains(verify_av_offset_svg_batch(tmp.dir).error,
                   "M10_SVG_BATCH_VERIFY_BYTES_MISMATCH:"
                   "drift_plus300"));
  }
  {  // Missing document.
    TempDir tmp("wf_adv23_svg_verify_missing");
    fresh_batch(tmp);
    fs::remove(tmp.dir / "drift_minus200.svg");
    CHECK(contains(verify_av_offset_svg_batch(tmp.dir).error,
                   "M10_SVG_BATCH_VERIFY_DOCUMENT_MISSING:"
                   "drift_minus200"));
  }
  {  // Extra file.
    TempDir tmp("wf_adv23_svg_verify_extra");
    fresh_batch(tmp);
    CHECK(write_file(tmp.dir / "stray.txt", "stray\n"));
    const AvOffsetSvgBatchVerification v =
        verify_av_offset_svg_batch(tmp.dir);
    CHECK(contains(v.error,
                   "M10_SVG_BATCH_VERIFY_EXTRA_FILE:stray.txt"));
    // Opting out of the extra-file gate verifies clean.
    AvOffsetSvgBatchVerifyConfig lax;
    lax.require_no_extra_files = false;
    CHECK(verify_av_offset_svg_batch(tmp.dir, lax).ok());
  }
  {  // Index peak tampered: label disagrees.
    TempDir tmp("wf_adv23_svg_verify_peak");
    const AvOffsetSvgBatchExport exported = fresh_batch(tmp);
    std::string index = exported.index_json;
    const std::string needle = "\"peak_ms\":";
    const std::size_t at = index.find(needle);
    CHECK(at != std::string::npos);
    index.replace(at + needle.size(), 1, "9");
    // Keep it a valid number shape regardless of sign.
    CHECK(write_file(tmp.dir / "index.json", index));
    const AvOffsetSvgBatchVerification v =
        verify_av_offset_svg_batch(tmp.dir);
    CHECK(!v.ok());
    CHECK((contains(v.error, "M10_SVG_BATCH_VERIFY_PEAK_") ||
          contains(v.error, "INDEX_JSON_INVALID")));
    std::printf("peak tamper refusal: %s\n", v.error.c_str());
  }
  {  // Index hash tampered.
    TempDir tmp("wf_adv23_svg_verify_index_hash");
    const AvOffsetSvgBatchExport exported = fresh_batch(tmp);
    std::string index = exported.index_json;
    const std::string needle = "\"hash\":\"";
    const std::size_t at = index.find(needle) + needle.size();
    index[at] = index[at] == '0' ? '1' : '0';
    CHECK(write_file(tmp.dir / "index.json", index));
    CHECK(contains(verify_av_offset_svg_batch(tmp.dir).error,
                   "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:"));
  }
  {  // Index count / schema / duplicate key / garbage.
    TempDir tmp("wf_adv23_svg_verify_index_shape");
    const AvOffsetSvgBatchExport exported = fresh_batch(tmp);
    std::string index = exported.index_json;
    const std::string count = "\"document_count\":3";
    index.replace(index.find(count), count.size(),
                  "\"document_count\":4");
    CHECK(write_file(tmp.dir / "index.json", index));
    CHECK(contains(verify_av_offset_svg_batch(tmp.dir).error,
                   "DOCUMENT_COUNT_MISMATCH"));
    index = exported.index_json;
    index.replace(index.find("m10_svg_batch_index.v1"),
                  std::string("m10_svg_batch_index.v1").size(),
                  "m10_svg_batch_index.v9");
    CHECK(write_file(tmp.dir / "index.json", index));
    CHECK(contains(verify_av_offset_svg_batch(tmp.dir).error,
                   "SCHEMA_MISMATCH"));
    index = exported.index_json;
    index.insert(1, "\"schema\":\"x\",");
    CHECK(write_file(tmp.dir / "index.json", index));
    CHECK(contains(verify_av_offset_svg_batch(tmp.dir).error,
                   "DUPLICATE_KEY:schema"));
    CHECK(write_file(tmp.dir / "index.json",
                     exported.index_json + "garbage"));
    CHECK(contains(verify_av_offset_svg_batch(tmp.dir).error,
                   "TRAILING_GARBAGE"));
    index = exported.index_json;
    index.replace(index.find("\"real_gpu\":\"NOT_VERIFIED\""),
                  std::string("\"real_gpu\":\"NOT_VERIFIED\"")
                      .size(),
                  "\"real_gpu\":\"VERIFIED\"");
    CHECK(write_file(tmp.dir / "index.json", index));
    CHECK(contains(verify_av_offset_svg_batch(tmp.dir).error,
                   "REAL_GPU_NOT_NOT_VERIFIED:VERIFIED"));
    // Untouched index verifies again (no state carried).
    CHECK(write_file(tmp.dir / "index.json",
                     exported.index_json));
    CHECK(verify_av_offset_svg_batch(tmp.dir).ok());
  }
}

// ---- AICL panel batch cursor sequence ----
AiclPanelRow make_pkg_row(const std::string& name,
                          const std::string& status,
                          AiclPanelStatusClass cls,
                          const std::string& error = "") {
  AiclPanelRow r;
  r.id = "pkg:" + name;
  r.kind = AiclPanelRowKind::Package;
  r.title = name;
  r.status = status;
  r.status_class = cls;
  r.detail = "loaded=1/1 failed=0 skipped=0 rolled_back=0";
  r.error = error;
  r.jump = aicl_parse_error_jump(error);
  return r;
}
std::vector<AiclPanelRow> pkg_rows(bool game_partial) {
  return {
      make_pkg_row("core-lib", "ALL_LOADED",
                   AiclPanelStatusClass::Ok),
      make_pkg_row("game",
                   game_partial ? "PARTIAL" : "ALL_LOADED",
                   game_partial ? AiclPanelStatusClass::Warn
                                : AiclPanelStatusClass::Ok,
                   game_partial ? "hud.aicl:1 parse error" : ""),
      make_pkg_row("solo-lib", "ALL_LOADED",
                   AiclPanelStatusClass::Ok),
  };
}
AiclPanelBatchCursorStep batch_step(
    const char* label, const AiclWidgetKeyboardNav& nav,
    const std::vector<AiclPanelRow>& rows,
    std::int64_t loaded, std::int64_t failed) {
  AiclPanelBatchCursorStep step;
  step.label = label;
  step.snapshot = render_aicl_panel_cursor_text(nav, rows);
  for (const AiclPanelRow& r : rows)
    step.package_statuses.emplace_back(r.title, r.status);
  step.batch_loaded = loaded;
  step.batch_failed = failed;
  step.batch_skipped = 0;
  return step;
}

void test_aicl_batch_cursor_sequence() {
  AiclWidgetKeyboardNav nav;
  AiclPanelPollDiffer differ;
  const std::vector<AiclPanelRow> good = pkg_rows(false);
  CHECK(nav.reset(good, "pkg:game", "pkg:game", 2).ok());
  CHECK(differ.poll(good).ok());
  std::vector<AiclPanelBatchCursorStep> steps;
  steps.push_back(batch_step("1-all-good", nav, good, 5, 0));
  // game breaks: PARTIAL isolated; the poll diff is
  // applied to the nav (advance19 survival rules) and
  // focus survives on the error row.
  const std::vector<AiclPanelRow> partial = pkg_rows(true);
  const AiclPanelPollDiff broken_diff = differ.poll(partial);
  CHECK(broken_diff.ok());
  CHECK(nav.apply(broken_diff, partial).ok());
  CHECK(nav.focused_id() == "pkg:game");
  steps.push_back(
      batch_step("2-game-partial", nav, partial, 4, 1));
  CHECK(steps.back().snapshot.focused_id == "pkg:game");
  CHECK(contains(steps.back().snapshot.text, "PARTIAL"));
  // Cursor up to core-lib, NextError back to game (its
  // first_error makes it the error row).
  CHECK(nav.handle_key(AiclNavKey::ArrowUp).ok());
  steps.push_back(
      batch_step("3-key-up-core", nav, partial, 4, 1));
  CHECK(steps.back().snapshot.focused_id == "pkg:core-lib");
  const AiclKeyboardNavResult next =
      nav.handle_key(AiclNavKey::NextError);
  CHECK((next.ok() && next.focused_after == "pkg:game"));
  steps.push_back(
      batch_step("4-next-error-game", nav, partial, 4, 1));
  // Fixed: poll diff applied, all ALL_LOADED, focus
  // stays on game, NextError refuses by name.
  const AiclPanelPollDiff fixed_diff = differ.poll(good);
  CHECK(fixed_diff.ok());
  CHECK(nav.apply(fixed_diff, good).ok());
  CHECK(nav.focused_id() == "pkg:game");
  steps.push_back(batch_step("5-fixed", nav, good, 5, 0));
  const AiclKeyboardNavResult no_error =
      nav.handle_key(AiclNavKey::NextError);
  CHECK(!no_error.ok());
  CHECK(contains(no_error.error, "AICL_KEY_NAV_NO_NEXT_ERROR"));
  steps.push_back(
      batch_step("6-next-error-refused", nav, good, 5, 0));
  CHECK(steps.back().snapshot.text ==
        steps[steps.size() - 2].snapshot.text);

  const AiclPanelBatchCursorSequence seq =
      build_aicl_panel_batch_cursor_sequence(steps);
  CHECK(seq.ok());
  CHECK(seq.steps.size() == 6);
  CHECK(!seq.ai_policy_widened);
  CHECK(seq.cursor_sequence.ok());
  CHECK(seq.cursor_sequence.steps.size() == 6);
  for (const std::string& line : seq.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(seq.lines, "game:PARTIAL"));
  CHECK(any_contains(seq.lines, "focus=pkg:game"));
  CHECK(any_contains(seq.lines, "ai_policy_widened=false"));
  const AiclPanelBatchCursorSequence seq2 =
      build_aicl_panel_batch_cursor_sequence(steps);
  CHECK((seq2.ok() && seq2.hash == seq.hash));
}

void test_aicl_batch_cursor_sequence_refusals() {
  AiclWidgetKeyboardNav nav;
  const std::vector<AiclPanelRow> good = pkg_rows(false);
  CHECK(nav.reset(good, "pkg:game", "pkg:game", 2).ok());
  const AiclPanelBatchCursorStep base =
      batch_step("1-all-good", nav, good, 5, 0);
  CHECK(build_aicl_panel_batch_cursor_sequence({base}).ok());
  CHECK(contains(build_aicl_panel_batch_cursor_sequence({})
                     .error,
                 "AICL_PANEL_BATCH_CURSOR_NO_STEPS"));
  {  // Unknown status.
    AiclPanelBatchCursorStep step = base;
    step.package_statuses[1].second = "SOMEWHAT_LOADED";
    const AiclPanelBatchCursorSequence seq =
        build_aicl_panel_batch_cursor_sequence({step});
    CHECK((!seq.ok() && seq.steps.empty() && seq.lines.empty()));
    CHECK(contains(seq.error, "STATUS_UNKNOWN"));
    CHECK(contains(seq.error, "game:SOMEWHAT_LOADED"));
  }
  {  // Row count != package count.
    AiclPanelBatchCursorStep step = base;
    step.package_statuses.pop_back();
    CHECK(contains(build_aicl_panel_batch_cursor_sequence(
                       {step})
                       .error,
                   "ROW_COUNT_MISMATCH"));
  }
  {  // All ALL_LOADED but failed>0: inconsistent.
    AiclPanelBatchCursorStep step = base;
    step.batch_failed = 1;
    CHECK(contains(build_aicl_panel_batch_cursor_sequence(
                       {step})
                       .error,
                   "STATUS_COUNT_INCONSISTENT"));
  }
  {  // Duplicate package.
    AiclPanelBatchCursorStep step = base;
    step.package_statuses[2].first = "game";
    CHECK(contains(build_aicl_panel_batch_cursor_sequence(
                       {step})
                       .error,
                   "DUPLICATE_PACKAGE"));
  }
  {  // Widened policy snapshot: advance22 gate refuses.
    AiclPanelBatchCursorStep step = base;
    step.snapshot.ai_policy_widened = true;
    const AiclPanelBatchCursorSequence seq =
        build_aicl_panel_batch_cursor_sequence({step});
    CHECK(!seq.ok());
    CHECK(contains(seq.error, "AI_POLICY_WIDENED"));
    CHECK(!seq.ai_policy_widened);
  }
  {  // Duplicate step label.
    CHECK(contains(build_aicl_panel_batch_cursor_sequence(
                       {base, base})
                       .error,
                   "DUPLICATE_LABEL"));
  }
}

// ---- M11 determinism verify+render gate ----
// Hand-built terminal reports through the advance21
// verifier (real std::thread batch: the demo tool).
ImportBatchProgressReport make_report(
    const std::vector<std::pair<std::string, std::string>>&
        terminal,
    int formal = 0) {
  ImportBatchProgressReport report;
  report.terminal_by_item = terminal;
  report.formal_assets_present = formal;
  std::int64_t seq = 0;
  for (const auto& [id, kind] : terminal) {
    ImportBatchProgressEvent e;
    e.sequence = ++seq;
    e.item_id = id;
    e.kind = kind == "DONE"
                 ? ImportBatchProgressKind::Done
                 : ImportBatchProgressKind::Failed;
    e.detail = kind == "DONE" ? "imported toy fixture"
                              : "toy failure " + id;
    report.events.push_back(e);
  }
  return report;
}
std::vector<std::pair<std::string, std::string>>
terminal_table(bool item0_failed = false) {
  std::vector<std::pair<std::string, std::string>> table;
  for (int i = 0; i < 8; ++i) {
    const bool failed =
        i == 2 || i == 5 || (item0_failed && i == 0);
    table.emplace_back("item" + std::to_string(i),
                       failed ? "FAILED" : "DONE");
  }
  return table;
}

void test_m11_verdict_render() {
  const ImportBatchProgressReport serial =
      make_report(terminal_table());
  const ImportBatchDeterminismVerdictRender r =
      verify_and_render_import_batch_determinism(
          {serial, serial}, {1, 4});
  CHECK(r.ok());
  CHECK(r.deterministic);
  CHECK(r.formal_assets_present == 0);
  CHECK(r.verdict.summaries.size() == 2);
  CHECK(r.verdict.summaries[0].canonical_hash ==
        r.verdict.summaries[1].canonical_hash);
  CHECK(r.verdict.summaries[0].done == 6);
  CHECK(r.verdict.summaries[0].failed == 2);
  CHECK(r.console.ok());
  CHECK(r.console.line_count == 8);
  for (const std::string& line : split_lines(r.console.text))
    CHECK(line.size() == 100);
  CHECK(contains(r.console.text,
                 "VERDICT deterministic=true workers=1,4"));
  CHECK(contains(r.console.text, "formal_assets_present=0"));
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  std::printf("M11_VERDICT_CONSOLE_BEGIN\n%s"
              "M11_VERDICT_CONSOLE_END\n",
              r.console.text.c_str());
  CHECK(any_contains(r.lines, "M11_VERDICT_RENDER workers=1,4"));
  CHECK(any_contains(r.lines, "deterministic=true"));
  const ImportBatchDeterminismVerdictRender r2 =
      verify_and_render_import_batch_determinism(
          {serial, serial}, {1, 4});
  CHECK((r2.ok() && r2.hash == r.hash &&
        r2.console.text == r.console.text));

  // Differing run: verdict renders deterministic=false
  // with the first differing worker count named; still
  // a successful render, never softened to true.
  const ImportBatchProgressReport mutated =
      make_report(terminal_table(true));
  const ImportBatchDeterminismVerdictRender diff =
      verify_and_render_import_batch_determinism(
          {serial, mutated}, {1, 4});
  CHECK(diff.ok());
  CHECK(!diff.deterministic);
  CHECK(contains(diff.console.text,
                 "VERDICT deterministic=false workers=1,4"));
  CHECK(contains(diff.console.text, "first_diff_workers=4"));
  CHECK(diff.formal_assets_present == 0);
}

void test_m11_verdict_render_refusals() {
  const ImportBatchProgressReport serial =
      make_report(terminal_table());
  // No runs: verdict refusal propagates by name.
  const ImportBatchDeterminismVerdictRender empty =
      verify_and_render_import_batch_determinism({}, {});
  CHECK((!empty.ok() && empty.lines.empty() &&
        empty.console.text.empty()));
  CHECK(contains(empty.error, "VERDICT_REFUSED"));
  CHECK(contains(empty.error,
                 "IMPORT_BATCH_DETERMINISM_NO_RUNS"));
  // Nonzero formal count: refused, no console text
  // normalising it.
  const ImportBatchProgressReport formal =
      make_report(terminal_table(), 1);
  const ImportBatchDeterminismVerdictRender formal_r =
      verify_and_render_import_batch_determinism(
          {serial, formal}, {1, 4});
  CHECK((!formal_r.ok() && formal_r.console.text.empty()));
  CHECK(contains(formal_r.error, "FORMAL_ASSETS_PRESENT"));
  // Bad console width: console refusal propagates.
  ImportBatchDeterminismConsoleConfig bad_width;
  bad_width.width = 63;
  const ImportBatchDeterminismVerdictRender width_r =
      verify_and_render_import_batch_determinism(
          {serial, serial}, {1, 4}, bad_width);
  CHECK((!width_r.ok() && width_r.lines.empty()));
  CHECK(contains(width_r.error, "CONSOLE_REFUSED"));
  CHECK(contains(width_r.error, "WIDTH_INVALID:63"));
  // Duplicate worker counts refuse in the verifier.
  CHECK(contains(verify_and_render_import_batch_determinism(
                     {serial, serial}, {4, 4})
                     .error,
                 "DUPLICATE_WORKERS"));
}

}  // namespace

int main() {
  test_m9_regression_dry_run();
  test_m9_regression_dry_refusals();
  test_m10_svg_batch_verify();
  test_m10_svg_batch_verify_tampering();
  test_aicl_batch_cursor_sequence();
  test_aicl_batch_cursor_sequence_refusals();
  test_m11_verdict_render();
  test_m11_verdict_render_refusals();
  std::printf("advance23 checks=%d failures=%d\n", g_checks,
              g_failures);
  if (g_failures == 0)
    std::printf("ADVANCE23_TESTS_OK\n");
  return g_failures == 0 ? 0 : 1;
}
