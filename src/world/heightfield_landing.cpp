// WEFTFORGE world: heightfield landing provider (WF-WORLD-001
// Phase C). See heightfield_landing.h.

#include "weftforge/world/heightfield_landing.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace wf::world {
namespace {

constexpr double kCellMeters =
    kChunkSizeMeters / static_cast<double>(kHeightGridSize - 1);

std::string chunk_text(ChunkCoord coord) {
  return "(" + std::to_string(coord.cx) + "," + std::to_string(coord.cz) + ")";
}

const char* state_text(ChunkState state) {
  switch (state) {
    case ChunkState::Unloaded: return "unloaded";
    case ChunkState::Loading: return "loading";
    case ChunkState::Loaded: return "loaded";
    case ChunkState::Unloading: return "unloading";
    case ChunkState::Failed: return "failed";
  }
  return "unknown";
}

}  // namespace

HeightfieldLandingProvider::HeightfieldLandingProvider(
    const WorldPartition& partition, HeightfieldLandingConfig config)
    : partition_(partition), config_(config) {}

bool HeightfieldLandingProvider::config_valid(std::string& why) const {
  if (!std::isfinite(config_.max_ground_slope) || config_.max_ground_slope < 0.0) {
    why = "max_ground_slope must be finite and >= 0";
    return false;
  }
  if (!std::isfinite(config_.landing_clearance_m)) {
    why = "landing_clearance_m must be finite";
    return false;
  }
  if (!std::isfinite(config_.search_step_m) || config_.search_step_m <= 0.0) {
    why = "search_step_m must be finite and > 0";
    return false;
  }
  if (config_.max_search_candidates == 0) {
    why = "max_search_candidates must be >= 1";
    return false;
  }
  return true;
}

Result<HeightfieldLandingProvider::Sample> HeightfieldLandingProvider::sample_ground(
    const WorldPosition& position) const {
  std::string why;
  if (!config_valid(why)) {
    return make_error(ErrorCode::InvalidArgument,
                      "ground_provider_config_invalid: " + why);
  }
  if (!std::isfinite(position.x) || !std::isfinite(position.z)) {
    return make_error(ErrorCode::InvalidArgument,
                      "ground_data_invalid: non-finite ground position");
  }
  const ChunkCoord coord = chunk_of(position);
  const ChunkState state = partition_.state(coord);
  if (state != ChunkState::Loaded) {
    return make_error(ErrorCode::Unavailable,
                      "ground_data_unavailable: chunk " + chunk_text(coord) +
                          " state " + state_text(state));
  }
  const std::optional<ChunkContent> content = partition_.chunk_content(coord);
  if (!content.has_value()) {
    return make_error(ErrorCode::Unavailable,
                      "ground_data_unavailable: chunk " + chunk_text(coord) +
                          " has no resident content");
  }
  const std::size_t expected =
      static_cast<std::size_t>(kHeightGridSize * kHeightGridSize);
  if (content->height_grid.size() != expected) {
    return make_error(ErrorCode::ParseError,
                      "ground_data_invalid: height_grid size " +
                          std::to_string(content->height_grid.size()) +
                          " != " + std::to_string(expected) + " in chunk " +
                          chunk_text(coord));
  }
  for (std::size_t i = 0; i < content->height_grid.size(); ++i) {
    if (!std::isfinite(content->height_grid[i])) {
      return make_error(ErrorCode::ParseError,
                        "ground_data_invalid: non-finite height at index " +
                            std::to_string(i) + " in chunk " + chunk_text(coord));
    }
  }
  const WorldPosition local = local_in_chunk(position);
  const double gx = std::clamp(local.x / kCellMeters, 0.0,
                               static_cast<double>(kHeightGridSize - 1));
  const double gz = std::clamp(local.z / kCellMeters, 0.0,
                               static_cast<double>(kHeightGridSize - 1));
  const int ix = std::min(static_cast<int>(std::floor(gx)), kHeightGridSize - 2);
  const int iz = std::min(static_cast<int>(std::floor(gz)), kHeightGridSize - 2);
  const double fx = gx - static_cast<double>(ix);
  const double fz = gz - static_cast<double>(iz);
  const auto h = [&content](int x, int z) {
    return static_cast<double>(
        content->height_grid[static_cast<std::size_t>(z * kHeightGridSize + x)]);
  };
  const double h00 = h(ix, iz);
  const double h10 = h(ix + 1, iz);
  const double h01 = h(ix, iz + 1);
  const double h11 = h(ix + 1, iz + 1);
  Sample sample;
  sample.height_m = (h00 + (h10 - h00) * fx) * (1.0 - fz) +
                    (h01 + (h11 - h01) * fx) * fz;
  const double dh_dx = ((h10 - h00) * (1.0 - fz) + (h11 - h01) * fz) / kCellMeters;
  const double dh_dz = ((h01 - h00) * (1.0 - fx) + (h11 - h10) * fx) / kCellMeters;
  sample.slope = std::sqrt(dh_dx * dh_dx + dh_dz * dh_dz);
  return sample;
}

Result<double> HeightfieldLandingProvider::ground_height(
    const WorldPosition& position) const {
  auto sample = sample_ground(position);
  if (!sample.ok()) return sample.error();
  return sample.value().height_m;
}

