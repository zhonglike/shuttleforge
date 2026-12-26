// Sixty-sixth cut B group: editor step 16 data layers --
// character / skeleton panel data (bone hierarchy with
// parent-cycle and single-root refusal, joint limits and
// rest angle, kind length caps, skin influences with
// normalised weights and a transactional normalise
// helper, IK chains with descendant and length rules,
// posed=false), cloth / rope panel data (particles,
// constraints with rest-length agreement, anchors on
// pinned particles, unanchored and rope-branching
// refusal, wind unit direction and gust rules,
// simulated=false), destruction panel data (fragment
// hierarchy with parent-cycle refusal, material density
// bands, connections, trigger thresholds under the
// weakest connection, debris cap, fractured=false).
// Each panel serialises deterministically and
// deserialises strictly and transactionally.
// Own main, single TU, header-only. Real-window GUI /
// real skeleton playback / real cloth simulation /
// real destruction simulation NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor66.cpp -o /tmp/t66editor
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_character66.h"
#include "weftforge/editor/editor_cloth66.h"
#include "weftforge/editor/editor_destruction66.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}
bool near(double a, double b, double eps = 1e-4) {
  return std::fabs(a - b) <= eps;
}
std::string replaced(std::string text, const std::string& from,
                     const std::string& to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, from.size(), to);
  return text;
}
const float kNan = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

// ---- Character -----------------------------------------------------
namespace chr = wf::editor::character66;

chr::Bone bone(const std::string& id, const std::string& parent,
               chr::BoneKind kind, float length) {
  chr::Bone entry;
  entry.id = id;
  entry.parent_id = parent;
  entry.kind = kind;
  entry.length_m = length;
  return entry;
}
chr::CharacterPanel sample_character_panel() {
  chr::CharacterPanel panel;
  (void)chr::add_bone(
      &panel, bone("hips", "", chr::BoneKind::Root, 0.3f));
  (void)chr::add_bone(
      &panel, bone("spine", "hips", chr::BoneKind::Spine, 0.45f));
  (void)chr::add_bone(
      &panel, bone("chest", "spine", chr::BoneKind::Spine, 0.4f));
  (void)chr::add_bone(
      &panel, bone("head", "chest", chr::BoneKind::Head, 0.25f));
  (void)chr::add_bone(&panel, bone("upper-arm-l", "chest",
                                   chr::BoneKind::Limb, 0.3f));
  (void)chr::add_bone(&panel, bone("forearm-l", "upper-arm-l",
                                   chr::BoneKind::Limb, 0.28f));
  (void)chr::add_bone(&panel, bone("hand-l", "forearm-l",
                                   chr::BoneKind::Limb, 0.18f));
  (void)chr::add_bone(&panel, bone("finger-l", "hand-l",
                                   chr::BoneKind::Finger, 0.08f));
  (void)chr::add_bone(&panel, bone("upper-leg-l", "hips",
                                   chr::BoneKind::Limb, 0.45f));
  (void)chr::add_bone(&panel, bone("shin-l", "upper-leg-l",
                                   chr::BoneKind::Limb, 0.42f));
  (void)chr::add_bone(&panel, bone("foot-l", "shin-l",
                                   chr::BoneKind::Limb, 0.12f));
  chr::SkinVertex elbow;
  elbow.id = "v-elbow";
  elbow.influences = {{"forearm-l", 0.6f}, {"hand-l", 0.4f}};
  (void)chr::add_skin_vertex(&panel, elbow);
  chr::SkinVertex torso;
  torso.id = "v-torso";
  torso.influences = {{"chest", 1.0f}};
  (void)chr::add_skin_vertex(&panel, torso);
  chr::IkChain arm;
  arm.id = "arm-ik";
  arm.root_bone_id = "upper-arm-l";
  arm.end_bone_id = "hand-l";
  (void)chr::add_ik_chain(&panel, arm);
  chr::IkChain leg;
  leg.id = "leg-ik";
  leg.root_bone_id = "upper-leg-l";
  leg.end_bone_id = "foot-l";
  (void)chr::add_ik_chain(&panel, leg);
  return panel;
}

void test_character_bone_validation() {
  check(chr::validate_bone(bone("hips", "", chr::BoneKind::Root,
                                0.3f))
            .empty(),
        "root bone ok");
  chr::Bone entry = bone("bad id!", "hips", chr::BoneKind::Limb,
                         0.3f);
  check(contains(chr::validate_bone(entry),
                 "CharacterBoneIdInvalid"),
        "bone id named");
  entry = bone("arm", "arm", chr::BoneKind::Limb, 0.3f);
  check(contains(chr::validate_bone(entry),
                 "CharacterBoneParentSelf"),
        "bone self parent named");
  entry = bone("hips", "spine", chr::BoneKind::Root, 0.3f);
  check(contains(chr::validate_bone(entry),
                 "CharacterRootBoneHasParent"),
        "root with parent named");
  entry = bone("arm", "", chr::BoneKind::Limb, 0.3f);
  check(contains(chr::validate_bone(entry),
                 "CharacterBoneParentMissing"),
        "limb without parent named");
  entry = bone("arm", "chest", chr::BoneKind::Limb, 0.0f);
  check(contains(chr::validate_bone(entry),
                 "CharacterFieldOutOfRange") &&
            contains(chr::validate_bone(entry), "length_m") &&
            contains(chr::validate_bone(entry), "id=arm"),
        "bone length zero named with id and field");
  entry = bone("arm", "chest", chr::BoneKind::Limb, 0.3f);
  entry.offset_x_m = kNan;
  check(contains(chr::validate_bone(entry), "offset_x_m"),
        "bone offset nan named");
  entry = bone("finger", "hand", chr::BoneKind::Finger, 0.9f);
  check(contains(chr::validate_bone(entry),
                 "CharacterBoneLengthOverKindCap") &&
            contains(chr::validate_bone(entry), "kind=finger") &&
            contains(chr::validate_bone(entry), "cap_m=0.2"),
        "finger over kind cap named");
  entry = bone("elbow", "upper-arm", chr::BoneKind::Limb, 0.28f);
  entry.limit_min_deg = 90.0f;
  entry.limit_max_deg = -90.0f;
  check(contains(chr::validate_bone(entry),
                 "CharacterJointLimitInverted"),
        "inverted joint limits named");
  entry = bone("elbow", "upper-arm", chr::BoneKind::Limb, 0.28f);
  entry.limit_min_deg = -10.0f;
  entry.limit_max_deg = 120.0f;
  entry.rest_angle_deg = -45.0f;
  check(contains(chr::validate_bone(entry),
                 "CharacterRestAngleOutsideJointLimit") &&
            contains(chr::validate_bone(entry),
                     "limit_range=-10..120"),
        "rest angle outside joint limits named");
  entry.rest_angle_deg = 120.0f;
  check(chr::validate_bone(entry).empty(),
        "rest angle at limit edge ok");
  check(std::string(chr::bone_kind_name(chr::BoneKind::Finger)) ==
                "finger" &&
            near(chr::length_cap_m(chr::BoneKind::Head), 0.5),
        "bone kind names and caps");
}

