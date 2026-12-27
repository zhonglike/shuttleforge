#pragma once

// Shuttleforge editor step: skeleton skin-weight
// painting (one-hundred-forty-third cut B group,
// 2026-12-27). The character66 data layer already
// authors bones and skin vertices (at most four
// bone influences per vertex, weights normalised
// to sum one) and panels80 draw_character_skeleton
// renders them, but there was no way to paint
// weights with a brush. This cut adds that data
// layer as a section of the existing Character
// Skeleton panel (panels80 draw_character_skeleton
// over character66), below the IK chains: it is
// not a new panel, it is not registered, the panel
// registry stays 68 and the i18n table stays 114;
// the section copy is English matching the panel,
// so the CJK atlas merge (359) ripple is zero.
// editor_app.cpp is unchanged (reached through the
// existing character_skeleton dispatch; the paint
// state lives in panels80 CharacterState).
//
// Model: the paint state owns paint vertices --
// an id, an authored position in metres (the
// character66 skin vertex carries no position and
// no mesh is imported here, so positions are
// authored data, seeded on a disclosed grid by
// load_from_panel143 when a panel vertex is new)
// and one to four bone influences (bone id plus
// weight) whose weights sum to one. Bones
// themselves stay in the character66 panel: brush
// strokes, locking and vertex authoring validate
// the named bone against that panel, and a paint
// vertex whose bone was later removed from the
// panel stands as a named dangling row (value
// shown, apply refused by name), never dropped
// silently. Load copies panel skin vertices into
// the paint state (keeping known positions);
// apply writes paint influences back into the
// panel skin vertices transactionally and never
// deletes a panel vertex it does not know.
//
// Brush: one stroke paints one target bone over
// every paint vertex within the brush radius of
// the brush centre, scaled by distance falloff
// (linear / smoothstep / constant) and strength.
// Modes: add (target weight grows, unlocked
// influences renormalise), subtract (target
// weight shrinks toward zero), replace (target
// weight moves toward the replace value and lands
// on it at full strength/falloff, other unlocked
// influences scaling into the remainder) and
// smooth (target weight moves toward the mean
// target weight of the paint vertices within the
// radius of that vertex, from the pre-stroke
// snapshot; there is no mesh topology here, so
// smoothing is spatial and O(n^2) in paint
// vertices). Locked bones never change weight:
// renormalisation happens over the unlocked
// influences only, inside the budget the locked
// weights leave. After a stroke each touched
// vertex is pruned (unlocked influences below
// the prune epsilon drop out, never the last
// remaining influence), capped at four influences
// (smallest unlocked influence truncated first)
// and renormalised so the weights sum to one.
// A vertex whose unlocked weights would all reach
// zero while locked weights sum below one cannot
// renormalise without touching a locked bone, so
// it stands unchanged and is counted, not faked.
//
// Every edit is transactional: add / remove /
// move vertex, lock / unlock bone, set brush,
// normalise one vertex, load, apply and one brush
// stroke validate a candidate state whole and
// commit only on success; a named refusal
// (illegal bone / vertex / parameter, locked
// target bone, empty stroke, capacity, null)
// leaves the state byte-identical (serialize143)
// and, for apply, the panel byte-identical too.
// Serialization is strict text with a strict
// parser: malformed input is refused by name and
// the target state is untouched.
//
// Honest gaps: no real mesh import (positions are
// authored / grid-seeded, not read from a model
// file), no mesh topology for smoothing, weight
// persistence to disk or project files NOT_DONE
// (serialize143 is a canonical in-memory text
// form, not a saved format wired to files); real
// window, real click/drag and GPU rendering
// NOT_VERIFIED (headless injected ImGui IO + CPU
// rasterisation only). A3 is not authorized and
// no AiPolicy is widened here. Header-only; needs
// the vendored ImGui include path for the section
// render.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_character66.h"

namespace wf::editor::skinweight143 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInCharacterSkeleton = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kMeshImportDone = false;
inline constexpr std::size_t kAppPanelCount143 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
// Same caps as character66 so apply can never
// overflow the panel it writes into.
inline constexpr std::size_t kMaxPaintVertices143 = 8192;
inline constexpr std::size_t kMaxInfluences143 = 4;
inline constexpr std::size_t kMaxIdLen143 = 64;
inline constexpr double kMaxPositionM143 = 100.0;
inline constexpr double kMaxRadiusM143 = 10.0;
inline constexpr double kMaxPruneEpsilon143 = 0.05;
inline constexpr double kWeightSumTolerance143 = 1e-6;

enum class BrushMode143 { Add, Subtract, Smooth, Replace };
enum class Falloff143 { Linear, Smoothstep, Constant };

inline const char* brush_mode_name143(BrushMode143 mode) {
  switch (mode) {
    case BrushMode143::Add: return "add";
    case BrushMode143::Subtract: return "subtract";
    case BrushMode143::Smooth: return "smooth";
    case BrushMode143::Replace: return "replace";
  }
  return "unknown";
}

inline const char* falloff_name143(Falloff143 falloff) {
  switch (falloff) {
    case Falloff143::Linear: return "linear";
    case Falloff143::Smoothstep: return "smoothstep";
    case Falloff143::Constant: return "constant";
  }
  return "unknown";
}

namespace detail {
inline std::string err143(const char* name,
                          const std::string& detail) {
  std::string out = "SkinWeight143";
  out += name;
  if (!detail.empty()) out += ":" + detail;
  return out;
}
inline std::string num143(double value) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.17g", value);
  return buffer;
}
inline bool id_ok143(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLen143) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline bool finite_in143(double value, double lo, double hi) {
  return std::isfinite(value) && value >= lo && value <= hi;
}
}  // namespace detail

// ---- State -----------------------------------------
struct Influence143 {
  std::string bone_id;
  double weight = 1.0;
  bool operator==(const Influence143& other) const {
    return bone_id == other.bone_id &&
           weight == other.weight;
  }
};

struct PaintVertex143 {
  std::string id;
  // Authored position, metres. Not imported from
  // any mesh (kMeshImportDone=false).
  double x_m = 0.0;
  double y_m = 0.0;
  double z_m = 0.0;
  std::vector<Influence143> influences;
  bool operator==(const PaintVertex143& other) const {
    return id == other.id && x_m == other.x_m &&
           y_m == other.y_m && z_m == other.z_m &&
           influences == other.influences;
  }
};

struct Brush143 {
  BrushMode143 mode = BrushMode143::Add;
  std::string bone_id;  // target bone, "" = unset
  double center_x_m = 0.0;
  double center_y_m = 0.0;
  double center_z_m = 0.0;
  double radius_m = 0.5;
  double strength = 0.5;       // [0, 1]
  Falloff143 falloff = Falloff143::Smoothstep;
  double replace_value = 1.0;  // [0, 1], replace mode
  bool operator==(const Brush143& other) const {
    return mode == other.mode && bone_id == other.bone_id &&
           center_x_m == other.center_x_m &&
           center_y_m == other.center_y_m &&
           center_z_m == other.center_z_m &&
           radius_m == other.radius_m &&
           strength == other.strength &&
           falloff == other.falloff &&
           replace_value == other.replace_value;
  }
};

struct State143 {
  std::vector<PaintVertex143> vertices;
  std::vector<std::string> locked_bones;
  Brush143 brush;
  // Unlocked influences below this weight are
  // pruned after a stroke / normalise.
  double prune_epsilon = 0.0001;
  // Section UI selection (not part of the paint
  // identity; serialize143 excludes it).
  std::string ui_bone;
  std::string last_error;
  std::string last_status;
};

inline State143 make_default_state143() { return State143(); }

inline const PaintVertex143* find_vertex143(
    const State143& state, const std::string& id) {
  for (const PaintVertex143& vertex : state.vertices)
    if (vertex.id == id) return &vertex;
  return nullptr;
}

