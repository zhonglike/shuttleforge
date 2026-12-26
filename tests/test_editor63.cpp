// Sixty-third cut B group: editor step 13 data layers --
// navmesh panel data (bake params cell/agent/slope/step
// validation with cross-field refusals, areas id/cost/
// flags, off-mesh links with dangling-area refusal,
// bake-plan readiness gate with registered/baked=false),
// network panel data (offline/host/connecting/client
// session state machine, replication entries with
// duplicate/illegal refusal, bandwidth budget estimate
// and over-limit report, no transport attached), save
// panel data (slots id/name/timestamp/version, version
// gate and recorded migration chain, CRC32 checksum
// integrity with tamper refusal, occupancy/overwrite
// confirmation gates, no file IO).
// Own main, single TU, header-only. Real-window GUI /
// real navmesh bake / real networking / real file IO
// NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor63.cpp -o /tmp/t63editor
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_navmesh63.h"
#include "weftforge/editor/editor_network63.h"
#include "weftforge/editor/editor_save63.h"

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
bool near(double a, double b, double eps = 1e-4) {
  return std::fabs(a - b) <= eps;
}
const float kNan = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

// ---- Navmesh -------------------------------------------------------
namespace nav = wf::editor::navmesh63;

nav::Area area(const std::string& id, std::uint32_t numeric) {
  nav::Area entry;
  entry.id = id;
  entry.area_id = numeric;
  return entry;
}
nav::OffMeshLink link(const std::string& id,
                      const std::string& from,
                      const std::string& to) {
  nav::OffMeshLink entry;
  entry.id = id;
  entry.start = {0.0f, 0.0f, 0.0f};
  entry.end = {3.0f, 1.0f, 0.0f};
  entry.start_area_id = from;
  entry.end_area_id = to;
  return entry;
}
nav::NavmeshPanel sample_nav_panel() {
  nav::NavmeshPanel panel;
  (void)nav::add_area(&panel, area("ground", 1));
  nav::Area water = area("water", 2);
  water.cost = 4.0f;
  water.flags = nav::AreaFlagWalkable | nav::AreaFlagSwim;
  (void)nav::add_area(&panel, water);
  (void)nav::add_link(&panel, link("dock-jump", "ground", "water"));
  return panel;
}

void test_nav_params_validation() {
  nav::BakeParams params;
  check(nav::validate_params(params).empty(),
        "nav params default ok");
  params.cell_size = 0.0f;
  check(contains(nav::validate_params(params),
                 "NavBakeParamOutOfRange") &&
            contains(nav::validate_params(params), "cell_size"),
        "cell size zero named with field");
  params = nav::BakeParams{};
  params.cell_height = kNan;
  check(contains(nav::validate_params(params), "cell_height"),
        "cell height nan named");
  params = nav::BakeParams{};
  params.agent_radius = -1.0f;
  check(contains(nav::validate_params(params), "agent_radius"),
        "agent radius negative named");
  params = nav::BakeParams{};
  params.agent_height = kInf;
  check(contains(nav::validate_params(params), "agent_height"),
        "agent height inf named");
  params = nav::BakeParams{};
  params.agent_max_slope_deg = 90.0f;
  check(contains(nav::validate_params(params),
                 "agent_max_slope_deg"),
        "slope 90 named");
  params = nav::BakeParams{};
  params.agent_max_slope_deg = -5.0f;
  check(contains(nav::validate_params(params),
                 "agent_max_slope_deg"),
        "slope negative named");
  params = nav::BakeParams{};
  params.agent_max_step_height = -0.1f;
  check(contains(nav::validate_params(params),
                 "agent_max_step_height"),
        "step height negative named");
  params = nav::BakeParams{};
  params.cell_size = 1.0f;  // > agent_radius 0.6
  check(contains(nav::validate_params(params),
                 "NavCellSizeExceedsAgentRadius"),
        "cell larger than agent radius named");
  params = nav::BakeParams{};
  params.cell_height = 2.0f;  // > agent_height 1.8
  check(contains(nav::validate_params(params),
                 "NavCellHeightExceedsAgentHeight"),
        "cell height above agent named");
  params = nav::BakeParams{};
  params.agent_max_step_height = 1.8f;  // == agent_height
  check(contains(nav::validate_params(params),
                 "NavStepHeightNotBelowAgentHeight"),
        "step height at agent height named");
  params = nav::BakeParams{};
  params.bounds_min.x = 60.0f;
  check(contains(nav::validate_params(params),
                 "NavBakeBoundsInverted"),
        "bounds inverted named");
  params = nav::BakeParams{};
  params.bounds_max.y = kNan;
  check(contains(nav::validate_params(params),
                 "NavBakeBoundsNotFinite"),
        "bounds nan named");
  params = nav::BakeParams{};
  params.bounds_max.x = 200000.0f;
  check(contains(nav::validate_params(params),
                 "NavBakeBoundsTooLarge"),
        "bounds too large named");
}

