// M8-M11 advance twenty-second-cut tests (2026-12-26):
// M9 multi-content recommender regression set
// (synthetic_static range 0.9169..1.0422 -> default_2m
// held=true; camera_motion range 3.4511..6.9179 ->
// tight_2p5m guarantees=false held=true on the
// advance16 measured window 2829760bps; beach_v17
// exact mean 6.167257 / peak 29.717791 -> peak
// fallback default_2m held=true; legacy red 3031632bps
// held=false retained on every line set; a mutated
// expectation is a passed=false verdict naming
// case/field/expected/actual; missing category /
// duplicate case / observation-profile mismatch are
// named refusals. No encode runs in this test:
// observations are measured values replayed at unit
// level, labelled as such), M10 SVG batch export
// (three full-film peak-annotated documents exported
// with a fixed-key-order index JSON carrying per-
// document hash/bytes/peak; index bytes on disk equal
// the result; re-export over existing targets, a
// refused document, duplicate id/file, illegal file
// name and an empty batch all refuse by name and
// leave no half-finished batch or orphan index; XML
// well-formedness proven externally by ElementTree on
// the demo output), AICL panel cursor snapshot
// sequence (good -> broken -> fixed rows with keyboard
// cursor moves collected as one validated sequence,
// duplicate label / refused snapshot / widened policy
// refuse the whole sequence with no partial steps,
// ai_policy_widened=false; the REAL poll loop wiring
// is tools/aicl_panel_poll_cursor_demo.cpp), M11
// determinism verdict console text (deterministic=
// true and =false fixed-width renderings byte-checked
// for width, formal_assets_present=0 footer, nonzero
// formal / refused verdict / inconsistent flag /
// invalid width named refusals with no text; the
// verdicts come from the advance21 verifier over
// hand-built terminal reports -- real multi-worker
// batch determinism is advance21's test/demo).
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / hardware encode
// NOT_VERIFIED, carrier 0/4, template 0/7, READY NONE.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance22.cpp -pthread -o /tmp/t22
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance22.h"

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
std::uint64_t fnv1a(const std::string& s) {
  std::uint64_t h = 1469598103934665603ull;
  for (const unsigned char c : s) {
    h ^= c;
    h *= 1099511628211ull;
  }
  return h;
}
std::string hex64(std::uint64_t v) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%016llx",
                static_cast<unsigned long long>(v));
  return buf;
}

