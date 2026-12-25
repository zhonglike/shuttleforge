#include "weftforge/render/quality_tier.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace wf::render {
namespace {

constexpr std::array<TierDefinition, kQualityTierCount> kTiers = {{
    // L0 Survivor — weak integrated GPU, minimum runnable.
    {QualityTier::L0, "L0 Survivor", 720, 540, 360, true, 33.3,
     TemporalMode::LightTaa, GiMode::ProbeBaked, 1, 1024, 1,
     ReflectionMode::Probe, 1, 2000, 1.0, VolumetricMode::OffFogColor,
     128ull << 20, 1.0, 1.0, LightFxLevel::BloomLow,
     PhysicsPresentation::FullDegrade, RtMode::Off, false},
    // L1 Low Baseline — formal low-spec baseline (Iris Xe class).
    {QualityTier::L1, "L1 Low Baseline", 1080, 900, 720, true, 33.3,
     TemporalMode::Taa, GiMode::ProbeDynamicLowFreq, 2, 1024, 2,
     ReflectionMode::ProbeLowSsr, 2, 8000, 1.5, VolumetricMode::HeightFog,
     256ull << 20, 0.5, 0.5, LightFxLevel::BloomMedium,
     PhysicsPresentation::ControlledPerceptual, RtMode::Off, false},
    // L2 Balanced.
    {QualityTier::L2, "L2 Balanced", 1440, 1080, 900, true, 16.7,
     TemporalMode::TaaSrOptional, GiMode::ScreenSpaceGiProbe, 4, 2048, 4,
     ReflectionMode::SsrFull, 3, 32000, 2.5, VolumetricMode::Layered,
     512ull << 20, 0.0, 0.0, LightFxLevel::BloomHighVolumetric,
     PhysicsPresentation::StandardPerceptual, RtMode::Off, false},
    // L3 High.
    {QualityTier::L3, "L3 High", 2160, 1440, 1080, true, 16.7,
     TemporalMode::SrQualityFgOptional, GiMode::RtGiOrHighSsgi, 4, 2048, 6,
     ReflectionMode::SsrRtHybrid, 3, 128000, 4.0, VolumetricMode::Local,
     1024ull << 20, 0.0, 0.0, LightFxLevel::Full,
     PhysicsPresentation::Full, RtMode::RtIfHardware, false},
    // L4 Ultra — native 4K, offline budget, DRS off.
    {QualityTier::L4, "L4 Ultra", 2160, 2160, 2160, false, 33.3,
     TemporalMode::NativeHighQualityTaa, GiMode::PtOffline, 0, 0, 8,
     ReflectionMode::Rt, 3, 512000, 8.0, VolumetricMode::FroxelReserved,
     2048ull << 20, -0.5, -0.5, LightFxLevel::FullOffline2x,
     PhysicsPresentation::Full, RtMode::PtOfflineOrRt, false},
}};

bool rt_capable(const rhi::DeviceCapabilities& caps) {
  return caps.ray_tracing && caps.acceleration_structure;
}

AxisEvaluation allowed(const char* axis) {
  return AxisEvaluation{axis, AxisVerdict::Allowed, ""};
}
AxisEvaluation degraded(const char* axis, const char* detail) {
  return AxisEvaluation{axis, AxisVerdict::Degraded, detail};
}
AxisEvaluation forbidden(const char* axis, const char* detail) {
  return AxisEvaluation{axis, AxisVerdict::Forbidden, detail};
}

}  // namespace

const char* to_string(QualityTier tier) {
  switch (tier) {
    case QualityTier::L0: return "L0";
    case QualityTier::L1: return "L1";
    case QualityTier::L2: return "L2";
    case QualityTier::L3: return "L3";
    case QualityTier::L4: return "L4";
  }
  return "L?";
}

const TierDefinition& tier_definition(QualityTier tier) {
  return kTiers[static_cast<std::size_t>(tier)];
}