void test_nav_area_link_validation() {
  nav::Area entry = area("ground", 1);
  check(nav::validate_area(entry).empty(), "area default ok");
  entry = area("bad id!", 1);
  check(contains(nav::validate_area(entry), "NavAreaIdInvalid"),
        "area id named");
  entry = area("ground", 0);
  check(contains(nav::validate_area(entry),
                 "NavAreaNumericIdReserved"),
        "area numeric zero reserved named");
  entry = area("ground", 1);
  entry.cost = 0.5f;
  check(contains(nav::validate_area(entry),
                 "NavAreaCostOutOfRange"),
        "area cost below one named");
  entry.cost = kNan;
  check(contains(nav::validate_area(entry),
                 "NavAreaCostOutOfRange"),
        "area cost nan named");
  entry = area("ground", 1);
  entry.flags = 1u << 9;
  check(contains(nav::validate_area(entry),
                 "NavAreaFlagsUnknown"),
        "area unknown flag bit named");
  entry.flags = nav::AreaFlagWalkable | nav::AreaFlagDisabled;
  check(contains(nav::validate_area(entry),
                 "NavAreaFlagsContradictory"),
        "area walkable+disabled named");
  nav::OffMeshLink jump = link("jump", "ground", "water");
  check(nav::validate_link(jump).empty(), "link default ok");
  jump = link("jump", "ground", "water");
  jump.radius = 0.0f;
  check(contains(nav::validate_link(jump),
                 "NavLinkRadiusOutOfRange"),
        "link radius zero named");
  jump = link("jump", "ground", "water");
  jump.end = jump.start;
  check(contains(nav::validate_link(jump),
                 "NavLinkEndpointsTooClose"),
        "link coincident endpoints named");
  jump = link("jump", "ground", "water");
  jump.start.x = kInf;
  check(contains(nav::validate_link(jump),
                 "NavLinkStartNotFinite"),
        "link start inf named");
  jump = link("jump", "", "water");
  check(contains(nav::validate_link(jump),
                 "NavLinkStartAreaIdInvalid"),
        "link empty start area named");
}