void test_character_hierarchy_validation() {
  chr::CharacterPanel panel = sample_character_panel();
  check(chr::validate_panel(panel).empty(),
        "sample character panel valid");
  check(panel.bones.size() == 11 && panel.skin_vertices.size() == 2 &&
            panel.ik_chains.size() == 2,
        "sample character counts");
  check(chr::bone_depth(panel, "hips") == 0 &&
            chr::bone_depth(panel, "finger-l") == 6 &&
            chr::bone_depth(panel, "ghost") == -1,
        "bone depth arithmetic");
  check(chr::is_descendant(panel, "chest", "hand-l") &&
            !chr::is_descendant(panel, "hand-l", "chest") &&
            !chr::is_descendant(panel, "chest", "chest"),
        "descendant relation");
  const chr::CharacterPanel before = panel;
  check(contains(chr::add_bone(&panel, bone("hips", "spine",
                                            chr::BoneKind::Limb,
                                            0.3f)),
                 "CharacterBoneIdDuplicate"),
        "duplicate bone id named");
  check(contains(chr::add_bone(&panel, bone("tail", "ghost",
                                            chr::BoneKind::Limb,
                                            0.3f)),
                 "CharacterBoneParentUnknown") &&
            contains(chr::add_bone(&panel,
                                   bone("tail", "ghost",
                                        chr::BoneKind::Limb, 0.3f)),
                     "parent_id=ghost"),
        "dangling bone parent named");
  check(contains(chr::add_bone(&panel, bone("hips-2", "",
                                            chr::BoneKind::Root,
                                            0.3f)),
                 "CharacterRootCountInvalid") &&
            contains(chr::add_bone(&panel,
                                   bone("hips-2", "",
                                        chr::BoneKind::Root, 0.3f)),
                     "second_root_id=hips-2"),
        "second root named");
  check(panel == before,
        "refused bone adds leave panel untouched");
  // Parent cycle authored directly: a -> b -> a.
  chr::CharacterPanel cyclic;
  cyclic.bones.push_back(bone("a", "b", chr::BoneKind::Limb, 0.3f));
  cyclic.bones.push_back(bone("b", "a", chr::BoneKind::Limb, 0.3f));
  check(contains(chr::validate_panel(cyclic),
                 "CharacterBoneParentCycle"),
        "bone parent cycle named");
  // Reparenting spine under its own descendant cycles.
  chr::Bone spine = *panel.find_bone("spine");
  spine.parent_id = "hand-l";
  check(contains(chr::update_bone(&panel, spine),
                 "CharacterBoneParentCycle"),
        "update into parent cycle named");
  check(panel == before, "refused cycle update leaves panel");
  // Depth cap: root plus a 39-bone chain.
  chr::CharacterPanel deep;
  deep.bones.push_back(bone("b0", "", chr::BoneKind::Root, 0.3f));
  for (int i = 1; i < 40; ++i)
    deep.bones.push_back(bone("b" + std::to_string(i),
                              "b" + std::to_string(i - 1),
                              chr::BoneKind::Limb, 0.3f));
  check(contains(chr::validate_panel(deep),
                 "CharacterBoneDepthOverCap") &&
            contains(chr::validate_panel(deep), "max=32"),
        "bone depth over cap named");
}

void test_character_skin_and_ik() {
  chr::CharacterPanel panel = sample_character_panel();
  const chr::CharacterPanel before = panel;
  chr::SkinVertex vertex;
  vertex.id = "v-bad";
  vertex.influences = {{"hand-l", 0.5f}, {"forearm-l", 0.3f}};
  check(contains(chr::add_skin_vertex(&panel, vertex),
                 "CharacterSkinWeightsNotNormalized") &&
            contains(chr::add_skin_vertex(&panel, vertex),
                     "weight_sum=0.8"),
        "unnormalised skin weights named");
  vertex.influences = {{"hand-l", 0.5f}, {"hand-l", 0.5f}};
  check(contains(chr::add_skin_vertex(&panel, vertex),
                 "CharacterSkinInfluenceDuplicate"),
        "duplicate skin influence named");
  vertex.influences = {{"ghost", 1.0f}};
  check(contains(chr::add_skin_vertex(&panel, vertex),
                 "CharacterSkinInfluenceBoneUnknown") &&
            contains(chr::add_skin_vertex(&panel, vertex),
                     "bone_id=ghost"),
        "dangling skin bone named");
  vertex.influences = {{"hand-l", 0.2f}, {"forearm-l", 0.2f},
                       {"upper-arm-l", 0.2f}, {"chest", 0.2f},
                       {"spine", 0.2f}};
  check(contains(chr::add_skin_vertex(&panel, vertex),
                 "CharacterSkinInfluenceCountInvalid"),
        "five skin influences named");
  vertex.influences = {{"hand-l", 0.0f}, {"forearm-l", 1.0f}};
  check(contains(chr::add_skin_vertex(&panel, vertex),
                 "CharacterFieldOutOfRange") &&
            contains(chr::add_skin_vertex(&panel, vertex),
                     "weight"),
        "zero skin weight named");
  check(panel == before,
        "refused skin adds leave panel untouched");
  // Normalise helper: 2:1 weights become 2/3 : 1/3.
  chr::SkinVertex raw;
  raw.id = "v-raw";
  raw.influences = {{"hand-l", 2.0f}, {"forearm-l", 1.0f}};
  check(chr::normalize_skin_weights(&raw).empty(),
        "normalize skin weights ok");
  check(near(raw.influences[0].weight, 2.0 / 3.0, 1e-6) &&
            near(chr::skin_weight_sum(raw), 1.0, 1e-6),
        "normalised weights sum to one");
  check(chr::add_skin_vertex(&panel, raw).empty(),
        "normalised vertex accepted");
  chr::SkinVertex broken;
  broken.id = "v-broken";
  broken.influences = {{"hand-l", -1.0f}, {"forearm-l", 2.0f}};
  const chr::SkinVertex broken_before = broken;
  check(contains(chr::normalize_skin_weights(&broken),
                 "CharacterSkinWeightNotNormalizable") &&
            broken == broken_before,
        "negative weight not normalizable, untouched");
  broken.influences = {{"hand-l", kInf}};
  check(contains(chr::normalize_skin_weights(&broken),
                 "CharacterSkinWeightNotNormalizable"),
        "infinite weight not normalizable");
  // IK rules.
  chr::IkChain chain;
  chain.id = "bad-ik";
  chain.root_bone_id = "forearm-l";
  chain.end_bone_id = "shin-l";
  check(contains(chr::add_ik_chain(&panel, chain),
                 "CharacterIkEndNotDescendantOfRoot"),
        "ik end outside root subtree named");
  chain.end_bone_id = "ghost";
  check(contains(chr::add_ik_chain(&panel, chain),
                 "CharacterIkEndBoneUnknown"),
        "ik dangling end named");
  chain.root_bone_id = "upper-arm-l";
  chain.end_bone_id = "hand-l";
  check(contains(chr::add_ik_chain(&panel, chain),
                 "CharacterIkChainDuplicatePair"),
        "duplicate ik pair named");
  chain.id = "arm-ik";
  chain.end_bone_id = "finger-l";
  check(contains(chr::add_ik_chain(&panel, chain),
                 "CharacterIkChainIdDuplicate"),
        "duplicate ik id named");
  chain.id = "zero-ik";
  chain.weight = 0.0f;
  check(contains(chr::add_ik_chain(&panel, chain),
                 "CharacterIkEnabledWithZeroWeight"),
        "enabled ik zero weight named");
  chain.enabled = false;
  check(chr::add_ik_chain(&panel, chain).empty(),
        "disabled ik zero weight ok");
  chain.id = "self-ik";
  chain.root_bone_id = "hand-l";
  chain.end_bone_id = "hand-l";
  check(contains(chr::validate_ik_chain(chain),
                 "CharacterIkRootEqualsEnd"),
        "ik root equals end named");
  chain.root_bone_id = "upper-arm-l";
  chain.iterations = 0;
  check(contains(chr::validate_ik_chain(chain), "iterations"),
        "ik iterations zero named");
  chain.iterations = 10;
  chain.tolerance_m = kNan;
  check(contains(chr::validate_ik_chain(chain), "tolerance_m"),
        "ik tolerance nan named");
  // Chain length cap on a 20-bone chain.
  chr::CharacterPanel long_chain;
  (void)chr::add_bone(
      &long_chain, bone("b0", "", chr::BoneKind::Root, 0.3f));
  for (int i = 1; i < 20; ++i)
    (void)chr::add_bone(&long_chain,
                        bone("b" + std::to_string(i),
                             "b" + std::to_string(i - 1),
                             chr::BoneKind::Limb, 0.3f));
  chr::IkChain too_long;
  too_long.id = "long-ik";
  too_long.root_bone_id = "b1";
  too_long.end_bone_id = "b18";
  check(contains(chr::add_ik_chain(&long_chain, too_long),
                 "CharacterIkChainTooLong") &&
            contains(chr::add_ik_chain(&long_chain, too_long),
                     "chain_bones=18"),
        "ik chain too long named");
}

