// WF-M7-001 closure evidence: each frozen shared interface
// exercised through its real engine system (not mock):
// a template manifest negotiates the contract, then the
// underlying system performs the actual workflow.
// Assets -> AssetRegistry stage/validate/cook-order.
// Input -> headless Window event injection + InputState.
// Save -> WorldInstance save_world/load_world roundtrip.
// ObservatoryAccounting -> PhysicsObservatory anomaly
//   ledger (count:event 1:1) + memory category names.
// TemplateMetadata -> all 17 classes manifest roundtrip.

#include "catch_amalgamated.hpp"

#include <string>

#include "weftforge/assets/asset_foundation.h"
#include "weftforge/core/filesystem.h"
#include "weftforge/framework/contract.h"
#include "weftforge/physics/physics_observatory.h"
#include "weftforge/platform/window.h"
#include "weftforge/world/world_instance.h"
#include "weftforge/world/world_save.h"

namespace fw = wf::framework;

namespace {
// Manifest requiring exactly one interface at the frozen
// version; validation must pass before the system is used.
fw::TemplateManifest manifest_requiring(fw::SharedInterface iface) {
  fw::TemplateManifest m;
  m.name = "integration_probe";
  m.template_class = fw::TemplateClass::Full3d;
  m.depth_tier = fw::TemplateDepthTier::Standard;
  m.entry_scene = "scenes/main.wfscene";
  m.save_schema_version = 1;
  m.requirements = {{iface, fw::engine_contract_version(iface)}};
  REQUIRE(fw::validate_template_manifest(m).ok());
  return m;
}
}  // namespace

TEST_CASE("framework integration: assets contract -> AssetRegistry workflow",
          "[framework][m7][integration]") {
  manifest_requiring(fw::SharedInterface::Assets);
  wf::assets::AssetRegistry registry;
  REQUIRE(registry.register_license("cc0", {true, false, true}).ok());
  wf::assets::AssetMetadata meta;
  meta.source_path = "probe/texture.bin";
  meta.license_id = "cc0";
  const char bytes[] = "probe-bytes";
  auto staged = registry.stage(wf::assets::AssetKind::Texture, bytes, sizeof(bytes), 1, meta);
  REQUIRE(registry.validate_and_register(staged).ok());
  REQUIRE(registry.contains(staged.id));
  REQUIRE(registry.size() == 1);
  auto order = registry.cook_order();
  REQUIRE(order.ok());
  REQUIRE(order.value().size() == 1);
  // Unknown license is a named rejection, registry unchanged.
  meta.license_id = "unknown_license";
  auto bad = registry.stage(wf::assets::AssetKind::Texture, "x", 1, 1, meta);
  REQUIRE(!registry.validate_and_register(bad).ok());
  REQUIRE(registry.size() == 1);
}

TEST_CASE("framework integration: input contract -> Window injection + InputState",
          "[framework][m7][integration]") {
  manifest_requiring(fw::SharedInterface::Input);
  wf::WindowDesc desc;
  desc.backend = wf::WindowBackend::Headless;
  desc.width = 1280;
  desc.height = 720;
  auto window = wf::create_window(desc);
  REQUIRE(window.ok());
  wf::WindowEvent key;
  key.type = wf::WindowEventType::KeyPressed;
  key.key = wf::KeyCode::Enter;
  REQUIRE(window.value()->inject_event(key));
  window.value()->poll_events();
  auto events = window.value()->drain_events();
  REQUIRE(!events.empty());
  wf::InputState input;
  for (const auto& e : events) input.apply(e);
  REQUIRE(input.key_down(wf::KeyCode::Enter));
}

TEST_CASE("framework integration: save contract -> world save/load roundtrip",
          "[framework][m7][integration]") {
  manifest_requiring(fw::SharedInterface::Save);
  auto dir = wf::fs::make_temp_directory("wf_m7_save_probe");
  REQUIRE(dir.ok());
  auto instance = wf::world::WorldInstance::create("m7_probe", 12345, 6789);
  REQUIRE(instance != nullptr);
  auto saved = wf::world::save_world(*instance, dir.value());
  REQUIRE(saved.ok());
  auto header = wf::world::read_world_save_header(dir.value());
  REQUIRE(header.ok());
  auto loaded = wf::world::load_world(dir.value());
  REQUIRE(loaded.ok());
  REQUIRE(loaded.value() != nullptr);
  // Missing save is a named error, not an empty world.
  auto empty_dir = wf::fs::make_temp_directory("wf_m7_save_empty");
  REQUIRE(empty_dir.ok());
  REQUIRE(!wf::world::load_world(empty_dir.value()).ok());
}