void test_nav_panel_transactions() {
  nav::NavmeshPanel panel = sample_nav_panel();
  check(nav::validate_panel(panel).empty(), "sample nav valid");
  check(panel.areas.size() == 2 && panel.links.size() == 1,
        "sample nav counts");
  const nav::NavmeshPanel before = panel;
  check(contains(nav::add_area(&panel, area("ground", 7)),
                 "NavAreaIdDuplicate"),
        "duplicate area id named");
  check(contains(nav::add_area(&panel, area("roof", 1)),
                 "NavAreaNumericIdDuplicate"),
        "duplicate numeric area id named");
  check(contains(
            nav::add_link(&panel, link("dock-jump", "ground",
                                       "water")),
            "NavLinkIdDuplicate"),
        "duplicate link id named");
  check(contains(
            nav::add_link(&panel, link("cliff", "ground", "void")),
            "NavLinkAreaUnknown") &&
            contains(nav::add_link(
                         &panel, link("cliff", "ground", "void")),
                     "endpoint=end"),
        "dangling end area named");
  check(contains(
            nav::add_link(&panel, link("cliff", "void", "water")),
            "endpoint=start"),
        "dangling start area named");
  check(panel == before, "refused nav edits leave panel untouched");
  check(contains(nav::remove_area(&panel, "ground"),
                 "NavAreaInUseByLink"),
        "remove linked area named");
  check(panel == before, "refused remove leaves panel untouched");
  nav::Area dearer = *panel.find_area("water");
  dearer.cost = 6.0f;
  check(nav::update_area(&panel, dearer).empty(),
        "update area cost ok");
  check(near(panel.find_area("water")->cost, 6.0),
        "update area applied");
  check(contains(nav::update_area(&panel, area("nope", 9)),
                 "NavAreaUnknown"),
        "update unknown area named");
  nav::OffMeshLink one_way = *panel.find_link("dock-jump");
  one_way.bidirectional = false;
  check(nav::update_link(&panel, one_way).empty(),
        "update link direction ok");
  check(!panel.find_link("dock-jump")->bidirectional,
        "update link applied");
  check(contains(nav::update_link(&panel,
                                  link("nope", "ground", "water")),
                 "NavLinkUnknown"),
        "update unknown link named");
  nav::BakeParams bad = panel.params;
  bad.agent_max_slope_deg = 120.0f;
  const nav::NavmeshPanel mid = panel;
  check(contains(nav::set_params(&panel, bad),
                 "agent_max_slope_deg"),
        "set bad params named");
  check(panel == mid, "refused set_params leaves panel untouched");
  check(nav::remove_link(&panel, "dock-jump").empty(),
        "remove link ok");
  check(nav::remove_area(&panel, "ground").empty(),
        "remove unlinked area ok");
  check(contains(nav::remove_area(&panel, "ground"),
                 "NavAreaUnknown"),
        "remove missing area named");
  check(contains(nav::remove_link(&panel, "dock-jump"),
                 "NavLinkUnknown"),
        "remove missing link named");
}

void test_nav_bake_plan_gate() {
  nav::NavmeshPanel panel = sample_nav_panel();
  const nav::BakePlan plan = nav::make_bake_plan(panel);
  check(plan.ok(), "bake plan ready");
  check(!plan.registered && !plan.baked,
        "bake plan registered/baked false");
  check(plan.cells_x == 334 && plan.cells_z == 334,
        "bake plan xz cells from bounds/cell");
  check(plan.cells_y == 100, "bake plan y cells");
  check(plan.estimated_voxels ==
            plan.cells_x * plan.cells_y * plan.cells_z,
        "bake plan voxel estimate");
  check(plan.walkable_areas == 2 && plan.link_count == 1 &&
            plan.bidirectional_links == 1,
        "bake plan counts");
  check(contains(nav::execute_bake(plan),
                 "NavBakeExecutionRefused") &&
            contains(nav::execute_bake(plan), "baked=false"),
        "bake execution refused in data layer");
  nav::NavmeshPanel empty;
  check(contains(nav::make_bake_plan(empty).error,
                 "NavBakeNoAreas"),
        "bake plan no areas named");
  nav::NavmeshPanel swim_only;
  nav::Area pool = area("pool", 1);
  pool.flags = nav::AreaFlagSwim;
  (void)nav::add_area(&swim_only, pool);
  check(contains(nav::make_bake_plan(swim_only).error,
                 "NavBakeNoWalkableArea"),
        "bake plan no walkable area named");
  nav::NavmeshPanel huge = sample_nav_panel();
  nav::BakeParams params = huge.params;
  params.cell_size = 0.01f;
  params.cell_height = 0.01f;
  params.bounds_min = {-5000.0f, 0.0f, -5000.0f};
  params.bounds_max = {5000.0f, 500.0f, 5000.0f};
  check(nav::set_params(&huge, params).empty(),
        "huge params individually legal");
  check(contains(nav::make_bake_plan(huge).error,
                 "NavBakeEstimateTooLarge"),
        "bake estimate over cap named");
  check(contains(nav::describe_panel(panel), "NOT_VERIFIED") &&
            contains(nav::describe_panel(panel),
                     "registered=false") &&
            contains(nav::describe_panel(panel), "baked=false"),
        "nav describe carries caliber");
  check(!nav::kRealBakeVerified && !nav::kRealWindowVerified,
        "nav verified flags false");
}

