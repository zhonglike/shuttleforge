#pragma once
// Shuttleforge asset-pipeline validation layer (2026-12-25,
// clean-room). Complements assets/asset_foundation.h
// (content-addressed identity, license registry, cook order --
// untouched): this layer adds the concrete import validators
// (mesh / texture / audio), a named-reference dependency
// closure with cycle + missing reporting, license/source
// completeness gating, and a package manifest builder.
// The manifest is a list + hashes + total size ONLY: nothing
// here writes a package file, cooks assets, or claims an
// import from any real file format (glTF/PNG/WAV parsing lives
// elsewhere / not at all). Validators run on in-memory data
// supplied by the caller.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace wf::assetpipe {

enum class Severity { Warning, Error };
struct Issue {
  std::string code;      // stable named code, e.g. "DegenerateTriangle"
  Severity severity = Severity::Error;
  std::string detail;
};
struct Report {
  std::vector<Issue> issues;
  bool ok() const {  // no errors (warnings allowed)
    for (const auto& i : issues)
      if (i.severity == Severity::Error) return false;
    return true;
  }
  bool has(const std::string& code) const {
    for (const auto& i : issues)
      if (i.code == code) return true;
    return false;
  }
  std::size_t count(const std::string& code) const {
    std::size_t n = 0;
    for (const auto& i : issues)
      if (i.code == code) ++n;
    return n;
  }
};

// ---- Mesh ---------------------------------------------------------------
struct MeshData {
  std::vector<std::array<float, 3>> positions;
  std::vector<std::uint32_t> indices;   // triangle list
  std::vector<std::array<float, 3>> normals;  // empty = missing
  std::vector<std::array<float, 2>> uvs;      // empty = missing
};
struct MeshBudget {
  std::size_t warn_triangles = 50000;
  std::size_t max_triangles = 500000;
  float degenerate_area_eps = 1e-12f;
};
struct MeshReport {
  Report report;
  std::size_t triangles = 0;
  std::size_t degenerate = 0;
  std::array<float, 3> bounds_min{0, 0, 0};
  std::array<float, 3> bounds_max{0, 0, 0};
  bool has_bounds = false;
};
inline MeshReport validate_mesh(const MeshData& mesh,
                                const MeshBudget& budget = {}) {
  MeshReport r;
  auto err = [&](const char* code, std::string d) {
    r.report.issues.push_back({code, Severity::Error, std::move(d)});
  };
  auto warn = [&](const char* code, std::string d) {
    r.report.issues.push_back({code, Severity::Warning, std::move(d)});
  };
  if (mesh.positions.empty()) {
    err("EmptyMesh", "no vertices");
    return r;
  }
  bool finite = true;
  r.bounds_min = mesh.positions[0];
  r.bounds_max = mesh.positions[0];
  for (const auto& p : mesh.positions) {
    for (int a = 0; a < 3; ++a) {
      if (!std::isfinite(p[a])) finite = false;
      r.bounds_min[a] = std::min(r.bounds_min[a], p[a]);
      r.bounds_max[a] = std::max(r.bounds_max[a], p[a]);
    }
  }
  r.has_bounds = finite;
  if (!finite) err("NonFiniteVertex", "NaN/Inf in positions");
  if (mesh.indices.empty()) err("MissingIndices", "no index buffer");
  if (mesh.indices.size() % 3 != 0)
    err("IndexCountNotMultipleOf3",
        std::to_string(mesh.indices.size()) + " indices");
  r.triangles = mesh.indices.size() / 3;
  std::size_t out_of_range = 0;
  for (std::uint32_t idx : mesh.indices)
    if (idx >= mesh.positions.size()) ++out_of_range;
  if (out_of_range)
    err("IndexOutOfRange", std::to_string(out_of_range) +
                               " indices >= vertex count " +
                               std::to_string(mesh.positions.size()));
  if (finite && out_of_range == 0) {
    for (std::size_t t = 0; t + 2 < mesh.indices.size(); t += 3) {
      const auto& a = mesh.positions[mesh.indices[t]];
      const auto& b = mesh.positions[mesh.indices[t + 1]];
      const auto& c = mesh.positions[mesh.indices[t + 2]];
      const float ux = b[0]-a[0], uy = b[1]-a[1], uz = b[2]-a[2];
      const float vx = c[0]-a[0], vy = c[1]-a[1], vz = c[2]-a[2];
      const float cx = uy*vz-uz*vy, cy = uz*vx-ux*vz, cz = ux*vy-uy*vx;
      const float area2 = std::sqrt(cx*cx + cy*cy + cz*cz);
      if (area2 <= budget.degenerate_area_eps) ++r.degenerate;
    }
    if (r.degenerate)
      warn("DegenerateTriangle",
           std::to_string(r.degenerate) + " zero-area triangles");
  }
  if (mesh.normals.empty())
    warn("MissingNormals", "no normal attribute");
  else if (mesh.normals.size() != mesh.positions.size())
    err("NormalCountMismatch", std::to_string(mesh.normals.size()) +
                                   " normals vs " +
                                   std::to_string(mesh.positions.size()) +
                                   " vertices");
  if (mesh.uvs.empty())
    warn("MissingUvs", "no uv attribute");
  else if (mesh.uvs.size() != mesh.positions.size())
    err("UvCountMismatch", std::to_string(mesh.uvs.size()) + " uvs vs " +
                               std::to_string(mesh.positions.size()) +
                               " vertices");
  if (r.triangles > budget.max_triangles)
    err("TriBudgetExceeded", std::to_string(r.triangles) + " > " +
                                 std::to_string(budget.max_triangles));
  else if (r.triangles > budget.warn_triangles)
    warn("TriBudgetWarning", std::to_string(r.triangles) + " > " +
                                 std::to_string(budget.warn_triangles));
  return r;
}

