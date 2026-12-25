// WEFTFORGE physics: incremental convex hull (WF-M5-002) with
// TD-M5-002-04I internal parallelism (WF-M6-KICKOFF-REVIEW-001).
// Beneath-beyond construction in double precision; see
// convex_hull.h for the algorithm reference and validation policy.
//
// Structure:
//   normalize_points   canonical sorted/deduped point set
//   build_serial_faces beneath-beyond builder with cooperative
//                      cancellation checkpoints (64-insert quantum,
//                      4096-face scan chunks, 8 ms time fallback)
//   canonicalize_faces shared coplanar merge + fan retriangulation
//                      + canonical face order (Path A); guard-band
//                      inputs report "unprovable"
//   build_parallel     octant partition (pure function), JobSystem
//                      sub-builds with work-helping merge thread,
//                      M1 merge (serial builder on vertex union),
//                      six named serial-fallback triggers
// Serial and parallel paths share canonicalization, so their
// outputs are bit-identical whenever the parallel path completes
// without a fallback trigger.

#include "weftforge/physics/detail/convex_hull.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <numeric>
#include <thread>
#include <unordered_map>
#include <unordered_set>

#include "weftforge/core/job_system.h"

namespace wf::physics::detail {
namespace {

struct DVec3 {
  double x = 0.0, y = 0.0, z = 0.0;
  DVec3 operator+(const DVec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
  DVec3 operator-(const DVec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
  DVec3 operator*(double s) const { return {x * s, y * s, z * s}; }
  double dot(const DVec3& o) const { return x * o.x + y * o.y + z * o.z; }
  DVec3 cross(const DVec3& o) const {
    return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
  }
  double length() const { return std::sqrt(dot(*this)); }
};

struct Face {
  int v[3];
  DVec3 normal;   // unit, outward
  double offset;  // normal.p == offset on the face plane
};

bool make_face(const std::vector<DVec3>& pts, int a, int b, int c, Face& out) {
  const DVec3 ab = pts[static_cast<std::size_t>(b)] - pts[static_cast<std::size_t>(a)];
  const DVec3 ac = pts[static_cast<std::size_t>(c)] - pts[static_cast<std::size_t>(a)];
  const DVec3 n = ab.cross(ac);
  const double len = n.length();
  if (!(len > 0.0) || !std::isfinite(len)) return false;
  out.v[0] = a;
  out.v[1] = b;
  out.v[2] = c;
  out.normal = n * (1.0 / len);
  out.offset = out.normal.dot(pts[static_cast<std::size_t>(a)]);
  return true;
}

std::int64_t edge_key(int a, int b) {
  return (static_cast<std::int64_t>(a) << 32) | static_cast<std::uint32_t>(b);
}

Status cancelled_error() {
  return make_error(ErrorCode::Unavailable, "shape cook cancelled");
}

// Cooperative cancellation checkpoints (Q-D). Three mechanisms,
// independently counted: insert quantum, face-scan chunks, and
// a time fallback. Tracks the maximum work slice between polls
// (bounded tail latency evidence).
struct CancelProbe {
  const std::atomic<bool>* flag = nullptr;
  HullCookStats* stats = nullptr;
  std::chrono::steady_clock::time_point last_poll = std::chrono::steady_clock::now();
  std::uint64_t inserts_since_poll = 0;

  bool poll(std::uint64_t* counter) {
    if (counter != nullptr) ++*counter;
    const auto now = std::chrono::steady_clock::now();
    const double slice_ms =
        std::chrono::duration<double, std::milli>(now - last_poll).count();
    if (stats != nullptr) {
      stats->max_work_slice_ms = std::max(stats->max_work_slice_ms, slice_ms);
    }
    last_poll = now;
    inserts_since_poll = 0;
    if (flag != nullptr && flag->load(std::memory_order_relaxed)) {
      if (stats != nullptr) {
        stats->cancelled = true;
        stats->max_tail_latency_ms =
            std::max(stats->max_tail_latency_ms, slice_ms);
      }
      return true;
    }
    return false;
  }

  // Insert-loop checkpoint: quantum poll every 64 inserts; the
  // time fallback fires when 256 inserts elapsed and >8 ms
  // passed since the last poll.
  bool insert_checkpoint() {
    ++inserts_since_poll;
    if ((inserts_since_poll & 63u) != 0) return false;
    if (inserts_since_poll >= 256) {
      const auto now = std::chrono::steady_clock::now();
      const double since_ms =
          std::chrono::duration<double, std::milli>(now - last_poll).count();
      if (since_ms > 8.0) {
        return poll(stats != nullptr ? &stats->time_fallback_polls : nullptr);
      }
    }
    return poll(stats != nullptr ? &stats->quantum_polls : nullptr);
  }

  bool scan_checkpoint() {
    return poll(stats != nullptr ? &stats->scan_chunk_polls : nullptr);
  }
};

struct SerialOutcome {
  std::vector<Face> faces;
  std::vector<int> used_vertices;  // sorted unique point indices
  double volume = 0.0;
};

// Optional parallel executor for the builder's scans
// (WF-M6-013 performance gate). Only the M1 merge builder
// receives one: its output always passes through the shared
// canonicalization (a pure function of the face set), so
// scan parallelism cannot change published bytes. The serial
// reference path passes nullptr and keeps the legacy
// sequential scans bit-for-bit. Degree is the policy-admitted
// sub-build degree; the merge builder runs a small persistent
// scan pool (futex-woken workers) so per-insert visibility
// scans parallelize without JobSystem submit overhead.
struct ParallelScan {
  std::uint32_t degree = 1;  // scan slots incl. cook thread
};

// Beneath-beyond builder over `pts` (double points, indices into
// pts). Deterministic in input order. Validates the finished
// hull (inside tolerance, closed manifold, outward normals).
Result<SerialOutcome> build_serial_faces(const std::vector<DVec3>& pts,
                                         CancelProbe& probe,
                                         const ParallelScan* scan = nullptr) {
  if (pts.size() < 4) {
    return make_error(ErrorCode::InvalidArgument,
                      "convex hull needs at least 4 distinct points, got " +
                          std::to_string(pts.size()));
  }
  DVec3 lo = pts[0];
  DVec3 hi = pts[0];
  for (const DVec3& p : pts) {
    lo.x = std::min(lo.x, p.x);
    lo.y = std::min(lo.y, p.y);
    lo.z = std::min(lo.z, p.z);
    hi.x = std::max(hi.x, p.x);
    hi.y = std::max(hi.y, p.y);
    hi.z = std::max(hi.z, p.z);
  }
  const double scale = std::max((hi - lo).length(), 1e-30);
  const double eps = 1e-9 * scale;  // degeneracy distance epsilon

  // Initial tetrahedron by extreme-point selection.
  const int i0 = 0;
  int i1 = -1;
  double best = -1.0;
  for (int i = 1; i < static_cast<int>(pts.size()); ++i) {
    const double d2 = (pts[static_cast<std::size_t>(i)] - pts[0]).dot(
        pts[static_cast<std::size_t>(i)] - pts[0]);
    if (d2 > best) {
      best = d2;
      i1 = i;
    }
  }
  if (i1 < 0 || std::sqrt(best) <= eps) {
    return make_error(ErrorCode::InvalidArgument,
                      "convex hull input is degenerate (all points coincident)");
  }
  const DVec3 axis = pts[static_cast<std::size_t>(i1)] - pts[0];
  const double axis_len = axis.length();
  int i2 = -1;
  best = -1.0;
  for (int i = 0; i < static_cast<int>(pts.size()); ++i) {
    if (i == i0 || i == i1) continue;
    const double dist =
        (pts[static_cast<std::size_t>(i)] - pts[0]).cross(axis).length() / axis_len;
    if (dist > best) {
      best = dist;
      i2 = i;
    }
  }
  if (i2 < 0 || best <= eps) {
    return make_error(ErrorCode::InvalidArgument,
                      "convex hull input is degenerate (points are collinear)");
  }
  DVec3 plane_n = axis.cross(pts[static_cast<std::size_t>(i2)] - pts[0]);
  plane_n = plane_n * (1.0 / plane_n.length());
  int i3 = -1;
  best = -1.0;
  for (int i = 0; i < static_cast<int>(pts.size()); ++i) {
    if (i == i0 || i == i1 || i == i2) continue;
    const double dist = std::abs(plane_n.dot(pts[static_cast<std::size_t>(i)] - pts[0]));
    if (dist > best) {
      best = dist;
      i3 = i;
    }
  }
  if (i3 < 0 || best <= eps) {
    return make_error(ErrorCode::InvalidArgument,
                      "convex hull input is degenerate (points are coplanar)");
  }

  // Face storage: append-only slots with an incrementally
  // maintained directed-edge -> slot map (WF-M6-010 merge-cost
  // reduction). The previous implementation rebuilt the edge
  // map from scratch on every insertion (O(F) hash inserts per
  // point, the dominant builder cost at n=2000). Slots are
  // never renumbered: alive faces in slot order are exactly
  // the creation order, which equals the old compaction order
  // (survivors kept relative order, new faces appended), so
  // horizon order, face sequence, and every floating-point
  // summation order are unchanged — output is bit-identical.
  std::vector<Face> faces;       // slots; dead slots are tombstoned
  std::vector<char> face_alive;
  // Structure-of-arrays plane data mirroring faces[] slots
  // (WF-M6-013 scan-cost reduction): visibility and validation
  // scans stream these contiguous arrays instead of striding
  // the AoS Face layout. Each scan computes the identical
  // per-face expression (nx*px + ny*py + nz*pz - offset, same
  // operand order as DVec3::dot), so every visibility and
  // tolerance decision is bit-identical.
  std::vector<double> plane_nx;
  std::vector<double> plane_ny;
  std::vector<double> plane_nz;
  std::vector<double> plane_off;
  std::unordered_map<std::int64_t, std::size_t> edge_face;
  edge_face.reserve(pts.size() * 6);  // ~3 edges per face, ~2n faces
  faces.reserve(pts.size() * 4);
  face_alive.reserve(pts.size() * 4);
  plane_nx.reserve(pts.size() * 4);
  plane_ny.reserve(pts.size() * 4);
  plane_nz.reserve(pts.size() * 4);
  plane_off.reserve(pts.size() * 4);
  auto add_face_slot = [&](const Face& face) {
    const std::size_t slot = faces.size();
    faces.push_back(face);
    face_alive.push_back(1);
    plane_nx.push_back(face.normal.x);
    plane_ny.push_back(face.normal.y);
    plane_nz.push_back(face.normal.z);
    plane_off.push_back(face.offset);
    for (int e = 0; e < 3; ++e) {
      edge_face[edge_key(face.v[e], face.v[(e + 1) % 3])] = slot;
    }
  };
  auto kill_face_slot = [&](std::size_t slot) {
    face_alive[slot] = 0;
    for (int e = 0; e < 3; ++e) {
      edge_face.erase(edge_key(faces[slot].v[e], faces[slot].v[(e + 1) % 3]));
    }
  };
  auto compact_faces = [&]() {
    std::vector<Face> alive_faces;
    alive_faces.reserve(faces.size());
    for (std::size_t f = 0; f < faces.size(); ++f) {
      if (face_alive[f]) alive_faces.push_back(faces[f]);
    }
    return alive_faces;
  };

  const int tetra[4] = {i0, i1, i2, i3};
  const int combos[4][3] = {{0, 1, 2}, {0, 3, 1}, {1, 3, 2}, {2, 3, 0}};
  for (const auto& combo : combos) {
    int a = tetra[combo[0]], b = tetra[combo[1]], c = tetra[combo[2]];
    const int opp = tetra[6 - combo[0] - combo[1] - combo[2]];
    Face face;
    if (!make_face(pts, a, b, c, face)) {
      return make_error(ErrorCode::InvalidArgument,
                        "convex hull input is degenerate (zero-area tetrahedron face)");
    }
    // Orient outward: the opposite vertex must lie behind the face.
    if (face.normal.dot(pts[static_cast<std::size_t>(opp)]) > face.offset) {
      std::swap(b, c);
      if (!make_face(pts, a, b, c, face)) {
        return make_error(ErrorCode::InvalidArgument,
                          "convex hull input is degenerate (zero-area tetrahedron face)");
      }
    }
    add_face_slot(face);
  }

  std::unordered_set<int> tetra_set{i0, i1, i2, i3};
  std::vector<char> visible;
  std::vector<std::size_t> visible_slots;
  std::vector<std::pair<int, int>> horizon;  // reused across inserts
  std::size_t alive_count = 4;  // initial tetrahedron faces

  // Persistent scan pool (merge builder only). Workers wait
  // on a generation counter (futex), process chunk indices
  // from an atomic counter, and signal completion; the cook
  // thread publishes a chunk task, participates, and waits
  // for the barrier. Chunk work is a pure function of the
  // read-only face/point state during the dispatch, so scan
  // results are identical to the sequential scans.
  struct ScanPool {
    std::vector<std::thread> workers;
    std::atomic<std::uint64_t> generation{0};
    std::atomic<std::size_t> next_chunk{0};
    std::atomic<bool> stop{false};
    std::atomic<bool> cancelled{false};
    std::size_t num_chunks = 0;
    const std::atomic<bool>* cancel_flag = nullptr;
    std::function<void(std::size_t)> task;
    // Per-worker completed generation (WF-M7 batch 1
    // correctness fix). The previous design reset a shared
    // done counter per dispatch: a worker waking late (or a
    // spurious atomic::wait wakeup) could increment the
    // counter inside the NEXT dispatch, satisfying its
    // barrier before that worker ran any chunk of the new
    // task. The caller then read partially computed scan
    // results (load-dependent bit non-determinism in the
    // merge builder's validation scan) and could mutate the
    // face set while the lagging worker still scanned it.
    // Tagging completion by generation makes the barrier
    // exact: dispatch N returns only after every worker
    // finished run_chunks for generation N.
    std::vector<std::atomic<std::uint64_t>> completed_gen;

    void run_chunks() {
      for (;;) {
        if (cancel_flag != nullptr &&
            cancel_flag->load(std::memory_order_relaxed)) {
          cancelled.store(true, std::memory_order_relaxed);
          return;
        }
        const std::size_t chunk =
            next_chunk.fetch_add(1, std::memory_order_relaxed);
        if (chunk >= num_chunks) return;
        task(chunk);
      }
    }
    void worker_loop(std::size_t slot) {
      std::uint64_t seen = 0;
      for (;;) {
        std::uint64_t gen = generation.load(std::memory_order_acquire);
        while (gen == seen) {
          generation.wait(seen);
          gen = generation.load(std::memory_order_acquire);
        }
        if (stop.load(std::memory_order_acquire)) return;
        seen = gen;
        run_chunks();
        completed_gen[slot].store(seen, std::memory_order_release);
        completed_gen[slot].notify_all();
      }
    }
    bool dispatch(std::size_t chunks, std::function<void(std::size_t)> fn) {
      task = std::move(fn);
      num_chunks = chunks;
      next_chunk.store(0, std::memory_order_relaxed);
      cancelled.store(false, std::memory_order_relaxed);
      const std::uint64_t gen =
          generation.fetch_add(1, std::memory_order_release) + 1;
      generation.notify_all();
      run_chunks();
      for (auto& done_gen : completed_gen) {
        std::uint64_t current = done_gen.load(std::memory_order_acquire);
        while (current < gen) {
          done_gen.wait(current);
          current = done_gen.load(std::memory_order_acquire);
        }
      }
      return !cancelled.load(std::memory_order_relaxed);
    }
    void start(std::uint32_t degree, const std::atomic<bool>* flag) {
      cancel_flag = flag;
      completed_gen = std::vector<std::atomic<std::uint64_t>>(degree - 1);
      for (std::uint32_t i = 1; i < degree; ++i) {
        workers.emplace_back([this, i]() { worker_loop(i - 1); });
      }
    }
    void shutdown() {
      if (workers.empty()) return;
      stop.store(true, std::memory_order_release);
      generation.fetch_add(1, std::memory_order_release);
      generation.notify_all();
      for (std::thread& worker : workers) {
        if (worker.joinable()) worker.join();
      }
      workers.clear();
    }
    ~ScanPool() { shutdown(); }
  };
  ScanPool scan_pool;
  const bool pool_active = scan != nullptr && scan->degree > 1;
  if (pool_active) scan_pool.start(scan->degree, probe.flag);

  auto insert_point = [&](int pi, double vis_eps) -> Status {
    const DVec3& p = pts[static_cast<std::size_t>(pi)];
    visible.assign(faces.size(), 0);
    visible_slots.clear();
    // Face scan in 4096-slot chunks with a cancellation poll
    // between chunks (Q-D scan-chunk mechanism). Visible
    // slots are collected in slot order; horizon collection
    // and face killing iterate that list, which is exactly
    // the order the former full-slot scans visited visible
    // faces, so horizon order, kill order, and face creation
    // order are unchanged (WF-M6-013 scan-cost reduction).
    // Per-insert visibility scans stay sequential: a pool
    // dispatch per insert costs more in wake/barrier latency
    // than the ~10us scan it parallelizes (measured
    // WF-M6-013); the pool serves the coarse validation
    // scans below instead.
    for (std::size_t chunk_begin = 0; chunk_begin < faces.size(); chunk_begin += 4096) {
      const std::size_t chunk_end = std::min(faces.size(), chunk_begin + 4096);
      for (std::size_t f = chunk_begin; f < chunk_end; ++f) {
        if (face_alive[f] &&
            plane_nx[f] * p.x + plane_ny[f] * p.y + plane_nz[f] * p.z -
                    plane_off[f] >
                vis_eps) {
          visible[f] = 1;
          visible_slots.push_back(f);
        }
      }
      if (chunk_end < faces.size() && probe.scan_checkpoint()) {
        return cancelled_error().error();
      }
    }
    if (visible_slots.empty()) return ok_status();  // inside or on the hull

    horizon.clear();
    for (std::size_t f : visible_slots) {
      for (int e = 0; e < 3; ++e) {
        const int a = faces[f].v[e];
        const int b = faces[f].v[(e + 1) % 3];
        auto it = edge_face.find(edge_key(b, a));
        if (it == edge_face.end() || !visible[it->second]) {
          horizon.emplace_back(a, b);
        }
      }
    }
    if (horizon.empty()) {
      return make_error(ErrorCode::Internal,
                        "convex hull construction failed (no horizon for visible point)");
    }
    for (std::size_t f : visible_slots) {
      kill_face_slot(f);
      --alive_count;
    }
    for (const auto& [a, b] : horizon) {
      Face face;
      // Directed horizon edge (a,b) as it appears in the visible
      // face; (a,b,p) is outward-oriented for a closed oriented
      // manifold (verified by the final validation pass).
      if (!make_face(pts, a, b, pi, face)) {
        continue;  // exactly collinear horizon edge: no area to add
      }
      add_face_slot(face);
      ++alive_count;
    }
    // Periodic stable compaction: when tombstones dominate,
    // drop dead slots preserving alive order and rebuild the
    // edge map. Every builder iteration visits alive faces in
    // slot order, so the alive sequence — and therefore
    // horizon order, face creation order, and all summation
    // orders — is unchanged; only dead-slot scan cost drops.
    if (faces.size() > 2 * alive_count + 1024) {
      std::vector<Face> alive_faces;
      alive_faces.reserve(alive_count);
      for (std::size_t f = 0; f < faces.size(); ++f) {
        if (face_alive[f]) alive_faces.push_back(faces[f]);
      }
      faces = std::move(alive_faces);
      face_alive.assign(faces.size(), 1);
      plane_nx.clear();
      plane_ny.clear();
      plane_nz.clear();
      plane_off.clear();
      for (const Face& face : faces) {
        plane_nx.push_back(face.normal.x);
        plane_ny.push_back(face.normal.y);
        plane_nz.push_back(face.normal.z);
        plane_off.push_back(face.offset);
      }
      edge_face.clear();
      for (std::size_t f = 0; f < faces.size(); ++f) {
        for (int e = 0; e < 3; ++e) {
          edge_face[edge_key(faces[f].v[e], faces[f].v[(e + 1) % 3])] = f;
        }
      }
    }
    return ok_status();
  };

  for (int i = 0; i < static_cast<int>(pts.size()); ++i) {
    if (tetra_set.count(i) != 0) continue;
    if (probe.insert_checkpoint()) return cancelled_error().error();
    if (Status status = insert_point(i, eps); !status) return status.error();
  }

  // Validation pass 1: every input point must lie inside (or on)
  // the hull. Points the epsilon visibility test swallowed (e.g.
  // coplanar extensions of a face) are inserted with a strict
  // threshold and re-validated.
  const double inside_tol = 1e-6 * scale + 1e-12;
  auto max_outside_distance = [&](int pi) {
    const DVec3& p = pts[static_cast<std::size_t>(pi)];
    double worst = -1e300;
    for (std::size_t f = 0; f < faces.size(); ++f) {
      if (!face_alive[f]) continue;
      worst = std::max(worst, plane_nx[f] * p.x + plane_ny[f] * p.y +
                                  plane_nz[f] * p.z - plane_off[f]);
    }
    return worst;
  };
  // Parallel validation scan (merge builder only): computes
  // max_outside_distance for every point against the current
  // (read-only during the scan) face set. Each point's value
  // is a pure function of the face set, so results are
  // identical to the sequential scan; insertions afterwards
  // run sequentially in index order with a per-point recheck
  // against the then-current faces, preserving the legacy
  // insertion semantics. The one divergence: a point inside
  // tolerance against the scan-time faces but exposed beyond
  // tolerance by a later insertion's new faces (flat-dihedral
  // exposure) is not inserted by the first loop; the second
  // validation loop then reports it and the merge falls back
  // to the serial builder (trigger 4), preserving published
  // bytes. Returns false when cancellation was observed.
  auto parallel_max_outside = [&](std::vector<double>& out) {
    out.assign(pts.size(), -1e300);
    constexpr std::size_t kBlockPoints = 64;
    const std::size_t chunks = (pts.size() + kBlockPoints - 1) / kBlockPoints;
    return scan_pool.dispatch(chunks, [&](std::size_t chunk) {
      const std::size_t begin = chunk * kBlockPoints;
      const std::size_t end = std::min(pts.size(), begin + kBlockPoints);
      for (std::size_t i = begin; i < end; ++i) {
        out[i] = max_outside_distance(static_cast<int>(i));
      }
    });
  };
  const bool use_parallel_scan = pool_active && pts.size() >= 256;
  if (use_parallel_scan) {
    std::vector<double> worst;
    if (!parallel_max_outside(worst) || probe.scan_checkpoint()) {
      return cancelled_error().error();
    }
    for (int i = 0; i < static_cast<int>(pts.size()); ++i) {
      if (probe.insert_checkpoint()) return cancelled_error().error();
      if (worst[static_cast<std::size_t>(i)] > inside_tol &&
          max_outside_distance(i) > inside_tol) {
        if (Status status = insert_point(i, 0.0); !status) return status.error();
      }
    }
    if (!parallel_max_outside(worst) || probe.scan_checkpoint()) {
      return cancelled_error().error();
    }
    for (int i = 0; i < static_cast<int>(pts.size()); ++i) {
      if (worst[static_cast<std::size_t>(i)] > inside_tol) {
        return make_error(ErrorCode::Internal,
                          "convex hull construction failed validation (input point outside "
                          "hull)");
      }
    }
  } else {
    for (int i = 0; i < static_cast<int>(pts.size()); ++i) {
      if (probe.insert_checkpoint()) return cancelled_error().error();
      if (max_outside_distance(i) > inside_tol) {
        if (Status status = insert_point(i, 0.0); !status) return status.error();
      }
    }
    for (int i = 0; i < static_cast<int>(pts.size()); ++i) {
      if (max_outside_distance(i) > inside_tol) {
        return make_error(ErrorCode::Internal,
                          "convex hull construction failed validation (input point outside "
                          "hull)");
      }
    }
  }
  // Final face sequence: alive slots in creation order (the
  // same sequence the pre-optimization compaction produced).
  faces = compact_faces();

  // Validation pass 2: closed oriented manifold (each directed
  // edge appears once, its reverse exists) and outward normals.
  {
    std::unordered_map<std::int64_t, int> edge_count;
    for (const Face& face : faces) {
      for (int e = 0; e < 3; ++e) {
        edge_count[edge_key(face.v[e], face.v[(e + 1) % 3])] += 1;
      }
    }
    for (const Face& face : faces) {
      for (int e = 0; e < 3; ++e) {
        const int a = face.v[e];
        const int b = face.v[(e + 1) % 3];
        auto it = edge_count.find(edge_key(b, a));
        if (edge_count[edge_key(a, b)] != 1 || it == edge_count.end() || it->second != 1) {
          return make_error(ErrorCode::Internal,
                            "convex hull construction failed validation (open manifold)");
        }
      }
    }
  }

  // Volume by the divergence theorem; outward faces give positive.
  double volume6 = 0.0;
  std::unordered_set<int> used;
  for (const Face& face : faces) {
    const DVec3& a = pts[static_cast<std::size_t>(face.v[0])];
    const DVec3& b = pts[static_cast<std::size_t>(face.v[1])];
    const DVec3& c = pts[static_cast<std::size_t>(face.v[2])];
    volume6 += a.dot(b.cross(c));
    for (int v : face.v) used.insert(v);
  }
  const double volume = volume6 / 6.0;
  if (!(volume > 0.0) || !std::isfinite(volume)) {
    return make_error(ErrorCode::Internal,
                      "convex hull construction failed validation (non-positive volume)");
  }
  DVec3 centroid_sum{0.0, 0.0, 0.0};
  for (int v : used) centroid_sum = centroid_sum + pts[static_cast<std::size_t>(v)];
  const DVec3 centroid = centroid_sum * (1.0 / static_cast<double>(used.size()));
  for (const Face& face : faces) {
    const DVec3 center = (pts[static_cast<std::size_t>(face.v[0])] +
                          pts[static_cast<std::size_t>(face.v[1])] +
                          pts[static_cast<std::size_t>(face.v[2])]) *
                         (1.0 / 3.0);
    if (face.normal.dot(center - centroid) <= 0.0) {
      return make_error(ErrorCode::Internal,
                        "convex hull construction failed validation (inward face)");
    }
  }

  SerialOutcome outcome;
  outcome.faces = std::move(faces);
  outcome.volume = volume;
  outcome.used_vertices.assign(used.begin(), used.end());
  std::sort(outcome.used_vertices.begin(), outcome.used_vertices.end());
  return outcome;
}

// --- Shared coplanar canonicalization (Path A) ---------------------------
//
// Merges edge-adjacent faces whose normals agree within the
// builder epsilon, drops vertices interior to a merged polygon,
// and re-triangulates each polygon as a fan from its lowest
// canonical vertex index. Output faces are sorted canonically
// by vertex tuple so the result is a pure function of the face
// set. Returns false when a guard-band input makes the outcome
// unprovable (adjacent normals in the ambiguous band, or a
// boundary loop that is not a simple cycle); callers fall back
// to the serial reference (parallel path) or keep raw faces
// (serial path, legacy output).

constexpr double kCoplanarDotEps = 1e-12;   // merge when dot > 1 - eps
// Guard band: adjacent normals whose dot deficit is within
// [kCoplanarDotEps, kGuardBandDotEps) are ambiguous — the
// builder's epsilon visibility decisions could split such a
// region differently between insertion sequences. The band
// width is tied to the builder epsilon (1e-9 * scale): a
// point displaced by ~eps from a face plane tilts adjacent
// normals by ~1e-9 rad (dot deficit ~1e-18), far below the
// merge threshold, so canonicalization provably absorbs it;
// only deficits approaching the merge threshold itself are
// unprovable.
constexpr double kGuardBandDotEps = 1e-9;   // ambiguous when dot > 1 - eps

bool canonicalize_faces(const std::vector<DVec3>& pts, std::vector<Face>& faces) {
  const std::size_t fcount = faces.size();
  // Edge -> (face, directed edge index) adjacency.
  std::unordered_map<std::int64_t, std::pair<std::size_t, int>> edge_owner;
  edge_owner.reserve(fcount * 3);
  for (std::size_t f = 0; f < fcount; ++f) {
    for (int e = 0; e < 3; ++e) {
      edge_owner[edge_key(faces[f].v[e], faces[f].v[(e + 1) % 3])] = {f, e};
    }
  }
  // Union-find over faces joined by coplanar shared edges.
  std::vector<std::size_t> parent(fcount);
  std::iota(parent.begin(), parent.end(), std::size_t{0});
  auto find_root = [&](std::size_t x) {
    while (parent[x] != x) {
      parent[x] = parent[parent[x]];
      x = parent[x];
    }
    return x;
  };
  bool guard_band = false;
  for (std::size_t f = 0; f < fcount; ++f) {
    for (int e = 0; e < 3; ++e) {
      const int a = faces[f].v[e];
      const int b = faces[f].v[(e + 1) % 3];
      auto it = edge_owner.find(edge_key(b, a));
      if (it == edge_owner.end()) return false;  // open manifold: unprovable
      const std::size_t g = it->second.first;
      if (g <= f) continue;
      const double dot = faces[f].normal.dot(faces[g].normal);
      if (dot > 1.0 - kCoplanarDotEps) {
        const std::size_t rf = find_root(f);
        const std::size_t rg = find_root(g);
        if (rf != rg) parent[std::max(rf, rg)] = std::min(rf, rg);
      } else if (dot > 1.0 - kGuardBandDotEps) {
        guard_band = true;
      }
    }
  }
  if (guard_band) return false;

  std::unordered_map<std::size_t, std::vector<std::size_t>> groups;
  for (std::size_t f = 0; f < fcount; ++f) groups[find_root(f)].push_back(f);

  std::vector<Face> out;
  out.reserve(fcount);
  for (const auto& [root, members] : groups) {
    (void)root;
    if (members.size() == 1) {
      out.push_back(faces[members[0]]);
      continue;
    }
    // Boundary edges: directed edges whose reverse belongs to a
    // face outside the group.
    std::unordered_map<int, int> boundary_next;  // vertex -> next vertex
    std::unordered_set<int> member_vertices;
    for (std::size_t f : members) {
      for (int e = 0; e < 3; ++e) {
        member_vertices.insert(faces[f].v[e]);
        const int a = faces[f].v[e];
        const int b = faces[f].v[(e + 1) % 3];
        auto it = edge_owner.find(edge_key(b, a));
        if (it == edge_owner.end()) return false;
        if (find_root(it->second.first) != find_root(f)) {
          if (!boundary_next.emplace(a, b).second) return false;  // non-simple
        }
      }
    }
    if (boundary_next.size() < 3) return false;
    // Walk the boundary loop from the lowest vertex index.
    int start = boundary_next.begin()->first;
    for (const auto& [a, b] : boundary_next) {
      (void)b;
      start = std::min(start, a);
    }
    std::vector<int> loop;
    int current = start;
    for (std::size_t guard = 0; guard <= boundary_next.size(); ++guard) {
      loop.push_back(current);
      auto it = boundary_next.find(current);
      if (it == boundary_next.end()) return false;
      current = it->second;
      if (current == start) break;
    }
    if (current != start || loop.size() != boundary_next.size()) return false;
    // Fan-triangulate from loop[0] (lowest canonical vertex).
    // Degenerate fan triangles arise from collinear boundary
    // vertices (grid points on polygon edges); skipping them
    // drops those vertices from the merged polygon, which is
    // the canonical outcome for a convex face polygon.
    for (std::size_t i = 1; i + 1 < loop.size(); ++i) {
      Face face;
      if (!make_face(pts, loop[0], loop[i], loop[i + 1], face)) {
        const DVec3 ab = pts[static_cast<std::size_t>(loop[i])] -
                         pts[static_cast<std::size_t>(loop[0])];
        const DVec3 ac = pts[static_cast<std::size_t>(loop[i + 1])] -
                         pts[static_cast<std::size_t>(loop[0])];
        const double cross2 = ab.cross(ac).dot(ab.cross(ac));
        const double denom = ab.dot(ab) * ac.dot(ac);
        if (denom > 0.0 && cross2 <= 1e-24 * denom) continue;  // collinear: skip
        return false;
      }
      out.push_back(face);
    }
  }
  // Canonical face order: rotate each face so its lowest vertex
  // leads, then sort by vertex tuple.
  for (Face& face : out) {
    int lowest = 0;
    for (int e = 1; e < 3; ++e) {
      if (face.v[e] < face.v[lowest]) lowest = e;
    }
    if (lowest != 0) {
      const int tmp[3] = {face.v[lowest], face.v[(lowest + 1) % 3],
                          face.v[(lowest + 2) % 3]};
      face.v[0] = tmp[0];
      face.v[1] = tmp[1];
      face.v[2] = tmp[2];
    }
  }
  std::sort(out.begin(), out.end(), [](const Face& a, const Face& b) {
    for (int e = 0; e < 3; ++e) {
      if (a.v[e] != b.v[e]) return a.v[e] < b.v[e];
    }
    return false;
  });
  faces = std::move(out);
  return true;
}

// Assembles the public result from builder faces over the
// canonical point set. Canonicalization runs here so serial and
// parallel paths share it; `canonicalized` reports whether the
// canonical form was proven (false = guard-band, raw faces kept).
HullBuildResult assemble_result(const std::vector<Vec3>& sorted,
                                const std::vector<DVec3>& pts, SerialOutcome outcome,
                                bool& canonicalized,
                                bool pre_canonicalized = false,
                                HullCookStats* stats = nullptr) {
  const auto assemble_start = std::chrono::steady_clock::now();
  double canon_ms = 0.0;
  if (pre_canonicalized) {
    canonicalized = true;  // caller already ran canonicalize_faces
  } else {
    const auto canon_start = std::chrono::steady_clock::now();
    canonicalized = canonicalize_faces(pts, outcome.faces);
    canon_ms = std::chrono::duration<double, std::milli>(
                   std::chrono::steady_clock::now() - canon_start)
                   .count();
    if (stats != nullptr) {
      stats->canonicalize_ms += canon_ms;
    }
  }
  std::unordered_set<int> used;
  double volume6 = 0.0;
  for (const Face& face : outcome.faces) {
    const DVec3& a = pts[static_cast<std::size_t>(face.v[0])];
    const DVec3& b = pts[static_cast<std::size_t>(face.v[1])];
    const DVec3& c = pts[static_cast<std::size_t>(face.v[2])];
    volume6 += a.dot(b.cross(c));
    for (int v : face.v) used.insert(v);
  }
  HullBuildResult result;
  result.volume = volume6 / 6.0;
  std::unordered_map<int, std::uint32_t> remap;
  std::vector<int> ordered(used.begin(), used.end());
  std::sort(ordered.begin(), ordered.end());
  for (int v : ordered) {
    remap[v] = static_cast<std::uint32_t>(result.vertices.size());
    result.vertices.push_back(sorted[static_cast<std::size_t>(v)]);
  }
  result.faces.reserve(outcome.faces.size());
  for (const Face& face : outcome.faces) {
    HullFace out;
    for (int e = 0; e < 3; ++e) out.vertices[static_cast<std::size_t>(e)] = remap[face.v[e]];
    out.normal = Vec3{static_cast<float>(face.normal.x), static_cast<float>(face.normal.y),
                      static_cast<float>(face.normal.z)};
    out.offset = static_cast<float>(face.offset);
    result.faces.push_back(out);
  }
  if (stats != nullptr) {
    // Disjoint stage accounting: assemble_ms excludes the
    // canonicalize span (reported separately), so
    // partition+subbuild+merge+canonicalize+assemble
    // closes against build_ms.
    stats->assemble_ms += std::chrono::duration<double, std::milli>(
                              std::chrono::steady_clock::now() - assemble_start)
                              .count() -
                          canon_ms;
  }
  return result;
}

// --- Deterministic partition (Q-A pure function) -------------------------

std::uint64_t morton_key(const DVec3& p, const DVec3& lo, const DVec3& inv_span) {
  auto quantize = [](double v) -> std::uint64_t {
    const double clamped = std::min(1.0, std::max(0.0, v));
    return static_cast<std::uint64_t>(clamped * 2097151.0);  // 21 bits
  };
  auto spread = [](std::uint64_t v) -> std::uint64_t {
    v &= 0x1FFFFFull;
    v = (v | (v << 32)) & 0x1F00000000FFFFull;
    v = (v | (v << 16)) & 0x1F0000FF0000FFull;
    v = (v | (v << 8)) & 0x100F00F00F00F00Full;
    v = (v | (v << 4)) & 0x10C30C30C30C30C3ull;
    v = (v | (v << 2)) & 0x1249249249249249ull;
    return v;
  };
  const std::uint64_t x = quantize((p.x - lo.x) * inv_span.x);
  const std::uint64_t y = quantize((p.y - lo.y) * inv_span.y);
  const std::uint64_t z = quantize((p.z - lo.z) * inv_span.z);
  return spread(x) | (spread(y) << 1) | (spread(z) << 2);
}

struct Partition {
  std::vector<int> point_indices;  // into pts, Morton-ordered
};

std::vector<Partition> partition_points(const std::vector<DVec3>& pts) {
  DVec3 centroid{0.0, 0.0, 0.0};
  for (const DVec3& p : pts) centroid = centroid + p;  // fixed-order sum
  centroid = centroid * (1.0 / static_cast<double>(pts.size()));
  DVec3 lo = pts[0];
  DVec3 hi = pts[0];
  for (const DVec3& p : pts) {
    lo.x = std::min(lo.x, p.x);
    lo.y = std::min(lo.y, p.y);
    lo.z = std::min(lo.z, p.z);
    hi.x = std::max(hi.x, p.x);
    hi.y = std::max(hi.y, p.y);
    hi.z = std::max(hi.z, p.z);
  }
  const DVec3 inv_span{hi.x > lo.x ? 1.0 / (hi.x - lo.x) : 0.0,
                       hi.y > lo.y ? 1.0 / (hi.y - lo.y) : 0.0,
                       hi.z > lo.z ? 1.0 / (hi.z - lo.z) : 0.0};
  std::vector<Partition> octants(8);
  for (int i = 0; i < static_cast<int>(pts.size()); ++i) {
    const DVec3& p = pts[static_cast<std::size_t>(i)];
    const int octant = (p.x >= centroid.x ? 1 : 0) | (p.y >= centroid.y ? 2 : 0) |
                       (p.z >= centroid.z ? 4 : 0);
    octants[static_cast<std::size_t>(octant)].point_indices.push_back(i);
  }
  std::vector<Partition> effective;
  std::vector<int> folded_points;
  for (Partition& part : octants) {
    if (part.point_indices.size() < 4) {
      folded_points.insert(folded_points.end(), part.point_indices.begin(),
                           part.point_indices.end());
      continue;
    }
    std::sort(part.point_indices.begin(), part.point_indices.end(),
              [&](int a, int b) {
                const std::uint64_t ka = morton_key(pts[static_cast<std::size_t>(a)], lo, inv_span);
                const std::uint64_t kb = morton_key(pts[static_cast<std::size_t>(b)], lo, inv_span);
                return ka != kb ? ka < kb : a < b;
              });
    effective.push_back(std::move(part));
  }
  // Fold empty/degenerate octants into the lowest-index
  // effective partition (their points join its sub-build).
  if (!effective.empty() && !folded_points.empty()) {
    for (int idx : folded_points) {
      effective[0].point_indices.push_back(idx);
    }
    std::sort(effective[0].point_indices.begin(), effective[0].point_indices.end(),
              [&](int a, int b) {
                const std::uint64_t ka = morton_key(pts[static_cast<std::size_t>(a)], lo, inv_span);
                const std::uint64_t kb = morton_key(pts[static_cast<std::size_t>(b)], lo, inv_span);
                return ka != kb ? ka < kb : a < b;
              });
  }
  return effective;
}

void note_fallback(HullCookStats* stats, HullFallbackReason reason) {
  if (stats == nullptr) return;
  stats->fallback_reason = reason;
  stats->partial_discarded = true;
  const auto index = static_cast<std::size_t>(reason) - 1;
  if (index < 6) ++stats->fallback_counts[index];
}

}  // namespace

Result<HullBuildResult> build_convex_hull(const std::vector<Vec3>& points,
                                          const std::atomic<bool>* cancel_flag,
                                          const HullCookOptions& options) {
  const auto build_start = std::chrono::steady_clock::now();
  HullCookStats local_stats;
  HullCookStats* stats = options.stats != nullptr ? options.stats : &local_stats;
  *stats = HullCookStats{};
  CancelProbe probe;
  probe.flag = cancel_flag;
  probe.stats = stats;

  // Normalize -0.0 to 0.0 so identity/dedup is bitwise stable, then
  // sort lexicographically and drop exact duplicates. Processing in
  // sorted order makes construction deterministic (ADR-0012 s.4).
  std::vector<Vec3> sorted;
  sorted.reserve(points.size());
  for (const Vec3& p : points) {
    sorted.push_back(Vec3{p.x + 0.0f, p.y + 0.0f, p.z + 0.0f});
  }
  std::sort(sorted.begin(), sorted.end(), [](const Vec3& a, const Vec3& b) {
    if (a.x != b.x) return a.x < b.x;
    if (a.y != b.y) return a.y < b.y;
    return a.z < b.z;
  });
  sorted.erase(std::unique(sorted.begin(), sorted.end(),
                           [](const Vec3& a, const Vec3& b) {
                             return a.x == b.x && a.y == b.y && a.z == b.z;
                           }),
               sorted.end());
  if (sorted.size() < 4) {
    return make_error(ErrorCode::InvalidArgument,
                      "convex hull needs at least 4 distinct points, got " +
                          std::to_string(sorted.size()));
  }
  std::vector<DVec3> pts;
  pts.reserve(sorted.size());
  for (const Vec3& p : sorted) pts.push_back(DVec3{p.x, p.y, p.z});

  const std::size_t n = pts.size();
  stats->unique_points = static_cast<std::uint32_t>(n);
  stats->peak_input_bytes = static_cast<std::uint64_t>(sorted.capacity() * sizeof(Vec3) +
                                                       pts.capacity() * sizeof(DVec3));
  stats->peak_linear_bytes = static_cast<std::uint64_t>(n) * 16;  // C*n, C=16
  stats->peak_constant_bytes = 4096;

  auto finish = [&](Result<HullBuildResult> result) -> Result<HullBuildResult> {
    stats->build_ms = std::chrono::duration<double, std::milli>(
                          std::chrono::steady_clock::now() - build_start)
                          .count();
    // Runtime perf gate (WF-M6-016): observe published
    // parallel cooks against the calibrated serial model.
    // Guard-band fallback cooks are observed too: they paid
    // sub-builds + merge + serial, and repeated guard-band
    // corpora must trip the gate into serial-first instead
    // of paying the wasted merge on every cook.
    const bool observe_gate =
        stats->parallel_used ||
        stats->fallback_reason == HullFallbackReason::CanonicalizationGuardBand;
    if (result && observe_gate && options.perf_gate != nullptr) {
      const double estimate = estimate_serial_build_ms(
          static_cast<std::uint32_t>(n), stats->union_size);
      if (estimate > 0.0) {
        options.perf_gate->observe(stats->build_ms, estimate);
        stats->perf_gate_evaluated = true;
        stats->perf_gate_ratio = stats->build_ms / estimate;
        stats->perf_gate_tripped = options.perf_gate->tripped();
      }
    }
    if (result) {
      stats->peak_output_bytes = static_cast<std::uint64_t>(
          result.value().vertices.capacity() * sizeof(Vec3) +
          result.value().faces.capacity() * sizeof(HullFace));
      stats->capacity_bytes = stats->peak_input_bytes + stats->peak_output_bytes +
                              stats->peak_linear_bytes + stats->peak_constant_bytes;
      stats->size_bytes = static_cast<std::uint64_t>(
          n * (sizeof(Vec3) + sizeof(DVec3)) +
          result.value().vertices.size() * sizeof(Vec3) +
          result.value().faces.size() * sizeof(HullFace) +
          stats->peak_linear_bytes + stats->peak_constant_bytes);
    }
    return result;
  };

  auto run_serial = [&]() -> Result<HullBuildResult> {
    const auto serial_start = std::chrono::steady_clock::now();
    auto outcome = build_serial_faces(pts, probe);
    stats->subbuild_wall_ms += std::chrono::duration<double, std::milli>(
                                   std::chrono::steady_clock::now() - serial_start)
                                   .count();
    if (!outcome) return outcome.error();
    bool canonicalized = false;
    HullBuildResult result = assemble_result(sorted, pts, std::move(outcome.value()),
                                            canonicalized, false, stats);
    (void)canonicalized;  // serial keeps raw faces on guard-band
    return result;
  };

  if (!options.internal_parallel) {
    return finish(run_serial());
  }
  // Conditional enablement, stage 1 (pre-cook): scale floor,
  // degree, and JobSystem presence. A deny runs the serial
  // builder; parallel_attempted stays false because no
  // partition/sub-build work was started.
  const std::uint32_t min_points = std::max<std::uint32_t>(options.min_points, 64);
  HullEnableInputs policy_inputs;
  policy_inputs.unique_points = static_cast<std::uint32_t>(n);
  policy_inputs.degree = options.degree;
  policy_inputs.has_job_system = options.job_system != nullptr;
  policy_inputs.caller_min_points = min_points;
  const HullEnableDecision pre_cook =
      evaluate_hull_enable_policy(options.enable_policy, policy_inputs);
  stats->policy_evaluated = true;
  stats->policy_permitted = pre_cook.permitted;
  stats->policy_reason = pre_cook.reason;
  if (!pre_cook.permitted) {
    return finish(run_serial());
  }
  // Runtime perf gate (WF-M6-016): a tripped gate denies
  // before any partition work starts; serial runs in the
  // same call (auto-fallback disposition).
  if (options.perf_gate != nullptr && options.perf_gate->tripped()) {
    stats->policy_permitted = false;
    stats->policy_reason = HullPolicyReason::PerfGateTripped;
    stats->perf_gate_tripped = true;
    return finish(run_serial());
  }

  stats->parallel_attempted = true;
  const auto partition_start = std::chrono::steady_clock::now();
  std::vector<Partition> partitions = partition_points(pts);
  stats->partition_ms = std::chrono::duration<double, std::milli>(
                            std::chrono::steady_clock::now() - partition_start)
                            .count();
  stats->effective_partitions = static_cast<std::uint32_t>(partitions.size());
  if (partitions.size() < 2) {
    note_fallback(stats, HullFallbackReason::EffectivePartitionsBelowTwo);
    return finish(run_serial());
  }
  // Transient estimate: partition point copies + sub-build face
  // storage (bounded by 2*V faces per partition, V <= n).
  const std::uint64_t transient_estimate =
      static_cast<std::uint64_t>(n) * (sizeof(DVec3) + sizeof(int)) +
      static_cast<std::uint64_t>(partitions.size()) * 2ull *
          static_cast<std::uint64_t>(n) * sizeof(Face) / partitions.size() * 2ull;
  if (transient_estimate > options.transient_cap_bytes) {
    note_fallback(stats, HullFallbackReason::TransientCapExceeded);
    return finish(run_serial());
  }

  const std::uint32_t p_cap = static_cast<std::uint32_t>(
      std::min<std::size_t>(8, (n + 255) / 256));
  std::uint32_t degree = std::max<std::uint32_t>(1, options.degree);
  degree = std::min(degree, static_cast<std::uint32_t>(partitions.size()));
  degree = std::min(degree, std::max<std::uint32_t>(1, p_cap));
  stats->degree = degree;

  struct SubResult {
    Result<SerialOutcome> outcome = make_error(ErrorCode::Internal, "not run");
    HullCookStats stats;  // per-partition; merged after join
  };
  std::vector<SubResult> sub_results(partitions.size());
  std::atomic<std::size_t> next_partition{0};
  std::atomic<bool> sub_cancelled{false};

  auto run_partition = [&](std::size_t index) {
    if (options.partition_delay_ms != nullptr &&
        index < options.partition_delay_ms->size()) {
      const std::uint32_t delay = (*options.partition_delay_ms)[index];
      if (delay > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(delay));
      }
    }
    const Partition& part = partitions[index];
    std::vector<DVec3> sub_pts;
    sub_pts.reserve(part.point_indices.size());
    for (int idx : part.point_indices) {
      sub_pts.push_back(pts[static_cast<std::size_t>(idx)]);
    }
    CancelProbe sub_probe;
    sub_probe.flag = cancel_flag;
    sub_probe.stats = &sub_results[index].stats;
    auto outcome = build_serial_faces(sub_pts, sub_probe);
    if (!outcome && outcome.error().code == ErrorCode::Unavailable) {
      sub_cancelled.store(true, std::memory_order_relaxed);
    }
    sub_results[index].outcome = std::move(outcome);
  };

