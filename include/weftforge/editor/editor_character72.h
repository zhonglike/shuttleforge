#pragma once

// Shuttleforge editor step 22 (seventy-second cut,
// 2026-12-26): character asset panel, data layer.
// Generic character assets (any authored character,
// no character is special-cased here) carry a VRM
// import manifest as authored data: VRM version,
// bone / material / polygon / vertex / texture
// counts, file size, checksum shape and licence
// fields are validated with contradictions refused
// by name before anything could be imported.
//
// Public-material rule, enforced by name: a public
// profile may not carry a physical location. The
// location field exists so the refusal can name
// it; a non-empty location is refused, never
// stored and never echoed back. A private likeness
// (an author-made character kept for private use)
// may not be marked for public distribution or
// redistribution, and its file is never public.
//
// Caliber, in plain fields: imported=false and
// files_public=false everywhere. Nothing here
// reads a VRM file, imports a mesh or publishes a
// likeness; import_vrm and export_public_file are
// refused by name. Header-only; real-window panel
// rendering and real VRM import NOT_VERIFIED.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace wf::editor::character72 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealVrmImportVerified = false;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxAssets = 64;
inline constexpr int kMinBoneCount = 15;
inline constexpr int kMaxBoneCount = 512;
inline constexpr int kMaxMaterialCount = 256;
inline constexpr int kMaxTextureCount = 256;
inline constexpr std::int64_t kMaxPolygonCount = 2000000;
inline constexpr std::int64_t kMaxVertexCount = 4000000;
inline constexpr std::int64_t kMaxFileBytes = 536870912ll;
inline constexpr int kMinHeightCm = 50;
inline constexpr int kMaxHeightCm = 250;

// Licence as authored on the manifest. Unknown is
// a real value so an unexamined licence can be
// refused by name instead of defaulting to free.
enum class AssetLicense {
  Unknown,
  PrivateOnly,
  Cc0,
  CcBy,
  CcBySa,
  Custom
};

inline const char* license_name(AssetLicense license) {
  switch (license) {
    case AssetLicense::Unknown: return "unknown";
    case AssetLicense::PrivateOnly: return "private_only";
    case AssetLicense::Cc0: return "cc0";
    case AssetLicense::CcBy: return "cc_by";
    case AssetLicense::CcBySa: return "cc_by_sa";
    case AssetLicense::Custom: return "custom";
  }
  return "unknown";
}

// What may be done with the asset, as authored.
// Cross-checked against the licence kind and the
// private-likeness flag; contradictions are
// refused rather than resolved silently.
struct LicenseTerms {
  AssetLicense license = AssetLicense::PrivateOnly;
  // Required for Custom, must be empty otherwise.
  std::string license_id;
  std::string author_id;
  bool commercial_use = false;
  bool redistribution = false;
  bool modification = false;
  bool attribution_required = false;
  bool public_distribution = false;
  bool operator==(const LicenseTerms& o) const {
    return license == o.license && license_id == o.license_id &&
           author_id == o.author_id &&
           commercial_use == o.commercial_use &&
           redistribution == o.redistribution &&
           modification == o.modification &&
           attribution_required == o.attribution_required &&
           public_distribution == o.public_distribution;
  }
};

// The public-facing profile. location_id must stay
// empty: public material does not state where a
// character (or its author) physically is.
struct PublicProfile {
  std::string display_name_id;
  std::string role_id;
  std::string location_id;
  bool operator==(const PublicProfile& o) const {
    return display_name_id == o.display_name_id &&
           role_id == o.role_id && location_id == o.location_id;
  }
};

// A VRM file as authored manifest data. Counts are
// claims checked for range and mutual consistency
// (vertices at least triangles' worth is not
// required; polygons cannot exceed three per
// vertex), not measurements of a real file.
struct VrmManifest {
  // VRM 0.0 and 1.0 are the only authored versions.
  int version_major = 1;
  int version_minor = 0;
  int bone_count = 64;
  int material_count = 8;
  int texture_count = 8;
  std::int64_t polygon_count = 30000;
  std::int64_t vertex_count = 20000;
  std::int64_t file_bytes = 10485760;
  // Empty, or exactly 64 lowercase hex characters.
  std::string sha256_hex;
  bool operator==(const VrmManifest& o) const {
    return version_major == o.version_major &&
           version_minor == o.version_minor &&
           bone_count == o.bone_count &&
           material_count == o.material_count &&
           texture_count == o.texture_count &&
           polygon_count == o.polygon_count &&
           vertex_count == o.vertex_count &&
           file_bytes == o.file_bytes &&
           sha256_hex == o.sha256_hex;
  }
};

