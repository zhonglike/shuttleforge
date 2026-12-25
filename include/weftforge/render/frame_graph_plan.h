#pragma once

// Shuttleforge frame graph planning data layer (2026-12-25,
// clean-room; generic frame-graph concept, no third-party
// engine code).
//
// Complements the existing layers without replacing them:
// frame_graph.h owns RHI execution ordering/barrier issue,
// frame_graph_lifetime.h derives lifetime intervals and
// alias *candidate pairs*. This header adds what those lack:
// resource declarations with size/format/samples, pass
// culling, greedy alias-slot assignment for transient
// resources, peak transient-memory estimation, a barrier
// *plan* snapshot, and a worked example graph.
//
// Scope honesty: pure CPU planning over declarations. No GPU
// allocation, no RHI command recording, no real barrier
// execution. Peak memory is an estimate from declared
// dimensions (no alignment/driver overhead modelled beyond
// a fixed 256-byte per-resource alignment). Real GPU
// NOT_VERIFIED.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace wf::render {

enum class FgError {
  Ok,
  DuplicateResource,
  DuplicatePass,
  UnknownResource,
  InvalidDesc,
  Cycle,
  ConflictingLayoutInPass,
  NoRootPass,
};

inline const char* fg_error_name(FgError e) {
  switch (e) {
    case FgError::Ok: return "Ok";
    case FgError::DuplicateResource: return "DuplicateResource";
    case FgError::DuplicatePass: return "DuplicatePass";
    case FgError::UnknownResource: return "UnknownResource";
    case FgError::InvalidDesc: return "InvalidDesc";
    case FgError::Cycle: return "Cycle";
    case FgError::ConflictingLayoutInPass:
      return "ConflictingLayoutInPass";
    case FgError::NoRootPass: return "NoRootPass";
  }
  return "Unknown";
}

// Mirrors rhi::Format names/byte sizes for the formats a
// frame graph plausibly declares; kept as its own enum so
// this planning header does not pull the RHI header.
enum class FgFormat {
  Undefined,
  R8_UNORM,
  R8G8_UNORM,
  R8G8B8A8_UNORM,
  R8G8B8A8_SRGB,
  B8G8R8A8_UNORM,
  B8G8R8A8_SRGB,
  R32_SFLOAT,
  R32G32_SFLOAT,
  R32G32B32A32_SFLOAT,
  R16G16B16A16_SFLOAT,
  D32_SFLOAT,
};

inline std::uint32_t fg_format_bytes(FgFormat f) {
  switch (f) {
    case FgFormat::R8_UNORM: return 1;
    case FgFormat::R8G8_UNORM: return 2;
    case FgFormat::R8G8B8A8_UNORM:
    case FgFormat::R8G8B8A8_SRGB:
    case FgFormat::B8G8R8A8_UNORM:
    case FgFormat::B8G8R8A8_SRGB:
    case FgFormat::R32_SFLOAT:
    case FgFormat::D32_SFLOAT: return 4;
    case FgFormat::R32G32_SFLOAT:
    case FgFormat::R16G16B16A16_SFLOAT: return 8;
    case FgFormat::R32G32B32A32_SFLOAT: return 16;
    case FgFormat::Undefined: return 0;
  }
  return 0;
}

inline const char* fg_format_name(FgFormat f) {
  switch (f) {
    case FgFormat::Undefined: return "Undefined";
    case FgFormat::R8_UNORM: return "R8_UNORM";
    case FgFormat::R8G8_UNORM: return "R8G8_UNORM";
    case FgFormat::R8G8B8A8_UNORM: return "R8G8B8A8_UNORM";
    case FgFormat::R8G8B8A8_SRGB: return "R8G8B8A8_SRGB";
    case FgFormat::B8G8R8A8_UNORM: return "B8G8R8A8_UNORM";
    case FgFormat::B8G8R8A8_SRGB: return "B8G8R8A8_SRGB";
    case FgFormat::R32_SFLOAT: return "R32_SFLOAT";
    case FgFormat::R32G32_SFLOAT: return "R32G32_SFLOAT";
    case FgFormat::R32G32B32A32_SFLOAT:
      return "R32G32B32A32_SFLOAT";
    case FgFormat::R16G16B16A16_SFLOAT:
      return "R16G16B16A16_SFLOAT";
    case FgFormat::D32_SFLOAT: return "D32_SFLOAT";
  }
  return "Undefined";
}

enum class FgResourceKind { Color, Depth, Shadow, Intermediate };

