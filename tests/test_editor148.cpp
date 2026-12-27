// One-hundred-forty-eighth cut B group: input
// action / axis mapping conflict visualisation data
// layer (editor_input148.h), mounted as a section
// of the existing Input Mapping panel (panels78
// draw_input_mapping over input60) below the
// input60 editor. Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - context table (layer ordering, default
//     gameplay always present, removal refused),
//     button / axis action rows (context, layer,
//     deadzone, sensitivity, invert, device split),
//     binding rows (device keyboard/mouse/gamepad,
//     control, modifiers, direction, scale, shared;
//     orphan context/layer withheld never faked),
//     named conflicts (same key same context,
//     modifier shadowing incl. subset masks, axis
//     positive/negative same key, illegal deadzone /
//     sensitivity, unbound action, orphan binding,
//     duplicate, direction mismatch, button scale,
//     one-sided axis), cross-context sharing not a
//     conflict, allow_shared exemption, key and
//     shaping queries with missing / button /
//     illegal values withheld by name, summary;
//   - transactional edits (add / remove / rename
//     context, set layer, add / remove / rename
//     action with orphaning and orphan-adoption
//     refusal, set kind / context / deadzone /
//     sensitivity / invert, add / remove / assign /
//     rebind binding, set modifiers / direction /
//     scale / shared, demo, clear) with named
//     refusals byte-identical, including edits that
//     would create a headline conflict;
//   - strict serialization round-trip (orphan and
//     illegal deadzone round-trip as diagnostics)
//     and named malformed-text refusals;
//   - headless Input Mapping panel frames (the real
//     draw_input_mapping with the conflict section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo conflict state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: real device input NOT_DONE,
// persistence NOT_DONE; real window / real click /
// GPU NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor148.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance148-20261227).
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
#include "weftforge/editor/editor_input148.h"
#include "weftforge/editor/editor_panels78.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_theme108.h"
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

namespace inp = wf::editor::input148;
namespace inp60 = wf::editor::input60;
namespace p78 = wf::editor::panels78;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const inp::ContextRow148* context_row_of(
    const std::vector<inp::ContextRow148>& rows,
    const char* name) {
  for (const inp::ContextRow148& row : rows)
    if (row.name == name) return &row;
  return nullptr;
}
const inp::ActionRow148* action_row_of(
    const std::vector<inp::ActionRow148>& rows,
    const char* id) {
  for (const inp::ActionRow148& row : rows)
    if (row.id == id) return &row;
  return nullptr;
}
const inp::BindingRow148* binding_row_of(
    const std::vector<inp::BindingRow148>& rows,
    const char* id) {
  for (const inp::BindingRow148& row : rows)
    if (row.id == id) return &row;
  return nullptr;
}
const inp::Conflict148* conflict_of(
    const std::vector<inp::Conflict148>& conflicts,
    inp::ConflictKind148 kind) {
  for (const inp::Conflict148& conflict : conflicts)
    if (conflict.kind == kind) return &conflict;
  return nullptr;
}
inp::Binding148 make_binding(const char* id,
                             const char* action_id,
                             inp::Device148 device,
                             const char* control,
                             std::uint32_t modifiers,
                             inp::Direction148 direction,
                             double scale = 1.0,
                             bool shared = false) {
  inp::Binding148 binding;
  binding.id = id;
  binding.action_id = action_id;
  binding.device = device;
  binding.control = control;
  binding.modifiers = modifiers;
  binding.direction = direction;
  binding.scale = scale;
  binding.allow_shared = shared;
  return binding;
}
void refused_edit(inp::State148& state,
                  const std::string& error,
                  const char* needle, const char* what,
                  const std::string& before) {
  check(contains(error, needle), what);
  check(inp::serialize148(state) == before,
        "refusal leaves state byte-identical");
}

