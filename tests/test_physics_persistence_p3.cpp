// WF-M5-008 P3: persistence hardening tests ([persistence]).
//
// Covers the P3 closing evidence: real kill-process crash
// injection at every save commit node (S8), S4/S5 stack gates
// through the disk path, S2 double-load determinism, S6
// character round-trip, S12 cross-region save, S14 region
// lifecycle interleave, S15 non-persistent/terrain exclusion,
// S16 BodyId high-water, S17 large-world budget, S19
// cook-on-load failure, S21 measured save peak memory, S23
// cancel resource release, S26 cook-version migration, S3
// descriptor tampering, S9 cross-chunk duplicate / wrong-chunk
// rejection, S10 state-v2 + future-version handling, and Linux
// filesystem commit semantics.
//
// Process-crash evidence here is kill -9 of a child process;
// it does not certify system power-loss safety (separate
// fault model, reported separately in the P3 evidence notes).

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <new>
#include <string>
#include <thread>

#include "third_party/nlohmann/json.hpp"
#include <vector>

#include "alloc_probe.h"
#include "catch_amalgamated.hpp"
#include "weftforge/core/filesystem.h"
#include "weftforge/core/job_system.h"
#include "weftforge/core/serialization.h"
#include "weftforge/core/sha256.h"
#include "weftforge/physics/physics_save.h"
#include "weftforge/world/world_save.h"

#if defined(__linux__)
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#elif defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

// ---------------------------------------------------------------------------
// Counting global allocator (S21/S23 measurement instrument).
//
// Every allocation carries a 32-byte header (base pointer +
// requested size) so deletes stay consistent whether counting
// is enabled or not. Counting is enabled only inside measured
// windows; the recorded peak is the maximum live-byte delta
// over the baseline captured when the window opens. This
// counts requested bytes of all C++ allocations in the
// process (snapshots, serialization buffers, hash state,
// containers); allocator-internal overhead (malloc metadata,
// arena slack) is excluded and disclosed in the evidence.
// ---------------------------------------------------------------------------
namespace allocprobe {

std::atomic<bool> g_enabled{false};
std::atomic<std::int64_t> g_live{0};
std::atomic<std::int64_t> g_baseline{0};
std::atomic<std::int64_t> g_peak_delta{0};
std::atomic<std::int64_t> g_alloc_count{0};
std::atomic<std::int64_t> g_alloc_count_baseline{0};
std::atomic<std::int64_t> g_bucket_live_bytes[kBucketCount];
std::atomic<std::int64_t> g_bucket_live_count[kBucketCount];
std::atomic<std::int64_t> g_bucket_alloc_count[kBucketCount];
std::atomic<std::int64_t> g_peak_bucket_bytes[kBucketCount];
std::atomic<std::int64_t> g_peak_bucket_count[kBucketCount];
std::atomic<bool> g_histogram_enabled{false};

void note_alloc(std::size_t size) {
  if (!g_enabled.load(std::memory_order_relaxed)) return;
  g_alloc_count.fetch_add(1, std::memory_order_relaxed);
  const std::int64_t live =
      g_live.fetch_add(static_cast<std::int64_t>(size), std::memory_order_relaxed) +
      static_cast<std::int64_t>(size);
  const std::int64_t delta = live - g_baseline.load(std::memory_order_relaxed);
  std::int64_t peak = g_peak_delta.load(std::memory_order_relaxed);
  const bool new_peak = delta > peak;
  while (delta > peak &&
         !g_peak_delta.compare_exchange_weak(peak, delta, std::memory_order_relaxed)) {
  }
  if (g_histogram_enabled.load(std::memory_order_relaxed)) {
    const int b = bucket_index(size);
    g_bucket_live_bytes[b].fetch_add(static_cast<std::int64_t>(size), std::memory_order_relaxed);
    g_bucket_live_count[b].fetch_add(1, std::memory_order_relaxed);
    g_bucket_alloc_count[b].fetch_add(1, std::memory_order_relaxed);
    if (new_peak) {
      for (int i = 0; i < kBucketCount; ++i) {
        g_peak_bucket_bytes[i].store(g_bucket_live_bytes[i].load(std::memory_order_relaxed),
                                     std::memory_order_relaxed);
        g_peak_bucket_count[i].store(g_bucket_live_count[i].load(std::memory_order_relaxed),
                                     std::memory_order_relaxed);
      }
    }
  }
}

void note_free(std::size_t size) {
  if (!g_enabled.load(std::memory_order_relaxed)) return;
  g_live.fetch_sub(static_cast<std::int64_t>(size), std::memory_order_relaxed);
  if (g_histogram_enabled.load(std::memory_order_relaxed)) {
    const int b = bucket_index(size);
    g_bucket_live_bytes[b].fetch_sub(static_cast<std::int64_t>(size), std::memory_order_relaxed);
    g_bucket_live_count[b].fetch_sub(1, std::memory_order_relaxed);
  }
}

void* allocate(std::size_t size, std::size_t align) {
  if (align < alignof(void*)) align = alignof(void*);
  const std::size_t total = size + align + 32;
  void* base = std::malloc(total);
  if (base == nullptr) return nullptr;
  const std::uintptr_t raw = reinterpret_cast<std::uintptr_t>(base) + 32;
  const std::uintptr_t aligned = (raw + align - 1) & ~(align - 1);
  auto* header = reinterpret_cast<std::uintptr_t*>(aligned - 32);
  header[0] = reinterpret_cast<std::uintptr_t>(base);
  header[1] = size;
  header[2] = 0xA110CA7Eull;
  note_alloc(size);
  return reinterpret_cast<void*>(aligned);
}

void deallocate(void* ptr) {
  if (ptr == nullptr) return;
  auto* header = reinterpret_cast<std::uintptr_t*>(
      reinterpret_cast<std::uintptr_t>(ptr) - 32);
  if (header[2] != 0xA110CA7Eull) {
    // Allocation not made through this probe (e.g. libstdc++
    // internal pairing): fall back to plain free.
    std::free(ptr);
    return;
  }
  note_free(static_cast<std::size_t>(header[1]));
  std::free(reinterpret_cast<void*>(header[0]));
}


}  // namespace allocprobe

void* operator new(std::size_t size) {
  void* ptr = allocprobe::allocate(size, alignof(void*));
  if (ptr == nullptr) throw std::bad_alloc();
  return ptr;
}
void* operator new(std::size_t size, const std::nothrow_t&) noexcept {
  return allocprobe::allocate(size, alignof(void*));
}
void* operator new(std::size_t size, std::align_val_t align) {
  void* ptr = allocprobe::allocate(size, static_cast<std::size_t>(align));
  if (ptr == nullptr) throw std::bad_alloc();
  return ptr;
}
void* operator new(std::size_t size, std::align_val_t align,
                   const std::nothrow_t&) noexcept {
  return allocprobe::allocate(size, static_cast<std::size_t>(align));
}
void operator delete(void* ptr) noexcept { allocprobe::deallocate(ptr); }
void operator delete(void* ptr, std::size_t) noexcept { allocprobe::deallocate(ptr); }
void operator delete(void* ptr, std::align_val_t) noexcept {
  allocprobe::deallocate(ptr);
}
void operator delete(void* ptr, std::size_t, std::align_val_t) noexcept {
  allocprobe::deallocate(ptr);
}

namespace {

using namespace wf;
using namespace wf::physics;
using namespace wf::world;

constexpr std::uint64_t kSalt = 0xA11CE5ull;
constexpr std::uint64_t kSeed = 20261209ull;
constexpr std::uint64_t kGroundSalt = 0xFFFF0000ull;

PhysicsWorldConfig make_config() {
  PhysicsWorldConfig config;
  config.terrain_body_id_salt = terrain_body_id_salt_for_world(kSalt);
  return config;
}

std::unique_ptr<PhysicsWorld> make_physics() {
  auto created = PhysicsWorld::create(make_config());
  REQUIRE(created.ok());
  return std::move(created.value());
}

ShapeHandle make_box(PhysicsWorld& physics, float hx, float hy, float hz) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Box;
  desc.half_extents = Vec3{hx, hy, hz};
  auto handle = physics.request_shape(desc);
  REQUIRE(handle.ok());
  auto state = physics.wait_shape_ready(handle.value(), 10.0);
  REQUIRE(state.ok());
  REQUIRE(state.value() == ShapeState::Ready);
  return handle.value();
}

ShapeHandle make_plane(PhysicsWorld& physics) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Plane;
  desc.plane_normal = Vec3{0.0f, 1.0f, 0.0f};
  desc.plane_offset = 0.0f;
  auto handle = physics.request_shape(desc);
  REQUIRE(handle.ok());
  auto state = physics.wait_shape_ready(handle.value(), 10.0);
  REQUIRE(state.ok());
  REQUIRE(state.value() == ShapeState::Ready);
  return handle.value();
}

ShapeHandle make_capsule(PhysicsWorld& physics) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Capsule;
  desc.radius = 0.4f;
  desc.half_height = 0.5f;
  auto handle = physics.request_shape(desc);
  REQUIRE(handle.ok());
  auto state = physics.wait_shape_ready(handle.value(), 10.0);
  REQUIRE(state.ok());
  REQUIRE(state.value() == ShapeState::Ready);
  return handle.value();
}

BodyDesc dynamic_box(BodyId id, ShapeHandle shape, double x, double y, double z,
                     float half = 0.5f) {
  BodyDesc desc;
  desc.id = id;
  desc.type = BodyType::Dynamic;
  desc.position = WorldPosition{x, y, z};
  desc.shape = shape;
  desc.collider_half_extents = Vec3{half, half, half};
  desc.persistent = true;
  return desc;
}

void step_n(PhysicsWorld& physics, int steps) {
  for (int i = 0; i < steps; ++i) {
    physics.step_once();
  }
}

void activate_chunk(PhysicsWorld& physics, ChunkCoord coord,
                    std::uint64_t ground_tag = 0) {
  REQUIRE(physics.activate_region(coord).ok());
  const ShapeHandle plane = make_plane(physics);
  BodyDesc ground;
  ground.id = BodyId{kGroundSalt,
                     ground_tag * 100000ull +
                         static_cast<std::uint64_t>((coord.cx + 100) * 1000 +
                                                    (coord.cz + 100))};
  ground.type = BodyType::Static;
  ground.position = WorldPosition{coord.cx * 500.0 + 250.0, 0.0,
                                  coord.cz * 500.0 + 250.0};
  ground.shape = plane;
  ground.collider_half_extents = Vec3{250.0f, 1.0f, 250.0f};
  ground.persistent = false;
  REQUIRE(physics.register_body(ground).ok());
  REQUIRE(physics.mark_region_static_ready(coord).ok());
}

struct TestWorld {
  std::unique_ptr<WorldInstance> instance;
  std::unique_ptr<PhysicsWorld> physics;
  std::string save_dir;
};

TestWorld make_test_world(const char* tag) {
  TestWorld world;
  world.instance = WorldInstance::create("p3-test", kSeed, kSalt);
  world.physics = make_physics();
  auto dir = fs::make_temp_directory(tag);
  REQUIRE(dir.ok());
  world.save_dir = dir.value();
  return world;
}

CombinedLoadResult load_combined(const std::string& save_dir,
                                 PhysicsLoadReport* report = nullptr,
                                 const PhysicsLoadOptions& options = {}) {
  auto loaded = load_world_and_physics(save_dir, make_config(), options, nullptr,
                                       report);
  REQUIRE(loaded.ok());
  return std::move(loaded.value());
}

BodyState body_state(PhysicsWorld& physics, BodyId id) {
  auto state = physics.body_state(id);
  REQUIRE(state.ok());
  return state.value();
}

double displacement(const BodyState& a, const BodyState& b) {
  const double dx = a.position.x - b.position.x;
  const double dy = a.position.y - b.position.y;
  const double dz = a.position.z - b.position.z;
  return std::sqrt(dx * dx + dy * dy + dz * dz);
}

double speed_of(const BodyState& s) {
  return std::sqrt(static_cast<double>(s.linear_velocity.x) * s.linear_velocity.x +
                   static_cast<double>(s.linear_velocity.y) * s.linear_velocity.y +
                   static_cast<double>(s.linear_velocity.z) * s.linear_velocity.z);
}

// Builds the S4/S5 stack scene in chunk (0,0): a 10-box tower
// and a 5x5 pyramid (15 boxes), 1 m cubes. Returns body ids.
std::vector<BodyId> build_stacks(PhysicsWorld& physics) {
  const ShapeHandle box = make_box(physics, 0.5f, 0.5f, 0.5f);
  std::vector<BodyId> ids;
  std::uint64_t counter = 1;
  for (int i = 0; i < 10; ++i) {
    const BodyId id{43, counter++};
    REQUIRE(physics
                .register_body(dynamic_box(id, box, 250.0, 0.5 + i * 1.001, 250.0))
                .ok());
    ids.push_back(id);
  }
  for (int layer = 0; layer < 5; ++layer) {
    const int count = 5 - layer;
    for (int j = 0; j < count; ++j) {
      const BodyId id{43, counter++};
      const double x = 350.0 + (j - (count - 1) / 2.0) * 1.001;
      REQUIRE(physics
                  .register_body(
                      dynamic_box(id, box, x, 0.5 + layer * 1.001, 350.0))
                  .ok());
      ids.push_back(id);
    }
  }
  return ids;
}

bool all_sleeping(PhysicsWorld& physics, const std::vector<BodyId>& ids) {
  for (BodyId id : ids) {
    if (!body_state(physics, id).sleeping) return false;
  }
  return true;
}

void settle_to_sleep(PhysicsWorld& physics, const std::vector<BodyId>& ids,
                     int max_steps = 3600) {
  for (int i = 0; i < max_steps; ++i) {
    physics.step_once();
    if (i % 30 == 29 && all_sleeping(physics, ids)) return;
  }
  REQUIRE(all_sleeping(physics, ids));
}

std::map<BodyId, BodyState> snapshot_states(PhysicsWorld& physics,
                                            const std::vector<BodyId>& ids) {
  std::map<BodyId, BodyState> out;
  for (BodyId id : ids) out[id] = body_state(physics, id);
  return out;
}

// Rewrites the physics header file of an existing save with a
// transformed descriptor table and re-commits the world
// header so the manifest SHA-256 matches the new file. Used
// to craft tampered/migrated saves with valid outer integrity.
void rewrite_physics_header(
    const std::string& save_dir,
    const std::function<void(std::vector<ShapeDescriptorEntry>&)>& transform) {
  auto header = read_world_save_header(save_dir);
  REQUIRE(header.ok());
  const std::string physics_dir = fs::join_path(save_dir, "physics");
  auto bytes = fs::read_binary_file(fs::join_path(physics_dir, header.value().physics_header_file));
  REQUIRE(bytes.ok());
  auto parsed = parse_physics_header(bytes.value(), DescriptorBudgets{});
  REQUIRE(parsed.ok());
  std::vector<ShapeDescriptorEntry> entries = parsed.value().descriptors;
  transform(entries);
  auto serialized =
      serialize_physics_header(parsed.value().info, entries, DescriptorBudgets{});
  REQUIRE(serialized.ok());
  const std::string digest =
      sha256_hex(serialized.value().data(), serialized.value().size());
  const std::string name = "phys_header_" + digest.substr(0, 8) + ".wfphys";
  REQUIRE(fs::write_binary_file_atomic(fs::join_path(physics_dir, name),
                                       serialized.value())
              .ok());
  WorldSaveHeader updated = header.value();
  updated.physics_header_file = name;
  updated.physics_header_sha256 = digest;
  REQUIRE(commit_world_save_header(save_dir, updated).ok());
}

}  // namespace

