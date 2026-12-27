// One-hundred-forty-third cut B group: skeleton
// skin-weight painting (editor_skinweight143.h),
// mounted as a section of the existing Character
// Skeleton panel (panels80 draw_character_skeleton
// over character66) below the IK chains. Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - normalisation: prune below epsilon, cap at
//     four influences truncating the smallest,
//     renormalise to sum one, zero-weight and
//     locked-remainder refusals by name, locked
//     weights never change;
//   - brush strokes add / subtract / smooth /
//     replace with radius, falloff and strength
//     over authored vertex positions, locked-bone
//     and cap / zero guards counted per vertex,
//     every refusal transactional byte-identical;
//   - load from / apply to the character66 panel
//     skin vertices, dangling bone rows named and
//     apply refused, panel-only vertices untouched;
//   - strict serialization round-trip and named
//     malformed-text refusals;
//   - headless Character Skeleton panel frames
//     (the real draw_character_skeleton with the
//     painting section inside) CPU-rasterized to
//     PNG evidence.
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: no real mesh import (positions
// authored / grid-seeded), weight persistence
// NOT_DONE; real window / real click / GPU
// NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor143.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance143-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_panels80.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_skinweight143.h"
#include "weftforge/editor/ui_context.h"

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
bool near(double a, double b, double eps = 1e-9) {
  return std::fabs(a - b) <= eps;
}

namespace sw = wf::editor::skinweight143;
namespace cha66 = wf::editor::character66;
namespace p80 = wf::editor::panels80;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

cha66::Bone make_bone(const char* id, const char* parent,
                      cha66::BoneKind kind, float length_m) {
  cha66::Bone bone;
  bone.id = id;
  bone.parent_id = parent;
  bone.kind = kind;
  bone.length_m = length_m;
  bone.offset_y_m = 0.0f;
  return bone;
}

// root -> spine -> arm_l -> hand_l -> finger_l,
// two panel skin vertices and one IK chain.
cha66::CharacterPanel make_panel() {
  cha66::CharacterPanel panel;
  check(cha66::add_bone(&panel,
                        make_bone("root", "",
                                  cha66::BoneKind::Root,
                                  0.3f))
            .empty(),
        "fixture root");
  check(cha66::add_bone(&panel,
                        make_bone("spine", "root",
                                  cha66::BoneKind::Spine,
                                  0.3f))
            .empty(),
        "fixture spine");
  check(cha66::add_bone(&panel,
                        make_bone("arm_l", "spine",
                                  cha66::BoneKind::Limb,
                                  0.4f))
            .empty(),
        "fixture arm");
  check(cha66::add_bone(&panel,
                        make_bone("hand_l", "arm_l",
                                  cha66::BoneKind::Limb,
                                  0.25f))
            .empty(),
        "fixture hand");
  check(cha66::add_bone(&panel,
                        make_bone("finger_l", "hand_l",
                                  cha66::BoneKind::Finger,
                                  0.08f))
            .empty(),
        "fixture finger");
  cha66::SkinVertex vertex;
  vertex.id = "vertex_arm";
  cha66::SkinInfluence arm;
  arm.bone_id = "arm_l";
  arm.weight = 0.6f;
  vertex.influences.push_back(arm);
  cha66::SkinInfluence hand;
  hand.bone_id = "hand_l";
  hand.weight = 0.4f;
  vertex.influences.push_back(hand);
  check(cha66::add_skin_vertex(&panel, vertex).empty(),
        "fixture skin vertex");
  cha66::SkinVertex root_vertex;
  root_vertex.id = "vertex_root";
  cha66::SkinInfluence root;
  root.bone_id = "root";
  root.weight = 1.0f;
  root_vertex.influences.push_back(root);
  check(cha66::add_skin_vertex(&panel, root_vertex).empty(),
        "fixture root vertex");
  cha66::IkChain chain;
  chain.id = "ik_arm";
  chain.root_bone_id = "spine";
  chain.end_bone_id = "hand_l";
  check(cha66::add_ik_chain(&panel, chain).empty(),
        "fixture ik chain");
  return panel;
}

sw::Influence143 influence(const char* bone, double weight) {
  sw::Influence143 entry;
  entry.bone_id = bone;
  entry.weight = weight;
  return entry;
}

sw::PaintVertex143 paint_vertex(
    const char* id, double x, double y, double z,
    const std::vector<sw::Influence143>& influences) {
  sw::PaintVertex143 vertex;
  vertex.id = id;
  vertex.x_m = x;
  vertex.y_m = y;
  vertex.z_m = z;
  vertex.influences = influences;
  return vertex;
}

// v0 at origin arm .6 / hand .4, v1 at x=.1
// arm .5 / spine .5, v2 at x=1 spine 1.
sw::State143 make_state(const cha66::CharacterPanel& panel) {
  sw::State143 state;
  std::vector<sw::Influence143> v0;
  v0.push_back(influence("arm_l", 0.6));
  v0.push_back(influence("hand_l", 0.4));
  check(sw::add_vertex143(
            &state, panel,
            paint_vertex("v0", 0.0, 0.0, 0.0, v0))
            .empty(),
        "fixture v0");
  std::vector<sw::Influence143> v1;
  v1.push_back(influence("arm_l", 0.5));
  v1.push_back(influence("spine", 0.5));
  check(sw::add_vertex143(
            &state, panel,
            paint_vertex("v1", 0.1, 0.0, 0.0, v1))
            .empty(),
        "fixture v1");
  std::vector<sw::Influence143> v2;
  v2.push_back(influence("spine", 1.0));
  check(sw::add_vertex143(
            &state, panel,
            paint_vertex("v2", 1.0, 0.0, 0.0, v2))
            .empty(),
        "fixture v2");
  return state;
}

void set_brush(sw::State143* state, sw::BrushMode143 mode,
               const char* bone, double radius,
               double strength, sw::Falloff143 falloff) {
  sw::Brush143 brush = state->brush;
  brush.mode = mode;
  brush.bone_id = bone;
  brush.center_x_m = 0.0;
  brush.center_y_m = 0.0;
  brush.center_z_m = 0.0;
  brush.radius_m = radius;
  brush.strength = strength;
  brush.falloff = falloff;
  check(sw::set_brush143(state, brush).empty(),
        "fixture set brush");
}

double weight_of(const sw::State143& state, const char* id,
                 const char* bone) {
  const sw::PaintVertex143* vertex =
      sw::find_vertex143(state, id);
  check(vertex != nullptr, "weight_of vertex exists");
  return vertex == nullptr
             ? -1.0
             : sw::bone_weight143(*vertex, bone);
}

void test_verdict_and_normalize() {
  check(!sw::kRealWindowVerified &&
            !sw::kRealClickVerified && !sw::kGpuVerified &&
            !sw::kRegisteredAsPanel &&
            sw::kEmbeddedInCharacterSkeleton &&
            sw::kEditorAppMounted && !sw::kPersistenceDone &&
            !sw::kMeshImportDone &&
            sw::kAppPanelCount143 == 68 &&
            !sw::kA3Authorized && !sw::kBeyondUeClaimed,
        "143 verdict flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(sw::claim_real_gpu143(),
                 "RealGpuNotVerified"),
        "real GPU claim refused by name");

  const std::vector<std::string> no_locks;
  std::vector<sw::Influence143> raw;
  raw.push_back(influence("arm_l", 2.0));
  raw.push_back(influence("hand_l", 1.0));
  raw.push_back(influence("spine", 1.0));
  check(sw::normalize_influences143(&raw, no_locks, 0.0001,
                                    nullptr)
            .empty() &&
            near(raw[0].weight, 0.5) &&
            near(raw[1].weight, 0.25) &&
            near(raw[2].weight, 0.25),
        "normalize rescales to sum one");

  // Prune below epsilon, never the last influence.
  std::vector<sw::Influence143> pruned;
  pruned.push_back(influence("arm_l", 0.99995));
  pruned.push_back(influence("hand_l", 0.00005));
  std::size_t pruned_count = 0;
  check(sw::normalize_influences143(&pruned, no_locks,
                                    0.0001, &pruned_count)
            .empty() &&
            pruned.size() == 1 && pruned_count == 1 &&
            near(pruned[0].weight, 1.0),
        "prune drops below-epsilon influence");

  // Cap at four truncating the smallest.
  std::vector<sw::Influence143> capped;
  capped.push_back(influence("root", 0.4));
  capped.push_back(influence("spine", 0.3));
  capped.push_back(influence("arm_l", 0.2));
  capped.push_back(influence("hand_l", 0.09));
  capped.push_back(influence("finger_l", 0.01));
  check(sw::normalize_influences143(&capped, no_locks,
                                    0.0, nullptr)
            .empty() &&
            capped.size() == 4,
        "cap truncates to four influences");
  double capped_sum = 0.0;
  bool finger_kept = false;
  for (const sw::Influence143& entry : capped) {
    capped_sum += entry.weight;
    if (entry.bone_id == "finger_l") finger_kept = true;
  }
  check(!finger_kept && near(capped_sum, 1.0),
        "cap dropped smallest and renormalised");

  // Zero handling, all refused by name, untouched.
  std::vector<sw::Influence143> empty;
  check(contains(sw::normalize_influences143(
                     &empty, no_locks, 0.0001, nullptr),
                 "ZeroWeightSum"),
        "empty influences refused by name");
  std::vector<sw::Influence143> zeros;
  zeros.push_back(influence("arm_l", 0.0));
  zeros.push_back(influence("hand_l", 0.0));
  check(contains(sw::normalize_influences143(
                     &zeros, no_locks, 0.0001, nullptr),
                 "ZeroWeightSum") &&
            zeros.size() == 2 && zeros[0].weight == 0.0,
        "all-zero weights refused untouched");
  std::vector<sw::Influence143> negative;
  negative.push_back(influence("arm_l", -0.5));
  negative.push_back(influence("hand_l", 1.0));
  check(contains(sw::normalize_influences143(
                     &negative, no_locks, 0.0001, nullptr),
                 "InfluenceWeightOutOfRange"),
        "negative weight refused by name");
  std::vector<sw::Influence143> duplicate;
  duplicate.push_back(influence("arm_l", 0.5));
  duplicate.push_back(influence("arm_l", 0.5));
  check(contains(sw::normalize_influences143(
                     &duplicate, no_locks, 0.0001, nullptr),
                 "DuplicateInfluence"),
        "duplicate influence refused by name");
  check(contains(sw::normalize_influences143(
                     nullptr, no_locks, 0.0001, nullptr),
                 "NullTarget"),
        "normalize null refused by name");

  // Locked weights never change; unlocked fill the
  // remaining budget.
  std::vector<std::string> locks;
  locks.push_back("spine");
  std::vector<sw::Influence143> locked_raw;
  locked_raw.push_back(influence("spine", 0.3));
  locked_raw.push_back(influence("arm_l", 2.0));
  locked_raw.push_back(influence("hand_l", 1.0));
  check(sw::normalize_influences143(&locked_raw, locks,
                                    0.0001, nullptr)
            .empty() &&
            locked_raw[0].weight == 0.3 &&
            near(locked_raw[1].weight, 0.7 * 2.0 / 3.0) &&
            near(locked_raw[2].weight, 0.7 / 3.0),
        "locked weight exact, unlocked fill budget");
  std::vector<sw::Influence143> locked_over;
  locked_over.push_back(influence("spine", 0.8));
  locked_over.push_back(influence("arm_l", 0.5));
  std::vector<std::string> two_locks;
  two_locks.push_back("spine");
  two_locks.push_back("arm_l");
  check(contains(sw::normalize_influences143(
                     &locked_over, two_locks, 0.0001,
                     nullptr),
                 "LockedWeightSumOverOne"),
        "locked sum over one refused by name");
  std::vector<sw::Influence143> locked_zero_rest;
  locked_zero_rest.push_back(influence("spine", 0.3));
  locked_zero_rest.push_back(influence("arm_l", 0.0));
  check(contains(sw::normalize_influences143(
                     &locked_zero_rest, locks, 0.0001,
                     nullptr),
                 "UnlockedWeightSumZero"),
        "unlocked zero under locked refused by name");

  // Falloff shapes.
  check(near(sw::falloff_factor143(sw::Falloff143::Constant,
                                   0.19, 0.2),
             1.0) &&
            near(sw::falloff_factor143(
                     sw::Falloff143::Linear, 0.1, 0.2),
                 0.5) &&
            near(sw::falloff_factor143(
                     sw::Falloff143::Smoothstep, 0.0, 0.2),
                 1.0) &&
            near(sw::falloff_factor143(
                     sw::Falloff143::Smoothstep, 0.1, 0.2),
                 0.5) &&
            sw::falloff_factor143(sw::Falloff143::Linear,
                                  0.21, 0.2) == 0.0,
        "falloff factors linear/smoothstep/constant");
}

