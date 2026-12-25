// World coordinate and instance tests (WF-M4-001): chunk conversion
// boundaries (incl. negatives), rect distance, candidate units,
// floating-origin precision and rebase invariance, object registry,
// spatial queries, ray grid traversal, multi-instance isolation.

#include <cmath>
#include <limits>

#include "catch_amalgamated.hpp"
#include "weftforge/world/world_coord.h"
#include "weftforge/world/world_instance.h"

using namespace wf::world;

TEST_CASE("chunk conversion handles boundaries and negatives", "[unit][world]") {
  REQUIRE(chunk_of(WorldPosition{0.0, 0.0, 0.0}) == ChunkCoord{0, 0});
  REQUIRE(chunk_of(WorldPosition{499.999, 0.0, 499.999}) == ChunkCoord{0, 0});
  REQUIRE(chunk_of(WorldPosition{500.0, 0.0, 500.0}) == ChunkCoord{1, 1});
  REQUIRE(chunk_of(WorldPosition{-1.0, 0.0, -1.0}) == ChunkCoord{-1, -1});
  REQUIRE(chunk_of(WorldPosition{-500.0, 0.0, -500.0}) == ChunkCoord{-1, -1});
  REQUIRE(chunk_of(WorldPosition{-500.001, 0.0, 0.0}) == ChunkCoord{-2, 0});
  REQUIRE(chunk_of(WorldPosition{123456.0, 0.0, -98765.0}) == ChunkCoord{246, -198});

  const WorldPosition local = local_in_chunk(WorldPosition{-1.0, 7.0, 501.0});
  REQUIRE(local.x == Catch::Approx(499.0));
  REQUIRE(local.y == Catch::Approx(7.0));
  REQUIRE(local.z == Catch::Approx(1.0));

  REQUIRE(chunk_origin(ChunkCoord{-2, 3}) == WorldPosition{-1000.0, 0.0, 1500.0});
  REQUIRE(chunk_center(ChunkCoord{0, 0}) == WorldPosition{250.0, 0.0, 250.0});
}

TEST_CASE("chunk rect distance and candidate units match the spec table", "[unit][world]") {
  // N = ceil(R / 500): verdict #4 table.
  REQUIRE(candidate_units(100.0) == 1);
  REQUIRE(candidate_units(500.0) == 1);
  REQUIRE(candidate_units(501.0) == 2);
  REQUIRE(candidate_units(1000.0) == 2);
  REQUIRE(candidate_units(1001.0) == 3);
  REQUIRE(candidate_units(5000.0) == 10);
  REQUIRE(candidate_units(16000.0) == 32);
  REQUIRE(candidate_units(0.0) == 0);
  REQUIRE(candidate_units(-5.0) == 0);

  const WorldPosition center{250.0, 0.0, 250.0};
  REQUIRE(chunk_rect_distance(ChunkCoord{0, 0}, center) == Catch::Approx(0.0));
  REQUIRE(chunk_rect_distance(ChunkCoord{1, 0}, center) == Catch::Approx(250.0));
  // Diagonal corner chunk: straight-line distance, not ring distance.
  REQUIRE(chunk_rect_distance(ChunkCoord{1, 1}, center) ==
          Catch::Approx(std::sqrt(250.0 * 250.0 + 250.0 * 250.0)));
  REQUIRE(chunk_rect_distance(ChunkCoord{-1, -1}, center) ==
          Catch::Approx(std::sqrt(250.0 * 250.0 + 250.0 * 250.0)));
  // Inside the rect (any y) is distance 0.
  REQUIRE(chunk_rect_distance(ChunkCoord{2, -3}, WorldPosition{1100.0, 50.0, -1400.0}) ==
          Catch::Approx(0.0));
}

TEST_CASE("floating origin keeps render precision bounded at 100 km", "[unit][world]") {
  FloatingOrigin origin;
  const WorldPosition focus{100000.0, 0.0, -100000.0};
  REQUIRE(origin.set_focus(focus));
  REQUIRE(origin.rebase_count() == 1);
  REQUIRE(origin.origin() == chunk_origin(chunk_of(focus)));

  // An object 10.5 m east / 3.25 m north of the focus must round-trip
  // through float render space with sub-millimeter error.
  const WorldPosition object{focus.x + 10.5, 2.0, focus.z - 3.25};
  const wf::Vec3 render = origin.to_render(object);
  const WorldPosition back = origin.to_world(render);
  REQUIRE(std::abs(back.x - object.x) < 1e-3);
  REQUIRE(std::abs(back.z - object.z) < 1e-3);
  REQUIRE(std::abs(render.x) < 1500.0f);

  // Small focus moves do not rebase; crossing the threshold does.
  REQUIRE(!origin.set_focus(WorldPosition{focus.x + 100.0, 0.0, focus.z}));
  REQUIRE(origin.set_focus(WorldPosition{focus.x + 5000.0, 0.0, focus.z}));
  REQUIRE(origin.rebase_count() == 2);
}

TEST_CASE("floating origin rebase never moves world positions", "[unit][world]") {
  auto instance = WorldInstance::create("rebase", 42);
  auto id = instance->create_object(WorldPosition{100000.0, 0.0, 50000.0});
  REQUIRE(id.ok());
  const WorldPosition before = instance->find_object(id.value())->position;

  int callbacks = 0;
  instance->floating_origin().set_rebase_callback(
      [&](const WorldPosition&, const WorldPosition&) { ++callbacks; });
  REQUIRE(instance->floating_origin().set_focus(before));
  REQUIRE(callbacks == 1);
  REQUIRE(instance->find_object(id.value())->position == before);
  // Render projection is origin-relative and small.
  const wf::Vec3 render = instance->floating_origin().to_render(before);
  REQUIRE(std::abs(render.x) < 500.0f);
  REQUIRE(std::abs(render.z) < 500.0f);
}

