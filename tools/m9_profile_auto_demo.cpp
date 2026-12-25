// M9 capture-chain profile resolver demo (eighteenth
// cut): the executable tools/m9_capture_chain.sh calls
// for M9_PROFILE=auto (and usable for explicit modes).
// It is a thin CLI over advance18
// resolve_capture_profile_mode(), which for auto feeds
// the complexity statistics into the advance17
// recommend_vbv_profile(). Prints the named log lines
// verbatim, then one machine-readable line:
//   M9_PROFILE_RESOLVED profile=<name> bitrate=<bps>
//   maxrate=<bps> bufsize=<bits> window_bound=<bps>
//   window_cap=<bps> guarantees_window_cap=<true|false>
// Exit 0 on resolve, 2 on named refusal (error line on
// stderr, prefixed M9_PROFILE_RESOLVE_FAILED:).
//
// Usage: m9_profile_auto_demo --mode auto
//          --complexity-mean 4.5 --complexity-peak 6.79
//          --frame-pairs 239 [--window-cap-bps 3000000]
//          [--require-window-guarantee]
//        m9_profile_auto_demo --mode default_2m
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m9_profile_auto_demo.cpp -pthread
//   -o /tmp/m9_profile_auto_demo
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "weftforge/render/m8_m11_advance18.h"

using namespace wf::milestone;

namespace {
bool parse_double(const char* s, double& out) {
  char* end = nullptr;
  out = std::strtod(s, &end);
  return end != s && *end == '\0';
}
bool parse_i64(const char* s, std::int64_t& out) {
  char* end = nullptr;
  out = std::strtoll(s, &end, 10);
  return end != s && *end == '\0';
}
}  // namespace

int main(int argc, char** argv) {
  CaptureProfileModeInput in;
  bool have_mean = false, have_peak = false,
       have_pairs = false;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    auto next = [&](const char* name) -> const char* {
      if (i + 1 >= argc) {
        std::fprintf(stderr,
                     "M9_PROFILE_ARG_MISSING_VALUE:%s\n",
                     name);
        std::exit(2);
      }
      return argv[++i];
    };
    if (arg == "--mode") {
      in.mode = next("--mode");
    } else if (arg == "--complexity-mean") {
      if (!parse_double(next("--complexity-mean"),
                        in.complexity.mean)) {
        std::fprintf(stderr,
                     "M9_PROFILE_ARG_INVALID:"
                     "--complexity-mean\n");
        return 2;
      }
      have_mean = true;
    } else if (arg == "--complexity-peak") {
      if (!parse_double(next("--complexity-peak"),
                        in.complexity.peak)) {
        std::fprintf(stderr,
                     "M9_PROFILE_ARG_INVALID:"
                     "--complexity-peak\n");
        return 2;
      }
      have_peak = true;
    } else if (arg == "--frame-pairs") {
      if (!parse_i64(next("--frame-pairs"),
                     in.complexity.frame_pairs)) {
        std::fprintf(stderr,
                     "M9_PROFILE_ARG_INVALID:"
                     "--frame-pairs\n");
        return 2;
      }
      have_pairs = true;
    } else if (arg == "--window-cap-bps") {
      if (!parse_i64(next("--window-cap-bps"),
                     in.window_cap_bps)) {
        std::fprintf(stderr,
                     "M9_PROFILE_ARG_INVALID:"
                     "--window-cap-bps\n");
        return 2;
      }
    } else if (arg == "--require-window-guarantee") {
      in.require_window_guarantee = true;
    } else {
      std::fprintf(stderr, "M9_PROFILE_ARG_UNKNOWN:%s\n",
                   arg.c_str());
      return 2;
    }
  }
  in.has_complexity = have_mean && have_peak && have_pairs;
  const CaptureProfileModeResult r =
      resolve_capture_profile_mode(in);
  if (!r.ok()) {
    std::fprintf(stderr, "M9_PROFILE_RESOLVE_FAILED:%s\n",
                 r.error.c_str());
    return 2;
  }
  for (const std::string& line : r.log_lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "M9_PROFILE_RESOLVED profile=%s bitrate=%lld "
      "maxrate=%lld bufsize=%lld window_bound=%lld "
      "window_cap=%lld guarantees_window_cap=%s\n",
      r.profile_name.c_str(),
      static_cast<long long>(r.entry.profile.bitrate_bps),
      static_cast<long long>(r.entry.profile.maxrate_bps),
      static_cast<long long>(r.entry.profile.bufsize_bits),
      static_cast<long long>(r.window_bound_bps),
      static_cast<long long>(r.window_cap_bps),
      r.guarantees_window_cap ? "true" : "false");
  return 0;
}