// ---------------------------------------------------------------------------
// S8 crash injection (WF-M5-008 P3; WF-M6-005 Windows
// equivalent per docs/design/WIN_CRASH_INJECTION_DESIGN.md).
//
// Three-layer crash-point proof (design s.4.2): L1 exit
// evidence (SIGKILL / exit 137), L2 marker sequence (child
// appends each commit point to a marker file outside the
// save dir), L3 filesystem signature per node. Self-kill is
// the primary mode; parent-kill (TerminateProcess / SIGKILL
// from the harness after the marker lands) covers N7.
// Process-crash evidence only; power-loss stays NOT VERIFIED
// (TD-M5-008-01).
// ---------------------------------------------------------------------------
namespace {

struct ChildResult {
  bool crashed = false;   // terminated by injection (L1)
  int exit_code = -1;     // clean exit code when !crashed
  std::string stdout_text;
};

std::string crash_child_path() {
#if defined(_WIN32)
  wchar_t buf[MAX_PATH];
  const DWORD len = ::GetModuleFileNameW(nullptr, buf, MAX_PATH);
  REQUIRE(len > 0);
  return (std::filesystem::path(buf).parent_path() / "wf_save_crash_child.exe")
      .string();
#elif defined(__linux__)
  char exe_buf[4096];
  const ssize_t exe_len = ::readlink("/proc/self/exe", exe_buf, sizeof(exe_buf) - 1);
  REQUIRE(exe_len > 0);
  exe_buf[exe_len] = '\0';
  return std::filesystem::path(exe_buf).parent_path().string() +
         "/wf_save_crash_child";
#else
  return "";
#endif
}

// Runs the child to completion (self mode, or control modes).
// Child stdout is captured to a file next to the marker.
// No REQUIRE inside: this helper is called from a worker
// thread by the reader-race case, where a Catch2 failure
// would abort the whole test process (observed as
// 0xC0000409 on Windows). Setup failure returns exit -3,
// wait timeout terminates the child and returns exit -2;
// callers assert on the returned code with stdout evidence.
ChildResult run_crash_child(const std::string& child, const std::string& save_dir,
                            const std::string& point, const std::string& mode,
                            const std::string& marker_path,
                            int timeout_ms = 120000) {
  ChildResult result;
  result.exit_code = -3;
  const std::string stdout_path = marker_path + ".stdout";
#if defined(_WIN32)
  SECURITY_ATTRIBUTES sa{};
  sa.nLength = sizeof(sa);
  sa.bInheritHandle = TRUE;
  HANDLE out_file = ::CreateFileA(stdout_path.c_str(), GENERIC_WRITE,
                                  FILE_SHARE_READ, &sa, CREATE_ALWAYS,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
  if (out_file == INVALID_HANDLE_VALUE) return result;
  STARTUPINFOW si{};
  si.cb = sizeof(si);
  si.dwFlags = STARTF_USESTDHANDLES;
  si.hStdOutput = out_file;
  si.hStdError = out_file;
  si.hStdInput = ::GetStdHandle(STD_INPUT_HANDLE);
  PROCESS_INFORMATION pi{};
  const std::wstring cmdline =
      L"\"" + std::filesystem::path(child).wstring() + L"\" \"" +
      std::filesystem::path(save_dir).wstring() + L"\" " +
      std::filesystem::path(point).wstring() + L" " +
      std::filesystem::path(mode).wstring() + L" \"" +
      std::filesystem::path(marker_path).wstring() + L"\"";
  std::vector<wchar_t> cmd(cmdline.begin(), cmdline.end());
  cmd.push_back(L'\0');
  if (!::CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, TRUE, 0,
                        nullptr, nullptr, &si, &pi)) {
    ::CloseHandle(out_file);
    return result;
  }
  ::CloseHandle(out_file);
  const DWORD waited = ::WaitForSingleObject(
      pi.hProcess, static_cast<DWORD>(timeout_ms));
  if (waited != WAIT_OBJECT_0) {
    ::TerminateProcess(pi.hProcess, 137);
    ::WaitForSingleObject(pi.hProcess, 30000);
    ::CloseHandle(pi.hThread);
    ::CloseHandle(pi.hProcess);
    result.exit_code = -2;
    auto text = fs::read_binary_file(stdout_path);
    if (text) {
      result.stdout_text.assign(text.value().begin(), text.value().end());
    }
    return result;
  }
  DWORD code = 0;
  if (!::GetExitCodeProcess(pi.hProcess, &code)) {
    ::CloseHandle(pi.hThread);
    ::CloseHandle(pi.hProcess);
    return result;
  }
  ::CloseHandle(pi.hThread);
  ::CloseHandle(pi.hProcess);
  result.crashed = code == 137;
  result.exit_code = static_cast<int>(code);
#elif defined(__linux__)
  const pid_t pid = ::fork();
  if (pid < 0) return result;
  if (pid == 0) {
    const int fd = ::open(stdout_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd >= 0) {
      ::dup2(fd, STDOUT_FILENO);
      ::dup2(fd, STDERR_FILENO);
      ::close(fd);
    }
    ::execl(child.c_str(), child.c_str(), save_dir.c_str(), point.c_str(),
            mode.c_str(), marker_path.c_str(), static_cast<char*>(nullptr));
    ::_exit(127);
  }
  int status = 0;
  const auto deadline = std::chrono::steady_clock::now() +
                        std::chrono::milliseconds(timeout_ms);
  bool reaped = false;
  while (std::chrono::steady_clock::now() < deadline) {
    const pid_t done = ::waitpid(pid, &status, WNOHANG);
    if (done == pid) {
      reaped = true;
      break;
    }
    if (done < 0) break;
    ::usleep(10000);
  }
  if (!reaped) {
    ::kill(pid, SIGKILL);
    ::waitpid(pid, &status, 0);
    result.exit_code = -2;
    auto text = fs::read_binary_file(stdout_path);
    if (text) {
      result.stdout_text.assign(text.value().begin(), text.value().end());
    }
    return result;
  }
  result.crashed = WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL;
  result.exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
  auto text = fs::read_binary_file(stdout_path);
  if (text) {
    result.stdout_text.assign(text.value().begin(), text.value().end());
  }
  return result;
}

std::vector<std::string> read_marker_lines(const std::string& marker_path);

// Parent-kill mode (N7): start the child in "parent" mode,
// poll the marker until the target point lands, then kill
// the child externally and verify the exit evidence.
ChildResult run_crash_child_parent_kill(const std::string& child,
                                        const std::string& save_dir,
                                        const std::string& point,
                                        const std::string& marker_path) {
  ChildResult result;
#if defined(_WIN32)
  STARTUPINFOW si{};
  si.cb = sizeof(si);
  PROCESS_INFORMATION pi{};
  const std::wstring cmdline =
      L"\"" + std::filesystem::path(child).wstring() + L"\" \"" +
      std::filesystem::path(save_dir).wstring() + L"\" " +
      std::filesystem::path(point).wstring() + L" parent \"" +
      std::filesystem::path(marker_path).wstring() + L"\"";
  std::vector<wchar_t> cmd(cmdline.begin(), cmdline.end());
  cmd.push_back(L'\0');
  REQUIRE(::CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0,
                           nullptr, nullptr, &si, &pi));
  bool landed = false;
  for (int i = 0; i < 2400 && !landed; ++i) {  // 120 s budget (Debug node is slow)
    const auto lines = read_marker_lines(marker_path);
    landed = std::find(lines.begin(), lines.end(), point) != lines.end();
    if (!landed) ::Sleep(50);
  }
  REQUIRE(landed);
  REQUIRE(::TerminateProcess(pi.hProcess, 137));
  REQUIRE(::WaitForSingleObject(pi.hProcess, 30000) == WAIT_OBJECT_0);
  DWORD code = 0;
  REQUIRE(::GetExitCodeProcess(pi.hProcess, &code));
  ::CloseHandle(pi.hThread);
  ::CloseHandle(pi.hProcess);
  result.crashed = code == 137;
  result.exit_code = static_cast<int>(code);
#elif defined(__linux__)
  const pid_t pid = ::fork();
  REQUIRE(pid >= 0);
  if (pid == 0) {
    ::execl(child.c_str(), child.c_str(), save_dir.c_str(), point.c_str(),
            "parent", marker_path.c_str(), static_cast<char*>(nullptr));
    ::_exit(127);
  }
  bool landed = false;
  for (int i = 0; i < 600 && !landed; ++i) {
    auto marker = fs::read_binary_file(marker_path);
    if (marker) {
      const std::string text(marker.value().begin(), marker.value().end());
      landed = text.find(point) != std::string::npos;
    }
    if (!landed) ::usleep(50000);
  }
  REQUIRE(landed);
  REQUIRE(::kill(pid, SIGKILL) == 0);
  int status = 0;
  REQUIRE(::waitpid(pid, &status, 0) == pid);
  result.crashed = WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL;
  result.exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
  return result;
}

std::vector<std::string> read_marker_lines(const std::string& marker_path) {
  std::vector<std::string> lines;
  auto marker = fs::read_binary_file(marker_path);
  if (!marker) return lines;
  const std::string text(marker.value().begin(), marker.value().end());
  std::size_t pos = 0;
  while (pos < text.size()) {
    const std::size_t nl = text.find('\n', pos);
    const std::size_t end = nl == std::string::npos ? text.size() : nl;
    if (end > pos) lines.push_back(text.substr(pos, end - pos));
    pos = end + 1;
  }
  return lines;
}

// Canonical commit-point order (design s.3/s.4.2 L2).
const std::vector<std::string>& crash_point_order() {
  static const std::vector<std::string> order = {
      "content_pending", "content_progress", "content_flushed",
      "content_write",   "content_written",  "kept_validation",
      "content_synced",  "temp_header",      "header_replaced",
      "dir_persisted",   "gc"};
  return order;
}

void require_marker_sequence(const std::string& marker_path,
                             const std::string& target) {
  const auto lines = read_marker_lines(marker_path);
  std::string joined;
  for (const std::string& line : lines) {
    if (!joined.empty()) joined += ",";
    joined += line;
  }
  INFO("marker lines: " << joined);
  REQUIRE(!lines.empty());
  REQUIRE(lines.back() == target);
  const auto& order = crash_point_order();
  const auto target_it = std::find(order.begin(), order.end(), target);
  REQUIRE(target_it != order.end());
  for (auto it = order.begin(); it != target_it; ++it) {
    if (*it == "kept_validation" && target != "kept_validation") continue;
    INFO("marker predecessor: " << *it);
    REQUIRE(std::find(lines.begin(), lines.end(), *it) != lines.end());
  }
  for (auto it = target_it + 1; it != order.end(); ++it) {
    INFO("marker successor must be absent: " << *it);
    REQUIRE(std::find(lines.begin(), lines.end(), *it) == lines.end());
  }
}

std::string copy_save_case(const std::string& src, const char* tag) {
  auto dir = fs::make_temp_directory(tag);
  REQUIRE(dir.ok());
  const std::string case_dir = dir.value() + "/save";
  std::error_code ec;
  std::filesystem::copy(src, case_dir, std::filesystem::copy_options::recursive,
                        ec);
  REQUIRE(!ec);
  return case_dir;
}

bool physics_tmp_exists(const std::string& save_dir, const std::string& name) {
  return fs::file_exists(fs::join_path(fs::join_path(save_dir, "physics"), name));
}

// A1 (2026-12-18) unique temp sibling contract:
// "<path>.<pid>.<counter>.tmp" -- the header temp file is no
// longer the fixed legacy "world.wfsave.json.tmp". Match the
// naming contract (prefix + numeric pid/counter + ".tmp"
// suffix), not one exact name.
bool header_tmp_exists(const std::string& save_dir) {
  auto entries = fs::list_directory(save_dir);
  if (!entries) return false;
  const std::string prefix = "world.wfsave.json.";
  const std::string suffix = ".tmp";
  for (const std::string& name : entries.value()) {
    if (name.size() <= prefix.size() + suffix.size()) continue;
    if (name.rfind(prefix, 0) != 0) continue;
    if (name.substr(name.size() - suffix.size()) != suffix) continue;
    const std::string middle =
        name.substr(prefix.size(), name.size() - prefix.size() - suffix.size());
    const std::size_t dot = middle.find('.');
    if (dot == std::string::npos || dot == 0 || dot + 1 >= middle.size()) {
      continue;
    }
    const auto all_digits = [](const std::string& s) {
      return !s.empty() &&
             s.find_first_not_of("0123456789") == std::string::npos;
    };
    if (all_digits(middle.substr(0, dot)) &&
        all_digits(middle.substr(dot + 1))) {
      return true;
    }
  }
  return false;
}

std::string header_physics_file(const std::string& save_dir, ChunkCoord coord) {
  auto header = read_world_save_header(save_dir);
  REQUIRE(header.ok());
  return header.value().chunks.at(coord).physics_file;
}

void require_manifest_shas(const std::string& save_dir) {
  auto header = read_world_save_header(save_dir);
  REQUIRE(header.ok());
  const std::string physics_dir = fs::join_path(save_dir, "physics");
  for (const auto& [coord, entry] : header.value().chunks) {
    (void)coord;
    if (!entry.has_physics_file()) continue;
    auto bytes = fs::read_binary_file(fs::join_path(physics_dir, entry.physics_file));
    REQUIRE(bytes.ok());
    REQUIRE(sha256_hex(bytes.value().data(), bytes.value().size()) ==
            entry.physics_sha256);
  }
}

}  // namespace

TEST_CASE("p3 S8 crash injection at every commit node keeps old or new save",
          "[persistence]") {
#if !defined(__linux__) && !defined(_WIN32)
  SKIP("crash injection harness requires Linux or Windows process control");
#endif
  // Old save: one falling box per chunk (0,0) and (1,0), saved
  // mid-air at y=3. The child loads, steps 90 (boxes land,
  // y~0.5), and saves again, dying at the named commit node.
  TestWorld world = make_test_world("wf_p3_crash");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  activate_chunk(*world.physics, ChunkCoord{1, 0});
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  const BodyId box_a{43, 1};
  const BodyId box_b{43, 2};
  REQUIRE(world.physics->register_body(dynamic_box(box_a, box, 250.0, 3.0, 250.0)).ok());
  REQUIRE(world.physics->register_body(dynamic_box(box_b, box, 750.0, 3.0, 250.0)).ok());
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}, ChunkCoord{1, 0}})
              .ok());
  const std::string old_physics_file = header_physics_file(world.save_dir, {0, 0});

  const std::string child = crash_child_path();
  REQUIRE(fs::file_exists(child));

  struct Node {
    const char* point;
    bool expect_new;
  };
  const Node nodes[] = {
      {"content_pending", false},  {"content_progress", false},
      {"content_flushed", false},  {"content_write", false},
      {"content_written", false},  {"kept_validation", false},
      {"content_synced", false},   {"temp_header", false},
      {"header_replaced", true},   {"dir_persisted", true},
      {"gc", true},
  };

  auto classify = [&](const std::string& case_dir) {
    PhysicsLoadReport report;
    CombinedLoadResult loaded = load_combined(case_dir, &report);
    activate_chunk(*loaded.physics, ChunkCoord{0, 0}, 20);
    activate_chunk(*loaded.physics, ChunkCoord{1, 0}, 20);
    const double ya = body_state(*loaded.physics, box_a).position.y;
    const double yb = body_state(*loaded.physics, box_b).position.y;
    const bool is_old = std::abs(ya - 3.0) < 1e-9 && std::abs(yb - 3.0) < 1e-9;
    const bool is_new = ya < 1.0 && yb < 1.0;
    REQUIRE(is_old != is_new);
    return std::pair{is_new, std::move(loaded)};
  };

  for (const Node& node : nodes) {
    INFO("crash node: " << node.point);
    const std::string case_dir = copy_save_case(world.save_dir, "wf_p3_crash_case");
    const std::string marker = case_dir + ".marker";

    const ChildResult rc = run_crash_child(child, case_dir, node.point, "self", marker);
    // L1: injection crash, not a child infrastructure failure
    // (exit 3/4 would mean load/save failed before the node).
    REQUIRE(rc.crashed);
    // L2: marker sequence ends exactly at the target node.
    require_marker_sequence(marker, node.point);
    // L3: filesystem signature per node (design s.3).
    const std::string header_file = header_physics_file(case_dir, {0, 0});
    const std::string point = node.point;
    if (point == "content_pending") {
      REQUIRE(!physics_tmp_exists(case_dir, ".tmp_0"));
      REQUIRE(header_file == old_physics_file);
    } else if (point == "content_progress" || point == "content_flushed") {
      REQUIRE(physics_tmp_exists(case_dir, ".tmp_0"));
      REQUIRE(header_file == old_physics_file);
    } else if (point == "kept_validation") {
      REQUIRE(header_file == old_physics_file);
    } else if (point == "temp_header") {
      // A1 unique temp sibling, not the fixed legacy name.
      REQUIRE(header_tmp_exists(case_dir));
      REQUIRE(!fs::file_exists(
          fs::join_path(case_dir, "world.wfsave.json.tmp")));
      REQUIRE(header_file == old_physics_file);
    } else if (node.expect_new) {
      REQUIRE(header_file != old_physics_file);
    } else {
      REQUIRE(header_file == old_physics_file);
    }

    auto [is_new, loaded] = classify(case_dir);
    REQUIRE(is_new == node.expect_new);
    require_manifest_shas(case_dir);

    // N8: a fresh process loads the surviving save and
    // classifies it identically.
    const ChildResult fresh =
        run_crash_child(child, case_dir, "load_only", "self", marker);
    INFO("load_only child output: " << fresh.stdout_text);
    REQUIRE(!fresh.crashed);
    REQUIRE(fresh.exit_code == 0);
    REQUIRE(fresh.stdout_text.find(is_new ? "new" : "old") != std::string::npos);

    // A follow-up save succeeds and leaves no tmp leftovers
    // (N10: residue from the crash is reclaimed by GC).
    REQUIRE(save_world_and_physics(*loaded.instance, *loaded.physics, case_dir,
                                   {ChunkCoord{0, 0}, ChunkCoord{1, 0}})
                .ok());
    PhysicsLoadReport report;
    CombinedLoadResult reloaded = load_combined(case_dir, &report);
    REQUIRE(report.tmp_leftovers.empty());
  }

  // N7: parent-kill at representative nodes (open handle,
  // post-replace, GC).
  for (const Node& node :
       {Node{"content_progress", false}, Node{"header_replaced", true},
        Node{"gc", true}}) {
    INFO("parent-kill node: " << node.point);
    const std::string case_dir = copy_save_case(world.save_dir, "wf_p3_crash_pk");
    const std::string marker = case_dir + ".marker";
    const ChildResult rc =
        run_crash_child_parent_kill(child, case_dir, node.point, marker);
    REQUIRE(rc.crashed);
    require_marker_sequence(marker, node.point);
    auto [is_new, loaded] = classify(case_dir);
    REQUIRE(is_new == node.expect_new);
    require_manifest_shas(case_dir);
  }

  // Control: the child completes cleanly with no crash point.
  {
    const std::string case_dir = copy_save_case(world.save_dir, "wf_p3_crash_ctrl");
    const std::string marker = case_dir + ".marker";
    const ChildResult rc = run_crash_child(child, case_dir, "none", "self", marker);
    REQUIRE(!rc.crashed);
    REQUIRE(rc.exit_code == 0);
    auto [is_new, loaded] = classify(case_dir);
    REQUIRE(is_new);
  }
}

