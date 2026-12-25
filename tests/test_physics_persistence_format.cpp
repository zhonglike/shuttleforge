// WEFTFORGE physics persistence format tests (WF-M5-008 P1):
// WFPH canonical byte layout, PhysicsChunkState bit-exact
// round-trips (incl. NaN/subnormal bit patterns at the codec
// layer), shape-descriptor encode/decode/recook (S24), budget
// enforcement (S25), corruption/truncation/overflow rejection,
// v1/v2 record migration, golden-file locks, and wfphys_dump
// inspection. Save/load integration is P2 and is not tested here.

#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <limits>
#include <vector>

#include "weftforge/core/serialization.h"
#include "weftforge/core/sha256.h"
#include "weftforge/physics/physics_save_format.h"

using namespace wf::physics;
using wf::ErrorCode;
using wf::Quat;
using wf::Vec3;
namespace w = wf::world;

namespace {

// Golden-regeneration gate (env presence check). MSVC deprecates
// std::getenv (C4996), so Windows uses _dupenv_s; semantics are
// identical: true iff WF_GEN_GOLDEN is set (any value).
bool gen_golden_requested() {
#if defined(_WIN32)
  char* value = nullptr;
  std::size_t length = 0;
  if (_dupenv_s(&value, &length, "WF_GEN_GOLDEN") != 0 || value == nullptr) {
    return false;
  }
  std::free(value);
  return true;
#else
  return std::getenv("WF_GEN_GOLDEN") != nullptr;
#endif
}

std::uint32_t f32bits(float v) {
  std::uint32_t b = 0;
  std::memcpy(&b, &v, sizeof(b));
  return b;
}
std::uint64_t f64bits(double v) {
  std::uint64_t b = 0;
  std::memcpy(&b, &v, sizeof(b));
  return b;
}
float f32from(std::uint32_t b) {
  float v = 0.0f;
  std::memcpy(&v, &b, sizeof(v));
  return v;
}
double f64from(std::uint64_t b) {
  double v = 0.0;
  std::memcpy(&v, &b, sizeof(v));
  return v;
}

BodyId bid(std::uint64_t counter) { return BodyId{77, counter}; }

ShapeDesc sphere_desc(float radius = 0.5f) {
  ShapeDesc d;
  d.kind = ShapeKind::Sphere;
  d.radius = radius;
  return d;
}
ShapeDesc box_desc() {
  ShapeDesc d;
  d.kind = ShapeKind::Box;
  d.half_extents = Vec3{0.4f, 0.5f, 0.6f};
  return d;
}
ShapeDesc hull_desc_unsorted() {
  ShapeDesc d;
  d.kind = ShapeKind::ConvexHull;
  // Deliberately unsorted with an exact duplicate (S24 input).
  d.points = {Vec3{1, 1, 1}, Vec3{-1, -1, -1}, Vec3{1, -1, 1}, Vec3{-1, 1, -1},
              Vec3{1, 1, -1}, Vec3{-1, -1, 1}, Vec3{1, 1, 1}, Vec3{-1, 1, 1},
              Vec3{1, -1, -1}, Vec3{0, 0, 2}};
  return d;
}
ShapeDesc mesh_desc() {
  ShapeDesc d;
  d.kind = ShapeKind::TriangleMesh;
  d.vertices = {Vec3{-1, 0, -1}, Vec3{1, 0, -1}, Vec3{1, 0, 1}, Vec3{-1, 0, 1},
                Vec3{0, 1, 0}};
  d.triangles = {{0, 1, 4}, {1, 2, 4}, {2, 3, 4}, {3, 0, 4}, {0, 2, 1}, {0, 3, 2}};
  return d;
}
ShapeDesc heightfield_desc() {
  ShapeDesc d;
  d.kind = ShapeKind::HeightField;
  d.grid_nx = 4;
  d.grid_nz = 3;
  d.cell_size = 2.0f;
  d.heights = {0, 1, 2, 1, 1, 3, 2, 0, 0, 1, 1, 2};
  return d;
}
ShapeDesc compound_desc() {
  ShapeDesc d;
  d.kind = ShapeKind::Compound;
  CompoundChildDesc a;
  a.shape = std::make_shared<ShapeDesc>(box_desc());
  a.position = Vec3{0.5f, 0, 0};
  CompoundChildDesc b;
  b.shape = std::make_shared<ShapeDesc>(sphere_desc(0.25f));
  b.position = Vec3{-0.5f, 0.25f, 0};
  b.orientation = Quat::from_axis_angle(Vec3{0, 1, 0}, 0.5f);
  d.children = {a, b};
  return d;
}
ShapeDesc capsule_desc() {
  ShapeDesc d;
  d.kind = ShapeKind::Capsule;
  d.radius = 0.35f;
  d.half_height = 0.55f;
  return d;
}
ShapeDesc plane_desc() {
  ShapeDesc d;
  d.kind = ShapeKind::Plane;
  d.plane_normal = Vec3{0, 1, 0};
  d.plane_offset = 0.0f;
  return d;
}

ShapeHandle handle_for(const ShapeDesc& desc) {
  ShapeHandle h;
  h.content_hash = shape_content_hash(desc);
  h.version = kCollisionCookVersion;
  return h;
}

PhysicsBodyRecord make_body(std::uint64_t counter, const ShapeDesc& shape,
                            double x, double y, double z) {
  PhysicsBodyRecord rec;
  rec.id = bid(counter);
  rec.type = BodyType::Dynamic;
  rec.position = w::WorldPosition{x, y, z};
  rec.orientation = Quat::from_axis_angle(Vec3{0, 0, 1}, 0.25f);
  rec.shape = handle_for(shape);
  rec.material = PhysicsMaterial{0.6f, 0.4f, 0.1f, 800.0f};
  rec.filter = CollisionFilter{3u, 0xFFFFFFF0u};
  rec.linear_velocity = Vec3{1.5f, -2.5f, 0.25f};
  rec.angular_velocity = Vec3{0.1f, 0.2f, -0.3f};
  rec.sleeping = false;
  rec.sleep_timer_seconds = 0.125;
  rec.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  return rec;
}

PhysicsChunkState make_chunk_state() {
  PhysicsChunkState state;
  state.version = kPhysicsStateVersion;
  state.coord = w::ChunkCoord{2, -3};
  // Chunk (2,-3) covers x in [1000,1500), z in [-1500,-1000).
  state.bodies.push_back(make_body(1, sphere_desc(), 1010.5, 12.25, -1200.75));
  PhysicsBodyRecord sleeping = make_body(2, box_desc(), 1020.0, 3.5, -1100.0);
  sleeping.sleeping = true;
  sleeping.sleep_timer_seconds = 2.5;
  sleeping.linear_velocity = Vec3{};
  sleeping.angular_velocity = Vec3{};
  state.bodies.push_back(sleeping);
  PhysicsBodyRecord character = make_body(3, capsule_desc(), 1030.0, 1.0, -1050.0);
  character.type = BodyType::Kinematic;
  character.character = true;
  character.character_interaction =
      CharacterInteractionPolicy{CharacterInteractionMode::Push, 42.5f, true};
  PhysicsCharacterRecord cr;
  cr.body = character.id;
  cr.max_speed_mps = 7.5;
  cr.own_velocity = {3.0, 0.5, -1.25};
  cr.actual_velocity = {3.25, 0.5, -1.0};
  cr.carry_velocity = {0.25, 0.0, 0.25};
  cr.grounded = true;
  cr.ground_body = bid(2);
  cr.ground_normal = Vec3{0, 1, 0};
  cr.steps_moved = 12345;
  cr.teleports_total = 2;
  cr.last_teleport_policy = 1;
  cr.last_teleport_applied_velocity = {1.0, 2.0, 3.0};
  cr.last_teleport_position = w::WorldPosition{1029.0, 1.0, -1051.0};
  character.character_state = cr;
  state.bodies.push_back(character);
  PhysicsBodyRecord no_shape = make_body(4, sphere_desc(), 1040.0, 0.0, -1010.0);
  no_shape.shape = kInvalidShapeHandle;
  state.bodies.push_back(no_shape);
  return state;
}

void require_body_bit_equal(const PhysicsBodyRecord& a, const PhysicsBodyRecord& b) {
  REQUIRE(a.id == b.id);
  REQUIRE(a.type == b.type);
  REQUIRE(f64bits(a.position.x) == f64bits(b.position.x));
  REQUIRE(f64bits(a.position.y) == f64bits(b.position.y));
  REQUIRE(f64bits(a.position.z) == f64bits(b.position.z));
  REQUIRE(f32bits(a.orientation.x) == f32bits(b.orientation.x));
  REQUIRE(f32bits(a.orientation.y) == f32bits(b.orientation.y));
  REQUIRE(f32bits(a.orientation.z) == f32bits(b.orientation.z));
  REQUIRE(f32bits(a.orientation.w) == f32bits(b.orientation.w));
  REQUIRE(a.shape == b.shape);
  REQUIRE(f32bits(a.material.static_friction) == f32bits(b.material.static_friction));
  REQUIRE(f32bits(a.material.dynamic_friction) == f32bits(b.material.dynamic_friction));
  REQUIRE(f32bits(a.material.restitution) == f32bits(b.material.restitution));
  REQUIRE(f32bits(a.material.density) == f32bits(b.material.density));
  REQUIRE(a.filter.layer == b.filter.layer);
  REQUIRE(a.filter.mask == b.filter.mask);
  REQUIRE(f32bits(a.linear_velocity.x) == f32bits(b.linear_velocity.x));
  REQUIRE(f32bits(a.linear_velocity.y) == f32bits(b.linear_velocity.y));
  REQUIRE(f32bits(a.linear_velocity.z) == f32bits(b.linear_velocity.z));
  REQUIRE(f32bits(a.angular_velocity.x) == f32bits(b.angular_velocity.x));
  REQUIRE(a.sleeping == b.sleeping);
  REQUIRE(f64bits(a.sleep_timer_seconds) == f64bits(b.sleep_timer_seconds));
  REQUIRE(f32bits(a.collider_half_extents.x) == f32bits(b.collider_half_extents.x));
  REQUIRE(a.character == b.character);
  REQUIRE(a.character_interaction.has_value() == b.character_interaction.has_value());
  if (a.character_interaction.has_value()) {
    REQUIRE(a.character_interaction->mode == b.character_interaction->mode);
    REQUIRE(f32bits(a.character_interaction->max_push_impulse_ns) ==
            f32bits(b.character_interaction->max_push_impulse_ns));
    REQUIRE(a.character_interaction->emit_contact_event ==
            b.character_interaction->emit_contact_event);
  }
  REQUIRE(a.character_state.has_value() == b.character_state.has_value());
  if (a.character_state.has_value()) {
    const PhysicsCharacterRecord& x = a.character_state.value();
    const PhysicsCharacterRecord& y = b.character_state.value();
    REQUIRE(x.body == y.body);
    REQUIRE(f64bits(x.max_speed_mps) == f64bits(y.max_speed_mps));
    REQUIRE(f64bits(x.own_velocity[0]) == f64bits(y.own_velocity[0]));
    REQUIRE(f64bits(x.actual_velocity[2]) == f64bits(y.actual_velocity[2]));
    REQUIRE(f64bits(x.carry_velocity[1]) == f64bits(y.carry_velocity[1]));
    REQUIRE(x.grounded == y.grounded);
    REQUIRE(x.ground_body == y.ground_body);
    REQUIRE(x.steps_moved == y.steps_moved);
    REQUIRE(x.teleports_total == y.teleports_total);
    REQUIRE(x.last_teleport_policy == y.last_teleport_policy);
    REQUIRE(f64bits(x.last_teleport_applied_velocity[1]) ==
            f64bits(y.last_teleport_applied_velocity[1]));
    REQUIRE(f64bits(x.last_teleport_position.z) ==
            f64bits(y.last_teleport_position.z));
  }
}

std::vector<std::uint8_t> read_file(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  REQUIRE(in.good());
  return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(in),
                                   std::istreambuf_iterator<char>());
}

