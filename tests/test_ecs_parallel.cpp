// ECS + deterministic parallel-for tests (2026-12-25).
// Software layer only; real game load / frame scheduling /
// renderer wiring NOT_VERIFIED. Thread use is small (<=4) and
// short; every parallel result is checked bitwise against the
// inline deterministic run.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <numeric>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "weftforge/core/parallel_for.h"
#include "weftforge/core/profiler_telemetry.h"
#include "weftforge/framework/ecs.h"

using namespace wf::ecs;

namespace {
struct Position { double x = 0, y = 0; };
struct Velocity { double x = 0, y = 0; };
struct Health { int hp = 100; };
struct Frozen {};  // tag component

World make_world() {
  World w;
  REQUIRE(w.register_component<Position>("Position").second == EcsError::None);
  REQUIRE(w.register_component<Velocity>("Velocity").second == EcsError::None);
  REQUIRE(w.register_component<Health>("Health").second == EcsError::None);
  REQUIRE(w.register_component<Frozen>("Frozen").second == EcsError::None);
  return w;
}

std::uint64_t bits(double d) {
  std::uint64_t u;
  std::memcpy(&u, &d, sizeof(u));
  return u;
}
}  // namespace

TEST_CASE("ecs registration and stale handles", "[ecs]") {
  World w = make_world();
  // Duplicate name / duplicate type are named, not silent.
  REQUIRE(w.register_component<Health>("Position").second ==
          EcsError::ComponentAlreadyRegistered);
  struct Other {};
  REQUIRE(w.register_component<Other>("Position").second ==
          EcsError::DuplicateComponentName);
  REQUIRE(w.register_component<Other>("").second == EcsError::InvalidName);
  REQUIRE(w.component_id("Position") == w.component_id<Position>());
  REQUIRE(w.component_id("Nope") == kInvalidComponent);

  Entity a = w.create();
  Entity b = w.create();
  REQUIRE(a != b);
  REQUIRE(w.emplace<Position>(a, Position{1, 2}) == EcsError::None);
  REQUIRE(w.emplace<Position>(a, Position{3, 4}) ==
          EcsError::ComponentAlreadyPresent);
  REQUIRE(w.get<Position>(a)->x == 1);
  REQUIRE(w.get<Velocity>(a) == nullptr);
  REQUIRE(w.remove<Velocity>(a) == EcsError::ComponentMissing);
  struct Unregistered { int v; };
  REQUIRE(w.emplace<Unregistered>(a, Unregistered{1}) ==
          EcsError::UnregisteredComponent);

  // Destroy + recycle: old handle is stale everywhere.
  REQUIRE(w.destroy(a) == EcsError::None);
  REQUIRE(w.destroy(a) == EcsError::StaleEntity);
  Entity c = w.create();
  REQUIRE(c.index == a.index);            // slot recycled
  REQUIRE(c.generation != a.generation);  // but handle differs
  REQUIRE(!w.alive(a));
  REQUIRE(w.get<Position>(a) == nullptr);
  REQUIRE(w.emplace<Position>(a, Position{}) == EcsError::StaleEntity);
  REQUIRE(w.alive(b));
  REQUIRE(w.alive_count() == 2);
  // Removal was logged with component + tick.
  REQUIRE(w.removed_log().size() == 1);
  REQUIRE(w.removed_log()[0].entity == a);
  REQUIRE(w.removed_log()[0].component == w.component_id<Position>());
}

