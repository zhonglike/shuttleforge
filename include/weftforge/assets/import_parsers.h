#pragma once
// Shuttleforge real file-format import parsers (2026-12-25,
// clean-room, header-only, zero new dependencies).
// Complements, does not replace: assets/gltf_loader.h (RHI
// scene upload via nlohmann/stb adapters) and
// assets/image_io.h (stb pixel decode). This layer parses
// bytes in memory only -- glTF 2.0 JSON + GLB subset, PNG
// header/chunks (NO pixel decode), WAV RIFF/fmt/data -- and
// feeds asset_pipeline.h validators. External URIs are
// registered, never fetched/read; path traversal is named-
// rejected. Morphs/sparse accessors are named-rejected,
// never silently dropped. Skins (joints +
// inverseBindMatrices) and animations (samplers/channels,
// STEP/LINEAR/CUBICSPLINE) parse into plain data since
// 2026-12-25 batch 2; weights/morph animation paths and
// unknown interpolation/path values stay named-rejected.
// Nothing here claims a real third-party file was tested.

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/assets/asset_pipeline.h"

namespace wf::assetpipe {

// ---- shared helpers ---------------------------------------------------------
inline std::uint32_t crc32_ieee(const std::uint8_t* data, std::size_t n) {
  std::uint32_t crc = 0xFFFFFFFFu;
  for (std::size_t i = 0; i < n; ++i) {
    crc ^= data[i];
    for (int k = 0; k < 8; ++k)
      crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
  }
  return crc ^ 0xFFFFFFFFu;
}
inline std::uint16_t rd_u16le(const std::uint8_t* p) {
  return static_cast<std::uint16_t>(p[0] | (p[1] << 8));
}
inline std::uint32_t rd_u32le(const std::uint8_t* p) {
  return static_cast<std::uint32_t>(p[0]) |
         (static_cast<std::uint32_t>(p[1]) << 8) |
         (static_cast<std::uint32_t>(p[2]) << 16) |
         (static_cast<std::uint32_t>(p[3]) << 24);
}
inline std::uint32_t rd_u32be(const std::uint8_t* p) {
  return (static_cast<std::uint32_t>(p[0]) << 24) |
         (static_cast<std::uint32_t>(p[1]) << 16) |
         (static_cast<std::uint32_t>(p[2]) << 8) |
         static_cast<std::uint32_t>(p[3]);
}

struct FileImportReport {
  std::string file;
  std::string kind;  // "gltf" | "png" | "wav"
  Report report;
  bool ok() const { return report.ok(); }
};
struct ImportSummary {
  std::size_t files = 0, ok_files = 0, errors = 0, warnings = 0;
};
inline ImportSummary summarize_imports(
    const std::vector<FileImportReport>& rs) {
  ImportSummary s;
  s.files = rs.size();
  for (const auto& r : rs) {
    if (r.ok()) ++s.ok_files;
    for (const auto& i : r.report.issues)
      (i.severity == Severity::Error ? s.errors : s.warnings)++;
  }
  return s;
}

// Provenance gate: an import without source/license is an
// error in its own report AND blocks the registry manifest
// (asset_pipeline license gate) when registered.
struct ImportProvenance {
  std::string source;
  std::string license;
};
inline void apply_license_gate(FileImportReport& r,
                               const ImportProvenance& p) {
  if (p.source.empty())
    r.report.issues.push_back(
        {"SourceMissing", Severity::Error, "no provenance source"});
  if (p.license.empty())
    r.report.issues.push_back(
        {"LicenseMissing", Severity::Error, "no license declared"});
}
inline PipeError register_import(AssetRegistry& reg, const std::string& id,
                                 const std::string& kind,
                                 const ImportProvenance& p,
                                 std::vector<std::string> deps,
                                 std::uint64_t size_bytes,
                                 const std::string& content_hash = "") {
  AssetRecord rec;
  rec.id = id;
  rec.kind = kind;
  rec.source = p.source;
  rec.license = p.license;
  rec.dependencies = std::move(deps);
  rec.size_bytes = size_bytes;
  rec.content_hash = content_hash;
  return reg.add(std::move(rec));
}

namespace detail {
inline void add_err(Report& r, const char* code, std::string d) {
  r.issues.push_back({code, Severity::Error, std::move(d)});
}
inline void add_warn(Report& r, const char* code, std::string d) {
  r.issues.push_back({code, Severity::Warning, std::move(d)});
}
inline void merge_report(Report& dst, const Report& src,
                         const std::string& prefix) {
  for (auto i : src.issues) {
    if (!prefix.empty()) i.detail = prefix + ": " + i.detail;
    dst.issues.push_back(std::move(i));
  }
}

// Minimal JSON parser (objects/arrays/strings/numbers/bool/
// null), depth+size capped. Enough for glTF; not a general
// JSON library. Duplicate keys: first wins on lookup.
struct Json {
  enum class Type { Null, Bool, Num, Str, Arr, Obj };
  Type type = Type::Null;
  bool boolean = false;
  double num = 0;
  std::string str;
  std::vector<Json> arr;
  std::vector<std::pair<std::string, Json>> obj;
  const Json* find(const char* key) const {
    if (type != Type::Obj) return nullptr;
    for (const auto& kv : obj)
      if (kv.first == key) return &kv.second;
    return nullptr;
  }
  bool is_obj() const { return type == Type::Obj; }
  bool is_arr() const { return type == Type::Arr; }
  bool is_str() const { return type == Type::Str; }
  bool is_num() const { return type == Type::Num; }
};
struct JsonParser {
  const char* p;
  const char* end;
  std::string error;
  void ws() {
    while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r'))
      ++p;
  }
  bool parse_value(Json& out, int depth) {
    if (depth > 64) { error = "nesting too deep"; return false; }
    ws();
    if (p >= end) { error = "unexpected end"; return false; }
    char c = *p;
    if (c == '{') {
      out.type = Json::Type::Obj;
      ++p; ws();
      if (p < end && *p == '}') { ++p; return true; }
      while (true) {
        Json key;
        if (!parse_string(key.str)) return false;
        ws();
        if (p >= end || *p != ':') { error = "expected ':'"; return false; }
        ++p;
        Json val;
        if (!parse_value(val, depth + 1)) return false;
        out.obj.emplace_back(std::move(key.str), std::move(val));
        ws();
        if (p < end && *p == ',') { ++p; continue; }
        if (p < end && *p == '}') { ++p; return true; }
        error = "expected ',' or '}'";
        return false;
      }
    }
    if (c == '[') {
      out.type = Json::Type::Arr;
      ++p; ws();
      if (p < end && *p == ']') { ++p; return true; }
      while (true) {
        Json val;
        if (!parse_value(val, depth + 1)) return false;
        out.arr.push_back(std::move(val));
        ws();
        if (p < end && *p == ',') { ++p; continue; }
        if (p < end && *p == ']') { ++p; return true; }
        error = "expected ',' or ']'";
        return false;
      }
    }
    if (c == '"') {
      out.type = Json::Type::Str;
      return parse_string(out.str);
    }
    if (c == 't' && match("true")) {
      out.type = Json::Type::Bool; out.boolean = true; return true;
    }
    if (c == 'f' && match("false")) {
      out.type = Json::Type::Bool; out.boolean = false; return true;
    }
    if (c == 'n' && match("null")) { out.type = Json::Type::Null; return true; }
    return parse_number(out);
  }
  bool match(const char* lit) {
    std::size_t n = std::strlen(lit);
    if (static_cast<std::size_t>(end - p) < n ||
        std::strncmp(p, lit, n) != 0)
      return false;
    p += n;
    return true;
  }
  bool parse_string(std::string& out) {
    ws();
    if (p >= end || *p != '"') { error = "expected string"; return false; }
    ++p;
    out.clear();
    while (p < end && *p != '"') {
      unsigned char c = static_cast<unsigned char>(*p++);
      if (c < 0x20) { error = "control char in string"; return false; }
      if (c != '\\') { out.push_back(static_cast<char>(c)); continue; }
      if (p >= end) break;
      char e = *p++;
      switch (e) {
        case '"': out.push_back('"'); break;
        case '\\': out.push_back('\\'); break;
        case '/': out.push_back('/'); break;
        case 'b': out.push_back('\b'); break;
        case 'f': out.push_back('\f'); break;
        case 'n': out.push_back('\n'); break;
        case 'r': out.push_back('\r'); break;
        case 't': out.push_back('\t'); break;
        case 'u': {
          std::uint32_t cp = 0;
          if (!hex4(cp)) return false;
          if (cp >= 0xD800 && cp <= 0xDBFF && end - p >= 6 &&
              p[0] == '\\' && p[1] == 'u') {
            const char* save = p;
            p += 2;
            std::uint32_t lo = 0;
            if (hex4(lo) && lo >= 0xDC00 && lo <= 0xDFFF)
              cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
            else
              p = save;
          }
          if (cp < 0x80) out.push_back(static_cast<char>(cp));
          else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
          } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
          } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
          }
          break;
        }
        default: error = "bad escape"; return false;
      }
    }
    if (p >= end) { error = "unterminated string"; return false; }
    ++p;  // closing quote
    return true;
  }
  bool hex4(std::uint32_t& v) {
    if (end - p < 4) { error = "bad \\u escape"; return false; }
    v = 0;
    for (int i = 0; i < 4; ++i) {
      char c = *p++;
      v <<= 4;
      if (c >= '0' && c <= '9') v |= static_cast<std::uint32_t>(c - '0');
      else if (c >= 'a' && c <= 'f') v |= static_cast<std::uint32_t>(c - 'a' + 10);
      else if (c >= 'A' && c <= 'F') v |= static_cast<std::uint32_t>(c - 'A' + 10);
      else { error = "bad \\u escape"; return false; }
    }
    return true;
  }
  bool parse_number(Json& out) {
    const char* start = p;
    if (p < end && *p == '-') ++p;
    if (p >= end || *p < '0' || *p > '9') {
      error = "expected value";
      return false;
    }
    if (*p == '0') ++p;
    else while (p < end && *p >= '0' && *p <= '9') ++p;
    if (p < end && *p == '.') {
      ++p;
      if (p >= end || *p < '0' || *p > '9') {
        error = "bad fraction";
        return false;
      }
      while (p < end && *p >= '0' && *p <= '9') ++p;
    }
    if (p < end && (*p == 'e' || *p == 'E')) {
      ++p;
      if (p < end && (*p == '+' || *p == '-')) ++p;
      if (p >= end || *p < '0' || *p > '9') {
        error = "bad exponent";
        return false;
      }
      while (p < end && *p >= '0' && *p <= '9') ++p;
    }
    out.type = Json::Type::Num;
    out.num = std::strtod(std::string(start, p).c_str(), nullptr);
    if (!std::isfinite(out.num)) { error = "non-finite number"; return false; }
    return true;
  }
};
inline bool parse_json(const std::uint8_t* data, std::size_t n, Json& out,
                       std::string& error) {
  if (n > 64u * 1024 * 1024) { error = "json over 64MiB cap"; return false; }
  JsonParser ps{reinterpret_cast<const char*>(data),
                reinterpret_cast<const char*>(data) + n, ""};
  if (!ps.parse_value(out, 0)) { error = ps.error; return false; }
  ps.ws();
  if (ps.p != ps.end) { error = "trailing bytes after json"; return false; }
  return true;
}
inline std::string jstr(const Json* j, const char* key,
                        const std::string& dflt = "") {
  if (!j) return dflt;
  const Json* v = j->find(key);
  return (v && v->is_str()) ? v->str : dflt;
}
inline double jnum(const Json* j, const char* key, double dflt = 0) {
  if (!j) return dflt;
  const Json* v = j->find(key);
  return (v && v->is_num()) ? v->num : dflt;
}
inline bool jbool(const Json* j, const char* key, bool dflt = false) {
  if (!j) return dflt;
  const Json* v = j->find(key);
  return (v && v->type == Json::Type::Bool) ? v->boolean : dflt;
}
inline const Json* jarr(const Json* j, const char* key) {
  if (!j) return nullptr;
  const Json* v = j->find(key);
  return (v && v->is_arr()) ? v : nullptr;
}
// URI safety: relative paths only. Rejects absolute, drive,
// backslash, ".." segments, and any scheme (data: handled
// by caller before this). Percent-escapes are NOT decoded;
// an encoded traversal (%2e%2e) is rejected as suspicious.
inline bool uri_is_safe_relative(const std::string& uri) {
  if (uri.empty() || uri[0] == '/' || uri[0] == '\\') return false;
  if (uri.size() >= 2 && uri[1] == ':') return false;  // drive/scheme
  if (uri.find("://") != std::string::npos) return false;
  if (uri.find('\\') != std::string::npos) return false;
  std::string low = uri;
  for (auto& c : low) c = static_cast<char>(std::tolower((unsigned char)c));
  if (low.find("%2e") != std::string::npos ||
      low.find("%5c") != std::string::npos ||
      low.find("%2f") != std::string::npos)
    return false;
  std::size_t i = 0;
  while (i <= uri.size()) {
    std::size_t slash = uri.find('/', i);
    std::string seg = uri.substr(
        i, slash == std::string::npos ? std::string::npos : slash - i);
    if (seg == "..") return false;
    if (slash == std::string::npos) break;
    i = slash + 1;
  }
  return true;
}
inline bool base64_decode(const std::string& s,
                          std::vector<std::uint8_t>& out) {
  auto val = [](char c) -> int {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
  };
  out.clear();
  std::uint32_t acc = 0;
  int bits = 0;
  for (char c : s) {
    if (c == '=' ) break;
    if (c == '\n' || c == '\r' || c == ' ' || c == '\t') continue;
    int v = val(c);
    if (v < 0) return false;
    acc = (acc << 6) | static_cast<std::uint32_t>(v);
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      out.push_back(static_cast<std::uint8_t>(acc >> bits));
    }
  }
  return true;
}
}  // namespace detail