// ---- Network -------------------------------------------------------
namespace net = wf::editor::network63;

net::ReplicationEntry entry(const std::string& entity,
                            const std::string& property) {
  net::ReplicationEntry item;
  item.entity_id = entity;
  item.property = property;
  return item;
}
net::NetworkPanel sample_net_panel() {
  net::NetworkPanel panel;
  (void)net::add_entry(&panel, entry("player-1", "position"));
  net::ReplicationEntry health = entry("player-1", "health");
  health.kind = net::FieldKind::F32;
  health.frequency_hz = 5.0f;
  health.reliability = net::Reliability::Reliable;
  (void)net::add_entry(&panel, health);
  net::ReplicationEntry alive = entry("player-1", "alive");
  alive.kind = net::FieldKind::Bool;
  alive.frequency_hz = 1.0f;
  alive.reliability = net::Reliability::Reliable;
  (void)net::add_entry(&panel, alive);
  return panel;
}

void test_net_config_and_entry_validation() {
  net::SessionConfig config;
  check(net::validate_config(config).empty(),
        "net config default ok");
  config.port = 0;
  check(contains(net::validate_config(config),
                 "NetPortOutOfRange"),
        "port zero named");
  config = net::SessionConfig{};
  config.port = 70000;
  check(contains(net::validate_config(config),
                 "NetPortOutOfRange"),
        "port too large named");
  config = net::SessionConfig{};
  config.max_players = 0;
  check(contains(net::validate_config(config),
                 "NetMaxPlayersOutOfRange"),
        "max players zero named");
  config = net::SessionConfig{};
  config.server_address = "bad address!";
  check(contains(net::validate_config(config),
                 "NetServerAddressInvalid"),
        "server address named");
  config = net::SessionConfig{};
  config.budget_bytes_per_sec = 0;
  check(contains(net::validate_config(config),
                 "NetBudgetInvalid"),
        "budget zero named");
  net::ReplicationEntry item = entry("player-1", "position");
  check(net::validate_entry(item).empty(), "entry default ok");
  item = entry("", "position");
  check(contains(net::validate_entry(item),
                 "NetEntryEntityIdInvalid"),
        "entry empty entity named");
  item = entry("player-1", "bad prop!");
  check(contains(net::validate_entry(item),
                 "NetEntryPropertyInvalid"),
        "entry bad property named");
  item = entry("player-1", "position");
  item.frequency_hz = 0.0f;
  check(contains(net::validate_entry(item),
                 "NetEntryFrequencyOutOfRange"),
        "entry frequency zero named");
  item.frequency_hz = 240.0f;
  check(contains(net::validate_entry(item),
                 "NetEntryFrequencyOutOfRange"),
        "entry frequency too high named");
  item.frequency_hz = kNan;
  check(contains(net::validate_entry(item),
                 "NetEntryFrequencyOutOfRange"),
        "entry frequency nan named");
  item = entry("player-1", "health");
  item.reliability = net::Reliability::Reliable;
  item.frequency_hz = 20.0f;
  check(contains(net::validate_entry(item),
                 "NetEntryReliableFrequencyTooHigh"),
        "reliable at snapshot rate named");
  check(net::to_field_type(net::FieldKind::Vec3) ==
            wf::net::FieldType::Vec3,
        "field kind maps to runtime FieldType");
  check(net::payload_bytes(net::FieldKind::Quat) == 16 &&
            net::payload_bytes(net::FieldKind::Bool) == 1,
        "payload bytes per kind");
  check(std::string(net::reliability_name(
            net::Reliability::Snapshot)) == "snapshot",
        "reliability name");
}