void test_verdict_and_demo() {
  check(!inp::kRealWindowVerified &&
            !inp::kRealClickVerified && !inp::kGpuVerified &&
            !inp::kRegisteredAsPanel &&
            inp::kEmbeddedInInputPanel &&
            inp::kEditorAppMounted &&
            !inp::kRealDeviceInputDone &&
            !inp::kPersistenceDone &&
            inp::kAuthoredMappingOnly &&
            inp::kAppPanelCount148 == 68 &&
            !inp::kA3Authorized && !inp::kBeyondUeClaimed &&
            inp::kMaxActions148 == 512 &&
            inp::kMaxBindings148 == 2048 &&
            std::string(inp::kDefaultContext148) ==
                "gameplay",
        "148 verdict flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(inp::claim_real_device_input148(),
                 "RealDeviceInputNotDone"),
        "real device input claim refused by name");
  check(contains(inp::claim_persistence148(),
                 "PersistenceNotDone"),
        "persistence claim refused by name");
  check(contains(inp::claim_real_gpu148(),
                 "RealGpuNotVerified"),
        "real GPU claim refused by name");
  inp::Device148 device = inp::Device148::Keyboard;
  inp::Direction148 direction = inp::Direction148::None;
  inp::ActionKind148 kind = inp::ActionKind148::Button;
  check(inp::device_from_name148("gamepad", &device) &&
            device == inp::Device148::Gamepad &&
            !inp::device_from_name148("touch", &device) &&
            inp::direction_from_name148("analog",
                                        &direction) &&
            direction == inp::Direction148::Analog &&
            !inp::direction_from_name148("sideways",
                                         &direction) &&
            inp::action_kind_from_name148("axis", &kind) &&
            kind == inp::ActionKind148::Axis &&
            !inp::action_kind_from_name148("chord", &kind),
        "device direction kind names strict");
  check(inp::modifiers_text148(0) == "none" &&
            inp::modifiers_text148(inp::kModCtrl148 |
                                   inp::kModShift148) ==
                "Ctrl+Shift" &&
            contains(inp::modifiers_text148(16u),
                     "UnknownBits"),
        "modifier mask text");

  // Default state: only the default context, no
  // actions or bindings invented.
  inp::State148 fresh = inp::make_default_state148();
  check(inp::validate_state148(fresh).empty() &&
            fresh.contexts.size() == 1 &&
            fresh.actions.empty() && fresh.bindings.empty() &&
            inp::conflicts148(fresh).empty() &&
            inp::summary148(fresh).status == "ok",
        "default state is default context only");

  inp::State148 state;
  check(inp::load_demo148(&state).empty(), "load demo");
  check(inp::validate_state148(state).empty(),
        "demo validates structurally (conflicts are "
        "diagnostics)");
  check(state.contexts.size() == 3 &&
            state.actions.size() == 8 &&
            state.bindings.size() == 15,
        "demo 3 contexts 8 actions 15 bindings");

  const std::vector<inp::ContextRow148> contexts =
      inp::context_rows148(state);
  check(contexts.size() == 3 &&
            contexts[0].name == "gameplay" &&
            contexts[0].layer == 0 &&
            contexts[0].is_default &&
            contexts[0].action_count == 6 &&
            contexts[0].binding_count == 11 &&
            contexts[1].name == "ui" &&
            contexts[1].layer == 1 &&
            contexts[1].action_count == 1 &&
            contexts[1].status == "ok" &&
            contexts[2].name == "vehicle" &&
            contexts[2].layer == 2 &&
            contexts[2].binding_count == 2,
        "context rows layer ordered counts");
  const inp::ContextRow148* gameplay =
      context_row_of(contexts, "gameplay");
  check(gameplay != nullptr &&
            gameplay->conflict_count == 5 &&
            contains(gameplay->status,
                     "SameKeySameContext") &&
            contains(gameplay->status, "ModifierShadowed"),
        "gameplay row names its conflicts");

  const std::vector<inp::ActionRow148> actions =
      inp::action_rows148(state);
  const inp::ActionRow148* jump =
      action_row_of(actions, "jump");
  check(jump != nullptr && jump->kind == "button" &&
            jump->context == "gameplay" && jump->layer == 0 &&
            jump->bound && jump->binding_count == 2 &&
            jump->keyboard_count == 1 &&
            jump->mouse_count == 0 &&
            jump->gamepad_count == 1 &&
            jump->status == "ok",
        "jump row device split ok");
  const inp::ActionRow148* move =
      action_row_of(actions, "move_axis");
  check(move != nullptr && move->kind == "axis" &&
            near(move->deadzone, 1.2) &&
            move->binding_count == 3 &&
            move->keyboard_count == 2 &&
            move->gamepad_count == 1 &&
            contains(move->status, "DeadzoneOutOfRange") &&
            contains(move->status,
                     "AxisPositiveNegativeSameKey"),
        "move_axis row illegal deadzone named");
  const inp::ActionRow148* look =
      action_row_of(actions, "look_axis");
  check(look != nullptr && look->invert &&
            near(look->sensitivity, 1.5) &&
            look->mouse_count == 1 &&
            look->gamepad_count == 1 &&
            look->status == "ok",
        "look_axis row inverted mouse plus pad");
  const inp::ActionRow148* photo =
      action_row_of(actions, "photo_mode");
  check(photo != nullptr && !photo->bound &&
            photo->binding_count == 0 &&
            contains(photo->status, "UnboundAction"),
        "photo_mode unbound named");
  const inp::ActionRow148* confirm =
      action_row_of(actions, "confirm");
  check(confirm != nullptr && confirm->context == "ui" &&
            confirm->layer == 1 && confirm->status == "ok",
        "confirm ui Space not a conflict");

  const std::vector<inp::BindingRow148> bindings =
      inp::binding_rows148(state);
  const inp::BindingRow148* orphan =
      binding_row_of(bindings, "bind_old_jump");
  check(orphan != nullptr && orphan->orphan &&
            orphan->action_id == "legacy_jump" &&
            orphan->context.empty() && orphan->layer == -1 &&
            orphan->control == "KeyJ" &&
            contains(orphan->status, "OrphanBinding"),
        "orphan binding withheld named never faked");
  const inp::BindingRow148* chord =
      binding_row_of(bindings, "bind_crouch_ctrl_f");
  check(chord != nullptr && !chord->orphan &&
            chord->context == "gameplay" &&
            chord->modifiers == "Ctrl" &&
            contains(chord->status, "ModifierShadowed"),
        "crouch chord shadowed named");
  check(inp::binding_context148(state, "bind_old_jump")
                .empty() &&
            inp::binding_context148(state, "nope").empty() &&
            inp::action_layer148(state, "horn") == 2 &&
            inp::action_layer148(state, "nope") == -1,
        "withheld context and layer queries");

  // Exactly six conflicts, one of each headline kind.
  const std::vector<inp::Conflict148> conflicts =
      inp::conflicts148(state);
  check(conflicts.size() == 6, "demo exactly 6 conflicts");
  const inp::Conflict148* same_key = conflict_of(
      conflicts, inp::ConflictKind148::SameKeySameContext);
  check(same_key != nullptr &&
            same_key->context == "gameplay" &&
            same_key->device == "keyboard" &&
            same_key->control == "KeyE" &&
            same_key->action_ids.size() == 2 &&
            contains(same_key->detail, "interact") &&
            contains(same_key->detail, "crouch"),
        "same key same context KeyE named");
  const inp::Conflict148* shadowed = conflict_of(
      conflicts, inp::ConflictKind148::ModifierShadowed);
  check(shadowed != nullptr &&
            shadowed->control == "KeyF" &&
            contains(shadowed->detail, "chord=Ctrl") &&
            contains(shadowed->detail, "shadowed_by=none") &&
            shadowed->action_ids.size() == 2 &&
            shadowed->action_ids[0] == "crouch" &&
            shadowed->action_ids[1] == "interact",
        "modifier shadowed Ctrl+F by plain F named");
  const inp::Conflict148* axis_key = conflict_of(
      conflicts,
      inp::ConflictKind148::AxisPositiveNegativeSameKey);
  check(axis_key != nullptr &&
            axis_key->control == "KeyW" &&
            axis_key->action_ids.size() == 1 &&
            axis_key->action_ids[0] == "move_axis" &&
            axis_key->binding_ids.size() == 2,
        "axis positive negative same key named");
  const inp::Conflict148* deadzone = conflict_of(
      conflicts, inp::ConflictKind148::DeadzoneOutOfRange);
  check(deadzone != nullptr &&
            contains(deadzone->detail, "deadzone=1.2") &&
            contains(deadzone->detail, "range=0..0.95"),
        "illegal deadzone named with range");
  check(conflict_of(conflicts,
                    inp::ConflictKind148::UnboundAction) !=
                nullptr &&
            conflict_of(conflicts,
                        inp::ConflictKind148::
                            OrphanBinding) != nullptr &&
            inp::conflict_count148(
                state,
                inp::ConflictKind148::SameKeySameContext) ==
                1,
        "unbound and orphan conflicts named");
  // Space in gameplay and ui is cross-context, and
  // no conflict names Space.
  bool space_conflict = false;
  for (const inp::Conflict148& conflict : conflicts)
    if (conflict.control == "Space") space_conflict = true;
  check(!space_conflict,
        "cross-context Space is not a conflict");

  const inp::Summary148 summary = inp::summary148(state);
  check(summary.context_count == 3 &&
            summary.action_count == 8 &&
            summary.button_count == 6 &&
            summary.axis_count == 2 &&
            summary.binding_count == 15 &&
            summary.bound_action_count == 7 &&
            summary.unbound_count == 1 &&
            summary.orphan_count == 1 &&
            summary.conflict_count == 6 &&
            summary.cross_context_shared_count == 1 &&
            contains(summary.status, "Conflicts:count=6") &&
            contains(summary.status,
                     "OrphanBinding:count=1"),
        "demo summary counts and named status");

  // Key queries.
  const inp::KeyQuery148 space_game = inp::bindings_for_key148(
      state, "gameplay", inp::Device148::Keyboard, "Space",
      0);
  const inp::KeyQuery148 space_ui = inp::bindings_for_key148(
      state, "ui", inp::Device148::Keyboard, "Space", 0);
  check(space_game.known &&
            space_game.action_ids.size() == 1 &&
            space_game.action_ids[0] == "jump" &&
            space_ui.known &&
            space_ui.action_ids.size() == 1 &&
            space_ui.action_ids[0] == "confirm",
        "key query per context Space");
  const inp::KeyQuery148 key_e = inp::bindings_for_key148(
      state, "gameplay", inp::Device148::Keyboard, "KeyE",
      0);
  check(key_e.known && key_e.action_ids.size() == 2,
        "key query KeyE drives two actions");
  const inp::KeyQuery148 missing_ctx =
      inp::bindings_for_key148(state, "menu",
                               inp::Device148::Keyboard,
                               "Space", 0);
  check(!missing_ctx.known &&
            contains(missing_ctx.status, "ContextMissing") &&
            contains(missing_ctx.status, "withheld"),
        "key query missing context withheld");
  const inp::KeyQuery148 orphan_key =
      inp::bindings_for_key148(state, "gameplay",
                               inp::Device148::Keyboard,
                               "KeyJ", 0);
  check(orphan_key.known && orphan_key.action_ids.empty() &&
            contains(orphan_key.status, "no_binding") &&
            contains(orphan_key.status, "orphans_excluded"),
        "key query orphan excluded disclosed");

  // Shaping queries.
  const inp::ShapeQuery148 illegal_shape =
      inp::shape_axis148(state, "move_axis", 0.5);
  check(!illegal_shape.known &&
            contains(illegal_shape.status,
                     "DeadzoneOutOfRange") &&
            contains(illegal_shape.status, "withheld"),
        "shape illegal deadzone withheld never zero");
  const inp::ShapeQuery148 button_shape =
      inp::shape_axis148(state, "jump", 0.5);
  check(!button_shape.known &&
            contains(button_shape.status,
                     "ButtonHasNoAxisValue"),
        "shape button withheld");
  const inp::ShapeQuery148 missing_shape =
      inp::shape_axis148(state, "nope", 0.5);
  check(!missing_shape.known &&
            contains(missing_shape.status, "ActionMissing"),
        "shape missing action withheld");
  const inp::ShapeQuery148 look_shape =
      inp::shape_axis148(state, "look_axis", 0.6);
  // (0.6-0.2)/0.8=0.5, sensitivity 1.5, inverted.
  check(look_shape.known && near(look_shape.value, -0.75),
        "shape look_axis deadzone sensitivity invert");
  const inp::ShapeQuery148 look_dead =
      inp::shape_axis148(state, "look_axis", 0.1);
  check(look_dead.known && near(look_dead.value, 0.0),
        "shape inside deadzone is a real zero");
  const inp::ShapeQuery148 nan_shape = inp::shape_axis148(
      state, "look_axis",
      std::numeric_limits<double>::quiet_NaN());
  check(!nan_shape.known &&
            contains(nan_shape.status, "RawAxisNotFinite"),
        "shape non-finite raw withheld");

  const std::string footer = inp::describe148(state);
  check(contains(footer, "registry=68") &&
            contains(footer, "i18n=114") &&
            contains(footer, "cjk_merge=359") &&
            contains(footer,
                     "real_device_input=NOT_DONE") &&
            contains(footer, "persistence=NOT_DONE") &&
            contains(footer,
                     "authored_mapping_only=true") &&
            contains(footer, "real_window=NOT_VERIFIED") &&
            contains(footer, "conflicts=6"),
        "describe footer caliber");
}

