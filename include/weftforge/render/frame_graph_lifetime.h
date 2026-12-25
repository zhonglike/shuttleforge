#pragma once
// V1 software-first (PROPOSED, wishlist §8.2 Frame Graph, NOT approved
// scope, self-approval 2026-12-19): transient-resource lifetime
// intervals + aliasing candidates derived from an ordered pass list.
// Pure analysis over declarations; existing frame_graph.h ordering /
// barrier derivation unchanged. No GPU allocation; NOT_VERIFIED on HW.
#include <cstdint>
#include <string>
#include <vector>
#include "weftforge/core/result.h"
namespace wf::render {
struct FgPassUse {
  std::string name;
  std::vector<std::uint32_t> reads, writes;  // resource ids
};
struct FgLifetime {
  std::uint32_t resource = 0;
  std::int32_t first_use = -1, last_use = -1;  // pass indices, -1 unused
  bool written_before_read = false;
};
// One entry per resource id in [0, resource_count). A read of a
// resource never written by an earlier pass is a named error
// (external/imported resources must be listed in `external`).
Result<std::vector<FgLifetime>> fg_lifetimes(
    const std::vector<FgPassUse>& passes, std::uint32_t resource_count,
    const std::vector<std::uint32_t>& external = {});
// Pairs whose lifetimes do not overlap (aliasing candidates for
// transient memory reuse). Deterministic order, a < b.
std::vector<std::pair<std::uint32_t, std::uint32_t>> fg_alias_candidates(
    const std::vector<FgLifetime>& lifetimes);
}  // namespace wf::render