  auto work_help = [&]() {
    for (;;) {
      const std::size_t index = next_partition.fetch_add(1, std::memory_order_relaxed);
      if (index >= partitions.size()) break;
      if (cancel_flag != nullptr && cancel_flag->load(std::memory_order_relaxed)) {
        sub_cancelled.store(true, std::memory_order_relaxed);
        break;
      }
      run_partition(index);
    }
  };

  const auto subbuild_start = std::chrono::steady_clock::now();
  std::vector<JobHandle> jobs;
  if (options.job_system != nullptr && degree > 1) {
    for (std::uint32_t slot = 1; slot < degree; ++slot) {
      auto submitted = options.job_system->submit(
          [&](JobContext&) { work_help(); }, JobPriority::Normal);
      if (submitted) jobs.push_back(submitted.value());
    }
  }
  work_help();  // cook thread participates; never blocks on work
  for (JobHandle job : jobs) {
    (void)options.job_system->wait(job, 120.0);
  }
  stats->subbuild_wall_ms = std::chrono::duration<double, std::milli>(
                                std::chrono::steady_clock::now() - subbuild_start)
                                .count();
  // Merge per-partition cancellation counters (Q-D reporting).
  for (const SubResult& sub : sub_results) {
    stats->quantum_polls += sub.stats.quantum_polls;
    stats->scan_chunk_polls += sub.stats.scan_chunk_polls;
    stats->time_fallback_polls += sub.stats.time_fallback_polls;
    stats->max_work_slice_ms =
        std::max(stats->max_work_slice_ms, sub.stats.max_work_slice_ms);
    stats->max_tail_latency_ms =
        std::max(stats->max_tail_latency_ms, sub.stats.max_tail_latency_ms);
  }

