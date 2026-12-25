#pragma once

// Shuttleforge save versioning deepening, CPU reference
// layer (2026-12-25, clean-room). Complements the
// existing world_save.h chunk-directory save (schema v2,
// untouched): this is the generic versioned-document
// layer -- schema migration chain with unknown-field
// preservation, integrity envelope (magic+version+
// length+CRC32), slot management with autosave rotation,
// and terrain-digging heightfield diffs.
//
// Scope honesty: in-memory byte store, no real filesystem
// I/O, no cloud saves, thumbnail is an explicit text
// placeholder description (never a fake image), CRC32 is
// corruption detection, not authentication.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace wf::world {

// ---- Generic save document -------------------------------------------
struct SaveValue;
using SaveArray = std::vector<SaveValue>;
using SaveObject = std::map<std::string, SaveValue>;  // sorted: canonical
struct SaveValue {
  std::variant<std::nullptr_t, bool, std::int64_t, double,
               std::string, SaveArray, SaveObject>
      v;
  SaveValue() : v(nullptr) {}
  SaveValue(bool b) : v(b) {}
  SaveValue(std::int64_t i) : v(i) {}
  SaveValue(int i) : v(static_cast<std::int64_t>(i)) {}
  SaveValue(double d) : v(d) {}
  SaveValue(std::string s) : v(std::move(s)) {}
  SaveValue(const char* s) : v(std::string(s)) {}
  SaveValue(SaveArray a) : v(std::move(a)) {}
  SaveValue(SaveObject o) : v(std::move(o)) {}
  bool is_object() const {
    return std::holds_alternative<SaveObject>(v);
  }
  const SaveObject* as_object() const {
    return std::get_if<SaveObject>(&v);
  }
  SaveObject* as_object() { return std::get_if<SaveObject>(&v); }
  const SaveValue* find(const std::string& key) const {
    const SaveObject* o = as_object();
    if (!o) return nullptr;
    auto it = o->find(key);
    return it == o->end() ? nullptr : &it->second;
  }
};

inline bool save_equal(const SaveValue& a, const SaveValue& b) {
  if (a.v.index() != b.v.index()) return false;
  if (const auto* oa = a.as_object()) {
    const SaveObject& ob = *b.as_object();
    if (oa->size() != ob.size()) return false;
    for (const auto& [k, va] : *oa) {
      auto it = ob.find(k);
      if (it == ob.end() || !save_equal(va, it->second))
        return false;
    }
    return true;
  }
  if (const auto* aa = std::get_if<SaveArray>(&a.v)) {
    const SaveArray& ab = std::get<SaveArray>(b.v);
    if (aa->size() != ab.size()) return false;
    for (std::size_t i = 0; i < aa->size(); ++i)
      if (!save_equal((*aa)[i], ab[i])) return false;
    return true;
  }
  if (const double* da = std::get_if<double>(&a.v)) {
    const double db = std::get<double>(b.v);
    std::uint64_t x, y;
    std::memcpy(&x, da, 8);
    std::memcpy(&y, &db, 8);
    return x == y;  // bitwise: -0.0 and NaN payloads distinct
  }
  // Remaining alternatives are scalars/string only.
  return std::visit(
      [&](const auto& x) {
        using T = std::decay_t<decltype(x)>;
        if constexpr (std::is_same_v<T, SaveArray> ||
                      std::is_same_v<T, SaveObject> ||
                      std::is_same_v<T, double>) {
          return true;  // handled above
        } else {
          return x == std::get<T>(b.v);
        }
      },
      a.v);
}

