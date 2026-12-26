// Sixty-seventh cut B group: editor step 17 data
// layers -- streaming / world-partition panel data
// (uniform chunk grid with unique cells, load
// radius plus hysteresis band, HLOD levels in
// strictly monotonic order with non-overlapping
// distance bands and decreasing detail ratio,
// pinned and estimated resident budgets refused
// by name without truncation, streamed=false),
// PCG scatter panel data (rules with kind density
// caps and spacing-packable density, seed, circle
// and box exclusion zones, deterministic scatter
// preview counts, over-cap preview refused not
// truncated, generated=false), script VM panel
// data (script entries with entry points and
// instruction / memory / timeout budgets,
// dangerous and unknown builtins refused by name,
// AICL .aicl / .aijs one same format,
// a3_online_authorized=false with online always
// refused, executed=false). Each panel serialises
// deterministically and deserialises strictly and
// transactionally. Own main, single TU,
// header-only. Real-window GUI / real streaming /
// real PCG generation / real script execution
// NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor67.cpp -o /tmp/t67editor
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_pcg67.h"
#include "weftforge/editor/editor_scriptvm67.h"
#include "weftforge/editor/editor_streaming67.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}
bool near(double a, double b, double eps = 1e-4) {
  return std::fabs(a - b) <= eps;
}
std::string replaced(std::string text, const std::string& from,
                     const std::string& to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, from.size(), to);
  return text;
}
const float kNan = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

// ---- Streaming ---------------------------------------------
namespace str = wf::editor::streaming67;

str::Chunk chunk(const std::string& id, int grid_x, int grid_z,
                 std::uint64_t bytes, bool pinned = false) {
  str::Chunk entry;
  entry.id = id;
  entry.grid_x = grid_x;
  entry.grid_z = grid_z;
  entry.memory_bytes = bytes;
  entry.pinned = pinned;
  return entry;
}
str::HlodLevel hlod(const std::string& id, int level, float lo,
                    float hi, float ratio, int merge) {
  str::HlodLevel entry;
  entry.id = id;
  entry.level = level;
  entry.min_distance_m = lo;
  entry.max_distance_m = hi;
  entry.detail_ratio = ratio;
  entry.merge_group_chunks = merge;
  return entry;
}
str::StreamingPanel sample_streaming_panel() {
  str::StreamingPanel panel;
  (void)str::add_chunk(&panel,
                       chunk("spawn", 0, 0, 8388608, true));
  (void)str::add_chunk(&panel, chunk("east", 1, 0, 4194304));
  (void)str::add_chunk(&panel, chunk("west", -1, 0, 4194304));
  (void)str::add_chunk(&panel, chunk("north", 0, 1, 6291456));
  str::Chunk city = chunk("city", 4, 4, 16777216);
  city.kind = str::ChunkKind::City;
  city.priority = 90;
  (void)str::add_chunk(&panel, city);
  (void)str::add_chunk(&panel, chunk("far", 20, -20, 2097152));
  (void)str::add_hlod_level(
      &panel, hlod("hlod-full", 0, 0.0f, 256.0f, 1.0f, 1));
  (void)str::add_hlod_level(
      &panel, hlod("hlod-mid", 1, 256.0f, 1024.0f, 0.4f, 4));
  (void)str::add_hlod_level(
      &panel, hlod("hlod-far", 2, 1024.0f, 4096.0f, 0.1f, 16));
  return panel;
}

void test_streaming_field_validation() {
  check(str::validate_settings(str::StreamingSettings{}).empty(),
        "default streaming settings ok");
  check(near(str::unload_radius_m(str::StreamingSettings{}),
             576.0),
        "unload radius is load plus hysteresis");
  str::StreamingSettings settings;
  settings.chunk_size_m = 0.0f;
  check(contains(str::validate_settings(settings),
                 "StreamingFieldOutOfRange") &&
            contains(str::validate_settings(settings),
                     "chunk_size_m"),
        "chunk size zero named");
  settings = str::StreamingSettings{};
  settings.load_radius_m = kNan;
  check(contains(str::validate_settings(settings),
                 "load_radius_m"),
        "load radius nan named");
  settings = str::StreamingSettings{};
  settings.load_radius_m = 64.0f;
  check(contains(str::validate_settings(settings),
                 "StreamingLoadRadiusBelowChunkSize"),
        "load radius below chunk named");
  settings = str::StreamingSettings{};
  settings.hysteresis_m = 0.0f;
  check(contains(str::validate_settings(settings),
                 "hysteresis_m") &&
            contains(str::validate_settings(settings),
                     "exclusive_low=true"),
        "hysteresis zero named");
  settings = str::StreamingSettings{};
  settings.hysteresis_m = 1024.0f;
  check(contains(str::validate_settings(settings),
                 "StreamingHysteresisOverLoadRadius"),
        "hysteresis over load radius named");
  settings = str::StreamingSettings{};
  settings.load_radius_m = 9000.0f;
  settings.hysteresis_m = 2000.0f;
  check(contains(str::validate_settings(settings),
                 "StreamingUnloadRadiusOverCap"),
        "unload radius over cap named");
  settings = str::StreamingSettings{};
  settings.max_resident_chunks = 0;
  check(contains(str::validate_settings(settings),
                 "max_resident_chunks"),
        "resident chunk budget zero named");
  settings = str::StreamingSettings{};
  settings.max_resident_bytes = 0;
  check(contains(str::validate_settings(settings),
                 "max_resident_bytes"),
        "resident byte budget zero named");
  settings = str::StreamingSettings{};
  settings.max_loads_per_frame = 0;
  check(contains(str::validate_settings(settings),
                 "max_loads_per_frame"),
        "loads per frame zero named");
  check(str::validate_chunk(chunk("a", 0, 0, 1024)).empty(),
        "chunk ok");
  check(contains(str::validate_chunk(chunk("bad id!", 0, 0, 1)),
                 "StreamingChunkIdInvalid"),
        "chunk id named");
  check(contains(str::validate_chunk(chunk("a", 9999, 0, 1)),
                 "grid_x"),
        "chunk grid x named");
  check(contains(str::validate_chunk(chunk("a", 0, -9999, 1)),
                 "grid_z"),
        "chunk grid z named");
  check(contains(str::validate_chunk(chunk("a", 0, 0, 0)),
                 "memory_bytes"),
        "chunk bytes zero named");
  str::Chunk entry = chunk("a", 0, 0, 1024);
  entry.priority = 101;
  check(contains(str::validate_chunk(entry), "priority") &&
            contains(str::validate_chunk(entry), "id=a"),
        "chunk priority named with id");
  check(std::string(str::chunk_kind_name(
                str::ChunkKind::Vegetation)) == "vegetation",
        "chunk kind names");
  check(str::validate_hlod_level(
            hlod("h0", 0, 0.0f, 256.0f, 1.0f, 1))
            .empty(),
        "hlod level ok");
  check(contains(str::validate_hlod_level(
                     hlod("h", 99, 0.0f, 1.0f, 1.0f, 1)),
                 "level"),
        "hlod level number named");
  check(contains(str::validate_hlod_level(
                     hlod("h", 1, 512.0f, 256.0f, 0.5f, 4)),
                 "StreamingHlodDistanceBandInverted"),
        "hlod band inverted named");
  check(contains(str::validate_hlod_level(
                     hlod("h", 1, 0.0f, kInf, 0.5f, 4)),
                 "max_distance_m"),
        "hlod band inf named");
  check(contains(str::validate_hlod_level(
                     hlod("h", 1, 0.0f, 256.0f, 0.0f, 4)),
                 "detail_ratio"),
        "hlod detail ratio zero named");
  check(contains(str::validate_hlod_level(
                     hlod("h", 1, 0.0f, 256.0f, 1.5f, 4)),
                 "detail_ratio"),
        "hlod detail ratio over one named");
  check(contains(str::validate_hlod_level(
                     hlod("h", 0, 0.0f, 256.0f, 1.0f, 4)),
                 "StreamingHlodBaseLevelMerges"),
        "hlod base level merging named");
  check(contains(str::validate_hlod_level(
                     hlod("h", 1, 0.0f, 256.0f, 0.5f, 0)),
                 "merge_group_chunks"),
        "hlod merge group zero named");
}

