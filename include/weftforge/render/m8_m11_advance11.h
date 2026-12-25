// Shuttleforge M8-M11 advance, eleventh cut (2026-12-25
// late, based on advance10). Data-layer pieces only:
//
//  M10+: AvAlignSim -- joint audio-clock + present-pacing
//      model. Audio is the master clock (advance9
//      AudioClockSync, drift_ppm device error); presentation
//      ticks land on the vsync grid (refresh_hz, advance10
//      PresentPacing grid). Each vsync tick feeds the
//      counted audio sample position to the sync model and
//      records the audio/video offset (sync error in ms),
//      the named correction decision (PRESENT / DROP_FRAME
//      / REPEAT_FRAME / RATE_TRIM with its rate factor),
//      and aggregate max/final offset. Deterministic:
//      same config -> same decisions and hash; changing
//      drift or refresh changes the hash. No audio device,
//      no real vsync, no GPU presentation (NOT_VERIFIED
//      beyond this model).
//
//  AICL+: package console rows over advance10
//      AiclBatchLoadResult -- the per-package status rows
//      an editor panel renders after a batch load: counts
//      per outcome, a named package status (ALL_LOADED /
//      PARTIAL / ROLLED_BACK / FAILED / BATCH_REFUSED),
//      first named error, load-order index, plus a
//      deterministic text rendering and summary hash.
//      Pure data layer over the batch result; it loads
//      nothing and cannot widen AiPolicy (A3 online
//      channel still needs owner authorization, not done).
//
//  M11+: QEM LOD executor -- a real quadratic-error-metric
//      edge-collapse simplifier (own implementation;
//      algorithm shape follows the classic Garland-Heckbert
//      quadric method also used by WEFT MODEL FORGE, no
//      code copied) wired as an advance10 LodExecutor:
//      mesh provider + stats sink are injected, levels are
//      generated at ratio 0.5^level, per-level face/vertex
//      counts and sampled error (original vertices to
//      nearest simplified vertex, an upper-bound style
//      sample, disclosed) are reported to the sink.
//      Named refusals: missing provider/sink, empty or
//      degenerate mesh, invalid ratio/levels. This
//      generates LOD geometry for whatever mesh the caller
//      supplies; it fabricates no formal asset --
//      formal_assets_present stays 0 until a real licensed
//      file passes the advance9 gate.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance10.h"

