// Resource manager data-layer tests (2026-12-25).
// In-memory injected loader only: no real file IO, no worker
// threads, no RHI/GPU upload. Real GPU NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "weftforge/assets/resource_manager.h"

using namespace wf::assets;

namespace {

// Deterministic in-memory source: id -> (version -> bytes or error).
struct FakeSource {
  std::map<std::string, std::vector<std::uint8_t>> bytes;
  std::map<std::string, std::string> errors;
  std::vector<std::string> load_order;
  LoaderFn loader() {
    return [this](const std::string& id, std::uint32_t version) {
      load_order.push_back(id + "@" + std::to_string(version));
      auto e = errors.find(id);
      if (e != errors.end()) return LoadOutcome::failure(e->second);
      auto b = bytes.find(id);
      if (b == bytes.end()) return LoadOutcome::failure("not_found:" + id);
      std::vector<std::uint8_t> out = b->second;
      out.push_back(static_cast<std::uint8_t>(version));  // version tag
      return LoadOutcome::success(std::move(out));
    };
  }
};

std::vector<std::uint8_t> blob(std::size_t n, std::uint8_t fill) {
  return std::vector<std::uint8_t>(n, fill);
}

void drain(ResourceManager& rm) {
  for (int i = 0; i < 64; ++i) {
    const std::size_t pumped = rm.pump_loads(64);
    const std::size_t done = rm.finalize(64);
    if (pumped == 0 && done == 0) break;
  }
}

}  // namespace

TEST_CASE("resource lifecycle refcount delayed unload weak expiry",
          "[resource]") {
  FakeSource src;
  src.bytes["tex/hero"] = blob(100, 0xAB);
  ResourceManager rm;
  rm.set_loader(src.loader());
  rm.set_cache_budget(0);  // zero-ref bytes evict immediately (queued)
  REQUIRE(rm.register_resource("tex/hero").ok());

  auto h = rm.acquire("tex/hero");
  REQUIRE(h.ok());
  REQUIRE(rm.state_of(*h.value).value == ResourceState::Loading);
  REQUIRE(rm.get(*h.value).error == ResourceError::NotReady);
  drain(rm);
  REQUIRE(rm.state_of(*h.value).value == ResourceState::Ready);
  auto payload = rm.get(*h.value);
  REQUIRE(payload.ok());
  REQUIRE((*payload.value)->size() == 101);
  REQUIRE((*payload.value)->back() == 1);  // version tag

  auto weak = rm.make_weak(*h.value);
  REQUIRE(weak.ok());

  // Second acquire is a cache hit on the same generation.
  auto h2 = rm.acquire("tex/hero");
  REQUIRE(h2.ok());
  REQUIRE(*h2.value == *h.value);
  REQUIRE(rm.stats().cache_hits == 1);
  REQUIRE(rm.refcount_of(*h.value).value == 2);

  REQUIRE(rm.release(*h2.value).ok());
  REQUIRE(rm.release(*h.value).ok());
  // Zero budget: queued for delayed unload, bytes not yet freed,
  // get() names the state, weak lock already expired.
  REQUIRE(rm.state_of_id("tex/hero") == ResourceState::Unloading);
  REQUIRE(rm.get(*h.value).error == ResourceError::Unloading);
  REQUIRE(rm.lock_weak(*weak.value).error == ResourceError::WeakExpired);
  // Double release is named, not a crash.
  REQUIRE(rm.release(*h.value).error == ResourceError::DoubleRelease);

  REQUIRE(rm.process_unloads(8) == 1);
  REQUIRE(rm.state_of_id("tex/hero") == ResourceState::Unloaded);
  // Generation moved on: old handle is stale everywhere.
  REQUIRE(rm.get(*h.value).error == ResourceError::StaleHandle);
  REQUIRE(rm.release(*h.value).error == ResourceError::StaleHandle);
  REQUIRE(rm.lock_weak(*weak.value).error == ResourceError::WeakExpired);
  REQUIRE(rm.stats().unloads == 1);
}

TEST_CASE("resource acquire cancels pending unload as cache hit",
          "[resource]") {
  FakeSource src;
  src.bytes["a"] = blob(10, 1);
  ResourceManager rm;
  rm.set_loader(src.loader());
  rm.set_cache_budget(0);
  REQUIRE(rm.register_resource("a").ok());
  auto h = rm.acquire("a");
  drain(rm);
  REQUIRE(rm.release(*h.value).ok());
  REQUIRE(rm.state_of_id("a") == ResourceState::Unloading);
  auto h2 = rm.acquire("a");  // before process_unloads: bytes survive
  REQUIRE(h2.ok());
  REQUIRE(rm.state_of(*h2.value).value == ResourceState::Ready);
  REQUIRE(src.load_order.size() == 1);  // no reload happened
  REQUIRE(rm.process_unloads(8) == 0);
  REQUIRE(rm.release(*h2.value).ok());
}

