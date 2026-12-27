// M8-M11 advance fifty-second-cut B-group tests
// (2026-12-26): M9 rotating spot-check sixth round
// camera_fresh_rerender class at rotation_index=23
// (closing the sixth round after advance51 index 22
// beach_v17; tight_2p5m pinned, VBV bound 3360000 >
// cap 3000000, guarantees_window_cap=false
// dual-checked against bound + dry summary,
// guarantees upgrade and default_2m refuse by name,
// never upgraded; observation replayed explicitly
// real_encode=false -- the real ffmpeg strict-VBV
// encode over fresh per-frame re-rendered synthetic
// CPU frames runs in the demo; fresh+synthetic+cpu+
// not-advance26-tri disclosure required, derived /
// capture / tri claims and replay impersonation
// refuse by name, legacy red 3031632 retained
// held=false, measured misses are held=false
// verdicts), M10 advance51 forty-two stages joined
// to the batch index audit export-full read-back
// layer (manifest JSON exported to its own
// directory and read back, read-back manifest x
// prev-chain/audit/index/entries crossed from the
// raw bytes, forty-four stages, mismatched=3
// unaffected=2; forged manifest/prev-chain/audit/
// index/entry, an existing manifest target and a
// bad tamper config refuse by name with no
// lines/stages/JSON, no half product).
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / vsync / audio /
// hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance52_m9m10.cpp -pthread
//   -o /tmp/t52m9m10
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance52_m9m10.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool cond, const char* expr, int line) {
  ++g_checks;
  if (!cond) {
    ++g_failures;
    std::printf("FAIL line %d: %s\n", line, expr);
  }
}
#define CHECK(cond) check(static_cast<bool>(cond), #cond, __LINE__)