namespace wf::milestone {

// ============================ M10+ ==========================
// Joint audio-clock / vsync-grid alignment simulation.
struct AvAlignConfig {
  double refresh_hz = 60.0;    // vsync grid (present pacing)
  double fps = 24.0;           // content frame rate
  double sample_rate = 48000.0;
  double drift_ppm = 0.0;      // audio device clock error
  double duration_s = 10.0;
  double trim_threshold_frames = 0.1;
  double hard_threshold_frames = 0.5;
};

struct AvAlignTick {
  std::int64_t vsync_index = 0;
  std::int64_t audio_samples = 0;  // counted device samples
  std::int64_t frame = -1;         // frame shown this tick
  AudioSyncDecision decision = AudioSyncDecision::Present;
  double offset_ms = 0.0;  // sync error before decision, ms;
                           // + = video behind audio
  double rate_factor = 1.0;
};

struct AvAlignResult {
  std::string error;
  std::vector<AvAlignTick> ticks;
  std::int64_t presented = 0;
  std::int64_t dropped = 0;    // frames skipped by DROP_FRAME
  std::int64_t repeated = 0;   // REPEAT_FRAME ticks
  std::int64_t rate_trims = 0;
  double max_abs_offset_ms = 0.0;
  double final_offset_ms = 0.0;
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline AvAlignResult simulate_av_align(
    const AvAlignConfig& cfg) {
  AvAlignResult out;
  if (!std::isfinite(cfg.refresh_hz) || cfg.refresh_hz <= 0.0) {
    out.error = "AV_ALIGN_REFRESH_INVALID";
    return out;
  }
  if (!std::isfinite(cfg.duration_s) || cfg.duration_s <= 0.0 ||
      cfg.duration_s > 3600.0) {
    out.error = "AV_ALIGN_DURATION_INVALID";
    return out;
  }
  AudioSyncConfig ac;
  ac.sample_rate = cfg.sample_rate;
  ac.fps = cfg.fps;
  ac.drift_ppm = cfg.drift_ppm;
  ac.trim_threshold_frames = cfg.trim_threshold_frames;
  ac.hard_threshold_frames = cfg.hard_threshold_frames;
  AudioClockSync sync(ac);
  if (!sync.ok()) {
    out.error = sync.error();
    return out;
  }
  const std::int64_t tick_count = static_cast<std::int64_t>(
      std::llround(cfg.duration_s * cfg.refresh_hz));
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
  };
  mix(static_cast<std::uint64_t>(std::llround(cfg.refresh_hz * 1000)));
  mix(static_cast<std::uint64_t>(
      std::llround((cfg.drift_ppm + 1.0e6) * 1000)));
  for (std::int64_t k = 0; k < tick_count; ++k) {
    // Counted samples at this vsync: true time k/refresh,
    // device counts fast/slow by drift_ppm.
    const double true_s =
        static_cast<double>(k) / cfg.refresh_hz;
    const std::int64_t samples = static_cast<std::int64_t>(
        std::llround(true_s * cfg.sample_rate *
                     (1.0 + cfg.drift_ppm / 1.0e6)));
    AudioSyncSample s = sync.present(samples);
    if (!s.ok()) {
      out.error = s.error;
      out.ticks.clear();
      return out;
    }
    AvAlignTick t;
    t.vsync_index = k;
    t.audio_samples = samples;
    t.frame = s.frame;
    t.decision = s.decision;
    t.offset_ms = s.sync_error_frames / cfg.fps * 1000.0;
    t.rate_factor = s.suggested_rate_factor;
    out.ticks.push_back(t);
    out.max_abs_offset_ms =
        std::max(out.max_abs_offset_ms, std::abs(t.offset_ms));
    out.final_offset_ms = t.offset_ms;
    switch (s.decision) {
      case AudioSyncDecision::Present: ++out.presented; break;
      case AudioSyncDecision::DropFrame:
        ++out.presented;
        out.dropped += s.dropped_frames;
        break;
      case AudioSyncDecision::RepeatFrame:
        ++out.repeated;
        break;
      case AudioSyncDecision::RateTrim:
        ++out.presented;
        ++out.rate_trims;
        break;
    }
    mix(static_cast<std::uint64_t>(s.frame + 2));
    mix(static_cast<std::uint64_t>(s.decision) + 1);
    mix(static_cast<std::uint64_t>(
        std::llround((t.offset_ms + 1000.0) * 1000.0)));
  }
  out.hash = h;
  return out;
}

// ============================ AICL+ =========================
// Package-level console rows over a batch load result.
enum class AiclPackageStatus {
  AllLoaded,
  Partial,      // some loaded, some failed/skipped
  RolledBack,   // ALL_OR_NOTHING undid this package
  Failed,       // nothing of this package is loaded
  BatchRefused, // batch-level refusal before any load
};
inline const char* aicl_package_status_name(
    AiclPackageStatus s) {
  switch (s) {
    case AiclPackageStatus::AllLoaded: return "ALL_LOADED";
    case AiclPackageStatus::Partial: return "PARTIAL";
    case AiclPackageStatus::RolledBack: return "ROLLED_BACK";
    case AiclPackageStatus::Failed: return "FAILED";
    case AiclPackageStatus::BatchRefused:
      return "BATCH_REFUSED";
  }
  return "?";
}

struct AiclPackageConsoleRow {
  std::string package_name;
  std::size_t load_order_index = 0;  // in package_load_order
  AiclPackageStatus status = AiclPackageStatus::Failed;
  std::size_t scripts = 0;
  std::size_t loaded = 0;
  std::size_t failed = 0;
  std::size_t skipped = 0;       // DEPENDENCY_FAILED
  std::size_t rolled_back = 0;   // incl. ROLLBACK_FAILED
  std::string first_error;       // first named non-loaded
  bool healthy() const {
    return status == AiclPackageStatus::AllLoaded;
  }
};

struct AiclPackageConsoleSummary {
  std::string batch_error;  // "" when the batch ran
  std::string policy;       // rollback policy name
  std::vector<AiclPackageConsoleRow> rows;  // load order
  std::size_t packages = 0;
  std::size_t all_loaded = 0;
  std::size_t partial = 0;
  std::size_t rolled_back = 0;
  std::size_t failed = 0;
  std::uint64_t hash = 0;
  bool ok() const { return batch_error.empty(); }
  bool all_healthy() const {
    return batch_error.empty() && partial == 0 &&
           rolled_back == 0 && failed == 0;
  }
};

inline AiclPackageConsoleSummary aicl_package_console_rows(
    const AiclBatchLoadResult& batch) {
  AiclPackageConsoleSummary out;
  out.batch_error = batch.error;
  out.policy = aicl_batch_rollback_policy_name(batch.policy);
  std::map<std::string, AiclPackageConsoleRow> by_name;
  for (std::size_t i = 0; i < batch.package_load_order.size();
       ++i) {
    AiclPackageConsoleRow row;
    row.package_name = batch.package_load_order[i];
    row.load_order_index = i;
    by_name[row.package_name] = row;
  }
  for (const AiclBatchScriptResult& r : batch.scripts) {
    auto it = by_name.find(r.package_name);
    if (it == by_name.end()) {
      AiclPackageConsoleRow row;
      row.package_name = r.package_name;
      row.load_order_index = by_name.size();
      it = by_name.emplace(r.package_name, row).first;
    }
    AiclPackageConsoleRow& row = it->second;
    ++row.scripts;
    switch (r.outcome) {
      case AiclBatchScriptOutcome::Loaded: ++row.loaded; break;
      case AiclBatchScriptOutcome::Failed: ++row.failed; break;
      case AiclBatchScriptOutcome::DependencyFailed:
        ++row.skipped;
        break;
      case AiclBatchScriptOutcome::RolledBack:
      case AiclBatchScriptOutcome::RollbackFailed:
        ++row.rolled_back;
        break;
    }
    if (r.outcome != AiclBatchScriptOutcome::Loaded &&
        row.first_error.empty()) {
      row.first_error = r.error.empty()
          ? std::string(aicl_batch_script_outcome_name(
                r.outcome)) + ":" + r.path
          : r.error;
    }
  }
  for (auto& [name, row] : by_name) {
    if (!batch.error.empty() && batch.scripts.empty()) {
      row.status = AiclPackageStatus::BatchRefused;
      if (row.first_error.empty()) row.first_error = batch.error;
    } else if (row.scripts > 0 && row.loaded == row.scripts) {
      row.status = AiclPackageStatus::AllLoaded;
    } else if (row.rolled_back > 0 && row.loaded == 0) {
      row.status = AiclPackageStatus::RolledBack;
    } else if (row.loaded > 0) {
      row.status = AiclPackageStatus::Partial;
    } else {
      row.status = AiclPackageStatus::Failed;
    }
    out.rows.push_back(row);
  }
  std::sort(out.rows.begin(), out.rows.end(),
            [](const AiclPackageConsoleRow& a,
               const AiclPackageConsoleRow& b) {
              if (a.load_order_index != b.load_order_index)
                return a.load_order_index < b.load_order_index;
              return a.package_name < b.package_name;
            });
  out.packages = out.rows.size();
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
  };
  for (const AiclPackageConsoleRow& row : out.rows) {
    switch (row.status) {
      case AiclPackageStatus::AllLoaded: ++out.all_loaded; break;
      case AiclPackageStatus::Partial: ++out.partial; break;
      case AiclPackageStatus::RolledBack:
        ++out.rolled_back;
        break;
      case AiclPackageStatus::Failed:
      case AiclPackageStatus::BatchRefused:
        ++out.failed;
        break;
    }
    for (char c : row.package_name)
      mix(static_cast<unsigned char>(c));
    mix(static_cast<std::uint64_t>(row.status) + 1);
    mix(row.loaded * 1000003ull + row.failed * 1009ull +
        row.skipped * 37ull + row.rolled_back);
  }
  out.hash = h;
  return out;
}

