// Resource file IO + worker loading tests (2026-12-25).
// Real small files under a temp sandbox, real worker threads.
// No RHI/GPU upload. Real GPU NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#include <process.h>
#else
#include <unistd.h>
#endif

#include "weftforge/assets/resource_file_io.h"

using namespace wf::assets;
namespace fs = std::filesystem;

namespace {

long current_pid() {
#if defined(_WIN32)
  return static_cast<long>(::_getpid());
#else
  return static_cast<long>(::getpid());
#endif
}

struct TempSandbox {
  fs::path base;
  fs::path root;
  explicit TempSandbox(const std::string& tag) {
    static std::atomic<int> counter{0};
    base = fs::temp_directory_path() /
           ("wf_resio_" + std::to_string(current_pid()) + "_" + tag + "_" +
            std::to_string(counter.fetch_add(1)));
    root = base / "root";
    fs::create_directories(root);
  }
  ~TempSandbox() {
    std::error_code ec;
    fs::remove_all(base, ec);
  }
  void write(const std::string& rel, const std::string& content) {
    fs::path path = root / rel;
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out << content;
    out.close();
    bump_mtime(path);
  }
  // Deterministic mtime steps: filesystem timestamp granularity
  // must not make a rewrite look unchanged to the poller.
  void bump_mtime(const fs::path& path) {
    std::error_code ec;
    auto t = fs::last_write_time(path, ec);
    if (!ec) {
      fs::last_write_time(path, t + std::chrono::seconds(++mtime_step_),
                          ec);
    }
  }
  int mtime_step_ = 0;
};

std::string as_string(const std::vector<std::uint8_t>& bytes) {
  return std::string(bytes.begin(), bytes.end());
}

void drain_sync(ResourceManager& rm) {
  for (int i = 0; i < 64; ++i) {
    const std::size_t pumped = rm.pump_loads(64);
    const std::size_t done = rm.finalize(64);
    if (pumped == 0 && done == 0) break;
  }
}

// Drive async loading until predicate holds or the deadline passes.
// Returns false on timeout (a hang is a test failure, not a wait).
template <typename Pred>
bool drive_until(AsyncResourceDriver& driver, ResourceManager& /*rm*/,
                 Pred&& done, std::size_t finalize_count = 64) {
  const auto deadline =
      std::chrono::steady_clock::now() + std::chrono::seconds(10);
  while (std::chrono::steady_clock::now() < deadline) {
    driver.update(64, finalize_count);
    if (done()) return true;
    if (driver.inflight() > 0) driver.wait_for_result(50);
  }
  return done();
}

struct Latch {
  std::atomic<bool> released{false};
  void wait(std::int64_t max_ms = 5000) {
    const auto deadline =
        std::chrono::steady_clock::now() +
        std::chrono::milliseconds(max_ms);
    while (!released.load() &&
           std::chrono::steady_clock::now() < deadline) {
      std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
  }
  void release() { released.store(true); }
};

}  // namespace

TEST_CASE("sandboxed file source rejects escapes and reads real files",
          "[resource][fileio]") {
  TempSandbox box("sandbox");
  box.write("sub/file.txt", "hello");
  box.write("big.bin", "12345");
  // Outside secret + symlink escape + inside symlink.
  fs::create_directories(box.base / "outside");
  {
    std::ofstream out(box.base / "outside" / "secret.txt");
    out << "secret";
  }
  std::error_code ec;
  fs::create_directory_symlink(box.base / "outside", box.root / "escape",
                               ec);
  REQUIRE(!ec);
  fs::create_symlink(box.root / "sub" / "file.txt",
                     box.root / "inside_link.txt", ec);
  REQUIRE(!ec);

  SandboxedFileSource source(box.root, /*max_bytes=*/4);
  REQUIRE(source.valid());

  auto ok = source.read("sub/file.txt");
  REQUIRE(!ok.ok());  // 5 bytes over the 4-byte cap
  REQUIRE(ok.error == FileSourceError::TooLarge);

  SandboxedFileSource roomy(box.root);
  auto hello = roomy.read("./sub//file.txt");  // normalization
  REQUIRE(hello.ok());
  REQUIRE(as_string(hello.bytes) == "hello");
  REQUIRE(roomy.read("inside_link.txt").ok());  // inside symlink fine

  REQUIRE(roomy.read("../outside/secret.txt").error ==
          FileSourceError::PathTraversalRejected);
  REQUIRE(roomy.read("sub/../../outside/secret.txt").error ==
          FileSourceError::PathTraversalRejected);
  REQUIRE(roomy.read("/etc/passwd").error ==
          FileSourceError::AbsolutePathRejected);
  REQUIRE(roomy.read("C:/windows/win.ini").error ==
          FileSourceError::AbsolutePathRejected);
  REQUIRE(roomy.read("sub\\file.txt").error ==
          FileSourceError::InvalidPath);
  REQUIRE(roomy.read("").error == FileSourceError::InvalidPath);
  REQUIRE(roomy.read(".").error == FileSourceError::InvalidPath);
  REQUIRE(roomy.read("escape/secret.txt").error ==
          FileSourceError::SymlinkEscapeRejected);
  REQUIRE(roomy.read("missing.txt").error == FileSourceError::NotFound);
  REQUIRE(roomy.read("sub").error == FileSourceError::IsDirectory);

  auto st = roomy.stat("sub/file.txt");
  REQUIRE(st.ok());
  REQUIRE(st.exists);
  REQUIRE(st.size == 5);
  REQUIRE(!roomy.stat("missing.txt").exists);

  // Permission branch: this environment runs as root, so chmod
  // cannot produce EACCES integration-side; the errno mapping is
  // unit-verified instead (honest scope, see report).
  REQUIRE(file_source_error_from_errno(EACCES) ==
          FileSourceError::PermissionDenied);
  REQUIRE(file_source_error_from_errno(EPERM) ==
          FileSourceError::PermissionDenied);
  REQUIRE(file_source_error_from_errno(ENOENT) ==
          FileSourceError::NotFound);

  SandboxedFileSource missing_root(box.base / "nope");
  REQUIRE(!missing_root.valid());
  REQUIRE(missing_root.read("x").error == FileSourceError::RootMissing);
}

TEST_CASE("file loader through manager sync path and retry",
          "[resource][fileio]") {
  TempSandbox box("sync");
  SandboxedFileSource source(box.root);
  ResourceManager rm;
  rm.set_loader(source.loader());
  REQUIRE(rm.register_resource("tex/hero.bin").ok());

  auto h = rm.acquire("tex/hero.bin");
  REQUIRE(h.ok());
  drain_sync(rm);
  REQUIRE(rm.state_of(*h.value).value == ResourceState::Failed);
  auto failed = rm.get(*h.value);
  REQUIRE(!failed.ok());
  REQUIRE(failed.error == ResourceError::LoadFailed);
  REQUIRE(failed.detail.find("NotFound:") != std::string::npos);
  REQUIRE(rm.release(*h.value).ok());

  box.write("tex/hero.bin", "pixels!");
  auto h2 = rm.acquire("tex/hero.bin");  // Failed retries
  REQUIRE(h2.ok());
  drain_sync(rm);
  auto bytes = rm.get(*h2.value);
  REQUIRE(bytes.ok());
  REQUIRE(as_string(**bytes.value) == "pixels!");
}

TEST_CASE("provenance gate refuses load before loader runs",
          "[resource][fileio]") {
  int loader_calls = 0;
  LoaderFn counting = [&loader_calls](const std::string&,
                                      std::uint32_t) {
    ++loader_calls;
    return LoadOutcome::success({1, 2, 3});
  };

  // Default off: no provenance still loads (existing behavior).
  {
    ResourceManager rm;
    rm.set_loader(counting);
    REQUIRE(rm.register_resource("a").ok());
    auto h = rm.acquire("a");
    drain_sync(rm);
    REQUIRE(rm.state_of(*h.value).value == ResourceState::Ready);
  }
  REQUIRE(loader_calls == 1);

  ResourceManager rm;
  rm.set_loader(counting);
  rm.set_require_provenance(true);
  REQUIRE(rm.register_resource("no_prov").ok());
  REQUIRE(register_file_resource(rm, "half", "studio", "").ok());
  REQUIRE(register_file_resource(rm, "full", "studio", "CC0-1.0").ok());

  auto h1 = rm.acquire("no_prov");
  auto h2 = rm.acquire("half");
  auto h3 = rm.acquire("full");
  drain_sync(rm);
  REQUIRE(loader_calls == 2);  // only "full" reached the loader
  auto g1 = rm.get(*h1.value);
  REQUIRE(g1.error == ResourceError::ProvenanceMissing);
  REQUIRE(g1.detail.find("source+license") != std::string::npos);
  auto g2 = rm.get(*h2.value);
  REQUIRE(g2.error == ResourceError::ProvenanceMissing);
  REQUIRE(g2.detail.find(":license") != std::string::npos);
  REQUIRE(rm.state_of(*h3.value).value == ResourceState::Ready);
  auto prov = rm.provenance_of("full");
  REQUIRE(prov.has_value());
  REQUIRE(prov->license == "CC0-1.0");
  REQUIRE(!rm.provenance_of("ghost").has_value());
}

TEST_CASE("cancel queued load lands LoadCancelled and retries",
          "[resource][fileio]") {
  ResourceManager rm;
  rm.set_loader([](const std::string&, std::uint32_t) {
    return LoadOutcome::success({9});
  });
  REQUIRE(rm.register_resource("x").ok());
  REQUIRE(rm.cancel_queued("ghost").error ==
          ResourceError::UnknownResource);
  REQUIRE(rm.cancel_queued("x").error ==
          ResourceError::NotCancellable);  // nothing queued yet

  auto h = rm.acquire("x");
  REQUIRE(h.ok());
  REQUIRE(rm.cancel_queued("x").ok());
  REQUIRE(rm.finalize(4) == 1);
  REQUIRE(rm.state_of(*h.value).value == ResourceState::Failed);
  REQUIRE(rm.get(*h.value).error == ResourceError::LoadCancelled);
  REQUIRE(rm.release(*h.value).ok());

  auto h2 = rm.acquire("x");  // retry after cancel
  drain_sync(rm);
  REQUIRE(rm.state_of(*h2.value).value == ResourceState::Ready);
}

TEST_CASE("worker pool integrity cancel exception shutdown",
          "[resource][fileio]") {
  REQUIRE(!ResourceLoadPool::create(0).ok());
  REQUIRE(!ResourceLoadPool::create(3).ok());
  auto created = ResourceLoadPool::create(2);
  REQUIRE(created.ok());
  auto pool = std::move(*created.value);

  constexpr int kTasks = 50;
  for (int i = 0; i < kTasks; ++i) {
    REQUIRE(pool->submit("t" + std::to_string(i), [i] {
              return LoadOutcome::success(
                  {static_cast<std::uint8_t>(i)});
            }) != 0);
  }
  REQUIRE(pool->submit("boom", []() -> LoadOutcome {
            throw std::runtime_error("bang");
          }) != 0);
  std::map<std::string, PoolTaskResult> results;
  const auto deadline =
      std::chrono::steady_clock::now() + std::chrono::seconds(10);
  while (results.size() < kTasks + 1 &&
         std::chrono::steady_clock::now() < deadline) {
    pool->wait_for_result(100);
    for (auto& r : pool->poll_results(64)) results[r.id] = std::move(r);
  }
  REQUIRE(results.size() == kTasks + 1);
  for (int i = 0; i < kTasks; ++i) {
    const auto& r = results["t" + std::to_string(i)];
    REQUIRE(r.outcome.ok);
    REQUIRE(r.outcome.bytes.size() == 1);
    REQUIRE(r.outcome.bytes[0] == static_cast<std::uint8_t>(i));
  }
  REQUIRE(!results["boom"].outcome.ok);
  REQUIRE(results["boom"].outcome.error.find("worker_exception") !=
          std::string::npos);
  REQUIRE(pool->stats().exceptions == 1);
  pool->shutdown();
  REQUIRE(pool->submit("late", [] { return LoadOutcome::success({}); }) ==
          0);

  // Cancel-before-start + shutdown cancelling pending, no hang.
  auto created1 = ResourceLoadPool::create(1);
  REQUIRE(created1.ok());
  auto pool1 = std::move(*created1.value);
  Latch latch;
  std::atomic<bool> blocker_started{false};
  pool1->submit("blocker", [&] {
    blocker_started.store(true);
    latch.wait(300);
    return LoadOutcome::success({1});
  });
  const std::uint64_t victim =
      pool1->submit("victim", [] { return LoadOutcome::success({2}); });
  pool1->submit("pending", [] { return LoadOutcome::success({3}); });
  while (!blocker_started.load()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  REQUIRE(pool1->cancel(victim) == PoolCancelResult::Cancelled);
  REQUIRE(pool1->cancel(victim) == PoolCancelResult::UnknownOrDone);
  const auto start = std::chrono::steady_clock::now();
  pool1->shutdown(true);  // cancels "pending", joins after blocker
  const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
      std::chrono::steady_clock::now() - start);
  REQUIRE(elapsed.count() < 5);
  std::map<std::string, PoolTaskResult> tail;
  for (auto& r : pool1->poll_results(16)) tail[r.id] = std::move(r);
  REQUIRE(tail["blocker"].outcome.ok);
  REQUIRE(tail["victim"].cancelled);
  REQUIRE(tail["pending"].cancelled);
  REQUIRE(pool1->stats().cancelled == 2);
}

TEST_CASE("async driver multi-file integrity under finalize budget",
          "[resource][fileio]") {
  TempSandbox box("async");
  constexpr int kFiles = 24;
  std::map<std::string, std::string> expected;
  for (int i = 0; i < kFiles; ++i) {
    const std::string id = "data/" + std::to_string(i) + ".bin";
    std::string content(100 + i, static_cast<char>('a' + i % 26));
    content += std::to_string(i);
    box.write(id, content);
    expected[id] = content;
  }
  SandboxedFileSource source(box.root);
  ResourceManager rm;
  AsyncResourceDriver driver(rm, source.loader(), 2);
  REQUIRE(driver.valid());
  std::map<std::string, ResourceHandle> handles;
  for (const auto& [id, content] : expected) {
    REQUIRE(register_file_resource(rm, id, "test", "CC0-1.0").ok());
    auto h = rm.acquire(id);
    REQUIRE(h.ok());
    handles[id] = *h.value;
  }
  std::size_t max_finalized = 0;
  const auto deadline =
      std::chrono::steady_clock::now() + std::chrono::seconds(10);
  bool all_ready = false;
  while (std::chrono::steady_clock::now() < deadline) {
    auto frame = driver.update(64, /*finalize_count=*/3);
    max_finalized = std::max(max_finalized, frame.finalized);
    all_ready = true;
    for (const auto& [id, handle] : handles) {
      if (rm.state_of(handle).value != ResourceState::Ready) {
        all_ready = false;
      }
    }
    if (all_ready) break;
    if (driver.inflight() > 0) driver.wait_for_result(50);
  }
  REQUIRE(all_ready);
  REQUIRE(max_finalized <= 3);  // finalize budget honored per frame
  for (const auto& [id, handle] : handles) {
    auto bytes = rm.get(handle);
    REQUIRE(bytes.ok());
    REQUIRE(as_string(**bytes.value) == expected[id]);
  }
  REQUIRE(driver.pool_stats().completed == kFiles);
  REQUIRE(rm.stats().loads_completed == kFiles);
  driver.shutdown();
}

TEST_CASE("async dependency chain loads in order", "[resource][fileio]") {
  TempSandbox box("deps");
  box.write("a.bin", "A");
  box.write("b.bin", "B");
  box.write("c.bin", "C");
  SandboxedFileSource source(box.root);
  std::mutex order_mutex;
  std::vector<std::string> order;
  LoaderFn recording = [&](const std::string& id, std::uint32_t version) {
    {
      std::lock_guard<std::mutex> lock(order_mutex);
      order.push_back(id);
    }
    return source.loader()(id, version);
  };
  ResourceManager rm;
  AsyncResourceDriver driver(rm, recording, 2);
  REQUIRE(rm.register_resource("a.bin").ok());
  ResourceManager::RegisterOptions b_opts;
  b_opts.dependencies = {"a.bin"};
  REQUIRE(rm.register_resource("b.bin", b_opts).ok());
  ResourceManager::RegisterOptions c_opts;
  c_opts.dependencies = {"b.bin"};
  REQUIRE(rm.register_resource("c.bin", c_opts).ok());
  auto h = rm.acquire("c.bin");
  REQUIRE(h.ok());
  REQUIRE(drive_until(driver, rm, [&] {
    return rm.state_of(*h.value).value == ResourceState::Ready;
  }));
  REQUIRE(order == std::vector<std::string>{"a.bin", "b.bin", "c.bin"});
  driver.shutdown();
}

TEST_CASE("driver cancel queued in pool, running refuses",
          "[resource][fileio]") {
  Latch latch;
  std::atomic<bool> blocker_started{false};
  LoaderFn loader = [&](const std::string& id, std::uint32_t) {
    if (id == "blocker") {
      blocker_started.store(true);
      latch.wait();
    }
    return LoadOutcome::success(
        std::vector<std::uint8_t>(id.begin(), id.end()));
  };
  ResourceManager rm;
  AsyncResourceDriver driver(rm, loader, 1);
  REQUIRE(rm.register_resource("blocker").ok());
  REQUIRE(rm.register_resource("victim").ok());
  auto hb = rm.acquire("blocker", LoadPriority::High);
  auto hv = rm.acquire("victim", LoadPriority::Low);
  REQUIRE(driver.dispatch(2) == 2);
  while (!blocker_started.load()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  REQUIRE(driver.cancel("victim") ==
          DriverCancelResult::CancelledQueued);
  REQUIRE(driver.cancel("blocker") ==
          DriverCancelResult::AlreadyRunning);
  REQUIRE(driver.cancel("ghost") ==
          DriverCancelResult::UnknownResource);
  latch.release();
  REQUIRE(drive_until(driver, rm, [&] {
    return rm.state_of(*hb.value).value == ResourceState::Ready &&
           rm.state_of(*hv.value).value == ResourceState::Failed;
  }));
  REQUIRE(rm.get(*hv.value).error == ResourceError::LoadCancelled);
  REQUIRE(rm.release(*hv.value).ok());
  auto hv2 = rm.acquire("victim");  // retry works after cancel
  REQUIRE(drive_until(driver, rm, [&] {
    return rm.state_of(*hv2.value).value == ResourceState::Ready;
  }));
  driver.shutdown();
}

TEST_CASE("driver shutdown cancels pending and unsticks entries",
          "[resource][fileio]") {
  Latch latch;
  std::atomic<bool> started{false};
  LoaderFn loader = [&](const std::string& id, std::uint32_t) {
    if (id == "slow") {
      started.store(true);
      latch.wait(300);
    }
    return LoadOutcome::success({7});
  };
  ResourceManager rm;
  AsyncResourceDriver driver(rm, loader, 1);
  REQUIRE(rm.register_resource("slow").ok());
  REQUIRE(rm.register_resource("queued").ok());
  auto hs = rm.acquire("slow", LoadPriority::High);
  auto hq = rm.acquire("queued", LoadPriority::Low);
  REQUIRE(driver.dispatch(2) == 2);
  while (!started.load()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  const auto start = std::chrono::steady_clock::now();
  driver.shutdown();  // joins after slow finishes; queued cancelled
  const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
      std::chrono::steady_clock::now() - start);
  REQUIRE(elapsed.count() < 5);
  REQUIRE(rm.finalize(8) == 2);
  REQUIRE(rm.state_of(*hs.value).value == ResourceState::Ready);
  REQUIRE(rm.state_of(*hq.value).value == ResourceState::Failed);
  REQUIRE(rm.get(*hq.value).error == ResourceError::LoadCancelled);
  REQUIRE(rm.inflight_jobs() == 0);
}

TEST_CASE("hot reload poller debounce fire failure recovery",
          "[resource][fileio]") {
  TempSandbox box("hot");
  box.write("tex/a.bin", "AAAA");
  SandboxedFileSource source(box.root);
  ResourceManager rm;
  rm.set_loader(source.loader());
  std::vector<std::string> reload_failures;
  ResourceCallbacks callbacks;
  callbacks.on_reload_failed =
      [&](const std::string& id, const std::string& error) {
        reload_failures.push_back(id + ":" + error);
      };
  rm.set_callbacks(callbacks);
  REQUIRE(register_file_resource(rm, "tex/a.bin", "test", "CC0-1.0")
              .ok());
  auto h1 = rm.acquire("tex/a.bin");
  drain_sync(rm);
  REQUIRE(as_string(**rm.get(*h1.value).value) == "AAAA");

  HotReloadPoller poller(rm, source, /*debounce_ms=*/100);
  REQUIRE(poller.watch("tex/a.bin").ok());
  REQUIRE(!poller.watch("tex/a.bin").ok());  // duplicate named
  REQUIRE(poller.poll(0).fired.empty());

  box.write("tex/a.bin", "BBBBBB");
  REQUIRE(poller.poll(1000).fired.empty());  // pending starts
  REQUIRE(poller.poll(1050).fired.empty());  // inside debounce
  box.write("tex/a.bin", "CC");              // continuous change
  REQUIRE(poller.poll(1120).fired.empty());  // window resets
  REQUIRE(poller.poll(1200).fired.empty());  // 80ms stable < 100
  auto fired = poller.poll(1221);
  REQUIRE(fired.fired == std::vector<std::string>{"tex/a.bin"});
  REQUIRE(poller.poll(2000).fired.empty());  // fires exactly once

  drain_sync(rm);  // reload job via sync pump
  auto h2 = rm.acquire("tex/a.bin");
  REQUIRE(as_string(**rm.get(*h2.value).value) == "CC");
  REQUIRE(rm.version_of(*h2.value).value == 2);
  REQUIRE(as_string(**rm.get(*h1.value).value) ==
          "AAAA");  // old handle keeps old bytes

  // Delete: fires, reload fails named, old version stays current.
  fs::remove(box.root / "tex/a.bin");
  REQUIRE(poller.poll(3000).fired.empty());
  REQUIRE(poller.poll(3150).fired.size() == 1);
  drain_sync(rm);
  REQUIRE(reload_failures.size() == 1);
  REQUIRE(reload_failures[0].find("NotFound") != std::string::npos);
  auto h3 = rm.acquire("tex/a.bin");
  REQUIRE(as_string(**rm.get(*h3.value).value) == "CC");

  // Recreate: fires again, new version publishes.
  box.write("tex/a.bin", "DDDD");
  REQUIRE(poller.poll(4000).fired.empty());
  REQUIRE(poller.poll(4150).fired.size() == 1);
  drain_sync(rm);
  auto h4 = rm.acquire("tex/a.bin");
  REQUIRE(as_string(**rm.get(*h4.value).value) == "DDDD");
  REQUIRE(rm.version_of(*h4.value).value == 3);
  REQUIRE(poller.unwatch("tex/a.bin"));
  REQUIRE(!poller.unwatch("tex/a.bin"));
}

TEST_CASE("async hot reload through driver with provenance gate",
          "[resource][fileio]") {
  TempSandbox box("hotasync");
  box.write("m.bin", "v1");
  box.write("noprov.bin", "x");
  SandboxedFileSource source(box.root);
  ResourceManager rm;
  rm.set_require_provenance(true);
  AsyncResourceDriver driver(rm, source.loader(), 2);
  REQUIRE(register_file_resource(rm, "m.bin", "test", "CC0-1.0").ok());
  REQUIRE(rm.register_resource("noprov.bin").ok());
  auto h = rm.acquire("m.bin");
  auto hn = rm.acquire("noprov.bin");
  REQUIRE(drive_until(driver, rm, [&] {
    return rm.state_of(*h.value).value == ResourceState::Ready &&
           rm.state_of(*hn.value).value == ResourceState::Failed;
  }));
  REQUIRE(rm.get(*hn.value).error == ResourceError::ProvenanceMissing);

  HotReloadPoller poller(rm, source, 50);
  REQUIRE(poller.watch("m.bin").ok());
  box.write("m.bin", "v2-longer");
  REQUIRE(poller.poll(0).fired.empty());
  REQUIRE(poller.poll(60).fired.size() == 1);
  REQUIRE(drive_until(driver, rm, [&] {
    auto current = rm.current_handle("m.bin");
    return current.has_value() &&
           rm.version_of(*current).value == 2 &&
           rm.state_of(*current).value == ResourceState::Ready;
  }));
  auto h2 = rm.acquire("m.bin");
  REQUIRE(as_string(**rm.get(*h2.value).value) == "v2-longer");
  REQUIRE(as_string(**rm.get(*h.value).value) == "v1");
  driver.shutdown();
}