// Canonical binary serialization (deterministic: sorted
// keys, fixed little-endian, doubles bitwise).
namespace detail {
inline void put_u32(std::string& out, std::uint32_t x) {
  for (int i = 0; i < 4; ++i)
    out.push_back(static_cast<char>((x >> (8 * i)) & 0xff));
}
inline void put_u64(std::string& out, std::uint64_t x) {
  for (int i = 0; i < 8; ++i)
    out.push_back(static_cast<char>((x >> (8 * i)) & 0xff));
}
inline void write_value(std::string& out, const SaveValue& val) {
  out.push_back(static_cast<char>(val.v.index()));
  std::visit(
      [&](const auto& x) {
        using T = std::decay_t<decltype(x)>;
        if constexpr (std::is_same_v<T, std::nullptr_t>) {
        } else if constexpr (std::is_same_v<T, bool>) {
          out.push_back(x ? 1 : 0);
        } else if constexpr (std::is_same_v<T, std::int64_t>) {
          put_u64(out, static_cast<std::uint64_t>(x));
        } else if constexpr (std::is_same_v<T, double>) {
          std::uint64_t bits;
          std::memcpy(&bits, &x, 8);
          put_u64(out, bits);
        } else if constexpr (std::is_same_v<T, std::string>) {
          put_u32(out, static_cast<std::uint32_t>(x.size()));
          out += x;
        } else if constexpr (std::is_same_v<T, SaveArray>) {
          put_u32(out, static_cast<std::uint32_t>(x.size()));
          for (const auto& e : x) write_value(out, e);
        } else if constexpr (std::is_same_v<T, SaveObject>) {
          put_u32(out, static_cast<std::uint32_t>(x.size()));
          for (const auto& [k, e] : x) {
            put_u32(out, static_cast<std::uint32_t>(k.size()));
            out += k;
            write_value(out, e);
          }
        }
      },
      val.v);
}
struct Reader {
  const std::string& s;
  std::size_t pos = 0;
  bool ok = true;
  std::uint32_t u32() {
    if (pos + 4 > s.size()) { ok = false; return 0; }
    std::uint32_t x = 0;
    for (int i = 0; i < 4; ++i)
      x |= static_cast<std::uint32_t>(
               static_cast<unsigned char>(s[pos++]))
           << (8 * i);
    return x;
  }
  std::uint64_t u64() {
    if (pos + 8 > s.size()) { ok = false; return 0; }
    std::uint64_t x = 0;
    for (int i = 0; i < 8; ++i)
      x |= static_cast<std::uint64_t>(
               static_cast<unsigned char>(s[pos++]))
           << (8 * i);
    return x;
  }
  SaveValue value(int depth) {
    if (depth > 64 || pos >= s.size()) {
      ok = false;
      return SaveValue();
    }
    const auto tag = static_cast<unsigned char>(s[pos++]);
    switch (tag) {
      case 0: return SaveValue();
      case 1: {
        if (pos >= s.size()) { ok = false; return SaveValue(); }
        return SaveValue(s[pos++] != 0);
      }
      case 2: return SaveValue(static_cast<std::int64_t>(u64()));
      case 3: {
        std::uint64_t bits = u64();
        double d;
        std::memcpy(&d, &bits, 8);
        return SaveValue(d);
      }
      case 4: {
        const std::uint32_t n = u32();
        if (!ok || pos + n > s.size()) {
          ok = false;
          return SaveValue();
        }
        std::string str = s.substr(pos, n);
        pos += n;
        return SaveValue(std::move(str));
      }
      case 5: {
        const std::uint32_t n = u32();
        if (!ok || n > 1000000) { ok = false; return SaveValue(); }
        SaveArray a;
        a.reserve(n);
        for (std::uint32_t i = 0; i < n && ok; ++i)
          a.push_back(value(depth + 1));
        return SaveValue(std::move(a));
      }
      case 6: {
        const std::uint32_t n = u32();
        if (!ok || n > 1000000) { ok = false; return SaveValue(); }
        SaveObject o;
        for (std::uint32_t i = 0; i < n && ok; ++i) {
          const std::uint32_t kn = u32();
          if (!ok || pos + kn > s.size()) {
            ok = false;
            break;
          }
          std::string key = s.substr(pos, kn);
          pos += kn;
          o[std::move(key)] = value(depth + 1);
        }
        return SaveValue(std::move(o));
      }
      default:
        ok = false;
        return SaveValue();
    }
  }
};
}  // namespace detail

inline std::uint32_t crc32(const std::string& data) {
  std::uint32_t crc = 0xffffffffu;
  for (unsigned char c : data) {
    crc ^= c;
    for (int i = 0; i < 8; ++i)
      crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
  }
  return crc ^ 0xffffffffu;
}

// ---- Integrity envelope ----------------------------------------------
enum class SaveError {
  None,
  BadMagic,
  Truncated,
  LengthMismatch,
  CrcMismatch,
  UnsupportedVersion,  // newer than this build understands
  CorruptPayload,
  MissingMigrationStep,
  MigrationFailed,
  NotAnObject,
  SlotNotFound,
  InvalidSlotName,
  DiffShapeMismatch,
  DiffIndexOutOfRange
};

