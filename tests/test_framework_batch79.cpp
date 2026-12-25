// Persistence next slice (owner-approved 2026-12-17,
// accelerated): full_3d scene-session binary persistence
// after skin session B203/B204. magic WF3D + version 1
// exactly + CRC32; full level desc + session state;
// named rejections retain live state; atomic save/load.
// Boundary: CPU logic scope only; carrier DELIVERED 0/4,
// template overall 0/7, READY NONE unchanged.
#include "catch_amalgamated.hpp"

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/serialization.h"
#include "weftforge/framework/full3d.h"

using namespace wf::framework;

namespace {
void fix_crc(std::vector<std::uint8_t>* bytes) {
  const std::uint32_t crc =
      wf::crc32(bytes->data(), bytes->size() - 4);
  for (int i = 0; i < 4; ++i)
    (*bytes)[bytes->size() - 4 + i] =
        static_cast<std::uint8_t>((crc >> (8 * i)) & 0xFFu);
}
Full3dSession played_session() {
  auto created = Full3dSession::create(full3d_default_level());
  REQUIRE(created.ok());
  Full3dSession s = created.value();
  Full3dInput fwd;
  fwd.move_z = 1.0;
  for (int i = 0; i < 60; ++i) REQUIRE(s.frame(fwd).ok());
  Full3dInput look;
  look.look_yaw_delta = 0.25;
  look.look_pitch_delta = -0.1;
  REQUIRE(s.frame(look).ok());
  return s;
}
}  // namespace

TEST_CASE("full3d session binary persistence roundtrip",
          "[framework][persistence][full3d]") {
  Full3dSession a = played_session();
  const auto bytes = a.serialize_state();
  // Restore into a session built from a *different* desc:
  // the state carries its own level description.
  Full3dLevelDesc other = full3d_default_level();
  other.arena_half = 10.0;
  other.beacons = {{1.0, 1.0, 0.0}};
  auto created = Full3dSession::create(other);
  REQUIRE(created.ok());
  Full3dSession b = created.value();
  REQUIRE(b.restore_state(bytes).ok());
  REQUIRE(b.state_hash() == a.state_hash());
  REQUIRE(b.steps() == a.steps());
  REQUIRE(b.beacon_total() == a.beacon_total());
  REQUIRE(b.level().arena_half == a.level().arena_half);
  REQUIRE(b.serialize_state() == bytes);
  // Restored session keeps playing deterministically.
  Full3dInput fwd;
  fwd.move_z = 1.0;
  REQUIRE(a.frame(fwd).ok());
  REQUIRE(b.frame(fwd).ok());
  REQUIRE(b.state_hash() == a.state_hash());
}

TEST_CASE("full3d session persistence version rejection matrix",
          "[framework][persistence][full3d]") {
  Full3dSession a = played_session();
  const auto bytes = a.serialize_state();
  Full3dSession b = played_session();
  const auto before = b.serialize_state();
  // v0/v2/v3/v4/v999/max: CRC recomputed so only the
  // version gate can reject; state retained each time.
  for (std::uint32_t v :
       {0u, 2u, 3u, 4u, 999u, 0xFFFFFFFFu}) {
    auto bad_version = bytes;
    for (int i = 0; i < 4; ++i)
      bad_version[4 + i] =
          static_cast<std::uint8_t>((v >> (8 * i)) & 0xFFu);
    fix_crc(&bad_version);
    auto rejected = b.restore_state(bad_version);
    REQUIRE_FALSE(rejected.ok());
    REQUIRE(rejected.error().code == wf::ErrorCode::ParseError);
    REQUIRE(b.serialize_state() == before);
  }
  // Wrong magic (skin WFSK buffer shape) rejected.
  auto bad_magic = bytes;
  bad_magic[0] = 'X';
  fix_crc(&bad_magic);
  REQUIRE_FALSE(b.restore_state(bad_magic).ok());
  REQUIRE(b.serialize_state() == before);
}

TEST_CASE("full3d session persistence corruption and fields",
          "[framework][persistence][full3d]") {
  Full3dSession a = played_session();
  const auto bytes = a.serialize_state();
  Full3dSession b = played_session();
  const auto before = b.serialize_state();
  // Corruption: CRC gate rejects.
  auto corrupt = bytes;
  corrupt[20] ^= 0xFF;
  REQUIRE_FALSE(b.restore_state(corrupt).ok());
  REQUIRE(b.serialize_state() == before);
  // Truncation and empty rejected.
  REQUIRE_FALSE(b.restore_state(
      std::vector<std::uint8_t>(bytes.begin(), bytes.begin() + 16))
                    .ok());
  REQUIRE_FALSE(b.restore_state({}).ok());
  REQUIRE(b.serialize_state() == before);
  // Trailing garbage with valid CRC: named rejection.
  auto trailing = bytes;
  trailing.insert(trailing.end() - 4, 0xAB);
  fix_crc(&trailing);
  REQUIRE_FALSE(b.restore_state(trailing).ok());
  REQUIRE(b.serialize_state() == before);
  // Tampered collected count (valid CRC): field gate
  // rejects (beacon flag count mismatch / range).
  auto tampered = bytes;
  // collected i64 sits before phase u32 + grounded bool +
  // 3 beacon bools + CRC: offset = size-4-3-1-4-8.
  tampered[tampered.size() - 20] = 3;
  fix_crc(&tampered);
  REQUIRE_FALSE(b.restore_state(tampered).ok());
  REQUIRE(b.serialize_state() == before);
}

TEST_CASE("full3d session persistence atomic save load",
          "[framework][persistence][full3d]") {
  Full3dSession a = played_session();
  const std::string path = "/tmp/wf_full3d_state_20261217.bin";
  REQUIRE(a.save_state(path).ok());
  Full3dSession b = played_session();
  REQUIRE(b.load_state(path).ok());
  REQUIRE(b.serialize_state() == a.serialize_state());
  REQUIRE(b.load_state("/tmp/wf_full3d_state_absent_20261217.bin")
              .error()
              .code == wf::ErrorCode::NotFound);
  REQUIRE_FALSE(a.save_state("").ok());
}
