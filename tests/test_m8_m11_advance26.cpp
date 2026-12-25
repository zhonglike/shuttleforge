// M8-M11 advance twenty-sixth-cut tests (2026-12-26):
// M9 camera fresh per-frame re-render encode spot
// check (fresh claim + disclosure tokens mandatory,
// derived frames named refusal, complexity mean/peak/
// min/pairs shape gates, 240 full path delegates to
// the advance25 camera verdict, 120 reduced path
// disclosed with mandatory reason, tight
// guarantees_window_cap=false, legacy red 3031632
// retained; observations here are labelled replays --
// the REAL fresh re-render + ffmpeg strict-VBV encode
// is tools/m9_camera_fresh_rerender_demo.cpp driven
// by the evidence run), M10 SVG batch multi-document
// tamper localization recovery (5 documents, middle
// document tampered, named HASH_MISMATCH refusal,
// per-document audit proving exactly one mismatch
// with id/file/path/index position, neighbours
// unaffected, restore byte-exact, verify hash
// identical; single-document / unknown-id refusals
// before any write), AICL Enter-expand + poll-heal-
// prune snapshot sequence assertion (broken ->
// Enter-expanded -> healed-pruned steps asserted
// with hash recompute, expanded blocks, focus,
// needles, prune events naming every disappearance;
// unnamed vanish / forged hash / ai_policy widened /
// collapse-only named refusals; real .aicl wiring is
// tools/aicl_panel_enter_poll_sequence_demo.cpp),
// M11 verdict+progress+determinism three-section
// fixed-width report (section order, every line
// exactly width, formal_assets_present=0 footer last
// line, per-worker canonical hash table, differing
// run renders deterministic=false with first diff
// named, nonzero formal / width / worker-shape
// named refusals with no text; real std::thread
// batch is tools/m11_verdict_progress_determinism_
// report_demo.cpp). Self-contained main (single TU,
// no Catch). CPU software layer only; real GPU /
// hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance26.cpp -pthread -o /tmp/t26
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance26.h"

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
  std::size_t file_count() const {
    std::error_code ec;
    if (!fs::exists(dir, ec)) return 0;
    std::size_t n = 0;
    for (const auto& e : fs::directory_iterator(dir)) {
      (void)e;
      ++n;
    }
    return n;
  }
};

// ---- M9 fresh re-render spot check ----
VbvCameraFreshRerenderInput fresh_input() {
  VbvCameraFreshRerenderInput in;
  // Labelled replay of the advance16 same-frames
  // tight encode numbers (window/PSNR/avg) with
  // complexity endpoints from that run's finalize
  // (min 3.4511, peak 6.9179); the mean here is a
  // synthetic shape value between them, not a
  // measured claim -- this cut's measured fresh
  // numbers ride the demo evidence.
  in.obs = AutoEncodeObservation{2'829'760, 35.10,
                                 2'490'862, 240, 640, 360};
  in.complexity_mean = 4.9000;
  in.complexity_peak = 6.9179;
  in.complexity_min = 3.4511;
  in.complexity_pairs = 239;
  in.fresh_per_frame_rerender = true;
  in.derived_frames = false;
  in.renderer_label =
      "tri Vulkan shader llvmpipe software U_TIME camera";
  in.frame_source_label =
      "fresh per-frame true re-render tri Vulkan "
      "llvmpipe U_TIME camera, NOT derived frames";
  return in;
}