void test_streaming_panel_validation() {
  const str::StreamingPanel sample = sample_streaming_panel();
  check(str::validate_panel(sample).empty(), "sample panel ok");
  check(sample.chunks.size() == 6 &&
            sample.hlod_levels.size() == 3,
        "sample panel counts");
  str::StreamingPanel panel = sample;
  panel.chunks.push_back(chunk("spawn", 9, 9, 1024));
  check(contains(str::validate_panel(panel),
                 "StreamingChunkIdDuplicate"),
        "chunk id duplicate named");
  panel = sample;
  panel.chunks.push_back(chunk("other", 0, 0, 1024));
  check(contains(str::validate_panel(panel),
                 "StreamingChunkCellDuplicate") &&
            contains(str::validate_panel(panel), "grid_x=0"),
        "chunk cell duplicate named");
  panel = sample;
  panel.settings.max_resident_chunks = 0;
  panel.settings.max_resident_chunks = 1;
  panel.chunks[1].pinned = true;
  check(contains(str::validate_panel(panel),
                 "StreamingPinnedOverResidentChunkBudget"),
        "pinned over chunk budget named");
  panel = sample;
  panel.settings.max_resident_bytes = 1024;
  check(contains(str::validate_panel(panel),
                 "StreamingPinnedOverResidentByteBudget") &&
            contains(str::validate_panel(panel),
                     "pinned_bytes=8388608"),
        "pinned over byte budget named");
  panel = str::StreamingPanel{};
  panel.hlod_levels.push_back(
      hlod("h1", 1, 0.0f, 256.0f, 0.5f, 4));
  check(contains(str::validate_panel(panel),
                 "StreamingHlodLevelNotMonotonic") &&
            contains(str::validate_panel(panel),
                     "expected_level=0"),
        "hlod first level not zero named");
  panel = sample;
  panel.hlod_levels[1].level = 1;
  panel.hlod_levels[2].level = 1;
  check(contains(str::validate_panel(panel),
                 "StreamingHlodLevelNotMonotonic") &&
            contains(str::validate_panel(panel),
                     "expected_level=2"),
        "hlod level repeat named");
  panel = sample;
  panel.hlod_levels[0].min_distance_m = 10.0f;
  check(contains(str::validate_panel(panel),
                 "StreamingHlodFirstBandNotAtZero"),
        "hlod first band not at zero named");
  panel = sample;
  panel.hlod_levels[1].min_distance_m = 128.0f;
  check(contains(str::validate_panel(panel),
                 "StreamingHlodDistanceBandOverlap") &&
            contains(str::validate_panel(panel),
                     "prev_max_distance_m=256"),
        "hlod band overlap named");
  panel = sample;
  panel.hlod_levels[1].min_distance_m = 512.0f;
  check(str::validate_panel(panel).empty(),
        "hlod band gap allowed");
  panel = sample;
  panel.hlod_levels[1].detail_ratio = 1.0f;
  check(contains(str::validate_panel(panel),
                 "StreamingHlodDetailRatioNotMonotonic"),
        "hlod detail ratio flat named");
  panel = sample;
  panel.hlod_levels[2].merge_group_chunks = 2;
  check(contains(str::validate_panel(panel),
                 "StreamingHlodMergeGroupShrinks"),
        "hlod merge group shrink named");
  panel = sample;
  panel.hlod_levels.push_back(
      hlod("hlod-mid", 3, 4096.0f, 8192.0f, 0.05f, 64));
  check(contains(str::validate_panel(panel),
                 "StreamingHlodIdDuplicate"),
        "hlod id duplicate named");
  panel = sample;
  panel.streamed = true;
  check(contains(str::validate_panel(panel),
                 "StreamingStreamedInDataLayer"),
        "streamed claim in data layer named");
  const str::HlodLevel* at0 = str::classify_hlod(sample, 0.0f);
  check(at0 != nullptr && at0->level == 0, "classify zero");
  const str::HlodLevel* at_edge =
      str::classify_hlod(sample, 256.0f);
  check(at_edge != nullptr && at_edge->level == 1,
        "classify band edge goes to next level");
  const str::HlodLevel* at_far =
      str::classify_hlod(sample, 4095.0f);
  check(at_far != nullptr && at_far->level == 2,
        "classify far band");
  check(str::classify_hlod(sample, 4096.0f) == nullptr,
        "classify beyond last band null");
  check(str::classify_hlod(sample, -1.0f) == nullptr,
        "classify negative null");
  check(str::classify_hlod(sample, kNan) == nullptr,
        "classify nan null");
  float x_m = 0.0f, z_m = 0.0f;
  str::chunk_center_m(sample, *sample.find_chunk("spawn"), &x_m,
                      &z_m);
  check(near(x_m, 64.0) && near(z_m, 64.0), "chunk centre");
  check(near(str::chunk_distance_m(
                 sample, *sample.find_chunk("east"), 64.0f, 64.0f),
             128.0),
        "chunk distance");
  check(sample.find_chunk_at(4, 4) != nullptr &&
            sample.find_chunk_at(4, 4)->id == "city",
        "find chunk at cell");
  check(sample.find_chunk_at(3, 3) == nullptr,
        "find chunk at empty cell null");
}