void test_edits_and_refusals() {
  inp::State148 state;
  check(inp::load_demo148(&state).empty(), "edits demo");

  // Heal the demo one edit at a time; pre-existing
  // conflicts never block an unrelated heal.
  check(inp::set_deadzone148(&state, "move_axis", 0.15)
            .empty() &&
            inp::conflict_count148(
                state,
                inp::ConflictKind148::DeadzoneOutOfRange) ==
                0 &&
            inp::shape_axis148(state, "move_axis", 0.575)
                    .known &&
            near(inp::shape_axis148(state, "move_axis",
                                    0.575)
                     .value,
                 0.5),
        "heal deadzone shaping known again");
  std::string before = inp::serialize148(state);
  refused_edit(state,
               inp::set_deadzone148(&state, "move_axis", 1.2),
               "DeadzoneOutOfRange",
               "edit creating illegal deadzone refused",
               before);
  refused_edit(state,
               inp::set_deadzone148(&state, "move_axis", -0.1),
               "DeadzoneOutOfRange",
               "negative deadzone refused", before);
  refused_edit(
      state,
      inp::set_sensitivity148(&state, "move_axis", 0.0),
      "SensitivityOutOfRange", "zero sensitivity refused",
      before);
  refused_edit(
      state,
      inp::set_sensitivity148(&state, "move_axis", 11.0),
      "SensitivityOutOfRange", "huge sensitivity refused",
      before);
  refused_edit(state,
               inp::set_deadzone148(&state, "nope", 0.2),
               "ActionMissing", "deadzone missing action",
               before);
  refused_edit(state,
               inp::set_deadzone148(nullptr, "move_axis",
                                    0.2),
               "NullTarget", "deadzone null", before);
  check(inp::set_sensitivity148(&state, "look_axis", 2.0)
                .empty() &&
            inp::set_invert148(&state, "look_axis", false)
                .empty() &&
            near(inp::shape_axis148(state, "look_axis", 0.6)
                     .value,
                 1.0),
        "set sensitivity and invert");

  // Same-key heal: drop crouch KeyE.
  check(inp::remove_binding148(&state, "bind_crouch_e")
                .empty() &&
            inp::conflict_count148(
                state,
                inp::ConflictKind148::SameKeySameContext) ==
                0,
        "heal same-key by removing crouch KeyE");
  // Shadow heal: move the chord to Ctrl+KeyC.
  check(inp::rebind_binding148(&state, "bind_crouch_ctrl_f",
                               inp::Device148::Keyboard,
                               "KeyC")
                .empty() &&
            inp::conflict_count148(
                state,
                inp::ConflictKind148::ModifierShadowed) == 0,
        "heal shadow by rebinding chord");
  // Axis heal: negative end moves to KeyS.
  check(inp::remove_binding148(&state, "bind_move_w_neg")
                .empty() &&
            inp::add_binding148(
                &state,
                make_binding("bind_move_s_neg", "move_axis",
                             inp::Device148::Keyboard, "KeyS",
                             0, inp::Direction148::Negative,
                             -1.0))
                .empty() &&
            inp::conflict_count148(
                state, inp::ConflictKind148::
                           AxisPositiveNegativeSameKey) ==
                0,
        "heal axis positive negative same key");
  // Unbound heal and orphan heal.
  check(inp::add_binding148(
            &state,
            make_binding("bind_photo_p", "photo_mode",
                         inp::Device148::Keyboard, "KeyP", 0,
                         inp::Direction148::None))
                .empty() &&
            inp::assign_binding148(&state, "bind_old_jump",
                                   "jump")
                .empty() &&
            inp::conflicts148(state).empty() &&
            inp::summary148(state).status == "ok" &&
            inp::summary148(state).bound_action_count == 8 &&
            inp::summary148(state).orphan_count == 0 &&
            inp::binding_context148(state,
                                    "bind_old_jump") ==
                "gameplay",
        "heal unbound and orphan summary ok");

  // Edits that would create a headline conflict are
  // refused by that conflict's name, byte-identical.
  before = inp::serialize148(state);
  refused_edit(
      state,
      inp::add_binding148(
          &state,
          make_binding("bind_photo_e", "photo_mode",
                       inp::Device148::Keyboard, "KeyE", 0,
                       inp::Direction148::None)),
      "SameKeySameContext",
      "add binding creating same-key refused", before);
  refused_edit(
      state,
      inp::add_binding148(
          &state,
          make_binding("bind_photo_shift_f", "photo_mode",
                       inp::Device148::Keyboard, "KeyF",
                       inp::kModShift148,
                       inp::Direction148::None)),
      "ModifierShadowed",
      "add chord shadowed by plain key refused", before);
  refused_edit(
      state,
      inp::add_binding148(
          &state,
          make_binding("bind_move_w_neg2", "move_axis",
                       inp::Device148::Keyboard, "KeyW", 0,
                       inp::Direction148::Negative, -1.0)),
      "AxisPositiveNegativeSameKey",
      "add axis negative on positive key refused", before);
  refused_edit(
      state,
      inp::add_binding148(
          &state,
          make_binding("bind_jump_space2", "jump",
                       inp::Device148::Keyboard, "Space", 0,
                       inp::Direction148::None)),
      "DuplicateBinding", "duplicate binding refused",
      before);
  refused_edit(
      state,
      inp::add_binding148(
          &state,
          make_binding("bind_jump_axis_dir", "jump",
                       inp::Device148::Keyboard, "KeyQ", 0,
                       inp::Direction148::Positive)),
      "DirectionKindMismatch",
      "button with axis direction refused", before);
  refused_edit(
      state,
      inp::add_binding148(
          &state,
          make_binding("bind_jump_scale", "jump",
                       inp::Device148::Keyboard, "KeyQ", 0,
                       inp::Direction148::None, 2.0)),
      "ButtonScaleInvalid", "button scale refused", before);
  refused_edit(
      state,
      inp::add_binding148(
          &state,
          make_binding("bind_ghost", "no_such_action",
                       inp::Device148::Keyboard, "KeyQ", 0,
                       inp::Direction148::None)),
      "BindingActionMissing",
      "add binding for missing action refused (edits "
      "never create orphans)",
      before);
  refused_edit(
      state,
      inp::add_binding148(
          &state,
          make_binding("bind_jump_space", "jump",
                       inp::Device148::Keyboard, "KeyQ", 0,
                       inp::Direction148::None)),
      "DuplicateBindingId", "duplicate binding id", before);
  refused_edit(
      state,
      inp::add_binding148(
          &state,
          make_binding("bind_bad_mod", "jump",
                       inp::Device148::Keyboard, "KeyQ", 16u,
                       inp::Direction148::None)),
      "ModifierMaskUnknown", "unknown modifier bits",
      before);
  refused_edit(
      state,
      inp::add_binding148(
          &state,
          make_binding("bind_bad_scale", "jump",
                       inp::Device148::Keyboard, "KeyQ", 0,
                       inp::Direction148::None, 0.0)),
      "BindingScaleOutOfRange", "zero scale refused",
      before);
  refused_edit(state,
               inp::rebind_binding148(
                   &state, "bind_photo_p",
                   inp::Device148::Keyboard, "KeyE"),
               "SameKeySameContext",
               "rebind into same-key refused", before);
  refused_edit(state,
               inp::rebind_binding148(
                   &state, "bind_crouch_ctrl_f",
                   inp::Device148::Keyboard, "KeyF"),
               "ModifierShadowed",
               "rebind chord back under plain key refused",
               before);
  refused_edit(state,
               inp::set_binding_direction148(
                   &state, "bind_jump_space",
                   inp::Direction148::Positive),
               "DirectionKindMismatch",
               "button binding direction refused", before);
  refused_edit(state,
               inp::set_binding_scale148(
                   &state, "bind_jump_space", 2.0),
               "ButtonScaleInvalid",
               "button binding scale refused", before);
  refused_edit(state,
               inp::set_binding_modifiers148(
                   &state, "bind_jump_space", 16u),
               "ModifierMaskUnknown",
               "unknown modifier bits refused", before);
  refused_edit(state,
               inp::remove_binding148(&state, "nope"),
               "BindingMissing", "remove missing binding",
               before);
  refused_edit(state,
               inp::assign_binding148(&state, "bind_photo_p",
                                      "nope"),
               "BindingActionMissing",
               "assign to missing action", before);

  // allow_shared: both sides marked exempts the
  // same-key group; unmarking into a clash refuses.
  check(inp::set_binding_shared148(&state, "bind_interact_e",
                                   true)
                .empty(),
        "mark interact KeyE shared (partial heal allowed)");
  check(inp::add_binding148(
            &state,
            make_binding("bind_photo_e", "photo_mode",
                         inp::Device148::Keyboard, "KeyE", 0,
                         inp::Direction148::None, 1.0, true))
                .empty() &&
            inp::conflicts148(state).empty(),
        "shared same-key group exempt");
  before = inp::serialize148(state);
  refused_edit(state,
               inp::set_binding_shared148(
                   &state, "bind_photo_e", false),
               "SameKeySameContext",
               "unmarking shared into clash refused", before);
  check(inp::remove_binding148(&state, "bind_photo_e")
            .empty(),
        "remove shared photo KeyE again");

  // Context edits.
  check(inp::add_context148(&state, "menu", 3).empty() &&
            inp::set_context_layer148(&state, "menu", 4)
                .empty() &&
            inp::find_context148(state, "menu")->layer == 4,
        "add context and set layer");
  check(inp::rename_context148(&state, "vehicle",
                               "driving")
                .empty() &&
            inp::find_action148(state, "horn")->context ==
                "driving" &&
            inp::action_layer148(state, "horn") == 2,
        "rename context rewrites actions");
  before = inp::serialize148(state);
  refused_edit(state,
               inp::add_context148(&state, "menu", 5),
               "DuplicateContext", "duplicate context",
               before);
  refused_edit(state,
               inp::add_context148(&state, "bad name!", 5),
               "ContextNameInvalid", "invalid context name",
               before);
  refused_edit(state,
               inp::add_context148(&state, "extra", 32),
               "ContextLayerOutOfRange", "layer past cap",
               before);
  refused_edit(state,
               inp::remove_context148(&state, "gameplay"),
               "DefaultContextRemovalRefused",
               "default context removal refused", before);
  refused_edit(state,
               inp::remove_context148(&state, "driving"),
               "ContextInUse", "context in use removal",
               before);
  refused_edit(state,
               inp::remove_context148(&state, "nope"),
               "ContextMissing", "remove missing context",
               before);
  refused_edit(state,
               inp::rename_context148(&state, "gameplay",
                                      "play"),
               "DefaultContextRenameRefused",
               "default context rename refused", before);
  refused_edit(state,
               inp::rename_context148(&state, "menu", "ui"),
               "DuplicateContext", "rename context clash",
               before);
  check(inp::remove_context148(&state, "menu").empty() &&
            inp::find_context148(state, "menu") == nullptr,
        "remove unused context");

  // Action edits.
  check(inp::add_action148(&state, "dash",
                           inp::ActionKind148::Button, "ui",
                           0.1, 1.0, false)
                .empty() &&
            inp::conflict_count148(
                state,
                inp::ConflictKind148::UnboundAction) == 1,
        "add action starts unbound named");
  check(inp::add_binding148(
            &state,
            make_binding("bind_dash_space", "dash",
                         inp::Device148::Keyboard, "Space", 0,
                         inp::Direction148::None, 1.0, true))
                .empty() == false,
        "dash Space in ui clashes with confirm unshared");
  check(inp::set_binding_shared148(
            &state, "bind_confirm_space", true)
                .empty() &&
            inp::add_binding148(
                &state,
                make_binding("bind_dash_space", "dash",
                             inp::Device148::Keyboard,
                             "Space", 0,
                             inp::Direction148::None, 1.0,
                             true))
                .empty() &&
            inp::conflicts148(state).empty(),
        "shared ui Space group exempt");
  before = inp::serialize148(state);
  refused_edit(state,
               inp::add_action148(&state, "dash",
                                  inp::ActionKind148::Button,
                                  "ui", 0.1, 1.0, false),
               "DuplicateAction", "duplicate action", before);
  refused_edit(state,
               inp::add_action148(&state, "warp",
                                  inp::ActionKind148::Button,
                                  "nope", 0.1, 1.0, false),
               "ContextMissing", "action in missing context",
               before);
  refused_edit(state,
               inp::add_action148(&state, "warp",
                                  inp::ActionKind148::Axis,
                                  "ui", 2.0, 1.0, false),
               "DeadzoneOutOfRange",
               "action with illegal deadzone refused",
               before);
  refused_edit(
      state,
      inp::add_action148(
          &state, "warp",
          static_cast<inp::ActionKind148>(7), "ui", 0.1, 1.0,
          false),
      "ActionKindUnknown", "unknown action kind", before);
  refused_edit(state,
               inp::set_action_context148(&state, "dash",
                                          "nope"),
               "ContextMissing", "move action missing context",
               before);
  refused_edit(state,
               inp::set_action_kind148(
                   &state, "move_axis",
                   inp::ActionKind148::Button),
               "DirectionKindMismatch",
               "axis to button with direction bindings "
               "refused",
               before);
  check(inp::rename_action148(&state, "dash", "sprint")
                .empty() &&
            inp::find_binding148(state, "bind_dash_space")
                    ->action_id == "sprint",
        "rename action rewrites bindings");
  // Removing sprint orphans its binding; renaming
  // another action onto "sprint" would adopt it.
  check(inp::remove_action148(&state, "sprint").empty() &&
            inp::summary148(state).orphan_count == 1 &&
            inp::binding_context148(state,
                                    "bind_dash_space")
                .empty(),
        "remove action orphans binding withheld");
  before = inp::serialize148(state);
  refused_edit(state,
               inp::rename_action148(&state, "jump",
                                     "sprint"),
               "OrphanAdoptionRefused",
               "rename adopting orphan refused", before);
  refused_edit(state,
               inp::rename_action148(&state, "jump",
                                     "interact"),
               "DuplicateAction", "rename action clash",
               before);
  refused_edit(state,
               inp::remove_action148(&state, "nope"),
               "ActionMissing", "remove missing action",
               before);
  check(inp::assign_binding148(&state, "bind_dash_space",
                               "confirm")
                .empty() == false,
        "assign orphan Space onto confirm duplicates");
  check(inp::remove_binding148(&state, "bind_dash_space")
                .empty() &&
            inp::conflicts148(state).empty(),
        "remove orphan binding summary ok again");

  // Subset-modifier shadowing and one-sided axis /
  // sensitivity diagnostics on a fresh authored state
  // (seeded through serialization-free direct rows is
  // not possible via edits, so build via demo-free
  // edits that the API allows, then check the
  // diagnostics the API cannot create by refusing).
  inp::State148 small = inp::make_default_state148();
  check(inp::add_action148(&small, "use",
                           inp::ActionKind148::Button,
                           "gameplay", 0.1, 1.0, false)
                .empty() &&
            inp::add_action148(&small, "alt_use",
                               inp::ActionKind148::Button,
                               "gameplay", 0.1, 1.0, false)
                .empty() &&
            inp::add_binding148(
                &small,
                make_binding("bind_use_shift_f", "use",
                             inp::Device148::Keyboard,
                             "KeyF", inp::kModShift148,
                             inp::Direction148::None))
                .empty(),
        "small state subset chord seed");
  const std::string small_before =
      inp::serialize148(small);
  refused_edit(
      small,
      inp::add_binding148(
          &small,
          make_binding("bind_alt_ctrl_shift_f", "alt_use",
                       inp::Device148::Keyboard, "KeyF",
                       inp::kModCtrl148 |
                           inp::kModShift148,
                       inp::Direction148::None)),
      "ModifierShadowed",
      "subset Shift+F shadows Ctrl+Shift+F refused",
      small_before);
  check(inp::add_action148(&small, "throttle",
                           inp::ActionKind148::Axis,
                           "gameplay", 0.1, 1.0, false)
                .empty() &&
            inp::add_binding148(
                &small,
                make_binding("bind_throttle_w", "throttle",
                             inp::Device148::Keyboard,
                             "KeyW", 0,
                             inp::Direction148::Positive))
                .empty() &&
            inp::conflict_count148(
                small,
                inp::ConflictKind148::AxisOneSided) == 1 &&
            inp::conflict_count148(
                small,
                inp::ConflictKind148::UnboundAction) == 1,
        "one-sided axis and unbound named");

  // Capacity: fill contexts to the cap.
  inp::State148 packed = inp::make_default_state148();
  for (int i = 1; i < 32; ++i)
    check(inp::add_context148(
              &packed, "context_" + std::to_string(i), i)
              .empty(),
          "fill context table to cap");
  check(packed.contexts.size() == 32, "32 contexts at cap");
  const std::string packed_before =
      inp::serialize148(packed);
  refused_edit(packed,
               inp::add_context148(&packed, "overflow", 1),
               "TooManyContexts", "context capacity refused",
               packed_before);

  // Clear returns to the default context only.
  check(inp::clear148(&state).empty() &&
            state.contexts.size() == 1 &&
            state.actions.empty() && state.bindings.empty(),
        "clear to default context only");
  before = inp::serialize148(state);
  refused_edit(state, inp::clear148(nullptr), "NullTarget",
               "clear null", before);
  refused_edit(state, inp::load_demo148(nullptr),
               "NullTarget", "load demo null", before);
}