TierEvaluation evaluate_tier(QualityTier tier,
                             const rhi::DeviceCapabilities& caps) {
  TierEvaluation eval;
  eval.tier = tier;
  eval.effective = tier_definition(tier);
  TierDefinition& eff = eval.effective;

  // RT axis: capability absence forbids the tier by name.
  // RT is never approximated by a substitute (design s.3.2).
  if (eff.rt != RtMode::Off) {
    if (rt_capable(caps)) {
      eval.axes.push_back(allowed("rt"));
    } else {
      eval.axes.push_back(forbidden(
          "rt", "ray_tracing/acceleration_structure capability absent"));
    }
  } else {
    eval.axes.push_back(allowed("rt"));
  }

  // GI axis: screen-space GI needs compute + storage image;
  // degrades by name to dynamic probes.
  switch (eff.gi) {
    case GiMode::ScreenSpaceGiProbe:
    case GiMode::RtGiOrHighSsgi:
      if (caps.compute && caps.storage_image) {
        eval.axes.push_back(allowed("gi"));
      } else {
        eff.gi = GiMode::ProbeDynamicLowFreq;
        eval.axes.push_back(degraded(
            "gi", "compute/storage_image absent -> ProbeDynamicLowFreq"));
      }
      break;
    case GiMode::PtOffline:
      // PT is an offline path; on-device it requires RT caps
      // (already forbidden above without them). With RT caps
      // the axis is allowed but stage 2 declares no PT pass
      // (probe/reserved only).
      eval.axes.push_back(allowed("gi"));
      break;
    default:
      eval.axes.push_back(allowed("gi"));
      break;
  }

  // Reflection axis: SSR needs compute + storage image;
  // degrades by name to probes. RT reflection is covered by
  // the rt axis verdict.
  switch (eff.reflection) {
    case ReflectionMode::ProbeLowSsr:
    case ReflectionMode::SsrFull:
    case ReflectionMode::SsrRtHybrid:
      if (caps.compute && caps.storage_image) {
        eval.axes.push_back(allowed("reflection"));
      } else {
        eff.reflection = ReflectionMode::Probe;
        eval.axes.push_back(degraded(
            "reflection", "compute/storage_image absent -> Probe"));
      }
      break;
    default:
      eval.axes.push_back(allowed("reflection"));
      break;
  }

  // Volumetrics: layered/local/froxel need compute; degrade
  // by name one step toward height fog / fog color.
  switch (eff.volumetrics) {
    case VolumetricMode::Layered:
    case VolumetricMode::Local:
    case VolumetricMode::FroxelReserved:
      if (caps.compute && caps.storage_image) {
        eval.axes.push_back(allowed("volumetrics"));
      } else {
        eff.volumetrics = VolumetricMode::HeightFog;
        eval.axes.push_back(degraded(
            "volumetrics", "compute/storage_image absent -> HeightFog"));
      }
      break;
    default:
      eval.axes.push_back(allowed("volumetrics"));
      break;
  }

  // Temporal axis: SR modes need compute; degrade by name
  // to plain TAA. FG availability is a stage-4 interface
  // question; stage 2 records SR degradation only.
  switch (eff.temporal) {
    case TemporalMode::TaaSrOptional:
    case TemporalMode::SrQualityFgOptional:
      if (caps.compute) {
        eval.axes.push_back(allowed("temporal"));
      } else {
        eff.temporal = TemporalMode::Taa;
        eval.axes.push_back(
            degraded("temporal", "compute absent -> Taa (SR off)"));
      }
      break;
    default:
      eval.axes.push_back(allowed("temporal"));
      break;
  }

  // Remaining axes (resolution, shadows, horizon cap,
  // particles, texture pool, LOD/mip bias, LIGHT FX level,
  // physics presentation) are budget/parameter axes: they
  // need no optional capability and are always allowed.
  eval.axes.push_back(allowed("resolution"));
  eval.axes.push_back(allowed("shadows"));
  eval.axes.push_back(allowed("horizon"));
  eval.axes.push_back(allowed("particles"));
  eval.axes.push_back(allowed("texture_pool"));
  eval.axes.push_back(allowed("light_fx"));
  eval.axes.push_back(allowed("physics_presentation"));

  eval.runnable = std::none_of(eval.axes.begin(), eval.axes.end(),
                               [](const AxisEvaluation& a) {
                                 return a.verdict == AxisVerdict::Forbidden;
                               });
  return eval;
}

QualityTier highest_runnable_tier(QualityTier requested,
                                  const rhi::DeviceCapabilities& caps) {
  for (std::uint32_t t = static_cast<std::uint32_t>(requested) + 1; t-- > 0;) {
    const auto tier = static_cast<QualityTier>(t);
    if (evaluate_tier(tier, caps).runnable) return tier;
  }
  return QualityTier::L0;  // L0 has no optional-capability axis
}

QualityTier auto_select_tier(const rhi::DeviceInfo& info,
                             const rhi::DeviceCapabilities& caps) {
  QualityTier wanted = QualityTier::L1;
  if (info.software_device || info.type == rhi::DeviceType::Cpu) {
    wanted = QualityTier::L0;
  } else if (info.type == rhi::DeviceType::DiscreteGpu) {
    wanted = rt_capable(caps) ? QualityTier::L3 : QualityTier::L2;
  } else if (info.type == rhi::DeviceType::IntegratedGpu ||
             info.type == rhi::DeviceType::VirtualGpu) {
    wanted = QualityTier::L1;  // Iris Xe class baseline
  } else {
    wanted = QualityTier::L1;
  }
  return highest_runnable_tier(wanted, caps);
}