enum class FgLayout {
  Undefined,
  ColorAttachment,
  DepthAttachment,
  ShaderReadOnly,
  TransferSrc,
  TransferDst,
  PresentSrc,
  General,
};

inline const char* fg_layout_name(FgLayout l) {
  switch (l) {
    case FgLayout::Undefined: return "Undefined";
    case FgLayout::ColorAttachment: return "ColorAttachment";
    case FgLayout::DepthAttachment: return "DepthAttachment";
    case FgLayout::ShaderReadOnly: return "ShaderReadOnly";
    case FgLayout::TransferSrc: return "TransferSrc";
    case FgLayout::TransferDst: return "TransferDst";
    case FgLayout::PresentSrc: return "PresentSrc";
    case FgLayout::General: return "General";
  }
  return "Undefined";
}

struct FgResourceDecl {
  std::string name;
  FgResourceKind kind = FgResourceKind::Intermediate;
  FgFormat format = FgFormat::R8G8B8A8_UNORM;
  // Size relative to the swapchain; ignored when fixed
  // dimensions are set (shadow maps).
  float width_scale = 1.0f;
  float height_scale = 1.0f;
  std::uint32_t fixed_width = 0;
  std::uint32_t fixed_height = 0;
  std::uint32_t samples = 1;
  // External resources (swapchain, imported) are never
  // culled producers' targets, never aliased, and excluded
  // from transient memory accounting.
  bool external = false;
  FgLayout initial_layout = FgLayout::Undefined;
  // When set (not Undefined), a final barrier to this
  // layout is planned after the last kept pass.
  FgLayout final_layout = FgLayout::Undefined;
};

struct FgAccess {
  std::string resource;
  FgLayout layout = FgLayout::ShaderReadOnly;
};

struct FgPassDecl {
  std::string name;
  std::vector<FgAccess> reads;
  std::vector<FgAccess> writes;
  // Side-effect passes (present, readback, debug capture)
  // are culling roots even if nothing consumes them.
  bool side_effect = false;
};

struct FgWarning {
  std::string code;    // e.g. "ReadBeforeWrite"
  std::string pass;
  std::string resource;
};

struct FgBarrierStep {
  std::string resource;
  FgLayout from = FgLayout::Undefined;
  FgLayout to = FgLayout::Undefined;
};

struct FgPlannedPass {
  std::string name;
  std::size_t declaration_index = 0;
  std::vector<FgBarrierStep> barriers_before;
};

struct FgResourcePlan {
  std::string name;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::uint64_t bytes = 0;  // aligned estimate, 0 if external
  int first_use = -1;       // kept-pass indices, -1 unused
  int last_use = -1;
  int alias_slot = -1;      // -1 external/unused
};

struct FgAliasSlot {
  FgFormat format = FgFormat::Undefined;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::uint32_t samples = 1;
  std::uint64_t bytes = 0;
  std::vector<std::string> resources;  // in lifetime order
};

struct FgPlan {
  FgError error = FgError::Ok;
  std::string error_detail;
  std::vector<FgPlannedPass> passes;       // execution order
  std::vector<std::string> culled_passes;  // declaration order
  std::vector<FgBarrierStep> final_barriers;
  std::vector<FgResourcePlan> resources;   // declaration order
  std::vector<FgAliasSlot> alias_slots;
  std::vector<FgWarning> warnings;
  std::uint64_t transient_bytes_total = 0;
  std::uint64_t peak_transient_bytes = 0;   // no aliasing
  std::uint64_t peak_aliased_bytes = 0;     // with alias slots
  std::uint64_t aliased_total_bytes = 0;    // sum of slot bytes;
  // aliasing can cut total allocation without cutting the
  // peak (example graph: peak is at Opaque while ao_half is
  // still live, so peak_aliased == peak there).
  std::string snapshot;  // deterministic text plan
};

class FrameGraphPlan {
 public:
  FgError add_resource(FgResourceDecl decl) {
    if (decl.name.empty() || decl.format == FgFormat::Undefined)
      return FgError::InvalidDesc;
    if (decl.samples != 1 && decl.samples != 2 &&
        decl.samples != 4 && decl.samples != 8)
      return FgError::InvalidDesc;
    const bool fixed = decl.fixed_width != 0 ||
                       decl.fixed_height != 0;
    if (fixed && (decl.fixed_width == 0 || decl.fixed_height == 0))
      return FgError::InvalidDesc;
    if (!fixed && (!(decl.width_scale > 0.0f) ||
                   !(decl.height_scale > 0.0f) ||
                   decl.width_scale > 4.0f ||
                   decl.height_scale > 4.0f))
      return FgError::InvalidDesc;
    if (resource_index_.count(decl.name))
      return FgError::DuplicateResource;
    resource_index_[decl.name] = resources_.size();
    resources_.push_back(std::move(decl));
    return FgError::Ok;
  }

