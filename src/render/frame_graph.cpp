// WEFTFORGE frame graph foundation (M6 stage 1 / P0). See
// frame_graph.h for the contract.

#include "weftforge/render/frame_graph.h"

#include <algorithm>
#include <unordered_map>
#include <unordered_set>

namespace wf::render {

FrameResourceId FrameGraph::add_resource(FrameResourceDesc desc) {
  const auto id = static_cast<FrameResourceId>(resources_.size());
  resources_.push_back(std::move(desc));
  return id;
}

std::size_t FrameGraph::add_pass(FramePassDesc desc) {
  const std::size_t index = passes_.size();
  passes_.push_back(std::move(desc));
  return index;
}

Result<CompiledFrameGraph> FrameGraph::compile() const {
  const std::size_t resource_count = resources_.size();
  // Validate declarations and record producers.
  std::unordered_map<FrameResourceId, std::size_t> producer;
  for (std::size_t p = 0; p < passes_.size(); ++p) {
    const FramePassDesc& pass = passes_[p];
    auto check = [&](const std::vector<FrameResourceId>& list,
                     const char* role) -> Status {
      for (FrameResourceId id : list) {
        if (id >= resource_count) {
          return make_error(ErrorCode::InvalidArgument,
                            "frame pass '" + pass.name + "' " + role +
                                " undeclared resource " + std::to_string(id));
        }
      }
      return ok_status();
    };
    if (Status s = check(pass.reads, "reads"); !s) return s.error();
    if (Status s = check(pass.writes, "writes"); !s) return s.error();
    for (FrameResourceId id : pass.writes) {
      producer[id] = p;  // last writer wins for ordering
    }
  }
  for (std::size_t p = 0; p < passes_.size(); ++p) {
    for (FrameResourceId id : passes_[p].reads) {
      if (producer.count(id) == 0 && !resources_[id].external) {
        return make_error(ErrorCode::InvalidArgument,
                          "frame pass '" + passes_[p].name + "' reads resource '" +
                              resources_[id].name +
                              "' that no pass writes and is not external");
      }
    }
  }
  // Dependency edges per resource, from declaration-ordered
  // access events: RAW (writer -> later reader), WAW (writer
  // chain), WAR (readers of a version -> next writer). A
  // reader declared before any writer depends on the first
  // writer (declaration order is not execution order).
  std::vector<std::vector<std::size_t>> edges(passes_.size());
  std::vector<std::size_t> indegree(passes_.size(), 0);
  auto add_edge = [&](std::size_t from, std::size_t to) {
    if (from == to) return;
    auto& out = edges[from];
    if (std::find(out.begin(), out.end(), to) == out.end()) {
      out.push_back(to);
      indegree[to] += 1;
    }
  };
  for (std::size_t r = 0; r < resource_count; ++r) {
    const auto resource = static_cast<FrameResourceId>(r);
    std::vector<std::size_t> writers;
    for (std::size_t p = 0; p < passes_.size(); ++p) {
      if (std::find(passes_[p].writes.begin(), passes_[p].writes.end(), resource) !=
          passes_[p].writes.end()) {
        writers.push_back(p);
      }
    }
    std::size_t last_writer = passes_.size();  // none yet
    std::vector<std::size_t> readers_since_write;
    for (std::size_t p = 0; p < passes_.size(); ++p) {
      const bool reads = std::find(passes_[p].reads.begin(), passes_[p].reads.end(),
                                   resource) != passes_[p].reads.end();
      const bool writes = std::find(passes_[p].writes.begin(), passes_[p].writes.end(),
                                    resource) != passes_[p].writes.end();
      if (reads) {
        if (last_writer != passes_.size()) {
          add_edge(last_writer, p);
          readers_since_write.push_back(p);
        } else if (!writers.empty()) {
          // Declared before the first writer: depends on it,
          // but does not block it (no prior version to protect).
          add_edge(writers.front(), p);
        }
      }
      if (writes) {
        if (last_writer != passes_.size()) add_edge(last_writer, p);
        for (std::size_t reader : readers_since_write) add_edge(reader, p);
        readers_since_write.clear();
        last_writer = p;
      }
    }
  }
  // Deterministic topological order (declaration-index ties).
  std::vector<std::size_t> order;
  order.reserve(passes_.size());
  std::vector<std::size_t> ready;
  for (std::size_t p = 0; p < passes_.size(); ++p) {
    if (indegree[p] == 0) ready.push_back(p);
  }
  while (!ready.empty()) {
    std::sort(ready.begin(), ready.end());
    const std::size_t next = ready.front();
    ready.erase(ready.begin());
    order.push_back(next);
    for (std::size_t to : edges[next]) {
      if (--indegree[to] == 0) ready.push_back(to);
    }
  }
  if (order.size() != passes_.size()) {
    return make_error(ErrorCode::InvalidArgument,
                      "frame graph has a dependency cycle (" +
                          std::to_string(passes_.size() - order.size()) +
                          " passes in cycle)");
  }
  // Barrier derivation: track each image's current layout in
  // execution order; a pass touching an image in a different
  // layout gets a barrier before it runs. Buffers (M6 stage
  // 3) follow the same rule over BufferAccess states: a pass
  // touching a buffer in a different access state gets a
  // buffer barrier. Image behavior is unchanged.
  CompiledFrameGraph compiled;
  std::vector<rhi::ImageLayout> current(resource_count);
  std::vector<rhi::BufferAccess> current_access(resource_count);
  for (std::size_t i = 0; i < resource_count; ++i) {
    current[i] = resources_[i].initial_layout;
    current_access[i] = resources_[i].initial_access;
  }
  for (std::size_t p : order) {
    const FramePassDesc& pass = passes_[p];
    CompiledPass out;
    out.name = pass.name;
    out.declaration_index = p;
    auto touch = [&](const std::vector<FrameResourceId>& list,
                     const std::vector<rhi::ImageLayout>& layouts,
                     rhi::ImageLayout fallback) {
      for (std::size_t i = 0; i < list.size(); ++i) {
        const FrameResourceId id = list[i];
        if (resources_[id].kind != FrameResourceKind::Image) continue;
        const rhi::ImageLayout want =
            i < layouts.size() ? layouts[i] : fallback;
        if (current[id] != want) {
          out.barriers.push_back(FrameBarrier{id, current[id], want});
          current[id] = want;
        }
      }
    };
    auto touch_buffer = [&](const std::vector<FrameResourceId>& list,
                            const std::vector<rhi::BufferAccess>& accesses,
                            rhi::BufferAccess fallback) {
      for (std::size_t i = 0; i < list.size(); ++i) {
        const FrameResourceId id = list[i];
        if (resources_[id].kind != FrameResourceKind::Buffer) continue;
        const rhi::BufferAccess want =
            i < accesses.size() ? accesses[i] : fallback;
        if (current_access[id] != want) {
          out.buffer_barriers.push_back(
              FrameBufferBarrier{id, current_access[id], want});
          current_access[id] = want;
        }
      }
    };
    touch(pass.reads, pass.read_layouts, rhi::ImageLayout::ShaderReadOnly);
    touch(pass.writes, pass.write_layouts, rhi::ImageLayout::General);
    touch_buffer(pass.reads, pass.read_access, rhi::BufferAccess::FragmentRead);
    touch_buffer(pass.writes, pass.write_access, rhi::BufferAccess::ComputeWrite);
    compiled.passes.push_back(std::move(out));
  }
  compiled.final_layouts = current;
  compiled.final_access = current_access;
  return compiled;
}

Status FrameGraph::execute(const CompiledFrameGraph& compiled,
                           rhi::CommandBuffer& cmd,
                           const std::vector<rhi::ImageHandle>& images,
                           const std::vector<rhi::BufferHandle>& buffers) const {
  for (const CompiledPass& pass : compiled.passes) {
    for (const FrameBarrier& barrier : pass.barriers) {
      if (barrier.resource >= images.size() ||
          images[barrier.resource] == rhi::kInvalidHandle) {
        return make_error(ErrorCode::InvalidArgument,
                          "frame graph execute: no image bound for resource '" +
                              resources_[barrier.resource].name + "'");
      }
    }
    for (const FrameBufferBarrier& barrier : pass.buffer_barriers) {
      if (barrier.resource >= buffers.size() ||
          buffers[barrier.resource] == rhi::kInvalidHandle) {
        return make_error(ErrorCode::InvalidArgument,
                          "frame graph execute: no buffer bound for resource '" +
                              resources_[barrier.resource].name + "'");
      }
    }
  }
  for (const CompiledPass& pass : compiled.passes) {
    for (const FrameBarrier& barrier : pass.barriers) {
      cmd.barrier_image(images[barrier.resource], barrier.from, barrier.to);
    }
    for (const FrameBufferBarrier& barrier : pass.buffer_barriers) {
      cmd.barrier_buffer(buffers[barrier.resource], barrier.from, barrier.to);
    }
    const FramePassDesc& desc = passes_[pass.declaration_index];
    if (desc.execute) desc.execute(cmd);
  }
  return ok_status();
}

Status FrameGraph::execute(const CompiledFrameGraph& compiled,
                           rhi::CommandBuffer& cmd,
                           const std::vector<rhi::ImageHandle>& images) const {
  return execute(compiled, cmd, images, {});
}

}  // namespace wf::render
