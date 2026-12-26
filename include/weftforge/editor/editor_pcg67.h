#pragma once

// Shuttleforge editor step 17 (sixty-seventh cut,
// 2026-12-26): PCG / procedural scatter panel,
// data layer. Scatter rules name an asset, a kind
// with its own density cap, a density per square
// metre, a minimum spacing the density must be
// packable under, scale and slope ranges and a
// weight; exclusion zones (circle or box, with the
// other shape's fields required to stay zero) keep
// instances out of authored areas. The panel seed
// drives a deterministic scatter preview: the same
// panel always previews the same candidate points,
// the same exclusion and spacing rejections and
// the same accepted count, and a preview over the
// instance cap is refused by name with the full
// count, never truncated to fit. Every field is
// range-checked and cross-field contradictions are
// refused by name (a zero seed, density over the
// kind cap, density unpackable at the authored
// spacing, an inverted scale or slope range, a
// circle zone carrying box extents, a zone centred
// outside the scatter area, an enabled rule with
// zero weight). Edits are transactional: a refused
// edit leaves the panel untouched. Serialisation
// is deterministic (fixed field order, exact float
// round-trip) and deserialise is strict and
// transactional.
//
// Caliber, in plain fields: generated=false
// everywhere. The preview counts points only; it
// spawns no instance, writes no asset and touches
// no scene, and generate is refused by name.
// Header-only; real-window panel rendering and
// real PCG generation NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace wf::editor::pcg67 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealPcgGenerationVerified = false;
inline constexpr std::size_t kMaxRules = 256;
inline constexpr std::size_t kMaxExclusionZones = 512;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr float kMaxAreaM = 10000.0f;
inline constexpr float kMaxDensityPerM2 = 10.0f;
inline constexpr float kMaxSpacingM = 100.0f;
inline constexpr float kMaxScale = 10.0f;
inline constexpr std::uint64_t kMaxInstancesCap = 1000000ull;
// Bound on preview work: a panel asking for more
// candidates than this is refused by name rather
// than previewed partially.
inline constexpr std::uint64_t kMaxPreviewCandidates =
    2000000ull;

enum class RuleKind { Scatter, Cluster, Path };

inline const char* rule_kind_name(RuleKind kind) {
  switch (kind) {
    case RuleKind::Scatter: return "scatter";
    case RuleKind::Cluster: return "cluster";
    case RuleKind::Path: return "path";
  }
  return "unknown";
}

// Per-kind density authoring caps, instances per
// square metre. A path rule authored denser than
// its cap is a kind typo, refused rather than
// scattered as authored.
inline float density_cap_per_m2(RuleKind kind) {
  switch (kind) {
    case RuleKind::Scatter: return 10.0f;
    case RuleKind::Cluster: return 2.0f;
    case RuleKind::Path: return 0.5f;
  }
  return 0.0f;
}

enum class ZoneShape { Circle, Box };

inline const char* zone_shape_name(ZoneShape shape) {
  switch (shape) {
    case ZoneShape::Circle: return "circle";
    case ZoneShape::Box: return "box";
  }
  return "unknown";
}

struct PcgSettings {
  // Preview seed; zero is refused so an unset seed
  // is never mistaken for an authored one.
  std::uint64_t seed = 1;
  // Scatter area centred on the origin, metres.
  float area_width_m = 100.0f;
  float area_depth_m = 100.0f;
  // Instance budget for the whole preview.
  std::uint64_t max_instances = 10000;
  bool operator==(const PcgSettings& o) const {
    return seed == o.seed && area_width_m == o.area_width_m &&
           area_depth_m == o.area_depth_m &&
           max_instances == o.max_instances;
  }
};

inline double area_m2(const PcgSettings& settings) {
  return static_cast<double>(settings.area_width_m) *
         static_cast<double>(settings.area_depth_m);
}

