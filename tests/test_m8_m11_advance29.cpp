// M8-M11 advance twenty-ninth-cut tests
// (2026-12-26): M9 dry batch + rotating spot-check
// encode observation (rotation order, window<=cap /
// PSNR floor / held verdict, guarantees=false
// categories written out and never upgraded, frame
// source disclosure, real_encode=false observation
// replay explicitly -- the real ffmpeg encode runs
// in the demo, never claimed here -- legacy red
// 3031632 retained, named refusals with no lines),
// M10 audit cross-check full chain (export -> index
// -> verify_clean -> tamper -> verify_refused ->
// localize -> restore -> verify_restored -> audit
// JSON -> cross-check -> reverify, stage list,
// tamper-id / too-few named refusals), AICL
// expanded-marker poll sequence (healthy -> broken
// -> Enter-expanded -> healed-pruned marker
// sequences asserted per step, panel text carries
// [v]/[>], mismatch/duplicate/widened named
// refusals; AiPolicy offline, a3_online_
// authorized=false), M11 dual text thread batch
// (workers=1/4 reports, canonical_hash equality,
// full|deterministic dual text, footer
// formal_assets_present=0 last line, differing runs
// deterministic=false, formal/workers named
// refusals with no text). Self-contained main
// (single TU, no Catch). CPU software layer only;
// real GPU / hardware encode NOT_VERIFIED, carrier
// 0/4, template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance29.cpp -pthread -o /tmp/t29
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance29.h"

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

// ---- M9 dry batch + rotate encode ----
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
// the shape of the demo's real synthetic_static
// encode, never claimed as one here.
VbvRotateEncodeObservation replay_obs() {
  VbvRotateEncodeObservation obs;
  obs.category = "synthetic_static";
  obs.frame_source =
      "synthetic_static_derived_ppm_static_gradient_"
      "checker_640x360_not_camera_capture";
  obs.real_encode = false;
  obs.encoder = "observation_replay";
  obs.bitrate_bps = 2'000'000;
  obs.maxrate_bps = 2'400'000;
  obs.bufsize_bits = 600'000;
  obs.window_cap_bps = 3'000'000;
  obs.measured_window_bps = 420'000;
  obs.measured_avg_bps = 400'000;
  obs.measured_psnr_db = 45.24;
  obs.psnr_floor_db = 30.0;
  obs.frames = 48;
  obs.width = 640;
  obs.height = 360;
  obs.fps = 24;
  obs.guarantees_window_cap = true;  // bound 3.0M == cap
  return obs;
}

