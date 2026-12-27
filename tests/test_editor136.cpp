// 136th cut B group: prefab instance override
// diff visualisation / revert data layer
// (editor_prefab136.h over prefab59, mounted as
// a section of the existing Prefab panel in
// panels84 draw_prefab). Covers:
//   - registration verdict: section of the
//     Prefab panel, not a new panel -- registry
//     stays 68, i18n table 114, mounted in
//     EditorApp through draw_prefab;
//   - diff list: base vs override rows in
//     expansion order with kind/source/depth,
//     clean fields counted and optionally
//     listed, clean instance has no rows;
//   - dangling rows named by state (node gone,
//     property gone, kind mismatch, redundant
//     equal), never silently dropped; a prefab
//     that no longer expands is a named error
//     with no invented rows;
//   - revert transactions: single field, node,
//     whole instance and all-or-nothing batch,
//     each with a receipt of removed entries;
//     not-overridden / empty batch / duplicate
//     batch entry / clean revert-all / null
//     are named refusals leaving the instance
//     byte-identical;
//   - restore of a receipt through prefab59
//     validation; already-overridden, redundant
//     against a changed base, dangling target,
//     wrong instance and empty receipt refuse
//     by name, instance untouched;
//   - value formatting and row/describe text;
//   - panels84 mount smoke: the real draw_prefab
//     submits vertices with the section inside;
//   - headless whole-window frames CPU-
//     rasterized to PNG evidence (mirrored
//     chrome around the real diff section):
//     injected per-field Revert click drops one
//     override, injected Revert All cleans the
//     instance, dangling rows stand named.
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame needs
// an RHI device, so the evidence mirrors the
// editor chrome around the real section, not a
// captured EditorApp frame; the EditorApp mount
// itself is verified by editor_app.cpp
// syntax-only -Werror plus the draw_prefab
// smoke here, not by a running editor. Scene
// instantiation NOT_VERIFIED. A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the
// editor core document sources and vendored
// ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor136.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance136-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_panels84.h"
#include "weftforge/editor/editor_prefab136.h"
#include "weftforge/editor/editor_recent118.h"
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

namespace p59 = wf::editor::prefab59;
namespace p6 = wf::editor::prefab136;
namespace p84 = wf::editor::panels84;
namespace rc = wf::editor::recent118;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

// ---- Fixture --------------------------------------
// lamp: root(brightness/on/label) + bulb(watt).
// room_set: root "set" nests lamp and overrides
// brightness at definition level, child extra
// (offset). Expansion: set, set/bulb, set/extra.
p59::PrefabLibrary make_library() {
  p59::PrefabLibrary library;
  p59::PrefabDef lamp;
  lamp.id = "lamp";
  p59::PrefabNode lamp_root;
  lamp_root.name = "root";
  lamp_root.properties["brightness"] =
      p59::PropValue::num(1.5);
  lamp_root.properties["on"] = p59::PropValue::flag(true);
  lamp_root.properties["label"] =
      p59::PropValue::str("lamp");
  p59::PrefabNode bulb;
  bulb.name = "bulb";
  bulb.parent = "root";
  bulb.properties["watt"] = p59::PropValue::num(60.0);
  lamp.nodes.push_back(lamp_root);
  lamp.nodes.push_back(bulb);
  check(library.add(lamp).empty(), "fixture lamp added");
  p59::PrefabDef room;
  room.id = "room_set";
  p59::PrefabNode set_root;
  set_root.name = "set";
  set_root.nested_prefab = "lamp";
  set_root.properties["brightness"] =
      p59::PropValue::num(2.0);
  p59::PrefabNode extra;
  extra.name = "extra";
  extra.parent = "set";
  extra.properties["offset"] = p59::PropValue::num(0.5);
  room.nodes.push_back(set_root);
  room.nodes.push_back(extra);
  check(library.add(room).empty(), "fixture room added");
  return library;
}