void test_net_panel_transactions() {
  net::NetworkPanel panel = sample_net_panel();
  check(net::validate_panel(panel).empty(), "sample net valid");
  check(panel.entries.size() == 3, "sample entry count");
  const net::NetworkPanel before = panel;
  check(contains(net::add_entry(&panel,
                                entry("player-1", "position")),
                 "NetEntryDuplicate"),
        "duplicate entity/property named");
  check(panel == before, "refused add leaves panel untouched");
  check(net::add_entry(&panel, entry("player-2", "position"))
            .empty(),
        "same property other entity ok");
  net::ReplicationEntry faster = entry("player-1", "position");
  faster.frequency_hz = 30.0f;
  check(net::update_entry(&panel, faster).empty(),
        "update entry ok");
  check(near(panel.find_entry("player-1", "position")
                 ->frequency_hz,
             30.0),
        "update entry applied");
  check(contains(net::update_entry(&panel,
                                   entry("ghost", "position")),
                 "NetEntryUnknown"),
        "update unknown entry named");
  check(net::remove_entry(&panel, "player-2", "position")
            .empty(),
        "remove entry ok");
  check(contains(net::remove_entry(&panel, "player-2",
                                   "position"),
                 "NetEntryUnknown"),
        "remove missing entry named");
  net::NetworkPanel attached = sample_net_panel();
  attached.transport_attached = true;
  check(contains(net::validate_panel(attached),
                 "NetTransportAttachedInDataLayer"),
        "attached transport in data layer named");
}

void test_net_session_state_machine() {
  net::NetworkPanel panel = sample_net_panel();
  check(panel.state == net::SessionState::Offline,
        "session starts offline");
  check(contains(net::transition_session(
                     &panel, net::SessionState::Client),
                 "NetSessionTransitionInvalid") &&
            contains(net::transition_session(
                         &panel, net::SessionState::Client),
                     "from=offline") &&
            contains(net::transition_session(
                         &panel, net::SessionState::Client),
                     "to=client"),
        "offline to client skipping connecting named");
  check(contains(net::transition_session(
                     &panel, net::SessionState::Offline),
                 "NetSessionTransitionInvalid"),
        "self transition named");
  check(contains(net::transition_session(
                     &panel, net::SessionState::Connecting),
                 "NetServerAddressMissing"),
        "connecting without address named");
  check(panel.state == net::SessionState::Offline,
        "refused transitions leave state untouched");
  net::SessionConfig config = panel.config;
  config.server_address = "127.0.0.1";
  check(net::set_config(&panel, config).empty(),
        "set config offline ok");
  check(net::transition_session(&panel,
                                net::SessionState::Connecting)
            .empty(),
        "offline to connecting ok");
  check(contains(net::set_config(&panel, config),
                 "NetConfigLockedWhileActive"),
        "config locked while connecting named");
  check(contains(net::transition_session(
                     &panel, net::SessionState::Host),
                 "NetSessionTransitionInvalid"),
        "connecting to host named");
  check(net::transition_session(&panel,
                                net::SessionState::Client)
            .empty(),
        "connecting to client ok");
  check(contains(net::transition_session(
                     &panel, net::SessionState::Host),
                 "NetSessionTransitionInvalid"),
        "client to host named");
  check(net::transition_session(&panel,
                                net::SessionState::Offline)
            .empty(),
        "client to offline ok");
  check(net::transition_session(&panel, net::SessionState::Host)
            .empty(),
        "offline to host ok");
  check(contains(net::transition_session(
                     &panel, net::SessionState::Connecting),
                 "NetSessionTransitionInvalid"),
        "host to connecting named");
  check(net::transition_session(&panel,
                                net::SessionState::Offline)
            .empty(),
        "host to offline ok");
  // Connecting can also fall back to offline (failed /
  // cancelled handshake in the model).
  check(net::transition_session(&panel,
                                net::SessionState::Connecting)
            .empty(),
        "reconnect attempt ok");
  check(net::transition_session(&panel,
                                net::SessionState::Offline)
            .empty(),
        "connecting to offline ok");
  check(net::transition_legal(net::SessionState::Offline,
                              net::SessionState::Host) &&
            !net::transition_legal(net::SessionState::Host,
                                   net::SessionState::Client),
        "transition table spot check");
  check(contains(net::open_transport(panel),
                 "NetTransportExecutionRefused") &&
            contains(net::open_transport(panel),
                     "transport_attached=false"),
        "open transport refused in data layer");
}

