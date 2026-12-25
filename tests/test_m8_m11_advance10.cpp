// M8-M11 advance tenth-cut tests (2026-12-25): M9 VBV
// profile window bound, M10 vsync present pacing over
// the SequencerClock schedule, AICL batch package
// loading (fake loader + one real .aicl end-to-end
// through AiclHotReloader), M11 asset import pipeline
// (glTF task -> licence gate -> LOD job queue). CPU
// software layer only; real GPU / vsync / hardware
// encode NOT_VERIFIED, carrier 0/4, template 0/7,
// READY NONE, formal_assets=0 -- every asset fixture
// here is synthetic/toy and never registers as formal
// on the Diamond Beach requirement list.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "weftforge/framework/aicl_hot_reload.h"
#include "weftforge/framework/aicl_package.h"
#include "weftforge/render/m8_m11_advance10.h"

using namespace wf::framework;
using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

struct TempDir {
  fs::path dir;
  explicit TempDir(const std::string& name) {
    dir = fs::temp_directory_path() / name;
    fs::remove_all(dir);
    fs::create_directories(dir);
  }
  ~TempDir() {
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  std::string write(const std::string& name,
                    const std::string& bytes) const {
    const fs::path p = dir / name;
    fs::create_directories(p.parent_path());
    std::ofstream out(p, std::ios::binary);
    out << bytes;
    out.close();
    return p.string();
  }
  std::string path(const std::string& name) const {
    return (dir / name).string();
  }
};

// ---- AICL batch fakes ----------------------------------
// Content-addressed fake loader: fails scripts whose
// content contains "BAD", reports the real SHA-256 of
// the content it "loaded", records load/unload order.
struct FakeBatchLoader {
  std::map<std::string, std::string> contents;  // path->bytes
  std::set<std::string> loaded;
  std::vector<std::string> load_log;
  std::vector<std::string> unload_log;
  std::set<std::string> unload_fails;
  bool report_hash = true;
  bool corrupt_hash = false;

  AiclBatchLoader loader() {
    AiclBatchLoader l;
    l.load = [this](const AiclBatchScript& s) {
      load_log.push_back(s.path);
      AiclScriptLoadResult r;
      const auto it = contents.find(s.path);
      if (it == contents.end()) {
        r.error = "FAKE_SCRIPT_MISSING:" + s.path;
        return r;
      }
      if (it->second.find("BAD") != std::string::npos) {
        r.error = "FAKE_SCRIPT_BAD:" + s.path;
        return r;
      }
      loaded.insert(s.path);
      if (report_hash)
        r.actual_content_hash =
            corrupt_hash
                ? std::string(64, '0')
                : formal_asset_sha256_hex(it->second);
      return r;
    };
    l.unload = [this](const AiclBatchScript& s) {
      unload_log.push_back(s.path);
      if (unload_fails.count(s.path))
        return std::string("FAKE_UNLOAD_REFUSED:") + s.path;
      loaded.erase(s.path);
      return std::string("");
    };
    return l;
  }
};

AiclPackageManifest make_pkg(
    const std::string& name, const std::string& version,
    const std::vector<std::string>& script_paths,
    const FakeBatchLoader& fake,
    const std::vector<AiclPackageDependency>& deps = {}) {
  AiclPackageManifest m;
  m.name = name;
  m.version = version;
  for (const std::string& p : script_paths)
    m.scripts.push_back(
        {p, formal_asset_sha256_hex(fake.contents.at(p))});
  m.dependencies = deps;
  return m;
}

const AiclBatchScriptResult* find_result(
    const AiclBatchLoadResult& r, const std::string& path) {
  for (const AiclBatchScriptResult& s : r.scripts)
    if (s.path == path) return &s;
  return nullptr;
}

// ---- M11 toy gate fixtures (NOT formal assets) ---------
std::vector<FormalAssetRequirement> toy_requirements() {
  return {{"toy_fixture", "pipeline fixture (not formal)",
           "glb", 1000, 512, 2, AssetLicenceRoute::DownloadCc0,
           true, "REQUIRED_NOT_PRESENT", "test fixture only"},
          {"toy_fixture_b", "pipeline fixture B (not formal)",
           "glb", 1000, 512, 3, AssetLicenceRoute::DownloadCc0,
           true, "REQUIRED_NOT_PRESENT", "test fixture only"}};
}
FormalAssetCandidate toy_candidate(const TempDir& tmp,
                                   const std::string& req,
                                   const std::string& stem,
                                   const std::string& bytes,
                                   int lod_levels) {
  FormalAssetCandidate c;
  c.requirement_id = req;
  c.asset_path = tmp.path(stem + ".glb");
  c.licence_path = tmp.path(stem + ".LICENCE.txt");
  c.declared_sha256_hex = formal_asset_sha256_hex(bytes);
  c.format = "glb";
  c.triangles = 500;
  c.texture_px = 256;
  c.lod_levels = lod_levels;
  c.route = AssetLicenceRoute::DownloadCc0;
  c.synthetic = false;  // toy requirement, not a formal asset
  return c;
}

DissolveDocument single_cut_doc() {
  DissolveDocument doc;
  CameraCut cut;
  cut.at_s = 0.0;
  cut.shot = "saltflat_wide";
  cut.transition = CutTransition::Hard;
  doc.cuts = {cut};
  return doc;
}

}  // namespace

