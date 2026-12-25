// M8-M11 advance fifteenth-cut tests (2026-12-26): M9
// named VbvProfile registry (default_2m bound 3.0M
// guaranteed / tight_2p5m bound 3.36M explicitly not
// guaranteed, sealed builtin, named refusals), M10
// full-film offset series peak-preserving downsample +
// stable JSON, M11 import batch queue (simulated-wave
// concurrency, failure isolation, deterministic summary,
// toy fixture formal_assets_present == 0). CPU software
// layer only; real GPU / vsync / hardware encode
// NOT_VERIFIED, carrier 0/4, template 0/7, READY NONE.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance15.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

// 65 s document, same shape as advance14: establishing
// hard cut, two dissolves, three hard cuts.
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

FullFilmAlignConfig film_cfg(double drift_ppm) {
  FullFilmAlignConfig cfg;
  cfg.dissolve.initial_shot = "shot_a";
  cfg.dissolve.align.refresh_hz = 60.0;
  cfg.dissolve.align.fps = 24.0;
  cfg.dissolve.align.duration_s = 65.0;
  cfg.dissolve.align.drift_ppm = drift_ppm;
  return cfg;
}

// Stored-entry ZIP builder, same toy shape as advance13/14.
std::vector<std::uint8_t> make_wmfproj(
    const std::string& manifest, const std::string& project) {
  std::vector<std::uint8_t> out;
  auto put16 = [&out](std::uint16_t v) {
    out.push_back(static_cast<std::uint8_t>(v));
    out.push_back(static_cast<std::uint8_t>(v >> 8));
  };
  auto put32 = [&out](std::uint32_t v) {
    for (int i = 0; i < 4; ++i)
      out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
  };
  auto entry = [&](const std::string& name,
                   const std::string& body) {
    put32(0x04034b50u);
    put16(20); put16(0); put16(0);
    put16(0); put16(0x21);
    put32(0);
    put32(static_cast<std::uint32_t>(body.size()));
    put32(static_cast<std::uint32_t>(body.size()));
    put16(static_cast<std::uint16_t>(name.size()));
    put16(0);
    out.insert(out.end(), name.begin(), name.end());
    out.insert(out.end(), body.begin(), body.end());
  };
  entry("manifest.json", manifest);
  entry("project.json", project);
  return out;
}

std::vector<std::uint8_t> toy_wmfproj() {
  const std::string project =
      "{\"schema_version\":\"wmf.project.v1\","
      "\"name\":\"toy_rock\","
      "\"license\":{\"spdx\":\"CC0-1.0\","
      "\"commercial_use\":\"allowed\"},\"meshes\":[],"
      "\"materials\":[]}";
  const std::string manifest =
      "{\"format\":\"wmfproj\",\"schema_version\":"
      "\"wmf.project.v1\",\"project_name\":\"toy_rock\","
      "\"content_sha256\":\"" +
      formal_asset_sha256_hex(project) +
      "\",\"producer\":{\"name\":\"WEFT MODEL FORGE\","
      "\"version\":\"0.1.0\"},\"versions\":{"
      "\"knowledge_version\":\"kb-2026-12-10.1\","
      "\"skill_version\":\"1\","
      "\"validation_rules_version\":\"1\"}}";
  return make_wmfproj(manifest, project);
}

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
    return static_cast<std::uint32_t>(
        r * segs + ((s % segs + segs) % segs));
  };
  for (int r = 0; r < rings; ++r)
    for (int s = 0; s < segs; ++s) {
      m.faces.push_back({idx(r, s), idx(r + 1, s), idx(r, s + 1)});
      m.faces.push_back(
          {idx(r, s + 1), idx(r + 1, s), idx(r + 1, s + 1)});
    }
  return m;
}