TEST_CASE("p3 S8 crash residue is identified and corrupt saves are handled",
          "[persistence]") {
#if !defined(__linux__) && !defined(_WIN32)
  SKIP("crash injection harness requires Linux or Windows process control");
#endif
  TestWorld world = make_test_world("wf_p3_crash_residue");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  activate_chunk(*world.physics, ChunkCoord{1, 0});
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  const BodyId box_a{43, 1};
  const BodyId box_b{43, 2};
  REQUIRE(world.physics->register_body(dynamic_box(box_a, box, 250.0, 3.0, 250.0)).ok());
  REQUIRE(world.physics->register_body(dynamic_box(box_b, box, 750.0, 3.0, 250.0)).ok());
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}, ChunkCoord{1, 0}})
              .ok());
  const std::string child = crash_child_path();
  REQUIRE(fs::file_exists(child));

  auto flip_byte = [](const std::string& path) {
    auto bytes = fs::read_binary_file(path);
    REQUIRE(bytes.ok());
    REQUIRE(!bytes.value().empty());
    bytes.value()[bytes.value().size() / 2] ^= 0xFF;
    REQUIRE(fs::write_binary_file_atomic(path, bytes.value()).ok());
  };

  // N10: planted residue is identified, never adopted, and
  // reclaimed by the next save's GC.
  {
    const std::string case_dir = copy_save_case(world.save_dir, "wf_p3_residue");
    const std::string planted_tmp =
        fs::join_path(fs::join_path(case_dir, "physics"), ".tmp_99");
    REQUIRE(fs::write_binary_file_atomic(
                planted_tmp, std::vector<std::uint8_t>{1, 2, 3, 4})
                .ok());
    const std::string planted_header =
        fs::join_path(case_dir, "world.wfsave.json.tmp");
    REQUIRE(fs::write_text_file_atomic(planted_header, "{\"schema_version\": 999}")
                .ok());
    PhysicsLoadReport report;
    CombinedLoadResult loaded = load_combined(case_dir, &report);
    REQUIRE(report.tmp_leftovers.size() >= 2);
    activate_chunk(*loaded.physics, ChunkCoord{0, 0}, 20);
    REQUIRE(std::abs(body_state(*loaded.physics, box_a).position.y - 3.0) < 1e-9);
    REQUIRE(save_world_and_physics(*loaded.instance, *loaded.physics, case_dir,
                                   {ChunkCoord{0, 0}, ChunkCoord{1, 0}})
                .ok());
    PhysicsLoadReport report2;
    CombinedLoadResult reloaded = load_combined(case_dir, &report2);
    REQUIRE(report2.tmp_leftovers.empty());
    REQUIRE(!fs::file_exists(planted_tmp));
    REQUIRE(!fs::file_exists(planted_header));
  }

  // C1: corruption before commit (flushed temp file flipped)
  // leaves the complete old save usable.
  {
    const std::string case_dir = copy_save_case(world.save_dir, "wf_p3_c1");
    const std::string marker = case_dir + ".marker";
    const ChildResult rc =
        run_crash_child(child, case_dir, "content_flushed", "self", marker);
    REQUIRE(rc.crashed);
    flip_byte(fs::join_path(fs::join_path(case_dir, "physics"), ".tmp_0"));
    CombinedLoadResult loaded = load_combined(case_dir);
    activate_chunk(*loaded.physics, ChunkCoord{0, 0}, 20);
    activate_chunk(*loaded.physics, ChunkCoord{1, 0}, 20);
    REQUIRE(std::abs(body_state(*loaded.physics, box_a).position.y - 3.0) < 1e-9);
    REQUIRE(std::abs(body_state(*loaded.physics, box_b).position.y - 3.0) < 1e-9);
  }

  // C2: corruption after commit (new physics file flipped)
  // rejects the whole save by name; no partial world.
  {
    const std::string case_dir = copy_save_case(world.save_dir, "wf_p3_c2");
    const std::string marker = case_dir + ".marker";
    const ChildResult rc =
        run_crash_child(child, case_dir, "header_replaced", "self", marker);
    REQUIRE(rc.crashed);
    const std::string new_file = header_physics_file(case_dir, {0, 0});
    flip_byte(fs::join_path(fs::join_path(case_dir, "physics"), new_file));
    auto loaded = load_world_and_physics(case_dir, make_config());
    REQUIRE(!loaded.ok());
  }
}

TEST_CASE("p3 S8 header replace is atomic for concurrent readers",
          "[persistence]") {
#if !defined(__linux__) && !defined(_WIN32)
  SKIP("crash injection harness requires Linux or Windows process control");
#endif
  // N4 reader race: the child saves in a loop (header
  // replaces) while this process repeatedly reads the header
  // and verifies manifest SHA self-consistency. Every read
  // must see a complete old or complete new header. The
  // child runs until this process has observed >= 10
  // distinct generations across >= 50 reads and creates the
  // stop file (a fixed round count proved too slow for the
  // 2-vCPU Windows node: 200 rounds exceeded the wait
  // budget under load, WF-M6-011).
  TestWorld world = make_test_world("wf_p3_reader_race");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  activate_chunk(*world.physics, ChunkCoord{1, 0});
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  REQUIRE(world.physics
              ->register_body(dynamic_box(BodyId{43, 1}, box, 250.0, 3.0, 250.0))
              .ok());
  REQUIRE(world.physics
              ->register_body(dynamic_box(BodyId{43, 2}, box, 750.0, 3.0, 250.0))
              .ok());
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}, ChunkCoord{1, 0}})
              .ok());
  const std::string child = crash_child_path();
  REQUIRE(fs::file_exists(child));
  const std::string marker = world.save_dir + ".marker";
  fs::register_temp_path(marker);
  fs::register_temp_path(marker + ".stop");
  fs::register_temp_path(marker + ".stdout");

  std::atomic<bool> child_done{false};
  std::atomic<int> child_exit{-1};
  std::string child_stdout;
  std::thread runner([&]() {
    const ChildResult rc = run_crash_child(child, world.save_dir, "loop_save",
                                           "self", marker, 300000);
    child_stdout = rc.stdout_text;
    child_exit.store(rc.exit_code);
    child_done.store(true);
  });

  int reads = 0;
  int torn = 0;
  // Distinct header generations observed: chunk physics
  // file names are content-addressed (resting bodies
  // reproduce identical names) and the world header's
  // simulation step does not advance with physics saves,
  // so generations are counted by the physics header file
  // name, whose content hash covers the physics step
  // index the child advances once per save round.
  std::set<std::string> generations;
  bool stop_written = false;
  const auto race_started = std::chrono::steady_clock::now();
  const std::string physics_dir = fs::join_path(world.save_dir, "physics");
  while (!child_done.load()) {
    if (!stop_written &&
        ((reads >= 50 && generations.size() >= 10) ||
         std::chrono::steady_clock::now() - race_started >
             std::chrono::seconds(240))) {
      REQUIRE(fs::write_text_file_atomic(marker + ".stop", "stop\n").ok());
      stop_written = true;
    }
    auto header = read_world_save_header(world.save_dir);
    if (!header) {
      // A transient open failure during replace is retried
      // once; a parse/SHA failure is a torn read.
      header = read_world_save_header(world.save_dir);
      if (!header) {
        ++torn;
        continue;
      }
    }
    generations.insert(header.value().physics_header_file);
    bool consistent = true;
    for (const auto& [coord, entry] : header.value().chunks) {
      (void)coord;
      if (!entry.has_physics_file()) continue;
      auto bytes =
          fs::read_binary_file(fs::join_path(physics_dir, entry.physics_file));
      if (!bytes ||
          sha256_hex(bytes.value().data(), bytes.value().size()) !=
              entry.physics_sha256) {
        // The file may have been GC'd by a newer commit
        // between the header read and the file read; re-read
        // the header and only fail if the same entry is
        // still referenced and still inconsistent.
        auto header2 = read_world_save_header(world.save_dir);
        if (header2 &&
            header2.value().chunks.at(coord).physics_file == entry.physics_file) {
          consistent = false;
        }
      }
    }
    if (!consistent) ++torn;
    ++reads;
  }
  runner.join();
  INFO("reader race reads=" << reads << " torn=" << torn
                            << " generations=" << generations.size());
  INFO("child stdout: " << child_stdout);
  REQUIRE(child_exit.load() == 0);
  REQUIRE(reads >= 50);
  REQUIRE(generations.size() >= 10);
  REQUIRE(torn == 0);
}

TEST_CASE("p3 S8 save failure leaves the old save intact", "[persistence]") {
  // Sync/write failure gate (design s.6.5): a save that fails
  // mid-transaction aborts by name and the previous save
  // still loads completely.
  TestWorld world = make_test_world("wf_p3_save_fail");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  activate_chunk(*world.physics, ChunkCoord{1, 0});
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  const BodyId box_a{43, 1};
  REQUIRE(world.physics->register_body(dynamic_box(box_a, box, 250.0, 3.0, 250.0)).ok());
  REQUIRE(world.physics->register_body(dynamic_box(BodyId{43, 2}, box, 750.0, 3.0, 250.0)).ok());
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}, ChunkCoord{1, 0}})
              .ok());
  step_n(*world.physics, 90);
  PhysicsSaveOptions options;
  options.faults.fail_after_n_files = 0;  // first content write fails
  auto failed = save_world_and_physics(*world.instance, *world.physics,
                                       world.save_dir,
                                       {ChunkCoord{0, 0}, ChunkCoord{1, 0}}, options);
  REQUIRE(!failed.ok());
  CombinedLoadResult loaded = load_combined(world.save_dir);
  activate_chunk(*loaded.physics, ChunkCoord{0, 0}, 20);
  REQUIRE(std::abs(body_state(*loaded.physics, box_a).position.y - 3.0) < 1e-9);
  require_manifest_shas(world.save_dir);
}

// Persistent ground slab (top at y=0) registered before save,
// so reference and loaded runs share the identical ground
// BodyId and solver ordering (no host-re-registration
// confound in trajectory comparisons).
void add_persistent_slab(PhysicsWorld& physics) {
  REQUIRE(physics.activate_region(ChunkCoord{0, 0}).ok());
  const ShapeHandle slab = make_box(physics, 250.0f, 0.5f, 250.0f);
  BodyDesc ground;
  ground.id = BodyId{43, 9000};
  ground.type = BodyType::Static;
  ground.position = WorldPosition{250.0, -0.5, 250.0};
  ground.shape = slab;
  ground.collider_half_extents = Vec3{250.0f, 0.5f, 250.0f};
  ground.persistent = true;
  REQUIRE(physics.register_body(ground).ok());
  REQUIRE(physics.mark_region_static_ready(ChunkCoord{0, 0}).ok());
}

void activate_loaded_slab(PhysicsWorld& physics) {
  REQUIRE(physics.activate_region(ChunkCoord{0, 0}).ok());
  REQUIRE(physics.mark_region_static_ready(ChunkCoord{0, 0}).ok());
}

TEST_CASE("p3 S4 asleep stack gates hold through disk round trip", "[persistence]") {
  TestWorld world = make_test_world("wf_p3_s4");
  add_persistent_slab(*world.physics);
  const std::vector<BodyId> ids = build_stacks(*world.physics);
  settle_to_sleep(*world.physics, ids);
  const auto saved_states = snapshot_states(*world.physics, ids);
  const double tower_top_saved = saved_states.at(BodyId{43, 10}).position.y;
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}})
              .ok());

  // Uninterrupted reference: 600 more steps.
  step_n(*world.physics, 600);
  const auto reference = snapshot_states(*world.physics, ids);
  REQUIRE(all_sleeping(*world.physics, ids));

  CombinedLoadResult loaded = load_combined(world.save_dir);
  activate_loaded_slab(*loaded.physics);
  // Pre-step restored state is bit-equal to the saved state.
  for (BodyId id : ids) {
    const BodyState restored = body_state(*loaded.physics, id);
    const BodyState& saved = saved_states.at(id);
    REQUIRE(restored.position.x == saved.position.x);
    REQUIRE(restored.position.y == saved.position.y);
    REQUIRE(restored.position.z == saved.position.z);
    REQUIRE(restored.sleeping);
  }
  // First step: displacement <= 2 mm, speed <= 0.02 m/s.
  loaded.physics->step_once();
  for (BodyId id : ids) {
    const BodyState now = body_state(*loaded.physics, id);
    REQUIRE(displacement(now, saved_states.at(id)) <= 0.002);
    REQUIRE(speed_of(now) <= 0.02);
  }
  // 10 s: displacement vs reference <= 1 cm, stack height
  // change <= 5 mm, no causeless wake at any checkpoint.
  for (int checkpoint = 0; checkpoint < 10; ++checkpoint) {
    step_n(*loaded.physics, 60);
    REQUIRE(all_sleeping(*loaded.physics, ids));
  }
  for (BodyId id : ids) {
    REQUIRE(displacement(body_state(*loaded.physics, id), reference.at(id)) <= 0.01);
  }
  const double tower_top_now = body_state(*loaded.physics, BodyId{43, 10}).position.y;
  REQUIRE(std::abs(tower_top_now - tower_top_saved) <= 0.005);
}

TEST_CASE("p3 S5 awake stack gates hold through disk round trip", "[persistence]") {
  TestWorld world = make_test_world("wf_p3_s5");
  add_persistent_slab(*world.physics);
  const std::vector<BodyId> ids = build_stacks(*world.physics);
  step_n(*world.physics, 30);  // mid-settle: awake, moving
  REQUIRE(!all_sleeping(*world.physics, ids));
  const auto saved_states = snapshot_states(*world.physics, ids);
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}})
              .ok());

  // Uninterrupted reference: first step, then run to sleep.
  world.physics->step_once();
  const auto reference_first = snapshot_states(*world.physics, ids);
  settle_to_sleep(*world.physics, ids);
  const auto reference = snapshot_states(*world.physics, ids);

  {
    auto hdr = read_world_save_header(world.save_dir);
    REQUIRE(hdr.ok());
    const auto& e = hdr.value().chunks.at(ChunkCoord{0, 0});
    auto disk = fs::read_binary_file(
        fs::join_path(fs::join_path(world.save_dir, "physics"), e.physics_file));
    REQUIRE(disk.ok());
    auto dp = parse_chunk_state(disk.value());
    REQUIRE(dp.ok());
    // The awake stack's solver warm state is on disk (the
    // mechanism behind the first-step gate below).
    REQUIRE(!dp.value().state.warm_entries.empty());
    REQUIRE(!dp.value().state.persistent_points.empty());
    INFO("S5 saved warm entries: " << dp.value().state.warm_entries.size());
    INFO("S5 saved persistent points: "
         << dp.value().state.persistent_points.size());
  }
  CombinedLoadResult loaded = load_combined(world.save_dir);
  activate_loaded_slab(*loaded.physics);
  loaded.physics->step_once();
  double max_first_step_divergence = 0.0;
  for (BodyId id : ids) {
    const BodyState now = body_state(*loaded.physics, id);
    // S5 gate: first-step state vs the uninterrupted
    // reference's first step within the S4 bounds (2 mm /
    // 0.02 m/s), even though the stack was awake at save.
    max_first_step_divergence =
        std::max(max_first_step_divergence, displacement(now, reference_first.at(id)));
    REQUIRE(displacement(now, reference_first.at(id)) <= 0.002);
    REQUIRE(std::abs(speed_of(now) - speed_of(reference_first.at(id))) <= 0.02);
    (void)saved_states;
  }
  INFO("S5 max first-step divergence (m): " << max_first_step_divergence);
  settle_to_sleep(*loaded.physics, ids);
  for (BodyId id : ids) {
    REQUIRE(displacement(body_state(*loaded.physics, id), reference.at(id)) <= 0.01);
  }
}

// ---------------------------------------------------------------------------
// S5-ROLL (OBS-M5-010-01, WF-M6-006): awake rolling-hull
// recovery gate per docs/design/S5_ROLL_RECOVERY_GATE.md.
// Gate values G0-G9 from design s.4.2 (slop-anchored, not
// derived from the disclosed 4.1983 mm measurement). The S5
// 2 mm resting gate above is unchanged.
// ---------------------------------------------------------------------------

