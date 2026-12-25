// M8-M11 advance thirtieth-cut tests (2026-12-26):
// M9 rotating camera_motion spot-check observation
// at tight_2p5m (bound 3360000 > cap 3000000,
// guarantees_window_cap=false written out and dual-
// checked, derived/synthetic + not_fresh_per_frame_
// rerender frame disclosure, real_encode=false
// observation replay explicitly -- the real ffmpeg
// encode runs in the demo, never claimed here --
// legacy red 3031632 retained, measured misses are
// held=false verdicts, shape refusals named with no
// lines), M10 batch two-document tamper localization
// chain (export -> index -> verify_clean -> tamper
// x2 -> verify_refused -> audit-localize both ids/
// index positions, mismatched=2 unaffected=rest ->
// restore x2 -> verify_restored -> reverify hash ==
// clean; duplicate/unknown/single tamper ids refuse
// before any write), AICL marker + keyboard-nav
// sequence (initial/ArrowDown/ArrowUp/NextError/
// Enter/poll steps over healthy -> broken -> healed
// rows, marker+glyph sequences asserted per step,
// boundary refusals recorded with snapshot unchanged,
// transition mismatches refuse the whole sequence;
// AiPolicy offline, a3_online_authorized=false),
// M11 dual text + progress stream merge (workers=1/4
// reports with QUEUED/STARTED/PROGRESS/terminal
// events, canonical_hash equality, stream counts /
// terminal table equality, formal_assets_present=0
// footer last line, differing counts deterministic=
// false, formal/workers/stream named refusals with
// no text). Self-contained main (single TU, no
// Catch). CPU software layer only; real GPU /
// hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance30.cpp -pthread -o /tmp/t30
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance30.h"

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
std::vector<std::string> split_lines(const std::string& s) {
  std::vector<std::string> out;
  std::size_t pos = 0;
  while (pos < s.size()) {
    const std::size_t nl = s.find('\n', pos);
    if (nl == std::string::npos) {
      out.push_back(s.substr(pos));
      break;
    }
    out.push_back(s.substr(pos, nl - pos));
    pos = nl + 1;
  }
  return out;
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

// ---- M9 rotating camera encode ----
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
// Observation replay (real_encode=false): values in
// the shape of the demo's real camera_motion encode,
// never claimed as one here.
VbvRotateEncodeObservation camera_replay_obs() {
  VbvRotateEncodeObservation obs;
  obs.category = "camera_motion";
  obs.frame_source =
      "camera_motion_synthetic_derived_pan_crop_ppm_"
      "640x360_not_fresh_per_frame_rerender_not_camera_"
      "capture";
  obs.real_encode = false;
  obs.encoder = "observation_replay";
  obs.bitrate_bps = 2'500'000;   // tight_2p5m
  obs.maxrate_bps = 2'800'000;
  obs.bufsize_bits = 560'000;    // bound 3360000 > cap
  obs.window_cap_bps = 3'000'000;
  obs.measured_window_bps = 2'791'768;
  obs.measured_avg_bps = 1'837'060;
  obs.measured_psnr_db = 41.92;
  obs.psnr_floor_db = 30.0;
  obs.frames = 96;
  obs.width = 640;
  obs.height = 360;
  obs.fps = 24;
  obs.guarantees_window_cap = false;  // bound > cap
  return obs;
}

void test_m9_rotate_camera() {
  CHECK(vbv_rotate_category(1) == "camera_motion");
  CHECK(kVbvRotateCameraBoundBps == 3'360'000);
  CHECK(kVbvRotateCameraBoundBps > kVbvRotateWindowCapBps);
  const VbvRotateCameraEncode r =
      run_vbv_rotate_camera_encode(dry_inputs(),
                                   camera_replay_obs());
  CHECK(r.ok());
  if (!r.ok()) std::printf("m9 error: %s\n", r.error.c_str());
  CHECK(r.rotate.ok());
  CHECK(r.rotate.rotation_index == 1);
  CHECK(r.rotate.selected_category == "camera_motion");
  CHECK(r.rotate.dry.encode_runs == 0);
  CHECK(r.rotate.dry.render_runs == 0);
  // Replay is explicit: no real encode claimed here.
  CHECK(!r.real_encode);
  CHECK(r.rotate.encode_runs == 0);
  CHECK(r.profile_name == "tight_2p5m");
  CHECK(r.window_within_cap);
  CHECK(r.psnr_above_floor);
  CHECK(r.held);
  CHECK(!r.guarantees_window_cap);
  CHECK(!r.rotate.guarantees_window_cap);
  CHECK(r.vbv_bound_bps == 3'360'000);
  CHECK(r.window_cap_bps == 3'000'000);
  CHECK(r.legacy_failure_window_bps == 3'031'632);
  CHECK(!r.legacy_held);
  CHECK(r.legacy_retained);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines,
                     "M9_ROTATE_CAMERA_ENCODE rotation_"
                     "index=1 selected_category="
                     "camera_motion profile=tight_2p5m"));
  CHECK(any_contains(r.lines, "vbv_bound_bps=3360000"));
  CHECK(any_contains(r.lines, "bound_exceeds_cap=true"));
  CHECK(any_contains(r.lines,
                     "guarantees_window_cap=false"));
  CHECK(any_contains(r.lines,
                     "fresh_per_frame_rerender=false"));
  CHECK(any_contains(r.lines,
                     "not_fresh_per_frame_rerender"));
  CHECK(any_contains(r.lines, "real_encode=false"));
  CHECK(any_contains(r.lines, "held=true"));
  CHECK(any_contains(r.lines,
                     "legacy_failure_window_bps=3031632"));
  CHECK(any_contains(r.lines,
                     "hardware_encode=NOT_VERIFIED"));
  CHECK(any_contains(
      r.lines,
      "ROTATE_GUARANTEES category=camera_motion "
      "guarantees_window_cap=false"));
  // Deterministic.
  const VbvRotateCameraEncode again =
      run_vbv_rotate_camera_encode(dry_inputs(),
                                   camera_replay_obs());
  CHECK((again.ok() && again.hash == r.hash &&
        again.lines == r.lines));

  // Measured misses are verdicts, not refusals: the
  // bound does not guarantee the cap, and an over-cap
  // window is held=false with guarantees still false.
  VbvRotateEncodeObservation over = camera_replay_obs();
  over.measured_window_bps = 3'100'000;
  const VbvRotateCameraEncode over_r =
      run_vbv_rotate_camera_encode(dry_inputs(), over);
  CHECK(over_r.ok());
  CHECK(!over_r.window_within_cap);
  CHECK(over_r.psnr_above_floor);
  CHECK(!over_r.held);
  CHECK(!over_r.guarantees_window_cap);
  CHECK(any_contains(over_r.lines, "held=false"));
  VbvRotateEncodeObservation blurry = camera_replay_obs();
  blurry.measured_psnr_db = 28.5;
  const VbvRotateCameraEncode blurry_r =
      run_vbv_rotate_camera_encode(dry_inputs(), blurry);
  CHECK((blurry_r.ok() && !blurry_r.psnr_above_floor &&
        !blurry_r.held && blurry_r.window_within_cap));
}

