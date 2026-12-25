// WF-M5-008 P2: disk persistence integration tests ([persistence]).
//
// Covers the P2 closing evidence: real disk save->load end to
// end (bit-exact state round-trip + consistent resumed
// simulation), world+physics common commit, post-snapshot
// dirty protection (S22), save/unload interleaves through the
// partition hooks, incremental hash proof (S7), all-or-nothing
// vs explicit partial recovery, teleport pending discard
// counting, version-overflow refusal, restore-on-activation,
// save mutual exclusion, cancel+retry reuse (S23), schema v1
// migration, and salt mismatch.

#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/core/filesystem.h"
#include "weftforge/core/job_system.h"
#include "weftforge/core/sha256.h"
#include "weftforge/physics/physics_save.h"
#include "weftforge/world/world_save.h"

namespace {

using namespace wf;
using namespace wf::physics;
using namespace wf::world;

constexpr std::uint64_t kSalt = 0xA11CE5ull;
constexpr std::uint64_t kSeed = 20261209ull;
constexpr std::uint64_t kGroundSalt = 0xFFFF0000ull;

PhysicsWorldConfig make_config() {
  PhysicsWorldConfig config;
  config.terrain_body_id_salt = terrain_body_id_salt_for_world(kSalt);
  return config;
}

std::unique_ptr<PhysicsWorld> make_physics() {
  auto created = PhysicsWorld::create(make_config());
  REQUIRE(created.ok());
  return std::move(created.value());
}

ShapeHandle make_box(PhysicsWorld& physics, float hx, float hy, float hz) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Box;
  desc.half_extents = Vec3{hx, hy, hz};
  auto handle = physics.request_shape(desc);
  REQUIRE(handle.ok());
  auto state = physics.wait_shape_ready(handle.value(), 10.0);
  REQUIRE(state.ok());
  REQUIRE(state.value() == ShapeState::Ready);
  return handle.value();
}

ShapeHandle make_plane(PhysicsWorld& physics) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Plane;
  desc.plane_normal = Vec3{0.0f, 1.0f, 0.0f};
  desc.plane_offset = 0.0f;
  auto handle = physics.request_shape(desc);
  REQUIRE(handle.ok());
  auto state = physics.wait_shape_ready(handle.value(), 10.0);
  REQUIRE(state.ok());
  REQUIRE(state.value() == ShapeState::Ready);
  return handle.value();
}

BodyDesc dynamic_box(BodyId id, ShapeHandle shape, double x, double y, double z,
                     float half = 0.5f) {
  BodyDesc desc;
  desc.id = id;
  desc.type = BodyType::Dynamic;
  desc.position = WorldPosition{x, y, z};
  desc.shape = shape;
  desc.collider_half_extents = Vec3{half, half, half};
  desc.persistent = true;
  return desc;
}

void step_n(PhysicsWorld& physics, int steps) {
  for (int i = 0; i < steps; ++i) {
    physics.step_once();
  }
}

// Activates a region and gives it a non-persistent static plane
// ground (top surface y=0). `ground_tag` distinguishes ground
// BodyIds across world instances sharing a save lineage (the
// loaded high-water mark forbids id reuse).
void activate_chunk(PhysicsWorld& physics, ChunkCoord coord,
                    std::uint64_t ground_tag = 0) {
  REQUIRE(physics.activate_region(coord).ok());
  const ShapeHandle plane = make_plane(physics);
  BodyDesc ground;
  ground.id = BodyId{kGroundSalt,
                     ground_tag * 100000ull +
                         static_cast<std::uint64_t>((coord.cx + 100) * 1000 +
                                                    (coord.cz + 100))};
  ground.type = BodyType::Static;
  ground.position = WorldPosition{coord.cx * 500.0 + 250.0, 0.0,
                                  coord.cz * 500.0 + 250.0};
  ground.shape = plane;
  ground.collider_half_extents = Vec3{250.0f, 1.0f, 250.0f};
  ground.persistent = false;
  REQUIRE(physics.register_body(ground).ok());
  REQUIRE(physics.mark_region_static_ready(coord).ok());
}

struct TestWorld {
  std::unique_ptr<WorldInstance> instance;
  std::unique_ptr<PhysicsWorld> physics;
  std::string save_dir;
};

TestWorld make_test_world() {
  TestWorld world;
  world.instance = WorldInstance::create("p2-test", kSeed, kSalt);
  world.physics = make_physics();
  auto dir = fs::make_temp_directory("wf_p2");
  REQUIRE(dir.ok());
  world.save_dir = dir.value();
  return world;
}