void test_m9_fresh_full_and_reduced() {
  const VbvCameraFreshRerenderSpotCheck v =
      verify_vbv_regression_camera_fresh_rerender_spotcheck(
          fresh_input());
  CHECK(v.ok());
  CHECK(v.held);
  CHECK(!v.reduced_frames);
  CHECK(v.frames == 240);
  CHECK(v.fresh_per_frame_rerender);
  CHECK(!v.derived_frames);
  CHECK(!v.guarantees_window_cap);
  CHECK((v.camera.ok() && v.camera.held));
  CHECK(!v.camera.guarantees_window_cap);
  CHECK(v.legacy_failure_window_bps == 3'031'632);
  CHECK(!v.legacy_held);
  CHECK(v.legacy_retained);
  CHECK(any_contains(v.lines, "M9_CAMERA_SPOTCHECK case="
                              "camera_motion_tight"));
  CHECK(any_contains(v.lines, "M9_CAMERA_FRESH_RERENDER "));
  CHECK(any_contains(v.lines,
                     "fresh_per_frame_rerender=true"));
  CHECK(any_contains(v.lines, "derived_frames=false"));
  CHECK(any_contains(v.lines, "reduced_frames=false"));
  CHECK(any_contains(v.lines, "complexity_mean=4.9000"));
  CHECK(any_contains(v.lines, "complexity_peak=6.9179"));
  CHECK(any_contains(v.lines, "complexity_min=3.4511"));
  CHECK(any_contains(v.lines, "complexity_pairs=239"));
  CHECK(any_contains(v.lines, "peak_mean_ratio=1.4118"));
  CHECK(any_contains(v.lines,
                     "M9_CAMERA_FRESH_RERENDER_VERDICT"));
  CHECK(any_contains(v.lines, "window_margin_bps=170240"));
  CHECK(any_contains(v.lines, "guarantees_window_cap=false"));
  CHECK(any_contains(v.lines,
                     "legacy_failure_window_bps=3031632"));
  CHECK(any_contains(v.lines, "legacy_retained=true"));
  CHECK(any_contains(v.lines, "hardware_encode=NOT_VERIFIED"));
  CHECK(any_contains(v.lines, "real_gpu=NOT_VERIFIED"));
  for (const std::string& line : v.lines)
    std::printf("%s\n", line.c_str());
  const VbvCameraFreshRerenderSpotCheck v2 =
      verify_vbv_regression_camera_fresh_rerender_spotcheck(
          fresh_input());
  CHECK((v2.ok() && v2.hash == v.hash && v2.lines == v.lines));

  // Over-cap window: held=false verdict with lines,
  // guarantee flag and legacy red untouched.
  VbvCameraFreshRerenderInput over = fresh_input();
  over.obs.measured_worst_window_bps = 3'031'632;
  const VbvCameraFreshRerenderSpotCheck over_v =
      verify_vbv_regression_camera_fresh_rerender_spotcheck(
          over);
  CHECK(over_v.ok());
  CHECK(!over_v.held);
  CHECK(!over_v.guarantees_window_cap);
  CHECK(any_contains(over_v.lines, "window_margin_bps=-31632"));
  CHECK(any_contains(over_v.lines, "MEASURED_OVER_CAP"));
  CHECK(over_v.hash != v.hash);

  // Reduced 120-frame path: disclosed, judged against
  // the same case, camera sub-verdict stays empty.
  VbvCameraFreshRerenderInput reduced = fresh_input();
  reduced.obs.frames = 120;
  reduced.complexity_pairs = 119;
  reduced.reduced_reason =
      "llvmpipe segmented render budget, memory tight";
  const VbvCameraFreshRerenderSpotCheck r =
      verify_vbv_regression_camera_fresh_rerender_spotcheck(
          reduced);
  CHECK(r.ok());
  CHECK(r.reduced_frames);
  CHECK(r.frames == 120);
  CHECK(r.held);
  CHECK(!r.guarantees_window_cap);
  CHECK(r.camera.lines.empty());
  CHECK(any_contains(r.lines, "M9_CAMERA_FRESH_REDUCED "));
  CHECK(any_contains(r.lines, "full_case_frames=240"));
  CHECK(any_contains(r.lines, "reduced=true"));
  CHECK(any_contains(r.lines, "reduced_reason=\"llvmpipe"));
  CHECK(any_contains(r.lines, "reduced_frames=true"));
  CHECK(any_contains(r.lines, "complexity_pairs=119"));
  // Reduced over-cap also held=false, never softened.
  reduced.obs.measured_worst_window_bps = 3'100'000;
  const VbvCameraFreshRerenderSpotCheck r_over =
      verify_vbv_regression_camera_fresh_rerender_spotcheck(
          reduced);
  CHECK((r_over.ok() && !r_over.held));
  CHECK(any_contains(r_over.lines, "MEASURED_OVER_CAP"));
}

void test_m9_fresh_refusals() {
  auto refused = [](const VbvCameraFreshRerenderInput& in,
                    const char* needle) {
    const VbvCameraFreshRerenderSpotCheck v =
        verify_vbv_regression_camera_fresh_rerender_spotcheck(
            in);
    CHECK(!v.ok());
    CHECK(v.lines.empty());
    CHECK(!v.held);
    CHECK(contains(v.error, needle));
  };
  VbvCameraFreshRerenderInput in = fresh_input();
  in.derived_frames = true;
  refused(in, "DERIVED_FRAMES_REFUSED");
  in = fresh_input();
  in.fresh_per_frame_rerender = false;
  refused(in, "NOT_CLAIMED");
  in = fresh_input();
  in.frame_source_label =
      "derived frames decoded from advance13 camera mp4";
  refused(in, "FRAME_SOURCE_LABEL_NOT_FRESH_DISCLOSED");
  in = fresh_input();
  in.frame_source_label =
      "fresh per-frame true re-render, trust me";
  refused(in, "FRAME_SOURCE_LABEL_NOT_FRESH_DISCLOSED");
  in = fresh_input();
  in.renderer_label.clear();
  refused(in, "M9_CAMERA_FRESH_RENDERER_EMPTY");
  in = fresh_input();
  in.obs.width = 1280;
  in.obs.height = 720;
  refused(in, "SHAPE_UNEXPECTED:size=1280x720");
  in = fresh_input();
  in.obs.frames = 239;
  in.complexity_pairs = 238;
  refused(in, "FRAME_COUNT_UNEXPECTED:frames=239");
  in = fresh_input();
  in.obs.frames = 120;
  in.complexity_pairs = 119;
  refused(in, "REDUCED_REASON_MISSING");
  in = fresh_input();
  in.reduced_reason = "not actually reduced";
  refused(in, "REDUCED_REASON_UNEXPECTED");
  in = fresh_input();
  in.complexity_peak = 4.0;  // peak < mean
  refused(in, "COMPLEXITY_SHAPE_INVALID");
  in = fresh_input();
  in.complexity_min = 5.0;  // min > mean
  refused(in, "COMPLEXITY_SHAPE_INVALID");
  in = fresh_input();
  in.complexity_min = 0.0;  // below +0.01 floor
  refused(in, "COMPLEXITY_SHAPE_INVALID");
  in = fresh_input();
  in.complexity_pairs = 240;
  refused(in, "COMPLEXITY_PAIRS_MISMATCH:pairs=240");
}