void test_serialization() {
  inp::State148 state;
  check(inp::load_demo148(&state).empty(), "ser demo");
  const std::string text = inp::serialize148(state);
  check(contains(text, "weftforge-input148 1") &&
            contains(text, "default_context=gameplay") &&
            contains(text, "contexts count=3") &&
            contains(text, "actions count=8") &&
            contains(text, "bindings count=15") &&
            contains(text, "action=legacy_jump"),
        "serialized form anchors");
  inp::State148 restored;
  check(inp::deserialize148(text, &restored).empty() &&
            inp::serialize148(restored) == text,
        "serialization round-trip exact");
  check(restored.contexts.size() == 3 &&
            restored.actions.size() == 8 &&
            restored.bindings.size() == 15 &&
            inp::summary148(restored).orphan_count == 1 &&
            inp::summary148(restored).conflict_count == 6,
        "round-trip keeps orphan and conflicts");
  check(inp::find_action148(restored, "move_axis") !=
                nullptr &&
            near(inp::find_action148(restored, "move_axis")
                     ->deadzone,
                 1.2),
        "round-trip keeps illegal deadzone diagnostic");

  const auto malformed = [&](const std::string& bad,
                             const char* needle,
                             const char* what) {
    inp::State148 target;
    check(inp::load_demo148(&target).empty(),
          "malformed target demo");
    const std::string target_before =
        inp::serialize148(target);
    const std::string error =
        inp::deserialize148(bad, &target);
    check(contains(error, needle), what);
    check(inp::serialize148(target) == target_before,
          "malformed leaves target byte-identical");
  };
  const auto replaced = [&](const char* from,
                            const char* to) {
    std::string bad = text;
    const std::size_t at = bad.find(from);
    check(at != std::string::npos, "replace anchor found");
    bad.replace(at, std::string(from).size(), to);
    return bad;
  };
  malformed(replaced("weftforge-input148 1",
                     "weftforge-input148 2"),
            "MalformedText:header", "bad header");
  malformed(replaced("default_context=gameplay",
                     "default_context=play"),
            "DefaultContextMismatch", "bad default context");
  malformed(replaced("authored_mapping_only=1",
                     "authored_mapping_only=0"),
            "AuthoredMappingOnlyRequired",
            "authored flag required");
  malformed(replaced("contexts count=3",
                     "contexts count=4"),
            "MalformedText", "context count mismatch");
  malformed(replaced("actions count=8", "actions count=7"),
            "MalformedText", "action count mismatch");
  malformed(replaced("bindings count=15",
                     "bindings count=14"),
            "MalformedText", "binding count mismatch");
  malformed(replaced("context name=ui layer=1",
                     "context name=gameplay layer=1"),
            "DuplicateContext",
            "serialized duplicate context");
  malformed(replaced("context name=gameplay layer=0",
                     "context name=play layer=0"),
            "ContextMissing",
            "serialized default context missing");
  malformed(replaced("layer=2", "layer=32"),
            "ContextLayerOutOfRange",
            "serialized layer out of range");
  malformed(replaced("layer=1", "layer=x"),
            "MalformedText:context_line",
            "bad layer number");
  malformed(replaced("id=interact", "id=jump"),
            "DuplicateAction", "serialized duplicate action");
  malformed(replaced("kind=axis context=gameplay "
                     "deadzone=1.2",
                     "kind=chord context=gameplay "
                     "deadzone=1.2"),
            "ActionKindUnknown", "unknown action kind");
  malformed(replaced("context=vehicle", "context=nope"),
            "ContextMissing",
            "serialized action context missing");
  malformed(replaced("deadzone=0.20000000000000001",
                     "deadzone=nan"),
            "MalformedText:action_line",
            "non-finite deadzone refused");
  malformed(replaced("invert=1", "invert=2"),
            "MalformedText:action_line", "bad invert flag");
  malformed(replaced("id=bind_jump_pad", "id=bind_jump_space"),
            "DuplicateBindingId",
            "serialized duplicate binding id");
  malformed(replaced("device=mouse", "device=touch"),
            "DeviceUnknown", "unknown device");
  malformed(replaced("direction=analog", "direction=side"),
            "DirectionUnknown", "unknown direction");
  malformed(replaced("modifiers=1", "modifiers=16"),
            "ModifierMaskUnknown",
            "serialized unknown modifier bits");
  malformed(replaced("modifiers=1", "modifiers=x"),
            "MalformedText:binding_line",
            "bad modifiers number");
  malformed(replaced("scale=-1", "scale=0"),
            "BindingScaleOutOfRange",
            "serialized zero scale");
  malformed(replaced("shared=0\nend", "shared=2\nend"),
            "MalformedText:binding_line", "bad shared flag");
  malformed(text.substr(0, text.size() - 4),
            "MalformedText:end_line", "missing end");
  malformed(text + "extra\n", "MalformedText:trailing",
            "trailing lines refused");
  malformed("", "MalformedText:header", "empty text");
  check(contains(inp::deserialize148(text, nullptr),
                 "NullTarget"),
        "deserialize null refused");

  // A healed state round-trips conflict-free.
  inp::State148 healed;
  check(inp::load_demo148(&healed).empty() &&
            inp::set_deadzone148(&healed, "move_axis", 0.15)
                .empty() &&
            inp::remove_binding148(&healed, "bind_crouch_e")
                .empty() &&
            inp::rebind_binding148(&healed,
                                   "bind_crouch_ctrl_f",
                                   inp::Device148::Keyboard,
                                   "KeyC")
                .empty() &&
            inp::remove_binding148(&healed,
                                   "bind_move_w_neg")
                .empty() &&
            inp::add_binding148(
                &healed,
                make_binding("bind_move_s_neg", "move_axis",
                             inp::Device148::Keyboard,
                             "KeyS", 0,
                             inp::Direction148::Negative,
                             -1.0))
                .empty() &&
            inp::add_binding148(
                &healed,
                make_binding("bind_photo_p", "photo_mode",
                             inp::Device148::Keyboard,
                             "KeyP", 0,
                             inp::Direction148::None))
                .empty() &&
            inp::assign_binding148(&healed, "bind_old_jump",
                                   "jump")
                .empty(),
        "healed state for round-trip");
  const std::string healed_text =
      inp::serialize148(healed);
  inp::State148 healed_restored;
  check(inp::deserialize148(healed_text, &healed_restored)
                .empty() &&
            inp::serialize148(healed_restored) ==
                healed_text &&
            inp::conflicts148(healed_restored).empty(),
        "healed round-trip conflict-free");
}
// ---- Headless frames -----------------------------
// The real Input Mapping panel
// (draw_input_mapping) with the conflict section
// inside, CPU-rasterized.
// EditorApp::frame needs an RHI device, so this is
// the real panel window, not a captured whole
// EditorApp frame.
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