bool bodies_bit_equal(const PhysicsBodyRecord& a, const PhysicsBodyRecord& b) {
  return a.id == b.id && a.type == b.type && a.position.x == b.position.x &&
         a.position.y == b.position.y && a.position.z == b.position.z &&
         a.orientation.x == b.orientation.x && a.orientation.y == b.orientation.y &&
         a.orientation.z == b.orientation.z && a.orientation.w == b.orientation.w &&
         a.linear_velocity.x == b.linear_velocity.x &&
         a.linear_velocity.y == b.linear_velocity.y &&
         a.linear_velocity.z == b.linear_velocity.z &&
         a.angular_velocity.x == b.angular_velocity.x &&
         a.angular_velocity.y == b.angular_velocity.y &&
         a.angular_velocity.z == b.angular_velocity.z && a.sleeping == b.sleeping &&
         a.sleep_timer_seconds == b.sleep_timer_seconds;
}

void require_states_bit_equal(const PhysicsChunkState& a, const PhysicsChunkState& b) {
  REQUIRE(a.coord == b.coord);
  REQUIRE(a.bodies.size() == b.bodies.size());
  for (std::size_t i = 0; i < a.bodies.size(); ++i) {
    INFO("body " << a.bodies[i].id.to_string());
    REQUIRE(bodies_bit_equal(a.bodies[i], b.bodies[i]));
  }
}

PhysicsChunkState store_state(PhysicsWorld& physics, ChunkCoord coord) {
  auto state = physics.captured_state(coord);
  REQUIRE(state.has_value());
  return state.value();
}

// Partition fixture (mirrors the WF-M5-007 region tests).
struct FixedChunkSource final : IChunkContentSource {
  Result<ChunkContent> load(ChunkCoord coord) override {
    ChunkContent content;
    content.coord = coord;
    content.height_grid.assign(
        static_cast<std::size_t>(kHeightGridSize * kHeightGridSize), 0.0f);
    content.byte_size = 1024 + content.height_grid.size() * sizeof(float);
    return content;
  }
};

struct PartitionFixture {
  JobSystem jobs;
  FixedChunkSource source;
  std::unique_ptr<WorldPartition> partition;

  PartitionFixture() : jobs(2) {
    jobs.start();
    PartitionConfig config;
    config.max_loaded_chunks = 100000;
    config.max_bytes = 1ull << 30;
    partition = std::make_unique<WorldPartition>(jobs, source, config);
  }

  void set_center(std::uint64_t id, WorldPosition position, double radius_m = 100.0) {
    LoadCenter center;
    center.id = id;
    center.kind = LoadCenterKind::Player;
    center.position = position;
    center.radius_m = radius_m;
    center.priority = 50;
    partition->upsert_load_center(center);
  }

  void settle() {
    std::vector<ChunkCoord> previous;
    bool have_previous = false;
    for (int round = 0; round < 60; ++round) {
      partition->update();
      REQUIRE(jobs.wait_idle(30.0));
      partition->poll_completions();
      partition->update();
      REQUIRE(jobs.wait_idle(30.0));
      partition->poll_completions();
      std::vector<ChunkCoord> now = partition->loaded_chunks();
      if (have_previous && now == previous) {
        return;
      }
      previous = now;
      have_previous = true;
    }
    FAIL("partition did not settle");
  }
};

}  // namespace

TEST_CASE("p2 sha256 hasher matches one-shot digest", "[persistence]") {
  std::vector<std::uint8_t> data;
  for (int i = 0; i < 1000; ++i) {
    data.push_back(static_cast<std::uint8_t>(i * 31 + 7));
  }
  for (std::size_t length : {0u, 1u, 55u, 56u, 64u, 119u, 120u, 1000u}) {
    const Sha256Digest expected = sha256(data.data(), length);
    Sha256Hasher hasher;
    std::size_t offset = 0;
    std::size_t chunk = 1;
    while (offset < length) {
      const std::size_t take = std::min(chunk, length - offset);
      hasher.update(data.data() + offset, take);
      offset += take;
      chunk = chunk % 17 + 1;
    }
    REQUIRE(hasher.finish().hex() == expected.hex());
  }
}