void test_streaming_transactions_report_serialize() {
  str::StreamingPanel panel = sample_streaming_panel();
  const str::StreamingPanel before = panel;
  check(contains(str::add_chunk(&panel, chunk("dupe", 0, 0, 1)),
                 "StreamingChunkCellDuplicate") &&
            panel == before,
        "add duplicate cell refused untouched");
  check(str::add_chunk(&panel, chunk("south", 0, -1, 1024))
            .empty() &&
            panel.chunks.size() == before.chunks.size() + 1,
        "add chunk ok");
  check(contains(str::update_chunk(&panel,
                                   chunk("ghost", 8, 8, 1)),
                 "StreamingChunkUnknown"),
        "update unknown chunk named");
  str::Chunk south = *panel.find_chunk("south");
  south.priority = 5;
  check(str::update_chunk(&panel, south).empty() &&
            panel.find_chunk("south")->priority == 5,
        "update chunk ok");
  check(contains(str::remove_chunk(&panel, "ghost"),
                 "StreamingChunkUnknown"),
        "remove unknown chunk named");
  check(str::remove_chunk(&panel, "south").empty() &&
            panel == before,
        "remove chunk restores panel");
  check(contains(
            str::add_hlod_level(
                &panel, hlod("h9", 9, 4096.0f, 8192.0f, 0.05f, 64)),
            "StreamingHlodLevelNotMonotonic") &&
            panel == before,
        "add hlod gap refused untouched");
  check(str::add_hlod_level(
            &panel, hlod("hlod-max", 3, 4096.0f, 8192.0f, 0.05f,
                         64))
            .empty(),
        "add hlod next level ok");
  check(contains(str::remove_hlod_level(&panel, "hlod-mid"),
                 "StreamingHlodRemoveLeavesGap"),
        "remove middle hlod named");
  check(str::remove_hlod_level(&panel, "hlod-max").empty() &&
            panel == before,
        "remove last hlod ok");
  check(contains(str::remove_hlod_level(&panel, "ghost"),
                 "StreamingHlodUnknown"),
        "remove unknown hlod named");
  check(contains(str::update_hlod_level(
                     &panel,
                     hlod("ghost", 0, 0.0f, 1.0f, 1.0f, 1)),
                 "StreamingHlodUnknown"),
        "update unknown hlod named");
  str::StreamingSettings tight = panel.settings;
  tight.max_resident_bytes = 1024;
  check(contains(str::set_settings(&panel, tight),
                 "StreamingPinnedOverResidentByteBudget") &&
            panel == before,
        "set settings over pinned budget refused untouched");
  const str::ResidentEstimate near_est =
      str::estimate_resident(panel, 64.0f, 64.0f);
  check(near_est.ok() && !near_est.streamed &&
            near_est.pinned_chunks == 1,
        "resident estimate ok not streamed");
  check(near_est.resident_chunks == 4,
        "resident estimate counts load radius chunks");
  const str::ResidentEstimate band_est =
      str::estimate_resident(panel, 64.0f, 64.0f, true);
  check(band_est.resident_chunks >= near_est.resident_chunks &&
            near(band_est.radius_m, 576.0),
        "hysteresis band estimate wider");
  const str::ResidentEstimate far_est =
      str::estimate_resident(panel, 100000.0f, 100000.0f);
  check(far_est.ok() && far_est.resident_chunks == 1,
        "far viewer keeps only pinned");
  check(contains(str::estimate_resident(panel, kNan, 0.0f).error,
                 "StreamingViewerPositionInvalid"),
        "viewer nan named");
  str::StreamingPanel capped = panel;
  capped.settings.max_resident_chunks = 2;
  const str::ResidentEstimate over_chunks =
      str::estimate_resident(capped, 64.0f, 64.0f);
  check(contains(over_chunks.error,
                 "StreamingResidentOverChunkBudget") &&
            contains(over_chunks.error, "truncated=false") &&
            over_chunks.resident_chunks == 4,
        "resident over chunk budget refused not truncated");
  capped = panel;
  capped.settings.max_resident_bytes = 9000000;
  const str::ResidentEstimate over_bytes =
      str::estimate_resident(capped, 64.0f, 64.0f);
  check(contains(over_bytes.error,
                 "StreamingResidentOverByteBudget") &&
            over_bytes.resident_bytes > 9000000,
        "resident over byte budget refused not truncated");
  const str::StreamingReport report =
      str::report_streaming(panel);
  check(report.ok() && !report.streamed &&
            report.chunk_count == 6 && report.pinned_count == 1 &&
            report.hlod_level_count == 3,
        "streaming report counts");
  check(near(report.unload_radius_m, 576.0) &&
            near(report.hlod_max_distance_m, 4096.0),
        "streaming report radii");
  check(report.total_bytes == 8388608ull + 4194304ull * 2 +
                                  6291456ull + 16777216ull +
                                  2097152ull,
        "streaming report total bytes");
  const str::StreamingReport empty =
      str::report_streaming(str::StreamingPanel{});
  check(empty.ok() && empty.chunk_count == 0 &&
            empty.hlod_max_distance_m == 0.0f,
        "empty streaming report ok");
  check(contains(str::stream(panel), "StreamingStreamRefused") &&
            contains(str::stream(panel), "streamed=false") &&
            contains(str::stream(panel), "NOT_VERIFIED"),
        "stream refused in data layer");
  check(contains(str::describe_panel(panel), "NOT_VERIFIED") &&
            contains(str::describe_panel(panel),
                     "streamed=false") &&
            contains(str::describe_panel(panel),
                     "unload_radius_m=576"),
        "streaming describe carries caliber");
  check(!str::kRealStreamingVerified &&
            !str::kRealWindowVerified,
        "streaming verified flags false");
  const str::SerializeResult text = str::serialize_panel(panel);
  check(text.ok() && !text.streamed &&
            contains(text.text, "streaming67-panel v1") &&
            contains(text.text, "streamed=false") &&
            contains(text.text, "hysteresis_m=64"),
        "streaming serialize ok with caliber");
  check(str::serialize_panel(panel).text == text.text,
        "streaming serialize deterministic");
  str::StreamingPanel restored;
  check(str::deserialize_panel(text.text, &restored).empty() &&
            restored == panel,
        "streaming serialize round-trip exact");
  str::StreamingPanel target = panel;
  check(contains(str::deserialize_panel(
                     replaced(text.text, "streamed=false",
                              "streamed=true"),
                     &target),
                 "streamed_not_false") &&
            target == panel,
        "streaming deserialize streamed tamper named");
  check(contains(
            str::deserialize_panel(text.text + "extra\n", &target),
            "trailing_lines") &&
            target == panel,
        "streaming deserialize trailing lines named");
  check(contains(str::deserialize_panel(
                     replaced(text.text, "hysteresis_m=64",
                              "hysteresis_m=9999"),
                     &target),
                 "StreamingHysteresisOverLoadRadius") &&
            target == panel,
        "streaming deserialize semantic refusal named");
  check(contains(str::deserialize_panel(
                     replaced(text.text, "min_distance_m=256",
                              "min_distance_m=128"),
                     &target),
                 "StreamingHlodDistanceBandOverlap") &&
            target == panel,
        "streaming deserialize overlap tamper named");
  const str::SerializeResult empty_text =
      str::serialize_panel(str::StreamingPanel{});
  str::StreamingPanel empty_restored = panel;
  check(empty_text.ok() &&
            str::deserialize_panel(empty_text.text, &empty_restored)
                .empty() &&
            empty_restored == str::StreamingPanel{},
        "empty streaming round-trip");
}

