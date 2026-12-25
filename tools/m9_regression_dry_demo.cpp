// Shuttleforge M9 regression capture-chain dry demo
// (advance23, 2026-12-26): the advance22 three-category
// recommender regression set (synthetic_static /
// camera_motion / beach_v17) auto-run through the
// peak-anchored recommender plus the capture chain
// dry -- constructed per-frame complexity series
// (labelled constructed, never measured frames),
// plan_encode at the recommended profile bitrate,
// strict-VBV GOP reallocation and apply-back with
// total conservation. No encode runs
// (real_encode=false); measured held is not evaluated
// in a dry run. tight_2p5m guarantees_window_cap=false
// is written out with its bound-exceeds-cap validation
// error; the legacy red 3031632bps stays
// legacy_retained=true / legacy_held=false. Exit 0
// with M9_REGRESSION_DRY_DEMO_OK, 2 on a named refusal
// (including an expectation mismatch), 3 on a failed
// self-check. Hardware encode / real GPU NOT_VERIFIED,
// carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m9_regression_dry_demo.cpp -pthread
//   -o /tmp/m9_regression_dry_demo
#include <cstdio>
#include <string>

#include "weftforge/render/m8_m11_advance23.h"

using namespace wf::milestone;

namespace {
int refuse(const std::string& error) {
  std::fprintf(stderr, "M9_REGRESSION_DRY_DEMO_FAILED:%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M9_REGRESSION_DRY_DEMO_CHECK_FAILED:%s\n",
               what);
  return 3;
}
bool any_contains(const VbvRegressionDryRun& r,
                  const char* needle) {
  for (const std::string& line : r.lines)
    if (line.find(needle) != std::string::npos) return true;
  return false;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc != 1)
    return refuse(std::string("M9_DEMO_UNEXPECTED_ARG:") +
                  argv[1]);
  const VbvRegressionDryRun r =
      run_vbv_regression_capture_chain_dry();
  if (!r.ok()) return refuse(r.error);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());

  if (r.cases.size() != 3 || !r.passed)
    return check_failed("expected 3 passed dry cases");
  const char* categories[] = {"synthetic_static",
                              "camera_motion", "beach_v17"};
  const char* profiles[] = {kVbvProfileDefaultName,
                            kVbvProfileTightName,
                            kVbvProfileDefaultName};
  for (std::size_t i = 0; i < r.cases.size(); ++i) {
    const VbvRegressionDryCaseResult& c = r.cases[i];
    if (c.category != categories[i] ||
        c.profile_name != profiles[i] || !c.passed())
      return check_failed("category/profile drift");
    if (c.plan_total_bits != c.applied_total_bits ||
        c.plan_total_bits <= 0)
      return check_failed("dry totals not conserved");
  }
  if (r.cases[1].guarantees_window_cap ||
      r.tight_guarantees_window_cap)
    return check_failed(
        "tight_2p5m guarantees must stay false");
  if (!r.cases[2].recommendation.peak_fallback_applied)
    return check_failed("beach peak fallback missing");
  if (r.legacy_failure_window_bps != 3'031'632 ||
      r.legacy_held || !r.legacy_retained)
    return check_failed("legacy red not retained");
  if (!any_contains(r, "guarantees_window_cap=false") ||
      !any_contains(r, "legacy_retained=true") ||
      !any_contains(r, "real_encode=false"))
    return check_failed("required log tokens missing");

  std::printf(
      "M9_REGRESSION_DRY_DEMO_OK cases=3 "
      "synthetic=default_2m camera=tight_2p5m "
      "beach=default_2m(peak_fallback) "
      "tight_guarantees_window_cap=false "
      "legacy_failure_window_bps=3031632 "
      "legacy_retained=true real_encode=false dry=true\n");
  return 0;
}