TEST_CASE("p2 disk save load end to end with deterministic resume", "[persistence]") {
  TestWorld world = make_test_world();
  PhysicsWorld& physics = *world.physics;
  const ChunkCoord chunk_a{0, 0};
  const ChunkCoord chunk_b{1, 0};
  activate_chunk(physics, chunk_a);
  activate_chunk(physics, chunk_b);
  const ShapeHandle box = make_box(physics, 0.5f, 0.5f, 0.5f);
  const BodyId falling{kSalt, 1};
  const BodyId stacked{kSalt, 2};
  const BodyId far{kSalt, 3};
  REQUIRE(physics.register_body(dynamic_box(falling, box, 10.0, 3.0, 10.0)).ok());
  REQUIRE(physics.register_body(dynamic_box(stacked, box, 10.0, 0.5, 10.0)).ok());
  REQUIRE(physics.register_body(dynamic_box(far, box, 510.0, 0.5, 20.0)).ok());
  REQUIRE(world.instance->create_object(WorldPosition{5.0, 1.0, 5.0}).ok());
  step_n(physics, 30);  // falling lands on stacked

  auto saved_a = physics.capture_chunk_state(chunk_a);
  auto saved_b = physics.capture_chunk_state(chunk_b);
  REQUIRE(saved_a.ok());
  REQUIRE(saved_b.ok());

  auto saved = save_world_and_physics(*world.instance, physics, world.save_dir,
                                      {chunk_a, chunk_b});
  REQUIRE(saved.ok());
  REQUIRE(saved.value().physics.chunks_written == 2);
  REQUIRE(saved.value().physics.bodies_saved == 3);
  REQUIRE(saved.value().physics.pending_teleport_commits_at_save == 0);
  REQUIRE_FALSE(physics.chunk_physics_dirty(chunk_a));
  REQUIRE_FALSE(physics.chunk_physics_dirty(chunk_b));

  auto loaded = load_world_and_physics(world.save_dir, make_config());
  REQUIRE(loaded.ok());
  PhysicsWorld& restored = *loaded.value().physics;
  // States landed in the captured store, not live bodies, and
  // the disk round-trip is bit-exact.
  REQUIRE(restored.has_captured_state(chunk_a));
  REQUIRE(restored.has_captured_state(chunk_b));
  REQUIRE(restored.body_count() == 0);
  REQUIRE(restored.step_index() == physics.step_index());
  require_states_bit_equal(saved_a.value(), store_state(restored, chunk_a));
  require_states_bit_equal(saved_b.value(), store_state(restored, chunk_b));

  // Resume both worlds: the restored simulation tracks the
  // uninterrupted reference (warm-start caches restart cold, so
  // positions agree to solver tolerance, sleep states exactly).
  activate_chunk(restored, chunk_a, 1);
  activate_chunk(restored, chunk_b, 1);
  step_n(physics, 120);
  step_n(restored, 120);
  for (BodyId id : {falling, stacked, far}) {
    auto original = physics.body_state(id);
    auto copy = restored.body_state(id);
    REQUIRE(original.ok());
    REQUIRE(copy.ok());
    REQUIRE(std::abs(original.value().position.x - copy.value().position.x) <= 1e-3);
    REQUIRE(std::abs(original.value().position.y - copy.value().position.y) <= 1e-3);
    REQUIRE(std::abs(original.value().position.z - copy.value().position.z) <= 1e-3);
    REQUIRE(original.value().sleeping == copy.value().sleeping);
  }
}

TEST_CASE("p2 common commit keeps old save on failed write", "[persistence]") {
  TestWorld world = make_test_world();
  PhysicsWorld& physics = *world.physics;
  const ChunkCoord chunk{0, 0};
  activate_chunk(physics, chunk);
  const ShapeHandle box = make_box(physics, 0.5f, 0.5f, 0.5f);
  const BodyId body{kSalt, 1};
  REQUIRE(physics.register_body(dynamic_box(body, box, 10.0, 0.5, 10.0)).ok());
  auto object = world.instance->create_object(WorldPosition{5.0, 1.0, 5.0});
  REQUIRE(object.ok());
  REQUIRE(save_world_and_physics(*world.instance, physics, world.save_dir, {chunk})
              .ok());

  // Mutate both world and physics, then fail the save mid-write.
  REQUIRE(world.instance->set_state(object.value(), "k", "v2").ok());
  REQUIRE(physics.set_body_position(body, WorldPosition{50.0, 0.5, 10.0}).ok());
  PhysicsSaveOptions faulty;
  faulty.faults.fail_after_n_files = 0;
  auto failed = save_world_and_physics(*world.instance, physics, world.save_dir,
                                       {chunk}, faulty);
  REQUIRE_FALSE(failed.ok());
  REQUIRE(failed.error().code == ErrorCode::IoError);
  REQUIRE(physics.chunk_physics_dirty(chunk));  // versions not advanced

  auto loaded = load_world_and_physics(world.save_dir, make_config());
  REQUIRE(loaded.ok());
  // Old save intact: v1 object state and v1 body pose together.
  const WorldObject* restored_object =
      loaded.value().instance->find_object(object.value());
  REQUIRE(restored_object != nullptr);
  REQUIRE(restored_object->state.count("k") == 0);
  PhysicsChunkState state = store_state(*loaded.value().physics, chunk);
  REQUIRE(state.bodies.size() == 1);
  REQUIRE(state.bodies[0].position.x == 10.0);

  // Tampered manifest physics hash is rejected by name.
  auto header = read_world_save_header(world.save_dir);
  REQUIRE(header.ok());
  header.value().chunks[chunk].physics_sha256 = std::string(64, '0');
  REQUIRE(commit_world_save_header(world.save_dir, header.value()).ok());
  auto tampered = load_world_and_physics(world.save_dir, make_config());
  REQUIRE_FALSE(tampered.ok());
  REQUIRE(tampered.error().code == ErrorCode::ParseError);
}