void test_character_transactions_report_serialize() {
  chr::CharacterPanel panel = sample_character_panel();
  check(contains(chr::remove_bone(&panel, "chest"),
                 "CharacterBoneInUseByChild"),
        "remove bone with child named");
  check(chr::remove_bone(&panel, "finger-l").empty(),
        "remove leaf bone ok");
  check(contains(chr::remove_bone(&panel, "hand-l"),
                 "CharacterBoneInUseBySkinVertex") &&
            contains(chr::remove_bone(&panel, "hand-l"),
                     "vertex_id=v-elbow"),
        "remove bone used by skin named");
  check(chr::remove_skin_vertex(&panel, "v-elbow").empty(),
        "remove skin vertex ok");
  check(contains(chr::remove_bone(&panel, "hand-l"),
                 "CharacterBoneInUseByIkChain") &&
            contains(chr::remove_bone(&panel, "hand-l"),
                     "chain_id=arm-ik"),
        "remove bone used by ik named");
  check(chr::remove_ik_chain(&panel, "arm-ik").empty(),
        "remove ik chain ok");
  check(chr::remove_bone(&panel, "hand-l").empty(),
        "remove bone ok after users gone");
  check(contains(chr::remove_bone(&panel, "hand-l"),
                 "CharacterBoneUnknown"),
        "remove missing bone named");
  check(contains(chr::update_bone(&panel, bone("ghost", "hips",
                                               chr::BoneKind::Limb,
                                               0.3f)),
                 "CharacterBoneUnknown"),
        "update unknown bone named");
  const chr::CharacterPanel sample = sample_character_panel();
  const chr::CharacterReport report = chr::report_character(sample);
  check(report.ok() && !report.posed,
        "character report ok, not posed");
  check(report.bone_count == 11 &&
            report.root_bone_id == "hips" &&
            report.max_depth == 6 && report.leaf_count == 3 &&
            report.skin_vertex_count == 2 &&
            report.total_influences == 3 &&
            report.ik_chain_count == 2,
        "character report counts");
  const chr::CharacterReport empty =
      chr::report_character(chr::CharacterPanel{});
  check(empty.ok() && empty.bone_count == 0 &&
            empty.root_bone_id.empty(),
        "empty character report ok");
  chr::CharacterPanel posed = sample;
  posed.posed = true;
  check(contains(chr::validate_panel(posed),
                 "CharacterPosedInDataLayer"),
        "posed claim in data layer named");
  check(contains(chr::pose(sample), "CharacterPoseRefused") &&
            contains(chr::pose(sample), "posed=false") &&
            contains(chr::pose(sample), "NOT_VERIFIED"),
        "pose refused in data layer");
  check(contains(chr::describe_panel(sample), "NOT_VERIFIED") &&
            contains(chr::describe_panel(sample), "posed=false") &&
            contains(chr::describe_panel(sample), "bones=11"),
        "character describe carries caliber");
  check(!chr::kRealSkeletonPlaybackVerified &&
            !chr::kRealWindowVerified,
        "character verified flags false");
  // Deterministic serialisation round-trip.
  const chr::SerializeResult text = chr::serialize_panel(sample);
  check(text.ok() && !text.posed &&
            contains(text.text, "character66-panel v1") &&
            contains(text.text, "posed=false"),
        "character serialize ok with caliber");
  check(chr::serialize_panel(sample).text == text.text,
        "character serialize deterministic");
  chr::CharacterPanel restored;
  check(chr::deserialize_panel(text.text, &restored).empty() &&
            restored == sample,
        "character serialize round-trip exact");
  chr::CharacterPanel target = sample;
  check(contains(chr::deserialize_panel(
                     replaced(text.text, "posed=false",
                              "posed=true"),
                     &target),
                 "CharacterDeserializeInvalid") &&
            contains(chr::deserialize_panel(
                         replaced(text.text, "posed=false",
                                  "posed=true"),
                         &target),
                     "posed_not_false") &&
            target == sample,
        "character deserialize posed tamper named, untouched");
  check(contains(chr::deserialize_panel(text.text + "extra\n",
                                        &target),
                 "trailing_lines") &&
            target == sample,
        "character deserialize trailing lines named");
  check(contains(chr::deserialize_panel(
                     replaced(text.text, "weight=0.600000024",
                              "weight=0.5"),
                     &target),
                 "CharacterSkinWeightsNotNormalized") &&
            target == sample,
        "character deserialize semantic refusal named");
  const chr::SerializeResult empty_text =
      chr::serialize_panel(chr::CharacterPanel{});
  chr::CharacterPanel empty_restored = sample;
  check(empty_text.ok() &&
            chr::deserialize_panel(empty_text.text,
                                   &empty_restored)
                .empty() &&
            empty_restored == chr::CharacterPanel{},
        "empty character round-trip");
  check(contains(chr::serialize_panel(posed).error,
                 "CharacterPosedInDataLayer"),
        "serialize posed panel refused");
}

