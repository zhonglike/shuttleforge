#pragma once

// Shuttleforge editor step 16 (sixty-sixth cut,
// 2026-12-26): character / skeleton panel, data
// layer. Bones form one rooted hierarchy (parent
// references checked, parent cycles refused by
// name, exactly one root, depth capped) and carry
// length, rest offset, joint angle limits and a
// rest angle inside those limits; skin vertices
// carry at most four bone influences whose weights
// must already be normalised (sum to one), with a
// transactional normalise helper for authoring;
// IK chains name a root and an end bone where the
// end must descend from the root within a bone
// count cap. Every field is range-checked and
// cross-field contradictions are refused by name
// (a root bone with a parent, a finger bone longer
// than its kind cap, a rest angle outside the joint
// limits, duplicate skin influences, an enabled IK
// chain with zero weight, an IK end outside the
// root's subtree). Edits are transactional: a
// refused edit leaves the panel untouched, and
// removing a bone still used by a child, a skin
// vertex or an IK chain is refused by name.
// Serialisation is deterministic (fixed field
// order, exact float round-trip) and deserialise
// is strict and transactional.
//
// Caliber, in plain fields: posed=false everywhere.
// Nothing here poses a skeleton, plays animation,
// solves IK or writes files; pose is refused by
// name. Header-only; real-window panel rendering
// and real skeleton playback NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::character66 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealSkeletonPlaybackVerified = false;
inline constexpr std::size_t kMaxBones = 512;
inline constexpr std::size_t kMaxSkinVertices = 8192;
inline constexpr std::size_t kMaxIkChains = 128;
inline constexpr std::size_t kMaxInfluencesPerVertex = 4;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr int kMaxBoneDepth = 32;
inline constexpr int kMaxIkChainBones = 16;
inline constexpr float kMaxBoneLengthM = 3.0f;
inline constexpr float kMaxOffsetM = 10.0f;
inline constexpr float kWeightSumTolerance = 1e-4f;

enum class BoneKind { Root, Spine, Limb, Head, Finger, Prop };

inline const char* bone_kind_name(BoneKind kind) {
  switch (kind) {
    case BoneKind::Root: return "root";
    case BoneKind::Spine: return "spine";
    case BoneKind::Limb: return "limb";
    case BoneKind::Head: return "head";
    case BoneKind::Finger: return "finger";
    case BoneKind::Prop: return "prop";
  }
  return "unknown";
}

// Per-kind bone-length authoring caps, metres. A
// "finger" authored longer than the cap is a kind
// typo, refused rather than posed as authored.
inline float length_cap_m(BoneKind kind) {
  switch (kind) {
    case BoneKind::Root: return 1.0f;
    case BoneKind::Spine: return 1.0f;
    case BoneKind::Limb: return 1.5f;
    case BoneKind::Head: return 0.5f;
    case BoneKind::Finger: return 0.2f;
    case BoneKind::Prop: return 3.0f;
  }
  return 0.0f;
}

struct Bone {
  std::string id;
  // Empty only for the single root bone.
  std::string parent_id;
  BoneKind kind = BoneKind::Limb;
  float length_m = 0.4f;
  // Rest translation from the parent joint, metres.
  float offset_x_m = 0.0f;
  float offset_y_m = 0.4f;
  float offset_z_m = 0.0f;
  // Joint angle limits and rest angle, degrees.
  float limit_min_deg = -90.0f;
  float limit_max_deg = 90.0f;
  float rest_angle_deg = 0.0f;
  bool operator==(const Bone& o) const {
    return id == o.id && parent_id == o.parent_id &&
           kind == o.kind && length_m == o.length_m &&
           offset_x_m == o.offset_x_m &&
           offset_y_m == o.offset_y_m &&
           offset_z_m == o.offset_z_m &&
           limit_min_deg == o.limit_min_deg &&
           limit_max_deg == o.limit_max_deg &&
           rest_angle_deg == o.rest_angle_deg;
  }
};

struct SkinInfluence {
  std::string bone_id;
  float weight = 1.0f;
  bool operator==(const SkinInfluence& o) const {
    return bone_id == o.bone_id && weight == o.weight;
  }
};

struct SkinVertex {
  std::string id;
  std::vector<SkinInfluence> influences;
  bool operator==(const SkinVertex& o) const {
    return id == o.id && influences == o.influences;
  }
};

