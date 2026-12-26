// Hundredth cut B group: UE4/UE5/Unity 6 gap table
// re-evaluation (editor_uegap100.h over the
// seventy-third-cut editor_uegap73.h). Covers:
//   - default table: 29 entries, rendered_headless
//     18 / partial 7 / missing 2 / not_verified 2,
//     blocking 3, claims_superior/parity false;
//   - evidence updated to panels76-86 / whole87 /
//     actions94 / tools/mac-xcode paths, and every
//     evidence path exists on disk;
//   - priority order: blocking first (real window,
//     real GPU, formal assets), then Mac Metal /
//     Xcode toolchain; deterministic sorted order;
//   - validation discipline: claims true refused
//     by name, publish_claim refused by name, ready
//     with small gap refused, missing with evidence
//     refused, duplicate id/priority refused, bad
//     evidence paths (traversal, absolute) refused;
//   - serialization round-trip byte-deterministic,
//     tampering (claims flip, count, priority,
//     trailing lines, status/gap edits) refused
//     transactionally;
//   - caliber constants: panels 65/65 stubs 0,
//     shortcuts 29/29 no-backend 0, carrier 0/4,
//     template 0/7, formal 0, A3 unauthorized.
//
// Honest caliber: rendered headless is not a real
// window; real-window GUI, real GPU and Mac
// real-machine runs are NOT_VERIFIED. Own main,
// single TU.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall
//   -Wextra -Werror tests/test_editor100.cpp
//   -o /tmp/test_editor100
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "weftforge/editor/editor_uegap100.h"

namespace {
int g_checks = 0;
int g_failures = 0;
void check(bool ok, const char* what) {
  ++g_checks;
  if (!ok) {
    ++g_failures;
    std::printf("FAIL: %s\n", what);
  }
}
bool contains(const std::string& text, const char* needle) {
  return text.find(needle) != std::string::npos;
}
std::string replaced(std::string text, const char* from,
                     const char* to) {
  const std::size_t pos = text.find(from);
  if (pos != std::string::npos)
    text.replace(pos, std::string(from).size(), to);
  return text;
}
}  // namespace