// Deterministic one-line-per-package text rendering (what
// a panel/log shows; stable for tests and diffs).
inline std::vector<std::string> aicl_package_console_lines(
    const AiclPackageConsoleSummary& s) {
  std::vector<std::string> lines;
  for (const AiclPackageConsoleRow& r : s.rows) {
    std::string line = r.package_name + " " +
        aicl_package_status_name(r.status) + " loaded=" +
        std::to_string(r.loaded) + "/" +
        std::to_string(r.scripts) + " failed=" +
        std::to_string(r.failed) + " skipped=" +
        std::to_string(r.skipped) + " rolled_back=" +
        std::to_string(r.rolled_back);
    if (!r.first_error.empty())
      line += " first_error=" + r.first_error;
    lines.push_back(line);
  }
  return lines;
}

// ============================ M11+ ==========================
// QEM edge-collapse LOD generation + executor adapter.
struct LodVec3 {
  double x = 0, y = 0, z = 0;
  LodVec3 operator+(const LodVec3& o) const {
    return {x + o.x, y + o.y, z + o.z};
  }
  LodVec3 operator-(const LodVec3& o) const {
    return {x - o.x, y - o.y, z - o.z};
  }
  LodVec3 operator*(double s) const { return {x * s, y * s, z * s}; }
};
inline double lod_dot(const LodVec3& a, const LodVec3& b) {
  return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline LodVec3 lod_cross(const LodVec3& a, const LodVec3& b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
          a.x * b.y - a.y * b.x};
}