void test_m9_rotate_encode() {
  CHECK(vbv_rotate_category(0) == "synthetic_static");
  CHECK(vbv_rotate_category(1) == "camera_motion");
  CHECK(vbv_rotate_category(2) == "beach_v17");
  CHECK(vbv_rotate_category(3) ==
        "camera_fresh_rerender");
  CHECK(vbv_rotate_category(4) == "synthetic_static");
  CHECK(vbv_rotate_category(7) ==
        "camera_fresh_rerender");
  CHECK(vbv_rotate_category(-1).empty());

  const VbvDryBatchRotateEncode r =
      run_vbv_dry_batch_rotate_encode(dry_inputs(), 0,
                                      replay_obs());
  CHECK(r.ok());
  if (!r.ok()) std::printf("m9 error: %s\n", r.error.c_str());
  CHECK((r.dry.ok() && r.dry.passed && r.dry.dry_run));
  CHECK((r.dry.encode_runs == 0 && r.dry.render_runs == 0));
  CHECK((r.dry.batch_count == 3 && r.dry.case_runs == 12));
  CHECK(r.rotation_index == 0);
  CHECK(r.selected_category == "synthetic_static");
  // Replay is explicit: no real encode claimed here.
  CHECK(!r.real_encode);
  CHECK(r.encode_runs == 0);
  CHECK(r.render_runs == 0);
  CHECK(r.window_within_cap);
  CHECK(r.psnr_above_floor);
  CHECK(r.held);
  CHECK(r.guarantees_window_cap);
  CHECK(r.vbv_bound_bps == 3'000'000);
  CHECK(r.legacy_failure_window_bps == 3'031'632);
  CHECK(!r.legacy_held);
  CHECK(r.legacy_retained);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines, "DRY_BATCH batches=3"));
  CHECK(any_contains(
      r.lines,
      "ROTATE_GUARANTEES category=camera_motion "
      "guarantees_window_cap=false"));
  CHECK(any_contains(
      r.lines,
      "ROTATE_GUARANTEES category=camera_fresh_rerender "
      "guarantees_window_cap=false"));
  CHECK(any_contains(r.lines,
                     "selected_category=synthetic_static"));
  CHECK(any_contains(r.lines, "real_encode=false"));
  CHECK(any_contains(r.lines, "encoder=observation_replay"));
  CHECK(any_contains(r.lines, "frame_source=synthetic_"
                              "static_derived_ppm"));
  CHECK(any_contains(r.lines, "window_within_cap=true"));
  CHECK(any_contains(r.lines, "psnr_above_floor=true"));
  CHECK(any_contains(r.lines, "held=true"));
  CHECK(any_contains(r.lines,
                     "legacy_failure_window_bps=3031632"));
  CHECK(any_contains(r.lines, "hardware_encode=NOT_VERIFIED"));
  // Deterministic.
  const VbvDryBatchRotateEncode again =
      run_vbv_dry_batch_rotate_encode(dry_inputs(), 0,
                                      replay_obs());
  CHECK((again.ok() && again.hash == r.hash &&
        again.lines == r.lines));
  // Rotation wraps: index 4 selects synthetic again.
  const VbvDryBatchRotateEncode wrapped =
      run_vbv_dry_batch_rotate_encode(dry_inputs(), 4,
                                      replay_obs());
  CHECK((wrapped.ok() &&
        wrapped.selected_category == "synthetic_static" &&
        wrapped.hash != r.hash));

  // Fresh category rotation: tight profile,
  // guarantees=false written out, held on measured.
  VbvRotateEncodeObservation fresh = replay_obs();
  fresh.category = "camera_fresh_rerender";
  fresh.frame_source =
      "camera_fresh_derived_ppm_rerender_640x360";
  fresh.bitrate_bps = 2'500'000;
  fresh.maxrate_bps = 2'800'000;
  fresh.bufsize_bits = 560'000;  // bound 3.36M > cap
  fresh.measured_window_bps = 2'677'960;
  fresh.measured_avg_bps = 2'249'614;
  fresh.measured_psnr_db = 37.87;
  fresh.frames = 240;
  fresh.guarantees_window_cap = false;
  const VbvDryBatchRotateEncode fr =
      run_vbv_dry_batch_rotate_encode(dry_inputs(), 3, fresh);
  CHECK(fr.ok());
  CHECK(fr.selected_category == "camera_fresh_rerender");
  CHECK((fr.held && fr.window_within_cap));
  CHECK(!fr.guarantees_window_cap);
  CHECK(fr.vbv_bound_bps == 3'360'000);
  CHECK(any_contains(fr.lines,
                     "guarantees_window_cap=false held=true"));

  // Measured misses are verdicts, not refusals.
  VbvRotateEncodeObservation over = replay_obs();
  over.measured_window_bps = 3'031'632;  // legacy-shaped
  const VbvDryBatchRotateEncode over_r =
      run_vbv_dry_batch_rotate_encode(dry_inputs(), 0, over);
  CHECK(over_r.ok());
  CHECK(!over_r.window_within_cap);
  CHECK(over_r.psnr_above_floor);
  CHECK(!over_r.held);
  CHECK(any_contains(over_r.lines, "held=false"));
  VbvRotateEncodeObservation blurry = replay_obs();
  blurry.measured_psnr_db = 24.5;
  const VbvDryBatchRotateEncode blurry_r =
      run_vbv_dry_batch_rotate_encode(dry_inputs(), 0,
                                      blurry);
  CHECK((blurry_r.ok() && !blurry_r.psnr_above_floor &&
        !blurry_r.held));
}