TEST_CASE("p2 post snapshot mutation stays dirty (S22)", "[persistence]") {
  TestWorld world = make_test_world();
  PhysicsWorld& physics = *world.physics;
  const ChunkCoord chunk{0, 0};
  activate_chunk(physics, chunk);
  const ShapeHandle box = make_box(physics, 0.5f, 0.5f, 0.5f);
  const BodyId body{kSalt, 1};
  REQUIRE(physics.register_body(dynamic_box(body, box, 10.0, 5.0, 10.0)).ok());
  step_n(physics, 5);  // falling

  PhysicsSaveOptions options;
  options.after_capture_phase = [&physics]() {
    // Mutations after the snapshot: the body falls further
    // while the writer streams the immutable snapshot.
    physics.step_once();
    physics.step_once();
  };
  auto saved = save_world_and_physics(*world.instance, physics, world.save_dir,
                                      {chunk}, options);
  REQUIRE(saved.ok());
  REQUIRE(physics.chunk_physics_dirty(chunk));

  auto after_hook = physics.capture_chunk_state(chunk);
  REQUIRE(after_hook.ok());
  REQUIRE(save_world_and_physics(*world.instance, physics, world.save_dir, {chunk})
              .ok());
  REQUIRE_FALSE(physics.chunk_physics_dirty(chunk));
  auto loaded = load_world_and_physics(world.save_dir, make_config());
  REQUIRE(loaded.ok());
  require_states_bit_equal(after_hook.value(),
                           store_state(*loaded.value().physics, chunk));
}

TEST_CASE("p2 incremental save keeps clean chunk files (S7)", "[persistence]") {
  TestWorld world = make_test_world();
  PhysicsWorld& physics = *world.physics;
  const ChunkCoord chunk_a{0, 0};
  const ChunkCoord chunk_b{1, 0};
  activate_chunk(physics, chunk_a);
  activate_chunk(physics, chunk_b);
  const ShapeHandle box = make_box(physics, 0.5f, 0.5f, 0.5f);
  const BodyId body_a{kSalt, 1};
  const BodyId body_b{kSalt, 2};
  REQUIRE(physics.register_body(dynamic_box(body_a, box, 10.0, 0.5, 10.0)).ok());
  REQUIRE(physics.register_body(dynamic_box(body_b, box, 510.0, 0.5, 10.0)).ok());
  step_n(physics, 60);  // settle to sleep
  REQUIRE(save_world_and_physics(*world.instance, physics, world.save_dir,
                                 {chunk_a, chunk_b})
              .ok());
  auto header1 = read_world_save_header(world.save_dir);
  REQUIRE(header1.ok());
  const std::string a_file = header1.value().chunks.at(chunk_a).physics_file;
  const std::string a_sha = header1.value().chunks.at(chunk_a).physics_sha256;
  const std::string b_file = header1.value().chunks.at(chunk_b).physics_file;
  auto a_bytes = fs::read_binary_file(
      fs::join_path(fs::join_path(world.save_dir, "physics"), a_file));
  REQUIRE(a_bytes.ok());

  // Mutate only chunk B.
  REQUIRE(physics.set_body_position(body_b, WorldPosition{520.0, 0.5, 10.0}).ok());
  REQUIRE_FALSE(physics.chunk_physics_dirty(chunk_a));
  REQUIRE(physics.chunk_physics_dirty(chunk_b));
  auto saved = save_world_and_physics(*world.instance, physics, world.save_dir,
                                      {chunk_a, chunk_b});
  REQUIRE(saved.ok());
  REQUIRE(saved.value().physics.chunks_written == 1);
  REQUIRE(saved.value().physics.chunks_kept >= 1);
  auto header2 = read_world_save_header(world.save_dir);
  REQUIRE(header2.ok());
  REQUIRE(header2.value().chunks.at(chunk_a).physics_file == a_file);
  REQUIRE(header2.value().chunks.at(chunk_a).physics_sha256 == a_sha);
  REQUIRE(header2.value().chunks.at(chunk_b).physics_file != b_file);
  auto a_bytes2 = fs::read_binary_file(
      fs::join_path(fs::join_path(world.save_dir, "physics"), a_file));
  REQUIRE(a_bytes2.ok());
  REQUIRE(a_bytes2.value() == a_bytes.value());
}