struct Rule {
  std::string id;
  std::string asset_id;
  RuleKind kind = RuleKind::Scatter;
  float density_per_m2 = 0.01f;
  // Accepted points of one rule stay at least this
  // far apart in the preview.
  float min_spacing_m = 2.0f;
  float scale_min = 0.8f;
  float scale_max = 1.2f;
  float slope_min_deg = 0.0f;
  float slope_max_deg = 45.0f;
  // Relative share in (0, 1]; enabled needs > 0.
  float weight = 1.0f;
  bool enabled = true;
  bool operator==(const Rule& o) const {
    return id == o.id && asset_id == o.asset_id &&
           kind == o.kind &&
           density_per_m2 == o.density_per_m2 &&
           min_spacing_m == o.min_spacing_m &&
           scale_min == o.scale_min && scale_max == o.scale_max &&
           slope_min_deg == o.slope_min_deg &&
           slope_max_deg == o.slope_max_deg &&
           weight == o.weight && enabled == o.enabled;
  }
};

struct ExclusionZone {
  std::string id;
  ZoneShape shape = ZoneShape::Circle;
  float center_x_m = 0.0f;
  float center_z_m = 0.0f;
  // Circle only; must stay zero for a box.
  float radius_m = 5.0f;
  // Box only; must stay zero for a circle.
  float half_width_m = 0.0f;
  float half_depth_m = 0.0f;
  bool operator==(const ExclusionZone& o) const {
    return id == o.id && shape == o.shape &&
           center_x_m == o.center_x_m &&
           center_z_m == o.center_z_m &&
           radius_m == o.radius_m &&
           half_width_m == o.half_width_m &&
           half_depth_m == o.half_depth_m;
  }
};

struct PcgPanel {
  PcgSettings settings;
  std::vector<Rule> rules;
  std::vector<ExclusionZone> exclusion_zones;
  // Plain caliber: authoring data and preview
  // counts only, never generated by this layer.
  bool generated = false;
  const Rule* find_rule(const std::string& id) const {
    for (const Rule& entry : rules)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  const ExclusionZone* find_exclusion_zone(
      const std::string& id) const {
    for (const ExclusionZone& entry : exclusion_zones)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const PcgPanel& o) const {
    return settings == o.settings && rules == o.rules &&
           exclusion_zones == o.exclusion_zones &&
           generated == o.generated;
  }
};

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline std::string fmt(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g",
                static_cast<double>(value));
  return buf;
}
inline std::string range_error(const std::string& where,
                               const char* name, float value,
                               float lo, float hi,
                               bool exclusive_lo = false) {
  const bool bad =
      !std::isfinite(value) ||
      (exclusive_lo ? value <= lo : value < lo) || value > hi;
  if (!bad) return "";
  return std::string("PcgFieldOutOfRange:") + where + ":" +
         name + "=" + fmt(value) + ":range=" + fmt(lo) + ".." +
         fmt(hi) + (exclusive_lo ? ":exclusive_low=true" : "");
}
// SplitMix64 finaliser: the whole preview point
// stream derives from the panel seed through this,
// so previews are bit-stable across runs.
inline std::uint64_t mix64(std::uint64_t x) {
  x += 0x9e3779b97f4a7c15ull;
  x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
  x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
  return x ^ (x >> 31);
}
inline double unit_from(std::uint64_t bits) {
  // Top 53 bits into [0, 1).
  return static_cast<double>(bits >> 11) *
         (1.0 / 9007199254740992.0);
}
}  // namespace detail

inline std::string validate_settings(
    const PcgSettings& settings) {
  if (settings.seed == 0)
    return "PcgSeedZero:settings:seed=0"
           ":expected=nonzero_authored_seed";
  if (settings.seed > 999999999999999999ull)
    return "PcgSeedOverCap:settings:seed=" +
           std::to_string(settings.seed) +
           ":max=999999999999999999";
  std::string err;
  if (!(err = detail::range_error("settings", "area_width_m",
                                  settings.area_width_m, 0.0f,
                                  kMaxAreaM, true))
           .empty())
    return err;
  if (!(err = detail::range_error("settings", "area_depth_m",
                                  settings.area_depth_m, 0.0f,
                                  kMaxAreaM, true))
           .empty())
    return err;
  if (settings.max_instances < 1 ||
      settings.max_instances > kMaxInstancesCap)
    return "PcgFieldOutOfRange:settings:max_instances=" +
           std::to_string(settings.max_instances) + ":range=1.." +
           std::to_string(kMaxInstancesCap);
  return "";
}