int main() {
  using namespace wf::editor::uegap100;
  using S = OurStatus;
  using G = GapLevel;

  // Caliber constants.
  check(!kRealWindowVerified, "real window not verified");
  check(!kRealGpuVerified, "real gpu not verified");
  check(!kMacRealMachineVerified, "mac not verified");
  check(!kA3OnlineAuthorized, "A3 unauthorized");
  check(kPanelsImplemented == 65 && kPanelsTotal == 65,
        "panels 65/65");
  check(kPanelStubsRemaining == 0, "stubs 0");
  check(kShortcutsExecuted == 29 && kShortcutsTotal == 29 &&
            kShortcutNoBackend == 0,
        "shortcuts 29/29 no-backend 0");
  check(kFormalAssets == 0, "formal 0");
  check(kCarrierDone == 0 && kCarrierTotal == 4, "carrier 0/4");
  check(kTemplateDone == 0 && kTemplateTotal == 7,
        "template 0/7");
  check(contains(kGoalStatement, "not a current claim"),
        "goal not claim");

  const GapTable table = default_table();
  check(validate_table(table).empty(), "default validates");
  check(!table.claims_superior && !table.claims_parity,
        "claims false");
  const GapReport report = report_table(table);
  check(report.ok(), "report ok");
  check(report.entry_count == 29, "29 entries");
  check(report.rendered_headless_count == 18, "ready 18");
  check(report.partial_count == 7, "partial 7");
  check(report.missing_count == 2, "missing 2");
  check(report.not_verified_count == 2, "not_verified 2");
  check(report.blocking_count == 3, "blocking 3");
  check(!report.claims_superior && !report.claims_parity,
        "report claims false");

  // Every evidence path exists on disk (run from the
  // repository root; headers under include/.../editor).
  for (const GapEntry& entry : table.entries) {
    if (entry.evidence_header.empty()) continue;
    const std::string path =
        entry.evidence_header.rfind("editor_", 0) == 0
            ? "include/weftforge/editor/" +
                  entry.evidence_header
            : entry.evidence_header;
    // Accept repo root or a build dir one/two levels
    // below it as the working directory.
    check(std::filesystem::exists(path) ||
              std::filesystem::exists("../" + path) ||
              std::filesystem::exists("../../" + path),
          ("evidence exists: " + path).c_str());
  }

  // Updated evidence anchors.
  const auto evidence_of = [&table](const char* id) {
    const GapEntry* entry = find_entry(table, id);
    return entry ? entry->evidence_header : std::string("?");
  };
  check(evidence_of("docking") == "editor_whole87.h",
        "docking evidence whole87");
  check(evidence_of("whole_window_frame") ==
            "editor_whole87.h",
        "whole frame evidence");
  check(evidence_of("keyboard_shortcuts") ==
            "editor_actions94.h",
        "shortcuts evidence actions94");
  check(evidence_of("sequencer") == "editor_panels76.h",
        "sequencer evidence panels76");
  check(evidence_of("blueprint_graph") ==
            "editor_panels77.h",
        "blueprint evidence panels77");
  check(evidence_of("profiler_gui") == "editor_panels86.h",
        "profiler evidence panels86");
  check(evidence_of("mac_xcode_toolchain") ==
            "tools/mac-xcode/gen_xcode_project.sh",
        "mac toolchain evidence path");
  check(evidence_of("mac_metal_backend") ==
            "tools/mac-xcode/moltenvk/check_moltenvk.sh",
        "mac metal evidence path");
  check(find_entry(table, "no_such_entry") == nullptr,
        "find missing id null");

  // Priority order: blocking first, explicit ranks.
  const std::vector<GapEntry> sorted = sorted_entries(table);
  check(sorted.size() == 29, "sorted size");
  const char* top5[5] = {"real_window", "real_gpu",
                         "formal_assets", "mac_metal_backend",
                         "mac_xcode_toolchain"};
  for (int i = 0; i < 5; ++i)
    check(sorted[static_cast<std::size_t>(i)].entry_id ==
              top5[i],
          top5[i]);
  check(sorted[0].gap == G::Blocking &&
            sorted[2].gap == G::Blocking &&
            sorted[3].gap == G::Large,
        "blocking before large");
  bool order_ok = true;
  for (std::size_t i = 1; i < sorted.size(); ++i) {
    const int prev = gap_rank(sorted[i - 1].gap);
    const int cur = gap_rank(sorted[i].gap);
    if (prev < cur) order_ok = false;
    if (prev == cur &&
        sorted[i - 1].priority > sorted[i].priority)
      order_ok = false;
  }
  check(order_ok, "gap then priority order");
  const QueryResult worst = worst_gaps(table, 5);
  check(worst.ok() && worst.entries.size() == 5 &&
            worst.entries[0].entry_id == "real_window",
        "worst_gaps top5");
  check(!worst_gaps(table, 0).ok(), "worst limit 0 refused");
  check(filter_by_status(table, S::Missing).entries.size() ==
            2,
        "filter missing 2");
  check(filter_by_gap(table, G::Blocking).entries.size() == 3,
        "filter blocking 3");
  check(filter_by_status(table, S::RenderedHeadless)
                .entries.size() == 18,
        "filter ready 18");

  // Ready still carries at least a medium gap.
  for (const GapEntry& entry : table.entries)
    if (entry.our_status == S::RenderedHeadless)
      check(gap_rank(entry.gap) >= gap_rank(G::Medium),
            "ready gap at least medium");

  // Claims and publish refused by name.
  GapTable claimed = table;
  claimed.claims_superior = true;
  check(contains(validate_table(claimed),
                 "UeGap100ClaimRefused:claims_superior=true"),
        "claims_superior refused by name");
  claimed = table;
  claimed.claims_parity = true;
  check(contains(validate_table(claimed),
                 "UeGap100ClaimRefused:claims_parity=true"),
        "claims_parity refused by name");
  check(contains(publish_claim(table, "superior to UE5"),
                 "UeGap100PublishClaimRefused"),
        "publish_claim refused by name");
  check(contains(describe_table(table), "READY=NONE") &&
            contains(describe_table(table), "carrier=0/4") &&
            contains(describe_table(table),
                     "real_gpu=NOT_VERIFIED"),
        "describe caliber");

  // Entry-level refusals, transactional add_entry.
  GapTable grown = table;
  GapEntry extra = table.entries.front();
  check(contains(add_entry(&grown, extra),
                 "DuplicateEntryIdRefused"),
        "duplicate id refused");
  check(grown == table, "add_entry transactional on refusal");
  extra.entry_id = "brand_new_gap";
  check(contains(add_entry(&grown, extra),
                 "DuplicatePriorityRefused"),
        "duplicate priority refused");
  extra.priority = 30;
  extra.gap = G::Small;
  check(contains(add_entry(&grown, extra),
                 "NotVerifiedGapTooSmallRefused"),
        "not_verified small gap refused");
  extra.our_status = S::RenderedHeadless;
  extra.evidence_header = "editor_whole87.h";
  check(contains(add_entry(&grown, extra),
                 "ReadyGapTooSmallRefused"),
        "ready small gap refused");
  extra.gap = G::Medium;
  extra.evidence_header = "../secret.h";
  check(contains(add_entry(&grown, extra),
                 "EvidenceHeaderInvalid"),
        "traversal evidence refused");
  extra.evidence_header = "/etc/passwd";
  check(contains(add_entry(&grown, extra),
                 "EvidenceHeaderInvalid"),
        "absolute evidence refused");
  extra.evidence_header = "tools/other/run.sh";
  check(contains(add_entry(&grown, extra),
                 "EvidenceHeaderInvalid"),
        "non-mac tools evidence refused");
  extra.evidence_header = "editor_whole87.h";
  extra.priority = 0;
  check(contains(add_entry(&grown, extra), "PriorityInvalid"),
        "priority 0 refused");
  extra.priority = 30;
  check(add_entry(&grown, extra).empty() &&
            grown.entries.size() == 30,
        "valid entry added");
  check(contains(add_entry(nullptr, extra), "NullRefused"),
        "null table refused");
  GapEntry missing_with_evidence = extra;
  missing_with_evidence.entry_id = "another_gap";
  missing_with_evidence.priority = 31;
  missing_with_evidence.our_status = S::Missing;
  missing_with_evidence.gap = G::Large;
  check(contains(add_entry(&grown, missing_with_evidence),
                 "MissingWithEvidenceRefused"),
        "missing with evidence refused");

  // Serialization round-trip, deterministic bytes.
  const SerializeResult ser = serialize_table(table);
  check(ser.ok(), "serialize ok");
  check(contains(ser.text, "uegap100-table v1"),
        "serialize header");
  check(serialize_table(table).text == ser.text,
        "serialize deterministic");
  GapTable shuffled = table;
  std::swap(shuffled.entries.front(), shuffled.entries.back());
  check(serialize_table(shuffled).text == ser.text,
        "serialize order-independent");
  GapTable restored;
  check(deserialize_table(ser.text, &restored).empty(),
        "deserialize ok");
  check(sorted_entries(restored) == sorted,
        "round-trip entries equal");
  check(serialize_table(restored).text == ser.text,
        "round-trip bytes equal");

  // Tampering refused, target untouched.
  const GapTable sentinel = table;
  const auto tamper = [&](const std::string& text,
                          const char* what) {
    GapTable target = sentinel;
    check(!deserialize_table(text, &target).empty(), what);
    check(target == sentinel, "deserialize transactional");
  };
  tamper(replaced(ser.text, "claims_superior=false",
                  "claims_superior=true"),
         "claims flip refused");
  tamper(replaced(ser.text, "count=29", "count=28"),
         "count tamper refused");
  tamper(ser.text + "entry id=extra\n",
         "trailing lines refused");
  tamper(replaced(ser.text, "priority=1", "priority=2"),
         "duplicate priority tamper refused");
  tamper(replaced(ser.text, "status=not_verified",
                  "status=rendered_headless"),
         "status upgrade tamper refused");
  tamper(replaced(ser.text, "gap=blocking", "gap=small"),
         "gap shrink tamper refused");
  tamper(replaced(ser.text, "uegap100-table v1",
                  "uegap73-table v1"),
         "old format header refused");
  tamper("", "empty refused");
  check(!deserialize_table(ser.text, nullptr).empty(),
        "null target refused");

  std::printf("test_editor100: %d checks, %d failures\n",
              g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
