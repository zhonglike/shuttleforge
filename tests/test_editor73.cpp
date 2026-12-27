// Seventy-third cut B group: editor step 23 data
// layers -- full panel registry summarising cuts
// 51-72 (deterministic sort, category filter,
// keyword search, duplicate id/header refused by
// name), UE benchmark gap table updated from the
// fifty-first-cut spec list (status data-layer-ready
// / partial / missing / not-verified, gap levels,
// superiority and parity are a goal, never a claim,
// both refused by name), editor shortcut master
// table (action / chord / context, canonical chord
// normalisation, reserved chords refused, same
// chord same-or-global context conflicts refused by
// name, same chord in different non-global contexts
// allowed). Each table serialises deterministically
// and deserialises strictly and transactionally.
// Own main, single TU, header-only. Real-window GUI
// NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party -O0
//   -Wall -Wextra tests/test_editor73.cpp
//   -o ~/.cache/wf73/t73editor
#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/editor/editor_registry73.h"
#include "weftforge/editor/editor_shortcuts73.h"
#include "weftforge/editor/editor_uegap73.h"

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
  if (at != std::string::npos) text.replace(at, from.size(), to);
  return text;
}

// ---- Panel registry ----------------------------------------
namespace reg = wf::editor::registry73;

void test_registry_defaults() {
  check(!reg::kRealWindowVerified, "registry caliber flag false");
  const reg::PanelRegistry registry = reg::default_registry();
  check(reg::validate_registry(registry).empty(),
        "default registry valid");
  check(!registry.window_open, "registry window_open false");
  const reg::RegistryReport report =
      reg::report_registry(registry);
  check(report.ok() && !report.window_open,
        "registry report plain caliber");
  check(report.panel_count == 65, "registry 65 panels 51-72");
  check(report.first_cut == 51 && report.last_cut == 72,
        "registry cut range 51-72");
  check(report.category_count == 14, "registry 14 categories");
  // Every cut 51-72 contributes at least one panel.
  for (int cut = 51; cut <= 72; ++cut)
    check(!reg::filter_by_cut(registry, cut).panels.empty(),
          "registry every cut present");
  check(reg::find_panel(registry, "shell") != nullptr &&
            reg::find_panel(registry, "shell")->introduced_cut ==
                51,
        "registry shell from cut 51");
  check(reg::find_panel(registry, "adnl") != nullptr &&
            reg::find_panel(registry, "adnl")->header_file ==
                "editor_adnl72.h",
        "registry adnl header");
  check(reg::find_panel(registry, "nope") == nullptr,
        "registry unknown panel absent");
  check(contains(reg::describe_registry(registry),
                 "window_open=false") &&
            contains(reg::describe_registry(registry),
                     "real_window=NOT_VERIFIED"),
        "registry describe caliber");
  check(contains(reg::open_panel(registry, "adnl"),
                 "RegistryOpenPanelRefused:id=adnl") &&
            contains(reg::open_panel(registry, "adnl"),
                     "known=true") &&
            contains(reg::open_panel(registry, "adnl"),
                     "real_window=NOT_VERIFIED"),
        "registry open panel refused by name");
  check(contains(reg::open_panel(registry, "nope"),
                 "known=false"),
        "registry open unknown named");
}