// Deterministic hull point cloud (same LCG as
// tests/test_m5_integration.cpp hull_cloud).
std::vector<Vec3> roll_hull_cloud(std::uint32_t seed, int count, float radius) {
  std::vector<Vec3> points;
  std::uint32_t state = seed * 2654435761u + 1u;
  auto next = [&]() {
    state = state * 1664525u + 1013904223u;
    return static_cast<double>((state >> 8) & 0xFFFFFFu) / 16777216.0;
  };
  for (int i = 0; i < count; ++i) {
    const double theta = next() * 6.283185307179586;
    const double z = next() * 2.0 - 1.0;
    const double r = std::sqrt(std::max(0.0, 1.0 - z * z));
    points.push_back(Vec3{static_cast<float>(radius * r * std::cos(theta)),
                          static_cast<float>(radius * z),
                          static_cast<float>(radius * r * std::sin(theta))});
  }
  return points;
}

ShapeHandle make_roll_hull(PhysicsWorld& physics, std::uint32_t seed) {
  ShapeDesc desc;
  desc.kind = ShapeKind::ConvexHull;
  desc.points = roll_hull_cloud(seed, 140, 0.5f);
  auto handle = physics.request_shape(desc);
  REQUIRE(handle.ok());
  auto state = physics.wait_shape_ready(handle.value(), 10.0);
  REQUIRE(state.ok());
  REQUIRE(state.value() == ShapeState::Ready);
  return handle.value();
}

void add_roll_slab(PhysicsWorld& physics, ChunkCoord coord,
                   const PhysicsMaterial& material) {
  REQUIRE(physics.activate_region(coord).ok());
  const ShapeHandle slab = make_box(physics, 250.0f, 0.5f, 250.0f);
  BodyDesc ground;
  ground.id = BodyId{43, 9000 + static_cast<std::uint64_t>((coord.cx + 100) * 1000 +
                                                            (coord.cz + 100))};
  ground.type = BodyType::Static;
  ground.position = WorldPosition{coord.cx * 500.0 + 250.0, -0.5,
                                  coord.cz * 500.0 + 250.0};
  ground.shape = slab;
  ground.material = material;
  ground.collider_half_extents = Vec3{250.0f, 0.5f, 250.0f};
  ground.persistent = true;
  REQUIRE(physics.register_body(ground).ok());
  REQUIRE(physics.mark_region_static_ready(coord).ok());
}

BodyId roll_slab_id(ChunkCoord coord) {
  return BodyId{43, 9000 + static_cast<std::uint64_t>((coord.cx + 100) * 1000 +
                                                      (coord.cz + 100))};
}

double angular_speed_of(const BodyState& s) {
  return std::sqrt(static_cast<double>(s.angular_velocity.x) * s.angular_velocity.x +
                   static_cast<double>(s.angular_velocity.y) * s.angular_velocity.y +
                   static_cast<double>(s.angular_velocity.z) * s.angular_velocity.z);
}

double vec3_delta(const Vec3& a, const Vec3& b) {
  const double dx = static_cast<double>(a.x) - b.x;
  const double dy = static_cast<double>(a.y) - b.y;
  const double dz = static_cast<double>(a.z) - b.z;
  return std::sqrt(dx * dx + dy * dy + dz * dz);
}

double orientation_delta(const Quat& a, const Quat& b) {
  const double dot = std::abs(static_cast<double>(a.x) * b.x +
                              static_cast<double>(a.y) * b.y +
                              static_cast<double>(a.z) * b.z +
                              static_cast<double>(a.w) * b.w);
  return 2.0 * std::acos(std::min(1.0, dot));
}

struct RollMetrics {
  double dp = 0.0;
  double dtheta = 0.0;
  double dv = 0.0;
  double dw = 0.0;
  BodyId worst_dp_id = kInvalidBodyId;
};

RollMetrics roll_metrics(const std::map<BodyId, BodyState>& restored,
                         const std::map<BodyId, BodyState>& reference) {
  RollMetrics m;
  for (const auto& [id, ref] : reference) {
    const BodyState& got = restored.at(id);
    const double dp = displacement(got, ref);
    if (dp > m.dp) {
      m.dp = dp;
      m.worst_dp_id = id;
    }
    m.dtheta = std::max(m.dtheta, orientation_delta(got.orientation, ref.orientation));
    m.dv = std::max(m.dv, vec3_delta(got.linear_velocity, ref.linear_velocity));
    m.dw = std::max(m.dw, vec3_delta(got.angular_velocity, ref.angular_velocity));
  }
  return m;
}

// Full-field bitwise state comparison (design s.5.1). Shape
// handles are world-local and remapped on recook, so shape
// identity is covered by the material/extent fields plus the
// re-serialization byte check (s.5.2), not the handle value.
bool roll_bodies_bit_equal(const PhysicsBodyRecord& a, const PhysicsBodyRecord& b) {
  return a.id == b.id && a.type == b.type && a.position.x == b.position.x &&
         a.position.y == b.position.y && a.position.z == b.position.z &&
         a.orientation.x == b.orientation.x && a.orientation.y == b.orientation.y &&
         a.orientation.z == b.orientation.z && a.orientation.w == b.orientation.w &&
         a.material.static_friction == b.material.static_friction &&
         a.material.dynamic_friction == b.material.dynamic_friction &&
         a.material.restitution == b.material.restitution &&
         a.material.density == b.material.density &&
         a.filter.layer == b.filter.layer && a.filter.mask == b.filter.mask &&
         a.linear_velocity.x == b.linear_velocity.x &&
         a.linear_velocity.y == b.linear_velocity.y &&
         a.linear_velocity.z == b.linear_velocity.z &&
         a.angular_velocity.x == b.angular_velocity.x &&
         a.angular_velocity.y == b.angular_velocity.y &&
         a.angular_velocity.z == b.angular_velocity.z &&
         a.sleeping == b.sleeping &&
         a.sleep_timer_seconds == b.sleep_timer_seconds &&
         a.collider_half_extents.x == b.collider_half_extents.x &&
         a.collider_half_extents.y == b.collider_half_extents.y &&
         a.collider_half_extents.z == b.collider_half_extents.z &&
         a.character == b.character &&
         a.character_interaction.has_value() == b.character_interaction.has_value() &&
         a.character_state.has_value() == b.character_state.has_value();
}

void require_roll_states_bit_equal(const PhysicsChunkState& a,
                                   const PhysicsChunkState& b) {
  REQUIRE(a.version == b.version);
  REQUIRE(a.coord == b.coord);
  REQUIRE(a.bodies.size() == b.bodies.size());
  for (std::size_t i = 0; i < a.bodies.size(); ++i) {
    INFO("body index " << i << " id " << a.bodies[i].id.high << "/"
                       << a.bodies[i].id.low);
    REQUIRE(roll_bodies_bit_equal(a.bodies[i], b.bodies[i]));
  }
  REQUIRE(a.warm_entries.size() == b.warm_entries.size());
  for (std::size_t i = 0; i < a.warm_entries.size(); ++i) {
    const auto& x = a.warm_entries[i];
    const auto& y = b.warm_entries[i];
    INFO("warm entry " << i);
    REQUIRE(x.key == y.key);
    REQUIRE(x.normal_impulse == y.normal_impulse);
    REQUIRE(x.tangent1_impulse == y.tangent1_impulse);
    REQUIRE(x.tangent2_impulse == y.tangent2_impulse);
    REQUIRE(x.surface_revision_a == y.surface_revision_a);
    REQUIRE(x.surface_revision_b == y.surface_revision_b);
  }
  REQUIRE(a.persistent_points.size() == b.persistent_points.size());
  for (std::size_t i = 0; i < a.persistent_points.size(); ++i) {
    const auto& x = a.persistent_points[i];
    const auto& y = b.persistent_points[i];
    INFO("persistent point " << i);
    REQUIRE(x.key == y.key);
    REQUIRE(x.pair_a == y.pair_a);
    REQUIRE(x.pair_b == y.pair_b);
    REQUIRE(x.sub_a == y.sub_a);
    REQUIRE(x.sub_b == y.sub_b);
    REQUIRE(x.feature_id == y.feature_id);
    REQUIRE(x.normal == y.normal);
    REQUIRE(x.anchor_a == y.anchor_a);
    REQUIRE(x.anchor_b == y.anchor_b);
    REQUIRE(x.separation == y.separation);
    REQUIRE(x.world_anchor_a == y.world_anchor_a);
    REQUIRE(x.world_anchor_b == y.world_anchor_b);
    REQUIRE(x.surface_revision_a == y.surface_revision_a);
    REQUIRE(x.surface_revision_b == y.surface_revision_b);
  }
}

// Capture-point envelope (design s.3.2): proves the scene is
// genuinely awake-rolling-grounded, so a failure here is a
// scene-construction failure, not a gate verdict.
bool roll_envelope_holds(PhysicsWorld& physics, const std::vector<BodyId>& ids,
                         ChunkCoord coord, BodyId slab_id) {
  int rolling = 0;
  for (BodyId id : ids) {
    const BodyState s = body_state(physics, id);
    INFO("envelope body " << id.low << " v=" << speed_of(s)
                          << " w=" << angular_speed_of(s)
                          << " sleeping=" << s.sleeping << " y=" << s.position.y);
    if (s.sleeping) return false;
    if (speed_of(s) > 0.60 || angular_speed_of(s) > 2.0) return false;
    if (speed_of(s) >= 0.10 && angular_speed_of(s) >= 0.20) ++rolling;
  }
  if (rolling < 4) return false;
  auto captured = physics.capture_chunk_state(coord);
  if (!captured.ok()) return false;
  if (captured.value().warm_entries.empty() ||
      captured.value().persistent_points.empty()) {
    return false;
  }
  std::map<BodyId, int> grounded;
  for (const auto& p : captured.value().persistent_points) {
    const bool a_slab = p.pair_a == slab_id;
    const bool b_slab = p.pair_b == slab_id;
    if (a_slab == b_slab) return false;  // hull-hull or slab-slab: isolation broken
    grounded[a_slab ? p.pair_b : p.pair_a]++;
  }
  for (BodyId id : ids) {
    if (grounded[id] == 0) return false;
  }
  return true;
}

struct RollRunResult {
  RollMetrics m1;
  RollMetrics m120;
  int sleep_steps_restored = -1;
  int sleep_steps_reference = -1;
  double steady_dp = 0.0;
};

// Runs one rolling scene end to end and asserts G0-G7.
// `pre_steps` is searched in [150, 300] for the first step
// where the s.3.2 envelope holds (friction cells settle at
// different rates; the envelope, not the step count, defines
// the gate's applicability domain).
RollRunResult run_roll_scene(const char* tag, const PhysicsMaterial& material,
                             bool check_gates) {
  TestWorld world = make_test_world(tag);
  add_roll_slab(*world.physics, ChunkCoord{0, 0}, material);
  std::vector<BodyId> ids;
  for (int i = 0; i < 6; ++i) {
    const ShapeHandle hull = make_roll_hull(*world.physics, 300 + i);
    BodyDesc desc;
    desc.id = BodyId{43, static_cast<std::uint64_t>(100 + i)};
    desc.type = BodyType::Dynamic;
    // Rolling entry (design s.3.2 envelope is the gate's
    // applicability definition): hulls spawn grounded with
    // rolling velocity. A y=2.0 drop onto the box slab
    // sleeps before step 240 (measured), which cannot meet
    // the awake-rolling envelope; the drop variant is
    // covered by the impact arm instead.
    desc.position = WorldPosition{240.0 + i * 2.0, 0.5, 250.0};
    desc.shape = hull;
    desc.material = material;
    desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
    desc.persistent = true;
    desc.linear_velocity = Vec3{0.45f, 0.0f, 0.0f};
    desc.angular_velocity = Vec3{0.0f, 0.0f, -0.9f};
    REQUIRE(world.physics->register_body(desc).ok());
    ids.push_back(desc.id);
  }
  int capture_step = -1;
  int envelope_streak = 0;
  for (int step = 0; step < 900; ++step) {
    world.physics->step_once();
    if (step + 1 >= 15 && (step + 1) % 5 == 0) {
      // Require the envelope to hold at two consecutive
      // checks: capture in a stable rolling phase, not on a
      // transient facet transition (witness-flip prone).
      if (roll_envelope_holds(*world.physics, ids, ChunkCoord{0, 0},
                              roll_slab_id(ChunkCoord{0, 0}))) {
        if (++envelope_streak >= 2) {
          capture_step = step + 1;
          break;
        }
      } else {
        envelope_streak = 0;
      }
    }
  }
  INFO("capture step: " << capture_step);
  if (capture_step < 0) {
    for (BodyId id : ids) {
      const BodyState s = body_state(*world.physics, id);
      WARN("envelope-fail body " << id.low << " v=" << speed_of(s)
                                 << " w=" << angular_speed_of(s)
                                 << " sleeping=" << s.sleeping
                                 << " y=" << s.position.y);
    }
  }
  REQUIRE(capture_step > 0);  // scene validity, not a gate verdict
  auto original_capture = world.physics->capture_chunk_state(ChunkCoord{0, 0});
  REQUIRE(original_capture.ok());
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}})
              .ok());

  // G0 s.5.2: staged captured state re-serializes to the
  // exact disk bytes.
  auto hdr = read_world_save_header(world.save_dir);
  REQUIRE(hdr.ok());
  const auto& entry = hdr.value().chunks.at(ChunkCoord{0, 0});
  auto disk = fs::read_binary_file(
      fs::join_path(fs::join_path(world.save_dir, "physics"), entry.physics_file));
  REQUIRE(disk.ok());
  auto parsed = parse_chunk_state(disk.value());
  REQUIRE(parsed.ok());

  // Reference: uninterrupted continuation.
  world.physics->step_once();
  {
    const SolverMetrics m = world.physics->solver_metrics();
    INFO("first-step metrics ref: constraints=" << m.constraints
         << " islands=" << m.islands << " substeps=" << m.substeps_used
         << " vel_iter=" << m.velocity_iterations_used
         << " warm_hits=" << m.warm_start_hits
         << " warm_misses=" << m.warm_start_misses
         << " points=" << m.points_solved);
  }
  const auto reference_first = snapshot_states(*world.physics, ids);
  step_n(*world.physics, 119);
  const auto reference_120 = snapshot_states(*world.physics, ids);
  int reference_sleep = -1;
  for (int s = 121; s <= 900; ++s) {
    world.physics->step_once();
    if (all_sleeping(*world.physics, ids)) {
      reference_sleep = s;
      break;
    }
  }
  const auto reference_steady = snapshot_states(*world.physics, ids);

  CombinedLoadResult loaded = load_combined(world.save_dir);
  REQUIRE(loaded.physics->has_captured_state(ChunkCoord{0, 0}));
  auto staged = loaded.physics->captured_state(ChunkCoord{0, 0});
  REQUIRE(staged.has_value());
  // G0 s.5.1: original capture vs staged state, full-field.
  require_roll_states_bit_equal(original_capture.value(), staged.value());
  auto reserialized = serialize_chunk_state(staged.value(), parsed.value().header.salt_check,
                                            parsed.value().header.step_index);
  REQUIRE(reserialized.ok());
  // Compare through a bool: Catch2 stringifies REQUIRE
  // operands under -s, and printing multi-KB binary vectors
  // can throw inside the reporter.
  const bool reserialize_matches_disk = reserialized.value() == disk.value();
  if (!reserialize_matches_disk) {
    const auto& a = reserialized.value();
    const auto& b = disk.value();
    std::size_t diff = 0;
    while (diff < std::min(a.size(), b.size()) && a[diff] == b[diff]) ++diff;
    WARN("reserialize mismatch: sizes " << a.size() << " vs " << b.size()
                                        << " first diff at byte " << diff);
  }
  REQUIRE(reserialize_matches_disk);

  REQUIRE(loaded.physics->activate_region(ChunkCoord{0, 0}).ok());
  REQUIRE(loaded.physics->mark_region_static_ready(ChunkCoord{0, 0}).ok());
  // G0 s.5.3: pre-step re-capture equals the original capture
  // (warm entries + persistent points materialized).
  auto recaptured = loaded.physics->capture_chunk_state(ChunkCoord{0, 0});
  REQUIRE(recaptured.ok());
  require_roll_states_bit_equal(original_capture.value(), recaptured.value());

  loaded.physics->step_once();
  {
    const SolverMetrics m = loaded.physics->solver_metrics();
    INFO("first-step metrics rst: constraints=" << m.constraints
         << " islands=" << m.islands << " substeps=" << m.substeps_used
         << " vel_iter=" << m.velocity_iterations_used
         << " warm_hits=" << m.warm_start_hits
         << " warm_misses=" << m.warm_start_misses
         << " points=" << m.points_solved);
  }
  RollRunResult result;
  result.m1 = roll_metrics(snapshot_states(*loaded.physics, ids), reference_first);
  step_n(*loaded.physics, 119);
  result.m120 = roll_metrics(snapshot_states(*loaded.physics, ids), reference_120);
  int restored_sleep = -1;
  for (int s = 121; s <= 900; ++s) {
    loaded.physics->step_once();
    if (all_sleeping(*loaded.physics, ids)) {
      restored_sleep = s;
      break;
    }
  }
  result.sleep_steps_restored = restored_sleep;
  result.sleep_steps_reference = reference_sleep;
  result.steady_dp =
      roll_metrics(snapshot_states(*loaded.physics, ids), reference_steady).dp;
  // No causeless wake in the 60 steps after both sleep.
  if (restored_sleep > 0 && reference_sleep > 0) {
    step_n(*loaded.physics, 60);
    REQUIRE(all_sleeping(*loaded.physics, ids));
  }

  INFO("dp1=" << result.m1.dp << " dtheta1=" << result.m1.dtheta
              << " dv1=" << result.m1.dv << " dw1=" << result.m1.dw
              << " worst=" << result.m1.worst_dp_id.low);
  INFO("dp120=" << result.m120.dp << " dtheta120=" << result.m120.dtheta
                << " dv120=" << result.m120.dv);
  INFO("sleep restored=" << restored_sleep << " reference=" << reference_sleep
                         << " steady_dp=" << result.steady_dp);
  if (check_gates) {
    REQUIRE(result.m1.dp <= 0.005);        // G1
    REQUIRE(result.m1.dtheta <= 0.010);    // G2
    REQUIRE(result.m1.dv <= 0.05);         // G3
    REQUIRE(result.m1.dw <= 0.10);         // G3
    // G4/G5/G7: hard gates. These pass bitwise (dp120=0)
    // since the WF-M6-006 restore-republish fix: the first
    // restored substep republishes contacts from the
    // restored poses, reproducing the reference trajectory
    // exactly (see run_dynamics_substep).
    REQUIRE(result.m120.dp <= 0.003);      // G4
    REQUIRE(result.m120.dp <= 0.75 * result.m1.dp);  // G4 contraction
    REQUIRE(result.m120.dtheta <= 0.020);  // G5
    REQUIRE(result.m120.dv <= 0.05);       // G5
    REQUIRE(restored_sleep > 0);           // G6 (<=900 by loop bound)
    REQUIRE(reference_sleep > 0);          // G6
    REQUIRE(result.steady_dp <= 0.010);    // G7
  }
  return result;
}