TEST_CASE("p2 partial recovery is explicit opt in", "[persistence]") {
  TestWorld world = make_test_world();
  PhysicsWorld& physics = *world.physics;
  const ChunkCoord chunk_a{0, 0};
  const ChunkCoord chunk_b{1, 0};
  const ChunkCoord chunk_c{2, 0};
  const ShapeHandle box = make_box(physics, 0.5f, 0.5f, 0.5f);
  for (int i = 0; i < 3; ++i) {
    const ChunkCoord coord{i, 0};
    activate_chunk(physics, coord);
    REQUIRE(physics
                .register_body(dynamic_box(
                    BodyId{kSalt, static_cast<std::uint64_t>(i + 1)}, box,
                    i * 500.0 + 10.0, 0.5, 10.0))
                .ok());
  }
  step_n(physics, 30);
  REQUIRE(save_world_and_physics(*world.instance, physics, world.save_dir,
                                 {chunk_a, chunk_b, chunk_c})
              .ok());
  // Corrupt chunk B's physics file on disk.
  auto header = read_world_save_header(world.save_dir);
  REQUIRE(header.ok());
  const std::string b_path = fs::join_path(
      fs::join_path(world.save_dir, "physics"),
      header.value().chunks.at(chunk_b).physics_file);
  auto bytes = fs::read_binary_file(b_path);
  REQUIRE(bytes.ok());
  bytes.value()[100] ^= 0xFF;
  REQUIRE(fs::write_binary_file_atomic(b_path, bytes.value()).ok());

  // Default load: all-or-nothing failure, no silent degradation.
  auto strict = load_world_and_physics(world.save_dir, make_config());
  REQUIRE_FALSE(strict.ok());
  REQUIRE(strict.error().code == ErrorCode::ParseError);

  // Opt-in partial recovery: A and C restore, B drops with a report.
  PhysicsLoadOptions partial;
  partial.allow_partial_recovery = true;
  PhysicsLoadReport report;
  auto loaded = load_world_and_physics(world.save_dir, make_config(), partial,
                                       nullptr, &report);
  REQUIRE(loaded.ok());
  REQUIRE(report.chunks_loaded == 2);
  REQUIRE(report.dropped.size() == 1);
  REQUIRE(report.dropped[0].coord == chunk_b);
  REQUIRE(report.dropped[0].bodies_dropped == 1);
  PhysicsWorld& restored = *loaded.value().physics;
  REQUIRE(restored.has_captured_state(chunk_a));
  REQUIRE_FALSE(restored.has_captured_state(chunk_b));
  REQUIRE(restored.has_captured_state(chunk_c));
}

TEST_CASE("p2 teleport pending commits are discarded and counted", "[persistence]") {
  TestWorld world = make_test_world();
  PhysicsWorld& physics = *world.physics;
  const ChunkCoord chunk{0, 0};
  activate_chunk(physics, chunk);
  const ShapeHandle box = make_box(physics, 0.5f, 0.5f, 0.5f);
  const BodyId body{kSalt, 1};
  REQUIRE(physics.register_body(dynamic_box(body, box, 10.0, 0.5, 10.0)).ok());
  step_n(physics, 30);
  TeleportCommitRequest request;
  request.body = body;
  request.position = WorldPosition{100.0, 0.5, 10.0};
  request.orientation = Quat{};
  request.velocity_policy = TeleportVelocityPolicy::Preserve;
  REQUIRE(physics.queue_teleport_commit(request).ok());
  REQUIRE(physics.pending_teleport_commits() == 1);

  auto saved = save_world_and_physics(*world.instance, physics, world.save_dir,
                                      {chunk});
  REQUIRE(saved.ok());
  REQUIRE(saved.value().physics.pending_teleport_commits_at_save == 1);

  auto loaded = load_world_and_physics(world.save_dir, make_config());
  REQUIRE(loaded.ok());
  PhysicsWorld& restored = *loaded.value().physics;
  REQUIRE(restored.pending_teleport_commits() == 0);
  activate_chunk(restored, chunk, 1);
  step_n(restored, 5);
  auto state = restored.body_state(body);
  REQUIRE(state.ok());
  REQUIRE(state.value().position.x < 50.0);  // teleport never applied
}

TEST_CASE("p2 version overflow refuses save by name", "[persistence]") {
  TestWorld world = make_test_world();
  PhysicsWorld& physics = *world.physics;
  const ChunkCoord chunk{0, 0};
  activate_chunk(physics, chunk);
  const ShapeHandle box = make_box(physics, 0.5f, 0.5f, 0.5f);
  const BodyId body{kSalt, 1};
  REQUIRE(physics.register_body(dynamic_box(body, box, 10.0, 0.5, 10.0)).ok());
  REQUIRE(save_world_and_physics(*world.instance, physics, world.save_dir, {chunk})
              .ok());
  auto header_before =
      fs::read_text_file(fs::join_path(world.save_dir, "world.wfsave.json"));
  REQUIRE(header_before.ok());

  physics.set_chunk_save_versions_for_test(
      chunk, std::numeric_limits<std::uint64_t>::max(), 0);
  REQUIRE(physics.set_body_position(body, WorldPosition{20.0, 0.5, 10.0}).ok());
  auto refused = save_world_and_physics(*world.instance, physics, world.save_dir,
                                        {chunk});
  REQUIRE_FALSE(refused.ok());
  REQUIRE(refused.error().code == ErrorCode::Internal);
  auto header_after =
      fs::read_text_file(fs::join_path(world.save_dir, "world.wfsave.json"));
  REQUIRE(header_after.ok());
  REQUIRE(header_after.value() == header_before.value());
}