// ---- PCG ---------------------------------------------------
namespace pcg = wf::editor::pcg67;

pcg::Rule rule(const std::string& id, const std::string& asset,
               pcg::RuleKind kind, float density, float spacing) {
  pcg::Rule entry;
  entry.id = id;
  entry.asset_id = asset;
  entry.kind = kind;
  entry.density_per_m2 = density;
  entry.min_spacing_m = spacing;
  return entry;
}
pcg::PcgPanel sample_pcg_panel() {
  pcg::PcgPanel panel;
  panel.settings.seed = 42;
  (void)pcg::add_rule(&panel, rule("trees", "pine", pcg::RuleKind::Scatter,
                                   0.01f, 2.0f));
  (void)pcg::add_rule(&panel, rule("rocks", "boulder",
                                   pcg::RuleKind::Cluster, 0.002f,
                                   5.0f));
  (void)pcg::add_rule(&panel, rule("lamps", "lamp-post",
                                   pcg::RuleKind::Path, 0.001f,
                                   10.0f));
  pcg::ExclusionZone plaza;
  plaza.id = "plaza";
  plaza.shape = pcg::ZoneShape::Circle;
  plaza.radius_m = 10.0f;
  (void)pcg::add_exclusion_zone(&panel, plaza);
  pcg::ExclusionZone depot;
  depot.id = "depot";
  depot.shape = pcg::ZoneShape::Box;
  depot.center_x_m = 30.0f;
  depot.center_z_m = -30.0f;
  depot.radius_m = 0.0f;
  depot.half_width_m = 5.0f;
  depot.half_depth_m = 5.0f;
  (void)pcg::add_exclusion_zone(&panel, depot);
  return panel;
}

void test_pcg_field_validation() {
  check(pcg::validate_settings(pcg::PcgSettings{}).empty(),
        "default pcg settings ok");
  pcg::PcgSettings settings;
  settings.seed = 0;
  check(contains(pcg::validate_settings(settings), "PcgSeedZero"),
        "seed zero named");
  settings.seed = 1000000000000000000ull;
  check(contains(pcg::validate_settings(settings),
                 "PcgSeedOverCap"),
        "seed over cap named");
  settings = pcg::PcgSettings{};
  settings.area_width_m = kNan;
  check(contains(pcg::validate_settings(settings),
                 "area_width_m"),
        "area width nan named");
  settings = pcg::PcgSettings{};
  settings.area_depth_m = 0.0f;
  check(contains(pcg::validate_settings(settings),
                 "area_depth_m"),
        "area depth zero named");
  settings = pcg::PcgSettings{};
  settings.max_instances = 0;
  check(contains(pcg::validate_settings(settings),
                 "max_instances"),
        "max instances zero named");
  check(near(pcg::area_m2(pcg::PcgSettings{}), 10000.0),
        "area metres squared");
  check(pcg::validate_rule(rule("trees", "pine",
                                pcg::RuleKind::Scatter, 0.01f,
                                2.0f))
            .empty(),
        "rule ok");
  check(contains(pcg::validate_rule(rule("bad id!", "pine",
                                         pcg::RuleKind::Scatter,
                                         0.01f, 2.0f)),
                 "PcgRuleIdInvalid"),
        "rule id named");
  check(contains(pcg::validate_rule(rule("trees", "bad asset!",
                                         pcg::RuleKind::Scatter,
                                         0.01f, 2.0f)),
                 "PcgRuleAssetIdInvalid"),
        "rule asset named");
  check(contains(pcg::validate_rule(rule("trees", "pine",
                                         pcg::RuleKind::Scatter,
                                         0.0f, 2.0f)),
                 "density_per_m2"),
        "density zero named");
  check(contains(pcg::validate_rule(rule("lamps", "lamp",
                                         pcg::RuleKind::Path,
                                         1.0f, 0.5f)),
                 "PcgDensityOverKindCap") &&
            contains(pcg::validate_rule(rule("lamps", "lamp",
                                             pcg::RuleKind::Path,
                                             1.0f, 0.5f)),
                     "kind=path"),
        "density over kind cap named");
  check(contains(pcg::validate_rule(rule("trees", "pine",
                                         pcg::RuleKind::Scatter,
                                         1.0f, 2.0f)),
                 "PcgDensityExceedsSpacingCapacity"),
        "density unpackable at spacing named");
  pcg::Rule entry = rule("trees", "pine", pcg::RuleKind::Scatter,
                         0.01f, 2.0f);
  entry.min_spacing_m = 0.0f;
  check(contains(pcg::validate_rule(entry), "min_spacing_m"),
        "spacing zero named");
  entry = rule("trees", "pine", pcg::RuleKind::Scatter, 0.01f,
               2.0f);
  entry.scale_min = 2.0f;
  entry.scale_max = 1.0f;
  check(contains(pcg::validate_rule(entry),
                 "PcgScaleRangeInverted"),
        "scale range inverted named");
  entry = rule("trees", "pine", pcg::RuleKind::Scatter, 0.01f,
               2.0f);
  entry.slope_min_deg = 60.0f;
  entry.slope_max_deg = 30.0f;
  check(contains(pcg::validate_rule(entry),
                 "PcgSlopeRangeInverted"),
        "slope range inverted named");
  entry = rule("trees", "pine", pcg::RuleKind::Scatter, 0.01f,
               2.0f);
  entry.slope_max_deg = 91.0f;
  check(contains(pcg::validate_rule(entry), "slope_max_deg"),
        "slope over ninety named");
  entry = rule("trees", "pine", pcg::RuleKind::Scatter, 0.01f,
               2.0f);
  entry.weight = 0.0f;
  check(contains(pcg::validate_rule(entry),
                 "PcgRuleEnabledWithZeroWeight"),
        "enabled zero weight named");
  entry.enabled = false;
  check(pcg::validate_rule(entry).empty(),
        "disabled zero weight ok");
  check(near(pcg::density_cap_per_m2(pcg::RuleKind::Path), 0.5) &&
            std::string(pcg::rule_kind_name(
                pcg::RuleKind::Cluster)) == "cluster",
        "rule kind caps and names");
  pcg::ExclusionZone zone;
  zone.id = "plaza";
  check(pcg::validate_exclusion_zone(zone).empty(),
        "circle zone ok");
  zone.half_width_m = 3.0f;
  check(contains(pcg::validate_exclusion_zone(zone),
                 "PcgExclusionShapeFieldsMismatch") &&
            contains(pcg::validate_exclusion_zone(zone),
                     "shape=circle"),
        "circle zone with extents named");
  zone = pcg::ExclusionZone{};
  zone.id = "depot";
  zone.shape = pcg::ZoneShape::Box;
  check(contains(pcg::validate_exclusion_zone(zone),
                 "shape=box"),
        "box zone with radius named");
  zone.radius_m = 0.0f;
  zone.half_width_m = 5.0f;
  zone.half_depth_m = 5.0f;
  check(pcg::validate_exclusion_zone(zone).empty(), "box zone ok");
  zone.center_x_m = kInf;
  check(contains(pcg::validate_exclusion_zone(zone),
                 "center_x_m"),
        "zone centre inf named");
}