// ---- Cloth ---------------------------------------------------------
namespace clo = wf::editor::cloth66;

clo::Particle particle(const std::string& id, float x, float y,
                       bool pinned = false) {
  clo::Particle entry;
  entry.id = id;
  entry.x_m = x;
  entry.y_m = y;
  entry.pinned = pinned;
  return entry;
}
clo::Constraint constraint(const std::string& id,
                           const std::string& a,
                           const std::string& b, float rest,
                           float stiffness = 0.9f) {
  clo::Constraint entry;
  entry.id = id;
  entry.a_id = a;
  entry.b_id = b;
  entry.rest_length_m = rest;
  entry.stiffness = stiffness;
  return entry;
}
clo::ClothPanel sample_cloth_panel() {
  clo::ClothPanel panel;
  (void)clo::add_particle(&panel, particle("p00", 0.0f, 1.0f, true));
  (void)clo::add_particle(
      &panel, particle("p10", 0.25f, 1.0f, true));
  (void)clo::add_particle(&panel, particle("p01", 0.0f, 0.75f));
  (void)clo::add_particle(&panel, particle("p11", 0.25f, 0.75f));
  (void)clo::add_constraint(
      &panel, constraint("top", "p00", "p10", 0.25f));
  (void)clo::add_constraint(
      &panel, constraint("left", "p00", "p01", 0.25f));
  (void)clo::add_constraint(
      &panel, constraint("right", "p10", "p11", 0.25f));
  (void)clo::add_constraint(
      &panel, constraint("bottom", "p01", "p11", 0.25f));
  (void)clo::add_constraint(
      &panel, constraint("diag", "p00", "p11", 0.35f, 0.5f));
  clo::Anchor anchor;
  anchor.id = "a00";
  anchor.particle_id = "p00";
  anchor.x_m = 0.0f;
  anchor.y_m = 1.0f;
  (void)clo::add_anchor(&panel, anchor);
  return panel;
}

void test_cloth_field_validation() {
  check(clo::validate_particle(particle("p", 0.0f, 1.0f)).empty(),
        "particle ok");
  clo::Particle entry = particle("bad id!", 0.0f, 1.0f);
  check(contains(clo::validate_particle(entry),
                 "ClothParticleIdInvalid"),
        "particle id named");
  entry = particle("p", 0.0f, 1.0f);
  entry.mass_kg = 0.0f;
  check(contains(clo::validate_particle(entry),
                 "ClothFieldOutOfRange") &&
            contains(clo::validate_particle(entry), "mass_kg") &&
            contains(clo::validate_particle(entry), "id=p"),
        "particle mass zero named with id and field");
  entry = particle("p", kInf, 1.0f);
  check(contains(clo::validate_particle(entry), "x_m"),
        "particle x inf named");
  clo::Constraint link = constraint("c", "p", "p", 0.25f);
  check(contains(clo::validate_constraint(link),
                 "ClothConstraintSelf"),
        "constraint self named");
  link = constraint("c", "a", "b", 0.25f, 0.0f);
  check(contains(clo::validate_constraint(link), "stiffness"),
        "constraint stiffness zero named");
  link = constraint("c", "a", "b", -1.0f);
  check(contains(clo::validate_constraint(link), "rest_length_m"),
        "constraint rest length negative named");
  link = constraint("c", "a", "b", 0.25f);
  link.damping = 1.5f;
  check(contains(clo::validate_constraint(link), "damping"),
        "constraint damping over one named");
  clo::Anchor anchor;
  anchor.id = "a";
  anchor.particle_id = "p";
  anchor.radius_m = 0.0f;
  check(contains(clo::validate_anchor(anchor), "radius_m"),
        "anchor radius zero named");
  anchor.radius_m = 0.05f;
  anchor.strength = 0.0f;
  check(contains(clo::validate_anchor(anchor), "strength"),
        "anchor strength zero named");
  check(std::string(clo::cloth_kind_name(clo::ClothKind::Rope)) ==
            "rope",
        "cloth kind names");
}

void test_cloth_settings_and_wind() {
  clo::ClothSettings settings;
  check(clo::validate_settings(settings).empty(),
        "cloth settings default ok");
  check(near(clo::wind_direction_length(settings.wind), 1.0),
        "wind direction length arithmetic");
  settings.gravity_mps2 = 9.81f;
  check(contains(clo::validate_settings(settings),
                 "gravity_mps2"),
        "positive gravity named");
  settings = clo::ClothSettings{};
  settings.iterations = 0;
  check(contains(clo::validate_settings(settings), "iterations"),
        "iterations zero named");
  settings = clo::ClothSettings{};
  settings.substeps = 17;
  check(contains(clo::validate_settings(settings), "substeps"),
        "substeps over cap named");
  settings = clo::ClothSettings{};
  settings.damping = 1.0f;
  check(contains(clo::validate_settings(settings), "damping") &&
            contains(clo::validate_settings(settings),
                     "exclusive_high=true"),
        "damping one named exclusive high");
  settings = clo::ClothSettings{};
  settings.self_collision = true;
  settings.thickness_m = 0.0005f;
  check(contains(clo::validate_settings(settings),
                 "ClothSelfCollisionThicknessTooThin"),
        "self-collision too thin named");
  settings.thickness_m = 0.01f;
  check(clo::validate_settings(settings).empty(),
        "self-collision thick enough ok");
  settings = clo::ClothSettings{};
  settings.wind.direction_x = 1.0f;
  settings.wind.direction_y = 1.0f;
  check(contains(clo::validate_settings(settings),
                 "ClothWindDirectionNotUnit"),
        "non-unit wind direction named");
  settings.wind.direction_x = 0.6f;
  settings.wind.direction_y = 0.8f;
  check(clo::validate_settings(settings).empty(),
        "unit diagonal wind ok");
  settings.wind.speed_mps = 0.0f;
  check(contains(clo::validate_settings(settings),
                 "ClothWindGustWithoutSpeed"),
        "gust without wind speed named");
  settings.wind.gustiness = 0.0f;
  check(clo::validate_settings(settings).empty(),
        "calm wind ok");
  settings.wind.speed_mps = 61.0f;
  check(contains(clo::validate_settings(settings), "speed_mps"),
        "wind speed over cap named");
  settings = clo::ClothSettings{};
  settings.wind.turbulence = kNan;
  check(contains(clo::validate_settings(settings), "turbulence"),
        "wind turbulence nan named");
}

