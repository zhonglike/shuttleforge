// Shuttleforge M9 rotating spot-check fourth-round
// fresh encode demo (advance44, 2026-12-26): the
// advance29 rotation at index 15 --
// camera_fresh_rerender again, fourth round of the
// four classes, after advance43's index 14
// beach_v17, closing the fourth round -- encoded
// for real with ffmpeg libx264 strict VBV at
// tight_2p5m (bitrate 2500000, maxrate 2800000,
// bufsize 560000; VBV bound 3360000 > window cap
// 3000000, so guarantees_window_cap=false, written
// out, dual-checked against bound + dry summary
// and never upgraded; a guarantees=true upgrade
// claim refuses by name; legacy red 3031632 stays
// retained held=false). Frame source, disclosed
// verbatim in every line: every frame is
// re-rendered per frame by this demo from a
// disclosed synthetic CPU scene (sky/sea/sand,
// wave phase + cloud drift + parallax sway
// re-evaluated per frame, phase offset +167 vs the
// advance40 run) -- NOT derived, NOT a capture,
// and NOT the advance26 tri frames (advance26
// numbers ride as reference only). Measures frame
// complexity (mean/peak/min over 95 pairs), the
// worst sliding-1s window from ffprobe packets and
// PSNR vs the source frames with the ffmpeg psnr
// filter, then judges window<=cap / PSNR>=floor /
// held through run_vbv_rotate4_fresh_encode() with
// real_encode=true; held is reported as measured
// (a miss is a held=false verdict, exit stays 0).
// Probes: guarantees upgrade, advance26 tri claim,
// not_fresh conflict, derived posing (fresh flag
// off), undisclosed source, replay posing as real
// and a default_2m profile must refuse by name.
// CPU libx264 only; hardware encode / real GPU
// NOT_VERIFIED, carrier 0/4, template 0/7, READY
// NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m9_rotate4_fresh_encode_demo.cpp
//   -pthread -o /tmp/m9_rotate4_fresh_encode_demo
// Usage: m9_rotate4_fresh_encode_demo [temp-dir]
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