TEST_CASE("resource priority order and finalize budget", "[resource]") {
  FakeSource src;
  src.bytes["low"] = blob(10, 1);
  src.bytes["mid"] = blob(10, 2);
  src.bytes["high"] = blob(10, 3);
  ResourceManager rm;
  rm.set_loader(src.loader());
  for (const char* id : {"low", "mid", "high"}) {
    REQUIRE(rm.register_resource(id).ok());
  }
  auto lo = rm.acquire("low", LoadPriority::Low);
  auto mi = rm.acquire("mid", LoadPriority::Normal);
  auto hi = rm.acquire("high", LoadPriority::High);
  REQUIRE(lo.ok());
  REQUIRE(mi.ok());
  REQUIRE(hi.ok());

  REQUIRE(rm.pump_loads(2) == 2);
  // Deterministic: High before Normal before Low, regardless of
  // acquire order.
  REQUIRE(src.load_order == std::vector<std::string>{"high@1", "mid@1"});
  REQUIRE(rm.pending_finalize() == 2);
  // Nothing is Ready until finalize publishes it.
  REQUIRE(rm.state_of(*hi.value).value == ResourceState::Loading);

  // Count budget: one publish per frame.
  REQUIRE(rm.finalize(1) == 1);
  REQUIRE(rm.state_of(*hi.value).value == ResourceState::Ready);
  REQUIRE(rm.state_of(*mi.value).value == ResourceState::Loading);
  // Byte budget: 11-byte payload, budget 5, first still publishes
  // (progress guarantee), backlog stays for next frame.
  REQUIRE(rm.finalize(8, 5) == 1);
  REQUIRE(rm.state_of(*mi.value).value == ResourceState::Ready);

  REQUIRE(rm.pump_loads(8) == 1);
  REQUIRE(rm.finalize(8) == 1);
  REQUIRE(rm.state_of(*lo.value).value == ResourceState::Ready);
  REQUIRE(rm.release(*lo.value).ok());
  REQUIRE(rm.release(*mi.value).ok());
  REQUIRE(rm.release(*hi.value).ok());
}

TEST_CASE("resource dependency cascade order and internal refs",
          "[resource]") {
  FakeSource src;
  src.bytes["mat"] = blob(10, 1);
  src.bytes["tex"] = blob(10, 2);
  src.bytes["mesh"] = blob(10, 3);
  ResourceManager rm;
  rm.set_loader(src.loader());
  rm.set_cache_budget(0);  // deps survive only via internal refs
  REQUIRE(rm.register_resource("tex").ok());
  ResourceManager::RegisterOptions mat_opt;
  mat_opt.dependencies = {"tex"};
  REQUIRE(rm.register_resource("mat", mat_opt).ok());
  ResourceManager::RegisterOptions mesh_opt;
  mesh_opt.dependencies = {"mat"};
  REQUIRE(rm.register_resource("mesh", mesh_opt).ok());

  auto mesh = rm.acquire("mesh");
  REQUIRE(mesh.ok());
  drain(rm);
  // Dependencies load strictly before dependents.
  REQUIRE(src.load_order ==
          std::vector<std::string>{"tex@1", "mat@1", "mesh@1"});
  REQUIRE(rm.state_of(*mesh.value).value == ResourceState::Ready);
  // Internal refs keep the chain resident despite zero cache budget.
  REQUIRE(rm.state_of_id("tex") == ResourceState::Ready);
  REQUIRE(rm.state_of_id("mat") == ResourceState::Ready);

  REQUIRE(rm.release(*mesh.value).ok());
  REQUIRE(rm.process_unloads(8) >= 1);
  // Releasing the root cascades: whole chain eventually unloads.
  for (int i = 0; i < 8; ++i) rm.process_unloads(8);
  REQUIRE(rm.state_of_id("mesh") == ResourceState::Unloaded);
  REQUIRE(rm.state_of_id("mat") == ResourceState::Unloaded);
  REQUIRE(rm.state_of_id("tex") == ResourceState::Unloaded);
}

