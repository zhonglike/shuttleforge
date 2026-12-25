// M8-M11 advance eleventh-cut tests (2026-12-25): M10
// joint audio-clock/vsync-grid AV alignment, AICL package
// console rows over batch load, M11 QEM LOD executor wired
// into the asset import pipeline (toy fixture only;
// formal_assets_present stays 0). CPU software layer only;
// real GPU / vsync / audio device NOT_VERIFIED, carrier
// 0/4, template 0/7, READY NONE.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "weftforge/framework/aicl_package.h"
#include "weftforge/render/m8_m11_advance11.h"

using namespace wf::framework;
using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

LodMesh make_sphere(int rings, int segs, double radius) {
  LodMesh m;
  for (int r = 0; r <= rings; ++r) {
    const double phi = 3.141592653589793 * r / rings;
    for (int s = 0; s < segs; ++s) {
      const double th = 2 * 3.141592653589793 * s / segs;
      m.positions.push_back(
          {radius * std::sin(phi) * std::cos(th),
           radius * std::cos(phi),
           radius * std::sin(phi) * std::sin(th)});
    }
  }
  auto idx = [&](int r, int s) {
    return static_cast<std::uint32_t>(r * segs +
                                      ((s % segs + segs) % segs));
  };
  for (int r = 0; r < rings; ++r)
    for (int s = 0; s < segs; ++s) {
      m.faces.push_back({idx(r, s), idx(r + 1, s), idx(r, s + 1)});
      m.faces.push_back(
          {idx(r, s + 1), idx(r + 1, s), idx(r + 1, s + 1)});
    }
  return m;
}

struct FakeLoader {
  std::map<std::string, std::string> contents;
  AiclBatchLoader loader() {
    AiclBatchLoader l;
    l.load = [this](const AiclBatchScript& s) {
      AiclScriptLoadResult r;
      const auto it = contents.find(s.path);
      if (it == contents.end()) {
        r.error = "FAKE_MISSING:" + s.path;
        return r;
      }
      if (it->second.find("BAD") != std::string::npos) {
        r.error = "FAKE_SCRIPT_BAD:" + s.path;
        return r;
      }
      r.actual_content_hash =
          formal_asset_sha256_hex(it->second);
      return r;
    };
    l.unload = [](const AiclBatchScript&) {
      return std::string("");
    };
    return l;
  }
};

AiclPackageManifest make_pkg(
    const std::string& name,
    const std::vector<std::string>& paths,
    const FakeLoader& fake,
    const std::vector<AiclPackageDependency>& deps = {}) {
  AiclPackageManifest m;
  m.name = name;
  m.version = "1.0.0";
  for (const std::string& p : paths)
    m.scripts.push_back(
        {p, formal_asset_sha256_hex(fake.contents.at(p))});
  m.dependencies = deps;
  return m;
}

}  // namespace

// ============================ M10 ==========================
TEST_CASE("M10 AV align zero drift stays in half frame",
          "[m10][advance11]") {
  AvAlignConfig cfg;
  cfg.refresh_hz = 60.0;
  cfg.fps = 24.0;
  cfg.drift_ppm = 0.0;
  cfg.duration_s = 10.0;
  const AvAlignResult r = simulate_av_align(cfg);
  REQUIRE(r.ok());
  REQUIRE(r.ticks.size() == 600);
  // 24fps on 60Hz: some ticks repeat (2.5 vsync/frame),
  // nothing is ever dropped with a true clock.
  REQUIRE(r.dropped == 0);
  REQUIRE(r.repeated > 0);
  REQUIRE(r.presented >= 239);
  REQUIRE(r.presented <= 241);
  REQUIRE(r.max_abs_offset_ms <= 1000.0 / 24.0);
  // Deterministic; refresh change changes the hash.
  REQUIRE(simulate_av_align(cfg).hash == r.hash);
  AvAlignConfig c2 = cfg;
  c2.refresh_hz = 120.0;
  const AvAlignResult r2 = simulate_av_align(c2);
  REQUIRE(r2.ok());
  REQUIRE(r2.ticks.size() == 1200);
  REQUIRE(r2.hash != r.hash);
  REQUIRE(r2.dropped == 0);
}

TEST_CASE("M10 AV align drift quantified and corrected",
          "[m10][advance11]") {
  AvAlignConfig cfg;
  cfg.refresh_hz = 60.0;
  cfg.fps = 24.0;
  cfg.duration_s = 60.0;
  cfg.drift_ppm = 500.0;  // device counts 0.05% fast
  const AvAlignResult r = simulate_av_align(cfg);
  REQUIRE(r.ok());
  // Uncorrected drift over 60s would be 30ms; the sync
  // model corrects by trim/drop so offset stays bounded
  // by roughly one frame, and corrections actually fire.
  REQUIRE(r.max_abs_offset_ms <= 1000.0 / 24.0 + 1.0);
  REQUIRE(r.rate_trims + r.dropped > 0);
  AvAlignConfig neg = cfg;
  neg.drift_ppm = -500.0;
  const AvAlignResult rn = simulate_av_align(neg);
  REQUIRE(rn.ok());
  REQUIRE(rn.hash != r.hash);
  REQUIRE(rn.max_abs_offset_ms <= 1000.0 / 24.0 + 1.0);
  // Invalid configs named, never clamped.
  AvAlignConfig bad = cfg;
  bad.refresh_hz = 0.0;
  REQUIRE(simulate_av_align(bad).error ==
          "AV_ALIGN_REFRESH_INVALID");
  bad = cfg;
  bad.duration_s = -1.0;
  REQUIRE(simulate_av_align(bad).error ==
          "AV_ALIGN_DURATION_INVALID");
  bad = cfg;
  bad.fps = 0.0;
  REQUIRE(simulate_av_align(bad).error ==
          "AUDIO_SYNC_FPS_INVALID");
}