void test_m9_rotate_camera_refusals() {
  auto refused = [](const VbvRotateEncodeObservation& obs,
                    const char* needle) {
    const VbvRotateCameraEncode r =
        run_vbv_rotate_camera_encode(dry_inputs(), obs);
    CHECK(!r.ok());
    CHECK(r.lines.empty());  // no half verdict
    CHECK(r.hash == 0);
    CHECK(!r.held);
    CHECK(!r.guarantees_window_cap);
    CHECK(contains(r.error, needle));
    CHECK(r.legacy_failure_window_bps == 3'031'632);
    CHECK(!r.legacy_held);
    CHECK(r.legacy_retained);
  };
  {
    auto obs = camera_replay_obs();
    obs.category = "synthetic_static";
    refused(obs, "CATEGORY_MISMATCH:rotation_index=1:"
                 "selected=camera_motion");
  }
  {
    auto obs = camera_replay_obs();
    obs.bitrate_bps = 2'000'000;  // default_2m shape
    obs.maxrate_bps = 2'400'000;
    obs.bufsize_bits = 600'000;
    refused(obs, "PROFILE_MISMATCH:profile=tight_2p5m");
  }
  {
    // Upgrading guarantees refuses by name: bound
    // 3360000 > cap 3000000, written out.
    auto obs = camera_replay_obs();
    obs.guarantees_window_cap = true;
    refused(obs, "GUARANTEES_MUST_BE_FALSE");
    const VbvRotateCameraEncode r =
        run_vbv_rotate_camera_encode(dry_inputs(), obs);
    CHECK(contains(r.error, "vbv_bound_bps=3360000"));
    CHECK(contains(r.error, "window_cap_bps=3000000"));
  }
  {
    auto obs = camera_replay_obs();
    obs.frame_source = "camera_motion_derived_ppm_640x360";
    refused(obs, "FRAME_SOURCE_UNDISCLOSED");
  }
  {
    // A fresh-rerender claim on the derived path.
    auto obs = camera_replay_obs();
    obs.frame_source =
        "camera_motion_derived_fresh_per_frame_rerender";
    refused(obs, "FRAME_SOURCE_FRESH_CLAIM");
  }
  {
    // No derived/synthetic disclosure at all: the
    // advance29 layer refuses, wrapped by name.
    auto obs = camera_replay_obs();
    obs.frame_source =
        "camera_pan_crop_ppm_not_fresh_per_frame_rerender";
    refused(obs, "ROTATE_REFUSED");
    const VbvRotateCameraEncode r =
        run_vbv_rotate_camera_encode(dry_inputs(), obs);
    CHECK(contains(r.error, "FRAME_SOURCE_UNDISCLOSED"));
  }
  {
    // Replay posing as a real encode refuses.
    auto obs = camera_replay_obs();
    obs.real_encode = true;  // encoder stays replay
    refused(obs, "ENCODER_UNEXPECTED:real_encode=true");
  }
  {
    // Real-encode name on a replay refuses too.
    auto obs = camera_replay_obs();
    obs.encoder = "ffmpeg_libx264_strict_vbv";
    refused(obs, "ENCODER_UNEXPECTED:real_encode=false");
  }
  {
    // Dry batch refusal wraps by name.
    auto wet = dry_input("wet");
    wet.dry_run = false;
    const VbvRotateCameraEncode r =
        run_vbv_rotate_camera_encode(
            {dry_input("dry-a"), wet}, camera_replay_obs());
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(contains(r.error, "ROTATE_REFUSED"));
    CHECK(contains(r.error, "DRY_BATCH_REFUSED"));
  }
}

// ---- M10 two-document tamper chain ----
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

