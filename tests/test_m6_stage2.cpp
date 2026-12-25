// WEFTFORGE M6 stage 2 tests: L0-L4 presentation-tier
// framework (WF-M6-BATCH2-REVIEW-001 conditional admission).
// Functional verification only: lavapipe evidence never
// becomes a performance claim (L1 low-spec and GPU
// performance stay NOT VERIFIED until V3 hardware).

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "weftforge/assets/asset_foundation.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/render/quality_tier.h"
#include "weftforge/rhi/rhi.h"

using namespace wf::render;
using wf::ErrorCode;
namespace w = wf::world;

namespace {

wf::rhi::DeviceCapabilities full_caps(bool rt) {
  wf::rhi::DeviceCapabilities caps;
  caps.compute = true;
  caps.storage_image = true;
  caps.storage_buffer = true;
  caps.indirect_draw = true;
  caps.multi_draw_indirect = true;
  caps.ray_tracing = rt;
  caps.acceleration_structure = rt;
  caps.max_compute_workgroup_invocations = 256;
  caps.subgroup_size = 32;
  return caps;
}

const AxisEvaluation* find_axis(const TierEvaluation& eval,
                                const std::string& name) {
  for (const auto& axis : eval.axes) {
    if (axis.axis == name) return &axis;
  }
  return nullptr;
}

std::vector<std::string> pass_names(const CompiledFrameGraph& compiled) {
  std::vector<std::string> names;
  for (const auto& pass : compiled.passes) names.push_back(pass.name);
  return names;
}

// Minimal deterministic physics scene: plane + falling sphere.
// Returns an FNV-1a hash over final body-state bits.
std::uint64_t run_scene_hash(bool interleave_tier_switches) {
  using namespace wf::physics;
  PhysicsWorldConfig config;
  config.step_seconds = 1.0 / 60.0;
  config.gravity_y = -9.81;
  auto created = PhysicsWorld::create(config);
  REQUIRE(created.ok());
  auto world = std::move(created.value());

  auto shape_of = [&world](const ShapeDesc& desc) {
    auto handle = world->request_shape(desc);
    REQUIRE(handle.ok());
    REQUIRE(world->wait_shape_ready(handle.value(), 5.0).ok());
    return handle.value();
  };
  ShapeDesc plane;
  plane.kind = ShapeKind::Plane;
  plane.plane_normal = wf::Vec3{0, 1, 0};
  plane.plane_offset = 0.0f;
  ShapeDesc sphere;
  sphere.kind = ShapeKind::Sphere;
  sphere.radius = 0.5f;

  BodyDesc ground;
  ground.id = BodyId{7, 1};
  ground.type = BodyType::Static;
  ground.position = w::WorldPosition{250, 0, 250};
  ground.shape = shape_of(plane);
  ground.collider_half_extents = wf::Vec3{10, 1, 10};
  REQUIRE(world->register_body(ground).ok());

  BodyDesc ball;
  ball.id = BodyId{7, 2};
  ball.type = BodyType::Dynamic;
  ball.position = w::WorldPosition{250, 3, 250};
  ball.shape = shape_of(sphere);
  ball.collider_half_extents = wf::Vec3{0.5f, 0.5f, 0.5f};
  REQUIRE(world->register_body(ball).ok());

  for (int dx = -1; dx <= 1; ++dx) {
    for (int dz = -1; dz <= 1; ++dz) {
      const w::ChunkCoord c = w::chunk_of(ball.position);
      REQUIRE(world->activate_region(w::ChunkCoord{c.cx + dx, c.cz + dz}).ok());
      REQUIRE(world->mark_region_static_ready(
                  w::ChunkCoord{c.cx + dx, c.cz + dz})
                  .ok());
    }
  }

  TierManager tiers(QualityTier::L1);
  const auto caps = full_caps(false);  // no RT: L3/L4 rejected
  const QualityTier cycle[5] = {QualityTier::L0, QualityTier::L2,
                                QualityTier::L4, QualityTier::L1,
                                QualityTier::L3};
  for (int step = 0; step < 240; ++step) {
    if (interleave_tier_switches && step % 24 == 0) {
      // Successful and rejected switches alike must leave the
      // simulation bit-identical.
      (void)tiers.switch_to(cycle[(step / 24) % 5], caps);
      auto graph = build_tier_frame_graph(
          evaluate_tier(tiers.current(), caps).effective);
      REQUIRE(graph.compile().ok());
    }
    world->step_once();
  }

  auto state = world->body_state(ball.id);
  REQUIRE(state.ok());
  std::uint64_t hash = 1469598103934665603ull;
  auto mix = [&hash](const void* data, std::size_t bytes) {
    const auto* p = static_cast<const std::uint8_t*>(data);
    for (std::size_t i = 0; i < bytes; ++i) {
      hash ^= p[i];
      hash *= 1099511628211ull;
    }
  };
  mix(&state.value().position.x, sizeof(double));
  mix(&state.value().position.y, sizeof(double));
  mix(&state.value().position.z, sizeof(double));
  mix(&state.value().linear_velocity.x, sizeof(float));
  mix(&state.value().linear_velocity.y, sizeof(float));
  mix(&state.value().linear_velocity.z, sizeof(float));
  return hash;
}

}  // namespace

