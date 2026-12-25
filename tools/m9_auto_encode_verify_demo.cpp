// M9 auto-profile real-encode verification demo
// (advance19, 2026-12-26). Two modes:
//
//  complexity <frames_dir> <frame_count>
//    Stream frame_%04d.ppm (P6, maxval 255) pairs one
//    at a time (two frames in RAM, ~1.4MB at
//    640x360) and measure the capture-chain complexity
//    unit mean|pixel diff| + 0.01 per adjacent pair,
//    reduced to mean/peak/frame_pairs for
//    M9_PROFILE=auto (tools/m9_capture_chain.sh).
//    Prints M9_COMPLEXITY ... plus a shell-env line.
//    Named refusals: missing/short/malformed PPM,
//    size change mid-sequence, frame_count < 2.
//
//  verify --complexity-mean M --complexity-peak P
//         --frame-pairs N --measured-window-bps W
//         --measured-psnr-db D --measured-avg-bps A
//         --frames F --width W --height H
//         [--window-cap-bps C]
//         [--require-window-guarantee]
//    Re-resolve the auto profile through advance18
//    resolve_capture_profile_mode() and check the
//    measured encode through advance19
//    verify_auto_encode_observation(). Prints the
//    selection log and the verdict lines verbatim.
//    Exit 0 when the recommendation held (measured
//    window within cap and PSNR not below the
//    expected interval), 3 when it did not (verdict
//    lines still printed), 2 on named refusal.
//    guarantees_window_cap is reported as resolved:
//    tight_2p5m bound 3360000 > cap 3000000 stays
//    false even on a measured pass; the default
//    profile is unchanged. CPU libx264 encode only;
//    hardware encode / real GPU NOT_VERIFIED,
//    carrier 0/4, template 0/7, READY NONE.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m9_auto_encode_verify_demo.cpp -pthread
//   -o /tmp/m9_auto_encode_verify_demo
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance19.h"

using namespace wf::milestone;

namespace {

int refuse(const std::string& error) {
  std::fprintf(stderr, "M9_AUTO_ENCODE_VERIFY_FAILED:%s\n",
               error.c_str());
  return 2;
}

// Read one binary PPM (P6, maxval 255). Header tokens
// may carry #-comments; exactly one whitespace byte
// separates the header from the raster.
bool read_ppm(const std::string& path, int& width,
              int& height, std::vector<std::uint8_t>& raster,
              std::string& error) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    error = "M9_COMPLEXITY_FRAME_MISSING:" + path;
    return false;
  }
  auto token = [&in]() {
    std::string t;
    char c = 0;
    while (in.get(c)) {
      if (c == '#') {
        std::string comment;
        std::getline(in, comment);
        continue;
      }
      if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
        continue;
      break;
    }
    if (!in) return t;
    t.push_back(c);
    while (in.get(c)) {
      if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
        break;
      t.push_back(c);
    }
    return t;
  };
  const std::string magic = token();
  const std::string w = token();
  const std::string h = token();
  const std::string maxval = token();
  width = std::atoi(w.c_str());
  height = std::atoi(h.c_str());
  if (magic != "P6" || width <= 0 || height <= 0 ||
      maxval != "255") {
    error = "M9_COMPLEXITY_PPM_INVALID:" + path +
            ":magic=" + magic + ":size=" + w + "x" + h +
            ":maxval=" + maxval;
    return false;
  }
  raster.resize(static_cast<std::size_t>(width) *
                static_cast<std::size_t>(height) * 3u);
  in.read(reinterpret_cast<char*>(raster.data()),
          static_cast<std::streamsize>(raster.size()));
  if (in.gcount() !=
      static_cast<std::streamsize>(raster.size())) {
    error = "M9_COMPLEXITY_PPM_SHORT:" + path;
    return false;
  }
  return true;
}