void test_m10_two_tamper_chain() {
  TempDir tmp("wf_adv30_two_tamper_chain");
  AvOffsetSvgBatchTwoTamperConfig cfg;
  // cfg order reversed vs index order on purpose:
  // localization must come back in index order.
  cfg.tamper_ids = {"drift_zero", "drift_plus300"};
  const AvOffsetSvgBatchTwoTamperChain chain =
      run_av_offset_svg_batch_two_tamper_localization_chain(
          chain_items(), tmp.dir, cfg);
  CHECK(chain.ok());
  if (!chain.ok())
    std::printf("chain error: %s\n", chain.error.c_str());
  CHECK(chain.document_count == 5);
  CHECK(chain.localized_ids ==
        (std::vector<std::string>{"drift_plus300",
                                  "drift_zero"}));
  CHECK(chain.localized_index_positions ==
        (std::vector<std::int64_t>{0, 2}));
  CHECK(chain.mismatched_ids == chain.localized_ids);
  CHECK(chain.mismatched == 2);
  CHECK(chain.unaffected == 3);
  CHECK(chain.tamper_offsets.size() == 2);
  CHECK((chain.tamper_offsets[0] > 0 &&
        chain.tamper_offsets[1] > 0));
  CHECK(chain.stages ==
        (std::vector<std::string>{
            "export", "index", "verify_clean",
            "document_tamper_x2", "verify_refused",
            "tamper_localized_x2", "document_restore_x2",
            "verify_restored", "reverify"}));
  CHECK(chain.audit.size() == 5);
  const bool want_match[5] = {false, true, false, true,
                              true};
  for (std::size_t i = 0; i < chain.audit.size(); ++i) {
    CHECK(chain.audit[i].matches == want_match[i]);
    CHECK(chain.audit[i].index_position ==
          static_cast<std::int64_t>(i));
    CHECK(chain.audit[i].actual_bytes ==
          chain.audit[i].expected_bytes);
    if (!want_match[i])
      CHECK(chain.audit[i].actual_hash !=
            chain.audit[i].expected_hash);
  }
  CHECK(contains(chain.tamper_error,
                 "HASH_MISMATCH:drift_plus300"));
  CHECK(chain.restored.ok());
  CHECK(chain.reverified.ok());
  CHECK(chain.restored.hash == chain.clean.hash);
  CHECK(chain.reverified.hash == chain.clean.hash);
  CHECK(chain.reverified.documents.size() == 5);
  for (const std::string& line : chain.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(chain.lines,
                     "TWO_TAMPER_CHAIN documents=5 "
                     "stages=9"));
  CHECK(any_contains(chain.lines,
                     "localized_ids=drift_plus300,"
                     "drift_zero"));
  CHECK(any_contains(chain.lines,
                     "localized_index_positions=0,2"));
  CHECK(any_contains(chain.lines,
                     "mismatched=2 unaffected=3"));
  CHECK(any_contains(
      chain.lines,
      "audit_json_single_id_layer_reused=false"));
  CHECK(any_contains(chain.lines,
                     "peak_bucket_index_rederived=false"));
  CHECK(any_contains(chain.lines, "real_gpu=NOT_VERIFIED"));
  // Restored directory verifies clean afterwards too,
  // and a second chain in another directory hashes
  // identically (no path in lines/hash).
  const AvOffsetSvgBatchVerification after =
      verify_av_offset_svg_batch(tmp.dir);
  CHECK((after.ok() && after.hash == chain.reverified.hash));
  TempDir tmp2("wf_adv30_two_tamper_chain_b");
  const AvOffsetSvgBatchTwoTamperChain again =
      run_av_offset_svg_batch_two_tamper_localization_chain(
          chain_items(), tmp2.dir, cfg);
  CHECK((again.ok() && again.hash == chain.hash &&
        again.lines == chain.lines));
}

void test_m10_two_tamper_refusals() {
  auto refused = [](const AvOffsetSvgBatchTwoTamperChain& c,
                    const char* needle) {
    CHECK(!c.ok());
    CHECK(c.lines.empty());   // no half result
    CHECK(c.stages.empty());
    CHECK(c.localized_ids.empty());
    CHECK(c.mismatched == 0);
    CHECK(c.hash == 0);
    CHECK(contains(c.error, needle));
  };
  {
    TempDir tmp("wf_adv30_two_tamper_one");
    AvOffsetSvgBatchTwoTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero"};
    refused(
        run_av_offset_svg_batch_two_tamper_localization_chain(
            chain_items(), tmp.dir, cfg),
        "TAMPER_COUNT_INVALID:tamper_ids=1");
    CHECK(!fs::exists(tmp.dir / "index.json"));
  }
  {
    TempDir tmp("wf_adv30_two_tamper_three");
    AvOffsetSvgBatchTwoTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", "drift_plus300",
                      "drift_plus150"};
    refused(
        run_av_offset_svg_batch_two_tamper_localization_chain(
            chain_items(), tmp.dir, cfg),
        "TAMPER_COUNT_INVALID:tamper_ids=3");
  }
  {
    TempDir tmp("wf_adv30_two_tamper_dup");
    AvOffsetSvgBatchTwoTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", "drift_zero"};
    refused(
        run_av_offset_svg_batch_two_tamper_localization_chain(
            chain_items(), tmp.dir, cfg),
        "TAMPER_ID_DUPLICATE:tamper_id=drift_zero");
    CHECK(!fs::exists(tmp.dir / "index.json"));
  }
  {
    TempDir tmp("wf_adv30_two_tamper_unknown");
    AvOffsetSvgBatchTwoTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", "no_such_doc"};
    refused(
        run_av_offset_svg_batch_two_tamper_localization_chain(
            chain_items(), tmp.dir, cfg),
        "TAMPER_ID_UNKNOWN:no_such_doc");
    // Pre-write refusal: directory untouched.
    CHECK(!fs::exists(tmp.dir / "index.json"));
    CHECK(!fs::exists(tmp.dir / "drift_zero.svg"));
  }
  {
    TempDir tmp("wf_adv30_two_tamper_empty");
    AvOffsetSvgBatchTwoTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", ""};
    refused(
        run_av_offset_svg_batch_two_tamper_localization_chain(
            chain_items(), tmp.dir, cfg),
        "TAMPER_ID_EMPTY");
  }
  {
    TempDir tmp("wf_adv30_two_tamper_few");
    AvOffsetSvgBatchTwoTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", "drift_plus300"};
    refused(
        run_av_offset_svg_batch_two_tamper_localization_chain(
            {make_item("drift_plus300", 300.0,
                       "peak-plus300"),
             make_item("drift_zero", 0.0, "peak-zero")},
            tmp.dir, cfg),
        "TOO_FEW_DOCUMENTS:documents=2");
  }
  {
    TempDir tmp("wf_adv30_two_tamper_index_name");
    AvOffsetSvgBatchTwoTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", "drift_plus300"};
    cfg.verify_cfg.index_file_name = "other.json";
    refused(
        run_av_offset_svg_batch_two_tamper_localization_chain(
            chain_items(), tmp.dir, cfg),
        "INDEX_NAME_MISMATCH");
    CHECK(!fs::exists(tmp.dir / "index.json"));
  }
}

