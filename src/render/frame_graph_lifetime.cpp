#include "weftforge/render/frame_graph_lifetime.h"
#include <algorithm>
namespace wf::render {
Result<std::vector<FgLifetime>> fg_lifetimes(
    const std::vector<FgPassUse>& passes, std::uint32_t count,
    const std::vector<std::uint32_t>& external) {
  std::vector<FgLifetime> out(count);
  std::vector<bool> is_ext(count, false), written(count, false);
  for (std::uint32_t i = 0; i < count; ++i) out[i].resource = i;
  for (auto id : external) {
    if (id >= count)
      return make_error(ErrorCode::InvalidArgument, "fg_lifetime: external id range");
    is_ext[id] = true; written[id] = true;
  }
  auto touch = [&](std::uint32_t id, std::int32_t idx) {
    auto& l = out[id];
    if (l.first_use < 0) l.first_use = idx;
    l.last_use = idx;
  };
  for (std::size_t pi = 0; pi < passes.size(); ++pi) {
    auto idx = static_cast<std::int32_t>(pi);
    for (auto id : passes[pi].reads) {
      if (id >= count)
        return make_error(ErrorCode::InvalidArgument, "fg_lifetime: read id range");
      if (!written[id])
        return make_error(ErrorCode::InvalidArgument,
                          "fg_lifetime: read before write (undeclared external?)");
      out[id].written_before_read = true;
      touch(id, idx);
    }
    for (auto id : passes[pi].writes) {
      if (id >= count)
        return make_error(ErrorCode::InvalidArgument, "fg_lifetime: write id range");
      written[id] = true;
      touch(id, idx);
    }
  }
  (void)is_ext;
  return out;
}
std::vector<std::pair<std::uint32_t, std::uint32_t>> fg_alias_candidates(
    const std::vector<FgLifetime>& ls) {
  std::vector<std::pair<std::uint32_t, std::uint32_t>> out;
  for (std::size_t i = 0; i < ls.size(); ++i) {
    if (ls[i].first_use < 0) continue;
    for (std::size_t j = i + 1; j < ls.size(); ++j) {
      if (ls[j].first_use < 0) continue;
      bool disjoint = ls[i].last_use < ls[j].first_use ||
                      ls[j].last_use < ls[i].first_use;
      if (disjoint) out.emplace_back(ls[i].resource, ls[j].resource);
    }
  }
  return out;
}
}  // namespace wf::render