std::string sha_hex(const std::vector<std::uint8_t>& bytes) {
  return wf::sha256(bytes.data(), bytes.size()).hex();
}

// Independent reference writer for a state-v1 chunk file (does
// not share the production serializer): builds the documented
// byte layout by hand so the parser is checked against an
// independent construction.
struct RefWriter {
  std::vector<std::uint8_t> out;
  void u32(std::uint32_t v) {
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
  }
  void u64(std::uint64_t v) {
    for (int i = 0; i < 8; ++i) out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
  }
  void f32(float v) {
    std::uint32_t b = f32bits(v);
    u32(b);
  }
  void f64(double v) { u64(f64bits(v)); }
};

std::vector<std::uint8_t> make_v1_file() {
  RefWriter bodies;
  bodies.u32(1);
  bodies.u64(77);
  bodies.u64(9);  // BodyId {77,9}
  bodies.u32(1);  // Dynamic
  bodies.f64(1200.0);
  bodies.f64(5.0);
  bodies.f64(-1200.0);
  bodies.f32(0.0f);
  bodies.f32(0.0f);
  bodies.f32(0.0f);
  bodies.f32(1.0f);
  const auto hash = shape_content_hash(sphere_desc());
  bodies.out.insert(bodies.out.end(), hash.begin(), hash.end());
  bodies.f32(0.5f);
  bodies.f32(0.5f);
  bodies.f32(0.0f);
  bodies.f32(1000.0f);
  bodies.u32(1);
  bodies.u32(0xFFFFFFFFu);
  REQUIRE(bodies.out.size() == 4 + kWfphBodyRecordV1Bytes);

  RefWriter w;
  w.out = {'W', 'F', 'P', 'H'};
  w.u32(1);   // format_version
  w.u32(64);  // header_length
  w.u32(1);   // state_version v1
  w.u32(1);   // kind chunk
  w.u32(2);   // cx
  w.u32(static_cast<std::uint32_t>(-3));  // cz
  w.u32(1);                               // body_count
  w.u64(4242);                            // salt_check
  w.u64(7);                               // step_index
  w.u32(1);                               // section_count
  w.u32(0);
  w.u64(0);
  const std::uint64_t payload_offset = 64 + 32;
  w.u32(1);  // Bodies
  w.u32(1);  // required
  w.u64(payload_offset);
  w.u64(bodies.out.size());
  w.u32(wf::crc32(bodies.out.data(), bodies.out.size()));
  w.u32(0);
  w.out.insert(w.out.end(), bodies.out.begin(), bodies.out.end());
  const auto digest = wf::sha256(w.out.data(), w.out.size());
  w.out.insert(w.out.end(), digest.bytes, digest.bytes + 32);
  return w.out;
}

}  // namespace

