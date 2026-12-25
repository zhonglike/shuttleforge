// M8-M11 advance sixteenth-cut tests (2026-12-26): M10
// AV offset series standalone SVG export (mean polyline,
// min/max band, peak points, zero line, axis labels,
// title XML-escaping, named refusals, determinism), M11
// import batch on a real bounded thread pool (per-job
// pipeline instances, deterministic summary, canonical
// hash identical to the advance15 serial executor and
// across worker counts, failure + exception isolation,
// toy fixture formal_assets_present == 0). Self-contained
// main (single TU, no Catch) so the same file also runs
// under ThreadSanitizer. CPU software layer only; real
// GPU / vsync NOT_VERIFIED, carrier 0/4, template 0/7,
// READY NONE.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance16.cpp -pthread -o /tmp/t16
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance16.h"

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

bool approx(double a, double b, double eps = 1e-9) {
  return std::abs(a - b) <= eps;
}

std::size_t count_occurrences(const std::string& hay,
                              const std::string& needle) {
  std::size_t n = 0;
  for (std::size_t pos = hay.find(needle);
       pos != std::string::npos;
       pos = hay.find(needle, pos + needle.size()))
    ++n;
  return n;
}

// ---- toy import fixtures (same shape as advance15) ----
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
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    std::ofstream(dir / "toy.glb", std::ios::binary)
        << asset_bytes;
    std::ofstream(dir / "toy.LICENCE.txt")
        << "CC0 toy fixture licence (not a formal asset)\n";
  }
  ~ToyFiles() {
    std::error_code ec;
    fs::remove_all(dir, ec);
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

const ImportBatchThreadedItemResult* find_threaded(
    const ImportBatchThreadedReport& r,
    const std::string& id) {
  for (const ImportBatchThreadedItemResult& item : r.items)
    if (item.base.item_id == id) return &item;
  return nullptr;
}

// ---- M10 SVG ----
void test_svg_basic() {
  std::vector<AvOffsetSample> samples;
  const double offsets[10] = {0, 10, -30, 5, 5,
                              -5, 0, 40, 10, 5};
  for (int i = 0; i < 10; ++i)
    samples.push_back({i * 0.5, offsets[i], i < 2});
  const AvOffsetSeriesViz viz =
      downsample_av_offset_series(samples, 2);
  CHECK(viz.ok());
  const AvOffsetSvg svg = av_offset_series_svg(viz);
  CHECK(svg.ok());
  CHECK(svg.error.empty());
  CHECK(svg.point_count == 2);
  CHECK((svg.width == 960 && svg.height == 420));
  CHECK(svg.title == "AV offset (ms) vs t (s)");
  CHECK(svg.svg.rfind("<?xml version=\"1.0\"", 0) == 0);
  CHECK(svg.svg.find("<svg xmlns=") != std::string::npos);
  CHECK(svg.svg.find("</svg>\n") != std::string::npos);
  // No script, no external reference: a file artifact,
  // not a web runtime.
  CHECK(svg.svg.find("<script") == std::string::npos);
  CHECK(svg.svg.find("href") == std::string::npos);
  CHECK(svg.svg.find("id=\"mean-line\"") !=
        std::string::npos);
  CHECK(svg.svg.find("id=\"min-max-band\"") !=
        std::string::npos);
  CHECK(svg.svg.find("id=\"zero-line\"") !=
        std::string::npos);
  CHECK(count_occurrences(svg.svg, "class=\"peak-point\"") ==
        2);
  CHECK(svg.svg.find("offset (ms)") != std::string::npos);
  CHECK(svg.svg.find("t (s)") != std::string::npos);
  CHECK(svg.svg.find("min/max band") != std::string::npos);
  CHECK(svg.svg.find("MIN_MAX_MEAN_PEAK_PRESERVING") !=
        std::string::npos);
  // Peak is the +40 bucket extreme, above the zero line
  // (smaller pixel y); zero inside the y domain.
  CHECK(svg.peak_ms == 40.0);
  CHECK(svg.peak_y_px < svg.zero_y_px);
  CHECK((svg.y_min_ms < 0.0 && svg.y_max_ms > 40.0));
  CHECK(approx(svg.t_min_s, 0.0));
  CHECK(approx(svg.t_max_s, 4.5));
  // Band polygon carries 2 points per bucket.
  const std::size_t band = svg.svg.find("id=\"min-max-band\"");
  const std::size_t pts = svg.svg.find("points=\"", band);
  const std::size_t pts_end = svg.svg.find('"', pts + 8);
  CHECK(count_occurrences(
            svg.svg.substr(pts, pts_end - pts), ",") == 4);
  // Deterministic: same viz, byte-identical document.
  const AvOffsetSvg again = av_offset_series_svg(viz);
  CHECK(again.svg == svg.svg);
  CHECK(again.hash == svg.hash);
  CHECK(svg.hash != 0);
  // Custom size/title honoured.
  AvOffsetSvgConfig cfg;
  cfg.width = 640;
  cfg.height = 300;
  cfg.title = "film65 drift +300ppm";
  const AvOffsetSvg custom = av_offset_series_svg(viz, cfg);
  CHECK(custom.ok());
  CHECK((custom.width == 640 && custom.height == 300));
  CHECK(custom.svg.find("film65 drift +300ppm") !=
        std::string::npos);
  CHECK(custom.hash != svg.hash);
}

void test_svg_escaping_and_refusals() {
  const std::vector<AvOffsetSample> samples = {
      {0.0, 1.0, false}, {1.0, -2.0, false}};
  const AvOffsetSeriesViz viz =
      downsample_av_offset_series(samples, 2);
  CHECK(viz.ok());
  AvOffsetSvgConfig cfg;
  cfg.title = "<script>alert(\"x\")</script> & 'y'\nline2";
  const AvOffsetSvg svg = av_offset_series_svg(viz, cfg);
  CHECK(svg.ok());
  CHECK(svg.svg.find("<script>") == std::string::npos);
  CHECK(svg.svg.find("&lt;script&gt;") !=
        std::string::npos);
  CHECK(svg.svg.find("&quot;x&quot;") !=
        std::string::npos);
  CHECK(svg.svg.find("&amp;") != std::string::npos);
  CHECK(svg.svg.find("&apos;y&apos;") !=
        std::string::npos);
  // Newline folded: title stays on its own lines.
  CHECK(svg.svg.find("'y' line2") == std::string::npos);
  CHECK(svg.svg.find("&apos;y&apos; line2") !=
        std::string::npos);

  // Failed viz: named source error, no partial document.
  const AvOffsetSeriesViz empty =
      downsample_av_offset_series({}, 10);
  const AvOffsetSvg from_empty = av_offset_series_svg(empty);
  CHECK(!from_empty.ok());
  CHECK(from_empty.error ==
        "AV_OFFSET_SVG_SOURCE_ERROR:AV_SERIES_EMPTY");
  CHECK(from_empty.svg.empty());
  // Ok-but-pointless viz (hand-built): named empty.
  AvOffsetSeriesViz no_points;
  const AvOffsetSvg np = av_offset_series_svg(no_points);
  CHECK(np.error == "AV_OFFSET_SVG_EMPTY");
  CHECK(np.svg.empty());
  // Structurally invalid bucket: mean outside min/max.
  AvOffsetSeriesViz bad = viz;
  bad.points[0].mean_ms = bad.points[0].max_ms + 5.0;
  const AvOffsetSvg bb = av_offset_series_svg(bad);
  CHECK(bb.error ==
        "AV_OFFSET_SVG_BUCKET_INVALID:0:MEAN_OUTSIDE_MIN_MAX");
  CHECK(bb.svg.empty());
  AvOffsetSeriesViz nan_viz = viz;
  nan_viz.points[1].peak_ms =
      std::numeric_limits<double>::quiet_NaN();
  CHECK(av_offset_series_svg(nan_viz).error ==
        "AV_OFFSET_SVG_BUCKET_INVALID:1:NONFINITE");
  AvOffsetSeriesViz backwards = viz;
  backwards.points[1].t_start_s = -1.0;
  backwards.points[1].t_end_s = -0.5;
  CHECK(av_offset_series_svg(backwards).error ==
        "AV_OFFSET_SVG_BUCKET_INVALID:1:TIME_NOT_MONOTONIC");
  // Canvas size refusals.
  AvOffsetSvgConfig small;
  small.width = 199;
  CHECK(av_offset_series_svg(viz, small).error ==
        "AV_OFFSET_SVG_SIZE_INVALID:199x420");
  AvOffsetSvgConfig huge;
  huge.height = 4001;
  CHECK(av_offset_series_svg(viz, huge).error ==
        "AV_OFFSET_SVG_SIZE_INVALID:960x4001");
  // Flat zero series: finite span, peak on the zero line.
  const AvOffsetSeriesViz flat = downsample_av_offset_series(
      {{0.0, 0.0, false}, {1.0, 0.0, false}}, 1);
  const AvOffsetSvg flat_svg = av_offset_series_svg(flat);
  CHECK(flat_svg.ok());
  CHECK(flat_svg.point_count == 1);
  CHECK(flat_svg.peak_ms == 0.0);
  CHECK(approx(flat_svg.peak_y_px, flat_svg.zero_y_px));
  CHECK((flat_svg.y_min_ms < 0.0 && flat_svg.y_max_ms > 0.0));
}

// ---- M11 threaded batch ----
std::vector<ImportBatchItem> build_mixed_items(
    const ToyFiles& files,
    std::vector<LodLevelStats>* sink_a,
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
  items.push_back(
      make_item(files, "lodfail_e", "toy_e", 3, nullptr));
  return items;
}

void test_threaded_matches_serial() {
  ToyFiles files("wf_advance16_threaded");
  const std::vector<std::string> reqs = {"toy_a", "toy_b",
                                         "toy_c", "toy_d",
                                         "toy_e"};
  // Serial reference (advance15 executor).
  std::vector<LodLevelStats> serial_a, serial_d;
  AssetImportPipeline serial_pipe(toy_requirements(reqs));
  ImportBatchConfig serial_cfg;
  serial_cfg.concurrency_limit = 2;
  const ImportBatchReport serial = run_import_batch(
      serial_pipe,
      build_mixed_items(files, &serial_a, &serial_d),
      serial_cfg);
  CHECK(serial.ok());
  CHECK((serial.succeeded == 2 && serial.failed == 3));
  CHECK(serial.formal_assets_present == 0);

  // Threaded, 3 real workers, same batch.
  std::vector<LodLevelStats> levels_a, levels_d;
  ImportBatchThreadedConfig cfg;
  cfg.workers = 3;
  const ImportBatchThreadedReport r =
      run_import_batch_threaded(
          build_mixed_items(files, &levels_a, &levels_d), cfg,
          toy_requirements(reqs));
  CHECK(r.ok());
  CHECK(!r.all_succeeded());
  CHECK(r.schedule_model ==
        "REAL_THREAD_POOL_PER_JOB_PIPELINE");
  CHECK(r.workers_requested == 3);
  CHECK(r.workers_effective == 3);
  CHECK(r.max_concurrent_observed >= 1);
  CHECK(r.max_concurrent_observed <= 3);
  CHECK(r.schedule_order == serial.schedule_order);
  CHECK((r.total == 5 && r.succeeded == 2 && r.failed == 3));
  CHECK(r.items.size() == 5);
  CHECK(r.items[0].base.item_id == "bad_pack");
  CHECK(r.items[4].base.item_id == "synth_c");
  // Item-for-item identical outcomes to serial.
  for (const ImportBatchItemResult& s : serial.items) {
    const ImportBatchThreadedItemResult* t =
        find_threaded(r, s.item_id);
    CHECK(t != nullptr);
    if (t == nullptr) continue;
    CHECK(t->base.schedule_index == s.schedule_index);
    CHECK(t->base.result.stage == s.result.stage);
    CHECK(t->base.result.error == s.result.error);
    CHECK(t->base.result.events == s.result.events);
    CHECK(t->base.result.gate_passed ==
          s.result.gate_passed);
    CHECK(t->base.result.lod_done == s.result.lod_done);
    CHECK(t->exception_error.empty());
  }
  // Canonical hash: threaded == serial, and the report
  // hash is that canonical hash.
  CHECK(r.hash == import_batch_canonical_hash(serial));
  CHECK(r.hash == import_batch_canonical_hash(r));
  CHECK(r.hash != 0);
  // Named per-asset failures, isolation preserved.
  const ImportBatchThreadedItemResult* bad =
      find_threaded(r, "bad_pack");
  CHECK((bad != nullptr &&
        bad->base.result.error ==
            "WMFPROJ_IMPORT_VALIDATION_FAILED:WMFPROJ_NOT_ZIP"));
  const ImportBatchThreadedItemResult* lodfail =
      find_threaded(r, "lodfail_e");
  CHECK((lodfail != nullptr &&
        lodfail->base.result.error ==
            "WMFPROJ_IMPORT_LOD_FAILED:LOD_STATS_SINK_MISSING"));
  CHECK(r.stage_counts.at("COMPLETE") == 2);
  CHECK(r.failure_reason_counts.size() == 3);
  // Sinks replayed on the calling thread with real QEM
  // stats, identical to the serial run's.
  CHECK(levels_a.size() == 3);
  CHECK(levels_d.size() == 3);
  CHECK(levels_a[0].faces == serial_a[0].faces);
  CHECK(levels_d[0].faces == serial_d[0].faces);
  CHECK(r.sink_replay_errors.empty());
  // Toy batch: formal stays 0, gate-passed toy count
  // disclosed separately (2 goods + lodfail gate pass).
  CHECK(r.toy_fixture_not_formal);
  CHECK(r.formal_assets_present == 0);
  CHECK(r.pipeline_present_count == 3);
  CHECK(r.pipeline_present_count ==
        serial.pipeline_present_count);
}

void test_threaded_workers_invariance_and_concurrency() {
  ToyFiles files("wf_advance16_workers");
  std::vector<std::string> reqs;
  for (int i = 0; i < 8; ++i)
    reqs.push_back("toy_" + std::to_string(i));
  auto build = [&](std::vector<std::vector<LodLevelStats>>&
                       sinks) {
    std::vector<ImportBatchItem> items;
    for (int i = 0; i < 8; ++i)
      items.push_back(make_item(
          files, "job_" + std::to_string(i), reqs[i],
          /*priority=*/8 - i, &sinks[i]));
    return items;
  };
  std::vector<std::vector<LodLevelStats>> sinks1(8);
  ImportBatchThreadedConfig one;
  one.workers = 1;
  const ImportBatchThreadedReport r1 =
      run_import_batch_threaded(build(sinks1), one,
                                toy_requirements(reqs));
  CHECK((r1.ok() && r1.all_succeeded()));
  CHECK(r1.workers_effective == 1);
  CHECK(r1.max_concurrent_observed == 1);
  CHECK(r1.formal_assets_present == 0);
  CHECK(r1.pipeline_present_count == 8);

  // Barrier observer: the first jobs hold until at
  // least two are inside, proving real concurrency
  // (not merely claiming it). Bounded wait so a broken
  // pool fails the check instead of hanging.
  std::atomic<int> entered{0};
  std::vector<std::vector<LodLevelStats>> sinks2(8);
  ImportBatchThreadedConfig two;
  two.workers = 2;
  two.job_start_observer =
      [&entered](const std::string&) {
        entered.fetch_add(1, std::memory_order_relaxed);
        const auto deadline =
            std::chrono::steady_clock::now() +
            std::chrono::seconds(10);
        while (entered.load(std::memory_order_relaxed) < 2 &&
               std::chrono::steady_clock::now() < deadline)
          std::this_thread::yield();
      };
  const ImportBatchThreadedReport r2 =
      run_import_batch_threaded(build(sinks2), two,
                                toy_requirements(reqs));
  CHECK((r2.ok() && r2.all_succeeded()));
  CHECK(entered.load() == 8);
  CHECK(r2.max_concurrent_observed >= 2);
  CHECK(r2.max_concurrent_observed <= 2);
  // Same outcomes, same canonical hash at any width.
  CHECK(r2.hash == r1.hash);
  CHECK(r2.schedule_order == r1.schedule_order);
  for (int i = 0; i < 8; ++i) {
    CHECK(sinks2[i].size() == 3);
    CHECK(sinks2[i][0].faces == sinks1[i][0].faces);
  }

  std::vector<std::vector<LodLevelStats>> sinks4(8);
  ImportBatchThreadedConfig four;
  four.workers = 4;
  const ImportBatchThreadedReport r4 =
      run_import_batch_threaded(build(sinks4), four,
                                toy_requirements(reqs));
  CHECK((r4.ok() && r4.all_succeeded()));
  CHECK(r4.hash == r1.hash);
  CHECK(r4.max_concurrent_observed >= 1);
  CHECK(r4.max_concurrent_observed <= 4);
  // Workers clamp to batch size, disclosed.
  std::vector<LodLevelStats> only_sink;
  ImportBatchThreadedConfig wide;
  wide.workers = kImportBatchThreadedMaxWorkers;
  const ImportBatchThreadedReport rw =
      run_import_batch_threaded(
          {make_item(files, "only", "toy_0", 0, &only_sink)},
          wide, toy_requirements(reqs));
  CHECK((rw.ok() && rw.all_succeeded()));
  CHECK(rw.workers_effective == 1);
  CHECK(rw.formal_assets_present == 0);
}

void test_threaded_refusals_and_isolation() {
  ToyFiles files("wf_advance16_refuse");
  const std::vector<std::string> reqs = {"toy_a", "toy_b"};
  std::vector<LodLevelStats> levels;
  auto one_item = [&]() {
    return std::vector<ImportBatchItem>{
        make_item(files, "good_a", "toy_a", 0, &levels)};
  };
  ImportBatchThreadedConfig cfg;
  cfg.workers = 2;
  CHECK(run_import_batch_threaded({}, cfg,
                                  toy_requirements(reqs))
            .error == "IMPORT_BATCH_EMPTY");
  for (int w : {0, -1, kImportBatchThreadedMaxWorkers + 1}) {
    ImportBatchThreadedConfig bad_cfg;
    bad_cfg.workers = w;
    const ImportBatchThreadedReport r =
        run_import_batch_threaded(one_item(), bad_cfg,
                                  toy_requirements(reqs));
    CHECK(r.error ==
          "IMPORT_BATCH_THREADED_WORKERS_INVALID:" +
              std::to_string(w) + ":max=" +
              std::to_string(kImportBatchThreadedMaxWorkers));
    CHECK(r.items.empty());
  }
  CHECK(run_import_batch_threaded(one_item(), cfg, {})
            .error ==
        "IMPORT_BATCH_THREADED_REQUIREMENTS_INVALID:"
        "FORMAL_REQ_EMPTY");
  {
    std::vector<ImportBatchItem> items = one_item();
    items.push_back(
        make_item(files, "good_a", "toy_b", 0, &levels));
    CHECK(run_import_batch_threaded(items, cfg,
                                    toy_requirements(reqs))
              .error == "IMPORT_BATCH_DUPLICATE_ITEM:good_a");
  }
  {
    // Same requirement twice: per-job pipelines cannot
    // arbitrate it, refused by name before anything runs.
    std::vector<ImportBatchItem> items = one_item();
    items.push_back(
        make_item(files, "other", "toy_a", 0, &levels));
    const ImportBatchThreadedReport r =
        run_import_batch_threaded(items, cfg,
                                  toy_requirements(reqs));
    CHECK(r.error ==
          "IMPORT_BATCH_THREADED_DUPLICATE_REQUIREMENT:toy_a");
    CHECK(r.items.empty());
    CHECK(levels.empty());  // nothing ran
  }
  {
    std::vector<ImportBatchItem> items = one_item();
    items[0].item_id = "renamed";
    CHECK(run_import_batch_threaded(items, cfg,
                                    toy_requirements(reqs))
              .error ==
          "IMPORT_BATCH_ITEM_TASK_MISMATCH:renamed:good_a");
    items.push_back(
        make_item(files, "formal_b", "toy_b", 0, &levels,
                  /*toy=*/false));
    items[0].item_id = "good_a";
    CHECK(run_import_batch_threaded(items, cfg,
                                    toy_requirements(reqs))
              .error == "IMPORT_BATCH_MIXED_TOY_AND_FORMAL");
  }
  {
    // Exception isolation: observer throws for one job;
    // the other still completes, pool survives.
    std::vector<LodLevelStats> sink_a, sink_b;
    std::vector<ImportBatchItem> items;
    items.push_back(
        make_item(files, "boom", "toy_a", 2, &sink_a));
    items.push_back(
        make_item(files, "fine", "toy_b", 1, &sink_b));
    ImportBatchThreadedConfig throw_cfg;
    throw_cfg.workers = 2;
    throw_cfg.job_start_observer =
        [](const std::string& id) {
          if (id == "boom")
            throw std::runtime_error("observer boom");
        };
    const ImportBatchThreadedReport r =
        run_import_batch_threaded(items, throw_cfg,
                                  toy_requirements(reqs));
    CHECK(r.ok());
    CHECK((r.succeeded == 1 && r.failed == 1));
    const ImportBatchThreadedItemResult* boom =
        find_threaded(r, "boom");
    CHECK(boom != nullptr);
    if (boom != nullptr) {
      CHECK(boom->exception_error ==
            "IMPORT_BATCH_THREADED_JOB_EXCEPTION:boom:"
            "observer boom");
      CHECK(boom->base.result.error == boom->exception_error);
    }
    const ImportBatchThreadedItemResult* fine =
        find_threaded(r, "fine");
    CHECK((fine != nullptr && fine->base.result.ok()));
    CHECK(sink_b.size() == 3);
    CHECK(r.formal_assets_present == 0);
    CHECK(r.pipeline_present_count == 1);
  }
  {
    // Throwing caller sink: import completes, replay
    // failure recorded by name, not propagated or lost.
    std::vector<ImportBatchItem> items = one_item();
    items[0].input.qem_stats_sink =
        [](const LodGenerationJob&,
           const std::vector<LodLevelStats>&) {
          throw std::runtime_error("sink boom");
        };
    const ImportBatchThreadedReport r =
        run_import_batch_threaded(items, cfg,
                                  toy_requirements(reqs));
    CHECK(r.ok());
    CHECK((r.succeeded == 1 && r.failed == 0));
    CHECK(!r.all_succeeded());
    CHECK(r.sink_replay_errors.size() == 1);
    CHECK(r.sink_replay_errors[0] ==
          "IMPORT_BATCH_THREADED_SINK_REPLAY_FAILED:good_a:"
          "sink boom");
    CHECK(r.formal_assets_present == 0);
  }
}

void test_threaded_formal_pipeline_stays_zero() {
  ToyFiles files("wf_advance16_formal");
  std::vector<LodLevelStats> levels;
  std::vector<ImportBatchItem> items;
  ImportBatchItem synth = make_item(files, "synth_formal",
                                    "ice_chunk_hero", 2,
                                    &levels, /*toy=*/false);
  synth.input.task.candidate.synthetic = true;
  items.push_back(synth);
  ImportBatchItem bad = make_item(files, "bad_formal",
                                  "ice_chunk_set", 1, &levels,
                                  /*toy=*/false);
  bad.input.wmfproj_bytes = {'n', 'o', 'p', 'e'};
  items.push_back(bad);
  ImportBatchThreadedConfig cfg;
  cfg.workers = 2;
  // Default requirements: Diamond Beach formal list.
  const ImportBatchThreadedReport r =
      run_import_batch_threaded(items, cfg);
  CHECK(r.ok());
  CHECK((r.succeeded == 0 && r.failed == 2));
  CHECK(!r.toy_fixture_not_formal);
  CHECK(r.formal_assets_present == 0);
  CHECK(r.pipeline_present_count == 0);
}

}  // namespace

int main() {
  test_svg_basic();
  test_svg_escaping_and_refusals();
  test_threaded_matches_serial();
  test_threaded_workers_invariance_and_concurrency();
  test_threaded_refusals_and_isolation();
  test_threaded_formal_pipeline_stays_zero();
  std::printf("advance16 checks=%d failures=%d\n", g_checks,
              g_failures);
  if (g_failures != 0) return 1;
  std::printf("ADVANCE16_TESTS_OK\n");
  return 0;
}