// ---- glTF 2.0 / GLB subset --------------------------------------------------
struct GltfPrimitive {
  MeshData mesh;            // fed through validate_mesh
  MeshReport mesh_report;
  int material = -1;
  int mode = 4;             // 4 = TRIANGLES (only supported)
  // JOINTS_0 / WEIGHTS_0 when present (per-vertex, <=4
  // influences); empty when the primitive is unskinned.
  std::vector<std::array<int, 4>> joints0;
  std::vector<std::array<float, 4>> weights0;
};
struct GltfMesh {
  std::string name;
  std::vector<GltfPrimitive> primitives;
};
struct GltfNode {
  std::string name;
  std::vector<int> children;
  int mesh = -1;
  int skin = -1;
  std::array<double, 3> translation{0, 0, 0};
  std::array<double, 4> rotation{0, 0, 0, 1};  // xyzw
  std::array<double, 3> scale{1, 1, 1};
  bool has_matrix = false;
  std::array<double, 16> matrix{};
};
struct GltfMaterial {
  std::string name;
  std::array<double, 4> base_color{1, 1, 1, 1};
  double metallic = 1.0, roughness = 1.0;
  int base_color_texture = -1;
  std::array<double, 3> emissive{0, 0, 0};
  std::string alpha_mode = "OPAQUE";
  bool double_sided = false;
};
struct GltfImage {
  std::string name, uri, mime_type;
  int buffer_view = -1;
  bool external = false;
};
struct GltfTexture {
  int source = -1, sampler = -1;
};
struct GltfSkin {
  std::string name;
  std::vector<int> joints;  // node indices, palette order
  int skeleton = -1;        // common root node, optional
  // Column-major MAT4 per joint, verbatim from the
  // inverseBindMatrices accessor. Absent accessor means
  // identity per glTF spec: has_inverse_bind=false and
  // the vector stays empty (caller decides, not hidden).
  bool has_inverse_bind = false;
  std::vector<std::array<float, 16>> inverse_bind_matrices;
};
enum class GltfInterp : std::uint8_t { Step, Linear, CubicSpline };
struct GltfAnimSampler {
  std::vector<float> times;   // strictly increasing, seconds
  // Flat output values, components per key. CUBICSPLINE
  // stores [in_tangent, value, out_tangent] triples per
  // key, verbatim glTF order.
  std::vector<float> values;
  int components = 0;  // 3 translation/scale, 4 rotation
  GltfInterp interp = GltfInterp::Linear;
};
struct GltfAnimChannel {
  int sampler = -1;
  int node = -1;
  std::string path;  // translation | rotation | scale
};
struct GltfAnimation {
  std::string name;
  std::vector<GltfAnimSampler> samplers;
  std::vector<GltfAnimChannel> channels;
  float duration_s = 0;  // max sampler end time
};
struct GltfImport {
  FileImportReport file;
  std::string version, generator;
  std::vector<GltfMesh> meshes;
  std::vector<GltfNode> nodes;
  std::vector<GltfMaterial> materials;
  std::vector<GltfImage> images;
  std::vector<GltfTexture> textures;
  std::vector<GltfSkin> skins;
  std::vector<GltfAnimation> animations;
  std::vector<std::string> external_uris;  // registered, never read
  std::size_t total_triangles = 0, total_vertices = 0;
  bool ok() const { return file.ok(); }
};