TEST_CASE("persistence: chunk state round-trips bit-exactly", "[persistence]") {
  const PhysicsChunkState state = make_chunk_state();
  auto bytes = serialize_chunk_state(state, 4242, 99);
  REQUIRE(bytes.ok());
  auto parsed = parse_chunk_state(bytes.value());
  REQUIRE(parsed.ok());
  REQUIRE(parsed.value().header.state_version == kPhysicsStateVersion);
  REQUIRE(parsed.value().header.salt_check == 4242);
  REQUIRE(parsed.value().header.step_index == 99);
  REQUIRE(parsed.value().state.coord == state.coord);
  REQUIRE(parsed.value().state.bodies.size() == state.bodies.size());
  for (std::size_t i = 0; i < state.bodies.size(); ++i)
    require_body_bit_equal(state.bodies[i], parsed.value().state.bodies[i]);
  REQUIRE(validate_physics_chunk_state(parsed.value().state).ok());
  // Deterministic re-encode: identical input, identical bytes.
  auto again = serialize_chunk_state(state, 4242, 99);
  REQUIRE(again.ok());
  REQUIRE(again.value() == bytes.value());
  // Input order does not matter: writer sorts by BodyId.
  PhysicsChunkState shuffled = state;
  std::swap(shuffled.bodies[0], shuffled.bodies[3]);
  auto shuffled_bytes = serialize_chunk_state(shuffled, 4242, 99);
  REQUIRE(shuffled_bytes.ok());
  REQUIRE(shuffled_bytes.value() == bytes.value());
}