// ============================ M9 ==========================
TEST_CASE("M9 VBV default profile bounds window at cap",
          "[m9][advance10]") {
  const VbvValidation v =
      validate_vbv_profile(vbv_profile_capture_default());
  REQUIRE(v.ok());
  REQUIRE(v.window_bound_bps == 3'000'000);  // 2.4M + 600k
  REQUIRE(v.window_cap_bps == 3'000'000);
  REQUIRE(v.headroom_bps == 0);
  REQUIRE(v.bufsize_seconds == 0.25);
  REQUIRE(std::abs(v.peak_to_average - 1.2) < 1e-12);
  REQUIRE(std::abs(v.avg_frame_bits - 2'000'000.0 / 24.0) <
          1e-6);
  // The 2.7M/300k alternative also fits the bound; it was
  // rejected on measured spend/PSNR, not on the bound.
  VbvProfile alt;
  alt.maxrate_bps = 2'700'000;
  alt.bufsize_bits = 300'000;
  REQUIRE(validate_vbv_profile(alt).ok());
  REQUIRE(validate_vbv_profile(alt).window_bound_bps ==
          3'000'000);
}

TEST_CASE("M9 VBV legacy profile rejected with suggestions",
          "[m9][advance10]") {
  const VbvValidation v =
      validate_vbv_profile(vbv_profile_legacy_capture());
  REQUIRE_FALSE(v.ok());
  REQUIRE(v.window_bound_bps == 3'800'000);  // 3M + 800k
  REQUIRE(v.headroom_bps == -800'000);
  // maxrate already equals the cap: no bufsize fits it,
  // maxrate would have to fall to cap - bufsize = 2.2M.
  REQUIRE(v.suggested_max_bufsize_bits == 0);
  REQUIRE(v.suggested_max_maxrate_bps == 2'200'000);
  REQUIRE(v.error.rfind("VBV_WINDOW_BOUND_EXCEEDS_CAP", 0) ==
          0);
  REQUIRE(v.error.find("bound=3800000") != std::string::npos);
  REQUIRE(v.error.find("suggested_maxrate_max=2200000") !=
          std::string::npos);
  // Applying a suggestion makes the same shape pass.
  VbvProfile fixed = vbv_profile_legacy_capture();
  fixed.maxrate_bps = v.suggested_max_maxrate_bps;
  REQUIRE(validate_vbv_profile(fixed).ok());
}

TEST_CASE("M9 VBV cap defaults to maxrate itself",
          "[m9][advance10]") {
  // window_cap_bps = 0: cap is maxrate, so any positive
  // bucket busts the bound -- the historical misreading
  // this profile shape exists to expose.
  VbvProfile p = vbv_profile_capture_default();
  p.window_cap_bps = 0;
  const VbvValidation v = validate_vbv_profile(p);
  REQUIRE_FALSE(v.ok());
  REQUIRE(v.window_cap_bps == 2'400'000);
  REQUIRE(v.window_bound_bps == 3'000'000);
  REQUIRE(v.suggested_max_bufsize_bits == 0);
  // A roomier explicit cap admits the legacy profile.
  VbvProfile roomy = vbv_profile_legacy_capture();
  roomy.window_cap_bps = 4'000'000;
  REQUIRE(validate_vbv_profile(roomy).ok());
  REQUIRE(validate_vbv_profile(roomy).headroom_bps ==
          200'000);
}

TEST_CASE("M9 VBV invalid fields refused by name",
          "[m9][advance10]") {
  VbvProfile p;
  p.bitrate_bps = 0;
  REQUIRE(validate_vbv_profile(p).error ==
          "VBV_BITRATE_INVALID");
  p = {};
  p.maxrate_bps = -1;
  REQUIRE(validate_vbv_profile(p).error ==
          "VBV_MAXRATE_INVALID");
  p = {};
  p.bufsize_bits = 0;
  REQUIRE(validate_vbv_profile(p).error ==
          "VBV_BUFSIZE_INVALID");
  p = {};
  p.fps = 0.0;
  REQUIRE(validate_vbv_profile(p).error == "VBV_FPS_INVALID");
  p = {};
  p.fps = std::nan("");
  REQUIRE(validate_vbv_profile(p).error == "VBV_FPS_INVALID");
  p = {};
  p.window_cap_bps = -5;
  REQUIRE(validate_vbv_profile(p).error ==
          "VBV_WINDOW_CAP_INVALID");
  p = {};
  p.maxrate_bps = 1'500'000;  // below 2M average target
  REQUIRE(validate_vbv_profile(p).error ==
          "VBV_MAXRATE_BELOW_BITRATE");
}

// ============================ M10 =========================
TEST_CASE("M10 present pacing config and quantization",
          "[m10][advance10]") {
  PresentPacingConfig cfg;
  cfg.refresh_hz = 0.0;
  REQUIRE(PresentPacer(cfg).error() ==
          "PRESENT_PACING_REFRESH_INVALID");
  cfg = {};
  cfg.content_fps = -24.0;
  REQUIRE(PresentPacer(cfg).error() ==
          "PRESENT_PACING_CONTENT_FPS_INVALID");
  cfg = {};
  cfg.policy = static_cast<PresentLatePolicy>(7);
  REQUIRE(PresentPacer(cfg).error() ==
          "PRESENT_PACING_POLICY_INVALID");
  cfg = {};
  cfg.frame_budget_s = -0.001;
  REQUIRE(PresentPacer(cfg).error() ==
          "PRESENT_PACING_BUDGET_INVALID");

  const PresentPacer pacer;  // 60Hz grid, 24fps content
  REQUIRE(pacer.ok());
  std::string err;
  REQUIRE(pacer.quantize_to_vsync(0.0, &err) == 0);
  REQUIRE(err.empty());
  // Exactly on grid stays on its own vsync.
  REQUIRE(pacer.quantize_to_vsync(5.0 / 60.0, &err) == 5);
  // Between grid points rounds up, never down.
  REQUIRE(pacer.quantize_to_vsync(0.041, &err) == 3);
  REQUIRE(pacer.quantize_to_vsync(1.0, &err) == 60);
  REQUIRE(pacer.quantize_to_vsync(-0.001, &err) == -1);
  REQUIRE(err == "PRESENT_TIME_NEGATIVE");
  REQUIRE(pacer.quantize_to_vsync(std::nan(""), &err) == -1);
  REQUIRE(err == "PRESENT_TIME_NON_FINITE");
  REQUIRE(std::abs(pacer.vsync_time_s(3) - 0.05) < 1e-12);
  REQUIRE(std::string(present_late_policy_name(
              PresentLatePolicy::DropLate)) == "DROP_LATE");
  REQUIRE(std::string(present_late_policy_name(
              PresentLatePolicy::RepeatPrevious)) ==
          "REPEAT_PREVIOUS");
}

TEST_CASE("M10 24fps on 60Hz vsync grid judder pattern",
          "[m10][advance10]") {
  const PresentPacer pacer;
  std::vector<PresentFrameTiming> timings;
  for (int i = 0; i < 5; ++i)
    timings.push_back({i, i / 24.0, 0.0});
  const PresentPacingResult r = pacer.simulate(timings);
  REQUIRE(r.ok());
  REQUIRE(r.presented_count == 5);
  REQUIRE(r.dropped_count == 0);
  // Present vsyncs 0,3,5,8,10: the classic 3-2-3-2 hold.
  const std::int64_t expect[5] = {0, 3, 5, 8, 10};
  for (int i = 0; i < 5; ++i) {
    REQUIRE(r.frames[static_cast<std::size_t>(i)]
                .present_vsync == expect[i]);
    REQUIRE(r.frames[static_cast<std::size_t>(i)].presented);
  }
  REQUIRE(r.slots.size() == 11);
  REQUIRE(r.repeat_count == 6);
  REQUIRE(r.slots[1].decision ==
          PresentSlotDecision::RepeatPrevious);
  REQUIRE(r.slots[1].frame_index == 0);
  REQUIRE(r.slots[3].decision == PresentSlotDecision::Present);
  REQUIRE(r.slots[3].frame_index == 1);
  REQUIRE(std::abs(r.slots[3].present_time_s - 0.05) < 1e-12);
}

TEST_CASE("M10 DROP_LATE vs REPEAT_PREVIOUS on late frame",
          "[m10][advance10]") {
  // Frame 1 renders slowly (ready slot 3), frame 2 is
  // ready earlier (slot 2): out-of-order readiness.
  const std::vector<PresentFrameTiming> timings = {
      {0, 0.0, 0.0},
      {1, 0.0, 3.0 / 60.0},
      {2, 0.0, 2.0 / 60.0},
  };
  PresentPacingConfig cfg;
  cfg.policy = PresentLatePolicy::DropLate;
  const PresentPacingResult drop =
      PresentPacer(cfg).simulate(timings);
  REQUIRE(drop.ok());
  REQUIRE(drop.presented_count == 2);
  REQUIRE(drop.dropped_count == 1);
  REQUIRE(drop.frames[1].dropped_late);
  REQUIRE_FALSE(drop.frames[1].presented);
  REQUIRE(drop.frames[2].present_vsync == 2);
  REQUIRE(drop.slots.size() == 3);  // 0:P0 1:rep0 2:P2
  // Frame 1 render (50ms) busts the 16.7ms budget; the
  // flag is reported even though the frame was dropped.
  REQUIRE(drop.frames[1].over_budget);
  REQUIRE(drop.over_budget_count == 2);  // frames 1 and 2

  cfg.policy = PresentLatePolicy::RepeatPrevious;
  const PresentPacingResult rep =
      PresentPacer(cfg).simulate(timings);
  REQUIRE(rep.ok());
  REQUIRE(rep.presented_count == 3);  // nothing dropped
  REQUIRE(rep.dropped_count == 0);
  REQUIRE(rep.repeat_count == 2);     // slots 1,2 hold f0
  REQUIRE(rep.frames[1].present_vsync == 3);
  REQUIRE(rep.frames[2].present_vsync == 4);
  REQUIRE(rep.slots.size() == 5);
  REQUIRE(drop.hash != rep.hash);

  // A roomier explicit budget clears the over-budget flag.
  cfg.frame_budget_s = 0.060;
  const PresentPacingResult roomy =
      PresentPacer(cfg).simulate(timings);
  REQUIRE(roomy.ok());
  REQUIRE(roomy.over_budget_count == 0);
}

TEST_CASE("M10 present pacing hash and input refusals",
          "[m10][advance10]") {
  const std::vector<PresentFrameTiming> timings = {
      {0, 0.0, 0.004}, {1, 1.0 / 24.0, 0.004},
      {2, 2.0 / 24.0, 0.004}, {3, 3.0 / 24.0, 0.004}};
  const PresentPacer pacer;
  const PresentPacingResult a = pacer.simulate(timings);
  const PresentPacingResult b = pacer.simulate(timings);
  REQUIRE(a.ok());
  REQUIRE(a.hash == b.hash);  // deterministic replay
  REQUIRE(a.hash != 0);
  // Changing refresh rate changes the hash.
  PresentPacingConfig cfg120;
  cfg120.refresh_hz = 120.0;
  REQUIRE(PresentPacer(cfg120).simulate(timings).hash !=
          a.hash);
  // Changing one render time changes the hash.
  std::vector<PresentFrameTiming> slower = timings;
  slower[2].render_time_s = 0.030;
  REQUIRE(pacer.simulate(slower).hash != a.hash);

  REQUIRE(pacer.simulate({}).error ==
          "PRESENT_PACING_NO_FRAMES");
  REQUIRE(pacer.simulate({{1, 0.0, 0.0}, {1, 0.1, 0.0}})
              .error ==
          "PRESENT_PACING_FRAME_ORDER_INVALID:1");
  REQUIRE(pacer.simulate({{0, -1.0, 0.0}}).error ==
          "PRESENT_PACING_SUBMIT_TIME_INVALID:0");
  REQUIRE(pacer.simulate({{0, 0.0, std::nan("")}}).error ==
          "PRESENT_PACING_RENDER_TIME_INVALID:0");
}

TEST_CASE("M10 present pacing over SequencerClock schedule",
          "[m10][advance10]") {
  SequencerClock clock(single_cut_doc(), 24.0, 168,
                       "saltflat_wide", {});
  REQUIRE(clock.ok());
  const PresentPacer pacer;
  const PresentPacingResult r = pacer.simulate_sequencer(
      clock, {0.0, 0.0, 0.0, 0.0, 0.0});
  REQUIRE(r.ok());
  REQUIRE(r.frames[4].present_vsync == 10);
  // Transport state untouched by pacing.
  REQUIRE(clock.position_frames() == 0.0);
  REQUIRE_FALSE(clock.playing());

  PresentPacingConfig cfg30;
  cfg30.content_fps = 30.0;
  const PresentPacingResult mismatch =
      PresentPacer(cfg30).simulate_sequencer(clock, {0.0});
  REQUIRE(mismatch.error.rfind(
              "PRESENT_PACING_FPS_MISMATCH", 0) == 0);
  REQUIRE(pacer
              .simulate_sequencer(
                  clock, std::vector<double>(169, 0.0))
              .error ==
          "PRESENT_PACING_FRAME_COUNT_EXCEEDS_CLOCK");
  SequencerClock empty;
  REQUIRE(pacer.simulate_sequencer(empty, {0.0}).error ==
          "PRESENT_PACING_CLOCK_EMPTY");
  SequencerClock bad(single_cut_doc(), 0.0, 168,
                     "saltflat_wide", {});
  REQUIRE(pacer.simulate_sequencer(bad, {0.0}).error ==
          "CLOCK_FPS_INVALID");
}

// ============================ AICL batch ==================
TEST_CASE("AICL batch KEEP_GOOD topo order and isolation",
          "[aicl][advance10]") {
  FakeBatchLoader fake;
  fake.contents = {{"base.aicl", "LET a = 1\n"},
                   {"util.aicl", "LET u = 2\n"},
                   {"game.aicl", "LET g = 3\n"},
                   {"hud.aicl", "BAD hud\n"},
                   {"solo.aicl", "LET s = 4\n"}};
  // Input order shuffled; load order must be topo:
  // base-lib before game (dependency), lexicographic
  // tie-break among ready packages (after base-lib,
  // game and solo-lib are ready; game < solo-lib).
  const std::vector<AiclPackageManifest> manifests = {
      make_pkg("game", "1.0.0", {"game.aicl", "hud.aicl"},
               fake, {{"base-lib", "^1.0.0"}}),
      make_pkg("solo-lib", "0.1.0", {"solo.aicl"}, fake),
      make_pkg("base-lib", "1.2.0",
               {"base.aicl", "util.aicl"}, fake),
  };
  // hud depends on game script explicitly; hud is bad.
  const AiclBatchLoadResult r = aicl_batch_load_packages(
      manifests, {{"hud.aicl", "game.aicl"}},
      AiclBatchRollbackPolicy::KeepGood, fake.loader());
  REQUIRE(r.ok());
  REQUIRE_FALSE(r.all_loaded());
  REQUIRE(r.package_load_order ==
          std::vector<std::string>{"base-lib", "game",
                                   "solo-lib"});
  REQUIRE(fake.load_log ==
          std::vector<std::string>{"base.aicl", "util.aicl",
                                   "game.aicl", "hud.aicl",
                                   "solo.aicl"});
  REQUIRE(r.loaded_count == 4);
  REQUIRE(r.failed_count == 1);
  REQUIRE(r.skipped_count == 0);
  REQUIRE(find_result(r, "hud.aicl")->outcome ==
          AiclBatchScriptOutcome::Failed);
  REQUIRE(find_result(r, "hud.aicl")->error ==
          "FAKE_SCRIPT_BAD:hud.aicl");
  // Bad script isolated: everything else stayed loaded.
  REQUIRE(fake.loaded.size() == 4);
  REQUIRE(fake.unload_log.empty());
}

TEST_CASE("AICL batch downstream DEPENDENCY_FAILED named",
          "[aicl][advance10]") {
  FakeBatchLoader fake;
  fake.contents = {{"core.aicl", "BAD core\n"},
                   {"mid.aicl", "LET m = 1\n"},
                   {"top.aicl", "LET t = 1\n"},
                   {"free.aicl", "LET f = 1\n"}};
  const std::vector<AiclPackageManifest> manifests = {
      make_pkg("core-lib", "1.0.0", {"core.aicl"}, fake),
      make_pkg("mid-lib", "1.0.0", {"mid.aicl"}, fake,
               {{"core-lib", "1.0.0"}}),
      make_pkg("top-lib", "1.0.0", {"top.aicl"}, fake,
               {{"mid-lib", "1.0.0"}}),
      make_pkg("free-lib", "1.0.0", {"free.aicl"}, fake),
  };
  const AiclBatchLoadResult r = aicl_batch_load_packages(
      manifests, {}, AiclBatchRollbackPolicy::KeepGood,
      fake.loader());
  REQUIRE(r.ok());
  REQUIRE(r.failed_count == 1);
  // Package-edge downstream + transitive downstream are
  // skipped by name, never attempted, never "loaded".
  REQUIRE(r.skipped_count == 2);
  const AiclBatchScriptResult* mid =
      find_result(r, "mid.aicl");
  REQUIRE(mid->outcome ==
          AiclBatchScriptOutcome::DependencyFailed);
  REQUIRE(mid->error ==
          "DEPENDENCY_FAILED:mid.aicl:upstream=core.aicl");
  REQUIRE(std::string(aicl_batch_script_outcome_name(
              mid->outcome)) == "DEPENDENCY_FAILED");
  const AiclBatchScriptResult* top =
      find_result(r, "top.aicl");
  REQUIRE(top->outcome ==
          AiclBatchScriptOutcome::DependencyFailed);
  REQUIRE(top->error.find("upstream=mid.aicl") !=
          std::string::npos);
  // Independent package still loads; loader never saw
  // the skipped scripts.
  REQUIRE(find_result(r, "free.aicl")->outcome ==
          AiclBatchScriptOutcome::Loaded);
  REQUIRE(fake.load_log ==
          std::vector<std::string>{"core.aicl", "free.aicl"});
  REQUIRE(r.loaded_count == 1);
}

TEST_CASE("AICL batch ALL_OR_NOTHING rolls back in reverse",
          "[aicl][advance10]") {
  FakeBatchLoader fake;
  fake.contents = {{"a.aicl", "LET a = 1\n"},
                   {"b.aicl", "LET b = 1\n"},
                   {"c.aicl", "BAD c\n"},
                   {"d.aicl", "LET d = 1\n"}};
  const std::vector<AiclPackageManifest> manifests = {
      make_pkg("pack", "1.0.0",
               {"a.aicl", "b.aicl", "c.aicl", "d.aicl"}, fake),
  };
  const AiclBatchLoadResult r = aicl_batch_load_packages(
      manifests, {{"d.aicl", "c.aicl"}},
      AiclBatchRollbackPolicy::AllOrNothing, fake.loader());
  REQUIRE(r.ok());
  REQUIRE(r.failed_count == 1);
  REQUIRE(r.skipped_count == 1);  // d downstream of bad c
  REQUIRE(r.rolled_back_count == 2);
  REQUIRE(r.loaded_count == 0);
  REQUIRE(fake.loaded.empty());
  // Reverse load order rollback.
  REQUIRE(fake.unload_log ==
          std::vector<std::string>{"b.aicl", "a.aicl"});
  REQUIRE(find_result(r, "a.aicl")->outcome ==
          AiclBatchScriptOutcome::RolledBack);
  REQUIRE(std::string(aicl_batch_rollback_policy_name(
              r.policy)) == "ALL_OR_NOTHING");

  // Clean batch under ALL_OR_NOTHING: no rollback at all.
  FakeBatchLoader fake2;
  fake2.contents = {{"a.aicl", "LET a = 1\n"}};
  const AiclBatchLoadResult clean = aicl_batch_load_packages(
      {make_pkg("pack", "1.0.0", {"a.aicl"}, fake2)}, {},
      AiclBatchRollbackPolicy::AllOrNothing, fake2.loader());
  REQUIRE(clean.all_loaded());
  REQUIRE(clean.rolled_back_count == 0);
  REQUIRE(fake2.unload_log.empty());
}

TEST_CASE("AICL batch rollback refusal paths are named",
          "[aicl][advance10]") {
  FakeBatchLoader fake;
  fake.contents = {{"a.aicl", "LET a = 1\n"},
                   {"b.aicl", "BAD b\n"}};
  const std::vector<AiclPackageManifest> manifests = {
      make_pkg("pack", "1.0.0", {"a.aicl", "b.aicl"}, fake),
  };
  // ALL_OR_NOTHING without unload hook: refused before
  // any load (rollback is never faked).
  AiclBatchLoader no_unload;
  no_unload.load = fake.loader().load;
  const AiclBatchLoadResult refused =
      aicl_batch_load_packages(
          manifests, {},
          AiclBatchRollbackPolicy::AllOrNothing, no_unload);
  REQUIRE(refused.error == "AICL_BATCH_ROLLBACK_HOOK_MISSING");
  REQUIRE(fake.load_log.empty());

  // Unload hook refusing: outcome + batch error named,
  // script honestly still counted as loaded.
  fake.unload_fails = {"a.aicl"};
  const AiclBatchLoadResult incomplete =
      aicl_batch_load_packages(
          manifests, {},
          AiclBatchRollbackPolicy::AllOrNothing,
          fake.loader());
  REQUIRE(incomplete.error ==
          "AICL_BATCH_ROLLBACK_INCOMPLETE:a.aicl");
  REQUIRE(find_result(incomplete, "a.aicl")->outcome ==
          AiclBatchScriptOutcome::RollbackFailed);
  REQUIRE(incomplete.loaded_count == 1);
  REQUIRE(fake.loaded.count("a.aicl") == 1);
}

TEST_CASE("AICL batch structural refusals before loading",
          "[aicl][advance10]") {
  FakeBatchLoader fake;
  fake.contents = {{"a.aicl", "LET a = 1\n"},
                   {"b.aicl", "LET b = 1\n"}};
  const std::vector<AiclPackageManifest> manifests = {
      make_pkg("pack", "1.0.0", {"a.aicl", "b.aicl"}, fake),
  };
  REQUIRE(aicl_batch_load_packages(
              {}, {}, AiclBatchRollbackPolicy::KeepGood,
              fake.loader())
              .error == "AICL_BATCH_NO_PACKAGES");
  REQUIRE(aicl_batch_load_packages(
              manifests, {}, AiclBatchRollbackPolicy::KeepGood,
              AiclBatchLoader{})
              .error == "AICL_BATCH_LOADER_MISSING");
  REQUIRE(aicl_batch_load_packages(
              manifests, {},
              static_cast<AiclBatchRollbackPolicy>(9),
              fake.loader())
              .error == "AICL_BATCH_POLICY_INVALID");
  REQUIRE(aicl_batch_load_packages(
              manifests, {{"a.aicl", "ghost.aicl"}},
              AiclBatchRollbackPolicy::KeepGood, fake.loader())
              .error ==
          "AICL_BATCH_DEPENDENCY_UNKNOWN_SCRIPT:ghost.aicl");
  // Forward edge contradicts topo/manifest order.
  REQUIRE(aicl_batch_load_packages(
              manifests, {{"a.aicl", "b.aicl"}},
              AiclBatchRollbackPolicy::KeepGood, fake.loader())
              .error ==
          "AICL_BATCH_DEPENDENCY_ORDER_INVALID:a.aicl->"
          "b.aicl");
  // Missing package dependency propagates by name.
  const std::vector<AiclPackageManifest> needy = {
      make_pkg("pack", "1.0.0", {"a.aicl"}, fake,
               {{"ghost-lib", "1.0.0"}}),
  };
  REQUIRE(aicl_batch_load_packages(
              needy, {}, AiclBatchRollbackPolicy::KeepGood,
              fake.loader())
              .error ==
          "AICL_PACKAGE_DEPENDENCY_MISSING:pack->ghost-lib");
  REQUIRE(fake.load_log.empty());  // nothing ever loaded
}

TEST_CASE("AICL batch hash lock mismatch is a named failure",
          "[aicl][advance10]") {
  FakeBatchLoader fake;
  fake.contents = {{"a.aicl", "LET a = 1\n"},
                   {"b.aicl", "LET b = 1\n"}};
  const std::vector<AiclPackageManifest> manifests = {
      make_pkg("pack", "1.0.0", {"a.aicl", "b.aicl"}, fake),
  };
  fake.corrupt_hash = true;
  const AiclBatchLoadResult r = aicl_batch_load_packages(
      manifests, {{"b.aicl", "a.aicl"}},
      AiclBatchRollbackPolicy::KeepGood, fake.loader());
  REQUIRE(r.ok());
  REQUIRE(find_result(r, "a.aicl")->outcome ==
          AiclBatchScriptOutcome::Failed);
  REQUIRE(find_result(r, "a.aicl")->error ==
          "AICL_BATCH_CONTENT_HASH_MISMATCH:a.aicl");
  // Downstream of the hash failure is skipped; the
  // mismatched script was unloaded, not left live.
  REQUIRE(find_result(r, "b.aicl")->outcome ==
          AiclBatchScriptOutcome::DependencyFailed);
  REQUIRE(fake.loaded.empty());
  REQUIRE(fake.unload_log ==
          std::vector<std::string>{"a.aicl"});

  FakeBatchLoader silent;
  silent.contents = fake.contents;
  silent.report_hash = false;
  const AiclBatchLoadResult r2 = aicl_batch_load_packages(
      manifests, {}, AiclBatchRollbackPolicy::KeepGood,
      silent.loader());
  REQUIRE(find_result(r2, "a.aicl")->error ==
          "AICL_BATCH_CONTENT_HASH_UNREPORTED:a.aicl");
  REQUIRE(silent.loaded.empty());
}

// Real path: true .aicl files on disk, one
// AiclHotReloader per script, vendored runtime executes
// them (offline policy default; A3 untouched). The
// adapter is the documented caller-side glue.
TEST_CASE("AICL batch real hot-reloader end to end",
          "[aicl][advance10]") {
  TempDir tmp("wf_advance10_aicl_batch");
  const std::string base_src =
      "ENGINE_LOG(\"base loaded\")\nLET a = 1\n";
  const std::string bad_src = "LET = 3\n";  // syntax error
  const std::string down_src =
      "ENGINE_LOG(\"downstream\")\nLET d = 1\n";
  const std::string solo_src =
      "ENGINE_LOG(\"solo loaded\")\nLET s = 1\n";
  tmp.write("base.aicl", base_src);
  tmp.write("bad.aicl", bad_src);
  tmp.write("down.aicl", down_src);
  tmp.write("solo.aicl", solo_src);
  auto manifest = [](const std::string& name,
                     const std::vector<std::pair<
                         std::string, std::string>>& scripts,
                     const std::vector<
                         AiclPackageDependency>& deps = {}) {
    AiclPackageManifest m;
    m.name = name;
    m.version = "1.0.0";
    for (const auto& [path, src] : scripts)
      m.scripts.push_back(
          {path, formal_asset_sha256_hex(src)});
    m.dependencies = deps;
    return m;
  };
  const std::vector<AiclPackageManifest> manifests = {
      manifest("game", {{"down.aicl", down_src}},
               {{"core", "1.0.0"}}),
      manifest("core",
               {{"base.aicl", base_src}, {"bad.aicl", bad_src}}),
      manifest("solo", {{"solo.aicl", solo_src}}),
  };

  std::map<std::string,
           std::unique_ptr<wf::aicl_host::AiclHotReloader>>
      reloaders;
  AiclBatchLoader real;
  real.load = [&](const AiclBatchScript& s) {
    AiclScriptLoadResult r;
    const std::string full = tmp.path(s.path);
    std::ifstream in(full, std::ios::binary);
    if (!in) {
      r.error = "AICL_BATCH_SCRIPT_FILE_MISSING:" + s.path;
      return r;
    }
    const std::string bytes(
        (std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>());
    r.actual_content_hash = formal_asset_sha256_hex(bytes);
    auto& slot = reloaders[s.path];
    if (!slot)
      slot = std::make_unique<wf::aicl_host::AiclHotReloader>(
          full);
    const wf::aicl_host::ReloadResult res = slot->poll();
    if (res.outcome !=
            wf::aicl_host::ReloadOutcome::Reloaded &&
        res.outcome != wf::aicl_host::ReloadOutcome::NoChange)
      r.error = res.message;
    return r;
  };
  real.unload = [&](const AiclBatchScript& s) {
    reloaders.erase(s.path);  // destroys interpreter/world
    return std::string("");
  };

  const AiclBatchLoadResult r = aicl_batch_load_packages(
      manifests, {}, AiclBatchRollbackPolicy::KeepGood, real);
  REQUIRE(r.ok());
  REQUIRE(r.package_load_order ==
          std::vector<std::string>{"core", "game", "solo"});
  REQUIRE(find_result(r, "base.aicl")->outcome ==
          AiclBatchScriptOutcome::Loaded);
  // Real syntax error through the real runtime, isolated.
  const AiclBatchScriptResult* bad =
      find_result(r, "bad.aicl");
  REQUIRE(bad->outcome == AiclBatchScriptOutcome::Failed);
  REQUIRE(bad->error.find("AICL_HOT_RELOAD_LOAD_FAILED") !=
          std::string::npos);
  // game depends on core (which had a failure): skipped
  // by name, its file never executed.
  REQUIRE(find_result(r, "down.aicl")->outcome ==
          AiclBatchScriptOutcome::DependencyFailed);
  REQUIRE(reloaders.count("down.aicl") == 0);
  REQUIRE(find_result(r, "solo.aicl")->outcome ==
          AiclBatchScriptOutcome::Loaded);
  REQUIRE(r.loaded_count == 2);
  // The good scripts really ran: ENGINE_LOG lines landed.
  REQUIRE(reloaders.at("base.aicl")->has_active());
  REQUIRE(reloaders.at("base.aicl")->version() == 1);
  bool saw_base_log = false;
  for (const std::string& line :
       reloaders.at("base.aicl")->log_lines())
    if (line.find("base loaded") != std::string::npos)
      saw_base_log = true;
  REQUIRE(saw_base_log);
  REQUIRE_FALSE(reloaders.at("bad.aicl")->has_active());
}

// ============================ M11 =========================
TEST_CASE("M11 pipeline synthetic refused, formal stays 0",
          "[m11][advance10]") {
  TempDir tmp("wf_advance10_pipeline_synth");
  tmp.write("ice.glb", "synthetic ice bytes (fixture)");
  tmp.write("ice.LICENCE.txt", "fixture licence text");
  AssetImportPipeline pipe;  // Diamond Beach requirements
  REQUIRE(pipe.ok());
  REQUIRE(pipe.formal_assets_present() == 0);
  FormalAssetCandidate cand;
  cand.requirement_id = "ice_chunk_hero";
  cand.asset_path = tmp.path("ice.glb");
  cand.licence_path = tmp.path("ice.LICENCE.txt");
  cand.declared_sha256_hex = formal_asset_sha256_hex(
      "synthetic ice bytes (fixture)");
  cand.format = "glb";
  cand.triangles = 1000;
  cand.texture_px = 512;
  cand.lod_levels = 3;
  cand.route = AssetLicenceRoute::DownloadCc0;
  cand.synthetic = true;  // placeholder, honestly marked
  REQUIRE(pipe.enqueue({"import_ice", cand, 0}).empty());
  const ImportStepResult step = pipe.process_next_import();
  REQUIRE(step.ok());
  REQUIRE(step.task_id == "import_ice");
  const AssetImportTask* task = pipe.find_task("import_ice");
  REQUIRE(task->state == ImportTaskState::Failed);
  REQUIRE(std::string(import_task_state_name(task->state)) ==
          "FAILED");
  REQUIRE(task->failure_reason ==
          "SYNTHETIC_NOT_FORMAL:ice_chunk_hero");
  // Licence gate refusal never enters the LOD queue.
  REQUIRE(pipe.lod_jobs().empty());
  REQUIRE(pipe.queued_lod_order().empty());
  REQUIRE(pipe.formal_assets_present() == 0);
  REQUIRE_FALSE(pipe.gate().is_present("ice_chunk_hero"));
}

TEST_CASE("M11 pipeline licence failure blocks LOD queue",
          "[m11][advance10]") {
  TempDir tmp("wf_advance10_pipeline_licence");
  tmp.write("toy.glb", "toy glb bytes (fixture, not formal)");
  // No licence file written: gate must refuse by name.
  AssetImportPipeline pipe(toy_requirements());
  FormalAssetCandidate cand = toy_candidate(
      tmp, "toy_fixture", "toy",
      "toy glb bytes (fixture, not formal)", 2);
  REQUIRE(pipe.enqueue({"import_toy", cand, 5}).empty());
  REQUIRE(pipe.process_next_import().ok());
  const AssetImportTask* task = pipe.find_task("import_toy");
  REQUIRE(task->state == ImportTaskState::Failed);
  REQUIRE(task->failure_reason.rfind(
              "FORMAL_GATE_LICENCE_FILE_MISSING", 0) == 0);
  REQUIRE(pipe.lod_jobs().empty());
  REQUIRE(pipe.process_next_lod(
                  [](const LodGenerationJob&) {
                    return std::string("");
                  })
              .error == "LOD_QUEUE_EMPTY");
  REQUIRE(pipe.process_next_import().error ==
          "IMPORT_QUEUE_EMPTY");
}

TEST_CASE("M11 pipeline priority order, LOD done and failed",
          "[m11][advance10]") {
  TempDir tmp("wf_advance10_pipeline_order");
  tmp.write("a.glb", "toy A bytes (fixture)");
  tmp.write("a.LICENCE.txt", "fixture licence A");
  tmp.write("b.glb", "toy B bytes (fixture)");
  tmp.write("b.LICENCE.txt", "fixture licence B");
  AssetImportPipeline pipe(toy_requirements());
  // Enqueue low priority first; queue order must still
  // run high priority first (deterministic).
  REQUIRE(pipe.enqueue({"import_a",
                        toy_candidate(tmp, "toy_fixture", "a",
                                      "toy A bytes (fixture)",
                                      2),
                        1})
              .empty());
  REQUIRE(pipe.enqueue({"import_b",
                        toy_candidate(tmp, "toy_fixture_b",
                                      "b",
                                      "toy B bytes (fixture)",
                                      3),
                        10})
              .empty());
  REQUIRE(pipe.queued_import_order() ==
          std::vector<std::string>{"import_b", "import_a"});

  // Missing LOD executor is named and leaves jobs queued
  // (checked after imports drain below via run_all on a
  // second pipeline); here drive steps manually.
  REQUIRE(pipe.process_next_import().task_id == "import_b");
  REQUIRE(pipe.find_task("import_b")->state ==
          ImportTaskState::Running);
  REQUIRE(pipe.find_task("import_b")->stage ==
          ImportTaskStage::LodGeneration);
  REQUIRE(pipe.find_task("import_b")->lod_job_id ==
          "lod:import_b");
  REQUIRE(pipe.process_next_import().task_id == "import_a");
  REQUIRE(pipe.queued_lod_order() ==
          std::vector<std::string>{"lod:import_b",
                                   "lod:import_a"});
  REQUIRE(pipe.lod_jobs()[0].lod_levels == 3);
  REQUIRE(pipe.lod_jobs()[0].state ==
          ImportTaskState::Queued);

  const ImportStepResult no_exec =
      pipe.process_next_lod(LodExecutor{});
  REQUIRE(no_exec.error == "LOD_EXECUTOR_MISSING");
  REQUIRE(pipe.lod_jobs()[0].state ==
          ImportTaskState::Queued);  // not faked done

  // Executor succeeds for B, fails by name for A.
  auto executor = [](const LodGenerationJob& job) {
    if (job.task_id == "import_a")
      return std::string("LOD_DECIMATE_FAILED:toy_fixture");
    return std::string("");
  };
  REQUIRE(pipe.process_next_lod(executor).task_id ==
          "import_b");
  REQUIRE(pipe.find_task("import_b")->state ==
          ImportTaskState::Done);
  REQUIRE(pipe.process_next_lod(executor).task_id ==
          "import_a");
  const AssetImportTask* a = pipe.find_task("import_a");
  REQUIRE(a->state == ImportTaskState::Failed);
  REQUIRE(a->failure_reason ==
          "LOD_DECIMATE_FAILED:toy_fixture");
  REQUIRE(pipe.lod_jobs()[1].state ==
          ImportTaskState::Failed);
  REQUIRE(pipe.lod_jobs()[1].failure_reason ==
          "LOD_DECIMATE_FAILED:toy_fixture");
}

TEST_CASE("M11 pipeline enqueue refusals and run_all hash",
          "[m11][advance10]") {
  TempDir tmp("wf_advance10_pipeline_runall");
  tmp.write("a.glb", "toy A bytes (fixture)");
  tmp.write("a.LICENCE.txt", "fixture licence A");
  auto build = [&tmp]() {
    AssetImportPipeline pipe(toy_requirements());
    FormalAssetCandidate cand = toy_candidate(
        tmp, "toy_fixture", "a", "toy A bytes (fixture)", 2);
    REQUIRE(pipe.enqueue({"import_a", cand, 0}).empty());
    FormalAssetCandidate synth = cand;
    synth.requirement_id = "toy_fixture_b";
    synth.synthetic = true;
    REQUIRE(pipe.enqueue({"import_synth", synth, 0}).empty());
    return pipe;
  };
  AssetImportPipeline pipe = build();
  // Structural enqueue refusals enqueue nothing.
  FormalAssetCandidate cand = toy_candidate(
      tmp, "toy_fixture", "a", "toy A bytes (fixture)", 2);
  REQUIRE(pipe.enqueue({"", cand, 0}) ==
          "IMPORT_TASK_ID_EMPTY");
  REQUIRE(pipe.enqueue({"import_a", cand, 0}) ==
          "IMPORT_TASK_ID_DUPLICATE:import_a");
  FormalAssetCandidate png = cand;
  png.format = "png";
  REQUIRE(pipe.enqueue({"import_png", png, 0}) ==
          "IMPORT_FORMAT_NOT_GLTF:import_png:format=png");
  REQUIRE(pipe.tasks().size() == 2);

  auto executor = [](const LodGenerationJob&) {
    return std::string("");
  };
  const ImportPipelineSummary s1 = pipe.run_all(executor);
  REQUIRE(s1.ok());
  REQUIRE(s1.done_count == 1);
  REQUIRE(s1.failed_count == 1);  // synthetic, gate-refused
  REQUIRE(s1.lod_done_count == 1);
  REQUIRE(s1.lod_failed_count == 0);
  REQUIRE(s1.events.size() == 3);
  REQUIRE(s1.events[0] == "GATE_PASSED:import_a");
  REQUIRE(s1.events[1] ==
          "IMPORT_FAILED:import_synth:"
          "SYNTHETIC_NOT_FORMAL:toy_fixture_b");
  REQUIRE(s1.events[2] == "LOD_DONE:import_a");
  REQUIRE(s1.hash != 0);
  // Same inputs on a fresh pipeline: identical summary.
  AssetImportPipeline pipe2 = build();
  const ImportPipelineSummary s2 = pipe2.run_all(executor);
  REQUIRE(s2.hash == s1.hash);
  REQUIRE(s2.events == s1.events);
  // Toy gate registrations never touch the real list.
  AssetImportPipeline real_pipe;
  REQUIRE(real_pipe.formal_assets_present() == 0);
  REQUIRE(real_pipe.gate().requirements().size() == 10);
}