TEST_CASE("tiers: definitions match the design table and invariants",
          "[render][tiers]") {
  const auto& l0 = tier_definition(QualityTier::L0);
  const auto& l1 = tier_definition(QualityTier::L1);
  const auto& l2 = tier_definition(QualityTier::L2);
  const auto& l3 = tier_definition(QualityTier::L3);
  const auto& l4 = tier_definition(QualityTier::L4);
  REQUIRE(l0.output_height == 720);
  REQUIRE(l0.default_internal_height == 540);
  REQUIRE(l1.output_height == 1080);
  REQUIRE(l1.default_internal_height == 900);
  REQUIRE(l1.drs_min_height == 720);  // L1 floor is a spec rule
  REQUIRE(l2.frame_budget_ms == 16.7);
  REQUIRE(l4.drs_enabled == false);
  REQUIRE(l4.default_internal_height == 2160);
  REQUIRE(l3.rt == RtMode::RtIfHardware);
  REQUIRE(l4.rt == RtMode::PtOfflineOrRt);
  for (std::uint32_t t = 0; t < kQualityTierCount; ++t) {
    const auto& def = tier_definition(static_cast<QualityTier>(t));
    // Authoritative physics is never degraded by a tier.
    REQUIRE(def.authoritative_physics_degraded == false);
    REQUIRE(def.drs_min_height <= def.default_internal_height);
    REQUIRE(def.default_internal_height <= def.output_height);
  }
  // Axis monotonicity: budgets never shrink as tier rises.
  REQUIRE(l0.particle_budget < l1.particle_budget);
  REQUIRE(l1.particle_budget < l2.particle_budget);
  REQUIRE(l2.particle_budget < l3.particle_budget);
  REQUIRE(l3.particle_budget < l4.particle_budget);
  REQUIRE(l0.texture_pool_bytes < l4.texture_pool_bytes);
  REQUIRE(l0.lod_bias > l4.lod_bias);
}

