// M9 camera fresh per-frame re-render real-encode
// spot-check demo (advance26, 2026-12-26). The fresh
// counterpart of the advance25 derived-frame camera
// spot check: frames are re-rendered per frame this
// run (tools/m9_rerender_frames.py, tri Vulkan shader
// on llvmpipe software, U_TIME push constant advancing
// at 24fps -- wave phase, cloud drift and camera
// yaw/sway/dolly re-evaluated every frame, NOT
// derived from an earlier encode and NOT pan-crop of
// a still), then encoded with ffmpeg strict VBV at
// tight_2p5m (bitrate 2500000, maxrate 2800000,
// bufsize 560000, guarantees_window_cap=false -- the
// VBV bound 3360000 exceeds the 3000000 window cap;
// the legacy red 3031632bps stays retained). Two
// modes:
//
//  resolve
//    Run the advance23 three-category dry chain, pick
//    camera_motion_tight, print the dry lines plus
//    M9_CAMERA_FRESH_RESOLVED for the ffmpeg command
//    to consume verbatim. Exit 2 on named refusal.
//
//  verify --measured-window-bps W --measured-psnr-db D
//         --measured-avg-bps A --frames F
//         --complexity-mean M --complexity-peak P
//         --complexity-min N --complexity-pairs K
//         --renderer-label "..."
//         --frame-source-label "..."
//         [--reduced-reason "..."]
//    Package one measured fresh encode through
//    verify_vbv_regression_camera_fresh_rerender_
//    spotcheck() and print every verdict line. The
//    frame-source label must carry the disclosure
//    tokens "fresh per-frame true re-render" and
//    "NOT derived"; derived frames refuse by name on
//    this path. frames=240 is the full case;
//    frames=120 is the disclosed reduced path and
//    requires --reduced-reason. Exit 0 when held=true,
//    3 when it did not (lines still printed), 2 on
//    named refusal.
//
// CPU libx264 + llvmpipe software render only;
// hardware encode / real GPU NOT_VERIFIED, carrier
// 0/4, template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m9_camera_fresh_rerender_demo.cpp -pthread
//   -o /tmp/m9_camera_fresh_rerender_demo
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "weftforge/render/m8_m11_advance26.h"

using namespace wf::milestone;