struct LodMesh {
  std::vector<LodVec3> positions;
  std::vector<std::array<std::uint32_t, 3>> faces;
};

struct LodLevelStats {
  int level = 0;             // 0 = original
  double ratio = 1.0;        // target face ratio
  std::size_t faces = 0;
  std::size_t vertices = 0;  // referenced vertices
  std::size_t collapses = 0;
  // Sampled error: max/mean distance from each original
  // vertex to the nearest vertex of this level. An
  // upper-bound style sample (vertex-to-vertex, not
  // point-to-surface), disclosed as such.
  double error_max = 0.0;
  double error_mean = 0.0;
};

struct QemSimplifyResult {
  std::string error;
  LodMesh mesh;
  LodLevelStats stats;
  bool ok() const { return error.empty(); }
};

namespace qem_detail {
// Symmetric 4x4 quadric stored as 10 coefficients.
struct Quadric {
  double m[10] = {};
  void add_plane(double a, double b, double c, double d,
                 double w) {
    const double p[4] = {a, b, c, d};
    int k = 0;
    for (int i = 0; i < 4; ++i)
      for (int j = i; j < 4; ++j) m[k++] += w * p[i] * p[j];
  }
  void add(const Quadric& o) {
    for (int i = 0; i < 10; ++i) m[i] += o.m[i];
  }
  double eval(const LodVec3& v) const {
    const double x = v.x, y = v.y, z = v.z;
    return m[0] * x * x + 2 * m[1] * x * y + 2 * m[2] * x * z +
           2 * m[3] * x + m[4] * y * y + 2 * m[5] * y * z +
           2 * m[6] * y + m[7] * z * z + 2 * m[8] * z + m[9];
  }
  // Optimal point: solve A v = -b for the 3x3 block.
  bool optimal(LodVec3& out) const {
    const double a00 = m[0], a01 = m[1], a02 = m[2];
    const double a11 = m[4], a12 = m[5], a22 = m[7];
    const double det =
        a00 * (a11 * a22 - a12 * a12) -
        a01 * (a01 * a22 - a12 * a02) +
        a02 * (a01 * a12 - a11 * a02);
    if (std::abs(det) < 1e-14) return false;
    const double bx = -m[3], by = -m[6], bz = -m[8];
    out.x = (bx * (a11 * a22 - a12 * a12) -
             a01 * (by * a22 - a12 * bz) +
             a02 * (by * a12 - a11 * bz)) / det;
    out.y = (a00 * (by * a22 - a12 * bz) -
             bx * (a01 * a22 - a12 * a02) +
             a02 * (a01 * bz - by * a02)) / det;
    out.z = (a00 * (a11 * bz - by * a12) -
             a01 * (a01 * bz - by * a02) +
             bx * (a01 * a12 - a11 * a02)) / det;
    return std::isfinite(out.x) && std::isfinite(out.y) &&
           std::isfinite(out.z);
  }
};
}  // namespace qem_detail