  if (sub_cancelled.load(std::memory_order_relaxed) ||
      (cancel_flag != nullptr && cancel_flag->load(std::memory_order_relaxed))) {
    stats->cancelled = true;
    stats->partial_discarded = true;
    return finish(cancelled_error().error());
  }

  // Collect sub-hull vertices (M1 union). A degenerate sub-build
  // falls back (trigger 2) unless the full set is itself
  // degenerate, in which case the serial named error surfaces.
  std::vector<char> in_union(n, 0);
  std::size_t union_count = 0;
  std::size_t successful_partitions = 0;
  for (std::size_t i = 0; i < partitions.size(); ++i) {
    if (!sub_results[i].outcome) {
      note_fallback(stats, HullFallbackReason::SubBuildDegenerate);
      return finish(run_serial());
    }
    // Reachability invariants for triggers 4/6 (WF-M6-013
    // proof chain, docs/evidence/m6_td04i_batch4.md s.3):
    // build_serial_faces returns success only for a validated
    // hull — closed oriented manifold, positive volume,
    // outward faces — built from an initial tetrahedron, so
    // every successful sub-hull has >= 4 used vertices whose
    // convex hull has positive volume, i.e. they span 3D and
    // contain 4 non-coplanar points. These checks are the
    // code-level invariant guards: a violation can only mean
    // builder corruption, never geometry, and routes to the
    // merge-consistency fallback (trigger 6).
    const SerialOutcome& sub_outcome = sub_results[i].outcome.value();
    if (sub_outcome.used_vertices.size() < 4 || !(sub_outcome.volume > 0.0)) {
      note_fallback(stats, HullFallbackReason::MergeConsistencyAssertion);
      return finish(run_serial());
    }
    ++successful_partitions;
    for (int local_vertex : sub_results[i].outcome.value().used_vertices) {
      const int global = partitions[i].point_indices[static_cast<std::size_t>(local_vertex)];
      if (!in_union[static_cast<std::size_t>(global)]) {
        in_union[static_cast<std::size_t>(global)] = 1;
        ++union_count;
      }
    }
  }
  // Partition-disjointness invariant: partitions are disjoint
  // point sets (partition_points assigns each point to exactly
  // one octant; folded points join exactly one partition), so
  // sub-hull vertices map to distinct global indices and
  // union_count == sum of sub-hull vertex counts >=
  // 4 * successful_partitions. Together with the per-sub-hull
  // 3D-span invariant above, the union always contains 4
  // non-coplanar points: the merge builder's degeneracy
  // rejections (coincident/collinear/coplanar) cannot fire
  // on it, so trigger 4 (merge failure) and trigger 6
  // (union_count < 4) are geometrically unreachable and can
  // only indicate builder corruption. The guards below keep
  // that proof enforced at runtime.
  if (union_count < 4 * successful_partitions) {
    note_fallback(stats, HullFallbackReason::MergeConsistencyAssertion);
    return finish(run_serial());
  }
  if (options.test_fault == HullCookOptions::TestFault::UnionTruncate) {
    union_count = 3;  // test-only: corrupt union bookkeeping
  }
  if (union_count < 4 || union_count > n) {
    note_fallback(stats, HullFallbackReason::MergeConsistencyAssertion);
    return finish(run_serial());
  }
  stats->union_size = static_cast<std::uint32_t>(union_count);
  stats->union_ratio =
      n > 0 ? static_cast<double>(union_count) / static_cast<double>(n) : 0.0;
  // Conditional enablement, stage 2 (pre-merge): sphere-class
  // unions (union_ratio >= 0.95) below the crossover n are
  // denied — the full-size merge cannot be amortized there.
  // Sub-build work is discarded unpublished; this is a policy
  // deny, not a fallback trigger.
  policy_inputs.union_known = true;
  policy_inputs.union_size = static_cast<std::uint32_t>(union_count);
  policy_inputs.union_ratio = stats->union_ratio;
  const HullEnableDecision pre_merge =
      evaluate_hull_enable_policy(options.enable_policy, policy_inputs);
  stats->policy_permitted = pre_merge.permitted;
  stats->policy_reason = pre_merge.reason;
  if (!pre_merge.permitted) {
    stats->partial_discarded = true;
    return finish(run_serial());
  }