TEST_CASE("resource dependency failure propagates named", "[resource]") {
  FakeSource src;
  src.errors["tex"] = "disk_gone";
  src.bytes["mat"] = blob(10, 1);
  ResourceManager rm;
  rm.set_loader(src.loader());
  REQUIRE(rm.register_resource("tex").ok());
  ResourceManager::RegisterOptions opt;
  opt.dependencies = {"tex"};
  REQUIRE(rm.register_resource("mat", opt).ok());

  auto mat = rm.acquire("mat");
  REQUIRE(mat.ok());
  drain(rm);
  // Parent loader never ran; failure names the dependency.
  REQUIRE(src.load_order == std::vector<std::string>{"tex@1"});
  REQUIRE(rm.state_of(*mat.value).value == ResourceState::Failed);
  auto got = rm.get(*mat.value);
  REQUIRE(got.error == ResourceError::DependencyFailed);
  REQUIRE(got.detail == "tex");
  REQUIRE(rm.stats().loads_failed == 2);  // tex + mat

  // Fix the source; acquire on Failed retries the whole cascade.
  src.errors.erase("tex");
  src.bytes["tex"] = blob(10, 9);
  auto mat2 = rm.acquire("mat");
  REQUIRE(mat2.ok());
  drain(rm);
  REQUIRE(rm.state_of(*mat2.value).value == ResourceState::Ready);
  REQUIRE(rm.release(*mat.value).ok());
  REQUIRE(rm.release(*mat2.value).ok());
}

TEST_CASE("resource registration and closure named rejects", "[resource]") {
  ResourceManager rm;
  REQUIRE(rm.register_resource("").error == ResourceError::InvalidConfig);
  REQUIRE(rm.register_resource("a").ok());
  REQUIRE(rm.register_resource("a").error ==
          ResourceError::DuplicateResource);
  REQUIRE(rm.acquire("nope").error == ResourceError::UnknownResource);
  REQUIRE(rm.notify_changed("nope").error ==
          ResourceError::UnknownResource);

  ResourceManager::RegisterOptions needs_ghost;
  needs_ghost.dependencies = {"ghost"};
  REQUIRE(rm.register_resource("b", needs_ghost).ok());
  auto b = rm.acquire("b");
  REQUIRE(b.error == ResourceError::UnknownDependency);
  REQUIRE(b.detail == "ghost");
  // No partial load was queued for the rejected closure.
  REQUIRE(rm.queued_jobs() == 0);
  REQUIRE(rm.state_of_id("b") == ResourceState::Unloaded);

  ResourceManager cyc;
  ResourceManager::RegisterOptions o1;
  o1.dependencies = {"y"};
  ResourceManager::RegisterOptions o2;
  o2.dependencies = {"x"};
  REQUIRE(cyc.register_resource("x", o1).ok());
  REQUIRE(cyc.register_resource("y", o2).ok());
  auto x = cyc.acquire("x");
  REQUIRE(x.error == ResourceError::DependencyCycle);
  REQUIRE(x.detail.find("x -> y -> x") != std::string::npos);
  REQUIRE(cyc.queued_jobs() == 0);

  // No loader configured: named failure, not a hang or crash.
  ResourceManager bare;
  REQUIRE(bare.register_resource("r").ok());
  auto r = bare.acquire("r");
  REQUIRE(r.ok());
  drain(bare);
  REQUIRE(bare.state_of(*r.value).value == ResourceState::Failed);
  REQUIRE(bare.get(*r.value).error == ResourceError::NoLoaderConfigured);
  REQUIRE(bare.release(*r.value).ok());
}

