// Seventy-second cut B group: editor step 22 data
// layers -- ADNL character panel data (perception /
// action / memory entries with timestamps, category
// filtering and caps, checkpoint / memory never
// public, memory pinned to the private agent scope,
// Mock / real-brain provenance that cannot be
// relabelled, personalised training always refused,
// connected=false), character asset panel data
// (generic character assets, VRM manifest version /
// bone / material / polygon / licence validation,
// public profile carries no physical location,
// private likeness file never public,
// imported=false), behaviour tree panel data
// (selector / sequence / decorator / leaf child
// constraints, blackboard key type checks, shared
// child / cycle / unreachable detection,
// executed=false). Each panel serialises
// deterministically and deserialises strictly and
// transactionally. Own main, single TU, header-only.
// Real-window GUI / real-brain connection / real
// VRM import / real behaviour execution
// NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party -O0
//   -Wall -Wextra tests/test_editor72.cpp
//   -o ~/.cache/wf72/t72editor
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_adnl72.h"
#include "weftforge/editor/editor_behaviortree72.h"
#include "weftforge/editor/editor_character72.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}
std::string replaced(std::string text, const std::string& from,
                     const std::string& to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, from.size(), to);
  return text;
}
const float kNan = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

// ---- ADNL character panel ----------------------------------
namespace adnl = wf::editor::adnl72;

adnl::PanelEntry make_entry(const char* id,
                            adnl::EntryCategory category,
                            std::int64_t at) {
  adnl::PanelEntry entry;
  entry.entry_id = id;
  entry.category = category;
  entry.timestamp_ms = at;
  entry.label = "authored_label";
  entry.confidence = 0.5f;
  entry.payload_bytes = 32;
  entry.visibility = adnl::ViewerScope::PrivateAgent;
  entry.provenance = adnl::Provenance::Mock;
  return entry;
}

void test_adnl_defaults_and_red_lines() {
  check(!adnl::kRealWindowVerified &&
            !adnl::kRealBrainConnectionVerified,
        "adnl caliber flags false");
  const adnl::AdnlPanel panel = adnl::default_panel();
  check(adnl::validate_panel(panel).empty(),
        "default adnl panel valid");
  check(!panel.connected && !panel.checkpoint_public &&
            !panel.memory_public &&
            !panel.personalized_training,
        "default red-line fields false");
  check(panel.provenance == adnl::Provenance::Mock,
        "default provenance mock");
  const adnl::AdnlReport report = adnl::report_panel(panel);
  check(report.ok() && !report.connected &&
            !report.checkpoint_public && !report.memory_public,
        "adnl report plain caliber");
  check(report.entry_count == 4 &&
            report.perception_count == 2 &&
            report.action_count == 1 && report.memory_count == 1,
        "adnl report category counts");
  check(report.earliest_ms == 1000 && report.latest_ms == 4000,
        "adnl report time span");
  check(contains(adnl::describe_panel(panel), "connected=false") &&
            contains(adnl::describe_panel(panel),
                     "memory_public=false") &&
            contains(adnl::describe_panel(panel),
                     "provenance=mock") &&
            contains(adnl::describe_panel(panel), "NOT_VERIFIED"),
        "adnl describe plain caliber");
  check(contains(adnl::connect_to_brain(panel),
                 "AdnlConnectRefused") &&
            contains(adnl::connect_to_brain(panel),
                     "connected=false"),
        "connect refused named");
  check(contains(adnl::export_data(panel,
                                   adnl::ExportPayload::Checkpoint,
                                   adnl::ViewerScope::Public),
                 "AdnlCheckpointMemoryNeverPublic"),
        "checkpoint public export refused red line");
  check(contains(adnl::export_data(panel,
                                   adnl::ExportPayload::Memory,
                                   adnl::ViewerScope::Research),
                 "AdnlCheckpointMemoryNeverPublic"),
        "memory research export refused red line");
  check(contains(adnl::export_data(panel,
                                   adnl::ExportPayload::Memory,
                                   adnl::ViewerScope::Public),
                 "exported=false"),
        "memory public export not exported");
  check(contains(adnl::export_data(panel,
                                   adnl::ExportPayload::Memory,
                                   adnl::ViewerScope::PrivateAgent),
                 "AdnlExportRefused"),
        "memory private export still data layer refused");
  check(contains(
            adnl::export_data(
                panel, adnl::ExportPayload::PerceptionSummary,
                adnl::ViewerScope::Public),
            "AdnlExportRefused"),
        "summary public export data layer refused");
  check(contains(adnl::request_personalized_training(panel),
                 "AdnlPersonalizedTrainingRefused") &&
            contains(adnl::request_personalized_training(panel),
                     "trained=false"),
        "personalized training refused named");
  adnl::AdnlPanel real_brain;
  real_brain.provenance = adnl::Provenance::RealBrain;
  check(adnl::validate_panel(real_brain).empty() &&
            adnl::report_panel(real_brain).entry_count == 0,
        "empty real brain panel valid distinct provenance");
  check(contains(adnl::request_personalized_training(real_brain),
                 "AdnlPersonalizedTrainingRefused"),
        "personalized training refused for real brain too");
  check(contains(adnl::export_data(real_brain,
                                   adnl::ExportPayload::Checkpoint,
                                   adnl::ViewerScope::Research),
                 "AdnlCheckpointMemoryNeverPublic"),
        "checkpoint research refused for real brain too");
}