// ---- M10 tamper localization ----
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
  base.title = std::string("localize batch ") + id;
  AvOffsetSvgBatchItem item;
  item.id = id;
  item.file_name = std::string(id) + ".svg";
  item.document = build_full_film_multitrack_peak_annotated_svg(
      doc_65s(), cfg, 260, base, label);
  return item;
}
std::vector<AvOffsetSvgBatchItem> make_batch_items() {
  return {make_item("drift_plus300", 300.0, "peak-plus300"),
          make_item("drift_minus200", -200.0, "peak-minus200"),
          make_item("drift_zero", 0.0, "peak-zero"),
          make_item("drift_plus150", 150.0, "peak-plus150"),
          make_item("drift_minus75", -75.0, "peak-minus75")};
}

void test_m10_localization_sequence() {
  TempDir tmp("wf_adv26_svg_localize");
  AvOffsetSvgBatchTamperLocalizationConfig cfg;
  cfg.tamper_id = "drift_zero";  // middle of five
  const AvOffsetSvgBatchTamperLocalizationSequence seq =
      run_av_offset_svg_batch_tamper_localization_sequence(
          make_batch_items(), tmp.dir, cfg);
  CHECK(seq.ok());
  CHECK(seq.exported.ok());
  CHECK(seq.clean.ok());
  CHECK(seq.restored.ok());
  CHECK(seq.clean.documents.size() == 5);
  CHECK(seq.restored.hash == seq.clean.hash);
  CHECK(seq.localized_id == "drift_zero");
  CHECK(seq.localized_file == "drift_zero.svg");
  CHECK(seq.localized_path ==
        (tmp.dir / "drift_zero.svg").string());
  CHECK(seq.localized_index_position == 2);
  CHECK(contains(seq.tamper_error,
                 "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:"
                 "drift_zero"));
  const std::vector<std::string> want_stages = {
      "export",       "verify_clean", "document_tamper",
      "verify_refused", "localized",  "document_restore",
      "verify_restored"};
  CHECK(seq.stages == want_stages);
  // Audit: exactly the middle document mismatches,
  // every neighbour matches its index entry.
  CHECK(seq.audit.size() == 5);
  CHECK(seq.mismatched_ids ==
        std::vector<std::string>{"drift_zero"});
  for (std::size_t i = 0; i < seq.audit.size(); ++i) {
    const AvOffsetSvgBatchDocumentAudit& a = seq.audit[i];
    CHECK(a.index_position == static_cast<std::int64_t>(i));
    CHECK(a.path == (tmp.dir / a.file_name).string());
    CHECK(a.actual_bytes == a.expected_bytes);
    if (a.id == "drift_zero") {
      CHECK(!a.matches);
      CHECK(a.actual_hash != a.expected_hash);
    } else {
      CHECK(a.matches);
      CHECK(a.actual_hash == a.expected_hash);
    }
  }
  for (const std::string& line : seq.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(seq.lines,
                     "M10_SVG_BATCH_LOCALIZE_EXPORT"));
  CHECK(any_contains(seq.lines, "VERIFY_CLEAN"));
  CHECK(any_contains(seq.lines, "TAMPER_REFUSED id=drift_zero"));
  CHECK(any_contains(seq.lines,
                     "AUDIT id=drift_zero file=drift_zero.svg"));
  CHECK(any_contains(seq.lines, "index_position=2 match=false"));
  CHECK(any_contains(seq.lines,
                     "AUDIT id=drift_plus300"));
  CHECK(any_contains(seq.lines, "match=true"));
  CHECK(any_contains(seq.lines, "LOCALIZE_RESTORED"));
  CHECK(any_contains(seq.lines, "localized_id=drift_zero"));
  CHECK(any_contains(seq.lines,
                     "localized_file=drift_zero.svg"));
  CHECK(any_contains(seq.lines, "mismatched=1 unaffected=4"));
  CHECK(any_contains(
      seq.lines,
      "stages=export,verify_clean,document_tamper,"
      "verify_refused,localized,document_restore,"
      "verify_restored"));
  CHECK(any_contains(seq.lines,
                     "peak_bucket_index_rederived=false"));
  CHECK(any_contains(seq.lines, "real_gpu=NOT_VERIFIED"));
  // Index untouched, restored batch verifies clean
  // standalone with the identical hash.
  CHECK(tmp.file_count() == 6);
  std::ifstream index_in(tmp.dir / "index.json",
                         std::ios::binary);
  std::stringstream ss;
  ss << index_in.rdbuf();
  CHECK(ss.str() == seq.exported.index_json);
  const AvOffsetSvgBatchVerification standalone =
      verify_av_offset_svg_batch(tmp.dir);
  CHECK(standalone.ok());
  CHECK(standalone.hash == seq.clean.hash);
  // Second sequence into the same directory refuses
  // at export, batch intact.
  const AvOffsetSvgBatchTamperLocalizationSequence again =
      run_av_offset_svg_batch_tamper_localization_sequence(
          make_batch_items(), tmp.dir, cfg);
  CHECK((!again.ok() && again.lines.empty()));
  CHECK(contains(again.error, "EXPORT_REFUSED"));
  CHECK(contains(again.error, "TARGET_EXISTS"));
  CHECK(verify_av_offset_svg_batch(tmp.dir).ok());
}