TEST_CASE("p3 S5-ROLL hull cook is bitwise reproducible from canonical bytes",
          "[physics][persistence]") {
  ShapeDesc desc;
  desc.kind = ShapeKind::ConvexHull;
  desc.points = roll_hull_cloud(0xA17E5u, 140, 0.5f);
  auto cooked_a = cook_shape(desc, nullptr);
  REQUIRE(cooked_a.ok());
  // Canonical round trip: serialize descriptor, parse back, cook.
  const std::vector<std::uint8_t> bytes = canonical_shape_bytes(desc);
  auto parsed = parse_canonical_shape_bytes(bytes.data(), bytes.size());
  REQUIRE(parsed.ok());
  auto cooked_b = cook_shape(parsed.value(), nullptr);
  REQUIRE(cooked_b.ok());
  const CookedShape& a = *cooked_a.value();
  const CookedShape& b = *cooked_b.value();
  REQUIRE(a.hull_vertices.size() == b.hull_vertices.size());
  REQUIRE(a.hull_faces.size() == b.hull_faces.size());
  for (std::size_t i = 0; i < a.hull_vertices.size(); ++i) {
    REQUIRE(a.hull_vertices[i].x == b.hull_vertices[i].x);
    REQUIRE(a.hull_vertices[i].y == b.hull_vertices[i].y);
    REQUIRE(a.hull_vertices[i].z == b.hull_vertices[i].z);
  }
  for (std::size_t i = 0; i < a.hull_faces.size(); ++i) {
    REQUIRE(a.hull_faces[i].vertices == b.hull_faces[i].vertices);
    REQUIRE(a.hull_faces[i].normal.x == b.hull_faces[i].normal.x);
    REQUIRE(a.hull_faces[i].normal.y == b.hull_faces[i].normal.y);
    REQUIRE(a.hull_faces[i].normal.z == b.hull_faces[i].normal.z);
    REQUIRE(a.hull_faces[i].offset == b.hull_faces[i].offset);
  }
  REQUIRE(a.mass.volume == b.mass.volume);
  REQUIRE(a.mass.center_of_mass.x == b.mass.center_of_mass.x);
}

TEST_CASE("p3 S5-ROLL awake rolling hull recovery gates hold through disk round trip",
          "[persistence]") {
  struct Cell {
    const char* name;
    float static_friction;
    float dynamic_friction;
    float restitution;
  };
  const Cell cell = GENERATE(Cell{"M1", 0.10f, 0.10f, 0.0f}, Cell{"M2", 0.50f, 0.50f, 0.0f},
                             Cell{"M3", 1.00f, 0.80f, 0.0f}, Cell{"M4", 0.50f, 0.50f, 0.3f},
                             Cell{"M5", 0.50f, 0.50f, 0.6f}, Cell{"M6", 0.10f, 0.10f, 0.6f});
  INFO("material cell " << cell.name);
  PhysicsMaterial material;
  material.static_friction = cell.static_friction;
  material.dynamic_friction = cell.dynamic_friction;
  material.restitution = cell.restitution;
  run_roll_scene("wf_p3_s5roll", material, true);
}

TEST_CASE("p3 S5-ROLL cold control attributes warm-path effectiveness",
          "[persistence]") {
  // Warm arm first, then rewrite the chunk with zeroed warm
  // state and measure the cold arm on the same scene. M2 is
  // the design's attribution cell; M6 is included because
  // its first-step gates fail and §7.3 attribution decides
  // warm-path defect vs phase difference there.
  const auto cell = GENERATE(
      std::make_pair("M2", PhysicsMaterial{0.5f, 0.5f, 0.0f, 1000.0f}),
      std::make_pair("M6", PhysicsMaterial{0.1f, 0.1f, 0.6f, 1000.0f}));
  INFO("cold cell " << cell.first);
  const PhysicsMaterial material = cell.second;
  TestWorld world = make_test_world("wf_p3_s5roll_cold");
  add_roll_slab(*world.physics, ChunkCoord{0, 0}, material);
  std::vector<BodyId> ids;
  for (int i = 0; i < 6; ++i) {
    const ShapeHandle hull = make_roll_hull(*world.physics, 300 + i);
    BodyDesc desc;
    desc.id = BodyId{43, static_cast<std::uint64_t>(100 + i)};
    desc.type = BodyType::Dynamic;
    // Rolling entry (design s.3.2 envelope is the gate's
    // applicability definition): hulls spawn grounded with
    // rolling velocity. A y=2.0 drop onto the box slab
    // sleeps before step 240 (measured), which cannot meet
    // the awake-rolling envelope; the drop variant is
    // covered by the impact arm instead.
    desc.position = WorldPosition{240.0 + i * 2.0, 0.5, 250.0};
    desc.shape = hull;
    desc.material = material;
    desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
    desc.persistent = true;
    desc.linear_velocity = Vec3{0.45f, 0.0f, 0.0f};
    desc.angular_velocity = Vec3{0.0f, 0.0f, -0.9f};
    REQUIRE(world.physics->register_body(desc).ok());
    ids.push_back(desc.id);
  }
  int capture_step = -1;
  int envelope_streak = 0;
  for (int step = 0; step < 900; ++step) {
    world.physics->step_once();
    if (step + 1 >= 20 && (step + 1) % 5 == 0) {
      if (roll_envelope_holds(*world.physics, ids, ChunkCoord{0, 0},
                              roll_slab_id(ChunkCoord{0, 0}))) {
        if (++envelope_streak >= 2) {
          capture_step = step + 1;
          break;
        }
      } else {
        envelope_streak = 0;
      }
    }
  }
  REQUIRE(capture_step > 0);
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}})
              .ok());
  world.physics->step_once();
  const auto reference_first = snapshot_states(*world.physics, ids);

  auto first_step_dp = [&](const std::string& dir) {
    CombinedLoadResult loaded = load_combined(dir);
    REQUIRE(loaded.physics->activate_region(ChunkCoord{0, 0}).ok());
    REQUIRE(loaded.physics->mark_region_static_ready(ChunkCoord{0, 0}).ok());
    loaded.physics->step_once();
    return roll_metrics(snapshot_states(*loaded.physics, ids), reference_first).dp;
  };
  const double warm_dp1 = first_step_dp(world.save_dir);

  // Cold rewrite: zero warm_entries + persistent_points,
  // re-serialize with the file's salt/step, recommit manifest.
  auto hdr = read_world_save_header(world.save_dir);
  REQUIRE(hdr.ok());
  const std::string physics_dir = fs::join_path(world.save_dir, "physics");
  const auto& entry = hdr.value().chunks.at(ChunkCoord{0, 0});
  auto disk = fs::read_binary_file(fs::join_path(physics_dir, entry.physics_file));
  REQUIRE(disk.ok());
  auto parsed = parse_chunk_state(disk.value());
  REQUIRE(parsed.ok());
  PhysicsChunkState cold = parsed.value().state;
  cold.warm_entries.clear();
  cold.persistent_points.clear();
  auto serialized = serialize_chunk_state(cold, parsed.value().header.salt_check,
                                          parsed.value().header.step_index);
  REQUIRE(serialized.ok());
  const std::string digest =
      sha256_hex(serialized.value().data(), serialized.value().size());
  const std::string name = "phys_0_0_" + digest.substr(0, 8) + ".wfphys";
  REQUIRE(fs::write_binary_file_atomic(fs::join_path(physics_dir, name),
                                       serialized.value())
              .ok());
  WorldSaveHeader updated = hdr.value();
  updated.chunks.at(ChunkCoord{0, 0}).physics_file = name;
  updated.chunks.at(ChunkCoord{0, 0}).physics_sha256 = digest;
  REQUIRE(commit_world_save_header(world.save_dir, updated).ok());
  const double cold_dp1 = first_step_dp(world.save_dir);

  const double ratio = warm_dp1 > 0.0 ? cold_dp1 / warm_dp1 : 0.0;
  INFO("warm dp1=" << warm_dp1 << " cold dp1=" << cold_dp1 << " ratio=" << ratio);
  // Design s.7.3: warm/cold near-equal AND both over G1 means
  // the warm recovery path is not effective (defect, not a
  // gate adjustment). The cold arm itself has no pass gate.
  REQUIRE(!(ratio < 1.5 && warm_dp1 > 0.005));
}

TEST_CASE("p3 S5-ROLL dual load restore determinism is bitwise",
          "[physics][persistence]") {
  // §7 discriminator: two independent loads of the same save
  // must reproduce identical trajectories bitwise. If this
  // holds while restored-vs-reference diverges (G4/G7), the
  // divergence source is ULP-level input sensitivity in
  // manifold witness generation amplified by rolling facet
  // chaos, not restore nondeterminism or capture loss.
  const PhysicsMaterial material{0.5f, 0.5f, 0.0f, 1000.0f};
  TestWorld world = make_test_world("wf_p3_roll_dualload");
  const BodyId slab_id = roll_slab_id(ChunkCoord{0, 0});
  add_roll_slab(*world.physics, ChunkCoord{0, 0}, material);
  std::vector<BodyId> ids;
  for (int i = 0; i < 6; ++i) {
    const ShapeHandle hull =
        make_roll_hull(*world.physics, 300 + i);
    BodyDesc desc;
    desc.id = BodyId{43, static_cast<std::uint64_t>(100 + i)};
    desc.type = BodyType::Dynamic;
    desc.position = WorldPosition{240.0 + i * 2.0, 0.5, 250.0};
    desc.shape = hull;
    desc.material = material;
    desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
    desc.persistent = true;
    desc.linear_velocity = Vec3{0.45f, 0.0f, 0.0f};
    desc.angular_velocity = Vec3{0.0f, 0.0f, -0.9f};
    REQUIRE(world.physics->register_body(desc).ok());
    ids.push_back(desc.id);
  }
  int capture_step = -1;
  for (int step = 0; step < 900; ++step) {
    world.physics->step_once();
    if (step + 1 >= 20 && (step + 1) % 5 == 0 &&
        roll_envelope_holds(*world.physics, ids, ChunkCoord{0, 0}, slab_id)) {
      capture_step = step + 1;
      break;
    }
  }
  REQUIRE(capture_step > 0);
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}})
              .ok());

  auto load_and_run = [&]() {
    CombinedLoadResult loaded = load_combined(world.save_dir);
    REQUIRE(loaded.physics->activate_region(ChunkCoord{0, 0}).ok());
    REQUIRE(loaded.physics->mark_region_static_ready(ChunkCoord{0, 0}).ok());
    step_n(*loaded.physics, 120);
    return snapshot_states(*loaded.physics, ids);
  };
  const auto run_a = load_and_run();
  const auto run_b = load_and_run();
  for (BodyId id : ids) {
    const BodyState& a = run_a.at(id);
    const BodyState& b = run_b.at(id);
    REQUIRE(a.position.x == b.position.x);
    REQUIRE(a.position.y == b.position.y);
    REQUIRE(a.position.z == b.position.z);
    REQUIRE(a.orientation.x == b.orientation.x);
    REQUIRE(a.orientation.y == b.orientation.y);
    REQUIRE(a.orientation.z == b.orientation.z);
    REQUIRE(a.orientation.w == b.orientation.w);
    REQUIRE(a.linear_velocity.x == b.linear_velocity.x);
    REQUIRE(a.linear_velocity.y == b.linear_velocity.y);
    REQUIRE(a.linear_velocity.z == b.linear_velocity.z);
    REQUIRE(a.angular_velocity.x == b.angular_velocity.x);
    REQUIRE(a.angular_velocity.y == b.angular_velocity.y);
    REQUIRE(a.angular_velocity.z == b.angular_velocity.z);
    REQUIRE(a.sleeping == b.sleeping);
  }
}

TEST_CASE("p3 S5-ROLL free-fall impact arm is bitwise before contact",
          "[persistence]") {
  const float restitution = GENERATE(0.0f, 0.6f);
  PhysicsMaterial material;
  material.restitution = restitution;
  TestWorld world = make_test_world("wf_p3_s5roll_impact");
  add_roll_slab(*world.physics, ChunkCoord{0, 0}, material);
  const ShapeHandle hull = make_roll_hull(*world.physics, 300);
  const BodyId id{43, 100};
  BodyDesc desc;
  desc.id = id;
  desc.type = BodyType::Dynamic;
  desc.position = WorldPosition{250.0, 1.2, 250.0};
  desc.shape = hull;
  desc.material = material;
  desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  desc.persistent = true;
  desc.linear_velocity = Vec3{0.0f, -2.0f, 0.0f};
  REQUIRE(world.physics->register_body(desc).ok());
  step_n(*world.physics, 3);
  auto captured = world.physics->capture_chunk_state(ChunkCoord{0, 0});
  REQUIRE(captured.ok());
  REQUIRE(captured.value().persistent_points.empty());  // still airborne
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}})
              .ok());

  world.physics->step_once();
  const BodyState reference_first = body_state(*world.physics, id);
  step_n(*world.physics, 59);
  const BodyState reference_60 = body_state(*world.physics, id);

  CombinedLoadResult loaded = load_combined(world.save_dir);
  REQUIRE(loaded.physics->activate_region(ChunkCoord{0, 0}).ok());
  REQUIRE(loaded.physics->mark_region_static_ready(ChunkCoord{0, 0}).ok());
  loaded.physics->step_once();
  const BodyState restored_first = body_state(*loaded.physics, id);
  // G8: pure gravity integration from bitwise-equal state
  // reproduces bitwise.
  REQUIRE(restored_first.position.x == reference_first.position.x);
  REQUIRE(restored_first.position.y == reference_first.position.y);
  REQUIRE(restored_first.position.z == reference_first.position.z);
  REQUIRE(restored_first.orientation.x == reference_first.orientation.x);
  REQUIRE(restored_first.orientation.y == reference_first.orientation.y);
  REQUIRE(restored_first.orientation.z == reference_first.orientation.z);
  REQUIRE(restored_first.orientation.w == reference_first.orientation.w);
  REQUIRE(restored_first.linear_velocity.x == reference_first.linear_velocity.x);
  REQUIRE(restored_first.linear_velocity.y == reference_first.linear_velocity.y);
  REQUIRE(restored_first.linear_velocity.z == reference_first.linear_velocity.z);
  REQUIRE(restored_first.angular_velocity.x == reference_first.angular_velocity.x);
  REQUIRE(restored_first.angular_velocity.y == reference_first.angular_velocity.y);
  REQUIRE(restored_first.angular_velocity.z == reference_first.angular_velocity.z);
  step_n(*loaded.physics, 59);
  const BodyState restored_60 = body_state(*loaded.physics, id);
  const double dp60 = displacement(restored_60, reference_60);
  INFO("impact dp60=" << dp60);
  REQUIRE(dp60 <= 0.005);  // G9
  bool slept = false;
  for (int s = 61; s <= 900; ++s) {
    loaded.physics->step_once();
    if (body_state(*loaded.physics, id).sleeping) {
      slept = true;
      break;
    }
  }
  REQUIRE(slept);  // G9 sleep bound
}

