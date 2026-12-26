// P2 world streaming / HLOD / vegetation CPU reference
// tests (2026-12-25). Software layer only; no GPU
// instancing, proxy art generation, or render wiring,
// real GPU NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <vector>

#include "weftforge/world/world_streaming.h"

using namespace wf;
using namespace wf::world;

namespace {

StreamingConfig small_config() {
  StreamingConfig c;
  c.world_min_x = -500.0f;
  c.world_min_z = -500.0f;
  c.world_size_m = 1000.0f;
  c.cell_size_m = 100.0f;  // 10x10
  c.load_radius_m = 200.0f;
  c.hysteresis_m = 100.0f;
  c.core_radius_m = 100.0f;
  c.near_radius_m = 200.0f;
  c.load_budget_per_frame = 100;
  c.unload_budget_per_frame = 100;
  return c;
}

// Drive planner to steady state at a focus point.
void settle(StreamingPlanner& p, float x, float z) {
  for (int i = 0; i < 200; ++i) {
    const FramePlan plan = p.update(x, z);
    p.complete_all_in_flight();
    if (plan.pending_loads == 0 && plan.pending_unloads == 0 &&
        plan.started_loads.empty() &&
        plan.started_unloads.empty())
      break;
  }
}

physics::HeightfieldGrid make_terrain(float rise_per_cell) {
  // 51x51 samples, 4 m spacing, origin (-100,-100):
  // covers [-100,100]^2, height grows with +x.
  std::vector<float> h(51 * 51);
  for (int iz = 0; iz < 51; ++iz)
    for (int ix = 0; ix < 51; ++ix)
      h[iz * 51 + ix] = rise_per_cell * static_cast<float>(ix);
  return physics::HeightfieldGrid({-100.0f, 0.0f, -100.0f},
                                  4.0f, 51, 51, h);
}

}  // namespace

TEST_CASE("streaming config and cell addressing",
          "[streaming]") {
  StreamingPlanner p(StreamingConfig{});
  REQUIRE(p.valid());
  REQUIRE(p.cells_per_side() == 16);  // 2000/125
  REQUIRE(p.cell_at(-1000.0f, -1000.0f) == CellCoord{0, 0});
  REQUIRE(p.cell_at(999.0f, 999.0f) == CellCoord{15, 15});
  REQUIRE_FALSE(p.cell_at(1001.0f, 0.0f).has_value());
  REQUIRE(p.rect_distance({8, 8}, 0.0f, 0.0f) == 0.0f);
  REQUIRE(p.ring_of({8, 8}, 0.0f, 0.0f) == Ring::Core);
  REQUIRE(p.ring_of({0, 0}, 0.0f, 0.0f) == Ring::Outside);

  StreamingConfig bad;
  bad.cell_size_m = 0.0f;
  StreamingPlanner invalid(bad);
  REQUIRE_FALSE(invalid.valid());
  REQUIRE(invalid.error() == StreamError::InvalidConfig);
  bad = StreamingConfig{};
  bad.load_budget_per_frame = 0;
  REQUIRE_FALSE(StreamingPlanner(bad).valid());
}

TEST_CASE("streaming budget priority and settle",
          "[streaming]") {
  StreamingConfig c;  // 2x2 km defaults, budget 4/frame
  StreamingPlanner p(c);
  const FramePlan first = p.update(0.0f, 0.0f);
  REQUIRE(first.started_loads.size() == 4);
  REQUIRE(first.pending_loads > 0);
  REQUIRE(first.desired_cells > 4);
  // Nearest first: rect distances non-decreasing.
  float prev = -1.0f;
  for (const CellCoord cell : first.started_loads) {
    const float d = p.rect_distance(cell, 0.0f, 0.0f);
    REQUIRE(d >= prev);
    prev = d;
    REQUIRE(p.state(cell) == CellState::Loading);
  }
  settle(p, 0.0f, 0.0f);
  const auto loaded = p.cells_in_state(CellState::Loaded);
  REQUIRE(loaded.size() == first.desired_cells);
  for (const CellCoord cell : loaded)
    REQUIRE(p.rect_distance(cell, 0.0f, 0.0f) <=
            c.load_radius_m);
}