struct ToyFiles {
  fs::path dir;
  std::string asset_bytes = "toy-glb-bytes-not-formal";
  explicit ToyFiles(const std::string& name) {
    dir = fs::temp_directory_path() / name;
    fs::remove_all(dir);
    fs::create_directories(dir);
    std::ofstream(dir / "toy.glb", std::ios::binary)
        << asset_bytes;
    std::ofstream(dir / "toy.LICENCE.txt")
        << "CC0 toy fixture licence (not a formal asset)\n";
  }
  FormalAssetCandidate candidate(
      const std::string& requirement_id) const {
    FormalAssetCandidate c;
    c.requirement_id = requirement_id;
    c.asset_path = (dir / "toy.glb").string();
    c.licence_path = (dir / "toy.LICENCE.txt").string();
    c.declared_sha256_hex =
        formal_asset_sha256_hex(asset_bytes);
    c.format = "glb";
    c.triangles = 256;
    c.texture_px = 256;
    c.lod_levels = 3;
    c.route = AssetLicenceRoute::DownloadCc0;
    c.synthetic = false;  // toy requirement, not formal
    return c;
  }
};

std::vector<FormalAssetRequirement> toy_requirements(
    const std::vector<std::string>& ids) {
  std::vector<FormalAssetRequirement> out;
  for (const std::string& id : ids)
    out.push_back({id, "pipeline fixture (not formal)",
                   "glb", 1000, 512, 3,
                   AssetLicenceRoute::DownloadCc0, true,
                   "REQUIRED_NOT_PRESENT",
                   "test fixture only"});
  return out;
}

ImportBatchItem make_item(const ToyFiles& files,
                          const std::string& item_id,
                          const std::string& requirement_id,
                          int priority,
                          std::vector<LodLevelStats>* sink,
                          bool toy = true) {
  ImportBatchItem item;
  item.item_id = item_id;
  item.input.wmfproj_bytes = toy_wmfproj();
  item.input.task.task_id = item_id;
  item.input.task.candidate = files.candidate(requirement_id);
  item.input.qem_source_mesh = make_sphere(8, 16, 1.0);
  if (sink != nullptr)
    item.input.qem_stats_sink =
        [sink](const LodGenerationJob&,
               const std::vector<LodLevelStats>& levels) {
          *sink = levels;
        };
  item.input.toy_fixture_not_formal = toy;
  item.input.priority = priority;
  return item;
}

const ImportBatchItemResult* find_item(
    const ImportBatchReport& r, const std::string& id) {
  for (const ImportBatchItemResult& item : r.items)
    if (item.item_id == id) return &item;
  return nullptr;
}

}  // namespace