TEST_CASE("persistence: float bit patterns survive the codec", "[persistence]") {
  PhysicsChunkState state;
  state.coord = w::ChunkCoord{2, -3};
  PhysicsBodyRecord rec = make_body(1, sphere_desc(), 1100.0, 0.0, -1100.0);
  // NaN payload, subnormal, -0.0, max finite at the codec layer.
  rec.position.x = f64from(0x7FF8000000000001ull);  // NaN with payload
  rec.position.y = f64from(0x0000000000000001ull);  // subnormal
  rec.linear_velocity.x = f32from(0x80000000u);     // -0.0
  rec.linear_velocity.y = f32from(0x7F7FFFFFu);     // FLT_MAX
  rec.sleep_timer_seconds = f64from(0xFFEFFFFFFFFFFFFFull);  // -DBL_MAX
  state.bodies.push_back(rec);
  auto bytes = serialize_chunk_state(state, 1, 0);
  REQUIRE(bytes.ok());
  auto parsed = parse_chunk_state(bytes.value());
  REQUIRE(parsed.ok());
  const PhysicsBodyRecord& out = parsed.value().state.bodies[0];
  REQUIRE(f64bits(out.position.x) == 0x7FF8000000000001ull);
  REQUIRE(f64bits(out.position.y) == 0x0000000000000001ull);
  REQUIRE(f32bits(out.linear_velocity.x) == 0x80000000u);
  REQUIRE(f32bits(out.linear_velocity.y) == 0x7F7FFFFFu);
  REQUIRE(f64bits(out.sleep_timer_seconds) == 0xFFEFFFFFFFFFFFFFull);
  // Semantic validation rejects what the codec preserved.
  auto validation = validate_physics_chunk_state(parsed.value().state);
  REQUIRE(!validation.ok());
  REQUIRE(validation.error().code == ErrorCode::ParseError);
}

TEST_CASE("persistence: v1 golden-style file migrates explicitly", "[persistence]") {
  const std::vector<std::uint8_t> bytes = make_v1_file();
  auto parsed = parse_chunk_state(bytes);
  REQUIRE(parsed.ok());
  REQUIRE(parsed.value().state.version == 1);
  REQUIRE(parsed.value().state.bodies.size() == 1);
  const PhysicsBodyRecord& rec = parsed.value().state.bodies[0];
  REQUIRE(rec.id == bid(9));
  REQUIRE(rec.position.x == 1200.0);
  // v1 migration semantics: zero velocities, awake, no bounds,
  // not a character.
  REQUIRE(rec.linear_velocity.x == 0.0f);
  REQUIRE(!rec.sleeping);
  REQUIRE(rec.collider_half_extents.x == 0.0f);
  REQUIRE(!rec.character);
  REQUIRE(!rec.character_state.has_value());
  REQUIRE(rec.shape == handle_for(sphere_desc()));
}