// ---- AICL marker + keyboard nav sequence ----
AiclPanelRow panel_row(const char* id, const char* status,
                       bool error) {
  AiclPanelRow row;
  row.id = id;
  row.kind = std::string(id).rfind("pkg:", 0) == 0
                 ? AiclPanelRowKind::Package
                 : AiclPanelRowKind::Script;
  row.title = id;
  row.status = status;
  row.status_class = error ? AiclPanelStatusClass::Warn
                           : AiclPanelStatusClass::Ok;
  row.detail = error ? "failed=1" : "loaded=1/1";
  if (error) row.error = "hud.aicl:2:5 E_PARSE broken";
  return row;
}
std::vector<AiclPanelRow> healthy_rows() {
  return {panel_row("pkg:game", "ALL_LOADED", false),
          panel_row("script:hud", "AICL_HOT_RELOAD_OK",
                    false),
          panel_row("script:menu", "AICL_HOT_RELOAD_OK",
                    false)};
}
std::vector<AiclPanelRow> broken_rows() {
  return {panel_row("pkg:game", "PARTIAL", true),
          panel_row("script:hud",
                    "AICL_HOT_RELOAD_ROLLED_BACK", true),
          panel_row("script:menu", "AICL_HOT_RELOAD_OK",
                    false)};
}

AiclMarkerKeyboardNavStepInput nav_step(
    const char* label, const char* key,
    const std::vector<AiclPanelRow>& rows,
    const char* focused_before, const char* focused_after,
    const std::vector<std::string>& expanded,
    const char* marker_sequence, const char* glyph_sequence,
    const char* refusal_error = "") {
  AiclMarkerKeyboardNavStepInput in;
  in.label = label;
  in.key = key;
  in.rows = rows;
  in.selected_id = "script:hud";  // selection never moves
  in.focused_before = focused_before;
  in.focused_after = focused_after;
  in.expanded_ids = expanded;
  in.expected_expanded_ids = expanded;
  // Panel order for the expected expanded set.
  in.expected_expanded_ids.clear();
  for (const AiclPanelRow& r : rows)
    for (const std::string& id : expanded)
      if (r.id == id) in.expected_expanded_ids.push_back(id);
  in.expected_focused_id = focused_after;
  in.expected_marker_sequence = marker_sequence;
  in.expected_glyph_sequence = glyph_sequence;
  in.refusal_error = refusal_error;
  return in;
}

