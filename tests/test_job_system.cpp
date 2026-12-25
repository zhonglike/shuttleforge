#include <atomic>
#include <chrono>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/core/job_system.h"

namespace {

struct OrderLog {
  std::mutex mutex;
  std::vector<std::string> entries;
  void add(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex);
    entries.push_back(name);
  }
};

}  // namespace

TEST_CASE("job runs and wait reports success", "[unit]") {
  wf::JobSystem jobs(2);
  jobs.start();
  std::atomic<bool> ran{false};
  auto handle = jobs.submit([&ran](wf::JobContext&) { ran.store(true); });
  REQUIRE(handle.ok());
  auto result = jobs.wait(handle.value(), 5.0);
  REQUIRE(result.ok());
  REQUIRE(result.value().succeeded);
  REQUIRE(ran.load());
  jobs.stop();
}

TEST_CASE("job dependencies execute in order", "[unit]") {
  wf::JobSystem jobs(4);
  jobs.start();
  OrderLog log;
  auto a = jobs.submit([&log](wf::JobContext&) { log.add("A"); });
  auto b = jobs.submit([&log](wf::JobContext&) { log.add("B"); }, wf::JobPriority::Normal,
                       {a.value()});
  auto c = jobs.submit([&log](wf::JobContext&) { log.add("C"); }, wf::JobPriority::Normal,
                       {b.value()});
  REQUIRE(jobs.wait(c.value(), 5.0).value().succeeded);
  REQUIRE(log.entries == std::vector<std::string>{"A", "B", "C"});
  jobs.stop();
}

TEST_CASE("job diamond dependencies complete exactly once", "[unit]") {
  wf::JobSystem jobs(4);
  jobs.start();
  std::atomic<int> counts[4];
  for (auto& count : counts) {
    count.store(0);
  }
  auto a = jobs.submit([&counts](wf::JobContext&) { counts[0].fetch_add(1); });
  auto b = jobs.submit([&counts](wf::JobContext&) { counts[1].fetch_add(1); },
                       wf::JobPriority::Normal, {a.value()});
  auto c = jobs.submit([&counts](wf::JobContext&) { counts[2].fetch_add(1); },
                       wf::JobPriority::Normal, {a.value()});
  auto d = jobs.submit([&counts](wf::JobContext&) { counts[3].fetch_add(1); },
                       wf::JobPriority::Normal, {b.value(), c.value()});
  REQUIRE(jobs.wait(d.value(), 5.0).value().succeeded);
  for (auto& count : counts) {
    REQUIRE(count.load() == 1);
  }
  jobs.stop();
}

TEST_CASE("job exception is captured and dependents fail", "[unit][fault]") {
  wf::JobSystem jobs(2);
  jobs.start();
  auto bad = jobs.submit([](wf::JobContext&) { throw std::runtime_error("boom42"); });
  std::atomic<bool> dependent_ran{false};
  auto dependent = jobs.submit([&dependent_ran](wf::JobContext&) { dependent_ran.store(true); },
                               wf::JobPriority::Normal, {bad.value()});
  auto bad_result = jobs.wait(bad.value(), 5.0);
  REQUIRE(bad_result.ok());
  REQUIRE_FALSE(bad_result.value().succeeded);
  REQUIRE(bad_result.value().error_message.find("boom42") != std::string::npos);

  auto dep_result = jobs.wait(dependent.value(), 5.0);
  REQUIRE(dep_result.ok());
  REQUIRE_FALSE(dep_result.value().succeeded);
  REQUIRE(dep_result.value().error_message.find("dependency") != std::string::npos);
  REQUIRE_FALSE(dependent_ran.load());
  REQUIRE(jobs.failed_count() == 2);
  jobs.stop();
}

TEST_CASE("job cancel pending prevents execution", "[unit][fault]") {
  wf::JobSystem jobs(1);
  jobs.start();
  std::atomic<bool> release{false};
  auto gate = jobs.submit([&release](wf::JobContext&) {
    while (!release.load()) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
  });
  std::atomic<bool> victim_ran{false};
  auto victim = jobs.submit([&victim_ran](wf::JobContext&) { victim_ran.store(true); });
  REQUIRE(jobs.cancel(victim.value()));
  release.store(true);
  REQUIRE(jobs.wait(gate.value(), 5.0).value().succeeded);
  auto victim_result = jobs.wait(victim.value(), 5.0);
  REQUIRE(victim_result.ok());
  REQUIRE(victim_result.value().cancelled);
  REQUIRE_FALSE(victim_ran.load());
  jobs.stop();
}