void test_adnl_query_filter() {
  adnl::AdnlPanel panel = adnl::default_panel();
  const adnl::QueryResult all =
      adnl::query_entries(panel, adnl::ViewerScope::PrivateAgent);
  check(all.ok() && all.entries.size() == 4 &&
            all.memory_redacted == 0 && !all.connected,
        "private agent query sees all entries");
  const adnl::QueryResult local =
      adnl::query_entries(panel, adnl::ViewerScope::LocalOperator);
  check(local.ok() && local.entries.size() == 3 &&
            local.memory_redacted == 1,
        "local operator query redacts memory");
  check(contains(adnl::query_entries(panel,
                                     adnl::ViewerScope::Public)
                     .error,
                 "AdnlMemoryQueryRefused"),
        "public memory query refused named");
  check(contains(adnl::query_entries(panel,
                                     adnl::ViewerScope::Research)
                     .error,
                 "AdnlMemoryQueryRefused"),
        "research memory query refused named");
  adnl::EntryFilter filter;
  filter.show_memory = false;
  check(adnl::set_filter(&panel, filter).empty(),
        "hide memory filter accepted");
  const adnl::QueryResult pub =
      adnl::query_entries(panel, adnl::ViewerScope::Public);
  check(pub.ok() && pub.entries.size() == 3,
        "public query without memory allowed counts only");
  filter.show_action = false;
  filter.show_perception = true;
  check(adnl::set_filter(&panel, filter).empty() &&
            adnl::query_entries(panel,
                                adnl::ViewerScope::PrivateAgent)
                    .entries.size() == 2,
        "perception only filter");
  filter = adnl::EntryFilter{};
  filter.since_ms = 2000;
  filter.has_until = true;
  filter.until_ms = 3000;
  check(adnl::set_filter(&panel, filter).empty() &&
            adnl::query_entries(panel,
                                adnl::ViewerScope::PrivateAgent)
                    .entries.size() == 2,
        "time window filter inclusive");
  filter = adnl::EntryFilter{};
  filter.max_visible = 1;
  check(adnl::set_filter(&panel, filter).empty(),
        "visible cap filter accepted");
  const adnl::QueryResult capped =
      adnl::query_entries(panel, adnl::ViewerScope::PrivateAgent);
  check(capped.entries.size() == 1 &&
            capped.matched_before_cap == 4,
        "visible cap keeps matched count");
  const adnl::AdnlPanel before = panel;
  adnl::EntryFilter bad;
  bad.show_perception = false;
  bad.show_action = false;
  bad.show_memory = false;
  check(contains(adnl::set_filter(&panel, bad),
                 "AdnlFilterShowsNothing") &&
            panel == before,
        "filter shows nothing refused transactional");
  bad = adnl::EntryFilter{};
  bad.since_ms = 5000;
  bad.has_until = true;
  bad.until_ms = 4000;
  check(contains(adnl::set_filter(&panel, bad),
                 "AdnlFilterWindowInverted") &&
            panel == before,
        "filter window inverted refused transactional");
  bad = adnl::EntryFilter{};
  bad.until_ms = 4000;
  check(contains(adnl::set_filter(&panel, bad),
                 "AdnlFilterUntilWithoutWindow"),
        "filter until without window refused");
  bad = adnl::EntryFilter{};
  bad.max_visible = 0;
  check(contains(adnl::set_filter(&panel, bad),
                 "AdnlFilterMaxVisibleOutOfRange"),
        "filter max visible zero refused");
  bad = adnl::EntryFilter{};
  bad.since_ms = -1;
  check(contains(adnl::set_filter(&panel, bad),
                 "AdnlFilterSinceOutOfRange"),
        "filter since negative refused");
}

