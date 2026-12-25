// PCG graph CPU data-layer tests (2026-12-25).
// Deterministic point generation only; no editor UI,
// mesh spawning, or GPU compute. Real GPU NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <set>

#include "weftforge/world/pcg_graph.h"

using namespace wf;
using namespace wf::world;

namespace {
PcgNode node(std::uint32_t id, PcgNodeKind kind) {
  PcgNode n;
  n.id = id;
  n.kind = kind;
  return n;
}
// Sloped plane terrain: h = 0.1*x over [-100,100]^2.
physics::HeightfieldGrid slope_terrain() {
  const std::int32_t n = 41;
  std::vector<float> h(static_cast<std::size_t>(n) * n);
  for (std::int32_t iz = 0; iz < n; ++iz)
    for (std::int32_t ix = 0; ix < n; ++ix)
      h[static_cast<std::size_t>(iz) * n + ix] =
          0.1f * (-100.0f + 5.0f * static_cast<float>(ix));
  return physics::HeightfieldGrid({-100.0f, 0.0f, -100.0f}, 5.0f,
                                  n, n, std::move(h));
}
std::uint64_t hash_points(const std::vector<PcgPoint>& pts) {
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&](std::uint64_t v) {
    h ^= v;
    h *= 1099511628211ull;
  };
  for (const auto& p : pts) {
    mix(p.seed);
    mix(static_cast<std::uint64_t>(
        std::llround(p.position.x * 10000.0)));
    mix(static_cast<std::uint64_t>(
        std::llround(p.position.y * 10000.0)));
    mix(static_cast<std::uint64_t>(
        std::llround(p.position.z * 10000.0)));
  }
  return h;
}
}  // namespace

TEST_CASE("pcg scatter deterministic and density filtered",
          "[pcg]") {
  auto build = [](std::uint64_t seed, float min_density) {
    PcgGraph g(seed);
    auto scatter = node(1, PcgNodeKind::Scatter);
    scatter.params.area_min_x = -50.0f;
    scatter.params.area_min_z = -50.0f;
    scatter.params.area_size_x = 100.0f;
    scatter.params.area_size_z = 100.0f;
    scatter.params.spacing_m = 4.0f;
    auto filter = node(2, PcgNodeKind::Filter);
    filter.params.min_density = min_density;
    REQUIRE(g.add_node(scatter) == PcgError::Ok);
    REQUIRE(g.add_node(filter) == PcgError::Ok);
    REQUIRE(g.add_node(node(3, PcgNodeKind::Output)) ==
            PcgError::Ok);
    REQUIRE(g.connect(1, 2, 0) == PcgError::Ok);
    REQUIRE(g.connect(2, 3, 0) == PcgError::Ok);
    return g;
  };
  const auto all = build(7, -1.0f).evaluate(nullptr);
  REQUIRE(all.error == PcgError::Ok);
  REQUIRE(all.points.size() == 25u * 25u);
  for (const auto& p : all.points) {
    REQUIRE(p.density >= 0.0f);
    REQUIRE(p.density <= 1.0f);
    REQUIRE(p.position.x >= -50.0f);
    REQUIRE(p.position.x <= 50.0f);
  }
  // Same seed -> bit-identical set; other seed differs.
  const auto again = build(7, -1.0f).evaluate(nullptr);
  REQUIRE(hash_points(all.points) == hash_points(again.points));
  const auto other = build(8, -1.0f).evaluate(nullptr);
  REQUIRE(hash_points(all.points) != hash_points(other.points));
  // Density filter keeps exactly the points above threshold
  // (subset of the unfiltered set, same order/seeds).
  const auto dense = build(7, 0.6f).evaluate(nullptr);
  REQUIRE(dense.error == PcgError::Ok);
  REQUIRE(!dense.points.empty());
  REQUIRE(dense.points.size() < all.points.size());
  std::set<std::uint64_t> all_seeds;
  for (const auto& p : all.points) all_seeds.insert(p.seed);
  for (const auto& p : dense.points) {
    REQUIRE(p.density >= 0.6f);
    REQUIRE(all_seeds.count(p.seed) == 1);
  }
}

