// A7 RTS path debts + A8 snapshot allocation (2026-12-18).
#include "catch_amalgamated.hpp"
#include <cmath>
#include "weftforge/framework/rtstd.h"
using namespace wf::framework;
namespace {
RtsTdSession make_army(std::int64_t total, std::int64_t budget,
                       std::int64_t max_pending) {
  RtsTdLevelDesc d;
  d.grid_w = 96; d.grid_h = 96;
  d.base_cell = 48 * 96 + 2;
  d.enemy_base_cell = 48 * 96 + 93;
  d.enemy_base_hp = 1e9; d.base_hp = 1e9;
  d.config.time_limit_s = 3600.0;
  for (std::int64_t i = 0; i < total; ++i)
    d.units.push_back({true, 6.0 + (i % 20) * 0.9,
                       std::min(8.0 + (i / 20) * 0.9, 90.0), 0.0});
  auto created = RtsTdSession::create(d);
  REQUIRE(created.ok());
  auto s = created.value();
  RtsTdPathServiceConfig cfg;
  cfg.max_requests_per_frame = budget;
  cfg.max_pending_requests = max_pending;
  REQUIRE(s.set_path_service_config(cfg).ok());
  REQUIRE(s.select_box(0.0, 0.0, 48.0, 96.0).value() == total);
  REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove, 88.5, 48.5).ok());
  return s;
}
}  // namespace

TEST_CASE("a7 queue bounds backpressure drains", "[a7]") {
  auto s = make_army(200, 8, 32);
  for (int f = 0; f < 200; ++f) {
    REQUIRE(s.frame().ok());
    auto st = s.path_stats();
    REQUIRE(st.pending <= 32);
    REQUIRE(st.max_pending_observed <= 32);
    if (st.pending == 0 && st.requests_served >= 200) break;
  }
  auto st = s.path_stats();
  REQUIRE(st.backpressure_deferred > 0);
  REQUIRE(st.requests_served >= 200);  // nothing dropped
  REQUIRE(st.max_wait_frames > 0);     // tail recorded
}

TEST_CASE("a7 config validation", "[a7]") {
  auto s = make_army(4, 8, 32);
  RtsTdPathServiceConfig cfg;
  cfg.max_pending_requests = 0;
  REQUIRE(!s.set_path_service_config(cfg).ok());
}

TEST_CASE("a7 lazy cancel repath still serves", "[a7]") {
  auto s = make_army(60, 4, 4096);
  REQUIRE(s.frame().ok());
  // Supersede orders mid-queue: stale entries discarded,
  // new requests must still land (pending flag intact).
  REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove, 20.5, 20.5).ok());
  std::uint64_t served_before = s.path_stats().requests_served;
  for (int f = 0; f < 120; ++f) REQUIRE(s.frame().ok());
  auto st = s.path_stats();
  REQUIRE(st.requests_served > served_before);
  REQUIRE(st.pending == 0);
}

TEST_CASE("a7 scale 2000 bounded pending", "[a7]") {
  auto s = make_army(2000, 128, 512);
  for (int f = 0; f < 60; ++f) {
    REQUIRE(s.frame().ok());
    REQUIRE(s.path_stats().pending <= 512);
  }
  REQUIRE(s.path_stats().requests_served > 0);
}