TEST_CASE("tiers: capability evaluation names degradations and forbids RT",
          "[render][tiers]") {
  const auto caps = full_caps(false);  // compute yes, RT no
  for (std::uint32_t t = 0; t < 3; ++t) {
    const auto eval = evaluate_tier(static_cast<QualityTier>(t), caps);
    REQUIRE(eval.runnable);
  }
  for (QualityTier tier : {QualityTier::L3, QualityTier::L4}) {
    const auto eval = evaluate_tier(tier, caps);
    REQUIRE(!eval.runnable);
    const auto* rt = find_axis(eval, "rt");
    REQUIRE(rt != nullptr);
    REQUIRE(rt->verdict == AxisVerdict::Forbidden);
    REQUIRE(!rt->detail.empty());
  }
  REQUIRE(highest_runnable_tier(QualityTier::L4, caps) == QualityTier::L2);
  REQUIRE(highest_runnable_tier(QualityTier::L3, caps) == QualityTier::L2);

  // No compute/storage: SSGI/SSR/volumetrics/SR degrade by name.
  wf::rhi::DeviceCapabilities bare;
  const auto eval2 = evaluate_tier(QualityTier::L2, bare);
  REQUIRE(eval2.runnable);
  REQUIRE(find_axis(eval2, "gi")->verdict == AxisVerdict::Degraded);
  REQUIRE(eval2.effective.gi == GiMode::ProbeDynamicLowFreq);
  REQUIRE(find_axis(eval2, "reflection")->verdict == AxisVerdict::Degraded);
  REQUIRE(eval2.effective.reflection == ReflectionMode::Probe);
  REQUIRE(find_axis(eval2, "volumetrics")->verdict == AxisVerdict::Degraded);
  REQUIRE(eval2.effective.volumetrics == VolumetricMode::HeightFog);
  REQUIRE(find_axis(eval2, "temporal")->verdict == AxisVerdict::Degraded);
  REQUIRE(eval2.effective.temporal == TemporalMode::Taa);
  // L0 needs no optional capability at all.
  REQUIRE(evaluate_tier(QualityTier::L0, bare).runnable);
  REQUIRE(highest_runnable_tier(QualityTier::L4, bare) == QualityTier::L2);

  // RT caps present: L3/L4 runnable, nothing forbidden.
  const auto eval4 = evaluate_tier(QualityTier::L4, full_caps(true));
  REQUIRE(eval4.runnable);
}

TEST_CASE("tiers: auto-selection is a deterministic pure function",
          "[render][tiers]") {
  wf::rhi::DeviceInfo integrated;
  integrated.type = wf::rhi::DeviceType::IntegratedGpu;
  integrated.name = "Iris Xe class (synthetic)";
  REQUIRE(auto_select_tier(integrated, full_caps(false)) == QualityTier::L1);
  // Irrelevant fields (name/driver strings) cannot change it.
  integrated.name = "something else entirely";
  integrated.driver_name = "driver X";
  REQUIRE(auto_select_tier(integrated, full_caps(false)) == QualityTier::L1);
  // Repeatability.
  for (int i = 0; i < 8; ++i) {
    REQUIRE(auto_select_tier(integrated, full_caps(false)) == QualityTier::L1);
  }
  wf::rhi::DeviceInfo discrete;
  discrete.type = wf::rhi::DeviceType::DiscreteGpu;
  REQUIRE(auto_select_tier(discrete, full_caps(true)) == QualityTier::L3);
  REQUIRE(auto_select_tier(discrete, full_caps(false)) == QualityTier::L2);
  wf::rhi::DeviceInfo software;
  software.type = wf::rhi::DeviceType::Cpu;
  software.software_device = true;
  REQUIRE(auto_select_tier(software, full_caps(true)) == QualityTier::L0);
}

TEST_CASE("tiers: cost model is monotonic and budget-shaped",
          "[render][tiers]") {
  double previous = -1.0;
  for (std::uint32_t t = 0; t < kQualityTierCount; ++t) {
    const auto cost =
        estimate_tier_cost(tier_definition(static_cast<QualityTier>(t)));
    REQUIRE(cost.relative_pixel_cost > previous);
    previous = cost.relative_pixel_cost;
    REQUIRE(cost.total_memory_budget_bytes >= cost.texture_pool_bytes);
    REQUIRE(cost.internal_pixels > 0);
  }
  const auto l1 = estimate_tier_cost(tier_definition(QualityTier::L1));
  REQUIRE(l1.frame_budget_ms == 33.3);
  REQUIRE(l1.texture_pool_bytes == (256ull << 20));
  // Degraded effective definitions cost less than full ones.
  wf::rhi::DeviceCapabilities bare;
  const auto degraded =
      estimate_tier_cost(evaluate_tier(QualityTier::L2, bare).effective);
  const auto full =
      estimate_tier_cost(tier_definition(QualityTier::L2));
  REQUIRE(degraded.relative_pixel_cost < full.relative_pixel_cost);
}