void test_m9_rotate_refusals() {
  auto refused = [](std::int64_t index,
                    const VbvRotateEncodeObservation& obs,
                    const char* needle) {
    const VbvDryBatchRotateEncode r =
        run_vbv_dry_batch_rotate_encode(dry_inputs(), index,
                                        obs);
    CHECK(!r.ok());
    CHECK(r.lines.empty());  // no half verdict
    CHECK(r.hash == 0);
    CHECK(!r.held);
    CHECK(contains(r.error, needle));
    CHECK(r.legacy_failure_window_bps == 3'031'632);
    CHECK(!r.legacy_held);
    CHECK(r.legacy_retained);
  };
  refused(-1, replay_obs(), "ROTATION_INDEX_INVALID");
  refused(1, replay_obs(),
          "CATEGORY_MISMATCH:rotation_index=1:selected="
          "camera_motion:observation=synthetic_static");
  {
    auto obs = replay_obs();
    obs.frame_source = "camera_capture_640x360";
    refused(0, obs, "FRAME_SOURCE_UNDISCLOSED");
  }
  {
    auto obs = replay_obs();
    obs.frame_source.clear();
    refused(0, obs, "FRAME_SOURCE_INVALID");
  }
  {
    // Replay posing as a real encode refuses.
    auto obs = replay_obs();
    obs.real_encode = true;  // encoder stays replay
    refused(0, obs, "ENCODER_UNEXPECTED:real_encode=true");
  }
  {
    // Real-encode name on a replay refuses too.
    auto obs = replay_obs();
    obs.encoder = "ffmpeg_libx264";
    refused(0, obs, "ENCODER_UNEXPECTED:real_encode=false");
  }
  {
    auto obs = replay_obs();
    obs.guarantees_window_cap = false;  // bound == cap
    refused(0, obs, "GUARANTEES_MISMATCH");
  }
  {
    // Upgrading a guarantees=false category refuses:
    // camera_motion with a bound-guaranteeing profile.
    auto obs = replay_obs();
    obs.category = "camera_motion";
    obs.frame_source = "camera_motion_derived_ppm_640x360";
    refused(1, obs,
            "GUARANTEES_CATEGORY_MISMATCH:category="
            "camera_motion");
  }
  {
    auto obs = replay_obs();
    obs.width = 641;  // odd: not yuv420p shape
    refused(0, obs, "OBSERVATION_INVALID");
  }
  {
    auto obs = replay_obs();
    obs.measured_psnr_db = 0.0;
    refused(0, obs, "PSNR_INVALID");
  }
  {
    auto obs = replay_obs();
    obs.maxrate_bps = 1'000'000;  // below bitrate
    refused(0, obs, "VBV_PROFILE_INVALID");
  }
  {
    // Dry batch refusal wraps by name.
    auto wet = dry_input("wet");
    wet.dry_run = false;
    const VbvDryBatchRotateEncode r =
        run_vbv_dry_batch_rotate_encode(
            {dry_input("dry-a"), wet}, 0, replay_obs());
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(contains(r.error, "DRY_BATCH_REFUSED"));
    CHECK(contains(r.error, "DRY_RUN_REQUIRED:batch=wet"));
  }
}

// ---- M10 audit cross-check chain ----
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

void test_m10_chain() {
  TempDir tmp("wf_adv29_audit_chain");
  AvOffsetSvgBatchTamperLocalizationConfig cfg;
  cfg.tamper_id = "drift_zero";
  const AvOffsetSvgBatchAuditCrossCheckChain chain =
      run_av_offset_svg_batch_audit_cross_check_chain(
          chain_items(), tmp.dir, cfg);
  CHECK(chain.ok());
  if (!chain.ok())
    std::printf("chain error: %s\n", chain.error.c_str());
  CHECK(chain.document_count == 5);
  CHECK(chain.localized_id == "drift_zero");
  CHECK(chain.localized_index_position == 2);
  CHECK(chain.stages ==
        (std::vector<std::string>{
            "export", "index", "verify_clean",
            "document_tamper", "verify_refused",
            "tamper_localized", "document_restore",
            "verify_restored", "audit_json", "cross_check",
            "reverify"}));
  CHECK(chain.sequence.ok());
  CHECK(chain.audit.ok());
  CHECK(chain.cross.ok());
  CHECK(chain.cross.mismatched == 1);
  CHECK(chain.cross.unaffected == 4);
  CHECK(chain.cross.hash_checked == 5);
  CHECK(chain.cross.peak_checked == 5);
  CHECK(chain.reverified.ok());
  CHECK(chain.reverified.hash == chain.sequence.clean.hash);
  CHECK(chain.reverified.hash ==
        chain.sequence.restored.hash);
  CHECK(chain.reverified.documents.size() == 5);
  CHECK(contains(chain.sequence.tamper_error,
                 "HASH_MISMATCH:drift_zero"));
  for (const std::string& line : chain.lines)
    std::printf("%s\n", line.c_str());
  for (const char* stage :
       {"export", "index", "audit_json", "cross_check",
        "tamper_localized", "document_restore", "reverify"})
    CHECK(any_contains(
        chain.lines,
        (std::string("CHAIN_STAGE stage=") + stage +
         " ok=true")
            .c_str()));
  CHECK(any_contains(chain.lines,
                     "AUDIT_CROSS_CHECK_CHAIN documents=5 "
                     "stages=11"));
  CHECK(any_contains(chain.lines,
                     "localized_id=drift_zero"));
  CHECK(any_contains(chain.lines,
                     "peak_bucket_index_rederived=false"));
  CHECK(any_contains(chain.lines, "real_gpu=NOT_VERIFIED"));
  // Restored directory verifies clean afterwards too.
  const AvOffsetSvgBatchVerification after =
      verify_av_offset_svg_batch(tmp.dir);
  CHECK((after.ok() && after.hash == chain.reverified.hash));
}