void test_cloth_structure_validation() {
  clo::ClothPanel panel = sample_cloth_panel();
  check(clo::validate_panel(panel).empty(),
        "sample cloth panel valid");
  check(panel.particles.size() == 4 &&
            panel.constraints.size() == 5 &&
            panel.anchors.size() == 1,
        "sample cloth counts");
  check(clo::particle_degree(panel, "p00") == 3 &&
            clo::particle_degree(panel, "p01") == 2,
        "particle degree arithmetic");
  check(near(clo::particle_distance_m(*panel.find_particle("p00"),
                                      *panel.find_particle("p11")),
             0.35355, 1e-4),
        "particle distance arithmetic");
  const clo::ClothPanel before = panel;
  check(contains(clo::add_particle(&panel,
                                   particle("p00", 1.0f, 1.0f)),
                 "ClothParticleIdDuplicate"),
        "duplicate particle id named");
  check(contains(clo::add_constraint(
                     &panel, constraint("diag2", "p11", "p00", 0.35f)),
                 "ClothConstraintDuplicatePair"),
        "duplicate constraint pair reversed named");
  check(contains(clo::add_constraint(
                     &panel, constraint("top", "p01", "p10", 0.35f)),
                 "ClothConstraintIdDuplicate"),
        "duplicate constraint id named");
  check(contains(clo::add_constraint(
                     &panel, constraint("ghost-c", "p00", "ghost",
                                        0.25f)),
                 "ClothConstraintEndpointUnknown") &&
            contains(clo::add_constraint(
                         &panel,
                         constraint("ghost-c", "p00", "ghost",
                                    0.25f)),
                     "b_id=ghost"),
        "dangling constraint endpoint named");
  check(contains(clo::add_constraint(
                     &panel, constraint("cross", "p10", "p01", 2.0f)),
                 "ClothConstraintRestLengthMismatch") &&
            contains(clo::add_constraint(
                         &panel,
                         constraint("cross", "p10", "p01", 2.0f)),
                     "allowed_ratio=0.5..2"),
        "rest length mismatch named");
  check(panel == before,
        "refused cloth adds leave panel untouched");
  // Coincident endpoints.
  clo::ClothPanel coincident;
  (void)clo::add_particle(&coincident,
                          particle("a", 0.0f, 1.0f, true));
  (void)clo::add_particle(&coincident, particle("b", 0.0f, 1.0f));
  check(contains(clo::add_constraint(
                     &coincident, constraint("c", "a", "b", 0.25f)),
                 "ClothConstraintEndpointsCoincident"),
        "coincident constraint endpoints named");
  // Unanchored cloth: constraint with nothing pinned.
  clo::ClothPanel free_cloth;
  (void)clo::add_particle(&free_cloth, particle("a", 0.0f, 1.0f));
  (void)clo::add_particle(&free_cloth,
                          particle("b", 0.25f, 1.0f));
  check(contains(clo::add_constraint(
                     &free_cloth, constraint("c", "a", "b", 0.25f)),
                 "ClothUnanchored"),
        "unanchored cloth named");
  check(free_cloth.constraints.empty(),
        "refused unanchored constraint leaves panel");
  clo::Particle pinned_a = particle("a", 0.0f, 1.0f, true);
  check(clo::update_particle(&free_cloth, pinned_a).empty() &&
            clo::add_constraint(&free_cloth,
                                constraint("c", "a", "b", 0.25f))
                .empty(),
        "pinned cloth constraint ok");
  // Anchors.
  clo::Anchor anchor;
  anchor.id = "a01";
  anchor.particle_id = "p01";  // not pinned
  anchor.y_m = 0.75f;
  check(contains(clo::add_anchor(&panel, anchor),
                 "ClothAnchorParticleNotPinned"),
        "anchor on unpinned particle named");
  anchor.particle_id = "p10";
  anchor.x_m = 5.0f;
  anchor.y_m = 1.0f;
  check(contains(clo::add_anchor(&panel, anchor),
                 "ClothAnchorParticleOutsideRadius"),
        "anchor particle outside radius named");
  anchor.x_m = 0.25f;
  check(clo::add_anchor(&panel, anchor).empty(),
        "second anchor on other particle ok");
  clo::Anchor again = anchor;
  again.id = "a10-again";
  check(contains(clo::add_anchor(&panel, again),
                 "ClothAnchorDuplicateParticle"),
        "second anchor on same particle named");
  anchor.particle_id = "ghost";
  anchor.id = "a-ghost";
  check(contains(clo::add_anchor(&panel, anchor),
                 "ClothAnchorParticleUnknown"),
        "dangling anchor particle named");
  // Rope branching: sample cloth has degree-3 p00.
  clo::ClothSettings rope = panel.settings;
  rope.kind = clo::ClothKind::Rope;
  const clo::ClothPanel rope_before = panel;
  check(contains(clo::set_settings(&panel, rope),
                 "ClothRopeBranching") &&
            contains(clo::set_settings(&panel, rope), "id=p00") &&
            panel == rope_before,
        "rope branching named, settings untouched");
  clo::ClothPanel rope_panel;
  rope_panel.settings.kind = clo::ClothKind::Rope;
  (void)clo::add_particle(&rope_panel,
                          particle("r0", 0.0f, 1.0f, true));
  (void)clo::add_particle(&rope_panel, particle("r1", 0.0f, 0.75f));
  (void)clo::add_particle(&rope_panel, particle("r2", 0.0f, 0.5f));
  (void)clo::add_constraint(
      &rope_panel, constraint("s0", "r0", "r1", 0.25f));
  check(clo::add_constraint(&rope_panel,
                            constraint("s1", "r1", "r2", 0.25f))
            .empty() &&
            clo::validate_panel(rope_panel).empty(),
        "rope chain ok");
}