void test_adnl_edits_and_validation() {
  adnl::AdnlPanel panel = adnl::default_panel();
  check(adnl::add_entry(&panel, make_entry("e002b",
                                           adnl::EntryCategory::Action,
                                           2500))
                .empty() &&
            panel.entries[2].entry_id == "e002b",
        "add entry sorted by timestamp");
  check(adnl::remove_entry(&panel, "e002b").empty() &&
            panel.entries.size() == 4,
        "remove entry");
  check(contains(adnl::remove_entry(&panel, "e002b"),
                 "AdnlEntryNotFound"),
        "remove missing entry refused");
  check(contains(adnl::add_entry(&panel,
                                 make_entry("e001",
                                            adnl::EntryCategory::Action,
                                            5000)),
                 "AdnlEntryIdDuplicate"),
        "duplicate entry id refused");
  const adnl::AdnlPanel before = panel;
  adnl::PanelEntry entry =
      make_entry("e100", adnl::EntryCategory::Memory, 5000);
  entry.visibility = adnl::ViewerScope::Public;
  check(contains(adnl::add_entry(&panel, entry),
                 "AdnlMemoryVisibilityRefused") &&
            panel == before,
        "memory public visibility refused transactional");
  entry.visibility = adnl::ViewerScope::LocalOperator;
  check(contains(adnl::add_entry(&panel, entry),
                 "AdnlMemoryVisibilityRefused"),
        "memory local operator visibility refused");
  entry = make_entry("e100", adnl::EntryCategory::Perception, 5000);
  entry.visibility = adnl::ViewerScope::Research;
  check(contains(adnl::add_entry(&panel, entry),
                 "AdnlEntryPublicVisibilityRefused") &&
            panel == before,
        "perception research visibility refused transactional");
  entry = make_entry("e100", adnl::EntryCategory::Memory, 5000);
  entry.content_included = true;
  check(contains(adnl::add_entry(&panel, entry),
                 "AdnlEntryContentRefused"),
        "entry content refused stored false");
  entry = make_entry("e100", adnl::EntryCategory::Action, 5000);
  entry.provenance = adnl::Provenance::RealBrain;
  check(contains(adnl::add_entry(&panel, entry),
                 "AdnlEntryProvenanceMismatch") &&
            panel == before,
        "mock panel real brain entry refused transactional");
  entry.provenance = adnl::Provenance::ImportedOrgan;
  check(contains(adnl::add_entry(&panel, entry),
                 "AdnlEntryProvenanceMismatch"),
        "mock panel imported organ entry refused");
  entry = make_entry("e100", adnl::EntryCategory::Action, 5000);
  entry.confidence = kNan;
  check(contains(adnl::add_entry(&panel, entry),
                 "AdnlEntryConfidenceOutOfRange"),
        "confidence nan refused");
  entry.confidence = kInf;
  check(contains(adnl::add_entry(&panel, entry),
                 "AdnlEntryConfidenceOutOfRange"),
        "confidence inf refused");
  entry.confidence = 1.5f;
  check(contains(adnl::add_entry(&panel, entry),
                 "AdnlEntryConfidenceOutOfRange"),
        "confidence over one refused");
  entry = make_entry("e100", adnl::EntryCategory::Action, -5);
  check(contains(adnl::add_entry(&panel, entry),
                 "AdnlEntryTimestampOutOfRange"),
        "timestamp negative refused");
  entry = make_entry("e100", adnl::EntryCategory::Action, 5000);
  entry.label = "Not An Id";
  check(contains(adnl::add_entry(&panel, entry),
                 "AdnlEntryLabelInvalid"),
        "label not id refused");
  entry = make_entry("e100", adnl::EntryCategory::Action, 5000);
  entry.payload_bytes = -1;
  check(contains(adnl::add_entry(&panel, entry),
                 "AdnlEntryPayloadBytesOutOfRange"),
        "payload bytes negative refused");
  check(contains(adnl::set_max_per_category(&panel, 1),
                 "AdnlCategoryCountOverLimit") &&
            panel == before,
        "cap below current count refused transactional");
  check(adnl::set_max_per_category(&panel, 2).empty(),
        "cap at current count accepted");
  check(contains(adnl::add_entry(&panel,
                                 make_entry("e100",
                                            adnl::EntryCategory::Perception,
                                            5000)),
                 "AdnlCategoryCountOverLimit"),
        "category cap enforced on add");
  check(adnl::set_max_per_category(&panel, 256).empty(),
        "cap restored");
  check(adnl::set_provenance(&panel, adnl::Provenance::Mock)
            .empty(),
        "same provenance accepted");
  check(contains(adnl::set_provenance(&panel,
                                      adnl::Provenance::RealBrain),
                 "AdnlProvenanceRelabelRefused") &&
            panel.provenance == adnl::Provenance::Mock,
        "mock to real brain relabel refused");
  adnl::AdnlPanel tampered = panel;
  tampered.connected = true;
  check(contains(adnl::validate_panel(tampered),
                 "AdnlConnectedInDataLayer"),
        "connected true refused");
  tampered = panel;
  tampered.memory_public = true;
  check(contains(adnl::validate_panel(tampered),
                 "AdnlMemoryPublicRefused"),
        "memory public true refused");
  tampered = panel;
  tampered.checkpoint_public = true;
  check(contains(adnl::validate_panel(tampered),
                 "AdnlCheckpointPublicRefused"),
        "checkpoint public true refused");
  tampered = panel;
  tampered.personalized_training = true;
  check(contains(adnl::validate_panel(tampered),
                 "AdnlPersonalizedTrainingRefused"),
        "personalized training true refused");
}

void test_adnl_serialize() {
  const adnl::AdnlPanel panel = adnl::default_panel();
  const adnl::SerializeResult first = adnl::serialize_panel(panel);
  const adnl::SerializeResult second =
      adnl::serialize_panel(panel);
  check(first.ok() && !first.connected && !first.exported,
        "adnl serialize plain caliber");
  check(first.text == second.text, "adnl serialize deterministic");
  adnl::AdnlPanel target;
  check(adnl::deserialize_panel(first.text, &target).empty() &&
            target == panel,
        "adnl round trip equal");
  check(contains(adnl::deserialize_panel(
                     replaced(first.text, "connected=false",
                              "connected=true"),
                     &target),
                 "connected_not_false") &&
            target == panel,
        "adnl connected tamper refused transactional");
  check(contains(adnl::deserialize_panel(
                     replaced(first.text, "memory_public=false",
                              "memory_public=true"),
                     &target),
                 "memory_public_not_false") &&
            target == panel,
        "adnl memory public tamper refused transactional");
  check(contains(adnl::deserialize_panel(
                     replaced(first.text,
                              "checkpoint_public=false",
                              "checkpoint_public=true"),
                     &target),
                 "checkpoint_public_not_false"),
        "adnl checkpoint public tamper refused");
  check(contains(adnl::deserialize_panel(
                     replaced(first.text,
                              "personalized_training=false",
                              "personalized_training=true"),
                     &target),
                 "personalized_training_not_false"),
        "adnl personalized training tamper refused");
  check(contains(adnl::deserialize_panel(
                     replaced(first.text, "provenance=mock",
                              "provenance=real_brain"),
                     &target),
                 "AdnlEntryProvenanceMismatch") &&
            target == panel,
        "adnl provenance tamper refused transactional");
  check(contains(adnl::deserialize_panel(
                     replaced(first.text,
                              "visibility=private_agent",
                              "visibility=public"),
                     &target),
                 "AdnlEntryPublicVisibilityRefused"),
        "adnl visibility tamper refused");
  check(contains(adnl::deserialize_panel(first.text + "extra\n",
                                         &target),
                 "trailing_lines") &&
            target == panel,
        "adnl trailing lines refused transactional");
  check(contains(adnl::deserialize_panel("nope\n", &target),
                 "reason=header"),
        "adnl bad header refused");
}