TEST_CASE("persistence: corruption is rejected by name", "[persistence]") {
  const PhysicsChunkState state = make_chunk_state();
  auto good = serialize_chunk_state(state, 4242, 99);
  REQUIRE(good.ok());
  const std::vector<std::uint8_t>& bytes = good.value();

  SECTION("truncation") {
    std::vector<std::uint8_t> cut(bytes.begin(), bytes.end() - 10);
    auto parsed = parse_chunk_state(cut);
    REQUIRE(!parsed.ok());
    REQUIRE(parsed.error().code == ErrorCode::ParseError);
  }
  SECTION("bit flip in payload breaks manifest hash") {
    std::vector<std::uint8_t> bad = bytes;
    bad[200] ^= 0x01;
    auto parsed = parse_chunk_state(bad);
    REQUIRE(!parsed.ok());
    REQUIRE(parsed.error().message.find("SHA-256") != std::string::npos);
  }
  SECTION("bad magic") {
    std::vector<std::uint8_t> bad = bytes;
    bad[0] = 'X';
    auto parsed = parse_chunk_state(bad);
    REQUIRE(!parsed.ok());
    REQUIRE(parsed.error().message.find("magic") != std::string::npos);
  }
  SECTION("future format version") {
    std::vector<std::uint8_t> bad = bytes;
    bad[4] = 2;
    auto parsed = parse_chunk_state(bad);
    REQUIRE(!parsed.ok());
    REQUIRE(parsed.error().message.find("format_version 2") != std::string::npos);
  }
  SECTION("future state version") {
    std::vector<std::uint8_t> bad = bytes;
    bad[12] = 99;
    auto parsed = parse_chunk_state(bad);
    REQUIRE(!parsed.ok());
    REQUIRE(parsed.error().message.find("state_version 99") != std::string::npos);
  }
  SECTION("wrong header length") {
    std::vector<std::uint8_t> bad = bytes;
    bad[8] = 32;
    auto parsed = parse_chunk_state(bad);
    REQUIRE(!parsed.ok());
    REQUIRE(parsed.error().message.find("header_length") != std::string::npos);
  }
  SECTION("nonzero reserved header field") {
    std::vector<std::uint8_t> bad = bytes;
    bad[52] = 1;  // header reserved u32
    auto parsed = parse_chunk_state(bad);
    REQUIRE(!parsed.ok());
    REQUIRE(parsed.error().message.find("reserved") != std::string::npos);
  }
  SECTION("section offset out of bounds") {
    std::vector<std::uint8_t> bad = bytes;
    // First section entry offset field at 64+8.
    bad[72] = 0xFF;
    bad[73] = 0xFF;
    bad[74] = 0xFF;
    bad[75] = 0x7F;
    auto parsed = parse_chunk_state(bad);
    REQUIRE(!parsed.ok());
    REQUIRE(parsed.error().message.find("out of bounds") != std::string::npos);
  }
  SECTION("section offset+length overflow") {
    std::vector<std::uint8_t> bad = bytes;
    // offset = 2^64-8, length large: addition wraps.
    for (int i = 0; i < 8; ++i) bad[72 + i] = 0xFF;
    bad[72] = 0xF8;
    auto parsed = parse_chunk_state(bad);
    REQUIRE(!parsed.ok());
  }
  SECTION("duplicate section type") {
    // Rebuild a file with two Bodies sections via the reference
    // writer shape: patch section_count to 2 and duplicate entry.
    std::vector<std::uint8_t> bad(bytes.begin(), bytes.begin() + 64);
    bad[48] = 2;  // section_count
    bad.insert(bad.end(), bytes.begin() + 64, bytes.begin() + 96);
    bad.insert(bad.end(), bytes.begin() + 64, bytes.begin() + 96);
    // Payloads shifted by +32: fix offsets in both entries.
    auto fix_offset = [&bad](std::size_t entry) {
      std::uint64_t off = 0;
      for (int i = 0; i < 8; ++i)
        off |= static_cast<std::uint64_t>(bad[entry + 8 + i]) << (8 * i);
      off += 32;
      for (int i = 0; i < 8; ++i)
        bad[entry + 8 + i] = static_cast<std::uint8_t>(off >> (8 * i));
    };
    fix_offset(64);
    fix_offset(96);
    bad.insert(bad.end(), bytes.begin() + 96, bytes.end() - 32);
    const auto digest = wf::sha256(bad.data(), bad.size());
    bad.insert(bad.end(), digest.bytes, digest.bytes + 32);
    auto parsed = parse_chunk_state(bad);
    REQUIRE(!parsed.ok());
    REQUIRE(parsed.error().message.find("duplicate section") != std::string::npos);
  }
  SECTION("unknown required section rejected, optional skipped") {
    // Append an unknown section by rebuilding with an extra entry.
    auto build_with_extra = [&bytes](bool required) {
      std::vector<std::uint8_t> out(bytes.begin(), bytes.begin() + 64);
      const std::uint32_t old_count = bytes[48];
      out[48] = static_cast<std::uint8_t>(old_count + 1);
      out.insert(out.end(), bytes.begin() + 64, bytes.begin() + 64 + old_count * 32);
      const std::uint64_t payload_begin = 64 + (old_count + 1) * 32;
      const std::uint64_t old_payload_begin = 64 + old_count * 32;
      const std::uint64_t shift = 32;
      for (std::uint32_t i = 0; i < old_count; ++i) {
        std::size_t entry = 64 + i * 32;
        std::uint64_t off = 0;
        for (int k = 0; k < 8; ++k)
          off |= static_cast<std::uint64_t>(out[entry + 8 + k]) << (8 * k);
        off += shift;
        for (int k = 0; k < 8; ++k)
          out[entry + 8 + k] = static_cast<std::uint8_t>(off >> (8 * k));
      }
      const std::uint64_t extra_offset =
          payload_begin + (bytes.size() - 32 - old_payload_begin);
      RefWriter entry;
      entry.u32(99);  // unknown type
      entry.u32(required ? 1u : 0u);
      entry.u64(extra_offset);
      entry.u64(3);
      const std::uint8_t payload[3] = {1, 2, 3};
      entry.u32(wf::crc32(payload, 3));
      entry.u32(0);
      out.insert(out.end(), entry.out.begin(), entry.out.end());
      out.insert(out.end(), bytes.begin() + old_payload_begin, bytes.end() - 32);
      out.insert(out.end(), payload, payload + 3);
      const auto digest = wf::sha256(out.data(), out.size());
      out.insert(out.end(), digest.bytes, digest.bytes + 32);
      return out;
    };
    auto required_file = build_with_extra(true);
    auto parsed_required = parse_chunk_state(required_file);
    REQUIRE(!parsed_required.ok());
    REQUIRE(parsed_required.error().message.find("unknown required section") !=
            std::string::npos);
    auto optional_file = build_with_extra(false);
    auto parsed_optional = parse_chunk_state(optional_file);
    REQUIRE(parsed_optional.ok());
    bool saw_skipped = false;
    for (const auto& s : parsed_optional.value().sections)
      saw_skipped = saw_skipped || (s.type == 99 && s.skipped);
    REQUIRE(saw_skipped);
  }
}

TEST_CASE("persistence: canonical bytes match independent reference", "[persistence]") {
  // Hand-built expected canonical bytes for a sphere (WFSH, kind,
  // scale, radius) — an independent construction of the layout.
  RefWriter expected;
  expected.out = {'W', 'F', 'S', 'H'};
  expected.u32(0);  // Sphere
  expected.f32(1.0f);
  expected.f32(1.0f);
  expected.f32(1.0f);
  expected.f32(0.5f);
  REQUIRE(canonical_shape_bytes(sphere_desc()) == expected.out);
  auto parsed = parse_canonical_shape_bytes(expected.out);
  REQUIRE(parsed.ok());
  REQUIRE(parsed.value().kind == ShapeKind::Sphere);
  REQUIRE(parsed.value().radius == 0.5f);

  // Non-canonical input (unsorted hull points) is rejected even
  // though the descriptor itself is valid.
  RefWriter bad;
  bad.out = {'W', 'F', 'S', 'H'};
  bad.u32(4);  // ConvexHull
  bad.f32(1.0f);
  bad.f32(1.0f);
  bad.f32(1.0f);
  bad.u32(4);
  bad.f32(1); bad.f32(1); bad.f32(1);
  bad.f32(-1); bad.f32(-1); bad.f32(-1);
  bad.f32(1); bad.f32(-1); bad.f32(1);
  bad.f32(-1); bad.f32(1); bad.f32(-1);
  auto bad_parsed = parse_canonical_shape_bytes(bad.out);
  REQUIRE(!bad_parsed.ok());
  REQUIRE(bad_parsed.error().message.find("canonical form") != std::string::npos);

  // Truncated and count-overflow inputs reject before allocation.
  std::vector<std::uint8_t> truncated = canonical_shape_bytes(hull_desc_unsorted());
  truncated.pop_back();
  REQUIRE(!parse_canonical_shape_bytes(truncated).ok());
  RefWriter overflow;
  overflow.out = {'W', 'F', 'S', 'H'};
  overflow.u32(4);
  overflow.f32(1.0f);
  overflow.f32(1.0f);
  overflow.f32(1.0f);
  overflow.u32(0xFFFFFFFFu);
  auto overflow_parsed = parse_canonical_shape_bytes(overflow.out);
  REQUIRE(!overflow_parsed.ok());
  REQUIRE(overflow_parsed.error().code == ErrorCode::ParseError);
}

