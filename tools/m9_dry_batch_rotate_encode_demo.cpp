// Shuttleforge M9 dry batch + rotating spot-check
// real encode demo (advance29, 2026-12-26): replays
// three labelled four-category sets dry through
// run_vbv_dry_batch_rotate_encode(), selects ONE
// category by rotation (default rotation_index=0,
// synthetic_static, the cheapest), generates derived
// synthetic static PPM frames (disclosed verbatim as
// synthetic_static_derived_ppm_..._not_camera_
// capture -- not the original regression capture),
// encodes them for real with ffmpeg libx264 strict
// VBV at default_2m (bitrate 2000000, maxrate
// 2400000, bufsize 600000, bound 3000000 == cap,
// guarantees_window_cap=true for this category),
// measures the worst sliding-1s window from ffprobe
// packets and PSNR vs the source frames with the
// ffmpeg psnr filter, and judges window<=cap /
// PSNR>=floor / held through the advance29 layer
// with real_encode=true. The guarantees=false
// categories (camera_motion, camera_fresh_rerender)
// are written out, never upgraded; legacy red
// 3031632 stays retained held=false. Probes: a
// replay posing as real, an undisclosed frame
// source and a category/rotation mismatch must
// refuse by name. CPU libx264 only; hardware encode
// / real GPU NOT_VERIFIED, carrier 0/4, template
// 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m9_dry_batch_rotate_encode_demo.cpp
//   -pthread -o /tmp/m9_dry_batch_rotate_encode_demo
// Usage: m9_dry_batch_rotate_encode_demo [temp-dir]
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