void test_vertex_edits_and_brush_modes() {
  const cha66::CharacterPanel panel = make_panel();
  sw::State143 state = make_state(panel);
  check(sw::validate_state143(state).empty() &&
            state.vertices.size() == 3,
        "fixture state validates");

  // Transactional authoring refusals, byte-identical.
  const std::string before = sw::serialize143(state);
  std::vector<sw::Influence143> one;
  one.push_back(influence("arm_l", 1.0));
  check(contains(sw::add_vertex143(
                     &state, panel,
                     paint_vertex("v0", 0.0, 0.0, 0.0, one)),
                 "DuplicateVertex") &&
            sw::serialize143(state) == before,
        "duplicate vertex refused byte-identical");
  std::vector<sw::Influence143> ghost;
  ghost.push_back(influence("ghost_bone", 1.0));
  check(contains(sw::add_vertex143(
                     &state, panel,
                     paint_vertex("v9", 0.0, 0.0, 0.0, ghost)),
                 "BoneMissing") &&
            sw::serialize143(state) == before,
        "missing bone refused byte-identical");
  std::vector<sw::Influence143> unnormalized;
  unnormalized.push_back(influence("arm_l", 0.5));
  check(contains(sw::add_vertex143(
                     &state, panel,
                     paint_vertex("v9", 0.0, 0.0, 0.0,
                                  unnormalized)),
                 "WeightsNotNormalized") &&
            sw::serialize143(state) == before,
        "unnormalized vertex refused byte-identical");
  check(contains(sw::add_vertex143(
                     &state, panel,
                     paint_vertex("v9", 1000.0, 0.0, 0.0,
                                  one)),
                 "VertexPositionOutOfRange") &&
            sw::serialize143(state) == before,
        "position out of range refused byte-identical");
  check(contains(sw::remove_vertex143(&state, "nope"),
                 "VertexMissing") &&
            sw::serialize143(state) == before,
        "remove missing vertex refused byte-identical");
  check(contains(sw::set_vertex_position143(
                     &state, "v0",
                     std::numeric_limits<double>::quiet_NaN(),
                     0.0, 0.0),
                 "VertexPositionOutOfRange") &&
            sw::serialize143(state) == before,
        "nan position refused byte-identical");
  check(contains(sw::add_vertex143(nullptr, panel,
                                   paint_vertex("v9", 0.0,
                                                0.0, 0.0,
                                                one)),
                 "NullTarget"),
        "add vertex null refused by name");

  // Add stroke: hand grows on v0, is inserted on
  // v1, v2 outside the radius stands.
  set_brush(&state, sw::BrushMode143::Add, "hand_l", 0.2,
            0.5, sw::Falloff143::Constant);
  const sw::StrokeResult143 added =
      sw::apply_brush143(&state, panel);
  check(added.error.empty() &&
            added.vertices_in_radius == 2 &&
            added.vertices_changed == 2,
        "add stroke counts");
  check(near(weight_of(state, "v0", "hand_l"), 0.6) &&
            near(weight_of(state, "v0", "arm_l"), 0.4),
        "add stroke renormalises v0");
  check(near(weight_of(state, "v1", "hand_l"), 1.0 / 3.0) &&
            near(weight_of(state, "v1", "arm_l"), 1.0 / 3.0) &&
            near(weight_of(state, "v1", "spine"), 1.0 / 3.0),
        "add stroke inserts influence on v1");
  check(near(weight_of(state, "v2", "spine"), 1.0),
        "vertex outside radius unchanged");

  // Subtract stroke on v0 only (tight radius).
  set_brush(&state, sw::BrushMode143::Subtract, "hand_l",
            0.05, 0.3, sw::Falloff143::Constant);
  const sw::StrokeResult143 subtracted =
      sw::apply_brush143(&state, panel);
  check(subtracted.error.empty() &&
            subtracted.vertices_in_radius == 1 &&
            near(weight_of(state, "v0", "hand_l"), 3.0 / 7.0) &&
            near(weight_of(state, "v0", "arm_l"), 4.0 / 7.0),
        "subtract stroke renormalises");

  // Replace lands exactly at full strength/falloff.
  set_brush(&state, sw::BrushMode143::Replace, "hand_l",
            0.05, 1.0, sw::Falloff143::Constant);
  sw::Brush143 replace_brush = state.brush;
  replace_brush.replace_value = 0.8;
  check(sw::set_brush143(&state, replace_brush).empty(),
        "set replace value");
  check(sw::apply_brush143(&state, panel).error.empty() &&
            near(weight_of(state, "v0", "hand_l"), 0.8) &&
            near(weight_of(state, "v0", "arm_l"), 0.2),
        "replace stroke lands on value");

  // Smooth equalises toward the spatial mean.
  sw::State143 smooth_state;
  std::vector<sw::Influence143> sa;
  sa.push_back(influence("arm_l", 0.8));
  sa.push_back(influence("spine", 0.2));
  check(sw::add_vertex143(
            &smooth_state, panel,
            paint_vertex("sa", 0.0, 0.0, 0.0, sa))
            .empty(),
        "smooth fixture sa");
  std::vector<sw::Influence143> sb;
  sb.push_back(influence("arm_l", 0.2));
  sb.push_back(influence("spine", 0.8));
  check(sw::add_vertex143(
            &smooth_state, panel,
            paint_vertex("sb", 0.1, 0.0, 0.0, sb))
            .empty(),
        "smooth fixture sb");
  set_brush(&smooth_state, sw::BrushMode143::Smooth,
            "arm_l", 0.2, 1.0, sw::Falloff143::Constant);
  check(sw::apply_brush143(&smooth_state, panel)
                .error.empty() &&
            near(weight_of(smooth_state, "sa", "arm_l"),
                 0.5) &&
            near(weight_of(smooth_state, "sb", "arm_l"),
                 0.5) &&
            near(weight_of(smooth_state, "sa", "spine"),
                 0.5),
        "smooth stroke moves to neighbourhood mean");

  // Distance falloff: linear at half radius halves
  // the amount.
  sw::State143 falloff_state = make_state(panel);
  set_brush(&falloff_state, sw::BrushMode143::Add,
            "hand_l", 0.2, 1.0, sw::Falloff143::Linear);
  check(sw::apply_brush143(&falloff_state, panel)
                .error.empty() &&
            near(weight_of(falloff_state, "v0", "hand_l"),
                 1.0 / 1.6) &&
            near(weight_of(falloff_state, "v1", "hand_l"),
                 0.5 / 1.5),
        "linear falloff scales by distance");

  // Prune through a stroke: hand shrinks below the
  // epsilon and drops out.
  sw::State143 prune_state;
  std::vector<sw::Influence143> pv;
  pv.push_back(influence("arm_l", 0.99));
  pv.push_back(influence("hand_l", 0.01));
  check(sw::add_vertex143(
            &prune_state, panel,
            paint_vertex("pv", 0.0, 0.0, 0.0, pv))
            .empty(),
        "prune fixture");
  set_brush(&prune_state, sw::BrushMode143::Subtract,
            "hand_l", 0.1, 0.00995,
            sw::Falloff143::Constant);
  const sw::StrokeResult143 pruned_stroke =
      sw::apply_brush143(&prune_state, panel);
  check(pruned_stroke.error.empty() &&
            pruned_stroke.influences_pruned == 1 &&
            near(weight_of(prune_state, "pv", "arm_l"),
                 1.0) &&
            weight_of(prune_state, "pv", "hand_l") == 0.0,
        "stroke prunes below-epsilon influence");

  // Cap through a stroke: a fifth influence
  // truncates the smallest.
  sw::State143 cap_state;
  std::vector<sw::Influence143> cv;
  cv.push_back(influence("root", 0.4));
  cv.push_back(influence("spine", 0.3));
  cv.push_back(influence("arm_l", 0.2));
  cv.push_back(influence("hand_l", 0.1));
  check(sw::add_vertex143(
            &cap_state, panel,
            paint_vertex("cv", 0.0, 0.0, 0.0, cv))
            .empty(),
        "cap fixture");
  set_brush(&cap_state, sw::BrushMode143::Add, "finger_l",
            0.1, 0.5, sw::Falloff143::Constant);
  const sw::StrokeResult143 cap_stroke =
      sw::apply_brush143(&cap_state, panel);
  const sw::PaintVertex143* cap_vertex =
      sw::find_vertex143(cap_state, "cv");
  check(cap_stroke.error.empty() &&
            cap_stroke.influences_pruned == 1 &&
            cap_vertex != nullptr &&
            cap_vertex->influences.size() == 4 &&
            near(weight_of(cap_state, "cv", "finger_l"),
                 0.5 / 1.4) &&
            weight_of(cap_state, "cv", "hand_l") == 0.0,
        "stroke cap truncates smallest influence");
}