namespace {

void require_cooked_bit_equal(const CookedShape& a, const CookedShape& b) {
  REQUIRE(a.kind == b.kind);
  REQUIRE(f32bits(a.bounds.min.x) == f32bits(b.bounds.min.x));
  REQUIRE(f32bits(a.bounds.max.y) == f32bits(b.bounds.max.y));
  REQUIRE(f32bits(a.bounds.sphere_radius) == f32bits(b.bounds.sphere_radius));
  REQUIRE(a.mass.valid == b.mass.valid);
  REQUIRE(f32bits(a.mass.volume) == f32bits(b.mass.volume));
  for (int i = 0; i < 6; ++i)
    REQUIRE(f32bits(a.mass.inertia[i]) == f32bits(b.mass.inertia[i]));
  REQUIRE(a.hull_vertices.size() == b.hull_vertices.size());
  for (std::size_t i = 0; i < a.hull_vertices.size(); ++i) {
    REQUIRE(f32bits(a.hull_vertices[i].x) == f32bits(b.hull_vertices[i].x));
    REQUIRE(f32bits(a.hull_vertices[i].y) == f32bits(b.hull_vertices[i].y));
    REQUIRE(f32bits(a.hull_vertices[i].z) == f32bits(b.hull_vertices[i].z));
  }
  REQUIRE(a.hull_faces.size() == b.hull_faces.size());
  for (std::size_t i = 0; i < a.hull_faces.size(); ++i) {
    REQUIRE(a.hull_faces[i].vertices == b.hull_faces[i].vertices);
    REQUIRE(f32bits(a.hull_faces[i].offset) == f32bits(b.hull_faces[i].offset));
  }
  REQUIRE(a.mesh_vertices.size() == b.mesh_vertices.size());
  REQUIRE(a.mesh_triangles == b.mesh_triangles);
  REQUIRE(a.mesh_bvh.size() == b.mesh_bvh.size());
  REQUIRE(a.mesh_bvh_triangles == b.mesh_bvh_triangles);
  for (std::size_t i = 0; i < a.mesh_bvh.size(); ++i) {
    REQUIRE(a.mesh_bvh[i].left == b.mesh_bvh[i].left);
    REQUIRE(a.mesh_bvh[i].right == b.mesh_bvh[i].right);
    REQUIRE(a.mesh_bvh[i].first == b.mesh_bvh[i].first);
    REQUIRE(a.mesh_bvh[i].count == b.mesh_bvh[i].count);
    REQUIRE(f32bits(a.mesh_bvh[i].min.x) == f32bits(b.mesh_bvh[i].min.x));
  }
  REQUIRE(a.heights.size() == b.heights.size());
  for (std::size_t i = 0; i < a.heights.size(); ++i)
    REQUIRE(f32bits(a.heights[i]) == f32bits(b.heights[i]));
  REQUIRE(a.children.size() == b.children.size());
  for (std::size_t i = 0; i < a.children.size(); ++i) {
    REQUIRE(f32bits(a.children[i].position.x) == f32bits(b.children[i].position.x));
    require_cooked_bit_equal(*a.children[i].shape, *b.children[i].shape);
  }
}

}  // namespace

TEST_CASE("persistence: S24 descriptor recook is bit-identical per kind",
          "[persistence]") {
  const std::vector<ShapeDesc> descs = {sphere_desc(), box_desc(), capsule_desc(),
                                        plane_desc(), hull_desc_unsorted(),
                                        mesh_desc(), heightfield_desc(),
                                        compound_desc()};
  auto table = build_descriptor_table(descs);
  REQUIRE(table.ok());
  REQUIRE(table.value().size() == descs.size());
  // Table is hash-sorted with unique keys.
  for (std::size_t i = 1; i < table.value().size(); ++i)
    REQUIRE(table.value()[i - 1].content_hash < table.value()[i].content_hash);

  ShapeRegistry original(ShapeRegistryConfig{});
  ShapeRegistry restored(ShapeRegistryConfig{});
  std::vector<ShapeHandle> original_handles;
  for (const ShapeDesc& desc : descs) {
    auto handle = original.request_shape(desc);
    REQUIRE(handle.ok());
    original_handles.push_back(handle.value());
  }
  auto restored_handles = register_shape_descriptors(restored, table.value());
  REQUIRE(restored_handles.ok());
  REQUIRE(restored_handles.value().size() == descs.size());
  for (std::size_t i = 0; i < descs.size(); ++i) {
    // Restored handles follow hash-sorted table order; match by hash.
    const ShapeHandle* match = nullptr;
    for (const ShapeHandle& h : restored_handles.value()) {
      if (h.content_hash == original_handles[i].content_hash) match = &h;
    }
    REQUIRE(match != nullptr);
    REQUIRE(*match == original_handles[i]);
    auto a = original.cooked_shape(original_handles[i]);
    auto b = restored.cooked_shape(*match);
    REQUIRE(a.ok());
    REQUIRE(b.ok());
    require_cooked_bit_equal(*a.value(), *b.value());
  }
  // Dedup: registering the same table again reuses entries.
  auto again = register_shape_descriptors(restored, table.value());
  REQUIRE(again.ok());
  REQUIRE(restored.stats().cooks_started == descs.size());
}