TEST_CASE("streaming hysteresis prevents thrash",
          "[streaming]") {
  StreamingPlanner p(small_config());
  settle(p, 0.0f, 0.0f);
  const std::size_t loaded0 =
      p.count_state(CellState::Loaded);
  REQUIRE(loaded0 > 0);
  // Oscillate focus inside the hysteresis band: cells at
  // rect distance (200, 300] must stay resident, and no
  // load/unload churn may occur once settled at each end
  // of a small oscillation.
  for (int i = 0; i < 10; ++i) {
    const float x = (i % 2 == 0) ? 60.0f : -60.0f;
    const FramePlan plan = p.update(x, 0.0f);
    p.complete_all_in_flight();
    REQUIRE(plan.started_unloads.empty());
    REQUIRE(plan.cancelled_loads.empty());
  }
  // Move far away: previous cells unload (farthest
  // first), new neighbourhood loads.
  const FramePlan jump = p.update(450.0f, 450.0f);
  REQUIRE_FALSE(jump.started_unloads.empty());
  float prev = 1e9f;
  for (const CellCoord cell : jump.started_unloads) {
    const float d = p.rect_distance(cell, 450.0f, 450.0f);
    REQUIRE(d <= prev);
    prev = d;
  }
  settle(p, 450.0f, 450.0f);
  for (const CellCoord cell :
       p.cells_in_state(CellState::Loaded))
    REQUIRE(p.rect_distance(cell, 450.0f, 450.0f) <= 300.0f);
}

TEST_CASE("streaming state machine named rejects",
          "[streaming]") {
  StreamingPlanner p(small_config());
  const CellCoord c{5, 5};
  REQUIRE(p.complete_load(c) == StreamError::NotLoading);
  REQUIRE(p.complete_unload(c) == StreamError::NotUnloading);
  REQUIRE(p.transition(c, CellState::Loaded) ==
          StreamError::BadTransition);
  REQUIRE(p.transition({-1, 0}, CellState::Loading) ==
          StreamError::OutOfWorld);
  REQUIRE(p.transition(c, CellState::Loading) ==
          StreamError::Ok);
  REQUIRE(p.transition(c, CellState::Unloading) ==
          StreamError::BadTransition);
  REQUIRE(p.complete_load(c) == StreamError::Ok);
  REQUIRE(p.transition(c, CellState::Loading) ==
          StreamError::BadTransition);
  REQUIRE(p.transition(c, CellState::Unloading) ==
          StreamError::Ok);
  REQUIRE(p.complete_unload(c) == StreamError::Ok);
  REQUIRE(p.state(c) == CellState::Unloaded);
}

TEST_CASE("streaming movement path deterministic",
          "[streaming]") {
  const std::vector<std::pair<float, float>> path = {
      {-800.0f, -800.0f}, {-400.0f, -600.0f},
      {0.0f, -200.0f},    {300.0f, 100.0f},
      {700.0f, 500.0f},   {900.0f, 900.0f},
      {0.0f, 0.0f},       {-900.0f, 800.0f}};
  std::vector<std::vector<CellCoord>> runs[2];
  for (int r = 0; r < 2; ++r) {
    StreamingPlanner p(StreamingConfig{});
    for (const auto& [x, z] : path) {
      settle(p, x, z);
      runs[r].push_back(p.cells_in_state(CellState::Loaded));
      // Every desired cell resident; nothing resident
      // beyond the unload radius.
      for (std::int32_t iz = 0; iz < 16; ++iz)
        for (std::int32_t ix = 0; ix < 16; ++ix) {
          const CellCoord cell{ix, iz};
          const float d = p.rect_distance(cell, x, z);
          if (d <= 500.0f)
            REQUIRE(p.state(cell) == CellState::Loaded);
          if (p.state(cell) == CellState::Loaded)
            REQUIRE(d <= 625.0f);
        }
    }
  }
  REQUIRE(runs[0] == runs[1]);
}