TEST_CASE("tiers: switching rejects forbidden tiers by name, state intact",
          "[render][tiers]") {
  TierManager manager(QualityTier::L1);
  const auto caps = full_caps(false);
  auto rejected = manager.switch_to(QualityTier::L4, caps);
  REQUIRE(!rejected);
  REQUIRE(rejected.error().code == ErrorCode::Unavailable);
  REQUIRE(rejected.error().message.find("rt") != std::string::npos);
  REQUIRE(manager.current() == QualityTier::L1);  // unchanged

  auto switched = manager.switch_to(QualityTier::L2, caps);
  REQUIRE(switched.ok());
  REQUIRE(switched.value().from == QualityTier::L1);
  REQUIRE(switched.value().to == QualityTier::L2);
  REQUIRE(switched.value().temporal_history_reset);
  REQUIRE(switched.value().shadow_cache_invalidated);
  REQUIRE(switched.value().probe_cache_invalidated);
  REQUIRE(switched.value().streaming_budget_bytes == (512ull << 20));
  REQUIRE(manager.current() == QualityTier::L2);
}

TEST_CASE("tiers: frame-graph pass chains follow axes, UI identical",
          "[render][tiers]") {
  const auto caps = full_caps(true);
  std::vector<std::vector<std::string>> chains;
  for (std::uint32_t t = 0; t < kQualityTierCount; ++t) {
    const auto tier = static_cast<QualityTier>(t);
    auto graph = build_tier_frame_graph(evaluate_tier(tier, caps).effective);
    auto compiled = graph.compile();
    INFO("tier=" << to_string(tier) << " err="
                 << (compiled ? "" : compiled.error().message));
    REQUIRE(compiled.ok());
    chains.push_back(pass_names(compiled.value()));
    // Compile determinism.
    auto again = graph.compile();
    REQUIRE(pass_names(again.value()) == chains.back());
    // UI composite present in every tier, always last.
    REQUIRE(chains.back().back() == "ui-composite");
  }
  auto has = [](const std::vector<std::string>& chain, const char* name) {
    return std::find(chain.begin(), chain.end(), name) != chain.end();
  };
  // L0: no GI/SSR/volumetrics passes; shadow+depth+main+bloom+
  // temporal+history+ui.
  REQUIRE(!has(chains[0], "gi"));
  REQUIRE(!has(chains[0], "ssr"));
  REQUIRE(!has(chains[0], "volumetrics"));
  REQUIRE(has(chains[0], "shadow"));
  // L1: SSR + volumetrics, no GI pass.
  REQUIRE(!has(chains[1], "gi"));
  REQUIRE(has(chains[1], "ssr"));
  REQUIRE(has(chains[1], "volumetrics"));
  // L2+: GI pass present.
  REQUIRE(has(chains[2], "gi"));
  REQUIRE(has(chains[3], "gi"));
  // L4: RT shadows replace cascade shadow pass (stage 2
  // declares no RT pass; cascade pass absent, recorded).
  // PT GI is an offline path: no gi pass in stage 2 (RT/PT
  // probe-only reservation).
  REQUIRE(!has(chains[4], "shadow"));
  REQUIRE(!has(chains[4], "gi"));
  // Degraded L2 (no compute) loses gi/ssr passes by name.
  wf::rhi::DeviceCapabilities bare;
  auto degraded_graph =
      build_tier_frame_graph(evaluate_tier(QualityTier::L2, bare).effective);
  auto degraded = degraded_graph.compile();
  REQUIRE(degraded.ok());
  REQUIRE(!has(pass_names(degraded.value()), "gi"));
  REQUIRE(!has(pass_names(degraded.value()), "ssr"));
  REQUIRE(has(pass_names(degraded.value()), "volumetrics"));  // height fog
}

