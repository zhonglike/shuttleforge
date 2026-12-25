// WEFTFORGE asset foundation (M6 stage 1 / P0). See
// asset_foundation.h for the contract.

#include "weftforge/assets/asset_foundation.h"

#include <algorithm>
#include <unordered_set>

namespace wf::assets {
namespace {

bool id_less(const AssetId& a, const AssetId& b) {
  for (int i = 0; i < 32; ++i) {
    if (a.content.bytes[i] != b.content.bytes[i]) {
      return a.content.bytes[i] < b.content.bytes[i];
    }
  }
  if (a.kind != b.kind) return a.kind < b.kind;
  return a.cook_version < b.cook_version;
}

// Deterministic topological order (Kahn) over `subset` (or all
// assets when subset is null). Ties break by content-hash
// order so the result is a pure function of registry state.
Result<std::vector<AssetId>> topo_order(
    const std::unordered_map<AssetId, RegisteredAsset, AssetIdHash>& assets,
    const std::unordered_set<AssetId, AssetIdHash>* subset) {
  std::vector<AssetId> nodes;
  for (const auto& [id, asset] : assets) {
    (void)asset;
    if (subset == nullptr || subset->count(id) != 0) nodes.push_back(id);
  }
  std::sort(nodes.begin(), nodes.end(), id_less);
  std::unordered_map<AssetId, std::size_t, AssetIdHash> indegree;
  std::unordered_map<AssetId, std::vector<AssetId>, AssetIdHash> dependents;
  for (const AssetId& id : nodes) indegree[id] = 0;
  for (const AssetId& id : nodes) {
    for (const AssetId& dep : assets.at(id).metadata.dependencies) {
      if (indegree.count(dep) == 0) continue;  // outside subset
      indegree[id] += 1;
      dependents[dep].push_back(id);
    }
  }
  std::vector<AssetId> order;
  order.reserve(nodes.size());
  std::vector<AssetId> ready;
  for (const AssetId& id : nodes) {
    if (indegree[id] == 0) ready.push_back(id);
  }
  while (!ready.empty()) {
    std::sort(ready.begin(), ready.end(), id_less);
    const AssetId next = ready.front();
    ready.erase(ready.begin());
    order.push_back(next);
    auto it = dependents.find(next);
    if (it == dependents.end()) continue;
    for (const AssetId& dependent : it->second) {
      if (--indegree[dependent] == 0) ready.push_back(dependent);
    }
  }
  if (order.size() != nodes.size()) {
    return make_error(ErrorCode::InvalidArgument,
                      "asset dependency cycle detected (" +
                          std::to_string(nodes.size() - order.size()) +
                          " assets in cycle)");
  }
  return order;
}

bool metadata_equal(const AssetMetadata& a, const AssetMetadata& b) {
  return a.source_path == b.source_path && a.license_id == b.license_id &&
         a.generation == b.generation && a.ai_generated == b.ai_generated &&
         a.commercial_isolation == b.commercial_isolation &&
         a.dependencies == b.dependencies && a.budget_bytes == b.budget_bytes &&
         a.format_version == b.format_version;
}

}  // namespace

AssetId make_asset_id(AssetKind kind, const void* data, std::size_t size,
                      std::uint32_t cook_version) {
  AssetId id;
  id.content = sha256(data, size);
  id.kind = kind;
  id.cook_version = cook_version;
  return id;
}

Status AssetRegistry::register_license(const std::string& license_id,
                                       LicenseTerms terms) {
  if (license_id.empty()) {
    return make_error(ErrorCode::InvalidArgument, "license id must not be empty");
  }
  licenses_[license_id] = terms;
  return ok_status();
}

bool AssetRegistry::has_license(const std::string& license_id) const {
  return licenses_.count(license_id) != 0;
}

StagedAsset AssetRegistry::stage(AssetKind kind, const void* data, std::size_t size,
                                 std::uint32_t cook_version,
                                 AssetMetadata metadata) const {
  StagedAsset staged;
  staged.id = make_asset_id(kind, data, size, cook_version);
  staged.metadata = std::move(metadata);
  staged.source_bytes = size;
  return staged;
}

Status AssetRegistry::validate_and_register(const StagedAsset& staged) {
  const AssetMetadata& meta = staged.metadata;
  if (meta.license_id.empty() || !has_license(meta.license_id)) {
    return make_error(ErrorCode::InvalidArgument,
                      "asset " + staged.id.hex() + " has unknown license '" +
                          meta.license_id + "'");
  }
  if (meta.generation == GenerationMethod::AiGenerated && !meta.ai_generated) {
    return make_error(ErrorCode::InvalidArgument,
                      "asset " + staged.id.hex() +
                          " is AI-generated but lacks the AI-generated mark");
  }
  for (const AssetId& dep : meta.dependencies) {
    if (dep == staged.id) {
      return make_error(ErrorCode::InvalidArgument,
                        "asset " + staged.id.hex() + " depends on itself");
    }
    if (!contains(dep)) {
      return make_error(ErrorCode::InvalidArgument,
                        "asset " + staged.id.hex() + " has unresolved dependency " +
                            dep.hex());
    }
  }
  if (budget_cap_ != 0 && budget_used_ + meta.budget_bytes > budget_cap_) {
    return make_error(ErrorCode::AllocationFailed,
                      "asset " + staged.id.hex() + " exceeds the asset budget cap (" +
                          std::to_string(budget_used_ + meta.budget_bytes) + " > " +
                          std::to_string(budget_cap_) + " bytes)");
  }
  auto existing = assets_.find(staged.id);
  if (existing != assets_.end()) {
    if (metadata_equal(existing->second.metadata, meta)) {
      return ok_status();  // idempotent re-registration
    }
    return make_error(ErrorCode::InvalidArgument,
                      "asset " + staged.id.hex() +
                          " already registered with different metadata");
  }
  RegisteredAsset asset;
  asset.id = staged.id;
  asset.metadata = meta;
  asset.source_bytes = staged.source_bytes;
  assets_.emplace(staged.id, std::move(asset));
  budget_used_ += meta.budget_bytes;
  return ok_status();
}

bool AssetRegistry::contains(const AssetId& id) const {
  return assets_.count(id) != 0;
}

const RegisteredAsset* AssetRegistry::find(const AssetId& id) const {
  auto it = assets_.find(id);
  return it == assets_.end() ? nullptr : &it->second;
}

Result<std::vector<AssetId>> AssetRegistry::cook_order() const {
  return topo_order(assets_, nullptr);
}

Result<std::vector<AssetId>> AssetRegistry::recook_set(const AssetId& changed) const {
  if (!contains(changed)) {
    return make_error(ErrorCode::InvalidArgument,
                      "recook_set: unknown asset " + changed.hex());
  }
  std::unordered_map<AssetId, std::vector<AssetId>, AssetIdHash> dependents;
  for (const auto& [id, asset] : assets_) {
    for (const AssetId& dep : asset.metadata.dependencies) {
      dependents[dep].push_back(id);
    }
  }
  std::unordered_set<AssetId, AssetIdHash> subset{changed};
  std::vector<AssetId> stack{changed};
  while (!stack.empty()) {
    const AssetId current = stack.back();
    stack.pop_back();
    auto it = dependents.find(current);
    if (it == dependents.end()) continue;
    for (const AssetId& dependent : it->second) {
      if (subset.insert(dependent).second) stack.push_back(dependent);
    }
  }
  return topo_order(assets_, &subset);
}

std::vector<AssetId> AssetRegistry::commercial_exclusions() const {
  std::vector<AssetId> out;
  for (const auto& [id, asset] : assets_) {
    bool excluded = asset.metadata.commercial_isolation;
    auto license = licenses_.find(asset.metadata.license_id);
    if (license == licenses_.end() || !license->second.commercial_use) {
      excluded = true;
    }
    if (excluded) out.push_back(id);
  }
  std::sort(out.begin(), out.end(), id_less);
  return out;
}

Status MigrationChain::add_step(std::uint32_t from_version, Step step) {
  if (!step) {
    return make_error(ErrorCode::InvalidArgument, "migration step must be callable");
  }
  if (steps_.count(from_version) != 0) {
    return make_error(ErrorCode::InvalidArgument,
                      "duplicate migration step from version " +
                          std::to_string(from_version));
  }
  steps_.emplace(from_version, std::move(step));
  return ok_status();
}

Result<std::vector<std::uint8_t>> MigrationChain::migrate(
    const std::vector<std::uint8_t>& bytes, std::uint32_t from_version,
    std::uint32_t to_version) const {
  if (to_version < from_version) {
    return make_error(ErrorCode::InvalidArgument,
                      "asset migration does not downgrade (" +
                          std::to_string(from_version) + " -> " +
                          std::to_string(to_version) + ")");
  }
  std::vector<std::uint8_t> current = bytes;
  for (std::uint32_t v = from_version; v < to_version; ++v) {
    auto it = steps_.find(v);
    if (it == steps_.end()) {
      return make_error(ErrorCode::Unavailable,
                        "no asset migration step from version " + std::to_string(v));
    }
    auto next = it->second(current);
    if (!next) return next.error();
    current = std::move(next.value());
  }
  return current;
}

}  // namespace wf::assets