TEST_CASE("p3 S5-ROLL dual chunk worker determinism", "[persistence]") {
  PhysicsMaterial material;  // M2 defaults
  TestWorld world = make_test_world("wf_p3_s5roll_dual");
  add_roll_slab(*world.physics, ChunkCoord{0, 0}, material);
  add_roll_slab(*world.physics, ChunkCoord{1, 0}, material);
  std::vector<BodyId> ids;
  for (int i = 0; i < 12; ++i) {
    const ShapeHandle hull = make_roll_hull(*world.physics, 300 + i);
    BodyDesc desc;
    desc.id = BodyId{43, static_cast<std::uint64_t>(100 + i)};
    desc.type = BodyType::Dynamic;
    desc.position = WorldPosition{(i < 6) ? 240.0 + i * 2.0 : 740.0 + (i - 6) * 2.0,
                                  0.5, 250.0};
    desc.shape = hull;
    desc.material = material;
    desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
    desc.persistent = true;
    desc.linear_velocity = Vec3{0.45f, 0.0f, 0.0f};
    desc.angular_velocity = Vec3{0.0f, 0.0f, -0.9f};
    REQUIRE(world.physics->register_body(desc).ok());
    ids.push_back(desc.id);
  }
  int capture_step = -1;
  const std::vector<BodyId> ids_a(ids.begin(), ids.begin() + 6);
  const std::vector<BodyId> ids_b(ids.begin() + 6, ids.end());
  for (int step = 0; step < 900; ++step) {
    world.physics->step_once();
    if (step + 1 >= 20 && (step + 1) % 5 == 0 &&
        roll_envelope_holds(*world.physics, ids_a, ChunkCoord{0, 0},
                            roll_slab_id(ChunkCoord{0, 0})) &&
        roll_envelope_holds(*world.physics, ids_b, ChunkCoord{1, 0},
                            roll_slab_id(ChunkCoord{1, 0}))) {
      capture_step = step + 1;
      break;
    }
  }
  REQUIRE(capture_step > 0);
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}, ChunkCoord{1, 0}})
              .ok());

  world.physics->step_once();
  const auto reference_first = snapshot_states(*world.physics, ids);
  step_n(*world.physics, 119);
  const auto reference_120 = snapshot_states(*world.physics, ids);

  auto run_workers = [&](std::uint32_t workers) {
    PhysicsWorldConfig config = make_config();
    config.broadphase_workers = workers;
    config.narrowphase_workers = workers;
    auto loaded = load_world_and_physics(world.save_dir, config);
    REQUIRE(loaded.ok());
    PhysicsWorld& physics = *loaded.value().physics;
    for (ChunkCoord coord : {ChunkCoord{0, 0}, ChunkCoord{1, 0}}) {
      REQUIRE(physics.activate_region(coord).ok());
      REQUIRE(physics.mark_region_static_ready(coord).ok());
    }
    physics.step_once();
    const RollMetrics m1 = roll_metrics(snapshot_states(physics, ids), reference_first);
    step_n(physics, 119);
    const RollMetrics m120 = roll_metrics(snapshot_states(physics, ids), reference_120);
    INFO("workers=" << workers << " dp1=" << m1.dp << " dp120=" << m120.dp);
    REQUIRE(m1.dp <= 0.005);
    REQUIRE(m1.dtheta <= 0.010);
    REQUIRE(m1.dv <= 0.05);
    REQUIRE(m1.dw <= 0.10);
    REQUIRE(m120.dp <= 0.003);
    REQUIRE(m120.dp <= 0.75 * m1.dp);
    std::string hash;
    for (ChunkCoord coord : {ChunkCoord{0, 0}, ChunkCoord{1, 0}}) {
      auto captured = physics.capture_chunk_state(coord);
      REQUIRE(captured.ok());
      auto serialized = serialize_chunk_state(captured.value(), kSalt, 0);
      REQUIRE(serialized.ok());
      hash += sha256_hex(serialized.value().data(), serialized.value().size());
    }
    return hash;
  };
  REQUIRE(run_workers(1) == run_workers(4));
}

TEST_CASE("p3 S2 double load determinism across worker counts", "[persistence]") {
  TestWorld world = make_test_world("wf_p3_s2");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  const std::vector<BodyId> ids = build_stacks(*world.physics);
  step_n(*world.physics, 45);
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}})
              .ok());

  auto run_hash = [&](std::uint32_t workers) {
    PhysicsWorldConfig config = make_config();
    config.broadphase_workers = workers;
    config.narrowphase_workers = workers;
    auto loaded = load_world_and_physics(world.save_dir, config);
    REQUIRE(loaded.ok());
    PhysicsWorld& physics = *loaded.value().physics;
    activate_chunk(physics, ChunkCoord{0, 0}, 7);
    step_n(physics, 600);
    auto captured = physics.capture_chunk_state(ChunkCoord{0, 0});
    REQUIRE(captured.ok());
    auto serialized = serialize_chunk_state(captured.value(), kSalt, 0);
    REQUIRE(serialized.ok());
    return sha256_hex(serialized.value().data(), serialized.value().size());
  };
  const std::string reference = run_hash(1);
  for (std::uint32_t workers : {2u, 4u, 8u}) {
    INFO("workers=" << workers);
    REQUIRE(run_hash(workers) == reference);
  }
  // And a second independent load at 1 worker matches too.
  REQUIRE(run_hash(1) == reference);
}

TEST_CASE("p3 S6 character mid-jump round trip", "[persistence]") {
  TestWorld world = make_test_world("wf_p3_s6");
  // Persistent ground slab (top at y=0) so the character's
  // ground reference rebinds to the same BodyId after load.
  add_persistent_slab(*world.physics);
  const BodyId ground_id{43, 9000};

  const ShapeHandle capsule = make_capsule(*world.physics);
  BodyDesc hero;
  hero.id = BodyId{43, 901};
  hero.type = BodyType::Kinematic;
  hero.character = true;
  hero.position = WorldPosition{250.0, 0.91, 250.0};
  hero.shape = capsule;
  hero.collider_half_extents = Vec3{0.4f, 0.9f, 0.4f};
  hero.persistent = true;
  REQUIRE(world.physics->register_body(hero).ok());
  REQUIRE(world.physics->attach_character(hero.id, CharacterConfig{}).ok());

  auto drive = [](PhysicsWorld& physics, BodyId id, int steps, bool jump_first) {
    for (int i = 0; i < steps; ++i) {
      CharacterInput input;
      input.wish_velocity = Vec3{2.0f, 0.0f, 0.0f};
      input.jump_requested = jump_first && i == 0;
      REQUIRE(physics.set_character_input(id, input).ok());
      physics.step_once();
    }
  };
  drive(*world.physics, hero.id, 5, false);   // settle grounded
  drive(*world.physics, hero.id, 12, true);   // jump, now mid-air
  const BodyState mid_air = body_state(*world.physics, hero.id);
  REQUIRE(mid_air.position.y > 1.2);
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}})
              .ok());

  // Uninterrupted reference trajectory.
  std::vector<WorldPosition> reference;
  for (int i = 0; i < 12; ++i) {
    drive(*world.physics, hero.id, 10, false);
    reference.push_back(body_state(*world.physics, hero.id).position);
  }

  CombinedLoadResult loaded = load_combined(world.save_dir);
  activate_loaded_slab(*loaded.physics);
  auto char_state = loaded.physics->character_state(hero.id);
  REQUIRE(char_state.ok());
  for (int i = 0; i < 12; ++i) {
    drive(*loaded.physics, hero.id, 10, false);
    const WorldPosition now = body_state(*loaded.physics, hero.id).position;
    const WorldPosition& ref = reference[static_cast<std::size_t>(i)];
    const double dev = std::sqrt((now.x - ref.x) * (now.x - ref.x) +
                                 (now.y - ref.y) * (now.y - ref.y) +
                                 (now.z - ref.z) * (now.z - ref.z));
    INFO("checkpoint " << i << " deviation " << dev);
    REQUIRE(dev <= 1e-4);
  }
  // Lands and grounds again on the restored slab.
  auto landed = loaded.physics->character_state(hero.id);
  REQUIRE(landed.ok());
  REQUIRE(landed.value().grounded);
  REQUIRE(landed.value().ground_body == ground_id);
}

TEST_CASE("p3 S12 cross-region stack and migration survive save load",
          "[persistence]") {
  TestWorld world = make_test_world("wf_p3_s12");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  activate_chunk(*world.physics, ChunkCoord{1, 0});
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  // Stack straddling the x=500 border + a box rolling across it.
  std::vector<BodyId> ids;
  for (int i = 0; i < 4; ++i) {
    const BodyId id{43, static_cast<std::uint64_t>(10 + i)};
    REQUIRE(world.physics
                ->register_body(dynamic_box(id, box, 499.6, 0.5 + i * 1.001, 250.0))
                .ok());
    ids.push_back(id);
  }
  const BodyId roller{43, 20};
  BodyDesc rolling = dynamic_box(roller, box, 492.0, 0.5, 300.0);
  rolling.linear_velocity = Vec3{5.0f, 0.0f, 0.0f};
  rolling.material.static_friction = 0.02f;
  rolling.material.dynamic_friction = 0.02f;
  REQUIRE(world.physics->register_body(rolling).ok());
  ids.push_back(roller);
  step_n(*world.physics, 20);
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}, ChunkCoord{1, 0}})
              .ok());

  // Reference: run 300 steps (roller crosses the border).
  step_n(*world.physics, 300);
  const auto reference = snapshot_states(*world.physics, ids);
  REQUIRE(reference.at(roller).position.x > 500.0);

  CombinedLoadResult loaded = load_combined(world.save_dir);
  activate_chunk(*loaded.physics, ChunkCoord{0, 0}, 9);
  activate_chunk(*loaded.physics, ChunkCoord{1, 0}, 9);
  step_n(*loaded.physics, 300);
  for (BodyId id : ids) {
    REQUIRE(displacement(body_state(*loaded.physics, id), reference.at(id)) <= 0.01);
  }
  // Home-only capture: every body appears in exactly one
  // chunk's captured state after the crossing.
  auto cap_a = loaded.physics->capture_chunk_state(ChunkCoord{0, 0});
  auto cap_b = loaded.physics->capture_chunk_state(ChunkCoord{1, 0});
  REQUIRE(cap_a.ok());
  REQUIRE(cap_b.ok());
  auto count_in = [](const PhysicsChunkState& state, BodyId id) {
    int n = 0;
    for (const auto& rec : state.bodies) {
      if (rec.id == id) ++n;
    }
    return n;
  };
  for (BodyId id : ids) {
    REQUIRE(count_in(cap_a.value(), id) + count_in(cap_b.value(), id) == 1);
  }
  REQUIRE(count_in(cap_b.value(), roller) == 1);
}

TEST_CASE("p3 S14 region lifecycle states re-derive after load", "[persistence]") {
  TestWorld world = make_test_world("wf_p3_s14");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  const BodyId kept{43, 30};
  REQUIRE(world.physics->register_body(dynamic_box(kept, box, 250.0, 0.5, 250.0)).ok());
  // Chunk (1,0): captured-but-unloaded state (region
  // deactivated before save; state lives in the store).
  activate_chunk(*world.physics, ChunkCoord{1, 0});
  const BodyId stored{43, 31};
  REQUIRE(world.physics->register_body(dynamic_box(stored, box, 750.0, 0.5, 250.0)).ok());
  step_n(*world.physics, 5);
  REQUIRE(world.physics->deactivate_region(ChunkCoord{1, 0}).ok());
  REQUIRE(world.physics->has_captured_state(ChunkCoord{1, 0}));
  // Chunk (2,0): StaticPending (activated, statics not ready).
  REQUIRE(world.physics->activate_region(ChunkCoord{2, 0}).ok());
  auto pending_state = world.physics->region_state(ChunkCoord{2, 0});
  REQUIRE(pending_state.ok());
  REQUIRE(pending_state.value() == RegionState::StaticPending);

  REQUIRE(save_world_and_physics(
              *world.instance, *world.physics, world.save_dir,
              {ChunkCoord{0, 0}, ChunkCoord{1, 0}, ChunkCoord{2, 0}})
              .ok());

  CombinedLoadResult loaded = load_combined(world.save_dir);
  // Captured store restored for the unloaded chunk.
  REQUIRE(loaded.physics->has_captured_state(ChunkCoord{1, 0}));
  // Regions re-derive: (2,0) activates back to StaticPending
  // until statics are marked ready again.
  REQUIRE(loaded.physics->activate_region(ChunkCoord{2, 0}).ok());
  auto rederived = loaded.physics->region_state(ChunkCoord{2, 0});
  REQUIRE(rederived.ok());
  REQUIRE(rederived.value() == RegionState::StaticPending);
  REQUIRE(loaded.physics->mark_region_static_ready(ChunkCoord{2, 0}).ok());
  // Stored chunk restores on activation with its body intact
  // (bit-equal to the saved record).
  activate_chunk(*loaded.physics, ChunkCoord{1, 0}, 10);
  auto saved_state = loaded.physics->capture_chunk_state(ChunkCoord{1, 0});
  REQUIRE(saved_state.ok());
  bool found_stored = false;
  for (const auto& rec : saved_state.value().bodies) {
    if (rec.id == stored) {
      found_stored = true;
      REQUIRE(body_state(*loaded.physics, stored).position.x == rec.position.x);
      REQUIRE(body_state(*loaded.physics, stored).position.y == rec.position.y);
    }
  }
  REQUIRE(found_stored);
  activate_chunk(*loaded.physics, ChunkCoord{0, 0}, 11);
  REQUIRE(std::abs(body_state(*loaded.physics, kept).position.x - 250.0) < 0.01);
}

namespace {

struct FixedChunkSource final : IChunkContentSource {
  Result<ChunkContent> load(ChunkCoord coord) override {
    ChunkContent content;
    content.coord = coord;
    content.height_grid.assign(
        static_cast<std::size_t>(kHeightGridSize * kHeightGridSize), 0.0f);
    content.byte_size = 1024 + content.height_grid.size() * sizeof(float);
    return content;
  }
};

struct PartitionFixture {
  JobSystem jobs;
  FixedChunkSource source;
  std::unique_ptr<WorldPartition> partition;

  PartitionFixture() : jobs(2) {
    jobs.start();
    PartitionConfig config;
    config.max_loaded_chunks = 100000;
    config.max_bytes = 1ull << 30;
    partition = std::make_unique<WorldPartition>(jobs, source, config);
  }

  void demand_chunk(ChunkCoord coord) {
    LoadCenter center;
    center.id = 1;
    center.kind = LoadCenterKind::Player;
    center.position = WorldPosition{coord.cx * 500.0 + 250.0, 0.0,
                                    coord.cz * 500.0 + 250.0};
    center.radius_m = 100.0;
    center.priority = 50;
    partition->upsert_load_center(center);
    for (int round = 0; round < 60; ++round) {
      partition->update();
      REQUIRE(jobs.wait_idle(30.0));
      partition->poll_completions();
      partition->update();
      REQUIRE(jobs.wait_idle(30.0));
      partition->poll_completions();
      const auto loaded_chunks = partition->loaded_chunks();
      if (std::find(loaded_chunks.begin(), loaded_chunks.end(), coord) !=
          loaded_chunks.end()) {
        return;
      }
    }
    FAIL("partition did not load demanded chunk");
  }
};

}  // namespace

TEST_CASE("p3 S14 budget-deferred chunk activates after budget raise",
          "[persistence]") {
  TestWorld world = make_test_world("wf_p3_s14b");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  for (int i = 0; i < 3; ++i) {
    REQUIRE(world.physics
                ->register_body(dynamic_box(BodyId{43, static_cast<std::uint64_t>(40 + i)},
                                            box, 240.0 + i * 5.0, 0.5, 250.0))
                .ok());
  }
  step_n(*world.physics, 5);
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}})
              .ok());

  CombinedLoadResult loaded = load_combined(world.save_dir);
  RegionBudgetConfig tight;
  tight.max_bodies_per_region = 1;
  REQUIRE(loaded.physics->set_region_budget(tight).ok());
  // Restore of 3 bodies exceeds the per-region cap: named
  // CapacityExceeded, deferred whole-batch, state retained,
  // no partial restore.
  auto refused = loaded.physics->activate_region(ChunkCoord{0, 0});
  REQUIRE(!refused.ok());
  REQUIRE(refused.error().code == ErrorCode::CapacityExceeded);
  REQUIRE(loaded.physics->has_captured_state(ChunkCoord{0, 0}));
  REQUIRE(loaded.physics->body_count() == 0);
  RegionBudgetConfig raised;
  raised.max_bodies_per_region = 100;
  REQUIRE(loaded.physics->set_region_budget(raised).ok());
  // The restore retry runs through sync_regions (the
  // host-sequenced path), which re-attempts pending restores.
  PartitionFixture fixture;
  fixture.demand_chunk(ChunkCoord{0, 0});
  auto sync = loaded.physics->sync_regions(*fixture.partition);
  REQUIRE(sync.ok());
  for (int i = 0; i < 3; ++i) {
    REQUIRE(loaded.physics->body_state(BodyId{43, static_cast<std::uint64_t>(40 + i)}).ok());
  }
  REQUIRE(!loaded.physics->has_captured_state(ChunkCoord{0, 0}));
}