p59::PrefabInstance make_instance(
    const p59::PrefabLibrary& library, bool overridden) {
  p59::PrefabInstance instance;
  check(library.make_instance("inst_a", "room_set",
                              &instance)
            .empty(),
        "fixture instance made");
  if (overridden) {
    check(library.set_override(&instance, "set",
                               "brightness",
                               p59::PropValue::num(3.25))
              .empty(),
          "fixture override brightness");
    check(library.set_override(&instance, "set", "on",
                               p59::PropValue::flag(false))
              .empty(),
          "fixture override on");
    check(library.set_override(&instance, "set/bulb",
                               "watt",
                               p59::PropValue::num(40.0))
              .empty(),
          "fixture override watt");
    check(library.set_override(&instance, "set/extra",
                               "offset",
                               p59::PropValue::num(0.75))
              .empty(),
          "fixture override offset");
  }
  return instance;
}

const p6::DiffRow136* find_row(const p6::Diff136& diff,
                               const char* path,
                               const char* property) {
  for (const p6::DiffRow136& row : diff.rows)
    if (row.path == path && row.property == property)
      return &row;
  return nullptr;
}

void test_verdict_and_diff() {
  check(!p6::kRealWindowVerified &&
            !p6::kRealClickVerified &&
            !p6::kGpuUploadVerified &&
            !p6::kSceneInstantiationVerified &&
            p6::kEditorAppMounted &&
            !p6::kRegisteredAsPanel &&
            p6::kEmbeddedInPrefabPanel &&
            p6::kAppPanelCount136 == 68 &&
            !p6::kA3Authorized &&
            !p6::kBeyondUeClaimed,
        "136 verdict constants");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");

  const p59::PrefabLibrary library = make_library();
  const p59::PrefabInstance instance =
      make_instance(library, true);
  const p6::Diff136 diff = p6::diff136(library, instance);
  check(diff.ok(), "diff ok");
  check(diff.total_fields == 5 &&
            diff.overridden_fields == 4 &&
            diff.clean_fields == 1 &&
            diff.redundant_fields == 0 &&
            diff.dangling_fields == 0,
        "diff counts 5/4/1/0/0");
  check(diff.rows.size() == 4, "diff rows overridden only");
  // Expansion order: set props (name order), bulb,
  // extra; label is clean and absent.
  check(diff.rows[0].path == "set" &&
            diff.rows[0].property == "brightness" &&
            diff.rows[1].property == "on" &&
            diff.rows[2].path == "set/bulb" &&
            diff.rows[3].path == "set/extra",
        "diff rows expansion order");
  const p6::DiffRow136* bright =
      find_row(diff, "set", "brightness");
  check(bright != nullptr && bright->has_base &&
            bright->base_value.number == 2.0 &&
            bright->has_override &&
            bright->override_value.number == 3.25 &&
            bright->state == p6::DiffState136::Overridden &&
            bright->source_prefab == "lamp" &&
            bright->depth == 1,
        "brightness base 2.0 (host def) vs override 3.25");
  const p6::DiffRow136* on = find_row(diff, "set", "on");
  check(on != nullptr && on->base_value.boolean &&
            !on->override_value.boolean,
        "on base true vs override false");
  const p6::DiffRow136* offset =
      find_row(diff, "set/extra", "offset");
  check(offset != nullptr &&
            offset->source_prefab == "room_set" &&
            offset->depth == 0 &&
            offset->base_value.number == 0.5 &&
            offset->override_value.number == 0.75,
        "offset source/depth/base/override");
  check(contains(p6::row_text136(*bright),
                 "set.brightness [number] 2 -> 3.25"),
        "row text base -> override");
  const std::string described = p6::describe136(diff);
  check(contains(described, "registry=68") &&
            contains(described, "panel=0") &&
            contains(described, "mounted=1") &&
            contains(described, "real_window=NOT_VERIFIED") &&
            contains(described,
                     "scene_instantiation=NOT_VERIFIED"),
        "describe caliber line");

  const p6::Diff136 all =
      p6::diff136(library, instance, true);
  check(all.rows.size() == 5, "include_clean lists all");
  const p6::DiffRow136* label =
      find_row(all, "set", "label");
  check(label != nullptr &&
            label->state == p6::DiffState136::Clean &&
            !label->has_override &&
            label->base_value.text == "lamp",
        "clean label row");
  check(contains(p6::row_text136(*label), "(clean)"),
        "clean row text");

  const p59::PrefabInstance clean =
      make_instance(library, false);
  const p6::Diff136 clean_diff = p6::diff136(library, clean);
  check(clean_diff.ok() && clean_diff.rows.empty() &&
            clean_diff.clean_fields == 5 &&
            clean_diff.overridden_fields == 0,
        "clean instance diff empty");
}

