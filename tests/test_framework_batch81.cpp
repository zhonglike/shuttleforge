// Persistence slice 3 (owner-approved 2026-12-17,
// accelerated): gal_vn binary persistence (first logic
// carrier; WFVN v1 magic+version+CRC32, full story desc
// + session + backlog + rollback history), isomorphic
// with skin/full_3d/racing/platformer2d/arpg. Kill-
// interrupt crash recovery and the read_header caller
// audit are probe/report evidence
// (PERSISTENCE_SLICE3_20261217.md), not unit tests.
// Boundary: CPU logic scope only; carrier DELIVERED
// 0/4, template overall 0/7, READY NONE unchanged.
#include "catch_amalgamated.hpp"

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/serialization.h"
#include "weftforge/framework/full3d.h"
#include "weftforge/framework/galvn.h"

using namespace wf::framework;

namespace {
void fix_crc(std::vector<std::uint8_t>* bytes) {
  const std::uint32_t crc =
      wf::crc32(bytes->data(), bytes->size() - 4);
  for (int i = 0; i < 4; ++i)
    (*bytes)[bytes->size() - 4 + i] =
        static_cast<std::uint8_t>((crc >> (8 * i)) & 0xFFu);
}
GalVnSession mid_session() {
  auto s = GalVnSession::create(galvn_default_story()).value();
  REQUIRE(s.advance().ok());
  REQUIRE(s.advance().ok());
  REQUIRE(s.choose(0).ok());
  REQUIRE(s.advance().ok());
  REQUIRE(s.advance().ok());
  REQUIRE(s.choose(0).ok());
  return s;
}
GalVnSession other_session() {
  auto s = GalVnSession::create(galvn_default_story()).value();
  REQUIRE(s.advance().ok());
  REQUIRE(s.advance().ok());
  REQUIRE(s.choose(1).ok());
  return s;
}
}  // namespace

TEST_CASE("galvn binary persistence matrix",
          "[framework][batch81]") {
  GalVnSession live = mid_session();
  const auto bytes = live.serialize_state();
  const auto before = bytes;
  REQUIRE(live.current_node() == "searched");
  REQUIRE(live.var("affinity") == 20);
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
  corrupt[bytes.size() / 2] ^= 0xFF;
  REQUIRE_FALSE(live.restore_state(corrupt).ok());
  REQUIRE(live.serialize_state() == before);
  auto truncated = bytes;
  truncated.resize(bytes.size() - 10);
  REQUIRE_FALSE(live.restore_state(truncated).ok());
  REQUIRE(live.serialize_state() == before);
  REQUIRE_FALSE(live.restore_state({}).ok());
  REQUIRE(live.serialize_state() == before);
  auto trailing = bytes;
  trailing.insert(trailing.end() - 4, 0xAB);
  fix_crc(&trailing);
  REQUIRE_FALSE(live.restore_state(trailing).ok());
  REQUIRE(live.serialize_state() == before);
  auto tampered = bytes;
  tampered[8] = 1;  // true_end_affinity below good threshold
  fix_crc(&tampered);
  REQUIRE_FALSE(live.restore_state(tampered).ok());
  REQUIRE(live.serialize_state() == before);
}

TEST_CASE("galvn restore overwrites desc and continues",
          "[framework][batch81]") {
  GalVnSession live = mid_session();
  const auto bytes = live.serialize_state();
  GalVnSession fresh = other_session();
  GalVnConfig edited;
  edited.true_end_affinity = 99;
  edited.good_end_affinity = 50;
  REQUIRE(fresh.apply_config_edit(edited).ok());
  REQUIRE(fresh.restore_state(bytes).ok());
  REQUIRE(fresh.state_hash() == live.state_hash());
  REQUIRE(fresh.config().true_end_affinity == 30);
  for (GalVnSession* s : {&live, &fresh}) {
    REQUIRE(s->advance().ok());
    REQUIRE(s->choose(0).ok());
    REQUIRE(s->advance().ok());
  }
  REQUIRE(live.phase() == GalVnPhase::Ended);
  REQUIRE(live.ending_id() == "end_true");
  REQUIRE(fresh.state_hash() == live.state_hash());
  // Ended state round-trips too.
  GalVnSession ended = other_session();
  REQUIRE(ended.restore_state(live.serialize_state()).ok());
  REQUIRE(ended.phase() == GalVnPhase::Ended);
  REQUIRE(ended.state_hash() == live.state_hash());
}

TEST_CASE("galvn rollback history survives restore",
          "[framework][batch81]") {
  const auto bytes = mid_session().serialize_state();
  GalVnSession s = other_session();
  REQUIRE(s.restore_state(bytes).ok());
  REQUIRE(s.history_depth() == 6);
  REQUIRE(s.rollback(2).ok());
  REQUIRE(s.current_node() == "archive");
  REQUIRE(s.steps() == 4);
  // Text save remains compatible.
  GalVnSession text = other_session();
  REQUIRE(text.load_save(s.serialize_save()).ok());
  REQUIRE(text.state_hash() == s.state_hash());
}

TEST_CASE("cross-carrier magic is rejected",
          "[framework][batch81]") {
  // A full3d state buffer must not load as galvn and
  // vice versa (distinct magics, read_header gate).
  auto full3d =
      Full3dSession::create(full3d_default_level()).value();
  GalVnSession galvn = mid_session();
  const auto before = galvn.serialize_state();
  REQUIRE_FALSE(galvn.restore_state(full3d.serialize_state()).ok());
  REQUIRE(galvn.serialize_state() == before);
  const auto full3d_before = full3d.serialize_state();
  REQUIRE_FALSE(full3d.restore_state(before).ok());
  REQUIRE(full3d.serialize_state() == full3d_before);
}