void test_registry_sort_filter_search() {
  const reg::PanelRegistry registry = reg::default_registry();
  const std::vector<reg::PanelEntry> sorted =
      reg::sorted_panels(registry);
  check(sorted.size() == 65, "sorted keeps all panels");
  bool ordered = true;
  for (std::size_t i = 1; i < sorted.size(); ++i)
    if (reg::entry_less(sorted[i], sorted[i - 1])) ordered = false;
  check(ordered, "sorted order deterministic");
  // Sorting a shuffled copy yields the same order.
  reg::PanelRegistry shuffled = registry;
  std::swap(shuffled.panels.front(), shuffled.panels.back());
  check(reg::sorted_panels(shuffled) == sorted,
        "sort independent of input order");
  const reg::QueryResult ai = reg::filter_by_category(
      registry, reg::PanelCategory::Ai);
  check(ai.ok() && ai.panels.size() == 4 && !ai.window_open,
        "ai category has 4 panels");
  check(ai.panels[0].panel_id == "ai_assist" &&
            ai.panels[3].panel_id == "behaviour_tree",
        "ai category cut order");
  const reg::QueryResult world = reg::filter_by_category(
      registry, reg::PanelCategory::World);
  check(world.panels.size() == 8, "world category has 8 panels");
  const reg::QueryResult cut72 = reg::filter_by_cut(registry, 72);
  check(cut72.panels.size() == 3, "cut 72 has 3 panels");
  check(contains(reg::filter_by_cut(registry, 50).error,
                 "RegistryCutOutOfRange:cut=50"),
        "cut below range refused by name");
  // The accepted cut range runs to reg::kLastCut
  // (extended past 117/118 as later panels landed),
  // so cut 73 is a valid empty query over the
  // historical registry and only cuts above
  // kLastCut refuse by name. Derive the bound from
  // the header so the next extension cannot stale
  // this test again (Windows-host probe6 editor73).
  check(reg::filter_by_cut(registry, 73).ok() &&
            reg::filter_by_cut(registry, 73).panels.empty(),
        "cut 73 valid empty after range extension");
  const std::string above_range =
      "RegistryCutOutOfRange:cut=" +
      std::to_string(reg::kLastCut + 1);
  check(contains(reg::filter_by_cut(registry,
                                    reg::kLastCut + 1)
                     .error,
                 above_range.c_str()),
        "cut above range refused by name");
  const reg::QueryResult terrain =
      reg::search_panels(registry, "terrain");
  check(terrain.ok() && terrain.panels.size() == 2,
        "search terrain finds brush and erosion");
  const reg::QueryResult upper =
      reg::search_panels(registry, "TERRAIN");
  check(upper.panels == terrain.panels,
        "search case insensitive");
  const reg::QueryResult vrm = reg::search_panels(registry, "vrm");
  check(vrm.panels.size() == 1 &&
            vrm.panels[0].panel_id == "character_asset",
        "search keyword vrm");
  const reg::QueryResult none =
      reg::search_panels(registry, "zzzznope");
  check(none.ok() && none.panels.empty(),
        "search no match empty ok");
  check(contains(reg::search_panels(registry, "").error,
                 "RegistrySearchEmptyRefused"),
        "empty search refused by name");
}

void test_registry_registration_refusals() {
  reg::PanelRegistry registry = reg::default_registry();
  const reg::PanelRegistry before = registry;
  reg::PanelEntry dup = *reg::find_panel(registry, "adnl");
  dup.header_file = "editor_other72.h";
  check(contains(reg::register_panel(&registry, dup),
                 "RegistryDuplicatePanelIdRefused:id=adnl"),
        "duplicate panel id refused by name");
  check(registry == before, "duplicate id transactional");
  reg::PanelEntry dup_header = dup;
  dup_header.panel_id = "adnl_clone";
  dup_header.header_file = "editor_adnl72.h";
  check(contains(reg::register_panel(&registry, dup_header),
                 "RegistryDuplicateHeaderRefused:"
                 "header=editor_adnl72.h"),
        "duplicate header refused by name");
  check(registry == before, "duplicate header transactional");
  reg::PanelEntry bad = dup;
  bad.panel_id = "Bad Id";
  bad.header_file = "editor_bad72.h";
  check(contains(reg::register_panel(&registry, bad),
                 "RegistryPanelIdInvalid"),
        "bad panel id refused");
  bad.panel_id = "future_panel";
  bad.introduced_cut = reg::kLastCut + 1;
  check(contains(reg::register_panel(&registry, bad),
                 "RegistryPanelCutOutOfRange"),
        "future cut refused above kLastCut range");
  bad.introduced_cut = 72;
  bad.header_file = "src/editor_bad72.h";
  check(contains(reg::register_panel(&registry, bad),
                 "RegistryPanelHeaderInvalid"),
        "header path refused");
  bad.header_file = "editor_bad72.h";
  bad.keywords = "Upper Case";
  check(contains(reg::register_panel(&registry, bad),
                 "RegistryPanelKeywordsInvalid"),
        "uppercase keywords refused");
  check(registry == before, "all refusals transactional");
  bad.keywords = "future panel";
  check(reg::register_panel(&registry, bad).empty() &&
            registry.panels.size() == 66,
        "valid registration lands");
  reg::PanelRegistry open = reg::default_registry();
  open.window_open = true;
  check(contains(reg::validate_registry(open),
                 "RegistryWindowOpenRefused"),
        "window_open true refused by name");
  check(contains(reg::register_panel(nullptr, bad),
                 "RegistryNullRefused"),
        "null registry refused");
}

