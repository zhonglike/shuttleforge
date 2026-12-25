// WF-M7 batch9: B9-03 seven design-template delivery
// verification + B9-02 carrier-gate honesty checks.
// Design templates are registry/design-layer objects:
// this proves registration, depth tiers (Q1/Q12),
// coverage reporting, and named delivery-gate rejection
// when five-loop evidence is incomplete. It does NOT
// prove playable runtime carriers for design templates
// (registered NOT VERIFIED in batch9 docs).
#include "catch_amalgamated.hpp"

#include <string>
#include <vector>

#include "weftforge/framework/template_infra.h"

using namespace wf::framework;
namespace {
RegisteredTemplate make_entry(const std::string& name, TemplateClass cls,
                              DesignTemplate design, FiveLoopEvidence loops) {
  RegisteredTemplate entry;
  entry.manifest.name = name;
  entry.manifest.template_class = cls;
  entry.manifest.depth_tier = adjudicated_depth_tier(cls);
  entry.manifest.entry_scene = "scenes/main.wfscene";
  entry.manifest.save_schema_version = 1;
  entry.manifest.requirements = {{SharedInterface::Assets, {1, 0}},
                                 {SharedInterface::TemplateMetadata, {1, 0}}};
  entry.design = design;
  entry.copy.content_hash = content_hash_hex(name + " content v1");
  entry.copy.migration_id = make_migration_id("", entry.copy.content_hash);
  entry.loops = loops;
  return entry;
}
}  // namespace

TEST_CASE("batch9 B9-03 seven design templates register with Q12 depth",
          "[framework][b9]") {
  const DesignTemplate all[7] = {
      DesignTemplate::Anime,   DesignTemplate::Modern,
      DesignTemplate::SciFi,   DesignTemplate::Military,
      DesignTemplate::Horror,  DesignTemplate::RetroPixel,
      DesignTemplate::CinematicMinimal};
  TemplateRegistry reg;
  for (int i = 0; i < 7; ++i) {
    // Round-trip name parse for every design template.
    auto parsed = parse_design_template(to_string(all[i]));
    REQUIRE(parsed.ok());
    REQUIRE(parsed.value() == all[i]);
    // Q12: anime/modern/sci-fi deep, rest standard.
    const auto expected = i < 3 ? TemplateDepthTier::Deep
                                : TemplateDepthTier::Standard;
    REQUIRE(design_template_depth(all[i]) == expected);
    std::string dup;
    auto entry = make_entry("design_" + std::to_string(i),
                            TemplateClass::Racing, all[i],
                            {true, true, true, true, true});
    REQUIRE(reg.register_template(entry, &dup).ok());
    REQUIRE(dup.empty());
    REQUIRE(reg.check_deliverable(entry.manifest.name).ok());
  }
  REQUIRE(reg.size() == 7);
  const std::string coverage = reg.coverage_text();
  for (int i = 0; i < 7; ++i) {
    REQUIRE(coverage.find(to_string(all[i])) != std::string::npos);
  }
  // Unknown design template: named rejection, no fallback.
  REQUIRE(!parse_design_template("cyberpunk").ok());
}

TEST_CASE("batch9 B9-02/B9-03 incomplete loops: named gate rejection",
          "[framework][b9]") {
  TemplateRegistry reg;
  std::string dup;
  // No-carrier shape: editable only (14/17 classes today).
  auto entry = make_entry("no_carrier", TemplateClass::GalVn,
                          DesignTemplate::Anime,
                          {false, true, false, false, false});
  REQUIRE(reg.register_template(entry, &dup).ok());
  auto gate = reg.check_deliverable("no_carrier");
  REQUIRE(!gate.ok());
  const std::string msg = gate.error().message;
  REQUIRE(msg.find("playable") != std::string::npos);
  REQUIRE(msg.find("save") != std::string::npos);
  // Unknown template name: named rejection.
  REQUIRE(!reg.check_deliverable("does_not_exist").ok());
}