void test_pcg_panel_and_preview() {
  const pcg::PcgPanel sample = sample_pcg_panel();
  check(pcg::validate_panel(sample).empty(), "sample pcg ok");
  check(sample.rules.size() == 3 &&
            sample.exclusion_zones.size() == 2,
        "sample pcg counts");
  pcg::PcgPanel panel = sample;
  panel.rules.push_back(rule("trees", "oak",
                             pcg::RuleKind::Scatter, 0.01f, 2.0f));
  check(contains(pcg::validate_panel(panel),
                 "PcgRuleIdDuplicate"),
        "rule id duplicate named");
  panel = sample;
  panel.rules.push_back(rule("pines-2", "pine",
                             pcg::RuleKind::Scatter, 0.005f, 3.0f));
  check(contains(pcg::validate_panel(panel),
                 "PcgRuleDuplicateAssetKind"),
        "duplicate asset kind named");
  panel = sample;
  pcg::Rule disabled = rule("pines-2", "pine",
                            pcg::RuleKind::Scatter, 0.005f, 3.0f);
  disabled.enabled = false;
  panel.rules.push_back(disabled);
  check(pcg::validate_panel(panel).empty(),
        "disabled duplicate asset kind ok");
  panel = sample;
  panel.exclusion_zones.push_back(panel.exclusion_zones[0]);
  check(contains(pcg::validate_panel(panel),
                 "PcgExclusionZoneIdDuplicate"),
        "zone id duplicate named");
  panel = sample;
  panel.exclusion_zones[0].center_x_m = 500.0f;
  check(contains(pcg::validate_panel(panel),
                 "PcgExclusionZoneOutsideArea"),
        "zone outside area named");
  panel = sample;
  panel.generated = true;
  check(contains(pcg::validate_panel(panel),
                 "PcgGeneratedInDataLayer"),
        "generated claim in data layer named");
  check(pcg::point_excluded(sample, 0.0, 0.0),
        "point in circle zone excluded");
  check(pcg::point_excluded(sample, 34.0, -26.0),
        "point in box zone excluded");
  check(!pcg::point_excluded(sample, 40.0, 40.0),
        "point outside zones kept");
  check(pcg::rule_candidates(sample, sample.rules[0]) == 100 &&
            pcg::rule_candidates(sample, sample.rules[1]) == 20 &&
            pcg::rule_candidates(sample, sample.rules[2]) == 10,
        "rule candidates from density and area");
  const pcg::PreviewResult preview = pcg::preview_scatter(sample);
  check(preview.ok() && !preview.generated &&
            preview.seed == 42,
        "preview ok not generated");
  check(preview.total_candidates == 130, "preview candidates");
  std::uint64_t accepted_sum = 0;
  bool accounting = true;
  for (const pcg::RulePreview& entry : preview.rules) {
    accepted_sum += entry.accepted;
    accounting = accounting &&
                 entry.accepted + entry.excluded +
                         entry.spacing_rejected ==
                     entry.candidates;
  }
  check(accepted_sum == preview.total_instances &&
            preview.total_instances <= preview.total_candidates,
        "preview accepted sum");
  check(accounting, "preview rejection accounting exact");
  const pcg::PreviewResult again = pcg::preview_scatter(sample);
  check(again.rules == preview.rules &&
            again.total_instances == preview.total_instances,
        "preview deterministic same seed");
  pcg::PcgPanel exact;
  exact.settings.seed = 7;
  (void)pcg::add_rule(&exact, rule("grass", "tuft",
                                   pcg::RuleKind::Scatter, 0.01f,
                                   0.001f));
  const pcg::PreviewResult exact_preview =
      pcg::preview_scatter(exact);
  check(exact_preview.ok() &&
            exact_preview.total_candidates == 100 &&
            exact_preview.total_instances == 100,
        "preview exact count without zones or spacing");
  pcg::PcgPanel covered = exact;
  pcg::ExclusionZone everywhere;
  everywhere.id = "everywhere";
  everywhere.radius_m = 1000.0f;
  (void)pcg::add_exclusion_zone(&covered, everywhere);
  const pcg::PreviewResult covered_preview =
      pcg::preview_scatter(covered);
  check(covered_preview.ok() &&
            covered_preview.total_instances == 0 &&
            covered_preview.rules[0].excluded == 100,
        "preview exclusion zone removes all");
  pcg::PcgPanel capped = exact;
  capped.settings.max_instances = 10;
  const pcg::PreviewResult over = pcg::preview_scatter(capped);
  check(contains(over.error, "PcgPreviewOverInstanceCap") &&
            contains(over.error, "total_instances=100") &&
            contains(over.error, "truncated=false") &&
            over.total_instances == 100 && !over.generated,
        "preview over cap refused not truncated");
  pcg::PcgPanel huge;
  huge.settings.seed = 3;
  huge.settings.area_width_m = 10000.0f;
  huge.settings.area_depth_m = 10000.0f;
  (void)pcg::add_rule(&huge, rule("forest", "pine",
                                  pcg::RuleKind::Scatter, 0.1f,
                                  1.0f));
  check(contains(pcg::preview_scatter(huge).error,
                 "PcgPreviewOverCandidateCap"),
        "preview over candidate cap named");
  pcg::PcgPanel broken = sample;
  broken.settings.seed = 0;
  check(contains(pcg::preview_scatter(broken).error,
                 "PcgSeedZero"),
        "preview invalid panel named");
}

