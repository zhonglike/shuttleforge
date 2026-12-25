// M9 peak-anchor same-frames re-encode demo
// (advance21, 2026-12-26). Two modes:
//
//  recommend --complexity-mean M --complexity-peak P
//            --frame-pairs N [--window-cap-bps C]
//            [--require-window-guarantee]
//    Run the advance20 peak-anchored recommender.
//    Only a genuine peak fallback tight_2p5m ->
//    default_2m is accepted (anything else is the
//    named refusal M9_PEAK_ANCHOR_REENCODE_NO_
//    FALLBACK, exit 2): this tool exists to re-verify
//    the advance19 legacy failure (mean-only auto
//    chose tight_2p5m, worst window 3031632bps > cap
//    3000000, held=false, retained) on the same
//    frames, not to be a general auto selector.
//    Prints the recommendation lines plus
//    M9_PROFILE_RESOLVED (profile/bitrate/maxrate/
//    bufsize/bound/cap/guarantees) for the encode
//    command to consume verbatim.
//
//  verify --complexity-mean M --complexity-peak P
//         --frame-pairs N --measured-window-bps W
//         --measured-psnr-db D --measured-avg-bps A
//         --frames F --width W --height H
//         --frame-source-label "..."
//         [--window-cap-bps C]
//    Package the measured re-encode observation
//    through advance21 verify_peak_anchor_reencode()
//    and print every verdict line. Exit 0 when
//    recommendation_held=true, 3 when it did not
//    (lines still printed), 2 on named refusal.
//
// The encode itself is ffmpeg strict VBV (default_2m:
// bitrate 2000000, maxrate 2400000, bufsize 600000);
// evidence docs/reports/m8-m11-advance21-20261225/
// m9_peak_anchor_reencode_summary.txt. CPU libx264
// only; hardware encode / real GPU NOT_VERIFIED,
// carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m9_peak_anchor_reencode_demo.cpp -pthread
//   -o /tmp/m9_peak_anchor_reencode_demo
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "weftforge/render/m8_m11_advance21.h"

using namespace wf::milestone;

