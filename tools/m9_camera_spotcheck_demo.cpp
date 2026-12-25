// M9 camera_motion real-encode spot-check demo
// (advance25, 2026-12-26). The case is pinned to
// camera_motion_tight (category camera_motion, profile
// tight_2p5m, guarantees_window_cap=false -- the VBV
// bound 3360000 exceeds the 3000000 window cap, so a
// measured window within cap is reported as measured,
// never as a guarantee; the legacy red 3031632bps
// stays retained). Two modes:
//
//  resolve
//    Run the advance23 three-category dry chain, pick
//    camera_motion_tight, print the dry lines plus
//    M9_CAMERA_SPOTCHECK_RESOLVED (profile/bitrate/
//    maxrate/bufsize/cap/guarantees/frames) for the
//    ffmpeg strict-VBV command to consume verbatim.
//    Exit 2 on named refusal.
//
//  verify --measured-window-bps W --measured-psnr-db D
//         --measured-avg-bps A --frames F --width W
//         --height H --frame-source-label "..."
//    Package one measured encode observation through
//    verify_vbv_regression_camera_real_encode_
//    spotcheck() and print every verdict line. The
//    frame-source label must disclose the source
//    (per-frame true re-render or derived frames).
//    Exit 0 when held=true, 3 when it did not (lines
//    still printed), 2 on named refusal.
//
// The encode itself is ffmpeg strict VBV at tight_2p5m
// (bitrate 2500000, maxrate 2800000, bufsize 560000).
// CPU libx264 only; hardware encode / real GPU
// NOT_VERIFIED, carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m9_camera_spotcheck_demo.cpp -pthread
//   -o /tmp/m9_camera_spotcheck_demo
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "weftforge/render/m8_m11_advance25.h"

using namespace wf::milestone;

namespace {

int refuse(const std::string& error) {
  std::fprintf(stderr,
               "M9_CAMERA_SPOTCHECK_FAILED:%s\n",
               error.c_str());
  return 2;
}
bool parse_double(const char* s, double& out) {
  char* end = nullptr;
  out = std::strtod(s, &end);
  return end != s && *end == '\0' && std::isfinite(out);
}
bool parse_i64(const char* s, std::int64_t& out) {
  char* end = nullptr;
  out = std::strtoll(s, &end, 10);
  return end != s && *end == '\0';
}

struct Args {
  AutoEncodeObservation obs;
  std::string frame_source_label;
  bool have_window = false;
  bool have_psnr = false;
  bool have_avg = false;
  bool have_label = false;
};

bool parse_args(int argc, char** argv, Args& a,
                std::string& error) {
  for (int i = 2; i < argc; ++i) {
    const std::string arg = argv[i];
    auto next = [&](const char* name) -> const char* {
      if (i + 1 >= argc) {
        error = std::string("M9_CAMERA_ARG_MISSING_VALUE:") +
                name;
        return nullptr;
      }
      return argv[++i];
    };
    const char* value = nullptr;
    std::int64_t v = 0;
    auto take_i64 = [&](std::int64_t& dst, bool* have) {
      value = next(arg.c_str());
      if (value == nullptr || !parse_i64(value, dst)) {
        if (error.empty())
          error = "M9_CAMERA_ARG_INVALID:" + arg;
        return false;
      }
      if (have != nullptr) *have = true;
      return true;
    };
    if (arg == "--measured-window-bps") {
      if (!take_i64(a.obs.measured_worst_window_bps,
                    &a.have_window))
        return false;
    } else if (arg == "--measured-psnr-db") {
      value = next("--measured-psnr-db");
      if (value == nullptr ||
          !parse_double(value, a.obs.measured_psnr_db)) {
        if (error.empty())
          error = "M9_CAMERA_ARG_INVALID:" + arg;
        return false;
      }
      a.have_psnr = true;
    } else if (arg == "--measured-avg-bps") {
      if (!take_i64(a.obs.measured_avg_bps, &a.have_avg))
        return false;
    } else if (arg == "--frames") {
      if (!take_i64(a.obs.frames, nullptr)) return false;
    } else if (arg == "--width") {
      if (!take_i64(v, nullptr)) return false;
      a.obs.width = static_cast<int>(v);
    } else if (arg == "--height") {
      if (!take_i64(v, nullptr)) return false;
      a.obs.height = static_cast<int>(v);
    } else if (arg == "--frame-source-label") {
      value = next("--frame-source-label");
      if (value == nullptr) return false;
      a.frame_source_label = value;
      a.have_label = true;
    } else {
      error = "M9_CAMERA_ARG_UNKNOWN:" + arg;
      return false;
    }
  }
  return true;
}

int run_resolve() {
  const VbvRegressionSpotCheckCase resolved =
      resolve_vbv_regression_camera_spotcheck_case();
  if (!resolved.ok()) return refuse(resolved.error);
  for (const std::string& line : resolved.dry.lines)
    std::printf("%s\n", line.c_str());
  const VbvRegressionDryCaseResult& c = resolved.case_result;
  const VbvProfileEntry& entry =
      c.recommendation.recommendation.entry;
  std::printf(
      "M9_CAMERA_SPOTCHECK_RESOLVED case=%s category=%s "
      "profile=%s bitrate=%lld maxrate=%lld bufsize=%lld "
      "window_cap=%lld guarantees_window_cap=%s "
      "frames=%lld legacy_failure_window_bps=%lld "
      "legacy_retained=true\n",
      c.id.c_str(), c.category.c_str(),
      c.profile_name.c_str(),
      static_cast<long long>(entry.profile.bitrate_bps),
      static_cast<long long>(entry.profile.maxrate_bps),
      static_cast<long long>(entry.profile.bufsize_bits),
      static_cast<long long>(c.window_cap_bps),
      c.guarantees_window_cap ? "true" : "false",
      static_cast<long long>(c.frames),
      static_cast<long long>(
          kVbvPeakAnchorLegacyFailureWindowBps));
  return 0;
}

int run_verify(int argc, char** argv) {
  Args a;
  std::string error;
  if (!parse_args(argc, argv, a, error)) return refuse(error);
  if (!a.have_window || !a.have_psnr || !a.have_avg)
    return refuse(
        "M9_CAMERA_MEASUREMENT_MISSING:need "
        "--measured-window-bps --measured-psnr-db "
        "--measured-avg-bps");
  if (!a.have_label)
    return refuse(
        "M9_CAMERA_FRAME_SOURCE_LABEL_MISSING:need "
        "--frame-source-label (disclose per-frame true "
        "re-render or derived frames)");
  const VbvCameraRealEncodeSpotCheck v =
      verify_vbv_regression_camera_real_encode_spotcheck(
          a.obs, a.frame_source_label);
  if (!v.ok()) return refuse(v.error);
  for (const std::string& line : v.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "M9_CAMERA_SPOTCHECK_HASH %016llx held=%s "
      "guarantees_window_cap=false legacy_retained=true\n",
      static_cast<unsigned long long>(v.hash),
      v.held ? "true" : "false");
  return v.held ? 0 : 3;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc >= 2 && std::strcmp(argv[1], "resolve") == 0)
    return run_resolve();
  if (argc >= 2 && std::strcmp(argv[1], "verify") == 0)
    return run_verify(argc, argv);
  return refuse(
      "M9_CAMERA_SPOTCHECK_USAGE:resolve|verify ...");
}
