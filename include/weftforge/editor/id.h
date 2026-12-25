#pragma once

// WEFTFORGE editor core: stable 128-bit identity for scene objects and
// assets (ADR-0009). Object IDs are salt||counter and never reused; asset
// IDs derive from content SHA-256.

#include <cstdint>
#include <string>

#include "weftforge/core/sha256.h"

namespace wf::editor {

struct ObjectId {
  std::uint64_t high = 0;  // per-document salt
  std::uint64_t low = 0;   // monotonic counter (never reused)

  bool valid() const { return high != 0 || low != 0; }
  bool operator==(const ObjectId& other) const {
    return high == other.high && low == other.low;
  }
  bool operator!=(const ObjectId& other) const { return !(*this == other); }
  bool operator<(const ObjectId& other) const {
    return high != other.high ? high < other.high : low < other.low;
  }
  std::string to_string() const;  // 32 lowercase hex chars
  static bool from_string(const std::string& text, ObjectId& out);
};

struct ObjectIdHash {
  std::size_t operator()(const ObjectId& id) const noexcept {
    return static_cast<std::size_t>(id.high * 0x9E3779B97F4A7C15ull ^ id.low);
  }
};

constexpr ObjectId kInvalidObjectId{0, 0};

// Asset identity: first 128 bits of the content SHA-256 (full hash kept in
// the asset manifest).
struct AssetId {
  std::uint64_t high = 0;
  std::uint64_t low = 0;

  bool valid() const { return high != 0 || low != 0; }
  bool operator==(const AssetId& other) const {
    return high == other.high && low == other.low;
  }
  bool operator!=(const AssetId& other) const { return !(*this == other); }
  bool operator<(const AssetId& other) const {
    return high != other.high ? high < other.high : low < other.low;
  }
  std::string to_string() const;
  static bool from_string(const std::string& text, AssetId& out);
};

struct AssetIdHash {
  std::size_t operator()(const AssetId& id) const noexcept {
    return static_cast<std::size_t>(id.high * 0x9E3779B97F4A7C15ull ^ id.low);
  }
};

constexpr AssetId kInvalidAssetId{0, 0};

// SHA-256 (FIPS 180-4) lives in core (wf::sha256) so runtime
// libraries share the one implementation; editor identity delegates.
using Sha256Digest = wf::Sha256Digest;
using wf::sha256;
AssetId asset_id_from_digest(const Sha256Digest& digest);

}  // namespace wf::editor