std::vector<AiclMarkerKeyboardNavStepInput> nav_steps() {
  AiclPanelPollDiffer differ;
  differ.poll(healthy_rows());
  const AiclPanelPollDiff broken_diff =
      differ.poll(broken_rows());
  const AiclPanelPollDiff healed_diff =
      differ.poll(healthy_rows());
  auto expansion_diff =
      [](const AiclPanelPollDiff& base,
         const std::vector<std::string>& prev,
         const std::vector<std::string>& next,
         const std::vector<std::string>& events) {
        AiclPanelExpansionDiffInput in;
        in.base = base;
        in.prev_expanded_ids = prev;
        in.next_expanded_ids = next;
        in.events = events;
        return diff_aicl_panel_expansion(in);
      };
  const std::vector<AiclPanelRow> healthy = healthy_rows();
  const std::vector<AiclPanelRow> broken = broken_rows();
  std::vector<AiclMarkerKeyboardNavStepInput> steps;
  steps.push_back(nav_step("initial-healthy", "initial",
                           healthy, "", "script:hud", {},
                           "[>][>][>]", "[>]-[>]>" "[>]-"));
  steps.push_back(nav_step("arrow-down-menu", "ArrowDown",
                           healthy, "script:hud",
                           "script:menu", {}, "[>][>][>]",
                           "[>]-[>]-[>]>"));
  steps.push_back(nav_step(
      "arrow-down-at-end", "ArrowDown", healthy,
      "script:menu", "script:menu", {}, "[>][>][>]",
      "[>]-[>]-[>]>",
      "AICL_KEY_NAV_AT_END:script:menu"));
  steps.push_back(nav_step(
      "next-error-healthy", "NextError", healthy,
      "script:menu", "script:menu", {}, "[>][>][>]",
      "[>]-[>]-[>]>",
      "AICL_KEY_NAV_NO_NEXT_ERROR:after=script:menu:"
      "errors=0"));
  steps.push_back(nav_step("arrow-up-hud", "ArrowUp", healthy,
                           "script:menu", "script:hud", {},
                           "[>][>][>]", "[>]-[>]>" "[>]-"));
  steps.push_back(nav_step("poll-broken", "poll", broken,
                           "script:hud", "script:hud", {},
                           "[>][>][>]", "[>]-[>]>" "[>]-"));
  steps.back().diff = expansion_diff(
      broken_diff, {}, {},
      {"ENTER_TOGGLE_POLL_APPLIED:rows=3:expanded=0"});
  steps.push_back(nav_step("enter-expand-hud", "Enter",
                           broken, "script:hud", "script:hud",
                           {"script:hud"}, "[>][v][>]",
                           "[>]-[v]>[>]-"));
  steps.back().diff = expansion_diff(
      broken_diff, {}, {"script:hud"},
      {"ENTER_EXPAND:script:hud:expanded=1"});
  steps.push_back(nav_step(
      "next-error-none-after-hud", "NextError", broken,
      "script:hud", "script:hud", {"script:hud"},
      "[>][v][>]", "[>]-[v]>[>]-",
      "AICL_KEY_NAV_NO_NEXT_ERROR:after=script:hud:"
      "errors=2"));
  steps.push_back(nav_step("arrow-up-game", "ArrowUp", broken,
                           "script:hud", "pkg:game",
                           {"script:hud"}, "[>][v][>]",
                           "[>]>" "[v]-[>]-"));
  steps.push_back(nav_step("enter-expand-game", "Enter",
                           broken, "pkg:game", "pkg:game",
                           {"pkg:game", "script:hud"},
                           "[v][v][>]", "[v]>[v]-[>]-"));
  steps.back().diff = expansion_diff(
      broken_diff, {"script:hud"}, {"pkg:game", "script:hud"},
      {"ENTER_EXPAND:pkg:game:expanded=2"});
  steps.push_back(nav_step(
      "arrow-up-at-start", "ArrowUp", broken, "pkg:game",
      "pkg:game", {"pkg:game", "script:hud"}, "[v][v][>]",
      "[v]>[v]-[>]-", "AICL_KEY_NAV_AT_START:pkg:game"));
  steps.push_back(nav_step("poll-healed-pruned", "poll",
                           healthy, "pkg:game", "pkg:game",
                           {}, "[>][>][>]",
                           "[>]>" "[>]-[>]-"));
  steps.back().diff = expansion_diff(
      healed_diff, {"pkg:game", "script:hud"}, {},
      {"ENTER_TOGGLE_PRUNED:pkg:game:reason=row_healed:"
       "via=poll",
       "ENTER_TOGGLE_PRUNED:script:hud:reason=row_healed:"
       "via=poll"});
  steps.push_back(nav_step(
      "enter-healthy-game", "Enter", healthy, "pkg:game",
      "pkg:game", {}, "[>][>][>]", "[>]>" "[>]-[>]-",
      "AICL_PANEL_ENTER_TOGGLE_EXPAND_HEALTHY_ROW:pkg:game:"
      "status=ALL_LOADED:class=ok"));
  return steps;
}