void test_locked_and_stroke_refusals() {
  const cha66::CharacterPanel panel = make_panel();
  sw::State143 state = make_state(panel);

  check(sw::set_bone_locked143(&state, panel, "spine", true)
            .empty() &&
            sw::bone_locked143(state, "spine"),
        "lock spine");
  const std::string locked_before = sw::serialize143(state);
  check(contains(sw::set_bone_locked143(&state, panel,
                                        "spine", true),
                 "BoneAlreadyLocked") &&
            sw::serialize143(state) == locked_before,
        "double lock refused byte-identical");
  check(contains(sw::set_bone_locked143(&state, panel,
                                        "arm_l", false),
                 "BoneNotLocked") &&
            sw::serialize143(state) == locked_before,
        "unlock unlocked refused byte-identical");
  check(contains(sw::set_bone_locked143(&state, panel,
                                        "ghost_bone", true),
                 "BoneMissing") &&
            sw::serialize143(state) == locked_before,
        "lock missing bone refused byte-identical");

  // Painting arm over v1 leaves locked spine exact.
  set_brush(&state, sw::BrushMode143::Add, "arm_l", 0.2,
            0.5, sw::Falloff143::Constant);
  check(sw::apply_brush143(&state, panel).error.empty() &&
            weight_of(state, "v1", "spine") == 0.5 &&
            near(weight_of(state, "v1", "arm_l"), 0.5),
        "locked bone weight exact under stroke");

  // Locked target bone: whole stroke refused.
  set_brush(&state, sw::BrushMode143::Add, "spine", 0.2,
            0.5, sw::Falloff143::Constant);
  const std::string before_locked_stroke =
      sw::serialize143(state);
  check(contains(sw::apply_brush143(&state, panel).error,
                 "BrushTargetBoneLocked") &&
            sw::serialize143(state) == before_locked_stroke,
        "locked target stroke refused byte-identical");

  // Authoring a different locked weight refused.
  std::vector<sw::Influence143> raw;
  raw.push_back(influence("arm_l", 0.9));
  raw.push_back(influence("spine", 0.1));
  check(contains(sw::set_vertex_weights143(&state, panel,
                                           "v1", raw),
                 "LockedBoneWeightChange") &&
            sw::serialize143(state) == before_locked_stroke,
        "locked weight authoring refused byte-identical");
  std::vector<sw::Influence143> dropped;
  dropped.push_back(influence("arm_l", 1.0));
  check(contains(sw::set_vertex_weights143(&state, panel,
                                           "v1", dropped),
                 "LockedBoneWeightChange"),
        "dropping locked influence refused by name");
  // Same locked weight, raw unlocked renormalised.
  std::vector<sw::Influence143> kept;
  kept.push_back(influence("spine", 0.5));
  kept.push_back(influence("arm_l", 3.0));
  kept.push_back(influence("hand_l", 1.0));
  check(sw::set_vertex_weights143(&state, panel, "v1", kept)
                .empty() &&
            weight_of(state, "v1", "spine") == 0.5 &&
            near(weight_of(state, "v1", "arm_l"), 0.375) &&
            near(weight_of(state, "v1", "hand_l"), 0.125),
        "set weights renormalises unlocked around locked");
  check(sw::normalize_vertex143(&state, "v1").empty(),
        "normalize vertex idempotent");
  check(contains(sw::normalize_vertex143(&state, "nope"),
                 "VertexMissing"),
        "normalize missing vertex refused by name");
  check(sw::set_bone_locked143(&state, panel, "spine",
                               false)
            .empty(),
        "unlock spine");

  // All-locked vertex skipped and counted; cap
  // blocked when four locked influences fill it.
  sw::State143 guard_state;
  std::vector<sw::Influence143> gv;
  gv.push_back(influence("root", 0.4));
  gv.push_back(influence("spine", 0.3));
  gv.push_back(influence("arm_l", 0.2));
  gv.push_back(influence("hand_l", 0.1));
  check(sw::add_vertex143(
            &guard_state, panel,
            paint_vertex("gv", 0.0, 0.0, 0.0, gv))
            .empty(),
        "guard fixture");
  const char* guard_bones[4] = {"root", "spine", "arm_l",
                                "hand_l"};
  for (int i = 0; i < 4; ++i)
    check(sw::set_bone_locked143(&guard_state, panel,
                                 guard_bones[i], true)
              .empty(),
          "guard lock bone");
  set_brush(&guard_state, sw::BrushMode143::Add,
            "finger_l", 0.1, 0.5, sw::Falloff143::Constant);
  const sw::StrokeResult143 cap_blocked =
      sw::apply_brush143(&guard_state, panel);
  check(cap_blocked.error.empty() &&
            cap_blocked.skipped_cap_blocked == 1 &&
            cap_blocked.vertices_changed == 0 &&
            near(weight_of(guard_state, "gv", "root"), 0.4),
        "cap blocked vertex stands counted");
  check(sw::set_bone_locked143(&guard_state, panel,
                               "hand_l", false)
            .empty(),
        "guard unlock hand");
  set_brush(&guard_state, sw::BrushMode143::Add, "root",
            0.1, 0.5, sw::Falloff143::Constant);
  check(contains(sw::apply_brush143(&guard_state, panel)
                     .error,
                 "BrushTargetBoneLocked"),
        "locked root target refused");

  // Zero guard: subtracting the only unlocked
  // influence under a locked remainder stands.
  sw::State143 zero_state;
  std::vector<sw::Influence143> zv;
  zv.push_back(influence("spine", 0.3));
  zv.push_back(influence("arm_l", 0.7));
  check(sw::add_vertex143(
            &zero_state, panel,
            paint_vertex("zv", 0.0, 0.0, 0.0, zv))
            .empty(),
        "zero fixture");
  check(sw::set_bone_locked143(&zero_state, panel, "spine",
                               true)
            .empty(),
        "zero lock spine");
  set_brush(&zero_state, sw::BrushMode143::Subtract,
            "arm_l", 0.1, 1.0, sw::Falloff143::Constant);
  const sw::StrokeResult143 zero_stroke =
      sw::apply_brush143(&zero_state, panel);
  check(zero_stroke.error.empty() &&
            zero_stroke.skipped_zero_guard == 1 &&
            zero_stroke.vertices_changed == 0 &&
            near(weight_of(zero_state, "zv", "arm_l"), 0.7) &&
            weight_of(zero_state, "zv", "spine") == 0.3,
        "zero guard vertex stands counted");

  // Stroke parameter refusals, byte-identical.
  sw::State143 refusal_state = make_state(panel);
  const std::string refusal_before =
      sw::serialize143(refusal_state);
  check(contains(sw::apply_brush143(&refusal_state, panel)
                     .error,
                 "BrushBoneUnset") &&
            sw::serialize143(refusal_state) == refusal_before,
        "unset brush bone refused byte-identical");
  set_brush(&refusal_state, sw::BrushMode143::Add,
            "ghost_bone", 0.2, 0.5,
            sw::Falloff143::Constant);
  const std::string ghost_before =
      sw::serialize143(refusal_state);
  check(contains(sw::apply_brush143(&refusal_state, panel)
                     .error,
                 "BoneMissing") &&
            sw::serialize143(refusal_state) == ghost_before,
        "missing brush bone refused byte-identical");
  set_brush(&refusal_state, sw::BrushMode143::Add, "arm_l",
            0.2, 0.0, sw::Falloff143::Constant);
  check(contains(sw::apply_brush143(&refusal_state, panel)
                     .error,
                 "BrushStrengthZero"),
        "zero strength refused by name");
  sw::Brush143 far_brush = refusal_state.brush;
  far_brush.strength = 0.5;
  far_brush.center_x_m = 50.0;
  check(sw::set_brush143(&refusal_state, far_brush).empty(),
        "set far brush");
  const std::string far_before =
      sw::serialize143(refusal_state);
  check(contains(sw::apply_brush143(&refusal_state, panel)
                     .error,
                 "BrushNoVerticesInRadius") &&
            sw::serialize143(refusal_state) == far_before,
        "empty stroke refused byte-identical");
  sw::State143 empty_state;
  set_brush(&empty_state, sw::BrushMode143::Add, "arm_l",
            0.2, 0.5, sw::Falloff143::Constant);
  check(contains(sw::apply_brush143(&empty_state, panel)
                     .error,
                 "NoPaintVertices"),
        "stroke with no vertices refused by name");
  check(contains(sw::apply_brush143(nullptr, panel).error,
                 "NullTarget"),
        "stroke null refused by name");

  // Brush parameter validation.
  sw::Brush143 bad = refusal_state.brush;
  bad.radius_m = 0.0;
  check(contains(sw::set_brush143(&refusal_state, bad),
                 "BrushRadiusOutOfRange"),
        "zero radius refused by name");
  bad = refusal_state.brush;
  bad.strength = 1.5;
  check(contains(sw::set_brush143(&refusal_state, bad),
                 "BrushStrengthOutOfRange"),
        "strength over one refused by name");
  bad = refusal_state.brush;
  bad.replace_value =
      std::numeric_limits<double>::quiet_NaN();
  check(contains(sw::set_brush143(&refusal_state, bad),
                 "BrushReplaceValueOutOfRange"),
        "nan replace refused by name");
  bad = refusal_state.brush;
  bad.center_x_m = std::numeric_limits<double>::infinity();
  check(contains(sw::set_brush143(&refusal_state, bad),
                 "BrushCenterOutOfRange"),
        "infinite centre refused by name");
  check(contains(sw::set_prune_epsilon143(&refusal_state,
                                          0.5),
                 "PruneEpsilonOutOfRange"),
        "prune epsilon over cap refused by name");
  check(sw::set_prune_epsilon143(&refusal_state, 0.001)
            .empty(),
        "set prune epsilon");
}