TEST_CASE("resource LRU eviction pinned and stats", "[resource]") {
  FakeSource src;
  src.bytes["a"] = blob(99, 1);  // +1 version tag = 100 bytes resident
  src.bytes["b"] = blob(99, 2);
  src.bytes["c"] = blob(99, 3);
  src.bytes["pin"] = blob(99, 4);
  ResourceManager rm;
  rm.set_loader(src.loader());
  rm.set_cache_budget(200);  // room for two zero-ref payloads
  std::vector<std::string> evicted;
  ResourceCallbacks cb;
  cb.on_evict = [&](const std::string& id, std::size_t bytes) {
    evicted.push_back(id + ":" + std::to_string(bytes));
  };
  rm.set_callbacks(cb);
  for (const char* id : {"a", "b", "c"}) {
    REQUIRE(rm.register_resource(id).ok());
  }
  ResourceManager::RegisterOptions pin_opt;
  pin_opt.pinned = true;
  REQUIRE(rm.register_resource("pin", pin_opt).ok());

  auto load_and_release = [&](const std::string& id) {
    auto h = rm.acquire(id);
    REQUIRE(h.ok());
    drain(rm);
    REQUIRE(rm.release(*h.value).ok());
  };
  load_and_release("a");
  load_and_release("b");
  REQUIRE(evicted.empty());
  load_and_release("a");  // hit: a becomes most-recently-used
  REQUIRE(rm.stats().cache_hits == 1);
  load_and_release("c");  // 300 > 200: evict LRU = b, not a
  REQUIRE(evicted == std::vector<std::string>{"b:100"});
  REQUIRE(rm.state_of_id("b") == ResourceState::Unloading);
  REQUIRE(rm.state_of_id("a") == ResourceState::Ready);
  REQUIRE(rm.process_unloads(8) == 1);
  REQUIRE(rm.state_of_id("b") == ResourceState::Unloaded);

  // Pinned bytes are never evicted; excess is reported, not forced.
  load_and_release("pin");
  rm.set_cache_budget(50);
  REQUIRE(rm.state_of_id("pin") == ResourceState::Ready);
  REQUIRE(rm.over_budget_bytes() == 50);  // 100 pinned - 50 budget
  REQUIRE(rm.stats().evictions >= 2);     // a and c shed, pin kept
  auto pin_handle = rm.current_handle("pin");
  REQUIRE(pin_handle.has_value());
  REQUIRE(rm.set_pinned(*pin_handle, false).ok());
  REQUIRE(rm.state_of_id("pin") == ResourceState::Unloading);
  REQUIRE(rm.process_unloads(8) >= 1);
  REQUIRE(rm.state_of_id("pin") == ResourceState::Unloaded);
}

TEST_CASE("resource memory pressure shrinks effective budget",
          "[resource]") {
  FakeSource src;
  src.bytes["a"] = blob(99, 1);
  src.bytes["b"] = blob(99, 2);
  ResourceManager rm;
  rm.set_loader(src.loader());
  rm.set_cache_budget(200);
  REQUIRE(rm.register_resource("a").ok());
  REQUIRE(rm.register_resource("b").ok());
  for (const char* id : {"a", "b"}) {
    auto h = rm.acquire(id);
    REQUIRE(h.ok());
    drain(rm);
    REQUIRE(rm.release(*h.value).ok());
  }
  REQUIRE(rm.cache_bytes() == 200);
  REQUIRE(rm.set_memory_pressure(4).error == ResourceError::InvalidConfig);
  REQUIRE(rm.set_memory_pressure(2).ok());  // 50% -> 100 bytes
  REQUIRE(rm.effective_cache_budget() == 100);
  // LRU entry (a) queued for unload; b stays.
  REQUIRE(rm.state_of_id("a") == ResourceState::Unloading);
  REQUIRE(rm.state_of_id("b") == ResourceState::Ready);
  REQUIRE(rm.process_unloads(8) == 1);
  REQUIRE(rm.cache_bytes() == 100);
  REQUIRE(rm.set_memory_pressure(0).ok());
  REQUIRE(rm.effective_cache_budget() == 200);
}