// ---- Character asset panel ---------------------------------
namespace chr = wf::editor::character72;

chr::CharacterAsset make_asset(const char* id) {
  chr::CharacterAsset asset;
  asset.asset_id = id;
  asset.profile.display_name_id = "some_character";
  asset.profile.role_id = "supporting";
  asset.terms.license = chr::AssetLicense::PrivateOnly;
  asset.terms.author_id = "local_author";
  return asset;
}

void test_character_defaults_and_caliber() {
  check(!chr::kRealWindowVerified &&
            !chr::kRealVrmImportVerified,
        "character caliber flags false");
  const chr::CharacterPanel panel = chr::default_panel();
  check(chr::validate_panel(panel).empty(),
        "default character panel valid");
  check(!panel.imported && !panel.files_public,
        "default imported files public false");
  const chr::CharacterReport report = chr::report_panel(panel);
  check(report.ok() && !report.imported && !report.files_public,
        "character report plain caliber");
  check(report.asset_count == 2 &&
            report.private_likeness_count == 1 &&
            report.public_distribution_count == 1,
        "character report counts");
  check(report.total_polygon_count == 45086 &&
            report.max_bone_count == 123,
        "character report geometry totals");
  check(contains(chr::describe_panel(panel), "imported=false") &&
            contains(chr::describe_panel(panel),
                     "files_public=false") &&
            contains(chr::describe_panel(panel), "NOT_VERIFIED"),
        "character describe plain caliber");
  const chr::CharacterAsset* lead =
      panel.find_asset("character_lead");
  check(lead != nullptr && lead->private_likeness &&
            !lead->imported && !lead->file_public,
        "private likeness asset plain caliber");
  check(contains(chr::import_vrm(panel, *lead),
                 "CharacterImportRefused") &&
            contains(chr::import_vrm(panel, *lead),
                     "imported=false"),
        "import refused named not imported");
  chr::CharacterAsset bad = make_asset("character_bad");
  bad.vrm.bone_count = 3;
  check(contains(chr::import_vrm(panel, bad),
                 "CharacterBoneCountOutOfRange"),
        "import bad manifest refused for own reason");
  check(contains(chr::export_public_file(panel, "character_lead"),
                 "CharacterPrivateLikenessFileNeverPublic"),
        "private likeness file never public");
  check(contains(chr::export_public_file(panel, "character_extra"),
                 "CharacterExportRefused") &&
            contains(chr::export_public_file(panel,
                                             "character_extra"),
                     "exported=false"),
        "licensed public export still data layer refused");
  check(contains(chr::export_public_file(panel, "character_ghost"),
                 "CharacterAssetNotFound"),
        "export missing asset refused");
}

void test_character_vrm_validation() {
  chr::CharacterPanel panel = chr::default_panel();
  const chr::CharacterPanel before = panel;
  chr::CharacterAsset asset = make_asset("character_new");
  asset.vrm.version_major = 2;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterVrmVersionUnsupported") &&
            panel == before,
        "vrm version 2 refused transactional");
  asset = make_asset("character_new");
  asset.vrm.version_minor = 1;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterVrmVersionUnsupported"),
        "vrm version 1.1 refused");
  asset = make_asset("character_new");
  asset.vrm.bone_count = 14;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterBoneCountOutOfRange"),
        "bone count below humanoid minimum refused");
  asset.vrm.bone_count = 513;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterBoneCountOutOfRange"),
        "bone count over limit refused");
  asset = make_asset("character_new");
  asset.vrm.material_count = 0;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterMaterialCountOutOfRange"),
        "material count zero refused");
  asset = make_asset("character_new");
  asset.vrm.texture_count = 257;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterTextureCountOutOfRange"),
        "texture count over limit refused");
  asset = make_asset("character_new");
  asset.vrm.polygon_count = 0;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterPolygonCountOutOfRange"),
        "polygon count zero refused");
  asset = make_asset("character_new");
  asset.vrm.vertex_count = 2;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterVertexCountOutOfRange"),
        "vertex count below triangle refused");
  asset = make_asset("character_new");
  asset.vrm.polygon_count = 90000;
  asset.vrm.vertex_count = 20000;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterPolygonVertexContradiction"),
        "polygon vertex contradiction refused");
  asset = make_asset("character_new");
  asset.vrm.file_bytes = 0;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterFileBytesOutOfRange"),
        "file bytes zero refused");
  asset = make_asset("character_new");
  asset.vrm.sha256_hex = "ABCDEF";
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterChecksumInvalid"),
        "checksum short uppercase refused");
  asset.vrm.sha256_hex = std::string(64, 'a');
  check(chr::add_asset(&panel, asset).empty(),
        "checksum 64 lower hex accepted");
  check(chr::remove_asset(&panel, "character_new").empty() &&
            panel == before,
        "remove asset restores panel");
  check(contains(chr::remove_asset(&panel, "character_new"),
                 "CharacterAssetNotFound"),
        "remove missing asset refused");
  check(contains(chr::add_asset(&panel,
                                make_asset("character_lead")),
                 "CharacterAssetIdDuplicate"),
        "duplicate asset id refused");
  asset = make_asset("character_new");
  asset.height_cm = 49;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterHeightOutOfRange"),
        "height below range refused");
  asset.height_cm = 251;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterHeightOutOfRange"),
        "height over range refused");
  asset = make_asset("character_new");
  asset.imported = true;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterImportedInDataLayer"),
        "asset imported true refused");
  asset = make_asset("character_new");
  asset.file_public = true;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterFilePublicRefused"),
        "asset file public true refused");
}