TEST_CASE("ecs query with without optional stable order", "[ecs]") {
  World w = make_world();
  std::vector<Entity> es;
  for (int i = 0; i < 10; ++i) {
    Entity e = w.create();
    es.push_back(e);
    REQUIRE(w.emplace<Position>(e, Position{double(i), 0}) == EcsError::None);
    if (i % 2 == 0)
      REQUIRE(w.emplace<Velocity>(e, Velocity{1, 0}) == EcsError::None);
    if (i % 3 == 0)
      REQUIRE(w.emplace<Frozen>(e, Frozen{}) == EcsError::None);
    if (i % 5 == 0)
      REQUIRE(w.emplace<Health>(e, Health{i}) == EcsError::None);
  }
  QuerySpec spec;
  spec.with = {w.component_id<Position>(), w.component_id<Velocity>()};
  spec.without = {w.component_id<Frozen>()};
  spec.optional = {w.component_id<Health>()};
  QueryResult r = w.query(spec);
  REQUIRE(r.error == EcsError::None);
  // even i, not divisible by 3: 2,4,8 (0,6 frozen)
  REQUIRE(r.entities.size() == 3);
  REQUIRE(r.entities[0] == es[2]);
  REQUIRE(r.entities[1] == es[4]);
  REQUIRE(r.entities[2] == es[8]);

  // Destroying a middle entity (swap-remove in storage) must not
  // disturb query order.
  REQUIRE(w.destroy(es[4]) == EcsError::None);
  r = w.query(spec);
  REQUIRE(r.entities.size() == 2);
  REQUIRE(r.entities[0] == es[2]);
  REQUIRE(r.entities[1] == es[8]);

  // Empty with = all alive; unknown ids are named errors.
  QueryResult all = w.query(QuerySpec{});
  REQUIRE(all.entities.size() == 9);
  QuerySpec bad;
  bad.with = {9999};
  REQUIRE(w.query(bad).error == EcsError::UnknownComponentId);
  bad = QuerySpec{};
  bad.optional = {9999};
  REQUIRE(w.query(bad).error == EcsError::UnknownComponentId);
}

TEST_CASE("ecs change detection ticks", "[ecs]") {
  World w = make_world();
  Entity a = w.create();
  Entity b = w.create();
  REQUIRE(w.emplace<Position>(a, Position{0, 0}) == EcsError::None);  // tick 0
  const std::uint64_t t0 = w.tick();
  w.advance_tick();
  REQUIRE(w.emplace<Position>(b, Position{1, 1}) == EcsError::None);  // tick 1
  REQUIRE(w.added_since<Position>(t0).size() == 1);
  REQUIRE(w.added_since<Position>(t0)[0] == b);
  REQUIRE(w.changed_since<Position>(t0).size() == 1);  // add counts

  w.advance_tick();
  w.get<Position>(a)->x = 5;  // raw mutation does not auto-mark
  REQUIRE(w.changed_since<Position>(t0 + 1).empty());
  REQUIRE(w.mark_changed<Position>(a) == EcsError::None);
  auto changed = w.changed_since<Position>(t0 + 1);
  REQUIRE(changed.size() == 1);
  REQUIRE(changed[0] == a);
  REQUIRE(w.mark_changed<Velocity>(a) == EcsError::ComponentMissing);

  // Upsert overwrite marks changed; remove logs.
  w.advance_tick();
  REQUIRE(w.upsert<Position>(b, Position{2, 2}) == EcsError::None);
  REQUIRE(w.changed_since<Position>(t0 + 2).size() == 1);
  REQUIRE(w.remove<Position>(b) == EcsError::None);
  REQUIRE(w.removed_log().back().entity == b);
  REQUIRE(w.removed_log().back().tick == w.tick());
  w.clear_removed_log();
  REQUIRE(w.removed_log().empty());
}

TEST_CASE("ecs command buffer defers structural change", "[ecs]") {
  World w = make_world();
  std::vector<Entity> es;
  for (int i = 0; i < 6; ++i) {
    Entity e = w.create();
    es.push_back(e);
    REQUIRE(w.emplace<Position>(e, Position{double(i), 0}) == EcsError::None);
    REQUIRE(w.emplace<Health>(e, Health{i * 10}) == EcsError::None);
  }
  CommandBuffer cmds;
  Entity spawned = kNullEntity;
  // Iterate a query and record changes; world must not change
  // until apply().
  QuerySpec spec;
  spec.with = {w.component_id<Position>()};
  for (Entity e : w.query(spec).entities) {
    if (w.get<Health>(e)->hp < 20) cmds.defer_destroy(e);
    if (w.get<Health>(e)->hp == 50) cmds.defer_remove<Health>(e);
  }
  cmds.defer_spawn([&](World& world, Entity e) {
    spawned = e;
    world.emplace<Position>(e, Position{99, 99});
  });
  cmds.defer_destroy(es[0]);  // double destroy -> named error at apply
  REQUIRE(w.alive_count() == 6);
  REQUIRE(cmds.pending() == 5);

  auto result = cmds.apply(w);
  REQUIRE(result.applied == 4);
  REQUIRE(result.errors.size() == 1);
  REQUIRE(result.errors[0].second == EcsError::StaleEntity);
  REQUIRE(cmds.pending() == 0);
  REQUIRE(!w.alive(es[0]));
  REQUIRE(!w.alive(es[1]));
  REQUIRE(w.alive(es[5]));
  REQUIRE(!w.has<Health>(es[5]));
  REQUIRE(spawned.valid());
  REQUIRE(w.get<Position>(spawned)->x == 99);
  REQUIRE(w.alive_count() == 5);
}