TEST_CASE("p2 restore on activation through partition demand", "[persistence]") {
  TestWorld world = make_test_world();
  PhysicsWorld& physics = *world.physics;
  const ChunkCoord chunk{0, 0};
  const ChunkCoord other{3, 0};
  activate_chunk(physics, chunk);
  activate_chunk(physics, other);
  const ShapeHandle box = make_box(physics, 0.5f, 0.5f, 0.5f);
  REQUIRE(physics.register_body(dynamic_box(BodyId{kSalt, 1}, box, 10.0, 0.5, 10.0))
              .ok());
  REQUIRE(physics
              .register_body(dynamic_box(BodyId{kSalt, 2}, box, 1510.0, 0.5, 10.0))
              .ok());
  step_n(physics, 30);
  auto saved_state = physics.capture_chunk_state(chunk);
  REQUIRE(saved_state.ok());
  REQUIRE(save_world_and_physics(*world.instance, physics, world.save_dir,
                                 {chunk, other})
              .ok());

  auto loaded = load_world_and_physics(world.save_dir, make_config());
  REQUIRE(loaded.ok());
  PhysicsWorld& restored = *loaded.value().physics;
  REQUIRE(restored.body_count() == 0);
  REQUIRE(restored.has_captured_state(chunk));

  // Partition demand + staging + sync restores through 007.
  PartitionFixture fixture;
  fixture.set_center(1, WorldPosition{10.0, 0.0, 10.0}, 100.0);
  fixture.settle();
  REQUIRE(stage_saved_physics_for_activation(restored, world.save_dir, kSalt,
                                             {chunk})
              .ok());
  auto sync = restored.sync_regions(*fixture.partition);
  REQUIRE(sync.ok());
  auto body = restored.body_state(BodyId{kSalt, 1});
  REQUIRE(body.ok());
  REQUIRE(body.value().position.x == saved_state.value().bodies[0].position.x);
  REQUIRE(body.value().position.y == saved_state.value().bodies[0].position.y);
  // The undemanded chunk stays in the store only (its body is
  // not live; derived terrain bodies account for the rest of
  // body_count).
  REQUIRE(restored.has_captured_state(other));
  REQUIRE_FALSE(restored.body_state(BodyId{kSalt, 2}).ok());
}

TEST_CASE("p2 save transactions are mutually exclusive", "[persistence]") {
  TestWorld world = make_test_world();
  PhysicsWorld& physics = *world.physics;
  const ChunkCoord chunk{0, 0};
  activate_chunk(physics, chunk);
  const ShapeHandle box = make_box(physics, 0.5f, 0.5f, 0.5f);
  REQUIRE(physics.register_body(dynamic_box(BodyId{kSalt, 1}, box, 10.0, 0.5, 10.0))
              .ok());
  step_n(physics, 10);

  Error nested_error;
  PhysicsSaveOptions options;
  options.after_capture_phase = [&]() {
    auto nested = save_chunk_and_physics(*world.instance, physics, world.save_dir,
                                         chunk);
    nested_error = nested.ok() ? ok_status().error() : nested.error();
  };
  auto saved = save_world_and_physics(*world.instance, physics, world.save_dir,
                                      {chunk}, options);
  REQUIRE(saved.ok());
  REQUIRE(nested_error.code == ErrorCode::Unavailable);
}