void test_m10_chain_refusals() {
  {
    TempDir tmp("wf_adv29_chain_refuse_id");
    AvOffsetSvgBatchTamperLocalizationConfig cfg;
    cfg.tamper_id = "no_such_doc";
    const AvOffsetSvgBatchAuditCrossCheckChain chain =
        run_av_offset_svg_batch_audit_cross_check_chain(
            chain_items(), tmp.dir, cfg);
    CHECK(!chain.ok());
    CHECK(chain.lines.empty());
    CHECK(chain.stages.empty());
    CHECK(chain.hash == 0);
    CHECK(contains(chain.error, "SEQUENCE_REFUSED"));
  }
  {
    TempDir tmp("wf_adv29_chain_refuse_empty");
    AvOffsetSvgBatchTamperLocalizationConfig cfg;
    const AvOffsetSvgBatchAuditCrossCheckChain chain =
        run_av_offset_svg_batch_audit_cross_check_chain(
            chain_items(), tmp.dir, cfg);
    CHECK(!chain.ok());
    CHECK(chain.lines.empty());
    CHECK(contains(chain.error, "TAMPER_ID_EMPTY"));
  }
  {
    TempDir tmp("wf_adv29_chain_refuse_few");
    AvOffsetSvgBatchTamperLocalizationConfig cfg;
    cfg.tamper_id = "drift_zero";
    const AvOffsetSvgBatchAuditCrossCheckChain chain =
        run_av_offset_svg_batch_audit_cross_check_chain(
            {make_item("drift_zero", 0.0, "peak-zero")},
            tmp.dir, cfg);
    CHECK(!chain.ok());
    CHECK(chain.lines.empty());
    CHECK(contains(chain.error,
                   "TOO_FEW_DOCUMENTS:documents=1"));
  }
}

// ---- AICL expanded-marker poll sequence ----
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
std::vector<AiclExpandedMarkerPollStepInput> poll_steps() {
  AiclPanelPollDiffer differ;
  differ.poll(healthy_rows());
  const AiclPanelPollDiff broken_diff =
      differ.poll(broken_rows());
  AiclPanelExpansionDiffInput expand_in;
  expand_in.base = broken_diff;
  expand_in.prev_expanded_ids = {};
  expand_in.next_expanded_ids = {"pkg:game", "script:hud"};
  expand_in.events = {"ENTER_EXPAND:pkg:game:expanded=1",
                      "ENTER_EXPAND:script:hud:expanded=2"};
  const AiclPanelPollDiff healed_diff =
      differ.poll(healthy_rows());
  AiclPanelExpansionDiffInput prune_in;
  prune_in.base = healed_diff;
  prune_in.prev_expanded_ids = {"pkg:game", "script:hud"};
  prune_in.next_expanded_ids = {};
  prune_in.events = {
      "ENTER_TOGGLE_PRUNED:pkg:game:reason=row_healed:"
      "via=poll",
      "ENTER_TOGGLE_PRUNED:script:hud:reason=row_healed:"
      "via=poll"};

  AiclExpandedMarkerPollStepInput healthy;
  healthy.label = "healthy";
  healthy.rows = healthy_rows();
  healthy.selected_id = "script:hud";
  healthy.focused_id = "script:hud";
  healthy.expected_marker_sequence = "[>][>][>]";
  AiclExpandedMarkerPollStepInput broken;
  broken.label = "broken-unexpanded";
  broken.rows = broken_rows();
  broken.selected_id = "script:hud";
  broken.focused_id = "script:hud";
  broken.expected_marker_sequence = "[>][>][>]";
  AiclExpandedMarkerPollStepInput expanded;
  expanded.label = "enter-expanded";
  expanded.rows = broken_rows();
  expanded.selected_id = "script:hud";
  expanded.focused_id = "script:hud";
  expanded.expanded_ids = {"script:hud", "pkg:game"};
  expanded.expected_expanded_ids = {"pkg:game",
                                    "script:hud"};
  expanded.expected_marker_sequence = "[v][v][>]";
  expanded.diff = diff_aicl_panel_expansion(expand_in);
  AiclExpandedMarkerPollStepInput healed;
  healed.label = "healed-pruned";
  healed.rows = healthy_rows();
  healed.selected_id = "script:hud";
  healed.focused_id = "script:hud";
  healed.expected_marker_sequence = "[>][>][>]";
  healed.diff = diff_aicl_panel_expansion(prune_in);
  return {healthy, broken, expanded, healed};
}