namespace detail {
struct BufferInfo {
  std::uint64_t byte_length = 0;
  std::vector<std::uint8_t> data;  // embedded only
  bool has_data = false;
  bool external = false;
};
struct BufferViewInfo {
  int buffer = -1;
  std::uint64_t byte_offset = 0, byte_length = 0;
  std::uint64_t byte_stride = 0;  // 0 = tightly packed
};
struct AccessorInfo {
  int buffer_view = -1;
  std::uint64_t byte_offset = 0;
  int component_type = 0;
  std::uint64_t count = 0;
  std::string type;
  bool normalized = false;
  bool sparse = false;
};
inline int component_size(int ct) {
  switch (ct) {
    case 5120: case 5121: return 1;
    case 5122: case 5123: return 2;
    case 5125: case 5126: return 4;
    default: return 0;
  }
}
inline int type_components(const std::string& t) {
  if (t == "SCALAR") return 1;
  if (t == "VEC2") return 2;
  if (t == "VEC3") return 3;
  if (t == "VEC4") return 4;
  if (t == "MAT2") return 4;
  if (t == "MAT3") return 9;
  if (t == "MAT4") return 16;
  return 0;
}
// Read one component as double (normalized ints mapped to
// [0,1]/[-1,1] per glTF spec). Caller bounds-checked.
inline double read_component(const std::uint8_t* p, int ct, bool normalized) {
  switch (ct) {
    case 5120: {
      std::int8_t v = static_cast<std::int8_t>(p[0]);
      return normalized ? std::max(v / 127.0, -1.0) : v;
    }
    case 5121: return normalized ? p[0] / 255.0 : p[0];
    case 5122: {
      std::int16_t v = static_cast<std::int16_t>(rd_u16le(p));
      return normalized ? std::max(v / 32767.0, -1.0) : v;
    }
    case 5123: {
      std::uint16_t v = rd_u16le(p);
      return normalized ? v / 65535.0 : v;
    }
    case 5125: return static_cast<double>(rd_u32le(p));
    case 5126: {
      std::uint32_t u = rd_u32le(p);
      float f;
      std::memcpy(&f, &u, 4);
      return f;
    }
    default: return 0;
  }
}
// Validate accessor span; on success returns base pointer +
// stride. Named errors appended to report.
inline bool accessor_span(const AccessorInfo& a,
                          const std::vector<BufferViewInfo>& views,
                          const std::vector<BufferInfo>& buffers,
                          const char* what, Report& rep,
                          const std::uint8_t*& base, std::uint64_t& stride,
                          int& comps) {
  int cs = component_size(a.component_type);
  comps = type_components(a.type);
  if (cs == 0) {
    add_err(rep, "UnsupportedComponentType",
            std::string(what) + " componentType " +
                std::to_string(a.component_type));
    return false;
  }
  if (comps == 0) {
    add_err(rep, "UnsupportedAccessorType",
            std::string(what) + " type " + a.type);
    return false;
  }
  if (a.sparse) {
    add_err(rep, "SparseAccessorUnsupported", what);
    return false;
  }
  if (a.normalized && a.component_type == 5126) {
    add_err(rep, "NormalizedFloatInvalid", what);
    return false;
  }
  if (a.buffer_view < 0 ||
      a.buffer_view >= static_cast<int>(views.size())) {
    add_err(rep, "BufferViewOutOfRange",
            std::string(what) + " bufferView " +
                std::to_string(a.buffer_view));
    return false;
  }
  const BufferViewInfo& v = views[a.buffer_view];
  if (v.buffer < 0 || v.buffer >= static_cast<int>(buffers.size())) {
    add_err(rep, "BufferOutOfRange",
            std::string(what) + " buffer " + std::to_string(v.buffer));
    return false;
  }
  const BufferInfo& b = buffers[v.buffer];
  if (!b.has_data) {
    add_err(rep, "ExternalBufferNotLoaded",
            std::string(what) +
                " lives in an external buffer (registered, not read)");
    return false;
  }
  std::uint64_t elem = static_cast<std::uint64_t>(cs * comps);
  stride = v.byte_stride ? v.byte_stride : elem;
  if (stride < elem) {
    add_err(rep, "ByteStrideTooSmall", what);
    return false;
  }
  // Portable overflow-safe form of
  //   need = byte_offset + stride * (count - 1) + elem
  //   need > byte_length
  // (MSVC has no __uint128_t): spend byte_length as a budget,
  // checking the multiplication by division before forming it.
  bool need_exceeds = false;
  if (a.count != 0) {
    std::uint64_t budget = v.byte_length;
    if (a.byte_offset > budget) {
      need_exceeds = true;
    } else {
      budget -= a.byte_offset;
      if (stride != 0 && (a.count - 1) > budget / stride) {
        need_exceeds = true;
      } else {
        budget -= stride * (a.count - 1);
        need_exceeds = elem > budget;
      }
    }
  }
  if (need_exceeds || v.byte_offset > b.data.size() ||
      v.byte_length > b.data.size() - v.byte_offset) {
    add_err(rep, "AccessorOutOfRange",
            std::string(what) + " count " + std::to_string(a.count) +
                " exceeds bufferView/buffer bytes");
    return false;
  }
  base = b.data.data() + v.byte_offset + a.byte_offset;
  return true;
}
}  // namespace detail