#include "weftforge/render/m8_m11_advance44_m9m10.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {
int refuse(const std::string& error) {
  std::fprintf(stderr,
               "M9_ROTATE4_FRESH_ENCODE_DEMO_FAILED:%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M9_ROTATE4_FRESH_ENCODE_DEMO_CHECK_FAILED:"
               "%s\n",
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
// Synthetic scene pixel re-evaluated per frame:
// t advances wave phase, cloud drift and parallax
// camera sway (sky/sea/sand shift by different
// amounts), so consecutive frames differ by scene
// re-evaluation, never by cropping a still.
// Integer math only, fully deterministic.
void scene_pixel(int x, int y, int frame, std::uint8_t* rgb) {
  const double t = frame / 24.0;
  const int sway_sky =
      static_cast<int>(std::lround(3.0 * std::sin(t * 0.9)));
  const int sway_sea =
      static_cast<int>(std::lround(7.0 * std::sin(t * 0.9)));
  const int sway_sand =
      static_cast<int>(std::lround(13.0 * std::sin(t * 0.9)));
  int r = 0;
  int g = 0;
  int b = 0;
  if (y < 150) {  // sky + sun + drifting cloud blobs
    const int sx = x + sway_sky;
    r = 96 + y * 70 / 150;
    g = 150 + y * 50 / 150;
    b = 210 - y * 30 / 150;
    const int dx = sx - 490;
    const int dy = y - 55;
    const int dist2 = dx * dx + dy * dy;
    if (dist2 < 45 * 45) {
      const int lift = 80 * (45 * 45 - dist2) / (45 * 45);
      r += lift;
      g += lift / 2;
    }
    for (int c = 0; c < 3; ++c) {
      const int cx = 90 + c * 210 +
                     static_cast<int>(frame * (1 + c)) % 160;
      const int cy = 38 + c * 34;
      const int cdx = (sx - cx) * 2;
      const int cdy = (y - cy) * 5;
      if (cdx * cdx + cdy * cdy < 90 * 90) {
        r -= 34;
        g -= 30;
        b -= 22;
      }
    }
  } else if (y < 255) {  // sea, wave phase advancing
    const int sx = x + sway_sea;
    const int depth = y - 150;
    r = 30 + depth * 40 / 105;
    g = 120 + depth * 50 / 105;
    b = 170 - depth * 40 / 105;
    const int wave =
        static_cast<int>(std::lround(
            14.0 * std::sin((sx + frame * 6) * 0.055 +
                            depth * 0.11)));
    g += wave;
    b += wave / 2;
    if (((sx / 6) + (y / 3) + frame / 4) % 2) g += 16;
    const std::uint32_t sparkle =
        static_cast<std::uint32_t>(sx) * 374761393u +
        static_cast<std::uint32_t>(y) * 668265263u +
        static_cast<std::uint32_t>(frame / 6) * 2246822519u;
    if ((sparkle >> 7) % 29u == 0u) {
      r += 44;
      g += 44;
      b += 36;
    }
    const int foam = (y - 150 - frame * 2) % 42;
    if (foam >= 0 && foam < 3) {
      r += 80;
      g += 72;
      b += 62;
    }
  } else {  // sand, wet band breathing with the waves
    const int sx = x + sway_sand;
    const int depth = y - 255;
    r = 205 - depth * 30 / 105;
    g = 180 - depth * 35 / 105;
    b = 130 - depth * 30 / 105;
    if (((sx / 8) + (y / 4)) % 2) r += 18;
    if (((sx / 5) + (y / 9)) % 2) g += 10;
    const int wet = 18 + static_cast<int>(std::lround(
                             10.0 * std::sin(t * 1.7)));
    if (depth < wet) {
      r -= 36;
      g -= 30;
      b -= 18;
    }
  }
  rgb[0] = static_cast<std::uint8_t>(std::clamp(r, 0, 255));
  rgb[1] = static_cast<std::uint8_t>(std::clamp(g, 0, 255));
  rgb[2] = static_cast<std::uint8_t>(std::clamp(b, 0, 255));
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
          "wf_adv40_m9_rotate4_fresh_demo";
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
      "camera_fresh_rerender_fresh_per_frame_rerender_"
      "synthetic_cpu_scene_640x360_not_derived_not_"
      "capture_not_advance26_tri_frames";
  std::printf(
      "frame_source=%s fresh_per_frame_rerender=true "
      "renderer=demo_synthetic_cpu_scene_per_frame "
      "camera_capture=false advance26_tri_frames=false\n",
      kFrameSource);
  // Render every frame fresh and measure complexity
  // (mean|diff|+0.01 over consecutive pairs).
  std::vector<std::uint8_t> prev;
  double complexity_sum = 0.0;
  double complexity_peak = 0.0;
  double complexity_min = 1e9;
  for (int f = 0; f < kFrames; ++f) {
    std::vector<std::uint8_t> raster(
        static_cast<std::size_t>(kWidth) *
        static_cast<std::size_t>(kHeight) * 3u);
    for (int y = 0; y < kHeight; ++y)
      for (int x = 0; x < kWidth; ++x)
        scene_pixel(x, y, f + 167,
                    &raster[(static_cast<std::size_t>(y) *
                                 static_cast<std::size_t>(
                                     kWidth) +
                             static_cast<std::size_t>(x)) *
                            3u]);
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
      "pairs=%d reference_advance26_mean=3.3811 "
      "reference_advance26_peak=4.2077\n",
      complexity_mean, complexity_peak, complexity_min,
      kFrames - 1);

  const fs::path mp4 = dir / "rotate4_fresh.mp4";
  const std::string encode_cmd =
      "ffmpeg -v error -y -framerate 24 -i \"" +
      (dir / "frames" / "frame_%04d.ppm").string() +
      "\" -c:v libx264 -pix_fmt yuv420p -r 24"
      " -b:v 2500000 -maxrate 2800000 -bufsize 560000"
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
      "profile=tight_2p5m bitrate=2500000 maxrate=2800000 "
      "bufsize=560000 vbv_bound=3360000 window_cap=3000000 "
      "frames=%d size=%dx%d fps=%d packets=%zu "
      "worst_window_bps=%lld avg_bps=%lld psnr_db=%.2f\n",
      kFrames, kWidth, kHeight, kFps, packets.size(),
      static_cast<long long>(worst_window_bits),
      static_cast<long long>(avg_bps), psnr_db);

  VbvRotate4FreshEncodeInput in;
  VbvRotateEncodeObservation& obs = in.obs;
  obs.category = "camera_fresh_rerender";
  obs.frame_source = kFrameSource;
  obs.real_encode = true;
  obs.encoder = "ffmpeg_libx264_strict_vbv";
  obs.bitrate_bps = 2'500'000;
  obs.maxrate_bps = 2'800'000;
  obs.bufsize_bits = 560'000;
  obs.window_cap_bps = 3'000'000;
  obs.measured_window_bps = worst_window_bits;
  obs.measured_avg_bps = avg_bps;
  obs.measured_psnr_db = psnr_db;
  obs.psnr_floor_db = 30.0;
  obs.frames = kFrames;
  obs.width = kWidth;
  obs.height = kHeight;
  obs.fps = kFps;
  obs.guarantees_window_cap = false;  // bound > cap
  in.fresh_per_frame_rerender = true;
  in.complexity_mean = complexity_mean;
  in.complexity_peak = complexity_peak;
  in.complexity_min = complexity_min;
  in.complexity_pairs = kFrames - 1;
  const std::vector<VbvFourCategoryDryBatchInput> inputs = {
      dry_input("dry-a"), dry_input("dry-b"),
      dry_input("dry-c")};
  const VbvRotate4FreshEncode r =
      run_vbv_rotate4_fresh_encode(inputs, in);
  if (!r.ok()) return refuse(r.error);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  if (!r.real_encode || r.rotate.encode_runs != 1 ||
      r.rotate.dry.encode_runs != 0 ||
      r.rotate.selected_category !=
          "camera_fresh_rerender" ||
      r.rotate.rotation_index != 15 ||
      !r.fresh_per_frame_rerender ||
      r.guarantees_window_cap ||
      r.vbv_bound_bps != 3'360'000 ||
      !r.complexity_measured ||
      r.complexity_pairs != kFrames - 1 ||
      r.legacy_failure_window_bps != 3'031'632 ||
      r.legacy_held || !r.legacy_retained ||
      r.held != (r.window_within_cap &&
                 r.psnr_above_floor) ||
      r.window_within_cap !=
          (worst_window_bits <= 3'000'000) ||
      r.psnr_above_floor != (psnr_db >= 30.0))
    return check_failed("rotate4 fresh verdict drift");

  // Probe 1: guarantees=true claim refuses (bound
  // 3360000 > cap, dual check).
  VbvRotate4FreshEncodeInput upgraded = in;
  upgraded.obs.guarantees_window_cap = true;
  const VbvRotate4FreshEncode upgraded_r =
      run_vbv_rotate4_fresh_encode(inputs, upgraded);
  if (upgraded_r.ok() || !upgraded_r.lines.empty() ||
      !contains(upgraded_r.error,
                "GUARANTEES_UPGRADE_REFUSED"))
    return check_failed("guarantees upgrade not refused");
  std::printf("guarantees_upgrade_refused: %s\n",
              upgraded_r.error.c_str());
  // Probe 2: not_fresh source under the fresh flag.
  VbvRotate4FreshEncodeInput conflict = in;
  conflict.obs.frame_source =
      "camera_fresh_rerender_synthetic_derived_ppm_"
      "not_fresh_per_frame_rerender_not_advance26_tri_"
      "frames";
  const VbvRotate4FreshEncode conflict_r =
      run_vbv_rotate4_fresh_encode(inputs, conflict);
  if (conflict_r.ok() ||
      !contains(conflict_r.error,
                "FRAME_SOURCE_MODE_CONFLICT"))
    return check_failed("mode conflict not refused");
  std::printf("mode_conflict_refused: %s\n",
              conflict_r.error.c_str());
  // Probe 3: derived posing (fresh flag off) in
  // the fresh-only fourth-round slot.
  VbvRotate4FreshEncodeInput posing_fresh = in;
  posing_fresh.fresh_per_frame_rerender = false;
  const VbvRotate4FreshEncode posing_fresh_r =
      run_vbv_rotate4_fresh_encode(inputs, posing_fresh);
  if (posing_fresh_r.ok() ||
      !contains(posing_fresh_r.error,
                "FRAME_SOURCE_NOT_FRESH"))
    return check_failed("derived posing not refused");
  std::printf("derived_posing_refused: %s\n",
              posing_fresh_r.error.c_str());
  // Probe 4: replay posing as a real encode refuses.
  VbvRotate4FreshEncodeInput posing = in;
  posing.obs.encoder = "observation_replay";
  const VbvRotate4FreshEncode posing_r =
      run_vbv_rotate4_fresh_encode(inputs, posing);
  if (posing_r.ok() ||
      !contains(posing_r.error, "REPLAY_POSES_AS_REAL"))
    return check_failed("posing replay not refused");
  std::printf("posing_replay_refused: %s\n",
              posing_r.error.c_str());
  // Probe 5: default_2m profile on the fresh class
  // refuses (tight_2p5m pinned).
  VbvRotate4FreshEncodeInput wrong_profile = in;
  wrong_profile.obs.bitrate_bps = 2'000'000;
  wrong_profile.obs.maxrate_bps = 2'400'000;
  wrong_profile.obs.bufsize_bits = 600'000;
  const VbvRotate4FreshEncode wrong_r =
      run_vbv_rotate4_fresh_encode(inputs, wrong_profile);
  if (wrong_r.ok() ||
      !contains(wrong_r.error, "PROFILE_MISMATCH"))
    return check_failed("wrong profile not refused");
  std::printf("wrong_profile_refused: %s\n",
              wrong_r.error.c_str());

  // Probe 6: advance26 tri-frame impersonation and
  // an undisclosed source (missing not-tri token).
  {
    VbvRotate4FreshEncodeInput tri = in;
    tri.obs.frame_source =
        "camera_fresh_rerender_fresh_per_frame_rerender_"
        "synthetic_advance26_tri_frames";
    const VbvRotate4FreshEncode tri_r =
        run_vbv_rotate4_fresh_encode(inputs, tri);
    if (tri_r.ok() || !tri_r.lines.empty() ||
        !contains(tri_r.error,
                  "FRAME_SOURCE_ADVANCE26_TRI_CLAIM") ||
        tri_r.legacy_failure_window_bps != 3'031'632 ||
        !tri_r.legacy_retained)
      return check_failed("tri claim not refused");
    std::printf("advance26_tri_claim_refused: %s\n",
                tri_r.error.c_str());
    VbvRotate4FreshEncodeInput undisclosed = in;
    undisclosed.obs.frame_source =
        "camera_fresh_rerender_fresh_per_frame_rerender_"
        "synthetic_cpu_scene_640x360_not_derived_not_"
        "capture";
    const VbvRotate4FreshEncode undisclosed_r =
        run_vbv_rotate4_fresh_encode(inputs, undisclosed);
    if (undisclosed_r.ok() ||
        !contains(undisclosed_r.error,
                  "FRAME_SOURCE_UNDISCLOSED"))
      return check_failed("undisclosed source not refused");
    std::printf("undisclosed_source_refused: %s\n",
                undisclosed_r.error.c_str());
  }

  std::printf(
      "M9_ROTATE4_FRESH_ENCODE_DEMO_OK batches=3 "
      "case_runs=12 rotation_index=15 rotation_round=4 "
      "selected_category=camera_fresh_rerender "
      "profile=tight_2p5m real_encode=true "
      "encoder=ffmpeg_libx264_strict_vbv "
      "frame_source=%s fresh_per_frame_rerender=true "
      "complexity_mean=%.4f complexity_peak=%.4f "
      "complexity_min=%.4f complexity_pairs=%d "
      "reference_advance26_mean=3.3811 "
      "reference_advance26_peak=4.2077 "
      "reference_advance26_window_bps=2677960 "
      "reference_advance26_psnr_db=37.87 "
      "measured_window_bps=%lld window_cap_bps=3000000 "
      "window_within_cap=%s measured_psnr_db=%.2f "
      "psnr_floor_db=30.00 psnr_above_floor=%s held=%s "
      "guarantees_window_cap=false vbv_bound_bps=3360000 "
      "bound_exceeds_cap=true never_upgraded=true "
      "advance26_tri_frames=false reference_only=true "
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