  std::vector<DVec3> union_pts;
  std::vector<int> union_index;
  union_pts.reserve(union_count);
  union_index.reserve(union_count);
  for (std::size_t i = 0; i < n; ++i) {
    if (in_union[i]) {
      union_pts.push_back(pts[i]);
      union_index.push_back(static_cast<int>(i));
    }
  }
  stats->union_size = static_cast<std::uint32_t>(union_count);
  // The merge builder's validation scans run in parallel
  // (WF-M6-013): scan values are pure functions of the face
  // set and insertions stay sequential, so the merged face
  // set — and therefore the canonicalized output — is
  // unchanged; only wall time drops. Degree is the effective
  // sub-build degree already admitted by the policy.
  ParallelScan merge_scan;
  merge_scan.degree = stats->degree;
  const auto merge_start = std::chrono::steady_clock::now();
  auto merged = options.test_fault == HullCookOptions::TestFault::MergeFailure
                    ? Result<SerialOutcome>(make_error(
                          ErrorCode::Internal,
                          "test-only injected merge failure"))
                    : build_serial_faces(union_pts, probe, &merge_scan);
  stats->merge_ms = std::chrono::duration<double, std::milli>(
                        std::chrono::steady_clock::now() - merge_start)
                        .count();
  if (!merged) {
    if (merged.error().code == ErrorCode::Unavailable) {
      stats->partial_discarded = true;
      return finish(merged.error());
    }
    // Trigger 4: by the union invariants above, the union
    // point set spans 3D, so the merge builder's degeneracy
    // rejections (InvalidArgument) cannot fire here; reaching
    // this branch means an Internal validation failure, i.e.
    // builder corruption. Defensive fallback, geometrically
    // unreachable (synthetic seam coverage only).
    note_fallback(stats, HullFallbackReason::MergeNonManifold);
    return finish(run_serial());
  }
  if (merged.value().used_vertices.size() > union_count) {
    note_fallback(stats, HullFallbackReason::MergeConsistencyAssertion);
    return finish(run_serial());
  }
  // Remap merged faces to global point indices, then run the
  // shared canonicalization. Guard-band -> fallback (trigger 3).
  SerialOutcome global_outcome;
  global_outcome.volume = merged.value().volume;
  global_outcome.faces.reserve(merged.value().faces.size());
  for (const Face& face : merged.value().faces) {
    Face remapped = face;
    for (int e = 0; e < 3; ++e) {
      remapped.v[e] = union_index[static_cast<std::size_t>(face.v[e])];
    }
    global_outcome.faces.push_back(remapped);
  }
  // Canonicalize once, in place: the guard-band check and the
  // assemble step share this single canonicalization (the
  // canonical form is a pure function of the face set, so the
  // former double run was pure waste). Guard-band -> fallback
  // (trigger 3).
  const auto canon_start = std::chrono::steady_clock::now();
  const bool canonical_ok = canonicalize_faces(pts, global_outcome.faces);
  stats->canonicalize_ms += std::chrono::duration<double, std::milli>(
                                std::chrono::steady_clock::now() - canon_start)
                                .count();
  if (!canonical_ok) {
    note_fallback(stats, HullFallbackReason::CanonicalizationGuardBand);
    return finish(run_serial());
  }
  stats->parallel_used = true;
  bool canonicalized = false;
  HullBuildResult result = assemble_result(sorted, pts, std::move(global_outcome),
                                           canonicalized, true, stats);
  return finish(result);
}

Result<HullBuildResult> build_convex_hull(const std::vector<Vec3>& points,
                                          const std::atomic<bool>* cancel_flag) {
  return build_convex_hull(points, cancel_flag, HullCookOptions{});
}

}  // namespace wf::physics::detail
