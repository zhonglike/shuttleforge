// WEFTFORGE test tool: save-crash injection child (WF-M5-008
// P3 S8; WF-M6-005 Windows equivalent crash injection).
//
// Usage: wf_save_crash_child <save_dir> <point> [mode] [marker]
//
//   mode    self (default): die at the named point
//           parent: at the named point, write the marker and
//           block; the parent harness terminates this process
//           (TerminateProcess on Windows, SIGKILL on Linux)
//   marker  path of the marker file (outside the save dir);
//           every commit point appends its name + flushes, so
//           the parent can prove the crash landed on the
//           named node (design s.4.2 L2)
//
// Points:
//   content_pending   transaction planned, first write pending
//   content_progress  first 64 KiB slice of first file written
//   content_flushed   first file synced+closed, rename pending
//   content_write     after the first chunk content file lands
//   kept_validation   first kept chunk re-validated (scenario:
//                     only chunk (0,0) is rewritten; (1,0) is
//                     preserved through the kept path)
//   content_written   all content files written + fsynced
//   content_synced    content directories fsynced
//   temp_header       temp header persisted, rename pending
//   header_replaced   atomic rename done, dir fsync pending
//   dir_persisted     commit durable, GC pending
//   gc                after the first orphan file is reclaimed
//   loop_save         no crash: save repeatedly (reader-race
//                     arm; parent reads the header concurrently)
//   load_only         no save: load, print old/new, exit 0
//                     (fresh-process load arm)
//   none              no crash (control run; exits 0)
//
// Exit codes: 0 clean, 2 usage, 3 load failed, 4 save failed,
// 137 injected crash. This simulates process crash only; it
// does not simulate system power loss.

#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <chrono>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

#include "weftforge/physics/physics_save.h"

