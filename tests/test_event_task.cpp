#include <atomic>
#include <chrono>
#include <stdexcept>
#include <thread>

#include "catch_amalgamated.hpp"
#include "weftforge/core/event_bus.h"
#include "weftforge/core/task_scheduler.h"

TEST_CASE("event bus publish and unsubscribe", "[unit]") {
  wf::EventBus bus;
  std::atomic<int> received{0};
  const auto sub = bus.subscribe("test.event",
                                 [&received](const std::string&, const std::string& payload) {
                                   if (payload == "ping") {
                                     received.fetch_add(1);
                                   }
                                 });
  REQUIRE(bus.subscriber_count("test.event") == 1);
  REQUIRE(bus.publish("test.event", "ping") == 1);
  REQUIRE(received.load() == 1);
  REQUIRE(bus.publish("test.other", "ping") == 0);
  REQUIRE(bus.unsubscribe(sub));
  REQUIRE(bus.publish("test.event", "ping") == 0);
  REQUIRE(received.load() == 1);
  REQUIRE_FALSE(bus.unsubscribe(sub));
}

TEST_CASE("event bus handler exception is isolated", "[unit][fault]") {
  wf::EventBus bus;
  std::atomic<int> good_calls{0};
  bus.subscribe("boom", [](const std::string&, const std::string&) {
    throw std::runtime_error("handler failure");
  });
  bus.subscribe("boom", [&good_calls](const std::string&, const std::string&) {
    good_calls.fetch_add(1);
  });
  REQUIRE(bus.publish("boom", "") == 1);
  REQUIRE(good_calls.load() == 1);
}

TEST_CASE("task scheduler parallel sum", "[unit]") {
  wf::TaskScheduler scheduler(4);
  scheduler.start();
  REQUIRE(scheduler.running());
  REQUIRE(scheduler.worker_count() == 4);
  REQUIRE(scheduler.accepts_tasks());

  std::vector<std::future<std::int64_t>> futures;
  for (int chunk = 0; chunk < 4; ++chunk) {
    futures.push_back(scheduler.submit([chunk]() {
      std::int64_t sum = 0;
      for (std::int64_t n = chunk * 250 + 1; n <= (chunk + 1) * 250; ++n) {
        sum += n;
      }
      return sum;
    }));
  }
  std::int64_t total = 0;
  for (auto& future : futures) {
    total += future.get();
  }
  REQUIRE(total == 500500);
  REQUIRE(scheduler.wait_idle(5.0).ok());
  REQUIRE(scheduler.pending_count() == 0);
  scheduler.stop();
  REQUIRE_FALSE(scheduler.running());
}

TEST_CASE("task scheduler wait idle times out then succeeds", "[unit][fault]") {
  wf::TaskScheduler scheduler(1);
  scheduler.start();
  auto slow = scheduler.submit([]() {
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    return 7;
  });
  auto timed_out = scheduler.wait_idle(0.01);
  REQUIRE_FALSE(timed_out.ok());
  REQUIRE(timed_out.error().code == wf::ErrorCode::Timeout);
  REQUIRE(slow.get() == 7);
  REQUIRE(scheduler.wait_idle(5.0).ok());
  scheduler.stop();
}

TEST_CASE("task scheduler submit after stop is defined behavior", "[unit][fault]") {
  wf::TaskScheduler scheduler(2);
  scheduler.start();
  scheduler.stop();
  REQUIRE_FALSE(scheduler.accepts_tasks());
  auto future = scheduler.submit([]() { return 1; });
  REQUIRE_THROWS_AS(future.get(), std::runtime_error);

  wf::TaskScheduler never_started(1);
  auto future2 = never_started.submit([]() { return 2; });
  REQUIRE_THROWS_AS(future2.get(), std::runtime_error);
}