TierCostEstimate estimate_tier_cost(const TierDefinition& eff) {
  TierCostEstimate cost;
  cost.tier = eff.tier;
  const double aspect = 16.0 / 9.0;
  const double width = std::round(eff.default_internal_height * aspect);
  cost.internal_pixels = static_cast<std::uint64_t>(
      width * eff.default_internal_height);

  // Design-budget axis weights (relative per-pixel cost).
  double weight = 1.0;  // base shading
  switch (eff.gi) {
    case GiMode::ProbeBaked: weight += 0.05; break;
    case GiMode::ProbeDynamicLowFreq: weight += 0.05; break;
    case GiMode::ScreenSpaceGiProbe: weight += 0.25; break;
    case GiMode::RtGiOrHighSsgi: weight += 1.50; break;
    case GiMode::PtOffline: weight += 4.00; break;
  }
  switch (eff.reflection) {
    case ReflectionMode::Probe: break;
    case ReflectionMode::ProbeLowSsr: weight += 0.05; break;
    case ReflectionMode::SsrFull: weight += 0.20; break;
    case ReflectionMode::SsrRtHybrid: weight += 0.50; break;
    case ReflectionMode::Rt: weight += 0.50; break;
  }
  switch (eff.volumetrics) {
    case VolumetricMode::OffFogColor: break;
    case VolumetricMode::HeightFog: weight += 0.03; break;
    case VolumetricMode::Layered: weight += 0.10; break;
    case VolumetricMode::Local: weight += 0.25; break;
    case VolumetricMode::FroxelReserved: weight += 0.60; break;
  }
  switch (eff.light_fx) {
    case LightFxLevel::BloomLow: weight += 0.02; break;
    case LightFxLevel::BloomMedium: weight += 0.04; break;
    case LightFxLevel::BloomHighVolumetric: weight += 0.06; break;
    case LightFxLevel::Full: weight += 0.08; break;
    case LightFxLevel::FullOffline2x: weight += 0.16; break;
  }
  switch (eff.temporal) {
    case TemporalMode::LightTaa: weight += 0.03; break;
    case TemporalMode::Taa: weight += 0.05; break;
    case TemporalMode::TaaSrOptional: weight += 0.08; break;
    case TemporalMode::SrQualityFgOptional: weight += 0.12; break;
    case TemporalMode::NativeHighQualityTaa: weight += 0.06; break;
  }
  cost.relative_pixel_cost =
      static_cast<double>(cost.internal_pixels) / 1.0e6 * weight;

  cost.shadow_texels = static_cast<std::uint64_t>(eff.shadow_cascades) *
                       eff.shadow_resolution * eff.shadow_resolution *
                       std::max<std::uint32_t>(eff.shadow_light_budget, 1u);
  // HDR color (8 B) + depth (4 B) + aux normals/motion (16 B)
  // + temporal history (8 B) per internal pixel, design class.
  cost.framebuffer_bytes = cost.internal_pixels * 36ull;
  cost.texture_pool_bytes = eff.texture_pool_bytes;
  cost.total_memory_budget_bytes = cost.framebuffer_bytes +
                                   cost.texture_pool_bytes +
                                   cost.shadow_texels * 4ull;
  cost.frame_budget_ms = eff.frame_budget_ms;
  return cost;
}

Result<TierSwitchReport> TierManager::switch_to(
    QualityTier target, const rhi::DeviceCapabilities& caps) {
  TierEvaluation eval = evaluate_tier(target, caps);
  if (!eval.runnable) {
    std::string reason = "tier ";
    reason += to_string(target);
    reason += " forbidden on this device:";
    for (const auto& axis : eval.axes) {
      if (axis.verdict == AxisVerdict::Forbidden) {
        reason += " ";
        reason += axis.axis;
        reason += " (";
        reason += axis.detail;
        reason += ")";
      }
    }
    return make_error(ErrorCode::Unavailable, std::move(reason));
  }
  TierSwitchReport report;
  report.from = current_;
  report.to = target;
  report.temporal_history_reset = true;
  report.shadow_cache_invalidated = true;
  report.probe_cache_invalidated = true;
  report.streaming_budget_bytes =
      estimate_tier_cost(eval.effective).texture_pool_bytes;
  report.evaluation = std::move(eval);
  current_ = target;
  return report;
}