struct CharacterAsset {
  std::string asset_id;
  PublicProfile profile;
  VrmManifest vrm;
  LicenseTerms terms;
  int height_cm = 168;
  // An author-made likeness kept private: never
  // public distribution, never redistribution,
  // file never public, whatever the licence says.
  bool private_likeness = false;
  // Plain caliber: metadata only, no file imported.
  bool imported = false;
  bool file_public = false;
  bool operator==(const CharacterAsset& o) const {
    return asset_id == o.asset_id && profile == o.profile &&
           vrm == o.vrm && terms == o.terms &&
           height_cm == o.height_cm &&
           private_likeness == o.private_likeness &&
           imported == o.imported && file_public == o.file_public;
  }
};

struct CharacterPanel {
  // Sorted by asset_id.
  std::vector<CharacterAsset> assets;
  // Plain caliber: authoring data only. This layer
  // never imports and never publishes a file.
  bool imported = false;
  bool files_public = false;
  const CharacterAsset* find_asset(
      const std::string& asset_id) const {
    for (const CharacterAsset& asset : assets)
      if (asset.asset_id == asset_id) return &asset;
    return nullptr;
  }
  bool operator==(const CharacterPanel& o) const {
    return assets == o.assets && imported == o.imported &&
           files_public == o.files_public;
  }
};

inline CharacterPanel default_panel() {
  CharacterPanel panel;
  CharacterAsset lead;
  lead.asset_id = "character_lead";
  lead.profile.display_name_id = "lead_character";
  lead.profile.role_id = "protagonist";
  lead.vrm.bone_count = 123;
  lead.vrm.material_count = 18;
  lead.vrm.texture_count = 12;
  lead.vrm.polygon_count = 33086;
  lead.vrm.vertex_count = 24000;
  lead.vrm.file_bytes = 12582912;
  lead.terms.license = AssetLicense::PrivateOnly;
  lead.terms.author_id = "local_author";
  lead.height_cm = 168;
  lead.private_likeness = true;
  CharacterAsset extra;
  extra.asset_id = "character_extra";
  extra.profile.display_name_id = "background_character";
  extra.profile.role_id = "background";
  extra.vrm.version_major = 0;
  extra.vrm.version_minor = 0;
  extra.vrm.bone_count = 54;
  extra.vrm.material_count = 6;
  extra.vrm.texture_count = 4;
  extra.vrm.polygon_count = 12000;
  extra.vrm.vertex_count = 9000;
  extra.vrm.file_bytes = 5242880;
  extra.terms.license = AssetLicense::CcBy;
  extra.terms.author_id = "asset_author";
  extra.terms.commercial_use = true;
  extra.terms.redistribution = true;
  extra.terms.modification = true;
  extra.terms.attribution_required = true;
  extra.terms.public_distribution = true;
  extra.height_cm = 175;
  // Sorted by asset_id: character_extra < character_lead.
  panel.assets.push_back(extra);
  panel.assets.push_back(lead);
  return panel;
}

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  if (id[0] < 'a' || id[0] > 'z') return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
inline bool valid_sha256_hex(const std::string& text) {
  if (text.empty()) return true;
  if (text.size() != 64) return false;
  for (char c : text) {
    const bool ok = (c >= '0' && c <= '9') ||
                    (c >= 'a' && c <= 'f');
    if (!ok) return false;
  }
  return true;
}
}  // namespace detail

inline std::string validate_profile(const std::string& where,
                                    const PublicProfile& profile) {
  if (!detail::valid_id(profile.display_name_id))
    return "CharacterDisplayNameInvalid:" + where;
  if (!detail::valid_id(profile.role_id))
    return "CharacterRoleInvalid:" + where;
  // Public material never states a physical
  // location. The refusal names the field only;
  // the submitted value is neither stored nor
  // echoed back.
  if (!profile.location_id.empty())
    return "CharacterPublicLocationRefused:" + where +
           ":field=location_id:stored=false:echoed=false";
  return "";
}