void test_dangling_rows() {
  const p59::PrefabLibrary library = make_library();
  p59::PrefabInstance instance =
      make_instance(library, false);
  // Hand-crafted overrides the data layer would
  // never record today: definition changed under
  // the instance in four distinct ways.
  instance.overrides["gone"]["brightness"] =
      p59::PropValue::num(9.0);
  instance.overrides["set"]["vanished"] =
      p59::PropValue::num(9.0);
  instance.overrides["set"]["on"] =
      p59::PropValue::num(1.0);  // kind mismatch
  instance.overrides["set"]["brightness"] =
      p59::PropValue::num(2.0);  // redundant equal
  const p6::Diff136 diff = p6::diff136(library, instance);
  check(diff.ok() && diff.rows.size() == 4,
        "dangling diff rows all present");
  check(diff.dangling_fields == 3 &&
            diff.redundant_fields == 1 &&
            diff.overridden_fields == 0,
        "dangling counts 3+1");
  const p6::DiffRow136* node =
      find_row(diff, "gone", "brightness");
  check(node != nullptr &&
            node->state == p6::DiffState136::DanglingNode &&
            !node->has_base && node->dangling(),
        "dangling node row named");
  const p6::DiffRow136* prop =
      find_row(diff, "set", "vanished");
  check(prop != nullptr &&
            prop->state ==
                p6::DiffState136::DanglingProperty &&
            prop->source_prefab == "lamp",
        "dangling property row named");
  const p6::DiffRow136* kind = find_row(diff, "set", "on");
  check(kind != nullptr &&
            kind->state == p6::DiffState136::KindMismatch &&
            kind->has_base && kind->has_override,
        "kind mismatch row named");
  const p6::DiffRow136* red =
      find_row(diff, "set", "brightness");
  check(red != nullptr &&
            red->state == p6::DiffState136::RedundantEqual,
        "redundant equal row named");
  check(contains(p6::row_text136(*node), "(no base)") &&
            contains(p6::row_text136(*node),
                     "dangling_node"),
        "dangling row text");
  // Dangling overrides stay revertible (cleanup).
  p6::RevertReceipt136 receipt;
  check(p6::revert_field136(&instance, "gone", "brightness",
                            &receipt)
            .empty() &&
            receipt.entries.size() == 1 &&
            instance.override_count() == 3,
        "dangling field revertible");

  // Prefab gone entirely: named error, no rows.
  p59::PrefabInstance orphan = make_instance(library, true);
  orphan.prefab_id = "removed_prefab";
  const p6::Diff136 bad = p6::diff136(library, orphan);
  check(!bad.ok() && bad.rows.empty() &&
            contains(bad.error, "Prefab136:BaseUnavailable") &&
            contains(bad.error, "PrefabUnknown"),
        "base unavailable named, rows empty");
  // ...but whole-instance cleanup still works.
  check(p6::revert_all136(&orphan).empty() &&
            orphan.override_count() == 0,
        "orphan revert-all cleanup");
}

