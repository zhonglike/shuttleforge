// Shuttleforge M9 rotating spot-check fourth-round
// synthetic encode demo (advance41 B group, 2026-12-26):
// the advance29 rotation at index 12 --
// synthetic_static again, opening the fourth round
// of the four classes, after advance40's index 11
// closed the third round -- encoded for real with
// ffmpeg libx264 strict VBV at default_2m (bitrate
// 2000000, maxrate 2400000, bufsize 600000; VBV
// bound 3000000 == window cap 3000000, so
// guarantees_window_cap=true, written out and
// dual-checked against bound + dry summary; legacy
// red 3031632 stays retained held=false). Frame
// source, disclosed verbatim in every line: frames
// derived by this demo from ONE synthetic CPU
// still (sky/sea/sand evaluated once) by a
// deterministic per-frame dither (fourth-round phase
// offset +41) + brightness step -- synthetic derived frames, NOT an original
// capture, NOT a camera capture, NOT a fresh
// per-frame re-render. Frame complexity
// (mean|frame diff|+0.01 over frames-1 pairs) is
// measured here from the derived rasters and
// printed as this run's number. Measures the worst
// sliding-1s window from ffprobe packets and PSNR
// vs the source frames with the ffmpeg psnr
// filter, then judges window<=cap / PSNR>=floor /
// held through run_vbv_rotate4_synthetic_encode()
// with real_encode=true; held is reported as
// measured (a miss is a held=false verdict, exit
// stays 0). Probes: a guarantees=false downgrade,
// an original-capture claim, a fresh-rerender
// claim, an undisclosed source, a replay posing as
// real and a tight_2p5m profile must refuse by
// name. CPU libx264 only; hardware encode / real
// GPU NOT_VERIFIED, carrier 0/4, template 0/7,
// READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m9_rotate4_synthetic_encode_demo.cpp
//   -pthread -o /tmp/m9_rotate4_synthetic_encode_demo
// Usage: m9_rotate4_synthetic_encode_demo [temp-dir]
//   (default: fresh temp dir, removed on exit;
//   explicit dir is left for inspection). Requires
//   ffmpeg/ffprobe with libx264 on PATH.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance41_m9m10.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {
int refuse(const std::string& error) {
  std::fprintf(stderr,
               "M9_ROTATE4_SYNTHETIC_ENCODE_DEMO_FAILED:"
               "%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M9_ROTATE4_SYNTHETIC_ENCODE_DEMO_CHECK_"
               "FAILED:%s\n",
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
std::string read_file(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) return "";
  return std::string((std::istreambuf_iterator<char>(in)),
                     std::istreambuf_iterator<char>());
}
// Run a fixed command (own temp paths only, no shell
// metacharacters from outside) with output to a log.
int run_cmd(const std::string& cmd, const fs::path& log) {
  const std::string full =
      cmd + " > \"" + log.string() + "\" 2>&1";
  return std::system(full.c_str());
}
// The one synthetic still, evaluated once: sky with
// sun + fixed cloud blobs, sea with fixed wave
// bands and sparkle, sand with checker texture.
// Integer math only, fully deterministic. Every
// encoded frame is derived from this still (see
// derived_pixel), never re-rendered per frame and
// never captured.
void still_pixel(int x, int y, std::uint8_t* rgb) {
  int r = 0;
  int g = 0;
  int b = 0;
  if (y < 150) {  // sky + sun + fixed cloud blobs
    r = 96 + y * 70 / 150;
    g = 150 + y * 50 / 150;
    b = 210 - y * 30 / 150;
    const int dx = x - 490;
    const int dy = y - 55;
    const int dist2 = dx * dx + dy * dy;
    if (dist2 < 45 * 45) {
      const int lift = 80 * (45 * 45 - dist2) / (45 * 45);
      r += lift;
      g += lift / 2;
    }
    for (int c = 0; c < 3; ++c) {
      const int cx = 90 + c * 210;
      const int cy = 38 + c * 34;
      const int cdx = (x - cx) * 2;
      const int cdy = (y - cy) * 5;
      if (cdx * cdx + cdy * cdy < 90 * 90) {
        r -= 34;
        g -= 30;
        b -= 22;
      }
    }
  } else if (y < 255) {  // sea, fixed wave bands
    const int depth = y - 150;
    r = 30 + depth * 40 / 105;
    g = 120 + depth * 50 / 105;
    b = 170 - depth * 40 / 105;
    const int wave = static_cast<int>(std::lround(
        14.0 * std::sin(x * 0.055 + depth * 0.11)));
    g += wave;
    b += wave / 2;
    if (((x / 6) + (y / 3)) % 2) g += 16;
    const std::uint32_t sparkle =
        static_cast<std::uint32_t>(x) * 374761393u +
        static_cast<std::uint32_t>(y) * 668265263u;
    if ((sparkle >> 7) % 29u == 0u) {
      r += 44;
      g += 44;
      b += 36;
    }
    if ((y - 150) % 42 < 3) {
      r += 80;
      g += 72;
      b += 62;
    }
  } else {  // sand, checker texture + wet band
    const int depth = y - 255;
    r = 205 - depth * 30 / 105;
    g = 180 - depth * 35 / 105;
    b = 130 - depth * 30 / 105;
    if (((x / 8) + (y / 4)) % 2) r += 18;
    if (((x / 5) + (y / 9)) % 2) g += 10;
    if (depth < 18) {
      r -= 36;
      g -= 30;
      b -= 18;
    }
  }
  rgb[0] = static_cast<std::uint8_t>(std::clamp(r, 0, 255));
  rgb[1] = static_cast<std::uint8_t>(std::clamp(g, 0, 255));
  rgb[2] = static_cast<std::uint8_t>(std::clamp(b, 0, 255));
}
// Derived frame pixel: the still plus a deterministic
// per-frame dither in [-2,2] and a slow brightness
// step in [-1,1]. Derived, disclosed as such; the
// scene itself never moves (synthetic_static).
std::uint8_t derived_channel(std::uint8_t base, int x, int y,
                             int channel, int frame) {
  const std::uint32_t h =
      static_cast<std::uint32_t>(x) * 2654435761u ^
      static_cast<std::uint32_t>(y) * 2246822519u ^
      static_cast<std::uint32_t>(channel) * 3266489917u ^
      static_cast<std::uint32_t>(frame) * 668265263u;
  const int dither = static_cast<int>((h >> 13) % 5u) - 2;
  const int brightness = (frame / 12) % 3 - 1;
  return static_cast<std::uint8_t>(
      std::clamp(static_cast<int>(base) + dither + brightness,
                 0, 255));
}
bool write_ppm(const fs::path& path,
               const std::vector<std::uint8_t>& raster,
               int width, int height) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if (!out) return false;
  out << "P6\n" << width << ' ' << height << "\n255\n";
  out.write(reinterpret_cast<const char*>(raster.data()),
            static_cast<std::streamsize>(raster.size()));
  return out.good();
}
}  // namespace