void test_net_bandwidth_budget() {
  net::NetworkPanel panel = sample_net_panel();
  const net::BandwidthReport report =
      net::estimate_bandwidth(panel);
  check(report.ok(), "bandwidth report ok");
  // position: (12+16)*20=560; health: (4+16)*5*1.25=125;
  // alive: (1+16)*1*1.25=21.25. Total 706.25.
  check(near(report.total_bytes_per_sec, 706.25),
        "bandwidth estimate arithmetic");
  check(!report.over_budget &&
            near(report.over_by_bytes_per_sec, 0.0),
        "within budget reported");
  check(report.costs.size() == 3 &&
            report.costs[0].property == "position" &&
            report.costs[2].property == "alive",
        "costs sorted most expensive first");
  net::SessionConfig tight = panel.config;
  tight.budget_bytes_per_sec = 700;
  check(net::set_config(&panel, tight).empty(),
        "tight budget config ok");
  const net::BandwidthReport over =
      net::estimate_bandwidth(panel);
  check(over.over_budget, "over budget flagged");
  check(near(over.over_by_bytes_per_sec, 6.25),
        "over budget amount");
  check(over.budget_bytes_per_sec == 700,
        "report carries budget");
  net::NetworkPanel empty;
  const net::BandwidthReport zero =
      net::estimate_bandwidth(empty);
  check(zero.ok() && near(zero.total_bytes_per_sec, 0.0) &&
            !zero.over_budget,
        "empty panel zero estimate");
  check(contains(net::describe_panel(panel), "NOT_VERIFIED") &&
            contains(net::describe_panel(panel),
                     "transport_attached=false") &&
            contains(net::describe_panel(panel),
                     "over_budget=true"),
        "net describe carries caliber");
  check(!net::kRealNetworkingVerified &&
            !net::kRealWindowVerified,
        "net verified flags false");
}

// ---- Save ----------------------------------------------------------
namespace save = wf::editor::save63;

save::Slot slot(const std::string& id, const std::string& name) {
  save::Slot item;
  item.id = id;
  item.name = name;
  item.timestamp_unix = 1766700000;  // 2026-12-26-ish
  item.payload = "payload-for-" + id;
  return item;
}

void test_save_slot_validation() {
  save::Slot item = slot("slot-1", "示例存档");
  check(save::validate_slot_fields(item).empty(),
        "slot default ok");
  item = slot("bad id!", "x");
  check(contains(save::validate_slot_fields(item),
                 "SaveSlotIdInvalid"),
        "slot id named");
  item = slot("slot-1", "");
  check(contains(save::validate_slot_fields(item),
                 "SaveSlotNameInvalid"),
        "slot empty name named");
  item = slot("slot-1", std::string(200, 'a'));
  check(contains(save::validate_slot_fields(item),
                 "SaveSlotNameInvalid"),
        "slot long name named");
  item = slot("slot-1", "x");
  item.timestamp_unix = -1;
  check(contains(save::validate_slot_fields(item),
                 "SaveSlotTimestampOutOfRange"),
        "slot negative timestamp named");
  item.timestamp_unix = 1766700000000;  // milliseconds
  check(contains(save::validate_slot_fields(item),
                 "SaveSlotTimestampOutOfRange"),
        "slot millisecond timestamp named");
  item = slot("slot-1", "x");
  item.version = 0;
  check(contains(save::validate_slot_fields(item),
                 "SaveVersionInvalid"),
        "slot version zero named");
  item.version = save::kCurrentVersion + 1;
  check(contains(save::validate_slot_fields(item),
                 "SaveVersionTooNew"),
        "slot version too new named");
  item = slot("slot-1", "x");
  item.payload.clear();
  check(contains(save::validate_slot_fields(item),
                 "SaveSlotPayloadEmpty"),
        "slot empty payload named");
  check(save::kCurrentVersion ==
            wf::world::kSaveDocCurrentVersion,
        "current version shared with runtime");
  check(save::checksum_of(3, "abc") ==
            save::checksum_of(3, "abc") &&
            save::checksum_of(3, "abc") !=
                save::checksum_of(2, "abc") &&
            save::checksum_of(3, "abc") !=
                save::checksum_of(3, "abd"),
        "checksum covers version and payload");
}