inline GltfImport parse_gltf_document(const detail::Json& root,
                                      std::vector<std::uint8_t> glb_bin,
                                      bool has_glb_bin,
                                      const std::string& file_name) {
  using namespace detail;
  GltfImport out;
  out.file.file = file_name;
  out.file.kind = "gltf";
  Report& rep = out.file.report;
  if (!root.is_obj()) {
    add_err(rep, "RootNotObject", "glTF root must be an object");
    return out;
  }
  const Json* asset = root.find("asset");
  if (!asset || !asset->is_obj()) {
    add_err(rep, "MissingAsset", "no asset object");
  } else {
    out.version = jstr(asset, "version");
    out.generator = jstr(asset, "generator");
    if (out.version.rfind("2.", 0) != 0)
      add_err(rep, "UnsupportedVersion",
              "asset.version '" + out.version + "' (need 2.x)");
  }
  if (const Json* ext = jarr(&root, "extensionsRequired"))
    for (const auto& e : ext->arr)
      if (e.is_str())
        add_err(rep, "ExtensionsRequiredUnsupported", e.str);

  // Buffers.
  std::vector<BufferInfo> buffers;
  if (const Json* bs = jarr(&root, "buffers")) {
    for (std::size_t i = 0; i < bs->arr.size(); ++i) {
      const Json& bj = bs->arr[i];
      BufferInfo b;
      b.byte_length = static_cast<std::uint64_t>(jnum(&bj, "byteLength"));
      std::string uri = jstr(&bj, "uri");
      if (uri.empty()) {
        if (i == 0 && has_glb_bin) {
          b.data = glb_bin;
          b.has_data = true;
          if (b.data.size() < b.byte_length)
            add_err(rep, "BufferLengthMismatch",
                    "GLB BIN chunk shorter than buffers[0].byteLength");
        } else {
          add_err(rep, "BufferMissingUri",
                  "buffers[" + std::to_string(i) +
                      "] has no uri and no GLB BIN chunk");
        }
      } else if (uri.rfind("data:", 0) == 0) {
        std::size_t comma = uri.find(',');
        bool b64 = uri.find(";base64") != std::string::npos;
        if (comma == std::string::npos || !b64 ||
            !base64_decode(uri.substr(comma + 1), b.data)) {
          add_err(rep, "DataUriMalformed",
                  "buffers[" + std::to_string(i) + "] data URI");
        } else {
          b.has_data = true;
          if (b.data.size() < b.byte_length)
            add_err(rep, "BufferLengthMismatch",
                    "data URI decoded shorter than byteLength");
        }
      } else if (!uri_is_safe_relative(uri)) {
        add_err(rep, "ExternalUriTraversal",
                "buffers[" + std::to_string(i) + "] uri '" + uri + "'");
        b.external = true;
      } else {
        b.external = true;
        out.external_uris.push_back(uri);
      }
      buffers.push_back(std::move(b));
    }
  }
  std::vector<BufferViewInfo> views;
  if (const Json* vs = jarr(&root, "bufferViews"))
    for (const auto& vj : vs->arr) {
      BufferViewInfo v;
      v.buffer = static_cast<int>(jnum(&vj, "buffer", -1));
      v.byte_offset = static_cast<std::uint64_t>(jnum(&vj, "byteOffset"));
      v.byte_length = static_cast<std::uint64_t>(jnum(&vj, "byteLength"));
      v.byte_stride = static_cast<std::uint64_t>(jnum(&vj, "byteStride"));
      views.push_back(v);
    }
  std::vector<AccessorInfo> accessors;
  if (const Json* as = jarr(&root, "accessors"))
    for (const auto& aj : as->arr) {
      AccessorInfo a;
      a.buffer_view = static_cast<int>(jnum(&aj, "bufferView", -1));
      a.byte_offset = static_cast<std::uint64_t>(jnum(&aj, "byteOffset"));
      a.component_type = static_cast<int>(jnum(&aj, "componentType"));
      a.count = static_cast<std::uint64_t>(jnum(&aj, "count"));
      a.type = jstr(&aj, "type");
      a.normalized = jbool(&aj, "normalized");
      a.sparse = aj.find("sparse") != nullptr;
      accessors.push_back(std::move(a));
    }
  auto get_accessor = [&](int idx, const char* what) -> const AccessorInfo* {
    if (idx < 0 || idx >= static_cast<int>(accessors.size())) {
      add_err(rep, "AccessorOutOfRange",
              std::string(what) + " accessor " + std::to_string(idx));
      return nullptr;
    }
    return &accessors[idx];
  };

  // Materials / images / textures (references validated).
  if (const Json* ms = jarr(&root, "materials"))
    for (const auto& mj : ms->arr) {
      GltfMaterial m;
      m.name = jstr(&mj, "name");
      m.alpha_mode = jstr(&mj, "alphaMode", "OPAQUE");
      m.double_sided = jbool(&mj, "doubleSided");
      if (const Json* pbr = mj.find("pbrMetallicRoughness")) {
        if (const Json* bc = jarr(pbr, "baseColorFactor"))
          for (std::size_t k = 0; k < std::min<std::size_t>(4, bc->arr.size()); ++k)
            if (bc->arr[k].is_num()) m.base_color[k] = bc->arr[k].num;
        m.metallic = jnum(pbr, "metallicFactor", 1.0);
        m.roughness = jnum(pbr, "roughnessFactor", 1.0);
        if (const Json* bt = pbr->find("baseColorTexture"))
          m.base_color_texture = static_cast<int>(jnum(bt, "index", -1));
      }
      if (const Json* em = jarr(&mj, "emissiveFactor"))
        for (std::size_t k = 0; k < std::min<std::size_t>(3, em->arr.size()); ++k)
          if (em->arr[k].is_num()) m.emissive[k] = em->arr[k].num;
      out.materials.push_back(std::move(m));
    }
  if (const Json* is = jarr(&root, "images"))
    for (std::size_t i = 0; i < is->arr.size(); ++i) {
      const Json& ij = is->arr[i];
      GltfImage im;
      im.name = jstr(&ij, "name");
      im.uri = jstr(&ij, "uri");
      im.mime_type = jstr(&ij, "mimeType");
      im.buffer_view = static_cast<int>(jnum(&ij, "bufferView", -1));
      if (!im.uri.empty() && im.uri.rfind("data:", 0) != 0) {
        im.external = true;
        if (!uri_is_safe_relative(im.uri))
          add_err(rep, "ExternalUriTraversal",
                  "images[" + std::to_string(i) + "] uri '" + im.uri + "'");
        else
          out.external_uris.push_back(im.uri);
      }
      if (im.buffer_view >= static_cast<int>(views.size()))
        add_err(rep, "ImageBufferViewOutOfRange",
                "images[" + std::to_string(i) + "]");
      out.images.push_back(std::move(im));
    }
  if (const Json* ts = jarr(&root, "textures"))
    for (std::size_t i = 0; i < ts->arr.size(); ++i) {
      GltfTexture t;
      t.source = static_cast<int>(jnum(&ts->arr[i], "source", -1));
      t.sampler = static_cast<int>(jnum(&ts->arr[i], "sampler", -1));
      if (t.source >= static_cast<int>(out.images.size()))
        add_err(rep, "TextureSourceOutOfRange",
                "textures[" + std::to_string(i) + "]");
      out.textures.push_back(t);
    }
  for (std::size_t i = 0; i < out.materials.size(); ++i)
    if (out.materials[i].base_color_texture >=
        static_cast<int>(out.textures.size()))
      add_err(rep, "MaterialTextureOutOfRange",
              "materials[" + std::to_string(i) + "]");

  // Meshes.
  if (const Json* ms = jarr(&root, "meshes"))
    for (std::size_t mi = 0; mi < ms->arr.size(); ++mi) {
      GltfMesh mesh;
      mesh.name = jstr(&ms->arr[mi], "name");
      const Json* prims = jarr(&ms->arr[mi], "primitives");
      if (!prims || prims->arr.empty())
        add_err(rep, "MeshWithoutPrimitives",
                "meshes[" + std::to_string(mi) + "]");
      if (prims)
        for (std::size_t pi = 0; pi < prims->arr.size(); ++pi) {
          const Json& pj = prims->arr[pi];
          GltfPrimitive prim;
          prim.mode = static_cast<int>(jnum(&pj, "mode", 4));
          prim.material = static_cast<int>(jnum(&pj, "material", -1));
          std::string tag = "meshes[" + std::to_string(mi) +
                            "].primitives[" + std::to_string(pi) + "]";
          if (prim.material >= static_cast<int>(out.materials.size()))
            add_err(rep, "MaterialIndexOutOfRange", tag);
          if (prim.mode != 4) {
            add_err(rep, "PrimitiveModeUnsupported",
                    tag + " mode " + std::to_string(prim.mode) +
                        " (only TRIANGLES=4)");
            mesh.primitives.push_back(std::move(prim));
            continue;
          }
          if (pj.find("targets"))
            add_err(rep, "MorphTargetsUnsupported", tag);
          const Json* attrs = pj.find("attributes");
          auto read_attr = [&](const char* name, int want_comps,
                               bool required,
                               std::vector<std::array<float, 3>>& dst3,
                               std::vector<std::array<float, 2>>& dst2) {
            const Json* av = attrs ? attrs->find(name) : nullptr;
            if (!av || !av->is_num()) {
              if (required)
                add_err(rep, "MissingPosition", tag + " lacks " + name);
              return;
            }
            const AccessorInfo* a =
                get_accessor(static_cast<int>(av->num), name);
            if (!a) return;
            if (type_components(a->type) != want_comps) {
              add_err(rep, "AttributeTypeMismatch",
                      tag + " " + name + " type " + a->type);
              return;
            }
            const std::uint8_t* base = nullptr;
            std::uint64_t stride = 0;
            int comps = 0;
            if (!accessor_span(*a, views, buffers, name, rep, base, stride,
                               comps))
              return;
            int cs = component_size(a->component_type);
            for (std::uint64_t vi = 0; vi < a->count; ++vi) {
              const std::uint8_t* p = base + vi * stride;
              if (want_comps == 3)
                dst3.push_back(
                    {static_cast<float>(read_component(p, a->component_type, a->normalized)),
                     static_cast<float>(read_component(p + cs, a->component_type, a->normalized)),
                     static_cast<float>(read_component(p + 2 * cs, a->component_type, a->normalized))});
              else
                dst2.push_back(
                    {static_cast<float>(read_component(p, a->component_type, a->normalized)),
                     static_cast<float>(read_component(p + cs, a->component_type, a->normalized))});
            }
          };
          std::vector<std::array<float, 2>> unused2;
          std::vector<std::array<float, 3>> unused3;
          read_attr("POSITION", 3, true, prim.mesh.positions, unused2);
          read_attr("NORMAL", 3, false, prim.mesh.normals, unused2);
          read_attr("TEXCOORD_0", 2, false, unused3, prim.mesh.uvs);
          // Skinning attributes: JOINTS_0 (VEC4 ubyte/ushort)
          // and WEIGHTS_0 (VEC4 float/normalized). Both or
          // neither; counts must match POSITION.
          {
            const Json* jv = attrs ? attrs->find("JOINTS_0") : nullptr;
            const Json* wv = attrs ? attrs->find("WEIGHTS_0") : nullptr;
            if ((jv == nullptr) != (wv == nullptr)) {
              add_err(rep, "SkinAttributesIncomplete",
                      tag + " JOINTS_0/WEIGHTS_0 must come in pairs");
            } else if (jv && wv) {
              auto read_skin_attr = [&](const Json* av, const char* nm,
                                        bool joints) {
                const AccessorInfo* a =
                    get_accessor(static_cast<int>(av->num), nm);
                if (!a) return;
                if (a->type != "VEC4" ||
                    (joints && a->component_type != 5121 &&
                     a->component_type != 5123) ||
                    (!joints && a->component_type != 5126 &&
                     !a->normalized)) {
                  add_err(rep, "SkinAttributeType",
                          tag + " " + nm + " type/componentType");
                  return;
                }
                const std::uint8_t* base = nullptr;
                std::uint64_t stride = 0;
                int comps = 0;
                if (!accessor_span(*a, views, buffers, nm, rep, base,
                                   stride, comps))
                  return;
                int cs = component_size(a->component_type);
                for (std::uint64_t vi = 0; vi < a->count; ++vi) {
                  const std::uint8_t* pp = base + vi * stride;
                  if (joints) {
                    std::array<int, 4> j{};
                    for (int k = 0; k < 4; ++k)
                      j[k] = static_cast<int>(read_component(
                          pp + k * cs, a->component_type, false));
                    prim.joints0.push_back(j);
                  } else {
                    std::array<float, 4> w{};
                    for (int k = 0; k < 4; ++k)
                      w[k] = static_cast<float>(read_component(
                          pp + k * cs, a->component_type, a->normalized));
                    prim.weights0.push_back(w);
                  }
                }
              };
              if (jv->is_num() && wv->is_num()) {
                read_skin_attr(jv, "JOINTS_0", true);
                read_skin_attr(wv, "WEIGHTS_0", false);
                if (!prim.mesh.positions.empty() &&
                    (prim.joints0.size() != prim.mesh.positions.size() ||
                     prim.weights0.size() != prim.mesh.positions.size()))
                  add_err(rep, "SkinAttributeCountMismatch",
                          tag + " JOINTS_0/WEIGHTS_0 vs POSITION count");
              } else {
                add_err(rep, "SkinAttributeType",
                        tag + " JOINTS_0/WEIGHTS_0 not accessor indices");
              }
            }
          }
          const Json* idx_j = pj.find("indices");
          if (!idx_j || !idx_j->is_num()) {
            // Non-indexed: synthesize sequential indices so the
            // validator sees the same triangle list.
            if (!prim.mesh.positions.empty()) {
              add_warn(rep, "NonIndexedPrimitive", tag);
              for (std::uint32_t k = 0; k < prim.mesh.positions.size(); ++k)
                prim.mesh.indices.push_back(k);
            }
          } else if (const AccessorInfo* a =
                         get_accessor(static_cast<int>(idx_j->num), "indices")) {
            if (a->type != "SCALAR" || a->normalized ||
                (a->component_type != 5121 && a->component_type != 5123 &&
                 a->component_type != 5125)) {
              add_err(rep, "IndexComponentType",
                      tag + " indices must be unsigned SCALAR");
            } else {
              const std::uint8_t* base = nullptr;
              std::uint64_t stride = 0;
              int comps = 0;
              if (accessor_span(*a, views, buffers, "indices", rep, base,
                                stride, comps))
                for (std::uint64_t k = 0; k < a->count; ++k)
                  prim.mesh.indices.push_back(static_cast<std::uint32_t>(
                      read_component(base + k * stride, a->component_type,
                                     false)));
            }
          }
          if (!prim.mesh.positions.empty()) {
            prim.mesh_report = validate_mesh(prim.mesh);
            merge_report(rep, prim.mesh_report.report, tag);
            out.total_triangles += prim.mesh_report.triangles;
            out.total_vertices += prim.mesh.positions.size();
          }
          mesh.primitives.push_back(std::move(prim));
        }
      out.meshes.push_back(std::move(mesh));
    }

  // Nodes + hierarchy validation (range + cycle).
  if (const Json* ns = jarr(&root, "nodes"))
    for (std::size_t i = 0; i < ns->arr.size(); ++i) {
      const Json& nj = ns->arr[i];
      GltfNode n;
      n.name = jstr(&nj, "name");
      n.mesh = static_cast<int>(jnum(&nj, "mesh", -1));
      n.skin = static_cast<int>(jnum(&nj, "skin", -1));
      if (n.mesh >= static_cast<int>(out.meshes.size()))
        add_err(rep, "MeshIndexOutOfRange",
                "nodes[" + std::to_string(i) + "]");
      if (const Json* ch = jarr(&nj, "children"))
        for (const auto& c : ch->arr)
          if (c.is_num()) n.children.push_back(static_cast<int>(c.num));
      auto read_vec = [&](const char* key, double* dst, std::size_t count) {
        if (const Json* v = jarr(&nj, key))
          for (std::size_t k = 0; k < std::min(count, v->arr.size()); ++k)
            if (v->arr[k].is_num()) dst[k] = v->arr[k].num;
      };
      read_vec("translation", n.translation.data(), 3);
      read_vec("rotation", n.rotation.data(), 4);
      read_vec("scale", n.scale.data(), 3);
      if (const Json* mx = jarr(&nj, "matrix")) {
        n.has_matrix = true;
        for (std::size_t k = 0; k < std::min<std::size_t>(16, mx->arr.size()); ++k)
          if (mx->arr[k].is_num()) n.matrix[k] = mx->arr[k].num;
        if (nj.find("translation") || nj.find("rotation") ||
            nj.find("scale"))
          add_warn(rep, "NodeMatrixWithTrs",
                   "nodes[" + std::to_string(i) +
                       "] matrix overrides TRS per spec");
      }
      out.nodes.push_back(std::move(n));
    }
  {
    std::vector<int> state(out.nodes.size(), 0);  // 0 new 1 open 2 done
    std::function<bool(int)> dfs = [&](int i) -> bool {
      if (state[i] == 1) return false;
      if (state[i] == 2) return true;
      state[i] = 1;
      for (int c : out.nodes[i].children) {
        if (c < 0 || c >= static_cast<int>(out.nodes.size())) {
          add_err(rep, "NodeChildOutOfRange",
                  "nodes[" + std::to_string(i) + "] child " +
                      std::to_string(c));
          continue;
        }
        if (!dfs(c)) {
          add_err(rep, "NodeCycle",
                  "cycle through nodes[" + std::to_string(c) + "]");
          return false;
        }
      }
      state[i] = 2;
      return true;
    };
    for (std::size_t i = 0; i < out.nodes.size(); ++i) dfs((int)i);
  }

  // Generic float accessor read for skins/animations.
  auto read_floats = [&](int idx, const char* what, int want_comps,
                         bool require_float,
                         std::vector<float>& dst,
                         std::uint64_t& count) -> bool {
    const AccessorInfo* a = get_accessor(idx, what);
    if (!a) return false;
    if (type_components(a->type) != want_comps) {
      add_err(rep, "AccessorTypeMismatch",
              std::string(what) + " type " + a->type);
      return false;
    }
    if (require_float && a->component_type != 5126) {
      add_err(rep, "AccessorComponentType",
              std::string(what) + " must be float (5126)");
      return false;
    }
    const std::uint8_t* base = nullptr;
    std::uint64_t stride = 0;
    int comps = 0;
    if (!accessor_span(*a, views, buffers, what, rep, base, stride, comps))
      return false;
    int cs = component_size(a->component_type);
    count = a->count;
    dst.reserve(static_cast<std::size_t>(a->count) * want_comps);
    for (std::uint64_t i = 0; i < a->count; ++i)
      for (int k = 0; k < want_comps; ++k)
        dst.push_back(static_cast<float>(read_component(
            base + i * stride + k * cs, a->component_type, a->normalized)));
    return true;
  };

  // Skins: joints (node indices) + inverseBindMatrices.
  if (const Json* ss = jarr(&root, "skins"))
    for (std::size_t si = 0; si < ss->arr.size(); ++si) {
      const Json& sj = ss->arr[si];
      GltfSkin skin;
      skin.name = jstr(&sj, "name");
      skin.skeleton = static_cast<int>(jnum(&sj, "skeleton", -1));
      std::string tag = "skins[" + std::to_string(si) + "]";
      if (skin.skeleton >= static_cast<int>(out.nodes.size()))
        add_err(rep, "SkinSkeletonOutOfRange", tag);
      const Json* joints = jarr(&sj, "joints");
      if (!joints || joints->arr.empty()) {
        add_err(rep, "SkinWithoutJoints", tag);
      } else {
        for (const auto& jv : joints->arr) {
          if (!jv.is_num()) {
            add_err(rep, "SkinJointNotIndex", tag);
            continue;
          }
          int j = static_cast<int>(jv.num);
          if (j < 0 || j >= static_cast<int>(out.nodes.size())) {
            add_err(rep, "SkinJointOutOfRange",
                    tag + " joint node " + std::to_string(j));
            continue;
          }
          if (std::find(skin.joints.begin(), skin.joints.end(), j) !=
              skin.joints.end()) {
            add_err(rep, "DuplicateSkinJoint",
                    tag + " joint node " + std::to_string(j));
            continue;
          }
          skin.joints.push_back(j);
        }
      }
      if (const Json* ibm = sj.find("inverseBindMatrices")) {
        if (!ibm->is_num()) {
          add_err(rep, "InverseBindNotIndex", tag);
        } else {
          std::vector<float> flat;
          std::uint64_t count = 0;
          if (read_floats(static_cast<int>(ibm->num),
                          "inverseBindMatrices", 16, true, flat, count)) {
            if (count != skin.joints.size()) {
              add_err(rep, "InverseBindCountMismatch",
                      tag + " matrices " + std::to_string(count) +
                          " vs joints " +
                          std::to_string(skin.joints.size()));
            } else {
              skin.has_inverse_bind = true;
              for (std::size_t k = 0; k < count; ++k) {
                std::array<float, 16> m{};
                for (int e = 0; e < 16; ++e) m[e] = flat[k * 16 + e];
                skin.inverse_bind_matrices.push_back(m);
              }
            }
          }
        }
      }
      out.skins.push_back(std::move(skin));
    }
  for (std::size_t i = 0; i < out.nodes.size(); ++i)
    if (out.nodes[i].skin >= static_cast<int>(out.skins.size()))
      add_err(rep, "NodeSkinOutOfRange", "nodes[" + std::to_string(i) + "]");

  // Animations: samplers (times/values/interpolation) +
  // channels (sampler/node/path). Morph weights path and
  // unknown interpolation/path are named-rejected.
  if (const Json* as = jarr(&root, "animations"))
    for (std::size_t ai = 0; ai < as->arr.size(); ++ai) {
      const Json& aj = as->arr[ai];
      GltfAnimation anim;
      anim.name = jstr(&aj, "name");
      std::string tag = "animations[" + std::to_string(ai) + "]";
      struct RawSampler {
        int input = -1, output = -1;
        GltfInterp interp = GltfInterp::Linear;
        bool interp_ok = true;
      };
      std::vector<RawSampler> raw;
      if (const Json* sps = jarr(&aj, "samplers"))
        for (std::size_t pi = 0; pi < sps->arr.size(); ++pi) {
          const Json& pj = sps->arr[pi];
          RawSampler rs;
          rs.input = static_cast<int>(jnum(&pj, "input", -1));
          rs.output = static_cast<int>(jnum(&pj, "output", -1));
          std::string interp = jstr(&pj, "interpolation", "LINEAR");
          if (interp == "LINEAR")
            rs.interp = GltfInterp::Linear;
          else if (interp == "STEP")
            rs.interp = GltfInterp::Step;
          else if (interp == "CUBICSPLINE")
            rs.interp = GltfInterp::CubicSpline;
          else {
            rs.interp_ok = false;
            add_err(rep, "AnimationInterpolationUnsupported",
                    tag + ".samplers[" + std::to_string(pi) + "] '" +
                        interp + "'");
          }
          raw.push_back(rs);
        }
      anim.samplers.resize(raw.size());
      std::vector<bool> sampler_done(raw.size(), false);
      if (const Json* chs = jarr(&aj, "channels"))
        for (std::size_t ci = 0; ci < chs->arr.size(); ++ci) {
          const Json& cj = chs->arr[ci];
          GltfAnimChannel ch;
          ch.sampler = static_cast<int>(jnum(&cj, "sampler", -1));
          std::string ctag =
              tag + ".channels[" + std::to_string(ci) + "]";
          const Json* target = cj.find("target");
          if (!target || !target->is_obj()) {
            add_err(rep, "AnimationChannelNoTarget", ctag);
            continue;
          }
          ch.node = static_cast<int>(jnum(target, "node", -1));
          ch.path = jstr(target, "path");
          int want_comps = 0;
          if (ch.path == "translation" || ch.path == "scale")
            want_comps = 3;
          else if (ch.path == "rotation")
            want_comps = 4;
          else if (ch.path == "weights") {
            add_err(rep, "AnimationWeightsPathUnsupported",
                    ctag + " morph weights not in subset");
            continue;
          } else {
            add_err(rep, "AnimationPathUnsupported",
                    ctag + " path '" + ch.path + "'");
            continue;
          }
          if (ch.sampler < 0 ||
              ch.sampler >= static_cast<int>(raw.size())) {
            add_err(rep, "AnimationSamplerOutOfRange", ctag);
            continue;
          }
          if (ch.node < 0 || ch.node >= static_cast<int>(out.nodes.size())) {
            add_err(rep, "AnimationNodeOutOfRange", ctag);
            continue;
          }
          anim.channels.push_back(ch);
          // Materialize the sampler once, sized by the
          // first channel that references it; a second
          // channel with different component count is a
          // named mismatch.
          GltfAnimSampler& sp = anim.samplers[ch.sampler];
          if (sampler_done[ch.sampler]) {
            if (sp.components != want_comps)
              add_err(rep, "AnimationSamplerComponentMismatch", ctag);
            continue;
          }
          sampler_done[ch.sampler] = true;
          sp.interp = raw[ch.sampler].interp;
          sp.components = want_comps;
          if (!raw[ch.sampler].interp_ok) continue;
          std::uint64_t tcount = 0, vcount = 0;
          bool tok = read_floats(raw[ch.sampler].input,
                                 "animation input times", 1, true,
                                 sp.times, tcount);
          bool vok = read_floats(raw[ch.sampler].output,
                                 "animation output values", want_comps,
                                 false, sp.values, vcount);
          if (!tok || !vok) continue;
          if (tcount == 0) {
            add_err(rep, "AnimationSamplerEmpty", ctag);
            continue;
          }
          for (std::size_t k = 0; k < sp.times.size(); ++k) {
            if (!std::isfinite(sp.times[k]) || sp.times[k] < 0 ||
                (k && !(sp.times[k] > sp.times[k - 1]))) {
              add_err(rep, "AnimationTimesInvalid",
                      ctag + " times must be finite, >= 0, strictly "
                             "increasing");
              break;
            }
          }
          std::uint64_t expect =
              tcount * (sp.interp == GltfInterp::CubicSpline ? 3 : 1);
          if (vcount != expect)
            add_err(rep, "AnimationOutputCountMismatch",
                    ctag + " outputs " + std::to_string(vcount) +
                        " vs expected " + std::to_string(expect));
          for (float v : sp.values)
            if (!std::isfinite(v)) {
              add_err(rep, "AnimationValuesNonFinite", ctag);
              break;
            }
          if (!sp.times.empty())
            anim.duration_s = std::max(anim.duration_s, sp.times.back());
        }
      if (anim.channels.empty())
        add_warn(rep, "AnimationWithoutChannels", tag);
      out.animations.push_back(std::move(anim));
    }
  return out;
}