TEST_CASE("tiers: switching never changes world or asset state",
          "[render][tiers]") {
  // Physics trajectory bit-identical with tier switches
  // interleaved (including rejected L3/L4 attempts).
  const std::uint64_t plain = run_scene_hash(false);
  const std::uint64_t switched = run_scene_hash(true);
  REQUIRE(plain == switched);

  // Asset identity / dependency graph / validation verdicts
  // identical across a full tier cycle.
  using namespace wf::assets;
  AssetRegistry registry;
  LicenseTerms mit;
  mit.commercial_use = true;
  mit.redistribution = true;
  REQUIRE(registry.register_license("MIT", mit).ok());
  auto add_asset = [&registry](AssetKind kind, const std::string& content,
                               std::vector<AssetId> deps) {
    AssetMetadata meta;
    meta.source_path = "test/" + content;
    meta.license_id = "MIT";
    meta.budget_bytes = 64;
    meta.dependencies = std::move(deps);
    auto staged = registry.stage(kind, content.data(), content.size(), 1,
                                 std::move(meta));
    REQUIRE(registry.validate_and_register(staged).ok());
    return staged.id;
  };
  const auto tex = add_asset(AssetKind::Texture, "tex-bytes", {});
  const auto mesh = add_asset(AssetKind::Mesh, "mesh-bytes", {tex});
  (void)mesh;

  auto snapshot = [&registry]() {
    std::string snap;
    auto order = registry.cook_order();
    REQUIRE(order.ok());
    for (const auto& id : order.value()) snap += id.hex() + ";";
    snap += "|exclusions:";
    for (const auto& id : registry.commercial_exclusions())
      snap += id.hex() + ";";
    // Probe validation verdict: unknown-license asset rejected.
    AssetMetadata bad;
    bad.source_path = "test/bad";
    bad.license_id = "NOPE";
    bad.budget_bytes = 1;
    auto staged = registry.stage(AssetKind::Texture, "x", 1, 1, bad);
    auto verdict = registry.validate_and_register(staged);
    snap += verdict ? "|probe:accepted" : "|probe:rejected";
    return snap;
  };

  const std::string before = snapshot();
  TierManager manager(QualityTier::L1);
  const auto caps = full_caps(true);
  for (std::uint32_t t = 0; t < kQualityTierCount; ++t) {
    REQUIRE(manager.switch_to(static_cast<QualityTier>(t), caps).ok());
    auto graph = build_tier_frame_graph(
        evaluate_tier(manager.current(), caps).effective);
    REQUIRE(graph.compile().ok());
  }
  REQUIRE(snapshot() == before);
}