#include "weftforge/render/m8_m11_advance29.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {
int refuse(const std::string& error) {
  std::fprintf(stderr,
               "M9_DRY_BATCH_ROTATE_ENCODE_DEMO_FAILED:%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(
      stderr,
      "M9_DRY_BATCH_ROTATE_ENCODE_DEMO_CHECK_FAILED:%s\n",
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
bool write_ppm(const fs::path& path, int width, int height) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if (!out) return false;
  out << "P6\n" << width << ' ' << height << "\n255\n";
  std::vector<std::uint8_t> raster(
      static_cast<std::size_t>(width) *
      static_cast<std::size_t>(height) * 3u);
  for (int y = 0; y < height; ++y)
    for (int x = 0; x < width; ++x) {
      const std::size_t i =
          (static_cast<std::size_t>(y) *
               static_cast<std::size_t>(width) +
           static_cast<std::size_t>(x)) *
          3u;
      const int checker = ((x / 16) + (y / 16)) % 2;
      raster[i] = static_cast<std::uint8_t>(
          (x * 255 / width + (checker ? 40 : 0)) % 256);
      raster[i + 1] =
          static_cast<std::uint8_t>(y * 255 / height);
      raster[i + 2] = static_cast<std::uint8_t>(
          (x + y) * 255 / (width + height));
    }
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
          "wf_adv29_m9_rotate_encode_demo";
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
  constexpr int kFrames = 48;
  constexpr int kFps = 24;
  for (int f = 0; f < kFrames; ++f) {
    char name[64];
    std::snprintf(name, sizeof(name), "frame_%04d.ppm", f);
    if (!write_ppm(dir / "frames" / name, kWidth, kHeight))
      return refuse(std::string("M9_DEMO_FRAME_WRITE_FAILED:") +
                    name);
  }
  const fs::path mp4 = dir / "rotate_spotcheck.mp4";
  const std::string encode_cmd =
      "ffmpeg -v error -y -framerate 24 -i \"" +
      (dir / "frames" / "frame_%04d.ppm").string() +
      "\" -c:v libx264 -pix_fmt yuv420p -r 24"
      " -b:v 2000000 -maxrate 2400000 -bufsize 600000"
      " -g 48 -keyint_min 48 -sc_threshold 0"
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
      "bitrate=2000000 maxrate=2400000 bufsize=600000 "
      "frames=%d size=%dx%d fps=%d packets=%zu "
      "worst_window_bps=%lld avg_bps=%lld psnr_db=%.2f\n",
      kFrames, kWidth, kHeight, kFps, packets.size(),
      static_cast<long long>(worst_window_bits),
      static_cast<long long>(avg_bps), psnr_db);

  VbvRotateEncodeObservation obs;
  obs.category = "synthetic_static";
  obs.frame_source =
      "synthetic_static_derived_ppm_static_gradient_"
      "checker_640x360_not_camera_capture";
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
  obs.guarantees_window_cap = true;
  const std::vector<VbvFourCategoryDryBatchInput> inputs = {
      dry_input("dry-a"), dry_input("dry-b"),
      dry_input("dry-c")};
  const VbvDryBatchRotateEncode r =
      run_vbv_dry_batch_rotate_encode(inputs, 0, obs);
  if (!r.ok()) return refuse(r.error);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  if (!r.held || !r.window_within_cap ||
      !r.psnr_above_floor || !r.real_encode ||
      r.encode_runs != 1 || r.dry.encode_runs != 0 ||
      r.selected_category != "synthetic_static" ||
      !r.guarantees_window_cap ||
      r.legacy_failure_window_bps != 3'031'632 ||
      r.legacy_held || !r.legacy_retained)
    return check_failed("rotate encode verdict drift");

  // Probe 1: replay posing as a real encode refuses.
  VbvRotateEncodeObservation posing = obs;
  posing.encoder = "observation_replay";
  const VbvDryBatchRotateEncode posing_r =
      run_vbv_dry_batch_rotate_encode(inputs, 0, posing);
  if (posing_r.ok() || !posing_r.lines.empty() ||
      !contains(posing_r.error, "ENCODER_UNEXPECTED"))
    return check_failed("posing replay not refused");
  std::printf("posing_replay_refused: %s\n",
              posing_r.error.c_str());
  // Probe 2: undisclosed frame source refuses.
  VbvRotateEncodeObservation undisclosed = obs;
  undisclosed.frame_source = "camera_capture_640x360";
  const VbvDryBatchRotateEncode undisclosed_r =
      run_vbv_dry_batch_rotate_encode(inputs, 0, undisclosed);
  if (undisclosed_r.ok() ||
      !contains(undisclosed_r.error,
                "FRAME_SOURCE_UNDISCLOSED"))
    return check_failed("undisclosed source not refused");
  std::printf("undisclosed_source_refused: %s\n",
              undisclosed_r.error.c_str());
  // Probe 3: rotation/category mismatch refuses.
  const VbvDryBatchRotateEncode mismatch_r =
      run_vbv_dry_batch_rotate_encode(inputs, 1, obs);
  if (mismatch_r.ok() ||
      !contains(mismatch_r.error,
                "CATEGORY_MISMATCH:rotation_index=1:selected="
                "camera_motion"))
    return check_failed("category mismatch not refused");
  std::printf("category_mismatch_refused: %s\n",
              mismatch_r.error.c_str());

  std::printf(
      "M9_DRY_BATCH_ROTATE_ENCODE_DEMO_OK batches=3 "
      "case_runs=12 rotation_index=0 "
      "selected_category=synthetic_static real_encode=true "
      "encoder=ffmpeg_libx264_strict_vbv "
      "frame_source=synthetic_static_derived_ppm_static_"
      "gradient_checker_640x360_not_camera_capture "
      "measured_window_bps=%lld window_cap_bps=3000000 "
      "measured_psnr_db=%.2f psnr_floor_db=30.00 held=true "
      "guarantees_window_cap=true "
      "camera_motion_guarantees_window_cap=false "
      "camera_fresh_guarantees_window_cap=false "
      "legacy_failure_window_bps=3031632 legacy_held=false "
      "legacy_retained=true hardware_encode=NOT_VERIFIED "
      "real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(worst_window_bits), psnr_db);
  return 0;
}
