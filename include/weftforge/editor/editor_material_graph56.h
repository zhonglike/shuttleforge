#pragma once

// Shuttleforge editor step 6 (fifty-sixth cut, 2026-12-26):
// material graph editing, data layer, adapting the
// existing wf::render::MaterialGraph
// (render/material_graph.h) instead of rewriting it.
// That graph is build-and-evaluate only (no node
// enumeration, no disconnect, no per-node params edit),
// so the editor document is the source of truth: it owns
// nodes with canvas positions, labels, params and slot
// links, validates edits by name as they happen (slot
// range, single-input occupancy, cycle-would-form, and
// the fixed-slot type check whenever the source type is
// statically known), and rebuilds a render::MaterialGraph
// deterministically (node-id order) for validate /
// CPU-reference evaluate / GLSL text. Type inference for
// promotion nodes (Add/Mix/Clamp/Power) stays with the
// render graph and surfaces as a named build/validate
// error, never a silent editor-side guess. Header-only;
// real-window canvas editing and real GPU NOT_VERIFIED.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/material_graph.h"

namespace wf::editor::material56 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealGpuVerified = false;

using wf::render::MatError;
using wf::render::MatEvalContext;
using wf::render::MatNodeKind;
using wf::render::MatNodeParams;
using wf::render::MatType;
using wf::render::PbrParams;

inline const char* mat_kind_name(MatNodeKind k) {
  switch (k) {
    case MatNodeKind::Constant: return "Constant";
    case MatNodeKind::TextureSample: return "TextureSample";
    case MatNodeKind::Uv: return "Uv";
    case MatNodeKind::Add: return "Add";
    case MatNodeKind::Subtract: return "Subtract";
    case MatNodeKind::Multiply: return "Multiply";
    case MatNodeKind::Divide: return "Divide";
    case MatNodeKind::Mix: return "Mix";
    case MatNodeKind::Clamp: return "Clamp";
    case MatNodeKind::Power: return "Power";
    case MatNodeKind::Fresnel: return "Fresnel";
    case MatNodeKind::NormalPerturb: return "NormalPerturb";
    case MatNodeKind::Rgb: return "Rgb";
    case MatNodeKind::PbrOutput: return "PbrOutput";
  }
  return "?";
}

// Editor slot labels, index-aligned with the render
// graph's mat_slot_count / mat_slot_expected tables.
inline const char* mat_slot_name(MatNodeKind k, std::size_t slot) {
  switch (k) {
    case MatNodeKind::Add:
    case MatNodeKind::Subtract:
    case MatNodeKind::Multiply:
    case MatNodeKind::Divide:
      return slot == 0 ? "A" : "B";
    case MatNodeKind::Mix:
      return slot == 0 ? "A" : (slot == 1 ? "B" : "Alpha");
    case MatNodeKind::Clamp:
      return slot == 0 ? "X" : (slot == 1 ? "Min" : "Max");
    case MatNodeKind::Power:
      return slot == 0 ? "Base" : "Exp";
    case MatNodeKind::NormalPerturb:
      return slot == 0 ? "TangentNormal" : "Strength";
    case MatNodeKind::Rgb:
      return "Vec4";
    case MatNodeKind::PbrOutput: {
      static const char* names[6] = {"BaseColor", "Roughness",
                                     "Metallic",  "Normal",
                                     "Emissive",  "Alpha"};
      return slot < 6 ? names[slot] : "?";
    }
    default:
      return "?";
  }
}

// Output type when it is known without inference;
// -1 components = promotion result, decided by the
// render graph at validate time.
inline int mat_static_output_components(const MatNodeKind k,
                                        const MatNodeParams& p) {
  switch (k) {
    case MatNodeKind::Constant:
      return wf::render::mat_components(p.const_type);
    case MatNodeKind::TextureSample: return 4;
    case MatNodeKind::Uv: return 2;
    case MatNodeKind::Fresnel: return 1;
    case MatNodeKind::NormalPerturb: return 3;
    case MatNodeKind::Rgb: return 3;
    case MatNodeKind::PbrOutput: return 0;  // no value output
    default: return -1;
  }
}