inline std::string validate_vrm(const std::string& where,
                                const VrmManifest& vrm) {
  const bool version_ok =
      (vrm.version_major == 0 && vrm.version_minor == 0) ||
      (vrm.version_major == 1 && vrm.version_minor == 0);
  if (!version_ok)
    return "CharacterVrmVersionUnsupported:" + where +
           ":version=" + std::to_string(vrm.version_major) + "." +
           std::to_string(vrm.version_minor) +
           ":supported=0.0,1.0";
  if (vrm.bone_count < kMinBoneCount ||
      vrm.bone_count > kMaxBoneCount)
    return "CharacterBoneCountOutOfRange:" + where +
           ":bone_count=" + std::to_string(vrm.bone_count) +
           ":range=" + std::to_string(kMinBoneCount) + ".." +
           std::to_string(kMaxBoneCount);
  if (vrm.material_count < 1 ||
      vrm.material_count > kMaxMaterialCount)
    return "CharacterMaterialCountOutOfRange:" + where +
           ":material_count=" +
           std::to_string(vrm.material_count) + ":range=1.." +
           std::to_string(kMaxMaterialCount);
  if (vrm.texture_count < 0 ||
      vrm.texture_count > kMaxTextureCount)
    return "CharacterTextureCountOutOfRange:" + where +
           ":texture_count=" + std::to_string(vrm.texture_count) +
           ":range=0.." + std::to_string(kMaxTextureCount);
  if (vrm.polygon_count < 1 ||
      vrm.polygon_count > kMaxPolygonCount)
    return "CharacterPolygonCountOutOfRange:" + where +
           ":polygon_count=" + std::to_string(vrm.polygon_count) +
           ":range=1.." + std::to_string(kMaxPolygonCount);
  if (vrm.vertex_count < 3 || vrm.vertex_count > kMaxVertexCount)
    return "CharacterVertexCountOutOfRange:" + where +
           ":vertex_count=" + std::to_string(vrm.vertex_count) +
           ":range=3.." + std::to_string(kMaxVertexCount);
  // A triangle mesh cannot claim more polygons
  // than three per vertex; past that the counts
  // contradict each other, whatever the file says.
  if (vrm.polygon_count > vrm.vertex_count * 3)
    return "CharacterPolygonVertexContradiction:" + where +
           ":polygon_count=" + std::to_string(vrm.polygon_count) +
           ":vertex_count=" + std::to_string(vrm.vertex_count);
  if (vrm.file_bytes < 1 || vrm.file_bytes > kMaxFileBytes)
    return "CharacterFileBytesOutOfRange:" + where +
           ":file_bytes=" + std::to_string(vrm.file_bytes) +
           ":range=1.." + std::to_string(kMaxFileBytes);
  if (!detail::valid_sha256_hex(vrm.sha256_hex))
    return "CharacterChecksumInvalid:" + where +
           ":expected=empty_or_64_lower_hex";
  return "";
}

inline std::string validate_terms(const CharacterAsset& asset) {
  const std::string where = "asset_id=" + asset.asset_id;
  const LicenseTerms& terms = asset.terms;
  if (terms.license == AssetLicense::Unknown)
    return "CharacterLicenseUnknownRefused:" + where +
           ":license=unknown";
  if (!detail::valid_id(terms.author_id))
    return "CharacterLicenseAuthorInvalid:" + where;
  if (terms.license == AssetLicense::Custom &&
      !detail::valid_id(terms.license_id))
    return "CharacterCustomLicenseIdMissing:" + where;
  if (terms.license != AssetLicense::Custom &&
      !terms.license_id.empty())
    return "CharacterLicenseIdWithoutCustom:" + where +
           ":license=" + license_name(terms.license);
  if (terms.license == AssetLicense::PrivateOnly &&
      (terms.commercial_use || terms.redistribution ||
       terms.public_distribution))
    return "CharacterPrivateOnlyTermsContradiction:" + where +
           ":license=private_only";
  if ((terms.license == AssetLicense::CcBy ||
       terms.license == AssetLicense::CcBySa) &&
      !terms.attribution_required)
    return "CharacterAttributionMissing:" + where +
           ":license=" + license_name(terms.license) +
           ":attribution_required=false";
  if (terms.license == AssetLicense::Cc0 &&
      terms.attribution_required)
    return "CharacterCc0AttributionContradiction:" + where +
           ":license=cc0:attribution_required=true";
  if (terms.public_distribution && !terms.redistribution)
    return "CharacterPublicWithoutRedistribution:" + where +
           ":public_distribution=true:redistribution=false";
  // A private likeness stays private under every
  // licence: no public distribution, no
  // redistribution, file never public.
  if (asset.private_likeness && terms.public_distribution)
    return "CharacterPrivateLikenessPublicRefused:" + where +
           ":private_likeness=true:public_distribution=true"
           ":file_public=false";
  if (asset.private_likeness && terms.redistribution)
    return "CharacterPrivateLikenessRedistributionRefused:" +
           where +
           ":private_likeness=true:redistribution=true"
           ":file_public=false";
  return "";
}