int run_complexity(const std::string& dir, int frames) {
  if (frames < 2)
    return refuse("M9_COMPLEXITY_FRAME_COUNT_INVALID:" +
                  std::to_string(frames));
  std::vector<double> samples;
  samples.reserve(static_cast<std::size_t>(frames - 1));
  std::vector<std::uint8_t> prev, cur;
  int width = 0, height = 0;
  for (int i = 0; i < frames; ++i) {
    char name[64];
    std::snprintf(name, sizeof(name), "/frame_%04d.ppm", i);
    int w = 0, h = 0;
    std::string error;
    if (!read_ppm(dir + name, w, h, cur, error))
      return refuse(error);
    if (i == 0) {
      width = w;
      height = h;
    } else if (w != width || h != height) {
      return refuse("M9_COMPLEXITY_SIZE_CHANGED:frame=" +
                    std::to_string(i) + ":" +
                    std::to_string(w) + "x" +
                    std::to_string(h) + ":expected=" +
                    std::to_string(width) + "x" +
                    std::to_string(height));
    }
    if (i > 0) {
      std::uint64_t abs_sum = 0;
      for (std::size_t k = 0; k < cur.size(); ++k) {
        const int d = static_cast<int>(cur[k]) -
                      static_cast<int>(prev[k]);
        abs_sum += static_cast<std::uint64_t>(d < 0 ? -d : d);
      }
      samples.push_back(
          static_cast<double>(abs_sum) /
              static_cast<double>(cur.size()) +
          0.01);
    }
    prev.swap(cur);
  }
  const FrameDiffComplexityStats stats =
      frame_diff_complexity_stats(samples);
  if (!stats.ok()) return refuse(stats.error);
  double min_sample = samples.front();
  for (double s : samples) min_sample = std::min(min_sample, s);
  std::printf(
      "M9_COMPLEXITY frames=%d size=%dx%d frame_pairs=%lld "
      "mean=%.6f peak=%.6f min=%.6f "
      "unit=mean_abs_pixel_diff+0.01\n",
      frames, width, height,
      static_cast<long long>(stats.frame_pairs), stats.mean,
      stats.peak, min_sample);
  std::printf(
      "M9_COMPLEXITY_ENV M9_COMPLEXITY_MEAN=%.6f "
      "M9_COMPLEXITY_PEAK=%.6f M9_FRAME_PAIRS=%lld\n",
      stats.mean, stats.peak,
      static_cast<long long>(stats.frame_pairs));
  return 0;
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

int run_verify(int argc, char** argv) {
  CaptureProfileModeInput in;
  in.mode = "auto";
  AutoEncodeObservation obs;
  bool have_mean = false, have_peak = false,
       have_pairs = false, have_window = false,
       have_psnr = false, have_avg = false;
  for (int i = 2; i < argc; ++i) {
    const std::string arg = argv[i];
    auto next = [&](const char* name) -> const char* {
      if (i + 1 >= argc) {
        std::fprintf(stderr,
                     "M9_AUTO_VERIFY_ARG_MISSING_VALUE:%s\n",
                     name);
        std::exit(2);
      }
      return argv[++i];
    };
    std::int64_t v = 0;
    if (arg == "--complexity-mean") {
      if (!parse_double(next("--complexity-mean"),
                        in.complexity.mean))
        return refuse("M9_AUTO_VERIFY_ARG_INVALID:" + arg);
      have_mean = true;
    } else if (arg == "--complexity-peak") {
      if (!parse_double(next("--complexity-peak"),
                        in.complexity.peak))
        return refuse("M9_AUTO_VERIFY_ARG_INVALID:" + arg);
      have_peak = true;
    } else if (arg == "--frame-pairs") {
      if (!parse_i64(next("--frame-pairs"),
                     in.complexity.frame_pairs))
        return refuse("M9_AUTO_VERIFY_ARG_INVALID:" + arg);
      have_pairs = true;
    } else if (arg == "--measured-window-bps") {
      if (!parse_i64(next("--measured-window-bps"),
                     obs.measured_worst_window_bps))
        return refuse("M9_AUTO_VERIFY_ARG_INVALID:" + arg);
      have_window = true;
    } else if (arg == "--measured-psnr-db") {
      if (!parse_double(next("--measured-psnr-db"),
                        obs.measured_psnr_db))
        return refuse("M9_AUTO_VERIFY_ARG_INVALID:" + arg);
      have_psnr = true;
    } else if (arg == "--measured-avg-bps") {
      if (!parse_i64(next("--measured-avg-bps"),
                     obs.measured_avg_bps))
        return refuse("M9_AUTO_VERIFY_ARG_INVALID:" + arg);
      have_avg = true;
    } else if (arg == "--frames") {
      if (!parse_i64(next("--frames"), obs.frames))
        return refuse("M9_AUTO_VERIFY_ARG_INVALID:" + arg);
    } else if (arg == "--width") {
      if (!parse_i64(next("--width"), v))
        return refuse("M9_AUTO_VERIFY_ARG_INVALID:" + arg);
      obs.width = static_cast<int>(v);
    } else if (arg == "--height") {
      if (!parse_i64(next("--height"), v))
        return refuse("M9_AUTO_VERIFY_ARG_INVALID:" + arg);
      obs.height = static_cast<int>(v);
    } else if (arg == "--window-cap-bps") {
      if (!parse_i64(next("--window-cap-bps"),
                     in.window_cap_bps))
        return refuse("M9_AUTO_VERIFY_ARG_INVALID:" + arg);
    } else if (arg == "--require-window-guarantee") {
      in.require_window_guarantee = true;
    } else {
      return refuse("M9_AUTO_VERIFY_ARG_UNKNOWN:" + arg);
    }
  }
  in.has_complexity = have_mean && have_peak && have_pairs;
  if (!have_window || !have_psnr || !have_avg)
    return refuse(
        "M9_AUTO_VERIFY_MEASUREMENT_MISSING:"
        "need --measured-window-bps --measured-psnr-db "
        "--measured-avg-bps");
  const CaptureProfileModeResult resolved =
      resolve_capture_profile_mode(in);
  if (!resolved.ok()) return refuse(resolved.error);
  for (const std::string& line : resolved.log_lines)
    std::printf("%s\n", line.c_str());
  const AutoEncodeVerification v =
      verify_auto_encode_observation(resolved, obs);
  if (!v.ok()) return refuse(v.error);
  for (const std::string& line : v.lines)
    std::printf("%s\n", line.c_str());
  std::printf("M9_AUTO_VERIFY_HASH %016llx\n",
              static_cast<unsigned long long>(v.hash));
  return v.recommendation_held ? 0 : 3;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc >= 2 && std::strcmp(argv[1], "complexity") == 0) {
    if (argc != 4)
      return refuse(
          "M9_COMPLEXITY_USAGE:complexity <frames_dir> "
          "<frame_count>");
    return run_complexity(argv[2], std::atoi(argv[3]));
  }
  if (argc >= 2 && std::strcmp(argv[1], "verify") == 0)
    return run_verify(argc, argv);
  return refuse(
      "M9_AUTO_ENCODE_VERIFY_USAGE:complexity|verify ...");
}