void test_m10_localization_refusals() {
  // Single document: localization among neighbours is
  // meaningless, refused before any write.
  TempDir single("wf_adv26_svg_localize_single");
  AvOffsetSvgBatchTamperLocalizationConfig cfg;
  cfg.tamper_id = "drift_plus300";
  const AvOffsetSvgBatchTamperLocalizationSequence one =
      run_av_offset_svg_batch_tamper_localization_sequence(
          {make_item("drift_plus300", 300.0, "peak-plus300")},
          single.dir, cfg);
  CHECK((!one.ok() && one.lines.empty()));
  CHECK(contains(one.error,
                 "MULTI_DOCUMENT_REQUIRED:documents=1"));
  CHECK(single.file_count() == 0);
  CHECK(!fs::exists(single.dir));
  // Unknown tamper id: refusal before any write, the
  // known set is named.
  TempDir tmp("wf_adv26_svg_localize_unknown");
  cfg.tamper_id = "drift_nope";
  const AvOffsetSvgBatchTamperLocalizationSequence seq =
      run_av_offset_svg_batch_tamper_localization_sequence(
          make_batch_items(), tmp.dir, cfg);
  CHECK((!seq.ok() && seq.lines.empty()));
  CHECK(contains(seq.error, "TAMPER_ID_UNKNOWN:drift_nope"));
  CHECK(contains(seq.error,
                 "known=drift_plus300,drift_minus200,"
                 "drift_zero,drift_plus150,drift_minus75"));
  CHECK(seq.stages.empty());
  CHECK(tmp.file_count() == 0);
  // Index name disagreement between export and verify.
  cfg.tamper_id = "drift_zero";
  cfg.verify_cfg.index_file_name = "other.json";
  const AvOffsetSvgBatchTamperLocalizationSequence mismatch =
      run_av_offset_svg_batch_tamper_localization_sequence(
          make_batch_items(), tmp.dir, cfg);
  CHECK(!mismatch.ok());
  CHECK(contains(mismatch.error, "INDEX_NAME_MISMATCH"));
  CHECK(tmp.file_count() == 0);
  // Two-document minimum holds end to end, tamper on
  // the last entry.
  TempDir two("wf_adv26_svg_localize_two");
  AvOffsetSvgBatchTamperLocalizationConfig two_cfg;
  two_cfg.tamper_id = "drift_minus200";
  const AvOffsetSvgBatchTamperLocalizationSequence two_seq =
      run_av_offset_svg_batch_tamper_localization_sequence(
          {make_item("drift_plus300", 300.0, "peak-plus300"),
           make_item("drift_minus200", -200.0,
                     "peak-minus200")},
          two.dir, two_cfg);
  CHECK(two_seq.ok());
  CHECK(two_seq.audit.size() == 2);
  CHECK(two_seq.localized_index_position == 1);
  CHECK(two_seq.mismatched_ids ==
        std::vector<std::string>{"drift_minus200"});
  CHECK(two_seq.restored.hash == two_seq.clean.hash);
}

// ---- AICL Enter + poll sequence ----
std::vector<AiclPanelRow> detail_rows() {
  std::vector<AiclPanelRow> rows;
  AiclPanelRow core;
  core.id = "pkg:core-lib";
  core.kind = AiclPanelRowKind::Package;
  core.title = "core-lib";
  core.status = "ALL_LOADED";
  core.status_class = AiclPanelStatusClass::Ok;
  core.detail = "loaded=2/2 failed=0 skipped=0 rolled_back=0";
  rows.push_back(core);
  AiclPanelRow game;
  game.id = "pkg:game";
  game.kind = AiclPanelRowKind::Package;
  game.title = "game";
  game.status = "PARTIAL";
  game.status_class = AiclPanelStatusClass::Warn;
  game.detail = "loaded=1/2 failed=1 skipped=0 rolled_back=1";
  game.error = "hud.aicl:2:5 E_PARSE declaration needs a name";
  game.jump = aicl_parse_error_jump(game.error);
  rows.push_back(game);
  AiclPanelRow hud;
  hud.id = "script:hud";
  hud.kind = AiclPanelRowKind::Script;
  hud.title = "hud";
  hud.status = "AICL_HOT_RELOAD_ROLLED_BACK";
  hud.status_class = AiclPanelStatusClass::Warn;
  hud.detail = "/tmp/wf/hud.aicl v1 active";
  hud.error =
      "AICL_HOT_RELOAD_ROLLED_BACK: E_PARSE declaration "
      "needs a name";
  hud.jump = aicl_parse_error_jump(hud.error, "/tmp/wf/hud.aicl");
  rows.push_back(hud);
  return rows;
}
std::vector<AiclPanelErrorDetailInput> detail_inputs() {
  return {{"script:hud", "ACTIVE_VERSION_KEPT", 1,
           "/tmp/wf/hud.aicl"},
          {"pkg:game", "NOT_APPLICABLE", -1, ""}};
}