void test_aicl_marker_poll_sequence() {
  const std::vector<AiclExpandedMarkerPollStepInput> steps =
      poll_steps();
  CHECK(steps[2].diff.ok());
  CHECK(steps[3].diff.ok());
  const AiclExpandedMarkerPollSequence seq =
      build_aicl_expanded_marker_poll_sequence(steps);
  CHECK(seq.ok());
  if (!seq.ok())
    std::printf("aicl seq error: %s\n", seq.error.c_str());
  CHECK(seq.step_count == 4);
  CHECK(seq.steps.size() == 4);
  CHECK(seq.marker_sequences ==
        (std::vector<std::string>{"[>][>][>]", "[>][>][>]",
                                  "[v][v][>]", "[>][>][>]"}));
  CHECK(!seq.ai_policy_widened);
  CHECK(!seq.a3_online_authorized);
  const char* labels[4] = {"healthy", "broken-unexpanded",
                           "enter-expanded",
                           "healed-pruned"};
  for (std::size_t i = 0; i < seq.steps.size(); ++i) {
    const AiclExpandedMarkerPollStep& step = seq.steps[i];
    CHECK(step.label == labels[i]);
    CHECK(step.marker_text.ok());
    CHECK(!step.marker_text.ai_policy_widened);
    CHECK(!step.marker_text.a3_online_authorized);
    CHECK(contains(step.marker_text.text,
                   "a3_online_authorized=false"));
    std::printf("=== step %s marker_sequence=%s ===\n",
                step.label.c_str(),
                step.marker_sequence.c_str());
    std::printf("%s", step.marker_text.text.c_str());
  }
  CHECK(seq.steps[0].expanded_ids.empty());
  CHECK(seq.steps[1].expanded_ids.empty());
  CHECK(seq.steps[2].expanded_ids ==
        (std::vector<std::string>{"pkg:game", "script:hud"}));
  CHECK(seq.steps[2].marker_text.expanded_count == 2);
  CHECK(contains(seq.steps[2].marker_text.text,
                 "diff [v] id=script:hud fields=expanded "
                 "cause=ENTER_EXPAND"));
  CHECK(seq.steps[3].expanded_ids.empty());
  CHECK(contains(seq.steps[3].marker_text.text,
                 "cause=ENTER_TOGGLE_PRUNED"));
  for (const std::string& line : seq.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(seq.lines,
                     "POLL_STEP step=enter-expanded"));
  CHECK(any_contains(seq.lines,
                     "marker_sequence=[v][v][>]"));
  CHECK(any_contains(seq.lines,
                     "POLL_SEQUENCE steps=4"));
  CHECK(any_contains(seq.lines,
                     "a3_online_authorized=false"));
  // Deterministic.
  const AiclExpandedMarkerPollSequence again =
      build_aicl_expanded_marker_poll_sequence(steps);
  CHECK((again.ok() && again.hash == seq.hash &&
        again.lines == seq.lines));
}