void test_character_license_and_profile() {
  chr::CharacterPanel panel = chr::default_panel();
  const chr::CharacterPanel before = panel;
  chr::CharacterAsset asset = make_asset("character_new");
  asset.terms.license = chr::AssetLicense::Unknown;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterLicenseUnknownRefused") &&
            panel == before,
        "unknown license refused transactional");
  asset = make_asset("character_new");
  asset.terms.license = chr::AssetLicense::Custom;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterCustomLicenseIdMissing"),
        "custom license without id refused");
  asset.terms.license_id = "studio_terms_v1";
  check(chr::add_asset(&panel, asset).empty(),
        "custom license with id accepted");
  check(chr::remove_asset(&panel, "character_new").empty(),
        "custom license asset removed");
  asset = make_asset("character_new");
  asset.terms.license = chr::AssetLicense::CcBy;
  asset.terms.license_id = "studio_terms_v1";
  asset.terms.attribution_required = true;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterLicenseIdWithoutCustom"),
        "license id without custom refused");
  asset = make_asset("character_new");
  asset.terms.commercial_use = true;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterPrivateOnlyTermsContradiction"),
        "private only commercial refused");
  asset = make_asset("character_new");
  asset.terms.license = chr::AssetLicense::CcBy;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterAttributionMissing"),
        "cc by without attribution refused");
  asset = make_asset("character_new");
  asset.terms.license = chr::AssetLicense::Cc0;
  asset.terms.attribution_required = true;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterCc0AttributionContradiction"),
        "cc0 with attribution refused");
  asset = make_asset("character_new");
  asset.terms.license = chr::AssetLicense::CcBy;
  asset.terms.attribution_required = true;
  asset.terms.public_distribution = true;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterPublicWithoutRedistribution"),
        "public without redistribution refused");
  asset.terms.redistribution = true;
  asset.private_likeness = true;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterPrivateLikenessPublicRefused") &&
            panel == before,
        "private likeness public refused transactional");
  asset.terms.public_distribution = false;
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterPrivateLikenessRedistributionRefused"),
        "private likeness redistribution refused");
  asset = make_asset("character_new");
  asset.profile.location_id = "some_city";
  const std::string err = chr::add_asset(&panel, asset);
  check(contains(err, "CharacterPublicLocationRefused") &&
            !contains(err, "some_city") && panel == before,
        "public location refused not stored not echoed");
  asset = make_asset("character_new");
  asset.profile.display_name_id = "Not An Id";
  check(contains(chr::add_asset(&panel, asset),
                 "CharacterDisplayNameInvalid"),
        "display name not id refused");
  chr::PublicProfile profile;
  profile.display_name_id = "lead_character";
  profile.role_id = "protagonist";
  profile.location_id = "some_city";
  check(contains(chr::set_profile(&panel, "character_lead",
                                  profile),
                 "CharacterPublicLocationRefused") &&
            panel == before,
        "set profile location refused transactional");
  chr::LicenseTerms terms;
  terms.license = chr::AssetLicense::Unknown;
  terms.author_id = "local_author";
  check(contains(chr::set_terms(&panel, "character_lead", terms),
                 "CharacterLicenseUnknownRefused") &&
            panel == before,
        "set terms unknown license refused transactional");
  check(contains(chr::set_profile(&panel, "character_ghost",
                                  chr::PublicProfile{}),
                 "CharacterAssetNotFound"),
        "set profile missing asset refused");
  chr::CharacterPanel tampered = panel;
  tampered.imported = true;
  check(contains(chr::validate_panel(tampered),
                 "CharacterImportedInDataLayer"),
        "panel imported true refused");
  tampered = panel;
  tampered.files_public = true;
  check(contains(chr::validate_panel(tampered),
                 "CharacterFilesPublicRefused"),
        "panel files public true refused");
  chr::CharacterPanel with_private = panel;
  check(chr::add_asset(&with_private,
                       make_asset("character_private"))
            .empty() &&
            contains(chr::export_public_file(with_private,
                                             "character_private"),
                     "CharacterPublicExportNotLicensed"),
        "private only export not licensed");
}

void test_character_serialize() {
  const chr::CharacterPanel panel = chr::default_panel();
  const chr::SerializeResult first = chr::serialize_panel(panel);
  const chr::SerializeResult second = chr::serialize_panel(panel);
  check(first.ok() && !first.imported && !first.files_public,
        "character serialize plain caliber");
  check(first.text == second.text,
        "character serialize deterministic");
  chr::CharacterPanel target;
  check(chr::deserialize_panel(first.text, &target).empty() &&
            target == panel,
        "character round trip equal");
  check(contains(chr::deserialize_panel(
                     replaced(first.text, "imported=false",
                              "imported=true"),
                     &target),
                 "imported_not_false") &&
            target == panel,
        "character imported tamper refused transactional");
  check(contains(chr::deserialize_panel(
                     replaced(first.text, "files_public=false",
                              "files_public=true"),
                     &target),
                 "files_public_not_false"),
        "character files public tamper refused");
  const std::string location_err = chr::deserialize_panel(
      replaced(first.text, "location_id=~",
               "location_id=somewhere"),
      &target);
  check(contains(location_err, "CharacterPublicLocationRefused") &&
            !contains(location_err, "somewhere") &&
            target == panel,
        "character location tamper refused not echoed");
  check(contains(chr::deserialize_panel(
                     replaced(first.text, "license=cc_by",
                              "license=unknown"),
                     &target),
                 "CharacterLicenseUnknownRefused"),
        "character license tamper refused");
  check(contains(chr::deserialize_panel(
                     replaced(first.text, "bone_count=123",
                              "bone_count=3"),
                     &target),
                 "CharacterBoneCountOutOfRange"),
        "character bone tamper refused");
  check(contains(chr::deserialize_panel(first.text + "extra\n",
                                        &target),
                 "trailing_lines") &&
            target == panel,
        "character trailing lines refused transactional");
  check(contains(chr::deserialize_panel("nope\n", &target),
                 "reason=header"),
        "character bad header refused");
}