FrameGraph build_tier_frame_graph(const TierDefinition& eff) {
  FrameGraph graph;
  auto add_image = [&graph](const char* name, bool external = false) {
    FrameResourceDesc desc;
    desc.name = name;
    desc.external = external;
    return graph.add_resource(desc);
  };
  const FrameResourceId shadow_map = add_image("shadow-map");
  const FrameResourceId depth = add_image("depth");
  const FrameResourceId hdr_color = add_image("hdr-color");
  const FrameResourceId gi_data = add_image("gi-data");
  const FrameResourceId ssr_data = add_image("ssr-data");
  const FrameResourceId volume_data = add_image("volume-data");
  const FrameResourceId bloom_data = add_image("bloom-data");
  // Temporal history ping-pong: the temporal pass reads last
  // frame's history (external, caller-bound); history-update
  // writes this frame's history to the partner resource. The
  // caller swaps in/out each frame. Two resources keep the
  // intra-frame graph acyclic by construction.
  const FrameResourceId history_in = add_image("temporal-history-in", true);
  const FrameResourceId history_out = add_image("temporal-history-out");
  const FrameResourceId ldr_color = add_image("ldr-color");
  const FrameResourceId swapchain = add_image("swapchain", true);

  auto pass = [&graph](const char* name, std::vector<FrameResourceId> reads,
                       std::vector<FrameResourceId> writes) {
    FramePassDesc desc;
    desc.name = name;
    desc.reads = std::move(reads);
    desc.writes = std::move(writes);
    graph.add_pass(std::move(desc));
  };

  if (eff.shadow_cascades > 0) {
    pass("shadow", {}, {shadow_map});
  }
  pass("depth-prepass", {}, {depth});
  if (eff.gi == GiMode::ScreenSpaceGiProbe ||
      eff.gi == GiMode::RtGiOrHighSsgi) {
    pass("gi", {depth}, {gi_data});
  }
  if (eff.reflection == ReflectionMode::ProbeLowSsr ||
      eff.reflection == ReflectionMode::SsrFull ||
      eff.reflection == ReflectionMode::SsrRtHybrid) {
    pass("ssr", {depth}, {ssr_data});
  }
  {
    std::vector<FrameResourceId> reads = {depth};
    if (eff.shadow_cascades > 0) reads.push_back(shadow_map);
    if (eff.gi == GiMode::ScreenSpaceGiProbe ||
        eff.gi == GiMode::RtGiOrHighSsgi)
      reads.push_back(gi_data);
    if (eff.reflection == ReflectionMode::ProbeLowSsr ||
        eff.reflection == ReflectionMode::SsrFull ||
        eff.reflection == ReflectionMode::SsrRtHybrid)
      reads.push_back(ssr_data);
    pass("main", reads, {hdr_color});
  }
  if (eff.volumetrics != VolumetricMode::OffFogColor) {
    pass("volumetrics", {depth, hdr_color}, {volume_data});
  }
  {
    std::vector<FrameResourceId> reads = {hdr_color};
    if (eff.volumetrics != VolumetricMode::OffFogColor)
      reads.push_back(volume_data);
    pass("bloom", reads, {bloom_data});
  }
  pass("temporal", {bloom_data, history_in}, {ldr_color});
  pass("history-update", {ldr_color}, {history_out});
  // UI composite: identical declaration in every tier.
  pass("ui-composite", {ldr_color}, {swapchain});
  return graph;
}

void DrsFloorMonitor::feed(double dt_ms, std::uint32_t internal_height) {
  const TierDefinition& def = tier_definition(tier_);
  const bool at_floor =
      def.drs_enabled && internal_height <= def.drs_min_height;
  if (tier_ == QualityTier::L1 && internal_height < 720) {
    ++l1_below_720_frames_;  // spec violation, counted by name
  }
  if (at_floor) {
    continuous_dwell_ms_ += dt_ms;
    max_continuous_dwell_ms_ =
        std::max(max_continuous_dwell_ms_, continuous_dwell_ms_);
    if (continuous_dwell_ms_ >= 10000.0 && !warned_this_dwell_) {
      ++warning_count_;
      warned_this_dwell_ = true;
    }
    if (continuous_dwell_ms_ >= 30000.0) performance_failure_ = true;
  } else {
    continuous_dwell_ms_ = 0.0;
    warned_this_dwell_ = false;
  }

  window_.emplace_back(dt_ms, at_floor);
  window_ms_ += dt_ms;
  while (window_ms_ > 60000.0 && !window_.empty()) {
    window_ms_ -= window_.front().first;
    window_.erase(window_.begin());
  }
  if (window_ms_ >= 59000.0) {  // full rolling window only
    double floor_ms = 0.0;
    for (const auto& sample : window_) {
      if (sample.second) floor_ms += sample.first;
    }
    const double share = floor_ms / window_ms_;
    worst_share_ = std::max(worst_share_, share);
    if (share > 0.5) performance_failure_ = true;
  }
}

DrsFloorReport DrsFloorMonitor::report() const {
  DrsFloorReport report;
  report.max_continuous_dwell_ms = max_continuous_dwell_ms_;
  report.floor_share_60s = worst_share_;
  report.warning_count = warning_count_;
  report.performance_failure = performance_failure_;
  report.l1_below_720_frames = l1_below_720_frames_;
  return report;
}

}  // namespace wf::render