  FgError add_pass(FgPassDecl decl) {
    if (decl.name.empty()) return FgError::InvalidDesc;
    for (const auto& p : passes_)
      if (p.name == decl.name) return FgError::DuplicatePass;
    for (const auto& a : decl.reads)
      if (!resource_index_.count(a.resource))
        return FgError::UnknownResource;
    for (const auto& a : decl.writes)
      if (!resource_index_.count(a.resource))
        return FgError::UnknownResource;
    passes_.push_back(std::move(decl));
    return FgError::Ok;
  }

  FgPlan compile(std::uint32_t swapchain_width,
                 std::uint32_t swapchain_height) const {
    FgPlan plan;
    if (swapchain_width == 0 || swapchain_height == 0) {
      plan.error = FgError::InvalidDesc;
      plan.error_detail = "swapchain size is zero";
      return plan;
    }
    const std::size_t np = passes_.size();
    const std::size_t nr = resources_.size();

    // --- dependency edges (declaration-order versioning) ---
    // RAW: last writer -> reader. WAW: writer -> next writer.
    // WAR: readers since last write -> next writer. A read
    // with no earlier writer (and not external) is a named
    // ReadBeforeWrite warning; the first later writer is
    // ordered before it so execution is still correct.
    std::vector<std::set<std::size_t>> edges(np);
    auto add_edge = [&](std::size_t from, std::size_t to) {
      if (from != to) edges[from].insert(to);
    };
    for (std::size_t r = 0; r < nr; ++r) {
      int last_writer = -1;
      std::vector<std::size_t> readers_since_write;
      std::vector<std::size_t> pending_readers;
      for (std::size_t p = 0; p < np; ++p) {
        const bool reads = pass_touches(passes_[p].reads, r);
        const bool writes = pass_touches(passes_[p].writes, r);
        if (reads && !writes) {
          if (last_writer >= 0) {
            add_edge(static_cast<std::size_t>(last_writer), p);
            readers_since_write.push_back(p);
          } else if (!resources_[r].external) {
            plan.warnings.push_back({"ReadBeforeWrite",
                                     passes_[p].name,
                                     resources_[r].name});
            pending_readers.push_back(p);
          }
        }
        if (writes) {
          if (last_writer >= 0)
            add_edge(static_cast<std::size_t>(last_writer), p);
          for (std::size_t rd : readers_since_write)
            add_edge(rd, p);
          for (std::size_t rd : pending_readers) add_edge(p, rd);
          readers_since_write.clear();
          pending_readers.clear();
          last_writer = static_cast<int>(p);
        }
      }
    }

    // --- topological order, declaration-index tie-break ---
    std::vector<std::size_t> order;
    {
      std::vector<int> indeg(np, 0);
      for (std::size_t i = 0; i < np; ++i)
        for (std::size_t j : edges[i]) ++indeg[j];
      std::vector<bool> done(np, false);
      while (order.size() < np) {
        std::size_t pick = np;
        for (std::size_t i = 0; i < np; ++i)
          if (!done[i] && indeg[i] == 0) { pick = i; break; }
        if (pick == np) break;
        done[pick] = true;
        order.push_back(pick);
        for (std::size_t j : edges[pick]) --indeg[j];
      }
      if (order.size() != np) {
        plan.error = FgError::Cycle;
        for (std::size_t i = 0; i < np; ++i)
          if (!done[i]) {
            if (!plan.error_detail.empty())
              plan.error_detail += ",";
            plan.error_detail += passes_[i].name;
          }
        return plan;
      }
    }

    // --- culling: roots write external or have side effects.
    std::vector<bool> keep(np, false);
    {
      std::vector<std::vector<std::size_t>> reverse(np);
      for (std::size_t i = 0; i < np; ++i)
        for (std::size_t j : edges[i]) reverse[j].push_back(i);
      std::vector<std::size_t> stack;
      for (std::size_t i = 0; i < np; ++i) {
        bool root = passes_[i].side_effect;
        for (const auto& w : passes_[i].writes)
          if (resources_[resource_index_.at(w.resource)].external)
            root = true;
        if (root) stack.push_back(i);
      }
      if (stack.empty()) {
        plan.error = FgError::NoRootPass;
        plan.error_detail =
            "no pass writes an external resource or has a "
            "side effect";
        return plan;
      }
      while (!stack.empty()) {
        const std::size_t cur = stack.back();
        stack.pop_back();
        if (keep[cur]) continue;
        keep[cur] = true;
        for (std::size_t pre : reverse[cur]) stack.push_back(pre);
      }
    }
    std::vector<std::size_t> kept_order;
    for (std::size_t i : order)
      if (keep[i]) kept_order.push_back(i);
    for (std::size_t i = 0; i < np; ++i)
      if (!keep[i]) plan.culled_passes.push_back(passes_[i].name);

    // --- resource sizes ---
    plan.resources.resize(nr);
    for (std::size_t r = 0; r < nr; ++r) {
      const FgResourceDecl& d = resources_[r];
      FgResourcePlan& rp = plan.resources[r];
      rp.name = d.name;
      if (d.fixed_width != 0) {
        rp.width = d.fixed_width;
        rp.height = d.fixed_height;
      } else {
        rp.width = std::max<std::uint32_t>(
            1, static_cast<std::uint32_t>(std::lround(
                   swapchain_width * d.width_scale)));
        rp.height = std::max<std::uint32_t>(
            1, static_cast<std::uint32_t>(std::lround(
                   swapchain_height * d.height_scale)));
      }
      if (!d.external) {
        const std::uint64_t raw =
            static_cast<std::uint64_t>(rp.width) * rp.height *
            fg_format_bytes(d.format) * d.samples;
        rp.bytes = (raw + 255) & ~std::uint64_t{255};
        plan.transient_bytes_total += rp.bytes;
      }
    }

    // --- lifetimes over kept passes + barrier plan ---
    std::vector<FgLayout> current(nr);
    for (std::size_t r = 0; r < nr; ++r)
      current[r] = resources_[r].initial_layout;
    for (std::size_t k = 0; k < kept_order.size(); ++k) {
      const FgPassDecl& pass = passes_[kept_order[k]];
      // One layout per resource per pass.
      std::map<std::size_t, FgLayout> want;
      auto note = [&](const FgAccess& a) -> bool {
        const std::size_t r = resource_index_.at(a.resource);
        auto it = want.find(r);
        if (it != want.end() && it->second != a.layout)
          return false;
        want[r] = a.layout;
        return true;
      };
      for (const auto& a : pass.reads)
        if (!note(a)) return conflict(plan, pass.name);
      for (const auto& a : pass.writes)
        if (!note(a)) return conflict(plan, pass.name);

      FgPlannedPass pp;
      pp.name = pass.name;
      pp.declaration_index = kept_order[k];
      // Barriers in resource declaration order (deterministic).
      for (const auto& [r, layout] : want) {
        FgResourcePlan& rp = plan.resources[r];
        if (rp.first_use < 0) rp.first_use = static_cast<int>(k);
        rp.last_use = static_cast<int>(k);
        if (current[r] != layout) {
          pp.barriers_before.push_back(
              {resources_[r].name, current[r], layout});
          current[r] = layout;
        }
      }
      plan.passes.push_back(std::move(pp));
    }
    for (std::size_t r = 0; r < nr; ++r) {
      const FgLayout fin = resources_[r].final_layout;
      if (fin != FgLayout::Undefined && current[r] != fin &&
          plan.resources[r].first_use >= 0) {
        plan.final_barriers.push_back(
            {resources_[r].name, current[r], fin});
        current[r] = fin;
      }
    }

    // --- greedy alias-slot assignment ---
    // Exact format/dims/samples match, lifetimes must not
    // overlap (sharing a pass index counts as overlap).
    {
      std::vector<std::size_t> cand;
      for (std::size_t r = 0; r < nr; ++r)
        if (!resources_[r].external &&
            plan.resources[r].first_use >= 0)
          cand.push_back(r);
      std::sort(cand.begin(), cand.end(),
                [&](std::size_t a, std::size_t b) {
                  const auto& pa = plan.resources[a];
                  const auto& pb = plan.resources[b];
                  if (pa.first_use != pb.first_use)
                    return pa.first_use < pb.first_use;
                  if (pa.bytes != pb.bytes)
                    return pa.bytes > pb.bytes;
                  return a < b;
                });
      std::vector<int> slot_last_use;
      for (std::size_t r : cand) {
        const FgResourceDecl& d = resources_[r];
        FgResourcePlan& rp = plan.resources[r];
        int chosen = -1;
        for (std::size_t s = 0; s < plan.alias_slots.size();
             ++s) {
          const FgAliasSlot& slot = plan.alias_slots[s];
          if (slot.format == d.format &&
              slot.width == rp.width &&
              slot.height == rp.height &&
              slot.samples == d.samples &&
              slot_last_use[s] < rp.first_use) {
            chosen = static_cast<int>(s);
            break;
          }
        }
        if (chosen < 0) {
          FgAliasSlot slot;
          slot.format = d.format;
          slot.width = rp.width;
          slot.height = rp.height;
          slot.samples = d.samples;
          slot.bytes = rp.bytes;
          plan.alias_slots.push_back(std::move(slot));
          slot_last_use.push_back(-1);
          chosen = static_cast<int>(plan.alias_slots.size()) - 1;
        }
        rp.alias_slot = chosen;
        plan.alias_slots[static_cast<std::size_t>(chosen)]
            .resources.push_back(rp.name);
        slot_last_use[static_cast<std::size_t>(chosen)] =
            rp.last_use;
      }
    }

    // --- peak memory sweep ---
    for (std::size_t k = 0; k < kept_order.size(); ++k) {
      std::uint64_t live = 0;
      for (std::size_t r = 0; r < nr; ++r) {
        const FgResourcePlan& rp = plan.resources[r];
        if (rp.first_use >= 0 &&
            rp.first_use <= static_cast<int>(k) &&
            static_cast<int>(k) <= rp.last_use)
          live += rp.bytes;
      }
      plan.peak_transient_bytes =
          std::max(plan.peak_transient_bytes, live);
      std::uint64_t live_slots = 0;
      for (const FgAliasSlot& slot : plan.alias_slots) {
        bool slot_live = false;
        for (const std::string& name : slot.resources) {
          const FgResourcePlan& rp =
              plan.resources[resource_index_.at(name)];
          if (rp.first_use <= static_cast<int>(k) &&
              static_cast<int>(k) <= rp.last_use)
            slot_live = true;
        }
        if (slot_live) live_slots += slot.bytes;
      }
      plan.peak_aliased_bytes =
          std::max(plan.peak_aliased_bytes, live_slots);
    }

    for (const FgAliasSlot& slot : plan.alias_slots)
      plan.aliased_total_bytes += slot.bytes;
    plan.snapshot = build_snapshot(plan, swapchain_width,
                                   swapchain_height);
    return plan;
  }