struct IkChain {
  std::string id;
  std::string root_bone_id;
  std::string end_bone_id;
  int iterations = 10;
  float tolerance_m = 0.001f;
  // Blend weight in [0, 1]; enabled needs weight > 0.
  float weight = 1.0f;
  bool enabled = true;
  bool operator==(const IkChain& o) const {
    return id == o.id && root_bone_id == o.root_bone_id &&
           end_bone_id == o.end_bone_id &&
           iterations == o.iterations &&
           tolerance_m == o.tolerance_m && weight == o.weight &&
           enabled == o.enabled;
  }
};

struct CharacterPanel {
  std::vector<Bone> bones;
  std::vector<SkinVertex> skin_vertices;
  std::vector<IkChain> ik_chains;
  // Plain caliber: authoring data only, never posed
  // or played back by this layer.
  bool posed = false;
  const Bone* find_bone(const std::string& id) const {
    for (const Bone& entry : bones)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  const SkinVertex* find_skin_vertex(
      const std::string& id) const {
    for (const SkinVertex& entry : skin_vertices)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  const IkChain* find_ik_chain(const std::string& id) const {
    for (const IkChain& entry : ik_chains)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const CharacterPanel& o) const {
    return bones == o.bones &&
           skin_vertices == o.skin_vertices &&
           ik_chains == o.ik_chains && posed == o.posed;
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
}  // namespace detail

inline std::string validate_bone(const Bone& bone) {
  if (!detail::valid_id(bone.id))
    return "CharacterBoneIdInvalid:id=" + bone.id;
  const std::string where = "id=" + bone.id;
  const std::string kind =
      std::string(":kind=") + bone_kind_name(bone.kind);
  if (!bone.parent_id.empty() &&
      !detail::valid_id(bone.parent_id))
    return "CharacterBoneParentIdInvalid:" + where +
           ":parent_id=" + bone.parent_id;
  if (bone.parent_id == bone.id)
    return "CharacterBoneParentSelf:" + where +
           ":parent_id=" + bone.parent_id;
  if (bone.kind == BoneKind::Root && !bone.parent_id.empty())
    return "CharacterRootBoneHasParent:" + where + kind +
           ":parent_id=" + bone.parent_id +
           ":expected=empty_parent";
  if (bone.kind != BoneKind::Root && bone.parent_id.empty())
    return "CharacterBoneParentMissing:" + where + kind +
           ":parent_id=:expected=non_root_parent";
  const auto range = [&where](const char* name, float value,
                              float lo, float hi,
                              bool exclusive_lo = false) {
    const bool bad =
        !std::isfinite(value) ||
        (exclusive_lo ? value <= lo : value < lo) || value > hi;
    if (!bad) return std::string();
    return std::string("CharacterFieldOutOfRange:") + where +
           ":" + name + "=" + detail::fmt(value) +
           ":range=" + detail::fmt(lo) + ".." +
           detail::fmt(hi) +
           (exclusive_lo ? ":exclusive_low=true" : "");
  };
  std::string err;
  if (!(err = range("length_m", bone.length_m, 0.0f,
                    kMaxBoneLengthM, true))
           .empty())
    return err;
  if (!(err = range("offset_x_m", bone.offset_x_m, -kMaxOffsetM,
                    kMaxOffsetM))
           .empty())
    return err;
  if (!(err = range("offset_y_m", bone.offset_y_m, -kMaxOffsetM,
                    kMaxOffsetM))
           .empty())
    return err;
  if (!(err = range("offset_z_m", bone.offset_z_m, -kMaxOffsetM,
                    kMaxOffsetM))
           .empty())
    return err;
  if (!(err = range("limit_min_deg", bone.limit_min_deg, -180.0f,
                    180.0f))
           .empty())
    return err;
  if (!(err = range("limit_max_deg", bone.limit_max_deg, -180.0f,
                    180.0f))
           .empty())
    return err;
  if (!(err = range("rest_angle_deg", bone.rest_angle_deg,
                    -180.0f, 180.0f))
           .empty())
    return err;
  if (bone.length_m > length_cap_m(bone.kind))
    return "CharacterBoneLengthOverKindCap:" + where + kind +
           ":length_m=" + detail::fmt(bone.length_m) +
           ":cap_m=" + detail::fmt(length_cap_m(bone.kind));
  if (bone.limit_min_deg >= bone.limit_max_deg)
    return "CharacterJointLimitInverted:" + where +
           ":limit_min_deg=" + detail::fmt(bone.limit_min_deg) +
           ":limit_max_deg=" + detail::fmt(bone.limit_max_deg);
  if (bone.rest_angle_deg < bone.limit_min_deg ||
      bone.rest_angle_deg > bone.limit_max_deg)
    return "CharacterRestAngleOutsideJointLimit:" + where +
           ":rest_angle_deg=" +
           detail::fmt(bone.rest_angle_deg) + ":limit_range=" +
           detail::fmt(bone.limit_min_deg) + ".." +
           detail::fmt(bone.limit_max_deg);
  return "";
}

inline float skin_weight_sum(const SkinVertex& vertex) {
  float sum = 0.0f;
  for (const SkinInfluence& influence : vertex.influences)
    sum += influence.weight;
  return sum;
}

// Single-vertex fields only; influence bones are
// resolved in validate_panel.
inline std::string validate_skin_vertex(
    const SkinVertex& vertex) {
  if (!detail::valid_id(vertex.id))
    return "CharacterSkinVertexIdInvalid:id=" + vertex.id;
  const std::string where = "vertex_id=" + vertex.id;
  if (vertex.influences.empty() ||
      vertex.influences.size() > kMaxInfluencesPerVertex)
    return "CharacterSkinInfluenceCountInvalid:" + where +
           ":count=" +
           std::to_string(vertex.influences.size()) +
           ":range=1.." +
           std::to_string(kMaxInfluencesPerVertex);
  for (std::size_t i = 0; i < vertex.influences.size(); ++i) {
    const SkinInfluence& influence = vertex.influences[i];
    if (!detail::valid_id(influence.bone_id))
      return "CharacterSkinInfluenceBoneIdInvalid:" + where +
             ":bone_id=" + influence.bone_id;
    if (!std::isfinite(influence.weight) ||
        influence.weight <= 0.0f || influence.weight > 1.0f)
      return "CharacterFieldOutOfRange:" + where +
             ":bone_id=" + influence.bone_id + ":weight=" +
             detail::fmt(influence.weight) +
             ":range=0..1:exclusive_low=true";
    for (std::size_t j = i + 1; j < vertex.influences.size();
         ++j)
      if (vertex.influences[j].bone_id == influence.bone_id)
        return "CharacterSkinInfluenceDuplicate:" + where +
               ":bone_id=" + influence.bone_id;
  }
  const float sum = skin_weight_sum(vertex);
  if (std::fabs(sum - 1.0f) > kWeightSumTolerance)
    return "CharacterSkinWeightsNotNormalized:" + where +
           ":weight_sum=" + detail::fmt(sum) +
           ":expected=1:tolerance=" +
           detail::fmt(kWeightSumTolerance);
  return "";
}

// Authoring helper: rescale positive finite weights
// (each may exceed one before normalising) so they
// sum to one. Transactional: a refused vertex is
// left untouched.
inline std::string normalize_skin_weights(SkinVertex* vertex) {
  if (vertex->influences.empty() ||
      vertex->influences.size() > kMaxInfluencesPerVertex)
    return "CharacterSkinInfluenceCountInvalid:vertex_id=" +
           vertex->id + ":count=" +
           std::to_string(vertex->influences.size()) +
           ":range=1.." +
           std::to_string(kMaxInfluencesPerVertex);
  double sum = 0.0;
  for (const SkinInfluence& influence : vertex->influences) {
    if (!std::isfinite(influence.weight) ||
        influence.weight <= 0.0f)
      return "CharacterSkinWeightNotNormalizable:vertex_id=" +
             vertex->id + ":bone_id=" + influence.bone_id +
             ":weight=" + detail::fmt(influence.weight) +
             ":expected=positive_finite";
    sum += static_cast<double>(influence.weight);
  }
  if (!(sum > 0.0) || !std::isfinite(sum))
    return "CharacterSkinWeightNotNormalizable:vertex_id=" +
           vertex->id + ":weight_sum=" +
           detail::fmt(static_cast<float>(sum));
  SkinVertex next = *vertex;
  for (SkinInfluence& influence : next.influences)
    influence.weight = static_cast<float>(
        static_cast<double>(influence.weight) / sum);
  *vertex = next;
  return "";
}

// Single-chain fields only; the descendant rule is
// checked in validate_panel.
inline std::string validate_ik_chain(const IkChain& chain) {
  if (!detail::valid_id(chain.id))
    return "CharacterIkChainIdInvalid:id=" + chain.id;
  const std::string where = "chain_id=" + chain.id;
  if (!detail::valid_id(chain.root_bone_id))
    return "CharacterIkRootBoneIdInvalid:" + where +
           ":root_bone_id=" + chain.root_bone_id;
  if (!detail::valid_id(chain.end_bone_id))
    return "CharacterIkEndBoneIdInvalid:" + where +
           ":end_bone_id=" + chain.end_bone_id;
  if (chain.root_bone_id == chain.end_bone_id)
    return "CharacterIkRootEqualsEnd:" + where +
           ":bone_id=" + chain.root_bone_id;
  if (chain.iterations < 1 || chain.iterations > 64)
    return "CharacterFieldOutOfRange:" + where +
           ":iterations=" + std::to_string(chain.iterations) +
           ":range=1..64";
  if (!std::isfinite(chain.tolerance_m) ||
      chain.tolerance_m <= 0.0f || chain.tolerance_m > 0.1f)
    return "CharacterFieldOutOfRange:" + where +
           ":tolerance_m=" + detail::fmt(chain.tolerance_m) +
           ":range=0..0.1:exclusive_low=true";
  if (!std::isfinite(chain.weight) || chain.weight < 0.0f ||
      chain.weight > 1.0f)
    return "CharacterFieldOutOfRange:" + where + ":weight=" +
           detail::fmt(chain.weight) + ":range=0..1";
  if (chain.enabled && chain.weight == 0.0f)
    return "CharacterIkEnabledWithZeroWeight:" + where +
           ":enabled=true:weight=0";
  return "";
}

// Depth of one bone (root = 0), or -1 when the bone
// is unknown, a parent dangles, or parents cycle.
inline int bone_depth(const CharacterPanel& panel,
                      const std::string& id) {
  const Bone* bone = panel.find_bone(id);
  if (bone == nullptr) return -1;
  int depth = 0;
  while (!bone->parent_id.empty()) {
    bone = panel.find_bone(bone->parent_id);
    if (bone == nullptr) return -1;
    ++depth;
    if (depth > static_cast<int>(panel.bones.size())) return -1;
  }
  return depth;
}

// True when descendant sits strictly below ancestor.
inline bool is_descendant(const CharacterPanel& panel,
                          const std::string& ancestor_id,
                          const std::string& descendant_id) {
  const Bone* bone = panel.find_bone(descendant_id);
  if (bone == nullptr ||
      panel.find_bone(ancestor_id) == nullptr)
    return false;
  std::size_t steps = 0;
  while (!bone->parent_id.empty()) {
    if (bone->parent_id == ancestor_id) return true;
    bone = panel.find_bone(bone->parent_id);
    if (bone == nullptr) return false;
    if (++steps > panel.bones.size()) return false;
  }
  return false;
}

// Whole-panel validation: every bone, skin vertex
// and IK chain, duplicate ids, dangling parents,
// parent cycles, the single-root and depth rules,
// dangling skin / IK bones and the IK descendant
// and chain-length rules.
inline std::string validate_panel(const CharacterPanel& panel) {
  if (panel.posed)
    return "CharacterPosedInDataLayer:posed=true"
           ":expected=false";
  if (panel.bones.size() > kMaxBones)
    return "CharacterBoneCountInvalid:count=" +
           std::to_string(panel.bones.size()) + ":max=" +
           std::to_string(kMaxBones);
  if (panel.skin_vertices.size() > kMaxSkinVertices)
    return "CharacterSkinVertexCountInvalid:count=" +
           std::to_string(panel.skin_vertices.size()) +
           ":max=" + std::to_string(kMaxSkinVertices);
  if (panel.ik_chains.size() > kMaxIkChains)
    return "CharacterIkChainCountInvalid:count=" +
           std::to_string(panel.ik_chains.size()) + ":max=" +
           std::to_string(kMaxIkChains);
  for (std::size_t i = 0; i < panel.bones.size(); ++i) {
    const std::string err = validate_bone(panel.bones[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.bones.size(); ++j)
      if (panel.bones[j].id == panel.bones[i].id)
        return "CharacterBoneIdDuplicate:id=" +
               panel.bones[i].id;
  }
  for (const Bone& bone : panel.bones) {
    if (!bone.parent_id.empty() &&
        panel.find_bone(bone.parent_id) == nullptr)
      return "CharacterBoneParentUnknown:id=" + bone.id +
             ":parent_id=" + bone.parent_id;
  }
  // Parent cycles: walking up from any bone must
  // reach the root within bones.size() steps.
  for (const Bone& bone : panel.bones) {
    const Bone* cursor = &bone;
    std::size_t steps = 0;
    while (!cursor->parent_id.empty()) {
      cursor = panel.find_bone(cursor->parent_id);
      ++steps;
      if (steps > panel.bones.size())
        return "CharacterBoneParentCycle:id=" + bone.id +
               ":parent_id=" + bone.parent_id +
               ":bones=" + std::to_string(panel.bones.size());
    }
  }
  if (!panel.bones.empty()) {
    std::size_t roots = 0;
    std::string second_root;
    for (const Bone& bone : panel.bones)
      if (bone.parent_id.empty()) {
        ++roots;
        if (roots == 2) second_root = bone.id;
      }
    if (roots != 1)
      return "CharacterRootCountInvalid:count=" +
             std::to_string(roots) + ":expected=1" +
             (second_root.empty()
                  ? std::string()
                  : ":second_root_id=" + second_root);
    for (const Bone& bone : panel.bones) {
      const int depth = bone_depth(panel, bone.id);
      if (depth > kMaxBoneDepth)
        return "CharacterBoneDepthOverCap:id=" + bone.id +
               ":depth=" + std::to_string(depth) + ":max=" +
               std::to_string(kMaxBoneDepth);
    }
  }
  for (std::size_t i = 0; i < panel.skin_vertices.size(); ++i) {
    const SkinVertex& vertex = panel.skin_vertices[i];
    const std::string err = validate_skin_vertex(vertex);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.skin_vertices.size();
         ++j)
      if (panel.skin_vertices[j].id == vertex.id)
        return "CharacterSkinVertexIdDuplicate:id=" + vertex.id;
    for (const SkinInfluence& influence : vertex.influences)
      if (panel.find_bone(influence.bone_id) == nullptr)
        return "CharacterSkinInfluenceBoneUnknown:vertex_id=" +
               vertex.id + ":bone_id=" + influence.bone_id;
  }
  for (std::size_t i = 0; i < panel.ik_chains.size(); ++i) {
    const IkChain& chain = panel.ik_chains[i];
    const std::string err = validate_ik_chain(chain);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.ik_chains.size(); ++j) {
      if (panel.ik_chains[j].id == chain.id)
        return "CharacterIkChainIdDuplicate:id=" + chain.id;
      if (panel.ik_chains[j].root_bone_id ==
              chain.root_bone_id &&
          panel.ik_chains[j].end_bone_id == chain.end_bone_id)
        return "CharacterIkChainDuplicatePair:chain_id=" +
               chain.id + ":other_chain_id=" +
               panel.ik_chains[j].id + ":root_bone_id=" +
               chain.root_bone_id + ":end_bone_id=" +
               chain.end_bone_id;
    }
    const std::string where = "chain_id=" + chain.id;
    if (panel.find_bone(chain.root_bone_id) == nullptr)
      return "CharacterIkRootBoneUnknown:" + where +
             ":root_bone_id=" + chain.root_bone_id;
    if (panel.find_bone(chain.end_bone_id) == nullptr)
      return "CharacterIkEndBoneUnknown:" + where +
             ":end_bone_id=" + chain.end_bone_id;
    if (!is_descendant(panel, chain.root_bone_id,
                       chain.end_bone_id))
      return "CharacterIkEndNotDescendantOfRoot:" + where +
             ":root_bone_id=" + chain.root_bone_id +
             ":end_bone_id=" + chain.end_bone_id;
    const int chain_bones =
        bone_depth(panel, chain.end_bone_id) -
        bone_depth(panel, chain.root_bone_id) + 1;
    if (chain_bones > kMaxIkChainBones)
      return "CharacterIkChainTooLong:" + where +
             ":chain_bones=" + std::to_string(chain_bones) +
             ":max=" + std::to_string(kMaxIkChainBones);
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string add_bone(CharacterPanel* panel,
                            const Bone& bone) {
  CharacterPanel next = *panel;
  next.bones.push_back(bone);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_bone(CharacterPanel* panel,
                               const Bone& bone) {
  CharacterPanel next = *panel;
  bool found = false;
  for (Bone& entry : next.bones)
    if (entry.id == bone.id) {
      entry = bone;
      found = true;
    }
  if (!found) return "CharacterBoneUnknown:id=" + bone.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_bone(CharacterPanel* panel,
                               const std::string& id) {
  if (panel->find_bone(id) == nullptr)
    return "CharacterBoneUnknown:id=" + id;
  for (const Bone& bone : panel->bones)
    if (bone.parent_id == id)
      return "CharacterBoneInUseByChild:id=" + id +
             ":child_id=" + bone.id;
  for (const SkinVertex& vertex : panel->skin_vertices)
    for (const SkinInfluence& influence : vertex.influences)
      if (influence.bone_id == id)
        return "CharacterBoneInUseBySkinVertex:id=" + id +
               ":vertex_id=" + vertex.id;
  for (const IkChain& chain : panel->ik_chains)
    if (chain.root_bone_id == id || chain.end_bone_id == id)
      return "CharacterBoneInUseByIkChain:id=" + id +
             ":chain_id=" + chain.id;
  CharacterPanel next = *panel;
  std::vector<Bone> kept;
  for (const Bone& entry : next.bones)
    if (entry.id != id) kept.push_back(entry);
  next.bones = kept;
  *panel = next;
  return "";
}
inline std::string add_skin_vertex(CharacterPanel* panel,
                                   const SkinVertex& vertex) {
  CharacterPanel next = *panel;
  next.skin_vertices.push_back(vertex);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_skin_vertex(
    CharacterPanel* panel, const SkinVertex& vertex) {
  CharacterPanel next = *panel;
  bool found = false;
  for (SkinVertex& entry : next.skin_vertices)
    if (entry.id == vertex.id) {
      entry = vertex;
      found = true;
    }
  if (!found)
    return "CharacterSkinVertexUnknown:id=" + vertex.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_skin_vertex(CharacterPanel* panel,
                                      const std::string& id) {
  if (panel->find_skin_vertex(id) == nullptr)
    return "CharacterSkinVertexUnknown:id=" + id;
  CharacterPanel next = *panel;
  std::vector<SkinVertex> kept;
  for (const SkinVertex& entry : next.skin_vertices)
    if (entry.id != id) kept.push_back(entry);
  next.skin_vertices = kept;
  *panel = next;
  return "";
}
inline std::string add_ik_chain(CharacterPanel* panel,
                                const IkChain& chain) {
  CharacterPanel next = *panel;
  next.ik_chains.push_back(chain);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_ik_chain(CharacterPanel* panel,
                                   const IkChain& chain) {
  CharacterPanel next = *panel;
  bool found = false;
  for (IkChain& entry : next.ik_chains)
    if (entry.id == chain.id) {
      entry = chain;
      found = true;
    }
  if (!found) return "CharacterIkChainUnknown:id=" + chain.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_ik_chain(CharacterPanel* panel,
                                   const std::string& id) {
  if (panel->find_ik_chain(id) == nullptr)
    return "CharacterIkChainUnknown:id=" + id;
  CharacterPanel next = *panel;
  std::vector<IkChain> kept;
  for (const IkChain& entry : next.ik_chains)
    if (entry.id != id) kept.push_back(entry);
  next.ik_chains = kept;
  *panel = next;
  return "";
}

struct CharacterReport {
  std::string error;
  std::size_t bone_count = 0;
  std::string root_bone_id;
  int max_depth = 0;
  std::size_t leaf_count = 0;
  std::size_t skin_vertex_count = 0;
  std::size_t total_influences = 0;
  std::size_t ik_chain_count = 0;
  // Report only: no skeleton is posed or played.
  bool posed = false;
  bool ok() const { return error.empty(); }
};

inline CharacterReport report_character(
    const CharacterPanel& panel) {
  CharacterReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.bone_count = panel.bones.size();
  report.skin_vertex_count = panel.skin_vertices.size();
  report.ik_chain_count = panel.ik_chains.size();
  for (const Bone& bone : panel.bones) {
    if (bone.parent_id.empty()) report.root_bone_id = bone.id;
    const int depth = bone_depth(panel, bone.id);
    if (depth > report.max_depth) report.max_depth = depth;
    bool has_child = false;
    for (const Bone& other : panel.bones)
      if (other.parent_id == bone.id) has_child = true;
    if (!has_child) ++report.leaf_count;
  }
  for (const SkinVertex& vertex : panel.skin_vertices)
    report.total_influences += vertex.influences.size();
  return report;
}

// Posing / playing a skeleton is outside the data
// layer and is refused by name.
inline std::string pose(const CharacterPanel& panel) {
  return "CharacterPoseRefused:posed=" +
         std::string(panel.posed ? "true" : "false") +
         ":bones=" + std::to_string(panel.bones.size()) +
         ":ik_chains=" + std::to_string(panel.ik_chains.size()) +
         ":real_skeleton_playback=NOT_VERIFIED";
}

inline std::string describe_panel(const CharacterPanel& panel) {
  std::size_t limbs = 0, fingers = 0;
  for (const Bone& bone : panel.bones) {
    if (bone.kind == BoneKind::Limb) ++limbs;
    if (bone.kind == BoneKind::Finger) ++fingers;
  }
  return "CharacterPanel bones=" +
         std::to_string(panel.bones.size()) +
         " limbs=" + std::to_string(limbs) +
         " fingers=" + std::to_string(fingers) +
         " skin_vertices=" +
         std::to_string(panel.skin_vertices.size()) +
         " ik_chains=" + std::to_string(panel.ik_chains.size()) +
         " posed=false"
         " real_window=NOT_VERIFIED"
         " real_skeleton_playback=NOT_VERIFIED";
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
inline bool bone_kind_from(const std::string& name,
                           BoneKind* kind) {
  if (name == "root") *kind = BoneKind::Root;
  else if (name == "spine") *kind = BoneKind::Spine;
  else if (name == "limb") *kind = BoneKind::Limb;
  else if (name == "head") *kind = BoneKind::Head;
  else if (name == "finger") *kind = BoneKind::Finger;
  else if (name == "prop") *kind = BoneKind::Prop;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool posed = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(
    const CharacterPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "character66-panel v1\n";
  out += "posed=false\n";
  out += "bones=" + std::to_string(panel.bones.size()) + "\n";
  for (const Bone& bone : panel.bones)
    out += "bone id=" + detail::escape(bone.id) +
           " parent=" + detail::escape(bone.parent_id) +
           " kind=" + bone_kind_name(bone.kind) +
           " length_m=" + detail::fmt_f32(bone.length_m) +
           " offset_x_m=" + detail::fmt_f32(bone.offset_x_m) +
           " offset_y_m=" + detail::fmt_f32(bone.offset_y_m) +
           " offset_z_m=" + detail::fmt_f32(bone.offset_z_m) +
           " limit_min_deg=" +
           detail::fmt_f32(bone.limit_min_deg) +
           " limit_max_deg=" +
           detail::fmt_f32(bone.limit_max_deg) +
           " rest_angle_deg=" +
           detail::fmt_f32(bone.rest_angle_deg) + "\n";
  out += "skin_vertices=" +
         std::to_string(panel.skin_vertices.size()) + "\n";
  for (const SkinVertex& vertex : panel.skin_vertices) {
    out += "skin_vertex id=" + detail::escape(vertex.id) +
           " influences=" +
           std::to_string(vertex.influences.size()) + "\n";
    for (const SkinInfluence& influence : vertex.influences)
      out += "influence bone=" +
             detail::escape(influence.bone_id) +
             " weight=" + detail::fmt_f32(influence.weight) +
             "\n";
  }
  out += "ik_chains=" + std::to_string(panel.ik_chains.size()) +
         "\n";
  for (const IkChain& chain : panel.ik_chains)
    out += "ik_chain id=" + detail::escape(chain.id) +
           " root=" + detail::escape(chain.root_bone_id) +
           " end=" + detail::escape(chain.end_bone_id) +
           " iterations=" + std::to_string(chain.iterations) +
           " tolerance_m=" + detail::fmt_f32(chain.tolerance_m) +
           " weight=" + detail::fmt_f32(chain.weight) +
           " enabled=" + (chain.enabled ? "1" : "0") + "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     CharacterPanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("CharacterDeserializeInvalid:line=") +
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
  if (lines.size() < 2 || lines[0] != "character66-panel v1")
    return "CharacterDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "posed=false")
    return "CharacterDeserializeInvalid:line=2:reason="
           "posed_not_false";
  cursor = 2;
  CharacterPanel next;
  std::vector<std::string> fields;
  std::string value;
  std::uint64_t count = 0;
  if (!count_line("bones", kMaxBones, &count))
    return fail("bones_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    Bone bone;
    if (!next_fields("bone", 10, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &bone.id) ||
        !detail::field_value(fields, 2, "parent", &value) ||
        !detail::unescape(value, &bone.parent_id) ||
        !detail::field_value(fields, 3, "kind", &value) ||
        !detail::bone_kind_from(value, &bone.kind) ||
        !detail::field_value(fields, 4, "length_m", &value) ||
        !detail::parse_f32(value, &bone.length_m) ||
        !detail::field_value(fields, 5, "offset_x_m", &value) ||
        !detail::parse_f32(value, &bone.offset_x_m) ||
        !detail::field_value(fields, 6, "offset_y_m", &value) ||
        !detail::parse_f32(value, &bone.offset_y_m) ||
        !detail::field_value(fields, 7, "offset_z_m", &value) ||
        !detail::parse_f32(value, &bone.offset_z_m) ||
        !detail::field_value(fields, 8, "limit_min_deg",
                             &value) ||
        !detail::parse_f32(value, &bone.limit_min_deg) ||
        !detail::field_value(fields, 9, "limit_max_deg",
                             &value) ||
        !detail::parse_f32(value, &bone.limit_max_deg) ||
        !detail::field_value(fields, 10, "rest_angle_deg",
                             &value) ||
        !detail::parse_f32(value, &bone.rest_angle_deg))
      return fail("bone_line");
    next.bones.push_back(bone);
  }
  if (!count_line("skin_vertices", kMaxSkinVertices, &count))
    return fail("skin_vertices_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    SkinVertex vertex;
    std::uint64_t influences = 0;
    if (!next_fields("skin_vertex", 2, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &vertex.id) ||
        !detail::field_value(fields, 2, "influences", &value) ||
        !detail::parse_u64(value, &influences) ||
        influences > kMaxInfluencesPerVertex)
      return fail("skin_vertex_line");
    for (std::uint64_t j = 0; j < influences; ++j) {
      SkinInfluence influence;
      if (!next_fields("influence", 2, &fields) ||
          !detail::field_value(fields, 1, "bone", &value) ||
          !detail::unescape(value, &influence.bone_id) ||
          !detail::field_value(fields, 2, "weight", &value) ||
          !detail::parse_f32(value, &influence.weight))
        return fail("influence_line");
      vertex.influences.push_back(influence);
    }
    next.skin_vertices.push_back(vertex);
  }
  if (!count_line("ik_chains", kMaxIkChains, &count))
    return fail("ik_chains_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    IkChain chain;
    std::int64_t iterations = 0;
    std::string enabled;
    if (!next_fields("ik_chain", 7, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &chain.id) ||
        !detail::field_value(fields, 2, "root", &value) ||
        !detail::unescape(value, &chain.root_bone_id) ||
        !detail::field_value(fields, 3, "end", &value) ||
        !detail::unescape(value, &chain.end_bone_id) ||
        !detail::field_value(fields, 4, "iterations", &value) ||
        !detail::parse_i64(value, &iterations) ||
        iterations < -2147483648ll ||
        iterations > 2147483647ll ||
        !detail::field_value(fields, 5, "tolerance_m", &value) ||
        !detail::parse_f32(value, &chain.tolerance_m) ||
        !detail::field_value(fields, 6, "weight", &value) ||
        !detail::parse_f32(value, &chain.weight) ||
        !detail::field_value(fields, 7, "enabled", &enabled) ||
        (enabled != "0" && enabled != "1"))
      return fail("ik_chain_line");
    chain.iterations = static_cast<int>(iterations);
    chain.enabled = enabled == "1";
    next.ik_chains.push_back(chain);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::character66