void test_registry_serialize() {
  const reg::PanelRegistry registry = reg::default_registry();
  const reg::SerializeResult first =
      reg::serialize_registry(registry);
  check(first.ok() && !first.window_open, "registry serializes");
  check(contains(first.text, "registry73-panels v1\n") &&
            contains(first.text, "window_open=false\n") &&
            contains(first.text, "count=65\n"),
        "registry serialize header");
  const reg::SerializeResult second =
      reg::serialize_registry(registry);
  check(first.text == second.text, "registry serialize stable");
  reg::PanelRegistry target;
  check(reg::deserialize_registry(first.text, &target).empty(),
        "registry deserialize ok");
  check(target.panels.size() == 65 && !target.window_open,
        "registry round trip count");
  check(reg::sorted_panels(target) == reg::sorted_panels(registry),
        "registry round trip entries");
  const reg::PanelRegistry keep = target;
  check(contains(reg::deserialize_registry(
                     replaced(first.text, "window_open=false",
                              "window_open=true"),
                     &target),
                 "reason=window_open") &&
            target == keep,
        "registry window_open tamper refused transactional");
  check(contains(reg::deserialize_registry(
                     replaced(first.text, "count=65", "count=64"),
                     &target),
                 "trailing_lines") &&
            target == keep,
        "registry count tamper refused transactional");
  check(contains(reg::deserialize_registry(
                     first.text + "extra\n", &target),
                 "trailing_lines") &&
            target == keep,
        "registry trailing lines refused");
  check(contains(reg::deserialize_registry(
                     replaced(first.text, "id=adnl", "id=shell"),
                     &target),
                 "RegistryDuplicatePanelIdRefused") &&
            target == keep,
        "registry duplicate id in text refused");
  check(contains(reg::deserialize_registry("nope\n", &target),
                 "reason=header"),
        "registry bad header refused");
}

// ---- UE gap table ------------------------------------------
namespace gap = wf::editor::uegap73;