bool contains(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos;
}
bool any_contains(const std::vector<std::string>& lines,
                  const char* needle) {
  for (const std::string& l : lines)
    if (contains(l, needle)) return true;
  return false;
}
struct TempDir {
  fs::path dir;
  explicit TempDir(const std::string& name) {
    dir = fs::temp_directory_path() / name;
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  ~TempDir() {
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
};
bool replace_once(std::string& text, const std::string& from,
                  const std::string& to) {
  const std::size_t at = text.find(from);
  if (at == std::string::npos) return false;
  text.replace(at, from.size(), to);
  return true;
}

// ---- M10 three-document tamper chain fixtures ----
DissolveDocument doc_65s() {
  DissolveDocument doc;
  auto hard = [&doc](double at, const char* shot) {
    CameraCut c;
    c.at_s = at;
    c.shot = shot;
    c.transition = CutTransition::Hard;
    doc.cuts.push_back(c);
  };
  auto dissolve = [&doc](double at, double len,
                         const char* from, const char* to) {
    CameraCut c;
    c.at_s = at;
    c.shot = to;
    c.transition = CutTransition::Dissolve;
    c.dissolve_s = len;
    doc.cuts.push_back(c);
    DissolveTrack t;
    t.from_shot = from;
    t.to_shot = to;
    t.keys = {{at, 0.0f},
              {at + len / 2, 0.4f},
              {at + len, 1.0f}};
    doc.tracks.push_back(t);
  };
  hard(0.0, "shot_a");
  dissolve(8.0, 2.0, "shot_a", "shot_b");
  hard(20.0, "shot_c");
  dissolve(30.0, 1.5, "shot_c", "shot_d");
  hard(45.0, "shot_e");
  hard(55.0, "shot_f");
  return doc;
}
AvOffsetSvgBatchItem make_item(const char* id,
                               double drift_ppm,
                               const char* label) {
  FullFilmAlignConfig cfg;
  cfg.dissolve.initial_shot = "shot_a";
  cfg.dissolve.align.refresh_hz = 60.0;
  cfg.dissolve.align.fps = 24.0;
  cfg.dissolve.align.duration_s = 65.0;
  cfg.dissolve.align.drift_ppm = drift_ppm;
  AvOffsetSvgConfig base;
  base.width = 1280;
  base.height = 480;
  base.title = std::string("audit batch ") + id;
  AvOffsetSvgBatchItem item;
  item.id = id;
  item.file_name = std::string(id) + ".svg";
  item.document =
      build_full_film_multitrack_peak_annotated_svg(
          doc_65s(), cfg, 260, base, label);
  return item;
}
std::vector<AvOffsetSvgBatchItem> chain_items() {
  return {make_item("drift_plus300", 300.0, "peak-plus300"),
          make_item("drift_minus200", -200.0,
                    "peak-minus200"),
          make_item("drift_zero", 0.0, "peak-zero"),
          make_item("drift_plus150", 150.0, "peak-plus150"),
          make_item("drift_minus75", -75.0,
                    "peak-minus75")};
}
AvOffsetSvgBatchThreeTamperConfig multi3_cfg() {
  AvOffsetSvgBatchThreeTamperConfig cfg;
  cfg.tamper_ids = {"drift_zero", "drift_minus75",
                    "drift_plus300"};
  return cfg;
}

// ---- M9 rotating sixth-round fresh encode ----
VbvFourCategoryDryBatchInput dry_input(const char* label) {
  VbvFourCategoryDryBatchInput in;
  in.label = label;
  in.cases =
      vbv_multi_content_regression_cases_four_categories();
  return in;
}
std::vector<VbvFourCategoryDryBatchInput> dry_inputs() {
  return {dry_input("dry-a"), dry_input("dry-b"),
          dry_input("dry-c")};
}

// Observation replay (real_encode=false) in the
// shape of the demo's real fresh encode; never
// claimed as one here. Real ffmpeg runs in demo.
VbvRotate6FreshEncodeInput fresh_replay_input() {
  VbvRotate6FreshEncodeInput in;
  VbvRotateEncodeObservation& obs = in.obs;
  obs.category = "camera_fresh_rerender";
  obs.frame_source =
      "camera_fresh_rerender_fresh_per_frame_rerender_"
      "synthetic_cpu_scene_640x360_not_derived_not_"
      "capture_not_advance26_tri_frames";
  obs.real_encode = false;
  obs.encoder = "observation_replay";
  obs.bitrate_bps = 2'500'000;  // tight_2p5m
  obs.maxrate_bps = 2'800'000;
  obs.bufsize_bits = 560'000;  // bound 3360000 > cap
  obs.window_cap_bps = 3'000'000;
  obs.measured_window_bps = 2'813'440;
  obs.measured_avg_bps = 2'402'816;
  obs.measured_psnr_db = 40.63;
  obs.psnr_floor_db = 30.0;
  obs.frames = 96;
  obs.width = 640;
  obs.height = 360;
  obs.fps = 24;
  obs.guarantees_window_cap = false;  // bound > cap
  in.fresh_per_frame_rerender = true;
  in.complexity_mean = 3.6041;
  in.complexity_peak = 4.5120;
  in.complexity_min = 2.7015;
  in.complexity_pairs = 95;
  return in;
}

void test_m9_rotate6_fresh() {
  const char* want_rotation[24] = {
      "synthetic_static", "camera_motion", "beach_v17",
      "camera_fresh_rerender", "synthetic_static",
      "camera_motion", "beach_v17",
      "camera_fresh_rerender", "synthetic_static",
      "camera_motion", "beach_v17",
      "camera_fresh_rerender", "synthetic_static",
      "camera_motion", "beach_v17",
      "camera_fresh_rerender", "synthetic_static",
      "camera_motion", "beach_v17",
      "camera_fresh_rerender", "synthetic_static",
      "camera_motion", "beach_v17",
      "camera_fresh_rerender"};
  for (int i = 0; i < 24; ++i)
    CHECK(vbv_rotate_category(i) == want_rotation[i]);
  CHECK(kVbvRotate6FreshBoundBps == 3'360'000);
  CHECK(kVbvRotate6FreshBoundBps > kVbvRotateWindowCapBps);
  CHECK(std::string(kVbvRotate6FreshProfile) == "tight_2p5m");
  const VbvRotate6FreshEncodeInput in = fresh_replay_input();
  const VbvRotate6FreshEncode r =
      run_vbv_rotate6_fresh_encode(dry_inputs(), in);
  CHECK(r.ok());
  if (!r.ok())
    std::printf("m9 rotate6 fresh error: %s\n", r.error.c_str());
  CHECK(r.rotate.ok());
  CHECK(r.rotate.rotation_index == 23);
  CHECK(r.rotate.selected_category == "camera_fresh_rerender");
  CHECK(r.rotate.dry.encode_runs == 0);
  CHECK(r.rotate.dry.render_runs == 0);
  CHECK(!r.real_encode);  // replay, explicit
  CHECK(r.rotate.encode_runs == 0);
  CHECK(r.fresh_per_frame_rerender);
  CHECK(r.profile_name == "tight_2p5m");
  CHECK(r.window_within_cap);
  CHECK(r.psnr_above_floor);
  CHECK(r.held);
  CHECK(!r.guarantees_window_cap);  // bound > cap
  CHECK(!r.rotate.guarantees_window_cap);
  CHECK(r.vbv_bound_bps == 3'360'000);
  CHECK(r.window_cap_bps == 3'000'000);
  CHECK(r.complexity_measured);
  CHECK(r.complexity_pairs == 95);
  CHECK(r.legacy_failure_window_bps == 3'031'632);
  CHECK(!r.legacy_held);
  CHECK(r.legacy_retained);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines, "M9_ROTATE6_FRESH_ENCODE "));
  CHECK(any_contains(r.lines, "rotation_index=23"));
  CHECK(any_contains(r.lines, "rotation_round=6"));
  CHECK(any_contains(r.lines,
                     "selected_category=camera_fresh_rerender"));
  CHECK(any_contains(r.lines, "profile=tight_2p5m"));
  CHECK(any_contains(r.lines,
                     "fresh_per_frame_rerender=true "
                     "synthetic=true cpu_scene=true"));
  CHECK(any_contains(r.lines, "derived=false capture=false"));
  CHECK(any_contains(r.lines, "advance26_tri_frames=false"));
  CHECK(any_contains(r.lines, "vbv_bound_bps=3360000"));
  CHECK(any_contains(r.lines, "bound_exceeds_cap=true"));
  CHECK(any_contains(r.lines, "guarantees_window_cap=false"));
  CHECK(any_contains(r.lines,
                     "guarantees_dual_checked="
                     "bound+dry_summary"));
  CHECK(any_contains(r.lines, "never_upgraded=true"));
  CHECK(any_contains(r.lines, "measured_window_bps=2813440"));
  CHECK(any_contains(r.lines, "measured_psnr_db=40.63"));
  CHECK(any_contains(r.lines, "complexity_mean=3.6041"));
  CHECK(any_contains(r.lines, "reference_only=true"));
  CHECK(any_contains(r.lines, "real_encode=false"));
  CHECK(any_contains(r.lines, "held=true"));
  CHECK(any_contains(r.lines,
                     "legacy_failure_window_bps=3031632"));
  CHECK(any_contains(r.lines, "legacy_held=false"));
  CHECK(any_contains(r.lines, "legacy_retained=true"));
  CHECK(any_contains(r.lines,
                     "hardware_encode=NOT_VERIFIED"));
  CHECK(any_contains(r.lines, "real_gpu=NOT_VERIFIED"));
  CHECK(r.hash != 0);
  const VbvRotate6FreshEncode again =
      run_vbv_rotate6_fresh_encode(dry_inputs(), in);
  CHECK(again.ok() && again.hash == r.hash &&
        again.lines == r.lines);
  {
    auto over = in;  // measured miss: verdict, not refusal
    over.obs.measured_window_bps = 3'031'632;
    const VbvRotate6FreshEncode v =
        run_vbv_rotate6_fresh_encode(dry_inputs(), over);
    CHECK(v.ok() && !v.window_within_cap && !v.held);
    CHECK(!v.guarantees_window_cap);
    CHECK(v.legacy_failure_window_bps == 3'031'632);
    CHECK(v.legacy_retained && !v.legacy_held);
  }
  {
    auto at_cap = in;
    at_cap.obs.measured_window_bps = 3'000'000;
    const VbvRotate6FreshEncode v =
        run_vbv_rotate6_fresh_encode(dry_inputs(), at_cap);
    CHECK(v.ok() && v.held && v.window_within_cap);
    CHECK(!v.guarantees_window_cap);
  }
  {
    auto blurry = in;
    blurry.obs.measured_psnr_db = 29.99;
    const VbvRotate6FreshEncode v =
        run_vbv_rotate6_fresh_encode(dry_inputs(), blurry);
    CHECK(v.ok() && !v.psnr_above_floor && !v.held);
    CHECK(v.window_within_cap);
  }
}