void test_panel_sync_and_dangling() {
  cha66::CharacterPanel panel = make_panel();
  sw::State143 state;
  check(sw::load_from_panel143(&state, panel).empty() &&
            state.vertices.size() == 2,
        "load from panel");
  const sw::PaintVertex143* loaded =
      sw::find_vertex143(state, "vertex_arm");
  check(loaded != nullptr && near(loaded->x_m, 0.0) &&
            near(loaded->y_m, 0.0) &&
            near(weight_of(state, "vertex_arm", "arm_l"),
                 0.6, 1e-6),
        "loaded vertex grid position and weights");
  const sw::PaintVertex143* loaded_root =
      sw::find_vertex143(state, "vertex_root");
  check(loaded_root != nullptr &&
            near(loaded_root->x_m, 0.1),
        "second loaded vertex grid seeded");

  // Known positions survive a reload.
  check(sw::set_vertex_position143(&state, "vertex_arm",
                                   0.25, 0.5, -0.1)
            .empty(),
        "move loaded vertex");
  check(sw::load_from_panel143(&state, panel).empty() &&
            near(sw::find_vertex143(state, "vertex_arm")
                     ->x_m,
                 0.25),
        "reload keeps authored position");

  // Paint, apply back: panel skin vertex updates,
  // panel-only data untouched.
  set_brush(&state, sw::BrushMode143::Replace, "hand_l",
            0.05, 1.0, sw::Falloff143::Constant);
  sw::Brush143 brush = state.brush;
  brush.center_x_m = 0.25;
  brush.center_y_m = 0.5;
  brush.center_z_m = -0.1;
  brush.replace_value = 0.75;
  check(sw::set_brush143(&state, brush).empty(),
        "sync set brush");
  check(sw::apply_brush143(&state, panel).error.empty() &&
            near(weight_of(state, "vertex_arm", "hand_l"),
                 0.75),
        "sync paint replace");
  check(sw::apply_to_panel143(state, &panel).empty(),
        "apply to panel");
  const cha66::SkinVertex* applied =
      panel.find_skin_vertex("vertex_arm");
  check(applied != nullptr &&
            applied->influences.size() == 2 &&
            near(static_cast<double>(
                     applied->influences[1].weight),
                 0.75, 1e-6) &&
            panel.find_skin_vertex("vertex_root") != nullptr &&
            cha66::validate_panel(panel).empty(),
        "panel skin vertex updated and valid");

  // Apply adds a new paint vertex; a panel vertex
  // the paint state does not know is never deleted.
  std::vector<sw::Influence143> extra;
  extra.push_back(influence("finger_l", 1.0));
  check(sw::add_vertex143(
            &state, panel,
            paint_vertex("vertex_finger", 0.3, 0.5, 0.0,
                         extra))
            .empty(),
        "add finger paint vertex");
  check(sw::remove_vertex143(&state, "vertex_root").empty(),
        "drop root from paint state");
  check(sw::apply_to_panel143(state, &panel).empty() &&
            panel.find_skin_vertex("vertex_finger") !=
                nullptr &&
            panel.find_skin_vertex("vertex_root") != nullptr,
        "apply adds new, never deletes panel vertex");

  // Dangling bone: remove finger from the panel
  // (its skin vertex blocks removal, so remove
  // that first), the paint row stands named and
  // apply is refused with the panel byte-identical.
  check(cha66::remove_skin_vertex(&panel, "vertex_finger")
            .empty(),
        "remove finger skin vertex");
  check(cha66::remove_bone(&panel, "finger_l").empty(),
        "remove finger bone");
  check(sw::dangling_count143(state, panel) == 1,
        "dangling paint vertex counted");
  const std::vector<sw::VertexRow143> rows =
      sw::vertex_rows143(state, panel);
  bool dangling_named = false;
  for (const sw::VertexRow143& row : rows)
    if (row.vertex_id == "vertex_finger" &&
        row.dangling_bone == "finger_l")
      dangling_named = true;
  check(dangling_named, "dangling row names bone");
  const std::string panel_before =
      cha66::serialize_panel(panel).text;
  check(contains(sw::apply_to_panel143(state, &panel),
                 "DanglingBone") &&
            cha66::serialize_panel(panel).text ==
                panel_before,
        "dangling apply refused panel byte-identical");
  check(contains(sw::describe143(state, panel),
                 "dangling=1") &&
            contains(sw::describe143(state, panel),
                     "mesh_import=NOT_DONE") &&
            contains(sw::describe143(state, panel),
                     "persistence=NOT_DONE") &&
            contains(sw::describe143(state, panel),
                     "registry=68"),
        "describe caliber");

  // Empty-panel / empty-state sync refusals.
  cha66::CharacterPanel empty_panel;
  sw::State143 empty_state;
  check(contains(sw::load_from_panel143(&empty_state,
                                        empty_panel),
                 "PanelHasNoSkinVertices"),
        "load empty panel refused by name");
  check(contains(sw::apply_to_panel143(empty_state, &panel),
                 "NoPaintVertices"),
        "apply empty state refused by name");
  check(contains(sw::load_from_panel143(nullptr, panel),
                 "NullTarget") &&
            contains(sw::apply_to_panel143(state, nullptr),
                     "NullTarget"),
        "sync null refused by name");

  // All-locked vertex skipped and counted.
  cha66::CharacterPanel lock_panel = make_panel();
  sw::State143 lock_state;
  std::vector<sw::Influence143> root_only;
  root_only.push_back(influence("root", 1.0));
  check(sw::add_vertex143(
            &lock_state, lock_panel,
            paint_vertex("rv", 0.0, 0.0, 0.0, root_only))
            .empty(),
        "all-locked fixture");
  check(sw::set_bone_locked143(&lock_state, lock_panel,
                               "root", true)
            .empty(),
        "all-locked lock root");
  set_brush(&lock_state, sw::BrushMode143::Add, "arm_l",
            0.1, 0.5, sw::Falloff143::Constant);
  const sw::StrokeResult143 all_locked =
      sw::apply_brush143(&lock_state, lock_panel);
  check(all_locked.error.empty() &&
            all_locked.skipped_all_locked == 1 &&
            all_locked.vertices_changed == 0 &&
            near(weight_of(lock_state, "rv", "root"), 1.0),
        "all-locked vertex stands counted");
}