// ---- Texture --------------------------------------------------------------
enum class TextureFormat { R8, RG8, RGB8, RGBA8, RGBA16F, BC7, Unknown };
inline int format_channels(TextureFormat f) {
  switch (f) {
    case TextureFormat::R8: return 1;
    case TextureFormat::RG8: return 2;
    case TextureFormat::RGB8: return 3;
    case TextureFormat::RGBA8: return 4;
    case TextureFormat::RGBA16F: return 4;
    case TextureFormat::BC7: return 4;
    case TextureFormat::Unknown: return 0;
  }
  return 0;
}
struct TextureDesc {
  std::uint32_t width = 0, height = 0;
  TextureFormat format = TextureFormat::Unknown;
  int declared_channels = 0;   // 0 = undeclared
  bool require_pot = false;    // mipmapped/compressed targets
  std::uint32_t warn_dimension = 4096;
  std::uint32_t max_dimension = 16384;
};
inline bool is_pot(std::uint32_t v) { return v != 0 && (v & (v - 1)) == 0; }
inline Report validate_texture(const TextureDesc& t) {
  Report r;
  auto err = [&](const char* c, std::string d) {
    r.issues.push_back({c, Severity::Error, std::move(d)});
  };
  auto warn = [&](const char* c, std::string d) {
    r.issues.push_back({c, Severity::Warning, std::move(d)});
  };
  if (t.width == 0 || t.height == 0)
    err("ZeroDimension", std::to_string(t.width) + "x" +
                             std::to_string(t.height));
  if (t.format == TextureFormat::Unknown)
    err("UnknownFormat", "texture format not declared");
  if (t.declared_channels != 0 && t.format != TextureFormat::Unknown &&
      t.declared_channels != format_channels(t.format))
    err("ChannelMismatch", "declared " +
                               std::to_string(t.declared_channels) +
                               " channels, format has " +
                               std::to_string(format_channels(t.format)));
  const bool pot = is_pot(t.width) && is_pot(t.height);
  if (!pot && t.width && t.height) {
    if (t.require_pot || t.format == TextureFormat::BC7)
      err("NonPowerOfTwo", std::to_string(t.width) + "x" +
                               std::to_string(t.height) +
                               " (required POT/compressed)");
    else
      warn("NonPowerOfTwo", std::to_string(t.width) + "x" +
                                std::to_string(t.height));
  }
  const std::uint32_t dim = std::max(t.width, t.height);
  if (dim > t.max_dimension)
    err("DimensionTooLarge", std::to_string(dim) + " > " +
                                 std::to_string(t.max_dimension));
  else if (dim > t.warn_dimension)
    warn("DimensionLarge", std::to_string(dim) + " > " +
                               std::to_string(t.warn_dimension));
  return r;
}