// Simplify to at most ceil(ratio * faces) faces by cheapest
// QEM edge collapse. Deterministic: ties break by edge
// vertex ids. Collapses that would create a duplicate or
// degenerate face are skipped (edge marked blocked for
// this round); if no collapsible edge remains before the
// target, the result says so by name instead of pretending
// the ratio was reached.
inline QemSimplifyResult qem_simplify(const LodMesh& input,
                                      double ratio) {
  QemSimplifyResult out;
  if (input.positions.empty() || input.faces.empty()) {
    out.error = "LOD_MESH_EMPTY";
    return out;
  }
  if (!std::isfinite(ratio) || ratio <= 0.0 || ratio > 1.0) {
    out.error = "LOD_RATIO_INVALID";
    return out;
  }
  const std::size_t nv = input.positions.size();
  for (const auto& f : input.faces)
    for (std::uint32_t idx : f)
      if (idx >= nv) {
        out.error = "LOD_MESH_INDEX_OUT_OF_RANGE";
        return out;
      }
  std::vector<LodVec3> pos = input.positions;
  std::vector<std::array<std::uint32_t, 3>> faces = input.faces;
  std::vector<char> alive_v(nv, 1), alive_f(faces.size(), 1);
  std::vector<qem_detail::Quadric> quad(nv);
  std::size_t live_faces = 0;
  for (std::size_t i = 0; i < faces.size(); ++i) {
    const auto& f = faces[i];
    if (f[0] == f[1] || f[1] == f[2] || f[0] == f[2]) {
      alive_f[i] = 0;
      continue;
    }
    ++live_faces;
    const LodVec3& a = pos[f[0]];
    const LodVec3 n = lod_cross(pos[f[1]] - a, pos[f[2]] - a);
    const double len = std::sqrt(lod_dot(n, n));
    if (len < 1e-14) continue;
    const double area2 = len;  // 2*area weight
    const LodVec3 un = n * (1.0 / len);
    const double d = -lod_dot(un, a);
    for (std::uint32_t idx : f)
      quad[idx].add_plane(un.x, un.y, un.z, d, area2);
  }
  if (live_faces == 0) {
    out.error = "LOD_MESH_NO_VALID_FACES";
    return out;
  }
  const std::size_t target = std::max<std::size_t>(
      1, static_cast<std::size_t>(
             std::ceil(ratio * static_cast<double>(live_faces))));
  std::size_t collapses = 0;
  std::set<std::pair<std::uint32_t, std::uint32_t>> blocked;
  while (live_faces > target) {
    // Collect candidate edges from live faces.
    std::set<std::pair<std::uint32_t, std::uint32_t>> edges;
    for (std::size_t i = 0; i < faces.size(); ++i) {
      if (!alive_f[i]) continue;
      const auto& f = faces[i];
      for (int e = 0; e < 3; ++e) {
        std::uint32_t a = f[e], b = f[(e + 1) % 3];
        if (a > b) std::swap(a, b);
        if (a != b) edges.emplace(a, b);
      }
    }
    double best_cost = std::numeric_limits<double>::infinity();
    std::pair<std::uint32_t, std::uint32_t> best{0, 0};
    LodVec3 best_pos;
    bool found = false;
    for (const auto& e : edges) {
      if (blocked.count(e)) continue;
      qem_detail::Quadric q = quad[e.first];
      q.add(quad[e.second]);
      LodVec3 cand;
      double cost;
      if (q.optimal(cand)) {
        // Keep the optimum near the edge: far optima are
        // clamped back to the segment endpoints/midpoint
        // choice by cost, standard practice.
        const LodVec3 mid =
            (pos[e.first] + pos[e.second]) * 0.5;
        const double seg = std::sqrt(lod_dot(
            pos[e.second] - pos[e.first],
            pos[e.second] - pos[e.first]));
        const double off = std::sqrt(
            lod_dot(cand - mid, cand - mid));
        if (off > seg) cand = mid;
        cost = q.eval(cand);
      } else {
        cand = (pos[e.first] + pos[e.second]) * 0.5;
        cost = q.eval(cand);
      }
      if (cost < best_cost) {
        best_cost = cost;
        best = e;
        best_pos = cand;
        found = true;
      }
    }
    if (!found) break;
    const std::uint32_t keep = best.first, drop = best.second;
    // Validate: no duplicate face after remapping drop->keep.
    std::set<std::array<std::uint32_t, 3>> seen;
    bool bad = false;
    for (std::size_t i = 0; i < faces.size() && !bad; ++i) {
      if (!alive_f[i]) continue;
      auto f = faces[i];
      for (auto& idx : f)
        if (idx == drop) idx = keep;
      if (f[0] == f[1] || f[1] == f[2] || f[0] == f[2])
        continue;  // collapses away, fine
      auto key = f;
      std::sort(key.begin(), key.end());
      if (!seen.insert(key).second) bad = true;
    }
    if (bad) {
      blocked.insert(best);
      continue;
    }
    // Apply collapse.
    pos[keep] = best_pos;
    quad[keep].add(quad[drop]);
    alive_v[drop] = 0;
    for (std::size_t i = 0; i < faces.size(); ++i) {
      if (!alive_f[i]) continue;
      auto& f = faces[i];
      for (auto& idx : f)
        if (idx == drop) idx = keep;
      if (f[0] == f[1] || f[1] == f[2] || f[0] == f[2]) {
        alive_f[i] = 0;
        --live_faces;
      }
    }
    ++collapses;
    blocked.clear();
  }
  // Compact output.
  std::vector<std::uint32_t> remap(nv, UINT32_MAX);
  for (std::size_t i = 0; i < faces.size(); ++i) {
    if (!alive_f[i]) continue;
    std::array<std::uint32_t, 3> f;
    for (int e = 0; e < 3; ++e) {
      std::uint32_t idx = faces[i][e];
      if (remap[idx] == UINT32_MAX) {
        remap[idx] = static_cast<std::uint32_t>(
            out.mesh.positions.size());
        out.mesh.positions.push_back(pos[idx]);
      }
      f[e] = remap[idx];
    }
    out.mesh.faces.push_back(f);
  }
  out.stats.ratio = ratio;
  out.stats.faces = out.mesh.faces.size();
  out.stats.vertices = out.mesh.positions.size();
  out.stats.collapses = collapses;
  // Sampled error vs original vertices.
  double sum = 0.0, mx = 0.0;
  for (const LodVec3& p : input.positions) {
    double best = std::numeric_limits<double>::infinity();
    for (const LodVec3& q : out.mesh.positions) {
      const LodVec3 d = p - q;
      best = std::min(best, lod_dot(d, d));
    }
    const double dist = std::sqrt(best);
    sum += dist;
    mx = std::max(mx, dist);
  }
  out.stats.error_max = mx;
  out.stats.error_mean =
      input.positions.empty()
          ? 0.0
          : sum / static_cast<double>(input.positions.size());
  if (out.mesh.faces.size() > target) {
    out.error = "LOD_TARGET_UNREACHABLE:faces=" +
                std::to_string(out.mesh.faces.size()) +
                " target=" + std::to_string(target);
  }
  return out;
}