void test_aicl_marker_poll_refusals() {
  auto refused =
      [](const std::vector<AiclExpandedMarkerPollStepInput>&
             steps,
         const AiclExpandedMarkerPollSequenceConfig& cfg,
         const char* needle) {
        const AiclExpandedMarkerPollSequence seq =
            build_aicl_expanded_marker_poll_sequence(steps,
                                                     cfg);
        CHECK(!seq.ok());
        CHECK(seq.steps.empty());  // no partial sequence
        CHECK(seq.marker_sequences.empty());
        CHECK(seq.lines.empty());
        CHECK(seq.hash == 0);
        CHECK(contains(seq.error, needle));
        CHECK(!seq.ai_policy_widened);
        CHECK(!seq.a3_online_authorized);
      };
  const AiclExpandedMarkerPollSequenceConfig cfg;
  refused({poll_steps()[0]}, cfg, "TOO_FEW_STEPS:steps=1");
  {
    auto steps = poll_steps();
    steps[1].label = steps[0].label;
    refused(steps, cfg, "LABEL_DUPLICATE:label=healthy");
  }
  {
    auto steps = poll_steps();
    steps[2].expected_marker_sequence = "[>][v][>]";
    refused(steps, cfg,
            "MARKER_SEQUENCE_MISMATCH:step=enter-expanded");
    const AiclExpandedMarkerPollSequence seq =
        build_aicl_expanded_marker_poll_sequence(steps);
    CHECK(contains(seq.error, "expected=[>][v][>]"));
    CHECK(contains(seq.error, "actual=[v][v][>]"));
  }
  {
    auto steps = poll_steps();
    steps[2].expected_expanded_ids = {"script:hud"};
    refused(steps, cfg,
            "EXPANDED_MISMATCH:step=enter-expanded");
  }
  {
    auto steps = poll_steps();
    steps[2].expanded_ids = {"script:nope"};
    steps[2].expected_expanded_ids = {"script:nope"};
    steps[2].diff = AiclPanelExpansionDiff{};
    refused(steps, cfg, "STEP_REFUSED:step=enter-expanded");
    const AiclExpandedMarkerPollSequence seq =
        build_aicl_expanded_marker_poll_sequence(steps);
    CHECK(contains(seq.error, "EXPANDED_ID_UNKNOWN"));
  }
  {
    AiclExpandedMarkerPollSequenceConfig widened;
    widened.ai_policy_widened = true;
    refused(poll_steps(), widened, "AI_POLICY_WIDENED");
  }
}

// ---- M11 dual text thread batch ----
ImportBatchProgressReport make_report(
    bool reverse_terminal = false, bool item0_failed = false,
    int formal = 0) {
  ImportBatchProgressReport report;
  report.formal_assets_present = formal;
  std::int64_t done = 0;
  std::int64_t failed = 0;
  for (int i = 0; i < 8; ++i) {
    const std::string id = "item" + std::to_string(i);
    const bool is_failed =
        i == 2 || i == 5 || (item0_failed && i == 0);
    report.terminal_by_item.emplace_back(
        id, is_failed ? "FAILED" : "DONE");
    ImportBatchProgressEvent q;
    q.sequence = i + 1;
    q.item_id = id;
    q.kind = ImportBatchProgressKind::Queued;
    q.schedule_index = i;
    q.completed = -1;
    q.total = 8;
    q.fraction = -1.0;
    q.detail = "priority=" + std::to_string(100 - i);
    report.events.push_back(q);
  }
  std::int64_t seq = 8;
  for (int n = 0; n < 8; ++n) {
    const int i = reverse_terminal ? 7 - n : n;
    const std::string id = "item" + std::to_string(i);
    const bool is_failed =
        i == 2 || i == 5 || (item0_failed && i == 0);
    if (is_failed)
      ++failed;
    else
      ++done;
    ImportBatchProgressEvent e;
    e.sequence = ++seq;
    e.item_id = id;
    e.kind = is_failed ? ImportBatchProgressKind::Failed
                       : ImportBatchProgressKind::Done;
    e.schedule_index = i;
    e.completed = n + 1;
    e.total = 8;
    e.fraction = static_cast<double>(n + 1) / 8.0;
    e.detail = is_failed ? "toy failure " + id : "ok";
    report.events.push_back(e);
  }
  report.event_kind_counts["QUEUED"] = 8;
  report.event_kind_counts["DONE"] = done;
  report.event_kind_counts["FAILED"] = failed;
  return report;
}