// ---- Behaviour tree panel ----------------------------------
namespace bt = wf::editor::behaviortree72;

bt::TreeNode make_leaf(const char* id) {
  bt::TreeNode node;
  node.node_id = id;
  node.type = bt::NodeType::Leaf;
  node.leaf_kind = bt::LeafKind::Action;
  node.leaf_ref = "some_action";
  return node;
}

void test_bt_defaults_and_caliber() {
  check(!bt::kRealWindowVerified && !bt::kRealExecutionVerified,
        "bt caliber flags false");
  const bt::BehaviorTreePanel panel = bt::default_panel();
  check(bt::validate_panel(panel).empty(),
        "default bt panel strictly valid");
  check(!panel.executed, "default executed false");
  const bt::BehaviorTreeReport report = bt::report_panel(panel);
  check(report.ok() && !report.executed,
        "bt report plain caliber");
  check(report.node_count == 8 && report.selector_count == 1 &&
            report.sequence_count == 2 &&
            report.decorator_count == 1 && report.leaf_count == 4,
        "bt report node type counts");
  check(report.blackboard_key_count == 6 &&
            report.max_depth == 4,
        "bt report blackboard and depth");
  std::string preorder;
  for (const std::string& id : report.preorder)
    preorder += id + ",";
  check(preorder ==
            "root_sel,seq_combat,cond_has_target,dec_cooldown,"
            "act_attack,seq_fallback,act_move_home,act_patrol,",
        "bt preorder deterministic authored order");
  check(contains(bt::describe_panel(panel), "executed=false") &&
            contains(bt::describe_panel(panel), "NOT_VERIFIED"),
        "bt describe plain caliber");
  check(contains(bt::execute_tree(panel),
                 "BehaviorTreeExecuteRefused") &&
            contains(bt::execute_tree(panel), "executed=false"),
        "execute refused named");
  check(contains(bt::tick_node(panel, "act_patrol"),
                 "BehaviorTreeTickRefused"),
        "tick refused named");
  check(contains(bt::tick_node(panel, "node_ghost"),
                 "BehaviorTreeNodeNotFound"),
        "tick missing node refused");
  bt::BehaviorTreePanel tampered = panel;
  tampered.executed = true;
  check(contains(bt::validate_panel(tampered),
                 "BehaviorTreeExecutedInDataLayer"),
        "executed true refused");
  const bt::BehaviorTreePanel empty;
  check(contains(bt::validate_panel(empty), "BehaviorTreeEmpty"),
        "empty tree refused strict");
  check(contains(bt::execute_tree(empty), "BehaviorTreeEmpty"),
        "execute empty tree refused for own reason");
}

void test_bt_draft_attach_and_removal() {
  bt::BehaviorTreePanel panel = bt::default_panel();
  check(bt::add_node(&panel, make_leaf("act_wait")).empty(),
        "draft leaf added unattached");
  check(contains(bt::validate_panel(panel),
                 "BehaviorTreeNodeUnreachable"),
        "draft leaf unreachable strict");
  check(contains(bt::serialize_panel(panel).error,
                 "BehaviorTreeNodeUnreachable"),
        "draft tree serialize refused unreachable");
  check(contains(bt::execute_tree(panel),
                 "BehaviorTreeNodeUnreachable"),
        "draft tree execute refused unreachable");
  check(bt::set_node_children(
            &panel, "seq_fallback",
            {"act_move_home", "act_patrol", "act_wait"})
            .empty() &&
            bt::validate_panel(panel).empty(),
        "attach draft leaf makes tree valid");
  check(bt::set_node_children(&panel, "seq_fallback",
                              {"act_move_home", "act_patrol"})
            .empty(),
        "detach leaf back to draft");
  check(bt::remove_node(&panel, "act_wait").empty() &&
            bt::validate_panel(panel).empty(),
        "remove draft leaf restores valid tree");
  check(contains(bt::remove_node(&panel, "act_wait"),
                 "BehaviorTreeNodeNotFound"),
        "remove missing node refused");
  check(contains(bt::remove_node(&panel, "root_sel"),
                 "BehaviorTreeRemoveRootRefused"),
        "remove root refused");
  check(contains(bt::remove_node(&panel, "act_patrol"),
                 "BehaviorTreeRemoveReferencedRefused"),
        "remove referenced node refused");
  check(contains(bt::add_node(&panel, make_leaf("act_patrol")),
                 "BehaviorTreeNodeIdDuplicate"),
        "duplicate node id refused");
  const bt::BehaviorTreePanel before = panel;
  check(contains(bt::set_root(&panel, "act_patrol"),
                 "BehaviorTreeRootIsLeaf") &&
            panel == before,
        "leaf root refused transactional");
  check(contains(bt::set_root(&panel, "node_ghost"),
                 "BehaviorTreeRootNotFound") &&
            panel == before,
        "missing root refused transactional");
  check(bt::set_root(&panel, "seq_combat").empty() &&
            contains(bt::validate_panel(panel),
                     "BehaviorTreeNodeUnreachable"),
        "subtree root leaves rest unreachable");
  check(bt::set_root(&panel, "root_sel").empty() &&
            panel == before,
        "root restored");
}

