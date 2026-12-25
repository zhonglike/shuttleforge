// Persistence slice 2 (owner-approved 2026-12-17,
// accelerated): racing/platformer2d/arpg binary
// persistence isomorphic with skin/full_3d (magic +
// version 1 exactly + CRC32, full desc + session state,
// named rejections retain live state, core atomic
// save/load), plus skin/full3d dedup regression onto the
// core atomic helper. Boundary: CPU logic scope only;
// carrier DELIVERED 0/4, template overall 0/7, READY
// NONE unchanged.
#include "catch_amalgamated.hpp"

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/serialization.h"
#include "weftforge/framework/arpg.h"
#include "weftforge/framework/full3d.h"
#include "weftforge/framework/platformer2d.h"
#include "weftforge/framework/racing.h"
#include "weftforge/framework/skin_render.h"

using namespace wf::framework;

namespace {
void fix_crc(std::vector<std::uint8_t>* bytes) {
  const std::uint32_t crc =
      wf::crc32(bytes->data(), bytes->size() - 4);
  for (int i = 0; i < 4; ++i)
    (*bytes)[bytes->size() - 4 + i] =
        static_cast<std::uint8_t>((crc >> (8 * i)) & 0xFFu);
}

// 13 cases: accept; v0/v2/v3/v4/v999/max version gate
// (CRC recomputed); wrong magic; corrupt CRC gate;
// truncated; empty; trailing garbage (valid CRC);
// field tamper (valid CRC). Every rejection retains the
// live session byte-for-byte.
template <typename Session>
void matrix_13(Session& live,
               const std::vector<std::uint8_t>& bytes,
               std::size_t tamper_offset, std::uint8_t tamper_value) {
  const auto before = live.serialize_state();
  REQUIRE(live.restore_state(bytes).ok());
  REQUIRE(live.serialize_state() == before);
  for (std::uint32_t v : {0u, 2u, 3u, 4u, 999u, 0xFFFFFFFFu}) {
    auto bad = bytes;
    for (int i = 0; i < 4; ++i)
      bad[4 + i] = static_cast<std::uint8_t>((v >> (8 * i)) & 0xFFu);
    fix_crc(&bad);
    auto rejected = live.restore_state(bad);
    REQUIRE_FALSE(rejected.ok());
    REQUIRE(rejected.error().code == wf::ErrorCode::ParseError);
    REQUIRE(live.serialize_state() == before);
  }
  auto bad_magic = bytes;
  bad_magic[0] = 'X';
  fix_crc(&bad_magic);
  REQUIRE_FALSE(live.restore_state(bad_magic).ok());
  REQUIRE(live.serialize_state() == before);
  auto corrupt = bytes;
  corrupt[20] ^= 0xFF;
  REQUIRE_FALSE(live.restore_state(corrupt).ok());
  REQUIRE(live.serialize_state() == before);
  REQUIRE_FALSE(live.restore_state(std::vector<std::uint8_t>(
                                       bytes.begin(),
                                       bytes.begin() + 16))
                    .ok());
  REQUIRE_FALSE(live.restore_state({}).ok());
  REQUIRE(live.serialize_state() == before);
  auto trailing = bytes;
  trailing.insert(trailing.end() - 4, 0xAB);
  fix_crc(&trailing);
  REQUIRE_FALSE(live.restore_state(trailing).ok());
  REQUIRE(live.serialize_state() == before);
  auto tampered = bytes;
  tampered[tamper_offset] = tamper_value;
  fix_crc(&tampered);
  REQUIRE_FALSE(live.restore_state(tampered).ok());
  REQUIRE(live.serialize_state() == before);
}

RacingSession played_racing() {
  Track track({{0, 0}, {60, 0}, {60, 40}, {0, 40}}, 8.0);
  auto created = RacingSession::create(VehicleTuning{}, track);
  REQUIRE(created.ok());
  RacingSession s = created.value();
  DriverInput in;
  in.throttle = 1.0;
  for (int i = 0; i < 600; ++i) REQUIRE(s.frame(in, 1.0 / 60.0).ok());
  return s;
}
Platformer2dSession played_platformer() {
  auto created =
      Platformer2dSession::create(platformer2d_default_level());
  REQUIRE(created.ok());
  Platformer2dSession s = created.value();
  for (int i = 0; i < 90; ++i) REQUIRE(s.frame(1.0, i == 30).ok());
  return s;
}
ArpgSession played_arpg() {
  auto created = ArpgSession::create(arpg_default_level());
  REQUIRE(created.ok());
  ArpgSession s = created.value();
  for (int i = 0; i < 240; ++i)
    REQUIRE(s.frame(1.0, 0.0, i % 10 == 0).ok());
  return s;
}
}  // namespace

TEST_CASE("racing session binary persistence",
          "[framework][persistence][racing]") {
  RacingSession a = played_racing();
  const auto bytes = a.serialize_state();
  // Restore into a different tuning/track session: the
  // state carries its own tuning and track.
  Track other({{0, 0}, {10, 0}, {10, 10}}, 5.0);
  auto created = RacingSession::create(VehicleTuning{}, other);
  REQUIRE(created.ok());
  RacingSession b = created.value();
  REQUIRE(b.restore_state(bytes).ok());
  REQUIRE(b.state_hash() == a.state_hash());
  REQUIRE(b.steps() == a.steps());
  REQUIRE(b.track().gate_count() == a.track().gate_count());
  REQUIRE(b.serialize_state() == bytes);
  // Tamper next_gate (header8+tuning64+count4+4 gates*16
  // +radius8+vehicle40 = 188) to 99: field gate rejects.
  matrix_13(b, bytes, 188, 99);
  DriverInput in;
  in.throttle = 0.5;
  in.steer = 0.2;
  REQUIRE(a.frame(in, 1.0 / 60.0).ok());
  REQUIRE(b.frame(in, 1.0 / 60.0).ok());
  REQUIRE(b.state_hash() == a.state_hash());
  const std::string path = "/tmp/wf_racing_state_20261217.bin";
  REQUIRE(a.save_state(path).ok());
  RacingSession c = played_racing();
  REQUIRE(c.load_state(path).ok());
  REQUIRE(c.serialize_state() == a.serialize_state());
  REQUIRE(c.load_state("/tmp/wf_racing_state_absent_20261217.bin")
              .error()
              .code == wf::ErrorCode::NotFound);
  REQUIRE_FALSE(a.save_state("").ok());
}