// Candidates one rule asks for over the panel
// area: density times area, rounded. Disabled
// rules ask for none.
inline std::uint64_t rule_candidates(const PcgPanel& panel,
                                     const Rule& rule) {
  if (!rule.enabled) return 0;
  const double wanted =
      static_cast<double>(rule.density_per_m2) *
      area_m2(panel.settings);
  if (!(wanted > 0.0)) return 0;
  return static_cast<std::uint64_t>(std::llround(wanted));
}

inline std::string validate_rule(const Rule& rule) {
  if (!detail::valid_id(rule.id))
    return "PcgRuleIdInvalid:id=" + rule.id;
  const std::string where = "id=" + rule.id;
  if (!detail::valid_id(rule.asset_id))
    return "PcgRuleAssetIdInvalid:" + where +
           ":asset_id=" + rule.asset_id;
  std::string err;
  if (!(err = detail::range_error(where, "density_per_m2",
                                  rule.density_per_m2, 0.0f,
                                  kMaxDensityPerM2, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "min_spacing_m",
                                  rule.min_spacing_m, 0.0f,
                                  kMaxSpacingM, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "scale_min",
                                  rule.scale_min, 0.0f,
                                  kMaxScale, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "scale_max",
                                  rule.scale_max, 0.0f,
                                  kMaxScale, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "slope_min_deg",
                                  rule.slope_min_deg, 0.0f,
                                  90.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "slope_max_deg",
                                  rule.slope_max_deg, 0.0f,
                                  90.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "weight", rule.weight,
                                  0.0f, 1.0f))
           .empty())
    return err;
  const float cap = density_cap_per_m2(rule.kind);
  if (rule.density_per_m2 > cap)
    return "PcgDensityOverKindCap:" + where + ":kind=" +
           rule_kind_name(rule.kind) + ":density_per_m2=" +
           detail::fmt(rule.density_per_m2) + ":cap_per_m2=" +
           detail::fmt(cap);
  // Square packing bound: at spacing s at most
  // 1/s^2 points per square metre can honour the
  // spacing, so a denser rule can never preview
  // as authored.
  const double packable =
      1.0 / (static_cast<double>(rule.min_spacing_m) *
             static_cast<double>(rule.min_spacing_m));
  if (static_cast<double>(rule.density_per_m2) > packable)
    return "PcgDensityExceedsSpacingCapacity:" + where +
           ":density_per_m2=" +
           detail::fmt(rule.density_per_m2) +
           ":min_spacing_m=" +
           detail::fmt(rule.min_spacing_m) +
           ":packable_per_m2=" +
           detail::fmt(static_cast<float>(packable));
  if (rule.scale_min > rule.scale_max)
    return "PcgScaleRangeInverted:" + where + ":scale_min=" +
           detail::fmt(rule.scale_min) + ":scale_max=" +
           detail::fmt(rule.scale_max);
  if (rule.slope_min_deg > rule.slope_max_deg)
    return "PcgSlopeRangeInverted:" + where +
           ":slope_min_deg=" +
           detail::fmt(rule.slope_min_deg) +
           ":slope_max_deg=" +
           detail::fmt(rule.slope_max_deg);
  if (rule.enabled && rule.weight == 0.0f)
    return "PcgRuleEnabledWithZeroWeight:" + where +
           ":enabled=true:weight=0";
  return "";
}