void test_pcg_transactions_report_serialize() {
  pcg::PcgPanel panel = sample_pcg_panel();
  const pcg::PcgPanel before = panel;
  check(contains(pcg::add_rule(&panel,
                               rule("trees", "oak",
                                    pcg::RuleKind::Scatter, 0.01f,
                                    2.0f)),
                 "PcgRuleIdDuplicate") &&
            panel == before,
        "add duplicate rule refused untouched");
  check(pcg::add_rule(&panel, rule("bushes", "shrub",
                                   pcg::RuleKind::Scatter, 0.004f,
                                   3.0f))
            .empty(),
        "add rule ok");
  check(contains(pcg::update_rule(&panel,
                                  rule("ghost", "oak",
                                       pcg::RuleKind::Scatter,
                                       0.01f, 2.0f)),
                 "PcgRuleUnknown"),
        "update unknown rule named");
  check(contains(pcg::remove_rule(&panel, "ghost"),
                 "PcgRuleUnknown"),
        "remove unknown rule named");
  check(pcg::remove_rule(&panel, "bushes").empty() &&
            panel == before,
        "remove rule restores panel");
  pcg::ExclusionZone zone;
  zone.id = "plaza";
  check(contains(pcg::add_exclusion_zone(&panel, zone),
                 "PcgExclusionZoneIdDuplicate") &&
            panel == before,
        "add duplicate zone refused untouched");
  zone.id = "pond";
  zone.center_x_m = -30.0f;
  zone.center_z_m = 30.0f;
  check(pcg::add_exclusion_zone(&panel, zone).empty(),
        "add zone ok");
  check(contains(pcg::update_exclusion_zone(&panel, [] {
                   pcg::ExclusionZone ghost;
                   ghost.id = "ghost";
                   return ghost;
                 }()),
                 "PcgExclusionZoneUnknown"),
        "update unknown zone named");
  check(contains(pcg::remove_exclusion_zone(&panel, "ghost"),
                 "PcgExclusionZoneUnknown"),
        "remove unknown zone named");
  check(pcg::remove_exclusion_zone(&panel, "pond").empty() &&
            panel == before,
        "remove zone restores panel");
  pcg::PcgSettings bad = panel.settings;
  bad.seed = 0;
  check(contains(pcg::set_settings(&panel, bad), "PcgSeedZero") &&
            panel == before,
        "set settings seed zero refused untouched");
  const pcg::PcgReport report = pcg::report_pcg(panel);
  check(report.ok() && !report.generated &&
            report.rule_count == 3 &&
            report.enabled_rule_count == 3 &&
            report.exclusion_zone_count == 2,
        "pcg report counts");
  check(report.seed == 42 && report.total_candidates == 130 &&
            report.max_instances == 10000,
        "pcg report seed and candidates");
  const pcg::PcgReport empty = pcg::report_pcg(pcg::PcgPanel{});
  check(empty.ok() && empty.rule_count == 0 &&
            empty.total_candidates == 0,
        "empty pcg report ok");
  check(contains(pcg::generate(panel), "PcgGenerateRefused") &&
            contains(pcg::generate(panel), "generated=false") &&
            contains(pcg::generate(panel), "NOT_VERIFIED"),
        "generate refused in data layer");
  check(contains(pcg::describe_panel(panel), "NOT_VERIFIED") &&
            contains(pcg::describe_panel(panel),
                     "generated=false") &&
            contains(pcg::describe_panel(panel), "seed=42"),
        "pcg describe carries caliber");
  check(!pcg::kRealPcgGenerationVerified &&
            !pcg::kRealWindowVerified,
        "pcg verified flags false");
  const pcg::SerializeResult text = pcg::serialize_panel(panel);
  check(text.ok() && !text.generated &&
            contains(text.text, "pcg67-panel v1") &&
            contains(text.text, "generated=false") &&
            contains(text.text, "seed=42"),
        "pcg serialize ok with caliber");
  check(pcg::serialize_panel(panel).text == text.text,
        "pcg serialize deterministic");
  pcg::PcgPanel restored;
  check(pcg::deserialize_panel(text.text, &restored).empty() &&
            restored == panel,
        "pcg serialize round-trip exact");
  check(pcg::preview_scatter(restored).rules ==
            pcg::preview_scatter(panel).rules,
        "pcg preview same after round-trip");
  pcg::PcgPanel target = panel;
  check(contains(pcg::deserialize_panel(
                     replaced(text.text, "generated=false",
                              "generated=true"),
                     &target),
                 "generated_not_false") &&
            target == panel,
        "pcg deserialize generated tamper named");
  check(contains(
            pcg::deserialize_panel(text.text + "extra\n", &target),
            "trailing_lines") &&
            target == panel,
        "pcg deserialize trailing lines named");
  check(contains(pcg::deserialize_panel(
                     replaced(text.text, "seed=42", "seed=0"),
                     &target),
                 "PcgSeedZero") &&
            target == panel,
        "pcg deserialize semantic refusal named");
  const pcg::SerializeResult empty_text =
      pcg::serialize_panel(pcg::PcgPanel{});
  pcg::PcgPanel empty_restored = panel;
  check(empty_text.ok() &&
            pcg::deserialize_panel(empty_text.text, &empty_restored)
                .empty() &&
            empty_restored == pcg::PcgPanel{},
        "empty pcg round-trip");
}

// ---- Script VM ---------------------------------------------
namespace svm = wf::editor::scriptvm67;

svm::ScriptEntry script(const std::string& id,
                        const std::string& path,
                        svm::Language language,
                        const std::string& entry) {
  svm::ScriptEntry entry_script;
  entry_script.id = id;
  entry_script.path = path;
  entry_script.language = language;
  entry_script.entry_point = entry;
  return entry_script;
}
svm::ScriptVmPanel sample_script_panel() {
  svm::ScriptVmPanel panel;
  svm::ScriptEntry player =
      script("player", "scripts/player.aicl", svm::Language::Aicl,
             "main");
  player.builtins = {"log", "clamp", "input_axis"};
  (void)svm::add_script(&panel, player);
  svm::ScriptEntry npc = script("npc", "scripts/npc.aijs",
                                svm::Language::Aijs, "tick");
  npc.instruction_budget = 50000;
  npc.memory_budget_bytes = 524288;
  npc.timeout_ms = 50;
  npc.builtins = {"entity_position", "random_seeded"};
  (void)svm::add_script(&panel, npc);
  svm::ScriptEntry legacy =
      script("legacy", "scripts/legacy.wfscript",
             svm::Language::WfScript, "start");
  legacy.enabled = false;
  legacy.builtins = {"print"};
  (void)svm::add_script(&panel, legacy);
  return panel;
}