TEST_CASE("persistence: S25 descriptor budgets enforced both directions",
          "[persistence]") {
  DescriptorBudgets small;
  small.max_descriptor_bytes = 64;
  small.max_chunk_bytes = 100;
  small.max_table_bytes = 200;
  // Single-descriptor budget (save side).
  auto too_big = build_descriptor_table({hull_desc_unsorted()}, small);
  REQUIRE(!too_big.ok());
  REQUIRE(too_big.error().code == ErrorCode::CapacityExceeded);
  REQUIRE(too_big.error().message.find("single descriptor") != std::string::npos);
  // Whole-table budget (save side).
  DescriptorBudgets table_small;
  table_small.max_table_bytes = 100;
  auto table_big = build_descriptor_table({sphere_desc(), box_desc()}, table_small);
  REQUIRE(!table_big.ok());
  REQUIRE(table_big.error().code == ErrorCode::CapacityExceeded);
  // Per-chunk referenced budget, both directions.
  auto table = build_descriptor_table({sphere_desc(), box_desc(), capsule_desc()});
  REQUIRE(table.ok());
  PhysicsChunkState state = make_chunk_state();
  DescriptorBudgets chunk_small;
  chunk_small.max_chunk_bytes = 50;  // referenced set is 24+32+28=84 bytes
  auto save_side = chunk_descriptor_bytes(table.value(), state, chunk_small, false);
  REQUIRE(!save_side.ok());
  REQUIRE(save_side.error().code == ErrorCode::CapacityExceeded);
  auto load_side = chunk_descriptor_bytes(table.value(), state, chunk_small, true);
  REQUIRE(!load_side.ok());
  REQUIRE(load_side.error().code == ErrorCode::ParseError);
  // Missing referenced shape is NotFound.
  PhysicsChunkState missing = make_chunk_state();
  ShapeDesc other_capsule = capsule_desc();
  other_capsule.radius = 0.9f;
  missing.bodies[0].shape = handle_for(other_capsule);
  auto missing_result = chunk_descriptor_bytes(table.value(), missing, {}, false);
  REQUIRE(!missing_result.ok());
  REQUIRE(missing_result.error().code == ErrorCode::NotFound);

  // Load-side: hand-crafted over-budget canonical_length rejects
  // before allocation (no 4 GiB allocation attempt).
  PhysicsHeaderInfo info;
  info.salt_check = 7;
  auto header_bytes = serialize_physics_header(info, table.value());
  REQUIRE(header_bytes.ok());
  std::vector<std::uint8_t> bad = header_bytes.value();
  // Locate the Descriptors payload via the valid file's section table.
  auto valid_parsed = parse_physics_header(header_bytes.value());
  REQUIRE(valid_parsed.ok());
  std::size_t desc_payload = 0;
  std::size_t desc_entry_index = 0;
  for (std::size_t i = 0; i < valid_parsed.value().sections.size(); ++i) {
    if (valid_parsed.value().sections[i].type ==
        static_cast<std::uint32_t>(WfphSectionType::Descriptors)) {
      desc_payload = static_cast<std::size_t>(valid_parsed.value().sections[i].offset);
      desc_entry_index = i;
    }
  }
  REQUIRE(desc_payload != 0);
  // Entry 0: hash(32) + cook_version(4) + flags(4) + length(4).
  const std::size_t length_offset = desc_payload + 4 + 32 + 4 + 4;
  bad[length_offset] = 0xFF;
  bad[length_offset + 1] = 0xFF;
  bad[length_offset + 2] = 0xFF;
  bad[length_offset + 3] = 0xFF;
  // Repair CRC + trailer so the budget check (not integrity) fires.
  const std::size_t section_entry = 64 + desc_entry_index * 32;
  const std::uint64_t section_offset = desc_payload;
  const std::uint64_t section_length = bad.size() - 32 - section_offset;
  const std::uint32_t crc =
      wf::crc32(bad.data() + section_offset, static_cast<std::size_t>(section_length));
  for (int i = 0; i < 4; ++i)
    bad[section_entry + 24 + i] = static_cast<std::uint8_t>(crc >> (8 * i));
  const auto digest = wf::sha256(bad.data(), bad.size() - 32);
  std::memcpy(bad.data() + bad.size() - 32, digest.bytes, 32);
  auto parsed = parse_physics_header(bad);
  REQUIRE(!parsed.ok());
  REQUIRE(parsed.error().code == ErrorCode::ParseError);
  REQUIRE(parsed.error().message.find("budget") != std::string::npos);
}

