#pragma once

// Shuttleforge editor step 4 (fifty-fourth cut, 2026-12-26):
// Content Browser thumbnail PLACEHOLDER data. There is no
// thumbnail renderer yet, and this header does not fake
// one: every entry gets a deterministic placeholder (kind
// icon id, tile size, content-hash-derived colour, file
// initials) explicitly labelled placeholder_not_real_
// thumbnail, is_real_thumbnail=false. Claiming a real
// thumbnail, a bad tile size, or a duplicate path in one
// batch are named refusals. When a real thumbnail pipeline
// lands it replaces this data behind the same struct with
// is_real_thumbnail=true earned by rendered pixels, not by
// flipping the flag here (validate refuses that today).
// Header-only, no ImGui/GPU.

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/editor/editor_shell.h"

namespace wf::editor::thumb54 {

inline constexpr bool kRealThumbnailRendererVerified = false;
inline constexpr std::uint32_t kThumbTilePx = 128;
inline constexpr std::uint32_t kThumbTileMinPx = 32;
inline constexpr std::uint32_t kThumbTileMaxPx = 512;
inline const char* kPlaceholderLabel =
    "placeholder_not_real_thumbnail";

// Icon id per asset kind (drawn by the real UI later; the
// data layer only names it).
inline const char* kind_icon_id(shell::AssetKind2 k) {
  switch (k) {
    case shell::AssetKind2::Mesh: return "icon_mesh_cube";
    case shell::AssetKind2::Material: return "icon_material_sphere";
    case shell::AssetKind2::Texture: return "icon_texture_image";
    case shell::AssetKind2::Script: return "icon_script_code";
    case shell::AssetKind2::Scene: return "icon_scene_map";
    case shell::AssetKind2::Audio: return "icon_audio_wave";
    case shell::AssetKind2::Other: return "icon_file_generic";
  }
  return "icon_file_generic";
}

struct ThumbPlaceholder {
  std::string path;  // project-relative, as in ContentEntry
  shell::AssetKind2 kind = shell::AssetKind2::Other;
  std::string icon_id;
  std::uint32_t tile_w = kThumbTilePx;
  std::uint32_t tile_h = kThumbTilePx;
  std::uint64_t placeholder_hash = 0;  // FNV(path|kind|size)
  std::uint8_t color_r = 0, color_g = 0, color_b = 0;
  std::string initials;  // up to 2 chars of the file stem
  bool is_real_thumbnail = false;  // must stay false here
  std::string label = kPlaceholderLabel;
};

inline std::uint64_t placeholder_hash_for(
    const shell::ContentEntry& e) {
  std::uint64_t h = 1469598103934665603ull;
  auto mix_byte = [&h](std::uint8_t b) {
    h ^= b;
    h *= 1099511628211ull;
  };
  for (unsigned char c : e.path) mix_byte(c);
  mix_byte(static_cast<std::uint8_t>(e.kind));
  for (int i = 0; i < 8; ++i)
    mix_byte(static_cast<std::uint8_t>(
        (e.size_bytes >> (i * 8)) & 0xffu));
  return h;
}

inline std::string file_initials(const std::string& path) {
  const std::size_t slash = path.rfind('/');
  const std::string name = slash == std::string::npos
                               ? path
                               : path.substr(slash + 1);
  std::string out;
  for (char c : name) {
    if (c == '.') break;
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
        (c >= '0' && c <= '9')) {
      out.push_back(c >= 'a' && c <= 'z'
                        ? static_cast<char>(c - 'a' + 'A')
                        : c);
      if (out.size() == 2) break;
    }
  }
  return out.empty() ? std::string("?") : out;
}