GroundSupportResult HeightfieldLandingProvider::assess_ground(
    const WorldPosition& position, double footprint_radius_m) const {
  GroundSupportResult out;
  auto center = sample_ground(position);
  if (!center.ok()) {
    out.detail = center.error().message;
    return out;
  }
  out.ground_height_m = center.value().height_m;
  out.slope = center.value().slope;
  if (center.value().slope > config_.max_ground_slope) {
    out.detail = "ground_support_rejected: slope " +
                 std::to_string(center.value().slope) + " exceeds limit " +
                 std::to_string(config_.max_ground_slope);
    return out;
  }
  double height_min = center.value().height_m;
  double height_max = center.value().height_m;
  if (footprint_radius_m > 0.0) {
    constexpr double kDirections[8][2] = {
        {1.0, 0.0}, {0.7071067811865476, 0.7071067811865476},
        {0.0, 1.0}, {-0.7071067811865476, 0.7071067811865476},
        {-1.0, 0.0}, {-0.7071067811865476, -0.7071067811865476},
        {0.0, -1.0}, {0.7071067811865476, -0.7071067811865476}};
    for (const auto& dir : kDirections) {
      WorldPosition sample_pos = position;
      sample_pos.x += dir[0] * footprint_radius_m;
      sample_pos.z += dir[1] * footprint_radius_m;
      auto sample = sample_ground(sample_pos);
      if (!sample.ok()) {
        out.detail = "ground_support_rejected: footprint sample unavailable: " +
                     sample.error().message;
        return out;
      }
      if (sample.value().slope > config_.max_ground_slope) {
        out.detail = "ground_support_rejected: footprint slope " +
                     std::to_string(sample.value().slope) + " exceeds limit " +
                     std::to_string(config_.max_ground_slope);
        return out;
      }
      height_min = std::min(height_min, sample.value().height_m);
      height_max = std::max(height_max, sample.value().height_m);
    }
  }
  out.supported = true;
  out.detail = "ground_only: height_grid support height=" +
               std::to_string(out.ground_height_m) +
               " slope=" + std::to_string(out.slope) +
               " footprint_height_range=" + std::to_string(height_max - height_min) +
               " (object overlap unchecked)";
  return out;
}

LandingAssessment HeightfieldLandingProvider::assess(
    const TeleportRequest& request, const WorldPosition& destination) {
  LandingAssessment out;
  out.landing = destination;
  if (request.landing_policy == LandingPolicyKind::CallerAcceptsRisk) {
    out.grade = LandingGrade::CallerAcceptedRisk;
    out.detail = "caller_accepts_risk";
    return out;
  }

  FootprintSource source = FootprintSource::PhaseBCDefault;
  const double footprint =
      resolve_footprint(request.footprint, std::nullopt, source);

  const GroundSupportResult exact = assess_ground(destination, footprint);
  if (exact.supported) {
    out.grade = LandingGrade::GroundOnly;
    out.landing = destination;
    out.landing.y = exact.ground_height_m + config_.landing_clearance_m;
    out.adjusted = !(out.landing == destination);
    out.detail = exact.detail;
    return out;
  }
  if (request.landing_policy == LandingPolicyKind::RejectIfUnsafe) {
    out.grade = LandingGrade::Unknown;
    out.detail = exact.detail;
    return out;
  }

  // FindSafeLanding: deterministic ring search confined to the
  // request's required-chunk set (streaming readiness was proven
  // for those chunks; landing outside them could commit into an
  // unprotected chunk).
  const double radius = request.landing_search_radius_m;
  if (!(radius > 0.0) || !std::isfinite(radius)) {
    out.grade = LandingGrade::Unknown;
    out.detail = exact.detail + "; ground search radius is zero";
    return out;
  }
  const std::vector<ChunkCoord> required = required_chunks(destination, footprint);
  const std::set<ChunkCoord> required_set(required.begin(), required.end());
  const std::size_t ring_count = std::min<std::size_t>(
      32, static_cast<std::size_t>(std::ceil(radius / config_.search_step_m)));
  const double step = radius / static_cast<double>(ring_count);
  constexpr double kPi = 3.14159265358979323846;
  std::size_t candidates = 0;
  bool saw_ground_data = exact.detail.rfind("ground_support_rejected:", 0) == 0;
  std::string last_detail = exact.detail;
  for (std::size_t ring = 1; ring <= ring_count; ++ring) {
    const double r = step * static_cast<double>(ring);
    for (int dir = 0; dir < 8; ++dir) {
      if (candidates >= config_.max_search_candidates) break;
      ++candidates;
      const double angle = static_cast<double>(dir) * kPi / 4.0;
      WorldPosition candidate = destination;
      candidate.x += r * std::cos(angle);
      candidate.z += r * std::sin(angle);
      if (required_set.count(chunk_of(candidate)) == 0) continue;
      const GroundSupportResult support = assess_ground(candidate, footprint);
      if (support.detail.rfind("ground_support_rejected:", 0) == 0) {
        saw_ground_data = true;
      }
      last_detail = support.detail;
      if (!support.supported) continue;
      out.grade = LandingGrade::GroundOnly;
      out.landing = candidate;
      out.landing.y = support.ground_height_m + config_.landing_clearance_m;
      out.adjusted = true;
      out.detail = support.detail + " search_offset_m=" + std::to_string(r);
      return out;
    }
    if (candidates >= config_.max_search_candidates) break;
  }
  out.grade = LandingGrade::Unknown;
  out.detail = saw_ground_data
                   ? "ground_search_exhausted: no supported ground within " +
                         std::to_string(radius) + " m (last: " + last_detail + ")"
                   : last_detail;
  return out;
}

}  // namespace wf::world