TEST_CASE("resource hot reload new generation old handle keeps old bytes",
          "[resource]") {
  FakeSource src;
  src.bytes["shader"] = blob(10, 0x11);
  src.bytes["mat"] = blob(10, 0x22);
  ResourceManager rm;
  rm.set_loader(src.loader());
  REQUIRE(rm.register_resource("shader").ok());
  ResourceManager::RegisterOptions opt;
  opt.dependencies = {"shader"};
  REQUIRE(rm.register_resource("mat", opt).ok());

  std::vector<std::string> events;
  ResourceCallbacks cb;
  cb.on_reloaded = [&](const std::string& id, std::uint32_t o,
                       std::uint32_t n) {
    events.push_back("reloaded:" + id + ":" + std::to_string(o) + "->" +
                     std::to_string(n));
  };
  cb.on_dependent_notified = [&](const std::string& dep,
                                 const std::string& changed,
                                 std::uint32_t n) {
    events.push_back("notify:" + dep + "<-" + changed + "@" +
                     std::to_string(n));
  };
  rm.set_callbacks(cb);

  auto old_h = rm.acquire("shader");
  auto mat = rm.acquire("mat");
  REQUIRE(old_h.ok());
  REQUIRE(mat.ok());
  drain(rm);
  REQUIRE(rm.version_of(*old_h.value).value == 1);

  // Source changes; injected event only, no file watching here.
  src.bytes["shader"] = blob(12, 0x33);
  REQUIRE(rm.notify_changed("shader").ok());
  drain(rm);
  REQUIRE(events == std::vector<std::string>{"reloaded:shader:1->2",
                                             "notify:mat<-shader@2"});
  // Old handle still reads old bytes/version until released.
  auto old_payload = rm.get(*old_h.value);
  REQUIRE(old_payload.ok());
  REQUIRE((*old_payload.value)->size() == 11);
  REQUIRE((*old_payload.value)->front() == 0x11);
  REQUIRE(rm.version_of(*old_h.value).value == 1);
  // New acquire gets the new generation.
  auto new_h = rm.acquire("shader");
  REQUIRE(new_h.ok());
  REQUIRE(*new_h.value != *old_h.value);
  REQUIRE(rm.version_of(*new_h.value).value == 2);
  auto new_payload = rm.get(*new_h.value);
  REQUIRE(new_payload.ok());
  REQUIRE((*new_payload.value)->size() == 13);
  REQUIRE((*new_payload.value)->front() == 0x33);

  // Releasing our old handle does NOT free the old generation yet:
  // mat's internal dependency reference still holds it (its bytes
  // may embed the old shader). It frees only after mat unloads.
  REQUIRE(rm.release(*old_h.value).ok());
  REQUIRE(rm.process_unloads(8) == 0);
  REQUIRE(rm.get(*old_h.value).ok());  // old bytes still resident
  REQUIRE(rm.state_of(*new_h.value).value == ResourceState::Ready);
  REQUIRE(rm.state_of(*mat.value).value == ResourceState::Ready);
  REQUIRE(rm.stats().reloads_completed == 1);
  REQUIRE(rm.release(*new_h.value).ok());
  REQUIRE(rm.release(*mat.value).ok());
  rm.set_cache_budget(0);
  for (int i = 0; i < 8; ++i) rm.process_unloads(8);
  REQUIRE(rm.get(*old_h.value).error == ResourceError::StaleHandle);
  REQUIRE(rm.state_of_id("shader") == ResourceState::Unloaded);
  REQUIRE(rm.state_of_id("mat") == ResourceState::Unloaded);
}

TEST_CASE("resource hot reload failure keeps old version", "[resource]") {
  FakeSource src;
  src.bytes["cfg"] = blob(10, 0x44);
  ResourceManager rm;
  rm.set_loader(src.loader());
  std::vector<std::string> failures;
  ResourceCallbacks cb;
  cb.on_reload_failed = [&](const std::string& id,
                            const std::string& error) {
    failures.push_back(id + ":" + error);
  };
  rm.set_callbacks(cb);
  REQUIRE(rm.register_resource("cfg").ok());
  auto h = rm.acquire("cfg");
  REQUIRE(h.ok());
  drain(rm);

  src.errors["cfg"] = "parse_error_line_3";
  REQUIRE(rm.notify_changed("cfg").ok());
  drain(rm);
  REQUIRE(failures ==
          std::vector<std::string>{"cfg:parse_error_line_3"});
  REQUIRE(rm.stats().reloads_failed == 1);
  // Old version still current and readable through the same handle.
  REQUIRE(rm.version_of(*h.value).value == 1);
  auto payload = rm.get(*h.value);
  REQUIRE(payload.ok());
  REQUIRE((*payload.value)->front() == 0x44);
  auto h2 = rm.acquire("cfg");
  REQUIRE(h2.ok());
  REQUIRE(*h2.value == *h.value);
  REQUIRE(rm.release(*h.value).ok());
  REQUIRE(rm.release(*h2.value).ok());

  // notify_changed on Unloaded bumps version, next load reads new
  // source; on Failed it is a named refusal.
  FakeSource src2;
  src2.bytes["x"] = blob(4, 7);
  ResourceManager rm2;
  rm2.set_loader(src2.loader());
  REQUIRE(rm2.register_resource("x").ok());
  REQUIRE(rm2.notify_changed("x").ok());
  auto x = rm2.acquire("x");
  REQUIRE(x.ok());
  drain(rm2);
  REQUIRE(rm2.version_of(*x.value).value == 2);
  REQUIRE(rm2.release(*x.value).ok());

  src2.errors["x"] = "gone";
  rm2.set_cache_budget(0);
  rm2.process_unloads(8);
  auto x2 = rm2.acquire("x");
  REQUIRE(x2.ok());
  drain(rm2);
  REQUIRE(rm2.state_of(*x2.value).value == ResourceState::Failed);
  REQUIRE(rm2.notify_changed("x").error == ResourceError::ReloadNotReady);
  REQUIRE(rm2.release(*x2.value).ok());
}
