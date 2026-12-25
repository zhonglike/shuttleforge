// Shuttleforge M9 four-category regression dry
// batch demo (advance28, 2026-12-26): replays three
// labelled four-category sets (synthetic_static /
// camera_motion / beach_v17 / camera_fresh_rerender)
// through run_vbv_four_category_dry_batch() as a dry
// batch -- no encode and no render runs here
// (dry_run=true, encode_runs=0, render_runs=0), the
// per-category summary writes fresh
// guarantees_window_cap=false out explicitly, and
// the legacy red 3031632 stays retained held=false.
// Probes: a non-dry batch, an expectation mismatch
// in a named batch, and a duplicate label must all
// refuse by name with no half summary. Hardware
// encode / real GPU NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m9_four_category_dry_batch_demo.cpp
//   -pthread -o /tmp/m9_four_category_dry_batch_demo
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance28.h"

using namespace wf::milestone;

namespace {
int refuse(const std::string& error) {
  std::fprintf(stderr,
               "M9_FOUR_CATEGORY_DRY_BATCH_DEMO_FAILED:%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(
      stderr,
      "M9_FOUR_CATEGORY_DRY_BATCH_DEMO_CHECK_FAILED:%s\n",
      what);
  return 3;
}
bool contains(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos;
}
VbvFourCategoryDryBatchInput dry_input(const char* label) {
  VbvFourCategoryDryBatchInput in;
  in.label = label;
  in.cases =
      vbv_multi_content_regression_cases_four_categories();
  return in;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc != 1)
    return refuse(std::string("M9_DEMO_UNEXPECTED_ARG:") +
                  argv[1]);
  const VbvFourCategoryDryBatch r =
      run_vbv_four_category_dry_batch(
          {dry_input("dry-a"), dry_input("dry-b"),
           dry_input("dry-c")});
  if (!r.ok()) return refuse(r.error);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  if (!r.passed || !r.dry_run || r.encode_runs != 0 ||
      r.render_runs != 0 || r.batch_count != 3 ||
      r.case_runs != 12 || r.category_summaries.size() != 4 ||
      r.legacy_failure_window_bps != 3'031'632 ||
      r.legacy_held || !r.legacy_retained)
    return check_failed("dry batch shape drift");
  const auto& fresh = r.category_summaries[3];
  if (fresh.category != "camera_fresh_rerender" ||
      fresh.runs != 3 || fresh.held != 3 ||
      fresh.guarantees_true != 0 ||
      fresh.guarantees_false != 3)
    return check_failed("fresh category summary drift");

  // Probe 1: non-dry batch refuses by name.
  VbvFourCategoryDryBatchInput wet = dry_input("wet");
  wet.dry_run = false;
  const VbvFourCategoryDryBatch wet_r =
      run_vbv_four_category_dry_batch(
          {dry_input("dry-a"), wet});
  if (wet_r.ok() || !wet_r.lines.empty() ||
      !wet_r.runs.empty() ||
      !contains(wet_r.error, "DRY_RUN_REQUIRED:batch=wet"))
    return check_failed("non-dry batch not refused");
  std::printf("non_dry_batch_refused: %s\n",
              wet_r.error.c_str());
  // Probe 2: expectation mismatch names batch+field.
  VbvFourCategoryDryBatchInput bad = dry_input("bad-band");
  bad.cases[0].expected_band = "HIGH_MEASURED";
  const VbvFourCategoryDryBatch bad_r =
      run_vbv_four_category_dry_batch(
          {dry_input("dry-a"), bad});
  if (bad_r.ok() || !bad_r.lines.empty() ||
      !contains(bad_r.error,
                "BATCH_REFUSED:batch=bad-band:index=1") ||
      !contains(bad_r.error, "EXPECTATION_MISMATCH") ||
      !contains(bad_r.error, "field=band"))
    return check_failed("expectation mismatch not refused");
  std::printf("expectation_mismatch_refused: %s\n",
              bad_r.error.c_str());
  // Probe 3: duplicate label refuses by name.
  const VbvFourCategoryDryBatch dup_r =
      run_vbv_four_category_dry_batch(
          {dry_input("dup"), dry_input("dup")});
  if (dup_r.ok() ||
      !contains(dup_r.error, "LABEL_DUPLICATE:label=dup"))
    return check_failed("duplicate label not refused");
  std::printf("duplicate_label_refused: %s\n",
              dup_r.error.c_str());

  std::printf(
      "M9_FOUR_CATEGORY_DRY_BATCH_DEMO_OK batches=3 "
      "case_runs=12 categories=4 passed=true dry_run=true "
      "encode_runs=0 render_runs=0 "
      "fresh_guarantees_window_cap=false "
      "legacy_failure_window_bps=3031632 legacy_held=false "
      "legacy_retained=true "
      "hardware_encode=NOT_VERIFIED real_gpu=NOT_VERIFIED\n");
  return 0;
}