namespace {

using namespace wf;
using namespace wf::physics;
using namespace wf::world;

std::string g_marker_path;
std::string g_mode = "self";
std::string g_point;

void write_marker(const char* name) {
  if (g_marker_path.empty()) return;
  std::FILE* file = nullptr;
  // Retry briefly: the parent polls the marker file
  // concurrently, and a transient sharing failure must not
  // silently drop a commit-point line (observed once on
  // the Windows Debug node, WF-M6-011).
  for (int attempt = 0; attempt < 20 && file == nullptr; ++attempt) {
#if defined(_WIN32)
    if (fopen_s(&file, g_marker_path.c_str(), "ab") != 0) file = nullptr;
#else
    file = std::fopen(g_marker_path.c_str(), "ab");
#endif
    if (file == nullptr) {
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
  }
  if (file == nullptr) return;
  std::fprintf(file, "%s\n", name);
  std::fflush(file);
#if defined(_WIN32)
  FlushFileBuffers(reinterpret_cast<HANDLE>(_get_osfhandle(_fileno(file))));
#else
  ::fsync(::fileno(file));
#endif
  std::fclose(file);
}

[[noreturn]] void crash_now() {
  std::fflush(nullptr);
#if defined(_WIN32)
  // MSVC has no SIGKILL; TerminateProcess is the equivalent
  // uncatchable self-kill (exit code 137 = 128 + SIGKILL).
  TerminateProcess(GetCurrentProcess(), 137);
#else
  std::raise(SIGKILL);
#endif
  std::_Exit(137);  // unreachable when the kill is delivered
}

// Reached the named crash point: in self mode die now; in
// parent mode block with handles open until the parent
// terminates this process (marker already flushed by caller).
void hit_point() {
  if (g_mode == "parent") {
    for (;;) {
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
  }
  crash_now();
}

ShapeHandle make_plane(PhysicsWorld& physics) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Plane;
  desc.plane_normal = Vec3{0.0f, 1.0f, 0.0f};
  desc.plane_offset = 0.0f;
  auto handle = physics.request_shape(desc);
  if (!handle) crash_now();
  auto state = physics.wait_shape_ready(handle.value(), 10.0);
  if (!state || state.value() != ShapeState::Ready) crash_now();
  return handle.value();
}

void activate_chunk(PhysicsWorld& physics, ChunkCoord coord, std::uint64_t tag) {
  if (auto st = physics.activate_region(coord); !st) {
    std::fprintf(stderr, "activate_region failed: %s\n", st.error().message.c_str());
    crash_now();
  }
  BodyDesc ground;
  ground.id = BodyId{0xFFFF0000ull, 700000ull + tag};
  ground.type = BodyType::Static;
  ground.position = WorldPosition{coord.cx * 500.0 + 250.0, 0.0,
                                  coord.cz * 500.0 + 250.0};
  ground.shape = make_plane(physics);
  ground.collider_half_extents = Vec3{250.0f, 1.0f, 250.0f};
  ground.persistent = false;
  // The ground id must exceed the loaded save's BodyId
  // high-water mark (a previous child run's ground
  // registration may have raised it); retry upward.
  bool registered = false;
  for (std::uint64_t bump = 0; bump < 10 && !registered; ++bump) {
    ground.id = BodyId{0xFFFF0000ull, 700000ull + tag + bump * 100000ull};
    registered = physics.register_body(ground).ok();
  }
  if (!registered) {
    std::fprintf(stderr, "register ground failed after retries\n");
    crash_now();
  }
  if (auto st = physics.mark_region_static_ready(coord); !st) {
    std::fprintf(stderr, "mark static ready failed: %s\n", st.error().message.c_str());
    crash_now();
  }
}

const char* point_name(PhysicsSaveCommitPoint point) {
  switch (point) {
    case PhysicsSaveCommitPoint::ContentWritePending: return "content_pending";
    case PhysicsSaveCommitPoint::ContentWriteInProgress: return "content_progress";
    case PhysicsSaveCommitPoint::ContentFileFlushed: return "content_flushed";
    case PhysicsSaveCommitPoint::KeptChunkValidated: return "kept_validation";
    case PhysicsSaveCommitPoint::ContentFilesWritten: return "content_written";
    case PhysicsSaveCommitPoint::ContentFilesSynced: return "content_synced";
    case PhysicsSaveCommitPoint::TempHeaderPersisted: return "temp_header";
    case PhysicsSaveCommitPoint::HeaderReplaced: return "header_replaced";
    case PhysicsSaveCommitPoint::DirectoryPersisted: return "dir_persisted";
    case PhysicsSaveCommitPoint::OrphanFileCollected: return "gc";
  }
  return "unknown";
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 3 || argc > 5) {
    std::fprintf(stderr,
                 "usage: wf_save_crash_child <save_dir> <point> [mode] [marker]\n");
    return 2;
  }
  const std::string save_dir = argv[1];
  g_point = argv[2];
  if (argc >= 4) g_mode = argv[3];
  if (argc >= 5) g_marker_path = argv[4];

  PhysicsWorldConfig config;
  auto loaded = load_world_and_physics(save_dir, config);
  if (!loaded) {
    std::fprintf(stderr, "child load failed: %s\n", loaded.error().message.c_str());
    return 3;
  }
  PhysicsWorld& physics = *loaded.value().physics;

  if (g_point == "load_only") {
    activate_chunk(physics, ChunkCoord{0, 0}, 0);
    activate_chunk(physics, ChunkCoord{1, 0}, 1);
    auto a = physics.body_state(BodyId{43, 1});
    auto b = physics.body_state(BodyId{43, 2});
    if (!a || !b) return 3;
    const bool is_old = std::abs(a.value().position.y - 3.0) < 1e-9 &&
                        std::abs(b.value().position.y - 3.0) < 1e-9;
    const bool is_new = a.value().position.y < 1.0 && b.value().position.y < 1.0;
    std::printf("%s\n", is_old ? "old" : (is_new ? "new" : "mixed"));
    std::fflush(stdout);
    return (is_old != is_new) ? 0 : 5;
  }

  const bool kept_scenario = g_point == "kept_validation";
  activate_chunk(physics, ChunkCoord{0, 0}, 0);
  if (!kept_scenario) {
    activate_chunk(physics, ChunkCoord{1, 0}, 1);
  }
  for (int i = 0; i < 90; ++i) {
    physics.step_once();
  }

  PhysicsSaveOptions options;
  int chunk_files = 0;
  options.after_chunk_written = [&](ChunkCoord) {
    ++chunk_files;
    write_marker("content_write");
    if (g_point == "content_write" && chunk_files >= 1) hit_point();
  };
  options.at_commit_point = [&](PhysicsSaveCommitPoint commit_point) {
    const char* name = point_name(commit_point);
    write_marker(name);
    if (g_point == name) hit_point();
  };

  const std::vector<ChunkCoord> resident =
      kept_scenario ? std::vector<ChunkCoord>{ChunkCoord{0, 0}}
                    : std::vector<ChunkCoord>{ChunkCoord{0, 0}, ChunkCoord{1, 0}};
  if (g_point == "loop_save") {
    // Reader-race arm: save repeatedly so the parent can
    // read the header concurrently across many replaces.
    // Runs until the parent creates the stop file (it stops
    // us once it has observed enough generations), with a
    // hard round cap so a dead parent cannot hang the suite.
    const std::string stop_path = g_marker_path + ".stop";
    for (int round = 0; round < 5000; ++round) {
      std::FILE* stop = nullptr;
#if defined(_WIN32)
      if (fopen_s(&stop, stop_path.c_str(), "rb") != 0) stop = nullptr;
#else
      stop = std::fopen(stop_path.c_str(), "rb");
#endif
      if (stop != nullptr) {
        std::fclose(stop);
        return 0;
      }
      physics.step_once();
      auto saved = save_world_and_physics(*loaded.value().instance, physics,
                                          save_dir, resident, options);
      if (!saved) {
        std::fprintf(stderr, "child save failed: %s\n",
                     saved.error().message.c_str());
        write_marker(("save_failed: " + saved.error().message).c_str());
        return 4;
      }
      write_marker("loop_round");
    }
    return 0;
  }

  auto saved = save_world_and_physics(*loaded.value().instance, physics, save_dir,
                                      resident, options);
  if (!saved) {
    std::fprintf(stderr, "child save failed: %s\n", saved.error().message.c_str());
    return 4;
  }
  return 0;
}