TEST_CASE("p3 S15 nonpersistent and terrain bodies are excluded", "[persistence]") {
  TestWorld world = make_test_world("wf_p3_s15");
  activate_chunk(*world.physics, ChunkCoord{0, 0});  // non-persistent plane ground
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  const BodyId saved_body{43, 50};
  REQUIRE(world.physics->register_body(dynamic_box(saved_body, box, 250.0, 0.5, 250.0)).ok());
  BodyDesc transient = dynamic_box(BodyId{43, 51}, box, 260.0, 0.5, 250.0);
  transient.persistent = false;
  REQUIRE(world.physics->register_body(transient).ok());
  step_n(*world.physics, 5);

  PhysicsSaveReport save_report;
  PhysicsSaveOptions options;
  options.partial_report = &save_report;
  auto saved = save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                      {ChunkCoord{0, 0}}, options);
  REQUIRE(saved.ok());
  REQUIRE(saved.value().physics.nonpersistent_bodies_excluded >= 2);

  // Byte inspection: the physics file holds exactly the one
  // persistent body — no transient body, no terrain/ground.
  auto header = read_world_save_header(world.save_dir);
  REQUIRE(header.ok());
  const auto& entry = header.value().chunks.at(ChunkCoord{0, 0});
  auto bytes = fs::read_binary_file(
      fs::join_path(fs::join_path(world.save_dir, "physics"), entry.physics_file));
  REQUIRE(bytes.ok());
  auto parsed = parse_chunk_state(bytes.value());
  REQUIRE(parsed.ok());
  REQUIRE(parsed.value().state.bodies.size() == 1);
  REQUIRE(parsed.value().state.bodies[0].id == saved_body);

  CombinedLoadResult loaded = load_combined(world.save_dir);
  activate_chunk(*loaded.physics, ChunkCoord{0, 0}, 11);
  // Restored pose is bit-equal to the saved record.
  REQUIRE(body_state(*loaded.physics, saved_body).position.x ==
          parsed.value().state.bodies[0].position.x);
  REQUIRE(body_state(*loaded.physics, saved_body).position.y ==
          parsed.value().state.bodies[0].position.y);
  REQUIRE(!loaded.physics->body_state(BodyId{43, 51}).ok());
}

TEST_CASE("p3 S16 body id high water survives load", "[persistence]") {
  TestWorld world = make_test_world("wf_p3_s16");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  REQUIRE(world.physics->register_body(dynamic_box(BodyId{43, 77}, box, 250.0, 0.5, 250.0)).ok());
  step_n(*world.physics, 3);
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}})
              .ok());

  CombinedLoadResult loaded = load_combined(world.save_dir);
  activate_chunk(*loaded.physics, ChunkCoord{0, 0}, 12);
  const BodyId high_water = loaded.physics->body_id_high_water();
  // The high-water mark covers every id in the save lineage
  // (including the host ground's reserved-namespace id), so
  // it is at least the largest saved body id.
  REQUIRE(!(high_water < BodyId{43, 77}));
  // Re-registering a loaded id is refused by name.
  const ShapeHandle loaded_box = make_box(*loaded.physics, 0.5f, 0.5f, 0.5f);
  auto duplicate =
      loaded.physics->register_body(dynamic_box(BodyId{43, 77}, loaded_box, 260.0, 0.5, 250.0));
  REQUIRE(!duplicate.ok());
  REQUIRE(duplicate.error().code == ErrorCode::AlreadyExists);
  // The first id above the high-water mark registers cleanly.
  REQUIRE(loaded.physics
              ->register_body(dynamic_box(
                  BodyId{high_water.high, high_water.low + 1}, loaded_box, 260.0, 0.5,
                  250.0))
              .ok());
}

namespace {

// Builds a synthetic world of `chunks` chunks x 500 persistent
// bodies (one shared box shape), steps twice so every chunk is
// dirty, and returns it ready to save.
TestWorld make_large_world(const char* tag, int chunks) {
  TestWorld world = make_test_world(tag);
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  std::uint64_t counter = 1;
  for (int c = 0; c < chunks; ++c) {
    const ChunkCoord coord{c, 0};
    REQUIRE(world.physics->activate_region(coord).ok());
    REQUIRE(world.physics->mark_region_static_ready(coord).ok());
    for (int i = 0; i < 500; ++i) {
      const double x = c * 500.0 + 10.0 + (i % 25) * 4.0;
      const double z = 10.0 + (i / 25) * 4.0;
      REQUIRE(world.physics
                  ->register_body(dynamic_box(BodyId{43, counter++}, box, x, 0.5, z))
                  .ok());
    }
  }
  step_n(*world.physics, 2);
  return world;
}

std::vector<ChunkCoord> chunk_list(int chunks) {
  std::vector<ChunkCoord> out;
  for (int c = 0; c < chunks; ++c) out.push_back(ChunkCoord{c, 0});
  return out;
}

}  // namespace

TEST_CASE("p3 S21 JSON exact-reserve serialization is byte-identical to dump(2)",
          "[persistence]") {
  // WF-M6-002: the two-pass exact-capacity JSON writer must
  // produce byte-identical output to nlohmann dump(2).
  // Oracle: parse the written file and re-dump with dump(2);
  // nlohmann's default object ordering (std::map) and
  // shortest-round-trip number formatting make parse+dump a
  // fixed point of dump(2) output.
  TestWorld world = make_large_world("wf_p3_s21_bytes", 2);
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 chunk_list(2))
              .ok());
  auto header_bytes = fs::read_binary_file(
      fs::join_path(world.save_dir, "world.wfsave.json"));
  REQUIRE(header_bytes.ok());
  const std::string header_text(header_bytes.value().begin(),
                                header_bytes.value().end());
  REQUIRE(nlohmann::json::parse(header_text).dump(2) == header_text);
  auto hdr = read_world_save_header(world.save_dir);
  REQUIRE(hdr.ok());
  for (const auto& [coord, entry] : hdr.value().chunks) {
    (void)coord;
    if (entry.file.empty()) continue;
    auto chunk_bytes = fs::read_binary_file(
        fs::join_path(fs::join_path(world.save_dir, "chunks"), entry.file));
    REQUIRE(chunk_bytes.ok());
    const std::string chunk_text(chunk_bytes.value().begin(),
                                 chunk_bytes.value().end());
    REQUIRE(nlohmann::json::parse(chunk_text).dump(2) == chunk_text);
  }
}

TEST_CASE("p3 S17 S21 large world save peak memory is measured and bounded",
          "[persistence]") {
  // S21 budget (design s.11/s.15.4): Peak <= B_max * 640 B +
  // 128 KiB, B_max = 500 bodies in the largest dirty chunk.
  constexpr std::int64_t kBudget = 500 * 640 + 128 * 1024;

  std::int64_t peak_two_chunks = 0;
  {
    TestWorld small = make_large_world("wf_p3_s21_small", 2);
    allocprobe::Window window;
    auto saved = save_world_and_physics(*small.instance, *small.physics,
                                        small.save_dir, chunk_list(2));
    peak_two_chunks = window.peak();
    REQUIRE(saved.ok());
    INFO("2-chunk save peak delta bytes: " << peak_two_chunks);
    REQUIRE(peak_two_chunks <= kBudget);
  }

  TestWorld large = make_large_world("wf_p3_s21_large", 64);
  std::int64_t peak_large = 0;
  double save_ms = 0.0;
  {
    // DEFECT-002 attribution instrument: WF_ALLOC_HISTOGRAM=1
    // records the size-bucket table at the peak moment.
    const bool histogram = allocprobe::env_flag("WF_ALLOC_HISTOGRAM");
    if (histogram) {
      allocprobe::histogram_reset();
      allocprobe::g_histogram_enabled.store(true, std::memory_order_relaxed);
    }
    allocprobe::Window window;
    const auto started = std::chrono::steady_clock::now();
    auto saved = save_world_and_physics(*large.instance, *large.physics,
                                        large.save_dir, chunk_list(64));
    save_ms = std::chrono::duration<double, std::milli>(
                  std::chrono::steady_clock::now() - started)
                  .count();
    peak_large = window.peak();
    if (histogram) {
      allocprobe::histogram_dump("s21_64chunk");
      allocprobe::g_histogram_enabled.store(false, std::memory_order_relaxed);
    }
    REQUIRE(saved.ok());
    REQUIRE(saved.value().physics.bodies_saved == 64u * 500u);
  }
  INFO("64-chunk save peak delta bytes: " << peak_large
                                          << " budget: " << kBudget
                                          << " save_ms: " << save_ms);
  REQUIRE(peak_large <= kBudget);
  // Peak independent of chunk count (S21): 64-chunk peak <=
  // 2-chunk peak + 5% (+ 8 KiB absolute slack for manifest
  // bookkeeping that scales with entry count, disclosed).
  REQUIRE(peak_large <= peak_two_chunks * 105 / 100 + 8 * 1024);

  // Contact-rich variant: 500 boxes in 25 stacks of 20 on a
  // persistent slab, settled so warm-start entries and
  // persistent points exist. Peak must satisfy the amended
  // budget: B*640 + 64KiB + 32*S + W*(48+200)*2 (capture
  // vectors + serialized sections), W = warm entries +
  // persistent points in the largest chunk.
  {
    TestWorld stacks = make_test_world("wf_p3_s21_stacks");
    add_persistent_slab(*stacks.physics);
    const ShapeHandle box = make_box(*stacks.physics, 0.5f, 0.5f, 0.5f);
    std::uint64_t low = 5000;
    for (int s = 0; s < 25; ++s) {
      for (int level = 0; level < 20; ++level) {
        REQUIRE(stacks.physics
                    ->register_body(dynamic_box(BodyId{44, low++}, box,
                                                100.0 + s * 8.0, 0.5 + level * 1.0,
                                                250.0))
                    .ok());
      }
    }
    step_n(*stacks.physics, 180);
    allocprobe::Window window;
    auto saved = save_world_and_physics(*stacks.instance, *stacks.physics,
                                        stacks.save_dir,
                                        std::vector<ChunkCoord>{{0, 0}});
    const std::int64_t peak = window.peak();
    REQUIRE(saved.ok());
    auto hdr = read_world_save_header(stacks.save_dir);
    REQUIRE(hdr.ok());
    const auto& e = hdr.value().chunks.at(ChunkCoord{0, 0});
    auto disk = fs::read_binary_file(
        fs::join_path(fs::join_path(stacks.save_dir, "physics"), e.physics_file));
    REQUIRE(disk.ok());
    auto dp = parse_chunk_state(disk.value());
    REQUIRE(dp.ok());
    const std::int64_t w = static_cast<std::int64_t>(
        dp.value().state.warm_entries.size() +
        dp.value().state.persistent_points.size());
    REQUIRE(w > 0);
    const std::int64_t amended_budget = kBudget + w * 248 * 2;
    INFO("contact-rich peak bytes: " << peak << " W=" << w
                                     << " amended budget: " << amended_budget);
    REQUIRE(peak <= amended_budget);
  }

  // S17: the 64x500 save loads completely.
  const auto load_started = std::chrono::steady_clock::now();
  PhysicsLoadReport report;
  CombinedLoadResult loaded = load_combined(large.save_dir, &report);
  const double load_ms = std::chrono::duration<double, std::milli>(
                             std::chrono::steady_clock::now() - load_started)
                             .count();
  INFO("64-chunk load_ms: " << load_ms);
  REQUIRE(report.chunks_loaded == 64);
  REQUIRE(report.bodies_loaded == 64u * 500u);
  REQUIRE(loaded.physics->stats().captured_store_entries == 64);
}

TEST_CASE("p3 S23 cancel releases resources and retry succeeds", "[persistence]") {
  TestWorld world = make_test_world("wf_p3_s23");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  activate_chunk(*world.physics, ChunkCoord{1, 0});
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  REQUIRE(world.physics->register_body(dynamic_box(BodyId{43, 60}, box, 250.0, 3.0, 250.0)).ok());
  REQUIRE(world.physics->register_body(dynamic_box(BodyId{43, 61}, box, 750.0, 3.0, 250.0)).ok());
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}, ChunkCoord{1, 0}})
              .ok());
  step_n(*world.physics, 30);  // dirty both chunks

  // Cancel after the first chunk file lands.
  std::atomic<bool> cancel{false};
  PhysicsSaveOptions options;
  options.cancel = &cancel;
  options.after_chunk_written = [&cancel](ChunkCoord) { cancel.store(true); };
  std::int64_t leaked = 0;
  {
    allocprobe::Window window;
    auto cancelled = save_world_and_physics(*world.instance, *world.physics,
                                            world.save_dir,
                                            {ChunkCoord{0, 0}, ChunkCoord{1, 0}},
                                            options);
    REQUIRE(!cancelled.ok());
    leaked = window.live_delta();
  }
  INFO("live-byte delta after cancel: " << leaked);
  // Snapshot/buffer allocations return to baseline (small
  // slack for report strings and one-time caches).
  REQUIRE(leaked <= 64 * 1024);
  // Dirty versions unchanged: both chunks still dirty.
  REQUIRE(world.physics->chunk_physics_dirty(ChunkCoord{0, 0}));
  REQUIRE(world.physics->chunk_physics_dirty(ChunkCoord{1, 0}));
  // Old save still loads with the pre-cancel state.
  CombinedLoadResult loaded = load_combined(world.save_dir);
  activate_chunk(*loaded.physics, ChunkCoord{0, 0}, 13);
  REQUIRE(body_state(*loaded.physics, BodyId{43, 60}).position.y == 3.0);

  // Retry succeeds, reuses the already-written content file,
  // and leaves no tmp leftovers or unreferenced phys files.
  auto retried = save_world_and_physics(*world.instance, *world.physics,
                                        world.save_dir,
                                        {ChunkCoord{0, 0}, ChunkCoord{1, 0}});
  REQUIRE(retried.ok());
  REQUIRE(retried.value().physics.chunks_kept >= 1);
  PhysicsLoadReport report;
  CombinedLoadResult reloaded = load_combined(world.save_dir, &report);
  REQUIRE(report.tmp_leftovers.empty());
  activate_chunk(*reloaded.physics, ChunkCoord{0, 0}, 14);
  REQUIRE(body_state(*reloaded.physics, BodyId{43, 60}).position.y < 3.0);
}

TEST_CASE("p3 S19 cook failure on load is named and never substituted",
          "[persistence]") {
  TestWorld world = make_test_world("wf_p3_s19");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  activate_chunk(*world.physics, ChunkCoord{1, 0});
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  REQUIRE(world.physics->register_body(dynamic_box(BodyId{43, 70}, box, 250.0, 0.5, 250.0)).ok());
  REQUIRE(world.physics->register_body(dynamic_box(BodyId{43, 71}, box, 750.0, 0.5, 250.0)).ok());
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}, ChunkCoord{1, 0}})
              .ok());

  // Default load: injected cook failure aborts the whole load
  // by name; no world is delivered.
  PhysicsLoadOptions failing;
  failing.faults.fail_next_cook_on_load = true;
  auto aborted = load_world_and_physics(world.save_dir, make_config(), failing);
  REQUIRE(!aborted.ok());
  REQUIRE(aborted.error().message.find("cook") != std::string::npos);

  // Partial recovery: chunks referencing the failed shape are
  // dropped and reported; nothing is fabricated.
  PhysicsLoadOptions partial;
  partial.allow_partial_recovery = true;
  partial.faults.fail_next_cook_on_load = true;
  PhysicsLoadReport report;
  CombinedLoadResult loaded = load_combined(world.save_dir, &report, partial);
  REQUIRE(!report.dropped.empty());
  for (const auto& drop : report.dropped) {
    REQUIRE(drop.error.message.find("cook") != std::string::npos);
  }
  REQUIRE(report.chunks_loaded + report.dropped.size() == 2);
}

