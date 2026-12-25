#pragma once

// WEFTFORGE physics: benchmark scene registry & runner
// (WF-M5-009 P1; design s.11 + GPT ruling Q8 benchmark corpus
// B1-B12).
//
// Benchmarks are evidence, not certification: every result
// records scene scale, environment, build, observatory level,
// warmup/rounds, P50/P95/P99, memory peak, and a determinism
// hash. Counts and hashes are reproducible bit-exactly across
// runs on the same build; timings are measured on the machine
// that ran them and are never compared across machines as
// absolutes. 009 measures only — optimization decisions belong
// to M5-PERF-005.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/physics/physics_observatory.h"

namespace wf::physics {

struct PhysicsBenchmarkScene {
  const char* id;           // "B1" .. "B12"
  const char* name;
  const char* description;
  std::size_t bodies = 0;   // stated scene scale (0 = corpus-driven)
};

// The fixed B1-B12 corpus (GPT Q8 ruling):
// B1 empty, B2 static, B3 dynamic, B4 high-density contact,
// B5 sleep/wake, B6 cross-chunk, B7 character, B8 region
// sync/activation, B9 cook, B10 persistence, B11 64x500,
// B12 anomaly/cancel/recovery.
const std::vector<PhysicsBenchmarkScene>& physics_benchmark_scenes();

struct PhysicsBenchmarkOptions {
  ObservatoryLevel level = ObservatoryLevel::Full;
  std::uint32_t workers = 1;
  int rounds = 3;
  // B11 scale (S17 reference: 64 chunks x 500 bodies). Tests may
  // reduce the chunk count for speed; the executed scale is
  // recorded in the result either way.
  std::size_t large_world_chunks = 64;
  std::size_t large_world_bodies_per_chunk = 500;
  // Scratch directory root for persistence benchmarks; empty =
  // system temp via the engine filesystem helpers.
  std::string scratch_root;
};

struct PhysicsBenchmarkResult {
  std::string id;
  std::string name;
  std::size_t bodies = 0;
  std::size_t pairs = 0;
  std::size_t contacts = 0;
  std::size_t manifolds = 0;
  std::uint64_t steps = 0;
  std::uint64_t warmup_steps = 0;
  int rounds = 0;
  double p50_ms = 0.0;
  double p95_ms = 0.0;
  double p99_ms = 0.0;
  double stage_share[kPhysicsStageCount] = {};  // stage P50 / step P50
  std::uint64_t memory_peak_bytes = 0;
  std::string determinism_hash;  // hex SHA-256 of final capture
  std::string build_id;
  std::string physics_config_hash;
  std::string environment;
  ObservatoryLevel level = ObservatoryLevel::Full;
  std::string result;   // "PASS" or named failure summary
  std::string detail;   // scene-specific evidence lines
};

// Runs the selected scenes (empty selection = all B1-B12).
// Scene setup failures return the named error; a scene whose
// internal checks fail reports result != PASS with the reason
// in `detail` instead of aborting the corpus.
Result<std::vector<PhysicsBenchmarkResult>> run_physics_benchmarks(
    const PhysicsBenchmarkOptions& options,
    const std::vector<std::string>& only_ids = {});

// One BENCH line per result (weftforge_bench output contract).
std::string physics_benchmark_line(const PhysicsBenchmarkResult& result);

}  // namespace wf::physics