void test_revert_transactions() {
  const p59::PrefabLibrary library = make_library();

  p59::PrefabInstance instance =
      make_instance(library, true);
  p6::RevertReceipt136 receipt;
  check(p6::revert_field136(&instance, "set", "brightness",
                            &receipt)
            .empty(),
        "revert field ok");
  check(receipt.scope == "field" &&
            receipt.entries.size() == 1 &&
            receipt.entries[0].value.number == 3.25 &&
            receipt.remaining_overrides == 3 &&
            !instance.is_overridden("set", "brightness") &&
            instance.is_overridden("set", "on"),
        "revert field receipt + state");
  const auto before = instance.overrides;
  const std::string again = p6::revert_field136(
      &instance, "set", "brightness");
  check(contains(again, "Prefab136:FieldNotOverridden") &&
            contains(again, "unchanged=true") &&
            instance.overrides == before,
        "revert not-overridden refused unchanged");
  check(contains(p6::revert_field136(nullptr, "set", "on"),
                 "Prefab136:NullInstance"),
        "revert null refused");

  check(p6::revert_node136(&instance, "set/bulb", &receipt)
            .empty() &&
            receipt.scope == "node" &&
            receipt.entries.size() == 1 &&
            instance.override_count() == 2,
        "revert node ok");
  check(contains(p6::revert_node136(&instance, "set/bulb"),
                 "Prefab136:NodeNotOverridden") &&
            instance.override_count() == 2,
        "revert node again refused unchanged");

  // Batch: one missing field poisons the batch.
  std::vector<p6::FieldRef136> batch;
  p6::FieldRef136 ref_a;
  ref_a.path = "set";
  ref_a.property = "on";
  p6::FieldRef136 ref_b;
  ref_b.path = "set/extra";
  ref_b.property = "missing";
  batch.push_back(ref_a);
  batch.push_back(ref_b);
  const auto before_batch = instance.overrides;
  check(contains(p6::revert_batch136(&instance, batch),
                 "Prefab136:FieldNotOverridden") &&
            instance.overrides == before_batch,
        "batch all-or-nothing on missing field");
  batch[1].property = "offset";
  batch.push_back(ref_a);  // duplicate
  check(contains(p6::revert_batch136(&instance, batch),
                 "Prefab136:DuplicateBatchField") &&
            instance.overrides == before_batch,
        "batch duplicate refused unchanged");
  batch.pop_back();
  check(p6::revert_batch136(&instance, batch, &receipt)
            .empty() &&
            receipt.scope == "batch" &&
            receipt.entries.size() == 2 &&
            instance.override_count() == 0,
        "batch revert ok");
  check(contains(p6::revert_batch136(&instance, {}),
                 "Prefab136:EmptyBatchRefused"),
        "empty batch refused");
  check(contains(p6::revert_all136(&instance),
                 "Prefab136:NoOverridesToRevert"),
        "clean revert-all refused named");

  p59::PrefabInstance whole = make_instance(library, true);
  check(p6::revert_all136(&whole, &receipt).empty() &&
            receipt.scope == "instance" &&
            receipt.entries.size() == 4 &&
            receipt.remaining_overrides == 0 &&
            whole.override_count() == 0,
        "revert all ok with receipt");
  const p6::Diff136 after = p6::diff136(library, whole);
  check(after.rows.empty() && after.clean_fields == 5,
        "diff clean after revert all");
}