// ---- Audio ------------------------------------------------------------------
struct AudioDesc {
  std::uint32_t sample_rate = 0;
  int channels = 0;
  std::vector<float> samples;  // interleaved, nominal [-1, 1]
};
struct AudioReport {
  Report report;
  double duration_s = 0;
  std::size_t clipped = 0;
  float peak = 0;
  double dc_offset = 0;
};
inline AudioReport validate_audio(const AudioDesc& a) {
  AudioReport r;
  auto err = [&](const char* c, std::string d) {
    r.report.issues.push_back({c, Severity::Error, std::move(d)});
  };
  auto warn = [&](const char* c, std::string d) {
    r.report.issues.push_back({c, Severity::Warning, std::move(d)});
  };
  static const std::set<std::uint32_t> kRates = {
      8000, 11025, 16000, 22050, 32000, 44100, 48000, 88200, 96000, 192000};
  if (!kRates.count(a.sample_rate))
    err("UnsupportedSampleRate", std::to_string(a.sample_rate) + " Hz");
  if (!(a.channels == 1 || a.channels == 2 || a.channels == 6 ||
        a.channels == 8))
    err("UnsupportedChannelCount", std::to_string(a.channels));
  if (a.samples.empty()) {
    err("EmptyAudio", "no samples");
    return r;
  }
  if (a.channels > 0 &&
      a.samples.size() % static_cast<std::size_t>(a.channels) != 0)
    err("PartialFrame", std::to_string(a.samples.size()) +
                            " samples not divisible by channels");
  double sum = 0;
  bool finite = true;
  for (float s : a.samples) {
    if (!std::isfinite(s)) { finite = false; continue; }
    r.peak = std::max(r.peak, std::fabs(s));
    if (std::fabs(s) >= 0.999f) ++r.clipped;
    sum += s;
  }
  if (!finite) err("NonFiniteSample", "NaN/Inf in samples");
  r.dc_offset = sum / static_cast<double>(a.samples.size());
  if (a.sample_rate && a.channels > 0)
    r.duration_s = static_cast<double>(a.samples.size()) /
                   (static_cast<double>(a.sample_rate) * a.channels);
  if (r.clipped)
    warn("Clipping", std::to_string(r.clipped) +
                         " samples at/over 0.999 full scale");
  if (r.peak < 1e-4f) warn("NearSilent", "peak below -80 dBFS");
  if (std::fabs(r.dc_offset) > 0.01)
    warn("DcOffset", "mean " + std::to_string(r.dc_offset));
  return r;
}

// ---- Registry: dependencies, license gate, manifest -------------------------
struct AssetRecord {
  std::string id;        // stable named reference, e.g. "mesh/hero"
  std::string kind;      // "mesh" | "texture" | "audio" | ...
  std::string source;    // provenance; empty = unregistered origin
  std::string license;   // e.g. "CC0-1.0"; empty = unknown rights
  std::vector<std::string> dependencies;
  std::uint64_t size_bytes = 0;
  std::string content_hash;  // caller-supplied; empty = unhashed
};
enum class PipeError {
  None, DuplicateAsset, EmptyAssetId, MissingDependency,
  DependencyCycle, LicenseIncomplete, AssetNotFound
};
inline const char* pipe_error_name(PipeError e) {
  switch (e) {
    case PipeError::None: return "None";
    case PipeError::DuplicateAsset: return "DuplicateAsset";
    case PipeError::EmptyAssetId: return "EmptyAssetId";
    case PipeError::MissingDependency: return "MissingDependency";
    case PipeError::DependencyCycle: return "DependencyCycle";
    case PipeError::LicenseIncomplete: return "LicenseIncomplete";
    case PipeError::AssetNotFound: return "AssetNotFound";
  }
  return "?";
}
inline std::uint64_t fnv1a64(const std::string& s) {
  std::uint64_t h = 1469598103934665603ull;
  for (unsigned char c : s) { h ^= c; h *= 1099511628211ull; }
  return h;
}
inline std::string hex64(std::uint64_t v) {
  static const char* digits = "0123456789abcdef";
  std::string out(16, '0');
  for (int i = 15; i >= 0; --i) { out[i] = digits[v & 0xf]; v >>= 4; }
  return out;
}