void test_aicl_marker_keyboard_nav() {
  const std::vector<AiclMarkerKeyboardNavStepInput> steps =
      nav_steps();
  CHECK(steps.size() == 13);
  const AiclMarkerKeyboardNavSequence seq =
      build_aicl_marker_keyboard_nav_sequence(steps);
  CHECK(seq.ok());
  if (!seq.ok())
    std::printf("aicl nav error: %s\n", seq.error.c_str());
  CHECK(seq.step_count == 13);
  CHECK(seq.key_steps == 5);
  CHECK(seq.refusal_steps == 5);
  CHECK(seq.focus_moves == 3);
  CHECK(seq.enter_toggles == 2);
  CHECK(!seq.ai_policy_widened);
  CHECK(!seq.a3_online_authorized);
  CHECK(seq.glyph_sequences.size() == 13);
  CHECK(seq.glyph_sequences[0] == "[>]-[>]>" "[>]-");
  CHECK(seq.glyph_sequences[6] == "[>]-[v]>[>]-");
  CHECK(seq.glyph_sequences[9] == "[v]>[v]-[>]-");
  const char* want_focus[13] = {
      "script:hud", "script:menu", "script:menu",
      "script:menu", "script:hud", "script:hud",
      "script:hud", "script:hud", "pkg:game",
      "pkg:game",   "pkg:game",   "pkg:game",
      "pkg:game"};
  const bool want_refused[13] = {
      false, false, true,  true,  false, false, false,
      true,  false, false, true,  false, true};
  for (std::size_t i = 0; i < seq.steps.size(); ++i) {
    const AiclMarkerKeyboardNavStep& step = seq.steps[i];
    CHECK(step.focused_after == want_focus[i]);
    CHECK(step.refused == want_refused[i]);
    CHECK(step.marker_text.ok());
    CHECK(!step.marker_text.ai_policy_widened);
    CHECK(!step.marker_text.a3_online_authorized);
    CHECK(contains(step.marker_text.text,
                   "a3_online_authorized=false"));
    std::printf("=== step %s key=%s glyph_sequence=%s "
                "refused=%s ===\n",
                step.label.c_str(), step.key.c_str(),
                step.glyph_sequence.c_str(),
                step.refused ? "true" : "false");
    std::printf("%s", step.marker_text.text.c_str());
  }
  CHECK(seq.steps[6].expanded_ids ==
        (std::vector<std::string>{"script:hud"}));
  CHECK(seq.steps[9].expanded_ids ==
        (std::vector<std::string>{"pkg:game", "script:hud"}));
  CHECK(seq.steps[11].expanded_ids.empty());
  CHECK(contains(seq.steps[6].marker_text.text,
                 "diff [v] id=script:hud fields=expanded "
                 "cause=ENTER_EXPAND"));
  CHECK(contains(seq.steps[11].marker_text.text,
                 "cause=ENTER_TOGGLE_PRUNED"));
  for (const std::string& line : seq.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(seq.lines,
                     "NAV_STEP step=enter-expand-hud"));
  CHECK(any_contains(seq.lines,
                     "glyph_sequence=[>]-[v]>[>]-"));
  CHECK(any_contains(seq.lines,
                     "refusal_error=\"AICL_KEY_NAV_AT_END:"
                     "script:menu\""));
  CHECK(any_contains(seq.lines,
                     "NAV_SEQUENCE steps=13 key_steps=5 "
                     "refusal_steps=5 focus_moves=3 "
                     "enter_toggles=2"));
  CHECK(any_contains(seq.lines,
                     "a3_online_authorized=false"));
  // Deterministic.
  const AiclMarkerKeyboardNavSequence again =
      build_aicl_marker_keyboard_nav_sequence(steps);
  CHECK((again.ok() && again.hash == seq.hash &&
        again.lines == seq.lines));
}

void test_aicl_marker_keyboard_nav_refusals() {
  auto refused =
      [](const std::vector<AiclMarkerKeyboardNavStepInput>&
             steps,
         const AiclMarkerKeyboardNavSequenceConfig& cfg,
         const char* needle) {
        const AiclMarkerKeyboardNavSequence seq =
            build_aicl_marker_keyboard_nav_sequence(steps,
                                                    cfg);
        CHECK(!seq.ok());
        CHECK(seq.steps.empty());  // no partial sequence
        CHECK(seq.glyph_sequences.empty());
        CHECK(seq.lines.empty());
        CHECK(seq.hash == 0);
        CHECK(contains(seq.error, needle));
        CHECK(!seq.ai_policy_widened);
        CHECK(!seq.a3_online_authorized);
      };
  const AiclMarkerKeyboardNavSequenceConfig cfg;
  refused({nav_steps()[0]}, cfg, "TOO_FEW_STEPS:steps=1");
  {
    auto steps = nav_steps();
    steps[1].label = steps[0].label;
    refused(steps, cfg, "LABEL_DUPLICATE");
  }
  {
    auto steps = nav_steps();
    steps[6].expected_glyph_sequence = "[>]-[v]-[>]-";
    refused(steps, cfg,
            "GLYPH_SEQUENCE_MISMATCH:step=enter-expand-hud");
  }
  {
    auto steps = nav_steps();
    steps[1].expected_focused_id = "pkg:game";
    refused(steps, cfg, "FOCUS_MISMATCH:step=arrow-down-menu");
  }
  {
    // Arrow jumping two rows refuses.
    auto steps = nav_steps();
    steps[1].focused_after = "pkg:game";
    steps[1].expected_focused_id = "pkg:game";
    refused(steps, cfg, "ARROW_MOVE_MISMATCH");
  }
  {
    // Boundary refusal with a changed snapshot refuses.
    auto steps = nav_steps();
    steps[2].expanded_ids = {"script:menu"};
    steps[2].expected_expanded_ids = {"script:menu"};
    refused(steps, cfg, "REFUSAL_SNAPSHOT_CHANGED");
  }
  {
    // NextError applied where no error row follows.
    auto steps = nav_steps();
    steps[7].refusal_error.clear();
    steps[7].focused_after = "script:menu";
    steps[7].expected_focused_id = "script:menu";
    steps[7].expected_glyph_sequence = "[>]-[v]-[>]>";
    refused(steps, cfg, "NEXT_ERROR_TARGET_MISMATCH");
  }
  {
    // Enter expanding a row other than the focused one.
    auto steps = nav_steps();
    steps[6].expanded_ids = {"pkg:game"};
    steps[6].expected_expanded_ids = {"pkg:game"};
    steps[6].expected_marker_sequence = "[v][>][>]";
    steps[6].expected_glyph_sequence = "[v]-[>]>" "[>]-";
    steps[6].diff = AiclPanelExpansionDiff{};
    refused(steps, cfg, "ENTER_TOGGLE_MISMATCH");
  }
  {
    // Poll adding an expansion refuses (only Enter).
    auto steps = nav_steps();
    steps[5].expanded_ids = {"script:hud"};
    steps[5].expected_expanded_ids = {"script:hud"};
    steps[5].expected_marker_sequence = "[>][v][>]";
    steps[5].expected_glyph_sequence = "[>]-[v]>[>]-";
    steps[5].diff = AiclPanelExpansionDiff{};
    refused(steps, cfg, "POLL_EXPANDED_ADDED");
  }
  {
    AiclMarkerKeyboardNavSequenceConfig widened;
    widened.ai_policy_widened = true;
    refused(nav_steps(), widened, "AI_POLICY_WIDENED");
  }
}