TEST_CASE("tiers: DRS floor monitor applies the binding dwell rules",
          "[render][tiers]") {
  {  // 9 s at floor: no warning yet.
    DrsFloorMonitor monitor(QualityTier::L1);
    for (int i = 0; i < 9; ++i) monitor.feed(1000.0, 720);
    REQUIRE(monitor.report().warning_count == 0);
    REQUIRE(!monitor.report().performance_failure);
  }
  {  // 12 s continuous: one warning; recovery resets dwell.
    DrsFloorMonitor monitor(QualityTier::L1);
    for (int i = 0; i < 12; ++i) monitor.feed(1000.0, 720);
    REQUIRE(monitor.report().warning_count == 1);
    monitor.feed(1000.0, 900);  // leave floor
    for (int i = 0; i < 12; ++i) monitor.feed(1000.0, 720);
    REQUIRE(monitor.report().warning_count == 2);
    REQUIRE(!monitor.report().performance_failure);
  }
  {  // 31 s continuous: performance failure (HF-LOW-03).
    DrsFloorMonitor monitor(QualityTier::L1);
    for (int i = 0; i < 31; ++i) monitor.feed(1000.0, 720);
    REQUIRE(monitor.report().performance_failure);
    REQUIRE(monitor.report().max_continuous_dwell_ms >= 30000.0);
  }
  {  // Rolling 60 s share > 50% without 30 s continuous dwell.
    DrsFloorMonitor monitor(QualityTier::L1);
    for (int i = 0; i < 20; ++i) {
      monitor.feed(1000.0, 720);
      monitor.feed(1000.0, 720);
      monitor.feed(1000.0, 900);
    }
    const auto report = monitor.report();
    REQUIRE(report.floor_share_60s > 0.5);
    REQUIRE(report.performance_failure);
    REQUIRE(report.max_continuous_dwell_ms < 30000.0);
  }
  {  // L1 internal height below 720 counted as spec violation.
    DrsFloorMonitor monitor(QualityTier::L1);
    monitor.feed(16.7, 540);
    monitor.feed(16.7, 540);
    monitor.feed(16.7, 900);
    REQUIRE(monitor.report().l1_below_720_frames == 2);
  }
  {  // L4 has DRS off: floor logic inert.
    DrsFloorMonitor monitor(QualityTier::L4);
    for (int i = 0; i < 40; ++i) monitor.feed(1000.0, 2160);
    REQUIRE(!monitor.report().performance_failure);
    REQUIRE(monitor.report().warning_count == 0);
  }
}

TEST_CASE("tiers: lavapipe functional matrix (functional pass only)",
          "[render][tiers][rhi]") {
  wf::rhi::DeviceDesc desc;
  desc.enable_validation = true;
  auto created = wf::rhi::Device::create(desc);
  REQUIRE(created.ok());
  auto& device = *created.value();
  const auto& caps = device.capabilities();
  INFO("device=" << device.info().name
                 << " software=" << device.info().software_device
                 << " rt=" << caps.ray_tracing);

  // Auto-selection on a software device is L0 (functional).
  if (device.info().software_device) {
    REQUIRE(auto_select_tier(device.info(), caps) == QualityTier::L0);
  }

  constexpr std::uint32_t kResourceCount = 11;  // build_tier_frame_graph
  for (std::uint32_t t = 0; t < kQualityTierCount; ++t) {
    const auto tier = static_cast<QualityTier>(t);
    const auto eval = evaluate_tier(tier, caps);
    if (!eval.runnable) {
      // On lavapipe (no RT extensions) L3/L4 must be forbidden
      // by name on the rt axis — never silently approximated.
      REQUIRE(find_axis(eval, "rt")->verdict == AxisVerdict::Forbidden);
      continue;
    }
    auto graph = build_tier_frame_graph(eval.effective);
    auto compiled = graph.compile();
    REQUIRE(compiled.ok());

    std::vector<wf::rhi::ImageHandle> images(kResourceCount,
                                             wf::rhi::kInvalidHandle);
    for (std::uint32_t i = 0; i < kResourceCount; ++i) {
      wf::rhi::ImageDesc image_desc;
      image_desc.width = 8;
      image_desc.height = 8;
      image_desc.format = wf::rhi::Format::R8G8B8A8_UNORM;
      image_desc.usage = wf::rhi::ImageUsage::ColorAttachment |
                         wf::rhi::ImageUsage::Sampled |
                         wf::rhi::ImageUsage::Storage;
      auto image = device.create_image(image_desc);
      REQUIRE(image.ok());
      images[i] = image.value();
    }
    auto cmd = device.create_command_buffer();
    REQUIRE(cmd.ok());
    cmd.value()->begin();
    auto executed = graph.execute(compiled.value(), *cmd.value(), images);
    REQUIRE(executed.ok());
    cmd.value()->end();
    REQUIRE(device.submit_and_wait(*cmd.value()).ok());
    for (auto image : images) device.destroy_image(image);
  }
  REQUIRE(device.validation_error_count() == 0);
}