void test_cloth_transactions_report_serialize() {
  clo::ClothPanel panel = sample_cloth_panel();
  const clo::ClothPanel before = panel;
  clo::Particle moved = particle("p11", 2.0f, 0.75f);
  check(contains(clo::update_particle(&panel, moved),
                 "ClothConstraintRestLengthMismatch"),
        "update particle stranding constraint named");
  check(panel == before, "refused particle update leaves panel");
  clo::Particle unpinned = particle("p00", 0.0f, 1.0f, false);
  check(contains(clo::update_particle(&panel, unpinned),
                 "ClothAnchorParticleNotPinned"),
        "unpin anchored particle named");
  check(contains(clo::remove_particle(&panel, "p00"),
                 "ClothParticleInUseByConstraint"),
        "remove particle used by constraint named");
  check(clo::remove_anchor(&panel, "a00").empty(),
        "remove anchor ok");
  check(contains(clo::remove_anchor(&panel, "a00"),
                 "ClothAnchorUnknown"),
        "remove missing anchor named");
  check(contains(clo::update_constraint(
                     &panel, constraint("ghost", "p00", "p10", 0.25f)),
                 "ClothConstraintUnknown"),
        "update unknown constraint named");
  check(clo::remove_constraint(&panel, "diag").empty(),
        "remove constraint ok");
  check(contains(clo::remove_constraint(&panel, "diag"),
                 "ClothConstraintUnknown"),
        "remove missing constraint named");
  const clo::ClothPanel sample = sample_cloth_panel();
  const clo::ClothReport report = clo::report_cloth(sample);
  check(report.ok() && !report.simulated,
        "cloth report ok, not simulated");
  check(report.particle_count == 4 && report.pinned_count == 2 &&
            report.constraint_count == 5 &&
            report.anchor_count == 1,
        "cloth report counts");
  check(near(report.total_mass_kg, 0.4) &&
            near(report.total_rest_length_m, 1.35) &&
            near(report.average_stiffness, 0.82) &&
            near(report.wind_speed_mps, 3.0),
        "cloth report arithmetic");
  const clo::ClothReport empty =
      clo::report_cloth(clo::ClothPanel{});
  check(empty.ok() && empty.particle_count == 0 &&
            near(empty.average_stiffness, 0.0),
        "empty cloth report ok");
  clo::ClothPanel simulated = sample;
  simulated.simulated = true;
  check(contains(clo::validate_panel(simulated),
                 "ClothSimulatedInDataLayer"),
        "simulated claim in data layer named");
  check(contains(clo::simulate(sample), "ClothSimulateRefused") &&
            contains(clo::simulate(sample), "simulated=false") &&
            contains(clo::simulate(sample), "NOT_VERIFIED"),
        "simulate refused in data layer");
  check(contains(clo::describe_panel(sample), "NOT_VERIFIED") &&
            contains(clo::describe_panel(sample),
                     "simulated=false") &&
            contains(clo::describe_panel(sample), "pinned=2"),
        "cloth describe carries caliber");
  check(!clo::kRealClothSimulationVerified &&
            !clo::kRealWindowVerified,
        "cloth verified flags false");
  const clo::SerializeResult text = clo::serialize_panel(sample);
  check(text.ok() && !text.simulated &&
            contains(text.text, "cloth66-panel v1") &&
            contains(text.text, "simulated=false") &&
            contains(text.text, "kind=cloth"),
        "cloth serialize ok with caliber");
  check(clo::serialize_panel(sample).text == text.text,
        "cloth serialize deterministic");
  clo::ClothPanel restored;
  check(clo::deserialize_panel(text.text, &restored).empty() &&
            restored == sample,
        "cloth serialize round-trip exact");
  clo::ClothPanel target = sample;
  check(contains(clo::deserialize_panel(
                     replaced(text.text, "simulated=false",
                              "simulated=true"),
                     &target),
                 "simulated_not_false") &&
            target == sample,
        "cloth deserialize simulated tamper named, untouched");
  check(contains(clo::deserialize_panel(text.text + "extra\n",
                                        &target),
                 "trailing_lines") &&
            target == sample,
        "cloth deserialize trailing lines named");
  check(contains(clo::deserialize_panel(
                     replaced(text.text, "kind=cloth", "kind=rope"),
                     &target),
                 "ClothRopeBranching") &&
            target == sample,
        "cloth deserialize semantic refusal named");
  const clo::SerializeResult empty_text =
      clo::serialize_panel(clo::ClothPanel{});
  clo::ClothPanel empty_restored = sample;
  check(empty_text.ok() &&
            clo::deserialize_panel(empty_text.text, &empty_restored)
                .empty() &&
            empty_restored == clo::ClothPanel{},
        "empty cloth round-trip");
}

// ---- Destruction ---------------------------------------------------
namespace des = wf::editor::destruction66;

des::Fragment fragment(const std::string& id,
                       const std::string& parent,
                       des::Material material, float volume,
                       float mass) {
  des::Fragment entry;
  entry.id = id;
  entry.parent_id = parent;
  entry.material = material;
  entry.volume_m3 = volume;
  entry.mass_kg = mass;
  return entry;
}
des::Connection connection(const std::string& id,
                           const std::string& a,
                           const std::string& b, float strength,
                           float break_impulse) {
  des::Connection entry;
  entry.id = id;
  entry.a_id = a;
  entry.b_id = b;
  entry.strength_n = strength;
  entry.break_impulse_ns = break_impulse;
  return entry;
}
des::Trigger trigger(const std::string& id,
                     const std::string& fragment_id,
                     float threshold) {
  des::Trigger entry;
  entry.id = id;
  entry.fragment_id = fragment_id;
  entry.threshold_impulse_ns = threshold;
  return entry;
}
des::DestructionPanel sample_destruction_panel() {
  des::DestructionPanel panel;
  (void)des::add_fragment(&panel, fragment("crate", "",
                                           des::Material::Wood,
                                           0.5f, 300.0f));
  (void)des::add_fragment(&panel, fragment("lid", "crate",
                                           des::Material::Wood,
                                           0.1f, 60.0f));
  (void)des::add_fragment(&panel, fragment("plank-l", "crate",
                                           des::Material::Wood,
                                           0.1f, 50.0f));
  (void)des::add_fragment(&panel, fragment("plank-r", "crate",
                                           des::Material::Wood,
                                           0.1f, 50.0f));
  (void)des::add_fragment(&panel, fragment("barrel", "",
                                           des::Material::Metal,
                                           0.2f, 1600.0f));
  (void)des::add_connection(
      &panel, connection("lid-plank-l", "lid", "plank-l", 800.0f,
                         400.0f));
  (void)des::add_connection(
      &panel, connection("planks", "plank-l", "plank-r", 1200.0f,
                         600.0f));
  (void)des::add_connection(
      &panel, connection("lid-plank-r", "lid", "plank-r", 800.0f,
                         400.0f));
  (void)des::add_trigger(&panel, trigger("lid-hit", "lid", 100.0f));
  (void)des::add_trigger(
      &panel, trigger("plank-hit", "plank-l", 200.0f));
  return panel;
}