// ---- M11 dual text + progress stream merge ----
ImportBatchProgressReport make_stream_report(
    bool reverse_live = false, int formal = 0,
    bool extra_progress = false) {
  ImportBatchProgressReport report;
  report.formal_assets_present = formal;
  auto is_failed = [](int i) { return i == 2 || i == 5; };
  for (int i = 0; i < 8; ++i) {
    const std::string id = "item" + std::to_string(i);
    report.terminal_by_item.emplace_back(
        id, is_failed(i) ? "FAILED" : "DONE");
  }
  std::int64_t seq = 0;
  auto push = [&report, &seq](int i,
                              ImportBatchProgressKind kind,
                              const std::string& detail,
                              std::int64_t completed = -1) {
    ImportBatchProgressEvent e;
    e.sequence = ++seq;
    e.item_id = "item" + std::to_string(i);
    e.kind = kind;
    e.schedule_index = i;
    e.completed = completed;
    e.total = 8;
    e.fraction = completed < 0
                     ? -1.0
                     : static_cast<double>(completed) / 8.0;
    e.detail = detail;
    report.events.push_back(e);
  };
  for (int i = 0; i < 8; ++i)
    push(i, ImportBatchProgressKind::Queued,
         "priority=" + std::to_string(100 - i));
  std::int64_t progress = 0;
  for (int n = 0; n < 8; ++n) {
    const int i = reverse_live ? 7 - n : n;
    push(i, ImportBatchProgressKind::Started, "started");
    const char* phases[3] = {"JOB_START", "PRE_IMPORT",
                             "POST_IMPORT"};
    const int phase_count = is_failed(i) ? 1 : 3;
    for (int p = 0; p < phase_count; ++p) {
      push(i, ImportBatchProgressKind::Progress, phases[p]);
      ++progress;
    }
  }
  if (extra_progress) {
    push(0, ImportBatchProgressKind::Progress, "JOB_START");
    ++progress;
  }
  for (int i = 0; i < 8; ++i)
    push(i,
         is_failed(i) ? ImportBatchProgressKind::Failed
                      : ImportBatchProgressKind::Done,
         is_failed(i) ? "toy failure item" +
                            std::to_string(i)
                      : "ok",
         i + 1);
  report.event_kind_counts["QUEUED"] = 8;
  report.event_kind_counts["STARTED"] = 8;
  report.event_kind_counts["PROGRESS"] = progress;
  report.event_kind_counts["DONE"] = 6;
  report.event_kind_counts["FAILED"] = 2;
  return report;
}

void test_m11_dual_text_progress_stream() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressReport reversed =
      make_stream_report(true);
  const ImportBatchDualTextProgressStream r =
      render_import_batch_dual_text_progress_stream(
          {serial, reversed}, {1, 4});
  CHECK(r.ok());
  if (!r.ok()) std::printf("m11 error: %s\n", r.error.c_str());
  CHECK(r.runs.size() == 2);
  CHECK((r.runs[0].workers == 1 && r.runs[1].workers == 4));
  for (const ImportBatchProgressStreamRunSummary& s :
       r.runs) {
    CHECK(s.event_count == 44);
    CHECK(s.queued == 8);
    CHECK(s.started == 8);
    CHECK(s.progress == 20);
    CHECK(s.terminal == 8);
    CHECK(s.done == 6);
    CHECK(s.failed == 2);
    CHECK((s.cancelled == 0 && s.timeout == 0));
  }
  CHECK(r.canonical_equal);
  CHECK(r.canonical_hash != 0);
  CHECK(r.canonical_hash ==
        r.thread_batch.canonical_hash);
  CHECK(r.stream_counts_equal);
  CHECK(r.terminal_equal);
  CHECK(r.deterministic);
  CHECK(r.formal_assets_present == 0);
  CHECK(r.thread_batch.dual.formal_assets_present == 0);
  // Merged text: dual verbatim first, then both
  // streams, formal footer last.
  CHECK(r.merged_text.rfind(r.thread_batch.dual.text, 0) ==
        0);
  CHECK(contains(r.merged_text,
                 "[PROGRESS EVENT STREAM] workers=1 "
                 "events=44 queued=8 started=8 "
                 "progress=20 terminal=8 done=6 "
                 "failed=2"));
  CHECK(contains(r.merged_text,
                 "[PROGRESS EVENT STREAM] workers=4"));
  for (const char* kind :
       {"kind=QUEUED", "kind=STARTED", "kind=PROGRESS",
        "kind=DONE", "kind=FAILED"})
    CHECK(contains(r.merged_text, kind));
  CHECK(contains(r.merged_text,
                 "item=item2 kind=FAILED"));
  CHECK(contains(r.merged_text, "completed=8 total=8 "
                                "fraction=1.000"));
  const std::vector<std::string> merged_lines =
      split_lines(r.merged_text);
  CHECK(!merged_lines.empty());
  CHECK(merged_lines.back().rfind(
            "formal_assets_present=0 ", 0) == 0);
  CHECK(contains(merged_lines.back(), "workers=1,4"));
  CHECK(contains(merged_lines.back(),
                 "canonical_equal=true"));
  CHECK(contains(merged_lines.back(),
                 "stream_counts_equal=true"));
  CHECK(contains(merged_lines.back(),
                 "deterministic=true"));
  std::printf("%s", r.merged_text.c_str());
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines,
                     "M11_DUAL_TEXT_PROGRESS_STREAM_RUN "
                     "workers=1 events=44"));
  CHECK(any_contains(r.lines,
                     "M11_DUAL_TEXT_PROGRESS_STREAM "
                     "workers=1,4"));
  CHECK(any_contains(r.lines, "deterministic=true"));
  CHECK(any_contains(r.lines, "formal_assets_present=0"));
  // Deterministic render of the same reports.
  const ImportBatchDualTextProgressStream again =
      render_import_batch_dual_text_progress_stream(
          {serial, reversed}, {1, 4});
  CHECK((again.ok() && again.hash == r.hash &&
        again.merged_text == r.merged_text));
  // Differing stream counts: deterministic=false
  // verdict with text, never softened.
  const ImportBatchDualTextProgressStream diff =
      render_import_batch_dual_text_progress_stream(
          {serial, make_stream_report(true, 0, true)},
          {1, 4});
  CHECK(diff.ok());
  if (!diff.ok())
    std::printf("m11 diff error: %s\n", diff.error.c_str());
  CHECK(!diff.stream_counts_equal);
  CHECK(!diff.deterministic);
  CHECK(diff.runs[1].progress == 21);
  CHECK(contains(diff.merged_text,
                 "stream_counts_equal=false"));
  CHECK(contains(diff.merged_text, "deterministic=false"));
  CHECK(split_lines(diff.merged_text)
            .back()
            .rfind("formal_assets_present=0 ", 0) == 0);
}