inline bool bone_locked143(const State143& state,
                           const std::string& bone_id) {
  for (const std::string& locked : state.locked_bones)
    if (locked == bone_id) return true;
  return false;
}

inline double weight_sum143(const PaintVertex143& vertex) {
  double sum = 0.0;
  for (const Influence143& influence : vertex.influences)
    sum += influence.weight;
  return sum;
}

inline double bone_weight143(const PaintVertex143& vertex,
                             const std::string& bone_id) {
  for (const Influence143& influence : vertex.influences)
    if (influence.bone_id == bone_id)
      return influence.weight;
  return 0.0;
}

inline std::string validate_brush143(const Brush143& brush) {
  if (!brush.bone_id.empty() &&
      !detail::id_ok143(brush.bone_id))
    return detail::err143("BrushBoneIdInvalid",
                          "bone=" + brush.bone_id);
  if (!detail::finite_in143(brush.center_x_m,
                            -kMaxPositionM143,
                            kMaxPositionM143) ||
      !detail::finite_in143(brush.center_y_m,
                            -kMaxPositionM143,
                            kMaxPositionM143) ||
      !detail::finite_in143(brush.center_z_m,
                            -kMaxPositionM143,
                            kMaxPositionM143))
    return detail::err143(
        "BrushCenterOutOfRange",
        "center=" + detail::num143(brush.center_x_m) + "," +
            detail::num143(brush.center_y_m) + "," +
            detail::num143(brush.center_z_m));
  if (!std::isfinite(brush.radius_m) ||
      brush.radius_m <= 0.0 ||
      brush.radius_m > kMaxRadiusM143)
    return detail::err143(
        "BrushRadiusOutOfRange",
        "radius=" + detail::num143(brush.radius_m) +
            " range=0.." + detail::num143(kMaxRadiusM143) +
            " exclusive_low=true");
  if (!detail::finite_in143(brush.strength, 0.0, 1.0))
    return detail::err143(
        "BrushStrengthOutOfRange",
        "strength=" + detail::num143(brush.strength) +
            " range=0..1");
  if (!detail::finite_in143(brush.replace_value, 0.0, 1.0))
    return detail::err143(
        "BrushReplaceValueOutOfRange",
        "replace=" + detail::num143(brush.replace_value) +
            " range=0..1");
  return "";
}

// Structural validation of the whole paint state.
// Bone existence in the character66 panel is
// deliberately not required here: a vertex whose
// bone was removed stands as a named dangling row
// (reported per row, apply refused), so only id
// shape, uniqueness, ranges and the normalised
// weight invariant are checked.
inline std::string validate_state143(const State143& state) {
  const std::string brush_error = validate_brush143(state.brush);
  if (!brush_error.empty()) return brush_error;
  if (!detail::finite_in143(state.prune_epsilon, 0.0,
                            kMaxPruneEpsilon143))
    return detail::err143(
        "PruneEpsilonOutOfRange",
        "epsilon=" + detail::num143(state.prune_epsilon) +
            " range=0.." +
            detail::num143(kMaxPruneEpsilon143));
  if (state.vertices.size() > kMaxPaintVertices143)
    return detail::err143(
        "TooManyVertices",
        "vertices=" + std::to_string(state.vertices.size()));
  for (std::size_t i = 0; i < state.locked_bones.size();
       ++i) {
    if (!detail::id_ok143(state.locked_bones[i]))
      return detail::err143("LockedBoneIdInvalid",
                            "bone=" + state.locked_bones[i]);
    for (std::size_t j = i + 1; j < state.locked_bones.size();
         ++j)
      if (state.locked_bones[j] == state.locked_bones[i])
        return detail::err143("DuplicateLockedBone",
                              "bone=" + state.locked_bones[i]);
  }
  for (std::size_t i = 0; i < state.vertices.size(); ++i) {
    const PaintVertex143& vertex = state.vertices[i];
    if (!detail::id_ok143(vertex.id))
      return detail::err143("VertexIdInvalid",
                            "vertex=" + vertex.id);
    for (std::size_t j = i + 1; j < state.vertices.size();
         ++j)
      if (state.vertices[j].id == vertex.id)
        return detail::err143("DuplicateVertex",
                              "vertex=" + vertex.id);
    if (!detail::finite_in143(vertex.x_m, -kMaxPositionM143,
                              kMaxPositionM143) ||
        !detail::finite_in143(vertex.y_m, -kMaxPositionM143,
                              kMaxPositionM143) ||
        !detail::finite_in143(vertex.z_m, -kMaxPositionM143,
                              kMaxPositionM143))
      return detail::err143(
          "VertexPositionOutOfRange",
          "vertex=" + vertex.id + " pos=" +
              detail::num143(vertex.x_m) + "," +
              detail::num143(vertex.y_m) + "," +
              detail::num143(vertex.z_m));
    if (vertex.influences.empty() ||
        vertex.influences.size() > kMaxInfluences143)
      return detail::err143(
          "InfluenceCountInvalid",
          "vertex=" + vertex.id + " count=" +
              std::to_string(vertex.influences.size()) +
              " range=1.." +
              std::to_string(kMaxInfluences143));
    for (std::size_t a = 0; a < vertex.influences.size();
         ++a) {
      const Influence143& influence = vertex.influences[a];
      if (!detail::id_ok143(influence.bone_id))
        return detail::err143(
            "InfluenceBoneIdInvalid",
            "vertex=" + vertex.id +
                " bone=" + influence.bone_id);
      if (!std::isfinite(influence.weight) ||
          influence.weight <= 0.0 || influence.weight > 1.0)
        return detail::err143(
            "InfluenceWeightOutOfRange",
            "vertex=" + vertex.id +
                " bone=" + influence.bone_id + " weight=" +
                detail::num143(influence.weight) +
                " range=0..1 exclusive_low=true");
      for (std::size_t b = a + 1;
           b < vertex.influences.size(); ++b)
        if (vertex.influences[b].bone_id ==
            influence.bone_id)
          return detail::err143(
              "DuplicateInfluence",
              "vertex=" + vertex.id +
                  " bone=" + influence.bone_id);
    }
    const double sum = weight_sum143(vertex);
    if (std::fabs(sum - 1.0) > kWeightSumTolerance143)
      return detail::err143(
          "WeightsNotNormalized",
          "vertex=" + vertex.id + " weight_sum=" +
              detail::num143(sum) + " expected=1");
  }
  return "";
}