TEST_CASE("advance15 M9 VbvProfile registry builtin",
          "[advance15][m9]") {
  const VbvProfileRegistry reg = vbv_profile_registry_builtin();
  CHECK(reg.sealed());
  CHECK(reg.size() == 2);
  CHECK(reg.names() ==
        std::vector<std::string>{"default_2m", "tight_2p5m"});
  CHECK(reg.hash() == vbv_profile_registry_builtin().hash());
  CHECK(reg.hash() != 0);

  const VbvProfileLookup def = reg.default_entry();
  REQUIRE(def.ok());
  CHECK(def.entry.name == "default_2m");
  CHECK(def.entry.is_default);
  CHECK(def.entry.profile.bitrate_bps == 2'000'000);
  CHECK(def.entry.profile.maxrate_bps == 2'400'000);
  CHECK(def.entry.profile.bufsize_bits == 600'000);
  CHECK(def.entry.profile.window_cap_bps == 3'000'000);
  CHECK(def.entry.window_bound_bps == 3'000'000);
  CHECK(vbv_window_bound_bps(def.entry.profile) == 3'000'000);
  CHECK(def.entry.guarantees_window_cap);
  CHECK(validate_vbv_profile(def.entry.profile).ok());
  CHECK(def.entry.guarantee_note.find("guaranteed") !=
        std::string::npos);

  const VbvProfileLookup tight = vbv_profile_lookup("tight_2p5m");
  REQUIRE(tight.ok());
  CHECK_FALSE(tight.entry.is_default);
  CHECK(tight.entry.profile.bitrate_bps == 2'500'000);
  CHECK(tight.entry.profile.maxrate_bps == 2'800'000);
  CHECK(tight.entry.profile.bufsize_bits == 560'000);
  CHECK(tight.entry.profile.window_cap_bps == 3'000'000);
  CHECK(tight.entry.window_bound_bps == 3'360'000);
  // Bound 3.36M > cap 3.0M: window <= 3.0M NOT guaranteed,
  // annotated on the entry and by advance10 validation.
  CHECK_FALSE(tight.entry.guarantees_window_cap);
  CHECK(tight.entry.guarantee_note.find("NOT guaranteed") !=
        std::string::npos);
  const VbvValidation tv =
      validate_vbv_profile(tight.entry.profile);
  CHECK_FALSE(tv.ok());
  CHECK(tv.error.rfind("VBV_WINDOW_BOUND_EXCEEDS_CAP:"
                       "bound=3360000:cap=3000000",
                       0) == 0);
  CHECK(tv.suggested_max_bufsize_bits == 200'000);

  // Unknown name: named refusal listing the known names.
  const VbvProfileLookup unknown = reg.find("nope");
  CHECK_FALSE(unknown.ok());
  CHECK_FALSE(unknown.found);
  CHECK(unknown.error ==
        "VBV_PROFILE_UNKNOWN:nope:known=default_2m,tight_2p5m");
  CHECK(vbv_profile_lookup("").error ==
        "VBV_PROFILE_UNKNOWN::known=default_2m,tight_2p5m");

  // Sealed builtin: registration named-refused, unchanged.
  VbvProfileRegistry sealed_copy = reg;
  CHECK(sealed_copy.register_profile("extra", VbvProfile{},
                                     "note") ==
        "VBV_PROFILE_REGISTRY_IMMUTABLE:extra");
  CHECK(sealed_copy.size() == 2);
  CHECK(sealed_copy.hash() == reg.hash());
}

TEST_CASE("advance15 M9 VbvProfile registry custom refusals",
          "[advance15][m9]") {
  VbvProfileRegistry reg;
  CHECK_FALSE(reg.sealed());
  CHECK(reg.default_entry().error == "VBV_PROFILE_NO_DEFAULT");
  // Bound-exceeds-cap alone: accepted, guarantee disclosed
  // as false on the entry.
  VbvProfile loose;
  loose.bitrate_bps = 2'500'000;
  loose.maxrate_bps = 2'800'000;
  loose.bufsize_bits = 560'000;
  CHECK(reg.register_profile("loose", loose, "not guaranteed")
            .empty());
  const VbvProfileLookup loose_entry = reg.find("loose");
  REQUIRE(loose_entry.ok());
  CHECK_FALSE(loose_entry.entry.guarantees_window_cap);
  CHECK(loose_entry.entry.window_bound_bps == 3'360'000);
  // Duplicate / empty / structurally invalid: named.
  CHECK(reg.register_profile("loose", loose, "again") ==
        "VBV_PROFILE_DUPLICATE:loose");
  CHECK(reg.register_profile("", loose, "x") ==
        "VBV_PROFILE_NAME_EMPTY");
  VbvProfile bad;
  bad.bitrate_bps = 0;
  CHECK(reg.register_profile("bad", bad, "x") ==
        "VBV_PROFILE_INVALID:bad:VBV_BITRATE_INVALID");
  VbvProfile under;
  under.bitrate_bps = 3'000'000;  // maxrate 2.4M below avg
  CHECK(reg.register_profile("under", under, "x") ==
        "VBV_PROFILE_INVALID:under:VBV_MAXRATE_BELOW_BITRATE");
  CHECK(reg.size() == 1);  // refusals registered nothing
  // One default only.
  CHECK(reg.register_profile("main", VbvProfile{}, "g",
                             /*is_default=*/true)
            .empty());
  CHECK(reg.register_profile("other", VbvProfile{}, "g",
                             /*is_default=*/true) ==
        "VBV_PROFILE_DEFAULT_DUPLICATE:other");
  CHECK(reg.default_entry().entry.name == "main");
  CHECK(reg.names() ==
        std::vector<std::string>{"loose", "main"});
  CHECK(reg.hash() != vbv_profile_registry_builtin().hash());
}

TEST_CASE("advance15 M10 offset series downsample peaks",
          "[advance15][m10]") {
  const double offsets[10] = {0, 10, -30, 5, 5,
                              5, 5,  5,   40, -5};
  std::vector<AvOffsetSample> samples;
  for (int i = 0; i < 10; ++i) {
    AvOffsetSample s;
    s.t_s = i * 0.5;
    s.offset_ms = offsets[i];
    s.dissolving = i >= 2 && i <= 3;
    samples.push_back(s);
  }
  const AvOffsetSeriesViz viz =
      downsample_av_offset_series(samples, 2);
  REQUIRE(viz.ok());
  CHECK(std::string(av_series_downsample_strategy_name(
            viz.strategy)) ==
        "MIN_MAX_MEAN_PEAK_PRESERVING");
  CHECK(viz.source_samples == 10);
  CHECK(viz.target_points == 2);
  CHECK(viz.downsampled);
  REQUIRE(viz.points.size() == 2);
  // Bucket 0: [0,10,-30,5,5] peak -30 survives the mean.
  CHECK(viz.points[0].count == 5);
  CHECK(viz.points[0].t_start_s == 0.0);
  CHECK(viz.points[0].t_end_s == 2.0);
  CHECK(viz.points[0].min_ms == -30.0);
  CHECK(viz.points[0].max_ms == 10.0);
  CHECK(viz.points[0].mean_ms == Catch::Approx(-2.0));
  CHECK(viz.points[0].peak_ms == -30.0);
  CHECK(viz.points[0].dissolving_count == 2);
  // Bucket 1: [5,5,5,40,-5] peak +40 survives.
  CHECK(viz.points[1].count == 5);
  CHECK(viz.points[1].min_ms == -5.0);
  CHECK(viz.points[1].max_ms == 40.0);
  CHECK(viz.points[1].mean_ms == Catch::Approx(10.0));
  CHECK(viz.points[1].peak_ms == 40.0);
  CHECK(viz.points[1].dissolving_count == 0);
  CHECK(viz.source_min_ms == -30.0);
  CHECK(viz.source_max_ms == 40.0);
  CHECK(viz.source_mean_ms == Catch::Approx(4.0));
  CHECK(viz.source_peak_ms == 40.0);

  // Deterministic hash + stable JSON key order.
  const AvOffsetSeriesViz again =
      downsample_av_offset_series(samples, 2);
  CHECK(again.hash == viz.hash);
  const std::string json = av_offset_series_viz_json(viz, "t");
  CHECK(json == av_offset_series_viz_json(again, "t"));
  const std::size_t p_format = json.find("\"format\"");
  const std::size_t p_strategy = json.find("\"strategy\"");
  const std::size_t p_points = json.find("\"points\"");
  const std::size_t p_hash = json.rfind("\"hash\"");
  CHECK(p_format < p_strategy);
  CHECK(p_strategy < p_points);
  CHECK(p_points < p_hash);
  CHECK(json.find("\"format\":\"wf-av-offset-series\"") !=
        std::string::npos);
  CHECK(json.find("\"peak_ms\":-30.0000") !=
        std::string::npos);
  CHECK(json.find("\"peak_ms\":40.0000") != std::string::npos);
  CHECK(json.find("\"downsampled\":true") !=
        std::string::npos);

  // Target >= source: disclosed, one bucket per sample.
  const AvOffsetSeriesViz full =
      downsample_av_offset_series(samples, 25);
  REQUIRE(full.ok());
  CHECK_FALSE(full.downsampled);
  REQUIRE(full.points.size() == 10);
  CHECK(full.points[2].count == 1);
  CHECK(full.points[2].peak_ms == -30.0);
  CHECK(full.points[8].peak_ms == 40.0);
  // Target 1: single bucket, global peak preserved.
  const AvOffsetSeriesViz one =
      downsample_av_offset_series(samples, 1);
  REQUIRE(one.ok());
  REQUIRE(one.points.size() == 1);
  CHECK(one.points[0].count == 10);
  CHECK(one.points[0].peak_ms == 40.0);
  CHECK(one.points[0].min_ms == -30.0);
  CHECK(one.hash != viz.hash);

  // Named refusals; failed JSON carries no points.
  CHECK(downsample_av_offset_series({}, 10).error ==
        "AV_SERIES_EMPTY");
  CHECK(downsample_av_offset_series(samples, 0).error ==
        "AV_SERIES_TARGET_POINTS_INVALID:0");
  CHECK(downsample_av_offset_series(samples, -3).error ==
        "AV_SERIES_TARGET_POINTS_INVALID:-3");
  std::vector<AvOffsetSample> nan_samples = samples;
  nan_samples[4].offset_ms =
      std::numeric_limits<double>::quiet_NaN();
  CHECK(downsample_av_offset_series(nan_samples, 2).error ==
        "AV_SERIES_SAMPLE_NONFINITE:4");
  std::vector<AvOffsetSample> backwards = samples;
  backwards[6].t_s = 0.0;
  CHECK(downsample_av_offset_series(backwards, 2).error ==
        "AV_SERIES_TIME_NOT_MONOTONIC:6");
  const std::string bad_json = av_offset_series_viz_json(
      downsample_av_offset_series({}, 10));
  CHECK(bad_json.find("AV_SERIES_EMPTY") !=
        std::string::npos);
  CHECK(bad_json.find("\"points\"") == std::string::npos);
}

TEST_CASE("advance15 M10 full-film series viz wiring",
          "[advance15][m10]") {
  const FullFilmOffsetSeries series =
      build_full_film_offset_series(doc_65s(), film_cfg(300.0));
  REQUIRE(series.ok());
  CHECK(series.report.hard_cuts == 3);
  CHECK(series.report.dissolve_transitions == 2);
  REQUIRE(series.samples.size() == 3900);  // 65 s x 60 Hz
  CHECK(series.samples.front().t_s == 0.0);
  CHECK(series.samples.back().t_s ==
        Catch::Approx(3899.0 / 60.0));
  std::int64_t dissolving = 0;
  double peak_abs = 0.0;
  for (const AvOffsetSample& s : series.samples) {
    if (s.dissolving) ++dissolving;
    peak_abs = std::max(peak_abs, std::abs(s.offset_ms));
  }
  CHECK(dissolving == series.report.presentation.dissolve.count);
  CHECK(dissolving == 204);
  CHECK(peak_abs == Catch::Approx(
                        series.report.presentation.overall
                            .max_abs_ms)
                        .margin(1e-9));

  const AvOffsetSeriesViz viz =
      downsample_av_offset_series(series.samples, 130);
  REQUIRE(viz.ok());
  REQUIRE(viz.points.size() == 130);
  std::int64_t total = 0;
  std::int64_t viz_dissolving = 0;
  double viz_peak_abs = 0.0;
  for (const AvOffsetBucket& p : viz.points) {
    CHECK(p.count == 30);
    CHECK(p.min_ms <= p.mean_ms);
    CHECK(p.mean_ms <= p.max_ms);
    total += p.count;
    viz_dissolving += p.dissolving_count;
    viz_peak_abs =
        std::max(viz_peak_abs, std::abs(p.peak_ms));
  }
  CHECK(total == 3900);
  CHECK(viz_dissolving == 204);
  // Peak preservation end to end: downsampled peak is
  // the true full-film peak, not an averaged-down value.
  CHECK(viz_peak_abs == Catch::Approx(peak_abs).margin(1e-9));
  CHECK(std::abs(viz.source_peak_ms) ==
        Catch::Approx(peak_abs).margin(1e-9));

  const std::string json =
      full_film_offset_series_viz_json(series, viz, "film65");
  CHECK(json.find("\"label\":\"film65\"") !=
        std::string::npos);
  CHECK(json.find("\"full_film\":{\"duration_s\":65.0000") !=
        std::string::npos);
  CHECK(json.find("\"drift_ppm\":300.0000") !=
        std::string::npos);
  CHECK(json.find("\"hard_cuts\":3") != std::string::npos);
  CHECK(json.find("\"report_hash\":\"") !=
        std::string::npos);
  CHECK(json.find("\"source_samples\":3900") !=
        std::string::npos);
  CHECK(json.find("\"target_points\":130") !=
        std::string::npos);

  // Deterministic rebuild: same series/viz hashes + JSON.
  const FullFilmOffsetSeries series2 =
      build_full_film_offset_series(doc_65s(), film_cfg(300.0));
  CHECK(series2.hash == series.hash);
  CHECK(series2.report.hash == series.report.hash);
  const AvOffsetSeriesViz viz2 =
      downsample_av_offset_series(series2.samples, 130);
  CHECK(viz2.hash == viz.hash);
  CHECK(full_film_offset_series_viz_json(series2, viz2,
                                         "film65") == json);
  // Zero drift is a different series.
  CHECK(build_full_film_offset_series(doc_65s(), film_cfg(0.0))
            .hash != series.hash);

  // Illegal film config propagates by name; no points.
  FullFilmAlignConfig short_cfg = film_cfg(0.0);
  short_cfg.dissolve.align.duration_s = 30.0;
  const FullFilmOffsetSeries bad =
      build_full_film_offset_series(doc_65s(), short_cfg);
  CHECK(bad.error == "FULL_FILM_DURATION_BELOW_60S:30.000");
  CHECK(bad.samples.empty());
  const std::string bad_json =
      full_film_offset_series_viz_json(bad, viz);
  CHECK(bad_json.find("FULL_FILM_DURATION_BELOW_60S") !=
        std::string::npos);
  CHECK(bad_json.find("\"points\"") == std::string::npos);
  CHECK(downsample_av_offset_series(series.samples, 0).error ==
        "AV_SERIES_TARGET_POINTS_INVALID:0");
}

TEST_CASE("advance15 M11 import batch queue toy e2e",
          "[advance15][m11]") {
  ToyFiles files("wf_advance15_batch");
  auto build_items = [&](std::vector<LodLevelStats>* sink_a,
                         std::vector<LodLevelStats>* sink_d) {
    std::vector<ImportBatchItem> items;
    items.push_back(
        make_item(files, "good_a", "toy_a", 1, sink_a));
    ImportBatchItem bad =
        make_item(files, "bad_pack", "toy_b", 9, sink_a);
    bad.input.wmfproj_bytes = {'n', 'o', 'p', 'e'};
    items.push_back(bad);
    ImportBatchItem synth =
        make_item(files, "synth_c", "toy_c", 5, sink_a);
    synth.input.task.candidate.synthetic = true;
    items.push_back(synth);
    items.push_back(
        make_item(files, "good_d", "toy_d", 1, sink_d));
    // No stats sink: gate passes, LOD stage fails by name.
    items.push_back(
        make_item(files, "lodfail_e", "toy_e", 3, nullptr));
    return items;
  };
  const std::vector<std::string> reqs = {"toy_a", "toy_b",
                                         "toy_c", "toy_d",
                                         "toy_e"};

  std::vector<LodLevelStats> levels_a;
  std::vector<LodLevelStats> levels_d;
  AssetImportPipeline pipe(toy_requirements(reqs));
  ImportBatchConfig cfg;
  cfg.concurrency_limit = 2;
  const ImportBatchReport r =
      run_import_batch(pipe, build_items(&levels_a, &levels_d),
                       cfg);
  REQUIRE(r.ok());
  CHECK_FALSE(r.all_succeeded());
  CHECK(r.schedule_model == "SIMULATED_WAVES_NO_THREADS");
  CHECK(r.concurrency_limit == 2);
  CHECK(r.effective_concurrency == 2);
  CHECK(r.waves == 3);
  CHECK(r.max_in_flight_simulated == 2);
  // Schedule: priority desc, item_id asc -- the three
  // failures run first, both goods still succeed after
  // them (failure isolation, not fail-fast).
  CHECK(r.schedule_order ==
        std::vector<std::string>{"bad_pack", "synth_c",
                                 "lodfail_e", "good_a",
                                 "good_d"});
  CHECK(r.total == 5);
  CHECK(r.succeeded == 2);
  CHECK(r.failed == 3);
  // Report items sorted by item_id.
  REQUIRE(r.items.size() == 5);
  CHECK(r.items[0].item_id == "bad_pack");
  CHECK(r.items[1].item_id == "good_a");
  CHECK(r.items[2].item_id == "good_d");
  CHECK(r.items[3].item_id == "lodfail_e");
  CHECK(r.items[4].item_id == "synth_c");
  CHECK(find_item(r, "bad_pack")->wave == 0);
  CHECK(find_item(r, "synth_c")->slot == 1);
  CHECK(find_item(r, "good_d")->wave == 2);
  CHECK(find_item(r, "good_d")->schedule_index == 4);
  // Per-asset named stage/reason.
  CHECK(find_item(r, "bad_pack")->result.stage ==
        WmfprojImportStage::Validation);
  CHECK(find_item(r, "bad_pack")->result.error ==
        "WMFPROJ_IMPORT_VALIDATION_FAILED:WMFPROJ_NOT_ZIP");
  CHECK(find_item(r, "synth_c")->result.stage ==
        WmfprojImportStage::Gate);
  CHECK(find_item(r, "synth_c")->result.error ==
        "WMFPROJ_IMPORT_GATE_REFUSED:"
        "SYNTHETIC_NOT_FORMAL:toy_c");
  CHECK(find_item(r, "lodfail_e")->result.stage ==
        WmfprojImportStage::Lod);
  CHECK(find_item(r, "lodfail_e")->result.error ==
        "WMFPROJ_IMPORT_LOD_FAILED:LOD_STATS_SINK_MISSING");
  CHECK(find_item(r, "good_a")->result.ok());
  CHECK(find_item(r, "good_d")->result.ok());
  CHECK(find_item(r, "good_d")->result.stage ==
        WmfprojImportStage::Complete);
  // QEM executor really ran for both goods (256-face toy).
  REQUIRE(levels_a.size() == 3);
  CHECK(levels_a[0].faces == 256);
  REQUIRE(levels_d.size() == 3);
  CHECK(levels_d[0].faces == 256);
  // Summary counts, deterministic map order.
  CHECK(r.stage_counts.size() == 4);
  CHECK(r.stage_counts.at("VALIDATION") == 1);
  CHECK(r.stage_counts.at("GATE") == 1);
  CHECK(r.stage_counts.at("LOD") == 1);
  CHECK(r.stage_counts.at("COMPLETE") == 2);
  CHECK(r.failure_reason_counts.size() == 3);
  for (const auto& [reason, count] : r.failure_reason_counts)
    CHECK(count == 1);
  CHECK(r.failure_reason_counts.count(
            "WMFPROJ_IMPORT_GATE_REFUSED:"
            "SYNTHETIC_NOT_FORMAL:toy_c") == 1);
  // Toy batch: formal stays 0; pipeline present counts
  // the two goods plus lodfail_e (gate-registered before
  // its LOD failure), disclosed as toy-only.
  CHECK(r.toy_fixture_not_formal);
  CHECK(r.formal_assets_present == 0);
  CHECK(r.pipeline_present_count == 3);
  AssetImportPipeline formal_pipe;
  CHECK(formal_pipe.formal_assets_present() == 0);

  // Deterministic: identical fresh batch, identical hash.
  std::vector<LodLevelStats> levels_a2;
  std::vector<LodLevelStats> levels_d2;
  AssetImportPipeline pipe2(toy_requirements(reqs));
  const ImportBatchReport r2 = run_import_batch(
      pipe2, build_items(&levels_a2, &levels_d2), cfg);
  REQUIRE(r2.ok());
  CHECK(r2.hash == r.hash);
  CHECK(r2.schedule_order == r.schedule_order);
  // Concurrency 1: same outcomes (isolation invariant),
  // different schedule shape.
  std::vector<LodLevelStats> levels_a3;
  std::vector<LodLevelStats> levels_d3;
  AssetImportPipeline pipe3(toy_requirements(reqs));
  ImportBatchConfig serial;
  serial.concurrency_limit = 1;
  const ImportBatchReport r3 = run_import_batch(
      pipe3, build_items(&levels_a3, &levels_d3), serial);
  REQUIRE(r3.ok());
  CHECK(r3.succeeded == r.succeeded);
  CHECK(r3.failed == r.failed);
  CHECK(r3.waves == 5);
  CHECK(r3.max_in_flight_simulated == 1);
  CHECK(r3.formal_assets_present == 0);
  CHECK(r3.hash != r.hash);
  // Concurrency above batch size clamps to the batch.
  std::vector<LodLevelStats> levels_a4;
  std::vector<LodLevelStats> levels_d4;
  AssetImportPipeline pipe4(toy_requirements(reqs));
  ImportBatchConfig wide;
  wide.concurrency_limit = 99;
  const ImportBatchReport r4 = run_import_batch(
      pipe4, build_items(&levels_a4, &levels_d4), wide);
  REQUIRE(r4.ok());
  CHECK(r4.effective_concurrency == 5);
  CHECK(r4.waves == 1);
  CHECK(r4.succeeded == 2);
}

TEST_CASE("advance15 M11 batch formal pipeline stays zero",
          "[advance15][m11]") {
  ToyFiles files("wf_advance15_formal");
  std::vector<LodLevelStats> levels;
  AssetImportPipeline pipe;  // Diamond Beach formal reqs
  std::vector<ImportBatchItem> items;
  ImportBatchItem synth = make_item(files, "synth_formal",
                                    "ice_chunk_hero", 2,
                                    &levels, /*toy=*/false);
  synth.input.task.candidate.synthetic = true;
  items.push_back(synth);
  ImportBatchItem bad = make_item(files, "bad_formal",
                                  "ice_chunk_hero", 1, &levels,
                                  /*toy=*/false);
  bad.input.wmfproj_bytes = {'n', 'o', 'p', 'e'};
  items.push_back(bad);
  ImportBatchConfig cfg;
  cfg.concurrency_limit = 2;
  const ImportBatchReport r = run_import_batch(pipe, items, cfg);
  REQUIRE(r.ok());
  CHECK(r.succeeded == 0);
  CHECK(r.failed == 2);
  CHECK_FALSE(r.toy_fixture_not_formal);
  CHECK(r.formal_assets_present == 0);
  CHECK(r.pipeline_present_count == 0);
  CHECK(pipe.formal_assets_present() == 0);
  CHECK(pipe.lod_jobs().empty());
}

TEST_CASE("advance15 M11 batch shape refusals",
          "[advance15][m11]") {
  ToyFiles files("wf_advance15_refuse");
  std::vector<LodLevelStats> levels;
  const std::vector<std::string> reqs = {"toy_a", "toy_b"};
  auto one_item = [&]() {
    return std::vector<ImportBatchItem>{
        make_item(files, "good_a", "toy_a", 0, &levels)};
  };
  {
    AssetImportPipeline pipe(toy_requirements(reqs));
    CHECK(run_import_batch(pipe, {}).error ==
          "IMPORT_BATCH_EMPTY");
    CHECK(pipe.tasks().empty());
  }
  {
    AssetImportPipeline pipe(toy_requirements(reqs));
    ImportBatchConfig cfg;
    cfg.concurrency_limit = 0;
    CHECK(run_import_batch(pipe, one_item(), cfg).error ==
          "IMPORT_BATCH_CONCURRENCY_INVALID:0");
    cfg.concurrency_limit = -2;
    CHECK(run_import_batch(pipe, one_item(), cfg).error ==
          "IMPORT_BATCH_CONCURRENCY_INVALID:-2");
    CHECK(pipe.tasks().empty());
  }
  {
    AssetImportPipeline pipe(toy_requirements(reqs));
    std::vector<ImportBatchItem> items = one_item();
    items.push_back(
        make_item(files, "good_a", "toy_b", 0, &levels));
    CHECK(run_import_batch(pipe, items).error ==
          "IMPORT_BATCH_DUPLICATE_ITEM:good_a");
    CHECK(pipe.tasks().empty());
  }
  {
    AssetImportPipeline pipe(toy_requirements(reqs));
    std::vector<ImportBatchItem> items = one_item();
    items[0].item_id = "renamed";
    CHECK(run_import_batch(pipe, items).error ==
          "IMPORT_BATCH_ITEM_TASK_MISMATCH:renamed:good_a");
    items[0].item_id = "";
    CHECK(run_import_batch(pipe, items).error ==
          "IMPORT_BATCH_ITEM_ID_EMPTY");
    CHECK(pipe.tasks().empty());
  }
  {
    AssetImportPipeline pipe(toy_requirements(reqs));
    std::vector<ImportBatchItem> items = one_item();
    items.push_back(make_item(files, "formal_b", "toy_b", 0,
                              &levels, /*toy=*/false));
    CHECK(run_import_batch(pipe, items).error ==
          "IMPORT_BATCH_MIXED_TOY_AND_FORMAL");
    CHECK(pipe.tasks().empty());
    CHECK(pipe.formal_assets_present() == 0);
  }
  {
    // Busy pipeline: whole batch refused, queue intact.
    AssetImportPipeline pipe(toy_requirements(reqs));
    AssetImportTaskInput first;
    first.task_id = "earlier";
    first.candidate = files.candidate("toy_a");
    REQUIRE(pipe.enqueue(first).empty());
    CHECK(run_import_batch(pipe, one_item()).error ==
          "IMPORT_BATCH_PIPELINE_NOT_IDLE");
    CHECK(pipe.tasks().size() == 1);
    CHECK(pipe.lod_jobs().empty());
  }
}