TEST_CASE("pcg terrain sample grounds and slope filter",
          "[pcg]") {
  const auto terrain = slope_terrain();
  REQUIRE(terrain.valid());
  PcgGraph g(3);
  auto scatter = node(1, PcgNodeKind::Scatter);
  scatter.params.area_min_x = -40.0f;
  scatter.params.area_min_z = -40.0f;
  scatter.params.area_size_x = 80.0f;
  scatter.params.area_size_z = 80.0f;
  scatter.params.spacing_m = 8.0f;
  REQUIRE(g.add_node(scatter) == PcgError::Ok);
  REQUIRE(g.add_node(node(2, PcgNodeKind::TerrainSample)) ==
          PcgError::Ok);
  auto filter = node(3, PcgNodeKind::Filter);
  filter.params.max_slope = 0.05f;  // plane slope is 0.1
  REQUIRE(g.add_node(filter) == PcgError::Ok);
  REQUIRE(g.add_node(node(4, PcgNodeKind::Output)) ==
          PcgError::Ok);
  REQUIRE(g.connect(1, 2, 0) == PcgError::Ok);
  REQUIRE(g.connect(2, 3, 0) == PcgError::Ok);
  REQUIRE(g.connect(3, 4, 0) == PcgError::Ok);
  const auto r = g.evaluate(&terrain);
  REQUIRE(r.error == PcgError::Ok);
  REQUIRE(r.points.empty());  // all too steep

  // Without the slope rule: grounded on h=0.1x, slope 0.1.
  PcgGraph g2(3);
  REQUIRE(g2.add_node(scatter) == PcgError::Ok);
  REQUIRE(g2.add_node(node(2, PcgNodeKind::TerrainSample)) ==
          PcgError::Ok);
  REQUIRE(g2.add_node(node(3, PcgNodeKind::Output)) ==
          PcgError::Ok);
  REQUIRE(g2.connect(1, 2, 0) == PcgError::Ok);
  REQUIRE(g2.connect(2, 3, 0) == PcgError::Ok);
  const auto r2 = g2.evaluate(&terrain);
  REQUIRE(r2.error == PcgError::Ok);
  REQUIRE(!r2.points.empty());
  for (const auto& p : r2.points) {
    REQUIRE(p.terrain_sampled);
    REQUIRE(std::abs(p.position.y - 0.1f * p.position.x) < 1e-4f);
    REQUIRE(std::abs(p.slope - 0.1f) < 1e-4f);
  }
  // Slope rule on unsampled points fails them (no silent
  // flat-ground pass).
  PcgGraph g3(3);
  REQUIRE(g3.add_node(scatter) == PcgError::Ok);
  REQUIRE(g3.add_node(filter) == PcgError::Ok);
  REQUIRE(g3.add_node(node(4, PcgNodeKind::Output)) ==
          PcgError::Ok);
  REQUIRE(g3.connect(1, 3, 0) == PcgError::Ok);
  REQUIRE(g3.connect(3, 4, 0) == PcgError::Ok);
  REQUIRE(g3.evaluate(&terrain).points.empty());
}

TEST_CASE("pcg path spline, distance filter, merge, transform",
          "[pcg]") {
  PcgGraph g(11);
  auto scatter = node(1, PcgNodeKind::Scatter);
  scatter.params.area_min_x = -50.0f;
  scatter.params.area_min_z = -50.0f;
  scatter.params.area_size_x = 100.0f;
  scatter.params.area_size_z = 100.0f;
  scatter.params.spacing_m = 5.0f;
  auto spline = node(2, PcgNodeKind::PathSpline);
  spline.params.control_points = {{-50.0f, 0.0f, 0.0f},
                                  {0.0f, 0.0f, 0.0f},
                                  {50.0f, 0.0f, 0.0f}};
  spline.params.path_spacing_m = 5.0f;
  auto filter = node(3, PcgNodeKind::Filter);
  filter.params.min_dist_path = 10.0f;  // keep off the road
  auto along = node(4, PcgNodeKind::PointsFromPath);
  along.params.path_spacing_m = 10.0f;
  along.params.species_id = 9;
  auto xform = node(5, PcgNodeKind::Transform);
  xform.params.translate = {0.0f, 0.0f, 3.0f};
  REQUIRE(g.add_node(scatter) == PcgError::Ok);
  REQUIRE(g.add_node(spline) == PcgError::Ok);
  REQUIRE(g.add_node(filter) == PcgError::Ok);
  REQUIRE(g.add_node(along) == PcgError::Ok);
  REQUIRE(g.add_node(xform) == PcgError::Ok);
  REQUIRE(g.add_node(node(6, PcgNodeKind::Merge)) ==
          PcgError::Ok);
  REQUIRE(g.add_node(node(7, PcgNodeKind::Output)) ==
          PcgError::Ok);
  REQUIRE(g.connect(1, 3, 0) == PcgError::Ok);
  REQUIRE(g.connect(2, 3, 1) == PcgError::Ok);
  REQUIRE(g.connect(2, 4, 0) == PcgError::Ok);
  REQUIRE(g.connect(4, 5, 0) == PcgError::Ok);
  REQUIRE(g.connect(3, 6, 0) == PcgError::Ok);
  REQUIRE(g.connect(5, 6, 1) == PcgError::Ok);
  REQUIRE(g.connect(6, 7, 0) == PcgError::Ok);
  const auto r = g.evaluate(nullptr);
  REQUIRE(r.error == PcgError::Ok);
  std::size_t roadside = 0;
  for (const auto& p : r.points) {
    if (p.species_id == 9) {
      ++roadside;
      REQUIRE(std::abs(p.position.z - 3.0f) < 1e-3f);
      REQUIRE(p.position.x >= -50.0f);
      REQUIRE(p.position.x <= 50.0f);
    } else {
      REQUIRE(p.dist_path >= 10.0f);
      REQUIRE(std::abs(p.position.z) >= 9.99f);
    }
  }
  // 100 m straight path at 10 m spacing -> ~11 points.
  REQUIRE(roadside >= 10);
  REQUIRE(roadside <= 12);
  const auto again = g.evaluate(nullptr);
  REQUIRE(hash_points(r.points) == hash_points(again.points));

  // P2 interfaces: vegetation conversion + cell bucketing
  // cover every point exactly once.
  const auto veg = pcg_to_vegetation(r.points, 0.7f);
  REQUIRE(veg.size() == r.points.size());
  for (std::size_t i = 0; i < veg.size(); ++i) {
    REQUIRE(veg[i].position.x == r.points[i].position.x);
    REQUIRE(veg[i].wind_phase >= 0.0f);
    REQUIRE(veg[i].wind_phase < 6.28319f);
  }
  const auto buckets =
      pcg_bucket_by_cell(r.points, 25.0f, -50.0f, -50.0f);
  std::size_t total = 0;
  for (const auto& [cell, idx] : buckets) {
    total += idx.size();
    for (const std::size_t i : idx) {
      REQUIRE(static_cast<std::int32_t>(std::floor(
                  (r.points[i].position.x + 50.0f) / 25.0f)) ==
              cell.ix);
    }
  }
  REQUIRE(total == r.points.size());
}

