#pragma once

// WEFTFORGE framework: M7 shared interface contract freeze
// (WF-M7-001, admitted WF-M6-BATCH9-REVIEW-001).
//
// The five shared interfaces every M7 line (base five lines,
// UI STUDIO, 17 template classes, lease, game map) builds on
// are frozen here as versioned contracts with explicit
// negotiation: a consumer declares the minimum contract
// version it requires per interface; a provider registers the
// version it implements; compatibility is same-major and
// provider-minor >= required-minor. Incompatibility is a
// named rejection, never a silent downgrade.
//
// Template metadata is the sixth surface: a template declares
// its class (17 classes), depth tier, entry scene, save
// schema version, and per-interface contract requirements in
// a manifest; the registry validates the manifest against
// the frozen contracts before any template work starts.
//
// Caliber note: admission-package design calibers Q1-Q14 are
// NOT ADJUDICATED (WF-M6-BATCH9-REVIEW-001; one-page table
// docs/design/M7_Q11_Q14_DECISIONS.md). Fields that depend
// on them (depth tier semantics Q1, prefab organization Q11)
// are extensible enums/strings here, not irreversible
// defaults; changing their semantics after adjudication is a
// minor contract revision, not a breaking change.

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::framework {

struct ContractVersion {
  std::uint32_t major = 0;
  std::uint32_t minor = 0;
};

inline bool operator==(ContractVersion a, ContractVersion b) {
  return a.major == b.major && a.minor == b.minor;
}

// Compatible iff same major and provider minor covers the
// required minor. Major 0 is the pre-freeze draft space and
// is never compatible (named rejection, not a match).
bool contract_compatible(ContractVersion provider, ContractVersion required);

Result<ContractVersion> parse_contract_version(const std::string& text);
std::string to_string(ContractVersion version);

enum class SharedInterface : std::uint32_t {
  Assets = 0,               // asset registry / cook / dependency closure
  Input = 1,                // input snapshot + event queue + injection
  Save = 2,                 // formal persistence path (WFPH/world save)
  ObservatoryAccounting = 3,  // observatory ledger categories + budgets
  TemplateMetadata = 4,     // template manifest schema itself
};
inline constexpr std::uint32_t kSharedInterfaceCount = 5;

const char* to_string(SharedInterface iface);
Result<SharedInterface> parse_shared_interface(const std::string& text);

// Frozen contract versions implemented by this engine build.
// Bumping a major is a breaking contract change and requires
// adjudication; minor bumps are additive.
inline constexpr ContractVersion kAssetsContract{1, 0};
inline constexpr ContractVersion kInputContract{1, 0};
inline constexpr ContractVersion kSaveContract{1, 0};
inline constexpr ContractVersion kObservatoryAccountingContract{1, 0};
inline constexpr ContractVersion kTemplateMetadataContract{1, 0};

ContractVersion engine_contract_version(SharedInterface iface);

// The 17 M7 template classes (admission package section 1).
// Names are the manifest spellings; renaming a class is a
// TemplateMetadata major change.
enum class TemplateClass : std::uint32_t {
  GalVn = 0,
  FpsTps = 1,
  Arpg = 2,
  RtsTd = 3,
  Racing = 4,
  SurvivalHorror = 5,
  StealthPuzzle = 6,
  MmorpgOpenWorldRpg = 7,
  SimulationCityBuilder = 8,
  SandboxVoxel = 9,
  CardTurnBasedTactical = 10,
  SportsFlightDrone = 11,
  Platformer2d = 12,
  TopDown2d = 13,
  TwoPointFiveD = 14,
  Full3d = 15,
  Hybrid2d3d = 16,
};
inline constexpr std::uint32_t kTemplateClassCount = 17;

const char* to_string(TemplateClass cls);
Result<TemplateClass> parse_template_class(const std::string& text);

// Depth tier (Q1 NOT ADJUDICATED: extensible, semantics
// pending ruling; tier never exempts the five-loop gate).
enum class TemplateDepthTier : std::uint32_t {
  Deep = 0,
  Standard = 1,
  Basic = 2,
};

const char* to_string(TemplateDepthTier tier);
Result<TemplateDepthTier> parse_template_depth_tier(const std::string& text);

struct ContractRequirement {
  SharedInterface iface = SharedInterface::Assets;
  ContractVersion minimum{};
};

struct TemplateManifest {
  std::string name;
  TemplateClass template_class = TemplateClass::Full3d;
  TemplateDepthTier depth_tier = TemplateDepthTier::Standard;
  std::string entry_scene;
  std::uint32_t save_schema_version = 0;
  std::vector<ContractRequirement> requirements;
};

// Manifest text format (key = value, # comments):
//   name = my_template
//   class = fps_tps
//   depth_tier = deep
//   entry_scene = scenes/main.wfscene
//   save_schema_version = 1
//   requires = assets>=1.0        (repeatable, one per interface)
// Unknown keys, duplicate keys (except requires), duplicate
// interface requirements, unknown class/tier/interface, and
// missing required fields are named ParseError rejections.
Result<TemplateManifest> parse_template_manifest(const std::string& text);
std::string serialize_template_manifest(const TemplateManifest& manifest);

// Validates a manifest against the engine's frozen contracts.
// Every requirement must be compatible; a manifest with no
// requirements is rejected (a template must declare what it
// builds on). Returns the first named incompatibility.
Status validate_template_manifest(const TemplateManifest& manifest);

}  // namespace wf::framework