inline GltfImport parse_gltf_json(const std::uint8_t* data, std::size_t n,
                                  const std::string& file_name = "") {
  detail::Json root;
  std::string error;
  if (!detail::parse_json(data, n, root, error)) {
    GltfImport out;
    out.file.file = file_name;
    out.file.kind = "gltf";
    detail::add_err(out.file.report, "JsonSyntax", error);
    return out;
  }
  return parse_gltf_document(root, {}, false, file_name);
}

inline GltfImport parse_glb(const std::uint8_t* data, std::size_t n,
                            const std::string& file_name = "") {
  using namespace detail;
  GltfImport out;
  out.file.file = file_name;
  out.file.kind = "gltf";
  Report& rep = out.file.report;
  if (n < 12) {
    add_err(rep, "Truncated", "GLB header needs 12 bytes");
    return out;
  }
  if (rd_u32le(data) != 0x46546C67u) {  // "glTF"
    add_err(rep, "BadMagic", "not a GLB (magic mismatch)");
    return out;
  }
  std::uint32_t version = rd_u32le(data + 4);
  std::uint32_t length = rd_u32le(data + 8);
  if (version != 2)
    add_err(rep, "UnsupportedVersion",
            "GLB version " + std::to_string(version));
  if (length > n) {
    add_err(rep, "Truncated",
            "GLB length " + std::to_string(length) + " > bytes " +
                std::to_string(n));
    return out;
  }
  if (length < n)
    add_warn(rep, "TrailingBytes",
             std::to_string(n - length) + " bytes after GLB length");
  const std::uint8_t* json_data = nullptr;
  std::size_t json_len = 0;
  std::vector<std::uint8_t> bin;
  bool has_bin = false;
  std::size_t off = 12;
  bool first = true;
  while (off + 8 <= length) {
    std::uint32_t chunk_len = rd_u32le(data + off);
    std::uint32_t chunk_type = rd_u32le(data + off + 4);
    if (chunk_len % 4 != 0)
      add_err(rep, "ChunkLengthInvalid",
              "chunk length not multiple of 4");
    if (off + 8 + chunk_len > length) {
      add_err(rep, "Truncated", "chunk overruns GLB length");
      return out;
    }
    const std::uint8_t* payload = data + off + 8;
    if (chunk_type == 0x4E4F534Au) {  // JSON
      if (!first)
        add_warn(rep, "JsonChunkNotFirst", "JSON chunk should be first");
      json_data = payload;
      json_len = chunk_len;
    } else if (chunk_type == 0x004E4942u) {  // BIN\0
      bin.assign(payload, payload + chunk_len);
      has_bin = true;
    } else {
      add_warn(rep, "UnknownChunk",
               "chunk type 0x" + hex64(chunk_type).substr(8));
    }
    first = false;
    off += 8 + chunk_len;
  }
  if (!json_data) {
    add_err(rep, "MissingJsonChunk", "GLB has no JSON chunk");
    return out;
  }
  Json root;
  std::string error;
  if (!parse_json(json_data, json_len, root, error)) {
    add_err(rep, "JsonSyntax", error);
    return out;
  }
  GltfImport doc = parse_gltf_document(root, std::move(bin), has_bin,
                                       file_name);
  // Preserve container-level issues ahead of document issues.
  Report merged = rep;
  merge_report(merged, doc.file.report, "");
  doc.file.report = std::move(merged);
  return doc;
}

