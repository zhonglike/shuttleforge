// Shuttleforge M9 fresh camera re-render fourth
// regression category demo (advance27, 2026-12-26):
// replays the four-category recommender regression
// set (synthetic_static / camera_motion / beach_v17
// / camera_fresh_rerender) through
// run_vbv_four_category_regression(). The fresh row
// is the advance26 measured fresh per-frame true
// re-render (240f 640x360, complexity mean=3.3811
// peak=4.2077 min=2.6028, tight_2p5m window
// 2677960<=cap3000000, PSNR 37.87dB, held=true,
// guarantees_window_cap=false, legacy red 3031632
// retained held=false). Probes: dropping the fresh
// category and drifting its pinned mean must both
// refuse by name. No encode/render runs here (the
// measured encode is the advance26 evidence);
// hardware encode / real GPU NOT_VERIFIED, carrier
// 0/4, template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m9_fresh_camera_regression_demo.cpp
//   -pthread -o /tmp/m9_fresh_camera_regression_demo
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance27.h"

using namespace wf::milestone;

namespace {
int refuse(const std::string& error) {
  std::fprintf(stderr,
               "M9_FRESH_CAMERA_REGRESSION_DEMO_FAILED:%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(
      stderr,
      "M9_FRESH_CAMERA_REGRESSION_DEMO_CHECK_FAILED:%s\n",
      what);
  return 3;
}
bool contains(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc != 1)
    return refuse(std::string("M9_DEMO_UNEXPECTED_ARG:") +
                  argv[1]);
  const std::vector<VbvMultiContentRegressionCase> cases =
      vbv_multi_content_regression_cases_four_categories();
  if (cases.size() != 4)
    return check_failed("case count != 4");
  const VbvFourCategoryRegression r =
      run_vbv_four_category_regression(cases);
  if (!r.ok()) return refuse(r.error);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  if (!r.passed || r.category_count != 4 ||
      !r.fresh_category_present ||
      r.regression.cases.size() != 4 ||
      r.legacy_failure_window_bps != 3'031'632 ||
      r.legacy_held || !r.legacy_retained)
    return check_failed("four-category shape drift");
  const VbvMultiContentRegressionCaseResult& fresh =
      r.regression.cases[3];
  if (fresh.category != "camera_fresh_rerender" ||
      !fresh.passed() || !fresh.held ||
      fresh.recommendation.recommendation.profile_name !=
          "tight_2p5m" ||
      fresh.recommendation.recommendation
          .guarantees_window_cap ||
      fresh.verification.measured_worst_window_bps !=
          2'677'960)
    return check_failed("fresh category verdict drift");

  // Probe 1: three-category set refuses by name.
  const VbvFourCategoryRegression three =
      run_vbv_four_category_regression(
          vbv_multi_content_regression_cases());
  if (three.ok() || !three.lines.empty() ||
      !contains(three.error,
                "CATEGORY_MISSING:camera_fresh_rerender"))
    return check_failed("missing fresh category not refused");
  std::printf("missing_fresh_category_refused: %s\n",
              three.error.c_str());
  // Probe 2: pinned fresh mean drift refuses by name.
  std::vector<VbvMultiContentRegressionCase> drifted = cases;
  drifted[3].probe_mean = 3.5000;
  const VbvFourCategoryRegression drift =
      run_vbv_four_category_regression(drifted);
  if (drift.ok() || !drift.lines.empty() ||
      !contains(drift.error,
                "FRESH_CASE_DRIFT field=probe_mean"))
    return check_failed("fresh drift not refused");
  std::printf("fresh_drift_refused: %s\n", drift.error.c_str());
  // Probe 3: expectation mismatch refuses by name.
  std::vector<VbvMultiContentRegressionCase> wrong = cases;
  wrong[0].expected_band = "HIGH_MEASURED";
  const VbvFourCategoryRegression mismatch =
      run_vbv_four_category_regression(wrong);
  if (mismatch.ok() || !mismatch.lines.empty() ||
      !contains(mismatch.error, "EXPECTATION_MISMATCH") ||
      !contains(mismatch.error, "field=band"))
    return check_failed("expectation mismatch not refused");
  std::printf("expectation_mismatch_refused: %s\n",
              mismatch.error.c_str());

  std::printf(
      "M9_FRESH_CAMERA_REGRESSION_DEMO_OK cases=4 "
      "categories=4 fresh_category=camera_fresh_rerender "
      "complexity_mean=3.3811 complexity_peak=4.2077 "
      "complexity_min=2.6028 frames=240 "
      "measured_worst_window_bps=2677960 "
      "window_cap_bps=3000000 measured_psnr_db=37.87 "
      "profile=tight_2p5m held=true "
      "guarantees_window_cap=false "
      "legacy_failure_window_bps=3031632 legacy_held=false "
      "legacy_retained=true passed=true "
      "hardware_encode=NOT_VERIFIED real_gpu=NOT_VERIFIED\n");
  return 0;
}