void test_save_write_overwrite_gates() {
  save::SavePanel panel;
  check(save::write_slot(&panel, slot("slot-1", "第一章"),
                         false)
            .empty(),
        "write fresh slot ok");
  check(panel.slots.size() == 1 &&
            save::occupied_count(panel) == 1,
        "slot occupied after write");
  check(panel.find_slot("slot-1")->checksum ==
            save::checksum_of(save::kCurrentVersion,
                              "payload-for-slot-1"),
        "write maintains checksum");
  check(save::verify_slot(panel, "slot-1").empty(),
        "verify fresh slot ok");
  const save::SavePanel before = panel;
  check(contains(save::write_slot(
                     &panel, slot("slot-1", "覆盖"), false),
                 "SaveSlotOverwriteNotConfirmed"),
        "overwrite without confirmation named");
  check(panel == before,
        "refused overwrite leaves panel untouched");
  check(save::write_slot(&panel, slot("slot-1", "覆盖"), true)
            .empty(),
        "overwrite with confirmation ok");
  check(panel.find_slot("slot-1")->name == "覆盖",
        "overwrite applied");
  check(contains(save::delete_slot(&panel, "slot-1", false),
                 "SaveSlotDeleteNotConfirmed"),
        "delete without confirmation named");
  check(panel.find_slot("slot-1") != nullptr,
        "refused delete keeps slot");
  check(save::delete_slot(&panel, "slot-1", true).empty(),
        "delete with confirmation ok");
  check(panel.slots.empty(), "slot deleted");
  check(contains(save::delete_slot(&panel, "slot-1", true),
                 "SaveSlotUnknown"),
        "delete missing slot named");
  check(contains(save::verify_slot(panel, "slot-1"),
                 "SaveSlotUnknown"),
        "verify missing slot named");
  // Slot cap: fill to kMaxSlots, next new slot refused,
  // overwriting an existing one still allowed.
  save::SavePanel full;
  for (std::size_t i = 0; i < save::kMaxSlots; ++i)
    (void)save::write_slot(
        &full, slot("s" + std::to_string(i), "n"), false);
  check(full.slots.size() == save::kMaxSlots, "panel filled");
  check(contains(save::write_slot(&full, slot("extra", "n"),
                                  false),
                 "SaveSlotCountInvalid"),
        "slot beyond cap named");
  check(save::write_slot(&full, slot("s0", "n2"), true).empty(),
        "overwrite at cap ok");
}

void test_save_checksum_tamper() {
  save::SavePanel panel;
  (void)save::write_slot(&panel, slot("slot-1", "第一章"),
                         false);
  // Tamper with the stored payload behind the panel's
  // back: verify must name the checksum mismatch.
  save::SavePanel tampered = panel;
  tampered.slots[0].payload += "x";
  check(contains(save::verify_slot(tampered, "slot-1"),
                 "SaveChecksumMismatch") &&
            contains(save::verify_slot(tampered, "slot-1"),
                     "tampered_or_corrupt=true"),
        "tampered payload named");
  check(contains(save::plan_load(tampered, "slot-1").error,
                 "SaveChecksumMismatch"),
        "load plan refuses tampered slot");
  // Re-labelling the version is tampering too.
  save::SavePanel relabelled = panel;
  relabelled.slots[0].version = save::kCurrentVersion - 1;
  check(contains(save::verify_slot(relabelled, "slot-1"),
                 "SaveChecksumMismatch"),
        "relabelled version named");
  // Restore path: externally supplied slot must carry a
  // matching checksum before anything is stored.
  save::Slot backup = slot("slot-2", "备份");
  backup.checksum = save::checksum_of(backup.version,
                                      backup.payload);
  check(save::restore_slot(&panel, backup, false).empty(),
        "restore with good checksum ok");
  save::Slot forged = slot("slot-1", "伪造");
  forged.payload = "evil";
  forged.checksum = 0xdeadbeef;
  const save::SavePanel before = panel;
  check(contains(save::restore_slot(&panel, forged, true),
                 "SaveChecksumMismatch"),
        "restore forged checksum named");
  check(panel == before,
        "refused restore never overwrites good slot");
  check(save::plan_load(panel, "slot-1").ok(),
        "good slot still loads after forged restore");
}