TEST_CASE("framework integration: observatory accounting -> anomaly ledger 1:1",
          "[framework][m7][integration]") {
  manifest_requiring(fw::SharedInterface::ObservatoryAccounting);
  wf::physics::PhysicsObservatory observatory(wf::physics::ObservatoryLevel::Full);
  REQUIRE(observatory.enabled());
  observatory.record_anomaly(wf::physics::AnomalyKind::BroadphaseCapacity, 1,
                             wf::physics::BodyId{}, wf::world::ChunkCoord{0, 0}, 0, 3);
  const auto summary = observatory.anomaly_summary();
  REQUIRE(summary.total_counts() == 3);
  REQUIRE(summary.events_emitted == 3);  // count:event 1:1 per counted unit (Q9)
  // Every memory category has a stable accounting name.
  for (std::size_t i = 0; i < wf::physics::kMemoryCategoryCount; ++i) {
    const char* name =
        wf::physics::to_string(static_cast<wf::physics::MemoryCategory>(i));
    REQUIRE(name != nullptr);
    REQUIRE(std::string(name).size() > 0);
  }
}

TEST_CASE("framework integration: template metadata -> 17 classes roundtrip",
          "[framework][m7][integration]") {
  manifest_requiring(fw::SharedInterface::TemplateMetadata);
  for (std::uint32_t i = 0; i < fw::kTemplateClassCount; ++i) {
    const auto cls = static_cast<fw::TemplateClass>(i);
    fw::TemplateManifest m;
    m.name = std::string("probe_") + fw::to_string(cls);
    m.template_class = cls;
    m.depth_tier = fw::TemplateDepthTier::Deep;
    m.entry_scene = "scenes/main.wfscene";
    m.save_schema_version = 1;
    for (std::uint32_t j = 0; j < fw::kSharedInterfaceCount; ++j) {
      const auto iface = static_cast<fw::SharedInterface>(j);
      m.requirements.push_back({iface, fw::engine_contract_version(iface)});
    }
    REQUIRE(fw::validate_template_manifest(m).ok());
    auto reparsed = fw::parse_template_manifest(fw::serialize_template_manifest(m));
    REQUIRE(reparsed.ok());
    REQUIRE(reparsed.value().template_class == cls);
    REQUIRE(reparsed.value().requirements.size() == fw::kSharedInterfaceCount);
    REQUIRE(fw::validate_template_manifest(reparsed.value()).ok());
  }
}

TEST_CASE("framework integration: manifest named rejections matrix",
          "[framework][m7][integration]") {
  const std::string base =
      "name = probe\nclass = fps_tps\ndepth_tier = deep\n"
      "entry_scene = scenes/main.wfscene\nsave_schema_version = 1\n"
      "requires = assets>=1.0\n";
  REQUIRE(fw::parse_template_manifest(base).ok());
  // Missing field.
  REQUIRE(!fw::parse_template_manifest(
      "class = fps_tps\ndepth_tier = deep\nentry_scene = s\n"
      "save_schema_version = 1\nrequires = assets>=1.0\n").ok());
  // Unknown key.
  REQUIRE(!fw::parse_template_manifest(base + "bogus_key = 1\n").ok());
  // Duplicate key.
  REQUIRE(!fw::parse_template_manifest(base + "name = other\n").ok());
  // Duplicate interface requirement.
  REQUIRE(!fw::parse_template_manifest(base + "requires = assets>=1.0\n").ok());
  // Unknown class / tier / interface.
  REQUIRE(!fw::parse_template_manifest(
      "name = p\nclass = nope\ndepth_tier = deep\nentry_scene = s\n"
      "save_schema_version = 1\nrequires = assets>=1.0\n").ok());
  REQUIRE(!fw::parse_template_manifest(base + "requires = nope>=1.0\n").ok());
  // No requirements: named rejection (parse or validation).
  auto no_req = fw::parse_template_manifest(
      "name = p\nclass = fps_tps\ndepth_tier = deep\nentry_scene = s\n"
      "save_schema_version = 1\n");
  REQUIRE((!no_req.ok() || !fw::validate_template_manifest(no_req.value()).ok()));
  // Version incompatibility: future major and draft major 0.
  auto future = fw::parse_template_manifest(base + "requires = input>=2.0\n");
  REQUIRE(future.ok());
  auto future_status = fw::validate_template_manifest(future.value());
  REQUIRE(!future_status.ok());
  REQUIRE(future_status.error().message.find("input") != std::string::npos);
  auto draft = fw::parse_template_manifest(base + "requires = input>=0.9\n");
  REQUIRE(draft.ok());
  REQUIRE(!fw::validate_template_manifest(draft.value()).ok());
}