inline const char* save_error_name(SaveError e) {
  switch (e) {
    case SaveError::None: return "None";
    case SaveError::BadMagic: return "BadMagic";
    case SaveError::Truncated: return "Truncated";
    case SaveError::LengthMismatch: return "LengthMismatch";
    case SaveError::CrcMismatch: return "CrcMismatch";
    case SaveError::UnsupportedVersion: return "UnsupportedVersion";
    case SaveError::CorruptPayload: return "CorruptPayload";
    case SaveError::MissingMigrationStep:
      return "MissingMigrationStep";
    case SaveError::MigrationFailed: return "MigrationFailed";
    case SaveError::NotAnObject: return "NotAnObject";
    case SaveError::SlotNotFound: return "SlotNotFound";
    case SaveError::InvalidSlotName: return "InvalidSlotName";
    case SaveError::DiffShapeMismatch: return "DiffShapeMismatch";
    case SaveError::DiffIndexOutOfRange:
      return "DiffIndexOutOfRange";
  }
  return "?";
}

inline constexpr std::uint32_t kSaveDocCurrentVersion = 3;
// Envelope: "WFSV" | version u32 | payload_len u64 |
// crc32(payload) u32 | payload.
inline std::string pack_save(std::uint32_t version,
                             const SaveValue& doc) {
  std::string payload;
  detail::write_value(payload, doc);
  std::string out = "WFSV";
  detail::put_u32(out, version);
  detail::put_u64(out, payload.size());
  detail::put_u32(out, crc32(payload));
  out += payload;
  return out;
}

struct UnpackedSave {
  SaveError error = SaveError::None;
  std::uint32_t version = 0;
  SaveValue doc;
  bool ok() const { return error == SaveError::None; }
};

inline UnpackedSave unpack_save(const std::string& bytes) {
  UnpackedSave r;
  constexpr std::size_t kHeader = 4 + 4 + 8 + 4;
  if (bytes.size() < kHeader) {
    r.error = SaveError::Truncated;
    return r;
  }
  if (bytes.compare(0, 4, "WFSV") != 0) {
    r.error = SaveError::BadMagic;
    return r;
  }
  detail::Reader rd{bytes, 4, true};
  r.version = rd.u32();
  const std::uint64_t len = rd.u64();
  const std::uint32_t crc = rd.u32();
  if (r.version == 0 || r.version > kSaveDocCurrentVersion) {
    r.error = SaveError::UnsupportedVersion;
    return r;
  }
  if (len != bytes.size() - kHeader) {
    r.error = SaveError::LengthMismatch;
    return r;
  }
  const std::string payload = bytes.substr(kHeader);
  if (crc32(payload) != crc) {
    r.error = SaveError::CrcMismatch;
    return r;
  }
  detail::Reader pr{payload, 0, true};
  r.doc = pr.value(0);
  if (!pr.ok || pr.pos != payload.size()) {
    r.error = SaveError::CorruptPayload;
    r.doc = SaveValue();
  }
  return r;
}

// ---- Migration chain --------------------------------------------------
// A step rewrites the document object in place and
// returns false (with reason) to reject; migration works
// on a copy, so a failed chain never yields a half-
// migrated document and never touches stored bytes.
// Unknown fields are preserved unless a step explicitly
// removes a known deprecated field.
using MigrationStep =
    std::function<bool(SaveObject&, std::string& reason)>;

class MigrationChain {
 public:
  void add(std::uint32_t from_version, MigrationStep step) {
    steps_[from_version] = std::move(step);
  }
  struct Result {
    SaveError error = SaveError::None;
    std::string reason;
    SaveValue doc;
    std::uint32_t from = 0, to = 0;
    bool ok() const { return error == SaveError::None; }
  };
  Result migrate(const SaveValue& doc, std::uint32_t from,
                 std::uint32_t to) const {
    Result r;
    r.from = from;
    r.to = to;
    if (from > to) {
      r.error = SaveError::UnsupportedVersion;
      r.reason = "downgrade not supported";
      return r;
    }
    if (!doc.is_object()) {
      r.error = SaveError::NotAnObject;
      return r;
    }
    SaveValue work = doc;  // copy: original untouched
    for (std::uint32_t v = from; v < to; ++v) {
      auto it = steps_.find(v);
      if (it == steps_.end()) {
        r.error = SaveError::MissingMigrationStep;
        r.reason = "no step from v" + std::to_string(v);
        return r;
      }
      std::string reason;
      if (!it->second(*work.as_object(), reason)) {
        r.error = SaveError::MigrationFailed;
        r.reason = "v" + std::to_string(v) + "->v" +
                   std::to_string(v + 1) + ": " + reason;
        return r;
      }
    }
    r.doc = std::move(work);
    return r;
  }

 private:
  std::map<std::uint32_t, MigrationStep> steps_;
};