TEST_CASE("platformer2d session binary persistence",
          "[framework][persistence][platformer2d]") {
  Platformer2dSession a = played_platformer();
  const auto bytes = a.serialize_state();
  Platformer2dLevelDesc other = platformer2d_default_level();
  other.spawn_x = 5.0;
  other.solids.pop_back();
  auto created = Platformer2dSession::create(other);
  REQUIRE(created.ok());
  Platformer2dSession b = created.value();
  REQUIRE(b.restore_state(bytes).ok());
  REQUIRE(b.state_hash() == a.state_hash());
  REQUIRE(b.steps() == a.steps());
  REQUIRE(b.level().solids.size() == a.level().solids.size());
  REQUIRE(b.serialize_state() == bytes);
  // Tamper phase (last fields: phase u32 + steps u64 +
  // CRC, offset size-16) to 3: field gate rejects.
  matrix_13(b, bytes, bytes.size() - 16, 3);
  REQUIRE(a.frame(1.0, false).ok());
  REQUIRE(b.frame(1.0, false).ok());
  REQUIRE(b.state_hash() == a.state_hash());
  const std::string path = "/tmp/wf_platformer2d_state_20261217.bin";
  REQUIRE(a.save_state(path).ok());
  Platformer2dSession c = played_platformer();
  REQUIRE(c.load_state(path).ok());
  REQUIRE(c.serialize_state() == a.serialize_state());
  REQUIRE(c.load_state("/tmp/wf_platformer2d_state_absent_20261217.bin")
              .error()
              .code == wf::ErrorCode::NotFound);
  REQUIRE_FALSE(a.save_state("").ok());
}

TEST_CASE("arpg session binary persistence",
          "[framework][persistence][arpg]") {
  ArpgSession a = played_arpg();
  const auto bytes = a.serialize_state();
  ArpgLevelDesc other = arpg_default_level();
  other.arena_half = 10.0;
  other.enemies = {{2.0, 0.0, 50}};
  auto created = ArpgSession::create(other);
  REQUIRE(created.ok());
  ArpgSession b = created.value();
  REQUIRE(b.restore_state(bytes).ok());
  REQUIRE(b.state_hash() == a.state_hash());
  REQUIRE(b.steps() == a.steps());
  REQUIRE(b.kills() == a.kills());
  REQUIRE(b.level().enemies.size() == a.level().enemies.size());
  REQUIRE(b.serialize_state() == bytes);
  // Tamper kills (header8+config80+count4+3 desc*24
  // +spawn/arena24+px/py16+steps8 = 212) to 3: kills/dead
  // consistency gate rejects.
  matrix_13(b, bytes, 212, 3);
  REQUIRE(a.frame(0.0, 1.0, true).ok());
  REQUIRE(b.frame(0.0, 1.0, true).ok());
  REQUIRE(b.state_hash() == a.state_hash());
  const std::string path = "/tmp/wf_arpg_state_20261217.bin";
  REQUIRE(a.save_state(path).ok());
  ArpgSession c = played_arpg();
  REQUIRE(c.load_state(path).ok());
  REQUIRE(c.serialize_state() == a.serialize_state());
  REQUIRE(c.load_state("/tmp/wf_arpg_state_absent_20261217.bin")
              .error()
              .code == wf::ErrorCode::NotFound);
  REQUIRE_FALSE(a.save_state("").ok());
}

TEST_CASE("skin/full3d persistence dedup core helper regression",
          "[framework][persistence][dedup]") {
  SkinRenderSession skin;
  const std::string skin_path = "/tmp/wf_skin_state_slice2_20261217.bin";
  REQUIRE(skin.save_state(skin_path).ok());
  SkinRenderSession skin2;
  REQUIRE(skin2.load_state(skin_path).ok());
  REQUIRE(skin2.serialize_state() == skin.serialize_state());
  REQUIRE(skin2.load_state("/tmp/wf_skin_state_absent_slice2.bin")
              .error()
              .code == wf::ErrorCode::NotFound);
  REQUIRE_FALSE(skin.save_state("").ok());

  auto created = Full3dSession::create(full3d_default_level());
  REQUIRE(created.ok());
  Full3dSession f = created.value();
  Full3dInput in;
  in.move_z = 1.0;
  for (int i = 0; i < 30; ++i) REQUIRE(f.frame(in).ok());
  const std::string fpath = "/tmp/wf_full3d_state_slice2_20261217.bin";
  REQUIRE(f.save_state(fpath).ok());
  // Atomic replace over an existing target.
  REQUIRE(f.save_state(fpath).ok());
  auto created2 = Full3dSession::create(full3d_default_level());
  REQUIRE(created2.ok());
  Full3dSession f2 = created2.value();
  REQUIRE(f2.load_state(fpath).ok());
  REQUIRE(f2.serialize_state() == f.serialize_state());
  REQUIRE(f2.load_state("/tmp/wf_full3d_state_absent_slice2.bin")
              .error()
              .code == wf::ErrorCode::NotFound);
  REQUIRE_FALSE(f.save_state("").ok());
}