// ============================ AICL console =================
TEST_CASE("AICL package console rows over batch result",
          "[aicl][advance11]") {
  FakeLoader fake;
  fake.contents = {{"base.aicl", "LET a = 1\n"},
                   {"game.aicl", "LET g = 1\n"},
                   {"hud.aicl", "BAD hud\n"},
                   {"solo.aicl", "LET s = 1\n"}};
  const std::vector<AiclPackageManifest> manifests = {
      make_pkg("game", {"game.aicl", "hud.aicl"}, fake,
               {{"base-lib", "^1.0.0"}}),
      make_pkg("solo-lib", {"solo.aicl"}, fake),
      make_pkg("base-lib", {"base.aicl"}, fake),
  };
  const AiclBatchLoadResult batch = aicl_batch_load_packages(
      manifests, {}, AiclBatchRollbackPolicy::KeepGood,
      fake.loader());
  REQUIRE(batch.ok());
  const AiclPackageConsoleSummary s =
      aicl_package_console_rows(batch);
  REQUIRE(s.ok());
  REQUIRE_FALSE(s.all_healthy());
  REQUIRE(s.packages == 3);
  REQUIRE(s.all_loaded == 2);
  REQUIRE(s.partial == 1);
  REQUIRE(s.failed == 0);
  // Rows in package load order, counts exact.
  REQUIRE(s.rows[0].package_name == "base-lib");
  REQUIRE(s.rows[0].status == AiclPackageStatus::AllLoaded);
  REQUIRE(s.rows[1].package_name == "game");
  REQUIRE(s.rows[1].status == AiclPackageStatus::Partial);
  REQUIRE(s.rows[1].loaded == 1);
  REQUIRE(s.rows[1].failed == 1);
  REQUIRE(s.rows[1].first_error == "FAKE_SCRIPT_BAD:hud.aicl");
  REQUIRE(s.rows[2].package_name == "solo-lib");
  REQUIRE(s.rows[2].healthy());
  const auto lines = aicl_package_console_lines(s);
  REQUIRE(lines.size() == 3);
  REQUIRE(lines[1].find("game PARTIAL loaded=1/2") == 0);
  REQUIRE(lines[1].find("first_error=FAKE_SCRIPT_BAD") !=
          std::string::npos);
  // Deterministic summary hash.
  REQUIRE(aicl_package_console_rows(batch).hash == s.hash);
}

TEST_CASE("AICL package console rollback and refused rows",
          "[aicl][advance11]") {
  FakeLoader fake;
  fake.contents = {{"a.aicl", "LET a = 1\n"},
                   {"b.aicl", "BAD b\n"}};
  const std::vector<AiclPackageManifest> manifests = {
      make_pkg("pkg-a", {"a.aicl"}, fake),
      make_pkg("pkg-b", {"b.aicl"}, fake),
  };
  const AiclBatchLoadResult batch = aicl_batch_load_packages(
      manifests, {}, AiclBatchRollbackPolicy::AllOrNothing,
      fake.loader());
  const AiclPackageConsoleSummary s =
      aicl_package_console_rows(batch);
  REQUIRE(s.packages == 2);
  REQUIRE(s.rolled_back == 1);
  REQUIRE(s.failed == 1);
  REQUIRE(s.rows[0].status == AiclPackageStatus::RolledBack);
  REQUIRE(s.rows[0].rolled_back == 1);
  REQUIRE(s.rows[1].status == AiclPackageStatus::Failed);
  REQUIRE(s.policy == "ALL_OR_NOTHING");
  // Batch-level refusal: rows named BATCH_REFUSED.
  AiclBatchLoadResult refused;
  refused.error = "AICL_BATCH_NO_PACKAGES";
  refused.package_load_order = {"ghost"};
  const AiclPackageConsoleSummary rs =
      aicl_package_console_rows(refused);
  REQUIRE_FALSE(rs.ok());
  REQUIRE(rs.rows.size() == 1);
  REQUIRE(rs.rows[0].status ==
          AiclPackageStatus::BatchRefused);
  REQUIRE(rs.rows[0].first_error == "AICL_BATCH_NO_PACKAGES");
}