TEST_CASE("p3 S26 cook version migration and future rejection", "[persistence]") {
  TestWorld world = make_test_world("wf_p3_s26");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  const std::vector<BodyId> ids = build_stacks(*world.physics);
  settle_to_sleep(*world.physics, ids);
  const auto saved_states = snapshot_states(*world.physics, ids);
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}})
              .ok());

  // Older cook version: loads, recooks at current version,
  // reports the migration, stack stays put.
  rewrite_physics_header(world.save_dir,
                         [](std::vector<ShapeDescriptorEntry>& entries) {
                           for (auto& entry : entries) {
                             entry.cook_version = kCollisionCookVersion - 1;
                           }
                         });
  PhysicsLoadReport report;
  CombinedLoadResult loaded = load_combined(world.save_dir, &report);
  REQUIRE(report.migrated);
  REQUIRE(!report.shape_migrations.empty());
  for (const auto& migration : report.shape_migrations) {
    REQUIRE(migration.from_cook_version == kCollisionCookVersion - 1);
    REQUIRE(migration.to_cook_version == kCollisionCookVersion);
  }
  activate_chunk(*loaded.physics, ChunkCoord{0, 0}, 15);
  loaded.physics->step_once();
  for (BodyId id : ids) {
    REQUIRE(displacement(body_state(*loaded.physics, id), saved_states.at(id)) <= 0.002);
  }

  // Newer cook version: named rejection before any body
  // registers.
  rewrite_physics_header(world.save_dir,
                         [](std::vector<ShapeDescriptorEntry>& entries) {
                           for (auto& entry : entries) {
                             entry.cook_version = kCollisionCookVersion + 1;
                           }
                         });
  auto rejected = load_world_and_physics(world.save_dir, make_config());
  REQUIRE(!rejected.ok());
  REQUIRE(rejected.error().code == ErrorCode::ParseError);
}

TEST_CASE("p3 S3 tampered or missing descriptor is rejected by name",
          "[persistence]") {
  TestWorld world = make_test_world("wf_p3_s3");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  REQUIRE(world.physics->register_body(dynamic_box(BodyId{43, 80}, box, 250.0, 0.5, 250.0)).ok());
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}})
              .ok());

  // Tampered canonical bytes: flip one descriptor byte in the
  // raw header file, then repair the section CRC, the file
  // trailer SHA-256, and the manifest SHA so only the
  // descriptor identity check (hash recomputation) can catch
  // it. The table lies about identity -> ParseError.
  {
    auto header = read_world_save_header(world.save_dir);
    REQUIRE(header.ok());
    const std::string physics_dir = fs::join_path(world.save_dir, "physics");
    auto raw = fs::read_binary_file(
        fs::join_path(physics_dir, header.value().physics_header_file));
    REQUIRE(raw.ok());
    auto parsed = parse_physics_header(raw.value(), DescriptorBudgets{});
    REQUIRE(parsed.ok());
    REQUIRE(parsed.value().descriptors.size() == 1);
    const std::vector<std::uint8_t>& canonical =
        parsed.value().descriptors[0].canonical_bytes;
    std::vector<std::uint8_t> bytes = raw.value();
    // Locate the canonical byte run inside the file.
    std::size_t at = bytes.size();
    for (std::size_t i = 0; i + canonical.size() <= bytes.size(); ++i) {
      if (std::memcmp(bytes.data() + i, canonical.data(), canonical.size()) == 0) {
        at = i;
        break;
      }
    }
    REQUIRE(at < bytes.size());
    bytes[at + 10] ^= 0xFF;
    // Repair the Descriptors section CRC (table entries are
    // 32 B at offset 64: type, required, offset, length, crc,
    // reserved).
    for (std::size_t s = 0; s < parsed.value().sections.size(); ++s) {
      const WfphSectionInfo& section = parsed.value().sections[s];
      if (section.type != static_cast<std::uint32_t>(WfphSectionType::Descriptors)) {
        continue;
      }
      const std::uint32_t crc = crc32(bytes.data() + section.offset,
                                      static_cast<std::size_t>(section.length));
      const std::size_t crc_at = kWfphHeaderBytes + s * kWfphSectionEntryBytes + 24;
      for (int i = 0; i < 4; ++i) {
        bytes[crc_at + static_cast<std::size_t>(i)] =
            static_cast<std::uint8_t>(crc >> (8 * i));
      }
    }
    // Repair the trailer SHA-256 (last 32 bytes).
    const Sha256Digest digest = sha256(bytes.data(), bytes.size() - 32);
    std::memcpy(bytes.data() + bytes.size() - 32, digest.bytes, 32);
    const std::string file_digest = sha256_hex(bytes.data(), bytes.size());
    const std::string name = "phys_header_" + file_digest.substr(0, 8) + ".wfphys";
    REQUIRE(fs::write_binary_file_atomic(fs::join_path(physics_dir, name), bytes).ok());
    WorldSaveHeader updated = header.value();
    updated.physics_header_file = name;
    updated.physics_header_sha256 = file_digest;
    REQUIRE(commit_world_save_header(world.save_dir, updated).ok());
  }
  auto tampered = load_world_and_physics(world.save_dir, make_config());
  REQUIRE(!tampered.ok());
  REQUIRE(tampered.error().code == ErrorCode::ParseError);
  REQUIRE(tampered.error().message.find("hash") != std::string::npos);

  // Missing descriptor (fresh save): the chunk references a
  // hash the table no longer carries -> named NotFound
  // (default load aborts).
  TestWorld world2 = make_test_world("wf_p3_s3b");
  activate_chunk(*world2.physics, ChunkCoord{0, 0});
  const ShapeHandle box2 = make_box(*world2.physics, 0.5f, 0.5f, 0.5f);
  REQUIRE(world2.physics->register_body(dynamic_box(BodyId{43, 80}, box2, 250.0, 0.5, 250.0)).ok());
  REQUIRE(save_world_and_physics(*world2.instance, *world2.physics, world2.save_dir,
                                 {ChunkCoord{0, 0}})
              .ok());
  rewrite_physics_header(world2.save_dir,
                         [](std::vector<ShapeDescriptorEntry>& entries) {
                           entries.clear();
                         });
  auto missing = load_world_and_physics(world2.save_dir, make_config());
  REQUIRE(!missing.ok());
  REQUIRE(missing.error().code == ErrorCode::NotFound);
}

namespace {

// Writes a hand-crafted physics chunk file into an existing
// save and points the manifest entry at it (manifest SHA
// repaired), for S9/S10 crafted-save tests.
void install_crafted_chunk(const std::string& save_dir, ChunkCoord coord,
                           const std::vector<std::uint8_t>& bytes) {
  auto header = read_world_save_header(save_dir);
  REQUIRE(header.ok());
  const std::string digest = sha256_hex(bytes.data(), bytes.size());
  const std::string name = "phys_" + std::to_string(coord.cx) + "_" +
                           std::to_string(coord.cz) + "_" + digest.substr(0, 8) +
                           ".wfphys";
  REQUIRE(fs::write_binary_file_atomic(
              fs::join_path(fs::join_path(save_dir, "physics"), name), bytes)
              .ok());
  WorldSaveHeader updated = header.value();
  ChunkManifestEntry& entry = updated.chunks[coord];
  entry.coord = coord;
  entry.physics_file = name;
  entry.physics_sha256 = digest;
  REQUIRE(commit_world_save_header(save_dir, updated).ok());
}

PhysicsBodyRecord crafted_record(BodyId id, double x, double y, double z,
                                 const std::array<std::uint8_t, 32>& hash) {
  PhysicsBodyRecord rec;
  rec.id = id;
  rec.type = BodyType::Dynamic;
  rec.position = WorldPosition{x, y, z};
  rec.shape = ShapeHandle{hash, kCollisionCookVersion};
  rec.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  return rec;
}

}  // namespace

TEST_CASE("p3 S9 cross-chunk duplicate and wrong-chunk bodies rejected",
          "[persistence]") {
  TestWorld world = make_test_world("wf_p3_s9");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  activate_chunk(*world.physics, ChunkCoord{1, 0});
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  REQUIRE(world.physics->register_body(dynamic_box(BodyId{43, 90}, box, 250.0, 0.5, 250.0)).ok());
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}, ChunkCoord{1, 0}})
              .ok());
  const auto hash = box.content_hash;

  // Cross-chunk duplicate: chunk (1,0) file carries BodyId
  // {43,90} again (homed correctly in (1,0) by position).
  {
    PhysicsChunkState state;
    state.coord = ChunkCoord{1, 0};
    state.bodies.push_back(crafted_record(BodyId{43, 90}, 750.0, 0.5, 250.0, hash));
    auto bytes = serialize_chunk_state(state, world.instance->salt(), 0);
    REQUIRE(bytes.ok());
    auto reparsed = parse_chunk_state(bytes.value());
    REQUIRE(reparsed.ok());
    REQUIRE(reparsed.value().header.salt_check == world.instance->salt());
    install_crafted_chunk(world.save_dir, ChunkCoord{1, 0}, bytes.value());
    auto rejected = load_world_and_physics(world.save_dir, make_config());
    REQUIRE(!rejected.ok());
    INFO("duplicate rejection: " << rejected.error().message);
    REQUIRE(rejected.error().code == ErrorCode::AlreadyExists);
  }

  // Wrong-chunk body: file for (1,0) carries a body whose
  // position homes it in (0,0).
  {
    PhysicsChunkState state;
    state.coord = ChunkCoord{1, 0};
    state.bodies.push_back(crafted_record(BodyId{43, 91}, 250.0, 0.5, 250.0, hash));
    auto bytes = serialize_chunk_state(state, world.instance->salt(), 0);
    REQUIRE(bytes.ok());
    install_crafted_chunk(world.save_dir, ChunkCoord{1, 0}, bytes.value());
    auto rejected = load_world_and_physics(world.save_dir, make_config());
    REQUIRE(!rejected.ok());
    REQUIRE(rejected.error().code == ErrorCode::ParseError);
  }
}

TEST_CASE("p3 S10 state v2 migrates and future state version rejected",
          "[persistence]") {
  TestWorld world = make_test_world("wf_p3_s10");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  REQUIRE(world.physics->register_body(dynamic_box(BodyId{43, 95}, box, 250.0, 0.5, 250.0)).ok());
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}})
              .ok());
  const auto hash = box.content_hash;

  // State v2 file: velocities stored, no character section.
  {
    PhysicsChunkState state;
    state.version = 2;
    state.coord = ChunkCoord{0, 0};
    PhysicsBodyRecord rec = crafted_record(BodyId{43, 95}, 250.0, 0.5, 250.0, hash);
    rec.linear_velocity = Vec3{1.5f, 0.0f, 0.0f};
    state.bodies.push_back(rec);
    auto bytes = serialize_chunk_state(state, world.instance->salt(), 0);
    REQUIRE(bytes.ok());
    install_crafted_chunk(world.save_dir, ChunkCoord{0, 0}, bytes.value());
    PhysicsLoadReport report;
    auto loaded_result = load_world_and_physics(world.save_dir, make_config(),
                                                PhysicsLoadOptions{}, nullptr,
                                                &report);
    INFO("v2 load: " << (loaded_result.ok() ? "ok" : loaded_result.error().message));
    REQUIRE(loaded_result.ok());
    CombinedLoadResult loaded = std::move(loaded_result.value());
    REQUIRE(report.state_version_found == 3);  // header file stays v3
    REQUIRE(report.migrated);
    activate_chunk(*loaded.physics, ChunkCoord{0, 0}, 16);
    const BodyState restored = body_state(*loaded.physics, BodyId{43, 95});
    REQUIRE(restored.linear_velocity.x == 1.5f);
  }

  // Future state version: patch the state_version header
  // field and repair trailer + manifest hashes so the version
  // check itself is what rejects.
  {
    PhysicsChunkState state;
    state.coord = ChunkCoord{0, 0};
    state.bodies.push_back(crafted_record(BodyId{43, 95}, 250.0, 0.5, 250.0, hash));
    auto bytes = serialize_chunk_state(state, world.instance->salt(), 0);
    REQUIRE(bytes.ok());
    std::vector<std::uint8_t> patched = bytes.value();
    // state_version is the u32 at offset 12 (magic, format,
    // header_bytes, state_version).
    patched[12] = 99;
    patched[13] = 0;
    patched[14] = 0;
    patched[15] = 0;
    const Sha256Digest digest = sha256(patched.data(), patched.size() - 32);
    std::memcpy(patched.data() + patched.size() - 32, digest.bytes, 32);
    install_crafted_chunk(world.save_dir, ChunkCoord{0, 0}, patched);
    auto rejected = load_world_and_physics(world.save_dir, make_config());
    REQUIRE(!rejected.ok());
    REQUIRE(rejected.error().code == ErrorCode::ParseError);
    REQUIRE(rejected.error().message.find("version") != std::string::npos);
  }
}

TEST_CASE("p3 filesystem commit semantics", "[persistence]") {
  // sync_directory succeeds on a real directory and fails by
  // name on a missing one (the commit chain depends on both).
  // Linux: open+fsync. Windows: CreateFileW(BACKUP_SEMANTICS)+
  // FlushFileBuffers (WIN-R6-DEFECT-003: the previous Windows
  // no-op stub returned ok for missing paths, masking the
  // failure semantics this case asserts).
  auto dir = fs::make_temp_directory("wf_p3_fs");
  REQUIRE(dir.ok());
  REQUIRE(fs::sync_directory(dir.value()).ok());
  const auto missing = fs::sync_directory(dir.value() + "/missing");
  REQUIRE(!missing.ok());
  REQUIRE(missing.error().code == ErrorCode::IoError);
  // A regular file is not a directory: sync must fail by name,
  // never silently succeed.
  const std::string file_path = fs::join_path(dir.value(), "plain.txt");
  REQUIRE(fs::write_text_file_atomic(file_path, "x").ok());
  const auto on_file = fs::sync_directory(file_path);
  REQUIRE(!on_file.ok());
  REQUIRE(on_file.error().code == ErrorCode::IoError);
  // Syncing an existing directory after entries were created
  // inside it succeeds (the commit chain's actual call shape).
  REQUIRE(fs::sync_directory(dir.value()).ok());

  // Rename atomicity: a reader racing repeated header commits
  // always observes a complete, parseable header (old or new,
  // never torn).
  TestWorld world = make_test_world("wf_p3_fs2");
  activate_chunk(*world.physics, ChunkCoord{0, 0});
  const ShapeHandle box = make_box(*world.physics, 0.5f, 0.5f, 0.5f);
  REQUIRE(world.physics->register_body(dynamic_box(BodyId{43, 99}, box, 250.0, 3.0, 250.0)).ok());
  REQUIRE(save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                 {ChunkCoord{0, 0}})
              .ok());

  std::atomic<bool> stop{false};
  std::atomic<int> torn_reads{0};
  std::atomic<int> good_reads{0};
  std::thread reader([&]() {
    auto fingerprint = [](const WorldSaveHeader& header) {
      std::string out = header.physics_header_sha256;
      for (const auto& [coord, entry] : header.chunks) {
        (void)coord;
        out += entry.physics_sha256;
      }
      return out;
    };
    while (!stop.load()) {
      auto header = read_world_save_header(world.save_dir);
      if (!header) {
        torn_reads.fetch_add(1);
        continue;
      }
      // Every referenced physics file must exist and verify.
      const std::string physics_dir = fs::join_path(world.save_dir, "physics");
      bool complete = true;
      for (const auto& [coord, entry] : header.value().chunks) {
        (void)coord;
        if (!entry.has_physics_file()) continue;
        auto bytes = fs::read_binary_file(fs::join_path(physics_dir, entry.physics_file));
        if (!bytes ||
            sha256_hex(bytes.value().data(), bytes.value().size()) !=
                entry.physics_sha256) {
          complete = false;
        }
      }
      if (complete) {
        good_reads.fetch_add(1);
        continue;
      }
      // A newer commit may have replaced the header and
      // reclaimed the previous generation's files while this
      // read was in flight; that is a cross-generation race,
      // not a torn save. Only count a torn read when the
      // header is unchanged and its references still fail.
      auto again = read_world_save_header(world.save_dir);
      if (again && fingerprint(again.value()) != fingerprint(header.value())) {
        continue;
      }
      torn_reads.fetch_add(1);
    }
  });
  // Capture save failures instead of REQUIRE-ing inside the
  // loop: aborting with the reader thread joinable would
  // std::terminate and mask the real error.
  Status save_status = ok_status();
  for (int i = 0; i < 12 && save_status.ok(); ++i) {
    step_n(*world.physics, 3);
    auto saved = save_world_and_physics(*world.instance, *world.physics, world.save_dir,
                                        {ChunkCoord{0, 0}});
    if (!saved.ok()) save_status = saved.error();
  }
  stop.store(true);
  reader.join();
  INFO("save error: "
       << (save_status.ok() ? std::string("none")
                            : save_status.error().message));
  REQUIRE(save_status.ok());
  INFO("good reads: " << good_reads.load() << " torn reads: " << torn_reads.load());
  REQUIRE(good_reads.load() > 0);
  REQUIRE(torn_reads.load() == 0);

  // Tmp leftovers are reported, never adopted: plant a fake
  // interrupted-save temp file; load succeeds on the real
  // header and lists the leftover.
  REQUIRE(fs::write_text_file_atomic(world.save_dir + "/world.wfsave.json.tmp",
                                     "{\"schema_version\": 999}")
              .ok());
  PhysicsLoadReport report;
  CombinedLoadResult loaded = load_combined(world.save_dir, &report);
  REQUIRE(!report.tmp_leftovers.empty());
  activate_chunk(*loaded.physics, ChunkCoord{0, 0}, 17);
  REQUIRE(body_state(*loaded.physics, BodyId{43, 99}).position.y < 3.0);
}