TEST_CASE("persistence: header file round-trips settings and descriptors",
          "[persistence]") {
  PhysicsHeaderInfo info;
  info.salt_check = 987654321;
  info.step_index = 123456;
  info.dt_seconds = 1.0 / 30.0;
  info.gravity_y = -9.5;
  info.body_id_high_water = bid(1000);
  info.solver.velocity_iterations = 32;
  info.solver.enable_warm_starting = false;
  info.solver.sleep_delay_seconds = 0.75;
  auto table = build_descriptor_table({sphere_desc(), compound_desc()});
  REQUIRE(table.ok());
  auto bytes = serialize_physics_header(info, table.value());
  REQUIRE(bytes.ok());
  auto parsed = parse_physics_header(bytes.value());
  REQUIRE(parsed.ok());
  REQUIRE(parsed.value().info.salt_check == info.salt_check);
  REQUIRE(parsed.value().info.step_index == info.step_index);
  REQUIRE(f64bits(parsed.value().info.dt_seconds) == f64bits(info.dt_seconds));
  REQUIRE(f64bits(parsed.value().info.gravity_y) == f64bits(info.gravity_y));
  REQUIRE(parsed.value().info.body_id_high_water == info.body_id_high_water);
  REQUIRE(parsed.value().info.solver == info.solver);
  REQUIRE(parsed.value().descriptors.size() == table.value().size());
  for (std::size_t i = 0; i < table.value().size(); ++i) {
    REQUIRE(parsed.value().descriptors[i].content_hash ==
            table.value()[i].content_hash);
    REQUIRE(parsed.value().descriptors[i].canonical_bytes ==
            table.value()[i].canonical_bytes);
  }
  // Deterministic bytes across encodes.
  auto again = serialize_physics_header(info, table.value());
  REQUIRE(again.ok());
  REQUIRE(again.value() == bytes.value());
  // Newer cook version is rejected before registration.
  std::vector<ShapeDescriptorEntry> future = table.value();
  future[0].cook_version = kCollisionCookVersion + 1;
  auto future_bytes = serialize_physics_header(info, future);
  REQUIRE(future_bytes.ok());
  auto future_parsed = parse_physics_header(future_bytes.value());
  REQUIRE(!future_parsed.ok());
  REQUIRE(future_parsed.error().message.find("cook_version") != std::string::npos);
}

TEST_CASE("persistence: golden files are byte-locked", "[persistence]") {
  const PhysicsChunkState state = make_chunk_state();
  auto chunk_bytes = serialize_chunk_state(state, 4242, 99);
  REQUIRE(chunk_bytes.ok());
  PhysicsHeaderInfo info;
  info.salt_check = 4242;
  info.step_index = 99;
  info.body_id_high_water = bid(4);
  auto table = build_descriptor_table(
      {sphere_desc(), box_desc(), capsule_desc(), compound_desc()});
  REQUIRE(table.ok());
  auto header_bytes = serialize_physics_header(info, table.value());
  REQUIRE(header_bytes.ok());

  const std::string chunk_path =
      std::string(WF_SOURCE_DIR) + "/tests/golden/phys_chunk_golden.wfphys";
  const std::string header_path =
      std::string(WF_SOURCE_DIR) + "/tests/golden/phys_header_golden.wfphys";
  if (gen_golden_requested()) {
    std::ofstream chunk_out(chunk_path, std::ios::binary);
    chunk_out.write(reinterpret_cast<const char*>(chunk_bytes.value().data()),
                    static_cast<std::streamsize>(chunk_bytes.value().size()));
    std::ofstream header_out(header_path, std::ios::binary);
    header_out.write(reinterpret_cast<const char*>(header_bytes.value().data()),
                     static_cast<std::streamsize>(header_bytes.value().size()));
    WARN("golden chunk sha256=" << sha_hex(chunk_bytes.value()));
    WARN("golden header sha256=" << sha_hex(header_bytes.value()));
    return;
  }
  const std::vector<std::uint8_t> golden_chunk = read_file(chunk_path);
  const std::vector<std::uint8_t> golden_header = read_file(header_path);
  REQUIRE(chunk_bytes.value() == golden_chunk);
  REQUIRE(header_bytes.value() == golden_header);
  // Locked content hashes (regenerating goldens requires review).
  // Header golden regenerated 2026-12-11 for cook version 2
  // (TD-04I canonicalization bump; descriptor cook_version
  // bytes 1 -> 2, chunk golden unchanged).
  REQUIRE(sha_hex(golden_chunk) ==
          "dd0b3eaf6df394256541252c7e95dc1c70982c6be91f4ec293ae6fa4f5c3de63");
  REQUIRE(sha_hex(golden_header) ==
          "d6c57e826a2fea7a8f0e684de661d59d70cb93d27c358b0922eb60db30e19190");
  // Golden files parse and validate cleanly.
  auto parsed_chunk = parse_chunk_state(golden_chunk);
  REQUIRE(parsed_chunk.ok());
  REQUIRE(validate_physics_chunk_state(parsed_chunk.value().state).ok());
  REQUIRE(parse_physics_header(golden_header).ok());
}

TEST_CASE("persistence: inspection reports validity and rejection reasons",
          "[persistence]") {
  const PhysicsChunkState state = make_chunk_state();
  auto bytes = serialize_chunk_state(state, 4242, 99);
  REQUIRE(bytes.ok());
  auto inspection = inspect_physics_file(bytes.value());
  REQUIRE(inspection.ok());
  REQUIRE(inspection.value().body_ids.size() == state.bodies.size());
  REQUIRE(inspection.value().dump_text.find("WFPH chunk file") != std::string::npos);
  REQUIRE(inspection.value().dump_text.find(bid(3).to_string()) != std::string::npos);
  REQUIRE(inspection.value().sha256_hex.size() == 64);

  std::vector<std::uint8_t> corrupt = bytes.value();
  corrupt[300] ^= 0x40;
  auto rejected = inspect_physics_file(corrupt);
  REQUIRE(!rejected.ok());
  REQUIRE(rejected.error().message.find("SHA-256") != std::string::npos);
}