// ---- Normalisation ---------------------------------
// Prune / cap / renormalise one influence list in
// place, respecting locked bones: locked weights
// never change, unlocked influences below the
// prune epsilon drop out (never the last remaining
// influence), the list is capped at four by
// truncating the smallest unlocked influence, and
// the unlocked weights renormalise into the budget
// 1 - locked_sum. Transactional: a named refusal
// leaves the list untouched. Zero handling: an
// all-zero (or empty) list is refused by name; a
// list whose unlocked weights are all zero while
// locked weights sum below one cannot renormalise
// without touching a locked bone and is refused
// by name too. pruned_out (optional) counts the
// influences dropped by prune + cap.
inline std::string normalize_influences143(
    std::vector<Influence143>* influences,
    const std::vector<std::string>& locked_bones,
    double prune_epsilon, std::size_t* pruned_out) {
  if (influences == nullptr)
    return detail::err143("NullTarget",
                          "normalize_influences");
  if (!detail::finite_in143(prune_epsilon, 0.0,
                            kMaxPruneEpsilon143))
    return detail::err143(
        "PruneEpsilonOutOfRange",
        "epsilon=" + detail::num143(prune_epsilon));
  if (influences->empty())
    return detail::err143("ZeroWeightSum", "count=0");
  const auto is_locked = [&](const std::string& bone_id) {
    for (const std::string& locked : locked_bones)
      if (locked == bone_id) return true;
    return false;
  };
  double locked_sum = 0.0;
  double unlocked_sum = 0.0;
  for (std::size_t i = 0; i < influences->size(); ++i) {
    const Influence143& influence = (*influences)[i];
    if (!detail::id_ok143(influence.bone_id))
      return detail::err143("InfluenceBoneIdInvalid",
                            "bone=" + influence.bone_id);
    if (!std::isfinite(influence.weight) ||
        influence.weight < 0.0)
      return detail::err143(
          "InfluenceWeightOutOfRange",
          "bone=" + influence.bone_id + " weight=" +
              detail::num143(influence.weight) +
              " expected=non_negative_finite");
    for (std::size_t j = i + 1; j < influences->size(); ++j)
      if ((*influences)[j].bone_id == influence.bone_id)
        return detail::err143("DuplicateInfluence",
                              "bone=" + influence.bone_id);
    if (is_locked(influence.bone_id))
      locked_sum += influence.weight;
    else
      unlocked_sum += influence.weight;
  }
  if (locked_sum > 1.0 + kWeightSumTolerance143)
    return detail::err143(
        "LockedWeightSumOverOne",
        "locked_sum=" + detail::num143(locked_sum));
  if (locked_sum + unlocked_sum <= 0.0)
    return detail::err143("ZeroWeightSum",
                          "count=" +
                              std::to_string(
                                  influences->size()));
  const double budget = 1.0 - locked_sum;
  if (budget > kWeightSumTolerance143 &&
      unlocked_sum <= 0.0)
    return detail::err143(
        "UnlockedWeightSumZero",
        "locked_sum=" + detail::num143(locked_sum) +
            " budget=" + detail::num143(budget));

  std::vector<Influence143> next = *influences;
  std::size_t pruned = 0;
  // Drop zero-weight unlocked influences outright
  // (a zero influence is not an influence), then
  // prune below-epsilon ones; locked influences
  // and the last remaining influence always stay.
  for (int pass = 0; pass < 2; ++pass) {
    std::size_t i = 0;
    while (i < next.size()) {
      const bool drop =
          next.size() > 1 &&
          !is_locked(next[i].bone_id) &&
          (pass == 0 ? next[i].weight <= 0.0
                     : next[i].weight < prune_epsilon);
      if (drop) {
        next.erase(next.begin() +
                   static_cast<std::ptrdiff_t>(i));
        ++pruned;
      } else {
        ++i;
      }
    }
  }
  // Cap at four: truncate the smallest unlocked
  // influence (ties drop the later entry, so the
  // authored order of the survivors is stable).
  while (next.size() > kMaxInfluences143) {
    std::size_t victim = next.size();
    double victim_weight = 0.0;
    for (std::size_t i = 0; i < next.size(); ++i) {
      if (is_locked(next[i].bone_id)) continue;
      if (victim == next.size() ||
          next[i].weight <= victim_weight) {
        victim = i;
        victim_weight = next[i].weight;
      }
    }
    if (victim == next.size())
      return detail::err143(
          "InfluenceCapAllLocked",
          "count=" + std::to_string(next.size()) +
              " cap=" + std::to_string(kMaxInfluences143));
    next.erase(next.begin() +
               static_cast<std::ptrdiff_t>(victim));
    ++pruned;
  }
  // Renormalise the unlocked weights into the
  // budget the locked weights leave. When the
  // budget is (near) zero the locked weights
  // already sum to one and any unlocked influence
  // left would break the sum, so it is pruned.
  double next_unlocked = 0.0;
  for (const Influence143& influence : next)
    if (!is_locked(influence.bone_id))
      next_unlocked += influence.weight;
  if (budget <= kWeightSumTolerance143) {
    std::size_t i = 0;
    while (i < next.size()) {
      if (!is_locked(next[i].bone_id) && next.size() > 1) {
        next.erase(next.begin() +
                   static_cast<std::ptrdiff_t>(i));
        ++pruned;
      } else {
        ++i;
      }
    }
    next_unlocked = 0.0;
    for (const Influence143& influence : next)
      if (!is_locked(influence.bone_id))
        next_unlocked += influence.weight;
    if (next_unlocked > 0.0)
      return detail::err143(
          "UnlockedWeightSumZero",
          "locked_sum=" + detail::num143(locked_sum) +
              " budget=" + detail::num143(budget));
  } else {
    if (next_unlocked <= 0.0)
      return detail::err143(
          "UnlockedWeightSumZero",
          "locked_sum=" + detail::num143(locked_sum) +
              " budget=" + detail::num143(budget));
    const double scale = budget / next_unlocked;
    for (Influence143& influence : next)
      if (!is_locked(influence.bone_id))
        influence.weight *= scale;
  }
  *influences = std::move(next);
  if (pruned_out != nullptr) *pruned_out = pruned;
  return "";
}

// ---- Serialization ---------------------------------
// Canonical strict text form (brush, prune
// epsilon, locked bones, paint vertices with
// positions and influences, fixed field order,
// %.17g doubles). Identity form for byte-identical
// refusal checks and strict round-trip; not a
// saved format wired to files (persistence
// NOT_DONE). UI selection and status excluded.
inline std::string serialize143(const State143& state) {
  std::string out = "weftforge-skinweight143 1\n";
  const Brush143& brush = state.brush;
  out += "brush mode=";
  out += brush_mode_name143(brush.mode);
  out += " bone=" + brush.bone_id;
  out += " cx=" + detail::num143(brush.center_x_m);
  out += " cy=" + detail::num143(brush.center_y_m);
  out += " cz=" + detail::num143(brush.center_z_m);
  out += " radius=" + detail::num143(brush.radius_m);
  out += " strength=" + detail::num143(brush.strength);
  out += " falloff=";
  out += falloff_name143(brush.falloff);
  out += " replace=" + detail::num143(brush.replace_value);
  out += "\n";
  out += "prune epsilon=" +
         detail::num143(state.prune_epsilon) + "\n";
  out += "locked count=" +
         std::to_string(state.locked_bones.size()) + "\n";
  for (const std::string& bone : state.locked_bones)
    out += "lock bone=" + bone + "\n";
  out += "vertices count=" +
         std::to_string(state.vertices.size()) + "\n";
  for (const PaintVertex143& vertex : state.vertices) {
    out += "vertex id=" + vertex.id;
    out += " x=" + detail::num143(vertex.x_m);
    out += " y=" + detail::num143(vertex.y_m);
    out += " z=" + detail::num143(vertex.z_m);
    out += " influences=" +
           std::to_string(vertex.influences.size()) + "\n";
    for (const Influence143& influence : vertex.influences)
      out += "influence bone=" + influence.bone_id +
             " weight=" + detail::num143(influence.weight) +
             "\n";
  }
  out += "end\n";
  return out;
}

namespace detail {
inline std::vector<std::string> split_lines143(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields143(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin < line.size()) {
    const std::size_t sp = line.find(' ', begin);
    if (sp == std::string::npos) {
      fields.push_back(line.substr(begin));
      break;
    }
    fields.push_back(line.substr(begin, sp - begin));
    begin = sp + 1;
  }
  return fields;
}
// Strict "key=value" field: exact key, non-empty
// value (empty allowed only when allow_empty).
inline bool field143(const std::vector<std::string>& fields,
                     std::size_t at, const char* key,
                     std::string* value,
                     bool allow_empty = false) {
  if (at >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[at].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[at].substr(prefix.size());
  return allow_empty || !value->empty();
}
inline bool parse_double143(const std::string& text,
                            double* value) {
  if (text.empty()) return false;
  char* end = nullptr;
  const double parsed = std::strtod(text.c_str(), &end);
  if (end == text.c_str() || *end != '\0' ||
      !std::isfinite(parsed))
    return false;
  *value = parsed;
  return true;
}
inline bool parse_count143(const std::string& text,
                           std::size_t* value) {
  if (text.empty() || text.size() > 10) return false;
  std::size_t parsed = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    parsed = parsed * 10 + static_cast<std::size_t>(c - '0');
  }
  *value = parsed;
  return true;
}
inline std::string malformed143(const std::string& where) {
  return err143("MalformedText", where);
}
}  // namespace detail

