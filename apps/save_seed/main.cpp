// WEFTFORGE test tool: save seed generator (TD-M5-008-01-D).
// Creates the canonical power-loss scenario save (boxes at
// y=3.0, the "old" state) in the target directory, mirroring
// tests/test_power_loss_equivalent.cpp make_scenario() so
// wf_save_crash_child load_only classifies it as "old".
// Usage: wf_save_seed <save_dir>

#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/physics/physics_save.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/world/world_instance.h"

using namespace wf;
using namespace wf::physics;
using namespace wf::world;

namespace {

constexpr std::uint64_t kSalt = 0xA11CE5ull;
constexpr std::uint64_t kSeed = 20261209ull;
constexpr std::uint64_t kGroundSalt = 0xFFFF0000ull;

bool activate_chunk(PhysicsWorld& physics, ChunkCoord coord) {
  if (!physics.activate_region(coord).ok()) return false;
  ShapeDesc plane_desc;
  plane_desc.kind = ShapeKind::Plane;
  plane_desc.plane_normal = Vec3{0.0f, 1.0f, 0.0f};
  plane_desc.plane_offset = 0.0f;
  auto plane = physics.request_shape(plane_desc);
  if (!plane.ok() || !physics.wait_shape_ready(plane.value(), 10.0).ok()) return false;
  BodyDesc ground;
  ground.id = BodyId{kGroundSalt,
                     static_cast<std::uint64_t>((coord.cx + 100) * 1000 + (coord.cz + 100))};
  ground.type = BodyType::Static;
  ground.position = WorldPosition{coord.cx * 500.0 + 250.0, 0.0, coord.cz * 500.0 + 250.0};
  ground.shape = plane.value();
  ground.collider_half_extents = Vec3{250.0f, 1.0f, 250.0f};
  ground.persistent = false;
  if (!physics.register_body(ground).ok()) return false;
  return physics.mark_region_static_ready(coord).ok();
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 2) {
    std::fprintf(stderr, "usage: wf_save_seed <save_dir>\n");
    return 2;
  }
  auto instance = WorldInstance::create("power-loss-test", kSeed, kSalt);
  PhysicsWorldConfig config;
  config.terrain_body_id_salt = terrain_body_id_salt_for_world(kSalt);
  auto physics_result = PhysicsWorld::create(config);
  if (!physics_result.ok()) {
    std::fprintf(stderr, "physics create failed\n");
    return 1;
  }
  PhysicsWorld& physics = *physics_result.value();
  if (!activate_chunk(physics, ChunkCoord{0, 0}) ||
      !activate_chunk(physics, ChunkCoord{1, 0})) {
    std::fprintf(stderr, "chunk activation failed\n");
    return 1;
  }
  ShapeDesc box_desc;
  box_desc.kind = ShapeKind::Box;
  box_desc.half_extents = Vec3{0.5f, 0.5f, 0.5f};
  auto box = physics.request_shape(box_desc);
  if (!box.ok() || !physics.wait_shape_ready(box.value(), 10.0).ok()) {
    std::fprintf(stderr, "box shape failed\n");
    return 1;
  }
  BodyDesc a;
  a.id = BodyId{43, 1};
  a.type = BodyType::Dynamic;
  a.position = WorldPosition{250.0, 3.0, 250.0};
  a.shape = box.value();
  a.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  a.persistent = true;
  BodyDesc b = a;
  b.id = BodyId{43, 2};
  b.position = WorldPosition{750.0, 3.0, 250.0};
  if (!physics.register_body(a).ok() || !physics.register_body(b).ok()) {
    std::fprintf(stderr, "body registration failed\n");
    return 1;
  }
  const std::vector<ChunkCoord> chunks = {ChunkCoord{0, 0}, ChunkCoord{1, 0}};
  auto saved = save_world_and_physics(*instance, physics, argv[1], chunks);
  if (!saved.ok()) {
    std::fprintf(stderr, "seed save failed: %s\n", saved.error().message.c_str());
    return 1;
  }
  std::printf("seed save written to %s\n", argv[1]);
  return 0;
}