void test_restore() {
  const p59::PrefabLibrary library = make_library();
  p59::PrefabInstance instance =
      make_instance(library, true);
  p6::RevertReceipt136 receipt;
  check(p6::revert_all136(&instance, &receipt).empty(),
        "restore setup revert all");
  std::size_t restored = 0;
  check(p6::restore136(library, &instance, receipt,
                       &restored)
            .empty() &&
            restored == 4 &&
            instance.override_count() == 4 &&
            instance.overrides.at("set")
                    .at("brightness")
                    .number == 3.25,
        "restore receipt round trip");
  const auto before = instance.overrides;
  check(contains(p6::restore136(library, &instance, receipt),
                 "Prefab136:RestoreAlreadyOverridden") &&
            instance.overrides == before,
        "restore already-overridden refused unchanged");

  p6::RevertReceipt136 empty_receipt;
  empty_receipt.instance_id = instance.instance_id;
  check(contains(
            p6::restore136(library, &instance, empty_receipt),
            "Prefab136:EmptyReceiptRefused"),
        "empty receipt refused");
  p6::RevertReceipt136 wrong = receipt;
  wrong.instance_id = "other_instance";
  check(contains(p6::restore136(library, &instance, wrong),
                 "Prefab136:ReceiptInstanceMismatch") &&
            instance.overrides == before,
        "wrong-instance receipt refused unchanged");
  check(contains(p6::restore136(library, nullptr, receipt),
                 "Prefab136:NullInstance"),
        "restore null refused");

  // Base changed so a receipt value is now the
  // base itself: redundant, refused, untouched.
  p59::PrefabLibrary changed;
  p59::PrefabDef lamp;
  lamp.id = "lamp";
  p59::PrefabNode root;
  root.name = "root";
  root.properties["brightness"] =
      p59::PropValue::num(3.25);
  lamp.nodes.push_back(root);
  check(changed.add(lamp).empty(), "changed library lamp");
  p59::PrefabInstance solo;
  check(changed.make_instance("inst_a", "lamp", &solo)
            .empty(),
        "changed instance");
  p6::RevertReceipt136 stale;
  stale.scope = "field";
  stale.instance_id = "inst_a";
  p6::RevertedEntry136 entry;
  entry.path = "root";
  entry.property = "brightness";
  entry.value = p59::PropValue::num(3.25);
  stale.entries.push_back(entry);
  check(contains(p6::restore136(changed, &solo, stale),
                 "Prefab136:RestoreRedundantAgainstBase") &&
            solo.override_count() == 0,
        "restore redundant refused unchanged");
  entry.property = "vanished";
  stale.entries[0] = entry;
  check(contains(p6::restore136(changed, &solo, stale),
                 "Prefab136:RestoreRefused") &&
            solo.override_count() == 0,
        "restore dangling refused unchanged");
}

void test_formatting() {
  check(p6::format_value136(p59::PropValue::num(2.5)) ==
            "2.5",
        "format number");
  check(p6::format_value136(p59::PropValue::flag(true)) ==
            "true",
        "format bool");
  check(p6::format_value136(
            p59::PropValue::str("a\"b\nc")) ==
            "\"a\\\"b\\nc\"",
        "format text escaped");
  const std::string long_text(200, 'x');
  const std::string formatted =
      p6::format_value136(p59::PropValue::str(long_text));
  check(formatted.size() < 60 &&
            contains(formatted, "..."),
        "format text truncated");
  check(std::string(p6::diff_state_name136(
            p6::DiffState136::KindMismatch)) ==
            "kind_mismatch",
        "state name");
}
// CPU rasterizer over draw data sampling the
// atlas RGBA alpha (the 129th-cut route).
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


// ---- Headless frames ------------------------------
// Mirrored chrome around the real diff section
// (EditorApp::frame needs an RHI device; this is
// not a captured EditorApp frame).
struct Frame136 {
  p59::PrefabLibrary library = make_library();
  p59::PrefabInstance instance =
      make_instance(library, true);
  p6::SectionState136 state;
  p6::Probe136 probe;
};