struct EditorMatNode {
  std::uint32_t id = 0;
  MatNodeKind kind = MatNodeKind::Constant;
  MatNodeParams params;
  double x = 0.0;  // canvas position, editor units
  double y = 0.0;
  std::string label;  // defaults to the kind name
};
struct EditorMatLink {
  std::uint32_t from = 0;
  std::uint32_t to = 0;
  std::size_t slot = 0;
  bool operator==(const EditorMatLink& o) const {
    return from == o.from && to == o.to && slot == o.slot;
  }
};
struct SlotInfo {
  std::size_t index = 0;
  std::string name;
  int expected_components = -1;  // -1 = any (promotion)
  bool required = true;
  std::uint32_t connected_from = 0;  // 0 = unconnected
};
struct MatRemoveResult {
  std::string error;
  std::size_t removed_links = 0;
  bool ok() const { return error.empty(); }
};
struct MatBuildResult {
  std::string error;
  wf::render::MaterialGraph graph;
  bool ok() const { return error.empty(); }
};
struct MatEvalResult {
  std::string error;
  PbrParams pbr;
  bool ok() const { return error.empty(); }
};
struct MatCodeResult {
  std::string error;
  std::string code;
  bool ok() const { return error.empty(); }
};

class MaterialEditorDoc {
 public:
  const std::vector<EditorMatNode>& nodes() const {
    return nodes_;
  }
  const std::vector<EditorMatLink>& links() const {
    return links_;
  }
  std::uint64_t revision() const { return revision_; }
  std::uint32_t output_id() const {
    for (const EditorMatNode& n : nodes_)
      if (n.kind == MatNodeKind::PbrOutput) return n.id;
    return 0;
  }
  const EditorMatNode* find_node(std::uint32_t id) const {
    for (const EditorMatNode& n : nodes_)
      if (n.id == id) return &n;
    return nullptr;
  }
  const EditorMatLink* slot_link(std::uint32_t to,
                                 std::size_t slot) const {
    for (const EditorMatLink& l : links_)
      if (l.to == to && l.slot == slot) return &l;
    return nullptr;
  }
  // UI slot rows for one node; empty when node is missing.
  std::vector<SlotInfo> input_slots(std::uint32_t id) const {
    std::vector<SlotInfo> out;
    const EditorMatNode* n = find_node(id);
    if (!n) return out;
    const std::size_t count = wf::render::mat_slot_count(n->kind);
    for (std::size_t s = 0; s < count; ++s) {
      SlotInfo info;
      info.index = s;
      info.name = mat_slot_name(n->kind, s);
      info.expected_components =
          wf::render::mat_slot_expected(n->kind, s);
      info.required = wf::render::mat_slot_required(n->kind, s);
      const EditorMatLink* l = slot_link(id, s);
      info.connected_from = l ? l->from : 0;
      out.push_back(info);
    }
    return out;
  }

  std::string add_node(EditorMatNode node) {
    if (node.id == 0) return "MaterialEditorNodeIdZero";
    if (find_node(node.id))
      return "MaterialEditorDuplicateNodeId:id=" +
             std::to_string(node.id);
    if (!std::isfinite(node.x) || !std::isfinite(node.y))
      return "MaterialEditorNodePositionNotFinite:id=" +
             std::to_string(node.id);
    if (node.kind == MatNodeKind::PbrOutput && output_id() != 0)
      return "MaterialEditorDuplicateOutput:existing=" +
             std::to_string(output_id());
    const std::string perr = check_params(node.kind, node.params);
    if (!perr.empty()) return perr;
    if (node.label.empty()) node.label = mat_kind_name(node.kind);
    nodes_.push_back(std::move(node));
    ++revision_;
    return "";
  }

  MatRemoveResult remove_node(std::uint32_t id) {
    MatRemoveResult out;
    auto it = std::find_if(nodes_.begin(), nodes_.end(),
                           [&](const EditorMatNode& n) {
                             return n.id == id;
                           });
    if (it == nodes_.end()) {
      out.error =
          "MaterialEditorNodeMissing:id=" + std::to_string(id);
      return out;
    }
    const std::size_t before = links_.size();
    links_.erase(std::remove_if(links_.begin(), links_.end(),
                                [&](const EditorMatLink& l) {
                                  return l.from == id ||
                                         l.to == id;
                                }),
                 links_.end());
    out.removed_links = before - links_.size();
    nodes_.erase(it);
    ++revision_;
    return out;
  }

  std::string move_node(std::uint32_t id, double x, double y) {
    if (!std::isfinite(x) || !std::isfinite(y))
      return "MaterialEditorNodePositionNotFinite:id=" +
             std::to_string(id);
    for (EditorMatNode& n : nodes_) {
      if (n.id != id) continue;
      n.x = x;
      n.y = y;
      ++revision_;
      return "";
    }
    return "MaterialEditorNodeMissing:id=" + std::to_string(id);
  }