// Built-in example chain for the player-profile document:
// v1 {hp, legacy_flag, ...} -> v2 rename hp->health, add
// stamina -> v3 drop known-deprecated legacy_flag, add
// settings object. Unknown fields survive both steps.
inline MigrationChain player_profile_migrations() {
  MigrationChain chain;
  chain.add(1, [](SaveObject& o, std::string& reason) {
    auto it = o.find("hp");
    if (it == o.end()) {
      reason = "missing hp";
      return false;
    }
    if (o.count("health")) {
      reason = "both hp and health present";
      return false;
    }
    o["health"] = std::move(it->second);
    o.erase(it);
    if (!o.count("stamina")) o["stamina"] = SaveValue(100.0);
    return true;
  });
  chain.add(2, [](SaveObject& o, std::string&) {
    o.erase("legacy_flag");  // known deprecated only
    if (!o.count("settings")) {
      SaveObject settings;
      settings["music_volume"] = SaveValue(0.8);
      o["settings"] = SaveValue(std::move(settings));
    }
    return true;
  });
  return chain;
}

// ---- Slots + autosave rotation ---------------------------------------
struct SlotMeta {
  std::string slot;
  std::int64_t saved_at_unix = 0;
  double play_seconds = 0.0;
  std::string label;
  // Explicit placeholder description, NOT an image.
  std::string thumbnail_desc = "none (placeholder, no image)";
  std::uint32_t schema_version = 0;
  std::size_t bytes = 0;
  std::uint64_t sequence = 0;
};

class SlotManager {
 public:
  explicit SlotManager(std::size_t autosave_capacity = 3)
      : autosave_capacity_(std::max<std::size_t>(1,
                                                 autosave_capacity)) {}

  // Validates the envelope before storing; a corrupt
  // payload is rejected and never overwrites a good slot.
  SaveError save(const std::string& slot, const std::string& bytes,
                 SlotMeta meta) {
    if (!valid_name(slot)) return SaveError::InvalidSlotName;
    UnpackedSave u = unpack_save(bytes);
    if (!u.ok()) return u.error;
    meta.slot = slot;
    meta.schema_version = u.version;
    meta.bytes = bytes.size();
    meta.sequence = ++sequence_;
    slots_[slot] = Entry{bytes, std::move(meta)};
    return SaveError::None;
  }
  // Rotating autosaves auto_0..auto_{cap-1}; the newest
  // is always kept, rotation overwrites the oldest.
  SaveError save_autosave(const std::string& bytes, SlotMeta meta,
                          std::string* written_slot = nullptr) {
    const std::string slot =
        "auto_" + std::to_string(next_auto_ % autosave_capacity_);
    SaveError e = save(slot, bytes, std::move(meta));
    if (e == SaveError::None) {
      ++next_auto_;
      if (written_slot) *written_slot = slot;
    }
    return e;
  }
  struct Loaded {
    SaveError error = SaveError::None;
    std::string bytes;
    SlotMeta meta;
    bool ok() const { return error == SaveError::None; }
  };
  Loaded load(const std::string& slot) const {
    Loaded r;
    auto it = slots_.find(slot);
    if (it == slots_.end()) {
      r.error = SaveError::SlotNotFound;
      return r;
    }
    r.bytes = it->second.bytes;
    r.meta = it->second.meta;
    // Re-verify on load: stored corruption is named,
    // never handed to the game as a valid save.
    UnpackedSave u = unpack_save(r.bytes);
    if (!u.ok()) r.error = u.error;
    return r;
  }
  std::optional<SlotMeta> latest_autosave() const {
    std::optional<SlotMeta> best;
    for (const auto& [name, e] : slots_) {
      if (name.rfind("auto_", 0) != 0) continue;
      if (!best || e.meta.sequence > best->sequence)
        best = e.meta;
    }
    return best;
  }
  std::vector<SlotMeta> list() const {
    std::vector<SlotMeta> out;
    for (const auto& [_, e] : slots_) out.push_back(e.meta);
    std::sort(out.begin(), out.end(),
              [](const SlotMeta& a, const SlotMeta& b) {
                return a.sequence > b.sequence;
              });
    return out;
  }
  bool erase(const std::string& slot) {
    return slots_.erase(slot) != 0;
  }
  // Test/diagnostic hook: simulate on-disk corruption.
  bool corrupt_for_test(const std::string& slot) {
    auto it = slots_.find(slot);
    if (it == slots_.end() || it->second.bytes.empty())
      return false;
    it->second.bytes.back() ^= 0x5a;
    return true;
  }