inp60::InputMap sample_map() {
  inp60::InputMap map;
  inp60::InputAction jump;
  jump.id = "jump";
  jump.kind = inp60::ActionKind::Button;
  map.actions.push_back(jump);
  inp60::InputAction move;
  move.id = "move_axis";
  move.kind = inp60::ActionKind::Axis;
  move.deadzone = 0.15;
  map.actions.push_back(move);
  inp60::KeyBinding space;
  space.action_id = "jump";
  space.key = "Space";
  map.bindings.push_back(space);
  inp60::KeyBinding stick;
  stick.action_id = "move_axis";
  stick.key = "LeftStickY";
  map.bindings.push_back(stick);
  check(inp60::validate_map(map).empty(),
        "frame input60 map validates");
  return map;
}

struct Frame148 {
  p78::InputState state;
  inp60::InputMap map;
  p78::InputResult result;
};

void render_frame148(Frame148& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p78::draw_input_mapping(
      "Input Mapping###input", &frame.state, &frame.map);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "input panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 1550;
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

  Frame148 frame;
  frame.map = sample_map();
  frame.state.selected_action = "move_axis";
  inp::State148& conflict_map = frame.state.input148;
  check(inp::load_demo148(&conflict_map).empty(),
        "frame load authored demo");
  conflict_map.last_status =
      "loaded authored demo (3 contexts, 8 actions, "
      "15 bindings, 6 named conflicts, nothing polled)";
  conflict_map.last_error =
      "Input148SameKeySameContext:context=gameplay:"
      "device=keyboard:control=KeyE:actions=interact,"
      "crouch:bindings=bind_interact_e,bind_crouch_e:"
      "modifiers=none";
  render_frame148(frame, ui, width, height);
  const inp::Probe148& probe =
      frame.result.input148_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.actions_shown == 2 &&
            frame.result.bindings_shown == 2 &&
            probe.context_count == 3 &&
            probe.action_count == 8 &&
            probe.binding_count == 15 &&
            probe.bound_action_count == 7 &&
            probe.unbound_count == 1 &&
            probe.orphan_count == 1 &&
            probe.conflict_count == 6 &&
            probe.context_rows.size() == 3 &&
            probe.action_rows.size() == 8 &&
            probe.binding_rows.size() == 15 &&
            probe.conflicts.size() == 6 &&
            probe.authored_mapping_only,
        "conflict section inside input panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "real_device_input=NOT_DONE") &&
            contains(probe.footer,
                     "authored_mapping_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber");
  const std::vector<std::uint8_t> en_image =
      capture("input148_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en input panel rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              probe.footer.c_str());

  // Heal every demo conflict through the API:
  // deadzone fixed, same-key dropped, chord moved,
  // axis negative moved, photo bound, orphan
  // assigned. Summary goes ok, sibling rows read.
  check(inp::set_deadzone148(&conflict_map, "move_axis",
                             0.15)
                .empty() &&
            inp::remove_binding148(&conflict_map,
                                   "bind_crouch_e")
                .empty() &&
            inp::rebind_binding148(&conflict_map,
                                   "bind_crouch_ctrl_f",
                                   inp::Device148::Keyboard,
                                   "KeyC")
                .empty() &&
            inp::remove_binding148(&conflict_map,
                                   "bind_move_w_neg")
                .empty() &&
            inp::add_binding148(
                &conflict_map,
                make_binding("bind_move_s_neg", "move_axis",
                             inp::Device148::Keyboard,
                             "KeyS", 0,
                             inp::Direction148::Negative,
                             -1.0))
                .empty() &&
            inp::add_binding148(
                &conflict_map,
                make_binding("bind_photo_p", "photo_mode",
                             inp::Device148::Keyboard,
                             "KeyP", 0,
                             inp::Direction148::None))
                .empty() &&
            inp::assign_binding148(&conflict_map,
                                   "bind_old_jump", "jump")
                .empty(),
        "frame heal every demo conflict");
  conflict_map.last_error.clear();
  conflict_map.last_status =
      "all conflicts healed (deadzone fixed, KeyE "
      "clash dropped, chord moved, axis negative on "
      "KeyS, photo bound, orphan assigned; real "
      "device input NOT_DONE)";
  render_frame148(frame, ui, width, height);
  check(probe.drawn && probe.conflict_count == 0 &&
            probe.unbound_count == 0 &&
            probe.orphan_count == 0 &&
            probe.bound_action_count == 8 &&
            probe.binding_count == 15 &&
            probe.summary.status == "ok" &&
            probe.action_rows.size() == 8 &&
            probe.action_rows[0].status == "ok" &&
            probe.binding_rows.size() == 15,
        "healed map stands in frame, rows read");
  (void)capture("input148_en_healed.png");

  // Null targets refused by name (legacy paths).
  p78::InputResult null_result = p78::draw_input_mapping(
      "Input Mapping###input", nullptr, &frame.map);
  check(contains(null_result.draw.error, "NullRefused"),
        "input null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance148-20261227";
  test_verdict_and_demo();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor148 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