void render_frame136(Frame136& frame, UiContext& ui,
                     const std::vector<wf::WindowEvent>& events,
                     int width, int height) {
  ui.begin_frame(events, static_cast<std::uint32_t>(width),
                 static_cast<std::uint32_t>(height), 1.0f,
                 1.0f / 60.0f);
  if (ImGui::BeginMainMenuBar()) {
    ImGui::TextUnformatted("File  Edit  View  Window");
    ImGui::EndMainMenuBar();
  }
  ImGui::SetNextWindowPos(ImVec2(16.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(620.0f, 690.0f));
  if (ImGui::Begin("Prefab")) {
    ImGui::TextUnformatted("Prefab");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu prefabs, 1 instances; instantiated=false, "
        "scene instantiation NOT_VERIFIED)",
        frame.library.size());
    ImGui::Separator();
    ImGui::TextUnformatted("Prefab library");
    ImGui::Text("room_set nodes=2 nested=1 root=set");
    ImGui::Text("lamp nodes=2 nested=0 root=root");
    ImGui::Separator();
    ImGui::TextUnformatted("Instances");
    ImGui::Text("%s of %s overrides=%zu",
                frame.instance.instance_id.c_str(),
                frame.instance.prefab_id.c_str(),
                frame.instance.override_count());
    (void)p6::render_section136(frame.library,
                                &frame.instance,
                                &frame.state, &frame.probe);
    ImGui::TextDisabled(
        "%s",
        p59::describe_library(frame.library).c_str());
  }
  ImGui::End();
  ImGui::SetNextWindowPos(ImVec2(652.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(612.0f, 690.0f));
  if (ImGui::Begin("Viewport")) {
    const p59::ExpandResult resolved =
        frame.library.resolve(frame.instance);
    ImGui::Text("resolved instance (data only, not a "
                "scene object): %s",
                resolved.ok() ? "ok" : resolved.error.c_str());
    if (resolved.ok())
      for (const p59::ExpandedNode& node : resolved.nodes) {
        ImGui::Text("%s source=%s/%s", node.path.c_str(),
                    node.source_prefab.c_str(),
                    node.source_node.c_str());
        for (const auto& entry : node.properties)
          ImGui::TextDisabled(
              "  %s = %s%s", entry.first.c_str(),
              p6::format_value136(entry.second).c_str(),
              frame.instance.is_overridden(node.path,
                                           entry.first)
                  ? "  (override)"
                  : "");
      }
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(
        at, ImVec2(at.x + 560.0f, at.y + 300.0f),
        IM_COL32(28, 28, 28, 255));
    draw->AddRect(at, ImVec2(at.x + 560.0f, at.y + 300.0f),
                  IM_COL32(74, 74, 74, 255));
    draw->AddText(ImVec2(at.x + 16.0f, at.y + 12.0f),
                  IM_COL32(242, 242, 242, 255),
                  "viewport mirror: no scene instantiation");
  }
  ImGui::End();
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "frame draw data");
}

wf::WindowEvent mouse_move(float x, float y) {
  wf::WindowEvent event;
  event.type = wf::WindowEventType::MouseMoved;
  event.mouse_x = x;
  event.mouse_y = y;
  return event;
}
wf::WindowEvent mouse_button(bool pressed, float x, float y) {
  wf::WindowEvent event;
  event.type = pressed
                   ? wf::WindowEventType::MouseButtonPressed
                   : wf::WindowEventType::MouseButtonReleased;
  event.button = wf::MouseButton::Left;
  event.mouse_x = x;
  event.mouse_y = y;
  return event;
}

void click_at136(Frame136& frame, UiContext& ui, float x,
                 float y, int width, int height) {
  std::vector<wf::WindowEvent> move;
  move.push_back(mouse_move(x, y));
  render_frame136(frame, ui, move, width, height);
  std::vector<wf::WindowEvent> press;
  press.push_back(mouse_move(x, y));
  press.push_back(mouse_button(true, x, y));
  render_frame136(frame, ui, press, width, height);
  std::vector<wf::WindowEvent> release;
  release.push_back(mouse_move(x, y));
  release.push_back(mouse_button(false, x, y));
  render_frame136(frame, ui, release, width, height);
}