// Deterministic placeholder for one entry. Colour is a
// muted hash tint (never sampled from the asset: a texture
// placeholder must not look like the texture).
inline ThumbPlaceholder make_placeholder(
    const shell::ContentEntry& e,
    std::uint32_t tile_px = kThumbTilePx) {
  ThumbPlaceholder t;
  t.path = e.path;
  t.kind = e.kind;
  t.icon_id = kind_icon_id(e.kind);
  t.tile_w = tile_px;
  t.tile_h = tile_px;
  t.placeholder_hash = placeholder_hash_for(e);
  const std::uint64_t h = t.placeholder_hash;
  t.color_r = static_cast<std::uint8_t>(72 + (h & 0x3fu));
  t.color_g =
      static_cast<std::uint8_t>(72 + ((h >> 8) & 0x3fu));
  t.color_b =
      static_cast<std::uint8_t>(88 + ((h >> 16) & 0x3fu));
  t.initials = file_initials(e.path);
  t.is_real_thumbnail = false;
  t.label = kPlaceholderLabel;
  return t;
}

// "" when the placeholder may be shown as what it is.
inline std::string validate_placeholder(
    const ThumbPlaceholder& t) {
  if (t.is_real_thumbnail)
    return "ThumbRealThumbnailNotVerified:path=" + t.path +
           ":renderer=NOT_VERIFIED:placeholder_only";
  if (t.label != kPlaceholderLabel)
    return "ThumbPlaceholderLabelMissing:path=" + t.path +
           ":expected=" + kPlaceholderLabel;
  if (t.path.empty()) return "ThumbPlaceholderNoPath";
  if (t.path.front() == '/' ||
      t.path.find('\\') != std::string::npos ||
      t.path.find("..") != std::string::npos)
    return "ThumbPlaceholderPathNotRelative:path=" + t.path;
  if (t.tile_w < kThumbTileMinPx ||
      t.tile_w > kThumbTileMaxPx ||
      t.tile_h < kThumbTileMinPx ||
      t.tile_h > kThumbTileMaxPx)
    return "ThumbPlaceholderBadTileSize:path=" + t.path +
           ":tile=" + std::to_string(t.tile_w) + "x" +
           std::to_string(t.tile_h) + ":range=" +
           std::to_string(kThumbTileMinPx) + ".." +
           std::to_string(kThumbTileMaxPx);
  if (t.icon_id != kind_icon_id(t.kind))
    return "ThumbPlaceholderIconMismatch:path=" + t.path +
           ":icon=" + t.icon_id + ":expected=" +
           kind_icon_id(t.kind);
  return "";
}

struct ThumbBatch {
  std::string error;  // "" when the batch is showable
  std::vector<ThumbPlaceholder> tiles;  // path-sorted
  bool ok() const { return error.empty(); }
};

// One folder's tiles. Duplicate paths are a named refusal
// (two tiles for one asset would desync selection); output
// is sorted by path to match browse_content ordering.
inline ThumbBatch make_placeholder_batch(
    const std::vector<shell::ContentEntry>& entries,
    std::uint32_t tile_px = kThumbTilePx) {
  ThumbBatch out;
  std::vector<shell::ContentEntry> sorted = entries;
  std::sort(sorted.begin(), sorted.end(),
            [](const shell::ContentEntry& a,
               const shell::ContentEntry& b) {
              return a.path < b.path;
            });
  for (std::size_t i = 1; i < sorted.size(); ++i)
    if (sorted[i].path == sorted[i - 1].path) {
      out.error = "ThumbPlaceholderDuplicatePath:path=" +
                  sorted[i].path;
      return out;
    }
  for (const shell::ContentEntry& e : sorted) {
    ThumbPlaceholder t = make_placeholder(e, tile_px);
    out.error = validate_placeholder(t);
    if (!out.error.empty()) {
      out.tiles.clear();
      return out;
    }
    out.tiles.push_back(std::move(t));
  }
  return out;
}

inline std::string describe_placeholder(
    const ThumbPlaceholder& t) {
  return "ThumbPlaceholder path=" + t.path + " kind=" +
         shell::asset_kind_name(t.kind) + " icon=" + t.icon_id +
         " tile=" + std::to_string(t.tile_w) + "x" +
         std::to_string(t.tile_h) + " hash=" +
         std::to_string(t.placeholder_hash) + " label=" +
         t.label + " real_thumbnail=false";
}

}  // namespace wf::editor::thumb54
