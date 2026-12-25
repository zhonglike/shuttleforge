// WF-M7-001: shared interface contract freeze tests.
// Real workflow: a template manifest is parsed, validated
// against the engine's frozen contracts, serialized, and
// re-parsed; every rejection is named. No Win32-visible
// dependency (headless contract surface).

#include "catch_amalgamated.hpp"

#include <string>

#include "weftforge/framework/contract.h"

namespace fw = wf::framework;

namespace {

const char* kValidManifest = R"(# fps template
name = tidefront_like_fps
class = fps_tps
depth_tier = deep
entry_scene = scenes/harbor.wfscene
save_schema_version = 1
requires = assets>=1.0
requires = input>=1.0
requires = save>=1.0
requires = observatory_accounting>=1.0
requires = template_metadata>=1.0
)";

}  // namespace

TEST_CASE("framework contract: negotiation matrix", "[framework][m7]") {
  REQUIRE(fw::contract_compatible({1, 0}, {1, 0}));
  REQUIRE(fw::contract_compatible({1, 3}, {1, 0}));
  REQUIRE(fw::contract_compatible({1, 3}, {1, 3}));
  REQUIRE(!fw::contract_compatible({1, 0}, {1, 1}));
  REQUIRE(!fw::contract_compatible({2, 0}, {1, 0}));
  REQUIRE(!fw::contract_compatible({1, 0}, {2, 0}));
  // Major 0 is pre-freeze draft space: never compatible.
  REQUIRE(!fw::contract_compatible({0, 9}, {0, 1}));
  REQUIRE(!fw::contract_compatible({1, 0}, {0, 1}));

  auto parsed = fw::parse_contract_version("12.34");
  REQUIRE(parsed.ok());
  REQUIRE(parsed.value() == fw::ContractVersion{12, 34});
  REQUIRE(fw::to_string(parsed.value()) == "12.34");
  REQUIRE(!fw::parse_contract_version("1").ok());
  REQUIRE(!fw::parse_contract_version("1.x").ok());
  REQUIRE(!fw::parse_contract_version(".1").ok());
  REQUIRE(!fw::parse_contract_version("1.").ok());
  REQUIRE(!fw::parse_contract_version("-1.0").ok());
}

TEST_CASE("framework contract: frozen engine versions", "[framework][m7]") {
  for (std::uint32_t i = 0; i < fw::kSharedInterfaceCount; ++i) {
    const auto iface = static_cast<fw::SharedInterface>(i);
    const fw::ContractVersion version = fw::engine_contract_version(iface);
    INFO("iface=" << fw::to_string(iface));
    REQUIRE(version.major >= 1);  // frozen, not draft
    auto round_trip = fw::parse_shared_interface(fw::to_string(iface));
    REQUIRE(round_trip.ok());
    REQUIRE(round_trip.value() == iface);
  }
  REQUIRE(!fw::parse_shared_interface("networking").ok());
}

TEST_CASE("framework contract: 17 template classes round-trip",
          "[framework][m7]") {
  REQUIRE(fw::kTemplateClassCount == 17);
  for (std::uint32_t i = 0; i < fw::kTemplateClassCount; ++i) {
    const auto cls = static_cast<fw::TemplateClass>(i);
    auto round_trip = fw::parse_template_class(fw::to_string(cls));
    REQUIRE(round_trip.ok());
    REQUIRE(round_trip.value() == cls);
  }
  REQUIRE(!fw::parse_template_class("battle_royale").ok());
  REQUIRE(!fw::parse_template_class("").ok());
}

TEST_CASE("framework contract: manifest parse/validate/serialize loop",
          "[framework][m7]") {
  auto manifest = fw::parse_template_manifest(kValidManifest);
  REQUIRE(manifest.ok());
  REQUIRE(manifest.value().name == "tidefront_like_fps");
  REQUIRE(manifest.value().template_class == fw::TemplateClass::FpsTps);
  REQUIRE(manifest.value().depth_tier == fw::TemplateDepthTier::Deep);
  REQUIRE(manifest.value().entry_scene == "scenes/harbor.wfscene");
  REQUIRE(manifest.value().save_schema_version == 1);
  REQUIRE(manifest.value().requirements.size() == 5);
  REQUIRE(fw::validate_template_manifest(manifest.value()).ok());

  const std::string serialized =
      fw::serialize_template_manifest(manifest.value());
  auto reparsed = fw::parse_template_manifest(serialized);
  REQUIRE(reparsed.ok());
  REQUIRE(reparsed.value().name == manifest.value().name);
  REQUIRE(reparsed.value().template_class ==
          manifest.value().template_class);
  REQUIRE(reparsed.value().requirements.size() ==
          manifest.value().requirements.size());
  REQUIRE(fw::validate_template_manifest(reparsed.value()).ok());
}

TEST_CASE("framework contract: named rejections", "[framework][m7]") {
  auto expect_reject = [](const std::string& text, const std::string& needle) {
    auto result = fw::parse_template_manifest(text);
    REQUIRE(!result.ok());
    INFO("error=" << result.error().message);
    REQUIRE(result.error().message.find(needle) != std::string::npos);
  };
  const std::string base = kValidManifest;
  expect_reject("class = fps_tps\n", "missing required key: name");
  expect_reject(base + "name = again\n", "duplicate manifest key: 'name'");
  expect_reject(base + "requires = assets>=1.0\n",
                "duplicate requirement for assets");
  expect_reject(base + "bogus_key = 1\n", "unknown manifest key");
  expect_reject(
      "name = x\nclass = battle_royale\ndepth_tier = deep\n"
      "entry_scene = s\nsave_schema_version = 1\nrequires = assets>=1.0\n",
      "unknown template class");
  expect_reject(
      "name = x\nclass = fps_tps\ndepth_tier = deep\n"
      "entry_scene = s\nsave_schema_version = 1\n",
      "no contract requirements");
  expect_reject(
      "name = x\nclass = fps_tps\ndepth_tier = deep\n"
      "entry_scene = s\nsave_schema_version = 0\nrequires = assets>=1.0\n",
      "save_schema_version");
  expect_reject(
      "name = x\nclass = fps_tps\ndepth_tier = deep\n"
      "entry_scene = s\nsave_schema_version = 1\nrequires = assets>1.0\n",
      "requires must be");

  // Incompatible requirement parses but fails validation by name.
  auto future = fw::parse_template_manifest(
      "name = x\nclass = fps_tps\ndepth_tier = deep\n"
      "entry_scene = s\nsave_schema_version = 1\nrequires = assets>=2.0\n");
  REQUIRE(future.ok());
  auto status = fw::validate_template_manifest(future.value());
  REQUIRE(!status.ok());
  REQUIRE(status.error().code == wf::ErrorCode::DependencyMissing);
  REQUIRE(status.error().message.find("assets>=2.0") != std::string::npos);
  REQUIRE(status.error().message.find("engine provides 1.0") !=
          std::string::npos);

  // Minor-ahead requirement also rejected (provider 1.0 < 1.1).
  auto minor_ahead = fw::parse_template_manifest(
      "name = x\nclass = fps_tps\ndepth_tier = deep\n"
      "entry_scene = s\nsave_schema_version = 1\nrequires = input>=1.1\n");
  REQUIRE(minor_ahead.ok());
  REQUIRE(!fw::validate_template_manifest(minor_ahead.value()).ok());
}