void test_panels84_mount(UiContext& ui) {
  p84::PrefabDocument document;
  p84::PrefabState state;
  std::string authored;
  check(p84::author_prefab(&document, &state.next_id,
                           &authored)
            .empty(),
        "mount author prefab");
  state.selected_prefab = authored;
  std::string instance_id;
  check(p84::author_prefab_instance(&document,
                                    &state.next_id, authored,
                                    &instance_id)
            .empty(),
        "mount author instance");
  state.selected_instance = instance_id;
  check(p84::override_first_number(&document, instance_id)
            .empty(),
        "mount override first number");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(ImVec2(700.0f, 760.0f));
  const p84::PrefabResult result =
      p84::draw_prefab("Prefab###prefab", &state, &document);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "draw_prefab with diff section submits vertices");
  check(result.prefabs_shown == 1 &&
            result.instances_shown == 1 &&
            result.overrides_shown == 1 &&
            !result.instantiated,
        "draw_prefab rows with section mounted");
  check(document.instances[0].override_count() == 1,
        "mount frame did not mutate overrides");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 800;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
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

  test_panels84_mount(ui);

  Frame136 frame;
  render_frame136(frame, ui, {}, width, height);
  check(frame.probe.drawn && frame.probe.rows.size() == 4,
        "diff section drawn with 4 rows");
  check(contains(frame.probe.footer, "overridden=4") &&
            contains(frame.probe.footer, "registry=68"),
        "section footer standing");
  const std::vector<std::uint8_t> en_image =
      capture("prefab136_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en whole window rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              frame.probe.footer.c_str());

  // Injected click on the first row's Revert
  // button (set.brightness).
  const p6::RowProbe136 first = frame.probe.rows[0];
  check(first.path == "set" &&
            first.property == "brightness" &&
            first.revert_x1 > first.revert_x0,
        "first row probe rect");
  click_at136(frame, ui,
              (first.revert_x0 + first.revert_x1) * 0.5f,
              (first.revert_y0 + first.revert_y1) * 0.5f,
              width, height);
  check(frame.instance.override_count() == 3 &&
            !frame.instance.is_overridden("set",
                                          "brightness") &&
            frame.state.has_receipt &&
            frame.state.last_error.empty(),
        "injected field revert click landed");
  render_frame136(frame, ui, {}, width, height);
  check(frame.probe.rows.size() == 3,
        "diff rows drop after field revert");
  (void)capture("prefab136_en_after.png");

  // Injected Revert All click cleans the rest.
  check(frame.probe.revert_all_x1 >
            frame.probe.revert_all_x0,
        "revert-all probe rect");
  click_at136(frame, ui,
              (frame.probe.revert_all_x0 +
               frame.probe.revert_all_x1) *
                  0.5f,
              (frame.probe.revert_all_y0 +
               frame.probe.revert_all_y1) *
                  0.5f,
              width, height);
  check(frame.instance.override_count() == 0 &&
            frame.state.last_error.empty() &&
            contains(frame.state.last_status, "scope=instance"),
        "injected revert-all click landed");
  render_frame136(frame, ui, {}, width, height);
  check(frame.probe.rows.empty(),
        "diff empty after revert all");

  // Dangling rows stand named in a frame.
  Frame136 dangling;
  dangling.instance.overrides["gone"]["brightness"] =
      p59::PropValue::num(9.0);
  dangling.instance.overrides["set"]["on"] =
      p59::PropValue::num(1.0);
  render_frame136(dangling, ui, {}, width, height);
  check(dangling.probe.rows.size() == 5 &&
            contains(dangling.probe.footer, "dangling=2"),
        "dangling rows drawn named");
  (void)capture("prefab136_en_dangling.png");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance136-20261227";
  test_verdict_and_diff();
  test_dangling_rows();
  test_revert_transactions();
  test_restore();
  test_formatting();
  test_frames(dir);
  std::printf("editor136 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