struct ClosureResult {
  PipeError error = PipeError::None;
  std::string detail;               // missing id / cycle path
  std::vector<std::string> order;   // dependencies before dependents
};
struct ManifestEntry {
  std::string id, kind, license, hash;
  std::uint64_t size_bytes = 0;
};
struct ManifestResult {
  PipeError error = PipeError::None;
  std::string detail;  // offending asset id(s)
  std::vector<ManifestEntry> entries;  // closure order
  std::uint64_t total_bytes = 0;
  std::string manifest_hash;  // FNV-1a over canonical entry lines
};

class AssetRegistry {
 public:
  PipeError add(AssetRecord rec) {
    if (rec.id.empty()) return PipeError::EmptyAssetId;
    if (records_.count(rec.id)) return PipeError::DuplicateAsset;
    records_[rec.id] = std::move(rec);
    return PipeError::None;
  }
  bool contains(const std::string& id) const { return records_.count(id); }
  std::size_t size() const { return records_.size(); }

  // Transitive closure of roots, dependencies first,
  // deterministic (roots/deps visited in given order, each
  // asset emitted once). Missing refs and cycles are named.
  ClosureResult closure(const std::vector<std::string>& roots) const {
    ClosureResult r;
    std::set<std::string> done;
    std::vector<std::string> stack;  // current DFS path
    std::set<std::string> on_stack;
    std::function<bool(const std::string&)> visit =
        [&](const std::string& id) -> bool {
      if (done.count(id)) return true;
      auto it = records_.find(id);
      if (it == records_.end()) {
        r.error = PipeError::MissingDependency;
        r.detail = id;
        return false;
      }
      if (on_stack.count(id)) {
        r.error = PipeError::DependencyCycle;
        std::string path;
        bool in_cycle = false;
        for (const auto& s : stack) {
          if (s == id) in_cycle = true;
          if (in_cycle) path += (path.empty() ? "" : "->") + s;
        }
        r.detail = path + "->" + id;
        return false;
      }
      stack.push_back(id);
      on_stack.insert(id);
      for (const auto& dep : it->second.dependencies)
        if (!visit(dep)) return false;
      stack.pop_back();
      on_stack.erase(id);
      done.insert(id);
      r.order.push_back(id);
      return true;
    };
    for (const auto& root : roots)
      if (!visit(root)) { r.order.clear(); return r; }
    return r;
  }

  // Assets in the closure lacking source or license.
  std::vector<std::string> license_gaps(
      const std::vector<std::string>& closure_order) const {
    std::vector<std::string> gaps;
    for (const auto& id : closure_order) {
      auto it = records_.find(id);
      if (it == records_.end() || it->second.source.empty() ||
          it->second.license.empty())
        gaps.push_back(id);
    }
    return gaps;
  }

  // Build a package manifest. Blocked (no entries) when any
  // closure asset lacks source/license, a dependency is
  // missing, or the graph cycles. This does NOT write or
  // imply a real package file.
  ManifestResult build_manifest(
      const std::vector<std::string>& roots) const {
    ManifestResult m;
    ClosureResult c = closure(roots);
    if (c.error != PipeError::None) {
      m.error = c.error;
      m.detail = c.detail;
      return m;
    }
    std::vector<std::string> gaps = license_gaps(c.order);
    if (!gaps.empty()) {
      m.error = PipeError::LicenseIncomplete;
      for (std::size_t i = 0; i < gaps.size(); ++i)
        m.detail += (i ? "," : "") + gaps[i];
      return m;
    }
    std::string canonical;
    for (const auto& id : c.order) {
      const AssetRecord& rec = records_.at(id);
      ManifestEntry e;
      e.id = rec.id;
      e.kind = rec.kind;
      e.license = rec.license;
      e.size_bytes = rec.size_bytes;
      e.hash = rec.content_hash.empty()
                   ? hex64(fnv1a64(rec.id + "|" + rec.source + "|" +
                                   std::to_string(rec.size_bytes)))
                   : rec.content_hash;
      m.total_bytes += e.size_bytes;
      canonical += e.id + "|" + e.kind + "|" + e.license + "|" + e.hash +
                   "|" + std::to_string(e.size_bytes) + "\n";
      m.entries.push_back(std::move(e));
    }
    m.manifest_hash = hex64(fnv1a64(canonical));
    return m;
  }

 private:
  std::map<std::string, AssetRecord> records_;
};

}  // namespace wf::assetpipe