// Drive the real toggle model: broken rows seeded ->
// Enter expands hud + game -> poll with healed rows
// prunes both. Returns the three recorded steps.
std::vector<AiclPanelEnterPollSnapshotStep>
record_sequence() {
  const std::vector<AiclPanelRow> rows = detail_rows();
  AiclPanelErrorDetailToggle toggle;
  AiclPanelPollDiffer differ;
  differ.poll(rows);
  toggle.reset(rows, "script:hud", "script:hud", 2,
               detail_inputs());
  std::vector<AiclPanelEnterPollSnapshotStep> steps;
  AiclPanelEnterPollSnapshotStep broken;
  broken.label = "broken-unexpanded";
  broken.snapshot = toggle.render();
  broken.check_focus = true;
  broken.expected_focused_id = "script:hud";
  broken.expected_text_needles = {"expanded=0"};
  broken.forbidden_text_needles = {"ERROR DETAIL"};
  steps.push_back(broken);

  std::vector<std::string> expand_events;
  const AiclPanelEnterToggleResult e1 =
      toggle.handle_key_name("Enter");
  expand_events.insert(expand_events.end(), e1.events.begin(),
                       e1.events.end());
  toggle.handle_key_name("ArrowUp");
  const AiclPanelEnterToggleResult e2 =
      toggle.handle_key_name("Enter");
  expand_events.insert(expand_events.end(), e2.events.begin(),
                       e2.events.end());
  toggle.handle_key_name("ArrowDown");
  AiclPanelEnterPollSnapshotStep expanded;
  expanded.label = "enter-expanded";
  expanded.snapshot = toggle.render();
  expanded.events = expand_events;
  expanded.expected_expanded_ids = {"pkg:game", "script:hud"};
  expanded.check_focus = true;
  expanded.expected_focused_id = "script:hud";
  expanded.expected_text_needles = {
      "error_code=E_PARSE",
      "rollback_state=ACTIVE_VERSION_KEPT",
      "active_version=1", "expanded=2",
      "ai_policy_widened=false"};
  steps.push_back(expanded);

  std::vector<AiclPanelRow> healed = rows;
  healed[1].status = "ALL_LOADED";
  healed[1].status_class = AiclPanelStatusClass::Ok;
  healed[1].detail = "loaded=2/2 failed=0 skipped=0";
  healed[1].error.clear();
  healed[1].jump = AiclErrorJump{};
  healed[2].status = "AICL_HOT_RELOAD_OK";
  healed[2].status_class = AiclPanelStatusClass::Ok;
  healed[2].detail = "/tmp/wf/hud.aicl v2 active";
  healed[2].error.clear();
  healed[2].jump = AiclErrorJump{};
  const AiclPanelPollDiff diff = differ.poll(healed);
  const AiclPanelEnterToggleResult applied =
      toggle.apply(diff, healed, {});
  AiclPanelEnterPollSnapshotStep healed_step;
  healed_step.label = "healed-pruned";
  healed_step.snapshot = toggle.render();
  healed_step.events = applied.events;
  healed_step.check_focus = true;
  healed_step.expected_focused_id = "script:hud";
  healed_step.expected_text_needles = {"expanded=0"};
  healed_step.forbidden_text_needles = {"ERROR DETAIL"};
  steps.push_back(healed_step);
  return steps;
}