TEST_CASE("streaming resident cap and load cancel",
          "[streaming]") {
  StreamingConfig c = small_config();
  c.max_resident_cells = 5;
  StreamingPlanner capped(c);
  settle(capped, 0.0f, 0.0f);
  REQUIRE(capped.count_state(CellState::Loaded) <= 5);

  StreamingPlanner p(small_config());
  const FramePlan first = p.update(0.0f, 0.0f);
  REQUIRE_FALSE(first.started_loads.empty());
  // Teleport away before loads complete: in-flight
  // loads beyond the unload radius are cancelled.
  const FramePlan jump = p.update(450.0f, 450.0f);
  REQUIRE_FALSE(jump.cancelled_loads.empty());
  for (const CellCoord cell : jump.cancelled_loads)
    REQUIRE(p.state(cell) == CellState::Unloaded);
}

TEST_CASE("hlod tier selection with hysteresis", "[hlod]") {
  HlodSelector sel(HlodConfig{});
  REQUIRE(sel.valid());
  REQUIRE(sel.tier_at(250.0f) == HlodTier::Full);
  REQUIRE(sel.tier_at(251.0f) == HlodTier::Proxy);
  REQUIRE(sel.tier_at(600.0f) == HlodTier::Proxy);
  REQUIRE(sel.tier_at(1500.0f) == HlodTier::Impostor);
  REQUIRE(sel.tier_at(1501.0f) == HlodTier::Culled);

  REQUIRE(sel.update(1, 100.0f) == HlodTier::Full);
  // Inside threshold+hysteresis (290): no downgrade.
  REQUIRE(sel.update(1, 280.0f) == HlodTier::Full);
  REQUIRE(sel.update(1, 300.0f) == HlodTier::Proxy);
  // Back inside 250 but above 250-40: stays Proxy.
  REQUIRE(sel.update(1, 240.0f) == HlodTier::Proxy);
  REQUIRE(sel.update(1, 200.0f) == HlodTier::Full);
  // Big jump downgrades through tiers in one update.
  REQUIRE(sel.update(1, 5000.0f) == HlodTier::Culled);
  REQUIRE(sel.update(1, 100.0f) == HlodTier::Full);
}

TEST_CASE("hlod batches deterministic and budgeted",
          "[hlod]") {
  HlodSelector sel(HlodConfig{});
  std::vector<HlodObject> objs;
  std::vector<HlodTier> tiers;
  for (std::uint64_t i = 0; i < 12; ++i) {
    HlodObject o;
    o.id = i;
    o.bounds_min = {static_cast<float>(i), 0, 0};
    o.bounds_max = {static_cast<float>(i) + 2, 5, 2};
    o.triangles_full = 10000;
    o.material_id = static_cast<std::uint32_t>(i % 2);
    o.cell = {static_cast<std::int32_t>(i % 3), 0};
    objs.push_back(o);
    tiers.push_back(i % 4 == 0 ? HlodTier::Full
                    : i % 4 == 1 ? HlodTier::Proxy
                    : i % 4 == 2 ? HlodTier::Impostor
                                 : HlodTier::Culled);
  }
  const auto batches = build_hlod_batches(objs, tiers, sel);
  // Shuffled input -> identical batches.
  std::vector<HlodObject> objs2 = objs;
  std::vector<HlodTier> tiers2 = tiers;
  std::reverse(objs2.begin(), objs2.end());
  std::reverse(tiers2.begin(), tiers2.end());
  const auto batches2 = build_hlod_batches(objs2, tiers2, sel);
  REQUIRE(batches.size() == batches2.size());
  std::size_t total_objects = 0;
  for (std::size_t i = 0; i < batches.size(); ++i) {
    REQUIRE(batches[i].cell == batches2[i].cell);
    REQUIRE(batches[i].tier == batches2[i].tier);
    REQUIRE(batches[i].object_ids == batches2[i].object_ids);
    REQUIRE(batches[i].triangle_budget ==
            batches2[i].triangle_budget);
    total_objects += batches[i].object_count;
    // Per-object budget ceilings hold per tier.
    const std::uint32_t per =
        batches[i].tier == HlodTier::Full ? 10000
        : batches[i].tier == HlodTier::Proxy ? 2000
                                             : 32;
    REQUIRE(batches[i].triangle_budget ==
            per * batches[i].object_count);
  }
  REQUIRE(total_objects == 9);  // 3 culled excluded

  const ProxyRequest req =
      make_proxy_request(objs[1], HlodTier::Proxy, sel);
  REQUIRE(req.target_triangles == 2000);
  REQUIRE_FALSE(req.generated);  // data layer only
  REQUIRE(req.atlas_slot == -1);
}