TEST_CASE("ecs hierarchy cycle rejection and subtree destroy", "[ecs]") {
  World w = make_world();
  Entity root = w.create();
  Entity mid = w.create();
  Entity leaf1 = w.create();
  Entity leaf2 = w.create();
  Entity other = w.create();
  REQUIRE(w.set_parent(mid, root) == EcsError::None);
  REQUIRE(w.set_parent(leaf1, mid) == EcsError::None);
  REQUIRE(w.set_parent(leaf2, mid) == EcsError::None);
  REQUIRE(w.set_parent(root, leaf1) == EcsError::HierarchyCycle);
  REQUIRE(w.set_parent(root, root) == EcsError::HierarchyCycle);
  REQUIRE(w.parent_of(leaf1) == mid);
  auto kids = w.children_of(mid);
  REQUIRE(kids.size() == 2);
  REQUIRE(kids[0] == leaf1);
  REQUIRE(kids[1] == leaf2);
  auto desc = w.descendants_of(root);
  REQUIRE(desc.size() == 3);
  REQUIRE(desc[0] == mid);

  auto destroyed = w.destroy_subtree(root);
  REQUIRE(destroyed.size() == 4);
  REQUIRE(destroyed.back() == root);  // root last
  REQUIRE(!w.alive(leaf1));
  REQUIRE(w.alive(other));
  REQUIRE(w.destroy_subtree(root).empty());  // stale root: no-op
}

TEST_CASE("ecs system schedule conflict staging", "[ecs]") {
  World w = make_world();
  const ComponentId pos = w.component_id<Position>();
  const ComponentId vel = w.component_id<Velocity>();
  const ComponentId hp = w.component_id<Health>();

  ScheduleBuilder builder;
  REQUIRE(builder.add_system({"integrate", {vel}, {pos}, {}}) ==
          EcsError::None);
  REQUIRE(builder.add_system({"damage", {}, {hp}, {}}) == EcsError::None);
  // Reads pos (conflicts with integrate's write) and writes vel.
  REQUIRE(builder.add_system({"ai", {pos, hp}, {vel}, {}}) ==
          EcsError::None);
  // Read-only observer: conflicts with writers of pos/hp only.
  REQUIRE(builder.add_system({"render", {pos, hp}, {}, {"damage"}}) ==
          EcsError::None);
  REQUIRE(builder.add_system({"ai", {}, {}, {}}) ==
          EcsError::DuplicateSystemName);

  ScheduleResult sched = builder.build();
  REQUIRE(sched.error == EcsError::None);
  REQUIRE(!sched.conflicts.empty());
  bool saw_integrate_ai_pos = false;
  for (const auto& c : sched.conflicts) {
    if (c.component == pos &&
        ((c.first == "integrate" && c.second == "ai") ||
         (c.first == "ai" && c.second == "integrate")))
      saw_integrate_ai_pos = true;
  }
  REQUIRE(saw_integrate_ai_pos);

  auto stage_of = [&](const std::string& name) {
    for (std::size_t s = 0; s < sched.stages.size(); ++s)
      for (const auto& n : sched.stages[s])
        if (n == name) return static_cast<int>(s);
    return -1;
  };
  // No conflicting pair shares a stage; `after` is respected.
  REQUIRE(stage_of("integrate") != stage_of("ai"));
  REQUIRE(stage_of("damage") < stage_of("render"));
  REQUIRE(stage_of("damage") != stage_of("ai"));     // hp write vs read
  REQUIRE(stage_of("integrate") == 0);
  REQUIRE(stage_of("damage") == 0);  // independent of integrate

  ScheduleBuilder cyclic;
  REQUIRE(cyclic.add_system({"a", {}, {}, {"b"}}) == EcsError::None);
  REQUIRE(cyclic.add_system({"b", {}, {}, {"a"}}) == EcsError::None);
  REQUIRE(cyclic.build().error == EcsError::CyclicSystemDependency);

  ScheduleBuilder unknown;
  REQUIRE(unknown.add_system({"a", {}, {}, {"ghost"}}) == EcsError::None);
  REQUIRE(unknown.build().error == EcsError::UnknownSystemDependency);
}