void test_bt_shape_constraints() {
  bt::BehaviorTreePanel panel = bt::default_panel();
  const bt::BehaviorTreePanel before = panel;
  bt::TreeNode node;
  node.node_id = "sel_new";
  node.type = bt::NodeType::Selector;
  node.children = {"act_patrol"};
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeChildCountInvalid") &&
            panel == before,
        "selector one child refused transactional");
  node.type = bt::NodeType::Decorator;
  node.decorator_kind = bt::DecoratorKind::Inverter;
  node.children = {"act_patrol", "act_move_home"};
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeChildCountInvalid"),
        "decorator two children refused");
  node = make_leaf("act_new");
  node.children = {"act_patrol"};
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeChildCountInvalid"),
        "leaf with child refused");
  node.node_id = "dec_new";
  node.type = bt::NodeType::Decorator;
  node.leaf_kind = bt::LeafKind::None;
  node.leaf_ref.clear();
  node.children = {"act_wait_ghost"};
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeDecoratorKindMissing"),
        "decorator kind missing refused");
  node.decorator_kind = bt::DecoratorKind::Inverter;
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeChildNotFound"),
        "unknown child refused");
  node.children = {"act_patrol"};
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeSharedChildRefused") &&
            panel == before,
        "shared child refused transactional");
  node = make_leaf("act_new");
  node.decorator_kind = bt::DecoratorKind::Inverter;
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeDecoratorKindOnNonDecorator"),
        "decorator kind on leaf refused");
  node = make_leaf("act_new");
  node.leaf_kind = bt::LeafKind::None;
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeLeafKindMissing"),
        "leaf kind missing refused");
  node = make_leaf("act_new");
  node.leaf_ref = "Not An Id";
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeLeafRefInvalid"),
        "leaf ref not id refused");
  node.node_id = "dec_new";
  node.type = bt::NodeType::Decorator;
  node.leaf_kind = bt::LeafKind::None;
  node.leaf_ref.clear();
  node.decorator_kind = bt::DecoratorKind::Repeater;
  node.children = {"act_patrol"};
  node.repeat_count = 0;
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeDecoratorParamsInvalid"),
        "repeater zero count refused");
  node.repeat_count = 1001;
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeDecoratorParamsInvalid"),
        "repeater over limit refused");
  node.decorator_kind = bt::DecoratorKind::Cooldown;
  node.repeat_count = 0;
  node.cooldown_ms = 0;
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeDecoratorParamsInvalid"),
        "cooldown zero refused");
  node.decorator_kind = bt::DecoratorKind::Inverter;
  node.cooldown_ms = 100;
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeDecoratorParamsInvalid"),
        "inverter with cooldown param refused");
  check(panel == before, "shape refusals left panel untouched");
  check(contains(bt::set_node_children(&panel, "seq_fallback",
                                       {"act_patrol", "act_patrol"}),
                 "BehaviorTreeDuplicateChild") &&
            panel == before,
        "duplicate child refused transactional");
  check(contains(bt::set_node_children(&panel, "dec_cooldown",
                                       {"dec_cooldown"}),
                 "BehaviorTreeSelfChildRefused") &&
            panel == before,
        "self child refused transactional");
  check(contains(bt::set_node_children(
                     &panel, "seq_combat",
                     {"cond_has_target", "root_sel"}),
                 "BehaviorTreeCycleRefused") &&
            panel == before,
        "cycle refused transactional");
  check(contains(bt::set_node_children(&panel, "node_ghost",
                                       {"act_patrol", "act_move_home"}),
                 "BehaviorTreeNodeNotFound"),
        "set children missing node refused");
}

