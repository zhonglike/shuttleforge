#pragma once

// WEFTFORGE presentation quality tiers (M6 stage 2 / P1).
//
// L0-L4 tiers change presentation cost only. Binding
// invariants (WF-M6-BATCH2-REVIEW-001 stage-2 conditions,
// design M6_REALITY_DESIGN_DRAFT s.3, HF-LOW-05):
//  - simulation, assets, determinism and contract invariants
//    never vary with tier; authoritative physics is never
//    degraded by a tier (only its presentation layer is);
//  - switching tiers never changes asset identity, the
//    dependency graph, or validation verdicts;
//  - UI composition is tier-invariant (UI quality never
//    degrades with tier);
//  - every axis has an explicit degradation rule: an axis
//    whose hardware capability is absent either degrades by
//    name to a defined lower value (recorded in the
//    evaluation report) or forbids the tier by name (RT:
//    capability absence must never be faked by a substitute);
//  - functional pass and performance pass are recorded
//    separately; the cost model below is a design-budget
//    model, not measured performance (all performance
//    conclusions stay NOT VERIFIED until V3 hardware).
//
// Naming: QualityTier L0-L4 is the presentation quality
// grade. FAR HORIZON distance levels are a separate axis
// (HorizonLevel H0-H3, design s.3.3); tiers only cap the
// highest horizon level presented.

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/render/frame_graph.h"
#include "weftforge/rhi/rhi.h"

namespace wf::render {

enum class QualityTier : std::uint32_t { L0 = 0, L1, L2, L3, L4 };
constexpr std::uint32_t kQualityTierCount = 5;

const char* to_string(QualityTier tier);

enum class TemporalMode {
  LightTaa,           // L0
  Taa,                // L1 (unified temporal interface)
  TaaSrOptional,      // L2
  SrQualityFgOptional,// L3
  NativeHighQualityTaa,// L4 (offline may disable)
};

enum class GiMode {
  ProbeBaked,         // L0 probe/baked + hemisphere
  ProbeDynamicLowFreq,// L1
  ScreenSpaceGiProbe, // L2
  RtGiOrHighSsgi,     // L3
  PtOffline,          // L4 offline PT / high-sample RT GI
};

enum class ReflectionMode {
  Probe,        // L0
  ProbeLowSsr,  // L1
  SsrFull,      // L2
  SsrRtHybrid,  // L3
  Rt,           // L4
};

enum class VolumetricMode {
  OffFogColor,  // L0 fog-color approximation only
  HeightFog,    // L1
  Layered,      // L2
  Local,        // L3
  FroxelReserved,// L4 (M8 system; M6 reserves the interface)
};

enum class LightFxLevel {
  BloomLow, BloomMedium, BloomHighVolumetric, Full, FullOffline2x,
};

// Presentation-layer physics degradation only. The
// authoritative layer is never touched by any tier
// (physics three-tier rule); `authoritative_degraded` is
// structurally false in every definition and test-asserted.
enum class PhysicsPresentation {
  FullDegrade,        // L0 pure-presentation degradation on
  ControlledPerceptual,// L1
  StandardPerceptual, // L2
  Full,               // L3/L4
};

enum class RtMode { Off, RtIfHardware, PtOfflineOrRt };

struct TierDefinition {
  QualityTier tier = QualityTier::L1;
  const char* name = "";
  std::uint32_t output_height = 1080;
  std::uint32_t default_internal_height = 900;
  std::uint32_t drs_min_height = 720;  // DRS floor (L4: native)
  bool drs_enabled = true;
  double frame_budget_ms = 33.3;
  TemporalMode temporal = TemporalMode::Taa;
  GiMode gi = GiMode::ProbeDynamicLowFreq;
  std::uint32_t shadow_cascades = 2;
  std::uint32_t shadow_resolution = 1024;
  std::uint32_t shadow_light_budget = 2;
  ReflectionMode reflection = ReflectionMode::ProbeLowSsr;
  std::uint32_t horizon_max_level = 2;  // HorizonLevel cap H0-H3
  std::uint32_t particle_budget = 8000;
  double overdraw_budget = 1.5;  // x screen-area budget class
  VolumetricMode volumetrics = VolumetricMode::HeightFog;
  std::uint64_t texture_pool_bytes = 256ull << 20;
  double mip_bias = 0.5;
  double lod_bias = 0.5;
  LightFxLevel light_fx = LightFxLevel::BloomMedium;
  PhysicsPresentation physics_presentation =
      PhysicsPresentation::ControlledPerceptual;
  RtMode rt = RtMode::Off;
  bool authoritative_physics_degraded = false;  // invariant
};

const TierDefinition& tier_definition(QualityTier tier);

// --- Capability evaluation -----------------------------------
//
// Per-axis verdicts against a device capability surface.
// Allowed: axis runs as defined. Degraded: axis falls back
// to a named lower value (rule table in the .cpp), recorded
// here — never silent. Forbidden: the tier cannot run on
// this device (RT without RT capability); the caller must
// fall back to highest_runnable_tier() by name.

enum class AxisVerdict { Allowed, Degraded, Forbidden };

struct AxisEvaluation {
  std::string axis;
  AxisVerdict verdict = AxisVerdict::Allowed;
  std::string detail;  // required capability / degraded-to value
};

struct TierEvaluation {
  QualityTier tier = QualityTier::L1;
  bool runnable = false;
  std::vector<AxisEvaluation> axes;
  // Effective axis values after named degradations (equals
  // the definition when nothing degraded).
  TierDefinition effective;
};

TierEvaluation evaluate_tier(QualityTier tier,
                             const rhi::DeviceCapabilities& caps);

// Highest tier <= requested whose evaluation is runnable.
QualityTier highest_runnable_tier(QualityTier requested,
                                  const rhi::DeviceCapabilities& caps);

// Deterministic auto-selection: pure function of device
// class + capabilities. Same inputs -> same tier, always
// (F1 reproducibility). Software/CPU devices select L0
// (functional evidence only, never a performance claim).
QualityTier auto_select_tier(const rhi::DeviceInfo& info,
                             const rhi::DeviceCapabilities& caps);

// --- Cost model (design budget, NOT measured performance) ----

struct TierCostEstimate {
  QualityTier tier = QualityTier::L1;
  std::uint64_t internal_pixels = 0;
  double relative_pixel_cost = 0.0;   // weighted megapixel units
  std::uint64_t shadow_texels = 0;
  std::uint64_t framebuffer_bytes = 0;  // HDR+depth+aux estimate
  std::uint64_t texture_pool_bytes = 0;
  std::uint64_t total_memory_budget_bytes = 0;
  double frame_budget_ms = 0.0;
};

// Cost of the *effective* definition at its default internal
// resolution. Monotonic across tiers by construction
// (test-asserted); weights are design budgets documented in
// docs/design/M6_STAGE2_TIERS.md.
TierCostEstimate estimate_tier_cost(const TierDefinition& effective);

// --- Tier switching ------------------------------------------

struct TierSwitchReport {
  QualityTier from = QualityTier::L1;
  QualityTier to = QualityTier::L1;
  bool temporal_history_reset = true;   // history invalidated
  bool shadow_cache_invalidated = true;
  bool probe_cache_invalidated = true;
  std::uint64_t streaming_budget_bytes = 0;  // recomputed
  TierEvaluation evaluation;  // degradations applied, by name
};

class TierManager {
 public:
  explicit TierManager(QualityTier initial = QualityTier::L1)
      : current_(initial) {}