namespace {

int refuse(const std::string& error) {
  std::fprintf(stderr,
               "M9_PEAK_ANCHOR_REENCODE_FAILED:%s\n",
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
  VbvProfileRecommendInput in;
  AutoEncodeObservation obs;
  std::string frame_source_label;
  bool have_mean = false;
  bool have_peak = false;
  bool have_pairs = false;
  bool have_window = false;
  bool have_psnr = false;
  bool have_avg = false;
  bool have_label = false;
};

bool parse_args(int argc, char** argv, Args& a,
                std::string& error) {
  a.in.window_cap_bps = 3'000'000;
  for (int i = 2; i < argc; ++i) {
    const std::string arg = argv[i];
    auto next = [&](const char* name) -> const char* {
      if (i + 1 >= argc) {
        error = std::string("M9_PEAK_ANCHOR_ARG_MISSING_"
                            "VALUE:") +
                name;
        return nullptr;
      }
      return argv[++i];
    };
    const char* value = nullptr;
    std::int64_t v = 0;
    if (arg == "--require-window-guarantee") {
      a.in.require_window_guarantee = true;
      continue;
    }
    if (arg == "--complexity-mean") {
      value = next("--complexity-mean");
      if (value == nullptr ||
          !parse_double(value, a.in.complexity.mean)) {
        if (error.empty())
          error = "M9_PEAK_ANCHOR_ARG_INVALID:" + arg;
        return false;
      }
      a.have_mean = true;
    } else if (arg == "--complexity-peak") {
      value = next("--complexity-peak");
      if (value == nullptr ||
          !parse_double(value, a.in.complexity.peak)) {
        if (error.empty())
          error = "M9_PEAK_ANCHOR_ARG_INVALID:" + arg;
        return false;
      }
      a.have_peak = true;
    } else if (arg == "--frame-pairs") {
      value = next("--frame-pairs");
      if (value == nullptr ||
          !parse_i64(value, a.in.complexity.frame_pairs)) {
        if (error.empty())
          error = "M9_PEAK_ANCHOR_ARG_INVALID:" + arg;
        return false;
      }
      a.have_pairs = true;
    } else if (arg == "--window-cap-bps") {
      value = next("--window-cap-bps");
      if (value == nullptr ||
          !parse_i64(value, a.in.window_cap_bps)) {
        if (error.empty())
          error = "M9_PEAK_ANCHOR_ARG_INVALID:" + arg;
        return false;
      }
    } else if (arg == "--measured-window-bps") {
      value = next("--measured-window-bps");
      if (value == nullptr ||
          !parse_i64(value, a.obs.measured_worst_window_bps)) {
        if (error.empty())
          error = "M9_PEAK_ANCHOR_ARG_INVALID:" + arg;
        return false;
      }
      a.have_window = true;
    } else if (arg == "--measured-psnr-db") {
      value = next("--measured-psnr-db");
      if (value == nullptr ||
          !parse_double(value, a.obs.measured_psnr_db)) {
        if (error.empty())
          error = "M9_PEAK_ANCHOR_ARG_INVALID:" + arg;
        return false;
      }
      a.have_psnr = true;
    } else if (arg == "--measured-avg-bps") {
      value = next("--measured-avg-bps");
      if (value == nullptr ||
          !parse_i64(value, a.obs.measured_avg_bps)) {
        if (error.empty())
          error = "M9_PEAK_ANCHOR_ARG_INVALID:" + arg;
        return false;
      }
      a.have_avg = true;
    } else if (arg == "--frames") {
      value = next("--frames");
      if (value == nullptr || !parse_i64(value, a.obs.frames)) {
        if (error.empty())
          error = "M9_PEAK_ANCHOR_ARG_INVALID:" + arg;
        return false;
      }
    } else if (arg == "--width") {
      value = next("--width");
      if (value == nullptr || !parse_i64(value, v)) {
        if (error.empty())
          error = "M9_PEAK_ANCHOR_ARG_INVALID:" + arg;
        return false;
      }
      a.obs.width = static_cast<int>(v);
    } else if (arg == "--height") {
      value = next("--height");
      if (value == nullptr || !parse_i64(value, v)) {
        if (error.empty())
          error = "M9_PEAK_ANCHOR_ARG_INVALID:" + arg;
        return false;
      }
      a.obs.height = static_cast<int>(v);
    } else if (arg == "--frame-source-label") {
      value = next("--frame-source-label");
      if (value == nullptr) return false;
      a.frame_source_label = value;
      a.have_label = true;
    } else {
      error = "M9_PEAK_ANCHOR_ARG_UNKNOWN:" + arg;
      return false;
    }
  }
  if (!a.have_mean || !a.have_peak || !a.have_pairs) {
    error =
        "M9_PEAK_ANCHOR_COMPLEXITY_MISSING:need "
        "--complexity-mean --complexity-peak --frame-pairs";
    return false;
  }
  return true;
}

int run_recommend(int argc, char** argv) {
  Args a;
  std::string error;
  if (!parse_args(argc, argv, a, error)) return refuse(error);
  const VbvPeakAnchoredRecommendation rec =
      recommend_vbv_profile_peak_anchored(a.in);
  if (!rec.ok()) return refuse(rec.error);
  if (!rec.peak_fallback_applied)
    return refuse(
        "M9_PEAK_ANCHOR_REENCODE_NO_FALLBACK:reason=" +
        rec.reason + ":base_profile=" +
        rec.base_profile_name + ":profile=" +
        rec.recommendation.profile_name);
  for (const std::string& line : rec.lines)
    std::printf("%s\n", line.c_str());
  const VbvProfileEntry& entry = rec.recommendation.entry;
  std::printf(
      "M9_PROFILE_RESOLVED profile=%s bitrate=%lld "
      "maxrate=%lld bufsize=%lld window_bound=%lld "
      "window_cap=%lld guarantees_window_cap=%s\n",
      rec.recommendation.profile_name.c_str(),
      static_cast<long long>(entry.profile.bitrate_bps),
      static_cast<long long>(entry.profile.maxrate_bps),
      static_cast<long long>(entry.profile.bufsize_bits),
      static_cast<long long>(
          rec.recommendation.window_bound_bps),
      static_cast<long long>(a.in.window_cap_bps),
      rec.recommendation.guarantees_window_cap ? "true"
                                                : "false");
  return 0;
}

int run_verify(int argc, char** argv) {
  Args a;
  std::string error;
  if (!parse_args(argc, argv, a, error)) return refuse(error);
  if (!a.have_window || !a.have_psnr || !a.have_avg)
    return refuse(
        "M9_PEAK_ANCHOR_MEASUREMENT_MISSING:need "
        "--measured-window-bps --measured-psnr-db "
        "--measured-avg-bps");
  if (!a.have_label)
    return refuse(
        "M9_PEAK_ANCHOR_FRAME_SOURCE_LABEL_MISSING:need "
        "--frame-source-label");
  const PeakAnchorReencodeVerification v =
      verify_peak_anchor_reencode(a.in, a.obs,
                                  a.frame_source_label);
  if (!v.ok()) return refuse(v.error);
  for (const std::string& line : v.lines)
    std::printf("%s\n", line.c_str());
  std::printf("M9_PEAK_ANCHOR_REENCODE_HASH %016llx\n",
              static_cast<unsigned long long>(v.hash));
  return v.recommendation_held ? 0 : 3;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc >= 2 && std::strcmp(argv[1], "recommend") == 0)
    return run_recommend(argc, argv);
  if (argc >= 2 && std::strcmp(argv[1], "verify") == 0)
    return run_verify(argc, argv);
  return refuse(
      "M9_PEAK_ANCHOR_REENCODE_USAGE:recommend|verify ...");
}