void test_bt_blackboard() {
  bt::BehaviorTreePanel panel = bt::default_panel();
  const bt::BehaviorTreePanel before = panel;
  bt::TreeNode node = make_leaf("cond_new");
  node.leaf_kind = bt::LeafKind::Condition;
  node.leaf_ref = "some_check";
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeConditionWithoutBlackboardKey"),
        "condition without key refused");
  node.blackboard_key = "ghost_key";
  node.blackboard_type = bt::BlackboardType::Bool;
  node.blackboard_access = bt::BlackboardAccess::Read;
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeBlackboardKeyNotFound") &&
            panel == before,
        "unknown blackboard key refused transactional");
  node.blackboard_key = "has_target";
  node.blackboard_type = bt::BlackboardType::Int;
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeBlackboardTypeMismatch"),
        "blackboard type mismatch refused");
  node.blackboard_type = bt::BlackboardType::Bool;
  node.blackboard_access = bt::BlackboardAccess::Write;
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeConditionAccessNotRead"),
        "condition write access refused");
  node = make_leaf("act_new");
  node.blackboard_key = "health";
  node.blackboard_type = bt::BlackboardType::Float;
  node.blackboard_access = bt::BlackboardAccess::Write;
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeBlackboardWriteRefused"),
        "write to read only key refused");
  node.blackboard_access = bt::BlackboardAccess::Read;
  check(bt::add_node(&panel, node).empty(),
        "read of read only key accepted draft");
  check(bt::remove_node(&panel, "act_new").empty() &&
            panel == before,
        "blackboard draft leaf removed");
  node = make_leaf("act_new");
  node.blackboard_key = "alert_level";
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeBlackboardRefIncomplete"),
        "key without type access refused");
  node.node_id = "sel_new";
  node.type = bt::NodeType::Selector;
  node.leaf_kind = bt::LeafKind::None;
  node.leaf_ref.clear();
  node.children = {"act_patrol", "act_move_home"};
  node.blackboard_type = bt::BlackboardType::Int;
  node.blackboard_access = bt::BlackboardAccess::Read;
  check(contains(bt::add_node(&panel, node),
                 "BehaviorTreeBlackboardRefOnNonLeaf"),
        "blackboard ref on composite refused");
  bt::BlackboardEntry entry;
  entry.key = "has_target";
  entry.type = bt::BlackboardType::Bool;
  check(contains(bt::add_blackboard_key(&panel, entry),
                 "BehaviorTreeBlackboardKeyDuplicate"),
        "duplicate blackboard key refused");
  entry.key = "morale";
  entry.type = bt::BlackboardType::None;
  check(contains(bt::add_blackboard_key(&panel, entry),
                 "BehaviorTreeBlackboardTypeMissing"),
        "blackboard key without type refused");
  entry.type = bt::BlackboardType::Float;
  check(bt::add_blackboard_key(&panel, entry).empty() &&
            bt::validate_panel(panel).empty(),
        "new blackboard key accepted tree still valid");
  check(bt::remove_blackboard_key(&panel, "morale").empty() &&
            panel == before,
        "remove blackboard key restores panel");
  check(contains(bt::remove_blackboard_key(&panel, "has_target"),
                 "BehaviorTreeRemoveReferencedKeyRefused"),
        "remove referenced key refused");
  check(contains(bt::remove_blackboard_key(&panel, "ghost_key"),
                 "BehaviorTreeBlackboardKeyNotFound"),
        "remove missing key refused");
}

void test_bt_depth_and_serialize() {
  bt::BehaviorTreePanel deep;
  deep.root_id = "root_sel";
  for (int i = 1; i <= 32; ++i) {
    bt::TreeNode node;
    node.node_id = "dec" + std::string(i < 10 ? "0" : "") +
                   std::to_string(i);
    node.type = bt::NodeType::Decorator;
    node.decorator_kind = bt::DecoratorKind::Inverter;
    node.children = {i == 32 ? std::string("leaf_b")
                             : "dec" +
                                   std::string(i + 1 < 10 ? "0" : "") +
                                   std::to_string(i + 1)};
    deep.nodes.push_back(node);
  }
  deep.nodes.push_back(make_leaf("leaf_a"));
  deep.nodes.push_back(make_leaf("leaf_b"));
  bt::TreeNode root;
  root.node_id = "root_sel";
  root.type = bt::NodeType::Selector;
  root.children = {"dec01", "leaf_a"};
  deep.nodes.push_back(root);
  check(contains(bt::validate_panel(deep),
                 "BehaviorTreeDepthOverLimit"),
        "depth over limit refused strict");
  const bt::BehaviorTreePanel panel = bt::default_panel();
  const bt::SerializeResult first = bt::serialize_panel(panel);
  const bt::SerializeResult second = bt::serialize_panel(panel);
  check(first.ok() && !first.executed,
        "bt serialize plain caliber");
  check(first.text == second.text, "bt serialize deterministic");
  bt::BehaviorTreePanel target;
  check(bt::deserialize_panel(first.text, &target).empty() &&
            target == panel,
        "bt round trip equal");
  check(contains(bt::deserialize_panel(
                     replaced(first.text, "executed=false",
                              "executed=true"),
                     &target),
                 "executed_not_false") &&
            target == panel,
        "bt executed tamper refused transactional");
  check(contains(bt::deserialize_panel(
                     replaced(first.text,
                              "children=act_move_home,act_patrol",
                              "children=act_move_home,ghost_node"),
                     &target),
                 "BehaviorTreeChildNotFound"),
        "bt child tamper refused");
  check(contains(bt::deserialize_panel(
                     replaced(first.text, "key=has_target type=bool",
                              "key=has_target type=int"),
                     &target),
                 "BehaviorTreeBlackboardTypeMismatch"),
        "bt blackboard type tamper refused");
  check(contains(bt::deserialize_panel(
                     replaced(first.text, "root_id=root_sel",
                              "root_id=seq_combat"),
                     &target),
                 "BehaviorTreeNodeUnreachable") &&
            target == panel,
        "bt root tamper refused transactional");
  check(contains(bt::deserialize_panel(
                     replaced(first.text, "cooldown_ms=5000",
                              "cooldown_ms=0"),
                     &target),
                 "BehaviorTreeDecoratorParamsInvalid"),
        "bt cooldown tamper refused");
  check(contains(bt::deserialize_panel(first.text + "extra\n",
                                       &target),
                 "trailing_lines") &&
            target == panel,
        "bt trailing lines refused transactional");
  check(contains(bt::deserialize_panel("nope\n", &target),
                 "reason=header"),
        "bt bad header refused");
}

}  // namespace

int main() {
  test_adnl_defaults_and_red_lines();
  test_adnl_query_filter();
  test_adnl_edits_and_validation();
  test_adnl_serialize();
  test_character_defaults_and_caliber();
  test_character_vrm_validation();
  test_character_license_and_profile();
  test_character_serialize();
  test_bt_defaults_and_caliber();
  test_bt_draft_attach_and_removal();
  test_bt_shape_constraints();
  test_bt_blackboard();
  test_bt_depth_and_serialize();
  std::printf("editor72 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