void test_serialization() {
  const cha66::CharacterPanel panel = make_panel();
  sw::State143 state = make_state(panel);
  check(sw::set_bone_locked143(&state, panel, "spine", true)
            .empty(),
        "serialize lock spine");
  set_brush(&state, sw::BrushMode143::Smooth, "arm_l", 0.35,
            0.75, sw::Falloff143::Linear);
  const std::string text = sw::serialize143(state);
  sw::State143 restored;
  check(sw::deserialize143(text, &restored).empty() &&
            sw::serialize143(restored) == text &&
            restored.vertices.size() == 3 &&
            restored.locked_bones.size() == 1 &&
            restored.brush.mode == sw::BrushMode143::Smooth,
        "serialization round-trip exact");

  const auto refused = [&](const std::string& bad,
                           const char* needle,
                           const char* what) {
    sw::State143 target = state;
    const std::string target_before =
        sw::serialize143(target);
    check(contains(sw::deserialize143(bad, &target), needle) &&
              sw::serialize143(target) == target_before,
          what);
  };
  refused("weftforge-skinweight143 2\n", "MalformedText",
          "bad header refused byte-identical");
  refused("", "MalformedText",
          "empty text refused byte-identical");
  {
    std::string bad = text;
    const std::size_t at = bad.find("mode=smooth");
    bad.replace(at, std::string("mode=smooth").size(),
                "mode=smear");
    refused(bad, "BrushModeUnknown",
            "unknown mode refused byte-identical");
  }
  {
    std::string bad = text;
    const std::size_t at = bad.find("falloff=linear");
    bad.replace(at, std::string("falloff=linear").size(),
                "falloff=gaussian");
    refused(bad, "FalloffUnknown",
            "unknown falloff refused byte-identical");
  }
  {
    std::string bad = text;
    const std::size_t at = bad.find("vertices count=3");
    bad.replace(at, std::string("vertices count=3").size(),
                "vertices count=4");
    refused(bad, "MalformedText",
            "count mismatch refused byte-identical");
  }
  refused(text + "extra\n", "MalformedText",
          "trailing line refused byte-identical");
  {
    std::string bad = text;
    const std::size_t at = bad.find("radius=0.34999999999999998");
    check(at != std::string::npos, "radius text present");
    bad.replace(at, std::string("radius=0.34999999999999998").size(),
                "radius=wide");
    refused(bad, "MalformedText",
            "bad number refused byte-identical");
  }
  {
    std::string bad = text;
    const std::size_t at = bad.find("vertex id=v1");
    bad.replace(at, std::string("vertex id=v1").size(),
                "vertex id=v0");
    refused(bad, "DuplicateVertex",
            "duplicate vertex text refused byte-identical");
  }
  {
    std::string bad = text;
    const std::size_t at = bad.find("weight=0.59999999999999998");
    check(at != std::string::npos, "weight text present");
    bad.replace(at, std::string("weight=0.59999999999999998").size(),
                "weight=0.5");
    refused(bad, "WeightsNotNormalized",
            "unnormalized text refused byte-identical");
  }
  {
    std::string bad = text;
    const std::size_t at = bad.find("influences=2");
    bad.replace(at, std::string("influences=2").size(),
                "influences=5");
    refused(bad, "MalformedText",
            "influence count mismatch refused");
  }
  {
    std::string bad = text;
    bad.erase(bad.size() - std::string("end\n").size());
    refused(bad, "MalformedText",
            "missing end refused byte-identical");
  }
  check(contains(sw::deserialize143(text, nullptr),
                 "NullTarget"),
        "deserialize null refused by name");
}