void test_destruction_field_validation() {
  check(des::validate_fragment(fragment("crate", "",
                                        des::Material::Wood, 0.5f,
                                        300.0f))
            .empty(),
        "wood fragment ok");
  des::Fragment entry = fragment("bad id!", "", des::Material::Wood,
                                 0.5f, 300.0f);
  check(contains(des::validate_fragment(entry),
                 "DestructionFragmentIdInvalid"),
        "fragment id named");
  entry = fragment("crate", "crate", des::Material::Wood, 0.5f,
                   300.0f);
  check(contains(des::validate_fragment(entry),
                 "DestructionFragmentParentSelf"),
        "fragment self parent named");
  entry = fragment("crate", "", des::Material::Wood, 0.0f, 300.0f);
  check(contains(des::validate_fragment(entry),
                 "DestructionFieldOutOfRange") &&
            contains(des::validate_fragment(entry), "volume_m3"),
        "fragment volume zero named");
  entry = fragment("pane", "", des::Material::Glass, 0.1f, 780.0f);
  check(contains(des::validate_fragment(entry),
                 "DestructionDensityOutsideMaterialBand") &&
            contains(des::validate_fragment(entry),
                     "material=glass") &&
            contains(des::validate_fragment(entry),
                     "density_kg_m3=7800"),
        "glass at steel density named");
  entry = fragment("beam", "", des::Material::Metal, 0.1f, 780.0f);
  check(des::validate_fragment(entry).empty() &&
            near(des::fragment_density_kg_m3(entry), 7800.0),
        "steel density arithmetic ok");
  entry.mass_kg = kNan;
  check(contains(des::validate_fragment(entry), "mass_kg"),
        "fragment mass nan named");
  des::Connection link =
      connection("c", "a", "a", 1000.0f, 500.0f);
  check(contains(des::validate_connection(link),
                 "DestructionConnectionSelf"),
        "connection self named");
  link = connection("c", "a", "b", 0.0f, 500.0f);
  check(contains(des::validate_connection(link), "strength_n"),
        "connection strength zero named");
  link = connection("c", "a", "b", 1000.0f, kInf);
  check(contains(des::validate_connection(link),
                 "break_impulse_ns"),
        "connection break impulse inf named");
  des::Trigger entry_trigger = trigger("t", "lid", 0.0f);
  check(contains(des::validate_trigger(entry_trigger),
                 "threshold_impulse_ns"),
        "trigger threshold zero named");
  entry_trigger = trigger("t", "lid", 100.0f);
  entry_trigger.damage_multiplier = 0.0f;
  check(contains(des::validate_trigger(entry_trigger),
                 "DestructionTriggerEnabledWithZeroMultiplier"),
        "enabled trigger zero multiplier named");
  entry_trigger.enabled = false;
  check(des::validate_trigger(entry_trigger).empty(),
        "disabled trigger zero multiplier ok");
  des::DestructionSettings settings;
  check(des::validate_settings(settings).empty(),
        "destruction settings default ok");
  settings.max_debris_count = 0;
  check(contains(des::validate_settings(settings),
                 "max_debris_count"),
        "debris cap zero named");
  settings = des::DestructionSettings{};
  settings.debris_lifetime_s = 301.0f;
  check(contains(des::validate_settings(settings),
                 "debris_lifetime_s"),
        "debris lifetime over cap named");
  settings = des::DestructionSettings{};
  settings.gravity_scale = -1.0f;
  check(contains(des::validate_settings(settings),
                 "gravity_scale"),
        "gravity scale negative named");
  check(std::string(des::material_name(des::Material::Concrete)) ==
            "concrete",
        "material names");
}

void test_destruction_structure_validation() {
  des::DestructionPanel panel = sample_destruction_panel();
  check(des::validate_panel(panel).empty(),
        "sample destruction panel valid");
  check(panel.fragments.size() == 5 &&
            panel.connections.size() == 3 &&
            panel.triggers.size() == 2,
        "sample destruction counts");
  check(des::fragment_depth(panel, "crate") == 0 &&
            des::fragment_depth(panel, "lid") == 1 &&
            des::fragment_depth(panel, "ghost") == -1,
        "fragment depth arithmetic");
  check(des::is_descendant(panel, "crate", "lid") &&
            !des::is_descendant(panel, "lid", "crate"),
        "fragment descendant relation");
  const des::DestructionPanel before = panel;
  check(contains(des::add_fragment(
                     &panel, fragment("lid", "crate",
                                      des::Material::Wood, 0.1f,
                                      60.0f)),
                 "DestructionFragmentIdDuplicate"),
        "duplicate fragment id named");
  check(contains(des::add_fragment(
                     &panel, fragment("shard", "ghost",
                                      des::Material::Wood, 0.1f,
                                      60.0f)),
                 "DestructionFragmentParentUnknown") &&
            contains(des::add_fragment(
                         &panel,
                         fragment("shard", "ghost",
                                  des::Material::Wood, 0.1f,
                                  60.0f)),
                     "parent_id=ghost"),
        "dangling fragment parent named");
  check(contains(des::add_connection(
                     &panel,
                     connection("crate-lid", "crate", "lid", 900.0f,
                                450.0f)),
                 "DestructionConnectionAncestorPair"),
        "ancestor connection named");
  check(contains(des::add_connection(
                     &panel,
                     connection("planks-2", "plank-r", "plank-l",
                                900.0f, 450.0f)),
                 "DestructionConnectionDuplicatePair"),
        "duplicate connection pair reversed named");
  check(contains(des::add_connection(
                     &panel,
                     connection("ghost-c", "lid", "ghost", 900.0f,
                                450.0f)),
                 "DestructionConnectionEndpointUnknown"),
        "dangling connection endpoint named");
  check(contains(des::add_trigger(&panel,
                                  trigger("lid-smash", "lid",
                                          401.0f)),
                 "DestructionTriggerThresholdOverConnection") &&
            contains(des::add_trigger(
                         &panel, trigger("lid-smash", "lid", 401.0f)),
                     "break_impulse_ns=400"),
        "trigger threshold over weakest connection named");
  check(des::add_trigger(&panel, trigger("lid-edge", "lid", 400.0f))
            .empty(),
        "trigger threshold at weakest connection ok");
  check(contains(des::add_trigger(&panel,
                                  trigger("lid-again", "lid",
                                          100.0f)),
                 "DestructionTriggerDuplicateThreshold"),
        "duplicate trigger threshold named");
  check(contains(des::add_trigger(&panel,
                                  trigger("ghost-t", "ghost",
                                          100.0f)),
                 "DestructionTriggerFragmentUnknown"),
        "dangling trigger fragment named");
  // Debris cap below the fragment count.
  des::DestructionSettings tight = panel.settings;
  tight.max_debris_count = 4;
  check(contains(des::set_settings(&panel, tight),
                 "DestructionDebrisOverCap") &&
            contains(des::set_settings(&panel, tight),
                     "fragments=5"),
        "debris cap under fragment count named");
  tight.max_debris_count = 5;
  check(des::set_settings(&panel, tight).empty(),
        "debris cap at fragment count ok");
  check(contains(des::add_fragment(
                     &panel, fragment("extra", "",
                                      des::Material::Wood, 0.1f,
                                      60.0f)),
                 "DestructionDebrisOverCap"),
        "fragment over debris cap named");
  check(panel.fragments.size() == before.fragments.size(),
        "refused debris adds leave fragment count");
  // Parent cycle authored directly.
  des::DestructionPanel cyclic;
  cyclic.fragments.push_back(
      fragment("a", "b", des::Material::Wood, 0.1f, 60.0f));
  cyclic.fragments.push_back(
      fragment("b", "a", des::Material::Wood, 0.1f, 60.0f));
  check(contains(des::validate_panel(cyclic),
                 "DestructionFragmentParentCycle"),
        "fragment parent cycle named");
  // Depth cap: root plus a 19-fragment chain.
  des::DestructionPanel deep;
  deep.fragments.push_back(
      fragment("f0", "", des::Material::Wood, 0.1f, 60.0f));
  for (int i = 1; i < 20; ++i)
    deep.fragments.push_back(fragment(
        "f" + std::to_string(i), "f" + std::to_string(i - 1),
        des::Material::Wood, 0.1f, 60.0f));
  check(contains(des::validate_panel(deep),
                 "DestructionFragmentDepthOverCap") &&
            contains(des::validate_panel(deep), "max=16"),
        "fragment depth over cap named");
  // Children cap: one root, 65 children.
  des::DestructionPanel wide;
  wide.fragments.push_back(
      fragment("root", "", des::Material::Wood, 0.5f, 300.0f));
  for (int i = 0; i < 65; ++i)
    wide.fragments.push_back(fragment(
        "c" + std::to_string(i), "root", des::Material::Wood,
        0.1f, 60.0f));
  check(contains(des::validate_panel(wide),
                 "DestructionFragmentChildrenOverCap") &&
            contains(des::validate_panel(wide), "children=65"),
        "fragment children over cap named");
  // Weakening a connection strands an existing trigger.
  des::DestructionPanel stranded = sample_destruction_panel();
  const des::DestructionPanel stranded_before = stranded;
  des::Connection weakened =
      *stranded.find_connection("lid-plank-l");
  weakened.break_impulse_ns = 50.0f;
  check(contains(des::update_connection(&stranded, weakened),
                 "DestructionTriggerThresholdOverConnection"),
        "weakening connection stranding trigger named");
  check(stranded == stranded_before,
        "refused connection update leaves panel");
}