TEST_CASE("world object registry: stable ids, index, dirty tracking", "[unit][world]") {
  auto instance = WorldInstance::create("registry", 7);
  auto a = instance->create_object(WorldPosition{10.0, 0.0, 10.0});
  auto b = instance->create_object(WorldPosition{600.0, 0.0, 10.0});
  REQUIRE(a.ok());
  REQUIRE(b.ok());
  REQUIRE(a.value() != b.value());
  REQUIRE(a.value().to_string().size() == 32);
  WorldObjectId parsed;
  REQUIRE(WorldObjectId::from_string(a.value().to_string(), parsed));
  REQUIRE(parsed == a.value());

  REQUIRE(instance->query_chunk(ChunkCoord{0, 0}).size() == 1);
  REQUIRE(instance->query_chunk(ChunkCoord{1, 0}).size() == 1);
  REQUIRE(instance->chunk_dirty(ChunkCoord{0, 0}));
  REQUIRE(instance->chunk_dirty(ChunkCoord{1, 0}));

  // Moving across a chunk boundary updates the index and dirties both.
  instance->clear_all_dirty();
  REQUIRE(instance->set_position(a.value(), WorldPosition{700.0, 0.0, 10.0}).ok());
  REQUIRE(instance->query_chunk(ChunkCoord{0, 0}).empty());
  REQUIRE(instance->query_chunk(ChunkCoord{1, 0}).size() == 2);
  REQUIRE(instance->chunk_dirty(ChunkCoord{0, 0}));
  REQUIRE(instance->chunk_dirty(ChunkCoord{1, 0}));

  // State round-trip and named errors.
  REQUIRE(instance->set_state(a.value(), "switch", "on").ok());
  auto state = instance->get_state(a.value(), "switch");
  REQUIRE(state.ok());
  REQUIRE(state.value() == "on");
  REQUIRE(!instance->get_state(a.value(), "missing").ok());
  REQUIRE(!instance->set_position(WorldObjectId{9, 9}, WorldPosition{}).ok());
  REQUIRE(!instance->create_object(
               WorldPosition{std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0})
               .ok());

  // IDs are never reused after deletion.
  REQUIRE(instance->destroy_object(b.value()).ok());
  auto c = instance->create_object(WorldPosition{0.0, 0.0, 0.0});
  REQUIRE(c.ok());
  REQUIRE(c.value().low > b.value().low);
}

TEST_CASE("spatial queries: radius order and ray grid traversal", "[unit][world]") {
  auto instance = WorldInstance::create("queries", 3);
  auto near_id = instance->create_object(WorldPosition{260.0, 0.0, 250.0});
  auto mid_id = instance->create_object(WorldPosition{400.0, 0.0, 250.0});
  auto far_id = instance->create_object(WorldPosition{900.0, 0.0, 250.0});
  REQUIRE(near_id.ok());
  REQUIRE(mid_id.ok());
  REQUIRE(far_id.ok());

  const auto hits = instance->query_radius(WorldPosition{250.0, 0.0, 250.0}, 300.0);
  REQUIRE(hits.size() == 2);
  REQUIRE(hits[0] == near_id.value());
  REQUIRE(hits[1] == mid_id.value());

  // East ray from chunk (0,0) center crosses into (1,0) then (2,0).
  const auto east = instance->ray_chunks(WorldPosition{250.0, 0.0, 250.0}, 1.0, 0.0, 1200.0);
  REQUIRE(east.size() == 3);
  REQUIRE(east[0] == ChunkCoord{0, 0});
  REQUIRE(east[1] == ChunkCoord{1, 0});
  REQUIRE(east[2] == ChunkCoord{2, 0});

  // Diagonal ray visits diagonal chunks in order.
  const auto diag = instance->ray_chunks(WorldPosition{250.0, 0.0, 250.0}, 1.0, 1.0, 800.0);
  REQUIRE(diag.size() >= 2);
  REQUIRE(diag[0] == ChunkCoord{0, 0});
  REQUIRE(diag.back().cx >= 1);
  REQUIRE(diag.back().cz >= 1);

  // Vertical ray stays in its chunk.
  const auto vertical = instance->ray_chunks(WorldPosition{250.0, 0.0, 250.0}, 0.0, 0.0, 5000.0);
  REQUIRE(vertical.size() == 1);
}

TEST_CASE("world instances are isolated and unload is terminal", "[unit][world]") {
  auto first = WorldInstance::create("iso", 11, 0);
  auto second = WorldInstance::create("iso", 11, 1);
  auto a = first->create_object(WorldPosition{0.0, 0.0, 0.0});
  REQUIRE(a.ok());
  REQUIRE(second->object_count() == 0);
  REQUIRE(second->find_object(a.value()) == nullptr);
  REQUIRE(first->salt() != second->salt());

  first->unload();
  REQUIRE(!first->loaded());
  REQUIRE(first->object_count() == 0);
  auto after = first->create_object(WorldPosition{0.0, 0.0, 0.0});
  REQUIRE(!after.ok());
  REQUIRE(after.error().code == wf::ErrorCode::ShutDown);
  // The other instance is unaffected.
  REQUIRE(second->create_object(WorldPosition{0.0, 0.0, 0.0}).ok());
}