namespace {

int refuse(const std::string& error) {
  std::fprintf(stderr, "M9_CAMERA_FRESH_FAILED:%s\n",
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
  VbvCameraFreshRerenderInput in;
  bool have_window = false;
  bool have_psnr = false;
  bool have_avg = false;
  bool have_mean = false;
  bool have_peak = false;
  bool have_min = false;
  bool have_pairs = false;
  bool have_renderer = false;
  bool have_label = false;
};

bool parse_args(int argc, char** argv, Args& a,
                std::string& error) {
  a.in.obs.width = 640;
  a.in.obs.height = 360;
  a.in.fresh_per_frame_rerender = true;
  a.in.derived_frames = false;
  for (int i = 2; i < argc; ++i) {
    const std::string arg = argv[i];
    auto next = [&](const char* name) -> const char* {
      if (i + 1 >= argc) {
        error =
            std::string("M9_CAMERA_FRESH_ARG_MISSING_VALUE:") +
            name;
        return nullptr;
      }
      return argv[++i];
    };
    const char* value = nullptr;
    auto take_i64 = [&](std::int64_t& dst, bool* have) {
      value = next(arg.c_str());
      if (value == nullptr || !parse_i64(value, dst)) {
        if (error.empty())
          error = "M9_CAMERA_FRESH_ARG_INVALID:" + arg;
        return false;
      }
      if (have != nullptr) *have = true;
      return true;
    };
    auto take_double = [&](double& dst, bool& have) {
      value = next(arg.c_str());
      if (value == nullptr || !parse_double(value, dst)) {
        if (error.empty())
          error = "M9_CAMERA_FRESH_ARG_INVALID:" + arg;
        return false;
      }
      have = true;
      return true;
    };
    if (arg == "--measured-window-bps") {
      if (!take_i64(a.in.obs.measured_worst_window_bps,
                    &a.have_window))
        return false;
    } else if (arg == "--measured-psnr-db") {
      if (!take_double(a.in.obs.measured_psnr_db, a.have_psnr))
        return false;
    } else if (arg == "--measured-avg-bps") {
      if (!take_i64(a.in.obs.measured_avg_bps, &a.have_avg))
        return false;
    } else if (arg == "--frames") {
      if (!take_i64(a.in.obs.frames, nullptr)) return false;
    } else if (arg == "--complexity-mean") {
      if (!take_double(a.in.complexity_mean, a.have_mean))
        return false;
    } else if (arg == "--complexity-peak") {
      if (!take_double(a.in.complexity_peak, a.have_peak))
        return false;
    } else if (arg == "--complexity-min") {
      if (!take_double(a.in.complexity_min, a.have_min))
        return false;
    } else if (arg == "--complexity-pairs") {
      if (!take_i64(a.in.complexity_pairs, &a.have_pairs))
        return false;
    } else if (arg == "--renderer-label") {
      value = next("--renderer-label");
      if (value == nullptr) return false;
      a.in.renderer_label = value;
      a.have_renderer = true;
    } else if (arg == "--frame-source-label") {
      value = next("--frame-source-label");
      if (value == nullptr) return false;
      a.in.frame_source_label = value;
      a.have_label = true;
    } else if (arg == "--reduced-reason") {
      value = next("--reduced-reason");
      if (value == nullptr) return false;
      a.in.reduced_reason = value;
    } else if (arg == "--derived-frames") {
      // Explicit probe: the fresh path must refuse.
      a.in.derived_frames = true;
    } else {
      error = "M9_CAMERA_FRESH_ARG_UNKNOWN:" + arg;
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
      "M9_CAMERA_FRESH_RESOLVED case=%s category=%s "
      "profile=%s bitrate=%lld maxrate=%lld bufsize=%lld "
      "window_cap=%lld guarantees_window_cap=%s "
      "frames=%lld size=640x360 "
      "legacy_failure_window_bps=%lld "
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
  if (!a.have_window || !a.have_psnr || !a.have_avg ||
      !a.have_mean || !a.have_peak || !a.have_min ||
      !a.have_pairs)
    return refuse(
        "M9_CAMERA_FRESH_MEASUREMENT_MISSING:need "
        "--measured-window-bps --measured-psnr-db "
        "--measured-avg-bps --complexity-mean "
        "--complexity-peak --complexity-min "
        "--complexity-pairs");
  if (!a.have_renderer)
    return refuse(
        "M9_CAMERA_FRESH_RENDERER_LABEL_MISSING:need "
        "--renderer-label");
  if (!a.have_label)
    return refuse(
        "M9_CAMERA_FRESH_FRAME_SOURCE_LABEL_MISSING:need "
        "--frame-source-label with tokens \"fresh "
        "per-frame true re-render\" and \"NOT derived\"");
  const VbvCameraFreshRerenderSpotCheck v =
      verify_vbv_regression_camera_fresh_rerender_spotcheck(
          a.in);
  if (!v.ok()) return refuse(v.error);
  for (const std::string& line : v.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "M9_CAMERA_FRESH_HASH %016llx held=%s frames=%lld "
      "reduced_frames=%s fresh_per_frame_rerender=true "
      "derived_frames=false guarantees_window_cap=false "
      "legacy_retained=true\n",
      static_cast<unsigned long long>(v.hash),
      v.held ? "true" : "false",
      static_cast<long long>(v.frames),
      v.reduced_frames ? "true" : "false");
  return v.held ? 0 : 3;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc >= 2 && std::strcmp(argv[1], "resolve") == 0)
    return run_resolve();
  if (argc >= 2 && std::strcmp(argv[1], "verify") == 0)
    return run_verify(argc, argv);
  return refuse("M9_CAMERA_FRESH_USAGE:resolve|verify ...");
}