TEST_CASE("p2 cancel keeps old save and retry reuses files", "[persistence]") {
  TestWorld world = make_test_world();
  PhysicsWorld& physics = *world.physics;
  const ChunkCoord chunk_a{0, 0};
  const ChunkCoord chunk_b{1, 0};
  activate_chunk(physics, chunk_a);
  activate_chunk(physics, chunk_b);
  const ShapeHandle box = make_box(physics, 0.5f, 0.5f, 0.5f);
  const BodyId body_a{kSalt, 1};
  const BodyId body_b{kSalt, 2};
  REQUIRE(physics.register_body(dynamic_box(body_a, box, 10.0, 0.5, 10.0)).ok());
  REQUIRE(physics.register_body(dynamic_box(body_b, box, 510.0, 0.5, 10.0)).ok());
  step_n(physics, 30);
  auto pre_mutation_a = physics.capture_chunk_state(chunk_a);
  REQUIRE(pre_mutation_a.ok());
  REQUIRE(save_world_and_physics(*world.instance, physics, world.save_dir,
                                 {chunk_a, chunk_b})
              .ok());

  REQUIRE(physics.set_body_position(body_a, WorldPosition{30.0, 0.5, 10.0}).ok());
  REQUIRE(physics.set_body_position(body_b, WorldPosition{530.0, 0.5, 10.0}).ok());
  std::atomic<bool> cancel{false};
  PhysicsSaveOptions options;
  options.cancel = &cancel;
  options.after_chunk_written = [&cancel](ChunkCoord) { cancel.store(true); };
  auto cancelled = save_world_and_physics(*world.instance, physics, world.save_dir,
                                          {chunk_a, chunk_b}, options);
  REQUIRE_FALSE(cancelled.ok());
  REQUIRE(cancelled.error().code == ErrorCode::Unavailable);
  REQUIRE(physics.chunk_physics_dirty(chunk_a));
  REQUIRE(physics.chunk_physics_dirty(chunk_b));

  // Old save still loads with the pre-mutation poses.
  auto loaded_old = load_world_and_physics(world.save_dir, make_config());
  REQUIRE(loaded_old.ok());
  require_states_bit_equal(pre_mutation_a.value(),
                           store_state(*loaded_old.value().physics, chunk_a));

  // Retry succeeds and reuses the content-named file the
  // cancelled attempt already wrote.
  auto retried = save_world_and_physics(*world.instance, physics, world.save_dir,
                                        {chunk_a, chunk_b});
  REQUIRE(retried.ok());
  REQUIRE(retried.value().physics.chunks_kept >= 1);
  auto loaded_new = load_world_and_physics(world.save_dir, make_config());
  REQUIRE(loaded_new.ok());
  PhysicsChunkState new_a = store_state(*loaded_new.value().physics, chunk_a);
  REQUIRE(new_a.bodies[0].position.x == 30.0);
}

TEST_CASE("p2 save unload interleave through partition hooks", "[persistence]") {
  TestWorld world = make_test_world();
  PhysicsWorld& physics = *world.physics;
  const ChunkCoord chunk{0, 0};
  activate_chunk(physics, chunk);
  const ShapeHandle box = make_box(physics, 0.5f, 0.5f, 0.5f);
  const BodyId body{kSalt, 1};
  REQUIRE(physics.register_body(dynamic_box(body, box, 10.0, 0.5, 10.0)).ok());
  step_n(physics, 30);
  REQUIRE(save_world_and_physics(*world.instance, physics, world.save_dir, {chunk})
              .ok());
  REQUIRE(physics.set_body_position(body, WorldPosition{40.0, 0.5, 10.0}).ok());

  PartitionFixture fixture;
  auto is_loaded = [&fixture](ChunkCoord coord) {
    const std::vector<ChunkCoord> loaded = fixture.partition->loaded_chunks();
    return std::find(loaded.begin(), loaded.end(), coord) != loaded.end();
  };
  fixture.set_center(1, WorldPosition{10.0, 0.0, 10.0}, 100.0);
  fixture.settle();
  REQUIRE(is_loaded(chunk));

  // Failing save blocks the dirty unload; chunk stays Loaded.
  PhysicsSaveOptions faulty;
  faulty.faults.fail_next_file_write = true;
  bind_physics_persistence(*fixture.partition, *world.instance, physics,
                           world.save_dir, faulty);
  fixture.partition->remove_load_center(1);
  fixture.settle();
  REQUIRE(is_loaded(chunk));
  REQUIRE(fixture.partition->stats().dirty_unload_blocked >= 1);

  // Healthy save lets the unload proceed and persists physics.
  bind_physics_persistence(*fixture.partition, *world.instance, physics,
                           world.save_dir);
  fixture.settle();
  REQUIRE_FALSE(is_loaded(chunk));
  auto header = read_world_save_header(world.save_dir);
  REQUIRE(header.ok());
  REQUIRE(header.value().chunks.at(chunk).has_physics_file());
  auto loaded = load_world_and_physics(world.save_dir, make_config());
  REQUIRE(loaded.ok());
  PhysicsChunkState state = store_state(*loaded.value().physics, chunk);
  REQUIRE(state.bodies[0].position.x == 40.0);
}