  QualityTier current() const { return current_; }

  // Switch tiers. A forbidden tier is rejected by name
  // (Unavailable) and the current tier is unchanged — no
  // silent fallback, no partial switch. Switching touches
  // presentation state only; it has no world/asset handle
  // by construction.
  Result<TierSwitchReport> switch_to(QualityTier target,
                                     const rhi::DeviceCapabilities& caps);

 private:
  QualityTier current_;
};

// --- Frame-graph mapping -------------------------------------
//
// Builds the presentation pass chain for an effective tier
// definition. The UI composite pass is declared identically
// in every tier (UI never degrades). Pass presence follows
// the axis values; compilation order is deterministic
// (frame-graph contract). RT passes are never declared in
// stage 2 (RT is probe-only; RtIfHardware tiers are
// forbidden without RT caps and declare the SSGI/SSR
// fallback chain with RT recorded as reserved).
FrameGraph build_tier_frame_graph(const TierDefinition& effective);

// --- DRS floor-dwell monitor (design s.3.1 binding rules) ----
//
// Pure deterministic accounting over a frame series:
// continuous dwell at the DRS floor >= 10 s records a
// quality warning; >= 30 s continuous, or floor frames
// > 50% of a rolling 60 s window, is a performance failure
// (HF-LOW-03). L1 internal height below 720 is a spec
// violation (counted, never silently accepted). Verdicts
// here are logic verdicts; performance pass still requires
// V3 hardware evidence.
struct DrsFloorReport {
  double max_continuous_dwell_ms = 0.0;
  double floor_share_60s = 0.0;  // worst rolling share seen
  std::uint32_t warning_count = 0;
  bool performance_failure = false;
  std::uint32_t l1_below_720_frames = 0;
};

class DrsFloorMonitor {
 public:
  explicit DrsFloorMonitor(QualityTier tier) : tier_(tier) {}
  // dt_ms: frame duration; internal_height: rendered height.
  void feed(double dt_ms, std::uint32_t internal_height);
  DrsFloorReport report() const;

 private:
  QualityTier tier_;
  double continuous_dwell_ms_ = 0.0;
  double max_continuous_dwell_ms_ = 0.0;
  std::uint32_t warning_count_ = 0;
  bool warned_this_dwell_ = false;
  bool performance_failure_ = false;
  std::uint32_t l1_below_720_frames_ = 0;
  // Rolling 60 s window: (dt_ms, at_floor) samples.
  std::vector<std::pair<double, bool>> window_;
  double window_ms_ = 0.0;
  double worst_share_ = 0.0;
};

}  // namespace wf::render
