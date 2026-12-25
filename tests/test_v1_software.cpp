// V1 software-first PROPOSED (wishlist §5/§8.1/§8.2, self-approval
// 2026-12-19): agent bridge + PSO cache + frame-graph lifetimes.
#include "catch_amalgamated.hpp"
#include <cmath>
#include "weftforge/framework/agent_bridge.h"
#include "weftforge/render/frame_graph_lifetime.h"
#include "weftforge/render/pso_cache.h"
using namespace wf::framework;
using namespace wf::render;
TEST_CASE("v1 agent observation sorted+capped, bad entity rejected", "[v1]") {
  auto o = make_observation(7, 0, 0, 0,
      {{2, "far", 30, 0, 0, 0, false}, {1, "near", 3, 4, 0, 0, true}}, 1);
  REQUIRE(o.ok()); REQUIRE(o.value().entities.size() == 1);
  REQUIRE(o.value().entities[0].id == 1);
  REQUIRE(o.value().entities[0].distance_m == 5.0);
  REQUIRE(!make_observation(0, 0, 0, 0, {{1, "", 0, 0, 0, 0, false}}).ok());
  REQUIRE(!make_observation(0, NAN, 0, 0, {}).ok());
}
TEST_CASE("v1 agent actions validated, queue bounded FIFO", "[v1]") {
  AgentActionQueue q(2);
  AgentAction w; w.kind = AgentActionKind::WalkTo; w.target_id = 9;
  AgentAction c; c.kind = AgentActionKind::SetClockTime; c.clock_hour = 18.5;
  AgentAction bad = c; bad.clock_hour = 24.0;
  REQUIRE(q.enqueue(w).ok()); REQUIRE(q.enqueue(c).ok());
  REQUIRE(!q.enqueue(w).ok());       // full
  REQUIRE(!bad.validate().ok());     // named reject
  AgentAction out; REQUIRE(q.dequeue(out)); REQUIRE(out.target_id == 9);
  REQUIRE(q.dequeue(out)); REQUIRE(out.clock_hour == 18.5);
  REQUIRE(!q.dequeue(out));
}
TEST_CASE("v1 determinism hook pause/step budget", "[v1]") {
  DeterminismHook h;
  REQUIRE(h.consume_frame());
  REQUIRE(!h.step_frames(3).ok());   // running
  h.pause(); REQUIRE(!h.consume_frame());
  REQUIRE(h.step_frames(2).ok());
  REQUIRE(h.consume_frame()); REQUIRE(h.consume_frame());
  REQUIRE(!h.consume_frame());
  h.resume(); REQUIRE(h.consume_frame());
  REQUIRE(h.frames_advanced() == 4);
}
TEST_CASE("v1 pso key deterministic, cache pack/unpack rejects", "[v1]") {
  REQUIRE(pso_key({1, 2, 3}) == pso_key({1, 2, 3}));
  REQUIRE(pso_key({1, 2, 3}) != pso_key({1, 2, 4}));
  std::uint8_t uuid[16] = {1, 2, 3}; std::uint8_t other[16] = {9};
  auto blob = pso_cache_pack(uuid, {10, 20, 30});
  auto ok = pso_cache_unpack(blob, uuid);
  REQUIRE(ok.ok()); REQUIRE(ok.value() == std::vector<std::uint8_t>{10, 20, 30});
  REQUIRE(!pso_cache_unpack(blob, other).ok());       // driver mismatch
  blob.back() ^= 0xFF;
  REQUIRE(!pso_cache_unpack(blob, uuid).ok());        // crc
  REQUIRE(!pso_cache_unpack({1, 2}, uuid).ok());      // truncated
}
TEST_CASE("v1 pso compile queue dedup + exactly-once transitions", "[v1]") {
  PsoCompileQueue q(2);
  REQUIRE(q.submit(11).value()); REQUIRE(!q.submit(11).value());
  REQUIRE(!q.finish(11, true).ok());                  // not compiling
  REQUIRE(q.begin(11).ok()); REQUIRE(!q.begin(11).ok());
  REQUIRE(q.finish(11, true).ok());
  REQUIRE(q.state(11) == PsoState::Ready);
  REQUIRE(q.submit(12).value()); REQUIRE(!q.submit(13).ok());  // full
}
TEST_CASE("v1 frame graph lifetimes + alias candidates", "[v1]") {
  std::vector<FgPassUse> p = {
      {"gbuffer", {}, {0, 1}}, {"lighting", {0, 1}, {2}},
      {"bloom", {2}, {3}}, {"composite", {2, 3}, {4}}};
  auto lt = fg_lifetimes(p, 5);
  REQUIRE(lt.ok());
  REQUIRE(lt.value()[0].first_use == 0); REQUIRE(lt.value()[0].last_use == 1);
  REQUIRE(lt.value()[2].last_use == 3);
  auto alias = fg_alias_candidates(lt.value());
  bool has03 = false;
  for (auto& pr : alias) if (pr.first == 0 && pr.second == 3) has03 = true;
  REQUIRE(has03);                                     // 0 dead before 3 born
  std::vector<FgPassUse> bad = {{"x", {0}, {1}}};
  REQUIRE(!fg_lifetimes(bad, 2).ok());                // read before write
  REQUIRE(fg_lifetimes(bad, 2, {0}).ok());            // declared external
}