int main(int argc, char** argv) {
  const bool keep_dir = argc > 1;
  fs::path dir;
  if (keep_dir) {
    dir = argv[1];
  } else {
    dir = fs::temp_directory_path() /
          "wf_adv41_m9_rotate4_synthetic_demo";
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  struct Cleanup {
    fs::path dir;
    bool keep;
    ~Cleanup() {
      if (!keep) {
        std::error_code ec;
        fs::remove_all(dir, ec);
      }
    }
  } cleanup{dir, keep_dir};
  std::error_code ec;
  fs::create_directories(dir / "frames", ec);
  if (ec)
    return refuse("M9_DEMO_TEMP_DIR_CREATE_FAILED:" +
                  dir.string());
  if (std::system("ffmpeg -version >/dev/null 2>&1") != 0 ||
      std::system("ffprobe -version >/dev/null 2>&1") != 0)
    return refuse(
        "M9_DEMO_FFMPEG_MISSING:ffmpeg/ffprobe not on PATH");

  constexpr int kWidth = 640;
  constexpr int kHeight = 360;
  constexpr int kFrames = 96;
  constexpr int kFps = 24;
  const char* kFrameSource =
      "synthetic_static_synthetic_derived_from_single_"
      "still_cpu_dither_ppm_640x360_not_original_capture_"
      "not_fresh_per_frame_rerender";
  std::printf(
      "frame_source=%s synthetic=true derived=true "
      "original_capture=false camera_capture=false "
      "fresh_per_frame_rerender=false "
      "still_renders=1 derived_frames=%d\n",
      kFrameSource, kFrames);
  // Render the still once, derive every frame from
  // it, measure complexity (mean|diff|+0.01 over
  // consecutive derived pairs).
  std::vector<std::uint8_t> still(
      static_cast<std::size_t>(kWidth) *
      static_cast<std::size_t>(kHeight) * 3u);
  for (int y = 0; y < kHeight; ++y)
    for (int x = 0; x < kWidth; ++x)
      still_pixel(x, y,
                  &still[(static_cast<std::size_t>(y) *
                              static_cast<std::size_t>(
                                  kWidth) +
                          static_cast<std::size_t>(x)) *
                         3u]);
  std::vector<std::uint8_t> prev;
  double complexity_sum = 0.0;
  double complexity_peak = 0.0;
  double complexity_min = 1e9;
  for (int f = 0; f < kFrames; ++f) {
    std::vector<std::uint8_t> raster(still.size());
    for (int y = 0; y < kHeight; ++y)
      for (int x = 0; x < kWidth; ++x) {
        const std::size_t at =
            (static_cast<std::size_t>(y) *
                 static_cast<std::size_t>(kWidth) +
             static_cast<std::size_t>(x)) *
            3u;
        for (int c = 0; c < 3; ++c)
          raster[at + static_cast<std::size_t>(c)] =
              derived_channel(
                  still[at + static_cast<std::size_t>(c)], x,
                  y, c, f + 41);  // 4th-round phase
      }
    if (!prev.empty()) {
      double abs_sum = 0.0;
      for (std::size_t i = 0; i < raster.size(); ++i)
        abs_sum += std::abs(static_cast<int>(raster[i]) -
                            static_cast<int>(prev[i]));
      const double complexity =
          abs_sum / static_cast<double>(raster.size()) +
          0.01;
      complexity_sum += complexity;
      complexity_peak = std::max(complexity_peak, complexity);
      complexity_min = std::min(complexity_min, complexity);
    }
    prev = raster;
    char name[64];
    std::snprintf(name, sizeof(name), "frame_%04d.ppm", f);
    if (!write_ppm(dir / "frames" / name, raster, kWidth,
                   kHeight))
      return refuse(std::string("M9_DEMO_FRAME_WRITE_FAILED:") +
                    name);
  }
  const double complexity_mean =
      complexity_sum / (kFrames - 1);
  std::printf(
      "complexity_measured mean=%.4f peak=%.4f min=%.4f "
      "pairs=%d derived_from_single_still=true\n",
      complexity_mean, complexity_peak, complexity_min,
      kFrames - 1);

  const fs::path mp4 = dir / "rotate4_synthetic.mp4";
  const std::string encode_cmd =
      "ffmpeg -v error -y -framerate 24 -i \"" +
      (dir / "frames" / "frame_%04d.ppm").string() +
      "\" -c:v libx264 -pix_fmt yuv420p -r 24"
      " -b:v 2000000 -maxrate 2400000 -bufsize 600000"
      " -g 96 -keyint_min 96 -sc_threshold 0"
      " -x264-params threads=1 \"" +
      mp4.string() + "\"";
  if (run_cmd(encode_cmd, dir / "encode.log") != 0)
    return refuse("M9_DEMO_ENCODE_FAILED:" +
                  read_file(dir / "encode.log"));
  const fs::path packets_log = dir / "packets.csv";
  if (run_cmd("ffprobe -v error -select_streams v:0"
              " -show_entries packet=pts_time,size"
              " -of csv=p=0 \"" +
                  mp4.string() + "\"",
              packets_log) != 0)
    return refuse("M9_DEMO_FFPROBE_FAILED");
  std::vector<std::pair<double, std::int64_t>> packets;
  {
    std::ifstream in(packets_log);
    std::string line;
    while (std::getline(in, line)) {
      const std::size_t comma = line.find(',');
      if (comma == std::string::npos) continue;
      packets.emplace_back(
          std::strtod(line.c_str(), nullptr),
          std::strtoll(line.c_str() + comma + 1, nullptr, 10));
    }
  }
  if (static_cast<std::int64_t>(packets.size()) != kFrames)
    return check_failed("ffprobe packet count != frames");
  std::int64_t worst_window_bits = 0;
  std::int64_t total_bits = 0;
  for (const auto& [pts, size] : packets) {
    total_bits += size * 8;
    std::int64_t window = 0;
    for (const auto& [other_pts, other_size] : packets)
      if (other_pts >= pts && other_pts < pts + 1.0)
        window += other_size * 8;
    worst_window_bits = std::max(worst_window_bits, window);
  }
  const double duration_s =
      static_cast<double>(kFrames) / kFps;
  const std::int64_t avg_bps = static_cast<std::int64_t>(
      std::llround(static_cast<double>(total_bits) /
                   duration_s));

  const fs::path psnr_log = dir / "psnr.log";
  if (run_cmd("ffmpeg -i \"" + mp4.string() +
                  "\" -framerate 24 -i \"" +
                  (dir / "frames" / "frame_%04d.ppm").string() +
                  "\" -lavfi psnr -f null -",
              psnr_log) != 0)
    return refuse("M9_DEMO_PSNR_FAILED:" +
                  read_file(psnr_log));
  double psnr_db = 0.0;
  {
    const std::string log = read_file(psnr_log);
    const std::size_t at = log.rfind("average:");
    if (at == std::string::npos)
      return refuse("M9_DEMO_PSNR_UNPARSEABLE:" + log);
    psnr_db = std::strtod(log.c_str() + at + 8, nullptr);
  }
  std::printf(
      "real_encode ffmpeg_libx264 strict_vbv "
      "profile=default_2m bitrate=2000000 maxrate=2400000 "
      "bufsize=600000 vbv_bound=3000000 window_cap=3000000 "
      "frames=%d size=%dx%d fps=%d packets=%zu "
      "worst_window_bps=%lld avg_bps=%lld psnr_db=%.2f\n",
      kFrames, kWidth, kHeight, kFps, packets.size(),
      static_cast<long long>(worst_window_bits),
      static_cast<long long>(avg_bps), psnr_db);

  VbvRotateEncodeObservation obs;
  obs.category = "synthetic_static";
  obs.frame_source = kFrameSource;
  obs.real_encode = true;
  obs.encoder = "ffmpeg_libx264_strict_vbv";
  obs.bitrate_bps = 2'000'000;
  obs.maxrate_bps = 2'400'000;
  obs.bufsize_bits = 600'000;
  obs.window_cap_bps = 3'000'000;
  obs.measured_window_bps = worst_window_bits;
  obs.measured_avg_bps = avg_bps;
  obs.measured_psnr_db = psnr_db;
  obs.psnr_floor_db = 30.0;
  obs.frames = kFrames;
  obs.width = kWidth;
  obs.height = kHeight;
  obs.fps = kFps;
  obs.guarantees_window_cap = true;  // bound == cap
  const std::vector<VbvFourCategoryDryBatchInput> inputs = {
      dry_input("dry-a"), dry_input("dry-b"),
      dry_input("dry-c")};
  const VbvRotate4SyntheticEncode r =
      run_vbv_rotate4_synthetic_encode(inputs, obs);
  if (!r.ok()) return refuse(r.error);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  if (!r.real_encode || r.rotate.encode_runs != 1 ||
      r.rotate.dry.encode_runs != 0 ||
      r.rotate.selected_category != "synthetic_static" ||
      r.rotate.rotation_index != 12 ||
      !r.guarantees_window_cap ||
      r.vbv_bound_bps != 3'000'000 ||
      r.legacy_failure_window_bps != 3'031'632 ||
      r.legacy_held || !r.legacy_retained ||
      r.held != (r.window_within_cap &&
                 r.psnr_above_floor) ||
      r.window_within_cap !=
          (worst_window_bits <= 3'000'000) ||
      r.psnr_above_floor != (psnr_db >= 30.0))
    return check_failed("rotate4 synthetic verdict drift");

  // Probes: each must refuse by name, no lines.
  auto probe = [&inputs](const VbvRotateEncodeObservation& o,
                         const char* needle,
                         const char* what) {
    const VbvRotate4SyntheticEncode pr =
        run_vbv_rotate4_synthetic_encode(inputs, o);
    if (pr.ok() || !pr.lines.empty() ||
        !contains(pr.error, needle) ||
        pr.legacy_failure_window_bps != 3'031'632 ||
        !pr.legacy_retained)
      return check_failed(what);
    std::printf("probe_refused: %s\n", pr.error.c_str());
    return 0;
  };
  {
    auto o = obs;  // guarantees downgrade
    o.guarantees_window_cap = false;
    if (int rc = probe(o, "GUARANTEES_MUST_BE_TRUE",
                       "guarantees downgrade not refused"))
      return rc;
  }
  {
    auto o = obs;  // posing as an original capture
    o.frame_source =
        "synthetic_static_synthetic_derived_ppm_640x360_"
        "original_capture";
    if (int rc = probe(o, "FRAME_SOURCE_CAPTURE_CLAIM",
                       "capture claim not refused"))
      return rc;
  }
  {
    auto o = obs;  // posing as a fresh re-render
    o.frame_source =
        "synthetic_static_synthetic_derived_fresh_per_"
        "frame_rerender_ppm_not_original_capture";
    if (int rc = probe(o, "FRAME_SOURCE_FRESH_CLAIM",
                       "fresh claim not refused"))
      return rc;
  }
  {
    auto o = obs;  // undisclosed source
    o.frame_source = "synthetic_static_ppm_640x360";
    if (int rc = probe(o, "FRAME_SOURCE_UNDISCLOSED",
                       "undisclosed source not refused"))
      return rc;
  }
  {
    auto o = obs;  // replay posing as a real encode
    o.encoder = "observation_replay";
    if (int rc = probe(o, "REPLAY_POSES_AS_REAL",
                       "posing replay not refused"))
      return rc;
  }
  {
    auto o = obs;  // tight_2p5m: default_2m is pinned
    o.bitrate_bps = 2'500'000;
    o.maxrate_bps = 2'800'000;
    o.bufsize_bits = 560'000;
    if (int rc = probe(o, "PROFILE_MISMATCH",
                       "wrong profile not refused"))
      return rc;
  }

  std::printf(
      "M9_ROTATE4_SYNTHETIC_ENCODE_DEMO_OK batches=3 "
      "case_runs=12 rotation_index=12 rotation_round=4 "
      "selected_category=synthetic_static "
      "profile=default_2m real_encode=true "
      "encoder=ffmpeg_libx264_strict_vbv "
      "frame_source=%s synthetic=true derived=true "
      "original_capture=false "
      "fresh_per_frame_rerender=false still_renders=1 "
      "complexity_mean=%.4f complexity_peak=%.4f "
      "complexity_min=%.4f complexity_pairs=%d "
      "measured_window_bps=%lld window_cap_bps=3000000 "
      "window_within_cap=%s measured_psnr_db=%.2f "
      "psnr_floor_db=30.00 psnr_above_floor=%s held=%s "
      "guarantees_window_cap=true vbv_bound_bps=3000000 "
      "bound_equals_cap=true "
      "legacy_failure_window_bps=3031632 legacy_held=false "
      "legacy_retained=true hardware_encode=NOT_VERIFIED "
      "real_gpu=NOT_VERIFIED\n",
      kFrameSource, complexity_mean, complexity_peak,
      complexity_min, kFrames - 1,
      static_cast<long long>(worst_window_bits),
      r.window_within_cap ? "true" : "false", psnr_db,
      r.psnr_above_floor ? "true" : "false",
      r.held ? "true" : "false");
  return 0;
}