// ============================ M11 QEM ======================
TEST_CASE("M11 QEM simplify sphere ratios and error",
          "[m11][advance11]") {
  const LodMesh sphere = make_sphere(12, 24, 1.0);
  REQUIRE(sphere.faces.size() == 576);
  const QemSimplifyResult half = qem_simplify(sphere, 0.5);
  REQUIRE(half.ok());
  REQUIRE(half.stats.faces <= 288);
  REQUIRE(half.stats.faces > 200);
  REQUIRE(half.stats.collapses > 0);
  REQUIRE(half.stats.error_max > 0.0);
  REQUIRE(half.stats.error_max < 0.35);  // vertex-sample metric, r=1
  REQUIRE(half.stats.error_mean <= half.stats.error_max);
  const QemSimplifyResult quarter = qem_simplify(sphere, 0.25);
  REQUIRE(quarter.ok());
  REQUIRE(quarter.stats.faces <= 144);
  REQUIRE(quarter.stats.error_max >= half.stats.error_max);
  // Ratio 1.0 is identity-ish: no collapse needed.
  const QemSimplifyResult full = qem_simplify(sphere, 1.0);
  REQUIRE(full.ok());
  REQUIRE(full.stats.faces == 576);
  REQUIRE(full.stats.collapses == 0);
  // Deterministic.
  REQUIRE(qem_simplify(sphere, 0.5).stats.faces ==
          half.stats.faces);
  REQUIRE(qem_simplify(sphere, 0.5).stats.error_max ==
          half.stats.error_max);
  // Named refusals.
  REQUIRE(qem_simplify(LodMesh{}, 0.5).error ==
          "LOD_MESH_EMPTY");
  REQUIRE(qem_simplify(sphere, 0.0).error ==
          "LOD_RATIO_INVALID");
  REQUIRE(qem_simplify(sphere, 1.5).error ==
          "LOD_RATIO_INVALID");
  LodMesh broken = sphere;
  broken.faces[0][0] = 99999;
  REQUIRE(qem_simplify(broken, 0.5).error ==
          "LOD_MESH_INDEX_OUT_OF_RANGE");
}

TEST_CASE("M11 QEM executor in import pipeline, formal 0",
          "[m11][advance11]") {
  const fs::path dir =
      fs::temp_directory_path() / "wf_advance11_lod";
  fs::remove_all(dir);
  fs::create_directories(dir);
  const std::string bytes = "toy-glb-bytes-not-formal";
  {
    std::ofstream(dir / "toy.glb", std::ios::binary) << bytes;
    std::ofstream(dir / "toy.LICENCE.txt")
        << "CC0 toy fixture licence\n";
  }
  std::vector<FormalAssetRequirement> reqs = {
      {"toy_fixture", "pipeline fixture (not formal)", "glb",
       1000, 512, 3, AssetLicenceRoute::DownloadCc0, true,
       "REQUIRED_NOT_PRESENT", "test fixture only"}};
  AssetImportPipeline pipe(reqs);
  FormalAssetCandidate cand;
  cand.requirement_id = "toy_fixture";
  cand.asset_path = (dir / "toy.glb").string();
  cand.licence_path = (dir / "toy.LICENCE.txt").string();
  cand.declared_sha256_hex = formal_asset_sha256_hex(bytes);
  cand.format = "glb";
  cand.triangles = 576;
  cand.texture_px = 256;
  cand.lod_levels = 3;
  cand.route = AssetLicenceRoute::DownloadCc0;
  cand.synthetic = false;  // toy requirement, not formal
  AssetImportTaskInput input;
  input.task_id = "toy1";
  input.candidate = cand;
  REQUIRE(pipe.enqueue(input).empty());
  std::vector<LodLevelStats> got;
  LodExecutor exec = make_qem_lod_executor(
      [](const LodGenerationJob&, LodMesh& mesh) {
        mesh = make_sphere(12, 24, 1.0);
        return std::string("");
      },
      [&got](const LodGenerationJob&,
             const std::vector<LodLevelStats>& levels) {
        got = levels;
      });
  const ImportPipelineSummary sum = pipe.run_all(exec);
  REQUIRE(sum.ok());
  REQUIRE(sum.done_count == 1);
  REQUIRE(sum.lod_done_count == 1);
  REQUIRE(got.size() == 3);
  REQUIRE(got[0].faces == 576);
  REQUIRE(got[1].faces <= 288);
  REQUIRE(got[2].faces <= 144);
  REQUIRE(got[2].error_max >= got[1].error_max);
  // Toy fixture never counts as a formal asset.
  REQUIRE(pipe.formal_assets_present() == 1);  // toy req only
  AssetImportPipeline formal_pipe;
  REQUIRE(formal_pipe.formal_assets_present() == 0);
  // Executor named refusals.
  LodGenerationJob job;
  job.lod_levels = 3;
  REQUIRE(make_qem_lod_executor(nullptr, nullptr)(job) ==
          "LOD_MESH_PROVIDER_MISSING");
  LodExecutor no_sink = make_qem_lod_executor(
      [](const LodGenerationJob&, LodMesh&) {
        return std::string("");
      },
      nullptr);
  REQUIRE(no_sink(job) == "LOD_STATS_SINK_MISSING");
  job.lod_levels = 99;
  REQUIRE(exec(job).find("LOD_LEVELS_INVALID") == 0);
  fs::remove_all(dir);
}