TEST_CASE("vegetation scatter deterministic and grounded",
          "[vegetation]") {
  const auto terrain = make_terrain(0.4f);  // slope 0.1
  ScatterConfig cfg;
  cfg.seed = 42;
  cfg.area_min_x = -100.0f;
  cfg.area_min_z = -100.0f;
  cfg.area_size_m = 200.0f;
  cfg.spacing_m = 4.0f;
  VegetationSpecies tree;
  tree.id = 1;
  tree.max_slope = 0.5f;
  const auto a = scatter_vegetation(cfg, {tree}, &terrain);
  const auto b = scatter_vegetation(cfg, {tree}, &terrain);
  REQUIRE_FALSE(a.empty());
  REQUIRE(a.size() == b.size());
  for (std::size_t i = 0; i < a.size(); ++i) {
    REQUIRE(a[i].position.x == b[i].position.x);
    REQUIRE(a[i].position.y == b[i].position.y);
    REQUIRE(a[i].position.z == b[i].position.z);
    REQUIRE(a[i].species_id == b[i].species_id);
    // Grounded: y equals terrain height sample.
    const auto s =
        terrain.sample(a[i].position.x, a[i].position.z);
    REQUIRE(s.has_value());
    REQUIRE(std::abs(a[i].position.y - s->height) < 1e-4f);
    REQUIRE(a[i].wind_phase >= 0.0f);
    REQUIRE(a[i].wind_phase < 6.2831855f);
  }
  cfg.seed = 43;
  const auto c = scatter_vegetation(cfg, {tree}, &terrain);
  REQUIRE(c.size() == a.size());  // same grid, new jitter
  REQUIRE(c[0].position.x != a[0].position.x);
}

TEST_CASE("vegetation mask slope biome height filters",
          "[vegetation]") {
  ScatterConfig cfg;
  cfg.seed = 7;
  cfg.area_min_x = -100.0f;
  cfg.area_min_z = -100.0f;
  cfg.area_size_m = 200.0f;
  cfg.spacing_m = 4.0f;
  VegetationSpecies sp;
  sp.id = 1;

  // Density mask zero -> nothing.
  cfg.density_mask = [](float, float) { return 0.0f; };
  REQUIRE(scatter_vegetation(cfg, {sp}, nullptr).empty());
  // Density mask west half only.
  cfg.density_mask = [](float x, float) {
    return x < 0.0f ? 1.0f : 0.0f;
  };
  const auto west = scatter_vegetation(cfg, {sp}, nullptr);
  REQUIRE_FALSE(west.empty());
  for (const auto& i : west) REQUIRE(i.position.x < 0.0f);
  cfg.density_mask = nullptr;

  // Steep terrain (slope 2.0) vs max_slope 0.5 -> none;
  // tolerant species -> some.
  const auto steep = make_terrain(8.0f);
  sp.max_slope = 0.5f;
  REQUIRE(scatter_vegetation(cfg, {sp}, &steep).empty());
  sp.max_slope = 3.0f;
  REQUIRE_FALSE(
      scatter_vegetation(cfg, {sp}, &steep).empty());
  sp.max_slope = 1e9f;

  // Biome mask: biome 0 west, 1 east; species bit0 only.
  cfg.biome_at = [](float x, float) {
    return static_cast<std::uint8_t>(x < 0.0f ? 0 : 1);
  };
  sp.biome_mask = 1u << 0;
  const auto biome0 = scatter_vegetation(cfg, {sp}, nullptr);
  REQUIRE_FALSE(biome0.empty());
  for (const auto& i : biome0) REQUIRE(i.position.x < 0.0f);
  cfg.biome_at = nullptr;
  sp.biome_mask = 0xFFFFFFFFu;

  // Height band: gentle ramp heights 0..20 over x;
  // band [10, 20] keeps only the east part.
  const auto ramp = make_terrain(0.4f);
  sp.min_height_m = 10.0f;
  sp.max_height_m = 20.0f;
  const auto band = scatter_vegetation(cfg, {sp}, &ramp);
  REQUIRE_FALSE(band.empty());
  for (const auto& i : band) {
    REQUIRE(i.position.y >= 10.0f);
    REQUIRE(i.position.y <= 20.0f);
  }
}