 private:
  bool pass_touches(const std::vector<FgAccess>& accesses,
                    std::size_t resource) const {
    for (const auto& a : accesses)
      if (resource_index_.at(a.resource) == resource) return true;
    return false;
  }

  static FgPlan conflict(FgPlan plan, const std::string& pass) {
    plan.error = FgError::ConflictingLayoutInPass;
    plan.error_detail = pass;
    plan.passes.clear();
    return plan;
  }

  std::string build_snapshot(const FgPlan& plan,
                             std::uint32_t w,
                             std::uint32_t h) const {
    std::string s = "frame_graph_plan swapchain=" +
                    std::to_string(w) + "x" + std::to_string(h) +
                    "\n";
    for (std::size_t i = 0; i < plan.passes.size(); ++i) {
      const FgPlannedPass& p = plan.passes[i];
      s += "pass " + std::to_string(i) + " " + p.name + "\n";
      for (const FgBarrierStep& b : p.barriers_before)
        s += "  barrier " + b.resource + " " +
             fg_layout_name(b.from) + "->" +
             fg_layout_name(b.to) + "\n";
    }
    for (const FgBarrierStep& b : plan.final_barriers)
      s += "final barrier " + b.resource + " " +
           fg_layout_name(b.from) + "->" + fg_layout_name(b.to) +
           "\n";
    for (const std::string& c : plan.culled_passes)
      s += "culled " + c + "\n";
    for (const FgWarning& warn : plan.warnings)
      s += "warning " + warn.code + " pass=" + warn.pass +
           " resource=" + warn.resource + "\n";
    for (const FgResourcePlan& rp : plan.resources)
      s += "resource " + rp.name + " " +
           std::to_string(rp.width) + "x" +
           std::to_string(rp.height) + " bytes=" +
           std::to_string(rp.bytes) + " life=[" +
           std::to_string(rp.first_use) + "," +
           std::to_string(rp.last_use) + "] slot=" +
           std::to_string(rp.alias_slot) + "\n";
    for (std::size_t i = 0; i < plan.alias_slots.size(); ++i) {
      const FgAliasSlot& slot = plan.alias_slots[i];
      s += "slot " + std::to_string(i) + " " +
           fg_format_name(slot.format) + " " +
           std::to_string(slot.width) + "x" +
           std::to_string(slot.height) + " bytes=" +
           std::to_string(slot.bytes) + " holds=";
      for (std::size_t j = 0; j < slot.resources.size(); ++j) {
        if (j) s += ",";
        s += slot.resources[j];
      }
      s += "\n";
    }
    s += "transient_total=" +
         std::to_string(plan.transient_bytes_total) +
         " peak=" + std::to_string(plan.peak_transient_bytes) +
         " peak_aliased=" +
         std::to_string(plan.peak_aliased_bytes) +
         " aliased_total=" +
         std::to_string(plan.aliased_total_bytes) + "\n";
    return s;
  }