void test_gap_defaults_and_goal() {
  check(!gap::kRealWindowVerified, "gap caliber flag false");
  check(contains(gap::kGoalStatement, "goal") &&
            contains(gap::kGoalStatement, "not a current claim"),
        "gap goal statement is goal not claim");
  const gap::GapTable table = gap::default_table();
  check(gap::validate_table(table).empty(),
        "default gap table valid");
  check(!table.claims_superior && !table.claims_parity,
        "gap claims false");
  const gap::GapReport report = gap::report_table(table);
  check(report.ok() && !report.claims_superior &&
            !report.claims_parity,
        "gap report plain caliber");
  check(report.entry_count == 24, "gap table 24 entries");
  check(report.data_layer_ready_count == 15 &&
            report.partial_count == 5 &&
            report.missing_count == 1 &&
            report.not_verified_count == 3,
        "gap status counts");
  check(report.blocking_count == 2,
        "gap blocking real window and gpu");
  const gap::GapEntry* window =
      gap::find_entry(table, "real_window");
  check(window != nullptr &&
            window->our_status == gap::OurStatus::NotVerified &&
            window->gap == gap::GapLevel::Blocking,
        "real window not verified blocking");
  const gap::GapEntry* market =
      gap::find_entry(table, "plugin_marketplace");
  check(market != nullptr &&
            market->our_status == gap::OurStatus::Missing &&
            market->evidence_header.empty(),
        "marketplace missing no evidence");
  const gap::GapEntry* blueprint =
      gap::find_entry(table, "blueprint_graph");
  check(blueprint != nullptr &&
            blueprint->our_status ==
                gap::OurStatus::DataLayerReady &&
            blueprint->evidence_header ==
                "editor_node_graph56.h",
        "blueprint data layer ready with evidence");
  check(contains(gap::describe_table(table),
                 "claims_superior=false") &&
            contains(gap::describe_table(table),
                     "goal_not_claim=true") &&
            contains(gap::describe_table(table),
                     "real_window=NOT_VERIFIED"),
        "gap describe caliber");
  check(contains(gap::publish_claim(table, "better than UE5"),
                 "UeGapPublishClaimRefused") &&
            contains(gap::publish_claim(table, "better than UE5"),
                     "goal_not_claim=true"),
        "publish claim refused by name");
}

void test_gap_query_and_refusals() {
  const gap::GapTable table = gap::default_table();
  const gap::QueryResult ready = gap::filter_by_status(
      table, gap::OurStatus::DataLayerReady);
  check(ready.ok() && ready.entries.size() == 15 &&
            !ready.claims_superior,
        "filter data layer ready");
  bool no_small_gap = true;
  for (const gap::GapEntry& entry : ready.entries)
    if (entry.gap == gap::GapLevel::Small) no_small_gap = false;
  check(no_small_gap, "ready entries keep at least medium gap");
  const gap::QueryResult blocking =
      gap::filter_by_gap(table, gap::GapLevel::Blocking);
  check(blocking.entries.size() == 2 &&
            blocking.entries[0].entry_id == "real_gpu" &&
            blocking.entries[1].entry_id == "real_window",
        "blocking filter deterministic order");
  const gap::QueryResult worst = gap::worst_gaps(table, 3);
  check(worst.entries.size() == 3 &&
            worst.entries[0].gap == gap::GapLevel::Blocking &&
            worst.entries[2].gap == gap::GapLevel::Large,
        "worst gaps worst first");
  check(contains(gap::worst_gaps(table, 0).error,
                 "UeGapWorstLimitRefused"),
        "worst limit zero refused");
  gap::GapTable mutable_table = table;
  const gap::GapTable before = mutable_table;
  gap::GapEntry dup = *gap::find_entry(table, "docking");
  check(contains(gap::add_entry(&mutable_table, dup),
                 "UeGapDuplicateEntryIdRefused:id=docking"),
        "duplicate gap id refused by name");
  check(mutable_table == before, "duplicate gap transactional");
  gap::GapEntry dressed;
  dressed.entry_id = "dressed_up";
  dressed.capability = "Something";
  dressed.ue_reference = "UE has it";
  dressed.note = "note";
  dressed.our_status = gap::OurStatus::DataLayerReady;
  dressed.gap = gap::GapLevel::Medium;
  check(contains(gap::add_entry(&mutable_table, dressed),
                 "UeGapReadyWithoutEvidenceRefused"),
        "ready without evidence refused");
  dressed.evidence_header = "editor_shell.h";
  dressed.gap = gap::GapLevel::Small;
  check(contains(gap::add_entry(&mutable_table, dressed),
                 "UeGapReadyGapTooSmallRefused"),
        "ready with small gap refused");
  dressed.our_status = gap::OurStatus::Missing;
  dressed.gap = gap::GapLevel::Large;
  check(contains(gap::add_entry(&mutable_table, dressed),
                 "UeGapMissingWithEvidenceRefused"),
        "missing with evidence refused");
  dressed.evidence_header.clear();
  dressed.gap = gap::GapLevel::Medium;
  check(contains(gap::add_entry(&mutable_table, dressed),
                 "UeGapMissingGapTooSmallRefused"),
        "missing with medium gap refused");
  check(mutable_table == before, "gap refusals transactional");
  dressed.gap = gap::GapLevel::Large;
  check(gap::add_entry(&mutable_table, dressed).empty() &&
            mutable_table.entries.size() == 25,
        "valid gap entry lands");
  gap::GapTable claiming = table;
  claiming.claims_superior = true;
  check(contains(gap::validate_table(claiming),
                 "UeGapClaimRefused:claims_superior=true"),
        "superiority claim refused by name");
  claiming = table;
  claiming.claims_parity = true;
  check(contains(gap::validate_table(claiming),
                 "UeGapClaimRefused:claims_parity=true"),
        "parity claim refused by name");
}