// Strict parser: exact header, exact field order,
// counts must match the lines that follow, numbers
// must parse whole and finite, no trailing lines.
// Any malformation is refused by name and the
// target state is left byte-identical.
inline std::string deserialize143(const std::string& text,
                                  State143* state) {
  if (state == nullptr)
    return detail::err143("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines143(text);
  std::size_t at = 0;
  const auto next_fields = [&]() {
    std::vector<std::string> fields;
    if (at < lines.size())
      fields = detail::split_fields143(lines[at]);
    ++at;
    return fields;
  };
  if (lines.empty() || lines[0] != "weftforge-skinweight143 1")
    return detail::malformed143("header");
  at = 1;
  State143 candidate;
  candidate.ui_bone = state->ui_bone;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  {
    const std::vector<std::string> fields = next_fields();
    std::string mode;
    std::string bone;
    std::string falloff;
    std::string cx;
    std::string cy;
    std::string cz;
    std::string radius;
    std::string strength;
    std::string replace;
    if (fields.size() != 10 || fields[0] != "brush" ||
        !detail::field143(fields, 1, "mode", &mode) ||
        !detail::field143(fields, 2, "bone", &bone, true) ||
        !detail::field143(fields, 3, "cx", &cx) ||
        !detail::field143(fields, 4, "cy", &cy) ||
        !detail::field143(fields, 5, "cz", &cz) ||
        !detail::field143(fields, 6, "radius", &radius) ||
        !detail::field143(fields, 7, "strength", &strength) ||
        !detail::field143(fields, 8, "falloff", &falloff) ||
        !detail::field143(fields, 9, "replace", &replace))
      return detail::malformed143("brush_line");
    if (mode == "add")
      candidate.brush.mode = BrushMode143::Add;
    else if (mode == "subtract")
      candidate.brush.mode = BrushMode143::Subtract;
    else if (mode == "smooth")
      candidate.brush.mode = BrushMode143::Smooth;
    else if (mode == "replace")
      candidate.brush.mode = BrushMode143::Replace;
    else
      return detail::err143("BrushModeUnknown",
                            "mode=" + mode);
    if (falloff == "linear")
      candidate.brush.falloff = Falloff143::Linear;
    else if (falloff == "smoothstep")
      candidate.brush.falloff = Falloff143::Smoothstep;
    else if (falloff == "constant")
      candidate.brush.falloff = Falloff143::Constant;
    else
      return detail::err143("FalloffUnknown",
                            "falloff=" + falloff);
    candidate.brush.bone_id = bone;
    if (!detail::parse_double143(
            cx, &candidate.brush.center_x_m) ||
        !detail::parse_double143(
            cy, &candidate.brush.center_y_m) ||
        !detail::parse_double143(
            cz, &candidate.brush.center_z_m) ||
        !detail::parse_double143(
            radius, &candidate.brush.radius_m) ||
        !detail::parse_double143(
            strength, &candidate.brush.strength) ||
        !detail::parse_double143(
            replace, &candidate.brush.replace_value))
      return detail::malformed143("brush_number");
  }
  {
    const std::vector<std::string> fields = next_fields();
    std::string epsilon;
    if (fields.size() != 2 || fields[0] != "prune" ||
        !detail::field143(fields, 1, "epsilon", &epsilon) ||
        !detail::parse_double143(epsilon,
                                 &candidate.prune_epsilon))
      return detail::malformed143("prune_line");
  }
  std::size_t locked_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "locked" ||
        !detail::field143(fields, 1, "count", &count) ||
        !detail::parse_count143(count, &locked_count))
      return detail::malformed143("locked_line");
  }
  for (std::size_t i = 0; i < locked_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    std::string bone;
    if (fields.size() != 2 || fields[0] != "lock" ||
        !detail::field143(fields, 1, "bone", &bone))
      return detail::malformed143(
          "lock_line=" + std::to_string(i));
    candidate.locked_bones.push_back(bone);
  }
  std::size_t vertex_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "vertices" ||
        !detail::field143(fields, 1, "count", &count) ||
        !detail::parse_count143(count, &vertex_count))
      return detail::malformed143("vertices_line");
  }
  if (vertex_count > kMaxPaintVertices143)
    return detail::err143(
        "TooManyVertices",
        "vertices=" + std::to_string(vertex_count));
  for (std::size_t i = 0; i < vertex_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    std::string id;
    std::string x;
    std::string y;
    std::string z;
    std::string influences;
    PaintVertex143 vertex;
    std::size_t influence_count = 0;
    if (fields.size() != 6 || fields[0] != "vertex" ||
        !detail::field143(fields, 1, "id", &id) ||
        !detail::field143(fields, 2, "x", &x) ||
        !detail::field143(fields, 3, "y", &y) ||
        !detail::field143(fields, 4, "z", &z) ||
        !detail::field143(fields, 5, "influences",
                          &influences) ||
        !detail::parse_double143(x, &vertex.x_m) ||
        !detail::parse_double143(y, &vertex.y_m) ||
        !detail::parse_double143(z, &vertex.z_m) ||
        !detail::parse_count143(influences,
                                &influence_count))
      return detail::malformed143(
          "vertex_line=" + std::to_string(i));
    vertex.id = id;
    for (std::size_t k = 0; k < influence_count; ++k) {
      const std::vector<std::string> ifields = next_fields();
      std::string bone;
      std::string weight;
      Influence143 influence;
      if (ifields.size() != 3 ||
          ifields[0] != "influence" ||
          !detail::field143(ifields, 1, "bone", &bone) ||
          !detail::field143(ifields, 2, "weight", &weight) ||
          !detail::parse_double143(weight,
                                   &influence.weight))
        return detail::malformed143(
            "influence_line vertex=" + id +
            " index=" + std::to_string(k));
      influence.bone_id = bone;
      vertex.influences.push_back(influence);
    }
    candidate.vertices.push_back(vertex);
  }
  if (at >= lines.size() || lines[at] != "end")
    return detail::malformed143("end_line");
  ++at;
  if (at != lines.size())
    return detail::malformed143(
        "trailing_lines=" +
        std::to_string(lines.size() - at));
  const std::string valid = validate_state143(candidate);
  if (!valid.empty()) return valid;
  *state = std::move(candidate);
  return "";
}