void test_save_version_migration_chain() {
  save::SavePanel panel;
  check(save::migration_path(panel, save::kCurrentVersion)
            .ok(),
        "current version needs no migration");
  check(!save::migration_path(panel, save::kCurrentVersion)
             .needs_migration(),
        "current version empty path");
  check(contains(save::migration_path(
                     panel, save::kCurrentVersion + 1)
                     .error,
                 "SaveVersionTooNew"),
        "future version named");
  check(contains(save::migration_path(panel, 0).error,
                 "SaveVersionInvalid"),
        "version zero named");
  // kCurrentVersion is 3 in the runtime envelope; an
  // old v1 slot needs steps 1->2 and 2->3 recorded.
  check(save::kCurrentVersion >= 2,
        "runtime version leaves room for migration test");
  const std::uint32_t old_version = 1;
  check(contains(save::migration_path(panel, old_version).error,
                 "SaveMigrationStepMissing") &&
            contains(save::migration_path(panel, old_version)
                         .error,
                     "from_version=1"),
        "missing first migration step named");
  check(save::register_migration_step(&panel, 1).empty(),
        "register step 1 ok");
  check(contains(save::register_migration_step(&panel, 1),
                 "SaveMigrationStepDuplicate"),
        "duplicate migration step named");
  check(contains(save::migration_path(panel, old_version).error,
                 "from_version=2"),
        "missing second migration step named");
  for (std::uint32_t v = 2; v < save::kCurrentVersion; ++v)
    (void)save::register_migration_step(&panel, v);
  const save::MigrationPath path =
      save::migration_path(panel, old_version);
  check(path.ok() && path.needs_migration(),
        "complete chain path ok");
  check(path.steps.size() == save::kCurrentVersion - 1 &&
            path.steps.front() == 1 &&
            path.steps.back() == save::kCurrentVersion - 1,
        "migration steps ordered to current");
  check(contains(save::register_migration_step(
                     &panel, save::kCurrentVersion),
                 "SaveMigrationStepInvalid"),
        "step from current version named");
  check(contains(save::register_migration_step(&panel, 0),
                 "SaveMigrationStepInvalid"),
        "step from zero named");
  // Old slot end to end: write v1, load plan carries
  // the migration path; without the chain it refuses.
  save::Slot old = slot("old-slot", "旧存档");
  old.version = old_version;
  check(save::write_slot(&panel, old, false).empty(),
        "write old-version slot ok");
  const save::LoadPlan load = save::plan_load(panel, "old-slot");
  check(load.ok() && load.migration.needs_migration() &&
            load.slot.version == old_version,
        "load plan carries migration path");
  save::SavePanel bare;
  (void)save::write_slot(&bare, old, false);
  check(contains(save::plan_load(bare, "old-slot").error,
                 "SaveMigrationStepMissing"),
        "load without chain named");
  check(contains(save::flush_to_disk(panel),
                 "SaveFileIoRefused") &&
            contains(save::flush_to_disk(panel),
                     "written_to_disk=false"),
        "flush refused in data layer");
  save::SavePanel disk = panel;
  disk.written_to_disk = true;
  check(contains(save::validate_panel(disk),
                 "SaveWrittenToDiskInDataLayer"),
        "written-to-disk claim in data layer named");
  check(contains(save::describe_panel(panel), "NOT_VERIFIED") &&
            contains(save::describe_panel(panel),
                     "written_to_disk=false"),
        "save describe carries caliber");
  check(!save::kRealFileIoVerified &&
            !save::kRealWindowVerified,
        "save verified flags false");
}

}  // namespace

int main() {
  test_nav_params_validation();
  test_nav_area_link_validation();
  test_nav_panel_transactions();
  test_nav_bake_plan_gate();
  test_net_config_and_entry_validation();
  test_net_panel_transactions();
  test_net_session_state_machine();
  test_net_bandwidth_budget();
  test_save_slot_validation();
  test_save_write_overwrite_gates();
  test_save_checksum_tamper();
  test_save_version_migration_chain();
  std::printf("editor63 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