void test_gap_serialize() {
  const gap::GapTable table = gap::default_table();
  const gap::SerializeResult first = gap::serialize_table(table);
  check(first.ok() && !first.claims_superior &&
            !first.claims_parity,
        "gap serializes caliber");
  check(contains(first.text, "uegap73-table v1\n") &&
            contains(first.text, "claims_superior=false\n") &&
            contains(first.text, "count=24\n"),
        "gap serialize header");
  check(gap::serialize_table(table).text == first.text,
        "gap serialize stable");
  gap::GapTable target;
  check(gap::deserialize_table(first.text, &target).empty(),
        "gap deserialize ok");
  check(gap::sorted_entries(target) == gap::sorted_entries(table),
        "gap round trip entries");
  const gap::GapTable keep = target;
  check(contains(gap::deserialize_table(
                     replaced(first.text, "claims_superior=false",
                              "claims_superior=true"),
                     &target),
                 "reason=claims_superior") &&
            target == keep,
        "gap claim tamper refused transactional");
  check(contains(gap::deserialize_table(
                     replaced(first.text, "status=missing",
                              "status=data_layer_ready"),
                     &target),
                 "UeGapReadyWithoutEvidenceRefused") &&
            target == keep,
        "gap status tamper refused transactional");
  check(contains(gap::deserialize_table(first.text + "x\n",
                                        &target),
                 "trailing_lines") &&
            target == keep,
        "gap trailing lines refused");
  check(contains(gap::deserialize_table("nope\n", &target),
                 "reason=header"),
        "gap bad header refused");
}

// ---- Shortcut table ----------------------------------------
namespace sc = wf::editor::shortcuts73;

void test_shortcut_defaults() {
  check(!sc::kRealWindowVerified, "shortcut caliber flag false");
  const sc::ShortcutTable table = sc::default_table();
  check(sc::validate_table(table).empty(),
        "default shortcut table valid");
  check(!table.dispatched, "shortcut dispatched false");
  const sc::ShortcutReport report = sc::report_table(table);
  check(report.ok() && !report.dispatched,
        "shortcut report plain caliber");
  check(report.shortcut_count == 29, "shortcut table 29 entries");
  check(report.context_count == 8, "shortcut all 8 contexts");
  check(report.global_count == 11, "shortcut 11 global");
  check(contains(sc::describe_table(table), "dispatched=false") &&
            contains(sc::describe_table(table),
                     "real_window=NOT_VERIFIED"),
        "shortcut describe caliber");
  check(contains(sc::dispatch_shortcut(
                     table, "Ctrl+S", sc::ShortcutContext::Global),
                 "ShortcutDispatchRefused") &&
            contains(sc::dispatch_shortcut(
                         table, "Ctrl+S",
                         sc::ShortcutContext::Global),
                     "action=save_scene") &&
            contains(sc::dispatch_shortcut(
                         table, "Ctrl+S",
                         sc::ShortcutContext::Global),
                     "dispatched=false"),
        "dispatch refused by name with action");
}