inline std::string validate_asset(const CharacterAsset& asset) {
  if (!detail::valid_id(asset.asset_id))
    return "CharacterAssetIdInvalid";
  const std::string where = "asset_id=" + asset.asset_id;
  if (asset.imported)
    return "CharacterImportedInDataLayer:" + where +
           ":imported=true:expected=false";
  if (asset.file_public)
    return "CharacterFilePublicRefused:" + where +
           ":file_public=true:expected=false";
  if (asset.height_cm < kMinHeightCm ||
      asset.height_cm > kMaxHeightCm)
    return "CharacterHeightOutOfRange:" + where +
           ":height_cm=" + std::to_string(asset.height_cm) +
           ":range=" + std::to_string(kMinHeightCm) + ".." +
           std::to_string(kMaxHeightCm);
  std::string err = validate_profile(where, asset.profile);
  if (!err.empty()) return err;
  err = validate_vrm(where, asset.vrm);
  if (!err.empty()) return err;
  return validate_terms(asset);
}

inline std::string validate_panel(const CharacterPanel& panel) {
  if (panel.imported)
    return "CharacterImportedInDataLayer:imported=true"
           ":expected=false";
  if (panel.files_public)
    return "CharacterFilesPublicRefused:files_public=true"
           ":expected=false";
  if (panel.assets.size() > kMaxAssets)
    return "CharacterAssetCountOverLimit:count=" +
           std::to_string(panel.assets.size()) +
           ":max=" + std::to_string(kMaxAssets);
  for (std::size_t i = 0; i < panel.assets.size(); ++i) {
    const std::string err = validate_asset(panel.assets[i]);
    if (!err.empty()) return err;
    if (i > 0 && panel.assets[i - 1].asset_id >=
                     panel.assets[i].asset_id)
      return "CharacterAssetsNotSortedUnique:asset_id=" +
             panel.assets[i].asset_id;
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
// Registering a manifest is metadata authoring
// only; it imports no file (see import_vrm).
inline std::string add_asset(CharacterPanel* panel,
                             const CharacterAsset& asset) {
  if (panel->find_asset(asset.asset_id) != nullptr)
    return "CharacterAssetIdDuplicate:asset_id=" + asset.asset_id;
  CharacterPanel next = *panel;
  std::size_t at = 0;
  while (at < next.assets.size() &&
         next.assets[at].asset_id < asset.asset_id)
    ++at;
  next.assets.insert(next.assets.begin() +
                         static_cast<std::ptrdiff_t>(at),
                     asset);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_asset(CharacterPanel* panel,
                                const std::string& asset_id) {
  if (panel->find_asset(asset_id) == nullptr)
    return "CharacterAssetNotFound:asset_id=" + asset_id;
  CharacterPanel next = *panel;
  std::vector<CharacterAsset> kept;
  for (const CharacterAsset& asset : next.assets)
    if (asset.asset_id != asset_id) kept.push_back(asset);
  next.assets = kept;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_profile(CharacterPanel* panel,
                               const std::string& asset_id,
                               const PublicProfile& profile) {
  if (panel->find_asset(asset_id) == nullptr)
    return "CharacterAssetNotFound:asset_id=" + asset_id;
  CharacterPanel next = *panel;
  for (CharacterAsset& asset : next.assets)
    if (asset.asset_id == asset_id) asset.profile = profile;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_terms(CharacterPanel* panel,
                             const std::string& asset_id,
                             const LicenseTerms& terms) {
  if (panel->find_asset(asset_id) == nullptr)
    return "CharacterAssetNotFound:asset_id=" + asset_id;
  CharacterPanel next = *panel;
  for (CharacterAsset& asset : next.assets)
    if (asset.asset_id == asset_id) asset.terms = terms;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

struct CharacterReport {
  std::string error;
  std::size_t asset_count = 0;
  std::size_t private_likeness_count = 0;
  std::size_t public_distribution_count = 0;
  std::int64_t total_polygon_count = 0;
  std::int64_t total_file_bytes = 0;
  int max_bone_count = 0;
  // Report only: nothing is imported or published.
  bool imported = false;
  bool files_public = false;
  bool ok() const { return error.empty(); }
};

inline CharacterReport report_panel(const CharacterPanel& panel) {
  CharacterReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.asset_count = panel.assets.size();
  for (const CharacterAsset& asset : panel.assets) {
    if (asset.private_likeness) ++report.private_likeness_count;
    if (asset.terms.public_distribution)
      ++report.public_distribution_count;
    report.total_polygon_count += asset.vrm.polygon_count;
    report.total_file_bytes += asset.vrm.file_bytes;
    if (asset.vrm.bone_count > report.max_bone_count)
      report.max_bone_count = asset.vrm.bone_count;
  }
  return report;
}

// Importing a file and publishing a likeness file
// are outside the data layer. A manifest is
// validated first so a bad manifest is refused for
// its own named reason; a good one is still not
// imported here, imported=false either way.
inline std::string import_vrm(const CharacterPanel& panel,
                              const CharacterAsset& asset) {
  const std::string err = validate_panel(panel);
  if (!err.empty()) return err;
  const std::string asset_err = validate_asset(asset);
  if (!asset_err.empty()) return asset_err;
  return "CharacterImportRefused:asset_id=" + asset.asset_id +
         ":vrm_version=" + std::to_string(asset.vrm.version_major) +
         "." + std::to_string(asset.vrm.version_minor) +
         ":imported=false:file_public=false"
         ":real_vrm_import=NOT_VERIFIED";
}
inline std::string export_public_file(const CharacterPanel& panel,
                                      const std::string& asset_id) {
  const CharacterAsset* asset = panel.find_asset(asset_id);
  if (asset == nullptr)
    return "CharacterAssetNotFound:asset_id=" + asset_id;
  if (asset->private_likeness)
    return "CharacterPrivateLikenessFileNeverPublic:asset_id=" +
           asset_id +
           ":private_likeness=true:file_public=false"
           ":exported=false";
  if (!asset->terms.public_distribution)
    return "CharacterPublicExportNotLicensed:asset_id=" +
           asset_id + ":license=" +
           license_name(asset->terms.license) +
           ":public_distribution=false:exported=false";
  return "CharacterExportRefused:asset_id=" + asset_id +
         ":imported=false:file_public=false:exported=false";
}

inline std::string describe_panel(const CharacterPanel& panel) {
  const CharacterReport report = report_panel(panel);
  return "CharacterPanel assets=" +
         std::to_string(report.asset_count) +
         " private_likeness=" +
         std::to_string(report.private_likeness_count) +
         " public_distribution=" +
         std::to_string(report.public_distribution_count) +
         " total_polygons=" +
         std::to_string(report.total_polygon_count) +
         " imported=false files_public=false"
         " real_window=NOT_VERIFIED"
         " real_vrm_import=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order. Same panel
// always serializes to the same bytes; deserialize
// is strict about structure and transactional on
// the target panel. The caliber lines are part of
// the format: a file claiming imported or
// files_public is refused before parsing, and a
// profile location in the file is refused by the
// same named rule as authored data.

namespace detail {
inline std::string escape(const std::string& value) {
  if (value.empty()) return "~";
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : value) {
    const bool plain = (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' ||
                       c == '-' || c == '.';
    if (plain) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}
inline bool unescape(const std::string& value, std::string* out) {
  if (value == "~") {
    *out = "";
    return true;
  }
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '%') {
      result += value[i];
      continue;
    }
    if (i + 2 >= value.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    const int hi = digit(value[i + 1]);
    const int lo = digit(value[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = result;
  return true;
}
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    if (end == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start <= line.size()) {
    const std::size_t end = line.find(' ', start);
    if (end == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  return fields;
}
inline bool field_value(const std::vector<std::string>& fields,
                        std::size_t index, const char* key,
                        std::string* value) {
  if (index >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[index].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[index].substr(prefix.size());
  return true;
}
inline bool parse_u64(const std::string& text,
                      std::uint64_t* value) {
  if (text.empty() || text.size() > 18) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    result = result * 10 + static_cast<std::uint64_t>(c - '0');
  }
  *value = result;
  return true;
}
inline bool parse_i64(const std::string& text,
                      std::int64_t* value) {
  if (text.empty()) return false;
  const bool negative = text[0] == '-';
  std::uint64_t magnitude = 0;
  if (!parse_u64(text.substr(negative ? 1 : 0), &magnitude) ||
      magnitude > 0x7fffffffffffffffull)
    return false;
  *value = negative ? -static_cast<std::int64_t>(magnitude)
                    : static_cast<std::int64_t>(magnitude);
  return true;
}
inline bool parse_bool(const std::string& text, bool* value) {
  if (text == "0") { *value = false; return true; }
  if (text == "1") { *value = true; return true; }
  return false;
}
inline const char* bool_text(bool value) {
  return value ? "1" : "0";
}
inline bool license_from(const std::string& name,
                         AssetLicense* out) {
  if (name == "unknown") *out = AssetLicense::Unknown;
  else if (name == "private_only")
    *out = AssetLicense::PrivateOnly;
  else if (name == "cc0") *out = AssetLicense::Cc0;
  else if (name == "cc_by") *out = AssetLicense::CcBy;
  else if (name == "cc_by_sa") *out = AssetLicense::CcBySa;
  else if (name == "custom") *out = AssetLicense::Custom;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool imported = false;
  bool files_public = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(const CharacterPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "character72-panel v1\n";
  out += "imported=false\n";
  out += "files_public=false\n";
  out += "assets count=" + std::to_string(panel.assets.size()) +
         "\n";
  for (const CharacterAsset& asset : panel.assets) {
    out += "asset asset_id=" + detail::escape(asset.asset_id) +
           " height_cm=" + std::to_string(asset.height_cm) +
           " private_likeness=" +
           detail::bool_text(asset.private_likeness) +
           " imported=" + detail::bool_text(asset.imported) +
           " file_public=" + detail::bool_text(asset.file_public) +
           "\n";
    out += "profile display_name_id=" +
           detail::escape(asset.profile.display_name_id) +
           " role_id=" + detail::escape(asset.profile.role_id) +
           " location_id=" +
           detail::escape(asset.profile.location_id) + "\n";
    out += "vrm version_major=" +
           std::to_string(asset.vrm.version_major) +
           " version_minor=" +
           std::to_string(asset.vrm.version_minor) +
           " bone_count=" + std::to_string(asset.vrm.bone_count) +
           " material_count=" +
           std::to_string(asset.vrm.material_count) +
           " texture_count=" +
           std::to_string(asset.vrm.texture_count) +
           " polygon_count=" +
           std::to_string(asset.vrm.polygon_count) +
           " vertex_count=" +
           std::to_string(asset.vrm.vertex_count) +
           " file_bytes=" + std::to_string(asset.vrm.file_bytes) +
           " sha256_hex=" + detail::escape(asset.vrm.sha256_hex) +
           "\n";
    out += "terms license=" +
           std::string(license_name(asset.terms.license)) +
           " license_id=" + detail::escape(asset.terms.license_id) +
           " author_id=" + detail::escape(asset.terms.author_id) +
           " commercial_use=" +
           detail::bool_text(asset.terms.commercial_use) +
           " redistribution=" +
           detail::bool_text(asset.terms.redistribution) +
           " modification=" +
           detail::bool_text(asset.terms.modification) +
           " attribution_required=" +
           detail::bool_text(asset.terms.attribution_required) +
           " public_distribution=" +
           detail::bool_text(asset.terms.public_distribution) +
           "\n";
  }
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     CharacterPanel* panel) {
  const std::vector<std::string> lines = detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("CharacterDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  const auto next_fields =
      [&lines, &cursor](const char* tag, std::size_t field_count,
                        std::vector<std::string>* fields) {
        if (cursor >= lines.size()) return false;
        *fields = detail::split_fields(lines[cursor]);
        if (fields->size() != field_count + 1 ||
            (*fields)[0] != tag)
          return false;
        ++cursor;
        return true;
      };
  if (lines.size() < 3 || lines[0] != "character72-panel v1")
    return "CharacterDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "imported=false")
    return "CharacterDeserializeInvalid:line=2:reason="
           "imported_not_false";
  if (lines[2] != "files_public=false")
    return "CharacterDeserializeInvalid:line=3:reason="
           "files_public_not_false";
  cursor = 3;
  CharacterPanel next;
  next.assets.clear();
  std::vector<std::string> fields;
  std::string value;
  std::int64_t i64 = 0;
  std::uint64_t u64 = 0;
  const auto bool_field = [&fields, &value](std::size_t index,
                                            const char* key,
                                            bool* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::parse_bool(value, out);
  };
  const auto int_field = [&fields, &value, &i64](
                             std::size_t index, const char* key,
                             int* out) {
    if (!detail::field_value(fields, index, key, &value) ||
        !detail::parse_i64(value, &i64) || i64 < -2147483648ll ||
        i64 > 2147483647ll)
      return false;
    *out = static_cast<int>(i64);
    return true;
  };
  const auto i64_field = [&fields, &value, &i64](
                             std::size_t index, const char* key,
                             std::int64_t* out) {
    if (!detail::field_value(fields, index, key, &value) ||
        !detail::parse_i64(value, &i64))
      return false;
    *out = i64;
    return true;
  };
  const auto text_field = [&fields, &value](std::size_t index,
                                            const char* key,
                                            std::string* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::unescape(value, out);
  };
  std::size_t asset_count = 0;
  if (!next_fields("assets", 1, &fields) ||
      !detail::field_value(fields, 1, "count", &value) ||
      !detail::parse_u64(value, &u64) || u64 > 100000)
    return fail("assets_line");
  asset_count = static_cast<std::size_t>(u64);
  for (std::size_t i = 0; i < asset_count; ++i) {
    CharacterAsset asset;
    if (!next_fields("asset", 5, &fields) ||
        !text_field(1, "asset_id", &asset.asset_id) ||
        !int_field(2, "height_cm", &asset.height_cm) ||
        !bool_field(3, "private_likeness",
                    &asset.private_likeness) ||
        !bool_field(4, "imported", &asset.imported) ||
        !bool_field(5, "file_public", &asset.file_public))
      return fail("asset_line");
    if (!next_fields("profile", 3, &fields) ||
        !text_field(1, "display_name_id",
                    &asset.profile.display_name_id) ||
        !text_field(2, "role_id", &asset.profile.role_id) ||
        !text_field(3, "location_id", &asset.profile.location_id))
      return fail("profile_line");
    if (!next_fields("vrm", 9, &fields) ||
        !int_field(1, "version_major", &asset.vrm.version_major) ||
        !int_field(2, "version_minor", &asset.vrm.version_minor) ||
        !int_field(3, "bone_count", &asset.vrm.bone_count) ||
        !int_field(4, "material_count",
                   &asset.vrm.material_count) ||
        !int_field(5, "texture_count", &asset.vrm.texture_count) ||
        !i64_field(6, "polygon_count", &asset.vrm.polygon_count) ||
        !i64_field(7, "vertex_count", &asset.vrm.vertex_count) ||
        !i64_field(8, "file_bytes", &asset.vrm.file_bytes) ||
        !text_field(9, "sha256_hex", &asset.vrm.sha256_hex))
      return fail("vrm_line");
    if (!next_fields("terms", 8, &fields) ||
        !detail::field_value(fields, 1, "license", &value) ||
        !detail::license_from(value, &asset.terms.license) ||
        !text_field(2, "license_id", &asset.terms.license_id) ||
        !text_field(3, "author_id", &asset.terms.author_id) ||
        !bool_field(4, "commercial_use",
                    &asset.terms.commercial_use) ||
        !bool_field(5, "redistribution",
                    &asset.terms.redistribution) ||
        !bool_field(6, "modification",
                    &asset.terms.modification) ||
        !bool_field(7, "attribution_required",
                    &asset.terms.attribution_required) ||
        !bool_field(8, "public_distribution",
                    &asset.terms.public_distribution))
      return fail("terms_line");
    next.assets.push_back(asset);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::character72