  // Replace a node's params (Details-panel style edit).
  // Kind-specific ranges mirror render validate(), so a
  // bad edit is refused here by name, not at build time.
  std::string set_params(std::uint32_t id, MatNodeParams params) {
    for (EditorMatNode& n : nodes_) {
      if (n.id != id) continue;
      const std::string perr = check_params(n.kind, params);
      if (!perr.empty()) return perr;
      n.params = std::move(params);
      ++revision_;
      return "";
    }
    return "MaterialEditorNodeMissing:id=" + std::to_string(id);
  }

  // Connect from's output into to.slot. Refusals are
  // named and leave the document untouched. The fixed
  // slot type check runs when the source type is static;
  // promotion sources defer to validate().
  std::string connect(std::uint32_t from, std::uint32_t to,
                      std::size_t slot) {
    const EditorMatNode* src = find_node(from);
    if (!src)
      return "MaterialEditorLinkFromNodeMissing:id=" +
             std::to_string(from);
    const EditorMatNode* dst = find_node(to);
    if (!dst)
      return "MaterialEditorLinkToNodeMissing:id=" +
             std::to_string(to);
    if (from == to)
      return "MaterialEditorSelfLink:node=" + std::to_string(from);
    if (src->kind == MatNodeKind::PbrOutput)
      return "MaterialEditorOutputHasNoValue:node=" +
             std::to_string(from);
    if (slot >= wf::render::mat_slot_count(dst->kind))
      return "MaterialEditorSlotOutOfRange:node=" +
             std::to_string(to) + ":slot=" + std::to_string(slot) +
             ":slots=" +
             std::to_string(wf::render::mat_slot_count(dst->kind));
    if (const EditorMatLink* occ = slot_link(to, slot))
      return "MaterialEditorSlotOccupied:node=" +
             std::to_string(to) + ":slot=" +
             mat_slot_name(dst->kind, slot) +
             ":existing_from=" + std::to_string(occ->from);
    const int expected =
        wf::render::mat_slot_expected(dst->kind, slot);
    const int got =
        mat_static_output_components(src->kind, src->params);
    if (expected > 0 && got > 0 && got != expected &&
        !(got == 1 && expected > 1))
      return "MaterialEditorPinTypeMismatch:from=" +
             std::to_string(from) + ":components=" +
             std::to_string(got) + ":slot=" +
             mat_slot_name(dst->kind, slot) +
             ":expected_components=" + std::to_string(expected);
    if (reachable(to, from))
      return "MaterialEditorCycleWouldForm:from=" +
             std::to_string(from) + ":to=" + std::to_string(to);
    links_.push_back({from, to, slot});
    ++revision_;
    return "";
  }

  MatRemoveResult disconnect(std::uint32_t to, std::size_t slot) {
    MatRemoveResult out;
    const EditorMatNode* dst = find_node(to);
    if (!dst) {
      out.error =
          "MaterialEditorNodeMissing:id=" + std::to_string(to);
      return out;
    }
    if (slot >= wf::render::mat_slot_count(dst->kind)) {
      out.error = "MaterialEditorSlotOutOfRange:node=" +
                  std::to_string(to) + ":slot=" +
                  std::to_string(slot);
      return out;
    }
    auto it = std::find_if(links_.begin(), links_.end(),
                           [&](const EditorMatLink& l) {
                             return l.to == to && l.slot == slot;
                           });
    if (it == links_.end()) {
      out.error = "MaterialEditorSlotNotConnected:node=" +
                  std::to_string(to) + ":slot=" +
                  mat_slot_name(dst->kind, slot);
      return out;
    }
    links_.erase(it);
    out.removed_links = 1;
    ++revision_;
    return out;
  }

  // Deterministic rebuild into the render graph: nodes in
  // id order, links in (to, slot) order. Any render-side
  // refusal is mapped to a named editor error.
  MatBuildResult build() const {
    MatBuildResult out;
    std::vector<const EditorMatNode*> sorted;
    for (const EditorMatNode& n : nodes_) sorted.push_back(&n);
    std::sort(sorted.begin(), sorted.end(),
              [](const EditorMatNode* a, const EditorMatNode* b) {
                return a->id < b->id;
              });
    for (const EditorMatNode* n : sorted) {
      wf::render::MatNode rn;
      rn.id = n->id;
      rn.kind = n->kind;
      rn.params = n->params;
      const MatError e = out.graph.add_node(std::move(rn));
      if (e != MatError::Ok) {
        out.error = "MaterialEditorBuildFailed:node=" +
                    std::to_string(n->id) + ":render_error=" +
                    wf::render::mat_error_name(e);
        return out;
      }
    }
    std::vector<EditorMatLink> links = links_;
    std::sort(links.begin(), links.end(),
              [](const EditorMatLink& a, const EditorMatLink& b) {
                if (a.to != b.to) return a.to < b.to;
                return a.slot < b.slot;
              });
    for (const EditorMatLink& l : links) {
      const MatError e = out.graph.connect(l.from, l.to, l.slot);
      if (e != MatError::Ok) {
        out.error = "MaterialEditorBuildFailed:link=" +
                    std::to_string(l.from) + "->" +
                    std::to_string(l.to) + "." +
                    std::to_string(l.slot) + ":render_error=" +
                    wf::render::mat_error_name(e);
        return out;
      }
    }
    return out;
  }