inline std::string validate_exclusion_zone(
    const ExclusionZone& zone) {
  if (!detail::valid_id(zone.id))
    return "PcgExclusionZoneIdInvalid:id=" + zone.id;
  const std::string where = "id=" + zone.id;
  std::string err;
  if (!(err = detail::range_error(where, "center_x_m",
                                  zone.center_x_m, -kMaxAreaM,
                                  kMaxAreaM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "center_z_m",
                                  zone.center_z_m, -kMaxAreaM,
                                  kMaxAreaM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "radius_m",
                                  zone.radius_m, 0.0f, kMaxAreaM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "half_width_m",
                                  zone.half_width_m, 0.0f,
                                  kMaxAreaM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "half_depth_m",
                                  zone.half_depth_m, 0.0f,
                                  kMaxAreaM))
           .empty())
    return err;
  if (zone.shape == ZoneShape::Circle &&
      (zone.radius_m <= 0.0f || zone.half_width_m != 0.0f ||
       zone.half_depth_m != 0.0f))
    return "PcgExclusionShapeFieldsMismatch:" + where +
           ":shape=circle:radius_m=" +
           detail::fmt(zone.radius_m) + ":half_width_m=" +
           detail::fmt(zone.half_width_m) + ":half_depth_m=" +
           detail::fmt(zone.half_depth_m) +
           ":expected=radius_positive_extents_zero";
  if (zone.shape == ZoneShape::Box &&
      (zone.radius_m != 0.0f || zone.half_width_m <= 0.0f ||
       zone.half_depth_m <= 0.0f))
    return "PcgExclusionShapeFieldsMismatch:" + where +
           ":shape=box:radius_m=" +
           detail::fmt(zone.radius_m) + ":half_width_m=" +
           detail::fmt(zone.half_width_m) + ":half_depth_m=" +
           detail::fmt(zone.half_depth_m) +
           ":expected=radius_zero_extents_positive";
  return "";
}

inline bool point_excluded(const PcgPanel& panel, double x_m,
                           double z_m) {
  for (const ExclusionZone& zone : panel.exclusion_zones) {
    const double dx = x_m - zone.center_x_m;
    const double dz = z_m - zone.center_z_m;
    if (zone.shape == ZoneShape::Circle) {
      const double r = zone.radius_m;
      if (dx * dx + dz * dz <= r * r) return true;
    } else if (std::fabs(dx) <= zone.half_width_m &&
               std::fabs(dz) <= zone.half_depth_m) {
      return true;
    }
  }
  return false;
}

// Whole-panel validation: settings, every rule
// and exclusion zone, duplicate ids, duplicate
// enabled asset rules and zones centred inside
// the scatter area.
inline std::string validate_panel(const PcgPanel& panel) {
  if (panel.generated)
    return "PcgGeneratedInDataLayer:generated=true"
           ":expected=false";
  std::string err = validate_settings(panel.settings);
  if (!err.empty()) return err;
  if (panel.rules.size() > kMaxRules)
    return "PcgRuleCountInvalid:count=" +
           std::to_string(panel.rules.size()) + ":max=" +
           std::to_string(kMaxRules);
  if (panel.exclusion_zones.size() > kMaxExclusionZones)
    return "PcgExclusionZoneCountInvalid:count=" +
           std::to_string(panel.exclusion_zones.size()) +
           ":max=" + std::to_string(kMaxExclusionZones);
  for (std::size_t i = 0; i < panel.rules.size(); ++i) {
    err = validate_rule(panel.rules[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.rules.size(); ++j) {
      if (panel.rules[j].id == panel.rules[i].id)
        return "PcgRuleIdDuplicate:id=" + panel.rules[i].id;
      if (panel.rules[i].enabled && panel.rules[j].enabled &&
          panel.rules[j].asset_id == panel.rules[i].asset_id &&
          panel.rules[j].kind == panel.rules[i].kind)
        return "PcgRuleDuplicateAssetKind:id=" +
               panel.rules[i].id + ":other_id=" +
               panel.rules[j].id + ":asset_id=" +
               panel.rules[i].asset_id + ":kind=" +
               rule_kind_name(panel.rules[i].kind);
    }
  }
  for (std::size_t i = 0; i < panel.exclusion_zones.size();
       ++i) {
    const ExclusionZone& zone = panel.exclusion_zones[i];
    err = validate_exclusion_zone(zone);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1;
         j < panel.exclusion_zones.size(); ++j)
      if (panel.exclusion_zones[j].id == zone.id)
        return "PcgExclusionZoneIdDuplicate:id=" + zone.id;
    if (std::fabs(zone.center_x_m) >
            panel.settings.area_width_m * 0.5f ||
        std::fabs(zone.center_z_m) >
            panel.settings.area_depth_m * 0.5f)
      return "PcgExclusionZoneOutsideArea:id=" + zone.id +
             ":center_x_m=" + detail::fmt(zone.center_x_m) +
             ":center_z_m=" + detail::fmt(zone.center_z_m) +
             ":area_width_m=" +
             detail::fmt(panel.settings.area_width_m) +
             ":area_depth_m=" +
             detail::fmt(panel.settings.area_depth_m);
  }
  return "";
}