  std::vector<FgResourceDecl> resources_;
  std::map<std::string, std::size_t> resource_index_;
  std::vector<FgPassDecl> passes_;
};

// Worked example: CSM shadow -> depth prepass -> SSAO ->
// opaque -> sky -> transparent -> bloom down/up -> post ->
// UI to swapchain, plus a dead debug pass that must cull.
// ao_half and bloom_half share format/dims and disjoint
// lifetimes, so they must land in one alias slot.
inline FrameGraphPlan build_example_frame_graph() {
  FrameGraphPlan g;
  auto res = [&](FgResourceDecl d) { g.add_resource(std::move(d)); };
  res({"shadow_cascade", FgResourceKind::Shadow,
       FgFormat::D32_SFLOAT, 1.0f, 1.0f, 2048, 2048, 1, false,
       FgLayout::Undefined, FgLayout::Undefined});
  res({"depth", FgResourceKind::Depth, FgFormat::D32_SFLOAT});
  res({"ao_half", FgResourceKind::Intermediate,
       FgFormat::R16G16B16A16_SFLOAT, 0.5f, 0.5f});
  res({"hdr_color", FgResourceKind::Color,
       FgFormat::R16G16B16A16_SFLOAT});
  res({"bloom_half", FgResourceKind::Intermediate,
       FgFormat::R16G16B16A16_SFLOAT, 0.5f, 0.5f});
  res({"ldr_color", FgResourceKind::Color,
       FgFormat::R8G8B8A8_UNORM});
  res({"histogram", FgResourceKind::Intermediate,
       FgFormat::R32_SFLOAT, 0.0f, 0.0f, 256, 1});
  FgResourceDecl swap;
  swap.name = "swapchain";
  swap.kind = FgResourceKind::Color;
  swap.format = FgFormat::B8G8R8A8_SRGB;
  swap.external = true;
  swap.final_layout = FgLayout::PresentSrc;
  res(swap);

  auto pass = [&](FgPassDecl d) { g.add_pass(std::move(d)); };
  const FgLayout kDepth = FgLayout::DepthAttachment;
  const FgLayout kColor = FgLayout::ColorAttachment;
  const FgLayout kRead = FgLayout::ShaderReadOnly;
  pass({"ShadowCSM", {}, {{"shadow_cascade", kDepth}}, false});
  pass({"DepthPrepass", {}, {{"depth", kDepth}}, false});
  pass({"SSAO", {{"depth", kRead}}, {{"ao_half", kColor}},
        false});
  pass({"Opaque",
        {{"shadow_cascade", kRead},
         {"depth", kDepth},
         {"ao_half", kRead}},
        {{"hdr_color", kColor}},
        false});
  pass({"Sky", {{"depth", kRead}}, {{"hdr_color", kColor}},
        false});
  pass({"Transparent", {{"depth", kRead}},
        {{"hdr_color", kColor}}, false});
  pass({"BloomDown", {{"hdr_color", kRead}},
        {{"bloom_half", kColor}}, false});
  pass({"BloomUp", {{"bloom_half", kRead}},
        {{"hdr_color", kColor}}, false});
  pass({"DebugHistogram", {{"hdr_color", kRead}},
        {{"histogram", FgLayout::General}}, false});
  pass({"PostProcess", {{"hdr_color", kRead}},
        {{"ldr_color", kColor}}, false});
  pass({"UIComposite", {{"ldr_color", kRead}},
        {{"swapchain", kColor}}, false});
  return g;
}

}  // namespace wf::render