void test_shortcut_normalize() {
  check(sc::normalize_chord("Ctrl+S").chord == "Ctrl+S",
        "normalize plain");
  check(sc::normalize_chord("shift+ctrl+s").chord ==
            "Ctrl+Shift+S",
        "normalize modifier order and case");
  check(sc::normalize_chord("alt+ctrl+delete").error.find(
            "ShortcutReservedChordRefused") != std::string::npos,
        "reserved ctrl alt delete refused");
  check(contains(sc::normalize_chord("Alt+F4").error,
                 "ShortcutReservedChordRefused:chord=Alt+F4"),
        "reserved alt f4 refused by name");
  check(contains(sc::normalize_chord("Super+L").error,
                 "ShortcutReservedChordRefused"),
        "reserved super l refused");
  check(contains(sc::normalize_chord("Ctrl+Ctrl+S").error,
                 "ShortcutChordDuplicateModifierRefused"),
        "duplicate modifier refused");
  check(contains(sc::normalize_chord("Hyper+S").error,
                 "ShortcutChordUnknownTokenRefused"),
        "unknown modifier refused");
  check(contains(sc::normalize_chord("Ctrl+Banana").error,
                 "ShortcutChordUnknownKeyRefused"),
        "unknown key refused");
  check(contains(sc::normalize_chord("Ctrl+Shift").error,
                 "ShortcutChordNoMainKeyRefused"),
        "modifier only refused");
  check(contains(sc::normalize_chord("").error,
                 "ShortcutChordEmptyRefused"),
        "empty chord refused");
  check(sc::normalize_chord("f2").chord == "F2",
        "normalize function key");
  check(sc::normalize_chord("ctrl+delete").chord == "Ctrl+Delete",
        "normalize named key");
  check(contains(sc::normalize_chord("F13").error,
                 "ShortcutChordUnknownKeyRefused"),
        "f13 refused");
}