 private:
  struct Entry {
    std::string bytes;
    SlotMeta meta;
  };
  static bool valid_name(const std::string& s) {
    if (s.empty() || s.size() > 64) return false;
    for (char c : s) {
      const bool ok = (c >= 'a' && c <= 'z') ||
                      (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '_' ||
                      c == '-';
      if (!ok) return false;
    }
    return true;
  }
  std::map<std::string, Entry> slots_;
  std::size_t autosave_capacity_;
  std::size_t next_auto_ = 0;
  std::uint64_t sequence_ = 0;
};

// ---- Terrain digging diff ---------------------------------------------
// Only changed height samples are stored (index + float
// bits), so a dug pit costs bytes, not a whole heightfield.
struct TerrainDiff {
  std::int32_t nx = 0, nz = 0;
  std::vector<std::pair<std::uint32_t, float>> entries;
};

inline std::optional<TerrainDiff> make_terrain_diff(
    std::int32_t nx, std::int32_t nz,
    const std::vector<float>& base,
    const std::vector<float>& edited) {
  const std::size_t total =
      static_cast<std::size_t>(std::max(nx, 0)) *
      static_cast<std::size_t>(std::max(nz, 0));
  if (nx < 2 || nz < 2 || base.size() != total ||
      edited.size() != total)
    return std::nullopt;
  TerrainDiff d;
  d.nx = nx;
  d.nz = nz;
  for (std::size_t i = 0; i < total; ++i) {
    std::uint32_t a, b;
    std::memcpy(&a, &base[i], 4);
    std::memcpy(&b, &edited[i], 4);
    if (a != b)
      d.entries.push_back(
          {static_cast<std::uint32_t>(i), edited[i]});
  }
  return d;
}

struct DiffApplyResult {
  SaveError error = SaveError::None;
  std::vector<float> heights;
  bool ok() const { return error == SaveError::None; }
};

inline DiffApplyResult apply_terrain_diff(
    std::int32_t nx, std::int32_t nz,
    const std::vector<float>& base, const TerrainDiff& diff) {
  DiffApplyResult r;
  const std::size_t total =
      static_cast<std::size_t>(std::max(nx, 0)) *
      static_cast<std::size_t>(std::max(nz, 0));
  if (diff.nx != nx || diff.nz != nz || base.size() != total) {
    r.error = SaveError::DiffShapeMismatch;
    return r;
  }
  r.heights = base;
  for (const auto& [idx, h] : diff.entries) {
    if (idx >= total || !std::isfinite(h)) {
      r.error = SaveError::DiffIndexOutOfRange;
      r.heights.clear();
      return r;
    }
    r.heights[idx] = h;
  }
  return r;
}

inline SaveValue terrain_diff_to_value(const TerrainDiff& d) {
  SaveArray entries;
  entries.reserve(d.entries.size());
  for (const auto& [idx, h] : d.entries) {
    SaveArray pair;
    pair.push_back(SaveValue(static_cast<std::int64_t>(idx)));
    pair.push_back(SaveValue(static_cast<double>(h)));
    entries.push_back(SaveValue(std::move(pair)));
  }
  SaveObject o;
  o["nx"] = SaveValue(static_cast<std::int64_t>(d.nx));
  o["nz"] = SaveValue(static_cast<std::int64_t>(d.nz));
  o["entries"] = SaveValue(std::move(entries));
  return SaveValue(std::move(o));
}

inline std::optional<TerrainDiff> terrain_diff_from_value(
    const SaveValue& v) {
  const SaveValue* nx = v.find("nx");
  const SaveValue* nz = v.find("nz");
  const SaveValue* entries = v.find("entries");
  if (!nx || !nz || !entries) return std::nullopt;
  const auto* nxi = std::get_if<std::int64_t>(&nx->v);
  const auto* nzi = std::get_if<std::int64_t>(&nz->v);
  const auto* arr = std::get_if<SaveArray>(&entries->v);
  if (!nxi || !nzi || !arr) return std::nullopt;
  TerrainDiff d;
  d.nx = static_cast<std::int32_t>(*nxi);
  d.nz = static_cast<std::int32_t>(*nzi);
  for (const auto& e : *arr) {
    const auto* pair = std::get_if<SaveArray>(&e.v);
    if (!pair || pair->size() != 2) return std::nullopt;
    const auto* idx = std::get_if<std::int64_t>(&(*pair)[0].v);
    const auto* h = std::get_if<double>(&(*pair)[1].v);
    if (!idx || !h || *idx < 0) return std::nullopt;
    // float->double->float is exact, so restore is bitwise.
    d.entries.push_back({static_cast<std::uint32_t>(*idx),
                         static_cast<float>(*h)});
  }
  return d;
}

}  // namespace wf::world