TEST_CASE("job cooperative cancel is observed by running job", "[unit]") {
  wf::JobSystem jobs(1);
  jobs.start();
  std::atomic<bool> observed{false};
  std::atomic<bool> started{false};
  auto handle = jobs.submit([&observed, &started](wf::JobContext& ctx) {
    started.store(true);
    for (int i = 0; i < 10000; ++i) {
      if (ctx.cancel_requested()) {
        observed.store(true);
        return;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
  });
  // WORLD-B-A01: wait for the job to actually start (bounded)
  // instead of assuming a fixed sleep is enough under host load;
  // cancelling a still-pending job yields cancelled, not the
  // cooperative-observation path this test exercises.
  bool started_in_time = false;
  const auto started_deadline =
      std::chrono::steady_clock::now() + std::chrono::seconds(30);
  while (!started.load() &&
         std::chrono::steady_clock::now() < started_deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  started_in_time = started.load();
  REQUIRE(started_in_time);
  REQUIRE(jobs.cancel(handle.value()));
  auto result = jobs.wait(handle.value(), 5.0);
  REQUIRE(result.ok());
  REQUIRE(result.value().succeeded);
  REQUIRE(observed.load());
  jobs.stop();
}

TEST_CASE("job priority runs high before low", "[unit]") {
  wf::JobSystem jobs(1);
  jobs.start();
  std::atomic<bool> release{false};
  auto gate = jobs.submit([&release](wf::JobContext&) {
    while (!release.load()) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
  });
  OrderLog log;
  auto low = jobs.submit([&log](wf::JobContext&) { log.add("low"); }, wf::JobPriority::Low);
  auto high = jobs.submit([&log](wf::JobContext&) { log.add("high"); }, wf::JobPriority::High);
  release.store(true);
  REQUIRE(jobs.wait(high.value(), 5.0).value().succeeded);
  REQUIRE(jobs.wait(low.value(), 5.0).value().succeeded);
  REQUIRE(jobs.wait(gate.value(), 5.0).value().succeeded);
  REQUIRE(log.entries == std::vector<std::string>{"high", "low"});
  jobs.stop();
}

TEST_CASE("job submit after stop returns shutdown error", "[unit][fault]") {
  wf::JobSystem jobs(1);
  jobs.start();
  jobs.stop();
  auto submitted = jobs.submit([](wf::JobContext&) {});
  REQUIRE_FALSE(submitted.ok());
  REQUIRE(submitted.error().code == wf::ErrorCode::ShutDown);

  wf::JobSystem never_started(1);
  auto submitted2 = never_started.submit([](wf::JobContext&) {});
  REQUIRE_FALSE(submitted2.ok());
  REQUIRE(submitted2.error().code == wf::ErrorCode::ShutDown);
}

TEST_CASE("job wait timeout and unknown handle", "[unit][fault]") {
  wf::JobSystem jobs(1);
  jobs.start();
  auto slow = jobs.submit([](wf::JobContext&) {
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
  });
  auto timed_out = jobs.wait(slow.value(), 0.01);
  REQUIRE_FALSE(timed_out.ok());
  REQUIRE(timed_out.error().code == wf::ErrorCode::Timeout);
  REQUIRE(jobs.wait(slow.value(), 5.0).value().succeeded);

  auto unknown = jobs.wait(wf::JobHandle{999999}, 0.1);
  REQUIRE_FALSE(unknown.ok());
  REQUIRE(unknown.error().code == wf::ErrorCode::NotFound);
  jobs.stop();
}

TEST_CASE("job system stress: DAG executes every job exactly once", "[stress]") {
  wf::JobSystem jobs(4);
  jobs.start();
  constexpr int kChain = 500;
  constexpr int kIndependent = 2000;
  std::vector<std::atomic<int>> counts(kChain + kIndependent);
  for (auto& count : counts) {
    count.store(0);
  }
  std::vector<wf::JobHandle> handles;
  wf::JobHandle previous{};
  for (int i = 0; i < kChain; ++i) {
    std::vector<wf::JobHandle> deps;
    if (previous.valid()) {
      deps.push_back(previous);
    }
    auto submitted = jobs.submit([&counts, i](wf::JobContext&) { counts[i].fetch_add(1); },
                                 wf::JobPriority::Normal, deps);
    REQUIRE(submitted.ok());
    previous = submitted.value();
    handles.push_back(previous);
  }
  // Concurrent submitters add independent jobs.
  std::vector<std::thread> submitters;
  for (int t = 0; t < 4; ++t) {
    submitters.emplace_back([&jobs, &counts, t]() {
      for (int i = 0; i < kIndependent / 4; ++i) {
        const int index = kChain + t * (kIndependent / 4) + i;
        (void)jobs.submit([&counts, index](wf::JobContext&) { counts[index].fetch_add(1); });
      }
    });
  }
  for (auto& thread : submitters) {
    thread.join();
  }
  REQUIRE(jobs.wait_idle(30.0).ok());
  for (auto& count : counts) {
    REQUIRE(count.load() == 1);
  }
  REQUIRE(jobs.completed_count() == static_cast<std::size_t>(kChain + kIndependent));
  REQUIRE(jobs.failed_count() == 0);
  jobs.stop();
}

TEST_CASE("job records recycle after wait and dependents finish", "[unit]") {
  wf::JobSystem jobs(2);
  jobs.start();
  auto a = jobs.submit([](wf::JobContext&) {});
  REQUIRE(a.ok());
  auto b = jobs.submit([](wf::JobContext&) {}, wf::JobPriority::Normal, {a.value()});
  REQUIRE(b.ok());
  REQUIRE(jobs.wait(b.value(), 5.0).value().succeeded);
  // b waited; a is unconsumed (not waited/released) -> only b is eligible.
  REQUIRE(jobs.prune_completed() == 1);
  REQUIRE(jobs.record_count() == 1);
  REQUIRE(jobs.wait(a.value(), 5.0).value().succeeded);
  REQUIRE(jobs.prune_completed() == 1);
  REQUIRE(jobs.record_count() == 0);
  // Stale handle is identifiable as recycled, distinct from unknown ids.
  auto stale = jobs.wait(b.value(), 1.0);
  REQUIRE(!stale.ok());
  REQUIRE(stale.error().message.find("recycled") != std::string::npos);
  auto unknown = jobs.wait(wf::JobHandle{999999}, 1.0);
  REQUIRE(!unknown.ok());
  REQUIRE(unknown.error().message.find("unknown") != std::string::npos);
  jobs.stop();
}

TEST_CASE("job record recycling protects non-terminal dependents", "[unit]") {
  wf::JobSystem jobs(1);
  jobs.start();
  std::atomic<bool> gate{false};
  auto blocker = jobs.submit([&gate](wf::JobContext&) {
    while (!gate.load()) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
  });
  REQUIRE(blocker.ok());
  auto dependent = jobs.submit([](wf::JobContext&) {}, wf::JobPriority::Normal, {blocker.value()});
  REQUIRE(dependent.ok());
  REQUIRE(jobs.release(blocker.value()));
  // blocker is running (not terminal) and dependent pending: nothing prunes.
  REQUIRE(jobs.prune_completed() == 0);
  gate.store(true);
  REQUIRE(jobs.wait(dependent.value(), 5.0).value().succeeded);
  REQUIRE(jobs.prune_completed() == 2);
  jobs.stop();
}

TEST_CASE("job records stay bounded over long runs with max_records", "[stress]") {
  wf::JobSystem jobs(4);
  jobs.start();
  jobs.set_max_records(64);
  constexpr int kTotal = 20000;
  std::atomic<int> ran{0};
  for (int i = 0; i < kTotal; ++i) {
    auto handle = jobs.submit([&ran](wf::JobContext&) { ran.fetch_add(1); });
    REQUIRE(handle.ok());
    auto result = jobs.wait(handle.value(), 10.0);
    REQUIRE(result.ok());
    REQUIRE(result.value().succeeded);
  }
  REQUIRE(ran.load() == kTotal);
  REQUIRE(jobs.completed_count() == static_cast<std::size_t>(kTotal));
  REQUIRE(jobs.record_count() <= 64);
  REQUIRE(jobs.pruned_count() > 0);
  jobs.stop();
}