void test_script_field_validation() {
  check(std::string(svm::format_name(svm::Language::Aicl)) ==
                "aicl" &&
            std::string(svm::format_name(svm::Language::Aijs)) ==
                "aicl",
        "aicl and aijs one format");
  check(svm::same_format(svm::Language::Aicl,
                         svm::Language::Aijs) &&
            !svm::same_format(svm::Language::Aicl,
                              svm::Language::WfScript),
        "same format helper");
  check(std::string(svm::language_extension(
                svm::Language::Aijs)) == ".aijs" &&
            std::string(svm::language_name(
                svm::Language::WfScript)) == "wfscript",
        "language names and extensions");
  check(svm::is_safe_builtin("log") &&
            !svm::is_safe_builtin("eval") &&
            svm::is_dangerous_builtin("eval") &&
            !svm::is_dangerous_builtin("log"),
        "builtin allow and deny lists");
  check(svm::validate_settings(svm::ScriptSettings{}).empty(),
        "default script settings ok");
  svm::ScriptSettings settings;
  settings.max_total_instructions = 0;
  check(contains(svm::validate_settings(settings),
                 "max_total_instructions"),
        "total instruction budget zero named");
  settings = svm::ScriptSettings{};
  settings.max_total_memory_bytes =
      svm::kMaxTotalMemoryBytesCap + 1;
  check(contains(svm::validate_settings(settings),
                 "max_total_memory_bytes"),
        "total memory budget over cap named");
  svm::ScriptEntry entry =
      script("player", "scripts/player.aicl",
             svm::Language::Aicl, "main");
  check(svm::validate_script(entry).empty(), "script ok");
  entry = script("bad id!", "scripts/player.aicl",
                 svm::Language::Aicl, "main");
  check(contains(svm::validate_script(entry), "ScriptIdInvalid"),
        "script id named");
  entry = script("player", "../escape.aicl", svm::Language::Aicl,
                 "main");
  check(contains(svm::validate_script(entry),
                 "ScriptPathInvalid"),
        "script path escape named");
  entry = script("player", "/abs/player.aicl",
                 svm::Language::Aicl, "main");
  check(contains(svm::validate_script(entry),
                 "ScriptPathInvalid"),
        "script absolute path named");
  entry = script("player", "scripts\\player.aicl",
                 svm::Language::Aicl, "main");
  check(contains(svm::validate_script(entry),
                 "ScriptPathInvalid"),
        "script backslash path named");
  entry = script("player", "scripts/player.aijs",
                 svm::Language::Aicl, "main");
  check(contains(svm::validate_script(entry),
                 "ScriptPathExtensionMismatch") &&
            contains(svm::validate_script(entry),
                     "expected_extension=.aicl") &&
            contains(svm::validate_script(entry), "format=aicl"),
        "extension mismatch named with format");
  entry = script("player", "scripts/player.aicl",
                 svm::Language::Aicl, "9main");
  check(contains(svm::validate_script(entry),
                 "ScriptEntryPointInvalid"),
        "entry point identifier named");
  entry = script("player", "scripts/player.aicl",
                 svm::Language::Aicl, "eval");
  check(contains(svm::validate_script(entry),
                 "ScriptEntryPointDangerous"),
        "entry point dangerous named");
  entry = script("player", "scripts/player.aicl",
                 svm::Language::Aicl, "main");
  entry.instruction_budget = 0;
  check(contains(svm::validate_script(entry),
                 "instruction_budget"),
        "instruction budget zero named");
  entry.instruction_budget = svm::kMaxInstructionBudgetCap + 1;
  check(contains(svm::validate_script(entry),
                 "instruction_budget") &&
            contains(svm::validate_script(entry), "id=player"),
        "instruction budget over cap named");
  entry = script("player", "scripts/player.aicl",
                 svm::Language::Aicl, "main");
  entry.memory_budget_bytes = svm::kMaxMemoryBudgetBytesCap + 1;
  check(contains(svm::validate_script(entry),
                 "memory_budget_bytes"),
        "memory budget over cap named");
  entry = script("player", "scripts/player.aicl",
                 svm::Language::Aicl, "main");
  entry.timeout_ms = 0;
  check(contains(svm::validate_script(entry), "timeout_ms"),
        "timeout zero named");
  entry.timeout_ms = svm::kMaxTimeoutMsCap + 1;
  check(contains(svm::validate_script(entry), "timeout_ms"),
        "timeout over cap named");
  entry = script("player", "scripts/player.aicl",
                 svm::Language::Aicl, "main");
  entry.requests_online = true;
  check(contains(svm::validate_script(entry),
                 "ScriptOnlineNotAuthorized") &&
            contains(svm::validate_script(entry),
                     "a3_online_authorized=false"),
        "online request named unauthorized");
  entry = script("player", "scripts/player.aicl",
                 svm::Language::Aicl, "main");
  entry.builtins = {"log", "eval"};
  check(contains(svm::validate_script(entry),
                 "ScriptDangerousBuiltin") &&
            contains(svm::validate_script(entry), "builtin=eval"),
        "dangerous builtin eval named");
  entry.builtins = {"network_fetch"};
  check(contains(svm::validate_script(entry),
                 "ScriptDangerousBuiltin") &&
            contains(svm::validate_script(entry),
                     "builtin=network_fetch"),
        "dangerous builtin network named");
  entry.builtins = {"aiapi"};
  check(contains(svm::validate_script(entry),
                 "ScriptDangerousBuiltin") &&
            contains(svm::validate_script(entry), "builtin=aiapi"),
        "dangerous builtin aiapi named");
  entry.builtins = {"file_write"};
  check(contains(svm::validate_script(entry),
                 "ScriptDangerousBuiltin"),
        "dangerous builtin file write named");
  entry.builtins = {"teleport_everywhere"};
  check(contains(svm::validate_script(entry),
                 "ScriptUnknownBuiltin"),
        "unknown builtin named");
  entry.builtins = {"log", "log"};
  check(contains(svm::validate_script(entry),
                 "ScriptBuiltinDuplicate"),
        "duplicate builtin named");
}

void test_script_panel_validation() {
  const svm::ScriptVmPanel sample = sample_script_panel();
  check(svm::validate_panel(sample).empty(), "sample scripts ok");
  check(sample.scripts.size() == 3 && !sample.executed &&
            !sample.a3_online_authorized,
        "sample script caliber fields");
  svm::ScriptVmPanel panel = sample;
  panel.scripts.push_back(script("player", "scripts/other.aicl",
                                 svm::Language::Aicl, "main"));
  check(contains(svm::validate_panel(panel),
                 "ScriptIdDuplicate"),
        "script id duplicate named");
  panel = sample;
  panel.scripts.push_back(script("player-2",
                                 "scripts/player.aicl",
                                 svm::Language::Aicl, "main"));
  check(contains(svm::validate_panel(panel),
                 "ScriptPathEntryDuplicate"),
        "path entry duplicate named");
  panel = sample;
  panel.scripts.push_back(script("player-alt",
                                 "scripts/player.aicl",
                                 svm::Language::Aicl, "alt_main"));
  check(svm::validate_panel(panel).empty(),
        "same path other entry ok");
  panel = sample;
  panel.settings.max_total_instructions = 1000;
  check(contains(svm::validate_panel(panel),
                 "ScriptTotalInstructionBudgetExceeded") &&
            contains(svm::validate_panel(panel),
                     "enabled_instructions=150000"),
        "total instruction budget named");
  panel = sample;
  panel.settings.max_total_memory_bytes = 1024;
  check(contains(svm::validate_panel(panel),
                 "ScriptTotalMemoryBudgetExceeded"),
        "total memory budget named");
  panel = sample;
  panel.a3_online_authorized = true;
  check(contains(svm::validate_panel(panel),
                 "ScriptA3OnlineAuthorizedInDataLayer"),
        "a3 authorized claim named");
  panel = sample;
  panel.executed = true;
  check(contains(svm::validate_panel(panel),
                 "ScriptExecutedInDataLayer"),
        "executed claim in data layer named");
  check(svm::enabled_instructions(sample) == 150000 &&
            svm::enabled_memory_bytes(sample) == 1048576 + 524288,
        "enabled budget sums skip disabled");
}