namespace detail {
// Commit a candidate only when it validates
// whole; on refusal the state is untouched. UI
// selection and status carry over.
inline std::string commit143(State143* state,
                             State143 candidate) {
  const std::string valid = validate_state143(candidate);
  if (!valid.empty()) return valid;
  candidate.ui_bone = state->ui_bone;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline std::string check_bone_exists143(
    const character66::CharacterPanel& panel,
    const std::string& bone_id, const char* where) {
  if (panel.find_bone(bone_id) == nullptr)
    return err143("BoneMissing",
                  std::string(where) + " bone=" + bone_id);
  return "";
}
}  // namespace detail

// ---- Transactional edits ---------------------------
// Author one paint vertex. Influences must already
// be normalised (sum to one); use
// normalize_influences143 first for raw weights.
// Every named bone must exist in the panel.
inline std::string add_vertex143(
    State143* state,
    const character66::CharacterPanel& panel,
    const PaintVertex143& vertex) {
  if (state == nullptr)
    return detail::err143("NullTarget", "add_vertex");
  const std::string panel_error =
      character66::validate_panel(panel);
  if (!panel_error.empty()) return panel_error;
  if (find_vertex143(*state, vertex.id) != nullptr)
    return detail::err143("DuplicateVertex",
                          "vertex=" + vertex.id);
  if (state->vertices.size() >= kMaxPaintVertices143)
    return detail::err143(
        "TooManyVertices",
        "vertices=" + std::to_string(state->vertices.size()));
  for (const Influence143& influence : vertex.influences) {
    const std::string missing = detail::check_bone_exists143(
        panel, influence.bone_id, "add_vertex");
    if (!missing.empty()) return missing;
  }
  State143 candidate = *state;
  candidate.vertices.push_back(vertex);
  return detail::commit143(state, std::move(candidate));
}

inline std::string remove_vertex143(State143* state,
                                    const std::string& id) {
  if (state == nullptr)
    return detail::err143("NullTarget", "remove_vertex");
  if (find_vertex143(*state, id) == nullptr)
    return detail::err143("VertexMissing", "vertex=" + id);
  State143 candidate = *state;
  candidate.vertices.erase(
      std::remove_if(candidate.vertices.begin(),
                     candidate.vertices.end(),
                     [&](const PaintVertex143& vertex) {
                       return vertex.id == id;
                     }),
      candidate.vertices.end());
  return detail::commit143(state, std::move(candidate));
}

inline std::string set_vertex_position143(
    State143* state, const std::string& id, double x_m,
    double y_m, double z_m) {
  if (state == nullptr)
    return detail::err143("NullTarget",
                          "set_vertex_position");
  if (find_vertex143(*state, id) == nullptr)
    return detail::err143("VertexMissing", "vertex=" + id);
  State143 candidate = *state;
  for (PaintVertex143& vertex : candidate.vertices) {
    if (vertex.id == id) {
      vertex.x_m = x_m;
      vertex.y_m = y_m;
      vertex.z_m = z_m;
    }
  }
  return detail::commit143(state, std::move(candidate));
}

// Replace one vertex's influences with raw weights:
// pruned, capped at four and renormalised under
// the locked-bone rules before commit. Every named
// bone must exist in the panel; a locked bone's
// weight may not be authored to a different value
// here either (unlock it first).
inline std::string set_vertex_weights143(
    State143* state,
    const character66::CharacterPanel& panel,
    const std::string& id,
    const std::vector<Influence143>& raw) {
  if (state == nullptr)
    return detail::err143("NullTarget",
                          "set_vertex_weights");
  const std::string panel_error =
      character66::validate_panel(panel);
  if (!panel_error.empty()) return panel_error;
  const PaintVertex143* existing = find_vertex143(*state, id);
  if (existing == nullptr)
    return detail::err143("VertexMissing", "vertex=" + id);
  for (const Influence143& influence : raw) {
    const std::string missing = detail::check_bone_exists143(
        panel, influence.bone_id, "set_vertex_weights");
    if (!missing.empty()) return missing;
    if (bone_locked143(*state, influence.bone_id) &&
        std::fabs(influence.weight -
                  bone_weight143(*existing,
                                 influence.bone_id)) >
            kWeightSumTolerance143)
      return detail::err143(
          "LockedBoneWeightChange",
          "vertex=" + id + " bone=" + influence.bone_id);
  }
  for (const Influence143& influence : existing->influences) {
    if (!bone_locked143(*state, influence.bone_id)) continue;
    bool present = false;
    for (const Influence143& entry : raw)
      if (entry.bone_id == influence.bone_id) present = true;
    if (!present)
      return detail::err143(
          "LockedBoneWeightChange",
          "vertex=" + id + " bone=" + influence.bone_id +
              " dropped=true");
  }
  std::vector<Influence143> influences = raw;
  const std::string normalized = normalize_influences143(
      &influences, state->locked_bones, state->prune_epsilon,
      nullptr);
  if (!normalized.empty()) return normalized;
  State143 candidate = *state;
  for (PaintVertex143& vertex : candidate.vertices)
    if (vertex.id == id) vertex.influences = influences;
  return detail::commit143(state, std::move(candidate));
}

// Renormalise one vertex in place (prune + cap +
// renormalise under the locked rules). A vertex
// already normalised stays byte-identical.
inline std::string normalize_vertex143(State143* state,
                                       const std::string& id) {
  if (state == nullptr)
    return detail::err143("NullTarget", "normalize_vertex");
  const PaintVertex143* existing = find_vertex143(*state, id);
  if (existing == nullptr)
    return detail::err143("VertexMissing", "vertex=" + id);
  std::vector<Influence143> influences = existing->influences;
  const std::string normalized = normalize_influences143(
      &influences, state->locked_bones, state->prune_epsilon,
      nullptr);
  if (!normalized.empty()) return normalized;
  State143 candidate = *state;
  for (PaintVertex143& vertex : candidate.vertices)
    if (vertex.id == id) vertex.influences = influences;
  return detail::commit143(state, std::move(candidate));
}

inline std::string set_bone_locked143(
    State143* state,
    const character66::CharacterPanel& panel,
    const std::string& bone_id, bool locked) {
  if (state == nullptr)
    return detail::err143("NullTarget", "set_bone_locked");
  const std::string panel_error =
      character66::validate_panel(panel);
  if (!panel_error.empty()) return panel_error;
  const std::string missing = detail::check_bone_exists143(
      panel, bone_id, "set_bone_locked");
  if (!missing.empty()) return missing;
  const bool already = bone_locked143(*state, bone_id);
  if (locked && already)
    return detail::err143("BoneAlreadyLocked",
                          "bone=" + bone_id);
  if (!locked && !already)
    return detail::err143("BoneNotLocked",
                          "bone=" + bone_id);
  State143 candidate = *state;
  if (locked) {
    candidate.locked_bones.push_back(bone_id);
  } else {
    candidate.locked_bones.erase(
        std::remove(candidate.locked_bones.begin(),
                    candidate.locked_bones.end(), bone_id),
        candidate.locked_bones.end());
  }
  return detail::commit143(state, std::move(candidate));
}

inline std::string set_brush143(State143* state,
                                const Brush143& brush) {
  if (state == nullptr)
    return detail::err143("NullTarget", "set_brush");
  const std::string valid = validate_brush143(brush);
  if (!valid.empty()) return valid;
  State143 candidate = *state;
  candidate.brush = brush;
  return detail::commit143(state, std::move(candidate));
}

inline std::string set_prune_epsilon143(State143* state,
                                        double epsilon) {
  if (state == nullptr)
    return detail::err143("NullTarget",
                          "set_prune_epsilon");
  State143 candidate = *state;
  candidate.prune_epsilon = epsilon;
  return detail::commit143(state, std::move(candidate));
}

// ---- Brush stroke ----------------------------------
inline double falloff_factor143(Falloff143 falloff,
                                double distance_m,
                                double radius_m) {
  if (radius_m <= 0.0 || distance_m > radius_m) return 0.0;
  const double t = distance_m / radius_m;  // [0, 1]
  switch (falloff) {
    case Falloff143::Constant:
      return 1.0;
    case Falloff143::Linear:
      return 1.0 - t;
    case Falloff143::Smoothstep: {
      const double u = 1.0 - t;
      return u * u * (3.0 - 2.0 * u);
    }
  }
  return 0.0;
}

struct StrokeResult143 {
  std::string error;  // named refusal, "" on commit
  std::size_t vertices_in_radius = 0;
  std::size_t vertices_changed = 0;
  // In radius but left standing, by reason: every
  // influence locked (or the unlocked budget is
  // zero), the four-influence cap is full of
  // locked bones, or the unlocked weights would
  // all reach zero under a locked remainder.
  std::size_t skipped_all_locked = 0;
  std::size_t skipped_cap_blocked = 0;
  std::size_t skipped_zero_guard = 0;
  std::size_t influences_pruned = 0;
  double max_target_delta = 0.0;
};

// One brush stroke over the paint vertices within
// the brush radius of the brush centre. The whole
// stroke is transactional: an illegal target bone,
// a locked target bone, an invalid brush or a
// stroke touching no vertex is refused by name and
// leaves the state byte-identical. Per-vertex
// guards (all locked / cap blocked / zero guard)
// skip that vertex and are counted, never faked.
inline StrokeResult143 apply_brush143(
    State143* state,
    const character66::CharacterPanel& panel) {
  StrokeResult143 result;
  if (state == nullptr) {
    result.error = detail::err143("NullTarget",
                                  "apply_brush");
    return result;
  }
  const std::string state_error = validate_state143(*state);
  if (!state_error.empty()) {
    result.error = state_error;
    return result;
  }
  const std::string panel_error =
      character66::validate_panel(panel);
  if (!panel_error.empty()) {
    result.error = panel_error;
    return result;
  }
  const Brush143& brush = state->brush;
  if (brush.bone_id.empty()) {
    result.error = detail::err143("BrushBoneUnset",
                                  "apply_brush");
    return result;
  }
  const std::string missing = detail::check_bone_exists143(
      panel, brush.bone_id, "apply_brush");
  if (!missing.empty()) {
    result.error = missing;
    return result;
  }
  if (bone_locked143(*state, brush.bone_id)) {
    result.error = detail::err143("BrushTargetBoneLocked",
                                  "bone=" + brush.bone_id);
    return result;
  }
  if (brush.strength <= 0.0) {
    result.error = detail::err143(
        "BrushStrengthZero",
        "bone=" + brush.bone_id + " strength=0");
    return result;
  }
  if (state->vertices.empty()) {
    result.error = detail::err143("NoPaintVertices",
                                  "apply_brush");
    return result;
  }

  // Pre-stroke snapshot for smooth neighbourhoods
  // and per-vertex change measurement.
  const std::vector<PaintVertex143> before = state->vertices;
  State143 candidate = *state;
  for (std::size_t vi = 0; vi < candidate.vertices.size();
       ++vi) {
    PaintVertex143& vertex = candidate.vertices[vi];
    const double dx = vertex.x_m - brush.center_x_m;
    const double dy = vertex.y_m - brush.center_y_m;
    const double dz = vertex.z_m - brush.center_z_m;
    const double distance =
        std::sqrt(dx * dx + dy * dy + dz * dz);
    if (distance > brush.radius_m) continue;
    ++result.vertices_in_radius;
    const double amount =
        brush.strength *
        falloff_factor143(brush.falloff, distance,
                          brush.radius_m);
    if (amount <= 0.0) continue;

    double locked_sum = 0.0;
    std::size_t locked_count = 0;
    for (const Influence143& influence : vertex.influences) {
      if (bone_locked143(*state, influence.bone_id)) {
        locked_sum += influence.weight;
        ++locked_count;
      }
    }
    const double budget = 1.0 - locked_sum;
    const bool has_target =
        bone_weight143(vertex, brush.bone_id) > 0.0;
    if (!has_target &&
        locked_count >= kMaxInfluences143) {
      ++result.skipped_cap_blocked;
      continue;
    }
    if (budget <= kWeightSumTolerance143) {
      ++result.skipped_all_locked;
      continue;
    }

    // Desired target weight before renormalisation.
    const double current =
        bone_weight143(before[vi], brush.bone_id);
    double desired = current;
    switch (brush.mode) {
      case BrushMode143::Add:
        desired = current + amount;
        break;
      case BrushMode143::Subtract:
        desired = std::max(0.0, current - amount);
        break;
      case BrushMode143::Replace: {
        const double goal =
            std::min(brush.replace_value, budget);
        desired = current + (goal - current) * amount;
        break;
      }
      case BrushMode143::Smooth: {
        // Spatial neighbourhood mean of the target
        // weight from the pre-stroke snapshot (no
        // mesh topology in this layer).
        double sum = 0.0;
        std::size_t neighbours = 0;
        for (const PaintVertex143& other : before) {
          const double ox = other.x_m - before[vi].x_m;
          const double oy = other.y_m - before[vi].y_m;
          const double oz = other.z_m - before[vi].z_m;
          if (std::sqrt(ox * ox + oy * oy + oz * oz) <=
              brush.radius_m) {
            sum += bone_weight143(other, brush.bone_id);
            ++neighbours;
          }
        }
        const double mean =
            neighbours > 0
                ? sum / static_cast<double>(neighbours)
                : current;
        desired = current + (mean - current) * amount;
        break;
      }
    }
    desired = std::clamp(desired, 0.0, budget);

    // Build the raw influence list: locked entries
    // verbatim, target set to the desired weight
    // (inserted when new). Add/subtract keep the
    // other unlocked entries verbatim and let
    // renormalisation distribute the change;
    // replace/smooth are absolute modes, so the
    // other unlocked entries scale proportionally
    // into the remainder of the budget and the
    // target lands on the desired weight exactly
    // (unless it is the only unlocked influence,
    // where renormalisation must fill the budget).
    const bool absolute = brush.mode == BrushMode143::Replace ||
                          brush.mode == BrushMode143::Smooth;
    double other_unlocked = 0.0;
    for (const Influence143& influence : vertex.influences) {
      if (influence.bone_id != brush.bone_id &&
          !bone_locked143(*state, influence.bone_id))
        other_unlocked += influence.weight;
    }
    const double other_scale =
        absolute && other_unlocked > 0.0
            ? std::max(0.0, budget - desired) / other_unlocked
            : 1.0;
    std::vector<Influence143> raw;
    bool target_written = false;
    for (const Influence143& influence : vertex.influences) {
      Influence143 entry = influence;
      if (entry.bone_id == brush.bone_id) {
        entry.weight = desired;
        target_written = true;
      } else if (!bone_locked143(*state, entry.bone_id)) {
        entry.weight *= other_scale;
      }
      raw.push_back(entry);
    }
    if (!target_written && desired > 0.0) {
      Influence143 entry;
      entry.bone_id = brush.bone_id;
      entry.weight = desired;
      raw.push_back(entry);
    }
    std::size_t pruned = 0;
    const std::string normalized = normalize_influences143(
        &raw, state->locked_bones, state->prune_epsilon,
        &pruned);
    if (!normalized.empty()) {
      // The only per-vertex normalisation failure a
      // validated state can reach is the zero guard
      // (unlocked weights all zero under a locked
      // remainder); the vertex stands unchanged.
      ++result.skipped_zero_guard;
      continue;
    }
    result.influences_pruned += pruned;
    if (!(raw == vertex.influences)) {
      ++result.vertices_changed;
      PaintVertex143 painted = vertex;
      painted.influences = raw;
      const double delta = std::fabs(
          bone_weight143(painted, brush.bone_id) - current);
      result.max_target_delta =
          std::max(result.max_target_delta, delta);
      vertex.influences = raw;
    }
  }
  if (result.vertices_in_radius == 0) {
    result.error = detail::err143(
        "BrushNoVerticesInRadius",
        "bone=" + brush.bone_id + " radius=" +
            detail::num143(brush.radius_m) + " center=" +
            detail::num143(brush.center_x_m) + "," +
            detail::num143(brush.center_y_m) + "," +
            detail::num143(brush.center_z_m));
    return result;
  }
  const std::string committed =
      detail::commit143(state, std::move(candidate));
  if (!committed.empty()) {
    result.error = committed;
    result.vertices_changed = 0;
  }
  return result;
}

// ---- Panel synchronisation -------------------------
// Copy the panel skin vertices into the paint
// state. Known vertex ids keep their authored
// position; new ids are seeded on a disclosed
// authored grid (x = (i mod 16) * 0.1 m,
// y = (i div 16) * 0.1 m, z = 0) because no mesh
// is imported. Influences are renormalised under
// the locked rules. Transactional.
inline std::string load_from_panel143(
    State143* state,
    const character66::CharacterPanel& panel) {
  if (state == nullptr)
    return detail::err143("NullTarget", "load_from_panel");
  const std::string panel_error =
      character66::validate_panel(panel);
  if (!panel_error.empty()) return panel_error;
  if (panel.skin_vertices.empty())
    return detail::err143("PanelHasNoSkinVertices",
                          "load_from_panel");
  State143 candidate = *state;
  candidate.vertices.clear();
  for (std::size_t i = 0; i < panel.skin_vertices.size();
       ++i) {
    const character66::SkinVertex& source =
        panel.skin_vertices[i];
    PaintVertex143 vertex;
    vertex.id = source.id;
    const PaintVertex143* known =
        find_vertex143(*state, source.id);
    if (known != nullptr) {
      vertex.x_m = known->x_m;
      vertex.y_m = known->y_m;
      vertex.z_m = known->z_m;
    } else {
      vertex.x_m =
          static_cast<double>(i % 16) * 0.1;
      vertex.y_m =
          static_cast<double>(i / 16) * 0.1;
      vertex.z_m = 0.0;
    }
    for (const character66::SkinInfluence& influence :
         source.influences) {
      Influence143 entry;
      entry.bone_id = influence.bone_id;
      entry.weight = static_cast<double>(influence.weight);
      vertex.influences.push_back(entry);
    }
    const std::string normalized = normalize_influences143(
        &vertex.influences, state->locked_bones,
        state->prune_epsilon, nullptr);
    if (!normalized.empty()) return normalized;
    candidate.vertices.push_back(vertex);
  }
  return detail::commit143(state, std::move(candidate));
}

// Write paint influences back into the panel skin
// vertices (add new ids, update known ids; panel
// vertices the paint state does not know are left
// untouched, never deleted). A paint vertex whose
// bone is gone from the panel is refused by name
// as dangling. Transactional: a refusal leaves
// the panel byte-identical.
inline std::string apply_to_panel143(
    const State143& state,
    character66::CharacterPanel* panel) {
  if (panel == nullptr)
    return detail::err143("NullTarget", "apply_to_panel");
  const std::string state_error = validate_state143(state);
  if (!state_error.empty()) return state_error;
  const std::string panel_error =
      character66::validate_panel(*panel);
  if (!panel_error.empty()) return panel_error;
  if (state.vertices.empty())
    return detail::err143("NoPaintVertices",
                          "apply_to_panel");
  for (const PaintVertex143& vertex : state.vertices) {
    for (const Influence143& influence : vertex.influences) {
      if (panel->find_bone(influence.bone_id) == nullptr)
        return detail::err143(
            "DanglingBone",
            "vertex=" + vertex.id +
                " bone=" + influence.bone_id);
    }
  }
  character66::CharacterPanel candidate = *panel;
  for (const PaintVertex143& vertex : state.vertices) {
    character66::SkinVertex written;
    written.id = vertex.id;
    for (const Influence143& influence : vertex.influences) {
      character66::SkinInfluence entry;
      entry.bone_id = influence.bone_id;
      entry.weight = static_cast<float>(influence.weight);
      written.influences.push_back(entry);
    }
    bool replaced = false;
    for (character66::SkinVertex& existing :
         candidate.skin_vertices) {
      if (existing.id == vertex.id) {
        existing = written;
        replaced = true;
      }
    }
    if (!replaced) candidate.skin_vertices.push_back(written);
  }
  const std::string valid =
      character66::validate_panel(candidate);
  if (!valid.empty()) return valid;
  *panel = std::move(candidate);
  return "";
}

// ---- Rows / report ---------------------------------
struct VertexRow143 {
  std::string vertex_id;
  double x_m = 0.0;
  double y_m = 0.0;
  double z_m = 0.0;
  std::vector<Influence143> influences;
  double weight_sum = 0.0;
  // First influence bone missing from the panel,
  // "" when every bone resolves.
  std::string dangling_bone;
};

inline std::vector<VertexRow143> vertex_rows143(
    const State143& state,
    const character66::CharacterPanel& panel) {
  std::vector<VertexRow143> rows;
  for (const PaintVertex143& vertex : state.vertices) {
    VertexRow143 row;
    row.vertex_id = vertex.id;
    row.x_m = vertex.x_m;
    row.y_m = vertex.y_m;
    row.z_m = vertex.z_m;
    row.influences = vertex.influences;
    row.weight_sum = weight_sum143(vertex);
    for (const Influence143& influence : vertex.influences) {
      if (panel.find_bone(influence.bone_id) == nullptr) {
        row.dangling_bone = influence.bone_id;
        break;
      }
    }
    rows.push_back(row);
  }
  return rows;
}

inline std::size_t dangling_count143(
    const State143& state,
    const character66::CharacterPanel& panel) {
  std::size_t count = 0;
  for (const VertexRow143& row :
       vertex_rows143(state, panel))
    if (!row.dangling_bone.empty()) ++count;
  return count;
}

inline std::string claim_real_gpu143() {
  return detail::err143("RealGpuNotVerified",
                        "skinweight143");
}

inline std::string describe143(
    const State143& state,
    const character66::CharacterPanel& panel) {
  std::string out = "skinweight143 vertices=";
  out += std::to_string(state.vertices.size());
  out += " locked=" +
         std::to_string(state.locked_bones.size());
  out += " dangling=" +
         std::to_string(dangling_count143(state, panel));
  out += " brush=";
  out += brush_mode_name143(state.brush.mode);
  out += " bone=" +
         (state.brush.bone_id.empty()
              ? std::string("(unset)")
              : state.brush.bone_id);
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " mesh_import=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
// English copy matching the Character Skeleton
// panel; drawn inside draw_character_skeleton
// below the IK chains. Controls edit through the
// transactional API above; the vertex table draws
// the post-edit paint vertices with dangling bone
// references named per row.

struct Probe143 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t vertex_count = 0;
  std::size_t locked_count = 0;
  std::size_t dangling_count = 0;
  std::vector<VertexRow143> rows;
  std::string ui_bone;
  std::string brush_mode;
};

struct SectionResult143 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t dangling_rows = 0;
};