void test_m11_dual_text_progress_stream_refusals() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  auto refused = [](const ImportBatchDualTextProgressStream& r,
                    const char* needle) {
    CHECK(!r.ok());
    CHECK(r.merged_text.empty());  // no half merge
    CHECK(r.lines.empty());
    CHECK(r.runs.empty());
    CHECK(r.hash == 0);
    CHECK(contains(r.error, needle));
    CHECK(r.formal_assets_present == 0);
  };
  refused(render_import_batch_dual_text_progress_stream(
              {serial, serial}, {1, 2}),
          "WORKERS_1_4_REQUIRED");
  refused(render_import_batch_dual_text_progress_stream(
              {serial}, {1, 4}),
          "WORKERS_1_4_REQUIRED");
  refused(render_import_batch_dual_text_progress_stream(
              {serial, make_stream_report(true, 1)}, {1, 4}),
          "FORMAL_ASSETS_PRESENT:run=1:workers=4");
  {
    // Duplicate QUEUED in the stream itself refuses
    // even though the report claims no stream error.
    ImportBatchProgressReport forged = make_stream_report();
    ImportBatchProgressEvent dup = forged.events.front();
    dup.sequence =
        static_cast<std::int64_t>(forged.events.size()) + 1;
    forged.events.push_back(dup);
    forged.event_kind_counts["QUEUED"] = 9;
    refused(render_import_batch_dual_text_progress_stream(
                {serial, forged}, {1, 4}),
            "STREAM_INVALID:run=1:workers=4");
    const ImportBatchDualTextProgressStream r =
        render_import_batch_dual_text_progress_stream(
            {serial, forged}, {1, 4});
    CHECK(contains(r.error, "DUPLICATE_QUEUED"));
  }
  {
    ImportBatchProgressReport forged = make_stream_report();
    forged.event_kind_counts["PROGRESS"] = 19;
    refused(render_import_batch_dual_text_progress_stream(
                {serial, forged}, {1, 4}),
            "STREAM_COUNTS_MISMATCH:run=1:workers=4:"
            "kind=PROGRESS:claimed=19:stream=20");
  }
  {
    ImportBatchProgressReport forged = make_stream_report();
    forged.terminal_by_item[0].second = "FAILED";
    refused(render_import_batch_dual_text_progress_stream(
                {serial, forged}, {1, 4}),
            "TERMINAL_KIND_MISMATCH:run=1:workers=4:"
            "item=item0:stream=DONE:table=FAILED");
  }
  {
    // No STARTED/PROGRESS at all: stream shape refuses
    // (advance29-shaped report is not enough here).
    ImportBatchProgressReport bare = make_stream_report();
    std::vector<ImportBatchProgressEvent> kept;
    std::int64_t seq = 0;
    for (ImportBatchProgressEvent e : bare.events) {
      if (e.kind == ImportBatchProgressKind::Started ||
          e.kind == ImportBatchProgressKind::Progress)
        continue;
      e.sequence = ++seq;
      kept.push_back(e);
    }
    bare.events = kept;
    bare.event_kind_counts.erase("STARTED");
    bare.event_kind_counts.erase("PROGRESS");
    refused(render_import_batch_dual_text_progress_stream(
                {serial, bare}, {1, 4}),
            "STREAM_SHAPE:run=1:workers=4");
  }
}

}  // namespace

int main() {
  test_m9_rotate_camera();
  test_m9_rotate_camera_refusals();
  test_m10_two_tamper_chain();
  test_m10_two_tamper_refusals();
  test_aicl_marker_keyboard_nav();
  test_aicl_marker_keyboard_nav_refusals();
  test_m11_dual_text_progress_stream();
  test_m11_dual_text_progress_stream_refusals();
  std::printf(
      "advance30 checks=%d failures=%d "
      "formal_assets_present=0 a3_online_authorized=false "
      "real_gpu=NOT_VERIFIED\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
