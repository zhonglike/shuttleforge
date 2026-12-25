#pragma once

// WEFTFORGE frame graph foundation (M6 stage 1 / P0).
//
// Pass orchestration contract consumed by M6 P1+ rendering
// (Forward+ basics, LIGHT FX, temporal interfaces): passes
// declare the resources they read and write; compilation
// derives a deterministic execution order and the image layout
// transitions each pass requires. Execution runs pass
// callbacks in compiled order, issuing derived barriers
// through the RHI command buffer before each pass.
//
// Determinism: execution order is a pure function of the
// declared graph (topological order, ties broken by
// declaration index). Cycles and undeclared-resource access
// are named errors at compile time, never runtime surprises.
// The graph is presentation-only: it cannot touch world state
// (M6 invariant: tiers and passes change presentation cost,
// never simulation outcomes).

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/rhi/rhi.h"

namespace wf::render {

using FrameResourceId = std::uint32_t;
constexpr FrameResourceId kInvalidFrameResource = 0xFFFFFFFFu;

enum class FrameResourceKind { Image, Buffer };

struct FrameResourceDesc {
  std::string name;
  FrameResourceKind kind = FrameResourceKind::Image;
  // External resources (swapchain image, imported buffers) are
  // bound by the caller at execute time; transient resources
  // are created by the graph owner and also bound externally
  // in this foundation (allocation policy lands with P3
  // streaming; the contract is declaration + ordering).
  bool external = false;
  rhi::ImageLayout initial_layout = rhi::ImageLayout::Undefined;
  // M6 stage 3 (WF-M6-012): buffer resources only. Access
  // state the buffer is in before the graph runs; compile()
  // derives buffer barriers from access-state changes.
  rhi::BufferAccess initial_access = rhi::BufferAccess::None;
};

struct FramePassDesc {
  std::string name;
  std::vector<FrameResourceId> reads;
  std::vector<FrameResourceId> writes;
  // Layout each written/read image must be in during the pass.
  // Parallel to reads/writes entries of kind Image; missing
  // entries default to ShaderReadOnly (reads) / General
  // (writes).
  std::vector<rhi::ImageLayout> read_layouts;
  std::vector<rhi::ImageLayout> write_layouts;
  // M6 stage 3: access state each read/written buffer must
  // be in during the pass. Parallel to reads/writes entries
  // of kind Buffer; missing entries default to FragmentRead
  // (reads) / ComputeWrite (writes).
  std::vector<rhi::BufferAccess> read_access;
  std::vector<rhi::BufferAccess> write_access;
  std::function<void(rhi::CommandBuffer&)> execute;
};

struct FrameBarrier {
  FrameResourceId resource = kInvalidFrameResource;
  rhi::ImageLayout from = rhi::ImageLayout::Undefined;
  rhi::ImageLayout to = rhi::ImageLayout::Undefined;
};

// M6 stage 3: derived buffer barrier, issued before the
// pass through CommandBuffer::barrier_buffer.
struct FrameBufferBarrier {
  FrameResourceId resource = kInvalidFrameResource;
  rhi::BufferAccess from = rhi::BufferAccess::None;
  rhi::BufferAccess to = rhi::BufferAccess::None;
};

struct CompiledPass {
  std::string name;
  std::size_t declaration_index = 0;
  std::vector<FrameBarrier> barriers;  // issued before the pass
  std::vector<FrameBufferBarrier> buffer_barriers;  // M6 stage 3
};

struct CompiledFrameGraph {
  std::vector<CompiledPass> passes;  // execution order
  std::vector<rhi::ImageLayout> final_layouts;  // per resource id
  std::vector<rhi::BufferAccess> final_access;  // per resource id (buffers)
};

class FrameGraph {
 public:
  FrameResourceId add_resource(FrameResourceDesc desc);
  std::size_t add_pass(FramePassDesc desc);

  // Validates declarations (unknown resource, read of a
  // resource no pass writes and not external, cycle) and
  // derives execution order + barriers. Deterministic.
  Result<CompiledFrameGraph> compile() const;

  // Executes a compiled graph: for each pass, issues its
  // barriers (image resources resolved through `images`,
  // buffer resources through `buffers`) and runs the pass
  // callback. Missing bindings for barriered resources are
  // a named error before any pass runs.
  Status execute(const CompiledFrameGraph& compiled, rhi::CommandBuffer& cmd,
                 const std::vector<rhi::ImageHandle>& images,
                 const std::vector<rhi::BufferHandle>& buffers) const;
  // Image-only convenience overload (stage-1/2 callers):
  // equivalent to passing no buffer bindings; a compiled
  // graph containing buffer barriers fails by name here.
  Status execute(const CompiledFrameGraph& compiled, rhi::CommandBuffer& cmd,
                 const std::vector<rhi::ImageHandle>& images) const;

 private:
  std::vector<FrameResourceDesc> resources_;
  std::vector<FramePassDesc> passes_;
};

}  // namespace wf::render