void test_m11_dual_text_thread_batch() {
  const ImportBatchProgressReport serial = make_report();
  const ImportBatchProgressReport reversed =
      make_report(true);
  const ImportBatchDualTextThreadBatch r =
      render_import_batch_dual_text_thread_batch(
          {serial, reversed}, {1, 4});
  CHECK(r.ok());
  if (!r.ok()) std::printf("m11 error: %s\n", r.error.c_str());
  CHECK(r.worker_counts == (std::vector<int>{1, 4}));
  CHECK(r.canonical_hashes.size() == 2);
  CHECK(r.canonical_hashes[0] == r.canonical_hashes[1]);
  CHECK(r.canonical_hash == r.canonical_hashes[0]);
  CHECK(r.canonical_hash != 0);
  CHECK(r.canonical_equal);
  CHECK(r.deterministic);
  CHECK(r.formal_assets_present == 0);
  CHECK(r.dual.ok());
  CHECK(r.dual.formal_assets_present == 0);
  CHECK(r.dual.column_width == 100);
  CHECK(r.dual.total_width == 207);
  CHECK(r.dual.deterministic_only_lines == 1);
  std::printf("%s", r.dual.text.c_str());
  const std::vector<std::string> lines =
      split_lines(r.dual.text);
  CHECK(!lines.empty());
  for (const std::string& line : lines)
    CHECK(line.size() == 207);
  CHECK(contains(lines[0], "M11 DETERMINISTIC DUAL TEXT"));
  CHECK(lines[1].rfind("FULL REPORT", 0) == 0);
  CHECK(contains(lines[1], " | DETERMINISTIC REPORT"));
  // Footer last line carries formal_assets_present=0.
  CHECK(lines.back().rfind("formal_assets_present=0 ", 0) ==
        0);
  CHECK(contains(lines.back(), "deterministic=true"));
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines,
                     "M11_DUAL_TEXT_THREAD_BATCH workers=1,4"));
  CHECK(any_contains(r.lines, "canonical_equal=true"));
  CHECK(any_contains(r.lines, "deterministic=true"));
  CHECK(any_contains(r.lines, "formal_assets_present=0"));
  // Deterministic render.
  const ImportBatchDualTextThreadBatch again =
      render_import_batch_dual_text_thread_batch(
          {serial, reversed}, {1, 4});
  CHECK((again.ok() && again.hash == r.hash &&
        again.dual.text == r.dual.text));
  // Differing runs: deterministic=false verdict with
  // text, canonical hashes differ, footer intact.
  const ImportBatchProgressReport mutated =
      make_report(false, true);
  const ImportBatchDualTextThreadBatch diff =
      render_import_batch_dual_text_thread_batch(
          {serial, mutated}, {1, 4});
  CHECK(diff.ok());
  CHECK(!diff.deterministic);
  CHECK(!diff.canonical_equal);
  CHECK(diff.canonical_hashes[0] != diff.canonical_hashes[1]);
  CHECK(contains(diff.dual.text, "deterministic=false"));
  CHECK(split_lines(diff.dual.text)
            .back()
            .rfind("formal_assets_present=0 ", 0) == 0);
  CHECK(any_contains(diff.lines, "canonical_equal=false"));
}

void test_m11_dual_text_thread_batch_refusals() {
  const ImportBatchProgressReport serial = make_report();
  auto refused = [](const ImportBatchDualTextThreadBatch& r,
                    const char* needle) {
    CHECK(!r.ok());
    CHECK(r.dual.text.empty());  // no half dual text
    CHECK(r.lines.empty());
    CHECK(r.hash == 0);
    CHECK(contains(r.error, needle));
    CHECK(r.formal_assets_present == 0);
  };
  refused(render_import_batch_dual_text_thread_batch(
              {serial, serial}, {1, 2}),
          "WORKERS_1_4_REQUIRED");
  refused(render_import_batch_dual_text_thread_batch(
              {serial}, {1, 4}),
          "WORKERS_1_4_REQUIRED");
  refused(render_import_batch_dual_text_thread_batch(
              {serial, make_report(false, false, 1)}, {1, 4}),
          "FORMAL_ASSETS_PRESENT:run=1:workers=4");
  refused(render_import_batch_dual_text_thread_batch(
              {make_report(false, false, 2), serial}, {1, 4}),
          "FORMAL_ASSETS_PRESENT:run=0:workers=1");
}

}  // namespace

int main() {
  test_m9_rotate_encode();
  test_m9_rotate_refusals();
  test_m10_chain();
  test_m10_chain_refusals();
  test_aicl_marker_poll_sequence();
  test_aicl_marker_poll_refusals();
  test_m11_dual_text_thread_batch();
  test_m11_dual_text_thread_batch_refusals();
  std::printf(
      "advance29 checks=%d failures=%d "
      "formal_assets_present=0 a3_online_authorized=false "
      "real_gpu=NOT_VERIFIED\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