// ---- M9 multi-content regression ----
void test_m9_regression_table_and_run() {
  const std::vector<VbvMultiContentRegressionCase> cases =
      vbv_multi_content_regression_cases();
  CHECK(cases.size() == 3);
  CHECK(cases[0].category == "synthetic_static");
  CHECK(cases[1].category == "camera_motion");
  CHECK(cases[2].category == "beach_v17");
  // Provenance is named per row; range probes admit
  // they are not reported mean/peak pairs.
  for (const auto& c : cases) {
    CHECK(!c.source.empty());
    CHECK(!c.observation_source.empty());
    CHECK(c.observation_profile == c.expected_profile);
    CHECK(c.frame_pairs == 239);
    CHECK(c.window_cap_bps == 3'000'000);
  }
  CHECK(contains(cases[0].probe_kind,
                 "not_a_reported_mean_peak_pair"));
  CHECK(contains(cases[1].probe_kind,
                 "not_a_reported_mean_peak_pair"));
  CHECK(cases[2].probe_kind == "reported_mean_peak_exact");
  CHECK(cases[2].probe_mean == 6.167257);
  CHECK(cases[2].probe_peak == 29.717791);
  CHECK(contains(cases[0].source, "advance12"));
  CHECK(contains(cases[1].source, "advance16"));
  CHECK(contains(cases[2].source, "advance19"));

  const VbvMultiContentRegression run =
      run_vbv_multi_content_regression(cases);
  CHECK(run.ok());
  CHECK(run.passed);
  CHECK(run.cases.size() == 3);
  CHECK(run.legacy_failure_window_bps == 3'031'632);
  CHECK(!run.legacy_held);
  CHECK(run.legacy_retained);
  // Per-category recommended profile + held.
  CHECK(run.cases[0].recommendation.recommendation
            .profile_name == "default_2m");
  CHECK(run.cases[0].held);
  CHECK(run.cases[0].recommendation.recommendation
            .guarantees_window_cap);
  CHECK(run.cases[1].recommendation.recommendation
            .profile_name == "tight_2p5m");
  CHECK(run.cases[1].held);
  CHECK(!run.cases[1].recommendation.recommendation
             .guarantees_window_cap);
  CHECK(run.cases[1].verification.measured_worst_window_bps ==
        2'829'760);
  CHECK(run.cases[2].recommendation.base_profile_name ==
        "tight_2p5m");
  CHECK(run.cases[2].recommendation.recommendation
            .profile_name == "default_2m");
  CHECK(run.cases[2].recommendation.peak_fallback_applied);
  CHECK(run.cases[2].held);
  for (const auto& c : run.cases) CHECK(c.passed());
  CHECK(any_contains(run.lines, "M9_REGRESSION_CASE "
                                "id=synthetic_static_"
                                "default"));
  CHECK(any_contains(run.lines, "category=camera_motion"));
  CHECK(any_contains(run.lines, "category=beach_v17"));
  CHECK(any_contains(run.lines, "probe_mean=6.1673"));
  CHECK(any_contains(run.lines, "probe_peak=29.7178"));
  CHECK(any_contains(run.lines, "held=true passed=true"));
  CHECK(any_contains(run.lines,
                     "M9_REGRESSION_LEGACY "
                     "legacy_failure_window_bps=3031632 "
                     "legacy_held=false "
                     "legacy_retained=true"));
  CHECK(any_contains(run.lines, "M9_REGRESSION cases=3 "
                                "categories=3 passed=true"));
  CHECK(any_contains(run.lines, "real_encode=false"));
  for (const std::string& line : run.lines)
    std::printf("%s\n", line.c_str());

  const VbvMultiContentRegression run2 =
      run_vbv_multi_content_regression(
          vbv_multi_content_regression_cases());
  CHECK(run2.hash == run.hash);  // deterministic
  CHECK(run2.lines == run.lines);
}

void test_m9_regression_mismatch_and_refusals() {
  // Mutated expectation: passed=false verdict naming
  // case/field/expected/actual, legacy still retained.
  std::vector<VbvMultiContentRegressionCase> mutated =
      vbv_multi_content_regression_cases();
  mutated[1].expected_profile = "default_2m";
  mutated[1].observation_profile = "default_2m";
  mutated[2].expected_held = false;
  const VbvMultiContentRegression bad =
      run_vbv_multi_content_regression(mutated);
  CHECK(bad.ok());
  CHECK(!bad.passed);
  CHECK(!bad.cases[1].passed());
  CHECK(any_contains(bad.lines,
                     "M9_REGRESSION_MISMATCH "
                     "case=camera_motion_tight "
                     "field=profile expected=default_2m "
                     "actual=tight_2p5m"));
  CHECK(any_contains(bad.lines,
                     "case=beach_v17_peak_fallback "
                     "field=held expected=false "
                     "actual=true"));
  CHECK(any_contains(bad.lines, "passed=false"));
  CHECK(bad.legacy_failure_window_bps == 3'031'632);
  CHECK(bad.legacy_retained);

  CHECK(contains(run_vbv_multi_content_regression({}).error,
                 "M9_REGRESSION_NO_CASES"));
  // Missing a category refuses by name.
  std::vector<VbvMultiContentRegressionCase> subset =
      vbv_multi_content_regression_cases();
  subset.pop_back();
  const VbvMultiContentRegression missing =
      run_vbv_multi_content_regression(subset);
  CHECK((!missing.ok() && missing.lines.empty()));
  CHECK(contains(missing.error,
                 "M9_REGRESSION_CATEGORY_MISSING:beach_v17"));
  // ...unless the caller explicitly waives the set rule.
  VbvMultiContentRegressionConfig waive;
  waive.require_three_categories = false;
  CHECK(run_vbv_multi_content_regression(subset, waive)
            .passed);
  // Duplicate case id.
  std::vector<VbvMultiContentRegressionCase> dup =
      vbv_multi_content_regression_cases();
  dup.push_back(dup[0]);
  CHECK(contains(run_vbv_multi_content_regression(dup).error,
                 "M9_REGRESSION_DUPLICATE_CASE:"
                 "synthetic_static_default"));
  // Observation of another profile cannot verify.
  std::vector<VbvMultiContentRegressionCase> wrong_obs =
      vbv_multi_content_regression_cases();
  wrong_obs[2].observation_profile = "tight_2p5m";
  CHECK(contains(
      run_vbv_multi_content_regression(wrong_obs).error,
      "M9_REGRESSION_OBSERVATION_PROFILE_MISMATCH:"
      "beach_v17_peak_fallback:observation=tight_2p5m:"
      "expected=default_2m"));
  // Provenance stripped / unknown expected profile.
  std::vector<VbvMultiContentRegressionCase> no_source =
      vbv_multi_content_regression_cases();
  no_source[0].source.clear();
  CHECK(contains(
      run_vbv_multi_content_regression(no_source).error,
      "M9_REGRESSION_CASE_PROVENANCE_MISSING:"));
  std::vector<VbvMultiContentRegressionCase> unknown =
      vbv_multi_content_regression_cases();
  unknown[0].expected_profile = "ultra_9m";
  unknown[0].observation_profile = "ultra_9m";
  CHECK(contains(
      run_vbv_multi_content_regression(unknown).error,
      "M9_REGRESSION_EXPECTED_PROFILE_UNKNOWN:"));
  // Invalid probe statistics refuse through the case.
  std::vector<VbvMultiContentRegressionCase> invalid =
      vbv_multi_content_regression_cases();
  invalid[0].probe_peak = 0.5;  // peak below probe mean
  const VbvMultiContentRegression invalid_run =
      run_vbv_multi_content_regression(invalid);
  CHECK((!invalid_run.ok() && invalid_run.lines.empty()));
  CHECK(contains(invalid_run.error,
                 "M9_REGRESSION_CASE_REFUSED:"
                 "synthetic_static_default:"));
}