// Executor adapter for AssetImportPipeline: provider
// supplies the source mesh for a task ("" error + mesh),
// sink receives per-level stats (level 0 = original).
// Ratios: level L targets 0.5^L of the original faces.
using LodMeshProvider = std::function<std::string(
    const LodGenerationJob&, LodMesh&)>;
using LodStatsSink = std::function<void(
    const LodGenerationJob&,
    const std::vector<LodLevelStats>&)>;
inline LodExecutor make_qem_lod_executor(
    LodMeshProvider provider, LodStatsSink sink) {
  return [provider = std::move(provider),
          sink = std::move(sink)](
             const LodGenerationJob& job) -> std::string {
    if (!provider) return "LOD_MESH_PROVIDER_MISSING";
    if (!sink) return "LOD_STATS_SINK_MISSING";
    if (job.lod_levels < 1 || job.lod_levels > 8)
      return "LOD_LEVELS_INVALID:" +
             std::to_string(job.lod_levels);
    LodMesh mesh;
    const std::string perr = provider(job, mesh);
    if (!perr.empty()) return perr;
    std::vector<LodLevelStats> levels;
    for (int level = 0; level < job.lod_levels; ++level) {
      const double ratio = std::pow(0.5, level);
      QemSimplifyResult r = qem_simplify(mesh, ratio);
      if (!r.ok()) return r.error;
      r.stats.level = level;
      levels.push_back(r.stats);
    }
    sink(job, levels);
    return "";
  };
}

}  // namespace wf::milestone