void test_destruction_transactions_report_serialize() {
  des::DestructionPanel panel = sample_destruction_panel();
  check(contains(des::remove_fragment(&panel, "crate"),
                 "DestructionFragmentInUseByChild"),
        "remove fragment with child named");
  check(contains(des::remove_fragment(&panel, "lid"),
                 "DestructionFragmentInUseByConnection"),
        "remove fragment used by connection named");
  check(des::add_trigger(&panel, trigger("barrel-hit", "barrel",
                                         100.0f))
            .empty(),
        "add trigger on unconnected fragment ok");
  check(contains(des::remove_fragment(&panel, "barrel"),
                 "DestructionFragmentInUseByTrigger") &&
            contains(des::remove_fragment(&panel, "barrel"),
                     "trigger_id=barrel-hit"),
        "remove fragment used by trigger named");
  check(des::remove_trigger(&panel, "barrel-hit").empty(),
        "remove trigger ok");
  check(des::remove_fragment(&panel, "barrel").empty(),
        "remove fragment ok after trigger gone");
  check(contains(des::remove_fragment(&panel, "barrel"),
                 "DestructionFragmentUnknown"),
        "remove missing fragment named");
  check(contains(des::update_fragment(
                     &panel, fragment("ghost", "",
                                      des::Material::Wood, 0.1f,
                                      60.0f)),
                 "DestructionFragmentUnknown"),
        "update unknown fragment named");
  check(des::remove_connection(&panel, "planks").empty(),
        "remove connection ok");
  check(contains(des::remove_connection(&panel, "planks"),
                 "DestructionConnectionUnknown"),
        "remove missing connection named");
  const des::DestructionPanel sample = sample_destruction_panel();
  const des::DestructionReport report =
      des::report_destruction(sample);
  check(report.ok() && !report.fractured,
        "destruction report ok, not fractured");
  check(report.fragment_count == 5 && report.root_count == 2 &&
            report.leaf_count == 4 && report.max_depth == 1 &&
            report.connection_count == 3 &&
            report.trigger_count == 2 &&
            report.max_debris_count == 256,
        "destruction report counts");
  check(near(report.total_mass_kg, 2060.0) &&
            near(report.total_volume_m3, 1.0) &&
            report.weakest_connection_id == "lid-plank-l" &&
            near(report.weakest_strength_n, 800.0),
        "destruction report arithmetic and weakest tie");
  const des::DestructionReport empty =
      des::report_destruction(des::DestructionPanel{});
  check(empty.ok() && empty.fragment_count == 0 &&
            empty.weakest_connection_id.empty(),
        "empty destruction report ok");
  des::DestructionPanel fractured = sample;
  fractured.fractured = true;
  check(contains(des::validate_panel(fractured),
                 "DestructionFracturedInDataLayer"),
        "fractured claim in data layer named");
  check(contains(des::fracture(sample),
                 "DestructionFractureRefused") &&
            contains(des::fracture(sample), "fractured=false") &&
            contains(des::fracture(sample), "NOT_VERIFIED"),
        "fracture refused in data layer");
  check(contains(des::describe_panel(sample), "NOT_VERIFIED") &&
            contains(des::describe_panel(sample),
                     "fractured=false") &&
            contains(des::describe_panel(sample), "roots=2"),
        "destruction describe carries caliber");
  check(!des::kRealDestructionSimulationVerified &&
            !des::kRealWindowVerified,
        "destruction verified flags false");
  const des::SerializeResult text = des::serialize_panel(sample);
  check(text.ok() && !text.fractured &&
            contains(text.text, "destruction66-panel v1") &&
            contains(text.text, "fractured=false") &&
            contains(text.text, "max_debris_count=256"),
        "destruction serialize ok with caliber");
  check(des::serialize_panel(sample).text == text.text,
        "destruction serialize deterministic");
  des::DestructionPanel restored;
  check(des::deserialize_panel(text.text, &restored).empty() &&
            restored == sample,
        "destruction serialize round-trip exact");
  des::DestructionPanel target = sample;
  check(contains(des::deserialize_panel(
                     replaced(text.text, "fractured=false",
                              "fractured=true"),
                     &target),
                 "fractured_not_false") &&
            target == sample,
        "destruction deserialize fractured tamper named");
  check(contains(des::deserialize_panel(text.text + "extra\n",
                                        &target),
                 "trailing_lines") &&
            target == sample,
        "destruction deserialize trailing lines named");
  check(contains(des::deserialize_panel(
                     replaced(text.text, "max_debris_count=256",
                              "max_debris_count=4"),
                     &target),
                 "DestructionDebrisOverCap") &&
            target == sample,
        "destruction deserialize semantic refusal named");
  const des::SerializeResult empty_text =
      des::serialize_panel(des::DestructionPanel{});
  des::DestructionPanel empty_restored = sample;
  check(empty_text.ok() &&
            des::deserialize_panel(empty_text.text, &empty_restored)
                .empty() &&
            empty_restored == des::DestructionPanel{},
        "empty destruction round-trip");
}

}  // namespace

int main() {
  test_character_bone_validation();
  test_character_hierarchy_validation();
  test_character_skin_and_ik();
  test_character_transactions_report_serialize();
  test_cloth_field_validation();
  test_cloth_settings_and_wind();
  test_cloth_structure_validation();
  test_cloth_transactions_report_serialize();
  test_destruction_field_validation();
  test_destruction_structure_validation();
  test_destruction_transactions_report_serialize();
  std::printf("editor66 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