TEST_CASE("pcg graph validation named rejects", "[pcg]") {
  PcgGraph g(1);
  REQUIRE(g.evaluate(nullptr).error == PcgError::NoOutput);
  REQUIRE(g.add_node(node(1, PcgNodeKind::Scatter)) ==
          PcgError::Ok);
  REQUIRE(g.add_node(node(1, PcgNodeKind::Scatter)) ==
          PcgError::DuplicateNode);
  REQUIRE(g.add_node(node(0, PcgNodeKind::Scatter)) ==
          PcgError::InvalidParam);
  auto spline = node(2, PcgNodeKind::PathSpline);
  spline.params.control_points = {{0, 0, 0}, {10, 0, 0}};
  REQUIRE(g.add_node(spline) == PcgError::Ok);
  REQUIRE(g.add_node(node(3, PcgNodeKind::Filter)) ==
          PcgError::Ok);
  // Path into Points slot, Points into Path slot.
  REQUIRE(g.connect(2, 3, 0) == PcgError::TypeMismatch);
  REQUIRE(g.connect(1, 3, 1) == PcgError::TypeMismatch);
  REQUIRE(g.connect(1, 3, 0) == PcgError::Ok);
  REQUIRE(g.connect(1, 3, 0) == PcgError::SlotOccupied);
  REQUIRE(g.connect(1, 3, 5) == PcgError::SlotOutOfRange);
  REQUIRE(g.connect(99, 3, 1) == PcgError::UnknownNode);
  REQUIRE(g.add_node(node(4, PcgNodeKind::Output)) ==
          PcgError::Ok);
  REQUIRE(g.add_node(node(5, PcgNodeKind::Output)) ==
          PcgError::DuplicateOutput);
  REQUIRE(g.connect(3, 4, 0) == PcgError::Ok);
  REQUIRE(g.validate() == PcgError::Ok);

  // Cycle: two transforms feeding each other.
  PcgGraph cyc(1);
  REQUIRE(cyc.add_node(node(1, PcgNodeKind::Transform)) ==
          PcgError::Ok);
  REQUIRE(cyc.add_node(node(2, PcgNodeKind::Transform)) ==
          PcgError::Ok);
  REQUIRE(cyc.add_node(node(3, PcgNodeKind::Output)) ==
          PcgError::Ok);
  REQUIRE(cyc.connect(1, 2, 0) == PcgError::Ok);
  REQUIRE(cyc.connect(2, 1, 0) == PcgError::Ok);
  REQUIRE(cyc.connect(2, 3, 0) == PcgError::Ok);
  REQUIRE(cyc.validate() == PcgError::Cycle);
  REQUIRE(cyc.evaluate(nullptr).error == PcgError::Cycle);

  // Missing required input + distance rule without path.
  PcgGraph miss(1);
  auto f = node(1, PcgNodeKind::Filter);
  f.params.min_dist_path = 5.0f;
  REQUIRE(miss.add_node(node(2, PcgNodeKind::Scatter)) ==
          PcgError::Ok);
  REQUIRE(miss.add_node(f) == PcgError::Ok);
  REQUIRE(miss.add_node(node(3, PcgNodeKind::Output)) ==
          PcgError::Ok);
  REQUIRE(miss.connect(2, 1, 0) == PcgError::Ok);
  REQUIRE(miss.connect(1, 3, 0) == PcgError::Ok);
  REQUIRE(miss.validate() == PcgError::MissingInput);

  // Invalid params.
  PcgGraph bad(1);
  auto s = node(1, PcgNodeKind::Scatter);
  s.params.spacing_m = 0.0f;
  REQUIRE(bad.add_node(s) == PcgError::Ok);
  REQUIRE(bad.add_node(node(2, PcgNodeKind::Output)) ==
          PcgError::Ok);
  REQUIRE(bad.connect(1, 2, 0) == PcgError::Ok);
  REQUIRE(bad.validate() == PcgError::InvalidParam);
}