void test_aicl_enter_poll_sequence() {
  const std::vector<AiclPanelEnterPollSnapshotStep> steps =
      record_sequence();
  CHECK(steps.size() == 3);
  CHECK(steps[0].snapshot.ok());
  CHECK(steps[1].snapshot.expanded_count == 2);
  CHECK(steps[2].snapshot.expanded_count == 0);
  CHECK(any_contains(steps[2].events,
                     "ENTER_TOGGLE_PRUNED:pkg:game"));
  CHECK(any_contains(steps[2].events,
                     "ENTER_TOGGLE_PRUNED:script:hud"));
  CHECK(any_contains(steps[2].events, "row_healed"));
  const AiclPanelEnterPollSnapshotSequence seq =
      verify_aicl_panel_enter_poll_snapshot_sequence(steps);
  CHECK(seq.ok());
  CHECK(seq.step_count == 3);
  CHECK(seq.expanded_counts ==
        (std::vector<std::int64_t>{0, 2, 0}));
  CHECK(seq.snapshot_hashes.size() == 3);
  CHECK(seq.pruned_ids.size() == 2);
  CHECK(!seq.ai_policy_widened);
  CHECK(!seq.a3_online_authorized);
  CHECK(seq.lines.size() == 4);
  for (const std::string& line : seq.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(seq.lines, "label=broken-unexpanded"));
  CHECK(any_contains(seq.lines, "label=enter-expanded"));
  CHECK(any_contains(seq.lines,
                     "expanded_ids=pkg:game,script:hud"));
  CHECK(any_contains(seq.lines, "label=healed-pruned"));
  CHECK(any_contains(seq.lines, "AICL_PANEL_ENTER_POLL_"
                                "SEQUENCE steps=3"));
  CHECK(any_contains(seq.lines, "final_expanded=0"));
  CHECK(any_contains(seq.lines, "ai_policy_widened=false"));
  CHECK(any_contains(seq.lines, "a3_online_authorized=false"));
  const AiclPanelEnterPollSnapshotSequence again =
      verify_aicl_panel_enter_poll_snapshot_sequence(steps);
  CHECK((again.ok() && again.hash == seq.hash &&
        again.lines == seq.lines));
}

void test_aicl_enter_poll_sequence_refusals() {
  const std::vector<AiclPanelEnterPollSnapshotStep> good =
      record_sequence();
  auto refused =
      [](const std::vector<AiclPanelEnterPollSnapshotStep>&
             steps,
         const char* needle) {
        const AiclPanelEnterPollSnapshotSequence seq =
            verify_aicl_panel_enter_poll_snapshot_sequence(
                steps);
        CHECK(!seq.ok());
        CHECK(seq.lines.empty());
        CHECK(contains(seq.error, needle));
        CHECK(!seq.ai_policy_widened);
        CHECK(!seq.a3_online_authorized);
      };
  refused({good[0], good[2]}, "TOO_SHORT:steps=2");
  {
    auto steps = good;
    steps[0].expected_expanded_ids = {"script:hud"};
    refused(steps, "FIRST_STEP_EXPANDED");
  }
  {
    auto steps = good;
    steps[2].expected_expanded_ids = {"script:hud"};
    refused(steps, "LAST_STEP_NOT_HEALED");
  }
  {
    auto steps = good;
    steps[1].expected_expanded_ids.clear();
    steps[1].snapshot.expanded_count = 0;
    refused(steps, "NEVER_EXPANDED");
  }
  {
    // Prune events stripped: expansions vanish unnamed.
    auto steps = good;
    steps[2].events.clear();
    refused(steps, "EXPANSION_VANISHED_UNNAMED");
    CHECK(contains(
        verify_aicl_panel_enter_poll_snapshot_sequence(steps)
            .error,
        "ENTER_TOGGLE_PRUNED:pkg:game"));
  }
  {
    // Collapse-only healing is not the poll path.
    auto steps = good;
    steps[2].events = {"ENTER_COLLAPSE:pkg:game",
                       "ENTER_COLLAPSE:script:hud"};
    refused(steps, "NO_POLL_PRUNE");
  }
  {
    auto steps = good;
    steps[1].snapshot.hash ^= 1;
    refused(steps, "SNAPSHOT_HASH_MISMATCH");
  }
  {
    auto steps = good;
    steps[1].snapshot.ai_policy_widened = true;
    refused(steps, "AI_POLICY_WIDENED");
  }
  {
    auto steps = good;
    steps[1].expected_text_needles.push_back("NO_SUCH_NEEDLE");
    refused(steps, "TEXT_NEEDLE_MISSING");
  }
  {
    auto steps = good;
    steps[2].forbidden_text_needles = {"expanded=0"};
    refused(steps, "TEXT_NEEDLE_FORBIDDEN");
  }
  {
    auto steps = good;
    steps[1].expected_focused_id = "pkg:game";
    refused(steps, "FOCUS");
  }
  {
    auto steps = good;
    steps[1].label = steps[0].label;
    refused(steps, "LABEL_DUPLICATE");
  }
  {
    auto steps = good;
    steps[1].expected_expanded_ids = {"pkg:game", "pkg:game"};
    refused(steps, "EXPECTED_EXPANDED_DUPLICATE");
  }
  {
    auto steps = good;
    steps[1].expected_expanded_ids = {"pkg:game",
                                      "script:menu"};
    refused(steps, "EXPANDED_BLOCK_MISSING");
  }
}

// ---- M11 three-section report ----
ImportBatchProgressReport make_report(bool item0_failed = false,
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
  for (int i = 0; i < 8; ++i) {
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
    e.completed = i + 1;
    e.total = 8;
    e.fraction = static_cast<double>(i + 1) / 8.0;
    e.detail = is_failed ? "toy failure " + id : "ok";
    report.events.push_back(e);
  }
  report.event_kind_counts["QUEUED"] = 8;
  report.event_kind_counts["DONE"] = done;
  report.event_kind_counts["FAILED"] = failed;
  return report;
}