void test_m9_rotate6_fresh_refusals() {
  const VbvRotate6FreshEncodeInput in = fresh_replay_input();
  auto refused = [](const VbvRotate6FreshEncodeInput& o,
                    const char* needle) {
    const VbvRotate6FreshEncode r =
        run_vbv_rotate6_fresh_encode(dry_inputs(), o);
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(r.hash == 0);
    CHECK(!r.held);
    CHECK(!r.guarantees_window_cap);
    CHECK(!r.complexity_measured);
    if (!contains(r.error, needle))
      std::printf("m9 refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(r.error, "M9_ROTATE6_FRESH_ENCODE_"));
    CHECK(r.legacy_failure_window_bps == 3'031'632);
    CHECK(!r.legacy_held);
    CHECK(r.legacy_retained);
    CHECK(r.vbv_bound_bps == 3'360'000);
    CHECK(r.window_cap_bps == 3'000'000);
  };
  {
    auto o = in;  // guarantees upgrade claim
    o.obs.guarantees_window_cap = true;
    refused(o, "GUARANTEES_UPGRADE_REFUSED");
    const VbvRotate6FreshEncode r =
        run_vbv_rotate6_fresh_encode(dry_inputs(), o);
    CHECK(contains(r.error, "vbv_bound_bps=3360000"));
    CHECK(contains(r.error, "bound_exceeds_cap=true"));
    CHECK(contains(r.error, "never_upgraded=true"));
    CHECK(contains(r.error,
                   "guarantees_dual_checked=bound+dry_summary"));
  }
  {
    auto o = in;  // default_2m: tight_2p5m is pinned
    o.obs.bitrate_bps = 2'000'000;
    o.obs.maxrate_bps = 2'400'000;
    o.obs.bufsize_bits = 600'000;
    refused(o, "PROFILE_MISMATCH");
  }
  {
    auto o = in;  // advance26 tri impersonation
    o.obs.frame_source =
        "camera_fresh_rerender_fresh_per_frame_rerender_"
        "synthetic_cpu_advance26_tri_frames";
    refused(o, "FRAME_SOURCE_ADVANCE26_TRI_CLAIM");
  }
  {
    auto o = in;  // capture claim
    o.obs.frame_source =
        "camera_fresh_rerender_fresh_per_frame_rerender_"
        "synthetic_cpu_camera_capture_not_advance26_tri_"
        "frames";
    refused(o, "FRAME_SOURCE_CAPTURE_CLAIM");
  }
  {
    auto o = in;  // derived posing, fresh flag off
    o.fresh_per_frame_rerender = false;
    refused(o, "FRAME_SOURCE_NOT_FRESH");
  }
  {
    auto o = in;  // not_fresh token conflict
    o.obs.frame_source =
        "camera_fresh_rerender_synthetic_cpu_derived_ppm_"
        "not_fresh_per_frame_rerender_not_advance26_tri_"
        "frames";
    refused(o, "FRAME_SOURCE_MODE_CONFLICT");
  }
  {
    auto o = in;  // undisclosed (no cpu / not-tri)
    o.obs.frame_source =
        "camera_fresh_rerender_fresh_per_frame_rerender_"
        "synthetic_scene";
    refused(o, "FRAME_SOURCE_UNDISCLOSED");
  }
  {
    auto o = in;  // complexity missing
    o.complexity_mean = 0.0;
    o.complexity_peak = 0.0;
    o.complexity_min = 0.0;
    o.complexity_pairs = 0;
    refused(o, "COMPLEXITY_MISSING");
  }
  {
    auto o = in;  // complexity shape
    o.complexity_pairs = 94;
    refused(o, "COMPLEXITY_SHAPE_INVALID");
  }
  {
    auto o = in;  // replay posing as real
    o.obs.real_encode = true;
    refused(o, "REPLAY_POSES_AS_REAL");
  }
  {
    auto o = in;  // real encoder without real encode
    o.obs.encoder = "ffmpeg_libx264_strict_vbv";
    refused(o, "REAL_ENCODER_WITHOUT_REAL_ENCODE");
  }
  {
    auto o = in;  // wrong rotation class
    o.obs.category = "beach_v17";
    refused(o, "CATEGORY_MISMATCH");
  }
}

// ---- M10 forty-two stages + batch index audit export-full ----

void test_m10_fortytwo_stage_batch_index_audit_export_full_export() {
  TempDir chain_tmp("wf_adv52_multi3_audit_chain");
  TempDir batch_tmp("wf_adv52_multi3_audit_batch");
  TempDir audit_tmp("wf_adv52_multi3_audit_audit");
  TempDir index_tmp("wf_adv52_multi3_audit_index");
  TempDir export_tmp("wf_adv52_multi3_audit_export");
  TempDir index_export_tmp("wf_adv52_multi3_index_export");
  TempDir chain_export_tmp("wf_adv52_multi3_chain_export");
  TempDir full_chain_export_tmp(
      "wf_adv52_multi3_full_chain_export");
  TempDir audit_full_chain_export_tmp(
      "wf_adv52_multi3_audit_full_chain_export");
  TempDir batch_index_chain_full_export_tmp(
      "wf_adv52_multi3_batch_index_chain_full_export");
  TempDir audit_chain_full_export_tmp(
      "wf_adv52_multi3_audit_chain_full_export");
  TempDir batch_index_export_chain_full_export_tmp(
      "wf_adv52_multi3_batch_index_export_chain_full");
  TempDir audit_export_chain_full_export_tmp(
      "wf_adv52_multi3_audit_export_chain_full");
  TempDir batch_index_chain_export_full_export_tmp(
      "wf_adv52_multi3_batch_index_chain_export_full");
  TempDir audit_chain_export_full_export_tmp(
      "wf_adv52_multi3_audit_chain_export_full");
  TempDir batch_index_audit_export_full_export_tmp(
      "wf_adv52_multi3_batch_index_audit_export_full");
  const AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport
      r = run_av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export(
          chain_items(), chain_tmp.dir, batch_tmp.dir,
          audit_tmp.dir, index_tmp.dir, export_tmp.dir,
          index_export_tmp.dir, chain_export_tmp.dir,
          full_chain_export_tmp.dir,
          audit_full_chain_export_tmp.dir,
          batch_index_chain_full_export_tmp.dir,
          audit_chain_full_export_tmp.dir,
          batch_index_export_chain_full_export_tmp.dir,
          audit_export_chain_full_export_tmp.dir,
          batch_index_chain_export_full_export_tmp.dir,
          audit_chain_export_full_export_tmp.dir,
          batch_index_audit_export_full_export_tmp.dir, multi3_cfg());
  CHECK(r.ok());
  if (!r.ok()) {
    std::printf("m10 fortytwo-stage batch index audit export-full full chain error: %s\n",
                r.error.c_str());
    return;
  }
  CHECK(r.base.ok());
  CHECK(r.base.stages.size() == 42);
  CHECK(r.cross.ok());
  CHECK(r.stages ==
        av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export_stages());
  CHECK(r.stages.size() == 44);
  CHECK(r.stages[24] == "audit_chain_export_readback");
  CHECK(r.stages[25] == "audit_chain_export_cross_check");
  CHECK(r.stages[26] ==
        "batch_index_full_chain_export_readback");
  CHECK(r.stages[27] ==
        "batch_index_full_chain_export_cross_check");
  CHECK(r.stages[28] ==
        "audit_full_chain_export_readback");
  CHECK(r.stages[29] ==
        "audit_full_chain_export_cross_check");
  CHECK(r.stages[30] ==
        "batch_index_chain_full_export_readback");
  CHECK(r.stages[31] ==
        "batch_index_chain_full_export_cross_check");
  CHECK(r.stages[32] == "audit_chain_full_export_readback");
  CHECK(r.stages[33] ==
        "audit_chain_full_export_cross_check");
  CHECK(r.stages[34] ==
        "batch_index_export_chain_full_readback");
  CHECK(r.stages[35] ==
        "batch_index_export_chain_full_cross_check");
  CHECK(r.stages[36] ==
        "audit_export_chain_full_readback");
  CHECK(r.stages[37] ==
        "audit_export_chain_full_cross_check");
  CHECK(r.stages[38] ==
        "batch_index_chain_export_full_readback");
  CHECK(r.stages[39] ==
        "batch_index_chain_export_full_cross_check");
  CHECK(r.stages[40] ==
        "audit_chain_export_full_readback");
  CHECK(r.stages[41] ==
        "audit_chain_export_full_cross_check");
  CHECK(r.stages[42] ==
        "batch_index_audit_export_full_readback");
  CHECK(r.stages.back() ==
        "batch_index_audit_export_full_cross_check");
  CHECK(r.document_count == 5);
  CHECK(r.mismatched == 3);
  CHECK(r.unaffected == 2);
  CHECK(r.hash_checked == 5);
  CHECK(r.peak_checked == 5);
  CHECK(r.localized_ids ==
        (std::vector<std::string>{"drift_plus300",
                                  "drift_zero",
                                  "drift_minus75"}));
  CHECK(r.localized_index_positions ==
        (std::vector<std::int64_t>{0, 2, 4}));
  CHECK(r.tamper_offsets == r.base.tamper_offsets);
  CHECK(r.total_bytes == r.base.total_bytes);
  CHECK(r.verify_hash == r.base.verify_hash);
  CHECK(r.audit_hash == r.base.audit_hash);
  CHECK(r.audit_hash ==
        advance20_detail::fnv1a(r.audit_json));
  CHECK(r.index_hash == r.base.index_hash);
  CHECK(r.batch_hash == r.base.batch_hash);
  CHECK(r.chain_hash ==
        advance20_detail::fnv1a(r.chain_json));
  CHECK(r.chain_json ==
        build_av_offset_svg_batch_multi3_batch_index_audit_export_full_manifest(
            r.base));
  CHECK(contains(r.chain_json, "\"stage_count\": 44"));
  CHECK(contains(r.chain_json, "\"prev_chain_hash\":"));
  CHECK(r.prev_chain_hash == r.base.chain_hash);
  CHECK(r.prev_chain_json == r.base.chain_json);
  CHECK(contains(r.chain_json, "\"mismatched\": 3"));
  CHECK(contains(r.chain_json, "\"unaffected\": 2"));
  CHECK(r.audit_json == r.base.audit_json);
  CHECK(r.index_json == r.base.index_json);
  CHECK(r.tamper_error == r.base.tamper_error);
  CHECK(r.hash != 0);
  CHECK(fs::exists(export_tmp.dir / "audit.json"));
  CHECK(fs::exists(index_export_tmp.dir / "index.json"));
  CHECK(fs::exists(chain_export_tmp.dir / "chain.json"));
  CHECK(fs::exists(full_chain_export_tmp.dir /
                   "full_chain.json"));
  CHECK(fs::exists(audit_full_chain_export_tmp.dir /
                   "audit_full_chain.json"));
  CHECK(fs::exists(batch_index_chain_full_export_tmp.dir /
                   "batch_index_chain_full.json"));
  CHECK(fs::exists(audit_chain_full_export_tmp.dir /
                   "audit_chain_full.json"));
  CHECK(fs::exists(batch_index_export_chain_full_export_tmp.dir /
                   "batch_index_export_chain_full.json"));
  CHECK(fs::exists(audit_export_chain_full_export_tmp.dir /
                   "audit_export_chain_full.json"));
  CHECK(fs::exists(batch_index_chain_export_full_export_tmp.dir /
                   "batch_index_chain_export_full.json"));
  CHECK(fs::exists(batch_index_audit_export_full_export_tmp.dir /
                   "batch_index_audit_export_full.json"));
  {
    std::ifstream in(batch_index_audit_export_full_export_tmp.dir /
                     "batch_index_audit_export_full.json",
                     std::ios::binary);
    const std::string on_disk(
        (std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>());
    CHECK(on_disk == r.chain_json);
  }
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  std::printf("%s", r.chain_json.c_str());
  CHECK(any_contains(
      r.lines,
      "M10_SVG_BATCH_MULTI3_FORTYTWO_STAGE_BATCH_INDEX_AUDIT_EXPORT_FULL_"
      "EXPORT documents=5"));
  CHECK(any_contains(r.lines, "stages=44"));
  CHECK(any_contains(r.lines, "base_stages=42"));
  CHECK(any_contains(r.lines,
                     "batch_index_full_chain_export_"
                     "readback,batch_index_full_chain_"
                     "export_cross_check,audit_full_chain_"
                     "export_readback,audit_full_chain_"
                     "export_cross_check,batch_index_chain_"
                     "full_export_readback,batch_index_"
                     "chain_full_export_cross_check,audit_"
                     "chain_full_export_readback,audit_"
                     "chain_full_export_cross_check,"
                     "batch_index_export_chain_full_"
                     "readback,batch_index_export_chain_"
                     "full_cross_check,"
                     "audit_export_chain_full_readback,"
                     "audit_export_chain_full_cross_check,"
                     "batch_index_chain_export_full_"
                     "readback,batch_index_chain_export_"
                     "full_cross_check,audit_chain_"
                     "export_full_readback,audit_chain_"
                     "export_full_cross_check"));
  CHECK(any_contains(r.lines, "chain_export_readback=true"));
  CHECK(any_contains(r.lines,
                     "prev_chain_bytes_equal_advance51=true"));
  CHECK(any_contains(r.lines, "audit_export_readback=true"));
  CHECK(any_contains(r.lines, "index_export_readback=true"));
  CHECK(any_contains(r.lines, "entries_checked=5"));
  CHECK(any_contains(r.lines, "hash_checked=5"));
  CHECK(any_contains(r.lines, "peak_checked=5"));
  CHECK(any_contains(r.lines,
                     "localized_ids=drift_plus300,"
                     "drift_zero,drift_minus75"));
  CHECK(any_contains(r.lines, "mismatched=3 unaffected=2"));
  CHECK(any_contains(r.lines,
                     "artifacts_trusted_structs=false"));
  CHECK(any_contains(r.lines, "real_vsync=NOT_VERIFIED"));
  CHECK(any_contains(r.lines, "real_audio=NOT_VERIFIED"));
  CHECK(any_contains(r.lines, "real_gpu=NOT_VERIFIED"));
  CHECK(any_contains(
      r.lines,
      "M10_SVG_BATCH_MULTI3_FORTYTWO_STAGE_BATCH_INDEX_AUDIT_EXPORT_FULL_"
      "EXPORT_STAGE stage=audit_chain_"
      "export_full_cross_check "
      "ok=true"));
  const AvOffsetSvgBatchVerification chain_after =
      verify_av_offset_svg_batch(chain_tmp.dir);
  CHECK(chain_after.ok() && chain_after.hash == r.verify_hash);
  const AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport
      again =
          cross_check_av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export(
              r.base, r.chain_json, r.prev_chain_json,
              r.audit_json, r.index_json,
              r.base.base.base.base.base.base.base.base.base.base.base.base.base.base.batch.entries);
  CHECK(again.ok() && again.hash == r.hash &&
        again.lines == r.lines && again.stages == r.stages &&
        again.chain_json == r.chain_json &&
        again.prev_chain_json == r.prev_chain_json &&
        again.audit_json == r.audit_json &&
        again.index_json == r.index_json);
}

void test_m10_fortytwo_stage_batch_index_audit_export_full_export_refusals() {
  TempDir chain_tmp("wf_adv52_multi3_audit_forge_chain");
  TempDir batch_tmp("wf_adv52_multi3_audit_forge_batch");
  TempDir audit_tmp("wf_adv52_multi3_audit_forge_audit");
  TempDir index_tmp("wf_adv52_multi3_audit_forge_index");
  TempDir export_tmp("wf_adv52_multi3_audit_forge_export");
  TempDir index_export_tmp("wf_adv52_multi3_forge_index_export");
  TempDir chain_export_tmp("wf_adv52_multi3_forge_chain_export");
  TempDir full_chain_export_tmp(
      "wf_adv52_multi3_forge_full_chain_export");
  TempDir audit_full_chain_export_tmp(
      "wf_adv52_multi3_forge_audit_full_chain_export");
  TempDir batch_index_chain_full_export_tmp(
      "wf_adv52_multi3_forge_batch_index_chain_full_export");
  TempDir audit_chain_full_export_tmp(
      "wf_adv52_multi3_forge_audit_chain_full_export");
  TempDir batch_index_export_chain_full_export_tmp(
      "wf_adv52_multi3_batch_index_export_chain_full");
  TempDir audit_export_chain_full_export_tmp(
      "wf_adv52_multi3_audit_export_chain_full");
  TempDir batch_index_chain_export_full_export_tmp(
      "wf_adv52_multi3_batch_index_chain_export_full");
  TempDir audit_chain_export_full_export_tmp(
      "wf_adv52_multi3_forge_audit_chain_export_full");
  TempDir batch_index_audit_export_full_export_tmp(
      "wf_adv52_multi3_batch_index_audit_export_full");
  const AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport
      good =
          run_av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export(
              chain_items(), chain_tmp.dir, batch_tmp.dir,
              audit_tmp.dir, index_tmp.dir, export_tmp.dir,
              index_export_tmp.dir, chain_export_tmp.dir,
              full_chain_export_tmp.dir,
          audit_full_chain_export_tmp.dir,
          batch_index_chain_full_export_tmp.dir,
          audit_chain_full_export_tmp.dir,
          batch_index_export_chain_full_export_tmp.dir,
          audit_export_chain_full_export_tmp.dir,
          batch_index_chain_export_full_export_tmp.dir,
          audit_chain_export_full_export_tmp.dir,
          batch_index_audit_export_full_export_tmp.dir, multi3_cfg());
  CHECK(good.ok());
  if (!good.ok()) return;
  auto refused = [&good, &chain_tmp](
                     const std::string& chain_json,
                     const std::string& prev_chain_json,
                     const std::string& audit_json,
                     const std::string& index_json,
                     const std::vector<AvOffsetSvgBatchEntry>&
                         entries,
                     const char* needle) {
    const AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport
        r = cross_check_av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export(
            good.base, chain_json, prev_chain_json,
            audit_json, index_json, entries);
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(r.stages.empty());
    CHECK(r.chain_json.empty());
    CHECK(r.prev_chain_json.empty());
    CHECK(r.audit_json.empty());
    CHECK(r.index_json.empty());
    CHECK(r.hash == 0);
    CHECK(r.chain_hash == 0);
    CHECK(r.document_count == 0);
    if (!contains(r.error, needle))
      std::printf("m10 refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(
        r.error,
        "M10_SVG_BATCH_MULTI3_FORTYTWO_STAGE_BATCH_INDEX_AUDIT_EXPORT_FULL_"
        "EXPORT_"));
    const AvOffsetSvgBatchVerification after =
        verify_av_offset_svg_batch(chain_tmp.dir);
    CHECK(after.ok() && after.hash == good.verify_hash);
  };
  const std::vector<AvOffsetSvgBatchEntry> entries =
      good.base.base.base.base.base.base.base.base.base.base.base.base.base.base.batch.entries;
  {
    std::string json = good.chain_json;  // forged count
    CHECK(replace_once(json, "\"document_count\": 5",
                       "\"document_count\": 4"));
    refused(json, good.prev_chain_json,
            good.audit_json, good.index_json, entries,
            "CHAIN_BYTES_DISAGREE");
  }
  {
    std::string json = good.chain_json;  // forged schema
    CHECK(replace_once(json, "audit_export_full_v1",
                       "audit_export_full_v9"));
    refused(json, good.prev_chain_json,
            good.audit_json, good.index_json, entries,
            "CHAIN_BYTES_DISAGREE");
  }
  {
    std::string json = good.chain_json;  // forged stages
    CHECK(replace_once(json, "\"stage_count\": 44",
                       "\"stage_count\": 40"));
    refused(json, good.prev_chain_json,
            good.audit_json, good.index_json, entries,
            "CHAIN_BYTES_DISAGREE");
  }
  {
    std::string json = good.prev_chain_json;  // forged prev
    CHECK(replace_once(json, "\"stage_count\": 42",
                       "\"stage_count\": 38"));
    refused(good.chain_json, json, good.audit_json,
            good.index_json, entries,
            "PREV_CHAIN_BYTES_DISAGREE");
  }
  refused(good.chain_json, "", good.audit_json,
          good.index_json, entries, "ARTIFACT_EMPTY");
  {
    std::string json = good.audit_json;  // forged count
    CHECK(replace_once(json, "\"document_count\":5",
                       "\"document_count\":4"));
    refused(good.chain_json, good.prev_chain_json, json,
            good.index_json, entries,
            "AUDIT_BYTES_DISAGREE");
  }
  {
    std::string json = good.index_json;  // forged entry id
    CHECK(replace_once(json, "\"id\":\"drift_zero\"",
                       "\"id\":\"drift_zer0\""));
    refused(good.chain_json, good.prev_chain_json,
            good.audit_json, json, entries,
            "INDEX_BYTES_DISAGREE");
  }
  refused("", good.prev_chain_json, good.audit_json,
          good.index_json, entries,
          "ARTIFACT_EMPTY");
  refused(good.chain_json, good.prev_chain_json, "",
          good.index_json, entries,
          "ARTIFACT_EMPTY");
  refused(good.chain_json, good.prev_chain_json,
          good.audit_json, "", entries,
          "ARTIFACT_EMPTY");
  refused(good.chain_json, good.prev_chain_json,
          good.audit_json, good.index_json, {},
          "ARTIFACT_EMPTY");
  {
    std::vector<AvOffsetSvgBatchEntry> forged = entries;
    forged[2].bytes += 1;
    refused(good.chain_json, good.prev_chain_json,
            good.audit_json, good.index_json, forged, "ENTRY_DISAGREE");
  }
  {
    std::vector<AvOffsetSvgBatchEntry> forged = entries;
    std::swap(forged[0], forged[2]);
    refused(good.chain_json, good.prev_chain_json,
            good.audit_json, good.index_json, forged, "ENTRY_DISAGREE");
  }
  {
    std::vector<AvOffsetSvgBatchEntry> forged = entries;
    forged.pop_back();
    refused(good.chain_json, good.prev_chain_json,
            good.audit_json, good.index_json, forged, "ENTRIES_SHAPE");
  }
  {
    // Manifest export target exists: no clobber.
    TempDir chain2("wf_adv52_multi3_audit_exists_chain");
    TempDir batch2("wf_adv52_multi3_audit_exists_batch");
    TempDir audit2("wf_adv52_multi3_audit_exists_audit");
    TempDir index2("wf_adv52_multi3_audit_exists_index");
    TempDir export2("wf_adv52_multi3_audit_exists_export");
    TempDir index_export2("wf_adv52_multi3_exists_index_export");
    TempDir chain_export2("wf_adv52_multi3_exists_chain_export");
    TempDir full_chain_export2(
        "wf_adv52_multi3_exists_full_chain_export");
    TempDir audit_full_chain_export2(
      "wf_adv52_multi3_exists_audit_full_chain_export");
  TempDir batch_index_chain_full_export2(
      "wf_adv52_multi3_exists_batch_index_chain_full_export");
    TempDir audit_chain_full_export2(
        "wf_adv52_multi3_exists_audit_chain_full_export");
    TempDir batch_index_export_chain_full_export_tmp2(
        "wf_adv52_multi3_batch_index_export_chain_full2");
    TempDir audit_export_chain_full_export_tmp2(
        "wf_adv52_multi3_audit_export_chain_full2");
    TempDir batch_index_chain_export_full_export_tmp2(
        "wf_adv52_multi3_batch_index_chain_export_full2");
    TempDir audit_chain_export_full_export_tmp2(
      "wf_adv52_multi3_audit_chain_export_full2");
  TempDir batch_index_audit_export_full_export_tmp2(
        "wf_adv52_multi3_batch_index_audit_export_full2");
    std::error_code ec;
    fs::create_directories(batch_index_audit_export_full_export_tmp2.dir, ec);
    {
      std::ofstream pre(batch_index_audit_export_full_export_tmp2.dir /
                        "batch_index_audit_export_full.json", std::ios::binary);  // binary: no CRLF translation (Windows)
      pre << "{}\n";
    }
    const AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport
        r = run_av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export(
            chain_items(), chain2.dir, batch2.dir, audit2.dir,
            index2.dir, export2.dir, index_export2.dir,
            chain_export2.dir, full_chain_export2.dir,
            audit_full_chain_export2.dir,
          batch_index_chain_full_export2.dir,
            audit_chain_full_export2.dir,
            batch_index_export_chain_full_export_tmp2.dir,
            audit_export_chain_full_export_tmp2.dir,
          batch_index_chain_export_full_export_tmp2.dir,
            audit_chain_export_full_export_tmp2.dir,
            batch_index_audit_export_full_export_tmp2.dir, multi3_cfg());
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(r.stages.empty());
    CHECK(r.chain_json.empty());
    CHECK(contains(r.error, "CHAIN_EXPORT_TARGET_EXISTS"));
    std::ifstream in(batch_index_audit_export_full_export_tmp2.dir /
                         "batch_index_audit_export_full.json",
                     std::ios::binary);
    const std::string on_disk(
        (std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>());
    CHECK(on_disk == "{}\n");  // never clobbered
  }
  {
    // Bad tamper config: export dirs untouched.
    TempDir chain3("wf_adv52_multi3_audit_badcfg_chain");
    TempDir batch3("wf_adv52_multi3_audit_badcfg_batch");
    TempDir audit3("wf_adv52_multi3_audit_badcfg_audit");
    TempDir index3("wf_adv52_multi3_audit_badcfg_index");
    TempDir export3("wf_adv52_multi3_audit_badcfg_export");
    TempDir index_export3("wf_adv52_multi3_badcfg_index_export");
    TempDir chain_export3("wf_adv52_multi3_badcfg_chain_export");
    TempDir full_chain_export3(
        "wf_adv52_multi3_badcfg_full_chain_export");
    TempDir audit_full_chain_export3(
      "wf_adv52_multi3_badcfg_audit_full_chain_export");
  TempDir batch_index_chain_full_export3(
      "wf_adv52_multi3_badcfg_batch_index_chain_full_export");
    TempDir audit_chain_full_export3(
        "wf_adv52_multi3_badcfg_audit_chain_full_export");
    TempDir batch_index_export_chain_full_export_tmp3(
        "wf_adv52_multi3_batch_index_export_chain_full3");
    TempDir audit_export_chain_full_export_tmp3(
        "wf_adv52_multi3_audit_export_chain_full3");
    TempDir batch_index_chain_export_full_export_tmp3(
        "wf_adv52_multi3_batch_index_chain_export_full3");
    TempDir audit_chain_export_full_export_tmp3(
      "wf_adv52_multi3_audit_chain_export_full3");
  TempDir batch_index_audit_export_full_export_tmp3(
        "wf_adv52_multi3_batch_index_audit_export_full3");
    AvOffsetSvgBatchThreeTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", "drift_plus300"};
    const AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport
        r = run_av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export(
            chain_items(), chain3.dir, batch3.dir, audit3.dir,
            index3.dir, export3.dir, index_export3.dir,
            chain_export3.dir, full_chain_export3.dir,
            audit_full_chain_export3.dir,
          batch_index_chain_full_export3.dir,
            audit_chain_full_export3.dir,
            batch_index_export_chain_full_export_tmp3.dir,
            audit_export_chain_full_export_tmp3.dir,
            batch_index_chain_export_full_export_tmp3.dir,
            audit_chain_export_full_export_tmp3.dir,
            batch_index_audit_export_full_export_tmp3.dir, cfg);
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(r.stages.empty());
    CHECK(r.chain_json.empty());
    CHECK(contains(r.error, "BATCH_INDEX_AUDIT_EXPORT_REFUSED"));
    CHECK(!fs::exists(export3.dir / "audit.json"));
    CHECK(!fs::exists(index_export3.dir / "index.json"));
    CHECK(!fs::exists(chain_export3.dir / "chain.json"));
    CHECK(!fs::exists(full_chain_export3.dir /
                      "full_chain.json"));
    CHECK(!fs::exists(batch_index_chain_full_export3.dir /
                      "batch_index_chain_full.json"));
    CHECK(!fs::exists(audit_chain_full_export3.dir /
                      "audit_chain_full.json"));
    CHECK(!fs::exists(batch_index_export_chain_full_export_tmp3.dir /
                      "batch_index_export_chain_full.json"));
    CHECK(!fs::exists(audit_export_chain_full_export_tmp3.dir /
                      "audit_export_chain_full.json"));
    CHECK(!fs::exists(batch_index_chain_export_full_export_tmp3.dir /
                      "batch_index_chain_export_full.json"));
    CHECK(!fs::exists(batch_index_audit_export_full_export_tmp3.dir /
                      "batch_index_audit_export_full.json"));
  }
}

}  // namespace

int main() {
  test_m9_rotate6_fresh();
  test_m9_rotate6_fresh_refusals();
  test_m10_fortytwo_stage_batch_index_audit_export_full_export();
  test_m10_fortytwo_stage_batch_index_audit_export_full_export_refusals();
  std::printf(
      "advance52_m9m10 checks=%d failures=%d "
      "carrier=0/4 template=0/7 READY=NONE "
      "real_gpu=NOT_VERIFIED formal_assets=0\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