TEST_CASE("parallel_for transform bitwise across thread counts",
          "[parallel]") {
  const std::size_t n = 100000;
  std::vector<double> base(n);
  for (std::size_t i = 0; i < n; ++i)
    base[i] = std::sin(double(i) * 0.001) * 100.0 + double(i % 7);

  auto run = [&](unsigned threads) {
    std::vector<double> data = base;
    wf::parallel::Options opts;
    opts.threads = threads;
    opts.chunk_size = 4096;
    auto result = wf::parallel::parallel_for(
        n,
        [&](std::size_t begin, std::size_t end,
            const wf::parallel::CancelToken&) {
          for (std::size_t i = begin; i < end; ++i)
            data[i] = data[i] * 1.0000001 + std::sqrt(std::fabs(data[i]));
        },
        opts);
    REQUIRE(result.ok());
    REQUIRE(result.chunks_completed == result.chunks_total);
    return data;
  };
  std::vector<double> inline_run = run(1);
  for (unsigned threads : {2u, 3u, 4u}) {
    std::vector<double> parallel_run = run(threads);
    REQUIRE(parallel_run.size() == inline_run.size());
    for (std::size_t i = 0; i < n; ++i)
      REQUIRE(bits(parallel_run[i]) == bits(inline_run[i]));
  }
}

TEST_CASE("parallel_reduce float sum bitwise across thread counts",
          "[parallel]") {
  const std::size_t n = 200000;
  std::vector<double> data(n);
  for (std::size_t i = 0; i < n; ++i)
    data[i] = ((i * 2654435761u) % 1000) / 7.0 - 71.0;  // ragged values

  auto run = [&](unsigned threads) {
    wf::parallel::Options opts;
    opts.threads = threads;
    opts.chunk_size = 8192;
    auto r = wf::parallel::parallel_reduce<double>(
        n, 0.0,
        [&](std::size_t begin, std::size_t end) {
          double s = 0;
          for (std::size_t i = begin; i < end; ++i) s += data[i];
          return s;
        },
        [](const double& a, const double& b) { return a + b; }, opts);
    REQUIRE(r.ok);
    return r.value;
  };
  const double reference = run(1);
  for (unsigned threads : {2u, 4u, 0u})  // 0 = auto
    REQUIRE(bits(run(threads)) == bits(reference));

  // Integer reduce matches the plain serial sum exactly.
  wf::parallel::Options opts;
  opts.threads = 4;
  opts.chunk_size = 1000;
  auto ints = wf::parallel::parallel_reduce<long long>(
      50000, 0,
      [](std::size_t begin, std::size_t end) {
        long long s = 0;
        for (std::size_t i = begin; i < end; ++i) s += static_cast<long long>(i);
        return s;
      },
      [](const long long& a, const long long& b) { return a + b; }, opts);
  REQUIRE(ints.ok);
  REQUIRE(ints.value == 49999LL * 50000LL / 2);
}

TEST_CASE("parallel cancellation and exception capture", "[parallel]") {
  // Pre-cancelled: no chunk runs, queue is clean afterwards.
  wf::parallel::CancelToken token;
  token.cancel();
  std::atomic<int> ran{0};
  wf::parallel::Options opts;
  opts.threads = 4;
  opts.chunk_size = 100;
  opts.token = &token;
  auto cancelled = wf::parallel::parallel_for(
      10000,
      [&](std::size_t, std::size_t, const wf::parallel::CancelToken&) {
        ran.fetch_add(1);
      },
      opts);
  REQUIRE(cancelled.cancelled);
  REQUIRE(cancelled.chunks_completed == 0);
  REQUIRE(ran.load() == 0);

  // Cancel from inside after the first chunk (inline = exact).
  wf::parallel::CancelToken token2;
  wf::parallel::Options inline_opts;
  inline_opts.threads = 1;
  inline_opts.chunk_size = 100;
  inline_opts.token = &token2;
  int chunks_seen = 0;
  auto mid = wf::parallel::parallel_for(
      10000,
      [&](std::size_t, std::size_t, const wf::parallel::CancelToken&) {
        if (++chunks_seen == 3) token2.cancel();
      },
      inline_opts);
  REQUIRE(mid.cancelled);
  REQUIRE(mid.chunks_completed == 3);
  REQUIRE(mid.chunks_total == 100);

  // Exceptions: lowest throwing chunk reported, others complete,
  // workers survive (a follow-up call works).
  wf::parallel::Options ex_opts;
  ex_opts.threads = 4;
  ex_opts.chunk_size = 100;
  std::atomic<int> done{0};
  auto ex = wf::parallel::parallel_for(
      1000,
      [&](std::size_t begin, std::size_t,
          const wf::parallel::CancelToken&) {
        if (begin == 200) throw std::runtime_error("chunk two boom");
        if (begin == 500) throw std::runtime_error("chunk five boom");
        done.fetch_add(1);
      },
      ex_opts);
  REQUIRE(!ex.ok());
  REQUIRE(ex.error_chunk == 2);
  REQUIRE(ex.error == "chunk two boom");
  REQUIRE(ex.chunks_completed == 8);
  REQUIRE(done.load() == 8);

  auto after = wf::parallel::parallel_for(
      100, [](std::size_t, std::size_t, const wf::parallel::CancelToken&) {},
      ex_opts);
  REQUIRE(after.ok());

  // Empty range is a clean no-op.
  auto empty = wf::parallel::parallel_for(
      0, [](std::size_t, std::size_t, const wf::parallel::CancelToken&) {},
      ex_opts);
  REQUIRE(empty.ok());
  REQUIRE(empty.chunks_total == 0);
}