void test_m11_three_section_report() {
  const ImportBatchProgressReport serial = make_report();
  const ImportBatchVerdictProgressDeterminismReport report =
      render_import_batch_verdict_progress_determinism_report(
          {serial, serial}, {1, 4});
  CHECK(report.ok());
  CHECK(report.deterministic);
  CHECK(report.hashes_equal);
  CHECK(report.run_count == 2);
  CHECK(report.worker_counts ==
        (std::vector<int>{1, 4}));
  CHECK(report.canonical_hashes.size() == 2);
  CHECK(report.canonical_hashes[0] ==
        report.canonical_hashes[1]);
  CHECK(report.canonical_hash == report.canonical_hashes[0]);
  CHECK(report.canonical_hash != 0);
  CHECK(report.width == 100);
  CHECK(report.formal_assets_present == 0);
  CHECK(report.console.ok());
  const std::vector<std::string> lines =
      split_lines(report.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        report.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  CHECK(contains(lines.front(),
                 "M11 VERDICT+PROGRESS+DETERMINISM REPORT"));
  CHECK(contains(lines.front(), "workers=1,4"));
  // Section order: verdict, then progress, then
  // determinism, footer last.
  auto find_line = [&lines](const char* needle) {
    for (std::size_t i = 0; i < lines.size(); ++i)
      if (contains(lines[i], needle))
        return static_cast<std::int64_t>(i);
    return std::int64_t{-1};
  };
  const std::int64_t verdict_at = find_line("[1/3 VERDICT]");
  const std::int64_t progress_at = find_line("[2/3 PROGRESS]");
  const std::int64_t determ_at = find_line("[3/3 DETERMINISM]");
  CHECK(verdict_at > 0);
  CHECK(progress_at > verdict_at);
  CHECK(determ_at > progress_at);
  CHECK(contains(report.text,
                 "VERDICT deterministic=true workers=1,4"));
  CHECK(contains(report.text, "RUN 0 workers=1 PROGRESS"));
  CHECK(contains(report.text, "RUN 1 workers=4 PROGRESS"));
  CHECK(contains(report.text, "live_order=true"));
  CHECK(contains(report.text, "DONE=6"));
  CHECK(contains(report.text, "FAILED=2"));
  CHECK(contains(report.text, "workers=1 canonical_hash="));
  CHECK(contains(report.text, "workers=4 canonical_hash="));
  CHECK(contains(report.text, "hashes_equal=true"));
  CHECK(contains(report.text, "first_diff=none"));
  CHECK(lines.back().rfind("formal_assets_present=0 ", 0) ==
        0);
  CHECK(contains(lines.back(), "deterministic=true"));
  CHECK(contains(lines.back(), "hashes_equal=true"));
  CHECK(contains(lines.back(),
                 "live_order_excluded_from_verdict=true"));
  CHECK(report.lines.size() == 1);
  CHECK(any_contains(report.lines,
                     "M11_VERDICT_PROGRESS_DETERMINISM_"
                     "REPORT runs=2"));
  CHECK(any_contains(report.lines,
                     "formal_assets_present=0"));
  std::printf("M11_REPORT_BEGIN\n%sM11_REPORT_END\n",
              report.text.c_str());
  const ImportBatchVerdictProgressDeterminismReport again =
      render_import_batch_verdict_progress_determinism_report(
          {serial, serial}, {1, 4});
  CHECK((again.ok() && again.hash == report.hash &&
        again.text == report.text));

  // Partial progress checkpoint, labelled partial in
  // the progress section; determinism unaffected.
  ImportBatchVerdictProgressDeterminismReportConfig partial_cfg;
  partial_cfg.snapshot_event_count = 8;
  const ImportBatchVerdictProgressDeterminismReport partial =
      render_import_batch_verdict_progress_determinism_report(
          {serial, serial}, {1, 4}, partial_cfg);
  CHECK(partial.ok());
  CHECK(partial.snapshot_partial);
  CHECK(partial.deterministic);
  CHECK(partial.hashes_equal);
  CHECK(contains(partial.text, "PARTIAL events=8/16"));
  CHECK(split_lines(partial.text).back().rfind(
            "formal_assets_present=0 ", 0) == 0);

  // Differing run: report renders deterministic=false
  // with the first differing worker named, footer
  // included, never softened into a refusal.
  const ImportBatchProgressReport mutated = make_report(true);
  const ImportBatchVerdictProgressDeterminismReport diff =
      render_import_batch_verdict_progress_determinism_report(
          {serial, mutated}, {1, 4});
  CHECK(diff.ok());
  CHECK(!diff.deterministic);
  CHECK(!diff.hashes_equal);
  CHECK(diff.canonical_hashes[0] != diff.canonical_hashes[1]);
  CHECK(contains(diff.text, "VERDICT deterministic=false"));
  CHECK(contains(diff.text, "hashes_equal=false"));
  CHECK(contains(diff.text, "first_diff_index=1"));
  CHECK(contains(diff.text, "first_diff_workers=4"));
  CHECK(contains(split_lines(diff.text).back(),
                 "deterministic=false"));

  // Narrow-but-valid width end to end.
  ImportBatchVerdictProgressDeterminismReportConfig narrow_cfg;
  narrow_cfg.width = 64;
  const ImportBatchVerdictProgressDeterminismReport narrow =
      render_import_batch_verdict_progress_determinism_report(
          {serial, serial}, {1, 4}, narrow_cfg);
  CHECK(narrow.ok());
  for (const std::string& line : split_lines(narrow.text))
    CHECK(line.size() == 64);
  CHECK(split_lines(narrow.text).back().rfind(
            "formal_assets_present=0", 0) == 0);
  CHECK(contains(narrow.text, "[3/3 DETERMINISM]"));
}

void test_m11_three_section_report_refusals() {
  const ImportBatchProgressReport serial = make_report();
  // Formal report: refused by the merge gate, named
  // through the report layer, no text.
  const ImportBatchProgressReport formal = make_report(false, 1);
  const ImportBatchVerdictProgressDeterminismReport formal_r =
      render_import_batch_verdict_progress_determinism_report(
          {serial, formal}, {1, 4});
  CHECK((!formal_r.ok() && formal_r.text.empty()));
  CHECK(formal_r.lines.empty());
  CHECK(contains(formal_r.error, "MERGED_REFUSED"));
  CHECK(contains(formal_r.error, "FORMAL_ASSETS_PRESENT"));

  const ImportBatchVerdictProgressMerged merged =
      render_import_batch_verdict_progress_merged(
          {serial, serial}, {1, 4});
  CHECK(merged.ok());
  // Forged nonzero formal at each layer refuses by
  // name through the advance25 console gate.
  ImportBatchVerdictProgressMerged forged = merged;
  forged.formal_assets_present = 1;
  const ImportBatchVerdictProgressDeterminismReport f1 =
      render_import_batch_verdict_progress_determinism_report(
          forged, {1, 4});
  CHECK((!f1.ok() && f1.text.empty()));
  CHECK(contains(f1.error, "CONSOLE_REFUSED"));
  CHECK(contains(f1.error,
                 "FORMAL_ASSETS_PRESENT:merged=1:expected=0"));
  forged = merged;
  forged.progress_snapshots[1].formal_assets_present = 2;
  CHECK(contains(
      render_import_batch_verdict_progress_determinism_report(
          forged, {1, 4})
          .error,
      "FORMAL_ASSETS_PRESENT:progress_run=1=2:expected=0"));
  forged = merged;
  forged.verdict_render.verdict.summaries[1]
      .formal_assets_present = 3;
  const ImportBatchVerdictProgressDeterminismReport f3 =
      render_import_batch_verdict_progress_determinism_report(
          forged, {1, 4});
  CHECK((!f3.ok() && f3.text.empty()));
  CHECK(contains(f3.error, "FORMAL_ASSETS_PRESENT"));
  // Worker shape disagreement refuses by name.
  const ImportBatchVerdictProgressDeterminismReport shape_r =
      render_import_batch_verdict_progress_determinism_report(
          merged, {1});
  CHECK((!shape_r.ok() && shape_r.text.empty()));
  CHECK(contains(shape_r.error, "WORKER_SHAPE_MISMATCH"));
  const ImportBatchVerdictProgressDeterminismReport shape2 =
      render_import_batch_verdict_progress_determinism_report(
          merged, {1, 2});
  CHECK(!shape2.ok());
  CHECK(contains(shape2.error, "WORKER_SHAPE_MISMATCH"));
  // Width disagreement refuses instead of truncating.
  ImportBatchVerdictProgressDeterminismReportConfig cfg;
  cfg.width = 64;
  const ImportBatchVerdictProgressDeterminismReport width_r =
      render_import_batch_verdict_progress_determinism_report(
          merged, {1, 4}, cfg);
  CHECK((!width_r.ok() && width_r.text.empty()));
  CHECK(contains(width_r.error, "WIDTH_MISMATCH"));
  cfg.width = 63;
  CHECK(contains(
      render_import_batch_verdict_progress_determinism_report(
          merged, {1, 4}, cfg)
          .error,
      "WIDTH_INVALID:63"));
}

}  // namespace

int main() {
  test_m9_fresh_full_and_reduced();
  test_m9_fresh_refusals();
  test_m10_localization_sequence();
  test_m10_localization_refusals();
  test_aicl_enter_poll_sequence();
  test_aicl_enter_poll_sequence_refusals();
  test_m11_three_section_report();
  test_m11_three_section_report_refusals();
  std::printf("advance26 checks=%d failures=%d\n", g_checks,
              g_failures);
  if (g_failures == 0)
    std::printf("ADVANCE26_TESTS_OK\n");
  return g_failures == 0 ? 0 : 1;
}