namespace detail {
inline void apply_edit143(State143* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
}  // namespace detail

inline SectionResult143 render_section143(
    State143* state,
    character66::CharacterPanel* panel,
    Probe143* probe = nullptr) {
  SectionResult143 result;
  Probe143 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe143();
  if (state == nullptr || panel == nullptr) {
    result.error =
        detail::err143("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Skin weight painting (brush)";
  probe->brush_mode = brush_mode_name143(state->brush.mode);

  ImGui::Separator();
  ImGui::TextUnformatted("Skin weight painting (brush)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Character Skeleton; mesh import "
      "NOT_DONE, persistence NOT_DONE; real window "
      "NOT_VERIFIED)");

  // Resolve the UI bone against the panel; a stale
  // selection falls back to the brush bone, then
  // the first panel bone.
  std::string ui_bone = state->ui_bone;
  if (panel->find_bone(ui_bone) == nullptr)
    ui_bone = state->brush.bone_id;
  if (panel->find_bone(ui_bone) == nullptr)
    ui_bone = panel->bones.empty()
                  ? std::string()
                  : panel->bones.front().id;
  probe->ui_bone = ui_bone;

  // Brush row: mode buttons, target bone combo,
  // lock toggle for the selected bone.
  const BrushMode143 modes[4] = {BrushMode143::Add,
                                 BrushMode143::Subtract,
                                 BrushMode143::Smooth,
                                 BrushMode143::Replace};
  for (int i = 0; i < 4; ++i) {
    if (i > 0) ImGui::SameLine();
    char label[64];
    std::snprintf(label, sizeof(label), "%s%s",
                  state->brush.mode == modes[i] ? "[x] "
                                                : "[ ] ",
                  brush_mode_name143(modes[i]));
    if (ImGui::SmallButton(label)) {
      Brush143 brush = state->brush;
      brush.mode = modes[i];
      if (!ui_bone.empty()) brush.bone_id = ui_bone;
      detail::apply_edit143(
          state, set_brush143(state, brush),
          std::string("brush mode ") +
              brush_mode_name143(modes[i]));
      probe->brush_mode =
          brush_mode_name143(state->brush.mode);
    }
  }
  ImGui::SetNextItemWidth(220.0f);
  if (ImGui::BeginCombo(
          "##skinweight143_bone",
          ui_bone.empty() ? "(no bones)" : ui_bone.c_str())) {
    for (const character66::Bone& bone : panel->bones) {
      char label[192];
      std::snprintf(label, sizeof(label), "%s [%s]%s",
                    bone.id.c_str(),
                    character66::bone_kind_name(bone.kind),
                    bone_locked143(*state, bone.id)
                        ? " (locked)"
                        : "");
      if (ImGui::Selectable(label, bone.id == ui_bone)) {
        state->ui_bone = bone.id;
        Brush143 brush = state->brush;
        brush.bone_id = bone.id;
        detail::apply_edit143(state,
                              set_brush143(state, brush),
                              "brush bone " + bone.id);
      }
    }
    ImGui::EndCombo();
  }
  ImGui::SameLine();
  bool locked = !ui_bone.empty() &&
                bone_locked143(*state, ui_bone);
  if (ImGui::Checkbox("Lock bone", &locked) &&
      !ui_bone.empty()) {
    detail::apply_edit143(
        state, set_bone_locked143(state, *panel, ui_bone,
                                  locked),
        std::string(locked ? "locked bone " : "unlocked "
                                              "bone ") +
            ui_bone);
  }
  if (!state->locked_bones.empty()) {
    std::string locked_list;
    for (const std::string& bone : state->locked_bones) {
      if (!locked_list.empty()) locked_list += " ";
      locked_list += bone;
    }
    ImGui::TextDisabled("locked bones: %s",
                        locked_list.c_str());
  }

  // Brush parameters through set_brush143; slider
  // ranges keep every authored value valid, and a
  // refusal still stands by name below.
  Brush143 edit = state->brush;
  if (edit.bone_id.empty() && !ui_bone.empty())
    edit.bone_id = ui_bone;
  bool edited = false;
  float radius = static_cast<float>(edit.radius_m);
  ImGui::SetNextItemWidth(180.0f);
  if (ImGui::SliderFloat("Radius (m)", &radius, 0.01f,
                         2.0f, "%.3g")) {
    edit.radius_m = static_cast<double>(radius);
    edited = true;
  }
  ImGui::SameLine();
  float strength = static_cast<float>(edit.strength);
  ImGui::SetNextItemWidth(180.0f);
  if (ImGui::SliderFloat("Strength", &strength, 0.0f, 1.0f,
                         "%.3g")) {
    edit.strength = static_cast<double>(strength);
    edited = true;
  }
  ImGui::SameLine();
  float replace = static_cast<float>(edit.replace_value);
  ImGui::SetNextItemWidth(180.0f);
  if (ImGui::SliderFloat("Replace value", &replace, 0.0f,
                         1.0f, "%.3g")) {
    edit.replace_value = static_cast<double>(replace);
    edited = true;
  }
  float center[3] = {static_cast<float>(edit.center_x_m),
                     static_cast<float>(edit.center_y_m),
                     static_cast<float>(edit.center_z_m)};
  ImGui::SetNextItemWidth(360.0f);
  if (ImGui::SliderFloat3("Brush centre (m)", center, -2.0f,
                          2.0f, "%.3g")) {
    edit.center_x_m = static_cast<double>(center[0]);
    edit.center_y_m = static_cast<double>(center[1]);
    edit.center_z_m = static_cast<double>(center[2]);
    edited = true;
  }
  ImGui::SameLine();
  const Falloff143 falloffs[3] = {Falloff143::Linear,
                                  Falloff143::Smoothstep,
                                  Falloff143::Constant};
  ImGui::SetNextItemWidth(160.0f);
  if (ImGui::BeginCombo("##skinweight143_falloff",
                        falloff_name143(edit.falloff))) {
    for (int i = 0; i < 3; ++i) {
      if (ImGui::Selectable(falloff_name143(falloffs[i]),
                            edit.falloff == falloffs[i])) {
        edit.falloff = falloffs[i];
        edited = true;
      }
    }
    ImGui::EndCombo();
  }
  ImGui::SameLine();
  ImGui::TextDisabled("falloff");
  if (edited)
    detail::apply_edit143(state, set_brush143(state, edit),
                          "brush updated");

  // Stroke + synchronisation actions.
  if (ImGui::SmallButton("Paint Stroke")) {
    if (state->brush.bone_id.empty() && !ui_bone.empty()) {
      Brush143 brush = state->brush;
      brush.bone_id = ui_bone;
      (void)set_brush143(state, brush);
    }
    const StrokeResult143 stroke =
        apply_brush143(state, *panel);
    char status[256];
    std::snprintf(
        status, sizeof(status),
        "stroke %s bone %s: %zu in radius, %zu "
        "changed, %zu pruned, max delta %.4g",
        brush_mode_name143(state->brush.mode),
        state->brush.bone_id.c_str(),
        stroke.vertices_in_radius, stroke.vertices_changed,
        stroke.influences_pruned, stroke.max_target_delta);
    detail::apply_edit143(state, stroke.error, status);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Load From Skeleton")) {
    detail::apply_edit143(
        state, load_from_panel143(state, *panel),
        "loaded " +
            std::to_string(panel->skin_vertices.size()) +
            " skin vertices (new positions grid-seeded, "
            "no mesh imported)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Apply To Skeleton")) {
    detail::apply_edit143(
        state, apply_to_panel143(*state, panel),
        "applied " + std::to_string(state->vertices.size()) +
            " paint vertices to skeleton skin vertices");
  }
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(%zu paint vertices; positions authored, "
      "weights sum to 1, max %zu influences)",
      state->vertices.size(), kMaxInfluences143);

  // Paint vertex rows; dangling bone references
  // stay, named, with the weights still shown.
  const std::vector<VertexRow143> rows =
      vertex_rows143(*state, *panel);
  probe->rows = rows;
  probe->vertex_count = state->vertices.size();
  probe->locked_count = state->locked_bones.size();
  if (rows.empty()) {
    ImGui::TextDisabled(
        "No paint vertices; load from the skeleton "
        "skin vertices above (none is invented)");
  } else if (ImGui::BeginTable(
                 "##skinweight143_rows", 5,
                 ImGuiTableFlags_Borders |
                     ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Vertex", ImGuiTableColumnFlags_WidthFixed, 130.0f);
    ImGui::TableSetupColumn(
        "Position (m)", ImGuiTableColumnFlags_WidthFixed,
        190.0f);
    ImGui::TableSetupColumn("Influences (bone:weight)",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableSetupColumn(
        "Sum", ImGuiTableColumnFlags_WidthFixed, 70.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthFixed, 220.0f);
    ImGui::TableHeadersRow();
    for (const VertexRow143& row : rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.vertex_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("(%.3g, %.3g, %.3g)", row.x_m, row.y_m,
                  row.z_m);
      ImGui::TableSetColumnIndex(2);
      std::string influences;
      for (const Influence143& influence : row.influences) {
        char part[160];
        std::snprintf(part, sizeof(part), "%s%s:%.4g%s",
                      influences.empty() ? "" : " ",
                      influence.bone_id.c_str(),
                      influence.weight,
                      bone_locked143(*state, influence.bone_id)
                          ? " (locked)"
                          : "");
        influences += part;
      }
      ImGui::TextWrapped("%s", influences.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%.4g", row.weight_sum);
      ImGui::TableSetColumnIndex(4);
      if (!row.dangling_bone.empty()) {
        ++result.dangling_rows;
        ImGui::PushStyleColor(ImGuiCol_Text,
                              ImVec4(1.0f, 0.45f, 0.4f,
                                     1.0f));
        ImGui::TextWrapped(
            "SkinWeight143DanglingBone:vertex=%s bone=%s",
            row.vertex_id.c_str(),
            row.dangling_bone.c_str());
        ImGui::PopStyleColor();
      } else {
        ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                           "ok");
      }
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }
  probe->dangling_count = result.dangling_rows;

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::TextDisabled("%s", state->last_status.c_str());
  }
  probe->footer = describe143(*state, *panel);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::skinweight143