void test_script_transactions_report_serialize() {
  svm::ScriptVmPanel panel = sample_script_panel();
  const svm::ScriptVmPanel before = panel;
  svm::ScriptEntry dangerous =
      script("evil", "scripts/evil.aicl", svm::Language::Aicl,
             "main");
  dangerous.builtins = {"process_spawn"};
  check(contains(svm::add_script(&panel, dangerous),
                 "ScriptDangerousBuiltin") &&
            panel == before,
        "add dangerous script refused untouched");
  svm::ScriptEntry online =
      script("cloud", "scripts/cloud.aijs", svm::Language::Aijs,
             "main");
  online.requests_online = true;
  check(contains(svm::add_script(&panel, online),
                 "ScriptOnlineNotAuthorized") &&
            panel == before,
        "add online script refused untouched");
  svm::ScriptEntry extra =
      script("hud", "scripts/hud.aijs", svm::Language::Aijs,
             "draw");
  extra.builtins = {"clamp"};
  check(svm::add_script(&panel, extra).empty(), "add script ok");
  check(contains(svm::update_script(
                     &panel, script("ghost", "scripts/g.aicl",
                                    svm::Language::Aicl, "main")),
                 "ScriptUnknown"),
        "update unknown script named");
  extra.timeout_ms = 200;
  check(svm::update_script(&panel, extra).empty() &&
            panel.find_script("hud")->timeout_ms == 200,
        "update script ok");
  check(contains(svm::remove_script(&panel, "ghost"),
                 "ScriptUnknown"),
        "remove unknown script named");
  check(svm::remove_script(&panel, "hud").empty() &&
            panel == before,
        "remove script restores panel");
  svm::ScriptSettings tight = panel.settings;
  tight.max_total_instructions = 10;
  check(contains(svm::set_settings(&panel, tight),
                 "ScriptTotalInstructionBudgetExceeded") &&
            panel == before,
        "set settings over budget refused untouched");
  const svm::ScriptVmReport report = svm::report_scriptvm(panel);
  check(report.ok() && !report.executed &&
            !report.a3_online_authorized &&
            report.script_count == 3 && report.enabled_count == 2,
        "script report counts and caliber");
  check(report.aicl_format_count == 2 &&
            report.wfscript_format_count == 1,
        "script report aicl format counts aijs too");
  check(report.enabled_instruction_budget == 150000 &&
            report.max_timeout_ms == 100,
        "script report budgets");
  const svm::ScriptVmReport empty =
      svm::report_scriptvm(svm::ScriptVmPanel{});
  check(empty.ok() && empty.script_count == 0 &&
            empty.max_timeout_ms == 0,
        "empty script report ok");
  check(contains(svm::execute(panel, "player"),
                 "ScriptExecuteRefused") &&
            contains(svm::execute(panel, "player"),
                     "executed=false") &&
            contains(svm::execute(panel, "player"),
                     "a3_online_authorized=false") &&
            contains(svm::execute(panel, "player"),
                     "NOT_VERIFIED"),
        "execute refused in data layer");
  check(contains(svm::execute(panel), "ScriptExecuteRefused"),
        "execute panel refused");
  check(contains(svm::execute(panel, "ghost"), "ScriptUnknown"),
        "execute unknown script named");
  check(contains(svm::request_online(panel, "player"),
                 "ScriptOnlineRefused") &&
            contains(svm::request_online(panel, "player"),
                     "a3_online_authorized=false"),
        "online refused unconditionally");
  svm::ScriptVmPanel tampered = panel;
  tampered.a3_online_authorized = true;
  check(contains(svm::request_online(tampered, "player"),
                 "ScriptOnlineRefused") &&
            contains(svm::request_online(tampered, "player"),
                     "a3_online_authorized=false"),
        "online refused even when panel claims authorized");
  check(contains(svm::request_online(panel, "ghost"),
                 "ScriptUnknown"),
        "online unknown script named");
  check(contains(svm::describe_panel(panel), "NOT_VERIFIED") &&
            contains(svm::describe_panel(panel),
                     "a3_online_authorized=false") &&
            contains(svm::describe_panel(panel),
                     "executed=false") &&
            contains(svm::describe_panel(panel),
                     "aicl_format=2"),
        "script describe carries caliber");
  check(!svm::kRealScriptExecutionVerified &&
            !svm::kRealWindowVerified &&
            !svm::kA3OnlineAuthorized,
        "script verified and online flags false");
  const svm::SerializeResult text = svm::serialize_panel(panel);
  check(text.ok() && !text.executed &&
            !text.a3_online_authorized &&
            contains(text.text, "scriptvm67-panel v1") &&
            contains(text.text, "a3_online_authorized=false") &&
            contains(text.text, "executed=false"),
        "script serialize ok with caliber");
  check(contains(text.text, "language=aijs format=aicl"),
        "script serialize aijs as aicl format");
  check(svm::serialize_panel(panel).text == text.text,
        "script serialize deterministic");
  svm::ScriptVmPanel restored;
  check(svm::deserialize_panel(text.text, &restored).empty() &&
            restored == panel,
        "script serialize round-trip exact");
  svm::ScriptVmPanel target = panel;
  check(contains(svm::deserialize_panel(
                     replaced(text.text,
                              "a3_online_authorized=false",
                              "a3_online_authorized=true"),
                     &target),
                 "a3_online_authorized_not_false") &&
            target == panel,
        "script deserialize a3 tamper named");
  check(contains(svm::deserialize_panel(
                     replaced(text.text, "executed=false",
                              "executed=true"),
                     &target),
                 "executed_not_false") &&
            target == panel,
        "script deserialize executed tamper named");
  check(contains(svm::deserialize_panel(
                     replaced(text.text, "format=aicl",
                              "format=wfscript"),
                     &target),
                 "script_line") &&
            target == panel,
        "script deserialize format relabel named");
  check(contains(svm::deserialize_panel(
                     replaced(text.text, "builtin name=log",
                              "builtin name=eval"),
                     &target),
                 "ScriptDangerousBuiltin") &&
            target == panel,
        "script deserialize dangerous builtin named");
  check(contains(svm::deserialize_panel(
                     replaced(text.text, "requests_online=0",
                              "requests_online=1"),
                     &target),
                 "ScriptOnlineNotAuthorized") &&
            target == panel,
        "script deserialize online tamper named");
  check(contains(
            svm::deserialize_panel(text.text + "extra\n", &target),
            "trailing_lines") &&
            target == panel,
        "script deserialize trailing lines named");
  const svm::SerializeResult empty_text =
      svm::serialize_panel(svm::ScriptVmPanel{});
  svm::ScriptVmPanel empty_restored = panel;
  check(empty_text.ok() &&
            svm::deserialize_panel(empty_text.text, &empty_restored)
                .empty() &&
            empty_restored == svm::ScriptVmPanel{},
        "empty script round-trip");
}

}  // namespace

int main() {
  test_streaming_field_validation();
  test_streaming_panel_validation();
  test_streaming_transactions_report_serialize();
  test_pcg_field_validation();
  test_pcg_panel_and_preview();
  test_pcg_transactions_report_serialize();
  test_script_field_validation();
  test_script_panel_validation();
  test_script_transactions_report_serialize();
  std::printf("editor67 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