void test_shortcut_conflicts_and_lookup() {
  sc::ShortcutTable table = sc::default_table();
  const sc::ShortcutTable before = table;
  sc::ShortcutEntry clash;
  clash.action_id = "save_again";
  clash.label = "Save again";
  clash.chord = "ctrl+s";
  clash.context = sc::ShortcutContext::Viewport;
  clash.panel_id = "shell";
  check(contains(sc::register_shortcut(&table, clash),
                 "ShortcutConflictRefused:chord=Ctrl+S") &&
            contains(sc::register_shortcut(&table, clash),
                     "actions=save_scene,save_again"),
        "global chord clash refused by name");
  check(table == before, "conflict transactional");
  clash.chord = "W";
  clash.context = sc::ShortcutContext::Viewport;
  check(contains(sc::register_shortcut(&table, clash),
                 "ShortcutConflictRefused:chord=W"),
        "same context clash refused");
  // Same chord, different non-global context: allowed.
  clash.context = sc::ShortcutContext::Outliner;
  check(sc::register_shortcut(&table, clash).empty() &&
            table.shortcuts.size() == 30,
        "same chord other context allowed");
  sc::ShortcutEntry dup_action = clash;
  dup_action.chord = "Ctrl+Alt+9";
  check(contains(sc::register_shortcut(&table, dup_action),
                 "ShortcutDuplicateActionIdRefused:id=save_again"),
        "duplicate action refused by name");
  sc::ShortcutEntry reserved = clash;
  reserved.action_id = "close_window";
  reserved.chord = "Alt+F4";
  check(contains(sc::register_shortcut(&table, reserved),
                 "ShortcutReservedChordRefused"),
        "reserved registration refused");
  const sc::ShortcutTable defaults = sc::default_table();
  const sc::LookupResult viewport_a = sc::lookup_shortcut(
      defaults, "ctrl+a", sc::ShortcutContext::Viewport);
  check(viewport_a.found &&
            viewport_a.entry.action_id == "select_all_actors" &&
            !viewport_a.dispatched,
        "lookup ctrl+a viewport actors");
  const sc::LookupResult text_a = sc::lookup_shortcut(
      defaults, "Ctrl+A", sc::ShortcutContext::TextEdit);
  check(text_a.found &&
            text_a.entry.action_id == "select_all_text",
        "lookup ctrl+a text field");
  const sc::LookupResult global_fallback = sc::lookup_shortcut(
      defaults, "shift+ctrl+s", sc::ShortcutContext::Viewport);
  check(global_fallback.found &&
            global_fallback.entry.action_id == "save_scene_as",
        "lookup falls back to global");
  const sc::LookupResult miss = sc::lookup_shortcut(
      defaults, "Ctrl+Alt+9", sc::ShortcutContext::Viewport);
  check(miss.ok() && !miss.found, "lookup miss not error");
  check(contains(sc::lookup_shortcut(defaults, "Hyper+S",
                                     sc::ShortcutContext::Global)
                     .error,
                 "ShortcutChordUnknownTokenRefused"),
        "lookup bad chord refused");
  const sc::QueryResult viewport = sc::filter_by_context(
      defaults, sc::ShortcutContext::Viewport);
  check(viewport.shortcuts.size() == 7,
        "viewport context 7 shortcuts");
  const sc::QueryResult shell =
      sc::filter_by_panel(defaults, "shell");
  check(shell.shortcuts.size() == 9, "shell panel 9 shortcuts");
  sc::ShortcutTable dispatched = defaults;
  dispatched.dispatched = true;
  check(contains(sc::validate_table(dispatched),
                 "ShortcutDispatchedRefused"),
        "dispatched true refused by name");
}

void test_shortcut_serialize() {
  const sc::ShortcutTable table = sc::default_table();
  const sc::SerializeResult first = sc::serialize_table(table);
  check(first.ok() && !first.dispatched,
        "shortcut serializes caliber");
  check(contains(first.text, "shortcuts73-table v1\n") &&
            contains(first.text, "dispatched=false\n") &&
            contains(first.text, "count=29\n"),
        "shortcut serialize header");
  check(sc::serialize_table(table).text == first.text,
        "shortcut serialize stable");
  sc::ShortcutTable target;
  check(sc::deserialize_table(first.text, &target).empty(),
        "shortcut deserialize ok");
  check(sc::sorted_shortcuts(target) ==
            sc::sorted_shortcuts(table),
        "shortcut round trip entries");
  const sc::ShortcutTable keep = target;
  check(contains(sc::deserialize_table(
                     replaced(first.text, "dispatched=false",
                              "dispatched=true"),
                     &target),
                 "reason=dispatched") &&
            target == keep,
        "shortcut dispatched tamper refused transactional");
  check(contains(sc::deserialize_table(
                     replaced(first.text, "chord=W",
                              "chord=Ctrl%2BS"),
                     &target),
                 "ShortcutConflictRefused") &&
            target == keep,
        "shortcut conflict in text refused transactional");
  check(contains(sc::deserialize_table(first.text + "x\n",
                                        &target),
                 "trailing_lines") &&
            target == keep,
        "shortcut trailing lines refused");
  check(contains(sc::deserialize_table("nope\n", &target),
                 "reason=header"),
        "shortcut bad header refused");
}

}  // namespace

int main() {
  test_registry_defaults();
  test_registry_sort_filter_search();
  test_registry_registration_refusals();
  test_registry_serialize();
  test_gap_defaults_and_goal();
  test_gap_query_and_refusals();
  test_gap_serialize();
  test_shortcut_defaults();
  test_shortcut_normalize();
  test_shortcut_conflicts_and_lookup();
  test_shortcut_serialize();
  std::printf("editor73 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