// Sniff GLB magic, else treat as glTF JSON text.
inline GltfImport parse_gltf(const std::uint8_t* data, std::size_t n,
                             const std::string& file_name = "") {
  if (n >= 4 && rd_u32le(data) == 0x46546C67u)
    return parse_glb(data, n, file_name);
  return parse_gltf_json(data, n, file_name);
}

// ---- PNG header / chunks (no pixel decode) ----------------------------------
struct PngImport {
  FileImportReport file;
  std::uint32_t width = 0, height = 0;
  int bit_depth = 0, color_type = -1, interlace = 0;
  bool has_plte = false, has_trns = false, has_iend = false;
  std::uint64_t idat_bytes = 0;
  std::vector<std::string> chunk_types;
  Report texture_report;  // validate_texture on derived desc
  bool ok() const { return file.ok(); }
};
inline int png_channels(int color_type) {
  switch (color_type) {
    case 0: return 1;  // gray
    case 2: return 3;  // RGB
    case 3: return 1;  // palette index
    case 4: return 2;  // gray+alpha
    case 6: return 4;  // RGBA
    default: return 0;
  }
}
inline bool png_bit_depth_valid(int color_type, int depth) {
  switch (color_type) {
    case 0: return depth == 1 || depth == 2 || depth == 4 || depth == 8 ||
                   depth == 16;
    case 2: case 4: case 6: return depth == 8 || depth == 16;
    case 3: return depth == 1 || depth == 2 || depth == 4 || depth == 8;
    default: return false;
  }
}
inline PngImport parse_png(const std::uint8_t* data, std::size_t n,
                           bool require_pot = false,
                           const std::string& file_name = "") {
  using namespace detail;
  PngImport out;
  out.file.file = file_name;
  out.file.kind = "png";
  Report& rep = out.file.report;
  static const std::uint8_t kSig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  if (n < 8 || std::memcmp(data, kSig, 8) != 0) {
    add_err(rep, "BadSignature", "not a PNG (signature mismatch)");
    return out;
  }
  std::size_t off = 8;
  bool seen_ihdr = false;
  while (off < n) {
    if (off + 8 > n) {
      add_err(rep, "TruncatedChunk", "chunk header overruns file");
      break;
    }
    std::uint32_t len = rd_u32be(data + off);
    std::string type(reinterpret_cast<const char*>(data + off + 4), 4);
    if (off + 12ull + len > n) {
      add_err(rep, "TruncatedChunk",
              type + " length " + std::to_string(len) + " overruns file");
      break;
    }
    const std::uint8_t* payload = data + off + 8;
    std::uint32_t stored_crc = rd_u32be(payload + len);
    std::uint32_t actual_crc = crc32_ieee(data + off + 4, 4 + len);
    if (stored_crc != actual_crc)
      add_err(rep, "CrcMismatch", type + " chunk CRC mismatch");
    out.chunk_types.push_back(type);
    if (!seen_ihdr && type != "IHDR")
      add_err(rep, "IhdrNotFirst", "first chunk is " + type);
    if (type == "IHDR") {
      if (seen_ihdr) add_err(rep, "DuplicateIhdr", "second IHDR chunk");
      seen_ihdr = true;
      if (len != 13) {
        add_err(rep, "IhdrLengthInvalid", std::to_string(len));
      } else {
        out.width = rd_u32be(payload);
        out.height = rd_u32be(payload + 4);
        out.bit_depth = payload[8];
        out.color_type = payload[9];
        int compression = payload[10], filter = payload[11];
        out.interlace = payload[12];
        if (out.width == 0 || out.height == 0 ||
            out.width > 0x7FFFFFFFu || out.height > 0x7FFFFFFFu)
          add_err(rep, "InvalidDimensions",
                  std::to_string(out.width) + "x" +
                      std::to_string(out.height));
        if (png_channels(out.color_type) == 0)
          add_err(rep, "InvalidColorType",
                  std::to_string(out.color_type));
        else if (!png_bit_depth_valid(out.color_type, out.bit_depth))
          add_err(rep, "InvalidBitDepthColorCombo",
                  "color type " + std::to_string(out.color_type) +
                      " bit depth " + std::to_string(out.bit_depth));
        if (compression != 0)
          add_err(rep, "InvalidCompressionMethod",
                  std::to_string(compression));
        if (filter != 0)
          add_err(rep, "InvalidFilterMethod", std::to_string(filter));
        if (out.interlace > 1)
          add_err(rep, "InvalidInterlaceMethod",
                  std::to_string(out.interlace));
      }
    } else if (type == "PLTE") {
      out.has_plte = true;
      if (len % 3 != 0 || len == 0 || len > 768)
        add_err(rep, "PlteLengthInvalid", std::to_string(len));
    } else if (type == "tRNS") {
      out.has_trns = true;
    } else if (type == "IDAT") {
      out.idat_bytes += len;
    } else if (type == "IEND") {
      out.has_iend = true;
      if (len != 0) add_warn(rep, "IendLengthNonZero", std::to_string(len));
      off += 12 + len;
      break;
    }
    off += 12 + len;
  }
  if (!seen_ihdr) add_err(rep, "MissingIhdr", "no IHDR chunk");
  if (seen_ihdr && out.color_type == 3 && !out.has_plte)
    add_err(rep, "MissingPlte", "palette image without PLTE");
  if (seen_ihdr && out.idat_bytes == 0)
    add_warn(rep, "MissingIdat", "no IDAT payload (header only?)");
  if (!out.has_iend)
    add_err(rep, "MissingIend", "file ends before IEND (truncated?)");
  // Feed texture validator. Palette/gray map to their
  // channel counts; 16-bit noted, pixels NOT decoded here.
  if (seen_ihdr && out.width && out.height) {
    TextureDesc desc;
    desc.width = out.width;
    desc.height = out.height;
    desc.require_pot = require_pot;
    switch (out.color_type) {
      case 0: desc.format = TextureFormat::R8; break;
      case 2: desc.format = TextureFormat::RGB8; break;
      case 3: desc.format = TextureFormat::R8; break;
      case 4: desc.format = TextureFormat::RG8; break;
      case 6: desc.format = TextureFormat::RGBA8; break;
      default: desc.format = TextureFormat::Unknown; break;
    }
    desc.declared_channels = png_channels(out.color_type);
    out.texture_report = validate_texture(desc);
    merge_report(rep, out.texture_report, "texture");
    if (out.bit_depth == 16)
      add_warn(rep, "BitDepth16",
               "16-bit source; import desc is 8-bit class, decode "
               "conversion not done in this layer");
  }
  return out;
}