struct RulePreview {
  std::string rule_id;
  std::uint64_t candidates = 0;
  std::uint64_t accepted = 0;
  std::uint64_t excluded = 0;
  std::uint64_t spacing_rejected = 0;
  bool operator==(const RulePreview& o) const {
    return rule_id == o.rule_id && candidates == o.candidates &&
           accepted == o.accepted && excluded == o.excluded &&
           spacing_rejected == o.spacing_rejected;
  }
};

struct PreviewResult {
  std::string error;
  std::vector<RulePreview> rules;
  std::uint64_t total_candidates = 0;
  std::uint64_t total_instances = 0;
  std::uint64_t seed = 0;
  // Preview counts only: no instance is generated,
  // and an over-cap preview is refused by name
  // with the full count, never truncated to fit.
  bool generated = false;
  bool ok() const { return error.empty(); }
};

// Deterministic scatter preview. Each enabled
// rule asks for round(density * area) candidates
// placed by a seed-derived point stream over the
// area; candidates inside an exclusion zone or
// closer than the rule spacing to an accepted
// point of the same rule are rejected and counted
// separately. Same panel, same counts, every run.
inline PreviewResult preview_scatter(const PcgPanel& panel) {
  PreviewResult result;
  result.seed = panel.settings.seed;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  for (const Rule& rule : panel.rules)
    result.total_candidates += rule_candidates(panel, rule);
  if (result.total_candidates > kMaxPreviewCandidates) {
    result.error =
        "PcgPreviewOverCandidateCap:total_candidates=" +
        std::to_string(result.total_candidates) + ":max=" +
        std::to_string(kMaxPreviewCandidates) +
        ":truncated=false";
    return result;
  }
  const double width = panel.settings.area_width_m;
  const double depth = panel.settings.area_depth_m;
  for (std::size_t r = 0; r < panel.rules.size(); ++r) {
    const Rule& rule = panel.rules[r];
    RulePreview preview;
    preview.rule_id = rule.id;
    preview.candidates = rule_candidates(panel, rule);
    std::vector<std::pair<double, double>> accepted;
    accepted.reserve(
        static_cast<std::size_t>(preview.candidates));
    const std::uint64_t rule_seed = detail::mix64(
        panel.settings.seed ^
        (0x2545f4914f6cdd1dull *
         static_cast<std::uint64_t>(r + 1)));
    const double spacing2 =
        static_cast<double>(rule.min_spacing_m) *
        static_cast<double>(rule.min_spacing_m);
    for (std::uint64_t i = 0; i < preview.candidates; ++i) {
      const std::uint64_t bits_x =
          detail::mix64(rule_seed + 2 * i);
      const std::uint64_t bits_z =
          detail::mix64(rule_seed + 2 * i + 1);
      const double x_m =
          (detail::unit_from(bits_x) - 0.5) * width;
      const double z_m =
          (detail::unit_from(bits_z) - 0.5) * depth;
      if (point_excluded(panel, x_m, z_m)) {
        ++preview.excluded;
        continue;
      }
      bool too_close = false;
      for (const std::pair<double, double>& point : accepted) {
        const double dx = x_m - point.first;
        const double dz = z_m - point.second;
        if (dx * dx + dz * dz < spacing2) {
          too_close = true;
          break;
        }
      }
      if (too_close) {
        ++preview.spacing_rejected;
        continue;
      }
      accepted.emplace_back(x_m, z_m);
      ++preview.accepted;
    }
    result.total_instances += preview.accepted;
    result.rules.push_back(preview);
  }
  if (result.total_instances > panel.settings.max_instances)
    result.error =
        "PcgPreviewOverInstanceCap:total_instances=" +
        std::to_string(result.total_instances) +
        ":max_instances=" +
        std::to_string(panel.settings.max_instances) +
        ":truncated=false";
  return result;
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_settings(PcgPanel* panel,
                                const PcgSettings& s) {
  PcgPanel next = *panel;
  next.settings = s;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_rule(PcgPanel* panel, const Rule& rule) {
  PcgPanel next = *panel;
  next.rules.push_back(rule);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_rule(PcgPanel* panel,
                               const Rule& rule) {
  PcgPanel next = *panel;
  bool found = false;
  for (Rule& entry : next.rules)
    if (entry.id == rule.id) {
      entry = rule;
      found = true;
    }
  if (!found) return "PcgRuleUnknown:id=" + rule.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_rule(PcgPanel* panel,
                               const std::string& id) {
  if (panel->find_rule(id) == nullptr)
    return "PcgRuleUnknown:id=" + id;
  PcgPanel next = *panel;
  std::vector<Rule> kept;
  for (const Rule& entry : next.rules)
    if (entry.id != id) kept.push_back(entry);
  next.rules = kept;
  *panel = next;
  return "";
}
inline std::string add_exclusion_zone(
    PcgPanel* panel, const ExclusionZone& zone) {
  PcgPanel next = *panel;
  next.exclusion_zones.push_back(zone);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_exclusion_zone(
    PcgPanel* panel, const ExclusionZone& zone) {
  PcgPanel next = *panel;
  bool found = false;
  for (ExclusionZone& entry : next.exclusion_zones)
    if (entry.id == zone.id) {
      entry = zone;
      found = true;
    }
  if (!found) return "PcgExclusionZoneUnknown:id=" + zone.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_exclusion_zone(PcgPanel* panel,
                                         const std::string& id) {
  if (panel->find_exclusion_zone(id) == nullptr)
    return "PcgExclusionZoneUnknown:id=" + id;
  PcgPanel next = *panel;
  std::vector<ExclusionZone> kept;
  for (const ExclusionZone& entry : next.exclusion_zones)
    if (entry.id != id) kept.push_back(entry);
  next.exclusion_zones = kept;
  *panel = next;
  return "";
}

struct PcgReport {
  std::string error;
  std::size_t rule_count = 0;
  std::size_t enabled_rule_count = 0;
  std::size_t exclusion_zone_count = 0;
  std::uint64_t seed = 0;
  std::uint64_t total_candidates = 0;
  std::uint64_t max_instances = 0;
  // Report only: nothing is generated.
  bool generated = false;
  bool ok() const { return error.empty(); }
};

inline PcgReport report_pcg(const PcgPanel& panel) {
  PcgReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.rule_count = panel.rules.size();
  report.exclusion_zone_count = panel.exclusion_zones.size();
  report.seed = panel.settings.seed;
  report.max_instances = panel.settings.max_instances;
  for (const Rule& rule : panel.rules) {
    if (rule.enabled) ++report.enabled_rule_count;
    report.total_candidates += rule_candidates(panel, rule);
  }
  return report;
}

// Generating instances is outside the data layer
// and is refused by name; preview_scatter counts
// only.
inline std::string generate(const PcgPanel& panel) {
  return "PcgGenerateRefused:generated=" +
         std::string(panel.generated ? "true" : "false") +
         ":rules=" + std::to_string(panel.rules.size()) +
         ":exclusion_zones=" +
         std::to_string(panel.exclusion_zones.size()) +
         ":seed=" + std::to_string(panel.settings.seed) +
         ":real_pcg_generation=NOT_VERIFIED";
}

inline std::string describe_panel(const PcgPanel& panel) {
  std::size_t enabled = 0;
  for (const Rule& rule : panel.rules)
    if (rule.enabled) ++enabled;
  return "PcgPanel rules=" +
         std::to_string(panel.rules.size()) +
         " enabled=" + std::to_string(enabled) +
         " exclusion_zones=" +
         std::to_string(panel.exclusion_zones.size()) +
         " seed=" + std::to_string(panel.settings.seed) +
         " max_instances=" +
         std::to_string(panel.settings.max_instances) +
         " generated=false"
         " real_window=NOT_VERIFIED"
         " real_pcg_generation=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, strings
// percent-escaped (empty string is "~", a literal
// '~' escapes to %7E), floats with %.9g so a float
// round-trips exactly. Same panel always serializes
// to the same bytes; deserialize is strict about
// structure and transactional on the target panel.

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
inline bool unescape(const std::string& value,
                     std::string* out) {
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
inline bool parse_f32(const std::string& text, float* value) {
  if (text.empty()) return false;
  errno = 0;
  char* end = nullptr;
  const float parsed = std::strtof(text.c_str(), &end);
  if (errno != 0 || end == text.c_str() ||
      *end != '\0' || !std::isfinite(parsed))
    return false;
  *value = parsed;
  return true;
}
inline std::string fmt_f32(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.9g",
                static_cast<double>(value == 0.0f ? 0.0f
                                                   : value));
  return buf;
}
inline bool parse_bool(const std::string& text, bool* value) {
  if (text == "0") { *value = false; return true; }
  if (text == "1") { *value = true; return true; }
  return false;
}
inline const char* bool_text(bool value) {
  return value ? "1" : "0";
}
}  // namespace detail

namespace detail {
inline bool rule_kind_from(const std::string& name,
                           RuleKind* kind) {
  if (name == "scatter") *kind = RuleKind::Scatter;
  else if (name == "cluster") *kind = RuleKind::Cluster;
  else if (name == "path") *kind = RuleKind::Path;
  else return false;
  return true;
}
inline bool zone_shape_from(const std::string& name,
                            ZoneShape* shape) {
  if (name == "circle") *shape = ZoneShape::Circle;
  else if (name == "box") *shape = ZoneShape::Box;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool generated = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(const PcgPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  const PcgSettings& s = panel.settings;
  std::string& out = result.text;
  out += "pcg67-panel v1\n";
  out += "generated=false\n";
  out += "settings seed=" + std::to_string(s.seed) +
         " area_width_m=" + detail::fmt_f32(s.area_width_m) +
         " area_depth_m=" + detail::fmt_f32(s.area_depth_m) +
         " max_instances=" + std::to_string(s.max_instances) +
         "\n";
  out += "rules=" + std::to_string(panel.rules.size()) + "\n";
  for (const Rule& rule : panel.rules)
    out += "rule id=" + detail::escape(rule.id) +
           " asset=" + detail::escape(rule.asset_id) +
           " kind=" + rule_kind_name(rule.kind) +
           " density_per_m2=" +
           detail::fmt_f32(rule.density_per_m2) +
           " min_spacing_m=" +
           detail::fmt_f32(rule.min_spacing_m) +
           " scale_min=" + detail::fmt_f32(rule.scale_min) +
           " scale_max=" + detail::fmt_f32(rule.scale_max) +
           " slope_min_deg=" +
           detail::fmt_f32(rule.slope_min_deg) +
           " slope_max_deg=" +
           detail::fmt_f32(rule.slope_max_deg) +
           " weight=" + detail::fmt_f32(rule.weight) +
           " enabled=" + detail::bool_text(rule.enabled) + "\n";
  out += "exclusion_zones=" +
         std::to_string(panel.exclusion_zones.size()) + "\n";
  for (const ExclusionZone& zone : panel.exclusion_zones)
    out += "zone id=" + detail::escape(zone.id) +
           " shape=" + zone_shape_name(zone.shape) +
           " center_x_m=" + detail::fmt_f32(zone.center_x_m) +
           " center_z_m=" + detail::fmt_f32(zone.center_z_m) +
           " radius_m=" + detail::fmt_f32(zone.radius_m) +
           " half_width_m=" +
           detail::fmt_f32(zone.half_width_m) +
           " half_depth_m=" +
           detail::fmt_f32(zone.half_depth_m) + "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     PcgPanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("PcgDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  const auto next_fields =
      [&lines, &cursor](const char* tag,
                        std::size_t field_count,
                        std::vector<std::string>* fields) {
        if (cursor >= lines.size()) return false;
        *fields = detail::split_fields(lines[cursor]);
        if (fields->size() != field_count + 1 ||
            (*fields)[0] != tag)
          return false;
        ++cursor;
        return true;
      };
  const auto count_line =
      [&lines, &cursor](const char* key, std::size_t cap,
                        std::uint64_t* count) {
        const std::string prefix = std::string(key) + "=";
        if (cursor >= lines.size() ||
            lines[cursor].compare(0, prefix.size(), prefix) !=
                0 ||
            !detail::parse_u64(
                lines[cursor].substr(prefix.size()), count) ||
            *count > cap)
          return false;
        ++cursor;
        return true;
      };
  if (lines.size() < 2 || lines[0] != "pcg67-panel v1")
    return "PcgDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "generated=false")
    return "PcgDeserializeInvalid:line=2:reason="
           "generated_not_false";
  cursor = 2;
  PcgPanel next;
  std::vector<std::string> fields;
  std::string value;
  std::uint64_t count = 0;
  {
    PcgSettings& s = next.settings;
    if (!next_fields("settings", 4, &fields) ||
        !detail::field_value(fields, 1, "seed", &value) ||
        !detail::parse_u64(value, &s.seed) ||
        !detail::field_value(fields, 2, "area_width_m",
                             &value) ||
        !detail::parse_f32(value, &s.area_width_m) ||
        !detail::field_value(fields, 3, "area_depth_m",
                             &value) ||
        !detail::parse_f32(value, &s.area_depth_m) ||
        !detail::field_value(fields, 4, "max_instances",
                             &value) ||
        !detail::parse_u64(value, &s.max_instances))
      return fail("settings_line");
  }
  if (!count_line("rules", kMaxRules, &count))
    return fail("rules_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    Rule rule;
    if (!next_fields("rule", 11, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &rule.id) ||
        !detail::field_value(fields, 2, "asset", &value) ||
        !detail::unescape(value, &rule.asset_id) ||
        !detail::field_value(fields, 3, "kind", &value) ||
        !detail::rule_kind_from(value, &rule.kind) ||
        !detail::field_value(fields, 4, "density_per_m2",
                             &value) ||
        !detail::parse_f32(value, &rule.density_per_m2) ||
        !detail::field_value(fields, 5, "min_spacing_m",
                             &value) ||
        !detail::parse_f32(value, &rule.min_spacing_m) ||
        !detail::field_value(fields, 6, "scale_min", &value) ||
        !detail::parse_f32(value, &rule.scale_min) ||
        !detail::field_value(fields, 7, "scale_max", &value) ||
        !detail::parse_f32(value, &rule.scale_max) ||
        !detail::field_value(fields, 8, "slope_min_deg",
                             &value) ||
        !detail::parse_f32(value, &rule.slope_min_deg) ||
        !detail::field_value(fields, 9, "slope_max_deg",
                             &value) ||
        !detail::parse_f32(value, &rule.slope_max_deg) ||
        !detail::field_value(fields, 10, "weight", &value) ||
        !detail::parse_f32(value, &rule.weight) ||
        !detail::field_value(fields, 11, "enabled", &value) ||
        !detail::parse_bool(value, &rule.enabled))
      return fail("rule_line");
    next.rules.push_back(rule);
  }
  if (!count_line("exclusion_zones", kMaxExclusionZones, &count))
    return fail("exclusion_zones_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    ExclusionZone zone;
    if (!next_fields("zone", 7, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &zone.id) ||
        !detail::field_value(fields, 2, "shape", &value) ||
        !detail::zone_shape_from(value, &zone.shape) ||
        !detail::field_value(fields, 3, "center_x_m", &value) ||
        !detail::parse_f32(value, &zone.center_x_m) ||
        !detail::field_value(fields, 4, "center_z_m", &value) ||
        !detail::parse_f32(value, &zone.center_z_m) ||
        !detail::field_value(fields, 5, "radius_m", &value) ||
        !detail::parse_f32(value, &zone.radius_m) ||
        !detail::field_value(fields, 6, "half_width_m",
                             &value) ||
        !detail::parse_f32(value, &zone.half_width_m) ||
        !detail::field_value(fields, 7, "half_depth_m",
                             &value) ||
        !detail::parse_f32(value, &zone.half_depth_m))
      return fail("zone_line");
    next.exclusion_zones.push_back(zone);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::pcg67