TEST_CASE("p2 schema v1 save migrates to physics fresh", "[persistence]") {
  TestWorld world = make_test_world();
  PhysicsWorld& physics = *world.physics;
  const ChunkCoord chunk{0, 0};
  activate_chunk(physics, chunk);
  const ShapeHandle box = make_box(physics, 0.5f, 0.5f, 0.5f);
  REQUIRE(physics.register_body(dynamic_box(BodyId{kSalt, 1}, box, 10.0, 0.5, 10.0))
              .ok());
  auto object = world.instance->create_object(WorldPosition{5.0, 1.0, 5.0});
  REQUIRE(object.ok());
  step_n(physics, 10);
  REQUIRE(save_world_and_physics(*world.instance, physics, world.save_dir, {chunk})
              .ok());

  // Rewrite the header as schema v1 (physics fields removed).
  auto header = read_world_save_header(world.save_dir);
  REQUIRE(header.ok());
  header.value().physics_header_file.clear();
  header.value().physics_header_sha256.clear();
  header.value().chunks[chunk].physics_file.clear();
  header.value().chunks[chunk].physics_sha256.clear();
  // commit writes schema v2; emulate v1 by editing the JSON text.
  REQUIRE(commit_world_save_header(world.save_dir, header.value()).ok());
  const std::string header_path = fs::join_path(world.save_dir, "world.wfsave.json");
  auto text = fs::read_text_file(header_path);
  REQUIRE(text.ok());
  const std::string needle = "\"schema_version\": 2";
  const std::size_t at = text.value().find(needle);
  REQUIRE(at != std::string::npos);
  text.value().replace(at, needle.size(), "\"schema_version\": 1");
  REQUIRE(fs::write_text_file_atomic(header_path, text.value()).ok());

  PhysicsLoadReport report;
  auto loaded = load_world_and_physics(world.save_dir, make_config(), {}, nullptr,
                                       &report);
  REQUIRE(loaded.ok());
  REQUIRE(report.migrated);
  REQUIRE(report.chunks_loaded == 0);
  REQUIRE(loaded.value().instance->find_object(object.value()) != nullptr);
  REQUIRE(loaded.value().physics->body_count() == 0);

  // Next save upgrades the header to schema v2.
  REQUIRE(save_world_and_physics(*loaded.value().instance, *loaded.value().physics,
                                 world.save_dir, {chunk})
              .ok());
  auto upgraded = fs::read_text_file(header_path);
  REQUIRE(upgraded.ok());
  REQUIRE(upgraded.value().find("\"schema_version\": 2") != std::string::npos);
}

TEST_CASE("p2 salt mismatch is rejected by name", "[persistence]") {
  TestWorld world = make_test_world();
  PhysicsWorld& physics = *world.physics;
  const ChunkCoord chunk{0, 0};
  activate_chunk(physics, chunk);
  const ShapeHandle box = make_box(physics, 0.5f, 0.5f, 0.5f);
  REQUIRE(physics.register_body(dynamic_box(BodyId{kSalt, 1}, box, 10.0, 0.5, 10.0))
              .ok());
  step_n(physics, 10);
  REQUIRE(save_world_and_physics(*world.instance, physics, world.save_dir, {chunk})
              .ok());

  auto fresh = make_physics();
  Status status = load_physics(*fresh, world.save_dir, kSalt + 1);
  REQUIRE_FALSE(status.ok());
  REQUIRE(status.error().code == ErrorCode::InvalidArgument);
  REQUIRE(fresh->body_count() == 0);
  REQUIRE_FALSE(fresh->has_captured_state(chunk));
}

TEST_CASE("p2 restored stack stays put after disk round trip", "[persistence]") {
  TestWorld world = make_test_world();
  PhysicsWorld& physics = *world.physics;
  const ChunkCoord chunk{0, 0};
  activate_chunk(physics, chunk);
  const ShapeHandle box = make_box(physics, 0.5f, 0.5f, 0.5f);
  std::vector<BodyId> tower;
  for (int i = 0; i < 5; ++i) {
    const BodyId id{kSalt, static_cast<std::uint64_t>(i + 1)};
    tower.push_back(id);
    REQUIRE(physics
                .register_body(dynamic_box(id, box, 10.0, 0.5 + i * 1.0, 10.0))
                .ok());
  }
  step_n(physics, 600);
  for (BodyId id : tower) {
    auto state = physics.body_state(id);
    REQUIRE(state.ok());
    REQUIRE(state.value().sleeping);
  }
  auto saved_state = physics.capture_chunk_state(chunk);
  REQUIRE(saved_state.ok());
  REQUIRE(save_world_and_physics(*world.instance, physics, world.save_dir, {chunk})
              .ok());

  auto loaded = load_world_and_physics(world.save_dir, make_config());
  REQUIRE(loaded.ok());
  PhysicsWorld& restored = *loaded.value().physics;
  activate_chunk(restored, chunk, 1);  // restore-on-activation
  auto max_displacement = [&]() {
    double worst = 0.0;
    for (std::size_t i = 0; i < tower.size(); ++i) {
      auto state = restored.body_state(tower[i]);
      REQUIRE(state.ok());
      const PhysicsBodyRecord& before = saved_state.value().bodies[i];
      const double dx = state.value().position.x - before.position.x;
      const double dy = state.value().position.y - before.position.y;
      const double dz = state.value().position.z - before.position.z;
      worst = std::max(worst, std::sqrt(dx * dx + dy * dy + dz * dz));
    }
    return worst;
  };
  restored.step_once();
  REQUIRE(max_displacement() <= 0.002);
  step_n(restored, 600);
  REQUIRE(max_displacement() <= 0.01);
  for (BodyId id : tower) {
    auto state = restored.body_state(id);
    REQUIRE(state.ok());
    REQUIRE(state.value().sleeping);  // no causeless wake
  }
}