// ---- WAV (RIFF/fmt/data) ------------------------------------------------------
struct WavImport {
  FileImportReport file;
  int format_tag = 0;  // 1 PCM, 3 IEEE float (extensible resolved)
  int channels = 0;
  std::uint32_t sample_rate = 0;
  int bits_per_sample = 0;
  std::size_t frames = 0;
  AudioDesc audio;          // decoded interleaved float
  AudioReport audio_report; // validate_audio result
  bool ok() const { return file.ok(); }
};
inline WavImport parse_wav(const std::uint8_t* data, std::size_t n,
                           const std::string& file_name = "") {
  using namespace detail;
  WavImport out;
  out.file.file = file_name;
  out.file.kind = "wav";
  Report& rep = out.file.report;
  if (n < 12 || std::memcmp(data, "RIFF", 4) != 0) {
    add_err(rep, "BadRiff", "not a RIFF file");
    return out;
  }
  if (std::memcmp(data + 8, "WAVE", 4) != 0) {
    add_err(rep, "BadWave", "RIFF form type is not WAVE");
    return out;
  }
  std::uint32_t riff_size = rd_u32le(data + 4);
  if (static_cast<std::uint64_t>(riff_size) + 8 > n)
    add_warn(rep, "RiffSizeExceedsFile",
             "declared RIFF size beyond bytes (truncated?)");
  const std::uint8_t* fmt = nullptr;
  std::size_t fmt_len = 0;
  const std::uint8_t* pcm = nullptr;
  std::size_t pcm_len = 0;
  std::size_t off = 12;
  while (off + 8 <= n) {
    std::string id(reinterpret_cast<const char*>(data + off), 4);
    std::uint32_t len = rd_u32le(data + off + 4);
    if (off + 8ull + len > n) {
      add_err(rep, "TruncatedChunk",
              id + " length " + std::to_string(len) + " overruns file");
      // Keep the partial data chunk usable for stats? No:
      // named truncation, decode only complete chunks.
      break;
    }
    if (id == "fmt ") { fmt = data + off + 8; fmt_len = len; }
    else if (id == "data") { pcm = data + off + 8; pcm_len = len; }
    off += 8 + len + (len & 1);  // chunks are word-aligned
  }
  if (!fmt) {
    add_err(rep, "MissingFmt", "no fmt chunk");
    return out;
  }
  if (fmt_len < 16) {
    add_err(rep, "FmtTooShort", std::to_string(fmt_len) + " bytes");
    return out;
  }
  out.format_tag = rd_u16le(fmt);
  out.channels = rd_u16le(fmt + 2);
  out.sample_rate = rd_u32le(fmt + 4);
  std::uint32_t byte_rate = rd_u32le(fmt + 8);
  int block_align = rd_u16le(fmt + 12);
  out.bits_per_sample = rd_u16le(fmt + 14);
  if (out.format_tag == 0xFFFE) {  // WAVE_FORMAT_EXTENSIBLE
    if (fmt_len >= 40) {
      out.format_tag = rd_u16le(fmt + 24);  // SubFormat GUID head
      add_warn(rep, "ExtensibleFormat",
               "resolved SubFormat tag " + std::to_string(out.format_tag));
    } else {
      add_err(rep, "FmtTooShort", "extensible fmt under 40 bytes");
      return out;
    }
  }
  if (out.format_tag != 1 && out.format_tag != 3) {
    add_err(rep, "UnsupportedAudioFormat",
            "format tag " + std::to_string(out.format_tag) +
                " (only PCM=1 / float=3)");
    return out;
  }
  int bytes_per_sample = (out.bits_per_sample + 7) / 8;
  bool bits_ok = (out.format_tag == 1 &&
                  (out.bits_per_sample == 8 || out.bits_per_sample == 16 ||
                   out.bits_per_sample == 24 || out.bits_per_sample == 32)) ||
                 (out.format_tag == 3 &&
                  (out.bits_per_sample == 32 || out.bits_per_sample == 64));
  if (!bits_ok) {
    add_err(rep, "UnsupportedBitsPerSample",
            std::to_string(out.bits_per_sample) + " bits, format " +
                std::to_string(out.format_tag));
    return out;
  }
  if (out.channels <= 0) {
    add_err(rep, "UnsupportedChannelCount", "0 channels in fmt");
    return out;
  }
  int expect_align = out.channels * bytes_per_sample;
  if (block_align != expect_align)
    add_warn(rep, "BlockAlignMismatch",
             "declared " + std::to_string(block_align) + " expected " +
                 std::to_string(expect_align));
  if (byte_rate != out.sample_rate * static_cast<std::uint32_t>(expect_align))
    add_warn(rep, "ByteRateMismatch", std::to_string(byte_rate));
  if (!pcm) {
    add_err(rep, "MissingData", "no data chunk");
    return out;
  }
  std::size_t frame_bytes = static_cast<std::size_t>(expect_align);
  if (pcm_len % frame_bytes != 0)
    add_warn(rep, "PartialFrameData",
             std::to_string(pcm_len % frame_bytes) +
                 " trailing bytes dropped");
  out.frames = pcm_len / frame_bytes;
  out.audio.sample_rate = out.sample_rate;
  out.audio.channels = out.channels;
  out.audio.samples.reserve(out.frames * out.channels);
  for (std::size_t i = 0; i < out.frames * static_cast<std::size_t>(out.channels);
       ++i) {
    const std::uint8_t* p = pcm + i * bytes_per_sample;
    double v = 0;
    if (out.format_tag == 3 && out.bits_per_sample == 32) {
      std::uint32_t u = rd_u32le(p);
      float f;
      std::memcpy(&f, &u, 4);
      v = f;
    } else if (out.format_tag == 3) {  // float64
      std::uint64_t u = rd_u32le(p) |
                        (static_cast<std::uint64_t>(rd_u32le(p + 4)) << 32);
      double d;
      std::memcpy(&d, &u, 8);
      v = d;
    } else if (out.bits_per_sample == 8) {
      v = (static_cast<int>(p[0]) - 128) / 128.0;
    } else if (out.bits_per_sample == 16) {
      v = static_cast<std::int16_t>(rd_u16le(p)) / 32768.0;
    } else if (out.bits_per_sample == 24) {
      std::int32_t s = p[0] | (p[1] << 8) | (p[2] << 16);
      if (s & 0x800000) s -= 0x1000000;
      v = s / 8388608.0;
    } else {  // PCM32
      v = static_cast<std::int32_t>(rd_u32le(p)) / 2147483648.0;
    }
    out.audio.samples.push_back(static_cast<float>(v));
  }
  out.audio_report = validate_audio(out.audio);
  merge_report(rep, out.audio_report.report, "audio");
  return out;
}

}  // namespace wf::assetpipe