TEST_CASE("vegetation index culling matches brute force",
          "[vegetation]") {
  ScatterConfig cfg;
  cfg.seed = 99;
  cfg.area_min_x = -200.0f;
  cfg.area_min_z = -200.0f;
  cfg.area_size_m = 400.0f;
  cfg.spacing_m = 4.0f;
  VegetationSpecies tree;
  tree.id = 1;
  tree.density_weight = 3.0f;
  VegetationSpecies bush;
  bush.id = 2;
  bush.density_weight = 1.0f;
  bush.cull_radius_m = 1.0f;
  const auto inst =
      scatter_vegetation(cfg, {tree, bush}, nullptr);
  REQUIRE(inst.size() > 5000);
  VegetationIndex index(inst, 16.0f);

  const auto got = index.query_radius(30.0f, -40.0f, 75.0f);
  std::vector<std::uint32_t> want;
  for (std::size_t i = 0; i < inst.size(); ++i) {
    const float dx = inst[i].position.x - 30.0f;
    const float dz = inst[i].position.z + 40.0f;
    if (dx * dx + dz * dz <= 75.0f * 75.0f)
      want.push_back(static_cast<std::uint32_t>(i));
  }
  REQUIRE(got == want);
  REQUIRE_FALSE(got.empty());

  // Frustum = axis box x,z in [-50,50], y unbounded.
  const std::array<std::array<float, 4>, 6> planes = {{
      {1, 0, 0, 50},   // x >= -50
      {-1, 0, 0, 50},  // x <= 50
      {0, 0, 1, 50},
      {0, 0, -1, 50},
      {0, 1, 0, 1000},
      {0, -1, 0, 1000},
  }};
  const auto in_frustum =
      index.query_frustum(planes, {tree, bush});
  REQUIRE_FALSE(in_frustum.empty());
  for (const std::uint32_t i : in_frustum) {
    // Sphere-expanded box: centre within radius slack.
    REQUIRE(std::abs(inst[i].position.x) <= 50.0f + 3.6f);
    REQUIRE(std::abs(inst[i].position.z) <= 50.0f + 3.6f);
  }
  // Every instance well inside the box is included.
  std::size_t deep_inside = 0;
  for (std::size_t i = 0; i < inst.size(); ++i) {
    if (std::abs(inst[i].position.x) < 40.0f &&
        std::abs(inst[i].position.z) < 40.0f) {
      ++deep_inside;
      REQUIRE(std::binary_search(
          in_frustum.begin(), in_frustum.end(),
          static_cast<std::uint32_t>(i)));
    }
  }
  REQUIRE(deep_inside > 0);

  const auto batches = index.batch_by_species(got);
  std::size_t sum = 0;
  for (const auto& b : batches) {
    sum += b.indices.size();
    for (const std::uint32_t i : b.indices)
      REQUIRE(inst[i].species_id == b.species_id);
  }
  REQUIRE(sum == got.size());
  REQUIRE(batches.size() == 2);
}

TEST_CASE("vegetation 10k instance query timing",
          "[vegetation][perf]") {
  ScatterConfig cfg;
  cfg.seed = 5;
  cfg.area_min_x = -200.0f;
  cfg.area_min_z = -200.0f;
  cfg.area_size_m = 400.0f;
  cfg.spacing_m = 2.0f;  // up to 40k candidates
  VegetationSpecies tree;
  tree.id = 1;
  const auto inst = scatter_vegetation(cfg, {tree}, nullptr);
  REQUIRE(inst.size() >= 10000);
  VegetationIndex index(inst, 16.0f);
  const auto t0 = std::chrono::steady_clock::now();
  std::size_t hits = 0;
  for (int q = 0; q < 100; ++q) {
    const float x = -150.0f + static_cast<float>(q % 10) * 30.0f;
    const float z = -150.0f + static_cast<float>(q / 10) * 30.0f;
    hits += index.query_radius(x, z, 60.0f).size();
  }
  const auto t1 = std::chrono::steady_clock::now();
  const double ms =
      std::chrono::duration<double, std::milli>(t1 - t0)
          .count();
  WARN("instances=" << inst.size() << " 100 radius queries "
       << ms << " ms total, hits=" << hits);
  REQUIRE(hits > 0);
}