TEST_CASE("parallel profiler zone hook and chunk timings", "[parallel]") {
  // Hook fires begin/end on the calling thread, bound here to
  // the real FrameProfiler (single-threaded by design).
  wf::diag::FrameProfiler profiler;
  profiler.set_manual_time_us(0);
  REQUIRE(profiler.begin_frame() == wf::diag::ProfilerError::None);
  std::vector<std::string> events;
  wf::parallel::Options opts;
  opts.threads = 4;
  opts.chunk_size = 500;
  opts.zone_name = "ecs_integrate";
  opts.zone_hook = [&](const char* name, bool begin) {
    events.push_back(std::string(begin ? "begin:" : "end:") + name);
    if (begin) {
      REQUIRE(profiler.begin_scope(name) == wf::diag::ProfilerError::None);
    } else {
      profiler.advance_manual_us(250);
      REQUIRE(profiler.end_scope() == wf::diag::ProfilerError::None);
    }
  };
  auto result = wf::parallel::parallel_for(
      10000,
      [](std::size_t begin, std::size_t end,
         const wf::parallel::CancelToken&) {
        volatile double sink = 0;
        for (std::size_t i = begin; i < end; ++i) sink += double(i);
        (void)sink;
      },
      opts);
  REQUIRE(result.ok());
  REQUIRE(events.size() == 2);
  REQUIRE(events[0] == "begin:ecs_integrate");
  REQUIRE(events[1] == "end:ecs_integrate");
  REQUIRE(result.chunk_ms.size() == result.chunks_total);
  for (double ms : result.chunk_ms) REQUIRE(ms >= 0.0);
  REQUIRE(profiler.end_frame() == wf::diag::ProfilerError::None);
}

TEST_CASE("ecs query feeding parallel integration is deterministic",
          "[ecs][parallel]") {
  auto build_and_run = [&](unsigned threads) {
    World w = make_world();
    for (int i = 0; i < 5000; ++i) {
      Entity e = w.create();
      w.emplace<Position>(e, Position{double(i), double(i % 13)});
      if (i % 2 == 0) w.emplace<Velocity>(e, Velocity{0.5, -0.25});
      if (i % 7 == 0) w.emplace<Frozen>(e, Frozen{});
    }
    QuerySpec spec;
    spec.with = {w.component_id<Position>(), w.component_id<Velocity>()};
    spec.without = {w.component_id<Frozen>()};
    std::vector<Entity> movers = w.query(spec).entities;
    wf::parallel::Options opts;
    opts.threads = threads;
    opts.chunk_size = 256;
    auto result = wf::parallel::parallel_for(
        movers.size(),
        [&](std::size_t begin, std::size_t end,
            const wf::parallel::CancelToken&) {
          for (std::size_t i = begin; i < end; ++i) {
            // Distinct entities per chunk: no shared writes.
            Position* p = w.get<Position>(movers[i]);
            const Velocity* v = w.get<Velocity>(movers[i]);
            p->x += v->x;
            p->y += v->y;
          }
        },
        opts);
    REQUIRE(result.ok());
    double checksum = 0;
    for (Entity e : movers) checksum += w.get<Position>(e)->x;
    return checksum;
  };
  REQUIRE(bits(build_and_run(4)) == bits(build_and_run(1)));
}