  // "" when the document builds and the render graph
  // validates (output present, required inputs fed,
  // inferred types compatible, acyclic).
  std::string validate() const {
    MatBuildResult built = build();
    if (!built.ok()) return built.error;
    const MatError e = built.graph.validate();
    if (e == MatError::Ok) return "";
    return "MaterialEditorValidateFailed:render_error=" +
           std::string(wf::render::mat_error_name(e));
  }

  MatEvalResult evaluate(const MatEvalContext& ctx) const {
    MatEvalResult out;
    MatBuildResult built = build();
    if (!built.ok()) {
      out.error = built.error;
      return out;
    }
    const auto r = built.graph.evaluate(ctx);
    if (r.error != MatError::Ok) {
      out.error = "MaterialEditorEvaluateFailed:render_error=" +
                  std::string(wf::render::mat_error_name(r.error));
      return out;
    }
    out.pbr = r.pbr;
    return out;
  }

  MatCodeResult generate_glsl() const {
    MatCodeResult out;
    MatBuildResult built = build();
    if (!built.ok()) {
      out.error = built.error;
      return out;
    }
    const auto r = built.graph.generate_glsl();
    if (r.error != MatError::Ok) {
      out.error = "MaterialEditorCodegenFailed:render_error=" +
                  std::string(wf::render::mat_error_name(r.error));
      return out;
    }
    out.code = r.code;
    return out;
  }

 private:
  static std::string check_params(MatNodeKind kind,
                                  const MatNodeParams& p) {
    for (float f : p.const_value)
      if (!std::isfinite(f))
        return "MaterialEditorParamNotFinite:field=const_value";
    if (kind == MatNodeKind::TextureSample) {
      if (p.texture_name.empty())
        return "MaterialEditorTextureNameEmpty";
      if (!(p.uv_scale > 0.0f) || !std::isfinite(p.uv_scale))
        return "MaterialEditorParamInvalid:field=uv_scale";
      if (!(p.checker_cells > 0.0f) ||
          !std::isfinite(p.checker_cells))
        return "MaterialEditorParamInvalid:field=checker_cells";
    }
    if (kind == MatNodeKind::Fresnel) {
      if (!(p.fresnel_exponent > 0.0f) ||
          !std::isfinite(p.fresnel_exponent))
        return "MaterialEditorParamInvalid:field="
               "fresnel_exponent";
      if (p.fresnel_scale < 0.0f || !std::isfinite(p.fresnel_scale))
        return "MaterialEditorParamInvalid:field=fresnel_scale";
    }
    if (kind == MatNodeKind::NormalPerturb &&
        (p.normal_strength < 0.0f ||
         !std::isfinite(p.normal_strength)))
      return "MaterialEditorParamInvalid:field=normal_strength";
    return "";
  }
  bool reachable(std::uint32_t from, std::uint32_t target) const {
    std::set<std::uint32_t> seen;
    std::vector<std::uint32_t> stack{from};
    while (!stack.empty()) {
      const std::uint32_t id = stack.back();
      stack.pop_back();
      if (id == target) return true;
      if (!seen.insert(id).second) continue;
      for (const EditorMatLink& l : links_)
        if (l.from == id) stack.push_back(l.to);
    }
    return false;
  }

  std::vector<EditorMatNode> nodes_;
  std::vector<EditorMatLink> links_;
  std::uint64_t revision_ = 0;
};

inline std::string describe_doc(const MaterialEditorDoc& d) {
  return "MaterialEditorDoc nodes=" +
         std::to_string(d.nodes().size()) +
         " links=" + std::to_string(d.links().size()) +
         " output=" + std::to_string(d.output_id()) +
         " revision=" + std::to_string(d.revision()) +
         " real_window=NOT_VERIFIED real_gpu=NOT_VERIFIED";
}

}  // namespace wf::editor::material56