// ---- Headless frames -----------------------------
// The real Character Skeleton panel
// (draw_character_skeleton) with the painting
// section inside, CPU-rasterized. EditorApp::frame
// needs an RHI device, so this is the real panel
// window, not a captured whole EditorApp frame.
std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height) {
  std::vector<std::uint8_t> image(
      static_cast<std::size_t>(width) *
          static_cast<std::size_t>(height) * 4,
      255);
  for (std::size_t i = 0; i + 3 < image.size(); i += 4) {
    image[i] = bg.r;
    image[i + 1] = bg.g;
    image[i + 2] = bg.b;
    image[i + 3] = 255;
  }
  const ImDrawData* draw = ImGui::GetDrawData();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "raster draw data present");
  if (draw == nullptr) return image;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          width, static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          height, static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int e = 0; e + 2 < cmd.ElemCount; e += 3) {
        const ImDrawVert& a =
            list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + e]];
        const ImDrawVert& b = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 1]];
        const ImDrawVert& c = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 2]];
        const float area = (b.pos.x - a.pos.x) *
                               (c.pos.y - a.pos.y) -
                           (b.pos.y - a.pos.y) *
                               (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(
            clip_x0,
            static_cast<int>(std::floor(std::min(
                a.pos.x, std::min(b.pos.x, c.pos.x)))));
        const int x1 = std::min(
            clip_x1,
            static_cast<int>(std::ceil(std::max(
                a.pos.x, std::max(b.pos.x, c.pos.x)))));
        const int y0 = std::max(
            clip_y0,
            static_cast<int>(std::floor(std::min(
                a.pos.y, std::min(b.pos.y, c.pos.y)))));
        const int y1 = std::min(
            clip_y1,
            static_cast<int>(std::ceil(std::max(
                a.pos.y, std::max(b.pos.y, c.pos.y)))));
        for (int y = y0; y < y1; ++y) {
          for (int x = x0; x < x1; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 = ((b.pos.x - px) * (c.pos.y - py) -
                              (b.pos.y - py) * (c.pos.x - px)) /
                             area;
            const float w1 = ((c.pos.x - px) * (a.pos.y - py) -
                              (c.pos.y - py) * (a.pos.x - px)) /
                             area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * a.uv.x + w1 * b.uv.x +
                            w2 * c.uv.x;
            const float v = w0 * a.uv.y + w1 * b.uv.y +
                            w2 * c.uv.y;
            const int tx = std::clamp(
                static_cast<int>(u * static_cast<float>(atlas_w)),
                0, atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(atlas_h)),
                0, atlas_h - 1);
            const std::size_t texel =
                (static_cast<std::size_t>(ty) *
                     static_cast<std::size_t>(atlas_w) +
                 static_cast<std::size_t>(tx)) *
                4;
            const ImDrawVert* verts[3] = {&a, &b, &c};
            const float weights[3] = {w0, w1, w2};
            float src[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k) {
              const std::uint32_t col = verts[k]->col;
              src[0] += weights[k] *
                        static_cast<float>(col & 0xffu);
              src[1] += weights[k] *
                        static_cast<float>((col >> 8) & 0xffu);
              src[2] += weights[k] *
                        static_cast<float>((col >> 16) & 0xffu);
              src[3] += weights[k] *
                        static_cast<float>((col >> 24) & 0xffu);
            }
            const float alpha =
                (src[3] / 255.0f) *
                (static_cast<float>(atlas_rgba[texel + 3]) /
                 255.0f);
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float tex = static_cast<float>(
                  atlas_rgba[texel + static_cast<std::size_t>(ch)]);
              const float shaded = src[ch] * tex / 255.0f;
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(shaded * alpha + dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  return image;
}

std::size_t count_non_clear(const std::vector<std::uint8_t>& img,
                            const th::Color& bg) {
  std::size_t count = 0;
  for (std::size_t i = 0; i + 3 < img.size(); i += 4)
    if (img[i] != bg.r || img[i + 1] != bg.g ||
        img[i + 2] != bg.b)
      ++count;
  return count;
}

bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71,
                               13,  10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[static_cast<std::size_t>(i)] != sig[i])
      return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

void write_evidence_png(const std::string& dir,
                        const char* name,
                        const std::vector<std::uint8_t>& image,
                        int width, int height) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, 4, image.data(), width * 4);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) == static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 5000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}