// ---- M10 SVG batch export ----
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
FullFilmMultitrackPeakAnnotatedSvg make_doc(double drift_ppm,
                                            const char* title,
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
  base.title = title;
  return build_full_film_multitrack_peak_annotated_svg(
      doc_65s(), cfg, 260, base, label);
}
std::vector<AvOffsetSvgBatchItem> make_batch_items() {
  return {
      {"drift_plus300", "drift_plus300.svg",
       make_doc(300.0, "batch drift +300ppm", "peak")},
      {"drift_minus200", "drift_minus200.svg",
       make_doc(-200.0, "batch drift -200ppm", "peak")},
      {"drift_zero", "drift_zero.svg",
       make_doc(0.0, "batch drift 0ppm", "peak")},
  };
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

void test_m10_svg_batch_export() {
  TempDir tmp("wf_adv22_svg_batch");
  const std::vector<AvOffsetSvgBatchItem> items =
      make_batch_items();
  for (const auto& item : items) CHECK(item.document.ok());
  const AvOffsetSvgBatchExport r =
      export_av_offset_svg_batch(items, tmp.dir);
  CHECK(r.ok());
  CHECK(r.entries.size() == 3);
  CHECK(tmp.file_count() == 4);  // 3 svg + index.json
  std::int64_t total = 0;
  for (std::size_t i = 0; i < items.size(); ++i) {
    const AvOffsetSvgBatchEntry& e = r.entries[i];
    const std::string on_disk =
        read_file(tmp.dir / e.file_name);
    CHECK(on_disk == items[i].document.annotated.svg);
    CHECK(e.bytes ==
          static_cast<std::int64_t>(on_disk.size()));
    CHECK(e.hash == fnv1a(on_disk));
    CHECK(e.peak_ms == items[i].document.annotated.peak_ms);
    CHECK(e.peak_bucket_index ==
          items[i].document.annotated.peak_bucket_index);
    total += e.bytes;
    // Index carries hash/bytes/peak per document.
    CHECK(contains(r.index_json,
                   ("\"hash\":\"" + hex64(e.hash) + "\"")
                       .c_str()));
    CHECK(contains(r.index_json,
                   ("\"bytes\":" + std::to_string(e.bytes))
                       .c_str()));
  }
  CHECK(r.total_bytes == total);
  CHECK(read_file(tmp.dir / "index.json") == r.index_json);
  // Fixed key order: schema < document_count <
  // total_bytes < documents < id < file < bytes < hash
  // < peak_ms < peak_t_s < peak_bucket_index < label <
  // real_gpu.
  const char* keys[] = {"\"schema\"",   "\"document_count\"",
                        "\"total_bytes\"", "\"documents\"",
                        "\"id\"",       "\"file\"",
                        "\"bytes\"",    "\"hash\"",
                        "\"peak_ms\"",  "\"peak_t_s\"",
                        "\"peak_bucket_index\"", "\"label\"",
                        "\"real_gpu\""};
  std::size_t pos = 0;
  for (const char* key : keys) {
    const std::size_t found = r.index_json.find(key, pos);
    CHECK(found != std::string::npos);
    pos = found + 1;
  }
  CHECK(contains(r.index_json,
                 "\"schema\":\"weftforge.m10_svg_batch_"
                 "index.v1\""));
  CHECK(contains(r.index_json, "\"document_count\":3"));
  CHECK(contains(r.index_json,
                 "\"real_gpu\":\"NOT_VERIFIED\""));
  CHECK((!r.index_json.empty() && r.index_json.back() == '\n'));
  CHECK(any_contains(r.lines, "M10_SVG_BATCH_DOCUMENT "
                              "id=drift_plus300"));
  CHECK(any_contains(r.lines, "M10_SVG_BATCH_EXPORT "
                              "documents=3"));
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  std::printf("M10_SVG_BATCH_INDEX %s", r.index_json.c_str());
  // The dissolve offset (-41.67ms) dominates the drift
  // term at every drift sign; the peak bucket/time is
  // what moves between documents.
  for (const auto& e : r.entries) CHECK(e.peak_ms < -41.0);
  CHECK(r.entries[0].peak_bucket_index == 259);
  CHECK(r.entries[1].peak_bucket_index !=
        r.entries[0].peak_bucket_index);
  CHECK(r.entries[2].peak_t_s < r.entries[0].peak_t_s);

  // Deterministic: same items, fresh dir, same index.
  TempDir tmp2("wf_adv22_svg_batch_again");
  const AvOffsetSvgBatchExport r2 =
      export_av_offset_svg_batch(make_batch_items(), tmp2.dir);
  CHECK(r2.ok());
  CHECK(r2.index_json == r.index_json);
  CHECK(r2.hash == r.hash);
}

void test_m10_svg_batch_refusals_no_partial() {
  // Re-export over existing targets: named refusal,
  // original index untouched.
  TempDir tmp("wf_adv22_svg_batch_clobber");
  const AvOffsetSvgBatchExport first =
      export_av_offset_svg_batch(make_batch_items(), tmp.dir);
  CHECK(first.ok());
  const AvOffsetSvgBatchExport again =
      export_av_offset_svg_batch(make_batch_items(), tmp.dir);
  CHECK(!again.ok());
  CHECK(contains(again.error,
                 "M10_SVG_BATCH_TARGET_EXISTS:"));
  CHECK((again.entries.empty() && again.index_json.empty()));
  CHECK(read_file(tmp.dir / "index.json") == first.index_json);
  CHECK(tmp.file_count() == 4);

  // One refused document poisons the whole batch:
  // nothing is written, not even the good documents.
  TempDir tmp_bad("wf_adv22_svg_batch_bad_doc");
  std::vector<AvOffsetSvgBatchItem> items = make_batch_items();
  items[1].document = make_doc(-200.0, "bad label", "");
  CHECK(!items[1].document.ok());
  const AvOffsetSvgBatchExport bad =
      export_av_offset_svg_batch(items, tmp_bad.dir);
  CHECK(!bad.ok());
  CHECK(contains(bad.error,
                 "M10_SVG_BATCH_DOCUMENT_REFUSED:"
                 "drift_minus200:"));
  CHECK(tmp_bad.file_count() == 0);

  // Shape refusals also write nothing.
  TempDir tmp_shape("wf_adv22_svg_batch_shape");
  CHECK(contains(export_av_offset_svg_batch({}, tmp_shape.dir)
                     .error,
                 "M10_SVG_BATCH_NO_DOCUMENTS"));
  std::vector<AvOffsetSvgBatchItem> dup_id =
      make_batch_items();
  dup_id[1].id = dup_id[0].id;
  CHECK(contains(
      export_av_offset_svg_batch(dup_id, tmp_shape.dir).error,
      "M10_SVG_BATCH_DUPLICATE_ID:drift_plus300"));
  std::vector<AvOffsetSvgBatchItem> dup_file =
      make_batch_items();
  dup_file[1].file_name = dup_file[0].file_name;
  CHECK(contains(export_av_offset_svg_batch(dup_file,
                                            tmp_shape.dir)
                     .error,
                 "M10_SVG_BATCH_DUPLICATE_FILE:"));
  std::vector<AvOffsetSvgBatchItem> bad_name =
      make_batch_items();
  bad_name[0].file_name = "../escape.svg";
  CHECK(contains(export_av_offset_svg_batch(bad_name,
                                            tmp_shape.dir)
                     .error,
                 "M10_SVG_BATCH_FILE_NAME_INVALID:"));
  std::vector<AvOffsetSvgBatchItem> bad_id =
      make_batch_items();
  bad_id[0].id = "bad id!";
  CHECK(contains(
      export_av_offset_svg_batch(bad_id, tmp_shape.dir).error,
      "M10_SVG_BATCH_ID_INVALID:"));
  AvOffsetSvgBatchConfig bad_index;
  bad_index.index_file_name = "index.txt";
  CHECK(contains(export_av_offset_svg_batch(
                     make_batch_items(), tmp_shape.dir,
                     bad_index)
                     .error,
                 "M10_SVG_BATCH_INDEX_NAME_INVALID:"));
  CHECK(tmp_shape.file_count() == 0);
}

// ---- AICL cursor snapshot sequence ----
AiclPanelRow make_row(const std::string& id,
                      const std::string& status,
                      AiclPanelStatusClass cls,
                      const std::string& detail = "",
                      const std::string& error = "") {
  AiclPanelRow r;
  r.id = id;
  r.kind = AiclPanelRowKind::Script;
  r.title = id.substr(id.find(':') + 1);
  r.status = status;
  r.status_class = cls;
  r.detail = detail;
  r.error = error;
  r.jump = aicl_parse_error_jump(error);
  return r;
}

void test_aicl_cursor_sequence() {
  std::vector<AiclPanelRow> good = {
      make_row("script:hud", "LOADED",
               AiclPanelStatusClass::Ok, "hud.aicl v1 active"),
      make_row("script:quest", "LOADED",
               AiclPanelStatusClass::Ok,
               "quest.aicl v1 active"),
      make_row("script:minimap", "LOADED",
               AiclPanelStatusClass::Ok,
               "minimap.aicl v1 active"),
  };
  AiclWidgetKeyboardNav nav;
  CHECK(nav.reset(good, "script:hud", "script:hud", 2).ok());
  std::vector<AiclPanelCursorSequenceStep> steps;
  auto snap = [&steps, &nav](
                  const char* label,
                  const std::vector<AiclPanelRow>& rows) {
    steps.push_back(
        {label, render_aicl_panel_cursor_text(nav, rows)});
  };
  snap("1-good", good);
  CHECK(nav.handle_key(AiclNavKey::ArrowDown).ok());
  snap("2-key-down-quest", good);

  // Break the focused script: poll diff applied, focus
  // survives on the rolled-back row.
  std::vector<AiclPanelRow> broken = good;
  broken[1] = make_row(
      "script:quest", "ROLLED_BACK",
      AiclPanelStatusClass::Warn, "quest.aicl v1 active",
      "AICL_HOT_RELOAD_ROLLED_BACK quest.aicl:1:5");
  AiclPanelPollDiffer differ;
  CHECK(differ.poll(good).ok());
  const AiclPanelPollDiff diff_broken = differ.poll(broken);
  CHECK(diff_broken.ok());
  CHECK(diff_broken.changed.size() == 1);
  CHECK(nav.apply(diff_broken, broken).ok());
  snap("3-broken-quest", broken);
  CHECK(nav.handle_key(AiclNavKey::ArrowDown).ok());
  snap("4-key-down-minimap", broken);
  CHECK(nav.handle_key(AiclNavKey::ArrowUp).ok());
  snap("5-key-up-quest", broken);

  // Fix it: back to OK at v2, focus still on quest.
  std::vector<AiclPanelRow> fixed = broken;
  fixed[1] = make_row("script:quest", "LOADED",
                      AiclPanelStatusClass::Ok,
                      "quest.aicl v2 active");
  const AiclPanelPollDiff diff_fixed = differ.poll(fixed);
  CHECK((diff_fixed.ok() && diff_fixed.changed.size() == 1));
  CHECK(nav.apply(diff_fixed, fixed).ok());
  snap("6-fixed-quest", fixed);
  // NextError now refuses by name; snapshot unchanged.
  const AiclKeyboardNavResult no_error =
      nav.handle_key(AiclNavKey::NextError);
  CHECK(!no_error.ok());
  CHECK(contains(no_error.error, "AICL_KEY_NAV_NO_NEXT_ERROR"));
  snap("7-next-error-refused", fixed);

  const AiclPanelCursorSequence seq =
      build_aicl_panel_cursor_sequence(steps);
  CHECK(seq.ok());
  CHECK(seq.steps.size() == 7);
  CHECK(!seq.ai_policy_widened);
  CHECK(contains(kAiclPanelCursorAiPolicyNote,
                 "not authorized"));
  const char* expect_focus[] = {
      "script:hud",   "script:quest", "script:quest",
      "script:minimap", "script:quest", "script:quest",
      "script:quest"};
  for (std::size_t i = 0; i < seq.steps.size(); ++i) {
    const AiclPanelCursorText& s = seq.steps[i].snapshot;
    CHECK(s.ok());
    CHECK(s.focused_id == expect_focus[i]);
    CHECK(s.selected_id == "script:hud");
    CHECK(!s.ai_policy_widened);
    for (const std::string& line : split_lines(s.text))
      CHECK(line.size() == 80);
  }
  // Cursor marker sits on the focused row line
  // (header 3 lines + row index).
  CHECK(split_lines(seq.steps[0].snapshot.text)[3].rfind(
            ">* ", 0) == 0);
  CHECK(split_lines(seq.steps[2].snapshot.text)[4].rfind(
            ">  ", 0) == 0);
  CHECK(contains(seq.steps[2].snapshot.text, "ROLLED_BACK"));
  CHECK(contains(seq.steps[2].snapshot.text, "WARN"));
  CHECK(contains(seq.steps[5].snapshot.text, "v2 active"));
  // Refused key step is byte-identical to the fixed one.
  CHECK(seq.steps[6].snapshot.text ==
        seq.steps[5].snapshot.text);
  CHECK(seq.steps[6].snapshot.hash ==
        seq.steps[5].snapshot.hash);
  // Good/broken/fixed snapshots all differ.
  CHECK(seq.steps[0].snapshot.hash !=
        seq.steps[2].snapshot.hash);
  CHECK(seq.steps[2].snapshot.hash !=
        seq.steps[5].snapshot.hash);
  CHECK(any_contains(seq.lines, "AICL_PANEL_CURSOR_STEP "
                                "index=2 label=3-broken-"
                                "quest"));
  CHECK(any_contains(seq.lines, "focus=script:minimap"));
  CHECK(any_contains(seq.lines,
                     "AICL_PANEL_CURSOR_SEQUENCE steps=7 "
                     "ai_policy_widened=false"));
  for (const std::string& line : seq.lines)
    std::printf("%s\n", line.c_str());

  const AiclPanelCursorSequence seq2 =
      build_aicl_panel_cursor_sequence(steps);
  CHECK(seq2.hash == seq.hash);  // deterministic
}

void test_aicl_cursor_sequence_refusals() {
  const std::vector<AiclPanelRow> rows = {make_row(
      "script:hud", "LOADED", AiclPanelStatusClass::Ok, "v1")};
  const AiclPanelCursorText good =
      render_aicl_panel_cursor_text(rows, "script:hud",
                                    "script:hud");
  CHECK(good.ok());
  CHECK(contains(build_aicl_panel_cursor_sequence({}).error,
                 "AICL_PANEL_CURSOR_SEQUENCE_NO_STEPS"));
  const AiclPanelCursorSequence dup =
      build_aicl_panel_cursor_sequence(
          {{"step", good}, {"step", good}});
  CHECK((!dup.ok() && dup.steps.empty() && dup.lines.empty()));
  CHECK(contains(dup.error,
                 "AICL_PANEL_CURSOR_SEQUENCE_DUPLICATE_"
                 "LABEL:step"));
  CHECK(contains(build_aicl_panel_cursor_sequence(
                     {{"", good}})
                     .error,
                 "AICL_PANEL_CURSOR_SEQUENCE_LABEL_EMPTY:0"));
  CHECK(contains(build_aicl_panel_cursor_sequence(
                     {{"bad\nlabel", good}})
                     .error,
                 "LABEL_CONTROL_CHAR"));
  AiclPanelCursorText refused_snap;
  refused_snap.error = "AICL_PANEL_CURSOR_EMPTY_PANEL";
  const AiclPanelCursorSequence refused =
      build_aicl_panel_cursor_sequence(
          {{"1-good", good}, {"2-bad", refused_snap}});
  CHECK((!refused.ok() && refused.steps.empty()));
  CHECK(contains(refused.error,
                 "AICL_PANEL_CURSOR_SEQUENCE_SNAPSHOT_"
                 "REFUSED:2-bad:AICL_PANEL_CURSOR_EMPTY_"
                 "PANEL"));
  AiclPanelCursorText widened = good;
  widened.ai_policy_widened = true;
  CHECK(contains(build_aicl_panel_cursor_sequence(
                     {{"1-widened", widened}})
                     .error,
                 "AI_POLICY_WIDENED"));
  AiclPanelCursorText ragged = good;
  ragged.text += "short\n";
  ragged.line_count += 1;
  CHECK(contains(build_aicl_panel_cursor_sequence(
                     {{"1-ragged", ragged}})
                     .error,
                 "LINE_WIDTH_MISMATCH"));
}

// ---- M11 determinism console text ----
// Hand-built terminal reports through the advance21
// verifier (real multi-worker batch: advance21).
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

void test_m11_determinism_console() {
  const ImportBatchProgressReport serial =
      make_report(terminal_table());
  const ImportBatchWorkerDeterminism verdict =
      verify_import_batch_worker_determinism(
          {serial, serial, serial}, {1, 2, 4});
  CHECK((verdict.ok() && verdict.deterministic));
  const ImportBatchDeterminismConsoleText text =
      render_import_batch_determinism_console_text(verdict);
  CHECK(text.ok());
  CHECK(text.deterministic);
  CHECK(text.formal_assets_present == 0);
  CHECK(text.line_count == 9);
  for (const std::string& line : split_lines(text.text))
    CHECK(line.size() == 100);
  CHECK(contains(text.text, "M11 BATCH DETERMINISM runs=3 "
                            "workers=1,2,4"));
  CHECK(contains(text.text, "VERDICT deterministic=true "
                            "workers=1,2,4"));
  CHECK(contains(text.text, "formal_assets_present=0 "
                            "items=8"));
  CHECK(!contains(text.text, "first_diff"));
  std::printf("M11_DETERMINISM_CONSOLE_BEGIN\n%s"
              "M11_DETERMINISM_CONSOLE_END\n",
              text.text.c_str());
  const ImportBatchDeterminismConsoleText text2 =
      render_import_batch_determinism_console_text(verdict);
  CHECK(text2.hash == text.hash);  // deterministic
  CHECK(text2.text == text.text);
  // Narrow width: every line exactly 64.
  ImportBatchDeterminismConsoleConfig narrow;
  narrow.width = 64;
  const ImportBatchDeterminismConsoleText n =
      render_import_batch_determinism_console_text(verdict,
                                                   narrow);
  CHECK(n.ok());
  for (const std::string& line : split_lines(n.text))
    CHECK(line.size() == 64);
  CHECK(contains(n.text, "deterministic=true"));

  // Mismatch verdict renders deterministic=false with
  // the first differing run named.
  const ImportBatchProgressReport mutated =
      make_report(terminal_table(true));
  const ImportBatchWorkerDeterminism mismatch =
      verify_import_batch_worker_determinism(
          {serial, mutated}, {1, 2});
  CHECK((mismatch.ok() && !mismatch.deterministic));
  const ImportBatchDeterminismConsoleText false_text =
      render_import_batch_determinism_console_text(mismatch);
  CHECK(false_text.ok());
  CHECK(!false_text.deterministic);
  for (const std::string& line :
       split_lines(false_text.text))
    CHECK(line.size() == 100);
  CHECK(contains(false_text.text,
                 "VERDICT deterministic=false workers=1,2"));
  CHECK(contains(false_text.text, "first_diff_index=1"));
  CHECK(contains(false_text.text, "first_diff_workers=2"));
  CHECK(contains(false_text.text, "formal_assets_present=0"));
  std::printf("M11_DETERMINISM_CONSOLE_FALSE_BEGIN\n%s"
              "M11_DETERMINISM_CONSOLE_FALSE_END\n",
              false_text.text.c_str());
}

void test_m11_determinism_console_refusals() {
  const ImportBatchProgressReport serial =
      make_report(terminal_table());
  const ImportBatchWorkerDeterminism verdict =
      verify_import_batch_worker_determinism(
          {serial, serial}, {1, 2});
  CHECK(verdict.ok());

  ImportBatchDeterminismConsoleConfig bad_width;
  bad_width.width = 63;
  const ImportBatchDeterminismConsoleText width_refused =
      render_import_batch_determinism_console_text(verdict,
                                                   bad_width);
  CHECK((!width_refused.ok() && width_refused.text.empty()));
  CHECK(contains(width_refused.error,
                 "IMPORT_BATCH_DETERMINISM_CONSOLE_WIDTH_"
                 "INVALID:63"));
  bad_width.width = 241;
  CHECK(contains(render_import_batch_determinism_console_text(
                     verdict, bad_width)
                     .error,
                 "WIDTH_INVALID:241"));

  // Nonzero formal count: named refusal, no footer
  // normalising it, no text at all.
  ImportBatchWorkerDeterminism formal = verdict;
  formal.formal_assets_present = 1;
  const ImportBatchDeterminismConsoleText formal_text =
      render_import_batch_determinism_console_text(formal);
  CHECK((!formal_text.ok() && formal_text.text.empty()));
  CHECK(contains(formal_text.error,
                 "IMPORT_BATCH_DETERMINISM_CONSOLE_FORMAL_"
                 "ASSETS_PRESENT:1:expected=0"));
  ImportBatchWorkerDeterminism formal_run = verdict;
  formal_run.summaries[1].formal_assets_present = 2;
  CHECK(contains(render_import_batch_determinism_console_text(
                     formal_run)
                     .error,
                 "FORMAL_ASSETS_PRESENT:index=1:2:"
                 "expected=0"));

  // Refused verdict propagates by name.
  const ImportBatchWorkerDeterminism refused_verdict =
      verify_import_batch_worker_determinism({}, {});
  CHECK(!refused_verdict.ok());
  CHECK(contains(render_import_batch_determinism_console_text(
                     refused_verdict)
                     .error,
                 "IMPORT_BATCH_DETERMINISM_CONSOLE_VERDICT_"
                 "REFUSED:IMPORT_BATCH_DETERMINISM_NO_RUNS"));

  // Flag inconsistent with its own summaries refuses
  // instead of rendering a lying verdict line.
  ImportBatchWorkerDeterminism lying = verdict;
  lying.deterministic = false;
  const ImportBatchDeterminismConsoleText lying_text =
      render_import_batch_determinism_console_text(lying);
  CHECK((!lying_text.ok() && lying_text.text.empty()));
  CHECK(contains(lying_text.error,
                 "IMPORT_BATCH_DETERMINISM_CONSOLE_"
                 "INCONSISTENT:deterministic=false:"
                 "summaries_equal=true"));
  ImportBatchWorkerDeterminism empty;
  CHECK(contains(render_import_batch_determinism_console_text(
                     empty)
                     .error,
                 "IMPORT_BATCH_DETERMINISM_CONSOLE_SHAPE_"
                 "INVALID"));
}

}  // namespace

int main() {
  test_m9_regression_table_and_run();
  test_m9_regression_mismatch_and_refusals();
  test_m10_svg_batch_export();
  test_m10_svg_batch_refusals_no_partial();
  test_aicl_cursor_sequence();
  test_aicl_cursor_sequence_refusals();
  test_m11_determinism_console();
  test_m11_determinism_console_refusals();
  std::printf("advance22 checks=%d failures=%d\n", g_checks,
              g_failures);
  if (g_failures == 0)
    std::printf("ADVANCE22_TESTS_OK\n");
  return g_failures == 0 ? 0 : 1;
}