struct Frame143 {
  p80::CharacterState state;
  cha66::CharacterPanel panel;
  p80::CharacterResult result;
};

void render_frame143(Frame143& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p80::draw_character_skeleton(
      "Character Skeleton###character_skeleton",
      &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "character skeleton panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 1050;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font =
        ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0,
          "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
    return image;
  };

  Frame143 frame;
  frame.panel = make_panel();
  frame.state.selected_bone = "arm_l";
  sw::State143& paint = frame.state.skinweight143;
  check(sw::load_from_panel143(&paint, frame.panel).empty(),
        "frame load paint vertices");
  std::vector<sw::Influence143> extra;
  extra.push_back(influence("arm_l", 0.5));
  extra.push_back(influence("spine", 0.5));
  check(sw::add_vertex143(
            &paint, frame.panel,
            paint_vertex("vertex_elbow", 0.05, 0.0, 0.0,
                         extra))
            .empty(),
        "frame add elbow paint vertex");
  check(sw::set_bone_locked143(&paint, frame.panel, "spine",
                               true)
            .empty(),
        "frame lock spine");
  set_brush(&paint, sw::BrushMode143::Add, "hand_l", 0.2,
            0.5, sw::Falloff143::Constant);
  const sw::StrokeResult143 stroke =
      sw::apply_brush143(&paint, frame.panel);
  check(stroke.error.empty() &&
            stroke.vertices_changed == 3,
        "frame paint stroke");
  paint.ui_bone = "hand_l";
  paint.last_status =
      "stroke add bone hand_l: 3 in radius, 3 changed, "
      "spine locked";
  render_frame143(frame, ui, width, height);
  const sw::Probe143& probe =
      frame.result.skinweight143_probe;
  check(frame.result.draw.visible && probe.drawn &&
            probe.vertex_count == 3 &&
            probe.locked_count == 1 &&
            probe.dangling_count == 0 &&
            probe.rows.size() == 3 &&
            probe.ui_bone == "hand_l" &&
            probe.brush_mode == "add",
        "painting section inside character skeleton panel");
  check(near(weight_of(paint, "vertex_arm", "hand_l"),
             0.6, 1e-6) &&
            weight_of(paint, "vertex_elbow", "spine") ==
                0.5,
        "frame stroke weights with locked spine exact");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "mesh_import=NOT_DONE") &&
            contains(probe.footer,
                     "persistence=NOT_DONE") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber");
  const std::vector<std::uint8_t> en_image =
      capture("skinweight143_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en character skeleton panel rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              probe.footer.c_str());

  // A paint vertex whose bone leaves the panel
  // stands in the section as a named dangling row;
  // sibling rows still read.
  std::vector<sw::Influence143> finger;
  finger.push_back(influence("finger_l", 1.0));
  check(sw::add_vertex143(
            &paint, frame.panel,
            paint_vertex("vertex_finger", 0.3, 0.0, 0.0,
                         finger))
            .empty(),
        "frame add finger paint vertex");
  check(cha66::remove_bone(&frame.panel, "finger_l")
            .empty(),
        "frame remove finger bone");
  paint.last_status.clear();
  paint.last_error =
      "SkinWeight143DanglingBone:vertex=vertex_finger "
      "bone=finger_l";
  render_frame143(frame, ui, width, height);
  check(probe.drawn && probe.vertex_count == 4 &&
            probe.dangling_count == 1 &&
            probe.rows.size() == 4 &&
            probe.rows[3].dangling_bone == "finger_l" &&
            probe.rows[0].dangling_bone.empty(),
        "dangling row stands in frame, sibling reads");
  (void)capture("skinweight143_en_dangling.png");

  // Null targets refused by name (legacy paths).
  p80::CharacterResult null_result =
      p80::draw_character_skeleton(
          "Character Skeleton###character_skeleton",
          nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "character skeleton null state refused by name");
  check(contains(sw::render_section143(nullptr,
                                       &frame.panel)
                     .error,
                 "NullTarget"),
        "painting section null refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance143-20261227";
  test_verdict_and_normalize();
  test_vertex_edits_and_brush_modes();
  test_locked_and_stroke_refusals();
  test_panel_sync_and_dangling();
  test_serialization();
  test_frames(dir);
  std::printf("editor143 checks=%d failures=%d\n",
              g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
